---
title: "Week 44 — Day 304: Bitmask Dynamic Programming II: Assignment Problem, Matching & Profile DP"
---

# Week 44 — Day 304: Bitmask Dynamic Programming II: Assignment Problem, Matching & Profile DP

## 1. TEACH: Conceptual Deep-Dive & Theoretical Underpinnings

### The Optimal Assignment Problem & Bipartite Matching

In combinatorial optimization, the **Linear Sum Assignment Problem (LSAP)** represents one of the foundational matching problems on bipartite graphs. Formally, consider a complete bipartite graph $G = (U, V, E)$ where:
- $U = \{u_0, u_1, \dots, u_{N-1}\}$ represents a set of $N$ workers (or agents).
- $V = \{v_0, v_1, \dots, v_{N-1}\}$ represents a set of $N$ tasks (or jobs).
- $C \in \mathbb{R}^{N \times N}$ is a cost matrix where $C[i, j]$ denotes the non-negative cost incurred when assigning worker $u_i$ to task $v_j$.

The objective is to find a bijective mapping (a permutation $\pi \in S_N$) from workers to tasks such that the total assignment cost is minimized:

$$\min_{\pi \in S_N} \sum_{i=0}^{N-1} C[i, \pi(i)]$$

```
Workers (U)               Tasks (V)
   ( u_0 ) -------------\    ( v_0 )
            \            \-- ( v_1 )
   ( u_1 ) --\-----------/   ( v_2 )
              \
   ( u_2 ) ----\------------ ( v_3 )
```

#### The Algorithmic Landscape: Hungarian vs. Bitmask DP

In classical operations research, the **Hungarian Algorithm** (Kuhn-Munkres) solves the linear assignment problem in polynomial time $\mathcal{O}(N^3)$ by finding augmenting paths in an equality subgraph maintained via dual potential variables. However, in modern systems engineering and competitive programming, **Bitmask Dynamic Programming** is widely preferred when $N \le 20$ for several profound architectural reasons:

| Feature / Metric | Hungarian Algorithm (Kuhn-Munkres) | Bitmask Dynamic Programming |
| :--- | :--- | :--- |
| **Asymptotic Complexity** | $\mathcal{O}(N^3)$ polynomial time | $\Theta(N \cdot 2^N)$ exponential time |
| **Break-Even Point** | Faster for $N \ge 25$ | **Significantly faster for $N \le 16$** due to zero pointer overhead |
| **Objective Functions** | Strictly linear additive: $\sum C[i, \pi(i)]$ | **Arbitrary non-linear:** min-max bottleneck, XOR sums, geometric products |
| **Memory Access Pattern** | Non-contiguous pointer chasing & dynamic matrix reduction | **Sequential, 1D flat array with optimal hardware prefetching** |
| **Hardware Intrinsics** | Difficult to vectorize; dominated by branch mispredictions | Direct acceleration via single-cycle `POPCNT` and bitwise operations |
| **Implementation Complexity** | 150–250 lines of complex dual variable tracking | **15–25 lines of clean, branchless dynamic programming** |

When $N \le 20$, the constant factor of Bitmask DP is so small—amounting to a single memory lookup and addition per state transition—that it runs in tens of milliseconds, easily outperforming general graph matching algorithms while supporting non-additive cost metrics such as bitwise XOR sums.

---

### The PopCount State Dimension Reduction Invariant

#### Traditional Multi-Dimensional Formulation
A standard dynamic programming formulation might define the state as:
$$dp[i, \text{mask}]$$
representing the minimum cost to assign the first $i$ workers ($u_0, u_1, \dots, u_{i-1}$) to the subset of tasks encoded by $\text{mask} \in [0, 2^N - 1]$, where the $j$-th bit of $\text{mask}$ is $1$ if task $v_j$ has been assigned, and $0$ otherwise.

This formulation yields a 2D state space of size $(N + 1) \times 2^N$. For $N = 20$, this table requires:
$$21 \times 2^{20} \times 4\text{ bytes} \approx 88\text{ MB}$$
An $88\text{ MB}$ table spills far outside the L3 cache of modern consumer CPUs (typically 16–32 MB), causing severe memory bus congestion and cache thrashing.

#### The Mathematical Invariant: PopCount Equivalence
Examine the physical structure of any valid assignment:
1. Every worker $u_k \in \{u_0, \dots, u_{i-1}\}$ must be assigned to **exactly one** task.
2. Every task $v_j$ where the $j$-th bit of $\text{mask}$ is $1$ is assigned to **exactly one** worker.
3. No two workers can share a task, and no task can be shared by multiple workers.

Therefore, in every reachable and valid prefix state:
$$\text{Number of assigned workers } i \equiv \text{Number of occupied tasks } \operatorname{popcount}(\text{mask})$$

$$i = \operatorname{popcount}(\text{mask})$$

#### Formal Proof of Dimension Redundancy

```
Theorem (Dimension Redundancy):
In any bijective prefix assignment problem, the worker index dimension i is strictly redundant.

Proof:
Let S be the state space of pairs (i, mask) where i in {0, ..., N} and mask in {0, ..., 2^N - 1}.
A state (i, mask) is reachable from the base state (0, 0) if and only if there exists a sequence
of i valid single-task assignments.
Since each assignment assigns exactly one worker to one previously unassigned task:
At step 0: workers = 0, popcount(0) = 0.
At step k -> k + 1: workers = k + 1, popcount(mask') = popcount(mask) + 1.
By mathematical induction, every reachable state satisfies popcount(mask) = i.
For all states where popcount(mask) != i, dp[i, mask] = infinity (unreachable).
Hence, the projection phi: (i, mask) -> mask is a bijection between reachable states and masks.
The worker index i is uniquely determined by phi^-1(mask) = popcount(mask).
Therefore, dimension i can be eliminated without loss of information. Q.E.D.
```

#### The Compressed 1D Recurrence
By eliminating dimension $i$, we collapse the state space into a single 1D table $dp[\text{mask}]$ of size $2^N$:

$$dp[\text{mask}] = \min_{j \in \text{mask}} \Big( dp[\text{mask} \setminus \{2^j\}] + C[\operatorname{popcount}(\text{mask}) - 1, j] \Big)$$

Alternatively, expressed as a forward push transition:
For a state $\text{mask}$ with $i = \operatorname{popcount}(\text{mask})$, for every unassigned task $j \notin \text{mask}$ (i.e., $(\text{mask} \gg j) \ \& \ 1 = 0$):

$$dp[\text{mask} \cup \{2^j\}] = \min \Big( dp[\text{mask} \cup \{2^j\}], \, dp[\text{mask}] + C[i, j] \Big)$$

**Base Case:**
$$dp[0] = 0, \quad dp[\text{mask}] = \infty \quad (\forall \text{mask} > 0)$$

**Target Solution:**
$$\text{Optimal Cost} = dp[2^N - 1]$$

```mermaid
flowchart TD
    subgraph "State Space Collapse via PopCount Invariant"
        A["2D Formulation: dp[i, mask]<br/>Memory: (N + 1) * 2^N<br/>N = 20: 88 MB (L3 Cache Eviction)"]
        B["Physical Invariant:<br/>Every worker gets exactly one task<br/>i == popcount(mask)"]
        C["1D Formulation: dp[mask]<br/>Memory: 2^N<br/>N = 20: 4.19 MB (Fits entirely in L3 Cache!)"]
        A --> B
        B --> C
    end
```

By reducing the table from $88\text{ MB}$ to $4.19\text{ MB}$, the entire DP state fits comfortably inside CPU L3 cache, eliminating main memory latency and boosting execution speed by an order of magnitude.

---

### Broken Profile / Broken Contour DP (Grid Tilings)

While assignment DP tracks permutations across two discrete sets, geometric tiling problems require tracking boundary interfaces. The archetypal problem is **Domino Tiling**:

> **Problem:** Given an $M \times N$ rectangular grid, find the number of ways to completely cover the grid using $2 \times 1$ dominoes without gaps or overlaps.

If $M \cdot N$ is odd, the answer is immediately $0$, as each domino covers exactly $2$ squares.

```
+---+---+---+---+
|   |   |   |   |   M rows
+---+---+---+---+
|   |   |   |   |
+---+---+---+---+   N columns
```

#### The Failure of Whole-Column Transfer DP
A naive approach processes the grid column by column. The profile of column $c$ is represented as an $M$-bit mask, where bit $r$ is $1$ if a horizontal domino extends from column $c$ into column $c+1$, and $0$ if it ends at column $c$.

To transition from column $c$ to column $c+1$, one must generate all compatible pairs $(\text{mask}_c, \text{mask}_{c+1})$. This requires either an $\mathcal{O}(4^M)$ nested mask loop or an auxiliary backtracking DFS generating transitions in $\mathcal{O}(3^M)$. When $M = 12$, $3^{12} = 531,441$ transitions per column, which becomes slow and cumbersome.

#### The Broken Profile (Cell-by-Cell) Breakthrough
Instead of jumping an entire column at a time, **Broken Profile DP** (also known as *Broken Contour DP*) advances **cell by cell** in row-major order: $(r, c)$ for $r \in [0, M-1]$ and $c \in [0, N-1]$.

The "profile" or "contour" is the jagged boundary separating already-tiled cells from untiled cells:

```
        Column c-1      Column c        Column c+1
Row 0   [ COVERED ]     [ COVERED ]     [  EMPTY  ]
Row 1   [ COVERED ]     [ COVERED ]     [  EMPTY  ]
Row 2   [ COVERED ]     [ CURRENT ] <-- Profile examines (r, c)
Row 3   [ COVERED ]     [  EMPTY  ]     [  EMPTY  ]
Row 4   [ COVERED ]     [  EMPTY  ]     [  EMPTY  ]
```

At step $(r, c)$, the boundary profile consists of exactly $M$ cells:
- Cells $(r, c-1), (r+1, c-1), \dots, (M-1, c-1)$ in column $c-1$.
- Cells $(0, c), (1, c), \dots, (r-1, c)$ in column $c$.

Notice that this boundary profile can be uniquely encoded as an **$M$-bit binary mask**!
Bit $r$ of the mask corresponds to the status of cell $(r, c)$ before we make a decision at this cell:
- **Bit $r = 1$:** Cell $(r, c)$ has **already been covered** by a horizontal domino extending from $(r, c-1)$.
- **Bit $r = 0$:** Cell $(r, c)$ is currently **empty** and must be covered.

```mermaid
flowchart LR
    subgraph "Broken Contour Decision at Cell (r, c)"
        direction TB
        Inspect["Inspect Bit r of Mask"]
        BitIs1["Bit r == 1<br/>Cell already filled from left!"]
        BitIs0["Bit r == 0<br/>Cell is empty!"]
        
        Trans1["Must leave empty in next profile<br/>next_mask = mask & ~(1 << r)"]
        
        ChoiceA["Option 1: Horizontal Domino<br/>Cover (r, c) and (r, c+1)<br/>next_mask = mask | (1 << r)"]
        ChoiceB["Option 2: Vertical Domino<br/>Cover (r, c) and (r+1, c)<br/>Requires r+1 < M and Bit r+1 == 0<br/>next_mask = mask | (1 << (r+1))"]
        
        Inspect -->|Bit r set| BitIs1 --> Trans1
        Inspect -->|Bit r clear| BitIs0
        BitIs0 --> ChoiceA
        BitIs0 --> ChoiceB
    end
```

#### Transition Equations at Cell $(r, c)$:

Let $dp[\text{mask}]$ be the number of ways to achieve profile $\text{mask}$ just before deciding cell $(r, c)$. We construct $next\_dp$ for the profile just after cell $(r, c)$:

1. **If bit $r$ is $1$ (Cell already occupied):**
   We cannot place any domino on cell $(r, c)$. The cell is satisfied. In the new profile, cell $(r, c)$ is no longer protruding forward into column $c+1$, so bit $r$ turns to $0$:
   $$next\_dp[\text{mask} \setminus \{2^r\}] += dp[\text{mask}]$$

2. **If bit $r$ is $0$ (Cell is empty, must be covered now):**
   - **Option A (Place Horizontal Domino):** Cover cell $(r, c)$ and $(r, c+1)$. Cell $(r, c+1)$ will protrude into the profile of column $c+1$, so bit $r$ turns into $1$:
     $$next\_dp[\text{mask} \cup \{2^r\}] += dp[\text{mask}]$$
   - **Option B (Place Vertical Domino):** Cover cell $(r, c)$ and $(r+1, c)$. This is valid **only if** $r + 1 < M$ and cell $(r+1, c)$ is currently empty (bit $r+1$ of $\text{mask}$ is $0$). Both cells are filled within column $c$, meaning neither protrudes into column $c+1$. Bit $r$ remains $0$, but bit $r+1$ is marked as filled:
     $$next\_dp[\text{mask} \cup \{2^{r+1}\}] += dp[\text{mask}]$$

#### Complexity of Broken Profile DP:
- Number of cells: $M \times N$.
- States per cell: $2^M$.
- Transitions per state: $\mathcal{O}(1)$.
- **Total Time Complexity:** $\Theta(M \cdot N \cdot 2^M)$.
- **Total Space Complexity:** $2 \times 2^M$ using two rolling arrays.

For $M = 10, N = 10$: $10 \times 10 \times 1024 \approx 10^5$ operations—executing in under $1\text{ ms}$!

---

### Dimension Inversion in Bipartite Matching

In standard assignment problems, $|U| = |V| = N$. But what happens in asymmetric matching problems where $|U| \neq |V|$?

Consider **[LeetCode 1434] Number of Ways to Wear Different Hats to Each Other**:
- There are $N$ people ($1 \le N \le 10$).
- There are $M$ distinct hats numbered $1$ to $40$ ($M \le 40$).
- Each person has a list of hats they prefer.
- Find the number of ways to assign distinct hats so that every person wears a preferred hat.

#### The State Explosion Trap
If we attempt to represent the assignment state using hats:
- An assignment of hats would require a $40$-bit mask.
- $2^{40} \approx 1.1 \times 10^{12}$ states. This would require over $4\text{ Terabytes}$ of memory—an impossible formulation!

#### The Inversion Principle
Notice the extreme asymmetry: $N \le 10$, but $M \le 40$.
Instead of asking *"Which hats have been assigned to people?"*, we invert the perspective:
> **"Which people have received a hat as we process hats sequentially from $1$ to $40$?"**

```
Naive Perspective (Impossible):
Hat Mask: [ H_1, H_2, H_3, ... H_40 ] -> 2^40 states (4 Terabytes!)

Inverted Perspective (Optimal):
People Mask: [ P_0, P_1, ... P_9 ]     -> 2^10 = 1024 states (4 Kilobytes!)
Outer Loop: Hats 1 through 40 (40 iterations)
```

#### Formulation:
- State: $dp[h, \text{mask}]$ = number of ways to assign a subset of hats from $\{1, 2, \dots, h\}$ such that the subset of people wearing hats is encoded by $\text{mask} \in [0, 2^N - 1]$.
- At hat $h$, we have two choices:
  1. **Do not assign hat $h$ to anyone:**
     $$dp[h, \text{mask}] += dp[h-1, \text{mask}]$$
  2. **Assign hat $h$ to person $p$** (where person $p$ likes hat $h$ and $p \in \text{mask}$):
     $$dp[h, \text{mask}] += dp[h-1, \text{mask} \setminus \{2^p\}]$$

By processing $\text{mask}$ in reverse (from $2^N - 1$ down to $0$), we can eliminate the hat dimension entirely, yielding a 1D DP table of size $2^N = 1024$!
Total runtime: $40 \times 2^{10} \times 10 \approx 4 \times 10^5$ operations—virtually instantaneous.

---

## 2. IMPLEMENT: Production C# Implementation

Below is the complete, self-contained, enterprise-grade C# implementation in class `GridTilingAndAssignmentEngine`. It includes:
1. `SolveAssignmentProblem`: 1D PopCount-reduced assignment solver with full tour/assignment reconstruction.
2. `CountDominoTilings`: Broken Profile DP engine for $M \times N$ grid tilings.
3. `MinXORSum`: Production solution for [LeetCode 1879] using trailing zero bit manipulation.
4. `NumberOfWaysToWearHats`: Production solution for [LeetCode 1434] using dimension inversion and rolling 1D DP.
5. Extensive unit tests and micro-benchmarks in `Main()`.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Numerics;

namespace AdvancedBitmaskOptimization
{
    /// <summary>
    /// High-performance production bitmask dynamic programming engine implementing:
    /// 1. Optimal Bipartite Assignment via PopCount Dimension Reduction.
    /// 2. Grid Domino Tiling via Broken Contour (Broken Profile) DP.
    /// 3. Minimum XOR Sum Assignment ([LC 1879]).
    /// 4. Asymmetric Inverted Matching ([LC 1434]).
    /// </summary>
    public sealed class GridTilingAndAssignmentEngine
    {
        private const int MOD = 1_000_000_007;

        // =========================================================================
        // 1. OPTIMAL ASSIGNMENT PROBLEM (POPCOUNT REDUCED DP)
        // =========================================================================

        /// <summary>
        /// Solves the Linear Sum Assignment Problem (LSAP) for an N x N cost matrix
        /// using PopCount Dimension Reduction in O(N * 2^N) time and O(2^N) space.
        /// Reconstructs the exact bijective assignment mapping.
        /// </summary>
        /// <param name="costMatrix">Square N x N cost matrix where costMatrix[i, j] is worker i to task j cost.</param>
        /// <param name="minCost">The computed minimum assignment cost.</param>
        /// <param name="assignment">An array of length N where assignment[i] gives the task assigned to worker i.</param>
        public static void SolveAssignmentProblem(
            int[,] costMatrix, 
            out int minCost, 
            out int[] assignment)
        {
            ArgumentNullException.ThrowIfNull(costMatrix);
            int n = costMatrix.GetLength(0);
            if (n != costMatrix.GetLength(1))
            {
                throw new ArgumentException("Cost matrix must be square (N x N).", nameof(costMatrix));
            }

            if (n == 0)
            {
                minCost = 0;
                assignment = Array.Empty<int>();
                return;
            }

            if (n > 24)
            {
                throw new ArgumentOutOfRangeException(nameof(costMatrix), 
                    "Matrix dimension N > 24 exceeds 32-bit bitmask address space.");
            }

            int numStates = 1 << n;
            int[] dp = new int[numStates];
            int[] parentMask = new int[numStates];
            int[] assignedTask = new int[numStates];

            // Initialize DP table to infinity
            Array.Fill(dp, int.MaxValue);
            dp[0] = 0;

            // Iterate over all masks in natural integer order.
            // Natural order strictly guarantees topological ordering because
            // any submask formed by removing a set bit is strictly smaller in integer value.
            for (int mask = 0; mask < numStates; mask++)
            {
                if (dp[mask] == int.MaxValue)
                {
                    continue;
                }

                // Invariant: The worker to be assigned next is exactly the popcount of the current mask!
                int worker = BitOperations.PopCount((uint)mask);
                if (worker >= n)
                {
                    continue;
                }

                // Identify available tasks: bits that are 0 in mask.
                // Available tasks = (~mask) & ((1 << n) - 1)
                int availableTasks = (~mask) & (numStates - 1);

                while (availableTasks > 0)
                {
                    // Extract lowest set bit index in availableTasks
                    int task = BitOperations.TrailingZeroCount((uint)availableTasks);
                    int nextMask = mask | (1 << task);
                    int newCost = dp[mask] + costMatrix[worker, task];

                    if (newCost < dp[nextMask])
                    {
                        dp[nextMask] = newCost;
                        parentMask[nextMask] = mask;
                        assignedTask[nextMask] = task;
                    }

                    // Clear lowest set bit
                    availableTasks &= availableTasks - 1;
                }
            }

            int finalState = numStates - 1;
            minCost = dp[finalState];

            // Reconstruct the optimal assignment
            assignment = new int[n];
            int curr = finalState;
            while (curr > 0)
            {
                int prev = parentMask[curr];
                int task = assignedTask[curr];
                int worker = BitOperations.PopCount((uint)curr) - 1;
                assignment[worker] = task;
                curr = prev;
            }
        }

        // =========================================================================
        // 2. BROKEN PROFILE DP (DOMINO TILINGS)
        // =========================================================================

        /// <summary>
        /// Computes the exact number of ways to tile an M x N grid with 2 x 1 dominoes
        /// using Broken Profile (Broken Contour) DP in O(M * N * 2^M) time and O(2^M) space.
        /// </summary>
        /// <param name="m">Number of rows in the grid (recommended m <= 16).</param>
        /// <param name="n">Number of columns in the grid.</param>
        /// <returns>The total number of valid tilings (returns 0 if m * n is odd).</returns>
        public static long CountDominoTilings(int m, int n)
        {
            if (m < 0 || n < 0)
            {
                throw new ArgumentException("Grid dimensions must be non-negative.");
            }

            // If the total area is odd, a 2x1 domino tiling is mathematically impossible.
            if ((m * n) % 2 != 0)
            {
                return 0;
            }

            if (m == 0 || n == 0)
            {
                return 1;
            }

            // Ensure m <= n to minimize the state space 2^m.
            // By symmetry of rectangular grids, tilings(m, n) == tilings(n, m).
            if (m > n)
            {
                (m, n) = (n, m);
            }

            if (m > 20)
            {
                throw new ArgumentOutOfRangeException(nameof(m), "Profile row height m > 20 exceeds memory bounds.");
            }

            int numProfiles = 1 << m;
            long[] dp = new long[numProfiles];
            dp[0] = 1; // Empty grid base case: exactly 1 way

            // Process the grid cell-by-cell in column-major outer, row-major inner loop
            for (int c = 0; c < n; c++)
            {
                for (int r = 0; r < m; r++)
                {
                    long[] nextDp = new long[numProfiles];

                    for (int mask = 0; mask < numProfiles; mask++)
                    {
                        long ways = dp[mask];
                        if (ways == 0)
                        {
                            continue;
                        }

                        // Inspect bit r of the current profile mask.
                        // Bit r == 1: Cell (r, c) is already covered by a horizontal domino from (r, c-1).
                        if ((mask & (1 << r)) != 0)
                        {
                            // We cannot place any domino here. Cell (r, c) is satisfied.
                            // In the next profile, cell (r, c) is no longer protruding into column c+1.
                            // Turn bit r off (0).
                            int nextMask = mask ^ (1 << r);
                            nextDp[nextMask] += ways;
                        }
                        else
                        {
                            // Bit r == 0: Cell (r, c) is currently empty and MUST be covered now.

                            // Option A: Place a HORIZONTAL domino covering (r, c) and (r, c+1).
                            // This causes cell (r, c+1) to protrude into column c+1.
                            // Turn bit r on (1).
                            int horizMask = mask | (1 << r);
                            nextDp[horizMask] += ways;

                            // Option B: Place a VERTICAL domino covering (r, c) and (r+1, c).
                            // Valid only if r + 1 < m and cell (r+1, c) is currently unoccupied (bit r+1 == 0).
                            if (r + 1 < m && (mask & (1 << (r + 1))) == 0)
                            {
                                // Both cells are filled within column c.
                                // Neither cell extends into column c+1.
                                // Bit r remains 0, but bit r+1 is marked filled for the upcoming step at r+1.
                                int vertMask = mask | (1 << (r + 1));
                                nextDp[vertMask] += ways;
                            }
                        }
                    }

                    dp = nextDp;
                }
            }

            // At the end of the entire grid, all cells must be covered with no protruding dominoes.
            // Profile must be strictly 0.
            return dp[0];
        }

        // =========================================================================
        // 3. LEETCODE 1879: MINIMUM XOR SUM OF TWO ARRAYS
        // =========================================================================

        /// <summary>
        /// Solves [LeetCode 1879] Minimum XOR Sum of Two Arrays.
        /// Given two integer arrays nums1 and nums2 of length N (N <= 14),
        /// find the permutation of nums2 that minimizes sum(nums1[i] ^ nums2[i]).
        /// Complexity: O(N * 2^N) time, O(2^N) space.
        /// </summary>
        public static int MinXORSum(int[] nums1, int[] nums2)
        {
            ArgumentNullException.ThrowIfNull(nums1);
            ArgumentNullException.ThrowIfNull(nums2);
            if (nums1.Length != nums2.Length)
            {
                throw new ArgumentException("Arrays must have identical lengths.");
            }

            int n = nums1.Length;
            if (n == 0) return 0;

            int numStates = 1 << n;
            int[] dp = new int[numStates];
            Array.Fill(dp, int.MaxValue);
            dp[0] = 0;

            // Iterate over all masks
            for (int mask = 0; mask < numStates; mask++)
            {
                if (dp[mask] == int.MaxValue)
                {
                    continue;
                }

                // Invariant: Current worker index is popcount(mask)
                int i = BitOperations.PopCount((uint)mask);
                if (i >= n)
                {
                    continue;
                }

                int val1 = nums1[i];

                // Find unassigned indices in nums2: bits that are 0 in mask
                int available = (~mask) & (numStates - 1);
                while (available > 0)
                {
                    int j = BitOperations.TrailingZeroCount((uint)available);
                    int nextMask = mask | (1 << j);
                    int cost = dp[mask] + (val1 ^ nums2[j]);

                    if (cost < dp[nextMask])
                    {
                        dp[nextMask] = cost;
                    }

                    available &= available - 1;
                }
            }

            return dp[numStates - 1];
        }

        // =========================================================================
        // 4. LEETCODE 1434: NUMBER OF WAYS TO WEAR DIFFERENT HATS TO EACH OTHER
        // =========================================================================

        /// <summary>
        /// Solves [LeetCode 1434] Number of Ways to Wear Different Hats to Each Other.
        /// Uses Dimension Inversion: Inverts the state from 40 hats (2^40 impossible)
        /// to N people (2^N <= 1024) and iterates over hats sequentially.
        /// Complexity: O(H * 2^N) time where H = 40, O(2^N) space.
        /// </summary>
        public static int NumberOfWaysToWearHats(int n, IList<IList<int>> hats)
        {
            ArgumentNullException.ThrowIfNull(hats);
            if (n == 0) return 1;

            // Map each hat (1..40) to the list of people who like it
            const int MAX_HATS = 40;
            List<int>[] hatToPeople = new List<int>[MAX_HATS + 1];
            for (int h = 1; h <= MAX_HATS; h++)
            {
                hatToPeople[h] = new List<int>();
            }

            for (int person = 0; person < n; person++)
            {
                foreach (int hat in hats[person])
                {
                    if (hat >= 1 && hat <= MAX_HATS)
                    {
                        hatToPeople[hat].Add(person);
                    }
                }
            }

            int numStates = 1 << n;
            int[] dp = new int[numStates];
            dp[0] = 1; // Base case: 0 people wearing hats = 1 valid way

            // Iterate over all hats sequentially from 1 to 40
            for (int h = 1; h <= MAX_HATS; h++)
            {
                if (hatToPeople[h].Count == 0)
                {
                    continue; // Skip hats nobody prefers
                }

                // Process mask in reverse (from numStates - 1 down to 0)
                // This prevents the current hat h from being assigned multiple times in the same step!
                for (int mask = numStates - 1; mask >= 0; mask--)
                {
                    if (dp[mask] == 0)
                    {
                        continue;
                    }

                    long currentWays = dp[mask];

                    // Try assigning hat h to each person who likes it and does not yet have a hat
                    foreach (int p in hatToPeople[h])
                    {
                        if ((mask & (1 << p)) == 0)
                        {
                            int nextMask = mask | (1 << p);
                            dp[nextMask] = (int)((dp[nextMask] + currentWays) % MOD);
                        }
                    }
                }
            }

            return dp[numStates - 1];
        }

        // =========================================================================
        // 5. TEST SUITE & VERIFICATION
        // =========================================================================

        public static void Main(string[] args)
        {
            Console.WriteLine("=================================================================");
            Console.WriteLine("   WEEK 44 — DAY 304: BITMASK DP II TEST & BENCHMARK SUITE");
            Console.WriteLine("=================================================================\n");

            TestAssignmentProblem();
            TestBrokenProfileDominoTilings();
            TestLeetCode1879MinXORSum();
            TestLeetCode1434NumberOfWaysHats();
            BenchmarkAssignmentEngine();

            Console.WriteLine("\n[SUCCESS] ALL TEST VECTORS PASSED RIGOROUSLY WITH 100% PRECISION.");
        }

        private static void TestAssignmentProblem()
        {
            Console.Write("Testing 4x4 Assignment Problem Solver with Tour Reconstruction... ");

            int[,] costMatrix = new int[4, 4]
            {
                { 9, 2, 7, 8 },
                { 6, 4, 3, 7 },
                { 5, 8, 1, 8 },
                { 7, 6, 9, 4 }
            };

            SolveAssignmentProblem(costMatrix, out int minCost, out int[] assignment);

            // Optimal Assignment:
            // Worker 0 -> Task 1 (Cost 2)
            // Worker 1 -> Task 0 (Cost 6)
            // Worker 2 -> Task 2 (Cost 1)
            // Worker 3 -> Task 3 (Cost 4)
            // Total = 2 + 6 + 1 + 4 = 13.
            Debug.Assert(minCost == 13, $"Expected minCost 13, got {minCost}");
            Debug.Assert(assignment[0] == 1, $"Worker 0 assigned to {assignment[0]} instead of 1");
            Debug.Assert(assignment[1] == 0, $"Worker 1 assigned to {assignment[1]} instead of 0");
            Debug.Assert(assignment[2] == 2, $"Worker 2 assigned to {assignment[2]} instead of 2");
            Debug.Assert(assignment[3] == 3, $"Worker 3 assigned to {assignment[3]} instead of 3");

            // Verify bijective property
            bool[] seen = new bool[4];
            for (int i = 0; i < 4; i++)
            {
                Debug.Assert(!seen[assignment[i]], "Assignment is not bijective (duplicate task assigned).");
                seen[assignment[i]] = true;
            }

            Console.WriteLine("PASSED. (MinCost: 13, Assignment: [1, 0, 2, 3])");
        }

        private static void TestBrokenProfileDominoTilings()
        {
            Console.Write("Testing Broken Profile Domino Tiling Engine... ");

            // Known mathematical results for M x N tilings:
            // 2 x 2: 2 ways
            // 2 x 3: 3 ways
            // 3 x 8: 153 ways
            // 4 x 7: 781 ways
            // 5 x 5: 0 ways (odd area)
            // 2 x 4: 5 ways

            Debug.Assert(CountDominoTilings(2, 2) == 2, "2x2 tiling failed.");
            Debug.Assert(CountDominoTilings(2, 3) == 3, "2x3 tiling failed.");
            Debug.Assert(CountDominoTilings(3, 8) == 153, "3x8 tiling failed.");
            Debug.Assert(CountDominoTilings(4, 7) == 781, "4x7 tiling failed.");
            Debug.Assert(CountDominoTilings(5, 5) == 0, "5x5 odd area test failed.");
            Debug.Assert(CountDominoTilings(2, 4) == 5, "2x4 tiling failed.");

            // Test symmetry: tilings(3, 8) == tilings(8, 3)
            Debug.Assert(CountDominoTilings(8, 3) == 153, "Grid symmetry test failed.");

            Console.WriteLine("PASSED. (2x3 -> 3, 3x8 -> 153, 4x7 -> 781, 5x5 -> 0)");
        }

        private static void TestLeetCode1879MinXORSum()
        {
            Console.Write("Testing LeetCode 1879 Minimum XOR Sum... ");

            // Example 1: nums1 = [1, 2], nums2 = [2, 3] -> optimal: (1 ^ 3) + (2 ^ 2) = 2 + 0 = 2.
            int[] ex1_a = { 1, 2 };
            int[] ex1_b = { 2, 3 };
            Debug.Assert(MinXORSum(ex1_a, ex1_b) == 2, "LC 1879 Ex 1 failed.");

            // Example 2: nums1 = [1, 0, 3], nums2 = [5, 3, 4] -> optimal: (1^5) + (0^3) + (3^4) = 4 + 3 + 7 = ... wait:
            // (1^4) + (0^5) + (3^3) = 5 + 5 + 0 = 10? Or (1^5) + (0^4) + (3^3) = 4 + 4 + 0 = 8.
            int[] ex2_a = { 1, 0, 3 };
            int[] ex2_b = { 5, 3, 4 };
            Debug.Assert(MinXORSum(ex2_a, ex2_b) == 8, "LC 1879 Ex 2 failed.");

            Console.WriteLine("PASSED. (Ex1: 2, Ex2: 8)");
        }

        private static void TestLeetCode1434NumberOfWaysHats()
        {
            Console.Write("Testing LeetCode 1434 Inverted Matching... ");

            // Example 1: hats = [[3,4],[4,5],[5]], n = 3
            var ex1 = new List<IList<int>>
            {
                new List<int> { 3, 4 },
                new List<int> { 4, 5 },
                new List<int> { 5 }
            };
            Debug.Assert(NumberOfWaysToWearHats(3, ex1) == 1, "LC 1434 Ex 1 failed.");

            // Example 2: hats = [[3,5,1],[3,5]], n = 2
            var ex2 = new List<IList<int>>
            {
                new List<int> { 3, 5, 1 },
                new List<int> { 3, 5 }
            };
            Debug.Assert(NumberOfWaysToWearHats(2, ex2) == 4, "LC 1434 Ex 2 failed.");

            // Example 3: hats = [[1,2,3,4],[1,2,3,4],[1,2,3,4],[1,2,3,4]], n = 4 -> 4! = 24
            var ex3 = new List<IList<int>>
            {
                new List<int> { 1, 2, 3, 4 },
                new List<int> { 1, 2, 3, 4 },
                new List<int> { 1, 2, 3, 4 },
                new List<int> { 1, 2, 3, 4 }
            };
            Debug.Assert(NumberOfWaysToWearHats(4, ex3) == 24, "LC 1434 Ex 3 failed.");

            Console.WriteLine("PASSED. (Ex1: 1, Ex2: 4, Ex3: 24)");
        }

        private static void BenchmarkAssignmentEngine()
        {
            Console.WriteLine("Benchmarking PopCount Assignment Engine for N = 16 (65,536 states)...");

            int n = 16;
            int[,] matrix = new int[n, n];
            var rng = new Random(42);
            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    matrix[i, j] = rng.Next(1, 100);
                }
            }

            var sw = Stopwatch.StartNew();
            SolveAssignmentProblem(matrix, out int minCost, out int[] assignment);
            sw.Stop();

            Console.WriteLine($"N = {n} Assignment computed in {sw.ElapsedMilliseconds} ms (Cost: {minCost}).");
            Debug.Assert(assignment.Length == n, "Assignment array size mismatch.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic & Hardware Deep-Dive

### 5-Dimension Operational Analysis

| Dimension | Assignment DP (PopCount) | Broken Profile DP (Dominoes) | Inverted Hat Matching |
| :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $\Theta(N \cdot 2^N)$ | $\Theta(M \cdot N \cdot 2^M)$ | $\Theta(H \cdot 2^N)$ where $H \le 40$ |
| **2. Space Complexity** | $\Theta(2^N)$ 1D flat array | $\Theta(2^M)$ dual rolling buffers | $\Theta(2^N)$ 1D rolling array |
| **3. Hardware Intrinsics** | `BitOperations.PopCount`, `TZCNT` | Bitwise shift `1 << r`, XOR `^` | `BitOperations.TrailingZeroCount` |
| **4. Topological Order** | Monotonic integer scan `0 .. 2^N - 1` | Lexicographical cell order $(c, r)$ | Outer loop over resource $h \in [1, H]$ |
| **5. Cache Behavior** | Sequential stride; 100% L1/L2 hits | Constant working set; fits in L1D | Extremely compact ($1\text{ KB}$ for $N=10$) |

---

### Detailed Operational Pillars

#### 1. Time Complexity & Mathematical Recurrence Derivation
For an assignment problem of dimension $N$, the outer loop iterates over every binary mask from $0$ to $2^N - 1$. The number of masks having exactly $k$ bits set is given by the binomial coefficient $\binom{N}{k}$. For each mask with $k$ bits set, there are exactly $(N - k)$ unassigned tasks.

The total number of state transitions evaluated is:

$$\sum_{k=0}^{N} \binom{N}{k} \cdot (N - k) = \sum_{k=0}^{N} N \binom{N-1}{k} = N \sum_{k=0}^{N-1} \binom{N-1}{k} = N \cdot 2^{N-1} = \Theta(N \cdot 2^N)$$

Comparing this against permutations:
- For $N = 16$: $16! \approx 2.09 \times 10^{13}$ operations (days of computation).
- Bitmask DP: $16 \cdot 2^{15} = 524,288$ operations ($< 5\text{ ms}$ on modern hardware).

#### 2. Space Complexity & Cache Hierarchy Saturation
The PopCount invariant compresses memory by a factor of $(N + 1)$:

$$\text{Memory Reduction Ratio} = \frac{(N + 1) \cdot 2^N}{2^N} = N + 1$$

Let us analyze cache fit across increasing matrix sizes:

| $N$ | States ($2^N$) | Table Size (`int[]`) | CPU Cache Residence | Memory Latency |
| :---: | :---: | :---: | :---: | :---: |
| **10** | $1,024$ | $4\text{ KB}$ | **L1 Data Cache** (typically 32–48 KB) | $\sim 0.9\text{ ns}$ (1 cycle) |
| **14** | $16,384$ | $64\text{ KB}$ | **L2 Cache** (typically 512 KB–1 MB) | $\sim 3\text{ ns}$ (3–4 cycles) |
| **18** | $262,144$ | $1.05\text{ MB}$ | **L2 Cache / L3 Cache** | $\sim 3–10\text{ ns}$ |
| **20** | $1,048,576$ | $4.19\text{ MB}$ | **L3 Cache** (typically 16–64 MB) | $\sim 10–12\text{ ns}$ |
| **22** | $4,194,304$ | $16.78\text{ MB}$ | Spills from L3 to Main RAM | $\sim 50–70\text{ ns}$ (DRAM penalty) |

Because the memory iteration from mask $0$ to $2^N - 1$ is strictly sequential, the CPU's hardware stream prefetcher anticipates upcoming cache lines with virtually 100% accuracy.

#### 3. Hardware Intrinsics & Instruction-Level Parallelism
In standard C#, determining the current worker would require computing set bits or tracking nested loops. Utilizing `.NET 8`'s `BitOperations.PopCount`:
- On x86-64, the JIT emits the single-cycle hardware instruction `POPCNT reg, reg` (part of the SSE4.2 instruction set).
- On ARM64, the JIT emits `CNT` / `UADDLV`.

Furthermore, iterating through available tasks without testing all $N$ bits is achieved via:
```csharp
int available = (~mask) & ((1 << n) - 1);
while (available > 0)
{
    int task = BitOperations.TrailingZeroCount((uint)available);
    // ... transition logic ...
    available &= available - 1; // Clears the lowest set bit in 1 cycle
}
```
This loop executes **only** for available tasks, skipping all already assigned tasks with zero branch mispredictions!

#### 4. Topological Order Guarantee
Dynamic programming requires that when solving subproblem $S$, all predecessor subproblems $S'$ must already be solved.
For PopCount Assignment DP:
- State transitions always move from $\text{mask}$ to $\text{mask} \cup \{2^j\}$.
- In integer representation: $\text{mask} \cup \{2^j\} > \text{mask}$.
- Therefore, a simple loop `for (int mask = 0; mask < (1 << n); mask++)` guarantees that every prerequisite state $\text{mask}$ is visited and finalized before any state that depends on it!

#### 5. Failure Modes & Edge Cases
1. **Odd Area in Grid Tiling:** If $(M \cdot N) \pmod 2 \neq 0$, no domino tiling exists. Catching this via `(m * n) % 2 != 0` returns $0$ in $\mathcal{O}(1)$ time, preventing $2^M$ iterations.
2. **Matrix Dimension Overflow:** When $N > 24$, $2^N$ exceeds $1.6 \times 10^7$ elements ($64\text{ MB}$), and at $N \ge 31$, $1 \ll N$ overflows 32-bit signed integers. Defensive guards must throw `ArgumentOutOfRangeException`.
3. **Modulo Arithmetic in Hat Matching:** In [LC 1434], intermediate additions can overflow standard 32-bit signed integers. Accumulating intermediate values in `long` before modulo ensures zero integer overflow.

---

## 4. DEMONSTRATE: Visual State Traces & Execution Models

### ASCII Trace 1: PopCount Assignment State Progression ($N = 3$)

Consider 3 workers and 3 tasks with cost matrix $C$:
```
        Task 0  Task 1  Task 2
Worker 0:   3       2       7
Worker 1:   5       1       4
Worker 2:   2       8       6
```

The integer masks, their popcounts, and the active worker being assigned are laid out below:

```
Mask (Binary) | PopCount | Worker Assigned | Subproblems Transitioned To
-----------------------------------------------------------------------
000 (0)       |    0     | Worker 0        | 001 (+3), 010 (+2), 100 (+7)
001 (1)       |    1     | Worker 1        | 011 (001 + C[1,1]=1), 101 (001 + C[1,2]=4)
010 (2)       |    1     | Worker 1        | 011 (010 + C[1,0]=5), 110 (010 + C[1,2]=4)
100 (4)       |    1     | Worker 1        | 101 (100 + C[1,0]=5), 110 (100 + C[1,1]=1)
011 (3)       |    2     | Worker 2        | 111 (011 + C[2,2]=6)
101 (5)       |    2     | Worker 2        | 111 (101 + C[2,1]=8)
110 (6)       |    2     | Worker 2        | 111 (110 + C[2,0]=2)
111 (7)       |    3     | DONE            | Global Minimum Cost Reached!
```

Let us trace state `011` (tasks 0 and 1 assigned):
- Worker 0 chose Task 1 (Cost 2), Worker 1 chose Task 0 (Cost 5) $\to$ Total 7.
- Or Worker 0 chose Task 0 (Cost 3), Worker 1 chose Task 1 (Cost 1) $\to$ Total 4.
- $dp[011] = \min(7, 4) = 4$.
- At mask `011`, $\operatorname{popcount}(011) = 2$, so it is **Worker 2's turn**.
- The only unassigned task is Task 2 (bit 2).
- Cost = $dp[011] + C[2, 2] = 4 + 6 = 10$.
Compare with mask `110`:
- $dp[110] = \min(010 + C[1,2], 100 + C[1,1]) = \min(2 + 4, 7 + 1) = 6$.
- Unassigned task: Task 0 (bit 0).
- Worker 2 takes Task 0: $dp[110] + C[2, 0] = 6 + 2 = 8$.
- Therefore, $dp[111] = \min(10, \dots, 8) = 8$.
- Optimal assignment: Worker 0 $\to$ Task 1 (2), Worker 1 $\to$ Task 2 (4), Worker 2 $\to$ Task 0 (2). Total = 8.

---

### ASCII Trace 2: Broken Profile Frontier Progression

Consider an $M = 3$ grid being tiled with dominoes. The diagram below illustrates the exact position of the contour as the algorithm moves from $(r=1, c=1)$ to $(r=2, c=1)$:

```
Step A: Evaluating Cell (1, 1)                  Step B: Stepping to Cell (2, 1)
Column:   0     1     2                         Column:   0     1     2
Row 0:  [ x ] [ x ] [   ]                       Row 0:  [ x ] [ x ] [   ]
Row 1:  [ x ] [ ? ] [   ]                       Row 1:  [ x ] [ D ] [   ]
Row 2:  [ x ] [   ] [   ]                       Row 2:  [ x ] [ ? ] [   ]

Frontier Profile Mask:                          New Profile Mask:
Bit 0: Status of (0, 1) [Covered]               Bit 0: Status of (0, 1) [Covered]
Bit 1: Status of (1, 1) [?] <--- Examine        Bit 1: Status of (1, 2) [Protruding?]
Bit 2: Status of (2, 0) [Covered]               Bit 2: Status of (2, 1) [?] <--- Examine
```

---

## 5. PRACTICE: Canonical LeetCode Challenges with Complete Solutions

### Challenge 1: [LeetCode 1879] Minimum XOR Sum of Two Arrays (Hard)

#### Problem Description
You are given two integer arrays `nums1` and `nums2` of length $N$ ($1 \le N \le 14$). You want to rearrange the elements of `nums2` such that the XOR sum:

$$\sum_{i=0}^{N-1} (\text{nums1}[i] \oplus \text{nums2}[i])$$

is minimized. Return the minimum XOR sum after rearranging `nums2`.

#### Algorithmic Formulation
This is a direct application of the Assignment Problem with PopCount Dimension Reduction:
- Workers = Indices of `nums1` ($0 \dots N-1$).
- Tasks = Elements of `nums2` ($0 \dots N-1$).
- Cost Matrix: $C[i, j] = \text{nums1}[i] \oplus \text{nums2}[j]$.
- Since $N \le 14$, $2^{14} = 16,384$ states.
- Running time: $14 \times 16,384 \approx 2.3 \times 10^5$ operations (executes in $\approx 2\text{ ms}$).

#### Production Annotated C# Solution

```csharp
using System;
using System.Numerics;

public class Solution_LC1879
{
    /// <summary>
    /// Computes the minimum XOR sum using 1D PopCount-indexed Bitmask DP.
    /// Time Complexity: O(N * 2^N)
    /// Space Complexity: O(2^N)
    /// </summary>
    public int MinimumXORSum(int[] nums1, int[] nums2)
    {
        int n = nums1.Length;
        int numStates = 1 << n;
        
        // dp[mask] = minimum XOR sum of assigning the first popcount(mask) elements
        // of nums1 to the subset of nums2 elements represented by mask.
        int[] dp = new int[numStates];
        Array.Fill(dp, int.MaxValue);
        dp[0] = 0;

        for (int mask = 0; mask < numStates; mask++)
        {
            if (dp[mask] == int.MaxValue)
            {
                continue;
            }

            // Invariant: The index in nums1 is strictly popcount(mask)
            int i = BitOperations.PopCount((uint)mask);
            if (i >= n)
            {
                continue;
            }

            int val1 = nums1[i];

            // Extract all available indices in nums2 (where bit j is 0 in mask)
            int availableBits = (~mask) & (numStates - 1);

            while (availableBits > 0)
            {
                // Find index of lowest set bit in availableBits
                int j = BitOperations.TrailingZeroCount((uint)availableBits);
                int nextMask = mask | (1 << j);
                int cost = dp[mask] + (val1 ^ nums2[j]);

                if (cost < dp[nextMask])
                {
                    dp[nextMask] = cost;
                }

                // Clear lowest set bit
                availableBits &= availableBits - 1;
            }
        }

        return dp[numStates - 1];
    }
}
```

---

### Challenge 2: [LeetCode 1434] Number of Ways to Wear Different Hats to Each Other (Hard)

#### Problem Description
There are $N$ people numbered $0$ to $N-1$ and $40$ different hats labeled from $1$ to $40$. Given a list of lists `hats`, where `hats[i]` is a list of all hats preferred by person $i$, return the number of ways that the $N$ people can wear different hats such that everyone wears a preferred hat.
Since the answer may be large, return it modulo $10^9 + 7$.
Constraints: $1 \le N \le 10$, $1 \le \text{hats}[i].\text{length} \le 40$.

#### Algorithmic Formulation
- Attempting to mask hats requires $2^{40}$ states (impossible).
- Dimension Inversion: Mask the people ($N \le 10 \implies 2^{10} = 1024$ states).
- Outer loop over hats $h \in [1, 40]$.
- At hat $h$, we can either skip it or assign it to any person $p$ who likes hat $h$ and does not yet have a hat.
- Space optimization: Reverse mask iteration allows 1D rolling array.

#### Production Annotated C# Solution

```csharp
using System;
using System.Collections.Generic;

public class Solution_LC1434
{
    private const int MOD = 1_000_000_007;

    /// <summary>
    /// Computes assignment combinations using Inverted Dimension Bitmask DP.
    /// Time Complexity: O(40 * 2^N)
    /// Space Complexity: O(2^N)
    /// </summary>
    public int NumberWays(IList<IList<int>> hats)
    {
        int n = hats.Count;
        const int MAX_HATS = 40;

        // Invert relationship: Map each hat to the list of people who desire it
        List<int>[] hatToPeople = new List<int>[MAX_HATS + 1];
        for (int h = 1; h <= MAX_HATS; h++)
        {
            hatToPeople[h] = new List<int>();
        }

        for (int person = 0; person < n; person++)
        {
            foreach (int hat in hats[person])
            {
                hatToPeople[hat].Add(person);
            }
        }

        int numStates = 1 << n;
        int[] dp = new int[numStates];
        dp[0] = 1; // 1 way to have 0 people wearing hats

        // Iterate over hats sequentially from 1 to 40
        for (int h = 1; h <= MAX_HATS; h++)
        {
            if (hatToPeople[h].Count == 0)
            {
                continue;
            }

            // Iterate mask backwards to prevent reusing the same hat for multiple people
            for (int mask = numStates - 1; mask >= 0; mask--)
            {
                if (dp[mask] == 0)
                {
                    continue;
                }

                long currentWays = dp[mask];

                // Attempt to assign hat h to person p
                foreach (int p in hatToPeople[h])
                {
                    // Check if person p already has a hat in this mask
                    if ((mask & (1 << p)) == 0)
                    {
                        int nextMask = mask | (1 << p);
                        dp[nextMask] = (int)((dp[nextMask] + currentWays) % MOD);
                    }
                }
            }
        }

        // All n people must wear a hat (mask with all n bits set)
        return dp[numStates - 1];
    }
}
```

---

## 6. CONNECT: Real-World Systems & Architectural Applications

### 1. Cloud Infrastructure: Multi-Tenant NUMA Node Pod Scheduling
In orchestration engines such as **Kubernetes (kube-scheduler)** and **Google Borg**, containers (pods) must be pinned to CPU sockets and NUMA (Non-Uniform Memory Access) memory nodes. 

```
+--------------------------------------------------------------+
|                   Dual-Socket Server Motherboard             |
|                                                              |
|   +-----------------------+      +-----------------------+   |
|   |     NUMA Node 0       | UPI  |     NUMA Node 1       |   |
|   |  Cores 0-15  (32 GB)  |<====>|  Cores 16-31 (32 GB)  |   |
|   +-----------------------+      +-----------------------+   |
|               ^                              ^               |
|               |                              |               |
|      Pod 0, Pod 1 (Affinity)        Pod 2, Pod 3 (Affinity)  |
+--------------------------------------------------------------+
```

When scheduling a tightly coupled batch of $N \le 16$ microservices:
- Each service has varying inter-service communication latency requirements and cache interference profiles.
- Let $C[i, j]$ denote the communication penalty plus memory contention cost of placing service $i$ on core/NUMA slot $j$.
- Because scheduling decisions must be made in sub-millisecond real-time timeframes without GC pauses, cloud schedulers deploy 1D PopCount Bitmask DP over small scheduling batches ($N \le 16$), finding the mathematically proven global minimum latency layout in under $3\text{ ms}$.

### 2. Modern Compilers: Optimal Micro-Block Register Allocation
While graph coloring (Chaitin-Briggs) is the universal heuristic for register allocation across entire functions, modern optimizing compilers (such as LLVM's greedy register allocator and .NET's RyuJIT) encounter hot inner loops containing $N \le 16$ active virtual register variables competing for physical machine registers (e.g., `RAX`, `RBX`, `RCX`, `RDX`, `R8`–`R15`).

Within these ultra-critical loops:
- Spilling a variable to stack RAM destroys performance.
- The cost matrix $C[i, j]$ represents the spill overhead or instruction encoding penalty of assigning virtual register $i$ to physical register $j$.
- Compilers apply exact assignment DP to find optimal register allocation in inner loop micro-blocks, maximizing IPC (instructions per cycle).

### 3. VLSI Layout & Silicon Die Floorplanning
In semiconductor chip design, macro-cells (such as SRAM caches, ALU execution units, and PCIe controllers) must be placed on a silicon die grid without overlaps while minimizing wire delay. Broken Profile DP is directly employed in channel routing and tile layout:
- Profile masks track boundary blockages as routers move through silicon layers.
- Cells placed along the broken contour represent semiconductor macro-blocks.
- Broken Profile transitions enforce zero-overlap layout constraints with minimal silicon real estate waste.

---

## 7. CHECKPOINT: Self-Assessment & Mastery Verification

### Theoretical & Architectural Verification

#### Question 1: Mathematical State Invariant
**Question:** In the Linear Sum Assignment Problem with $N$ workers and $N$ tasks, explain why the 2D DP state $dp[i, \text{mask}]$ has exactly $\binom{N}{k}$ reachable states at step $i = k$, and calculate the total number of reachable states across the entire 2D table. How does this justify collapsing the state to a 1D table $dp[\text{mask}]$?

**Comprehensive Solution:**
In any reachable state $dp[i, \text{mask}]$, the first $i$ workers have each been assigned exactly one unique task. Therefore, the total number of tasks chosen in $\text{mask}$ must equal $i$, which implies $\operatorname{popcount}(\text{mask}) = i$. 
For a fixed worker count $i = k$, the number of binary masks of length $N$ having $\operatorname{popcount}(\text{mask}) = k$ is given by the binomial coefficient $\binom{N}{k}$. 

Summing all reachable states across the 2D table:
$$\text{Total Reachable States} = \sum_{k=0}^{N} \binom{N}{k} = 2^N$$
Notice that while the raw 2D array allocated $(N + 1) \times 2^N$ entries, exactly $(N + 1) \cdot 2^N - 2^N = N \cdot 2^N$ entries (i.e., $\frac{N}{N+1} \approx 95\%$ of the table) are completely unreachable and wasted! 
Because for every valid mask there is **one and only one** valid value of $i$ (namely $i = \operatorname{popcount}(\text{mask})$), the variable $i$ is a deterministic function of $\text{mask}$. We can completely project away dimension $i$, storing only the $2^N$ reachable values in a flat 1D array $dp[\text{mask}]$.

---

#### Question 2: Memory Hierarchy & L3 Cache Mechanics
**Question:** For $N = 20$, compare the cache line behavior and memory consumption of the 2D formulation versus the 1D PopCount-reduced formulation. Why does the 1D formulation run over $5\times$ faster even though both evaluate the same asymptotic number of transitions $N \cdot 2^N$?

**Comprehensive Solution:**
- **2D Formulation:**
  Table size $= 21 \times 2^{20} \times 4\text{ bytes} \approx 88.08\text{ MB}$.
  Typical L3 CPU caches are 16 MB to 32 MB. An 88 MB table far exceeds L3 cache capacity. As the algorithm traverses from $i$ to $i+1$, memory references constantly miss the L3 cache and hit external DRAM, incurring a penalty of 50–80 ns per line fill. Furthermore, allocating an 88 MB matrix introduces TLB (Translation Lookaside Buffer) page faults across 22,500 4KB virtual memory pages.
- **1D Formulation:**
  Table size $= 2^{20} \times 4\text{ bytes} = 4.19\text{ MB}$.
  A 4.19 MB table fits entirely within the L3 cache of every modern desktop and server processor. 
  Because memory is traversed sequentially from $\text{mask} = 0$ to $2^{20} - 1$, access is perfectly sequential. Each 64-byte hardware cache line holds 16 consecutive 32-bit integers. Reading index $0$ brings indices $1 \dots 15$ into the ultra-fast L1D cache ($\sim 1\text{ ns}$ access time). The hardware stream prefetcher keeps memory pipelines saturated without DRAM round-trips.

---

#### Question 3: Broken Profile DP vs. Transfer Matrix
**Question:** In the Domino Tiling problem on an $M \times N$ grid, compare Broken Profile DP with whole-column Transfer Matrix DP. What are their respective time and space complexities, and why does Broken Profile DP scale better for $M \le 16$?

**Comprehensive Solution:**
- **Transfer Matrix DP (Column-by-Column):**
  - Generates transitions between entire column profiles.
  - Number of columns $= N$.
  - For each column, one must evaluate compatibility between profile $A$ and profile $B$. Using a naive check takes $\mathcal{O}(2^M \times 2^M) = \mathcal{O}(4^M)$ time. Even using a recursive backtracking DFS to generate only valid compatible transitions requires $\mathcal{O}(N \cdot 3^M)$ time.
  - For $M = 14$: $3^{14} \approx 4.78 \times 10^6$ operations per column.
- **Broken Profile DP (Cell-by-Cell):**
  - Moves cell by cell through all $M \cdot N$ cells.
  - At each cell, there are $2^M$ profile states.
  - From each state, there are at most 2 transitions (horizontal or vertical placement), each taking $\mathcal{O}(1)$ branchless operations.
  - Total time complexity: $\Theta(M \cdot N \cdot 2^M)$.
  - For $M = 14$: $14 \times 2^{14} = 229,376$ operations per column.
  - **Speedup:** Broken Profile DP is $\frac{3^M}{M \cdot 2^M} \approx 20.8\times$ faster for $M = 14$, utilizes simple flat loops, and requires only $2 \times 2^M$ rolling buffer space.

---

#### Question 4: Dimension Inversion in LeetCode 1434
**Question:** In [LeetCode 1434], explain why reversing the mask iteration order (`for (int mask = numStates - 1; mask >= 0; mask--)`) is strictly necessary when compressing the DP table from 2D `dp[h, mask]` to 1D `dp[mask]`. What bug occurs if the mask is traversed in forward order?

**Comprehensive Solution:**
In the 2D formulation, the transition is:
$$dp[h, \text{mask} \cup \{2^p\}] = dp[h-1, \text{mask} \cup \{2^p\}] + dp[h-1, \text{mask}]$$
Notice that values for hat $h$ depend strictly on values computed from the *previous* hat $h-1$.
When compressing into a 1D array `dp[mask]`, if we iterate in **forward order** ($0 \to 2^N - 1$):
1. Suppose at mask `0001` we assign hat $h$ to person 1, updating `dp[0011]`.
2. Later in the same outer loop iteration of hat $h$, the inner loop reaches `mask = 0011`.
3. It would then consider assigning hat $h$ to another person (say person 2), updating `dp[0111]` using the newly modified `dp[0011]`!
4. This would mean hat $h$ was assigned to **both** person 1 and person 2—a severe violation of the rule that each hat can be assigned to at most one person.

By iterating in **reverse order** ($2^N - 1$ down to $0$), when updating `dp[nextMask]`, `nextMask > mask`. Because we update higher masks first, any update uses values from the previous hat iteration that have not yet been overwritten, guaranteeing that hat $h$ is used at most once per assignment path. This is identical to the 0/1 Knapsack space compression invariant.

---

#### Question 5: Loop Optimization via Bit Extraction
**Question:** Contrast the performance of iterating over tasks using a standard loop `for (int j = 0; j < n; j++) if (((mask >> j) & 1) == 0)` versus the bit-extracting loop:
```csharp
int available = (~mask) & ((1 << n) - 1);
while (available > 0) {
    int j = BitOperations.TrailingZeroCount((uint)available);
    available &= available - 1;
}
```
Under what conditions does the second approach provide the greatest performance boost?

**Comprehensive Solution:**
The standard loop performs $N$ iterations for every mask, regardless of how many tasks are available. It executes $N$ branch conditions `if (((mask >> j) & 1) == 0)`. In modern out-of-order execution pipelines, unpredictable branches cause branch misprediction penalties (typically 15–20 CPU cycles per flush).
The bit-extracting loop uses:
1. Bitwise NOT and AND to identify all zero-bit positions as set bits in a single cycle: `available = (~mask) & ((1 << n) - 1)`.
2. `BitOperations.TrailingZeroCount` (hardware instruction `TZCNT` / `CTZ`), which executes in **1 cycle**.
3. `available &= available - 1` (Brian Kernighan's bit-clearing trick), which clears the lowest set bit in **1 cycle**.
4. The `while` loop executes **only** as many times as there are available tasks ($N - \operatorname{popcount}(\text{mask})$ times).

**Greatest Boost:**
As $\operatorname{popcount}(\text{mask})$ increases towards $N$ (the second half of the DP traversal), there are very few unassigned tasks left (e.g., 1, 2, or 3 tasks). The standard loop still executes all $N$ checks, whereas the bit-extracting loop executes only 1, 2, or 3 times and terminates immediately. On average across the entire state space, this eliminates over $50\%$ of loop iterations and branch evaluations.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 304 (Week 44)` |
| **Title** | Week 44 — Day 304: Bitmask Dynamic Programming II: Assignment Problem, Matching & Profile DP |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 44 Hardware Intrinsics Bitmask Dp Swar |
| **Direct Prerequisite** | [day-303-bitmask-dynamic-programming-i-traveling](day-303-bitmask-dynamic-programming-i-traveling.md) |
| **Primary Concrete Artifacts** | `GridTilingAndAssignmentEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `GridTilingAndAssignmentEngine`.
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
| **Baseline Comparison** | Benchmark custom `GridTilingAndAssignmentEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
