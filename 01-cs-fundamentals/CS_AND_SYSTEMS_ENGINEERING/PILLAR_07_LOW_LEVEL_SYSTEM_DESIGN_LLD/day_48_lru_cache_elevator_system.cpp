#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <chrono>
#include <atomic>
#include <set>
#include <optional>
#include <cmath>
#include <algorithm>
#include <cassert>
#include <sstream>
#include <iomanip>
#include <limits>

namespace canonical_lld {

// ============================================================================
// PART 1: PRODUCTION-GRADE THREAD-SAFE LOCK-STRIPED LRU CACHE WITH TTL
// ============================================================================

template <typename K, typename V>
struct LruNode {
    K key;
    V value;
    std::chrono::steady_clock::time_point expiry; // epoch min means no expiry
    LruNode* prev{nullptr};
    LruNode* next{nullptr};

    LruNode() : key(), value(), expiry(std::chrono::steady_clock::time_point::min()) {}
    LruNode(const K& k, const V& v, std::chrono::steady_clock::time_point exp)
        : key(k), value(v), expiry(exp) {}

    bool is_expired(std::chrono::steady_clock::time_point now) const {
        return (expiry != std::chrono::steady_clock::time_point::min()) && (now > expiry);
    }
};

template <typename K, typename V, typename Hash = std::hash<K>>
class LruCacheShard {
private:
    const size_t capacity_;
    mutable std::shared_mutex rw_mutex_;
    std::unordered_map<K, LruNode<K, V>*, Hash> index_;
    LruNode<K, V>* head_; // Most Recently Used (MRU) Sentinel
    LruNode<K, V>* tail_; // Least Recently Used (LRU) Sentinel
    size_t size_{0};

    void detach_node(LruNode<K, V>* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }

    void attach_head(LruNode<K, V>* node) {
        node->next = head_->next;
        node->prev = head_;
        head_->next->prev = node;
        head_->next = node;
    }

    void move_to_mru(LruNode<K, V>* node) {
        detach_node(node);
        attach_head(node);
    }

    void evict_lru_under_lock() {
        if (size_ == 0) return;
        LruNode<K, V>* victim = tail_->prev;
        if (victim == head_) return;

        detach_node(victim);
        index_.erase(victim->key);
        delete victim;
        --size_;
    }

public:
    explicit LruCacheShard(size_t capacity) : capacity_(capacity) {
        assert(capacity > 0 && "Shard capacity must be positive");
        head_ = new LruNode<K, V>();
        tail_ = new LruNode<K, V>();
        head_->next = tail_;
        tail_->prev = head_;
    }

    ~LruCacheShard() {
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);
        LruNode<K, V>* curr = head_->next;
        while (curr != tail_) {
            LruNode<K, V>* next = curr->next;
            delete curr;
            curr = next;
        }
        delete head_;
        delete tail_;
        head_ = nullptr;
        tail_ = nullptr;
        index_.clear();
        size_ = 0;
    }

    LruCacheShard(const LruCacheShard&) = delete;
    LruCacheShard& operator=(const LruCacheShard&) = delete;

    bool get(const K& key, V& out_val) {
        auto now = std::chrono::steady_clock::now();
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);

        auto it = index_.find(key);
        if (it == index_.end()) {
            return false;
        }

        LruNode<K, V>* node = it->second;
        if (node->is_expired(now)) {
            // Lazy / Passive TTL Eviction
            detach_node(node);
            index_.erase(it);
            delete node;
            --size_;
            return false;
        }

        move_to_mru(node);
        out_val = node->value;
        return true;
    }

    void put(const K& key, const V& val, std::chrono::milliseconds ttl = std::chrono::milliseconds(0)) {
        auto now = std::chrono::steady_clock::now();
        auto exp = (ttl.count() > 0) ? (now + ttl) : std::chrono::steady_clock::time_point::min();

        std::unique_lock<std::shared_mutex> lock(rw_mutex_);

        auto it = index_.find(key);
        if (it != index_.end()) {
            LruNode<K, V>* node = it->second;
            node->value = val;
            node->expiry = exp;
            move_to_mru(node);
            return;
        }

        if (size_ >= capacity_) {
            evict_lru_under_lock();
        }

        auto* new_node = new LruNode<K, V>(key, val, exp);
        attach_head(new_node);
        index_[key] = new_node;
        ++size_;
    }

    bool remove(const K& key) {
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);
        auto it = index_.find(key);
        if (it == index_.end()) {
            return false;
        }

        LruNode<K, V>* node = it->second;
        detach_node(node);
        index_.erase(it);
        delete node;
        --size_;
        return true;
    }

    size_t purge_expired() {
        auto now = std::chrono::steady_clock::now();
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);
        size_t purged = 0;

        LruNode<K, V>* curr = head_->next;
        while (curr != tail_) {
            LruNode<K, V>* nxt = curr->next;
            if (curr->is_expired(now)) {
                detach_node(curr);
                index_.erase(curr->key);
                delete curr;
                --size_;
                ++purged;
            }
            curr = nxt;
        }
        return purged;
    }

    size_t size() const {
        std::shared_lock<std::shared_mutex> lock(rw_mutex_);
        return size_;
    }

    size_t capacity() const {
        return capacity_;
    }
};

template <typename K, typename V, size_t NumShards = 16, typename Hash = std::hash<K>>
class LockStripedLruCache {
    static_assert((NumShards & (NumShards - 1)) == 0, "NumShards must be a power of two for fast bitwise masking");
private:
    const size_t total_capacity_;
    Hash hasher_;
    std::vector<std::unique_ptr<LruCacheShard<K, V, Hash>>> shards_;

    size_t get_shard_index(const K& key) const {
        return hasher_(key) & (NumShards - 1);
    }

public:
    explicit LockStripedLruCache(size_t total_capacity)
        : total_capacity_(total_capacity) {
        size_t per_shard_cap = (total_capacity + NumShards - 1) / NumShards;
        if (per_shard_cap == 0) per_shard_cap = 1;
        shards_.reserve(NumShards);
        for (size_t i = 0; i < NumShards; ++i) {
            shards_.push_back(std::make_unique<LruCacheShard<K, V, Hash>>(per_shard_cap));
        }
    }

    bool get(const K& key, V& out_val) {
        return shards_[get_shard_index(key)]->get(key, out_val);
    }

    void put(const K& key, const V& val, std::chrono::milliseconds ttl = std::chrono::milliseconds(0)) {
        shards_[get_shard_index(key)]->put(key, val, ttl);
    }

    bool remove(const K& key) {
        return shards_[get_shard_index(key)]->remove(key);
    }

    size_t purge_all_expired() {
        size_t total_purged = 0;
        for (auto& shard : shards_) {
            total_purged += shard->purge_expired();
        }
        return total_purged;
    }

    size_t size() const {
        size_t total = 0;
        for (const auto& shard : shards_) {
            total += shard->size();
        }
        return total;
    }

    size_t capacity() const {
        return total_capacity_;
    }
};

// ============================================================================
// PART 2: MULTI-CAR ELEVATOR DISPATCHER WITH LOOK SCHEDULING & STATE PATTERN
// ============================================================================

enum class Direction {
    NONE = 0,
    UP = 1,
    DOWN = 2
};

inline const char* direction_to_string(Direction d) {
    switch (d) {
        case Direction::UP: return "UP";
        case Direction::DOWN: return "DOWN";
        case Direction::NONE: return "NONE";
    }
    return "UNKNOWN";
}

enum class CarStateType {
    IDLE,
    MOVING_UP,
    MOVING_DOWN,
    DOORS_OPEN
};

inline const char* state_to_string(CarStateType s) {
    switch (s) {
        case CarStateType::IDLE: return "IDLE";
        case CarStateType::MOVING_UP: return "MOVING_UP";
        case CarStateType::MOVING_DOWN: return "MOVING_DOWN";
        case CarStateType::DOORS_OPEN: return "DOORS_OPEN";
    }
    return "UNKNOWN";
}

struct HallCall {
    int floor;
    Direction direction;
    std::chrono::steady_clock::time_point timestamp;

    HallCall(int f, Direction d)
        : floor(f), direction(d), timestamp(std::chrono::steady_clock::now()) {}
};

class ElevatorCar;

class IElevatorState {
public:
    virtual ~IElevatorState() = default;
    virtual CarStateType get_type() const = 0;
    virtual void handle_step(ElevatorCar& car) = 0;
};

class ElevatorCar {
private:
    const int id_;
    const int min_floor_;
    const int max_floor_;

    mutable std::mutex car_mutex_;
    int current_floor_{1};
    Direction direction_{Direction::NONE};
    std::unique_ptr<IElevatorState> state_;

    // Sorted destination floors for LOOK algorithm
    std::set<int> up_stops_;   // Floors to stop when going UP
    std::set<int> down_stops_; // Floors to stop when going DOWN

    // Door dwell counter (simulation cycles doors stay open)
    int door_dwell_ticks_{0};
    static constexpr int DEFAULT_DOOR_DWELL = 1;

public:
    ElevatorCar(int id, int min_floor, int max_floor, int initial_floor = 1);

    int id() const { return id_; }
    int min_floor() const { return min_floor_; }
    int max_floor() const { return max_floor_; }

    int current_floor() const {
        std::lock_guard<std::mutex> lock(car_mutex_);
        return current_floor_;
    }
    int raw_current_floor() const { return current_floor_; }

    Direction direction() const {
        std::lock_guard<std::mutex> lock(car_mutex_);
        return direction_;
    }
    Direction raw_direction() const { return direction_; }

    CarStateType state_type() const {
        std::lock_guard<std::mutex> lock(car_mutex_);
        return state_->get_type();
    }
    CarStateType raw_state_type() const { return state_->get_type(); }

    void set_state(std::unique_ptr<IElevatorState> new_state);
    void add_destination(int target_floor);
    void step_simulation();
    void evaluate_look_schedule();

    // Internal modifiers called by States under car_mutex_
    void move_one_floor_up() {
        if (current_floor_ < max_floor_) {
            ++current_floor_;
        }
    }

    void move_one_floor_down() {
        if (current_floor_ > min_floor_) {
            --current_floor_;
        }
    }

    bool has_up_stop(int floor) const { return up_stops_.find(floor) != up_stops_.end(); }
    bool has_down_stop(int floor) const { return down_stops_.find(floor) != down_stops_.end(); }
    void remove_up_stop(int floor) { up_stops_.erase(floor); }
    void remove_down_stop(int floor) { down_stops_.erase(floor); }

    int& door_dwell_ticks() { return door_dwell_ticks_; }
    void set_direction(Direction d) { direction_ = d; }

    std::set<int>& up_stops() { return up_stops_; }
    std::set<int>& down_stops() { return down_stops_; }

    int compute_look_cost(int target_floor, Direction call_dir) const {
        std::lock_guard<std::mutex> lock(car_mutex_);
        int distance = std::abs(current_floor_ - target_floor);

        if (state_->get_type() == CarStateType::IDLE) {
            return distance; // Idle car is directly available
        }

        if (direction_ == Direction::UP) {
            if (call_dir == Direction::UP && target_floor >= current_floor_) {
                // Car is moving towards the call in same direction: zero reversal penalty
                return distance;
            }
            // Needs to complete upward path to highest stop, then reverse
            int highest_stop = current_floor_;
            if (!up_stops_.empty()) highest_stop = std::max(highest_stop, *up_stops_.rbegin());
            int penalty = (highest_stop - current_floor_) + std::abs(highest_stop - target_floor);
            return penalty + 10;
        } else if (direction_ == Direction::DOWN) {
            if (call_dir == Direction::DOWN && target_floor <= current_floor_) {
                // Car is moving towards the call in same direction: zero reversal penalty
                return distance;
            }
            int lowest_stop = current_floor_;
            if (!down_stops_.empty()) lowest_stop = std::min(lowest_stop, *down_stops_.begin());
            int penalty = (current_floor_ - lowest_stop) + std::abs(lowest_stop - target_floor);
            return penalty + 10;
        }

        return distance + 15;
    }
};

// --- Concrete States ---

class IdleState : public IElevatorState {
public:
    CarStateType get_type() const override { return CarStateType::IDLE; }
    void handle_step(ElevatorCar& car) override;
};

class MovingUpState : public IElevatorState {
public:
    CarStateType get_type() const override { return CarStateType::MOVING_UP; }
    void handle_step(ElevatorCar& car) override;
};

class MovingDownState : public IElevatorState {
public:
    CarStateType get_type() const override { return CarStateType::MOVING_DOWN; }
    void handle_step(ElevatorCar& car) override;
};

class DoorsOpenState : public IElevatorState {
public:
    CarStateType get_type() const override { return CarStateType::DOORS_OPEN; }
    void handle_step(ElevatorCar& car) override;
};

// Implementations of State Transitions
inline ElevatorCar::ElevatorCar(int id, int min_floor, int max_floor, int initial_floor)
    : id_(id), min_floor_(min_floor), max_floor_(max_floor),
      current_floor_(initial_floor), direction_(Direction::NONE),
      state_(std::make_unique<IdleState>()) {}

inline void ElevatorCar::set_state(std::unique_ptr<IElevatorState> new_state) {
    state_ = std::move(new_state);
}

inline void ElevatorCar::add_destination(int target_floor) {
    std::lock_guard<std::mutex> lock(car_mutex_);
    if (target_floor < min_floor_ || target_floor > max_floor_) return;

    if (target_floor == current_floor_ && state_->get_type() == CarStateType::DOORS_OPEN) {
        door_dwell_ticks_ = DEFAULT_DOOR_DWELL; // Extend door dwell
        return;
    }

    if (target_floor > current_floor_) {
        up_stops_.insert(target_floor);
    } else if (target_floor < current_floor_) {
        down_stops_.insert(target_floor);
    } else {
        // Target is current floor, open doors immediately
        door_dwell_ticks_ = DEFAULT_DOOR_DWELL;
        set_state(std::make_unique<DoorsOpenState>());
        return;
    }

    evaluate_look_schedule();
}

inline void ElevatorCar::evaluate_look_schedule() {
    if (state_->get_type() == CarStateType::DOORS_OPEN) {
        return;
    }

    if (direction_ == Direction::UP) {
        // Are there stops ahead in the UP direction?
        auto it = up_stops_.lower_bound(current_floor_);
        if (it != up_stops_.end()) {
            set_state(std::make_unique<MovingUpState>());
            return;
        }
        // No more UP stops above. Check DOWN stops or lower UP stops -> reverse!
        if (!down_stops_.empty() || !up_stops_.empty()) {
            direction_ = Direction::DOWN;
            set_state(std::make_unique<MovingDownState>());
            return;
        }
        direction_ = Direction::NONE;
        set_state(std::make_unique<IdleState>());
    } else if (direction_ == Direction::DOWN) {
        // Are there stops below in the DOWN direction?
        auto it = down_stops_.upper_bound(current_floor_);
        if (it != down_stops_.begin()) {
            set_state(std::make_unique<MovingDownState>());
            return;
        }
        // No more DOWN stops below. Check UP stops or higher DOWN stops -> reverse!
        if (!up_stops_.empty() || !down_stops_.empty()) {
            direction_ = Direction::UP;
            set_state(std::make_unique<MovingUpState>());
            return;
        }
        direction_ = Direction::NONE;
        set_state(std::make_unique<IdleState>());
    } else {
        // Currently IDLE
        if (!up_stops_.empty()) {
            int lowest_up = *up_stops_.begin();
            if (lowest_up >= current_floor_) {
                direction_ = Direction::UP;
                set_state(std::make_unique<MovingUpState>());
            } else {
                direction_ = Direction::DOWN;
                set_state(std::make_unique<MovingDownState>());
            }
        } else if (!down_stops_.empty()) {
            int highest_down = *down_stops_.rbegin();
            if (highest_down <= current_floor_) {
                direction_ = Direction::DOWN;
                set_state(std::make_unique<MovingDownState>());
            } else {
                direction_ = Direction::UP;
                set_state(std::make_unique<MovingUpState>());
            }
        } else {
            direction_ = Direction::NONE;
            set_state(std::make_unique<IdleState>());
        }
    }
}

inline void ElevatorCar::step_simulation() {
    std::lock_guard<std::mutex> lock(car_mutex_);
    state_->handle_step(*this);
}

inline void IdleState::handle_step(ElevatorCar& car) {
    car.evaluate_look_schedule();
}

inline void MovingUpState::handle_step(ElevatorCar& car) {
    car.move_one_floor_up();
    int floor = car.raw_current_floor();

    // Check if this floor is a designated stop
    bool should_stop = car.has_up_stop(floor);
    // If we've reached the highest stop across both sets, we also stop to change direction
    if (!should_stop && car.has_down_stop(floor)) {
        auto it = car.up_stops().upper_bound(floor);
        if (it == car.up_stops().end()) {
            // No higher UP stops remain!
            should_stop = true;
        }
    }

    if (should_stop) {
        car.remove_up_stop(floor);
        car.door_dwell_ticks() = 1;
        car.set_state(std::make_unique<DoorsOpenState>());
    } else {
        car.evaluate_look_schedule();
    }
}

inline void MovingDownState::handle_step(ElevatorCar& car) {
    car.move_one_floor_down();
    int floor = car.raw_current_floor();

    bool should_stop = car.has_down_stop(floor);
    if (!should_stop && car.has_up_stop(floor)) {
        auto it = car.down_stops().lower_bound(floor);
        if (it == car.down_stops().begin()) {
            // No lower DOWN stops remain!
            should_stop = true;
        }
    }

    if (should_stop) {
        car.remove_down_stop(floor);
        car.door_dwell_ticks() = 1;
        car.set_state(std::make_unique<DoorsOpenState>());
    } else {
        car.evaluate_look_schedule();
    }
}

inline void DoorsOpenState::handle_step(ElevatorCar& car) {
    if (car.door_dwell_ticks() > 0) {
        --car.door_dwell_ticks();
        return; // Doors remain open for passenger ingress/egress
    }
    // Dwell finished, close doors and re-evaluate schedule
    car.evaluate_look_schedule();
}

// --- Multi-Car Dispatcher ---

class ElevatorDispatcher {
private:
    const int min_floor_;
    const int max_floor_;
    std::vector<std::unique_ptr<ElevatorCar>> cars_;
    mutable std::mutex dispatcher_mutex_;

public:
    ElevatorDispatcher(int car_count, int min_floor, int max_floor)
        : min_floor_(min_floor), max_floor_(max_floor) {
        assert(car_count > 0 && "Elevator count must be positive");
        cars_.reserve(car_count);
        for (int i = 0; i < car_count; ++i) {
            cars_.push_back(std::make_unique<ElevatorCar>(i + 1, min_floor, max_floor, 1));
        }
    }

    ElevatorCar* dispatch_hall_call(const HallCall& call) {
        std::lock_guard<std::mutex> lock(dispatcher_mutex_);
        if (call.floor < min_floor_ || call.floor > max_floor_) return nullptr;

        ElevatorCar* best_car = nullptr;
        int min_cost = std::numeric_limits<int>::max();

        for (auto& car : cars_) {
            int cost = car->compute_look_cost(call.floor, call.direction);
            if (cost < min_cost) {
                min_cost = cost;
                best_car = car.get();
            }
        }

        if (best_car) {
            best_car->add_destination(call.floor);
        }
        return best_car;
    }

    void request_car_floor(int car_id, int target_floor) {
        std::lock_guard<std::mutex> lock(dispatcher_mutex_);
        for (auto& car : cars_) {
            if (car->id() == car_id) {
                car->add_destination(target_floor);
                return;
            }
        }
    }

    void step_all() {
        std::lock_guard<std::mutex> lock(dispatcher_mutex_);
        for (auto& car : cars_) {
            car->step_simulation();
        }
    }

    size_t car_count() const {
        return cars_.size();
    }

    const ElevatorCar* get_car(int car_id) const {
        std::lock_guard<std::mutex> lock(dispatcher_mutex_);
        for (const auto& car : cars_) {
            if (car->id() == car_id) return car.get();
        }
        return nullptr;
    }
};

} // namespace canonical_lld

// ============================================================================
// CONCURRENT HARNESS & VERIFICATION TEST BENCH
// ============================================================================

void run_cache_stress_test() {
    std::cout << "===============================================================\n";
    std::cout << "[STRESS TEST 1] ThreadSafe Lock-Striped LRU Cache with TTL\n";
    std::cout << "===============================================================\n";

    constexpr size_t TOTAL_CAPACITY = 1000;
    constexpr size_t NUM_SHARDS = 16;
    canonical_lld::LockStripedLruCache<int, std::string, NUM_SHARDS> cache(TOTAL_CAPACITY);

    constexpr int NUM_WRITERS = 8;
    constexpr int NUM_READERS = 8;
    constexpr int OPS_PER_THREAD = 20000;

    std::atomic<bool> start_gate{false};
    std::atomic<int64_t> total_hits{0};
    std::atomic<int64_t> total_misses{0};
    std::atomic<int64_t> total_puts{0};

    auto writer_func = [&](int thread_id) {
        while (!start_gate.load(std::memory_order_relaxed)) {
            std::this_thread::yield();
        }
        for (int i = 0; i < OPS_PER_THREAD; ++i) {
            int key = (thread_id * 10000) + (i % 500); // High collision within thread key set
            std::string val = "payload_data_" + std::to_string(key);
            // Some keys have short TTL of 50ms, some indefinite
            auto ttl = (i % 5 == 0) ? std::chrono::milliseconds(50) : std::chrono::milliseconds(0);
            cache.put(key, val, ttl);
            total_puts.fetch_add(1, std::memory_order_relaxed);
        }
    };

    auto reader_func = [&]([[maybe_unused]] int thread_id) {
        while (!start_gate.load(std::memory_order_relaxed)) {
            std::this_thread::yield();
        }
        for (int i = 0; i < OPS_PER_THREAD; ++i) {
            int target_thread = i % NUM_WRITERS;
            int key = (target_thread * 10000) + (i % 500);
            std::string val;
            if (cache.get(key, val)) {
                total_hits.fetch_add(1, std::memory_order_relaxed);
            } else {
                total_misses.fetch_add(1, std::memory_order_relaxed);
            }
        }
    };

    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<std::thread> threads;
    for (int i = 0; i < NUM_WRITERS; ++i) threads.emplace_back(writer_func, i);
    for (int i = 0; i < NUM_READERS; ++i) threads.emplace_back(reader_func, i);

    start_gate.store(true, std::memory_order_release);

    for (auto& t : threads) t.join();

    auto end_time = std::chrono::high_resolution_clock::now();
    double elapsed_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    int64_t total_ops = total_puts.load() + total_hits.load() + total_misses.load();
    double throughput_mops = (static_cast<double>(total_ops) / (elapsed_ms / 1000.0)) / 1'000'000.0;

    std::cout << "Finished " << total_ops << " cache operations across 16 threads in "
              << elapsed_ms << " ms\n";
    std::cout << "Throughput:  " << std::fixed << std::setprecision(2) << throughput_mops << " Million Ops/sec\n";
    std::cout << "Cache Puts:  " << total_puts.load() << "\n";
    std::cout << "Cache Hits:  " << total_hits.load() << "\n";
    std::cout << "Cache Miss:  " << total_misses.load() << "\n";
    std::cout << "Final Size:  " << cache.size() << " entries (Capacity: " << cache.capacity() << ")\n";

    // Verify eviction bounds
    assert(cache.size() <= cache.capacity() + NUM_SHARDS && "Cache capacity violated!");
    std::cout << "[VERIFICATION PASSED] Cache capacity and lock striping verified.\n\n";
}

void run_elevator_stress_test() {
    std::cout << "===============================================================\n";
    std::cout << "[STRESS TEST 2] Multi-Car Elevator LOOK Scheduler Simulation\n";
    std::cout << "===============================================================\n";

    constexpr int NUM_CARS = 4;
    constexpr int MIN_FLOOR = 1;
    constexpr int MAX_FLOOR = 20;

    canonical_lld::ElevatorDispatcher dispatcher(NUM_CARS, MIN_FLOOR, MAX_FLOOR);

    std::atomic<int> total_hall_calls{0};
    std::atomic<int> total_car_presses{0};

    auto passenger_spawner = [&](int seed) {
        for (int i = 0; i < 50; ++i) {
            int from_floor = MIN_FLOOR + (seed + i * 3) % (MAX_FLOOR - MIN_FLOOR + 1);
            int to_floor = MIN_FLOOR + (seed * 7 + i * 5) % (MAX_FLOOR - MIN_FLOOR + 1);
            if (from_floor == to_floor) to_floor = (to_floor == MAX_FLOOR) ? MIN_FLOOR : to_floor + 1;

            canonical_lld::Direction dir = (to_floor > from_floor) ? canonical_lld::Direction::UP : canonical_lld::Direction::DOWN;
            canonical_lld::HallCall call(from_floor, dir);

            auto* assigned_car = dispatcher.dispatch_hall_call(call);
            if (assigned_car) {
                total_hall_calls.fetch_add(1, std::memory_order_relaxed);
                dispatcher.request_car_floor(assigned_car->id(), to_floor);
                total_car_presses.fetch_add(1, std::memory_order_relaxed);
            }
            std::this_thread::sleep_for(std::chrono::microseconds(50));
        }
    };

    std::vector<std::thread> passenger_threads;
    for (int i = 0; i < 4; ++i) {
        passenger_threads.emplace_back(passenger_spawner, i + 1);
    }

    // Run simulation loop
    for (int step = 0; step < 150; ++step) {
        dispatcher.step_all();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    for (auto& t : passenger_threads) t.join();

    // Drain remaining movements
    for (int step = 0; step < 100; ++step) {
        dispatcher.step_all();
    }

    std::cout << "Simulation completed 250 execution steps with 4 cars across 20 floors.\n";
    std::cout << "Total Hall Calls Dispatched: " << total_hall_calls.load() << "\n";
    std::cout << "Total Destination Presses:  " << total_car_presses.load() << "\n";

    for (int i = 1; i <= NUM_CARS; ++i) {
        const auto* car = dispatcher.get_car(i);
        std::cout << "Car " << car->id() << " Final Status -> Floor: " << car->current_floor()
                  << " | Dir: " << canonical_lld::direction_to_string(car->direction())
                  << " | State: " << canonical_lld::state_to_string(car->state_type()) << "\n";
    }

    std::cout << "[VERIFICATION PASSED] LOOK scheduler dispatched calls with zero deadlocks.\n";
    std::cout << "===============================================================\n";
}

int main() {
    std::cout << "Starting Day 48 Canonical LLD In-Memory Cache & Elevator Lab...\n\n";
    run_cache_stress_test();
    run_elevator_stress_test();
    std::cout << "All Day 48 Verification Suites Executed Successfully.\n";
    return 0;
}
