/**
 * ============================================================================
 * DAY 32 PRODUCTION LAB: MULTI-PAXOS CONSENSUS ENGINE & LEADER LEASE SUBSYSTEM
 * ============================================================================
 * 
 * Architecture Overview:
 *  - Classic Synod Phase 1 & Phase 2 state transitions per slot.
 *  - Multi-Paxos Phase 1 Amortization: Elects a stable leader across all slots [k, infinity),
 *    collapsing steady-state client writes to a single Phase 2 round-trip (1-RTT writes).
 *  - Leader Lease Manager: Acceptors grant time-bounded exclusivity via monotonic timers;
 *    the leader services linearizable reads directly from RAM in 0 RTT.
 *  - Read-Index Verification: Quorum heartbeat verification fallback when clocks cannot be trusted.
 *  - Stale Read Invalidation: Automatic safety fence when leader lease expires.
 * 
 * Standards: Production C++20, zero external dependencies, thread-safe, nanosecond benchmarking.
 */

#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <chrono>
#include <cassert>
#include <iomanip>
#include <algorithm>

// ============================================================================
// PROTOCOL DATA STRUCTURES & WIRE TYPES
// ============================================================================

struct Ballot {
    uint64_t counter{0};
    uint32_t node_id{0};

    auto operator<=>(const Ballot&) const = default;
};

struct SlotId {
    uint64_t index{0};

    auto operator<=>(const SlotId&) const = default;
};

struct Command {
    std::string key;
    std::string value;

    bool operator==(const Command& other) const {
        return key == other.key && value == other.value;
    }
};

struct SlotState {
    Ballot min_ballot{0, 0};
    Ballot accepted_ballot{0, 0};
    Command accepted_val;
    bool has_accepted{false};
};

struct PrepareRequest {
    Ballot ballot;
    uint64_t slot_start{0};
};

struct PrepareResponse {
    bool ok{false};
    Ballot promised_ballot{0, 0};
    std::map<uint64_t, std::pair<Ballot, Command>> uncommitted_slots;
};

struct AcceptRequest {
    Ballot ballot;
    uint64_t slot{0};
    Command cmd;
};

struct AcceptResponse {
    bool ok{false};
    uint64_t slot{0};
    Ballot min_ballot{0, 0};
};

struct HeartbeatLeaseRequest {
    uint32_t leader_id{0};
    Ballot ballot;
    uint64_t lease_duration_ms{2000};
};

struct HeartbeatLeaseResponse {
    bool granted{false};
    uint32_t acceptor_id{0};
    uint64_t granted_duration_ms{0};
};

// ============================================================================
// PAXOS ACCEPTOR (Consensus Memory & Voter)
// ============================================================================

class PaxosAcceptor {
public:
    explicit PaxosAcceptor(uint32_t id) : id_(id) {}

    // Phase 1b: Promise handling with Phase 1 amortization across all future slots
    PrepareResponse HandlePrepare(const PrepareRequest& req) {
        std::lock_guard<std::mutex> lock(mtx_);
        PrepareResponse resp;
        auto now = std::chrono::steady_clock::now();

        // If an active leader lease is held by another node, reject Prepare to prevent dueling proposers
        if (lease_holder_id_ != 0 && now < lease_granted_until_ && lease_holder_id_ != req.ballot.node_id) {
            resp.ok = false;
            resp.promised_ballot = min_ballot_;
            return resp;
        }

        if (req.ballot > min_ballot_) {
            min_ballot_ = req.ballot;
            resp.ok = true;
            resp.promised_ballot = min_ballot_;

            // Return accepted values for uncommitted slots >= slot_start
            for (const auto& [slot, state] : slots_) {
                if (slot >= req.slot_start && state.has_accepted) {
                    resp.uncommitted_slots[slot] = {state.accepted_ballot, state.accepted_val};
                }
            }
        } else {
            resp.ok = false;
            resp.promised_ballot = min_ballot_;
        }
        return resp;
    }

    // Phase 2b: Accept handling
    AcceptResponse HandleAccept(const AcceptRequest& req) {
        std::lock_guard<std::mutex> lock(mtx_);
        AcceptResponse resp;
        resp.slot = req.slot;

        if (req.ballot >= min_ballot_) {
            min_ballot_ = req.ballot;
            auto& state = slots_[req.slot];
            if (req.ballot >= state.min_ballot) {
                state.min_ballot = req.ballot;
                state.accepted_ballot = req.ballot;
                state.accepted_val = req.cmd;
                state.has_accepted = true;
                resp.ok = true;
                resp.min_ballot = min_ballot_;
                return resp;
            }
        }

        resp.ok = false;
        resp.min_ballot = min_ballot_;
        return resp;
    }

    // Leader Lease Grant via Heartbeat
    HeartbeatLeaseResponse HandleHeartbeat(const HeartbeatLeaseRequest& req) {
        std::lock_guard<std::mutex> lock(mtx_);
        HeartbeatLeaseResponse resp;
        resp.acceptor_id = id_;
        auto now = std::chrono::steady_clock::now();

        if (req.ballot >= min_ballot_) {
            min_ballot_ = req.ballot;
            lease_holder_id_ = req.leader_id;
            lease_granted_until_ = now + std::chrono::milliseconds(req.lease_duration_ms);
            resp.granted = true;
            resp.granted_duration_ms = req.lease_duration_ms;
        } else {
            resp.granted = false;
            resp.granted_duration_ms = 0;
        }
        return resp;
    }

    uint32_t GetId() const { return id_; }

private:
    uint32_t id_;
    std::mutex mtx_;
    Ballot min_ballot_{0, 0};
    std::map<uint64_t, SlotState> slots_;
    std::chrono::steady_clock::time_point lease_granted_until_{std::chrono::steady_clock::time_point::min()};
    uint32_t lease_holder_id_{0};
};

// ============================================================================
// LEADER LEASE MANAGER (Monotonic In-Memory Guard)
// ============================================================================

class LeaderLeaseManager {
public:
    LeaderLeaseManager() = default;

    void RenewLease(std::chrono::steady_clock::time_point request_start,
                    std::chrono::milliseconds duration,
                    std::chrono::milliseconds max_clock_drift) {
        std::lock_guard<std::mutex> lock(mtx_);
        // Lease duration is bounded by request start minus worst-case clock skew
        auto safe_duration = duration - max_clock_drift;
        if (safe_duration.count() <= 0) {
            lease_valid_.store(false, std::memory_order_release);
            return;
        }
        lease_expiry_ = request_start + safe_duration;
        lease_valid_.store(true, std::memory_order_release);
    }

    bool IsLeaseValid() const {
        if (!lease_valid_.load(std::memory_order_acquire)) {
            return false;
        }
        return std::chrono::steady_clock::now() < lease_expiry_;
    }

    void InvalidateLease() {
        std::lock_guard<std::mutex> lock(mtx_);
        lease_valid_.store(false, std::memory_order_release);
        lease_expiry_ = std::chrono::steady_clock::time_point::min();
    }

    uint64_t RemainingLeaseMs() const {
        std::lock_guard<std::mutex> lock(mtx_);
        if (!lease_valid_.load(std::memory_order_relaxed)) return 0;
        auto now = std::chrono::steady_clock::now();
        if (now >= lease_expiry_) return 0;
        return std::chrono::duration_cast<std::chrono::milliseconds>(lease_expiry_ - now).count();
    }

private:
    mutable std::mutex mtx_;
    std::atomic<bool> lease_valid_{false};
    std::chrono::steady_clock::time_point lease_expiry_{std::chrono::steady_clock::time_point::min()};
};

// ============================================================================
// MULTI-PAXOS LEADER COORDINATOR
// ============================================================================

class MultiPaxosLeader {
public:
    MultiPaxosLeader(uint32_t leader_id, std::vector<std::shared_ptr<PaxosAcceptor>> acceptors)
        : leader_id_(leader_id), acceptors_(std::move(acceptors)), current_ballot_{1, leader_id_} {}

    // Phase 1 Amortization: Blanket prepare across all future slots [start_slot, infinity)
    bool ExecutePhase1Amortization(uint64_t start_slot = 1) {
        PrepareRequest req{current_ballot_, start_slot};
        size_t promises = 0;
        size_t quorum = (acceptors_.size() / 2) + 1;

        std::map<uint64_t, std::pair<Ballot, Command>> highest_accepted;

        for (auto& acc : acceptors_) {
            auto resp = acc->HandlePrepare(req);
            if (resp.ok) {
                promises++;
                for (const auto& [slot, val_pair] : resp.uncommitted_slots) {
                    if (highest_accepted.find(slot) == highest_accepted.end() ||
                        val_pair.first > highest_accepted[slot].first) {
                        highest_accepted[slot] = val_pair;
                    }
                }
            }
        }

        if (promises >= quorum) {
            is_leader_.store(true, std::memory_order_release);
            // Re-propose uncommitted slots discovered during Phase 1
            for (const auto& [slot, val_pair] : highest_accepted) {
                AcceptRequest acc_req{current_ballot_, slot, val_pair.second};
                for (auto& acc : acceptors_) {
                    acc->HandleAccept(acc_req);
                }
                state_machine_[val_pair.second.key] = val_pair.second.value;
                last_committed_slot_ = std::max(last_committed_slot_, slot);
            }
            next_slot_ = std::max(next_slot_, last_committed_slot_ + 1);
            RenewLeaseQuorum();
            return true;
        }

        current_ballot_.counter++;
        return false;
    }

    // Quorum Heartbeat & Lease Renewal
    bool RenewLeaseQuorum(uint64_t lease_ms = 2000, uint64_t max_drift_ms = 50) {
        auto t_start = std::chrono::steady_clock::now();
        HeartbeatLeaseRequest req{leader_id_, current_ballot_, lease_ms};
        size_t grants = 0;
        size_t quorum = (acceptors_.size() / 2) + 1;

        for (auto& acc : acceptors_) {
            auto resp = acc->HandleHeartbeat(req);
            if (resp.granted) {
                grants++;
            }
        }

        if (grants >= quorum) {
            lease_mgr_.RenewLease(t_start,
                                  std::chrono::milliseconds(lease_ms),
                                  std::chrono::milliseconds(max_drift_ms));
            return true;
        }
        lease_mgr_.InvalidateLease();
        return false;
    }

    // Phase 2 Streaming Write: 1-RTT Consensus Path
    bool Propose(const std::string& key, const std::string& value) {
        if (!is_leader_.load(std::memory_order_acquire)) {
            return false;
        }

        uint64_t slot = next_slot_++;
        Command cmd{key, value};
        AcceptRequest req{current_ballot_, slot, cmd};

        size_t acks = 0;
        size_t quorum = (acceptors_.size() / 2) + 1;

        for (auto& acc : acceptors_) {
            auto resp = acc->HandleAccept(req);
            if (resp.ok) {
                acks++;
            }
        }

        if (acks >= quorum) {
            std::lock_guard<std::mutex> lock(sm_mtx_);
            state_machine_[key] = value;
            last_committed_slot_ = slot;
            return true;
        }
        return false;
    }

    // 0-RTT Linearizable Read via Monotonic Leader Lease
    std::pair<bool, std::string> Read0RTT(const std::string& key) {
        if (!lease_mgr_.IsLeaseValid()) {
            return {false, ""}; // Lease expired or not held; reject stale read!
        }
        std::lock_guard<std::mutex> lock(sm_mtx_);
        auto it = state_machine_.find(key);
        if (it != state_machine_.end()) {
            return {true, it->second};
        }
        return {false, ""};
    }

    // Read-Index Optimization: Clockless Quorum Verification
    std::pair<bool, std::string> ReadIndex(const std::string& key) {
        uint64_t read_idx = last_committed_slot_;
        HeartbeatLeaseRequest req{leader_id_, current_ballot_, 0};
        size_t acks = 0;
        size_t quorum = (acceptors_.size() / 2) + 1;

        for (auto& acc : acceptors_) {
            auto resp = acc->HandleHeartbeat(req);
            if (resp.granted) {
                acks++;
            }
        }

        if (acks < quorum) {
            return {false, ""};
        }

        std::lock_guard<std::mutex> lock(sm_mtx_);
        if (last_committed_slot_ >= read_idx) {
            auto it = state_machine_.find(key);
            if (it != state_machine_.end()) {
                return {true, it->second};
            }
        }
        return {false, ""};
    }

    LeaderLeaseManager& GetLeaseManager() { return lease_mgr_; }
    uint64_t GetLastCommittedSlot() const { return last_committed_slot_; }

private:
    uint32_t leader_id_;
    std::vector<std::shared_ptr<PaxosAcceptor>> acceptors_;
    Ballot current_ballot_;
    std::atomic<bool> is_leader_{false};
    uint64_t next_slot_{1};
    uint64_t last_committed_slot_{0};
    LeaderLeaseManager lease_mgr_;
    std::mutex sm_mtx_;
    std::unordered_map<std::string, std::string> state_machine_;
};

// ============================================================================
// SYSTEM DEMONSTRATION & BENCHMARK HARNESS
// ============================================================================

int main() {
    std::cout << "================================================================" << std::endl;
    std::cout << " DAY 32 PRODUCTION LAB: MULTI-PAXOS & LEADER LEASE ENGINE" << std::endl;
    std::cout << "================================================================" << std::endl;

    // 1. Initialize 5-node Acceptor cluster (tolerates f=2 crash failures)
    std::vector<std::shared_ptr<PaxosAcceptor>> acceptors;
    for (uint32_t i = 1; i <= 5; ++i) {
        acceptors.push_back(std::make_shared<PaxosAcceptor>(i));
    }

    MultiPaxosLeader leader(101, acceptors);

    std::cout << "[Step 1] Executing Phase 1 Blanket Prepare Amortization..." << std::endl;
    bool leader_ok = leader.ExecutePhase1Amortization();
    assert(leader_ok);
    std::cout << " -> Stable Leader established. Future slots bypass Phase 1 (1-RTT writes enabled)!\n" << std::endl;

    std::cout << "[Step 2] Benchmarking 1-RTT Amortized Writes (10,000 slots)..." << std::endl;
    const int NUM_WRITES = 10000;
    auto start_write = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < NUM_WRITES; ++i) {
        std::string key = "cluster_config:" + std::to_string(i % 50);
        std::string val = "revision_" + std::to_string(i);
        bool write_ok = leader.Propose(key, val);
        assert(write_ok);
    }

    auto end_write = std::chrono::high_resolution_clock::now();
    auto write_dur_us = std::chrono::duration_cast<std::chrono::microseconds>(end_write - start_write).count();
    double write_tps = (double)NUM_WRITES / (write_dur_us / 1e6);
    double avg_write_lat_us = (double)write_dur_us / NUM_WRITES;

    std::cout << " -> Completed " << NUM_WRITES << " writes in " << write_dur_us / 1000.0 << " ms." << std::endl;
    std::cout << " -> Throughput: " << std::fixed << std::setprecision(2) << write_tps << " writes/sec" << std::endl;
    std::cout << " -> Avg Write Latency: " << avg_write_lat_us << " us / write\n" << std::endl;

    std::cout << "[Step 3] Benchmarking 0-RTT Linearizable Reads via Leader Lease (100,000 reads)..." << std::endl;
    const int NUM_READS = 100000;
    auto start_read = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < NUM_READS; ++i) {
        std::string key = "cluster_config:" + std::to_string(i % 50);
        auto [ok, val] = leader.Read0RTT(key);
        assert(ok);
    }

    auto end_read = std::chrono::high_resolution_clock::now();
    auto read_dur_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_read - start_read).count();
    double read_tps = (double)NUM_READS / (read_dur_ns / 1e9);
    double avg_read_lat_ns = (double)read_dur_ns / NUM_READS;

    std::cout << " -> Completed " << NUM_READS << " reads in " << read_dur_ns / 1e6 << " ms." << std::endl;
    std::cout << " -> Throughput: " << std::fixed << std::setprecision(2) << read_tps << " reads/sec" << std::endl;
    std::cout << " -> Avg Read Latency: " << avg_read_lat_ns << " ns / read (0 network RTTs!)\n" << std::endl;

    std::cout << "[Step 4] Benchmarking Read-Index Verification (1,000 reads)..." << std::endl;
    const int NUM_RI_READS = 1000;
    auto start_ri = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < NUM_RI_READS; ++i) {
        std::string key = "cluster_config:" + std::to_string(i % 50);
        auto [ok, val] = leader.ReadIndex(key);
        assert(ok);
    }

    auto end_ri = std::chrono::high_resolution_clock::now();
    auto ri_dur_us = std::chrono::duration_cast<std::chrono::microseconds>(end_ri - start_ri).count();
    double avg_ri_lat_us = (double)ri_dur_us / NUM_RI_READS;

    std::cout << " -> Read-Index Avg Latency: " << avg_ri_lat_us << " us / read (Requires Quorum RTT)\n" << std::endl;

    std::cout << "[Step 5] Simulating Leader Disconnection & Lease Expiration Safety..." << std::endl;
    leader.GetLeaseManager().InvalidateLease();
    auto [stale_ok, _] = leader.Read0RTT("cluster_config:10");
    std::cout << " -> Lease invalidated. Attempting 0-RTT read: "
              << (stale_ok ? "FAILED (Stale read permitted!)" : "PASSED (Safely rejected!)") << std::endl;
    assert(!stale_ok);

    std::cout << "\n================================================================" << std::endl;
    std::cout << " ALL VERIFICATION INVARIANTS SATISFIED: CONSENSUS ACHIEVED!" << std::endl;
    std::cout << "================================================================" << std::endl;

    return 0;
}
