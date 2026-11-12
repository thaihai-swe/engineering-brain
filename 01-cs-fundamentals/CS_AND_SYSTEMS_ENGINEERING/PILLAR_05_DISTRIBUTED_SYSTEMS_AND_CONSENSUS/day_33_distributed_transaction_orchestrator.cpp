/**
 * ============================================================================
 * DAY 33 PRODUCTION LAB: DISTRIBUTED TRANSACTION & SAGA ORCHESTRATOR
 * File: day_33_distributed_transaction_orchestrator.cpp
 * Standard: C++20
 *
 * Compilation:
 *   clang++ -std=c++20 -Wall -Wextra -O2 day_33_distributed_transaction_orchestrator.cpp -o saga_lab
 * Execution:
 *   ./saga_lab
 * ============================================================================
 */

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <unordered_map>
#include <chrono>
#include <thread>
#include <cassert>
#include <optional>
#include <iomanip>
#include <sstream>
#include <cstdint>
#include <algorithm>
#include <mutex>

namespace saga {

// ============================================================================
// 1. TRANSACTIONAL OUTBOX & EVENT INFRASTRUCTURE
// ============================================================================

/**
 * @brief Represents a persistent Outbox record stored in the local database.
 */
struct OutboxEvent {
    uint64_t event_id;
    std::string aggregate_type;
    std::string aggregate_id;
    std::string event_type;
    std::string payload;
    uint64_t timestamp_ms;
    bool processed;
};

/**
 * @brief Thread-safe simulation of a database local Outbox Table.
 *
 * INVARIANT: Every domain mutation must append an OutboxEvent in the same
 * atomic boundary.
 */
class TransactionalOutbox {
private:
    std::vector<OutboxEvent> events_;
    uint64_t next_id_{1};
    std::mutex mtx_;

public:
    uint64_t append(const std::string& agg_type, const std::string& agg_id,
                    const std::string& ev_type, const std::string& payload) {
        std::lock_guard<std::mutex> lock(mtx_);
        uint64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        uint64_t id = next_id_++;
        events_.push_back({id, agg_type, agg_id, ev_type, payload, now, false});
        return id;
    }

    std::vector<OutboxEvent> poll_unprocessed() {
        std::lock_guard<std::mutex> lock(mtx_);
        std::vector<OutboxEvent> batch;
        for (auto& ev : events_) {
            if (!ev.processed) {
                batch.push_back(ev);
                ev.processed = true;
            }
        }
        return batch;
    }

    size_t size() const {
        return events_.size();
    }

    const std::vector<OutboxEvent>& get_all_events() const {
        return events_;
    }
};

/**
 * @brief Simulated Apache Kafka Distributed Topic Broker.
 */
class MessageBroker {
private:
    std::vector<OutboxEvent> published_stream_;
    std::mutex mtx_;

public:
    void publish(const OutboxEvent& event) {
        std::lock_guard<std::mutex> lock(mtx_);
        published_stream_.push_back(event);
    }

    size_t stream_size() const {
        return published_stream_.size();
    }

    const std::vector<OutboxEvent>& get_published() const {
        return published_stream_;
    }
};

// ============================================================================
// 2. DOMAIN MICROSERVICES (LOCAL ACID ENGINES)
// ============================================================================

enum class OrderStatus { PENDING, CONFIRMED, CANCELLED };

struct Order {
    std::string order_id;
    std::string user_id;
    double amount;
    OrderStatus status;
};

/**
 * @brief OrderService: Manages lifecycle of customer orders.
 */
class OrderService {
private:
    std::unordered_map<std::string, Order> orders_;
    TransactionalOutbox& outbox_;
    std::mutex mtx_;

public:
    explicit OrderService(TransactionalOutbox& outbox) : outbox_(outbox) {}

    bool create_order(const std::string& order_id, const std::string& user_id, double amount) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (orders_.find(order_id) != orders_.end()) {
            return false; // Order already exists
        }
        orders_[order_id] = {order_id, user_id, amount, OrderStatus::PENDING};
        outbox_.append("Order", order_id, "OrderCreated",
                       "{\"user\":\"" + user_id + "\",\"amount\":" + std::to_string(amount) + "}");
        return true;
    }

    bool confirm_order(const std::string& order_id) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = orders_.find(order_id);
        if (it == orders_.end() || it->second.status != OrderStatus::PENDING) {
            return false;
        }
        it->second.status = OrderStatus::CONFIRMED;
        outbox_.append("Order", order_id, "OrderConfirmed", "{}");
        return true;
    }

    bool cancel_order(const std::string& order_id) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = orders_.find(order_id);
        if (it == orders_.end()) {
            return false;
        }
        // Strict Idempotency: Cancelling an already cancelled order is a no-op success
        if (it->second.status == OrderStatus::CANCELLED) {
            return true;
        }
        it->second.status = OrderStatus::CANCELLED;
        outbox_.append("Order", order_id, "OrderCancelled", "{}");
        return true;
    }

    std::optional<Order> get_order(const std::string& order_id) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = orders_.find(order_id);
        if (it != orders_.end()) return it->second;
        return std::nullopt;
    }
};

/**
 * @brief PaymentService: Manages user ledger balances and card charges.
 */
class PaymentService {
private:
    std::unordered_map<std::string, double> accounts_;
    std::unordered_map<std::string, double> processed_charges_; // Idempotency Key -> Amount
    std::unordered_map<std::string, double> processed_refunds_; // Idempotency Key -> Amount
    TransactionalOutbox& outbox_;
    std::mutex mtx_;

public:
    explicit PaymentService(TransactionalOutbox& outbox) : outbox_(outbox) {}

    void set_balance(const std::string& user_id, double balance) {
        std::lock_guard<std::mutex> lock(mtx_);
        accounts_[user_id] = balance;
    }

    double get_balance(const std::string& user_id) {
        std::lock_guard<std::mutex> lock(mtx_);
        return accounts_[user_id];
    }

    bool process_payment(const std::string& idempotency_key, const std::string& user_id, double amount) {
        std::lock_guard<std::mutex> lock(mtx_);
        // 1. Idempotency Check: Return cached success on retried request
        if (processed_charges_.find(idempotency_key) != processed_charges_.end()) {
            return true;
        }
        // 2. Balance Verification
        if (accounts_[user_id] < amount) {
            return false; // Insufficient funds
        }
        // 3. Atomic Debit + Outbox Record
        accounts_[user_id] -= amount;
        processed_charges_[idempotency_key] = amount;
        outbox_.append("Payment", idempotency_key, "PaymentCharged",
                       "{\"user\":\"" + user_id + "\",\"amount\":" + std::to_string(amount) + "}");
        return true;
    }

    bool refund_payment(const std::string& idempotency_key, const std::string& user_id, double amount) {
        std::lock_guard<std::mutex> lock(mtx_);
        // 1. Idempotency Check: Prevents double refunds on network duplicate retries!
        if (processed_refunds_.find(idempotency_key) != processed_refunds_.end()) {
            return true; // Refund already applied
        }
        // 2. Verify payment was originally charged
        if (processed_charges_.find(idempotency_key) == processed_charges_.end()) {
            return true; // Nothing to refund
        }
        // 3. Atomic Credit + Outbox Record
        accounts_[user_id] += amount;
        processed_refunds_[idempotency_key] = amount;
        outbox_.append("Payment", idempotency_key, "PaymentRefunded",
                       "{\"user\":\"" + user_id + "\",\"amount\":" + std::to_string(amount) + "}");
        return true;
    }
};

/**
 * @brief InventoryService: Manages warehouse item SKU quantities.
 */
class InventoryService {
private:
    std::unordered_map<std::string, int> stock_;
    std::unordered_map<std::string, int> reservations_; // Idempotency Key -> Reserved Quantity
    TransactionalOutbox& outbox_;
    std::mutex mtx_;

public:
    explicit InventoryService(TransactionalOutbox& outbox) : outbox_(outbox) {}

    void set_stock(const std::string& sku, int quantity) {
        std::lock_guard<std::mutex> lock(mtx_);
        stock_[sku] = quantity;
    }

    int get_stock(const std::string& sku) {
        std::lock_guard<std::mutex> lock(mtx_);
        return stock_[sku];
    }

    bool reserve_stock(const std::string& idempotency_key, const std::string& sku, int qty, bool simulate_fault = false) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (simulate_fault) {
            return false; // Injected failure simulation (e.g., race condition / warehouse fire)
        }
        if (reservations_.find(idempotency_key) != reservations_.end()) {
            return true; // Idempotent success
        }
        if (stock_[sku] < qty) {
            return false; // Insufficient inventory
        }
        stock_[sku] -= qty;
        reservations_[idempotency_key] = qty;
        outbox_.append("Inventory", idempotency_key, "StockReserved",
                       "{\"sku\":\"" + sku + "\",\"qty\":" + std::to_string(qty) + "}");
        return true;
    }

    bool release_stock(const std::string& idempotency_key, const std::string& sku) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = reservations_.find(idempotency_key);
        if (it == reservations_.end()) {
            return true; // Idempotent no-op
        }
        int qty = it->second;
        stock_[sku] += qty;
        reservations_.erase(it);
        outbox_.append("Inventory", idempotency_key, "StockReleased",
                       "{\"sku\":\"" + sku + "\",\"qty\":" + std::to_string(qty) + "}");
        return true;
    }
};

/**
 * @brief ShippingService: Dispatches courier packages and generates labels.
 */
class ShippingService {
private:
    std::unordered_map<std::string, std::string> shipments_; // Order ID -> Tracking #
    TransactionalOutbox& outbox_;
    std::mutex mtx_;

public:
    explicit ShippingService(TransactionalOutbox& outbox) : outbox_(outbox) {}

    bool dispatch(const std::string& idempotency_key, const std::string& order_id, const std::string& destination) {
        std::lock_guard<std::mutex> lock(mtx_);
        if (shipments_.find(order_id) != shipments_.end()) {
            return true; // Already dispatched
        }
        std::string tracking = "TRK-" + order_id;
        shipments_[order_id] = tracking;
        outbox_.append("Shipping", idempotency_key, "ShipmentDispatched",
                       "{\"order\":\"" + order_id + "\",\"dest\":\"" + destination + "\"}");
        return true;
    }

    bool cancel_shipment(const std::string& idempotency_key, const std::string& order_id) {
        std::lock_guard<std::mutex> lock(mtx_);
        auto it = shipments_.find(order_id);
        if (it == shipments_.end()) {
            return true; // Nothing to cancel
        }
        shipments_.erase(it);
        outbox_.append("Shipping", idempotency_key, "ShipmentCancelled",
                       "{\"order\":\"" + order_id + "\"}");
        return true;
    }

    bool has_shipment(const std::string& order_id) {
        std::lock_guard<std::mutex> lock(mtx_);
        return shipments_.find(order_id) != shipments_.end();
    }
};

// ============================================================================
// 3. RESILIENT SAGA ORCHESTRATION ENGINE
// ============================================================================

enum class StepExecutionStatus {
    NOT_RUN,
    EXECUTED,
    FAILED,
    COMPENSATED
};

struct SagaStep {
    std::string name;
    std::function<bool()> execute_action;
    std::function<bool()> compensate_action;
    StepExecutionStatus status{StepExecutionStatus::NOT_RUN};
    int retry_count{0};
};

enum class SagaExecutionState {
    IDLE,
    EXECUTING_FORWARD,
    COMPENSATING_BACKWARD,
    COMPLETED_SUCCESS,
    ROLLED_BACK_CONSISTENT,
    CRITICAL_UNRECOVERABLE
};

/**
 * @brief Enterprise Saga Orchestrator: Executes forward transactions and
 * handles reverse compensations with automatic retries on failure.
 */
class SagaOrchestrator {
private:
    std::string saga_id_;
    std::vector<SagaStep> steps_;
    SagaExecutionState state_{SagaExecutionState::IDLE};
    std::vector<std::string> audit_log_;

    void log(const std::string& msg) {
        audit_log_.push_back("[" + saga_id_ + "] " + msg);
        std::cout << "  │ [ORCHESTRATOR:" << saga_id_ << "] " << msg << "\n";
    }

public:
    explicit SagaOrchestrator(std::string saga_id) : saga_id_(std::move(saga_id)) {}

    void add_step(const std::string& name,
                  std::function<bool()> forward_fn,
                  std::function<bool()> compensate_fn) {
        steps_.push_back({name, std::move(forward_fn), std::move(compensate_fn),
                          StepExecutionStatus::NOT_RUN, 0});
    }

    bool run() {
        log("BEGIN SAGA WORKFLOW with " + std::to_string(steps_.size()) + " steps.");
        state_ = SagaExecutionState::EXECUTING_FORWARD;

        int failed_step_index = -1;

        // --- FORWARD EXECUTION PHASE ---
        for (size_t i = 0; i < steps_.size(); ++i) {
            auto& step = steps_[i];
            log("Executing Step " + std::to_string(i + 1) + "/" + std::to_string(steps_.size()) +
                ": [" + step.name + "] Forward Action...");

            bool success = step.execute_action();
            if (success) {
                step.status = StepExecutionStatus::EXECUTED;
                log("Step [" + step.name + "] SUCCEEDED.");
            } else {
                step.status = StepExecutionStatus::FAILED;
                log("Step [" + step.name + "] FAILED! Halting forward execution immediately.");
                failed_step_index = static_cast<int>(i);
                break;
            }
        }

        // If all forward steps succeeded
        if (failed_step_index == -1) {
            state_ = SagaExecutionState::COMPLETED_SUCCESS;
            log("SAGA COMPLETED SUCCESSFULLY. All transactions committed locally.");
            return true;
        }

        // --- BACKWARD COMPENSATION PHASE ---
        state_ = SagaExecutionState::COMPENSATING_BACKWARD;
        log("ENTERING BACKWARD COMPENSATION PHASE. Rolling back from step " +
            std::to_string(failed_step_index) + "...");

        bool all_compensated = true;
        // Rollback strictly in reverse order of successfully executed steps: (failed_step_index - 1) down to 0
        for (int i = failed_step_index - 1; i >= 0; --i) {
            auto& step = steps_[i];
            log("Compensating Step " + std::to_string(i + 1) + ": [" + step.name + "] Backward Action...");

            bool comp_ok = false;
            const int MAX_RETRIES = 3;
            for (int r = 0; r < MAX_RETRIES; ++r) {
                step.retry_count++;
                if (step.compensate_action()) {
                    comp_ok = true;
                    break;
                }
                log("WARNING: Compensation for [" + step.name + "] attempt " +
                    std::to_string(r + 1) + " failed. Retrying...");
            }

            if (comp_ok) {
                step.status = StepExecutionStatus::COMPENSATED;
                log("Step [" + step.name + "] COMPENSATED SUCCESSFULLY.");
            } else {
                log("CRITICAL ERROR: Step [" + step.name + "] FAILED COMPENSATION after " +
                    std::to_string(MAX_RETRIES) + " retries!");
                all_compensated = false;
            }
        }

        if (all_compensated) {
            state_ = SagaExecutionState::ROLLED_BACK_CONSISTENT;
            log("SAGA ROLLED BACK TO EVENTUAL CONSISTENCY. Zero state leaked.");
            return false;
        } else {
            state_ = SagaExecutionState::CRITICAL_UNRECOVERABLE;
            log("SAGA IN CRITICAL UNRECOVERABLE STATE. Human intervention required!");
            return false;
        }
    }

    SagaExecutionState get_state() const { return state_; }
    const std::vector<std::string>& get_audit_log() const { return audit_log_; }
};

// ============================================================================
// 4. DEBEZIUM CHANGE DATA CAPTURE (CDC) SIMULATOR
// ============================================================================

/**
 * @brief Simulates Debezium reading the database Write-Ahead Log stream
 * and pushing committed events to Apache Kafka.
 */
class DebeziumCdcEngine {
private:
    TransactionalOutbox& outbox_;
    MessageBroker& broker_;

public:
    DebeziumCdcEngine(TransactionalOutbox& outbox, MessageBroker& broker)
        : outbox_(outbox), broker_(broker) {}

    size_t poll_and_stream() {
        auto batch = outbox_.poll_unprocessed();
        for (const auto& ev : batch) {
            broker_.publish(ev);
        }
        return batch.size();
    }
};

} // namespace saga

// ============================================================================
// 5. TEST HARNESS & INDUSTRIAL VERIFICATION SUITES
// ============================================================================

int main() {
    using namespace saga;

    std::cout << "====================================================================\n";
    std::cout << "   DAY 33: DISTRIBUTED TRANSACTION & SAGA ORCHESTRATOR LAB         \n";
    std::cout << "====================================================================\n\n";

    TransactionalOutbox shared_outbox;
    MessageBroker kafka_broker;
    DebeziumCdcEngine cdc_streamer(shared_outbox, kafka_broker);

    OrderService order_svc(shared_outbox);
    PaymentService payment_svc(shared_outbox);
    InventoryService inventory_svc(shared_outbox);
    ShippingService shipping_svc(shared_outbox);

    // Initial domain state setup
    const std::string user = "alice_007";
    payment_svc.set_balance(user, 1000.0);
    inventory_svc.set_stock("ITEM-LAPTOP-X1", 10);

    // ------------------------------------------------------------------------
    // TEST 1: Happy Path Saga (Complete Forward Execution)
    // ------------------------------------------------------------------------
    std::cout << "[TEST SUITE 1] Executing Happy-Path 4-Step Saga Workflow...\n";
    {
        const std::string order_id = "ORD-SUCCESS-101";
        const double item_cost = 250.0;
        const std::string sku = "ITEM-LAPTOP-X1";

        SagaOrchestrator saga("SAGA-TX-001");

        // Step 1: Create Order
        saga.add_step(
            "OrderService::CreateOrder",
            [&]() { return order_svc.create_order(order_id, user, item_cost); },
            [&]() { return order_svc.cancel_order(order_id); }
        );

        // Step 2: Payment Authorization
        saga.add_step(
            "PaymentService::ChargeCard",
            [&]() { return payment_svc.process_payment(order_id, user, item_cost); },
            [&]() { return payment_svc.refund_payment(order_id, user, item_cost); }
        );

        // Step 3: Inventory Reservation
        saga.add_step(
            "InventoryService::ReserveStock",
            [&]() { return inventory_svc.reserve_stock(order_id, sku, 1, false); },
            [&]() { return inventory_svc.release_stock(order_id, sku); }
        );

        // Step 4: Shipping Dispatch & Order Confirmation
        saga.add_step(
            "ShippingService::DispatchShipment",
            [&]() {
                bool s_ok = shipping_svc.dispatch(order_id, order_id, "123 Distributed Way");
                if (s_ok) order_svc.confirm_order(order_id);
                return s_ok;
            },
            [&]() {
                return shipping_svc.cancel_shipment(order_id, order_id);
            }
        );

        bool outcome = saga.run();
        assert(outcome == true);
        assert(saga.get_state() == SagaExecutionState::COMPLETED_SUCCESS);

        // Verify domain invariants
        auto ord = order_svc.get_order(order_id);
        assert(ord.has_value() && ord->status == OrderStatus::CONFIRMED);
        assert(payment_svc.get_balance(user) == 750.0);
        assert(inventory_svc.get_stock(sku) == 9);
        assert(shipping_svc.has_shipment(order_id) == true);

        // Stream CDC outbox to Kafka
        size_t streamed = cdc_streamer.poll_and_stream();
        std::cout << "  ✓ CDC Engine streamed " << streamed << " events to Kafka broker.\n";
        assert(streamed >= 4);
        std::cout << "  [PASSED] Test 1: Forward Saga completed with all local ACID commits.\n\n";
    }

    // ------------------------------------------------------------------------
    // TEST 2: Injected Failure & Backward Rollback Compensation
    // ------------------------------------------------------------------------
    std::cout << "[TEST SUITE 2] Failure Injection at Step 3 (Inventory Out-Of-Stock)...\n";
    {
        const std::string order_id = "ORD-FAIL-202";
        const double item_cost = 500.0;
        const std::string sku = "ITEM-LAPTOP-X1";

        SagaOrchestrator saga("SAGA-TX-002");

        saga.add_step(
            "OrderService::CreateOrder",
            [&]() { return order_svc.create_order(order_id, user, item_cost); },
            [&]() { return order_svc.cancel_order(order_id); }
        );

        saga.add_step(
            "PaymentService::ChargeCard",
            [&]() { return payment_svc.process_payment(order_id, user, item_cost); },
            [&]() { return payment_svc.refund_payment(order_id, user, item_cost); }
        );

        // Simulate Inventory Failure (e.g. concurrent race depleted stock)
        saga.add_step(
            "InventoryService::ReserveStock",
            [&]() { return inventory_svc.reserve_stock(order_id, sku, 1, true /* FORCE FAULT */); },
            [&]() { return inventory_svc.release_stock(order_id, sku); }
        );

        saga.add_step(
            "ShippingService::DispatchShipment",
            [&]() { return shipping_svc.dispatch(order_id, order_id, "789 Fail Ave"); },
            [&]() { return shipping_svc.cancel_shipment(order_id, order_id); }
        );

        bool outcome = saga.run();
        assert(outcome == false);
        assert(saga.get_state() == SagaExecutionState::ROLLED_BACK_CONSISTENT);

        // Assert domain consistency: funds refunded, order cancelled, zero shipments created
        auto ord = order_svc.get_order(order_id);
        assert(ord.has_value() && ord->status == OrderStatus::CANCELLED);
        assert(payment_svc.get_balance(user) == 750.0); // Exact balance restored (no leaked money!)
        assert(inventory_svc.get_stock(sku) == 9);       // Inventory count unmodified
        assert(shipping_svc.has_shipment(order_id) == false);

        size_t streamed = cdc_streamer.poll_and_stream();
        std::cout << "  ✓ CDC Engine streamed " << streamed << " compensation events to Kafka broker.\n";
        std::cout << "  [PASSED] Test 2: Orchestrator safely halted forward path and compensated backward.\n\n";
    }

    // ------------------------------------------------------------------------
    // TEST 3: Compensation Network Retry & Idempotency Guarantee
    // ------------------------------------------------------------------------
    std::cout << "[TEST SUITE 3] Compensation Idempotency Under Duplicate Network Retries...\n";
    {
        const std::string dup_tx = "TX-IDEMPOTENCY-TEST";
        const double charge_val = 100.0;

        // Perform initial charge
        bool charged = payment_svc.process_payment(dup_tx, user, charge_val);
        assert(charged);
        assert(payment_svc.get_balance(user) == 650.0);

        // Simulate orchestrator retrying refund 5 times due to network timeouts/resets
        std::cout << "  Simulating 5 duplicate compensation refunds on PaymentService...\n";
        for (int i = 1; i <= 5; ++i) {
            bool refund_ok = payment_svc.refund_payment(dup_tx, user, charge_val);
            assert(refund_ok);
        }

        // Assert balance was credited EXACTLY once!
        assert(payment_svc.get_balance(user) == 750.0);
        std::cout << "  ✓ User balance strictly preserved at " << payment_svc.get_balance(user)
                  << "$ despite 5 compensation retries (No double-refund exploit).\n";
        std::cout << "  [PASSED] Test 3: Compensation handlers are strictly idempotent.\n\n";
    }

    std::cout << "====================================================================\n";
    std::cout << "   ALL DISTRIBUTED TRANSACTION & SAGA SUITES PASSED CLEANLY!       \n";
    std::cout << "====================================================================\n";
    return 0;
}
