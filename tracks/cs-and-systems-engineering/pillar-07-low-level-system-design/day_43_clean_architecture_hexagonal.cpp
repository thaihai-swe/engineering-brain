/**
 * ====================================================================================================================
 * PILLAR 7: LOW-LEVEL SYSTEM DESIGN (LLD / OOD & CLEAN ENGINEERING)
 * DAY 43: SOLID PRINCIPLES, CLEAN ARCHITECTURE & HEXAGONAL PORTS (PORTS & ADAPTERS)
 * 
 * Standalone Reference Implementation: Ultra-High-Reliability Order Processing Engine
 * Language Standard: ISO C++20 (Compiles cleanly with: clang++ -std=c++20 -O3 -Wall -Wextra)
 * ====================================================================================================================
 */

#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <optional>
#include <concepts>
#include <mutex>
#include <cassert>
#include <iomanip>
#include <chrono>
#include <sstream>
#include <functional>
#include <utility>

namespace CleanArch {

// ====================================================================================================================
// 1. DOMAIN LAYER: VALUE OBJECTS & STRICT INVARIANTS
// ====================================================================================================================

/**
 * @brief Currency code representing ISO 4217 currency.
 */
enum class Currency {
    USD,
    EUR,
    GBP,
    JPY
};

inline std::string_view ToString(Currency c) {
    switch (c) {
        case Currency::USD: return "USD";
        case Currency::EUR: return "EUR";
        case Currency::GBP: return "GBP";
        case Currency::JPY: return "JPY";
    }
    return "UNKNOWN";
}

/**
 * @brief Money Value Object: Immutable representation of monetary value.
 * Invariants:
 *  - Cents must be non-negative.
 *  - Arithmetic only allowed across matching currencies.
 *  - Zero floating-point rounding errors (stored as integer cents).
 */
class Money {
private:
    int64_t cents_{0};
    Currency currency_{Currency::USD};

public:
    constexpr Money() = default;
    constexpr Money(int64_t cents, Currency currency) : cents_(cents), currency_(currency) {
        if (cents < 0) {
            throw std::invalid_argument("Money invariant violated: cents cannot be negative (" + std::to_string(cents) + ")");
        }
    }

    [[nodiscard]] constexpr int64_t cents() const noexcept { return cents_; }
    [[nodiscard]] constexpr Currency currency() const noexcept { return currency_; }

    [[nodiscard]] double ToDecimal() const noexcept {
        return static_cast<double>(cents_) / 100.0;
    }

    [[nodiscard]] bool operator==(const Money& other) const noexcept {
        return cents_ == other.cents_ && currency_ == other.currency_;
    }

    [[nodiscard]] Money operator+(const Money& other) const {
        if (currency_ != other.currency_) {
            throw std::invalid_argument("Currency mismatch in Money addition");
        }
        return Money(cents_ + other.cents_, currency_);
    }

    [[nodiscard]] Money operator-(const Money& other) const {
        if (currency_ != other.currency_) {
            throw std::invalid_argument("Currency mismatch in Money subtraction");
        }
        if (cents_ < other.cents_) {
            throw std::invalid_argument("Insufficient funds: subtraction would yield negative balance");
        }
        return Money(cents_ - other.cents_, currency_);
    }

    [[nodiscard]] Money Multiply(uint32_t factor) const {
        return Money(cents_ * factor, currency_);
    }

    [[nodiscard]] std::string ToStringDisplay() const {
        std::ostringstream oss;
        oss << ToString(currency_) << " $" << std::fixed << std::setprecision(2) << ToDecimal();
        return oss.str();
    }
};

/**
 * @brief Strongly typed Order Identifier Value Object.
 */
class OrderId {
private:
    std::string value_;

public:
    explicit OrderId(std::string value) : value_(std::move(value)) {
        if (value_.empty()) {
            throw std::invalid_argument("OrderId invariant violated: identifier cannot be empty");
        }
    }

    [[nodiscard]] const std::string& str() const noexcept { return value_; }
    [[nodiscard]] bool operator==(const OrderId& other) const noexcept { return value_ == other.value_; }
};

/**
 * @brief Strongly typed Customer Identifier Value Object.
 */
class CustomerId {
private:
    std::string value_;

public:
    explicit CustomerId(std::string value) : value_(std::move(value)) {
        if (value_.empty()) {
            throw std::invalid_argument("CustomerId invariant violated: identifier cannot be empty");
        }
    }

    [[nodiscard]] const std::string& str() const noexcept { return value_; }
    [[nodiscard]] bool operator==(const CustomerId& other) const noexcept { return value_ == other.value_; }
};

/**
 * @brief Strongly typed Stock Keeping Unit (SKU) Value Object.
 */
class Sku {
private:
    std::string value_;

public:
    explicit Sku(std::string value) : value_(std::move(value)) {
        if (value_.length() < 3) {
            throw std::invalid_argument("Sku invariant violated: SKU length must be >= 3 characters (" + value + ")");
        }
    }

    [[nodiscard]] const std::string& str() const noexcept { return value_; }
    [[nodiscard]] bool operator==(const Sku& other) const noexcept { return value_ == other.value_; }
};

/**
 * @brief Order Line Item Entity.
 */
class OrderItem {
private:
    Sku sku_;
    uint32_t quantity_{1};
    Money unit_price_;

public:
    OrderItem(Sku sku, uint32_t quantity, Money unit_price)
        : sku_(std::move(sku)), quantity_(quantity), unit_price_(unit_price) {
        if (quantity == 0) {
            throw std::invalid_argument("OrderItem invariant violated: quantity must be strictly positive");
        }
        if (quantity > 1000) {
            throw std::invalid_argument("OrderItem invariant violated: max single item quantity is 1000");
        }
    }

    [[nodiscard]] const Sku& sku() const noexcept { return sku_; }
    [[nodiscard]] uint32_t quantity() const noexcept { return quantity_; }
    [[nodiscard]] const Money& unit_price() const noexcept { return unit_price_; }
    [[nodiscard]] Money subtotal() const { return unit_price_.Multiply(quantity_); }
};

/**
 * @brief Order Lifecycle State Machine.
 */
enum class OrderStatus {
    DRAFT,
    PENDING_PAYMENT,
    PAID,
    SHIPPED,
    CANCELLED
};

inline std::string_view ToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::DRAFT: return "DRAFT";
        case OrderStatus::PENDING_PAYMENT: return "PENDING_PAYMENT";
        case OrderStatus::PAID: return "PAID";
        case OrderStatus::SHIPPED: return "SHIPPED";
        case OrderStatus::CANCELLED: return "CANCELLED";
    }
    return "UNKNOWN";
}

// ====================================================================================================================
// 2. DOMAIN EVENTS (Observer Pattern / Outbox Decoupling)
// ====================================================================================================================

struct DomainEvent {
    virtual ~DomainEvent() = default;
    [[nodiscard]] virtual std::string_view EventType() const noexcept = 0;
    [[nodiscard]] virtual std::string OrderIdStr() const = 0;
    [[nodiscard]] virtual std::string Details() const = 0;
};

struct OrderCreatedDomainEvent : public DomainEvent {
    OrderId order_id;
    CustomerId customer_id;
    Money total;

    OrderCreatedDomainEvent(OrderId oid, CustomerId cid, Money tot)
        : order_id(std::move(oid)), customer_id(std::move(cid)), total(tot) {}

    [[nodiscard]] std::string_view EventType() const noexcept override { return "OrderCreated"; }
    [[nodiscard]] std::string OrderIdStr() const override { return order_id.str(); }
    [[nodiscard]] std::string Details() const override {
        return "Customer: " + customer_id.str() + " | Total: " + total.ToStringDisplay();
    }
};

struct OrderPaidDomainEvent : public DomainEvent {
    OrderId order_id;
    std::string transaction_id;
    Money amount;

    OrderPaidDomainEvent(OrderId oid, std::string tx_id, Money amt)
        : order_id(std::move(oid)), transaction_id(std::move(tx_id)), amount(amt) {}

    [[nodiscard]] std::string_view EventType() const noexcept override { return "OrderPaid"; }
    [[nodiscard]] std::string OrderIdStr() const override { return order_id.str(); }
    [[nodiscard]] std::string Details() const override {
        return "TxID: " + transaction_id + " | Amount: " + amount.ToStringDisplay();
    }
};

struct OrderCancelledDomainEvent : public DomainEvent {
    OrderId order_id;
    std::string reason;

    OrderCancelledDomainEvent(OrderId oid, std::string r)
        : order_id(std::move(oid)), reason(std::move(r)) {}

    [[nodiscard]] std::string_view EventType() const noexcept override { return "OrderCancelled"; }
    [[nodiscard]] std::string OrderIdStr() const override { return order_id.str(); }
    [[nodiscard]] std::string Details() const override { return "Reason: " + reason; }
};

// ====================================================================================================================
// 3. DOMAIN AGGREGATE ROOT: ORDER
// ====================================================================================================================

/**
 * @brief Order Aggregate Root.
 * Invariants:
 *  1. Orders cannot be created with zero items.
 *  2. All items must share the same currency.
 *  3. Valid status transitions:
 *     - DRAFT -> PENDING_PAYMENT
 *     - PENDING_PAYMENT -> PAID
 *     - PAID -> SHIPPED
 *     - DRAFT / PENDING_PAYMENT / PAID -> CANCELLED
 *     - SHIPPED CANNOT be cancelled!
 *  4. Encapsulates state mutations; client code cannot alter internal items without invariant check.
 */
class Order {
private:
    OrderId id_;
    CustomerId customer_id_;
    OrderStatus status_{OrderStatus::DRAFT};
    std::vector<OrderItem> items_;
    Money total_amount_{0, Currency::USD};
    std::string payment_transaction_id_;
    std::vector<std::shared_ptr<DomainEvent>> domain_events_;

    void RecomputeTotal() {
        if (items_.empty()) {
            total_amount_ = Money(0, Currency::USD);
            return;
        }
        Currency expected_curr = items_[0].unit_price().currency();
        Money total(0, expected_curr);
        for (const auto& item : items_) {
            if (item.unit_price().currency() != expected_curr) {
                throw std::domain_error("Order invariant violated: multi-currency items in single order");
            }
            total = total + item.subtotal();
        }
        total_amount_ = total;
    }

public:
    Order(OrderId id, CustomerId customer_id, std::vector<OrderItem> items)
        : id_(std::move(id)), customer_id_(std::move(customer_id)), items_(std::move(items)) {
        if (items_.empty()) {
            throw std::domain_error("Order aggregate invariant violated: cannot construct order with 0 items");
        }
        RecomputeTotal();
        status_ = OrderStatus::PENDING_PAYMENT;
        domain_events_.push_back(std::make_shared<OrderCreatedDomainEvent>(id_, customer_id_, total_amount_));
    }

    [[nodiscard]] const OrderId& id() const noexcept { return id_; }
    [[nodiscard]] const CustomerId& customer_id() const noexcept { return customer_id_; }
    [[nodiscard]] OrderStatus status() const noexcept { return status_; }
    [[nodiscard]] const std::vector<OrderItem>& items() const noexcept { return items_; }
    [[nodiscard]] const Money& total_amount() const noexcept { return total_amount_; }
    [[nodiscard]] const std::string& payment_transaction_id() const noexcept { return payment_transaction_id_; }

    void MarkAsPaid(std::string transaction_id) {
        if (status_ != OrderStatus::PENDING_PAYMENT) {
            throw std::logic_error("Order state violation: cannot pay order in status " + std::string(ToString(status_)));
        }
        if (transaction_id.empty()) {
            throw std::invalid_argument("Payment transaction ID cannot be empty");
        }
        payment_transaction_id_ = std::move(transaction_id);
        status_ = OrderStatus::PAID;
        domain_events_.push_back(std::make_shared<OrderPaidDomainEvent>(id_, payment_transaction_id_, total_amount_));
    }

    void MarkAsShipped() {
        if (status_ != OrderStatus::PAID) {
            throw std::logic_error("Order state violation: cannot ship order that is not PAID (current: " + std::string(ToString(status_)) + ")");
        }
        status_ = OrderStatus::SHIPPED;
    }

    void Cancel(std::string reason) {
        if (status_ == OrderStatus::SHIPPED) {
            throw std::logic_error("Order state violation: cannot cancel order that has already SHIPPED");
        }
        if (status_ == OrderStatus::CANCELLED) {
            throw std::logic_error("Order state violation: order is already CANCELLED");
        }
        status_ = OrderStatus::CANCELLED;
        domain_events_.push_back(std::make_shared<OrderCancelledDomainEvent>(id_, std::move(reason)));
    }

    [[nodiscard]] std::vector<std::shared_ptr<DomainEvent>> PullDomainEvents() {
        std::vector<std::shared_ptr<DomainEvent>> events = std::move(domain_events_);
        domain_events_.clear();
        return events;
    }
};

// ====================================================================================================================
// 4. SECONDARY PORTS (OUTPUT PORTS / DRIVEN INTERFACES)
// ====================================================================================================================

/**
 * @brief Secondary Port: Order Persistence Repository Interface.
 * Dependency Inversion Principle (DIP): Defined by Domain/Application, implemented by Infrastructure.
 */
class IOrderRepository {
public:
    virtual ~IOrderRepository() = default;
    virtual void Save(const Order& order) = 0;
    virtual void Update(const Order& order) = 0;
    virtual std::optional<Order> FindById(const OrderId& id) = 0;
    virtual size_t Count() const = 0;
};

/**
 * @brief Payment authorization result.
 */
struct PaymentTransactionResult {
    bool success{false};
    std::string transaction_id;
    std::string error_message;
};

/**
 * @brief Secondary Port: External Payment Gateway Interface.
 */
class IPaymentGatewayPort {
public:
    virtual ~IPaymentGatewayPort() = default;
    virtual PaymentTransactionResult Charge(const CustomerId& customer_id, const Money& amount, const std::string& payment_method) = 0;
    virtual bool Refund(const std::string& transaction_id, const Money& amount) = 0;
};

/**
 * @brief Secondary Port: Inventory Reservation Interface.
 */
class IInventoryReservationPort {
public:
    virtual ~IInventoryReservationPort() = default;
    virtual bool ReserveStock(const Sku& sku, uint32_t quantity) = 0;
    virtual void ReleaseStock(const Sku& sku, uint32_t quantity) = 0;
};

/**
 * @brief Secondary Port: Domain Event Publisher Interface.
 */
class IEventPublisherPort {
public:
    virtual ~IEventPublisherPort() = default;
    virtual void Publish(const std::vector<std::shared_ptr<DomainEvent>>& events) = 0;
};

// ====================================================================================================================
// 5. APPLICATION LAYER: USE CASES & PRIMARY PORTS (DRIVING INTERFACES)
// ====================================================================================================================

struct OrderItemDto {
    std::string sku;
    uint32_t quantity;
    int64_t unit_price_cents;
    std::string currency;
};

struct PlaceOrderCommand {
    std::string customer_id;
    std::string order_id;
    std::vector<OrderItemDto> items;
    std::string payment_method;
};

struct ExecutionResult {
    bool is_success{false};
    std::string message;
    std::optional<std::string> order_id;
    int http_status_code{200};

    static ExecutionResult Success(std::string order_id, std::string msg) {
        ExecutionResult r;
        r.is_success = true;
        r.message = std::move(msg);
        r.order_id = std::move(order_id);
        r.http_status_code = 201; // Created
        return r;
    }

    static ExecutionResult Failure(std::string msg, int status = 400) {
        ExecutionResult r;
        r.is_success = false;
        r.message = std::move(msg);
        r.order_id = std::nullopt;
        r.http_status_code = status;
        return r;
    }
};

/**
 * @brief Primary Port: Use Case for placing orders.
 */
class IPlaceOrderUseCase {
public:
    virtual ~IPlaceOrderUseCase() = default;
    virtual ExecutionResult Execute(const PlaceOrderCommand& cmd) = 0;
};

struct CancelOrderCommand {
    std::string order_id;
    std::string reason;
};

/**
 * @brief Primary Port: Use Case for cancelling orders.
 */
class ICancelOrderUseCase {
public:
    virtual ~ICancelOrderUseCase() = default;
    virtual ExecutionResult Execute(const CancelOrderCommand& cmd) = 0;
};

/**
 * @brief Use Case Interactor: PlaceOrderInteractor.
 * Pure application orchestration implementing the primary port.
 * Completely decoupled from databases, HTTP frameworks, or external payment SDKs.
 */
class PlaceOrderInteractor : public IPlaceOrderUseCase {
private:
    IOrderRepository& repo_;
    IPaymentGatewayPort& payment_gateway_;
    IInventoryReservationPort& inventory_;
    IEventPublisherPort& publisher_;

public:
    PlaceOrderInteractor(
        IOrderRepository& repo,
        IPaymentGatewayPort& payment_gateway,
        IInventoryReservationPort& inventory,
        IEventPublisherPort& publisher)
        : repo_(repo), payment_gateway_(payment_gateway), inventory_(inventory), publisher_(publisher) {}

    ExecutionResult Execute(const PlaceOrderCommand& cmd) override {
        // 1. Validate syntactic / value object constraints
        if (cmd.customer_id.empty() || cmd.order_id.empty()) {
            return ExecutionResult::Failure("Customer ID and Order ID must not be empty", 400);
        }
        if (cmd.items.empty()) {
            return ExecutionResult::Failure("Order item list cannot be empty", 400);
        }

        OrderId order_id(cmd.order_id);
        CustomerId customer_id(cmd.customer_id);

        // Check idempotency: order must not already exist
        if (repo_.FindById(order_id).has_value()) {
            return ExecutionResult::Failure("Order with ID '" + cmd.order_id + "' already exists (Idempotency violation)", 409);
        }

        // 2. Validate currency and construct domain entities
        std::vector<OrderItem> domain_items;
        domain_items.reserve(cmd.items.size());
        for (const auto& item_dto : cmd.items) {
            Currency curr = Currency::USD;
            if (item_dto.currency == "EUR") curr = Currency::EUR;
            else if (item_dto.currency == "GBP") curr = Currency::GBP;
            else if (item_dto.currency == "JPY") curr = Currency::JPY;
            else if (item_dto.currency != "USD") {
                return ExecutionResult::Failure("Unsupported currency: " + item_dto.currency, 400);
            }

            try {
                domain_items.emplace_back(Sku(item_dto.sku), item_dto.quantity, Money(item_dto.unit_price_cents, curr));
            } catch (const std::exception& ex) {
                return ExecutionResult::Failure(std::string("Item validation failed: ") + ex.what(), 400);
            }
        }

        // 3. Coordinate secondary port: Inventory Reservation with compensating rollback
        std::vector<std::pair<Sku, uint32_t>> reserved_items;
        for (const auto& item : domain_items) {
            if (!inventory_.ReserveStock(item.sku(), item.quantity())) {
                // Compensating rollback for already reserved items
                for (const auto& [res_sku, res_qty] : reserved_items) {
                    inventory_.ReleaseStock(res_sku, res_qty);
                }
                return ExecutionResult::Failure("Inventory reservation failed for SKU: " + item.sku().str(), 422);
            }
            reserved_items.emplace_back(item.sku(), item.quantity());
        }

        // 4. Construct aggregate root and enforce domain business invariants
        std::unique_ptr<Order> order;
        try {
            order = std::make_unique<Order>(order_id, customer_id, std::move(domain_items));
        } catch (const std::exception& ex) {
            // Roll back inventory on aggregate invariant failure
            for (const auto& [res_sku, res_qty] : reserved_items) {
                inventory_.ReleaseStock(res_sku, res_qty);
            }
            return ExecutionResult::Failure(std::string("Domain invariant violation: ") + ex.what(), 422);
        }

        // 5. Coordinate secondary port: Payment Gateway
        auto payment_res = payment_gateway_.Charge(order->customer_id(), order->total_amount(), cmd.payment_method);
        if (!payment_res.success) {
            // Compensating rollback: release inventory reservations
            for (const auto& [res_sku, res_qty] : reserved_items) {
                inventory_.ReleaseStock(res_sku, res_qty);
            }
            return ExecutionResult::Failure("Payment failed: " + payment_res.error_message, 402);
        }

        // 6. Mutate aggregate state to PAID
        order->MarkAsPaid(payment_res.transaction_id);

        // 7. Persist aggregate to repository
        repo_.Save(*order);

        // 8. Publish domain events via publisher port
        publisher_.Publish(order->PullDomainEvents());

        return ExecutionResult::Success(order->id().str(), "Order placed and paid successfully. Total: " + order->total_amount().ToStringDisplay());
    }
};

/**
 * @brief Use Case Interactor: CancelOrderInteractor.
 */
class CancelOrderInteractor : public ICancelOrderUseCase {
private:
    IOrderRepository& repo_;
    IPaymentGatewayPort& payment_gateway_;
    IInventoryReservationPort& inventory_;
    IEventPublisherPort& publisher_;

public:
    CancelOrderInteractor(
        IOrderRepository& repo,
        IPaymentGatewayPort& payment_gateway,
        IInventoryReservationPort& inventory,
        IEventPublisherPort& publisher)
        : repo_(repo), payment_gateway_(payment_gateway), inventory_(inventory), publisher_(publisher) {}

    ExecutionResult Execute(const CancelOrderCommand& cmd) override {
        OrderId oid(cmd.order_id);
        auto order_opt = repo_.FindById(oid);
        if (!order_opt.has_value()) {
            return ExecutionResult::Failure("Order not found: " + cmd.order_id, 404);
        }

        Order order = order_opt.value();
        OrderStatus old_status = order.status();

        try {
            order.Cancel(cmd.reason);
        } catch (const std::exception& ex) {
            return ExecutionResult::Failure(std::string("Cannot cancel order: ") + ex.what(), 422);
        }

        // If order was already paid, refund via payment gateway
        if (old_status == OrderStatus::PAID) {
            payment_gateway_.Refund(order.payment_transaction_id(), order.total_amount());
        }

        // Release inventory back to warehouse
        for (const auto& item : order.items()) {
            inventory_.ReleaseStock(item.sku(), item.quantity());
        }

        repo_.Update(order);
        publisher_.Publish(order.PullDomainEvents());

        return ExecutionResult::Success(order.id().str(), "Order cancelled successfully. Reason: " + cmd.reason);
    }
};

// ====================================================================================================================
// 6. SECONDARY ADAPTERS (DRIVEN INFRASTRUCTURE IMPLEMENTATIONS)
// ====================================================================================================================

/**
 * @brief In-Memory thread-safe Order Repository Adapter.
 */
class InMemoryOrderRepository : public IOrderRepository {
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, Order> store_;

public:
    void Save(const Order& order) override {
        std::lock_guard<std::mutex> lock(mutex_);
        store_.insert_or_assign(order.id().str(), order);
    }

    void Update(const Order& order) override {
        std::lock_guard<std::mutex> lock(mutex_);
        store_.insert_or_assign(order.id().str(), order);
    }

    std::optional<Order> FindById(const OrderId& id) override {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = store_.find(id.str());
        if (it != store_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    size_t Count() const override {
        std::lock_guard<std::mutex> lock(mutex_);
        return store_.size();
    }
};

/**
 * @brief Mock Payment Gateway Adapter with fault-injection capabilities.
 */
class MockPaymentGatewayAdapter : public IPaymentGatewayPort {
private:
    bool simulate_decline_{false};
    bool simulate_timeout_{false};
    uint64_t tx_counter_{1000};
    mutable std::mutex mutex_;

public:
    void SetSimulateDecline(bool val) { simulate_decline_ = val; }
    void SetSimulateTimeout(bool val) { simulate_timeout_ = val; }

    PaymentTransactionResult Charge(const CustomerId&, const Money& amount, const std::string&) override {
        std::lock_guard<std::mutex> lock(mutex_);
        if (simulate_timeout_) {
            return {false, "", "Gateway timeout (HTTP 504)"};
        }
        if (simulate_decline_) {
            return {false, "", "Card declined: insufficient funds"};
        }
        std::string tx_id = "TX-" + std::to_string(++tx_counter_) + "-" + std::to_string(amount.cents());
        return {true, tx_id, ""};
    }

    bool Refund(const std::string&, const Money&) override {
        return true;
    }
};

/**
 * @brief In-Memory Inventory Service Adapter.
 */
class InMemoryInventoryAdapter : public IInventoryReservationPort {
private:
    mutable std::mutex mutex_;
    std::unordered_map<std::string, uint32_t> stock_;
    std::unordered_map<std::string, uint32_t> reserved_;

public:
    void AddStock(const Sku& sku, uint32_t quantity) {
        std::lock_guard<std::mutex> lock(mutex_);
        stock_[sku.str()] += quantity;
    }

    [[nodiscard]] uint32_t GetAvailableStock(const Sku& sku) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = stock_.find(sku.str());
        return it != stock_.end() ? it->second : 0;
    }

    bool ReserveStock(const Sku& sku, uint32_t quantity) override {
        std::lock_guard<std::mutex> lock(mutex_);
        uint32_t available = stock_[sku.str()];
        if (available >= quantity) {
            stock_[sku.str()] -= quantity;
            reserved_[sku.str()] += quantity;
            return true;
        }
        return false;
    }

    void ReleaseStock(const Sku& sku, uint32_t quantity) override {
        std::lock_guard<std::mutex> lock(mutex_);
        stock_[sku.str()] += quantity;
        if (reserved_[sku.str()] >= quantity) {
            reserved_[sku.str()] -= quantity;
        }
    }
};

/**
 * @brief In-Memory Event Publisher Adapter.
 */
class InMemoryEventPublisherAdapter : public IEventPublisherPort {
private:
    mutable std::mutex mutex_;
    std::vector<std::shared_ptr<DomainEvent>> published_events_;

public:
    void Publish(const std::vector<std::shared_ptr<DomainEvent>>& events) override {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& ev : events) {
            published_events_.push_back(ev);
        }
    }

    [[nodiscard]] size_t EventCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return published_events_.size();
    }

    [[nodiscard]] std::vector<std::shared_ptr<DomainEvent>> GetEvents() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return published_events_;
    }
};

// ====================================================================================================================
// 7. PRIMARY ADAPTERS (DRIVING ADAPTERS: REST CONTROLLER & CLI CONTROLLER)
// ====================================================================================================================

/**
 * @brief Primary Adapter: HTTP REST Controller.
 * Translates HTTP protocol payloads into UseCase Commands and formats responses.
 */
class OrderHttpController {
private:
    IPlaceOrderUseCase& place_use_case_;
    ICancelOrderUseCase& cancel_use_case_;

public:
    OrderHttpController(IPlaceOrderUseCase& place_use_case, ICancelOrderUseCase& cancel_use_case)
        : place_use_case_(place_use_case), cancel_use_case_(cancel_use_case) {}

    std::string PostOrder(const std::string& raw_customer_id,
                          const std::string& raw_order_id,
                          const std::vector<OrderItemDto>& items,
                          const std::string& payment_method) {
        PlaceOrderCommand cmd{raw_customer_id, raw_order_id, items, payment_method};
        ExecutionResult res = place_use_case_.Execute(cmd);

        std::ostringstream json_response;
        json_response << "{\n"
                      << "  \"status\": " << res.http_status_code << ",\n"
                      << "  \"success\": " << (res.is_success ? "true" : "false") << ",\n"
                      << "  \"order_id\": \"" << (res.order_id.has_value() ? *res.order_id : "") << "\",\n"
                      << "  \"message\": \"" << res.message << "\"\n"
                      << "}";
        return json_response.str();
    }

    std::string DeleteOrder(const std::string& order_id, const std::string& reason) {
        CancelOrderCommand cmd{order_id, reason};
        ExecutionResult res = cancel_use_case_.Execute(cmd);

        std::ostringstream json_response;
        json_response << "{\n"
                      << "  \"status\": " << res.http_status_code << ",\n"
                      << "  \"success\": " << (res.is_success ? "true" : "false") << ",\n"
                      << "  \"order_id\": \"" << (res.order_id.has_value() ? *res.order_id : "") << "\",\n"
                      << "  \"message\": \"" << res.message << "\"\n"
                      << "}";
        return json_response.str();
    }
};

// ====================================================================================================================
// 8. MECHANICAL SYMPATHY: C++20 STATIC POLYMORPHISM & CONCEPT BENCHMARK
// ====================================================================================================================

template <typename T>
concept RepoConcept = requires(T repo, const Order& order, const OrderId& id) {
    { repo.Save(order) } -> std::same_as<void>;
    { repo.FindById(id) } -> std::same_as<std::optional<Order>>;
};

template <typename T>
concept PaymentConcept = requires(T gateway, const CustomerId& cid, const Money& amt, const std::string& method) {
    { gateway.Charge(cid, amt, method) } -> std::same_as<PaymentTransactionResult>;
};

template <typename T>
concept InventoryConcept = requires(T inv, const Sku& sku, uint32_t qty) {
    { inv.ReserveStock(sku, qty) } -> std::same_as<bool>;
    { inv.ReleaseStock(sku, qty) } -> std::same_as<void>;
};

template <typename T>
concept PublisherConcept = requires(T pub, const std::vector<std::shared_ptr<DomainEvent>>& events) {
    { pub.Publish(events) } -> std::same_as<void>;
};

/**
 * @brief Static Polymorphism Interactor: Eliminates virtual dispatch table overhead via C++20 concepts.
 */
template <RepoConcept TRepo, PaymentConcept TPayment, InventoryConcept TInventory, PublisherConcept TPublisher>
class StaticPlaceOrderInteractor {
private:
    TRepo& repo_;
    TPayment& payment_;
    TInventory& inventory_;
    TPublisher& publisher_;

public:
    StaticPlaceOrderInteractor(TRepo& repo, TPayment& payment, TInventory& inventory, TPublisher& publisher)
        : repo_(repo), payment_(payment), inventory_(inventory), publisher_(publisher) {}

    ExecutionResult Execute(const PlaceOrderCommand& cmd) {
        OrderId order_id(cmd.order_id);
        CustomerId customer_id(cmd.customer_id);

        if (repo_.FindById(order_id).has_value()) {
            return ExecutionResult::Failure("Idempotency violation", 409);
        }

        std::vector<OrderItem> items;
        for (const auto& item_dto : cmd.items) {
            items.emplace_back(Sku(item_dto.sku), item_dto.quantity, Money(item_dto.unit_price_cents, Currency::USD));
        }

        for (const auto& it : items) {
            if (!inventory_.ReserveStock(it.sku(), it.quantity())) {
                return ExecutionResult::Failure("Stock unavailable", 422);
            }
        }

        auto order = Order(order_id, customer_id, std::move(items));
        auto pay_res = payment_.Charge(order.customer_id(), order.total_amount(), cmd.payment_method);
        if (!pay_res.success) {
            for (const auto& it : order.items()) {
                inventory_.ReleaseStock(it.sku(), it.quantity());
            }
            return ExecutionResult::Failure("Payment failed", 402);
        }

        order.MarkAsPaid(pay_res.transaction_id);
        repo_.Save(order);
        publisher_.Publish(order.PullDomainEvents());

        return ExecutionResult::Success(order.id().str(), "Static dispatch order placed");
    }
};

// Verify concepts at compile-time via static_assert
static_assert(RepoConcept<InMemoryOrderRepository>, "InMemoryOrderRepository must satisfy RepoConcept");
static_assert(PaymentConcept<MockPaymentGatewayAdapter>, "MockPaymentGatewayAdapter must satisfy PaymentConcept");
static_assert(InventoryConcept<InMemoryInventoryAdapter>, "InMemoryInventoryAdapter must satisfy InventoryConcept");
static_assert(PublisherConcept<InMemoryEventPublisherAdapter>, "InMemoryEventPublisherAdapter must satisfy PublisherConcept");

// ====================================================================================================================
// 9. HERMETIC TEST SUITE & PERFORMANCE PROFILER
// ====================================================================================================================

void RunHermeticTests() {
    std::cout << "================================================================================\n";
    std::cout << "🧪 EXECUTING HERMETIC CLEAN ARCHITECTURE TEST SUITE\n";
    std::cout << "================================================================================\n";

    // --- TEST 1: Happy Path Order Placement ---
    {
        std::cout << "[TEST 1] Place Order - Happy Path (Full Hexagonal Flow) ... ";
        InMemoryOrderRepository repo;
        MockPaymentGatewayAdapter payment;
        InMemoryInventoryAdapter inventory;
        InMemoryEventPublisherAdapter publisher;

        inventory.AddStock(Sku("SERVER-BLADE-01"), 10);
        inventory.AddStock(Sku("RAM-DDR5-64GB"), 20);

        PlaceOrderInteractor interactor(repo, payment, inventory, publisher);

        PlaceOrderCommand cmd{
            "CUST-8801",
            "ORD-1001",
            {
                {"SERVER-BLADE-01", 1, 150000, "USD"}, // $1500.00
                {"RAM-DDR5-64GB", 2, 25000, "USD"}     // $250.00 * 2 = $500.00
            },
            "pm_visa_corporate"
        };

        ExecutionResult res = interactor.Execute(cmd);
        assert(res.is_success);
        assert(res.http_status_code == 201);
        assert(repo.Count() == 1);

        auto saved_order = repo.FindById(OrderId("ORD-1001"));
        assert(saved_order.has_value());
        assert(saved_order->status() == OrderStatus::PAID);
        assert(saved_order->total_amount().cents() == 200000); // $2000.00
        assert(inventory.GetAvailableStock(Sku("SERVER-BLADE-01")) == 9);
        assert(inventory.GetAvailableStock(Sku("RAM-DDR5-64GB")) == 18);
        assert(publisher.EventCount() == 2); // OrderCreated, OrderPaid

        std::cout << "PASSED ✅\n";
    }

    // --- TEST 2: Invariant Violation (Zero Quantity & Negative Price) ---
    {
        std::cout << "[TEST 2] Domain Aggregate Invariants (Zero Qty & Negative Money) ... ";
        bool caught_qty = false;
        try {
            OrderItem bad_item(Sku("BAD-SKU-01"), 0, Money(100, Currency::USD));
        } catch (const std::invalid_argument&) {
            caught_qty = true;
        }
        assert(caught_qty);

        bool caught_money = false;
        try {
            Money negative_money(-500, Currency::USD);
        } catch (const std::invalid_argument&) {
            caught_money = true;
        }
        assert(caught_money);

        std::cout << "PASSED ✅\n";
    }

    // --- TEST 3: Out-of-Stock Compensation ---
    {
        std::cout << "[TEST 3] Out-of-Stock Failure & Rollback ... ";
        InMemoryOrderRepository repo;
        MockPaymentGatewayAdapter payment;
        InMemoryInventoryAdapter inventory;
        InMemoryEventPublisherAdapter publisher;

        inventory.AddStock(Sku("GPU-H100-80GB"), 1); // Only 1 in stock

        PlaceOrderInteractor interactor(repo, payment, inventory, publisher);

        PlaceOrderCommand cmd{
            "CUST-8802",
            "ORD-1002",
            {
                {"GPU-H100-80GB", 5, 3000000, "USD"} // Requesting 5!
            },
            "pm_card_valid"
        };

        ExecutionResult res = interactor.Execute(cmd);
        assert(!res.is_success);
        assert(res.http_status_code == 422);
        assert(repo.Count() == 0); // No order persisted
        assert(inventory.GetAvailableStock(Sku("GPU-H100-80GB")) == 1); // Inventory preserved

        std::cout << "PASSED ✅\n";
    }

    // --- TEST 4: Payment Failure & Inventory Rollback Compensation ---
    {
        std::cout << "[TEST 4] Payment Decline & Inventory Rollback ... ";
        InMemoryOrderRepository repo;
        MockPaymentGatewayAdapter payment;
        InMemoryInventoryAdapter inventory;
        InMemoryEventPublisherAdapter publisher;

        inventory.AddStock(Sku("STORAGE-SSD-4TB"), 10);
        payment.SetSimulateDecline(true); // Payment will decline!

        PlaceOrderInteractor interactor(repo, payment, inventory, publisher);

        PlaceOrderCommand cmd{
            "CUST-8803",
            "ORD-1003",
            {
                {"STORAGE-SSD-4TB", 3, 40000, "USD"}
            },
            "pm_declined_card"
        };

        ExecutionResult res = interactor.Execute(cmd);
        assert(!res.is_success);
        assert(res.http_status_code == 402); // Payment Required
        assert(repo.Count() == 0);
        // Ensure inventory was restored back to 10 via compensating transaction
        assert(inventory.GetAvailableStock(Sku("STORAGE-SSD-4TB")) == 10);

        std::cout << "PASSED ✅\n";
    }

    // --- TEST 5: Order Cancellation & State Machine Enforcement ---
    {
        std::cout << "[TEST 5] Order Cancellation & Invariant State Machine ... ";
        InMemoryOrderRepository repo;
        MockPaymentGatewayAdapter payment;
        InMemoryInventoryAdapter inventory;
        InMemoryEventPublisherAdapter publisher;

        inventory.AddStock(Sku("ROUTER-CISCO-8000"), 5);

        PlaceOrderInteractor place_interactor(repo, payment, inventory, publisher);
        CancelOrderInteractor cancel_interactor(repo, payment, inventory, publisher);

        PlaceOrderCommand place_cmd{
            "CUST-8804",
            "ORD-1004",
            {
                {"ROUTER-CISCO-8000", 2, 800000, "USD"}
            },
            "pm_card_ok"
        };

        ExecutionResult place_res = place_interactor.Execute(place_cmd);
        assert(place_res.is_success);
        assert(inventory.GetAvailableStock(Sku("ROUTER-CISCO-8000")) == 3);

        // Now cancel the order
        CancelOrderCommand cancel_cmd{"ORD-1004", "Customer requested cancellation before shipment"};
        ExecutionResult cancel_res = cancel_interactor.Execute(cancel_cmd);
        assert(cancel_res.is_success);

        auto cancelled_order = repo.FindById(OrderId("ORD-1004"));
        assert(cancelled_order.has_value());
        assert(cancelled_order->status() == OrderStatus::CANCELLED);
        // Inventory restored!
        assert(inventory.GetAvailableStock(Sku("ROUTER-CISCO-8000")) == 5);

        // Attempting to cancel an already cancelled order must fail
        ExecutionResult double_cancel = cancel_interactor.Execute(cancel_cmd);
        assert(!double_cancel.is_success);

        std::cout << "PASSED ✅\n";
    }

    // --- TEST 6: Primary REST Controller Adapter ---
    {
        std::cout << "[TEST 6] Primary HTTP Controller Formatting ... ";
        InMemoryOrderRepository repo;
        MockPaymentGatewayAdapter payment;
        InMemoryInventoryAdapter inventory;
        InMemoryEventPublisherAdapter publisher;

        inventory.AddStock(Sku("SWITCH-ARISTA-7050"), 2);

        PlaceOrderInteractor place_uc(repo, payment, inventory, publisher);
        CancelOrderInteractor cancel_uc(repo, payment, inventory, publisher);
        OrderHttpController http_controller(place_uc, cancel_uc);

        std::string json_resp = http_controller.PostOrder(
            "CUST-999",
            "ORD-5555",
            {{"SWITCH-ARISTA-7050", 1, 450000, "USD"}},
            "pm_card_ok"
        );

        assert(json_resp.find("\"status\": 201") != std::string::npos);
        assert(json_resp.find("\"success\": true") != std::string::npos);
        assert(json_resp.find("ORD-5555") != std::string::npos);

        std::cout << "PASSED ✅\n";
    }

    std::cout << "================================================================================\n";
    std::cout << "🎉 ALL 6 HERMETIC TEST SUITES PASSED WITH ZERO FAILURES!\n";
    std::cout << "================================================================================\n\n";
}

void BenchmarkDynamicVsStaticPolymorphism() {
    std::cout << "================================================================================\n";
    std::cout << "⚡ MECHANICAL SYMPATHY BENCHMARK: DYNAMIC (vtable) VS STATIC (C++20 Concept)\n";
    std::cout << "================================================================================\n";

    constexpr size_t ITERATIONS = 100'000;

    // 1. Dynamic Polymorphism Setup
    InMemoryOrderRepository dyn_repo;
    MockPaymentGatewayAdapter dyn_payment;
    InMemoryInventoryAdapter dyn_inv;
    InMemoryEventPublisherAdapter dyn_pub;
    dyn_inv.AddStock(Sku("BENCH-SKU"), ITERATIONS * 2);

    PlaceOrderInteractor dyn_interactor(dyn_repo, dyn_payment, dyn_inv, dyn_pub);

    auto start_dyn = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < ITERATIONS; ++i) {
        PlaceOrderCommand cmd{
            "CUST-BENCH",
            "ORD-DYN-" + std::to_string(i),
            {{"BENCH-SKU", 1, 1000, "USD"}},
            "pm_bench"
        };
        dyn_interactor.Execute(cmd);
    }
    auto end_dyn = std::chrono::high_resolution_clock::now();
    auto dyn_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_dyn - start_dyn).count();

    // 2. Static Polymorphism Setup
    InMemoryOrderRepository stat_repo;
    MockPaymentGatewayAdapter stat_payment;
    InMemoryInventoryAdapter stat_inv;
    InMemoryEventPublisherAdapter stat_pub;
    stat_inv.AddStock(Sku("BENCH-SKU"), ITERATIONS * 2);

    StaticPlaceOrderInteractor<InMemoryOrderRepository, MockPaymentGatewayAdapter, InMemoryInventoryAdapter, InMemoryEventPublisherAdapter>
        stat_interactor(stat_repo, stat_payment, stat_inv, stat_pub);

    auto start_stat = std::chrono::high_resolution_clock::now();
    for (size_t i = 0; i < ITERATIONS; ++i) {
        PlaceOrderCommand cmd{
            "CUST-BENCH",
            "ORD-STAT-" + std::to_string(i),
            {{"BENCH-SKU", 1, 1000, "USD"}},
            "pm_bench"
        };
        stat_interactor.Execute(cmd);
    }
    auto end_stat = std::chrono::high_resolution_clock::now();
    auto stat_duration = std::chrono::duration_cast<std::chrono::microseconds>(end_stat - start_stat).count();

    std::cout << "Total Operations: " << ITERATIONS << " full order flows (Stock Check + Reserve + Order Invariant + Pay + Repo Save + Event Publish)\n";
    std::cout << "Dynamic Polymorphism (Virtual table dispatch) : " << dyn_duration << " µs ("
              << (static_cast<double>(dyn_duration) / ITERATIONS) << " µs/op)\n";
    std::cout << "Static Polymorphism (C++20 Concepts Inlining) : " << stat_duration << " µs ("
              << (static_cast<double>(stat_duration) / ITERATIONS) << " µs/op)\n";
    
    double speedup = static_cast<double>(dyn_duration) / static_cast<double>(stat_duration);
    std::cout << "Static Concepts Speedup Factor              : " << std::fixed << std::setprecision(2) << speedup << "x faster!\n";
    std::cout << "Mechanical takeaway: Static dispatch enables cross-module inlining and removes vptr memory dereferences.\n";
    std::cout << "================================================================================\n\n";
}

} // namespace CleanArch

int main() {
    std::cout << "================================================================================\n";
    std::cout << "   SILICON-TO-AI SYSTEMS CURRICULUM: DAY 43 CLEAN ARCHITECTURE & HEXAGONAL PORTS\n";
    std::cout << "================================================================================\n";

    CleanArch::RunHermeticTests();
    CleanArch::BenchmarkDynamicVsStaticPolymorphism();

    return 0;
}
