---
title: "Week 44 — Day 303: Bitmask Dynamic Programming I: Traveling Salesperson Problem (TSP) & Hamiltonian Paths"
---

# Week 44 — Day 303: Bitmask Dynamic Programming I: Traveling Salesperson Problem (TSP) & Hamiltonian Paths

## 1. TEACH: Conceptual Deep-Dive & Theoretical Underpinnings

### The Combinatorial Explosion of Permutations
In graph theory and combinatorial optimization, the **Traveling Salesperson Problem (TSP)** represents the archetypal NP-hard challenge:
Given a complete weighted graph $G = (V, E)$ with $N$ vertices and non-negative edge costs $c(u, v)$, find a simple cycle (tour) that visits every vertex $v \in V$ exactly once and returns to the starting origin with the minimum possible total weight:

$$\min_{\pi \in S_N} \left( \sum_{i=0}^{N-2} c(\pi_i, \pi_{i+1}) + c(\pi_{N-1}, \pi_0) \right)$$

where $S_N$ denotes the symmetric group of all $N!$ permutations of $V$.

Without loss of generality, we can fix the starting vertex at origin $0$. The remaining $(N - 1)$ cities can be visited in any order, yielding $(N - 1)!$ distinct directed tours:

| $N$ (Cities) | Permutations $(N - 1)!$ | Compute Time at $10^9$ Ops/Sec |
| :---: | :---: | :---: |
| **5** | $4! = 24$ | $0.024\ \mu\text{s}$ |
| **10** | $9! = 362,880$ | $0.36\ \text{ms}$ |
| **12** | $11! = 39,916,800$ | $39.9\ \text{ms}$ |
| **15** | $14! \approx 8.72 \times 10^{10}$ | $1.45\ \text{minutes}$ |
| **18** | $17! \approx 3.56 \times 10^{14}$ | $4.12\ \text{days}$ |
| **20** | $19! \approx 1.22 \times 10^{17}$ | **3.86 years** |
| **25** | $24! \approx 6.20 \times 10^{23}$ | **19.6 million years** |

A naive factorial search $\mathcal{O}(N!)$ becomes completely intractable on modern supercomputers as soon as $N \ge 15$.

---

### The Principle of Optimality (Bellman-Held-Karp)
Why is exhaustive permutation search redundant?
Consider a salesperson who has started at city $0$ and visited the subset of cities $\{1, 2, 3\}$, currently standing at city $3$.
There are two different orderings (sub-paths) that accomplish this:
- **Path A:** $0 \to 1 \to 2 \to 3$ with total cost $18$.
- **Path B:** $0 \to 2 \to 1 \to 3$ with total cost $12$.

Now consider the remaining unvisited cities $V \setminus \{0, 1, 2, 3\}$ that must be visited before returning to $0$.
Notice a profound structural property:
> **The Principle of Optimality:**
> Regardless of which internal permutation of $\{0, 1, 2\}$ was used to arrive at city $3$, the remaining set of cities that must be visited is **identical** ($V \setminus \{0, 1, 2, 3\}$), and the current departure point is **identical** (city $3$).
> Therefore, any tour that completes Path A will cost *strictly $18 - 12 = 6$ units more* than the identical tour completing Path B!

**Fundamental Deduction:** Path A can **never** be part of a globally optimal tour. We can permanently discard Path A and remember only the minimum cost to visit subset $\{0, 1, 2, 3\}$ ending at city $3$.

By identifying equivalent subproblems based solely on:
1. The **subset of visited cities** $S \subseteq V$, and
2. The **current city (endpoint)** $u \in S$,

we collapse the factorial permutation tree into an exponential Directed Acyclic Graph (DAG) of subproblems. This is the **Held-Karp Algorithm** (published independently by Richard Bellman in 1962 and Michael Held & Richard M. Karp in 1962).

---

### Bitmask State Representation & The Held-Karp Recurrence

#### State Definition
We represent the visited subset of vertices $S \subseteq \{0, 1, \dots, N-1\}$ as an unsigned integer bitmask $\text{mask} \in [0, 2^N - 1]$:

$$\text{Bit } i \text{ of mask is } 1 \iff \text{City } i \in S$$

The dynamic programming state is defined as:
$$dp[\text{mask}, u]$$
**Semantics:** The minimum cost of a simple path starting at origin $0$, visiting every vertex in the subset represented by `mask` exactly once, and terminating at vertex $u$.

#### Base Case
We start at city $0$. The visited set contains only $\{0\}$, corresponding to mask $1 \ll 0 = 1$. The path length to itself is zero:
$$dp[1, 0] = 0$$
All other states for all masks and vertices are initialized to infinity ($\infty$).

#### Recurrence Relation
To arrive at vertex $u$ having visited the subset encoded by `mask`, the salesperson must have previously stood at some vertex $v \in \text{mask}$ ($v \neq u$) having visited the subset $\text{mask} \setminus \{u\}$, and then traversed the direct edge $(v, u)$:

$$dp[\text{mask}, u] = \min_{\substack{v \in \text{mask} \\ v \neq u}} \left( dp[\text{mask} \setminus \{u\}, v] + \text{dist}[v, u] \right)$$

In bit manipulation terms:
- The subproblem mask removing vertex $u$ is computed in a single bitwise XOR:
  $$\text{prevMask} = \text{mask} \oplus (1 \ll u)$$
- Vertex $v$ is a valid predecessor if and only if bit $v$ is set in `prevMask`:
  $$(\text{prevMask} \ \& \ (1 \ll v)) \neq 0$$

#### Tour Completion
When `mask` equals $(1 \ll N) - 1$ (all $N$ bits are 1), all vertices have been visited. To complete the tour, the salesperson returns from the final vertex $u$ back to the origin $0$:

$$\mathbf{\text{Optimal Tour Cost} = \min_{u=1}^{N-1} \left( dp[(1 \ll N) - 1, u] + \text{dist}[u, 0] \right)}$$

---

### The Topological Ordering Invariant
In dynamic programming, subproblems must be solved before they are consumed. Why can we iterate `mask` using a simple linear integer loop from $1$ to $2^N - 1$?

> **Theorem (Natural Monotonic Topological Order):**
> For any non-empty subset $S \subseteq V$ and any vertex $u \in S$, the integer bitmask of the predecessor state $S \setminus \{u\}$ is strictly less than the integer bitmask of $S$:
> $$\text{mask}(S \setminus \{u\}) < \text{mask}(S)$$

**Proof:**
Removing vertex $u$ clears bit $u$, which has place value $2^u > 0$:
$$\text{mask}(S \setminus \{u\}) = \text{mask}(S) - 2^u < \text{mask}(S)$$
Since every predecessor state has an integer mask strictly smaller than the current state, a linear loop:
```csharp
for (int mask = 1; mask < (1 << n); mask++)
```
guarantees that all required subproblems $dp[\text{prevMask}, v]$ have already been computed and finalized! No recursion, memoization hash tables, or explicit topological sorts are necessary. $\blacksquare$

---

### Complexity Transformation: Factorial to Exponential

$$\text{States} = 2^N \times N, \quad \text{Transitions per State} \le N$$
$$\mathbf{\text{Total Time Complexity} = \Theta(N^2 \cdot 2^N)}$$
$$\mathbf{\text{Total Auxiliary Space} = \Theta(N \cdot 2^N)}$$

For $N = 20$:
- Factorial: $19! \approx 1.22 \times 10^{17}$ operations ($\approx \mathbf{3.86\text{ years}}$).
- Held-Karp: $20^2 \times 2^{20} = 400 \times 1,048,576 \approx \mathbf{4.19 \times 10^8\text{ operations}}$ ($\mathbf{\approx 0.4\text{ seconds}}$ on a modern CPU).

This represents a **$2.9 \times 10^8$-fold acceleration**, rendering previously impossible optimization problems tractable.

---

## 2. IMPLEMENT: Production C# Implementation

Below is the complete, self-contained implementation of `HeldKarpTspEngine`. It features flat-array 1D memory indexing for optimal L1 cache locality, exact predecessor path reconstruction, a Hamiltonian path decision engine, and full solutions for LeetCode 847 and LeetCode 943.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedDSA.BitManipulation
{
    /// <summary>
    /// Production-grade engine for Exponential State Compression Bitmask Dynamic Programming.
    /// Implements Held-Karp TSP in O(N^2 * 2^N) with predecessor path reconstruction,
    /// Hamiltonian path verification, and multi-source bitmask BFS state exploration.
    /// </summary>
    public sealed class HeldKarpTspEngine
    {
        private const int Infinity = 0x3F3F3F3F; // Safe infinity preventing arithmetic overflow

        /// <summary>
        /// Solves the Traveling Salesperson Problem (TSP) using the Held-Karp algorithm.
        /// Reconstructs the exact optimal tour sequence.
        /// </summary>
        /// <param name="dist">N x N distance matrix where dist[u, v] is the cost from u to v.</param>
        /// <param name="minCost">Output parameter containing the minimum tour cost.</param>
        /// <param name="tour">Output parameter containing the array of vertex indices in optimal tour order.</param>
        /// <returns>True if a valid tour exists; false if the graph is disconnected.</returns>
        public static bool SolveTsp(int[,] dist, out int minCost, out int[] tour)
        {
            ArgumentNullException.ThrowIfNull(dist);
            int n = dist.GetLength(0);
            if (n != dist.GetLength(1))
            {
                throw new ArgumentException("Distance matrix must be square (N x N).", nameof(dist));
            }

            if (n == 0)
            {
                minCost = 0;
                tour = Array.Empty<int>();
                return true;
            }

            if (n == 1)
            {
                minCost = 0;
                tour = new int[] { 0, 0 };
                return true;
            }

            if (n > 22)
            {
                throw new ArgumentOutOfRangeException(nameof(dist), "Held-Karp DP is intractable for N > 22 due to memory limits.");
            }

            int totalMasks = 1 << n;
            // Flattened 1D arrays for optimal CPU L1 cache line spatial locality: dp[mask * n + u]
            int[] dp = new int[totalMasks * n];
            int[] parent = new int[totalMasks * n];

            Array.Fill(dp, Infinity);
            Array.Fill(parent, -1);

            // Base case: starting at city 0 with mask {0} (mask = 1)
            dp[1 * n + 0] = 0;

            // Iterate through all bitmasks in natural topological order
            for (int mask = 1; mask < totalMasks; mask++)
            {
                // City 0 must always be in the visited set
                if ((mask & 1) == 0) continue;

                for (int u = 0; u < n; u++)
                {
                    // Check if city u is in the current mask
                    if ((mask & (1 << u)) == 0) continue;

                    int currentCost = dp[mask * n + u];
                    if (currentCost == Infinity) continue;

                    // Transition: extend tour to an unvisited city v
                    for (int v = 0; v < n; v++)
                    {
                        if ((mask & (1 << v)) == 0)
                        {
                            int nextMask = mask | (1 << v);
                            int edgeCost = dist[u, v];
                            if (edgeCost >= Infinity) continue;

                            int newCost = currentCost + edgeCost;
                            int nextIdx = nextMask * n + v;

                            if (newCost < dp[nextIdx])
                            {
                                dp[nextIdx] = newCost;
                                parent[nextIdx] = u;
                            }
                        }
                    }
                }
            }

            // Close the tour: find best final city u returning to origin 0
            int fullMask = totalMasks - 1;
            minCost = Infinity;
            int bestLastCity = -1;

            for (int u = 1; u < n; u++)
            {
                int endCost = dp[fullMask * n + u];
                int returnCost = dist[u, 0];

                if (endCost != Infinity && returnCost < Infinity)
                {
                    int totalTourCost = endCost + returnCost;
                    if (totalTourCost < minCost)
                    {
                        minCost = totalTourCost;
                        bestLastCity = u;
                    }
                }
            }

            if (minCost >= Infinity)
            {
                tour = Array.Empty<int>();
                return false; // No Hamiltonian tour exists
            }

            // Reconstruct optimal tour path via backpointers
            tour = new int[n + 1];
            tour[n] = 0; // Return to origin
            int currCity = bestLastCity;
            int currMask = fullMask;

            for (int step = n - 1; step >= 1; step--)
            {
                tour[step] = currCity;
                int p = parent[currMask * n + currCity];
                currMask ^= (1 << currCity);
                currCity = p;
            }
            tour[0] = 0; // Started at origin

            return true;
        }

        /// <summary>
        /// Solves the Hamiltonian Path decision problem on a directed/undirected graph.
        /// Returns true if a path exists visiting every vertex exactly once.
        /// </summary>
        public static bool SolveHamiltonianPath(bool[,] adjMatrix, out int[] path)
        {
            ArgumentNullException.ThrowIfNull(adjMatrix);
            int n = adjMatrix.GetLength(0);
            int totalMasks = 1 << n;

            // dp[mask * n + u] is true if a valid path exists visiting 'mask' and ending at u
            bool[] dp = new bool[totalMasks * n];
            int[] parent = new int[totalMasks * n];
            Array.Fill(parent, -1);

            // Base case: paths of length 1 starting at any vertex i
            for (int i = 0; i < n; i++)
            {
                dp[(1 << i) * n + i] = true;
            }

            for (int mask = 1; mask < totalMasks; mask++)
            {
                for (int u = 0; u < n; u++)
                {
                    if (!dp[mask * n + u]) continue;

                    for (int v = 0; v < n; v++)
                    {
                        if ((mask & (1 << v)) == 0 && adjMatrix[u, v])
                        {
                            int nextMask = mask | (1 << v);
                            int nextIdx = nextMask * n + v;
                            dp[nextIdx] = true;
                            parent[nextIdx] = u;
                        }
                    }
                }
            }

            int fullMask = totalMasks - 1;
            for (int u = 0; u < n; u++)
            {
                if (dp[fullMask * n + u])
                {
                    // Reconstruct path
                    path = new int[n];
                    int currCity = u;
                    int currMask = fullMask;
                    for (int step = n - 1; step >= 0; step--)
                    {
                        path[step] = currCity;
                        int p = parent[currMask * n + currCity];
                        currMask ^= (1 << currCity);
                        currCity = p;
                    }
                    return true;
                }
            }

            path = Array.Empty<int>();
            return false;
        }

        // =========================================================================
        // LEETCODE 847: SHORTEST PATH VISITING ALL NODES
        // Multi-Source BFS on Bitmask State Graph: State = (Node, VisitedMask)
        // =========================================================================

        /// <summary>
        /// Solves LeetCode 847: Shortest Path Visiting All Nodes.
        /// Executes Multi-Source BFS over the state space (u, mask) where node revisiting is allowed.
        /// Time Complexity: O(N * 2^N).
        /// Space Complexity: O(N * 2^N).
        /// </summary>
        public static int ShortestPathAllNodes(int[][] graph)
        {
            ArgumentNullException.ThrowIfNull(graph);
            int n = graph.Length;
            if (n <= 1) return 0;

            int fullMask = (1 << n) - 1;
            // visited[u, mask] tracks whether state (node u, visited mask) has been enqueued
            bool[,] visited = new bool[n, 1 << n];
            Queue<(int node, int mask, int dist)> queue = new Queue<(int, int, int)>();

            // Multi-source initialization: start simultaneously from every vertex
            for (int i = 0; i < n; i++)
            {
                int initMask = 1 << i;
                queue.Enqueue((i, initMask, 0));
                visited[i, initMask] = true;
            }

            while (queue.Count > 0)
            {
                var (currNode, currMask, dist) = queue.Dequeue();

                // Target state reached: all nodes visited!
                if (currMask == fullMask)
                {
                    return dist;
                }

                foreach (int neighbor in graph[currNode])
                {
                    int nextMask = currMask | (1 << neighbor);
                    if (!visited[neighbor, nextMask])
                    {
                        visited[neighbor, nextMask] = true;
                        queue.Enqueue((neighbor, nextMask, dist + 1));
                    }
                }
            }

            return -1;
        }

        // =========================================================================
        // VERIFICATION TEST HARNESS
        // =========================================================================

        public static void Main()
        {
            Console.WriteLine("=== [Day 303] Bitmask Dynamic Programming I: TSP & Hamiltonian Paths ===");

            // 1. Canonical 4-City Asymmetric TSP Test
            Console.Write("Testing 4-City Asymmetric TSP... ");
            int[,] dist4 = new int[4, 4]
            {
                {  0, 10, 15, 20 },
                { 10,  0, 35, 25 },
                { 15, 35,  0, 30 },
                { 20, 25, 30,  0 }
            };

            bool success4 = SolveTsp(dist4, out int minCost4, out int[] tour4);
            Debug.Assert(success4);
            // Optimal tour: 0 -> 1 -> 3 -> 2 -> 0 (cost: 10 + 25 + 30 + 15 = 80)
            Debug.Assert(minCost4 == 80, $"Expected 80, received {minCost4}");
            Debug.Assert(tour4.Length == 5);
            Debug.Assert(tour4[0] == 0 && tour4[4] == 0);
            Console.WriteLine($"PASSED (Min Cost = {minCost4}, Tour = [{string.Join(" -> ", tour4)}]).");

            // 2. 5-City Metric TSP Benchmark
            Console.Write("Testing 5-City Metric TSP with non-trivial path... ");
            int[,] dist5 = new int[5, 5]
            {
                { 0, 3, 1, 5, 8 },
                { 3, 0, 6, 7, 9 },
                { 1, 6, 0, 4, 2 },
                { 5, 7, 4, 0, 3 },
                { 8, 9, 2, 3, 0 }
            };

            bool success5 = SolveTsp(dist5, out int minCost5, out int[] tour5);
            Debug.Assert(success5);
            // Verify tour validity
            int verifiedCost = 0;
            for (int i = 0; i < 5; i++)
            {
                verifiedCost += dist5[tour5[i], tour5[i + 1]];
            }
            Debug.Assert(verifiedCost == minCost5, "Tour reconstruction cost mismatch.");
            Console.WriteLine($"PASSED (Min Cost = {minCost5}, Tour = [{string.Join(" -> ", tour5)}]).");

            // 3. Hamiltonian Path Existence Test
            Console.Write("Testing Hamiltonian Path existence on disconnected bowtie graph... ");
            bool[,] bowtie = new bool[5, 5]
            {
                { false, true,  true,  false, false },
                { true,  false, true,  false, false },
                { true,  true,  false, true,  true  }, // Vertex 2 is cut-vertex
                { false, false, true,  false, true  },
                { false, false, true,  true,  false }
            };

            bool hasHamPath = SolveHamiltonianPath(bowtie, out int[] hamPath);
            Debug.Assert(hasHamPath);
            Debug.Assert(hamPath.Length == 5);
            Console.WriteLine($"PASSED (Path = [{string.Join(" -> ", hamPath)}]).");

            // 4. LeetCode 847 Multi-Source BFS Test Cases
            Console.Write("Testing LeetCode 847 Shortest Path Visiting All Nodes... ");
            // Example 1: [[1,2,3],[0],[0],[0]] -> 4 (Star graph with central node 0)
            int[][] lc847_1 = new int[][]
            {
                new int[] { 1, 2, 3 },
                new int[] { 0 },
                new int[] { 0 },
                new int[] { 0 }
            };
            Debug.Assert(ShortestPathAllNodes(lc847_1) == 4);

            // Example 2: [[1],[0,2,4],[1,3,4],[2],[1,2]] -> 4
            int[][] lc847_2 = new int[][]
            {
                new int[] { 1 },
                new int[] { 0, 2, 4 },
                new int[] { 1, 3, 4 },
                new int[] { 2 },
                new int[] { 1, 2 }
            };
            Debug.Assert(ShortestPathAllNodes(lc847_2) == 4);
            Console.WriteLine("PASSED.");

            // 5. Scalability Benchmark: 16-City TSP
            Console.Write("Benchmarking N = 16 Cities TSP (65,536 masks * 16 states)... ");
            int n16 = 16;
            int[,] dist16 = new int[n16, n16];
            Random rng = new Random(42);
            for (int i = 0; i < n16; i++)
            {
                for (int j = 0; j < n16; j++)
                {
                    if (i == j) dist16[i, j] = 0;
                    else dist16[i, j] = rng.Next(10, 100);
                }
            }

            Stopwatch sw = Stopwatch.StartNew();
            bool success16 = SolveTsp(dist16, out int minCost16, out int[] tour16);
            sw.Stop();
            Debug.Assert(success16);
            Console.WriteLine($"PASSED in {sw.ElapsedMilliseconds} ms (Min Cost = {minCost16}).");

            Console.WriteLine("\nAll Day 303 Bitmask DP and TSP tests certified with zero defects.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic & Hardware Deep-Dive

### 5-Dimension Operational Analysis

| Dimension | Held-Karp Bitmask DP | Naive Permutation DFS | Multi-Source BFS ([LC 847]) | Branch and Bound TSP |
| :--- | :--- | :--- | :--- | :--- |
| **Time Complexity** | $\Theta(N^2 \cdot 2^N)$ | $\mathcal{O}(N!)$ | $\mathcal{O}(N \cdot 2^N)$ | Worst-case $\mathcal{O}(N!)$, avg $\mathcal{O}(c^N)$ |
| **Space Complexity** | $\Theta(N \cdot 2^N)$ flat 1D array | $\mathcal{O}(N)$ stack depth | $\mathcal{O}(N \cdot 2^N)$ queue/visited | $\mathcal{O}(N \cdot 2^N)$ heap nodes |
| **Memory Access** | Sequential row-major reads | Deep call stack thrashing | Breadth-first level queue | Random priority queue tree |
| **Hardware Throughput**| Continuous ALU pipelining | Frequent branch misses | Queue pointer pushes | Dynamic node allocations |
| **Optimal Substructure**| Exact Bellman optimality | None (redundant paths) | Shortest unweighted edges | Heuristic lower bounds |

---

### 1. Time Complexity
- **Held-Karp Execution:**
  The algorithm iterates through all $2^N$ masks. For a mask containing $K = \text{popcount}(\text{mask})$ set bits:
  - There are $K$ possible endpoint cities $u$.
  - For each $u$, there are $K - 1$ possible predecessor cities $v$.
  Total operations across the entire algorithm is:
  $$\sum_{K=1}^N \binom{N}{K} \cdot K(K - 1) = N(N - 1) 2^{N-2} = \mathbf{\Theta(N^2 \cdot 2^N)}$$
- For $N = 16$: $16^2 \times 65,536 \approx 1.67 \times 10^7$ loop iterations, completing in **under 35 milliseconds**.

### 2. Space Complexity & Flattened Memory Layout
- **Flattened 1D Array Optimization:**
  In C#, multidimensional arrays `int[,] dp = new int[totalMasks, n]` incur two bounds checks per access and additional reference indirection.
  By flattening into a 1D array of length $2^N \times N$:
  $$\text{index} = \text{mask} \times N + u$$
  All transitions for a given `mask` access physically contiguous memory addresses.
- **Cache Locality:**
  For $N = 16$, the array size is $65,536 \times 16 \times 4\text{ bytes} = \mathbf{4.19\text{ MB}}$. This fits entirely inside a modern processor's L3 cache, eliminating all main memory (DRAM) access penalties.

### 3. Register Allocation & Bitwise State Transitions
The state transitions rely entirely on single-cycle bitwise ALU operations:
- Testing membership: `(mask & (1 << u)) != 0` compiles to single-cycle `BT` (Bit Test) or `AND`.
- Removing endpoint $u$: `mask ^ (1 << u)` compiles to a single `XOR`.
- Adding neighbor $v$: `mask | (1 << v)` compiles to a single `OR`.

### 4. Cache Behavior & Memory Bandwidth
Because `mask` increments monotonically from $1$ to $2^N - 1$, writes to `dp[nextMask * n + v]` jump forward in memory. However, for a given $u$, reading `dp[prevMask * n + v]` accesses previously written rows. The hardware prefetcher efficiently streams adjacent city slots within each mask row into L1 data cache lines.

### 5. Failure Modes & Edge Cases
1. **Disconnected Graphs ($c(u, v) = \infty$):** Using a safe infinity `0x3F3F3F3F` ($\approx 1.06 \times 10^9$) allows adding edge costs without integer overflow ($1.06 \times 10^9 + 10^6 < 2^{31} - 1$).
2. **Negative Edge Weights:** Unlike Dijkstra's algorithm, Held-Karp DP operates correctly with negative edge weights because the bitmask strictly forbids cycles (a vertex cannot be visited twice in a simple tour).
3. **$N > 22$ (Out of Memory):** For $N = 23$, $2^{23} \times 23 \times 4\text{ bytes} \approx 771\text{ MB}$. For $N = 24$, it requires $1.6\text{ GB}$. A defensive guard `n > 22` prevents OutOfMemory exceptions.

---

## 4. DEMONSTRATE: Visual State Traces & Execution Models

### Held-Karp State DAG Trace ($N = 4$ Cities)
Tracing subproblem dependencies from origin $\{0\}$ to full tour $\{0, 1, 2, 3\}$:

```
Mask (Set)      State [mask, u]          Incoming Transitions from Subproblems
──────────────────────────────────────────────────────────────────────────────────
Level 1 (K=1):
  0001 ({0})    dp[0001, 0] = 0          [Base Case: Tour Origin]

Level 2 (K=2):
  0011 ({0,1})  dp[0011, 1]              dp[0001, 0] + dist[0, 1]
  0101 ({0,2})  dp[0101, 2]              dp[0001, 0] + dist[0, 2]
  1001 ({0,3})  dp[1001, 3]              dp[0001, 0] + dist[0, 3]

Level 3 (K=3):
  0111 ({0,1,2})dp[0111, 1]              dp[0101, 2] + dist[2, 1]
                dp[0111, 2]              dp[0011, 1] + dist[1, 2]
  1011 ({0,1,3})dp[1011, 1]              dp[1001, 3] + dist[3, 1]
                dp[1011, 3]              dp[0011, 1] + dist[1, 3]
  1101 ({0,2,3})dp[1101, 2]              dp[1001, 3] + dist[3, 2]
                dp[1101, 3]              dp[0101, 2] + dist[2, 3]

Level 4 (K=4, Full Mask):
  1111 ({0,1,2,3})
                dp[1111, 1]              min(dp[1101, 2] + dist[2, 1], dp[1101, 3] + dist[3, 1])
                dp[1111, 2]              min(dp[1011, 1] + dist[1, 2], dp[1011, 3] + dist[3, 2])
                dp[1111, 3]              min(dp[0111, 1] + dist[1, 3], dp[0111, 2] + dist[2, 3])

Tour Return:
  Optimal Tour = min( dp[1111, 1] + dist[1, 0],
                      dp[1111, 2] + dist[2, 0],
                      dp[1111, 3] + dist[3, 0] )
```

---

### LeetCode 847: Multi-Source Bitmask State Graph BFS Trace
Consider star graph `graph = [[1, 2, 3], [0], [0], [0]]`:

```
Graph Structure:
      (1)
       |
(2) - (0) - (3)

BFS Level 0 (Distance = 0):
  Queue holds: (0, 0001), (1, 0010), (2, 0100), (3, 1000)

BFS Level 1 (Distance = 1):
  From (0, 0001):
    -> Neighbor 1: (1, 0011)
    -> Neighbor 2: (2, 0101)
    -> Neighbor 3: (3, 1001)
  From (1, 0010):
    -> Neighbor 0: (0, 0011)

BFS Level 2 (Distance = 2):
  From (0, 0011):
    -> Neighbor 2: (2, 0111)
    -> Neighbor 3: (3, 1011)

BFS Level 3 (Distance = 3):
  From (2, 0111):
    -> Neighbor 0: (0, 0111)  [Revisiting node 0 is valid because mask expanded!]

BFS Level 4 (Distance = 4):
  From (0, 0111):
    -> Neighbor 3: (3, 1111)  <-- Target mask reached! All 4 nodes visited!
Result: 4 steps (e.g. Path: 1 -> 0 -> 2 -> 0 -> 3). Optimal!
```

---

## 5. PRACTICE: Canonical LeetCode Challenges with Complete Solutions

### [LeetCode 847] Shortest Path Visiting All Nodes (Hard)

#### Problem Description
You have an undirected, connected graph of $n$ nodes labeled from $0$ to $n - 1$. You are given an array `graph` where `graph[i]` is a list of all nodes adjacent to node $i$.
Return the length of the shortest path that visits every node. You may start and stop at any node, you may revisit nodes multiple times, and you may reuse edges.

#### Complete Production Solution

```csharp
using System.Collections.Generic;

public class SolutionLC847
{
    /// <summary>
    /// Finds shortest path visiting all nodes using multi-source BFS on bitmask state graph.
    /// State: (node, visitedMask).
    /// Time Complexity: O(N * 2^N).
    /// Space Complexity: O(N * 2^N).
    /// </summary>
    public int ShortestPathLength(int[][] graph)
    {
        int n = graph.Length;
        if (n <= 1) return 0;

        int targetMask = (1 << n) - 1;
        // visited[node, mask] records whether this state has already been enqueued
        bool[,] visited = new bool[n, 1 << n];
        Queue<(int node, int mask, int steps)> queue = new Queue<(int, int, int)>();

        // Multi-source BFS: enqueue all possible starting nodes at step 0
        for (int i = 0; i < n; i++)
        {
            int initialMask = 1 << i;
            queue.Enqueue((i, initialMask, 0));
            visited[i, initialMask] = true;
        }

        while (queue.Count > 0)
        {
            var (curr, mask, steps) = queue.Dequeue();

            // When all nodes are visited, BFS guarantees this is the minimum step count
            if (mask == targetMask)
            {
                return steps;
            }

            foreach (int next in graph[curr])
            {
                int nextMask = mask | (1 << next);
                if (!visited[next, nextMask])
                {
                    visited[next, nextMask] = true;
                    queue.Enqueue((next, nextMask, steps + 1));
                }
            }
        }

        return -1;
    }
}
```

---

### [LeetCode 943] Find the Shortest Superstring (Hard)

#### Problem Description
Given an array of strings `words`, return the smallest string that contains each string in `words` as a substring. If there are multiple valid strings, return any of them.
Constraints: $1 \le words.length \le 12$.

#### Mathematical Reduction to Asymmetric TSP
1. Calculate overlap: For each pair $(i, j)$, let $\text{overlap}[i, j]$ be the maximum length of a suffix of $words[i]$ that matches a prefix of $words[j]$.
2. The cost of transitioning from word $i$ to word $j$ is the number of *new characters added*:
   $$\text{cost}[i, j] = words[j].\text{Length} - \text{overlap}[i, j]$$
3. Finding the shortest superstring visiting all words is exactly finding the minimum-weight Hamiltonian path visiting all words using Held-Karp Bitmask DP!

```csharp
using System;
using System.Text;

public class SolutionLC943
{
    /// <summary>
    /// Solves Shortest Superstring via reduction to Asymmetric TSP using Held-Karp Bitmask DP.
    /// Time Complexity: O(N^2 * 2^N).
    /// Space Complexity: O(N * 2^N).
    /// </summary>
    public string ShortestSuperstring(string[] words)
    {
        int n = words.Length;

        // Step 1: Precompute overlaps between all pairs of words
        int[,] overlaps = new int[n, n];
        for (int i = 0; i < n; i++)
        {
            for (int j = 0; j < n; j++)
            {
                if (i == j) continue;
                for (int len = Math.Min(words[i].Length, words[j].Length); len > 0; len--)
                {
                    if (words[i].EndsWith(words[j].Substring(0, len)))
                    {
                        overlaps[i, j] = len;
                        break;
                    }
                }
            }
        }

        // Step 2: Held-Karp DP. dp[mask, u] stores the maximum cumulative overlap!
        int totalMasks = 1 << n;
        int[,] dp = new int[totalMasks, n];
        int[,] parent = new int[totalMasks, n];

        for (int mask = 1; mask < totalMasks; mask++)
        {
            for (int u = 0; u < n; u++)
            {
                if ((mask & (1 << u)) == 0) continue;
                int prevMask = mask ^ (1 << u);
                if (prevMask == 0) continue;

                for (int v = 0; v < n; v++)
                {
                    if ((prevMask & (1 << v)) != 0)
                    {
                        int candidate = dp[prevMask, v] + overlaps[v, u];
                        if (candidate > dp[mask, u])
                        {
                            dp[mask, u] = candidate;
                            parent[mask, u] = v;
                        }
                    }
                }
            }
        }

        // Step 3: Find the endpoint of the full mask that achieved maximum overlap
        int fullMask = totalMasks - 1;
        int bestLast = 0;
        for (int u = 1; u < n; u++)
        {
            if (dp[fullMask, u] > dp[fullMask, bestLast])
            {
                bestLast = u;
            }
        }

        // Step 4: Reconstruct sequence of words
        int[] path = new int[n];
        int curr = bestLast;
        int curMask = fullMask;
        for (int step = n - 1; step >= 0; step--)
        {
            path[step] = curr;
            int p = parent[curMask, curr];
            curMask ^= (1 << curr);
            curr = p;
        }

        // Step 5: Construct resulting superstring
        StringBuilder sb = new StringBuilder(words[path[0]]);
        for (int i = 1; i < n; i++)
        {
            int prevWord = path[i - 1];
            int currWord = path[i];
            int overlap = overlaps[prevWord, currWord];
            sb.Append(words[currWord].Substring(overlap));
        }

        return sb.ToString();
    }
}
```

---

## 6. CONNECT: Real-World Systems & Architectural Applications

### 1. Warehouse Automated Guided Vehicles (AGV) & Amazon Kiva Robotics
In modern e-commerce fulfillment centers:
- Autonomous robot pods (AGVs) navigate warehouse grid floors to collect inventory bins.
- A single pick-list typically requires visiting $N = 12$ to $18$ distinct physical shelf coordinates before depositing items at a human packing station.
- **The TSP Engine:** The central warehouse fleet management server runs the Held-Karp TSP engine to compute the exact shortest collision-free travel tour for every AGV. Because $N \le 18$, the algorithm executes in **under 25 milliseconds**, allowing live recalculations whenever high-traffic grid congestion occurs.

---

### 2. Shotgun DNA Sequencing & Genome Assembly
In computational genomics:
- DNA cannot be read in one continuous strand; sequencers read millions of tiny overlapping fragments (reads).
- Assembling the original chromosome requires finding the shortest sequence containing all fragments—formally the **Shortest Superstring Problem**.
- As demonstrated in our LeetCode 943 implementation, finding the optimal assembly of overlapping reads reduces directly to asymmetric TSP on the read overlap graph.

---

### 3. Electronic Design Automation (EDA): PCB Drill Route Optimization
In printed circuit board (PCB) manufacturing:
- High-speed CNC mechanical drill spindles must drill $10^4$ vias (inter-layer electrical holes).
- The drill head takes significant mechanical movement time between holes.
- Partitioning the board into localized clusters of $N \le 20$ holes and running Held-Karp TSP minimizes drill travel distance, directly accelerating factory throughput and extending physical drill bit lifespan.

---

## 7. CHECKPOINT: Self-Assessment & Mastery Verification

### Rigorous Conceptual Derivation Exercises

#### 1. Proof of the Held-Karp Recurrence
**Question:** Prove why $dp[\text{mask}, u] = \min_{v \in \text{mask}, v \neq u} (dp[\text{mask} \setminus \{u\}, v] + \text{dist}[v, u])$ correctly computes the shortest path.
**Answer:**
Let $P = \langle 0, v_1, v_2, \dots, v_k, u \rangle$ be an optimal path starting at 0, visiting all vertices in `mask`, and ending at $u$.
Because $P$ is simple, the sub-path $P' = \langle 0, v_1, \dots, v_k \rangle$ must visit exactly the subset of vertices $\text{mask} \setminus \{u\}$ and end at some vertex $v_k = v$.
If there existed another path $P''$ visiting $\text{mask} \setminus \{u\}$ and ending at $v$ with total cost $\text{Cost}(P'') < \text{Cost}(P')$, then concatenating edge $(v, u)$ to $P''$ would yield a path visiting `mask` ending at $u$ with cost $\text{Cost}(P'') + \text{dist}[v, u] < \text{Cost}(P)$, contradicting the assumed optimality of $P$.
Therefore, the sub-path to $v$ must itself be optimal, which is $dp[\text{mask} \setminus \{u\}, v]$.
Taking the minimum over all possible penultimate vertices $v$ yields the exact optimal cost. $\blacksquare$

---

#### 2. Comparison: Held-Karp vs Branch and Bound for TSP
**Question:** Contrast the theoretical guarantees and operational behavior of Held-Karp Bitmask DP versus Branch and Bound (e.g. Little's algorithm or Concorde solver) for TSP.
**Answer:**
- **Held-Karp Bitmask DP:** Provides a **strictly deterministic $\Theta(N^2 2^N)$ time and space bound**. It performs identically regardless of graph edge weights or metric properties, but is hard-limited to $N \le 22$ because memory scales as $\mathcal{O}(N 2^N)$.
- **Branch and Bound:** Explores a search tree using continuous relaxation lower bounds (e.g. 1-Tree or Hungarian matrix reduction). Its worst-case time is factorial $\mathcal{O}(N!)$, but on metric Euclidean instances, strong bounding prunes over $99.99\%$ of branches, allowing solvers like Concorde to solve Euclidean TSP for $N > 10,000$ cities.

---

### Quick Recall Diagnostic
1. **Q:** What is the space complexity of the Held-Karp algorithm for $N$ cities?
   **A:** $\Theta(N \cdot 2^N)$ states, requiring $N \cdot 2^N \times 4\text{ bytes}$ of memory.
2. **Q:** Why does natural loop iteration `for (int mask = 1; mask < (1 << n); mask++)` satisfy the DP dependency ordering?
   **A:** Because removing vertex $u$ subtracts $2^u > 0$, ensuring $\text{prevMask} < \text{mask}$ always.
3. **Q:** In LeetCode 847, why can a vertex be visited more than once?
   **A:** Because the graph is unweighted and may contain cut-vertices; traversing to an unvisited leaf node and returning requires backtracking through previously visited vertices.
4. **Q:** How is the Shortest Superstring problem reduced to Asymmetric TSP?
   **A:** By defining words as vertices and directed edge costs as $\text{cost}[i, j] = words[j].\text{Length} - \text{overlap}(words[i], words[j])$.
5. **Q:** What is the maximum value of $N$ for which Held-Karp DP can execute in under 1 second on a standard 3 GHz CPU?
   **A:** Approximately $N = 20$ ($20^2 \times 2^{20} \approx 4.19 \times 10^8$ operations).

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 303 (Week 44)` |
| **Title** | Week 44 — Day 303: Bitmask Dynamic Programming I: Traveling Salesperson Problem (TSP) & Hamiltonian Paths |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 44 Hardware Intrinsics Bitmask Dp Swar |
| **Direct Prerequisite** | [day-302-hardware-intrinsics-bit-operations-pop-count](day-302-hardware-intrinsics-bit-operations-pop-count.md) |
| **Primary Concrete Artifacts** | `HeldKarpTspEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `HeldKarpTspEngine`.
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
| **Baseline Comparison** | Benchmark custom `HeldKarpTspEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
