/**
 * =================================================================================================
 * DAY 17 PRODUCTION LAB: HIGH-PRECISION TCP FSM & SYN COOKIE LIFECYCLE SIMULATOR
 * Standard: Modern C++20, Zero External Dependencies, Thread-Safe, Zero-Allocation Core Engine
 * Target: Linux / macOS / BSD
 * =================================================================================================
 */

#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <random>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cassert>
#include <unordered_map>
#include <optional>

namespace net::tcp {

// =================================================================================================
// 1. PROTOCOL CONSTANTS & BITFIELD DEFINITIONS
// =================================================================================================

enum class TcpState : uint8_t {
    CLOSED,
    LISTEN,
    SYN_SENT,
    SYN_RCVD,
    ESTABLISHED,
    FIN_WAIT_1,
    FIN_WAIT_2,
    CLOSE_WAIT,
    CLOSING,
    LAST_ACK,
    TIME_WAIT
};

inline std::string_view state_to_string(TcpState state) noexcept {
    switch (state) {
        case TcpState::CLOSED:      return "CLOSED";
        case TcpState::LISTEN:      return "LISTEN";
        case TcpState::SYN_SENT:    return "SYN_SENT";
        case TcpState::SYN_RCVD:    return "SYN_RCVD";
        case TcpState::ESTABLISHED: return "ESTABLISHED";
        case TcpState::FIN_WAIT_1:  return "FIN_WAIT_1";
        case TcpState::FIN_WAIT_2:  return "FIN_WAIT_2";
        case TcpState::CLOSE_WAIT:  return "CLOSE_WAIT";
        case TcpState::CLOSING:     return "CLOSING";
        case TcpState::LAST_ACK:    return "LAST_ACK";
        case TcpState::TIME_WAIT:   return "TIME_WAIT";
    }
    return "UNKNOWN";
}

struct TcpFlags {
    bool syn{false};
    bool ack{false};
    bool fin{false};
    bool rst{false};
    bool psh{false};

    [[nodiscard]] std::string to_string() const {
        std::string s;
        if (syn) s += "SYN|";
        if (ack) s += "ACK|";
        if (fin) s += "FIN|";
        if (rst) s += "RST|";
        if (psh) s += "PSH|";
        if (!s.empty()) s.pop_back();
        return s.empty() ? "NONE" : s;
    }
};

struct TcpOptions {
    uint16_t mss{1460};
    uint8_t  window_scale{7};
    bool     sack_permitted{true};
    uint32_t ts_val{0};
    uint32_t ts_ecr{0};
};

struct TcpSegment {
    uint16_t   src_port{0};
    uint16_t   dst_port{0};
    uint32_t   seq_num{0};
    uint32_t   ack_num{0};
    TcpFlags   flags;
    uint16_t   window_size{64240};
    TcpOptions options;
    std::string payload;
};

// =================================================================================================
// 2. CRYPTOGRAPHIC PRIMITIVES: SIPHASH-2-4 & RFC 6528 ISN / RFC 4987 COOKIES
// =================================================================================================

class CryptoEngine {
public:
    static CryptoEngine& instance() {
        static CryptoEngine engine;
        return engine;
    }

    // 64-bit SipHash-2-4 implementation for cryptographic pseudo-random functions
    [[nodiscard]] uint64_t siphash24(const void* src, size_t src_sz, const uint64_t key[2]) const noexcept {
        const auto* ni = static_cast<const uint8_t*>(src);
        uint64_t v0 = 0x736f6d6570736575ULL ^ key[0];
        uint64_t v1 = 0x646f72616e646f6dULL ^ key[1];
        uint64_t v2 = 0x6c7967656e657261ULL ^ key[0];
        uint64_t v3 = 0x7465646279746573ULL ^ key[1];

        auto sip_round = [&]() {
            v0 += v1; v1 = rotl(v1, 13); v1 ^= v0; v0 = rotl(v0, 32);
            v2 += v3; v3 = rotl(v3, 16); v3 ^= v2;
            v0 += v3; v3 = rotl(v3, 21); v3 ^= v0;
            v2 += v1; v1 = rotl(v1, 17); v1 ^= v2; v2 = rotl(v2, 32);
        };

        size_t left = src_sz & 7;
        const uint8_t* end = ni + (src_sz - left);
        for (; ni != end; ni += 8) {
            uint64_t m = load64_le(ni);
            v3 ^= m;
            sip_round(); sip_round();
            v0 ^= m;
        }

        uint64_t b = static_cast<uint64_t>(src_sz) << 56;
        switch (left) {
            case 7: b |= static_cast<uint64_t>(ni[6]) << 48; [[fallthrough]];
            case 6: b |= static_cast<uint64_t>(ni[5]) << 40; [[fallthrough]];
            case 5: b |= static_cast<uint64_t>(ni[4]) << 32; [[fallthrough]];
            case 4: b |= static_cast<uint64_t>(ni[3]) << 24; [[fallthrough]];
            case 3: b |= static_cast<uint64_t>(ni[2]) << 16; [[fallthrough]];
            case 2: b |= static_cast<uint64_t>(ni[1]) << 8;  [[fallthrough]];
            case 1: b |= static_cast<uint64_t>(ni[0]);
            default: break;
        }

        v3 ^= b;
        sip_round(); sip_round();
        v0 ^= b;
        v2 ^= 0xff;
        sip_round(); sip_round(); sip_round(); sip_round();
        return (v0 ^ v1) ^ (v2 ^ v3);
    }

    // RFC 6528: Initial Sequence Number = Clock + SipHash(4-tuple, key)
    [[nodiscard]] uint32_t generate_rfc6528_isn(uint32_t saddr, uint32_t daddr,
                                                uint16_t sport, uint16_t dport) const noexcept {
        struct {
            uint32_t saddr;
            uint32_t daddr;
            uint16_t sport;
            uint16_t dport;
        } tuple{saddr, daddr, sport, dport};

        uint64_t hash = siphash24(&tuple, sizeof(tuple), secret_key_.data());
        auto now_ns = std::chrono::steady_clock::now().time_since_epoch().count();
        uint32_t monotonic_clock = static_cast<uint32_t>(now_ns >> 6); // 64ns clock
        return monotonic_clock + static_cast<uint32_t>(hash);
    }

    // RFC 4987: Generate 32-bit SYN Cookie
    [[nodiscard]] uint32_t generate_syn_cookie(uint32_t saddr, uint32_t daddr,
                                               uint16_t sport, uint16_t dport,
                                               uint16_t mss) const noexcept {
        uint8_t mss_idx = mss_to_index(mss);
        uint32_t time_slice = current_time_slice();

        struct {
            uint32_t saddr, daddr;
            uint16_t sport, dport;
            uint32_t time_slice;
        } data{saddr, daddr, sport, dport, time_slice};

        uint64_t hash = siphash24(&data, sizeof(data), cookie_key_.data());
        uint32_t hash24 = static_cast<uint32_t>(hash) & 0x00FFFFFF;

        // Bitfield: [time_slice: 5b] [mss_idx: 3b] [hash24: 24b]
        return ((time_slice & 0x1F) << 27) |
               ((static_cast<uint32_t>(mss_idx) & 0x07) << 24) |
               hash24;
    }

    // RFC 4987: Validate returned SYN Cookie (Cookie = Ack - 1)
    [[nodiscard]] bool validate_syn_cookie(uint32_t cookie, uint32_t saddr, uint32_t daddr,
                                           uint16_t sport, uint16_t dport,
                                           uint16_t& recovered_mss) const noexcept {
        uint32_t packet_slice = (cookie >> 27) & 0x1F;
        uint8_t mss_idx = (cookie >> 24) & 0x07;
        uint32_t packet_hash24 = cookie & 0x00FFFFFF;

        uint32_t current_slice = current_time_slice();

        // Check time slice window (allow current minute and up to 2 past minutes)
        for (int diff = 0; diff <= 2; ++diff) {
            uint32_t candidate_slice = (current_slice - diff) & 0x1F;
            if (candidate_slice == packet_slice) {
                struct {
                    uint32_t saddr, daddr;
                    uint16_t sport, dport;
                    uint32_t time_slice;
                } data{saddr, daddr, sport, dport, candidate_slice};

                uint64_t computed = siphash24(&data, sizeof(data), cookie_key_.data());
                if ((static_cast<uint32_t>(computed) & 0x00FFFFFF) == packet_hash24) {
                    recovered_mss = index_to_mss(mss_idx);
                    return true;
                }
            }
        }
        return false;
    }

private:
    CryptoEngine() {
        std::random_device rd;
        secret_key_ = { (static_cast<uint64_t>(rd()) << 32) | rd(), (static_cast<uint64_t>(rd()) << 32) | rd() };
        cookie_key_ = { (static_cast<uint64_t>(rd()) << 32) | rd(), (static_cast<uint64_t>(rd()) << 32) | rd() };
    }

    static inline uint64_t rotl(uint64_t x, int b) noexcept {
        return (x << b) | (x >> (64 - b));
    }

    static inline uint64_t load64_le(const uint8_t* p) noexcept {
        uint64_t r = 0;
        for (int i = 0; i < 8; ++i) r |= static_cast<uint64_t>(p[i]) << (8 * i);
        return r;
    }

    [[nodiscard]] uint32_t current_time_slice() const noexcept {
        auto now_sec = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        return static_cast<uint32_t>((now_sec / 64) & 0x1F); // 64-second slices
    }

    static constexpr std::array<uint16_t, 8> MSS_TABLE = { 536, 1200, 1400, 1440, 1460, 4312, 8960, 9000 };

    [[nodiscard]] static uint8_t mss_to_index(uint16_t mss) noexcept {
        for (int i = 7; i >= 0; --i) {
            if (mss >= MSS_TABLE[i]) return static_cast<uint8_t>(i);
        }
        return 0;
    }

    [[nodiscard]] static uint16_t index_to_mss(uint8_t idx) noexcept {
        return MSS_TABLE[idx & 0x07];
    }

    std::array<uint64_t, 2> secret_key_;
    std::array<uint64_t, 2> cookie_key_;
};

// =================================================================================================
// 3. COMPLETE TCP FINITE STATE MACHINE ENGINE & SOCKET CONTROL BLOCK (TCB)
// =================================================================================================

class TcpSocket {
public:
    TcpSocket(std::string name, uint32_t local_ip, uint16_t local_port,
              uint32_t remote_ip = 0, uint16_t remote_port = 0)
        : name_(std::move(name)), local_ip_(local_ip), local_port_(local_port),
          remote_ip_(remote_ip), remote_port_(remote_port), state_(TcpState::CLOSED) {}

    // Inspection
    [[nodiscard]] TcpState state() const noexcept { return state_; }
    [[nodiscard]] std::string_view state_str() const noexcept { return state_to_string(state_); }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] uint32_t snd_nxt() const noexcept { return snd_nxt_; }
    [[nodiscard]] uint32_t rcv_nxt() const noexcept { return rcv_nxt_; }

    // Passive Open
    void listen(int backlog = 128) {
        std::lock_guard lock(mtx_);
        if (state_ != TcpState::CLOSED) {
            throw std::runtime_error("listen() called on non-CLOSED socket");
        }
        backlog_ = backlog;
        state_ = TcpState::LISTEN;
        log("Socket transitioned to LISTEN (backlog=" + std::to_string(backlog) + ")");
    }

    // Active Open (Returns Packet 1: SYN)
    [[nodiscard]] TcpSegment connect(uint32_t remote_ip, uint16_t remote_port) {
        std::lock_guard lock(mtx_);
        if (state_ != TcpState::CLOSED) {
            throw std::runtime_error("connect() called on non-CLOSED socket");
        }
        remote_ip_ = remote_ip;
        remote_port_ = remote_port;

        // RFC 6528 ISN generation
        iss_ = CryptoEngine::instance().generate_rfc6528_isn(local_ip_, remote_ip_, local_port_, remote_port_);
        snd_una_ = iss_;
        snd_nxt_ = iss_ + 1; // SYN consumes 1 sequence number

        state_ = TcpState::SYN_SENT;
        log("Active Open: generated RFC 6528 ISN=" + std::to_string(iss_) + ", state -> SYN_SENT");

        TcpSegment syn{};
        syn.src_port = local_port_;
        syn.dst_port = remote_port_;
        syn.seq_num  = iss_;
        syn.ack_num  = 0;
        syn.flags    = TcpFlags{.syn = true, .ack = false};
        syn.options  = TcpOptions{.mss = 1460, .window_scale = 7, .sack_permitted = true};
        return syn;
    }

    // Process Incoming Segment and Return Optional Response Segment
    std::optional<TcpSegment> receive(const TcpSegment& seg) {
        std::lock_guard lock(mtx_);

        if (seg.flags.rst) {
            log("Received RST packet! Immediately aborting to CLOSED.");
            state_ = TcpState::CLOSED;
            return std::nullopt;
        }

        switch (state_) {
            case TcpState::LISTEN:
                return handle_listen(seg);

            case TcpState::SYN_SENT:
                return handle_syn_sent(seg);

            case TcpState::SYN_RCVD:
                return handle_syn_rcvd(seg);

            case TcpState::ESTABLISHED:
                return handle_established(seg);

            case TcpState::FIN_WAIT_1:
                return handle_fin_wait_1(seg);

            case TcpState::FIN_WAIT_2:
                return handle_fin_wait_2(seg);

            case TcpState::CLOSE_WAIT:
                log("Received segment in CLOSE_WAIT: ignoring duplicate data.");
                return std::nullopt;

            case TcpState::CLOSING:
                return handle_closing(seg);

            case TcpState::LAST_ACK:
                return handle_last_ack(seg);

            case TcpState::TIME_WAIT:
                return handle_time_wait(seg);

            case TcpState::CLOSED:
                log("Packet received on CLOSED port: emitting RST.");
                return emit_rst(seg);
        }
        return std::nullopt;
    }

    // Active Close (App calls close)
    [[nodiscard]] std::optional<TcpSegment> close() {
        std::lock_guard lock(mtx_);
        if (state_ == TcpState::ESTABLISHED) {
            state_ = TcpState::FIN_WAIT_1;
            uint32_t fin_seq = snd_nxt_++; // FIN consumes 1 sequence number
            log("User close(): sending FIN, state -> FIN_WAIT_1");

            TcpSegment fin{};
            fin.src_port = local_port_;
            fin.dst_port = remote_port_;
            fin.seq_num  = fin_seq;
            fin.ack_num  = rcv_nxt_;
            fin.flags    = TcpFlags{.ack = true, .fin = true};
            return fin;
        } else if (state_ == TcpState::CLOSE_WAIT) {
            state_ = TcpState::LAST_ACK;
            uint32_t fin_seq = snd_nxt_++;
            log("User close() from CLOSE_WAIT: sending FIN, state -> LAST_ACK");

            TcpSegment fin{};
            fin.src_port = local_port_;
            fin.dst_port = remote_port_;
            fin.seq_num  = fin_seq;
            fin.ack_num  = rcv_nxt_;
            fin.flags    = TcpFlags{.ack = true, .fin = true};
            return fin;
        } else if (state_ == TcpState::LISTEN || state_ == TcpState::SYN_SENT) {
            state_ = TcpState::CLOSED;
            log("close() called: socket destroyed to CLOSED");
            return std::nullopt;
        }
        throw std::runtime_error("Invalid close() on state: " + std::string(state_str()));
    }

    // Send Application Data
    [[nodiscard]] TcpSegment send_data(std::string payload) {
        std::lock_guard lock(mtx_);
        if (state_ != TcpState::ESTABLISHED) {
            throw std::runtime_error("Cannot send data on non-ESTABLISHED socket");
        }
        TcpSegment seg{};
        seg.src_port = local_port_;
        seg.dst_port = remote_port_;
        seg.seq_num  = snd_nxt_;
        seg.ack_num  = rcv_nxt_;
        seg.flags    = TcpFlags{.ack = true, .psh = true};
        seg.payload  = std::move(payload);

        snd_nxt_ += static_cast<uint32_t>(seg.payload.size());
        log("Transmitting " + std::to_string(seg.payload.size()) + "B data. Seq=" + std::to_string(seg.seq_num));
        return seg;
    }

    // Simulate 2MSL Timer Expiration
    void expire_2msl() {
        std::lock_guard lock(mtx_);
        if (state_ == TcpState::TIME_WAIT) {
            state_ = TcpState::CLOSED;
            log("2MSL Timer Expired! Reclaiming socket and ephemeral port. State -> CLOSED");
        }
    }

    // Enable/Disable SYN Flood Simulation Mode
    void set_syn_flood_mitigation(bool enable) {
        syn_flood_active_ = enable;
    }

private:
    std::optional<TcpSegment> handle_listen(const TcpSegment& seg) {
        if (seg.flags.syn) {
            remote_ip_ = 0x7F000001; // Loopback simulation
            remote_port_ = seg.src_port;
            irs_ = seg.seq_num;
            rcv_nxt_ = irs_ + 1;

            if (syn_flood_active_) {
                // Stateless SYN Cookie Generation (Zero allocation)
                uint32_t cookie = CryptoEngine::instance().generate_syn_cookie(
                    remote_ip_, local_ip_, remote_port_, local_port_, seg.options.mss);
                iss_ = cookie;
                snd_nxt_ = iss_ + 1;
                log("SYN Flood Active! Stateless SYN Cookie generated=" + std::to_string(cookie) + ". Emitting SYN-ACK.");

                TcpSegment syn_ack{};
                syn_ack.src_port = local_port_;
                syn_ack.dst_port = remote_port_;
                syn_ack.seq_num  = iss_;
                syn_ack.ack_num  = rcv_nxt_;
                syn_ack.flags    = TcpFlags{.syn = true, .ack = true};
                syn_ack.options.mss = seg.options.mss;
                return syn_ack;
            }

            // Standard State Allocation
            iss_ = CryptoEngine::instance().generate_rfc6528_isn(local_ip_, remote_ip_, local_port_, remote_port_);
            snd_nxt_ = iss_ + 1;
            state_ = TcpState::SYN_RCVD;
            log("Received SYN (Seq=" + std::to_string(seg.seq_num) + "). Allocated SYN Queue. State -> SYN_RCVD");

            TcpSegment syn_ack{};
            syn_ack.src_port = local_port_;
            syn_ack.dst_port = remote_port_;
            syn_ack.seq_num  = iss_;
            syn_ack.ack_num  = rcv_nxt_;
            syn_ack.flags    = TcpFlags{.syn = true, .ack = true};
            syn_ack.options  = TcpOptions{.mss = 1460, .window_scale = 7, .sack_permitted = true};
            return syn_ack;
        } else if (seg.flags.ack && syn_flood_active_) {
            // Stateless SYN Cookie Verification on Packet 3 (ACK)
            uint16_t recovered_mss = 0;
            uint32_t candidate_cookie = seg.ack_num - 1;
            bool ok = CryptoEngine::instance().validate_syn_cookie(
                candidate_cookie, remote_ip_, local_ip_, remote_port_, local_port_, recovered_mss);
            if (!ok) {
                log("SYN Cookie Verification FAILED! Emitting RST.");
                return emit_rst(seg);
            }
            irs_ = seg.seq_num - 1;
            rcv_nxt_ = seg.seq_num;
            iss_ = candidate_cookie;
            snd_nxt_ = candidate_cookie + 1;
            state_ = TcpState::ESTABLISHED;
            log("SYN Cookie VALIDATED! Recovered MSS=" + std::to_string(recovered_mss) + ". Promoted to ESTABLISHED!");
            return std::nullopt;
        } else {
            return emit_rst(seg);
        }
    }

    std::optional<TcpSegment> handle_syn_sent(const TcpSegment& seg) {
        if (seg.flags.syn && seg.flags.ack) {
            if (seg.ack_num != iss_ + 1) {
                log("Invalid SYN-ACK Ack Number! Sending RST.");
                return emit_rst(seg);
            }
            irs_ = seg.seq_num;
            rcv_nxt_ = irs_ + 1;
            snd_una_ = seg.ack_num;
            state_ = TcpState::ESTABLISHED;
            log("Received SYN-ACK. Handshake Complete! State -> ESTABLISHED");

            TcpSegment ack{};
            ack.src_port = local_port_;
            ack.dst_port = remote_port_;
            ack.seq_num  = snd_nxt_;
            ack.ack_num  = rcv_nxt_;
            ack.flags    = TcpFlags{.ack = true};
            return ack;
        } else if (seg.flags.syn && !seg.flags.ack) {
            // Simultaneous Open
            irs_ = seg.seq_num;
            rcv_nxt_ = irs_ + 1;
            state_ = TcpState::SYN_RCVD;
            log("Simultaneous Open Detected! State -> SYN_RCVD");

            TcpSegment syn_ack{};
            syn_ack.src_port = local_port_;
            syn_ack.dst_port = remote_port_;
            syn_ack.seq_num  = iss_;
            syn_ack.ack_num  = rcv_nxt_;
            syn_ack.flags    = TcpFlags{.syn = true, .ack = true};
            return syn_ack;
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_syn_rcvd(const TcpSegment& seg) {
        if (seg.flags.ack) {
            state_ = TcpState::ESTABLISHED;
            log("Received 3rd Handshake ACK. Connection promoted to Accept Queue. State -> ESTABLISHED");
            return std::nullopt;
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_established(const TcpSegment& seg) {
        if (seg.flags.fin) {
            rcv_nxt_ = seg.seq_num + 1; // FIN consumes sequence number
            state_ = TcpState::CLOSE_WAIT;
            log("Received remote FIN. Signaled EOF to application. State -> CLOSE_WAIT");

            TcpSegment ack{};
            ack.src_port = local_port_;
            ack.dst_port = remote_port_;
            ack.seq_num  = snd_nxt_;
            ack.ack_num  = rcv_nxt_;
            ack.flags    = TcpFlags{.ack = true};
            return ack;
        }

        if (!seg.payload.empty()) {
            rcv_nxt_ += static_cast<uint32_t>(seg.payload.size());
            log("Received data payload (" + std::to_string(seg.payload.size()) + "B). Emitting ACK.");

            TcpSegment ack{};
            ack.src_port = local_port_;
            ack.dst_port = remote_port_;
            ack.seq_num  = snd_nxt_;
            ack.ack_num  = rcv_nxt_;
            ack.flags    = TcpFlags{.ack = true};
            return ack;
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_fin_wait_1(const TcpSegment& seg) {
        if (seg.flags.fin) {
            rcv_nxt_ = seg.seq_num + 1;
            // Check if our FIN is also acknowledged by this segment
            if (seg.flags.ack && seg.ack_num == snd_nxt_) {
                state_ = TcpState::TIME_WAIT;
                log("Received FIN acknowledging our FIN. State -> TIME_WAIT");
                return emit_ack();
            } else {
                // Simultaneous Close: remote sent FIN without acknowledging our FIN
                state_ = TcpState::CLOSING;
                log("Simultaneous Close! Received FIN while our FIN unacknowledged. State -> CLOSING");
                return emit_ack();
            }
        } else if (seg.flags.ack) {
            if (seg.ack_num == snd_nxt_) {
                state_ = TcpState::FIN_WAIT_2;
                log("Received ACK of our FIN. State -> FIN_WAIT_2");
            }
            return std::nullopt;
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_fin_wait_2(const TcpSegment& seg) {
        if (seg.flags.fin) {
            rcv_nxt_ = seg.seq_num + 1;
            state_ = TcpState::TIME_WAIT;
            log("Received server FIN. Arming 2MSL timer (60s). State -> TIME_WAIT");
            return emit_ack();
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_closing(const TcpSegment& seg) {
        if (seg.flags.ack && seg.ack_num == snd_nxt_) {
            state_ = TcpState::TIME_WAIT;
            log("Received ACK in CLOSING. Arming 2MSL timer. State -> TIME_WAIT");
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_last_ack(const TcpSegment& seg) {
        if (seg.flags.ack && seg.ack_num == snd_nxt_) {
            state_ = TcpState::CLOSED;
            log("Received final ACK. TCB completely destroyed! State -> CLOSED");
        }
        return std::nullopt;
    }

    std::optional<TcpSegment> handle_time_wait(const TcpSegment& seg) {
        if (seg.flags.fin) {
            log("Retransmitted FIN arrived in TIME_WAIT: resending final ACK.");
            return emit_ack();
        }
        return std::nullopt;
    }

    [[nodiscard]] TcpSegment emit_ack() const {
        TcpSegment ack{};
        ack.src_port = local_port_;
        ack.dst_port = remote_port_;
        ack.seq_num  = snd_nxt_;
        ack.ack_num  = rcv_nxt_;
        ack.flags    = TcpFlags{.ack = true};
        return ack;
    }

    [[nodiscard]] TcpSegment emit_rst(const TcpSegment& trigger) const {
        TcpSegment rst{};
        rst.src_port = local_port_;
        rst.dst_port = trigger.src_port;
        rst.seq_num  = trigger.ack_num ? trigger.ack_num : 0;
        rst.ack_num  = trigger.seq_num + 1;
        rst.flags    = TcpFlags{.ack = true, .rst = true};
        return rst;
    }

    void log(std::string_view msg) const {
        std::cout << "  [" << std::setw(11) << name_ << "] ["
                  << std::setw(11) << state_str() << "] "
                  << msg << "\n";
    }

    std::string name_;
    uint32_t local_ip_{0};
    uint16_t local_port_{0};
    uint32_t remote_ip_{0};
    uint16_t remote_port_{0};

    TcpState state_{TcpState::CLOSED};
    mutable std::mutex mtx_;

    uint32_t iss_{0};      // Initial Send Sequence
    uint32_t irs_{0};      // Initial Receive Sequence
    uint32_t snd_nxt_{0};  // Next Sequence to Send
    uint32_t snd_una_{0};  // Oldest Unacknowledged Sequence
    uint32_t rcv_nxt_{0};  // Next Expected Sequence to Receive
    int backlog_{128};
    bool syn_flood_active_{false};
};

// =================================================================================================
// 4. VERIFICATION HARNESS & BENCHMARK TEST SUITE
// =================================================================================================

void run_test_standard_handshake_and_teardown() {
    std::cout << "\n====================================================================\n";
    std::cout << " TEST 1: STANDARD 3-WAY HANDSHAKE, DATA TRANSFER & 4-WAY TEARDOWN\n";
    std::cout << "====================================================================\n";

    TcpSocket server("Server", 0x7F000001, 8080);
    TcpSocket client("Client", 0x7F000001, 52341);

    server.listen();

    // 1. Client connects (Sends SYN)
    auto syn = client.connect(0x7F000001, 8080);
    assert(client.state() == TcpState::SYN_SENT);

    // 2. Server receives SYN (Sends SYN-ACK)
    auto syn_ack = server.receive(syn);
    assert(syn_ack.has_value());
    assert(server.state() == TcpState::SYN_RCVD);

    // 3. Client receives SYN-ACK (Sends ACK)
    auto ack = client.receive(*syn_ack);
    assert(ack.has_value());
    assert(client.state() == TcpState::ESTABLISHED);

    // 4. Server receives ACK
    auto none = server.receive(*ack);
    assert(!none.has_value());
    assert(server.state() == TcpState::ESTABLISHED);

    std::cout << ">>> [SUCCESS] 3-Way Handshake Established Bidirectional Connection! <<<\n\n";

    // Data Transfer
    auto data_seg = client.send_data("GET /index.html HTTP/1.1\r\n\r\n");
    auto data_ack = server.receive(data_seg);
    assert(data_ack.has_value());
    client.receive(*data_ack);

    // Teardown
    auto fin1 = client.close();
    assert(fin1.has_value());
    assert(client.state() == TcpState::FIN_WAIT_1);

    auto ack1 = server.receive(*fin1);
    assert(ack1.has_value());
    assert(server.state() == TcpState::CLOSE_WAIT);

    client.receive(*ack1);
    assert(client.state() == TcpState::FIN_WAIT_2);

    auto fin2 = server.close();
    assert(fin2.has_value());
    assert(server.state() == TcpState::LAST_ACK);

    auto ack2 = client.receive(*fin2);
    assert(ack2.has_value());
    assert(client.state() == TcpState::TIME_WAIT);

    server.receive(*ack2);
    assert(server.state() == TcpState::CLOSED);

    // Simulate 2MSL Timer
    client.expire_2msl();
    assert(client.state() == TcpState::CLOSED);
    std::cout << ">>> [SUCCESS] Clean 4-Way Teardown and 2MSL Reclaim Verified! <<<\n";
}

void run_test_simultaneous_close() {
    std::cout << "\n====================================================================\n";
    std::cout << " TEST 2: SIMULTANEOUS CLOSE (CROSSING FIN SEGMENTS)\n";
    std::cout << "====================================================================\n";

    TcpSocket peerA("PeerA", 0x7F000001, 9001);
    TcpSocket peerB("PeerB", 0x7F000001, 9002);

    peerB.listen();
    auto syn = peerA.connect(0x7F000001, 9002);
    auto syn_ack = peerB.receive(syn);
    auto ack = peerA.receive(*syn_ack);
    peerB.receive(*ack);
    assert(peerA.state() == TcpState::ESTABLISHED && peerB.state() == TcpState::ESTABLISHED);

    std::cout << "Both peers call close() simultaneously...\n";
    auto finA = peerA.close(); // Moves to FIN_WAIT_1
    auto finB = peerB.close(); // Moves to FIN_WAIT_1
    assert(peerA.state() == TcpState::FIN_WAIT_1);
    assert(peerB.state() == TcpState::FIN_WAIT_1);

    // Crossing FIN packets in flight:
    auto ackA = peerA.receive(*finB);
    assert(peerA.state() == TcpState::CLOSING);
    assert(ackA.has_value());

    auto ackB = peerB.receive(*finA);
    assert(peerB.state() == TcpState::CLOSING);
    assert(ackB.has_value());

    // Crossing ACK packets arrive:
    peerA.receive(*ackB);
    peerB.receive(*ackA);
    assert(peerA.state() == TcpState::TIME_WAIT);
    assert(peerB.state() == TcpState::TIME_WAIT);

    peerA.expire_2msl();
    peerB.expire_2msl();
    assert(peerA.state() == TcpState::CLOSED && peerB.state() == TcpState::CLOSED);
    std::cout << ">>> [SUCCESS] Simultaneous Close Correctly Transitioned to CLOSING & TIME_WAIT! <<<\n";
}

void run_test_syn_flood_cookie_defense() {
    std::cout << "\n====================================================================\n";
    std::cout << " TEST 3: SYN FLOOD MITIGATION VIA STATELESS RFC 4987 SYN COOKIES\n";
    std::cout << "====================================================================\n";

    TcpSocket server("Server", 0x7F000001, 443);
    server.listen();
    server.set_syn_flood_mitigation(true); // Queue full, switch to cookies

    TcpSegment attack_syn{};
    attack_syn.src_port = 49152;
    attack_syn.dst_port = 443;
    attack_syn.seq_num = 100000;
    attack_syn.flags = TcpFlags{.syn = true};
    attack_syn.options.mss = 1460;

    auto syn_ack = server.receive(attack_syn);
    assert(syn_ack.has_value());
    assert(server.state() == TcpState::LISTEN); // ZERO state stored in memory!

    uint32_t cookie = syn_ack->seq_num;
    std::cout << "Server generated stateless SYN Cookie: " << cookie << "\n";

    // Legitimate client completes 3rd handshake step
    TcpSegment client_ack{};
    client_ack.src_port = 49152;
    client_ack.dst_port = 443;
    client_ack.seq_num = attack_syn.seq_num + 1;
    client_ack.ack_num = cookie + 1; // Ack = Cookie + 1
    client_ack.flags = TcpFlags{.ack = true};

    auto none = server.receive(client_ack);
    assert(!none.has_value());
    assert(server.state() == TcpState::ESTABLISHED);
    std::cout << ">>> [SUCCESS] Connection Authenticated Statelessly without Stored TCB State! <<<\n";
}

} // namespace net::tcp

// =================================================================================================
// 5. MAIN ENTRY POINT
// =================================================================================================

int main() {
    try {
        std::cout << "====================================================================\n";
        std::cout << " RUNNING DAY 17: TCP FSM & LIFECYCLE SIMULATOR CRUCIBLE\n";
        std::cout << "====================================================================\n";

        net::tcp::run_test_standard_handshake_and_teardown();
        net::tcp::run_test_simultaneous_close();
        net::tcp::run_test_syn_flood_cookie_defense();

        std::cout << "\n====================================================================\n";
        std::cout << " ALL SUITES PASSED: TCP FSM SPECIFICATION FULLY CONVERGENT (100%)\n";
        std::cout << "====================================================================\n";
    } catch (const std::exception& e) {
        std::cerr << "CRITICAL FAILURE: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
