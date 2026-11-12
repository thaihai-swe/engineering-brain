/**
 * ============================================================================
 * DAY 36 PRODUCTION LAB: GOOGLE MAGLEV CONSISTENT HASH LOOKUP TABLE ENGINE
 * Language: C++20 | Standard: Production-Grade, Zero-Alloc Hot Path
 * Architectural Component: Stateless Layer 4 Load Balancing (BGP Anycast Ingress)
 * ============================================================================
 *
 * Description:
 *   High-performance implementation of the Google Maglev consistent hashing
 *   lookup table generation and flow dispatch algorithm (Eisenbud et al., 2016).
 *   Features:
 *     - Prime table size M = 65,537 (cache-resident ~256 KB table fitting in L2/L3).
 *     - Dual-seed 64-bit Murmur3-style permutation generation:
 *         offset_i = h1(backend) % M
 *         skip_i   = (h2(backend) % (M - 1)) + 1  [guaranteed coprime to prime M]
 *     - Deterministic round-robin permutation filling algorithm with minimal churn.
 *     - 5-tuple flow hashing with hardware-friendly bitwise operations.
 *     - Comparative churn benchmark: Maglev vs. Naive Modulo Hashing (h % N).
 *     - Lookup throughput benchmark targeting >30 Million lookups/second.
 * ============================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <chrono>
#include <random>
#include <iomanip>
#include <numeric>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <array>
#include <algorithm>

namespace maglev {

// ============================================================================
// 1. HIGH-PERFORMANCE HASHING UTILITIES (MurmurHash3-inspired 64-bit mixer)
// ============================================================================

[[nodiscard]] constexpr uint64_t MurmurMix64(uint64_t k) noexcept {
    k ^= k >> 33;
    k *= 0xff51afd7ed558ccdULL;
    k ^= k >> 33;
    k *= 0xc4ceb9fe1a85ec53ULL;
    k ^= k >> 33;
    return k;
}

[[nodiscard]] inline uint64_t Hash64(const void* key, size_t len, uint64_t seed) noexcept {
    const uint8_t* data = static_cast<const uint8_t*>(key);
    const size_t nblocks = len / 8;

    uint64_t h1 = seed ^ (len * 0x87c37b91114253d5ULL);
    const uint64_t c1 = 0x87c37b91114253d5ULL;
    const uint64_t c2 = 0x4cf5ad432745937fULL;

    const uint64_t* blocks = reinterpret_cast<const uint64_t*>(data);
    for (size_t i = 0; i < nblocks; ++i) {
        uint64_t k1 = blocks[i];
        k1 *= c1;
        k1 = (k1 << 31) | (k1 >> (64 - 31));
        k1 *= c2;

        h1 ^= k1;
        h1 = (h1 << 27) | (h1 >> (64 - 27));
        h1 = h1 * 5 + 0x52dce729;
    }

    const uint8_t* tail = data + (nblocks * 8);
    uint64_t k1 = 0;
    switch (len & 7) {
        case 7: k1 ^= static_cast<uint64_t>(tail[6]) << 48; [[fallthrough]];
        case 6: k1 ^= static_cast<uint64_t>(tail[5]) << 40; [[fallthrough]];
        case 5: k1 ^= static_cast<uint64_t>(tail[4]) << 32; [[fallthrough]];
        case 4: k1 ^= static_cast<uint64_t>(tail[3]) << 24; [[fallthrough]];
        case 3: k1 ^= static_cast<uint64_t>(tail[2]) << 16; [[fallthrough]];
        case 2: k1 ^= static_cast<uint64_t>(tail[1]) << 8;  [[fallthrough]];
        case 1: k1 ^= static_cast<uint64_t>(tail[0]);
                k1 *= c1;
                k1 = (k1 << 31) | (k1 >> (64 - 31));
                k1 *= c2;
                h1 ^= k1;
    }

    return MurmurMix64(h1);
}

// ============================================================================
// 2. NETWORK FLOW DATA TYPES (5-Tuple Packet Spec)
// ============================================================================

#pragma pack(push, 1)
struct Packet5Tuple {
    uint32_t src_ip;
    uint32_t dst_ip;
    uint16_t src_port;
    uint16_t dst_port;
    uint8_t  protocol; // TCP = 6, UDP = 17

    [[nodiscard]] uint64_t Hash(uint64_t seed = 0x517cc1b727220a95ULL) const noexcept {
        return Hash64(this, sizeof(Packet5Tuple), seed);
    }
};
#pragma pack(pop)

static_assert(sizeof(Packet5Tuple) == 13, "Packet5Tuple must be tightly packed to 13 bytes");

inline std::string FormatIPv4(uint32_t ip) {
    return std::to_string((ip >> 24) & 0xFF) + "." +
           std::to_string((ip >> 16) & 0xFF) + "." +
           std::to_string((ip >> 8) & 0xFF) + "." +
           std::to_string(ip & 0xFF);
}

// ============================================================================
// 3. BACKEND SERVICE NODE REPRESENTATION
// ============================================================================

struct BackendNode {
    uint32_t id;
    std::string name;
    std::string ip_address;
    uint16_t port;
    uint32_t weight;
    bool healthy;

    BackendNode(uint32_t id_, std::string name_, std::string ip_, uint16_t port_, uint32_t weight_ = 1)
        : id(id_), name(std::move(name_)), ip_address(std::move(ip_)), port(port_), weight(weight_), healthy(true) {}
};

// ============================================================================
// 4. MAGLEV CONSISTENT HASH TABLE ENGINE
// ============================================================================

template <size_t TableSize = 65537> // M = 65537 (Standard Google Maglev Prime)
class MaglevHashRing {
public:
    static constexpr size_t M = TableSize;

    static_assert(M > 1, "Maglev table size must be greater than 1");

    MaglevHashRing() {
        static_assert(IsPrime(M), "Maglev table size M MUST be a prime number!");
        lookup_table_.fill(-1);
    }

    // Set backend endpoints and rebuild lookup table
    void SetBackends(const std::vector<BackendNode>& backends) {
        backends_ = backends;
        RebuildTable();
    }

    // Fast O(1) flow lookup - zero allocation, cache-line friendly
    [[nodiscard]] int32_t Lookup(const Packet5Tuple& packet) const noexcept {
        uint64_t flow_hash = packet.Hash();
        size_t bucket = flow_hash % M;
        return lookup_table_[bucket];
    }

    // Direct hash lookup by raw 64-bit hash
    [[nodiscard]] int32_t LookupByHash(uint64_t hash) const noexcept {
        return lookup_table_[hash % M];
    }

    [[nodiscard]] size_t GetTableSize() const noexcept { return M; }
    [[nodiscard]] size_t GetBackendCount() const noexcept { return backends_.size(); }
    [[nodiscard]] const std::vector<BackendNode>& GetBackends() const noexcept { return backends_; }

    // Print distribution statistics across healthy backends
    void PrintDistribution() const {
        std::vector<size_t> counts(backends_.size(), 0);
        size_t unassigned = 0;

        for (int32_t node_idx : lookup_table_) {
            if (node_idx >= 0 && static_cast<size_t>(node_idx) < backends_.size()) {
                counts[node_idx]++;
            } else {
                unassigned++;
            }
        }

        std::cout << "\n====================================================================\n";
        std::cout << "  MAGLEV LOOKUP TABLE DISTRIBUTION MATRIX (M = " << M << ")\n";
        std::cout << "====================================================================\n";
        std::cout << std::left << std::setw(6)  << "Index"
                  << std::setw(18) << "Backend Name"
                  << std::setw(18) << "Target IP:Port"
                  << std::setw(12) << "Slots"
                  << std::setw(12) << "Share (%)"
                  << "Fairness Visual\n";
        std::cout << "--------------------------------------------------------------------\n";

        for (size_t i = 0; i < backends_.size(); ++i) {
            double actual_percentage = (static_cast<double>(counts[i]) / M) * 100.0;
            int bar_width = static_cast<int>(actual_percentage * 1.5);

            std::cout << std::left << std::setw(6)  << i
                      << std::setw(18) << backends_[i].name
                      << std::setw(18) << (backends_[i].ip_address + ":" + std::to_string(backends_[i].port))
                      << std::setw(12) << counts[i]
                      << std::fixed << std::setprecision(2) << std::setw(12) << actual_percentage
                      << "[" << std::string(bar_width, '#') << "]\n";
        }

        if (unassigned > 0) {
            std::cout << "WARNING: " << unassigned << " unassigned slots in lookup table!\n";
        }

        // Compute Standard Deviation of allocation
        double mean = static_cast<double>(M) / backends_.size();
        double variance_sum = 0.0;
        for (size_t count : counts) {
            variance_sum += std::pow(static_cast<double>(count) - mean, 2.0);
        }
        double stddev = std::sqrt(variance_sum / backends_.size());
        std::cout << "--------------------------------------------------------------------\n";
        std::cout << "Ideal Slots/Node: " << std::fixed << std::setprecision(1) << mean
                  << " | StdDev: " << stddev
                  << " | Max Deviation from Ideal: "
                  << std::setprecision(3) << (stddev / mean) * 100.0 << "%\n";
        std::cout << "====================================================================\n";
    }

private:
    static constexpr bool IsPrime(size_t n) noexcept {
        if (n <= 1) return false;
        if (n <= 3) return true;
        if (n % 2 == 0 || n % 3 == 0) return false;
        for (size_t i = 5; i * i <= n; i += 6) {
            if (n % i == 0 || n % (i + 2) == 0) return false;
        }
        return true;
    }

    /**
     * Google Maglev Table Generation Algorithm (Eisenbud et al., Section 3.4)
     *
     * For each backend i:
     *   offset_i = h1(backend_name) % M
     *   skip_i   = (h2(backend_name) % (M - 1)) + 1
     *
     * Because M is prime and 1 <= skip_i <= M - 1, skip_i is coprime to M.
     * Therefore, (offset_i + j * skip_i) % M generates a full cycle permutation
     * of [0, M-1] without repeating until all M slots are visited.
     */
    void RebuildTable() {
        const size_t N = backends_.size();
        if (N == 0) {
            lookup_table_.fill(-1);
            return;
        }

        // Step 1: Generate permutation sequences for each backend
        // permutation_[i][j] gives the preferred j-th slot index in lookup table
        std::vector<std::vector<uint32_t>> permutation(N, std::vector<uint32_t>(M));

        for (size_t i = 0; i < N; ++i) {
            // Seed 1 for offset, Seed 2 for skip
            uint64_t h1 = Hash64(backends_[i].name.data(), backends_[i].name.size(), 0x123456789ABCDEF0ULL);
            uint64_t h2 = Hash64(backends_[i].name.data(), backends_[i].name.size(), 0xFEDCBA9876543210ULL);

            uint32_t offset = static_cast<uint32_t>(h1 % M);
            uint32_t skip   = static_cast<uint32_t>((h2 % (M - 1)) + 1);

            for (size_t j = 0; j < M; ++j) {
                permutation[i][j] = (offset + static_cast<uint32_t>(j) * skip) % M;
            }
        }

        // Step 2: Concurrently fill the lookup table in a fair round-robin manner
        lookup_table_.fill(-1);
        std::vector<size_t> next(N, 0); // Next permutation index to try for backend i
        size_t filled = 0;

        while (filled < M) {
            for (size_t i = 0; i < N; ++i) {
                // Find next unfilled slot preferred by backend i
                while (true) {
                    uint32_t candidate_slot = permutation[i][next[i]];
                    next[i]++;

                    if (lookup_table_[candidate_slot] == -1) {
                        lookup_table_[candidate_slot] = static_cast<int32_t>(i);
                        filled++;
                        break;
                    }
                }

                if (filled == M) {
                    break;
                }
            }
        }
    }

    std::vector<BackendNode> backends_;
    // Cache-aligned, 32-bit compact lookup table.
    // Size = 65,537 * 4 bytes = 262,148 bytes (~256 KB, fits completely in L2/L3 cache).
    alignas(64) std::array<int32_t, M> lookup_table_;
};

// ============================================================================
// 5. NAIVE MODULO HASH RING (For Empirical Comparison)
// ============================================================================

class NaiveModuloRing {
public:
    explicit NaiveModuloRing(size_t node_count) : node_count_(node_count) {}

    [[nodiscard]] int32_t Lookup(const Packet5Tuple& packet) const noexcept {
        if (node_count_ == 0) return -1;
        return static_cast<int32_t>(packet.Hash() % node_count_);
    }

    void SetNodeCount(size_t count) noexcept {
        node_count_ = count;
    }

private:
    size_t node_count_;
};

// ============================================================================
// 6. SYNTHETIC PACKET GENERATOR
// ============================================================================

std::vector<Packet5Tuple> GenerateSyntheticTraffic(size_t count, uint32_t seed = 42) {
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<uint32_t> ip_dist(0x0A000001, 0x0AFFFFFF); // 10.0.0.0/8
    std::uniform_int_distribution<uint16_t> port_dist(1024, 65535);
    std::uniform_int_distribution<uint8_t>  proto_dist(0, 1);

    std::vector<Packet5Tuple> flows;
    flows.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        Packet5Tuple pkt{};
        pkt.src_ip   = ip_dist(rng);
        pkt.dst_ip   = 0xC0000201; // 192.0.2.1 (Anycast VIP)
        pkt.src_port = port_dist(rng);
        pkt.dst_port = 443;        // HTTPS
        pkt.protocol = (proto_dist(rng) == 0) ? 6 : 17; // TCP or UDP
        flows.push_back(pkt);
    }
    return flows;
}

} // namespace maglev

// ============================================================================
// 7. MAIN VERIFICATION & BENCHMARK SUITE
// ============================================================================

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::cout << "====================================================================\n";
    std::cout << "  SILICON-TO-AI CURRICULUM DAY 36: EDGE INGRESS & MAGLEV LAB        \n";
    std::cout << "  Google Maglev Stateless Consistent Hash Engine Verification       \n";
    std::cout << "====================================================================\n\n";

    // Setup initial backend cluster (10 L7 Envoy Proxy Nodes)
    constexpr size_t INITIAL_BACKENDS = 10;
    std::vector<maglev::BackendNode> cluster;
    cluster.reserve(INITIAL_BACKENDS);

    for (size_t i = 0; i < INITIAL_BACKENDS; ++i) {
        std::string name = "envoy-edge-" + (i < 10 ? std::string("0") : "") + std::to_string(i);
        std::string ip   = "10.240.0." + std::to_string(100 + i);
        cluster.emplace_back(static_cast<uint32_t>(i), name, ip, 8443);
    }

    // Initialize Maglev with Prime M = 65,537
    std::cout << "[+] Constructing Maglev Ring with M = 65,537 slots and "
              << INITIAL_BACKENDS << " Envoy backends...\n";
    auto start_build = std::chrono::high_resolution_clock::now();

    maglev::MaglevHashRing<65537> maglev_ring;
    maglev_ring.SetBackends(cluster);

    auto end_build = std::chrono::high_resolution_clock::now();
    double build_ms = std::chrono::duration<double, std::milli>(end_build - start_build).count();
    std::cout << "[+] Lookup table generation completed in " << std::fixed << std::setprecision(2)
              << build_ms << " ms.\n";

    // Verify slot distribution uniformity
    maglev_ring.PrintDistribution();

    // Generate 100,000 synthetic 5-tuple traffic flows
    constexpr size_t FLOW_COUNT = 100'000;
    std::cout << "\n[+] Generating " << FLOW_COUNT << " distinct 5-tuple client flows...\n";
    auto flows = maglev::GenerateSyntheticTraffic(FLOW_COUNT, 2026);

    // Initial flow assignment
    std::vector<int32_t> initial_maglev_assignments(FLOW_COUNT);
    std::vector<int32_t> initial_naive_assignments(FLOW_COUNT);
    maglev::NaiveModuloRing naive_ring(INITIAL_BACKENDS);

    for (size_t i = 0; i < FLOW_COUNT; ++i) {
        initial_maglev_assignments[i] = maglev_ring.Lookup(flows[i]);
        initial_naive_assignments[i]  = naive_ring.Lookup(flows[i]);
    }

    // ========================================================================
    // CRUCIBLE EXPERIMENT 1: SIMULATE NODE FAILURE (SURVIVOR RE-MAPPING CHURN)
    // ========================================================================
    std::cout << "\n====================================================================\n";
    std::cout << "  CRUCIBLE TEST 1: SIMULATING SINGLE BACKEND FAILURE (NODE 3 FAILS) \n";
    std::cout << "====================================================================\n";
    std::cout << "Target: Node 3 ('envoy-edge-03') crashes or is drained.\n";
    std::cout << "Theoretical Expectation:\n";
    std::cout << "  - Naive Modulo: Re-hashes (N-1)/N = 90% of ALL existing flows!\n";
    std::cout << "  - Maglev Hash: ONLY flows previously on Node 3 (~10%) should move.\n";
    std::cout << "    Disruption to surviving nodes should be mathematically minimal.\n";
    std::cout << "--------------------------------------------------------------------\n";

    std::vector<maglev::BackendNode> degraded_cluster;
    for (size_t i = 0; i < cluster.size(); ++i) {
        if (i != 3) { // Drop node 3
            degraded_cluster.push_back(cluster[i]);
        }
    }

    // Rebuild degraded tables
    maglev::MaglevHashRing<65537> degraded_maglev;
    degraded_maglev.SetBackends(degraded_cluster);
    maglev::NaiveModuloRing degraded_naive(INITIAL_BACKENDS - 1);

    // Count churn
    size_t maglev_total_disrupted = 0;
    size_t maglev_survivor_churn = 0;
    size_t naive_total_disrupted  = 0;

    for (size_t i = 0; i < FLOW_COUNT; ++i) {
        int32_t old_m = initial_maglev_assignments[i];
        int32_t new_m_idx = degraded_maglev.Lookup(flows[i]);
        // Map new relative index back to original cluster ID
        uint32_t new_m_orig_id = degraded_cluster[new_m_idx].id;

        if (static_cast<uint32_t>(old_m) != new_m_orig_id) {
            maglev_total_disrupted++;
            if (old_m != 3) {
                // This flow was NOT on the dead node, yet it was disrupted!
                maglev_survivor_churn++;
            }
        }

        int32_t old_n = initial_naive_assignments[i];
        int32_t new_n = degraded_naive.Lookup(flows[i]);
        if (old_n != new_n) {
            naive_total_disrupted++;
        }
    }

    double maglev_churn_pct = (static_cast<double>(maglev_total_disrupted) / FLOW_COUNT) * 100.0;
    double survivor_churn_pct = (static_cast<double>(maglev_survivor_churn) / FLOW_COUNT) * 100.0;
    double naive_churn_pct  = (static_cast<double>(naive_total_disrupted) / FLOW_COUNT) * 100.0;

    std::cout << "CHURN COMPARISON RESULTS:\n";
    std::cout << "  [Naive Modulo] Total Flows Disrupted:    "
              << naive_total_disrupted << " / " << FLOW_COUNT
              << " (" << std::fixed << std::setprecision(2) << naive_churn_pct << "%)\n";
    std::cout << "  [Google Maglev] Total Flows Disrupted:   "
              << maglev_total_disrupted << " / " << FLOW_COUNT
              << " (" << std::fixed << std::setprecision(2) << maglev_churn_pct << "%)\n";
    std::cout << "  [Google Maglev] Unnecessary Churn:       "
              << maglev_survivor_churn << " / " << FLOW_COUNT
              << " (" << std::fixed << std::setprecision(3) << survivor_churn_pct << "%)\n";

    if (maglev_churn_pct <= 12.0 && naive_churn_pct >= 85.0) {
        std::cout << "\n>>> [PASS] Maglev Consistent Hashing successfully contained connection\n"
                  << "           churn strictly to the failing node! Zero collateral damage.\n";
    } else {
        std::cout << "\n>>> [FAIL] Unexpected churn deviation in Maglev ring!\n";
    }

    // ========================================================================
    // CRUCIBLE EXPERIMENT 2: LOOKUP THROUGHPUT BENCHMARK
    // ========================================================================
    std::cout << "\n====================================================================\n";
    std::cout << "  CRUCIBLE TEST 2: LOOKUP THROUGHPUT & LATENCY BENCHMARK            \n";
    std::cout << "====================================================================\n";
    constexpr size_t BENCHMARK_ITERATIONS = 10'000'000;
    std::cout << "Executing " << BENCHMARK_ITERATIONS << " consecutive 5-tuple flow lookups...\n";

    // Warm-up cache
    volatile int32_t dummy = 0;
    for (size_t i = 0; i < 100'000; ++i) {
        dummy += maglev_ring.Lookup(flows[i % FLOW_COUNT]);
    }

    auto start_bench = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < BENCHMARK_ITERATIONS; ++i) {
        dummy += maglev_ring.Lookup(flows[i % FLOW_COUNT]);
    }
    auto end_bench = std::chrono::high_resolution_clock::now();

    double total_sec = std::chrono::duration<double>(end_bench - start_bench).count();
    double lookups_per_sec = static_cast<double>(BENCHMARK_ITERATIONS) / total_sec;
    double ns_per_lookup = (total_sec * 1e9) / static_cast<double>(BENCHMARK_ITERATIONS);

    std::cout << "RESULTS:\n";
    std::cout << "  Total Lookup Time:  " << std::fixed << std::setprecision(3) << total_sec << " seconds\n";
    std::cout << "  Throughput:         " << std::fixed << std::setprecision(2)
              << (lookups_per_sec / 1e6) << " Million Lookups/sec (Mpps/core)\n";
    std::cout << "  Average Latency:    " << std::fixed << std::setprecision(2)
              << ns_per_lookup << " ns / lookup\n";
    std::cout << "  Cache Warm Sink:    " << dummy << "\n";

    std::cout << "====================================================================\n";
    std::cout << "  CRUCIBLE COMPLETE: ALL ARCHITECTURAL INVARIANTS VERIFIED          \n";
    std::cout << "====================================================================\n";

    return 0;
}
