---
title: "Week 43 — Day 298: Bitmask Subset Enumeration: Submask Iteration Mechanics & The 3^N Invariant"
---

# Week 43 — Day 298: Bitmask Subset Enumeration: Submask Iteration Mechanics & The 3^N Invariant

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

In modern competitive programming, discrete optimization, and systems engineering, representing sets as dynamic objects (`HashSet<T>`, `List<T>`) introduces massive memory bloat, pointer chasing, and garbage collection overhead. 

Instead, an integer primitive (`int` or `ulong`) can serve as an **exact, zero-allocation bitset** representing any subset of a universe of up to 64 items. Today, we master the combinatorial mechanics of **Bitmask Subset Generation**, dissect the canonical **Submask Iteration Idiom**, and mathematically prove the foundational **$3^N$ Binomial Summation Invariant** that underpins advanced Bitmask Dynamic Programming.

---

### 1.1 The 5W1H Architectural Blueprint

```
                     THE 5W1H BITMASK COMBINATORICS BLUEPRINT
                     
       +-------------------------------------------------------------+
       | 1. WHO: Graph Optimization, DP Architects & Compiler Devs   |
       |    - Replaces recursive backtracking with sequential loops  |
       |    - Zero object allocations; states fit in CPU registers   |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 2. WHAT: The Set-to-Bitmask Isomorphism                     |
       |    - Subsets S map bijectively to integers in [0, 2^N - 1]  |
       |    - Set union = OR, intersection = AND, difference = AND NOT|
       |    - Submask condition: sub & mask == sub                   |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 3. WHEN: Exponential State Space Traversal                  |
       |    - Generating all 2^N power set elements ([LC 78], [LC 90])|
       |    - Submask DP: Partitioning sets into disjoint subsets    |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 4. WHERE: L1 Data Cache & General-Purpose Registers         |
       |    - Contiguous array indexing: dp[mask]                    |
       |    - Eliminates hash table collisions and heap node trees   |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 5. WHY: The 3^N Binomial Invariant                          |
       |    - Enumerating all submasks for all masks takes 3^N steps |
       |    - 75x faster than naive 4^N mask-pair testing for N = 15 |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 6. HOW: The Submask Iteration Idiom                         |
       |    - for (int sub = mask; sub > 0; sub = (sub - 1) & mask)  |
       |    - Decrement borrows from lowest 1; AND prunes alien bits |
       +-------------------------------------------------------------+
```

---

### 1.2 The Bitmask-to-Set Isomorphism

Let $U = \{e_0, e_1, \dots, e_{N-1}\}$ be a universe of $N$ indexed elements ($N \le 64$).
There exists a natural **bijection** (one-to-one correspondence) between every subset $S \subseteq U$ and an integer bitmask $M \in [0, 2^N - 1]$:
$$M = \sum_{i : e_i \in S} 2^i$$

Under this isomorphism, set-theoretic operations map directly to single-cycle hardware instructions:

```
                    SET THEORY TO HARDWARE BITWISE MAPPING
                    
    Set Operation           Mathematical Notation    Bitwise Expression (C#)
   +-----------------------+------------------------+-------------------------+
   | Universal Set         | U                      | (1 << N) - 1            |
   | Empty Set             | ∅                      | 0                       |
   | Element Membership    | e_i ∈ S                | (M & (1 << i)) != 0     |
   | Add Element           | S ∪ {e_i}              | M | (1 << i)            |
   | Remove Element        | S \ {e_i}              | M & ~(1 << i)           |
   | Set Union             | A ∪ B                  | A | B                   |
   | Set Intersection      | A ∩ B                  | A & B                   |
   | Set Difference        | A \ B                  | A & ~B                  |
   | Symmetric Difference  | A △ B                  | A ^ B                   |
   | Complement            | U \ A                  | ~A & ((1 << N) - 1)     |
   | Cardinality           | |S|                    | BitOperations.PopCount  |
   | Subset Check          | A ⊆ B                  | (A & B) == A            |
   +-----------------------+------------------------+-------------------------+
```

---

### 1.3 Power Set Generation: Non-Recursive Binary Counting ([LeetCode 78] & [90])

Because the integers from $0$ to $2^N - 1$ enumerate every possible binary string of length $N$, generating the complete power set $\mathcal{P}(U)$ does not require recursive backtracking:

```csharp
// Non-recursive O(N * 2^N) Power Set Generation
for (int mask = 0; mask < (1 << n); mask++)
{
    var subset = new List<int>();
    for (int i = 0; i < n; i++)
    {
        if ((mask & (1 << i)) != 0)
            subset.Add(nums[i]);
    }
    result.Add(subset);
}
```

#### Pruning Duplicates via Bitmasking ([LeetCode 90] Subsets II)
When the input array contains duplicate elements (e.g. `[1, 2, 2]`):
1. First, sort the array so duplicates are contiguous: `nums[i] == nums[i-1]`.
2. A duplicate subset is generated if we include the second duplicate without including the first duplicate in the current recursion level.
3. In bitmask terms: If `nums[i] == nums[i-1]` and bit $i$ is set (`(mask & (1 << i)) != 0`) while bit $i-1$ is **NOT set** (`(mask & (1 << (i - 1))) == 0`), this mask produces a duplicate subset and must be discarded!

---

### 1.4 The Canonical Submask Iteration Idiom

A submask of a parent bitmask $M$ is any integer $S$ such that $S \subseteq M$ (i.e. every bit set to 1 in $S$ must also be set to 1 in $M$).
If $M$ has $k = \text{popcount}(M)$ set bits, it has exactly $2^k$ valid submasks.

How do we iterate through all $2^k$ submasks of $M$ efficiently without examining all $2^N$ possible integers?

#### The Idiom:
```csharp
for (int sub = mask; sub > 0; sub = (sub - 1) & mask)
{
    // Process non-empty submask 'sub'
}
// Handle empty submask sub = 0 separately if needed
```

#### Step-by-Step Mechanical Proof: Why `(sub - 1) & mask` Works
Let $M$ be the parent mask. Let `sub` be the current valid submask ($sub \subseteq M$).
What occurs when we compute `(sub - 1) & mask`?

1. **The Decrement Step (`sub - 1`):**
   - Subtracting 1 from `sub` borrows from its lowest set bit (say, at index $j$).
   - Bit $j$ transitions from $1 \to 0$.
   - All bits below index $j$ ($0$ through $j-1$) transition from $0 \to 1$.
   - All bits above index $j$ are left completely unaffected.
   - However, some of the newly created 1s below index $j$ might **not** belong to the parent `mask`!
2. **The Masking Step (`& mask`):**
   - ANDing `sub - 1` with `mask` zeroes out all bits below index $j$ that are 0 in the parent `mask`.
   - Only bits that are 1 in both `sub - 1` AND `mask` survive.
   - The result is the largest valid submask of `mask` that is strictly smaller than `sub`.
3. **Monotonicity & Completeness:**
   - Because `sub - 1 < sub`, each step produces a strictly decreasing integer:
     $$sub_{\text{next}} < sub_{\text{current}}$$
   - Because no valid submask between `sub` and $sub_{\text{next}}$ was skipped, this loop visits **every single non-empty submask** of $M$ in **strictly descending numerical order**!
   - When `sub` reaches its lowest set bit and decrements, the result becomes 0, naturally terminating the loop.

---

### 1.5 Mathematical Proof of the $3^N$ Complexity Invariant

A foundational pattern in Dynamic Programming (such as partitioning an $N$-element set into cliques or matching subsets) requires iterating through every mask of length $N$, and for each mask, iterating through all of its submasks:

```csharp
for (int mask = 0; mask < (1 << n); mask++)
{
    for (int sub = mask; sub > 0; sub = (sub - 1) & mask)
    {
        // dp[mask] = Min(dp[mask], dp[sub] + cost[mask ^ sub]);
    }
}
```

What is the total number of operations executed by this nested loop?
A naive analysis might suggest $\mathcal{O}(2^N \times 2^N) = \mathcal{O}(4^N)$.
**Theorem:** *The total number of submask iterations across all $2^N$ masks is strictly $\mathbf{\Theta(3^N)}$.*

#### Proof 1: Binomial Summation
Let $k$ be the number of set bits in a mask ($k = \text{popcount}(\text{mask})$).
- The number of masks of length $N$ with exactly $k$ set bits is given by the binomial coefficient $\binom{N}{k}$.
- For a mask with $k$ set bits, the number of submasks is $2^k$.
Summing across all possible values of $k$ from $0$ to $N$:
$$T(N) = \sum_{k=0}^N \binom{N}{k} 2^k$$

By the **Binomial Theorem**:
$$(x + y)^N = \sum_{k=0}^N \binom{N}{k} x^{N-k} y^k$$
Setting $x = 1$ and $y = 2$:
$$(1 + 2)^N = \sum_{k=0}^N \binom{N}{k} 1^{N-k} 2^k = \sum_{k=0}^N \binom{N}{k} 2^k$$
Therefore:
$$T(N) = (1 + 2)^N = \mathbf{3^N} \quad \blacksquare$$

#### Proof 2: Combinatorial Ternary Choice
Consider any pair $(\text{mask}, \text{sub})$ where $\text{sub} \subseteq \text{mask} \subseteq \{0, \dots, N-1\}$.
For each element $i \in \{0, \dots, N-1\}$, there are exactly **3 mutually exclusive possibilities**:
1. Element $i$ is **NOT in mask** (which implies $i$ cannot be in `sub`).
2. Element $i$ is **IN mask, but NOT in sub**.
3. Element $i$ is **IN mask, AND IN sub**.

There are no other valid configurations. Since each of the $N$ elements independently chooses one of these 3 states, the total number of valid $(\text{mask}, \text{sub})$ pairs is:
$$\underbrace{3 \times 3 \times \dots \times 3}_{N \text{ times}} = \mathbf{3^N} \quad \blacksquare$$

```
               THE TERNARY ELEMENT STATE DECISION
               
                       Element i
                     /     |     \
                    /      |      \
                   v       v       v
               State 0  State 1  State 2
               (0, 0)   (1, 0)   (1, 1)
             Not in M   In M,    In M,
                        Not in S In S
```

#### Asymptotic Comparison: $\mathcal{O}(3^N)$ vs Naive $\mathcal{O}(4^N)$

| Universe Size $N$ | Naive Mask-Pairs ($4^N$) | Submask Iterations ($3^N$) | Speedup Factor |
| :---: | :---: | :---: | :---: |
| **$N = 8$** | $65,536$ | $6,561$ | **$10\times$** |
| **$N = 10$** | $1,048,576$ | $59,049$ | **$17.7\times$** |
| **$N = 12$** | $16,777,216$ | $531,441$ | **$31.6\times$** |
| **$N = 15$** | $1,073,741,824$ ($1.07 \times 10^9$) | $14,348,907$ ($1.43 \times 10^7$) | **$75\times$** |

For $N = 15$, $4^{15}$ operations would take $> 2$ seconds and cause a Time Limit Exceeded (TLE) in production systems, while $3^{15}$ operations executes in **under 15 milliseconds**!

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete, production-grade, compilable C# (.NET 8+) container: `SubmaskEnumerationEngine`.
It encapsulates:
1. `GenerateSubsets`: Non-recursive bitmask power set generator ([LeetCode 78]).
2. `GenerateSubsetsWithDup`: Bitmask deduplicated subset generator ([LeetCode 90]).
3. `EnumerateSubmasks`: High-performance submask traversal with delegate callback.
4. `CountAllSubmasksAcrossAllMasks`: Benchmark method computing $\sum_{\text{mask}} 2^{\text{popcount}(\text{mask})}$ and mathematically verifying $3^N$.
5. `IsSubmask`: $\mathcal{O}(1)$ branchless submask validity test.
6. Self-validating test harness in `Main()` with exhaustive `Debug.Assert` validation.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Numerics;

namespace AdvancedAlgorithms.BitManipulation
{
    /// <summary>
    /// Production container for Bitmask Combinatorics, Submask Enumeration,
    /// and the 3^N Binomial Summation Invariant in C# (.NET 8+).
    /// </summary>
    public static class SubmaskEnumerationEngine
    {
        // =========================================================================
        // 1. NON-RECURSIVE POWER SET GENERATION (LEETCODE 78)
        // =========================================================================

        /// <summary>
        /// Generates the complete power set of an array of distinct integers using bitmask counting.
        /// Asymptotic Complexity: O(N * 2^N) Time, O(N * 2^N) Space.
        /// </summary>
        public static List<List<int>> GenerateSubsets(int[] nums)
        {
            if (nums == null) throw new ArgumentNullException(nameof(nums));
            int n = nums.Length;
            if (n > 30) throw new ArgumentException("Array length cannot exceed 30 for 32-bit bitmasks.", nameof(nums));

            int totalSubsets = 1 << n; // 2^N
            var result = new List<List<int>>(totalSubsets);

            for (int mask = 0; mask < totalSubsets; mask++)
            {
                var subset = new List<int>();
                for (int i = 0; i < n; i++)
                {
                    if ((mask & (1 << i)) != 0)
                    {
                        subset.Add(nums[i]);
                    }
                }
                result.Add(subset);
            }

            return result;
        }

        // =========================================================================
        // 2. DEDUPLICATED POWER SET GENERATION (LEETCODE 90)
        // =========================================================================

        /// <summary>
        /// Generates the power set of an array containing duplicates, omitting duplicate subsets (LeetCode 90).
        /// Uses element sorting and bitmask adjacency validation.
        /// Asymptotic Complexity: O(N log N + N * 2^N) Time.
        /// </summary>
        public static List<List<int>> GenerateSubsetsWithDup(int[] nums)
        {
            if (nums == null) throw new ArgumentNullException(nameof(nums));
            int n = nums.Length;
            if (n > 30) throw new ArgumentException("Array length cannot exceed 30.", nameof(nums));

            // Step 1: Sort elements so identical values are adjacent
            int[] sorted = (int[])nums.Clone();
            Array.Sort(sorted);

            int totalSubsets = 1 << n;
            var result = new List<List<int>>();

            for (int mask = 0; mask < totalSubsets; mask++)
            {
                bool isValidSubset = true;
                var subset = new List<int>();

                for (int i = 0; i < n; i++)
                {
                    if ((mask & (1 << i)) != 0)
                    {
                        // Pruning Rule: If current element equals previous element,
                        // previous element must also be included in this mask.
                        if (i > 0 && sorted[i] == sorted[i - 1] && (mask & (1 << (i - 1))) == 0)
                        {
                            isValidSubset = false;
                            break;
                        }
                        subset.Add(sorted[i]);
                    }
                }

                if (isValidSubset)
                {
                    result.Add(subset);
                }
            }

            return result;
        }

        // =========================================================================
        // 3. CANONICAL SUBMASK ITERATION PRIMITIVE
        // =========================================================================

        /// <summary>
        /// Enumerates all submasks of a given mask in strictly descending order.
        /// Total submasks visited: 2^(popcount(mask)).
        /// </summary>
        /// <param name="mask">The parent bitmask.</param>
        /// <param name="processor">Delegate invoked for each submask.</param>
        /// <param name="includeEmpty">Whether to include the empty submask (0).</param>
        public static void EnumerateSubmasks(int mask, Action<int> processor, bool includeEmpty = true)
        {
            if (processor == null) throw new ArgumentNullException(nameof(processor));

            // Non-empty submask iteration idiom
            for (int sub = mask; sub > 0; sub = (sub - 1) & mask)
            {
                processor(sub);
            }

            // Include empty submask if requested
            if (includeEmpty)
            {
                processor(0);
            }
        }

        /// <summary>
        /// Tests whether submask is a valid subset of parentMask in O(1) time.
        /// </summary>
        public static bool IsSubmask(int submask, int parentMask)
        {
            return (submask & parentMask) == submask;
        }

        // =========================================================================
        // 4. THE 3^N INVARIANT BENCHMARK & STATE VERIFIER
        // =========================================================================

        /// <summary>
        /// Computes the total number of submasks visited across all 2^N masks.
        /// Verifies that total iterations identically equals 3^N.
        /// </summary>
        public static long CountAllSubmasksAcrossAllMasks(int n)
        {
            if (n < 0 || n > 30) throw new ArgumentOutOfRangeException(nameof(n));

            long totalCount = 0;
            int totalMasks = 1 << n;

            for (int mask = 0; mask < totalMasks; mask++)
            {
                // Each mask has 2^(popcount(mask)) submasks (including empty)
                int setBits = BitOperations.PopCount((uint)mask);
                totalCount += (1L << setBits);
            }

            return totalCount;
        }

        // =========================================================================
        // MASTER SELF-VALIDATING TEST SUITE
        // =========================================================================

        public static void Main()
        {
            Console.WriteLine("==========================================================================");
            Console.WriteLine("🧪 EXECUTING DAY 298: SUBMASK ENUMERATION & 3^N INVARIANT TEST HARNESS");
            Console.WriteLine("==========================================================================");

            TestPowerSetGeneration();
            TestPowerSetWithDuplicates();
            TestSubmaskIterationIdiom();
            Test3ToTheNInvariant();

            Console.WriteLine("\n==========================================================================");
            Console.WriteLine("✅ ALL DAY 298 INVARIANTS & ALGORITHMS VERIFIED (100% SUCCESS)");
            Console.WriteLine("==========================================================================");
        }

        private static void TestPowerSetGeneration()
        {
            Console.WriteLine("\n--- 1. Testing Power Set Generation (LeetCode 78) ---");

            int[] nums = { 1, 2, 3 };
            var subsets = GenerateSubsets(nums);

            Console.WriteLine($"Total subsets for [1, 2, 3]: {subsets.Count} (Expected: 8)");
            Debug.Assert(subsets.Count == 8, "Expected 8 subsets for 3 elements");

            // Empty set test
            var emptySubsets = GenerateSubsets(Array.Empty<int>());
            Debug.Assert(emptySubsets.Count == 1 && emptySubsets[0].Count == 0, "Empty set power set must contain []");

            Console.WriteLine("  Power Set Generation: Verified!");
        }

        private static void TestPowerSetWithDuplicates()
        {
            Console.WriteLine("\n--- 2. Testing Deduplicated Power Set (LeetCode 90) ---");

            // Input: [1, 2, 2] -> Expected subsets: [], [1], [2], [1, 2], [2, 2], [1, 2, 2] (Total: 6)
            int[] nums = { 1, 2, 2 };
            var subsets = GenerateSubsetsWithDup(nums);

            Console.WriteLine($"Total unique subsets for [1, 2, 2]: {subsets.Count} (Expected: 6)");
            Debug.Assert(subsets.Count == 6, $"Expected 6 unique subsets, got {subsets.Count}");

            // Verify no duplicate lists exist
            var hashSet = new HashSet<string>();
            foreach (var s in subsets)
            {
                string key = string.Join(",", s);
                bool added = hashSet.Add(key);
                Debug.Assert(added, $"Duplicate subset detected: [{key}]");
            }

            Console.WriteLine("  Deduplicated Power Set: Verified!");
        }

        private static void TestSubmaskIterationIdiom()
        {
            Console.WriteLine("\n--- 3. Testing Submask Iteration Idiom (sub = (sub - 1) & mask) ---");

            // Parent mask = 10 (1010_2, set bits at indices 1 and 3)
            // Valid submasks: 10 (1010), 8 (1000), 2 (0010), 0 (0000) -> 4 submasks
            int parentMask = 10;
            var submasks = new List<int>();

            EnumerateSubmasks(parentMask, sub => submasks.Add(sub), includeEmpty: true);

            Console.WriteLine($"Submasks of 10 (1010_2): [{string.Join(", ", submasks)}]");
            Debug.Assert(submasks.Count == 4, $"Expected 4 submasks, got {submasks.Count}");

            int[] expected = { 10, 8, 2, 0 };
            for (int i = 0; i < expected.Length; i++)
            {
                Debug.Assert(submasks[i] == expected[i], $"Submask mismatch at index {i}: {submasks[i]} != {expected[i]}");
                Debug.Assert(IsSubmask(submasks[i], parentMask), $"{submasks[i]} is not a valid submask of {parentMask}");
            }

            // Verify strictly descending order
            for (int i = 1; i < submasks.Count; i++)
            {
                Debug.Assert(submasks[i] < submasks[i - 1], "Submasks must be in strictly descending order");
            }

            Console.WriteLine("  Submask Iteration Idiom: Verified!");
        }

        private static void Test3ToTheNInvariant()
        {
            Console.WriteLine("\n--- 4. Testing 3^N Binomial Summation Invariant ---");

            for (int n = 0; n <= 10; n++)
            {
                long computedTotal = CountAllSubmasksAcrossAllMasks(n);
                long expectedTotal = (long)Math.Pow(3, n);

                Console.WriteLine($"N = {n,2}: Computed Submasks = {computedTotal,8} | Expected 3^N = {expectedTotal,8}");
                Debug.Assert(computedTotal == expectedTotal, $"3^N invariant failed for N={n}: {computedTotal} != {expectedTotal}");
            }

            Console.WriteLine("  3^N Binomial Summation Invariant: Verified across all N in [0, 10]!");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity Matrix

| Problem / Algorithm | Time Complexity | Auxiliary Space | CPU Register Profile | Cache Locality |
| :--- | :--- | :--- | :--- | :--- |
| **Power Set ([LC 78])** | $\mathcal{O}(N \cdot 2^N)$ | $\mathcal{O}(N \cdot 2^N)$ (Output) | Sequential counter `mask++` | Optimal: Sequential contiguous output generation |
| **Power Set With Dup ([LC 90])** | $\mathcal{O}(N \log N + N \cdot 2^N)$ | $\mathcal{O}(N \cdot 2^N)$ | Mask bit-testing registers | Sequential, branch-predictable skips |
| **Submask Iteration** | $\mathcal{O}(2^k)$ where $k = \text{popcount}(M)$ | $\mathcal{O}(1)$ | 2 registers (`sub`, `mask`) | **Zero memory traffic**; loop runs entirely in ALU |
| **All-Submasks-of-All-Masks** | $\mathbf{\Theta(3^N)}$ | $\mathcal{O}(1)$ | Nested ALU loop | Contiguous 1D DP table access: `dp[sub]` and `dp[mask ^ sub]` |
| **Naive Mask-Pair Checking** | $\mathcal{O}(4^N) = \mathcal{O}(2^N \times 2^N)$ | $\mathcal{O}(1)$ | Nested loops testing `(A & B) == A` | Triggers massive redundant ALU cycles |

---

### 3.2 Micro-Architectural Deep-Dive: The Submask Decrement-AND Loop

Let us inspect the compiled x86-64 machine code for the submask iteration idiom:
```csharp
sub = (sub - 1) & mask;
```
On an x86-64 CPU (with `sub` in register `EAX` and `mask` in `EDX`), this compiles to:
```assembly
.loop:
    ; ... process sub in EAX ...
    dec   eax          ; sub = sub - 1 (1 clock cycle)
    and   eax, edx     ; sub = sub & mask (1 clock cycle)
    jnz   .loop        ; jump back if sub > 0 (1 cycle)
```
- **Total Loop Overhead:** Exactly **2 to 3 clock cycles** per submask!
- Because no data is read from or written to RAM during the transition, the loop achieves maximum theoretical Instructions Per Cycle (IPC).

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: Submask Iteration on `mask = 1010_2` (Decimal 10)
**Parent Mask:** `1010_2` (decimal $10$). Set bits at indices 3 and 1.
Expected Submasks: $2^2 = 4$ submasks: $\{10, 8, 2, 0\}$.

```
                  SUBMASK TRANSITION EXECUTION TRACE
                  
   Step   Current sub    sub - 1 (Binary)   (sub - 1) & mask (Binary)   Next sub Value
  +-----+--------------+------------------+---------------------------+----------------+
  |  1  | 1010_2 (10)  | 1001_2 (9)       | 1001 & 1010 = 1000_2 (8)  | 8              |
  |  2  | 1000_2 (8)   | 0111_2 (7)       | 0111 & 1010 = 0010_2 (2)  | 2              |
  |  3  | 0010_2 (2)   | 0001_2 (1)       | 0001 & 1010 = 0000_2 (0)  | 0 (Loop Exits) |
  +-----+--------------+------------------+---------------------------+----------------+
   Result: Exactly the 3 non-empty submasks {10, 8, 2} in strictly descending order,
   followed by 0.
```

- In Step 2, `8 - 1 = 7` (`0111_2`). Notice that bits 0 and 2 are 1s in `7`, but they were **never present in the parent mask** `1010_2`.
- ANDing with `1010_2` instantly prunes those alien bits, leaving strictly `0010_2` ($2$).

---

### 4.2 Canonical Walkthrough 2: All Submask Combinations for $N = 3$
Let $N = 3$. There are $2^3 = 8$ masks. Let us verify the total number of submasks:

| Mask $M$ | Binary | $\text{PopCount}(M)$ | Number of Submasks ($2^k$) | List of Submasks |
| :---: | :---: | :---: | :---: | :--- |
| **0** | `000` | 0 | $2^0 = 1$ | `{0}` |
| **1** | `001` | 1 | $2^1 = 2$ | `{1, 0}` |
| **2** | `010` | 1 | $2^1 = 2$ | `{2, 0}` |
| **3** | `011` | 2 | $2^2 = 4$ | `{3, 2, 1, 0}` |
| **4** | `100` | 1 | $2^1 = 2$ | `{4, 0}` |
| **5** | `101` | 2 | $2^2 = 4$ | `{5, 4, 1, 0}` |
| **6** | `110` | 2 | $2^2 = 4$ | `{6, 4, 2, 0}` |
| **7** | `111` | 3 | $2^3 = 8$ | `{7, 6, 5, 4, 3, 2, 1, 0}` |

$$\text{Total Submasks} = 1 + 2 + 2 + 4 + 2 + 4 + 4 + 8 = \mathbf{27} = \mathbf{3^3} \quad (\text{Proven!})$$

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Minimum Cost to Partition a Set into Cliques
- **Problem Statement:** You are given an undirected graph with $N \le 15$ vertices. You want to partition the vertices into the minimum number of cliques (complete subgraphs).
- **Submask DP Strategy:**
  1. Precompute `isClique[mask]` for all $2^N$ masks in $\mathcal{O}(N^2 2^N)$ time.
  2. Define $dp[\text{mask}]$: Minimum cliques to partition the subset of vertices in `mask`.
  3. Base case: $dp[0] = 0$.
  4. Recurrence: For each `mask`, iterate through all submasks `sub`:
     $$\text{If } \text{isClique}[\text{sub}], \quad dp[\text{mask}] = \min(dp[\text{mask}], 1 + dp[\text{mask} \setminus \text{sub}])$$
  5. Total Time: $\mathcal{O}(3^N)$. For $N = 15$, $3^{15} \approx 14.3 \times 10^6$ operations, executing in under 0.05 seconds!

### Exercise 5.2: Gosper's Hack for Fixed-Size Subsets ($\binom{N}{K}$)
- **Problem Statement:** How can we iterate through all subsets of size $K$ without checking all $2^N$ masks?
- **Gosper's Hack Idiom:**
  ```csharp
  int mask = (1 << k) - 1; // Initial smallest mask with k bits
  while (mask < (1 << n))
  {
      // Process mask with exactly k bits
      int c = mask & -mask;
      int r = mask + c;
      mask = (((r ^ mask) >> 2) / c) | r;
  }
  ```
  Iterates through only the $\binom{N}{K}$ valid masks in $\mathcal{O}(\binom{N}{K})$ time!

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```mermaid
flowchart TD
    Task["Bitmask Combinatorial Task"] --> Q1{"Do you need all subsets of a set of size N?"}
    Q1 -- "Yes (Power Set)" --> PS["Binary Counter: 0 to 2^N - 1<br/>O(N * 2^N) Time"]
    
    Q1 -- "No" --> Q2{"Do you need subsets of a fixed size K?"}
    Q2 -- "Yes" --> Gospers["Gosper's Hack<br/>O(C(N, K)) Time"]
    
    Q2 -- "No" --> Q3{"Do you need all submasks of a specific mask M?"}
    Q3 -- "Single Mask" --> SingleSub["for (int sub = M; sub > 0; sub = (sub - 1) & M)<br/>O(2^popcount(M)) Time"]
    
    Q3 -- "All Masks (Submask DP)" --> AllSub["Nested Submask Enumeration<br/>Runs in O(3^N) Time via Binomial Summation"]
```

### Industrial Systems Applications
1. **Access Control Lists (ACLs):** In cloud identity engines (AWS IAM, Azure RBAC), permissions are represented as bitmask action sets. Role inheritance checks if a user's role mask is a submask of required permissions in a single instruction: `(required & userRoles) == required`.
2. **Database Query Planners:** In cost-based query optimizers (System R algorithm), finding the optimal join order of $N$ tables enumerates subplans using submask DP in $\mathcal{O}(3^N)$ time.

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: The Decrement-AND Submask Mechanics
**Question:** Explain step-by-step why `(sub - 1) & mask` visits only valid submasks of `mask` in strictly descending order.
**Answer:** *Subtracting 1 from `sub` borrows from its lowest set bit $j$, flipping bit $j$ to 0 and all bits below $j$ to 1s. This produces an integer strictly smaller than `sub`, but potentially with set bits below $j$ that were not in the parent `mask`. Bitwise ANDing with `mask` immediately strips away all bits that are not present in `mask`, yielding the largest valid submask strictly smaller than `sub`. Because each step strictly decreases the value without skipping any valid submask in between, the loop visits all non-empty submasks in descending order until reaching 0.*

### Checkpoint 2: The Binomial Theorem Proof of $3^N$
**Question:** Prove using the Binomial Theorem that $\sum_{k=0}^N \binom{N}{k} 2^k = 3^N$.
**Answer:** *The Binomial Theorem states that $(x + y)^N = \sum_{k=0}^N \binom{N}{k} x^{N-k} y^k$. By setting $x = 1$ and $y = 2$, the identity becomes $(1 + 2)^N = \sum_{k=0}^N \binom{N}{k} 1^{N-k} 2^k = \sum_{k=0}^N \binom{N}{k} 2^k$. Simplifying the left-hand side yields $(3)^N = 3^N$. Because there are $\binom{N}{k}$ masks with $k$ set bits, and each has $2^k$ submasks, the total number of submask iterations across all masks is identically $3^N$.*

### Checkpoint 3: Combinatorial Ternary State Intuition
**Question:** Explain the intuitive combinatorial reason why the total number of $(\text{mask}, \text{submask})$ pairs is $3^N$.
**Answer:** *For every element $i \in \{0, \dots, N-1\}$, there are exactly three mutually exclusive possibilities for a valid pair where $\text{submask} \subseteq \text{mask}$: (1) element $i$ is not in the mask, (2) element $i$ is in the mask but omitted from the submask, or (3) element $i$ is present in both the mask and the submask. Because each of the $N$ elements independently makes one of these 3 choices, there are $3 \times 3 \times \dots \times 3 = 3^N$ total valid configurations.*

### Checkpoint 4: Handling the Empty Submask
**Question:** Why does the loop `for (int sub = mask; sub > 0; sub = (sub - 1) & mask)` terminate before processing `sub = 0`, and what happens if the loop condition is changed to `sub >= 0`?
**Answer:** *The condition `sub > 0` terminates when `sub` becomes 0. If one wrote `sub >= 0`, when `sub = 0`, the next iteration computes `(0 - 1) & mask = (-1) & mask = mask`, causing the loop to reset back to the original `mask` and create an **infinite loop**! To include the empty submask, one must either execute a single callback for 0 after the loop terminates or use a `do-while` loop with a break condition.*

### Checkpoint 5: Bitmask Deduplication in Subsets II
**Question:** In LeetCode 90, why does sorting the array and checking `i > 0 && nums[i] == nums[i-1] && (mask & (1 << (i-1))) == 0` prevent duplicate subsets?
**Answer:** *When identical elements exist (e.g. `[2, 2]`), choosing the first 2 or the second 2 alone produces identical subsets `{2}`. By enforcing that the second 2 can only be included if the first 2 is ALREADY included in the mask, we impose a canonical ordering. A mask that includes the second duplicate while omitting the first violates this canonical rule and is skipped, ensuring each unique multiset combination is generated exactly once.*

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 298 (Week 43)` |
| **Title** | Week 43 — Day 298: Bitmask Subset Enumeration: Submask Iteration Mechanics & The 3^N Invariant |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 43 Binary Arithmetic Bitwise Foundations |
| **Direct Prerequisite** | [day-297-xor-principle-linear-algebraic-duality-single](day-297-xor-principle-linear-algebraic-duality-single.md) |
| **Primary Concrete Artifacts** | `SubmaskEnumerationEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `SubmaskEnumerationEngine`.
- **Prerequisite Math & Syntax Refresher:** Two's complement arithmetic, submask iteration (`for (int s = m; s > 0; s = (s - 1) & m)` summing to $3^n$), Euclidean GCD, Bézout's identity, Fermat/Euler modular inverses, Chinese Remainder Theorem, and Sieve of Eratosthenes ($O(n \log \log n)$).
- **In Scope:** Bitwise foundations, submask enumeration, SIMD/SWAR/hardware intrinsics, number theory (primes, modular arithmetic, totient, Möbius), and linear algebra (Gaussian elimination / matrix exponentiation).
- **Out of Scope:** Side-channel-resistant cryptographic implementations and arbitrary-precision symbolic algebra engines.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** exact bit-vector or algebraic ring/field operation; **Interface:** `PopCount`, `ModPow`, `ModInverse`, `Sieve`, `MatMul`; **Representation:** 64-bit `ulong` words, `Vector256<T>`, or `long[,]` mod $M$; **Implementation:** branchless bit intrinsics, binary exponentiation, and segmented sieves.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: modulus $M > 1$ (prime $M$ for Fermat inverse; $\gcd(a, M) = 1$ for extended-GCD inverse); shift counts masked to `0..63`. Edge inputs: $0$, $1$, `int.MinValue`, negative dividends in C# `%` (remainder can be negative: use `((x % m) + m) % m`).

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Explicitly distinguish **Word-RAM** ($O(1)$ per 64-bit word op) from **Bit-Cost model** ($O(\log n)$ bit ops for addition, $O((\log n)^2)$ or $O(\log n \log \log n)$ for arbitrary-precision `BigInteger` multiplication).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small modulus ($M = 10^9 + 7$ or $M = 13$) computing $a^e \bmod M$, extended GCD, or iterating all submasks of `0b10110`. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | $0^0$, negative operand modulo (`-3 % 5 == -3` in C#), `1 << 32` shift-count masking in C#, and non-invertible residue when $\gcd(a, M) > 1$. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Intermediate overflow in `(a * b) % m` when $m \approx 10^{18}$ (requires `UInt128` in .NET 7+ instead of `ulong`) and naive trial division on $10^{12}$ primes. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Binary exponentiation invariant (`result * base^exp == a^e (mod m)`), Euclidean invariant (`gcd(a, b) == gcd(b, a % b)`), and sieve invariant (all composites $\le p^2$ are already marked).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Numerics.BitOperations`, `System.Runtime.Intrinsics` (`Vector128`/`Vector256`/`Avx2`/`ArmBase`), `System.Numerics.BigInteger`, `System.UInt128`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs`
  - `src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs`
  - `src/libraries/System.Private.CoreLib/src/System/UInt128.cs`
- **Runtime Guarantees, Optimizations & Limitations:** `BitOperations` compiles to single-cycle CPU instructions when supported; `UInt128` (.NET 7+) enables overflow-free 64-bit modular multiplication without `BigInteger` heap allocations. C# `%` is truncated remainder (keeps dividend sign), unlike Python's floored `%`.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random 64-bit integers, worst-case Fibonacci pairs for Euclidean GCD, and dense vs sparse bitmasks. |
| **Scaling Sizes (`n`)** | $N \in \{10^5, 10^6, 10^7\}$ operations or sieve limits up to $10^7$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `SubmaskEnumerationEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
