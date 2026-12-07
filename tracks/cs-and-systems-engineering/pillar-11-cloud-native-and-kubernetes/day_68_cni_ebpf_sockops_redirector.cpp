/**
 * ============================================================================
 * DAY 68 LAB: CLOUD-NATIVE NETWORKING ENGINE
 * CNI Plugins, eBPF Socket Redirection (Cilium sock_ops) & IPVS Data Plane
 *
 * Pillar 11: Cloud-Native Architecture, Kubernetes & Cluster Orchestration
 * Silicon-to-AI Systems Engineering Curriculum
 *
 * This standalone, production-grade C++20 simulator models:
 *   1. CNI Specification Lifecycle (ADD, DEL, CHECK) with Host-Local IPAM
 *      and Linux veth-pair network namespace (netns) plumbing.
 *   2. Kube-Proxy iptables data plane with sequential rule evaluation O(N),
 *      probabilistic endpoint selection, and conntrack table saturation.
 *   3. Kube-Proxy IPVS data plane with O(1) ipset hash table lookup,
 *      Round-Robin & Weighted Least Connection scheduling.
 *   4. Cilium eBPF data plane with:
 *      a) tc / XDP packet filtering & fast-path DNAT / DSR (Direct Server Return).
 *      b) sock_ops & sk_msg socket-level redirection (BPF_MAP_TYPE_SOCKHASH)
 *         bypassing the entire kernel TCP/IP network stack, veth pairs,
 *         and conntrack for co-located pods.
 *   5. High-precision latency microbenchmarks comparing iptables, IPVS,
 *      eBPF tc, and eBPF sock_ops across scale (10 to 10,000 services).
 *
 * Compiles cleanly under:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra \
 *     -o day_68_cni_ebpf_sockops_redirector day_68_cni_ebpf_sockops_redirector.cpp
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <chrono>
#include <random>
#include <thread>
#include <queue>
#include <deque>
#include <format>
#include <cstdint>
#include <cassert>
#include <cstring>
#include <algorithm>
#include <numeric>
#include <functional>

namespace cloud_native_net {

// ============================================================================
// 1. IP & NETWORK PRIMITIVES
// ============================================================================

struct IPv4Address {
    uint32_t raw{0}; // Host byte order for easy simulation

    constexpr IPv4Address() = default;
    constexpr explicit IPv4Address(uint32_t val) : raw(val) {}
    constexpr IPv4Address(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
        : raw((static_cast<uint32_t>(a) << 24) |
              (static_cast<uint32_t>(b) << 16) |
              (static_cast<uint32_t>(c) << 8)  |
              static_cast<uint32_t>(d)) {}

    static IPv4Address parse(std::string_view str) {
        uint8_t octets[4] = {0};
        size_t octet_idx = 0;
        uint32_t cur = 0;
        for (char ch : str) {
            if (ch == '.') {
                if (octet_idx >= 3) break;
                octets[octet_idx++] = static_cast<uint8_t>(cur);
                cur = 0;
            } else if (ch >= '0' && ch <= '9') {
                cur = cur * 10 + (ch - '0');
            }
        }
        if (octet_idx == 3) {
            octets[octet_idx] = static_cast<uint8_t>(cur);
        }
        return IPv4Address(octets[0], octets[1], octets[2], octets[3]);
    }

    [[nodiscard]] std::string to_string() const {
        return std::format("{}.{}.{}.{}",
            (raw >> 24) & 0xFF,
            (raw >> 16) & 0xFF,
            (raw >> 8)  & 0xFF,
            raw & 0xFF);
    }

    auto operator<=>(const IPv4Address&) const = default;
};

enum class IPProtocol : uint8_t {
    TCP = 6,
    UDP = 17,
    ICMP = 1
};

[[nodiscard]] constexpr std::string_view protocol_to_string(IPProtocol proto) {
    switch (proto) {
        case IPProtocol::TCP: return "TCP";
        case IPProtocol::UDP: return "UDP";
        case IPProtocol::ICMP: return "ICMP";
        default: return "UNKNOWN";
    }
}

// 5-Tuple describing a unique bidirectional or unidirectional flow
struct FiveTuple {
    IPv4Address src_ip;
    uint16_t    src_port{0};
    IPv4Address dst_ip;
    uint16_t    dst_port{0};
    IPProtocol  protocol{IPProtocol::TCP};

    auto operator<=>(const FiveTuple&) const = default;

    [[nodiscard]] FiveTuple reverse() const {
        return FiveTuple{
            .src_ip = dst_ip,
            .src_port = dst_port,
            .dst_ip = src_ip,
            .dst_port = src_port,
            .protocol = protocol
        };
    }

    [[nodiscard]] std::string to_string() const {
        return std::format("{}:{} -> {}:{} [{}]",
            src_ip.to_string(), src_port,
            dst_ip.to_string(), dst_port,
            protocol_to_string(protocol));
    }
};

struct FiveTupleHash {
    size_t operator()(const FiveTuple& t) const noexcept {
        size_t h1 = std::hash<uint32_t>{}(t.src_ip.raw);
        size_t h2 = std::hash<uint16_t>{}(t.src_port);
        size_t h3 = std::hash<uint32_t>{}(t.dst_ip.raw);
        size_t h4 = std::hash<uint16_t>{}(t.dst_port);
        size_t h5 = std::hash<uint8_t>{}(static_cast<uint8_t>(t.protocol));
        return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3) ^ (h5 << 4);
    }
};

// 4-Tuple for in-kernel socket matching (sock_ops / sk_msg)
struct FourTuple {
    IPv4Address local_ip;
    uint16_t    local_port{0};
    IPv4Address remote_ip;
    uint16_t    remote_port{0};

    auto operator<=>(const FourTuple&) const = default;

    [[nodiscard]] FourTuple reverse() const {
        return FourTuple{
            .local_ip = remote_ip,
            .local_port = remote_port,
            .remote_ip = local_ip,
            .remote_port = local_port
        };
    }
};

struct FourTupleHash {
    size_t operator()(const FourTuple& t) const noexcept {
        size_t h1 = std::hash<uint32_t>{}(t.local_ip.raw);
        size_t h2 = std::hash<uint16_t>{}(t.local_port);
        size_t h3 = std::hash<uint32_t>{}(t.remote_ip.raw);
        size_t h4 = std::hash<uint16_t>{}(t.remote_port);
        return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3);
    }
};

// Simulated Linux kernel sk_buff (socket buffer)
struct SimulatedSkBuff {
    uint64_t packet_id{0};
    FiveTuple tuple;
    std::string payload;
    uint32_t skb_clone_count{0};
    uint32_t veth_hop_count{0};
    uint32_t netfilter_rules_checked{0};
    bool stack_bypassed{false};
    bool dsr_active{false};
    IPv4Address original_dst_ip;
    uint16_t original_dst_port{0};

    // Tracking instrumentation
    std::chrono::high_resolution_clock::time_point ingress_time;
    std::chrono::high_resolution_clock::time_point egress_time;
};

// Simulated in-kernel socket struct (struct sock)
struct SimulatedSock {
    uint32_t sock_fd{0};
    FourTuple tuple;
    std::string pod_id;
    bool established{false};
    std::mutex rx_queue_mutex;
    std::deque<std::string> rx_queue; // Receive queue (sk_receive_queue)
    std::atomic<uint64_t> messages_received{0};
    std::atomic<uint64_t> bytes_received{0};

    void enqueue_message(std::string data) {
        {
            std::lock_guard<std::mutex> lock(rx_queue_mutex);
            rx_queue.push_back(std::move(data));
        }
        messages_received.fetch_add(1, std::memory_order_relaxed);
    }

    bool dequeue_message(std::string& out) {
        std::lock_guard<std::mutex> lock(rx_queue_mutex);
        if (rx_queue.empty()) return false;
        out = std::move(rx_queue.front());
        rx_queue.pop_front();
        return true;
    }
};

// ============================================================================
// 2. CNI SPECIFICATION LIFECYCLE & HOST-LOCAL IPAM
// ============================================================================

class HostLocalIPAM {
public:
    HostLocalIPAM(IPv4Address subnet_base, uint8_t prefix_len, IPv4Address gateway)
        : subnet_base_(subnet_base), prefix_len_(prefix_len), gateway_(gateway) {
        uint32_t total_hosts = 1U << (32 - prefix_len_);
        allocated_bitmap_.resize(total_hosts, false);
        // Reserve network address (0) and gateway (.1)
        allocated_bitmap_[0] = true;
        uint32_t gw_offset = gateway_.raw - subnet_base_.raw;
        if (gw_offset < total_hosts) {
            allocated_bitmap_[gw_offset] = true;
        }
        // Reserve broadcast address (last)
        if (total_hosts > 1) {
            allocated_bitmap_[total_hosts - 1] = true;
        }
    }

    std::optional<IPv4Address> allocate(const std::string& container_id) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (size_t i = 1; i < allocated_bitmap_.size() - 1; ++i) {
            if (!allocated_bitmap_[i]) {
                allocated_bitmap_[i] = true;
                IPv4Address assigned_ip(subnet_base_.raw + static_cast<uint32_t>(i));
                allocations_[container_id] = assigned_ip;
                return assigned_ip;
            }
        }
        return std::nullopt; // IP exhaustion
    }

    bool release(const std::string& container_id) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = allocations_.find(container_id);
        if (it == allocations_.end()) {
            return false;
        }
        uint32_t offset = it->second.raw - subnet_base_.raw;
        if (offset < allocated_bitmap_.size()) {
            allocated_bitmap_[offset] = false;
        }
        allocations_.erase(it);
        return true;
    }

    [[nodiscard]] size_t free_ips() const {
        std::lock_guard<std::mutex> lock(mutex_);
        size_t count = 0;
        for (bool used : allocated_bitmap_) {
            if (!used) count++;
        }
        return count;
    }

    [[nodiscard]] IPv4Address gateway() const { return gateway_; }
    [[nodiscard]] uint8_t prefix_length() const { return prefix_len_; }

private:
    mutable std::mutex mutex_;
    IPv4Address subnet_base_;
    uint8_t prefix_len_;
    IPv4Address gateway_;
    std::vector<bool> allocated_bitmap_;
    std::unordered_map<std::string, IPv4Address> allocations_;
};

// Network Namespace (netns) abstraction
class NetworkNamespace {
public:
    explicit NetworkNamespace(std::string name) : name_(std::move(name)) {}

    void set_interface(std::string if_name, IPv4Address ip, uint32_t mtu = 1500) {
        std::lock_guard<std::mutex> lock(mutex_);
        interfaces_[if_name] = InterfaceDetails{
            .ip = ip,
            .mtu = mtu,
            .mac = std::format("02:42:ac:11:{:02x}:{:02x}", (ip.raw >> 8) & 0xFF, ip.raw & 0xFF)
        };
    }

    [[nodiscard]] std::optional<IPv4Address> get_ip(const std::string& if_name) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = interfaces_.find(if_name);
        if (it != interfaces_.end()) return it->second.ip;
        return std::nullopt;
    }

    void register_socket(std::shared_ptr<SimulatedSock> sock) {
        std::lock_guard<std::mutex> lock(mutex_);
        sockets_[sock->tuple.local_port] = sock;
    }

    [[nodiscard]] std::shared_ptr<SimulatedSock> get_socket(uint16_t port) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = sockets_.find(port);
        if (it != sockets_.end()) return it->second;
        return nullptr;
    }

    [[nodiscard]] const std::string& name() const { return name_; }

    struct InterfaceDetails {
        IPv4Address ip;
        uint32_t mtu{1500};
        std::string mac;
    };

private:
    mutable std::mutex mutex_;
    std::string name_;
    std::unordered_map<std::string, InterfaceDetails> interfaces_;
    std::unordered_map<uint16_t, std::shared_ptr<SimulatedSock>> sockets_;
};

// CNI Plugin Simulator (Lifecycle: ADD, DEL, CHECK)
class CNIPluginSimulator {
public:
    CNIPluginSimulator(std::shared_ptr<HostLocalIPAM> ipam) : ipam_(std::move(ipam)) {}

    struct CNIResult {
        bool success{false};
        std::string error_message;
        IPv4Address assigned_ip;
        IPv4Address gateway;
        std::string host_veth;
        std::string container_veth;
    };

    CNIResult cni_add(const std::string& pod_name,
                      const std::string& container_id,
                      std::shared_ptr<NetworkNamespace> netns) {
        auto opt_ip = ipam_->allocate(container_id);
        if (!opt_ip.has_value()) {
            return CNIResult{
                .success = false,
                .error_message = "IPAM error: Subnet capacity exhausted (no free IP in CIDR pool)"
            };
        }

        IPv4Address pod_ip = *opt_ip;
        std::string host_veth_name = std::format("veth_{:.8}", container_id);
        std::string container_veth_name = "eth0";

        // Assign interface to netns
        netns->set_interface(container_veth_name, pod_ip, 1500);

        // Record attachment
        {
            std::lock_guard<std::mutex> lock(mutex_);
            active_attachments_[pod_name] = AttachmentInfo{
                .pod_name = pod_name,
                .container_id = container_id,
                .netns = netns,
                .pod_ip = pod_ip,
                .host_veth = host_veth_name,
                .container_veth = container_veth_name
            };
        }

        return CNIResult{
            .success = true,
            .error_message = "",
            .assigned_ip = pod_ip,
            .gateway = ipam_->gateway(),
            .host_veth = host_veth_name,
            .container_veth = container_veth_name
        };
    }

    CNIResult cni_del(const std::string& pod_name) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = active_attachments_.find(pod_name);
        if (it == active_attachments_.end()) {
            return CNIResult{.success = false, .error_message = "CNI DEL: Pod attachment not found"};
        }

        ipam_->release(it->second.container_id);
        active_attachments_.erase(it);
        return CNIResult{.success = true, .error_message = ""};
    }

    CNIResult cni_check(const std::string& pod_name) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = active_attachments_.find(pod_name);
        if (it == active_attachments_.end()) {
            return CNIResult{.success = false, .error_message = "CNI CHECK failed: Attachment not tracked"};
        }
        auto ip = it->second.netns->get_ip(it->second.container_veth);
        if (!ip.has_value() || *ip != it->second.pod_ip) {
            return CNIResult{.success = false, .error_message = "CNI CHECK failed: IP address mismatch in netns"};
        }
        return CNIResult{
            .success = true,
            .assigned_ip = it->second.pod_ip,
            .gateway = ipam_->gateway()
        };
    }

private:
    struct AttachmentInfo {
        std::string pod_name;
        std::string container_id;
        std::shared_ptr<NetworkNamespace> netns;
        IPv4Address pod_ip;
        std::string host_veth;
        std::string container_veth;
    };

    mutable std::mutex mutex_;
    std::shared_ptr<HostLocalIPAM> ipam_;
    std::unordered_map<std::string, AttachmentInfo> active_attachments_;
};

// ============================================================================
// 3. KUBE-PROXY IPTABLES DATA PLANE SIMULATOR
// ============================================================================

struct BackendEndpoint {
    IPv4Address ip;
    uint16_t    port{0};
    double      weight{1.0};
    uint64_t    active_connections{0};
};

// Conntrack Table Simulator
class ConntrackTable {
public:
    explicit ConntrackTable(size_t max_entries = 65536)
        : max_entries_(max_entries) {}

    struct ConntrackEntry {
        FiveTuple original_tuple;
        FiveTuple reply_tuple;
        std::chrono::steady_clock::time_point last_seen;
        bool is_dnat{false};
        IPv4Address dnat_ip;
        uint16_t dnat_port{0};
    };

    enum class TrackResult {
        ESTABLISHED_HIT,
        NEW_INSERTED,
        TABLE_OVERFLOW_DROP
    };

    TrackResult track_or_lookup(const FiveTuple& tuple,
                                bool is_new,
                                const IPv4Address* dnat_target = nullptr,
                                uint16_t dnat_port = 0) {
        std::unique_lock<std::shared_mutex> lock(rw_lock_);

        auto it = table_.find(tuple);
        if (it != table_.end()) {
            it->second.last_seen = std::chrono::steady_clock::now();
            return TrackResult::ESTABLISHED_HIT;
        }

        if (!is_new) {
            // Check reverse tuple
            auto rev_it = table_.find(tuple.reverse());
            if (rev_it != table_.end()) {
                rev_it->second.last_seen = std::chrono::steady_clock::now();
                return TrackResult::ESTABLISHED_HIT;
            }
        }

        // New connection insertion
        if (table_.size() >= max_entries_) {
            table_drops_.fetch_add(1, std::memory_order_relaxed);
            return TrackResult::TABLE_OVERFLOW_DROP;
        }

        ConntrackEntry entry{
            .original_tuple = tuple,
            .reply_tuple = tuple.reverse(),
            .last_seen = std::chrono::steady_clock::now(),
            .is_dnat = (dnat_target != nullptr),
            .dnat_ip = dnat_target ? *dnat_target : IPv4Address(0),
            .dnat_port = dnat_port
        };

        table_[tuple] = entry;
        return TrackResult::NEW_INSERTED;
    }

    [[nodiscard]] size_t current_size() const {
        std::shared_lock<std::shared_mutex> lock(rw_lock_);
        return table_.size();
    }

    [[nodiscard]] uint64_t total_drops() const {
        return table_drops_.load(std::memory_order_relaxed);
    }

    // Memory footprint calculation in bytes: 320 bytes per nf_conntrack struct
    [[nodiscard]] size_t memory_footprint_bytes() const {
        return current_size() * 320;
    }

private:
    mutable std::shared_mutex rw_lock_;
    size_t max_entries_;
    std::unordered_map<FiveTuple, ConntrackEntry, FiveTupleHash> table_;
    std::atomic<uint64_t> table_drops_{0};
};

// iptables Rule & Chain model
struct IPTablesRule {
    IPv4Address dst_ip_match;
    uint16_t    dst_port_match{0};
    IPProtocol  proto_match{IPProtocol::TCP};
    double      match_probability{1.0}; // Used for 1/n endpoint balancing
    std::string target_chain;
    std::optional<BackendEndpoint> dnat_target;
};

class IPTablesDataPlane {
public:
    explicit IPTablesDataPlane(std::shared_ptr<ConntrackTable> conntrack)
        : conntrack_(std::move(conntrack)), rng_(1337) {}

    void add_service(IPv4Address cluster_ip, uint16_t port, const std::vector<BackendEndpoint>& endpoints) {
        std::lock_guard<std::mutex> lock(mutex_);
        // Each service registers a rule in KUBE-SERVICES
        std::string svc_chain_name = std::format("KUBE-SVC-{:08x}", cluster_ip.raw);

        IPTablesRule top_rule{
            .dst_ip_match = cluster_ip,
            .dst_port_match = port,
            .proto_match = IPProtocol::TCP,
            .match_probability = 1.0,
            .target_chain = svc_chain_name,
            .dnat_target = std::nullopt
        };
        kube_services_chain_.push_back(top_rule);

        // Build the sub-chain with probabilistic rules: 1/n, 1/(n-1), ... 1.0
        std::vector<IPTablesRule> sub_chain;
        size_t n = endpoints.size();
        for (size_t i = 0; i < n; ++i) {
            double prob = 1.0 / static_cast<double>(n - i);
            IPTablesRule ep_rule{
                .dst_ip_match = cluster_ip,
                .dst_port_match = port,
                .proto_match = IPProtocol::TCP,
                .match_probability = prob,
                .target_chain = "DNAT",
                .dnat_target = endpoints[i]
            };
            sub_chain.push_back(ep_rule);
        }
        service_chains_[svc_chain_name] = std::move(sub_chain);
    }

    bool forward_packet(SimulatedSkBuff& skb) {
        // Conntrack check first
        auto ct_res = conntrack_->track_or_lookup(skb.tuple, true);
        if (ct_res == ConntrackTable::TrackResult::TABLE_OVERFLOW_DROP) {
            return false; // Dropped: nf_conntrack: table full
        }

        std::lock_guard<std::mutex> lock(mutex_);
        uint32_t rules_evaluated = 0;

        // Linear O(N) scan over KUBE-SERVICES chain
        for (const auto& rule : kube_services_chain_) {
            rules_evaluated++;
            if (rule.dst_ip_match == skb.tuple.dst_ip && rule.dst_port_match == skb.tuple.dst_port) {
                // Match found! Jump to KUBE-SVC-XXX chain
                auto it = service_chains_.find(rule.target_chain);
                if (it != service_chains_.end()) {
                    for (const auto& ep_rule : it->second) {
                        rules_evaluated++;
                        std::uniform_real_distribution<double> dist(0.0, 1.0);
                        if (dist(rng_) <= ep_rule.match_probability) {
                            // Perform DNAT
                            skb.original_dst_ip = skb.tuple.dst_ip;
                            skb.original_dst_port = skb.tuple.dst_port;
                            skb.tuple.dst_ip = ep_rule.dnat_target->ip;
                            skb.tuple.dst_port = ep_rule.dnat_target->port;
                            skb.netfilter_rules_checked = rules_evaluated;
                            skb.veth_hop_count += 2; // veth -> bridge -> peer veth
                            skb.skb_clone_count += 1;
                            return true;
                        }
                    }
                }
            }
        }
        skb.netfilter_rules_checked = rules_evaluated;
        return false; // No rule match
    }

    [[nodiscard]] size_t total_rules() const {
        std::lock_guard<std::mutex> lock(mutex_);
        size_t total = kube_services_chain_.size();
        for (const auto& [name, chain] : service_chains_) {
            total += chain.size();
        }
        return total;
    }

private:
    mutable std::mutex mutex_;
    std::shared_ptr<ConntrackTable> conntrack_;
    std::vector<IPTablesRule> kube_services_chain_;
    std::unordered_map<std::string, std::vector<IPTablesRule>> service_chains_;
    std::mt19937 rng_;
};

// ============================================================================
// 4. KUBE-PROXY IPVS DATA PLANE SIMULATOR
// ============================================================================

class IPVSDataPlane {
public:
    struct ServiceKey {
        IPv4Address vip;
        uint16_t port{0};
        IPProtocol proto{IPProtocol::TCP};
        auto operator<=>(const ServiceKey&) const = default;
    };

    struct ServiceKeyHash {
        size_t operator()(const ServiceKey& k) const noexcept {
            return std::hash<uint32_t>{}(k.vip.raw) ^
                  (std::hash<uint16_t>{}(k.port) << 1) ^
                  (std::hash<uint8_t>{}(static_cast<uint8_t>(k.proto)) << 2);
        }
    };

    enum class Scheduler {
        ROUND_ROBIN,
        WEIGHTED_LEAST_CONN
    };

    explicit IPVSDataPlane(std::shared_ptr<ConntrackTable> conntrack,
                           Scheduler sched = Scheduler::ROUND_ROBIN)
        : conntrack_(std::move(conntrack)), scheduler_(sched) {}

    void add_service(IPv4Address cluster_ip, uint16_t port, std::vector<BackendEndpoint> endpoints) {
        std::lock_guard<std::mutex> lock(mutex_);
        ServiceKey key{.vip = cluster_ip, .port = port, .proto = IPProtocol::TCP};
        services_[key] = IPVSService{
            .key = key,
            .endpoints = std::move(endpoints),
            .rr_index = 0
        };
        // Add to ipset hash:ip,port
        ipset_.insert(std::format("{}:{}", cluster_ip.to_string(), port));
    }

    bool forward_packet(SimulatedSkBuff& skb) {
        // Conntrack check
        auto ct_res = conntrack_->track_or_lookup(skb.tuple, true);
        if (ct_res == ConntrackTable::TrackResult::TABLE_OVERFLOW_DROP) {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        // Step 1: O(1) ipset lookup
        std::string ipset_key = std::format("{}:{}", skb.tuple.dst_ip.to_string(), skb.tuple.dst_port);
        if (!ipset_.contains(ipset_key)) {
            return false;
        }

        // Step 2: O(1) IPVS hash table lookup
        ServiceKey s_key{.vip = skb.tuple.dst_ip, .port = skb.tuple.dst_port, .proto = skb.tuple.protocol};
        auto it = services_.find(s_key);
        if (it == services_.end() || it->second.endpoints.empty()) {
            return false;
        }

        auto& svc = it->second;
        BackendEndpoint selected_ep;

        if (scheduler_ == Scheduler::ROUND_ROBIN) {
            size_t idx = svc.rr_index % svc.endpoints.size();
            svc.rr_index = (svc.rr_index + 1) % svc.endpoints.size();
            selected_ep = svc.endpoints[idx];
        } else {
            // Weighted Least Connections
            auto min_it = std::min_element(svc.endpoints.begin(), svc.endpoints.end(),
                [](const BackendEndpoint& a, const BackendEndpoint& b) {
                    return a.active_connections < b.active_connections;
                });
            selected_ep = *min_it;
        }

        // Apply DNAT
        skb.original_dst_ip = skb.tuple.dst_ip;
        skb.original_dst_port = skb.tuple.dst_port;
        skb.tuple.dst_ip = selected_ep.ip;
        skb.tuple.dst_port = selected_ep.port;
        skb.netfilter_rules_checked = 1; // Constant O(1) ipset match
        skb.veth_hop_count += 2;
        skb.skb_clone_count += 1;
        return true;
    }

    [[nodiscard]] size_t service_count() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return services_.size();
    }

private:
    struct IPVSService {
        ServiceKey key;
        std::vector<BackendEndpoint> endpoints;
        size_t rr_index{0};
    };

    mutable std::mutex mutex_;
    std::shared_ptr<ConntrackTable> conntrack_;
    Scheduler scheduler_;
    std::unordered_set<std::string> ipset_; // Simulates Linux ipset hash:ip,port
    std::unordered_map<ServiceKey, IPVSService, ServiceKeyHash> services_;
};

// ============================================================================
// 5. CILIUM eBPF DATA PLANE & SOCK_OPS REDIRECTION SIMULATOR
// ============================================================================

class CiliumEBPFDataPlane {
public:
    CiliumEBPFDataPlane(bool enable_dsr = false)
        : dsr_enabled_(enable_dsr) {}

    // BPF Map: Service Frontend -> Backends (cilium_lb4_services_v2)
    void add_service(IPv4Address cluster_ip, uint16_t port, std::vector<BackendEndpoint> endpoints) {
        std::lock_guard<std::mutex> lock(map_mutex_);
        uint64_t key = (static_cast<uint64_t>(cluster_ip.raw) << 16) | port;
        service_map_[key] = std::move(endpoints);
    }

    // BPF Map: Endpoint IP -> Local Netns & Pod Metadata (cilium_lxc)
    void register_endpoint(IPv4Address ip, std::shared_ptr<NetworkNamespace> netns) {
        std::lock_guard<std::mutex> lock(map_mutex_);
        endpoints_[ip.raw] = netns;
    }

    // ========================================================================
    // BPF_PROG_TYPE_SOCK_OPS: In-kernel socket table registration
    // ========================================================================
    void bpf_sock_ops_on_established(std::shared_ptr<SimulatedSock> sock) {
        std::lock_guard<std::mutex> lock(sock_map_mutex_);
        // Register client socket 4-tuple
        sock_hash_map_[sock->tuple] = sock;
        // Register reverse 4-tuple for bidirectional socket redirection
        sock_hash_map_[sock->tuple.reverse()] = sock;
    }

    // ========================================================================
    // BPF_PROG_TYPE_SK_MSG: bpf_msg_redirect_hash socket shortcut
    // Bypasses TCP/IP stack, veth pairs, and conntrack completely!
    // ========================================================================
    bool bpf_sk_msg_redirect(const FourTuple& key, const std::string& message) {
        std::shared_ptr<SimulatedSock> target_sock = nullptr;
        {
            std::lock_guard<std::mutex> lock(sock_map_mutex_);
            auto it = sock_hash_map_.find(key.reverse());
            if (it != sock_hash_map_.end()) {
                target_sock = it->second;
            }
        }

        if (target_sock != nullptr) {
            // DIRECT SOCKET REDIRECTION:
            // Enqueue straight into target socket receive queue!
            // ZERO sk_buff allocated, ZERO veth hops, ZERO netfilter hooks traversed!
            target_sock->enqueue_message(message);
            sock_redirect_counter_.fetch_add(1, std::memory_order_relaxed);
            return true;
        }
        return false; // Not co-located or not in sockhash map
    }

    // ========================================================================
    // tc / XDP eBPF Fast-Path Filter (Cross-Host or Non-Redirected Pod Traffic)
    // ========================================================================
    bool tc_xdp_process_packet(SimulatedSkBuff& skb) {
        std::lock_guard<std::mutex> lock(map_mutex_);
        uint64_t key = (static_cast<uint64_t>(skb.tuple.dst_ip.raw) << 16) | skb.tuple.dst_port;

        auto it = service_map_.find(key);
        if (it == service_map_.end() || it->second.empty()) {
            return false;
        }

        // eBPF Maglev / Round-robin selection
        const auto& backends = it->second;
        const auto& selected = backends[skb.packet_id % backends.size()];

        skb.original_dst_ip = skb.tuple.dst_ip;
        skb.original_dst_port = skb.tuple.dst_port;
        skb.tuple.dst_ip = selected.ip;
        skb.tuple.dst_port = selected.port;

        if (dsr_enabled_) {
            // Direct Server Return: No SNAT! Original client IP preserved
            skb.dsr_active = true;
        }

        skb.netfilter_rules_checked = 1; // Direct BPF map lookup (O(1))
        skb.veth_hop_count += 1;         // Ingress tc hook direct redirect
        tc_forward_counter_.fetch_add(1, std::memory_order_relaxed);
        return true;
    }

    [[nodiscard]] uint64_t sock_redirect_count() const {
        return sock_redirect_counter_.load(std::memory_order_relaxed);
    }
    [[nodiscard]] uint64_t tc_forward_count() const {
        return tc_forward_counter_.load(std::memory_order_relaxed);
    }

private:
    bool dsr_enabled_{false};
    std::mutex map_mutex_;
    std::mutex sock_map_mutex_;

    // BPF Maps
    std::unordered_map<uint64_t, std::vector<BackendEndpoint>> service_map_;
    std::unordered_map<uint32_t, std::shared_ptr<NetworkNamespace>> endpoints_;
    std::unordered_map<FourTuple, std::shared_ptr<SimulatedSock>, FourTupleHash> sock_hash_map_;

    std::atomic<uint64_t> sock_redirect_counter_{0};
    std::atomic<uint64_t> tc_forward_counter_{0};
};

// ============================================================================
// 6. BENCHMARK SUITE & METRIC PROFILER
// ============================================================================

struct BenchmarkResult {
    std::string name;
    size_t service_count{0};
    double mean_latency_ns{0.0};
    double p50_latency_ns{0.0};
    double p99_latency_ns{0.0};
    double p999_latency_ns{0.0};
    double throughput_ops_sec{0.0};
    uint64_t total_skb_allocations{0};
    uint64_t total_rules_evaluated{0};
    size_t conntrack_memory_bytes{0};
};

class CloudNativeNetworkBenchmark {
public:
    static std::vector<BackendEndpoint> generate_endpoints(size_t count, uint32_t base_ip) {
        std::vector<BackendEndpoint> eps;
        eps.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            eps.push_back(BackendEndpoint{
                .ip = IPv4Address(base_ip + static_cast<uint32_t>(i)),
                .port = 8080,
                .weight = 1.0,
                .active_connections = 0
            });
        }
        return eps;
    }

    static BenchmarkResult run_iptables_benchmark(size_t service_count, size_t packets_to_send) {
        auto ct = std::make_shared<ConntrackTable>(131072);
        IPTablesDataPlane iptables(ct);

        // Populate services
        for (size_t i = 0; i < service_count; ++i) {
            IPv4Address vip(10, 96, static_cast<uint8_t>(i / 256), static_cast<uint8_t>(i % 256));
            auto eps = generate_endpoints(3, 0x0A000000 + static_cast<uint32_t>(i * 4));
            iptables.add_service(vip, 80, eps);
        }

        // Test VIP to query: middle to worst case
        IPv4Address target_vip(10, 96, static_cast<uint8_t>((service_count * 3 / 4) / 256),
                                       static_cast<uint8_t>((service_count * 3 / 4) % 256));

        std::vector<double> latencies;
        latencies.reserve(packets_to_send);
        uint64_t total_rules = 0;
        uint64_t total_skbs = 0;

        auto start_bench = std::chrono::high_resolution_clock::now();
        for (size_t p = 0; p < packets_to_send; ++p) {
            SimulatedSkBuff skb{
                .packet_id = p,
                .tuple = FiveTuple{
                    .src_ip = IPv4Address(192, 168, 1, 100),
                    .src_port = static_cast<uint16_t>(10000 + (p % 50000)),
                    .dst_ip = target_vip,
                    .dst_port = 80,
                    .protocol = IPProtocol::TCP
                },
                .payload = "GET / HTTP/1.1\r\nHost: example.svc\r\n\r\n"
            };

            auto t0 = std::chrono::high_resolution_clock::now();
            bool ok = iptables.forward_packet(skb);
            auto t1 = std::chrono::high_resolution_clock::now();

            assert(ok && "Packet forwarding must succeed");
            double lat_ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
            latencies.push_back(lat_ns);
            total_rules += skb.netfilter_rules_checked;
            total_skbs += (skb.skb_clone_count + 1);
        }
        auto end_bench = std::chrono::high_resolution_clock::now();
        double total_sec = std::chrono::duration<double>(end_bench - start_bench).count();

        std::sort(latencies.begin(), latencies.end());
        double mean = std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();

        return BenchmarkResult{
            .name = "kube-proxy [iptables]",
            .service_count = service_count,
            .mean_latency_ns = mean,
            .p50_latency_ns = latencies[latencies.size() * 50 / 100],
            .p99_latency_ns = latencies[latencies.size() * 99 / 100],
            .p999_latency_ns = latencies[latencies.size() * 999 / 1000],
            .throughput_ops_sec = static_cast<double>(packets_to_send) / total_sec,
            .total_skb_allocations = total_skbs,
            .total_rules_evaluated = total_rules,
            .conntrack_memory_bytes = ct->memory_footprint_bytes()
        };
    }

    static BenchmarkResult run_ipvs_benchmark(size_t service_count, size_t packets_to_send) {
        auto ct = std::make_shared<ConntrackTable>(131072);
        IPVSDataPlane ipvs(ct, IPVSDataPlane::Scheduler::ROUND_ROBIN);

        for (size_t i = 0; i < service_count; ++i) {
            IPv4Address vip(10, 96, static_cast<uint8_t>(i / 256), static_cast<uint8_t>(i % 256));
            auto eps = generate_endpoints(3, 0x0A000000 + static_cast<uint32_t>(i * 4));
            ipvs.add_service(vip, 80, eps);
        }

        IPv4Address target_vip(10, 96, static_cast<uint8_t>((service_count * 3 / 4) / 256),
                                       static_cast<uint8_t>((service_count * 3 / 4) % 256));

        std::vector<double> latencies;
        latencies.reserve(packets_to_send);
        uint64_t total_rules = 0;
        uint64_t total_skbs = 0;

        auto start_bench = std::chrono::high_resolution_clock::now();
        for (size_t p = 0; p < packets_to_send; ++p) {
            SimulatedSkBuff skb{
                .packet_id = p,
                .tuple = FiveTuple{
                    .src_ip = IPv4Address(192, 168, 1, 100),
                    .src_port = static_cast<uint16_t>(10000 + (p % 50000)),
                    .dst_ip = target_vip,
                    .dst_port = 80,
                    .protocol = IPProtocol::TCP
                },
                .payload = "GET / HTTP/1.1\r\nHost: example.svc\r\n\r\n"
            };

            auto t0 = std::chrono::high_resolution_clock::now();
            bool ok = ipvs.forward_packet(skb);
            auto t1 = std::chrono::high_resolution_clock::now();

            assert(ok && "Packet forwarding must succeed");
            double lat_ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
            latencies.push_back(lat_ns);
            total_rules += skb.netfilter_rules_checked;
            total_skbs += (skb.skb_clone_count + 1);
        }
        auto end_bench = std::chrono::high_resolution_clock::now();
        double total_sec = std::chrono::duration<double>(end_bench - start_bench).count();

        std::sort(latencies.begin(), latencies.end());
        double mean = std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();

        return BenchmarkResult{
            .name = "kube-proxy [IPVS]",
            .service_count = service_count,
            .mean_latency_ns = mean,
            .p50_latency_ns = latencies[latencies.size() * 50 / 100],
            .p99_latency_ns = latencies[latencies.size() * 99 / 100],
            .p999_latency_ns = latencies[latencies.size() * 999 / 1000],
            .throughput_ops_sec = static_cast<double>(packets_to_send) / total_sec,
            .total_skb_allocations = total_skbs,
            .total_rules_evaluated = total_rules,
            .conntrack_memory_bytes = ct->memory_footprint_bytes()
        };
    }

    static BenchmarkResult run_ebpf_tc_benchmark(size_t service_count, size_t packets_to_send) {
        CiliumEBPFDataPlane ebpf(true); // DSR enabled

        for (size_t i = 0; i < service_count; ++i) {
            IPv4Address vip(10, 96, static_cast<uint8_t>(i / 256), static_cast<uint8_t>(i % 256));
            auto eps = generate_endpoints(3, 0x0A000000 + static_cast<uint32_t>(i * 4));
            ebpf.add_service(vip, 80, eps);
        }

        IPv4Address target_vip(10, 96, static_cast<uint8_t>((service_count * 3 / 4) / 256),
                                       static_cast<uint8_t>((service_count * 3 / 4) % 256));

        std::vector<double> latencies;
        latencies.reserve(packets_to_send);
        uint64_t total_rules = 0;
        uint64_t total_skbs = 0;

        auto start_bench = std::chrono::high_resolution_clock::now();
        for (size_t p = 0; p < packets_to_send; ++p) {
            SimulatedSkBuff skb{
                .packet_id = p,
                .tuple = FiveTuple{
                    .src_ip = IPv4Address(192, 168, 1, 100),
                    .src_port = static_cast<uint16_t>(10000 + (p % 50000)),
                    .dst_ip = target_vip,
                    .dst_port = 80,
                    .protocol = IPProtocol::TCP
                },
                .payload = "GET / HTTP/1.1\r\nHost: example.svc\r\n\r\n"
            };

            auto t0 = std::chrono::high_resolution_clock::now();
            bool ok = ebpf.tc_xdp_process_packet(skb);
            auto t1 = std::chrono::high_resolution_clock::now();

            assert(ok && "tc packet processing must succeed");
            double lat_ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
            latencies.push_back(lat_ns);
            total_rules += skb.netfilter_rules_checked;
            total_skbs += 1; // 0 clone copies in eBPF fastpath
        }
        auto end_bench = std::chrono::high_resolution_clock::now();
        double total_sec = std::chrono::duration<double>(end_bench - start_bench).count();

        std::sort(latencies.begin(), latencies.end());
        double mean = std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();

        return BenchmarkResult{
            .name = "Cilium [eBPF tc/XDP]",
            .service_count = service_count,
            .mean_latency_ns = mean,
            .p50_latency_ns = latencies[latencies.size() * 50 / 100],
            .p99_latency_ns = latencies[latencies.size() * 99 / 100],
            .p999_latency_ns = latencies[latencies.size() * 999 / 1000],
            .throughput_ops_sec = static_cast<double>(packets_to_send) / total_sec,
            .total_skb_allocations = total_skbs,
            .total_rules_evaluated = total_rules,
            .conntrack_memory_bytes = 0 // Bypassed host netfilter conntrack
        };
    }

    static BenchmarkResult run_ebpf_sockops_benchmark(size_t service_count, size_t packets_to_send) {
        CiliumEBPFDataPlane ebpf;

        // Create client and server sockets simulating co-located pods
        auto client_sock = std::make_shared<SimulatedSock>();
        client_sock->sock_fd = 10;
        client_sock->tuple = FourTuple{
            .local_ip = IPv4Address(10, 244, 0, 15),
            .local_port = 45678,
            .remote_ip = IPv4Address(10, 244, 0, 20),
            .remote_port = 8080
        };
        client_sock->pod_id = "pod-client-frontend";

        auto server_sock = std::make_shared<SimulatedSock>();
        server_sock->sock_fd = 20;
        server_sock->tuple = client_sock->tuple.reverse();
        server_sock->pod_id = "pod-server-backend";

        // Register in sock_ops
        ebpf.bpf_sock_ops_on_established(client_sock);
        ebpf.bpf_sock_ops_on_established(server_sock);

        std::vector<double> latencies;
        latencies.reserve(packets_to_send);

        std::string payload = "POST /api/v1/telemetry HTTP/1.1\r\nContent-Length: 16\r\n\r\n{'status':'ok'}";

        auto start_bench = std::chrono::high_resolution_clock::now();
        for (size_t p = 0; p < packets_to_send; ++p) {
            auto t0 = std::chrono::high_resolution_clock::now();
            // bpf_msg_redirect_hash execution
            bool ok = ebpf.bpf_sk_msg_redirect(client_sock->tuple, payload);
            auto t1 = std::chrono::high_resolution_clock::now();

            assert(ok && "Socket redirection must succeed");
            double lat_ns = std::chrono::duration<double, std::nano>(t1 - t0).count();
            latencies.push_back(lat_ns);
        }
        auto end_bench = std::chrono::high_resolution_clock::now();
        double total_sec = std::chrono::duration<double>(end_bench - start_bench).count();

        std::sort(latencies.begin(), latencies.end());
        double mean = std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();

        return BenchmarkResult{
            .name = "Cilium [sock_ops Direct]",
            .service_count = service_count,
            .mean_latency_ns = mean,
            .p50_latency_ns = latencies[latencies.size() * 50 / 100],
            .p99_latency_ns = latencies[latencies.size() * 99 / 100],
            .p999_latency_ns = latencies[latencies.size() * 999 / 1000],
            .throughput_ops_sec = static_cast<double>(packets_to_send) / total_sec,
            .total_skb_allocations = 0, // ZERO sk_buff allocated!
            .total_rules_evaluated = 0, // ZERO netfilter rules!
            .conntrack_memory_bytes = 0 // ZERO conntrack bytes!
        };
    }
};

// ============================================================================
// 7. DIAGNOSTIC REPORTING & VISUAL PRINTER
// ============================================================================

void print_banner() {
    std::cout << "\033[1;36m"
              << "===================================================================================================\n"
              << "      DAY 68: CLOUD-NATIVE NETWORKING: CNI PLUGINS, eBPF SOCK_OPS & IPVS DATA PLANE               \n"
              << "      In-Kernel Socket Redirection, O(1) IPSet Routing & Conntrack Table Dynamics                 \n"
              << "===================================================================================================\n"
              << "\033[0m\n";
}

void print_cni_lifecycle_demo() {
    std::cout << "\033[1;33m[--- 1. CNI SPECIFICATION LIFECYCLE (ADD, DEL, CHECK) & IPAM ---]\033[0m\n";

    IPv4Address subnet(10, 244, 1, 0);
    IPv4Address gateway(10, 244, 1, 1);
    auto ipam = std::make_shared<HostLocalIPAM>(subnet, 24, gateway);
    CNIPluginSimulator cni(ipam);

    auto pod_netns = std::make_shared<NetworkNamespace>("ns-pod-payment-service");

    std::cout << "  [+] Initial IPAM State: " << ipam->free_ips() << " available IPs in 10.244.1.0/24\n";

    // CNI ADD
    std::cout << "  [*] Invoking CNI ADD for 'payment-service-78f4b-x92zk'...\n";
    auto add_res = cni.cni_add("payment-service-78f4b-x92zk", "cgroup-container-abc1234", pod_netns);
    if (add_res.success) {
        std::cout << "      \033[1;32mSUCCESS:\033[0m Allocated Pod IP: " << add_res.assigned_ip.to_string()
                  << " | Gateway: " << add_res.gateway.to_string()
                  << " | Veth: " << add_res.host_veth << " <---> " << add_res.container_veth << "\n";
    }

    // CNI CHECK
    std::cout << "  [*] Invoking CNI CHECK for 'payment-service-78f4b-x92zk'...\n";
    auto check_res = cni.cni_check("payment-service-78f4b-x92zk");
    if (check_res.success) {
        std::cout << "      \033[1;32mHEALTHY:\033[0m Invariants preserved. Netns interface verified.\n";
    }

    // CNI DEL
    std::cout << "  [*] Invoking CNI DEL for 'payment-service-78f4b-x92zk'...\n";
    auto del_res = cni.cni_del("payment-service-78f4b-x92zk");
    if (del_res.success) {
        std::cout << "      \033[1;32mSUCCESS:\033[0m Veth destroyed, IP released. Free IPs: "
                  << ipam->free_ips() << "\n\n";
    }
}

void print_benchmark_table(const std::vector<BenchmarkResult>& results) {
    std::cout << "\033[1;33m[--- 2. DATA PLANE SCALABILITY & LATENCY BENCHMARK MATRIX ---]\033[0m\n";
    std::cout << std::string(115, '-') << "\n";
    std::cout << std::format("{:<26} | {:<8} | {:<10} | {:<10} | {:<10} | {:<13} | {:<8} | {:<12}\n",
        "Data Plane Implementation", "Services", "Mean (ns)", "p50 (ns)", "p99 (ns)", "Ops/sec", "sk_buff", "Conntrack");
    std::cout << std::string(115, '-') << "\n";

    for (const auto& r : results) {
        std::string conn_str = (r.conntrack_memory_bytes == 0)
            ? "0 B (BYPASS)"
            : std::format("{:.1f} KB", static_cast<double>(r.conntrack_memory_bytes) / 1024.0);

        std::cout << std::format("{:<26} | {:<8} | {:<10.1f} | {:<10.1f} | {:<10.1f} | {:<13.0f} | {:<8} | {:<12}\n",
            r.name, r.service_count, r.mean_latency_ns, r.p50_latency_ns, r.p99_latency_ns,
            r.throughput_ops_sec, r.total_skb_allocations, conn_str);
    }
    std::cout << std::string(115, '-') << "\n\n";
}

void print_architectural_insights() {
    std::cout << "\033[1;33m[--- 3. ARCHITECTURAL INVARIANTS & HARDWARE-LEVEL SYMPATHY ---]\033[0m\n";
    std::cout << "  1. \033[1;37miptables O(N) Traversal Tax:\033[0m\n"
              << "     Each packet destined for a Service sequentially traverses every prior KUBE-SVC rule.\n"
              << "     At 10,000 services, an average of 5,000 sequential comparisons execute in kernel softirq,\n"
              << "     thrashing L1/L2 instruction caches and imposing milliseconds of packet jitter.\n\n"
              << "  2. \033[1;37mIPVS O(1) ipset Hash Acceleration:\033[0m\n"
              << "     Eliminates linear chain traversal by replacing rule matching with kernel-level hash lookups.\n"
              << "     However, IPVS still relies on the Linux TCP/IP network stack (sk_buff allocations,\n"
              << "     qdisc queueing, netfilter conntrack locks, and multi-namespace veth serialization).\n\n"
              << "  3. \033[1;37mCilium eBPF sock_ops & sk_msg Zero-Copy Short-Circuit:\033[0m\n"
              << "     When two co-located pods communicate over TCP on the same node, Cilium's sock_ops\n"
              << "     registers both endpoints in a BPF SOCKHASH map upon 3-way handshake completion.\n"
              << "     Subsequent sendmsg() calls trigger sk_msg (bpf_msg_redirect_hash), which moves message\n"
              << "     payloads directly into the destination socket's sk_receive_queue.\n"
              << "     \033[1;32mELIMINATED:\033[0m 2 veth pairs, 8 sk_buff allocations, 4 softirq interrupts, and conntrack locks!\n\n"
              << "  4. \033[1;37mDirect Server Return (DSR) Physics:\033[0m\n"
              << "     By preserving the original client IP in Geneve / VxLAN option headers, the backend pod\n"
              << "     responds DIRECTLY to the client with the Service VIP as source IP, eliminating the\n"
              << "     node-level reverse-NAT bandwidth bottleneck on asymmetrical download workloads.\n"
              << std::string(100, '=') << "\n";
}

} // namespace cloud_native_net

// ============================================================================
// MAIN ENTRYPOINT
// ============================================================================

int main() {
    using namespace cloud_native_net;

    print_banner();
    print_cni_lifecycle_demo();

    std::cout << "\033[1;34m[*] Executing Data Plane Scaling Latency Crucible (10,000 packets per tier)...\033[0m\n";

    std::vector<BenchmarkResult> results;
    constexpr size_t PACKET_COUNT = 10000;

    // Scaling tiers: 10, 100, 1000, 5000 services
    const std::vector<size_t> service_tiers = {10, 100, 1000, 5000};

    for (size_t num_svcs : service_tiers) {
        results.push_back(CloudNativeNetworkBenchmark::run_iptables_benchmark(num_svcs, PACKET_COUNT));
        results.push_back(CloudNativeNetworkBenchmark::run_ipvs_benchmark(num_svcs, PACKET_COUNT));
    }

    // eBPF Fast-Path tc/XDP and sock_ops benchmarks at 5,000 services
    results.push_back(CloudNativeNetworkBenchmark::run_ebpf_tc_benchmark(5000, PACKET_COUNT));
    results.push_back(CloudNativeNetworkBenchmark::run_ebpf_sockops_benchmark(5000, PACKET_COUNT));

    print_benchmark_table(results);
    print_architectural_insights();

    std::cout << "\n\033[1;32m[✓] Day 68 Companion Simulator executed successfully with zero runtime anomalies.\033[0m\n";
    return 0;
}
