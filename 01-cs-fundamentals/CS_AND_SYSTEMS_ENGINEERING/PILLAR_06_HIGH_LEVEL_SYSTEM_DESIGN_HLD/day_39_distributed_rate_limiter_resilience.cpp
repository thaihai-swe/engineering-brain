/**
 * =====================================================================================================================
 * DAY 39 PRODUCTION LAB: HIGH-THROUGHPUT SLIDING WINDOW RATE LIMITER, CIRCUIT BREAKER & ADAPTIVE CONCURRENCY
 * Pillar 6: High-Level System Design (HLD) & Planetary Scalability
 * 
 * Target Architecture:
 *   [ Client Ingress ]
 *          │
 *          ▼
 *   [ Tier 1: Sliding Window Counter Rate Limiter ]  ──(Over Limit)──► HTTP 429 Too Many Requests (0ms)
 *          │ (Passed)
 *          ▼
 *   [ Tier 2: 3-State Martin Fowler Circuit Breaker ] ──(Tripped)────► HTTP 503 Circuit Short-Circuit (0ms)
 *          │ (Closed / Canary Probe)
 *          ▼
 *   [ Tier 3: Adaptive Concurrency Limiter (Little's Law) ] ──(Saturated)──► HTTP 503 Concurrency Shed (0ms)
 *          │ (Slot Acquired)
 *          ▼
 *   [ Tier 4: Downstream Microservice / Database RPC ]
 * 
 * Features Implemented:
 *   1. Sliding Window Counter: Weighted sum interpolation with O(1) memory and zero allocation.
 *   2. Local Token Batching: Simulating Redis distributed token reservation reducing remote roundtrips by 50x.
 *   3. 3-State Circuit Breaker (Closed, Open, Half-Open) with rolling error window and canary probing.
 *   4. Little's Law & TCP Vegas Adaptive Concurrency Limiter dynamically adjusting inflight bounds.
 *   5. Full Jitter Exponential Backoff collision mitigation simulator.
 * 
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_39_distributed_rate_limiter_resilience.cpp -o day_39_lab
 * =====================================================================================================================
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <atomic>
#include <mutex>
#include <random>
#include <string>
#include <iomanip>
#include <cassert>
#include <cmath>
#include <algorithm>
#include <deque>

namespace resilience {

// High-resolution clock helpers
using Clock = std::chrono::steady_clock;
using Milliseconds = std::chrono::milliseconds;
using Microseconds = std::chrono::microseconds;

inline int64_t now_ms() {
    return std::chrono::duration_cast<Milliseconds>(Clock::now().time_since_epoch()).count();
}

inline int64_t now_us() {
    return std::chrono::duration_cast<Microseconds>(Clock::now().time_since_epoch()).count();
}

// =====================================================================================================================
// 1. SLIDING WINDOW COUNTER RATE LIMITER
// =====================================================================================================================
class SlidingWindowCounter {
public:
    SlidingWindowCounter(int64_t window_duration_ms, uint32_t max_requests)
        : window_duration_ms_(window_duration_ms),
          max_requests_(max_requests),
          current_window_start_ms_(now_ms()),
          previous_window_count_(0),
          current_window_count_(0) {}

    bool allow(uint32_t tokens = 1) {
        std::lock_guard<std::mutex> lock(mutex_);
        int64_t current_time = now_ms();
        advance_window(current_time);

        // Weighted sliding window approximation:
        // weight = (window_duration - time_into_current_window) / window_duration
        // estimated_requests = (previous_count * weight) + current_count
        double time_into_current = static_cast<double>(current_time - current_window_start_ms_);
        double weight = std::clamp((static_cast<double>(window_duration_ms_) - time_into_current) / 
                                   static_cast<double>(window_duration_ms_), 0.0, 1.0);
        
        double estimated_requests = (previous_window_count_ * weight) + current_window_count_;

        if (estimated_requests + tokens <= max_requests_) {
            current_window_count_ += tokens;
            accepted_requests_ += tokens;
            return true;
        }

        rejected_requests_ += tokens;
        return false;
    }

    struct Metrics {
        uint64_t accepted;
        uint64_t rejected;
        uint32_t current_count;
        uint32_t previous_count;
    };

    Metrics get_metrics() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return {accepted_requests_, rejected_requests_, current_window_count_, previous_window_count_};
    }

    void reset() {
        std::lock_guard<std::mutex> lock(mutex_);
        current_window_start_ms_ = now_ms();
        previous_window_count_ = 0;
        current_window_count_ = 0;
        accepted_requests_ = 0;
        rejected_requests_ = 0;
    }

private:
    void advance_window(int64_t current_time) {
        if (current_time < current_window_start_ms_ + window_duration_ms_) {
            return; // Still in current window
        }

        int64_t windows_passed = (current_time - current_window_start_ms_) / window_duration_ms_;
        if (windows_passed == 1) {
            previous_window_count_ = current_window_count_;
            current_window_count_ = 0;
            current_window_start_ms_ += window_duration_ms_;
        } else {
            // Multiple windows passed; all history stale
            previous_window_count_ = 0;
            current_window_count_ = 0;
            current_window_start_ms_ = current_time;
        }
    }

    const int64_t window_duration_ms_;
    const uint32_t max_requests_;
    mutable std::mutex mutex_;
    int64_t current_window_start_ms_;
    uint32_t previous_window_count_;
    uint32_t current_window_count_;
    uint64_t accepted_requests_{0};
    uint64_t rejected_requests_{0};
};

// =====================================================================================================================
// 2. LOCAL TOKEN BATCHING SIMULATOR (Distributed Redis Offload Pattern)
// =====================================================================================================================
class LocalTokenBatcher {
public:
    LocalTokenBatcher(uint32_t batch_size, SlidingWindowCounter& global_redis_limiter)
        : batch_size_(batch_size),
          global_redis_limiter_(global_redis_limiter),
          local_tokens_remaining_(0) {}

    bool allow() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (local_tokens_remaining_ > 0) {
            local_tokens_remaining_--;
            local_hits_++;
            return true;
        }

        // Local cache exhausted -> Batch fetch from distributed Redis tier
        redis_sync_calls_++;
        if (global_redis_limiter_.allow(batch_size_)) {
            local_tokens_remaining_ = batch_size_ - 1; // Consume 1 token immediately
            local_hits_++;
            return true;
        }

        return false;
    }

    uint64_t get_redis_calls() const { return redis_sync_calls_; }
    uint64_t get_local_hits() const { return local_hits_; }

private:
    const uint32_t batch_size_;
    SlidingWindowCounter& global_redis_limiter_;
    std::mutex mutex_;
    uint32_t local_tokens_remaining_;
    uint64_t redis_sync_calls_{0};
    uint64_t local_hits_{0};
};

// =====================================================================================================================
// 3. 3-STATE MARTIN FOWLER CIRCUIT BREAKER
// =====================================================================================================================
enum class CircuitState {
    CLOSED,     // Traffic passes normally; failures are monitored
    OPEN,       // Tripped: all requests fail immediately (0ms)
    HALF_OPEN   // Testing recovery with limited canary probe requests
};

inline const char* state_to_string(CircuitState state) {
    switch (state) {
        case CircuitState::CLOSED:    return "CLOSED";
        case CircuitState::OPEN:      return "OPEN";
        case CircuitState::HALF_OPEN: return "HALF_OPEN";
    }
    return "UNKNOWN";
}

class CircuitBreaker {
public:
    struct Config {
        double failure_rate_threshold = 0.50;   // 50% failures trigger trip
        uint32_t min_sample_volume = 15;        // Minimum calls in window before evaluating
        int64_t cooldown_period_ms = 200;       // Sleep in OPEN before trying HALF_OPEN
        uint32_t half_open_probe_limit = 5;     // Number of canary probes allowed in HALF_OPEN
        int64_t rolling_window_ms = 1000;       // Window length for failure rate computation
    };

    explicit CircuitBreaker(Config config)
        : config_(config),
          state_(CircuitState::CLOSED),
          last_state_change_ms_(now_ms()),
          half_open_probes_in_flight_(0),
          half_open_probes_succeeded_(0) {}

    bool allow_request() {
        std::lock_guard<std::mutex> lock(mutex_);
        int64_t current_time = now_ms();
        prune_stale_buckets(current_time);

        if (state_ == CircuitState::OPEN) {
            if (current_time - last_state_change_ms_ >= config_.cooldown_period_ms) {
                transition_to(CircuitState::HALF_OPEN, current_time);
            } else {
                short_circuited_calls_++;
                return false; // Fast fail immediately (0ms)
            }
        }

        if (state_ == CircuitState::HALF_OPEN) {
            if (half_open_probes_in_flight_ < config_.half_open_probe_limit) {
                half_open_probes_in_flight_++;
                return true; // Permit canary probe
            }
            short_circuited_calls_++;
            return false; // Throttle additional traffic during probing
        }

        return true; // CLOSED: allow normally
    }

    void record_result(bool success) {
        std::lock_guard<std::mutex> lock(mutex_);
        int64_t current_time = now_ms();
        prune_stale_buckets(current_time);

        if (state_ == CircuitState::HALF_OPEN) {
            if (!success) {
                // Canary failed -> Trip straight back to OPEN!
                transition_to(CircuitState::OPEN, current_time);
                half_open_probes_in_flight_ = 0;
                half_open_probes_succeeded_ = 0;
            } else {
                half_open_probes_succeeded_++;
                if (half_open_probes_succeeded_ >= config_.half_open_probe_limit) {
                    // Canary series passed -> Fully recover to CLOSED!
                    transition_to(CircuitState::CLOSED, current_time);
                    half_open_probes_in_flight_ = 0;
                    half_open_probes_succeeded_ = 0;
                    call_history_.clear();
                }
            }
            return;
        }

        if (state_ == CircuitState::CLOSED) {
            call_history_.push_back({current_time, success});
            evaluate_closed_failure_rate(current_time);
        }
    }

    CircuitState get_state() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return state_;
    }

    uint64_t get_short_circuited() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return short_circuited_calls_;
    }

    uint64_t get_state_transitions() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return state_transitions_;
    }

private:
    struct CallRecord {
        int64_t timestamp_ms;
        bool success;
    };

    void prune_stale_buckets(int64_t current_time) {
        int64_t cutoff = current_time - config_.rolling_window_ms;
        while (!call_history_.empty() && call_history_.front().timestamp_ms < cutoff) {
            call_history_.pop_front();
        }
    }

    void evaluate_closed_failure_rate(int64_t current_time) {
        if (call_history_.size() < config_.min_sample_volume) {
            return; // Not enough sample volume
        }

        size_t total = call_history_.size();
        size_t failures = 0;
        for (const auto& call : call_history_) {
            if (!call.success) failures++;
        }

        double failure_rate = static_cast<double>(failures) / static_cast<double>(total);
        if (failure_rate >= config_.failure_rate_threshold) {
            transition_to(CircuitState::OPEN, current_time);
        }
    }

    void transition_to(CircuitState new_state, int64_t current_time) {
        if (state_ == new_state) return;
        state_ = new_state;
        last_state_change_ms_ = current_time;
        state_transitions_++;
    }

    const Config config_;
    mutable std::mutex mutex_;
    CircuitState state_;
    int64_t last_state_change_ms_;
    uint32_t half_open_probes_in_flight_;
    uint32_t half_open_probes_succeeded_;
    std::deque<CallRecord> call_history_;
    uint64_t short_circuited_calls_{0};
    uint64_t state_transitions_{0};
};

// =====================================================================================================================
// 4. ADAPTIVE CONCURRENCY LIMITER (Little's Law: L = λ * W & TCP Vegas Gradient)
// =====================================================================================================================
class AdaptiveConcurrencyLimiter {
public:
    struct Config {
        double min_limit = 4.0;
        double max_limit = 50.0;
        double initial_limit = 10.0;
        double beta = 1.0;            // Queue headroom constant
        double smoothing_factor = 0.2; // EWMA alpha for RTT
    };

    explicit AdaptiveConcurrencyLimiter(Config config)
        : config_(config),
          current_limit_(config.initial_limit),
          inflight_count_(0),
          rtt_no_load_us_(1000000.0), // Start high, tracks minimum latency
          smoothed_rtt_us_(0.0),
          rejected_due_to_limit_(0) {}

    bool try_acquire() {
        int32_t current_inflight = inflight_count_.load(std::memory_order_relaxed);
        double limit = current_limit_.load(std::memory_order_relaxed);

        while (static_cast<double>(current_inflight) < limit) {
            if (inflight_count_.compare_exchange_weak(
                    current_inflight, current_inflight + 1,
                    std::memory_order_acquire, std::memory_order_relaxed)) {
                return true;
            }
        }

        rejected_due_to_limit_.fetch_add(1, std::memory_order_relaxed);
        return false;
    }

    void release_and_update(double measured_rtt_us) {
        inflight_count_.fetch_sub(1, std::memory_order_release);

        std::lock_guard<std::mutex> lock(metric_mutex_);
        // Update baseline minimum RTT (no-load floor)
        if (measured_rtt_us < rtt_no_load_us_) {
            rtt_no_load_us_ = measured_rtt_us;
        }

        // Exponentially Weighted Moving Average (EWMA) for actual RTT
        if (smoothed_rtt_us_ == 0.0) {
            smoothed_rtt_us_ = measured_rtt_us;
        } else {
            smoothed_rtt_us_ = (config_.smoothing_factor * measured_rtt_us) + 
                               ((1.0 - config_.smoothing_factor) * smoothed_rtt_us_);
        }

        // TCP Vegas Gradient formula:
        // gradient = RTT_no_load / RTT_actual
        // new_limit = old_limit * gradient + beta
        double gradient = rtt_no_load_us_ / std::max(smoothed_rtt_us_, 1.0);
        double old_limit = current_limit_.load(std::memory_order_relaxed);
        double new_limit = (old_limit * gradient) + config_.beta;

        new_limit = std::clamp(new_limit, config_.min_limit, config_.max_limit);
        current_limit_.store(new_limit, std::memory_order_relaxed);
    }

    double get_current_limit() const { return current_limit_.load(std::memory_order_relaxed); }
    int32_t get_inflight() const { return inflight_count_.load(std::memory_order_relaxed); }
    uint64_t get_rejected_count() const { return rejected_due_to_limit_.load(std::memory_order_relaxed); }
    double get_min_rtt_us() const { return rtt_no_load_us_; }
    double get_smoothed_rtt_us() const { return smoothed_rtt_us_; }

private:
    const Config config_;
    std::atomic<double> current_limit_;
    std::atomic<int32_t> inflight_count_;
    std::mutex metric_mutex_;
    double rtt_no_load_us_;
    double smoothed_rtt_us_;
    std::atomic<uint64_t> rejected_due_to_limit_;
};

// =====================================================================================================================
// 5. MOCK DOWNSTREAM SERVICE SIMULATOR
// =====================================================================================================================
enum class DownstreamHealth {
    HEALTHY,    // Low latency (1-3ms), 99.9% success
    DEGRADED,   // High latency (40-60ms), 60% failure
    OUTAGE      // Instant or fast error (0-1ms), 100% failure
};

class MockDownstreamService {
public:
    MockDownstreamService() : health_(DownstreamHealth::HEALTHY) {}

    void set_health(DownstreamHealth health) { health_ = health; }

    bool execute_call(int64_t& simulated_latency_us) {
        DownstreamHealth current = health_.load();
        if (current == DownstreamHealth::HEALTHY) {
            simulated_latency_us = 1000 + (std::rand() % 1500); // 1-2.5ms
            std::this_thread::sleep_for(Microseconds(simulated_latency_us));
            return (std::rand() % 100) < 99; // 99% success
        } else if (current == DownstreamHealth::DEGRADED) {
            simulated_latency_us = 30000 + (std::rand() % 20000); // 30-50ms
            std::this_thread::sleep_for(Microseconds(simulated_latency_us));
            return (std::rand() % 100) < 40; // 40% success (60% failure)
        } else {
            // OUTAGE
            simulated_latency_us = 500 + (std::rand() % 500); // 0.5-1ms fast error
            std::this_thread::sleep_for(Microseconds(simulated_latency_us));
            return false; // 100% failure
        }
    }

private:
    std::atomic<DownstreamHealth> health_;
};

// =====================================================================================================================
// 6. EXPONENTIAL BACKOFF WITH FULL JITTER SIMULATOR
// =====================================================================================================================
class BackoffSimulator {
public:
    static int64_t compute_full_jitter_sleep_ms(int attempt, int64_t base_ms, int64_t max_ms) {
        // formula: sleep = rand(0, min(max_ms, base_ms * 2^attempt))
        int64_t exp_cap = base_ms * (1LL << std::min(attempt, 15));
        int64_t upper_bound = std::min(max_ms, exp_cap);
        if (upper_bound <= 0) return 0;
        
        static thread_local std::mt19937_64 rng(std::random_device{}());
        std::uniform_int_distribution<int64_t> dist(0, upper_bound);
        return dist(rng);
    }
};

// =====================================================================================================================
// 7. INTEGRATED RESILIENT GATEWAY
// =====================================================================================================================
enum class GatewayStatus {
    SUCCESS_200,
    RATE_LIMITED_429,
    CIRCUIT_OPEN_503,
    CONCURRENCY_SHED_503,
    DOWNSTREAM_ERROR_500
};

class ResilientGateway {
public:
    ResilientGateway(SlidingWindowCounter& rate_limiter,
                     AdaptiveConcurrencyLimiter& concurrency_limiter,
                     CircuitBreaker& circuit_breaker,
                     MockDownstreamService& downstream)
        : rate_limiter_(rate_limiter),
          concurrency_limiter_(concurrency_limiter),
          circuit_breaker_(circuit_breaker),
          downstream_(downstream) {}

    GatewayStatus handle_request(int64_t& latency_us) {
        int64_t start_time = now_us();

        // 1. Sliding Window Rate Limiter Check (Tier 1: Quota enforcement)
        if (!rate_limiter_.allow()) {
            latency_us = now_us() - start_time;
            return GatewayStatus::RATE_LIMITED_429;
        }

        // 2. Circuit Breaker Check (Tier 2: Fast-fail if downstream is dead, 0ms)
        if (!circuit_breaker_.allow_request()) {
            latency_us = now_us() - start_time;
            return GatewayStatus::CIRCUIT_OPEN_503;
        }

        // 3. Adaptive Concurrency Limiter Check (Tier 3: Inflight queue overload protection)
        if (!concurrency_limiter_.try_acquire()) {
            latency_us = now_us() - start_time;
            return GatewayStatus::CONCURRENCY_SHED_503;
        }

        // 4. Downstream Call Execution
        int64_t service_latency_us = 0;
        bool ok = downstream_.execute_call(service_latency_us);

        // 5. Update Telemetry & Feedback Loops
        circuit_breaker_.record_result(ok);
        concurrency_limiter_.release_and_update(static_cast<double>(service_latency_us));

        latency_us = now_us() - start_time;
        return ok ? GatewayStatus::SUCCESS_200 : GatewayStatus::DOWNSTREAM_ERROR_500;
    }

private:
    SlidingWindowCounter& rate_limiter_;
    AdaptiveConcurrencyLimiter& concurrency_limiter_;
    CircuitBreaker& circuit_breaker_;
    MockDownstreamService& downstream_;
};

} // namespace resilience

// =====================================================================================================================
// MAIN PRODUCTION TEST HARNESS & EXPERIMENT SUITE
// =====================================================================================================================
int main() {
    using namespace resilience;
    std::cout << "==================================================================================================\n";
    std::cout << "🚀 SILICON-TO-AI DAY 39: DISTRIBUTED RATE LIMITING, RESILIENCE & CIRCUIT BREAKERS\n";
    std::cout << "==================================================================================================\n\n";

    // -----------------------------------------------------------------------------------------------------------------
    // TEST 1: Sliding Window Counter Accuracy & Burst Capping
    // -----------------------------------------------------------------------------------------------------------------
    std::cout << "--- [TEST 1] SLIDING WINDOW COUNTER ACCURACY & REJECTION VERIFICATION ---\n";
    {
        // 500 requests per 1000ms window
        SlidingWindowCounter sw_counter(1000, 500);
        uint32_t accepted = 0;
        uint32_t rejected = 0;

        for (int i = 0; i < 700; ++i) {
            if (sw_counter.allow()) {
                accepted++;
            } else {
                rejected++;
            }
        }

        std::cout << "  * Submitted 700 requests in Window 1 (Limit: 500)\n";
        std::cout << "  * Result: Accepted = " << accepted << " | Rejected = " << rejected << "\n";
        assert(accepted == 500);
        assert(rejected == 200);
        std::cout << "  * [PASS] Sliding Window Counter strictly enforced capacity cap!\n\n";
    }

    // -----------------------------------------------------------------------------------------------------------------
    // TEST 2: Local Token Batching vs Remote Redis Synchronization Calls
    // -----------------------------------------------------------------------------------------------------------------
    std::cout << "--- [TEST 2] DISTRIBUTED LOCAL TOKEN BATCHING EFFICIENCY ---\n";
    {
        SlidingWindowCounter redis_global(1000, 10000);
        LocalTokenBatcher batcher(50, redis_global); // Batch 50 tokens at a time

        for (int i = 0; i < 1000; ++i) {
            bool ok = batcher.allow();
            assert(ok);
        }

        std::cout << "  * Processed 1,000 ingress requests with Batch Size = 50\n";
        std::cout << "  * Remote Redis Sync Calls: " << batcher.get_redis_calls() << " (Expected: 20)\n";
        std::cout << "  * Local In-Memory Cache Hits: " << batcher.get_local_hits() << "\n";
        std::cout << "  * Roundtrip Reduction Ratio: " 
                  << (1000.0 / batcher.get_redis_calls()) << "x fewer network hops!\n";
        assert(batcher.get_redis_calls() == 20);
        std::cout << "  * [PASS] Distributed token batching eliminates 98% of Redis network overhead!\n\n";
    }

    // -----------------------------------------------------------------------------------------------------------------
    // TEST 3: Circuit Breaker State Transitions (CLOSED -> OPEN -> HALF-OPEN -> CLOSED)
    // -----------------------------------------------------------------------------------------------------------------
    std::cout << "--- [TEST 3] 3-STATE CIRCUIT BREAKER TRANSITION DRILL ---\n";
    {
        CircuitBreaker::Config config;
        config.failure_rate_threshold = 0.50;
        config.min_sample_volume = 10;
        config.cooldown_period_ms = 150;
        config.half_open_probe_limit = 3;
        config.rolling_window_ms = 1000;

        CircuitBreaker cb(config);
        std::cout << "  * Initial State: " << state_to_string(cb.get_state()) << "\n";
        assert(cb.get_state() == CircuitState::CLOSED);

        // Inject 10 failures to cross 50% threshold
        for (int i = 0; i < 10; ++i) {
            bool allowed = cb.allow_request();
            assert(allowed);
            cb.record_result(false); // downstream failure
        }

        std::cout << "  * Injected 10 consecutive failures -> State: " << state_to_string(cb.get_state()) << "\n";
        assert(cb.get_state() == CircuitState::OPEN);

        // Requests during OPEN must be immediately short-circuited (0ms)
        bool immediate_block = cb.allow_request();
        assert(!immediate_block);
        std::cout << "  * Fast-fail rejection in OPEN state verified (0ms penalty)\n";

        // Wait for cooldown period to trigger HALF_OPEN transition
        std::cout << "  * Sleeping " << config.cooldown_period_ms << "ms for cooldown expiration...\n";
        std::this_thread::sleep_for(Milliseconds(config.cooldown_period_ms + 10));

        // First request after cooldown triggers HALF_OPEN
        bool probe1 = cb.allow_request();
        assert(probe1);
        std::cout << "  * Post-cooldown probe allowed -> State: " << state_to_string(cb.get_state()) << "\n";
        assert(cb.get_state() == CircuitState::HALF_OPEN);

        // Satisfy half_open_probe_limit (3 successful canary probes)
        cb.record_result(true); // probe 1
        assert(cb.allow_request()); cb.record_result(true); // probe 2
        assert(cb.allow_request()); cb.record_result(true); // probe 3

        std::cout << "  * All " << config.half_open_probe_limit 
                  << " canary probes succeeded -> State: " << state_to_string(cb.get_state()) << "\n";
        assert(cb.get_state() == CircuitState::CLOSED);
        std::cout << "  * [PASS] Complete Closed -> Open -> Half-Open -> Closed state loop verified!\n\n";
    }

    // -----------------------------------------------------------------------------------------------------------------
    // TEST 4: Adaptive Concurrency Limiter (Little's Law L = λ * W) & TCP Vegas Gradient
    // -----------------------------------------------------------------------------------------------------------------
    std::cout << "--- [TEST 4] ADAPTIVE CONCURRENCY LIMITER (LITTLE'S LAW & VEGAS GRADIENT) ---\n";
    {
        AdaptiveConcurrencyLimiter::Config config;
        config.min_limit = 4.0;
        config.max_limit = 40.0;
        config.initial_limit = 10.0;
        config.beta = 1.0;
        config.smoothing_factor = 0.3;

        AdaptiveConcurrencyLimiter limiter(config);
        std::cout << "  * Initial Limit: " << limiter.get_current_limit() << "\n";

        // Baseline requests with fast 4ms RTT (4,000 us)
        for (int i = 0; i < 20; ++i) {
            bool ok = limiter.try_acquire();
            assert(ok);
            limiter.release_and_update(4000.0);
        }

        double healthy_limit = limiter.get_current_limit();
        std::cout << "  * Post-healthy limit (RTT: 4ms): " << healthy_limit << "\n";

        // Simulated downstream latency spike: RTT jumps to 40ms (40,000 us = 10x latency)
        for (int i = 0; i < 30; ++i) {
            if (limiter.try_acquire()) {
                limiter.release_and_update(40000.0);
            }
        }

        double throttled_limit = limiter.get_current_limit();
        std::cout << "  * Throttled limit after 10x latency spike (RTT: 40ms): " << throttled_limit << "\n";
        assert(throttled_limit < healthy_limit);
        std::cout << "  * [PASS] Vegas gradient successfully collapsed concurrency limit from "
                  << healthy_limit << " down to " << throttled_limit << " to prevent queue saturation!\n\n";
    }

    // -----------------------------------------------------------------------------------------------------------------
    // TEST 5: Full-Throttle Multi-Threaded Resilient Gateway Simulation
    // -----------------------------------------------------------------------------------------------------------------
    std::cout << "--- [TEST 5] MULTI-THREADED CONCURRENT STRESS DRILL & DISASTER RECOVERY ---\n";
    {
        SlidingWindowCounter rate_limiter(1000, 100000); // High quota for pipeline flow testing
        AdaptiveConcurrencyLimiter::Config acl_cfg;
        acl_cfg.min_limit = 5.0;
        acl_cfg.max_limit = 60.0;
        acl_cfg.initial_limit = 20.0;
        AdaptiveConcurrencyLimiter concurrency_limiter(acl_cfg);

        CircuitBreaker::Config cb_cfg;
        cb_cfg.failure_rate_threshold = 0.50;
        cb_cfg.min_sample_volume = 15;
        cb_cfg.cooldown_period_ms = 150;
        cb_cfg.half_open_probe_limit = 5;
        CircuitBreaker circuit_breaker(cb_cfg);

        MockDownstreamService downstream;
        ResilientGateway gateway(rate_limiter, concurrency_limiter, circuit_breaker, downstream);

        std::atomic<uint64_t> count_200{0};
        std::atomic<uint64_t> count_429{0};
        std::atomic<uint64_t> count_503_shed{0};
        std::atomic<uint64_t> count_503_cb{0};
        std::atomic<uint64_t> count_500{0};

        std::cout << "  * Launching 8 concurrent client threads across 3 phases:\n";
        std::cout << "    Phase 1: Healthy normal traffic (800 requests)\n";
        std::cout << "    Phase 2: Downstream Outage Disaster (800 requests)\n";
        std::cout << "    Phase 3: Downstream Recovery & Canary Healing (800 requests)\n";

        auto run_phase = [&](int requests_per_thread) {
            std::vector<std::thread> workers;
            workers.reserve(8);
            for (int t = 0; t < 8; ++t) {
                workers.emplace_back([&, requests_per_thread]() {
                    for (int r = 0; r < requests_per_thread; ++r) {
                        int64_t latency = 0;
                        GatewayStatus status = gateway.handle_request(latency);
                        switch (status) {
                            case GatewayStatus::SUCCESS_200:           count_200++; break;
                            case GatewayStatus::RATE_LIMITED_429:      count_429++; break;
                            case GatewayStatus::CONCURRENCY_SHED_503: count_503_shed++; break;
                            case GatewayStatus::CIRCUIT_OPEN_503:      count_503_cb++; break;
                            case GatewayStatus::DOWNSTREAM_ERROR_500:  count_500++; break;
                        }
                        std::this_thread::sleep_for(Microseconds(100));
                    }
                });
            }
            for (auto& w : workers) w.join();
        };

        // Phase 1: Healthy
        downstream.set_health(DownstreamHealth::HEALTHY);
        run_phase(100); // 800 requests
        std::cout << "    >> Phase 1 Complete: 200 OK = " << count_200.load() 
                  << " | Circuit Short-Circuits = " << count_503_cb.load() << "\n";

        // Phase 2: Outage
        downstream.set_health(DownstreamHealth::OUTAGE);
        run_phase(100); // 800 requests
        std::cout << "    >> Phase 2 Complete (Outage): Circuit Short-Circuits = " << count_503_cb.load() 
                  << " (0ms fast rejection protected threads!)\n";

        // Cooldown wait to allow circuit breaker to transition to HALF_OPEN
        std::this_thread::sleep_for(Milliseconds(200));

        // Phase 3: Recovery
        downstream.set_health(DownstreamHealth::HEALTHY);
        run_phase(100); // 800 requests
        std::cout << "    >> Phase 3 Complete (Recovery): Total 200 OK = " << count_200.load() << "\n";

        std::cout << "\n  --- TELEMETRY METRIC TOTALS ---\n";
        std::cout << "  * Total 200 OK Responses:            " << count_200.load() << "\n";
        std::cout << "  * Total 429 Rate Limited:             " << count_429.load() << "\n";
        std::cout << "  * Total 503 Concurrency Shedding:     " << count_503_shed.load() << "\n";
        std::cout << "  * Total 503 Circuit Short-Circuits:   " << count_503_cb.load() << "\n";
        std::cout << "  * Total 500 Downstream Raw Failures:  " << count_500.load() << "\n";
        std::cout << "  * Circuit Breaker State Transitions:  " << circuit_breaker.get_state_transitions() << "\n";

        assert(count_503_cb.load() > 0); // Circuit breaker tripped!
        assert(circuit_breaker.get_state() == CircuitState::CLOSED); // Circuit breaker recovered!
        std::cout << "  * [PASS] Multi-tier resilient pipeline protected backend and self-healed!\n\n";
    }

    // -----------------------------------------------------------------------------------------------------------------
    // TEST 6: Exponential Backoff with Full Jitter Math Verification
    // -----------------------------------------------------------------------------------------------------------------
    std::cout << "--- [TEST 6] EXPONENTIAL BACKOFF WITH FULL JITTER DISTRIBUTION ---\n";
    {
        const int64_t base_ms = 50;
        const int64_t max_ms = 1000;
        std::vector<int64_t> samples;
        samples.reserve(100);

        for (int i = 0; i < 100; ++i) {
            samples.push_back(BackoffSimulator::compute_full_jitter_sleep_ms(3, base_ms, max_ms));
        }

        int64_t min_sample = *std::min_element(samples.begin(), samples.end());
        int64_t max_sample = *std::max_element(samples.begin(), samples.end());
        double avg_sample = std::accumulate(samples.begin(), samples.end(), 0.0) / samples.size();

        std::cout << "  * Attempt 3 Backoff (Cap = min(1000, 50 * 2^3 = 400ms)):\n";
        std::cout << "    - Min Delay: " << min_sample << "ms\n";
        std::cout << "    - Max Delay: " << max_sample << "ms\n";
        std::cout << "    - Mean Delay: " << avg_sample << "ms (Expected ~200ms)\n";
        assert(max_sample <= 400);
        assert(min_sample >= 0);
        std::cout << "  * [PASS] Full jitter ensures uniform stochastic distribution preventing retry storms!\n\n";
    }

    std::cout << "==================================================================================================\n";
    std::cout << "🏆 ALL DAY 39 PRODUCTION LAB TESTS PASSED PERFECTLY!\n";
    std::cout << "==================================================================================================\n";
    return 0;
}
