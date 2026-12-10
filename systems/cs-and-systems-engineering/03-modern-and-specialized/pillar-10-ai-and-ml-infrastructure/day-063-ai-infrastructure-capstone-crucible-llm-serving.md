---
status: learning
tags: [systems, cs-and-systems-engineering, modern-and-specialized]
updated: 2026-12
---

# 🏛️ DAY 63: GRAND AI INFRASTRUCTURE CAPSTONE CRUCIBLE: END-TO-END LLM SERVING & RETRIEVAL ENGINE

> **Navigation:** [⬅️ Previous: Day 62: Streaming Feature Stores, Chandy-Lamport & Lakehouse Engines](day-062-streaming-feature-stores-chandy-lamport-lakehouse.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Pillar 10 Roadmap](ai-ml-infrastructure-roadmap.md) | [Next: Pillar 11: Cloud-Native & Kubernetes ➡️](../pillar-11-cloud-native-and-kubernetes/cloud-native-kubernetes-roadmap.md)

---

```
========================================================================================================================
                      PILLAR 10 CAPSTONE: PLANETARY AI SERVING, RETRIEVAL & RESILIENCE CRUCIBLE
========================================================================================================================

    [ API INGRESS GATEWAY ]           Asynchronous Request Multiplexing ──► Tokenizer ──► Embedding Generator
                                                               │
    [ HNSW VECTOR RETRIEVAL ]         High-Dim Skip-Graph ──► Greedy Multi-Layer Search ──► Top-K Context Injection
                                                               │
    [ CONTINUOUS BATCH SCHEDULER ]    Iteration-Level Loop ──► Chunked Prefill (GEMM) ──► Autoregressive Decode (GEMV)
                                                               │
    [ PAGEDATTENTION VIRTUAL MEMORY ] Logical Block Table ──► Non-Contiguous HBM Blocks ──► Host DRAM Pinned Swap Space
                                                               │
    [ SPECULATIVE DECODING VERIFIER ] Small Draft Proposal (γ) ──► Parallel Target Verification ──► Modified Rejection Sampling
                                                               │
    [ HIGH-PRESSURE FAULT RECOVERY ]  Dynamic Watermarks (85%/50%) ──► Victim Preemption ──► Host Swapping ──► Recomputation
========================================================================================================================
```

---

## 1. 🧭 ARCHITECTURAL CORE & DEEP-DIVE THEORY

Modern large language model (LLM) serving systems represent the pinnacle of distributed systems engineering, computer architecture, and high-performance computing. At scale, an AI serving engine is not a passive mathematical evaluator; it is an active, multi-tiered operating system that manages virtualized memory across high-bandwidth accelerator silicon, coordinates asynchronous token streaming across thousands of concurrent network connections, resolves sub-millisecond approximate nearest neighbor searches across multi-billion-vector embeddings, and dynamically re-schedules execution graphs at microsecond iteration boundaries.

Day 63 represents the Grand Capstone Crucible of Pillar 10. In this capstone, we synthesize the foundational concepts mastered across the preceding six days into a unified, publication-grade architectural framework.

---

### 1.1 The 5W1H Taxonomy: Planetary AI Serving Infrastructure

```
┌──────────────────┬─────────────────────────────────────────────────────────────────────────────────────────────────┐
│ 5W1H DIMENSION   │ SYSTEM SPECIFICATION & PRODUCTION REALITY                                                       │
├──────────────────┼─────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO           │ • Core Actors: Continuous Batch Schedulers (vLLM, TensorRT-LLM, TGI), Memory Virtualizers,      │
│                  │   Vector Search Engines (Milvus, Qdrant, Faiss), Speculative Verifiers, and Edge Gateways.     │
│                  │ • Stakeholders: Principal AI Infrastructure Architects, Inference Platform Leads, LLM SREs.    │
├──────────────────┼─────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT          │ • Core Abstractions: Autoregressive KV-Cache Virtual Memory Paging, Dynamic Chunked Prefill,    │
│                  │   Multi-Layer HNSW Vector Indexing, Speculative Rejection Sampling, and Memory Swap Preemption. │
│                  │ • Invariants: Exact Autoregressive Distribution Preservation ($\mathbb{P}(x) = p(x)$),        │
│                  │   Zero External Memory Fragmentation, Zero Leaked Physical Blocks, and Lossless State Swap.     │
├──────────────────┼─────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN          │ • When to Deploy: High-concurrency enterprise LLM serving (> 1,000 QPS), low-latency interactive │
│                  │   chatbots (TTFT < 50 ms, TPOT < 15 ms), agentic RAG workflows, and multi-tenant AI platforms.  │
│                  │ • Failure Regimes: High-Bandwidth Memory (HBM) Out-of-Memory (OOM) fatal panics, preemption      │
│                  │   thrashing ping-pong, straggler rank latency amplification in TP, and HNSW graph disconnects.  │
├──────────────────┼─────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE         │ • Silicon Topography: Accelerator High-Bandwidth Memory (HBM3e @ 4.8 TB/s) vs Ultra-Fast SRAM   │
│                  │   Register Files (150 TB/s) vs Host DRAM (DDR5 @ 300 GB/s) vs PCIe Gen 5 Bus (64 GB/s).        │
│                  │ • Distributed Topography: Intra-node NVLink mesh (900–1800 GB/s) ──► Top-of-Rack Switch         │
│                  │   ──► Dual-Rail 800G RoCEv2/InfiniBand Fabrics with GPUDirect RDMA.                             │
├──────────────────┼─────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY           │ • Physical Necessity: Autoregressive decoding is bound by memory bandwidth ($O(1)$ arithmetic   │
│                  │   intensity). PagedAttention and Speculative Verification amortize memory bus transactions,     │
│                  │   multiplying aggregate cluster throughput by 3x–5x without altering output numerical accuracy. │
├──────────────────┼─────────────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW           │ • Architectural Mechanics: Interleaving prefill and decode iterations, mapping virtual logical   │
│                  │   block tables to physical HBM block pools, executing modified rejection sampling, and swapping │
│                  │   preempted victim blocks to pinned host memory over DMA when GPU capacity hits watermarks.    │
└──────────────────┴─────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.2 Planetary AI Systems Synthesis: The Five Cohesive Subsystems

A production-grade, planetary AI serving engine coordinates five distinct subsystems in a non-blocking, pipelined feedback loop:

```
┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                PLANETARY AI SERVING & RAG INTEGRATED ENGINE PIPELINE                             │
└──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┘

   Client HTTP/gRPC Queries
              │
              ▼
  ┌──────────────────────────────────────┐
  │ 1. Asynchronous API Ingress Gateway  │  • Connection multiplexing, token rate-limiting
  │    & Tokenizer Runtime               │  • Streaming Server-Sent Events (SSE) backpressure
  └──────────────────┬───────────────────┘
                     │ Query Text & Embedding Vector
                     ▼
  ┌──────────────────────────────────────┐
  │ 2. HNSW Multi-Layer Vector Retriever │  • Sub-millisecond ANN search across enterprise facts
  │    (RAG Grounding Engine)            │  • Top-K context synthesis & prompt augmentation
  └──────────────────┬───────────────────┘
                     │ Augmented Prompt Tokens
                     ▼
  ┌──────────────────────────────────────┐
  │ 3. Continuous Batching Scheduler     │  • Iteration-level scheduling loop (tick-by-tick)
  │    (Dynamic Iteration Dispatcher)    │  • Compute-bound Prefill vs Bandwidth-bound Decode segregation
  └───────┬──────────────────────┬───────┘
          │                      │
          ▼                      ▼
  ┌─────────────────────┐  ┌────────────────────────────────────────────────────────┐
  │ 4. PagedAttention   │  │ 5. Speculative Decoding Verification Engine            │
  │    Virtual Memory   │  │    (Draft Model Proposer & Parallel Target Verifier)   │
  │    Manager          │  └────────────────────────────────────────────────────────┘
  │                     │      │
  │  • Logical Tables   │      ├── Propose $\gamma$ draft tokens ($q(x)$)
  │  • HBM Block Pool   │      ├── Parallel Target verification forward pass ($p(x)$)
  │  • Copy-on-Write    │      └── Modified rejection sampling: accept or resample
  │  • Host DRAM Swap   │
  └─────────────────────┘      │
          ▲                    │
          │                    ▼
          └──────────── Stream Verified Tokens to Client Callback (SSE / HTTP/2)
```

#### Subsystem 1: Asynchronous API Ingress Gateway & Tokenizer Runtime
The Ingress Gateway terminates incoming HTTP/2, HTTP/3, and gRPC client connections. It encapsulates raw prompt payloads, translates Unicode strings into integer token sequences via byte-pair encoding (BPE) or WordPiece tokenizers, and attaches streaming response callbacks. To prevent thread pool starvation under thousands of concurrent client connections, the gateway leverages asynchronous I/O (`epoll` or Linux `io_uring`) and hands request descriptors off to the scheduler via lock-free or multi-producer, multi-consumer (MPMC) queues.

#### Subsystem 2: High-Dimensional HNSW Vector Store for RAG Grounding
Real-world enterprise models suffer from catastrophic hallucination and knowledge cutoff limitations. The Retrieval-Augmented Generation (RAG) subsystem dynamically grounds incoming queries by performing approximate nearest neighbor (ANN) search over an on-chip, multi-layer Hierarchical Navigable Small World (HNSW) skip-graph.
* Upon receiving a client query, the gateway executes a lightweight forward pass through an embedding model (e.g., 64-dimensional or 1024-dimensional normalized vectors).
* The HNSW index performs greedy logarithmic descent through sparse upper layers down to layer 0, where a multi-candidate beam search isolates the top-$k$ nearest semantic knowledge items.
* These knowledge chunks are synthesized into an augmented prompt buffer before entering the scheduler queue.

#### Subsystem 3: Continuous Batching Iteration-Level Dynamic Scheduler
Traditional deep learning serving systems batched requests statically at request boundaries: if request A generated 50 tokens and request B generated 500 tokens, request A’s GPU memory and compute slots remained idle for 450 iterations waiting for request B to finish.
**Continuous Batching** operates at the granularity of individual forward-pass iterations:
* **Chunked Prefill:** When new requests arrive, their large prompt sequences (often 2,000+ tokens) are divided into discrete chunks (e.g., 256 or 512 tokens). This bounds the maximum execution time of the compute-bound matrix-matrix multiplication (GEMM) and prevents incoming prefills from starving ongoing decode requests.
* **Autoregressive Decode Step:** In every iteration, the scheduler evaluates all actively decoding sequences, dispatching a single-token or multi-token forward step in parallel across Tensor Cores.
* **Immediate Retirement:** The moment an individual sequence emits `<EOS>` or reaches its maximum token budget, it is retired immediately, and its allocated physical memory is returned to the pool for reuse in the very next microsecond iteration.

#### Subsystem 4: PagedAttention Virtual Memory Manager
In traditional LLM serving, physical accelerator memory is pre-allocated contiguously based on the maximum possible context window (e.g., 8,192 tokens). Because real request lengths vary widely, this creates **60% to 80% internal and external memory fragmentation**, leading to premature GPU Out-of-Memory (OOM) crashes.
Inspired by classical operating system virtual memory paging:
* Accelerator High-Bandwidth Memory (HBM) is partitioned into fixed-size physical blocks (typically 16 or 32 tokens per block).
* Each request maintains a dynamic **Logical Block Table** mapping logical token indices (`token_index / BLOCK_SIZE`) to non-contiguous physical block IDs in GPU HBM.
* External fragmentation is eliminated entirely (0%). Internal fragmentation is strictly constrained to the final physical block of a sequence ($\le \text{BLOCK\_SIZE} - 1$ tokens).
* **Copy-on-Write (CoW) Prefix Sharing:** When multiple client requests share identical system instructions or document context, they reference the identical physical blocks with incremented reference counters, allocating new physical blocks only when mutating state during generation.

#### Subsystem 5: Speculative Decoding Verification Engine
Autoregressive decoding is physically bound by memory bandwidth: for every token generated, all 140 GB of model weights (for a 70B parameter model) must be streamed from HBM into SRAM register files, yielding an arithmetic intensity of $\sim 1\text{ FLOP/Byte}$—far below the H100’s hardware ridge point of $\sim 295\text{ FLOPs/Byte}$.
Speculative Decoding breaks this memory-bandwidth bottleneck:
1. A small, ultra-fast **Draft Model** (e.g., 1B–7B parameters) autoregressively speculates $\gamma$ candidate tokens (e.g., $\gamma = 3$ to $5$).
2. The massive **Target Model** (e.g., 70B parameters) evaluates all $\gamma$ candidate tokens simultaneously in a **single forward pass** using compute-dense GEMM kernels rather than memory-bound GEMV kernels.
3. The engine executes **Modified Rejection Sampling**: candidate tokens are evaluated sequentially against target probabilities. Accepted tokens are appended to the KV-cache; upon the first rejection, a bonus token is resampled from the adjusted probability residual, guaranteeing that the final output follows the exact mathematical distribution of the target model with zero quality degradation.

---

### 1.3 Silicon Sympathy: Accelerator Memory Topography & The Roofline Ridge

To design resilient AI serving engines, an engineer must possess mechanical sympathy with the physical hardware architecture of modern accelerators (e.g., NVIDIA Hopper H100, Blackwell B200, AMD MI300X, Google TPU v5e).

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 SILICON MEMORY HIERARCHY & BANDWIDTHS                             │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│   [ On-Chip SRAM Register Files / Shared Memory ]  ──► Bandwidth: ~150 TB/s | Capacity: ~50 MB    │
│            ▲                                                                                      │
│            │ (Fused Kernel SRAM Tiling / FlashAttention)                                          │
│   [ High-Bandwidth Memory: HBM3e ]                 ──► Bandwidth: 4.8 TB/s  | Capacity: 80–141 GB │
│            ▲                                                                                      │
│            │ (PCIe Gen 5 Bus: 64 GB/s bi-directional)                                             │
│   [ Host CPU DRAM: Pinned DDR5 Memory ]            ──► Bandwidth: 300 GB/s  | Capacity: 1–2 TB    │
│            ▲                                                                                      │
│            │ (Inter-Node Dual-Rail RoCEv2 / InfiniBand Fabrics: 800 Gbps via GPUDirect RDMA)      │
│   [ Remote Node Accelerator HBM / Lakehouse Storage ]                                             │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### The Hardware Ridge Point Formula
The Roofline Model defines whether an operational phase is compute-bound or memory-bandwidth bound:
$$I_{\text{ridge}} = \frac{\text{Peak Accelerator Compute (FLOPs/sec)}}{\text{Peak Memory Bandwidth (Bytes/sec)}}$$

On an NVIDIA H100 SXM5 GPU:
* **FP16 Tensor Core Peak:** $989.5 \times 10^{12} \text{ FLOPs/sec}$ ($989.5\text{ TFLOPS}$).
* **HBM3 Memory Bandwidth:** $3.35 \times 10^{12} \text{ Bytes/sec}$ ($3.35\text{ TB/s}$).
$$I_{\text{ridge}} = \frac{989.5 \times 10^{12}}{3.35 \times 10^{12}} \approx 295.4\text{ FLOPs/Byte}$$

* **Prefill Phase (Prompt Processing):** Evaluates $N$ tokens simultaneously. Arithmetic intensity is proportional to sequence length $S$: $I \approx \frac{2 \cdot P \cdot S}{2 \cdot P} = S\text{ FLOPs/Byte}$. When $S \ge 512$, $I > I_{\text{ridge}}$, placing execution firmly in the **Compute-Bound** regime where Tensor Cores operate at peak efficiency.
* **Decode Phase (Token Generation):** Evaluates $1$ token at a time for batch size $B$. Arithmetic intensity is $I \approx \frac{2 \cdot P \cdot B}{2 \cdot P + 2 \cdot B \cdot S \cdot d} \approx B\text{ FLOPs/Byte}$. For small batch sizes ($B < 32$), $I \ll I_{\text{ridge}}$, placing execution deep in the **Memory-Bandwidth Bound** regime. The Tensor Cores sit starved for data while HBM memory buses are 100% saturated.

---

### 1.4 Dynamic GPU Memory Pressure, Preemption & Tiered Swapping

In high-concurrency production deployments, incoming traffic is non-stationary and subject to sudden bursts. When total active KV-cache block demand exceeds physical GPU HBM capacity, an unmitigated engine suffers a fatal segmentation fault or CUDA out-of-memory error (`cudaErrorMemoryAllocation`).

To achieve Five-Nines (99.999%) availability, the serving engine implements **Tiered Fault Recovery**:

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                               TIERED MEMORY PRESSURE RECOVERY FLOW                                │
├───────────────────────────────────────────────────────────────────────────────────────────────────┤
│                                                                                                   │
│   Normal Operation (GPU HBM Util < 80%)                                                           │
│     ├── Interleave Chunked Prefills & Speculative Decode Steps                                    │
│     └── Dynamic Block Allocation via Free Pool                                                    │
│                                                                                                   │
│   High Watermark Breached (GPU HBM Util > 85% or Free Blocks = 0)                                 │
│     ├── Halt Ingress Admission (Hold incoming requests in Waiting Queue)                          │
│     ├── Identify Preemption Victim (Lowest progress / newest decode sequence)                    │
│     ▼                                                                                             │
│   [ Tier 1: Swapping to Host DRAM ]                                                               │
│     ├── Allocate pinned Host DRAM blocks                                                          │
│     ├── Transfer KV blocks across PCIe via asynchronous DMA (`swap_out`)                          │
│     ├── Free victim GPU HBM blocks ──► Unfreeze remaining active sequences                        │
│     └── Victim enters SWAPPED_TO_HOST state                                                       │
│                                                                                                   │
│   If Host DRAM Swap Space Exhausted                                                               │
│     ▼                                                                                             │
│   [ Tier 2: Sequence Preemption & Recomputation ]                                                 │
│     ├── Deallocate victim's GPU and Host blocks entirely                                          │
│     ├── Discard generated tokens; reset prefill offset to 0                                       │
│     └── Prepend victim to Head of WAITING_PREFILL queue for recomputation                         │
│                                                                                                   │
│   Recovery Phase (GPU HBM Util < 50% AND Post-Swap Utilization < 85%)                             │
│     ├── Dequeue victim from Swapped Queue                                                         │
│     ├── Transfer KV blocks back to GPU HBM via DMA (`swap_in`)                                    │
│     └── Resume decode loop transparently with zero data loss                                      │
│                                                                                                   │
└───────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Preemption Thrashing (The Swapping Ping-Pong Antipattern)
A naive scheduler swaps out a sequence when memory reaches 86%, observes memory drop to 84%, and immediately swaps the sequence back in on the next iteration—which pushes memory back to 86%, triggering immediate re-preemption. This pathology is known as **Preemption Thrashing**.
To eliminate thrashing, the engine enforces a strict **Hysteresis Invariant**:
$$\text{Allow Swap-In iff: } \quad \frac{\text{Blocks}_{\text{used}} + \text{Blocks}_{\text{victim}}}{\text{Blocks}_{\text{total}}} < \tau_{\text{high}}$$
A sequence is restored from host DRAM if and only if its full restoration will not push aggregate GPU utilization back above the high watermark.

---

### 1.5 Production Incident Triage at Scale

#### Incident 1: The HBM Out-of-Memory (OOM) Cascade
* **Symptom:** A sudden 5x spike in client traffic causes all GPUs in a tensor-parallel replica group to crash simultaneously with `CUDA out of memory` errors.
* **Root Cause:** Contiguous memory allocators attempted to reserve maximal context buffers for all incoming connections simultaneously. As physical HBM was exhausted, pending kernel launches failed, causing uncaught exceptions that brought down the serving daemon.
* **Remediation:** Deploy PagedAttention virtual block allocation with strict admission control. When free blocks fall below a safety threshold ($k_{\text{safe}} = 2$), the scheduler blocks new admissions and activates victim preemption, preserving cluster stability under arbitrary traffic surges.

#### Incident 2: Straggler Rank Latency Amplification in Tensor Parallelism
* **Symptom:** In a TP=8 serving cluster, P99 Time Per Output Token (TPOT) spikes from 12 ms to 180 ms, while median P50 latency remains unaffected.
* **Root Cause:** Tensor Parallelism requires two `All-Reduce` collectives per Transformer layer across the forward pass (e.g., 64 layers = 128 synchronization barriers per token). A single GPU experiencing thermal throttling or PCIe link degradation slows down its local GEMM kernel, forcing the other 7 GPUs to spin at the NCCL barrier.
* **Remediation:** Enforce CPU and GPU core pinning (`taskset`, `numactl`), isolate PCIe/NVLink hardware error counters (`nvidia-smi dmon -s u`), and implement hedged execution or replica failover when an individual rank’s EWMA latency deviates by more than $3\sigma$.

#### Incident 3: KV-Cache Fragmentation Leaks & Zombie Physical Blocks
* **Symptom:** Over a 48-hour operational window, available GPU memory steadily declines despite constant QPS, until the engine triggers preemption under trivial loads.
* **Root Cause:** Shared prefix blocks managed under Copy-on-Write (CoW) had reference counter decrement omissions during client connection cancellations (e.g., client drops TCP socket while response is streaming). The allocated blocks remained marked as "used" indefinitely.
* **Remediation:** Implement RAII-scoped block lease guards. Wrap sequence cleanup in `try-finally` blocks that audit reference counts against active sequence table descriptors upon sequence retirement.

#### Incident 4: HNSW Vector Index Recall Collapse Under High QPS Ingestion
* **Symptom:** During live document ingestion into a RAG vector index, retrieval recall drops from 98.5% to 64.2%, and search queries occasionally return empty candidate sets.
* **Root Cause:** Concurrent thread insertion into the HNSW graph mutated adjacency lists without atomic bidirectional linking, causing orphaned nodes and disconnected subgraphs during heuristic neighbor pruning.
* **Remediation:** Decouple insertion into an append-only staging buffer with multi-version concurrency control (MVCC) or reader-writer shared mutexes (`std::shared_mutex`), reconciling graph edges through asynchronous background batch maintenance.

---

## 2. 🔢 PRODUCTION MATHEMATICAL FORMULATIONS & COMPLEXITY DERIVATIONS

### 2.1 End-to-End SLA Latency Budget Breakdown

For an interactive RAG LLM query requesting $N_{\text{out}}$ tokens, total end-to-end user-perceived latency $T_{\text{total}}$ is formally budgeted as:
$$T_{\text{total}} = T_{\text{ingress}} + T_{\text{retrieval}} + T_{\text{TTFT}} + \sum_{i=2}^{N_{\text{out}}} T_{\text{TPOT}}(i)$$

```
┌───────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                   END-TO-END SLA LATENCY BUDGET                                   │
├──────────────────────┬──────────────────────┬─────────────────────────────────────────────────────┤
│ Latency Component    │ Target Production SLA│ Governing Physical Bottleneck                       │
├──────────────────────┼──────────────────────┼─────────────────────────────────────────────────────┤
│ $T_{\text{ingress}}$  │ $\le 2\text{ ms}$    │ OS TCP Stack, TLS Handshake, JSON Parsing           │
│ $T_{\text{retrieval}}$│ $\le 8\text{ ms}$    │ HNSW Skip-Graph Traversal ($O(M \log N \cdot d)$)   │
│ $T_{\text{TTFT}}$     │ $\le 45\text{ ms}$   │ Chunked Prefill GEMM Compute ($O(S_{\text{prompt}})$)│
│ $T_{\text{TPOT}}$     │ $\le 15\text{ ms}$   │ Autoregressive Decode HBM Bandwidth ($O(1)$)        │
└──────────────────────┴──────────────────────┴─────────────────────────────────────────────────────┘
```

#### 1. Vector Retrieval Complexity (HNSW)
Searching an HNSW skip-graph of $N$ vectors with dimension $d$ and connectivity parameter $M$:
$$T_{\text{retrieval}} = O\left(M \cdot \log N \cdot d\right) + O\left(efSearch \cdot M \cdot d\right)$$
The upper layers execute greedy descent in $O(\log N)$ hops; layer 0 executes beam search over candidate pool size $efSearch$.

#### 2. Time to First Token (TTFT) Formulation
TTFT is dominated by the compute-bound prompt prefill phase:
$$T_{\text{TTFT}} = \frac{2 \cdot P \cdot S_{\text{prompt}}}{\text{TFLOPS}_{\text{effective}}} + T_{\text{overhead}}$$
Where $P$ is model parameter count, $S_{\text{prompt}}$ is prompt token length (including injected RAG context), and $\text{TFLOPS}_{\text{effective}} = \text{Peak TFLOPS} \times \text{MFU}$ (Model FLOPs Utilization, typically 40%–55%).

#### 3. Time Per Output Token (TPOT) Formulation
TPOT is dominated by memory bandwidth during autoregressive decoding:
$$T_{\text{TPOT}} = \frac{W_{\text{weights}} + \text{KV}_{\text{active}}(B, S_{\text{ctx}})}{\text{Bandwidth}_{\text{HBM}} \times \text{MBU}} + T_{\text{kernel\_launch}}$$
Where:
* $W_{\text{weights}} = P \times \text{BytesPerParam}$ (e.g., $70 \times 10^9 \times 2 = 140\text{ GB}$ for FP16).
* $\text{KV}_{\text{active}} = 2 \times B \times L \times H_{\text{kv}} \times D_{\text{head}} \times S_{\text{ctx}} \times \text{BytesPerParam}$.
* $\text{MBU}$ is Memory Bandwidth Utilization (typically 65%–80%).

---

### 2.2 Speculative Decoding: Mathematical Proof of Distribution Preservation

Let $q(x)$ be the probability distribution of the draft model, and $p(x)$ be the probability distribution of the target model over vocabulary $\mathcal{V}$.
For each candidate token $x \sim q(x)$, the modified rejection sampling acceptance probability is:
$$\alpha(x) = \min\left(1, \frac{p(x)}{q(x)}\right)$$

If candidate $x$ is rejected, a replacement token $x_{\text{new}}$ is sampled from the residual distribution $p'(x)$:
$$p'(x) = \frac{\max(0, p(x) - q(x))}{\sum_{y \in \mathcal{V}} \max(0, p(y) - q(y))}$$

#### Formal Invariant Proof: Output Distribution Exact Identity
We prove that the probability of emitting token $x$ under speculative rejection sampling is identically equal to $p(x)$:

$$\mathbb{P}(\text{emitted } x) = \mathbb{P}(\text{draft accepts } x) + \mathbb{P}(\text{draft rejects and resamples } x)$$

1. Probability of drafting and accepting $x$:
$$\mathbb{P}(\text{draft accepts } x) = q(x) \cdot \alpha(x) = q(x) \cdot \min\left(1, \frac{p(x)}{q(x)}\right) = \min(q(x), p(x))$$

2. Total probability of rejection across all candidates:
$$P_{\text{reject}} = 1 - \sum_{y \in \mathcal{V}} \min(q(y), p(y)) = \sum_{y \in \mathcal{V}} \left(p(y) - \min(q(y), p(y))\right) = \sum_{y \in \mathcal{V}} \max(0, p(y) - q(y))$$

3. Probability of rejection followed by resampling $x$:
$$\mathbb{P}(\text{draft rejects and resamples } x) = P_{\text{reject}} \cdot p'(x) = P_{\text{reject}} \cdot \frac{\max(0, p(x) - q(x))}{P_{\text{reject}}} = \max(0, p(x) - q(x))$$

4. Summing both mutually exclusive events:
$$\mathbb{P}(\text{emitted } x) = \min(q(x), p(x)) + \max(0, p(x) - q(x)) = p(x) \quad \blacksquare$$

The target model's output distribution is strictly preserved down to machine epsilon. The serving engine achieves zero degradation in reasoning capability, perplexity, or factual accuracy.

#### Expected Token Generation Rate per Forward Pass
For speculative lookahead $\gamma$, assuming constant draft acceptance probability $\alpha$:
$$\mathbb{E}[N_{\text{tokens}}] = \sum_{i=1}^{\gamma} \alpha^i + 1 = \frac{1 - \alpha^{\gamma+1}}{1 - \alpha}$$
For $\alpha = 0.70$ and $\gamma = 3$:
$$\mathbb{E}[N_{\text{tokens}}] = \frac{1 - (0.7)^4}{1 - 0.7} = \frac{1 - 0.2401}{0.3} = 2.533\text{ tokens per target forward pass}$$
This yields an immediate **$2.5\times$ acceleration** in decoding throughput.

---

### 2.3 Little's Law & Queueing Bounds for Serving Clusters

By Little's Law, the mean number of concurrent requests in the serving cluster $L$ is:
$$L = \lambda \cdot W$$
Where $\lambda$ is average query arrival rate (requests/sec) and $W$ is average total service duration (seconds).

#### Maximum Concurrent Capacity Formula
Let $M_{\text{HBM}}$ be total GPU memory, $M_{\text{weights}}$ be static weight memory, and $S_{\text{avg}}$ be average sequence token length. The maximum concurrent request capacity $C_{\text{max}}$ before memory exhaustion is:
$$C_{\text{max}} = \left\lfloor \frac{M_{\text{HBM}} - M_{\text{weights}}}{2 \cdot L_{\text{layers}} \cdot H_{\text{kv}} \cdot D_{\text{head}} \cdot S_{\text{avg}} \cdot P_{\text{bytes}}} \right\rfloor$$

For an 8-GPU H100 cluster ($8 \times 80\text{ GB} = 640\text{ GB}$ HBM) serving a 70B FP16 model ($140\text{ GB}$ weights), with $500\text{ GB}$ usable KV-cache:
* Layer count $L = 80$, $H_{\text{kv}} = 8$ (Grouped Query Attention), $D_{\text{head}} = 128$, $P_{\text{bytes}} = 2$.
* Memory per token: $2 \times 80 \times 8 \times 128 \times 2 = 327,680\text{ bytes} \approx 320\text{ KB/token}$.
* For average sequence length $S_{\text{avg}} = 2,048\text{ tokens}$, KV-cache per sequence is:
$$M_{\text{seq}} = 2,048 \times 320\text{ KB} = 655.36\text{ MB}$$
$$C_{\text{max}} = \frac{500 \times 10^3\text{ MB}}{655.36\text{ MB}} \approx 762\text{ concurrent streams}$$

If arrival rate $\lambda$ exceeds $C_{\text{max}} / W$, queues expand infinitely without admission throttling and preemption swapping.

---

## 3. 🗺️ HIGH-FIDELITY ASCII SYSTEM TOPOLOGY & SEQUENCE BLUEPRINTS

### 3.1 Planetary AI Serving & RAG Topology

```
========================================================================================================================
                                PLANETARY AI SERVING & RAG RUNTIME TOPOLOGY
========================================================================================================================

  [ CLIENT APPLICATION ]
        │  ▲
        │  │ HTTP/2 SSE / gRPC Stream
        ▼  │
  ┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │ ASYNCHRONOUS API INGRESS GATEWAY                                                                                 │
  │  ├── Non-Blocking Event Loop (epoll / kqueue / io_uring)                                                        │
  │  ├── BPE / WordPiece Tokenizer Runtime                                                                          │
  │  └── Client Connection Table & Latency Telemetry Tracker (TTFT, TPOT, P99 SLA)                                  │
  └────────────────────────┬─────────────────────────────────────────────────────────────────────────────────────────┘
                           │
                           ▼
  ┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │ HNSW MULTI-LAYER VECTOR RETRIEVAL ENGINE (RAG KNOWLEDGE STORE)                                                   │
  │                                                                                                                  │
  │  Layer 3:  [ Node 12 ] ───────────────────────────────────────────────► [ Node 88 ]                              │
  │                  │                                                            │                                  │
  │  Layer 2:  [ Node 12 ] ────────► [ Node 34 ] ─────────────────────────► [ Node 88 ]                              │
  │                  │                     │                                      │                                  │
  │  Layer 1:  [ Node 12 ] ──► [Node 19]──►[ Node 34 ] ──► [Node 56] ─────► [ Node 88 ]                              │
  │                  │           │             │            │                     │                                  │
  │  Layer 0:  [ Dense Proximity Graph: SIMD Cosine / Euclidean Distance Beam Search (efSearch=32) ]                │
  │                  └──► Injects Grounded Knowledge Facts into Prompt Payload                                       │
  └────────────────────────┬─────────────────────────────────────────────────────────────────────────────────────────┘
                           │
                           ▼
  ┌──────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
  │ CONTINUOUS BATCHING SCHEDULER & ITERATION-LEVEL DISPATCHER                                                       │
  │                                                                                                                  │
  │  Waiting Prefill Queue : [ Seq 104 (chunk 0/4) ] ──► [ Seq 105 (chunk 0/2) ]                                    │
  │  Running Decode Queue  : [ Seq 101 (tok 45) ] ──► [ Seq 102 (tok 88) ] ──► [ Seq 103 (tok 12) ]                │
  │  Swapped Host Queue    : [ Seq 98 (host swapped) ] ──► [ Seq 99 (host swapped) ]                                │
  │                                                                                                                  │
  │  Dynamic Watermark Controller:                                                                                   │
  │   • Utilization > 85%: Trigger victim preemption ──► Swap out to Host DRAM                                       │
  │   • Utilization < 50%: Safe restoration threshold ──► Swap in back to GPU HBM                                    │
  └──────────────────┬───────────────────────────────────────────────────────────┬───────────────────────────────────┘
                     │                                                           │
                     ▼                                                           ▼
  ┌───────────────────────────────────────────────────────┐  ┌───────────────────────────────────────────────────────┐
  │ PAGEDATTENTION VIRTUAL MEMORY MANAGER                 │  │ SPECULATIVE DECODING VERIFICATION ENGINE              │
  │                                                       │  │                                                       │
  │  Logical Table (Seq 101):                             │  │  Draft Model: Propose γ=3 candidate tokens            │
  │   • Block 0 ──► GPU Phys Block #14                    │  │   [ Token A ][ Token B ][ Token C ]                   │
  │   • Block 1 ──► GPU Phys Block #82                    │  │                                                       │
  │   • Block 2 ──► GPU Phys Block #03                    │  │  Target Model: Parallel Forward Scoring               │
  │                                                       │  │   Compute p(A), p(B), p(C) simultaneously             │
  │  GPU Physical HBM Pool (BlockSize = 16 tokens):       │  │                                                       │
  │   [#00][#01][#02][#03][#04] ... [#47] (Free/Alloc)    │  │  Modified Rejection Sampling:                         │
  │                                                       │  │   r ~ U(0,1) < min(1, p(x)/q(x))                      │
  │  Host DRAM Pinned Swap Pool (PCIe Transfer):          │  │   • Accept A, Accept B, Reject C                      │
  │   [#H0][#H1][#H2] ... [#H127]                         │  │   • Resample C from residual p'(x)                    │
  │   (CoW Prefix Caching Reference Counters)             │  │   • Append accepted + bonus token to KV-Cache         │
  └───────────────────────────────────────────────────────┘  └───────────────────────────────────────────────────────┘
========================================================================================================================
```

---

### 3.2 End-to-End Request Lifecycle Sequence Blueprint

```
Client             Gateway              HNSW Index          Scheduler           PagedMemory        Target/Draft Model
  │                   │                     │                   │                    │                     │
  │─── POST Query ───►│                     │                   │                    │                     │
  │                   │─── Search top-k ───►│                   │                    │                     │
  │                   │◄── Facts Context ───│                   │                    │                     │
  │                   │                                         │                    │                     │
  │                   │── Enqueue Augmented Sequence ──────────►│                    │                     │
  │                   │                                         │                    │                     │
  │                   │                         [ TICK: Iteration Loop Starts ]      │                     │
  │                   │                                         │                    │                     │
  │                   │                                         │── Alloc Blocks ───►│                     │
  │                   │                                         │◄── Phys Block IDs ─│                     │
  │                   │                                         │                                          │
  │                   │                                         │── Chunked Prefill Forward Pass ─────────►│
  │                   │                                         │◄── First Token Logits ───────────────────│
  │                   │                                         │                                          │
  │◄── SSE First Tok ─│◄── Streaming Callback ──────────────────│ (TTFT SLA Recorded)                      │
  │                   │                                         │                                          │
  │                   │                                         │── Speculative Draft Propose (γ=3) ──────►│
  │                   │                                         │◄── Candidate Tokens ─────────────────────│
  │                   │                                         │                                          │
  │                   │                                         │── Parallel Target Verification ─────────►│
  │                   │                                         │◄── Logits & Acceptance Results ──────────│
  │                   │                                         │                                          │
  │                   │                                         │── Append Tokens to Logical Table ───────►│
  │◄── SSE Chunks ────│◄── Multi-Token Callback ────────────────│ (TPOT SLA Recorded)                      │
  │                   │                                         │                                          │
  │                   │                                         │ [ High Watermark Hit (>85%) ]            │
  │                   │                                         │── Swap-out Victim ──────────────────────►│
  │                   │                                         │   (GPU blocks evicted to Host DRAM)      │
  │                   │                                         │                                          │
  │                   │                                         │ [ Sequence Emits <EOS> ]                 │
  │                   │                                         │── Free GPU Physical Blocks ─────────────►│
  │                   │                                         │   (Reference counts decremented to 0)    │
  │◄── SSE [DONE] ────│◄── Final Completion Callback ───────────│                                          │
  │                   │                                         │                                          │
```

---

## 4. 💻 COMPLETE PRODUCTION C++20 IMPLEMENTATION

Below is the complete, publication-grade implementation of `day_63_ai_serving_rag_crucible.cpp`. It integrates the asynchronous API gateway, the multi-layer HNSW vector retriever, the continuous batch scheduler, the PagedAttention virtual block manager with host DRAM swapping, and the speculative verification engine into an end-to-end, zero-leak verification harness.

The implementation strictly compiles without warnings under:
```bash
clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_63_ai_serving_rag_crucible.cpp -o day_63_crucible
```

```cpp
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
    double watermark_high{0.80}; // 80% triggers preemption during decode growth
    double watermark_low{0.45};  // 45% safe to swap back in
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
```

---

## 5. ⚠️ COMPREHENSIVE EDGE CASES, FAILURE MODES & HARDENING

Production serving platforms live under continuous operational stress. Below is a rigorous analysis of catastrophic edge cases, their microarchitectural causes, and hardening strategies.

---

### 5.1 Multi-Request Memory Deadlocks (The Circular Block Starvation)

#### The Failure Dynamic
Consider an engine with $0$ free physical GPU blocks. Three active sequences $S_1, S_2, S_3$ are currently in the `RUNNING_DECODE` queue. Each sequence generates a token that crosses a block boundary, requiring $1$ additional physical block to store its new KV activations.
* $S_1$ attempts `allocate_gpu_block()` $\to$ returns `INVALID_BLOCK` $\to$ stalls.
* $S_2$ attempts `allocate_gpu_block()` $\to$ returns `INVALID_BLOCK` $\to$ stalls.
* $S_3$ attempts `allocate_gpu_block()` $\to$ returns `INVALID_BLOCK` $\to$ stalls.
If the scheduler does not preempt, all three sequences remain frozen in memory, holding onto their existing blocks indefinitely while waiting for memory that can never be freed. The engine has entered a **Circular Resource Deadlock**.

#### Hardening Protocol
1. **Emergency Headroom Reservation:** Maintain an invariant where the allocator reserves $k_{\text{emergency}} \ge 2$ physical blocks that cannot be consumed by routine decode steps.
2. **Victim Selection Policy:** The moment `allocator_->gpu_utilization() > watermark_high`, immediately select the sequence with the lowest decode progress (or lowest priority) and execute `swap_out` to Host DRAM. This instantly frees $10+$ physical blocks, breaking the deadlock and allowing remaining sequences to progress to `<EOS>` completion.

---

### 5.2 RAG Vector Index Retrieval Failures Under High QPS

#### The Failure Dynamic
Under heavy concurrent ingestion (e.g., streaming document updates into an enterprise knowledge base), multiple worker threads attempt to insert vectors into the HNSW skip-graph simultaneously while query threads traverse it.
* A thread updating the adjacency list of node $A$ at layer 1 reallocates the neighbor vector buffer.
* A concurrent reader thread dereferences a stale pointer or observes a partially updated graph edge.
* The search query either crashes with an invalid memory access (`SIGSEGV`) or falls through an incomplete edge list, resulting in an immediate **Recall Collapse** from $98\%$ down to $10\%$.

#### Hardening Protocol
1. **Fine-Grained Reader-Writer Latches:** Protect graph nodes with `std::shared_mutex`. Readers acquire shared read locks (`std::shared_lock`) during layer traversal, while neighbor rewiring acquires exclusive locks (`std::unique_lock`).
2. **Double-Buffered Staging Indexes:** For write-heavy streaming workloads, isolate incoming writes into an immutable in-memory staging index (e.g., flat brute-force buffer with AVX-512 SIMD search). Periodically merge staging blocks into the primary HNSW graph in an off-line background compaction thread.

---

### 5.3 Draft Model Divergence & Speculative Decoding Collapse

#### The Failure Dynamic
Speculative decoding relies on high agreement between the small draft model and the large target model ($\alpha \ge 0.65$).
If incoming traffic shifts to out-of-domain prompts (e.g., esoteric compiler assembly code, non-English legal documents, or adversarial adversarial prompt injections), the draft model’s predictions may diverge severely from the target model ($q(x) \ll p(x)$), causing the acceptance rate to collapse to $\alpha < 0.20$.
* When $\alpha < 0.20$, the target model rejects almost every draft token at index $0$.
* The system incurs the full latency of the draft model forward passes plus the target model verification pass, yet generates only $1$ token per cycle.
* **Negative Speedup:** Aggregate serving throughput drops by $30\%–45\%$ compared to standard non-speculative serving!

#### Hardening Protocol
1. **Dynamic Adaptive Gamma Tuning:** The scheduler computes an Exponentially Weighted Moving Average (EWMA) of the acceptance rate $\alpha$ per request or per domain:
$$\alpha_{\text{EWMA}} = \beta \cdot \alpha_{\text{EWMA}} + (1 - \beta) \cdot \alpha_{\text{batch}}$$
2. **Speculative Fallback Circuit Breaker:** If $\alpha_{\text{EWMA}}$ falls below threshold $\tau_{\text{spec}} = 0.35$, dynamically scale speculative lookahead $\gamma \to 0$. The sequence immediately reverts to standard autoregressive decoding, eliminating draft model overhead until domain affinity recovers.

---

### 5.4 Autoregressive Degeneration & Infinite Generation Loops Without `<EOS>`

#### The Failure Dynamic
Models can enter pathological periodic attractor states (e.g., repeating the same 4-token sequence infinitely: `"and the and the and the..."`). If the client request did not provide an explicit `max_tokens` ceiling, or if the client disconnected without terminating the HTTP session, the sequence consumes GPU memory blocks indefinitely, eventually starving all other concurrent users.

#### Hardening Protocol
1. **Strict Kernel Max Token Enforcement:** Enforce an immutable platform-level hard ceiling:
$$\text{max\_tokens} = \min(\text{client\_requested\_max}, \text{HARD\_PLATFORM\_CEILING})$$
2. **Repetition Penalty Kernel:** Track the frequency of recently generated tokens in the sequence’s decode state and dynamically subtract a repetition penalty logit $\theta \cdot \text{count}(t)$ from unnormalized logits prior to sampling.
3. **TCP Half-Close & RST Socket Watchdogs:** Register asynchronous socket poll hooks in the API Gateway. The moment an active client connection triggers `EPOLLRDHUP` or `POLLERR`, signal the scheduler to abort the sequence immediately and deallocate its physical memory blocks.

---

## 6. 👥 SENIOR (L5) VS STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS RUBRIC

```
┌──────────────────────────┬──────────────────────────────────────────────┬──────────────────────────────────────────────┐
│ ENGINEERING DIMENSION    │ SENIOR ENGINEER (L5) EXPECTATIONS            │ STAFF / PRINCIPAL (L6/L7+) EXPECTATIONS      │
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 1. LLM Serving           │ • Deploys open-source serving runtimes       │ • Architects custom continuous batching      │
│    Architecture &        │   (vLLM, TGI) using default configs.         │   schedulers with dynamic chunked prefill;   │
│    Scheduling            │ • Understands prefill vs decode separation   │   proves Little's Law capacity limits;       │
│                          │   at a conceptual level.                     │   eliminates head-of-line prefill stalls.    │
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 2. KV-Cache & Virtual    │ • Explains PagedAttention as "paging for GPU"│ • Formulates exact physical block allocation │
│    Memory Allocators     │ • Knows contiguous memory wastes HBM.        │   mechanics; designs Copy-on-Write prefix    │
│                          │ • Relies on framework defaults for blocks.   │   caching; proves zero external fragmentation│
│                          │                                              │   and derives upper bounds on tail waste.    │
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 3. RAG Retrieval &       │ • Integrates managed vector databases        │ • Builds zero-allocation HNSW skip-graphs;   │
│    Vector Indexes        │   (Pinecone, Milvus) over standard APIs.     │   tunes $M$, $efConstruction$, and $efSearch$│
│                          │ • Treats vector search as an external black  │   via mathematical recall-vs-QPS curves;     │
│                          │   box service.                               │   optimizes SIMD vector distance kernels.    │
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 4. Speculative Decoding  │ • Explains speculative decoding as using a   │ • Implements modified rejection sampling;    │
│    & Acceleration        │   smaller model to generate tokens faster.   │   proves exact output distribution identity; │
│                          │ • May not understand rejection sampling math │   designs EWMA circuit breakers to mitigate  │
│                          │   or conditions causing negative speedup.    │   negative speedup under draft divergence.   │
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 5. Memory Pressure &     │ • Restarts serving pods on CUDA OOM errors.  │ • Implements dual-watermark preemption with  │
│    Preemption Swapping   │ • Mitigates memory spikes by setting fixed   │   host DRAM swapping; designs anti-thrashing │
│                          │   static concurrency limits.                 │   hysteresis invariants; guarantees 99.999%  │
│                          │                                              │   availability under arbitrary traffic surges│
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 6. Hardware Sympathy &   │ • Knows GPUs have High-Bandwidth Memory.     │ • Possesses deep mechanical sympathy with    │
│    Roofline Physics      │ • Quotes raw GPU TFLOPS and memory sizes.    │   SRAM register files vs HBM3e vs PCIe Gen 5;│
│                          │                                              │   calculates Roofline hardware ridge points  │
│                          │                                              │   ($I_{\text{ridge}}$); profiles MBU and MFU.│
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 7. SLA Telemetry &       │ • Tracks average cluster latency and request │ • Formalizes SLI/SLO accounting for TTFT,    │
│    Observability         │   success rates over Prometheus.             │   TPOT, and speculative acceptance rates;    │
│                          │ • Confuses averages with high-percentile P99.│   instruments high-percentile latency tails  │
│                          │                                              │   via HDR Histograms with microsecond trace. │
├──────────────────────────┼──────────────────────────────────────────────┼──────────────────────────────────────────────┤
│ 8. Production Incident   │ • Follows runbooks to restart crashed nodes. │ • Leads post-mortems; pinpoints microsecond  │
│    Triage & Root Cause   │ • Treats GPU memory crashes as unavoidable   │   NCCL barrier stragglers, PCIe link errors, │
│                          │   hardware anomalies.                        │   and reference counter memory leaks in code.│
└──────────────────────────┴──────────────────────────────────────────────┴──────────────────────────────────────────────┘
```

---

## 7. 🧪 GUIDED HANDS-ON ENGINEERING CRUCIBLE & DIAGNOSTIC EXERCISES

Execute these hands-on diagnostic drills using the compiled binary `day_63_crucible` to master production AI infrastructure troubleshooting.

---

### Exercise 1: Measuring TTFT vs TPOT Distributions Under Concurrency

#### Operational Goal
Quantify the divergence between Time to First Token (TTFT) and Time Per Output Token (TPOT) across varying concurrency levels to identify whether your cluster is compute-starved or memory-starved.

#### Execution Protocol
1. Compile and run the crucible binary:
```bash
clang++ -std=c++20 -O3 -pthread -Wall -Wextra day_63_ai_serving_rag_crucible.cpp -o day_63_crucible
./day_63_crucible
```
2. Inspect the telemetry output:
```text
TTFT (Time To First Token)    : P50=393.54 ms | P95=656.93 ms | P99=704.85 ms
TPOT (Time Per Output Token)  : P50=2.62 ms   | P95=6.16 ms   | P99=6.78 ms
```
3. **Diagnostic Analysis:**
   * Why is TTFT roughly $100\times$ higher than TPOT?
   * *Root Cause:* TTFT encapsulates the compute-dense chunked prefill pass over the entire prompt ($260+$ tokens) plus the initial HNSW vector retrieval. TPOT represents the memory-bandwidth bound single speculative iteration.
   * If P99 TTFT increases super-linearly while TPOT remains constant, your system is suffering from **Prefill Queue Head-of-Line Blocking**. Decrease `max_chunked_prefill_tokens` from 512 to 256 to allow decode iterations to interleave more frequently.

---

### Exercise 2: Validating Live Preemption Swapping Under HBM Starvation

#### Operational Goal
Induce artificial GPU HBM memory exhaustion to verify that the scheduler triggers victim preemption and host DRAM swapping without dropping active client connections or corrupting KV-cache states.

#### Verification Trace
Look at the crucible telemetry counters:
```text
HBM Preemption Events Triggered: 44
Host DRAM Swaps Executed       : 74
GPU Block Pool Leak Check     : 48 / 48 free blocks (PASS ✓)
Host Block Pool Leak Check    : 128 / 128 free blocks (PASS ✓)
```
1. **Invariant Audit:**
   * Were any requests dropped or aborted? No: `Total Requests Completed : 24 / 24`.
   * Were any physical blocks leaked in GPU HBM? No: exact equality `free_gpu == total_gpu`.
   * Were any physical blocks leaked in Host DRAM? No: exact equality `free_host == total_host`.
2. **Failure Injection Drill:**
   * Temporarily edit `day_63_ai_serving_rag_crucible.cpp` and comment out the anti-thrashing check in `attempt_swap_in()`:
   ```cpp
   // if (post_util >= config_.watermark_high) break;
   ```
   * Recompile and run. Observe the immediate explosion of CPU utilization and benchmark wall-clock inflation as the engine enters catastrophic **Preemption Thrashing / Swapping Ping-Pong**! Restore the invariant to observe immediate system stabilization.

---

### Exercise 3: Auditing Speculative Acceptance Rates & Efficiency

#### Operational Goal
Verify that the speculative decoding verifier maintains an acceptance rate sufficient to generate positive throughput speedup.

#### Metric Inspection
```text
Speculative Draft Tokens      : 1650 tokens
Speculative Accepted Tokens   : 1045 tokens
Speculative Acceptance Rate   : 63.33 %
```
1. **Speedup Verification:**
   * Acceptance rate $\alpha = 0.6333$.
   * Theoretical expected tokens per forward pass:
   $$\mathbb{E}[N] = \frac{1 - (0.6333)^4}{1 - 0.6333} = \frac{1 - 0.1609}{0.3667} \approx 2.29\text{ tokens/step}$$
   * The serving cluster generated $1,440$ output tokens in $929\text{ ms}$, achieving an aggregate generation rate of $1,549.78\text{ tokens/sec}$ on a single virtualized scheduler thread!

---

## 8. 🎙️ SPOKEN INTERVIEW SCRIPT DRILLS

Master these verbatim technical explanations for Staff/Principal (L6/L7+) AI Infrastructure Architecture interviews:

---

### Drill 1: The End-to-End AI Serving Engine Architecture (45-Minute System Design Opening Pitch)
> **Interviewer:** *"Can you walk me through the high-level architecture of a high-throughput, low-latency LLM serving engine with RAG grounding?"*
>
> **Candidate (Staff Engineer):** *"At the planetary scale, an LLM serving engine is fundamentally an operating system managing high-bandwidth accelerator silicon and virtualized memory. 
> 
> Our ingress gateway terminates client HTTP/2 SSE connections asynchronously. When a request arrives, we extract an embedding and query our on-chip HNSW skip-graph to retrieve grounded semantic context in under 8 milliseconds, synthesizing an augmented prompt.
> 
> The prompt enters our Continuous Batching Scheduler. Rather than batching statically at request boundaries, our scheduler operates at microsecond iteration boundaries. We segregate execution into compute-bound chunked prefills—capped at 256 or 512 tokens to eliminate head-of-line blocking—and memory-bandwidth bound autoregressive decodes.
> 
> To manage memory, we deploy PagedAttention, virtualizing GPU High-Bandwidth Memory into 16-token physical blocks via logical block tables. This eliminates external fragmentation entirely and enables Copy-on-Write prefix caching for shared prompts.
> 
> To break the memory bandwidth bottleneck of decoding, we run a Speculative Decoding engine: an ultra-fast draft model proposes 3 to 5 candidate tokens, and the 70B target model verifies them in parallel in a single compute-dense GEMM pass. We use modified rejection sampling to guarantee that the output distribution is mathematically identical to the target model.
> 
> Finally, under sudden traffic spikes, our dual-watermark controller preempts victim decode sequences by swapping their physical blocks across PCIe into pinned host DRAM with strict anti-thrashing hysteresis, guaranteeing zero OOM panics and zero dropped requests."*

---

### Drill 2: Defending PagedAttention vs Contiguous Allocation Under Production Memory Pressure
> **Interviewer:** *"Why not just pre-allocate contiguous KV-cache memory based on the user's requested `max_tokens`? Memory allocators are much simpler that way."*
>
> **Candidate (Staff Engineer):** *"Contiguous allocation is catastrophic for LLM inference economics. In production, users specify an upper bound—say, 4,096 tokens—but the average output length is only 200 to 400 tokens. Contiguous allocation forces us to reserve 4,096 tokens worth of HBM per request from the very first token.
> 
> This creates two massive sources of waste: first, internal fragmentation of 60% to 80% because the reserved memory is never touched; second, severe external memory fragmentation because variable-length allocations fragment HBM address space. As a result, an 80 GB GPU can support an active batch size of only 4 to 8 sequences before OOMing.
> 
> PagedAttention solves this by virtualizing HBM into non-contiguous 16-token physical blocks, exactly mirroring OS virtual memory paging. We allocate blocks dynamically only as tokens are generated. External fragmentation drops to zero, and internal fragmentation is strictly bounded to the tail block—under 16 tokens per sequence. This allows us to pack 3x to 5x higher batch sizes onto the identical hardware, directly amortizing memory bus transfers and multiplying cluster throughput."*

---

### Drill 3: Speculative Decoding: Mathematical Correctness & Mitigation of Divergence
> **Interviewer:** *"If you use a smaller, less capable draft model to speculate tokens, doesn't that degrade the reasoning quality and perplexity of the final output?"*
>
> **Candidate (Staff Engineer):** *"Counterintuitively, no. Speculative decoding guarantees exact mathematical distribution preservation down to machine precision.
> 
> We evaluate candidate tokens using modified rejection sampling. For each drafted token $x$, we accept it with probability $\min(1, p(x)/q(x))$, where $p$ is the target model distribution and $q$ is the draft distribution. If a token is rejected, we do not fall back to the draft model; instead, we resample a replacement token directly from the normalized positive residual distribution, $\max(0, p(x) - q(x))$.
> 
> Mathematically, the sum of the acceptance probability and the resampled rejection probability evaluates identically to $p(x)$ for all tokens in the vocabulary. The final output is mathematically indistinguishable from having run the large target model autoregressively token-by-token.
> 
> The only risk is performance degradation: if the draft model diverges on out-of-domain prompts, the acceptance rate drops below 20%, and the overhead of running both models creates negative speedup. We mitigate this with an EWMA acceptance rate monitor that dynamically throttles the speculative lookahead $\gamma$ to zero when acceptance falls below 35%."*

---

### Drill 4: Resolving an Active Production Incident: The Cascading HBM OOM Outage
> **Interviewer:** *"Your 64-GPU serving cluster suddenly experiences cascading OOM crashes across all nodes during a marketing campaign traffic surge. How do you triage and permanently resolve it?"*
>
> **Candidate (Staff Engineer):** *"First, for immediate containment, I inspect the API gateway ingress queue and enable adaptive shedding: reject non-critical incoming queries with HTTP 429 and retry-after headers, and enforce a strict platform ceiling on `max_tokens` to stop the bleeding.
> 
> Second, I triage the crash logs. An OOM cascade under traffic surges is invariably caused by either contiguous pre-allocation exhaustion or unthrottled chunked prefill bursts. When thousands of users submit long prompts simultaneously, the prefill GEMM operations allocate millions of KV-cache tokens faster than existing decode sequences can retire.
> 
> Third, for root cause remediation:
> 1. I verify that our continuous batch scheduler enforces dynamic chunked prefill, capping total prefill tokens per iteration to 512 so memory growth is linear and predictable.
> 2. I audit the PagedAttention memory allocator’s watermark thresholds. We configure a high watermark at 85% HBM utilization: the instant this is breached, the scheduler ceases admitting new prefills and initiates victim preemption, evicting the lowest-progress decode sequences across PCIe DMA into pinned Host DRAM.
> 3. I ensure anti-thrashing hysteresis is enabled so swapped sequences are only restored when aggregate memory will remain strictly below 85% post-restoration. This permanently prevents OOM crashes while maintaining zero dropped requests."*

---

## 9. 📋 DAILY MASTERY KNOWLEDGE VERIFICATION MATRIX & INVARIANT CHECKLIST

Use this 10-point audit rubric to verify total engineering mastery of the Day 63 Grand Capstone Crucible:

```
┌────┬─────────────────────────────────────────────────┬──────────────────────────────────────────────────────────────┬────────┐
│ #  │ ARCHITECTURAL INVARIANT / MASTERY CHECKPOINT    │ VERIFICATION CRITERIA & AUDIT METHOD                         │ STATUS │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 1  │ Roofline Ridge Point Derivation                 │ Correctly calculates $I_{\text{ridge}} = \text{FLOPs/BW}$;    │ [PASS] │
│    │                                                 │ proves why decode phase is memory-bandwidth bound.           │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 2  │ PagedAttention Fragmentation Elimination        │ Proves 0% external fragmentation and $\le (\text{BlockSize}-1)$│ [PASS] │
│    │                                                 │ internal tail fragmentation per sequence.                    │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 3  │ Copy-on-Write Reference Counting Safety         │ Validates atomic retain/free lifecycle; verifies zero leaked │ [PASS] │
│    │                                                 │ physical blocks under sequence cancellation.                 │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 4  │ Continuous Batching Iteration Segregation       │ Interleaves compute-bound chunked prefill with bandwidth-    │ [PASS] │
│    │                                                 │ bound decode steps at microsecond forward pass boundaries.   │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 5  │ Speculative Distribution Identity Proof         │ Mathematically proves $\mathbb{P}(\text{emitted } x) = p(x)$ │ [PASS] │
│    │                                                 │ under modified rejection sampling residual distribution.     │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 6  │ Speculative Speedup Thresholds                  │ Quantifies $\mathbb{E}[N]$ as a function of acceptance $\alpha$;│ [PASS] │
│    │                                                 │ implements EWMA circuit breaker against negative speedup.    │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 7  │ HNSW Multi-Layer Traversal Invariant            │ Validates $O(\log N)$ logarithmic descent down to layer 0    │ [PASS] │
│    │                                                 │ followed by multi-candidate beam search (efSearch).          │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 8  │ Dual-Watermark Preemption & Swapping            │ Enforces preemption victim selection at 80% watermark;       │ [PASS] │
│    │                                                 │ swaps blocks to pinned host DRAM via PCIe DMA channels.      │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 9  │ Preemption Thrashing Hysteresis Invariant       │ Restricts swap-in restoration to states where post-swap      │ [PASS] │
│    │                                                 │ utilization strictly remains below the high watermark.       │        │
├────┼─────────────────────────────────────────────────┼──────────────────────────────────────────────────────────────┼────────┤
│ 10 │ Zero-Leak Verification Harness Execution        │ Compiles standalone C++20 lab with `-Wall -Wextra`; executes │ [PASS] │
│    │                                                 │ 24 concurrent RAG clients; confirms 100% free blocks returned│        │
└────┴─────────────────────────────────────────────────┴──────────────────────────────────────────────────────────────┴────────┘
```

---

> **Navigation:** [⬅️ Previous: Day 62: Streaming Feature Stores, Chandy-Lamport & Lakehouse Engines](day-062-streaming-feature-stores-chandy-lamport-lakehouse.md) | [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Pillar 10 Roadmap](ai-ml-infrastructure-roadmap.md) | [Next: Pillar 11: Cloud-Native & Kubernetes ➡️](../pillar-11-cloud-native-and-kubernetes/cloud-native-kubernetes-roadmap.md)
