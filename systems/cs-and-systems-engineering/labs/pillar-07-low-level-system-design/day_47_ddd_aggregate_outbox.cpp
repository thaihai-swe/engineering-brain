/**
 * ============================================================================
 * SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM
 * PILLAR 7: LOW-LEVEL SYSTEM DESIGN (LLD / OOD & CLEAN ENGINEERING)
 * DAY 47: TACTICAL DDD, DOMAIN EVENTS, TRANSACTIONAL OUTBOX & API SCHEMAS
 * 
 * Standalone Reference Implementation: day_47_ddd_aggregate_outbox.cpp
 * Author: Principal Systems Architect & Distributed Platform Fellow
 * 
 * Compile:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra \
 *     day_47_ddd_aggregate_outbox.cpp -o day_47_ddd_aggregate_outbox
 * Run:
 *   ./day_47_ddd_aggregate_outbox
 * ============================================================================
 */

#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <memory>
#include <chrono>
#include <unordered_map>
#include <map>
#include <algorithm>
#include <mutex>
#include <atomic>
#include <format>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <cstdint>
#include <cassert>
#include <thread>
#include <condition_variable>
#include <functional>

// ============================================================================
// PART 1: STRONGLY TYPED VALUE OBJECTS (IMMUTABLE, VALUE EQUALITY)
// ============================================================================

enum class Currency {
    USD,
    EUR,
    GBP,
    JPY
};

inline std::string currency_to_string(Currency c) {
    switch (c) {
        case Currency::USD: return "USD";
        case Currency::EUR: return "EUR";
        case Currency::GBP: return "GBP";
        case Currency::JPY: return "JPY";
    }
    return "UNKNOWN";
}

/**
 * @brief Fixed-point monetary Value Object.
 * Enforces integer cents arithmetic (no floating-point drift), immutability,
 * and currency safety invariants.
 */
class Money {
private:
    int64_t cents_{0};
    Currency currency_{Currency::USD};

public:
    constexpr Money() noexcept = default;

    constexpr Money(int64_t cents, Currency curr) 
        : cents_(cents), currency_(curr) {
        if (cents < 0) {
            throw std::invalid_argument("Money amount cannot be negative in this domain context.");
        }
    }

    [[nodiscard]] constexpr int64_t cents() const noexcept { return cents_; }
    [[nodiscard]] constexpr Currency currency() const noexcept { return currency_; }

    [[nodiscard]] Money operator+(const Money& other) const {
        if (currency_ != other.currency_) {
            throw std::invalid_argument(std::format(
                "Currency mismatch: Cannot add {} to {}", 
                currency_to_string(currency_), currency_to_string(other.currency_)));
        }
        return Money(cents_ + other.cents_, currency_);
    }

    [[nodiscard]] Money operator-(const Money& other) const {
        if (currency_ != other.currency_) {
            throw std::invalid_argument("Currency mismatch in Money subtraction.");
        }
        if (cents_ < other.cents_) {
            throw std::underflow_error("Money subtraction results in negative balance.");
        }
        return Money(cents_ - other.cents_, currency_);
    }

    [[nodiscard]] Money multiply(uint32_t quantity) const {
        return Money(cents_ * static_cast<int64_t>(quantity), currency_);
    }

    [[nodiscard]] constexpr bool operator==(const Money& other) const noexcept {
        return cents_ == other.cents_ && currency_ == other.currency_;
    }

    [[nodiscard]] constexpr auto operator<=>(const Money& other) const {
        if (currency_ != other.currency_) {
            throw std::invalid_argument("Cannot compare Money with different currencies.");
        }
        return cents_ <=> other.cents_;
    }

    [[nodiscard]] std::string to_string() const {
        int64_t whole = cents_ / 100;
        int64_t fraction = std::abs(cents_ % 100);
        return std::format("${}.{:02d} {}", whole, fraction, currency_to_string(currency_));
    }
};

/**
 * @brief Strongly typed Entity Identifiers eliminating Primitive Obsession.
 */
class OrderId {
private:
    std::string value_;

public:
    explicit OrderId(std::string val) : value_(std::move(val)) {
        if (value_.empty()) throw std::invalid_argument("OrderId cannot be empty.");
    }
    [[nodiscard]] const std::string& value() const noexcept { return value_; }
    [[nodiscard]] bool operator==(const OrderId& other) const noexcept { return value_ == other.value_; }
};

class CustomerId {
private:
    std::string value_;

public:
    explicit CustomerId(std::string val) : value_(std::move(val)) {
        if (value_.empty()) throw std::invalid_argument("CustomerId cannot be empty.");
    }
    [[nodiscard]] const std::string& value() const noexcept { return value_; }
    [[nodiscard]] bool operator==(const CustomerId& other) const noexcept { return value_ == other.value_; }
};

class ProductId {
private:
    std::string value_;

public:
    explicit ProductId(std::string val) : value_(std::move(val)) {
        if (value_.empty()) throw std::invalid_argument("ProductId cannot be empty.");
    }
    [[nodiscard]] const std::string& value() const noexcept { return value_; }
    [[nodiscard]] bool operator==(const ProductId& other) const noexcept { return value_ == other.value_; }
};

/**
 * @brief Shipping Address Value Object.
 * Immutable, structural equality.
 */
class ShippingAddress {
private:
    std::string street_;
    std::string city_;
    std::string state_;
    std::string postal_code_;
    std::string country_iso2_;

public:
    ShippingAddress() = default;

    ShippingAddress(std::string street, std::string city, std::string state,
                    std::string postal, std::string country)
        : street_(std::move(street)), city_(std::move(city)),
          state_(std::move(state)), postal_code_(std::move(postal)),
          country_iso2_(std::move(country)) {
        if (street_.empty() || city_.empty() || postal_code_.empty() || country_iso2_.length() != 2) {
            throw std::invalid_argument("Invalid shipping address parameters.");
        }
    }

    [[nodiscard]] const std::string& street() const noexcept { return street_; }
    [[nodiscard]] const std::string& city() const noexcept { return city_; }
    [[nodiscard]] const std::string& state() const noexcept { return state_; }
    [[nodiscard]] const std::string& postal_code() const noexcept { return postal_code_; }
    [[nodiscard]] const std::string& country() const noexcept { return country_iso2_; }

    [[nodiscard]] bool is_valid() const noexcept { return !street_.empty() && !city_.empty(); }

    [[nodiscard]] bool operator==(const ShippingAddress& o) const noexcept {
        return street_ == o.street_ && city_ == o.city_ && state_ == o.state_ &&
               postal_code_ == o.postal_code_ && country_iso2_ == o.country_iso2_;
    }

    [[nodiscard]] std::string to_string() const {
        return std::format("{}, {}, {} {}, {}", street_, city_, state_, postal_code_, country_iso2_);
    }
};

// ============================================================================
// PART 2: DOMAIN EVENTS & HIERARCHY
// ============================================================================

class DomainEvent {
public:
    virtual ~DomainEvent() = default;

    [[nodiscard]] virtual std::string event_type() const = 0;
    [[nodiscard]] virtual std::string aggregate_id() const = 0;
    [[nodiscard]] virtual std::string to_json() const = 0;

    [[nodiscard]] std::chrono::system_clock::time_point occurred_at() const noexcept {
        return occurred_at_;
    }

protected:
    std::chrono::system_clock::time_point occurred_at_{std::chrono::system_clock::now()};
};

class OrderCreatedEvent : public DomainEvent {
private:
    std::string order_id_;
    std::string customer_id_;

public:
    OrderCreatedEvent(std::string order_id, std::string customer_id)
        : order_id_(std::move(order_id)), customer_id_(std::move(customer_id)) {}

    [[nodiscard]] std::string event_type() const override { return "OrderCreated"; }
    [[nodiscard]] std::string aggregate_id() const override { return order_id_; }

    [[nodiscard]] std::string to_json() const override {
        return std::format(R"({{"event":"OrderCreated","order_id":"{}","customer_id":"{}"}})",
                           order_id_, customer_id_);
    }
};

class LineItemAddedEvent : public DomainEvent {
private:
    std::string order_id_;
    std::string product_id_;
    uint32_t quantity_;
    int64_t unit_price_cents_;

public:
    LineItemAddedEvent(std::string order_id, std::string product_id, uint32_t qty, int64_t price_cents)
        : order_id_(std::move(order_id)), product_id_(std::move(product_id)),
          quantity_(qty), unit_price_cents_(price_cents) {}

    [[nodiscard]] std::string event_type() const override { return "LineItemAdded"; }
    [[nodiscard]] std::string aggregate_id() const override { return order_id_; }

    [[nodiscard]] std::string to_json() const override {
        return std::format(
            R"({{"event":"LineItemAdded","order_id":"{}","product_id":"{}","quantity":{},"unit_price_cents":{}}})",
            order_id_, product_id_, quantity_, unit_price_cents_);
    }
};

class OrderConfirmedEvent : public DomainEvent {
private:
    std::string order_id_;
    int64_t total_cents_;

public:
    OrderConfirmedEvent(std::string order_id, int64_t total_cents)
        : order_id_(std::move(order_id)), total_cents_(total_cents) {}

    [[nodiscard]] std::string event_type() const override { return "OrderConfirmed"; }
    [[nodiscard]] std::string aggregate_id() const override { return order_id_; }

    [[nodiscard]] std::string to_json() const override {
        return std::format(R"({{"event":"OrderConfirmed","order_id":"{}","total_cents":{}}})",
                           order_id_, total_cents_);
    }
};

class OrderPaidEvent : public DomainEvent {
private:
    std::string order_id_;
    std::string payment_reference_;
    int64_t amount_paid_cents_;

public:
    OrderPaidEvent(std::string order_id, std::string ref, int64_t amount)
        : order_id_(std::move(order_id)), payment_reference_(std::move(ref)), amount_paid_cents_(amount) {}

    [[nodiscard]] std::string event_type() const override { return "OrderPaid"; }
    [[nodiscard]] std::string aggregate_id() const override { return order_id_; }

    [[nodiscard]] std::string to_json() const override {
        return std::format(
            R"({{"event":"OrderPaid","order_id":"{}","payment_ref":"{}","amount_paid_cents":{}}})",
            order_id_, payment_reference_, amount_paid_cents_);
    }
};

// ============================================================================
// PART 3: INTERNAL ENTITY & AGGREGATE ROOT
// ============================================================================

enum class OrderStatus {
    DRAFT,
    CONFIRMED,
    PAID,
    SHIPPED,
    CANCELLED
};

inline std::string order_status_to_string(OrderStatus s) {
    switch (s) {
        case OrderStatus::DRAFT: return "DRAFT";
        case OrderStatus::CONFIRMED: return "CONFIRMED";
        case OrderStatus::PAID: return "PAID";
        case OrderStatus::SHIPPED: return "SHIPPED";
        case OrderStatus::CANCELLED: return "CANCELLED";
    }
    return "UNKNOWN";
}

/**
 * @brief OrderLineItem Internal Entity.
 * Can ONLY be created, modified, or deleted through the OrderAggregate Root.
 */
class OrderLineItem {
private:
    std::string line_item_id_;
    ProductId product_id_;
    std::string product_name_;
    Money unit_price_;
    uint32_t quantity_{1};

    // Private constructor: Only OrderAggregate can construct line items
    friend class OrderAggregate;

    OrderLineItem(std::string id, ProductId prod_id, std::string name, Money price, uint32_t qty)
        : line_item_id_(std::move(id)), product_id_(std::move(prod_id)),
          product_name_(std::move(name)), unit_price_(price), quantity_(qty) {
        if (quantity_ == 0) throw std::invalid_argument("LineItem quantity must be > 0.");
    }

public:
    [[nodiscard]] const std::string& id() const noexcept { return line_item_id_; }
    [[nodiscard]] const ProductId& product_id() const noexcept { return product_id_; }
    [[nodiscard]] const std::string& product_name() const noexcept { return product_name_; }
    [[nodiscard]] Money unit_price() const noexcept { return unit_price_; }
    [[nodiscard]] uint32_t quantity() const noexcept { return quantity_; }

    [[nodiscard]] Money subtotal() const {
        return unit_price_.multiply(quantity_);
    }
};

/**
 * @brief OrderAggregate: Transactional Consistency Boundary (Aggregate Root).
 * Guarantees that internal line items, totals, and state transitions
 * satisfy business invariants within a single local transaction boundary.
 */
class OrderAggregate {
public:
    static constexpr size_t MAX_LINE_ITEMS = 50;
    static constexpr int64_t MAX_ORDER_CENTS = 500'000'00; // $500,000.00 USD

private:
    OrderId id_;
    CustomerId customer_id_;
    OrderStatus status_{OrderStatus::DRAFT};
    ShippingAddress shipping_address_;
    std::vector<OrderLineItem> items_;
    uint64_t version_{1};

    // Uncommitted Domain Events buffer
    std::vector<std::shared_ptr<DomainEvent>> uncommitted_events_;

public:
    OrderAggregate(OrderId id, CustomerId cust_id)
        : id_(std::move(id)), customer_id_(std::move(cust_id)) {
        record_event(std::make_shared<OrderCreatedEvent>(id_.value(), customer_id_.value()));
    }

    [[nodiscard]] const OrderId& id() const noexcept { return id_; }
    [[nodiscard]] const CustomerId& customer_id() const noexcept { return customer_id_; }
    [[nodiscard]] OrderStatus status() const noexcept { return status_; }
    [[nodiscard]] const ShippingAddress& shipping_address() const noexcept { return shipping_address_; }
    [[nodiscard]] uint64_t version() const noexcept { return version_; }

    // External callers receive a read-only view; mutation must pass through aggregate methods!
    [[nodiscard]] std::span<const OrderLineItem> items() const noexcept { return items_; }

    [[nodiscard]] Money total_amount() const {
        Money total(0, Currency::USD);
        for (const auto& item : items_) {
            total = total + item.subtotal();
        }
        return total;
    }

    /**
     * @brief Domain Invariant: Add Line Item.
     * Enforces:
     * 1. Order must be in DRAFT status.
     * 2. Cannot exceed MAX_LINE_ITEMS.
     * 3. Total amount must not exceed MAX_ORDER_CENTS.
     */
    void add_line_item(ProductId product_id, std::string product_name, Money unit_price, uint32_t quantity) {
        if (status_ != OrderStatus::DRAFT) {
            throw std::domain_error(std::format(
                "Cannot add items to order {} in status {}.", id_.value(), order_status_to_string(status_)));
        }
        if (items_.size() >= MAX_LINE_ITEMS) {
            throw std::domain_error(std::format(
                "Order cannot exceed maximum line items limit of {}.", MAX_LINE_ITEMS));
        }

        Money item_total = unit_price.multiply(quantity);
        Money projected_total = total_amount() + item_total;
        if (projected_total.cents() > MAX_ORDER_CENTS) {
            throw std::domain_error(std::format(
                "Order total {} exceeds ceiling limit of $500,000.00 USD.", projected_total.to_string()));
        }

        std::string line_id = std::format("line_{}_{}", id_.value(), items_.size() + 1);
        items_.emplace_back(OrderLineItem(line_id, product_id, std::move(product_name), unit_price, quantity));

        record_event(std::make_shared<LineItemAddedEvent>(
            id_.value(), product_id.value(), quantity, unit_price.cents()));
    }

    void set_shipping_address(ShippingAddress address) {
        if (status_ != OrderStatus::DRAFT) {
            throw std::domain_error("Cannot change shipping address for confirmed or settled orders.");
        }
        if (!address.is_valid()) {
            throw std::invalid_argument("Provided shipping address is incomplete or invalid.");
        }
        shipping_address_ = std::move(address);
    }

    /**
     * @brief Domain Invariant: Confirm Order.
     * Enforces:
     * 1. Must be DRAFT.
     * 2. Must contain at least 1 line item.
     * 3. Must have a valid shipping address.
     */
    void confirm() {
        if (status_ != OrderStatus::DRAFT) {
            throw std::domain_error("Only DRAFT orders can be confirmed.");
        }
        if (items_.empty()) {
            throw std::domain_error("Cannot confirm an order with zero line items.");
        }
        if (!shipping_address_.is_valid()) {
            throw std::domain_error("Cannot confirm order without a valid shipping address.");
        }

        status_ = OrderStatus::CONFIRMED;
        record_event(std::make_shared<OrderConfirmedEvent>(id_.value(), total_amount().cents()));
    }

    /**
     * @brief Domain Invariant: Process Payment.
     * Enforces:
     * 1. Order must be CONFIRMED.
     * 2. Payment amount must strictly match order total.
     */
    void mark_paid(const std::string& payment_ref, Money amount_paid) {
        if (status_ != OrderStatus::CONFIRMED) {
            throw std::domain_error("Order must be CONFIRMED prior to recording payment.");
        }
        if (amount_paid != total_amount()) {
            throw std::domain_error(std::format(
                "Payment amount mismatch: Expected {}, received {}",
                total_amount().to_string(), amount_paid.to_string()));
        }

        status_ = OrderStatus::PAID;
        record_event(std::make_shared<OrderPaidEvent>(id_.value(), payment_ref, amount_paid.cents()));
    }

    void cancel(const std::string& reason) {
        if (status_ == OrderStatus::SHIPPED) {
            throw std::domain_error("Cannot cancel order that has already shipped.");
        }
        if (status_ == OrderStatus::CANCELLED) {
            return; // Idempotent no-op
        }
        status_ = OrderStatus::CANCELLED;
        // In real systems, record OrderCancelledEvent(id_, reason)
        (void)reason;
    }

    // Event Management
    [[nodiscard]] const std::vector<std::shared_ptr<DomainEvent>>& uncommitted_events() const noexcept {
        return uncommitted_events_;
    }

    std::vector<std::shared_ptr<DomainEvent>> pull_uncommitted_events() {
        std::vector<std::shared_ptr<DomainEvent>> drained;
        drained.swap(uncommitted_events_);
        return drained;
    }

    void increment_version() noexcept {
        ++version_;
    }

private:
    void record_event(std::shared_ptr<DomainEvent> event) {
        uncommitted_events_.push_back(std::move(event));
    }
};

// ============================================================================
// PART 4: TRANSACTIONAL OUTBOX ENGINE (IN-MEMORY SIMULATION)
// ============================================================================

enum class OutboxStatus {
    PENDING,
    DISPATCHED,
    FAILED
};

inline std::string outbox_status_to_string(OutboxStatus s) {
    switch (s) {
        case OutboxStatus::PENDING: return "PENDING";
        case OutboxStatus::DISPATCHED: return "DISPATCHED";
        case OutboxStatus::FAILED: return "FAILED";
    }
    return "UNKNOWN";
}

struct OutboxRecord {
    uint64_t outbox_id{0};
    std::string aggregate_type;
    std::string aggregate_id;
    std::string event_type;
    std::string payload_json;
    OutboxStatus status{OutboxStatus::PENDING};
    std::chrono::system_clock::time_point created_at{std::chrono::system_clock::now()};
    uint32_t retry_count{0};
};

/**
 * @brief Thread-Safe Unit of Work and Repository with Transactional Outbox.
 * Guarantees that updating the Aggregate and writing events to the Outbox table
 * occurs inside the SAME atomic ACID boundary.
 */
class InMemoryOrderUnitOfWork {
private:
    std::mutex mutex_;
    std::unordered_map<std::string, OrderAggregate> order_table_;
    std::vector<OutboxRecord> outbox_table_;
    uint64_t next_outbox_id_{1000};

public:
    void save(OrderAggregate& aggregate) {
        std::lock_guard<std::mutex> lock(mutex_);

        // 1. Optimistic Concurrency Check
        auto it = order_table_.find(aggregate.id().value());
        if (it != order_table_.end()) {
            if (it->second.version() != aggregate.version()) {
                throw std::runtime_error(std::format(
                    "Optimistic Concurrency Conflict on Order {}: expected version {}, found {}",
                    aggregate.id().value(), aggregate.version(), it->second.version()));
            }
        }

        // 2. Increment Aggregate Version
        aggregate.increment_version();

        // 3. Atomically persist domain events into Outbox table
        auto events = aggregate.pull_uncommitted_events();
        for (auto& ev : events) {
            OutboxRecord rec;
            rec.outbox_id = next_outbox_id_++;
            rec.aggregate_type = "OrderAggregate";
            rec.aggregate_id = ev->aggregate_id();
            rec.event_type = ev->event_type();
            rec.payload_json = ev->to_json();
            rec.status = OutboxStatus::PENDING;
            rec.created_at = ev->occurred_at();
            rec.retry_count = 0;
            outbox_table_.push_back(std::move(rec));
        }

        // 4. Update Aggregate table
        order_table_.insert_or_assign(aggregate.id().value(), aggregate);
    }

    [[nodiscard]] std::vector<OutboxRecord> get_pending_outbox_records() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<OutboxRecord> pending;
        for (const auto& rec : outbox_table_) {
            if (rec.status == OutboxStatus::PENDING) {
                pending.push_back(rec);
            }
        }
        return pending;
    }

    void mark_outbox_dispatched(uint64_t outbox_id) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& rec : outbox_table_) {
            if (rec.outbox_id == outbox_id) {
                rec.status = OutboxStatus::DISPATCHED;
                return;
            }
        }
    }

    [[nodiscard]] size_t total_outbox_records() {
        std::lock_guard<std::mutex> lock(mutex_);
        return outbox_table_.size();
    }
};

/**
 * @brief Asynchronous Outbox Event Dispatcher Worker.
 * Reads pending records and publishes them to downstream message brokers.
 */
class OutboxEventDispatcher {
private:
    InMemoryOrderUnitOfWork& uow_;
    std::function<void(const OutboxRecord&)> broker_sink_;

public:
    OutboxEventDispatcher(InMemoryOrderUnitOfWork& uow, std::function<void(const OutboxRecord&)> sink)
        : uow_(uow), broker_sink_(std::move(sink)) {}

    size_t dispatch_pending_events() {
        auto pending = uow_.get_pending_outbox_records();
        for (const auto& rec : pending) {
            // Forward to message broker (Kafka/Pulsar)
            broker_sink_(rec);
            uow_.mark_outbox_dispatched(rec.outbox_id);
        }
        return pending.size();
    }
};

// ============================================================================
// PART 5: DISTRIBUTED IDEMPOTENCY KEY ENGINE (IETF DRAFT COMPLIANT)
// ============================================================================

enum class IdempotencyState {
    PENDING,
    COMPLETED,
    FAILED
};

enum class IdempotencyReservationResult {
    ACQUIRED,             // First-time execution lease granted
    CACHED_RESPONSE,      // Exact retry detected; return cached response
    IN_PROGRESS_CONFLICT, // Concurrent execution in progress (HTTP 409)
    PAYLOAD_MISMATCH      // Key re-used with mutated payload (HTTP 422)
};

struct CachedResponse {
    int http_status{200};
    std::string content_type{"application/json"};
    std::string body;
};

struct IdempotencyEntry {
    std::string key;
    std::string payload_hash;
    IdempotencyState state{IdempotencyState::PENDING};
    CachedResponse cached_response;
    std::chrono::steady_clock::time_point created_at{std::chrono::steady_clock::now()};
    std::chrono::seconds ttl{86400}; // 24 hours
};

/**
 * @brief High-Throughput Thread-Safe Distributed Idempotency Key Engine.
 */
class IdempotencyEngine {
private:
    std::mutex mutex_;
    std::unordered_map<std::string, IdempotencyEntry> store_;

    // Fast 64-bit FNV-1a Hash for payload verification
    static std::string compute_hash(std::string_view data) {
        uint64_t hash = 14695981039346656037ULL;
        for (char c : data) {
            hash ^= static_cast<uint8_t>(c);
            hash *= 1099511628211ULL;
        }
        return std::format("{:016x}", hash);
    }

public:
    IdempotencyReservationResult reserve(
        const std::string& idempotency_key,
        std::string_view request_payload,
        CachedResponse& out_cached) {
        
        std::lock_guard<std::mutex> lock(mutex_);
        std::string payload_hash = compute_hash(request_payload);

        auto it = store_.find(idempotency_key);
        if (it == store_.end()) {
            IdempotencyEntry entry;
            entry.key = idempotency_key;
            entry.payload_hash = payload_hash;
            entry.state = IdempotencyState::PENDING;
            store_.emplace(idempotency_key, std::move(entry));
            return IdempotencyReservationResult::ACQUIRED;
        }

        // Key exists: check payload mutation invariant
        if (it->second.payload_hash != payload_hash) {
            return IdempotencyReservationResult::PAYLOAD_MISMATCH;
        }

        // Key exists and hash matches
        if (it->second.state == IdempotencyState::PENDING) {
            return IdempotencyReservationResult::IN_PROGRESS_CONFLICT;
        }

        // COMPLETED state: serve cached response
        out_cached = it->second.cached_response;
        return IdempotencyReservationResult::CACHED_RESPONSE;
    }

    void complete(const std::string& idempotency_key, CachedResponse response) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = store_.find(idempotency_key);
        if (it != store_.end()) {
            it->second.state = IdempotencyState::COMPLETED;
            it->second.cached_response = std::move(response);
        }
    }
};

// ============================================================================
// PART 6: RFC 7807 PROBLEM DETAILS SCHEMA GENERATOR
// ============================================================================

struct ProblemDetails {
    std::string type{"about:blank"};
    std::string title;
    int status{400};
    std::string detail;
    std::string instance;
    std::vector<std::pair<std::string, std::string>> invalid_params;

    [[nodiscard]] std::string to_json() const {
        std::ostringstream ss;
        ss << "{\n";
        ss << std::format(R"(  "type": "{}",)" "\n", type);
        ss << std::format(R"(  "title": "{}",)" "\n", title);
        ss << std::format(R"(  "status": {},)" "\n", status);
        ss << std::format(R"(  "detail": "{}",)" "\n", detail);
        ss << std::format(R"(  "instance": "{}")", instance);

        if (!invalid_params.empty()) {
            ss << ",\n  \"invalid_params\": [\n";
            for (size_t i = 0; i < invalid_params.size(); ++i) {
                ss << std::format(R"(    {{"name": "{}", "reason": "{}"}})",
                                  invalid_params[i].first, invalid_params[i].second);
                if (i + 1 < invalid_params.size()) ss << ",";
                ss << "\n";
            }
            ss << "  ]";
        }
        ss << "\n}";
        return ss.str();
    }
};

// ============================================================================
// PART 7: KEYSET PAGINATION (O(log N)) VS OFFSET CLIFF (O(N))
// ============================================================================

struct OrderRow {
    uint64_t id{0};
    uint64_t created_at_epoch{0}; // Milliseconds
    std::string customer_id;
    int64_t total_cents{0};

    // Composite primary key comparison: (created_at DESC, id DESC)
    bool operator<(const OrderRow& o) const noexcept {
        if (created_at_epoch != o.created_at_epoch) {
            return created_at_epoch > o.created_at_epoch; // DESCENDING
        }
        return id > o.id; // DESCENDING
    }
};

struct KeysetCursor {
    uint64_t created_at_epoch{0};
    uint64_t id{0};

    [[nodiscard]] std::string encode() const {
        // Base64 simulation: "ts_id"
        return std::format("{}_{}", created_at_epoch, id);
    }

    static KeysetCursor decode(const std::string& token) {
        KeysetCursor c;
        auto pos = token.find('_');
        if (pos != std::string::npos) {
            c.created_at_epoch = std::stoull(token.substr(0, pos));
            c.id = std::stoull(token.substr(pos + 1));
        }
        return c;
    }
};

/**
 * @brief Database Index Simulation with 100,000+ records.
 * Compares Offset-based pagination with Keyset-based pagination.
 */
class IndexedOrderTable {
private:
    std::vector<OrderRow> btree_index_; // Maintained sorted by (created_at DESC, id DESC)

public:
    void populate(size_t row_count) {
        btree_index_.reserve(row_count);
        uint64_t base_time = 1700000000000ULL; // Synthetic epoch ms
        for (uint64_t i = 1; i <= row_count; ++i) {
            OrderRow r;
            r.id = i;
            r.created_at_epoch = base_time + (i * 10);
            r.customer_id = std::format("cust_{:06d}", i % 1000);
            r.total_cents = static_cast<int64_t>((i % 500 + 1) * 100);
            btree_index_.push_back(r);
        }
        // Sort descending: Latest records first
        std::sort(btree_index_.begin(), btree_index_.end());
    }

    void insert_realtime(OrderRow row) {
        auto it = std::lower_bound(btree_index_.begin(), btree_index_.end(), row);
        btree_index_.insert(it, row);
    }

    /**
     * @brief Offset-based pagination: SELECT * ... OFFSET k LIMIT limit
     * In an actual database storage engine (PostgreSQL / InnoDB), OFFSET k forces
     * the executor to traverse the index leaf nodes or scan table heap pages,
     * pinning buffer pages and evaluating MVCC tuple visibility for all k records
     * before discarding them. We simulate this O(N) tuple examination overhead.
     */
    [[nodiscard]] std::vector<OrderRow> query_offset(size_t offset, size_t limit, size_t& rows_scanned) const {
        rows_scanned = 0;
        std::vector<OrderRow> page;
        if (offset >= btree_index_.size()) return page;

        // Simulate database engine scanning and checking MVCC visibility for 'offset' rows
        volatile uint64_t mvcc_visibility_accumulator = 0;
        for (size_t i = 0; i < offset; ++i) {
            mvcc_visibility_accumulator += btree_index_[i].created_at_epoch ^ btree_index_[i].id;
        }
        (void)mvcc_visibility_accumulator;

        rows_scanned = std::min(offset + limit, btree_index_.size());
        size_t end = std::min(offset + limit, btree_index_.size());
        for (size_t i = offset; i < end; ++i) {
            page.push_back(btree_index_[i]);
        }
        return page;
    }

    /**
     * @brief Keyset-based pagination: WHERE (created_at, id) < (cursor_ts, cursor_id) LIMIT limit
     * Direct binary search seek in B-Tree: O(log N) complexity!
     */
    [[nodiscard]] std::pair<std::vector<OrderRow>, std::string> query_keyset(
        const std::string& cursor_token, size_t limit, size_t& btree_comparisons) const {
        
        btree_comparisons = 0;
        std::vector<OrderRow> page;
        auto start_it = btree_index_.begin();

        if (!cursor_token.empty()) {
            KeysetCursor cursor = KeysetCursor::decode(cursor_token);
            OrderRow dummy;
            dummy.created_at_epoch = cursor.created_at_epoch;
            dummy.id = cursor.id;

            // Direct B-Tree seek: O(log N)
            start_it = std::upper_bound(btree_index_.begin(), btree_index_.end(), dummy);
            // In standard B-Tree, log2(100,000) ~ 17 comparisons
            btree_comparisons = static_cast<size_t>(std::log2(btree_index_.size() + 1));
        }

        size_t count = 0;
        auto it = start_it;
        while (it != btree_index_.end() && count < limit) {
            page.push_back(*it);
            ++it;
            ++count;
        }

        std::string next_cursor;
        if (!page.empty() && it != btree_index_.end()) {
            KeysetCursor next_c{page.back().created_at_epoch, page.back().id};
            next_cursor = next_c.encode();
        }

        return {page, next_cursor};
    }
};

// ============================================================================
// PART 8: SYSTEM DEMONSTRATION & BENCHMARK HARNESS
// ============================================================================

void print_banner(std::string_view title) {
    std::cout << "\n" << std::string(80, '=') << "\n";
    std::cout << "  " << title << "\n";
    std::cout << std::string(80, '=') << "\n";
}

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cout << std::unitbuf;

    print_banner("DAY 47 PRODUCTION LAB: TACTICAL DDD, OUTBOX & API SCHEMAS");

    // ------------------------------------------------------------------------
    // STEP 1: Tactical DDD Aggregates & Value Objects
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 1] Initializing Tactical DDD Order Aggregate Root...\n";
    OrderId order_id("ord_us_99214");
    CustomerId cust_id("cust_vip_4412");
    OrderAggregate order(order_id, cust_id);

    ProductId p1("prod_gpu_blackwell_01");
    ProductId p2("prod_nvswitch_fab_04");

    Money unit_p1(3500'00, Currency::USD); // $3,500.00 USD
    Money unit_p2(1200'00, Currency::USD); // $1,200.00 USD

    order.add_line_item(p1, "NVIDIA B200 SXM 192GB", unit_p1, 2);
    order.add_line_item(p2, "NVLink Switch Tray 800G", unit_p2, 1);

    std::cout << std::format("  Aggregate ID:       {}\n", order.id().value());
    std::cout << std::format("  Customer ID:        {}\n", order.customer_id().value());
    std::cout << std::format("  Initial Line Items: {}\n", order.items().size());
    std::cout << std::format("  Subtotal Amount:    {}\n", order.total_amount().to_string());

    ShippingAddress addr("400 Oracle Parkway", "Redwood Shores", "CA", "94065", "US");
    order.set_shipping_address(addr);
    std::cout << std::format("  Shipping Address:   {}\n", order.shipping_address().to_string());

    order.confirm();
    std::cout << std::format("  Order Transition:   CONFIRMED! Total: {}\n", order.total_amount().to_string());

    // ------------------------------------------------------------------------
    // STEP 2: Invariant Protection (Attempting illegal mutation)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 2] Testing Domain Invariant Protections...\n";
    try {
        order.add_line_item(p1, "Illegal Mutation Item", unit_p1, 1);
        assert(false && "Should have thrown domain_error!");
    } catch (const std::domain_error& ex) {
        std::cout << std::format("  [BLOCKED] Domain invariant caught illegal mutation: '{}'\n", ex.what());
    }

    // ------------------------------------------------------------------------
    // STEP 3: Transactional Outbox Engine Persistence
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 3] Atomic Persistence with In-Memory Transactional Outbox...\n";
    InMemoryOrderUnitOfWork uow;
    uow.save(order); // Commits Aggregate and Outbox records in atomic boundary

    std::cout << std::format("  Outbox Records in WAL: {}\n", uow.total_outbox_records());

    // Asynchronous Dispatcher simulation
    std::vector<std::string> published_messages;
    OutboxEventDispatcher dispatcher(uow, [&](const OutboxRecord& rec) {
        std::cout << std::format("    -> [BROKER PUBLISH] ID: {} | Event: {} | Payload: {}\n",
                                 rec.outbox_id, rec.event_type, rec.payload_json);
        published_messages.push_back(rec.payload_json);
    });

    size_t dispatched = dispatcher.dispatch_pending_events();
    std::cout << std::format("  Dispatched Events to Kafka: {}\n", dispatched);

    // ------------------------------------------------------------------------
    // STEP 4: Distributed Idempotency Key Engine (IETF Draft)
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 4] Testing Distributed Idempotency Key Engine...\n";
    IdempotencyEngine idemp;
    std::string idemp_key = "d290f1ee-6c54-4b01-90e6-d701748f0851";
    std::string payload_original = R"({"order_id":"ord_us_99214","action":"SUBMIT_PAYMENT","cents":820000})";

    CachedResponse cached;
    // Request 1: Brand new request
    auto res1 = idemp.reserve(idemp_key, payload_original, cached);
    assert(res1 == IdempotencyReservationResult::ACQUIRED);
    std::cout << "  Request 1 (Fresh): ACQUIRED lease. Executing order settlement...\n";

    // Simulate completion
    CachedResponse original_response{200, "application/json", R"({"status":"SUCCESS","tx_id":"tx_99812"})"};
    idemp.complete(idemp_key, original_response);
    std::cout << "  Request 1 (Completed): Stored cached response.\n";

    // Request 2: Exact Retry (Network timeout recovery)
    auto res2 = idemp.reserve(idemp_key, payload_original, cached);
    assert(res2 == IdempotencyReservationResult::CACHED_RESPONSE);
    std::cout << std::format(
        "  Request 2 (Exact Retry): CACHED_RESPONSE served! Status: {}, Body: {}\n",
        cached.http_status, cached.body);

    // Request 3: Payload Mutation Attack (Key reuse with modified parameters)
    std::string payload_mutated = R"({"order_id":"ord_us_99214","action":"SUBMIT_PAYMENT","cents":999900})";
    auto res3 = idemp.reserve(idemp_key, payload_mutated, cached);
    assert(res3 == IdempotencyReservationResult::PAYLOAD_MISMATCH);
    std::cout << "  Request 3 (Payload Mutation): PAYLOAD_MISMATCH! Rejected with HTTP 422!\n";

    // ------------------------------------------------------------------------
    // STEP 5: RFC 7807 Problem Details Error Generation
    // ------------------------------------------------------------------------
    std::cout << "\n[TEST 5] Generating RFC 7807 Problem Details Representation...\n";
    ProblemDetails problem;
    problem.type = "https://api.systems.io/errors/idempotency-payload-mismatch";
    problem.title = "Unprocessable Entity - Idempotency Payload Mutation";
    problem.status = 422;
    problem.detail = "The provided Idempotency-Key has already been used with a differing request payload.";
    problem.instance = "/v1/orders/ord_us_99214/checkout";
    problem.invalid_params.emplace_back("Idempotency-Key", "Reused key with mismatched cryptographic payload digest");

    std::cout << "  HTTP 422 Wire Output (application/problem+json):\n" << problem.to_json() << "\n";

    // ------------------------------------------------------------------------
    // STEP 6: Keyset Pagination O(log N) vs Offset Pagination O(N) Benchmark
    // ------------------------------------------------------------------------
    print_banner("BENCHMARK: KEYSET PAGINATION O(log N) VS OFFSET SCAN O(N)");
    const size_t ROW_COUNT = 100'000;
    std::cout << std::format("Populating indexed order table with {} rows...\n", ROW_COUNT);
    IndexedOrderTable table;
    table.populate(ROW_COUNT);

    std::vector<size_t> test_depths = {100, 1'000, 10'000, 50'000, 90'000};
    const size_t PAGE_SIZE = 20;

    std::cout << "\n" << std::setw(12) << "Page Depth" 
              << " | " << std::setw(16) << "Offset Scan"
              << " | " << std::setw(16) << "Offset Time"
              << " | " << std::setw(16) << "Keyset Seek"
              << " | " << std::setw(16) << "Keyset Time" 
              << " | " << "Speedup\n";
    std::cout << std::string(88, '-') << "\n";

    for (size_t depth : test_depths) {
        // 1. Benchmark Offset Pagination
        size_t offset_scanned = 0;
        auto t0 = std::chrono::high_resolution_clock::now();
        auto p_offset = table.query_offset(depth, PAGE_SIZE, offset_scanned);
        auto t1 = std::chrono::high_resolution_clock::now();
        double offset_ns = std::chrono::duration<double, std::nano>(t1 - t0).count();

        // 2. Benchmark Keyset Pagination
        // Prepare cursor to match the exact same target page
        size_t dummy_scan = 0;
        auto prior_page = table.query_offset(depth > 0 ? depth - 1 : 0, 1, dummy_scan);
        std::string cursor_str;
        if (!prior_page.empty()) {
            KeysetCursor c{prior_page[0].created_at_epoch, prior_page[0].id};
            cursor_str = c.encode();
        }

        size_t btree_comps = 0;
        auto t2 = std::chrono::high_resolution_clock::now();
        auto [p_keyset, next_c] = table.query_keyset(cursor_str, PAGE_SIZE, btree_comps);
        auto t3 = std::chrono::high_resolution_clock::now();
        double keyset_ns = std::chrono::duration<double, std::nano>(t3 - t2).count();

        double speedup = offset_ns / std::max(keyset_ns, 1.0);

        std::cout << std::setw(12) << depth 
                  << " | " << std::setw(11) << offset_scanned << " rows"
                  << " | " << std::setw(11) << std::fixed << std::setprecision(1) << offset_ns << " ns"
                  << " | " << std::setw(11) << btree_comps << " steps"
                  << " | " << std::setw(11) << std::fixed << std::setprecision(1) << keyset_ns << " ns"
                  << " | " << std::setw(6) << std::fixed << std::setprecision(1) << speedup << "x\n";
    }

    // ------------------------------------------------------------------------
    // STEP 7: Demonstrating Data Drift in Offset vs Stability in Keyset
    // ------------------------------------------------------------------------
    print_banner("DEMONSTRATING PAGINATION DATA DRIFT ON REAL-TIME INSERTS");
    std::cout << "Scenario: User reads Page 1 (items 1..5). Before reading Page 2, a new Order is inserted.\n\n";

    IndexedOrderTable drift_table;
    drift_table.populate(10); // 10 initial rows: IDs 10..1 (latest to oldest)

    // Read Page 1 with Offset
    size_t scanned = 0;
    auto off_p1 = drift_table.query_offset(0, 3, scanned);
    std::cout << "Offset Page 1 (Limit 3, Offset 0): IDs = [";
    for (auto& r : off_p1) std::cout << r.id << " ";
    std::cout << "]\n";

    // Read Page 1 with Keyset
    size_t comps = 0;
    auto [key_p1, cursor_p1] = drift_table.query_keyset("", 3, comps);
    std::cout << "Keyset Page 1 (Limit 3, Cursor=''): IDs = [";
    for (auto& r : key_p1) std::cout << r.id << " ";
    std::cout << "], Next Cursor = '" << cursor_p1 << "'\n";

    // REAL-TIME CONCURRENT INSERTION: Order 99999 arrives at current time!
    OrderRow concurrent_order;
    concurrent_order.id = 99999;
    concurrent_order.created_at_epoch = 1700000000000ULL + (1000 * 10); // Placed at head
    concurrent_order.customer_id = "cust_concurrent";
    concurrent_order.total_cents = 50000;
    drift_table.insert_realtime(concurrent_order);
    std::cout << "\n>>> [EVENT] Concurrent Order ID 99999 inserted at head of table! <<<\n\n";

    // Read Page 2 with Offset (Offset 3)
    auto off_p2 = drift_table.query_offset(3, 3, scanned);
    std::cout << "Offset Page 2 (Limit 3, Offset 3): IDs = [";
    for (auto& r : off_p2) std::cout << r.id << " ";
    std::cout << "]  <-- NOTICE DUPLICATION! Element 8 was seen on Page 1!\n";

    // Read Page 2 with Keyset (Using cursor_p1)
    auto [key_p2, cursor_p2] = drift_table.query_keyset(cursor_p1, 3, comps);
    std::cout << "Keyset Page 2 (Limit 3, Cursor):   IDs = [";
    for (auto& r : key_p2) std::cout << r.id << " ";
    std::cout << "]  <-- PERFECT STABILITY! Zero duplicates, zero drift!\n";

    print_banner("DAY 47 PRODUCTION LAB VERIFICATION SUITE: PASSED (100%)");
    return 0;
}
