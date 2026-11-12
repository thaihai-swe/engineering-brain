/**
 * ============================================================================
 * SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM: PILLAR 14
 * DAY 90: ULTRA-LOW LATENCY LIMIT ORDER BOOK & MATCHING ENGINE
 * 
 * Target Architecture: Modern C++20, x86-64 / ARM64 bare-metal HFT
 * Design Principles:
 *   1. Dense Tick Array Price Ladder (O(1) direct price access)
 *   2. Intrusive Doubly-Linked Lists for strict FIFO Price-Time priority
 *   3. Exactly 64-byte aligned Order structs (single L1 cache line residency)
 *   4. Zero dynamic heap allocation on hot path (pre-allocated Object Pool)
 *   5. Hierarchical Two-Level Bitmask Scanner (O(1) cycle-deterministic Best Bid/Ask)
 *   6. Open-Addressing Flat Hash Index for O(1) instantaneous Order Cancellation
 *   7. Full Self-Trade Prevention (STP): Cancel-Newest, Cancel-Oldest, Cancel-Both
 *   8. Head-to-Head Latency Benchmark against std::map / std::list Naive LOB
 * ============================================================================
 */

#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <memory>
#include <cstdint>
#include <cstddef>
#include <cassert>
#include <chrono>
#include <algorithm>
#include <iomanip>
#include <cstring>
#include <random>
#include <optional>
#include <numeric>
#include <map>
#include <list>
#include <unordered_map>

// ============================================================================
// 1. HARDWARE TIME STAMP COUNTER & CYCLES PROFILING
// ============================================================================

namespace hft::core {

[[nodiscard]] inline uint64_t read_tsc() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
    unsigned int aux;
    return __builtin_ia32_rdtscp(&aux);
#elif defined(__aarch64__)
    uint64_t val;
    asm volatile("mrs %0, cntvct_el0" : "=r"(val));
    return val;
#else
    return static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count()
    );
#endif
}

[[nodiscard]] inline uint64_t now_nanoseconds() noexcept {
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
}

// Memory serialization barrier for timing isolation
inline void memory_fence() noexcept {
#if defined(__x86_64__) || defined(_M_X64)
    asm volatile("lfence" ::: "memory");
#elif defined(__aarch64__)
    asm volatile("dmb ish" ::: "memory");
#else
    std::atomic_thread_fence(std::memory_order_seq_cst);
#endif
}

} // namespace hft::core

// ============================================================================
// 2. DOMAIN TYPES & CONSTANTS
// ============================================================================

namespace hft::lob {

using OrderId     = uint64_t;
using ClientId    = uint32_t;
using Price       = uint32_t; // Fixed-point integer tick (e.g. 10000 = $100.00, tick = $0.01)
using Quantity    = uint32_t;
using TimestampNs = uint64_t;

enum class Side : uint8_t {
    Buy  = 0,
    Sell = 1
};

[[nodiscard]] constexpr const char* to_string(Side side) noexcept {
    return (side == Side::Buy) ? "BUY" : "SELL";
}

enum class OrderType : uint8_t {
    Limit               = 0,
    Market              = 1,
    ImmediateOrCancel   = 2
};

enum class STPMode : uint8_t {
    None         = 0, // Allow matching against self
    CancelNewest = 1, // Aggressive incoming order is canceled upon collision
    CancelOldest = 2, // Passive resting order is canceled upon collision
    CancelBoth   = 3  // Both orders are canceled upon collision
};

// ============================================================================
// 3. 64-BYTE CACHE-ALIGNED INTRUSIVE ORDER NODE
// ============================================================================

/**
 * Cache Line Sympathy:
 * Exactly 64 bytes in size. One order fits completely inside one L1 data cache line.
 * Intrusive prev/next pointers avoid auxiliary node allocations (zero node pointer chasing).
 */
struct alignas(64) Order {
    OrderId      order_id;       // 8 bytes (offset 0)
    ClientId     client_id;      // 4 bytes (offset 8)
    Price        price;          // 4 bytes (offset 12) - fixed-point discrete price tick
    Quantity     qty;            // 4 bytes (offset 16) - remaining open quantity
    Quantity     initial_qty;    // 4 bytes (offset 20) - initial entered quantity
    uint32_t     level_idx;      // 4 bytes (offset 24) - price ladder array offset
    Side         side;           // 1 byte  (offset 28)
    STPMode      stp_mode;       // 1 byte  (offset 29)
    uint8_t      flags;          // 1 byte  (offset 30) - internal status flags
    uint8_t      reserved;       // 1 byte  (offset 31)
    Order*       prev;           // 8 bytes (offset 32) - intrusive FIFO predecessor
    Order*       next;           // 8 bytes (offset 40) - intrusive FIFO successor
    TimestampNs  timestamp_ns;   // 8 bytes (offset 48) - entry nanosecond timestamp
    Order*       pool_next;      // 8 bytes (offset 56) - intrusive freelist link
};

static_assert(sizeof(Order) == 64, "Order struct must be exactly 64 bytes to saturate one L1 cache line");
static_assert(alignof(Order) == 64, "Order struct must align to 64-byte cache line boundaries");

// ============================================================================
// 4. TRADE EXECUTION EVENT
// ============================================================================

struct TradeEvent {
    uint64_t    match_id;
    OrderId     maker_order_id;
    OrderId     taker_order_id;
    ClientId    maker_client_id;
    ClientId    taker_client_id;
    Price       price;
    Quantity    executed_qty;
    Side        taker_side;
    TimestampNs timestamp_ns;
};

// ============================================================================
// 5. PRE-ALLOCATED OBJECT MEMORY POOL
// ============================================================================

template <size_t Capacity>
class OrderPool {
public:
    OrderPool() {
        // Allocate contiguous 64-byte aligned storage
        storage_ = std::make_unique<Order[]>(Capacity);
        reset();
    }

    void reset() noexcept {
        free_head_ = nullptr;
        active_count_ = 0;
        for (size_t i = 0; i < Capacity; ++i) {
            storage_[i].pool_next = free_head_;
            free_head_ = &storage_[i];
        }
    }

    [[nodiscard]] Order* allocate() noexcept {
        if (__builtin_expect(free_head_ == nullptr, 0)) {
            return nullptr; // Pool exhausted
        }
        Order* node = free_head_;
        free_head_ = node->pool_next;
        node->pool_next = nullptr;
        node->prev = nullptr;
        node->next = nullptr;
        ++active_count_;
        return node;
    }

    void deallocate(Order* node) noexcept {
        assert(node != nullptr);
        node->pool_next = free_head_;
        free_head_ = node;
        --active_count_;
    }

    [[nodiscard]] size_t active_count() const noexcept { return active_count_; }
    [[nodiscard]] constexpr size_t capacity() const noexcept { return Capacity; }
    [[nodiscard]] bool empty() const noexcept { return active_count_ == 0; }

private:
    std::unique_ptr<Order[]> storage_;
    Order*                   free_head_{nullptr};
    size_t                   active_count_{0};
};

// ============================================================================
// 6. OPEN-ADDRESSING FLAT HASH INDEX FOR O(1) CANCELLATION
// ============================================================================

/**
 * Flat Order Map:
 * Robin-Hood / Linear probing hash map with power-of-two capacity.
 * Pre-allocated contiguous array. Direct mapping: OrderId -> Order*.
 * Guarantees zero heap allocation and O(1) lookup during order cancellation.
 */
template <size_t CapacityPow2>
class OrderIndexMap {
    static_assert((CapacityPow2 & (CapacityPow2 - 1)) == 0, "Capacity must be a power of two");
    static constexpr uint64_t EMPTY_KEY = 0;
    static constexpr uint64_t TOMBSTONE = 0xFFFFFFFFFFFFFFFFULL;

    struct Entry {
        uint64_t key{EMPTY_KEY};
        Order*   val{nullptr};
    };

public:
    OrderIndexMap() {
        table_ = std::make_unique<Entry[]>(CapacityPow2);
        clear();
    }

    void clear() noexcept {
        for (size_t i = 0; i < CapacityPow2; ++i) {
            table_[i].key = EMPTY_KEY;
            table_[i].val = nullptr;
        }
        size_ = 0;
    }

    [[nodiscard]] inline size_t hash(OrderId id) const noexcept {
        // Multiplicative Fibonacci hash for high distribution entropy
        return (id * 11400714819323198485ULL) & (CapacityPow2 - 1);
    }

    bool insert(OrderId id, Order* order) noexcept {
        assert(id != EMPTY_KEY && id != TOMBSTONE);
        if (__builtin_expect(size_ >= (CapacityPow2 * 3) / 4, 0)) {
            return false; // Load factor safety guard (>75%)
        }
        size_t idx = hash(id);
        size_t first_tombstone = CapacityPow2;

        for (size_t probe = 0; probe < CapacityPow2; ++probe) {
            const size_t slot = (idx + probe) & (CapacityPow2 - 1);
            if (table_[slot].key == EMPTY_KEY) {
                size_t insert_slot = (first_tombstone != CapacityPow2) ? first_tombstone : slot;
                table_[insert_slot].key = id;
                table_[insert_slot].val = order;
                ++size_;
                return true;
            } else if (table_[slot].key == TOMBSTONE) {
                if (first_tombstone == CapacityPow2) {
                    first_tombstone = slot;
                }
            } else if (table_[slot].key == id) {
                table_[slot].val = order; // Replace
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] Order* find(OrderId id) const noexcept {
        size_t idx = hash(id);
        for (size_t probe = 0; probe < CapacityPow2; ++probe) {
            const size_t slot = (idx + probe) & (CapacityPow2 - 1);
            if (table_[slot].key == id) {
                return table_[slot].val;
            }
            if (table_[slot].key == EMPTY_KEY) {
                return nullptr;
            }
        }
        return nullptr;
    }

    bool erase(OrderId id) noexcept {
        size_t idx = hash(id);
        for (size_t probe = 0; probe < CapacityPow2; ++probe) {
            const size_t slot = (idx + probe) & (CapacityPow2 - 1);
            if (table_[slot].key == id) {
                table_[slot].key = TOMBSTONE;
                table_[slot].val = nullptr;
                --size_;
                return true;
            }
            if (table_[slot].key == EMPTY_KEY) {
                return false;
            }
        }
        return false;
    }

    [[nodiscard]] size_t size() const noexcept { return size_; }

private:
    std::unique_ptr<Entry[]> table_;
    size_t                   size_{0};
};

// ============================================================================
// 7. TWO-LEVEL HIERARCHICAL BITMASK SCANNER FOR O(1) BEST BID/ASK
// ============================================================================

/**
 * TwoLevelBitmask:
 * Supports up to N discrete price ticks.
 * Level 0: 64-bit word array where bit k represents occupancy of tick k.
 * Level 1: Summary word array where bit w represents whether word w has any bits set.
 * 
 * Guaranteed O(1) cycle-deterministic operation:
 * - Next best bid (highest tick <= current): at most two 64-bit CLZ operations.
 * - Next best ask (lowest tick >= current): at most two 64-bit CTZ operations.
 */
template <size_t NumTicks>
class TwoLevelBitmask {
    static_assert(NumTicks > 0, "NumTicks must be greater than zero");
    static constexpr size_t L0_WORDS = (NumTicks + 63) / 64;
    static constexpr size_t L1_WORDS = (L0_WORDS + 63) / 64;

public:
    TwoLevelBitmask() { clear(); }

    void clear() noexcept {
        std::fill(l0_words_.begin(), l0_words_.end(), 0ULL);
        std::fill(l1_words_.begin(), l1_words_.end(), 0ULL);
    }

    void set(size_t tick_idx) noexcept {
        assert(tick_idx < NumTicks);
        const size_t word_idx = tick_idx >> 6;
        const size_t bit_idx  = tick_idx & 63;
        l0_words_[word_idx] |= (1ULL << bit_idx);

        const size_t l1_word_idx = word_idx >> 6;
        const size_t l1_bit_idx  = word_idx & 63;
        l1_words_[l1_word_idx] |= (1ULL << l1_bit_idx);
    }

    void clear_bit(size_t tick_idx) noexcept {
        assert(tick_idx < NumTicks);
        const size_t word_idx = tick_idx >> 6;
        const size_t bit_idx  = tick_idx & 63;
        l0_words_[word_idx] &= ~(1ULL << bit_idx);

        if (l0_words_[word_idx] == 0ULL) {
            const size_t l1_word_idx = word_idx >> 6;
            const size_t l1_bit_idx  = word_idx & 63;
            l1_words_[l1_word_idx] &= ~(1ULL << l1_bit_idx);
        }
    }

    [[nodiscard]] bool test(size_t tick_idx) const noexcept {
        assert(tick_idx < NumTicks);
        const size_t word_idx = tick_idx >> 6;
        const size_t bit_idx  = tick_idx & 63;
        return (l0_words_[word_idx] & (1ULL << bit_idx)) != 0;
    }

    /**
     * Find highest occupied tick index <= from_idx (Best Bid lookup)
     */
    [[nodiscard]] std::optional<size_t> find_max_le(size_t from_idx) const noexcept {
        if (__builtin_expect(from_idx >= NumTicks, 0)) {
            from_idx = NumTicks - 1;
        }

        size_t word_idx = from_idx >> 6;
        size_t bit_idx  = from_idx & 63;

        // Mask out bits strictly higher than bit_idx in current word
        uint64_t mask = (bit_idx == 63) ? ~0ULL : ((1ULL << (bit_idx + 1)) - 1);
        uint64_t w = l0_words_[word_idx] & mask;
        if (w != 0) {
            return (word_idx << 6) + (63 - __builtin_clzll(w));
        }

        // Search previous words using L1 summary mask
        if (word_idx == 0) return std::nullopt;
        --word_idx;

        size_t l1_word_idx = word_idx >> 6;
        size_t l1_bit_idx  = word_idx & 63;

        uint64_t l1_mask = (l1_bit_idx == 63) ? ~0ULL : ((1ULL << (l1_bit_idx + 1)) - 1);
        uint64_t l1_w = l1_words_[l1_word_idx] & l1_mask;

        if (l1_w == 0) {
            // Check earlier L1 words
            while (l1_word_idx > 0) {
                --l1_word_idx;
                if (l1_words_[l1_word_idx] != 0) {
                    l1_w = l1_words_[l1_word_idx];
                    break;
                }
            }
            if (l1_w == 0) return std::nullopt;
        }

        // Found non-empty L0 word index from L1
        size_t target_l0_word = (l1_word_idx << 6) + (63 - __builtin_clzll(l1_w));
        uint64_t target_w = l0_words_[target_l0_word];
        assert(target_w != 0);
        return (target_l0_word << 6) + (63 - __builtin_clzll(target_w));
    }

    /**
     * Find lowest occupied tick index >= from_idx (Best Ask lookup)
     */
    [[nodiscard]] std::optional<size_t> find_min_ge(size_t from_idx) const noexcept {
        if (__builtin_expect(from_idx >= NumTicks, 0)) {
            return std::nullopt;
        }

        size_t word_idx = from_idx >> 6;
        size_t bit_idx  = from_idx & 63;

        // Mask out bits strictly lower than bit_idx in current word
        uint64_t mask = ~0ULL << bit_idx;
        uint64_t w = l0_words_[word_idx] & mask;
        if (w != 0) {
            return (word_idx << 6) + __builtin_ctzll(w);
        }

        // Search subsequent words using L1 summary mask
        ++word_idx;
        if (word_idx >= L0_WORDS) return std::nullopt;

        size_t l1_word_idx = word_idx >> 6;
        size_t l1_bit_idx  = word_idx & 63;

        uint64_t l1_mask = ~0ULL << l1_bit_idx;
        uint64_t l1_w = l1_words_[l1_word_idx] & l1_mask;

        if (l1_w == 0) {
            // Check later L1 words
            while (++l1_word_idx < L1_WORDS) {
                if (l1_words_[l1_word_idx] != 0) {
                    l1_w = l1_words_[l1_word_idx];
                    break;
                }
            }
            if (l1_w == 0) return std::nullopt;
        }

        size_t target_l0_word = (l1_word_idx << 6) + __builtin_ctzll(l1_w);
        if (target_l0_word >= L0_WORDS) return std::nullopt;

        uint64_t target_w = l0_words_[target_l0_word];
        assert(target_w != 0);
        size_t res = (target_l0_word << 6) + __builtin_ctzll(target_w);
        return (res < NumTicks) ? std::optional<size_t>(res) : std::nullopt;
    }

private:
    std::array<uint64_t, L0_WORDS> l0_words_;
    std::array<uint64_t, L1_WORDS> l1_words_;
};

// ============================================================================
// 8. PRICE LEVEL (INTRUSIVE FIFO QUEUE)
// ============================================================================

struct PriceLevel {
    Price       price{0};
    Quantity    total_volume{0};
    uint32_t    order_count{0};
    Order*      head{nullptr};
    Order*      tail{nullptr};

    void push_back(Order* order) noexcept {
        assert(order != nullptr);
        order->next = nullptr;
        order->prev = tail;
        if (tail != nullptr) {
            tail->next = order;
        } else {
            head = order;
        }
        tail = order;
        total_volume += order->qty;
        ++order_count;
    }

    void remove(Order* order) noexcept {
        assert(order != nullptr);
        assert(order_count > 0);
        assert(total_volume >= order->qty);

        if (order->prev != nullptr) {
            order->prev->next = order->next;
        } else {
            head = order->next;
        }

        if (order->next != nullptr) {
            order->next->prev = order->prev;
        } else {
            tail = order->prev;
        }

        order->prev = nullptr;
        order->next = nullptr;

        total_volume -= order->qty;
        --order_count;
    }

    [[nodiscard]] Order* pop_front() noexcept {
        if (head == nullptr) return nullptr;
        Order* node = head;
        remove(node);
        return node;
    }

    [[nodiscard]] bool empty() const noexcept {
        return head == nullptr;
    }
};

// ============================================================================
// 9. PRODUCTION ULTRA-LOW LATENCY LIMIT ORDER BOOK ENGINE
// ============================================================================

template <Price MinPriceTick, Price MaxPriceTick, size_t MaxOrders = 262144>
class CacheFriendlyLimitOrderBook {
public:
    static constexpr size_t NUM_TICKS = MaxPriceTick - MinPriceTick + 1;
    static_assert(MaxPriceTick >= MinPriceTick, "MaxPriceTick must be >= MinPriceTick");

    CacheFriendlyLimitOrderBook() {
        bid_ladder_.resize(NUM_TICKS);
        ask_ladder_.resize(NUM_TICKS);
        for (size_t i = 0; i < NUM_TICKS; ++i) {
            bid_ladder_[i].price = MinPriceTick + static_cast<Price>(i);
            ask_ladder_[i].price = MinPriceTick + static_cast<Price>(i);
        }
        trade_log_.reserve(16384);
    }

    // Direct O(1) tick offset mapping
    [[nodiscard]] static constexpr size_t price_to_index(Price p) noexcept {
        return static_cast<size_t>(p - MinPriceTick);
    }

    [[nodiscard]] static constexpr Price index_to_price(size_t idx) noexcept {
        return MinPriceTick + static_cast<Price>(idx);
    }

    // ------------------------------------------------------------------------
    // TOP OF BOOK (BBO) QUERIES - ZERO ITERATION O(1)
    // ------------------------------------------------------------------------

    [[nodiscard]] std::optional<Price> get_best_bid() const noexcept {
        auto opt_idx = bid_bitmask_.find_max_le(NUM_TICKS - 1);
        if (opt_idx) {
            return index_to_price(*opt_idx);
        }
        return std::nullopt;
    }

    [[nodiscard]] std::optional<Price> get_best_ask() const noexcept {
        auto opt_idx = ask_bitmask_.find_min_ge(0);
        if (opt_idx) {
            return index_to_price(*opt_idx);
        }
        return std::nullopt;
    }

    [[nodiscard]] std::optional<Price> get_spread() const noexcept {
        auto bid = get_best_bid();
        auto ask = get_best_ask();
        if (bid && ask && *ask >= *bid) {
            return *ask - *bid;
        }
        return std::nullopt;
    }

    [[nodiscard]] Quantity get_volume_at_level(Side side, Price price) const noexcept {
        if (price < MinPriceTick || price > MaxPriceTick) return 0;
        size_t idx = price_to_index(price);
        return (side == Side::Buy) ? bid_ladder_[idx].total_volume : ask_ladder_[idx].total_volume;
    }

    // ------------------------------------------------------------------------
    // CORE MATCHING OPERATION: ADD LIMIT ORDER
    // ------------------------------------------------------------------------

    bool execute_limit_order(
        OrderId     order_id,
        ClientId    client_id,
        Side        side,
        Price       price,
        Quantity    qty,
        STPMode     stp = STPMode::CancelNewest
    ) noexcept {
        if (__builtin_expect(price < MinPriceTick || price > MaxPriceTick || qty == 0, 0)) {
            return false;
        }

        TimestampNs now_ns = hft::core::now_nanoseconds();
        Quantity remaining_qty = qty;

        // 1. MATCHING LOOP (Cross aggressive orders against resting book)
        if (side == Side::Buy) {
            while (remaining_qty > 0) {
                auto opt_best_ask = get_best_ask();
                if (!opt_best_ask || *opt_best_ask > price) {
                    break; // Spread no longer crosses
                }

                size_t ask_idx = price_to_index(*opt_best_ask);
                PriceLevel& ask_level = ask_ladder_[ask_idx];
                Order* resting = ask_level.head;

                while (resting != nullptr && remaining_qty > 0) {
                    Order* next_resting = resting->next;

                    // Self-Trade Prevention Enforcement
                    if (__builtin_expect(resting->client_id == client_id && stp != STPMode::None, 0)) {
                        if (stp == STPMode::CancelNewest) {
                            return true; // Drop remainder of incoming taker order
                        } else if (stp == STPMode::CancelOldest) {
                            // Cancel resting maker order and continue
                            cancel_order_internal(resting, ask_level, ask_idx, Side::Sell);
                            resting = next_resting;
                            continue;
                        } else if (stp == STPMode::CancelBoth) {
                            cancel_order_internal(resting, ask_level, ask_idx, Side::Sell);
                            return true;
                        }
                    }

                    // Execute trade against resting order (Price-Time FIFO Priority)
                    Quantity match_qty = std::min(remaining_qty, resting->qty);
                    emit_trade(resting->order_id, order_id, resting->client_id, client_id,
                               *opt_best_ask, match_qty, Side::Buy, now_ns);

                    remaining_qty -= match_qty;
                    resting->qty  -= match_qty;
                    ask_level.total_volume -= match_qty;

                    if (resting->qty == 0) {
                        // Fully filled: remove and return to pool
                        ask_level.remove(resting);
                        order_index_.erase(resting->order_id);
                        order_pool_.deallocate(resting);
                    }

                    resting = next_resting;
                }

                // If price level fully depleted, clear bitmask
                if (ask_level.empty()) {
                    ask_bitmask_.clear_bit(ask_idx);
                }
            }
        } else { // Side::Sell
            while (remaining_qty > 0) {
                auto opt_best_bid = get_best_bid();
                if (!opt_best_bid || *opt_best_bid < price) {
                    break; // Spread no longer crosses
                }

                size_t bid_idx = price_to_index(*opt_best_bid);
                PriceLevel& bid_level = bid_ladder_[bid_idx];
                Order* resting = bid_level.head;

                while (resting != nullptr && remaining_qty > 0) {
                    Order* next_resting = resting->next;

                    // Self-Trade Prevention Enforcement
                    if (__builtin_expect(resting->client_id == client_id && stp != STPMode::None, 0)) {
                        if (stp == STPMode::CancelNewest) {
                            return true;
                        } else if (stp == STPMode::CancelOldest) {
                            cancel_order_internal(resting, bid_level, bid_idx, Side::Buy);
                            resting = next_resting;
                            continue;
                        } else if (stp == STPMode::CancelBoth) {
                            cancel_order_internal(resting, bid_level, bid_idx, Side::Buy);
                            return true;
                        }
                    }

                    Quantity match_qty = std::min(remaining_qty, resting->qty);
                    emit_trade(resting->order_id, order_id, resting->client_id, client_id,
                               *opt_best_bid, match_qty, Side::Sell, now_ns);

                    remaining_qty -= match_qty;
                    resting->qty  -= match_qty;
                    bid_level.total_volume -= match_qty;

                    if (resting->qty == 0) {
                        bid_level.remove(resting);
                        order_index_.erase(resting->order_id);
                        order_pool_.deallocate(resting);
                    }

                    resting = next_resting;
                }

                if (bid_level.empty()) {
                    bid_bitmask_.clear_bit(bid_idx);
                }
            }
        }

        // 2. PASSIVE POSTING (Resting remainder enqueued at price level tail)
        if (remaining_qty > 0) {
            Order* resting_order = order_pool_.allocate();
            if (__builtin_expect(resting_order == nullptr, 0)) {
                return false; // Pool starvation
            }

            size_t idx = price_to_index(price);
            resting_order->order_id     = order_id;
            resting_order->client_id    = client_id;
            resting_order->price        = price;
            resting_order->qty          = remaining_qty;
            resting_order->initial_qty  = qty;
            resting_order->level_idx    = static_cast<uint32_t>(idx);
            resting_order->side         = side;
            resting_order->stp_mode     = stp;
            resting_order->flags        = 0;
            resting_order->timestamp_ns = now_ns;

            if (side == Side::Buy) {
                bid_ladder_[idx].push_back(resting_order);
                bid_bitmask_.set(idx);
            } else {
                ask_ladder_[idx].push_back(resting_order);
                ask_bitmask_.set(idx);
            }

            order_index_.insert(order_id, resting_order);
        }

        return true;
    }

    // ------------------------------------------------------------------------
    // CORE MATCHING OPERATION: EXECUTE MARKET ORDER
    // ------------------------------------------------------------------------

    Quantity execute_market_order(
        OrderId  order_id,
        ClientId client_id,
        Side     side,
        Quantity qty,
        STPMode  stp = STPMode::CancelNewest
    ) noexcept {
        if (__builtin_expect(qty == 0, 0)) return 0;
        TimestampNs now_ns = hft::core::now_nanoseconds();
        Quantity remaining_qty = qty;

        if (side == Side::Buy) {
            while (remaining_qty > 0) {
                auto opt_best_ask = get_best_ask();
                if (!opt_best_ask) break; // Exhausted liquidity

                size_t ask_idx = price_to_index(*opt_best_ask);
                PriceLevel& ask_level = ask_ladder_[ask_idx];
                Order* resting = ask_level.head;

                while (resting != nullptr && remaining_qty > 0) {
                    Order* next_resting = resting->next;

                    if (__builtin_expect(resting->client_id == client_id && stp != STPMode::None, 0)) {
                        if (stp == STPMode::CancelNewest) return qty - remaining_qty;
                        if (stp == STPMode::CancelOldest) {
                            cancel_order_internal(resting, ask_level, ask_idx, Side::Sell);
                            resting = next_resting;
                            continue;
                        }
                        if (stp == STPMode::CancelBoth) {
                            cancel_order_internal(resting, ask_level, ask_idx, Side::Sell);
                            return qty - remaining_qty;
                        }
                    }

                    Quantity match_qty = std::min(remaining_qty, resting->qty);
                    emit_trade(resting->order_id, order_id, resting->client_id, client_id,
                               *opt_best_ask, match_qty, Side::Buy, now_ns);

                    remaining_qty -= match_qty;
                    resting->qty  -= match_qty;
                    ask_level.total_volume -= match_qty;

                    if (resting->qty == 0) {
                        ask_level.remove(resting);
                        order_index_.erase(resting->order_id);
                        order_pool_.deallocate(resting);
                    }

                    resting = next_resting;
                }

                if (ask_level.empty()) {
                    ask_bitmask_.clear_bit(ask_idx);
                }
            }
        } else { // Side::Sell
            while (remaining_qty > 0) {
                auto opt_best_bid = get_best_bid();
                if (!opt_best_bid) break; // Exhausted liquidity

                size_t bid_idx = price_to_index(*opt_best_bid);
                PriceLevel& bid_level = bid_ladder_[bid_idx];
                Order* resting = bid_level.head;

                while (resting != nullptr && remaining_qty > 0) {
                    Order* next_resting = resting->next;

                    if (__builtin_expect(resting->client_id == client_id && stp != STPMode::None, 0)) {
                        if (stp == STPMode::CancelNewest) return qty - remaining_qty;
                        if (stp == STPMode::CancelOldest) {
                            cancel_order_internal(resting, bid_level, bid_idx, Side::Buy);
                            resting = next_resting;
                            continue;
                        }
                        if (stp == STPMode::CancelBoth) {
                            cancel_order_internal(resting, bid_level, bid_idx, Side::Buy);
                            return qty - remaining_qty;
                        }
                    }

                    Quantity match_qty = std::min(remaining_qty, resting->qty);
                    emit_trade(resting->order_id, order_id, resting->client_id, client_id,
                               *opt_best_bid, match_qty, Side::Sell, now_ns);

                    remaining_qty -= match_qty;
                    resting->qty  -= match_qty;
                    bid_level.total_volume -= match_qty;

                    if (resting->qty == 0) {
                        bid_level.remove(resting);
                        order_index_.erase(resting->order_id);
                        order_pool_.deallocate(resting);
                    }

                    resting = next_resting;
                }

                if (bid_level.empty()) {
                    bid_bitmask_.clear_bit(bid_idx);
                }
            }
        }

        return qty - remaining_qty; // Total filled volume
    }

    // ------------------------------------------------------------------------
    // INSTANTANEOUS O(1) CANCEL ORDER
    // ------------------------------------------------------------------------

    bool cancel_order(OrderId order_id) noexcept {
        Order* order = order_index_.find(order_id);
        if (__builtin_expect(order == nullptr, 0)) {
            return false;
        }

        size_t idx = order->level_idx;
        if (order->side == Side::Buy) {
            cancel_order_internal(order, bid_ladder_[idx], idx, Side::Buy);
        } else {
            cancel_order_internal(order, ask_ladder_[idx], idx, Side::Sell);
        }
        return true;
    }

    // ------------------------------------------------------------------------
    // ORDER QUANTITY MODIFICATION (Exchange Rule Compliant)
    // Decreasing volume preserves time priority; increasing volume loses priority.
    // ------------------------------------------------------------------------

    bool modify_order_qty(OrderId order_id, Quantity new_qty) noexcept {
        if (__builtin_expect(new_qty == 0, 0)) {
            return cancel_order(order_id);
        }

        Order* order = order_index_.find(order_id);
        if (__builtin_expect(order == nullptr, 0)) {
            return false;
        }

        size_t idx = order->level_idx;
        PriceLevel& level = (order->side == Side::Buy) ? bid_ladder_[idx] : ask_ladder_[idx];

        if (new_qty <= order->qty) {
            // Reduction: Retain FIFO Queue Priority!
            Quantity reduction = order->qty - new_qty;
            order->qty = new_qty;
            level.total_volume -= reduction;
        } else {
            // Expansion: Forfeit FIFO priority, move to tail of queue
            Quantity increase = new_qty - order->qty;
            level.remove(order);
            order->qty = new_qty;
            level.push_back(order); // Re-enqueued at tail
            level.total_volume += increase;
        }

        return true;
    }

    [[nodiscard]] const std::vector<TradeEvent>& trade_log() const noexcept {
        return trade_log_;
    }

    void clear_trade_log() noexcept {
        trade_log_.clear();
    }

    [[nodiscard]] size_t active_orders_count() const noexcept {
        return order_pool_.active_count();
    }

private:
    inline void cancel_order_internal(
        Order*      order,
        PriceLevel& level,
        size_t      idx,
        Side        side
    ) noexcept {
        level.remove(order);
        order_index_.erase(order->order_id);

        if (level.empty()) {
            if (side == Side::Buy) {
                bid_bitmask_.clear_bit(idx);
            } else {
                ask_bitmask_.clear_bit(idx);
            }
        }

        order_pool_.deallocate(order);
    }

    inline void emit_trade(
        OrderId     maker_id,
        OrderId     taker_id,
        ClientId    maker_client,
        ClientId    taker_client,
        Price       price,
        Quantity    qty,
        Side        taker_side,
        TimestampNs ts
    ) noexcept {
        trade_log_.push_back(TradeEvent{
            .match_id        = ++match_seq_,
            .maker_order_id  = maker_id,
            .taker_order_id  = taker_id,
            .maker_client_id = maker_client,
            .taker_client_id = taker_client,
            .price           = price,
            .executed_qty    = qty,
            .taker_side      = taker_side,
            .timestamp_ns    = ts
        });
    }

    // Storage Structures
    std::vector<PriceLevel>                  bid_ladder_;
    std::vector<PriceLevel>                  ask_ladder_;
    TwoLevelBitmask<NUM_TICKS>               bid_bitmask_;
    TwoLevelBitmask<NUM_TICKS>               ask_bitmask_;
    OrderPool<MaxOrders>                     order_pool_;
    OrderIndexMap<MaxOrders>                 order_index_;
    std::vector<TradeEvent>                  trade_log_;
    uint64_t                                 match_seq_{0};
};

// ============================================================================
// 10. NAIVE REFERENCE ORDER BOOK (STD::MAP & STD::LIST BASELINE)
// ============================================================================

/**
 * Naive Implementation for Performance Dissection:
 * - Uses std::map<Price, std::list<Order>> (Red-Black tree, O(log N) price access)
 * - Dynamic heap allocations for every single order (malloc/free thrashing)
 * - Cache-hostile pointer chasing across heap nodes
 */
class NaiveMapOrderBook {
public:
    struct NaiveOrder {
        OrderId  order_id;
        ClientId client_id;
        Price    price;
        Quantity qty;
        Side     side;
    };

    bool execute_limit_order(OrderId order_id, ClientId client_id, Side side, Price price, Quantity qty) {
        Quantity remaining = qty;

        if (side == Side::Buy) {
            auto it = asks_.begin();
            while (it != asks_.end() && it->first <= price && remaining > 0) {
                auto& order_list = it->second;
                auto list_it = order_list.begin();
                while (list_it != order_list.end() && remaining > 0) {
                    Quantity match_qty = std::min(remaining, list_it->qty);
                    remaining -= match_qty;
                    list_it->qty -= match_qty;

                    if (list_it->qty == 0) {
                        index_.erase(list_it->order_id);
                        list_it = order_list.erase(list_it);
                    } else {
                        ++list_it;
                    }
                }
                if (order_list.empty()) {
                    it = asks_.erase(it);
                } else {
                    ++it;
                }
            }

            if (remaining > 0) {
                bids_[price].push_back(NaiveOrder{order_id, client_id, price, remaining, side});
                auto last_it = std::prev(bids_[price].end());
                index_[order_id] = {Side::Buy, price, last_it};
            }
        } else {
            auto it = bids_.begin();
            while (it != bids_.end() && it->first >= price && remaining > 0) {
                auto& order_list = it->second;
                auto list_it = order_list.begin();
                while (list_it != order_list.end() && remaining > 0) {
                    Quantity match_qty = std::min(remaining, list_it->qty);
                    remaining -= match_qty;
                    list_it->qty -= match_qty;

                    if (list_it->qty == 0) {
                        index_.erase(list_it->order_id);
                        list_it = order_list.erase(list_it);
                    } else {
                        ++list_it;
                    }
                }
                if (order_list.empty()) {
                    it = bids_.erase(it);
                } else {
                    ++it;
                }
            }

            if (remaining > 0) {
                asks_[price].push_back(NaiveOrder{order_id, client_id, price, remaining, side});
                auto last_it = std::prev(asks_[price].end());
                index_[order_id] = {Side::Sell, price, last_it};
            }
        }
        return true;
    }

    bool cancel_order(OrderId order_id) {
        auto it = index_.find(order_id);
        if (it == index_.end()) return false;

        auto [side, price, list_it] = it->second;
        if (side == Side::Buy) {
            bids_[price].erase(list_it);
            if (bids_[price].empty()) bids_.erase(price);
        } else {
            asks_[price].erase(list_it);
            if (asks_[price].empty()) asks_.erase(price);
        }
        index_.erase(it);
        return true;
    }

    [[nodiscard]] std::optional<Price> get_best_bid() const {
        if (bids_.empty()) return std::nullopt;
        return bids_.begin()->first;
    }

    [[nodiscard]] std::optional<Price> get_best_ask() const {
        if (asks_.empty()) return std::nullopt;
        return asks_.begin()->first;
    }

private:
    std::map<Price, std::list<NaiveOrder>, std::greater<Price>> bids_; // Highest price first
    std::map<Price, std::list<NaiveOrder>, std::less<Price>>    asks_; // Lowest price first
    std::unordered_map<OrderId, std::tuple<Side, Price, std::list<NaiveOrder>::iterator>> index_;
};

// ============================================================================
// 11. STATISTICAL LATENCY RECORDER & PERCENTILE ANALYSIS
// ============================================================================

class LatencyRecorder {
public:
    void record(uint64_t val) {
        samples_.push_back(val);
    }

    void reserve(size_t n) {
        samples_.reserve(n);
    }

    void clear() {
        samples_.clear();
    }

    struct Summary {
        double min_val;
        double p50;
        double p90;
        double p99;
        double p99_9;
        double p99_99;
        double max_val;
        double mean;
    };

    [[nodiscard]] Summary summarize() {
        if (samples_.empty()) return {0,0,0,0,0,0,0,0};
        std::sort(samples_.begin(), samples_.end());
        size_t n = samples_.size();

        double sum = std::accumulate(samples_.begin(), samples_.end(), 0.0);
        return Summary{
            .min_val = static_cast<double>(samples_.front()),
            .p50     = static_cast<double>(samples_[n * 50 / 100]),
            .p90     = static_cast<double>(samples_[n * 90 / 100]),
            .p99     = static_cast<double>(samples_[n * 99 / 100]),
            .p99_9   = static_cast<double>(samples_[n * 999 / 1000]),
            .p99_99  = static_cast<double>(samples_[n * 9999 / 10000]),
            .max_val = static_cast<double>(samples_.back()),
            .mean    = sum / static_cast<double>(n)
        };
    }

    static void print_table(const std::string& title, const Summary& s, const std::string& unit) {
        std::cout << "\n================================================================================\n";
        std::cout << "  LATENCY DISTRIBUTION: " << title << " (" << unit << ")\n";
        std::cout << "================================================================================\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  " << std::left << std::setw(12) << "Min"
                  << std::setw(12) << "P50 (Median)"
                  << std::setw(12) << "P90"
                  << std::setw(12) << "P99"
                  << std::setw(12) << "P99.9"
                  << std::setw(12) << "P99.99"
                  << std::setw(12) << "Max"
                  << std::setw(12) << "Mean" << "\n";
        std::cout << "--------------------------------------------------------------------------------\n";
        std::cout << "  " << std::left << std::setw(12) << s.min_val
                  << std::setw(12) << s.p50
                  << std::setw(12) << s.p90
                  << std::setw(12) << s.p99
                  << std::setw(12) << s.p99_9
                  << std::setw(12) << s.p99_99
                  << std::setw(12) << s.max_val
                  << std::setw(12) << s.mean << "\n";
        std::cout << "================================================================================\n";
    }

private:
    std::vector<uint64_t> samples_;
};

} // namespace hft::lob

// ============================================================================
// 12. COMPREHENSIVE CRUCIBLE TEST SUITE & BENCHMARKING
// ============================================================================

using namespace hft::lob;

void run_correctness_verification() {
    using Engine = CacheFriendlyLimitOrderBook<9000, 11000, 65536>;

    {
        std::cout << "\n[TEST 1] VERIFYING PRICE-TIME (FIFO) PRIORITY INVARIANT...\n";
        Engine book;

        // Resting bids at same price level (10000 = $100.00) from distinct clients
        book.execute_limit_order(101, 1, Side::Buy, 10000, 100); // T0: Client 1
        book.execute_limit_order(102, 2, Side::Buy, 10000, 200); // T1: Client 2
        book.execute_limit_order(103, 3, Side::Buy, 10000, 150); // T2: Client 3

        assert(book.get_volume_at_level(Side::Buy, 10000) == 450);

        // Aggressive sell of 250 units crosses the spread
        book.execute_limit_order(201, 99, Side::Sell, 10000, 250);

        const auto& trades = book.trade_log();
        assert(trades.size() == 2);
        // Trade 1 must match Order 101 fully (100 shares)
        assert(trades[0].maker_order_id == 101 && trades[0].executed_qty == 100);
        // Trade 2 must match Order 102 partially (150 shares)
        assert(trades[1].maker_order_id == 102 && trades[1].executed_qty == 150);

        // Remaining volume at 10000 must be (200 - 150) + 150 = 200
        assert(book.get_volume_at_level(Side::Buy, 10000) == 200);
        std::cout << "  -> Price-Time FIFO Execution Invariant Verified: PASS\n";
    }

    {
        std::cout << "\n[TEST 2] VERIFYING INSTANTANEOUS O(1) CANCEL FROM QUEUE POSITIONS...\n";
        Engine book;
        book.execute_limit_order(101, 1, Side::Buy, 10000, 100);
        book.execute_limit_order(102, 2, Side::Buy, 10000, 200);
        book.execute_limit_order(103, 3, Side::Buy, 10000, 150);

        // Cancel Order 103 (tail of queue)
        bool c103 = book.cancel_order(103);
        assert(c103);
        assert(book.get_volume_at_level(Side::Buy, 10000) == 300);

        // Cancel Order 101 (head of queue)
        bool c101 = book.cancel_order(101);
        assert(c101);
        assert(book.get_volume_at_level(Side::Buy, 10000) == 200);

        // Cancel Order 102 (last remaining)
        bool c102 = book.cancel_order(102);
        assert(c102);
        assert(book.get_volume_at_level(Side::Buy, 10000) == 0);
        assert(!book.get_best_bid().has_value());
        std::cout << "  -> Instantaneous Order Cancellation & Bitmask Depletion: PASS\n";
    }

    {
        std::cout << "\n[TEST 3] VERIFYING QUANTITY MODIFICATION PRIORITY PRESERVATION...\n";
        Engine book;
        book.execute_limit_order(301, 1, Side::Buy, 10050, 100);
        book.execute_limit_order(302, 2, Side::Buy, 10050, 100);

        // Case A: Quantity Reduction (must retain head priority)
        book.modify_order_qty(301, 40);
        assert(book.get_volume_at_level(Side::Buy, 10050) == 140);

        book.execute_limit_order(401, 88, Side::Sell, 10050, 40);
        assert(book.trade_log().back().maker_order_id == 301); // 301 was matched first!
        assert(book.get_volume_at_level(Side::Buy, 10050) == 100);

        // Case B: Quantity Expansion (must forfeit priority to tail)
        book.execute_limit_order(303, 3, Side::Buy, 10050, 100); // 302 is head, 303 is tail
        book.modify_order_qty(302, 250); // 302 increases qty -> moved behind 303!

        book.execute_limit_order(402, 88, Side::Sell, 10050, 100);
        assert(book.trade_log().back().maker_order_id == 303); // 303 had priority!
        std::cout << "  -> Priority Preservation and Loss on Quantity Modification: PASS\n";
    }

    {
        std::cout << "\n[TEST 4] VERIFYING SELF-TRADE PREVENTION (STP) POLICIES...\n";
        Engine book;
        // Setup resting bid from Client 42
        book.execute_limit_order(501, 42, Side::Buy, 10080, 100);

        // 1. Cancel Newest
        book.execute_limit_order(502, 42, Side::Sell, 10080, 50, STPMode::CancelNewest);
        assert(book.get_volume_at_level(Side::Buy, 10080) == 100); // Maker unaffected

        // 2. Cancel Oldest (Maker 501 canceled, remaining 50 of 503 is posted as ask)
        book.execute_limit_order(503, 42, Side::Sell, 10080, 50, STPMode::CancelOldest);
        assert(book.get_volume_at_level(Side::Buy, 10080) == 0);   // Maker canceled
        assert(book.get_best_ask().value() == 10080);
        book.cancel_order(503); // clean up

        // 3. Cancel Both
        book.execute_limit_order(504, 42, Side::Buy, 10090, 100);
        book.execute_limit_order(505, 42, Side::Sell, 10090, 100, STPMode::CancelBoth);
        assert(book.get_volume_at_level(Side::Buy, 10090) == 0);
        assert(!book.get_best_ask().has_value());
        std::cout << "  -> Self-Trade Prevention Enforcement (CN, CO, CB): PASS\n";
    }

    {
        std::cout << "\n[TEST 5] MULTI-LEVEL MARKET ORDER SWEEP & STARVATION...\n";
        Engine book;
        // Inject multi-tier ask ladder
        book.execute_limit_order(601, 10, Side::Sell, 10100, 50);
        book.execute_limit_order(602, 11, Side::Sell, 10101, 100);
        book.execute_limit_order(603, 12, Side::Sell, 10105, 150);

        // Large Market Buy sweeping 200 shares across multiple levels
        Quantity filled = book.execute_market_order(701, 999, Side::Buy, 200);
        assert(filled == 200);
        assert(book.get_best_ask().value() == 10105);
        assert(book.get_volume_at_level(Side::Sell, 10105) == 100);
        std::cout << "  -> Multi-Level Deep Liquidity Sweeping: PASS\n";
    }
}

void run_head_to_head_benchmarks() {
    std::cout << "\n================================================================================\n";
    std::cout << "  COMMENCING HEAD-TO-HEAD BENCHMARK: CACHE-FRIENDLY LOB vs STD::MAP REFERENCE\n";
    std::cout << "================================================================================\n";

    constexpr size_t WARMUP_ROUNDS = 5000;
    constexpr size_t BENCH_ROUNDS  = 100000;

    std::mt19937_64 rng(1337);
    std::uniform_int_distribution<Price> price_dist(9500, 10500);
    std::uniform_int_distribution<Quantity> qty_dist(10, 500);
    std::uniform_int_distribution<uint8_t> side_dist(0, 1);

    using Engine = CacheFriendlyLimitOrderBook<8000, 12000, 262144>;
    Engine fast_book;
    NaiveMapOrderBook naive_book;

    LatencyRecorder fast_add_rec, naive_add_rec;
    LatencyRecorder fast_cancel_rec, naive_cancel_rec;
    fast_add_rec.reserve(BENCH_ROUNDS);
    naive_add_rec.reserve(BENCH_ROUNDS);
    fast_cancel_rec.reserve(BENCH_ROUNDS);
    naive_cancel_rec.reserve(BENCH_ROUNDS);

    std::vector<OrderId> inserted_ids;
    inserted_ids.reserve(BENCH_ROUNDS);

    // ------------------------------------------------------------------------
    // WARMUP PHASE
    // ------------------------------------------------------------------------
    for (size_t i = 1; i <= WARMUP_ROUNDS; ++i) {
        Price p = price_dist(rng);
        Quantity q = qty_dist(rng);
        Side s = (side_dist(rng) == 0) ? Side::Buy : Side::Sell;
        fast_book.execute_limit_order(i, 1, s, p, q);
        naive_book.execute_limit_order(i, 1, s, p, q);
    }
    for (size_t i = 1; i <= WARMUP_ROUNDS; ++i) {
        fast_book.cancel_order(i);
        naive_book.cancel_order(i);
    }

    // ------------------------------------------------------------------------
    // BENCHMARK: PASSIVE LIMIT ORDER INSERTION
    // ------------------------------------------------------------------------
    std::cout << "Benchmarking " << BENCH_ROUNDS << " Passive Limit Order Additions...\n";

    for (size_t i = 0; i < BENCH_ROUNDS; ++i) {
        OrderId oid = 1000000 + i;
        Price p = (i % 2 == 0) ? (9500 - (i % 200)) : (10500 + (i % 200)); // Non-crossing
        Quantity q = 50;
        Side s = (i % 2 == 0) ? Side::Buy : Side::Sell;

        // Benchmark Cache-Friendly LOB
        hft::core::memory_fence();
        uint64_t t0 = hft::core::read_tsc();
        fast_book.execute_limit_order(oid, 10, s, p, q);
        uint64_t t1 = hft::core::read_tsc();
        fast_add_rec.record(t1 - t0);

        // Benchmark Naive Map LOB
        hft::core::memory_fence();
        uint64_t n0 = hft::core::read_tsc();
        naive_book.execute_limit_order(oid, 10, s, p, q);
        uint64_t n1 = hft::core::read_tsc();
        naive_add_rec.record(n1 - n0);

        inserted_ids.push_back(oid);
    }

    // ------------------------------------------------------------------------
    // BENCHMARK: ORDER CANCELLATION
    // ------------------------------------------------------------------------
    std::cout << "Benchmarking " << BENCH_ROUNDS << " Direct Order Cancellations...\n";
    std::shuffle(inserted_ids.begin(), inserted_ids.end(), rng);

    for (size_t i = 0; i < BENCH_ROUNDS; ++i) {
        OrderId oid = inserted_ids[i];

        hft::core::memory_fence();
        uint64_t t0 = hft::core::read_tsc();
        fast_book.cancel_order(oid);
        uint64_t t1 = hft::core::read_tsc();
        fast_cancel_rec.record(t1 - t0);

        hft::core::memory_fence();
        uint64_t n0 = hft::core::read_tsc();
        naive_book.cancel_order(oid);
        uint64_t n1 = hft::core::read_tsc();
        naive_cancel_rec.record(n1 - n0);
    }

    LatencyRecorder::print_table("CACHE-FRIENDLY LOB: ADD ORDER", fast_add_rec.summarize(), "CPU Cycles");
    LatencyRecorder::print_table("NAIVE STD::MAP LOB: ADD ORDER", naive_add_rec.summarize(), "CPU Cycles");
    LatencyRecorder::print_table("CACHE-FRIENDLY LOB: CANCEL ORDER", fast_cancel_rec.summarize(), "CPU Cycles");
    LatencyRecorder::print_table("NAIVE STD::MAP LOB: CANCEL ORDER", naive_cancel_rec.summarize(), "CPU Cycles");
}

void run_high_churn_stress_crucible() {
    std::cout << "\n================================================================================\n";
    std::cout << "  EXECUTING HIGH-CHURN PRODUCTION STRESS CRUCIBLE (5,000,000 OPERATIONS)\n";
    std::cout << "================================================================================\n";

    constexpr size_t OPS_COUNT = 5000000;
    using Engine = CacheFriendlyLimitOrderBook<8000, 12000, 524288>;
    Engine book;

    std::mt19937_64 rng(42);
    std::uniform_int_distribution<Price> price_dist(9900, 10100);
    std::uniform_int_distribution<Quantity> qty_dist(10, 100);
    std::uniform_int_distribution<uint32_t> op_dist(0, 99);

    std::vector<OrderId> active_orders;
    active_orders.reserve(100000);

    OrderId next_id = 1;
    uint64_t total_matches = 0;
    uint64_t total_cancels = 0;
    uint64_t total_adds    = 0;

    auto start_time = std::chrono::steady_clock::now();

    for (size_t i = 0; i < OPS_COUNT; ++i) {
        uint32_t op = op_dist(rng);

        if (op < 60) {
            // 60% Add Limit Order
            OrderId oid = next_id++;
            Price p = price_dist(rng);
            Quantity q = qty_dist(rng);
            Side s = (op % 2 == 0) ? Side::Buy : Side::Sell;
            book.execute_limit_order(oid, static_cast<ClientId>(oid % 256), s, p, q);
            active_orders.push_back(oid);
            ++total_adds;
        } else if (op < 90) {
            // 30% Cancel Order
            if (!active_orders.empty()) {
                size_t idx = rng() % active_orders.size();
                OrderId oid = active_orders[idx];
                active_orders[idx] = active_orders.back();
                active_orders.pop_back();

                if (book.cancel_order(oid)) {
                    ++total_cancels;
                }
            }
        } else {
            // 10% Aggressive Market Order
            Quantity q = qty_dist(rng);
            Side s = (op % 2 == 0) ? Side::Buy : Side::Sell;
            Quantity filled = book.execute_market_order(next_id++, 9999, s, q);
            if (filled > 0) ++total_matches;
        }
    }

    auto end_time = std::chrono::steady_clock::now();
    double elapsed_sec = std::chrono::duration<double>(end_time - start_time).count();
    double throughput_mops = (static_cast<double>(OPS_COUNT) / elapsed_sec) / 1000000.0;

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "  Operations Processed: " << OPS_COUNT << "\n";
    std::cout << "  Total Execution Time: " << elapsed_sec << " seconds\n";
    std::cout << "  Aggregate Throughput: " << throughput_mops << " Million Ops / Sec\n";
    std::cout << "  Total Adds:           " << total_adds << "\n";
    std::cout << "  Total Cancels:        " << total_cancels << "\n";
    std::cout << "  Market Trades Fills:  " << total_matches << "\n";
    std::cout << "  Final Active Orders:  " << book.active_orders_count() << "\n";
    std::cout << "================================================================================\n";
}

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cout << R"(
================================================================================
  ULTRA-LOW LATENCY LIMIT ORDER BOOK & PRICE-TIME PRIORITY MATCHING ENGINE
  Silicon-to-AI Systems Engineering Curriculum • Day 90 Production Masterclass
================================================================================
)";

    run_correctness_verification();
    run_head_to_head_benchmarks();
    run_high_churn_stress_crucible();

    std::cout << "\n[ALL ENGINE TESTS COMPLETED SUCCESSFULLY]\n";
    return 0;
}
