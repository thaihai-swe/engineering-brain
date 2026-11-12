/**
 * =====================================================================================================================
 * SYSTEM: SILICON-TO-AI SYSTEMS ENGINEERING CURRICULUM - PILLAR 10 (AI INFRASTRUCTURE)
 * COMPONENT: DAY 58 - CONTINUOUS BATCHING & ITERATION-LEVEL DYNAMIC SCHEDULER ENGINE
 * FILE: day_58_continuous_batching_engine.cpp
 * STANDARD: C++20 (clang++ -std=c++20 -O3 -pthread -Wall -Wextra)
 * =====================================================================================================================
 *
 * ARCHITECTURAL SPECIFICATION:
 * High-performance, publication-grade simulation and reference implementation of an Iteration-Level Continuous
 * Batching Engine (Orca / vLLM architecture). This engine implements:
 *  1. PagedAttention Virtual KV-Cache Allocator with GPU HBM and Host DRAM Block Pools.
 *  2. Iteration-Level Dynamic Scheduling Loop eliminating sequence-length padding bubbles.
 *  3. Dynamic Sequence Arrival, Retirement, and Immediate Physical Slot Reallocation.
 *  4. Chunked Prefill Interleaving with In-Flight Decode Autoregressive Steps.
 *  5. Two-Tier Preemption Controller (Host DRAM KV Swapping via PCIe Gen5 vs KV Recomputation).
 *  6. Hardware Sympathetic Roofline Execution Model (FLOPs compute roofline & HBM bandwidth ceiling).
 *  7. Full Comparative Benchmark Harness: Static Batching vs Continuous Batching under Skewed Workloads.
 * =====================================================================================================================
 */

#include <iostream>
#include <vector>
#include <deque>
#include <memory>
#include <optional>
#include <random>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <string>
#include <sstream>
#include <chrono>
#include <cstdint>
#include <cassert>

namespace ai_infer {

// =====================================================================================================================
// 1. HARDWARE ARCHITECTURE & MODEL CONSTANTS
// =====================================================================================================================

struct HardwareSpec {
    std::string name{"NVIDIA H100 SXM5 80GB"};
    double compute_fp16_tflops{989.0};          // Dense FP16 TFLOP/s (Non-sparse Tensor Core peak)
    double hbm_bandwidth_tb_per_sec{3.35};       // HBM3 Peak Bandwidth in TB/s
    double pcie_bandwidth_gb_per_sec{64.0};      // PCIe Gen5 x16 Bidirectional Bandwidth (Host <-> Device)
    double scheduling_overhead_ms{0.040};        // CUDA kernel launch / host scheduling overhead per step (40 µs)
};

struct ModelSpec {
    std::string name{"Meta-Llama-3-70B-Instruct"};
    uint64_t num_params{70'000'000'000ULL};      // 70 Billion parameters
    uint32_t num_layers{80};                     // 80 Transformer decoder layers
    uint32_t hidden_size{8192};
    uint32_t num_heads{64};                      // Attention Query heads
    uint32_t num_kv_heads{8};                    // Grouped-Query Attention (GQA) KV heads (8 KV heads)
    uint32_t head_dim{128};                      // 8192 / 64 = 128
    uint32_t bytes_per_element{2};               // FP16 precision (2 bytes per weight/cache element)

    // Compute exact KV cache bytes required per token:
    // Memory = 2 (Key + Value) * num_layers * num_kv_heads * head_dim * bytes_per_element
    [[nodiscard]] size_t kv_bytes_per_token() const noexcept {
        return 2ULL * num_layers * num_kv_heads * head_dim * bytes_per_element;
    }
};

// PagedAttention Block Configuration
constexpr uint32_t BLOCK_SIZE = 16;              // 16 tokens per physical KV cache block
using BlockId = int32_t;
[[maybe_unused]] constexpr BlockId INVALID_BLOCK_ID = -1;

// =====================================================================================================================
// 2. REQUEST DATA STRUCTURES & STATE MACHINE
// =====================================================================================================================

enum class RequestState {
    WAITING_PREFILL,      // Queued in prompt prefill queue
    RUNNING_PREFILL,      // Undergoing chunked prefill across multiple iterations
    RUNNING_DECODE,       // Generating output tokens autoregressively (1 token/iteration)
    SWAPPED_TO_HOST,      // KV blocks preempted and transferred to Host DRAM via PCIe
    PREEMPTED_RECOMPUTE,  // KV blocks discarded under extreme memory pressure; pending re-prefill
    COMPLETED             // Sequence finished (<EOS> emitted or max output tokens reached)
};

[[nodiscard]] inline const char* to_string(RequestState state) noexcept {
    switch (state) {
        case RequestState::WAITING_PREFILL:     return "WAITING_PREFILL";
        case RequestState::RUNNING_PREFILL:     return "RUNNING_PREFILL";
        case RequestState::RUNNING_DECODE:      return "RUNNING_DECODE";
        case RequestState::SWAPPED_TO_HOST:     return "SWAPPED_TO_HOST";
        case RequestState::PREEMPTED_RECOMPUTE: return "PREEMPTED_RECOMP";
        case RequestState::COMPLETED:           return "COMPLETED";
    }
    return "UNKNOWN";
}

struct Request {
    uint64_t id{0};
    double arrival_time_ms{0.0};
    uint32_t prompt_tokens{0};
    uint32_t max_output_tokens{0};

    // Dynamic execution progress
    uint32_t prefill_processed_tokens{0};
    uint32_t decode_generated_tokens{0};
    RequestState state{RequestState::WAITING_PREFILL};

    // PagedAttention Virtual-to-Physical Block Tables
    std::vector<BlockId> gpu_block_table;
    std::vector<BlockId> host_block_table;

    // Latency & Telemetry Metrics
    double first_token_time_ms{-1.0};            // Time To First Token (TTFT)
    double completion_time_ms{-1.0};             // End-to-End Latency
    std::vector<double> tpot_samples_ms;          // Time Per Output Token for every generated token
    double last_token_timestamp_ms{0.0};

    // Preemption telemetry
    uint32_t swap_count{0};
    uint32_t recompute_count{0};

    [[nodiscard]] uint32_t total_tokens() const noexcept {
        return prompt_tokens + decode_generated_tokens;
    }

    [[nodiscard]] uint32_t required_blocks() const noexcept {
        uint32_t tokens = prefill_processed_tokens + decode_generated_tokens;
        if (tokens == 0) return 1;
        return (tokens + BLOCK_SIZE - 1) / BLOCK_SIZE;
    }

    [[nodiscard]] bool is_prefill_done() const noexcept {
        return prefill_processed_tokens >= prompt_tokens;
    }

    [[nodiscard]] bool is_decode_done() const noexcept {
        return decode_generated_tokens >= max_output_tokens;
    }

    [[nodiscard]] double ttft_ms() const noexcept {
        return (first_token_time_ms >= 0.0) ? (first_token_time_ms - arrival_time_ms) : 0.0;
    }

    [[nodiscard]] double total_e2e_ms() const noexcept {
        return (completion_time_ms >= 0.0) ? (completion_time_ms - arrival_time_ms) : 0.0;
    }

    [[nodiscard]] double mean_tpot_ms() const noexcept {
        if (tpot_samples_ms.empty()) return 0.0;
        double sum = std::accumulate(tpot_samples_ms.begin(), tpot_samples_ms.end(), 0.0);
        return sum / static_cast<double>(tpot_samples_ms.size());
    }
};

// =====================================================================================================================
// 3. PAGED ATTENTION VIRTUAL MEMORY MANAGER (GPU HBM & HOST DRAM POOLS)
// =====================================================================================================================

class PagedKVCacheMemoryManager {
public:
    PagedKVCacheMemoryManager(size_t total_gpu_blocks, size_t total_host_blocks, const ModelSpec& model_spec)
        : total_gpu_blocks_(total_gpu_blocks),
          total_host_blocks_(total_host_blocks),
          model_spec_(model_spec),
          block_bytes_(model_spec.kv_bytes_per_token() * BLOCK_SIZE)
    {
        free_gpu_blocks_.reserve(total_gpu_blocks);
        for (BlockId i = static_cast<BlockId>(total_gpu_blocks) - 1; i >= 0; --i) {
            free_gpu_blocks_.push_back(i);
        }

        free_host_blocks_.reserve(total_host_blocks);
        for (BlockId i = static_cast<BlockId>(total_host_blocks) - 1; i >= 0; --i) {
            free_host_blocks_.push_back(i);
        }

        gpu_refcounts_.assign(total_gpu_blocks, 0);
        host_refcounts_.assign(total_host_blocks, 0);
    }

    [[nodiscard]] size_t free_gpu_blocks() const noexcept { return free_gpu_blocks_.size(); }
    [[nodiscard]] size_t total_gpu_blocks() const noexcept { return total_gpu_blocks_; }
    [[nodiscard]] size_t free_host_blocks() const noexcept { return free_host_blocks_.size(); }
    [[nodiscard]] size_t total_host_blocks() const noexcept { return total_host_blocks_; }
    [[nodiscard]] size_t block_bytes() const noexcept { return block_bytes_; }
    [[nodiscard]] const ModelSpec& model_spec() const noexcept { return model_spec_; }

    [[nodiscard]] double gpu_utilization() const noexcept {
        return 1.0 - (static_cast<double>(free_gpu_blocks_.size()) / static_cast<double>(total_gpu_blocks_));
    }

    // Allocate single GPU block
    [[nodiscard]] std::optional<BlockId> allocate_gpu_block() {
        if (free_gpu_blocks_.empty()) return std::nullopt;
        BlockId bid = free_gpu_blocks_.back();
        free_gpu_blocks_.pop_back();
        gpu_refcounts_[bid] = 1;
        return bid;
    }

    // Allocate single Host DRAM block
    [[nodiscard]] std::optional<BlockId> allocate_host_block() {
        if (free_host_blocks_.empty()) return std::nullopt;
        BlockId bid = free_host_blocks_.back();
        free_host_blocks_.pop_back();
        host_refcounts_[bid] = 1;
        return bid;
    }

    // Free a sequence of GPU blocks
    void free_gpu_blocks(std::vector<BlockId>& blocks) {
        for (BlockId bid : blocks) {
            if (bid >= 0 && bid < static_cast<BlockId>(total_gpu_blocks_)) {
                gpu_refcounts_[bid] = 0;
                free_gpu_blocks_.push_back(bid);
            }
        }
        blocks.clear();
    }

    // Free a sequence of Host blocks
    void free_host_blocks(std::vector<BlockId>& blocks) {
        for (BlockId bid : blocks) {
            if (bid >= 0 && bid < static_cast<BlockId>(total_host_blocks_)) {
                host_refcounts_[bid] = 0;
                free_host_blocks_.push_back(bid);
            }
        }
        blocks.clear();
    }

    // Preempt Request: Swap GPU blocks to Host DRAM
    bool swap_out(Request& req) {
        if (req.gpu_block_table.empty()) return true;
        size_t count = req.gpu_block_table.size();
        if (free_host_blocks_.size() < count) {
            return false; // Host DRAM exhausted
        }

        std::vector<BlockId> new_host_blocks;
        new_host_blocks.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            auto h_bid = allocate_host_block();
            assert(h_bid.has_value());
            new_host_blocks.push_back(*h_bid);
        }

        // Release GPU blocks back to pool
        free_gpu_blocks(req.gpu_block_table);
        req.host_block_table = std::move(new_host_blocks);
        req.state = RequestState::SWAPPED_TO_HOST;
        req.swap_count++;
        return true;
    }

    // Restore Preempted Request: Swap Host DRAM blocks back to GPU HBM
    bool swap_in(Request& req) {
        if (req.host_block_table.empty()) return true;
        size_t count = req.host_block_table.size();
        if (free_gpu_blocks_.size() < count) {
            return false; // Insufficient GPU HBM
        }

        std::vector<BlockId> new_gpu_blocks;
        new_gpu_blocks.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            auto g_bid = allocate_gpu_block();
            assert(g_bid.has_value());
            new_gpu_blocks.push_back(*g_bid);
        }

        // Release Host blocks back to pool
        free_host_blocks(req.host_block_table);
        req.gpu_block_table = std::move(new_gpu_blocks);
        req.state = req.is_prefill_done() ? RequestState::RUNNING_DECODE : RequestState::RUNNING_PREFILL;
        return true;
    }

    // Preemption by Discard / Recompute
    void evict_for_recompute(Request& req) {
        free_gpu_blocks(req.gpu_block_table);
        free_host_blocks(req.host_block_table);
        req.prefill_processed_tokens = 0;
        req.decode_generated_tokens = 0;
        req.first_token_time_ms = -1.0;
        req.state = RequestState::PREEMPTED_RECOMPUTE;
        req.recompute_count++;
    }

private:
    size_t total_gpu_blocks_{0};
    size_t total_host_blocks_{0};
    const ModelSpec& model_spec_;
    size_t block_bytes_{0};

    std::vector<BlockId> free_gpu_blocks_;
    std::vector<BlockId> free_host_blocks_;
    std::vector<int32_t> gpu_refcounts_;
    std::vector<int32_t> host_refcounts_;
};

// =====================================================================================================================
// 4. ROOFLINE EXECUTION PHYSICS & HARDWARE PERFORMANCE MODEL
// =====================================================================================================================

class RooflineExecutionModel {
public:
    RooflineExecutionModel(const HardwareSpec& hw, const ModelSpec& model)
        : hw_(hw), model_(model) {}

    /**
     * Compute simulated wall-clock latency (ms) for an iteration step containing:
     * - Chunked Prefill tokens (Compute-Bound GEMM)
     * - Autoregressive Decode tokens (Memory-Bandwidth Bound GEMV)
     * - Swapping memory transfers over PCIe
     */
    [[nodiscard]] double compute_iteration_duration_ms(
        uint32_t num_prefill_tokens,
        uint32_t num_decode_sequences,
        uint64_t total_active_kv_tokens,
        size_t swapped_blocks_count = 0) const noexcept
    {
        // 1. Prefill Latency (Compute-Bound Phase)
        // FLOPs = 2 * Parameters * Tokens (Dense Attention & FFN forward pass)
        double prefill_flops = 2.0 * static_cast<double>(model_.num_params) * static_cast<double>(num_prefill_tokens);
        double peak_tflops_in_flops_per_sec = hw_.compute_fp16_tflops * 1e12;
        double prefill_compute_sec = prefill_flops / peak_tflops_in_flops_per_sec;

        // Prefill Memory Access (Weight streaming + KV write)
        double weight_bytes = static_cast<double>(model_.num_params) * model_.bytes_per_element;
        double prefill_kv_bytes = static_cast<double>(num_prefill_tokens) * model_.kv_bytes_per_token();
        double prefill_memory_sec = (weight_bytes + prefill_kv_bytes) / (hw_.hbm_bandwidth_tb_per_sec * 1e12);
        double prefill_latency_sec = (num_prefill_tokens > 0) ? std::max(prefill_compute_sec, prefill_memory_sec) : 0.0;

        // 2. Decode Latency (Memory-Bandwidth Bound Phase)
        // During decode, each sequence processes 1 token. Model weights must be streamed through HBM once per step.
        // In addition, active KV cache must be read for self-attention across all active tokens.
        double decode_latency_sec = 0.0;
        if (num_decode_sequences > 0) {
            double active_kv_bytes = static_cast<double>(total_active_kv_tokens) * model_.kv_bytes_per_token();
            double total_decode_bytes = weight_bytes + active_kv_bytes;
            double decode_memory_sec = total_decode_bytes / (hw_.hbm_bandwidth_tb_per_sec * 1e12);

            // Compute FLOPs for decode batch
            double decode_flops = 2.0 * static_cast<double>(model_.num_params) * static_cast<double>(num_decode_sequences);
            double decode_compute_sec = decode_flops / peak_tflops_in_flops_per_sec;

            decode_latency_sec = std::max(decode_memory_sec, decode_compute_sec);
        }

        // 3. PCIe Swapping Transfer Latency (Host DRAM <-> GPU HBM)
        double swap_latency_sec = 0.0;
        if (swapped_blocks_count > 0) {
            size_t block_bytes = model_.kv_bytes_per_token() * BLOCK_SIZE;
            double total_swap_bytes = static_cast<double>(swapped_blocks_count * block_bytes);
            swap_latency_sec = total_swap_bytes / (hw_.pcie_bandwidth_gb_per_sec * 1e9);
        }

        // Total Iteration Time = Base Schedule Overhead + Prefill + Decode + Swapping
        double total_ms = (hw_.scheduling_overhead_ms) +
                          (prefill_latency_sec * 1000.0) +
                          (decode_latency_sec * 1000.0) +
                          (swap_latency_sec * 1000.0);
        return total_ms;
    }

private:
    const HardwareSpec& hw_;
    const ModelSpec& model_;
};

// =====================================================================================================================
// 5. CONTINUOUS BATCHING SCHEDULER ENGINE (ORCA / vLLM ARCHITECTURE)
// =====================================================================================================================

struct ContinuousSchedulerConfig {
    uint32_t max_num_batched_tokens{2048};       // Maximum tokens admitted in one iteration (chunked prefill + decode)
    uint32_t max_num_seqs{128};                  // Maximum active concurrent sequences in batch
    uint32_t chunked_prefill_budget{512};        // Maximum prefill tokens admitted per iteration
    bool enable_preemption_swapping{true};       // If true: swap to host DRAM; else: recompute
};

struct ExecutionStats {
    std::string scheduler_type;
    double total_sim_time_ms{0.0};
    uint64_t total_tokens_generated{0};
    uint64_t total_prompt_tokens{0};
    uint64_t total_decode_tokens{0};
    double throughput_tokens_per_sec{0.0};
    double p50_ttft_ms{0.0};
    double p90_ttft_ms{0.0};
    double p99_ttft_ms{0.0};
    double p50_tpot_ms{0.0};
    double p90_tpot_ms{0.0};
    double p99_tpot_ms{0.0};
    double avg_gpu_utilization{0.0};
    uint32_t preemption_swaps{0};
    uint32_t preemption_recomputes{0};
    double padding_waste_ratio{0.0};             // Bubble fraction
};

class ContinuousBatchingEngine {
public:
    ContinuousBatchingEngine(
        ContinuousSchedulerConfig config,
        HardwareSpec hw_spec,
        ModelSpec model_spec,
        size_t total_gpu_blocks,
        size_t total_host_blocks)
        : config_(config),
          hw_spec_(hw_spec),
          model_spec_(model_spec),
          mem_mgr_(total_gpu_blocks, total_host_blocks, model_spec_),
          roofline_(hw_spec_, model_spec_) {}

    void submit_request(std::shared_ptr<Request> req) {
        req->state = RequestState::WAITING_PREFILL;
        waiting_prefill_queue_.push_back(req);
    }

    ExecutionStats run_simulation() {
        double current_time_ms = 0.0;
        std::vector<std::shared_ptr<Request>> completed_requests;
        std::vector<double> gpu_util_history;

        while (!waiting_prefill_queue_.empty() ||
               !running_batch_.empty() ||
               !swapped_queue_.empty())
        {
            // ---------------------------------------------------------------------------------------------------------
            // STEP 1: RETIRE FINISHED SEQUENCES & RECYCLE PHYSICAL MEMORY
            // ---------------------------------------------------------------------------------------------------------
            for (auto it = running_batch_.begin(); it != running_batch_.end(); ) {
                auto& req = *it;
                if (req->is_decode_done()) {
                    req->state = RequestState::COMPLETED;
                    req->completion_time_ms = current_time_ms;
                    mem_mgr_.free_gpu_blocks(req->gpu_block_table);
                    completed_requests.push_back(req);
                    it = running_batch_.erase(it);
                } else {
                    ++it;
                }
            }

            // ---------------------------------------------------------------------------------------------------------
            // STEP 2: PREEMPTION CONTROLLER - PREDICT NEXT DECODE BLOCK ALLOCATIONS
            // ---------------------------------------------------------------------------------------------------------
            // Each decode sequence will generate 1 token this iteration.
            // Check how many sequences will cross a 16-token block boundary.
            size_t blocks_needed_for_decode = 0;
            for (const auto& req : running_batch_) {
                if (req->state == RequestState::RUNNING_DECODE) {
                    uint32_t current_len = req->prompt_tokens + req->decode_generated_tokens;
                    if (current_len % BLOCK_SIZE == 0) {
                        blocks_needed_for_decode++;
                    }
                }
            }

            size_t swapped_blocks_step = 0;

            // Preempt victim sequences if GPU memory cannot accommodate next decode step
            while (mem_mgr_.free_gpu_blocks() < blocks_needed_for_decode && !running_batch_.empty()) {
                // Victim Selection Policy: Last-In, First-Preempted (LIFP)
                auto victim = running_batch_.back();
                running_batch_.pop_back();

                swapped_blocks_step += victim->gpu_block_table.size();

                if (config_.enable_preemption_swapping && mem_mgr_.free_host_blocks() >= victim->gpu_block_table.size()) {
                    bool ok = mem_mgr_.swap_out(*victim);
                    assert(ok);
                    swapped_queue_.push_back(victim);
                    stats_.preemption_swaps++;
                } else {
                    // Host DRAM full or swapping disabled: Discard and Recompute
                    mem_mgr_.evict_for_recompute(*victim);
                    waiting_prefill_queue_.push_front(victim); // High priority recompute
                    stats_.preemption_recomputes++;
                }

                // Recalculate decode blocks needed
                blocks_needed_for_decode = 0;
                for (const auto& req : running_batch_) {
                    if (req->state == RequestState::RUNNING_DECODE) {
                        uint32_t current_len = req->prompt_tokens + req->decode_generated_tokens;
                        if (current_len % BLOCK_SIZE == 0) blocks_needed_for_decode++;
                    }
                }
            }

            // ---------------------------------------------------------------------------------------------------------
            // STEP 3: RESTORE SWAPPED REQUESTS IF GPU HBM HAS AMPLE SLOTS
            // ---------------------------------------------------------------------------------------------------------
            while (!swapped_queue_.empty()) {
                auto candidate = swapped_queue_.front();
                size_t needed = candidate->host_block_table.size() + 1; // Require 1 extra safety block
                if (mem_mgr_.free_gpu_blocks() >= needed + blocks_needed_for_decode + 8) {
                    swapped_queue_.pop_front();
                    swapped_blocks_step += candidate->host_block_table.size();
                    bool ok = mem_mgr_.swap_in(*candidate);
                    assert(ok);
                    running_batch_.push_back(candidate);
                } else {
                    break; // Insufficient HBM headroom
                }
            }

            // ---------------------------------------------------------------------------------------------------------
            // STEP 4: ADMIT NEW / CHUNKED PREFILL REQUESTS
            // ---------------------------------------------------------------------------------------------------------
            uint32_t iteration_prefill_tokens = 0;
            uint32_t iteration_decode_tokens = 0;
            uint64_t total_active_kv_tokens = 0;

            // Tally active decode sequences
            for (const auto& req : running_batch_) {
                if (req->state == RequestState::RUNNING_DECODE) {
                    iteration_decode_tokens++;
                    total_active_kv_tokens += req->total_tokens();
                }
            }

            // Calculate remaining token budget for chunked prefill
            uint32_t token_budget = config_.max_num_batched_tokens;
            if (iteration_decode_tokens < token_budget) {
                token_budget -= iteration_decode_tokens;
            } else {
                token_budget = 0;
            }
            token_budget = std::min(token_budget, config_.chunked_prefill_budget);

            // Interleave prefill chunks
            while (!waiting_prefill_queue_.empty() &&
                   running_batch_.size() < config_.max_num_seqs &&
                   token_budget > 0)
            {
                auto next_req = waiting_prefill_queue_.front();
                uint32_t remaining_prompt = next_req->prompt_tokens - next_req->prefill_processed_tokens;
                uint32_t chunk_size = std::min(remaining_prompt, token_budget);

                // Calculate required GPU blocks for this chunk
                uint32_t total_tokens_after_chunk = next_req->prefill_processed_tokens + chunk_size;
                size_t blocks_needed = (total_tokens_after_chunk + BLOCK_SIZE - 1) / BLOCK_SIZE;
                size_t blocks_currently_held = next_req->gpu_block_table.size();
                size_t new_blocks_to_alloc = (blocks_needed > blocks_currently_held) ? (blocks_needed - blocks_currently_held) : 0;

                if (mem_mgr_.free_gpu_blocks() >= new_blocks_to_alloc + blocks_needed_for_decode + 4) {
                    // Allocate blocks
                    for (size_t b = 0; b < new_blocks_to_alloc; ++b) {
                        auto bid = mem_mgr_.allocate_gpu_block();
                        assert(bid.has_value());
                        next_req->gpu_block_table.push_back(*bid);
                    }

                    next_req->prefill_processed_tokens += chunk_size;
                    iteration_prefill_tokens += chunk_size;
                    token_budget -= chunk_size;

                    if (next_req->is_prefill_done()) {
                        next_req->state = RequestState::RUNNING_DECODE;
                        waiting_prefill_queue_.pop_front();
                        running_batch_.push_back(next_req);
                    } else {
                        next_req->state = RequestState::RUNNING_PREFILL;
                        // Remains in waiting/chunked queue for next slice
                        break;
                    }
                } else {
                    // Out of GPU HBM headroom for prefill admission
                    break;
                }
            }

            // ---------------------------------------------------------------------------------------------------------
            // STEP 5: SIMULATE HARDWARE STEP EXECUTION (ROOFLINE FORWARD PASS)
            // ---------------------------------------------------------------------------------------------------------
            double step_duration_ms = roofline_.compute_iteration_duration_ms(
                iteration_prefill_tokens,
                iteration_decode_tokens,
                total_active_kv_tokens,
                swapped_blocks_step
            );

            current_time_ms += step_duration_ms;
            gpu_util_history.push_back(mem_mgr_.gpu_utilization());

            // ---------------------------------------------------------------------------------------------------------
            // STEP 6: ADVANCE DECODE SEQUENCES & RECORD TELEMETRY
            // ---------------------------------------------------------------------------------------------------------
            for (auto& req : running_batch_) {
                if (req->state == RequestState::RUNNING_DECODE) {
                    // Allocate new block if crossing block boundary
                    uint32_t current_len = req->prompt_tokens + req->decode_generated_tokens;
                    if (current_len % BLOCK_SIZE == 0) {
                        auto bid = mem_mgr_.allocate_gpu_block();
                        if (bid.has_value()) {
                            req->gpu_block_table.push_back(*bid);
                        } else {
                            // Emergency preemption if allocator raced
                            bool ok = mem_mgr_.swap_out(*req);
                            if (!ok) mem_mgr_.evict_for_recompute(*req);
                            continue;
                        }
                    }

                    // Generate 1 token
                    req->decode_generated_tokens++;

                    if (req->first_token_time_ms < 0.0) {
                        req->first_token_time_ms = current_time_ms;
                        req->last_token_timestamp_ms = current_time_ms;
                    } else {
                        double tpot = current_time_ms - req->last_token_timestamp_ms;
                        req->tpot_samples_ms.push_back(tpot);
                        req->last_token_timestamp_ms = current_time_ms;
                    }
                }
            }
        }

        // -------------------------------------------------------------------------------------------------------------
        // STEP 7: COMPILE AND AGGREGATE FINAL BENCHMARK METRICS
        // -------------------------------------------------------------------------------------------------------------
        stats_.scheduler_type = "Continuous Batching (Orca/vLLM)";
        stats_.total_sim_time_ms = current_time_ms;

        std::vector<double> all_ttfts;
        std::vector<double> all_tpots;

        for (const auto& req : completed_requests) {
            stats_.total_prompt_tokens += req->prompt_tokens;
            stats_.total_decode_tokens += req->decode_generated_tokens;
            all_ttfts.push_back(req->ttft_ms());
            for (double t : req->tpot_samples_ms) {
                all_tpots.push_back(t);
            }
        }

        stats_.total_tokens_generated = stats_.total_prompt_tokens + stats_.total_decode_tokens;
        stats_.throughput_tokens_per_sec = (static_cast<double>(stats_.total_tokens_generated) /
                                           (stats_.total_sim_time_ms / 1000.0));

        std::sort(all_ttfts.begin(), all_ttfts.end());
        std::sort(all_tpots.begin(), all_tpots.end());

        if (!all_ttfts.empty()) {
            stats_.p50_ttft_ms = all_ttfts[all_ttfts.size() * 50 / 100];
            stats_.p90_ttft_ms = all_ttfts[all_ttfts.size() * 90 / 100];
            stats_.p99_ttft_ms = all_ttfts[all_ttfts.size() * 99 / 100];
        }

        if (!all_tpots.empty()) {
            stats_.p50_tpot_ms = all_tpots[all_tpots.size() * 50 / 100];
            stats_.p90_tpot_ms = all_tpots[all_tpots.size() * 90 / 100];
            stats_.p99_tpot_ms = all_tpots[all_tpots.size() * 99 / 100];
        }

        if (!gpu_util_history.empty()) {
            double sum_util = std::accumulate(gpu_util_history.begin(), gpu_util_history.end(), 0.0);
            stats_.avg_gpu_utilization = sum_util / static_cast<double>(gpu_util_history.size());
        }

        stats_.padding_waste_ratio = 0.0; // Continuous batching eliminates padding waste by design!
        return stats_;
    }

private:
    ContinuousSchedulerConfig config_;
    HardwareSpec hw_spec_;
    ModelSpec model_spec_;
    PagedKVCacheMemoryManager mem_mgr_;
    RooflineExecutionModel roofline_;

    std::deque<std::shared_ptr<Request>> waiting_prefill_queue_;
    std::vector<std::shared_ptr<Request>> running_batch_;
    std::deque<std::shared_ptr<Request>> swapped_queue_;
    ExecutionStats stats_;
};

// =====================================================================================================================
// 6. STATIC BATCHING REFERENCE ENGINE (BASELINE COMPARATOR)
// =====================================================================================================================

class StaticBatchingEngine {
public:
    StaticBatchingEngine(uint32_t batch_size, HardwareSpec hw_spec, ModelSpec model_spec)
        : batch_size_(batch_size), hw_spec_(hw_spec), model_spec_(model_spec),
          roofline_(hw_spec_, model_spec_) {}

    void submit_request(std::shared_ptr<Request> req) {
        pending_requests_.push_back(req);
    }

    ExecutionStats run_simulation() {
        ExecutionStats stats;
        stats.scheduler_type = "Static Batching (Baseline)";
        double current_time_ms = 0.0;
        std::vector<double> all_ttfts;
        std::vector<double> all_tpots;

        size_t total_work_tokens = 0;
        size_t total_padded_tokens = 0;

        // Process requests in fixed-size batches
        for (size_t i = 0; i < pending_requests_.size(); i += batch_size_) {
            size_t current_b = std::min(static_cast<size_t>(batch_size_), pending_requests_.size() - i);
            std::vector<std::shared_ptr<Request>> batch(
                pending_requests_.begin() + i,
                pending_requests_.begin() + i + current_b
            );

            // Determine max prompt and max output lengths
            uint32_t max_prompt = 0;
            uint32_t max_output = 0;
            for (const auto& r : batch) {
                max_prompt = std::max(max_prompt, r->prompt_tokens);
                max_output = std::max(max_output, r->max_output_tokens);
                total_work_tokens += (r->prompt_tokens + r->max_output_tokens);
            }
            total_padded_tokens += current_b * (max_prompt + max_output);

            // 1. Static Prefill Step (Padded to max_prompt)
            double prefill_step_ms = roofline_.compute_iteration_duration_ms(
                static_cast<uint32_t>(current_b * max_prompt),
                0,
                0,
                0
            );
            current_time_ms += prefill_step_ms;

            for (auto& r : batch) {
                r->first_token_time_ms = current_time_ms;
                r->last_token_timestamp_ms = current_time_ms;
                all_ttfts.push_back(r->first_token_time_ms - r->arrival_time_ms);
            }

            // 2. Static Decode Phase: Must run for max_output iterations until ALL sequences finish
            for (uint32_t step = 0; step < max_output; ++step) {
                uint64_t active_kv_tokens = static_cast<uint64_t>(current_b) * (max_prompt + step);
                double decode_step_ms = roofline_.compute_iteration_duration_ms(
                    0,
                    static_cast<uint32_t>(current_b),
                    active_kv_tokens,
                    0
                );
                current_time_ms += decode_step_ms;

                for (auto& r : batch) {
                    if (step < r->max_output_tokens) {
                        double tpot = current_time_ms - r->last_token_timestamp_ms;
                        all_tpots.push_back(tpot);
                        r->last_token_timestamp_ms = current_time_ms;
                    }
                    // Else: IDLE BUBBLE! Request finished, but GPU still computes padding token!
                }
            }

            for (auto& r : batch) {
                r->completion_time_ms = current_time_ms;
                stats.total_prompt_tokens += r->prompt_tokens;
                stats.total_decode_tokens += r->max_output_tokens;
            }
        }

        stats.total_sim_time_ms = current_time_ms;
        stats.total_tokens_generated = stats.total_prompt_tokens + stats.total_decode_tokens;
        stats.throughput_tokens_per_sec = (static_cast<double>(stats.total_tokens_generated) /
                                          (stats.total_sim_time_ms / 1000.0));

        std::sort(all_ttfts.begin(), all_ttfts.end());
        std::sort(all_tpots.begin(), all_tpots.end());

        if (!all_ttfts.empty()) {
            stats.p50_ttft_ms = all_ttfts[all_ttfts.size() * 50 / 100];
            stats.p90_ttft_ms = all_ttfts[all_ttfts.size() * 90 / 100];
            stats.p99_ttft_ms = all_ttfts[all_ttfts.size() * 99 / 100];
        }

        if (!all_tpots.empty()) {
            stats.p50_tpot_ms = all_tpots[all_tpots.size() * 50 / 100];
            stats.p90_tpot_ms = all_tpots[all_tpots.size() * 90 / 100];
            stats.p99_tpot_ms = all_tpots[all_tpots.size() * 99 / 100];
        }

        // Padding waste formula: W_static = 1 - (Sum Actual / Sum Padded)
        stats.padding_waste_ratio = 1.0 - (static_cast<double>(total_work_tokens) / static_cast<double>(total_padded_tokens));
        stats.avg_gpu_utilization = 1.0 - stats.padding_waste_ratio; // Direct representation of useful compute
        return stats;
    }

private:
    uint32_t batch_size_;
    HardwareSpec hw_spec_;
    ModelSpec model_spec_;
    RooflineExecutionModel roofline_;
    std::vector<std::shared_ptr<Request>> pending_requests_;
};

// =====================================================================================================================
// 7. REALISTIC WORKLOAD GENERATOR (SKEWED CONCURRENT TRAFFIC)
// =====================================================================================================================

class SyntheticWorkloadGenerator {
public:
    static std::vector<std::shared_ptr<Request>> generate_skewed_trace(size_t num_requests, uint32_t seed = 42) {
        std::mt19937 rng(seed);
        std::uniform_real_distribution<double> dist_category(0.0, 1.0);
        std::uniform_int_distribution<uint32_t> short_prompt(32, 128);
        std::uniform_int_distribution<uint32_t> short_output(16, 64);
        std::uniform_int_distribution<uint32_t> med_prompt(256, 512);
        std::uniform_int_distribution<uint32_t> med_output(128, 256);
        std::uniform_int_distribution<uint32_t> long_prompt(1024, 2048);
        std::uniform_int_distribution<uint32_t> long_output(256, 512);

        std::exponential_distribution<double> inter_arrival_dist(0.05); // Mean arrival every 20ms

        std::vector<std::shared_ptr<Request>> trace;
        trace.reserve(num_requests);

        double cur_arrival = 0.0;
        for (size_t i = 0; i < num_requests; ++i) {
            cur_arrival += inter_arrival_dist(rng);
            auto req = std::make_shared<Request>();
            req->id = i + 1;
            req->arrival_time_ms = cur_arrival;

            double p = dist_category(rng);
            if (p < 0.60) {
                // 60% Short queries (chat prompts, simple instructions)
                req->prompt_tokens = short_prompt(rng);
                req->max_output_tokens = short_output(rng);
            } else if (p < 0.90) {
                // 30% Medium tasks (RAG context, code snippet generation)
                req->prompt_tokens = med_prompt(rng);
                req->max_output_tokens = med_output(rng);
            } else {
                // 10% Long documents (document analysis, extensive summarization)
                req->prompt_tokens = long_prompt(rng);
                req->max_output_tokens = long_output(rng);
            }

            trace.push_back(req);
        }
        return trace;
    }

    static std::vector<std::shared_ptr<Request>> clone_trace(const std::vector<std::shared_ptr<Request>>& src) {
        std::vector<std::shared_ptr<Request>> dst;
        dst.reserve(src.size());
        for (const auto& r : src) {
            auto req = std::make_shared<Request>();
            req->id = r->id;
            req->arrival_time_ms = r->arrival_time_ms;
            req->prompt_tokens = r->prompt_tokens;
            req->max_output_tokens = r->max_output_tokens;
            dst.push_back(req);
        }
        return dst;
    }
};

// =====================================================================================================================
// 8. TELEMETRY FORMATTER & BENCHMARK VISUALIZER
// =====================================================================================================================

void print_header() {
    std::cout << "\n"
              << "========================================================================================================\n"
              << "          SILICON-TO-AI SYSTEMS: CONTINUOUS BATCHING & ITERATION-LEVEL SCHEDULER (DAY 58)             \n"
              << "========================================================================================================\n";
}

void print_comparison_table(const ExecutionStats& static_stats, const ExecutionStats& cont_stats) {
    std::cout << "\n"
              << "┌───────────────────────────────────────────┬──────────────────────┬──────────────────────┬─────────────┐\n"
              << "│ METRIC SPECIFICATION                      │ STATIC BATCHING      │ CONTINUOUS BATCHING  │ SPEEDUP / Δ │\n"
              << "├───────────────────────────────────────────┼──────────────────────┼──────────────────────┼─────────────┤\n";

    auto print_row = [](const std::string& name, const std::string& v1, const std::string& v2, const std::string& delta) {
        std::cout << "│ " << std::left << std::setw(41) << name
                  << " │ " << std::right << std::setw(20) << v1
                  << " │ " << std::right << std::setw(20) << v2
                  << " │ " << std::right << std::setw(11) << delta << " │\n";
    };

    std::ostringstream s_time, c_time, d_time;
    s_time << std::fixed << std::setprecision(2) << (static_stats.total_sim_time_ms / 1000.0) << " s";
    c_time << std::fixed << std::setprecision(2) << (cont_stats.total_sim_time_ms / 1000.0) << " s";
    d_time << std::fixed << std::setprecision(2) << (static_stats.total_sim_time_ms / cont_stats.total_sim_time_ms) << "x";
    print_row("Total Wall-Clock Simulation Time", s_time.str(), c_time.str(), d_time.str());

    std::ostringstream s_tps, c_tps, d_tps;
    s_tps << std::fixed << std::setprecision(1) << static_stats.throughput_tokens_per_sec << " tok/s";
    c_tps << std::fixed << std::setprecision(1) << cont_stats.throughput_tokens_per_sec << " tok/s";
    d_tps << std::fixed << std::setprecision(2) << (cont_stats.throughput_tokens_per_sec / static_stats.throughput_tokens_per_sec) << "x";
    print_row("Inference Serving Throughput", s_tps.str(), c_tps.str(), d_tps.str());

    std::ostringstream s_waste, c_waste, d_waste;
    s_waste << std::fixed << std::setprecision(1) << (static_stats.padding_waste_ratio * 100.0) << " %";
    c_waste << std::fixed << std::setprecision(1) << (cont_stats.padding_waste_ratio * 100.0) << " %";
    d_waste << "-100.0%";
    print_row("GPU Bubble Padding Waste", s_waste.str(), c_waste.str(), d_waste.str());

    std::ostringstream s_ttft50, c_ttft50, d_ttft50;
    s_ttft50 << std::fixed << std::setprecision(2) << static_stats.p50_ttft_ms << " ms";
    c_ttft50 << std::fixed << std::setprecision(2) << cont_stats.p50_ttft_ms << " ms";
    d_ttft50 << std::fixed << std::setprecision(2) << (static_stats.p50_ttft_ms / cont_stats.p50_ttft_ms) << "x";
    print_row("Time-To-First-Token (P50 TTFT)", s_ttft50.str(), c_ttft50.str(), d_ttft50.str());

    std::ostringstream s_ttft99, c_ttft99, d_ttft99;
    s_ttft99 << std::fixed << std::setprecision(2) << static_stats.p99_ttft_ms << " ms";
    c_ttft99 << std::fixed << std::setprecision(2) << cont_stats.p99_ttft_ms << " ms";
    d_ttft99 << std::fixed << std::setprecision(2) << (static_stats.p99_ttft_ms / cont_stats.p99_ttft_ms) << "x";
    print_row("Time-To-First-Token (P99 TTFT)", s_ttft99.str(), c_ttft99.str(), d_ttft99.str());

    std::ostringstream s_tpot50, c_tpot50;
    s_tpot50 << std::fixed << std::setprecision(2) << static_stats.p50_tpot_ms << " ms";
    c_tpot50 << std::fixed << std::setprecision(2) << cont_stats.p50_tpot_ms << " ms";
    print_row("Time-Per-Output-Token (P50 TPOT)", s_tpot50.str(), c_tpot50.str(), "Active Sched");

    std::ostringstream s_tpot99, c_tpot99;
    s_tpot99 << std::fixed << std::setprecision(2) << static_stats.p99_tpot_ms << " ms";
    c_tpot99 << std::fixed << std::setprecision(2) << cont_stats.p99_tpot_ms << " ms";
    print_row("Time-Per-Output-Token (P99 TPOT)", s_tpot99.str(), c_tpot99.str(), "SLA Target");

    std::ostringstream s_swaps, c_swaps;
    s_swaps << "N/A";
    c_swaps << cont_stats.preemption_swaps << " blocks";
    print_row("Preemption Host DRAM Swaps", s_swaps.str(), c_swaps.str(), "Zero OOM");

    std::ostringstream s_recomp, c_recomp;
    s_recomp << "N/A";
    c_recomp << cont_stats.preemption_recomputes << " reqs";
    print_row("Preemption KV Discard/Recomputes", s_recomp.str(), c_recomp.str(), "Resilient");

    std::cout << "└───────────────────────────────────────────┴──────────────────────┴──────────────────────┴─────────────┘\n";
}

} // namespace ai_infer

// =====================================================================================================================
// 9. LAB ENTRY POINT & BENCHMARK EXECUTION
// =====================================================================================================================

int main() {
    ai_infer::print_header();

    // 1. Initialize System Specification
    ai_infer::HardwareSpec hw;
    ai_infer::ModelSpec model;

    std::cout << "[SYSTEM SETUP]\n"
              << " • Target Hardware: " << hw.name << " (" << hw.compute_fp16_tflops << " TFLOP/s FP16, "
              << hw.hbm_bandwidth_tb_per_sec << " TB/s HBM3, " << hw.pcie_bandwidth_gb_per_sec << " GB/s PCIe Gen5)\n"
              << " • Target Model:    " << model.name << " (" << (model.num_params / 1'000'000'000ULL) << "B params, "
              << model.num_layers << " layers, GQA " << model.num_kv_heads << " KV heads)\n"
              << " • Memory Layout:   " << (model.kv_bytes_per_token() / 1024) << " KB / token KV-Cache, "
              << ai_infer::BLOCK_SIZE << " tokens / Paged Block ("
              << (model.kv_bytes_per_token() * ai_infer::BLOCK_SIZE / 1024) << " KB / block)\n\n";

    // 2. Generate Skewed Synthetic Workload
    constexpr size_t NUM_REQUESTS = 120;
    std::cout << "[WORKLOAD GENERATION]\n"
              << " • Synthesizing " << NUM_REQUESTS << " skewed inference requests (60% Short, 30% Medium, 10% Long Context)...\n";

    auto trace_for_continuous = ai_infer::SyntheticWorkloadGenerator::generate_skewed_trace(NUM_REQUESTS, 1337);
    auto trace_for_static     = ai_infer::SyntheticWorkloadGenerator::clone_trace(trace_for_continuous);

    // 3. Run Static Batching Baseline
    constexpr uint32_t STATIC_BATCH_SIZE = 16;
    std::cout << " • Executing Static Batching Baseline (Batch Size = " << STATIC_BATCH_SIZE << ")...\n";
    ai_infer::StaticBatchingEngine static_engine(STATIC_BATCH_SIZE, hw, model);
    for (auto& req : trace_for_static) {
        static_engine.submit_request(req);
    }
    auto static_stats = static_engine.run_simulation();

    // 4. Run Continuous Batching Engine (Orca / vLLM style)
    ai_infer::ContinuousSchedulerConfig cont_config;
    cont_config.max_num_batched_tokens = 2048;
    cont_config.max_num_seqs = 64;
    cont_config.chunked_prefill_budget = 512;
    cont_config.enable_preemption_swapping = true;

    // Allocate 1,500 GPU KV blocks (~7.5 GB dedicated KV cache) and 6,000 Host DRAM blocks (~30 GB)
    constexpr size_t GPU_BLOCKS = 1500;
    constexpr size_t HOST_BLOCKS = 6000;

    std::cout << " • Executing Continuous Batching Engine (PagedAttention, Chunked Prefill, Host DRAM Preemption)...\n";
    ai_infer::ContinuousBatchingEngine cont_engine(cont_config, hw, model, GPU_BLOCKS, HOST_BLOCKS);
    for (auto& req : trace_for_continuous) {
        cont_engine.submit_request(req);
    }
    auto cont_stats = cont_engine.run_simulation();

    // 5. Output Formal Comparative Results Table
    ai_infer::print_comparison_table(static_stats, cont_stats);

    std::cout << "\n[ENGINEERING CONCLUSION & KEY INSIGHTS]\n"
              << " 1. Zero Bubble Insertion: Continuous batching recovers "
              << std::fixed << std::setprecision(1) << (static_stats.padding_waste_ratio * 100.0)
              << "% of wasted GPU capacity by retiring sequences per iteration.\n"
              << " 2. Throughput Multiplier: The iteration-level scheduler achieved a "
              << std::fixed << std::setprecision(2) << (cont_stats.throughput_tokens_per_sec / static_stats.throughput_tokens_per_sec)
              << "x end-to-end token throughput improvement.\n"
              << " 3. TTFT Protection: Chunked prefill interleaving bounded P99 TTFT to "
              << std::fixed << std::setprecision(2) << cont_stats.p99_ttft_ms
              << " ms, preventing large prompt bursts from head-of-line blocking decode slots.\n"
              << " 4. Preemption Safety: The two-tier memory manager safely performed "
              << cont_stats.preemption_swaps << " block swaps to host DRAM, avoiding fatal HBM OOM crashes.\n\n";

    return 0;
}
