#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <unordered_map>
#include <map>
#include <memory>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <cassert>
#include <array>
#include <functional>
#include <optional>
#include <cstring>
#include <algorithm>

namespace crucible {

// ============================================================================
// 1. CRYPTOGRAPHIC PRIMITIVES: PURE C++20 SHA-256 IMPLEMENTATION
// ============================================================================
class SHA256 {
public:
    static constexpr size_t DIGEST_SIZE = 32;

    struct Digest {
        std::array<uint8_t, DIGEST_SIZE> bytes{};

        [[nodiscard]] std::string to_hex() const {
            std::ostringstream oss;
            for (uint8_t b : bytes) {
                oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
            }
            return oss.str();
        }

        bool operator==(const Digest& other) const {
            return bytes == other.bytes;
        }

        bool operator!=(const Digest& other) const {
            return !(*this == other);
        }
    };

    static Digest hash(std::string_view data) {
        SHA256 ctx;
        ctx.update(reinterpret_cast<const uint8_t*>(data.data()), data.size());
        return ctx.finalize();
    }

    static Digest hash(const uint8_t* data, size_t len) {
        SHA256 ctx;
        ctx.update(data, len);
        return ctx.finalize();
    }

    SHA256() { reset(); }

    void reset() {
        state_[0] = 0x6a09e667;
        state_[1] = 0xbb67ae85;
        state_[2] = 0x3c6ef372;
        state_[3] = 0xa54ff53a;
        state_[4] = 0x510e527f;
        state_[5] = 0x9b05688c;
        state_[6] = 0x1f83d9ab;
        state_[7] = 0x5be0cd19;
        count_ = 0;
        buffer_len_ = 0;
    }

    void update(const uint8_t* data, size_t len) {
        count_ += len;
        size_t offset = 0;
        if (buffer_len_ > 0) {
            size_t to_copy = std::min(len, 64 - buffer_len_);
            std::memcpy(buffer_.data() + buffer_len_, data, to_copy);
            buffer_len_ += to_copy;
            offset += to_copy;
            if (buffer_len_ == 64) {
                transform(buffer_.data());
                buffer_len_ = 0;
            }
        }
        while (offset + 64 <= len) {
            transform(data + offset);
            offset += 64;
        }
        if (offset < len) {
            std::memcpy(buffer_.data() + buffer_len_, data + offset, len - offset);
            buffer_len_ += (len - offset);
        }
    }

    Digest finalize() {
        uint64_t total_bits = count_ * 8;
        buffer_[buffer_len_++] = 0x80;
        if (buffer_len_ > 56) {
            std::memset(buffer_.data() + buffer_len_, 0, 64 - buffer_len_);
            transform(buffer_.data());
            buffer_len_ = 0;
        }
        std::memset(buffer_.data() + buffer_len_, 0, 56 - buffer_len_);
        for (int i = 7; i >= 0; --i) {
            buffer_[56 + (7 - i)] = static_cast<uint8_t>((total_bits >> (i * 8)) & 0xff);
        }
        transform(buffer_.data());

        Digest digest;
        for (int i = 0; i < 8; ++i) {
            digest.bytes[i * 4 + 0] = static_cast<uint8_t>((state_[i] >> 24) & 0xff);
            digest.bytes[i * 4 + 1] = static_cast<uint8_t>((state_[i] >> 16) & 0xff);
            digest.bytes[i * 4 + 2] = static_cast<uint8_t>((state_[i] >> 8) & 0xff);
            digest.bytes[i * 4 + 3] = static_cast<uint8_t>((state_[i] >> 0) & 0xff);
        }
        return digest;
    }

private:
    std::array<uint32_t, 8> state_{};
    uint64_t count_{0};
    std::array<uint8_t, 64> buffer_{};
    size_t buffer_len_{0};

    static inline uint32_t rotr(uint32_t x, uint32_t n) {
        return (x >> n) | (x << (32 - n));
    }
    static inline uint32_t choose(uint32_t e, uint32_t f, uint32_t g) {
        return (e & f) ^ (~e & g);
    }
    static inline uint32_t majority(uint32_t a, uint32_t b, uint32_t c) {
        return (a & b) ^ (a & c) ^ (b & c);
    }
    static inline uint32_t sig0(uint32_t x) {
        return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22);
    }
    static inline uint32_t sig1(uint32_t x) {
        return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25);
    }
    static inline uint32_t theta0(uint32_t x) {
        return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3);
    }
    static inline uint32_t theta1(uint32_t x) {
        return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
    }

    static const uint32_t K[64];

    void transform(const uint8_t* chunk) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(chunk[i * 4 + 0]) << 24) |
                   (static_cast<uint32_t>(chunk[i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(chunk[i * 4 + 2]) << 8) |
                   (static_cast<uint32_t>(chunk[i * 4 + 3]) << 0);
        }
        for (int i = 16; i < 64; ++i) {
            w[i] = theta1(w[i - 2]) + w[i - 7] + theta0(w[i - 15]) + w[i - 16];
        }

        uint32_t a = state_[0];
        uint32_t b = state_[1];
        uint32_t c = state_[2];
        uint32_t d = state_[3];
        uint32_t e = state_[4];
        uint32_t f = state_[5];
        uint32_t g = state_[6];
        uint32_t h = state_[7];

        for (int i = 0; i < 64; ++i) {
            uint32_t t1 = h + sig1(e) + choose(e, f, g) + K[i] + w[i];
            uint32_t t2 = sig0(a) + majority(a, b, c);
            h = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
        state_[4] += e;
        state_[5] += f;
        state_[6] += g;
        state_[7] += h;
    }
};

const uint32_t SHA256::K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

// ============================================================================
// 2. FIXED-POINT CURRENCY ARITHMETIC (64-BIT INTEGER MICROS)
// ============================================================================
class FixedPointAmount {
public:
    static constexpr int64_t SCALE = 1'000'000; // 6 decimal places (micros)

    constexpr FixedPointAmount() : micros_(0) {}
    constexpr explicit FixedPointAmount(int64_t micros) : micros_(micros) {}

    static FixedPointAmount from_cents(int64_t cents) {
        return FixedPointAmount(cents * 10'000);
    }

    static FixedPointAmount from_dollars_and_cents(int64_t dollars, int64_t cents) {
        int64_t sign = (dollars < 0 || cents < 0) ? -1 : 1;
        int64_t abs_d = std::abs(dollars);
        int64_t abs_c = std::abs(cents);
        return FixedPointAmount(sign * (abs_d * SCALE + abs_c * 10'000));
    }

    [[nodiscard]] constexpr int64_t raw_micros() const { return micros_; }

    [[nodiscard]] std::string to_string() const {
        int64_t val = micros_;
        bool neg = val < 0;
        if (neg) val = -val;
        int64_t whole = val / SCALE;
        int64_t frac = val % SCALE;
        std::ostringstream oss;
        if (neg) oss << "-";
        oss << whole << "." << std::setw(6) << std::setfill('0') << frac;
        return oss.str();
    }

    [[nodiscard]] std::string to_currency_display() const {
        int64_t val = micros_;
        bool neg = val < 0;
        if (neg) val = -val;
        int64_t whole = val / SCALE;
        int64_t cents = (val % SCALE) / 10'000;
        std::ostringstream oss;
        if (neg) oss << "-$";
        else oss << "$";
        oss << whole << "." << std::setw(2) << std::setfill('0') << cents;
        return oss.str();
    }

    constexpr FixedPointAmount operator+(const FixedPointAmount& o) const {
        return FixedPointAmount(micros_ + o.micros_);
    }
    constexpr FixedPointAmount operator-(const FixedPointAmount& o) const {
        return FixedPointAmount(micros_ - o.micros_);
    }
    FixedPointAmount& operator+=(const FixedPointAmount& o) {
        micros_ += o.micros_;
        return *this;
    }
    FixedPointAmount& operator-=(const FixedPointAmount& o) {
        micros_ -= o.micros_;
        return *this;
    }
    constexpr bool operator==(const FixedPointAmount& o) const { return micros_ == o.micros_; }
    constexpr bool operator!=(const FixedPointAmount& o) const { return micros_ != o.micros_; }
    constexpr bool operator<(const FixedPointAmount& o) const { return micros_ < o.micros_; }
    constexpr bool operator<=(const FixedPointAmount& o) const { return micros_ <= o.micros_; }
    constexpr bool operator>(const FixedPointAmount& o) const { return micros_ > o.micros_; }
    constexpr bool operator>=(const FixedPointAmount& o) const { return micros_ >= o.micros_; }

private:
    int64_t micros_{0};
};

// ============================================================================
// 3. FINANCIAL DOMAIN MODEL: DOUBLE-ENTRY BOOKKEEPING
// ============================================================================
enum class AccountType {
    ASSET,       // Normal Balance: DEBIT (Debit increases, Credit decreases)
    EXPENSE,     // Normal Balance: DEBIT (Debit increases, Credit decreases)
    LIABILITY,   // Normal Balance: CREDIT (Credit increases, Debit decreases)
    EQUITY,      // Normal Balance: CREDIT (Credit increases, Debit decreases)
    REVENUE      // Normal Balance: CREDIT (Credit increases, Debit decreases)
};

[[nodiscard]] inline const char* account_type_to_string(AccountType t) {
    switch (t) {
        case AccountType::ASSET:     return "ASSET";
        case AccountType::EXPENSE:   return "EXPENSE";
        case AccountType::LIABILITY: return "LIABILITY";
        case AccountType::EQUITY:    return "EQUITY";
        case AccountType::REVENUE:   return "REVENUE";
    }
    return "UNKNOWN";
}

enum class Direction {
    DEBIT,
    CREDIT
};

[[nodiscard]] inline const char* direction_to_string(Direction d) {
    return d == Direction::DEBIT ? "DEBIT" : "CREDIT";
}

struct TransactionLeg {
    std::string account_id;
    Direction direction;
    FixedPointAmount amount; // Must be strictly positive
};

class Account {
public:
    Account(std::string id, std::string name, AccountType type)
        : id_(std::move(id)), name_(std::move(name)), type_(type), balance_(0) {}

    [[nodiscard]] const std::string& id() const { return id_; }
    [[nodiscard]] const std::string& name() const { return name_; }
    [[nodiscard]] AccountType type() const { return type_; }

    [[nodiscard]] FixedPointAmount balance() const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return balance_;
    }

    [[nodiscard]] FixedPointAmount balance_unlocked() const {
        return balance_;
    }

    // Applies a leg update assuming caller already holds unique lock on mutex_
    FixedPointAmount apply_leg_unlocked(Direction dir, FixedPointAmount amt) {
        if (is_debit_normal()) {
            if (dir == Direction::DEBIT) {
                balance_ += amt;
            } else {
                balance_ -= amt;
            }
        } else {
            if (dir == Direction::CREDIT) {
                balance_ += amt;
            } else {
                balance_ -= amt;
            }
        }
        return balance_;
    }

    // Applies a leg update standalone (acquires unique lock)
    FixedPointAmount apply_leg(Direction dir, FixedPointAmount amt) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        return apply_leg_unlocked(dir, amt);
    }

    [[nodiscard]] bool is_debit_normal() const {
        return type_ == AccountType::ASSET || type_ == AccountType::EXPENSE;
    }

    std::shared_mutex& mutex() { return mutex_; }

private:
    std::string id_;
    std::string name_;
    AccountType type_;
    FixedPointAmount balance_;
    mutable std::shared_mutex mutex_;
};

// Journal entry represents an atomic, balanced multi-leg financial transaction
struct JournalEntry {
    uint64_t sequence_number{0};
    std::string transaction_id;
    std::string idempotency_key;
    uint64_t timestamp_ns{0};
    std::vector<TransactionLeg> legs;
    std::string prev_hash;
    std::string entry_hash;

    [[nodiscard]] std::string serialize_for_hash() const {
        std::ostringstream oss;
        oss << sequence_number << ":" << transaction_id << ":" << idempotency_key
            << ":" << timestamp_ns << ":" << prev_hash << ":";
        for (const auto& leg : legs) {
            oss << "[" << leg.account_id << "|"
                << direction_to_string(leg.direction) << "|"
                << leg.amount.raw_micros() << "]";
        }
        return oss.str();
    }
};

// ============================================================================
// 4. IDEMPOTENCY KEY ENGINE (IETF STANDARDIZED STATE MACHINE)
// ============================================================================
enum class IdempotencyState {
    STARTED,    // In-flight execution lock held
    EXECUTED,   // Successfully completed, response cached
    FAILED      // Terminal or non-retryable failure
};

struct IdempotencyRecord {
    std::string key;
    std::string payload_hash;
    IdempotencyState state{IdempotencyState::STARTED};
    uint64_t created_at_ns{0};
    uint64_t completed_at_ns{0};
    int http_status_code{0};
    std::string response_payload;
    std::string transaction_id;
};

enum class IdempotencyReservationResult {
    RESERVED,               // Successfully acquired execution lease
    ALREADY_EXECUTED,       // Previously succeeded, returning cached response
    IN_FLIGHT_CONFLICT,     // Another worker is currently executing this key
    PAYLOAD_MISMATCH,       // Reused key with mutated payload (HTTP 422/409)
    PREVIOUSLY_FAILED       // Key exists but previous execution failed
};

class IdempotencyEngine {
public:
    IdempotencyReservationResult reserve_or_check(
        const std::string& key,
        const std::string& payload,
        IdempotencyRecord& out_record) 
    {
        std::string payload_hash = SHA256::hash(payload).to_hex();
        auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        std::unique_lock<std::mutex> lock(mutex_);
        auto it = store_.find(key);
        if (it == store_.end()) {
            IdempotencyRecord rec;
            rec.key = key;
            rec.payload_hash = payload_hash;
            rec.state = IdempotencyState::STARTED;
            rec.created_at_ns = now;
            store_[key] = rec;
            out_record = rec;
            return IdempotencyReservationResult::RESERVED;
        }

        const auto& existing = it->second;
        // Verify payload integrity against mutation attacks
        if (existing.payload_hash != payload_hash) {
            out_record = existing;
            return IdempotencyReservationResult::PAYLOAD_MISMATCH;
        }

        if (existing.state == IdempotencyState::STARTED) {
            out_record = existing;
            return IdempotencyReservationResult::IN_FLIGHT_CONFLICT;
        }

        if (existing.state == IdempotencyState::EXECUTED) {
            out_record = existing;
            return IdempotencyReservationResult::ALREADY_EXECUTED;
        }

        out_record = existing;
        return IdempotencyReservationResult::PREVIOUSLY_FAILED;
    }

    void commit_execution(
        const std::string& key,
        const std::string& tx_id,
        int status_code,
        std::string response_payload) 
    {
        auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        std::unique_lock<std::mutex> lock(mutex_);
        auto it = store_.find(key);
        if (it != store_.end()) {
            it->second.state = IdempotencyState::EXECUTED;
            it->second.completed_at_ns = now;
            it->second.transaction_id = tx_id;
            it->second.http_status_code = status_code;
            it->second.response_payload = std::move(response_payload);
        }
    }

    void mark_failed(const std::string& key, int status_code, std::string error_message) {
        auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        std::unique_lock<std::mutex> lock(mutex_);
        auto it = store_.find(key);
        if (it != store_.end()) {
            it->second.state = IdempotencyState::FAILED;
            it->second.completed_at_ns = now;
            it->second.http_status_code = status_code;
            it->second.response_payload = std::move(error_message);
        }
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return store_.size();
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, IdempotencyRecord> store_;
};

// ============================================================================
// 5. ATOMIC DOUBLE-ENTRY LEDGER & CRYPTOGRAPHIC AUDIT LOG
// ============================================================================
class DoubleEntryLedger {
public:
    static constexpr const char* GENESIS_HASH = "0000000000000000000000000000000000000000000000000000000000000000";

    DoubleEntryLedger() : tip_hash_(GENESIS_HASH) {}

    void register_account(std::shared_ptr<Account> account) {
        std::unique_lock<std::shared_mutex> lock(accounts_mutex_);
        accounts_[account->id()] = account;
    }

    std::shared_ptr<Account> get_account(const std::string& id) const {
        std::shared_lock<std::shared_mutex> lock(accounts_mutex_);
        auto it = accounts_.find(id);
        if (it != accounts_.end()) {
            return it->second;
        }
        return nullptr;
    }

    struct ExecutionResult {
        bool success{false};
        std::string error_message;
        JournalEntry entry;
    };

    // Executes an atomic multi-leg transaction with strict debit == credit invariant verification
    ExecutionResult post_transaction(
        const std::string& tx_id,
        const std::string& idempotency_key,
        const std::vector<TransactionLeg>& legs) 
    {
        if (legs.size() < 2) {
            return {false, "Transaction must have at least 2 legs", {}};
        }

        // Verify Double-Entry Accounting Invariant: Sum(Debits) == Sum(Credits)
        FixedPointAmount total_debits(0);
        FixedPointAmount total_credits(0);
        for (const auto& leg : legs) {
            if (leg.amount <= FixedPointAmount(0)) {
                return {false, "Leg amount must be strictly positive", {}};
            }
            if (leg.direction == Direction::DEBIT) {
                total_debits += leg.amount;
            } else {
                total_credits += leg.amount;
            }
        }

        if (total_debits != total_credits) {
            std::ostringstream oss;
            oss << "DOUBLE-ENTRY INVARIANT VIOLATION: Total Debits ("
                << total_debits.to_currency_display() << ") != Total Credits ("
                << total_credits.to_currency_display() << ")";
            return {false, oss.str(), {}};
        }

        // Gather and sort affected accounts to guarantee deterministic lock acquisition order (deadlock-free)
        std::vector<std::string> account_ids;
        account_ids.reserve(legs.size());
        for (const auto& leg : legs) {
            account_ids.push_back(leg.account_id);
        }
        std::sort(account_ids.begin(), account_ids.end());
        account_ids.erase(std::unique(account_ids.begin(), account_ids.end()), account_ids.end());

        std::vector<std::shared_ptr<Account>> locked_accounts;
        locked_accounts.reserve(account_ids.size());
        {
            std::shared_lock<std::shared_mutex> acc_lock(accounts_mutex_);
            for (const auto& id : account_ids) {
                auto it = accounts_.find(id);
                if (it == accounts_.end()) {
                    return {false, "Account not found: " + id, {}};
                }
                locked_accounts.push_back(it->second);
            }
        }

        // Multi-account atomic lock acquisition (ordered to eliminate deadlocks)
        std::vector<std::unique_lock<std::shared_mutex>> locks;
        locks.reserve(locked_accounts.size());
        for (auto& acc : locked_accounts) {
            locks.emplace_back(acc->mutex());
        }

        // Pre-flight balance check: Ensure customer deposit accounts (Liabilities) have sufficient funds
        for (const auto& leg : legs) {
            auto acc = get_account(leg.account_id);
            if (acc->type() == AccountType::LIABILITY && leg.direction == Direction::DEBIT) {
                if (acc->balance_unlocked() < leg.amount) {
                    return {false, "Insufficient funds in customer deposit account: " + acc->id() +
                                   " balance=" + acc->balance_unlocked().to_currency_display() +
                                   " required=" + leg.amount.to_currency_display(), {}};
                }
            } else if (acc->type() == AccountType::ASSET && leg.direction == Direction::CREDIT) {
                if (acc->balance_unlocked() < leg.amount) {
                    return {false, "Insufficient funds in asset account: " + acc->id() +
                                   " balance=" + acc->balance_unlocked().to_currency_display() +
                                   " required=" + leg.amount.to_currency_display(), {}};
                }
            }
        }

        // Apply ledger balance mutations
        for (const auto& leg : legs) {
            auto acc = get_account(leg.account_id);
            acc->apply_leg_unlocked(leg.direction, leg.amount);
        }

        // Commit to cryptographic forward hash-chain
        JournalEntry entry;
        entry.transaction_id = tx_id;
        entry.idempotency_key = idempotency_key;
        entry.timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        entry.legs = legs;

        {
            std::unique_lock<std::mutex> chain_lock(chain_mutex_);
            entry.sequence_number = journal_.size() + 1;
            entry.prev_hash = tip_hash_;
            std::string serialized = entry.serialize_for_hash();
            entry.entry_hash = SHA256::hash(serialized).to_hex();
            tip_hash_ = entry.entry_hash;
            journal_.push_back(entry);
        }

        return {true, "", entry};
    }

    // Cryptographic audit integrity verifier: walks chain from genesis to tip
    struct AuditReport {
        bool valid{true};
        size_t total_entries{0};
        FixedPointAmount total_volume{0};
        std::string broken_at_tx;
        std::string error_detail;
    };

    AuditReport verify_audit_integrity() const {
        std::lock_guard<std::mutex> lock(chain_mutex_);
        AuditReport report;
        report.total_entries = journal_.size();

        std::string expected_prev = GENESIS_HASH;
        for (size_t i = 0; i < journal_.size(); ++i) {
            const auto& entry = journal_[i];

            if (entry.prev_hash != expected_prev) {
                report.valid = false;
                report.broken_at_tx = entry.transaction_id;
                report.error_detail = "Prev hash mismatch at seq " + std::to_string(entry.sequence_number) +
                                      ": expected " + expected_prev + " got " + entry.prev_hash;
                return report;
            }

            std::string serialized = entry.serialize_for_hash();
            std::string recomputed_hash = SHA256::hash(serialized).to_hex();
            if (recomputed_hash != entry.entry_hash) {
                report.valid = false;
                report.broken_at_tx = entry.transaction_id;
                report.error_detail = "Hash corruption detected at seq " + std::to_string(entry.sequence_number) +
                                      ": expected " + entry.entry_hash + " recomputed " + recomputed_hash;
                return report;
            }

            for (const auto& leg : entry.legs) {
                if (leg.direction == Direction::DEBIT) {
                    report.total_volume += leg.amount;
                }
            }

            expected_prev = entry.entry_hash;
        }

        return report;
    }

    size_t journal_size() const {
        std::lock_guard<std::mutex> lock(chain_mutex_);
        return journal_.size();
    }

    const std::string& tip_hash() const {
        std::lock_guard<std::mutex> lock(chain_mutex_);
        return tip_hash_;
    }

    // Expose internal journal for intentional corruption testing
    std::vector<JournalEntry>& unsafe_journal() { return journal_; }
    std::mutex& chain_mutex() { return chain_mutex_; }

private:
    mutable std::shared_mutex accounts_mutex_;
    std::unordered_map<std::string, std::shared_ptr<Account>> accounts_;

    mutable std::mutex chain_mutex_;
    std::vector<JournalEntry> journal_;
    std::string tip_hash_;
};

// ============================================================================
// 6. HOT MERCHANT ACCOUNT FAN-OUT BUFFER (PREVENTING MUTEX CONVOYS)
// ============================================================================
class HotMerchantFanOutPool {
public:
    static constexpr size_t NUM_SLOTS = 16;

    HotMerchantFanOutPool(std::string base_id, std::string name, DoubleEntryLedger& ledger)
        : base_id_(std::move(base_id)), name_(std::move(name)) 
    {
        for (size_t i = 0; i < NUM_SLOTS; ++i) {
            std::string slot_id = base_id_ + "_slot_" + std::to_string(i);
            auto acc = std::make_shared<Account>(slot_id, name_ + " [Stripe " + std::to_string(i) + "]", AccountType::LIABILITY);
            slots_[i] = acc;
            ledger.register_account(acc);
        }
    }

    [[nodiscard]] std::string get_stripe_for_credit() {
        size_t idx = counter_.fetch_add(1, std::memory_order_relaxed) % NUM_SLOTS;
        return slots_[idx]->id();
    }

    [[nodiscard]] std::string get_stripe(size_t index) const {
        return slots_[index % NUM_SLOTS]->id();
    }

    [[nodiscard]] FixedPointAmount aggregate_balance() const {
        FixedPointAmount total(0);
        for (const auto& slot : slots_) {
            total += slot->balance();
        }
        return total;
    }

private:
    std::string base_id_;
    std::string name_;
    std::array<std::shared_ptr<Account>, NUM_SLOTS> slots_{};
    std::atomic<size_t> counter_{0};
};

// ============================================================================
// 7. PLANETARY PAYMENT GATEWAY CRUCIBLE ORCHESTRATOR
// ============================================================================
class PaymentGatewayCrucible {
public:
    PaymentGatewayCrucible(DoubleEntryLedger& ledger, IdempotencyEngine& idempotency)
        : ledger_(ledger), idempotency_(idempotency) {}

    struct PaymentResponse {
        int status_code{0};
        std::string body;
        bool is_idempotent_replay{false};
    };

    PaymentResponse process_payment(
        const std::string& idempotency_key,
        const std::string& customer_id,
        const std::string& merchant_id,
        FixedPointAmount amount,
        FixedPointAmount fee) 
    {
        // Canonical payload serialization for mutation validation
        std::ostringstream payload_oss;
        payload_oss << customer_id << "->" << merchant_id << ":" << amount.raw_micros() << ":" << fee.raw_micros();
        std::string payload = payload_oss.str();

        IdempotencyRecord rec;
        auto res = idempotency_.reserve_or_check(idempotency_key, payload, rec);

        if (res == IdempotencyReservationResult::ALREADY_EXECUTED) {
            return {rec.http_status_code, rec.response_payload, true};
        }

        if (res == IdempotencyReservationResult::PAYLOAD_MISMATCH) {
            return {422, "{\"error\": \"Unprocessable Entity: Idempotency-Key reused with different payload\"}", false};
        }

        if (res == IdempotencyReservationResult::IN_FLIGHT_CONFLICT) {
            return {409, "{\"error\": \"Conflict: Concurrent transaction in-flight for this key\"}", false};
        }

        if (res == IdempotencyReservationResult::PREVIOUSLY_FAILED) {
            return {500, "{\"error\": \"Payment previously failed with terminal error\"}", false};
        }

        // Build atomic 3-leg double-entry transaction:
        // In the platform's books:
        // Leg 1: DEBIT  Customer Deposit Liability ($100.00) -> Liability decreases (funds deducted)
        // Leg 2: CREDIT Merchant Settlement Liability ($97.00) -> Liability increases (funds payable to merchant)
        // Leg 3: CREDIT Platform Fee Revenue ($3.00) -> Revenue increases (platform earned profit)
        // Invariant: Debits ($100.00) == Credits ($97.00 + $3.00 = $100.00)
        std::vector<TransactionLeg> legs = {
            {customer_id, Direction::DEBIT, amount},
            {merchant_id, Direction::CREDIT, amount - fee},
            {"account_platform_fees", Direction::CREDIT, fee}
        };

        static std::atomic<uint64_t> tx_counter{1000};
        std::string tx_id = "tx_" + std::to_string(tx_counter.fetch_add(1));

        auto exec_res = ledger_.post_transaction(tx_id, idempotency_key, legs);
        if (!exec_res.success) {
            idempotency_.mark_failed(idempotency_key, 400, "{\"error\": \"" + exec_res.error_message + "\"}");
            return {400, "{\"error\": \"" + exec_res.error_message + "\"}", false};
        }

        std::ostringstream resp_oss;
        resp_oss << "{\"status\": \"SUCCESS\", \"tx_id\": \"" << tx_id << "\", \"amount\": \""
                 << amount.to_currency_display() << "\", \"entry_hash\": \"" << exec_res.entry.entry_hash << "\"}";
        std::string response_body = resp_oss.str();

        idempotency_.commit_execution(idempotency_key, tx_id, 200, response_body);
        return {200, response_body, false};
    }

private:
    DoubleEntryLedger& ledger_;
    IdempotencyEngine& idempotency_;
};

} // namespace crucible

// ============================================================================
// 8. TEST CRUCIBLE RUNNER & MULTI-THREADED VERIFICATION
// ============================================================================
int main() {
    using namespace crucible;

    std::cout << "========================================================================\n";
    std::cout << "  SILICON-TO-AI CURRICULUM: DAY 42 CAPSTONE CRUCIBLE                   \n";
    std::cout << "  PLANETARY DOUBLE-ENTRY LEDGER & IDEMPOTENCY ENGINE VERIFICATION       \n";
    std::cout << "========================================================================\n\n";

    DoubleEntryLedger ledger;
    IdempotencyEngine idempotency;
    PaymentGatewayCrucible gateway(ledger, idempotency);

    // 1. Setup Base System Accounts
    auto platform_fees = std::make_shared<Account>("account_platform_fees", "Platform Processing Fees", AccountType::REVENUE);
    ledger.register_account(platform_fees);

    // Create 100 Customer Deposit Accounts (Liabilities) with $10,000.00 starting balance
    constexpr size_t NUM_CUSTOMERS = 100;
    for (size_t i = 0; i < NUM_CUSTOMERS; ++i) {
        std::string cid = "cust_" + std::to_string(i);
        auto acc = std::make_shared<Account>(cid, "Customer #" + std::to_string(i), AccountType::LIABILITY);
        // Customer deposits $10,000.00: Credit increases customer liability
        acc->apply_leg(Direction::CREDIT, FixedPointAmount::from_dollars_and_cents(10'000, 0));
        ledger.register_account(acc);
    }

    // Create Hot Merchant with 16 striped fan-out accounts (Liabilities)
    HotMerchantFanOutPool hot_merchant("merchant_starbucks", "Starbucks Global Direct", ledger);

    std::cout << "[PHASE 1] Initializing Accounts & Baseline Ledger State...\n";
    std::cout << "  - Customer Deposit Accounts Initialized: " << NUM_CUSTOMERS << " (each with $10,000.00 liability balance)\n";
    std::cout << "  - Hot Merchant Fan-Out Stripes: " << HotMerchantFanOutPool::NUM_SLOTS << " sub-accounts\n";
    std::cout << "  - Platform Fee Revenue Account: account_platform_fees\n\n";

    // 2. Test Invariant 1: Double-Entry Enforcement (Sum Debits == Sum Credits)
    std::cout << "[PHASE 2] Validating Double-Entry Invariant Enforcement...\n";
    {
        std::vector<TransactionLeg> unbalanced_legs = {
            {"cust_0", Direction::DEBIT, FixedPointAmount::from_dollars_and_cents(100, 0)},
            {hot_merchant.get_stripe_for_credit(), Direction::CREDIT, FixedPointAmount::from_dollars_and_cents(90, 0)} // $10 missing!
        };
        auto res = ledger.post_transaction("tx_invalid_unbalanced", "key_invalid_001", unbalanced_legs);
        assert(!res.success);
        std::cout << "  [PASSED] Unbalanced transaction rejected successfully:\n"
                  << "           " << res.error_message << "\n";
    }

    // 3. Test Invariant 2: Idempotency Key State Machine & Mutation Attack Shield
    std::cout << "\n[PHASE 3] Validating Idempotency Key Semantics & Mutation Attack Shield...\n";
    {
        std::string idemp_key = "req_order_uuid_9999";
        std::string merchant_stripe = hot_merchant.get_stripe_for_credit();
        auto resp1 = gateway.process_payment(idemp_key, "cust_1", merchant_stripe,
                                             FixedPointAmount::from_dollars_and_cents(50, 0),
                                             FixedPointAmount::from_dollars_and_cents(1, 50));
        assert(resp1.status_code == 200);
        assert(!resp1.is_idempotent_replay);
        std::cout << "  [PASSED] Primary payment succeeded: " << resp1.body << "\n";

        // Replay identical request with identical key and identical parameters
        auto resp2 = gateway.process_payment(idemp_key, "cust_1", merchant_stripe,
                                             FixedPointAmount::from_dollars_and_cents(50, 0),
                                             FixedPointAmount::from_dollars_and_cents(1, 50));
        assert(resp2.status_code == 200);
        assert(resp2.is_idempotent_replay);
        assert(resp1.body == resp2.body);
        std::cout << "  [PASSED] Identical replay safely intercepted without double charge.\n";

        // Mutation attack: same key, altered amount ($500.00 instead of $50.00)
        auto resp3 = gateway.process_payment(idemp_key, "cust_1", merchant_stripe,
                                             FixedPointAmount::from_dollars_and_cents(500, 0),
                                             FixedPointAmount::from_dollars_and_cents(15, 0));
        assert(resp3.status_code == 422);
        std::cout << "  [PASSED] Payload mutation attack detected and blocked with HTTP 422.\n";
    }

    // 4. Test Invariant 3: High-Concurrency Multi-Threaded Settlement
    constexpr size_t NUM_THREADS = 8;
    constexpr size_t OPS_PER_THREAD = 2'500;
    std::cout << "\n[PHASE 4] Launching High-Concurrency Crucible (" << NUM_THREADS
              << " threads x " << OPS_PER_THREAD << " ops = " << (NUM_THREADS * OPS_PER_THREAD) << " operations)...\n";

    std::atomic<size_t> successful_payments{0};
    std::atomic<size_t> idempotency_hits{0};

    auto start_time = std::chrono::high_resolution_clock::now();
    std::vector<std::thread> workers;
    workers.reserve(NUM_THREADS);

    for (size_t t = 0; t < NUM_THREADS; ++t) {
        workers.emplace_back([&, t]() {
            for (size_t i = 0; i < OPS_PER_THREAD; ++i) {
                size_t cust_idx = (t * OPS_PER_THREAD + i) % NUM_CUSTOMERS;
                std::string cid = "cust_" + std::to_string(cust_idx);
                // Assign a deterministic stripe based on customer index to prevent stripe churn on retries
                std::string mid = hot_merchant.get_stripe(cust_idx);

                // 20% of requests intentionally reuse idempotency keys to simulate aggressive mobile retry loops
                bool simulate_retry = (i % 5 == 0);
                std::string key = simulate_retry
                    ? "key_thread_" + std::to_string(t) + "_retry_" + std::to_string(i / 5)
                    : "key_thread_" + std::to_string(t) + "_tx_" + std::to_string(i);

                auto resp = gateway.process_payment(
                    key, cid, mid,
                    FixedPointAmount::from_dollars_and_cents(10, 0),
                    FixedPointAmount::from_dollars_and_cents(0, 30));

                if (resp.status_code == 200) {
                    if (resp.is_idempotent_replay) {
                        idempotency_hits.fetch_add(1, std::memory_order_relaxed);
                    } else {
                        successful_payments.fetch_add(1, std::memory_order_relaxed);
                    }
                }

                // If this was first attempt of a retry key, immediately retry it once
                if (simulate_retry) {
                    auto retry_resp = gateway.process_payment(
                        key, cid, mid,
                        FixedPointAmount::from_dollars_and_cents(10, 0),
                        FixedPointAmount::from_dollars_and_cents(0, 30));
                    if (retry_resp.status_code == 200 && retry_resp.is_idempotent_replay) {
                        idempotency_hits.fetch_add(1, std::memory_order_relaxed);
                    }
                }
            }
        });
    }

    for (auto& w : workers) {
        w.join();
    }
    auto end_time = std::chrono::high_resolution_clock::now();
    double duration_sec = std::chrono::duration<double>(end_time - start_time).count();
    double tps = static_cast<double>(successful_payments.load() + idempotency_hits.load()) / duration_sec;

    std::cout << "  [FINISHED] Multi-Threaded Crucible Execution Complete:\n";
    std::cout << "  - Elapsed Wall Clock Time: " << std::fixed << std::setprecision(4) << duration_sec << " seconds\n";
    std::cout << "  - Processed New Payments: " << successful_payments.load() << "\n";
    std::cout << "  - Intercepted Idempotency Retries: " << idempotency_hits.load() << "\n";
    std::cout << "  - Total Operations Evaluated: " << (successful_payments.load() + idempotency_hits.load()) << "\n";
    std::cout << "  - Effective Throughput: " << std::fixed << std::setprecision(2) << tps << " ops/second\n";

    // 5. Test Invariant 4: Cryptographic Forward Hash-Chaining & Audit Trail Integrity
    std::cout << "\n[PHASE 5] Auditing Cryptographic Forward Hash-Chain Integrity...\n";
    auto audit_report = ledger.verify_audit_integrity();
    assert(audit_report.valid);
    std::cout << "  [PASSED] SHA-256 Ledger Hash-Chain is 100% UNBROKEN.\n";
    std::cout << "  - Total Journal Entries: " << audit_report.total_entries << "\n";
    std::cout << "  - Total Settled Volume:  " << audit_report.total_volume.to_currency_display() << "\n";
    std::cout << "  - Tip Hash:              " << ledger.tip_hash() << "\n";

    // 6. Test Invariant 5: Tamper-Evidence Detection
    std::cout << "\n[PHASE 6] Demonstrating Cryptographic Tamper-Evidence Detection...\n";
    {
        // Artificially tamper with a committed historical entry in memory
        std::unique_lock<std::mutex> lock(ledger.chain_mutex());
        auto& journal = ledger.unsafe_journal();
        assert(!journal.empty());
        auto original_leg_amt = journal[1].legs[0].amount;
        journal[1].legs[0].amount = FixedPointAmount::from_dollars_and_cents(999'999, 0); // Malicious modification
        lock.unlock();

        auto corrupted_report = ledger.verify_audit_integrity();
        assert(!corrupted_report.valid);
        std::cout << "  [PASSED] Audit engine caught unauthorized ledger mutation instantly!\n";
        std::cout << "           Error Detail: " << corrupted_report.error_detail << "\n";

        // Restore original state
        lock.lock();
        journal[1].legs[0].amount = original_leg_amt;
        lock.unlock();

        auto restored_report = ledger.verify_audit_integrity();
        assert(restored_report.valid);
        std::cout << "  [PASSED] Chain integrity restored.\n";
    }

    // 7. Balance Reconciliation Check
    std::cout << "\n[PHASE 7] Final Planetary Balance Reconciliation Verification...\n";
    FixedPointAmount total_customer_balance(0);
    for (size_t i = 0; i < NUM_CUSTOMERS; ++i) {
        total_customer_balance += ledger.get_account("cust_" + std::to_string(i))->balance();
    }
    FixedPointAmount merchant_total = hot_merchant.aggregate_balance();
    FixedPointAmount fee_total = platform_fees->balance();

    std::cout << "  - Customer Liabilities Remaining:   " << total_customer_balance.to_currency_display() << "\n";
    std::cout << "  - Hot Merchant Liabilities Accrued: " << merchant_total.to_currency_display() << "\n";
    std::cout << "  - Platform Processing Fees Earned:  " << fee_total.to_currency_display() << "\n";

    FixedPointAmount total_accounted = total_customer_balance + merchant_total + fee_total;
    FixedPointAmount expected_initial = FixedPointAmount::from_dollars_and_cents(10'000 * NUM_CUSTOMERS, 0);
    assert(total_accounted == expected_initial);
    std::cout << "  [PASSED] Global Conservation of Value: Total Accounted ("
              << total_accounted.to_currency_display() << ") == Initial Deposit ("
              << expected_initial.to_currency_display() << "). ZERO LEAKAGE!\n\n";

    std::cout << "========================================================================\n";
    std::cout << "  CAPSTONE CRUCIBLE VERIFICATION COMPLETE: ALL INVARIANTS SATISFIED!   \n";
    std::cout << "========================================================================\n";
    return 0;
}
