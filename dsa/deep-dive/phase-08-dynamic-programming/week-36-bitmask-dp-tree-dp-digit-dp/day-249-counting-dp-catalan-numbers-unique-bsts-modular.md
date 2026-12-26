---
title: "Week 36 — Day 249: Counting DP, Catalan Numbers, Unique BSTs & Modular Arithmetic (10^9 + 7)"
---

# Week 36 — Day 249: Counting DP, Catalan Numbers, Unique BSTs & Modular Arithmetic (10^9 + 7)

---

## 1. TEACH: Counting Semirings, Catalan Numbers & Modular Invariants

### The Paradigm Shift: Optimization vs. Counting Semirings

Throughout Dynamic Programming, we have primarily solved **Optimization Problems**:
- Shortest path, minimum edit distance, maximum knapsack profit, minimum matrix multiplication scalar operations.
- Algebraically, optimization operates over the **Tropical Semiring** $(\mathbb{R} \cup \{\infty\}, \min, +)$ or $(\mathbb{R} \cup \{-\infty\}, \max, +)$, where choice resolution uses $\min$ or $\max$, and subproblem combinations accumulate via addition.

In **Counting Dynamic Programming**, our objective is fundamentally different:
> Determine the **total number of distinct valid configurations**, paths, or structures that satisfy a given set of combinatorial constraints.

Algebraically, Counting DP operates over the standard **Counting Semiring** $(\mathbb{N}, +, \times)$:

```
+-----------------------------------------------------------------------------------+
| THE DUAL COMBINATORIAL PRINCIPLES OF COUNTING DP                                  |
+-----------------------------------------------------------------------------------+
| 1. THE ADDITION PRINCIPLE (Mutually Exclusive Branches -> SUM)                    |
|    If a set of configurations can be partitioned into disjoint subsets            |
|    S_1, S_2, ..., S_k such that S_i cap S_j = empty, then:                        |
|                     |S| = |S_1| + |S_2| + ... + |S_k|                             |
|    In DP: When picking between mutually exclusive moves, ADD the counts!          |
+-----------------------------------------------------------------------------------+
| 2. THE MULTIPLICATION PRINCIPLE (Independent Subproblems -> PRODUCT)              |
|    If constructing a configuration requires two independent decisions A and B,    |
|    where decision A has |A| valid choices and decision B has |B| valid choices,    |
|    the total number of composite configurations is:                               |
|                            |Total| = |A| x |B|                                    |
|    In DP: When combining independent left/right subtrees, MULTIPLY their counts!  |
+-----------------------------------------------------------------------------------+
```

---

### The Catalan Numbers: The Universal Sequence of Recursive Partitioning

Among all integer sequences in combinatorics, the **Catalan Numbers** ($C_0, C_1, C_2, C_3, \dots$) represent the canonical archetype of recursive partitioning.

```
Index n:    0    1    2    3    4     5     6      7       8        9         10
Catalan:    1    1    2    5   14    42   132    429   1,430    4,862     16,796
```

#### The Recursive Convolution Recurrence
Let $C_N$ denote the number of structurally unique Binary Search Trees (BSTs) that can be constructed using $N$ distinct keys labeled $1, 2, \dots, N$.

How do we construct a unique BST of size $N$?
We must pick a root node, say key $i \in [1, N]$:
1. By the binary search tree property, all keys strictly smaller than $i$ ($\{1, 2, \dots, i-1\}$) must reside in the **left subtree**. The left subtree contains exactly $i - 1$ nodes.
2. All keys strictly greater than $i$ ($\{i+1, i+2, \dots, N\}$) must reside in the **right subtree**. The right subtree contains exactly $N - i$ nodes.
3. The left and right subtrees are **completely independent**. By the Multiplication Principle, for a fixed root $i$, the number of unique trees is:
   $$\text{Trees}(\text{root } i) = C_{i-1} \times C_{N-i}$$
4. Since the choice of root $i \in [1, N]$ represents $N$ mutually exclusive configurations, by the Addition Principle, the total number of unique BSTs is the sum over all possible roots:

$$\mathbf{C_N = \sum_{i=1}^N C_{i-1} \cdot C_{N-i} = \sum_{k=0}^{N-1} C_k \cdot C_{N-1-k}} \quad (C_0 = 1)$$

This self-convolution recurrence is the mathematical signature of the Catalan sequence.

#### The Closed Form (Binomial Reflection)
Using generating functions or André's Reflection Principle over lattice paths, the recursive convolution resolves to the exact closed-form expression:

$$\mathbf{C_N = \frac{1}{N + 1} \binom{2N}{N} = \frac{(2N)!}{(N + 1)! \, N!}}$$

---

### The 6 Grand Catalan Isomorphisms

Any problem that can be decomposed into two independent subproblems of complementary sizes whose boundary cannot be crossed is isomorphic to the Catalan numbers:

```
+-----------------------------------------------------------------------------------+
| THE 6 GRAND CATALAN ISOMORPHISMS (All evaluate to C_N)                            |
+-----------------------------------------------------------------------------------+
| 1. Unique Binary Search Trees   | Number of structurally unique BSTs with N keys. |
| 2. Valid Parentheses Strings    | Valid balanced sequences of N pairs of ()'s.    |
| 3. Dyck Mountain Paths          | Paths from (0,0) to (2N,0) staying on or above  |
|                                 | the x-axis using steps (1, 1) and (1, -1).      |
| 4. Polygon Triangulations       | Number of ways to triangulate a convex polygon  |
|                                 | with N + 2 vertices using non-crossing chords.  |
| 5. Full Binary Trees            | Full binary trees with N + 1 leaves.            |
| 6. Non-Crossing Handshakes      | Ways for 2N people at a round table to shake    |
|                                 | hands simultaneously without crossing arms.     |
+-----------------------------------------------------------------------------------+
```

---

### Modular Arithmetic Invariants under Prime Modulus ($M = 10^9 + 7$)

Because counting configurations involves combinatorial multiplications, answer counts grow exponentially, quickly exceeding standard 64-bit integer limits (`ulong.MaxValue` $\approx 1.84 \times 10^{19}$).

Interview problems universally mandate returning the result **modulo $M = 10^9 + 7$** (or $998,244,353$).
$M = 10^9 + 7$ is chosen specifically because:
1. It is a **large prime number**, enabling division via Fermat's Little Theorem.
2. It fits comfortably inside a signed 32-bit integer (`int`), since $10^9 + 7 < 2^{31} - 1 \approx 2.14 \times 10^9$.

However, implementing modular arithmetic requires strict adherence to **Three Critical Systems Invariants**:

#### Invariant 1: The 64-Bit Multiplication Overflow Invariant
When multiplying two integers $a, b \in [0, M-1]$:
$$a \cdot b \approx (10^9 + 7)^2 \approx \mathbf{10^{18}}$$
In 32-bit arithmetic, values greater than $2.14 \times 10^9$ silently overflow into negative numbers!
**Mandatory Rule:** Always cast at least one operand to `long` before multiplying:
```csharp
int prod = (int)(((long)a * b) % M);
```

#### Invariant 2: The Negative Subtraction Underflow Invariant
In C#, the remainder operator `%` preserves the sign of the dividend (e.g., `(-4) % 10` evaluates to `-4`, not `6`).
If $a < b$, then $(a - b) \pmod M$ produces a negative integer, violating the mathematical field $\mathbb{Z}_M \in [0, M-1]$.
**Mandatory Rule:** Always add $M$ before applying the modulo operator:
```csharp
int diff = (int)(((a - b) % M + M) % M);
```

#### Invariant 3: Modular Division via Fermat's Little Theorem
In modular arithmetic, standard division $\frac{a}{b} \pmod M$ is mathematically invalid! For example:
$$\frac{6}{2} \equiv 3 \pmod 5, \quad \text{but } 6 \equiv 1 \pmod 5 \implies \frac{1}{2} \ne 3 \text{ in standard integers!}$$

To divide by $b$ modulo $M$, we must multiply by the **Modular Multiplicative Inverse** $b^{-1}$, defined as the unique integer such that:
$$b \cdot b^{-1} \equiv 1 \pmod M$$

**Fermat's Little Theorem:**
If $M$ is a prime number and $b \not\equiv 0 \pmod M$, then:
$$b^{M-1} \equiv 1 \pmod M$$
Multiplying both sides by $b^{-1}$:
$$b \cdot b^{M-2} \equiv 1 \pmod M \implies \mathbf{b^{-1} \equiv b^{M-2} \pmod M}$$

Using **Binary Exponentiation** (repeated squaring), we compute $b^{M-2} \pmod M$ in $\mathcal{O}(\log M) \approx 30$ CPU operations!

---

## 2. IMPLEMENT: Production-Grade Counting DP & Modular Engine (.NET 8+)

Below is the complete, self-contained C# (.NET 8+) implementation container housing `CountingDpCatalanEngine`. It provides:
1. `NumTrees`: [LeetCode 96] Unique Binary Search Trees via DP convolution in $\mathcal{O}(N^2)$ time.
2. `CatalanFormula`: Exact $C_N \pmod M$ in $\mathcal{O}(N)$ time using factorial precomputation and Fermat's modular inverse.
3. `GenerateTrees`: [LeetCode 95] Unique Binary Search Trees II generating all concrete `TreeNode` topologies.
4. `KnightProbability`: [LeetCode 688] Counting path probabilities across discrete chessboards.
5. Complete Modular Arithmetic Suite: `ModAdd`, `ModSub`, `ModMul`, `ModPow`, `ModInverse`.
6. Self-validating test harness in `Main()` with rich assertions.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace DynamicProgramming.Counting
{
    /// <summary>
    /// Self-contained definition for a binary tree node used in tree generation problems.
    /// </summary>
    public sealed class TreeNode
    {
        public int val;
        public TreeNode? left;
        public TreeNode? right;

        public TreeNode(int val = 0, TreeNode? left = null, TreeNode? right = null)
        {
            this.val = val;
            this.left = left;
            this.right = right;
        }
    }

    /// <summary>
    /// Production-grade engine implementing Counting Dynamic Programming, Catalan combinatorial
    /// convolutions, and modular arithmetic under prime modulus M = 10^9 + 7.
    /// </summary>
    public static class CountingDpCatalanEngine
    {
        public const int MOD = 1_000_000_007;

        // ====================================================================
        // SECTION A: MODULAR ARITHMETIC SUITE (Fermat's Inversion)
        // ====================================================================

        /// <summary>
        /// Computes (a + b) % mod handling potential 32-bit overflow.
        /// </summary>
        public static int ModAdd(long a, long b, int mod = MOD)
        {
            return (int)(((a % mod) + (b % mod) + mod) % mod);
        }

        /// <summary>
        /// Computes (a - b) % mod preventing negative underflow.
        /// </summary>
        public static int ModSub(long a, long b, int mod = MOD)
        {
            return (int)(((a % mod) - (b % mod) + mod) % mod);
        }

        /// <summary>
        /// Computes (a * b) % mod with mandatory 64-bit casting to prevent intermediate overflow.
        /// </summary>
        public static int ModMul(long a, long b, int mod = MOD)
        {
            return (int)(((a % mod) * (b % mod)) % mod);
        }

        /// <summary>
        /// Computes (baseVal^exp) % mod in O(log exp) time via Binary Exponentiation.
        /// </summary>
        public static int ModPow(long baseVal, long exp, int mod = MOD)
        {
            long res = 1;
            long b = baseVal % mod;

            while (exp > 0)
            {
                if ((exp & 1) == 1)
                {
                    res = (res * b) % mod;
                }
                b = (b * b) % mod;
                exp >>= 1;
            }

            return (int)res;
        }

        /// <summary>
        /// Computes the modular multiplicative inverse b^(-1) % mod via Fermat's Little Theorem:
        /// b^(-1) == b^(mod - 2) % mod. Valid strictly when mod is prime and b != 0.
        /// </summary>
        public static int ModInverse(long b, int mod = MOD)
        {
            if (b % mod == 0)
            {
                throw new DivideByZeroException("Modular inverse does not exist for multiples of mod.");
            }
            return ModPow(b, mod - 2, mod);
        }

        // ====================================================================
        // SECTION B: UNIQUE BINARY SEARCH TREES (LeetCode 96)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 96 (Unique Binary Search Trees):
        /// Returns the number of structurally unique BSTs that store values 1 to n.
        /// Implements Catalan self-convolution in O(N^2) time and O(N) space.
        /// </summary>
        /// <param name="n">Number of nodes.</param>
        /// <returns>Number of unique BSTs.</returns>
        public static int NumTrees(int n)
        {
            if (n <= 1) return 1;

            // dp[i] stores the Catalan number C_i
            int[] dp = new int[n + 1];
            dp[0] = 1;
            dp[1] = 1;

            for (int len = 2; len <= n; len++)
            {
                // Sum over all possible roots i in [1, len]
                // Left subtree has i - 1 nodes; Right subtree has len - i nodes
                for (int root = 1; root <= len; root++)
                {
                    dp[len] += dp[root - 1] * dp[len - root];
                }
            }

            return dp[n];
        }

        /// <summary>
        /// Computes the N-th Catalan Number modulo mod in O(N) time using
        /// the closed-form formula: C_N = (1 / (N + 1)) * (2N choose N).
        /// </summary>
        public static int CatalanFormula(int n, int mod = MOD)
        {
            if (n <= 1) return 1;

            // Precompute factorials up to 2n
            long[] fact = new long[2 * n + 1];
            fact[0] = 1;
            for (int i = 1; i <= 2 * n; i++)
            {
                fact[i] = ModMul(fact[i - 1], i, mod);
            }

            // Numerator = (2n)!
            long numerator = fact[2 * n];

            // Denominator = (n + 1)! * n!
            long denom = ModMul(fact[n + 1], fact[n], mod);

            // Result = numerator * denom^(-1) % mod
            long denomInv = ModInverse(denom, mod);
            return ModMul(numerator, denomInv, mod);
        }

        // ====================================================================
        // SECTION C: UNIQUE BINARY SEARCH TREES II (LeetCode 95)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 95 (Unique Binary Search Trees II):
        /// Generates all structurally unique BSTs that store values 1 to n.
        /// Returns the exact list of constructed root nodes.
        /// </summary>
        public static IList<TreeNode?> GenerateTrees(int n)
        {
            if (n == 0) return new List<TreeNode?>();
            return BuildTrees(1, n);
        }

        private static List<TreeNode?> BuildTrees(int start, int end)
        {
            List<TreeNode?> list = new List<TreeNode?>();

            if (start > end)
            {
                list.Add(null);
                return list;
            }

            // Test every value in [start, end] as root
            for (int rootVal = start; rootVal <= end; rootVal++)
            {
                // Generate all valid left and right subtrees independently
                var leftSubtrees = BuildTrees(start, rootVal - 1);
                var rightSubtrees = BuildTrees(rootVal + 1, end);

                // Multiply left and right combinations
                foreach (var left in leftSubtrees)
                {
                    foreach (var right in rightSubtrees)
                    {
                        TreeNode root = new TreeNode(rootVal, left, right);
                        list.Add(root);
                    }
                }
            }

            return list;
        }

        // ====================================================================
        // SECTION D: KNIGHT PROBABILITY IN CHESSBOARD (LeetCode 688)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 688: Knight Probability in Chessboard.
        /// Demonstrates Counting DP across 2D spatial transitions:
        /// Computes probability that a knight remains on an n x n board after k moves.
        /// </summary>
        public static double KnightProbability(int n, int k, int row, int column)
        {
            // 8 valid knight move deltas
            int[][] directions = new int[][]
            {
                new[] { -2, -1 }, new[] { -2, 1 },
                new[] { -1, -2 }, new[] { -1, 2 },
                new[] {  1, -2 }, new[] {  1, 2 },
                new[] {  2, -1 }, new[] {  2, 1 }
            };

            // dp[r, c] stores the probability of knight being at cell (r, c)
            double[,] dp = new double[n, n];
            dp[row, column] = 1.0;

            for (int step = 0; step < k; step++)
            {
                double[,] nextDp = new double[n, n];

                for (int r = 0; r < n; r++)
                {
                    for (int c = 0; c < n; c++)
                    {
                        if (dp[r, c] == 0) continue;

                        double probPerMove = dp[r, c] / 8.0;

                        foreach (var dir in directions)
                        {
                            int nr = r + dir[0];
                            int nc = c + dir[1];

                            if (nr >= 0 && nr < n && nc >= 0 && nc < n)
                            {
                                nextDp[nr, nc] += probPerMove;
                            }
                        }
                    }
                }

                dp = nextDp;
            }

            // Sum all probabilities of remaining on the board
            double totalProb = 0.0;
            for (int r = 0; r < n; r++)
            {
                for (int c = 0; c < n; c++)
                {
                    totalProb += dp[r, c];
                }
            }

            return totalProb;
        }

        // ====================================================================
        // SECTION E: VERIFICATION HARNESS & TEST SUITE
        // ====================================================================

        public static void Main()
        {
            Console.WriteLine("Executing CountingDpCatalanEngine verification suite...");

            // 1. Modular Arithmetic Verification
            // 10^9 + 5 + 10^9 + 6 % MOD
            int sum = ModAdd(1_000_000_005, 1_000_000_006);
            Debug.Assert(sum == 4, $"ModAdd failed, expected 4, got {sum}");

            // Negative subtraction
            int diff = ModSub(3, 10);
            Debug.Assert(diff == MOD - 7, $"ModSub failed, expected {MOD - 7}, got {diff}");

            // Modular inverse: 2^(-1) % MOD -> 2 * inv % MOD == 1
            int inv2 = ModInverse(2);
            Debug.Assert(ModMul(2, inv2) == 1, "Modular inverse of 2 must satisfy 2 * inv2 = 1 % MOD.");

            // Modular inverse of 7
            int inv7 = ModInverse(7);
            Debug.Assert(ModMul(7, inv7) == 1, "Modular inverse of 7 must satisfy 7 * inv7 = 1 % MOD.");

            // 2. Catalan Numbers & NumTrees Verification (LeetCode 96)
            // C_0 = 1, C_1 = 1, C_2 = 2, C_3 = 5, C_4 = 14, C_5 = 42
            Debug.Assert(NumTrees(1) == 1, "C_1 must be 1.");
            Debug.Assert(NumTrees(2) == 2, "C_2 must be 2.");
            Debug.Assert(NumTrees(3) == 5, "C_3 must be 5.");
            Debug.Assert(NumTrees(4) == 14, "C_4 must be 14.");
            Debug.Assert(NumTrees(5) == 42, "C_5 must be 42.");
            Debug.Assert(NumTrees(6) == 132, "C_6 must be 132.");
            Debug.Assert(NumTrees(7) == 429, "C_7 must be 429.");

            // 3. Formula Equivalence Test: NumTrees DP vs Closed-Form CatalanFormula
            for (int i = 1; i <= 10; i++)
            {
                int dpVal = NumTrees(i);
                int formulaVal = CatalanFormula(i);
                Debug.Assert(dpVal == formulaVal, $"Catalan mismatch at N={i}: DP={dpVal}, Formula={formulaVal}");
            }

            // 4. Unique BSTs II (Tree Generation) Verification (LeetCode 95)
            var trees3 = GenerateTrees(3);
            Debug.Assert(trees3.Count == 5, $"GenerateTrees(3) must return exactly 5 trees, got {trees3.Count}");

            var trees4 = GenerateTrees(4);
            Debug.Assert(trees4.Count == 14, $"GenerateTrees(4) must return exactly 14 trees, got {trees4.Count}");

            // 5. Knight Probability Verification (LeetCode 688)
            // n = 3, k = 2, r = 0, c = 0 -> 0.0625
            double prob1 = KnightProbability(3, 2, 0, 0);
            Debug.Assert(Math.Abs(prob1 - 0.0625) < 1e-6, $"KnightProbability failed, got {prob1}");

            // n = 1, k = 0, r = 0, c = 0 -> 1.0
            double prob2 = KnightProbability(1, 0, 0, 0);
            Debug.Assert(Math.Abs(prob2 - 1.0) < 1e-6, "0 moves must yield probability 1.0.");

            Console.WriteLine("All CountingDpCatalanEngine assertions verified successfully.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic Invariants & The 5-Dimension Staff Deep-Dive

### Invariant 1: The Root Partition Disjointness Invariant

In constructing all unique BSTs from keys $\{1, \dots, N\}$, why does summing over each root $r \in [1, N]$ produce an exact, non-overlapping partition?

**Theorem (Root Partition Disjointness):**
Let $T_A$ and $T_B$ be two binary search trees with keys $\{1, \dots, N\}$.
If $\text{root}(T_A) \ne \text{root}(T_B)$, then $T_A$ and $T_B$ are structurally distinct trees.

**Proof:**
By definition of tree equality, two trees are identical if and only if their root values are identical and their respective left and right subtrees are identical.
Since $\text{root}(T_A) \ne \text{root}(T_B)$, the equality test immediately evaluates to false at the root node.

Therefore, the set of all unique BSTs $\mathcal{T}_N$ is the disjoint union of trees partitioned by their root key:
$$\mathcal{T}_N = \bigsqcup_{r=1}^N \mathcal{T}(r) \implies |\mathcal{T}_N| = \sum_{r=1}^N |\mathcal{T}(r)|$$

Zero duplicate trees are generated across different root branches.

---

### Invariant 2: Multiplicative Subtree Independence

Once a root key $r$ is selected:
- The left subtree must be built using keys $\{1, \dots, r-1\}$.
- The right subtree must be built using keys $\{r+1, \dots, N\}$.

**Key Structural Lemma:**
The number of unique BSTs that can be formed from an ordered set of $K$ distinct numbers depends **only on the count $K$**, completely independent of the actual numerical values of the keys!

For example:
- Constructing BSTs from keys $\{1, 2, 3\}$ ($K = 3$) produces 5 unique topologies.
- Constructing BSTs from keys $\{100, 200, 300\}$ ($K = 3$) produces the exact same 5 unique topologies because BST insertion and structure depend strictly on relative order ($<$ vs $>$) rather than absolute values.

Because the left subtree of size $r - 1$ can take any of $C_{r-1}$ shapes, and the right subtree of size $N - r$ can take any of $C_{N-r}$ shapes independently, the Cartesian product yields:
$$|\mathcal{T}(r)| = C_{r-1} \times C_{N-r}$$

---

### Invariant 3: Fermat Primality Precondition for Modular Inverses

When dividing by integer $b$ modulo $M$, Fermat's Little Theorem guarantees:
$$b^{-1} \equiv b^{M-2} \pmod M$$
**Precondition:** This congruence holds if and only if $M$ is a prime number and $\gcd(b, M) == 1$.

Since $M = 10^9 + 7$ is prime, every integer $b \in [1, M-1]$ is coprime to $M$. Thus, every non-zero denominator in combinatorial formulas has a unique, well-defined multiplicative inverse!

---

### The 5-Dimension Staff Deep-Dive

| Dimension | DP Convolution ($\mathcal{O}(N^2)$) | Closed-Form Formula ($\mathcal{O}(N)$) | Direct Tree Generation ([LC 95]) | Matrix Exponentiation |
| :--- | :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $\mathcal{O}(N^2)$ scalar additions and multiplications. | $\mathbf{\mathcal{O}(N)}$ precomputing factorials + $\mathcal{O}(\log M)$ inverse. | $\mathcal{O}(N \cdot C_N) = \mathbf{\mathcal{O}\left(\frac{4^N}{\sqrt{N}}\right)}$ exponential! | $\mathcal{O}(K^3 \log N)$ for linear recurrences. |
| **2. Space Complexity** | $\mathcal{O}(N)$ contiguous 1D array. | $\mathcal{O}(N)$ factorial arrays. | $\mathcal{O}(N \cdot C_N)$ heap memory storing all tree nodes. | $\mathcal{O}(K^2)$ matrix size. |
| **3. Numerical Limits** | Computes exact integer values for $N \le 19$ (fits in `long.MaxValue`). | Computes modulo $10^9 + 7$ for $N \le 10^6$ in milliseconds! | Crashes with OutOfMemoryException for $N \ge 15$. | Handles $N \le 10^{18}$ modulo $M$. |
| **4. Modulo Safety** | Additive modulo operations require careful underflow/overflow guards. | Modular division requires Fermat's Little Theorem or Extended GCD. | No modulo needed; produces concrete object references. | Repeated matrix multiplications modulo $M$. |
| **5. Core Application** | Small-scale count DP ([LC 96], [LC 688]). | Large-scale competitive programming ($N = 10^5$). | Concrete AST construction in compilers. | Fibonacci and linear recurrence acceleration. |

---

## 4. DEMONSTRATE: Visual State Transitions & Catalan Convolution Traces

### Trace 1: The 5 Unique BST Topologies for $N = 3$

Let keys be $\{1, 2, 3\}$. We partition by root:

```
Root = 1 (Left: 0 keys, Right: 2 keys -> C_0 * C_2 = 1 * 2 = 2 trees)
    1               1
     \               \
      2               3
       \             /
        3           2

Root = 2 (Left: 1 key, Right: 1 key -> C_1 * C_1 = 1 * 1 = 1 tree)
        2
       / \
      1   3

Root = 3 (Left: 2 keys, Right: 0 keys -> C_2 * C_0 = 2 * 1 = 2 trees)
        3               3
       /               /
      2               1
     /                 \
    1                   2

TOTAL UNIQUE TREES FOR N = 3: 2 + 1 + 2 = 5 trees!
```

---

### Trace 2: Binary Exponentiation for Modular Inverse of $2 \pmod{10^9 + 7}$

We wish to compute $2^{-1} \equiv 2^{M-2} \equiv 2^{10^9 + 5} \pmod{10^9 + 7}$.
$M - 2 = 1,000,000,005 = (111011100110101100101000000101)_2$ in binary.

```
Binary Exponentiation Algorithm:
Initialize: res = 1, base = 2, exp = 1,000,000,005.

At each step:
- If exp is odd: res = (res * base) % MOD
- base = (base * base) % MOD
- exp >>= 1

Final Result:
res = 500,000,004.

Verification:
(2 * 500,000,004) % (10^9 + 7) = 1,000,000,008 % 1,000,000,007 = 1!
Fermat's modular inverse is mathematically verified.
```

---

## 5. PRACTICE: Canonical Counting Problems & Comparative Solutions

### Problem 1: Unique Binary Search Trees ([LeetCode 96] - Medium)

- **Problem Description:** Given an integer $n$, return the number of structurally unique BSTs which have exactly $n$ nodes of unique values from $1$ to $n$.
- **Complexity:** $\mathcal{O}(N^2)$ time, $\mathcal{O}(N)$ space.

```csharp
public int NumTrees(int n) 
{
    int[] G = new int[n + 1];
    G[0] = 1;
    G[1] = 1;

    for (int i = 2; i <= n; i++) 
    {
        for (int j = 1; j <= i; j++) 
        {
            G[i] += G[j - 1] * G[i - j];
        }
    }

    return G[n];
}
```

---

### Problem 2: Knight Probability in Chessboard ([LeetCode 688] - Medium)

- **Problem Description:** A knight is on an $n \times n$ chessboard. Find the probability that the knight remains on the board after making $k$ random moves.
- **Key Strategy:** Space-compressed 2D DP rolling forward over $k$ time steps.

```csharp
public double KnightProbability(int n, int k, int row, int column) 
{
    int[][] moves = new int[][]
    {
        new[] {-2,-1}, new[] {-2,1}, new[] {-1,-2}, new[] {-1,2},
        new[] {1,-2}, new[] {1,2}, new[] {2,-1}, new[] {2,1}
    };

    double[,] dp = new double[n, n];
    dp[row, column] = 1.0;

    for (int step = 0; step < k; step++) 
    {
        double[,] next = new double[n, n];
        for (int r = 0; r < n; r++) 
        {
            for (int c = 0; c < n; c++) 
            {
                if (dp[r, c] == 0) continue;
                double prob = dp[r, c] / 8.0;
                foreach (var m in moves) 
                {
                    int nr = r + m[0], nc = c + m[1];
                    if (nr >= 0 && nr < n && nc >= 0 && nc < n) 
                    {
                        next[nr, nc] += prob;
                    }
                }
            }
        }
        dp = next;
    }

    double total = 0;
    for (int r = 0; r < n; r++)
        for (int c = 0; c < n; c++)
            total += dp[r, c];

    return total;
}
```

---

## 6. CONNECT: Compiler AST Grammar Ambiguity & Public-Key Cryptography

### 1. Compiler Abstract Syntax Tree (AST) Grammar Ambiguity

In compiler frontend engineering (Roslyn C#, Clang/LLVM C++, GCC):
- Consider the expression:
  $$A + B \times C + D$$
- If an operator grammar lacks explicit operator precedence or associativity rules, the parser faces the exact **Catalan Parenthesization Problem**:
  - For an expression with $N$ binary operators, there are exactly $C_N$ structurally distinct Abstract Syntax Trees (ASTs) that can parse the expression!
- For $N = 10$, $C_{10} = 16,796$ possible parse trees exist.
- Compiler parser generators (Yacc, Bison, ANTLR) use **Counting DP** to detect grammar ambiguities:
  - If the parse-tree count for a canonical token sequence exceeds $1$, the grammar contains a **Shift/Reduce or Reduce/Reduce conflict**, prompting the compiler engineer to add precedence declarations.

```
AMBIGUOUS PARSE-TREE CONFLICT:
Expression: "A - B - C"
Tree 1 (Left-Associative):   ((A - B) - C) -> Subtraction evaluates left-to-right (Correct)
Tree 2 (Right-Associative):  (A - (B - C)) -> Evaluates right-to-left (Incorrect semantics!)
Count DP evaluates |ParseTrees| = C_2 = 2 -> Flags ambiguity conflict!
```

---

### 2. Public-Key Cryptography (RSA & Diffie-Hellman Key Exchange)

In asymmetric cryptography and TLS/HTTPS handshakes:
- RSA encryption relies on modular exponentiation over large integers:
  $$C = M^e \pmod N$$
- Decryption relies on computing modular multiplicative inverses:
  $$d \equiv e^{-1} \pmod{\phi(N)}$$
- The fast binary exponentiation algorithm (`ModPow`) and Fermat's / Extended Euclidean modular inverse (`ModInverse`) implemented in `CountingDpCatalanEngine` are the exact foundational mathematical routines executed by every OpenSSL and .NET Cryptography provider during TLS session key derivation.

---

## 7. CHECKPOINT: Comprehensive Self-Assessment & Mastery Key

### Technical Verification Questions

#### Question 1
What is the fundamental difference between the Tropical Semiring used in Optimization DP and the Counting Semiring used in Counting DP?
- **A)** Optimization DP runs on floating-point numbers, while Counting DP runs on negative integers.
- **B)** Optimization DP resolves choices using $\min$ or $\max$ and accumulates additions, whereas Counting DP resolves disjoint branches using addition ($\sum$) and combines independent subproblems using multiplication ($\prod$).
- **C)** Optimization DP cannot be memoized.
- **D)** Counting DP is only applicable to strings.

#### Question 2
What is the recursive self-convolution formula for the $N$-th Catalan Number?
- **A)** $C_N = 2 \cdot C_{N-1} + 1$
- **B)** $C_N = \sum_{k=0}^{N-1} C_k \cdot C_{N-1-k}$ with $C_0 = 1$
- **C)** $C_N = C_{N-1} + C_{N-2}$
- **D)** $C_N = N!$

#### Question 3
Why does finding the number of unique Binary Search Trees with $N$ keys evaluate to the $N$-th Catalan Number?
- **A)** Because choosing any root $i \in [1, N]$ splits keys into a left subtree of size $i - 1$ and a right subtree of size $N - i$, whose independent configurations multiply, summing over all possible roots.
- **B)** Because all binary search trees have the same height.
- **C)** Because $N$ keys can only be arranged in sorted order.
- **D)** Because binary trees have at most 2 children.

#### Question 4
Why is it mandatory to cast operands to 64-bit integers (`long`) before multiplying two numbers modulo $M = 10^9 + 7$?
- **A)** Because 32-bit integers cannot store negative numbers.
- **B)** Because two numbers up to $10^9$ can produce an intermediate product of $10^{18}$, which exceeds the 32-bit signed integer limit ($2.14 \times 10^9$) and causes silent integer overflow.
- **C)** Because the modulo operator only works on `long`.
- **D)** Because the CLR requires 64-bit alignment for prime numbers.

#### Question 5
How do we safely perform modular subtraction $(a - b) \pmod M$ in C# to prevent negative results?
- **A)** `Math.Abs(a - b) % M`
- **B)** `((a - b) % M + M) % M`
- **C)** `(a - b) * -1`
- **D)** `(a - b) / M`

#### Question 6
Under what condition can Fermat's Little Theorem ($b^{-1} \equiv b^{M-2} \pmod M$) be used to compute the modular multiplicative inverse of $b$?
- **A)** Only when $b$ is an even number.
- **B)** When the modulus $M$ is a prime number and $b \not\equiv 0 \pmod M$.
- **C)** Only when $b < 100$.
- **D)** When $b$ is equal to $M$.

#### Question 7
What is the time complexity of computing $b^{M-2} \pmod M$ using Binary Exponentiation?
- **A)** $\mathcal{O}(M)$
- **B)** $\mathcal{O}(\sqrt{M})$
- **C)** $\mathcal{O}(\log M)$ (approximately 30 operations for $M = 10^9 + 7$)
- **D)** $\mathcal{O}(1)$

#### Question 8
Which of the following combinatorial problems is NOT isomorphic to the Catalan Numbers?
- **A)** Number of valid balanced parentheses strings with $N$ pairs of brackets.
- **B)** Number of unique Binary Search Trees with $N$ nodes.
- **C)** Number of permutations of an array of $N$ distinct elements.
- **D)** Number of ways to triangulate a convex polygon with $N + 2$ vertices.

#### Question 9
In [LeetCode 688] (Knight Probability in Chessboard), why does the probability of each move divide by 8?
- **A)** Because a chessboard has 8 columns.
- **B)** Because a knight has 8 possible moves, and each move is chosen uniformly at random with probability $\frac{1}{8}$.
- **C)** Because there are 8 pawns on the board.
- **D)** Because the knight moves in an L-shape of 8 squares.

#### Question 10
In compiler design, what does a Catalan number explosion in parse-tree counts indicate?
- **A)** That the compiler has run out of disk space.
- **B)** That an expression grammar lacks precedence or associativity rules, creating exponential ambiguity in how binary operators can be parenthesized.
- **C)** That the source code contains a syntax error.
- **D)** That the source file is encoded in UTF-16.

---

### Mastery Key & Detailed Explanations

1. **B is correct.** Optimization DP minimizes/maximizes over candidate branches. Counting DP uses the addition rule for mutually exclusive events and the product rule for independent sub-events.
2. **B is correct.** $C_N = \sum_{k=0}^{N-1} C_k \cdot C_{N-1-k}$ is the fundamental Catalan recurrence, summing the product of subproblems of complementary sizes $k$ and $N - 1 - k$.
3. **A is correct.** The root key $i$ uniquely partitions the remaining keys into $\{1 \dots i-1\}$ (left) and $\{i+1 \dots N\}$ (right). By independence, counts multiply: $C_{i-1} \times C_{N-i}$. Summing over all $i \in [1, N]$ yields $C_N$.
4. **B is correct.** $(10^9)^2 = 10^{18}$. Signed 32-bit integers cap at $2^{31}-1 \approx 2.14 \times 10^9$. Multiplying in 32-bit arithmetic silently wraps into negative numbers before `% M` is evaluated.
5. **B is correct.** Adding $M$ before the second modulo ensures negative dividends are mapped back to their proper non-negative residue class in $[0, M-1]$.
6. **B is correct.** Fermat's Little Theorem states that if $M$ is prime and $\gcd(b, M) == 1$, $b^{M-1} \equiv 1 \pmod M \implies b^{-1} \equiv b^{M-2} \pmod M$.
7. **C is correct.** Repeated squaring halves the exponent at each step, taking $\lfloor \log_2(10^9 + 5) \rfloor \approx 30$ iterations.
8. **C is correct.** The number of permutations of $N$ elements is $N!$ (factorial), which is vastly larger than the Catalan numbers ($C_N \sim \frac{4^N}{N^{3/2}\sqrt{\pi}}$).
9. **B is correct.** Since the knight selects one of its 8 moves with equal probability, the probability of reaching any neighbor from cell $(r, c)$ is $P(r, c) \times \frac{1}{8}$.
10. **B is correct.** Without operator precedence or associativity rules, an expression of $N$ binary operations can be parenthesized in $C_N$ ways, creating parse-tree ambiguity.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 249 (Week 36)` |
| **Title** | Week 36 — Day 249: Counting DP, Catalan Numbers, Unique BSTs & Modular Arithmetic (10^9 + 7) |
| **Phase / Week** | Phase 08 Dynamic Programming — Week 36 Bitmask Dp Tree Dp Digit Dp |
| **Direct Prerequisite** | [day-248-digit-dp-foundations-count-numbers-range-l-r](day-248-digit-dp-foundations-count-numbers-range-l-r.md) |
| **Primary Concrete Artifacts** | `TreeNode`, `CountingDpCatalanEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `TreeNode`, `CountingDpCatalanEngine`.
- **Prerequisite Math & Syntax Refresher:** Optimal substructure, overlapping subproblems, DAG topological evaluation order, Bellman recurrence equations, and state-space compression (rolling 1D rows).
- **In Scope:** 1D/2D/string/knapsack/interval/bitmask/tree/digit/probability DP, top-down memoization vs bottom-up tabulation, and solution reconstruction.
- **Out of Scope:** Convex-hull / Knuth / Aliens DP optimizations (covered in Phase 14).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** optimal value (or count/probability) over a finite state DAG; **Interface:** `Solve(input)`, `ReconstructPath()`; **Representation:** memo table (`dp[]` / `dp[,]`) or rolling rows (`prev[]`, `curr[]`) + parent pointers; **Implementation:** topological nested loops with explicit base cases.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: subproblem dependency graph must be acyclic (DAG). Distinguish `UNVISITED` sentinel from valid `0` or negative optimal values; specify `INF`/`-INF` sentinels that cannot overflow when incremented.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Time = $(\#\text{states}) \times (\text{avg transitions per state})$. Explicitly flag **pseudopolynomial** complexity (e.g., $O(nW)$ in 0/1 Knapsack is exponential in the bit-length $\log_2 W$ of capacity $W$) and separate table space from rolling-array auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small $4 \times 5$ DP table (e.g., 4 items, capacity 5, or 2 short strings) filled cell-by-cell with transition arrows. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty input, capacity $W = 0$, unreachable target state (`INF`), and all-negative values in Kadane/path DP. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | 0/1 Knapsack iterated forward instead of backward in 1D rolling array (counterexample turning 0/1 into Unbounded Knapsack by reusing an item twice) and large $W = 10^9$ blowing up pseudopolynomial $O(nW)$ memory. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Tabulation invariant: before computing `dp[s]`, every predecessor state `dp[s']` on which `s` depends has already been finalized to its true optimal value.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No DP framework in .NET BCL; relies on flat `T[]` arrays, `Span<T>`, and `ArrayPool<T>` for rolling-buffer allocation.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (`Array.Fill`, `Array.Copy` for rolling-row resets)
- **Runtime Guarantees, Optimizations & Limitations:** Top-down `Dictionary<State, long>` memoization incurs hashing and boxing overhead; bottom-up flat 1D arrays (`dp[i * stride + j]`) or rolling rows (`prev`/`curr`) eliminate GC allocations and enable hardware prefetching.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random weights/strings, worst-case full-table evaluation, and sparse reachable states (comparing memoization vs tabulation). |
| **Scaling Sizes (`n`)** | $N \in \{10^2, 10^3, 5 \times 10^3\}$ (or $N \in \{12, 16, 20\}$ for $O(2^N)$ bitmask DP). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `TreeNode`, `CountingDpCatalanEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten 2D `dp[,]` into 1D `T[]`, apply rolling-row space reduction (from $O(NM)$ to $O(\min(N, M))$) when reconstruction isn't needed, and keep inner loops sequential in memory.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
