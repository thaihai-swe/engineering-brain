---
title: "Week 1 — Day 7: Retrospective, Spaced Repetition & Rest"
---

# Week 1 — Day 7: Retrospective, Spaced Repetition & Rest

Welcome to **Day 7 of Week 1: Array Foundations & Core Pointer Techniques**!

Today is your dedicated **Spaced Repetition, Active Recall & Cognitive Consolidation Day**.

In high-intensity technical preparation, cognitive science demonstrates that uninterrupted ingestion without structured consolidation leads to rapid memory decay (the *Ebbinghaus Forgetting Curve*). Day 7 is engineered to convert short-term procedural familiarity into permanent architectural intuition.

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* Day 7 is the **Week 1 Retrospective, Spaced Repetition & Cognitive Consolidation Module**, systematically verifying retention of array memory layouts, pointer coordination invariants, and in-place transformations.
  - *Core Invariants:* Cognitive Recall Invariant: If a template cannot be reconstructed from memory on paper within 5 minutes, the invariant is not yet fully encoded in long-term memory; In-Place Transformation Invariant: Auxiliary space must remain strictly $O(1)$.
  - *Misconception Check:* Reading solutions passively builds familiarity, not mastery. Active recall (writing code without autocomplete) and intentional error log review are required to survive Big Tech interview pressure.
- **2. WHY:**
  - *Bottleneck Solved:* Prevents the Ebbinghaus forgetting curve from degrading foundational skills before progressing to continuous subarray patterns (sliding window & prefix sums).
  - *Complexity Advantage:* Converts conscious, effortful pattern search into subconscious, instinctive pattern recognition ($\le 30$s diagnostic speed).
- **3. WHEN:**
  - *When to Choose / Signal Words:* End of Week 1 milestone; before advancing to Week 2; when diagnosing self-doubt on pointer boundary conditions.
  - *When to Avoid / Failure Modes:* Never skip review days; advancing with weak foundations causes compounding confusion in sliding window and linked list modules.
- **4. WHERE:**
  - *Physical CLR Memory:* Full synthesis of Week 1 memory models: contiguous heap layout, 64-byte CPU cache lines, LOH dynamics ($\ge 85,000$ B), and pointer arithmetic.
  - *Production Systems:* System-level memory management, buffer pools, zero-allocation network parsing pipelines.
- **5. WHO:**
  - *Spoken Script:* "Week 1 established that contiguous memory enables $O(1)$ direct address arithmetic and CPU cache line prefetching. We use opposite-ends pointers for sorted pair searches, reader-writer pointers for in-place filtering, and 3-reversal or DNF for coordinate partitioning—all in $O(N)$ time and strictly $O(1)$ auxiliary space."
  - *Interviewer Evaluation Lens:* Assesses holistic understanding of linear arrays, pointer boundary mechanics, and ability to communicate design choices crisply.
- **6. HOW:**
  - *Cost Model:* Active recall drills: $\le 10$ minutes per canonical pattern implementation.
  - *State Transition Trace:* `Audit Error Log -> Self-Test Canonical Templates -> Verify 5W1H Invariants -> Clear Checkpoint Rubrics`.


### 1.1 Physical Mental Model: The Grand Contiguous Memory Toolbelt

Week 1 equips you with four distinct mechanical tools operating across a single physical conveyor of memory:

```
       ======================================================================
         PHYSICAL ANALOGY: THE 4 POINTER ARCHETYPES ON A MEMORY STRIP
       ======================================================================

       1. THE MEASURING TAPE (Day 1: Direct O(1) Indexing)
          Locker:   [ #0 ]   [ #1 ]   [ #2 ]   [ #3 ]   [ #4 ]
          Direct jump: Base + (i * 4). Instant O(1) clock cycle.

       2. THE SQUEEZING CALIPER (Days 3 & 6: Opposite Ends)
          [Left Jaw] ------------->                <------------- [Right Jaw]
          Sorted input provides monotonicity. Squeezing eliminates entire
          rows/columns of candidate search space in O(1) per step.

       3. THE SCRIBE & INSPECTOR (Day 4: Fast & Slow Compaction)
          [Clean Prefix]       [Garbage Cushion]     [Raw Unexamined Input]
          0 ... write - 1     write ... read - 1    read .............. N - 1
                                ^                     ^
                             Scribe                Inspector
          Filters array in-place with zero extra memory allocations.

       4. THE 3-COMPARTMENT POSTAL TRAY (Day 2: Dutch National Flag)
          [Red: 0s]    [White: 1s]     [Unexamined Zone]     [Blue: 2s]
          0 .. low-1   low .. mid-1    mid ........... high  high+1 .. N-1
```

```
       ======================================================================
           HARDWARE MEMORY TOPOLOGY: FLAT CONTIGUOUS ARRAY
       ======================================================================

       Managed Stack: [ left: 0 ]  [ right: 99 ]  [ write: 5 ]
             |
             v
       Managed Heap (Continuous 64-byte Cache Lines):
       +-------+-------+-------+-------+-------+-------+-------+-------+
       |   0   |   1   |   2   |   3   |   4   |   5   |   6   |   7   |
       +-------+-------+-------+-------+-------+-------+-------+-------+
       <-------------- L1 Hardware Data Cache Prefetcher -------------->
```

---

### 1.2 The Week 1 Invariant Synthesis
Over the last 6 days, you built the foundation of contiguous memory algorithms:
1. **Day 1 (Memory Model & Dynamic Arrays):** Contiguous allocation, CPU cache lines (64 bytes), pointer arithmetic for $\Theta(1)$ indexing, and amortized $O(1)$ geometric doubling.
2. **Day 2 (Reversal, Rotation & Partitioning):** 3-reversal algorithm for $O(1)$ space rotations and Dutch National Flag 4-region partitioning.
3. **Day 3 (Opposite-Ends Two Pointers):** Converging pointers on sorted arrays, monotonic search space elimination ($O(N^2) 	o O(N)$).
4. **Day 4 (Reader & Writer Pointers):** In-place filtering and compaction ($write \le read$), inverting deletion to eliminate $O(N^2)$ memory shifts.
5. **Day 5 (Basic Sorting & Order Invariants):** Insertion Sort's adaptive $O(N)$ properties on nearly-sorted data, .NET IntroSort hybrid architecture.
6. **Day 6 (Integration Practice):** 3Sum anchor reduction ($O(N^2)$) and Trapping Rain Water bounded-min two-pointer convergence ($O(1)$ space).

---

### 1.2 ⚙️ Core Operations Deep-Dive: Array Pointer Invariants & Architectural Synthesis

#### Dimension 1: Operation Contract & Big-O Bounds

##### Unified In-Place Operations Contract (`Compaction`, `PairSearch`, `CoordinatePartition`)
- **Signatures:**
  - `public int Compact(int[] nums, Predicate<int> keep)`: Co-directional reader/writer compaction retaining relative stability.
  - `public int[] FindPair(int[] sortedNums, int target)`: Inward opposite-ends convergence pruning 2D Cartesian pair space.
  - `public void Partition3Way(int[] nums, int pivot)`: Tri-directional DNF partitioning maintaining 4 strict sub-regions.
- **Preconditions:**
  - Arrays allocated in contiguous managed heap addresses.
  - Input length $N \ge 0$.
- **Postconditions:**
  - Zero heap allocations; auxiliary memory strictly $O(1)$.
  - Array elements preserved as a valid permutation or compacted prefix with no lost elements.
- **Complexity Bounds:**

| Archetype | Time Complexity | Auxiliary Space | Element Moves | Stability |
| :--- | :--- | :--- | :--- | :--- |
| **Reader / Writer** | $O(N)$ single pass | $O(1)$ | $\le N$ writes | **Stable** (preserves order) |
| **Opposite-Ends** | $O(N)$ single pass | $O(1)$ | 0 writes (read-only) | N/A (read-only search) |
| **3-Reversal Rotation** | $O(N)$ (3 passes) | $O(1)$ | $N$ swaps | **Cyclic Relative Order** |
| **Dutch National Flag** | $O(N)$ single pass | $O(1)$ | $\le N$ swaps | **Unstable** (swaps across zones) |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
                   Week 1 Pattern Selection Diagnostic Tree
                                       │
                         [What is the primary objective?]
                                       │
         ┌─────────────────────────────┼─────────────────────────────┐
         ▼                             ▼                             ▼
 [In-Place Filter /            [Search Pair/Triplet           [Rearrange / Rotate
  Remove Duplicates]            in Sorted Array]               or 3-Way Partition]
         │                             │                             │
         ▼                             ▼                             ▼
  [Fast & Slow                   [Opposite-Ends               [3-Reversal ($BA = (A^R B^R)^R$)
   Reader & Writer]               Two Pointers]                or DNF (low, mid, high)]
         │                             │                             │
  (write <= read lag)           (monotonic sum pruning)        (4 invariant zones)
```

---

#### Dimension 3: Visual ASCII State Transitions

##### 1. The Three Pointer Motifs Compared
```
Motif A: Co-Directional (Fast & Slow Reader/Writer)
[ 1 , 2 , 3 | 0 , 0 , 4 , 5 ]
          ▲           ▲
        write        read  (write <= read always)

Motif B: Inward Converging (Opposite Ends)
[ 2 , 7 , 11 , 15 ]
  ▲             ▲
 left         right (prunes 1 row or column per comparison)

Motif C: Tri-Directional Partitioning (Dutch National Flag)
[ 0 , 0 | 1 , 1 | ? , ? | 2 , 2 ]
        ▲       ▲       ▲
       low     mid     high (shrinks uninspected zone [mid..high])
```

---

#### Dimension 4: Invariant Preservation Proof

##### Theorem: Unified In-Place Memory Conservation Law
Let array $A$ have size $N$. An algorithm is in-place ($O(1)$ auxiliary space) if its additional memory requirement is bounded by a constant independent of $N$.
1. **Pointer Register Bound:**
   All Week 1 algorithms utilize at most three index variables (`left`, `right`, `mid` or `read`, `write`, `temp`).
   Under the 64-bit CLR ABI, these integer variables are mapped directly into CPU general-purpose registers (e.g., `RAX`, `RCX`, `RDX`), requiring exactly 0 bytes of managed heap allocation.
2. **Cache Line Locality Preservation:**
   Because elements are stored contiguously:
   - Co-directional reading triggers sequential prefetching of 64-byte L1 cache lines with near zero miss penalties.
   - Symmetrical reversals touch memory in pairs from both extremes, utilizing cache lines efficiently before eviction.
   - The total work performed across all operations satisfies $\sum \text{operations} \le 3N = O(N)$ time with strictly $O(1)$ auxiliary space.

---

#### Dimension 5: Edge Case Matrix

| Edge Case | State / Input | Defensive Algorithmic Guard | Invariant Preservation |
| :--- | :--- | :--- | :--- |
| **Empty Array ($N = 0$)** | `nums.Length == 0` | Immediate return or guard clause `if (nums.Length == 0) return 0;` | Zero index out-of-bounds exceptions |
| **Single Element ($N = 1$)** | Length 1 array | Pointers `left == right` or `read == write == 0` evaluate cleanly | Eliminates unnecessary loop iterations |
| **Integer Overflow on Sum** | Pair sum $\ge 2^{31}$ | Compute via `long sum = (long)nums[l] + nums[r]` | Eliminates 32-bit signed integer overflow wrapping |
| **All Duplicates** | `[7, 7, 7, 7]` | Deduplication conditions advance pointers past identical runs | Retains exact requested multiplicity |
| **$K \ge N$ on Rotations** | Rotation magnitude $K$ | Normalize via modulo: `k = k % n` | Prevents redundant full-cycle rotations |

---

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

#### Synthesis Drill 4: Array vs. Linked List vs. Composite
- **Interviewer Trigger:** *"Summarize the fundamental trade-offs between contiguous arrays and linked pointer chains."*
- **Array Contiguity:** Continuous virtual address mapping enables hardware CPU prefetchers to load entire 64-byte cache lines, making sequential traversal 10–50x faster than pointer dereferencing.
- **Linked Dispersal:** Scattered heap addresses cause L1/L2 cache misses on every hop, but afford zero-copy node rewiring.
- **Takeaway:** Default to Arrays unless strict $O(1)$ mid-collection splicing or pointer-based persistence is essential.


## 2. 📝 ACTIVE RECALL DRILL: The Paper Coding Challenge

Put away your IDE, compiler, and autocomplete. On a physical sheet of paper or blank text editor, implement these 3 core templates from memory:

### Template 1: Reader / Writer Compaction (LeetCode 27 / 26)
```csharp
public int RemoveElement(int[] nums, int val) {
    int write = 0;
    for (int read = 0; read < nums.Length; read++) {
        if (nums[read] != val) {
            nums[write++] = nums[read];
        }
    }
    return write;
}
```

### Template 2: Opposite-Ends Two-Sum (Sorted Array)
```csharp
public int[] TwoSumSorted(int[] numbers, int target) {
    int left = 0, right = numbers.Length - 1;
    while (left < right) {
        int sum = numbers[left] + numbers[right];
        if (sum == target) return new int[] { left + 1, right + 1 };
        if (sum < target) left++;
        else right--;
    }
    return Array.Empty<int>();
}
```

### Template 3: 3-Reversal Array Rotation
```csharp
public void Rotate(int[] nums, int k) {
    int n = nums.Length;
    k %= n;
    Reverse(nums, 0, n - 1);
    Reverse(nums, 0, k - 1);
    Reverse(nums, k, n - 1);
}
```

---

## 3. 🔬 ERROR LOG RETROSPECTIVE & FAILURE MODE AUDIT

Review your personal debugging notes and edge cases from Days 1–6:

| Day | Canonical Problem | High-Frequency Bug / Trap | Defensive Invariant |
| :--- | :--- | :--- | :--- |
| **Day 1** | Remove Element / Dynamic Array | Forgetting to null out reference types (`_items[size] = default(T)!`). | Prevents GC reference loitering. |
| **Day 2** | Rotate Array | Forgetting $k \ge n$ boundary condition. | Always normalize: `k = k % n`. |
| **Day 2** | Sort Colors (DNF) | Incrementing `mid` after swapping with `high`. | `nums[high]` was unexamined; do NOT advance `mid`. |
| **Day 3** | Two Sum II | Using `left <= right` instead of `left < right`. | Elements cannot be reused; pointers must remain distinct. |
| **Day 4** | Remove Duplicates | Checking `nums[read] != nums[read - 1]` instead of `nums[write - 1]`. | Compare against latest committed output slot. |
| **Day 5** | Insertion Sort | Off-by-one inner loop bounds causing `IndexOutOfRangeException`. | `j >= 0 && arr[j] > key`. |
| **Day 6** | 3Sum | Forgetting duplicate skipping on `left` and `right` after finding match. | `while (left < right && nums[left] == nums[left+1]) left++;`. |

---

## 4. 🔗 CONNECT: The Pattern Decision Bridge

```
┌────────────────────────────────────────────────────────────────────────┐
│                        WEEK 1 MASTER DECISION TREE                     │
└────────────────────────────────────────────────────────────────────────┘
                                    │
       ┌────────────────────────────┴────────────────────────────┐
       ▼                                                         ▼
[Array Needs Modification]                              [Query / Pair Search]
       │                                                         │
       ├─► Filter / Remove target?                               ├─► Sorted array pair sum?
       │   └─► Fast/Slow Reader/Writer (Day 4)                   │   └─► Opposite Ends (Day 3)
       │                                                         │
       ├─► Rotate by K steps?                                    ├─► 3Sum Triplet search?
       │   └─► 3-Reversal Technique (Day 2)                      │   └─► Sort + Anchor + 2-Pointer (Day 6)
       │                                                         │
       └─► 3-Way Partition (0s, 1s, 2s)?                         └─► Elevation Trapped Water?
           └─► Dutch National Flag (Day 2)                           └─► Bounded-Min Two Pointers (Day 6)
```

---

## 5. 🎯 Day 7 Checkpoint Questions

### Diagnostic Questions:
1. **Cache Locality:** Why does iterating through a 1D array sequentially achieve near 100% L1 cache hits, whereas traversing a linked list causes frequent cache misses?
2. **Amortized Analysis:** In your own words, explain why doubling the array capacity during dynamic resizing guarantees amortized $O(1)$ appends instead of $O(N)$.
3. **In-Place Compaction:** What is the relationship between the `write` pointer and the `read` pointer in the Fast/Slow compaction template? Can `write` ever exceed `read`?
4. **DNF Invariant:** In the Dutch National Flag algorithm, why do we NOT increment `mid` after executing `Swap(mid, high)`?
5. **3Sum Complexity:** Why is 3Sum solvable in $O(N^2)$ time after sorting, and why can we not reduce it to $O(N)$ without extra space?

---
*Next Module: **Week 2 — Day 8: Prefix Sum Fundamentals (1D)***

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 007 (Week 01)` |
| **Title** | Week 1 — Day 7: Retrospective, Spaced Repetition & Rest |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 01 Array Foundations Core Pointer |
| **Direct Prerequisite** | [day-006-integration-practice](day-006-integration-practice.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, synthesize cross-pattern selection rules, verify invariants under combined constraints, and profile end-to-end tradeoffs.
- **Prerequisite Math & Syntax Refresher:** Contiguous address arithmetic ($\text{addr}[i] = \text{base} + i \cdot \text{sizeof}(T)$), geometric series sums ($\sum_{k=0}^{m} 2^k = 2^{m+1}-1$), and C# `Span<T>`, `Index`, and checked arithmetic.
- **In Scope:** Contiguous indexable sequences, in-place pointer invariants, capacity growth/shrink policies, and cache-line locality.
- **Out of Scope:** Lock-free concurrent resizing, persistent/immutable array trees, and disk-backed external arrays.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** indexed sequence $[a_0, \dots, a_{n-1}]$; **Interface:** `Get(i)`, `Set(i, v)`, `Add(v)`, `RemoveAt(i)`; **Representation:** contiguous heap buffer + `Count`/`Capacity`; **Implementation:** bounds-checked array backing with geometric growth and `default(T)` clearing.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-null array, $0 \le i < n$ for access/removal, $0 \le i \le n$ for insertion. Postconditions: relative order preserved unless explicitly unordered. Edge/invalid inputs: empty (`n = 0`), single element (`n = 1`), all-duplicate arrays, out-of-range indices throw `ArgumentOutOfRangeException`.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost Word-RAM ($w = 64$-bit words) for element comparisons and index math; explicit accounting of auxiliary space ($O(1)$ in-place vs $O(N)$ copy buffer) separate from output space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Mixed positive/negative array of length $n = 8$ exercising pointer advancement and swaps. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty array (`[]`), single-element array (`[x]`), and already-partitioned/all-equal arrays (`[k, k, k, k]`). | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Strict worst-case shift/reallocation sequence: repeated insertions at index `0` ($\Theta(N^2)$ total shifts) or alternating `Add`/`RemoveAt` right across a naive 50% shrink boundary (thrashing). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Loop/index partition invariants (e.g., processed prefix `[0..write)`, unprocessed `[read..n)`, capacity $0 \le \text{Count} \le \text{Capacity}$) proved via Initialization, Maintenance, and Termination.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Collections.Generic.List<T>`, `System.Span<T>`, `System.MemoryExtensions`, `System.Array`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs` (`Grow`, `AddWithResize`, `RemoveAt`)
  - `src/libraries/System.Private.CoreLib/src/System/MemoryExtensions.cs` (vectorized `IndexOf`, `Reverse`, `SequenceEqual`)
- **Runtime Guarantees, Optimizations & Limitations:** `List<T>` doubles capacity from default 4 up to `Array.MaxLength` (`0x7FFFFFC7`), clears trailing slots on removal when `RuntimeHelpers.IsReferenceOrContainsReferences<T>()`, and uses `_version` for fail-fast enumeration. It does **not** auto-shrink on removal (requires explicit `TrimExcess()`).

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random, already-sorted, reverse-sorted, and all-equal arrays. |
| **Scaling Sizes (`n`)** | $n \in \{10^2, 10^4, 10^5, 10^6\}$ (crossing L1 32KB, L2 256KB, L3 MB, and LOH $\ge 85{,}000$ B thresholds). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Replace indexed `T[]` loops with `Span<T>` / `MemoryMarshal.GetArrayDataReference` for JIT bounds-check elision, and use `ArrayPool<T>.Shared` for temporary buffers.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
