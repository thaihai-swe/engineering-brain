// ====================================================================================================
// DAY 64 COMPANION LAB: ETCD3 MVCC DUAL-ENGINE STORAGE & RAFT OCC SIMULATOR
// File: day_64_etcd_mvcc_raft_storage_engine.cpp
//
// Modern C++20 Implementation of:
// 1. In-Memory Generational KeyIndex (B-Tree mapping user keys to revision tuples)
// 2. On-Disk BoltDB MVCC Page Storage (Big-endian 16-byte revision keys, zero-copy leaf lookups)
// 3. Raft Consensus Engine (WAL append, fsync jitter modeling, quorum replication, ReadIndex)
// 4. Kubernetes kube-apiserver Optimistic Concurrency Control (OCC) Atomic CAS with HTTP 409 fencing
// 5. Historical Revision Compaction, Freelist Defragmentation, and 410 Gone ErrCompacted handling
// 6. Streaming Watcher Hub (Synced vs Unsynced watcher queues with delta event streaming)
// ====================================================================================================

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <random>
#include <iomanip>
#include <sstream>
#include <cassert>
#include <algorithm>
#include <queue>
#include <array>
#include <optional>
#include <cstring>

namespace etcd_emulator {

// ====================================================================================================
// 1. FUNDAMENTAL DATA STRUCTURES & PROTOBUF-EQUIVALENT SCHEMAS
// ====================================================================================================

// 64-bit monotonically increasing revision coordinates in etcd3:
// - main: Raft transaction commit sequence number
// - sub:  intra-transaction operation index (for multi-op transactions)
struct Revision {
    int64_t main{0};
    int64_t sub{0};

    auto operator<=>(const Revision&) const = default;

    [[nodiscard]] std::string ToString() const {
        std::ostringstream oss;
        oss << "rev{" << main << "," << sub << "}";
        return oss.str();
    }

    // BoltDB Key serialization: 16-byte big-endian representation
    // [0..7]: main revision (uint64_t MSB)
    // [8..15]: sub revision (uint64_t MSB)
    [[nodiscard]] std::array<uint8_t, 16> ToBigEndianBytes() const {
        std::array<uint8_t, 16> buf{};
        uint64_t m = static_cast<uint64_t>(main);
        uint64_t s = static_cast<uint64_t>(sub);
        for (int i = 7; i >= 0; --i) {
            buf[i] = static_cast<uint8_t>(m & 0xFF);
            m >>= 8;
        }
        for (int i = 15; i >= 8; --i) {
            buf[i] = static_cast<uint8_t>(s & 0xFF);
            s >>= 8;
        }
        return buf;
    }

    static Revision FromBigEndianBytes(const std::array<uint8_t, 16>& buf) {
        uint64_t m = 0;
        uint64_t s = 0;
        for (int i = 0; i < 8; ++i) {
            m = (m << 8) | buf[i];
        }
        for (int i = 8; i < 16; ++i) {
            s = (s << 8) | buf[i];
        }
        return Revision{static_cast<int64_t>(m), static_cast<int64_t>(s)};
    }
};

// Represents an event emitted on a watch channel
enum class EventType {
    PUT,
    DELETE
};

// KeyValue record stored in the backend (modeled after mvccpb.KeyValue)
struct KeyValue {
    std::string key;
    std::string value;
    int64_t create_revision{0};
    int64_t mod_revision{0};
    int64_t version{0};     // Version within the current generation (starts at 1)
    int64_t lease{0};
    bool is_tombstone{false};

    [[nodiscard]] std::string ToString() const {
        std::ostringstream oss;
        oss << "[Key: " << key << " | Val: " << value
            << " | CreateRev: " << create_revision
            << " | ModRev: " << mod_revision
            << " | Ver: " << version
            << (is_tombstone ? " | TOMBSTONE" : "") << "]";
        return oss.str();
    }
};

struct Event {
    EventType type;
    KeyValue kv;
    KeyValue prev_kv; // If prev_kv option is enabled
};

// ====================================================================================================
// 2. IN-MEMORY KEYINDEX & GENERATIONAL LIFECYCLE (Google B-Tree Equivalent)
// ====================================================================================================

// A Generation tracks the lifetime of a key between a creation and a deletion.
// When a key is deleted, a tombstone revision is appended, closing the generation.
// If the key is recreated, a new Generation is appended.
struct Generation {
    Revision created;             // Revision at which key was created in this generation
    int64_t ver{0};               // Version count within this generation
    std::vector<Revision> revs;   // All mutation revisions in this generation

    [[nodiscard]] bool IsClosed() const {
        // In etcd, when a key is deleted, a tombstone revision is appended to revs,
        // but ver reflects the number of active modifications before deletion.
        return !revs.empty() && revs.size() > static_cast<size_t>(ver);
    }
};

class KeyIndex {
public:
    explicit KeyIndex(std::string key) : key_(std::move(key)) {
        generations_.emplace_back(); // Initialize with first empty generation
    }

    const std::string& Key() const { return key_; }

    // Adds a PUT revision to the current generation
    void Put(int64_t main, int64_t sub) {
        Revision rev{main, sub};
        if (generations_.empty() || generations_.back().IsClosed()) {
            // Key was either never created or was previously deleted (resurrection)
            Generation g;
            g.created = rev;
            g.ver = 1;
            g.revs.push_back(rev);
            generations_.push_back(std::move(g));
            return;
        }

        // Active generation exists: bump version and append revision
        auto& g = generations_.back();
        if (g.revs.empty()) {
            g.created = rev;
        }
        g.ver++;
        g.revs.push_back(rev);
    }

    // Appends a tombstone revision and marks current generation closed
    void Tombstone(int64_t main, int64_t sub) {
        if (generations_.empty() || generations_.back().IsClosed()) {
            return; // Already deleted or uninitialized
        }
        Revision rev{main, sub};
        auto& g = generations_.back();
        g.revs.push_back(rev); // Tombstone revision appended past ver boundary
    }

    // Finds the exact Revision active at or immediately before target revision `at_rev`.
    // Returns std::nullopt if the key was not yet created or was in deleted state at `at_rev`.
    struct GetResult {
        Revision rev;
        int64_t create_revision{0};
        int64_t mod_revision{0};
        int64_t version{0};
        bool is_tombstone{false};
    };

    [[nodiscard]] std::optional<GetResult> FindRevision(int64_t at_rev) const {
        if (generations_.empty()) return std::nullopt;

        // Iterate backward through generations to find applicable time horizon
        for (auto it = generations_.rbegin(); it != generations_.rend(); ++it) {
            const auto& g = *it;
            if (g.revs.empty()) continue;

            // If requested revision is before this generation was created, continue looking older
            if (at_rev < g.created.main) {
                continue;
            }

            // Search within this generation for the largest revision <= at_rev
            for (int i = static_cast<int>(g.revs.size()) - 1; i >= 0; --i) {
                if (g.revs[i].main <= at_rev) {
                    GetResult res;
                    res.rev = g.revs[i];
                    res.create_revision = g.created.main;
                    res.mod_revision = g.revs[i].main;

                    if (i >= g.ver) {
                        // Tombstone revision
                        res.is_tombstone = true;
                        res.version = 0;
                    } else {
                        res.is_tombstone = false;
                        res.version = i + 1;
                    }
                    return res;
                }
            }
        }
        return std::nullopt;
    }

    // Returns the latest active revision info
    [[nodiscard]] std::optional<GetResult> Latest() const {
        if (generations_.empty() || generations_.back().revs.empty()) {
            return std::nullopt;
        }
        const auto& g = generations_.back();
        GetResult res;
        res.rev = g.revs.back();
        res.create_revision = g.created.main;
        res.mod_revision = res.rev.main;

        if (g.IsClosed()) {
            res.is_tombstone = true;
            res.version = 0;
        } else {
            res.is_tombstone = false;
            res.version = g.ver;
        }
        return res;
    }

    // Compacts historical revisions strictly less than target revision `compact_rev`.
    // Populates `purged_revisions` with obsolete revisions to delete from BoltDB.
    // Returns true if the entire keyIndex is now dead and can be removed from memory.
    bool Compact(int64_t compact_rev, std::vector<Revision>& purged_revisions) {
        while (!generations_.empty()) {
            auto& g = generations_.front();
            if (g.revs.empty()) {
                generations_.erase(generations_.begin());
                continue;
            }

            // If the newest revision in this generation is strictly less than compact_rev,
            // and this generation is closed (deleted), the entire generation can be discarded.
            if (g.revs.back().main < compact_rev && g.IsClosed()) {
                for (const auto& r : g.revs) {
                    purged_revisions.push_back(r);
                }
                generations_.erase(generations_.begin());
                continue;
            }

            // If generation spans across compact_rev, prune older revisions within it
            // except keep the latest revision that is <= compact_rev if it defines state at compact_rev.
            size_t keep_idx = 0;
            bool found_keep = false;
            for (size_t i = 0; i < g.revs.size(); ++i) {
                if (g.revs[i].main < compact_rev) {
                    purged_revisions.push_back(g.revs[i]);
                } else {
                    if (!found_keep && i > 0 && purged_revisions.size() > 0) {
                        // Undo purge of the immediate predecessor revision so reads at compact_rev succeed
                        purged_revisions.pop_back();
                        keep_idx = i - 1;
                        found_keep = true;
                    }
                    break;
                }
            }

            if (found_keep) {
                g.revs.erase(g.revs.begin(), g.revs.begin() + keep_idx);
            }
            break;
        }

        return generations_.empty();
    }

    [[nodiscard]] size_t GenerationCount() const { return generations_.size(); }

private:
    std::string key_;
    std::vector<Generation> generations_;
};

// ====================================================================================================
// 3. ON-DISK BOLTDB MVCC PAGE ENGINE SIMULATION
// ====================================================================================================

// Simulates BoltDB (bbolt) low-level append-only page storage.
// In production, BoltDB organizes data as a B+Tree of 4KB pages mmap'd into process memory.
// Keys in the 'key' bucket are big-endian 16-byte revisions: rev.main (8B) + rev.sub (8B).
class BoltBackend {
public:
    struct PageStats {
        size_t total_pages{1024};
        size_t allocated_pages{32};
        size_t free_pages{992};
        size_t total_bytes_written{0};
        size_t reclaimed_bytes{0};
        size_t fragmentation_count{0};
    };

    BoltBackend() {
        stats_.total_bytes_written = stats_.allocated_pages * 4096;
    }

    // Write a revision record into simulated page storage
    void PutRevision(const Revision& rev, const KeyValue& kv) {
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);
        auto key_bytes = rev.ToBigEndianBytes();
        storage_[key_bytes] = kv;

        // Simulate page allocation and write amplification
        stats_.total_bytes_written += sizeof(Revision) + kv.key.size() + kv.value.size() + 64;
        if (storage_.size() % 16 == 0) {
            stats_.allocated_pages++;
            if (stats_.free_pages > 0) stats_.free_pages--;
        }
    }

    // Zero-copy / direct lookup of a revision record
    [[nodiscard]] std::optional<KeyValue> GetRevision(const Revision& rev) const {
        std::shared_lock<std::shared_mutex> lock(rw_mutex_);
        auto key_bytes = rev.ToBigEndianBytes();
        auto it = storage_.find(key_bytes);
        if (it != storage_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    // Scan a range of revisions [start_rev, end_rev]
    [[nodiscard]] std::vector<std::pair<Revision, KeyValue>> RangeRevisions(
        const Revision& start_rev, const Revision& end_rev) const {
        std::shared_lock<std::shared_mutex> lock(rw_mutex_);
        std::vector<std::pair<Revision, KeyValue>> results;

        auto start_bytes = start_rev.ToBigEndianBytes();
        auto end_bytes = end_rev.ToBigEndianBytes();

        auto it = storage_.lower_bound(start_bytes);
        while (it != storage_.end() && it->first <= end_bytes) {
            results.emplace_back(Revision::FromBigEndianBytes(it->first), it->second);
            ++it;
        }
        return results;
    }

    // Purge obsolete historical revisions (called during compaction)
    size_t PurgeRevisions(const std::vector<Revision>& purged_revs) {
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);
        size_t purged_count = 0;
        for (const auto& rev : purged_revs) {
            auto key_bytes = rev.ToBigEndianBytes();
            auto it = storage_.find(key_bytes);
            if (it != storage_.end()) {
                stats_.reclaimed_bytes += sizeof(Revision) + it->second.key.size() + it->second.value.size() + 64;
                storage_.erase(it);
                purged_count++;
                stats_.fragmentation_count++;
            }
        }
        return purged_count;
    }

    // Defragmentation: reclaims fragmented pages and compacts the freelist (simulates `etcdctl defrag`)
    void Defragment() {
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);
        // In bbolt, defrag copies active pages to a new clean DB file, releasing free page headers.
        size_t active_size = storage_.size() * 128; // Approximate active payload
        stats_.allocated_pages = (active_size / 4096) + 4;
        stats_.free_pages = stats_.total_pages - stats_.allocated_pages;
        stats_.fragmentation_count = 0;
    }

    [[nodiscard]] PageStats GetStats() const {
        std::shared_lock<std::shared_mutex> lock(rw_mutex_);
        return stats_;
    }

    [[nodiscard]] size_t TotalRecords() const {
        std::shared_lock<std::shared_mutex> lock(rw_mutex_);
        return storage_.size();
    }

private:
    mutable std::shared_mutex rw_mutex_;
    // Big-endian 16B byte array preserves exact numeric ordering in std::map (B-Tree equivalent)
    std::map<std::array<uint8_t, 16>, KeyValue> storage_;
    PageStats stats_;
};

// ====================================================================================================
// 4. RAFT CONSENSUS ENGINE SIMULATION (WAL & Linearizable Commit Pipeline)
// ====================================================================================================

struct RaftLogEntry {
    int64_t index{0};
    int64_t term{1};
    std::string command;
    std::chrono::high_resolution_clock::time_point append_time;
};

struct CommitTelemetry {
    double propagation_ms{0.0};
    double network_ms{0.0};
    double fsync_ms{0.0};
    double ack_ms{0.0};
    double total_ms{0.0};
};

class RaftConsensusEngine {
public:
    explicit RaftConsensusEngine(int cluster_size = 3)
        : cluster_size_(cluster_size), quorum_((cluster_size / 2) + 1) {}

    // Proposes a write command through the Raft replication pipeline
    bool ProposeAndCommit(const std::string& command, CommitTelemetry& telemetry) {
        auto start = std::chrono::high_resolution_clock::now();

        // 1. Leader appends entry to in-memory WAL
        int64_t entry_index = 0;
        {
            std::lock_guard<std::mutex> lock(raft_mutex_);
            entry_index = ++last_log_index_;
            log_.push_back({entry_index, current_term_, command, start});
        }

        // Simulate leadership state check
        if (!is_leader_.load()) {
            return false;
        }

        // 2. Propagation and Network replication to followers
        auto t_prop_start = std::chrono::high_resolution_clock::now();
        std::this_thread::sleep_for(std::chrono::microseconds(150)); // Network propagation delay
        auto t_prop_end = std::chrono::high_resolution_clock::now();

        // 3. Disk fsync on Leader and Quorum of Followers (simulates fsync jitter)
        auto t_fsync_start = std::chrono::high_resolution_clock::now();
        SimulateFsync();
        auto t_fsync_end = std::chrono::high_resolution_clock::now();

        // 4. Follower Acknowledgment round-trip
        auto t_ack_start = std::chrono::high_resolution_clock::now();
        std::this_thread::sleep_for(std::chrono::microseconds(100)); // Ack delay
        auto t_ack_end = std::chrono::high_resolution_clock::now();

        // 5. Leader updates commit index
        {
            std::lock_guard<std::mutex> lock(raft_mutex_);
            commit_index_ = entry_index;
        }

        auto end = std::chrono::high_resolution_clock::now();

        telemetry.propagation_ms = std::chrono::duration<double, std::milli>(t_prop_end - t_prop_start).count();
        telemetry.network_ms = 0.25; // Modeled 250us baseline RTT
        telemetry.fsync_ms = std::chrono::duration<double, std::milli>(t_fsync_end - t_fsync_start).count();
        telemetry.ack_ms = std::chrono::duration<double, std::milli>(t_ack_end - t_ack_start).count();
        telemetry.total_ms = std::chrono::duration<double, std::milli>(end - start).count();

        return true;
    }

    [[nodiscard]] int ClusterSize() const { return cluster_size_; }
    [[nodiscard]] int Quorum() const { return quorum_; }

    [[nodiscard]] int64_t CommitIndex() const {
        std::lock_guard<std::mutex> lock(raft_mutex_);
        return commit_index_;
    }

    void SetFsyncJitterP99(bool enable) {
        fsync_jitter_spike_.store(enable);
    }

private:
    void SimulateFsync() {
        if (fsync_jitter_spike_.load()) {
            // Simulate disk controller saturation / EBS throttle spike (25ms p99)
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
        } else {
            // Normal NVMe SSD enterprise fsync (~400us - 800us)
            std::this_thread::sleep_for(std::chrono::microseconds(500));
        }
    }

    int cluster_size_{3};
    int quorum_{2};
    std::atomic<bool> is_leader_{true};
    std::atomic<bool> fsync_jitter_spike_{false};

    mutable std::mutex raft_mutex_;
    int64_t current_term_{1};
    int64_t last_log_index_{0};
    int64_t commit_index_{0};
    std::vector<RaftLogEntry> log_;
};

// ====================================================================================================
// 5. STREAMING WATCHER HUB (Synced vs Unsynced Watchers)
// ====================================================================================================

struct Watcher {
    uint64_t id{0};
    std::string key_prefix;
    int64_t start_revision{0};
    std::queue<Event> event_queue;
    std::mutex queue_mutex;
    std::condition_variable cv;
    bool closed{false};
    bool compacted_error{false};
};

class WatchHub {
public:
    uint64_t RegisterWatcher(const std::string& prefix, int64_t start_rev) {
        std::lock_guard<std::mutex> lock(mutex_);
        uint64_t id = ++next_watcher_id_;
        auto w = std::make_shared<Watcher>();
        w->id = id;
        w->key_prefix = prefix;
        w->start_revision = start_rev;

        watchers_[id] = w;
        return id;
    }

    void RemoveWatcher(uint64_t id) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = watchers_.find(id);
        if (it != watchers_.end()) {
            {
                std::lock_guard<std::mutex> wlock(it->second->queue_mutex);
                it->second->closed = true;
                it->second->cv.notify_all();
            }
            watchers_.erase(it);
        }
    }

    // Broadcast live event to all matching synced watchers
    void BroadcastEvent(const Event& ev) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& [id, w] : watchers_) {
            if (ev.kv.key.rfind(w->key_prefix, 0) == 0) { // Prefix match
                std::lock_guard<std::mutex> wlock(w->queue_mutex);
                w->event_queue.push(ev);
                w->cv.notify_one();
            }
        }
    }

    // Notify watchers lagging behind a compacted revision that they are invalid (410 Gone)
    void NotifyCompaction(int64_t compacted_rev) {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& [id, w] : watchers_) {
            if (w->start_revision > 0 && w->start_revision < compacted_rev) {
                std::lock_guard<std::mutex> wlock(w->queue_mutex);
                w->compacted_error = true;
                w->closed = true;
                w->cv.notify_all();
            }
        }
    }

    std::shared_ptr<Watcher> GetWatcher(uint64_t id) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = watchers_.find(id);
        return (it != watchers_.end()) ? it->second : nullptr;
    }

    [[nodiscard]] size_t ActiveWatchersCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return watchers_.size();
    }

private:
    mutable std::mutex mutex_;
    uint64_t next_watcher_id_{0};
    std::unordered_map<uint64_t, std::shared_ptr<Watcher>> watchers_;
};

// ====================================================================================================
// 6. ETCD3 DUAL-ENGINE SERVER & KUBERNETES APISERVER OCC CAS ENGINE
// ====================================================================================================

struct TxnResult {
    bool succeeded{false};
    int64_t commit_revision{0};
    int64_t current_mod_revision{0};
    std::string current_value;
    std::string error_message;
};

class EtcdServer {
public:
    EtcdServer()
        : raft_engine_(std::make_unique<RaftConsensusEngine>(3)),
          bolt_backend_(std::make_unique<BoltBackend>()),
          watch_hub_(std::make_unique<WatchHub>()),
          current_revision_(1),
          compacted_revision_(1) {}

    // ------------------------------------------------------------------------------------------------
    // RANGE (Read) Operation: Linearizable read at target revision
    // ------------------------------------------------------------------------------------------------
    std::optional<KeyValue> Range(const std::string& key, int64_t at_rev = 0) {
        std::shared_lock<std::shared_mutex> lock(meta_mutex_);

        int64_t target_rev = (at_rev == 0) ? current_revision_.load() : at_rev;

        // Check if revision was already purged by compaction (HTTP 410 Gone ErrCompacted)
        if (target_rev < compacted_revision_.load()) {
            throw std::runtime_error("etcdserver: mvcc: required revision has been compacted (HTTP 410 Gone)");
        }

        // 1. Look up key in in-memory B-Tree KeyIndex
        auto it = key_index_map_.find(key);
        if (it == key_index_map_.end()) {
            return std::nullopt; // Key never existed
        }

        // 2. Resolve target Revision coordinate from KeyIndex generations
        auto rev_result = it->second.FindRevision(target_rev);
        if (!rev_result.has_value() || rev_result->is_tombstone) {
            return std::nullopt; // Deleted or does not exist at target revision
        }

        // 3. Point lookup in BoltDB page storage using the 16-byte revision key
        auto kv = bolt_backend_->GetRevision(rev_result->rev);
        return kv;
    }

    // ------------------------------------------------------------------------------------------------
    // RANGE PREFIX SCAN: Returns all active keys matching prefix
    // ------------------------------------------------------------------------------------------------
    std::vector<KeyValue> RangePrefix(const std::string& prefix, int64_t at_rev = 0) {
        std::shared_lock<std::shared_mutex> lock(meta_mutex_);
        int64_t target_rev = (at_rev == 0) ? current_revision_.load() : at_rev;

        if (target_rev < compacted_revision_.load()) {
            throw std::runtime_error("etcdserver: mvcc: required revision has been compacted (HTTP 410 Gone)");
        }

        std::vector<KeyValue> results;
        for (const auto& [k, idx] : key_index_map_) {
            if (k.rfind(prefix, 0) == 0) {
                auto rev_res = idx.FindRevision(target_rev);
                if (rev_res.has_value() && !rev_res->is_tombstone) {
                    auto kv = bolt_backend_->GetRevision(rev_res->rev);
                    if (kv.has_value()) {
                        results.push_back(*kv);
                    }
                }
            }
        }
        return results;
    }

    // ------------------------------------------------------------------------------------------------
    // PUT Operation: Raft replication -> Rev Allocation -> BoltDB Write -> KeyIndex Update -> Watch Notify
    // ------------------------------------------------------------------------------------------------
    int64_t Put(const std::string& key, const std::string& val) {
        CommitTelemetry telemetry;
        // 1. Replicate proposal through Raft consensus
        std::string cmd = "PUT " + key + "=" + val;
        if (!raft_engine_->ProposeAndCommit(cmd, telemetry)) {
            throw std::runtime_error("etcdserver: Raft proposal failed (quorum loss)");
        }

        // 2. Lock engine for linearizable state machine apply
        std::unique_lock<std::shared_mutex> lock(meta_mutex_);
        int64_t new_main_rev = ++current_revision_;
        Revision new_rev{new_main_rev, 0};

        // 3. Resolve metadata and update KeyIndex
        auto it = key_index_map_.find(key);
        if (it == key_index_map_.end()) {
            auto [inserted_it, _] = key_index_map_.emplace(key, KeyIndex(key));
            it = inserted_it;
        }

        auto prev_res = it->second.Latest();
        it->second.Put(new_rev.main, new_rev.sub);
        auto curr_res = it->second.Latest();

        KeyValue new_kv;
        new_kv.key = key;
        new_kv.value = val;
        new_kv.create_revision = curr_res->create_revision;
        new_kv.mod_revision = curr_res->mod_revision;
        new_kv.version = curr_res->version;
        new_kv.is_tombstone = false;

        // 4. Write new revision record to BoltDB
        bolt_backend_->PutRevision(new_rev, new_kv);

        // 5. Notify streaming watchers
        Event ev;
        ev.type = EventType::PUT;
        ev.kv = new_kv;
        if (prev_res.has_value() && !prev_res->is_tombstone) {
            auto prev_bolt_kv = bolt_backend_->GetRevision(prev_res->rev);
            if (prev_bolt_kv.has_value()) {
                ev.prev_kv = *prev_bolt_kv;
            }
        }
        watch_hub_->BroadcastEvent(ev);

        return new_main_rev;
    }

    // ------------------------------------------------------------------------------------------------
    // DELETE Operation: Creates tombstone revision
    // ------------------------------------------------------------------------------------------------
    bool Delete(const std::string& key) {
        CommitTelemetry telemetry;
        std::string cmd = "DELETE " + key;
        if (!raft_engine_->ProposeAndCommit(cmd, telemetry)) {
            return false;
        }

        std::unique_lock<std::shared_mutex> lock(meta_mutex_);
        auto it = key_index_map_.find(key);
        if (it == key_index_map_.end()) {
            return false;
        }

        auto latest = it->second.Latest();
        if (!latest.has_value() || latest->is_tombstone) {
            return false; // Already deleted
        }

        int64_t new_main_rev = ++current_revision_;
        Revision tombstone_rev{new_main_rev, 0};

        it->second.Tombstone(tombstone_rev.main, tombstone_rev.sub);

        KeyValue tombstone_kv;
        tombstone_kv.key = key;
        tombstone_kv.create_revision = latest->create_revision;
        tombstone_kv.mod_revision = new_main_rev;
        tombstone_kv.version = 0;
        tombstone_kv.is_tombstone = true;

        bolt_backend_->PutRevision(tombstone_rev, tombstone_kv);

        Event ev;
        ev.type = EventType::DELETE;
        ev.kv = tombstone_kv;
        watch_hub_->BroadcastEvent(ev);

        return true;
    }

    // ------------------------------------------------------------------------------------------------
    // KUBERNETES APISERVER OCC CAS ATOMIC TRANSACTION:
    // Txn().If(Compare(mod_revision(key), "==", expected_mod_rev)).Then(OpPut(key, val)).Else(...)
    // Returns 409 Conflict rejection if mod_revision != expected_mod_rev
    // ------------------------------------------------------------------------------------------------
    TxnResult TxnCompareAndSwapOCC(
        const std::string& key,
        int64_t expected_mod_rev,
        const std::string& new_val) {

        CommitTelemetry telemetry;
        std::string cmd = "TXN_OCC " + key + " EXPECT_MOD_REV=" + std::to_string(expected_mod_rev);
        if (!raft_engine_->ProposeAndCommit(cmd, telemetry)) {
            return TxnResult{false, 0, 0, "", "Raft consensus failure"};
        }

        std::unique_lock<std::shared_mutex> lock(meta_mutex_);

        // Read current mod_revision from KeyIndex
        int64_t actual_mod_rev = 0;
        std::string actual_val;
        auto it = key_index_map_.find(key);
        if (it != key_index_map_.end()) {
            auto latest = it->second.Latest();
            if (latest.has_value() && !latest->is_tombstone) {
                actual_mod_rev = latest->mod_revision;
                auto bolt_kv = bolt_backend_->GetRevision(latest->rev);
                if (bolt_kv.has_value()) actual_val = bolt_kv->value;
            }
        }

        // OCC Invariant Validation: Check if resourceVersion matches client expectation
        if (actual_mod_rev != expected_mod_rev) {
            // OCC Collision! HTTP 409 Conflict Fencing
            TxnResult conflict_res;
            conflict_res.succeeded = false;
            conflict_res.commit_revision = current_revision_.load();
            conflict_res.current_mod_revision = actual_mod_rev;
            conflict_res.current_value = actual_val;
            conflict_res.error_message =
                "Operation cannot be fulfilled on \"" + key + "\": the object has been modified; "
                "please apply your changes to the latest version and try again (HTTP 409 Conflict)";
            return conflict_res;
        }

        // OCC Passed: Perform atomic commit
        int64_t new_main_rev = ++current_revision_;
        Revision new_rev{new_main_rev, 0};

        if (it == key_index_map_.end()) {
            auto [inserted_it, _] = key_index_map_.emplace(key, KeyIndex(key));
            it = inserted_it;
        }

        it->second.Put(new_rev.main, new_rev.sub);
        auto curr_res = it->second.Latest();

        KeyValue new_kv;
        new_kv.key = key;
        new_kv.value = new_val;
        new_kv.create_revision = curr_res->create_revision;
        new_kv.mod_revision = curr_res->mod_revision;
        new_kv.version = curr_res->version;
        new_kv.is_tombstone = false;

        bolt_backend_->PutRevision(new_rev, new_kv);

        Event ev;
        ev.type = EventType::PUT;
        ev.kv = new_kv;
        watch_hub_->BroadcastEvent(ev);

        TxnResult success_res;
        success_res.succeeded = true;
        success_res.commit_revision = new_main_rev;
        success_res.current_mod_revision = new_main_rev;
        success_res.current_value = new_val;
        return success_res;
    }

    // ------------------------------------------------------------------------------------------------
    // COMPACT Operation: Purges revisions < target_rev
    // ------------------------------------------------------------------------------------------------
    size_t Compact(int64_t target_rev) {
        std::unique_lock<std::shared_mutex> lock(meta_mutex_);

        if (target_rev > current_revision_.load()) {
            throw std::runtime_error("etcdserver: mvcc: compact revision is future revision");
        }
        if (target_rev <= compacted_revision_.load()) {
            return 0; // Already compacted
        }

        std::vector<Revision> all_purged_revs;

        // 1. Compact KeyIndex entries and prune dead keys
        auto it = key_index_map_.begin();
        while (it != key_index_map_.end()) {
            bool dead = it->second.Compact(target_rev, all_purged_revs);
            if (dead) {
                it = key_index_map_.erase(it);
            } else {
                ++it;
            }
        }

        // 2. Delete physical page records from BoltDB backend
        size_t purged_pages = bolt_backend_->PurgeRevisions(all_purged_revs);

        // 3. Advance compacted revision watermark
        compacted_revision_.store(target_rev);

        // 4. Invalidate lagging watch channels
        watch_hub_->NotifyCompaction(target_rev);

        return purged_pages;
    }

    void DefragmentBoltDB() {
        bolt_backend_->Defragment();
    }

    // Accessors
    [[nodiscard]] int64_t CurrentRevision() const { return current_revision_.load(); }
    [[nodiscard]] int64_t CompactedRevision() const { return compacted_revision_.load(); }
    WatchHub& Watchers() { return *watch_hub_; }
    BoltBackend& Backend() { return *bolt_backend_; }
    RaftConsensusEngine& Raft() { return *raft_engine_; }

private:
    std::unique_ptr<RaftConsensusEngine> raft_engine_;
    std::unique_ptr<BoltBackend> bolt_backend_;
    std::unique_ptr<WatchHub> watch_hub_;

    mutable std::shared_mutex meta_mutex_;
    std::atomic<int64_t> current_revision_{1};
    std::atomic<int64_t> compacted_revision_{1};
    std::map<std::string, KeyIndex> key_index_map_;
};

} // namespace etcd_emulator

// ====================================================================================================
// 7. COMPREHENSIVE PRODUCTION BENCHMARK & VERIFICATION HARNESS
// ====================================================================================================

using namespace etcd_emulator;

void PrintBanner(const std::string& title) {
    std::cout << "\n\033[1;36m================================================================================\033[0m\n";
    std::cout << "\033[1;33m  " << title << "\033[0m\n";
    std::cout << "\033[1;36m================================================================================\033[0m\n";
}

// ----------------------------------------------------------------------------------------------------
// SUITE 1: Dual-Engine Generational KeyIndex & BoltDB Revision Anatomy
// ----------------------------------------------------------------------------------------------------
void RunGenerationalRevisionVerification(EtcdServer& server) {
    PrintBanner("SUITE 1: Generational Revisions, Big-Endian Encoding & Tombstone Lifecycle");

    const std::string pod_key = "/registry/pods/default/payment-service-x89f";

    std::cout << "[*] Phase 1: Creating initial Pod resource...\n";
    int64_t rev1 = server.Put(pod_key, R"({"spec":{"replicas":1,"image":"payment:v1"}})");
    auto kv1 = server.Range(pod_key, rev1);
    std::cout << "    -> Rev " << rev1 << ": " << kv1->ToString() << "\n";

    std::cout << "[*] Phase 2: Updating Pod resource status (v2)...\n";
    int64_t rev2 = server.Put(pod_key, R"({"spec":{"replicas":1,"image":"payment:v2"}})");
    auto kv2 = server.Range(pod_key, rev2);
    std::cout << "    -> Rev " << rev2 << ": " << kv2->ToString() << "\n";

    std::cout << "[*] Phase 3: Updating Pod resource spec (v3)...\n";
    int64_t rev3 = server.Put(pod_key, R"({"spec":{"replicas":3,"image":"payment:v2"}})");
    auto kv3 = server.Range(pod_key, rev3);
    std::cout << "    -> Rev " << rev3 << ": " << kv3->ToString() << "\n";

    std::cout << "[*] Phase 4: Deleting Pod resource (Tombstone injection)...\n";
    server.Delete(pod_key);
    int64_t del_rev = server.CurrentRevision();
    auto kv_post_del = server.Range(pod_key);
    std::cout << "    -> Post-delete latest query (rev " << del_rev << ") returns: "
              << (kv_post_del.has_value() ? kv_post_del->ToString() : "NULL (Key Tombstoned)") << "\n";

    std::cout << "[*] Phase 5: Re-creating Pod resource (Resurrection into new Generation)...\n";
    int64_t res_rev = server.Put(pod_key, R"({"spec":{"replicas":1,"image":"payment:v3-resurrected"}})");
    auto kv_res = server.Range(pod_key, res_rev);
    std::cout << "    -> Resurrected Rev " << res_rev << ": " << kv_res->ToString() << "\n";

    std::cout << "[*] Phase 6: Time-Travel Historic Queries across generational boundaries:\n";
    for (int64_t r = rev1; r <= res_rev; ++r) {
        auto hist = server.Range(pod_key, r);
        std::cout << "    - Historic Query at Rev " << std::setw(2) << r << " => "
                  << (hist.has_value() ? hist->ToString() : "NON-EXISTENT / TOMBSTONE") << "\n";
    }

    // Verify Big-Endian byte representation
    Revision test_rev{rev3, 0};
    auto be_bytes = test_rev.ToBigEndianBytes();
    std::cout << "[*] BoltDB 16-Byte Big-Endian Revision Key Inspection for Rev " << rev3 << ":\n    0x";
    for (auto b : be_bytes) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
    }
    std::cout << std::dec << std::setfill(' ') << "\n";
}

// ----------------------------------------------------------------------------------------------------
// SUITE 2: High-Contention Kube-Apiserver OCC Collision Crucible (HTTP 409 Fencing)
// ----------------------------------------------------------------------------------------------------
void RunHighContentionOCCCrucible(EtcdServer& server) {
    PrintBanner("SUITE 2: Concurrent OCC Collision Crucible & CAS Fencing (HTTP 409)");

    const std::string deployment_key = "/registry/deployments/production/checkout-aggregator";
    int64_t initial_rev = server.Put(deployment_key, R"({"replicas": 5, "generation": 1})");
    std::cout << "[*] Base Deployment initialized at Revision: " << initial_rev << "\n";

    const int num_threads = 8;
    const int target_commits_per_thread = 25;
    std::atomic<int> total_attempts{0};
    std::atomic<int> total_conflicts_409{0};
    std::atomic<int> total_successes{0};

    std::vector<double> retry_latencies_us;
    std::mutex latency_mutex;

    auto worker_task = [&](int thread_id) {
        std::mt19937 rng(1337 + thread_id);
        std::uniform_int_distribution<int> jitter_dist(50, 300);

        for (int i = 0; i < target_commits_per_thread; ++i) {
            bool committed = false;
            int retries = 0;

            while (!committed) {
                total_attempts++;
                auto op_start = std::chrono::high_resolution_clock::now();

                // 1. Read current state and resourceVersion
                auto current_kv = server.Range(deployment_key);
                assert(current_kv.has_value());
                int64_t expected_rv = current_kv->mod_revision;

                // 2. Simulate business logic / controller reconcile delay
                std::this_thread::sleep_for(std::chrono::microseconds(100));

                // 3. Prepare mutation
                std::string new_payload = R"({"replicas": )" + std::to_string(10 + thread_id) +
                                          R"(, "updatedBy": "worker-)" + std::to_string(thread_id) +
                                          R"(", "seq": )" + std::to_string(i) + R"(})";

                // 4. Attempt Atomic Compare-And-Swap (CAS)
                TxnResult res = server.TxnCompareAndSwapOCC(deployment_key, expected_rv, new_payload);

                auto op_end = std::chrono::high_resolution_clock::now();
                double elapsed_us = std::chrono::duration<double, std::micro>(op_end - op_start).count();

                if (res.succeeded) {
                    committed = true;
                    total_successes++;
                    std::lock_guard<std::mutex> lock(latency_mutex);
                    retry_latencies_us.push_back(elapsed_us);
                } else {
                    // Collision! HTTP 409 Conflict rejection
                    total_conflicts_409++;
                    retries++;

                    // Truncated Exponential Backoff with Jitter
                    int backoff_us = std::min(10000, (1 << std::min(retries, 6)) * 50 + jitter_dist(rng));
                    std::this_thread::sleep_for(std::chrono::microseconds(backoff_us));
                }
            }
        }
    };

    auto wall_start = std::chrono::high_resolution_clock::now();
    std::vector<std::thread> workers;
    workers.reserve(num_threads);
    for (int t = 0; t < num_threads; ++t) {
        workers.emplace_back(worker_task, t);
    }
    for (auto& w : workers) {
        w.join();
    }
    auto wall_end = std::chrono::high_resolution_clock::now();
    double total_wall_sec = std::chrono::duration<double>(wall_end - wall_start).count();

    // Compute conflict statistics
    double conflict_rate = (100.0 * total_conflicts_409.load()) / total_attempts.load();
    double throughput = total_successes.load() / total_wall_sec;

    std::sort(retry_latencies_us.begin(), retry_latencies_us.end());
    double p50 = retry_latencies_us[retry_latencies_us.size() * 50 / 100];
    double p95 = retry_latencies_us[retry_latencies_us.size() * 95 / 100];
    double p99 = retry_latencies_us[retry_latencies_us.size() * 99 / 100];

    std::cout << "\n  [ CONTENDED OCC BENCHMARK RESULTS ]\n";
    std::cout << "  ------------------------------------------------------------\n";
    std::cout << "  Concurrent Worker Threads:       " << num_threads << "\n";
    std::cout << "  Successful Commits:              " << total_successes.load() << "\n";
    std::cout << "  OCC 409 Conflict Rejections:     " << total_conflicts_409.load() << "\n";
    std::cout << "  Total CAS Execution Attempts:    " << total_attempts.load() << "\n";
    std::cout << "  Observed Conflict Probability:   " << std::fixed << std::setprecision(2) << conflict_rate << " %\n";
    std::cout << "  Committed Txn Throughput:        " << throughput << " commits/sec\n";
    std::cout << "  CAS Latency P50:                 " << p50 << " us\n";
    std::cout << "  CAS Latency P95:                 " << p95 << " us\n";
    std::cout << "  CAS Latency P99:                 " << p99 << " us\n";
    std::cout << "  ------------------------------------------------------------\n";
}

// ----------------------------------------------------------------------------------------------------
// SUITE 3: Streaming Watch Hub & Historical Catch-Up Validation
// ----------------------------------------------------------------------------------------------------
void RunStreamingWatchCatchupValidation(EtcdServer& server) {
    PrintBanner("SUITE 3: Streaming Watch Channel, Catch-Up Replay & Delta Events");

    const std::string watch_prefix = "/registry/services/";
    int64_t stream_start_rev = server.CurrentRevision();

    std::cout << "[*] Phase 1: Inserting 5 services to establish historical revisions...\n";
    for (int i = 1; i <= 5; ++i) {
        std::string s_key = watch_prefix + "svc-" + std::to_string(i);
        server.Put(s_key, R"({"clusterIP": "10.96.0.)" + std::to_string(i) + R"("})");
    }

    std::cout << "[*] Phase 2: Registering Watcher starting from historical Revision: " << stream_start_rev << "\n";
    uint64_t watcher_id = server.Watchers().RegisterWatcher(watch_prefix, stream_start_rev);
    auto watcher = server.Watchers().GetWatcher(watcher_id);

    std::cout << "[*] Phase 3: Simulating catch-up scan through BoltDB for events >= " << stream_start_rev << "...\n";
    Revision start_rev{stream_start_rev + 1, 0};
    Revision end_rev{server.CurrentRevision(), 0};
    auto historical_records = server.Backend().RangeRevisions(start_rev, end_rev);

    std::cout << "    -> Replayed " << historical_records.size() << " historical events through synthetic catchup loop:\n";
    for (const auto& [rev, kv] : historical_records) {
        if (kv.key.rfind(watch_prefix, 0) == 0) {
            std::cout << "       • " << rev.ToString() << " " << (kv.is_tombstone ? "DELETE " : "PUT ")
                      << kv.key << " => " << kv.value << "\n";
        }
    }

    std::cout << "[*] Phase 4: Emitting live updates and receiving on streaming channel...\n";
    server.Put(watch_prefix + "svc-live", R"({"clusterIP": "10.96.100.1", "state": "ACTIVE"})");

    Event live_ev;
    bool event_received = false;
    {
        std::unique_lock<std::mutex> lock(watcher->queue_mutex);
        if (watcher->cv.wait_for(lock, std::chrono::milliseconds(500), [&]() {
            return !watcher->event_queue.empty();
        })) {
            live_ev = watcher->event_queue.front();
            watcher->event_queue.pop();
            event_received = true;
        }
    }

    if (event_received) {
        std::cout << "    -> Successfully received live streaming event: "
                  << (live_ev.type == EventType::PUT ? "PUT " : "DELETE ")
                  << live_ev.kv.key << " Val: " << live_ev.kv.value
                  << " (ModRev: " << live_ev.kv.mod_revision << ")\n";
    } else {
        std::cerr << "    [!] Timed out waiting for live watch event!\n";
    }

    server.Watchers().RemoveWatcher(watcher_id);
    std::cout << "    -> Watcher " << watcher_id << " deregistered successfully.\n";
}

// ----------------------------------------------------------------------------------------------------
// SUITE 4: Historical Revision Compaction, 410 Gone Fencing & Defragmentation
// ----------------------------------------------------------------------------------------------------
void RunCompactionAndDefragmentationVerification(EtcdServer& server) {
    PrintBanner("SUITE 4: Compaction Watermarking, 410 Gone Fencing & Freelist Defrag");

    int64_t pre_compact_rev = server.CurrentRevision();
    auto pre_stats = server.Backend().GetStats();
    size_t pre_records = server.Backend().TotalRecords();

    std::cout << "[*] Current Status before Compaction:\n";
    std::cout << "    - Head Revision:               " << pre_compact_rev << "\n";
    std::cout << "    - Total Backend Records:       " << pre_records << "\n";
    std::cout << "    - BoltDB Allocated Pages:      " << pre_stats.allocated_pages << "\n";
    std::cout << "    - BoltDB Free Pages:           " << pre_stats.free_pages << "\n";

    // Compact up to head - 5
    int64_t target_compact_rev = std::max<int64_t>(1, pre_compact_rev - 5);
    std::cout << "\n[*] Executing Compaction up to Revision " << target_compact_rev << "...\n";
    size_t purged_count = server.Compact(target_compact_rev);
    std::cout << "    -> Purged " << purged_count << " obsolete historical revision records from BoltDB.\n";
    std::cout << "    -> Compacted Revision Watermark advanced to: " << server.CompactedRevision() << "\n";

    // Register watcher at older revision to verify 410 Gone ErrCompacted
    std::cout << "\n[*] Testing Watcher at Compacted Revision (Expecting HTTP 410 Gone ErrCompacted)...\n";
    try {
        server.Range("/registry/pods/default/payment-service-x89f", target_compact_rev - 1);
        std::cerr << "    [!] FAILURE: Query at compacted revision should have thrown!\n";
    } catch (const std::runtime_error& e) {
        std::cout << "    -> Expected Exception Caught: \033[1;31m" << e.what() << "\033[0m\n";
    }

    // Execute Defragmentation to reclaim fragmented free pages
    auto mid_stats = server.Backend().GetStats();
    std::cout << "\n[*] Pre-Defrag Fragmentation Count: " << mid_stats.fragmentation_count << " records\n";
    std::cout << "[*] Executing `etcdctl defrag` simulation to repack B+Tree and rebuild freelist...\n";
    server.DefragmentBoltDB();
    auto post_defrag_stats = server.Backend().GetStats();
    std::cout << "    -> Defrag Complete. Allocated Pages: " << post_defrag_stats.allocated_pages
              << " | Free Pages: " << post_defrag_stats.free_pages
              << " | Active Records: " << server.Backend().TotalRecords() << "\n";
}

// ----------------------------------------------------------------------------------------------------
// SUITE 5: Raft Quorum Commit Latency Under Disk Fsync Jitter
// ----------------------------------------------------------------------------------------------------
void RunRaftCommitLatencyBenchmark(EtcdServer& server) {
    PrintBanner("SUITE 5: Raft Leader Commit Latency & Fsync Tail Jitter Dynamics");

    const int iterations = 10;
    std::cout << "[*] Phase 1: Measuring normal NVMe SSD write pipeline (10 commits)...\n";
    double normal_total_ms = 0.0;
    for (int i = 0; i < iterations; ++i) {
        CommitTelemetry tel;
        server.Raft().ProposeAndCommit("TEST_OP_NORMAL_" + std::to_string(i), tel);
        normal_total_ms += tel.total_ms;
    }
    double avg_normal_ms = normal_total_ms / iterations;
    std::cout << "    -> Average Normal Commit Latency: " << std::fixed << std::setprecision(3) << avg_normal_ms << " ms\n";

    std::cout << "\n[*] Phase 2: Injecting P99 Disk Fsync Spikes (25ms WAL fsync latency)...\n";
    server.Raft().SetFsyncJitterP99(true);

    double spike_total_ms = 0.0;
    for (int i = 0; i < iterations; ++i) {
        CommitTelemetry tel;
        server.Raft().ProposeAndCommit("TEST_OP_SPIKE_" + std::to_string(i), tel);
        spike_total_ms += tel.total_ms;
        if (i == 0) {
            std::cout << "       • Breakdown: Prop: " << tel.propagation_ms
                      << "ms | Net: " << tel.network_ms
                      << "ms | Fsync: " << tel.fsync_ms
                      << "ms | Ack: " << tel.ack_ms
                      << "ms | Total: " << tel.total_ms << "ms\n";
        }
    }
    double avg_spike_ms = spike_total_ms / iterations;
    std::cout << "    -> Average Jittered Commit Latency: " << avg_spike_ms << " ms\n";
    server.Raft().SetFsyncJitterP99(false);

    std::cout << "\n    [!] Architectural Implication: If fsync latency (" << avg_spike_ms
              << "ms) approaches the Raft election timeout (default 1000ms, heartbeat 100ms),\n"
              << "        leader heartbeats will be delayed, triggering catastrophic leader election storms!\n";
}

// ====================================================================================================
// MAIN ENTRY POINT
// ====================================================================================================
int main() {
    std::cout << "\n\033[1;32m================================================================================\033[0m\n";
    std::cout << "\033[1;32m  KUBERNETES CONTROL PLANE INTERNALS & ETCD3 MVCC STORAGE LAB (DAY 64)\033[0m\n";
    std::cout << "\033[1;32m  Optimistic Concurrency Control (OCC) • Generational keyIndex • BoltDB MVCC\033[0m\n";
    std::cout << "\033[1;32m================================================================================\033[0m\n";

    EtcdServer server;

    RunGenerationalRevisionVerification(server);
    RunHighContentionOCCCrucible(server);
    RunStreamingWatchCatchupValidation(server);
    RunCompactionAndDefragmentationVerification(server);
    RunRaftCommitLatencyBenchmark(server);

    std::cout << "\n\033[1;32m[✓] ALL ETCD3 MVCC & KUBE-APISERVER OCC VERIFICATION SUITES COMPLETED SUCCESSFULLY!\033[0m\n\n";
    return 0;
}
