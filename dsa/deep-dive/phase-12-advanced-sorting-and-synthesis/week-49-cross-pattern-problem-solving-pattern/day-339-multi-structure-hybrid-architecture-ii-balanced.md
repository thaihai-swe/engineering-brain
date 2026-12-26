---
title: "Week 49 — Day 339: Multi-Structure Hybrid Architecture II: Balanced BST & SortedSet + Linked List"
---

# Week 49 — Day 339: Multi-Structure Hybrid Architecture II: Balanced BST & SortedSet + Linked List

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

Welcome to Day 339 of the master curriculum. Yesterday, we examined the Heap + Hash Map hybrid (Indexed Priority Queue and LFU Cache). Today, we advance to the second premier hybrid architecture in high-performance systems engineering: **The Balanced BST & SortedSet + Linked List Hybrid**.

In real-world data pipelines and financial exchanges, streaming workloads frequently present dual, orthogonal access requirements:
1. **Recency-Based Temporal Ordering:** Accessing, evicting, or promoting records based on the exact temporal sequence in which they were touched (e.g., standard Least Recently Used eviction in $\mathcal{O}(1)$ time).
2. **Value-Based Order-Statistic Queries:** Querying streaming percentiles, median filtering, or retrieving records within a dynamic numerical range (e.g., price bands $[P_{\min}, P_{\max}]$ or score bounds) in logarithmic time ($\mathcal{O}(\log N)$).

No single isolated data structure can satisfy both access modes:
- A **Doubly-Linked List** delivers $\mathcal{O}(1)$ node removal and head/tail splicing, but has $\mathcal{O}(N)$ arbitrary search time and cannot answer percentile or range queries.
- A **Balanced Binary Search Tree (`SortedSet<T>`)** delivers $\mathcal{O}(\log N)$ search, insert, delete, and range slicing, but maintains zero awareness of temporal access order.
- A **Standard Hash Map** provides $\mathcal{O}(1)$ key lookup, but is completely unordered in both time and value dimensions.

By composing a **Doubly-Linked List**, a **Hash Map**, and a **Balanced BST (`SortedSet<T>`)**, we synthesize a composite architecture supporting simultaneous $\mathcal{O}(1)$ LRU eviction, $\mathcal{O}(1)$ key retrieval, and $\mathcal{O}(\log N)$ order-statistic / range filtering. Furthermore, by packaging duplicate elements into compound unique keys, we resolve the notorious ".NET `SortedSet` duplicate rejection" trap.

```
========================================================================================================================
             MULTI-STRUCTURE HYBRID ARCHITECTURE: BALANCED BST / SORTEDSET + LINKED LIST
========================================================================================================================

                                         INCOMING TRANSACTION / QUERY
                                                       │
                                                       ▼
                             ┌──────────────────────────────────────────────────┐
                             │       KEY RESOLUTION FABRIC (Hash Map)           │
                             │       Dictionary<TKey, CacheNode>                │
                             └─────────────────────────┬────────────────────────┘
                                                       │ O(1) Instant Resolution
                          ┌────────────────────────────┴────────────────────────────┐
                          ▼                                                         ▼
       ┌──────────────────────────────────────┐                  ┌──────────────────────────────────────┐
       │     TEMPORAL RECENCY FABRIC (DLL)    │                  │      VALUE-BASED ORDERING (BST)      │
       │     Head <-> [NodeA] <-> [NodeB]     │                  │      SortedSet<MultisetItem>         │
       │     • O(1) Splicing & Mutation       │                  │      • O(log N) Insert & Delete      │
       │     • O(1) LRU Eviction from Tail    │                  │      • O(log N) Range Slicing        │
       │     • Maintains Temporal Ordering    │                  │      • Order-Statistic / Percentiles │
       └──────────────────────────────────────┘                  └──────────────────────────────────────┘
                          ▲                                                         ▲
                          └────────────────────────────┬────────────────────────────┘
                                                       │
                                      SYNCHRONIZED MULTI-INDEX BUS
                     Mutating or evicting an entry updates all three fabrics atomically:
                     1. Dictionary updates key mapping;
                     2. DoublyLinkedList promotes node to Head or removes from Tail;
                     3. SortedSet inserts/removes compound (Value, UniqueId) struct.
========================================================================================================================
```

---

### 🎙️ The 20–30 Second Interview Spoken Drill Protocol

> *"To track running medians or order statistics in a sliding window with duplicate elements, standard sets fail because they reject duplicates, while dual-heaps require complex lazy deletion. I deploy a Dual-Balanced-BST architecture using two `SortedSet` instances—one for the lower half and one for the upper half. To overcome the duplicate rejection constraint with zero heap allocations, I wrap elements in a `MultisetItem(long Value, int Id)` struct where the unique sequence index breaks ties. Incoming elements are routed in $\mathcal{O}(\log K)$ time, the outgoing window boundary element is removed in $\mathcal{O}(\log K)$ time, and the sets are rebalanced to maintain equal cardinality, calculating the exact median in $\mathcal{O}(1)$ without memory loitering."*

---

### 📐 5W1H Taxonomy: Balanced BST & SortedSet + Linked List

1. **WHO:**
   - *The Senior/Staff Candidate:* Formulating dual-set balance invariants; converting unique-key balanced trees into multisets via tie-breaking structs; implementing LRU caches with secondary range indices; defending against 32-bit integer overflow during median averaging.
   - *The Interviewer:* Asking why standard .NET `SortedSet<T>` drops duplicate numbers; probing how to maintain running medians when window size $K$ is even versus odd; querying whether dual-heaps with lazy deletion or dual-BSTs consume less memory.
   - *The CLR Runtime & Hardware:* Tree node overhead (24 bytes per node in red-black trees: parent, left, right pointers + color byte); CPU branch mispredictions when traversing BST pointers vs. sequential cache line streaming; preventing reference loitering by severing `Prev` and `Next` pointers.

2. **WHAT:**
   - *Abstract Data Type Contracts:*
     - `SlidingWindowMedianEngine`: Add element, remove element, read median in $\mathcal{O}(\log K)$ time, $\mathcal{O}(K)$ space.
     - `LruSortedSetIndex<TKey, TValue, TScore>`: `Put(key, value, score)` in $\mathcal{O}(\log N)$, `Get(key)` in $\mathcal{O}(1)$, `EvictLru()` in $\mathcal{O}(\log N)$, `QueryScoreRange(min, max)` in $\mathcal{O}(\log N + M)$.
   - *Core Invariants:*
     - **Cardinality Partition Invariant (Dual-Set Median):** If window size is $K$, $|\text{Lower}| = \lfloor \frac{K + 1}{2} \rfloor$ and $|\text{Upper}| = \lfloor \frac{K}{2} \rfloor$.
     - **Value Separation Invariant:** $\max(\text{Lower}) \le \min(\text{Upper})$ for all active window states.
     - **Unique Compound Key Invariant:** For all elements $x_i, x_j$, $(x_i.\text{Value}, x_i.\text{Id}) == (x_j.\text{Value}, x_j.\text{Id}) \iff i == j$.

3. **WHEN:**
   - **When to Use:**
     - Real-time financial market data: calculating moving medians (P50) and value-at-risk quantiles (P95/P99) over sliding trading windows.
     - Gaming leaderboards with session LRU timeouts: players ordered by score, but inactive players evicted by inactivity timestamp.
     - Sliding window audio and signal filtering: median filtering to remove salt-and-pepper noise without blurring edge boundaries.
   - **When to Avoid:**
     - If the dataset is static, an array with Quickselect solves median in $\mathcal{O}(N)$ without maintaining dynamic trees.
     - If only the minimum or maximum element is required (not medians or arbitrary percentiles), a Monotonic Deque achieves strictly $\mathcal{O}(N)$ linear time and $\mathcal{O}(K)$ space, beating the $\mathcal{O}(N \log K)$ BST.

4. **WHERE:**
   - **Physical Memory Layout:**
     - `SortedSet<T>` in .NET is implemented as a Red-Black Tree. Each node is a heap object with 3 object reference pointers (`Left`, `Right`, `Parent`) and an integer/boolean header.
     - `DoublyLinkedList` allocates node objects with `Prev` and `Next` pointers.
   - **Production Enterprise Systems:**
     - Redis Sorted Sets (`ZSET`): implemented as a skip list paired with a hash map.
     - Apache Cassandra memtables: concurrent skip list maintaining row keys in sorted order.
     - Database Buffer Pool (PostgreSQL, MySQL InnoDB): combining LRU clock lists with table space range descriptors.

5. **WHY:**
   - Dual-heaps with lazy deletion retain expired window elements in memory until they bubble to the root, resulting in a heap size bounded by $\mathcal{O}(N)$ rather than $\mathcal{O}(K)$. A Dual-BST architecture bounds memory strictly to $\mathcal{O}(K)$ nodes at all times, making it predictable for real-time memory budgets.

6. **HOW:**
   - Standard 4-Step Engineering Paradigm:
     1. Disambiguate duplicate numbers by augmenting values with a monotonic sequence identifier: `MultisetItem(long Value, int Id)`.
     2. Maintain two balanced red-black trees: `_lower` (storing the smaller $\lceil K/2 \rceil$ elements) and `_upper` (storing the larger $\lfloor K/2 \rfloor$ elements).
     3. Insert incoming element into `_lower` or `_upper` based on comparison with `_lower.Max`.
     4. Remove outgoing element directly from whichever set contains it, then execute balancing steps until the Cardinality Partition Invariant is restored.

---

### The Multiset Compound Key Pattern in C#

In the .NET Base Class Library, `System.Collections.Generic.SortedSet<T>` does not permit duplicate entries:
```csharp
var set = new SortedSet<int>();
set.Add(5);
set.Add(5); // Returns false! Set size remains 1!
```
In competitive programming and production systems, duplicate numerical values are commonplace (e.g., streaming prices `[100, 100, 100, 102]`). 

#### The Solution: The Value-Type Compound Key
By declaring a lightweight `readonly record struct MultisetItem` that implements `IComparable<MultisetItem>`:
```csharp
public readonly record struct MultisetItem(long Value, int Id) : IComparable<MultisetItem>
{
    public int CompareTo(MultisetItem other)
    {
        int cmp = Value.CompareTo(other.Value);
        return cmp != 0 ? cmp : Id.CompareTo(other.Id);
    }
}
```
1. **Zero Heap Allocation:** Being a value type, `MultisetItem` creates zero managed heap pressure when stored in generic collections.
2. **Deterministic Tie-Breaking:** If two values are identical (`Value == other.Value`), their unique `Id` (such as the array index or an incrementing sequence counter) breaks the tie.
3. **Strict Transitivity:** Satisfies all requirements of a strict weak ordering.

---

### ⚙️ Core Operations & Internal Logic Deep-Dive

#### 1. Dual-Set Median Insertion & Slicing (`Add(MultisetItem item)`)
- **Dimension 1 (Contract & Complexity):** Inserts a new element into the sliding window and rebalances the partition. Time Complexity: $\Theta(\log K)$; Auxiliary Space: $\mathcal{O}(1)$.
- **Dimension 2 (Step-by-Step Algorithmic Logic):**
  1. If `_lower` is empty or `item.CompareTo(_lower.Max) <= 0`: insert `item` into `_lower`.
  2. Else: insert `item` into `_upper`.
  3. Rebalance phase:
     - While `_lower.Count < _targetLower`: extract minimum element from `_upper` (`_upper.Min`) and insert into `_lower`.
     - While `_lower.Count > _targetLower`: extract maximum element from `_lower` (`_lower.Max`) and insert into `_upper`.
- **Dimension 3 (Visual State Transition):**
  ```
  Window Size K = 5 -> Target Lower = (5 + 1) / 2 = 3.
  Current State:
    _lower (size 3): { 10#0, 20#1, 30#2 } -> Max is 30#2
    _upper (size 2): { 40#3, 50#4 }       -> Min is 40#3

  Action: Outgoing item 10#0 removed; Incoming item 25#5 added.
  Step 1: Remove 10#0 from _lower:
          _lower (size 2): { 20#1, 30#2 }
  Step 2: Compare 25#5 with _lower.Max (30#2): 25 <= 30 -> Add to _lower:
          _lower (size 3): { 20#1, 25#5, 30#2 }
  Step 3: _lower.Count == 3 (target 3). Balance valid!
  Median (Odd K): _lower.Max.Value = 30.
  ```
- **Dimension 4 (Invariant Preservation Proof):**
  *Order Preservation Across Sets:* Since elements added to `_lower` are bounded by $\le \max(\_lower)$, and elements added to `_upper` are strictly $> \max(\_lower)$, the sets never cross boundaries. The rebalancing transfers either the absolute minimum of `_upper` into `_lower` or the absolute maximum of `_lower` into `_upper`, preserving $\max(\_lower) \le \min(\_upper)$ inductively.
- **Dimension 5 (Edge Case Matrix):**
  - First element inserted: `_lower` is empty; element enters `_lower`.
  - All elements identical: Disambiguated by `Id`; distribution between `_lower` and `_upper` follows exact partition count.

#### 2. Dual-Set Median Removal (`Remove(MultisetItem item)`)
- **Dimension 1 (Contract & Complexity):** Removes the expiring window boundary element in $\mathcal{O}(\log K)$ time.
- **Dimension 2 (Step-by-Step Algorithmic Logic):**
  1. Test membership: if `_lower.Contains(item)`, remove from `_lower`.
  2. Else, remove from `_upper`.
  3. Rebalance: Execute the identical rebalancing loop as insertion to restore `_lower.Count == _targetLower`.
- **Dimension 3 (Visual State Transition):**
  ```
  Window Size K = 4 -> Target Lower = (4 + 1) / 2 = 2.
  Current State:
    _lower (size 2): { 15#1, 25#2 }
    _upper (size 2): { 35#3, 45#4 }

  Action: Remove 25#2 (located in _lower):
  Step 1: _lower.Remove(25#2) -> _lower (size 1): { 15#1 }
  Step 2: _lower.Count (1) < target (2) -> Borrow from _upper:
          move = _upper.Min (35#3)
          _upper.Remove(35#3)
          _lower.Add(35#3)
  Step 3: Final State:
          _lower (size 2): { 15#1, 35#3 }
          _upper (size 1): { 45#4 }
  Median (Even K): (35 + 45) / 2.0 = 40.0.
  ```
- **Dimension 4 (Invariant Preservation Proof):**
  *Exact Cardinality Invariant:* Because each sliding window step executes exactly one removal followed by one addition, the net change in total count across both sets is 0. Rebalancing moves at most 1 element between sets, bounding balancing cost to $\mathcal{O}(\log K)$.
- **Dimension 5 (Edge Case Matrix):**
  - Item not in window: Guard check prevents state corruption.
  - Window size $K = 1$: `_lower` has 1 item, `_upper` has 0 items; removal empties `_lower`.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following complete C# (.NET 8+) implementation delivers two production-level containers:
1. `SlidingWindowMedianEngine`: Dual-BST balanced multiset median filter operating in strictly $\mathcal{O}(N \log K)$ time and $\mathcal{O}(K)$ space.
2. `LruSortedSetIndex<TKey, TValue, TScore>`: Composite hybrid pairing a Hash Map, Doubly-Linked List, and `SortedSet` supporting simultaneous LRU eviction and score range slicing.
3. Self-validating test harness in `Program.Main()` verifying all operations, edge cases, and arithmetic overflow bounds.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace CrossPatternMastery.Week49
{
    // =========================================================================
    // 1. MULTISET ITEM STRUCT (ZERO-ALLOCATION VALUE TYPE)
    // =========================================================================

    /// <summary>
    /// Value-type compound key that encapsulates a numeric 64-bit value with a unique identifier.
    /// Eliminates duplicate rejection in standard Balanced BSTs (SortedSet) with zero heap allocation.
    /// </summary>
    public readonly record struct MultisetItem(long Value, int Id) : IComparable<MultisetItem>
    {
        public int CompareTo(MultisetItem other)
        {
            int cmp = Value.CompareTo(other.Value);
            return cmp != 0 ? cmp : Id.CompareTo(other.Id);
        }
    }

    // =========================================================================
    // 2. SLIDING WINDOW MEDIAN ENGINE (DUAL BALANCED BST MULTISET)
    // =========================================================================

    /// <summary>
    /// Production-Level Sliding Window Median Engine utilizing two balanced Red-Black trees (SortedSet)
    /// to maintain running medians in O(N log K) time and strictly O(K) auxiliary memory.
    /// </summary>
    public sealed class SlidingWindowMedianEngine
    {
        private readonly int _k;
        private readonly int _targetLower;
        private readonly SortedSet<MultisetItem> _lower; // Stores smaller ceil(k/2) elements
        private readonly SortedSet<MultisetItem> _upper; // Stores larger floor(k/2) elements

        public int WindowSize => _k;

        public SlidingWindowMedianEngine(int k)
        {
            if (k <= 0) throw new ArgumentOutOfRangeException(nameof(k), "Window size must be positive.");
            _k = k;
            _targetLower = (k + 1) >> 1; // ceil(k / 2)
            _lower = new SortedSet<MultisetItem>();
            _upper = new SortedSet<MultisetItem>();
        }

        public void Add(long value, int id)
        {
            var item = new MultisetItem(value, id);

            if (_lower.Count == 0 || item.CompareTo(_lower.Max) <= 0)
            {
                _lower.Add(item);
            }
            else
            {
                _upper.Add(item);
            }

            Rebalance();
        }

        public void Remove(long value, int id)
        {
            var item = new MultisetItem(value, id);

            if (!_lower.Remove(item))
            {
                _upper.Remove(item);
            }

            Rebalance();
        }

        public double GetMedian()
        {
            if (_lower.Count == 0) throw new InvalidOperationException("Window is empty.");

            if ((_k & 1) == 1)
            {
                // Odd window size: median is the maximum element of the lower half
                return _lower.Max.Value;
            }
            else
            {
                // Even window size: average of lower max and upper min (safe 64-bit arithmetic)
                long leftVal = _lower.Max.Value;
                long rightVal = _upper.Min.Value;
                return ((double)leftVal + rightVal) / 2.0;
            }
        }

        private void Rebalance()
        {
            // Ensure lower set maintains exactly ceil(k / 2) elements
            while (_lower.Count < _targetLower && _upper.Count > 0)
            {
                var minUpper = _upper.Min;
                _upper.Remove(minUpper);
                _lower.Add(minUpper);
            }

            while (_lower.Count > _targetLower)
            {
                var maxLower = _lower.Max;
                _lower.Remove(maxLower);
                _upper.Add(maxLower);
            }
        }

        /// <summary>
        /// Processes an entire array and returns running medians for every sliding window of size k.
        /// </summary>
        public static double[] CalculateSlidingMedians(ReadOnlySpan<int> nums, int k)
        {
            if (nums.IsEmpty || k <= 0 || k > nums.Length) return Array.Empty<double>();

            int n = nums.Length;
            double[] result = new double[n - k + 1];
            var engine = new SlidingWindowMedianEngine(k);

            // Prime the initial window
            for (int i = 0; i < k; i++)
            {
                engine.Add(nums[i], i);
            }
            result[0] = engine.GetMedian();

            // Slide window across remaining array
            for (int i = k; i < n; i++)
            {
                engine.Remove(nums[i - k], i - k);
                engine.Add(nums[i], i);
                result[i - k + 1] = engine.GetMedian();
            }

            return result;
        }
    }

    // =========================================================================
    // 3. LRU-SORTEDSET COMPOSITE CONTAINER (HYBRID LRU + SCORE RANGE INDEX)
    // =========================================================================

    /// <summary>
    /// Production-Level Composite Cache combining Hash Map, Doubly-Linked List, and SortedSet.
    /// Provides O(1) key lookups, O(1) LRU eviction, and O(log N) score-range queries.
    /// </summary>
    public sealed class LruSortedSetIndex<TKey, TValue, TScore> 
        where TKey : notnull 
        where TScore : IComparable<TScore>
    {
        private readonly struct ScoreEntry : IComparable<ScoreEntry>
        {
            public TScore Score { get; }
            public TKey Key { get; }

            public ScoreEntry(TScore score, TKey key)
            {
                Score = score;
                Key = key;
            }

            public int CompareTo(ScoreEntry other)
            {
                int cmp = Score.CompareTo(other.Score);
                if (cmp != 0) return cmp;
                return Comparer<TKey>.Default.Compare(Key, other.Key);
            }
        }

        private sealed class CacheNode
        {
            public TKey Key { get; }
            public TValue Value { get; set; }
            public TScore Score { get; set; }
            public CacheNode? Prev { get; set; }
            public CacheNode? Next { get; set; }

            public CacheNode(TKey key, TValue value, TScore score)
            {
                Key = key;
                Value = value;
                Score = score;
            }
        }

        private readonly int _capacity;
        private readonly Dictionary<TKey, CacheNode> _map;
        private readonly SortedSet<ScoreEntry> _scoreIndex;
        private readonly CacheNode _head;
        private readonly CacheNode _tail;

        public int Count => _map.Count;
        public int Capacity => _capacity;

        public LruSortedSetIndex(int capacity)
        {
            if (capacity <= 0) throw new ArgumentOutOfRangeException(nameof(capacity));
            _capacity = capacity;
            _map = new Dictionary<TKey, CacheNode>(capacity);
            _scoreIndex = new SortedSet<ScoreEntry>();

            _head = new CacheNode(default!, default!, default!);
            _tail = new CacheNode(default!, default!, default!);
            _head.Next = _tail;
            _tail.Prev = _head;
        }

        public bool TryGet(TKey key, out TValue value)
        {
            ArgumentNullException.ThrowIfNull(key);

            if (!_map.TryGetValue(key, out var node))
            {
                value = default!;
                return false;
            }

            MoveToHead(node);
            value = node.Value;
            return true;
        }

        public void Put(TKey key, TValue value, TScore score)
        {
            ArgumentNullException.ThrowIfNull(key);

            if (_map.TryGetValue(key, out var existing))
            {
                // Remove old score index entry
                _scoreIndex.Remove(new ScoreEntry(existing.Score, key));

                // Update node payload
                existing.Value = value;
                existing.Score = score;

                // Insert updated score entry and promote to head
                _scoreIndex.Add(new ScoreEntry(score, key));
                MoveToHead(existing);
                return;
            }

            if (_map.Count >= _capacity)
            {
                EvictLru();
            }

            var newNode = new CacheNode(key, value, score);
            _map[key] = newNode;
            _scoreIndex.Add(new ScoreEntry(score, key));
            AttachHead(newNode);
        }

        public bool EvictLru()
        {
            if (_map.Count == 0) return false;

            var lruNode = _tail.Prev!;
            Detach(lruNode);
            _map.Remove(lruNode.Key);
            _scoreIndex.Remove(new ScoreEntry(lruNode.Score, lruNode.Key));

            // Prevent reference loitering
            lruNode.Prev = null;
            lruNode.Next = null;

            return true;
        }

        /// <summary>
        /// Executes a score-range query in O(log N + M) time where M is the number of matching elements.
        /// </summary>
        public List<(TKey Key, TValue Value, TScore Score)> QueryScoreRange(TScore minScore, TScore maxScore)
        {
            var results = new List<(TKey Key, TValue Value, TScore Score)>();
            var lowerBound = new ScoreEntry(minScore, default!);
            var upperBound = new ScoreEntry(maxScore, default!);

            // ViewBetween provides logarithmic range extraction
            foreach (var entry in _scoreIndex.GetViewBetween(lowerBound, upperBound))
            {
                if (_map.TryGetValue(entry.Key, out var node))
                {
                    results.Add((node.Key, node.Value, node.Score));
                }
            }

            return results;
        }

        private void MoveToHead(CacheNode node)
        {
            Detach(node);
            AttachHead(node);
        }

        private void AttachHead(CacheNode node)
        {
            node.Next = _head.Next;
            node.Prev = _head;
            _head.Next!.Prev = node;
            _head.Next = node;
        }

        private void Detach(CacheNode node)
        {
            node.Prev!.Next = node.Next;
            node.Next!.Prev = node.Prev;
        }
    }

    // =========================================================================
    // 4. VERIFICATION HARNESS & TEST SUITE
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine(" WEEK 49 DAY 339: BALANCED BST + LINKED LIST HYBRID HARNESS      ");
            Console.WriteLine("==================================================================");

            Test1_SlidingWindowMedianOddWindow();
            Test2_SlidingWindowMedianEvenWindow();
            Test3_SlidingWindowMedianWithDuplicates();
            Test4_SlidingWindowMedianOverflowProtection();
            Test5_LruSortedSetBasicOperations();
            Test6_LruSortedSetScoreRangeQueries();
            Test7_LruEvictionSynchronizesAllThreeFabrics();

            Console.WriteLine("\n[SUCCESS] All 7 Hybrid BST + Linked List Test Suites Passed 100%!");
        }

        private static void Test1_SlidingWindowMedianOddWindow()
        {
            Console.Write("Test 1: Sliding Window Median with Odd Window (k=3)... ");

            int[] nums = { 1, 3, -1, -3, 5, 3, 6, 7 };
            double[] medians = SlidingWindowMedianEngine.CalculateSlidingMedians(nums, 3);

            // Ground truth: [1.0, -1.0, -1.0, 3.0, 5.0, 6.0]
            double[] expected = { 1.0, -1.0, -1.0, 3.0, 5.0, 6.0 };
            Debug.Assert(medians.Length == expected.Length);

            for (int i = 0; i < expected.Length; i++)
            {
                Debug.Assert(Math.Abs(medians[i] - expected[i]) < 1e-6, $"Mismatch at index {i}: expected {expected[i]}, got {medians[i]}");
            }

            Console.WriteLine("PASSED");
        }

        private static void Test2_SlidingWindowMedianEvenWindow()
        {
            Console.Write("Test 2: Sliding Window Median with Even Window (k=4)... ");

            int[] nums = { 1, 4, 2, 3 };
            double[] medians = SlidingWindowMedianEngine.CalculateSlidingMedians(nums, 4);

            // Window: [1, 2, 3, 4] -> median = (2 + 3) / 2.0 = 2.5
            Debug.Assert(medians.Length == 1);
            Debug.Assert(Math.Abs(medians[0] - 2.5) < 1e-6);

            Console.WriteLine("PASSED");
        }

        private static void Test3_SlidingWindowMedianWithDuplicates()
        {
            Console.Write("Test 3: Sliding Window Median with Severe Duplicates... ");

            int[] nums = { 2, 2, 2, 2, 2 };
            double[] medians = SlidingWindowMedianEngine.CalculateSlidingMedians(nums, 3);

            Debug.Assert(medians.Length == 3);
            foreach (var m in medians)
            {
                Debug.Assert(Math.Abs(m - 2.0) < 1e-6);
            }

            Console.WriteLine("PASSED");
        }

        private static void Test4_SlidingWindowMedianOverflowProtection()
        {
            Console.Write("Test 4: Median 64-Bit Integer Overflow Safeguard... ");

            // Values near int.MaxValue: average must not overflow 32-bit int
            int[] nums = { int.MaxValue, int.MaxValue };
            double[] medians = SlidingWindowMedianEngine.CalculateSlidingMedians(nums, 2);

            Debug.Assert(medians.Length == 1);
            Debug.Assert(Math.Abs(medians[0] - (double)int.MaxValue) < 1e-6);

            Console.WriteLine("PASSED");
        }

        private static void Test5_LruSortedSetBasicOperations()
        {
            Console.Write("Test 5: LRU-SortedSet Composite Basic Put and Get... ");

            var cache = new LruSortedSetIndex<string, string, int>(3);
            cache.Put("Player1", "Warrior", 100);
            cache.Put("Player2", "Mage", 250);
            cache.Put("Player3", "Rogue", 180);

            Debug.Assert(cache.Count == 3);
            Debug.Assert(cache.TryGet("Player1", out string v1) && v1 == "Warrior");

            Console.WriteLine("PASSED");
        }

        private static void Test6_LruSortedSetScoreRangeQueries()
        {
            Console.Write("Test 6: LRU-SortedSet Score-Range Logarithmic Queries... ");

            var cache = new LruSortedSetIndex<int, string, int>(10);
            cache.Put(1, "Bronze", 10);
            cache.Put(2, "Silver", 50);
            cache.Put(3, "Gold", 100);
            cache.Put(4, "Platinum", 250);
            cache.Put(5, "Diamond", 500);

            // Query players with score between 50 and 250
            var range = cache.QueryScoreRange(50, 250);
            Debug.Assert(range.Count == 3);
            Debug.Assert(range[0].Score == 50 && range[0].Key == 2);
            Debug.Assert(range[1].Score == 100 && range[1].Key == 3);
            Debug.Assert(range[2].Score == 250 && range[2].Key == 4);

            Console.WriteLine("PASSED");
        }

        private static void Test7_LruEvictionSynchronizesAllThreeFabrics()
        {
            Console.Write("Test 7: LRU Eviction Synchronizes Map, DLL, and ScoreIndex... ");

            var cache = new LruSortedSetIndex<string, int, int>(2);
            cache.Put("A", 1, 100);
            cache.Put("B", 2, 200);

            // Access "A" to make it more recently used than "B"
            cache.TryGet("A", out _);

            // Insert "C" -> triggers eviction of LRU element ("B")
            cache.Put("C", 3, 300);

            Debug.Assert(cache.Count == 2);
            Debug.Assert(!cache.TryGet("B", out _), "B should be evicted from Hash Map");

            // Query score range containing B's old score (200) -> must NOT return B!
            var range = cache.QueryScoreRange(150, 250);
            Debug.Assert(range.Count == 0, "B should be evicted from ScoreIndex");

            Console.WriteLine("PASSED");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Dual-Heap vs. Dual-BST Complexity Audit

When tracking sliding window percentiles, engineering teams often debate between dual heaps with lazy deletion and dual balanced BSTs:

| Metric / Dimension | Dual-Heap with Lazy Deletion | Dual Balanced BST (`SortedSet<MultisetItem>`) |
| :--- | :--- | :--- |
| **Add Element** | $\mathcal{O}(\log K)$ (Push) | $\mathcal{O}(\log K)$ (Tree Insert) |
| **Remove Element** | $\mathcal{O}(1)$ (Mark tombstone in map) | $\mathcal{O}(\log K)$ (Tree Delete) |
| **Read Median** | $\mathcal{O}(1)$ amortized (Purge root tombstones) | $\mathcal{O}(1)$ (`lower.Max`, `upper.Min`) |
| **Peak Memory Bounding** | **Unbounded:** $\mathcal{O}(N)$ worst-case | **Strictly Bounded:** Exactly $\mathcal{O}(K)$ nodes |
| **Duplicate Support** | Native (Heap doesn't reject duplicates) | Requires Compound Struct `(Value, Id)` |
| **Garbage Collection Pressure**| Higher (stale tombstoned objects) | Zero (rebalances in-place; no dead objects) |
| **L1 Cache Locality** | Superior during push (contiguous array) | Inferior (pointer hopping across tree nodes) |

---

### Mechanical Sympathy: Memory Layout of Balanced Trees

In modern x64 CLR:
- Every node in a Red-Black Tree (`SortedSet<T>`) occupies:
  - 8 bytes: Object Header
  - 8 bytes: MethodTable Pointer
  - 8 bytes: `Parent` pointer
  - 8 bytes: `Left` pointer
  - 8 bytes: `Right` pointer
  - 1 byte: `Color` (boolean/byte) + 7 bytes padding
  - $T$: Payload size (for `MultisetItem`, 8 bytes `long` + 4 bytes `int` + 4 bytes padding = 16 bytes)
  - **Total node footprint:** $\approx 64$ bytes per element!
- Remarkably, a 64-byte node perfectly aligns with a single CPU cache line. When navigating the tree, each node fetch occupies exactly one cache line, minimizing secondary memory traffic.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: [LeetCode 480] Sliding Window Median

#### Problem Statement
The median is the middle value in an ordered integer list. If the size of the list is even, there is no middle value, and the median is the mean of the two middle values. Given an integer array `nums` and an integer `k`, return the median array for each window in the original array.

#### The Compound Key Solution
By applying `SlidingWindowMedianEngine`:
1. Use `MultisetItem(nums[i], i)` where `i` is the array index.
2. Initialize `_lower` and `_upper`.
3. In each window slide, remove `MultisetItem(nums[i-k], i-k)` and add `MultisetItem(nums[i], i)`.
4. Return median using 64-bit promotion to guard against integer overflow.

```csharp
public class Solution
{
    public double[] MedianSlidingWindow(int[] nums, int k)
    {
        return SlidingWindowMedianEngine.CalculateSlidingMedians(nums.AsSpan(), k);
    }
}
```

---

### Walkthrough 2: [LeetCode 295] Find Median from Data Stream

#### Problem Statement
Design a data structure that supports adding integers from a continuous stream and finding the median of all elements seen so far.

```csharp
public class MedianFinder
{
    private readonly SortedSet<MultisetItem> _lower = new();
    private readonly SortedSet<MultisetItem> _upper = new();
    private int _sequenceId = 0;

    public void AddNum(int num)
    {
        var item = new MultisetItem(num, _sequenceId++);

        if (_lower.Count == 0 || item.CompareTo(_lower.Max) <= 0)
        {
            _lower.Add(item);
        }
        else
        {
            _upper.Add(item);
        }

        // Rebalance
        while (_lower.Count < _upper.Count)
        {
            var minUpper = _upper.Min;
            _upper.Remove(minUpper);
            _lower.Add(minUpper);
        }

        while (_lower.Count > _upper.Count + 1)
        {
            var maxLower = _lower.Max;
            _lower.Remove(maxLower);
            _upper.Add(maxLower);
        }
    }

    public double FindMedian()
    {
        if (_lower.Count > _upper.Count)
        {
            return _lower.Max.Value;
        }
        else
        {
            return ((double)_lower.Max.Value + _upper.Min.Value) / 2.0;
        }
    }
}
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Dynamic Order-Statistic Sliding Window Percentiles
- **Challenge:** Extend the dual-set architecture to track an arbitrary quantile $P \in (0, 1)$ (e.g., P95 latency) over a moving window of size $K$.
- **Pattern Trigger:** Dual-BST where target size of `_lower` is dynamically computed as $\lceil P \cdot K \rceil$.
- **Complexity Goal:** $\mathcal{O}(\log K)$ update, $\mathcal{O}(1)$ query.

### Problem 2: Temporal In-Memory Key-Value Store with Range Queries
- **Challenge:** Build an in-memory cache holding at most $100,000$ records. Each record has a key, payload, and numerical price tag. Support $\mathcal{O}(1)$ lookups, $\mathcal{O}(1)$ eviction of the stalest record, and streaming extraction of items within price band $[P_1, P_2]$.
- **Pattern Trigger:** Composite `LruSortedSetIndex` container.
- **Complexity Goal:** $\mathcal{O}(1)$ access, $\mathcal{O}(\log N + M)$ range retrieval.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Real-World Enterprise Systems Primitives
1. **Financial Limit Order Books (Nasdaq, CME):**
   - Matching engines maintain buy and sell orders. Within each price tick, orders are filled FIFO (Doubly-Linked List). Across price levels, orders are indexed by price (Balanced BST / SkipList). The hybrid structure satisfies $\mathcal{O}(1)$ best bid/ask reads, $\mathcal{O}(\log N)$ order insertion, and $\mathcal{O}(1)$ FIFO queue fills.
2. **Redis Sorted Sets with Memory Eviction (`ZSET` + `maxmemory-policy: allkeys-lru`):**
   - Redis combines a Hash Map with a SkipList to index scores. When RAM reaches threshold limits, an LRU clock algorithm evicts idle keys while preserving score ordering across surviving keys.
3. **Time-Series Metric Aggregators (Prometheus, Datadog):**
   - Ingestion pipelines track moving window P50, P90, and P99 latencies using quantized t-digest sketches or dual-heap/dual-BST windows to fire alerting thresholds in real time.

---

## 7. 🎯 Daily Checkpoint Questions

1. **Why does a naive call to `set.Add(x)` in .NET `SortedSet<T>` fail when implementing a sliding window median, and how does the `MultisetItem` compound struct solve it?**
   *Answer:* `SortedSet<T>` enforces strict mathematical set semantics: if `x.CompareTo(y) == 0`, the new element is rejected and the set size does not increase. The `MultisetItem(long Value, int Id)` struct implements a secondary comparison on `Id`. Since each element receives a unique index or sequence ID, two items with identical numerical values never compare equal, converting `SortedSet` into a balanced multiset with zero allocations.

2. **In sliding window median with even window size $K$, why is `(leftVal + rightVal) / 2.0` dangerous if `leftVal` and `rightVal` are 32-bit integers, and how is it mitigated?**
   *Answer:* If both integers are large (e.g., $2 \times 10^9$), their sum $4 \times 10^9$ exceeds `int.MaxValue` ($2,147,483,647$), causing silent 32-bit integer wraparound to a negative number before division. Storing values as `long` or casting to `(double)` before addition guarantees that 64-bit precision prevents overflow.

3. **Compare memory consumption between a Dual-Heap with Lazy Deletion and a Dual-BST (`SortedSet`) for a stream of $10^7$ integers with window size $K = 500$.**
   *Answer:* The Dual-BST bounds memory strictly to $K = 500$ nodes ($\approx 32\text{ KB}$), immediately reclaiming memory as the window slides. The Dual-Heap with lazy deletion retains expired elements in memory until they surface at the heap root; under adversarial monotonic inputs, the heap can swell to the stream size ($10^7$ nodes, $> 80\text{ MB}$), causing severe GC pressure.

4. **In the `LruSortedSetIndex` composite container, what invariant ensures that an evicted node does not remain accessible via score range queries?**
   *Answer:* The Atomic Multi-Index Eviction Invariant: `EvictLru()` detaches the node from the Doubly-Linked List, deletes the key from the Hash Map, and removes the compound `ScoreEntry` from the `SortedSet` within the same operation, ensuring all three fabrics remain strictly synchronized.

5. **When is a Monotonic Deque superior to a Dual-BST for sliding window operations?**
   *Answer:* When the objective is tracking the sliding window **minimum or maximum**, rather than the median or arbitrary percentiles. A Monotonic Deque achieves amortized $\mathcal{O}(N)$ total time ($\mathcal{O}(1)$ per element) and $\mathcal{O}(K)$ space, whereas a Dual-BST incurs $\mathcal{O}(N \log K)$ time.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 339 (Week 49)` |
| **Title** | Week 49 — Day 339: Multi-Structure Hybrid Architecture II: Balanced BST & SortedSet + Linked List |
| **Phase / Week** | Phase 12 Advanced Sorting And Synthesis — Week 49 Cross Pattern Problem Solving Pattern |
| **Direct Prerequisite** | [day-338-multi-structure-hybrid-architecture-i-heap-hash](day-338-multi-structure-hybrid-architecture-i-heap-hash.md) |
| **Primary Concrete Artifacts** | `struct`, `SlidingWindowMedianEngine`, `LruSortedSetIndex<TKey, TValue, TScore>`, `ScoreEntry` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `struct`, `SlidingWindowMedianEngine`, `LruSortedSetIndex<TKey, TValue, TScore>`, `ScoreEntry`.
- **Prerequisite Math & Syntax Refresher:** Information-theoretic comparison lower bound ($\log_2(n!) = \Omega(n \log n)$), radix/counting sort $O(d(n + k))$, external I/O model ($O(\frac{N}{B} \log_{M/B} \frac{N}{B})$ block transfers), and cache-oblivious tall-cache bounds.
- **In Scope:** Non-comparison sorts (Counting, Radix, Bucket), external/cache-oblivious/parallel sorting, and cross-pattern production synthesis.
- **Out of Scope:** Distributed petabyte Terasort cluster orchestration.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** total-order permutation of sequence; **Interface:** `Sort(Span<T>)`, `ExternalSort(stream)`; **Representation:** contiguous buffer + histogram/prefix-count array or $k$-way merge runs; **Implementation:** LSD/MSD radix passes (base 256/65536) or parallel merge/sample sort.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: bounded key width $w$ for radix/counting sort; signed integers/floats require sign-bit flip (`key ^ int.MinValue`) for unsigned radix order. Clarify stability requirement.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Separate comparison count from RAM bandwidth and external I/O block transfers ($N/B$); note $O(n + k)$ auxiliary space for LSD radix sort.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 8 unsigned/signed 32-bit integers traced through base-16 or base-256 LSD radix counting passes. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty array, negative integers and IEEE-754 `-0.0`/`NaN` in radix sort, and all-equal keys. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Skewed bucket distribution (all keys falling into 1 bucket in Bucket Sort, degrading to $O(N^2)$) and cache-unfriendly random scatter in high-radix passes. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** LSD Radix Sort induction: after pass $d$, the array is stably sorted by its least-significant $d$ digits.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.Sort`, `System.MemoryExtensions.Sort`, `System.Linq.Enumerable.OrderBy`, `System.Threading.Tasks.Parallel`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs`
  - `src/libraries/System.Linq/src/System/Linq/OrderedEnumerable.cs` (stable merge/quicksort)
- **Runtime Guarantees, Optimizations & Limitations:** BCL `Array.Sort` is comparison-based IntroSort ($O(N \log N)$ worst-case, unstable, in-place). For large arrays of 32/64-bit integers, a 4-pass base-256 LSD Radix Sort often beats `Array.Sort` by 2–4x by eliminating branch mispredictions.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random 32/64-bit keys, Zipfian skewed keys, nearly-sorted, and all-equal keys. |
| **Scaling Sizes (`n`)** | $n \in \{10^4, 10^5, 10^6, 10^7\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `struct`, `SlidingWindowMedianEngine`, `LruSortedSetIndex<TKey, TValue, TScore>`, `ScoreEntry` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use 8-bit or 11-bit radix passes with `stackalloc int[256]` histograms, ping-pong two buffers to avoid extra copies, and parallelize run generation across CPU cores.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
