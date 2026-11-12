// =====================================================================================================================
// DAY 67 COMPANION LAB: KUBELET INTERNALS, PLEG RELIST DYNAMICS, CRI & CGROUPS V2
// Modern C++20 Standalone Production-Grade Simulation Engine
//
// Key Subsystems Modeled:
//   1. Kubelet SyncLoop channel multiplexer (podConfig, plegCh, syncCh, housekeepingCh, probeCh)
//   2. Pod Lifecycle Event Generator (PLEG) relist loop, differential event detector, and watchdog
//   3. Mock CRI gRPC RuntimeService with configurable latency, D-state hang injection, and pod sandbox
//   4. Linux cgroups v2 subsystem: unified hierarchy, CFS bandwidth controller, memory.high/max, PSI
//   5. Kernel OOM Killer scorer (oom_score_adj calculation for Guaranteed, Burstable, BestEffort)
//
// Compile: clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_67_kubelet_pleg_container_runtime.cpp -o day_67_kubelet
// Run:     ./day_67_kubelet
// =====================================================================================================================

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <unordered_map>
#include <queue>
#include <memory>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <variant>
#include <optional>
#include <functional>
#include <algorithm>
#include <sstream>
#include <cassert>
#include <cmath>

namespace kubelet_sim {

using namespace std::chrono_literals;

// ---------------------------------------------------------------------------------------------------------------------
// 1. DOMAIN MODELS & ENUMERATIONS
// ---------------------------------------------------------------------------------------------------------------------

enum class QoSClass {
    Guaranteed,
    Burstable,
    BestEffort
};

inline std::string qosToString(QoSClass qos) {
    switch (qos) {
        case QoSClass::Guaranteed: return "Guaranteed";
        case QoSClass::Burstable:  return "Burstable";
        case QoSClass::BestEffort: return "BestEffort";
    }
    return "Unknown";
}

enum class ContainerState {
    Waiting,
    Running,
    Terminated,
    Unknown
};

inline std::string containerStateToString(ContainerState s) {
    switch (s) {
        case ContainerState::Waiting:    return "WAITING";
        case ContainerState::Running:    return "RUNNING";
        case ContainerState::Terminated: return "TERMINATED";
        case ContainerState::Unknown:    return "UNKNOWN";
    }
    return "UNKNOWN";
}

enum class PLEGEventType {
    ContainerStarted,
    ContainerDied,
    ContainerRemoved
};

inline std::string plegEventTypeToString(PLEGEventType t) {
    switch (t) {
        case PLEGEventType::ContainerStarted: return "ContainerStarted";
        case PLEGEventType::ContainerDied:    return "ContainerDied";
        case PLEGEventType::ContainerRemoved: return "ContainerRemoved";
    }
    return "Unknown";
}

struct PLEGEvent {
    std::string pod_id;
    std::string container_id;
    PLEGEventType event_type;
    std::chrono::system_clock::time_point timestamp;

    std::string toString() const {
        std::ostringstream oss;
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(timestamp.time_since_epoch()).count();
        oss << "[PLEG " << plegEventTypeToString(event_type) 
            << " | Pod: " << pod_id << " | Ctr: " << container_id << " | t=" << (ms % 100000) << "ms]";
        return oss.str();
    }
};

struct ContainerSpec {
    std::string name;
    std::string image;
    double cpu_limit_cores{0.0};       // 0.0 means uncapped
    double cpu_request_cores{0.0};
    uint64_t memory_limit_bytes{0};    // 0 means uncapped
    uint64_t memory_request_bytes{0};
};

struct PodSpec {
    std::string uid;
    std::string name;
    std::string namespace_name;
    QoSClass qos_class{QoSClass::BestEffort};
    std::vector<ContainerSpec> containers;

    static QoSClass computeQoS(const std::vector<ContainerSpec>& ctrs) {
        bool all_have_limits = true;
        bool all_limits_equal_requests = true;
        bool any_requests_or_limits = false;

        for (const auto& c : ctrs) {
            bool has_cpu_limit = (c.cpu_limit_cores > 0.0);
            bool has_mem_limit = (c.memory_limit_bytes > 0);
            bool has_cpu_req   = (c.cpu_request_cores > 0.0);
            bool has_mem_req   = (c.memory_request_bytes > 0);

            if (has_cpu_limit || has_mem_limit || has_cpu_req || has_mem_req) {
                any_requests_or_limits = true;
            }

            if (!has_cpu_limit || !has_mem_limit) {
                all_have_limits = false;
            }

            // In K8s, if limit is set without request, request defaults to limit
            double effective_cpu_req = has_cpu_req ? c.cpu_request_cores : c.cpu_limit_cores;
            uint64_t effective_mem_req = has_mem_req ? c.memory_request_bytes : c.memory_limit_bytes;

            if (std::abs(c.cpu_limit_cores - effective_cpu_req) > 1e-6) {
                all_limits_equal_requests = false;
            }
            if (c.memory_limit_bytes != effective_mem_req) {
                all_limits_equal_requests = false;
            }
        }

        if (!any_requests_or_limits) {
            return QoSClass::BestEffort;
        }
        if (all_have_limits && all_limits_equal_requests) {
            return QoSClass::Guaranteed;
        }
        return QoSClass::Burstable;
    }
};

struct ContainerRuntimeStatus {
    std::string id;
    std::string name;
    std::string pod_id;
    ContainerState state{ContainerState::Waiting};
    int exit_code{0};
    std::string exit_reason;
    std::chrono::steady_clock::time_point started_at;
    std::chrono::steady_clock::time_point finished_at;
};

// ---------------------------------------------------------------------------------------------------------------------
// 2. CGROUPS V2 SUBSYSTEM & CFS BANDWIDTH CONTROLLER SIMULATION
// ---------------------------------------------------------------------------------------------------------------------

struct PressureStallInfo {
    double some_pct{0.0};  // percentage of window where at least one thread stalled
    double full_pct{0.0};  // percentage of window where ALL threads stalled
    uint64_t total_stall_us{0};
};

struct CgroupV2Stats {
    uint64_t cpu_usage_us{0};
    uint64_t nr_periods{0};
    uint64_t nr_throttled{0};
    uint64_t throttled_time_us{0};

    uint64_t memory_current_bytes{0};
    uint64_t memory_anon_bytes{0};
    uint64_t memory_file_bytes{0};
    uint64_t memory_high_breaches{0};
    uint64_t oom_kill_events{0};

    PressureStallInfo cpu_psi;
    PressureStallInfo mem_psi;
    PressureStallInfo io_psi;
};

class CgroupV2Slice {
private:
    std::string cgroup_path_;
    int64_t cpu_quota_us_{-1};     // -1 corresponds to "max" in cgroups v2 cpu.max
    uint64_t cpu_period_us_{100000}; // Default 100ms CFS period
    uint64_t memory_high_{0};      // 0 means no throttle threshold
    uint64_t memory_max_{0};       // 0 means no hard limit
    int32_t oom_score_adj_{0};     // [-1000, 1000]

    mutable std::mutex mutex_;
    CgroupV2Stats stats_;

public:
    CgroupV2Slice(std::string path, double cpu_limit_cores, uint64_t period_us, 
                  uint64_t mem_high, uint64_t mem_max, int32_t oom_adj)
        : cgroup_path_(std::move(path)),
          cpu_period_us_(period_us),
          memory_high_(mem_high),
          memory_max_(mem_max),
          oom_score_adj_(oom_adj) 
    {
        if (cpu_limit_cores > 0.0) {
            cpu_quota_us_ = static_cast<int64_t>(std::floor(cpu_limit_cores * static_cast<double>(cpu_period_us_)));
        } else {
            cpu_quota_us_ = -1; // "max"
        }
    }

    std::string path() const { return cgroup_path_; }
    int32_t oomScoreAdj() const { return oom_score_adj_; }
    uint64_t memoryMax() const { return memory_max_; }
    uint64_t memoryHigh() const { return memory_high_; }

    // Simulates process thread CPU burst execution within a CFS period
    bool executeBurst(uint64_t thread_count, uint64_t thread_compute_us, uint64_t& throttled_duration_us) {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.nr_periods++;
        uint64_t aggregate_work_us = thread_count * thread_compute_us;

        if (cpu_quota_us_ < 0) {
            // Uncapped CPU (quota = max)
            stats_.cpu_usage_us += aggregate_work_us;
            throttled_duration_us = 0;
            return true;
        }

        uint64_t allowed_this_slice = static_cast<uint64_t>(cpu_quota_us_);
        if (aggregate_work_us <= allowed_this_slice) {
            stats_.cpu_usage_us += aggregate_work_us;
            throttled_duration_us = 0;
            return true;
        }

        // CFS Throttling triggered!
        stats_.cpu_usage_us += allowed_this_slice;
        uint64_t excess_work_us = aggregate_work_us - allowed_this_slice;
        stats_.nr_throttled++;
        stats_.throttled_time_us += excess_work_us;
        throttled_duration_us = excess_work_us;

        // Approximate PSI some/full stall
        stats_.cpu_psi.some_pct = std::min(100.0, (static_cast<double>(excess_work_us) / static_cast<double>(cpu_period_us_)) * 100.0);
        stats_.cpu_psi.total_stall_us += excess_work_us;
        if (thread_count > 1 && excess_work_us > allowed_this_slice) {
            stats_.cpu_psi.full_pct = std::min(100.0, stats_.cpu_psi.some_pct * 0.7);
        }

        return false; // throttled
    }

    // Allocate memory; returns false if memory.max breached (OOM Condition)
    enum class MemoryAllocResult {
        SuccessNormal,
        HighThrottled,
        MaxOOMKill
    };

    MemoryAllocResult allocateMemory(uint64_t anon_bytes, uint64_t file_bytes, uint64_t& reclaim_delay_us) {
        std::lock_guard<std::mutex> lock(mutex_);
        reclaim_delay_us = 0;
        uint64_t requested_total = stats_.memory_current_bytes + anon_bytes + file_bytes;

        // Check memory.max hard limit
        if (memory_max_ > 0 && requested_total > memory_max_) {
            stats_.oom_kill_events++;
            stats_.mem_psi.full_pct = 100.0;
            return MemoryAllocResult::MaxOOMKill;
        }

        stats_.memory_anon_bytes += anon_bytes;
        stats_.memory_file_bytes += file_bytes;
        stats_.memory_current_bytes = stats_.memory_anon_bytes + stats_.memory_file_bytes;

        // Check memory.high reclaim throttling threshold
        if (memory_high_ > 0 && stats_.memory_current_bytes > memory_high_) {
            stats_.memory_high_breaches++;
            // Calculate proportional delay penalty: synthetic kernel direct reclaim delay
            uint64_t excess = stats_.memory_current_bytes - memory_high_;
            double ratio = static_cast<double>(excess) / static_cast<double>(memory_high_);
            reclaim_delay_us = static_cast<uint64_t>(ratio * 10000.0); // up to 10ms delay
            stats_.mem_psi.some_pct = std::min(100.0, ratio * 80.0);
            stats_.mem_psi.total_stall_us += reclaim_delay_us;
            return MemoryAllocResult::HighThrottled;
        }

        return MemoryAllocResult::SuccessNormal;
    }

    CgroupV2Stats getStats() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return stats_;
    }

    void resetMemory() {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.memory_current_bytes = 0;
        stats_.memory_anon_bytes = 0;
        stats_.memory_file_bytes = 0;
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 3. OOM KILLER SCORING ENGINE
// ---------------------------------------------------------------------------------------------------------------------

class LinuxOOMScorer {
public:
    static int32_t computeOOMScoreAdj(QoSClass qos, uint64_t mem_request_bytes, uint64_t node_allocatable_bytes) {
        if (qos == QoSClass::Guaranteed) {
            // Guaranteed pods are protected against OOM (-997; -1000 is reserved for kubelet & init)
            return -997;
        }
        if (qos == QoSClass::BestEffort) {
            // BestEffort containers are the prime victims of OOM
            return 1000;
        }
        // Burstable: formula: 1000 - (1000 * request / nodeAllocatable)
        // Constrained between 2 and 999.
        if (node_allocatable_bytes == 0) return 999;
        double ratio = static_cast<double>(mem_request_bytes) / static_cast<double>(node_allocatable_bytes);
        int64_t score = 1000 - static_cast<int64_t>(std::floor(1000.0 * ratio));
        if (score > 999) score = 999;
        if (score < 2) score = 2;
        return static_cast<int32_t>(score);
    }

    // Evaluates badness score for a container:
    // badness = (memory_current / total_memory) * 1000 + oom_score_adj
    static int64_t computeBadness(uint64_t memory_current_bytes, uint64_t total_memory_bytes, int32_t oom_score_adj) {
        if (oom_score_adj == -1000) {
            return -1; // Unkillable
        }
        if (total_memory_bytes == 0) return 0;
        double usage_points = (static_cast<double>(memory_current_bytes) / static_cast<double>(total_memory_bytes)) * 1000.0;
        int64_t badness = static_cast<int64_t>(usage_points) + oom_score_adj;
        return std::max<int64_t>(0, badness);
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 4. MOCK CONTAINER RUNTIME INTERFACE (CRI) gRPC ENGINE
// ---------------------------------------------------------------------------------------------------------------------

class MockRuntimeService {
public:
    struct PodSandbox {
        std::string id;
        std::string name;
        std::string namespace_name;
        std::string netns_path;
        bool ready{true};
    };

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, PodSandbox> sandboxes_;
    std::unordered_map<std::string, ContainerRuntimeStatus> containers_;
    std::unordered_map<std::string, std::shared_ptr<CgroupV2Slice>> cgroups_;

    // Latency and fault injection dials
    std::atomic<uint64_t> rpc_delay_ms_{0};
    std::atomic<bool> inject_d_state_hang_{false};
    mutable std::atomic<uint64_t> rpc_call_counter_{0};

public:
    MockRuntimeService() = default;

    void setRpcDelay(uint64_t ms) { rpc_delay_ms_.store(ms); }
    void setDStateHang(bool hang) { inject_d_state_hang_.store(hang); }
    uint64_t getRpcCount() const { return rpc_call_counter_.load(); }

    void simulateRpcOverhead() const {
        rpc_call_counter_++;
        if (inject_d_state_hang_.load()) {
            // Emulate an uninterruptible sleep (D-state) during a disk I/O stall
            std::this_thread::sleep_for(3000ms);
        } else if (rpc_delay_ms_.load() > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(rpc_delay_ms_.load()));
        }
    }

    std::string runPodSandbox(const std::string& name, const std::string& ns) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        std::string sandbox_id = "sbx-" + name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 100000);
        PodSandbox sbx{sandbox_id, name, ns, "/var/run/netns/" + sandbox_id, true};
        sandboxes_[sandbox_id] = sbx;
        return sandbox_id;
    }

    void stopPodSandbox(const std::string& sandbox_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = sandboxes_.find(sandbox_id);
        if (it != sandboxes_.end()) {
            it->second.ready = false;
        }
    }

    void removePodSandbox(const std::string& sandbox_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        sandboxes_.erase(sandbox_id);
    }

    std::string createContainer(const std::string& pod_id, const ContainerSpec& spec, 
                                std::shared_ptr<CgroupV2Slice> cgroup) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        std::string ctr_id = "ctr-" + spec.name + "-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count() % 100000);
        ContainerRuntimeStatus status;
        status.id = ctr_id;
        status.name = spec.name;
        status.pod_id = pod_id;
        status.state = ContainerState::Waiting;
        status.exit_code = 0;

        containers_[ctr_id] = status;
        cgroups_[ctr_id] = cgroup;
        return ctr_id;
    }

    bool startContainer(const std::string& ctr_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = containers_.find(ctr_id);
        if (it == containers_.end()) return false;
        it->second.state = ContainerState::Running;
        it->second.started_at = std::chrono::steady_clock::now();
        return true;
    }

    bool stopContainer(const std::string& ctr_id, int exit_code, const std::string& reason) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = containers_.find(ctr_id);
        if (it == containers_.end()) return false;
        it->second.state = ContainerState::Terminated;
        it->second.exit_code = exit_code;
        it->second.exit_reason = reason;
        it->second.finished_at = std::chrono::steady_clock::now();
        return true;
    }

    bool removeContainer(const std::string& ctr_id) {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        cgroups_.erase(ctr_id);
        return containers_.erase(ctr_id) > 0;
    }

    std::vector<ContainerRuntimeStatus> listContainers() const {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<ContainerRuntimeStatus> list;
        list.reserve(containers_.size());
        for (const auto& [_, status] : containers_) {
            list.push_back(status);
        }
        return list;
    }

    std::optional<ContainerRuntimeStatus> containerStatus(const std::string& ctr_id) const {
        simulateRpcOverhead();
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = containers_.find(ctr_id);
        if (it != containers_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::shared_ptr<CgroupV2Slice> getCgroup(const std::string& ctr_id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cgroups_.find(ctr_id);
        if (it != cgroups_.end()) return it->second;
        return nullptr;
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 5. THREAD-SAFE CONCURRENT CHANNEL & MULTIPLEXER
// ---------------------------------------------------------------------------------------------------------------------

template <typename T>
class Channel {
private:
    std::queue<T> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool closed_{false};

public:
    void send(T value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (closed_) return;
            queue_.push(std::move(value));
        }
        cv_.notify_one();
    }

    bool receive(T& out_value, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (!cv_.wait_for(lock, timeout, [this]() { return !queue_.empty() || closed_; })) {
            return false; // Timed out
        }
        if (queue_.empty()) return false;
        out_value = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    bool tryReceive(T& out_value) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.empty()) return false;
        out_value = std::move(queue_.front());
        queue_.pop();
        return true;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            closed_ = true;
        }
        cv_.notify_all();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
};

// ---------------------------------------------------------------------------------------------------------------------
// 6. POD LIFECYCLE EVENT GENERATOR (PLEG) ENGINE
// ---------------------------------------------------------------------------------------------------------------------

class PodLifecycleEventGenerator {
public:
    using EventChannel = Channel<PLEGEvent>;

    struct Config {
        std::chrono::milliseconds relist_period{100ms}; // Normally 1000ms in production kubelet
        std::chrono::milliseconds healthy_threshold{1500ms}; // Normally 3 minutes in production
    };

private:
    Config config_;
    std::shared_ptr<MockRuntimeService> runtime_;
    std::shared_ptr<EventChannel> event_channel_;

    std::atomic<bool> running_{false};
    std::thread relist_thread_;

    // Internal cache of previous container states: map<pod_id, map<ctr_id, ContainerState>>
    std::unordered_map<std::string, std::unordered_map<std::string, ContainerState>> old_containers_cache_;
    std::mutex cache_mutex_;

    // PLEG Health Monitoring
    std::atomic<int64_t> last_relist_timestamp_ms_{0};
    std::atomic<uint64_t> relist_count_{0};
    std::atomic<uint64_t> max_relist_duration_ms_{0};
    std::atomic<bool> is_healthy_{true};

public:
    PodLifecycleEventGenerator(Config cfg, std::shared_ptr<MockRuntimeService> runtime, 
                               std::shared_ptr<EventChannel> ev_ch)
        : config_(cfg), runtime_(runtime), event_channel_(ev_ch) {}

    ~PodLifecycleEventGenerator() {
        stop();
    }

    void start() {
        if (running_.exchange(true)) return;
        auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        last_relist_timestamp_ms_.store(now_ms);

        relist_thread_ = std::thread([this]() {
            while (running_.load()) {
                auto start_time = std::chrono::steady_clock::now();
                relist();
                auto end_time = std::chrono::steady_clock::now();

                auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
                if (static_cast<uint64_t>(duration_ms) > max_relist_duration_ms_.load()) {
                    max_relist_duration_ms_.store(duration_ms);
                }

                auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time.time_since_epoch()).count();
                last_relist_timestamp_ms_.store(now_ms);
                relist_count_++;

                // Health check validation
                if (duration_ms > config_.healthy_threshold.count()) {
                    is_healthy_.store(false);
                } else {
                    is_healthy_.store(true);
                }

                std::this_thread::sleep_for(config_.relist_period);
            }
        });
    }

    void stop() {
        if (!running_.exchange(false)) return;
        if (relist_thread_.joinable()) {
            relist_thread_.join();
        }
    }

    // Core PLEG Relist Algorithm:
    // 1. Inquire container runtime for all containers across all pods.
    // 2. Partition containers by pod UID.
    // 3. Compute delta between current runtime state and old_containers_cache.
    // 4. Emit differential events: ContainerStarted, ContainerDied, ContainerRemoved.
    // 5. Commit new state to old_containers_cache.
    void relist() {
        std::vector<ContainerRuntimeStatus> runtime_containers = runtime_->listContainers();

        // Group current containers by pod
        std::unordered_map<std::string, std::unordered_map<std::string, ContainerState>> current_state;
        for (const auto& c : runtime_containers) {
            current_state[c.pod_id][c.id] = c.state;
        }

        std::lock_guard<std::mutex> lock(cache_mutex_);
        auto now_sys = std::chrono::system_clock::now();

        // Detect started & died containers
        for (const auto& [pod_id, ctr_map] : current_state) {
            auto old_it = old_containers_cache_.find(pod_id);
            if (old_it == old_containers_cache_.end()) {
                // Completely new pod or newly seen containers
                for (const auto& [ctr_id, state] : ctr_map) {
                    if (state == ContainerState::Running) {
                        event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerStarted, now_sys});
                    } else if (state == ContainerState::Terminated) {
                        event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerDied, now_sys});
                    }
                }
            } else {
                // Existing pod: examine container diffs
                const auto& old_ctr_map = old_it->second;
                for (const auto& [ctr_id, new_state] : ctr_map) {
                    auto old_ctr_it = old_ctr_map.find(ctr_id);
                    if (old_ctr_it == old_ctr_map.end()) {
                        // New container in existing pod
                        if (new_state == ContainerState::Running) {
                            event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerStarted, now_sys});
                        } else if (new_state == ContainerState::Terminated) {
                            event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerDied, now_sys});
                        }
                    } else {
                        ContainerState old_state = old_ctr_it->second;
                        if (old_state != new_state) {
                            if (new_state == ContainerState::Running) {
                                event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerStarted, now_sys});
                            } else if (new_state == ContainerState::Terminated) {
                                event_channel_->send(PLEGEvent{pod_id, ctr_id, PLEGEventType::ContainerDied, now_sys});
                            }
                        }
                    }
                }
            }
        }

        // Detect removed containers (present in old cache, absent from current)
        for (const auto& [pod_id, old_ctr_map] : old_containers_cache_) {
            auto curr_pod_it = current_state.find(pod_id);
            for (const auto& [old_ctr_id, _] : old_ctr_map) {
                if (curr_pod_it == current_state.end() || curr_pod_it->second.find(old_ctr_id) == curr_pod_it->second.end()) {
                    event_channel_->send(PLEGEvent{pod_id, old_ctr_id, PLEGEventType::ContainerRemoved, now_sys});
                }
            }
        }

        // Update internal cache
        old_containers_cache_ = std::move(current_state);
    }

    bool checkHealth(std::string& out_reason) const {
        auto now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        int64_t elapsed_since_last_relist = now_ms - last_relist_timestamp_ms_.load();

        if (elapsed_since_last_relist > config_.healthy_threshold.count() || !is_healthy_.load()) {
            std::ostringstream oss;
            oss << "PLEG is not healthy: relist took longer than threshold (" 
                << elapsed_since_last_relist << "ms > " << config_.healthy_threshold.count() << "ms)";
            out_reason = oss.str();
            return false;
        }
        out_reason = "PLEG is healthy";
        return true;
    }

    uint64_t getRelistCount() const { return relist_count_.load(); }
    uint64_t getMaxRelistDurationMs() const { return max_relist_duration_ms_.load(); }
};

// ---------------------------------------------------------------------------------------------------------------------
// 7. KUBELET SYNCLOOP & POD WORKERS MULTIPLEXER
// ---------------------------------------------------------------------------------------------------------------------

enum class PodUpdateType {
    Add,
    Update,
    Delete
};

struct PodUpdateMsg {
    PodUpdateType type;
    PodSpec spec;
};

struct ProbeResultMsg {
    std::string pod_id;
    std::string container_name;
    bool is_ready;
    bool is_alive;
};

class KubeletSyncLoop {
public:
    using PodConfigChan   = Channel<PodUpdateMsg>;
    using PLEGChan         = Channel<PLEGEvent>;
    using ProbeChan        = Channel<ProbeResultMsg>;

private:
    std::shared_ptr<MockRuntimeService> runtime_;
    std::shared_ptr<PodLifecycleEventGenerator> pleg_;

    // Multiplexed Ingress Channels
    std::shared_ptr<PodConfigChan> pod_config_ch_;
    std::shared_ptr<PLEGChan>      pleg_ch_;
    std::shared_ptr<ProbeChan>     probe_ch_;

    std::atomic<bool> running_{false};
    std::thread sync_loop_thread_;
    std::thread sync_ticker_thread_;
    std::thread housekeeping_ticker_thread_;
    std::thread node_status_thread_;

    // Ticker channels modeled internally
    Channel<bool> sync_ticker_ch_;
    Channel<bool> housekeeping_ticker_ch_;

    // Node state and pod inventory
    mutable std::mutex state_mutex_;
    std::unordered_map<std::string, PodSpec> pods_;
    std::unordered_map<std::string, std::string> pod_sandboxes_;
    std::unordered_map<std::string, std::vector<std::string>> pod_containers_;
    std::atomic<bool> node_ready_{true};

    // Metrics
    std::atomic<uint64_t> sync_loop_iterations_{0};
    std::atomic<uint64_t> pod_worker_dispatches_{0};
    std::atomic<uint64_t> housekeeping_runs_{0};

    const uint64_t node_allocatable_memory_bytes_{16ULL * 1024ULL * 1024ULL * 1024ULL}; // 16 GiB

public:
    KubeletSyncLoop(std::shared_ptr<MockRuntimeService> runtime,
                    std::shared_ptr<PodLifecycleEventGenerator> pleg,
                    std::shared_ptr<PodConfigChan> config_ch,
                    std::shared_ptr<PLEGChan> pleg_ch,
                    std::shared_ptr<ProbeChan> probe_ch)
        : runtime_(runtime), pleg_(pleg),
          pod_config_ch_(config_ch), pleg_ch_(pleg_ch), probe_ch_(probe_ch) {}

    ~KubeletSyncLoop() {
        stop();
    }

    void start() {
        if (running_.exchange(true)) return;

        // Sync Ticker Thread (fires periodic full sync signal every 200ms)
        sync_ticker_thread_ = std::thread([this]() {
            while (running_.load()) {
                std::this_thread::sleep_for(200ms);
                sync_ticker_ch_.send(true);
            }
        });

        // Housekeeping Ticker Thread (fires cleanup tick every 500ms)
        housekeeping_ticker_thread_ = std::thread([this]() {
            while (running_.load()) {
                std::this_thread::sleep_for(500ms);
                housekeeping_ticker_ch_.send(true);
            }
        });

        // Dedicated Node Status Manager Thread (decoupled from syncLoop gRPC calls)
        node_status_thread_ = std::thread([this]() {
            while (running_.load()) {
                std::this_thread::sleep_for(40ms);
                std::string reason;
                if (!pleg_->checkHealth(reason)) {
                    if (node_ready_.exchange(false)) {
                        std::cerr << ">>> [KUBELET ALERT] " << reason << " -> Transitioning Node to NotReady!\n";
                    }
                } else {
                    if (!node_ready_.exchange(true)) {
                        std::cout << ">>> [KUBELET RECOVERY] PLEG recovered -> Transitioning Node to Ready.\n";
                    }
                }
            }
        });

        // Main syncLoop Multiplexing Thread
        sync_loop_thread_ = std::thread([this]() {
            runSyncLoop();
        });
    }

    void stop() {
        if (!running_.exchange(false)) return;
        sync_ticker_ch_.close();
        housekeeping_ticker_ch_.close();

        if (sync_ticker_thread_.joinable()) sync_ticker_thread_.join();
        if (housekeeping_ticker_thread_.joinable()) housekeeping_ticker_thread_.join();
        if (node_status_thread_.joinable()) node_status_thread_.join();
        if (sync_loop_thread_.joinable()) sync_loop_thread_.join();
    }

    // Multiplexer implementing the Go-style select loop
    void runSyncLoop() {
        while (running_.load()) {
            sync_loop_iterations_++;

            // Multiplex channels in order of priority or non-blocking polling
            bool handled_work = false;

            // Channel A: Pod Config Updates (API Server mutations)
            PodUpdateMsg cfg_msg;
            if (pod_config_ch_->tryReceive(cfg_msg)) {
                handlePodUpdate(cfg_msg);
                handled_work = true;
            }

            // Channel B: PLEG Differential Events
            PLEGEvent pleg_msg;
            if (pleg_ch_->tryReceive(pleg_msg)) {
                handlePLEGEvent(pleg_msg);
                handled_work = true;
            }

            // Channel C: Periodic Sync Ticker
            bool sync_tick;
            if (sync_ticker_ch_.tryReceive(sync_tick)) {
                handleSyncTicker();
                handled_work = true;
            }

            // Channel D: Probe Results
            ProbeResultMsg probe_msg;
            if (probe_ch_->tryReceive(probe_msg)) {
                handleProbeResult(probe_msg);
                handled_work = true;
            }

            // Channel E: Housekeeping Ticker
            bool hk_tick;
            if (housekeeping_ticker_ch_.tryReceive(hk_tick)) {
                handleHousekeeping();
                handled_work = true;
            }

            // Prevent busy spinning when all channels are empty
            if (!handled_work) {
                std::this_thread::sleep_for(10ms);
            }
        }
    }

private:
    void handlePodUpdate(const PodUpdateMsg& msg) {
        pod_worker_dispatches_++;
        std::lock_guard<std::mutex> lock(state_mutex_);

        switch (msg.type) {
            case PodUpdateType::Add:
            case PodUpdateType::Update: {
                pods_[msg.spec.uid] = msg.spec;
                syncPodWorker(msg.spec);
                break;
            }
            case PodUpdateType::Delete: {
                killPodWorker(msg.spec.uid);
                pods_.erase(msg.spec.uid);
                break;
            }
        }
    }

    void handlePLEGEvent(const PLEGEvent& ev) {
        pod_worker_dispatches_++;
        std::lock_guard<std::mutex> lock(state_mutex_);
        auto it = pods_.find(ev.pod_id);
        if (it != pods_.end()) {
            // Re-sync pod to reconcile state after container death or start
            syncPodWorker(it->second);
        }
    }

    void handleSyncTicker() {
        std::lock_guard<std::mutex> lock(state_mutex_);
        for (const auto& [_, spec] : pods_) {
            syncPodWorker(spec);
        }
    }

    void handleProbeResult(const ProbeResultMsg& res) {
        std::lock_guard<std::mutex> lock(state_mutex_);
        if (!res.is_alive) {
            std::cout << "[SyncLoop] Liveness probe failed for pod " << res.pod_id 
                      << " container " << res.container_name << " -> Restarting container!\n";
            // Restart container logic
        }
    }

    void handleHousekeeping() {
        housekeeping_runs_++;
        // Prune dangling shims or unreferenced cgroups
    }

    // The pod worker synchronization routine: translates desired PodSpec into CRI invocations
    void syncPodWorker(const PodSpec& spec) {
        // Step 1: Ensure Pod Sandbox exists
        auto sbx_it = pod_sandboxes_.find(spec.uid);
        if (sbx_it == pod_sandboxes_.end()) {
            std::string sbx_id = runtime_->runPodSandbox(spec.name, spec.namespace_name);
            pod_sandboxes_[spec.uid] = sbx_id;
        }

        // Step 2: Compute oom_score_adj based on QoS
        uint64_t total_mem_req = 0;
        for (const auto& c : spec.containers) {
            total_mem_req += c.memory_request_bytes;
        }
        int32_t oom_adj = LinuxOOMScorer::computeOOMScoreAdj(spec.qos_class, total_mem_req, node_allocatable_memory_bytes_);

        // Step 3: Reconcile Containers
        auto& active_ctrs = pod_containers_[spec.uid];
        for (const auto& ctr_spec : spec.containers) {
            // Check if container already exists
            bool found = false;
            for (const auto& cid : active_ctrs) {
                auto st = runtime_->containerStatus(cid);
                if (st && st->name == ctr_spec.name && st->state == ContainerState::Running) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                // Configure cgroups v2 slice
                std::string cgroup_slice = "/sys/fs/cgroup/kubepods.slice/kubepods-" + 
                                           qosToString(spec.qos_class) + ".slice/pod" + spec.uid + "/" + ctr_spec.name;
                
                uint64_t mem_high = (ctr_spec.memory_limit_bytes > 0) ? static_cast<uint64_t>(ctr_spec.memory_limit_bytes * 0.85) : 0;
                auto cgroup = std::make_shared<CgroupV2Slice>(
                    cgroup_slice, ctr_spec.cpu_limit_cores, 100000, mem_high, ctr_spec.memory_limit_bytes, oom_adj);

                std::string cid = runtime_->createContainer(spec.uid, ctr_spec, cgroup);
                runtime_->startContainer(cid);
                active_ctrs.push_back(cid);
            }
        }
    }

    void killPodWorker(const std::string& pod_uid) {
        auto ctr_it = pod_containers_.find(pod_uid);
        if (ctr_it != pod_containers_.end()) {
            for (const auto& cid : ctr_it->second) {
                runtime_->stopContainer(cid, 0, "PodDeleted");
                runtime_->removeContainer(cid);
            }
            pod_containers_.erase(ctr_it);
        }

        auto sbx_it = pod_sandboxes_.find(pod_uid);
        if (sbx_it != pod_sandboxes_.end()) {
            runtime_->stopPodSandbox(sbx_it->second);
            runtime_->removePodSandbox(sbx_it->second);
            pod_sandboxes_.erase(sbx_it);
        }
    }

public:
    bool isNodeReady() const { return node_ready_.load(); }
    uint64_t getSyncLoopIterations() const { return sync_loop_iterations_.load(); }
    uint64_t getPodWorkerDispatches() const { return pod_worker_dispatches_.load(); }
};

} // namespace kubelet_sim

// =====================================================================================================================
// 8. VERIFICATION HARNESS & HANDS-ON CRUCIBLE SCENARIOS
// =====================================================================================================================

using namespace kubelet_sim;

void printBanner(const std::string& title) {
    std::cout << "\n====================================================================================================\n"
              << " " << title << "\n"
              << "====================================================================================================\n";
}

int main() {
    printBanner("KUBELET INTERNALS, PLEG DYNAMICS & CGROUPS V2 LAB INITIALIZATION");

    auto runtime = std::make_shared<MockRuntimeService>();
    auto pleg_ch = std::make_shared<Channel<PLEGEvent>>();
    auto pod_config_ch = std::make_shared<Channel<PodUpdateMsg>>();
    auto probe_ch = std::make_shared<Channel<ProbeResultMsg>>();

    PodLifecycleEventGenerator::Config pleg_cfg;
    pleg_cfg.relist_period = 50ms;
    pleg_cfg.healthy_threshold = 400ms;

    auto pleg = std::make_shared<PodLifecycleEventGenerator>(pleg_cfg, runtime, pleg_ch);
    auto sync_loop = std::make_shared<KubeletSyncLoop>(runtime, pleg, pod_config_ch, pleg_ch, probe_ch);

    pleg->start();
    sync_loop->start();

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 1: POD ADMISSION & PLEG DIFFERENTIAL EVENT GENERATION
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 1: POD ADMISSION & PLEG DIFFERENTIAL EVENT EMISSION");

    PodSpec pod1;
    pod1.uid = "pod-alpha-001";
    pod1.name = "payment-gateway";
    pod1.namespace_name = "prod";
    pod1.containers = {
        {"web", "registry.internal/payment:v2", 1.0, 1.0, 512ULL * 1024ULL * 1024ULL, 512ULL * 1024ULL * 1024ULL},
        {"sidecar-proxy", "registry.internal/envoy:v1.28", 0.5, 0.5, 256ULL * 1024ULL * 1024ULL, 256ULL * 1024ULL * 1024ULL}
    };
    pod1.qos_class = PodSpec::computeQoS(pod1.containers);

    std::cout << "[Admission] Submitting Pod: " << pod1.name << " (UID: " << pod1.uid 
              << ") | QoS: " << qosToString(pod1.qos_class) << "\n";
    pod_config_ch->send(PodUpdateMsg{PodUpdateType::Add, pod1});

    // Allow sync loop and PLEG to process
    std::this_thread::sleep_for(150ms);

    auto containers = runtime->listContainers();
    std::cout << "[Runtime Verification] Total Active Containers in CRI: " << containers.size() << "\n";
    for (const auto& c : containers) {
        std::cout << "  -> Container ID: " << c.id << " | Name: " << std::setw(15) << std::left << c.name 
                  << " | State: " << containerStateToString(c.state) << "\n";
    }
    assert(containers.size() == 2);
    assert(sync_loop->isNodeReady() == true);
    std::cout << "[PASS] Scenario 1 completed: Pod admitted, containers scheduled, PLEG relisted differential states.\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 2: CFS BANDWIDTH CONTROLLER QUOTA THROTTLING & PSI CALCULATION
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 2: CGROUPS V2 CFS BANDWIDTH QUOTA THROTTLING SIMULATION");

    std::string web_cid;
    for (const auto& c : containers) {
        if (c.name == "web") {
            web_cid = c.id;
            break;
        }
    }
    assert(!web_cid.empty());
    auto web_cgroup = runtime->getCgroup(web_cid);
    assert(web_cgroup != nullptr);

    std::cout << "[CFS Config] Slice: " << web_cgroup->path() << "\n"
              << "  -> Allocated: 1.0 Core (Quota: 100,000 us per 100,000 us CFS period)\n";

    // Test A: Normal burst within quota (4 threads running 20ms each = 80ms total <= 100ms quota)
    uint64_t throttled_us = 0;
    bool allowed = web_cgroup->executeBurst(4, 20000, throttled_us);
    std::cout << "[Workload A] 4 threads x 20ms = 80ms compute. Throttled: " 
              << (allowed ? "NO" : "YES") << " (Throttled Time: " << throttled_us << "us)\n";
    assert(allowed == true);

    // Test B: Spiky burst exceeding quota (8 threads running 25ms each = 200ms total > 100ms quota)
    allowed = web_cgroup->executeBurst(8, 25000, throttled_us);
    std::cout << "[Workload B] 8 threads x 25ms = 200ms compute. Throttled: " 
              << (allowed ? "NO" : "YES") << " (Throttled Time: " << throttled_us << "us)\n";
    assert(allowed == false);
    assert(throttled_us == 100000);

    auto stats = web_cgroup->getStats();
    std::cout << "[CFS Stats] Periods: " << stats.nr_periods << " | Throttled Periods: " << stats.nr_throttled 
              << " | Total Throttled Time: " << stats.throttled_time_us << "us\n"
              << "  -> CPU PSI Some Pressure: " << std::fixed << std::setprecision(1) << stats.cpu_psi.some_pct << "%\n";
    assert(stats.nr_throttled > 0);
    std::cout << "[PASS] Scenario 2 completed: Verified CFS multi-thread saturation and cgroups v2 throttling detection.\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 3: CGROUPS V2 MEMORY.HIGH RECLAIM & MEMORY.MAX OOM KILL
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 3: MEMORY.HIGH THROTTLE & MEMORY.MAX KERNEL OOM KILLER");

    uint64_t mem_limit = web_cgroup->memoryMax();
    uint64_t mem_high  = web_cgroup->memoryHigh();
    std::cout << "[Memory Bounds] memory.high: " << (mem_high / (1024 * 1024)) << " MiB | memory.max: " 
              << (mem_limit / (1024 * 1024)) << " MiB\n";

    // Step A: Normal memory allocation (300 MiB <= 435 MiB high)
    uint64_t delay_us = 0;
    auto res = web_cgroup->allocateMemory(300ULL * 1024ULL * 1024ULL, 0, delay_us);
    std::cout << "[Alloc A] 300 MiB -> Result: Normal (Reclaim delay: " << delay_us << "us)\n";
    assert(res == CgroupV2Slice::MemoryAllocResult::SuccessNormal);

    // Step B: Breaching memory.high threshold (additional 150 MiB -> 450 MiB > 435 MiB high)
    res = web_cgroup->allocateMemory(150ULL * 1024ULL * 1024ULL, 0, delay_us);
    std::cout << "[Alloc B] +150 MiB (Total: 450 MiB) -> Result: High Throttled! (Reclaim delay: " 
              << delay_us << "us)\n";
    assert(res == CgroupV2Slice::MemoryAllocResult::HighThrottled);
    assert(delay_us > 0);

    // Step C: Breaching memory.max hard limit (additional 100 MiB -> 550 MiB > 512 MiB max)
    res = web_cgroup->allocateMemory(100ULL * 1024ULL * 1024ULL, 0, delay_us);
    std::cout << "[Alloc C] +100 MiB (Total: 550 MiB) -> Result: MEMORY.MAX EXCEEDED! Triggering OOM Killer!\n";
    assert(res == CgroupV2Slice::MemoryAllocResult::MaxOOMKill);

    // Simulate OOM Killer invocation on the container
    int32_t oom_adj = web_cgroup->oomScoreAdj();
    int64_t badness = LinuxOOMScorer::computeBadness(550ULL * 1024ULL * 1024ULL, 16ULL * 1024ULL * 1024ULL * 1024ULL, oom_adj);
    std::cout << "[Kernel OOM Engine] Terminating PID with oom_score_adj=" << oom_adj 
              << " | Badness Score: " << badness << "\n";
    runtime->stopContainer(web_cid, 137, "OOMKilled");

    std::this_thread::sleep_for(150ms);
    auto dead_status = runtime->containerStatus(web_cid);
    assert(dead_status.has_value());
    assert(dead_status->state == ContainerState::Terminated);
    assert(dead_status->exit_code == 137);
    std::cout << "[PASS] Scenario 3 completed: Verified memory.high synthetic reclaim latency and OOM termination (Exit 137).\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 4: PLEG UNHEALTHY NODE FLAPPING UNDER RUNTIME D-STATE HANG
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 4: PLEG UNHEALTHY WATCHDOG TIMEOUT & NODE FLAPPING");

    std::cout << "[Chaos Injection] Simulating kernel D-state disk stall on CRI runtime socket (3000ms delay)...\n";
    runtime->setDStateHang(true);

    // Wait for PLEG relist thread to experience the hang and exceed its 400ms healthy threshold
    std::this_thread::sleep_for(600ms);

    std::string pleg_health_reason;
    bool pleg_healthy = pleg->checkHealth(pleg_health_reason);
    std::cout << "[PLEG Health Status] Healthy: " << (pleg_healthy ? "YES" : "NO") 
              << " | Diagnostics: " << pleg_health_reason << "\n";
    assert(!pleg_healthy);

    // The Kubelet syncLoop detects PLEG unhealthiness and flips NodeReady to false
    bool node_ready = sync_loop->isNodeReady();
    std::cout << "[Node Status Verification] NodeReady Condition: " << (node_ready ? "True" : "False") << "\n";
    assert(node_ready == false);

    std::cout << "[Chaos Recovery] Clearing CRI D-state hang and restoring normal runtime latency...\n";
    runtime->setDStateHang(false);
    std::this_thread::sleep_for(3000ms); // wait for in-flight D-state sleep to unwind and next clean relist

    pleg_healthy = pleg->checkHealth(pleg_health_reason);
    std::cout << "[Post-Recovery] PLEG Healthy: " << (pleg_healthy ? "YES" : "NO") 
              << " | NodeReady: " << (sync_loop->isNodeReady() ? "True" : "False") << "\n";
    assert(pleg_healthy == true);
    assert(sync_loop->isNodeReady() == true);
    std::cout << "[PASS] Scenario 4 completed: Verified PLEG watchdog trip on slow runtime and node condition flip.\n";

    // -----------------------------------------------------------------------------------------------------------------
    // SCENARIO 5: MULTI-CHANNEL SYNCLOOP MULTIPLEXING CONCURRENCY STRESS
    // -----------------------------------------------------------------------------------------------------------------
    printBanner("SCENARIO 5: CONCURRENT SYNCLOOP CHANNEL MULTIPLEXING STRESS TEST");

    std::cout << "[Stress Test] Firing concurrent pod updates, probe signals, and deletions...\n";
    std::vector<std::thread> stress_threads;

    for (int i = 0; i < 5; ++i) {
        stress_threads.emplace_back([i, pod_config_ch, probe_ch]() {
            PodSpec sp;
            sp.uid = "pod-stress-" + std::to_string(i);
            sp.name = "worker-" + std::to_string(i);
            sp.namespace_name = "load-test";
            sp.containers = {{"worker", "busybox:latest", 0.2, 0.2, 64ULL * 1024ULL * 1024ULL, 64ULL * 1024ULL}};
            sp.qos_class = QoSClass::Guaranteed;

            pod_config_ch->send(PodUpdateMsg{PodUpdateType::Add, sp});
            std::this_thread::sleep_for(10ms);
            probe_ch->send(ProbeResultMsg{sp.uid, "worker", true, true});
            std::this_thread::sleep_for(20ms);
            pod_config_ch->send(PodUpdateMsg{PodUpdateType::Delete, sp});
        });
    }

    for (auto& th : stress_threads) {
        th.join();
    }

    std::this_thread::sleep_for(200ms);

    std::cout << "\n[Telemetry Summary]\n"
              << "  -> SyncLoop Iterations Executed: " << sync_loop->getSyncLoopIterations() << "\n"
              << "  -> Pod Worker Dispatches:       " << sync_loop->getPodWorkerDispatches() << "\n"
              << "  -> PLEG Relists Completed:       " << pleg->getRelistCount() << "\n"
              << "  -> Max PLEG Relist Duration:     " << pleg->getMaxRelistDurationMs() << " ms\n"
              << "  -> Total CRI gRPC Calls:         " << runtime->getRpcCount() << "\n";

    sync_loop->stop();
    pleg->stop();

    printBanner("ALL 5 KUBELET / PLEG / CGROUPS V2 LAB SCENARIOS PASSED WITH ZERO FAULTS");
    return 0;
}
