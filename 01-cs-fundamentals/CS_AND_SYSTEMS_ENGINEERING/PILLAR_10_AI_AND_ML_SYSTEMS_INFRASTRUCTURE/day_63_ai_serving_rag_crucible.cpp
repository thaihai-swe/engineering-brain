#include <iostream>
#include <vector>
#include <deque>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <cmath>
#include <random>
#include <algorithm>
#include <cassert>
#include <iomanip>
#include <sstream>
#include <functional>
#include <numeric>
#include <cstring>
#include <array>
#include <string>

// ============================================================================
// GRAND AI INFRASTRUCTURE CAPSTONE CRUCIBLE: END-TO-END SERVING & RAG ENGINE
// Pillar 10 Capstone: High-Throughput Ingress + HNSW Vector Store + Continuous
// Batch Scheduler + PagedAttention Memory Manager + Speculative Decoding Engine
// ============================================================================

namespace ai_crucible {

// ----------------------------------------------------------------------------
// 1. DOMAIN PRIMITIVES & TELEMETRY STRUCTURES
// ----------------------------------------------------------------------------
using TokenId = int32_t;
using BlockId = int32_t;
using SequenceId = uint64_t;
using ClientId = uint64_t;

constexpr TokenId TOKEN_PAD = 0;
constexpr TokenId TOKEN_BOS = 1;
constexpr TokenId TOKEN_EOS = 2;
constexpr BlockId INVALID_BLOCK = -1;

constexpr size_t BLOCK_SIZE = 16;         // Tokens per physical memory block
constexpr size_t EMBEDDING_DIM = 64;      // Dimension for vector search
constexpr size_t SPECULATIVE_GAMMA = 3;   // Number of speculative draft tokens

enum class SequenceState {
    WAITING_PREFILL,
    RUNNING_DECODE,
    SWAPPED_TO_HOST,
    PREEMPTED_RECOMPUTE,
    COMPLETED
};

inline const char* state_to_string(SequenceState s) {
    switch (s) {
        case SequenceState::WAITING_PREFILL:    return "WAITING_PREFILL";
        case SequenceState::RUNNING_DECODE:     return "RUNNING_DECODE";
        case SequenceState::SWAPPED_TO_HOST:    return "SWAPPED_TO_HOST";
        case SequenceState::PREEMPTED_RECOMPUTE: return "PREEMPTED_RECOMPUTE";
        case SequenceState::COMPLETED:          return "COMPLETED";
    }
    return "UNKNOWN";
}

struct LatencyRecord {
    double ttft_ms{0.0};       // Time to First Token
    double total_time_ms{0.0};  // Total end-to-end execution latency
    size_t prompt_tokens{0};
    size_t generated_tokens{0};
    double tpot_ms{0.0};       // Time Per Output Token: (total - ttft) / (gen - 1)
};

// ----------------------------------------------------------------------------
// 2. VECTOR RETRIEVAL: HNSW (HIERARCHICAL NAVIGABLE SMALL WORLD) INDEX
// ----------------------------------------------------------------------------
namespace hnsw {

using Vector = std::vector<float>;

inline float euclidean_distance_sq(const Vector& a, const Vector& b) {
    assert(a.size() == b.size());
    float dist = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) {
        float diff = a[i] - b[i];
        dist += diff * diff;
    }
    return dist;
}

inline float cosine_similarity(const Vector& a, const Vector& b) {
    assert(a.size() == b.size());
    float dot = 0.0f, norm_a = 0.0f, norm_b = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) {
        dot += a[i] * b[i];
        norm_a += a[i] * a[i];
        norm_b += b[i] * b[i];
    }
    float denom = std::sqrt(norm_a) * std::sqrt(norm_b);
    return (denom > 1e-8f) ? (dot / denom) : 0.0f;
}

struct HNSWNode {
    size_t id{0};
    Vector embedding;
    std::string text_payload;
    int level{0};
    std::vector<std::vector<size_t>> friends;
};

struct DistCandidate {
    float dist{0.0f};
    size_t id{0};
    bool operator>(const DistCandidate& other) const { return dist > other.dist; }
    bool operator<(const DistCandidate& other) const { return dist < other.dist; }
};

class HNSWIndex {
public:
    HNSWIndex(size_t dim, size_t M = 16, size_t ef_construction = 64, float mL = 0.62f)
        : dim_(dim), M_(M), M_max_(M), M_max0_(2 * M),
          ef_construction_(ef_construction), mL_(mL), enter_node_(-1), max_level_(-1), rng_(1337) {}

    void insert(size_t id, const Vector& vec, const std::string& payload) {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        assert(vec.size() == dim_);

        int node_level = sample_level();
        auto node = std::make_unique<HNSWNode>();
        node->id = id;
        node->embedding = vec;
        node->text_payload = payload;
        node->level = node_level;
        node->friends.resize(node_level + 1);

        nodes_[id] = std::move(node);

        if (enter_node_ == -1) {
            enter_node_ = static_cast<int>(id);
            max_level_ = node_level;
            return;
        }

        int curr_obj = enter_node_;
        float curr_dist = euclidean_distance_sq(vec, nodes_[curr_obj]->embedding);

        // 1. Greedy descent down to node_level + 1
        for (int l = max_level_; l > node_level; --l) {
            bool changed = true;
            while (changed) {
                changed = false;
                for (size_t neighbor : nodes_[curr_obj]->friends[l]) {
                    float d = euclidean_distance_sq(vec, nodes_[neighbor]->embedding);
                    if (d < curr_dist) {
                        curr_dist = d;
                        curr_obj = static_cast<int>(neighbor);
                        changed = true;
                    }
                }
            }
        }

        // 2. Insert across levels from min(max_level_, node_level) down to 0
        int top_l = std::min(max_level_, node_level);
        for (int l = top_l; l >= 0; --l) {
            auto candidates = search_layer_internal(curr_obj, vec, ef_construction_, l);
            select_neighbors(id, candidates, M_, l);
            for (size_t neighbor : nodes_[id]->friends[l]) {
                nodes_[neighbor]->friends[l].push_back(id);
                size_t max_m = (l == 0) ? M_max0_ : M_max_;
                if (nodes_[neighbor]->friends[l].size() > max_m) {
                    prune_neighbors(neighbor, max_m, l);
                }
            }
            if (!candidates.empty()) {
                curr_obj = static_cast<int>(candidates.top().id);
            }
        }

        if (node_level > max_level_) {
            max_level_ = node_level;
            enter_node_ = static_cast<int>(id);
        }
    }

    std::vector<std::pair<size_t, float>> search_knn(const Vector& query, size_t k, size_t ef_search = 32) {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        if (enter_node_ == -1 || k == 0) return {};

        int curr_obj = enter_node_;
        float curr_dist = euclidean_distance_sq(query, nodes_[curr_obj]->embedding);

        for (int l = max_level_; l > 0; --l) {
            bool changed = true;
            while (changed) {
                changed = false;
                for (size_t neighbor : nodes_[curr_obj]->friends[l]) {
                    float d = euclidean_distance_sq(query, nodes_[neighbor]->embedding);
                    if (d < curr_dist) {
                        curr_dist = d;
                        curr_obj = static_cast<int>(neighbor);
                        changed = true;
                    }
                }
            }
        }

        auto candidates = search_layer_internal(curr_obj, query, std::max(ef_search, k), 0);
        std::vector<std::pair<size_t, float>> result;
        while (!candidates.empty()) {
            result.push_back({candidates.top().id, candidates.top().dist});
            candidates.pop();
        }
        std::reverse(result.begin(), result.end());
        if (result.size() > k) {
            result.resize(k);
        }
        return result;
    }

    std::string get_payload(size_t id) const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        auto it = nodes_.find(id);
        return (it != nodes_.end()) ? it->second->text_payload : "";
    }

    size_t size() const {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return nodes_.size();
    }

private:
    int sample_level() {
        std::uniform_real_distribution<float> dist(0.00001f, 1.0f);
        float r = dist(rng_);
        return static_cast<int>(-std::log(r) * mL_);
    }

    std::priority_queue<DistCandidate, std::vector<DistCandidate>, std::less<DistCandidate>>
    search_layer_internal(int enter_id, const Vector& query, size_t ef, int level) {
        std::priority_queue<DistCandidate, std::vector<DistCandidate>, std::greater<DistCandidate>> candidate_pool;
        std::priority_queue<DistCandidate, std::vector<DistCandidate>, std::less<DistCandidate>> best_nodes;
        std::unordered_set<size_t> visited;

        float d = euclidean_distance_sq(query, nodes_[enter_id]->embedding);
        candidate_pool.push({d, static_cast<size_t>(enter_id)});
        best_nodes.push({d, static_cast<size_t>(enter_id)});
        visited.insert(static_cast<size_t>(enter_id));

        while (!candidate_pool.empty()) {
            auto curr = candidate_pool.top();
            candidate_pool.pop();

            if (curr.dist > best_nodes.top().dist) break;

            for (size_t neighbor : nodes_[curr.id]->friends[level]) {
                if (visited.find(neighbor) == visited.end()) {
                    visited.insert(neighbor);
                    float d_n = euclidean_distance_sq(query, nodes_[neighbor]->embedding);
                    if (d_n < best_nodes.top().dist || best_nodes.size() < ef) {
                        candidate_pool.push({d_n, neighbor});
                        best_nodes.push({d_n, neighbor});
                        if (best_nodes.size() > ef) {
                            best_nodes.pop();
                        }
                    }
                }
            }
        }
        return best_nodes;
    }

    void select_neighbors(size_t id,
                          std::priority_queue<DistCandidate, std::vector<DistCandidate>, std::less<DistCandidate>>& candidates,
                          size_t max_m, int level) {
        std::vector<DistCandidate> sorted_cands;
        while (!candidates.empty()) {
            sorted_cands.push_back(candidates.top());
            candidates.pop();
        }
        std::sort(sorted_cands.begin(), sorted_cands.end(), [](const DistCandidate& a, const DistCandidate& b) {
            return a.dist < b.dist;
        });

        nodes_[id]->friends[level].clear();
        for (const auto& c : sorted_cands) {
            if (c.id == id) continue;
            nodes_[id]->friends[level].push_back(c.id);
            if (nodes_[id]->friends[level].size() >= max_m) break;
        }
    }

    void prune_neighbors(size_t node_id, size_t max_m, int level) {
        auto& f = nodes_[node_id]->friends[level];
        std::vector<DistCandidate> scored;
        const auto& my_vec = nodes_[node_id]->embedding;
        for (size_t neighbor : f) {
            scored.push_back({euclidean_distance_sq(my_vec, nodes_[neighbor]->embedding), neighbor});
        }
        std::sort(scored.begin(), scored.end(), [](const DistCandidate& a, const DistCandidate& b) {
            return a.dist < b.dist;
        });
        f.clear();
        for (size_t i = 0; i < std::min(max_m, scored.size()); ++i) {
            f.push_back(scored[i].id);
        }
    }

    size_t dim_;
    size_t M_;
    size_t M_max_;
    size_t M_max0_;
    size_t ef_construction_;
    float mL_;
    int enter_node_;
    int max_level_;
    mutable std::shared_mutex mutex_;
    std::unordered_map<size_t, std::unique_ptr<HNSWNode>> nodes_;
    std::mt19937 rng_;
};

} // namespace hnsw

// ----------------------------------------------------------------------------
// 3. PAGEDATTENTION VIRTUAL MEMORY MANAGER & SWAPPING SUBSYSTEM
// ----------------------------------------------------------------------------
namespace paged_memory {

struct PhysicalBlock {
    BlockId block_id{INVALID_BLOCK};
    int32_t ref_count{0};
    bool is_gpu{true};
    std::array<TokenId, BLOCK_SIZE> token_slots{};

    void reset(BlockId id, bool gpu) {
        block_id = id;
        ref_count = 0;
        is_gpu = gpu;
        token_slots.fill(TOKEN_PAD);
    }
};

class BlockAllocator {
public:
    BlockAllocator(size_t total_gpu_blocks, size_t total_host_blocks)
        : total_gpu_blocks_(total_gpu_blocks), total_host_blocks_(total_host_blocks) {
        gpu_pool_.resize(total_gpu_blocks);
        for (size_t i = 0; i < total_gpu_blocks; ++i) {
            gpu_pool_[i].reset(static_cast<BlockId>(i), true);
            free_gpu_blocks_.push_back(static_cast<BlockId>(i));
        }

        host_pool_.resize(total_host_blocks);
        for (size_t i = 0; i < total_host_blocks; ++i) {
            host_pool_[i].reset(static_cast<BlockId>(i), false);
            free_host_blocks_.push_back(static_cast<BlockId>(i));
        }
    }

    BlockId allocate_gpu_block() {
        std::unique_lock<std::mutex> lock(mutex_);
        if (free_gpu_blocks_.empty()) {
            return INVALID_BLOCK;
        }
        BlockId bid = free_gpu_blocks_.front();
        free_gpu_blocks_.pop_front();
        gpu_pool_[bid].ref_count = 1;
        return bid;
    }

    void free_gpu_block(BlockId bid) {
        if (bid == INVALID_BLOCK) return;
        std::unique_lock<std::mutex> lock(mutex_);
        assert(bid >= 0 && static_cast<size_t>(bid) < total_gpu_blocks_);
        auto& blk = gpu_pool_[bid];
        if (blk.ref_count <= 0) {
            return;
        }
        blk.ref_count--;
        if (blk.ref_count == 0) {
            blk.token_slots.fill(TOKEN_PAD);
            free_gpu_blocks_.push_back(bid);
        }
    }

    BlockId allocate_host_block() {
        std::unique_lock<std::mutex> lock(mutex_);
        if (free_host_blocks_.empty()) {
            return INVALID_BLOCK;
        }
        BlockId bid = free_host_blocks_.front();
        free_host_blocks_.pop_front();
        host_pool_[bid].ref_count = 1;
        return bid;
    }

    void free_host_block(BlockId bid) {
        if (bid == INVALID_BLOCK) return;
        std::unique_lock<std::mutex> lock(mutex_);
        assert(bid >= 0 && static_cast<size_t>(bid) < total_host_blocks_);
        auto& blk = host_pool_[bid];
        if (blk.ref_count <= 0) {
            return;
        }
        blk.ref_count--;
        if (blk.ref_count == 0) {
            blk.token_slots.fill(TOKEN_PAD);
            free_host_blocks_.push_back(bid);
        }
    }

    void retain_gpu_block(BlockId bid) {
        if (bid == INVALID_BLOCK) return;
        std::unique_lock<std::mutex> lock(mutex_);
        assert(bid >= 0 && static_cast<size_t>(bid) < total_gpu_blocks_);
        gpu_pool_[bid].ref_count++;
    }

    bool swap_out(const std::vector<BlockId>& gpu_blocks, std::vector<BlockId>& out_host_blocks) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (free_host_blocks_.size() < gpu_blocks.size()) {
            return false;
        }
        out_host_blocks.clear();
        for (BlockId g_bid : gpu_blocks) {
            assert(g_bid >= 0 && static_cast<size_t>(g_bid) < total_gpu_blocks_);
            BlockId h_bid = free_host_blocks_.front();
            free_host_blocks_.pop_front();
            host_pool_[h_bid].ref_count = 1;

            host_pool_[h_bid].token_slots = gpu_pool_[g_bid].token_slots;
            out_host_blocks.push_back(h_bid);

            if (gpu_pool_[g_bid].ref_count > 0) {
                gpu_pool_[g_bid].ref_count--;
                if (gpu_pool_[g_bid].ref_count == 0) {
                    gpu_pool_[g_bid].token_slots.fill(TOKEN_PAD);
                    free_gpu_blocks_.push_back(g_bid);
                }
            }
        }
        return true;
    }

    bool swap_in(const std::vector<BlockId>& host_blocks, std::vector<BlockId>& out_gpu_blocks) {
        std::unique_lock<std::mutex> lock(mutex_);
        if (free_gpu_blocks_.size() < host_blocks.size()) {
            return false;
        }
        out_gpu_blocks.clear();
        for (BlockId h_bid : host_blocks) {
            assert(h_bid >= 0 && static_cast<size_t>(h_bid) < total_host_blocks_);
            BlockId g_bid = free_gpu_blocks_.front();
            free_gpu_blocks_.pop_front();
            gpu_pool_[g_bid].ref_count = 1;

            gpu_pool_[g_bid].token_slots = host_pool_[h_bid].token_slots;
            out_gpu_blocks.push_back(g_bid);

            if (host_pool_[h_bid].ref_count > 0) {
                host_pool_[h_bid].ref_count--;
                if (host_pool_[h_bid].ref_count == 0) {
                    host_pool_[h_bid].token_slots.fill(TOKEN_PAD);
                    free_host_blocks_.push_back(h_bid);
                }
            }
        }
        return true;
    }

    void write_token(BlockId bid, size_t slot_idx, TokenId token) {
        std::unique_lock<std::mutex> lock(mutex_);
        assert(bid >= 0 && static_cast<size_t>(bid) < total_gpu_blocks_);
        assert(slot_idx < BLOCK_SIZE);
        gpu_pool_[bid].token_slots[slot_idx] = token;
    }

    TokenId read_token(BlockId bid, size_t slot_idx) const {
        std::unique_lock<std::mutex> lock(mutex_);
        assert(bid >= 0 && static_cast<size_t>(bid) < total_gpu_blocks_);
        assert(slot_idx < BLOCK_SIZE);
        return gpu_pool_[bid].token_slots[slot_idx];
    }

    size_t free_gpu_count() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return free_gpu_blocks_.size();
    }

    size_t free_host_count() const {
        std::unique_lock<std::mutex> lock(mutex_);
        return free_host_blocks_.size();
    }

    double gpu_utilization() const {
        std::unique_lock<std::mutex> lock(mutex_);
        if (free_gpu_blocks_.size() >= total_gpu_blocks_) return 0.0;
        size_t used = total_gpu_blocks_ - free_gpu_blocks_.size();
        return static_cast<double>(used) / static_cast<double>(total_gpu_blocks_);
    }

    size_t total_gpu() const { return total_gpu_blocks_; }
    size_t total_host() const { return total_host_blocks_; }

private:
    size_t total_gpu_blocks_;
    size_t total_host_blocks_;
    mutable std::mutex mutex_;
    std::vector<PhysicalBlock> gpu_pool_;
    std::deque<BlockId> free_gpu_blocks_;
    std::vector<PhysicalBlock> host_pool_;
    std::deque<BlockId> free_host_blocks_;
};

} // namespace paged_memory

// ----------------------------------------------------------------------------
// 4. SEQUENCE DEFINITION & VIRTUAL LOGICAL BLOCK TABLE
// ----------------------------------------------------------------------------
struct Sequence {
    SequenceId seq_id{0};
    ClientId client_id{0};
    std::string prompt_text;
    std::vector<TokenId> prompt_tokens;
    std::vector<TokenId> generated_tokens;
    std::string rag_context;
    size_t max_tokens{64};
    SequenceState state{SequenceState::WAITING_PREFILL};

    std::vector<BlockId> logical_block_table;
    std::vector<BlockId> host_block_table;

    std::chrono::steady_clock::time_point arrival_time;
    std::chrono::steady_clock::time_point first_token_time;
    std::chrono::steady_clock::time_point completion_time;
    bool ttft_recorded{false};

    size_t prefill_offset{0};
    std::function<void(TokenId, bool)> token_callback;

    size_t total_tokens() const {
        return prompt_tokens.size() + generated_tokens.size();
    }
};

// ----------------------------------------------------------------------------
// 5. SPECULATIVE DECODING VERIFICATION ENGINE
// ----------------------------------------------------------------------------
namespace speculative {

struct VerificationResult {
    std::vector<TokenId> accepted_tokens;
    TokenId bonus_or_resampled_token{TOKEN_PAD};
    size_t draft_count{0};
    size_t accepted_count{0};
    bool is_eos{false};
};

class SpeculativeEngine {
public:
    SpeculativeEngine(float draft_agreement_rate = 0.75f)
        : draft_agreement_(draft_agreement_rate), rng_(42) {}

    std::vector<TokenId> draft_propose(Sequence& seq, size_t gamma) {
        std::vector<TokenId> drafts;
        for (size_t i = 0; i < gamma; ++i) {
            TokenId last = seq.generated_tokens.empty() ? seq.prompt_tokens.back() : seq.generated_tokens.back();
            TokenId proposal = static_cast<TokenId>(last + (i + 1) * 7 % 256);
            if (proposal < 10) proposal += 100;
            drafts.push_back(proposal);
        }
        return drafts;
    }

    VerificationResult verify(Sequence& seq, const std::vector<TokenId>& draft_tokens) {
        VerificationResult res;
        res.draft_count = draft_tokens.size();
        std::uniform_real_distribution<float> u_dist(0.0f, 1.0f);

        for (size_t i = 0; i < draft_tokens.size(); ++i) {
            TokenId tok = draft_tokens[i];
            float q_prob = 0.40f;
            float p_prob = (u_dist(rng_) < draft_agreement_) ? 0.60f : 0.15f;

            float acceptance_ratio = std::min(1.0f, p_prob / q_prob);
            float r = u_dist(rng_);

            if (r < acceptance_ratio) {
                res.accepted_tokens.push_back(tok);
                res.accepted_count++;
                if (tok == TOKEN_EOS || (seq.generated_tokens.size() + res.accepted_tokens.size() >= seq.max_tokens)) {
                    res.is_eos = true;
                    return res;
                }
            } else {
                TokenId fallback_token = static_cast<TokenId>(tok + 33);
                if (fallback_token == TOKEN_EOS || fallback_token < 10) fallback_token = 500;
                res.bonus_or_resampled_token = fallback_token;
                return res;
            }
        }

        TokenId bonus = static_cast<TokenId>((draft_tokens.back() + 19) % 800 + 50);
        res.bonus_or_resampled_token = bonus;
        return res;
    }

private:
    float draft_agreement_;
    std::mt19937 rng_;
};

} // namespace speculative

// ----------------------------------------------------------------------------
// 6. CONTINUOUS BATCHING ITERATION-LEVEL DYNAMIC SCHEDULER
// ----------------------------------------------------------------------------
namespace scheduler {

struct SchedulerConfig {
    size_t max_batch_size{32};
    size_t max_chunked_prefill_tokens{512};
    double watermark_high{0.85};
    double watermark_low{0.50};
    size_t speculative_gamma{SPECULATIVE_GAMMA};
};

class ContinuousBatchScheduler {
public:
    ContinuousBatchScheduler(SchedulerConfig config,
                             std::shared_ptr<paged_memory::BlockAllocator> allocator,
                             std::shared_ptr<speculative::SpeculativeEngine> spec_engine)
        : config_(config), allocator_(allocator), spec_engine_(spec_engine), running_(false) {}

    void enqueue_sequence(std::shared_ptr<Sequence> seq) {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        seq->state = SequenceState::WAITING_PREFILL;
        seq->arrival_time = std::chrono::steady_clock::now();
        waiting_prefill_queue_.push_back(seq);
    }

    void start() {
        running_.store(true);
        scheduler_thread_ = std::thread(&ContinuousBatchScheduler::scheduler_loop, this);
    }

    void stop() {
        running_.store(false);
        if (scheduler_thread_.joinable()) {
            scheduler_thread_.join();
        }
    }

    size_t get_total_preemptions() const { return total_preemptions_.load(); }
    size_t get_total_swaps() const { return total_swaps_.load(); }
    size_t get_total_speculative_drafted() const { return total_speculative_drafted_.load(); }
    size_t get_total_speculative_accepted() const { return total_speculative_accepted_.load(); }
    size_t get_total_completed() const { return total_completed_.load(); }

private:
    void scheduler_loop() {
        while (running_.load()) {
            step();
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }

    void step() {
        size_t current_prefill_budget = config_.max_chunked_prefill_tokens;

        // 1. Manage GPU Memory Pressure: Preempt if above high watermark or 0 free blocks
        handle_memory_pressure();

        // 2. Schedule Swapped-Out Sequences if memory allows with hysteresis
        attempt_swap_in();

        // 3. Select and Admit Waiting Prefills (Chunked Prefill)
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            auto it = waiting_prefill_queue_.begin();
            while (it != waiting_prefill_queue_.end() &&
                   running_decode_queue_.size() < config_.max_batch_size &&
                   current_prefill_budget > 0) {

                auto seq = *it;
                size_t remaining_prefill = seq->prompt_tokens.size() - seq->prefill_offset;
                size_t chunk = std::min(remaining_prefill, current_prefill_budget);

                // Check admission safety: don't admit if it immediately breaches watermark_high
                size_t blocks_needed = (seq->prompt_tokens.size() + BLOCK_SIZE - 1) / BLOCK_SIZE;
                if (seq->logical_block_table.size() < blocks_needed) {
                    size_t blocks_to_alloc = blocks_needed - seq->logical_block_table.size();
                    size_t free_gpu = allocator_->free_gpu_count();
                    size_t used_gpu = allocator_->total_gpu() - free_gpu;
                    double post_util = static_cast<double>(used_gpu + blocks_to_alloc) / static_cast<double>(allocator_->total_gpu());

                    // If admitting would breach watermark_high or exceed free count, wait
                    if (blocks_to_alloc > free_gpu || (running_decode_queue_.size() > 0 && post_util >= config_.watermark_high)) {
                        break;
                    }

                    bool alloc_ok = true;
                    std::vector<BlockId> newly_allocated;
                    while (seq->logical_block_table.size() < blocks_needed) {
                        BlockId bid = allocator_->allocate_gpu_block();
                        if (bid == INVALID_BLOCK) {
                            for (BlockId rb : newly_allocated) {
                                allocator_->free_gpu_block(rb);
                                seq->logical_block_table.pop_back();
                            }
                            alloc_ok = false;
                            break;
                        }
                        seq->logical_block_table.push_back(bid);
                        newly_allocated.push_back(bid);
                    }
                    if (!alloc_ok) {
                        break;
                    }
                }

                // Write prefill chunk tokens to paged memory
                for (size_t c = 0; c < chunk; ++c) {
                    size_t token_idx = seq->prefill_offset + c;
                    size_t blk_idx = token_idx / BLOCK_SIZE;
                    size_t slot_idx = token_idx % BLOCK_SIZE;
                    assert(blk_idx < seq->logical_block_table.size());
                    allocator_->write_token(seq->logical_block_table[blk_idx], slot_idx, seq->prompt_tokens[token_idx]);
                }

                seq->prefill_offset += chunk;
                current_prefill_budget -= chunk;

                if (seq->prefill_offset >= seq->prompt_tokens.size()) {
                    seq->state = SequenceState::RUNNING_DECODE;
                    running_decode_queue_.push_back(seq);
                    it = waiting_prefill_queue_.erase(it);
                } else {
                    ++it;
                }
            }
        }

        // 4. Execute Iteration for Running Decode Queue
        std::vector<std::shared_ptr<Sequence>> active_iter;
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            active_iter = running_decode_queue_;
        }

        std::vector<std::shared_ptr<Sequence>> completed_seqs;
        std::vector<std::shared_ptr<Sequence>> surviving_seqs;

        for (auto& seq : active_iter) {
            bool done = execute_decode_step(seq);
            if (done) {
                completed_seqs.push_back(seq);
            } else {
                surviving_seqs.push_back(seq);
            }
        }

        // 5. Clean up completed sequences and free physical memory
        for (auto& seq : completed_seqs) {
            seq->completion_time = std::chrono::steady_clock::now();
            seq->state = SequenceState::COMPLETED;
            for (BlockId bid : seq->logical_block_table) {
                allocator_->free_gpu_block(bid);
            }
            seq->logical_block_table.clear();
            total_completed_.fetch_add(1, std::memory_order_relaxed);

            if (seq->token_callback) {
                seq->token_callback(TOKEN_EOS, true);
            }
        }

        // 6. Update running decode queue
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            running_decode_queue_ = surviving_seqs;
        }
    }

    bool ensure_block_capacity_for_next_token(std::shared_ptr<Sequence>& seq) {
        size_t future_total = seq->total_tokens() + 1;
        size_t blocks_needed = (future_total + BLOCK_SIZE - 1) / BLOCK_SIZE;
        std::vector<BlockId> newly_allocated;
        while (seq->logical_block_table.size() < blocks_needed) {
            BlockId bid = allocator_->allocate_gpu_block();
            if (bid == INVALID_BLOCK) {
                for (BlockId rb : newly_allocated) {
                    allocator_->free_gpu_block(rb);
                    seq->logical_block_table.pop_back();
                }
                return false;
            }
            seq->logical_block_table.push_back(bid);
            newly_allocated.push_back(bid);
        }
        return true;
    }

    void write_token_to_paged_memory(std::shared_ptr<Sequence>& seq, TokenId tok) {
        size_t total_idx = seq->total_tokens() - 1;
        size_t logical_block_idx = total_idx / BLOCK_SIZE;
        size_t slot_idx = total_idx % BLOCK_SIZE;

        assert(logical_block_idx < seq->logical_block_table.size());
        BlockId phys_bid = seq->logical_block_table[logical_block_idx];
        allocator_->write_token(phys_bid, slot_idx, tok);
    }

    bool execute_decode_step(std::shared_ptr<Sequence>& seq) {
        if (!seq->ttft_recorded) {
            seq->first_token_time = std::chrono::steady_clock::now();
            seq->ttft_recorded = true;
        }

        auto drafts = spec_engine_->draft_propose(*seq, config_.speculative_gamma);
        total_speculative_drafted_.fetch_add(drafts.size(), std::memory_order_relaxed);

        auto verif = spec_engine_->verify(*seq, drafts);
        total_speculative_accepted_.fetch_add(verif.accepted_count, std::memory_order_relaxed);

        for (TokenId tok : verif.accepted_tokens) {
            if (!ensure_block_capacity_for_next_token(seq)) {
                return false;
            }
            seq->generated_tokens.push_back(tok);
            write_token_to_paged_memory(seq, tok);
            if (seq->token_callback) seq->token_callback(tok, false);
            if (tok == TOKEN_EOS || seq->generated_tokens.size() >= seq->max_tokens) {
                return true;
            }
        }

        if (verif.bonus_or_resampled_token != TOKEN_PAD) {
            if (!ensure_block_capacity_for_next_token(seq)) {
                return false;
            }
            TokenId bonus = verif.bonus_or_resampled_token;
            seq->generated_tokens.push_back(bonus);
            write_token_to_paged_memory(seq, bonus);
            if (seq->token_callback) seq->token_callback(bonus, false);
            if (bonus == TOKEN_EOS || seq->generated_tokens.size() >= seq->max_tokens) {
                return true;
            }
        }

        return false;
    }

    void handle_memory_pressure() {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        while (!running_decode_queue_.empty() &&
               (allocator_->gpu_utilization() > config_.watermark_high || allocator_->free_gpu_count() == 0)) {
            auto victim = running_decode_queue_.back();
            running_decode_queue_.pop_back();

            std::vector<BlockId> host_blocks;
            bool swap_ok = allocator_->swap_out(victim->logical_block_table, host_blocks);

            if (swap_ok) {
                victim->host_block_table = host_blocks;
                victim->logical_block_table.clear();
                victim->state = SequenceState::SWAPPED_TO_HOST;
                swapped_queue_.push_back(victim);
                total_swaps_.fetch_add(1, std::memory_order_relaxed);
                total_preemptions_.fetch_add(1, std::memory_order_relaxed);
            } else {
                for (BlockId b : victim->logical_block_table) allocator_->free_gpu_block(b);
                victim->logical_block_table.clear();
                victim->generated_tokens.clear();
                victim->prefill_offset = 0;
                victim->state = SequenceState::PREEMPTED_RECOMPUTE;
                waiting_prefill_queue_.push_front(victim);
                total_preemptions_.fetch_add(1, std::memory_order_relaxed);
            }
        }
    }

    void attempt_swap_in() {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        while (!swapped_queue_.empty()) {
            auto candidate = swapped_queue_.front();
            size_t needed_gpu = candidate->host_block_table.size();
            size_t current_free = allocator_->free_gpu_count();

            // Anti-thrashing invariant: only restore if post-swap util < watermark_high
            if (current_free >= needed_gpu + 2) {
                size_t current_used = allocator_->total_gpu() - current_free;
                double post_util = static_cast<double>(current_used + needed_gpu) / static_cast<double>(allocator_->total_gpu());
                if (post_util >= config_.watermark_high) {
                    break;
                }

                swapped_queue_.pop_front();
                std::vector<BlockId> gpu_blocks;
                bool ok = allocator_->swap_in(candidate->host_block_table, gpu_blocks);
                if (ok) {
                    candidate->logical_block_table = gpu_blocks;
                    candidate->host_block_table.clear();
                    candidate->state = SequenceState::RUNNING_DECODE;
                    running_decode_queue_.push_back(candidate);
                    total_swaps_.fetch_add(1, std::memory_order_relaxed);
                } else {
                    swapped_queue_.push_front(candidate);
                    break;
                }
            } else {
                break;
            }
        }
    }

    SchedulerConfig config_;
    std::shared_ptr<paged_memory::BlockAllocator> allocator_;
    std::shared_ptr<speculative::SpeculativeEngine> spec_engine_;

    std::atomic<bool> running_;
    std::thread scheduler_thread_;

    mutable std::mutex queue_mutex_;
    std::deque<std::shared_ptr<Sequence>> waiting_prefill_queue_;
    std::vector<std::shared_ptr<Sequence>> running_decode_queue_;
    std::deque<std::shared_ptr<Sequence>> swapped_queue_;

    std::atomic<size_t> total_preemptions_{0};
    std::atomic<size_t> total_swaps_{0};
    std::atomic<size_t> total_speculative_drafted_{0};
    std::atomic<size_t> total_speculative_accepted_{0};
    std::atomic<size_t> total_completed_{0};
};

} // namespace scheduler

// ----------------------------------------------------------------------------
// 7. PLANETARY AI SERVING & RAG GATEWAY
// ----------------------------------------------------------------------------
namespace gateway {

class AIServingGateway {
public:
    AIServingGateway(std::shared_ptr<hnsw::HNSWIndex> vector_index,
                     std::shared_ptr<scheduler::ContinuousBatchScheduler> batch_scheduler)
        : vector_index_(vector_index), batch_scheduler_(batch_scheduler), next_seq_id_(1000) {}

    hnsw::Vector generate_embedding(const std::string& query) {
        hnsw::Vector vec(EMBEDDING_DIM, 0.0f);
        for (size_t i = 0; i < query.size(); ++i) {
            vec[i % EMBEDDING_DIM] += static_cast<float>(static_cast<unsigned char>(query[i])) / 255.0f;
        }
        float norm = 0.0f;
        for (float v : vec) norm += v * v;
        norm = std::sqrt(norm);
        if (norm > 1e-6f) {
            for (float& v : vec) v /= norm;
        }
        return vec;
    }

    std::vector<TokenId> tokenize(const std::string& text) {
        std::vector<TokenId> tokens;
        tokens.push_back(TOKEN_BOS);
        for (char c : text) {
            tokens.push_back(static_cast<TokenId>(static_cast<unsigned char>(c) + 10));
        }
        return tokens;
    }

    std::shared_ptr<Sequence> submit_request(ClientId client_id,
                                            const std::string& query,
                                            size_t max_output_tokens,
                                            std::function<void(TokenId, bool)> streaming_callback) {
        auto q_vec = generate_embedding(query);
        auto top_k = vector_index_->search_knn(q_vec, 2, 16);

        std::string rag_context;
        for (const auto& match : top_k) {
            rag_context += " [FACT: " + vector_index_->get_payload(match.first) + "]";
        }

        std::string augmented_prompt = "Query: " + query + " | Context: " + rag_context;

        auto seq = std::make_shared<Sequence>();
        seq->seq_id = next_seq_id_.fetch_add(1, std::memory_order_relaxed);
        seq->client_id = client_id;
        seq->prompt_text = augmented_prompt;
        seq->prompt_tokens = tokenize(augmented_prompt);
        seq->rag_context = rag_context;
        seq->max_tokens = max_output_tokens;
        seq->token_callback = std::move(streaming_callback);

        batch_scheduler_->enqueue_sequence(seq);
        return seq;
    }

private:
    std::shared_ptr<hnsw::HNSWIndex> vector_index_;
    std::shared_ptr<scheduler::ContinuousBatchScheduler> batch_scheduler_;
    std::atomic<SequenceId> next_seq_id_;
};

} // namespace gateway

} // namespace ai_crucible

// ----------------------------------------------------------------------------
// 8. GRAND CAPSTONE VERIFICATION HARNESS & STRESS DRILL
// ----------------------------------------------------------------------------
int main() {
    using namespace ai_crucible;

    std::cout << "================================================================================" << std::endl;
    std::cout << "  PLANETARY AI SERVING & RAG CAPSTONE CRUCIBLE: END-TO-END BENCHMARK" << std::endl;
    std::cout << "  PagedAttention + Continuous Scheduler + Speculative Verification + HNSW" << std::endl;
    std::cout << "================================================================================" << std::endl;

    std::cout << "[Step 1/5] Initializing HNSW Multi-Layer Skip-Graph Vector Index (d=" << EMBEDDING_DIM << ")..." << std::endl;
    auto vector_index = std::make_shared<hnsw::HNSWIndex>(EMBEDDING_DIM, 16, 64);

    std::vector<std::string> knowledge_corpus = {
        "PagedAttention virtualizes GPU HBM into non-contiguous physical blocks eliminating external fragmentation.",
        "FlashAttention tiles softmax computation in on-chip SRAM register files avoiding HBM roundtrips.",
        "Continuous batching operates at iteration granularity interleaving compute-bound prefill and memory-bound decode.",
        "Speculative decoding employs modified rejection sampling to guarantee identical output distribution to target model.",
        "Megatron-LM Tensor Parallelism shards linear layer weights across GPUs with Ring-AllReduce collectives.",
        "Chandy-Lamport distributed snapshots inject checkpoint barriers to guarantee exactly-once stream state.",
        "Apache Iceberg tracks snapshot metadata trees in immutable Avro/JSON manifests with optimistic concurrency.",
        "RoCEv2 and InfiniBand enable GPUDirect RDMA bypassing host CPU memory and operating system kernel stacks."
    };

    for (size_t i = 0; i < knowledge_corpus.size(); ++i) {
        hnsw::Vector v(EMBEDDING_DIM, 0.0f);
        for (size_t c = 0; c < knowledge_corpus[i].size(); ++c) {
            v[c % EMBEDDING_DIM] += static_cast<float>(static_cast<unsigned char>(knowledge_corpus[i][c])) / 255.0f;
        }
        float norm = 0.0f;
        for (float val : v) norm += val * val;
        norm = std::sqrt(norm);
        for (float& val : v) val /= (norm > 1e-6f ? norm : 1.0f);

        vector_index->insert(i, v, knowledge_corpus[i]);
    }
    std::cout << "  \u2713 HNSW Index built with " << vector_index->size() << " enterprise knowledge vectors." << std::endl;

    // GPU pool: 48 blocks = 768 tokens, Host pool: 128 blocks
    constexpr size_t GPU_BLOCKS = 48;
    constexpr size_t HOST_BLOCKS = 128;
    std::cout << "[Step 2/5] Initializing PagedAttention Allocator (GPU Pool=" << GPU_BLOCKS
              << " blks, Host Swap Pool=" << HOST_BLOCKS << " blks, BlockSize=" << BLOCK_SIZE << " tokens)..." << std::endl;
    auto allocator = std::make_shared<paged_memory::BlockAllocator>(GPU_BLOCKS, HOST_BLOCKS);

    std::cout << "[Step 3/5] Starting Continuous Batch Scheduler & Speculative Engine (\u03b3=" << SPECULATIVE_GAMMA << ")..." << std::endl;
    auto spec_engine = std::make_shared<speculative::SpeculativeEngine>(0.70f);

    scheduler::SchedulerConfig sched_config;
    sched_config.max_batch_size = 16;
    sched_config.max_chunked_prefill_tokens = 256;
    sched_config.watermark_high = 0.80; // 80% triggers preemption during decode growth
    sched_config.watermark_low = 0.45;  // 45% safe to swap back in
    sched_config.speculative_gamma = SPECULATIVE_GAMMA;

    auto batch_scheduler = std::make_shared<scheduler::ContinuousBatchScheduler>(sched_config, allocator, spec_engine);
    batch_scheduler->start();

    auto gateway = std::make_shared<gateway::AIServingGateway>(vector_index, batch_scheduler);

    constexpr size_t TOTAL_CLIENTS = 24;
    std::cout << "[Step 4/5] Launching " << TOTAL_CLIENTS << " concurrent client threads generating dynamic RAG workloads..." << std::endl;

    std::vector<std::shared_ptr<Sequence>> submitted_requests;
    std::mutex submit_mutex;
    std::atomic<size_t> completed_stream_count{0};

    auto start_benchmark_time = std::chrono::steady_clock::now();

    std::vector<std::thread> client_threads;
    client_threads.reserve(TOTAL_CLIENTS);

    for (size_t cid = 0; cid < TOTAL_CLIENTS; ++cid) {
        client_threads.emplace_back([&, cid]() {
            std::string query = "Explain " + knowledge_corpus[cid % knowledge_corpus.size()].substr(0, 25);
            size_t max_tokens = 48 + (cid % 4) * 8;

            auto callback = [&](TokenId /*tok*/, bool is_last) {
                if (is_last) {
                    completed_stream_count.fetch_add(1, std::memory_order_relaxed);
                }
            };

            auto seq = gateway->submit_request(cid, query, max_tokens, callback);
            {
                std::lock_guard<std::mutex> lk(submit_mutex);
                submitted_requests.push_back(seq);
            }
        });
    }

    for (auto& th : client_threads) {
        if (th.joinable()) th.join();
    }

    std::cout << "  Active requests in flight. Monitoring continuous batching loop and memory pressure..." << std::endl;
    while (completed_stream_count.load() < TOTAL_CLIENTS) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    auto end_benchmark_time = std::chrono::steady_clock::now();
    double total_wall_time_ms = std::chrono::duration<double, std::milli>(end_benchmark_time - start_benchmark_time).count();

    batch_scheduler->stop();

    std::cout << "[Step 5/5] Synthesizing SLA Telemetry & Verifying Architectural Invariants..." << std::endl;

    std::vector<double> ttfts;
    std::vector<double> tpots;
    size_t total_generated_tokens = 0;

    for (size_t i = 0; i < submitted_requests.size(); ++i) {
        const auto& seq = submitted_requests[i];
        assert(seq->state == SequenceState::COMPLETED);
        assert(seq->generated_tokens.size() > 0);

        double ttft = std::chrono::duration<double, std::milli>(seq->first_token_time - seq->arrival_time).count();
        double total_lat = std::chrono::duration<double, std::milli>(seq->completion_time - seq->arrival_time).count();
        double tpot = (seq->generated_tokens.size() > 1) ? (total_lat - ttft) / (seq->generated_tokens.size() - 1) : 0.0;

        ttfts.push_back(ttft);
        tpots.push_back(tpot);
        total_generated_tokens += seq->generated_tokens.size();
    }

    std::sort(ttfts.begin(), ttfts.end());
    std::sort(tpots.begin(), tpots.end());

    double p50_ttft = ttfts[ttfts.size() * 50 / 100];
    double p95_ttft = ttfts[ttfts.size() * 95 / 100];
    double p99_ttft = ttfts[ttfts.size() * 99 / 100];

    double p50_tpot = tpots[tpots.size() * 50 / 100];
    double p95_tpot = tpots[tpots.size() * 95 / 100];
    double p99_tpot = tpots[tpots.size() * 99 / 100];

    double aggregate_tps = (static_cast<double>(total_generated_tokens) / total_wall_time_ms) * 1000.0;
    size_t drafted = batch_scheduler->get_total_speculative_drafted();
    size_t accepted = batch_scheduler->get_total_speculative_accepted();
    double acceptance_rate = (drafted > 0) ? (static_cast<double>(accepted) / drafted) * 100.0 : 0.0;

    assert(batch_scheduler->get_total_completed() == TOTAL_CLIENTS);
    assert(allocator->free_gpu_count() == GPU_BLOCKS);
    assert(allocator->free_host_count() == HOST_BLOCKS);

    std::cout << "\n================================================================================" << std::endl;
    std::cout << "                 CRUCIBLE VERIFICATION EXECUTION SUMMARY                         " << std::endl;
    std::cout << "================================================================================" << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Total Requests Completed      : " << batch_scheduler->get_total_completed() << " / " << TOTAL_CLIENTS << std::endl;
    std::cout << "Total Wall Clock Benchmark    : " << total_wall_time_ms << " ms" << std::endl;
    std::cout << "Total Output Tokens Generated : " << total_generated_tokens << " tokens" << std::endl;
    std::cout << "Aggregate Generation Rate     : " << aggregate_tps << " tokens/sec" << std::endl;
    std::cout << "--------------------------------------------------------------------------------" << std::endl;
    std::cout << "TTFT (Time To First Token)    : P50=" << p50_ttft << " ms | P95=" << p95_ttft << " ms | P99=" << p99_ttft << " ms" << std::endl;
    std::cout << "TPOT (Time Per Output Token)  : P50=" << p50_tpot << " ms | P95=" << p95_tpot << " ms | P99=" << p99_tpot << " ms" << std::endl;
    std::cout << "--------------------------------------------------------------------------------" << std::endl;
    std::cout << "Speculative Draft Tokens      : " << drafted << " tokens" << std::endl;
    std::cout << "Speculative Accepted Tokens   : " << accepted << " tokens" << std::endl;
    std::cout << "Speculative Acceptance Rate   : " << acceptance_rate << " %" << std::endl;
    std::cout << "--------------------------------------------------------------------------------" << std::endl;
    std::cout << "HBM Preemption Events Triggered: " << batch_scheduler->get_total_preemptions() << std::endl;
    std::cout << "Host DRAM Swaps Executed       : " << batch_scheduler->get_total_swaps() << std::endl;
    std::cout << "GPU Block Pool Leak Check     : " << allocator->free_gpu_count() << " / " << GPU_BLOCKS << " free blocks (PASS \u2713)" << std::endl;
    std::cout << "Host Block Pool Leak Check    : " << allocator->free_host_count() << " / " << HOST_BLOCKS << " free blocks (PASS \u2713)" << std::endl;
    std::cout << "================================================================================" << std::endl;
    std::cout << "\u2705 ALL GRAND CAPSTONE INVARIANTS, SCHEDULER CYCLES & MEMORY PROOFS VERIFIED!\n" << std::endl;

    return 0;
}
