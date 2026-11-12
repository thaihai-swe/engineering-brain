#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <random>
#include <chrono>
#include <thread>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <optional>
#include <numeric>
#include <memory>
#include <mutex>
#include <array>
#include <span>

// ============================================================================
// 1. DISTRIBUTED TRACING: W3C TRACE CONTEXT (traceparent & baggage)
// ============================================================================

/**
 * @brief Represents a W3C Trace Context header (traceparent)
 * Specification: https://www.w3.org/TR/trace-context/
 * Wire format: version (2 hex) - trace_id (32 hex) - parent_id (16 hex) - trace_flags (2 hex)
 * Total string length: 55 characters.
 */
struct TraceContext {
    uint8_t version{0x00};
    std::string trace_id;   // 16 bytes = 32 hex characters
    std::string parent_id;  // 8 bytes  = 16 hex characters (span_id)
    uint8_t trace_flags{0x01}; // 0x01 = sampled

    static std::string to_hex(const uint8_t* data, size_t len) {
        std::ostringstream oss;
        for (size_t i = 0; i < len; ++i) {
            oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(data[i]);
        }
        return oss.str();
    }

    static TraceContext generate_root(bool sampled = true) {
        thread_local std::mt19937_64 rng(std::random_device{}() ^ 
            static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
        uint8_t tid[16];
        uint8_t sid[8];
        for (int i = 0; i < 16; ++i) tid[i] = static_cast<uint8_t>(rng() & 0xFF);
        for (int i = 0; i < 8; ++i) sid[i] = static_cast<uint8_t>(rng() & 0xFF);
        if (tid[0] == 0) tid[0] = 0x01;
        if (sid[0] == 0) sid[0] = 0x01;

        TraceContext ctx;
        ctx.version = 0x00;
        ctx.trace_id = to_hex(tid, 16);
        ctx.parent_id = to_hex(sid, 8);
        ctx.trace_flags = sampled ? 0x01 : 0x00;
        return ctx;
    }

    TraceContext create_child_span() const {
        thread_local std::mt19937_64 rng(std::random_device{}() ^ 
            static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
        uint8_t sid[8];
        for (int i = 0; i < 8; ++i) sid[i] = static_cast<uint8_t>(rng() & 0xFF);
        if (sid[0] == 0) sid[0] = 0x01;

        TraceContext child;
        child.version = this->version;
        child.trace_id = this->trace_id;
        child.parent_id = to_hex(sid, 8);
        child.trace_flags = this->trace_flags;
        return child;
    }

    std::string to_traceparent_header() const {
        std::ostringstream oss;
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(version)
            << "-" << trace_id << "-" << parent_id << "-"
            << std::setw(2) << std::setfill('0') << static_cast<int>(trace_flags);
        return oss.str();
    }

    static std::optional<TraceContext> parse_traceparent(std::string_view header) {
        if (header.size() != 55) return std::nullopt;
        if (header[2] != '-' || header[35] != '-' || header[52] != '-') return std::nullopt;

        TraceContext ctx;
        try {
            ctx.version = static_cast<uint8_t>(std::stoul(std::string(header.substr(0, 2)), nullptr, 16));
            ctx.trace_id = std::string(header.substr(3, 32));
            ctx.parent_id = std::string(header.substr(36, 16));
            ctx.trace_flags = static_cast<uint8_t>(std::stoul(std::string(header.substr(53, 2)), nullptr, 16));
            return ctx;
        } catch (...) {
            return std::nullopt;
        }
    }
};

// ============================================================================
// 2. HARDWARE-ALIGNED BACKEND NODE (alignas(64))
// ============================================================================

/**
 * @brief Represents an upstream server endpoint with mechanical sympathy.
 * Cache line padding (64 bytes) prevents false sharing invalidation storms
 * between concurrent worker threads sampling and modifying node metrics.
 */
struct alignas(64) BackendNode {
    uint32_t id{0};
    std::string name;
    int32_t configured_weight{1};

    // --- CACHE LINE 1: High-Frequency Active Requests (Read/Write) ---
    alignas(64) std::atomic<int64_t> active_requests{0};

    // --- CACHE LINE 2: Latency EWMA & Peak State ---
    alignas(64) std::atomic<double> peak_latency_ms{5.0};
    std::atomic<double> ewma_latency_ms{5.0};
    std::atomic<int64_t> last_update_ns{0};

    // --- CACHE LINE 3: Outlier Detection & Ejection Circuit ---
    alignas(64) std::atomic<uint32_t> consecutive_5xx{0};
    std::atomic<bool> is_ejected{false};
    std::atomic<int64_t> ejected_until_ns{0};
    std::atomic<uint32_t> ejection_count{0};

    // --- CACHE LINE 4: Telemetry Aggregates ---
    alignas(64) std::atomic<uint64_t> total_routed{0};
    std::atomic<uint64_t> total_success{0};
    std::atomic<uint64_t> total_5xx{0};

    // Simulated physical characteristics for benchmark crucible
    double base_latency_ms{5.0};
    double jitter_amplitude_ms{0.0};
    double failure_rate{0.0};
    bool is_straggler{false};

    // Smooth Weighted Round-Robin dynamic state
    std::atomic<int32_t> current_weight{0};
    std::atomic<int32_t> effective_weight{1};

    BackendNode(uint32_t id_, std::string name_, double base_lat, double jitter, 
                double fail_rate, bool straggler, int32_t weight = 1)
        : id(id_), name(std::move(name_)), configured_weight(weight),
          base_latency_ms(base_lat), jitter_amplitude_ms(jitter), 
          failure_rate(fail_rate), is_straggler(straggler),
          effective_weight(weight) {
        last_update_ns.store(std::chrono::steady_clock::now().time_since_epoch().count());
    }

    /**
     * @brief Computes P2C load-weighted score using Peak-EWMA and active requests.
     * Score = EffectivePeakLatency * (ActiveRequests + 1)
     * EffectivePeak decays exponentially towards EWMA baseline with half-life tau.
     */
    double compute_p2c_score(int64_t now_ns, double tau_ns) const {
        int64_t last_ns = last_update_ns.load(std::memory_order_relaxed);
        int64_t delta_ns = now_ns > last_ns ? (now_ns - last_ns) : 0;

        double current_peak = peak_latency_ms.load(std::memory_order_relaxed);
        double current_ewma = ewma_latency_ms.load(std::memory_order_relaxed);

        // Exponential decay towards current EWMA: Peak(t) = EWMA + (Peak - EWMA) * e^(-dt / tau)
        double decay = std::exp(-static_cast<double>(delta_ns) / tau_ns);
        double effective_peak = current_ewma + (current_peak - current_ewma) * decay;
        if (effective_peak < 0.1) effective_peak = 0.1;

        int64_t inflight = active_requests.load(std::memory_order_relaxed);
        if (inflight < 0) inflight = 0;

        // Mitzenmacher queue factor: penalize each inflight request linearly
        return effective_peak * static_cast<double>(inflight + 1);
    }

    /**
     * @brief Updates latency EWMA, peak latency, and outlier failure state on RPC completion.
     */
    void record_completion(double latency_ms, bool is_error, int64_t now_ns, double tau_ns,
                           uint32_t max_consecutive_5xx, double base_ejection_ms,
                           std::atomic<uint32_t>& global_ejected_count, uint32_t max_ejectable) {
        // Decrement inflight request counter
        active_requests.fetch_sub(1, std::memory_order_relaxed);

        // Update latency Peak and EWMA using exponential decay
        int64_t last_ns = last_update_ns.exchange(now_ns, std::memory_order_relaxed);
        int64_t delta_ns = now_ns > last_ns ? (now_ns - last_ns) : 0;
        double alpha = 1.0 - std::exp(-static_cast<double>(delta_ns) / tau_ns);
        if (alpha < 0.05) alpha = 0.05;
        if (alpha > 1.0) alpha = 1.0;

        double old_ewma = ewma_latency_ms.load(std::memory_order_relaxed);
        double new_ewma = alpha * latency_ms + (1.0 - alpha) * old_ewma;
        ewma_latency_ms.store(new_ewma, std::memory_order_relaxed);

        double old_peak = peak_latency_ms.load(std::memory_order_relaxed);
        if (latency_ms >= old_peak) {
            peak_latency_ms.store(latency_ms, std::memory_order_relaxed);
        } else {
            // Decay peak towards new EWMA
            double decayed_peak = new_ewma + (old_peak - new_ewma) * (1.0 - alpha);
            peak_latency_ms.store(std::max(decayed_peak, latency_ms), std::memory_order_relaxed);
        }

        // Outlier detection state machine
        if (is_error) {
            total_5xx.fetch_add(1, std::memory_order_relaxed);
            uint32_t errors = consecutive_5xx.fetch_add(1, std::memory_order_relaxed) + 1;

            if (errors >= max_consecutive_5xx && !is_ejected.load(std::memory_order_relaxed)) {
                // Enforce max ejection percentage constraint
                uint32_t current_ejected = global_ejected_count.load(std::memory_order_relaxed);
                while (current_ejected < max_ejectable) {
                    if (global_ejected_count.compare_exchange_weak(current_ejected, current_ejected + 1,
                                                                   std::memory_order_relaxed)) {
                        is_ejected.store(true, std::memory_order_release);
                        uint32_t count = ejection_count.fetch_add(1, std::memory_order_relaxed) + 1;
                        // Exponential backoff: base * 2^(count-1), capped at 32x
                        double multiplier = std::min(32.0, std::pow(2.0, static_cast<double>(count - 1)));
                        int64_t duration_ns = static_cast<int64_t>(base_ejection_ms * multiplier * 1e6);
                        ejected_until_ns.store(now_ns + duration_ns, std::memory_order_release);
                        break;
                    }
                }
            }
        } else {
            total_success.fetch_add(1, std::memory_order_relaxed);
            consecutive_5xx.store(0, std::memory_order_relaxed);
        }
    }

    /**
     * @brief Evaluates ejection timeout and handles re-admission to healthy pool.
     */
    bool check_and_update_health(int64_t now_ns, std::atomic<uint32_t>& global_ejected_count) {
        if (!is_ejected.load(std::memory_order_relaxed)) {
            return true;
        }
        int64_t until_ns = ejected_until_ns.load(std::memory_order_relaxed);
        if (now_ns >= until_ns) {
            bool expected = true;
            if (is_ejected.compare_exchange_strong(expected, false, std::memory_order_acq_rel)) {
                consecutive_5xx.store(0, std::memory_order_relaxed);
                global_ejected_count.fetch_sub(1, std::memory_order_relaxed);
                return true;
            }
        }
        return false;
    }

    /**
     * @brief Simulates physical RPC dispatch and returns {latency_ms, is_5xx}.
     */
    std::pair<double, bool> execute_request() {
        thread_local std::mt19937_64 rng(std::random_device{}() ^ 
            static_cast<uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::uniform_real_distribution<double> dist_01(0.0, 1.0);

        // Simulate 5xx failure
        if (failure_rate > 0.0 && dist_01(rng) < failure_rate) {
            std::this_thread::sleep_for(std::chrono::microseconds(50));
            return {25.0, true};
        }

        // Simulate normal latency vs tail-straggler spike
        double lat = base_latency_ms;
        if (is_straggler) {
            // Straggler periodically suffers from GC pause or resource starvation
            if (dist_01(rng) < 0.35) {
                lat += 60.0 + dist_01(rng) * 60.0; // 60ms - 120ms spike
            } else {
                lat += dist_01(rng) * 5.0;
            }
        } else {
            lat += dist_01(rng) * jitter_amplitude_ms;
        }

        // Micro-scaled execution delay (1ms simulated = 2 microseconds actual sleep)
        std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int64_t>(lat * 2)));
        return {lat, false};
    }
};

// ============================================================================
// 3. LOAD BALANCING ALGORITHMS
// ============================================================================

struct BenchmarkResult {
    std::string algorithm_name;
    double elapsed_seconds{0.0};
    uint64_t total_requests{0};
    uint64_t total_errors{0};
    double throughput_rps{0.0};
    double p50_ms{0.0};
    double p90_ms{0.0};
    double p95_ms{0.0};
    double p99_ms{0.0};
    double p999_ms{0.0};
    double max_ms{0.0};
    double straggler_request_fraction{0.0};
    double load_stddev{0.0};
};

/**
 * @brief Evaluates Standard Round-Robin load balancing under concurrent load.
 */
BenchmarkResult run_round_robin_benchmark(std::vector<std::unique_ptr<BackendNode>>& nodes,
                                          uint64_t total_requests, size_t num_threads) {
    std::atomic<uint64_t> request_counter{0};
    std::atomic<uint64_t> rr_index{0};
    std::atomic<uint64_t> total_errors{0};

    std::vector<std::vector<double>> per_thread_latencies(num_threads);
    for (auto& v : per_thread_latencies) v.reserve(total_requests / num_threads + 500);

    auto start_time = std::chrono::steady_clock::now();
    std::vector<std::thread> workers;

    for (size_t t = 0; t < num_threads; ++t) {
        workers.emplace_back([&, t]() {
            auto& lat_vec = per_thread_latencies[t];
            while (true) {
                uint64_t req_id = request_counter.fetch_add(1, std::memory_order_relaxed);
                if (req_id >= total_requests) break;

                // Circular modulo dispatch
                uint64_t idx = rr_index.fetch_add(1, std::memory_order_relaxed) % nodes.size();
                auto& backend = *nodes[idx];
                backend.total_routed.fetch_add(1, std::memory_order_relaxed);

                auto [lat, is_err] = backend.execute_request();
                lat_vec.push_back(lat);
                if (is_err) {
                    total_errors.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }

    for (auto& w : workers) w.join();
    auto end_time = std::chrono::steady_clock::now();

    std::vector<double> all_latencies;
    all_latencies.reserve(total_requests);
    for (const auto& v : per_thread_latencies) {
        all_latencies.insert(all_latencies.end(), v.begin(), v.end());
    }
    std::sort(all_latencies.begin(), all_latencies.end());

    BenchmarkResult res;
    res.algorithm_name = "Round-Robin (Blind)";
    res.total_requests = total_requests;
    res.total_errors = total_errors.load();
    res.elapsed_seconds = std::chrono::duration<double>(end_time - start_time).count();
    res.throughput_rps = total_requests / res.elapsed_seconds;

    if (!all_latencies.empty()) {
        res.p50_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.50)];
        res.p90_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.90)];
        res.p95_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.95)];
        res.p99_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.99)];
        res.p999_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.999)];
        res.max_ms = all_latencies.back();
    }

    uint64_t straggler_reqs = 0;
    for (const auto& node : nodes) {
        if (node->is_straggler) {
            straggler_reqs += node->total_routed.load();
        }
    }
    res.straggler_request_fraction = static_cast<double>(straggler_reqs) / total_requests;

    double mean_load = static_cast<double>(total_requests) / nodes.size();
    double sum_sq_diff = 0.0;
    for (const auto& node : nodes) {
        double diff = static_cast<double>(node->total_routed.load()) - mean_load;
        sum_sq_diff += diff * diff;
    }
    res.load_stddev = std::sqrt(sum_sq_diff / nodes.size());

    return res;
}

/**
 * @brief Demonstrates Smooth Weighted Round-Robin (SWRR, Nginx algorithm).
 */
void demonstrate_smooth_weighted_round_robin() {
    std::cout << "\n========================================================================================\n";
    std::cout << "          SMOOTH WEIGHTED ROUND-ROBIN (SWRR - NGINX ALGORITHM) DEMO\n";
    std::cout << "========================================================================================\n";

    struct SWRRNode {
        std::string name;
        int weight;
        int current_weight{0};
    };

    std::vector<SWRRNode> pool = {
        {"Backend A (Weight 4)", 4, 0},
        {"Backend B (Weight 2)", 2, 0},
        {"Backend C (Weight 1)", 1, 0}
    };

    int total_weight = 0;
    for (const auto& n : pool) total_weight += n.weight;

    std::cout << "Configured Weights: A=4, B=2, C=1 | Total Weight Sum = " << total_weight << "\n\n";
    std::cout << std::left << std::setw(8) << "Step"
              << std::setw(22) << "Weights Before (+W)"
              << std::setw(15) << "Selected Node"
              << std::setw(25) << "Weights After (-Total)" << "\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

    for (int step = 1; step <= total_weight; ++step) {
        // Step 1: current_weight += weight for all nodes
        for (auto& n : pool) {
            n.current_weight += n.weight;
        }

        std::ostringstream before_ss;
        before_ss << "(" << pool[0].current_weight << ", " << pool[1].current_weight << ", " << pool[2].current_weight << ")";

        // Step 2: Pick node with maximum current_weight
        auto best_it = std::max_element(pool.begin(), pool.end(), [](const SWRRNode& a, const SWRRNode& b) {
            return a.current_weight < b.current_weight;
        });

        std::string selected = best_it->name.substr(0, 9);

        // Step 3: best_node.current_weight -= total_weight
        best_it->current_weight -= total_weight;

        std::ostringstream after_ss;
        after_ss << "(" << pool[0].current_weight << ", " << pool[1].current_weight << ", " << pool[2].current_weight << ")";

        std::cout << std::left << std::setw(8) << step
                  << std::setw(22) << before_ss.str()
                  << std::setw(15) << selected
                  << std::setw(25) << after_ss.str() << "\n";
    }
    std::cout << "Smooth Interleaving Result: Notice that requests to A are smoothly distributed (A, B, A, C, A, B, A),\n";
    std::cout << "preventing bursty clustering on Backend A while strictly honoring the 4:2:1 capacity ratio.\n";
}

/**
 * @brief Evaluates P2C Peak-EWMA load balancing with Envoy Outlier Detection.
 */
BenchmarkResult run_p2c_peak_ewma_benchmark(std::vector<std::unique_ptr<BackendNode>>& nodes,
                                            uint64_t total_requests, size_t num_threads,
                                            double tau_ns, uint32_t max_consecutive_5xx,
                                            double base_ejection_ms, double panic_threshold,
                                            uint32_t max_ejectable) {
    std::atomic<uint64_t> request_counter{0};
    std::atomic<uint32_t> global_ejected_count{0};
    std::atomic<uint64_t> total_errors{0};

    std::vector<std::vector<double>> per_thread_latencies(num_threads);
    for (auto& v : per_thread_latencies) v.reserve(total_requests / num_threads + 500);

    auto start_time = std::chrono::steady_clock::now();
    std::vector<std::thread> workers;

    for (size_t t = 0; t < num_threads; ++t) {
        workers.emplace_back([&, t]() {
            thread_local std::mt19937_64 rng(std::random_device{}() ^ 
                (static_cast<uint64_t>(t + 1) * 0x9E3779B97F4A7C15ULL));
            std::uniform_int_distribution<size_t> dist_node(0, nodes.size() - 1);
            auto& lat_vec = per_thread_latencies[t];

            while (true) {
                uint64_t req_id = request_counter.fetch_add(1, std::memory_order_relaxed);
                if (req_id >= total_requests) break;

                int64_t now_ns = std::chrono::steady_clock::now().time_since_epoch().count();

                // Check Envoy panic threshold invariant: healthy fraction < panic_threshold
                uint32_t ejected = global_ejected_count.load(std::memory_order_relaxed);
                double healthy_fraction = static_cast<double>(nodes.size() - ejected) / nodes.size();
                bool panic_mode = (healthy_fraction < panic_threshold);

                // Sample 2 random distinct backends uniformly (P2C)
                size_t idx1 = dist_node(rng);
                size_t idx2 = dist_node(rng);
                while (idx2 == idx1) {
                    idx2 = dist_node(rng);
                }

                auto* b1 = nodes[idx1].get();
                auto* b2 = nodes[idx2].get();

                // Periodic health/re-entry check
                bool b1_healthy = b1->check_and_update_health(now_ns, global_ejected_count);
                bool b2_healthy = b2->check_and_update_health(now_ns, global_ejected_count);

                BackendNode* chosen = nullptr;

                if (!panic_mode) {
                    if (b1_healthy && !b2_healthy) {
                        chosen = b1;
                    } else if (!b1_healthy && b2_healthy) {
                        chosen = b2;
                    } else if (!b1_healthy && !b2_healthy) {
                        // Both ejected, pick lowest score
                        chosen = (b1->compute_p2c_score(now_ns, tau_ns) <= b2->compute_p2c_score(now_ns, tau_ns)) ? b1 : b2;
                    } else {
                        // Both healthy: compare P2C Peak-EWMA scores
                        double score1 = b1->compute_p2c_score(now_ns, tau_ns);
                        double score2 = b2->compute_p2c_score(now_ns, tau_ns);
                        chosen = (score1 <= score2) ? b1 : b2;
                    }
                } else {
                    // Panic mode active: route across all backends to prevent domino overload
                    double score1 = b1->compute_p2c_score(now_ns, tau_ns);
                    double score2 = b2->compute_p2c_score(now_ns, tau_ns);
                    chosen = (score1 <= score2) ? b1 : b2;
                }

                // Increment inflight request counter
                chosen->active_requests.fetch_add(1, std::memory_order_relaxed);
                chosen->total_routed.fetch_add(1, std::memory_order_relaxed);

                // Execute request
                auto [lat, is_err] = chosen->execute_request();
                lat_vec.push_back(lat);

                // Record RPC completion telemetry
                int64_t comp_ns = std::chrono::steady_clock::now().time_since_epoch().count();
                chosen->record_completion(lat, is_err, comp_ns, tau_ns, max_consecutive_5xx,
                                          base_ejection_ms, global_ejected_count, max_ejectable);

                if (is_err) {
                    total_errors.fetch_add(1, std::memory_order_relaxed);
                }
            }
        });
    }

    for (auto& w : workers) w.join();
    auto end_time = std::chrono::steady_clock::now();

    std::vector<double> all_latencies;
    all_latencies.reserve(total_requests);
    for (const auto& v : per_thread_latencies) {
        all_latencies.insert(all_latencies.end(), v.begin(), v.end());
    }
    std::sort(all_latencies.begin(), all_latencies.end());

    BenchmarkResult res;
    res.algorithm_name = "P2C Peak-EWMA + Outlier Det";
    res.total_requests = total_requests;
    res.total_errors = total_errors.load();
    res.elapsed_seconds = std::chrono::duration<double>(end_time - start_time).count();
    res.throughput_rps = total_requests / res.elapsed_seconds;

    if (!all_latencies.empty()) {
        res.p50_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.50)];
        res.p90_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.90)];
        res.p95_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.95)];
        res.p99_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.99)];
        res.p999_ms = all_latencies[static_cast<size_t>(all_latencies.size() * 0.999)];
        res.max_ms = all_latencies.back();
    }

    uint64_t straggler_reqs = 0;
    for (const auto& node : nodes) {
        if (node->is_straggler) {
            straggler_reqs += node->total_routed.load();
        }
    }
    res.straggler_request_fraction = static_cast<double>(straggler_reqs) / total_requests;

    double mean_load = static_cast<double>(total_requests) / nodes.size();
    double sum_sq_diff = 0.0;
    for (const auto& node : nodes) {
        double diff = static_cast<double>(node->total_routed.load()) - mean_load;
        sum_sq_diff += diff * diff;
    }
    res.load_stddev = std::sqrt(sum_sq_diff / nodes.size());

    return res;
}

// ============================================================================
// 4. MAIN BENCHMARK ORCHESTRATION & TELEMETRY AUDIT
// ============================================================================

int main() {
    std::cout << "========================================================================================\n";
    std::cout << "         DAY 37 LAB: P2C PEAK-EWMA LOAD BALANCER & ENVOY OUTLIER DETECTION\n";
    std::cout << "========================================================================================\n\n";

    // 1. Audit Distributed Tracing Header Propagation
    std::cout << "[Step 1] Auditing W3C Trace Context Header Generation & Parsing:\n";
    auto root_trace = TraceContext::generate_root(true);
    std::cout << "  Root Span Wire Header:    " << root_trace.to_traceparent_header() << "\n";
    auto child_trace = root_trace.create_child_span();
    std::cout << "  Child Span Wire Header:   " << child_trace.to_traceparent_header() << "\n";

    auto parsed_opt = TraceContext::parse_traceparent(child_trace.to_traceparent_header());
    if (parsed_opt.has_value()) {
        std::cout << "  Parsed Successfully:      TraceID=" << parsed_opt->trace_id 
                  << " ParentSpanID=" << parsed_opt->parent_id 
                  << " Flags=" << static_cast<int>(parsed_opt->trace_flags) << "\n";
    }
    std::cout << "\n";

    // 2. Demonstrate Smooth Weighted Round-Robin
    demonstrate_smooth_weighted_round_robin();

    // 3. Multi-Threaded Crucible Simulation Setup
    const size_t NUM_NODES = 50;
    const uint64_t NUM_REQS = 50000;
    const size_t NUM_THREADS = 8;

    std::cout << "\n========================================================================================\n";
    std::cout << "          MULTI-THREADED HIGH-CONCURRENCY LOAD BALANCING BENCHMARK\n";
    std::cout << "========================================================================================\n";
    std::cout << "Cluster Configuration:\n";
    std::cout << "  • Total Backends:        " << NUM_NODES << "\n";
    std::cout << "  • Nominal Backends (45): 5.0ms base latency, +/- 2.0ms jitter\n";
    std::cout << "  • Straggler Nodes (3):   JVM GC / Noisy Neighbor (spiking to 60-120ms)\n";
    std::cout << "  • Faulty Nodes (2):      40% 5xx gateway error rate\n";
    std::cout << "  • Concurrency:           " << NUM_THREADS << " worker threads pumping " << NUM_REQS << " requests\n";
    std::cout << "  • Outlier Detection:     5 consecutive 5xx errors -> Ejection with 100ms base timer\n";
    std::cout << "  • Max Ejection Limit:    20% of pool (10 nodes maximum)\n";
    std::cout << "  • Panic Threshold:       50% healthy pool minimum\n";
    std::cout << "----------------------------------------------------------------------------------------\n\n";

    auto create_test_pool = []() {
        std::vector<std::unique_ptr<BackendNode>> nodes;
        for (size_t i = 0; i < NUM_NODES; ++i) {
            std::string name = "backend-" + std::to_string(i + 1);
            if (i < 3) {
                // 3 Latency Stragglers
                nodes.push_back(std::make_unique<BackendNode>(i, name, 5.0, 2.0, 0.0, true));
            } else if (i >= 3 && i < 5) {
                // 2 Faulty Nodes throwing 5xx errors
                nodes.push_back(std::make_unique<BackendNode>(i, name, 5.0, 2.0, 0.40, false));
            } else {
                // 45 Healthy Nodes
                nodes.push_back(std::make_unique<BackendNode>(i, name, 5.0, 2.0, 0.0, false));
            }
        }
        return nodes;
    };

    // Run Round-Robin Baseline
    std::cout << "Executing Benchmark: Blind Round-Robin...\n";
    auto nodes_rr = create_test_pool();
    auto res_rr = run_round_robin_benchmark(nodes_rr, NUM_REQS, NUM_THREADS);

    // Run P2C Peak-EWMA with Outlier Detection
    std::cout << "Executing Benchmark: Power-of-Two-Choices (P2C) Peak-EWMA + Outlier Detection...\n";
    auto nodes_p2c = create_test_pool();
    double tau_ns = 250.0 * 1e6; // 250ms decay half-life
    auto res_p2c = run_p2c_peak_ewma_benchmark(nodes_p2c, NUM_REQS, NUM_THREADS, tau_ns, 
                                               5, 100.0, 0.50, 10);

    // Output Comparative Table
    std::cout << "\n========================================================================================\n";
    std::cout << "                       CRUCIBLE BENCHMARK AUDIT REPORT\n";
    std::cout << "========================================================================================\n";
    std::cout << std::left << std::setw(30) << "Architectural Metric" 
              << std::setw(30) << "Round-Robin (Blind)" 
              << std::setw(30) << "P2C Peak-EWMA + Outlier" << "\n";
    std::cout << "----------------------------------------------------------------------------------------\n";
    std::cout << std::left << std::setw(30) << "Total Requests" << std::setw(30) << res_rr.total_requests << std::setw(30) << res_p2c.total_requests << "\n";
    std::cout << std::left << std::setw(30) << "Client 5xx Errors" << std::setw(30) << res_rr.total_errors << std::setw(30) << res_p2c.total_errors << "\n";
    std::cout << std::left << std::setw(30) << "Error Rate (%)" 
              << std::setw(30) << std::fixed << std::setprecision(3) << (static_cast<double>(res_rr.total_errors) / res_rr.total_requests * 100.0)
              << std::setw(30) << (static_cast<double>(res_p2c.total_errors) / res_p2c.total_requests * 100.0) << "\n";
    std::cout << std::left << std::setw(30) << "Throughput (RPS)" << std::setw(30) << std::fixed << std::setprecision(1) << res_rr.throughput_rps << std::setw(30) << res_p2c.throughput_rps << "\n";
    std::cout << std::left << std::setw(30) << "Latency P50 (ms)" << std::setw(30) << std::setprecision(2) << res_rr.p50_ms << std::setw(30) << res_p2c.p50_ms << "\n";
    std::cout << std::left << std::setw(30) << "Latency P90 (ms)" << std::setw(30) << res_rr.p90_ms << std::setw(30) << res_p2c.p90_ms << "\n";
    std::cout << std::left << std::setw(30) << "Latency P95 (ms)" << std::setw(30) << res_rr.p95_ms << std::setw(30) << res_p2c.p95_ms << "\n";
    std::cout << std::left << std::setw(30) << "Latency P99 (ms)" << std::setw(30) << res_rr.p99_ms << std::setw(30) << res_p2c.p99_ms << "\n";
    std::cout << std::left << std::setw(30) << "Latency P99.9 (ms)" << std::setw(30) << res_rr.p999_ms << std::setw(30) << res_p2c.p999_ms << "\n";
    std::cout << std::left << std::setw(30) << "Max Latency (ms)" << std::setw(30) << res_rr.max_ms << std::setw(30) << res_p2c.max_ms << "\n";
    std::cout << std::left << std::setw(30) << "Straggler Traffic (%)" 
              << std::setw(30) << (res_rr.straggler_request_fraction * 100.0)
              << std::setw(30) << (res_p2c.straggler_request_fraction * 100.0) << "\n";
    std::cout << std::left << std::setw(30) << "Load Distribution StdDev" 
              << std::setw(30) << res_rr.load_stddev 
              << std::setw(30) << res_p2c.load_stddev << "\n";
    std::cout << "========================================================================================\n\n";

    std::cout << "Key Architectural Findings:\n";
    std::cout << "  1. Outlier Ejection reduced client-perceived 5xx errors by " 
              << std::setprecision(1) << ((1.0 - static_cast<double>(res_p2c.total_errors) / std::max<uint64_t>(1, res_rr.total_errors)) * 100.0) << "%.\n";
    std::cout << "  2. P2C Peak-EWMA collapsed P99 tail latency from " 
              << res_rr.p99_ms << "ms down to " << res_p2c.p99_ms << "ms by dynamically avoiding stragglers.\n";
    std::cout << "  3. Traffic routed to degraded straggler nodes dropped from " 
              << std::setprecision(2) << (res_rr.straggler_request_fraction * 100.0) << "% down to " 
              << (res_p2c.straggler_request_fraction * 100.0) << "% without central lock contention.\n";
    std::cout << "========================================================================================\n";

    return 0;
}
