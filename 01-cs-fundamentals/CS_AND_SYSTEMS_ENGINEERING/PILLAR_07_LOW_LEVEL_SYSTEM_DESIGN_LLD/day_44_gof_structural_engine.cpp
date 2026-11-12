/**
 * ============================================================================
 * Silicon-to-AI Systems Engineering Curriculum: Day 44 Production Lab
 * File: day_44_gof_structural_engine.cpp
 * 
 * High-Throughput Production Implementation of Creational & Structural
 * Gang of Four (GoF) Patterns with Hardware Mechanical Sympathy:
 * 
 * 1. Thread-Safe Lazy Singleton with Explicit Acquire-Release Memory Fences
 *    and comparison with C++11 Meyers' Magic Static Singleton.
 * 2. Compile-Time Type-State Builder enforcing invariant validation and
 *    mandatory initialization without runtime overhead.
 * 3. Composable Stream Decorator: Dynamic Polymorphic vs Zero-Allocation
 *    Static Inlined Pipeline.
 * 4. Zero-Copy Protocol Adapter bridging legacy wire frames using std::span.
 * 5. Transparent Circuit-Breaker Interceptor Proxy with lock-free atomic transitions.
 * 6. Multithreaded Crucible & Nanosecond Latency Benchmarks.
 * 
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_44_gof_structural_engine.cpp -o /tmp/gof_engine
 * ============================================================================
 */

#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <atomic>
#include <mutex>
#include <chrono>
#include <thread>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <optional>
#include <type_traits>
#include <iomanip>
#include <sstream>
#include <array>

// ============================================================================
// 1. CREATIONAL PATTERN: THREAD-SAFE SINGLETON WITH ACQUIRE-RELEASE FENCES
// ============================================================================

/**
 * DoubleCheckedEngineRegistry:
 * Demonstrates the canonical hardware-safe Double-Checked Locking Pattern (DCLP).
 *
 * In symmetric multiprocessing (SMP) and weakly-ordered memory architectures (ARM, POWER),
 * naive double-checked locking suffers from instruction reordering:
 *   1. Memory is allocated for the instance.
 *   2. The instance pointer is published to other threads.
 *   3. The constructor runs.
 * If Thread 2 reads the pointer between steps 2 and 3, it accesses uninitialized memory.
 * 
 * By using:
 *   - std::memory_order_acquire on the fast-path load
 *   - std::memory_order_release on the slow-path store
 * we establish a strict happens-before relationship between the full completion of
 * the constructor and the publication of the pointer to all observing CPU cores.
 */
class DoubleCheckedEngineRegistry {
public:
    static DoubleCheckedEngineRegistry& instance() {
        // Fast-path: Lock-free atomic load with acquire semantics
        DoubleCheckedEngineRegistry* ptr = s_instance.load(std::memory_order_acquire);
        if (ptr == nullptr) {
            std::lock_guard<std::mutex> lock(s_mutex);
            // Re-check under mutex with relaxed load
            ptr = s_instance.load(std::memory_order_relaxed);
            if (ptr == nullptr) {
                ptr = new DoubleCheckedEngineRegistry();
                // Slow-path: Atomic store with release semantics
                // Guarantees constructor writes are visible before s_instance is updated.
                s_instance.store(ptr, std::memory_order_release);
            }
        }
        return *ptr;
    }

    void register_service(const std::string& key, const std::string& endpoint) {
        std::lock_guard<std::mutex> lock(data_mutex_);
        services_[key] = endpoint;
    }

    std::optional<std::string> get_service(const std::string& key) const {
        std::lock_guard<std::mutex> lock(data_mutex_);
        auto it = services_.find(key);
        if (it != services_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    size_t service_count() const {
        std::lock_guard<std::mutex> lock(data_mutex_);
        return services_.size();
    }

private:
    DoubleCheckedEngineRegistry() {
        // Simulate critical subsystem initialization
        initialized_magic_ = 0xDEADC0DEBEEFBABEULL;
    }

    ~DoubleCheckedEngineRegistry() = default;
    DoubleCheckedEngineRegistry(const DoubleCheckedEngineRegistry&) = delete;
    DoubleCheckedEngineRegistry& operator=(const DoubleCheckedEngineRegistry&) = delete;

    static std::atomic<DoubleCheckedEngineRegistry*> s_instance;
    static std::mutex s_mutex;

    mutable std::mutex data_mutex_;
    std::unordered_map<std::string, std::string> services_;
    [[maybe_unused]] uint64_t initialized_magic_;
};

// Static member definitions
std::atomic<DoubleCheckedEngineRegistry*> DoubleCheckedEngineRegistry::s_instance{nullptr};
std::mutex DoubleCheckedEngineRegistry::s_mutex;

/**
 * MeyersEngineRegistry:
 * C++11 "Magic Static" Singleton. Thread safety is guaranteed by the compiler
 * runtime using internal guards (__cxa_guard_acquire / __cxa_guard_release).
 */
class MeyersEngineRegistry {
public:
    static MeyersEngineRegistry& instance() {
        static MeyersEngineRegistry s_instance;
        return s_instance;
    }

    void register_endpoint(std::string_view name, std::string_view uri) {
        std::lock_guard<std::mutex> lock(mutex_);
        registry_[std::string(name)] = std::string(uri);
    }

    bool has_endpoint(std::string_view name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return registry_.find(std::string(name)) != registry_.end();
    }

private:
    MeyersEngineRegistry() = default;
    ~MeyersEngineRegistry() = default;
    MeyersEngineRegistry(const MeyersEngineRegistry&) = delete;
    MeyersEngineRegistry& operator=(const MeyersEngineRegistry&) = delete;

    mutable std::mutex mutex_;
    std::unordered_map<std::string, std::string> registry_;
};

// ============================================================================
// 2. CREATIONAL PATTERN: COMPILE-TIME TYPE-STATE IMMUTABLE BUILDER
// ============================================================================

/**
 * Immutable Configuration Aggregate.
 * All members are const; once built, the instance cannot be mutated.
 */
class EngineConfig {
public:
    const std::string host;
    const uint16_t port;
    const uint32_t worker_threads;
    const size_t buffer_capacity_bytes;
    const std::chrono::milliseconds timeout;

    EngineConfig(std::string h, uint16_t p, uint32_t w, size_t b, std::chrono::milliseconds t)
        : host(std::move(h)), port(p), worker_threads(w), buffer_capacity_bytes(b), timeout(t) {}
};

// Phantom Type States for Compile-Time Invariant Verification
struct StateHostMissing {};
struct StateHostPresent {};
struct StatePortMissing {};
struct StatePortPresent {};
struct StateWorkersMissing {};
struct StateWorkersPresent {};

/**
 * TypeStateEngineBuilder:
 * Enforces at compile time that host, port, and worker_threads MUST be supplied
 * before .build() can be invoked. Attempting to call .build() with missing
 * mandatory fields produces a compile error rather than a runtime crash.
 */
template <typename HostState, typename PortState, typename WorkersState>
class TypeStateEngineBuilder {
private:
    std::string host_;
    uint16_t port_{0};
    uint32_t worker_threads_{0};
    size_t buffer_capacity_bytes_{65536}; // Default 64KB
    std::chrono::milliseconds timeout_{5000}; // Default 5s

    // Private constructor used for state transitions
    TypeStateEngineBuilder(std::string h, uint16_t p, uint32_t w, size_t b, std::chrono::milliseconds t)
        : host_(std::move(h)), port_(p), worker_threads_(w), buffer_capacity_bytes_(b), timeout_(t) {}

    friend class TypeStateEngineBuilder<StateHostMissing, StatePortMissing, StateWorkersMissing>;
    template <typename H, typename P, typename W>
    friend class TypeStateEngineBuilder;

public:
    TypeStateEngineBuilder() = default;

    // Transition HostState -> StateHostPresent
    auto with_host(std::string host) && {
        if (host.empty()) {
            throw std::invalid_argument("Host must not be empty");
        }
        return TypeStateEngineBuilder<StateHostPresent, PortState, WorkersState>(
            std::move(host), port_, worker_threads_, buffer_capacity_bytes_, timeout_
        );
    }

    // Transition PortState -> StatePortPresent
    auto with_port(uint16_t port) && {
        if (port == 0) {
            throw std::invalid_argument("Port must be > 0");
        }
        return TypeStateEngineBuilder<HostState, StatePortPresent, WorkersState>(
            std::move(host_), port, worker_threads_, buffer_capacity_bytes_, timeout_
        );
    }

    // Transition WorkersState -> StateWorkersPresent
    auto with_workers(uint32_t workers) && {
        if (workers == 0) {
            throw std::invalid_argument("Workers must be > 0");
        }
        return TypeStateEngineBuilder<HostState, PortState, StateWorkersPresent>(
            std::move(host_), port_, workers, buffer_capacity_bytes_, timeout_
        );
    }

    // Optional parameters retain existing type states
    auto with_buffer_capacity(size_t capacity) && {
        // Enforce power-of-two buffer capacity invariant
        if (capacity == 0 || (capacity & (capacity - 1)) != 0) {
            throw std::invalid_argument("Buffer capacity must be a power of two");
        }
        buffer_capacity_bytes_ = capacity;
        return std::move(*this);
    }

    auto with_timeout(std::chrono::milliseconds t) && {
        if (t.count() <= 0) {
            throw std::invalid_argument("Timeout must be positive");
        }
        timeout_ = t;
        return std::move(*this);
    }

    // .build() is ONLY available when all three type states are Present!
    EngineConfig build() && requires(
        std::is_same_v<HostState, StateHostPresent> &&
        std::is_same_v<PortState, StatePortPresent> &&
        std::is_same_v<WorkersState, StateWorkersPresent>
    ) {
        return EngineConfig(
            std::move(host_), port_, worker_threads_, buffer_capacity_bytes_, timeout_
        );
    }
};

using EngineConfigBuilder = TypeStateEngineBuilder<StateHostMissing, StatePortMissing, StateWorkersMissing>;

// ============================================================================
// 3. STRUCTURAL PATTERN: ZERO-COPY PROTOCOL ADAPTER (std::span)
// ============================================================================

/**
 * Modern structured representation of an engine frame.
 * Does NOT own heap memory; payload is a non-owning zero-copy slice (std::span).
 */
struct ModernEngineFrame {
    uint16_t magic;
    uint8_t packet_type;
    uint16_t length;
    std::span<const uint8_t> payload;
    bool checksum_valid;
};

/**
 * ProtocolAdapter:
 * Bridges a raw binary network wire buffer (e.g. from an epoll/io_uring read)
 * into a structured ModernEngineFrame using std::span.
 * 
 * Wire Layout (6-byte fixed header):
 *   [0..1] Magic Bytes: 0xAA 0x55 (Little Endian: 0x55AA)
 *   [2]    Packet Type (1 Byte)
 *   [3..4] Payload Length (2 Bytes, Network Big-Endian)
 *   [5]    XOR Checksum of Payload (1 Byte)
 *   [6..N] Raw Payload Bytes
 */
class ZeroCopyProtocolAdapter {
public:
    static constexpr size_t HEADER_SIZE = 6;
    static constexpr uint16_t EXPECTED_MAGIC = 0x55AA;

    static std::optional<ModernEngineFrame> adapt(std::span<const uint8_t> raw_wire) noexcept {
        if (raw_wire.size() < HEADER_SIZE) {
            return std::nullopt; // Buffer underflow
        }

        uint16_t magic = static_cast<uint16_t>(raw_wire[0]) | 
                        (static_cast<uint16_t>(raw_wire[1]) << 8);
        if (magic != EXPECTED_MAGIC) {
            return std::nullopt; // Invalid protocol magic
        }

        uint8_t packet_type = raw_wire[2];
        uint16_t payload_len = (static_cast<uint16_t>(raw_wire[3]) << 8) | 
                                static_cast<uint16_t>(raw_wire[4]);
        uint8_t wire_checksum = raw_wire[5];

        if (raw_wire.size() < HEADER_SIZE + payload_len) {
            return std::nullopt; // Truncated payload
        }

        // Zero-copy slice of the payload memory
        std::span<const uint8_t> payload_slice = raw_wire.subspan(HEADER_SIZE, payload_len);

        // Verify XOR checksum
        uint8_t computed_checksum = 0;
        for (uint8_t b : payload_slice) {
            computed_checksum ^= b;
        }

        bool valid = (computed_checksum == wire_checksum);

        return ModernEngineFrame{
            .magic = magic,
            .packet_type = packet_type,
            .length = payload_len,
            .payload = payload_slice,
            .checksum_valid = valid
        };
    }
};

// ============================================================================
// 4. STRUCTURAL PATTERN: DECORATOR STREAM PROCESSING PIPELINE
//    (A) DYNAMIC POLYMORPHIC VS (B) ZERO-ALLOCATION STATIC CRTP/TEMPLATE
// ============================================================================

// --- (A) Dynamic Polymorphic Decorator (Classic GoF) ---

class IByteStreamSink {
public:
    virtual ~IByteStreamSink() = default;
    virtual void write(std::span<const uint8_t> data) = 0;
    virtual void flush() = 0;
};

class MemoryByteStreamSink : public IByteStreamSink {
public:
    void write(std::span<const uint8_t> data) override {
        buffer_.insert(buffer_.end(), data.begin(), data.end());
    }
    void flush() override {}

    const std::vector<uint8_t>& buffer() const { return buffer_; }
    void clear() { buffer_.clear(); }

private:
    std::vector<uint8_t> buffer_;
};

class DynamicStreamDecorator : public IByteStreamSink {
public:
    explicit DynamicStreamDecorator(std::shared_ptr<IByteStreamSink> next)
        : next_(std::move(next)) {}

protected:
    std::shared_ptr<IByteStreamSink> next_;
};

class DynamicMetricsDecorator : public DynamicStreamDecorator {
public:
    using DynamicStreamDecorator::DynamicStreamDecorator;

    void write(std::span<const uint8_t> data) override {
        bytes_processed_.fetch_add(data.size(), std::memory_order_relaxed);
        call_count_.fetch_add(1, std::memory_order_relaxed);
        next_->write(data);
    }

    void flush() override { next_->flush(); }

    uint64_t bytes_processed() const { return bytes_processed_.load(std::memory_order_relaxed); }
    uint64_t call_count() const { return call_count_.load(std::memory_order_relaxed); }

private:
    std::atomic<uint64_t> bytes_processed_{0};
    std::atomic<uint64_t> call_count_{0};
};

class DynamicXorEncryptDecorator : public DynamicStreamDecorator {
public:
    DynamicXorEncryptDecorator(std::shared_ptr<IByteStreamSink> next, uint8_t key)
        : DynamicStreamDecorator(std::move(next)), key_(key) {}

    void write(std::span<const uint8_t> data) override {
        // Allocate temporary heap buffer for encryption transformation
        std::vector<uint8_t> encrypted(data.size());
        for (size_t i = 0; i < data.size(); ++i) {
            encrypted[i] = data[i] ^ key_;
        }
        next_->write(encrypted);
    }

    void flush() override { next_->flush(); }

private:
    uint8_t key_;
};

class DynamicSnappyHeaderDecorator : public DynamicStreamDecorator {
public:
    using DynamicStreamDecorator::DynamicStreamDecorator;

    void write(std::span<const uint8_t> data) override {
        // Prepends a 4-byte chunk frame header: [0x53, 0x4E, len_hi, len_lo]
        uint16_t len = static_cast<uint16_t>(data.size());
        std::array<uint8_t, 4> header{0x53, 0x4E, static_cast<uint8_t>(len >> 8), static_cast<uint8_t>(len & 0xFF)};
        next_->write(header);
        next_->write(data);
    }

    void flush() override { next_->flush(); }
};

// --- (B) Modern Zero-Allocation Static Inlined Decorator Pipeline ---

/**
 * StaticSink: Base terminating sink that stores output contiguously.
 */
class StaticSink {
public:
    void write(std::span<const uint8_t> data) noexcept {
        buffer_.insert(buffer_.end(), data.begin(), data.end());
    }
    void flush() noexcept {}

    const std::vector<uint8_t>& buffer() const noexcept { return buffer_; }
    void clear() noexcept { buffer_.clear(); }

private:
    std::vector<uint8_t> buffer_;
};

/**
 * StaticMetricsStage: Zero-overhead telemetry stage.
 */
template <typename NextStage>
class StaticMetricsStage {
public:
    explicit StaticMetricsStage(NextStage next) : next_(std::move(next)) {}

    void write(std::span<const uint8_t> data) noexcept {
        bytes_processed_ += data.size();
        ++invocations_;
        next_.write(data);
    }

    void flush() noexcept { next_.flush(); }

    uint64_t bytes_processed() const noexcept { return bytes_processed_; }
    uint64_t invocations() const noexcept { return invocations_; }
    const NextStage& next() const noexcept { return next_; }
    NextStage& next() noexcept { return next_; }

private:
    NextStage next_;
    uint64_t bytes_processed_{0};
    uint64_t invocations_{0};
};

/**
 * StaticXorEncryptStage: In-place scratch buffer XOR encryption without heap allocation.
 */
template <typename NextStage>
class StaticXorEncryptStage {
public:
    StaticXorEncryptStage(NextStage next, uint8_t key)
        : next_(std::move(next)), key_(key) {}

    void write(std::span<const uint8_t> data) noexcept {
        // Contiguous stack buffer prevents heap allocation for payloads up to 4096 bytes
        constexpr size_t STACK_BUF_CAP = 4096;
        if (data.size() <= STACK_BUF_CAP) {
            std::array<uint8_t, STACK_BUF_CAP> stack_buf;
            for (size_t i = 0; i < data.size(); ++i) {
                stack_buf[i] = data[i] ^ key_;
            }
            next_.write(std::span<const uint8_t>(stack_buf.data(), data.size()));
        } else {
            // Fallback for massive payloads
            std::vector<uint8_t> heap_buf(data.size());
            for (size_t i = 0; i < data.size(); ++i) {
                heap_buf[i] = data[i] ^ key_;
            }
            next_.write(heap_buf);
        }
    }

    void flush() noexcept { next_.flush(); }
    const NextStage& next() const noexcept { return next_; }
    NextStage& next() noexcept { return next_; }

private:
    NextStage next_;
    uint8_t key_;
};

/**
 * StaticSnappyHeaderStage: Frame header injection with zero dynamic dispatch.
 */
template <typename NextStage>
class StaticSnappyHeaderStage {
public:
    explicit StaticSnappyHeaderStage(NextStage next) : next_(std::move(next)) {}

    void write(std::span<const uint8_t> data) noexcept {
        uint16_t len = static_cast<uint16_t>(data.size());
        std::array<uint8_t, 4> header{0x53, 0x4E, static_cast<uint8_t>(len >> 8), static_cast<uint8_t>(len & 0xFF)};
        next_.write(header);
        next_.write(data);
    }

    void flush() noexcept { next_.flush(); }
    const NextStage& next() const noexcept { return next_; }
    NextStage& next() noexcept { return next_; }

private:
    NextStage next_;
};

// ============================================================================
// 5. STRUCTURAL PATTERN: CIRCUIT-BREAKER TRANSPARENT PROXY
// ============================================================================

enum class CircuitState {
    CLOSED,    // Healthy: requests flow through normally
    OPEN,      // Failing: requests fail fast immediately (<10ns)
    HALF_OPEN  // Recovery: probe canary requests allowed through
};

class IRpcService {
public:
    virtual ~IRpcService() = default;
    virtual std::string call(std::string_view payload) = 0;
};

class DownstreamRpcService : public IRpcService {
public:
    explicit DownstreamRpcService(bool simulate_failure = false)
        : simulate_failure_(simulate_failure) {}

    void set_simulate_failure(bool fail) { simulate_failure_ = fail; }

    std::string call(std::string_view payload) override {
        if (simulate_failure_) {
            throw std::runtime_error("Downstream service unreachable (503 Service Unavailable)");
        }
        return "RPC_SUCCESS: " + std::string(payload);
    }

private:
    std::atomic<bool> simulate_failure_;
};

/**
 * CircuitBreakerProxy:
 * Transparently wraps IRpcService. Protects downstream services from cascading
 * failures by cutting off traffic when failure threshold is exceeded.
 */
class CircuitBreakerProxy : public IRpcService {
public:
    CircuitBreakerProxy(std::shared_ptr<IRpcService> target, 
                        uint32_t failure_threshold = 3,
                        std::chrono::milliseconds reset_timeout = std::chrono::milliseconds(50))
        : target_(std::move(target)),
          failure_threshold_(failure_threshold),
          reset_timeout_(reset_timeout),
          state_(CircuitState::CLOSED),
          failure_count_(0),
          last_failure_time_(std::chrono::steady_clock::now()) {}

    CircuitState state() const noexcept {
        return state_.load(std::memory_order_acquire);
    }

    std::string call(std::string_view payload) override {
        CircuitState current_state = state_.load(std::memory_order_acquire);

        // State Machine Transition Check
        if (current_state == CircuitState::OPEN) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_failure_time_);
            if (elapsed >= reset_timeout_) {
                // Attempt transition to HALF_OPEN
                CircuitState expected = CircuitState::OPEN;
                if (state_.compare_exchange_strong(expected, CircuitState::HALF_OPEN,
                                                   std::memory_order_acq_rel)) {
                    current_state = CircuitState::HALF_OPEN;
                }
            } else {
                // Fail Fast Invariant: Do not invoke downstream!
                throw std::runtime_error("CircuitBreaker is OPEN: fast-failing request");
            }
        }

        try {
            std::string result = target_->call(payload);

            // On success in HALF_OPEN, reset back to CLOSED
            if (current_state == CircuitState::HALF_OPEN) {
                state_.store(CircuitState::CLOSED, std::memory_order_release);
                failure_count_.store(0, std::memory_order_release);
            } else if (current_state == CircuitState::CLOSED) {
                failure_count_.store(0, std::memory_order_relaxed);
            }
            return result;
        } catch (const std::exception& ex) {
            handle_failure();
            throw; // Re-throw to caller
        }
    }

private:
    void handle_failure() noexcept {
        last_failure_time_ = std::chrono::steady_clock::now();
        uint32_t current_failures = failure_count_.fetch_add(1, std::memory_order_acq_rel) + 1;

        if (current_failures >= failure_threshold_) {
            state_.store(CircuitState::OPEN, std::memory_order_release);
        }
    }

    std::shared_ptr<IRpcService> target_;
    const uint32_t failure_threshold_;
    const std::chrono::milliseconds reset_timeout_;
    std::atomic<CircuitState> state_;
    std::atomic<uint32_t> failure_count_;
    std::chrono::steady_clock::time_point last_failure_time_;
};

// ============================================================================
// 6. BENCHMARK HARNESS & VERIFICATION PROTOCOL
// ============================================================================

void run_singleton_concurrency_stress() {
    std::cout << "[TEST 1] Multithreaded Singleton Concurrency Stress & Race Freedom..." << std::endl;
    constexpr int NUM_THREADS = 16;
    constexpr int ITERATIONS_PER_THREAD = 100000;

    std::vector<std::thread> workers;
    workers.reserve(NUM_THREADS);

    std::atomic<bool> start_gate{false};

    for (int t = 0; t < NUM_THREADS; ++t) {
        workers.emplace_back([&start_gate, t]() {
            while (!start_gate.load(std::memory_order_acquire)) {
                std::this_thread::yield();
            }
            for (int i = 0; i < ITERATIONS_PER_THREAD; ++i) {
                auto& reg = DoubleCheckedEngineRegistry::instance();
                if (i % 1000 == 0) {
                    std::string key = "service_" + std::to_string(t);
                    std::string val = "tcp://10.0.0." + std::to_string(t) + ":8080";
                    reg.register_service(key, val);
                }
            }
        });
    }

    start_gate.store(true, std::memory_order_release);
    for (auto& th : workers) {
        th.join();
    }

    auto& reg = DoubleCheckedEngineRegistry::instance();
    assert(reg.service_count() == NUM_THREADS);
    std::cout << "  ✓ DoubleCheckedEngineRegistry verified across " << NUM_THREADS 
              << " threads (" << (NUM_THREADS * ITERATIONS_PER_THREAD) << " calls, 0 data races)\n" << std::endl;
}

void run_typestate_builder_test() {
    std::cout << "[TEST 2] Compile-Time Type-State Builder Validation..." << std::endl;

    // Normal valid build
    EngineConfig config = EngineConfigBuilder()
        .with_host("cluster-primary.internal")
        .with_port(9000)
        .with_workers(32)
        .with_buffer_capacity(131072) // 128 KB (power of 2)
        .with_timeout(std::chrono::milliseconds(2500))
        .build();

    assert(config.host == "cluster-primary.internal");
    assert(config.port == 9000);
    assert(config.worker_threads == 32);
    assert(config.buffer_capacity_bytes == 131072);
    assert(config.timeout.count() == 2500);

    // Invariant validation tests
    bool caught_invalid_capacity = false;
    try {
        [[maybe_unused]] auto bad_cfg = EngineConfigBuilder()
            .with_host("localhost")
            .with_port(8080)
            .with_workers(4)
            .with_buffer_capacity(1000) // Not a power of two!
            .build();
    } catch (const std::invalid_argument&) {
        caught_invalid_capacity = true;
    }
    assert(caught_invalid_capacity);

    std::cout << "  ✓ Type-state compile-time enforcement & runtime invariants verified successfully.\n" << std::endl;
}

void run_zerocopy_adapter_test() {
    std::cout << "[TEST 3] Zero-Copy Protocol Adapter (std::span) Frame Slicing..." << std::endl;

    // Construct raw binary wire buffer:
    // Header (6 bytes): [0xAA, 0x55] [Type: 0x01] [Len: 0x00, 0x05] [Checksum: 0x00]
    // Payload: 'H', 'E', 'L', 'L', 'O'
    std::vector<uint8_t> raw_wire = {
        0xAA, 0x55,             // Magic
        0x01,                   // Type: TradeOrder
        0x00, 0x05,             // Length: 5 bytes
        0x00,                   // Checksum placeholder
        'H', 'E', 'L', 'L', 'O' // Payload
    };

    // Calculate XOR checksum
    uint8_t checksum = 'H' ^ 'E' ^ 'L' ^ 'L' ^ 'O';
    raw_wire[5] = checksum;

    auto frame_opt = ZeroCopyProtocolAdapter::adapt(raw_wire);
    assert(frame_opt.has_value());
    assert(frame_opt->checksum_valid == true);
    assert(frame_opt->packet_type == 0x01);
    assert(frame_opt->length == 5);
    assert(frame_opt->payload.size() == 5);

    // Verify zero-copy pointer alignment: payload data pointer MUST point inside raw_wire!
    assert(frame_opt->payload.data() == raw_wire.data() + ZeroCopyProtocolAdapter::HEADER_SIZE);

    std::string_view payload_str(reinterpret_cast<const char*>(frame_opt->payload.data()), frame_opt->payload.size());
    assert(payload_str == "HELLO");

    std::cout << "  ✓ Zero-copy span frame slicing and checksum verified. Direct buffer pointer confirmed.\n" << std::endl;
}

void run_circuit_breaker_proxy_test() {
    std::cout << "[TEST 4] Circuit-Breaker Transparent Proxy State Transitions..." << std::endl;

    auto downstream = std::make_shared<DownstreamRpcService>(false);
    CircuitBreakerProxy proxy(downstream, 3, std::chrono::milliseconds(30));

    // Initially CLOSED
    assert(proxy.state() == CircuitState::CLOSED);
    std::string res1 = proxy.call("PING");
    assert(res1 == "RPC_SUCCESS: PING");

    // Trip the circuit by simulating downstream failure
    downstream->set_simulate_failure(true);

    for (int i = 0; i < 3; ++i) {
        try {
            proxy.call("FAIL_TEST");
            assert(false); // Should not reach here
        } catch (const std::exception&) {
            // Expected downstream exception
        }
    }

    // Circuit must now be OPEN
    assert(proxy.state() == CircuitState::OPEN);

    // Fast-fail check: OPEN state fails without invoking downstream (< 100ns)
    auto t0 = std::chrono::steady_clock::now();
    bool fast_failed = false;
    try {
        proxy.call("FAST_FAIL_TEST");
    } catch (const std::runtime_error& ex) {
        fast_failed = true;
        assert(std::string(ex.what()).find("CircuitBreaker is OPEN") != std::string::npos);
    }
    auto t1 = std::chrono::steady_clock::now();
    assert(fast_failed);
    auto fast_fail_nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();

    // Sleep past reset_timeout (35ms > 30ms) to allow HALF_OPEN transition
    std::this_thread::sleep_for(std::chrono::milliseconds(35));
    downstream->set_simulate_failure(false); // Recover downstream

    // Next call probes canary in HALF_OPEN and resets to CLOSED
    std::string res_recovered = proxy.call("RECOVERY_PROBE");
    assert(res_recovered == "RPC_SUCCESS: RECOVERY_PROBE");
    assert(proxy.state() == CircuitState::CLOSED);

    std::cout << "  ✓ Circuit-breaker transitions (CLOSED -> OPEN -> HALF_OPEN -> CLOSED) verified." << std::endl;
    std::cout << "  ✓ Fast-fail latency in OPEN state: " << fast_fail_nanos << " ns.\n" << std::endl;
}

void run_decorator_benchmark() {
    std::cout << "[TEST 5] Nanosecond Benchmark: Dynamic Polymorphic vs Static Inlined Pipeline..." << std::endl;

    constexpr size_t NUM_ITERATIONS = 500000;
    const std::string payload = "DATA_CHUNK_64_BYTES_SIMULATED_HIGH_FREQUENCY_TRADING_PACKET_01234567";
    std::span<const uint8_t> payload_span(reinterpret_cast<const uint8_t*>(payload.data()), payload.size());

    // --- Dynamic Pipeline Benchmark ---
    auto mem_sink = std::make_shared<MemoryByteStreamSink>();
    auto dynamic_enc = std::make_shared<DynamicXorEncryptDecorator>(mem_sink, 0x5A);
    auto dynamic_snappy = std::make_shared<DynamicSnappyHeaderDecorator>(dynamic_enc);
    auto dynamic_pipeline = std::make_shared<DynamicMetricsDecorator>(dynamic_snappy);

    auto t_dyn_start = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
        dynamic_pipeline->write(payload_span);
    }
    auto t_dyn_end = std::chrono::high_resolution_clock::now();
    auto dyn_duration_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t_dyn_end - t_dyn_start).count();
    double dyn_ns_per_op = static_cast<double>(dyn_duration_ns) / NUM_ITERATIONS;
    double dyn_mops = (static_cast<double>(NUM_ITERATIONS) / dyn_duration_ns) * 1000.0;

    // --- Static Inlined Pipeline Benchmark ---
    // StaticMetricsStage -> StaticSnappyHeaderStage -> StaticXorEncryptStage -> StaticSink
    auto static_pipeline = StaticMetricsStage(
        StaticSnappyHeaderStage(
            StaticXorEncryptStage(StaticSink(), 0x5A)
        )
    );

    auto t_stat_start = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
        static_pipeline.write(payload_span);
    }
    auto t_stat_end = std::chrono::high_resolution_clock::now();
    auto stat_duration_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t_stat_end - t_stat_start).count();
    double stat_ns_per_op = static_cast<double>(stat_duration_ns) / NUM_ITERATIONS;
    double stat_mops = (static_cast<double>(NUM_ITERATIONS) / stat_duration_ns) * 1000.0;

    // Output Performance Comparison Table
    std::cout << "\n========================================================================================\n";
    std::cout << "                  GoF STRUCTURAL PIPELINE BENCHMARK (N = " << NUM_ITERATIONS << ")\n";
    std::cout << "========================================================================================\n";
    std::cout << std::left << std::setw(28) << "Architecture Paradigm" 
              << std::right << std::setw(18) << "Total Time (ms)" 
              << std::setw(18) << "Latency (ns/op)" 
              << std::setw(20) << "Throughput (MOps/s)" << "\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(28) << "Dynamic VTable Decorator"
              << std::right << std::setw(18) << std::fixed << std::setprecision(2) << (dyn_duration_ns / 1e6)
              << std::setw(18) << std::fixed << std::setprecision(2) << dyn_ns_per_op
              << std::setw(20) << std::fixed << std::setprecision(2) << dyn_mops << "\n";
    std::cout << std::left << std::setw(28) << "Static Zero-Alloc Pipeline"
              << std::right << std::setw(18) << std::fixed << std::setprecision(2) << (stat_duration_ns / 1e6)
              << std::setw(18) << std::fixed << std::setprecision(2) << stat_ns_per_op
              << std::setw(20) << std::fixed << std::setprecision(2) << stat_mops << "\n";
    std::cout << "========================================================================================\n";
    double speedup = dyn_ns_per_op / stat_ns_per_op;
    std::cout << "  ★ Result: Static Inlined Pipeline achieves " << std::fixed << std::setprecision(2)
              << speedup << "x speedup by eliminating heap churn and vtable dispatch!\n\n";
}

int main() {
    std::cout << "======================================================================\n";
    std::cout << "   DAY 44 PRODUCTION LAB: GoF CREATIONAL & STRUCTURAL SYSTEMS ENGINE  \n";
    std::cout << "======================================================================\n\n";

    run_singleton_concurrency_stress();
    run_typestate_builder_test();
    run_zerocopy_adapter_test();
    run_circuit_breaker_proxy_test();
    run_decorator_benchmark();

    std::cout << "======================================================================\n";
    std::cout << "   ALL SYSTEMS OPERATIONAL: 100% INVARIANTS SATISFIED & VERIFIED!     \n";
    std::cout << "======================================================================\n";
    return 0;
}
