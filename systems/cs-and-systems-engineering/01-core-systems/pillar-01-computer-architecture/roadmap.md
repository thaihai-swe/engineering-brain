---
status: learning
tags: [systems, cs-and-systems-engineering, core-systems]
updated: 2026-12
---

# 🏛️ PILLAR 1: COMPUTER ARCHITECTURE & HARDWARE SYMPATHY
## *Granular 7-Day Mastery Roadmap, Daily Production Labs & Hardware Profiling Crucible*

> **Navigation:** [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](master-specification.md) | [Next: Pillar 2: Operating Systems ➡️](../pillar-02-operating-systems/roadmap.md)

---

```
========================================================================================================================
                               PILLAR 1: 7-DAY HARDWARE SYMPATHY CURRICULUM ARCHITECTURE
========================================================================================================================

  [ DAY 1: CPU PIPELINE ]      Superscalar Dispatch ──► Branch Prediction (TAGE) ──► Branchless cmov
                                      │
  [ DAY 2: MEMORY HIERARCHY ]  Registers (0.5ns) ──► L1/L2/L3 (1-12ns) ──► DRAM (60ns) ──► AMAT Derivation
                                      │
  [ DAY 3: 64B CACHE LINES ]   Spatial / Temporal Locality ──► Stride Traversal ──► Cache Thrashing
                                      │
  [ DAY 4: FALSE SHARING ]     Multicore Cache Line Invalidation Storms ──► Struct Padding & 64B Alignment
                                      │
  [ DAY 5: CACHE COHERENCE ]   MESI & MOESI 5-State Protocols ──► Bus Snooping ──► Store Buffers & Invalidation Queues
                                      │
  [ DAY 6: MEMORY MODELS ]     x86 TSO vs ARM Weak Ordering ──► Memory Barriers & Acquire-Release Semantics
                                      │
  [ DAY 7: SIMD & CAPSTONE ]   AVX2 / AVX-512 Vectorization ──► Branchless SIMD Binary Search Engine Crucible
========================================================================================================================
```

---

## 🧭 CURRICULUM OVERVIEW & PEDAGOGICAL STANDARD

Software does not execute on an abstract Turing machine; it executes on physical silicon governed by electrodynamics, pipeline latency, cache coherence, and memory ordering.

Every day in this 7-day curriculum adheres to our publication-grade standard:
1. **Theoretical Deep-Dive & Mathematical Invariants:** Concrete formulas (AMAT, Little's Law, Speedup, Pipeline Flush Penalties).
2. **5W1H Systems Dimension:** What, Who, When, Where, Why, and How.
3. **Silicon Architecture Diagrams:** ASCII visual topologies of CPU pipelines, cache lines, and bus states.
4. **Hands-On Production Lab:** Zero-allocation, production code in modern C++20, C99, or C# .NET 9.
5. **Hardware Profiling Protocol:** Measuring hardware counters using Linux `perf stat` (`branch-misses`, `L1-dcache-load-misses`, `LLC-load-misses`, `instructions-per-cycle`).
6. **Senior / Principal Spoken Interview Drill:** Verbatim 20–30s verbal responses with trade-off defense.

---

## 📅 DAY-BY-DAY CURRICULUM & PRODUCTION LAB SYLLABUS

### 📍 [DAY 1: CPU Execution Pipeline, Superscalar Dispatch & Branch Prediction](day-001-cpu-execution-pipeline-superscalar-dispatch-and-branch-prediction.md)
* **Pedagogical Objective:** Master instruction-level parallelism (ILP), superscalar pipelining (Fetch, Decode, Rename, Dispatch, Execute, Writeback, Commit), branch prediction algorithms, and pipeline flush mechanics.
* **5W1H Taxonomy Focus:**
  * *What:* Speculative execution and Two-Level Adaptive / TAGE branch predictors.
  * *Why:* Mispredicted branches trigger pipeline flushes costing 15–20 cycles of wasted execution.
  * *How:* Replacing unpredictable branches with branchless conditional selection (`cmov` in x86-64, bitwise arithmetic).
* **Silicon Architecture Blueprint:**
  ```
  [ Fetch ] ──► [ Decode ] ──► [ Rename ] ──► [ Dispatch (ROB) ] ──► [ Execution Units (ALU / FPU) ] ──► [ Retire ]
                      │                                                        ▲
                      ▼                                                        │
           [ Branch Predictor (TAGE) ] ──► Prediction Correct? ──► YES ────────┘
                                                               ──► NO  ──► [ PIPELINE FLUSH (15-20 cycles) ]
  ```
* **Daily Production Lab:**
  - **Filename:** `day_01_branchless_prediction.cpp`
  - **Task:** Implement three algorithms sorting and filtering a random $10^7$-element array:
    1. Branchy `if (val > threshold)` loop.
    2. Branchless bitwise arithmetic: `sum += val & -(val > threshold)`.
    3. Branchless conditional move `__builtin_unpredictable()` / `cmov`.
* **Hardware Profiling Drill:**
  - Execute under Linux `perf`:
    `perf stat -e instructions,cycles,branches,branch-misses ./day_01_branchless`
  - Target: Demonstrate $>95\%$ branch misprediction drop and $>2.5	imes$ speedup on un-sorted data.
* **Senior Spoken Drill (20–30s):**
  > *"Modern superscalar CPUs execute out-of-order instructions speculatively using history-based branch predictors like TAGE. When a branch is unpredictable—such as filtering unsorted data—mispredictions stall the pipeline and incur a 15–20 cycle flush penalty. By refactoring hot paths into branchless conditional moves (`cmov`) or bitwise masks, we eliminate pipeline stalls, achieving deterministic throughput independent of data distribution."*

---

### 📍 [DAY 2: Memory Hierarchy, Latency Numbers & AMAT Formula](day-002-memory-hierarchy-cache-latency-numbers-and-amat-formula.md)
* **Pedagogical Objective:** Internalize the physics of memory access latencies from registers to DRAM, calculate Average Memory Access Time (AMAT), and design software that maximizes cache hit ratios.
* **5W1H Taxonomy Focus:**
  * *What:* The multi-tiered memory pyramid (Registers, L1i/L1d, L2, L3 LLC, DRAM, NVMe SSD).
  * *Why:* DRAM access ($\sim 60	ext{ ns}$) is $>100	imes$ slower than L1 cache ($\sim 1	ext{ ns}$); a single cache miss destroys algorithmic gains.
  * *How:* Designing data-oriented structures (SoA vs AoS) that pack hot data into L1/L2 cache lines.
* **Silicon Architecture Blueprint:**
  ```
  +---------------------------------------------------------------------------------+
  | LEVEL         | CAPACITY       | LATENCY     | PHYSICAL LOCATION                |
  +---------------+----------------+-------------+----------------------------------+
  | CPU Registers | ~1 KB (64 regs)| 0.5 ns (1 c)| Inside CPU Execution Core        |
  | L1d Cache     | 32 - 48 KB     | 1.0 ns (4 c)| Dedicated per Core               |
  | L2 Cache      | 512 KB - 1 MB  | 3.5 ns (14c)| Dedicated per Core               |
  | L3 Cache (LLC)| 16 - 64 MB     | 12 ns (45 c)| Shared across all Cores on Chip  |
  | Main Memory   | 16 - 256 GB    | 60 ns (200c)| Off-Chip DRAM Modules (via IMC)  |
  +---------------------------------------------------------------------------------+
  ```
* **Mathematical Invariant:**
  $$	ext{AMAT} = T_{L1} + M_{L1} 	imes (T_{L2} + M_{L2} 	imes (T_{L3} + M_{L3} 	imes T_{DRAM}))$$
* **Daily Production Lab:**
  - **Filename:** `day_02_cache_latency_probe.cpp`
  - **Task:** Construct a pointer-chasing linked-ring benchmark with array sizes spanning 16 KB, 64 KB, 512 KB, 4 MB, 16 MB, and 64 MB. Use `_mm_clflush` to measure cold vs warm cache times.
* **Hardware Profiling Drill:**
  - Plot latency plateaus using `RDTSC` cycle timing.
  - Verify discrete latency jumps corresponding to L1 $	o$ L2 $	o$ L3 $	o$ DRAM boundaries.
* **Senior Spoken Drill (20–30s):**
  > *"Every systems architect must know hardware latency numbers cold: L1 cache is ~1 nanosecond, L2 is ~3 nanoseconds, L3 is ~12 nanoseconds, and main memory DRAM is ~60 nanoseconds—two orders of magnitude slower. An $O(N)$ pointer-chasing structure that causes continuous L3 misses will execute slower than an $O(N \log N)$ cache-conscious contiguous array. High-performance architecture is about minimizing AMAT through mechanical sympathy with the cache hierarchy."*

---

### 📍 [DAY 3: 64-Byte Cache Lines, Spatial/Temporal Locality & Stride Traversal](day-003-64-byte-cache-lines-spatial-temporal-locality-and-stride-traversal.md)
* **Pedagogical Objective:** Understand cache line packaging (64-byte chunks), spatial vs temporal locality, hardware stream prefetchers, and the performance cliff of strided access.
* **5W1H Taxonomy Focus:**
  * *What:* 64-byte aligned memory transfers between L1/L2 caches and DRAM.
  * *Why:* Loading 1 byte loads 64 bytes; non-sequential memory strides waste 87.5% to 98% of fetched memory bandwidth.
  * *How:* Arranging multidimensional arrays in contiguous memory (Row-Major order in C/C++/C#) and tuning loop tiling.
* **Silicon Architecture Blueprint:**
  ```
  Cache Line Address [63:6] (Tag + Set Index)                  Cache Line Offset [5:0] (0 to 63 bytes)
  ┌──────────────────────────────────────────────────────────┬────────────────────────────────────────┐
  │                   58 Bits Physical Address               │           6 Bits Byte Offset           │
  └──────────────────────────────────────────────────────────┴────────────────────────────────────────┘
  |<───────────────────────────────────── 64 Bytes ──────────────────────────────────────────────────>|
  |  Byte 0  |  Byte 1  |  Byte 2  |  Byte 3  |   ...   | Byte 60 | Byte 61 | Byte 62 | Byte 63 |
  ```
* **Daily Production Lab:**
  - **Filename:** `day_03_stride_matrix_traversal.cpp`
  - **Task:** Benchmark 2D matrix multiplication ($4096 	imes 4096$ doubles):
    1. Row-major traversal (stride $S=1$).
    2. Column-major traversal (stride $S=4096$).
    3. Blocked / Tiled cache-oblivious matrix traversal ($64 	imes 64$ sub-blocks).
* **Hardware Profiling Drill:**
  - `perf stat -e L1-dcache-loads,L1-dcache-load-misses,LLC-load-misses ./day_03_stride`
  - Target: Demonstrate $8	imes–12	imes$ throughput speedup of tiled traversal over column-major traversal.
* **Senior Spoken Drill (20–30s):**
  > *"CPUs never load solitary primitives; they transfer atomic 64-byte cache lines. Sequential access enjoys an 87.5% hit rate for 8-byte integers and triggers hardware stream prefetchers. Traversing a matrix column-by-column causes each access to hit a new cache line, thrashing the L1 cache and exhausting memory bus bandwidth. Structuring data with spatial locality and blocked loop tiling turns memory-bound algorithms into compute-bound throughput."*

---

### 📍 [DAY 4: False Sharing Across Cores & Invalidation Storms](day-004-false-sharing-across-cores-and-cache-line-invalidation-storms.md)
* **Pedagogical Objective:** Diagnose and eliminate multi-threaded cache line contention (False Sharing), master hardware cache line padding, and utilize memory alignment attributes.
* **5W1H Taxonomy Focus:**
  * *What:* Two or more cores modifying distinct variables that map to the same 64-byte cache line.
  * *Why:* Cache coherence protocols invalidate the line across all cores, turning multi-threaded parallel execution into serialized bus arbitration.
  * *How:* Applying 64-byte padding (`alignas(64)` in C++, `[StructLayout(LayoutKind.Explicit)]` in C#).
* **Silicon Architecture Blueprint:**
  ```
                         64-BYTE CACHE LINE (Shared in Silicon)
  ┌────────────────────────────────────────┬────────────────────────────────────────┐
  │       Core 0 Variable (Counter A)      │       Core 1 Variable (Counter B)      │
  │               8 Bytes                  │               8 Bytes                  │
  └───────────────────▲────────────────────┴───────────────────▲────────────────────┘
                      │                                        │
           Core 0 writes to Counter A               Core 1 writes to Counter B
                      │                                        │
                      ▼                                        ▼
      [ INVALIDATES Core 1's L1 Line ]         [ INVALIDATES Core 0's L1 Line ]
      ===========================================================================
                       CONTINUOUS CACHE LINE PING-PONG STORM
  ```
* **Daily Production Lab:**
  - **Filename:** `day_04_false_sharing_bench.cpp`
  - **Task:** Implement a multi-threaded parallel accumulator with $N=8$ threads:
    1. Unpadded array `uint64_t counts[8]`.
    2. Padded array `struct alignas(64) PaddedCount { uint64_t count; byte pad[56]; }; PaddedCount counts[8];`.
* **Hardware Profiling Drill:**
  - Measure execution time scaling from 1 to 16 threads.
  - Profile `L1-dcache-load-misses` and bus cycles. Padded version must demonstrate linear speedup ($\sim 8	imes$ on 8 cores) vs sub-linear or negative speedup of unpadded version.
* **Senior Spoken Drill (20–30s):**
  > *"False sharing occurs when independent threads mutate distinct variables residing on the same 64-byte cache line. Even though there is no logical data race, the hardware coherence protocol forces the cache line to bounce between core caches, triggering invalidation storms and degrading throughput by up to 90%. We eliminate false sharing by enforcing 64-byte alignment and explicit padding, ensuring each thread's write target sits in a dedicated cache line."*

---

### 📍 [DAY 5: Cache Coherence Protocols: Complete MESI and MOESI 5-State Machines](day-005-cache-coherence-protocols-mesi-and-moesi-state-machines.md)
* **Pedagogical Objective:** Master the state transitions, bus snooping messages, and hardware coordination primitives that guarantee linearizable multi-core memory.
* **5W1H Taxonomy Focus:**
  * *What:* MESI (Modified, Exclusive, Shared, Invalid) and MOESI (Owner state) state machines.
  * *Why:* Hardware must ensure that writes by one core are immediately visible to reads by other cores without software locks.
  * *How:* Bus snooping on broadcast interconnects; Store Buffers with Store Forwarding and Invalidation Queues.
* **State Machine Invariant Matrix:**
  ```
  +------------------+------------------+-------------------+--------------------+-------------------+
  | STATE            | LOCAL READ HIT?  | LOCAL WRITE HIT?  | OTHER CORES HAVE?  | DRAM IS SYNCED?   |
  +------------------+------------------+-------------------+--------------------+-------------------+
  | Modified (M)     | YES              | YES (Silent)      | NO (Exclusive)     | NO (Dirty)        |
  | Owner (O - MOESI)| YES              | NO (Must upgrade) | YES (Shared read)  | NO (Dirty-Shared) |
  | Exclusive (E)    | YES              | YES (Silent -> M) | NO (Exclusive)     | YES (Clean)       |
  | Shared (S)       | YES              | NO (BusUpgr req.) | YES (Shared read)  | YES (Clean)       |
  | Invalid (I)      | NO (BusRd req.)  | NO (BusRdX req.)  | UNKNOWN            | UNKNOWN           |
  +------------------+------------------+-------------------+--------------------+-------------------+
  ```
* **Daily Production Lab:**
  - **Filename:** `day_05_mesi_simulator.cpp`
  - **Task:** Build a 4-core discrete-event MESI coherence simulator in C++ or C# with core bus snoop handlers (`PrRd`, `PrWr`, `BusRd`, `BusRdX`, `BusUpgr`, `WriteBack`).
* **Senior Spoken Drill (20–30s):**
  > *"The MESI protocol guarantees coherence across multicore caches using 4 states: Modified, Exclusive, Shared, and Invalid. When a core performs a local write on a Shared line, it must broadcast an Invalidation signal (`BusUpgr`), stalling until all other cores invalidate their copies before transitioning to Modified. To decouple execution from bus latency, hardware introduces Store Buffers and Invalidation Queues, necessitating explicit memory barriers in software to enforce ordering invariants."*

---

### 📍 [DAY 6: Hardware Memory Models & Concurrency: x86 TSO vs ARM Weak Ordering](day-006-hardware-memory-models-x86-tso-vs-arm-weak-ordering.md)
* **Pedagogical Objective:** Master hardware memory consistency models, total store order (TSO), weak memory ordering, and the exact semantics of hardware memory fences.
* **5W1H Taxonomy Focus:**
  * *What:* The reordering rules enforced by CPU execution pipelines.
  * *Why:* x86 allows only Store-Load ($W 	o R$) reordering due to store buffers; ARM/POWER allow arbitrary reordering ($W 	o W, R 	o R, R 	o W, W 	o R$).
  * *How:* Using hardware memory fences (`MFENCE`, `LFENCE`, `SFENCE` on x86; `DMB`, `DSB` on ARM) and C++20 `std::memory_order_acquire` / `release`.
* **Silicon Architecture Blueprint (x86 TSO Invariant):**
  ```
  Execution Core ──► [ STORE BUFFER (FIFO) ] ──► L1 Cache (Coherent MESI Fabric)
         │                                               ▲
         └────────── LOAD (Bypasses Store Buffer) ───────┘
  ```
* **Daily Production Lab:**
  - **Filename:** `day_06_store_buffer_litmus.cpp`
  - **Task:** Construct a multi-threaded Litmus Test executing Dekker's Algorithm / Store Buffering ($X=1, r1=Y \parallel Y=1, r2=X$).
  - Demonstrate that without `MFENCE` / `memory_order_seq_cst`, both $r1=0$ and $r2=0$ are observed on real multicore hardware!
* **Senior Spoken Drill (20–30s):**
  > *"x86 enforces Total Store Order: stores are buffered in a FIFO store buffer but never pass other stores, making lock-free algorithms deceptively easy. In contrast, ARM uses a weakly ordered memory model where loads and stores can be aggressively reordered by the pipeline. A lock-free queue that runs safely on x86 will experience silent data corruption on ARM unless Acquire-Release fences (`LDAR`/`STLR`) are strictly enforced. Mechanical sympathy requires coding against language memory models, not CPU accidents."*

---

### 📍 [DAY 7: SIMD Vectorization (AVX2, AVX-512, NEON) & Pillar 1 Capstone Crucible](day-007-simd-vectorization-avx2-avx512-and-pillar-1-capstone-crucible.md)
* **Pedagogical Objective:** Unlock hardware data parallelism via SIMD registers (128-bit, 256-bit, 512-bit), implement vectorized arithmetic algorithms, and complete the Pillar 1 Capstone Crucible.
* **5W1H Taxonomy Focus:**
  * *What:* Single Instruction Multiple Data vector extensions (Intel AVX2/AVX-512, ARM NEON).
  * *Why:* Vector registers process 8 $	imes$ 32-bit floats or 16 $	imes$ 32-bit integers per CPU cycle, delivering up to an order-of-magnitude compute acceleration.
  * *How:* SIMD intrinsics (`_mm256_loadu_si256`, `_mm256_add_epi32`, `_mm256_cmpgt_epi32`).
* **Silicon Architecture Blueprint:**
  ```
  SCALAR (1 Cycle = 1 Addition):
  [ a0 ] + [ b0 ] = [ c0 ]

  SIMD 256-BIT (1 Cycle = 8 Additions Simultaneously):
  ┌──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
  │  a7  │  a6  │  a5  │  a4  │  a3  │  a2  │  a1  │  a0  │ Vector Register YMM0
  └──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
     +      +      +      +      +      +      +      +    Vector ALU Addition
  ┌──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
  │  b7  │  b6  │  b5  │  b4  │  b3  │  b2  │  b1  │  b0  │ Vector Register YMM1
  └──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
     =      =      =      =      =      =      =      =
  ┌──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
  │  c7  │  c6  │  c5  │  c4  │  c3  │  c2  │  c1  │  c0  │ Vector Register YMM2
  └──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
  ```
* **Daily Production Lab & Capstone Crucible:**
  - **Filename:** `day_07_simd_binary_search.cpp`
  - **Task:** Build a Branchless SIMD Binary Search Engine:
    1. Organize data in Eytzinger (breadth-first) layout for optimal prefetching.
    2. Evaluate 8 keys simultaneously per node using `_mm256_cmpgt_epi32`.
    3. Generate next child index via `_mm256_movemask_epi8` with zero conditional branches.
* **Pillar 1 Capstone Benchmark:**
  - Verify $>4	imes$ speedup over `std::lower_bound` on $10^7$ query lookups.
* **Senior Spoken Drill (20–30s):**
  > *"Standard binary search thrashes the branch predictor because branch decisions at each node are inherently 50/50 random coin flips. By transforming the array into an Eytzinger layout and evaluating 8 keys simultaneously with AVX2 SIMD instructions, we eliminate all conditional jumps. The entire search path executes as deterministic arithmetic, streaming through the CPU pipeline at maximum instructions-per-cycle."*

---

## ⚖️ SENIOR & STAFF CANDIDATE EVALUATION RUBRIC (PILLAR 1)

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR SYSTEMS ENGINEER (L5)                            │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+)            │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. CPU Execution Mechanics   │ Understands pipelining and avoids predictable branches. │ Diagnoses ROB stalls, branch mispredict costs, and      │
│                              │ Knows when `cmov` is emitted by the compiler.           │ refactors algorithms for branchless execution.          │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Cache Line & Alignment    │ Understands 64-byte cache line concept and locality.    │ Proactively designs structs with explicit 64B padding,  │
│                              │ Avoids obvious pointer-chasing linked lists in hot code.│ eliminating false sharing across concurrent cores.      │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. Coherence & Memory Models │ Explains MESI states (M, E, S, I).                      │ Details Store Buffers, Invalidation Queues, and the     │
│                              │ Understands why `volatile` is not sufficient for locks. │ subtle cross-platform differences of x86 TSO vs ARM.    │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Hardware Profiling        │ Uses `time` or basic benchmark timers.                  │ Profiles with Linux `perf`, analyzes hardware counters, │
│                              │                                                         │ and reads disassembly to verify SIMD auto-vectorization.│
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [🏠 Master Navigation Hub](../../roadmap.md) | [📖 Master Specification](master-specification.md) | [Next: Pillar 2: Operating Systems ➡️](../pillar-02-operating-systems/roadmap.md)
