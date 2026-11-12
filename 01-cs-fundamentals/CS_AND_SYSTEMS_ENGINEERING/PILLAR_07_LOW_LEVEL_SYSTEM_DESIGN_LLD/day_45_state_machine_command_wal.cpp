#include <iostream>
#include <vector>
#include <string>
#include <string_view>
#include <memory>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <chrono>
#include <cstdint>
#include <cassert>
#include <mutex>
#include <atomic>
#include <thread>
#include <filesystem>
#include <cstring>
#include <iomanip>
#include <stdexcept>
#include <algorithm>

namespace fs = std::filesystem;

// ============================================================================
// CRC32 Checksum Utility for WAL Record Integrity Verification
// ============================================================================
namespace integrity {
    static constexpr uint32_t CRC32_POLYNOMIAL = 0xEDB88320u;

    inline uint32_t CalculateCRC32(const uint8_t* data, size_t length) {
        uint32_t crc = 0xFFFFFFFFu;
        for (size_t i = 0; i < length; ++i) {
            crc ^= data[i];
            for (size_t j = 0; j < 8; ++j) {
                crc = (crc >> 1) ^ (CRC32_POLYNOMIAL & (-(crc & 1)));
            }
        }
        return ~crc;
    }
}

// ============================================================================
// DOMAIN MODELS & FINITE STATE MACHINE DEFINITIONS
// ============================================================================
enum class OrderState : uint8_t {
    NONE        = 0,
    PENDING     = 1,
    AUTHORIZED  = 2,
    CAPTURED    = 3,
    REFUNDED    = 4,
    CANCELLED   = 5,
    FAILED      = 6
};

inline const char* OrderStateToString(OrderState s) {
    switch (s) {
        case OrderState::NONE:       return "NONE";
        case OrderState::PENDING:    return "PENDING";
        case OrderState::AUTHORIZED: return "AUTHORIZED";
        case OrderState::CAPTURED:   return "CAPTURED";
        case OrderState::REFUNDED:   return "REFUNDED";
        case OrderState::CANCELLED:  return "CANCELLED";
        case OrderState::FAILED:     return "FAILED";
        default:                     return "UNKNOWN";
    }
}

// Formal State Transition Table (Matrix) for O(1) Cache-Coherent Validation
// Rows = Current State, Columns = Target State
static constexpr bool STATE_TRANSITION_MATRIX[7][7] = {
    // Current: NONE (0)
    // To: NONE, PEND, AUTH, CAPT, REFU, CANC, FAIL
    { false, true,  false, false, false, false, false },
    // Current: PENDING (1)
    { false, false, true,  false, false, true,  true  },
    // Current: AUTHORIZED (2)
    { false, false, false, true,  false, true,  false },
    // Current: CAPTURED (3)
    { false, false, false, false, true,  false, false },
    // Current: REFUNDED (4) (Terminal)
    { false, false, false, false, false, false, false },
    // Current: CANCELLED (5) (Terminal)
    { false, false, false, false, false, false, false },
    // Current: FAILED (6) (Terminal)
    { false, false, false, false, false, false, false }
};

inline bool IsValidStateTransition(OrderState from, OrderState to) {
    uint8_t f = static_cast<uint8_t>(from);
    uint8_t t = static_cast<uint8_t>(to);
    if (f >= 7 || t >= 7) return false;
    return STATE_TRANSITION_MATRIX[f][t];
}

struct Order {
    uint64_t order_id{0};
    uint64_t customer_id{0};
    uint64_t amount_cents{0};
    std::string currency{"USD"};
    OrderState state{OrderState::NONE};
    std::string auth_code{};
    uint64_t last_updated_epoch_ms{0};
};

struct RequestContext {
    uint64_t client_id{0};
    std::string api_key{};
    uint64_t timestamp_ms{0};
    bool is_admin{false};
};

// ============================================================================
// PATTERN 1: STRATEGY PATTERN (DYNAMIC POLYMORPHIC & COMPILE-TIME POLICY)
// ============================================================================

// Polymorphic Dynamic Strategy: Payment Gateway Routing
class IPaymentRoutingStrategy {
public:
    virtual ~IPaymentRoutingStrategy() = default;
    virtual bool RouteAndAuthorize(const Order& order, std::string& out_auth_code) = 0;
    virtual std::string_view StrategyName() const = 0;
};

class StripeRoutingStrategy : public IPaymentRoutingStrategy {
public:
    bool RouteAndAuthorize(const Order& order, std::string& out_auth_code) override {
        std::cout << "  [Strategy: Stripe] Processing order " << order.order_id 
                  << " for " << order.amount_cents << " cents via Stripe TLS API...\n";
        out_auth_code = "STRIPE_AUTH_" + std::to_string(order.order_id) + "_OK";
        return true;
    }
    std::string_view StrategyName() const override { return "StripeRoutingStrategy"; }
};

class AdyenRoutingStrategy : public IPaymentRoutingStrategy {
public:
    bool RouteAndAuthorize(const Order& order, std::string& out_auth_code) override {
        std::cout << "  [Strategy: Adyen] Processing order " << order.order_id 
                  << " for " << order.amount_cents << " cents via Adyen Global API...\n";
        out_auth_code = "ADYEN_AUTH_" + std::to_string(order.order_id) + "_OK";
        return true;
    }
    std::string_view StrategyName() const override { return "AdyenRoutingStrategy"; }
};

// Compile-Time Policy Strategy (Zero-Allocation Static Dispatch via Templates)
struct NoOpCompressionPolicy {
    static std::vector<uint8_t> Compress(const std::vector<uint8_t>& in) { return in; }
    static std::vector<uint8_t> Decompress(const std::vector<uint8_t>& in) { return in; }
    static constexpr std::string_view Name() { return "NoOpPolicy (Zero-Cost)"; }
};

struct ByteRunLengthCompressionPolicy {
    static std::vector<uint8_t> Compress(const std::vector<uint8_t>& in) {
        std::vector<uint8_t> out;
        out.reserve(in.size());
        for (size_t i = 0; i < in.size();) {
            uint8_t byte = in[i];
            uint8_t count = 1;
            while (i + 1 < in.size() && in[i + 1] == byte && count < 255) {
                count++;
                i++;
            }
            out.push_back(count);
            out.push_back(byte);
            i++;
        }
        return out;
    }

    static std::vector<uint8_t> Decompress(const std::vector<uint8_t>& in) {
        std::vector<uint8_t> out;
        for (size_t i = 0; i + 1 < in.size(); i += 2) {
            uint8_t count = in[i];
            uint8_t byte = in[i + 1];
            out.insert(out.end(), count, byte);
        }
        return out;
    }
    static constexpr std::string_view Name() { return "RLEPolicy (Static Compile-Time)"; }
};

template <typename Policy>
class StorageCompressor {
public:
    static std::vector<uint8_t> Pack(const std::vector<uint8_t>& raw) {
        return Policy::Compress(raw);
    }
    static std::vector<uint8_t> Unpack(const std::vector<uint8_t>& compressed) {
        return Policy::Decompress(compressed);
    }
    static std::string_view GetPolicyName() {
        return Policy::Name();
    }
};

// ============================================================================
// PATTERN 2: OBSERVER PATTERN (THREAD-SAFE & WEAK_PTR LEAK PREVENTION)
// ============================================================================

struct OrderEvent {
    enum class EventType {
        ORDER_CREATED,
        ORDER_STATE_CHANGED,
        COMMAND_ROLLED_BACK
    } type;
    uint64_t order_id;
    OrderState old_state;
    OrderState new_state;
    std::string message;
    uint64_t timestamp_ms;
};

class IOrderObserver {
public:
    virtual ~IOrderObserver() = default;
    virtual void OnOrderEvent(const OrderEvent& event) = 0;
    virtual std::string_view ObserverName() const = 0;
};

class OrderEventBus {
private:
    std::vector<std::weak_ptr<IOrderObserver>> observers_;
    std::mutex bus_mutex_;

public:
    void Subscribe(std::weak_ptr<IOrderObserver> observer) {
        std::lock_guard<std::mutex> lock(bus_mutex_);
        observers_.push_back(observer);
    }

    void Publish(const OrderEvent& event) {
        std::lock_guard<std::mutex> lock(bus_mutex_);
        auto it = observers_.begin();
        while (it != observers_.end()) {
            if (auto strong_observer = it->lock()) {
                strong_observer->OnOrderEvent(event);
                ++it;
            } else {
                it = observers_.erase(it);
            }
        }
    }

    size_t ActiveObserverCount() {
        std::lock_guard<std::mutex> lock(bus_mutex_);
        size_t count = 0;
        for (auto& w : observers_) {
            if (!w.expired()) count++;
        }
        return count;
    }
};

class AuditLogObserver : public IOrderObserver {
public:
    void OnOrderEvent(const OrderEvent& event) override {
        std::cout << "    [AuditLogObserver] Order " << event.order_id 
                  << " Transition: " << OrderStateToString(event.old_state)
                  << " -> " << OrderStateToString(event.new_state) 
                  << " (" << event.message << ")\n";
    }
    std::string_view ObserverName() const override { return "AuditLogObserver"; }
};

class MetricsObserver : public IOrderObserver {
private:
    std::atomic<uint64_t> transitions_count_{0};

public:
    void OnOrderEvent(const OrderEvent& /*event*/) override {
        transitions_count_.fetch_add(1, std::memory_order_relaxed);
    }
    std::string_view ObserverName() const override { return "MetricsObserver"; }
    uint64_t GetTransitionCount() const { return transitions_count_.load(std::memory_order_relaxed); }
};

// ============================================================================
// PATTERN 3: CHAIN OF RESPONSIBILITY PATTERN (INTERCEPTOR PIPELINE)
// ============================================================================

enum class InterceptorStatus {
    PROCEED,
    REJECT_AUTH,
    REJECT_RATE_LIMIT,
    REJECT_INVALID_DATA
};

class IRequestInterceptor {
public:
    virtual ~IRequestInterceptor() = default;
    virtual void SetNext(std::shared_ptr<IRequestInterceptor> next) = 0;
    virtual InterceptorStatus Intercept(const RequestContext& ctx, const Order& order, std::string& err) = 0;
};

class AbstractInterceptor : public IRequestInterceptor {
protected:
    std::shared_ptr<IRequestInterceptor> next_interceptor_{nullptr};

public:
    void SetNext(std::shared_ptr<IRequestInterceptor> next) override {
        next_interceptor_ = next;
    }

    InterceptorStatus Intercept(const RequestContext& ctx, const Order& order, std::string& err) override {
        if (next_interceptor_) {
            return next_interceptor_->Intercept(ctx, order, err);
        }
        return InterceptorStatus::PROCEED;
    }
};

class AuthenticationInterceptor : public AbstractInterceptor {
public:
    InterceptorStatus Intercept(const RequestContext& ctx, const Order& order, std::string& err) override {
        if (ctx.api_key.empty() || ctx.api_key == "REVOKED_KEY") {
            err = "Authentication Failed: Invalid or revoked API key";
            return InterceptorStatus::REJECT_AUTH;
        }
        return AbstractInterceptor::Intercept(ctx, order, err);
    }
};

class RateLimiterInterceptor : public AbstractInterceptor {
private:
    std::atomic<uint32_t> request_count_{0};
    const uint32_t max_limit_{100};

public:
    RateLimiterInterceptor(uint32_t max_limit = 100) : max_limit_(max_limit) {}

    InterceptorStatus Intercept(const RequestContext& ctx, const Order& order, std::string& err) override {
        if (request_count_.fetch_add(1, std::memory_order_relaxed) >= max_limit_) {
            err = "Rate Limit Exceeded: Client exceeded burst threshold";
            return InterceptorStatus::REJECT_RATE_LIMIT;
        }
        return AbstractInterceptor::Intercept(ctx, order, err);
    }
};

class ValidationInterceptor : public AbstractInterceptor {
public:
    InterceptorStatus Intercept(const RequestContext& ctx, const Order& order, std::string& err) override {
        if (order.amount_cents == 0) {
            err = "Validation Failed: Order amount must be positive";
            return InterceptorStatus::REJECT_INVALID_DATA;
        }
        if (order.currency.length() != 3) {
            err = "Validation Failed: Invalid ISO-4217 currency code";
            return InterceptorStatus::REJECT_INVALID_DATA;
        }
        return AbstractInterceptor::Intercept(ctx, order, err);
    }
};

// ============================================================================
// PATTERN 4 & 5: COMMAND PATTERN & WRITE-AHEAD LOG (WAL) ENGINE
// ============================================================================

enum class CommandType : uint8_t {
    CMD_CREATE_ORDER       = 1,
    CMD_AUTHORIZE_ORDER    = 2,
    CMD_CAPTURE_ORDER      = 3,
    CMD_CANCEL_ORDER       = 4,
    CMD_COMPENSATION_UNDO  = 5
};

class ICommand {
public:
    uint64_t lsn{0};
    uint64_t order_id{0};

    virtual ~ICommand() = default;
    virtual CommandType GetType() const = 0;
    virtual bool CanExecute(const std::unordered_map<uint64_t, Order>& orders, std::string& err) const = 0;
    virtual bool Execute(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) = 0;
    virtual bool Undo(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) = 0;
    virtual void Serialize(std::ostream& os) const = 0;
    virtual void Deserialize(std::istream& is) = 0;
};

// Concrete Command 1: CreateOrderCommand
class CreateOrderCommand : public ICommand {
public:
    uint64_t customer_id{0};
    uint64_t amount_cents{0};
    std::string currency{"USD"};

    CreateOrderCommand() = default;
    CreateOrderCommand(uint64_t oid, uint64_t cid, uint64_t amt, std::string cur) {
        order_id = oid;
        customer_id = cid;
        amount_cents = amt;
        currency = std::move(cur);
    }

    CommandType GetType() const override { return CommandType::CMD_CREATE_ORDER; }

    bool CanExecute(const std::unordered_map<uint64_t, Order>& orders, std::string& err) const override {
        if (orders.find(order_id) != orders.end()) {
            err = "Precondition failed: Order " + std::to_string(order_id) + " already exists";
            return false;
        }
        return true;
    }

    bool Execute(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        if (!CanExecute(orders, err)) return false;

        Order o;
        o.order_id = order_id;
        o.customer_id = customer_id;
        o.amount_cents = amount_cents;
        o.currency = currency;
        o.state = OrderState::PENDING;
        o.last_updated_epoch_ms = 1000;
        orders[order_id] = o;

        bus.Publish({OrderEvent::EventType::ORDER_CREATED, order_id, OrderState::NONE, OrderState::PENDING, "Order Initialized", 1000});
        return true;
    }

    bool Undo(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        auto it = orders.find(order_id);
        if (it == orders.end()) {
            err = "Cannot undo non-existent order: " + std::to_string(order_id);
            return false;
        }
        orders.erase(it);
        bus.Publish({OrderEvent::EventType::COMMAND_ROLLED_BACK, order_id, OrderState::PENDING, OrderState::NONE, "Order Created Undone", 1000});
        return true;
    }

    void Serialize(std::ostream& os) const override {
        os.write(reinterpret_cast<const char*>(&order_id), sizeof(order_id));
        os.write(reinterpret_cast<const char*>(&customer_id), sizeof(customer_id));
        os.write(reinterpret_cast<const char*>(&amount_cents), sizeof(amount_cents));
        uint32_t len = static_cast<uint32_t>(currency.size());
        os.write(reinterpret_cast<const char*>(&len), sizeof(len));
        os.write(currency.data(), len);
    }

    void Deserialize(std::istream& is) override {
        is.read(reinterpret_cast<char*>(&order_id), sizeof(order_id));
        is.read(reinterpret_cast<char*>(&customer_id), sizeof(customer_id));
        is.read(reinterpret_cast<char*>(&amount_cents), sizeof(amount_cents));
        uint32_t len = 0;
        is.read(reinterpret_cast<char*>(&len), sizeof(len));
        currency.resize(len);
        is.read(&currency[0], len);
    }
};

// Concrete Command 2: AuthorizeOrderCommand
class AuthorizeOrderCommand : public ICommand {
public:
    std::string auth_code{};
    std::shared_ptr<IPaymentRoutingStrategy> routing_strategy{nullptr};

    AuthorizeOrderCommand() = default;
    AuthorizeOrderCommand(uint64_t oid, std::shared_ptr<IPaymentRoutingStrategy> strategy)
        : routing_strategy(std::move(strategy)) {
        order_id = oid;
    }

    CommandType GetType() const override { return CommandType::CMD_AUTHORIZE_ORDER; }

    bool CanExecute(const std::unordered_map<uint64_t, Order>& orders, std::string& err) const override {
        auto it = orders.find(order_id);
        if (it == orders.end()) {
            err = "Order not found: " + std::to_string(order_id);
            return false;
        }
        if (!IsValidStateTransition(it->second.state, OrderState::AUTHORIZED)) {
            err = std::string("Illegal state transition from ") + OrderStateToString(it->second.state) + " to AUTHORIZED";
            return false;
        }
        return true;
    }

    bool Execute(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        if (!CanExecute(orders, err)) return false;

        Order& o = orders[order_id];
        if (auth_code.empty()) {
            if (routing_strategy) {
                if (!routing_strategy->RouteAndAuthorize(o, auth_code)) {
                    err = "Payment routing strategy rejected authorization";
                    o.state = OrderState::FAILED;
                    return false;
                }
            } else {
                auth_code = "REPLAY_AUTH_CODE_" + std::to_string(order_id);
            }
        }

        OrderState old_st = o.state;
        o.state = OrderState::AUTHORIZED;
        o.auth_code = auth_code;
        bus.Publish({OrderEvent::EventType::ORDER_STATE_CHANGED, order_id, old_st, OrderState::AUTHORIZED, "Payment Authorized: " + auth_code, 1001});
        return true;
    }

    bool Undo(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        auto it = orders.find(order_id);
        if (it == orders.end()) {
            err = "Order not found";
            return false;
        }
        Order& o = it->second;
        if (o.state != OrderState::AUTHORIZED) {
            err = "Cannot rollback order not in AUTHORIZED state";
            return false;
        }
        o.state = OrderState::PENDING;
        o.auth_code.clear();
        bus.Publish({OrderEvent::EventType::COMMAND_ROLLED_BACK, order_id, OrderState::AUTHORIZED, OrderState::PENDING, "Authorization Reverted", 1002});
        return true;
    }

    void Serialize(std::ostream& os) const override {
        os.write(reinterpret_cast<const char*>(&order_id), sizeof(order_id));
        uint32_t len = static_cast<uint32_t>(auth_code.size());
        os.write(reinterpret_cast<const char*>(&len), sizeof(len));
        os.write(auth_code.data(), len);
    }

    void Deserialize(std::istream& is) override {
        is.read(reinterpret_cast<char*>(&order_id), sizeof(order_id));
        uint32_t len = 0;
        is.read(reinterpret_cast<char*>(&len), sizeof(len));
        auth_code.resize(len);
        is.read(&auth_code[0], len);
    }
};

// Concrete Command 3: CaptureOrderCommand
class CaptureOrderCommand : public ICommand {
public:
    CaptureOrderCommand() = default;
    explicit CaptureOrderCommand(uint64_t oid) { order_id = oid; }

    CommandType GetType() const override { return CommandType::CMD_CAPTURE_ORDER; }

    bool CanExecute(const std::unordered_map<uint64_t, Order>& orders, std::string& err) const override {
        auto it = orders.find(order_id);
        if (it == orders.end()) {
            err = "Order not found";
            return false;
        }
        if (!IsValidStateTransition(it->second.state, OrderState::CAPTURED)) {
            err = std::string("Illegal transition from ") + OrderStateToString(it->second.state) + " to CAPTURED";
            return false;
        }
        return true;
    }

    bool Execute(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        if (!CanExecute(orders, err)) return false;

        Order& o = orders[order_id];
        OrderState old_st = o.state;
        o.state = OrderState::CAPTURED;
        bus.Publish({OrderEvent::EventType::ORDER_STATE_CHANGED, order_id, old_st, OrderState::CAPTURED, "Funds Settled and Captured", 1003});
        return true;
    }

    bool Undo(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        auto it = orders.find(order_id);
        if (it == orders.end() || it->second.state != OrderState::CAPTURED) {
            err = "Cannot undo uncaptured order";
            return false;
        }
        it->second.state = OrderState::AUTHORIZED;
        bus.Publish({OrderEvent::EventType::COMMAND_ROLLED_BACK, order_id, OrderState::CAPTURED, OrderState::AUTHORIZED, "Capture Undone to Authorized", 1004});
        return true;
    }

    void Serialize(std::ostream& os) const override {
        os.write(reinterpret_cast<const char*>(&order_id), sizeof(order_id));
    }

    void Deserialize(std::istream& is) override {
        is.read(reinterpret_cast<char*>(&order_id), sizeof(order_id));
    }
};

// Concrete Command 4: CancelOrderCommand
class CancelOrderCommand : public ICommand {
public:
    OrderState previous_state{OrderState::NONE};

    CancelOrderCommand() = default;
    explicit CancelOrderCommand(uint64_t oid) { order_id = oid; }

    CommandType GetType() const override { return CommandType::CMD_CANCEL_ORDER; }

    bool CanExecute(const std::unordered_map<uint64_t, Order>& orders, std::string& err) const override {
        auto it = orders.find(order_id);
        if (it == orders.end()) {
            err = "Order not found";
            return false;
        }
        if (!IsValidStateTransition(it->second.state, OrderState::CANCELLED)) {
            err = std::string("Illegal state transition from ") + OrderStateToString(it->second.state) + " to CANCELLED";
            return false;
        }
        return true;
    }

    bool Execute(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        if (!CanExecute(orders, err)) return false;

        Order& o = orders[order_id];
        previous_state = o.state;
        o.state = OrderState::CANCELLED;
        bus.Publish({OrderEvent::EventType::ORDER_STATE_CHANGED, order_id, previous_state, OrderState::CANCELLED, "Order Cancelled", 1005});
        return true;
    }

    bool Undo(std::unordered_map<uint64_t, Order>& orders, OrderEventBus& bus, std::string& err) override {
        auto it = orders.find(order_id);
        if (it == orders.end() || it->second.state != OrderState::CANCELLED) {
            err = "Cannot undo non-cancelled order";
            return false;
        }
        it->second.state = previous_state;
        bus.Publish({OrderEvent::EventType::COMMAND_ROLLED_BACK, order_id, OrderState::CANCELLED, previous_state, "Cancellation Rollback", 1006});
        return true;
    }

    void Serialize(std::ostream& os) const override {
        os.write(reinterpret_cast<const char*>(&order_id), sizeof(order_id));
        uint8_t prev = static_cast<uint8_t>(previous_state);
        os.write(reinterpret_cast<const char*>(&prev), sizeof(prev));
    }

    void Deserialize(std::istream& is) override {
        is.read(reinterpret_cast<char*>(&order_id), sizeof(order_id));
        uint8_t prev = 0;
        is.read(reinterpret_cast<char*>(&prev), sizeof(prev));
        previous_state = static_cast<OrderState>(prev);
    }
};

// Concrete Command 5: CompensationUndoCommand (WAL Rollback Record / ARIES CLR)
class CompensationUndoCommand : public ICommand {
public:
    uint64_t target_lsn{0};

    CompensationUndoCommand() = default;
    CompensationUndoCommand(uint64_t oid, uint64_t tgt_lsn) {
        order_id = oid;
        target_lsn = tgt_lsn;
    }

    CommandType GetType() const override { return CommandType::CMD_COMPENSATION_UNDO; }

    bool CanExecute(const std::unordered_map<uint64_t, Order>& orders, std::string& err) const override {
        if (orders.find(order_id) == orders.end()) {
            err = "Target order does not exist for compensation";
            return false;
        }
        return true;
    }

    bool Execute(std::unordered_map<uint64_t, Order>& /*orders*/, OrderEventBus& /*bus*/, std::string& /*err*/) override {
        return true;
    }

    bool Undo(std::unordered_map<uint64_t, Order>& /*orders*/, OrderEventBus& /*bus*/, std::string& /*err*/) override {
        return false;
    }

    void Serialize(std::ostream& os) const override {
        os.write(reinterpret_cast<const char*>(&order_id), sizeof(order_id));
        os.write(reinterpret_cast<const char*>(&target_lsn), sizeof(target_lsn));
    }

    void Deserialize(std::istream& is) override {
        is.read(reinterpret_cast<char*>(&order_id), sizeof(order_id));
        is.read(reinterpret_cast<char*>(&target_lsn), sizeof(target_lsn));
    }
};

// Factory function for command deserialization
inline std::unique_ptr<ICommand> CreateCommandFromType(CommandType type) {
    switch (type) {
        case CommandType::CMD_CREATE_ORDER:       return std::make_unique<CreateOrderCommand>();
        case CommandType::CMD_AUTHORIZE_ORDER:    return std::make_unique<AuthorizeOrderCommand>();
        case CommandType::CMD_CAPTURE_ORDER:      return std::make_unique<CaptureOrderCommand>();
        case CommandType::CMD_CANCEL_ORDER:       return std::make_unique<CancelOrderCommand>();
        case CommandType::CMD_COMPENSATION_UNDO:  return std::make_unique<CompensationUndoCommand>();
        default: return nullptr;
    }
}

// ============================================================================
// WRITE-AHEAD LOG (WAL) IMPLEMENTATION WITH MECHANICAL SYMPATHY
// ============================================================================

class WriteAheadLog {
private:
    std::string filepath_;
    std::ofstream write_stream_;
    std::atomic<uint64_t> current_lsn_{0};
    std::mutex wal_mutex_;

    static constexpr uint32_t WAL_MAGIC = 0x57414C31; // "WAL1"

public:
    explicit WriteAheadLog(std::string filepath) : filepath_(std::move(filepath)) {
        bool file_exists = fs::exists(filepath_);
        write_stream_.open(filepath_, std::ios::binary | std::ios::app);
        if (!file_exists) {
            write_stream_.write(reinterpret_cast<const char*>(&WAL_MAGIC), sizeof(WAL_MAGIC));
            write_stream_.flush();
        }
    }

    void Close() {
        std::lock_guard<std::mutex> lock(wal_mutex_);
        if (write_stream_.is_open()) {
            write_stream_.flush();
            write_stream_.close();
        }
    }

    ~WriteAheadLog() {
        Close();
    }

    uint64_t AppendAndSync(const ICommand& cmd) {
        std::lock_guard<std::mutex> lock(wal_mutex_);
        uint64_t lsn = ++current_lsn_;

        // Serialize command payload to memory buffer first
        std::stringstream ss;
        cmd.Serialize(ss);
        std::string payload = ss.str();

        uint8_t cmd_type = static_cast<uint8_t>(cmd.GetType());
        uint32_t payload_len = static_cast<uint32_t>(payload.size());

        // Calculate CRC32 over [lsn, cmd_type, payload_len, payload]
        std::vector<uint8_t> crc_buf;
        crc_buf.resize(sizeof(lsn) + sizeof(cmd_type) + sizeof(payload_len) + payload_len);
        size_t offset = 0;
        std::memcpy(crc_buf.data() + offset, &lsn, sizeof(lsn)); offset += sizeof(lsn);
        std::memcpy(crc_buf.data() + offset, &cmd_type, sizeof(cmd_type)); offset += sizeof(cmd_type);
        std::memcpy(crc_buf.data() + offset, &payload_len, sizeof(payload_len)); offset += sizeof(payload_len);
        std::memcpy(crc_buf.data() + offset, payload.data(), payload_len);

        uint32_t checksum = integrity::CalculateCRC32(crc_buf.data(), crc_buf.size());

        // Write Frame: [TotalRecordLen (4B)][Checksum (4B)][LSN (8B)][CmdType (1B)][PayloadLen (4B)][Payload]
        uint32_t record_len = static_cast<uint32_t>(sizeof(checksum) + sizeof(lsn) + sizeof(cmd_type) + sizeof(payload_len) + payload_len);
        write_stream_.write(reinterpret_cast<const char*>(&record_len), sizeof(record_len));
        write_stream_.write(reinterpret_cast<const char*>(&checksum), sizeof(checksum));
        write_stream_.write(reinterpret_cast<const char*>(&lsn), sizeof(lsn));
        write_stream_.write(reinterpret_cast<const char*>(&cmd_type), sizeof(cmd_type));
        write_stream_.write(reinterpret_cast<const char*>(&payload_len), sizeof(payload_len));
        write_stream_.write(payload.data(), payload_len);

        // Enforce physical durability (Mechanical Sympathy: Write-Ahead Flush Invariant)
        write_stream_.flush();
        return lsn;
    }

    size_t Replay(std::function<void(std::unique_ptr<ICommand>)> replay_callback) {
        std::lock_guard<std::mutex> lock(wal_mutex_);
        if (write_stream_.is_open()) {
            write_stream_.flush();
        }

        std::ifstream read_stream(filepath_, std::ios::binary);
        if (!read_stream) return 0;

        uint32_t magic = 0;
        read_stream.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        if (magic != WAL_MAGIC) {
            std::cerr << "  [WAL Error] Corrupted or invalid WAL magic header: 0x" 
                      << std::hex << magic << std::dec << "\n";
            return 0;
        }

        size_t replayed_count = 0;
        while (read_stream.peek() != EOF) {
            uint32_t record_len = 0;
            if (!read_stream.read(reinterpret_cast<char*>(&record_len), sizeof(record_len))) break;

            uint32_t stored_checksum = 0;
            read_stream.read(reinterpret_cast<char*>(&stored_checksum), sizeof(stored_checksum));

            uint64_t lsn = 0;
            read_stream.read(reinterpret_cast<char*>(&lsn), sizeof(lsn));

            uint8_t cmd_type_raw = 0;
            read_stream.read(reinterpret_cast<char*>(&cmd_type_raw), sizeof(cmd_type_raw));

            uint32_t payload_len = 0;
            read_stream.read(reinterpret_cast<char*>(&payload_len), sizeof(payload_len));

            std::vector<char> payload(payload_len);
            read_stream.read(payload.data(), payload_len);

            // Verify integrity
            std::vector<uint8_t> crc_buf;
            crc_buf.resize(sizeof(lsn) + sizeof(cmd_type_raw) + sizeof(payload_len) + payload_len);
            size_t off = 0;
            std::memcpy(crc_buf.data() + off, &lsn, sizeof(lsn)); off += sizeof(lsn);
            std::memcpy(crc_buf.data() + off, &cmd_type_raw, sizeof(cmd_type_raw)); off += sizeof(cmd_type_raw);
            std::memcpy(crc_buf.data() + off, &payload_len, sizeof(payload_len)); off += sizeof(payload_len);
            std::memcpy(crc_buf.data() + off, payload.data(), payload_len);

            uint32_t computed_checksum = integrity::CalculateCRC32(crc_buf.data(), crc_buf.size());
            if (computed_checksum != stored_checksum) {
                std::cerr << "  [WAL Error] CRC32 Mismatch at LSN " << lsn 
                          << "! Expected 0x" << std::hex << stored_checksum 
                          << " but got 0x" << computed_checksum << std::dec << "\n";
                break;
            }

            CommandType type = static_cast<CommandType>(cmd_type_raw);
            auto cmd = CreateCommandFromType(type);
            if (!cmd) {
                std::cerr << "  [WAL Error] Unknown command type: " << static_cast<int>(cmd_type_raw) << "\n";
                break;
            }
            cmd->lsn = lsn;
            std::string payload_str(payload.begin(), payload.end());
            std::stringstream ss(payload_str);
            cmd->Deserialize(ss);

            replay_callback(std::move(cmd));
            replayed_count++;
            if (lsn > current_lsn_) current_lsn_ = lsn;
        }

        return replayed_count;
    }
};

// ============================================================================
// HIGH-PERFORMANCE COMMAND EXECUTION ENGINE WITH UNDO/REDO & RECOVERY
// ============================================================================

class OrderExecutionEngine {
private:
    std::unordered_map<uint64_t, Order> orders_;
    std::shared_ptr<IRequestInterceptor> interceptor_chain_{nullptr};
    std::shared_ptr<WriteAheadLog> wal_{nullptr};
    OrderEventBus event_bus_;
    std::vector<std::unique_ptr<ICommand>> undo_stack_;
    std::vector<std::unique_ptr<ICommand>> redo_stack_;
    std::mutex engine_mutex_;

public:
    OrderExecutionEngine(std::shared_ptr<WriteAheadLog> wal,
                         std::shared_ptr<IRequestInterceptor> interceptor)
        : interceptor_chain_(std::move(interceptor)), wal_(std::move(wal)) {}

    OrderEventBus& GetEventBus() { return event_bus_; }

    bool Dispatch(const RequestContext& ctx, std::unique_ptr<ICommand> cmd, std::string& err) {
        std::lock_guard<std::mutex> lock(engine_mutex_);

        // 1. Interceptor Chain validation (Short-Circuit Evaluation)
        Order dummy_order;
        auto it = orders_.find(cmd->order_id);
        if (it != orders_.end()) {
            dummy_order = it->second;
        } else if (auto create_cmd = dynamic_cast<CreateOrderCommand*>(cmd.get())) {
            dummy_order.order_id = create_cmd->order_id;
            dummy_order.amount_cents = create_cmd->amount_cents;
            dummy_order.currency = create_cmd->currency;
        }

        if (interceptor_chain_) {
            InterceptorStatus status = interceptor_chain_->Intercept(ctx, dummy_order, err);
            if (status != InterceptorStatus::PROCEED) {
                return false;
            }
        }

        // 2. Pre-check business and FSM invariants before committing to WAL
        if (!cmd->CanExecute(orders_, err)) {
            return false;
        }

        // 3. Append to Write-Ahead Log BEFORE mutating memory (Durability Invariant)
        uint64_t assigned_lsn = wal_->AppendAndSync(*cmd);
        cmd->lsn = assigned_lsn;

        // 4. Execute Command on in-memory domain model (Finite State Machine Transition)
        if (!cmd->Execute(orders_, event_bus_, err)) {
            return false;
        }

        // 5. Record to Undo Stack & Flush Redo Stack
        undo_stack_.push_back(std::move(cmd));
        redo_stack_.clear();
        return true;
    }

    bool Undo(std::string& err) {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        if (undo_stack_.empty()) {
            err = "Undo stack is empty";
            return false;
        }

        auto cmd = std::move(undo_stack_.back());
        undo_stack_.pop_back();

        if (!cmd->Undo(orders_, event_bus_, err)) {
            undo_stack_.push_back(std::move(cmd));
            return false;
        }

        // Log Compensation Undo record to WAL (ARIES CLR)
        CompensationUndoCommand comp_cmd(cmd->order_id, cmd->lsn);
        wal_->AppendAndSync(comp_cmd);

        redo_stack_.push_back(std::move(cmd));
        return true;
    }

    bool Redo(std::string& err) {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        if (redo_stack_.empty()) {
            err = "Redo stack is empty";
            return false;
        }

        auto cmd = std::move(redo_stack_.back());
        redo_stack_.pop_back();

        if (!cmd->Execute(orders_, event_bus_, err)) {
            redo_stack_.push_back(std::move(cmd));
            return false;
        }

        // Redo is logged as forward execution
        wal_->AppendAndSync(*cmd);

        undo_stack_.push_back(std::move(cmd));
        return true;
    }

    void ReplayFromWAL() {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        orders_.clear();
        undo_stack_.clear();
        redo_stack_.clear();

        // Pass 1: Read all records and track compensations
        std::vector<std::unique_ptr<ICommand>> commands;
        wal_->Replay([&commands](std::unique_ptr<ICommand> cmd) {
            commands.push_back(std::move(cmd));
        });

        // Pass 2: Execute forward operations and compensations sequentially
        for (auto& cmd : commands) {
            std::string err;
            if (cmd->GetType() == CommandType::CMD_COMPENSATION_UNDO) {
                auto comp = dynamic_cast<CompensationUndoCommand*>(cmd.get());
                for (auto it = undo_stack_.rbegin(); it != undo_stack_.rend(); ++it) {
                    if ((*it)->lsn == comp->target_lsn) {
                        (*it)->Undo(orders_, event_bus_, err);
                        break;
                    }
                }
            } else {
                if (cmd->Execute(orders_, event_bus_, err)) {
                    undo_stack_.push_back(std::move(cmd));
                } else {
                    std::cerr << "  [Recovery Error] Replay failed at LSN " 
                              << cmd->lsn << ": " << err << "\n";
                }
            }
        }
        std::cout << "  [Crash Recovery Engine] Replayed " << commands.size() 
                  << " records from persistent WAL.\n";
    }

    const Order* GetOrder(uint64_t order_id) {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        auto it = orders_.find(order_id);
        if (it != orders_.end()) return &it->second;
        return nullptr;
    }

    size_t OrderCount() {
        std::lock_guard<std::mutex> lock(engine_mutex_);
        return orders_.size();
    }
};

// ============================================================================
// MAIN VERIFICATION & DEMONSTRATION HARNESS
// ============================================================================

int main() {
    std::cout << "====================================================================\n";
    std::cout << " DAY 45 PRODUCTION LAB: FINITE STATE MACHINE & COMMAND WAL ENGINE\n";
    std::cout << "====================================================================\n\n";

    const std::string wal_path = (fs::temp_directory_path() / "day_45_order_wal.bin").string();
    if (fs::exists(wal_path)) {
        fs::remove(wal_path);
    }

    // 1. Verify Compile-Time Policy Strategy (Zero-Allocation Compression)
    std::cout << "[Step 1] Verifying Compile-Time Policy-Based Design Strategy...\n";
    std::vector<uint8_t> raw_data = {0xAA, 0xAA, 0xAA, 0xBB, 0xBB, 0xCC};
    auto rle_compressed = StorageCompressor<ByteRunLengthCompressionPolicy>::Pack(raw_data);
    auto rle_decompressed = StorageCompressor<ByteRunLengthCompressionPolicy>::Unpack(rle_compressed);
    assert(raw_data == rle_decompressed);
    std::cout << "  -> Policy: " << StorageCompressor<ByteRunLengthCompressionPolicy>::GetPolicyName()
              << " | Raw: " << raw_data.size() << "B -> Compressed: " << rle_compressed.size() << "B (Verified!)\n\n";

    // 2. Initialize Event Bus and Observers (Observer Pattern)
    auto audit_observer = std::make_shared<AuditLogObserver>();
    auto metrics_observer = std::make_shared<MetricsObserver>();

    // 3. Assemble Interceptor Chain (Chain of Responsibility)
    auto auth_interceptor = std::make_shared<AuthenticationInterceptor>();
    auto rate_limiter = std::make_shared<RateLimiterInterceptor>(50);
    auto validator = std::make_shared<ValidationInterceptor>();

    auth_interceptor->SetNext(rate_limiter);
    rate_limiter->SetNext(validator);

    // 4. Initialize WAL and Execution Engine
    auto wal = std::make_shared<WriteAheadLog>(wal_path);
    OrderExecutionEngine engine(wal, auth_interceptor);

    // Register Observers using weak references (Preventing Lapsed Listener Leaks)
    engine.GetEventBus().Subscribe(audit_observer);
    engine.GetEventBus().Subscribe(metrics_observer);

    std::cout << "[Step 2] Initialized Engine with " 
              << engine.GetEventBus().ActiveObserverCount() << " Active Observers.\n\n";

    // Request contexts
    RequestContext valid_ctx{101, "VALID_PROD_KEY_999", 1000, false};
    RequestContext invalid_key_ctx{102, "REVOKED_KEY", 1000, false};

    // 5. Test Chain of Responsibility: Intercepting Unauthorized Request
    std::cout << "[Step 3] Testing Chain of Responsibility: Intercepting Revoked Key...\n";
    std::string err;
    auto blocked_cmd = std::make_unique<CreateOrderCommand>(8888, 501, 15000, "USD");
    bool dispatched = engine.Dispatch(invalid_key_ctx, std::move(blocked_cmd), err);
    assert(!dispatched);
    std::cout << "  -> Rejected as expected: " << err << "\n\n";

    // 6. Test Happy Path Transitions: PENDING -> AUTHORIZED -> CAPTURED
    std::cout << "[Step 4] Executing Happy Path Lifecycle (Strategy + FSM + WAL)...\n";
    
    // Command 1: Create Order
    auto cmd1 = std::make_unique<CreateOrderCommand>(1001, 501, 25000, "USD");
    bool res1 = engine.Dispatch(valid_ctx, std::move(cmd1), err);
    assert(res1);

    // Command 2: Authorize Payment via Stripe Strategy
    auto stripe_strategy = std::make_shared<StripeRoutingStrategy>();
    auto cmd2 = std::make_unique<AuthorizeOrderCommand>(1001, stripe_strategy);
    bool res2 = engine.Dispatch(valid_ctx, std::move(cmd2), err);
    assert(res2);

    // Command 3: Capture Funds
    auto cmd3 = std::make_unique<CaptureOrderCommand>(1001);
    bool res3 = engine.Dispatch(valid_ctx, std::move(cmd3), err);
    assert(res3);

    const Order* ord1 = engine.GetOrder(1001);
    assert(ord1 != nullptr);
    assert(ord1->state == OrderState::CAPTURED);
    std::cout << "  Order 1001 Final State: " << OrderStateToString(ord1->state) << "\n\n";

    // 7. Test FSM Invariant Protection: Illegal State Transition
    std::cout << "[Step 5] Testing FSM Invariant: Attempting Illegal Transition (CAPTURED -> CANCELLED)...\n";
    auto illegal_cmd = std::make_unique<CancelOrderCommand>(1001);
    bool res_illegal = engine.Dispatch(valid_ctx, std::move(illegal_cmd), err);
    assert(!res_illegal);
    std::cout << "  -> Successfully Blocked Illegal Transition: " << err << "\n";
    assert(engine.GetOrder(1001)->state == OrderState::CAPTURED); // State preserved
    std::cout << "  -> State preserved safely as: " << OrderStateToString(engine.GetOrder(1001)->state) << "\n\n";

    // 8. Test Undo / Redo Execution with Compensation Logging
    std::cout << "[Step 6] Testing Transactional Undo / Redo on Order 2002...\n";
    auto cmd_new = std::make_unique<CreateOrderCommand>(2002, 602, 50000, "EUR");
    assert(engine.Dispatch(valid_ctx, std::move(cmd_new), err));

    auto adyen_strategy = std::make_shared<AdyenRoutingStrategy>();
    auto cmd_auth = std::make_unique<AuthorizeOrderCommand>(2002, adyen_strategy);
    assert(engine.Dispatch(valid_ctx, std::move(cmd_auth), err));
    assert(engine.GetOrder(2002)->state == OrderState::AUTHORIZED);

    std::cout << "  Order 2002 state before Undo: " << OrderStateToString(engine.GetOrder(2002)->state) << "\n";
    std::cout << "  Executing Undo (Authorization Rollback)...\n";
    assert(engine.Undo(err));
    assert(engine.GetOrder(2002)->state == OrderState::PENDING);
    std::cout << "  Order 2002 state after Undo: " << OrderStateToString(engine.GetOrder(2002)->state) << "\n";

    std::cout << "  Executing Redo (Re-apply Authorization)...\n";
    assert(engine.Redo(err));
    assert(engine.GetOrder(2002)->state == OrderState::AUTHORIZED);
    std::cout << "  Order 2002 state after Redo: " << OrderStateToString(engine.GetOrder(2002)->state) << "\n\n";

    // Order 3003: Demonstrate an Undo that persists rolled back
    std::cout << "[Step 7] Testing Persistent Undo on Order 3003...\n";
    auto cmd_3003 = std::make_unique<CreateOrderCommand>(3003, 703, 12000, "USD");
    assert(engine.Dispatch(valid_ctx, std::move(cmd_3003), err));
    auto cmd_auth_3003 = std::make_unique<AuthorizeOrderCommand>(3003, stripe_strategy);
    assert(engine.Dispatch(valid_ctx, std::move(cmd_auth_3003), err));
    assert(engine.GetOrder(3003)->state == OrderState::AUTHORIZED);
    assert(engine.Undo(err)); // Reverted to PENDING, WAL receives CompensationUndoCommand
    assert(engine.GetOrder(3003)->state == OrderState::PENDING);
    std::cout << "  Order 3003 safely rolled back to PENDING.\n\n";

    // 9. Test Observer Memory Leak Prevention (Lapsed Listener cleanup)
    std::cout << "[Step 8] Testing Observer Weak Pointer Scope & Auto-Pruning...\n";
    {
        auto temporary_observer = std::make_shared<AuditLogObserver>();
        engine.GetEventBus().Subscribe(temporary_observer);
        std::cout << "  Active Observers (Temporary scope active): " 
                  << engine.GetEventBus().ActiveObserverCount() << "\n";
    } // temporary_observer deallocated here!
    std::cout << "  Active Observers after temporary listener dropped: " 
              << engine.GetEventBus().ActiveObserverCount() << " (Zero memory leak!)\n\n";

    // 10. Crash Simulation & Recovery Replay from Persistent WAL
    std::cout << "[Step 9] Simulating Hard Process Crash & WAL Recovery Replay...\n";
    std::cout << "  Simulating crash: flushing and closing primary WAL handle...\n";
    wal->Close();
    std::cout << "  Destroying in-memory OrderExecutionEngine...\n";
    
    // Simulate crash by creating an entirely clean engine pointing to the same WAL
    auto recovery_wal = std::make_shared<WriteAheadLog>(wal_path);
    OrderExecutionEngine recovered_engine(recovery_wal, auth_interceptor);
    recovered_engine.GetEventBus().Subscribe(audit_observer);

    assert(recovered_engine.OrderCount() == 0);
    std::cout << "  Clean Engine instantiated. Orders in memory: " << recovered_engine.OrderCount() << "\n";
    std::cout << "  Replaying transaction log from NVMe disk...\n";

    recovered_engine.ReplayFromWAL();

    // Verify state reconstitution
    const Order* rec1 = recovered_engine.GetOrder(1001);
    const Order* rec2 = recovered_engine.GetOrder(2002);
    const Order* rec3 = recovered_engine.GetOrder(3003);

    assert(rec1 != nullptr);
    assert(rec1->state == OrderState::CAPTURED);
    assert(rec2 != nullptr);
    assert(rec2->state == OrderState::AUTHORIZED);
    assert(rec3 != nullptr);
    assert(rec3->state == OrderState::PENDING); // Verified that persistent compensation undo was applied!

    std::cout << "  -> Order 1001 Recovered State: " << OrderStateToString(rec1->state) 
              << " (" << rec1->amount_cents << " cents)\n";
    std::cout << "  -> Order 2002 Recovered State: " << OrderStateToString(rec2->state) 
              << " (" << rec2->amount_cents << " cents)\n";
    std::cout << "  -> Order 3003 Recovered State: " << OrderStateToString(rec3->state) 
              << " (" << rec3->amount_cents << " cents - Persistently Rolled Back!)\n";

    std::cout << "\n====================================================================\n";
    std::cout << " ALL DAY 45 BEHAVIORAL GOF & WAL RECOVERY TESTS PASSED SECURELY!\n";
    std::cout << "====================================================================\n";

    // Clean up test WAL file
    if (fs::exists(wal_path)) {
        fs::remove(wal_path);
    }

    return 0;
}
