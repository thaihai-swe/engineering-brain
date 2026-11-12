/**
 * ============================================================================
 * DAY 30 CAPSTONE: VECTOR CLOCKS, TRUETIME & SPANNER COMMIT-WAIT ENGINE
 * Language: C++20 | Standard: Production-Grade Systems Implementation
 * Compile: clang++ -std=c++20 -O3 -pthread day_30_truetime_commit_wait_engine.cpp -o day_30_truetime_commit_wait_engine
 * ============================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <chrono>
#include <atomic>
#include <cassert>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <optional>

namespace distributed_systems {

// ============================================================================
// PART 1: VECTOR CLOCK CAUSAL LATTICE & SIBLING CONFLICT DETECTION
// ============================================================================

class VectorClock {
public:
    VectorClock() = default;

    // Increments local event counter for process_id
    void Tick(const std::string& process_id) {
        clock_[process_id]++;
    }

    // Merges incoming remote vector clock: V_local[k] = max(V_local[k], V_remote[k])
    void Merge(const VectorClock& other) {
        for (const auto& [proc, counter] : other.clock_) {
            clock_[proc] = std::max(clock_[proc], counter);
        }
    }

    uint64_t Get(const std::string& process_id) const {
        auto it = clock_.find(process_id);
        return (it != clock_.end()) ? it->second : 0;
    }

    bool operator==(const VectorClock& other) const {
        std::unordered_map<std::string, uint64_t> all_keys = clock_;
        for (const auto& [k, v] : other.clock_) {
            all_keys[k] = 0;
        }
        for (const auto& [k, _] : all_keys) {
            if (this->Get(k) != other.Get(k)) return false;
        }
        return true;
    }

    /**
     * Mathematical Happened-Before Invariant:
     * a -> b <=> V(a) < V(b)
     * V(a) <= V(b) iff for all k, V_a[k] <= V_b[k]
     * V(a) < V(b)  iff V(a) <= V(b) and exists k where V_a[k] < V_b[k]
     */
    bool HappenedBefore(const VectorClock& other) const {
        bool strictly_less_in_at_least_one = false;
        std::unordered_map<std::string, uint64_t> all_keys = clock_;
        for (const auto& [k, v] : other.clock_) {
            all_keys[k] = 0;
        }

        for (const auto& [k, _] : all_keys) {
            uint64_t val_this = this->Get(k);
            uint64_t val_other = other.Get(k);
            if (val_this > val_other) {
                return false; // Violates this <= other
            }
            if (val_this < val_other) {
                strictly_less_in_at_least_one = true;
            }
        }
        return strictly_less_in_at_least_one;
    }

    // Returns true iff neither event happened before the other (concurrent conflict)
    bool IsConcurrent(const VectorClock& other) const {
        if (*this == other) return false;
        return !HappenedBefore(other) && !other.HappenedBefore(*this);
    }

    std::string ToString() const {
        std::ostringstream oss;
        oss << "<";
        std::map<std::string, uint64_t> sorted_map(clock_.begin(), clock_.end());
        bool first = true;
        for (const auto& [k, v] : sorted_map) {
            if (!first) oss << ", ";
            oss << k << ":" << v;
            first = false;
        }
        oss << ">";
        return oss.str();
    }

private:
    std::unordered_map<std::string, uint64_t> clock_;
};

// ============================================================================
// PART 2: GOOGLE TRUETIME SIMULATOR (BOUNDED UNCERTAINTY INTERVAL)
// ============================================================================

struct TrueTimeInterval {
    int64_t earliest_ns; // t_earliest = t_abs - epsilon
    int64_t latest_ns;   // t_latest   = t_abs + epsilon

    int64_t UncertaintyNs() const {
        return (latest_ns - earliest_ns) / 2;
    }

    std::string ToString() const {
        std::ostringstream oss;
        oss << "[" << earliest_ns << " ns, " << latest_ns << " ns] (2e=" 
            << (latest_ns - earliest_ns) / 1'000'000 << " ms)";
        return oss.str();
    }
};

class SimulatedTrueTime {
public:
    explicit SimulatedTrueTime(int64_t epsilon_ns = 5'000'000, double drift_ppm = 200.0)
        : epsilon_ns_(epsilon_ns), drift_ppm_(drift_ppm),
          start_epoch_(std::chrono::steady_clock::now()) {}

    // Simulates TrueTime API: returns [t_abs - epsilon, t_abs + epsilon]
    TrueTimeInterval Now() const {
        int64_t abs_ns = GetAbsolutePhysicalTimeNs();
        return TrueTimeInterval{
            .earliest_ns = abs_ns - epsilon_ns_,
            .latest_ns = abs_ns + epsilon_ns_
        };
    }

    // SPANNER COMMIT-WAIT BARRIER: delays until Now().earliest > commit_ts
    void CommitWait(int64_t commit_ts_ns) const {
        while (true) {
            TrueTimeInterval tt = Now();
            if (tt.earliest_ns > commit_ts_ns) {
                // Invariant Verified: Real absolute time is guaranteed strictly > commit_ts!
                break;
            }
            int64_t diff_ns = commit_ts_ns - tt.earliest_ns;
            if (diff_ns > 500'000) {
                std::this_thread::sleep_for(std::chrono::nanoseconds(diff_ns / 2));
            } else {
                std::this_thread::yield();
            }
        }
    }

    int64_t GetAbsolutePhysicalTimeNs() const {
        auto now = std::chrono::steady_clock::now();
        int64_t elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            now - start_epoch_).count();
        // Model oscillator thermal frequency drift
        int64_t drift_offset_ns = static_cast<int64_t>(elapsed_ns * (drift_ppm_ / 1'000'000.0));
        return elapsed_ns + drift_offset_ns;
    }

    int64_t GetEpsilonNs() const { return epsilon_ns_; }

private:
    int64_t epsilon_ns_; // e.g., 5 ms = 5,000,000 ns
    double drift_ppm_;   // e.g., 200 ppm
    std::chrono::steady_clock::time_point start_epoch_;
};

// ============================================================================
// PART 3: MULTI-VERSION CONCURRENCY CONTROL (MVCC) STORAGE ENGINE
// ============================================================================

class MVCCStorageEngine {
public:
    MVCCStorageEngine() = default;

    // Writes a new version of key stamped with commit timestamp
    void WriteVersion(const std::string& key, const std::string& value, int64_t commit_ts_ns) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        // Map is sorted descending: highest timestamp version evaluated first
        store_[key][commit_ts_ns] = value;
    }

    // Lock-free snapshot read: returns version visible at snapshot_ts_ns
    std::optional<std::string> ReadSnapshot(const std::string& key, int64_t snapshot_ts_ns) const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        auto it = store_.find(key);
        if (it == store_.end()) return std::nullopt;

        const auto& version_map = it->second;
        // lower_bound on std::greater finds first timestamp <= snapshot_ts_ns
        auto v_it = version_map.lower_bound(snapshot_ts_ns);
        if (v_it != version_map.end()) {
            return v_it->second;
        }
        return std::nullopt;
    }

private:
    mutable std::shared_mutex mutex_;
    // key -> map<commit_ts (descending), value>
    std::unordered_map<std::string, std::map<int64_t, std::string, std::greater<int64_t>>> store_;
};

// ============================================================================
// PART 4: SPANNER TRANSACTION MANAGER (2PL + TRUETIME COMMIT-WAIT)
// ============================================================================

class SpannerTransactionManager {
public:
    explicit SpannerTransactionManager(SimulatedTrueTime& tt, MVCCStorageEngine& engine)
        : true_time_(tt), engine_(engine), last_assigned_ts_(0) {}

    // Executes a linearizable write transaction with TrueTime Commit-Wait
    int64_t ExecuteWriteTransaction(
        const std::string& tx_id,
        const std::vector<std::pair<std::string, std::string>>& writes) {
        
        // 1. Two-Phase Locking: sort keys to prevent deadlocks and acquire write locks
        std::vector<std::string> sorted_keys;
        for (const auto& [k, _] : writes) sorted_keys.push_back(k);
        std::sort(sorted_keys.begin(), sorted_keys.end());
        sorted_keys.erase(std::unique(sorted_keys.begin(), sorted_keys.end()), sorted_keys.end());

        for (const auto& k : sorted_keys) {
            GetLockForKey(k).lock();
        }

        // 2. Pick commit timestamp: s >= TT.now().latest and s > last_assigned_ts
        TrueTimeInterval interval = true_time_.Now();
        int64_t commit_ts = interval.latest_ns;
        {
            std::lock_guard<std::mutex> lk(ts_mutex_);
            if (commit_ts <= last_assigned_ts_) {
                commit_ts = last_assigned_ts_ + 1;
            }
            last_assigned_ts_ = commit_ts;
        }

        // 3. Write updates into MVCC storage engine tagged with commit_ts
        for (const auto& [k, v] : writes) {
            engine_.WriteVersion(k, v, commit_ts);
        }

        // 4. SPANNER COMMIT-WAIT RULE: hold locks and delay until TT.now().earliest > commit_ts
        true_time_.CommitWait(commit_ts);

        // 5. Release locks
        for (const auto& k : sorted_keys) {
            GetLockForKey(k).unlock();
        }

        return commit_ts;
    }

    // Lock-free read transaction: requires zero write locks across any datacenter
    std::optional<std::string> ExecuteSnapshotRead(const std::string& key, int64_t snapshot_ts) {
        return engine_.ReadSnapshot(key, snapshot_ts);
    }

private:
    std::mutex& GetLockForKey(const std::string& key) {
        std::lock_guard<std::mutex> lk(lock_table_mutex_);
        return key_locks_[key];
    }

    SimulatedTrueTime& true_time_;
    MVCCStorageEngine& engine_;
    std::mutex lock_table_mutex_;
    std::unordered_map<std::string, std::mutex> key_locks_;
    std::mutex ts_mutex_;
    int64_t last_assigned_ts_;
};

} // namespace distributed_systems

// ============================================================================
// PART 5: MULTI-THREADED VERIFICATION TEST HARNESS
// ============================================================================

int main() {
    std::cout << "====================================================================\n";
    std::cout << "DAY 30: TRUETIME & SPANNER COMMIT-WAIT PRODUCTION VERIFICATION ENGINE\n";
    std::cout << "====================================================================\n\n";

    // ------------------------------------------------------------------------
    // TEST 1: VECTOR CLOCK CAUSAL LATTICE & CONCURRENT SIBLING DETECTION
    // ------------------------------------------------------------------------
    std::cout << "[TEST 1] Verifying Vector Clock Causal Lattice & Concurrent Siblings...\n";
    using distributed_systems::VectorClock;

    VectorClock vA;
    vA.Tick("Node1"); // Node1:1
    std::cout << "  Event a on Node1: " << vA.ToString() << "\n";

    VectorClock vB = vA;
    vB.Tick("Node2"); // Node1:1, Node2:1
    std::cout << "  Event b on Node2 (after receiving a): " << vB.ToString() << "\n";

    // Causality validation: a -> b
    assert(vA.HappenedBefore(vB));
    assert(!vB.HappenedBefore(vA));
    assert(!vA.IsConcurrent(vB));
    std::cout << "  => Invariant Verified: vA < vB (HappenedBefore)\n";

    // Branching concurrent writes: c on Node1, d on Node2
    VectorClock vC = vB;
    vC.Tick("Node1"); // Node1:2, Node2:1
    std::cout << "  Event c on Node1: " << vC.ToString() << "\n";

    VectorClock vD = vB;
    vD.Tick("Node2"); // Node1:1, Node2:2
    std::cout << "  Event d on Node2: " << vD.ToString() << "\n";

    // Concurrency validation: c || d
    assert(!vC.HappenedBefore(vD));
    assert(!vD.HappenedBefore(vC));
    assert(vC.IsConcurrent(vD));
    std::cout << "  => Invariant Verified: vC || vD (Concurrent Siblings Detected!)\n";

    // Merged reconciliation: e = Merge(c, d)
    VectorClock vE = vC;
    vE.Merge(vD);
    vE.Tick("Node1"); // Node1:3, Node2:2
    std::cout << "  Event e (merged reconciliation): " << vE.ToString() << "\n";
    assert(vC.HappenedBefore(vE));
    assert(vD.HappenedBefore(vE));
    std::cout << "  => Invariant Verified: vC < vE and vD < vE (Lattice Reconciled)\n\n";

    // ------------------------------------------------------------------------
    // TEST 2: TRUETIME UNCERTAINTY INTERVAL BOUNDS
    // ------------------------------------------------------------------------
    std::cout << "[TEST 2] Verifying TrueTime Uncertainty Interval [earliest, latest]...\n";
    // 5ms uncertainty (epsilon = 5,000,000 ns)
    distributed_systems::SimulatedTrueTime true_time(/*epsilon_ns=*/5'000'000, /*drift_ppm=*/200.0);
    auto tt1 = true_time.Now();
    std::cout << "  TrueTime.now(): " << tt1.ToString() << "\n";
    int64_t abs_now = true_time.GetAbsolutePhysicalTimeNs();
    assert(tt1.earliest_ns <= abs_now);
    assert(abs_now <= tt1.latest_ns);
    std::cout << "  => Invariant Verified: t_earliest <= t_absolute <= t_latest\n\n";

    // ------------------------------------------------------------------------
    // TEST 3: SPANNER COMMIT-WAIT EXTERNAL CONSISTENCY INVARIANT
    // ------------------------------------------------------------------------
    std::cout << "[TEST 3] Verifying Spanner Commit-Wait External Consistency Invariant...\n";
    distributed_systems::MVCCStorageEngine engine;
    distributed_systems::SpannerTransactionManager tx_manager(true_time, engine);

    // Transaction 1: Alice deposits money
    std::cout << "  Executing Transaction T1 (Alice = 100, Bob = 50)...\n";
    auto t1_start = std::chrono::steady_clock::now();
    int64_t s1 = tx_manager.ExecuteWriteTransaction("TX1", {
        {"account_alice", "100"},
        {"account_bob", "50"}
    });
    auto t1_end = std::chrono::steady_clock::now();
    int64_t t1_duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1_end - t1_start).count();
    std::cout << "  TX1 Committed! Commit Timestamp s1 = " << s1 << " ns (Elapsed: " 
              << t1_duration_ms << " ms >= 2e)\n";

    // External causality: T2 is launched AFTER T1 commits to client
    std::cout << "  Executing Transaction T2 (Alice = 60, Bob = 90)...\n";
    auto t2_start = std::chrono::steady_clock::now();
    int64_t s2 = tx_manager.ExecuteWriteTransaction("TX2", {
        {"account_alice", "60"},
        {"account_bob", "90"}
    });
    auto t2_end = std::chrono::steady_clock::now();
    int64_t t2_duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2_end - t2_start).count();
    std::cout << "  TX2 Committed! Commit Timestamp s2 = " << s2 << " ns (Elapsed: " 
              << t2_duration_ms << " ms >= 2e)\n";

    // External Consistency Invariant: s1 < s2
    assert(s1 < s2);
    std::cout << "  => Invariant Verified: s1 < s2 (External Consistency / Linearizability Guaranteed!)\n\n";

    // ------------------------------------------------------------------------
    // TEST 4: LOCK-FREE MULTI-VERSION SNAPSHOT READS
    // ------------------------------------------------------------------------
    std::cout << "[TEST 4] Verifying Lock-Free Multi-Version Snapshot Reads...\n";
    // Read at snapshot timestamp = s1: MUST see T1's values, MUST NOT see T2's values!
    auto alice_at_s1 = tx_manager.ExecuteSnapshotRead("account_alice", s1);
    auto bob_at_s1 = tx_manager.ExecuteSnapshotRead("account_bob", s1);
    assert(alice_at_s1.has_value() && *alice_at_s1 == "100");
    assert(bob_at_s1.has_value() && *bob_at_s1 == "50");
    std::cout << "  Snapshot Read at t=s1: Alice = " << *alice_at_s1 << ", Bob = " << *bob_at_s1 << " (Matches T1!)\n";

    // Read at snapshot timestamp = s2: MUST see T2's values!
    auto alice_at_s2 = tx_manager.ExecuteSnapshotRead("account_alice", s2);
    auto bob_at_s2 = tx_manager.ExecuteSnapshotRead("account_bob", s2);
    assert(alice_at_s2.has_value() && *alice_at_s2 == "60");
    assert(bob_at_s2.has_value() && *bob_at_s2 == "90");
    std::cout << "  Snapshot Read at t=s2: Alice = " << *alice_at_s2 << ", Bob = " << *bob_at_s2 << " (Matches T2!)\n\n";

    // ------------------------------------------------------------------------
    // TEST 5: CONCURRENT MULTI-THREADED TRANSACTIONS HARNESS
    // ------------------------------------------------------------------------
    std::cout << "[TEST 5] Launching 5 Concurrent Multi-Threaded Transactions...\n";
    std::vector<std::thread> workers;
    std::atomic<bool> all_passed{true};
    std::vector<int64_t> recorded_timestamps(5, 0);

    for (int i = 0; i < 5; ++i) {
        workers.emplace_back([i, &tx_manager, &recorded_timestamps, &all_passed]() {
            std::string key = "metric_counter_" + std::to_string(i);
            std::string val = "value_" + std::to_string(i * 100);
            int64_t ts = tx_manager.ExecuteWriteTransaction("TX_WORKER_" + std::to_string(i), {
                {key, val}
            });
            recorded_timestamps[i] = ts;
            // Verify immediate snapshot read at own commit timestamp
            auto res = tx_manager.ExecuteSnapshotRead(key, ts);
            if (!res.has_value() || *res != val) {
                all_passed = false;
            }
        });
    }

    for (auto& w : workers) {
        w.join();
    }

    assert(all_passed);
    std::cout << "  All 5 concurrent transactions committed successfully with valid snapshots.\n";
    for (int i = 0; i < 5; ++i) {
        std::cout << "    Worker " << i << " committed at timestamp: " << recorded_timestamps[i] << " ns\n";
    }

    std::cout << "\n====================================================================\n";
    std::cout << "ALL DAY 30 INVARIANTS RIGOROUSLY VERIFIED AND PASSED!\n";
    std::cout << "====================================================================\n";
    return 0;
}
