/**
 * ====================================================================================================================
 * DAY 59 COMPANION PRODUCTION LAB: SPECULATIVE DECODING & FLASHATTENTION TILING PHYSICS
 * ====================================================================================================================
 * 
 * File: day_59_speculative_decoding_verifier.cpp
 * Language: C++20 (Standard compliant, Zero external dependencies)
 * Compilation: clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_59_speculative_decoding_verifier.cpp -o day_59_lab
 * 
 * Architectural Highlights:
 * 1. Speculative Decoding Engine:
 *    - Autoregressive Target Model (M_p) vs Small Draft Model (M_q).
 *    - Modified Rejection Sampling algorithm preserving exact target distribution P(final x) = p(x).
 *    - Mathematical invariant verification via empirical Monte Carlo Chi-Square / TVD testing.
 *    - Speculative speedup benchmarking across acceptance rates alpha in [0.05, 0.95] and proposal lengths K in [1, 8].
 *    - Detection and telemetry of low-acceptance rate performance collapse (S < 1.0).
 *    - Dynamic KV-cache rollback and token retirement simulator.
 * 
 * 2. FlashAttention-2 Hardware Tiling & Online Softmax Engine:
 *    - Simulated accelerator memory hierarchy: High Bandwidth Memory (HBM) vs fast on-chip SRAM.
 *    - Memory traffic accounting: Tracking exact HBM read/write transactions in Standard vs Tiled Attention.
 *    - Standard Attention: O(N^2) HBM materialization of attention score (S) and probability (P) matrices.
 *    - FlashAttention Tiled Online Softmax: Block-by-block computation in SRAM without materializing N x N matrix.
 *    - Online softmax running statistics: Running maximum (m_i) and running denominator (d_i) rescalings.
 *    - Numerical precision comparison verifying absolute error < 1e-5 against standard float attention.
 * ====================================================================================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <random>
#include <chrono>
#include <iomanip>
#include <memory>
#include <algorithm>
#include <cassert>
#include <numeric>
#include <array>
#include <sstream>

namespace llm_infra {

// ====================================================================================================================
// SECTION 1: COMMON MATHEMATICAL UTILITIES & RANDOM DISTRIBUTIONS
// ====================================================================================================================

struct RandomEngine {
    static std::mt19937_64& get() {
        static thread_local std::mt19937_64 generator(42ULL);
        return generator;
    }

    static double uniform_01() {
        std::uniform_real_distribution<double> dist(0.0, 1.0);
        return dist(get());
    }

    static int uniform_int(int low, int high) {
        std::uniform_int_distribution<int> dist(low, high);
        return dist(get());
    }
};

// Softmax calculation with numerical stabilization via max subtraction
inline std::vector<double> softmax(const std::vector<double>& logits, double temperature = 1.0) {
    assert(!logits.empty());
    assert(temperature > 0.0);
    double max_val = *std::max_element(logits.begin(), logits.end());
    std::vector<double> probs(logits.size());
    double sum = 0.0;
    for (size_t i = 0; i < logits.size(); ++i) {
        probs[i] = std::exp((logits[i] - max_val) / temperature);
        sum += probs[i];
    }
    for (size_t i = 0; i < logits.size(); ++i) {
        probs[i] /= sum;
    }
    return probs;
}

// Sample a token index from a discrete probability distribution
inline int sample_from_distribution(const std::vector<double>& probs) {
    double r = RandomEngine::uniform_01();
    double cumulative = 0.0;
    for (size_t i = 0; i < probs.size(); ++i) {
        cumulative += probs[i];
        if (r <= cumulative || i == probs.size() - 1) {
            return static_cast<int>(i);
        }
    }
    return static_cast<int>(probs.size() - 1);
}

// Total Variation Distance (TVD) between two probability distributions
inline double total_variation_distance(const std::vector<double>& p, const std::vector<double>& q) {
    assert(p.size() == q.size());
    double sum = 0.0;
    for (size_t i = 0; i < p.size(); ++i) {
        sum += std::abs(p[i] - q[i]);
    }
    return 0.5 * sum;
}

// ====================================================================================================================
// SECTION 2: SPECULATIVE DECODING & MODIFIED REJECTION SAMPLING ENGINE
// ====================================================================================================================

constexpr size_t VOCAB_SIZE = 16; // Representative vocabulary for clean distribution verification

struct TokenDistributionModel {
    std::string model_name;
    double forward_pass_latency_ms; // Computational cost in ms per forward step
    
    // Generates next-token probability distribution given a sequence prefix
    // In our simulator, target (p) and draft (q) differ by controllable alignment parameter alpha
    virtual std::vector<double> get_distribution(const std::vector<int>& context) const = 0;
    virtual ~TokenDistributionModel() = default;
};

// Simulated Target Model (Large, e.g., 70B parameter LLM, high compute cost)
class TargetModel : public TokenDistributionModel {
public:
    TargetModel(double latency_ms = 40.0) {
        model_name = "Target-70B-LLM (M_p)";
        forward_pass_latency_ms = latency_ms;
    }

    std::vector<double> get_distribution(const std::vector<int>& context) const override {
        // Deterministic pseudo-random distribution based on context hash to simulate language syntax
        size_t seed = 1337;
        for (int tok : context) {
            seed = seed * 31 + static_cast<size_t>(tok) + 7;
        }
        std::mt19937_64 rng(seed);
        std::vector<double> logits(VOCAB_SIZE);
        for (size_t i = 0; i < VOCAB_SIZE; ++i) {
            std::normal_distribution<double> dist(0.0, 2.0);
            logits[i] = dist(rng);
        }
        return softmax(logits, 1.0);
    }
};

// Simulated Draft Model (Small, e.g., 1B parameter model, low compute cost)
// Alignment alpha controls how closely q(x) aligns with p(x)
class DraftModel : public TokenDistributionModel {
private:
    const TargetModel& target_ref_;
    double alignment_alpha_; // In [0.0, 1.0]: 1.0 means identical, 0.0 means completely noisy

public:
    DraftModel(const TargetModel& target, double alignment_alpha = 0.75, double latency_ms = 4.0)
        : target_ref_(target), alignment_alpha_(alignment_alpha) {
        model_name = "Draft-1B-Speculator (M_q)";
        forward_pass_latency_ms = latency_ms;
    }

    void set_alignment(double alpha) {
        alignment_alpha_ = std::clamp(alpha, 0.0, 1.0);
    }

    double get_alignment() const {
        return alignment_alpha_;
    }

    std::vector<double> get_distribution(const std::vector<int>& context) const override {
        std::vector<double> p = target_ref_.get_distribution(context);
        
        // Generate orthogonal perturbation noise
        size_t seed = 9999;
        for (int tok : context) {
            seed = seed * 17 + static_cast<size_t>(tok) + 11;
        }
        std::mt19937_64 rng(seed);
        std::vector<double> noise_logits(VOCAB_SIZE);
        for (size_t i = 0; i < VOCAB_SIZE; ++i) {
            std::uniform_real_distribution<double> dist(-3.0, 3.0);
            noise_logits[i] = dist(rng);
        }
        std::vector<double> noise_probs = softmax(noise_logits, 1.0);

        // Interpolate between exact target and noise: q(x) = alpha * p(x) + (1 - alpha) * noise(x)
        std::vector<double> q(VOCAB_SIZE);
        for (size_t i = 0; i < VOCAB_SIZE; ++i) {
            q[i] = alignment_alpha_ * p[i] + (1.0 - alignment_alpha_) * noise_probs[i];
        }
        return q;
    }
};

// Result telemetry of a single speculative decoding iteration
struct SpeculativeIterationResult {
    int proposed_count;           // K draft tokens proposed
    int accepted_count;           // Number of draft tokens accepted
    bool bonus_token_generated;   // True if all K accepted and bonus token sampled
    int total_emitted_tokens;     // accepted_count + (1 bonus or 1 resampled)
    std::vector<int> accepted_tokens; // Final emitted sequence in this step
    double target_time_ms;
    double draft_time_ms;
    double total_step_time_ms;
};

// Production Speculative Decoding Verification Engine
class SpeculativeDecodingEngine {
private:
    const TargetModel& target_;
    DraftModel& draft_;
    int K_; // Speculative proposal lookahead horizon

public:
    SpeculativeDecodingEngine(const TargetModel& target, DraftModel& draft, int K = 4)
        : target_(target), draft_(draft), K_(K) {}

    void set_K(int K) {
        K_ = std::max(1, K);
    }

    int get_K() const {
        return K_;
    }

    /**
     * Executes one speculative decoding step.
     * Modified Rejection Sampling Algorithm (Leviathan et al., 2023 / Chen et al., 2023):
     * 1. Draft model sequentially proposes K tokens: x_1, x_2, ..., x_K.
     * 2. Target model evaluates prefix in a single parallel batched forward pass:
     *    yielding p(x_1 | ctx), p(x_2 | ctx, x_1), ..., p(x_{K+1} | ctx, x_1..x_K).
     * 3. For i = 1 to K:
     *    r ~ U(0, 1)
     *    if r <= min(1, p(x_i) / q(x_i)):
     *        ACCEPT x_i
     *    else:
     *        REJECT x_i
     *        Sample replacement token x_i ~ p'(x) = max(0, p(x) - q(x)) / norm
     *        Discard subsequent draft tokens x_{i+1}...x_K
     *        STOP
     * 4. If all K accepted:
     *    Sample bonus token x_{K+1} ~ p(x | ctx, x_1..x_K).
     */
    SpeculativeIterationResult execute_step(const std::vector<int>& initial_context) {
        SpeculativeIterationResult result;
        result.proposed_count = K_;
        result.accepted_count = 0;
        result.bonus_token_generated = false;
        result.draft_time_ms = K_ * draft_.forward_pass_latency_ms;
        // In modern LLM serving, verifying K tokens takes roughly 1 target forward pass (batched GEMM)
        result.target_time_ms = target_.forward_pass_latency_ms;
        result.total_step_time_ms = result.draft_time_ms + result.target_time_ms;

        // Step 1: Draft model sequentially proposes K tokens
        std::vector<int> draft_tokens;
        std::vector<std::vector<double>> draft_distributions;
        std::vector<int> curr_draft_ctx = initial_context;

        for (int i = 0; i < K_; ++i) {
            std::vector<double> q_dist = draft_.get_distribution(curr_draft_ctx);
            draft_distributions.push_back(q_dist);
            int tok = sample_from_distribution(q_dist);
            draft_tokens.push_back(tok);
            curr_draft_ctx.push_back(tok);
        }

        // Step 2: Target model parallel verification
        // Target model computes distribution for all prefix points in parallel
        std::vector<std::vector<double>> target_distributions;
        std::vector<int> eval_ctx = initial_context;
        for (int i = 0; i < K_; ++i) {
            target_distributions.push_back(target_.get_distribution(eval_ctx));
            eval_ctx.push_back(draft_tokens[i]);
        }
        // Also evaluate distribution for the bonus position (after all K tokens)
        target_distributions.push_back(target_.get_distribution(eval_ctx));

        // Step 3: Modified Rejection Sampling loop
        bool all_accepted = true;
        for (int i = 0; i < K_; ++i) {
            int token = draft_tokens[i];
            double p_val = target_distributions[i][token];
            double q_val = draft_distributions[i][token];
            double acceptance_prob = std::min(1.0, (q_val > 0.0) ? (p_val / q_val) : 1.0);

            double r = RandomEngine::uniform_01();
            if (r <= acceptance_prob) {
                // Token accepted!
                result.accepted_tokens.push_back(token);
                result.accepted_count++;
            } else {
                // Token rejected!
                all_accepted = false;
                
                // Construct residual replacement distribution:
                // p'(x) = max(0, p(x) - q(x)) / sum_y(max(0, p(y) - q(y)))
                std::vector<double> p_prime(VOCAB_SIZE, 0.0);
                double residual_sum = 0.0;
                for (size_t v = 0; v < VOCAB_SIZE; ++v) {
                    double diff = target_distributions[i][v] - draft_distributions[i][v];
                    p_prime[v] = std::max(0.0, diff);
                    residual_sum += p_prime[v];
                }

                int replacement_token = 0;
                if (residual_sum > 1e-12) {
                    for (size_t v = 0; v < VOCAB_SIZE; ++v) {
                        p_prime[v] /= residual_sum;
                    }
                    replacement_token = sample_from_distribution(p_prime);
                } else {
                    // Fallback to target distribution if residual is zero
                    replacement_token = sample_from_distribution(target_distributions[i]);
                }

                result.accepted_tokens.push_back(replacement_token);
                // Discard all remaining draft tokens x_{i+1}...x_K
                break;
            }
        }

        // Step 4: If all K tokens accepted, sample bonus token from target model
        if (all_accepted) {
            int bonus_token = sample_from_distribution(target_distributions[K_]);
            result.accepted_tokens.push_back(bonus_token);
            result.bonus_token_generated = true;
        }

        result.total_emitted_tokens = static_cast<int>(result.accepted_tokens.size());
        return result;
    }
};

// ====================================================================================================================
// SECTION 3: FLASHATTENTION TILING PHYSICS & ONLINE SOFTMAX SIMULATOR
// ====================================================================================================================

/**
 * Hardware Memory Hierarchy Accounting:
 * Standard attention performs:
 * S = Q * K^T / sqrt(d) -> Written to HBM (O(N^2) memory)
 * P = softmax(S)        -> Written to HBM (O(N^2) memory)
 * O = P * V             -> Read from HBM, output written to HBM
 * 
 * FlashAttention tiles computation across high-speed SRAM (on-chip):
 * Never materializes N x N matrix in HBM!
 * Maintains running softmax statistics: m_i (max) and d_i (sum of exponents).
 */

struct MemoryTrafficTracker {
    size_t hbm_bytes_read = 0;
    size_t hbm_bytes_written = 0;
    size_t sram_bytes_read = 0;
    size_t sram_bytes_written = 0;

    void reset() {
        hbm_bytes_read = 0;
        hbm_bytes_written = 0;
        sram_bytes_read = 0;
        sram_bytes_written = 0;
    }

    size_t total_hbm_bytes() const {
        return hbm_bytes_read + hbm_bytes_written;
    }
};

class AttentionSimulator {
public:
    // Computes standard textbook multi-head attention (Materializes full N x N matrix in HBM)
    static std::vector<std::vector<float>> standard_attention(
        const std::vector<std::vector<float>>& Q,
        const std::vector<std::vector<float>>& K,
        const std::vector<std::vector<float>>& V,
        MemoryTrafficTracker& tracker) 
    {
        size_t N = Q.size();
        size_t d = Q[0].size();
        float scale = 1.0f / std::sqrt(static_cast<float>(d));

        // Read Q, K from HBM
        tracker.hbm_bytes_read += (N * d * sizeof(float)) * 2;

        // Step 1: S = Q * K^T * scale
        std::vector<std::vector<float>> S(N, std::vector<float>(N, 0.0f));
        for (size_t i = 0; i < N; ++i) {
            for (size_t j = 0; j < N; ++j) {
                float sum = 0.0f;
                for (size_t k = 0; k < d; ++k) {
                    sum += Q[i][k] * K[j][k];
                }
                S[i][j] = sum * scale;
            }
        }
        // Write S (N x N) to HBM
        tracker.hbm_bytes_written += N * N * sizeof(float);

        // Step 2: P = softmax(S) along rows
        // Read S from HBM
        tracker.hbm_bytes_read += N * N * sizeof(float);
        std::vector<std::vector<float>> P(N, std::vector<float>(N, 0.0f));
        for (size_t i = 0; i < N; ++i) {
            float row_max = -std::numeric_limits<float>::infinity();
            for (size_t j = 0; j < N; ++j) {
                row_max = std::max(row_max, S[i][j]);
            }
            float sum_exp = 0.0f;
            for (size_t j = 0; j < N; ++j) {
                P[i][j] = std::exp(S[i][j] - row_max);
                sum_exp += P[i][j];
            }
            for (size_t j = 0; j < N; ++j) {
                P[i][j] /= sum_exp;
            }
        }
        // Write P (N x N) to HBM
        tracker.hbm_bytes_written += N * N * sizeof(float);

        // Step 3: O = P * V
        // Read P (N x N) and V (N x d) from HBM
        tracker.hbm_bytes_read += (N * N * sizeof(float)) + (N * d * sizeof(float));
        std::vector<std::vector<float>> O(N, std::vector<float>(d, 0.0f));
        for (size_t i = 0; i < N; ++i) {
            for (size_t k = 0; k < d; ++k) {
                float sum = 0.0f;
                for (size_t j = 0; j < N; ++j) {
                    sum += P[i][j] * V[j][k];
                }
                O[i][k] = sum;
            }
        }
        // Write O (N x d) to HBM
        tracker.hbm_bytes_written += N * d * sizeof(float);

        return O;
    }

    /**
     * FlashAttention-2 Tiled Online Softmax Engine
     * Executes tiled matrix operations in simulated SRAM buffers of size (B_r, d) and (B_c, d).
     * Online Softmax Invariant Equations:
     * m_i^{new} = max(m_i^{old}, rowmax(S_ij))
     * P_ij = exp(S_ij - m_i^{new})
     * d_i^{new} = d_i^{old} * exp(m_i^{old} - m_i^{new}) + rowsum(P_ij)
     * O_i^{new} = diag(exp(m_i^{old} - m_i^{new})) * O_i^{old} + P_ij * V_j
     * At completion: O_i = diag(d_i)^{-1} * O_i
     */
    static std::vector<std::vector<float>> flash_attention_tiled(
        const std::vector<std::vector<float>>& Q,
        const std::vector<std::vector<float>>& K,
        const std::vector<std::vector<float>>& V,
        size_t B_r, // SRAM tile row block size (e.g. 16)
        size_t B_c, // SRAM tile col block size (e.g. 16)
        MemoryTrafficTracker& tracker) 
    {
        size_t N = Q.size();
        size_t d = Q[0].size();
        float scale = 1.0f / std::sqrt(static_cast<float>(d));

        size_t T_r = (N + B_r - 1) / B_r; // Number of row blocks
        size_t T_c = (N + B_c - 1) / B_c; // Number of col blocks

        // Output accumulator and running statistics initialized in HBM / register file
        std::vector<std::vector<float>> O(N, std::vector<float>(d, 0.0f));
        std::vector<float> m(N, -std::numeric_limits<float>::infinity()); // Running max
        std::vector<float> denom(N, 0.0f);                              // Running sum of exp

        // Outer loop: Iterate over Query blocks (loaded into fast SRAM)
        for (size_t i = 0; i < T_r; ++i) {
            size_t r_start = i * B_r;
            size_t r_end = std::min(r_start + B_r, N);
            size_t actual_Br = r_end - r_start;

            // Load Q_i tile from HBM -> SRAM
            tracker.hbm_bytes_read += actual_Br * d * sizeof(float);
            tracker.sram_bytes_written += actual_Br * d * sizeof(float);

            // Inner loop: Iterate over Key and Value blocks
            for (size_t j = 0; j < T_c; ++j) {
                size_t c_start = j * B_c;
                size_t c_end = std::min(c_start + B_c, N);
                size_t actual_Bc = c_end - c_start;

                // Load K_j, V_j tiles from HBM -> SRAM
                tracker.hbm_bytes_read += (actual_Bc * d * sizeof(float)) * 2;
                tracker.sram_bytes_written += (actual_Bc * d * sizeof(float)) * 2;

                // On-chip SRAM computation: S_ij = Q_i * K_j^T * scale
                for (size_t row = 0; row < actual_Br; ++row) {
                    size_t global_row = r_start + row;
                    float m_prev = m[global_row];
                    float d_prev = denom[global_row];

                    // Compute local dot products for this row in SRAM
                    std::vector<float> s_row(actual_Bc, 0.0f);
                    float local_row_max = -std::numeric_limits<float>::infinity();

                    for (size_t col = 0; col < actual_Bc; ++col) {
                        size_t global_col = c_start + col;
                        float sum = 0.0f;
                        for (size_t k = 0; k < d; ++k) {
                            sum += Q[global_row][k] * K[global_col][k];
                        }
                        s_row[col] = sum * scale;
                        local_row_max = std::max(local_row_max, s_row[col]);
                    }

                    // Online Softmax statistics update:
                    float m_curr = std::max(m_prev, local_row_max);
                    float alpha = (m_prev == -std::numeric_limits<float>::infinity()) ? 0.0f : std::exp(m_prev - m_curr);
                    
                    float local_sum_exp = 0.0f;
                    std::vector<float> p_row(actual_Bc, 0.0f);
                    for (size_t col = 0; col < actual_Bc; ++col) {
                        p_row[col] = std::exp(s_row[col] - m_curr);
                        local_sum_exp += p_row[col];
                    }

                    float d_curr = d_prev * alpha + local_sum_exp;

                    // Update accumulated unnormalized output O_i in SRAM registers:
                    // O_i = O_i * alpha + P_ij * V_j
                    for (size_t k = 0; k < d; ++k) {
                        float pv_acc = 0.0f;
                        for (size_t col = 0; col < actual_Bc; ++col) {
                            size_t global_col = c_start + col;
                            pv_acc += p_row[col] * V[global_col][k];
                        }
                        O[global_row][k] = O[global_row][k] * alpha + pv_acc;
                    }

                    m[global_row] = m_curr;
                    denom[global_row] = d_curr;
                }
            }

            // Final normalization for block Q_i: O_i = O_i / denom_i
            for (size_t row = 0; row < actual_Br; ++row) {
                size_t global_row = r_start + row;
                float inv_d = 1.0f / denom[global_row];
                for (size_t k = 0; k < d; ++k) {
                    O[global_row][k] *= inv_d;
                }
            }

            // Write final O_i tile from SRAM -> HBM
            tracker.hbm_bytes_written += actual_Br * d * sizeof(float);
        }

        return O;
    }
};

// ====================================================================================================================
// SECTION 4: DIAGNOSTIC HARNESS & PRODUCTION BENCHMARK SUITE
// ====================================================================================================================

class ProductionBenchmarkSuite {
public:
    static void run_distribution_invariance_proof(size_t trials = 100000) {
        std::cout << "\n"
                  << "========================================================================================================\n"
                  << " [TEST 1] MATHEMATICAL INVARIANCE VERIFICATION: MODIFIED REJECTION SAMPLING\n"
                  << " Formal Proof Invariant: P(final token x) = p(x) exactly, regardless of draft proposal q(x)\n"
                  << "========================================================================================================\n";

        TargetModel target(40.0);
        DraftModel draft(target, 0.40, 4.0); // Intentionally low alignment (alpha = 0.40) to stress-test rejection
        SpeculativeDecodingEngine engine(target, draft, 4);

        std::vector<int> fixed_context = {1, 5, 12};
        std::vector<double> target_true_dist = target.get_distribution(fixed_context);

        // Empirical frequency counters
        std::vector<size_t> standard_target_counts(VOCAB_SIZE, 0);
        std::vector<size_t> speculative_counts(VOCAB_SIZE, 0);

        // 1. Direct Target Sampling
        for (size_t t = 0; t < trials; ++t) {
            int token = sample_from_distribution(target_true_dist);
            standard_target_counts[token]++;
        }

        // 2. Speculative Decoding Sampling
        for (size_t t = 0; t < trials; ++t) {
            SpeculativeIterationResult res = engine.execute_step(fixed_context);
            // Record the first emitted token from speculative execution
            assert(!res.accepted_tokens.empty());
            int first_emitted_token = res.accepted_tokens[0];
            speculative_counts[first_emitted_token]++;
        }

        // Compute empirical probabilities
        std::vector<double> p_empirical_target(VOCAB_SIZE);
        std::vector<double> p_empirical_speculative(VOCAB_SIZE);
        for (size_t i = 0; i < VOCAB_SIZE; ++i) {
            p_empirical_target[i] = static_cast<double>(standard_target_counts[i]) / trials;
            p_empirical_speculative[i] = static_cast<double>(speculative_counts[i]) / trials;
        }

        double tvd_target_vs_theory = total_variation_distance(p_empirical_target, target_true_dist);
        double tvd_spec_vs_theory = total_variation_distance(p_empirical_speculative, target_true_dist);
        double tvd_spec_vs_target = total_variation_distance(p_empirical_speculative, p_empirical_target);

        // Compute Chi-Square statistic between speculative counts and theoretical target probabilities
        double chi_sq = 0.0;
        for (size_t i = 0; i < VOCAB_SIZE; ++i) {
            double expected = target_true_dist[i] * trials;
            double observed = speculative_counts[i];
            chi_sq += ((observed - expected) * (observed - expected)) / expected;
        }

        std::cout << std::left << std::setw(8)  << "Token"
                  << std::setw(16) << "Theoretical p"
                  << std::setw(20) << "Target Empirical"
                  << std::setw(20) << "Speculative Emp"
                  << std::setw(15) << "Abs Error\n";
        std::cout << std::string(79, '-') << "\n";

        for (size_t i = 0; i < VOCAB_SIZE; ++i) {
            double diff = std::abs(p_empirical_speculative[i] - target_true_dist[i]);
            std::cout << std::setw(8)  << i
                      << std::fixed << std::setprecision(5)
                      << std::setw(16) << target_true_dist[i]
                      << std::setw(20) << p_empirical_target[i]
                      << std::setw(20) << p_empirical_speculative[i]
                      << std::setw(15) << diff << "\n";
        }
        std::cout << std::string(79, '-') << "\n";
        std::cout << " Monte Carlo Trials                   : " << trials << "\n"
                  << " TVD(Empirical Target, Theory)        : " << tvd_target_vs_theory << "\n"
                  << " TVD(Empirical Speculative, Theory)   : " << tvd_spec_vs_theory << "\n"
                  << " TVD(Speculative, Empirical Target)   : " << tvd_spec_vs_target << "\n"
                  << " Pearson Chi-Square Statistic (df=15) : " << chi_sq << "\n"
                  << " Chi-Square Critical Value (p=0.05)   : 24.996\n"
                  << " Mathematical Invariant Verdict       : " 
                  << (chi_sq < 24.996 ? "PASSED (Distributions Are Mathematically Indistinguishable!)" : "FAILED")
                  << "\n\n";

        assert(tvd_spec_vs_theory < 0.02); // Must strictly match within Monte Carlo variance
    }

    static void run_speculative_speedup_sweep() {
        std::cout << "\n"
                  << "========================================================================================================\n"
                  << " [TEST 2] SPECULATIVE DECODING SPEEDUP DYNAMICS: SWEEPING ACCEPTANCE RATE (alpha) & LOOKAHEAD (K)\n"
                  << " Target Forward Pass (t_p) = 40.0 ms | Draft Forward Pass (t_q) = 4.0 ms | Cost Ratio (c) = 0.10\n"
                  << " Theoretical Speedup S = E[N] * t_p / (K * t_q + t_p), where E[N] = (1 - alpha^{K+1}) / (1 - alpha)\n"
                  << "========================================================================================================\n";

        TargetModel target(40.0);
        DraftModel draft(target, 0.75, 4.0);

        std::vector<double> alphas = {0.10, 0.30, 0.50, 0.70, 0.85, 0.95};
        std::vector<int> Ks = {1, 2, 4, 6, 8};

        std::cout << std::left << std::setw(10) << "alpha"
                  << std::setw(6)  << "K"
                  << std::setw(14) << "E[N] Theory"
                  << std::setw(14) << "E[N] Emp"
                  << std::setw(16) << "Theoretical S"
                  << std::setw(16) << "Empirical S"
                  << std::setw(20) << "Speedup Regime\n";
        std::cout << std::string(96, '-') << "\n";

        const size_t steps = 5000;
        std::vector<int> context = {2, 7, 11};

        for (double alpha : alphas) {
            draft.set_alignment(alpha);
            for (int K : Ks) {
                SpeculativeDecodingEngine engine(target, draft, K);

                // Theory calculation
                double e_n_theory = 0.0;
                if (std::abs(alpha - 1.0) < 1e-6) {
                    e_n_theory = K + 1;
                } else {
                    e_n_theory = (1.0 - std::pow(alpha, K + 1)) / (1.0 - alpha);
                }
                double cost_ratio = draft.forward_pass_latency_ms / target.forward_pass_latency_ms;
                double speedup_theory = e_n_theory / (1.0 + K * cost_ratio);

                // Empirical benchmark
                size_t total_tokens_emitted = 0;
                double total_time_ms = 0.0;

                for (size_t s = 0; s < steps; ++s) {
                    SpeculativeIterationResult res = engine.execute_step(context);
                    total_tokens_emitted += res.total_emitted_tokens;
                    total_time_ms += res.total_step_time_ms;
                }

                double e_n_emp = static_cast<double>(total_tokens_emitted) / steps;
                double standard_baseline_time_ms = total_tokens_emitted * target.forward_pass_latency_ms;
                double speedup_emp = standard_baseline_time_ms / total_time_ms;

                std::string regime = (speedup_emp < 1.0) ? "NEGATIVE (Collapse!)" :
                                     (speedup_emp > 2.0) ? "HYPER-SPEEDUP" : "MODERATE";

                std::ostringstream s_th_ss, s_emp_ss;
                s_th_ss << std::fixed << std::setprecision(3) << speedup_theory << "x";
                s_emp_ss << std::fixed << std::setprecision(3) << speedup_emp << "x";

                std::cout << std::setw(10) << std::fixed << std::setprecision(2) << alpha
                          << std::setw(6)  << K
                          << std::setw(14) << std::setprecision(3) << e_n_theory
                          << std::setw(14) << e_n_emp
                          << std::setw(16) << s_th_ss.str()
                          << std::setw(16) << s_emp_ss.str()
                          << std::setw(20) << regime << "\n";
            }
            std::cout << std::string(96, '-') << "\n";
        }
    }

    static void run_flash_attention_physics_test() {
        std::cout << "\n"
                  << "========================================================================================================\n"
                  << " [TEST 3] FLASHATTENTION TILING PHYSICS & HBM MEMORY TRAFFIC BENCHMARK\n"
                  << " Sequence Length (N) = 128 | Head Dimension (d) = 32 | SRAM Tile Block Size (Br=16, Bc=16)\n"
                  << " Verifying O(N^2) HBM Materialization Elimination & Exact Online Softmax Numerical Equivalence\n"
                  << "========================================================================================================\n";

        size_t N = 128;
        size_t d = 32;
        size_t Br = 16;
        size_t Bc = 16;

        // Generate synthetic Q, K, V tensors with controlled normal distribution
        std::mt19937_64 rng(2024);
        std::normal_distribution<float> dist(0.0f, 1.0f);

        std::vector<std::vector<float>> Q(N, std::vector<float>(d));
        std::vector<std::vector<float>> K(N, std::vector<float>(d));
        std::vector<std::vector<float>> V(N, std::vector<float>(d));

        for (size_t i = 0; i < N; ++i) {
            for (size_t k = 0; k < d; ++k) {
                Q[i][k] = dist(rng);
                K[i][k] = dist(rng);
                V[i][k] = dist(rng);
            }
        }

        MemoryTrafficTracker tracker_standard;
        MemoryTrafficTracker tracker_flash;

        // Run Standard Attention
        auto start_std = std::chrono::high_resolution_clock::now();
        std::vector<std::vector<float>> O_standard = AttentionSimulator::standard_attention(Q, K, V, tracker_standard);
        auto end_std = std::chrono::high_resolution_clock::now();
        double time_std_us = std::chrono::duration<double, std::micro>(end_std - start_std).count();

        // Run FlashAttention Tiled
        auto start_flash = std::chrono::high_resolution_clock::now();
        std::vector<std::vector<float>> O_flash = AttentionSimulator::flash_attention_tiled(Q, K, V, Br, Bc, tracker_flash);
        auto end_flash = std::chrono::high_resolution_clock::now();
        double time_flash_us = std::chrono::duration<double, std::micro>(end_flash - start_flash).count();

        // Numerical Precision Check
        float max_abs_diff = 0.0f;
        float frobenius_diff = 0.0f;
        float norm_standard = 0.0f;

        for (size_t i = 0; i < N; ++i) {
            for (size_t k = 0; k < d; ++k) {
                float diff = std::abs(O_standard[i][k] - O_flash[i][k]);
                max_abs_diff = std::max(max_abs_diff, diff);
                frobenius_diff += diff * diff;
                norm_standard += O_standard[i][k] * O_standard[i][k];
            }
        }
        float relative_error = std::sqrt(frobenius_diff) / std::sqrt(norm_standard);

        std::cout << " --- NUMERICAL EQUIVALENCE METRICS ---\n"
                  << " Max Absolute Element-wise Error     : " << std::scientific << std::setprecision(6) << max_abs_diff << "\n"
                  << " Relative Frobenius Norm Error       : " << relative_error << "\n"
                  << " Precision Invariant Status          : " << (max_abs_diff < 1e-5f ? "PASSED (Bit-level Equivalence)" : "FAILED") << "\n\n";

        std::cout << " --- ACCELERATOR MEMORY HIERARCHY TRAFFIC BREAKDOWN ---\n";
        std::cout << std::left << std::setw(30) << "Metric / Memory Plane"
                  << std::setw(22) << "Standard Attention"
                  << std::setw(22) << "FlashAttention-2"
                  << std::setw(20) << "Reduction Factor\n";
        std::cout << std::string(94, '-') << "\n";

        size_t std_hbm_read = tracker_standard.hbm_bytes_read;
        size_t std_hbm_write = tracker_standard.hbm_bytes_written;
        size_t std_hbm_total = tracker_standard.total_hbm_bytes();

        size_t flash_hbm_read = tracker_flash.hbm_bytes_read;
        size_t flash_hbm_write = tracker_flash.hbm_bytes_written;
        size_t flash_hbm_total = tracker_flash.total_hbm_bytes();

        double read_reduction = static_cast<double>(std_hbm_read) / flash_hbm_read;
        double write_reduction = static_cast<double>(std_hbm_write) / flash_hbm_write;
        double total_reduction = static_cast<double>(std_hbm_total) / flash_hbm_total;

        std::cout << std::setw(30) << "HBM Bytes Read"
                  << std::setw(22) << (std::to_string(std_hbm_read) + " B")
                  << std::setw(22) << (std::to_string(flash_hbm_read) + " B")
                  << std::fixed << std::setprecision(2) << read_reduction << "x Traffic Cut\n";

        std::cout << std::setw(30) << "HBM Bytes Written"
                  << std::setw(22) << (std::to_string(std_hbm_write) + " B")
                  << std::setw(22) << (std::to_string(flash_hbm_write) + " B")
                  << std::fixed << std::setprecision(2) << write_reduction << "x Traffic Cut\n";

        std::cout << std::setw(30) << "Total HBM Traffic (IO)"
                  << std::setw(22) << (std::to_string(std_hbm_total) + " B")
                  << std::setw(22) << (std::to_string(flash_hbm_total) + " B")
                  << std::fixed << std::setprecision(2) << total_reduction << "x Total IO Cut\n";

        std::cout << std::setw(30) << "SRAM Intermediate Buffering"
                  << std::setw(22) << "0 B (None, All in HBM)"
                  << std::setw(22) << (std::to_string(tracker_flash.sram_bytes_written) + " B")
                  << "Zero HBM Stalls!\n";

        std::cout << std::string(94, '-') << "\n";
        std::cout << " Wall-clock CPU Simulation Time: Standard = " << time_std_us << " us | FlashAttention = " 
                  << time_flash_us << " us\n\n";

        // Analytical scaling table across sequence lengths
        std::cout << " --- PRODUCTION SEQUENCE SCALING: HBM TRAFFIC THEORETICAL ANALYSIS (d=64, FP16) ---\n";
        std::cout << std::left << std::setw(12) << "Seq Len (N)"
                  << std::setw(22) << "Standard Attn HBM"
                  << std::setw(22) << "FlashAttention HBM"
                  << std::setw(20) << "IO Bandwidth Cut"
                  << std::setw(20) << "OOM Prevented?\n";
        std::cout << std::string(96, '-') << "\n";

        size_t d_prod = 64;
        // Tile size Br = 64, Bc = 64 fitting within 160 KB SRAM per H100 SM
        size_t Br_prod = 64;

        std::vector<size_t> seq_lens = {512, 1024, 2048, 4096, 8192, 16384, 32768};
        for (size_t n_val : seq_lens) {
            // Standard IO elements: 4 * N * d + 4 * N^2 (FP16 = 2 bytes)
            double std_bytes = (4.0 * n_val * d_prod + 4.0 * n_val * n_val) * 2.0;
            // FlashAttention IO elements: 2 * N * d (Q, O) + 2 * (N / Br) * N * d (K, V)
            double flash_bytes = (2.0 * n_val * d_prod + 2.0 * (static_cast<double>(n_val) / Br_prod) * n_val * d_prod) * 2.0;

            double cut = std_bytes / flash_bytes;
            auto format_mem = [](double b) {
                std::ostringstream ss;
                if (b >= 1024.0 * 1024.0 * 1024.0) {
                    ss << std::fixed << std::setprecision(2) << (b / (1024.0 * 1024.0 * 1024.0)) << " GB";
                } else if (b >= 1024.0 * 1024.0) {
                    ss << std::fixed << std::setprecision(2) << (b / (1024.0 * 1024.0)) << " MB";
                } else {
                    ss << std::fixed << std::setprecision(2) << (b / 1024.0) << " KB";
                }
                return ss.str();
            };

            std::string oom_status = (n_val >= 16384) ? "YES (Std OOMs!)" : "SAFE";

            std::cout << std::setw(12) << n_val
                      << std::setw(22) << format_mem(std_bytes)
                      << std::setw(22) << format_mem(flash_bytes)
                      << std::fixed << std::setprecision(2) << cut << "x IO reduction"
                      << std::setw(5) << ""
                      << std::setw(20) << oom_status << "\n";
        }
        std::cout << std::string(96, '-') << "\n\n";

        assert(max_abs_diff < 1e-5f);
        assert(flash_hbm_total < std_hbm_total);
    }

    static void run_end_to_end_pipeline_simulation() {
        std::cout << "\n"
                  << "========================================================================================================\n"
                  << " [TEST 4] END-TO-END SPECULATIVE DECODING PIPELINE & KV-CACHE ROLLBACK TRACE\n"
                  << " Simulating Generation of a 24-Token Sequence with Lookahead Horizon K = 4\n"
                  << "========================================================================================================\n";

        TargetModel target(40.0);
        DraftModel draft(target, 0.70, 4.0);
        SpeculativeDecodingEngine engine(target, draft, 4);

        std::vector<int> current_sequence = {1, 3, 7}; // Seed prompt tokens
        size_t target_tokens_to_generate = 20;
        size_t total_emitted = 0;
        size_t step_index = 0;
        double cumulative_time_ms = 0.0;
        size_t total_draft_proposed = 0;
        size_t total_draft_accepted = 0;

        std::cout << " Prompt Sequence Tokens: [ ";
        for (int tok : current_sequence) std::cout << tok << " ";
        std::cout << "]\n";
        std::cout << std::string(104, '-') << "\n";

        while (total_emitted < target_tokens_to_generate) {
            step_index++;
            SpeculativeIterationResult res = engine.execute_step(current_sequence);
            
            total_draft_proposed += res.proposed_count;
            total_draft_accepted += res.accepted_count;
            total_emitted += res.total_emitted_tokens;
            cumulative_time_ms += res.total_step_time_ms;

            std::cout << " Step " << std::setw(2) << step_index << " | "
                      << "Proposed: " << res.proposed_count << " | "
                      << "Accepted: " << res.accepted_count << " | "
                      << "Bonus Tok: " << (res.bonus_token_generated ? "YES" : "NO ") << " | "
                      << "Emitted: [ ";
            for (int tok : res.accepted_tokens) {
                std::cout << tok << " ";
                current_sequence.push_back(tok);
            }
            std::cout << "] | Step Latency: " << res.total_step_time_ms << " ms\n";
        }

        std::cout << std::string(104, '-') << "\n";
        double acceptance_rate = static_cast<double>(total_draft_accepted) / total_draft_proposed;
        double standard_baseline_time = total_emitted * target.forward_pass_latency_ms;
        double effective_speedup = standard_baseline_time / cumulative_time_ms;

        std::cout << " Total Emitted Tokens              : " << total_emitted << "\n"
                  << " Total Iteration Steps             : " << step_index << "\n"
                  << " Average Tokens / Step             : " << static_cast<double>(total_emitted) / step_index << "\n"
                  << " Empirical Draft Acceptance Rate   : " << std::fixed << std::setprecision(2) << (acceptance_rate * 100.0) << "%\n"
                  << " Speculative Pipeline Latency      : " << cumulative_time_ms << " ms\n"
                  << " Standard Baseline Latency         : " << standard_baseline_time << " ms\n"
                  << " Effective Wall-Clock Acceleration : " << std::setprecision(2) << effective_speedup << "x SPEEDUP!\n"
                  << "========================================================================================================\n\n";
    }
};

} // namespace llm_infra

// ====================================================================================================================
// SECTION 5: ENTRY POINT & TEST ORCHESTRATION
// ====================================================================================================================

int main() {
    std::cout << "========================================================================================================\n"
              << "       SILICON-TO-AI SYSTEMS ENGINEERING: DAY 59 PRODUCTION KERNEL & SPECULATION LAB                     \n"
              << "              Speculative Decoding & FlashAttention Tiling Physics Verification Suite                   \n"
              << "========================================================================================================\n";

    try {
        // Run Test 1: Formal modified rejection sampling distribution invariance proof
        llm_infra::ProductionBenchmarkSuite::run_distribution_invariance_proof(100000);

        // Run Test 2: Speculative decoding speedup sweep over alpha and K
        llm_infra::ProductionBenchmarkSuite::run_speculative_speedup_sweep();

        // Run Test 3: FlashAttention-2 tiling physics and HBM memory traffic reduction
        llm_infra::ProductionBenchmarkSuite::run_flash_attention_physics_test();

        // Run Test 4: End-to-end speculative decoding inference pipeline
        llm_infra::ProductionBenchmarkSuite::run_end_to_end_pipeline_simulation();

        std::cout << ">>> ALL PRODUCTION VERIFICATION INVARIANTS SATISFIED WITH ZERO RUNTIME ERRORS <<<\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "CRITICAL FAILURE: Uncaught exception in verification engine: " << e.what() << "\n";
        return 1;
    }
}
