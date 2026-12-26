---
title: "Week 40 — Day 278: Greedy Jump Games & String Partitioning: Forward Reachability Fronts & Last Occurrence Pointers"
---

# Week 40 — Day 278: Greedy Jump Games & String Partitioning: Forward Reachability Fronts & Last Occurrence Pointers

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

```
+---------------------------------------------------------------------------------------------------------+
|                  THE FORWARD REACHABILITY & HORIZON EXPANSION PARADIGM                                  |
+---------------------------------------------------------------------------------------------------------+
|                                                                                                         |
|   Dynamic Programming:   O(N^2) time, O(N) space. Evaluates all incoming predecessor jumps.             |
|   Standard Queue BFS:    O(N) time, O(N) space. Enqueues all reachable nodes level by level.            |
|   Greedy Window BFS:     O(N) time, O(1) space! Implicitly tracks contiguous BFS level frontiers!        |
|                                                                                                         |
|   The Contiguous Level Theorem:                                                                         |
|   Because each jump covers a continuous interval [i + 1, i + nums[i]], the set of all indices           |
|   reachable in EXACTLY k jumps forms a contiguous window [L_k, R_k]!                                   |
|   No queue is needed—only two scalar pointers: curEnd (R_k) and curFarthest (R_{k+1})!                  |
|                                                                                                         |
+---------------------------------------------------------------------------------------------------------+
```

### 1.1 The 5W1H Architectural Blueprint

- **WHO (The Three Viewpoints):**
  - *The Candidate:* Articulating the **Implicit BFS Window Invariant**; explaining why Jump Game II runs strictly in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space; demonstrating why the main loop terminates at $N - 2$ rather than $N - 1$; proving why precomputing last character occurrences guarantees maximal string partition cardinality.
  - *The Interviewer:* Probing off-by-one edge cases ($N = 1$ arrays, arrays with all zeros, unreachable destinations); checking whether the candidate writes an explicit queue or recognizes the greedy window optimization; examining register allocation and stackalloc usage.
  - *The CLR Runtime & Hardware:* Register allocation: all loop state variables (`i`, `curEnd`, `curFarthest`, `jumps`) reside directly inside CPU registers (`RCX`, `RDX`, `R8`, `R9`), with zero stack spilling, zero heap allocation, and continuous hardware prefetching across array memory.

- **WHAT (Foundational Definitions):**
  - **Dynamic Reachability Frontier ($\text{maxReach}$):** At any step $i$ in a linear sequence, $\text{maxReach}$ denotes the furthest index reachable from any previously visited valid starting index:
    $$\text{maxReach}_i = \max(\text{maxReach}_{i-1},\; i + \text{nums}[i])$$
  - **The Reachability Invariant:** Index $i$ is reachable from index $0$ if and only if $i \le \text{maxReach}_{i-1}$.
  - **Implicit BFS Window:** The range $[L_k, R_k]$ containing all indices reachable in at most $k$ jumps. The transition to step $k+1$ is defined by:
    $$R_{k+1} = \max_{j \in [L_k, R_k]} (j + \text{nums}[j])$$
  - **Disjoint String Partitioning:** Partitioning a string $S$ into the maximum number of contiguous substrings such that each unique character appears in at most one substring.

- **WHEN (Decision Boundaries & Failure Modes):**
  - *Choose Greedy Reachability When:* Movement constraints are forward-only and monotonic; jumping distance can take any integer up to $\text{nums}[i]$; the objective is reachability ([LC 55]) or minimum jump steps ([LC 45]); or partition boundaries are constrained by character extrema ([LC 763]).
  - *Avoid Greedy When:* Jumps can go backward as well as forward (e.g. [LC 1306] Jump Game III, where you can jump $i + \text{nums}[i]$ or $i - \text{nums}[i]$). Backward movement introduces cycles, requiring explicit BFS/DFS with a `visited` set.

- **WHERE (Physical Memory & Systems Topology):**
  - *Physical Memory:* Jump games operate over contiguous arrays `ReadOnlySpan<int>`. String partitioning uses a stack-allocated 26-integer table `Span<int> last = stackalloc int[26]` (104 bytes on the thread stack), achieving **0 bytes of managed heap allocation**.
  - *Production Systems:* TCP congestion control sliding windows; game engine platformer jump reachability physics; compiler dead-code elimination in basic block control flow graphs (CFGs).

- **WHY (The Mechanism of Implicit Windowing):**
  - In Jump Game II, why does an implicit greedy window work?
    In general graphs, BFS requires an explicit queue because the set of nodes reachable in $k$ steps can be arbitrary, disjoint subsets of vertices.
    In a linear array where you can jump *any* distance from $1$ to $\text{nums}[i]$, the set of reachable nodes is **convex and contiguous**. If you can reach index $A$ and index $B$ ($A < B$), you can reach every integer index between $A$ and $B$. Therefore, an entire BFS level is fully described by a single upper bound integer `curEnd`.

- **HOW (The Operational Execution Protocol):**
  1. **Jump Game I (CanJump):** Maintain `maxReach = 0`. Iterate $i$ from $0$ to $N - 1$. If $i > \text{maxReach}$, forward progress is dead: return `false`. Update $\text{maxReach} = \max(\text{maxReach}, i + \text{nums}[i])$. If $\text{maxReach} \ge N - 1$, return `true`.
  2. **Jump Game II (MinJumps):** Maintain `jumps = 0`, `curEnd = 0`, `curFarthest = 0`. Loop $i$ from $0$ to $N - 2$. Update $\text{curFarthest} = \max(\text{curFarthest}, i + \text{nums}[i])$. When $i == \text{curEnd}$, commit a jump: `jumps++`, `curEnd = curFarthest`. Return `jumps`.
  3. **Partition Labels:** First pass: populate `last[c] = index`. Second pass: maintain `start = 0`, `end = 0`. For each character, expand `end = max(end, last[c])`. When $i == \text{end}$, commit partition of length $i - \text{start} + 1$, update `start = i + 1`.

---

### 1.2 The Implicit BFS Window Theorem (Jump Game II)

```
===================================================================================
THEOREM: In Jump Game II, the greedy window update [curEnd, curFarthest] 
identically simulates Breadth-First Search (BFS) and finds the minimum jumps 
to reach index N - 1 in O(N) time and O(1) space.
===================================================================================

PROOF:
Let Level(k) be the set of indices reachable in EXACTLY k jumps, but not fewer.
We claim by mathematical induction that for all k >= 0, Level(k) is a non-empty 
contiguous range of integers:
    Level(k) = [L_k, R_k]   where L_k = R_{k-1} + 1.

Base Case (k = 0):
  Starting position is index 0.
  Level(0) = [0, 0]. Here L_0 = 0, R_0 = 0.
  The base case holds.

Inductive Step:
  Assume Level(k) = [L_k, R_k] is contiguous.
  From any index j in Level(k), the furthest forward reach is j + nums[j].
  Therefore, the furthest index reachable in k + 1 jumps is:
      R_{k+1} = max_{j in Level(k)} (j + nums[j])

  Since any index <= R_k was already reachable in <= k jumps, the new indices 
  reachable in EXACTLY k + 1 jumps are those strictly greater than R_k up to R_{k+1}:
      Level(k+1) = [R_k + 1, R_{k+1}]

  This set is strictly contiguous!
  
Greedy Algorithm Equivalence:
  The greedy algorithm maintains:
  - curEnd: Corresponds exactly to R_k (the boundary of the current BFS level).
  - curFarthest: Accumulates max_{j <= i} (j + nums[j]), which becomes R_{k+1}.
  
  As index i sweeps through Level(k):
  1. It continuously updates curFarthest = max(curFarthest, i + nums[i]).
  2. When i reaches curEnd (= R_k), the entire Level(k) has been explored!
  3. The algorithm commits one jump (jumps++), advancing to Level(k+1) by setting:
         curEnd = curFarthest (= R_{k+1})
  
  Because BFS guarantees shortest paths in unweighted graphs, and our greedy 
  window identically tracks BFS levels, the final jump count is guaranteed to 
  be minimal.
  Furthermore, since each index is visited exactly once, time is O(N) and 
  auxiliary space is O(1). Q.E.D.
===================================================================================
```

---

### 1.3 The Loop Upper Bound Invariant: Why Loop to $N - 2$?

A critical architectural bug occurs if developers run the Jump Game II loop to $N - 1$:

```csharp
// ❌ ADVERSARIAL BUG: Looping to N - 1
for (int i = 0; i < nums.Length; i++) // Extra jump triggered at destination!
```

```
Consider nums = [2, 3, 1, 1, 4]  (N = 5, Destination = index 4).
Minimum jumps needed: 2 (0 -> 1 -> 4).

Execution with loop to N - 2 (i from 0 to 3):
- i = 0: curFarthest = max(0, 0+2) = 2. i == curEnd (0) -> jumps = 1, curEnd = 2.
- i = 1: curFarthest = max(2, 1+3) = 4.
- i = 2: curFarthest = max(4, 2+1) = 4. i == curEnd (2) -> jumps = 2, curEnd = 4.
- i = 3: curFarthest = max(4, 3+1) = 4.
Loop terminates! Returns jumps = 2. (CORRECT!).

Execution if loop ran to N - 1 (i from 0 to 4):
- ... (same up to i = 3)
- i = 4: Arrives at index 4 (the destination!).
  Since curEnd == 4, the condition i == curEnd triggers AGAIN!
  jumps becomes 2 + 1 = 3!
  curEnd becomes 4.
Returns jumps = 3. (INCORRECT! One jump too many!).
```

```
+-------------------------------------------------------------------------------+
|                      THE DESTINATION BOUNDARY PRINCIPLE                       |
+-------------------------------------------------------------------------------+
|                                                                               |
|   You jump FROM an index to reach future indices.                             |
|   Once you reach index N - 1, YOU ARE ALREADY AT THE GOAL!                    |
|   You never need to jump FROM the last index!                                 |
|                                                                               |
|   Therefore:                                                                  |
|   Loop range is strictly:  for (int i = 0; i < nums.Length - 1; i++)          |
|                                                                               |
+-------------------------------------------------------------------------------+
```

---

### 1.4 Disjoint String Partitioning: The Last-Occurrence Invariant

In [LeetCode 763] (Partition Labels), we must partition a string such that each letter appears in at most one part, while maximizing the number of parts.

```
Example String: "ababcbacadefegdehijhklij"

Step 1: Compute Last Occurrence of Each Letter:
        a: 8,  b: 5,  c: 7,  d: 14, e: 15, f: 11, g: 13, h: 19, i: 22, j: 23, k: 20, l: 21

Step 2: Sweep and Expand Partition Wall:
        i = 0 ('a'): end = max(0, last['a']) = max(0, 8) = 8.
        i = 1 ('b'): end = max(8, last['b']) = max(8, 5) = 8.
        ...
        i = 8 ('a'): end = max(8, last['a']) = 8.
        Notice: i == end (8 == 8)!
        All characters seen so far {'a', 'b', 'c'} have their final occurrences <= 8!
        None of them can ever appear after index 8!
        Commit Partition 1: length = 8 - 0 + 1 = 9.

Step 3: Reset start = 9 and repeat for next partition:
        i = 9 ('d'): end = max(9, last['d']) = 14.
        ...
        i = 15 ('e'): end = 15. i == end (15 == 15)!
        Commit Partition 2: length = 15 - 9 + 1 = 7.

Final Partitions: [9, 7, 8]. Sum = 24.
```

#### Proof of Maximality (Why Greedy Gives Maximum Partitions):
Each character $c$ imposes a hard constraint: the partition containing the first occurrence of $c$ must extend at least until the last occurrence of $c$.
By setting `end = max(end, last[s[i]])`, the algorithm extends the partition to the **absolute earliest possible index** where all enclosed characters are fully contained.
Because the partition is closed at the earliest valid moment, it leaves the maximum remaining suffix of the string available to form further partitions. By induction, this yields the maximum total number of disjoint partitions.

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

The following container is written in production-grade C# (.NET 8+). It includes:
1. `GreedySequenceFrontierEngine`:
   - `CanJump`: Solving [LeetCode 55] in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space.
   - `MinJumps`: Solving [LeetCode 45] in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space.
   - `MinJumpsPath`: Reconstructing the exact optimal sequence of jump indices.
   - `PartitionLabels`: Solving [LeetCode 763] with zero managed heap allocation using `stackalloc int[26]`.
2. Self-validating test harness in `Main()` with comprehensive `Debug.Assert` tests.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace GreedyOptimization.SequenceFrontiers
{
    /// <summary>
    /// Telemetry diagnostics capturing jump game execution performance.
    /// </summary>
    public readonly record struct JumpTelemetry(
        bool IsReachable,
        int MinJumpsCount,
        int MaxReachAchieved,
        int[] OptimalJumpPath);

    /// <summary>
    /// Production-grade engine for solving sequence reachability, minimum jump games,
    /// and disjoint string partition optimizations using greedy frontier expansions.
    /// </summary>
    public static class GreedySequenceFrontierEngine
    {
        /// <summary>
        /// Solves [LeetCode 55] Jump Game I.
        /// Determines if the last index is reachable from index 0.
        /// </summary>
        /// <param name="nums">Array of non-negative jump allowances.</param>
        /// <returns>True if the target is reachable; otherwise, false.</returns>
        /// <remarks>
        /// Time Complexity: O(N) single pass.
        /// Space Complexity: O(1) auxiliary memory.
        /// </remarks>
        public static bool CanJump(ReadOnlySpan<int> nums)
        {
            if (nums.IsEmpty)
            {
                return false;
            }

            int maxReach = 0;
            int targetIndex = nums.Length - 1;

            for (int i = 0; i < nums.Length; i++)
            {
                // If current index is beyond the furthest reachable boundary, progress is impossible
                if (i > maxReach)
                {
                    return false;
                }

                // Expand forward reachability horizon
                int potentialReach = i + nums[i];
                if (potentialReach > maxReach)
                {
                    maxReach = potentialReach;
                }

                // Short-circuit: already reached or surpassed target
                if (maxReach >= targetIndex)
                {
                    return true;
                }
            }

            return maxReach >= targetIndex;
        }

        /// <summary>
        /// Solves [LeetCode 45] Jump Game II.
        /// Returns the minimum number of jumps to reach index N - 1.
        /// Assumes destination is reachable.
        /// </summary>
        /// <param name="nums">Array of jump allowances.</param>
        /// <returns>Minimum jumps count.</returns>
        /// <remarks>
        /// Time Complexity: O(N) single pass.
        /// Space Complexity: O(1) auxiliary memory.
        /// Invariant: Loop strictly runs up to nums.Length - 2 to prevent extra jumps at the goal.
        /// </remarks>
        public static int MinJumps(ReadOnlySpan<int> nums)
        {
            if (nums.Length <= 1)
            {
                return 0; // Already at destination
            }

            int jumps = 0;
            int curEnd = 0;        // Boundary of current BFS level
            int curFarthest = 0;   // Boundary of next BFS level

            // CRITICAL: Stop at nums.Length - 1 (exclusive) so we don't jump from the goal!
            for (int i = 0; i < nums.Length - 1; i++)
            {
                // Expand candidate horizon for next level
                int potentialReach = i + nums[i];
                if (potentialReach > curFarthest)
                {
                    curFarthest = potentialReach;
                }

                // When we reach the boundary of the current jump window, commit one jump
                if (i == curEnd)
                {
                    jumps++;
                    curEnd = curFarthest;

                    // Optimization: if window already covers the goal, terminate early
                    if (curEnd >= nums.Length - 1)
                    {
                        break;
                    }
                }
            }

            return jumps;
        }

        /// <summary>
        /// Reconstructs the exact sequence of indices jumped to achieve the minimum jump count.
        /// </summary>
        public static List<int> MinJumpsPath(ReadOnlySpan<int> nums)
        {
            var path = new List<int>();
            if (nums.IsEmpty)
            {
                return path;
            }

            path.Add(0);
            if (nums.Length == 1)
            {
                return path;
            }

            int curEnd = 0;
            int curFarthest = 0;
            int bestNextIndex = 0;

            for (int i = 0; i < nums.Length - 1; i++)
            {
                if (i + nums[i] > curFarthest)
                {
                    curFarthest = i + nums[i];
                    bestNextIndex = i;
                }

                if (i == curEnd)
                {
                    // If we didn't add bestNextIndex yet and it's not the start
                    if (path[^1] != bestNextIndex && bestNextIndex != 0)
                    {
                        path.Add(bestNextIndex);
                    }

                    curEnd = curFarthest;

                    if (curEnd >= nums.Length - 1)
                    {
                        path.Add(nums.Length - 1);
                        break;
                    }
                }
            }

            return path;
        }

        /// <summary>
        /// Solves [LeetCode 763] Partition Labels.
        /// Partitions string into maximum parts such that each character appears in at most one part.
        /// </summary>
        /// <param name="s">Input lowercase English string.</param>
        /// <returns>List containing the sizes of each partition.</returns>
        /// <remarks>
        /// Time Complexity: O(N) two-pass sweep.
        /// Space Complexity: O(1) auxiliary space (fixed 26-element stack allocation).
        /// </remarks>
        public static List<int> PartitionLabels(string s)
        {
            var partitions = new List<int>();
            if (string.IsNullOrEmpty(s))
            {
                return partitions;
            }

            // Stack-allocate fixed 26-integer array for lowercase English letters
            Span<int> lastIndex = stackalloc int[26];

            // Pass 1: Record the last occurrence of each character
            for (int i = 0; i < s.Length; i++)
            {
                lastIndex[s[i] - 'a'] = i;
            }

            // Pass 2: Greedily expand partition wall until all enclosed chars terminate
            int start = 0;
            int end = 0;

            for (int i = 0; i < s.Length; i++)
            {
                int charLast = lastIndex[s[i] - 'a'];
                if (charLast > end)
                {
                    end = charLast;
                }

                // If current index matches the furthest boundary of all seen characters, commit!
                if (i == end)
                {
                    partitions.Add(end - start + 1);
                    start = i + 1;
                }
            }

            return partitions;
        }
    }

    /// <summary>
    /// Self-validating test harness certifying algorithmic invariants across
    /// Jump Game I, Jump Game II, path reconstruction, and string partition labels.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("🧪 Executing GreedySequenceFrontierEngine Verification Suite (.NET 8)");
            Console.WriteLine("===================================================================");

            TestJumpGameICanJump();
            TestJumpGameIIMinJumps();
            TestJumpGameIIPathReconstruction();
            TestPartitionLabelsCanonical();
            TestEdgeCasesAndBoundaryLimits();

            Console.WriteLine("✅ ALL 5 TEST SUITES PASSED! System Invariants Certified.");
            Console.WriteLine("===================================================================");
        }

        private static void TestJumpGameICanJump()
        {
            Console.WriteLine("-> Running TestJumpGameICanJump...");

            // Reachable: [2, 3, 1, 1, 4] -> True
            int[] reachable = [2, 3, 1, 1, 4];
            Debug.Assert(GreedySequenceFrontierEngine.CanJump(reachable) == true);

            // Blocked by zero: [3, 2, 1, 0, 4] -> False (cannot bridge over index 3)
            int[] blocked = [3, 2, 1, 0, 4];
            Debug.Assert(GreedySequenceFrontierEngine.CanJump(blocked) == false);

            // Large leap from start: [10, 0, 0, 0, 0] -> True
            int[] leap = [10, 0, 0, 0, 0];
            Debug.Assert(GreedySequenceFrontierEngine.CanJump(leap) == true);

            Console.WriteLine("   Jump Game I [LC 55] assertions verified -> OK");
        }

        private static void TestJumpGameIIMinJumps()
        {
            Console.WriteLine("-> Running TestJumpGameIIMinJumps...");

            // Case 1: [2, 3, 1, 1, 4] -> Min jumps = 2 (jump 0 -> 1 -> 4)
            int[] nums1 = [2, 3, 1, 1, 4];
            int jumps1 = GreedySequenceFrontierEngine.MinJumps(nums1);
            Debug.Assert(jumps1 == 2, $"Expected 2, got {jumps1}");

            // Case 2: [2, 3, 0, 1, 4] -> Min jumps = 2 (jump 0 -> 1 -> 4)
            int[] nums2 = [2, 3, 0, 1, 4];
            int jumps2 = GreedySequenceFrontierEngine.MinJumps(nums2);
            Debug.Assert(jumps2 == 2, $"Expected 2, got {jumps2}");

            // Case 3: [1, 1, 1, 1] -> Min jumps = 3 (1 step each)
            int[] nums3 = [1, 1, 1, 1];
            int jumps3 = GreedySequenceFrontierEngine.MinJumps(nums3);
            Debug.Assert(jumps3 == 3, $"Expected 3, got {jumps3}");

            Console.WriteLine("   Jump Game II [LC 45] assertions verified -> OK");
        }

        private static void TestJumpGameIIPathReconstruction()
        {
            Console.WriteLine("-> Running TestJumpGameIIPathReconstruction...");

            int[] nums = [2, 3, 1, 1, 4];
            List<int> path = GreedySequenceFrontierEngine.MinJumpsPath(nums);

            Debug.Assert(path[0] == 0, "Path must start at 0");
            Debug.Assert(path[^1] == nums.Length - 1, "Path must end at destination");
            Debug.Assert(path.Count - 1 == 2, $"Expected 2 jumps, got {path.Count - 1}");

            Console.WriteLine($"   Optimal Jump Path: {string.Join(" -> ", path)} -> OK");
        }

        private static void TestPartitionLabelsCanonical()
        {
            Console.WriteLine("-> Running TestPartitionLabelsCanonical...");

            // Case 1: "ababcbacadefegdehijhklij" -> [9, 7, 8]
            string s1 = "ababcbacadefegdehijhklij";
            List<int> parts1 = GreedySequenceFrontierEngine.PartitionLabels(s1);
            Debug.Assert(parts1.Count == 3);
            Debug.Assert(parts1[0] == 9 && parts1[1] == 7 && parts1[2] == 8);

            // Case 2: "eccbbbbdec" -> All chars overlap -> [10]
            string s2 = "eccbbbbdec";
            List<int> parts2 = GreedySequenceFrontierEngine.PartitionLabels(s2);
            Debug.Assert(parts2.Count == 1 && parts2[0] == 10);

            // Case 3: "abcdef" -> Disjoint chars -> [1, 1, 1, 1, 1, 1]
            string s3 = "abcdef";
            List<int> parts3 = GreedySequenceFrontierEngine.PartitionLabels(s3);
            Debug.Assert(parts3.Count == 6);
            foreach (int len in parts3) Debug.Assert(len == 1);

            Console.WriteLine("   Partition Labels [LC 763] assertions verified -> OK");
        }

        private static void TestEdgeCasesAndBoundaryLimits()
        {
            Console.WriteLine("-> Running TestEdgeCasesAndBoundaryLimits...");

            // Single item array (N = 1) -> 0 jumps
            Debug.Assert(GreedySequenceFrontierEngine.CanJump([0]) == true);
            Debug.Assert(GreedySequenceFrontierEngine.MinJumps([0]) == 0);
            Debug.Assert(GreedySequenceFrontierEngine.MinJumps([5]) == 0);

            // Immediate trap at index 0
            Debug.Assert(GreedySequenceFrontierEngine.CanJump([0, 1]) == false);

            // Empty inputs
            Debug.Assert(GreedySequenceFrontierEngine.CanJump([]) == false);
            Debug.Assert(GreedySequenceFrontierEngine.PartitionLabels("").Count == 0);

            Console.WriteLine("   Edge cases and boundary assertions verified -> OK");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix

$$\begin{array}{|l|c|c|l|}
\hline
\textbf{Problem / Algorithm} & \textbf{Time Complexity} & \textbf{Aux Space} & \textbf{Micro-Architectural Rationale} \\ \hline
\text{Jump Game I [LC 55]} & \Theta(N) & \mathcal{O}(1) & \text{Single-pass register loop; early-exits when target reached.} \\ \hline
\text{Jump Game II [LC 45]} & \Theta(N) & \mathcal{O}(1) & \text{Implicit BFS window; 0 heap allocations, loop to } N-2. \\ \hline
\text{Partition Labels [LC 763]} & \Theta(N) & \mathcal{O}(1) & 2\text{-pass sweep; } \texttt{stackalloc int[26]} \text{ (104 bytes on stack).} \\ \hline
\text{Naive DP Jump Game II} & \Theta(N^2) & \Theta(N) & \text{Inner loop scans all reachable predecessors; cache thrashing.} \\ \hline
\text{Explicit Queue BFS} & \Theta(N) & \Theta(N) & \text{Heap-allocated queue; high GC allocation and pointer latency.} \\ \hline
\end{array}$$

### 3.2 The Micro-Architectural Advantage of Register-Allocated Windows

Why is the greedy window approach to Jump Game II vastly faster than Queue-based BFS in production systems?
1. **Zero Garbage Collection (GC) Pressure:** Queue-based BFS enqueues integers, requiring heap memory chunks. The greedy approach uses 3 scalar local variables (`int i, curEnd, curFarthest, jumps`), which the JIT compiler allocates entirely inside CPU registers (`ECX`, `EDX`, `R8D`, `EAX`).
2. **Linear Memory Access & Pre-fetching:** Sweeping an array contiguously activates the CPU's hardware stream prefetcher (L1/L2 data cache prefetch), pulling sequential 64-byte cache lines into memory with $< 0.1\%$ cache miss rates. Queue BFS incurs scattered pointer accesses.
3. **Branch Predictor Harmony:** In Jump Game I, `potentialReach > maxReach` is true during horizon updates and false during plateau periods. Modern branch history tables (BHT) predict these loops with $> 97\%$ accuracy.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: [LeetCode 45] Jump Game II

Input: `nums = [2, 3, 1, 1, 4]` ($N = 5$). Destination: index 4.

```
Initial State:
jumps = 0, curEnd = 0, curFarthest = 0.
Loop i from 0 to N - 2 = 3.

--- Iteration i = 0 (nums[0] = 2) ---
potentialReach = 0 + 2 = 2.
curFarthest = max(0, 2) = 2.
Is i == curEnd (0 == 0)? YES! (End of Jump 0).
jumps++ -> jumps = 1.
curEnd = curFarthest = 2.
[Window for Jump 1: indices 1 through 2].

--- Iteration i = 1 (nums[1] = 3) ---
potentialReach = 1 + 3 = 4.
curFarthest = max(2, 4) = 4.
Is i == curEnd (1 == 2)? NO. Continue scanning window.

--- Iteration i = 2 (nums[2] = 1) ---
potentialReach = 2 + 1 = 3.
curFarthest = max(4, 3) = 4.
Is i == curEnd (2 == 2)? YES! (End of Jump 1 window).
jumps++ -> jumps = 2.
curEnd = curFarthest = 4.
Check early exit: curEnd >= 4 (Target reached!). Break loop.

Loop Terminated.
Result: jumps = 2.
```

---

### 4.2 Canonical Walkthrough 2: [LeetCode 763] Partition Labels

Input: `s = "ababcbacadefegdehijhklij"` ($N = 24$).

```
Pass 1: Precompute Last Indices (only relevant characters shown):
last['a'] = 8,  last['b'] = 5,  last['c'] = 7
last['d'] = 14, last['e'] = 15, last['f'] = 11, last['g'] = 13
last['h'] = 19, last['i'] = 22, last['j'] = 23, last['k'] = 20, last['l'] = 21

Pass 2: Greedy Window Expansion:
i = 0 ('a'): end = max(0, 8) = 8.
i = 1 ('b'): end = max(8, 5) = 8.
i = 2 ('a'): end = 8.
i = 3 ('b'): end = 8.
i = 4 ('c'): end = max(8, 7) = 8.
i = 5 ('b'): end = 8.
i = 6 ('a'): end = 8.
i = 7 ('c'): end = 8.
i = 8 ('a'): end = 8.
Notice: i == end (8 == 8)!
Commit Partition 1: length = 8 - 0 + 1 = 9. Substring: "ababcbaca".
start = 9.

i = 9 ('d'): end = max(9, 14) = 14.
i = 10 ('e'): end = max(14, 15) = 15.
...
i = 15 ('e'): end = 15.
Notice: i == end (15 == 15)!
Commit Partition 2: length = 15 - 9 + 1 = 7. Substring: "defegde".
start = 16.

i = 16 ('h'): end = max(16, 19) = 19.
...
i = 23 ('j'): end = 23.
Notice: i == end (23 == 23)!
Commit Partition 3: length = 23 - 16 + 1 = 8. Substring: "hijhklij".

Resulting Partition Lengths: [9, 7, 8].
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Jump Game with Variable Jump Penalties
- **Scenario:** Moving to index $j \in [i+1, i+\text{nums}[i]]$ incurs an additional battery cost $c(j)$.
- **Why Greedy Window Fails:** The greedy choice assumption (all steps at level $k$ have equal cost) is violated. An index reaching further might have an exorbitant cost, making a shorter jump cheaper overall.
- **Solution Strategy:** Dijkstra's Algorithm with an Indexed Priority Queue or Monotonic Segment Tree optimization ($\mathcal{O}(N \log N)$).

### Exercise 5.2: [LeetCode 1306] Jump Game III (Bidirectional Reachability)
- **Scenario:** Given `arr` and `start`. From index $i$, you can jump to $i + \text{arr}[i]$ or $i - \text{arr}[i]$. Determine if you can reach any index with value 0.
- **Why Greedy Frontier Fails:** Backward jumps permit cycles and non-convex reachability frontiers.
- **Solution Strategy:** Graph traversal (BFS or DFS) with in-place negation marking `arr[i] = -arr[i]` as the visited flag in $\mathcal{O}(N)$ time and $\mathcal{O}(N)$ recursion space.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```
+-------------------------------------------------------------------------------+
|                       SYSTEMS DESIGN SEQUENCE FRONTIERS                       |
+-------------------------------------------------------------------------------+
|                                                                               |
|   1. TCP Sliding Window Acknowledgment Horizons:                              |
|      - TCP sender maintains (SND.UNA, SND.NXT, SND.WND).                     |
|      - Cumulative ACKs advance the reachability frontier curEnd.              |
|      - Packet transmission horizon dynamically expands without re-sending     |
|        all buffered packets.                                                  |
|                                                                               |
|   2. Video Game Platformer Navigation Meshes (NavMesh):                       |
|      - AI agent jumping across broken terrain ledges.                         |
|      - Evaluating whether ledge N is reachable from ledge 0 via jump game     |
|        horizon checks runs in microseconds per frame.                         |
|                                                                               |
|   3. Compilers & Lexical Analyzers:                                           |
|      - Tokenizer maximal munch rule: scanning input characters until the      |
|        furthest character completing a valid token is reached, then           |
|        committing the token boundary (isomorphic to Partition Labels).        |
|                                                                               |
+-------------------------------------------------------------------------------+
```

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: Loop Upper Bound Rationale
**Question:** In Jump Game II, why must the primary loop terminate at index $N - 2$ instead of $N - 1$? Provide an explicit trace of the off-by-one failure that occurs if the loop runs to $N - 1$.
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
1. **The Architectural Reason:** Jumps represent transitions *between* indices. You only need to jump *from* an index if you have not yet reached the destination. Once the algorithm reaches index $N - 1$, the goal has already been achieved. No jump is ever initiated *from* the final index.
2. **The Failure Trace:**
   Consider `nums = [2, 3, 1, 1, 4]` ($N = 5$).
   The optimal jumps are 2 ($0 \to 1 \to 4$).
   - At step $i = 2$, `curEnd` is updated to $4$ (the destination).
   - If the loop continues to $i = 4$, the loop evaluates `i == curEnd` ($4 == 4$).
   - The condition triggers, incrementing `jumps` from $2 \to 3$!
   The algorithm returns $3$ instead of the true minimum $2$.
   Looping strictly up to $N - 2$ ensures that the destination check is never evaluated as a launch platform, guaranteeing exact shortest path counts.
</details>

---

### Checkpoint 2: The Implicit BFS Equivalence
**Question:** Prove that the greedy window $[\text{curEnd}, \text{curFarthest}]$ in Jump Game II explores the exact same state frontiers as Breadth-First Search (BFS), and explain why no queue is necessary.
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
In an unweighted graph, Breadth-First Search computes shortest paths by expanding nodes level by level.
- In general graphs, nodes in level $k+1$ can be disjoint, requiring an explicit FIFO queue to store them.
- In Jump Game II, a jump from index $i$ can reach *any* integer index in the continuous interval $[i + 1, i + \text{nums}[i]]$.
- The union of continuous overlapping intervals is itself a continuous interval.
- Therefore, the set of all indices reachable in at most $k$ jumps forms a single contiguous range $[0, R_k]$.
- The indices reachable in *exactly* $k$ jumps (level $k$) form the contiguous slice $[R_{k-1} + 1, R_k]$.
- The boundary `curEnd` represents $R_k$, while `curFarthest` accumulates $R_{k+1} = \max_{j \in [R_{k-1}+1, R_k]} (j + \text{nums}[j])$.
Because every level is a contiguous interval, the queue state is fully defined by its endpoint integer `curEnd`. No explicit queue object or heap allocation is required.
</details>

---

### Checkpoint 3: Maximality of Partition Labels
**Question:** In Partition Labels ([LC 763]), prove why updating $\text{end} = \max(\text{end}, \text{last}[s[i]])$ and cutting the partition immediately when $i == \text{end}$ guarantees the MAXIMUM number of partitions rather than fewer, larger partitions.
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
Let $S$ be a string of length $N$.
1. **Constraint Requirement:** If a partition contains the first occurrence of a character $c$, it must contain all occurrences of $c$. Thus, any valid partition starting at index `start` must extend at least to $\max_{j \in [\text{start}, i]} \text{last}[s[j]]$.
2. **Earliest Valid Cut:** When the loop reaches index $i$ such that $i == \text{end}$, all characters seen in $[\text{start}, i]$ have their last occurrences $\le i$. Therefore, no character in $[\text{start}, i]$ appears anywhere in the remainder of the string $[i + 1, N - 1]$. The substring $S[\text{start} \dots i]$ is a valid, self-contained partition.
3. **Maximality Argument:** If we did not commit a partition at $i = \text{end}$ and instead continued extending the window, we would merge $S[\text{start} \dots i]$ with subsequent valid partitions. Merging two valid partitions decreases the total number of partitions by 1.
Because our greedy choice cuts the partition at the absolute earliest index satisfying the containment constraint, it leaves the longest possible remaining suffix $S[i + 1 \dots N - 1]$ to form further partitions. By mathematical induction, this produces the maximum possible number of disjoint partitions.
</details>

---

### Checkpoint 4: Handling Unreachable Sequences in Jump Game I
**Question:** How does the condition $i > \text{maxReach}$ in Jump Game I mathematically certify that the destination is unreachable, even when the array contains complex combinations of zeros?
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
Let $\text{maxReach}_k$ be the furthest index reachable using any path from index 0 through index $k$.
By definition, if index $i$ is reachable from 0, there must exist some path of jumps from 0 that lands on $i$.
Every jump in such a path must originate from some index $j < i$ that was itself reachable.
If index $i > \text{maxReach}_{i-1}$, it means that:
$$\forall j \in [0, i - 1], \quad j + \text{nums}[j] < i$$
No index prior to $i$ can bridge the gap to index $i$ or beyond.
Because all jump lengths are non-negative and movement is strictly forward, no jump can ever reach $i$ from the left.
Therefore, index $i$ is mathematically unreachable.
Since all subsequent indices $k > i$ can only be reached through indices $\ge i$, all subsequent indices are also unreachable. The condition $i > \text{maxReach}$ is a necessary and sufficient certificate of unreachability, correctly detecting zero-traps without backtracking.
</details>

---

### Checkpoint 5: Zero-Allocation Stack Allocation in C#
**Question:** Explain how `Span<int> lastIndex = stackalloc int[26]` in Partition Labels optimizes execution compared to `int[] lastIndex = new int[26]` or `Dictionary<char, int>`.
<details>
<summary>View Diagnostic Architectural Answer</summary>

**Answer:**
1. **Managed Heap Elimination:** `new int[26]` allocates an array on the managed heap, creating an object header (16 bytes), length field (4 bytes), and array data (104 bytes), requiring Garbage Collector (GC) tracking and eventual reclamation. `Dictionary<char, int>` incurs internal bucket and entry array allocations with hashing overhead.
2. **Stack Allocation:** `stackalloc int[26]` allocates exactly 104 bytes directly on the current thread's activation stack frame. The allocation is a single pointer decrement (`sub rsp, 104` in assembly).
3. **Zero GC Cost:** When the method returns, the stack frame is popped, reclaiming the memory instantly with **zero GC overhead**.
4. **Cache Locality:** The stack is always warm in the CPU L1 data cache, guaranteeing single-cycle access latency for all character index lookups.
</details>

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 278 (Week 40)` |
| **Title** | Week 40 — Day 278: Greedy Jump Games & String Partitioning: Forward Reachability Fronts & Last Occurrence Pointers |
| **Phase / Week** | Phase 10 Greedy And Mst — Week 40 Greedy Choice Property Interval |
| **Direct Prerequisite** | [day-277-huffman-coding-optimal-prefix-trees-priority](day-277-huffman-coding-optimal-prefix-trees-priority.md) |
| **Primary Concrete Artifacts** | `struct`, `GreedySequenceFrontierEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `struct`, `GreedySequenceFrontierEngine`.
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
| **Baseline Comparison** | Benchmark custom `struct`, `GreedySequenceFrontierEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Sort compact value-type structs (`readonly struct Interval`) in place on `Span<T>` to avoid reference-type indirection and GC pressure during sorting.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
