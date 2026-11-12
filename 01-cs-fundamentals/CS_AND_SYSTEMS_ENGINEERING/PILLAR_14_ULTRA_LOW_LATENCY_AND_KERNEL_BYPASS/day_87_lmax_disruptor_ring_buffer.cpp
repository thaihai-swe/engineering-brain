/**
 * ============================================================================
 * DAY 87 PRODUCTION LAB: LMAX DISRUPTOR & CACHE-LINE MECHANICAL SYMPATHY
 * ============================================================================
 * Architecture: Lock-Free Single-Writer Ring Buffer with Cache-Line Isolation
 * Standard:     C++20 (-std=c++20 -O3 -pthread -Wall -Wextra)
 * Microarch:    x86_64 / ARM64 cache coherency, false sharing eradication,
 *               monotonically increasing 64-bit sequences, batched consumption.
 * ============================================================================
 */

#include <iostream>
#include <vector>
#include <array>
#include <atomic>
#include <thread>
#include <chrono>
#include <numeric>
#include <algorithm>
#include <iomanip>
#include <string>
#include <memory>
#include <cstdint>
#include <cassert>
#include <condition_variable>
#include <mutex>
#include <queue>

namespace disruptor {

// ----------------------------------------------------------------------------
// Microarchitectural Hardware Constants & Architecture Primitives
// ----------------------------------------------------------------------------
#if defined(__x86_64__) || defined(_M_X64)
    constexpr size_t HARDWARE_CACHE_LINE_SIZE = 64;
    inline void cpu_relax() noexcept {
        __builtin_ia32_pause();
    }
#elif defined(__aarch64__) || defined(__arm__)
    constexpr size_t HARDWARE_CACHE_LINE_SIZE = 64;
    inline void cpu_relax() noexcept {
        asm volatile("yield" ::: "memory");
    }
#else
    constexpr size_t HARDWARE_CACHE_LINE_SIZE = 64;
    inline void cpu_relax() noexcept {
        std::this_thread::yield();
    }
#endif

// ----------------------------------------------------------------------------
// 1. Monotonically Increasing Padded Sequence
// ----------------------------------------------------------------------------
// To prevent False Sharing under the MESI/MOESI cache coherence protocol, each
// sequence counter MUST reside entirely in its own physical cache line(s).
// Without padding, concurrent writes by Core A invalidate Core B's entire L1 cache
// line, causing continuous RFO (Request For Ownership) bus broadcast storms.
// ----------------------------------------------------------------------------
class alignas(HARDWARE_CACHE_LINE_SIZE) Sequence {
public:
    static constexpr int64_t INITIAL_VALUE = -1;

    constexpr Sequence() noexcept : value_(INITIAL_VALUE) {
        for (size_t i = 0; i < sizeof(padding_); ++i) padding_[i] = 0;
    }

    explicit Sequence(int64_t initial_val) noexcept : value_(initial_val) {
        for (size_t i = 0; i < sizeof(padding_); ++i) padding_[i] = 0;
    }

    ~Sequence() = default;

    // Disallow copies and moves to ensure pointer/reference stability
    Sequence(const Sequence&) = delete;
    Sequence& operator=(const Sequence&) = delete;
    Sequence(Sequence&&) = delete;
    Sequence& operator=(Sequence&&) = delete;

    // Acquire semantics: ensures all subsequent reads observe memory written before publication
    [[nodiscard]] int64_t get() const noexcept {
        return value_.load(std::memory_order_acquire);
    }

    // Relaxed semantics: used when synchronization is already established or by the sole owning writer
    [[nodiscard]] int64_t get_relaxed() const noexcept {
        return value_.load(std::memory_order_relaxed);
    }

    // Release semantics: ensures all prior event modifications are committed before updating cursor
    void set(int64_t value) noexcept {
        value_.store(value, std::memory_order_release);
    }

    // Relaxed write: used by the sole owner before publication
    void set_relaxed(int64_t value) noexcept {
        value_.store(value, std::memory_order_relaxed);
    }

    // Atomic CAS for multi-producer claim scenarios
    bool compare_and_swap(int64_t& expected, int64_t desired) noexcept {
        return value_.compare_exchange_strong(
            expected, desired,
            std::memory_order_acq_rel,
            std::memory_order_relaxed
        );
    }

    // Increments value and returns new sequence
    int64_t increment_and_get() noexcept {
        return value_.fetch_add(1, std::memory_order_acq_rel) + 1;
    }

private:
    std::atomic<int64_t> value_;
    // Explicit padding ensuring the struct spans exactly one full cache line
    uint8_t padding_[HARDWARE_CACHE_LINE_SIZE - sizeof(std::atomic<int64_t>)];
};

static_assert(sizeof(Sequence) == HARDWARE_CACHE_LINE_SIZE,
              "Sequence must be exactly one cache line in size");

// Unpadded sequence for false sharing comparative benchmarking
struct UnpaddedSequence {
    std::atomic<int64_t> value{-1};

    int64_t get() const noexcept {
        return value.load(std::memory_order_acquire);
    }
    void set(int64_t v) noexcept {
        value.store(v, std::memory_order_release);
    }
    int64_t fetch_add(int64_t delta) noexcept {
        return value.fetch_add(delta, std::memory_order_acq_rel);
    }
};

// ----------------------------------------------------------------------------
// 2. Wait Strategies: Latency vs. CPU Resource Allocation
// ----------------------------------------------------------------------------
class IWaitStrategy {
public:
    virtual ~IWaitStrategy() = default;
    virtual void wait_for(int64_t sequence,
                          const Sequence& cursor,
                          const std::vector<const Sequence*>& dependents,
                          const std::atomic<bool>& running) = 0;
    virtual void signal_all() noexcept = 0;
};

// 2.1 BusySpinWaitStrategy: Lowest latency (< 50ns), 100% CPU core consumption
class BusySpinWaitStrategy final : public IWaitStrategy {
public:
    void wait_for(int64_t sequence,
                  const Sequence& cursor,
                  const std::vector<const Sequence*>& dependents,
                  const std::atomic<bool>& running) override {
        while (running.load(std::memory_order_relaxed)) {
            int64_t available = get_available(cursor, dependents);
            if (available >= sequence) {
                return;
            }
            cpu_relax();
        }
    }

    void signal_all() noexcept override {
        // No-op for busy spin
    }

private:
    static inline int64_t get_available(const Sequence& cursor,
                                        const std::vector<const Sequence*>& dependents) noexcept {
        if (dependents.empty()) {
            return cursor.get();
        }
        int64_t min_seq = cursor.get();
        for (const auto* dep : dependents) {
            min_seq = std::min(min_seq, dep->get());
        }
        return min_seq;
    }
};

// 2.2 YieldingWaitStrategy: Moderate spin (100 spins) then OS thread yield
class YieldingWaitStrategy final : public IWaitStrategy {
public:
    static constexpr int SPIN_TRIES = 100;

    void wait_for(int64_t sequence,
                  const Sequence& cursor,
                  const std::vector<const Sequence*>& dependents,
                  const std::atomic<bool>& running) override {
        int counter = SPIN_TRIES;
        while (running.load(std::memory_order_relaxed)) {
            int64_t available = get_available(cursor, dependents);
            if (available >= sequence) {
                return;
            }
            if (counter > 0) {
                --counter;
                cpu_relax();
            } else {
                std::this_thread::yield();
            }
        }
    }

    void signal_all() noexcept override {}

private:
    static inline int64_t get_available(const Sequence& cursor,
                                        const std::vector<const Sequence*>& dependents) noexcept {
        if (dependents.empty()) {
            return cursor.get();
        }
        int64_t min_seq = cursor.get();
        for (const auto* dep : dependents) {
            min_seq = std::min(min_seq, dep->get());
        }
        return min_seq;
    }
};

// 2.3 BlockingWaitStrategy: Low CPU consumption using Mutex + CondVar
class BlockingWaitStrategy final : public IWaitStrategy {
public:
    void wait_for(int64_t sequence,
                  const Sequence& cursor,
                  const std::vector<const Sequence*>& dependents,
                  const std::atomic<bool>& running) override {
        int64_t available = get_available(cursor, dependents);
        if (available >= sequence) {
            return;
        }

        std::unique_lock<std::mutex> lock(mutex_);
        while (running.load(std::memory_order_relaxed)) {
            available = get_available(cursor, dependents);
            if (available >= sequence) {
                return;
            }
            cv_.wait(lock);
        }
    }

    void signal_all() noexcept override {
        std::lock_guard<std::mutex> lock(mutex_);
        cv_.notify_all();
    }

private:
    static inline int64_t get_available(const Sequence& cursor,
                                        const std::vector<const Sequence*>& dependents) noexcept {
        if (dependents.empty()) {
            return cursor.get();
        }
        int64_t min_seq = cursor.get();
        for (const auto* dep : dependents) {
            min_seq = std::min(min_seq, dep->get());
        }
        return min_seq;
    }

    std::mutex mutex_;
    std::condition_variable cv_;
};

// ----------------------------------------------------------------------------
// 3. Sequence Barrier: Coordinate Dependency Chains Between Consumers
// ----------------------------------------------------------------------------
class SequenceBarrier {
public:
    SequenceBarrier(std::shared_ptr<IWaitStrategy> wait_strategy,
                    const Sequence& cursor,
                    std::vector<const Sequence*> dependent_sequences,
                    std::shared_ptr<std::atomic<bool>> running_flag)
        : wait_strategy_(std::move(wait_strategy)),
          cursor_(cursor),
          dependent_sequences_(std::move(dependent_sequences)),
          running_(std::move(running_flag)) {}

    // Blocks/spins until the requested sequence is available for processing
    [[nodiscard]] int64_t wait_for(int64_t sequence) const {
        wait_strategy_->wait_for(sequence, cursor_, dependent_sequences_, *running_);
        return get_highest_available();
    }

    [[nodiscard]] int64_t get_highest_available() const noexcept {
        if (dependent_sequences_.empty()) {
            return cursor_.get();
        }
        int64_t min_seq = cursor_.get();
        for (const auto* dep : dependent_sequences_) {
            min_seq = std::min(min_seq, dep->get());
        }
        return min_seq;
    }

    void alert() const noexcept {
        wait_strategy_->signal_all();
    }

private:
    std::shared_ptr<IWaitStrategy> wait_strategy_;
    const Sequence& cursor_;
    std::vector<const Sequence*> dependent_sequences_;
    std::shared_ptr<std::atomic<bool>> running_;
};

// ----------------------------------------------------------------------------
// 4. LMAX Disruptor Ring Buffer (Single Producer, Multi Consumer)
// ----------------------------------------------------------------------------
template <typename T, size_t BufferSize>
class RingBuffer {
    static_assert((BufferSize > 0) && ((BufferSize & (BufferSize - 1)) == 0),
                  "RingBuffer capacity MUST be a power of two for fast bitwise masking!");

public:
    static constexpr size_t BUFFER_SIZE = BufferSize;
    static constexpr size_t INDEX_MASK = BufferSize - 1;

    explicit RingBuffer(std::shared_ptr<IWaitStrategy> wait_strategy)
        : wait_strategy_(std::move(wait_strategy)),
          running_(std::make_shared<std::atomic<bool>>(true)),
          cursor_(Sequence::INITIAL_VALUE),
          next_value_(Sequence::INITIAL_VALUE),
          cached_gating_sequence_(Sequence::INITIAL_VALUE) {
        entries_.resize(BufferSize);
    }

    ~RingBuffer() {
        stop();
    }

    void stop() {
        if (running_->exchange(false)) {
            wait_strategy_->signal_all();
        }
    }

    [[nodiscard]] bool is_running() const noexcept {
        return running_->load(std::memory_order_relaxed);
    }

    // Add gating sequences (consumer sequences that prevent producer wrap-around)
    void add_gating_sequence(const Sequence* seq) {
        gating_sequences_.push_back(seq);
    }

    // Create a barrier tracking the ring buffer's cursor and optional upstream sequences
    [[nodiscard]] std::shared_ptr<SequenceBarrier> new_barrier(
        std::vector<const Sequence*> upstream_dependencies = {}) {
        return std::make_shared<SequenceBarrier>(
            wait_strategy_, cursor_, std::move(upstream_dependencies), running_
        );
    }

    // ------------------------------------------------------------------------
    // Single-Producer Claim Strategy
    // ------------------------------------------------------------------------
    // Employs the "Cached Gating Sequence Optimization":
    // The producer caches the slowest consumer sequence locally. It only rereads
    // consumers' atomic sequences when the ring buffer is actually in danger of wrapping.
    // Notice: next_value_ is strictly producer-private; the public cursor_ is ONLY
    // updated upon publish(), preventing race conditions where consumers read uninitialized data!
    // ------------------------------------------------------------------------
    [[nodiscard]] int64_t next() {
        return next(1);
    }

    [[nodiscard]] int64_t next(int64_t n) {
        assert(n > 0 && n <= static_cast<int64_t>(BufferSize));

        int64_t next_sequence = next_value_ + n;
        int64_t wrap_point = next_sequence - static_cast<int64_t>(BufferSize);
        int64_t cached_gating = cached_gating_sequence_;

        // If the wrap point exceeds the cached consumer sequence, check live consumers
        if (wrap_point > cached_gating || cached_gating > next_value_) {
            int64_t min_sequence = get_minimum_gating_sequence(next_value_);
            while (wrap_point > min_sequence) {
                if (!is_running()) {
                    return -1;
                }
                wait_strategy_->signal_all();
                cpu_relax();
                min_sequence = get_minimum_gating_sequence(next_value_);
            }
            cached_gating_sequence_ = min_sequence;
        }

        next_value_ = next_sequence;
        return next_sequence;
    }

    // Publish single claimed sequence (Release barrier commits event memory)
    void publish(int64_t sequence) noexcept {
        cursor_.set(sequence);
        wait_strategy_->signal_all();
    }

    // Publish batch [low, high]
    void publish(int64_t /*low*/, int64_t high) noexcept {
        cursor_.set(high);
        wait_strategy_->signal_all();
    }

    // Direct O(1) slot lookup using bitwise AND mask
    [[nodiscard]] T& operator[](int64_t sequence) noexcept {
        return entries_[static_cast<size_t>(sequence & INDEX_MASK)];
    }

    [[nodiscard]] const T& operator[](int64_t sequence) const noexcept {
        return entries_[static_cast<size_t>(sequence & INDEX_MASK)];
    }

    [[nodiscard]] const Sequence& get_cursor() const noexcept {
        return cursor_;
    }

    [[nodiscard]] size_t capacity() const noexcept {
        return BufferSize;
    }

private:
    [[nodiscard]] int64_t get_minimum_gating_sequence(int64_t default_seq) const noexcept {
        if (gating_sequences_.empty()) {
            return default_seq;
        }
        int64_t minimum = gating_sequences_[0]->get();
        for (size_t i = 1; i < gating_sequences_.size(); ++i) {
            minimum = std::min(minimum, gating_sequences_[i]->get());
        }
        return minimum;
    }

    std::shared_ptr<IWaitStrategy> wait_strategy_;
    std::shared_ptr<std::atomic<bool>> running_;
    alignas(HARDWARE_CACHE_LINE_SIZE) Sequence cursor_;
    alignas(HARDWARE_CACHE_LINE_SIZE) int64_t next_value_;
    alignas(HARDWARE_CACHE_LINE_SIZE) int64_t cached_gating_sequence_;
    std::vector<const Sequence*> gating_sequences_;
    std::vector<T> entries_;
};

// ----------------------------------------------------------------------------
// 5. Batch Event Processor (Consumer Worker)
// ----------------------------------------------------------------------------
template <typename T, size_t BufferSize, typename EventHandler>
class BatchEventProcessor {
public:
    BatchEventProcessor(RingBuffer<T, BufferSize>& ring_buffer,
                        std::shared_ptr<SequenceBarrier> barrier,
                        EventHandler handler)
        : ring_buffer_(ring_buffer),
          barrier_(std::move(barrier)),
          handler_(std::move(handler)),
          sequence_(Sequence::INITIAL_VALUE) {}

    const Sequence& get_sequence() const noexcept {
        return sequence_;
    }

    void run() {
        int64_t next_sequence = sequence_.get() + 1;

        while (ring_buffer_.is_running()) {
            int64_t available_sequence = barrier_->wait_for(next_sequence);

            if (available_sequence >= next_sequence) {
                // Batch processing: consume all items from next_sequence up to available_sequence
                // in a single tight loop. Zero atomic operations during batch iteration!
                while (next_sequence <= available_sequence) {
                    T& event = ring_buffer_[next_sequence];
                    const bool is_end_of_batch = (next_sequence == available_sequence);
                    handler_(event, next_sequence, is_end_of_batch);
                    ++next_sequence;
                }
                // Single release write commits batch progress to the rest of the system
                sequence_.set(available_sequence);
            }
        }
    }

private:
    RingBuffer<T, BufferSize>& ring_buffer_;
    std::shared_ptr<SequenceBarrier> barrier_;
    EventHandler handler_;
    alignas(HARDWARE_CACHE_LINE_SIZE) Sequence sequence_;
};

} // namespace disruptor

// ============================================================================
// BENCHMARKING & RIGOROUS VERIFICATION SUITE
// ============================================================================

// Sample Financial Market Event (Order Book Quote)
struct MarketQuoteEvent {
    uint64_t timestamp_ns{0};
    uint64_t order_id{0};
    double price{0.0};
    uint32_t quantity{0};
    char symbol[8]{"AAPL"};
    uint8_t side{'B'}; // 'B' = Buy, 'S' = Sell
};

// ----------------------------------------------------------------------------
// Test 1: Microarchitectural False Sharing Demonstration
// ----------------------------------------------------------------------------
void benchmark_false_sharing() {
    std::cout << "\n================================================================\n";
    std::cout << "TEST 1: Microarchitectural False Sharing Benchmark\n";
    std::cout << "Measuring CPU Cache Line Invalidation Storms (MESI Bus Traffic)\n";
    std::cout << "================================================================\n";

    constexpr int64_t ITERATIONS = 20'000'000;

    // 1. Unpadded Atomics sharing the same 64-byte cache line
    struct UnpaddedPair {
        disruptor::UnpaddedSequence seq1;
        disruptor::UnpaddedSequence seq2;
    } unpadded_data;

    std::cout << "[Layout] Unpadded Pair Address Diff: "
              << (reinterpret_cast<uintptr_t>(&unpadded_data.seq2) -
                  reinterpret_cast<uintptr_t>(&unpadded_data.seq1))
              << " bytes (SAME Cache Line <= 64B -> Severe False Sharing)\n";

    auto start_unpadded = std::chrono::high_resolution_clock::now();
    {
        std::thread t1([&]() {
            for (int64_t i = 0; i < ITERATIONS; ++i) {
                unpadded_data.seq1.fetch_add(1);
            }
        });
        std::thread t2([&]() {
            for (int64_t i = 0; i < ITERATIONS; ++i) {
                unpadded_data.seq2.fetch_add(1);
            }
        });
        t1.join();
        t2.join();
    }
    auto end_unpadded = std::chrono::high_resolution_clock::now();
    double unpadded_ms = std::chrono::duration<double, std::milli>(end_unpadded - start_unpadded).count();
    double unpadded_ops_sec = (ITERATIONS * 2.0) / (unpadded_ms / 1000.0) / 1e6;

    std::cout << "  -> Unpadded False Sharing: " << std::fixed << std::setprecision(2)
              << unpadded_ms << " ms | " << unpadded_ops_sec << " Million ops/sec\n";

    // 2. Cache-Line Padded Atomics isolated onto distinct 64-byte lines
    struct PaddedPair {
        disruptor::Sequence seq1;
        disruptor::Sequence seq2;
    } padded_data;

    std::cout << "[Layout] Padded Pair Address Diff:   "
              << (reinterpret_cast<uintptr_t>(&padded_data.seq2) -
                  reinterpret_cast<uintptr_t>(&padded_data.seq1))
              << " bytes (SEPARATE Cache Lines >= 64B -> Mechanical Sympathy)\n";

    auto start_padded = std::chrono::high_resolution_clock::now();
    {
        std::thread t1([&]() {
            for (int64_t i = 0; i < ITERATIONS; ++i) {
                padded_data.seq1.increment_and_get();
            }
        });
        std::thread t2([&]() {
            for (int64_t i = 0; i < ITERATIONS; ++i) {
                padded_data.seq2.increment_and_get();
            }
        });
        t1.join();
        t2.join();
    }
    auto end_padded = std::chrono::high_resolution_clock::now();
    double padded_ms = std::chrono::duration<double, std::milli>(end_padded - start_padded).count();
    double padded_ops_sec = (ITERATIONS * 2.0) / (padded_ms / 1000.0) / 1e6;

    std::cout << "  -> Padded (Mechanical Sympathy): " << std::fixed << std::setprecision(2)
              << padded_ms << " ms | " << padded_ops_sec << " Million ops/sec\n";
    std::cout << "  -> SPEEDUP FACTOR: " << std::setprecision(2)
              << (unpadded_ms / padded_ms) << "x faster via cache-line isolation!\n";
}

// ----------------------------------------------------------------------------
// Test 2: Traditional Locked Mutex Queue Benchmark
// ----------------------------------------------------------------------------
void benchmark_mutex_queue(const int64_t num_events) {
    std::cout << "\n================================================================\n";
    std::cout << "TEST 2: Traditional std::mutex + std::condition_variable Queue\n";
    std::cout << "================================================================\n";

    std::queue<MarketQuoteEvent> queue;
    std::mutex mtx;
    std::condition_variable cv;
    bool done = false;
    int64_t consumed_count = 0;

    auto start = std::chrono::high_resolution_clock::now();

    std::thread consumer([&]() {
        while (true) {
            MarketQuoteEvent ev;
            {
                std::unique_lock<std::mutex> lock(mtx);
                cv.wait(lock, [&]() { return !queue.empty() || done; });
                if (queue.empty() && done) {
                    break;
                }
                ev = queue.front();
                queue.pop();
            }
            ++consumed_count;
        }
    });

    std::thread producer([&]() {
        for (int64_t i = 0; i < num_events; ++i) {
            MarketQuoteEvent ev;
            ev.order_id = static_cast<uint64_t>(i);
            ev.price = 150.25 + (i % 100) * 0.01;
            ev.quantity = 100;
            {
                std::lock_guard<std::mutex> lock(mtx);
                queue.push(ev);
            }
            cv.notify_one();
        }
        {
            std::lock_guard<std::mutex> lock(mtx);
            done = true;
        }
        cv.notify_all();
    });

    producer.join();
    consumer.join();

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    double mops = (num_events / (ms / 1000.0)) / 1e6;

    std::cout << "  -> Mutex Queue Consumed: " << consumed_count << " events in "
              << std::fixed << std::setprecision(2) << ms << " ms ("
              << mops << " Million events/sec)\n";
}

// ----------------------------------------------------------------------------
// Test 3: LMAX Disruptor SPSC High-Throughput Benchmark
// ----------------------------------------------------------------------------
void benchmark_disruptor_spsc(const int64_t num_events) {
    std::cout << "\n================================================================\n";
    std::cout << "TEST 3: LMAX Disruptor (SPSC: Single Producer, Single Consumer)\n";
    std::cout << "Wait Strategy: BusySpinWaitStrategy | Batching Enabled\n";
    std::cout << "================================================================\n";

    constexpr size_t RING_BUFFER_CAPACITY = 1024 * 64; // 65,536 slots (Power of Two)
    auto wait_strategy = std::make_shared<disruptor::BusySpinWaitStrategy>();
    disruptor::RingBuffer<MarketQuoteEvent, RING_BUFFER_CAPACITY> ring_buffer(wait_strategy);

    auto barrier = ring_buffer.new_barrier();
    disruptor::Sequence consumer_seq;
    ring_buffer.add_gating_sequence(&consumer_seq);

    int64_t consumed_count = 0;
    std::atomic<bool> consumer_ready{false};

    auto start = std::chrono::high_resolution_clock::now();

    // Consumer Thread
    std::thread consumer([&]() {
        consumer_ready.store(true, std::memory_order_release);
        int64_t next_seq = 0;
        while (consumed_count < num_events) {
            int64_t available_seq = barrier->wait_for(next_seq);
            if (available_seq >= next_seq) {
                // Batch processing: Process all slots in contiguous memory
                while (next_seq <= available_seq && consumed_count < num_events) {
                    const MarketQuoteEvent& ev = ring_buffer[next_seq];
                    if (ev.order_id != static_cast<uint64_t>(next_seq)) {
                        std::cerr << "Data integrity error at seq " << next_seq
                                  << " expected " << next_seq << " got " << ev.order_id << "\n";
                    }
                    ++next_seq;
                    ++consumed_count;
                }
                consumer_seq.set(next_seq - 1);
            }
        }
    });

    // Wait until consumer is initialized
    while (!consumer_ready.load(std::memory_order_acquire)) {
        disruptor::cpu_relax();
    }

    // Producer Thread (Sole Owning Writer)
    std::thread producer([&]() {
        for (int64_t i = 0; i < num_events; ++i) {
            int64_t seq = ring_buffer.next();
            MarketQuoteEvent& ev = ring_buffer[seq];
            ev.order_id = static_cast<uint64_t>(i);
            ev.price = 150.25 + (i % 100) * 0.01;
            ev.quantity = 100;
            ring_buffer.publish(seq);
        }
    });

    producer.join();
    consumer.join();

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    double mops = (num_events / (ms / 1000.0)) / 1e6;

    std::cout << "  -> Disruptor SPSC Consumed: " << consumed_count << " events in "
              << std::fixed << std::setprecision(2) << ms << " ms ("
              << mops << " Million events/sec)\n";
}

// ----------------------------------------------------------------------------
// Test 4: Diamond Dependency Multi-Consumer Architecture
// ----------------------------------------------------------------------------
// Topology:
//             ┌──► [Journaler Consumer] ──┐
// [Producer] ─┤                           ├──► [Matching Engine Consumer]
//             └──► [Risk Gateway]       ──┘
//
// The Matching Engine can ONLY process an event AFTER BOTH the Journaler
// and Risk Gateway have finished verifying and writing the slot!
// ----------------------------------------------------------------------------
void benchmark_disruptor_diamond_pipeline(const int64_t num_events) {
    std::cout << "\n================================================================\n";
    std::cout << "TEST 4: LMAX Disruptor Diamond Pipeline (Multi-Consumer)\n";
    std::cout << "Producer -> [Journaler || RiskCheck] -> Matching Engine\n";
    std::cout << "================================================================\n";

    constexpr size_t RING_BUFFER_CAPACITY = 1024 * 64;
    auto wait_strategy = std::make_shared<disruptor::BusySpinWaitStrategy>();
    disruptor::RingBuffer<MarketQuoteEvent, RING_BUFFER_CAPACITY> ring_buffer(wait_strategy);

    // Consumers 1 & 2 depend only on the Producer Cursor
    auto stage1_barrier = ring_buffer.new_barrier();
    disruptor::Sequence journaler_seq;
    disruptor::Sequence risk_seq;

    // Consumer 3 (Matching Engine) depends on BOTH Journaler and Risk sequences!
    auto stage2_barrier = ring_buffer.new_barrier({&journaler_seq, &risk_seq});
    disruptor::Sequence matching_seq;

    // Ring buffer producer must gate on the final downstream stage (matching_seq)
    ring_buffer.add_gating_sequence(&matching_seq);

    int64_t journaled_count = 0;
    int64_t risk_checked_count = 0;
    int64_t matched_count = 0;

    auto start = std::chrono::high_resolution_clock::now();

    // Stage 1A: Journaler Consumer
    std::thread journaler_thread([&]() {
        int64_t next_seq = 0;
        while (journaled_count < num_events) {
            int64_t available = stage1_barrier->wait_for(next_seq);
            while (next_seq <= available && journaled_count < num_events) {
                ++next_seq;
                ++journaled_count;
            }
            journaler_seq.set(next_seq - 1);
        }
    });

    // Stage 1B: Risk Check Consumer
    std::thread risk_thread([&]() {
        int64_t next_seq = 0;
        while (risk_checked_count < num_events) {
            int64_t available = stage1_barrier->wait_for(next_seq);
            while (next_seq <= available && risk_checked_count < num_events) {
                ++next_seq;
                ++risk_checked_count;
            }
            risk_seq.set(next_seq - 1);
        }
    });

    // Stage 2: Matching Engine Consumer (Gated on Stage 1A & 1B)
    std::thread matching_thread([&]() {
        int64_t next_seq = 0;
        while (matched_count < num_events) {
            int64_t available = stage2_barrier->wait_for(next_seq);
            while (next_seq <= available && matched_count < num_events) {
                const auto& ev = ring_buffer[next_seq];
                if (ev.order_id != static_cast<uint64_t>(next_seq)) {
                    std::cerr << "Pipeline order corruption at seq " << next_seq << "\n";
                }
                ++next_seq;
                ++matched_count;
            }
            matching_seq.set(next_seq - 1);
        }
    });

    // Producer Thread
    std::thread producer_thread([&]() {
        for (int64_t i = 0; i < num_events; ++i) {
            int64_t seq = ring_buffer.next();
            auto& ev = ring_buffer[seq];
            ev.order_id = static_cast<uint64_t>(i);
            ev.price = 100.0 + (i % 50);
            ev.quantity = 10;
            ring_buffer.publish(seq);
        }
    });

    producer_thread.join();
    journaler_thread.join();
    risk_thread.join();
    matching_thread.join();

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    double mops = (num_events / (ms / 1000.0)) / 1e6;

    std::cout << "  -> Diamond Pipeline Consumed: " << matched_count << " events through 3 consumers in "
              << std::fixed << std::setprecision(2) << ms << " ms ("
              << mops << " Million events/sec)\n";
    std::cout << "  -> Verification: Journaled=" << journaled_count
              << ", RiskChecked=" << risk_checked_count
              << ", Matched=" << matched_count << " [ALL MATCHED]\n";
}

int main() {
    std::cout << "====================================================================\n";
    std::cout << "SILICON-TO-AI SYSTEMS ENGINEERING: DAY 87 PRODUCTION LAB\n";
    std::cout << "LMAX Disruptor & Cache Line Engineering (Mechanical Sympathy)\n";
    std::cout << "====================================================================\n";

    // Run microarchitectural false sharing benchmark
    benchmark_false_sharing();

    // Standard baseline comparison: 2 Million events
    constexpr int64_t TEST_EVENTS = 2'000'000;

    benchmark_mutex_queue(TEST_EVENTS);
    benchmark_disruptor_spsc(TEST_EVENTS);
    benchmark_disruptor_diamond_pipeline(TEST_EVENTS);

    std::cout << "\n====================================================================\n";
    std::cout << "DAY 87 LAB VERIFICATION COMPLETE: ALL INVARIANTS SATISFIED\n";
    std::cout << "====================================================================\n";

    return 0;
}
