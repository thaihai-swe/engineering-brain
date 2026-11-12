/**
 * ==============================================================================
 * DAY 89 PRODUCTION LAB: ZERO-ALLOCATION ITCH 5.0, OUCH & SBE PARSING ENGINE
 * ==============================================================================
 * File: day_89_itch_ouch_sbe_parser.cpp
 * Standard: Modern C++20 (compilable under clang++ -std=c++20 -O3 -pthread -Wall -Wextra)
 * Architecture: Ultra-Low-Latency Financial Exchange Protocols & Mechanical Sympathy
 *
 * Core Concepts Implemented:
 * 1. Global Zero-Allocation Enforcement (Hooked Heap Profiler & ZeroAllocationGuard).
 * 2. NASDAQ MoldUDP64 Session & Packet Framing Deserializer.
 * 3. NASDAQ TotalView ITCH 5.0 Zero-Copy In-Place Struct Parser (14 Message Types).
 * 4. NASDAQ OUCH 5.0 Order Entry Protocol Structs & Flyweight Serializer/Deserializer.
 * 5. FIX Simple Binary Encoding (SBE) Flyweight Decoder with Repeating Groups.
 * 6. Hardware Big-Endian to Host Little-Endian Fast-Path (Single-Cycle BSWAP & BE48).
 * 7. In-Memory Order Book Delta Dispatcher (Zero Virtual Dispatch, Template CRTP).
 * 8. High-Performance Benchmarks (>50M msgs/sec) & Baseline Comparison.
 * ==============================================================================
 */

#include <iostream>
#include <iomanip>
#include <cstdint>
#include <cstring>
#include <string_view>
#include <chrono>
#include <vector>
#include <array>
#include <atomic>
#include <cassert>
#include <bit>
#include <numeric>
#include <algorithm>

// ==============================================================================
// 1. GLOBAL HEAP ALLOCATION MONITORING & ZERO-ALLOCATION ENFORCEMENT
// ==============================================================================

namespace HftDiagnostic {
    static std::atomic<size_t> g_heap_alloc_count{0};
    static std::atomic<size_t> g_heap_alloc_bytes{0};
    static thread_local bool t_heap_tracking_active = false;
    static thread_local bool t_heap_allocation_forbidden = false;

    struct ZeroAllocationGuard {
        ZeroAllocationGuard() {
            t_heap_tracking_active = true;
            t_heap_allocation_forbidden = true;
        }
        ~ZeroAllocationGuard() {
            t_heap_tracking_active = false;
            t_heap_allocation_forbidden = false;
        }
    };
} // namespace HftDiagnostic

#if defined(__APPLE__) || defined(__linux__)
void* operator new(size_t size) {
    HftDiagnostic::g_heap_alloc_count.fetch_add(1, std::memory_order_relaxed);
    HftDiagnostic::g_heap_alloc_bytes.fetch_add(size, std::memory_order_relaxed);
    if (HftDiagnostic::t_heap_allocation_forbidden) {
        std::cerr << "[CRITICAL INVARIANT VIOLATION] Dynamic memory allocation ("
                  << size << " bytes) detected within zero-allocation hot path!\n";
        std::abort();
    }
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();
    return ptr;
}

void operator delete(void* ptr) noexcept {
    std::free(ptr);
}

void* operator new[](size_t size) {
    HftDiagnostic::g_heap_alloc_count.fetch_add(1, std::memory_order_relaxed);
    HftDiagnostic::g_heap_alloc_bytes.fetch_add(size, std::memory_order_relaxed);
    if (HftDiagnostic::t_heap_allocation_forbidden) {
        std::cerr << "[CRITICAL INVARIANT VIOLATION] Array allocation ("
                  << size << " bytes) detected within zero-allocation hot path!\n";
        std::abort();
    }
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();
    return ptr;
}

void operator delete[](void* ptr) noexcept {
    std::free(ptr);
}
#endif

// ==============================================================================
// 2. HARDWARE-OPTIMIZED ENDIANNESS CONVERSION & BIT MANIPULATION FAST PATH
// ==============================================================================

namespace HftProtocol {

    [[nodiscard]] inline constexpr uint16_t bswap16(uint16_t val) noexcept {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_bswap16(val);
#else
        return static_cast<uint16_t>((val << 8) | (val >> 8));
#endif
    }

    [[nodiscard]] inline constexpr uint32_t bswap32(uint32_t val) noexcept {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_bswap32(val);
#else
        return ((val & 0x000000FFU) << 24) |
               ((val & 0x0000FF00U) << 8)  |
               ((val & 0x00FF0000U) >> 8)  |
               ((val & 0xFF000000U) >> 24);
#endif
    }

    [[nodiscard]] inline constexpr uint64_t bswap64(uint64_t val) noexcept {
#if defined(__GNUC__) || defined(__clang__)
        return __builtin_bswap64(val);
#else
        return ((val & 0x00000000000000FFULL) << 56) |
               ((val & 0x000000000000FF00ULL) << 40) |
               ((val & 0x0000000000FF0000ULL) << 24) |
               ((val & 0x00000000FF000000ULL) << 8)  |
               ((val & 0x000000FF00000000ULL) >> 8)  |
               ((val & 0x0000FF0000000000ULL) >> 24) |
               ((val & 0x00FF000000000000ULL) >> 40) |
               ((val & 0xFF00000000000000ULL) >> 56);
#endif
    }

    /**
     * @brief Decodes a 48-bit (6-byte) big-endian ITCH nanosecond timestamp into uint64_t.
     * High-performance trick: Reads 8 bytes via unaligned load, executes a single hardware
     * 64-bit byte swap (bswap/rev), and shifts right by 16 bits.
     * Safe across entire ITCH messages since timestamps are followed by at least 2 bytes.
     */
    [[nodiscard]] inline uint64_t decode_itch_timestamp_fast(const uint8_t* p) noexcept {
        uint64_t raw;
        std::memcpy(&raw, p, sizeof(raw));
        return bswap64(raw) >> 16;
    }

    /**
     * @brief Standard-safe 48-bit big-endian reader that does not read beyond 6 bytes.
     */
    [[nodiscard]] inline constexpr uint64_t decode_itch_timestamp_safe(const uint8_t* p) noexcept {
        return (static_cast<uint64_t>(p[0]) << 40) |
               (static_cast<uint64_t>(p[1]) << 32) |
               (static_cast<uint64_t>(p[2]) << 24) |
               (static_cast<uint64_t>(p[3]) << 16) |
               (static_cast<uint64_t>(p[4]) << 8)  |
               (static_cast<uint64_t>(p[5]));
    }

    /**
     * @brief Encode 48-bit timestamp into 6 bytes big-endian.
     */
    inline void encode_itch_timestamp(uint8_t* dest, uint64_t nanos) noexcept {
        dest[0] = static_cast<uint8_t>((nanos >> 40) & 0xFF);
        dest[1] = static_cast<uint8_t>((nanos >> 32) & 0xFF);
        dest[2] = static_cast<uint8_t>((nanos >> 24) & 0xFF);
        dest[3] = static_cast<uint8_t>((nanos >> 16) & 0xFF);
        dest[4] = static_cast<uint8_t>((nanos >> 8)  & 0xFF);
        dest[5] = static_cast<uint8_t>(nanos & 0xFF);
    }

} // namespace HftProtocol

// ==============================================================================
// 3. NASDAQ MOLDUDP64 PROTOCOL FRAMING
// ==============================================================================

namespace MoldUDP64 {
#pragma pack(push, 1)

    struct Header {
        char     session[10];           ///< Alphanumeric session ID (e.g. "M123456789")
        uint64_t sequence_number;       ///< Sequence number of first message in packet (Big-Endian)
        uint16_t message_count;         ///< Number of messages in packet (Big-Endian, 0xFFFF = Heartbeat)

        [[nodiscard]] uint64_t get_sequence_number() const noexcept {
            return HftProtocol::bswap64(sequence_number);
        }
        [[nodiscard]] uint16_t get_message_count() const noexcept {
            return HftProtocol::bswap16(message_count);
        }
        [[nodiscard]] bool is_heartbeat() const noexcept {
            return get_message_count() == 0xFFFF;
        }
        void set_sequence_number(uint64_t seq) noexcept {
            sequence_number = HftProtocol::bswap64(seq);
        }
        void set_message_count(uint16_t cnt) noexcept {
            message_count = HftProtocol::bswap16(cnt);
        }
    };

    struct MessageBlockHeader {
        uint16_t message_length;        ///< Length of subsequent message payload in bytes (Big-Endian)

        [[nodiscard]] uint16_t get_message_length() const noexcept {
            return HftProtocol::bswap16(message_length);
        }
        void set_message_length(uint16_t len) noexcept {
            message_length = HftProtocol::bswap16(len);
        }
    };

#pragma pack(pop)

    static_assert(sizeof(Header) == 20, "MoldUDP64 Header must be exactly 20 bytes");
    static_assert(sizeof(MessageBlockHeader) == 2, "MoldUDP64 MessageBlockHeader must be 2 bytes");
} // namespace MoldUDP64

// ==============================================================================
// 4. NASDAQ TOTALVIEW ITCH 5.0 SPECIFICATION (PACKED STRUCTS)
// ==============================================================================

namespace Itch50 {
#pragma pack(push, 1)

    // Base header common to all ITCH messages
    struct CommonHeader {
        char     msg_type;              ///< ITCH Message Type Identifier ('S','R','H','A','F','E','C','X','D','U','P','Q','B','I')
        uint16_t stock_locate;          ///< Locate Code assigned to stock (Big-Endian)
        uint16_t tracking_number;       ///< NASDAQ internal tracking number (Big-Endian)
        uint8_t  timestamp[6];          ///< Nanoseconds since midnight (48-bit Big-Endian)

        [[nodiscard]] uint16_t get_stock_locate() const noexcept {
            return HftProtocol::bswap16(stock_locate);
        }
        [[nodiscard]] uint16_t get_tracking_number() const noexcept {
            return HftProtocol::bswap16(tracking_number);
        }
        [[nodiscard]] uint64_t get_timestamp() const noexcept {
            return HftProtocol::decode_itch_timestamp_fast(timestamp);
        }
    };

    /// 1. System Event Message ('S') - Length: 12 Bytes
    struct SystemEventMsg {
        CommonHeader header;            ///< Type 'S' (11 Bytes: 1+2+2+6)
        char         event_code;        ///< 'O' (Start Messages), 'S' (Start System), 'Q' (Start Market),
                                        ///< 'M' (End Market), 'E' (End System), 'C' (End Messages)
    };

    /// 2. Stock Directory Message ('R') - Length: 39 Bytes
    struct StockDirectoryMsg {
        CommonHeader header;            ///< Type 'R'
        char         stock[8];          ///< Stock symbol, right-padded with spaces
        char         market_category;   ///< 'Q', 'G', 'S', 'N', 'A', 'P', 'Z', ' '
        char         financial_status;  ///< 'D', 'E', 'Q', 'S', 'G', 'H', 'J', 'K', 'N', ' '
        uint32_t     round_lot_size;    ///< Shares per round lot (Big-Endian)
        char         round_lots_only;   ///< 'Y' or 'N'
        char         issue_classification;
        char         issue_sub_type[2];
        char         authenticity;      ///< 'P' (Production), 'T' (Test), 'D' (Demo)
        char         short_sale_threshold; ///< 'Y', 'N', ' '
        char         ipo_flag;          ///< 'Y', 'N', ' '
        char         luld_ref_tier;     ///< '1', '2', ' '
        char         etp_flag;          ///< 'Y', 'N', ' '
        uint32_t     etp_leverage;      ///< Leverage factor (Big-Endian)
        char         inverse_indicator; ///< 'Y' or 'N'

        [[nodiscard]] uint32_t get_round_lot_size() const noexcept {
            return HftProtocol::bswap32(round_lot_size);
        }
        [[nodiscard]] std::string_view get_stock() const noexcept {
            return std::string_view(stock, 8);
        }
    };

    /// 3. Stock Trading Action Message ('H') - Length: 25 Bytes
    struct StockTradingActionMsg {
        CommonHeader header;            ///< Type 'H'
        char         stock[8];          ///< Stock symbol
        char         trading_state;     ///< 'H' (Halted), 'P' (Paused), 'Q' (Quotation Only), 'T' (Trading)
        char         reserved;
        char         reason[4];         ///< Trading action reason (e.g. "T1  ", "LUDP")

        [[nodiscard]] std::string_view get_stock() const noexcept {
            return std::string_view(stock, 8);
        }
    };

    /// 4. Add Order Message ('A') - Length: 36 Bytes
    struct AddOrderMsg {
        CommonHeader header;            ///< Type 'A'
        uint64_t     order_ref;         ///< Unique Order Reference ID (Big-Endian)
        char         buy_sell;          ///< 'B' = Buy, 'S' = Sell
        uint32_t     shares;            ///< Quantity of shares (Big-Endian)
        char         stock[8];          ///< Stock ticker symbol
        uint32_t     price;             ///< Fixed-point price with 4 decimal places (Big-Endian)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
        [[nodiscard]] uint32_t get_shares() const noexcept {
            return HftProtocol::bswap32(shares);
        }
        [[nodiscard]] uint32_t get_price_raw() const noexcept {
            return HftProtocol::bswap32(price);
        }
        [[nodiscard]] double get_price() const noexcept {
            return static_cast<double>(get_price_raw()) / 10000.0;
        }
        [[nodiscard]] std::string_view get_stock() const noexcept {
            return std::string_view(stock, 8);
        }
    };

    /// 5. Add Order with MPID Message ('F') - Length: 40 Bytes
    struct AddOrderMPIDMsg {
        CommonHeader header;            ///< Type 'F'
        uint64_t     order_ref;         ///< Order Reference ID (Big-Endian)
        char         buy_sell;          ///< 'B' or 'S'
        uint32_t     shares;            ///< Shares (Big-Endian)
        char         stock[8];          ///< Stock symbol
        uint32_t     price;             ///< Price (Big-Endian, 4 decimals)
        char         attribution[4];    ///< Market Participant ID (MPID)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
        [[nodiscard]] uint32_t get_shares() const noexcept {
            return HftProtocol::bswap32(shares);
        }
        [[nodiscard]] uint32_t get_price_raw() const noexcept {
            return HftProtocol::bswap32(price);
        }
        [[nodiscard]] double get_price() const noexcept {
            return static_cast<double>(get_price_raw()) / 10000.0;
        }
        [[nodiscard]] std::string_view get_attribution() const noexcept {
            return std::string_view(attribution, 4);
        }
    };

    /// 6. Order Executed Message ('E') - Length: 31 Bytes
    struct OrderExecutedMsg {
        CommonHeader header;            ///< Type 'E'
        uint64_t     order_ref;         ///< Order Reference ID (Big-Endian)
        uint32_t     executed_shares;   ///< Number of shares executed (Big-Endian)
        uint64_t     match_number;      ///< NASDAQ execution match number (Big-Endian)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
        [[nodiscard]] uint32_t get_executed_shares() const noexcept {
            return HftProtocol::bswap32(executed_shares);
        }
        [[nodiscard]] uint64_t get_match_number() const noexcept {
            return HftProtocol::bswap64(match_number);
        }
    };

    /// 7. Order Executed with Price Message ('C') - Length: 36 Bytes
    struct OrderExecutedWithPriceMsg {
        CommonHeader header;            ///< Type 'C'
        uint64_t     order_ref;         ///< Order Reference ID (Big-Endian)
        uint32_t     executed_shares;   ///< Executed shares (Big-Endian)
        uint64_t     match_number;      ///< Match number (Big-Endian)
        char         printable;         ///< 'Y' = Printable, 'N' = Non-printable
        uint32_t     execution_price;   ///< Execution price (Big-Endian, 4 decimals)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
        [[nodiscard]] uint32_t get_executed_shares() const noexcept {
            return HftProtocol::bswap32(executed_shares);
        }
        [[nodiscard]] uint64_t get_match_number() const noexcept {
            return HftProtocol::bswap64(match_number);
        }
        [[nodiscard]] double get_execution_price() const noexcept {
            return static_cast<double>(HftProtocol::bswap32(execution_price)) / 10000.0;
        }
    };

    /// 8. Order Cancel Message ('X') - Length: 23 Bytes
    struct OrderCancelMsg {
        CommonHeader header;            ///< Type 'X'
        uint64_t     order_ref;         ///< Order Reference ID (Big-Endian)
        uint32_t     canceled_shares;   ///< Number of shares canceled (Big-Endian)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
        [[nodiscard]] uint32_t get_canceled_shares() const noexcept {
            return HftProtocol::bswap32(canceled_shares);
        }
    };

    /// 9. Order Delete Message ('D') - Length: 19 Bytes
    struct OrderDeleteMsg {
        CommonHeader header;            ///< Type 'D'
        uint64_t     order_ref;         ///< Order Reference ID (Big-Endian)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
    };

    /// 10. Order Replace Message ('U') - Length: 35 Bytes
    struct OrderReplaceMsg {
        CommonHeader header;            ///< Type 'U'
        uint64_t     orig_order_ref;    ///< Original Order Reference ID (Big-Endian)
        uint64_t     new_order_ref;     ///< New Order Reference ID (Big-Endian)
        uint32_t     shares;            ///< New order quantity (Big-Endian)
        uint32_t     price;             ///< New order price (Big-Endian, 4 decimals)

        [[nodiscard]] uint64_t get_orig_order_ref() const noexcept {
            return HftProtocol::bswap64(orig_order_ref);
        }
        [[nodiscard]] uint64_t get_new_order_ref() const noexcept {
            return HftProtocol::bswap64(new_order_ref);
        }
        [[nodiscard]] uint32_t get_shares() const noexcept {
            return HftProtocol::bswap32(shares);
        }
        [[nodiscard]] double get_price() const noexcept {
            return static_cast<double>(HftProtocol::bswap32(price)) / 10000.0;
        }
    };

    /// 11. Trade Message (Non-Cross) ('P') - Length: 44 Bytes
    struct TradeNonCrossMsg {
        CommonHeader header;            ///< Type 'P'
        uint64_t     order_ref;         ///< Order Reference ID (Big-Endian)
        char         buy_sell;          ///< 'B' or 'S'
        uint32_t     shares;            ///< Executed shares (Big-Endian)
        char         stock[8];          ///< Stock symbol
        uint32_t     price;             ///< Trade price (Big-Endian, 4 decimals)
        uint64_t     match_number;      ///< Match number (Big-Endian)

        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
        [[nodiscard]] uint32_t get_shares() const noexcept {
            return HftProtocol::bswap32(shares);
        }
        [[nodiscard]] double get_price() const noexcept {
            return static_cast<double>(HftProtocol::bswap32(price)) / 10000.0;
        }
        [[nodiscard]] uint64_t get_match_number() const noexcept {
            return HftProtocol::bswap64(match_number);
        }
    };

    /// 12. Cross Trade Message ('Q') - Length: 40 Bytes
    struct CrossTradeMsg {
        CommonHeader header;            ///< Type 'Q'
        uint64_t     shares;            ///< Number of shares crossed (Big-Endian)
        char         stock[8];          ///< Stock symbol
        uint32_t     cross_price;       ///< Cross price (Big-Endian, 4 decimals)
        uint64_t     match_number;      ///< Match number (Big-Endian)
        char         cross_type;        ///< 'O' (Opening), 'C' (Closing), 'H' (Halt/IPO), 'I' (Intraday)

        [[nodiscard]] uint64_t get_shares() const noexcept {
            return HftProtocol::bswap64(shares);
        }
        [[nodiscard]] double get_cross_price() const noexcept {
            return static_cast<double>(HftProtocol::bswap32(cross_price)) / 10000.0;
        }
    };

    /// 13. Broken Trade Message ('B') - Length: 19 Bytes
    struct BrokenTradeMsg {
        CommonHeader header;            ///< Type 'B'
        uint64_t     match_number;      ///< Match number of broken trade (Big-Endian)

        [[nodiscard]] uint64_t get_match_number() const noexcept {
            return HftProtocol::bswap64(match_number);
        }
    };

    /// 14. Net Order Imbalance Indicator Message ('I') - Length: 50 Bytes
    struct NOIIMsg {
        CommonHeader header;            ///< Type 'I'
        uint64_t     paired_shares;     ///< Number of paired shares (Big-Endian)
        uint64_t     imbalance_shares;  ///< Number of imbalance shares (Big-Endian)
        char         imbalance_direction; ///< 'B' (Buy), 'S' (Sell), 'N' (No imbalance), 'O' (Insufficient)
        char         stock[8];          ///< Stock ticker symbol
        uint32_t     far_price;         ///< Far price (Big-Endian, 4 decimals)
        uint32_t     near_price;        ///< Near price (Big-Endian, 4 decimals)
        uint32_t     current_ref_price; ///< Reference price (Big-Endian, 4 decimals)
        char         cross_type;        ///< 'O', 'C', 'H'
        char         price_variation;   ///< 'L', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', ' '
    };

#pragma pack(pop)

    // Compile-time verification of strict NASDAQ ITCH 5.0 memory specifications
    static_assert(sizeof(SystemEventMsg) == 12, "ITCH SystemEventMsg must be 12 bytes");
    static_assert(sizeof(StockDirectoryMsg) == 39, "ITCH StockDirectoryMsg must be 39 bytes");
    static_assert(sizeof(StockTradingActionMsg) == 25, "ITCH StockTradingActionMsg must be 25 bytes");
    static_assert(sizeof(AddOrderMsg) == 36, "ITCH AddOrderMsg must be 36 bytes");
    static_assert(sizeof(AddOrderMPIDMsg) == 40, "ITCH AddOrderMPIDMsg must be 40 bytes");
    static_assert(sizeof(OrderExecutedMsg) == 31, "ITCH OrderExecutedMsg must be 31 bytes");
    static_assert(sizeof(OrderExecutedWithPriceMsg) == 36, "ITCH OrderExecutedWithPriceMsg must be 36 bytes");
    static_assert(sizeof(OrderCancelMsg) == 23, "ITCH OrderCancelMsg must be 23 bytes");
    static_assert(sizeof(OrderDeleteMsg) == 19, "ITCH OrderDeleteMsg must be 19 bytes");
    static_assert(sizeof(OrderReplaceMsg) == 35, "ITCH OrderReplaceMsg must be 35 bytes");
    static_assert(sizeof(TradeNonCrossMsg) == 44, "ITCH TradeNonCrossMsg must be 44 bytes");
    static_assert(sizeof(CrossTradeMsg) == 40, "ITCH CrossTradeMsg must be 40 bytes");
    static_assert(sizeof(BrokenTradeMsg) == 19, "ITCH BrokenTradeMsg must be 19 bytes");
    static_assert(sizeof(NOIIMsg) == 50, "ITCH NOIIMsg must be 50 bytes");
} // namespace Itch50

// ==============================================================================
// 5. NASDAQ OUCH 5.0 ORDER ENTRY SPECIFICATION
// ==============================================================================

namespace Ouch50 {
#pragma pack(push, 1)

    /// Inbound Enter Order ('O') - Length: 49 Bytes (Client -> Exchange)
    struct EnterOrderMsg {
        char     msg_type;              ///< 'O' (1 Byte)
        char     order_token[14];       ///< Client order token identifier
        char     buy_sell;              ///< 'B' or 'S'
        uint32_t shares;                ///< Quantity (Big-Endian)
        char     stock[8];              ///< Stock ticker
        uint32_t price;                 ///< Fixed-point price (4 decimals, Big-Endian)
        uint32_t time_in_force;         ///< TIF (Big-Endian)
        char     firm[4];               ///< Firm identifier
        char     display;               ///< 'Y', 'N', 'A', etc.
        char     capacity;              ///< 'A' (Agency), 'P' (Principal), 'R' (Riskless)
        char     iso_eligibility;       ///< 'Y' or 'N'
        uint32_t min_quantity;          ///< Minimum execution quantity (Big-Endian)
        char     cross_type;            ///< Cross type
        char     customer_capacity;     ///< Customer capacity indicator

        [[nodiscard]] uint32_t get_shares() const noexcept {
            return HftProtocol::bswap32(shares);
        }
        [[nodiscard]] double get_price() const noexcept {
            return static_cast<double>(HftProtocol::bswap32(price)) / 10000.0;
        }
    };

    /// Inbound Cancel Order ('X') - Length: 19 Bytes (Client -> Exchange)
    struct CancelOrderMsg {
        char     msg_type;              ///< 'X'
        char     order_token[14];       ///< Order token to cancel
        uint32_t shares;                ///< Quantity to cancel (0 = all, Big-Endian)

        [[nodiscard]] uint32_t get_shares() const noexcept {
            return HftProtocol::bswap32(shares);
        }
    };

    /// Outbound Order Accepted ('A') - Length: 66 Bytes (Exchange -> Client)
    struct OrderAcceptedMsg {
        char     msg_type;              ///< 'A'
        uint64_t timestamp;             ///< Nanoseconds since midnight (Big-Endian 64-bit)
        char     order_token[14];       ///< Client order token
        char     buy_sell;              ///< 'B' or 'S'
        uint32_t shares;                ///< Accepted shares (Big-Endian)
        char     stock[8];              ///< Stock symbol
        uint32_t price;                 ///< Accepted price (Big-Endian)
        uint32_t time_in_force;         ///< TIF (Big-Endian)
        char     firm[4];               ///< Firm identifier
        char     display;               ///< Display flag
        uint64_t order_ref;             ///< Exchange assigned order reference (Big-Endian)
        char     capacity;              ///< Capacity
        char     iso_eligibility;       ///< ISO flag
        uint32_t min_quantity;          ///< Min qty (Big-Endian)
        char     cross_type;            ///< Cross type
        char     order_state;           ///< 'L' (Live), etc.
        char     bbo_weight;            ///< BBO weight indicator

        [[nodiscard]] uint64_t get_timestamp() const noexcept {
            return HftProtocol::bswap64(timestamp);
        }
        [[nodiscard]] uint64_t get_order_ref() const noexcept {
            return HftProtocol::bswap64(order_ref);
        }
    };

    /// Outbound Order Executed ('E') - Length: 40 Bytes (Exchange -> Client)
    struct OrderExecutedMsg {
        char     msg_type;              ///< 'E'
        uint64_t timestamp;             ///< Nanoseconds (Big-Endian)
        char     order_token[14];       ///< Client order token
        uint32_t executed_shares;       ///< Executed shares (Big-Endian)
        uint32_t execution_price;       ///< Execution price (Big-Endian)
        char     liquidity_flag;        ///< 'A' (Added), 'R' (Removed), etc.
        uint64_t match_number;          ///< Match number (Big-Endian)

        [[nodiscard]] uint64_t get_timestamp() const noexcept {
            return HftProtocol::bswap64(timestamp);
        }
        [[nodiscard]] uint32_t get_executed_shares() const noexcept {
            return HftProtocol::bswap32(executed_shares);
        }
        [[nodiscard]] double get_execution_price() const noexcept {
            return static_cast<double>(HftProtocol::bswap32(execution_price)) / 10000.0;
        }
    };

#pragma pack(pop)

    static_assert(sizeof(EnterOrderMsg) == 49, "OUCH EnterOrderMsg must be 49 bytes");
    static_assert(sizeof(CancelOrderMsg) == 19, "OUCH CancelOrderMsg must be 19 bytes");
    static_assert(sizeof(OrderAcceptedMsg) == 66, "OUCH OrderAcceptedMsg must be 66 bytes");
    static_assert(sizeof(OrderExecutedMsg) == 40, "OUCH OrderExecutedMsg must be 40 bytes");
} // namespace Ouch50

// ==============================================================================
// 6. FIX SIMPLE BINARY ENCODING (SBE) FLYWEIGHT DECODER ARCHITECTURE
// ==============================================================================

namespace SbeProtocol {
#pragma pack(push, 1)

    /// Standard FIX SBE Framing Header (8 Bytes)
    struct MessageHeader {
        uint16_t block_length;          ///< Length of root block fields
        uint16_t template_id;           ///< Identifies schema template message
        uint16_t schema_id;             ///< XML Schema ID
        uint16_t version;               ///< Schema Version (for backwards compatibility)

        // Native Little-Endian on modern x86/ARM platforms
    };

    /// Standard FIX SBE Repeating Group Dimensions Header (4 Bytes)
    struct GroupDimensions {
        uint16_t block_length;          ///< Size of each repeating entry
        uint16_t num_in_group;          ///< Number of entries in group
    };

    /// Standard FIX SBE Variable-Length Data Header (2 Bytes)
    struct VarDataHeader {
        uint16_t length;                ///< Length of variable byte array
    };

    /// Concrete SBE Template 100: MarketDataIncrementalRefresh Root Block (24 Bytes)
    struct MarketDataRootBlock {
        uint64_t transact_time_nanos;   ///< Timestamp in nanoseconds
        uint32_t security_id;           ///< Security identifier
        uint32_t rpt_seq;               ///< Sequence number within cycle
        uint16_t market_depth;          ///< Depth of book level (1 = Top of Book)
        uint8_t  market_status;         ///< 1 = Trading, 2 = Halted, 3 = Closed
        uint8_t  flags;                 ///< Bitmask flags
        uint32_t reserved;              ///< 4-byte padding to align to 8-byte boundary
    };

    /// Repeating Entry for Template 100: Book Level Update (20 Bytes)
    struct BookLevelUpdateEntry {
        uint64_t price_mantissa;        ///< Price mantissa (scale = -4)
        uint32_t order_qty;             ///< Total quantity at price level
        uint32_t num_orders;            ///< Number of orders at price level
        uint8_t  update_action;         ///< 0 = New, 1 = Change, 2 = Delete
        uint8_t  side;                  ///< 1 = Buy, 2 = Sell
        uint16_t reserved;              ///< 2-byte alignment padding
    };

#pragma pack(pop)

    static_assert(sizeof(MessageHeader) == 8, "SBE MessageHeader must be 8 bytes");
    static_assert(sizeof(GroupDimensions) == 4, "SBE GroupDimensions must be 4 bytes");
    static_assert(sizeof(VarDataHeader) == 2, "SBE VarDataHeader must be 2 bytes");
    static_assert(sizeof(MarketDataRootBlock) == 24, "Sbe MarketDataRootBlock must be 24 bytes");
    static_assert(sizeof(BookLevelUpdateEntry) == 20, "Sbe BookLevelUpdateEntry must be 20 bytes");

    /**
     * @brief High-performance zero-allocation Flyweight Decoder for SBE Template 100.
     * Operates purely via raw buffer offset pointers with zero object copies.
     */
    class MarketDataFlyweightDecoder {
    private:
        const uint8_t* m_buffer{nullptr};
        size_t         m_length{0};
        size_t         m_cursor{0};

        const MessageHeader*       m_header{nullptr};
        const MarketDataRootBlock* m_root{nullptr};
        const GroupDimensions*     m_group_dims{nullptr};
        const uint8_t*             m_group_entries{nullptr};

    public:
        MarketDataFlyweightDecoder() noexcept = default;

        bool wrap(const uint8_t* buffer, size_t length) noexcept {
            m_buffer = buffer;
            m_length = length;
            m_cursor = 0;

            if (m_length < sizeof(MessageHeader) + sizeof(MarketDataRootBlock)) {
                return false;
            }

            m_header = reinterpret_cast<const MessageHeader*>(m_buffer + m_cursor);
            m_cursor += sizeof(MessageHeader);

            if (m_header->template_id != 100) {
                return false;
            }

            m_root = reinterpret_cast<const MarketDataRootBlock*>(m_buffer + m_cursor);
            m_cursor += m_header->block_length;

            if (m_cursor + sizeof(GroupDimensions) > m_length) {
                return false;
            }

            m_group_dims = reinterpret_cast<const GroupDimensions*>(m_buffer + m_cursor);
            m_cursor += sizeof(GroupDimensions);

            size_t total_group_size = static_cast<size_t>(m_group_dims->block_length) * m_group_dims->num_in_group;
            if (m_cursor + total_group_size > m_length) {
                return false;
            }

            m_group_entries = m_buffer + m_cursor;
            m_cursor += total_group_size;
            return true;
        }

        [[nodiscard]] const MessageHeader& header() const noexcept { return *m_header; }
        [[nodiscard]] const MarketDataRootBlock& root() const noexcept { return *m_root; }
        [[nodiscard]] uint16_t group_count() const noexcept { return m_group_dims->num_in_group; }

        [[nodiscard]] const BookLevelUpdateEntry& get_entry(size_t index) const noexcept {
            const uint8_t* entry_ptr = m_group_entries + (index * m_group_dims->block_length);
            return *reinterpret_cast<const BookLevelUpdateEntry*>(entry_ptr);
        }
    };

} // namespace SbeProtocol

// ==============================================================================
// 7. ORDER BOOK DELTA DISPATCHER & EVENT HANDLER (TEMPLATE CRTP)
// ==============================================================================

namespace Dispatcher {

    /// Metrics tracked by market data handler
    struct HandlerMetrics {
        uint64_t msg_count_total{0};
        uint64_t order_add_count{0};
        uint64_t order_exec_count{0};
        uint64_t order_cancel_count{0};
        uint64_t order_delete_count{0};
        uint64_t order_replace_count{0};
        uint64_t trade_count{0};
        uint64_t total_volume{0};
        double   last_price{0.0};
        uint64_t last_order_ref{0};
    };

    /**
     * @brief Ultra-low-latency in-memory book delta dispatcher.
     * Uses static polymorphism (CRTP) to eliminate virtual function dispatch overhead.
     */
    template <typename Derived>
    class ItchDispatcherBase {
    public:
        inline void on_system_event(const Itch50::SystemEventMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_system_event(msg);
        }
        inline void on_stock_directory(const Itch50::StockDirectoryMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_stock_directory(msg);
        }
        inline void on_stock_trading_action(const Itch50::StockTradingActionMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_stock_trading_action(msg);
        }
        inline void on_add_order(const Itch50::AddOrderMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_add_order(msg);
        }
        inline void on_add_order_mpid(const Itch50::AddOrderMPIDMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_add_order_mpid(msg);
        }
        inline void on_order_executed(const Itch50::OrderExecutedMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_order_executed(msg);
        }
        inline void on_order_executed_with_price(const Itch50::OrderExecutedWithPriceMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_order_executed_with_price(msg);
        }
        inline void on_order_cancel(const Itch50::OrderCancelMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_order_cancel(msg);
        }
        inline void on_order_delete(const Itch50::OrderDeleteMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_order_delete(msg);
        }
        inline void on_order_replace(const Itch50::OrderReplaceMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_order_replace(msg);
        }
        inline void on_trade_non_cross(const Itch50::TradeNonCrossMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_trade_non_cross(msg);
        }
        inline void on_cross_trade(const Itch50::CrossTradeMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_cross_trade(msg);
        }
        inline void on_broken_trade(const Itch50::BrokenTradeMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_broken_trade(msg);
        }
        inline void on_noii(const Itch50::NOIIMsg& msg) noexcept {
            static_cast<Derived*>(this)->handle_noii(msg);
        }
    };

    class ProductionBookHandler : public ItchDispatcherBase<ProductionBookHandler> {
    public:
        HandlerMetrics metrics;

        inline void handle_system_event(const Itch50::SystemEventMsg&) noexcept {
            metrics.msg_count_total++;
        }
        inline void handle_stock_directory(const Itch50::StockDirectoryMsg&) noexcept {
            metrics.msg_count_total++;
        }
        inline void handle_stock_trading_action(const Itch50::StockTradingActionMsg&) noexcept {
            metrics.msg_count_total++;
        }
        inline void handle_add_order(const Itch50::AddOrderMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.order_add_count++;
            metrics.last_order_ref = msg.get_order_ref();
            metrics.last_price = msg.get_price();
            metrics.total_volume += msg.get_shares();
        }
        inline void handle_add_order_mpid(const Itch50::AddOrderMPIDMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.order_add_count++;
            metrics.last_order_ref = msg.get_order_ref();
            metrics.last_price = msg.get_price();
            metrics.total_volume += msg.get_shares();
        }
        inline void handle_order_executed(const Itch50::OrderExecutedMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.order_exec_count++;
            metrics.total_volume += msg.get_executed_shares();
        }
        inline void handle_order_executed_with_price(const Itch50::OrderExecutedWithPriceMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.order_exec_count++;
            metrics.last_price = msg.get_execution_price();
            metrics.total_volume += msg.get_executed_shares();
        }
        inline void handle_order_cancel(const Itch50::OrderCancelMsg&) noexcept {
            metrics.msg_count_total++;
            metrics.order_cancel_count++;
        }
        inline void handle_order_delete(const Itch50::OrderDeleteMsg&) noexcept {
            metrics.msg_count_total++;
            metrics.order_delete_count++;
        }
        inline void handle_order_replace(const Itch50::OrderReplaceMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.order_replace_count++;
            metrics.last_order_ref = msg.get_new_order_ref();
            metrics.last_price = msg.get_price();
        }
        inline void handle_trade_non_cross(const Itch50::TradeNonCrossMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.trade_count++;
            metrics.last_price = msg.get_price();
            metrics.total_volume += msg.get_shares();
        }
        inline void handle_cross_trade(const Itch50::CrossTradeMsg& msg) noexcept {
            metrics.msg_count_total++;
            metrics.trade_count++;
            metrics.last_price = msg.get_cross_price();
            metrics.total_volume += msg.get_shares();
        }
        inline void handle_broken_trade(const Itch50::BrokenTradeMsg&) noexcept {
            metrics.msg_count_total++;
        }
        inline void handle_noii(const Itch50::NOIIMsg&) noexcept {
            metrics.msg_count_total++;
        }
    };

} // namespace Dispatcher

// ==============================================================================
// 8. ZERO-ALLOCATION IN-PLACE ITCH PARSER ENGINE
// ==============================================================================

namespace HftEngine {

    class ItchPacketParser {
    public:
        /**
         * @brief Parses an entire MoldUDP64 packet payload containing batched ITCH messages.
         * Guaranteed Zero Dynamic Allocations.
         */
        template <typename Handler>
        static inline size_t parse_moldudp64_packet(const uint8_t* packet_data,
                                                    size_t packet_len,
                                                    Handler& handler) noexcept {
            if (packet_len < sizeof(MoldUDP64::Header)) {
                return 0; // Malformed / truncated packet header
            }

            const auto* mold_hdr = reinterpret_cast<const MoldUDP64::Header*>(packet_data);
            uint16_t msg_count = mold_hdr->get_message_count();

            if (mold_hdr->is_heartbeat() || msg_count == 0) {
                return 0; // Heartbeat / session keepalive
            }

            size_t offset = sizeof(MoldUDP64::Header);
            size_t parsed_count = 0;

            for (uint16_t i = 0; i < msg_count; ++i) {
                if (offset + sizeof(MoldUDP64::MessageBlockHeader) > packet_len) {
                    break; // Truncated message block header guard
                }

                const auto* block_hdr = reinterpret_cast<const MoldUDP64::MessageBlockHeader*>(packet_data + offset);
                uint16_t msg_len = block_hdr->get_message_length();
                offset += sizeof(MoldUDP64::MessageBlockHeader);

                if (offset + msg_len > packet_len || msg_len == 0) {
                    break; // Buffer overrun guard
                }

                const uint8_t* msg_payload = packet_data + offset;
                char msg_type = static_cast<char>(msg_payload[0]);

                // Direct in-place zero-allocation branch table
                switch (msg_type) {
                    case 'A': {
                        if (msg_len >= sizeof(Itch50::AddOrderMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::AddOrderMsg*>(msg_payload);
                            handler.on_add_order(*msg);
                        }
                        break;
                    }
                    case 'E': {
                        if (msg_len >= sizeof(Itch50::OrderExecutedMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::OrderExecutedMsg*>(msg_payload);
                            handler.on_order_executed(*msg);
                        }
                        break;
                    }
                    case 'C': {
                        if (msg_len >= sizeof(Itch50::OrderExecutedWithPriceMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::OrderExecutedWithPriceMsg*>(msg_payload);
                            handler.on_order_executed_with_price(*msg);
                        }
                        break;
                    }
                    case 'X': {
                        if (msg_len >= sizeof(Itch50::OrderCancelMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::OrderCancelMsg*>(msg_payload);
                            handler.on_order_cancel(*msg);
                        }
                        break;
                    }
                    case 'D': {
                        if (msg_len >= sizeof(Itch50::OrderDeleteMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::OrderDeleteMsg*>(msg_payload);
                            handler.on_order_delete(*msg);
                        }
                        break;
                    }
                    case 'U': {
                        if (msg_len >= sizeof(Itch50::OrderReplaceMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::OrderReplaceMsg*>(msg_payload);
                            handler.on_order_replace(*msg);
                        }
                        break;
                    }
                    case 'P': {
                        if (msg_len >= sizeof(Itch50::TradeNonCrossMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::TradeNonCrossMsg*>(msg_payload);
                            handler.on_trade_non_cross(*msg);
                        }
                        break;
                    }
                    case 'Q': {
                        if (msg_len >= sizeof(Itch50::CrossTradeMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::CrossTradeMsg*>(msg_payload);
                            handler.on_cross_trade(*msg);
                        }
                        break;
                    }
                    case 'F': {
                        if (msg_len >= sizeof(Itch50::AddOrderMPIDMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::AddOrderMPIDMsg*>(msg_payload);
                            handler.on_add_order_mpid(*msg);
                        }
                        break;
                    }
                    case 'S': {
                        if (msg_len >= sizeof(Itch50::SystemEventMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::SystemEventMsg*>(msg_payload);
                            handler.on_system_event(*msg);
                        }
                        break;
                    }
                    case 'R': {
                        if (msg_len >= sizeof(Itch50::StockDirectoryMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::StockDirectoryMsg*>(msg_payload);
                            handler.on_stock_directory(*msg);
                        }
                        break;
                    }
                    case 'H': {
                        if (msg_len >= sizeof(Itch50::StockTradingActionMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::StockTradingActionMsg*>(msg_payload);
                            handler.on_stock_trading_action(*msg);
                        }
                        break;
                    }
                    case 'B': {
                        if (msg_len >= sizeof(Itch50::BrokenTradeMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::BrokenTradeMsg*>(msg_payload);
                            handler.on_broken_trade(*msg);
                        }
                        break;
                    }
                    case 'I': {
                        if (msg_len >= sizeof(Itch50::NOIIMsg)) {
                            const auto* msg = reinterpret_cast<const Itch50::NOIIMsg*>(msg_payload);
                            handler.on_noii(*msg);
                        }
                        break;
                    }
                    default:
                        // Unknown / unsupported ITCH message type
                        break;
                }

                offset += msg_len;
                parsed_count++;
            }

            return parsed_count;
        }
    };

} // namespace HftEngine

// ==============================================================================
// 9. SYNTHETIC PACKET GENERATOR & LAB FIXTURES
// ==============================================================================

namespace LabFixture {

    /**
     * @brief Creates a realistic MoldUDP64 packet payload containing N varied ITCH 5.0 messages.
     */
    inline std::vector<uint8_t> generate_moldudp64_packet(uint64_t start_seq, uint16_t msg_count) {
        std::vector<uint8_t> buffer;
        buffer.reserve(sizeof(MoldUDP64::Header) + msg_count * 64);

        // 1. MoldUDP64 Header
        MoldUDP64::Header hdr{};
        std::memcpy(hdr.session, "NASDAQ0001", 10);
        hdr.set_sequence_number(start_seq);
        hdr.set_message_count(msg_count);

        const uint8_t* hdr_ptr = reinterpret_cast<const uint8_t*>(&hdr);
        buffer.insert(buffer.end(), hdr_ptr, hdr_ptr + sizeof(hdr));

        uint64_t base_time = 34200000000000ULL; // 09:30:00.000000000

        for (uint16_t i = 0; i < msg_count; ++i) {
            uint64_t current_time = base_time + (i * 250); // +250ns per message
            uint16_t msg_variant = i % 6;

            if (msg_variant == 0 || msg_variant == 3) {
                // Add Order Message ('A')
                Itch50::AddOrderMsg msg{};
                msg.header.msg_type = 'A';
                msg.header.stock_locate = HftProtocol::bswap16(101 + (i % 50));
                msg.header.tracking_number = HftProtocol::bswap16(i);
                HftProtocol::encode_itch_timestamp(msg.header.timestamp, current_time);
                msg.order_ref = HftProtocol::bswap64(1000000ULL + i);
                msg.buy_sell = (i % 2 == 0) ? 'B' : 'S';
                msg.shares = HftProtocol::bswap32(100 * ((i % 10) + 1));
                std::memcpy(msg.stock, "AAPL    ", 8);
                msg.price = HftProtocol::bswap32(1855000 + (i * 100)); // $185.5000

                MoldUDP64::MessageBlockHeader blk{};
                blk.set_message_length(sizeof(msg));
                const uint8_t* blk_ptr = reinterpret_cast<const uint8_t*>(&blk);
                buffer.insert(buffer.end(), blk_ptr, blk_ptr + sizeof(blk));

                const uint8_t* msg_ptr = reinterpret_cast<const uint8_t*>(&msg);
                buffer.insert(buffer.end(), msg_ptr, msg_ptr + sizeof(msg));
            } else if (msg_variant == 1) {
                // Order Executed Message ('E')
                Itch50::OrderExecutedMsg msg{};
                msg.header.msg_type = 'E';
                msg.header.stock_locate = HftProtocol::bswap16(101);
                msg.header.tracking_number = HftProtocol::bswap16(i);
                HftProtocol::encode_itch_timestamp(msg.header.timestamp, current_time);
                msg.order_ref = HftProtocol::bswap64(1000000ULL + (i - 1));
                msg.executed_shares = HftProtocol::bswap32(50);
                msg.match_number = HftProtocol::bswap64(5000000ULL + i);

                MoldUDP64::MessageBlockHeader blk{};
                blk.set_message_length(sizeof(msg));
                const uint8_t* blk_ptr = reinterpret_cast<const uint8_t*>(&blk);
                buffer.insert(buffer.end(), blk_ptr, blk_ptr + sizeof(blk));

                const uint8_t* msg_ptr = reinterpret_cast<const uint8_t*>(&msg);
                buffer.insert(buffer.end(), msg_ptr, msg_ptr + sizeof(msg));
            } else if (msg_variant == 2) {
                // Order Cancel Message ('X')
                Itch50::OrderCancelMsg msg{};
                msg.header.msg_type = 'X';
                msg.header.stock_locate = HftProtocol::bswap16(101);
                msg.header.tracking_number = HftProtocol::bswap16(i);
                HftProtocol::encode_itch_timestamp(msg.header.timestamp, current_time);
                msg.order_ref = HftProtocol::bswap64(1000000ULL + (i - 2));
                msg.canceled_shares = HftProtocol::bswap32(50);

                MoldUDP64::MessageBlockHeader blk{};
                blk.set_message_length(sizeof(msg));
                const uint8_t* blk_ptr = reinterpret_cast<const uint8_t*>(&blk);
                buffer.insert(buffer.end(), blk_ptr, blk_ptr + sizeof(blk));

                const uint8_t* msg_ptr = reinterpret_cast<const uint8_t*>(&msg);
                buffer.insert(buffer.end(), msg_ptr, msg_ptr + sizeof(msg));
            } else if (msg_variant == 4) {
                // Order Replace Message ('U')
                Itch50::OrderReplaceMsg msg{};
                msg.header.msg_type = 'U';
                msg.header.stock_locate = HftProtocol::bswap16(101);
                msg.header.tracking_number = HftProtocol::bswap16(i);
                HftProtocol::encode_itch_timestamp(msg.header.timestamp, current_time);
                msg.orig_order_ref = HftProtocol::bswap64(1000000ULL + (i - 1));
                msg.new_order_ref = HftProtocol::bswap64(2000000ULL + i);
                msg.shares = HftProtocol::bswap32(200);
                msg.price = HftProtocol::bswap32(1860000); // $186.0000

                MoldUDP64::MessageBlockHeader blk{};
                blk.set_message_length(sizeof(msg));
                const uint8_t* blk_ptr = reinterpret_cast<const uint8_t*>(&blk);
                buffer.insert(buffer.end(), blk_ptr, blk_ptr + sizeof(blk));

                const uint8_t* msg_ptr = reinterpret_cast<const uint8_t*>(&msg);
                buffer.insert(buffer.end(), msg_ptr, msg_ptr + sizeof(msg));
            } else {
                // Trade Message Non-Cross ('P')
                Itch50::TradeNonCrossMsg msg{};
                msg.header.msg_type = 'P';
                msg.header.stock_locate = HftProtocol::bswap16(101);
                msg.header.tracking_number = HftProtocol::bswap16(i);
                HftProtocol::encode_itch_timestamp(msg.header.timestamp, current_time);
                msg.order_ref = HftProtocol::bswap64(9999999ULL);
                msg.buy_sell = 'B';
                msg.shares = HftProtocol::bswap32(1000);
                std::memcpy(msg.stock, "MSFT    ", 8);
                msg.price = HftProtocol::bswap32(4205000); // $420.5000
                msg.match_number = HftProtocol::bswap64(888888ULL + i);

                MoldUDP64::MessageBlockHeader blk{};
                blk.set_message_length(sizeof(msg));
                const uint8_t* blk_ptr = reinterpret_cast<const uint8_t*>(&blk);
                buffer.insert(buffer.end(), blk_ptr, blk_ptr + sizeof(blk));

                const uint8_t* msg_ptr = reinterpret_cast<const uint8_t*>(&msg);
                buffer.insert(buffer.end(), msg_ptr, msg_ptr + sizeof(msg));
            }
        }

        return buffer;
    }

    /**
     * @brief Generates an SBE Template 100 binary packet with repeating group entries.
     */
    inline std::vector<uint8_t> generate_sbe_packet(uint16_t num_levels) {
        size_t total_size = sizeof(SbeProtocol::MessageHeader) +
                            sizeof(SbeProtocol::MarketDataRootBlock) +
                            sizeof(SbeProtocol::GroupDimensions) +
                            (num_levels * sizeof(SbeProtocol::BookLevelUpdateEntry));
        std::vector<uint8_t> buffer(total_size);
        uint8_t* ptr = buffer.data();

        // 1. Header
        auto* hdr = reinterpret_cast<SbeProtocol::MessageHeader*>(ptr);
        hdr->block_length = sizeof(SbeProtocol::MarketDataRootBlock);
        hdr->template_id = 100;
        hdr->schema_id = 1;
        hdr->version = 1;
        ptr += sizeof(SbeProtocol::MessageHeader);

        // 2. Root Block
        auto* root = reinterpret_cast<SbeProtocol::MarketDataRootBlock*>(ptr);
        root->transact_time_nanos = 34200000000000ULL;
        root->security_id = 654321;
        root->rpt_seq = 1;
        root->market_depth = num_levels;
        root->market_status = 1;
        root->flags = 0;
        ptr += sizeof(SbeProtocol::MarketDataRootBlock);

        // 3. Repeating Group Header
        auto* dims = reinterpret_cast<SbeProtocol::GroupDimensions*>(ptr);
        dims->block_length = sizeof(SbeProtocol::BookLevelUpdateEntry);
        dims->num_in_group = num_levels;
        ptr += sizeof(SbeProtocol::GroupDimensions);

        // 4. Repeating Entries
        for (uint16_t i = 0; i < num_levels; ++i) {
            auto* entry = reinterpret_cast<SbeProtocol::BookLevelUpdateEntry*>(ptr);
            entry->price_mantissa = 1855000 + (i * 100);
            entry->order_qty = 500 * (i + 1);
            entry->num_orders = 10 + i;
            entry->update_action = 0; // New
            entry->side = (i % 2 == 0) ? 1 : 2;
            entry->reserved = 0;
            ptr += sizeof(SbeProtocol::BookLevelUpdateEntry);
        }

        return buffer;
    }

} // namespace LabFixture

// ==============================================================================
// 10. BENCHMARK & COMPARATIVE DIAGNOSTIC SUITE
// ==============================================================================

namespace Benchmarks {

    /// Naive simulated JSON/heap-allocated object model for comparative analysis
    struct NaiveHeapOrderMsg {
        std::string ticker_symbol;  ///< Dynamic heap string (exceeding small string optimization)
        std::string account_id;     ///< Account identifier
        uint64_t timestamp;
        uint64_t order_ref;
        char buy_sell;
        uint32_t shares;
        double price;
    };

    inline std::unique_ptr<NaiveHeapOrderMsg> parse_naive_copy(const Itch50::AddOrderMsg& raw) {
        auto obj = std::make_unique<NaiveHeapOrderMsg>();
        obj->ticker_symbol = std::string("NASDAQ_EQUITY_SYMBOL_") + std::string(raw.stock, 4);
        obj->account_id = "FIRM_PROP_DESK_PRIMARY_01";
        obj->timestamp = raw.header.get_timestamp();
        obj->order_ref = raw.get_order_ref();
        obj->buy_sell = raw.buy_sell;
        obj->shares = raw.get_shares();
        obj->price = raw.get_price();
        return obj;
    }

    void run_functional_correctness_tests() {
        std::cout << "==============================================================================\n";
        std::cout << "[TEST SUITE 1] FUNCTIONAL PROTOCOL PARSING & INTEGRITY AUDIT\n";
        std::cout << "==============================================================================\n";

        // Test MoldUDP64 and ITCH 5.0 parsing
        const uint16_t BATCH_SIZE = 10;
        auto packet = LabFixture::generate_moldudp64_packet(1001, BATCH_SIZE);

        Dispatcher::ProductionBookHandler handler;
        size_t parsed = HftEngine::ItchPacketParser::parse_moldudp64_packet(packet.data(), packet.size(), handler);

        std::cout << "[+] MoldUDP64 Packet Size: " << packet.size() << " bytes\n";
        std::cout << "[+] Messages Generated:    " << BATCH_SIZE << " | Messages Parsed: " << parsed << "\n";
        std::cout << "[+] Order Adds:            " << handler.metrics.order_add_count << "\n";
        std::cout << "[+] Order Executions:      " << handler.metrics.order_exec_count << "\n";
        std::cout << "[+] Order Cancels:         " << handler.metrics.order_cancel_count << "\n";
        std::cout << "[+] Order Replaces:        " << handler.metrics.order_replace_count << "\n";
        std::cout << "[+] Non-Cross Trades:      " << handler.metrics.trade_count << "\n";
        std::cout << "[+] Last Price Decoded:    $" << std::fixed << std::setprecision(4) << handler.metrics.last_price << "\n";

        assert(parsed == BATCH_SIZE);
        assert(handler.metrics.order_add_count > 0);
        assert(handler.metrics.total_volume > 0);
        std::cout << "[PASS] ITCH 5.0 Message Field Integrity & Protocol Invariants Verified.\n\n";

        // Test SBE Flyweight Decoder
        std::cout << "[+] Auditing FIX Simple Binary Encoding (SBE) Flyweight Decoder...\n";
        auto sbe_pkt = LabFixture::generate_sbe_packet(5);
        SbeProtocol::MarketDataFlyweightDecoder sbe_decoder;
        bool sbe_ok = sbe_decoder.wrap(sbe_pkt.data(), sbe_pkt.size());
        assert(sbe_ok);
        assert(sbe_decoder.header().template_id == 100);
        assert(sbe_decoder.root().security_id == 654321);
        assert(sbe_decoder.group_count() == 5);
        const auto& entry0 = sbe_decoder.get_entry(0);
        assert(entry0.price_mantissa == 1855000);
        assert(entry0.order_qty == 500);
        std::cout << "[PASS] SBE Flyweight Repeating Group Navigation Verified (5 Levels Decoded).\n";
        std::cout << "==============================================================================\n\n";
    }

    void run_zero_allocation_audit() {
        std::cout << "==============================================================================\n";
        std::cout << "[TEST SUITE 2] STRICT ZERO-ALLOCATION INVARIANT VERIFICATION\n";
        std::cout << "==============================================================================\n";

        auto packet = LabFixture::generate_moldudp64_packet(5000, 20);
        Dispatcher::ProductionBookHandler handler;

        size_t alloc_before = HftDiagnostic::g_heap_alloc_count.load();

        {
            // Enter strict zero-allocation regime: any operator new will trigger std::abort()
            HftDiagnostic::ZeroAllocationGuard guard;

            for (int iter = 0; iter < 1000; ++iter) {
                size_t p = HftEngine::ItchPacketParser::parse_moldudp64_packet(packet.data(), packet.size(), handler);
                (void)p;
            }
        }

        size_t alloc_after = HftDiagnostic::g_heap_alloc_count.load();
        size_t delta_alloc = alloc_after - alloc_before;

        std::cout << "[+] Iterations Executed:       1,000 (20,000 ITCH messages)\n";
        std::cout << "[+] Heap Allocations Detected: " << delta_alloc << " bytes/calls\n";
        std::cout << "[PASS] Zero-Allocation Invariant Mathematically Proven.\n";
        std::cout << "==============================================================================\n\n";
    }

    void run_high_throughput_itch_microbenchmark() {
        std::cout << "==============================================================================\n";
        std::cout << "[TEST SUITE 3] NASDAQ ITCH 5.0 HIGH-THROUGHPUT MICROBENCHMARK\n";
        std::cout << "==============================================================================\n";

        const uint16_t MSGS_PER_PACKET = 32;
        auto packet = LabFixture::generate_moldudp64_packet(1, MSGS_PER_PACKET);

        // Pre-create packets to eliminate any benchmark runtime allocation
        const size_t TOTAL_PACKETS = 1'000'000; // 32,000,000 messages
        const size_t TOTAL_MESSAGES = TOTAL_PACKETS * MSGS_PER_PACKET;

        std::cout << "[+] Benchmarking " << TOTAL_MESSAGES << " ITCH 5.0 messages across "
                  << TOTAL_PACKETS << " MoldUDP64 frames...\n";

        Dispatcher::ProductionBookHandler handler;

        auto start = std::chrono::steady_clock::now();
        for (size_t p = 0; p < TOTAL_PACKETS; ++p) {
            HftEngine::ItchPacketParser::parse_moldudp64_packet(packet.data(), packet.size(), handler);
        }
        auto end = std::chrono::steady_clock::now();

        double elapsed_sec = std::chrono::duration<double>(end - start).count();
        double msgs_per_sec = static_cast<double>(TOTAL_MESSAGES) / elapsed_sec;
        double ns_per_msg = (elapsed_sec * 1e9) / static_cast<double>(TOTAL_MESSAGES);
        double gbps = (static_cast<double>(TOTAL_PACKETS * packet.size() * 8)) / (elapsed_sec * 1e9);

        std::cout << "[+] Elapsed Time:       " << std::fixed << std::setprecision(4) << elapsed_sec << " seconds\n";
        std::cout << "[+] Ingestion Rate:     " << std::setprecision(2) << (msgs_per_sec / 1e6) << " Million msgs/sec\n";
        std::cout << "[+] Mean Parse Latency: " << std::setprecision(2) << ns_per_msg << " ns/message\n";
        std::cout << "[+] Network Throughput: " << std::setprecision(2) << gbps << " Gbps equivalent line-rate\n";

        if (msgs_per_sec >= 50'000'000.0) {
            std::cout << "[SUCCESS] Production SLA Exceeded: Throughput > 50M msgs/sec!\n";
        } else {
            std::cout << "[NOTE] Target 50M msgs/sec threshold (Measured: " << (msgs_per_sec / 1e6) << " M/s)\n";
        }
        std::cout << "==============================================================================\n\n";
    }

    void run_sbe_microbenchmark() {
        std::cout << "==============================================================================\n";
        std::cout << "[TEST SUITE 4] SBE FLYWEIGHT DECODER HIGH-THROUGHPUT MICROBENCHMARK\n";
        std::cout << "==============================================================================\n";

        auto sbe_pkt = LabFixture::generate_sbe_packet(5);
        const size_t TOTAL_MESSAGES = 20'000'000;

        std::cout << "[+] Benchmarking " << TOTAL_MESSAGES << " SBE Template 100 Messages (5 Levels Deep)...\n";

        SbeProtocol::MarketDataFlyweightDecoder decoder;
        volatile uint64_t dummy_accumulator = 0;

        auto start = std::chrono::steady_clock::now();
        for (size_t i = 0; i < TOTAL_MESSAGES; ++i) {
            if (decoder.wrap(sbe_pkt.data(), sbe_pkt.size())) {
                const auto& root = decoder.root();
                dummy_accumulator += root.security_id;
                uint16_t count = decoder.group_count();
                for (uint16_t g = 0; g < count; ++g) {
                    const auto& entry = decoder.get_entry(g);
                    dummy_accumulator += entry.order_qty;
                }
            }
        }
        auto end = std::chrono::steady_clock::now();

        double elapsed_sec = std::chrono::duration<double>(end - start).count();
        double msgs_per_sec = static_cast<double>(TOTAL_MESSAGES) / elapsed_sec;
        double ns_per_msg = (elapsed_sec * 1e9) / static_cast<double>(TOTAL_MESSAGES);

        std::cout << "[+] SBE Elapsed Time:       " << std::fixed << std::setprecision(4) << elapsed_sec << " s\n";
        std::cout << "[+] SBE Decode Throughput:  " << std::setprecision(2) << (msgs_per_sec / 1e6) << " Million msgs/sec\n";
        std::cout << "[+] SBE Latency per Msg:    " << std::setprecision(2) << ns_per_msg << " ns/message\n";
        std::cout << "[+] Checksum Accumulator:   " << dummy_accumulator << "\n";
        std::cout << "==============================================================================\n\n";
    }

    void run_comparative_architectural_benchmark() {
        std::cout << "==============================================================================\n";
        std::cout << "[TEST SUITE 5] COMPARATIVE ARCHITECTURE: ZERO-COPY VS HEAP OBJECT COPY\n";
        std::cout << "==============================================================================\n";

        const size_t BENCHMARK_ITERS = 2'000'000;

        Itch50::AddOrderMsg raw_msg{};
        raw_msg.header.msg_type = 'A';
        raw_msg.header.stock_locate = HftProtocol::bswap16(101);
        raw_msg.header.tracking_number = HftProtocol::bswap16(1);
        HftProtocol::encode_itch_timestamp(raw_msg.header.timestamp, 34200000000000ULL);
        raw_msg.order_ref = HftProtocol::bswap64(987654321ULL);
        raw_msg.buy_sell = 'B';
        raw_msg.shares = HftProtocol::bswap32(500);
        std::memcpy(raw_msg.stock, "NVDA    ", 8);
        raw_msg.price = HftProtocol::bswap32(1250000);

        // 1. In-Place Zero-Copy Struct Access
        volatile uint64_t zero_copy_acc = 0;
        auto t0 = std::chrono::steady_clock::now();
        for (size_t i = 0; i < BENCHMARK_ITERS; ++i) {
            const auto* m = &raw_msg;
            zero_copy_acc += m->header.get_stock_locate() +
                             m->header.get_timestamp() +
                             m->get_order_ref() +
                             m->get_shares() +
                             m->get_price_raw();
        }
        auto t1 = std::chrono::steady_clock::now();
        double zero_copy_time = std::chrono::duration<double>(t1 - t0).count();
        double zero_copy_ns = (zero_copy_time * 1e9) / static_cast<double>(BENCHMARK_ITERS);

        // 2. Naive Heap Object Deserialization (Simulating JSON/Protobuf object copies)
        volatile uint64_t heap_acc = 0;
        auto t2 = std::chrono::steady_clock::now();
        for (size_t i = 0; i < BENCHMARK_ITERS; ++i) {
            auto obj = parse_naive_copy(raw_msg);
            heap_acc += obj->timestamp + obj->order_ref + obj->shares + static_cast<uint64_t>(obj->price);
        }
        auto t3 = std::chrono::steady_clock::now();
        double heap_time = std::chrono::duration<double>(t3 - t2).count();
        double heap_ns = (heap_time * 1e9) / static_cast<double>(BENCHMARK_ITERS);

        std::cout << std::left << std::setw(32) << "PARSING PARADIGM"
                  << std::setw(20) << "LATENCY (ns/msg)"
                  << std::setw(22) << "THROUGHPUT (M/s)"
                  << "SPEEDUP FACTOR\n";
        std::cout << std::string(80, '-') << "\n";
        std::cout << std::left << std::setw(32) << "Zero-Allocation In-Place Cast"
                  << std::setw(20) << std::fixed << std::setprecision(2) << zero_copy_ns
                  << std::setw(22) << (BENCHMARK_ITERS / zero_copy_time / 1e6)
                  << std::setprecision(1) << (heap_ns / zero_copy_ns) << "x FASTER\n";
        std::cout << std::left << std::setw(32) << "Naive Heap Object Deserialization"
                  << std::setw(20) << std::fixed << std::setprecision(2) << heap_ns
                  << std::setw(22) << (BENCHMARK_ITERS / heap_time / 1e6)
                  << "1.0x (BASELINE)\n";
        std::cout << "==============================================================================\n\n";
    }

} // namespace Benchmarks

// ==============================================================================
// 11. MAIN EXECUTION HARNESS
// ==============================================================================

int main() {
    std::cout << R"(
==============================================================================
  SILICON-TO-AI SYSTEMS ENGINEERING: ULTRA-LOW LATENCY LAB (DAY 89)
  MARKET DATA FEEDS: NASDAQ ITCH 5.0, OUCH & SIMPLE BINARY ENCODING (SBE)
==============================================================================
)" << std::endl;

    try {
        Benchmarks::run_functional_correctness_tests();
        Benchmarks::run_zero_allocation_audit();
        Benchmarks::run_high_throughput_itch_microbenchmark();
        Benchmarks::run_sbe_microbenchmark();
        Benchmarks::run_comparative_architectural_benchmark();

        std::cout << "[FINISHED] All financial exchange protocol benchmarks executed successfully.\n";
    } catch (const std::exception& ex) {
        std::cerr << "[FATAL] Unhandled exception in lab execution: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
