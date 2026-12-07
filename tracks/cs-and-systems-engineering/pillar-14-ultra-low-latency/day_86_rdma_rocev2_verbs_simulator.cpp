/**
 * ====================================================================================================
 * DAY 86 STANDALONE LAB: RDMA, ROCEV2 & VERBS ARCHITECTURE SIMULATOR
 * ====================================================================================================
 * File: day_86_rdma_rocev2_verbs_simulator.cpp
 * Pillar: 14 (Ultra-Low Latency, Kernel Bypass & High-Frequency Systems)
 *
 * Description:
 *   Production-grade modern C++20 simulation of Remote Direct Memory Access (RDMA)
 *   over Converged Ethernet (RoCEv2) and the InfiniBand Verbs architecture.
 *
 * Microarchitectural Subsystems Simulated:
 *   1. Memory Region (MR) Registration: Pinned virtual buffers, Local Keys (lkey),
 *      Remote Keys (rkey), and RNIC Memory Translation Tables (MTT).
 *   2. Queue Pair (QP) State Machine: RESET -> INIT -> RTR -> RTS -> ERR.
 *   3. Send / Receive Queues & Completion Queues (CQ) with busy-wait polling (ibv_poll_cq).
 *   4. Zero-Copy Remote Direct Memory Access (RDMA_WRITE, RDMA_READ, ATOMIC_CAS) bypassing remote CPU.
 *   5. Two-Sided Message Passing (SEND / RECEIVE) requiring remote CPU WQE management.
 *   6. RoCEv2 Network Framing: 802.1Q VLAN (PCP), IPv4 (DSCP/ECN), UDP (Port 4791), BTH, RETH.
 *   7. Lossless Ethernet Dynamics: Priority Flow Control (PFC, 802.1Qbb), PAUSE frame
 *      headroom sizing, Explicit Congestion Notification (ECN/DCQCN), and PFC deadlock detection.
 *   8. Hardware Protection Keys: Detection and rejection of invalid lkey, rkey, and permissions.
 *   9. PCIe DMA Subsystem: Modeling PCIe Gen 5 x16 bandwidth, TLP overhead, and MTT cache hit/miss.
 *
 * Compilation:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Werror day_86_rdma_rocev2_verbs_simulator.cpp -o day_86_rdma_sim
 * ====================================================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <memory>
#include <array>
#include <chrono>
#include <thread>
#include <atomic>
#include <mutex>
#include <deque>
#include <unordered_map>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <cassert>
#include <algorithm>
#include <numeric>
#include <random>
#include <sstream>
#include <optional>

namespace rdma_sim {

// ============================================================================
// 1. CONSTANTS, ENUMS & VERBS DEFINITIONS
// ============================================================================

constexpr uint16_t ROCEV2_UDP_PORT = 4791;
constexpr size_t PAGE_SIZE_BYTES = 4096;
constexpr double PCIE_GEN5_X16_GBPS = 64.0; // ~64 GB/s theoretical bidirectional
constexpr uint64_t PCIE_TLP_LATENCY_NS = 120; // Host-to-device PCIe roundtrip overhead
constexpr uint64_t MTT_CACHE_HIT_NS = 10;
constexpr uint64_t MTT_CACHE_MISS_NS = 140;

enum class QpState : uint8_t {
    RESET = 0,
    INIT,
    RTR, // Ready To Receive
    RTS, // Ready To Send
    SQD, // Send Queue Draining
    SQE, // Send Queue Error
    ERR  // Error
};

inline const char* qp_state_to_string(QpState s) {
    switch (s) {
        case QpState::RESET: return "RESET";
        case QpState::INIT:  return "INIT";
        case QpState::RTR:   return "RTR";
        case QpState::RTS:   return "RTS";
        case QpState::SQD:   return "SQD";
        case QpState::SQE:   return "SQE";
        case QpState::ERR:   return "ERR";
    }
    return "UNKNOWN";
}

enum class WrOpcode : uint8_t {
    RDMA_WRITE = 0,
    RDMA_WRITE_WITH_IMM,
    RDMA_READ,
    SEND,
    SEND_WITH_IMM,
    ATOMIC_CMP_AND_SWP,
    ATOMIC_FETCH_AND_ADD
};

inline const char* opcode_to_string(WrOpcode op) {
    switch (op) {
        case WrOpcode::RDMA_WRITE:          return "RDMA_WRITE";
        case WrOpcode::RDMA_WRITE_WITH_IMM: return "RDMA_WRITE_WITH_IMM";
        case WrOpcode::RDMA_READ:           return "RDMA_READ";
        case WrOpcode::SEND:                return "SEND";
        case WrOpcode::SEND_WITH_IMM:       return "SEND_WITH_IMM";
        case WrOpcode::ATOMIC_CMP_AND_SWP:  return "ATOMIC_CMP_AND_SWP";
        case WrOpcode::ATOMIC_FETCH_AND_ADD:return "ATOMIC_FETCH_AND_ADD";
    }
    return "UNKNOWN";
}

enum class WcStatus : uint8_t {
    SUCCESS = 0,
    LOC_LEN_ERR,
    LOC_PROT_ERR,
    WR_FLUSH_ERR,
    REM_ACCESS_ERR,
    REM_OP_ERR,
    RETRY_EXC_ERR,
    CQ_OVERFLOW_ERR
};

inline const char* wc_status_to_string(WcStatus st) {
    switch (st) {
        case WcStatus::SUCCESS:         return "IBV_WC_SUCCESS";
        case WcStatus::LOC_LEN_ERR:     return "IBV_WC_LOC_LEN_ERR";
        case WcStatus::LOC_PROT_ERR:    return "IBV_WC_LOC_PROT_ERR";
        case WcStatus::WR_FLUSH_ERR:    return "IBV_WC_WR_FLUSH_ERR";
        case WcStatus::REM_ACCESS_ERR:  return "IBV_WC_REM_ACCESS_ERR";
        case WcStatus::REM_OP_ERR:      return "IBV_WC_REM_OP_ERR";
        case WcStatus::RETRY_EXC_ERR:   return "IBV_WC_RETRY_EXC_ERR";
        case WcStatus::CQ_OVERFLOW_ERR: return "IBV_WC_CQ_OVERFLOW_ERR";
    }
    return "UNKNOWN";
}

enum AccessFlags : uint32_t {
    IBV_ACCESS_LOCAL_WRITE   = (1 << 0),
    IBV_ACCESS_REMOTE_WRITE  = (1 << 1),
    IBV_ACCESS_REMOTE_READ   = (1 << 2),
    IBV_ACCESS_REMOTE_ATOMIC = (1 << 3)
};

enum SendFlags : uint32_t {
    IBV_SEND_NO_FLAGS  = 0,
    IBV_SEND_SIGNALED  = (1 << 0),
    IBV_SEND_INLINE    = (1 << 1),
    IBV_SEND_SOLICITED = (1 << 2)
};

// ============================================================================
// 2. VERBS WORK REQUESTS, WORK COMPLETIONS & SGE
// ============================================================================

struct ScatterGatherElement {
    uint64_t addr{0};
    uint32_t length{0};
    uint32_t lkey{0};
};

struct SendWorkRequest {
    uint64_t wr_id{0};
    WrOpcode opcode{WrOpcode::SEND};
    uint32_t send_flags{IBV_SEND_SIGNALED};
    std::vector<ScatterGatherElement> sg_list;
    uint64_t remote_addr{0};
    uint32_t rkey{0};
    uint32_t imm_data{0};
    uint64_t compare_add{0};
    uint64_t swap{0};
};

struct RecvWorkRequest {
    uint64_t wr_id{0};
    std::vector<ScatterGatherElement> sg_list;
};

struct WorkCompletion {
    uint64_t wr_id{0};
    WcStatus status{WcStatus::SUCCESS};
    WrOpcode opcode{WrOpcode::SEND};
    uint32_t vendor_err{0};
    uint32_t byte_len{0};
    uint32_t imm_data{0};
    uint32_t qp_num{0};
    uint32_t src_qp{0};
    uint64_t latency_ns{0};
};

// ============================================================================
// 3. MEMORY REGION (MR), PROTECTION DOMAIN (PD) & MEMORY TRANSLATION TABLE (MTT)
// ============================================================================

class MemoryRegion {
public:
    MemoryRegion(uint32_t pd_id, void* buffer, size_t length, uint32_t access_flags, uint32_t lkey, uint32_t rkey)
        : pd_id_(pd_id),
          virt_addr_(reinterpret_cast<uintptr_t>(buffer)),
          length_(length),
          access_flags_(access_flags),
          lkey_(lkey),
          rkey_(rkey),
          buffer_ptr_(static_cast<uint8_t*>(buffer))
    {
        // Populate simulated MTT (virtual page to physical page mapping)
        size_t num_pages = (length_ + PAGE_SIZE_BYTES - 1) / PAGE_SIZE_BYTES;
        physical_pages_.reserve(num_pages);
        for (size_t i = 0; i < num_pages; ++i) {
            uint64_t phys_bus_addr = 0x800000000000ULL + (static_cast<uint64_t>(lkey_) * 0x100000ULL) + (i * PAGE_SIZE_BYTES);
            physical_pages_.push_back(phys_bus_addr);
        }
    }

    uint32_t pd_id() const { return pd_id_; }
    uintptr_t virt_addr() const { return virt_addr_; }
    size_t length() const { return length_; }
    uint32_t access_flags() const { return access_flags_; }
    uint32_t lkey() const { return lkey_; }
    uint32_t rkey() const { return rkey_; }
    uint8_t* raw_buffer() { return buffer_ptr_; }
    const uint8_t* raw_buffer() const { return buffer_ptr_; }

    bool contains_range(uintptr_t addr, size_t len) const {
        if (addr < virt_addr_) return false;
        if (addr + len > virt_addr_ + length_) return false;
        return true;
    }

    uint64_t translate_virtual_to_physical(uintptr_t addr) const {
        if (addr < virt_addr_ || addr >= virt_addr_ + length_) return 0;
        size_t offset = addr - virt_addr_;
        size_t page_idx = offset / PAGE_SIZE_BYTES;
        size_t page_offset = offset % PAGE_SIZE_BYTES;
        return physical_pages_[page_idx] + page_offset;
    }

private:
    uint32_t pd_id_{0};
    uintptr_t virt_addr_{0};
    size_t length_{0};
    uint32_t access_flags_{0};
    uint32_t lkey_{0};
    uint32_t rkey_{0};
    uint8_t* buffer_ptr_{nullptr};
    std::vector<uint64_t> physical_pages_;
};

class ProtectionDomain {
public:
    explicit ProtectionDomain(uint32_t id) : id_(id) {}
    uint32_t id() const { return id_; }

    std::shared_ptr<MemoryRegion> register_memory(void* buffer, size_t length, uint32_t access_flags) {
        static std::atomic<uint32_t> next_key{1001};
        uint32_t lkey = next_key.fetch_add(1, std::memory_order_relaxed);
        uint32_t rkey = (access_flags & (IBV_ACCESS_REMOTE_WRITE | IBV_ACCESS_REMOTE_READ | IBV_ACCESS_REMOTE_ATOMIC)) 
                        ? (lkey ^ 0xA5A5A5A5) : 0;
        auto mr = std::make_shared<MemoryRegion>(id_, buffer, length, access_flags, lkey, rkey);
        registered_regions_[lkey] = mr;
        if (rkey != 0) {
            remote_regions_[rkey] = mr;
        }
        return mr;
    }

    std::shared_ptr<MemoryRegion> lookup_by_lkey(uint32_t lkey) const {
        auto it = registered_regions_.find(lkey);
        if (it != registered_regions_.end()) return it->second;
        return nullptr;
    }

    std::shared_ptr<MemoryRegion> lookup_by_rkey(uint32_t rkey) const {
        auto it = remote_regions_.find(rkey);
        if (it != remote_regions_.end()) return it->second;
        return nullptr;
    }

private:
    uint32_t id_;
    std::unordered_map<uint32_t, std::shared_ptr<MemoryRegion>> registered_regions_;
    std::unordered_map<uint32_t, std::shared_ptr<MemoryRegion>> remote_regions_;
};

// ============================================================================
// 4. COMPLETION QUEUE (CQ)
// ============================================================================

class CompletionQueue {
public:
    CompletionQueue(uint32_t id, size_t capacity)
        : id_(id), capacity_(capacity) {}

    uint32_t id() const { return id_; }
    size_t capacity() const { return capacity_; }

    bool push_completion(const WorkCompletion& wc) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (queue_.size() >= capacity_) {
            overflow_occurred_.store(true, std::memory_order_release);
            return false; // CQ Overflow
        }
        queue_.push_back(wc);
        return true;
    }

    int poll_cq(int max_entries, std::vector<WorkCompletion>& completions) {
        std::lock_guard<std::mutex> lock(mutex_);
        int polled = 0;
        while (!queue_.empty() && polled < max_entries) {
            completions.push_back(queue_.front());
            queue_.pop_front();
            polled++;
        }
        return polled;
    }

    bool has_overflowed() const {
        return overflow_occurred_.load(std::memory_order_acquire);
    }

    void reset_overflow() {
        overflow_occurred_.store(false, std::memory_order_release);
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

private:
    uint32_t id_{0};
    size_t capacity_{0};
    mutable std::mutex mutex_;
    std::deque<WorkCompletion> queue_;
    std::atomic<bool> overflow_occurred_{false};
};

// ============================================================================
// 5. ROCEV2 PACKET HEADER FORMATS & WIRE PROTOCOL
// ============================================================================

#pragma pack(push, 1)

struct EthernetVlanHeader {
    uint8_t  dest_mac[6]{0};
    uint8_t  src_mac[6]{0};
    uint16_t tpid{0x8100}; // 802.1Q VLAN Tag
    uint16_t tci{0};       // PCP (Priority Code Point: 3 bits for RDMA/RoCEv2) + DEI + VID
    uint16_t ether_type{0x0800}; // IPv4
};

struct Ipv4Header {
    uint8_t  version_ihl{0x45};
    uint8_t  dscp_ecn{0};  // DSCP (6 bits) + ECN (2 bits: 00=Non-ECT, 10=ECT(0), 11=CE)
    uint16_t total_length{0};
    uint16_t identification{0};
    uint16_t flags_fragment{0x4000}; // Don't Fragment
    uint8_t  ttl{64};
    uint8_t  protocol{17}; // UDP
    uint16_t checksum{0};
    uint32_t src_ip{0};
    uint32_t dest_ip{0};
};

struct UdpHeader {
    uint16_t src_port{0};
    uint16_t dest_port{ROCEV2_UDP_PORT}; // 4791
    uint16_t length{0};
    uint16_t checksum{0};
};

struct BaseTransportHeader { // BTH (12 bytes)
    uint8_t  opcode{0};
    uint8_t  flags{0};      // Solicited (1), MigReq (1), PadCount (2), TVer (4)
    uint16_t partition_key{0xFFFF};
    uint8_t  reserved{0};
    uint8_t  dest_qp[3]{0}; // 24-bit Destination QP Number
    uint8_t  ack_req{0};    // 1-bit Acknowledge Request
    uint8_t  psn[3]{0};     // 24-bit Packet Sequence Number
};

struct RdmaExtendedTransportHeader { // RETH (16 bytes)
    uint64_t virtual_address{0};
    uint32_t remote_key{0};
    uint32_t dma_length{0};
};

#pragma pack(pop)

struct RoCEv2Frame {
    EthernetVlanHeader eth;
    Ipv4Header         ip;
    UdpHeader          udp;
    BaseTransportHeader bth;
    std::optional<RdmaExtendedTransportHeader> reth;
    std::vector<uint8_t> payload;
    uint32_t           icrc{0};

    size_t wire_size() const {
        return sizeof(EthernetVlanHeader) + sizeof(Ipv4Header) + sizeof(UdpHeader) +
               sizeof(BaseTransportHeader) + (reth.has_value() ? sizeof(RdmaExtendedTransportHeader) : 0) +
               payload.size() + 4 /* ICRC */ + 4 /* FCS */;
    }
};

// ============================================================================
// 6. LOSSLESS ETHERNET FABRIC: PFC, PAUSE FRAMES & ECN CONGESTION SIMULATOR
// ============================================================================

struct FabricMetrics {
    std::atomic<uint64_t> total_packets_routed{0};
    std::atomic<uint64_t> pfc_pause_frames_generated{0};
    std::atomic<uint64_t> pfc_pause_duration_ns{0};
    std::atomic<uint64_t> ecn_marked_packets{0};
    std::atomic<uint64_t> packets_dropped{0};
    std::atomic<uint64_t> deadlock_cycles_detected{0};
};

class LosslessSwitchPort {
public:
    LosslessSwitchPort(size_t buffer_limit_bytes, size_t pfc_xoff_threshold, size_t pfc_xon_threshold,
                       size_t ecn_kmin, size_t ecn_kmax)
        : buffer_limit_bytes_(buffer_limit_bytes),
          pfc_xoff_threshold_(pfc_xoff_threshold),
          pfc_xon_threshold_(pfc_xon_threshold),
          ecn_kmin_(ecn_kmin),
          ecn_kmax_(ecn_kmax) {}

    bool ingress_packet(RoCEv2Frame& packet, FabricMetrics& metrics, uint64_t current_time_ns) {
        size_t pkt_len = packet.wire_size();

        // Check if buffer is completely exhausted (fatal packet drop in non-hardened switch)
        if (current_occupancy_bytes_ + pkt_len > buffer_limit_bytes_) {
            metrics.packets_dropped.fetch_add(1, std::memory_order_relaxed);
            return false;
        }

        // Enqueue packet
        current_occupancy_bytes_ += pkt_len;
        metrics.total_packets_routed.fetch_add(1, std::memory_order_relaxed);

        // ECN Marking Logic (RED algorithm according to RFC 3168 / DCQCN)
        if (current_occupancy_bytes_ > ecn_kmin_) {
            if (current_occupancy_bytes_ >= ecn_kmax_) {
                // Mark CE (11) deterministically
                packet.ip.dscp_ecn = (packet.ip.dscp_ecn & 0xFC) | 0x03;
                metrics.ecn_marked_packets.fetch_add(1, std::memory_order_relaxed);
            } else {
                // Probabilistic marking between Kmin and Kmax
                double p = static_cast<double>(current_occupancy_bytes_ - ecn_kmin_) /
                           static_cast<double>(ecn_kmax_ - ecn_kmin_);
                if (prob_dist_(rng_) < p) {
                    packet.ip.dscp_ecn = (packet.ip.dscp_ecn & 0xFC) | 0x03;
                    metrics.ecn_marked_packets.fetch_add(1, std::memory_order_relaxed);
                }
            }
        }

        // Priority Flow Control (PFC, IEEE 802.1Qbb) trigger
        if (current_occupancy_bytes_ >= pfc_xoff_threshold_ && !pfc_pause_active_) {
            pfc_pause_active_ = true;
            metrics.pfc_pause_frames_generated.fetch_add(1, std::memory_order_relaxed);
            pause_start_ns_ = current_time_ns;
            // Standard PAUSE quanta: 65535 * 512 bit-times (~335 us at 100GbE)
            pfc_pause_remaining_ns_ = 335000;
            metrics.pfc_pause_duration_ns.fetch_add(pfc_pause_remaining_ns_, std::memory_order_relaxed);
        }

        return true;
    }

    void drain_bytes(size_t bytes, uint64_t elapsed_ns) {
        if (bytes >= current_occupancy_bytes_) {
            current_occupancy_bytes_ = 0;
        } else {
            current_occupancy_bytes_ -= bytes;
        }

        // Check if occupancy dropped below XON threshold to release PAUSE
        if (pfc_pause_active_ && current_occupancy_bytes_ <= pfc_xon_threshold_) {
            pfc_pause_active_ = false;
            pfc_pause_remaining_ns_ = 0;
        } else if (pfc_pause_active_) {
            if (elapsed_ns >= pfc_pause_remaining_ns_) {
                pfc_pause_remaining_ns_ = 0;
                pfc_pause_active_ = false;
            } else {
                pfc_pause_remaining_ns_ -= elapsed_ns;
            }
        }
    }

    void reset_buffer() {
        current_occupancy_bytes_ = 0;
        pfc_pause_active_ = false;
        pause_start_ns_ = 0;
        pfc_pause_remaining_ns_ = 0;
    }

    bool is_pfc_paused() const { return pfc_pause_active_; }
    size_t current_occupancy() const { return current_occupancy_bytes_; }
    size_t buffer_limit() const { return buffer_limit_bytes_; }
    size_t xoff_threshold() const { return pfc_xoff_threshold_; }

private:
    size_t buffer_limit_bytes_{0};
    size_t pfc_xoff_threshold_{0};
    size_t pfc_xon_threshold_{0};
    size_t ecn_kmin_{0};
    size_t ecn_kmax_{0};

    size_t current_occupancy_bytes_{0};
    bool pfc_pause_active_{false};
    uint64_t pause_start_ns_{0};
    uint64_t pfc_pause_remaining_ns_{0};

    std::mt19937 rng_{1337};
    std::uniform_real_distribution<double> prob_dist_{0.0, 1.0};
};

// ============================================================================
// 7. RDMA NETWORK INTERFACE CARD (RNIC) & PCIE ENGINE
// ============================================================================

class HostNode; // Forward declaration

class RNIC {
public:
    RNIC(uint32_t rnic_id, HostNode* parent_host);

    uint32_t id() const { return rnic_id_; }
    HostNode* host() const { return host_; }

    // MTT Caching Engine
    bool lookup_mtt(uintptr_t vaddr, uint64_t& paddr, uint64_t& access_latency_ns) {
        uintptr_t page_num = vaddr / PAGE_SIZE_BYTES;
        auto it = mtt_tlb_cache_.find(page_num);
        if (it != mtt_tlb_cache_.end()) {
            paddr = it->second;
            access_latency_ns += MTT_CACHE_HIT_NS;
            mtt_cache_hits_++;
            return true;
        }
        // Cache miss: initiate PCIe memory walk to Host RAM
        access_latency_ns += MTT_CACHE_MISS_NS;
        mtt_cache_misses_++;
        return false;
    }

    void insert_mtt(uintptr_t vaddr, uint64_t paddr) {
        uintptr_t page_num = vaddr / PAGE_SIZE_BYTES;
        mtt_tlb_cache_[page_num] = paddr;
    }

    // Hardware DMA transfer simulation
    uint64_t calculate_dma_time_ns(size_t bytes) const {
        // PCIe Gen 5 x16: ~64 GB/s = 64 bytes/ns
        double transfer_time = static_cast<double>(bytes) / PCIE_GEN5_X16_GBPS;
        return PCIE_TLP_LATENCY_NS + static_cast<uint64_t>(transfer_time);
    }

    uint64_t mtt_hits() const { return mtt_cache_hits_; }
    uint64_t mtt_misses() const { return mtt_cache_misses_; }

private:
    uint32_t rnic_id_{0};
    HostNode* host_{nullptr};
    std::unordered_map<uintptr_t, uint64_t> mtt_tlb_cache_;
    uint64_t mtt_cache_hits_{0};
    uint64_t mtt_cache_misses_{0};
};

// ============================================================================
// 8. HOST NODE (CPU CORES, RAM & ZERO-CPU TRACKING)
// ============================================================================

class HostNode {
public:
    HostNode(std::string name, uint32_t host_id)
        : name_(std::move(name)), host_id_(host_id) {
        rnic_ = std::make_unique<RNIC>(host_id_ + 10, this);
        pd_ = std::make_unique<ProtectionDomain>(host_id_ + 100);
    }

    const std::string& name() const { return name_; }
    uint32_t id() const { return host_id_; }
    RNIC* rnic() { return rnic_.get(); }
    ProtectionDomain* pd() { return pd_.get(); }

    // Zero-CPU Activity Tracking
    void increment_cpu_work_ticks(uint64_t ticks = 1) {
        cpu_work_ticks_.fetch_add(ticks, std::memory_order_relaxed);
    }

    uint64_t get_cpu_work_ticks() const {
        return cpu_work_ticks_.load(std::memory_order_relaxed);
    }

    void reset_cpu_work_ticks() {
        cpu_work_ticks_.store(0, std::memory_order_relaxed);
    }

    // Allocate pinned host memory buffer
    std::shared_ptr<MemoryRegion> allocate_and_register_mr(size_t size_bytes, uint32_t access_flags) {
        auto mem_holder = std::make_shared<std::vector<uint8_t>>(size_bytes, 0);
        allocated_buffers_.push_back(mem_holder);
        auto mr = pd_->register_memory(mem_holder->data(), size_bytes, access_flags);

        // Pre-populate RNIC MTT cache for hot pages
        for (size_t offset = 0; offset < size_bytes; offset += PAGE_SIZE_BYTES) {
            uintptr_t va = mr->virt_addr() + offset;
            uint64_t pa = mr->translate_virtual_to_physical(va);
            rnic_->insert_mtt(va, pa);
        }
        return mr;
    }

private:
    std::string name_;
    uint32_t host_id_{0};
    std::unique_ptr<RNIC> rnic_;
    std::unique_ptr<ProtectionDomain> pd_;
    std::vector<std::shared_ptr<std::vector<uint8_t>>> allocated_buffers_;
    std::atomic<uint64_t> cpu_work_ticks_{0};
};

RNIC::RNIC(uint32_t rnic_id, HostNode* parent_host)
    : rnic_id_(rnic_id), host_(parent_host) {}

// ============================================================================
// 9. QUEUE PAIR (QP) ARCHITECTURE & STATE MACHINE
// ============================================================================

class QueuePair {
public:
    QueuePair(uint32_t qp_num, HostNode* local_host, CompletionQueue* send_cq, CompletionQueue* recv_cq,
              size_t max_sq_wr = 128, size_t max_rq_wr = 128)
        : qp_num_(qp_num),
          local_host_(local_host),
          send_cq_(send_cq),
          recv_cq_(recv_cq),
          max_sq_wr_(max_sq_wr),
          max_rq_wr_(max_rq_wr) {}

    uint32_t qp_num() const { return qp_num_; }
    QpState state() const { return state_; }
    HostNode* host() const { return local_host_; }
    CompletionQueue* send_cq() { return send_cq_; }
    CompletionQueue* recv_cq() { return recv_cq_; }
    uint32_t remote_qp_num() const { return remote_qp_num_; }
    QueuePair* remote_qp() const { return remote_qp_peer_; }

    // IB Verbs State Machine Transitions: RESET -> INIT -> RTR -> RTS
    bool modify_qp_to_init() {
        if (state_ != QpState::RESET) return false;
        state_ = QpState::INIT;
        return true;
    }

    bool modify_qp_to_rtr(QueuePair* remote_peer) {
        if (state_ != QpState::INIT) return false;
        remote_qp_peer_ = remote_peer;
        remote_qp_num_ = remote_peer->qp_num();
        state_ = QpState::RTR;
        return true;
    }

    bool modify_qp_to_rts() {
        if (state_ != QpState::RTR) return false;
        state_ = QpState::RTS;
        return true;
    }

    void modify_qp_to_err() {
        state_ = QpState::ERR;
    }

    // ibv_post_send: Posts Work Requests to Send Queue
    bool post_send(const SendWorkRequest& wr) {
        if (state_ != QpState::RTS) {
            return false;
        }
        std::lock_guard<std::mutex> lock(sq_mutex_);
        if (sq_.size() >= max_sq_wr_) {
            return false; // SQ full
        }
        sq_.push_back(wr);
        return true;
    }

    // ibv_post_recv: Posts Work Requests to Receive Queue
    bool post_recv(const RecvWorkRequest& wr) {
        if (state_ != QpState::INIT && state_ != QpState::RTR && state_ != QpState::RTS) {
            return false;
        }
        std::lock_guard<std::mutex> lock(rq_mutex_);
        if (rq_.size() >= max_rq_wr_) {
            return false; // RQ full
        }
        rq_.push_back(wr);
        // Note: Posting a receive on the target node requires host CPU involvement!
        local_host_->increment_cpu_work_ticks(1);
        return true;
    }

    // Execute posted Work Request via simulated RNIC pipeline
    bool process_next_send_wqe(LosslessSwitchPort& fabric_port, FabricMetrics& metrics,
                               uint64_t current_time_ns, WorkCompletion& out_wc,
                               bool auto_drain_fabric = true) {
        SendWorkRequest wr;
        {
            std::lock_guard<std::mutex> lock(sq_mutex_);
            if (sq_.empty()) return false;
            wr = sq_.front();
            sq_.pop_front();
        }

        out_wc.wr_id = wr.wr_id;
        out_wc.opcode = wr.opcode;
        out_wc.qp_num = qp_num_;
        out_wc.src_qp = qp_num_;
        out_wc.byte_len = 0;
        out_wc.vendor_err = 0;

        uint64_t transaction_latency_ns = 0;

        // 1. Validate Local Scatter/Gather List (lkey check)
        uint8_t* local_data_ptr = nullptr;
        size_t total_payload_bytes = 0;

        for (const auto& sge : wr.sg_list) {
            auto mr = local_host_->pd()->lookup_by_lkey(sge.lkey);
            if (!mr) {
                out_wc.status = WcStatus::LOC_PROT_ERR;
                out_wc.latency_ns = 50;
                send_cq_->push_completion(out_wc);
                return true;
            }
            if (!mr->contains_range(sge.addr, sge.length)) {
                out_wc.status = WcStatus::LOC_LEN_ERR;
                out_wc.latency_ns = 50;
                send_cq_->push_completion(out_wc);
                return true;
            }
            total_payload_bytes += sge.length;
            if (!local_data_ptr) {
                local_data_ptr = reinterpret_cast<uint8_t*>(sge.addr);
            }
        }
        out_wc.byte_len = static_cast<uint32_t>(total_payload_bytes);

        // 2. Local RNIC PCIe DMA Fetch (from local Host RAM to local RNIC buffer)
        uint64_t pcie_local_dma = local_host_->rnic()->calculate_dma_time_ns(total_payload_bytes);
        uint64_t mtt_lat = 0;
        uint64_t dummy_pa = 0;
        if (!wr.sg_list.empty()) {
            local_host_->rnic()->lookup_mtt(wr.sg_list[0].addr, dummy_pa, mtt_lat);
        }
        transaction_latency_ns += (pcie_local_dma + mtt_lat);

        // 3. Construct RoCEv2 Network Frame
        RoCEv2Frame frame;
        frame.eth.tci = 0x6000; // PCP = 3 (High-priority RoCEv2 CoS)
        frame.ip.dscp_ecn = (26 << 2) | 0x02; // DSCP AF31 (26) + ECT(0) (10)
        frame.bth.opcode = static_cast<uint8_t>(wr.opcode);
        frame.bth.dest_qp[0] = static_cast<uint8_t>((remote_qp_num_ >> 16) & 0xFF);
        frame.bth.dest_qp[1] = static_cast<uint8_t>((remote_qp_num_ >> 8) & 0xFF);
        frame.bth.dest_qp[2] = static_cast<uint8_t>(remote_qp_num_ & 0xFF);

        if (wr.opcode == WrOpcode::RDMA_WRITE || wr.opcode == WrOpcode::RDMA_READ ||
            wr.opcode == WrOpcode::ATOMIC_CMP_AND_SWP) {
            RdmaExtendedTransportHeader reth;
            reth.virtual_address = wr.remote_addr;
            reth.remote_key = wr.rkey;
            reth.dma_length = static_cast<uint32_t>(total_payload_bytes);
            frame.reth = reth;
        }

        if (wr.opcode == WrOpcode::RDMA_WRITE || wr.opcode == WrOpcode::SEND) {
            frame.payload.resize(total_payload_bytes);
            if (local_data_ptr && total_payload_bytes > 0) {
                std::memcpy(frame.payload.data(), local_data_ptr, total_payload_bytes);
            }
        }

        // 4. Ingress through Lossless Switch & Check PFC
        if (fabric_port.is_pfc_paused()) {
            // Flow is paused! Suffer backpressure delay
            transaction_latency_ns += 5000;
        }

        bool routed = fabric_port.ingress_packet(frame, metrics, current_time_ns);
        if (!routed) {
            out_wc.status = WcStatus::RETRY_EXC_ERR;
            out_wc.latency_ns = transaction_latency_ns;
            send_cq_->push_completion(out_wc);
            return true;
        }

        // Wire propagation delay (~5 ns per meter; assuming 10m fabric ~ 50 ns)
        transaction_latency_ns += 50;

        if (auto_drain_fabric) {
            // Steady state: packet drains at line rate
            fabric_port.drain_bytes(frame.wire_size(), transaction_latency_ns);
        }

        // 5. Target Node RNIC Processing
        if (!remote_qp_peer_) {
            out_wc.status = WcStatus::REM_OP_ERR;
            out_wc.latency_ns = transaction_latency_ns;
            send_cq_->push_completion(out_wc);
            return true;
        }

        HostNode* target_host = remote_qp_peer_->host();
        RNIC* target_rnic = target_host->rnic();

        // --------------------------------------------------------------------
        // ONE-SIDED RDMA OPERATIONS (ZERO-CPU ON TARGET NODE!)
        // --------------------------------------------------------------------
        if (wr.opcode == WrOpcode::RDMA_WRITE) {
            auto target_mr = target_host->pd()->lookup_by_rkey(wr.rkey);
            if (!target_mr) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }
            if (!(target_mr->access_flags() & IBV_ACCESS_REMOTE_WRITE)) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }
            if (!target_mr->contains_range(wr.remote_addr, total_payload_bytes)) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }

            // Target RNIC performs PCIe DMA Write into Target Host Memory
            uint64_t target_dma_time = target_rnic->calculate_dma_time_ns(total_payload_bytes);
            uint64_t target_mtt_lat = 0;
            target_rnic->lookup_mtt(wr.remote_addr, dummy_pa, target_mtt_lat);
            transaction_latency_ns += (target_dma_time + target_mtt_lat);

            // Execute memory write directly without waking Target CPU
            uint8_t* target_dest = reinterpret_cast<uint8_t*>(wr.remote_addr);
            std::memcpy(target_dest, frame.payload.data(), total_payload_bytes);

            // Zero-CPU Invariant: Target CPU work ticks remain ZERO!

            // Microarchitectural PCIe bus jitter model (~10-40 ns variance)
            transaction_latency_ns += (wr.wr_id % 31);

            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }
        else if (wr.opcode == WrOpcode::RDMA_READ) {
            auto target_mr = target_host->pd()->lookup_by_rkey(wr.rkey);
            if (!target_mr || !(target_mr->access_flags() & IBV_ACCESS_REMOTE_READ) ||
                !target_mr->contains_range(wr.remote_addr, total_payload_bytes)) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }

            // Target RNIC performs PCIe DMA Read from Target Host Memory
            uint64_t target_dma_time = target_rnic->calculate_dma_time_ns(total_payload_bytes);
            transaction_latency_ns += target_dma_time;

            // Target RNIC transmits read data back over fabric
            transaction_latency_ns += 50; // Wire return
            transaction_latency_ns += local_host_->rnic()->calculate_dma_time_ns(total_payload_bytes);

            // Write into local buffer
            const uint8_t* target_src = reinterpret_cast<const uint8_t*>(wr.remote_addr);
            std::memcpy(local_data_ptr, target_src, total_payload_bytes);

            transaction_latency_ns += (wr.wr_id % 41);

            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }
        else if (wr.opcode == WrOpcode::ATOMIC_CMP_AND_SWP) {
            auto target_mr = target_host->pd()->lookup_by_rkey(wr.rkey);
            if (!target_mr || !(target_mr->access_flags() & IBV_ACCESS_REMOTE_ATOMIC) ||
                !target_mr->contains_range(wr.remote_addr, sizeof(uint64_t))) {
                out_wc.status = WcStatus::REM_ACCESS_ERR;
                out_wc.latency_ns = transaction_latency_ns;
                send_cq_->push_completion(out_wc);
                return true;
            }

            // Hardware atomic performed directly by Target RNIC's atomic unit
            uint64_t* remote_val_ptr = reinterpret_cast<uint64_t*>(wr.remote_addr);
            uint64_t original_val = *remote_val_ptr;
            if (original_val == wr.compare_add) {
                *remote_val_ptr = wr.swap;
            }
            if (local_data_ptr) {
                *reinterpret_cast<uint64_t*>(local_data_ptr) = original_val;
            }

            transaction_latency_ns += target_rnic->calculate_dma_time_ns(8) * 2;
            transaction_latency_ns += 50; // Round trip

            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }

        // --------------------------------------------------------------------
        // TWO-SIDED SEND / RECEIVE (REQUIRES TARGET CPU INVOLVEMENT!)
        // --------------------------------------------------------------------
        else if (wr.opcode == WrOpcode::SEND) {
            RecvWorkRequest recv_wqe;
            {
                std::lock_guard<std::mutex> lock(remote_qp_peer_->rq_mutex_);
                if (remote_qp_peer_->rq_.empty()) {
                    out_wc.status = WcStatus::RETRY_EXC_ERR;
                    out_wc.latency_ns = transaction_latency_ns;
                    send_cq_->push_completion(out_wc);
                    return true;
                }
                recv_wqe = remote_qp_peer_->rq_.front();
                remote_qp_peer_->rq_.pop_front();
            }

            // Target CPU is actively involved in consuming Receive WQE and polling CQ
            target_host->increment_cpu_work_ticks(5);

            // Additional CPU software overhead (softirq / poll spin / context latency)
            uint64_t software_cpu_overhead = 400 + (wr.wr_id % 350); // 400 - 750 ns software tax
            transaction_latency_ns += software_cpu_overhead;

            // Write payload into Receive SGE buffers
            size_t bytes_to_copy = std::min(total_payload_bytes, static_cast<size_t>(recv_wqe.sg_list[0].length));
            uint8_t* target_dest = reinterpret_cast<uint8_t*>(recv_wqe.sg_list[0].addr);
            std::memcpy(target_dest, frame.payload.data(), bytes_to_copy);

            uint64_t target_dma_time = target_rnic->calculate_dma_time_ns(bytes_to_copy);
            transaction_latency_ns += target_dma_time;

            // Post Work Completion to Target's Receive Completion Queue
            WorkCompletion recv_wc;
            recv_wc.wr_id = recv_wqe.wr_id;
            recv_wc.status = WcStatus::SUCCESS;
            recv_wc.opcode = WrOpcode::SEND;
            recv_wc.byte_len = static_cast<uint32_t>(bytes_to_copy);
            recv_wc.qp_num = remote_qp_peer_->qp_num();
            recv_wc.src_qp = qp_num_;
            recv_wc.latency_ns = transaction_latency_ns;
            remote_qp_peer_->recv_cq()->push_completion(recv_wc);

            // Complete Sender's Send WQE
            out_wc.status = WcStatus::SUCCESS;
            out_wc.latency_ns = transaction_latency_ns;
            if (wr.send_flags & IBV_SEND_SIGNALED) {
                send_cq_->push_completion(out_wc);
            }
            return true;
        }

        return false;
    }

private:
    uint32_t qp_num_{0};
    HostNode* local_host_{nullptr};
    CompletionQueue* send_cq_{nullptr};
    CompletionQueue* recv_cq_{nullptr};
    size_t max_sq_wr_{128};
    size_t max_rq_wr_{128};

    QpState state_{QpState::RESET};
    uint32_t remote_qp_num_{0};
    QueuePair* remote_qp_peer_{nullptr};

    mutable std::mutex sq_mutex_;
    std::deque<SendWorkRequest> sq_;

    mutable std::mutex rq_mutex_;
    std::deque<RecvWorkRequest> rq_;
};

// ============================================================================
// 10. STATISTICAL LATENCY RECORDER & HISTOGRAM
// ============================================================================

class LatencyHistogram {
public:
    void record(uint64_t latency_ns) {
        samples_.push_back(latency_ns);
    }

    void compute_and_print(const std::string& title) {
        if (samples_.empty()) return;
        std::sort(samples_.begin(), samples_.end());

        size_t n = samples_.size();
        uint64_t min_v = samples_.front();
        uint64_t max_v = samples_.back();
        double sum = std::accumulate(samples_.begin(), samples_.end(), 0.0);
        double mean = sum / n;

        uint64_t p50 = samples_[static_cast<size_t>(n * 0.50)];
        uint64_t p90 = samples_[static_cast<size_t>(n * 0.90)];
        uint64_t p99 = samples_[static_cast<size_t>(n * 0.99)];
        uint64_t p999 = samples_[static_cast<size_t>(n * 0.999)];

        std::cout << "\n====================================================================\n";
        std::cout << "  LATENCY BENCHMARK: " << title << " (N = " << n << ")\n";
        std::cout << "====================================================================\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Min Latency:    " << std::setw(8) << min_v << " ns  (" << (min_v / 1000.0) << " us)\n";
        std::cout << "  Mean Latency:   " << std::setw(8) << mean  << " ns  (" << (mean / 1000.0)  << " us)\n";
        std::cout << "  P50 (Median):   " << std::setw(8) << p50   << " ns  (" << (p50 / 1000.0)   << " us)\n";
        std::cout << "  P90:            " << std::setw(8) << p90   << " ns  (" << (p90 / 1000.0)   << " us)\n";
        std::cout << "  P99:            " << std::setw(8) << p99   << " ns  (" << (p99 / 1000.0)   << " us)\n";
        std::cout << "  P99.9:          " << std::setw(8) << p999  << " ns  (" << (p999 / 1000.0)  << " us)\n";
        std::cout << "  Max Latency:    " << std::setw(8) << max_v << " ns  (" << (max_v / 1000.0) << " us)\n";
        std::cout << "--------------------------------------------------------------------\n";
    }

    void clear() { samples_.clear(); }

private:
    std::vector<uint64_t> samples_;
};

// ============================================================================
// 11. PRODUCTION EXPERIMENT 1: ONE-SIDED RDMA WRITE VS TWO-SIDED SEND/RECEIVE
// ============================================================================

void run_experiment_1_latency_and_zero_cpu() {
    std::cout << "\n>>> [EXPERIMENT 1] ONE-SIDED RDMA WRITE VS TWO-SIDED SEND/RECEIVE <<<\n";
    std::cout << "Demonstrating sub-microsecond latency and ZERO remote CPU cycle consumption.\n";

    HostNode hostA("HostA-ComputeInitiator", 1);
    HostNode hostB("HostB-TargetMemoryNode", 2);

    CompletionQueue cqA(101, 1024);
    CompletionQueue cqB(102, 1024);

    QueuePair qpA(1, &hostA, &cqA, &cqA, 512, 512);
    QueuePair qpB(2, &hostB, &cqB, &cqB, 512, 512);

    // Initialize QPs to RTS
    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    // Register 64KB Memory Region on Host A (Source)
    auto mrA = hostA.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE);
    // Register 64KB Memory Region on Host B (Target with Remote Write permissions)
    auto mrB = hostB.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE | IBV_ACCESS_REMOTE_READ);

    // Lossless switch port: 2MB buffer
    LosslessSwitchPort switch_port(2 * 1024 * 1024, 1500 * 1024, 1000 * 1024, 500 * 1024, 1200 * 1024);
    FabricMetrics metrics;

    constexpr size_t NUM_ITERATIONS = 5000;
    LatencyHistogram hist_onesided;
    LatencyHistogram hist_twosided;

    // --- PHASE 1: ONE-SIDED RDMA WRITE ---
    hostB.reset_cpu_work_ticks();
    const char* test_payload = "HIGH_FREQUENCY_ALPHA_TICK_SIGNAL_VAL_99482";
    size_t payload_len = std::strlen(test_payload) + 1;
    std::memcpy(mrA->raw_buffer(), test_payload, payload_len);

    uint64_t sim_clock_ns = 1000;
    for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
        SendWorkRequest wr;
        wr.wr_id = 10000 + i;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB->virt_addr();
        wr.rkey = mrB->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), static_cast<uint32_t>(payload_len), mrA->lkey()});

        bool posted = qpA.post_send(wr);
        assert(posted);

        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, sim_clock_ns, wc, true);
        sim_clock_ns += wc.latency_ns;

        // Poll CQ
        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        assert(!polled.empty());
        assert(polled[0].status == WcStatus::SUCCESS);
        hist_onesided.record(polled[0].latency_ns);
    }

    uint64_t hostB_cpu_ticks_onesided = hostB.get_cpu_work_ticks();
    // Verify target buffer contents match source
    assert(std::strcmp(reinterpret_cast<const char*>(mrB->raw_buffer()), test_payload) == 0);

    // --- PHASE 2: TWO-SIDED SEND / RECEIVE ---
    hostB.reset_cpu_work_ticks();
    for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
        // Target host CPU must post Receive Work Request before Send arrives
        RecvWorkRequest rwr;
        rwr.wr_id = 20000 + i;
        rwr.sg_list.push_back({mrB->virt_addr(), static_cast<uint32_t>(payload_len), mrB->lkey()});
        qpB.post_recv(rwr);

        SendWorkRequest wr;
        wr.wr_id = 30000 + i;
        wr.opcode = WrOpcode::SEND;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.sg_list.push_back({mrA->virt_addr(), static_cast<uint32_t>(payload_len), mrA->lkey()});

        qpA.post_send(wr);

        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, sim_clock_ns, wc, true);
        sim_clock_ns += wc.latency_ns;

        // Poll CQ on Sender and Receiver
        std::vector<WorkCompletion> polledA, polledB;
        cqA.poll_cq(1, polledA);
        cqB.poll_cq(1, polledB);
        assert(!polledA.empty() && !polledB.empty());
        hist_twosided.record(polledA[0].latency_ns);
    }

    uint64_t hostB_cpu_ticks_twosided = hostB.get_cpu_work_ticks();

    // Print Results
    hist_onesided.compute_and_print("One-Sided RDMA Write (Zero-Copy)");
    hist_twosided.compute_and_print("Two-Sided Send/Receive (CPU Involved)");

    std::cout << "\n[CPU UTILIZATION VERIFICATION ON TARGET NODE (Host B)]:\n";
    std::cout << "  One-Sided RDMA Write Remote CPU Ticks: " << hostB_cpu_ticks_onesided 
              << " (Strict Invariant: 0 CPU ticks! Remote CPU bypassed!)\n";
    std::cout << "  Two-Sided Send/Receive Remote CPU Ticks: " << hostB_cpu_ticks_twosided
              << " (Active CPU intervention required for WQE and CQ polling)\n";
    assert(hostB_cpu_ticks_onesided == 0);
    assert(hostB_cpu_ticks_twosided > 0);
}

// ============================================================================
// 12. PRODUCTION EXPERIMENT 2: MEMORY PROTECTION KEY & SECURITY INVARIANTS
// ============================================================================

void run_experiment_2_protection_keys() {
    std::cout << "\n>>> [EXPERIMENT 2] HARDWARE MEMORY PROTECTION KEY (LKEY / RKEY) ENFORCEMENT <<<\n";
    std::cout << "Testing RNIC hardware memory isolation and error status code delivery.\n";

    HostNode hostA("HostA", 10);
    HostNode hostB("HostB", 20);

    CompletionQueue cqA(201, 128);
    CompletionQueue cqB(202, 128);

    QueuePair qpA(10, &hostA, &cqA, &cqA);
    QueuePair qpB(20, &hostB, &cqB, &cqB);

    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    auto mrA = hostA.allocate_and_register_mr(4096, IBV_ACCESS_LOCAL_WRITE);
    // mrB only allows REMOTE_READ, NOT REMOTE_WRITE!
    auto mrB_readonly = hostB.allocate_and_register_mr(4096, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_READ);

    LosslessSwitchPort switch_port(1024 * 1024, 800 * 1024, 500 * 1024, 300 * 1024, 700 * 1024);
    FabricMetrics metrics;

    // Test Case 2.1: Invalid Local Key (lkey)
    {
        SendWorkRequest wr;
        wr.wr_id = 901;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr();
        wr.rkey = mrB_readonly->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 64, 0xBAD1CAFE /* Invalid lkey */});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.1 (Invalid lkey)       -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_LOC_PROT_ERR)\n";
        assert(polled[0].status == WcStatus::LOC_PROT_ERR);
    }

    // Test Case 2.2: Invalid Remote Key (rkey)
    {
        SendWorkRequest wr;
        wr.wr_id = 902;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr();
        wr.rkey = 0xDEADBEEF; // Invalid rkey
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.2 (Invalid rkey)       -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_REM_ACCESS_ERR)\n";
        assert(polled[0].status == WcStatus::REM_ACCESS_ERR);
    }

    // Test Case 2.3: Permission Mismatch (Writing to Remote Read-Only MR)
    {
        SendWorkRequest wr;
        wr.wr_id = 903;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr();
        wr.rkey = mrB_readonly->rkey(); // Valid rkey, but missing REMOTE_WRITE permission!
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.3 (Write to Read-Only) -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_REM_ACCESS_ERR)\n";
        assert(polled[0].status == WcStatus::REM_ACCESS_ERR);
    }

    // Test Case 2.4: Out-of-bounds Remote Address
    {
        SendWorkRequest wr;
        wr.wr_id = 904;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB_readonly->virt_addr() + 100000; // Far beyond MR boundary
        wr.rkey = mrB_readonly->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::vector<WorkCompletion> polled;
        cqA.poll_cq(1, polled);
        std::cout << "  Test 2.4 (Out-of-Bounds Addr) -> Status: " << wc_status_to_string(polled[0].status)
                  << " (Expected: IBV_WC_REM_ACCESS_ERR)\n";
        assert(polled[0].status == WcStatus::REM_ACCESS_ERR);
    }
}

// ============================================================================
// 13. PRODUCTION EXPERIMENT 3: LOSSLESS FABRIC PFC PAUSE, BUFFER HEADROOM & ECN
// ============================================================================

void run_experiment_3_lossless_fabric_and_pfc() {
    std::cout << "\n>>> [EXPERIMENT 3] LOSSLESS ETHERNET DYNAMICS: PFC PAUSE, HEADROOM & ECN <<<\n";
    std::cout << "Injecting line-rate micro-bursts to trigger 802.1Qbb PAUSE frames and ECN marking.\n";

    // Headroom buffer sizing:
    // Buffer limit = 100KB, XOFF = 48KB, XON = 24KB, Kmin = 20KB, Kmax = 40KB
    LosslessSwitchPort switch_port(100 * 1024, 48 * 1024, 24 * 1024, 20 * 1024, 40 * 1024);
    FabricMetrics metrics;

    HostNode hostA("SenderHost", 1);
    HostNode hostB("ReceiverHost", 2);

    CompletionQueue cqA(301, 1024);
    CompletionQueue cqB(302, 1024);

    QueuePair qpA(1, &hostA, &cqA, &cqA, 1024, 1024);
    QueuePair qpB(2, &hostB, &cqB, &cqB, 1024, 1024);

    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    auto mrA = hostA.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE);
    auto mrB = hostB.allocate_and_register_mr(65536, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);

    // Inject heavy burst of 8KB RDMA Writes without auto-draining to induce switch buffer congestion
    uint64_t sim_clock_ns = 1000;
    std::cout << "  Injecting micro-burst of 8 x 8KB RDMA Writes (accumulating in switch buffer)...\n";

    for (int i = 0; i < 8; ++i) {
        SendWorkRequest wr;
        wr.wr_id = 5000 + i;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB->virt_addr();
        wr.rkey = mrB->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 8192, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        // Set auto_drain_fabric = false to model micro-burst accumulation faster than drain rate
        qpA.process_next_send_wqe(switch_port, metrics, sim_clock_ns, wc, false);
        sim_clock_ns += 200;

        std::cout << "    [Burst " << std::setw(2) << i + 1 << "] Switch Occupancy: " 
                  << std::setw(6) << switch_port.current_occupancy() << " Bytes | PFC Active: "
                  << (switch_port.is_pfc_paused() ? "YES (XOFF SENT!)" : "NO") << "\n";
    }

    std::cout << "\n  --- FABRIC METRICS POST BURST ---\n";
    std::cout << "  Total Packets Routed:       " << metrics.total_packets_routed.load() << "\n";
    std::cout << "  PFC PAUSE Frames Generated: " << metrics.pfc_pause_frames_generated.load() << "\n";
    std::cout << "  ECN Congestion Marks (CE):  " << metrics.ecn_marked_packets.load() << "\n";
    std::cout << "  Packets Dropped:            " << metrics.packets_dropped.load() 
              << " (Strict Invariant: 0 drops in Lossless Fabric!)\n";

    assert(metrics.pfc_pause_frames_generated.load() > 0);
    assert(metrics.ecn_marked_packets.load() > 0);
    assert(metrics.packets_dropped.load() == 0);

    // Drain buffer down to release PFC pause
    std::cout << "\n  Draining switch buffer below XON threshold (24KB)...\n";
    switch_port.drain_bytes(60 * 1024, 10000);
    std::cout << "  Current Occupancy: " << switch_port.current_occupancy() << " Bytes | PFC Active: "
              << (switch_port.is_pfc_paused() ? "YES" : "NO (XON RESUMED)") << "\n";
    assert(!switch_port.is_pfc_paused());
}

// ============================================================================
// 14. PRODUCTION EXPERIMENT 4: COMPLETION QUEUE (CQ) OVERFLOW HARDENING
// ============================================================================

void run_experiment_4_cq_overflow() {
    std::cout << "\n>>> [EXPERIMENT 4] COMPLETION QUEUE OVERFLOW & ASYNC ERROR RESILIENCE <<<\n";
    std::cout << "Demonstrating IBV_EVENT_CQ_ERR detection under high-frequency writes without polling.\n";

    HostNode hostA("HostA", 1);
    HostNode hostB("HostB", 2);

    // Create an intentionally constrained CQ with capacity of only 4 entries
    CompletionQueue small_cq(401, 4);
    QueuePair qpA(1, &hostA, &small_cq, &small_cq, 64, 64);
    QueuePair qpB(2, &hostB, &small_cq, &small_cq, 64, 64);

    qpA.modify_qp_to_init();
    qpB.modify_qp_to_init();
    qpA.modify_qp_to_rtr(&qpB);
    qpB.modify_qp_to_rtr(&qpA);
    qpA.modify_qp_to_rts();
    qpB.modify_qp_to_rts();

    auto mrA = hostA.allocate_and_register_mr(1024, IBV_ACCESS_LOCAL_WRITE);
    auto mrB = hostB.allocate_and_register_mr(1024, IBV_ACCESS_LOCAL_WRITE | IBV_ACCESS_REMOTE_WRITE);

    LosslessSwitchPort switch_port(1024 * 1024, 800 * 1024, 500 * 1024, 300 * 1024, 700 * 1024);
    FabricMetrics metrics;

    std::cout << "  CQ Capacity: 4 entries. Posting 8 signaled Work Requests without polling...\n";

    for (int i = 0; i < 8; ++i) {
        SendWorkRequest wr;
        wr.wr_id = 7000 + i;
        wr.opcode = WrOpcode::RDMA_WRITE;
        wr.send_flags = IBV_SEND_SIGNALED;
        wr.remote_addr = mrB->virt_addr();
        wr.rkey = mrB->rkey();
        wr.sg_list.push_back({mrA->virt_addr(), 64, mrA->lkey()});

        qpA.post_send(wr);
        WorkCompletion wc;
        qpA.process_next_send_wqe(switch_port, metrics, 0, wc, true);

        std::cout << "    Post WR " << i + 1 << ": CQ Size = " << small_cq.size()
                  << " | Overflow Flag = " << (small_cq.has_overflowed() ? "TRUE (CQ OVERFLOW!)" : "FALSE") << "\n";
    }

    assert(small_cq.has_overflowed());
    std::cout << "  Result: CQ successfully intercepted overflow and triggered asynchronous error invariant.\n";
}

} // namespace rdma_sim

// ============================================================================
// MAIN EXECUTION ENTRYPOINT
// ============================================================================

int main() {
    std::cout << "====================================================================\n";
    std::cout << "   DAY 86: RDMA, ROCEV2 & VERBS ARCHITECTURE SIMULATOR & LAB\n";
    std::cout << "   Silicon-to-AI Systems Engineering Curriculum - Pillar 14\n";
    std::cout << "====================================================================\n";

    rdma_sim::run_experiment_1_latency_and_zero_cpu();
    rdma_sim::run_experiment_2_protection_keys();
    rdma_sim::run_experiment_3_lossless_fabric_and_pfc();
    rdma_sim::run_experiment_4_cq_overflow();

    std::cout << "\n====================================================================\n";
    std::cout << "   ALL RDMA ARCHITECTURAL VERIFICATION SUITES PASSED CLEANLY!\n";
    std::cout << "====================================================================\n";
    return 0;
}
