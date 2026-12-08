---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

# 🤖 DAY 58: CONTINUOUS BATCHING & ITERATION-LEVEL DYNAMIC SCHEDULERS

> **Navigation:** [⬅️ Previous: Day 57: High-Throughput LLM Serving, KV-Cache Physics & PagedAttention Virtual Memory](day-057-high-throughput-llm-serving-kv-cache-physics-and-paged-attention.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Pillar 10 Roadmap](roadmap.md) | [Next: Day 59: Speculative Decoding & FlashAttention Tiling Physics ➡️](day-059-speculative-decoding-and-flash-attention-tiling-physics.md)

---

```
========================================================================================================================
             DAY 58: ITERATION-LEVEL CONTINUOUS BATCHING & DYNAMIC PREEMPTION SCHEDULERS
========================================================================================================================

  [ STATIC BATCHING PARADOX ]         Batch locked to max(L_prompt + L_decode) ──► 70% GPU Bubbles & Padding Waste
                                                               │
  [ ITERATION-LEVEL ORCA LOOP ]       Dynamic Admission & Retirement per Token Step ──► Zero-Bubble Slot Recycling
                                                               │
  [ PREFILL VS DECODE ASYMMETRY ]     Compute-Bound Prefill (GEMM) vs Memory-Bound Decode (GEMV) Interleaving
                                                               │
  [ CHUNKED PREFILL PIGGYBACKING ]    Token Budget Slicing (e.g., 512 tok) ──► Eliminates TPOT Jitter & Head-of-Line
                                                               │
  [ TWO-TIER PREEMPTION SYSTEM ]      GPU HBM Exhaustion ──► PCIe Host DRAM Swap vs Recomputation Pareto Threshold
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

Modern large language models (LLMs) present a radical departure from traditional deep learning inference serving. In classical convolutional networks or vision transformers, input tensors possess static dimensions, execution paths are deterministic, and inference requests complete in a predictable single forward pass. Static batching—grouping $B$ requests together and executing them synchronously—was the gold standard for maximizing accelerator compute utilization.

In autoregressive generative LLMs, this paradigm collapses entirely. Serving LLMs introduces two fundamental sources of severe dynamic variance:
1. **Sequence Length Disparity:** Prompt lengths vary from a few words (e.g., a 15-token chat prompt) to tens of thousands of tokens (e.g., an 8,000-token legal document or codebase context). Similarly, generation output lengths are non-deterministic, dictated dynamically by internal generation logic, stopping criteria, or `<EOS>` (End-of-Sequence) tokens.
2. **Phase Asymmetry:** Generation consists of two diametrically opposed computational regimes: an initial compute-bound **Prefill phase** (processing prompt tokens concurrently via General Matrix Multiply, GEMM) and an iterative memory-bandwidth bound **Decode phase** (generating output tokens one-by-one via General Matrix-Vector Multiply, GEMV).

When static or naive dynamic batching is applied to autoregressive decoding, accelerators spend up to **70% to 80% of their operational cycles executing useless padding operations** while completed sequences sit idle in GPU memory awaiting the slowest sequence in the batch. 

Day 58 investigates the architecture, mathematics, and systems implementation of **Iteration-Level Continuous Batching** (originally introduced in the seminal *Orca* paper, OSDI 2022, and industrialized in engines like *vLLM* and *TensorRT-LLM*). We explore how scheduling at the granularity of individual forward passes eliminates GPU idle bubbles, dissect chunked prefill mechanisms that reconcile Time-To-First-Token (TTFT) with Time-Per-Output-Token (TPOT), and formalize the two-tier preemption engine required to protect GPU High-Bandwidth Memory (HBM) from fatal out-of-memory crashes.

---

### 1.1 The Evolution of LLM Serving Architectures

To appreciate the architectural necessity of iteration-level scheduling, we trace the evolutionary progression of inference batching paradigms.

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 THE LLM BATCHING EVOLUTION                                        │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│  1. STATIC BATCHING (Request-Level Synchronous)                                                   │
│     [ Req 1: Prompt 10 tok, Gen 20 tok  ] [ Padded to 200 tok ] ──► GPU Idles 170 steps           │
│     [ Req 2: Prompt 50 tok, Gen 200 tok ] ──► Bottlenecks Batch ──► Completes last               │
│     [ Req 3: Prompt 15 tok, Gen 10 tok  ] [ Padded to 200 tok ] ──► GPU Idles 180 steps           │
│     * Result: Extreme padding waste (up to 80%), high TTFT, terrible throughput.                  │
│                                                                                                   │
│  2. DYNAMIC BATCHING (Triton / Model Server Queue-Level)                                          │
│     Collects requests over a time window (e.g., 5ms) into a batch. Executes batch to completion.  │
│     * Result: Solves arrival batching, but still locks all requests until the longest finishes.   │
│                                                                                                   │
│  3. ITERATION-LEVEL CONTINUOUS BATCHING (Orca / vLLM Architecture)                                │
│     Batch is re-evaluated at EVERY SINGLE GENERATION STEP (Iteration T).                          │
│     • Sequence finishes? Emit <EOS>, reclaim KV memory blocks, and retire slot immediately.       │
│     • Slot freed? Admit new prompt prefill or advance waiting sequence into iteration T+1!       │
│     * Result: Zero padding bubbles, up to 4x throughput, optimal memory utilization.             │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### 1. Static Batching (The Request-Level Trap)
In static batching, an inference engine accepts $B$ requests and pads all input prompts with dummy `<PAD>` tokens to match $\max_{i}(S_i)$. It then executes the prefill pass, followed by an iterative autoregressive decode loop. Because a single batch tensor of shape `[B, 1, Hidden_Dim]` is submitted to the GPU per step, the loop **cannot terminate until every single sequence in the batch emits `<EOS>` or reaches `max_tokens`**.
If Sequence A finishes in 15 tokens, but Sequence B runs for 512 tokens, Sequence A remains trapped in GPU HBM for 497 additional iterations, forcing the GPU to execute dummy matrix operations over padding tokens. The memory allocated for Sequence A's Key-Value (KV) cache cannot be released, preventing incoming user queries from utilizing the accelerator.

#### 2. Dynamic Batching (Naive Batch Schedulers)
Dynamic batching (standard in systems like NVIDIA Triton Inference Server for traditional CNNs/RNNs) introduces a client-side request queue with a timeout window (e.g., collect requests for 10ms or until batch size 16 is reached). While this decouples client arrival times from batch creation, it remains fundamentally **request-level synchronous**. Once execution begins, the entire batch runs as an immutable unit until the slowest sequence terminates. It fails to address the sequence length disparity inherent to autoregressive generation.

#### 3. Iteration-Level Continuous Batching (Orca / vLLM Paradigm)
Continuous batching abandons request-level scheduling entirely, descending to the **iteration level (per-token forward pass)**. Instead of treating a batch as an immutable set of requests, the batch is modeled as a set of dynamic execution slots.
At the completion of iteration step $T$:
1. The engine scans the emitted token IDs across all active slots.
2. Any slot that produced an `<EOS>` token, a user-defined stop sequence, or reached its configured maximum output limit is **immediately retired**.
3. The retired sequence's virtual memory blocks in the PagedAttention allocator are released back to the free physical pool.
4. The newly vacated slot is **immediately allocated** to an incoming request from the prefill queue or an evicted sequence awaiting restoration.
5. In iteration step $T+1$, the GPU forward pass executes with zero padding bubbles, mixing active decodes with newly admitted prefill tokens.

---

### 1.2 GPU Execution Physics: Prefill (GEMM) vs Decode (GEMV) Asymmetry

The fundamental physics governing GPU execution dictates why iteration-level batching requires careful hardware sympathetic co-design.

```
========================================================================================================================
                                PREFILL VS DECODE ROOFLINE EXECUTION PHYSICS
========================================================================================================================

  [ PREFILL PHASE ] (Compute-Bound / GEMM)
  Input: N Prompt Tokens concurrently
  Arithmetic Intensity: ~150 - 300 FLOPs/Byte
  GPU Hardware Regime: Tensor Core compute bound. Memory bandwidth is NOT the bottleneck.
  Execution Time: Scaling linearly with N prompt tokens:
                  T_prefill ≈ (2 * P * N) / Peak_Compute_FLOPs

  [ DECODE PHASE ] (Memory-Bandwidth Bound / GEMV)
  Input: 1 Token per sequence in batch
  Arithmetic Intensity: ~Batch_Size FLOPs/Byte (e.g., B=16 -> 16 FLOPs/Byte << Ridge Point)
  GPU Hardware Regime: HBM3e Memory-Bandwidth saturated. Tensor Cores are largely starved!
  Execution Time: Governed by reading entire model weights (2 * P bytes) plus active KV-cache:
                  T_decode ≈ (2 * P + Active_KV_Bytes) / Peak_HBM_Bandwidth
========================================================================================================================
```

Modern GPU accelerators (such as the NVIDIA H100 SXM5 with 989 TFLOP/s dense FP16 compute and 3.35 TB/s HBM3 bandwidth) exhibit a **Roofline Ridge Point** ($I_{\text{ridge}}$):
$$I_{\text{ridge}} = \frac{\text{Peak Compute Performance}}{\text{Peak Memory Bandwidth}} = \frac{989 \times 10^{12} \text{ FLOP/s}}{3.35 \times 10^{12} \text{ Bytes/s}} \approx 295 \text{ FLOPs/Byte}$$

* **Prefill Arithmetic Intensity:** When processing a prompt of length $S=1024$, all $S$ tokens are multiplied by the static weight matrices simultaneously. The model weights are loaded from HBM once and reused across all 1024 tokens. The arithmetic intensity easily exceeds $200\text{--}300 \text{ FLOPs/Byte}$, fully saturating the Tensor Cores and operating at near-peak MFU (Model FLOPs Utilization).
* **Decode Arithmetic Intensity:** When generating a single token for a batch of $B=16$ sequences, the model weights (e.g., 140 GB for LLaMA-3-70B in FP16) must be read from HBM across the memory bus to perform a matrix-vector product with only 16 vectors. The arithmetic intensity is approximately $16 \text{ FLOPs/Byte}$, which is **over 18x below the roofline ridge point**. The GPU execution time is completely dominated by memory bus latency; the Tensor Cores sit idle for over 90% of the cycle time.

Continuous batching leverages this asymmetry: by slotting new prompt prefills alongside existing decode steps, an engine can "piggyback" decode vector operations onto the compute-bound matrix multiplications of prefill, dramatically increasing operational efficiency.

---

### 1.3 Chunked Prefill & Piggybacking: Eliminating Latency Jitter

While naive continuous batching eliminates padding waste, it introduces a severe production pathological failure: **Decode Latency Jitter (TPOT Spikes)**.

Suppose an engine is actively decoding 32 interactive chat sequences, maintaining a smooth, human-conversational TPOT of 35 ms per token. Suddenly, a client submits a 4,000-token document summarization prompt. If the continuous batcher admits this 4,000-token prompt in a single iteration step, the GPU must execute a massive compute-bound prefill GEMM. The execution time for that single iteration step skyrockets from 35 ms to **650 ms**.

For all 32 existing interactive users, the stream of text freezes for over half a second. This violates strict P99 TPOT Service Level Objectives (SLOs).

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                             CHUNKED PREFILL INTERLEAVING TOPOLOGY                                 │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│  WITHOUT CHUNKED PREFILL (Head-of-Line Decode Freeze):                                            │
│  Step T:   [ 32 Decode Tokens ] ──────────────────────────────────────────► Step Time: 35 ms      │
│  Step T+1: [ 32 Decode Tokens ] + [ Giant 4,000-token Prefill ] ──────────► Step Time: 650 ms!    │
│            └──► SEVERE TPOT JITTER! Interactive clients experience 650ms stutter!                 │
│                                                                                                   │
│  WITH CHUNKED PREFILL (SARATHI / vLLM Chunking Architecture):                                     │
│  Prompt is sliced into uniform chunks: C_budget = 512 tokens.                                     │
│  Step T+1: [ 32 Decode Tokens ] + [ Chunk 1: 512 tokens ] ────────────────► Step Time: 68 ms      │
│  Step T+2: [ 32 Decode Tokens ] + [ Chunk 2: 512 tokens ] ────────────────► Step Time: 69 ms      │
│  Step T+3: [ 32 Decode Tokens ] + [ Chunk 3: 512 tokens ] ────────────────► Step Time: 68 ms      │
│  ...                                                                                              │
│  Step T+8: [ 32 Decode Tokens ] + [ Chunk 8: 416 tokens ] ────────────────► Step Time: 62 ms      │
│            └──► Transition to RUNNING_DECODE; TTFT bounded, TPOT P99 preserved!                  │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Chunked Prefill Mechanics
Introduced in *Sarathi* and industrialized in *Sarathi-Serve* and modern *vLLM*, **Chunked Prefill** enforces a strict global iteration token budget:
$$B_{\text{budget}} = N_{\text{decode}} + N_{\text{prefill\_chunk}} \le \text{Max\_Batched\_Tokens} \quad (\text{e.g., } 2048 \text{ tokens})$$

1. **Prompt Chunking:** When an incoming request has a prompt length $S > C_{\text{budget}}$, the scheduler processes only the first $C_{\text{budget}}$ tokens in iteration $T$. The request enters state `RUNNING_PREFILL`.
2. **Intermediate KV-Cache Persistence:** The partial KV-cache corresponding to the processed chunk is stored in physical PagedAttention blocks in GPU HBM.
3. **Autoregressive State Maintenance:** In subsequent iterations, the request processes subsequent slices of the prompt, performing causal self-attention against its own previously cached KV blocks.
4. **Transition to Decode:** Once all $S$ tokens have been ingested, the request emits its very first output token, records its Time-To-First-Token (TTFT), and transitions to state `RUNNING_DECODE`.

By enforcing a uniform token budget per step, the iteration execution time remains strictly bounded, protecting P99 TPOT while providing steady progress on prefill queues.

---

### 1.4 Queue Topologies & Real-Time Scheduling Dynamics

A production continuous batching scheduler maintains three primary queue abstractions:

```
========================================================================================================================
                               CONTINUOUS SCHEDULER QUEUE TOPOLOGY
========================================================================================================================

     Incoming Requests ──► [ WAITING PREFILL QUEUE ] (FCFS / Priority / Shortest-Prompt-First)
                                       │
                                       ▼ (Admit chunk if GPU blocks & token budget available)
                           [ RUNNING BATCH SLOTS ]
                           ┌─────────────────────────────────────────────────────────────┐
                           │ Slot 0: Request A (RUNNING_DECODE - Step 42)                │
                           │ Slot 1: Request B (RUNNING_DECODE - Step 15)                │
                           │ Slot 2: Request C (RUNNING_PREFILL - Chunk 2/4)             │
                           │ Slot 3: Request D (RUNNING_DECODE - Step 03)                │
                           └──────────────────────┬──────────────────────────────────────┘
                                                  │
                 (Under HBM Memory Pressure)      │      (Ample HBM Headroom Available)
                 Evict Victim Sequence            │      Restore Preempted Sequence
                                  ▼               │                   ▲
                     [ SWAPPED HOST QUEUE ] ──────┴───────────────────┘
                     (Parked in Host DRAM via PCIe Gen5 Swapping)
========================================================================================================================
```

1. **Waiting Prefill Queue:** Unprocessed user prompts. Schedulers may employ First-Come-First-Served (FCFS) to prevent starvation, Shortest-Prompt-First (SPF) to optimize average TTFT, or Priority-Tiered queues to enforce enterprise SLAs.
2. **Running Batch Slots:** The collection of sequences actively scheduled in the current GPU execution step. Each sequence holds allocated physical blocks in the GPU HBM PagedAttention pool.
3. **Swapped Host Queue:** Sequences that were actively running but had to be preempted due to GPU HBM exhaustion. Their KV blocks reside in Host CPU DRAM, connected via the PCIe bus.

---

### 1.5 Memory Budget Tracking & The Two-Tier Preemption Controller

In classical operating systems, memory overcommitment is managed by virtual memory paging and swap space on NVMe storage. In LLM serving engines, memory overcommitment is **unavoidable** because output token counts cannot be determined *a priori*. 

If 64 concurrent sequences are admitted into the running batch, each sequence requires 1 new KV-cache token slot on every single iteration step. When sequence lengths cross a 16-token PagedAttention block boundary, the allocator must supply a brand-new physical block ($5.12 \text{ MB}$ for LLaMA-3-70B). 

If the GPU HBM free pool runs dry, the engine faces a critical architectural decision: **How to handle memory exhaustion without dropping requests or crashing the GPU kernel?**

```
┌────────────────────────────────────────┬──────────────────────────────────────────────────────────────────────┐
│ PREEMPTION STRATEGY                    │ SYSTEMS MECHANICS & ECONOMIC TRADEOFF                                │
├────────────────────────────────────────┼──────────────────────────────────────────────────────────────────────┤
│ 1. Host DRAM Swapping                  │ • Transfers all allocated physical KV blocks of the victim request   │
│    (PCIe Gen5 Transfer)                │   across the PCIe Gen5 x16 bus (64 GB/s) to Host CPU DRAM.          │
│                                        │ • Reclaims GPU HBM blocks immediately for surviving decode streams.   │
│                                        │ • Resumes execution by swapping blocks back when HBM becomes free.    │
│                                        │ • Economics: Fast for long sequences where recomputing is expensive. │
├────────────────────────────────────────┼──────────────────────────────────────────────────────────────────────┤
│ 2. Discard & Recompute                 │ • Completely deallocates the victim's GPU KV blocks back to the pool.│
│    (KV Cache Invalidation)             │ • Resets the request state back to WAITING_PREFILL.                  │
│                                        │ • Re-runs prompt prefill from scratch once GPU capacity clears.      │
│                                        │ • Economics: Optimal for short sequences where compute cost is lower │
│                                        │   than PCIe transfer overhead!                                       │
└────────────────────────────────────────┴──────────────────────────────────────────────────────────────────────┘
```

#### The Swapping vs. Recompute Economic Boundary
Let $L$ be the number of tokens accumulated in a sequence's KV-cache, $S_{\text{token}}$ be the memory footprint per token (bytes), $\text{BW}_{\text{PCIe}}$ be the effective bidirectional PCIe bandwidth, and $C_{\text{compute}}$ be the effective prefill compute throughput ($\text{FLOP/s}$).

The round-trip PCIe swapping latency (swap-out to CPU + swap-in to GPU) is:
$$T_{\text{swap}}(L) = 2 \times \frac{L \times S_{\text{token}}}{\text{BW}_{\text{PCIe}}}$$

The recomputation latency (re-running the prefill GEMM for $L$ tokens) is:
$$T_{\text{recompute}}(L) = \frac{2 \times P \times L}{C_{\text{compute}}}$$

Equating the two yields the **Preemption Crossover Boundary ($L^*$)**:
$$2 \times \frac{L^* \times S_{\text{token}}}{\text{BW}_{\text{PCIe}}} = \frac{2 \times P \times L^*}{C_{\text{compute}}} \implies \frac{S_{\text{token}}}{\text{BW}_{\text{PCIe}}} \lessgtr \frac{P}{C_{\text{compute}}}$$

Notice that sequence length $L$ cancels out of the first-order approximation! The decision of whether swapping is faster than recomputation is dictated by the ratio of **PCIe bandwidth to compute throughput**:
* On systems with dense compute and narrow PCIe (e.g., PCIe Gen4 x8 with 16 GB/s), **recomputation is frequently faster** than swapping for short-to-medium sequences.
* On modern platforms with high-bandwidth host interconnects (PCIe Gen5 x16 at 64 GB/s or NVIDIA Grace Hopper NVLink-C2C at 900 GB/s), **Host DRAM swapping is vastly superior**, avoiding wasted GPU FLOPs and reducing tail latency.

---

### 1.6 Real-Time Scheduling Loop Invariants

To guarantee formal correctness, freedom from deadlocks, and determinism under concurrent asynchronous traffic, a production continuous batching scheduler must maintain four inviolable invariants at every iteration boundary:

> [!IMPORTANT]
> **Scheduling Loop Invariant 1: Physical Block Conservation**
> At every iteration boundary $T$, the total number of physical blocks across the GPU HBM pool, the Host DRAM pool, and unallocated free lists must equal the static initial pool capacity:
> $$N_{\text{total\_gpu}} = N_{\text{free\_gpu}} + \sum_{r \in \text{Running}} |\text{Blocks}_{\text{gpu}}(r)|$$
> $$N_{\text{total\_host}} = N_{\text{free\_host}} + \sum_{r \in \text{Swapped}} |\text{Blocks}_{\text{host}}(r)|$$

> [!IMPORTANT]
> **Scheduling Loop Invariant 2: Decode Forward Progress Guarantee**
> A running decode sequence must NEVER be stalled due to lack of a physical block within an active iteration. If $\text{Free\_Blocks}_{\text{gpu}} < N_{\text{decode\_crossing\_boundary}}$, the preemption controller MUST preempt sufficient victim sequences *prior* to executing the forward pass.

> [!IMPORTANT]
> **Scheduling Loop Invariant 3: Zero-Bubble Slot Immediate Recycling**
> If sequence $r$ emits an `<EOS>` token at iteration $T$, its physical blocks MUST be returned to $N_{\text{free\_gpu}}$ before the admission check of iteration $T+1$, ensuring the slot can be populated with zero bubble insertion.

> [!IMPORTANT]
> **Scheduling Loop Invariant 4: Token Budget Hard Ceiling**
> In any iteration step $T$, the sum of all active decode tokens and newly admitted prefill chunk tokens must not exceed the hardware-calibrated budget:
> $$N_{\text{active\_decode}} + N_{\text{prefill\_chunk}} \le \text{Max\_Batched\_Tokens}$$
> This guarantees that step execution latency does not exceed the P99 TPOT latency threshold.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

A rigorous understanding of inference scheduling requires formal mathematical quantification of memory waste, throughput speedup bounds, and latency distribution dynamics.

---

### 2.1 Formal Derivation of Static Batching Padding Waste

Consider a static batch of size $B$. Each request $i \in \{1, \dots, B\}$ has an arrival prompt length $S_i$ and a generation output length $O_i$. The total sequence length for request $i$ is:
$$L_i = S_i + O_i$$

In static batching, the prefill phase is padded to $\max_{j}(S_j)$, and the decode phase must run for $\max_{j}(O_j)$ iterations. Therefore, every sequence in the batch is padded to the maximum batch length:
$$L_{\text{batch\_max}} = \max_{1 \le j \le B}(S_j) + \max_{1 \le j \le B}(O_j) \ge \max_{1 \le j \le B}(L_j)$$

The total number of useful tokens processed by the GPU is:
$$U_{\text{tokens}} = \sum_{i=1}^B L_i = \sum_{i=1}^B (S_i + O_i)$$

The total number of tokens computed by the GPU (including padding tokens) is:
$$C_{\text{tokens}} = B \times \left( \max_{1 \le j \le B}(S_j) + \max_{1 \le j \le B}(O_j) \right)$$

We define the **Static Batching Padding Waste Fraction ($W_{\text{static}}$)** as the ratio of wasted padding tokens to total computed tokens:
$$W_{\text{static}} = 1 - \frac{U_{\text{tokens}}}{C_{\text{tokens}}} = 1 - \frac{\sum_{i=1}^B (S_i + O_i)}{B \times \left( \max_j S_j + \max_j O_j \right)}$$

#### Mathematical Proof Under Skewed Pareto Distributions
In real-world LLM workloads, sequence lengths follow a heavy-tailed power-law (Pareto) distribution:
$$P(L > x) = \left( \frac{x_m}{x} \right)^\alpha \quad \text{for } x \ge x_m, \quad \alpha \in (1.1, 1.5)$$

For a sample of size $B$, the expected value of the sample maximum $\mathbb{E}[\max_{1 \le i \le B}(L_i)]$ scales asymptotically as:
$$\mathbb{E}[\max_{1 \le i \le B}(L_i)] \approx x_m B^{1/\alpha}$$

While the expected sum of lengths scales linearly with $B$:
$$\mathbb{E}\left[ \sum_{i=1}^B L_i \right] = B \times \mathbb{E}[L] = B \times \frac{\alpha x_m}{\alpha - 1}$$

Substituting these expected values into the waste formula:
$$\mathbb{E}[W_{\text{static}}] \approx 1 - \frac{B \times \frac{\alpha x_m}{\alpha - 1}}{B \times x_m B^{1/\alpha}} = 1 - \frac{\alpha}{\alpha - 1} B^{-1/\alpha}$$

As batch size $B$ increases, $B^{-1/\alpha} \to 0$. For typical values $\alpha = 1.2$ and $B = 32$:
$$\mathbb{E}[W_{\text{static}}] \approx 1 - \frac{1.2}{0.2} \times 32^{-1/1.2} = 1 - 6 \times 32^{-0.833} = 1 - 6 \times 0.0556 = 1 - 0.334 = 0.666 \implies 66.6\% \text{ waste}$$

Thus, under heavy-tailed production traffic, **static batching mathematically guarantees that over 65% to 75% of GPU compute and memory bandwidth is wasted on padding tokens**.

---

### 2.2 Continuous Batching Throughput Speedup Upper Bound

In continuous batching, completed sequences are retired immediately. Consequently, the effective batch size $B_{\text{eff}}(t)$ remains clamped to the maximum permissible slot limit $B_{\text{target}}$:
$$B_{\text{eff}}(t) = B_{\text{target}} \quad \forall t$$

In contrast, under static batching, the effective number of active (non-padded) sequences $B_{\text{active}}(t)$ decreases monotonically from $B$ to 1 as sequences terminate:
$$B_{\text{active}}(t) = \sum_{i=1}^B \mathbb{I}(t \le L_i)$$

The total wall-clock time required to process a fixed dataset of $N$ requests under static batching (partitioned into $K = N / B$ static batches) is:
$$T_{\text{static}} = \sum_{k=1}^K t_{\text{step}} \times \left( \max_{i \in \text{Batch}_k}(S_i) + \max_{i \in \text{Batch}_k}(O_i) \right)$$

Under continuous batching with immediate slot refill, the total wall-clock time is governed strictly by the total volume of useful tokens divided by the sustained effective batch size:
$$T_{\text{continuous}} = \sum_{i=1}^N \frac{L_i \times t_{\text{step}}}{B_{\text{target}}}$$

The theoretical throughput speedup factor $\mathcal{S}$ is:
$$\mathcal{S} = \frac{\text{Throughput}_{\text{continuous}}}{\text{Throughput}_{\text{static}}} = \frac{T_{\text{static}}}{T_{\text{continuous}}} = \frac{\sum_{k=1}^{N/B} \left( \max_{i \in \text{Batch}_k} S_i + \max_{i \in \text{Batch}_k} O_i \right)}{\frac{1}{B_{\text{target}}} \sum_{i=1}^N L_i}$$

When $B_{\text{target}} = B$, this simplifies directly to the inverse of the compute efficiency:
$$\mathcal{S} = \frac{1}{1 - W_{\text{static}}}$$

For our empirical waste value $W_{\text{static}} = 72.9\%$:
$$\mathcal{S} = \frac{1}{1 - 0.729} = \frac{1}{0.271} \approx 3.69\times \text{ Throughput Multiplier}$$

This formal derivation perfectly predicts the empirical $3.60\times$ speedup verified in our production C++20 lab.

---

### 2.3 TTFT vs TPOT Pareto Frontier & Chunk Budget Optimization

The latency profile of an inference engine is characterized by two distinct metrics:
1. **Time-To-First-Token (TTFT):** The duration from request submission until the first generated token is delivered to the client. Reflects prompt prefill responsiveness.
2. **Time-Per-Output-Token (TPOT):** The inter-token latency during autoregressive decode. Reflects the smoothness of streaming generation.

Let $C$ denote the chunked prefill budget (number of prefill tokens processed per iteration).
* If $C \to \infty$ (unchunked prefill): TTFT is minimized for the arriving request because its entire prompt is processed in one step. However, existing decode requests suffer a massive TPOT spike ($\text{TPOT} \propto C$).
* If $C \to 0$ (prefill starvation): TPOT is minimized (fast decode steps of ~35ms), but arriving requests wait in queues indefinitely, causing TTFT $\to \infty$.

```
       TPOT (ms)
          ▲
   200 ms │           * Unchunked Prefill (C = 4096)
          │            \
   150 ms │             \
          │              * Large Chunk (C = 1024)
   100 ms │               \
          │                * OPTIMAL KNEE: C* = 512 tokens (TPOT ≤ 60ms SLA)
    50 ms │                 \
          │                  * Small Chunk (C = 128)
     0 ms └───────────────────*────────────────────────────► TTFT (s)
          0 s                 2 s                         10 s
```

To find the optimal chunk budget $C^*$, we formulate a constrained optimization problem:
$$\min_{C} \mathbb{E}[\text{TTFT}(C)] \quad \text{subject to} \quad \text{P99}(\text{TPOT}(C)) \le \text{SLO}_{\text{tpot}}$$

The forward pass duration for an iteration with $B_{\text{dec}}$ decode sequences and $C$ prefill tokens is:
$$t_{\text{iter}}(C) = \max\left( \frac{2 P C}{C_{\text{peak}}}, \frac{2 P + \sum_{i=1}^{B_{\text{dec}}} \text{KV}_i}{\text{BW}_{\text{HBM}}} \right) + t_{\text{sched}}$$

Because decode latency is memory-bound, increasing $C$ from $0$ up to the point where compute time matches memory time comes **at zero marginal latency cost**! This defines the **Roofline Balanced Chunk Size ($C_{\text{balance}}$)**:
$$\frac{2 P C_{\text{balance}}}{C_{\text{peak}}} = \frac{2 P + B_{\text{dec}} \bar{L}_{\text{kv}} S_{\text{token}}}{\text{BW}_{\text{HBM}}}$$

Solving for $C_{\text{balance}}$:
$$C_{\text{balance}} = \frac{C_{\text{peak}}}{2 P} \times \left( \frac{2 P + B_{\text{dec}} \bar{L}_{\text{kv}} S_{\text{token}}}{\text{BW}_{\text{HBM}}} \right)$$

For NVIDIA H100 ($C_{\text{peak}} = 989 \text{ TFLOP/s}$, $\text{BW}_{\text{HBM}} = 3.35 \text{ TB/s}$) and LLaMA-3-70B ($P = 70 \times 10^9$, $B_{\text{dec}} = 32$, $\bar{L} = 1024$ tokens):
$$\text{Memory Time} = \frac{140 \times 10^9 + 32 \times 1024 \times 327{,}680}{3.35 \times 10^{12}} = \frac{140 \times 10^9 + 10.73 \times 10^9}{3.35 \times 10^{12}} \approx 0.045 \text{ seconds} = 45 \text{ ms}$$

Now, calculate how many prefill tokens $C$ can be computed in 45 ms:
$$C_{\text{balance}} = \frac{0.045 \times 989 \times 10^{12}}{2 \times 70 \times 10^9} = \frac{44.5 \times 10^{12}}{140 \times 10^9} \approx 317 \text{ tokens}$$

> [!TIP]
> **Staff Architectural Rule of Thumb:**
> For 70B models on H100 hardware, a chunk size of **$C^* \approx 512$ tokens** sits directly at the optimal knee: it completely fills the memory-bandwidth idle time of decode with useful GEMM compute, bounding P99 TPOT while dramatically reducing TTFT.

---

## 3. 🏛️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

To visualize the low-level mechanics of continuous batching, memory block management, and preemption transitions, the following system blueprints capture the runtime flow.

---

### 3.1 Planetary Iteration-Level Continuous Batching Architecture

```
========================================================================================================================
                                PLANETARY CONTINUOUS BATCHING ENGINE ARCHITECTURE
========================================================================================================================

  [ CLIENT INGRESS ]   User Prompts (Streaming gRPC / HTTP/2 SSE)
                              │
                              ▼
  [ REQUEST QUEUE ]    ┌─────────────────────────────────────────────────────────────┐
                       │ WAITING PREFILL QUEUE: [ Req 101 ] ──► [ Req 102 ] ──► ...  │
                       └──────────────────────────────┬──────────────────────────────┘
                                                      │
                                                      ▼
  [ DYNAMIC SCHEDULER ]┌─────────────────────────────────────────────────────────────┐
                       │ ITERATION CONTROLLER                                        │
                       │ 1. EOS Scan & Slot Deallocation                             │
                       │ 2. KV-Memory Headroom Check (Predict Next Token Allocations)│
                       │ 3. Preemption Controller (Host DRAM Swap vs Evict Recompute)│
                       │ 4. Chunked Prefill Budget Ingestion                         │
                       └──────────────────────────────┬──────────────────────────────┘
                                                      │
                       ┌──────────────────────────────┴──────────────────────────────┐
                       ▼                                                             ▼
  [ VIRTUAL MEMORY MANAGER (PagedAttention) ]                  [ ACCELERATOR EXECUTION ENGINE ]
  ┌──────────────────────────────────────────────┐             ┌──────────────────────────────────────────────┐
  │ Physical GPU HBM Pool: 1,500 Blocks (7.5 GB) │             │ Tensor Parallel Multi-GPU Workers (TP=4/8)   │
  │ Physical Host DRAM Pool: 6,000 Blocks (30 GB)│             │ • Fused Attention Kernels (PagedFlashAttn)   │
  │ Logical Block Table: Req_ID ──► [B4, B12...] │             │ • Dense GEMM Prefill Chunk Forward Pass      │
  │ Free List Tracker & Ref-Count Garbage Col.   │             │ • GEMV Autoregressive Decode Step            │
  └──────────────────────────────────────────────┘             └──────────────────────────────────────────────┘
                               │                                                             │
                               └──────────────────────┬──────────────────────────────────────┘
                                                      │
                                                      ▼
  [ STREAMING EGRESS ] Token Sampler ──► Detokenizer ──► Stream Output Token to Client
========================================================================================================================
```

---

### 3.2 Dynamic Scheduling Timeline Trace (Step T, Step T+1, Step T+2)

The following ASCII trace illustrates the zero-bubble lifecycle of slots across successive iterations:

```
========================================================================================================================
                        CONTINUOUS BATCHING DYNAMIC SCHEDULING TIMELINE TRACE
========================================================================================================================

  ITERATION STEP T:
  Slot 0: Req A (Decode Step 42) ──► Generates Token "system"   ──► Retains GPU Blocks [14, 28, 92]
  Slot 1: Req B (Decode Step 12) ──► Generates Token "consensus"──► Retains GPU Blocks [03]
  Slot 2: Req C (Decode Step 89) ──► Generates Token <EOS>!     ──► EMITS TERMINATION SIGNAL!
  Slot 3: Req D (Decode Step 03) ──► Generates Token "distributed"──► Retains GPU Blocks [77]

  BOUNDARY INTER-STEP PHASE (Zero-Bubble Slot Recycling):
  1. Slot 2 terminates: Req C marked COMPLETED.
  2. Free GPU Blocks [11, 45, 62, 83] returned to Free-List immediately!
  3. Free GPU Block Count increases: 2 ──► 6 available blocks.
  4. Scheduler checks Waiting Queue: Req E (Prompt = 32 tokens) admitted into Slot 2!

  ITERATION STEP T+1 (Zero-Bubble Insertion):
  Slot 0: Req A (Decode Step 43) ──► Generates Token "architecture"──► Crosses Block Boundary -> Allocs Block 93!
  Slot 1: Req B (Decode Step 13) ──► Generates Token "requires"    ──► Stays in Block 03
  Slot 2: Req E (PREFILL PASS)   ──► Processes 32 Prompt Tokens!  ──► Computes KV in 1 pass! Generates First Token!
  Slot 3: Req D (Decode Step 04) ──► Generates Token "storage"     ──► Stays in Block 77

  BOUNDARY INTER-STEP PHASE:
  1. Req E completes prefill -> Transitions to RUNNING_DECODE in Slot 2.
  2. All 4 slots remain 100% productive. Zero padding operations executed!

  ITERATION STEP T+2:
  Slot 0: Req A (Decode Step 44) ──► Generates Token "reliability"
  Slot 1: Req B (Decode Step 14) ──► Generates Token "proofs"
  Slot 2: Req E (Decode Step 01) ──► Generates Token "The" (Second token generated!)
  Slot 3: Req D (Decode Step 05) ──► Generates Token "engines"
========================================================================================================================
```

---

### 3.3 Iteration Step State Machine & Control Flow

The exact algorithmic state transitions executed by the engine loop:

```
                      ┌──────────────────────────────────────┐
                      │      START OF ITERATION STEP T       │
                      └──────────────────┬───────────────────┘
                                         │
                                         ▼
                      ┌──────────────────────────────────────┐
                      │ 1. SCAN COMPLETED SEQUENCES          │
                      │    Check <EOS> or max_output_tokens  │
                      └──────────────────┬───────────────────┘
                                         │
                         ┌───────────────┴───────────────┐
                         ▼                               ▼
                 [ Found Completed ]             [ No Terminations ]
                         │                               │
                         ▼                               │
        ┌──────────────────────────────────┐             │
        │ Deallocate Paged GPU Blocks      │             │
        │ Mark Request COMPLETED           │             │
        │ Remove from Running Batch        │             │
        └────────────────┬─────────────────┘             │
                         │                               │
                         ├───────────────────────────────┘
                         ▼
        ┌──────────────────────────────────────────────────┐
        │ 2. PREDICT DECODE MEMORY DEMAND                  │
        │    Identify sequences crossing Block Boundary:   │
        │    (seq_len % BLOCK_SIZE == 0)                   │
        │    Required_Blocks = Count(Crossing_Sequences)   │
        └────────────────┬─────────────────────────────────┘
                         │
             ┌───────────┴───────────┐
             ▼                       ▼
    [ Free_Blocks >= Demand ] [ Free_Blocks < Demand ]
             │                       │ (HBM Exhaustion Hazard!)
             │                       ▼
             │        ┌──────────────────────────────────────┐
             │        │ 3. TRIGGER PREEMPTION CONTROLLER     │
             │        │    Select Victim (LIFP / Priority)   │
             │        │    Swap to Host DRAM via PCIe OR     │
             │        │    Evict and Reset for Recompute     │
             │        └──────────────┬───────────────────────┘
             │                       │
             ├───────────────────────┘
             ▼
        ┌──────────────────────────────────────────────────┐
        │ 4. RESTORE SWAPPED REQUESTS (If HBM Headroom > 8)│
        │    Swap-in Host blocks to GPU HBM over PCIe      │
        └────────────────┬─────────────────────────────────┘
                         │
                         ▼
        ┌──────────────────────────────────────────────────┐
        │ 5. ADMIT CHUNKED PREFILL REQUESTS                │
        │    Budget = min(Max_Batched_Tokens - Decodes,    │
        │                 Chunk_Budget)                    │
        │    Slice prompt, allocate blocks, attach to batch│
        └────────────────┬─────────────────────────────────┘
                         │
                         ▼
        ┌──────────────────────────────────────────────────┐
        │ 6. DISPATCH HARDWARE FORWARD PASS                │
        │    Execute Fused Chunked Prefill + Decode Step   │
        │    Advance hardware clock by Roofline Duration   │
        └────────────────┬─────────────────────────────────┘
                         │
                         ▼
        ┌──────────────────────────────────────────────────┐
        │ 7. ADVANCE DECODE TOKENS & SAMPLE OUTPUTS        │
        │    Record TTFT for new decodes; Record TPOT      │
        └────────────────┬─────────────────────────────────┘
                         │
                         ▼
                      ┌──────────────────────────────────────┐
                      │       END OF ITERATION STEP T        │
                      └──────────────────────────────────────┘
```

---

### 3.4 Preemption State Machine Transitions

```
               [ NEW REQUEST INGRESS ]
                          │
                          ▼
               ┌──────────────────────┐
               │   WAITING_PREFILL    │◄───────────────────────────┐
               └──────────┬───────────┘                            │
                          │                                        │
           (Admit Chunk)  │                                        │
                          ▼                                        │
               ┌──────────────────────┐                            │
               │   RUNNING_PREFILL    │                            │
               └──────────┬───────────┘                            │
                          │                                        │
   (All Prompt Ingested)  │                                        │
                          ▼                                        │
               ┌──────────────────────┐                            │
         ┌────►│    RUNNING_DECODE    │                            │
         │     └──────────┬───────────┘                            │
         │                │                                        │
         │ (HBM Cleared)  │ (HBM Exhaustion:                       │ (Host DRAM Full:
         │ Swap-In        │  Free_Blocks < Needed)                 │  Evict Recompute)
         │                ▼                                        │
         │     ┌──────────────────────┐                            │
         └─────┤   SWAPPED_TO_HOST    │                            │
               └──────────┬───────────┘                            │
                          │                                        │
                          │ (Host DRAM Eviction / Recompute Policy)│
                          ▼                                        │
               ┌──────────────────────┐                            │
               │ PREEMPTED_RECOMPUTE  ├────────────────────────────┘
               └──────────────────────┘
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

The companion production lab `day_58_continuous_batching_engine.cpp` is a 100% complete, fully compilable modern C++20 reference implementation of an iteration-level continuous batching scheduler and simulation harness. It includes zero placeholders, zero TODOs, and compiles cleanly with zero warnings under:
```bash
clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Werror day_58_continuous_batching_engine.cpp -o day_58_continuous_batching_engine
```

### Complete Source Code (`day_58_continuous_batching_engine.cpp`)

```cpp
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
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Deploying iteration-level continuous batchers at hyperscale reveals severe failure modes that do not exist in traditional static inference pipelines. This section examines these edge cases and provides the architectural defenses implemented in production systems.

---

### 5.1 Decode Starvation from Giant Prefill Bursts ("The Elephant Flow Problem")

#### Pathological Failure Mode
In systems without chunked prefill, if the scheduler prioritizes prefill requests (to optimize TTFT), a sudden burst of long-context requests (e.g., ten concurrent 32,000-token PDF ingestion requests) will monopolize the accelerator. Because processing a 32,000-token prompt consumes the entire compute budget, existing interactive chat decodes are starved for multiple seconds. The P99 TPOT degrades from 40 ms to several thousand milliseconds, breaching client SLOs.

#### Root Cause Analysis
Uncapped prefill admission treats incoming prompts as monolithic tasks. Under heavy prompt arrival rates, the scheduler starves the decode queue, creating extreme tail jitter.

#### Architectural Hardening
1. **Strict Token Budget Slicing:** As implemented in `ContinuousSchedulerConfig::chunked_prefill_budget = 512`, prefill tasks must be chopped into uniform slices.
2. **Deficit Round-Robin / Weighted Fair Queueing (WFQ):** Assign explicit SLA weights between prefill tokens and decode tokens. In each iteration, reserve at least $80\%$ of execution slots for active decodes, filling only the remaining headroom with prefill chunks.
3. **Decoupled Prefill/Decode Disaggregation:** In ultra-scale clusters (e.g., Splitwise, DistServe), physically disaggregate the cluster into dedicated **Prefill Nodes** (optimized for compute/GEMM) and **Decode Nodes** (optimized for HBM bandwidth/GEMV), transferring KV-caches over high-speed RDMA (RoCEv2).

---

### 5.2 GPU HBM Memory Deadlock (Simultaneous Multi-Sequence Block Request)

#### Pathological Failure Mode
Suppose an engine has $N=64$ actively decoding sequences and only $2$ physical blocks remaining in the GPU HBM pool. At iteration $T+1$, 10 sequences happen to cross their 16-token PagedAttention block boundary simultaneously. 
If the scheduler does not anticipate this demand, each thread or stream attempts to allocate a block from the pool. After 2 blocks are allocated, the remaining 8 sequences cannot proceed. If the allocator blocks or returns an error, the CUDA kernel panics or crashes with an unrecoverable out-of-memory exception.

#### Root Cause Analysis
Failure to predict lookahead memory requirements. Autoregressive decoding is stateful: sequences grow monotonically.

#### Architectural Hardening
1. **Pre-Step Demand Forecasting:** Before launching the CUDA forward kernel, the scheduler executes **Step 2** of the scheduling loop:
   ```cpp
   size_t blocks_needed_for_decode = 0;
   for (const auto& req : running_batch_) {
       if (req->state == RequestState::RUNNING_DECODE) {
           if ((req->prompt_tokens + req->decode_generated_tokens) % BLOCK_SIZE == 0) {
               blocks_needed_for_decode++;
           }
       }
   }
   ```
2. **Atomic Watermark Preemption:** If $\text{Free\_GPU\_Blocks} < \text{blocks\_needed\_for\_decode} + \text{SAFETY\_WATERMARK}$, the scheduler proactively evicts victim sequences *before* submitting work to the GPU.
3. **Emergency Discard Fallback:** If Host DRAM is also exhausted, immediately transition victim sequences to `PREEMPTED_RECOMPUTE`, freeing their physical blocks to guarantee that at least one sequence can make forward progress, completely eliminating deadlocks.

---

### 5.3 Preemption Thrashing (Ping-Pong Swapping Over PCIe)

#### Pathological Failure Mode
When concurrency oscillates around the physical HBM capacity threshold, the engine falls into **Preemption Thrashing**. Sequence A is swapped to Host DRAM to let Sequence B decode. In the very next iteration, Sequence B finishes or needs memory, and Sequence A is swapped back in over PCIe. Transferring gigabytes of KV-cache back and forth saturates the PCIe bus (64 GB/s), causing GPU execution bubbles and ballooning latency.

#### Root Cause Analysis
Lack of hysteresis and admission damping in the preemption state machine.

#### Architectural Hardening
1. **Preemption Hysteresis Margin:** Once a request is swapped out, it is not eligible for swap-in until the free GPU memory exceeds the candidate's requirement plus an explicit safety buffer:
   ```cpp
   size_t needed = candidate->host_block_table.size() + 1;
   if (mem_mgr_.free_gpu_blocks() >= needed + blocks_needed_for_decode + 8) {
       // Only swap back if ample headroom exists!
   }
   ```
2. **Minimum Residency Time:** Enforce that preempted sequences remain in Host DRAM for a minimum duration (e.g., 50 ms) to allow active GPU sequences to reach completion and release memory naturally.
3. **Adaptive Concurrency Throttle:** If the swap rate exceeds a threshold (e.g., $> 5\%$ of iterations), dynamically reduce `max_num_seqs` to throttle ingress.

---

### 5.4 Tokenizer EOS Ambiguity and Rogue Generation Loops

#### Pathological Failure Mode
A client submits a prompt with a system instruction that suppresses `<EOS>` generation, or the model falls into a degenerate repetition loop (e.g., "the same, the same, the same..."). The sequence runs indefinitely until hitting the global model context limit (e.g., 128,000 tokens), silently consuming dozens of physical KV blocks and starving other clients.

#### Architectural Hardening
1. **Strict Client-Side Hard Bounds:** Enforce `max_output_tokens` at the gateway API layer (e.g., default 4096 tokens).
2. **Repetition Penalty & Degeneracy Watchdogs:** On-chip logits processors monitoring token entropy and ngram repetition. If a sequence repeats an identical 16-token pattern $K$ times, forcefully inject an `<EOS>` token and retire the sequence.
3. **Context Length Quota Eviction:** If an individual request consumes more than $25\%$ of the total available GPU KV cache, flag it for preemption or move it to a dedicated long-context pool.

---

### 5.5 Distributed Tensor Parallel Desynchronization

#### Pathological Failure Mode
In a Tensor Parallel setup across 8 GPUs ($\text{TP}=8$), model layers and KV heads are sharded across accelerators. If one GPU rank experiences a minor PCIe stall or non-deterministic token sampling result, it might decide to retire or preempt a sequence while other ranks attempt to execute a decode step. This results in an unrecoverable NCCL collective timeout (e.g., `NCCL WARN: Call to connect returned Connection refused`).

#### Architectural Hardening
1. **Centralized Scheduling Leader:** The continuous batching scheduler must run **strictly as a centralized controller** on Rank 0 (or a dedicated orchestrator process).
2. **Deterministic Metadata Broadcasting:** Before every iteration step, Rank 0 broadcasts the exact scheduling metadata (active sequence IDs, chunk sizes, block table pointers, and preemption commands) to all TP worker ranks via a fast CPU shared-memory ring buffer or CUDA IPC broadcast. Worker GPUs never make independent scheduling decisions.
3. **Lockstep Block Allocation:** Ensure identical physical block indices are allocated across all TP ranks so that KV-cache addresses remain completely synchronized.

---

## 6. 📊 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

Infrastructure engineering interviews at Tier-1 AI companies evaluate continuous batching across clear seniority boundaries:

```
┌────────────────────────┬──────────────────────────────────────────────┬──────────────────────────────────────────────┐
│ SYSTEM DIMENSION       │ SENIOR SYSTEMS ENGINEER (L5)                 │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+) │
├────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ Batching Paradigms     │ • Understands why static batching wastes GPU │ • Derives exact padding waste formulas under │
│ & Mechanics            │   capacity due to sequence length variance.  │   Pareto distributions (W_static >= 70%).    │
│                        │ • Explains Orca iteration-level scheduling.  │ • Quantifies arithmetic intensity shift from │
│                        │ • Identifies EOS token detection loop.       │   GEMV decode to piggybacked GEMM prefill.   │
├────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ Latency SLAs           │ • Defines TTFT and TPOT.                     │ • Solves the TTFT vs TPOT Pareto trade-off.  │
│ (TTFT vs TPOT)         │ • Recommends chunked prefill conceptually to │ • Calculates the Roofline-balanced chunk     │
│                        │   reduce decode jitter.                      │   size (C*) matching memory-bandwidth time.  │
├────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ KV-Cache Virtual       │ • Uses PagedAttention block tables.          │ • Proves block conservation invariants and   │
│ Memory Management      │ • Allocates and frees blocks on completion.  │   designs two-tier GPU/Host DRAM allocators. │
│                        │ • Understands internal vs external frag.     │ • Implements copy-on-write fork for parallel │
│                        │                                              │   speculative decoding trees.                │
├────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ Preemption Economics   │ • Knows that requests can be swapped to CPU  │ • Formulates exact crossover point (L*)      │
│ & Overcommitment       │   or recomputed when memory is full.         │   where recompute is faster than PCIe swap.  │
│                        │ • Implements basic victim selection.         │ • Designs preemption hysteresis to prevent   │
│                        │                                              │   PCIe thrashing; models deadlock safety.    │
├────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ Distributed Inference  │ • Aware of Tensor Parallelism (TP) and       │ • Architectures disaggregated prefill/decode │
│ Architecture           │   Pipeline Parallelism (PP).                 │   clusters (Splitwise/DistServe) over RDMA.  │
│                        │ • Understands all-reduce synchronization.    │ • Enforces lockstep leader-follower metadata │
│                        │                                              │   broadcast to prevent NCCL desync hangs.    │
└────────────────────────┴──────────────────────────────────────────────┴──────────────────────────────────────────────┘
```

---

## 7. 🔬 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

To cement theoretical mastery into visceral systems intuition, execute the following three engineering crucibles using our production harness.

---

### Crucible 1: Benchmarking Static vs. Continuous Batching Throughput

#### Objective
Empirically verify the $3.6\times$ throughput speedup and $72.9\%$ bubble waste elimination under skewed production traffic.

#### Execution Steps
1. Navigate to your terminal and compile the companion lab:
   ```bash
   clang++ -std=c++20 -O3 -pthread -Wall -Wextra -Werror \
       /Users/thaihai-swe/Desktop/my-prompt/CS_AND_SYSTEMS_ENGINEERING/PILLAR_10_AI_AND_ML_SYSTEMS_INFRASTRUCTURE/day_58_continuous_batching_engine.cpp \
       -o /tmp/day_58_engine
   ```
2. Execute the benchmark harness:
   ```bash
   /tmp/day_58_engine
   ```
3. Observe the generated comparison table. Confirm that:
   * **Static Batching:** Total simulation time is $\approx 146.5 \text{ s}$, token throughput is $\approx 366 \text{ tok/s}$, and bubble padding waste is $\approx 72.9\%$.
   * **Continuous Batching:** Total simulation time drops to $\approx 40.7 \text{ s}$, token throughput surges to $\approx 1,318 \text{ tok/s}$, and padding waste is strictly $0.0\%$.
   * **Throughput Multiplier:** Speedup is exactly $\frac{1318}{366} \approx 3.60\times$.

---

### Crucible 2: Tuning Chunked Prefill Budget Under Stringent TPOT SLAs

#### Objective
Investigate how altering `chunked_prefill_budget` affects P50 TTFT versus P99 TPOT.

#### Experimental Protocol
Modify `cont_config.chunked_prefill_budget` in `day_58_continuous_batching_engine.cpp` across four test configurations:
* **Config A (Micro-chunks):** `chunked_prefill_budget = 128`
* **Config B (Production Balanced):** `chunked_prefill_budget = 512`
* **Config C (Aggressive Prefill):** `chunked_prefill_budget = 1024`
* **Config D (Monolithic / Unchunked):** `chunked_prefill_budget = 4096`

#### Expected Observations
1. In Config A, P99 TPOT remains flat (~45 ms), but P99 TTFT inflates significantly because long documents require dozens of slices before emitting their first token.
2. In Config D, P99 TTFT drops, but P99 TPOT experiences severe latency spikes (exceeding 200 ms), visibly violating streaming conversational requirements.
3. Config B achieves the Pareto knee, confirming our mathematical derivation in Section 2.3.

---

### Crucible 3: Chaos Engineering: Inducing Memory Overcommitment Cascades

#### Objective
Stress-test the preemption controller by artificially constraining GPU HBM capacity.

#### Experimental Protocol
1. In `main()`, reduce `GPU_BLOCKS` from `1500` to `400` (~2 GB dedicated KV-cache for 120 concurrent requests).
2. Recompile and run:
   ```bash
   /tmp/day_58_engine
   ```
3. Observe how the engine safely executes dozens of Host DRAM block swaps (`cont_stats.preemption_swaps`) without dropping a single request or triggering an unhandled out-of-memory exception.
4. Next, set `cont_config.enable_preemption_swapping = false` to test the recomputation engine. Notice how `preemption_recomputes` engages, safely trading recomputation FLOPs for memory survival.

---

## 8. 🗣️ SPOKEN INTERVIEW SCRIPT DRILLS

In Staff and Principal Systems Infrastructure interviews, you must deliver punchy, authoritative, 20–30 second technical answers without hesitation. Practice the following verbatim responses:

---

### Drill 1: Defending Continuous Batching Over Static / Dynamic Batching

* **Interviewer:** *"Why can't we just use standard dynamic batching from Triton or TorchServe for our LLM cluster?"*
* **Candidate (Verbatim 25s Response):**
  > *"Traditional dynamic batching operates at the request boundary—it groups incoming queries and locks the entire batch until the slowest sequence terminates. Because autoregressive generation lengths follow heavy-tailed Pareto distributions, static and naive dynamic batching waste over 70% of GPU compute on padding tokens. Iteration-level continuous batching evaluates stop conditions at every single token step, immediately recycling physical PagedAttention blocks upon EOS detection. This eliminates GPU idle bubbles and multiplies sustained token serving throughput by 3 to 4x."*

---

### Drill 2: Resolving TTFT vs. TPOT Contention via Chunked Prefill

* **Interviewer:** *"When we admit a large 8,000-token prompt into an active continuous batch, our interactive chat users experience a massive latency stutter. How do you fix this?"*
* **Candidate (Verbatim 25s Response):**
  > *"That stutter is decode starvation caused by the compute-bound prefill GEMM monopolizing the Tensor Cores. We resolve this by implementing chunked prefill with a global token budget—slicing large prompts into uniform chunks of 512 tokens. By interleaving a 512-token prefill chunk alongside active decode steps, we increase arithmetic intensity up to the GPU roofline ridge point without exceeding our P99 TPOT budget, decoupling TTFT responsiveness from decode streaming stability."*

---

### Drill 3: Preemption Economics: Host DRAM Swapping vs. Recomputation

* **Interviewer:** *"When GPU HBM is completely exhausted, how do you decide whether to swap KV-cache blocks to Host DRAM over PCIe or simply discard them and recompute?"*
* **Candidate (Verbatim 25s Response):**
  > *"The decision is governed by the ratio of PCIe transfer bandwidth to GPU prefill compute throughput. Swapping incurs round-trip latency of $2 \times L \times S_{\text{token}} / \text{BW}_{\text{PCIe}}$, whereas recomputation takes $2 P L / C_{\text{compute}}$. On modern PCIe Gen5 platforms with 64 GB/s, swapping is vastly superior for long contexts because it preserves thousands of already-computed tokens. For very short sequences or on narrow PCIe buses, discarding and recomputing avoids host memory bus congestion and simplifies state recovery."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

To verify complete, publication-grade mastery of Day 58, audit your understanding against this 10-point systems checklist:

```
┌────┬───────────────────────────────────────────────────────────────┬─────────────────────────────────────────────────┐
│ #  │ ARCHITECTURAL INVARIANT / CONCEPT                             │ STATUS & VERIFICATION METHOD                   │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 1  │ Static Batching Padding Derivation                            │ [x] Proved W_static = 1 - (Sum L_i / B*max(L))  │
│    │                                                               │     and showed W_static >= 70% under Pareto.    │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 2  │ Prefill vs Decode Arithmetic Intensity Asymmetry              │ [x] Derived Prefill (GEMM, ~200 FLOPs/Byte) vs  │
│    │                                                               │     Decode (GEMV, ~16 FLOPs/Byte) on H100.      │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 3  │ Zero-Bubble Slot Recycling Invariant                          │ [x] Verified immediate physical block return    │
│    │                                                               │     and slot reallocation on <EOS> detection.   │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 4  │ Chunked Prefill Budget Calibration                            │ [x] Calculated Roofline-balanced chunk size     │
│    │                                                               │     C* = 512 matching memory-bound idle time.   │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 5  │ Two-Tier Virtual Memory Pool (GPU HBM + Host DRAM)            │ [x] Verified PagedAttention allocator managing  │
│    │                                                               │     1,500 GPU blocks and 6,000 Host blocks.     │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 6  │ Lookahead Memory Preemption Safety                            │ [x] Implemented pre-step demand forecasting to  │
│    │                                                               │     prevent out-of-memory deadlock cascades.    │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 7  │ Preemption Crossover Economics                                │ [x] Derived formal boundary comparing PCIe Gen5 │
│    │                                                               │     transfer latency vs recomputation FLOPs.    │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 8  │ Preemption Hysteresis Defense                                 │ [x] Enforced safety headroom buffer preventing  │
│    │                                                               │     ping-pong thrashing over the PCIe bus.      │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 9  │ Compilable Production C++20 Simulation Lab                    │ [x] Compiled day_58_continuous_batching_engine  │
│    │                                                               │     with zero warnings under -Wall -Wextra.     │
├────┼───────────────────────────────────────────────────────────────┼─────────────────────────────────────────────────┤
│ 10 │ Empirical Speedup Verification                                │ [x] Measured 3.60x throughput multiplier and    │
│    │                                                               │     17.78x P50 TTFT reduction in lab benchmark. │
└────┴───────────────────────────────────────────────────────────────┴─────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Day 57: High-Throughput LLM Serving, KV-Cache Physics & PagedAttention Virtual Memory](day-057-high-throughput-llm-serving-kv-cache-physics-and-paged-attention.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Pillar 10 Roadmap](roadmap.md) | [Next: Day 59: Speculative Decoding & FlashAttention Tiling Physics ➡️](day-059-speculative-decoding-and-flash-attention-tiling-physics.md)
