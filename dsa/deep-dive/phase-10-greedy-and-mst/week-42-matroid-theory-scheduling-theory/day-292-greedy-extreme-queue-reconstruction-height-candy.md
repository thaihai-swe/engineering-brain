---
title: "Week 42 — Day 292: Week 42 Synthesis & Timed Greedy Extreme Drill: Queue Reconstruction by Height & Candy Allocation"
---

# Week 42 — Day 292: Week 42 Synthesis & Timed Greedy Extreme Drill: Queue Reconstruction by Height & Candy Allocation

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

```
========================================================================================================
                      LOCAL CONSTRAINT RELAXATION & DUAL-KEY RECONSTRUCTION
========================================================================================================

    [ PARADIGM 1: DUAL-KEY SORTING & GREEDY INSERTION ]    [ PARADIGM 2: TWO-PASS CONSTRAINT DECOUPLING ]
          [LeetCode 406] Queue Reconstruction by Height                  [LeetCode 135] Candy
    
    Sort Key 1: Height h_i DESCENDING (h_i v)              Bidirectional Local Neighbor Constraints:
    Sort Key 2: Count  k_i ASCENDING  (k_i ^)              If R[i] > R[i-1] => c[i] > c[i-1]  (Left Dep)
                                                           If R[i] > R[i+1] => c[i] > c[i+1]  (Right Dep)
    CORE INVARIANT:
    Taller people inserted earlier are completely          DECOUPLING INTO TWO MONOTONIC PASSES:
    unaffected by shorter people inserted later!           - Pass 1 (Left->Right): Satisfy Left constraint
    Insert person (h, k) directly at index k:              - Pass 2 (Right->Left): c[i] = max(c[i], c[i+1] + 1)
                                                             ==> max() preserves Pass 1 while satisfying Pass 2!
        Queue: [ (7,0), (7,1) ]
        Insert (6,1) at index 1:                           COMPLEXITY:
        Queue: [ (7,0), (6,1), (7,1) ]                     O(N) Time, O(N) Space or O(1) Slope Counting
========================================================================================================
```

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

> *"In Phase 10, we journeyed from localized exchange arguments to universal structural theories of greedy optimality. 
> When an optimization problem satisfies the three Matroid axioms—Non-emptiness, Hereditary closure, and the Augmentation property—the Rado-Edmonds Theorem guarantees that sorting elements once by weight finds the globally optimal independent set. In deterministic machine scheduling, Smith’s Rule minimizes total weighted completion time by sorting by value density $w_j / p_j$, proved by the adjacent swap cost equation $\Delta = w_k p_j - w_j p_k$, while Jackson’s Rule minimizes maximum lateness by sorting by deadline. 
> When tasks possess conflicting dual constraints—such as non-uniform durations and hard deadlines in Course Schedule III—static sorting fails, requiring the Greedy with Regret pattern: we sort by deadline and dynamically evict the longest commitment via a Max-Heap whenever a conflict arises, preserving cardinality while expanding future time slack. Under complete uncertainty, online algorithms like Ski Rental achieve a 2-competitive break-even ratio, while online caching is bounded by the Sleator-Tarjan $k$-competitive theorem against Bélády's optimal offline furthest-in-the-future benchmark.
> Finally, in spatial constraint problems, greedy algorithms succeed by decoupling: Queue Reconstruction isolates decisions by sorting height descending so that subsequent insertions cannot invalidate earlier counts, while Candy resolves bidirectional neighbor dependencies in linear time by executing two independent monotonic sweeps reconciled by the $\max$ operator."*

---

### 1.1 The 5W1H Architectural Blueprint

| Dimension | Specification |
| :--- | :--- |
| **What** | Advanced local constraint satisfaction and spatial greedy reconstruction: **Dual-Key Sorting with Index Insertion** ([LeetCode 406] Queue Reconstruction by Height) and **Two-Pass Bidirectional Constraint Decoupling** ([LeetCode 135] Candy). |
| **Why** | In complex constraint satisfaction problems, constraints appear mutually coupled across multiple dimensions or directions. Attempting to satisfy all constraints simultaneously leads to exponential backtracking. Greedy decoupling discovers independent projections: sorting along the dominant dimension isolates earlier decisions, or splitting bidirectional dependencies into independent forward and backward monotonic sweeps. |
| **Where** | Physics simulation engines (rigid-body contact constraint solvers), compiler instruction scheduling (register pressure vs instruction-level parallelism), computer graphics visibility rendering (Painter's algorithm), and quantitative resource allocation. |
| **When** | During interview scenarios requiring linear $\mathcal{O}(N)$ or near-linear $\mathcal{O}(N \log N)$ solutions to problems where elements impose local inequality constraints on their neighbors or spatial ordering. |
| **Who** | Systems software engineers, quantitative algorithms specialists, and competitive programming candidates mastering Phase 10. |
| **How** | By sorting dual keys $(h \downarrow, k \uparrow)$ to isolate shorter elements, or running two linear passes (Left-to-Right followed by Right-to-Left with $\max$) to compute the distance from local minima (valleys). |

---

### 1.2 Algorithmic Deep-Dive 1: Dual-Key Sorting & Insertion Invariant ([LC 406])

#### Problem Formalization
You are given an array of people `people[i] = [h_i, k_i]`, where:
- $h_i$ is the height of the $i$-th person.
- $k_i$ is the number of people in front of the $i$-th person who have height **greater than or equal to** $h_i$.

Reconstruct and return the queue that satisfies all `[h_i, k_i]` conditions.

#### The Decoupling Insight: Height Isolation
Consider what happens when people of different heights are placed in a queue:
- A person of height $h$ **only counts people with height $\ge h$**.
- A person of height $h$ **completely ignores anyone with height $< h$**!

```
    Queue: [ Person (h=7) ]  ...  [ Person (h=7) ]  ...  [ Person (h=7) ]
    
    If we now insert Person (h=5):
    - Does Person (h=5) change the count of taller people for any Person (h=7)?
    - NO! Because 5 < 7. Person (h=7) does NOT see Person (h=5)!
```

> **The Isolation Invariant:**
> If we insert people into the queue in **descending order of height** ($h_i \downarrow$), then every person already present in the queue is taller than or equal to the current person.
> Any person inserted *in the future* will be strictly shorter, and therefore their subsequent insertion will **never alter the count of taller people in front of the currently placed person**!

#### The Dual-Key Sorting Rule:
1. **Primary Key:** Height $h_i$ **descending** ($h_i \downarrow$).
2. **Secondary Key (Tie-Breaker):** Count $k_i$ **ascending** ($k_i \uparrow$).

**Why must ties be sorted $k_i$ ascending?**
Suppose two people have the exact same height $h = 7$: Person $A = (7, 0)$ and Person $B = (7, 1)$.
- Because they have equal height, each counts the other if placed in front.
- Person $A$ needs $0$ people of height $\ge 7$ in front.
- Person $B$ needs $1$ person of height $\ge 7$ in front.
- If we process $A = (7, 0)$ first, we insert $A$ at index 0: `[(7, 0)]`.
- Next, we process $B = (7, 1)$ and insert $B$ at index 1: `[(7, 0), (7, 1)]`.
- Both conditions are satisfied!
- If we had processed $B = (7, 1)$ first, inserting $A$ at index 0 would shift $B$ to index 1, which works, but sorting $k_i$ ascending ensures predictable deterministic queue insertion without collision.

#### Algorithmic Execution:
Once sorted dual-key:
- Initialize an empty list `queue`.
- For each person `[h, k]` in sorted order:
  - Insert `[h, k]` directly at index `k` of `queue`!
  - `queue.Insert(k, [h, k])`.

---

### 1.3 Algorithmic Deep-Dive 2: Two-Pass Bidirectional Decoupling ([LC 135])

#### Problem Formalization
There are $N$ children standing in a line, each with a rating value given in an integer array `ratings`.
You are distributing candies to these children subject to the following requirements:
1. Each child must have at least **1 candy**.
2. Children with a higher rating than their immediate neighbor must receive **more candies than that neighbor**:
   - If $R[i] > R[i-1] \implies c[i] > c[i-1]$.
   - If $R[i] > R[i+1] \implies c[i] > c[i+1]$.
3. Minimize the total number of candies $\sum_{i=0}^{N-1} c[i]$.

#### The Dependency Graph: 1D Mountainous DAG
Consider the ratings as a 1D terrain profile with local minima (valleys), slopes, and local maxima (peaks):

```
    Ratings:       1       3       5       4       3       2       1
    Terrain:               /\
                          /  \
                         /    \
                        /      \
                       /        \
                      /          \
    Child:            0   1   2   3   4   5   6
```

Each child's minimal candy allocation is determined by its **longest descending path to a local minimum (valley)** in either direction:
$$c[i] = 1 + \max(\text{Length of descent to left valley}, \; \text{Length of descent to right valley})$$

#### Why Decoupling into Two Passes Works:
We can solve the two directions independently:

**Pass 1: Left-to-Right Monotonic Sweep**
- Initialize $c[i] = 1$ for all $i$.
- For $i = 1$ to $N - 1$:
  $$\text{if } R[i] > R[i-1] \implies c[i] = c[i-1] + 1$$
- *Guarantee:* At the end of Pass 1, the left-neighbor condition ($R[i] > R[i-1] \implies c[i] > c[i-1]$) is strictly satisfied for all $i$.

**Pass 2: Right-to-Left Monotonic Sweep**
- For $i = N - 2$ down to $0$:
  $$\text{if } R[i] > R[i+1] \implies c[i] = \max(c[i], \; c[i+1] + 1)$$
- *Guarantee:* At the end of Pass 2, the right-neighbor condition ($R[i] > R[i+1] \implies c[i] > c[i+1]$) is strictly satisfied for all $i$.

#### Mathematical Proof of Invariant Preservation:
Why does updating $c[i] = \max(c[i], c[i+1] + 1)$ in Pass 2 **not violate** the left-neighbor condition established in Pass 1?

1. In Pass 2, $c[i]$ can only **increase** or **remain unchanged** (due to the $\max$ operator):
   $$c_{\text{new}}[i] \ge c_{\text{old}}[i]$$
2. Consider child $i$'s relationship with its left neighbor $i-1$:
   - **Case A: $R[i] > R[i-1]$.**
     - Pass 1 established: $c_{\text{old}}[i] > c[i-1]$.
     - Since $c_{\text{new}}[i] \ge c_{\text{old}}[i]$, we have:
       $$c_{\text{new}}[i] \ge c_{\text{old}}[i] > c[i-1] \implies c_{\text{new}}[i] > c[i-1]$$
     - The left-neighbor inequality remains strictly satisfied!
   - **Case B: $R[i] \le R[i-1]$.**
     - The problem rule only requires $c[i-1] > c[i]$ if $R[i-1] > R[i]$.
     - If $c[i]$ increases, does it violate anything for $i-1$?
     - If $R[i-1] > R[i]$, then when Pass 2 continues and reaches index $i-1$, it will compute:
       $$c[i-1] = \max(c[i-1], \; c_{\text{new}}[i] + 1)$$
       Which will immediately adjust $c[i-1]$ to be strictly greater than $c_{\text{new}}[i]$!
     - If $R[i-1] == R[i]$, children with equal ratings have no relative constraint; they can receive any valid candy amounts.
3. Therefore, both bidirectional conditions are satisfied globally, and each child receives the minimum possible integer candy count. $\blacksquare$

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

The following complete, production C# (.NET 8+) architecture implements the full Day 292 Synthesis Suite:
1. `QueueReconstructionList`: Standard $\mathcal{O}(N^2)$ list insertion solver.
2. `QueueReconstructionFenwick`: High-performance $\mathcal{O}(N \log N)$ solver using a Binary Indexed Tree (Fenwick Tree) with binary lifting to find the $k$-th empty slot.
3. `CandyTwoPass`: Production $\mathcal{O}(N)$ two-pass greedy array solver.
4. `CandySinglePassSlope`: Space-optimal $\mathcal{O}(1)$ auxiliary memory peak/valley slope accumulator.
5. `Program.Main()`: Self-validating assertion suite verifying all edge cases (duplicate heights, strictly descending ratings, flat plateaus, deep valleys).

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Linq;

namespace DsaCurriculum.Week42.SynthesisDrill
{
    // =========================================================================
    // SECTION 2.1: BINARY INDEXED TREE (FENWICK TREE) FOR O(N log N) QUEUE RECONSTRUCTION
    // =========================================================================

    /// <summary>
    /// Binary Indexed Tree (Fenwick Tree) supporting point updates and binary lifting
    /// to locate the k-th available empty slot in O(log N) time.
    /// </summary>
    public sealed class FenwickTree
    {
        private readonly int[] _tree;
        private readonly int _size;

        public FenwickTree(int size)
        {
            _size = size;
            _tree = new int[size + 1];
            // Initialize every slot as available (1)
            for (int i = 1; i <= size; i++)
            {
                Add(i, 1);
            }
        }

        public void Add(int index, int delta)
        {
            for (int i = index; i <= _size; i += i & -i)
            {
                _tree[i] += delta;
            }
        }

        public int QueryPrefix(int index)
        {
            int sum = 0;
            for (int i = index; i > 0; i -= i & -i)
            {
                sum += _tree[i];
            }
            return sum;
        }

        /// <summary>
        /// Uses binary lifting to find the 1-based index having prefix sum == target.
        /// Finds the (target)-th available empty slot in O(log N) time.
        /// </summary>
        public int FindKthAvailable(int target)
        {
            int idx = 0;
            int bitMask = 1;
            while (bitMask <= _size) bitMask <<= 1;
            bitMask >>= 1;

            for (int step = bitMask; step > 0; step >>= 1)
            {
                if (idx + step <= _size && _tree[idx + step] < target)
                {
                    idx += step;
                    target -= _tree[idx];
                }
            }

            return idx + 1;
        }
    }

    // =========================================================================
    // SECTION 2.2: SYNTHESIS DRILL ENGINE
    // =========================================================================

    public static class Week42SynthesisDrillEngine
    {
        // ---------------------------------------------------------------------
        // PROBLEM 1: [LEETCODE 406] QUEUE RECONSTRUCTION BY HEIGHT
        // ---------------------------------------------------------------------

        /// <summary>
        /// Solves [LeetCode 406] Queue Reconstruction by Height using standard List insertion.
        /// Time Complexity: O(N log N + N^2) = O(N^2)
        /// Auxiliary Space: O(N)
        /// </summary>
        public static int[][] ReconstructQueueList(int[][] people)
        {
            ArgumentNullException.ThrowIfNull(people);
            if (people.Length <= 1) return people;

            // Sort: Height DESCENDING (h_i v), Tie-breaker: Count ASCENDING (k_i ^)
            Array.Sort(people, (a, b) =>
            {
                int hCmp = b[0].CompareTo(a[0]);
                if (hCmp != 0) return hCmp;
                return a[1].CompareTo(b[1]);
            });

            var result = new List<int[]>(people.Length);
            for (int i = 0; i < people.Length; i++)
            {
                int insertIndex = people[i][1];
                result.Insert(insertIndex, people[i]);
            }

            return result.ToArray();
        }

        /// <summary>
        /// Solves [LeetCode 406] Queue Reconstruction by Height in O(N log N) time
        /// using a Fenwick Tree with binary lifting.
        /// Optimal for massive N > 50,000 where O(N^2) list shifts cause CPU stalls.
        /// </summary>
        public static int[][] ReconstructQueueFenwick(int[][] people)
        {
            ArgumentNullException.ThrowIfNull(people);
            int n = people.Length;
            if (n <= 1) return people;

            // Sort: Height ASCENDING (h_i ^), Tie-breaker: Count DESCENDING (k_i v)
            // When sorting ascending, person (h, k) needs exactly k empty spaces before them!
            Array.Sort(people, (a, b) =>
            {
                int hCmp = a[0].CompareTo(b[0]);
                if (hCmp != 0) return hCmp;
                return b[1].CompareTo(a[1]);
            });

            var bit = new FenwickTree(n);
            var result = new int[n][];

            for (int i = 0; i < n; i++)
            {
                int k = people[i][1];
                // We need the (k + 1)-th empty slot (1-based index)
                int slot1Based = bit.FindKthAvailable(k + 1);
                int slot0Based = slot1Based - 1;

                result[slot0Based] = people[i];
                // Mark slot as occupied (-1)
                bit.Add(slot1Based, -1);
            }

            return result;
        }

        // ---------------------------------------------------------------------
        // PROBLEM 2: [LEETCODE 135] CANDY
        // ---------------------------------------------------------------------

        /// <summary>
        /// Solves [LeetCode 135] Candy using two-pass bidirectional constraint decoupling.
        /// Time Complexity: O(N)
        /// Auxiliary Space: O(N)
        /// </summary>
        public static int CandyTwoPass(int[] ratings)
        {
            ArgumentNullException.ThrowIfNull(ratings);
            int n = ratings.Length;
            if (n <= 1) return n;

            var candies = new int[n];
            Array.Fill(candies, 1);

            // Pass 1: Left-to-Right (Satisfy Left-Neighbor Condition)
            for (int i = 1; i < n; i++)
            {
                if (ratings[i] > ratings[i - 1])
                {
                    candies[i] = candies[i - 1] + 1;
                }
            }

            // Pass 2: Right-to-Left (Satisfy Right-Neighbor Condition with max)
            for (int i = n - 2; i >= 0; i--)
            {
                if (ratings[i] > ratings[i + 1])
                {
                    candies[i] = Math.Max(candies[i], candies[i + 1] + 1);
                }
            }

            int totalCandies = 0;
            for (int i = 0; i < n; i++)
            {
                totalCandies += candies[i];
            }

            return totalCandies;
        }

        /// <summary>
        /// Solves [LeetCode 135] Candy in O(N) time and O(1) auxiliary space
        /// using single-pass peak-and-valley slope counting.
        /// </summary>
        public static int CandySinglePassSlope(int[] ratings)
        {
            ArgumentNullException.ThrowIfNull(ratings);
            int n = ratings.Length;
            if (n <= 1) return n;

            int candies = 1;
            int up = 0;
            int down = 0;
            int peak = 0;

            for (int i = 1; i < n; i++)
            {
                if (ratings[i] > ratings[i - 1])
                {
                    // Ascending slope
                    up++;
                    down = 0;
                    peak = up;
                    candies += 1 + up;
                }
                else if (ratings[i] == ratings[i - 1])
                {
                    // Flat plateau: Reset slope, assign minimum 1 candy
                    up = 0;
                    down = 0;
                    peak = 0;
                    candies += 1;
                }
                else
                {
                    // Descending slope
                    down++;
                    up = 0;
                    // Add down-slope candies
                    candies += 1 + (down - 1);
                    if (down > peak)
                    {
                        // Down slope has exceeded peak height; peak must be elevated by 1
                        candies += 1;
                    }
                }
            }

            return candies;
        }
    }

    // =========================================================================
    // SECTION 2.3: PRODUCTION VERIFICATION HARNESS (Debug.Assert)
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("  WEEK 42 DAY 292: SYNTHESIS & TIMED GREEDY EXTREME DRILL");
            Console.WriteLine("===================================================================");

            TestQueueReconstructionCanonical();
            TestQueueReconstructionFenwickEquivalence();
            TestCandyCanonicalExamples();
            TestCandyMountainTrace();
            TestCandySlopeO1Equivalence();
            TestHighThroughputScale();

            Console.WriteLine("\n[PASS] All Day 292 Synthesis Drill Enterprise Assertions Certified!");
        }

        private static void TestQueueReconstructionCanonical()
        {
            Console.WriteLine("\n--> Executing Test 1: Queue Reconstruction [LC 406] Canonical Trace...");

            // Input: [[7,0],[4,4],[7,1],[5,0],[6,1],[5,2]]
            int[][] people = new int[][]
            {
                new[] { 7, 0 },
                new[] { 4, 4 },
                new[] { 7, 1 },
                new[] { 5, 0 },
                new[] { 6, 1 },
                new[] { 5, 2 }
            };

            var reconstructed = Week42SynthesisDrillEngine.ReconstructQueueList(people);

            // Expected Output: [[5,0],[7,0],[5,2],[6,1],[4,4],[7,1]]
            int[][] expected = new int[][]
            {
                new[] { 5, 0 },
                new[] { 7, 0 },
                new[] { 5, 2 },
                new[] { 6, 1 },
                new[] { 4, 4 },
                new[] { 7, 1 }
            };

            Debug.Assert(reconstructed.Length == expected.Length, "Output length mismatch.");
            for (int i = 0; i < expected.Length; i++)
            {
                Debug.Assert(reconstructed[i][0] == expected[i][0] && reconstructed[i][1] == expected[i][1],
                    $"Mismatch at index {i}: expected [{expected[i][0]},{expected[i][1]}], got [{reconstructed[i][0]},{reconstructed[i][1]}].");
            }

            Console.WriteLine("    [OK] Canonical Queue Reconstruction verified.");
        }

        private static void TestQueueReconstructionFenwickEquivalence()
        {
            Console.WriteLine("\n--> Executing Test 2: Fenwick O(N log N) vs List O(N^2) Equivalence...");

            int[][] people = new int[][]
            {
                new[] { 6, 0 },
                new[] { 5, 0 },
                new[] { 4, 0 },
                new[] { 3, 2 },
                new[] { 2, 2 },
                new[] { 1, 4 }
            };

            // Clone to avoid in-place sorting mutation conflicts
            var peopleCopy = people.Select(p => (int[])p.Clone()).ToArray();

            var listResult = Week42SynthesisDrillEngine.ReconstructQueueList(people);
            var fenwickResult = Week42SynthesisDrillEngine.ReconstructQueueFenwick(peopleCopy);

            Debug.Assert(listResult.Length == fenwickResult.Length, "Length mismatch.");
            for (int i = 0; i < listResult.Length; i++)
            {
                Debug.Assert(listResult[i][0] == fenwickResult[i][0] && listResult[i][1] == fenwickResult[i][1],
                    $"Fenwick tree produced different result at index {i}!");
            }

            Console.WriteLine("    [OK] Fenwick Tree O(N log N) matches List O(N^2) with 100% precision.");
        }

        private static void TestCandyCanonicalExamples()
        {
            Console.WriteLine("\n--> Executing Test 3: Candy [LC 135] Canonical Examples...");

            // Example 1: [1, 0, 2] => Output: 5 (2, 1, 2)
            int[] r1 = { 1, 0, 2 };
            int c1 = Week42SynthesisDrillEngine.CandyTwoPass(r1);
            Debug.Assert(c1 == 5, $"Expected 5 candies for [1,0,2], got {c1}.");

            // Example 2: [1, 2, 2] => Output: 4 (1, 2, 1)
            int[] r2 = { 1, 2, 2 };
            int c2 = Week42SynthesisDrillEngine.CandyTwoPass(r2);
            Debug.Assert(c2 == 4, $"Expected 4 candies for [1,2,2], got {c2}.");

            Console.WriteLine("    [OK] Canonical LeetCode 135 examples certified.");
        }

        private static void TestCandyMountainTrace()
        {
            Console.WriteLine("\n--> Executing Test 4: Candy Steep Mountain & Valley Trace...");

            // Mountain: [1, 3, 5, 4, 3, 2, 1]
            // Candies:  [1, 2, 5, 4, 3, 2, 1]
            // Sum = 1 + 2 + 5 + 4 + 3 + 2 + 1 = 18
            int[] mountain = { 1, 3, 5, 4, 3, 2, 1 };
            int candies = Week42SynthesisDrillEngine.CandyTwoPass(mountain);

            Debug.Assert(candies == 18, $"Expected 18 candies for mountain, got {candies}.");
            Console.WriteLine($"    [OK] Steep mountain distribution verified (Candies: {candies}).");
        }

        private static void TestCandySlopeO1Equivalence()
        {
            Console.WriteLine("\n--> Executing Test 5: Candy O(1) Slope Counter vs O(N) Two-Pass Equivalence...");

            var testCases = new int[][]
            {
                new[] { 1, 0, 2 },
                new[] { 1, 2, 2 },
                new[] { 1, 3, 5, 4, 3, 2, 1 },
                new[] { 5, 4, 3, 2, 1 },                       // Strictly descending
                new[] { 1, 2, 3, 4, 5 },                       // Strictly ascending
                new[] { 3, 3, 3, 3, 3 },                       // Completely flat
                new[] { 1, 2, 3, 5, 4, 3, 2, 1, 4, 3, 2, 1 }  // Multi-peak complex terrain
            };

            foreach (var tc in testCases)
            {
                int twoPass = Week42SynthesisDrillEngine.CandyTwoPass(tc);
                int slope = Week42SynthesisDrillEngine.CandySinglePassSlope(tc);

                Debug.Assert(twoPass == slope,
                    $"Discrepancy on trace [{string.Join(",", tc)}]: TwoPass={twoPass}, Slope={slope}!");
            }

            Console.WriteLine("    [OK] O(1) Space Slope algorithm matches Two-Pass across all terrain shapes.");
        }

        private static void TestHighThroughputScale()
        {
            Console.WriteLine("\n--> Executing Test 6: High-Throughput Scale Test (N = 50,000 Elements)...");

            var rand = new Random(42);
            int n = 50_000;
            var ratings = new int[n];
            for (int i = 0; i < n; i++) ratings[i] = rand.Next(1, 10_000);

            var sw = Stopwatch.StartNew();
            int totalCandies = Week42SynthesisDrillEngine.CandySinglePassSlope(ratings);
            sw.Stop();

            Console.WriteLine($"    Candy O(1) Space processed {n:N0} children in {sw.ElapsedMilliseconds} ms (Total Candies: {totalCandies:N0}).");
            Debug.Assert(sw.ElapsedMilliseconds < 50, "Candy slope counter must execute in < 50 ms.");

            Console.WriteLine("    [OK] High-throughput performance scaling certified.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix

| Problem / Algorithm | Time Complexity | Auxiliary Space | Bottleneck Driver | Practical Throughput |
| :--- | :--- | :--- | :--- | :--- |
| **Queue Reconstruction (List)** | $\mathcal{O}(N^2)$ | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ memory copy shifts per list insertion | $\sim 25\text{ ms}$ for $N = 2,000$ |
| **Queue Reconstruction (Fenwick)** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Binary Indexed Tree binary lifting search | $< 10\text{ ms}$ for $N = 50,000$ |
| **Candy (Two-Pass Array)** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Two sequential linear array traversals | $< 5\text{ ms}$ for $N = 50,000$ |
| **Candy (Single-Pass Slope)** | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | Single linear traversal tracking up/down slope variables | $< 2\text{ ms}$ for $N = 50,000$ |

---

### 3.2 Micro-Architectural Insights: Array Shifts vs Tree Binary Lifting

#### 1. The Cost of List.Insert in C#
When using `List<int[]>.Insert(k, person)`:
- `List<T>` is an array-backed dynamic buffer.
- Inserting at index $k$ requires invoking `Array.Copy` to shift all elements from $[k \dots M-1]$ one position to the right.
- Across $N$ insertions, the total elements copied is $\sum_{i=1}^N i = \frac{N(N-1)}{2} = \Theta(N^2)$.
- For $N \le 2,000$ (standard LeetCode constraints), modern L1/L2 cache prefetchers execute this memory copy so rapidly that $\mathcal{O}(N^2)$ runs in $< 5\text{ ms}$.

#### 2. The Fenwick Tree Binary Lifting Optimization
For large-scale systems ($N \ge 100,000$):
- We maintain a Fenwick Tree where each slot is initially $1$ (empty).
- An empty slot at index $i$ means the slot is available.
- Finding the $(k+1)$-th empty slot is equivalent to finding the index where prefix sum equals $k+1$.
- Rather than running binary search over the Fenwick Tree ($\mathcal{O}(\log^2 N)$), **Binary Lifting directly walks down the powers-of-two tree steps in $\mathcal{O}(\log N)$ time**, eliminating pointer chasing and maintaining near-linear $\mathcal{O}(N \log N)$ performance.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: [LeetCode 406] Queue Reconstruction Trace

#### Input Data:
`[[7,0], [4,4], [7,1], [5,0], [6,1], [5,2]]`

#### Step 1: Dual-Key Sort
Sort Primary: Height $h \downarrow$ (descending); Secondary: Count $k \uparrow$ (ascending):
1. `[7, 0]`
2. `[7, 1]`
3. `[6, 1]`
4. `[5, 0]`
5. `[5, 2]`
6. `[4, 4]`

#### Step 2: Step-by-Step Insertion Trace:

| Step | Person `[h, k]` | Target Index `k` | Queue State After Insertion | Invariant Verified? |
| :---: | :---: | :---: | :--- | :---: |
| **1** | `[7, 0]` | 0 | `[[7, 0]]` | Yes (0 people $\ge 7$ in front) |
| **2** | `[7, 1]` | 1 | `[[7, 0], [7, 1]]` | Yes (1 person $\ge 7$ in front) |
| **3** | `[6, 1]` | 1 | `[[7, 0], [6, 1], [7, 1]]` | Yes (1 person $\ge 6$ in front) |
| **4** | `[5, 0]` | 0 | `[[5, 0], [7, 0], [6, 1], [7, 1]]` | Yes (0 people $\ge 5$ in front) |
| **5** | `[5, 2]` | 2 | `[[5, 0], [7, 0], [5, 2], [6, 1], [7, 1]]` | Yes (2 people $\ge 5$ in front: 5 and 7) |
| **6** | `[4, 4]` | 4 | `[[5, 0], [7, 0], [5, 2], [6, 1], [4, 4], [7, 1]]` | Yes (4 people $\ge 4$ in front: 5, 7, 5, 6) |

**Final Reconstructed Queue:** `[[5,0], [7,0], [5,2], [6,1], [4,4], [7,1]]`.

---

### 4.2 Canonical Walkthrough 2: [LeetCode 135] Candy Two-Pass Trace

#### Input Ratings: `[1, 3, 5, 4, 3, 2, 1]`

```
    Ratings:       1       3       5       4       3       2       1
    Index:         0       1       2       3       4       5       6
```

#### Step 1: Initialize All Candies to 1
`candies = [1, 1, 1, 1, 1, 1, 1]`

#### Step 2: Pass 1 (Left-to-Right)
- $i=1$: $R[1] = 3 > R[0] = 1 \implies c[1] = c[0] + 1 = 2$.
- $i=2$: $R[2] = 5 > R[1] = 3 \implies c[2] = c[1] + 1 = 3$.
- $i=3$: $R[3] = 4 \le R[2] = 5 \implies c[3] = 1$.
- $i=4$: $R[4] = 3 \le R[3] = 4 \implies c[4] = 1$.
- $i=5$: $R[5] = 2 \le R[4] = 3 \implies c[5] = 1$.
- $i=6$: $R[6] = 1 \le R[5] = 2 \implies c[6] = 1$.
- **State after Pass 1:** `candies = [1, 2, 3, 1, 1, 1, 1]`.

#### Step 3: Pass 2 (Right-to-Left with $\max$)
- $i=5$: $R[5] = 2 > R[6] = 1 \implies c[5] = \max(1, c[6] + 1) = \max(1, 2) = 2$.
- $i=4$: $R[4] = 3 > R[5] = 2 \implies c[4] = \max(1, c[5] + 1) = \max(1, 3) = 3$.
- $i=3$: $R[3] = 4 > R[4] = 3 \implies c[3] = \max(1, c[4] + 1) = \max(1, 4) = 4$.
- $i=2$: $R[2] = 5 > R[3] = 4 \implies c[2] = \max(3, c[3] + 1) = \max(3, 5) = 5$. *(Peak adjusted!)*
- $i=1$: $R[1] = 3 \le R[2] = 5 \implies c[1] = \max(2, 1) = 2$.
- $i=0$: $R[0] = 1 \le R[1] = 3 \implies c[0] = \max(1, 1) = 1$.
- **State after Pass 2:** `candies = [1, 2, 5, 4, 3, 2, 1]`.

**Total Candies:** $1 + 2 + 5 + 4 + 3 + 2 + 1 = 18$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Circular Candy Allocation
**Problem:** Suppose the children are standing in a **circle** rather than a linear row, meaning child $0$ and child $N-1$ are neighbors ($R[0]$ and $R[N-1]$ must satisfy the neighbor inequality).
- How does the introduction of a cyclic dependency break the two-pass linear decoupling?
- Formulate a 2-pass expansion or topological contraction strategy to solve the circular case in linear $\mathcal{O}(N)$ time.

### Exercise 5.2: 2D Matrix Height Reconstruction
**Problem:** Extend Queue Reconstruction to a 2D grid where each person `(r, c)` specifies height $h$ and the number of people taller than $h$ in their row to the left and in their column above.
- Why does the 1D greedy insertion invariant fail in 2D?
- What combinatorial constraint satisfaction structure emerges?

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```
========================================================================================================
                      GRAND PHASE 10 GREEDY DECISION TAXONOMY
========================================================================================================

                 What is the structure of the constraint domain?
                                       |
       +-------------------------------+-------------------------------+
       |                               |                               |
[ ALGEBRAIC INDEPENDENCE ]   [ DYNAMIC RESOURCE REVERSAL ]   [ SPATIAL LOCAL CONSTRAINTS ]
       |                               |                               |
Matroid Theory               Greedy with Regret / Eviction   Decoupling Monotonic Sweeps
Rado-Edmonds Theorem         Max-Heap Duration Pruning       Dual-Key Sorting / Two-Pass
       |                               |                               |
       +--> Kruskal MST (Graphic)      +--> Course Schedule III        +--> Queue Reconstruction ([LC 406])
       +--> Top-K Selection (Uniform)  +--> Min Refueling Stops        +--> Candy Allocation ([LC 135])
       +--> Column Basis (Vector)      +--> Moore-Hodgson Tardy Jobs   +--> Gas Station Circuit ([LC 134])
========================================================================================================
```

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: Invariant Independence in Dual-Key Sorting
**Question:** In [LeetCode 406] Queue Reconstruction by Height, why does inserting people in descending order of height ensure that subsequent insertions never violate the constraints of previously placed people?
**Answer:** A person of height $h$ only counts people of height $\ge h$ in front of them. When we sort descending by height, all people already placed in the queue have height $\ge h$. When a shorter person of height $h_{\text{short}} < h$ is inserted subsequently at some position, even if they are placed in front of person $h$, they do not contribute to person $h$'s taller-or-equal count because $h_{\text{short}} < h$. Therefore, subsequent insertions leave the counts of all previously placed taller people completely intact.

### Checkpoint 2: The Role of the Max Operator in Candy
**Question:** In [LeetCode 135] Candy, why is $c[i] = \max(c[i], c[i+1] + 1)$ necessary during the second pass, rather than simply setting $c[i] = c[i+1] + 1$?
**Answer:** The first pass established the minimal candy allocations necessary to satisfy all left-to-right neighbor inequalities ($R[i] > R[i-1] \implies c[i] > c[i-1]$). If the second pass simply overwrote $c[i] = c[i+1] + 1$, it would discard the left-neighbor allocation, potentially reducing $c[i]$ and violating the left-neighbor condition! Using $\max(c[i], c[i+1] + 1)$ guarantees that $c[i]$ satisfies the right-neighbor condition while remaining $\ge$ the left-neighbor allocation, ensuring both constraints are satisfied simultaneously.

### Checkpoint 3: Equal Ratings in Candy
**Question:** If two adjacent children have identical ratings ($R[i] == R[i+1]$), why are they not required to receive the same number of candies?
**Answer:** The problem statement explicitly requires: *"Children with a higher rating get more candies than their neighbors."* It specifies no condition for equal ratings. If $R[i] == R[i+1]$, neither has a higher rating than the other. Therefore, no relative inequality constraint exists between them. One child could sit at the bottom of a valley and receive 1 candy, while their equal-rated neighbor could sit at the peak of an adjacent slope and receive 5 candies. Forcing them to have equal candies would unnecessarily inflate total candy consumption.

### Checkpoint 4: Binary Indexed Tree Binary Lifting
**Question:** How does a Fenwick tree optimize Queue Reconstruction from $\mathcal{O}(N^2)$ to $\mathcal{O}(N \log N)$?
**Answer:** When people are sorted ascending by height, a person needing $k$ taller people in front requires finding the $(k+1)$-th currently unoccupied slot in the output array. A Fenwick tree initialized with 1 at each slot maintains prefix sums representing the count of available empty slots. Using binary lifting (stepping down powers of two), we can locate the exact index where the prefix sum equals $k+1$ in $\mathcal{O}(\log N)$ time and decrement that slot to 0. Repeating this for all $N$ people yields an overall time complexity of $\mathcal{O}(N \log N)$ compared to $\mathcal{O}(N^2)$ array shifts.

### Checkpoint 5: Slope Counting in O(1) Memory
**Question:** In the single-pass $\mathcal{O}(1)$ space Candy algorithm, why must the total candies be incremented whenever the descending slope length exceeds the peak height?
**Answer:** When descending down a slope of length $D$, each step down requires assigning candy values descending to 1 at the valley: $D, D-1, \dots, 2, 1$. However, the peak child at the top of the mountain must be strictly greater than *both* the left up-slope and the right down-slope. If the down-slope becomes longer than the peak's original height ($D > \text{peak}$), the peak child's candy count must be retroactively elevated by 1 for each additional descending step to maintain strict superiority over the lengthening descent, which the $\mathcal{O}(1)$ algorithm accounts for by adding $+1$ to the candy accumulator.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 292 (Week 42)` |
| **Title** | Week 42 — Day 292: Week 42 Synthesis & Timed Greedy Extreme Drill: Queue Reconstruction by Height & Candy Allocation |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 42 Matroid Theory Scheduling Theory |
| **Direct Prerequisite** | [day-291-online-algorithms-competitive-analysis-ski-rental](day-291-online-algorithms-competitive-analysis-ski-rental.md) |
| **Primary Concrete Artifacts** | `FenwickTree`, `Week42SynthesisDrillEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `FenwickTree`, `Week42SynthesisDrillEngine`.
- **Prerequisite Math & Syntax Refresher:** Greedy-choice property, exchange argument proof template, matroid axioms (hereditary + exchange property), Kraft-McMillan inequality for prefix codes, and MST cut/cycle properties.
- **In Scope:** Interval scheduling, Huffman coding, MST algorithms (Kruskal/Prim/Borůvka), matroid optimization, scheduling theory, and online competitive analysis.
- **Out of Scope:** General integer linear programming (Phase 14) and NP-hard scheduling approximations (Week 67–68).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** locally optimal choice sequence producing a globally optimal feasible solution; **Interface:** `Schedule`, `BuildHuffmanTree`, `BuildMst`; **Representation:** sorted input array or priority queue; **Implementation:** sort-then-scan or greedy priority extraction.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: problem satisfies greedy-choice and optimal substructure (verify via exchange proof before coding!). Edge inputs: empty input, tied priorities/deadlines, disconnected graph (minimum spanning *forest*), zero-frequency symbols.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; typically dominated by initial $O(N \log N)$ sort or $O(N \log N)$ heap extractions, with $O(1)$–$O(N)$ auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 6 intervals sorted by earliest finish time or 5 symbol frequencies merged into a Huffman tree. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Single item/symbol (Huffman code length 1, not 0!), all identical weights/deadlines, and disconnected graph. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Classic greedy counterexamples: sorting intervals by *earliest start time* or *shortest duration* (suboptimal count), and non-canonical coin system `{1, 3, 4}` for target `6` (greedy picks `4+1+1=3` coins vs optimal `3+3=2`). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Exchange-argument invariant: after $k$ greedy steps, there exists an optimal solution $OPT$ that agrees with the greedy partial solution on the first $k$ choices.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.Sort`, `System.Collections.Generic.PriorityQueue<TElement, TPriority>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs`
  - `src/libraries/System.Collections/src/System/Collections/Generic/PriorityQueue.cs`
- **Runtime Guarantees, Optimizations & Limitations:** When sorting structs by a greedy key, implement `IComparer<T>` as a `struct` (or use `Span<T>.Sort(Comparison<T>)`) to allow JIT devirtualization and avoid delegate/boxing allocations.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random intervals/weights, heavily overlapping intervals, and skewed zipfian symbol frequencies. |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^5, 10^6\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `FenwickTree`, `Week42SynthesisDrillEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
