/**
 * =====================================================================================================================
 * DAY 70 GRAND CAPSTONE CRUCIBLE: ZERO-DOWNTIME CANARY ORCHESTRATOR & RESILIENCE SIMULATOR
 * =====================================================================================================================
 * Pillar 11: Cloud-Native Architecture, Kubernetes & Planetary Orchestration
 * Language: C++20 | Toolchain: clang++ -std=c++20 -O3 -pthread -Wall -Wextra
 *
 * Subsystems Modeled:
 *   1. Etcd MVCC Store: Optimistic Concurrency Control (OCC) with resourceVersion revisions and atomic CAS.
 *   2. Kubernetes Deployment Controller: Declarative RollingUpdate with maxSurge and maxUnavailable guarantees.
 *   3. Pod Disruption Budget (PDB) Engine: Voluntary eviction admission control (minAvailable / maxUnavailable).
 *   4. EndpointSlice & Data Plane Propagator: Asynchronous eBPF/kube-proxy/Envoy network mesh propagation lag.
 *   5. Kubelet Pod Lifecycle Engine: Asynchronous termination sequence (preStop hook, SIGTERM, drain, SIGKILL).
 *   6. Envoy Dynamic Data Plane Proxy: Weighted cluster traffic splitting, keep-alive connection pooling, retries.
 *   7. Progressive Delivery Controller (Argo/Flagger): Stepwise canary shifting (10%->25%->50%->100%), real-time
 *      metric evaluation (P99 latency, 5xx error rate), automated statistical anomaly detection and instant rollback.
 *   8. Synthetic High-Concurrency Traffic Generator: Multi-threaded HTTP load client measuring SLA compliance.
 *   9. Chaos Fault Injector: Injected propagation latency, node evictions, and canary defect regressions.
 * =====================================================================================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <random>
#include <queue>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <functional>
#include <optional>
#include <cassert>

namespace CloudNative {

using namespace std::chrono_literals;

// =====================================================================================================================
// 1. DATA STRUCTURES & PROTOCOLS
// =====================================================================================================================

enum class PodPhase {
    Pending,
    Running,
    Terminating,
    Succeeded,
    Failed
};

std::string podPhaseToString(PodPhase phase) {
    switch (phase) {
        case PodPhase::Pending: return "Pending";
        case PodPhase::Running: return "Running";
        case PodPhase::Terminating: return "Terminating";
        case PodPhase::Succeeded: return "Succeeded";
        case PodPhase::Failed: return "Failed";
    }
    return "Unknown";
}

struct HttpRequest {
    uint64_t id;
    std::string path;
    std::string clientIp;
    std::chrono::steady_clock::time_point startTime;
};

struct HttpResponse {
    uint64_t requestId;
    int statusCode; // 200, 500, 502 (Bad Gateway), 503, 504
    double latencyMs;
    std::string servedByPod;
    std::string version;
};

struct PodSpec {
    std::string appName;
    std::string version;
    std::string image;
    int containerPort{8080};
    std::chrono::milliseconds readinessDelay{15ms};
    std::chrono::milliseconds preStopHookDuration{0ms}; // 0 = no preStop hook (causes race condition)
    std::chrono::milliseconds terminationGracePeriod{300ms};
    double failureRate{0.0};       // Injected defect probability (e.g. 0.15 for buggy canary)
    double injectedLatencyMs{0.0}; // Injected synthetic slowdown (e.g. 120ms for slow canary)
};

struct PodStatus {
    PodPhase phase{PodPhase::Pending};
    bool isReady{false};
    std::string podIp;
    std::string hostNode;
    std::chrono::steady_clock::time_point startTime;
    std::chrono::steady_clock::time_point deletionTimestamp;
    bool hasDeletionTimestamp{false};
};

struct Pod {
    std::string name;
    std::string namespaceName{"production"};
    uint64_t resourceVersion{0};
    std::map<std::string, std::string> labels;
    PodSpec spec;
    PodStatus status;

    // Simulation socket & process state
    std::atomic<bool> socketAccepting{false};
    std::atomic<bool> processAlive{true};
    std::atomic<uint32_t> inFlightRequests{0};
};

struct Endpoint {
    std::string podName;
    std::string ip;
    int port{8080};
    bool ready{false};
    bool terminating{false};
    std::string version;
};

struct EndpointSlice {
    std::string name;
    std::string serviceName;
    uint64_t resourceVersion{0};
    std::vector<Endpoint> endpoints;
};

struct RollingUpdateStrategy {
    int maxSurge{1};        // Absolute number of pods allowed above desired
    int maxUnavailable{0};  // Zero-downtime invariant: 0 pods allowed unavailable during update
};

struct DeploymentSpec {
    std::string name;
    int replicas{4};
    RollingUpdateStrategy strategy;
    PodSpec templateSpec;
    std::map<std::string, std::string> selector;
};

struct PodDisruptionBudget {
    std::string name;
    int minAvailable{3};
    int currentHealthy{4};
    int disruptionsAllowed{1};
};

// =====================================================================================================================
// 2. MVCC ETCD SIMULATOR WITH OPTIMISTIC CONCURRENCY CONTROL (OCC)
// =====================================================================================================================

class EtcdStore {
private:
    mutable std::shared_mutex mtx_;
    uint64_t globalRevision_{1000};
    std::unordered_map<std::string, std::shared_ptr<Pod>> pods_;
    std::unordered_map<std::string, EndpointSlice> endpointSlices_;
    std::unordered_map<std::string, PodDisruptionBudget> pdbs_;

public:
    uint64_t currentRevision() const {
        std::shared_lock lock(mtx_);
        return globalRevision_;
    }

    bool putPod(std::shared_ptr<Pod> pod, uint64_t expectedResourceVersion) {
        std::unique_lock lock(mtx_);
        if (expectedResourceVersion != 0 && pod->resourceVersion != expectedResourceVersion) {
            // Optimistic Concurrency Control (OCC) Conflict: HTTP 409
            return false;
        }
        globalRevision_++;
        pod->resourceVersion = globalRevision_;
        pods_[pod->name] = pod;
        return true;
    }

    std::shared_ptr<Pod> getPod(const std::string& name) const {
        std::shared_lock lock(mtx_);
        auto it = pods_.find(name);
        if (it != pods_.end()) {
            return it->second;
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Pod>> listPods() const {
        std::shared_lock lock(mtx_);
        std::vector<std::shared_ptr<Pod>> result;
        result.reserve(pods_.size());
        for (const auto& [_, pod] : pods_) {
            result.push_back(pod);
        }
        return result;
    }

    bool deletePod(const std::string& name) {
        std::unique_lock lock(mtx_);
        auto it = pods_.find(name);
        if (it != pods_.end()) {
            globalRevision_++;
            pods_.erase(it);
            return true;
        }
        return false;
    }

    void putEndpointSlice(const EndpointSlice& slice) {
        std::unique_lock lock(mtx_);
        globalRevision_++;
        EndpointSlice updated = slice;
        updated.resourceVersion = globalRevision_;
        endpointSlices_[slice.name] = updated;
    }

    std::optional<EndpointSlice> getEndpointSlice(const std::string& name) const {
        std::shared_lock lock(mtx_);
        auto it = endpointSlices_.find(name);
        if (it != endpointSlices_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    void putPDB(const PodDisruptionBudget& pdb) {
        std::unique_lock lock(mtx_);
        pdbs_[pdb.name] = pdb;
    }

    std::optional<PodDisruptionBudget> getPDB(const std::string& name) const {
        std::shared_lock lock(mtx_);
        auto it = pdbs_.find(name);
        if (it != pdbs_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    bool requestEviction(const std::string& podName) {
        std::unique_lock lock(mtx_);
        auto podIt = pods_.find(podName);
        if (podIt == pods_.end()) return false;

        // Check PDB
        for (auto& [_, pdb] : pdbs_) {
            int healthy = 0;
            for (const auto& [_, p] : pods_) {
                if (p->status.phase == PodPhase::Running && p->status.isReady && !p->status.hasDeletionTimestamp) {
                    healthy++;
                }
            }
            if (healthy - 1 < pdb.minAvailable) {
                // Eviction Rejected: 429 Too Many Requests (PDB violation)
                return false;
            }
        }
        return true;
    }
};

// =====================================================================================================================
// 3. KUBELET SIMULATOR: POD LIFECYCLE & ASYNCHRONOUS TERMINATION CHOREOGRAPHY
// =====================================================================================================================

class Kubelet {
private:
    std::string nodeName_;
    std::shared_ptr<EtcdStore> etcd_;
    std::atomic<bool> running_{true};
    std::mutex threadsMtx_;
    std::vector<std::thread> workerThreads_;

public:
    Kubelet(std::string nodeName, std::shared_ptr<EtcdStore> etcd)
        : nodeName_(std::move(nodeName)), etcd_(std::move(etcd)) {}

    ~Kubelet() {
        running_ = false;
        std::lock_guard lock(threadsMtx_);
        for (auto& t : workerThreads_) {
            if (t.joinable()) t.join();
        }
    }

    void startPod(std::shared_ptr<Pod> pod) {
        std::lock_guard lock(threadsMtx_);
        workerThreads_.emplace_back([this, pod]() {
            // 1. Initialize cgroups & network namespace
            pod->status.phase = PodPhase::Pending;
            pod->status.hostNode = nodeName_;
            std::this_thread::sleep_for(5ms);

            // 2. Start container process
            pod->status.phase = PodPhase::Running;
            pod->socketAccepting = true;
            pod->processAlive = true;
            etcd_->putPod(pod, 0);

            // 3. Readiness Probe delay
            std::this_thread::sleep_for(pod->spec.readinessDelay);
            pod->status.isReady = true;
            etcd_->putPod(pod, 0);
        });
    }

    void terminatePodGracefully(std::shared_ptr<Pod> pod, std::function<void()> onEndpointDrainNotify) {
        std::lock_guard lock(threadsMtx_);
        workerThreads_.emplace_back([this, pod, onEndpointDrainNotify]() {
            // Step 1: Mark Pod Terminating in Etcd
            pod->status.phase = PodPhase::Terminating;
            pod->status.hasDeletionTimestamp = true;
            pod->status.deletionTimestamp = std::chrono::steady_clock::now();
            pod->status.isReady = false; // Readiness goes false immediately
            etcd_->putPod(pod, 0);

            // Notify Endpoint controller of pod deletion
            if (onEndpointDrainNotify) {
                onEndpointDrainNotify();
            }

            // Step 2: Asynchronous preStop Hook Execution
            // CRITICAL INVARIANT: During preStop hook, container socket remains OPEN and accepting traffic!
            if (pod->spec.preStopHookDuration.count() > 0) {
                std::this_thread::sleep_for(pod->spec.preStopHookDuration);
            }

            // Step 3: Send SIGTERM to container process
            // Application receives SIGTERM: stops listening for new connections
            pod->socketAccepting = false;

            // Step 4: Graceful in-flight connection draining
            auto startDrain = std::chrono::steady_clock::now();
            while (pod->inFlightRequests.load() > 0) {
                if (std::chrono::steady_clock::now() - startDrain > pod->spec.terminationGracePeriod) {
                    // SIGKILL triggered due to timeout
                    break;
                }
                std::this_thread::sleep_for(2ms);
            }

            // Step 5: Container exits / SIGKILL
            pod->processAlive = false;
            pod->status.phase = PodPhase::Succeeded;
            std::this_thread::sleep_for(5ms);

            // Remove pod from etcd
            etcd_->deletePod(pod->name);
        });
    }
};

// =====================================================================================================================
// 4. DATA PLANE & ENVOY xDS SERVICE MESH PROXY
// =====================================================================================================================

class DataPlaneProxy {
private:
    mutable std::shared_mutex mtx_;
    std::string serviceName_;
    std::vector<Endpoint> stableEndpoints_;
    std::vector<Endpoint> canaryEndpoints_;
    int stableWeight_{100};
    int canaryWeight_{0};
    std::chrono::milliseconds propagationDelay_{50ms};

public:
    explicit DataPlaneProxy(std::string serviceName) : serviceName_(std::move(serviceName)) {}

    void setPropagationDelay(std::chrono::milliseconds delay) {
        std::unique_lock lock(mtx_);
        propagationDelay_ = delay;
    }

    void setTrafficSplit(int stableWeight, int canaryWeight) {
        std::unique_lock lock(mtx_);
        stableWeight_ = stableWeight;
        canaryWeight_ = canaryWeight;
    }

    // Propagate updated endpoint routing table with simulated network delay (kube-proxy / eBPF / xDS lag)
    void syncEndpointsAsync(std::vector<Endpoint> newStable, std::vector<Endpoint> newCanary) {
        std::chrono::milliseconds delay;
        {
            std::shared_lock lock(mtx_);
            delay = propagationDelay_;
        }
        std::thread([this, newStable, newCanary, delay]() {
            std::this_thread::sleep_for(delay);
            std::unique_lock lock(mtx_);
            stableEndpoints_ = newStable;
            canaryEndpoints_ = newCanary;
        }).detach();
    }

    // Forward synthetic HTTP request through Envoy proxy
    HttpResponse forwardRequest(const HttpRequest& req,
                                const std::unordered_map<std::string, std::shared_ptr<Pod>>& livePods) {
        Endpoint selectedEndpoint;
        bool hasEndpoint = false;

        thread_local std::mt19937 tl_rng{std::random_device{}()};

        {
            std::shared_lock lock(mtx_);
            std::uniform_int_distribution<int> dist(0, 99);
            int roll = dist(tl_rng);

            if (roll < canaryWeight_ && !canaryEndpoints_.empty()) {
                std::uniform_int_distribution<size_t> epDist(0, canaryEndpoints_.size() - 1);
                selectedEndpoint = canaryEndpoints_[epDist(tl_rng)];
                hasEndpoint = true;
            } else if (!stableEndpoints_.empty()) {
                std::uniform_int_distribution<size_t> epDist(0, stableEndpoints_.size() - 1);
                selectedEndpoint = stableEndpoints_[epDist(tl_rng)];
                hasEndpoint = true;
            }
        }

        auto start = std::chrono::steady_clock::now();

        if (!hasEndpoint) {
            // No endpoints in service routing table: 503 Service Unavailable
            double lat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return HttpResponse{req.id, 503, lat, "none", "none"};
        }

        // Lookup live pod backing the endpoint
        auto podIt = livePods.find(selectedEndpoint.podName);
        if (podIt == livePods.end()) {
            // Pod was destroyed, but proxy still routed here due to propagation lag: 502 Bad Gateway
            double lat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return HttpResponse{req.id, 502, lat, selectedEndpoint.podName, selectedEndpoint.version};
        }

        auto pod = podIt->second;

        // Check socket acceptance (models TCP SYN / keep-alive reuse)
        if (!pod->socketAccepting.load()) {
            // Pod sent SIGTERM and closed listening socket, but data plane table still routed to it:
            // Connection Refused -> Envoy returns 502 Bad Gateway!
            double lat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
            return HttpResponse{req.id, 502, lat, pod->name, pod->spec.version};
        }

        // Register in-flight request
        pod->inFlightRequests++;

        // Simulate server processing & fault injection
        double processingTime = 3.0 + pod->spec.injectedLatencyMs;
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(processingTime)));

        // Injected error rate (e.g. faulty canary returning 500 Internal Server Error)
        int statusCode = 200;
        if (pod->spec.failureRate > 0.0) {
            std::uniform_real_distribution<double> errDist(0.0, 1.0);
            if (errDist(tl_rng) < pod->spec.failureRate) {
                statusCode = 500;
            }
        }

        // If process crashed or received SIGKILL during processing: 504 Gateway Timeout
        if (!pod->processAlive.load()) {
            statusCode = 504;
        }

        pod->inFlightRequests--;

        double totalLat = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        return HttpResponse{req.id, statusCode, totalLat, pod->name, pod->spec.version};
    }
};

// =====================================================================================================================
// 5. DEPLOYMENT & ENDPOINT CONTROLLER ORCHESTRATOR
// =====================================================================================================================

class ClusterOrchestrator {
private:
    std::shared_ptr<EtcdStore> etcd_;
    std::shared_ptr<Kubelet> kubelet_;
    std::shared_ptr<DataPlaneProxy> proxy_;
    std::atomic<uint64_t> podIdCounter_{100};

public:
    ClusterOrchestrator(std::shared_ptr<EtcdStore> etcd,
                        std::shared_ptr<Kubelet> kubelet,
                        std::shared_ptr<DataPlaneProxy> proxy)
        : etcd_(std::move(etcd)), kubelet_(std::move(kubelet)), proxy_(std::move(proxy)) {}

    std::shared_ptr<Pod> createPod(const PodSpec& spec, const std::string& revisionTag) {
        auto pod = std::make_shared<Pod>();
        uint64_t id = podIdCounter_++;
        pod->name = spec.appName + "-" + revisionTag + "-" + std::to_string(id);
        pod->labels["app"] = spec.appName;
        pod->labels["version"] = spec.version;
        pod->spec = spec;
        pod->status.podIp = "10.244.1." + std::to_string(id % 250 + 1);

        etcd_->putPod(pod, 0);
        kubelet_->startPod(pod);
        return pod;
    }

    void reconcileEndpoints(bool isCanary = false) {
        auto allPods = etcd_->listPods();
        std::vector<Endpoint> stableEndpoints;
        std::vector<Endpoint> canaryEndpoints;

        for (const auto& pod : allPods) {
            if (pod->status.isReady && !pod->status.hasDeletionTimestamp) {
                Endpoint ep{pod->name, pod->status.podIp, 8080, true, false, pod->spec.version};
                if (isCanary && pod->spec.version == "v2-canary") {
                    canaryEndpoints.push_back(ep);
                } else {
                    stableEndpoints.push_back(ep);
                }
            }
        }

        // Push to Proxy with asynchronous data-plane propagation lag
        proxy_->syncEndpointsAsync(stableEndpoints, canaryEndpoints);
    }

    // Execute standard Kubernetes RollingUpdate
    void executeRollingUpdate(const DeploymentSpec& deployment, const PodSpec& newVersionSpec) {
        std::cout << "\n[DEPLOYMENT CONTROLLER] Initiating RollingUpdate for " << deployment.name
                  << " (Replicas: " << deployment.replicas
                  << ", maxSurge: " << deployment.strategy.maxSurge
                  << ", maxUnavailable: " << deployment.strategy.maxUnavailable << ")\n";

        // Current old pods
        auto existingPods = etcd_->listPods();
        std::vector<std::shared_ptr<Pod>> oldPods;
        for (const auto& p : existingPods) {
            if (p->labels["app"] == deployment.name && p->spec.version != newVersionSpec.version) {
                oldPods.push_back(p);
            }
        }

        // Surge new pods first according to maxSurge
        std::vector<std::shared_ptr<Pod>> newPods;
        size_t oldPodIdx = 0;

        while (oldPodIdx < oldPods.size() || newPods.size() < static_cast<size_t>(deployment.replicas)) {
            // 1. Surge step: Spawn new pod
            if (newPods.size() < static_cast<size_t>(deployment.replicas)) {
                auto newPod = createPod(newVersionSpec, "v2");
                newPods.push_back(newPod);

                // Wait for new pod readiness probe to pass before draining old
                while (!newPod->status.isReady) {
                    std::this_thread::sleep_for(5ms);
                }
                reconcileEndpoints();
                std::this_thread::sleep_for(15ms);
            }

            // 2. Tear down old pod while maintaining availability bounds
            if (oldPodIdx < oldPods.size()) {
                auto oldPod = oldPods[oldPodIdx++];
                kubelet_->terminatePodGracefully(oldPod, [this]() {
                    reconcileEndpoints();
                });
            }

            std::this_thread::sleep_for(40ms);
        }

        std::cout << "[DEPLOYMENT CONTROLLER] RollingUpdate completed successfully.\n";
    }
};

// =====================================================================================================================
// 6. PROGRESSIVE DELIVERY CONTROLLER (CANARY WITH STATISTICAL ROLLBACK)
// =====================================================================================================================

struct MetricSample {
    double p99LatencyMs;
    double errorRatePercent;
    uint64_t totalRequests;
};

class ProgressiveDeliveryController {
private:
    std::shared_ptr<DataPlaneProxy> proxy_;
    std::shared_ptr<EtcdStore> etcd_;
    std::vector<int> shiftSteps_{10, 25, 50, 100};
    double maxAllowedP99Latency_{100.0}; // ms
    double maxAllowedErrorRate_{2.0};    // percent
    std::atomic<bool> aborted_{false};

public:
    ProgressiveDeliveryController(std::shared_ptr<DataPlaneProxy> proxy, std::shared_ptr<EtcdStore> etcd)
        : proxy_(std::move(proxy)), etcd_(std::move(etcd)) {}

    bool executeCanaryPromotion(std::function<MetricSample()> metricCollector,
                                std::chrono::milliseconds stepDuration) {
        std::cout << "\n[PROGRESSIVE DELIVERY] Starting Canary Traffic Shifting Pipeline...\n";

        for (int canaryWeight : shiftSteps_) {
            int stableWeight = 100 - canaryWeight;
            std::cout << "  ===> Shifting Traffic: Stable = " << stableWeight
                      << "%, Canary = " << canaryWeight << "%\n";
            proxy_->setTrafficSplit(stableWeight, canaryWeight);

            // Analysis Window: Sample metrics during step duration
            auto startStep = std::chrono::steady_clock::now();
            while (std::chrono::steady_clock::now() - startStep < stepDuration) {
                std::this_thread::sleep_for(stepDuration / 3);

                MetricSample sample = metricCollector();
                std::cout << "    [ANALYSIS] Canary Sample: P99 = " << std::fixed << std::setprecision(1)
                          << sample.p99LatencyMs << "ms, 5xx ErrorRate = "
                          << sample.errorRatePercent << "%, Sample Size = "
                          << sample.totalRequests << "\n";

                // Statistical Invariant Checks
                if (sample.errorRatePercent > maxAllowedErrorRate_ || sample.p99LatencyMs > maxAllowedP99Latency_) {
                    std::cout << "\n  🚨 [ALERT] METRIC BREACH DETECTED! P99="
                              << sample.p99LatencyMs << "ms (max " << maxAllowedP99Latency_
                              << "ms), Errors=" << sample.errorRatePercent << "% (max "
                              << maxAllowedErrorRate_ << "%)\n";
                    triggerInstantRollback();
                    return false; // Rollback executed
                }
            }
        }

        std::cout << "[PROGRESSIVE DELIVERY] Canary promotion fully validated! Promoting Canary to 100% Stable.\n";
        proxy_->setTrafficSplit(100, 0);
        return true;
    }

    void triggerInstantRollback() {
        std::cout << "[PROGRESSIVE DELIVERY] Executing INSTANT ROLLBACK: Draining Canary to 0%, Restoring Stable to 100%!\n";
        proxy_->setTrafficSplit(100, 0);
        aborted_ = true;

        // Drain canary pods in etcd
        auto pods = etcd_->listPods();
        for (auto& pod : pods) {
            if (pod->spec.version == "v2" || pod->spec.version == "v2-canary") {
                pod->status.isReady = false;
                pod->status.phase = PodPhase::Failed;
            }
        }
    }

    bool isAborted() const { return aborted_.load(); }
};

// =====================================================================================================================
// 7. SYNTHETIC TRAFFIC ENGINE & METRIC COLLECTOR
// =====================================================================================================================

class TrafficHarness {
private:
    std::shared_ptr<DataPlaneProxy> proxy_;
    std::shared_ptr<EtcdStore> etcd_;
    std::atomic<bool> loadRunning_{false};
    std::atomic<uint64_t> requestIdGen_{1};

    mutable std::mutex statsMtx_;
    std::vector<HttpResponse> responses_;
    std::atomic<uint64_t> totalRequests_{0};
    std::atomic<uint64_t> successfulRequests_{0};
    std::atomic<uint64_t> badGateway502_{0};
    std::atomic<uint64_t> internalError500_{0};
    std::atomic<uint64_t> serviceUnavailable503_{0};
    std::atomic<uint64_t> gatewayTimeout504_{0};

    std::vector<std::thread> clientThreads_;

public:
    TrafficHarness(std::shared_ptr<DataPlaneProxy> proxy, std::shared_ptr<EtcdStore> etcd)
        : proxy_(std::move(proxy)), etcd_(std::move(etcd)) {}

    ~TrafficHarness() {
        stopLoad();
    }

    void startLoad(int numThreads, int targetQpsPerThread) {
        loadRunning_ = true;
        auto interval = std::chrono::microseconds(1'000'000 / targetQpsPerThread);

        for (int i = 0; i < numThreads; ++i) {
            clientThreads_.emplace_back([this, interval, i]() {
                while (loadRunning_) {
                    auto start = std::chrono::steady_clock::now();
                    HttpRequest req{
                        requestIdGen_++,
                        "/api/v1/checkout",
                        "192.168.1." + std::to_string(i + 1),
                        start
                    };

                    // Fetch current pods snapshot from etcd
                    auto podsList = etcd_->listPods();
                    std::unordered_map<std::string, std::shared_ptr<Pod>> podMap;
                    for (const auto& p : podsList) {
                        podMap[p->name] = p;
                    }

                    HttpResponse resp = proxy_->forwardRequest(req, podMap);

                    totalRequests_++;
                    if (resp.statusCode == 200) successfulRequests_++;
                    else if (resp.statusCode == 502) badGateway502_++;
                    else if (resp.statusCode == 500) internalError500_++;
                    else if (resp.statusCode == 503) serviceUnavailable503_++;
                    else if (resp.statusCode == 504) gatewayTimeout504_++;

                    {
                        std::lock_guard lock(statsMtx_);
                        responses_.push_back(resp);
                    }

                    auto elapsed = std::chrono::steady_clock::now() - start;
                    if (elapsed < interval) {
                        std::this_thread::sleep_for(interval - elapsed);
                    }
                }
            });
        }
    }

    void stopLoad() {
        loadRunning_ = false;
        for (auto& t : clientThreads_) {
            if (t.joinable()) t.join();
        }
        clientThreads_.clear();
    }

    void resetStats() {
        std::lock_guard lock(statsMtx_);
        responses_.clear();
        totalRequests_ = 0;
        successfulRequests_ = 0;
        badGateway502_ = 0;
        internalError500_ = 0;
        serviceUnavailable503_ = 0;
        gatewayTimeout504_ = 0;
    }

    MetricSample sampleRecentMetrics(size_t windowSize = 500) {
        std::lock_guard lock(statsMtx_);
        if (responses_.empty()) {
            return {0.0, 0.0, 0};
        }

        size_t count = std::min(windowSize, responses_.size());
        auto startIt = responses_.end() - count;

        std::vector<double> latencies;
        latencies.reserve(count);
        size_t errors = 0;

        for (auto it = startIt; it != responses_.end(); ++it) {
            latencies.push_back(it->latencyMs);
            if (it->statusCode >= 500) {
                errors++;
            }
        }

        std::sort(latencies.begin(), latencies.end());
        size_t p99Idx = static_cast<size_t>(std::ceil(0.99 * latencies.size())) - 1;
        double p99 = latencies[p99Idx];
        double errRate = (static_cast<double>(errors) / count) * 100.0;

        return {p99, errRate, count};
    }

    void printSummary(const std::string& title) const {
        std::cout << "\n--------------------------------------------------------------------------------\n";
        std::cout << " SUMMARY REPORT: " << title << "\n";
        std::cout << "--------------------------------------------------------------------------------\n";
        std::cout << " Total Requests Issued:      " << totalRequests_.load() << "\n";
        std::cout << " Successful (200 OK):        " << successfulRequests_.load() << "\n";
        std::cout << " Bad Gateway (502):          " << badGateway502_.load() << " ";
        if (badGateway502_.load() > 0) {
            std::cout << " [INCURRED DOWNTIME / DROPPED PACKETS]";
        } else {
            std::cout << " [ZERO DOWNTIME CONFIRMED]";
        }
        std::cout << "\n";
        std::cout << " Internal Server Error (500): " << internalError500_.load() << "\n";
        std::cout << " Service Unavailable (503):   " << serviceUnavailable503_.load() << "\n";
        std::cout << " Gateway Timeout (504):       " << gatewayTimeout504_.load() << "\n";
        double dropRate = (totalRequests_.load() > 0)
            ? (100.0 * (badGateway502_.load() + gatewayTimeout504_.load()) / totalRequests_.load())
            : 0.0;
        std::cout << " Disruption Drop Rate:       " << std::fixed << std::setprecision(3) << dropRate << "%\n";
        std::cout << "--------------------------------------------------------------------------------\n";
    }

    uint64_t get502Count() const { return badGateway502_.load(); }
    uint64_t get503Count() const { return serviceUnavailable503_.load(); }
};

// =====================================================================================================================
// 8. GRAND CAPSTONE TEST RUNNER & VERIFICATION HARNESS
// =====================================================================================================================

void runScenarioA_RollingUpdateWithoutPreStop() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO A: Rolling Update WITHOUT preStop Hook (The Naive Race Condition Trap)\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Pod Spec: preStopHookDuration = 0ms (Container closes socket IMMEDIATELY on SIGTERM)\n";
    std::cout << "   - Data Plane: eBPF / kube-proxy propagation lag = 80ms\n";
    std::cout << "   - Traffic: 500 QPS concurrent continuous client load\n";
    std::cout << " Expected Result: Asynchronous race condition causes dropped TCP connections -> HTTP 502 Bad Gateway.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("checkout-service");
    proxy->setPropagationDelay(80ms);
    proxy->setTrafficSplit(100, 0);

    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);
    auto traffic = std::make_shared<TrafficHarness>(proxy, etcd);

    // Initial deployment: 4 pods of v1 (NO preStop)
    PodSpec v1Spec{
        "checkout-service", "v1", "checkout:1.0.0", 8080,
        15ms, 0ms /* NO PRESTOP */, 200ms, 0.0, 0.0
    };
    for (int i = 0; i < 4; ++i) {
        orchestrator->createPod(v1Spec, "v1");
    }
    std::this_thread::sleep_for(30ms);
    orchestrator->reconcileEndpoints();
    std::this_thread::sleep_for(100ms); // Wait for proxy to sync

    // Start load
    traffic->startLoad(4, 125); // 4 threads * 125 QPS = 500 QPS
    std::this_thread::sleep_for(100ms);

    // Trigger RollingUpdate to v1.1 without preStop
    DeploymentSpec depSpec{"checkout-service", 4, {1, 0}, v1Spec, {{"app", "checkout-service"}}};
    PodSpec newSpec{
        "checkout-service", "v1.1", "checkout:1.1.0", 8080,
        15ms, 0ms /* NO PRESTOP */, 200ms, 0.0, 0.0
    };
    orchestrator->executeRollingUpdate(depSpec, newSpec);

    std::this_thread::sleep_for(200ms);
    traffic->stopLoad();

    traffic->printSummary("Scenario A (No preStop Hook)");
    std::cout << " Verification: Bad Gateway 502 errors observed = " << traffic->get502Count() << "\n";
    assert(traffic->get502Count() > 0 && "Scenario A must reproduce the pod termination race condition!");
}

void runScenarioB_ZeroDowntimeRollingUpdateWithPreStop() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO B: Zero-Downtime Rolling Update WITH preStop Hook & PDB\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Pod Spec: preStopHookDuration = 120ms (Sleeps while data plane removes endpoint)\n";
    std::cout << "   - Data Plane: eBPF / kube-proxy propagation lag = 80ms (preStop > propagation lag)\n";
    std::cout << "   - Pod Disruption Budget: minAvailable = 3 (Protects quorum during eviction)\n";
    std::cout << "   - Traffic: 500 QPS concurrent continuous client load\n";
    std::cout << " Expected Result: 100% Zero Downtime. Zero dropped connections, 0 HTTP 502 errors.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("checkout-service");
    proxy->setPropagationDelay(80ms);
    proxy->setTrafficSplit(100, 0);

    // Configure Pod Disruption Budget
    etcd->putPDB(PodDisruptionBudget{"checkout-pdb", 3, 4, 1});

    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);
    auto traffic = std::make_shared<TrafficHarness>(proxy, etcd);

    // Initial deployment: 4 pods of v1 WITH preStop hook (120ms)
    PodSpec v1Spec{
        "checkout-service", "v1", "checkout:1.0.0", 8080,
        15ms, 120ms /* TUNED PRESTOP SLEEP */, 300ms, 0.0, 0.0
    };
    for (int i = 0; i < 4; ++i) {
        orchestrator->createPod(v1Spec, "v1");
    }
    std::this_thread::sleep_for(30ms);
    orchestrator->reconcileEndpoints();
    std::this_thread::sleep_for(100ms);

    // Start load
    traffic->startLoad(4, 125);
    std::this_thread::sleep_for(100ms);

    // Trigger Zero-Downtime RollingUpdate to v2 with preStop hook
    DeploymentSpec depSpec{"checkout-service", 4, {1, 0}, v1Spec, {{"app", "checkout-service"}}};
    PodSpec v2Spec{
        "checkout-service", "v2", "checkout:2.0.0", 8080,
        15ms, 120ms /* TUNED PRESTOP SLEEP */, 300ms, 0.0, 0.0
    };
    orchestrator->executeRollingUpdate(depSpec, v2Spec);

    std::this_thread::sleep_for(200ms);
    traffic->stopLoad();

    traffic->printSummary("Scenario B (Tuned preStop Hook + PDB)");
    std::cout << " Verification: Bad Gateway 502 errors observed = " << traffic->get502Count() << "\n";
    std::cout << " Verification: Service Unavailable 503 errors observed = " << traffic->get503Count() << "\n";
    assert(traffic->get502Count() == 0 && "Scenario B must achieve strictly ZERO 502 Bad Gateway errors!");
    assert(traffic->get503Count() == 0 && "Scenario B must achieve strictly ZERO 503 Service Unavailable errors!");
}

void runScenarioC_ProgressiveCanaryWithAutomatedRollback() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO C: Progressive Delivery Canary with Real-Time Statistical Rollback\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Traffic Splitter: Envoy weighted cluster (10% -> 25% -> 50% -> 100%)\n";
    std::cout << "   - Injected Fault: Canary v2-canary build has 15% 500 error rate & 120ms latency degradation\n";
    std::cout << "   - SRE SLA Thresholds: Max P99 Latency = 100ms, Max 5xx Error Rate = 2.0%\n";
    std::cout << " Expected Result: Automated anomaly detection catches SLA violation at step 2, triggers\n";
    std::cout << " instant rollback to 0% canary weight, preserving production availability.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("checkout-service");
    proxy->setPropagationDelay(20ms);
    proxy->setTrafficSplit(100, 0);

    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);
    auto traffic = std::make_shared<TrafficHarness>(proxy, etcd);
    auto canaryCtrl = std::make_shared<ProgressiveDeliveryController>(proxy, etcd);

    // Stable Pods (v1) - Healthy
    PodSpec v1Spec{
        "checkout-service", "v1", "checkout:1.0.0", 8080,
        10ms, 100ms, 300ms, 0.0 /* 0% errors */, 0.0 /* normal latency */
    };
    for (int i = 0; i < 4; ++i) {
        orchestrator->createPod(v1Spec, "v1");
    }

    // Canary Pods (v2-canary) - Injected Defect (15% error rate, 120ms latency)
    PodSpec v2DefectiveSpec{
        "checkout-service", "v2-canary", "checkout:2.0.0-rc1", 8080,
        10ms, 100ms, 300ms, 0.15 /* 15% errors */, 120.0 /* 120ms slow */
    };
    for (int i = 0; i < 2; ++i) {
        orchestrator->createPod(v2DefectiveSpec, "canary");
    }

    std::this_thread::sleep_for(30ms);
    orchestrator->reconcileEndpoints(true);
    std::this_thread::sleep_for(50ms);

    // Start background load
    traffic->startLoad(4, 150); // 600 QPS
    std::this_thread::sleep_for(50ms);

    // Run Canary Shifting Pipeline
    bool promotionSucceeded = canaryCtrl->executeCanaryPromotion([traffic]() {
        return traffic->sampleRecentMetrics(300);
    }, 150ms);

    std::this_thread::sleep_for(100ms);
    traffic->stopLoad();

    traffic->printSummary("Scenario C (Canary Automated Rollback)");
    std::cout << " Verification: Promotion Succeeded = " << (promotionSucceeded ? "YES" : "NO (AUTOMATED ROLLBACK)") << "\n";
    std::cout << " Verification: Canary Rollback Triggered = " << (canaryCtrl->isAborted() ? "SUCCESS" : "FAILED") << "\n";
    assert(!promotionSucceeded && "Canary with high error rate must be aborted!");
    assert(canaryCtrl->isAborted() && "Automated instant rollback must be executed!");
}

void runScenarioD_PodDisruptionBudgetEnforcement() {
    std::cout << "\n================================================================================\n";
    std::cout << " SCENARIO D: Pod Disruption Budget (PDB) Eviction Admission Control\n";
    std::cout << "================================================================================\n";
    std::cout << " Architectural Setup:\n";
    std::cout << "   - Cluster Replicas: 4 healthy pods running\n";
    std::cout << "   - PDB Policy: minAvailable = 3 (Quorum protection: at most 1 disruption allowed)\n";
    std::cout << "   - Chaos Event: Node drain attempts simultaneous concurrent evictions\n";
    std::cout << " Expected Result: First eviction accepted; second eviction rejected with 429 Too Many Requests.\n\n";

    auto etcd = std::make_shared<EtcdStore>();
    auto kubelet = std::make_shared<Kubelet>("worker-node-1", etcd);
    auto proxy = std::make_shared<DataPlaneProxy>("raft-cluster");
    auto orchestrator = std::make_shared<ClusterOrchestrator>(etcd, kubelet, proxy);

    // Setup PDB: minAvailable = 3
    etcd->putPDB(PodDisruptionBudget{"raft-pdb", 3, 4, 1});

    // Spawn 4 pods
    std::vector<std::shared_ptr<Pod>> pods;
    PodSpec spec{"raft-member", "v1", "etcd:v3.5", 2379, 10ms, 50ms, 200ms, 0.0, 0.0};
    for (int i = 0; i < 4; ++i) {
        pods.push_back(orchestrator->createPod(spec, "v1"));
    }
    std::this_thread::sleep_for(30ms);

    // Attempt first eviction
    bool evict1 = etcd->requestEviction(pods[0]->name);
    std::cout << " Eviction 1 for " << pods[0]->name << ": "
              << (evict1 ? "ADMITTED (Disruptions allowed consumed)" : "REJECTED") << "\n";
    assert(evict1 && "First eviction must be admitted within PDB quota!");

    // Mark pod 0 as terminating
    pods[0]->status.hasDeletionTimestamp = true;

    // Attempt second eviction while pod 0 is terminating
    bool evict2 = etcd->requestEviction(pods[1]->name);
    std::cout << " Eviction 2 for " << pods[1]->name << ": "
              << (evict2 ? "ADMITTED" : "REJECTED (429 Too Many Requests: PDB Quorum Protected!)") << "\n";
    assert(!evict2 && "Second eviction must be REJECTED to preserve minAvailable quorum!");

    std::cout << "[PDB CONTROLLER] Quorum invariant mathematically upheld. Zero service disruption.\n";
}

} // namespace CloudNative

// =====================================================================================================================
// MAIN ENTRY POINT
// =====================================================================================================================

int main() {
    std::cout << "================================================================================\n";
    std::cout << "  SILICON-TO-AI SYSTEMS ENGINEERING: DAY 70 GRAND CAPSTONE CRUCIBLE\n";
    std::cout << "  Zero-Downtime Deployments, Progressive Traffic Shifting & Chaos Verification\n";
    std::cout << "================================================================================\n";

    try {
        CloudNative::runScenarioA_RollingUpdateWithoutPreStop();
        CloudNative::runScenarioB_ZeroDowntimeRollingUpdateWithPreStop();
        CloudNative::runScenarioC_ProgressiveCanaryWithAutomatedRollback();
        CloudNative::runScenarioD_PodDisruptionBudgetEnforcement();

        std::cout << "\n================================================================================\n";
        std::cout << "  GRAND CAPSTONE CRUCIBLE VERIFICATION: ALL 4 SCENARIOS PASSED WITH 0 DEFECTS\n";
        std::cout << "================================================================================\n";
    } catch (const std::exception& ex) {
        std::cerr << "[FATAL EXCEPTION] " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
