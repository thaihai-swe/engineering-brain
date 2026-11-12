/**
 * ====================================================================================================
 * DAY 57: HIGH-THROUGHPUT LLM SERVING, KV-CACHE PHYSICS & PAGEDATTENTION VIRTUAL MEMORY
 * Companion Production Lab: Modern C++20 Virtual Memory KV-Cache Allocator & PagedAttention Engine
 *
 * Compiles cleanly with:
 *   clang++ -std=c++20 -O3 -pthread -Wall -Wextra -pedantic \
 *           day_57_paged_attention_kv_cache_allocator.cpp -o paged_attn_sim
 * ====================================================================================================
 */

#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <unordered_map>
#include <deque>
#include <mutex>
#include <shared_mutex>
#include <atomic>
#include <cmath>
#include <cassert>
#include <cstring>
#include <chrono>
#include <thread>
#include <numeric>
#include <iomanip>
#include <algorithm>
#include <random>

namespace llm_vm {

// ====================================================================================================
// SECTION 1: ARCHITECTURAL HARDWARE SPECIFICATION & MODEL CONFIGURATION
// ====================================================================================================

/**
 * @brief LLM Serving Architecture Configuration.
 * Models multi-head / grouped-query attention (GQA) parameters and physical page sizes.
 */
struct ModelConfig {
    uint32_t num_layers{4};          // Simulated transformer layer count
    uint32_t num_heads{8};           // Query heads
    uint32_t num_kv_heads{2};        // Key/Value heads (GQA factor = 4:1)
    uint32_t head_dim{64};           // Dimensionality per head
    uint32_t block_size{16};         // Page size: tokens per physical memory block
    
    // Exact KV bytes per token slot across all layers
    [[nodiscard]] size_t bytes_per_token() const noexcept {
        // 2 (Key + Value) * num_layers * num_kv_heads * head_dim * sizeof(float)
        return 2ULL * num_layers * num_kv_heads * head_dim * sizeof(float);
    }

    // Exact memory footprint of a single physical block
    [[nodiscard]] size_t bytes_per_block() const noexcept {
        return block_size * bytes_per_token();
    }
};

constexpr uint32_t INVALID_BLOCK_ID = 0xFFFFFFFF;

// ====================================================================================================
// SECTION 2: PHYSICAL MEMORY BLOCK POOL (SIMULATED GPU HBM & HOST DRAM)
// ====================================================================================================

/**
 * @brief Physical Memory Block Pool managing discrete, fixed-size pages of KV-cache memory.
 * Emulates high-bandwidth memory (HBM) layout in vLLM / TensorRT-LLM.
 */
class PhysicalBlockPool {
public:
    enum class MemoryTier {
        GPU_HBM,
        HOST_DRAM
    };

    struct BlockMetadata {
        uint32_t physical_id{INVALID_BLOCK_ID};
        std::atomic<int32_t> ref_count{0};
        uint64_t last_accessed_ns{0};

        BlockMetadata() = default;

        BlockMetadata(const BlockMetadata& other)
            : physical_id(other.physical_id),
              ref_count(other.ref_count.load(std::memory_order_relaxed)),
              last_accessed_ns(other.last_accessed_ns) {}

        BlockMetadata& operator=(const BlockMetadata& other) {
            if (this != &other) {
                physical_id = other.physical_id;
                ref_count.store(other.ref_count.load(std::memory_order_relaxed), std::memory_order_relaxed);
                last_accessed_ns = other.last_accessed_ns;
            }
            return *this;
        }

        BlockMetadata(BlockMetadata&& other) noexcept
            : physical_id(other.physical_id),
              ref_count(other.ref_count.load(std::memory_order_relaxed)),
              last_accessed_ns(other.last_accessed_ns) {}

        BlockMetadata& operator=(BlockMetadata&& other) noexcept {
            if (this != &other) {
                physical_id = other.physical_id;
                ref_count.store(other.ref_count.load(std::memory_order_relaxed), std::memory_order_relaxed);
                last_accessed_ns = other.last_accessed_ns;
            }
            return *this;
        }
    };

    PhysicalBlockPool(std::string pool_name, MemoryTier tier, uint32_t total_blocks, const ModelConfig& config)
        : pool_name_(std::move(pool_name)),
          tier_(tier),
          total_blocks_(total_blocks),
          config_(config),
          block_bytes_(config.bytes_per_block()),
          metadata_(total_blocks),
          storage_(static_cast<size_t>(total_blocks) * block_bytes_, 0)
    {
        free_list_.reserve(total_blocks_);
        for (uint32_t i = 0; i < total_blocks_; ++i) {
            uint32_t id = total_blocks_ - 1 - i; // LIFO order
            metadata_[id].physical_id = id;
            metadata_[id].ref_count.store(0, std::memory_order_relaxed);
            free_list_.push_back(id);
        }
    }

    // Non-copyable, non-movable for hardware pointer stability
    PhysicalBlockPool(const PhysicalBlockPool&) = delete;
    PhysicalBlockPool& operator=(const PhysicalBlockPool&) = delete;

    /**
     * @brief Allocates a physical block from the free list.
     * @return Physical block ID, or INVALID_BLOCK_ID if out of memory.
     */
    [[nodiscard]] uint32_t allocate_block() {
        std::lock_guard<std::mutex> lock(pool_mutex_);
        if (free_list_.empty()) {
            return INVALID_BLOCK_ID;
        }
        uint32_t block_id = free_list_.back();
        free_list_.pop_back();

        auto& meta = metadata_[block_id];
        meta.ref_count.store(1, std::memory_order_release);
        meta.last_accessed_ns = current_time_ns();
        allocated_count_.fetch_add(1, std::memory_order_relaxed);

        return block_id;
    }

    /**
     * @brief Decrements reference count and frees block if count reaches 0.
     * @return True if block was actually returned to the free list.
     */
    bool release_block(uint32_t block_id) {
        if (block_id >= total_blocks_) {
            return false;
        }

        auto& meta = metadata_[block_id];
        int32_t prev_ref = meta.ref_count.fetch_sub(1, std::memory_order_acq_rel);
        
        if (prev_ref <= 0) {
            std::cerr << "CRITICAL ERROR: Double-free or underflow on block " << block_id << std::endl;
            std::abort();
        }

        if (prev_ref == 1) {
            // Ref count hit zero: recycle block
            std::lock_guard<std::mutex> lock(pool_mutex_);
            free_list_.push_back(block_id);
            allocated_count_.fetch_sub(1, std::memory_order_relaxed);
            return true;
        }
        return false;
    }

    /**
     * @brief Increments the reference count of an active block (for CoW sharing).
     */
    void add_ref(uint32_t block_id) {
        assert(block_id < total_blocks_);
        metadata_[block_id].ref_count.fetch_add(1, std::memory_order_acq_rel);
    }

    [[nodiscard]] int32_t get_ref_count(uint32_t block_id) const noexcept {
        assert(block_id < total_blocks_);
        return metadata_[block_id].ref_count.load(std::memory_order_acquire);
    }

    /**
     * @brief Deep-copies KV data from source block to destination block (Copy-on-Write).
     */
    void copy_block_data(uint32_t src_block_id, uint32_t dst_block_id) {
        assert(src_block_id < total_blocks_ && dst_block_id < total_blocks_);
        const uint8_t* src_ptr = get_block_raw_ptr(src_block_id);
        uint8_t* dst_ptr = get_block_raw_ptr(dst_block_id);
        std::memcpy(dst_ptr, src_ptr, block_bytes_);
    }

    /**
     * @brief Writes Key and Value tensors for a single token slot in a given physical block.
     */
    void write_token_kv(uint32_t block_id, uint32_t slot_idx, uint32_t layer_idx,
                        const float* key_data, const float* val_data) {
        assert(block_id < total_blocks_);
        assert(slot_idx < config_.block_size);
        assert(layer_idx < config_.num_layers);

        float* slot_k = get_k_ptr(block_id, slot_idx, layer_idx);
        float* slot_v = get_v_ptr(block_id, slot_idx, layer_idx);

        size_t kv_floats = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        std::memcpy(slot_k, key_data, kv_floats * sizeof(float));
        std::memcpy(slot_v, val_data, kv_floats * sizeof(float));

        metadata_[block_id].last_accessed_ns = current_time_ns();
    }

    /**
     * @brief Reads Key and Value tensors for a single token slot.
     */
    void read_token_kv(uint32_t block_id, uint32_t slot_idx, uint32_t layer_idx,
                       float* key_out, float* val_out) const {
        assert(block_id < total_blocks_);
        assert(slot_idx < config_.block_size);
        assert(layer_idx < config_.num_layers);

        const float* slot_k = get_k_ptr(block_id, slot_idx, layer_idx);
        const float* slot_v = get_v_ptr(block_id, slot_idx, layer_idx);

        size_t kv_floats = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        std::memcpy(key_out, slot_k, kv_floats * sizeof(float));
        std::memcpy(val_out, slot_v, kv_floats * sizeof(float));
    }

    [[nodiscard]] size_t free_blocks() const noexcept {
        std::lock_guard<std::mutex> lock(pool_mutex_);
        return free_list_.size();
    }

    [[nodiscard]] size_t allocated_blocks() const noexcept {
        return allocated_count_.load(std::memory_order_relaxed);
    }

    [[nodiscard]] size_t total_blocks() const noexcept { return total_blocks_; }
    [[nodiscard]] size_t block_bytes() const noexcept { return block_bytes_; }
    [[nodiscard]] const std::string& name() const noexcept { return pool_name_; }
    [[nodiscard]] MemoryTier tier() const noexcept { return tier_; }

    [[nodiscard]] uint8_t* get_block_raw_ptr(uint32_t block_id) {
        return storage_.data() + (static_cast<size_t>(block_id) * block_bytes_);
    }

    [[nodiscard]] const uint8_t* get_block_raw_ptr(uint32_t block_id) const {
        return storage_.data() + (static_cast<size_t>(block_id) * block_bytes_);
    }

private:
    [[nodiscard]] static uint64_t current_time_ns() noexcept {
        return static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    [[nodiscard]] float* get_k_ptr(uint32_t block_id, uint32_t slot_idx, uint32_t layer_idx) {
        size_t kv_floats_per_slot = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        size_t layer_floats = 2ULL * kv_floats_per_slot; // K and V
        size_t slot_offset_floats = static_cast<size_t>(slot_idx) * config_.num_layers * layer_floats;
        size_t layer_offset_floats = static_cast<size_t>(layer_idx) * layer_floats;
        
        auto* base_float = reinterpret_cast<float*>(get_block_raw_ptr(block_id));
        return base_float + slot_offset_floats + layer_offset_floats;
    }

    [[nodiscard]] const float* get_k_ptr(uint32_t block_id, uint32_t slot_idx, uint32_t layer_idx) const {
        size_t kv_floats_per_slot = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        size_t layer_floats = 2ULL * kv_floats_per_slot;
        size_t slot_offset_floats = static_cast<size_t>(slot_idx) * config_.num_layers * layer_floats;
        size_t layer_offset_floats = static_cast<size_t>(layer_idx) * layer_floats;
        
        const auto* base_float = reinterpret_cast<const float*>(get_block_raw_ptr(block_id));
        return base_float + slot_offset_floats + layer_offset_floats;
    }

    [[nodiscard]] float* get_v_ptr(uint32_t block_id, uint32_t slot_idx, uint32_t layer_idx) {
        size_t kv_floats_per_slot = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        return get_k_ptr(block_id, slot_idx, layer_idx) + kv_floats_per_slot;
    }

    [[nodiscard]] const float* get_v_ptr(uint32_t block_id, uint32_t slot_idx, uint32_t layer_idx) const {
        size_t kv_floats_per_slot = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        return get_k_ptr(block_id, slot_idx, layer_idx) + kv_floats_per_slot;
    }

    std::string pool_name_;
    MemoryTier tier_;
    uint32_t total_blocks_;
    ModelConfig config_;
    size_t block_bytes_;

    mutable std::mutex pool_mutex_;
    std::vector<uint32_t> free_list_;
    std::vector<BlockMetadata> metadata_;
    std::atomic<size_t> allocated_count_{0};
    std::vector<uint8_t> storage_;
};

// ====================================================================================================
// SECTION 3: LOGICAL BLOCK TABLE & SEQUENCE ABSTRACTION
// ====================================================================================================

/**
 * @brief Logical sequence state maintaining virtual-to-physical block translations.
 * Mimics virtual address translation (page table) in modern OS virtual memory architectures.
 */
class Sequence {
public:
    enum class Status {
        WAITING,
        RUNNING,
        SWAPPED_OUT,
        FINISHED
    };

    Sequence(uint64_t seq_id, uint32_t block_size)
        : seq_id_(seq_id), block_size_(block_size), status_(Status::WAITING) {}

    [[nodiscard]] uint64_t seq_id() const noexcept { return seq_id_; }
    [[nodiscard]] size_t token_count() const noexcept { return token_count_; }
    [[nodiscard]] Status status() const noexcept { return status_; }
    void set_status(Status s) noexcept { status_ = s; }

    [[nodiscard]] const std::vector<uint32_t>& block_table() const noexcept { return block_table_; }
    std::vector<uint32_t>& block_table() noexcept { return block_table_; }

    [[nodiscard]] size_t num_logical_blocks() const noexcept {
        return block_table_.size();
    }

    /**
     * @brief Computes physical address lookup for a token at position `token_pos`.
     * @return std::pair<physical_block_id, slot_offset_in_block>
     */
    [[nodiscard]] std::pair<uint32_t, uint32_t> translate_token_position(size_t token_pos) const {
        if (token_pos >= token_count_) {
            throw std::out_of_range("Token position exceeds sequence length.");
        }
        size_t logical_block = token_pos / block_size_;
        uint32_t slot = static_cast<uint32_t>(token_pos % block_size_);
        assert(logical_block < block_table_.size());
        return {block_table_[logical_block], slot};
    }

    void record_token_append() noexcept {
        token_count_++;
    }

    void set_token_count(size_t count) noexcept {
        token_count_ = count;
    }

private:
    uint64_t seq_id_;
    uint32_t block_size_;
    size_t token_count_{0};
    Status status_;
    std::vector<uint32_t> block_table_; // logical_block_id -> physical_block_id
};

// ====================================================================================================
// SECTION 4: PAGEDATTENTION ENGINE & COPY-ON-WRITE VIRTUAL MEMORY MANAGER
// ====================================================================================================

/**
 * @brief High-Throughput KV-Cache Manager orchestrating Logical Block Tables,
 * Reference Counting, Copy-on-Write (CoW) forks, and Memory Defragmentation.
 */
class PagedKVCacheManager {
public:
    PagedKVCacheManager(ModelConfig config, uint32_t gpu_blocks, uint32_t cpu_blocks)
        : config_(config),
          gpu_pool_("GPU_HBM_Pool", PhysicalBlockPool::MemoryTier::GPU_HBM, gpu_blocks, config),
          cpu_pool_("Host_DRAM_Pool", PhysicalBlockPool::MemoryTier::HOST_DRAM, cpu_blocks, config) {}

    /**
     * @brief Allocates an empty sequence.
     */
    uint64_t create_sequence(uint64_t seq_id) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        if (sequences_.contains(seq_id)) {
            throw std::invalid_argument("Sequence ID already exists.");
        }
        auto seq = std::make_shared<Sequence>(seq_id, config_.block_size);
        seq->set_status(Sequence::Status::RUNNING);
        sequences_[seq_id] = seq;
        return seq_id;
    }

    /**
     * @brief Ingests an initial prompt of tokens (Prefill Phase).
     * Allocates required physical blocks in batch.
     */
    bool append_prompt_tokens(uint64_t seq_id, size_t prompt_length,
                              const std::vector<std::vector<float>>& prompt_keys,
                              const std::vector<std::vector<float>>& prompt_values) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(seq_id);
        if (it == sequences_.end()) return false;

        auto seq = it->second;
        size_t required_blocks = (prompt_length + config_.block_size - 1) / config_.block_size;

        if (gpu_pool_.free_blocks() < required_blocks) {
            return false; // Out of memory for prefill
        }

        for (size_t i = 0; i < required_blocks; ++i) {
            uint32_t physical_block = gpu_pool_.allocate_block();
            assert(physical_block != INVALID_BLOCK_ID);
            seq->block_table().push_back(physical_block);
        }

        // Populate prompt activations across layers
        for (size_t t = 0; t < prompt_length; ++t) {
            size_t logical_block = t / config_.block_size;
            uint32_t slot = static_cast<uint32_t>(t % config_.block_size);
            uint32_t phys_block = seq->block_table()[logical_block];

            for (uint32_t l = 0; l < config_.num_layers; ++l) {
                gpu_pool_.write_token_kv(phys_block, slot, l,
                                         prompt_keys[t].data(),
                                         prompt_values[t].data());
            }
            seq->record_token_append();
        }
        return true;
    }

    /**
     * @brief Appends a single newly generated token during Autoregressive Decoding.
     * Implements Copy-on-Write (CoW) if the target block is shared by multiple sequences.
     */
    bool append_token(uint64_t seq_id, const std::vector<float>& key_data, const std::vector<float>& val_data) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(seq_id);
        if (it == sequences_.end()) return false;

        auto seq = it->second;
        size_t current_len = seq->token_count();
        size_t logical_block = current_len / config_.block_size;
        uint32_t slot = static_cast<uint32_t>(current_len % config_.block_size);

        // Case 1: Sequence needs a brand-new block
        if (logical_block >= seq->block_table().size()) {
            uint32_t new_phys = gpu_pool_.allocate_block();
            if (new_phys == INVALID_BLOCK_ID) {
                return false; // Out of GPU memory (HBM exhaustion)
            }
            seq->block_table().push_back(new_phys);
        }

        uint32_t target_phys = seq->block_table()[logical_block];

        // Case 2: Copy-on-Write (CoW) Trigger.
        // If the current block is shared with parent/sibling branches (ref_count > 1),
        // we must clone the block to maintain isolation before mutating the new slot!
        if (gpu_pool_.get_ref_count(target_phys) > 1) {
            uint32_t fresh_phys = gpu_pool_.allocate_block();
            if (fresh_phys == INVALID_BLOCK_ID) {
                return false; // OOM during CoW clone
            }

            // Clone previous tokens in this block
            gpu_pool_.copy_block_data(target_phys, fresh_phys);

            // Relink logical block table to fresh block
            seq->block_table()[logical_block] = fresh_phys;

            // Decrement shared reference on the old physical block
            gpu_pool_.release_block(target_phys);

            target_phys = fresh_phys;
            cow_events_count_.fetch_add(1, std::memory_order_relaxed);
        }

        // Write activation data for all layers
        for (uint32_t l = 0; l < config_.num_layers; ++l) {
            gpu_pool_.write_token_kv(target_phys, slot, l, key_data.data(), val_data.data());
        }

        seq->record_token_append();
        return true;
    }

    /**
     * @brief Forks a sequence into a child sequence (Parallel Sampling / Beam Search).
     * Achieves zero-copy instant branching by incrementing reference counts on all physical pages!
     */
    bool fork_sequence(uint64_t parent_seq_id, uint64_t child_seq_id) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(parent_seq_id);
        if (it == sequences_.end() || sequences_.contains(child_seq_id)) {
            return false;
        }

        auto parent = it->second;
        auto child = std::make_shared<Sequence>(child_seq_id, config_.block_size);
        child->set_status(Sequence::Status::RUNNING);
        child->set_token_count(parent->token_count());

        // Zero-copy reference sharing
        child->block_table() = parent->block_table();
        for (uint32_t phys_block : child->block_table()) {
            gpu_pool_.add_ref(phys_block);
        }

        sequences_[child_seq_id] = child;
        return true;
    }

    /**
     * @brief Terminates sequence and returns unshared physical blocks to the free list.
     */
    bool free_sequence(uint64_t seq_id) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(seq_id);
        if (it == sequences_.end()) return false;

        auto seq = it->second;
        for (uint32_t phys_block : seq->block_table()) {
            gpu_pool_.release_block(phys_block);
        }
        seq->block_table().clear();
        seq->set_status(Sequence::Status::FINISHED);
        sequences_.erase(it);
        return true;
    }

    /**
     * @brief Swaps out all GPU blocks of a sequence to host DRAM (Preemption / Thrashing Defense).
     */
    bool swap_out_sequence(uint64_t seq_id) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(seq_id);
        if (it == sequences_.end()) return false;

        auto seq = it->second;
        if (seq->status() != Sequence::Status::RUNNING) return false;

        size_t num_blocks = seq->block_table().size();
        if (cpu_pool_.free_blocks() < num_blocks) {
            return false; // Host DRAM exhausted as well
        }

        std::vector<uint32_t> cpu_blocks;
        cpu_blocks.reserve(num_blocks);

        for (uint32_t gpu_block : seq->block_table()) {
            uint32_t cpu_block = cpu_pool_.allocate_block();
            assert(cpu_block != INVALID_BLOCK_ID);

            // Copy data over PCIe bus simulation
            const uint8_t* gpu_src = gpu_pool_.get_block_raw_ptr(gpu_block);
            uint8_t* cpu_dst = cpu_pool_.get_block_raw_ptr(cpu_block);
            std::memcpy(cpu_dst, gpu_src, config_.bytes_per_block());

            gpu_pool_.release_block(gpu_block);
            cpu_blocks.push_back(cpu_block);
        }

        seq->block_table() = std::move(cpu_blocks);
        seq->set_status(Sequence::Status::SWAPPED_OUT);
        return true;
    }

    /**
     * @brief Swaps back a sequence from Host DRAM to GPU HBM.
     */
    bool swap_in_sequence(uint64_t seq_id) {
        std::unique_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(seq_id);
        if (it == sequences_.end()) return false;

        auto seq = it->second;
        if (seq->status() != Sequence::Status::SWAPPED_OUT) return false;

        size_t num_blocks = seq->block_table().size();
        if (gpu_pool_.free_blocks() < num_blocks) {
            return false; // Cannot swap in: GPU still congested
        }

        std::vector<uint32_t> gpu_blocks;
        gpu_blocks.reserve(num_blocks);

        for (uint32_t cpu_block : seq->block_table()) {
            uint32_t gpu_block = gpu_pool_.allocate_block();
            assert(gpu_block != INVALID_BLOCK_ID);

            const uint8_t* cpu_src = cpu_pool_.get_block_raw_ptr(cpu_block);
            uint8_t* gpu_dst = gpu_pool_.get_block_raw_ptr(gpu_block);
            std::memcpy(gpu_dst, cpu_src, config_.bytes_per_block());

            cpu_pool_.release_block(cpu_block);
            gpu_blocks.push_back(gpu_block);
        }

        seq->block_table() = std::move(gpu_blocks);
        seq->set_status(Sequence::Status::RUNNING);
        return true;
    }

    /**
     * @brief Computes PagedAttention for a query against all past tokens in a sequence.
     * Demonstrates gathering non-contiguous physical pages into seamless attention calculations!
     */
    [[nodiscard]] std::vector<float> compute_paged_attention(uint64_t seq_id, uint32_t layer_idx,
                                                             const std::vector<float>& query_vec) const {
        std::shared_lock<std::shared_mutex> lock(manager_mutex_);
        auto it = sequences_.find(seq_id);
        if (it == sequences_.end()) {
            throw std::runtime_error("Sequence not found.");
        }

        const auto& seq = it->second;
        size_t seq_len = seq->token_count();
        if (seq_len == 0) return {};

        size_t kv_dim = static_cast<size_t>(config_.num_kv_heads) * config_.head_dim;
        assert(query_vec.size() == kv_dim);

        std::vector<float> scores(seq_len, 0.0f);
        std::vector<float> temp_k(kv_dim);
        std::vector<float> temp_v(kv_dim);
        float scale = 1.0f / std::sqrt(static_cast<float>(config_.head_dim));

        // Step 1: Gather keys through logical page table and compute Q * K^T / sqrt(d)
        for (size_t t = 0; t < seq_len; ++t) {
            auto [phys_block, slot] = seq->translate_token_position(t);
            gpu_pool_.read_token_kv(phys_block, slot, layer_idx, temp_k.data(), temp_v.data());

            float dot_prod = 0.0f;
            for (size_t d = 0; d < kv_dim; ++d) {
                dot_prod += query_vec[d] * temp_k[d];
            }
            scores[t] = dot_prod * scale;
        }

        // Step 2: Numerically stable Softmax
        float max_score = *std::max_element(scores.begin(), scores.end());
        float sum_exp = 0.0f;
        for (size_t t = 0; t < seq_len; ++t) {
            scores[t] = std::exp(scores[t] - max_score);
            sum_exp += scores[t];
        }
        for (size_t t = 0; t < seq_len; ++t) {
            scores[t] /= sum_exp;
        }

        // Step 3: Compute weighted sum over Values: O = sum(P_t * V_t)
        std::vector<float> output(kv_dim, 0.0f);
        for (size_t t = 0; t < seq_len; ++t) {
            auto [phys_block, slot] = seq->translate_token_position(t);
            gpu_pool_.read_token_kv(phys_block, slot, layer_idx, temp_k.data(), temp_v.data());

            float weight = scores[t];
            for (size_t d = 0; d < kv_dim; ++d) {
                output[d] += weight * temp_v[d];
            }
        }
        return output;
    }

    // ================================================================================================
    // MEMORY AUDITING & FRAGMENTATION METRICS
    // ================================================================================================

    struct MemoryAuditStats {
        size_t total_gpu_blocks{0};
        size_t allocated_gpu_blocks{0};
        size_t free_gpu_blocks{0};
        size_t total_active_sequences{0};
        size_t total_tokens_stored{0};
        size_t useful_memory_bytes{0};
        size_t physical_memory_bytes{0};
        double internal_fragmentation_pct{0.0};
        double external_fragmentation_pct{0.0}; // Always 0% in PagedAttention!
        size_t cow_fork_events{0};
        
        // Counterfactual Contiguous Allocator Comparison
        size_t contiguous_reserved_bytes{0};
        double contiguous_waste_pct{0.0};
    };

    [[nodiscard]] MemoryAuditStats audit_memory(size_t simulated_max_seq_len = 2048) const {
        std::shared_lock<std::shared_mutex> lock(manager_mutex_);
        MemoryAuditStats stats;

        stats.total_gpu_blocks = gpu_pool_.total_blocks();
        stats.allocated_gpu_blocks = gpu_pool_.allocated_blocks();
        stats.free_gpu_blocks = gpu_pool_.free_blocks();
        stats.total_active_sequences = sequences_.size();
        stats.cow_fork_events = cow_events_count_.load(std::memory_order_relaxed);

        size_t total_tokens = 0;
        for (const auto& [_, seq] : sequences_) {
            if (seq->status() == Sequence::Status::RUNNING) {
                total_tokens += seq->token_count();
            }
        }
        stats.total_tokens_stored = total_tokens;

        stats.useful_memory_bytes = total_tokens * config_.bytes_per_token();
        stats.physical_memory_bytes = stats.allocated_gpu_blocks * config_.bytes_per_block();

        if (stats.physical_memory_bytes > 0) {
            size_t wasted_bytes = stats.physical_memory_bytes - stats.useful_memory_bytes;
            stats.internal_fragmentation_pct = (static_cast<double>(wasted_bytes) / 
                                                static_cast<double>(stats.physical_memory_bytes)) * 100.0;
        } else {
            stats.internal_fragmentation_pct = 0.0;
        }

        stats.external_fragmentation_pct = 0.0; // PagedAttention has zero external fragmentation

        // Compare with contiguous static reservation of max_seq_len
        stats.contiguous_reserved_bytes = stats.total_active_sequences * 
                                          simulated_max_seq_len * config_.bytes_per_token();
        if (stats.contiguous_reserved_bytes > 0) {
            size_t contig_wasted = stats.contiguous_reserved_bytes - stats.useful_memory_bytes;
            stats.contiguous_waste_pct = (static_cast<double>(contig_wasted) / 
                                          static_cast<double>(stats.contiguous_reserved_bytes)) * 100.0;
        }

        return stats;
    }

private:
    ModelConfig config_;
    PhysicalBlockPool gpu_pool_;
    PhysicalBlockPool cpu_pool_;

    mutable std::shared_mutex manager_mutex_;
    std::unordered_map<uint64_t, std::shared_ptr<Sequence>> sequences_;
    std::atomic<size_t> cow_events_count_{0};
};

} // namespace llm_vm

// ====================================================================================================
// SECTION 5: COMPREHENSIVE VERIFICATION & STRESS TEST HARNESS
// ====================================================================================================

using namespace llm_vm;

void print_banner(const std::string& title) {
    std::cout << "\n================================================================================\n";
    std::cout << "  " << title << "\n";
    std::cout << "================================================================================\n";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    print_banner("DAY 57 PRODUCTION LAB: PAGEDATTENTION KV-CACHE VIRTUAL MEMORY SIMULATOR");

    // Configure model: 4 layers, 8 query heads, 2 KV heads, 64 head dim, 16 tokens/block
    ModelConfig config{
        .num_layers = 4,
        .num_heads = 8,
        .num_kv_heads = 2,
        .head_dim = 64,
        .block_size = 16
    };

    size_t bytes_token = config.bytes_per_token();
    size_t bytes_block = config.bytes_per_block();

    std::cout << "[CONFIG] Layers: " << config.num_layers 
              << " | Heads: " << config.num_heads 
              << " | KV Heads (GQA): " << config.num_kv_heads 
              << " | Head Dim: " << config.head_dim << "\n";
    std::cout << "[CONFIG] Page Size: " << config.block_size << " tokens\n";
    std::cout << "[CONFIG] Bytes / Token: " << bytes_token << " bytes\n";
    std::cout << "[CONFIG] Bytes / Page:  " << bytes_block << " bytes (" 
              << static_cast<double>(bytes_block) / 1024.0 << " KiB)\n";

    // Allocate 128 GPU blocks (~1 MiB virtual HBM) and 128 CPU blocks
    PagedKVCacheManager manager(config, 128, 128);

    // ------------------------------------------------------------------------------------------------
    // TEST 1: Prefill & Linear Generation across Block Boundaries
    // ------------------------------------------------------------------------------------------------
    print_banner("TEST 1: Incremental Token Append & Physical Block Allocation");
    uint64_t seq1 = 1001;
    manager.create_sequence(seq1);

    size_t kv_dim = static_cast<size_t>(config.num_kv_heads) * config.head_dim;
    std::vector<float> sample_k(kv_dim, 1.25f);
    std::vector<float> sample_v(kv_dim, 0.75f);

    std::cout << "Appending 35 tokens to Sequence " << seq1 << " (Block Size = 16)...\n";
    for (size_t i = 0; i < 35; ++i) {
        sample_k[0] = static_cast<float>(i + 1) * 0.1f;
        sample_v[0] = static_cast<float>(i + 1) * 0.2f;
        bool ok = manager.append_token(seq1, sample_k, sample_v);
        assert(ok);
    }

    auto stats1 = manager.audit_memory();
    std::cout << "-> Tokens Appended: 35\n";
    std::cout << "-> Required Physical Blocks: ceil(35 / 16) = " << stats1.allocated_gpu_blocks << "\n";
    std::cout << "-> Useful Memory: " << stats1.useful_memory_bytes << " bytes\n";
    std::cout << "-> Physical Allocated: " << stats1.physical_memory_bytes << " bytes\n";
    std::cout << "-> Internal Fragmentation: " << std::fixed << std::setprecision(2) 
              << stats1.internal_fragmentation_pct << "% (Only tail block slots are unfilled)\n";
    std::cout << "-> External Fragmentation: " << stats1.external_fragmentation_pct << "% (Paged Memory has ZERO external frag!)\n";
    assert(stats1.allocated_gpu_blocks == 3);

    // ------------------------------------------------------------------------------------------------
    // TEST 2: Copy-on-Write (CoW) Zero-Copy Branching for Parallel Sampling
    // ------------------------------------------------------------------------------------------------
    print_banner("TEST 2: Copy-on-Write (CoW) Fork for Parallel Beam Search");
    uint64_t child_seq = 1002;
    std::cout << "Forking Sequence " << seq1 << " into Sequence " << child_seq << "...\n";
    bool forked = manager.fork_sequence(seq1, child_seq);
    assert(forked);

    auto stats2 = manager.audit_memory();
    std::cout << "-> Post-Fork GPU Blocks in Use: " << stats2.allocated_gpu_blocks 
              << " (Expected 3, as physical pages are shared via reference counting)\n";
    assert(stats2.allocated_gpu_blocks == 3);

    std::cout << "Appending 1 new divergent token to Child Sequence " << child_seq << "...\n";
    std::vector<float> child_k(kv_dim, 9.99f);
    std::vector<float> child_v(kv_dim, 8.88f);
    bool append_child = manager.append_token(child_seq, child_k, child_v);
    assert(append_child);

    auto stats3 = manager.audit_memory();
    std::cout << "-> Post-Mutation GPU Blocks in Use: " << stats3.allocated_gpu_blocks 
              << " (Expected 4: CoW cloned the active block for the child)\n";
    std::cout << "-> Total CoW Clone Events Triggered: " << stats3.cow_fork_events << "\n";
    assert(stats3.allocated_gpu_blocks == 4);
    assert(stats3.cow_fork_events == 1);

    // ------------------------------------------------------------------------------------------------
    // TEST 3: PagedAttention Kernel Execution & Mathematical Invariance
    // ------------------------------------------------------------------------------------------------
    print_banner("TEST 3: PagedAttention Kernel Computation across Non-Contiguous Pages");
    std::vector<float> query_vec(kv_dim, 0.5f);
    auto attn_output = manager.compute_paged_attention(seq1, 0, query_vec);
    std::cout << "Attention Output Vector Dimension: " << attn_output.size() << "\n";
    std::cout << "First 4 Attention Elements: [";
    for (size_t i = 0; i < std::min<size_t>(4, attn_output.size()); ++i) {
        std::cout << attn_output[i] << (i + 1 < std::min<size_t>(4, attn_output.size()) ? ", " : "");
    }
    std::cout << "]\n";
    assert(!attn_output.empty());

    // ------------------------------------------------------------------------------------------------
    // TEST 4: Preemption via Host DRAM Swap-Out & Swap-In
    // ------------------------------------------------------------------------------------------------
    print_banner("TEST 4: Preemption & Host DRAM Swapping Mechanics");
    std::cout << "Swapping out Parent Sequence " << seq1 << " to Host DRAM...\n";
    bool swapped_out = manager.swap_out_sequence(seq1);
    assert(swapped_out);

    auto stats_swap = manager.audit_memory();
    std::cout << "-> GPU Blocks after swap-out: " << stats_swap.allocated_gpu_blocks << "\n";

    std::cout << "Swapping back Parent Sequence " << seq1 << " into GPU HBM...\n";
    bool swapped_in = manager.swap_in_sequence(seq1);
    assert(swapped_in);

    auto stats_swap_in = manager.audit_memory();
    std::cout << "-> GPU Blocks after swap-in: " << stats_swap_in.allocated_gpu_blocks << "\n";

    // ------------------------------------------------------------------------------------------------
    // TEST 5: Contiguous vs Paged Memory Fragmentation Crucible
    // ------------------------------------------------------------------------------------------------
    print_banner("TEST 5: Contiguous Static Reservation vs PagedAttention Memory Waste");
    std::cout << std::left << std::setw(28) << "Metric" 
              << std::setw(25) << "PagedAttention" 
              << std::setw(25) << "Contiguous Static Alloc" << "\n";
    std::cout << std::string(78, '-') << "\n";

    auto stats_final = manager.audit_memory(2048);
    std::cout << std::left << std::setw(28) << "Total Tokens Stored"
              << std::setw(25) << stats_final.total_tokens_stored
              << std::setw(25) << stats_final.total_tokens_stored << "\n";

    std::cout << std::left << std::setw(28) << "Actual Memory Allocated"
              << std::setw(25) << (std::to_string(stats_final.physical_memory_bytes) + " B")
              << std::setw(25) << (std::to_string(stats_final.contiguous_reserved_bytes) + " B") << "\n";

    std::cout << std::left << std::setw(28) << "Wasted Memory Fraction"
              << std::setw(25) << (std::to_string(stats_final.internal_fragmentation_pct).substr(0, 5) + " %")
              << std::setw(25) << (std::to_string(stats_final.contiguous_waste_pct).substr(0, 5) + " %") << "\n";

    std::cout << std::left << std::setw(28) << "External Fragmentation"
              << std::setw(25) << "0.00 % (Paging)"
              << std::setw(25) << "High (Variable Lengths)" << "\n";

    // ------------------------------------------------------------------------------------------------
    // TEST 6: Multi-Threaded Concurrent Inference Decode Workers
    // ------------------------------------------------------------------------------------------------
    print_banner("TEST 6: Multi-Threaded Concurrent Worker Stress Test");
    constexpr int NUM_WORKERS = 8;
    constexpr int TOKENS_PER_WORKER = 20;
    std::vector<std::thread> workers;
    workers.reserve(NUM_WORKERS);

    std::atomic<int> successful_tokens{0};

    for (int w = 0; w < NUM_WORKERS; ++w) {
        uint64_t worker_seq_id = 2000 + w;
        manager.create_sequence(worker_seq_id);

        workers.emplace_back([&manager, worker_seq_id, &successful_tokens, kv_dim]() {
            std::vector<float> tk(kv_dim, 0.42f);
            std::vector<float> tv(kv_dim, 0.84f);
            for (int step = 0; step < TOKENS_PER_WORKER; ++step) {
                if (manager.append_token(worker_seq_id, tk, tv)) {
                    successful_tokens.fetch_add(1, std::memory_order_relaxed);
                }
                std::this_thread::yield();
            }
        });
    }

    for (auto& t : workers) {
        t.join();
    }

    std::cout << "Concurrent Worker Threads Joined Successfully.\n";
    std::cout << "Total Concurrent Tokens Allocated: " << successful_tokens.load() 
              << " / " << (NUM_WORKERS * TOKENS_PER_WORKER) << "\n";

    // Clean up
    for (int w = 0; w < NUM_WORKERS; ++w) {
        manager.free_sequence(2000 + w);
    }
    manager.free_sequence(seq1);
    manager.free_sequence(child_seq);

    auto clean_stats = manager.audit_memory();
    std::cout << "Active GPU Blocks after Cleanup: " << clean_stats.allocated_gpu_blocks << " (Expected 0)\n";
    assert(clean_stats.allocated_gpu_blocks == 0);

    print_banner("ALL PAGEDATTENTION PRODUCTION TESTS PASSED WITH ZERO LEAKS");
    return 0;
}
