# 📘 MASTER STUDY PLAN: WEEKS 16–17 — HEAP & PRIORITY QUEUE MASTERY

> **Goal:** Master priority-based data structures, complete binary tree implicit array layouts, sifting mechanics (`SiftUp` / `SiftDown`), Floyd's linear $\Theta(N)$ heap construction, streaming Top-K patterns, dual-heap running medians, multi-way merging, indexed priority queues (`DecreaseKey`), and high-performance system schedulers.
> **Target Track:** Big Tech Interview Prep (C# / .NET CLR & Systems Architecture)
> **Daily Commitment:** ~90–120 minutes per day (14 Days total: Day 106 to Day 119)

---

## 🧭 The 5W1H Master Pedagogical Framework

Every daily session and data structure in this study plan is mastered across all six dimensions of the **5W1H Framework**:
1. **WHO:**
   - *The Candidate:* Articulating thought processes under pressure through structured 20–30s spoken drills.
   - *The Interviewer:* Evaluating correctness, Big-O optimality, C# idioms, and boundary edge cases.
   - *The CLR Runtime / Hardware:* Memory allocation, GC Gen 0/1/2 behavior, and 64-byte CPU cache line prefetching.
2. **WHAT:**
   - Abstract Data Type (ADT) contract, formal mathematical definition, and core mental model.
   - Structural invariants that must remain true before and after every operation.
   - Misconception check: The 1–3 most common failure traps candidates fall into.
3. **WHEN:**
   - **When to Choose:** Problem pattern triggers and signal words in problem descriptions.
   - **When to Avoid / Failure Modes:** Anti-patterns, worst-case degradations, and when simpler structures suffice.
   - Input constraint boundaries ($N \le 20 \implies 2^N$ bitmask, $N \le 10^5 \implies O(N \log N)$, $N \le 10^9 \implies O(\log N)$).
4. **WHERE:**
   - **Physical Memory:** Managed Heap vs. Call Stack, 64-byte CPU cache lines, LOH threshold ($\ge 85,000$ B), 64-bit object headers.
   - **Production Systems Design:** Real-world system applications (Linux Completely Fair Scheduler, timer wheels, event simulation engines, network packet schedulers).
5. **WHY:**
   - Core motivation: What exact algorithmic or systems bottleneck does this structure eliminate?
   - Complexity derivation: Overcoming $\Omega(N)$ insertion costs in sorted arrays to achieve $O(1)$ extrema access and $O(\log N)$ dynamic updates.
   - Trade-offs: Why this structure beats nearby alternatives under specific constraints.
6. **HOW:**
   - Operations cost model (Best / Average / Worst case).
   - From-scratch implementations (Array-backed complete tree).
   - State transition traces (`before -> operation -> after -> invariant still true`).
   - The 20–30 second verbal interview drill script.

---

## 📋 Standard 7-Section Daily Study Guide Structure

Every daily study guide file adheres strictly to these seven instructional sections:
1. `🧠 TEACH: Concept, Invariants & Memory Architecture` (5W1H Executive Architecture Blueprint)
2. `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)` *(for data_structure topics)*
3. `🔬 ANALYZE: Mathematical & Systems Complexity` (Proofs, GC pressure, trade-off matrices)
4. `🎬 DEMONSTRATE: Canonical Problem Walkthroughs` (Brute force to optimal progression, visual traces)
5. `🏋️ PRACTICE: Guided Exercises & Problem Set` (2–3 targeted practice problems)
6. `🔗 CONNECT: The Pattern Decision Bridge` (Real-world systems design integration)
7. `🎯 Daily Checkpoint Questions` (Diagnostic questions to test conceptual depth)


---

## 🎙️ The 20–30 Second Interview Spoken Drill Protocol

Every daily module equips the learner with a concise verbal articulation script answering:
> *"What is this structure/algorithm, what invariant does it enforce, and why would you choose it over alternatives?"*

### 🎤 Multi-Topic Synthesis Interview Drills (Week 16–17 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 1: Heap vs. BST vs. Hash Table (Extrema vs. Order vs. Key Lookup)
- **Heap (`PriorityQueue<T>`):** Complete binary tree stored implicitly in a flat contiguous array ($2i+1, 2i+2$). Minimal memory overhead, optimal CPU cache line prefetching. $O(1)$ min/max inspection, $O(\log N)$ push/pop, linear $\Theta(N)$ construction via Floyd's `BuildHeap`.
- **BST (`SortedSet<T>` / Red-Black):** Node-linked structure on heap. Enforces strict total order $\text{Left} < \text{Root} < \text{Right}$. Supports $O(\log N)$ search, floor/ceiling, successor/predecessor, and sorted range scans $[L, R]$.
- **Hash Table (`Dictionary<K,V>`):** Average $\Theta(1)$ key lookup. Zero ordering. Cannot compute min/max or range queries without full $\Theta(N)$ table scan.

#### Priority Queue vs. Monotonic Deque vs. Monotonic Stack
- **Priority Queue:** Global extrema across all unextracted items in $O(\log K)$. (Signals: *Top K, merge K sorted lists, Dijkstra*).
- **Monotonic Deque:** Local extrema over a sliding contiguous window $[i-K+1, i]$ in amortized $O(N)$. (Signals: *sliding window maximum*).
- **Monotonic Stack:** Nearest boundary element (next greater / previous smaller) in amortized $O(N)$. (Signals: *daily temperatures, largest rectangle in histogram*).

---

## 📐 5W1H Taxonomy: The Binary Heap & Priority Queue

- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:* A **Binary Heap** is a complete binary tree stored implicitly inside a flat contiguous array that satisfies the **Heap-Order Invariant** (Min-Heap: $\text{Parent} \le \text{Children}$; Max-Heap: $\text{Parent} \ge \text{Children}$).
  - *Core Invariants:*
    - **Complete Tree Shape:** Dense left-packed array representation with zero pointer overhead.
    - **Implicit Indexing Formulas:**
      $$\text{LeftChild}(i) = 2i + 1, \quad \text{RightChild}(i) = 2i + 2, \quad \text{Parent}(i) = \left\lfloor \frac{i - 1}{2} \right\rfloor$$
  - *Misconception Check:* A binary heap does *not* sort the array; siblings have no relative ordering whatsoever. Extracting all elements yields sorted order in $O(N \log N)$ (HeapSort), but initial bulk construction is strictly linear $\Theta(N)$ via Floyd's algorithm.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates the $O(N)$ insertion cost of maintaining a fully sorted array when an application only needs dynamic access to the minimum or maximum element.
  - *Mathematical Advantage:* Floyd's linear `BuildHeap` achieves $\Theta(N)$ construction via bottom-up sift-downs, avoiding the $\Theta(N \log N)$ cost of repeated insertions.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Top-K elements, dynamic running stream medians (dual heaps), K-way merge of sorted streams, greedy graph algorithms (Dijkstra's shortest path, Prim's MST).
  - *When to Avoid / Failure Modes:* Searching for arbitrary keys ($O(N)$ linear scan); range queries; when elements must be traversed in sorted order without popping.
  - *Signal Words:* "Kth largest/smallest element", "merge K sorted lists", "minimum cost to connect", "running stream median", "task scheduler with priorities".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* 100% flat contiguous array (`T[]`). Zero node-pointer overhead; optimal CPU cache line prefetching with sequential memory locality.
  - *Production Systems:* Priority job schedulers in OS kernels (Linux Completely Fair Scheduler), timer wheels in network runtimes, event-driven simulation engines, and database external sort-merge buffers.
- **5. HOW (Operations, Implementation & Spoken Drill):**
  - *Operations Cost Model:* `Peek`: $\Theta(1)$; `Insert`: $\Theta(\log N)$; `ExtractMin`: $\Theta(\log N)$; `BuildHeap`: $\Theta(N)$.
  - *From-Scratch Implementation:* Dynamic array backing, `SiftUp`, and `SiftDown` with in-place element swaps.
  - *Interview Spoken Drill (20–30s):* *"A binary heap is an array-backed complete tree enforcing the partial-order invariant that parents are less than or equal to children. It provides $O(1)$ min-inspection and $O(\log N)$ updates, constructed in linear $O(N)$ time via Floyd's algorithm."*

---

## ⚖️ Architectural Comparison: Priority Queue vs. Monotonic Queue vs. Monotonic Stack

| Architectural Feature | Priority Queue (Binary Heap) | Monotonic Queue (Deque) | Monotonic Stack |
| :--- | :--- | :--- | :--- |
| **Underlying Container**| Complete binary tree in contiguous array | Double-ended queue (`CircularArrayDeque` or `LinkedList`) | Dynamic array (`ArrayStack`) or linked nodes |
| **Order Maintenance** | Heap invariant restored via `SiftUp` / `SiftDown` | Maintained by evicting smaller/larger elements from the **Back** | Maintained by popping violating elements from the **Top** |
| **Eviction Mechanics** | Explicit extraction of minimum/maximum element | 1. **Back eviction:** Maintained on every push<br>2. **Front eviction:** When element expires outside window | **Top eviction:** Popped whenever the incoming element violates monotonicity |
| **Time per Operation** | $\Theta(\log K)$ per push/pop | **Amortized $\Theta(1)$** (each element enters and leaves deque at most once) | **Amortized $\Theta(1)$** (each element pushed and popped at most once) |
| **Active Window Scope** | Global extrema over all unextracted items | **Local extrema over contiguous sliding window $[i-K+1, i]$** | **Nearest boundary element** (Next Greater / Previous Smaller) |
| **Canonical Interview Triggers**| 1. K-way merge of sorted streams<br>2. Find Kth largest element<br>3. Dijkstra / Prim greedy shortest paths | 1. Sliding Window Maximum / Minimum<br>2. Shortest subarray with sum at least $K$<br>3. Constrained subsequence sum DP | 1. Daily Temperatures / Next Greater Element<br>2. Largest Rectangle in Histogram<br>3. Trapping Rain Water (horizontal scan) |

---

## ⚖️ Architectural Comparison: Binary Search Tree vs. Binary Heap vs. Hash Table

| Feature / Operation | Balanced BST (AVL / Red-Black) | Binary Heap (`MinHeap` / `MaxHeap`) | Hash Table (Chained / Probing) |
| :--- | :--- | :--- | :--- |
| **Ordering Property** | **Strict Total Order:** $\text{Left} < \text{Root} < \text{Right}$ everywhere | **Weak Partial Order:** $\text{Parent} \le \text{Children}$ (no left vs right order) | **Zero Order:** Elements distributed pseudorandomly by hash code |
| **Physical Storage** | Explicit pointer-linked tree nodes on heap | **Implicit complete tree in flat contiguous array** | Array of buckets containing entries or chains |
| **Find Key $k$** | $\mathbf{\Theta(\log N)}$ deterministic | $\Theta(N)$ (requires linear scan of array) | $\mathbf{\Theta(1)}$ average, $\Theta(N)$ worst |
| **Find Min / Max** | $\Theta(\log N)$ (or $\Theta(1)$ with cached extremum pointer) | $\mathbf{\Theta(1)}$ (always stored at index `0`) | $\Theta(N)$ (requires inspecting all buckets) |
| **Extract Min / Max** | $\Theta(\log N)$ | $\mathbf{\Theta(\log N)}$ via `SiftDown` | $\Theta(N)$ |
| **Insert Key** | $\Theta(\log N)$ | $\Theta(\log N)$ (amortized $O(1)$ push + sift up) | $\Theta(1)$ average, $\Theta(N)$ worst |
| **Delete Arbitrary Key** | $\Theta(\log N)$ | $\Theta(N)$ to locate + $\Theta(\log N)$ to restore | $\Theta(1)$ average |
| **Range Queries `[L, R]`**| $\mathbf{\Theta(\log N + K)}$ via in-order traversal | Not supported ($\Theta(N \log N)$) | Not supported ($\Theta(N)$ full table scan) |
| **Successor / Predecessor**| $\mathbf{\Theta(\log N)}$ | $\Theta(N)$ | Not supported |
| **Bulk Construction** | $\Theta(N \log N)$ | $\mathbf{\Theta(N)}$ via Floyd linear `BuildHeap` | $\Theta(N)$ average |
| **Memory Overhead** | High (24–32 bytes overhead per node) | **Zero overhead** (pure flat contiguous buffer) | Moderate ($1.3\times$ to $2\times$ capacity factor) |
| **Cache Locality** | Poor (pointer chasing across heap) | **Exceptional** (sequential array backing) | Moderate to poor (pointer chains or probe hops)|

---

## 🧠 Pattern Decision Matrix (Diagnostic Tree)

Before writing any code, match the problem statement against these diagnostic signals:

| Signal / Problem Clue | Likely Pattern | Why It Works | Failure Mode / Trap |
| :--- | :--- | :--- | :--- |
| "K-th largest element in stream" | **Fixed-Size Min-Heap of Size $K$** | Root always holds the $K$-th largest; smaller items discarded | Using a Max-Heap of size $N$ takes $O(N \log N)$ memory |
| "Find median from data stream" | **Dual Heaps (Max-Heap + Min-Heap)** | Balances lower and upper halves; median at roots in $O(1)$ | Allowing heap sizes to drift by $\ge 2$ elements |
| "Merge K sorted lists / streams" | **Min-Heap of Size $K$** | Pops global minimum and pulls next element from same stream | Merging lists pairwise takes $O(K \cdot N)$ instead of $O(N \log K)$ |
| "Reorganize string no adjacent same" | **Max-Heap of Frequencies** | Greedily pairs highest frequency character with second highest | Forgetting to hold back current character until next step |
| "Task scheduler with cooldown" | **Max-Heap + Waiting Queue** | Greedily schedules most frequent tasks while tracking cooldown cycle | Sorting array repeatedly on each clock tick |
| "Dijkstra with updated weights" | **Indexed Priority Queue or Lazy Deletion** | Avoids $O(V)$ linear scan by tracking heap indices or discarding stale entries | Modifying key directly without restoring heap invariant |

---

## 📅 2-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 16: Binary Heap Architecture, Sifting Mechanics & Priority Queues
*Theme: The implicit complete tree layout, arithmetic index mapping, sifting invariants, linear construction, and foundational heap patterns.*

#### Day 106: Binary Heap Architecture, Implicit Array Layout & The Heap-Order Invariant
- [x] **Theory:** The Complete Binary Tree memory model:
  - Implicit 0-indexed formulas: $\text{Left}(i) = 2i + 1$, $\text{Right}(i) = 2i + 2$, $\text{Parent}(i) = \lfloor(i - 1)/2\rfloor$.
  - 1-indexed variations: $\text{Left}(i) = 2i$, $\text{Right}(i) = 2i + 1$, $\text{Parent}(i) = \lfloor i/2 \rfloor$.
  - Why the complete tree shape guarantees $H = \lfloor \log_2 N \rfloor$, preventing degenerate skewing.
  - Min-Heap vs. Max-Heap invariant definitions.
- [x] **Core Problems:**
  - [LeetCode 703] Kth Largest Element in a Stream (Easy) — *warmup: fixed-size min-heap*
- [x] **Daily Checkpoint:** Why does a complete binary tree stored in an array have zero wasted indices, and why does this layout maximize CPU L1 cache prefetching compared to pointer-linked trees?

#### Day 107: SiftUp Bubbling Insertion & SiftDown Extrema Extraction Mechanics
- [x] **Theory:** Dynamic Heap Surgery:
  - **`SiftUp(i)` (Bubbling Up):** Restoring the invariant after appending a new element at index $N-1$. Traverses ancestor spine in $O(\log N)$ time.
  - **`SiftDown(i)` (Trickling Down):** Restoring the invariant after extracting the root. Overwrite root with last element, then swap with the smaller/larger of the two children in $O(\log N)$ time.
  - Why swapping with the *smaller* child in a Min-Heap is mathematically mandatory.
- [x] **From-Scratch Container:** Building generic `MinHeap<T>` in C# with dynamic geometric resizing array backing.
- [x] **Core Problems:**
  - [LeetCode 215] Kth Largest Element in an Array (Medium) — *heap vs quickselect*
- [x] **Daily Checkpoint:** When performing `SiftDown` in a Min-Heap, why is it fatal to swap with the larger child if both children are smaller than the parent?

#### Day 108: Floyd's Linear $\Theta(N)$ `BuildHeap` Algorithm & Mathematical Analysis
- [x] **Theory:** Bulk Construction Optimality:
  - Why repeated insertions take $\Theta(N \log N)$ time.
  - **Floyd's Algorithm:** Bottom-up sift-downs starting from the last internal node index $\lfloor N/2 \rfloor - 1$ down to $0$.
  - **The Arithmetico-Geometric Series Proof:**
    $$\sum_{h=1}^{\log N} \frac{N}{2^{h+1}} \cdot h = \frac{N}{2} \sum_{h=1}^{\log N} \frac{h}{2^h} \le \frac{N}{2} \cdot 2 = \Theta(N)$$
- [x] **Core Problems:**
  - [LeetCode 973] K Closest Points to Origin (Medium) — *Floyd's linear build vs heap pop*
- [x] **Daily Checkpoint:** Mathematically prove why `BuildHeap` bottom-up takes $\Theta(N)$ time, while building a heap top-down via repeated `SiftUp` calls takes $\Theta(N \log N)$ time.

#### Day 109: In-Place HeapSort: Sorting in $\Theta(N \log N)$ Time and $\Theta(1)$ Space
- [x] **Theory:** In-Place Sorting via Max-Heap:
  - Step 1: In-place Floyd `BuildMaxHeap` on input array in $\Theta(N)$ time.
  - Step 2: Repeatedly swap `arr[0]` (maximum) with `arr[end]`, decrement heap boundary `end--`, and call `SiftDown(0)` over the reduced boundary $[0, end]$.
  - Preserves $\Theta(1)$ auxiliary space without allocating a second array.
  - Why HeapSort is NOT stable (swapping across tree levels disrupts identical keys).
- [x] **Core Problems:**
  - [LeetCode 912] Sort an Array (Medium) — *implementing in-place HeapSort from scratch*
- [x] **Daily Checkpoint:** Why does in-place HeapSort produce an array sorted in ascending order when using a Max-Heap, rather than a Min-Heap?

#### Day 110: Top-K Elements & Streaming Extrema Pattern (Fixed-Size Min-Heap)
- [x] **Theory:** The Bounded Extrema Filter:
  - Maintaining a fixed-size Min-Heap of size $K$ to track the $K$ largest elements in an unbounded data stream.
  - Invariant: Root always holds the threshold (the smallest of the top-$K$ candidates).
  - Time: $O(N \log K)$ — when $K \ll N$, this dramatically outperforms $O(N \log N)$ full sorting.
- [x] **Core Problems:**
  - [LeetCode 347] Top K Frequent Elements (Medium) — *frequency map + min-heap of size K*
  - [LeetCode 692] Top K Frequent Words (Medium) — *custom comparator: frequency desc, alphabetical asc*
- [x] **Daily Checkpoint:** When finding the $K$ largest elements, why do we use a Min-Heap of size $K$ rather than a Max-Heap of size $K$?

#### Day 111: Week 16 Timed Synthesis & Priority Queue Operations Drill
- [x] **Timed Practice Drill (60 Minutes Total):**
  - **Challenge A (30 Mins):** [LeetCode 1046] Last Stone Weight (Easy/Medium) — *simulation with max-heap*
  - **Challenge B (30 Mins):** [LeetCode 621] Task Scheduler (Medium) — *greedy max-heap frequency tracking + cooldown queue*
- [x] **Speed Invariant Articulation:**
  - Rapidly identify when to combine Max-Heap with FIFO Queue for cooldown management.
- [x] **Daily Checkpoint:** How does the Task Scheduler pattern use a Max-Heap to prove the greedy optimality of scheduling highest-frequency tasks first?

#### Day 112: Week 16 Retrospective, Spaced Repetition & Checkpoint Audit
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Comprehensive Review of Week 16:**
  - Audit error log from Days 106–111.
  - Verify complete mastery of array index formulas, `SiftUp`, `SiftDown`, and Floyd's $\Theta(N)$ proof.
  - Flashcard drill: Complexities, complete tree invariants, cache prefetching behavior.

---

### 🟢 WEEK 17: Advanced Priority Queues, Streaming Extrema & Multi-Way Merging
*Theme: Multi-heap state coordination, dynamic medians, K-way stream merging, lazy deletion, and indexed priority queues.*

#### Day 113: Dual-Heap Pattern & Dynamic Running Stream Median
- [x] **Theory:** The Balancing Invariant:
  - Splitting a dynamic stream into two halves:
    - `MaxHeap` stores the lower half (smaller numbers).
    - `MinHeap` stores the upper half (larger numbers).
  - **Balance Invariant:** $\text{Size}(\text{MaxHeap}) \in \{\text{Size}(\text{MinHeap}), \text{Size}(\text{MinHeap}) + 1\}$.
  - **Order Invariant:** $\text{MaxHeap.Peek()} \le \text{MinHeap.Peek()}$.
  - Median inspection in strictly $O(1)$ time; additions in $O(\log N)$ time.
- [x] **Core Problems:**
  - [LeetCode 295] Find Median from Data Stream (Hard) — *canonical dual-heap pattern*
- [x] **Daily Checkpoint:** In the dual-heap median pattern, why must every incoming element be routed through one heap before settling into the other, rather than inserting directly based on size comparison alone?

#### Day 114: Multi-Way Merging: K-Way Merge of Sorted Arrays and Streams
- [x] **Theory:** Multi-Pointer Priority Coordination:
  - Storing a tuple `(Value, StreamIndex, ElementIndex)` in a Min-Heap of size $K$.
  - Repeatedly extract the minimum element and push the next element from that same stream into the heap.
  - Complexity: $O(N \log K)$ time and $O(K)$ space where $N$ is total elements across all $K$ streams.
- [x] **Core Problems:**
  - [LeetCode 23] Merge k Sorted Lists (Hard) — *min-heap k-way merge*
  - [LeetCode 378] Kth Smallest Element in a Sorted Matrix (Medium) — *k-way merge vs binary search*
- [x] **Daily Checkpoint:** Why is K-way merging using a priority queue asymptotically superior to merging lists pairwise, and what is the exact cache footprint during execution?

#### Day 115: Lazy Deletion Pattern & Stale Entry Reconciliation (.NET `PriorityQueue<TElement, TPriority>`)
- [x] **Theory:** Handling Immutable Priority Queues:
  - C# .NET 6 introduced `PriorityQueue<TElement, TPriority>`, but it does not support arbitrary removal or `DecreaseKey`.
  - **The Lazy Deletion Pattern:** Instead of removing an element immediately, enqueue the updated priority; maintain a version or validity map; when popping, discard stale entries in $O(\log N)$ amortized time.
  - Space-time trade-offs of lazy deletion vs. active heap surgery.
- [x] **Core Problems:**
  - [LeetCode 1705] Maximum Number of Eaten Apples (Medium) — *greedy + expiration date min-heap with lazy deletion*
  - [LeetCode 1642] Furthest Building You Can Reach (Medium) — *greedy min-heap allocation*
- [x] **Daily Checkpoint:** Under what conditions does the Lazy Deletion pattern cause memory leaks or performance degradation, and how do you implement a pruning compaction threshold?

#### Day 116: Indexed Priority Queue (Heap + Reverse Map) & $O(\log N)$ `DecreaseKey`
- [x] **Theory:** Full State Controllability:
  - Augmenting the heap with an inverse index map `pos[key] -> heapIndex`.
  - Every swap in `SiftUp` and `SiftDown` synchronizes `pos`.
  - Enables `DecreaseKey(key, newPriority)`, `Delete(key)`, and `Contains(key)` in strictly $O(\log N)$ time without linear scanning!
  - Foundational primitive for Dijkstra's shortest paths and Prim's Minimum Spanning Tree.
- [x] **From-Scratch Container:** Building `IndexedPriorityQueue<TKey, TPriority>` in C#.
- [x] **Core Problems:**
  - [LeetCode 743] Network Delay Time (Medium) — *Dijkstra using Indexed Priority Queue vs standard PriorityQueue*
- [x] **Daily Checkpoint:** In an Indexed Priority Queue, why must the `Swap` operation update the inverse position map before or during the element swap, and what happens if this synchronization fails?

#### Day 117: $d$-Ary Heaps, Cache Locality & Advanced Heap Architectures (Fibonacci / Pairing Heaps)
- [x] **Theory:** Systems & Hardware Optimizations:
  - **$d$-Ary Heap:** Generalizing binary heap to $d$ children per node:
    $$\text{Parent}(i) = \left\lfloor \frac{i - 1}{d} \right\rfloor, \quad \text{Child}(i, j) = d \cdot i + j + 1 \quad (0 \le j < d)$$
  - Decreasing tree height to $\log_d N$ reduces `SiftUp` comparisons, but increases `SiftDown` comparisons to $d \log_d N$.
  - Why $d = 4$ is often optimal in practice for Dijkstra: 4 children fit in a single 64-byte CPU cache line!
  - **Fibonacci Heap (Theoretical Deep Dive):** Amortized $O(1)$ `Insert` and `DecreaseKey`, $O(\log N)$ `ExtractMin`. Why it is rarely used in production (high pointer overhead, cache unfriendly).
- [x] **Daily Checkpoint:** Why does a 4-ary heap outperform a standard binary heap on memory-intensive Dijkstra workloads on modern x86-64 CPUs, despite requiring more comparisons per sift-down?

#### Day 118: Week 17 Integration, Timed Simulation & System Design Primitives
- [x] **Timed Practice Drill (60 Minutes Total):**
  - **Challenge A (30 Mins):** [LeetCode 767] Reorganize String (Medium) — *max-heap greedy adjacent placement*
  - **Challenge B (30 Mins):** [LeetCode 857] Minimum Cost to Hire K Workers (Hard) — *ratio sorting + max-heap quality sum*
- [x] **Systems Architecture:**
  - Designing a distributed timer wheel and task scheduler using min-heaps and partitioned buckets.
- [x] **Daily Checkpoint:** How do real-world operating systems (e.g. Linux timer wheels) avoid the $O(\log N)$ overhead of binary heaps for millions of concurrent network timeouts?

#### Day 119: Phase 5 Part 1 Milestone Assessment & Big Tech Mock Interview Simulation
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 mins total):**
  - **Problem 1 (Dynamic Stream Extrema, 45 min):** [LeetCode 295] Find Median from Data Stream (Hard)
  - **Problem 2 (Multi-Way Stream Merging, 45 min):** [LeetCode 23] Merge k Sorted Lists (Hard)
- [x] **Phase 5 Part 1 Comprehensive Retrospective:**
  - Audit personal error log from Days 106–119.
  - Verify complete mastery of heap memory models, Floyd's construction, Top-K patterns, and indexed priority queues.

---

## 🛠️ Canonical C# Production Templates

### Template 1: Generic Array-Backed Binary Min-Heap
```csharp
public sealed class MinHeap<T> where T : IComparable<T>
{
    private T[] _items;
    public int Count { get; private set; }

    public MinHeap(int capacity = 16)
    {
        _items = new T[Math.Max(capacity, 4)];
    }

    public MinHeap(T[] initialArray)
    {
        _items = new T[initialArray.Length];
        Array.Copy(initialArray, _items, initialArray.Length);
        Count = initialArray.Length;
        // Floyd's linear BuildHeap: O(N)
        for (int i = (Count / 2) - 1; i >= 0; i--)
        {
            SiftDown(i);
        }
    }

    public T Peek()
    {
        if (Count == 0) throw new InvalidOperationException("Heap is empty.");
        return _items[0];
    }

    public void Insert(T value)
    {
        if (Count == _items.Length)
            Array.Resize(ref _items, _items.Length * 2);

        _items[Count] = value;
        SiftUp(Count);
        Count++;
    }

    public T ExtractMin()
    {
        if (Count == 0) throw new InvalidOperationException("Heap is empty.");
        T min = _items[0];
        Count--;
        if (Count > 0)
        {
            _items[0] = _items[Count];
            _items[Count] = default!;
            SiftDown(0);
        }
        else
        {
            _items[0] = default!;
        }
        return min;
    }

    private void SiftUp(int i)
    {
        while (i > 0)
        {
            int parent = (i - 1) / 2;
            if (_items[i].CompareTo(_items[parent]) < 0)
            {
                Swap(i, parent);
                i = parent;
            }
            else break;
        }
    }

    private void SiftDown(int i)
    {
        while (2 * i + 1 < Count)
        {
            int smallest = i;
            int left = 2 * i + 1;
            int right = 2 * i + 2;

            if (_items[left].CompareTo(_items[smallest]) < 0)
                smallest = left;

            if (right < Count && _items[right].CompareTo(_items[smallest]) < 0)
                smallest = right;

            if (smallest != i)
            {
                Swap(i, smallest);
                i = smallest;
            }
            else break;
        }
    }

    private void Swap(int a, int b) => (_items[a], _items[b]) = (_items[b], _items[a]);
}
```

### Template 2: Dual-Heap Running Median Tracker
```csharp
public class MedianFinder
{
    private readonly PriorityQueue<int, int> _lowerMaxHeap; // Stores lower half, max on top
    private readonly PriorityQueue<int, int> _upperMinHeap; // Stores upper half, min on top

    public MedianFinder()
    {
        // Comparer.Create invert for max-heap
        _lowerMaxHeap = new PriorityQueue<int, int>(Comparer<int>.Create((a, b) => b.CompareTo(a)));
        _upperMinHeap = new PriorityQueue<int, int>();
    }

    public void AddNum(int num)
    {
        // Step 1: Always route through lowerMaxHeap
        _lowerMaxHeap.Enqueue(num, num);

        // Step 2: Balance order invariant: max of lower <= min of upper
        int transferred = _lowerMaxHeap.Dequeue();
        _upperMinHeap.Enqueue(transferred, transferred);

        // Step 3: Balance size invariant: lower size >= upper size
        if (_upperMinHeap.Count > _lowerMaxHeap.Count)
        {
            int rebalance = _upperMinHeap.Dequeue();
            _lowerMaxHeap.Enqueue(rebalance, rebalance);
        }
    }

    public double FindMedian()
    {
        if (_lowerMaxHeap.Count > _upperMinHeap.Count)
            return _lowerMaxHeap.Peek();

        return (_lowerMaxHeap.Peek() + _upperMinHeap.Peek()) / 2.0;
    }
}
```

---

## 🎯 Verification & Sign-Off Checklist
- [ ] All 14 daily guides strictly adhere to the **5-Dimension Operational Standard**.
- [ ] Every data structure contains complete from-scratch C# implementations with unit tests.
- [ ] No bracket tutor commands or grading rubrics are used.
- [ ] Relative file paths are maintained throughout the curriculum.
