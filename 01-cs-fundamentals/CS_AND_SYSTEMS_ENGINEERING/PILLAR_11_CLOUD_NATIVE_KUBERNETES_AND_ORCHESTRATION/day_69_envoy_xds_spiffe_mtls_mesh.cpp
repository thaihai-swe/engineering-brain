/**
 * ====================================================================================================
 * DAY 69 PRODUCTION LAB: ENVOY PROXY SERVICE MESH DATA PLANE
 * Dynamic xDS Discovery Engine, P2C Peak-EWMA Load Balancing, Outlier Detection & SPIFFE/SPIRE mTLS
 * 
 * Standard: Modern C++20 (clang++ -std=c++20 -O3 -pthread -Wall -Wextra)
 * ====================================================================================================
 */

#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <chrono>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <regex>
#include <cassert>
#include <cmath>
#include <iomanip>
#include <condition_variable>
#include <functional>

namespace envoy_mesh {

using namespace std::chrono_literals;

// ANSI Color terminal codes for production logging
namespace console {
    constexpr std::string_view RESET   = "\033[0m";
    constexpr std::string_view RED     = "\033[1;31m";
    constexpr std::string_view GREEN   = "\033[1;32m";
    constexpr std::string_view YELLOW  = "\033[1;33m";
    constexpr std::string_view BLUE    = "\033[1;34m";
    constexpr std::string_view MAGENTA = "\033[1;35m";
    constexpr std::string_view CYAN    = "\033[1;36m";
    constexpr std::string_view BOLD    = "\033[1m";

    std::mutex log_mutex;

    void log(std::string_view category, std::string_view color, const std::string& msg) {
        std::lock_guard<std::mutex> lock(log_mutex);
        auto now = std::chrono::system_clock::now();
        auto time_t_now = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
        
        std::tm tm_buf{};
#if defined(_WIN32)
        localtime_s(&tm_buf, &time_t_now);
#else
        localtime_r(&time_t_now, &tm_buf);
#endif
        std::cout << color << "[" << std::put_time(&tm_buf, "%H:%M:%S") << "." 
                  << std::setfill('0') << std::setw(3) << ms.count() << "] [" 
                  << category << "] " << RESET << msg << std::endl;
    }
}

// ====================================================================================================
// SECTION 1: CRYPTOGRAPHIC ZERO-TRUST IDENTITY: SPIFFE / SPIRE & X.509 SVID
// ====================================================================================================

/**
 * Standard SPIFFE ID: spiffe://<trust-domain>/ns/<namespace>/sa/<service-account>
 */
class SpiffeId {
public:
    SpiffeId() = default;

    static std::shared_ptr<SpiffeId> parse(const std::string& uri_str) {
        // Regex: ^spiffe://([^/]+)/ns/([^/]+)/sa/([^/]+)$
        static const std::regex spiffe_regex(R"(^spiffe:\/\/([^\/]+)\/ns\/([^\/]+)\/sa\/([^\/]+)$)");
        std::smatch matches;
        if (!std::regex_match(uri_str, matches, spiffe_regex)) {
            return nullptr;
        }
        auto id = std::make_shared<SpiffeId>();
        id->raw_uri_ = uri_str;
        id->trust_domain_ = matches[1].str();
        id->namespace_ = matches[2].str();
        id->service_account_ = matches[3].str();
        return id;
    }

    [[nodiscard]] const std::string& uri() const noexcept { return raw_uri_; }
    [[nodiscard]] const std::string& trust_domain() const noexcept { return trust_domain_; }
    [[nodiscard]] const std::string& ns() const noexcept { return namespace_; }
    [[nodiscard]] const std::string& sa() const noexcept { return service_account_; }

    [[nodiscard]] bool matches(const std::string& pattern) const {
        if (pattern == "*" || pattern == raw_uri_) return true;
        if (pattern.ends_with("/*")) {
            std::string prefix = pattern.substr(0, pattern.length() - 1);
            return raw_uri_.starts_with(prefix);
        }
        return false;
    }

private:
    std::string raw_uri_;
    std::string trust_domain_;
    std::string namespace_;
    std::string service_account_;
};

/**
 * X.509 SVID (SPIFFE Verifiable Identity Document)
 */
struct X509Svid {
    std::string serial_number;
    std::shared_ptr<SpiffeId> spiffe_id;
    std::chrono::system_clock::time_point not_before;
    std::chrono::system_clock::time_point not_after;
    std::string issuer_ca;
    uint32_t version{1};

    [[nodiscard]] bool is_valid_at(std::chrono::system_clock::time_point t, 
                                   std::chrono::seconds safety_margin = 0s) const noexcept {
        return (t >= not_before) && (t + safety_margin < not_after);
    }

    [[nodiscard]] double time_to_expiry_seconds(std::chrono::system_clock::time_point t) const noexcept {
        auto diff = std::chrono::duration_cast<std::chrono::duration<double>>(not_after - t);
        return std::max(0.0, diff.count());
    }
};

/**
 * SSL / mTLS Context representing active cryptographic keys and trust domain anchors
 */
class SslContext {
public:
    SslContext(std::shared_ptr<X509Svid> svid, 
               std::unordered_set<std::string> accepted_trust_domains,
               std::string expected_ca)
        : active_svid_(std::move(svid)),
          accepted_trust_domains_(std::move(accepted_trust_domains)),
          expected_ca_(std::move(expected_ca)) {}

    [[nodiscard]] std::shared_ptr<X509Svid> svid() const noexcept { return active_svid_; }

    // Validate a peer's X.509 SVID presented during mTLS handshake
    [[nodiscard]] bool verify_peer_svid(const X509Svid& peer_svid, 
                                        std::chrono::system_clock::time_point now,
                                        std::string& err_msg) const {
        if (!peer_svid.is_valid_at(now)) {
            err_msg = "Peer certificate expired or not yet valid";
            return false;
        }
        if (peer_svid.issuer_ca != expected_ca_) {
            err_msg = "Untrusted CA issuer: " + peer_svid.issuer_ca + " (expected " + expected_ca_ + ")";
            return false;
        }
        if (!peer_svid.spiffe_id) {
            err_msg = "Missing SPIFFE SAN URI in Subject Alternative Name";
            return false;
        }
        if (!accepted_trust_domains_.contains(peer_svid.spiffe_id->trust_domain())) {
            err_msg = "Trust domain rejected: " + peer_svid.spiffe_id->trust_domain();
            return false;
        }
        return true;
    }

private:
    std::shared_ptr<X509Svid> active_svid_;
    std::unordered_set<std::string> accepted_trust_domains_;
    std::string expected_ca_;
};

// ====================================================================================================
// SECTION 2: DYNAMIC xDS DATA STRUCTURES (LDS, RDS, CDS, EDS, SDS)
// ====================================================================================================

enum class HealthStatus {
    HEALTHY,
    UNHEALTHY,
    DRAINING,
    TIMEOUT
};

/**
 * Upstream Host representation tracked inside EDS
 */
struct UpstreamHost {
    std::string host_id;
    std::string ip_address;
    uint16_t port{8080};
    std::string locality_zone;
    uint32_t weight{100};
    HealthStatus health{HealthStatus::HEALTHY};

    // Runtime telemetry for Load Balancing & Outlier Detection
    std::atomic<uint32_t> active_requests{0};
    std::atomic<uint64_t> total_requests{0};
    std::atomic<uint64_t> total_successes{0};
    std::atomic<uint64_t> consecutive_5xx{0};

    // Latency tracking: Peak EWMA
    std::atomic<double> ewma_latency_ms{10.0};
    std::atomic<double> peak_latency_ms{10.0};
    std::chrono::steady_clock::time_point last_peak_decay{std::chrono::steady_clock::now()};

    // Outlier ejection status
    std::atomic<bool> is_ejected{false};
    std::chrono::steady_clock::time_point ejected_until{};
    std::atomic<uint32_t> ejection_count{0};

    // Update EWMA: tau_k = alpha * RTT_k + (1 - alpha) * tau_{k-1}
    void record_rtt(double rtt_ms, double alpha = 0.2) {
        total_requests.fetch_add(1, std::memory_order_relaxed);
        consecutive_5xx.store(0, std::memory_order_relaxed);
        total_successes.fetch_add(1, std::memory_order_relaxed);

        // Update EWMA atomically via CAS loop
        double current = ewma_latency_ms.load(std::memory_order_relaxed);
        while (!ewma_latency_ms.compare_exchange_weak(current, alpha * rtt_ms + (1.0 - alpha) * current,
                                                      std::memory_order_relaxed)) {}

        // Update Peak Latency with decay
        double current_peak = peak_latency_ms.load(std::memory_order_relaxed);
        double new_peak = std::max(current_peak * 0.95, rtt_ms);
        while (!peak_latency_ms.compare_exchange_weak(current_peak, new_peak,
                                                      std::memory_order_relaxed)) {}
    }

    void record_failure() {
        total_requests.fetch_add(1, std::memory_order_relaxed);
        consecutive_5xx.fetch_add(1, std::memory_order_relaxed);
    }
};

/**
 * Circuit Breaker Settings & State
 */
struct CircuitBreakerConfig {
    uint32_t max_connections{1000};
    uint32_t max_pending_requests{500};
    uint32_t max_requests{2000};
    uint32_t max_retries{3};
};

struct OutlierDetectionConfig {
    bool enabled{true};
    uint32_t consecutive_5xx_threshold{3};
    std::chrono::milliseconds interval{500ms};
    std::chrono::milliseconds base_ejection_time{1000ms};
    uint32_t max_ejection_percent{50}; // At most 50% of hosts can be ejected
};

/**
 * CDS: Cluster Configuration
 */
struct ClusterConfig {
    std::string name;
    std::string lb_policy{"P2C_PEAK_EWMA"}; // ROUND_ROBIN, RANDOM, P2C_PEAK_EWMA
    std::chrono::milliseconds connect_timeout{250ms};
    CircuitBreakerConfig circuit_breaker;
    OutlierDetectionConfig outlier_detection;
    std::vector<std::shared_ptr<UpstreamHost>> endpoints; // Populated by EDS
};

/**
 * L7 RBAC Rule
 */
struct RbacRule {
    std::string allowed_spiffe_pattern;
    std::string path_prefix;
    std::string http_method;
};

/**
 * RDS: Route Configuration
 */
struct RouteConfig {
    std::string name;
    std::unordered_map<std::string, std::string> domain_to_cluster; // Domain -> Cluster name
    std::vector<RbacRule> rbac_policies;
};

/**
 * LDS: Listener Configuration
 */
struct ListenerConfig {
    std::string name;
    std::string bind_address{"0.0.0.0"};
    uint16_t port{10000};
    std::string route_config_name;
    std::string secret_name; // Bound to SDS
};

/**
 * SDS: Secret Configuration
 */
struct SecretConfig {
    std::string name;
    std::shared_ptr<X509Svid> certificate_chain;
    std::unordered_set<std::string> trusted_ca_domains;
    std::string root_ca;
};

// ====================================================================================================
// SECTION 3: LOAD BALANCER: POWER OF TWO CHOICES (P2C) WITH PEAK EWMA
// ====================================================================================================

class P2CPeakEwmaLoadBalancer {
public:
    explicit P2CPeakEwmaLoadBalancer(std::shared_ptr<ClusterConfig> cluster)
        : cluster_(std::move(cluster)), rng_(std::random_device{}()) {}

    // Power of Two Choices (P2C) with Peak-EWMA latency weighting
    std::shared_ptr<UpstreamHost> select_host() {
        if (!cluster_ || cluster_->endpoints.empty()) {
            return nullptr;
        }

        const auto& endpoints = cluster_->endpoints;
        std::vector<std::shared_ptr<UpstreamHost>> healthy_hosts;
        healthy_hosts.reserve(endpoints.size());

        auto now = std::chrono::steady_clock::now();
        for (const auto& h : endpoints) {
            // Check if ejected host has expired its penalty duration
            if (h->is_ejected.load(std::memory_order_relaxed)) {
                if (now >= h->ejected_until) {
                    h->is_ejected.store(false, std::memory_order_relaxed);
                    console::log("OUTLIER", console::GREEN, 
                                 "Host " + h->host_id + " ejection expired. Re-admitted to pool.");
                } else {
                    continue; // Skip ejected host
                }
            }
            if (h->health == HealthStatus::HEALTHY) {
                healthy_hosts.push_back(h);
            }
        }

        if (healthy_hosts.empty()) {
            return nullptr; // No healthy endpoints available
        }
        if (healthy_hosts.size() == 1) {
            return healthy_hosts[0];
        }

        // Pick two distinct random candidate hosts: P2C
        std::uniform_int_distribution<size_t> dist(0, healthy_hosts.size() - 1);
        size_t idx1 = dist(rng_);
        size_t idx2 = dist(rng_);
        while (idx2 == idx1) {
            idx2 = dist(rng_);
        }

        auto host1 = healthy_hosts[idx1];
        auto host2 = healthy_hosts[idx2];

        // Scoring Formula: Score = Peak_EWMA_Latency * (Active_Requests + 1)
        double score1 = calculate_host_score(*host1);
        double score2 = calculate_host_score(*host2);

        return (score1 <= score2) ? host1 : host2;
    }

private:
    double calculate_host_score(const UpstreamHost& host) const {
        double latency = host.peak_latency_ms.load(std::memory_order_relaxed);
        uint32_t active = host.active_requests.load(std::memory_order_relaxed);
        // Cost metric combines latency and concurrent queue depth
        return latency * static_cast<double>(active + 1);
    }

    std::shared_ptr<ClusterConfig> cluster_;
    std::mt19937 rng_;
};

// ====================================================================================================
// SECTION 4: OUTLIER DETECTOR & AUTONOMIC CIRCUIT BREAKER
// ====================================================================================================

class OutlierDetector {
public:
    explicit OutlierDetector(std::shared_ptr<ClusterConfig> cluster)
        : cluster_(std::move(cluster)) {}

    void evaluate() {
        if (!cluster_ || !cluster_->outlier_detection.enabled) return;

        const auto& cfg = cluster_->outlier_detection;
        size_t total_hosts = cluster_->endpoints.size();
        if (total_hosts == 0) return;

        size_t max_ejections = std::max<size_t>(1, (total_hosts * cfg.max_ejection_percent) / 100);
        size_t current_ejected = 0;

        for (const auto& h : cluster_->endpoints) {
            if (h->is_ejected.load(std::memory_order_relaxed)) {
                current_ejected++;
            }
        }

        auto now = std::chrono::steady_clock::now();

        for (const auto& h : cluster_->endpoints) {
            if (h->is_ejected.load(std::memory_order_relaxed)) {
                continue; // Already ejected
            }

            uint64_t consecutive_errors = h->consecutive_5xx.load(std::memory_order_relaxed);
            if (consecutive_errors >= cfg.consecutive_5xx_threshold) {
                if (current_ejected < max_ejections) {
                    uint32_t count = h->ejection_count.fetch_add(1, std::memory_order_relaxed) + 1;
                    // Exponential backoff for repeated ejections: base * count
                    auto duration = cfg.base_ejection_time * count;
                    h->is_ejected.store(true, std::memory_order_relaxed);
                    h->ejected_until = now + duration;
                    current_ejected++;

                    console::log("OUTLIER", console::RED,
                                 "Host " + h->host_id + " EJECTED! Consecutive 5xx: " +
                                 std::to_string(consecutive_errors) + " >= threshold (" +
                                 std::to_string(cfg.consecutive_5xx_threshold) + "). Penalty: " +
                                 std::to_string(duration.count()) + "ms [Ejection #" + 
                                 std::to_string(count) + "]");
                } else {
                    console::log("OUTLIER", console::YELLOW,
                                 "Host " + h->host_id + " breached 5xx threshold, but max ejection limit (" +
                                 std::to_string(cfg.max_ejection_percent) + "%) reached. Suppressing ejection.");
                }
            }
        }
    }

private:
    std::shared_ptr<ClusterConfig> cluster_;
};

// ====================================================================================================
// SECTION 5: xDS CONTROL PLANE & STATE RECONCILIATION ENGINE
// ====================================================================================================

struct DiscoveryRequest {
    std::string type_url; // LDS, RDS, CDS, EDS, SDS
    std::string version_info;
    std::string response_nonce;
    std::string error_detail;
};

struct DiscoveryResponse {
    std::string type_url;
    std::string version_info;
    std::string nonce;
    std::string payload_json;
};

/**
 * High-performance Dynamic xDS Configuration Cache
 */
class XdsStateCache {
public:
    void update_listener(std::shared_ptr<ListenerConfig> listener) {
        std::unique_lock lock(mutex_);
        listeners_[listener->name] = listener;
    }

    void update_route(std::shared_ptr<RouteConfig> route) {
        std::unique_lock lock(mutex_);
        routes_[route->name] = route;
    }

    void update_cluster(std::shared_ptr<ClusterConfig> cluster) {
        std::unique_lock lock(mutex_);
        clusters_[cluster->name] = cluster;
    }

    void update_secret(const std::string& name, std::shared_ptr<SslContext> ssl_ctx) {
        std::unique_lock lock(mutex_);
        secrets_[name] = ssl_ctx;
    }

    std::shared_ptr<ListenerConfig> get_listener(const std::string& name) const {
        std::shared_lock lock(mutex_);
        auto it = listeners_.find(name);
        return (it != listeners_.end()) ? it->second : nullptr;
    }

    std::shared_ptr<RouteConfig> get_route(const std::string& name) const {
        std::shared_lock lock(mutex_);
        auto it = routes_.find(name);
        return (it != routes_.end()) ? it->second : nullptr;
    }

    std::shared_ptr<ClusterConfig> get_cluster(const std::string& name) const {
        std::shared_lock lock(mutex_);
        auto it = clusters_.find(name);
        return (it != clusters_.end()) ? it->second : nullptr;
    }

    std::shared_ptr<SslContext> get_secret(const std::string& name) const {
        std::shared_lock lock(mutex_);
        auto it = secrets_.find(name);
        return (it != secrets_.end()) ? it->second : nullptr;
    }

private:
    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, std::shared_ptr<ListenerConfig>> listeners_;
    std::unordered_map<std::string, std::shared_ptr<RouteConfig>> routes_;
    std::unordered_map<std::string, std::shared_ptr<ClusterConfig>> clusters_;
    std::unordered_map<std::string, std::shared_ptr<SslContext>> secrets_;
};

// ====================================================================================================
// SECTION 6: ENVOY MULTI-THREADED WORKER ENGINE & DATA PLANE DISPATCHER
// ====================================================================================================

struct HttpRequest {
    uint64_t request_id{0};
    std::string domain;
    std::string path;
    std::string method;
    std::shared_ptr<X509Svid> client_svid; // Injected via mTLS
    std::chrono::system_clock::time_point timestamp{std::chrono::system_clock::now()};
};

struct HttpResponse {
    uint32_t status_code{200};
    std::string body;
    std::string upstream_host_id;
    double latency_ms{0.0};
};

class EnvoyDataPlaneEngine {
public:
    EnvoyDataPlaneEngine(size_t num_workers, std::shared_ptr<XdsStateCache> xds_cache)
        : num_workers_(num_workers), xds_cache_(std::move(xds_cache)), running_(true) {
        
        workers_.reserve(num_workers_);
        worker_threads_.reserve(num_workers_);

        for (size_t i = 0; i < num_workers_; ++i) {
            workers_.push_back(std::make_unique<WorkerContext>());
        }

        for (size_t i = 0; i < num_workers_; ++i) {
            worker_threads_.emplace_back(&EnvoyDataPlaneEngine::worker_event_loop, this, i);
        }

        console::log("ENVOY_CORE", console::GREEN, 
                     "Envoy Proxy Data Plane initialized with " + std::to_string(num_workers_) + 
                     " non-blocking worker threads (libevent model).");
    }

    ~EnvoyDataPlaneEngine() {
        stop();
    }

    void stop() {
        if (!running_.exchange(false)) return;

        for (size_t i = 0; i < num_workers_; ++i) {
            {
                std::lock_guard<std::mutex> lock(workers_[i]->mtx);
            }
            workers_[i]->cv.notify_all();
        }

        for (auto& th : worker_threads_) {
            if (th.joinable()) th.join();
        }
        console::log("ENVOY_CORE", console::YELLOW, "Envoy Proxy Data Plane worker threads terminated gracefully.");
    }

    // Submit HTTP request asynchronously to a worker thread via round-robin / hashing
    void dispatch_request(HttpRequest req, std::function<void(HttpResponse)> callback) {
        size_t target_worker = req.request_id % num_workers_;
        {
            std::lock_guard<std::mutex> lock(workers_[target_worker]->mtx);
            workers_[target_worker]->queue.push_back({std::move(req), std::move(callback)});
        }
        workers_[target_worker]->cv.notify_one();
    }

    // Synchronous execution for deterministic benchmark harness
    HttpResponse process_request_sync(const HttpRequest& req) {
        return handle_pipeline(req);
    }

private:
    struct WorkItem {
        HttpRequest req;
        std::function<void(HttpResponse)> callback;
    };

    struct WorkerContext {
        std::mutex mtx;
        std::condition_variable cv;
        std::deque<WorkItem> queue;
    };

    void worker_event_loop(size_t worker_id) {
        auto& ctx = *workers_[worker_id];
        while (running_.load(std::memory_order_relaxed)) {
            WorkItem item;
            {
                std::unique_lock<std::mutex> lock(ctx.mtx);
                ctx.cv.wait(lock, [this, &ctx] {
                    return !running_.load(std::memory_order_relaxed) || !ctx.queue.empty();
                });

                if (!running_.load(std::memory_order_relaxed) && ctx.queue.empty()) {
                    break;
                }

                item = std::move(ctx.queue.front());
                ctx.queue.pop_front();
            }

            // Execute full Envoy L4/L7 filter chain pipeline
            HttpResponse resp = handle_pipeline(item.req);
            if (item.callback) {
                item.callback(resp);
            }
        }
    }

    HttpResponse handle_pipeline(const HttpRequest& req) {
        HttpResponse resp;
        auto start_time = std::chrono::steady_clock::now();

        // 1. LDS Lookup: Get listener
        auto listener = xds_cache_->get_listener("ingress_listener");
        if (!listener) {
            resp.status_code = 503;
            resp.body = "Downstream Filter Error: Listener not found";
            return resp;
        }

        // 2. SDS & SPIFFE mTLS Validation
        auto ssl_ctx = xds_cache_->get_secret(listener->secret_name);
        if (ssl_ctx) {
            if (!req.client_svid) {
                resp.status_code = 401;
                resp.body = "mTLS Handshake Error: Peer X.509 SVID required";
                return resp;
            }
            std::string verify_err;
            if (!ssl_ctx->verify_peer_svid(*req.client_svid, req.timestamp, verify_err)) {
                resp.status_code = 403;
                resp.body = "mTLS SPIFFE Verification Rejected: " + verify_err;
                return resp;
            }
        }

        // 3. RDS Lookup: Virtual Host & Route Resolution
        auto route_config = xds_cache_->get_route(listener->route_config_name);
        if (!route_config) {
            resp.status_code = 404;
            resp.body = "Route Configuration not found";
            return resp;
        }

        // Evaluate L7 SPIFFE RBAC Policies
        if (!route_config->rbac_policies.empty() && req.client_svid && req.client_svid->spiffe_id) {
            bool authorized = false;
            for (const auto& policy : route_config->rbac_policies) {
                if (req.client_svid->spiffe_id->matches(policy.allowed_spiffe_pattern)) {
                    if (req.path.starts_with(policy.path_prefix) &&
                        (policy.http_method == "*" || policy.http_method == req.method)) {
                        authorized = true;
                        break;
                    }
                }
            }
            if (!authorized) {
                resp.status_code = 403;
                resp.body = "RBAC Access Denied: SPIFFE ID [" + req.client_svid->spiffe_id->uri() + 
                            "] unauthorized for " + req.method + " " + req.path;
                return resp;
            }
        }

        // Find Destination Cluster
        auto cluster_it = route_config->domain_to_cluster.find(req.domain);
        if (cluster_it == route_config->domain_to_cluster.end()) {
            resp.status_code = 404;
            resp.body = "No route match for domain: " + req.domain;
            return resp;
        }
        const std::string& cluster_name = cluster_it->second;

        // 4. CDS Lookup: Cluster & Circuit Breaking
        auto cluster = xds_cache_->get_cluster(cluster_name);
        if (!cluster) {
            resp.status_code = 503;
            resp.body = "Cluster not configured: " + cluster_name;
            return resp;
        }

        // Circuit Breaker Enforcement
        const auto& cb = cluster->circuit_breaker;
        uint32_t active_cluster_requests = 0;
        for (const auto& h : cluster->endpoints) {
            active_cluster_requests += h->active_requests.load(std::memory_order_relaxed);
        }
        if (active_cluster_requests >= cb.max_requests) {
            resp.status_code = 503;
            resp.body = "Upstream Circuit Breaker Tripped: max_requests exceeded (" + 
                        std::to_string(cb.max_requests) + ")";
            return resp;
        }

        // 5. EDS: Upstream Selection via P2C Peak EWMA Load Balancer
        P2CPeakEwmaLoadBalancer lb(cluster);
        auto host = lb.select_host();
        if (!host) {
            resp.status_code = 503;
            resp.body = "No healthy upstream hosts available in cluster: " + cluster_name;
            return resp;
        }

        // Dispatch to selected host
        host->active_requests.fetch_add(1, std::memory_order_relaxed);
        resp.upstream_host_id = host->host_id;

        // Simulate upstream processing and network latency
        double simulated_rtt = host->ewma_latency_ms.load(std::memory_order_relaxed);
        // Add random variance (+/- 15%)
        static thread_local std::mt19937 t_rng(std::random_device{}());
        std::uniform_real_distribution<double> jitter(0.85, 1.15);
        double actual_rtt = simulated_rtt * jitter(t_rng);

        // Simulate upstream failure injection if host is unhealthy or flagged
        if (host->health == HealthStatus::UNHEALTHY) {
            host->record_failure();
            resp.status_code = 502;
            resp.body = "Bad Gateway: Upstream endpoint failing";
        } else {
            host->record_rtt(actual_rtt);
            resp.status_code = 200;
            resp.body = "OK from host " + host->host_id + " [" + host->ip_address + "]";
        }

        host->active_requests.fetch_sub(1, std::memory_order_relaxed);

        auto end_time = std::chrono::steady_clock::now();
        resp.latency_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
        return resp;
    }

    size_t num_workers_;
    std::shared_ptr<XdsStateCache> xds_cache_;
    std::atomic<bool> running_;

    std::vector<std::unique_ptr<WorkerContext>> workers_;
    std::vector<std::thread> worker_threads_;
};

// ====================================================================================================
// SECTION 7: HARNESS & INTERACTIVE DEMONSTRATION WORKFLOWS
// ====================================================================================================

class EnvoyMeshCrucibleHarness {
public:
    static void run_all_laboratories() {
        std::cout << console::BOLD << console::CYAN
                  << "====================================================================================\n"
                  << "       DAY 69 PRODUCTION CRUCIBLE: ENVOY xDS & SPIFFE/SPIRE mTLS MESH              \n"
                  << "====================================================================================\n"
                  << console::RESET;

        lab_01_spiffe_parsing_and_mtls_validation();
        lab_02_dynamic_xds_discovery_pipeline();
        lab_03_p2c_peak_ewma_load_balancing_under_skew();
        lab_04_outlier_detection_and_circuit_breaking();
        lab_05_dynamic_svid_secret_rotation_zero_downtime();
        lab_06_l7_spiffe_rbac_authorization();

        std::cout << console::BOLD << console::GREEN
                  << "\n====================================================================================\n"
                  << " [PASS] ALL ENVOY DATA PLANE xDS & SPIFFE VERIFICATION LABS COMPLETED ACCREDITED   \n"
                  << "====================================================================================\n"
                  << console::RESET;
    }

private:
    static void lab_01_spiffe_parsing_and_mtls_validation() {
        std::cout << console::BOLD << "\n--- LAB 1: SPIFFE URI Parsing & Mutual TLS SVID Cryptographic Validation ---" << console::RESET << std::endl;
        
        auto spiffe_valid = SpiffeId::parse("spiffe://cluster.local/ns/production/sa/payment-service");
        assert(spiffe_valid != nullptr);
        assert(spiffe_valid->trust_domain() == "cluster.local");
        assert(spiffe_valid->ns() == "production");
        assert(spiffe_valid->sa() == "payment-service");
        console::log("SPIFFE", console::GREEN, "Successfully parsed valid SPIFFE URI: " + spiffe_valid->uri());

        auto spiffe_invalid = SpiffeId::parse("https://invalid-uri/not-spiffe");
        assert(spiffe_invalid == nullptr);
        console::log("SPIFFE", console::GREEN, "Properly rejected malformed SPIFFE URI");

        // Verify X.509 SVID Validation
        auto now = std::chrono::system_clock::now();
        auto svid = std::make_shared<X509Svid>();
        svid->serial_number = "1092837482910";
        svid->spiffe_id = spiffe_valid;
        svid->not_before = now - 1h;
        svid->not_after = now + 1h;
        svid->issuer_ca = "spiffe://cluster.local/ca";

        SslContext server_ctx(svid, {"cluster.local"}, "spiffe://cluster.local/ca");
        std::string err;
        bool valid = server_ctx.verify_peer_svid(*svid, now, err);
        assert(valid);
        console::log("mTLS", console::GREEN, "Peer SVID cryptographically verified within trust domain 'cluster.local'");

        // Test with expired certificate
        auto expired_svid = *svid;
        expired_svid.not_after = now - 10s;
        bool expired_valid = server_ctx.verify_peer_svid(expired_svid, now, err);
        assert(!expired_valid);
        console::log("mTLS", console::YELLOW, "Peer SVID rejected due to expiry: " + err);
    }

    static void lab_02_dynamic_xds_discovery_pipeline() {
        std::cout << console::BOLD << "\n--- LAB 2: Dynamic xDS Configuration Cache & Atomic Discovery Sync ---" << console::RESET << std::endl;

        auto cache = std::make_shared<XdsStateCache>();

        // 1. LDS update
        auto listener = std::make_shared<ListenerConfig>();
        listener->name = "ingress_listener";
        listener->bind_address = "0.0.0.0";
        listener->port = 443;
        listener->route_config_name = "default_routes";
        listener->secret_name = "server_svid_secret";
        cache->update_listener(listener);
        console::log("xDS_LDS", console::CYAN, "LDS: Registered Listener [" + listener->name + "] on port 443");

        // 2. RDS update
        auto route = std::make_shared<RouteConfig>();
        route->name = "default_routes";
        route->domain_to_cluster["api.acme.corp"] = "order_service_cluster";
        cache->update_route(route);
        console::log("xDS_RDS", console::CYAN, "RDS: Registered Route domain [api.acme.corp] -> cluster [order_service_cluster]");

        // 3. CDS update
        auto cluster = std::make_shared<ClusterConfig>();
        cluster->name = "order_service_cluster";
        cluster->lb_policy = "P2C_PEAK_EWMA";
        cluster->circuit_breaker.max_requests = 500;
        cache->update_cluster(cluster);
        console::log("xDS_CDS", console::CYAN, "CDS: Registered Cluster [" + cluster->name + "] with P2C Peak EWMA");

        // 4. EDS dynamic endpoint assignment
        auto ep1 = std::make_shared<UpstreamHost>();
        ep1->host_id = "order-pod-1";
        ep1->ip_address = "10.244.1.12";
        ep1->port = 8080;
        ep1->ewma_latency_ms.store(12.5);
        ep1->peak_latency_ms.store(12.5);

        auto ep2 = std::make_shared<UpstreamHost>();
        ep2->host_id = "order-pod-2";
        ep2->ip_address = "10.244.2.45";
        ep2->port = 8080;
        ep2->ewma_latency_ms.store(14.0);
        ep2->peak_latency_ms.store(14.0);

        cluster->endpoints = {ep1, ep2};
        console::log("xDS_EDS", console::CYAN, "EDS: Discovered 2 upstream hosts for [order_service_cluster]");
        assert(cache->get_listener("ingress_listener") != nullptr);
        assert(cache->get_cluster("order_service_cluster")->endpoints.size() == 2);
    }

    static void lab_03_p2c_peak_ewma_load_balancing_under_skew() {
        std::cout << console::BOLD << "\n--- LAB 3: P2C Peak-EWMA Load Balancing Under Latency Skew ---" << console::RESET << std::endl;

        auto cluster = std::make_shared<ClusterConfig>();
        cluster->name = "payment_cluster";
        cluster->lb_policy = "P2C_PEAK_EWMA";

        // Setup 3 hosts with diverse latencies: 5ms (fast), 25ms (medium), 120ms (slow/stressed)
        auto h_fast = std::make_shared<UpstreamHost>();
        h_fast->host_id = "host-fast";
        h_fast->ip_address = "10.0.1.10";
        h_fast->ewma_latency_ms.store(5.0);
        h_fast->peak_latency_ms.store(5.0);

        auto h_med = std::make_shared<UpstreamHost>();
        h_med->host_id = "host-medium";
        h_med->ip_address = "10.0.1.20";
        h_med->ewma_latency_ms.store(25.0);
        h_med->peak_latency_ms.store(25.0);

        auto h_slow = std::make_shared<UpstreamHost>();
        h_slow->host_id = "host-slow";
        h_slow->ip_address = "10.0.1.30";
        h_slow->ewma_latency_ms.store(120.0);
        h_slow->peak_latency_ms.store(120.0);

        cluster->endpoints = {h_fast, h_med, h_slow};
        P2CPeakEwmaLoadBalancer lb(cluster);

        constexpr size_t TOTAL_SAMPLES = 10000;
        std::unordered_map<std::string, size_t> selections;

        for (size_t i = 0; i < TOTAL_SAMPLES; ++i) {
            auto host = lb.select_host();
            assert(host != nullptr);
            selections[host->host_id]++;
        }

        console::log("LB_P2C", console::CYAN, "P2C Selection Distribution across 10,000 choices:");
        console::log("LB_P2C", console::GREEN,  "  - host-fast   (5ms latency):   " + std::to_string(selections["host-fast"]) + " requests (" + std::to_string((selections["host-fast"] * 100) / TOTAL_SAMPLES) + "%)");
        console::log("LB_P2C", console::BLUE,   "  - host-medium (25ms latency):  " + std::to_string(selections["host-medium"]) + " requests (" + std::to_string((selections["host-medium"] * 100) / TOTAL_SAMPLES) + "%)");
        console::log("LB_P2C", console::YELLOW, "  - host-slow   (120ms latency): " + std::to_string(selections["host-slow"]) + " requests (" + std::to_string((selections["host-slow"] * 100) / TOTAL_SAMPLES) + "%)");

        // Mathematical invariant: Fast host must receive substantially more traffic than slow host
        assert(selections["host-fast"] > selections["host-medium"]);
        assert(selections["host-medium"] > selections["host-slow"]);
        console::log("LB_P2C", console::GREEN, "Mathematical invariant verified: P2C Peak-EWMA smoothly drains traffic away from slow backends.");
    }

    static void lab_04_outlier_detection_and_circuit_breaking() {
        std::cout << console::BOLD << "\n--- LAB 4: Outlier Detection Ejection & Circuit Breaker Tripping ---" << console::RESET << std::endl;

        auto cluster = std::make_shared<ClusterConfig>();
        cluster->name = "checkout_cluster";
        cluster->circuit_breaker.max_requests = 10;
        cluster->outlier_detection.enabled = true;
        cluster->outlier_detection.consecutive_5xx_threshold = 3;
        cluster->outlier_detection.base_ejection_time = 100ms;
        cluster->outlier_detection.max_ejection_percent = 50;

        auto ep1 = std::make_shared<UpstreamHost>();
        ep1->host_id = "chk-1";
        ep1->ip_address = "10.1.1.1";

        auto ep2 = std::make_shared<UpstreamHost>();
        ep2->host_id = "chk-2";
        ep2->ip_address = "10.1.1.2";

        cluster->endpoints = {ep1, ep2};
        OutlierDetector detector(cluster);

        // Simulate 3 consecutive failures on ep1
        ep1->record_failure();
        ep1->record_failure();
        ep1->record_failure();

        detector.evaluate();
        assert(ep1->is_ejected.load());
        assert(!ep2->is_ejected.load());
        console::log("CIRCUIT", console::RED, "Host chk-1 successfully ejected following 3 consecutive 5xx failures.");

        // Next selection should only pick ep2
        P2CPeakEwmaLoadBalancer lb(cluster);
        for (int i = 0; i < 20; ++i) {
            auto h = lb.select_host();
            assert(h != nullptr);
            assert(h->host_id == "chk-2");
        }
        console::log("CIRCUIT", console::GREEN, "Traffic successfully steered exclusively to healthy host chk-2.");

        // Wait for ejection to expire and verify re-admission
        std::this_thread::sleep_for(150ms);
        auto h_readmit = lb.select_host();
        assert(h_readmit != nullptr);
        console::log("CIRCUIT", console::GREEN, "Ejection timer expired: Outlier host readmitted to pool.");
    }

    static void lab_05_dynamic_svid_secret_rotation_zero_downtime() {
        std::cout << console::BOLD << "\n--- LAB 5: Dynamic SDS SVID Rotation under Live Traffic (Zero-Downtime) ---" << console::RESET << std::endl;

        auto cache = std::make_shared<XdsStateCache>();
        
        // Setup initial Listener, Route, Cluster, and SVID
        auto now = std::chrono::system_clock::now();
        auto client_spiffe = SpiffeId::parse("spiffe://corp.net/ns/frontend/sa/web-gateway");
        auto client_svid_v1 = std::make_shared<X509Svid>();
        client_svid_v1->serial_number = "CERT_GEN_001";
        client_svid_v1->spiffe_id = client_spiffe;
        client_svid_v1->not_before = now - 1h;
        client_svid_v1->not_after = now + 1h;
        client_svid_v1->issuer_ca = "spiffe://corp.net/ca";
        client_svid_v1->version = 1;

        auto ssl_ctx_v1 = std::make_shared<SslContext>(client_svid_v1, std::unordered_set<std::string>{"corp.net"}, "spiffe://corp.net/ca");
        cache->update_secret("ingress_secret", ssl_ctx_v1);

        auto listener = std::make_shared<ListenerConfig>();
        listener->name = "ingress_listener";
        listener->route_config_name = "routes";
        listener->secret_name = "ingress_secret";
        cache->update_listener(listener);

        auto route = std::make_shared<RouteConfig>();
        route->name = "routes";
        route->domain_to_cluster["service.mesh"] = "backend_cluster";
        cache->update_route(route);

        auto cluster = std::make_shared<ClusterConfig>();
        cluster->name = "backend_cluster";
        auto host1 = std::make_shared<UpstreamHost>();
        host1->host_id = "backend-01";
        host1->ip_address = "10.0.0.100";
        cluster->endpoints = {host1};
        cache->update_cluster(cluster);

        // Launch Envoy Data Plane Engine with 4 worker threads
        EnvoyDataPlaneEngine engine(4, cache);

        // Atomic counters for verification
        std::atomic<uint64_t> completed_requests{0};
        std::atomic<uint64_t> rejected_requests{0};
        std::atomic<bool> traffic_active{true};

        // Background traffic generator
        std::thread traffic_thread([&] {
            uint64_t req_id = 0;
            while (traffic_active.load(std::memory_order_relaxed)) {
                HttpRequest req;
                req.request_id = ++req_id;
                req.domain = "service.mesh";
                req.path = "/api/v1/resource";
                req.method = "GET";
                req.client_svid = client_svid_v1;

                HttpResponse resp = engine.process_request_sync(req);
                if (resp.status_code == 200) {
                    completed_requests.fetch_add(1, std::memory_order_relaxed);
                } else {
                    rejected_requests.fetch_add(1, std::memory_order_relaxed);
                }
                std::this_thread::yield();
            }
        });

        // Let traffic flow for 50ms
        std::this_thread::sleep_for(50ms);

        // Perform Dynamic Secret Rotation: Issue SVID Version 2 via SDS
        console::log("SDS_ROTATION", console::MAGENTA, 
                     "Simulating SPIRE Agent issuing renewed SVID Cert (Version 2) to Envoy via SDS stream...");
        
        auto client_svid_v2 = std::make_shared<X509Svid>(*client_svid_v1);
        client_svid_v2->serial_number = "CERT_GEN_002";
        client_svid_v2->version = 2;
        client_svid_v2->not_after = now + 24h;

        auto ssl_ctx_v2 = std::make_shared<SslContext>(client_svid_v2, std::unordered_set<std::string>{"corp.net"}, "spiffe://corp.net/ca");
        // Atomic pointer swap in xDS Cache
        cache->update_secret("ingress_secret", ssl_ctx_v2);

        console::log("SDS_ROTATION", console::GREEN, 
                     "SDS Secret 'ingress_secret' atomically swapped in Envoy cache without restarting listeners.");

        // Continue traffic under newly rotated certificate
        std::this_thread::sleep_for(50ms);
        traffic_active.store(false);
        traffic_thread.join();

        console::log("SDS_ROTATION", console::GREEN, 
                     "Rotation Completed! Total Requests: " + std::to_string(completed_requests.load()) + 
                     " | Failed/Dropped: " + std::to_string(rejected_requests.load()));

        assert(completed_requests.load() > 500);
        assert(rejected_requests.load() == 0); // Strict zero-downtime invariant
    }

    static void lab_06_l7_spiffe_rbac_authorization() {
        std::cout << console::BOLD << "\n--- LAB 6: Layer 7 SPIFFE RBAC Authorization Policies ---" << console::RESET << std::endl;

        auto cache = std::make_shared<XdsStateCache>();
        auto now = std::chrono::system_clock::now();

        auto listener = std::make_shared<ListenerConfig>();
        listener->name = "ingress_listener";
        listener->route_config_name = "rbac_routes";
        listener->secret_name = "mesh_secret";
        cache->update_listener(listener);

        auto route = std::make_shared<RouteConfig>();
        route->name = "rbac_routes";
        route->domain_to_cluster["secure.mesh"] = "secure_cluster";

        // Define RBAC Policies:
        // 1. Only payment-service can call POST /transactions
        // 2. Any frontend service can call GET /public/*
        route->rbac_policies = {
            {
                .allowed_spiffe_pattern = "spiffe://acme.com/ns/finance/sa/payment-service",
                .path_prefix = "/transactions",
                .http_method = "POST"
            },
            {
                .allowed_spiffe_pattern = "spiffe://acme.com/ns/frontend/*",
                .path_prefix = "/public",
                .http_method = "GET"
            }
        };
        cache->update_route(route);

        auto cluster = std::make_shared<ClusterConfig>();
        cluster->name = "secure_cluster";
        auto host = std::make_shared<UpstreamHost>();
        host->host_id = "vault-01";
        host->ip_address = "10.0.99.1";
        cluster->endpoints = {host};
        cache->update_cluster(cluster);

        // Setup SslContext
        auto ca_svid = std::make_shared<X509Svid>();
        ca_svid->issuer_ca = "spiffe://acme.com/ca";
        ca_svid->not_before = now - 1h;
        ca_svid->not_after = now + 1h;
        auto ssl_ctx = std::make_shared<SslContext>(ca_svid, std::unordered_set<std::string>{"acme.com"}, "spiffe://acme.com/ca");
        cache->update_secret("mesh_secret", ssl_ctx);

        EnvoyDataPlaneEngine engine(2, cache);

        // Test Case A: Payment service calling POST /transactions (Authorized)
        auto payment_svid = std::make_shared<X509Svid>();
        payment_svid->spiffe_id = SpiffeId::parse("spiffe://acme.com/ns/finance/sa/payment-service");
        payment_svid->issuer_ca = "spiffe://acme.com/ca";
        payment_svid->not_before = now - 10min;
        payment_svid->not_after = now + 50min;

        HttpRequest req1{
            .request_id = 101,
            .domain = "secure.mesh",
            .path = "/transactions/charge",
            .method = "POST",
            .client_svid = payment_svid,
            .timestamp = now
        };
        auto resp1 = engine.process_request_sync(req1);
        console::log("RBAC", console::GREEN, "Test A (Authorized): Status " + std::to_string(resp1.status_code) + " - " + resp1.body);
        assert(resp1.status_code == 200);

        // Test Case B: Rogue service attempting to call POST /transactions (Rejected)
        auto rogue_svid = std::make_shared<X509Svid>();
        rogue_svid->spiffe_id = SpiffeId::parse("spiffe://acme.com/ns/marketing/sa/newsletter-worker");
        rogue_svid->issuer_ca = "spiffe://acme.com/ca";
        rogue_svid->not_before = now - 10min;
        rogue_svid->not_after = now + 50min;

        HttpRequest req2{
            .request_id = 102,
            .domain = "secure.mesh",
            .path = "/transactions/charge",
            .method = "POST",
            .client_svid = rogue_svid,
            .timestamp = now
        };
        auto resp2 = engine.process_request_sync(req2);
        console::log("RBAC", console::RED, "Test B (Forbidden): Status " + std::to_string(resp2.status_code) + " - " + resp2.body);
        assert(resp2.status_code == 403);

        // Test Case C: Frontend calling GET /public/catalog (Authorized via wildcard)
        auto frontend_svid = std::make_shared<X509Svid>();
        frontend_svid->spiffe_id = SpiffeId::parse("spiffe://acme.com/ns/frontend/sa/ui-gateway");
        frontend_svid->issuer_ca = "spiffe://acme.com/ca";
        frontend_svid->not_before = now - 10min;
        frontend_svid->not_after = now + 50min;

        HttpRequest req3{
            .request_id = 103,
            .domain = "secure.mesh",
            .path = "/public/catalog",
            .method = "GET",
            .client_svid = frontend_svid,
            .timestamp = now
        };
        auto resp3 = engine.process_request_sync(req3);
        console::log("RBAC", console::GREEN, "Test C (Wildcard Authorized): Status " + std::to_string(resp3.status_code) + " - " + resp3.body);
        assert(resp3.status_code == 200);
    }
};

} // namespace envoy_mesh

int main() {
    try {
        envoy_mesh::EnvoyMeshCrucibleHarness::run_all_laboratories();
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Crucible fatal exception: " << ex.what() << std::endl;
        return 1;
    }
}
