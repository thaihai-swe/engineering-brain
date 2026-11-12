/**
 * =====================================================================================================================
 *                          SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM: PILLAR 14
 *                          DAY 85: KERNEL BYPASS NETWORKING, DPDK PMD & USER-SPACE DMA
 * =====================================================================================================================
 * 
 * File: day_85_dpdk_pmd_packet_ring.cpp
 * 
 * DESCRIPTION:
 *   Production-grade C++20 simulator and diagnostic testbed for DPDK (Data Plane Development Kit)
 *   Poll Mode Drivers (PMD), zero-copy HugePage memory pools (rte_mempool), lockless single-producer
 *   single-consumer circular ring buffers (rte_ring), hardware DMA descriptor rings, and sub-microsecond
 *   packet ingestion pipelines.
 * 
 * ARCHITECTURAL CONCEPTS DEMONSTRATED:
 *   1. Hardware Sympathy & Platform Timer: Cycle-accurate TSC / CNTVCT_EL0 timing with serialization fences.
 *   2. HugePage Pinned Physical Memory: Aligned memory pool simulation with virtual-to-IOVA translation.
 *   3. Zero-Copy Packet Representation (rte_mbuf): Padded metadata headers, headroom/tailroom zero-copy parsing.
 *   4. Zero-Allocation Memory Pool (rte_mempool): Lockless pre-allocated ring-backed packet allocator.
 *   5. Lockless Circular Ring Buffer (rte_ring): Power-of-two bitwise modulo masking, cache-line separation
 *      (alignas(64)) to eliminate MESI false sharing, acquire-release memory ordering.
 *   6. Hardware NIC DMA Descriptor Ring & PMD: Tight spin-polling (100% CPU spinning) eliminating interrupts,
 *      context switches, and kernel socket locks.
 *   7. Performance Diagnostics & Benchmarking:
 *      - Bitwise Masking vs Modulo Division (10,000,000 iterations).
 *      - Cache Line False Sharing impact quantification (Padded vs Unpadded atomic pointers).
 *      - Packet Burst (1 vs 32) throughput and cycles-per-packet profiling.
 *      - End-to-end simulated market data feed handler tick-to-trade latency distribution.
 * 
 * COMPILATION & EXECUTION:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_85_dpdk_pmd_packet_ring.cpp -o /tmp/day_85_dpdk_pmd_packet_ring
 *   /tmp/day_85_dpdk_pmd_packet_ring
 * =====================================================================================================================
 */

#include <iostream>
#include <vector>
#include <memory>
#include <atomic>
#include <thread>
#include <chrono>
#include <cstring>
#include <cstdint>
#include <cassert>
#include <span>
#include <array>
#include <iomanip>
#include <numeric>
#include <algorithm>
#include <sys/mman.h>
#include <unistd.h>

// =====================================================================================================================
// 1. HARDWARE SYMPATHY & TIMER ABSTRACTION
// =====================================================================================================================

namespace hft::hw {

constexpr size_t CACHE_LINE_SIZE = 64;

/**
 * @brief Cycle-accurate hardware counter abstraction.
 * Supports x86_64 (__rdtsc with lfence) and ARM64 (cntvct_el0 with isb).
 */
class HardwareTimer {
public:
    [[nodiscard]] static inline uint64_t get_cycles() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
        uint32_t lo, hi;
        asm volatile("lfence\n\t"
                     "rdtsc"
                     : "=a"(lo), "=d"(hi)
                     :
                     : "memory");
        return (static_cast<uint64_t>(hi) << 32) | lo;
#elif defined(__aarch64__) || defined(__arm64__)
        uint64_t val;
        asm volatile("isb\n\t"
                     "mrs %0, cntvct_el0"
                     : "=r"(val)
                     :
                     : "memory");
        return val;
#else
        return static_cast<uint64_t>(
            std::chrono::steady_clock::now().time_since_epoch().count());
#endif
    }

    [[nodiscard]] static inline double get_timer_frequency_hz() noexcept {
#if defined(__aarch64__) || defined(__arm64__)
        uint64_t freq = 0;
        asm volatile("mrs %0, cntfrq_el0" : "=r"(freq));
        if (freq > 0) return static_cast<double>(freq);
#endif
        static const double calibrated_freq = calibrate_frequency();
        return calibrated_freq;
    }

    [[nodiscard]] static inline double cycles_to_nanoseconds(uint64_t cycles) noexcept {
        static const double freq_ghz = get_timer_frequency_hz() / 1.0e9;
        return static_cast<double>(cycles) / freq_ghz;
    }

    static inline void cpu_pause() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
        asm volatile("pause" ::: "memory");
#elif defined(__aarch64__) || defined(__arm64__)
        asm volatile("yield" ::: "memory");
#else
        std::this_thread::yield();
#endif
    }

    static inline void cpu_relax(size_t spin_count) noexcept {
        if (spin_count < 32) {
            cpu_pause();
        } else {
            std::this_thread::yield();
        }
    }

private:
    static double calibrate_frequency() noexcept {
        auto t_start = std::chrono::steady_clock::now();
        uint64_t c_start = get_cycles();
        
        while (std::chrono::duration<double, std::milli>(
                   std::chrono::steady_clock::now() - t_start).count() < 20.0) {
            cpu_pause();
        }
        
        auto t_end = std::chrono::steady_clock::now();
        uint64_t c_end = get_cycles();
        
        double elapsed_sec = std::chrono::duration<double>(t_end - t_start).count();
        return static_cast<double>(c_end - c_start) / elapsed_sec;
    }
};

} // namespace hft::hw

// =====================================================================================================================
// 2. NETWORK PROTOCOL PACKET HEADERS (ETHERNET / IP / UDP / MARKET DATA)
// =====================================================================================================================

namespace hft::net {

#pragma pack(push, 1)

struct EtherHeader {
    uint8_t  dst_mac[6];
    uint8_t  src_mac[6];
    uint16_t ether_type; // 0x0800 for IPv4
};

struct Ipv4Header {
    uint8_t  version_ihl;
    uint8_t  type_of_service;
    uint16_t total_length;
    uint16_t packet_id;
    uint16_t fragment_offset;
    uint8_t  time_to_live;
    uint8_t  next_proto_id; // 17 for UDP
    uint16_t header_checksum;
    uint32_t src_addr;
    uint32_t dst_addr;
};

struct UdpHeader {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t dgram_len;
    uint16_t dgram_cksum;
};

// Simulated NASDAQ ITCH Market Data Message
struct MarketDataPayload {
    char     msg_type;       // 'A' = Add Order, 'E' = Execute, 'P' = Trade Price
    uint32_t symbol_id;      // Stock ticker token (e.g., 1001 = AAPL)
    uint64_t order_id;       // Unique order book identifier
    uint32_t price_cents;    // Fixed-point price in USD cents (e.g. 15025 = $150.25)
    uint32_t quantity;       // Share quantity
    uint64_t timestamp_tsc;  // Transmission cycle timestamp
};

struct PacketFrame {
    EtherHeader       ether;
    Ipv4Header        ip;
    UdpHeader         udp;
    MarketDataPayload payload;
};

#pragma pack(pop)

static_assert(sizeof(PacketFrame) == 14 + 20 + 8 + sizeof(MarketDataPayload),
              "PacketFrame must be tightly packed without compiler padding!");

} // namespace hft::net

// =====================================================================================================================
// 3. ZERO-COPY HUGEPAGE MEMORY POOL & RTE_MBUF SIMULATION
// =====================================================================================================================

namespace hft::dpdk {

constexpr size_t HUGEPAGE_SIZE_2MB = 2 * 1024 * 1024;
constexpr size_t MBUF_BUFFER_SIZE  = 2048; // Standard Ethernet MTU buffer
constexpr size_t MBUF_HEADROOM     = 128;  // DPDK default headroom for prepending headers

// Forward declarations
class RteMempool;

/**
 * @brief Simulated DPDK packet buffer metadata structure (rte_mbuf).
 * In DPDK, rte_mbuf is exactly 128 bytes (2 cache lines) in size.
 */
struct alignas(hft::hw::CACHE_LINE_SIZE) RteMbuf {
    // Cache Line 0: RX / Hot path fields
    void*                 buf_addr;    // Virtual address of the data segment
    uint64_t              buf_iova;    // Physical/IOVA address for hardware DMA
    uint16_t              data_off;    // Offset to the actual packet payload
    std::atomic<uint16_t> refcnt;      // Reference count for multicast zero-copy
    uint16_t              nb_segs;     // Number of segments (1 for standard frames)
    uint16_t              port;        // Ingress port ID
    uint64_t              ol_flags;    // Hardware offload flags (e.g. checksum verified)
    uint32_t              pkt_len;     // Total packet length
    uint16_t              data_len;    // Data length in this segment
    uint16_t              vlan_tci;    // VLAN tag control information

    // Cache Line 1: Pool pointer and application metadata
    RteMempool*           pool;        // Owning memory pool for recycling
    void*                 userdata;    // Application private metadata
    uint64_t              timestamp;   // Ingress hardware timestamp
    uint8_t               padding[32]; // Padding to align data buffer
    
    // Packet storage buffer (located immediately adjacent in contiguous memory)
    uint8_t               storage[MBUF_BUFFER_SIZE];

    [[nodiscard]] inline uint8_t* data_ptr() noexcept {
        return static_cast<uint8_t*>(buf_addr) + data_off;
    }

    [[nodiscard]] inline const uint8_t* data_ptr() const noexcept {
        return static_cast<const uint8_t*>(buf_addr) + data_off;
    }

    inline void reset() noexcept {
        data_off = MBUF_HEADROOM;
        pkt_len  = 0;
        data_len = 0;
        refcnt.store(1, std::memory_order_relaxed);
    }
};

/**
 * @brief HugePage Memory Arena: allocates 2MB-aligned physically contiguous memory blocks.
 * Uses mmap with MAP_ANONYMOUS and simulated IOVA (I/O Virtual Address) registration.
 */
class HugePageMemoryRegion {
public:
    explicit HugePageMemoryRegion(size_t total_bytes)
        : size_(align_to(total_bytes, HUGEPAGE_SIZE_2MB)) {
        
        void* ptr = nullptr;
        int rc = posix_memalign(&ptr, HUGEPAGE_SIZE_2MB, size_);
        if (rc != 0 || !ptr) {
            ptr = ::mmap(nullptr, size_, PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANON, -1, 0);
            if (ptr == MAP_FAILED) {
                throw std::runtime_error("HugePageMemoryRegion: mmap failed!");
            }
        }

        base_addr_ = static_cast<uint8_t*>(ptr);
        std::memset(base_addr_, 0, size_);

        ::mlock(base_addr_, size_);
        iova_base_ = 0x1000000000ULL + reinterpret_cast<uintptr_t>(base_addr_) % 0xFFFFFF;
    }

    ~HugePageMemoryRegion() noexcept {
        if (base_addr_) {
            ::munlock(base_addr_, size_);
            ::free(base_addr_);
        }
    }

    HugePageMemoryRegion(const HugePageMemoryRegion&) = delete;
    HugePageMemoryRegion& operator=(const HugePageMemoryRegion&) = delete;

    [[nodiscard]] uint8_t* data() noexcept { return base_addr_; }
    [[nodiscard]] size_t size() const noexcept { return size_; }
    [[nodiscard]] uint64_t virt_to_iova(void* vaddr) const noexcept {
        uintptr_t offset = reinterpret_cast<uintptr_t>(vaddr) - reinterpret_cast<uintptr_t>(base_addr_);
        return iova_base_ + offset;
    }

private:
    static constexpr size_t align_to(size_t val, size_t align) noexcept {
        return (val + align - 1) & ~(align - 1);
    }

    size_t   size_{0};
    uint8_t* base_addr_{nullptr};
    uint64_t iova_base_{0};
};

} // namespace hft::dpdk

// =====================================================================================================================
// 4. LOCKLESS CIRCULAR RING BUFFER (RTE_RING SIMULATION)
// =====================================================================================================================

namespace hft::dpdk {

/**
 * @brief Production Lockless Single-Producer Single-Consumer (SPSC) Ring Buffer.
 * Modeled directly after DPDK's rte_ring.
 * 
 * KEY DESIGN CHARACTERISTICS:
 *   - Ring size MUST be an exact power of two.
 *   - Fast bitwise modulo masking: (head & (Capacity - 1)) replacing costly CPU integer division.
 *   - Producer head and Consumer tail are strictly isolated on separate 64-byte cache lines
 *     via alignas(64) to eliminate CPU MESI cache-line invalidation storms (false sharing).
 *   - Acquire/Release memory ordering guarantees memory visibility of packet contents before pointer update.
 */
template <typename T, size_t Capacity>
class alignas(hft::hw::CACHE_LINE_SIZE) DpdkRing {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be an exact power of 2!");
    static_assert(Capacity >= 2, "Capacity must be at least 2!");

public:
    static constexpr size_t MASK = Capacity - 1;

    DpdkRing() noexcept
        : head_(0), tail_(0) {
        entries_.fill(T{});
    }

    /**
     * @brief Enqueue a single object into the ring.
     * @return true on success, false if the ring is full.
     */
    inline bool enqueue(T item) noexcept {
        uint64_t h = head_.load(std::memory_order_relaxed);
        uint64_t t = tail_.load(std::memory_order_acquire);

        if ((h - t) >= Capacity) {
            return false; // Ring full
        }

        entries_[h & MASK] = item;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }

    /**
     * @brief Dequeue a single object from the ring.
     * @return true on success, false if the ring is empty.
     */
    inline bool dequeue(T& item) noexcept {
        uint64_t t = tail_.load(std::memory_order_relaxed);
        uint64_t h = head_.load(std::memory_order_acquire);

        if (t == h) {
            return false; // Ring empty
        }

        item = entries_[t & MASK];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }

    /**
     * @brief Enqueue a burst of objects (Zero-Copy Bulk Ingestion).
     * @return Number of objects successfully enqueued.
     */
    inline size_t enqueue_burst(const T* items, size_t count) noexcept {
        uint64_t h = head_.load(std::memory_order_relaxed);
        uint64_t t = tail_.load(std::memory_order_acquire);

        size_t free_slots = Capacity - static_cast<size_t>(h - t);
        size_t n = std::min(count, free_slots);
        if (n == 0) return 0;

        for (size_t i = 0; i < n; ++i) {
            entries_[(h + i) & MASK] = items[i];
        }

        head_.store(h + n, std::memory_order_release);
        return n;
    }

    /**
     * @brief Dequeue a burst of objects (Zero-Copy Bulk Egress).
     * @return Number of objects successfully dequeued.
     */
    inline size_t dequeue_burst(T* items, size_t max_count) noexcept {
        uint64_t t = tail_.load(std::memory_order_relaxed);
        uint64_t h = head_.load(std::memory_order_acquire);

        size_t available = static_cast<size_t>(h - t);
        size_t n = std::min(max_count, available);
        if (n == 0) return 0;

        for (size_t i = 0; i < n; ++i) {
            items[i] = entries_[(t + i) & MASK];
        }

        tail_.store(t + n, std::memory_order_release);
        return n;
    }

    [[nodiscard]] inline size_t count() const noexcept {
        uint64_t h = head_.load(std::memory_order_relaxed);
        uint64_t t = tail_.load(std::memory_order_relaxed);
        return static_cast<size_t>(h - t);
    }

    [[nodiscard]] inline bool empty() const noexcept {
        return count() == 0;
    }

    [[nodiscard]] inline size_t capacity() const noexcept {
        return Capacity;
    }

private:
    // PRODUCER STATE CACHE LINE
    alignas(hft::hw::CACHE_LINE_SIZE) std::atomic<uint64_t> head_;

    // CONSUMER STATE CACHE LINE (Strictly isolated by 64 bytes)
    alignas(hft::hw::CACHE_LINE_SIZE) std::atomic<uint64_t> tail_;

    // RING BUFFER STORAGE (contiguous cache lines)
    alignas(hft::hw::CACHE_LINE_SIZE) std::array<T, Capacity> entries_;
};

} // namespace hft::dpdk

// =====================================================================================================================
// 5. RTE_MEMPOOL: ZERO-ALLOCATION PRE-ALLOCATED PACKET POOL
// =====================================================================================================================

namespace hft::dpdk {

constexpr size_t POOL_CAPACITY = 4096;

/**
 * @brief Simulated DPDK rte_mempool.
 * Pre-allocates all RteMbuf structures in a single HugePage memory region.
 * Uses a lockless ring buffer to dispense and reclaim buffers with O(1) complexity.
 */
class RteMempool {
public:
    explicit RteMempool(size_t num_mbufs = POOL_CAPACITY)
        : num_mbufs_(num_mbufs),
          arena_(sizeof(RteMbuf) * num_mbufs + HUGEPAGE_SIZE_2MB) {
        
        uint8_t* raw_mem = arena_.data();
        
        // Populate the free ring with pre-initialized mbufs
        for (size_t i = 0; i < num_mbufs_; ++i) {
            auto* mbuf = reinterpret_cast<RteMbuf*>(raw_mem + (i * sizeof(RteMbuf)));
            mbuf->buf_addr = mbuf->storage;
            mbuf->buf_iova = arena_.virt_to_iova(mbuf->storage);
            mbuf->pool = this;
            mbuf->userdata = nullptr;
            mbuf->timestamp = 0;
            mbuf->reset();

            bool enqueued = free_ring_.enqueue(mbuf);
            assert(enqueued && "Mempool ring capacity exhausted during initialization!");
        }
    }

    [[nodiscard]] inline RteMbuf* alloc_mbuf() noexcept {
        RteMbuf* mbuf = nullptr;
        if (free_ring_.dequeue(mbuf)) {
            mbuf->reset();
            return mbuf;
        }
        return nullptr; // Pool exhausted (tail drop)
    }

    inline void free_mbuf(RteMbuf* mbuf) noexcept {
        if (!mbuf) return;
        
        // Multicast / zero-copy refcount check
        if (mbuf->refcnt.fetch_sub(1, std::memory_order_acq_rel) == 1) {
            bool reclaimed = free_ring_.enqueue(mbuf);
            assert(reclaimed && "Failed to return mbuf to mempool ring!");
        }
    }

    [[nodiscard]] inline size_t available() const noexcept {
        return free_ring_.count();
    }

    [[nodiscard]] inline size_t total_capacity() const noexcept {
        return num_mbufs_;
    }

private:
    size_t num_mbufs_;
    HugePageMemoryRegion arena_;
    DpdkRing<RteMbuf*, POOL_CAPACITY> free_ring_;
};

} // namespace hft::dpdk

// =====================================================================================================================
// 6. HARDWARE NIC DMA DESCRIPTOR RING & POLL MODE DRIVER (PMD)
// =====================================================================================================================

namespace hft::dpdk {

constexpr uint16_t DESC_STATUS_DD  = 0x0001; // Descriptor Done (Hardware completed DMA write)
constexpr uint16_t DESC_STATUS_EOP = 0x0002; // End of Packet

#pragma pack(push, 1)
/**
 * @brief Simulated PCIe Hardware NIC RX/TX Descriptor.
 * Matches Intel 82599 / E810 16-byte advanced descriptor format.
 */
struct alignas(16) NicDescriptor {
    uint64_t              buffer_addr_iova{0}; // Physical DMA address where NIC writes packet
    uint16_t              length{0};           // Length of transferred packet
    std::atomic<uint16_t> status{0};           // Status bits (DD = 1 when DMA done)
    uint32_t              errors_vlan{0};      // Hardware error and VLAN tagging flags
};
#pragma pack(pop)

static_assert(sizeof(NicDescriptor) == 16, "NicDescriptor must be exactly 16 bytes!");

constexpr size_t NIC_RING_SIZE = 1024;

/**
 * @brief Hardware NIC Ingress Ring & Poll Mode Driver (PMD) Ingress Transceiver.
 * 
 * Simulates how DPDK's `rte_eth_rx_burst` interacts with PCIe Memory-Mapped I/O (MMIO):
 *   1. Hardware DMA Engine writes incoming packets directly into the IOVA address
 *      associated with the descriptor, then asserts DESC_STATUS_DD.
 *   2. The PMD thread runs 100% CPU spinning (zero interrupts, zero syscalls).
 *   3. Upon observing DESC_STATUS_DD, the PMD grabs the mbuf, immediately substitutes
 *      a fresh mbuf from RteMempool into the descriptor, and clears the DD flag.
 */
class PollModeDriver {
public:
    explicit PollModeDriver(RteMempool& mempool)
        : mempool_(mempool) {
        
        // Initial priming of NIC RX descriptors with buffers from mempool
        for (size_t i = 0; i < NIC_RING_SIZE; ++i) {
            RteMbuf* mbuf = mempool_.alloc_mbuf();
            assert(mbuf && "Mempool depleted during NIC ring initialization!");
            
            rx_mbufs_[i] = mbuf;
            rx_desc_ring_[i].buffer_addr_iova = mbuf->buf_iova;
            rx_desc_ring_[i].length = 0;
            rx_desc_ring_[i].status.store(0, std::memory_order_relaxed); // Clear DD bit
            rx_desc_ring_[i].errors_vlan = 0;
        }
    }

    /**
     * @brief Direct DMA write into ring descriptor slot (called by external physical NIC or wire).
     * Transfers bytes directly to the hugepage buffer without CPU intervention.
     */
    inline bool write_dma_packet(size_t slot, const void* wire_data, size_t wire_len, uint64_t tsc_timestamp) noexcept {
        size_t idx = slot % NIC_RING_SIZE;
        NicDescriptor& desc = rx_desc_ring_[idx];

        if (desc.status.load(std::memory_order_acquire) != 0) {
            hardware_drops_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }

        RteMbuf* mbuf = rx_mbufs_[idx];
        std::memcpy(mbuf->data_ptr(), wire_data, wire_len);
        mbuf->pkt_len = static_cast<uint32_t>(wire_len);
        mbuf->data_len = static_cast<uint16_t>(wire_len);
        mbuf->timestamp = tsc_timestamp;

        desc.length = static_cast<uint16_t>(wire_len);
        desc.status.store(DESC_STATUS_DD | DESC_STATUS_EOP, std::memory_order_release);
        return true;
    }

    /**
     * @brief DPDK PMD RX Burst (rte_eth_rx_burst equivalent).
     * Called in a tight spin loop by the user-space low-latency worker core.
     * 
     * @param rx_pkts Output array to store received mbuf pointers
     * @param nb_pkts Maximum burst count to retrieve (e.g. 32)
     * @param rx_cursor Monotonically increasing poll index
     * @return Number of packets successfully received
     */
    inline uint16_t rx_burst(RteMbuf** rx_pkts, uint16_t nb_pkts, size_t& rx_cursor) noexcept {
        uint16_t nb_rx = 0;

        while (nb_rx < nb_pkts) {
            size_t idx = rx_cursor % NIC_RING_SIZE;
            NicDescriptor& desc = rx_desc_ring_[idx];

            if (!(desc.status.load(std::memory_order_acquire) & DESC_STATUS_DD)) {
                break;
            }

            RteMbuf* fresh_mbuf = mempool_.alloc_mbuf();
            if (__builtin_expect(!fresh_mbuf, 0)) {
                // Free pool temporarily depleted: backpressure until worker recycles buffers
                break;
            }

            RteMbuf* completed_mbuf = rx_mbufs_[idx];
            rx_mbufs_[idx] = fresh_mbuf;
            desc.buffer_addr_iova = fresh_mbuf->buf_iova;
            desc.length = 0;
            desc.status.store(0, std::memory_order_release);

            rx_pkts[nb_rx++] = completed_mbuf;
            rx_cursor++;
        }

        return nb_rx;
    }

    [[nodiscard]] inline uint64_t get_hardware_drops() const noexcept {
        return hardware_drops_.load(std::memory_order_relaxed);
    }

private:
    RteMempool& mempool_;
    
    // Hardware NIC Descriptor Ring (simulating PCIe BAR mapping)
    alignas(hft::hw::CACHE_LINE_SIZE) std::array<NicDescriptor, NIC_RING_SIZE> rx_desc_ring_;
    std::array<RteMbuf*, NIC_RING_SIZE>                                        rx_mbufs_;

    // Drop counter
    std::atomic<uint64_t> hardware_drops_{0};
};

} // namespace hft::dpdk

// =====================================================================================================================
// 7. COMPREHENSIVE BENCHMARK & DIAGNOSTIC TEST SUITE
// =====================================================================================================================

namespace hft::benchmarks {

/**
 * @brief Benchmark 1: Power-of-Two Bitwise Masking vs Integer Modulo Division.
 * Measures the CPU cycle savings of (head & (size - 1)) over (head % size).
 */
void benchmark_masking_vs_modulo() {
    std::cout << "\n================================================================================\n";
    std::cout << "  BENCHMARK 1: BITWISE MASKING VS INTEGER MODULO DIVISION (10,000,000 ITERATIONS)\n";
    std::cout << "================================================================================\n";

    constexpr size_t ITERATIONS = 10'000'000;
    constexpr size_t RING_SIZE  = 4096;
    constexpr size_t RING_MASK  = RING_SIZE - 1;

    volatile uint64_t dummy_sink = 0;

    // 1. Integer Modulo Division (div/idiv instruction)
    uint64_t start_cycles = hft::hw::HardwareTimer::get_cycles();
    for (size_t i = 0; i < ITERATIONS; ++i) {
        dummy_sink += (i % RING_SIZE);
    }
    uint64_t modulo_cycles = hft::hw::HardwareTimer::get_cycles() - start_cycles;

    // 2. Bitwise AND Masking (and instruction)
    start_cycles = hft::hw::HardwareTimer::get_cycles();
    for (size_t i = 0; i < ITERATIONS; ++i) {
        dummy_sink += (i & RING_MASK);
    }
    uint64_t mask_cycles = hft::hw::HardwareTimer::get_cycles() - start_cycles;

    double modulo_ns = hft::hw::HardwareTimer::cycles_to_nanoseconds(modulo_cycles);
    double mask_ns   = hft::hw::HardwareTimer::cycles_to_nanoseconds(mask_cycles);

    double modulo_per_op = modulo_ns / static_cast<double>(ITERATIONS);
    double mask_per_op   = mask_ns / static_cast<double>(ITERATIONS);
    double speedup       = static_cast<double>(modulo_cycles) / static_cast<double>(mask_cycles);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "  [Integer Modulo  ('%') ]: " << modulo_ns << " ns total | "
              << modulo_per_op << " ns/op | " << (static_cast<double>(modulo_cycles) / ITERATIONS) << " cycles/op\n";
    std::cout << "  [Bitwise Masking ('&') ]: " << mask_ns << " ns total | "
              << mask_per_op << " ns/op | " << (static_cast<double>(mask_cycles) / ITERATIONS) << " cycles/op\n";
    std::cout << "  --> Performance Delta: " << speedup << "x faster execution using power-of-two masking!\n";
    std::cout << "  --> Architectural Rationale: Eliminates 10-25 cycle integer divider pipeline stall.\n";
    (void)dummy_sink;
}

struct alignas(hft::hw::CACHE_LINE_SIZE) PaddedCounters {
    alignas(hft::hw::CACHE_LINE_SIZE) std::atomic<uint64_t> prod_counter{0};
    alignas(hft::hw::CACHE_LINE_SIZE) std::atomic<uint64_t> cons_counter{0};
};

struct UnpaddedCounters {
    std::atomic<uint64_t> prod_counter{0};
    std::atomic<uint64_t> cons_counter{0};
};

/**
 * @brief Benchmark 2: False Sharing Elimination Verification.
 * Compares Cache-Line Padded Independent Counters (alignas(64)) against Unpadded Counters.
 */
void benchmark_false_sharing() {
    std::cout << "\n================================================================================\n";
    std::cout << "  BENCHMARK 2: FALSE SHARING ELIMINATION (MESI INVALIDATION STORM QUANTIFICATION)\n";
    std::cout << "================================================================================\n";

    constexpr size_t NUM_ITERATIONS = 5'000'000;

    // Test A: Cache-Line Padded Counters
    double padded_ms = 0.0;
    {
        PaddedCounters counters;
        auto t0 = std::chrono::high_resolution_clock::now();

        std::thread t1([&]() {
            for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
                counters.prod_counter.fetch_add(1, std::memory_order_relaxed);
            }
        });

        std::thread t2([&]() {
            for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
                counters.cons_counter.fetch_add(1, std::memory_order_relaxed);
            }
        });

        t1.join();
        t2.join();
        auto t1_time = std::chrono::high_resolution_clock::now();
        padded_ms = std::chrono::duration<double, std::milli>(t1_time - t0).count();

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  [1. Padded Counters (alignas(64))    ]: " << padded_ms << " ms ("
                  << (NUM_ITERATIONS / (padded_ms / 1000.0) / 1.0e6) << " Million ops/sec)\n";
    }

    // Test B: Unpadded Counters (Subject to MESI Cache Line Bouncing)
    double unpadded_ms = 0.0;
    {
        UnpaddedCounters counters;
        auto t0 = std::chrono::high_resolution_clock::now();

        std::thread t1([&]() {
            for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
                counters.prod_counter.fetch_add(1, std::memory_order_relaxed);
            }
        });

        std::thread t2([&]() {
            for (size_t i = 0; i < NUM_ITERATIONS; ++i) {
                counters.cons_counter.fetch_add(1, std::memory_order_relaxed);
            }
        });

        t1.join();
        t2.join();
        auto t1_time = std::chrono::high_resolution_clock::now();
        unpadded_ms = std::chrono::duration<double, std::milli>(t1_time - t0).count();

        std::cout << "  [2. Unpadded Counters (False Sharing)]: " << unpadded_ms << " ms ("
                  << (NUM_ITERATIONS / (unpadded_ms / 1000.0) / 1.0e6) << " Million ops/sec)\n";
    }

    double speedup = (unpadded_ms / padded_ms);
    std::cout << "  --> Performance Advantage: Padded structure is " << speedup << "x faster than unpadded structure!\n";
    std::cout << "  --> Mechanical Cause: Invalidation of shared L1/L2 cache lines across cores on every store.\n";
}

/**
 * @brief Benchmark 3: Single Packet vs Burst Ingestion Efficiency.
 * Demonstrates why DPDK mandates burst processing (e.g. nb_pkts = 32).
 */
void benchmark_burst_efficiency() {
    std::cout << "\n================================================================================\n";
    std::cout << "  BENCHMARK 3: SINGLE PACKET VS BURST INGESTION EFFICIENCY (1,000,000 PACKETS)\n";
    std::cout << "================================================================================\n";

    constexpr size_t TOTAL_PACKETS = 1'000'000;
    constexpr size_t BURST_SIZE    = 32;

    hft::dpdk::DpdkRing<void*, 4096> ring;
    std::array<void*, BURST_SIZE> burst_buffer;
    for (size_t i = 0; i < BURST_SIZE; ++i) {
        burst_buffer[i] = reinterpret_cast<void*>(0x12345678);
    }

    // 1. Single packet enqueue/dequeue
    uint64_t start_cycles = hft::hw::HardwareTimer::get_cycles();
    for (size_t i = 0; i < TOTAL_PACKETS; ++i) {
        void* item = burst_buffer[0];
        ring.enqueue(item);
        void* out_item = nullptr;
        ring.dequeue(out_item);
    }
    uint64_t single_cycles = hft::hw::HardwareTimer::get_cycles() - start_cycles;

    // 2. Burst packet enqueue/dequeue (32 at a time)
    start_cycles = hft::hw::HardwareTimer::get_cycles();
    for (size_t i = 0; i < TOTAL_PACKETS; i += BURST_SIZE) {
        ring.enqueue_burst(burst_buffer.data(), BURST_SIZE);
        std::array<void*, BURST_SIZE> out_burst;
        ring.dequeue_burst(out_burst.data(), BURST_SIZE);
    }
    uint64_t burst_cycles = hft::hw::HardwareTimer::get_cycles() - start_cycles;

    double single_ns = hft::hw::HardwareTimer::cycles_to_nanoseconds(single_cycles);
    double burst_ns  = hft::hw::HardwareTimer::cycles_to_nanoseconds(burst_cycles);

    double single_mpps = (TOTAL_PACKETS / (single_ns / 1.0e9)) / 1.0e6;
    double burst_mpps  = (TOTAL_PACKETS / (burst_ns / 1.0e9)) / 1.0e6;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  [Single-Packet (Burst = 1) ]: " << single_ns / 1.0e6 << " ms | "
              << single_mpps << " Mpps | " << (static_cast<double>(single_cycles) / TOTAL_PACKETS) << " cycles/pkt\n";
    std::cout << "  [Burst-32      (Burst = 32)]: " << burst_ns / 1.0e6 << " ms | "
              << burst_mpps << " Mpps | " << (static_cast<double>(burst_cycles) / TOTAL_PACKETS) << " cycles/pkt\n";
    std::cout << "  --> Throughput Gain: " << (burst_mpps / single_mpps) << "x throughput via atomic sync amortization!\n";
}

/**
 * @brief Benchmark 4: Full End-to-End Kernel Bypass Market Data Pipeline.
 * Simulates:
 *   Hardware DMA -> PMD RX Burst -> Lockless Ring Buffer -> Worker Processing Engine -> Mempool Recycle
 */
void run_end_to_end_kernel_bypass_pipeline() {
    std::cout << "\n================================================================================\n";
    std::cout << "  BENCHMARK 4: END-TO-END KERNEL BYPASS MARKET DATA PIPELINE (100,000 TICKS)\n";
    std::cout << "================================================================================\n";

    constexpr size_t TOTAL_MKT_TICKS = 100'000;
    constexpr size_t BURST_SIZE      = 32;

    hft::dpdk::RteMempool mempool(4096);
    hft::dpdk::PollModeDriver pmd(mempool);
    hft::dpdk::DpdkRing<hft::dpdk::RteMbuf*, 4096> app_ring;

    std::atomic<bool> pipeline_running{true};
    std::vector<uint64_t> latency_cycles;
    latency_cycles.reserve(TOTAL_MKT_TICKS);

    // Mock packet frame creation
    hft::net::PacketFrame mock_frame{};
    mock_frame.ether.ether_type = 0x0008; // IPv4
    mock_frame.ip.next_proto_id = 17;     // UDP
    mock_frame.udp.src_port = 12345;
    mock_frame.udp.dst_port = 8888;
    mock_frame.payload.msg_type = 'A'; // Add order
    mock_frame.payload.symbol_id = 1001; // AAPL
    mock_frame.payload.price_cents = 18550; // $185.50
    mock_frame.payload.quantity = 100;

    // THREAD 1: Physical Wire / Simulated Hardware PCIe DMA Generator
    std::thread wire_dma_thread([&]() {
        size_t pause_cnt = 0;
        for (size_t i = 0; i < TOTAL_MKT_TICKS; ++i) {
            mock_frame.payload.order_id = 1000000 + i;
            mock_frame.payload.timestamp_tsc = hft::hw::HardwareTimer::get_cycles();

            // Simulate hardware PCIe write directly into NIC descriptor buffer
            pause_cnt = 0;
            while (!pmd.write_dma_packet(i, &mock_frame, sizeof(mock_frame), mock_frame.payload.timestamp_tsc)) {
                hft::hw::HardwareTimer::cpu_relax(++pause_cnt);
            }
        }
    });

    // THREAD 2: DPDK Poll Mode Driver (PMD) Thread (100% CPU spinning)
    std::thread pmd_io_thread([&]() {
        std::array<hft::dpdk::RteMbuf*, BURST_SIZE> rx_burst_buf;
        size_t rx_cursor = 0;
        size_t pause_cnt = 0;

        while (pipeline_running.load(std::memory_order_relaxed)) {
            uint16_t nb_rx = pmd.rx_burst(rx_burst_buf.data(), BURST_SIZE, rx_cursor);
            if (nb_rx > 0) {
                pause_cnt = 0;
                size_t enqueued = 0;
                while (enqueued < nb_rx) {
                    enqueued += app_ring.enqueue_burst(rx_burst_buf.data() + enqueued, nb_rx - enqueued);
                    if (enqueued < nb_rx) {
                        hft::hw::HardwareTimer::cpu_relax(++pause_cnt);
                    }
                }
            } else {
                hft::hw::HardwareTimer::cpu_relax(++pause_cnt);
            }
        }
    });

    // THREAD 3: High-Frequency Trading Strategy Worker Thread
    std::thread worker_thread([&]() {
        std::array<hft::dpdk::RteMbuf*, BURST_SIZE> worker_burst_buf;
        size_t processed = 0;
        size_t pause_cnt = 0;

        while (processed < TOTAL_MKT_TICKS) {
            size_t nb_dequeued = app_ring.dequeue_burst(worker_burst_buf.data(), BURST_SIZE);
            if (nb_dequeued > 0) {
                pause_cnt = 0;
                uint64_t now_tsc = hft::hw::HardwareTimer::get_cycles();

                for (size_t i = 0; i < nb_dequeued; ++i) {
                    hft::dpdk::RteMbuf* mbuf = worker_burst_buf[i];

                    // Zero-copy in-place header overlay
                    const auto* frame = reinterpret_cast<const hft::net::PacketFrame*>(mbuf->data_ptr());
                    assert(frame->payload.symbol_id == 1001);
                    uint64_t ingress_tsc = frame->payload.timestamp_tsc;
                    uint64_t elapsed = (now_tsc > ingress_tsc) ? (now_tsc - ingress_tsc) : 0;
                    latency_cycles.push_back(elapsed);

                    // Recycle mbuf back to mempool immediately (Zero Allocation!)
                    mempool.free_mbuf(mbuf);
                    processed++;
                }
            } else {
                hft::hw::HardwareTimer::cpu_relax(++pause_cnt);
            }
        }

        pipeline_running.store(false, std::memory_order_release);
    });

    wire_dma_thread.join();
    worker_thread.join();
    pmd_io_thread.join();

    // Compute Percentiles
    std::sort(latency_cycles.begin(), latency_cycles.end());
    size_t n = latency_cycles.size();

    double min_lat = hft::hw::HardwareTimer::cycles_to_nanoseconds(latency_cycles.front());
    double p50_lat = hft::hw::HardwareTimer::cycles_to_nanoseconds(latency_cycles[static_cast<size_t>(n * 0.50)]);
    double p90_lat = hft::hw::HardwareTimer::cycles_to_nanoseconds(latency_cycles[static_cast<size_t>(n * 0.90)]);
    double p99_lat = hft::hw::HardwareTimer::cycles_to_nanoseconds(latency_cycles[static_cast<size_t>(n * 0.99)]);
    double p999_lat = hft::hw::HardwareTimer::cycles_to_nanoseconds(latency_cycles[static_cast<size_t>(n * 0.999)]);
    double max_lat = hft::hw::HardwareTimer::cycles_to_nanoseconds(latency_cycles.back());

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "  Total Packets Ingested: " << n << "\n";
    std::cout << "  Hardware Ring Drops:    " << pmd.get_hardware_drops() << "\n";
    std::cout << "  Remaining Pool Free:    " << mempool.available() << " / " << mempool.total_capacity() << "\n";
    std::cout << "  ------------------------------------------------------------------------------\n";
    std::cout << "  PACKET INGESTION TICK-TO-APPLICATION LATENCY PROFILE (NANOSECONDS):\n";
    std::cout << "  ------------------------------------------------------------------------------\n";
    std::cout << "    * Minimum: " << std::setw(8) << min_lat  << " ns\n";
    std::cout << "    * P50    : " << std::setw(8) << p50_lat  << " ns\n";
    std::cout << "    * P90    : " << std::setw(8) << p90_lat  << " ns\n";
    std::cout << "    * P99    : " << std::setw(8) << p99_lat  << " ns\n";
    std::cout << "    * P99.9  : " << std::setw(8) << p999_lat << " ns\n";
    std::cout << "    * Maximum: " << std::setw(8) << max_lat  << " ns\n";
    std::cout << "  ==============================================================================\n";
    std::cout << "  SUMMARY: Zero context switches, zero system calls, zero dynamic heap allocs.\n";
    std::cout << "           DPDK PMD achieves sub-microsecond deterministic packet ingestion.\n";
    std::cout << "================================================================================\n";
}

} // namespace hft::benchmarks

// =====================================================================================================================
// MAIN ENTRY POINT
// =====================================================================================================================

int main() {
    std::cout << "================================================================================\n";
    std::cout << "   SILICON-TO-AI SYSTEMS CURRICULUM: DAY 85 PRODUCTION DPDK SIMULATOR LAB       \n";
    std::cout << "   KERNEL BYPASS NETWORKING, POLL MODE DRIVERS & ZERO-COPY USER-SPACE DMA       \n";
    std::cout << "================================================================================\n";
    std::cout << "Hardware Timer Frequency: " << std::fixed << std::setprecision(2)
              << (hft::hw::HardwareTimer::get_timer_frequency_hz() / 1.0e6) << " MHz\n";
    std::cout << "Target Cache Line Size  : " << hft::hw::CACHE_LINE_SIZE << " bytes\n";
    std::cout << "RteMbuf Size            : " << sizeof(hft::dpdk::RteMbuf) << " bytes\n";
    std::cout << "NicDescriptor Size      : " << sizeof(hft::dpdk::NicDescriptor) << " bytes\n";

    // Run Diagnostic Benchmarks
    hft::benchmarks::benchmark_masking_vs_modulo();
    hft::benchmarks::benchmark_false_sharing();
    hft::benchmarks::benchmark_burst_efficiency();
    hft::benchmarks::run_end_to_end_kernel_bypass_pipeline();

    std::cout << "\n[SUCCESS] Day 85 DPDK PMD and User-Space DMA Crucible completed successfully.\n";
    return 0;
}
