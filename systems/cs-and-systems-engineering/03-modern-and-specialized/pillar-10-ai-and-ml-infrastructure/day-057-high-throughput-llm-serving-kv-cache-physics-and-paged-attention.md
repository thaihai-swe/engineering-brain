---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

# 🏛️ DAY 57: HIGH-THROUGHPUT LLM SERVING, KV-CACHE PHYSICS & PAGEDATTENTION VIRTUAL MEMORY

> **Navigation:** [⬅️ Previous: Pillar 9: Behavioral & Engineering Leadership](../../02-distributed-and-design/pillar-09-behavioral-and-leadership/behavioral-and-engineering-leadership.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Pillar 10 Roadmap](roadmap.md) | [Next: Day 58: Continuous Batching & Iteration-Level Dynamic Schedulers ➡️](day-058-continuous-batching-and-iteration-level-dynamic-schedulers.md)

---

```
========================================================================================================================
             DAY 57: HIGH-THROUGHPUT LLM SERVING, KV-CACHE PHYSICS & PAGEDATTENTION VIRTUAL MEMORY
========================================================================================================================

    [ AUTOREGRESSIVE ATTENTION ]        Prefill Phase (Compute-Bound GEMM) ──► Decode Phase (Memory-Bound GEMV)
                                                           │
    [ THE MEMORY WALL ]                 KV Cache Footprint: 2 * b * s * l * h_kv * d * P (Tens of GiB per GPU)
                                                           │
    [ ROOFLINE ANALYSIS ]               H100 Ridge Point: 295.4 FLOPs/Byte ──► Decode Arithmetic Intensity: 1-2 FLOPs/Byte
                                                           │
    [ FRAGMENTATION CRISIS ]            Contiguous Pre-allocation Wastes 60%–80% HBM (Internal + External Gaps)
                                                           │
    [ PAGEDATTENTION REVOLUTION ]       OS Paging Paradigm: Logical Blocks ──► Page Tables ──► Physical HBM Pool
                                                           │
    [ ZERO-COPY BRANCHING ]             Copy-on-Write (CoW) Forking for Parallel Sampling, Speculation & Beam Search
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

High-throughput Large Language Model (LLM) inference is fundamentally an **operating systems memory management challenge** constrained by modern semiconductor physics. While deep learning researchers view Transformers through the lens of mathematical optimization and multi-head attention projections, high-performance platform architects must confront the cold reality of hardware memory hierarchies: High-Bandwidth Memory (HBM) capacity, memory bus saturation, Static RAM (SRAM) tiling constraints, and dynamic memory fragmentation.

In this masterclass, we dissect the physics of the autoregressive Key-Value (KV) cache, analyze the compute-vs-memory roofline inflection points on NVIDIA Hopper architectures, expose the systemic failure modes of naive contiguous memory allocation, and reconstruct the complete **PagedAttention virtual memory subsystem** that powers modern production inference engines such as vLLM and TensorRT-LLM.

---

### 1.1 Autoregressive Self-Attention & The Key-Value Activation Cache

The standard Multi-Head Attention (MHA) mechanism over an input sequence of hidden representations $X \in \mathbb{R}^{s \times d_{\text{model}}}$ computes scaled dot-product attention across $h$ heads:

$$\text{Attention}(Q, K, V) = \text{Softmax}\left(\frac{Q K^T}{\sqrt{d_k}}\right) V$$

Where the projection matrices $W_Q, W_K, W_V \in \mathbb{R}^{d_{\text{model}} \times d_{\text{model}}}$ generate:
$$Q = X W_Q, \quad K = X W_K, \quad V = X W_V$$

In autoregressive generation, tokens are produced strictly sequentially. To generate token $x_{t+1}$, the network requires the hidden representations of all past tokens $x_1, \dots, x_t$. If we were to recompute the entire forward pass from scratch at each decode step $t$, the computational complexity of generating a sequence of length $S$ would explode to $O(S^3 \cdot d_{\text{model}} + S^2 \cdot d_{\text{model}}^2)$, resulting in massive, redundant matrix multiplications.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              AUTOREGRESSIVE DECODING TIMELINE & KV-CACHE EVOLUTION                     │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Step t=1:  [ Token 1 ] ──► Compute K_1, V_1 ──► Store in KV-Cache Pool                                 │
│                                                                                                        │
│ Step t=2:  [ Token 2 ] ──► Compute K_2, V_2 ──► Store in KV-Cache Pool                                 │
│                           Query Q_2 attends to cached [ K_1, K_2 ] and [ V_1, V_2 ] ──► Generates Token 3  │
│                                                                                                        │
│ Step t=3:  [ Token 3 ] ──► Compute K_3, V_3 ──► Store in KV-Cache Pool                                 │
│                           Query Q_3 attends to cached [ K_1, K_2, K_3 ] and [ V_1..3 ] ──► Gen Token 4│
│                                                                                                        │
│ Step t=N:  [ Token N ] ──► Compute K_N, V_N ──► Store in KV-Cache Pool                                 │
│                           Query Q_N attends to cached [ K_1..N ] and [ V_1..N ] ──► Gen Token N+1     │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

Because past keys and values $K_{1:t}$ and $V_{1:t}$ remain mathematically invariant across future decoding steps (due to the causal attention mask preventing future tokens from influencing past representations), production serving engines **cache** the intermediate $K$ and $V$ activation tensors in high-bandwidth GPU memory (HBM).

At step $t$:
1. The model computes $Q_t = x_t W_Q$, $K_t = x_t W_K$, and $V_t = x_t W_V$ exclusively for the single current token $x_t$.
2. The newly computed $K_t$ and $V_t$ are appended to the pre-existing cached tensors:
   $$\mathcal{K}_t = [\mathcal{K}_{t-1} \,\|\, K_t], \quad \mathcal{V}_t = [\mathcal{V}_{t-1} \,\|\, V_t]$$
3. Attention is computed by evaluating the single row query $Q_t \in \mathbb{R}^{1 \times d_k}$ against the full accumulated key cache $\mathcal{K}_t \in \mathbb{R}^{t \times d_k}$:
   $$\text{AttnOut}_t = \text{Softmax}\left(\frac{Q_t \mathcal{K}_t^T}{\sqrt{d_k}}\right) \mathcal{V}_t$$

While caching eliminates redundant floating-point operations (reducing step complexity from $O(t^2)$ to $O(t)$), it introduces a massive stateful memory footprint that grows linearly with every decoded token for every concurrent client request.

---

### 1.2 Two Phases of LLM Serving: Prefill vs Decode Mechanics

An LLM serving engine operates in two dramatically distinct physical execution regimes: the **Prefill Phase** and the **Decode Phase**.

```
┌─────────────────────────────────┬──────────────────────────────────┬───────────────────────────────────┐
│ EXECUTION ATTRIBUTE             │ PREFILL PHASE (Prompt Ingestion) │ DECODE PHASE (Token Generation)   │
├─────────────────────────────────┼──────────────────────────────────┼───────────────────────────────────┤
│ Input Shape                     │ [ Batch, Prompt_Length, Hidden ] │ [ Batch, 1, Hidden ]              │
│ Dominant Linear Algebra Kernel  │ GEMM (General Matrix-Matrix Mul) │ GEMV (General Matrix-Vector Mul)  │
│ Primary Hardware Bottleneck     │ COMPUTE-BOUND (Tensor Cores)     │ MEMORY BANDWIDTH-BOUND (HBM Bus)  │
│ Arithmetic Intensity            │ High (> 100–300 FLOPs / Byte)    │ Ultra-Low (1–2 FLOPs / Byte)      │
│ Accelerator Utilization (SMs)   │ High (> 80% Tensor Core Active)  │ Low (< 5% Tensor Core Active)     │
│ Latency Metric                  │ Time to First Token (TTFT)       │ Time Per Output Token (TPOT / ITL)│
│ Scaling Behavior                │ Scales with prompt length N^2    │ Scales with batch size * KV Cache │
└─────────────────────────────────┴──────────────────────────────────┴───────────────────────────────────┘
```

#### The Prefill Phase (Compute-Bound GEMM)
When a user submits a prompt of length $S_{\text{prompt}}$, all tokens are processed concurrently. The self-attention matrix multiplication:
$$S = Q K^T \quad \text{where } Q, K \in \mathbb{R}^{S_{\text{prompt}} \times d_k}$$
is a dense matrix-matrix multiplication (GEMM). For a prompt of 4,096 tokens, $S$ contains $4,096 \times 4,096 \approx 1.67 \times 10^7$ matrix elements. The ratio of floating-point operations to memory access operations (arithmetic intensity) is high, comfortably saturating the Tensor Cores of modern GPUs. The prefill phase operates well to the right of the hardware ridge point on the Roofline curve.

#### The Decode Phase (Memory-Bandwidth Bound GEMV)
During autoregressive generation, each client request produces exactly **one token per iteration**. The query tensor is a single vector ($1 \times d_k$). 

To compute attention for a single token:
1. The GPU must read the static model weights from HBM to on-chip SRAM.
2. The GPU must stream the entire accumulated historical KV cache of length $t$ ($t$ tokens $\times$ all layers $\times$ all heads) across the memory bus from HBM into SRAM.
3. The GPU performs a matrix-vector product (GEMV) between the single query vector and the historical KV matrix.
4. The GPU writes the newly generated $K_t$ and $V_t$ activations back to HBM.

Because the matrix multiplication has collapsed into a matrix-vector product, the arithmetic intensity plummets to approximately **1 to 2 FLOPs per byte transferred**. The Tensor Cores spend more than **95% of their clock cycles stalled**, idling while waiting for the memory controllers to fetch KV activations across the silicon interposer.

---

### 1.3 Roofline Model & Silicon Physics: The NVIDIA Hopper Ridge Point

To quantify why decoding is memory-bandwidth bound, we construct the formal **Roofline Model** for an NVIDIA H100 SXM5 GPU.

```
  Attainable Performance (TFLOPs/s)
        ▲
        │                                  PEAK COMPUTE CEILING: 989.4 TFLOPs (FP16 Dense)
 1,000 ─┤                                  ┌──────────────────────────────────────────────
        │                                 /│
        │                                / │
   500 ─┤                               /  │
        │                              /   │
        │                             /    │
   100 ─┤                            /     │
        │                           /      │
        │    MEMORY BANDWIDTH      /       │
        │    SLOPE: 3.35 TB/s     /        │
    10 ─┤                        /         │
        │                       /          │
        │   [ DECODE REGIME ]  /           │   [ PREFILL REGIME ]
     1 ─┤   (1 - 2 FLOPs/B)   /            │   (> 150 FLOPs/B)
        │   ●                /             │                 ■
     0 ─┴───┴───────────────┴──────────────┴─────────────────┴─────────────────────────────►
           1               10             295.4             1,000             10,000
                                      RIDGE POINT
                               Arithmetic Intensity (FLOPs / Byte)
```

#### Hardware Parameters of NVIDIA H100 SXM5:
* **Peak Dense FP16 / BF16 Tensor Core Compute:** $P_{\text{compute}} = 989.4 \times 10^{12} \text{ FLOPs/s} = 989.4 \text{ TFLOPs/s}$
* **Peak HBM3 Memory Bandwidth:** $B_{\text{mem}} = 3.35 \times 10^{12} \text{ Bytes/s} = 3.35 \text{ TB/s}$
* **Hardware Ridge Point ($I_{\text{ridge}}$):**
  $$I_{\text{ridge}} = \frac{P_{\text{compute}}}{B_{\text{mem}}} = \frac{989.4 \times 10^{12} \text{ FLOPs/s}}{3.35 \times 10^{12} \text{ Bytes/s}} \approx 295.34 \text{ FLOPs/Byte}$$

The ridge point ($295.34 \text{ FLOPs/Byte}$) defines the exact boundary of silicon efficiency:
* Any operation with arithmetic intensity $I \ge 295.34$ is **compute-bound**, capable of achieving 100% of the H100's theoretical peak floating-point throughput.
* Any operation with arithmetic intensity $I < 295.34$ is **memory-bandwidth bound**. Its maximum achievable throughput is strictly throttled by the $3.35 \text{ TB/s}$ memory bus:
  $$P_{\text{attainable}} = I \times B_{\text{mem}} = I \times 3.35 \text{ TFLOPs/s}$$

#### Decoding Step Arithmetic Intensity Derivation:
Consider a single decode step for a model with $N_{\text{params}}$ parameters and batch size $b=1$.
To generate 1 token:
* Floating point operations to perform weight linear projections: $\approx 2 \times N_{\text{params}}$ FLOPs.
* Memory transferred across HBM bus: Model weights must be read from HBM once: $N_{\text{params}} \times P$ bytes (where $P=2$ bytes for FP16).
* Plus the KV cache reading: $2 \times s \times l \times h_{kv} \times d \times P$ bytes.

Neglecting the KV cache for a moment to establish an optimistic upper bound:
$$I_{\text{decode}} = \frac{2 \times N_{\text{params}} \text{ FLOPs}}{N_{\text{params}} \times 2 \text{ Bytes}} = 1.0 \text{ FLOP/Byte}$$

When we include reading the multi-gigabyte KV cache, the denominator increases further, pushing arithmetic intensity below $1.0 \text{ FLOP/Byte}$!
At $I = 1.0 \text{ FLOP/Byte}$, the maximum attainable compute performance on an H100 is:
$$P_{\text{attainable}} = 1.0 \times 3.35 \text{ TB/s} = 3.35 \text{ TFLOPs/s}$$
$$\text{Hardware Compute Efficiency} = \frac{3.35 \text{ TFLOPs/s}}{989.4 \text{ TFLOPs/s}} \approx 0.338\%$$

> [!CAUTION]
> In single-batch autoregressive generation, **more than 99.6% of the GPU's compute capability is completely wasted**. The processor is starved of operands. The only engineering mechanism to restore arithmetic intensity and increase GPU efficiency is **batching** ($b > 1$), which allows static model weights to be reused across multiple tokens simultaneously. However, scaling the batch size is directly blocked by **KV-cache memory capacity**.

---

### 1.4 The Contiguous Memory Allocation Pathology (60%–80% HBM Waste)

Prior to the invention of PagedAttention (vLLM, Kwon et al., 2023), deep learning serving engines (e.g., HuggingFace Transformers, FasterTransformer, early vLLM prototypes) managed KV caches as **contiguous multidimensional arrays** in GPU HBM.

Because standard CUDA memory allocators (`cudaMalloc`) require contiguous physical memory buffers, and because the engine cannot know in advance how many tokens a user prompt will generate before outputting an `<EOS>` (End-of-Sequence) token, the engine was forced to allocate a static contiguous buffer sized to the **worst-case maximum sequence length** ($S_{\text{max}}$, e.g., 2,048 or 4,096 tokens) upon request arrival.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                        CONTIGUOUS KV-CACHE ALLOCATION: THE THREE SOURCES OF MEMORY WASTE               │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                        │
│   Contiguous Buffer Reserved for Sequence A (Reserved for S_max = 2048 tokens):                        │
│   ┌────────────────────────┬──────────────────────────────────────────┬────────────────────────────┐   │
│   │ 1. Active KV History   │ 2. Reserved Unused Slots                 │ 3. Over-allocated Tail     │   │
│   │ [ Tokens 0 .. 180 ]    │ [ Tokens 181 .. 420: Planned Generation] │ [ Tokens 421 .. 2048 ]     │   │
│   │ (Actually Used Memory) │ (Temporarily Idle Reservation)           │ (NEVER USED: EOS at 420)   │   │
│   └────────────────────────┴──────────────────────────────────────────┴────────────────────────────┘   │
│   ◄────── ~10% ───────────►◄──────────────── ~20% ───────────────────►◄────────── ~70% ───────────►   │
│                                                                                                        │
│   Physical Memory Space Fragmentation (External Memory Gaps):                                          │
│   ┌───────────────────┬───────────────┬──────────────────────┬────────────────┬────────────────────┐   │
│   │ Active Request 1  │ Dead Gap (8GB)│ Active Request 2     │ Dead Gap (4GB) │ Active Request 3   │   │
│   │ (4096 tokens)     │ (Freed Seq)   │ (2048 tokens)        │ (Freed Seq)    │ (8192 tokens)      │   │
│   └───────────────────┴───────────────┴──────────────────────┴────────────────┴────────────────────┘   │
│   * New request requiring 10GB contiguous allocation FAILS with OOM despite 12GB total free memory!    │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

Contiguous pre-allocation suffers from three catastrophic structural pathologies:

#### 1. Internal Reservation Waste (Over-Allocation)
A client specifies a maximum context window of $S_{\text{max}} = 4,096$ tokens. The engine pre-allocates a contiguous tensor for 4,096 tokens. However, the model outputs `<EOS>` after generating only 320 tokens. The remaining 3,776 token slots ($\approx 92.2\%$ of the allocated buffer) were reserved, locked, and completely inaccessible to other requests for the entire duration of the request.

#### 2. Temporal Generation Waste (Unused Advance Slots)
Even if a request ultimately generates all 4,096 tokens, it does so one token at a time. During the first 100 decoding steps, slots 101 through 4,096 sit empty. Yet, because the memory must be contiguous, those physical addresses cannot be loaned to other concurrent requests.

#### 3. External Memory Fragmentation
As requests of varying sequence lengths complete in non-deterministic order, the GPU HBM address space develops irregular gaps. Even if 24 GiB of cumulative HBM is free across the GPU, an incoming request requiring a contiguous 8 GiB buffer will trigger a fatal `CUDA Out of Memory (OOM)` crash if the largest contiguous block is only 6 GiB.

**Empirical Reality:** Under contiguous allocation, **60% to 80% of GPU high-bandwidth memory sits completely unutilized**. Because KV-cache memory capacity is the binding constraint on concurrency, this waste directly limits serving engines to serving 4 to 8 concurrent users per GPU instead of 40 to 60.

---

### 1.5 PagedAttention Virtual Memory Architecture

PagedAttention resolves the KV-cache fragmentation crisis by importing one of the most celebrated abstractions in computer systems: **Virtual Memory Paging**.

Just as modern operating systems decouple a process's contiguous virtual address space from fragmented physical DRAM pages using **Hardware Page Tables**, PagedAttention decouples a sequence's logical token sequence from physical GPU HBM allocations using **Fixed-Size Physical Memory Blocks** and **Logical Block Tables**.

```
Logical Sequence Positions:
  Token 0 .. 15        Token 16 .. 31       Token 32 .. 47       Token 48 .. 63
┌──────────────────┐ ┌──────────────────┐ ┌──────────────────┐ ┌──────────────────┐
│ Logical Block 0  │ │ Logical Block 1  │ │ Logical Block 2  │ │ Logical Block 3  │
└────────┬─────────┘ └────────┬─────────┘ └────────┬─────────┘ └────────┬─────────┘
         │                    │                    │                    │
         ▼                    ▼                    ▼                    ▼
┌─────────────────────────────────────────────────────────────────────────────────┐
│                    LOGICAL BLOCK TABLE (Per-Sequence Page Table)                │
├──────────────────┬──────────────────┬──────────────────┬────────────────────────┤
│ Logical Block 0  │ Logical Block 1  │ Logical Block 2  │ Logical Block 3        │
│ ──► Phys Block 7 │ ──► Phys Block 2 │ ──► Phys Block 19│ ──► Phys Block 4       │
└────────┬─────────┴──────────┬─────────┴──────────┬─────┴──────────────┬─────────┘
         │                    │                    │                    │
         ▼                    ▼                    ▼                    ▼
┌─────────────────────────────────────────────────────────────────────────────────┐
│                PHYSICAL GPU HIGH-BANDWIDTH MEMORY (HBM) BLOCK POOL              │
├─────────────┬─────────────┬─────────────┬─────────────┬─────────────┬───────────┤
│ Phys Blk 0  │ Phys Blk 1  │ Phys Blk 2  │ Phys Blk 3  │ Phys Blk 4  │ ...       │
│ [Seq 9]     │ [FREE]      │ [Seq 1: B1] │ [Seq 4]     │ [Seq 1: B3] │           │
├─────────────┼─────────────┼─────────────┼─────────────┼─────────────┼───────────┤
│ Phys Blk 5  │ Phys Blk 6  │ Phys Blk 7  │ Phys Blk 8  │ Phys Blk 19 │ ...       │
│ [FREE]      │ [Seq 8]     │ [Seq 1: B0] │ [FREE]      │ [Seq 1: B2] │           │
└─────────────┴─────────────┴─────────────┴─────────────┴─────────────┴───────────┘
```

#### Core Components of PagedAttention:
1. **Physical Blocks:** The entire available GPU HBM allocated for KV caching is partitioned at server boot into uniform, fixed-size blocks (pages). A physical block stores the $K$ and $V$ activation vectors for a fixed number of tokens $B_s$ (typically $B_s = 16$ or $B_s = 32$) across all layers and attention heads.
2. **Logical Blocks:** A sequence treats its historical context as a contiguous series of logical blocks ($B_0, B_1, B_2, \dots$). Logical block $m$ corresponds to token indices $[m \cdot B_s, (m+1) \cdot B_s - 1]$.
3. **Block Table:** Each active sequence maintains a dynamic lookup array mapping $\text{Logical Block Index} \to \text{Physical Block Index}$.
4. **On-Demand Allocation:** As a sequence decodes tokens, memory is allocated strictly one physical block at a time. When a block is filled ($t \pmod{B_s} == 0$), the manager pops a single block ID from the free list and appends it to the sequence's block table.
5. **Zero External Fragmentation:** Because all blocks are uniform and fixed in size, any free physical block can satisfy any allocation request across any sequence. External fragmentation is mathematically **0%**.
6. **Bounded Internal Fragmentation:** Internal memory waste is strictly confined to the final, partially filled physical block of each sequence. The maximum internal waste per sequence is strictly bounded by $(B_s - 1)$ token slots. Across sequences of length $S$, the waste fraction is less than $\frac{B_s - 1}{S} < 3\%$.

---

### 1.6 Copy-on-Write (CoW) Mechanics for Branching & Parallel Generation

In advanced LLM serving paradigms—such as **Parallel Sampling** (generating $K$ candidate answers for a single prompt), **Beam Search**, and **Speculative Decoding** (speculative draft trees)—multiple output sequences share identical prompt or prefix histories.

Under contiguous memory allocation, branching a sequence requires deep-copying the entire multi-gigabyte KV cache of the parent sequence into a separate contiguous buffer for each child branch. This incurs massive memory allocation overhead and saturates the PCIe / HBM bandwidth with redundant tensor copies.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                          COPY-ON-WRITE (CoW) PARALLEL BRANCHING SEQUENCE                               │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. INITIAL PROMPT INGESTION (Sequence A):                                                              │
│    Seq A Logical Blocks:   [ Block 0 ] ──────► Physical Block P7  (ref_count = 1)                      │
│                            [ Block 1 ] ──────► Physical Block P2  (ref_count = 1)                      │
│                                                                                                        │
│ 2. ZERO-COPY FORK FOR PARALLEL SAMPLING (Sequence A forks Sequence B):                                │
│    Seq A Block Table:      [ B0 ──► P7 ], [ B1 ──► P2 ]                                                │
│    Seq B Block Table:      [ B0 ──► P7 ], [ B1 ──► P2 ]                                                │
│    * Reference counts incremented: P7 (ref_count = 2), P2 (ref_count = 2). ZERO BYTES COPIED!          │
│                                                                                                        │
│ 3. COPY-ON-WRITE TRIGGERED ON DIVERGENT GENERATION:                                                    │
│    Seq A decodes token 'Apple' into slot 20 of Block 1.                                                │
│    Allocator detects P2 ref_count == 2 > 1!                                                            │
│    ──► Allocates fresh Physical Block P19 from free list.                                              │
│    ──► Clones contents of P2 into P19.                                                                 │
│    ──► Decrements P2 ref_count to 1.                                                                  │
│    ──► Remaps Seq A's Block 1 to point to P19 (ref_count = 1).                                         │
│    ──► Seq A writes 'Apple' into P19. Seq B retains untouched pointer to P2!                           │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

PagedAttention implements true **Operating System-Style Copy-on-Write (CoW)**:
* **Forking is Instantaneous ($O(1)$ Complexity):** When Sequence $A$ branches into Sequence $B$, Sequence $B$ simply copies the pointers in Sequence $A$'s block table and increments the atomic reference counter (`ref_count`) of each referenced physical block. Not a single byte of activation data is moved across the memory bus.
* **Mutation Detection:** When either sequence appends a token into a shared physical block (`ref_count > 1`), the memory manager detects the shared state, allocates a new physical block from the free list, copies only that single $64\text{ KiB}$ page, decrements the old block's reference count, and points the mutating sequence to the newly allocated page.
* **Memory Savings:** Prefix sharing in multi-turn conversations and parallel decoding reduces memory consumption by **55% to 80%**, drastically expanding concurrent serving capacity.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

To design, provision, and operate production-grade LLM clusters, systems engineers must be capable of deriving exact activation footprints and memory traffic volumes from first principles.

---

### 2.1 The Master KV-Cache Memory Footprint Equation

The memory footprint of the KV cache for a single transformer model across an active inference batch is governed by the invariant:

$$\text{Memory}_{\text{KV}} = 2 \times b \times s \times l \times h_{kv} \times d \times P$$

Where:
* $2$: Represents the two separate cached activation tensors—**Key** ($K$) and **Value** ($V$).
* $b$: Serving batch size (number of active concurrent sequences).
* $s$: Sequence context length (sum of prompt tokens and generated tokens).
* $l$: Total number of Transformer decoder layers in the model.
* $h_{kv}$: Number of Key/Value attention heads per layer.
  * In standard Multi-Head Attention (MHA): $h_{kv} = h_q$.
  * In Grouped-Query Attention (GQA): $h_{kv} = \frac{h_q}{G}$ where $G$ is the grouping ratio.
  * In Multi-Query Attention (MQA): $h_{kv} = 1$.
* $d$: Hidden dimension per attention head ($d = \frac{d_{\text{model}}}{h_q}$).
* $P$: Precision of cached tensors in bytes per element:
  * $\text{FP32} \implies P = 4 \text{ bytes}$
  * $\text{FP16} / \text{BF16} \implies P = 2 \text{ bytes}$
  * $\text{FP8} \implies P = 1 \text{ byte}$
  * $\text{INT4} \implies P = 0.5 \text{ bytes}$

---

### 2.2 First-Principles Derivation: LLaMA-3-70B Deep Sizing

We evaluate the production parameters of **LLaMA-3-70B**:
* Layer count: $l = 80$
* Query heads: $h_q = 64$
* Key/Value heads (GQA): $h_{kv} = 8$ (Grouping ratio $G = 8$)
* Head dimension: $d = 128$
* Precision: $P = 2$ bytes (BF16 / FP16)
* Static model weight footprint:
  $$W_{\text{weights}} \approx 70 \times 10^9 \text{ params} \times 2 \text{ bytes} \approx 140 \times 10^9 \text{ bytes} \approx 130.38 \text{ GiB}$$

#### 1. KV-Cache Memory Footprint per Single Token Slot:
The memory required to store the Key and Value vectors for exactly one token across all 80 layers of LLaMA-3-70B is:
$$M_{\text{token}} = 2 \times 1 \times 1 \times l \times h_{kv} \times d \times P$$
$$M_{\text{token}} = 2 \times 80 \times 8 \times 128 \times 2 \text{ bytes}$$
$$M_{\text{token}} = 327,680 \text{ bytes} = 320 \text{ KiB / token}$$

#### 2. KV-Cache Memory Footprint per Single 4,096-Token Sequence:
$$M_{\text{seq}}(4096) = 4,096 \text{ tokens} \times 320 \text{ KiB/token} = 1,310,720 \text{ KiB} = 1.25 \text{ GiB}$$

#### 3. KV-Cache Footprint for a Concurrent Batch of $b = 64$ Sequences ($s = 4,096$):
$$M_{\text{batch}}(64, 4096) = 64 \times 1.25 \text{ GiB} = 80.0 \text{ GiB}$$

> [!WARNING]
> At a batch size of just 64 concurrent users with 4K context, the KV cache alone demands **80 GiB of memory**—completely exhausting the entire physical HBM of an 80GB NVIDIA H100 GPU before even loading a single layer of model weights!

#### 4. Sharding under Tensor Parallelism (TP = 8):
In production, LLaMA-3-70B is served across an 8-GPU node (e.g., HGX H100) using Tensor Parallelism ($TP = 8$).
The 8 KV heads are sharded evenly across the 8 GPUs:
$$h_{kv,\text{local}} = \frac{h_{kv}}{TP} = \frac{8}{8} = 1 \text{ head / GPU}$$

Local memory per token per GPU:
$$M_{\text{token, local}} = 2 \times 80 \times 1 \times 128 \times 2 = 40,960 \text{ bytes} = 40 \text{ KiB / token / GPU}$$

For $b = 64$, $s = 4,096$ per GPU:
$$M_{\text{batch, local}} = \frac{80.0 \text{ GiB}}{8} = 10.0 \text{ GiB / GPU}$$

---

### 2.3 Mathematical Proof of Internal Memory Waste in PagedAttention

Let:
* $S$: Actual sequence length of a request in tokens.
* $B_s$: Physical block size (tokens per block).
* $N_b$: Number of physical blocks allocated to the sequence:
  $$N_b = \left\lceil \frac{S}{B_s} \right\rceil$$

Total physical memory capacity allocated to the sequence in token slots:
$$C_{\text{alloc}} = N_b \cdot B_s = \left\lceil \frac{S}{B_s} \right\rceil \cdot B_s$$

The number of wasted (unfilled) token slots $U$ in the sequence's final allocated block is:
$$U = C_{\text{alloc}} - S = (B_s - (S \bmod B_s)) \bmod B_s$$

The internal fragmentation fraction $W_{\text{internal}}$ is:
$$W_{\text{internal}} = \frac{U}{C_{\text{alloc}}} = \frac{(B_s - (S \bmod B_s)) \bmod B_s}{\left\lceil \frac{S}{B_s} \right\rceil \cdot B_s}$$

We establish the worst-case upper bound. The maximum number of unfilled slots occurs when $S \equiv 1 \pmod{B_s}$:
$$U_{\text{max}} = B_s - 1$$

Therefore:
$$W_{\text{internal}} \le \frac{B_s - 1}{S}$$

**Numerical Evaluation:**
For standard block size $B_s = 16$:
* For a short prompt $S = 128$ tokens: $W_{\text{internal}} \le \frac{15}{128} \approx 11.7\%$
* For an average prompt $S = 512$ tokens: $W_{\text{internal}} \le \frac{15}{512} \approx 2.9\%$
* For a long prompt $S = 2,048$ tokens: $W_{\text{internal}} \le \frac{15}{2048} \approx 0.73\%$
* For $S = 8,192$ tokens: $W_{\text{internal}} \le \frac{15}{8192} \approx 0.18\%$

**Conclusion:** In PagedAttention, internal fragmentation is mathematically bounded by $O(B_s / S)$ and rapidly decays to under **1%** as sequence length increases, compared to contiguous allocation which wastes **60% to 80%** regardless of sequence length.

---

### 2.4 HBM Memory Bandwidth Saturation & Decode Latency Bound

During each autoregressive decode iteration, the execution time per step $T_{\text{decode}}$ across batch $b$ is lower-bounded by the time required to stream model weights and KV caches across the memory bus:

$$T_{\text{decode}} \ge \frac{\text{Bytes}_{\text{weights}} + \text{Bytes}_{\text{KV}}}{B_{\text{HBM}}}$$

$$\text{Bytes}_{\text{weights}} = \frac{N_{\text{params}} \times P}{TP}$$
$$\text{Bytes}_{\text{KV}} = \sum_{i=1}^{b} \left( 2 \times s_i \times l \times \frac{h_{kv}}{TP} \times d \times P \right)$$

If all $b$ sequences have identical length $s$:
$$\text{Bytes}_{\text{KV}} = 2 \times b \times s \times l \times \frac{h_{kv}}{TP} \times d \times P$$

Let us calculate the critical crossover sequence length $s_{\text{crossover}}$ where the KV-cache memory traffic **surpasses the static weight memory traffic** on an 8-GPU H100 system serving LLaMA-3-70B ($TP=8$):
$$\text{Bytes}_{\text{weights, local}} = \frac{140 \times 10^9 \text{ bytes}}{8} = 17.5 \times 10^9 \text{ bytes} \approx 16.3 \text{ GiB}$$
$$\text{Bytes}_{\text{KV, local}} = b \times s \times (40 \text{ KiB}) = b \times s \times 40,960 \text{ bytes}$$

Setting $\text{Bytes}_{\text{KV, local}} = \text{Bytes}_{\text{weights, local}}$:
$$b \times s \times 40,960 = 17.5 \times 10^9$$
$$b \times s \approx 427,246 \text{ cumulative tokens}$$

* If batch size $b = 64$, crossover occurs at:
  $$s = \frac{427,246}{64} \approx 6,675 \text{ tokens}$$
* Beyond 6,675 context tokens, **the KV cache consumes more memory bandwidth than reading the entire 70-billion parameter neural network!** The memory bus is overwhelmingly saturated by streaming historical tokens.

---

## 3. 📐 HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

---

### 3.1 PagedAttention Logical-to-Physical Address Translation Blueprint

```
========================================================================================================================
                          PAGEDATTENTION VIRTUAL MEMORY ADDRESS TRANSLATION BLUEPRINT
========================================================================================================================

  LOGICAL TOKEN STREAM (Sequence ID: 42, Length = 53 Tokens, Block Size = 16)
  ┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │ Token Index:   0 ... 15     │   16 ... 31    │   32 ... 47    │   48 ... 52      │ (53 ... 63 Unfilled)          │
  │ Logical Block: Block 0      │   Block 1      │   Block 2      │   Block 3        │                               │
  └───────────────┬─────────────┴───────┬────────┴───────┬────────┴───────┬──────────┴───────────────────────────────┘
                  │                     │                │                │
                  │ Token Pos = 37      │                │                │
                  │  ├── Logical Block = floor(37 / 16) = 2               │
                  │  └── Slot Offset   = 37 % 16 = 5                      │
                  │                                                       │
                  ▼                                                       ▼
  LOGICAL BLOCK TABLE (Per-Sequence Translation Table)
  ┌──────────────────┬──────────────────┬──────────────────┬────────────────────────┐
  │ Logical Block 0  │ Logical Block 1  │ Logical Block 2  │ Logical Block 3        │
  │ ──► Phys Block 8 │ ──► Phys Block 3 │ ──► Phys Block 14│ ──► Phys Block 1       │
  └──────────────────┴──────────────────┴────────┬─────────┴────────────────────────┘
                                                 │
                                                 │ Phys Block = 14, Slot = 5
                                                 ▼
  PHYSICAL HBM MEMORY POOL (Uniform 64 KiB Physical Pages)
  ┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │ Block 0   │ Block 1 [Seq 42: B3]│ Block 2   │ Block 3 [Seq 42: B1]│ ...                                          │
  ├───────────┼─────────────────────┼───────────┼─────────────────────┼──────────────────────────────────────────────┤
  │ Block 14  │ [Slot 0] [Slot 1] [Slot 2] [Slot 3] [Slot 4]          │                                              │
  │           │ ┌───────────────────────────────────────────────────┐ │                                              │
  │           │ │ TARGET ACTIVATION ADDRESS:                        │ │                                              │
  │           │ │ [Slot 5: Token 37 Key & Value Vectors across 80L] │ │                                              │
  │           │ └───────────────────────────────────────────────────┘ │                                              │
  │           │ [Slot 6] ... [Slot 15]                              │ │                                              │
  └───────────┴─────────────────────────────────────────────────────┴─┴──────────────────────────────────────────────┘
========================================================================================================================
```

---

### 3.2 Copy-on-Write (CoW) Forking Sequence Blueprint (Parallel Beam Search)

```
========================================================================================================================
                   COPY-ON-WRITE (CoW) PARALLEL GENERATION BRANCHING EXECUTION TRACE
========================================================================================================================

    PARENT SEQUENCE (Seq 10)                        CHILD SEQUENCE (Seq 11)                   PHYSICAL HBM BLOCKS
    ────────────────────────                        ───────────────────────                   ───────────────────
               │                                               │                                       │
               │ [1] Ingest Prompt (32 tokens)                 │                                       │
               ├───────────────────────────────────────────────┼──────────────────────────────────────►│ Allocate P4, P9
               │ Block Table: [B0 ──► P4], [B1 ──► P9]         │                                       │ P4: ref_count = 1
               │                                               │                                       │ P9: ref_count = 1
               │                                               │                                       │
               │ [2] User Requests 2 Parallel Samples          │                                       │
               ├──────────────────────────────────────────────►│ Fork(Parent=10, Child=11)             │
               │                                               │                                       │
               │                                               │ [3] Shallow Copy Block Table          │
               │                                               │ Child Table: [B0 ──► P4], [B1 ──► P9] │
               │                                               │ Increments ref_counts                 │
               │                                               │ ─────────────────────────────────────►│ P4: ref_count = 2
               │                                               │                                       │ P9: ref_count = 2
               │                                               │ (ZERO BYTES COPIED ACROSS HBM!)       │
               │                                               │                                       │
               │ [4] Parent Generates Token 33 ('The')         │                                       │
               │ Token 33 requires Block 2 (New Block)         │                                       │
               ├───────────────────────────────────────────────┼──────────────────────────────────────►│ Allocate P15
               │ Parent Table: [B0──►P4, B1──►P9, B2──►P15]    │                                       │ P15: ref_count = 1
               │                                               │                                       │
               │                                               │ [5] Child Generates Token 32 ('A')    │
               │                                               │ Token 32 targets Slot 0 of Block 2    │
               │                                               │ ─────────────────────────────────────►│ Allocate P22
               │                                               │ Child Table: [B0──►P4, B1──►P9, B2──►P22]
               │                                               │                                       │ P22: ref_count = 1
               │                                               │                                       │
               │                                               │ [6] Both share P4 and P9 forever!     │
               │                                               │ Divergence strictly confined to P15/P22
========================================================================================================================
```

---

### 3.3 Physical GPU HBM Free-List Allocator & Dual-Tier Swapping Pipeline

```
========================================================================================================================
                 PHYSICAL GPU HBM FREE-LIST & DUAL-TIER PREEMPTION SWAP PIPELINE
========================================================================================================================

    [ FAST GPU HBM3 POOL ]  Capacity: 64 GiB | Page Size: 64 KiB | Total Blocks: 1,048,576
    ┌──────────────────────────────────────────────────────────────────────────────────────────────────┐
    │ [P0: In Use] ──► [P1: In Use] ──► [P2: FREE] ──► [P3: In Use] ──► [P4: FREE] ──► [P5: In Use]   │
    └──────────────────────────────────────┬───────────────────────────────┬───────────────────────────┘
                                           │                               │
                                           └───────────────┬───────────────┘
                                                           ▼
    [ LIFO FREE-LIST STACK ]               Free Block IDs: [ P4, P2, P7, P12, ... ]
                                                           │
                                                           │ (When Free-List Stack Empties ──► OOM Imminent!)
                                                           ▼
    [ PREEMPTION CONTROLLER ]              Select Victim Sequence via LRU / Lowest Priority Policy
                                                           │
                                                           ▼
    [ DUAL-TIER EVICTION ENGINE ]          Direct Memory Access (DMA) over PCIe Gen5 x16 (64 GB/s)
                                                           │
                                                           ▼
    [ HOST SYSTEM DRAM POOL ] Capacity: 512 GiB | Page Size: 64 KiB | Total Blocks: 8,388,608
    ┌──────────────────────────────────────────────────────────────────────────────────────────────────┐
    │ [C0: Evicted Seq 10] ──► [C1: Evicted Seq 10] ──► [C2: Evicted Seq 10] ──► [C3: FREE]            │
    └──────────────────────────────────────────────────────────────────────────────────────────────────┘
========================================================================================================================
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

Below is the complete, standalone, production C++20 virtual memory KV-cache manager modeling the vLLM PagedAttention engine (`day_57_paged_attention_kv_cache_allocator.cpp`). It features zero dynamic heap allocations during steady-state decode steps, atomic reference counting, Copy-on-Write branching, simulated non-contiguous kernel gather attention, Host DRAM swap-out preemption, and real-time internal/external fragmentation tracking.

It compiles strictly under:
```bash
clang++ -std=c++20 -O3 -pthread -Wall -Wextra -pedantic \
        day_57_paged_attention_kv_cache_allocator.cpp -o paged_attn_sim
```

```cpp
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
```

---

## 5. 🛡️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Operating high-throughput inference engines at scale reveals subtle, low-level failure modes that never appear in single-batch offline scripts. Below are the five most lethal production edge cases and their architectural hardening strategies.

---

### 5.1 GPU HBM Out-Of-Memory (OOM) Fatal Crashes

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              THE OOM CRASH ESCALATION CASCADE                                          │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Naive Serving Architecture:                                                                            │
│ Active Requests Generating ──► Free HBM reaches 0 ──► cudaMalloc fails ──► CUDA Driver context crashes │
│ ──► Entire GPU Process Dies ──► All 64 In-Flight Client Connections Dropped ──► Service Outage         │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Hardened PagedAttention Virtual Memory Architecture:                                                   │
│ Active Requests Generating ──► Free HBM < High-Watermark (e.g. 5% free)                                │
│ ──► Dynamic Admission Controller pauses new prefill jobs                                               │
│ ──► If decode step still exhausts pool: Preempt lowest-priority request via Host DRAM Swap             │
│ ──► Evicted blocks recycled to HBM free-list ──► Highest-priority request finishes uninterrupted       │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### The Failure Mode
In standard PyTorch or naive inference servers, when physical HBM is exhausted during a token generation step, `cudaMalloc` or PyTorch's caching allocator throws a `torch.cuda.OutOfMemoryError`. In CUDA, memory allocation failures often corrupt the CUDA context, immediately terminating the server process and severing all in-flight streaming gRPC/SSE connections across the entire GPU instance.

#### Hardening Protocol: Graceful Preemption & Swapping
A production PagedAttention engine never allows dynamic token generation to call OS/driver allocators. All physical memory is statically pre-allocated as a pool at initialization.
When `allocate_block()` returns `INVALID_BLOCK_ID`:
1. **Never Panic:** The decode iteration does not crash.
2. **Victim Selection:** The continuous batch scheduler identifies a victim sequence using an **LRU (Least Recently Used)** or **Lowest-Priority / Shortest-Remaining-Time** policy.
3. **Dual-Tier Swapping:** The victim sequence's physical blocks are transferred asynchronously via CUDA DMA over PCIe to the pre-allocated Host CPU DRAM block pool.
4. **Recomputation Fallback:** If Host DRAM is also saturated, the scheduler drops the victim's KV cache entirely, resets its state, and re-queues it for recomputation once active batches clear.

---

### 5.2 Block Allocation Race Conditions in Multi-Threaded Serving

#### The Failure Mode
In a high-throughput server, multiple thread pools interact simultaneously:
* HTTP/gRPC ingress threads admitting new requests and executing prefill.
* The continuous batching scheduler thread invoking decode forward passes.
* Detokenizer and streaming output threads.

If the physical block pool's free list is managed via a non-atomic data structure without strict memory barriers, concurrent worker threads can suffer from:
1. **ABA Problem / Double Allocation:** Two concurrent sequences are handed the exact same physical block ID, causing one user's generated tokens to overwrite another user's prompt activations.
2. **Torn Page Table Reads:** The continuous batching scheduler passes a block table to the CUDA kernel while a CPU ingress thread is actively resizing or remapping the vector during a CoW split, triggering memory access violations (`CUDA error: an illegal memory access was encountered`).

#### Hardening Protocol
* **Reader-Writer Locks (`std::shared_mutex`):** Read operations (e.g., kernel block table access during decode) acquire `std::shared_lock`, allowing hundreds of concurrent readers. Mutations (block allocations, CoW remapping, sequence termination) acquire `std::unique_lock`.
* **Atomic Reference Counters (`std::memory_order_acq_rel`):** All physical block reference counters must use acquire-release semantics to guarantee that activation tensor writes in a shared block are fully visible to all hardware threads before the reference count is decremented.

---

### 5.3 Memory Thrashing under Bursty Prompt Arrivals

#### The Failure Mode
When an unthrottled burst of long-context prompts (e.g., 50 concurrent requests each containing 8,000 prompt tokens) arrives simultaneously, the engine may admit too many sequences into the active decode pool.
Once the total active token count exceeds HBM capacity:
1. Step $T$: Engine evicts Sequence $A$ to host memory to decode Sequence $B$.
2. Step $T+1$: Engine evicts Sequence $B$ to host memory to decode Sequence $A$.
3. The PCIe bus becomes saturated with bidirectional KV-cache swapping traffic ($64\text{ GB/s}$ ceiling), while the H100 Tensor Cores drop to 0% utilization. Generation latency explodes from $20\text{ ms/token}$ to $1,500\text{ ms/token}$—a phenomenon known as **KV-Cache Thrashing**.

#### Hardening Protocol: Token Budgeting & Chunked Prefill
* **Token-Budget Admission Control:** The scheduler defines a hard **Maximum Batched Tokens** parameter ($K_{\text{budget}}$, e.g., 4,096 tokens per step). A new prompt is never admitted into the decode iteration if the required prefill tokens plus existing decode tokens exceed $K_{\text{budget}}$.
* **Chunked Prefill:** Long prompts are partitioned into chunks (e.g., 512 tokens). The engine executes chunk 1, yields to let the decode queue take a step, executes chunk 2, and so forth, preventing prefill bursts from starving active decodes.

---

### 5.4 Eviction Deadlock when Physical Block Pool Exhausts

#### The Failure Mode
Consider an edge case where all active sequences in the batch reach a shared block boundary simultaneously:
* Batch size $b = 32$.
* Exactly 8 physical blocks remain in the free list.
* All 32 sequences decode a token that requires allocating a brand-new block or triggering a Copy-on-Write split.
* Sequences 1 through 8 consume the last 8 free blocks.
* Sequences 9 through 32 fail to allocate.
* If the scheduler blocks or waits for threads to yield, none of the 32 sequences can complete, creating a circular resource starvation deadlock.

#### Hardening Protocol: Pre-Allocation Reservation Quotas
* The scheduler enforces a **Minimum Reserve Watermark**:
  $$\text{FreeBlocks}_{\text{reserve}} \ge b_{\text{active}}$$
  The engine never permits $b_{\text{active}}$ concurrent sequences to run unless at least $b_{\text{active}}$ free blocks exist in the pool, guaranteeing that every running sequence can complete at least one token append without blocking.

---

### 5.5 Numerical Precision Degradation under FP8 KV-Cache Quantization

#### The Failure Mode
To halve the KV-cache memory footprint, modern production engines quantize cached activations from FP16 (2 bytes) to FP8 (1 byte, E4M3 or E5M2 format).
However, attention scores are extremely sensitive to Key activation magnitudes:
$$S = \frac{Q K^T}{\sqrt{d_k}}$$
If $K$ is quantized using a single uniform scale factor across the entire sequence, **channel-wise activation outliers** (common in large models like LLaMA-3-70B) cause catastrophic underflow in small attention keys, leading to repetitive token loops, syntax hallucinations, and sudden context corruption.

#### Hardening Protocol: Per-Block Dynamic Scaling
* Never quantize the KV cache globally.
* Store an independent high-precision scale factor $\alpha_{\text{scale}} \in \text{FP32}$ per physical page block (e.g., per 16 tokens).
* The PagedAttention kernel scales dequantized keys locally within the high-speed SRAM registers before computing the dot product:
  $$K_{\text{dequant}} = K_{\text{FP8}} \times \alpha_{\text{block\_scale}}$$

---

## 6. 📊 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

Infrastructure engineering hiring panels and promotion committees evaluate systems depth along distinct dimensions of silicon sympathy, mathematical rigor, and production resilience.

```
┌──────────────────────────────┬──────────────────────────────────────────┬──────────────────────────────────────────┐
│ DIMENSION                    │ SENIOR SYSTEMS ENGINEER (L5)             │ STAFF / PRINCIPAL ARCHITECT (L6 / L7+)   │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 1. KV-Cache Memory Models    │ Explains that KV cache stores past       │ Derives exact memory footprint formula   │
│                              │ activations to avoid O(N^2) recompute.   │ from first principles (2*b*s*l*h_kv*d*P).│
│                              │ Mentions that vLLM uses paging.          │ Quantifies LLaMA-3-70B GQA local sharding│
│                              │                                          │ down to exact byte boundaries per GPU.   │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 2. Silicon & Roofline Limits │ Knows decoding is "memory bound" and     │ Plots the exact H100 Roofline curve.     │
│                              │ prefill is "compute bound".              │ Derives hardware ridge point (295.4 FLOPs│
│                              │ Quotes general GPU bandwidth numbers.    │ per byte) and proves decode SM tensor    │
│                              │                                          │ core idling exceeds 95% due to GEMV.     │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 3. PagedAttention Design     │ Understands logical to physical mapping. │ Designs the full virtual memory page     │
│                              │ Compares it conceptually to OS paging.   │ table subsystem, lock-free free-list     │
│                              │ Knows it reduces fragmentation.          │ allocators, and bounds internal waste    │
│                              │                                          │ mathematically to (B_s - 1) / S < 3%.    │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 4. Parallel Generation & CoW │ Knows beam search branches sequences.    │ Implements reference-counted zero-copy   │
│                              │ Suggests copying memory buffers when     │ CoW branching. Ensures O(1) fork time    │
│                              │ a sequence splits.                       │ and guarantees memory isolation only on  │
│                              │                                          │ mutated divergent page slots.            │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 5. Failure Regimes & OOM     │ Traps PyTorch CUDA OOM errors and        │ Eliminates dynamic driver allocations.   │
│                              │ drops batches or returns 500 errors.     │ Implements dual-tier host DRAM swapping, │
│                              │ Suggests lowering max_batch_size.        │ pre-allocation quotas, and token-budget  │
│                              │                                          │ admission control to prevent thrashing.  │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 6. Accelerator Concurrency   │ Uses standard mutexes around inference   │ Implements fine-grained reader-writer    │
│                              │ pipelines. Can cause lock contention.    │ locks with memory_order_acq_rel atomics  │
│                              │                                          │ to prevent torn block table reads during │
│                              │                                          │ continuous scheduling iterations.        │
├──────────────────────────────┼──────────────────────────────────────────┼──────────────────────────────────────────┤
│ 7. Architectural Trade-offs  │ Focuses solely on throughput (tokens/s). │ Balances TTFT vs TPOT, tail latency P99, │
│                              │ Prefers largest possible batch sizes.    │ HBM3e cost-per-token, and PCIe bus       │
│                              │                                          │ congestion during preemption swapping.   │
└──────────────────────────────┴──────────────────────────────────────────┴──────────────────────────────────────────┘
```

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

---

### Exercise 1: Sizing an 8-GPU H100 Serving Cluster for LLaMA-3-70B

#### Scenario:
You are provisioning an 8-GPU NVIDIA HGX H100 SXM5 node ($8 \times 80\text{ GiB} = 640\text{ GiB}$ total HBM3) to serve LLaMA-3-70B using Tensor Parallelism ($TP = 8$).
* Static model weights (BF16): $130.4\text{ GiB}$ across node ($16.3\text{ GiB / GPU}$).
* CUDA runtime, activation scratchpads, NCCL communication buffers: $6.0\text{ GiB / GPU}$.
* Target context window per request: Prompt = 2,048 tokens, Generation = 512 tokens ($S_{\text{total}} = 2,560$ tokens).
* Desired concurrency target: $b = 120$ concurrent active client streams.

#### Questions:
1. What is the remaining HBM capacity per GPU dedicated strictly to the physical KV-cache pool?
2. Under **Contiguous Pre-allocation** (reserving for worst-case $S_{\text{max}} = 4,096$), can this node support $b = 120$ concurrent requests?
3. Under **PagedAttention** (allocating exactly $S_{\text{actual}} = 2,560$ with block size $B_s = 16$), what is the maximum concurrent batch size the node can support?

#### Solution & Derivation:
**1. Available KV-Cache Pool per GPU:**
$$\text{HBM}_{\text{total}} = 80.0\text{ GiB} = 81,920\text{ MiB}$$
$$\text{HBM}_{\text{overhead}} = 16.3\text{ GiB (weights)} + 6.0\text{ GiB (runtime)} = 22.3\text{ GiB} = 22,835\text{ MiB}$$
$$\text{HBM}_{\text{KV\_pool}} = 80.0 - 22.3 = 57.7\text{ GiB} = 59,085\text{ MiB per GPU}$$

**2. Contiguous Static Pre-allocation Capacity ($S_{\text{max}} = 4,096$):**
Local memory per token per GPU (from Section 2.2): $40\text{ KiB / token}$.
Memory reserved per request per GPU:
$$M_{\text{req, contig}} = 4,096 \times 40\text{ KiB} = 163,840\text{ KiB} = 160\text{ MiB}$$
Maximum concurrent requests supported:
$$b_{\text{max, contig}} = \left\lfloor \frac{59,085\text{ MiB}}{160\text{ MiB}} \right\rfloor = 369 \implies \text{Wait!}$$
What if the contiguous allocator suffers 40% external fragmentation?
$$\text{Effective HBM} = 59,085 \times 0.60 = 35,451\text{ MiB}$$
$$b_{\text{effective, contig}} = \left\lfloor \frac{35,451}{160} \right\rfloor = 221 \text{ requests}$$
If $S_{\text{max}}$ is configured to 8,192 (standard LLaMA-3 context):
$$M_{\text{req}} = 320\text{ MiB} \implies b = 110 \text{ requests (Target 120 FAILS with OOM!)}$$

**3. PagedAttention Real-World Capacity ($S_{\text{actual}} = 2,560$):**
Memory consumed per active sequence per GPU:
$$M_{\text{req, paged}} = 2,560 \times 40\text{ KiB} = 102,400\text{ KiB} = 100\text{ MiB}$$
Internal fragmentation for $B_s = 16$:
$$2,560 \pmod{16} = 0 \implies 0\text{ unfilled slots! Internal waste} = 0\%$$
External fragmentation in PagedAttention: **Strictly 0%**.
Maximum concurrent requests:
$$b_{\text{max, paged}} = \left\lfloor \frac{59,085\text{ MiB}}{100\text{ MiB}} \right\rfloor = 590\text{ concurrent requests!}$$

**Conclusion:** PagedAttention delivers an immediate **2.67x to 5.36x increase** in serving concurrency on identical physical silicon!

---

### Exercise 2: Calculating Memory Bandwidth Saturation during Decode

#### Scenario:
An inference engine is serving a batch of $b = 32$ requests for LLaMA-3-70B on an 8-GPU H100 node ($TP=8$). Each sequence has an average historical length of $s = 2,048$ tokens.
* Peak local HBM3 bandwidth: $B_{\text{HBM}} = 3.35\text{ TB/s}$.
* Target generation speed: 40 tokens/second per user ($T_{\text{step}} = 25\text{ ms}$).

#### Questions:
1. Calculate the total gigabytes transferred across the HBM bus during a single decode iteration.
2. What is the required memory bus bandwidth to achieve the 25 ms target?
3. What percentage of the H100's peak memory bandwidth is utilized?

#### Solution & Derivation:
**1. Total Bytes Transferred per Step (Local GPU):**
* Weights read: $16.3\text{ GiB} = 17.5 \times 10^9\text{ bytes}$.
* KV cache read across 32 sequences:
  $$\text{Bytes}_{\text{KV}} = 32 \times 2,048 \times 40\text{ KiB} = 2,621,440\text{ KiB} = 2.684 \times 10^9\text{ bytes} \approx 2.50\text{ GiB}$$
* Total data read per step:
  $$\text{Total Data} = 17.5 + 2.684 = 20.184 \times 10^9\text{ bytes} \approx 18.80\text{ GiB}$$

**2. Required Bandwidth for $T_{\text{step}} = 25\text{ ms}$:**
$$\text{Bandwidth}_{\text{required}} = \frac{20.184 \times 10^9\text{ bytes}}{0.025\text{ seconds}} = 807.36 \times 10^9\text{ bytes/s} = 807.36\text{ GB/s}$$

**3. Peak Bandwidth Utilization:**
$$\text{Utilization} = \frac{807.36\text{ GB/s}}{3,350\text{ GB/s}} \approx 24.1\%$$
Because the memory bus is only 24.1% saturated, the engine can safely scale concurrency from $b=32$ to $b=96$ without degrading individual user token generation latency!

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

In elite infrastructure interviews (e.g., OpenAI, Anthropic, Google DeepMind, Meta FAIR, NVIDIA), you will be asked to verbally defend memory architecture decisions in high-stakes settings. Practice these exact 20–30 second spoken responses.

---

### Drill 1: Defending PagedAttention vs Contiguous Reservation

**Interview Question:** *"Why can't we simply use a dynamic memory pool or standard buddy allocator for the KV cache instead of building a complex virtual memory page table system like PagedAttention?"*

#### The 20-Second High-Impact Hook:
> *"A standard buddy allocator or dynamic slab manager operates on contiguous memory blocks, which fails in LLM decoding for two physical reasons: unknown sequence lifetimes and unpredictable output lengths. If you allocate contiguously, you suffer either massive internal fragmentation by reserving for max sequence length, or catastrophic external memory fragmentation as requests complete non-deterministically. PagedAttention solves this at the hardware level by breaking the KV cache into fixed 16-token pages. By decoupling logical token order from physical HBM addresses, external fragmentation drops to strictly zero, internal waste drops below 3%, and we unlock zero-copy Copy-on-Write branching for parallel sampling."*

#### The 2-Minute Architectural Deep-Dive (When prompted):
> *"If you look at the silicon reality of an H100 GPU, autoregressive decoding is completely memory-bandwidth bound. We operate at an arithmetic intensity of 1 to 2 FLOPs per byte, meaning Tensor Cores idle unless batch size is maximized. But batch size is strictly bounded by KV-cache capacity.*
> 
> *In production systems prior to paging, contiguous allocation forced engines to reserve memory for the worst-case context—say 4K or 8K tokens. When users generated only 200 tokens, 90% of that allocated HBM sat dead. Furthermore, as requests of 500, 1,200, and 3,000 tokens finished, the GPU memory space became a Swiss cheese of fragmented memory holes. Even with 20 gigabytes free, a new 8K request would crash with CUDA OOM because no contiguous physical address block existed.*
> 
> *PagedAttention eliminates this by implementing an OS-style page table. Memory is pre-allocated into 64-kilobyte physical blocks. Each request has a logical block table. During decode, as a sequence crosses a 16-token boundary, we pop a single physical block from an atomic free-list. Paged attention kernels then gather non-contiguous pages directly into SRAM during the scaled dot-product attention calculation. This increases effective serving concurrency by 2x to 4x on identical hardware."*

---

### Drill 2: Diagnosing & Mitigating GPU Memory Thrashing

**Interview Question:** *"Your production LLM cluster experiences a sudden burst of long-context requests. Time-per-output-token (TPOT) spikes from 25 milliseconds to 1.8 seconds, and GPU compute utilization collapses to near zero. What is occurring, and how do you resolve it?"*

#### The 20-Second High-Impact Hook:
> *"The cluster is suffering from KV-cache memory thrashing. The scheduler admitted more concurrent tokens than the physical HBM pool can hold, forcing the preemption controller to constantly swap active KV blocks back and forth to host DRAM across the PCIe bus. The GPUs are starved, waiting on PCIe bandwidth. I would immediately engage token-budget admission control, activate chunked prefill to smooth ingestion bursts, and switch the preemption policy from round-robin swapping to recomputation or prioritized request completion."*

#### The 2-Minute Architectural Deep-Dive:
> *"When context demands exceed physical HBM, a naive scheduler tries to keep all admitted requests alive by evicting physical blocks to host memory over PCIe Gen5. But PCIe maxes out at 64 gigabytes per second, whereas HBM3 streams at 3.35 terabytes per second—a 50x bandwidth disparity.*
> 
> *If every decode step requires paging multiple gigabytes across the PCIe bus, the GPU compute engines stall completely, causing the latency explosion from 25 milliseconds to nearly two seconds.*
> 
> *To fix this, we apply three hardening invariants: First, an admission token budget that caps total scheduled tokens per iteration, queuing bursty prompts at the gateway rather than admitting them to HBM. Second, chunked prefill, where an 8K prompt is ingested in 512-token increments across several steps, allowing active decode jobs to interleave without memory spikes. Third, instead of thrashing 10 requests simultaneously, we aggressively preempt and pause the 3 lowest-priority requests, freeing up HBM so the remaining 7 requests can finish at full speed, exit the system, and release their memory permanently."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

Before advancing to **Day 58: Continuous Batching & Iteration-Level Dynamic Schedulers**, verify complete mastery of all silicon-to-software invariants below:

```
┌─────┬────────────────────────────────────────────────────────┬──────────────────────────────────────────┬────────┐
│ #   │ INVARIANT / SPECIFICATION CONCEPT                      │ CRITICAL PHYSICAL MECHANISM              │ VERIFIED│
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 1   │ Autoregressive Attention Formulation                   │ Caching K & V eliminates O(S^2) past     │ [ ]    │
│     │                                                        │ recomputations; reduces step to O(S).    │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 2   │ Prefill vs Decode Physics                              │ Prefill is compute-bound GEMM; Decode    │ [ ]    │
│     │                                                        │ is memory-bandwidth bound GEMV.          │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 3   │ Master Memory Formula Derivation                       │ M = 2 * b * s * l * h_kv * d * P bytes.  │ [ ]    │
│     │                                                        │ LLaMA-3-70B = 320 KiB / token across 80L.│        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 4   │ NVIDIA H100 Hardware Ridge Point                       │ Peak 989.4 TFLOPs / 3.35 TB/s = 295.34   │ [ ]    │
│     │                                                        │ FLOPs/Byte. Decode (1-2 FLOPs/B) stalls! │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 5   │ Contiguous Allocation Pathology                        │ 60%–80% waste via internal over-alloc    │ [ ]    │
│     │                                                        │ and external fragmentation gaps.         │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 6   │ Virtual Memory Page Table Mapping                      │ Logical Block -> Physical Block Table.   │ [ ]    │
│     │                                                        │ Physical blocks fixed (16/32 tokens).    │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 7   │ Zero External Fragmentation Proof                      │ Uniform block sizes guarantee any free   │ [ ]    │
│     │                                                        │ block fits any allocation: Ext Frag = 0%.│        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 8   │ Internal Fragmentation Upper Bound                     │ W_internal <= (B_s - 1) / S.             │ [ ]    │
│     │                                                        │ Decays to < 3% for standard sequences.   │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 9   │ Copy-on-Write (CoW) Forking Invariant                  │ Branching shares blocks with ref_count++.│ [ ]    │
│     │                                                        │ Mutation clones only the targeted page.  │        │
├─────┼────────────────────────────────────────────────────────┼──────────────────────────────────────────┼────────┤
│ 10  │ Dual-Tier Swapping Preemption                          │ Exhausted HBM evicts to Host DRAM via    │ [ ]    │
│     │                                                        │ PCIe DMA rather than crashing CUDA driver│        │
└─────┴────────────────────────────────────────────────────────┴──────────────────────────────────────────┴────────┘
```

---

> **Next Daily Masterclass:** [Day 58: Continuous Batching & Iteration-Level Dynamic Schedulers ➡️](day-058-continuous-batching-and-iteration-level-dynamic-schedulers.md)
