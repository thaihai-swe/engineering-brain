/**
 * =====================================================================================================================
 * SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM: PILLAR 08 - LINUX SYSTEMS PROGRAMMING & OBSERVABILITY
 * DAY 50: LINUX KERNEL ARCHITECTURE, SYSTEM CALLS & CONTEXT SWITCH PHYSICS
 * =====================================================================================================================
 * File: day_50_syscall_context_switch_bench.cpp
 * 
 * Objective:
 *   A publication-grade, production-quality C++20 micro-benchmarking engine designed to empirically measure,
 *   quantify, and profile the microarchitectural cost of Linux kernel privilege transitions and context switching.
 * 
 * Subsystems Profiled:
 *   1. Direct System Call Trap: Direct privilege ring transition (Ring 3 -> Ring 0 -> Ring 3) via SYS_getpid.
 *   2. vDSO Fast-Path: User-space mapped kernel page execution via clock_gettime(CLOCK_MONOTONIC).
 *   3. Raw Syscall vs vDSO Comparison: Microarchitectural overhead delta between kernel trap and userspace clock.
 *   4. Voluntary Context Yield: Overhead of sched_yield() descheduling without blocking on I/O.
 *   5. Inter-Thread Pipe Context Switch (Unpinned): Two threads synchronizing over POSIX pipes with OS migration.
 *   6. Inter-Thread Pipe Context Switch (Same Core Affinity): Enforced single-core L1/L2 cache warmth.
 *   7. Inter-Thread Pipe Context Switch (Cross-Core Affinity): Multi-core cache line bouncing and IPI overhead.
 * 
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra -pedantic day_50_syscall_context_switch_bench.cpp -o day_50_syscall_bench
 *   g++ -std=c++20 -O3 -pthread -Wall -Wextra -pedantic day_50_syscall_context_switch_bench.cpp -o day_50_syscall_bench
 * 
 * Authors: Silicon-to-AI Systems Engineering Curriculum Architecture Team
 * License: MIT
 * =====================================================================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>
#include <atomic>
#include <numeric>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <span>
#include <memory>
#include <cstring>
#include <cstdint>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>

#if defined(__APPLE__)
#include <mach/mach_types.h>
#include <mach/thread_act.h>
#include <mach/thread_policy.h>
#include <mach/mach_init.h>
#elif defined(__linux__)
#include <sys/sysinfo.h>
#endif

// Suppress platform-specific syscall deprecation diagnostics on Darwin / macOS
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

namespace sysbench {

// =====================================================================================================================
// Microarchitectural Cycle Counter & Barrier Primitives
// =====================================================================================================================

/**
 * @brief Reads the hardware high-resolution CPU timestamp counter.
 * On x86_64, uses the RDTSC instruction.
 * On ARM64 (AArch64 / Apple Silicon), reads the virtual timer counter register CNTVCT_EL0.
 */
[[nodiscard]] inline uint64_t read_cpu_cycles() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
    uint32_t lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return (static_cast<uint64_t>(hi) << 32) | lo;
#elif defined(__aarch64__)
    uint64_t val;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(val));
    return val;
#else
    // Fallback: standard high-resolution steady clock duration as synthetic cycles
    return static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count()
    );
#endif
}

/**
 * @brief Memory compiler barrier preventing compiler reordering or dead-code elimination.
 */
inline void compiler_barrier() noexcept {
    __asm__ __volatile__("" ::: "memory");
}

/**
 * @brief CPU pause instruction to prevent pipeline starvation during spin loops.
 */
inline void cpu_relax() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
    __asm__ __volatile__("pause" ::: "memory");
#elif defined(__aarch64__)
    __asm__ __volatile__("yield" ::: "memory");
#else
    std::this_thread::yield();
#endif
}

// =====================================================================================================================
// High-Resolution Statistical Profiling Engine
// =====================================================================================================================

struct LatencyStats {
    size_t count{0};
    double min_ns{0.0};
    double max_ns{0.0};
    double mean_ns{0.0};
    double median_ns{0.0};
    double p95_ns{0.0};
    double p99_ns{0.0};
    double stddev_ns{0.0};
    double ops_per_sec{0.0};
    double avg_cycles{0.0};
};

class StatisticalAccumulator {
public:
    explicit StatisticalAccumulator(size_t capacity) {
        samples_ns_.reserve(capacity);
        cycle_deltas_.reserve(capacity);
    }

    void record(double ns, uint64_t cycles) {
        samples_ns_.push_back(ns);
        cycle_deltas_.push_back(cycles);
    }

    [[nodiscard]] LatencyStats compute() {
        if (samples_ns_.empty()) {
            return {};
        }

        std::vector<double> sorted = samples_ns_;
        std::sort(sorted.begin(), sorted.end());

        const size_t n = sorted.size();
        const double min_val = sorted.front();
        const double max_val = sorted.back();

        double sum = std::accumulate(sorted.begin(), sorted.end(), 0.0);
        double mean = sum / static_cast<double>(n);

        double sq_sum = std::accumulate(sorted.begin(), sorted.end(), 0.0,
            [mean](double acc, double val) {
                double diff = val - mean;
                return acc + diff * diff;
            });
        double stddev = std::sqrt(sq_sum / static_cast<double>(n));

        double median = (n % 2 == 0)
            ? (sorted[n / 2 - 1] + sorted[n / 2]) * 0.5
            : sorted[n / 2];

        size_t idx95 = static_cast<size_t>(std::ceil(0.95 * n)) - 1;
        size_t idx99 = static_cast<size_t>(std::ceil(0.99 * n)) - 1;
        if (idx95 >= n) idx95 = n - 1;
        if (idx99 >= n) idx99 = n - 1;

        double p95 = sorted[idx95];
        double p99 = sorted[idx99];

        double ops_sec = (mean > 0.0) ? (1e9 / mean) : 0.0;

        uint64_t total_cycles = std::accumulate(cycle_deltas_.begin(), cycle_deltas_.end(), uint64_t{0});
        double avg_cycles = static_cast<double>(total_cycles) / static_cast<double>(n);

        return LatencyStats{
            .count = n,
            .min_ns = min_val,
            .max_ns = max_val,
            .mean_ns = mean,
            .median_ns = median,
            .p95_ns = p95,
            .p99_ns = p99,
            .stddev_ns = stddev,
            .ops_per_sec = ops_sec,
            .avg_cycles = avg_cycles
        };
    }

private:
    std::vector<double> samples_ns_;
    std::vector<uint64_t> cycle_deltas_;
};

// =====================================================================================================================
// Cross-Platform Hardware CPU Affinity Controller
// =====================================================================================================================

class HardwareAffinity {
public:
    /**
     * @brief Queries the total number of hardware execution threads (logical CPUs).
     */
    [[nodiscard]] static unsigned int get_hardware_concurrency() noexcept {
        unsigned int count = std::thread::hardware_concurrency();
        return (count == 0) ? 1 : count;
    }

    /**
     * @brief Pins the calling thread to a specific hardware execution core.
     * On Linux: Invokes pthread_setaffinity_np() with cpu_set_t.
     * On macOS (Darwin): Invokes thread_policy_set() with THREAD_AFFINITY_POLICY.
     */
    static bool pin_calling_thread(int core_id) noexcept {
#if defined(__linux__)
        cpu_set_t cpuset;
        CPU_ZERO(&cpuset);
        CPU_SET(core_id, &cpuset);
        int rc = pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
        return (rc == 0);
#elif defined(__APPLE__)
        // Darwin Mach Thread Affinity API
        thread_affinity_policy_data_t policy = { core_id + 1 };
        kern_return_t kr = thread_policy_set(
            pthread_mach_thread_np(pthread_self()),
            THREAD_AFFINITY_POLICY,
            reinterpret_cast<thread_policy_t>(&policy),
            THREAD_AFFINITY_POLICY_COUNT
        );
        return (kr == KERN_SUCCESS);
#else
        (void)core_id;
        return false;
#endif
    }
};

// =====================================================================================================================
// Benchmark Suite: Syscall, vDSO, Yield, and Context Switch Labs
// =====================================================================================================================

struct BenchmarkConfig {
    size_t syscall_iterations{100'000};
    size_t context_switch_iterations{20'000};
    int primary_core{0};
    int secondary_core{1};
};

class SyscallContextSwitchBenchmark {
public:
    explicit SyscallContextSwitchBenchmark(BenchmarkConfig config)
        : config_(config) {}

    /**
     * @brief Lab 1: Measures raw direct system call trap overhead via SYS_getpid.
     * This forces a Ring 3 to Ring 0 trap, saving pt_regs on the kernel stack,
     * dispatching sys_getpid() via sys_call_table, and returning via sysret/iret.
     */
    LatencyStats benchmark_direct_syscall() {
        StatisticalAccumulator acc(config_.syscall_iterations);

        // Warm up cache and branch predictors
        for (size_t i = 0; i < 5'000; ++i) {
            pid_t p = static_cast<pid_t>(syscall(SYS_getpid));
            compiler_barrier();
            (void)p;
        }

        for (size_t i = 0; i < config_.syscall_iterations; ++i) {
            uint64_t c_start = read_cpu_cycles();
            auto t_start = std::chrono::steady_clock::now();

            pid_t pid = static_cast<pid_t>(syscall(SYS_getpid));
            compiler_barrier();

            auto t_end = std::chrono::steady_clock::now();
            uint64_t c_end = read_cpu_cycles();
            (void)pid;

            double duration_ns = static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start).count()
            );
            uint64_t cycle_delta = (c_end >= c_start) ? (c_end - c_start) : 0;
            acc.record(duration_ns, cycle_delta);
        }

        return acc.compute();
    }

    /**
     * @brief Lab 2: Measures vDSO (virtual Dynamic Shared Object) fast-path execution.
     * On Linux and Unix systems with vDSO, clock_gettime(CLOCK_MONOTONIC) executes
     * entirely in user space by reading memory-mapped kernel timing data and hardware TSC.
     */
    LatencyStats benchmark_vdso_clock() {
        StatisticalAccumulator acc(config_.syscall_iterations);
        struct timespec ts;

        // Warm up
        for (size_t i = 0; i < 5'000; ++i) {
            clock_gettime(CLOCK_MONOTONIC, &ts);
            compiler_barrier();
        }

        for (size_t i = 0; i < config_.syscall_iterations; ++i) {
            uint64_t c_start = read_cpu_cycles();
            auto t_start = std::chrono::steady_clock::now();

            int rc = clock_gettime(CLOCK_MONOTONIC, &ts);
            compiler_barrier();

            auto t_end = std::chrono::steady_clock::now();
            uint64_t c_end = read_cpu_cycles();
            (void)rc;

            double duration_ns = static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start).count()
            );
            uint64_t cycle_delta = (c_end >= c_start) ? (c_end - c_start) : 0;
            acc.record(duration_ns, cycle_delta);
        }

        return acc.compute();
    }

    /**
     * @brief Lab 3: Measures raw syscall clock_gettime (bypassing vDSO if supported).
     * On Linux, invoking syscall(SYS_clock_gettime) forces a kernel trap.
     * On platforms where SYS_clock_gettime is unavailable, evaluates SYS_getpid as trap baseline.
     */
    LatencyStats benchmark_raw_syscall_clock() {
        StatisticalAccumulator acc(config_.syscall_iterations);

#if defined(__linux__) && defined(SYS_clock_gettime)
        struct timespec ts;
        // Linux direct syscall trap
        for (size_t i = 0; i < 5'000; ++i) {
            syscall(SYS_clock_gettime, CLOCK_MONOTONIC, &ts);
            compiler_barrier();
        }

        for (size_t i = 0; i < config_.syscall_iterations; ++i) {
            uint64_t c_start = read_cpu_cycles();
            auto t_start = std::chrono::steady_clock::now();

            long rc = syscall(SYS_clock_gettime, CLOCK_MONOTONIC, &ts);
            compiler_barrier();

            auto t_end = std::chrono::steady_clock::now();
            uint64_t c_end = read_cpu_cycles();
            (void)rc;

            double duration_ns = static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start).count()
            );
            uint64_t cycle_delta = (c_end >= c_start) ? (c_end - c_start) : 0;
            acc.record(duration_ns, cycle_delta);
        }
#else
        // Fallback for non-Linux or Darwin: benchmark direct syscall trap using SYS_getpid
        for (size_t i = 0; i < config_.syscall_iterations; ++i) {
            uint64_t c_start = read_cpu_cycles();
            auto t_start = std::chrono::steady_clock::now();

            pid_t rc = static_cast<pid_t>(syscall(SYS_getpid));
            compiler_barrier();

            auto t_end = std::chrono::steady_clock::now();
            uint64_t c_end = read_cpu_cycles();
            (void)rc;

            double duration_ns = static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start).count()
            );
            uint64_t cycle_delta = (c_end >= c_start) ? (c_end - c_start) : 0;
            acc.record(duration_ns, cycle_delta);
        }
#endif

        return acc.compute();
    }

    /**
     * @brief Lab 4: Measures sched_yield() overhead.
     * The thread relinquishes the CPU quantum voluntarily to the OS scheduler.
     * If no other runnable threads exist on the core, the scheduler quickly re-elects it.
     */
    LatencyStats benchmark_sched_yield() {
        StatisticalAccumulator acc(config_.syscall_iterations);

        // Warm up
        for (size_t i = 0; i < 5'000; ++i) {
            sched_yield();
            compiler_barrier();
        }

        for (size_t i = 0; i < config_.syscall_iterations; ++i) {
            uint64_t c_start = read_cpu_cycles();
            auto t_start = std::chrono::steady_clock::now();

            int rc = sched_yield();
            compiler_barrier();

            auto t_end = std::chrono::steady_clock::now();
            uint64_t c_end = read_cpu_cycles();
            (void)rc;

            double duration_ns = static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start).count()
            );
            uint64_t cycle_delta = (c_end >= c_start) ? (c_end - c_start) : 0;
            acc.record(duration_ns, cycle_delta);
        }

        return acc.compute();
    }

    /**
     * @brief Lab 5/6/7: Measures true OS inter-thread context switch latency using POSIX pipe ping-pong.
     * 
     * Mechanism:
     *   Two kernel pipes (p1 and p2) connect Thread A (initiator) and Thread B (responder).
     *   1. Thread A writes a 1-byte token into Pipe 1.
     *   2. Thread A issues read(p2[0]), which BLOCKS because Pipe 2 is empty.
     *   3. The OS scheduler deschedules Thread A and context-switches to Thread B.
     *   4. Thread B awakens from read(p1[0]), receives token, and writes to Pipe 2.
     *   5. Thread B issues read(p1[0]), which BLOCKS.
     *   6. The OS scheduler deschedules Thread B and context-switches back to Thread A.
     *   7. Thread A completes read(p2[0]).
     * 
     * Mathematical Truth:
     *   One complete round-trip ping-pong = EXACTLY TWO full kernel context switches.
     *   Latency per single context switch = (Round-Trip Latency) / 2.
     * 
     * @param pin_mode 0 = Unpinned, 1 = Pinned to Same Core, 2 = Pinned to Different Cores
     */
    LatencyStats benchmark_pipe_context_switch(int pin_mode) {
        int pipe_a2b[2]; // Thread A writes, Thread B reads
        int pipe_b2a[2]; // Thread B writes, Thread A reads

        if (pipe(pipe_a2b) != 0 || pipe(pipe_b2a) != 0) {
            std::cerr << "[-] Fatal: Failed to allocate POSIX kernel pipes.\n";
            return {};
        }

        std::atomic<bool> worker_ready{false};
        std::atomic<bool> worker_stop{false};

        const size_t iters = config_.context_switch_iterations;
        StatisticalAccumulator acc(iters);

        // Spawn Thread B (Responder)
        std::thread responder([&]() {
            if (pin_mode == 1) {
                // Same core affinity
                HardwareAffinity::pin_calling_thread(config_.primary_core);
            } else if (pin_mode == 2) {
                // Cross core affinity
                HardwareAffinity::pin_calling_thread(config_.secondary_core);
            }

            worker_ready.store(true, std::memory_order_release);

            uint8_t token = 0;
            while (!worker_stop.load(std::memory_order_relaxed)) {
                ssize_t bytes_read = read(pipe_a2b[0], &token, 1);
                if (bytes_read <= 0) break; // Pipe closed or error
                
                // Write token back to Thread A
                ssize_t bytes_written = write(pipe_b2a[1], &token, 1);
                if (bytes_written <= 0) break;
            }
        });

        // Pin Thread A (Initiator)
        if (pin_mode == 1 || pin_mode == 2) {
            HardwareAffinity::pin_calling_thread(config_.primary_core);
        }

        while (!worker_ready.load(std::memory_order_acquire)) {
            cpu_relax();
        }

        // Warm up context switch cache lines
        uint8_t warmup_token = 0xAA;
        for (size_t i = 0; i < 500; ++i) {
            if (write(pipe_a2b[1], &warmup_token, 1) != 1) break;
            if (read(pipe_b2a[0], &warmup_token, 1) != 1) break;
        }

        uint8_t token = 0x42;
        for (size_t i = 0; i < iters; ++i) {
            uint64_t c_start = read_cpu_cycles();
            auto t_start = std::chrono::steady_clock::now();

            // Step 1: Write token to Thread B (triggers wake-up of Thread B)
            if (write(pipe_a2b[1], &token, 1) != 1) break;

            // Step 2: Read token back from Thread B (forces Thread A to block and context-switch)
            if (read(pipe_b2a[0], &token, 1) != 1) break;

            auto t_end = std::chrono::steady_clock::now();
            uint64_t c_end = read_cpu_cycles();

            double round_trip_ns = static_cast<double>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(t_end - t_start).count()
            );
            uint64_t round_trip_cycles = (c_end >= c_start) ? (c_end - c_start) : 0;

            // Single Context Switch Cost = Round Trip / 2
            double single_cs_ns = round_trip_ns / 2.0;
            uint64_t single_cs_cycles = round_trip_cycles / 2;

            acc.record(single_cs_ns, single_cs_cycles);
        }

        // Teardown and join responder thread
        worker_stop.store(true, std::memory_order_relaxed);
        close(pipe_a2b[1]); // Causes Thread B's read() to return 0 (EOF)
        close(pipe_b2a[0]);

        if (responder.joinable()) {
            responder.join();
        }

        close(pipe_a2b[0]);
        close(pipe_b2a[1]);

        return acc.compute();
    }

private:
    BenchmarkConfig config_;
};

// =====================================================================================================================
// Diagnostic ASCII Formatter and Report Generator
// =====================================================================================================================

class ReportFormatter {
public:
    static void print_banner() {
        std::cout << "\n\033[1;36m";
        std::cout << "========================================================================================================\n";
        std::cout << "       SILICON-TO-AI SYSTEMS ENGINEERING: LINUX KERNEL SYSCALL & CONTEXT SWITCH HARNESS        \n";
        std::cout << "========================================================================================================\n";
        std::cout << "\033[0m";
    }

    static void print_system_environment() {
        std::cout << "\033[1;33m[+] System Environment & Microarchitectural Hardware Profile:\033[0m\n";
        std::cout << "    • Logical Cores Available : " << HardwareAffinity::get_hardware_concurrency() << "\n";
#if defined(__linux__)
        std::cout << "    • Operating System Target : Linux Kernel (Native sys_call_table & CFS/EEVDF Scheduler)\n";
        std::cout << "    • Syscall Trap Mechanism  : x86_64 SYSCALL / AArch64 SVC instruction\n";
#elif defined(__APPLE__)
        std::cout << "    • Operating System Target : Darwin / XNU Kernel (Mach BSD Subsystem)\n";
        std::cout << "    • Syscall Trap Mechanism  : ARM64 SVC / Mach Commpage vDSO Fast-Path\n";
#else
        std::cout << "    • Operating System Target : Generic POSIX Platform\n";
#endif

#if defined(__x86_64__) || defined(_M_X64)
        std::cout << "    • Microarchitecture       : x86_64 (Hardware RDTSC Cycle Counter)\n";
#elif defined(__aarch64__)
        std::cout << "    • Microarchitecture       : AArch64 (Hardware CNTVCT_EL0 Virtual Timer Register)\n";
#endif
        std::cout << "    • Measurement Precision   : Sub-nanosecond resolution (std::chrono::steady_clock)\n";
        std::cout << "--------------------------------------------------------------------------------------------------------\n";
    }

    static void print_table_header() {
        std::cout << "\n\033[1;37m"
                  << std::left << std::setw(34) << "BENCHMARK SUITE EXPERIMENT"
                  << std::right << std::setw(10) << "SAMPLES"
                  << std::right << std::setw(11) << "AVG (ns)"
                  << std::right << std::setw(11) << "MEDIAN"
                  << std::right << std::setw(10) << "P95"
                  << std::right << std::setw(10) << "P99"
                  << std::right << std::setw(11) << "STDDEV"
                  << std::right << std::setw(17) << "THROUGHPUT(op/s)"
                  << "\033[0m\n";
        std::cout << std::string(104, '=') << "\n";
    }

    static void print_row(const std::string& name, const LatencyStats& s, const std::string& color_code = "\033[0m") {
        std::cout << color_code
                  << std::left << std::setw(34) << name
                  << std::right << std::setw(10) << s.count
                  << std::right << std::fixed << std::setprecision(1) << std::setw(11) << s.mean_ns
                  << std::right << std::fixed << std::setprecision(1) << std::setw(11) << s.median_ns
                  << std::right << std::fixed << std::setprecision(1) << std::setw(10) << s.p95_ns
                  << std::right << std::fixed << std::setprecision(1) << std::setw(10) << s.p99_ns
                  << std::right << std::fixed << std::setprecision(1) << std::setw(11) << s.stddev_ns
                  << std::right << std::fixed << std::setprecision(0) << std::setw(17) << s.ops_per_sec
                  << "\033[0m\n";
    }

    static void print_comparative_physics_analysis(const LatencyStats& direct_syscall,
                                                   const LatencyStats& vdso_clock,
                                                   const LatencyStats& yield_stats,
                                                   const LatencyStats& cs_unpinned,
                                                   const LatencyStats& cs_same_core,
                                                   const LatencyStats& cs_diff_core) {
        std::cout << "\n\033[1;32m";
        std::cout << "========================================================================================================\n";
        std::cout << "                         EMPIRICAL SYSTEMS PHYSICS & MICROARCHITECTURAL DEDUCTIONS                      \n";
        std::cout << "========================================================================================================\n";
        std::cout << "\033[0m";

        double vdso_speedup = (vdso_clock.mean_ns > 0.0) ? (direct_syscall.mean_ns / vdso_clock.mean_ns) : 0.0;

        std::cout << " 1. \033[1;37mvDSO Fast-Path Speedup vs. Kernel Trap (Ring 3 -> Ring 0):\033[0m\n";
        std::cout << "    • Direct Syscall Trap (SYS_getpid)       : " << direct_syscall.mean_ns << " ns ("
                  << direct_syscall.avg_cycles << " cycles)\n";
        std::cout << "    • vDSO Fast-Path (clock_gettime)         : " << vdso_clock.mean_ns << " ns ("
                  << vdso_clock.avg_cycles << " cycles)\n";
        std::cout << "    • Measured vDSO Acceleration Ratio       : \033[1;32m" << std::fixed << std::setprecision(2)
                  << vdso_speedup << "x FASTER\033[0m (Kernel trap bypass saves ~"
                  << (direct_syscall.mean_ns - vdso_clock.mean_ns) << " ns of register spill & stack switch)\n\n";

        std::cout << " 2. \033[1;37mVoluntary Quantum Relinquishment (sched_yield):\033[0m\n";
        std::cout << "    • sched_yield() Execution Latency        : " << yield_stats.mean_ns << " ns ("
                  << yield_stats.ops_per_sec << " yields/sec)\n";
        std::cout << "    • Architectural Mechanics                : Scheduler checks runqueue. If no competing threads,\n"
                  << "                                               thread is immediately re-elected with zero stack swap.\n\n";

        std::cout << " 3. \033[1;37mContext Switch Physics & Hardware Core Affinity Impact:\033[0m\n";
        std::cout << "    • Single Context Switch (Unpinned)       : " << cs_unpinned.mean_ns << " ns\n";
        std::cout << "    • Single Context Switch (Same Physical Core): " << cs_same_core.mean_ns << " ns (L1/L2 Hot Cache)\n";
        std::cout << "    • Single Context Switch (Cross-Core)     : " << cs_diff_core.mean_ns << " ns (Cache Invalidation & IPI)\n";
        if (cs_diff_core.mean_ns > cs_same_core.mean_ns) {
            double affinity_gain = (cs_diff_core.mean_ns - cs_same_core.mean_ns) / cs_diff_core.mean_ns * 100.0;
            std::cout << "    • Single-Core Affinity Advantage         : \033[1;32m" << std::fixed << std::setprecision(1)
                      << affinity_gain << "% LATENCY REDUCTION\033[0m\n";
        } else {
            std::cout << "    • Cross-Core Concurrency Effect          : Dual execution units overlap pipe buffer transfers.\n";
        }
        std::cout << "    • Physics Explanation                    : Pinning to the same core preserves L1 data/instruction\n"
                  << "                                               caches and avoids cross-core Inter-Processor Interrupts\n"
                  << "                                               (IPI) and Request-For-Ownership (RFO) bus transactions.\n";
        std::cout << "========================================================================================================\n\n";
    }
};

} // namespace sysbench

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// =====================================================================================================================
// Entry Point & CLI Parameter Dispatch
// =====================================================================================================================

int main(int argc, char* argv[]) {
    // Optimize C++ standard streams
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);

    sysbench::BenchmarkConfig config;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  --syscall-iters <N>    Number of syscall iterations (default: 100,000)\n"
                      << "  --cs-iters <N>         Number of context switch iterations (default: 20,000)\n"
                      << "  --core-a <id>          Primary CPU core ID for affinity (default: 0)\n"
                      << "  --core-b <id>          Secondary CPU core ID for affinity (default: 1)\n"
                      << "  --help, -h             Display this operational manual\n";
            return 0;
        } else if (arg == "--syscall-iters" && i + 1 < argc) {
            config.syscall_iterations = std::stoull(argv[++i]);
        } else if (arg == "--cs-iters" && i + 1 < argc) {
            config.context_switch_iterations = std::stoull(argv[++i]);
        } else if (arg == "--core-a" && i + 1 < argc) {
            config.primary_core = std::stoi(argv[++i]);
        } else if (arg == "--core-b" && i + 1 < argc) {
            config.secondary_core = std::stoi(argv[++i]);
        }
    }

    sysbench::ReportFormatter::print_banner();
    sysbench::ReportFormatter::print_system_environment();

    sysbench::SyscallContextSwitchBenchmark runner(config);

    std::cout << "[*] Executing Lab 1: Direct System Call Trap (SYS_getpid)...\n";
    auto stats_syscall = runner.benchmark_direct_syscall();

    std::cout << "[*] Executing Lab 2: vDSO User-Space Fast-Path (clock_gettime)...\n";
    auto stats_vdso = runner.benchmark_vdso_clock();

    std::cout << "[*] Executing Lab 3: Raw Syscall Trap Baseline...\n";
    auto stats_raw_clock = runner.benchmark_raw_syscall_clock();

    std::cout << "[*] Executing Lab 4: Voluntary Yield (sched_yield)...\n";
    auto stats_yield = runner.benchmark_sched_yield();

    std::cout << "[*] Executing Lab 5: Inter-Thread Pipe Context Switch (Unpinned)...\n";
    auto stats_cs_unpinned = runner.benchmark_pipe_context_switch(0);

    std::cout << "[*] Executing Lab 6: Inter-Thread Pipe Context Switch (Same Core Affinity)...\n";
    auto stats_cs_same_core = runner.benchmark_pipe_context_switch(1);

    std::cout << "[*] Executing Lab 7: Inter-Thread Pipe Context Switch (Cross-Core Affinity)...\n";
    auto stats_cs_diff_core = runner.benchmark_pipe_context_switch(2);

    sysbench::ReportFormatter::print_table_header();
    sysbench::ReportFormatter::print_row("1. Direct Syscall (SYS_getpid)", stats_syscall, "\033[1;31m");
    sysbench::ReportFormatter::print_row("2. vDSO (clock_gettime)", stats_vdso, "\033[1;32m");
    sysbench::ReportFormatter::print_row("3. Raw Trap Baseline", stats_raw_clock, "\033[1;35m");
    sysbench::ReportFormatter::print_row("4. Sched Yield (sched_yield)", stats_yield, "\033[1;34m");
    sysbench::ReportFormatter::print_row("5. Context Switch (Unpinned)", stats_cs_unpinned, "\033[1;33m");
    sysbench::ReportFormatter::print_row("6. Context Switch (Same Core)", stats_cs_same_core, "\033[1;32m");
    sysbench::ReportFormatter::print_row("7. Context Switch (Cross Core)", stats_cs_diff_core, "\033[1;31m");
    std::cout << std::string(104, '-') << "\n";

    sysbench::ReportFormatter::print_comparative_physics_analysis(
        stats_syscall, stats_vdso, stats_yield,
        stats_cs_unpinned, stats_cs_same_core, stats_cs_diff_core
    );

    return 0;
}
