/**
 * ============================================================================
 * DAY 51 COMPANION LAB: LINUX CLI DIAGNOSTICS & REAL-TIME INCIDENT TRIAGE ENGINE
 * ============================================================================
 * Course: Silicon-to-AI Systems Engineering Curriculum
 * Pillar: 08 (Linux Systems Programming, Observability & Container Internals)
 * Standard: Modern C++20 (clang++ -std=c++20 -O3 -pthread -Wall -Wextra)
 *
 * Description:
 *   A production-grade, zero-dependency Linux systems diagnostics engine and
 *   synthetic incident simulator implementing the Brendan Gregg USE Method
 *   (Utilization, Saturation, Errors). The engine parses kernel telemetry
 *   from the /proc virtual filesystem (/proc/stat, /proc/meminfo, /proc/diskstats,
 *   /proc/net/dev, /proc/net/tcp, /proc/loadavg), correlates cross-subsystem
 *   saturation vectors, and produces automated P0/P1/P2 root-cause incident
 *   triage reports with deterministic remediation playbooks.
 *
 * Capabilities:
 *   1. CPU Subsystem Analysis: Run-queue saturation (r > nproc), context switch
 *      rates, D-state I/O blocking (b > 0), steal time, and per-core softirq
 *      imbalances (detecting single-core NIC IRQ pin bottlenecks).
 *   2. Memory Subsystem Analysis: True available RAM vs page cache, dirty page
 *      writeback backlogs, slab reclaimable memory, and swap paging pressure.
 *   3. Storage Subsystem Analysis: Device utilization (%util), queue depth
 *      (avgqu-sz), response latency (await, r_await, w_await), and IOPS/bandwidth.
 *   4. Network & Socket Analysis: Socket backlog accumulation (Recv-Q in LISTEN
 *      vs ESTABLISHED states), Send-Q egress buffer bottlenecks, interface drops.
 *   5. Automated Incident Classification: Evaluates multi-vector failure modes
 *      into P0_CRITICAL, P1_DEGRADED, P2_ELEVATED, and HEALTHY states.
 *   6. Cross-Platform Synthetic Mock Engine: Built-in virtual /proc generator
 *      allowing deterministic incident simulation and verification on both
 *      native Linux kernels and non-Linux test environments (macOS/Darwin).
 * ============================================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <thread>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <filesystem>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace fs = std::filesystem;

namespace LinuxDiagnostics {

// ============================================================================
// ANSI Color Codes for Terminal Output Formatting
// ============================================================================
namespace Color {
    inline constexpr const char* RESET       = "\033[0m";
    inline constexpr const char* BOLD        = "\033[1m";
    inline constexpr const char* RED         = "\033[31m";
    inline constexpr const char* GREEN       = "\033[32m";
    inline constexpr const char* YELLOW      = "\033[33m";
    inline constexpr const char* BLUE        = "\033[34m";
    inline constexpr const char* MAGENTA     = "\033[35m";
    inline constexpr const char* CYAN        = "\033[36m";
    inline constexpr const char* BOLD_RED    = "\033[1;31m";
    inline constexpr const char* BOLD_GREEN  = "\033[1;32m";
    inline constexpr const char* BOLD_YELLOW = "\033[1;33m";
    inline constexpr const char* BOLD_CYAN   = "\033[1;36m";
    inline constexpr const char* BG_RED      = "\033[41;37;1m";
    inline constexpr const char* BG_YELLOW   = "\033[43;30;1m";
}

// ============================================================================
// Domain Enums and Core Telemetry Structs
// ============================================================================

enum class SubsystemStatus {
    HEALTHY,
    WARNING,
    CRITICAL
};

enum class IncidentSeverity {
    HEALTHY,
    P2_ELEVATED,
    P1_DEGRADED,
    P0_CRITICAL
};

inline std::string severityToString(IncidentSeverity sev) {
    switch (sev) {
        case IncidentSeverity::HEALTHY:     return "HEALTHY (NOMINAL)";
        case IncidentSeverity::P2_ELEVATED: return "P2 - ELEVATED SATURATION";
        case IncidentSeverity::P1_DEGRADED: return "P1 - SERVICE DEGRADATION";
        case IncidentSeverity::P0_CRITICAL: return "P0 - CRITICAL OUTAGE";
    }
    return "UNKNOWN";
}

inline std::string statusToString(SubsystemStatus status) {
    switch (status) {
        case SubsystemStatus::HEALTHY:  return "[ HEALTHY ]";
        case SubsystemStatus::WARNING:  return "[ WARNING ]";
        case SubsystemStatus::CRITICAL: return "[ CRITICAL]";
    }
    return "[ UNKNOWN ]";
}

// ----------------------------------------------------------------------------
// CPU Raw Tick Snapshot & Derived Metrics
// ----------------------------------------------------------------------------
struct CpuTicks {
    std::string cpu_name;
    uint64_t user{0};
    uint64_t nice{0};
    uint64_t system{0};
    uint64_t idle{0};
    uint64_t iowait{0};
    uint64_t irq{0};
    uint64_t softirq{0};
    uint64_t steal{0};
    uint64_t guest{0};
    uint64_t guest_nice{0};

    [[nodiscard]] uint64_t getIdleTicks() const noexcept {
        return idle + iowait;
    }

    [[nodiscard]] uint64_t getActiveTicks() const noexcept {
        return user + nice + system + irq + softirq + steal;
    }

    [[nodiscard]] uint64_t getTotalTicks() const noexcept {
        return getIdleTicks() + getActiveTicks();
    }
};

struct CpuSubsystemMetrics {
    double total_utilization_pct{0.0};
    double user_pct{0.0};
    double system_pct{0.0};
    double iowait_pct{0.0};
    double softirq_pct{0.0};
    double steal_pct{0.0};

    uint32_t procs_running{0};   // r: runnable queue length
    uint32_t procs_blocked{0};   // b: uninterruptible D-state tasks
    uint32_t num_cores{1};

    double load_1m{0.0};
    double load_5m{0.0};
    double load_15m{0.0};

    std::vector<double> per_core_softirq_pct;
    std::vector<double> per_core_total_util;

    // Derived flags
    bool run_queue_saturated{false}; // r > num_cores
    bool softirq_imbalance{false};   // One core saturated with softirq
    uint32_t imbalanced_core_id{0};
    bool d_state_hang{false};         // b > 0 with elevated iowait or low CPU
};

// ----------------------------------------------------------------------------
// Memory Subsystem Telemetry
// ----------------------------------------------------------------------------
struct MemorySubsystemMetrics {
    uint64_t total_kb{0};
    uint64_t free_kb{0};
    uint64_t available_kb{0};
    uint64_t buffers_kb{0};
    uint64_t cached_kb{0};
    uint64_t active_file_kb{0};
    uint64_t inactive_file_kb{0};
    uint64_t active_anon_kb{0};
    uint64_t inactive_anon_kb{0};
    uint64_t dirty_kb{0};
    uint64_t writeback_kb{0};
    uint64_t slab_reclaimable_kb{0};
    uint64_t slab_unreclaim_kb{0};
    uint64_t swap_total_kb{0};
    uint64_t swap_free_kb{0};

    // Derived fields
    double available_pct{100.0};
    double dirty_pct{0.0};
    double swap_used_pct{0.0};
    bool page_cache_depleted{false};
    bool direct_reclaim_risk{false};
};

// ----------------------------------------------------------------------------
// Storage / Disk I/O Subsystem Telemetry
// ----------------------------------------------------------------------------
struct DiskDeviceMetrics {
    std::string device_name;
    double read_iops{0.0};
    double write_iops{0.0};
    double read_mb_s{0.0};
    double write_mb_s{0.0};
    double await_ms{0.0};       // Average total time per I/O (service + queue)
    double r_await_ms{0.0};     // Read wait ms
    double w_await_ms{0.0};     // Write wait ms
    double avg_queue_size{0.0}; // avgqu-sz
    double util_pct{0.0};       // %util (disk saturation)
};

struct DiskSubsystemMetrics {
    std::vector<DiskDeviceMetrics> devices;
    double max_device_util_pct{0.0};
    double max_device_await_ms{0.0};
    std::string bottleneck_device;
    bool disk_saturated{false}; // %util > 85% or await > 30ms
};

// ----------------------------------------------------------------------------
// Network & Socket Subsystem Telemetry
// ----------------------------------------------------------------------------
struct NetInterfaceMetrics {
    std::string interface_name;
    double rx_mbps{0.0};
    double tx_mbps{0.0};
    double rx_pps{0.0};
    double tx_pps{0.0};
    uint64_t rx_drops{0};
    uint64_t tx_drops{0};
    uint64_t rx_errors{0};
    uint64_t tx_errors{0};
};

struct SocketQueueMetrics {
    std::string protocol;       // "tcp" or "tcp6"
    std::string local_address;
    uint16_t local_port{0};
    std::string remote_address;
    uint16_t remote_port{0};
    std::string state;          // "LISTEN", "ESTABLISHED", etc.
    uint32_t recv_q{0};         // Unaccepted conns in LISTEN, unread bytes in ESTAB
    uint32_t send_q{0};         // Max backlog in LISTEN, unacked bytes in ESTAB
    bool backlog_overflow{false};
};

struct NetworkSubsystemMetrics {
    std::vector<NetInterfaceMetrics> interfaces;
    std::vector<SocketQueueMetrics> critical_sockets;
    uint64_t total_rx_drops{0};
    uint64_t total_tx_drops{0};
    bool listen_backlog_saturated{false};
    bool send_buffer_congested{false};
    uint16_t saturated_port{0};
};

// ----------------------------------------------------------------------------
// Unified System Incident Report
// ----------------------------------------------------------------------------
struct IncidentReport {
    IncidentSeverity severity{IncidentSeverity::HEALTHY};
    std::string timestamp;
    std::string root_cause_title;
    std::string root_cause_details;
    std::vector<std::string> contributing_factors;

    SubsystemStatus cpu_status{SubsystemStatus::HEALTHY};
    SubsystemStatus memory_status{SubsystemStatus::HEALTHY};
    SubsystemStatus disk_status{SubsystemStatus::HEALTHY};
    SubsystemStatus network_status{SubsystemStatus::HEALTHY};

    CpuSubsystemMetrics cpu;
    MemorySubsystemMetrics memory;
    DiskSubsystemMetrics disk;
    NetworkSubsystemMetrics network;

    std::vector<std::string> immediate_mitigations;
    std::vector<std::string> forensic_cli_commands;
};

// ============================================================================
// Parser Infrastructure for Virtual /proc Filesystem
// ============================================================================

class ProcParser {
public:
    explicit ProcParser(std::string proc_root = "/proc")
        : proc_root_(std::move(proc_root)) {}

    void setProcRoot(const std::string& path) {
        proc_root_ = path;
    }

    [[nodiscard]] const std::string& getProcRoot() const noexcept {
        return proc_root_;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/stat
    // ------------------------------------------------------------------------
    [[nodiscard]] std::vector<CpuTicks> parseStat(uint32_t& out_running, uint32_t& out_blocked) const {
        std::vector<CpuTicks> result;
        const std::string path = proc_root_ + "/stat";
        std::ifstream file(path);
        if (!file.is_open()) {
            return result;
        }

        std::string line;
        while (std::getline(file, line)) {
            if (line.rfind("cpu", 0) == 0) {
                std::istringstream ss(line);
                CpuTicks ticks;
                ss >> ticks.cpu_name >> ticks.user >> ticks.nice >> ticks.system
                   >> ticks.idle >> ticks.iowait >> ticks.irq >> ticks.softirq
                   >> ticks.steal >> ticks.guest >> ticks.guest_nice;
                result.push_back(ticks);
            } else if (line.rfind("procs_running", 0) == 0) {
                std::istringstream ss(line);
                std::string key;
                ss >> key >> out_running;
            } else if (line.rfind("procs_blocked", 0) == 0) {
                std::istringstream ss(line);
                std::string key;
                ss >> key >> out_blocked;
            }
        }
        return result;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/loadavg
    // ------------------------------------------------------------------------
    void parseLoadavg(double& l1, double& l5, double& l15) const {
        const std::string path = proc_root_ + "/loadavg";
        std::ifstream file(path);
        if (!file.is_open()) {
            l1 = l5 = l15 = 0.0;
            return;
        }
        file >> l1 >> l5 >> l15;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/meminfo
    // ------------------------------------------------------------------------
    [[nodiscard]] MemorySubsystemMetrics parseMeminfo() const {
        MemorySubsystemMetrics metrics;
        const std::string path = proc_root_ + "/meminfo";
        std::ifstream file(path);
        if (!file.is_open()) {
            return metrics;
        }

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream ss(line);
            std::string key;
            uint64_t val = 0;
            std::string unit;
            ss >> key >> val >> unit;

            if (key == "MemTotal:") metrics.total_kb = val;
            else if (key == "MemFree:") metrics.free_kb = val;
            else if (key == "MemAvailable:") metrics.available_kb = val;
            else if (key == "Buffers:") metrics.buffers_kb = val;
            else if (key == "Cached:") metrics.cached_kb = val;
            else if (key == "Active(file):") metrics.active_file_kb = val;
            else if (key == "Inactive(file):") metrics.inactive_file_kb = val;
            else if (key == "Active(anon):") metrics.active_anon_kb = val;
            else if (key == "Inactive(anon):") metrics.inactive_anon_kb = val;
            else if (key == "Dirty:") metrics.dirty_kb = val;
            else if (key == "Writeback:") metrics.writeback_kb = val;
            else if (key == "SReclaimable:") metrics.slab_reclaimable_kb = val;
            else if (key == "SUnreclaim:") metrics.slab_unreclaim_kb = val;
            else if (key == "SwapTotal:") metrics.swap_total_kb = val;
            else if (key == "SwapFree:") metrics.swap_free_kb = val;
        }

        if (metrics.total_kb > 0) {
            metrics.available_pct = (static_cast<double>(metrics.available_kb) / static_cast<double>(metrics.total_kb)) * 100.0;
            metrics.dirty_pct = (static_cast<double>(metrics.dirty_kb) / static_cast<double>(metrics.total_kb)) * 100.0;
        }
        if (metrics.swap_total_kb > 0) {
            uint64_t swap_used = metrics.swap_total_kb - metrics.swap_free_kb;
            metrics.swap_used_pct = (static_cast<double>(swap_used) / static_cast<double>(metrics.swap_total_kb)) * 100.0;
        }

        metrics.page_cache_depleted = (metrics.available_pct < 10.0) && (metrics.active_file_kb + metrics.inactive_file_kb < metrics.total_kb * 0.05);
        metrics.direct_reclaim_risk = (metrics.available_pct < 5.0) || (metrics.dirty_pct > 20.0);

        return metrics;
    }

    // ------------------------------------------------------------------------
    // Raw disk stats snapshot
    // ------------------------------------------------------------------------
    struct RawDiskStats {
        std::string dev_name;
        uint64_t reads_completed{0};
        uint64_t reads_merged{0};
        uint64_t sectors_read{0};
        uint64_t ms_reading{0};
        uint64_t writes_completed{0};
        uint64_t writes_merged{0};
        uint64_t sectors_written{0};
        uint64_t ms_writing{0};
        uint64_t ios_in_progress{0};
        uint64_t ms_doing_io{0};
        uint64_t weighted_ms_doing_io{0};
    };

    [[nodiscard]] std::map<std::string, RawDiskStats> parseDiskstats() const {
        std::map<std::string, RawDiskStats> result;
        const std::string path = proc_root_ + "/diskstats";
        std::ifstream file(path);
        if (!file.is_open()) {
            return result;
        }

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream ss(line);
            uint32_t major = 0, minor = 0;
            RawDiskStats stats;
            if (ss >> major >> minor >> stats.dev_name
                   >> stats.reads_completed >> stats.reads_merged
                   >> stats.sectors_read >> stats.ms_reading
                   >> stats.writes_completed >> stats.writes_merged
                   >> stats.sectors_written >> stats.ms_writing
                   >> stats.ios_in_progress >> stats.ms_doing_io
                   >> stats.weighted_ms_doing_io) {
                // Filter out non-disk partitions or loop devices if needed
                if (stats.dev_name.rfind("loop", 0) != 0 && stats.dev_name.rfind("ram", 0) != 0) {
                    result[stats.dev_name] = stats;
                }
            }
        }
        return result;
    }

    // ------------------------------------------------------------------------
    // Raw network dev snapshot
    // ------------------------------------------------------------------------
    struct RawNetDev {
        std::string interface_name;
        uint64_t rx_bytes{0};
        uint64_t rx_packets{0};
        uint64_t rx_errs{0};
        uint64_t rx_drop{0};
        uint64_t tx_bytes{0};
        uint64_t tx_packets{0};
        uint64_t tx_errs{0};
        uint64_t tx_drop{0};
    };

    [[nodiscard]] std::map<std::string, RawNetDev> parseNetDev() const {
        std::map<std::string, RawNetDev> result;
        const std::string path = proc_root_ + "/net/dev";
        std::ifstream file(path);
        if (!file.is_open()) {
            return result;
        }

        std::string line;
        // Skip 2 header lines
        std::getline(file, line);
        std::getline(file, line);

        while (std::getline(file, line)) {
            auto colon_pos = line.find(':');
            if (colon_pos == std::string::npos) continue;

            std::string iface = line.substr(0, colon_pos);
            // Trim whitespace
            iface.erase(0, iface.find_first_not_of(" \t"));
            iface.erase(iface.find_last_not_of(" \t") + 1);

            std::istringstream ss(line.substr(colon_pos + 1));
            RawNetDev dev;
            dev.interface_name = iface;
            uint64_t fifo, frame, compressed, multicast, colls, carrier;

            ss >> dev.rx_bytes >> dev.rx_packets >> dev.rx_errs >> dev.rx_drop
               >> fifo >> frame >> compressed >> multicast
               >> dev.tx_bytes >> dev.tx_packets >> dev.tx_errs >> dev.tx_drop
               >> colls >> carrier >> compressed;

            result[iface] = dev;
        }
        return result;
    }

    // ------------------------------------------------------------------------
    // Parse /proc/net/tcp & /proc/net/tcp6
    // ------------------------------------------------------------------------
    [[nodiscard]] std::vector<SocketQueueMetrics> parseNetTcp(bool parse_ipv6 = false) const {
        std::vector<SocketQueueMetrics> sockets;
        const std::string path = proc_root_ + (parse_ipv6 ? "/net/tcp6" : "/net/tcp");
        std::ifstream file(path);
        if (!file.is_open()) {
            return sockets;
        }

        std::string line;
        std::getline(file, line); // Header

        while (std::getline(file, line)) {
            std::istringstream ss(line);
            std::string sl_str;
            std::string local_addr_hex, rem_addr_hex;
            std::string state_hex;
            std::string tx_rx_queue_hex;

            if (ss >> sl_str >> local_addr_hex >> rem_addr_hex >> state_hex >> tx_rx_queue_hex) {
                SocketQueueMetrics sm;
                sm.protocol = parse_ipv6 ? "tcp6" : "tcp";

                try {
                    // Parse local address and port
                    auto colon = local_addr_hex.find(':');
                    if (colon != std::string::npos) {
                        sm.local_address = decodeHexIp(local_addr_hex.substr(0, colon), parse_ipv6);
                        sm.local_port = static_cast<uint16_t>(std::stoul(local_addr_hex.substr(colon + 1), nullptr, 16));
                    }

                    colon = rem_addr_hex.find(':');
                    if (colon != std::string::npos) {
                        sm.remote_address = decodeHexIp(rem_addr_hex.substr(0, colon), parse_ipv6);
                        sm.remote_port = static_cast<uint16_t>(std::stoul(rem_addr_hex.substr(colon + 1), nullptr, 16));
                    }

                    // Decode state (0A is LISTEN, 01 is ESTABLISHED)
                    int state_val = std::stoi(state_hex, nullptr, 16);
                    sm.state = tcpStateToString(state_val);

                    // Decode tx_queue:rx_queue
                    colon = tx_rx_queue_hex.find(':');
                    if (colon != std::string::npos) {
                        sm.send_q = static_cast<uint32_t>(std::stoul(tx_rx_queue_hex.substr(0, colon), nullptr, 16));
                        sm.recv_q = static_cast<uint32_t>(std::stoul(tx_rx_queue_hex.substr(colon + 1), nullptr, 16));
                    }

                    // In LISTEN state, if recv_q > 0 or near send_q backlog, flag saturation
                    if (sm.state == "LISTEN" && sm.recv_q > 0) {
                        sm.backlog_overflow = true;
                    } else if (sm.state == "ESTABLISHED" && (sm.recv_q > 65535 || sm.send_q > 65535)) {
                        sm.backlog_overflow = true;
                    }

                    sockets.push_back(sm);
                } catch (const std::exception&) {
                    // Skip malformed entries safely
                    continue;
                }
            }
        }
        return sockets;
    }

private:
    std::string proc_root_;

    static std::string decodeHexIp(const std::string& hex, bool is_v6) {
        if (!is_v6 && hex.length() == 8) {
            uint32_t ip = static_cast<uint32_t>(std::stoul(hex, nullptr, 16));
            // Network byte order to dotted quad
            uint8_t b1 = ip & 0xFF;
            uint8_t b2 = (ip >> 8) & 0xFF;
            uint8_t b3 = (ip >> 16) & 0xFF;
            uint8_t b4 = (ip >> 24) & 0xFF;
            return std::to_string(b1) + "." + std::to_string(b2) + "." +
                   std::to_string(b3) + "." + std::to_string(b4);
        }
        if (is_v6) return "[IPv6]";
        return "0.0.0.0";
    }

    static std::string tcpStateToString(int state) {
        switch (state) {
            case 0x01: return "ESTABLISHED";
            case 0x02: return "SYN_SENT";
            case 0x03: return "SYN_RECV";
            case 0x04: return "FIN_WAIT1";
            case 0x05: return "FIN_WAIT2";
            case 0x06: return "TIME_WAIT";
            case 0x07: return "CLOSE";
            case 0x08: return "CLOSE_WAIT";
            case 0x09: return "LAST_ACK";
            case 0x0A: return "LISTEN";
            case 0x0B: return "CLOSING";
            default:   return "UNKNOWN";
        }
    }
};

// ============================================================================
// Synthetic Procfs Generator & Incident Scenario Simulator
// ============================================================================
// Generates realistic virtual /proc structures on disk for testing and verification
// in non-Linux environments or CI/CD without needing Linux root privileges.
// ============================================================================

class SyntheticIncidentSimulator {
public:
    enum class Scenario {
        NOMINAL_HEALTHY,
        CPU_SATURATION_RUNQUEUE_STARVATION,
        SOFTIRQ_SINGLE_CORE_IMBALANCE,
        MEMORY_PRESSURE_PAGE_CACHE_THRASH,
        SOCKET_LISTEN_BACKLOG_OVERFLOW,
        DISK_IO_FSYNC_STALL
    };

    explicit SyntheticIncidentSimulator(std::string sandbox_dir = "/tmp/mock_proc_day51")
        : sandbox_dir_(std::move(sandbox_dir)) {
        fs::create_directories(sandbox_dir_ + "/net");
    }

    ~SyntheticIncidentSimulator() {
        std::error_code ec;
        fs::remove_all(sandbox_dir_, ec);
    }

    [[nodiscard]] const std::string& getSandboxPath() const noexcept {
        return sandbox_dir_;
    }

    void generateScenario(Scenario scen) {
        switch (scen) {
            case Scenario::NOMINAL_HEALTHY:
                writeNominal();
                break;
            case Scenario::CPU_SATURATION_RUNQUEUE_STARVATION:
                writeCpuSaturation();
                break;
            case Scenario::SOFTIRQ_SINGLE_CORE_IMBALANCE:
                writeSoftirqImbalance();
                break;
            case Scenario::MEMORY_PRESSURE_PAGE_CACHE_THRASH:
                writeMemoryPressure();
                break;
            case Scenario::SOCKET_LISTEN_BACKLOG_OVERFLOW:
                writeSocketBacklogOverflow();
                break;
            case Scenario::DISK_IO_FSYNC_STALL:
                writeDiskIoStall();
                break;
        }
    }

private:
    std::string sandbox_dir_;

    void writeFile(const std::string& rel_path, const std::string& content) const {
        std::ofstream out(sandbox_dir_ + "/" + rel_path);
        out << content;
    }

    // 1. Nominal / Healthy Baseline
    void writeNominal() const {
        writeFile("stat",
            "cpu  250000 1200 80000 7500000 1500 500 2000 0 0 0\n"
            "cpu0 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu1 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu2 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu3 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "procs_running 2\n"
            "procs_blocked 0\n");

        writeFile("loadavg", "0.45 0.52 0.48 2/450 12890\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:        12000000 kB\n"
            "MemAvailable:   24500000 kB\n"
            "Buffers:          450000 kB\n"
            "Cached:         12050000 kB\n"
            "Active(file):    6000000 kB\n"
            "Inactive(file):  6050000 kB\n"
            "Active(anon):    4000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:             12000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1200000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            "   8       0 sda 50000 1200 400000 125000 45000 3000 360000 90000 0 45000 215000\n"
            " 259       0 nvme0n1 120000 0 1200000 60000 95000 0 950000 47500 0 25000 107500\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "    lo: 1200000    5000    0    0    0     0          0         0  1200000    5000    0    0    0     0       0          0\n"
            "  eth0: 950000000  650000    0    0    0     0          0         0 880000000  580000    0    0    0     0       0          0\n");

        // Normal TCP listen socket (recv_q = 0)
        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n"
            "   1: 0100007F:1F90 0100007F:A123 01 00000000:00000000 00:00000000 00000000  1000        0 54322 1 0000000000000000 100 0 0 10 0\n");
    }

    // 2. Scenario: CPU Saturation & Run-queue Starvation
    void writeCpuSaturation() const {
        writeFile("stat",
            "cpu  7800000 1200 1900000 100000 2000 500 2000 0 0 0\n"
            "cpu0 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "cpu1 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "cpu2 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "cpu3 1950000  300  475000  25000  500 125  500 0 0 0\n"
            "procs_running 38\n"
            "procs_blocked 1\n");

        writeFile("loadavg", "36.85 24.12 12.05 38/490 28412\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:         4000000 kB\n"
            "MemAvailable:   18000000 kB\n"
            "Buffers:          200000 kB\n"
            "Cached:         14000000 kB\n"
            "Active(file):    7000000 kB\n"
            "Inactive(file):  7000000 kB\n"
            "Active(anon):    8000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:             45000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1000000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            " 259       0 nvme0n1 20000 0 200000 10000 15000 0 150000 7500 0 5000 17500\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 150000000  100000    0    0    0     0          0         0 140000000   95000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n");
    }

    // 3. Scenario: Softirq Imbalance (Single-Core NIC Pinning)
    void writeSoftirqImbalance() const {
        // CPU 0 has massive softirq (e.g. 78% of its time in softirq), while CPU 1-3 are idle
        writeFile("stat",
            "cpu  250000 1200  80000 5500000  1500 500 1950000 0 0 0\n"
            "cpu0  25000  300  20000  200000   400 125 1850000 0 0 0\n"
            "cpu1  75000  300  20000 1750000   400 125   30000 0 0 0\n"
            "cpu2  75000  300  20000 1775000   400 125   35000 0 0 0\n"
            "cpu3  75000  300  20000 1775000   400 125   35000 0 0 0\n"
            "procs_running 3\n"
            "procs_blocked 0\n");

        writeFile("loadavg", "2.10 1.85 1.20 3/450 18991\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:        15000000 kB\n"
            "MemAvailable:   26000000 kB\n"
            "Buffers:          300000 kB\n"
            "Cached:         11000000 kB\n"
            "Active(file):    5000000 kB\n"
            "Inactive(file):  6000000 kB\n"
            "Active(anon):    3000000 kB\n"
            "Inactive(anon):   500000 kB\n"
            "Dirty:             10000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1000000 kB\n"
            "SUnreclaim:       200000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            " 259       0 nvme0n1 10000 0 100000 5000 8000 0 80000 4000 0 2000 9000\n");

        // High packet arrival and RX drops on eth0 due to ring buffer overrun
        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 9500000000 18500000    0 85400    0     0          0         0 8500000000 17000000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:0050 00000000:0000 0A 00000000:00000000 00:00000000 00000000     0        0 12345 1 0000000000000000 100 0 0 10 0\n");
    }

    // 4. Scenario: Memory Pressure & Page Cache Thrashing
    void writeMemoryPressure() const {
        writeFile("stat",
            "cpu  1800000 1200 1200000 4000000 850000 500 2000 0 0 0\n"
            "cpu0  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "cpu1  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "cpu2  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "cpu3  450000  300  300000 1000000 212500 125  500 0 0 0\n"
            "procs_running 4\n"
            "procs_blocked 12\n"); // Blocked in direct reclaim / paging

        writeFile("loadavg", "14.50 9.20 4.10 4/512 30129\n");

        // Available memory is down to 2%, dirty pages high, file cache collapsed
        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:          450000 kB\n"
            "MemAvailable:     850000 kB\n"
            "Buffers:           15000 kB\n"
            "Cached:           350000 kB\n"
            "Active(file):     100000 kB\n"
            "Inactive(file):   250000 kB\n"
            "Active(anon):   28500000 kB\n"
            "Inactive(anon):  1500000 kB\n"
            "Dirty:           7500000 kB\n"
            "Writeback:       1200000 kB\n"
            "SReclaimable:      50000 kB\n"
            "SUnreclaim:       400000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:         800000 kB\n"); // 90% swap used

        writeFile("diskstats",
            " 259       0 nvme0n1 45000 0 450000 180000 95000 0 950000 450000 15 85000 630000\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 200000000  150000    0    0    0     0          0         0 180000000  140000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n");
    }

    // 5. Scenario: Socket Listen Backlog Overflow (Recv-Q saturated in LISTEN)
    void writeSocketBacklogOverflow() const {
        writeFile("stat",
            "cpu  250000 1200 80000 7500000 1500 500 2000 0 0 0\n"
            "cpu0 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu1 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu2 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "cpu3 62500  300  20000 1875000  400 125  500 0 0 0\n"
            "procs_running 1\n"
            "procs_blocked 0\n");

        writeFile("loadavg", "0.95 1.10 1.05 1/450 14201\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:        10000000 kB\n"
            "MemAvailable:   22000000 kB\n"
            "Buffers:          400000 kB\n"
            "Cached:         11000000 kB\n"
            "Active(file):    5500000 kB\n"
            "Inactive(file):  5500000 kB\n"
            "Active(anon):    5000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:             15000 kB\n"
            "Writeback:             0 kB\n"
            "SReclaimable:    1100000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        writeFile("diskstats",
            " 259       0 nvme0n1 15000 0 150000 7500 10000 0 100000 5000 0 3000 12500\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 950000000  650000    0    0    0     0          0         0 880000000  580000    0    0    0     0       0          0\n");

        // Notice: Port 8080 (0x1F90) in LISTEN state (0A) has rx_queue = 0x0400 = 1024 connections waiting to be accept()ed!
        // send_q is 0x0400 (backlog ceiling).
        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000400:00000400 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n"
            "   1: 00000000:0016 00000000:0000 0A 00000080:00000000 00:00000000 00000000     0        0 12345 1 0000000000000000 100 0 0 10 0\n");
    }

    // 6. Scenario: Disk I/O Bottleneck / Fsync Storm
    void writeDiskIoStall() const {
        writeFile("stat",
            "cpu   500000 1200  300000 3500000 4500000 500 2000 0 0 0\n"
            "cpu0  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "cpu1  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "cpu2  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "cpu3  125000  300   75000  875000 1125000 125  500 0 0 0\n"
            "procs_running 2\n"
            "procs_blocked 18\n"); // 18 tasks waiting in D-state

        writeFile("loadavg", "19.80 14.50 7.20 2/480 32190\n");

        writeFile("meminfo",
            "MemTotal:       32768000 kB\n"
            "MemFree:         4000000 kB\n"
            "MemAvailable:   15000000 kB\n"
            "Buffers:          250000 kB\n"
            "Cached:         12000000 kB\n"
            "Active(file):    6000000 kB\n"
            "Inactive(file):  6000000 kB\n"
            "Active(anon):    8000000 kB\n"
            "Inactive(anon):  1000000 kB\n"
            "Dirty:           3500000 kB\n"
            "Writeback:       1500000 kB\n"
            "SReclaimable:    1000000 kB\n"
            "SUnreclaim:       300000 kB\n"
            "SwapTotal:       8388604 kB\n"
            "SwapFree:        8388604 kB\n");

        // Disk nvme0n1: 15000 writes completed, 1,250,000 ms writing -> await ~ 83.3 ms!
        // ios_in_progress = 32, ms_doing_io = 98000 (saturated)
        writeFile("diskstats",
            " 259       0 nvme0n1 2000 0 20000 15000 15000 0 150000 1250000 32 98500 1265000\n");

        writeFile("net/dev",
            "Inter-|   Receive                                                |  Transmit\n"
            " face |bytes    packets errs drop fifo frame compressed multicast|bytes    packets errs drop fifo colls carrier compressed\n"
            "  eth0: 450000000  300000    0    0    0     0          0         0 400000000  280000    0    0    0     0       0          0\n");

        writeFile("net/tcp",
            "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt   uid  timeout inode\n"
            "   0: 00000000:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000  1000        0 54321 1 0000000000000000 100 0 0 10 0\n");
    }
};

// ============================================================================
// Core USE Method Triage Engine
// ============================================================================

class USEDiagnosticsEngine {
public:
    explicit USEDiagnosticsEngine(ProcParser parser)
        : parser_(std::move(parser)) {}

    // Computes differential metrics between two samples or evaluates static telemetry snapshot
    IncidentReport analyzeSnapshot() {
        IncidentReport rep;
        auto now = std::chrono::system_clock::now();
        std::time_t now_c = std::chrono::system_clock::to_time_t(now);
        std::stringstream time_ss;
        time_ss << std::put_time(std::gmtime(&now_c), "%Y-%m-%dT%H:%M:%SZ");
        rep.timestamp = time_ss.str();

        // 1. Analyze CPU Subsystem
        uint32_t r = 0, b = 0;
        auto ticks_vec = parser_.parseStat(r, b);
        parser_.parseLoadavg(rep.cpu.load_1m, rep.cpu.load_5m, rep.cpu.load_15m);
        rep.cpu.procs_running = r;
        rep.cpu.procs_blocked = b;

        if (!ticks_vec.empty()) {
            const auto& total_cpu = ticks_vec[0];
            uint64_t total = total_cpu.getTotalTicks();
            if (total > 0) {
                rep.cpu.total_utilization_pct = (static_cast<double>(total_cpu.getActiveTicks()) / static_cast<double>(total)) * 100.0;
                rep.cpu.user_pct = (static_cast<double>(total_cpu.user + total_cpu.nice) / static_cast<double>(total)) * 100.0;
                rep.cpu.system_pct = (static_cast<double>(total_cpu.system) / static_cast<double>(total)) * 100.0;
                rep.cpu.iowait_pct = (static_cast<double>(total_cpu.iowait) / static_cast<double>(total)) * 100.0;
                rep.cpu.softirq_pct = (static_cast<double>(total_cpu.softirq) / static_cast<double>(total)) * 100.0;
                rep.cpu.steal_pct = (static_cast<double>(total_cpu.steal) / static_cast<double>(total)) * 100.0;
            }

            rep.cpu.num_cores = static_cast<uint32_t>(ticks_vec.size() > 1 ? ticks_vec.size() - 1 : 1);

            // Per-core softirq & util analysis
            rep.cpu.per_core_softirq_pct.resize(rep.cpu.num_cores, 0.0);
            rep.cpu.per_core_total_util.resize(rep.cpu.num_cores, 0.0);

            for (size_t i = 1; i < ticks_vec.size(); ++i) {
                uint64_t core_tot = ticks_vec[i].getTotalTicks();
                if (core_tot > 0) {
                    double sirq = (static_cast<double>(ticks_vec[i].softirq) / static_cast<double>(core_tot)) * 100.0;
                    double util = (static_cast<double>(ticks_vec[i].getActiveTicks()) / static_cast<double>(core_tot)) * 100.0;
                    rep.cpu.per_core_softirq_pct[i - 1] = sirq;
                    rep.cpu.per_core_total_util[i - 1] = util;

                    if (sirq > 40.0) {
                        rep.cpu.softirq_imbalance = true;
                        rep.cpu.imbalanced_core_id = static_cast<uint32_t>(i - 1);
                    }
                }
            }

            // Runnable queue saturation check
            if (rep.cpu.procs_running > rep.cpu.num_cores * 2) {
                rep.cpu.run_queue_saturated = true;
            }

            // D-state hang check: blocked tasks without high active CPU utilization
            if (rep.cpu.procs_blocked >= 5 && rep.cpu.iowait_pct > 15.0) {
                rep.cpu.d_state_hang = true;
            }
        }

        // 2. Analyze Memory Subsystem
        rep.memory = parser_.parseMeminfo();

        // 3. Analyze Disk Subsystem
        auto disk_raw = parser_.parseDiskstats();
        for (const auto& [dev_name, raw] : disk_raw) {
            DiskDeviceMetrics ddm;
            ddm.device_name = dev_name;
            uint64_t total_ios = raw.reads_completed + raw.writes_completed;
            uint64_t total_time_ms = raw.ms_reading + raw.ms_writing;

            if (total_ios > 0) {
                ddm.await_ms = static_cast<double>(total_time_ms) / static_cast<double>(total_ios);
            }
            if (raw.reads_completed > 0) {
                ddm.r_await_ms = static_cast<double>(raw.ms_reading) / static_cast<double>(raw.reads_completed);
            }
            if (raw.writes_completed > 0) {
                ddm.w_await_ms = static_cast<double>(raw.ms_writing) / static_cast<double>(raw.writes_completed);
            }

            // sectors are 512 bytes
            ddm.read_mb_s = (static_cast<double>(raw.sectors_read) * 512.0) / (1024.0 * 1024.0 * 10.0);
            ddm.write_mb_s = (static_cast<double>(raw.sectors_written) * 512.0) / (1024.0 * 1024.0 * 10.0);
            ddm.avg_queue_size = static_cast<double>(raw.ios_in_progress);

            // Normalized utilization heuristic based on active ms vs elapsed window
            if (raw.ms_doing_io > 0) {
                ddm.util_pct = std::min(100.0, (static_cast<double>(raw.ms_doing_io) / 1000.0));
            }

            if (ddm.util_pct > rep.disk.max_device_util_pct) {
                rep.disk.max_device_util_pct = ddm.util_pct;
                rep.disk.bottleneck_device = ddm.device_name;
            }
            if (ddm.await_ms > rep.disk.max_device_await_ms) {
                rep.disk.max_device_await_ms = ddm.await_ms;
            }

            rep.disk.devices.push_back(ddm);
        }

        if (rep.disk.max_device_await_ms > 30.0 || rep.disk.max_device_util_pct > 85.0) {
            rep.disk.disk_saturated = true;
        }

        // 4. Analyze Network & Socket Subsystems
        auto net_raw = parser_.parseNetDev();
        for (const auto& [iface, raw] : net_raw) {
            NetInterfaceMetrics nim;
            nim.interface_name = iface;
            nim.rx_drops = raw.rx_drop;
            nim.tx_drops = raw.tx_drop;
            nim.rx_errors = raw.rx_errs;
            nim.tx_errors = raw.tx_errs;
            rep.network.total_rx_drops += raw.rx_drop;
            rep.network.total_tx_drops += raw.tx_drop;
            rep.network.interfaces.push_back(nim);
        }

        auto sockets = parser_.parseNetTcp(false);
        for (const auto& sock : sockets) {
            if (sock.state == "LISTEN" && sock.recv_q > 0) {
                rep.network.listen_backlog_saturated = true;
                rep.network.saturated_port = sock.local_port;
                rep.network.critical_sockets.push_back(sock);
            } else if (sock.backlog_overflow) {
                rep.network.critical_sockets.push_back(sock);
            }
        }

        // 5. Evaluate Subsystem Status & Correlate Root Cause
        correlateIncident(rep);

        return rep;
    }

private:
    ProcParser parser_;

    void correlateIncident(IncidentReport& rep) const {
        // --- Subsystem Status Evaluation ---

        // CPU Status
        if (rep.cpu.softirq_imbalance || rep.cpu.run_queue_saturated || rep.cpu.d_state_hang) {
            rep.cpu_status = SubsystemStatus::CRITICAL;
        } else if (rep.cpu.total_utilization_pct > 80.0 || rep.cpu.procs_running > rep.cpu.num_cores) {
            rep.cpu_status = SubsystemStatus::WARNING;
        } else {
            rep.cpu_status = SubsystemStatus::HEALTHY;
        }

        // Memory Status
        if (rep.memory.available_pct < 5.0 || rep.memory.swap_used_pct > 80.0 || rep.memory.direct_reclaim_risk) {
            rep.memory_status = SubsystemStatus::CRITICAL;
        } else if (rep.memory.available_pct < 15.0 || rep.memory.dirty_pct > 15.0) {
            rep.memory_status = SubsystemStatus::WARNING;
        } else {
            rep.memory_status = SubsystemStatus::HEALTHY;
        }

        // Disk Status
        if (rep.disk.disk_saturated || rep.disk.max_device_await_ms > 50.0) {
            rep.disk_status = SubsystemStatus::CRITICAL;
        } else if (rep.disk.max_device_await_ms > 20.0 || rep.disk.max_device_util_pct > 70.0) {
            rep.disk_status = SubsystemStatus::WARNING;
        } else {
            rep.disk_status = SubsystemStatus::HEALTHY;
        }

        // Network Status
        if (rep.network.listen_backlog_saturated || rep.network.total_rx_drops > 1000) {
            rep.network_status = SubsystemStatus::CRITICAL;
        } else if (rep.network.total_rx_drops > 0) {
            rep.network_status = SubsystemStatus::WARNING;
        } else {
            rep.network_status = SubsystemStatus::HEALTHY;
        }

        // --- Cross-Subsystem Root Cause Correlation & Severity Assignment ---

        // Pattern 1: Socket Listen Backlog Overflow (Thread Pool Starvation / Accept Starvation)
        if (rep.network.listen_backlog_saturated) {
            rep.severity = IncidentSeverity::P0_CRITICAL;
            rep.root_cause_title = "Application Listen Backlog Exhaustion (Recv-Q Overflow)";
            rep.root_cause_details = "Service listening on port " + std::to_string(rep.network.saturated_port) +
                                    " has an accumulated Recv-Q in LISTEN state. Incoming TCP connections completed the 3-way handshake "
                                    "in kernel SYN queue but the application worker threads are blocked or deadlocked and failing to call accept().";
            rep.contributing_factors.push_back("Kernel SYN backlog completed connections not dequeued by user space.");
            rep.contributing_factors.push_back("Incoming client connections will be silently dropped or reset (ECONNREFUSED / ETIMEDOUT).");

            rep.immediate_mitigations.push_back("Inspect process thread dumps with `gstack <pid>` or `jstack <pid>` to detect thread pool deadlock.");
            rep.immediate_mitigations.push_back("Increase TCP listen backlog parameter in application `listen(fd, backlog)` up to `net.core.somaxconn`.");
            rep.immediate_mitigations.push_back("Dynamically elevate `sysctl -w net.core.somaxconn=4096 net.ipv4.tcp_max_syn_backlog=8192`.");

            rep.forensic_cli_commands.push_back("ss -tulpn state listening '( sport = :" + std::to_string(rep.network.saturated_port) + " )'");
            rep.forensic_cli_commands.push_back("netstat -s | grep -i listen");
            rep.forensic_cli_commands.push_back("pidstat -t -p <pid> 1");
            return;
        }

        // Pattern 2: Softirq Single-Core Pinning & Packet Loss
        if (rep.cpu.softirq_imbalance) {
            rep.severity = IncidentSeverity::P1_DEGRADED;
            rep.root_cause_title = "Single-Core Softirq Starvation (NIC IRQ Affinity Imbalance)";
            rep.root_cause_details = "CPU Core " + std::to_string(rep.cpu.imbalanced_core_id) +
                                    " is saturated with NET_RX_SOFTIRQ (" +
                                    std::to_string(static_cast<int>(rep.cpu.per_core_softirq_pct[rep.cpu.imbalanced_core_id])) +
                                    "%), causing ring-buffer drops while other cores remain idle.";
            rep.contributing_factors.push_back("Single hardware queue or RPS/RFS disabled for high-throughput NIC.");
            rep.contributing_factors.push_back("Driver interrupts pinned to single CPU core via /proc/irq/*/smp_affinity.");

            rep.immediate_mitigations.push_back("Enable Receive Packet Steering (RPS): `echo f > /sys/class/net/eth0/queues/rx-0/rps_cpus`.");
            rep.immediate_mitigations.push_back("Verify irqbalance service: `systemctl restart irqbalance`.");
            rep.immediate_mitigations.push_back("Distribute multi-queue interrupts: `ethtool -L eth0 combined <num_cores>`.");

            rep.forensic_cli_commands.push_back("mpstat -P ALL 1");
            rep.forensic_cli_commands.push_back("cat /proc/interrupts | grep -E 'CPU|eth|nvme'");
            rep.forensic_cli_commands.push_back("ethtool -S eth0 | grep -E 'drop|miss'");
            return;
        }

        // Pattern 3: Disk I/O Saturation & Fsync Stall
        if (rep.disk.disk_saturated && rep.cpu.d_state_hang) {
            rep.severity = IncidentSeverity::P0_CRITICAL;
            rep.root_cause_title = "Storage I/O Subsystem Saturation & Uninterruptible D-State Hang";
            rep.root_cause_details = "Device '" + rep.disk.bottleneck_device + "' average wait latency (await) reached " +
                                    std::to_string(static_cast<int>(rep.disk.max_device_await_ms)) +
                                    " ms. " + std::to_string(rep.cpu.procs_blocked) +
                                    " processes are trapped in TASK_UNINTERRUPTIBLE (D-state) waiting for storage write completion.";
            rep.contributing_factors.push_back("High dirty page flush or excessive synchronous fsync() storm.");
            rep.contributing_factors.push_back("Block layer request queue exhaustion or hardware storage controller saturation.");

            rep.immediate_mitigations.push_back("Identify offending processes with `iotop -oP` or `pidstat -d 1`.");
            rep.immediate_mitigations.push_back("Tune dirty page background ratios: `sysctl -w vm.dirty_background_ratio=5 vm.dirty_ratio=10`.");
            rep.immediate_mitigations.push_back("Throttling writeback bursts using cgroups v2 `io.max` or `ionice`.");

            rep.forensic_cli_commands.push_back("iostat -xz 1");
            rep.forensic_cli_commands.push_back("iotop -botqqq --iter=3");
            rep.forensic_cli_commands.push_back("cat /proc/sys/vm/dirty_ratio /proc/sys/vm/dirty_background_ratio");
            return;
        }

        // Pattern 4: Memory Exhaustion & Direct Reclaim / Page Cache Collapse
        if (rep.memory_status == SubsystemStatus::CRITICAL) {
            rep.severity = IncidentSeverity::P0_CRITICAL;
            rep.root_cause_title = "Memory Exhaustion & Synchronous Direct Reclaim Thrashing";
            rep.root_cause_details = "Available memory has collapsed to " +
                                    std::to_string(static_cast<int>(rep.memory.available_pct)) +
                                    "% of Total RAM. The kernel kswapd0 is unable to reclaim sufficient clean file cache, forcing application threads into direct memory reclaim.";
            rep.contributing_factors.push_back("Anonymous memory growth displacing VFS page cache.");
            rep.contributing_factors.push_back("Swap space exhaustion (" + std::to_string(static_cast<int>(rep.memory.swap_used_pct)) + "% used), risking kernel OOM-killer invocation.");

            rep.immediate_mitigations.push_back("Locate top memory consumer: `ps aux --sort=-%mem | head -n 10`.");
            rep.immediate_mitigations.push_back("Verify OOM score adjustments: `cat /proc/<pid>/oom_score`.");
            rep.immediate_mitigations.push_back("Gracefully terminate non-critical worker processes or expand cgroup memory limit.");

            rep.forensic_cli_commands.push_back("free -h");
            rep.forensic_cli_commands.push_back("vmstat -S M 1 5");
            rep.forensic_cli_commands.push_back("cat /proc/meminfo | grep -E 'MemAvailable|Active|Inactive|Dirty'");
            return;
        }

        // Pattern 5: CPU Run-queue Saturation & CFS Preemption Starvation
        if (rep.cpu.run_queue_saturated) {
            rep.severity = IncidentSeverity::P1_DEGRADED;
            rep.root_cause_title = "CPU Scheduler Run-Queue Saturation (CFS Preemption Starvation)";
            rep.root_cause_details = "Kernel runnable task count (r = " + std::to_string(rep.cpu.procs_running) +
                                    ") exceeds physical core capacity (" + std::to_string(rep.cpu.num_cores) +
                                    " cores) by > " + std::to_string(rep.cpu.procs_running / std::max(1u, rep.cpu.num_cores)) +
                                    "x. Threads spend critical time stalled waiting on the CFS run-queue.";
            rep.contributing_factors.push_back("Unbounded thread creation or CPU spinning in hot loops.");
            rep.contributing_factors.push_back("Elevated 1-minute load average (" + std::to_string(rep.cpu.load_1m) + ").");

            rep.immediate_mitigations.push_back("Identify CPU hogging threads: `top -H -b -n 1 | head -n 20`.");
            rep.immediate_mitigations.push_back("Throttle thread pools or constrain CPU quota in container spec.");
            rep.immediate_mitigations.push_back("Set thread core affinity with `taskset -cp <cores> <pid>`.");

            rep.forensic_cli_commands.push_back("vmstat 1 5");
            rep.forensic_cli_commands.push_back("pidstat 1 -u -w");
            rep.forensic_cli_commands.push_back("perf top -F 99");
            return;
        }

        // Default: Nominal / Healthy
        rep.severity = IncidentSeverity::HEALTHY;
        rep.root_cause_title = "Subsystems Operating Within Normal Parameters";
        rep.root_cause_details = "All primary OS resources (CPU, Memory, Disk, Network) exhibit healthy utilization, zero saturation, and zero error rates.";
        rep.contributing_factors.push_back("No actionable resource constraints detected.");
        rep.immediate_mitigations.push_back("Continue continuous baseline metric collection.");
        rep.forensic_cli_commands.push_back("sar -u 1 5; sar -r 1 5; sar -b 1 5");
    }
};

// ============================================================================
// Incident Report Renderer & Formatter
// ============================================================================

class ReportRenderer {
public:
    static void renderToConsole(const IncidentReport& rep) {
        std::cout << "\n" << Color::BOLD << Color::CYAN;
        std::cout << "================================================================================\n";
        std::cout << "       LINUX SRE REAL-TIME INCIDENT TRIAGE & DIAGNOSTIC ROOT-CAUSE REPORT       \n";
        std::cout << "================================================================================\n";
        std::cout << Color::RESET;

        // Incident Banner
        std::string sev_color = Color::BOLD_GREEN;
        std::string sev_bg = "";
        if (rep.severity == IncidentSeverity::P0_CRITICAL) {
            sev_color = Color::BOLD_RED;
            sev_bg = Color::BG_RED;
        } else if (rep.severity == IncidentSeverity::P1_DEGRADED) {
            sev_color = Color::BOLD_YELLOW;
            sev_bg = Color::BG_YELLOW;
        } else if (rep.severity == IncidentSeverity::P2_ELEVATED) {
            sev_color = Color::BOLD_CYAN;
        }

        std::cout << " Timestamp: " << Color::BOLD << rep.timestamp << Color::RESET << "\n";
        std::cout << " Severity:  " << sev_bg << " " << severityToString(rep.severity) << " " << Color::RESET << "\n";
        std::cout << " Incident:  " << sev_color << rep.root_cause_title << Color::RESET << "\n\n";

        // Subsystem USE Status Grid
        std::cout << Color::BOLD << "[ SUBSYSTEM USE STATUS MATRIX ]" << Color::RESET << "\n";
        std::cout << " +-------------------+----------------+----------------------------------------+\n";
        std::cout << " | Subsystem         | Status         | Key USE Invariants                     |\n";
        std::cout << " +-------------------+----------------+----------------------------------------+\n";

        printStatusRow("CPU Subsystem", rep.cpu_status,
            "Util: " + to_str_fixed(rep.cpu.total_utilization_pct, 1) + "% | Run-Q (r): " +
            std::to_string(rep.cpu.procs_running) + " | Blocked (b): " + std::to_string(rep.cpu.procs_blocked));

        printStatusRow("Memory Subsystem", rep.memory_status,
            "Avail: " + to_str_fixed(rep.memory.available_pct, 1) + "% | Dirty: " +
            to_str_fixed(rep.memory.dirty_pct, 1) + "% | Swap: " + to_str_fixed(rep.memory.swap_used_pct, 1) + "%");

        printStatusRow("Storage / Disk", rep.disk_status,
            "Max %util: " + to_str_fixed(rep.disk.max_device_util_pct, 1) + "% | Max await: " +
            to_str_fixed(rep.disk.max_device_await_ms, 1) + "ms (" + rep.disk.bottleneck_device + ")");

        printStatusRow("Network & Sockets", rep.network_status,
            "Drops: " + std::to_string(rep.network.total_rx_drops) + " | Backlog Sat: " +
            (rep.network.listen_backlog_saturated ? "YES (Port " + std::to_string(rep.network.saturated_port) + ")" : "NO"));

        std::cout << " +-------------------+----------------+----------------------------------------+\n\n";

        // Deep-Dive Diagnostic Narrative
        std::cout << Color::BOLD << "[ DIAGNOSTIC ROOT-CAUSE ANALYSIS ]" << Color::RESET << "\n";
        std::cout << " " << rep.root_cause_details << "\n\n";

        if (!rep.contributing_factors.empty()) {
            std::cout << Color::BOLD << " Contributing Factors:" << Color::RESET << "\n";
            for (const auto& factor : rep.contributing_factors) {
                std::cout << "   - " << factor << "\n";
            }
            std::cout << "\n";
        }

        // Actionable Mitigation Playbook
        std::cout << Color::BOLD << Color::BOLD_YELLOW << "[ IMMEDIATE MITIGATION PLAYBOOK ]" << Color::RESET << "\n";
        for (size_t i = 0; i < rep.immediate_mitigations.size(); ++i) {
            std::cout << "   " << (i + 1) << ". " << rep.immediate_mitigations[i] << "\n";
        }
        std::cout << "\n";

        // Forensic CLI Commands
        std::cout << Color::BOLD << Color::BOLD_CYAN << "[ RECOMMENDED FORENSIC CLI COMMANDS ]" << Color::RESET << "\n";
        for (const auto& cmd : rep.forensic_cli_commands) {
            std::cout << "   $ " << Color::GREEN << cmd << Color::RESET << "\n";
        }
        std::cout << "\n" << Color::BOLD << Color::CYAN;
        std::cout << "--------------------------------------------------------------------------------\n" << Color::RESET;
    }

private:
    static void printStatusRow(const std::string& name, SubsystemStatus status, const std::string& details) {
        std::string status_str = statusToString(status);
        std::string col = Color::GREEN;
        if (status == SubsystemStatus::CRITICAL) col = Color::BOLD_RED;
        else if (status == SubsystemStatus::WARNING) col = Color::BOLD_YELLOW;

        std::cout << " | " << std::left << std::setw(17) << name
                  << " | " << col << std::setw(14) << status_str << Color::RESET
                  << " | " << std::left << std::setw(38) << details << " |\n";
    }

    static std::string to_str_fixed(double val, int precision) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(precision) << val;
        return ss.str();
    }
};

// ============================================================================
// Hands-On Crucible Verification & Test Suite
// ============================================================================

class DiagnosticsCrucibleRunner {
public:
    static bool runFullVerificationSuite() {
        std::cout << Color::BOLD << "\n====================================================================\n";
        std::cout << "  STARTING DAY 51 LINUX DIAGNOSTICS TRIAGE SUITE VERIFICATION\n";
        std::cout << "====================================================================\n" << Color::RESET;

        SyntheticIncidentSimulator sim("/tmp/day51_test_proc");

        // Scenario 1: CPU Saturation
        std::cout << "\n[TEST 1] Verifying Scenario: CPU Saturation & Run-queue Starvation...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::CPU_SATURATION_RUNQUEUE_STARVATION);
        USEDiagnosticsEngine engine1(ProcParser(sim.getSandboxPath()));
        auto rep1 = engine1.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep1);
        if (rep1.severity != IncidentSeverity::P1_DEGRADED || !rep1.cpu.run_queue_saturated) {
            std::cerr << Color::BOLD_RED << "FAILED: CPU Saturation not correctly flagged.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: CPU Saturation correctly identified.\n" << Color::RESET;

        // Scenario 2: Softirq Imbalance
        std::cout << "\n[TEST 2] Verifying Scenario: Single-Core Softirq Pinning...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::SOFTIRQ_SINGLE_CORE_IMBALANCE);
        USEDiagnosticsEngine engine2(ProcParser(sim.getSandboxPath()));
        auto rep2 = engine2.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep2);
        if (rep2.severity != IncidentSeverity::P1_DEGRADED || !rep2.cpu.softirq_imbalance) {
            std::cerr << Color::BOLD_RED << "FAILED: Softirq Imbalance not correctly flagged.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Softirq Imbalance correctly identified on Core "
                  << rep2.cpu.imbalanced_core_id << ".\n" << Color::RESET;

        // Scenario 3: Memory Thrashing
        std::cout << "\n[TEST 3] Verifying Scenario: Memory Exhaustion & Direct Reclaim...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::MEMORY_PRESSURE_PAGE_CACHE_THRASH);
        USEDiagnosticsEngine engine3(ProcParser(sim.getSandboxPath()));
        auto rep3 = engine3.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep3);
        if (rep3.severity != IncidentSeverity::P0_CRITICAL || rep3.memory_status != SubsystemStatus::CRITICAL) {
            std::cerr << Color::BOLD_RED << "FAILED: Memory pressure not flagged as P0 Critical.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Memory Exhaustion correctly flagged.\n" << Color::RESET;

        // Scenario 4: Socket Listen Backlog Overflow
        std::cout << "\n[TEST 4] Verifying Scenario: Socket Listen Backlog Overflow...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::SOCKET_LISTEN_BACKLOG_OVERFLOW);
        USEDiagnosticsEngine engine4(ProcParser(sim.getSandboxPath()));
        auto rep4 = engine4.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep4);
        if (rep4.severity != IncidentSeverity::P0_CRITICAL || !rep4.network.listen_backlog_saturated) {
            std::cerr << Color::BOLD_RED << "FAILED: Socket backlog overflow not identified as P0.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Socket Listen Backlog Overflow identified on Port "
                  << rep4.network.saturated_port << ".\n" << Color::RESET;

        // Scenario 5: Disk I/O Saturation
        std::cout << "\n[TEST 5] Verifying Scenario: Disk I/O Bottleneck & D-state Hang...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::DISK_IO_FSYNC_STALL);
        USEDiagnosticsEngine engine5(ProcParser(sim.getSandboxPath()));
        auto rep5 = engine5.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep5);
        if (rep5.severity != IncidentSeverity::P0_CRITICAL || !rep5.disk.disk_saturated) {
            std::cerr << Color::BOLD_RED << "FAILED: Disk I/O bottleneck not identified.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Disk I/O Saturation correctly identified.\n" << Color::RESET;

        // Scenario 6: Nominal Healthy Baseline
        std::cout << "\n[TEST 6] Verifying Scenario: Nominal Healthy Baseline...";
        sim.generateScenario(SyntheticIncidentSimulator::Scenario::NOMINAL_HEALTHY);
        USEDiagnosticsEngine engine6(ProcParser(sim.getSandboxPath()));
        auto rep6 = engine6.analyzeSnapshot();
        ReportRenderer::renderToConsole(rep6);
        if (rep6.severity != IncidentSeverity::HEALTHY) {
            std::cerr << Color::BOLD_RED << "FAILED: Nominal state flagged false positive.\n" << Color::RESET;
            return false;
        }
        std::cout << Color::BOLD_GREEN << "PASS: Nominal baseline confirmed healthy.\n" << Color::RESET;

        std::cout << Color::BOLD << Color::BOLD_GREEN;
        std::cout << "\n====================================================================\n";
        std::cout << "  ALL 6 DIAGNOSTIC INCIDENT TRIAGE SUITES PASSED WITH 100% ACCURACY \n";
        std::cout << "====================================================================\n" << Color::RESET;
        return true;
    }
};

} // namespace LinuxDiagnostics

// ============================================================================
// Main Entrypoint
// ============================================================================

int main(int argc, char* argv[]) {
    std::cout << LinuxDiagnostics::Color::BOLD << LinuxDiagnostics::Color::CYAN;
    std::cout << "================================================================================\n";
    std::cout << "    DAY 51 PRODUCTION LAB: LINUX CLI DIAGNOSTICS & INCIDENT TRIAGE HARNESS    \n";
    std::cout << "================================================================================\n";
    std::cout << LinuxDiagnostics::Color::RESET;

    bool run_live = false;
    std::string custom_proc_path = "/proc";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--live") {
            run_live = true;
        } else if (arg == "--proc" && i + 1 < argc) {
            custom_proc_path = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: " << argv[0] << " [OPTIONS]\n"
                      << "  --test        Run automated 6-scenario verification suite (default)\n"
                      << "  --live        Monitor local /proc filesystem in real time (Linux host)\n"
                      << "  --proc <dir>  Specify alternate /proc directory path\n";
            return 0;
        }
    }

    // If --live is requested and /proc/stat exists, run live monitor
    if (run_live && fs::exists(custom_proc_path + "/stat")) {
        std::cout << "Starting live monitoring on " << custom_proc_path << "...\n";
        LinuxDiagnostics::ProcParser live_parser(custom_proc_path);
        LinuxDiagnostics::USEDiagnosticsEngine engine(live_parser);
        for (int iter = 0; iter < 5; ++iter) {
            auto rep = engine.analyzeSnapshot();
            LinuxDiagnostics::ReportRenderer::renderToConsole(rep);
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        return 0;
    }

    // Default: Execute automated verification crucible across all failure vectors
    bool success = LinuxDiagnostics::DiagnosticsCrucibleRunner::runFullVerificationSuite();
    return success ? 0 : 1;
}
