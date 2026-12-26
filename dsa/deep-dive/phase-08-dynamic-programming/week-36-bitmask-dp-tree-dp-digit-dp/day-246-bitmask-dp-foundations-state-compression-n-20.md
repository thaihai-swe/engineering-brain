---
title: "Week 36 — Day 246: Bitmask DP Foundations: State Compression for N <= 20, Hamiltonian Paths & Traveling Salesperson (TSP)"
---

# Week 36 — Day 246: Bitmask DP Foundations: State Compression for N <= 20, Hamiltonian Paths & Traveling Salesperson (TSP)

---

## 1. TEACH: Integer Bitmask State Compression & The Held-Karp Algorithm

### The Combinatorial Barrier: Sets vs. Primitive Registers

In computational complexity and graph theory, problems involving subsets of vertices—such as the **Hamiltonian Path Problem**, the **Traveling Salesperson Problem (TSP)**, and the **Shortest Common Superstring**—are classically NP-hard. 

A naive permutation search enumerates all $N!$ possible vertex orderings. For small input sizes, the factorial function grows with devastating speed:

$$\begin{aligned}
N = 5:  \quad & 5! = 120 \\
N = 10: \quad & 10! = 3,628,800 \ (\approx 3.63 \times 10^6) \\
N = 15: \quad & 15! = 1,307,674,368,000 \ (\approx 1.31 \times 10^{12}) \\
N = 20: \quad & 20! = 2,432,902,008,176,640,000 \ (\approx \mathbf{2.43 \times 10^{18}})
\end{aligned}$$

At $N = 20$, an algorithm evaluating $10^9$ permutations per second would require **77 years** of continuous CPU execution.

To break this factorial barrier, we observe that the order in which intermediate vertices were visited is often irrelevant to future transitions. All that matters for future decisions is:
1. **Which subset of vertices has already been visited?**
2. **What is the current endpoint (last visited vertex)?**

If we represent the subset of visited vertices as a hash set `HashSet<int>`, hashing overhead and dynamic heap allocations would consume gigabytes of RAM and introduce severe latency. 

**The Bitmask State Compression Breakthrough:**
Every subset of an $N$-element universe $\{0, 1, \dots, N-1\}$ corresponds uniquely to an integer whose binary representation has the $k$-th bit set to $1$ if and only if element $k$ is included in the subset:

$$\text{Subset } S \subseteq \{0, \dots, N-1\} \iff \text{mask} = \sum_{k \in S} 2^k \in [0, 2^N - 1]$$

For $N \le 31$, the entire subset is stored in a single 32-bit primitive integer register (`int`). For $N \le 63$, a 64-bit integer (`long` or `ulong`) suffices. All set operations collapse into single-cycle bitwise hardware instructions:

```
+-----------------------------------------------------------------------------------+
| BITWISE SET ALGEBRA CHEAT SHEET (Single-Cycle CPU Instructions)                   |
+-----------------------------------------------------------------------------------+
| Operation            | Mathematical Set Equivalent | C# Bitwise Expression        |
+----------------------+-----------------------------+------------------------------+
| Empty Set            | S = empty                   | int mask = 0;                |
| Full Universe        | S = {0, 1, ..., N-1}        | int mask = (1 << N) - 1;     |
| Add element u        | S union {u}                 | mask | (1 << u);             |
| Remove element u     | S \ {u}                     | mask & ~(1 << u);            |
| Test membership      | u in S                      | ((mask >> u) & 1) == 1;      |
| Toggle element u     | S symmetric-diff {u}        | mask ^ (1 << u);             |
| Set Cardinality |S|  | popcount(S)                 | BitOperations.PopCount((uint)mask); |
| Clear lowest set bit | S \ {min(S)}                | mask & (mask - 1);           |
| Extract lowest bit   | {min(S)}                    | mask & (-mask);              |
| Iterate all submasks | sub subset of mask          | for (int s = m; s > 0; s = (s - 1) & m) |
+-----------------------------------------------------------------------------------+
```

---

### The Held-Karp Algorithm for the Traveling Salesperson Problem (TSP)

Published independently by Michael Held and Richard M. Karp in 1962 (and by Richard Bellman in 1962), the **Held-Karp algorithm** applies dynamic programming over subset bitmasks to solve the exact TSP.

#### Formal Problem Definition
Given $N$ cities and a cost matrix $\text{dist}[u][v]$ representing the travel cost from city $u$ to city $v$, find a tour that visits every city exactly once and returns to the starting city (without loss of generality, city $0$) with minimum total cost.

#### State Space Definition
Let $\text{dp}[\text{mask}][u]$ represent:
> **The minimum cost of a path that starts at city $0$, visits exactly the subset of cities represented by $\text{mask}$, and currently terminates at city $u$ (where $u \in \text{mask}$ and $0 \in \text{mask}$).**

- Dimension of `mask`: $2^N$ possible subsets ($0 \dots 2^N - 1$).
- Dimension of current city $u$: $N$ possible endpoints ($0 \dots N - 1$).
- Total number of states:
  $$|\mathcal{S}| = N \cdot 2^N$$

#### Base Case
We start at city $0$. The subset containing only city $0$ is represented by $\text{mask} = 2^0 = 1$:
$$\text{dp}[1][0] = 0$$
All other states are initialized to $\infty$.

#### The Bellman-Held-Karp Recurrence
To reach state $(\text{mask}, u)$, the salesman must have previously been at some predecessor city $v \in \text{mask}$ ($v \ne u$), having visited the subset $\text{mask} \setminus \{u\}$. Therefore:

$$\mathbf{dp[\text{mask}][u] = \min_{\substack{v \in \text{mask} \\ v \ne u}} \Big( dp[\text{mask} \setminus \{u\}][v] + \text{dist}[v][u] \Big)}$$

In bitwise notation, $\text{mask} \setminus \{u\} \equiv \text{mask} \ \& \ \sim(1 \ll u)$ (or simply $\text{mask} \ \hat{} \ (1 \ll u)$ since bit $u$ is known to be set).

#### Final Tour Closure
Once all $N$ cities have been visited, the mask is full: $\text{mask}_{\text{full}} = (1 \ll N) - 1$.
The salesman must return from the final city $u$ back to the starting city $0$:

$$\text{Optimal Tour Cost} = \min_{1 \le u < N} \Big( \text{dp}[(1 \ll N) - 1][u] + \text{dist}[u][0] \Big)$$

```
TRANSITION GRAPH OF HELD-KARP:

Mask: {0} (mask=1)      ---> dp[1][0] = 0
                          /          \
                         /            \
Mask: {0, 1} (mask=3)  dp[3][1]     dp[5][2]  Mask: {0, 2} (mask=5)
                         \            /
                          \          /
                       Mask: {0, 1, 2} (mask=7)
                       dp[7][1] = min(dp[5][2] + dist[2][1])
                       dp[7][2] = min(dp[3][1] + dist[1][2])
```

---

### Complexity Analysis: Factorial to Exponential Collapse

Let us calculate the exact computational savings achieved by Held-Karp over naive permutation search:

- **State Space:** $N \cdot 2^N$ states.
- **Transitions per State:** To compute $\text{dp}[\text{mask}][u]$, we iterate over all $v \in \text{mask}$ ($v \ne u$), taking at most $N$ operations.
- **Total Time Complexity:**
  $$\mathcal{O}(N^2 \cdot 2^N)$$
- **Total Auxiliary Space:**
  $$\mathcal{O}(N \cdot 2^N) \text{ integers}$$

For $N = 20$:
$$N^2 \cdot 2^N = 20^2 \cdot 2^{20} = 400 \times 1,048,576 = \mathbf{4.19 \times 10^8 \text{ operations}}$$

A modern CPU executing $2 \times 10^9$ instructions per second evaluates $4.19 \times 10^8$ operations in **~200 milliseconds**!
The factorial-to-exponential reduction transforms an impossible **77-year calculation** into a **sub-second response**.

---

### Bitmask BFS: Shortest Path Visiting All Nodes ([LeetCode 847])

Not all bitmask path problems are simple DAGs. In [LeetCode 847], an unweighted undirected graph allows:
- Visiting the same node multiple times.
- Traversal across the same edge multiple times.

When cycles and revisits are allowed, standard topological DP cannot be applied because the state graph contains cycles. However, because edge weights are uniform ($1$), we can execute a **Multi-Source Breadth-First Search (BFS)** over the augmented state space:

$$\text{State} = \langle u, \, \text{mask} \rangle$$

1. **State Space:** $N \cdot 2^N$.
2. **Queue Initialization:** Enqueue all $N$ vertices as potential starting points at step $0$:
   $$\text{Queue} \gets \{ (i, \, 1 \ll i) \mid 0 \le i < N \}$$
3. **Visited Matrix:** `visited[u, mask]` prevents processing the same vertex with the same visited subset more than once.
4. **BFS Wavefront:** The first time any state dequeues with $\text{mask} == (1 \ll N) - 1$, the current step count is mathematically guaranteed to be the minimum shortest path length.

---

## 2. IMPLEMENT: Production-Grade Bitmask TSP Engine & Graph Explorer (.NET 8+)

Below is the complete, self-contained C# (.NET 8+) implementation container housing `BitmaskTspEngine`. It provides:
1. `SolveExactTsp`: Full Held-Karp algorithm with path reconstruction.
2. `ShortestPathLength`: Multi-source bitmask BFS for [LeetCode 847].
3. `ShortestSuperstring`: Reduction of Shortest Common Superstring to Asymmetric TSP for [LeetCode 943].
4. Self-validating test harness in `Main()` with rich assertions.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Numerics;
using System.Text;

namespace DynamicProgramming.Bitmask
{
    /// <summary>
    /// Production-grade suite solving exact combinatorial subset optimization problems:
    /// 1. Held-Karp Exact TSP with tour reconstruction (O(N^2 * 2^N)).
    /// 2. Multi-Source Bitmask BFS for Shortest Path Visiting All Nodes (LeetCode 847).
    /// 3. Asymmetric TSP reduction for Shortest Common Superstring (LeetCode 943).
    /// </summary>
    public static class BitmaskTspEngine
    {
        private const int INF = 1_000_000_000;

        // ====================================================================
        // SECTION A: HELD-KARP EXACT TSP (Tour Reconstruction)
        // ====================================================================

        /// <summary>
        /// Solves the symmetric or asymmetric Traveling Salesperson Problem (TSP)
        /// using the Held-Karp dynamic programming algorithm.
        /// </summary>
        /// <param name="dist">N x N distance matrix.</param>
        /// <returns>A tuple containing the optimal tour cost and the ordered sequence of visited cities.</returns>
        public static (int MinCost, IReadOnlyList<int> Tour) SolveExactTsp(int[,] dist)
        {
            ArgumentNullException.ThrowIfNull(dist);

            int n = dist.GetLength(0);
            if (n != dist.GetLength(1))
            {
                throw new ArgumentException("Distance matrix must be square.", nameof(dist));
            }

            if (n <= 1)
            {
                return (0, new[] { 0 });
            }

            if (n > 22)
            {
                throw new ArgumentOutOfRangeException(nameof(dist), "Exact TSP via Bitmask DP is limited to N <= 22.");
            }

            int numStates = 1 << n;
            // dp[mask, u] = min cost to visit subset 'mask' ending at city 'u'
            int[,] dp = new int[numStates, n];
            int[,] parent = new int[numStates, n];

            // Initialize DP table to infinity
            for (int mask = 0; mask < numStates; mask++)
            {
                for (int u = 0; u < n; u++)
                {
                    dp[mask, u] = INF;
                    parent[mask, u] = -1;
                }
            }

            // Base case: starting at city 0 with mask (1 << 0) = 1
            dp[1, 0] = 0;

            // Iterate over all subsets by ascending mask integer value
            // (automatically satisfies topological order because submasks have fewer bits)
            for (int mask = 1; mask < numStates; mask++)
            {
                // Optimization: City 0 must always be in the visited set
                if ((mask & 1) == 0) continue;

                for (int u = 0; u < n; u++)
                {
                    // City u must be in mask
                    if ((mask & (1 << u)) == 0) continue;
                    if (dp[mask, u] == INF) continue;

                    // Try extending the tour to city v not yet visited
                    for (int v = 0; v < n; v++)
                    {
                        if ((mask & (1 << v)) != 0) continue; // v already visited

                        int nextMask = mask | (1 << v);
                        int newCost = dp[mask, u] + dist[u, v];

                        if (newCost < dp[nextMask, v])
                        {
                            dp[nextMask, v] = newCost;
                            parent[nextMask, v] = u;
                        }
                    }
                }
            }

            // Complete the cycle: return from last city u back to city 0
            int fullMask = numStates - 1;
            int minTourCost = INF;
            int lastCity = -1;

            for (int u = 1; u < n; u++)
            {
                if (dp[fullMask, u] != INF)
                {
                    int totalCost = dp[fullMask, u] + dist[u, 0];
                    if (totalCost < minTourCost)
                    {
                        minTourCost = totalCost;
                        lastCity = u;
                    }
                }
            }

            // Reconstruct optimal tour path backwards
            List<int> tour = new List<int>();
            int currMask = fullMask;
            int currCity = lastCity;

            while (currCity != -1)
            {
                tour.Add(currCity);
                int prevCity = parent[currMask, currCity];
                currMask ^= (1 << currCity);
                currCity = prevCity;
            }

            tour.Reverse();
            tour.Add(0); // Return to start

            return (minTourCost, tour);
        }

        // ====================================================================
        // SECTION B: SHORTEST PATH VISITING ALL NODES (LeetCode 847)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 847: Shortest Path Visiting All Nodes in an undirected graph.
        /// Nodes and edges may be revisited. Uses Multi-Source BFS on state (node, mask).
        /// Complexity: O(N * 2^N) time and space.
        /// </summary>
        public static int ShortestPathLength(int[][] graph)
        {
            ArgumentNullException.ThrowIfNull(graph);

            int n = graph.Length;
            if (n <= 1) return 0;

            int targetMask = (1 << n) - 1;
            bool[,] visited = new bool[n, 1 << n];
            Queue<(int Node, int Mask, int Dist)> queue = new Queue<(int, int, int)>();

            // Multi-source initialization: any node can be the starting point
            for (int i = 0; i < n; i++)
            {
                int initialMask = 1 << i;
                queue.Enqueue((i, initialMask, 0));
                visited[i, initialMask] = true;
            }

            while (queue.Count > 0)
            {
                var (curr, mask, dist) = queue.Dequeue();

                // Target condition: all vertices visited
                if (mask == targetMask)
                {
                    return dist;
                }

                // Explore all neighbors
                foreach (int next in graph[curr])
                {
                    int nextMask = mask | (1 << next);
                    if (!visited[next, nextMask])
                    {
                        visited[next, nextMask] = true;
                        queue.Enqueue((next, nextMask, dist + 1));
                    }
                }
            }

            return -1;
        }

        // ====================================================================
        // SECTION C: SHORTEST COMMON SUPERSTRING (LeetCode 943)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 943: Find the Shortest Superstring.
        /// Formulates problem as Asymmetric TSP by maximizing prefix-suffix overlaps.
        /// Complexity: O(N^2 * 2^N) time.
        /// </summary>
        public static string ShortestSuperstring(string[] words)
        {
            ArgumentNullException.ThrowIfNull(words);
            int n = words.Length;
            if (n == 0) return string.Empty;
            if (n == 1) return words[0];

            // Step 1: Precompute overlap matrix
            // overlap[i, j] = maximum characters of suffix of words[i] that match prefix of words[j]
            int[,] overlap = new int[n, n];
            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    if (i != j)
                    {
                        overlap[i, j] = ComputeOverlap(words[i], words[j]);
                    }
                }
            }

            // Step 2: DP over subsets
            // dp[mask, i] = maximum total overlap using subset 'mask' ending at words[i]
            int numStates = 1 << n;
            int[,] dp = new int[numStates, n];
            int[,] parent = new int[numStates, n];

            for (int mask = 0; mask < numStates; mask++)
            {
                for (int i = 0; i < n; i++)
                {
                    parent[mask, i] = -1;
                }
            }

            for (int mask = 1; mask < numStates; mask++)
            {
                for (int u = 0; u < n; u++)
                {
                    if ((mask & (1 << u)) == 0) continue;

                    int prevMask = mask ^ (1 << u);
                    if (prevMask == 0) continue; // Base case: single word in mask

                    for (int v = 0; v < n; v++)
                    {
                        if ((prevMask & (1 << v)) != 0)
                        {
                            int val = dp[prevMask, v] + overlap[v, u];
                            if (val > dp[mask, u])
                            {
                                dp[mask, u] = val;
                                parent[mask, u] = v;
                            }
                        }
                    }
                }
            }

            // Find the best ending word with maximum total overlap
            int fullMask = numStates - 1;
            int maxOverlap = -1;
            int lastWord = -1;

            for (int i = 0; i < n; i++)
            {
                if (dp[fullMask, i] > maxOverlap)
                {
                    maxOverlap = dp[fullMask, i];
                    lastWord = i;
                }
            }

            // Reconstruct path
            List<int> order = new List<int>();
            int currMask = fullMask;
            int currNode = lastWord;

            while (currNode != -1)
            {
                order.Add(currNode);
                int prevNode = parent[currMask, currNode];
                currMask ^= (1 << currNode);
                currNode = prevNode;
            }

            order.Reverse();

            // Build result superstring
            StringBuilder sb = new StringBuilder(words[order[0]]);
            for (int k = 1; k < order.Count; k++)
            {
                int prev = order[k - 1];
                int curr = order[k];
                int shared = overlap[prev, curr];
                sb.Append(words[curr].Substring(shared));
            }

            return sb.ToString();
        }

        private static int ComputeOverlap(string a, string b)
        {
            int maxOverlap = Math.Min(a.Length, b.Length);
            for (int len = maxOverlap; len > 0; len--)
            {
                if (a.EndsWith(b.Substring(0, len), StringComparison.Ordinal))
                {
                    return len;
                }
            }
            return 0;
        }

        // ====================================================================
        // SECTION D: VERIFICATION HARNESS & TEST SUITE
        // ====================================================================

        public static void Main()
        {
            Console.WriteLine("Executing BitmaskTspEngine verification suite...");

            // 1. Exact TSP Verification on 4-city metric graph
            // Cities 0, 1, 2, 3 with distances:
            // 0 -> 1 (10), 0 -> 2 (15), 0 -> 3 (20)
            // 1 -> 2 (35), 1 -> 3 (25)
            // 2 -> 3 (30)
            int[,] dist = new int[,]
            {
                {  0, 10, 15, 20 },
                { 10,  0, 35, 25 },
                { 15, 35,  0, 30 },
                { 20, 25, 30,  0 }
            };

            var (minCost, tour) = SolveExactTsp(dist);
            // Possible tours:
            // 0 -> 1 -> 3 -> 2 -> 0: 10 + 25 + 30 + 15 = 80
            // 0 -> 2 -> 3 -> 1 -> 0: 15 + 30 + 25 + 10 = 80
            // 0 -> 1 -> 2 -> 3 -> 0: 10 + 35 + 30 + 20 = 95
            Debug.Assert(minCost == 80, $"TSP minimum cost must be 80, got {minCost}");
            Debug.Assert(tour.Count == 5, "Tour must visit 4 cities and return to 0 (5 elements).");
            Debug.Assert(tour[0] == 0 && tour[^1] == 0, "Tour must start and end at city 0.");

            // 2. LeetCode 847: Shortest Path Visiting All Nodes
            // Example 1: [[1,2,3],[0],[0],[0]] -> 4
            // Star graph centered at 0: 1 -> 0 -> 2 -> 0 -> 3 (4 edges)
            int[][] graph1 = new int[][]
            {
                new[] { 1, 2, 3 },
                new[] { 0 },
                new[] { 0 },
                new[] { 0 }
            };
            int pathLen1 = ShortestPathLength(graph1);
            Debug.Assert(pathLen1 == 4, $"Star graph path length must be 4, got {pathLen1}");

            // Example 2: [[1],[0,2,4],[1,3,4],[2],[1,2]] -> 4
            int[][] graph2 = new int[][]
            {
                new[] { 1 },
                new[] { 0, 2, 4 },
                new[] { 1, 3, 4 },
                new[] { 2 },
                new[] { 1, 2 }
            };
            int pathLen2 = ShortestPathLength(graph2);
            Debug.Assert(pathLen2 == 4, $"Graph2 path length must be 4, got {pathLen2}");

            // 3. LeetCode 943: Shortest Common Superstring
            // ["alex","loves","leetcode"] -> "alexlovesleetcode"
            string[] words1 = { "alex", "loves", "leetcode" };
            string super1 = ShortestSuperstring(words1);
            foreach (var w in words1)
            {
                Debug.Assert(super1.Contains(w), $"Superstring '{super1}' must contain '{w}'");
            }

            // ["catg","ctaagt","gcta","ttca","atgcatc"]
            string[] words2 = { "catg", "ctaagt", "gcta", "ttca", "atgcatc" };
            string super2 = ShortestSuperstring(words2);
            foreach (var w in words2)
            {
                Debug.Assert(super2.Contains(w), $"Superstring '{super2}' must contain '{w}'");
            }
            // Length should be optimal (32 or less)
            Debug.Assert(super2.Length <= 32, $"Superstring length must be <= 32, got {super2.Length}");

            // 4. Bitwise Submask Iteration Correctness Test
            int testMask = 0b1011; // 11 in decimal (bits 0, 1, 3 set)
            int submaskCount = 0;
            for (int sub = testMask; sub > 0; sub = (sub - 1) & testMask)
            {
                submaskCount++;
                Debug.Assert((sub & ~testMask) == 0, "Submask must strictly be a subset of testMask.");
            }
            // A set of 3 elements has 2^3 - 1 = 7 non-empty subsets
            Debug.Assert(submaskCount == 7, $"Popcount 3 must have 7 non-empty submasks, got {submaskCount}");

            Console.WriteLine("All BitmaskTspEngine assertions verified successfully.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic Invariants & The 5-Dimension Staff Deep-Dive

### Invariant 1: State Compression Sufficiency (The Markov Invariant)

In order for a dynamic programming state to be valid, it must satisfy the **Markov Property**:
> Conditioned on the present state, the future evolution of the process is independent of past history.

In path search over graphs:
- Does the exact permutation order of the previously visited nodes matter? **No.**
- If two distinct path prefixes $P_1 = (0 \to 2 \to 1)$ and $P_2 = (0 \to 1 \to 2)$ both visit subset $\{0, 1, 2\}$ and currently stand at city $2$, any subsequent extension to unvisited cities $\{3, 4, \dots\}$ will incur identical future edge costs.
- Therefore, the pair $\langle \text{mask}, u \rangle$ completely encapsulates all necessary past information. We retain only the minimum cost among all paths achieving state $\langle \text{mask}, u \rangle$:

$$\text{dp}[\text{mask}][u] = \min_{P \in \text{Paths}(0 \dots u, \, V(P) = \text{mask})} \text{Cost}(P)$$

---

### Invariant 2: Topological Monotonicity via Hamming Weight

How do we guarantee that bottom-up iteration does not query uncomputed states in Bitmask DP?

**Theorem (Integer Value Monotonicity):**
Any submask $S' \subset S$ has a strictly smaller integer value than $S$:
$$S' \subset S \implies \text{Value}(S') < \text{Value}(S)$$

**Proof:**
Since $S' \subset S$, there exists at least one element $k \in S$ such that $k \notin S'$. 
Every element in $S'$ is also in $S$. 
Thus:
$$\text{Value}(S) - \text{Value}(S') = \sum_{j \in S \setminus S'} 2^j \ge 2^k > 0$$

Therefore, iterating the outer loop simply by integer value from $1$ to $2^N - 1$:
```csharp
for (int mask = 1; mask < (1 << n); mask++)
```
guarantees that every submask $\text{mask} \setminus \{u\}$ has already been evaluated and finalized! No complex topological sorting is required; standard integer incrementation serves as the universal topological sort.

---

### Invariant 3: Submask Enumeration Complexity ($\mathcal{O}(3^N)$)

Many advanced bitmask algorithms (e.g., partitioning an array into $K$ subsets or computing vertex covers) require iterating over all submasks for every mask:

```csharp
for (int mask = 0; mask < (1 << n); mask++)
{
    for (int sub = mask; sub > 0; sub = (sub - 1) & mask)
    {
        // Process submask
    }
}
```

What is the total number of operations performed by this nested loop?

**Combinatorial Binomial Theorem:**
For a mask with Hamming weight (popcount) $k$, there are exactly $\binom{N}{k}$ such masks.
A mask with $k$ bits has $2^k$ subsets.
Summing over all possible values of $k \in [0, N]$:

$$\sum_{k=0}^N \binom{N}{k} 2^k = (1 + 2)^N = \mathbf{3^N}$$

Instead of the naive $\mathcal{O}(4^N)$ achieved by testing all $2^N \times 2^N$ pairs, the clever `(sub - 1) & mask` decrementer runs in strictly $\mathcal{O}(3^N)$ time.

---

### The 5-Dimension Staff Deep-Dive

| Dimension | Permutation Backtracking | Held-Karp Bitmask DP | Multi-Source Bitmask BFS | Submask Convolutions |
| :--- | :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $\mathcal{O}(N!)$ factorial. Crashes for $N \ge 13$. | $\mathcal{O}(N^2 \cdot 2^N)$ deterministic polynomial-exponential. Solves $N \le 22$ in $< 1\text{s}$. | $\mathcal{O}(N \cdot 2^N)$ linear in state space. Uniform edge weights. | $\mathcal{O}(3^N)$ via binomial expansion $(1+2)^N$. Solves $N \le 15$. |
| **2. Space Complexity** | $\mathcal{O}(N)$ recursion stack depth. | $\mathcal{O}(N \cdot 2^N)$ integers. For $N=20$, $20 \times 10^6 \times 4\text{ B} \approx \mathbf{80\text{ MB}}$. | $\mathcal{O}(N \cdot 2^N)$ boolean visited table ($\approx \mathbf{20\text{ MB}}$ for $N=20$). | $\mathcal{O}(2^N)$ integers. |
| **3. Memory Locality & Hardware** | Poor: Frequent stack frame allocation/deallocation. | **High spatial locality:** 2D array row `dp[mask, *]` can be stored contiguously in L2/L3 cache. | Queue-based BFS exhibits streaming sequential memory access. | Sequential flat array indexing across bits. |
| **4. Hardware Acceleration** | None. Standard ALU comparisons. | **SIMD Popcount:** Modern x86/ARM CPUs execute `POPCNT` in a single clock cycle. | Single-cycle bitwise shifts and OR operations (`1 << v`, `mask | next`). | `BLSR` instruction (reset lowest set bit) optimizes bit extraction. |
| **5. Asymmetric vs Symmetric** | Handles both identically. | Handles both directed and undirected graphs without algorithmic modification. | Handles arbitrary graph topologies including self-loops and multigraphs. | Operates over pure mathematical lattice subsets. |

---

## 4. DEMONSTRATE: Visual State Transitions & Bitboard Wavefront Traces

### Trace 1: Held-Karp State Wavefront on 4 Cities

Let $N = 4$ cities $\{0, 1, 2, 3\}$. Distance matrix:
```
       To:  0    1    2    3
From 0:  [  0,  10,  15,  20 ]
From 1:  [ 10,   0,  35,  25 ]
From 2:  [ 15,  35,   0,  30 ]
From 3:  [ 20,  25,  30,   0 ]
```

#### Step 1: Base Case (Popcount 1)
- `mask = 0001_2` (City 0 visited):
  - $\text{dp}[1][0] = 0$

#### Step 2: Popcount 2 (Paths of Length 1)
- `mask = 0011_2` (Cities 0, 1):
  - $\text{dp}[3][1] = \text{dp}[1][0] + \text{dist}[0][1] = 0 + 10 = 10$.
- `mask = 0101_2` (Cities 0, 2):
  - $\text{dp}[5][2] = \text{dp}[1][0] + \text{dist}[0][2] = 0 + 15 = 15$.
- `mask = 1001_2` (Cities 0, 3):
  - $\text{dp}[9][3] = \text{dp}[1][0] + \text{dist}[0][3] = 0 + 20 = 20$.

#### Step 3: Popcount 3 (Paths of Length 2)
- `mask = 0111_2` (Cities 0, 1, 2):
  - Ending at 1: $\text{dp}[7][1] = \text{dp}[5][2] + \text{dist}[2][1] = 15 + 35 = 50$.
  - Ending at 2: $\text{dp}[7][2] = \text{dp}[3][1] + \text{dist}[1][2] = 10 + 35 = 45$.
- `mask = 1011_2` (Cities 0, 1, 3):
  - Ending at 1: $\text{dp}[11][1] = \text{dp}[9][3] + \text{dist}[3][1] = 20 + 25 = 45$.
  - Ending at 3: $\text{dp}[11][3] = \text{dp}[3][1] + \text{dist}[1][3] = 10 + 25 = 35$.
- `mask = 1101_2` (Cities 0, 2, 3):
  - Ending at 2: $\text{dp}[13][2] = \text{dp}[9][3] + \text{dist}[3][2] = 20 + 30 = 50$.
  - Ending at 3: $\text{dp}[13][3] = \text{dp}[5][2] + \text{dist}[2][3] = 15 + 30 = 45$.

#### Step 4: Popcount 4 (Full Mask $1111_2 = 15$)
- Ending at 1:
  - From 2: $\text{dp}[13][2] + \text{dist}[2][1] = 50 + 35 = 85$.
  - From 3: $\text{dp}[13][3] + \text{dist}[3][1] = 45 + 25 = 70$.
  - $\text{dp}[15][1] = \min(85, 70) = 70$.
- Ending at 2:
  - From 1: $\text{dp}[11][1] + \text{dist}[1][2] = 45 + 35 = 80$.
  - From 3: $\text{dp}[11][3] + \text{dist}[3][2] = 35 + 30 = 65$.
  - $\text{dp}[15][2] = \min(80, 65) = 65$.
- Ending at 3:
  - From 1: $\text{dp}[7][1] + \text{dist}[1][3] = 50 + 25 = 75$.
  - From 2: $\text{dp}[7][2] + \text{dist}[2][3] = 45 + 30 = 75$.
  - $\text{dp}[15][3] = \min(75, 75) = 75$.

#### Step 5: Cycle Closure Back to City 0
- Return from City 1: $\text{dp}[15][1] + \text{dist}[1][0] = 70 + 10 = \mathbf{80}$.
- Return from City 2: $\text{dp}[15][2] + \text{dist}[2][0] = 65 + 15 = \mathbf{80}$.
- Return from City 3: $\text{dp}[15][3] + \text{dist}[3][0] = 75 + 20 = 95$.

**Optimal Tour Cost:** $\min(80, 80, 95) = \mathbf{80}$.
Optimal Tour: $0 \to 1 \to 3 \to 2 \to 0$ (Cost: $10 + 25 + 30 + 15 = 80$).

---

## 5. PRACTICE: Canonical Bitmask Problems & Comparative Solutions

### Problem 1: Shortest Path Visiting All Nodes ([LeetCode 847] - Hard)

- **Problem Statement:** You have an undirected, connected graph of $N$ nodes from $0$ to $N - 1$. Return the length of the shortest path that visits every node. You may start and stop at any node, revisit nodes multiple times, and reuse edges.
- **Constraints:** $1 \le N \le 12$; graph is connected.
- **Key Strategy:** Multi-source BFS with state `(node, mask)` where `mask` tracks all nodes visited along the current path.

```csharp
public int ShortestPathLength(int[][] graph) 
{
    int n = graph.Length;
    if (n <= 1) return 0;

    int allVisited = (1 << n) - 1;
    var visited = new bool[n, 1 << n];
    var q = new Queue<(int u, int mask)>();

    for (int i = 0; i < n; i++) 
    {
        q.Enqueue((i, 1 << i));
        visited[i, 1 << i] = true;
    }

    int steps = 0;
    while (q.Count > 0) 
    {
        int size = q.Count;
        for (int i = 0; i < size; i++) 
        {
            var (curr, mask) = q.Dequeue();
            if (mask == allVisited) return steps;

            foreach (int next in graph[curr]) 
            {
                int nextMask = mask | (1 << next);
                if (!visited[next, nextMask]) 
                {
                    visited[next, nextMask] = true;
                    q.Enqueue((next, nextMask));
                }
            }
        }
        steps++;
    }
    return -1;
}
```

---

### Problem 2: Find the Shortest Superstring ([LeetCode 943] - Hard)

- **Problem Statement:** Given an array of strings `words`, return the smallest string that contains each string in `words` as a substring.
- **Constraints:** $1 \le \text{words.length} \le 12$; $1 \le \text{words}[i].\text{length} \le 20$.
- **Reduction to Asymmetric TSP:**
  - Let each word be a vertex.
  - Edge weight from word $u$ to word $v$ is the length of word $v$ minus the overlap between suffix of $u$ and prefix of $v$:
    $$\text{cost}(u, v) = |v| - \text{overlap}(u, v)$$
  - Finding the shortest superstring is equivalent to finding a Hamiltonian path visiting all $N$ vertices that minimizes total added character cost!

```csharp
public string ShortestSuperstring(string[] words) 
{
    int n = words.Length;
    int[,] overlap = new int[n, n];
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            if (i != j) overlap[i, j] = CalcOverlap(words[i], words[j]);

    int numStates = 1 << n;
    int[,] dp = new int[numStates, n];
    int[,] parent = new int[numStates, n];

    for (int mask = 1; mask < numStates; mask++) 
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
                    int val = dp[prevMask, v] + overlap[v, u];
                    if (val > dp[mask, u]) 
                    {
                        dp[mask, u] = val;
                        parent[mask, u] = v;
                    }
                }
            }
        }
    }

    int fullMask = numStates - 1, maxOverlap = -1, last = -1;
    for (int i = 0; i < n; i++) 
    {
        if (dp[fullMask, i] > maxOverlap) 
        {
            maxOverlap = dp[fullMask, i];
            last = i;
        }
    }

    var order = new List<int>();
    int currMask = fullMask, curr = last;
    while (curr != -1) 
    {
        order.Add(curr);
        int p = parent[currMask, curr];
        currMask ^= (1 << curr);
        curr = p;
    }
    order.Reverse();

    var sb = new StringBuilder(words[order[0]]);
    for (int k = 1; k < order.Count; k++) 
    {
        int p = order[k - 1], c = order[k];
        sb.Append(words[c].Substring(overlap[p, c]));
    }
    return sb.ToString();
}

private int CalcOverlap(string a, string b) 
{
    for (int len = Math.Min(a.Length, b.Length); len > 0; len--) 
    {
        if (a.EndsWith(b.Substring(0, len), StringComparison.Ordinal)) return len;
    }
    return 0;
}
```

---

## 6. CONNECT: Semiconductor ASIC Wire Routing & SDN Network Optimization

### 1. Semiconductor ASIC Physical Design: Wire Routing & Pin Ordering

In Very Large Scale Integration (VLSI) semiconductor engineering (e.g., designing Apple Silicon M-series, Google TPU, or NVIDIA Blackwell microchips):
- An integrated circuit contains billions of transistors organized into **standard logic cells**.
- During the **Routing Phase** of EDA physical synthesis (Electronic Design Automation tools such as Synopsys IC Compiler or Cadence Innovus):
  - A signal bus or clock net must connect $N$ localized terminal pins distributed across silicon layers.
  - To minimize parasitic capacitance, propagation delay, and metal layer track utilization, the routing engine must determine the optimal sequence in which metal tracks traverse the pins.
- For local multi-pin nets with $N \le 16$ pins:
  - EDA tools execute exact **Bitmask TSP / Steiner Tree DP** algorithms on the fly to compute the provably optimal minimum-wirelength route.
  - Because hardware design rules run millions of routing queries in parallel, compressing pin sets into 32-bit registers ensures the routing engine executes within CPU L1 cache line limits with microsecond latency.

```
VLSI STANDARD CELL PIN ROUTING:
Pin 0 (Output Driver) ---> Pin 2 ---> Pin 1 ---> Pin 3 (Input Receiver)
Bitmask: 0001 -> 0101 -> 0111 -> 1111 (Full Net Visited)
Total Wirelength Minimized: Minimizes RC interconnect latency and signal skew!
```

---

### 2. Software-Defined Networking (SDN) & Autonomous Fleet Dispatch

In modern distributed logistics engines (e.g., Amazon Delivery routing, Uber Pool multi-rider pooling) and Software-Defined Network (SDN) packet telemetry:
- A single vehicle or diagnostic packet probe must service $N$ drop-off waypoints ($N \le 18$) within a dense metropolitan cluster.
- The dispatch server solves an exact **Held-Karp Asymmetric TSP** instance every time traffic conditions change or a dynamic cancellation occurs.
- State compression allows edge gateway servers to re-route thousands of delivery vans concurrently across hundreds of city zones in real time.

---

## 7. CHECKPOINT: Comprehensive Self-Assessment & Mastery Key

### Technical Verification Questions

#### Question 1
Why is the Held-Karp algorithm considered a major theoretical breakthrough over naive brute-force permutation search for TSP?
- **A)** It reduces TSP from an NP-hard problem into a polynomial-time $\mathcal{O}(N^3)$ problem.
- **B)** It collapses the search complexity from factorial $\mathcal{O}(N!)$ down to exponential $\mathcal{O}(N^2 \cdot 2^N)$ by recognizing that the order of intermediate visited vertices is irrelevant for future decisions.
- **C)** It uses greedy sorting to approximate the tour in linear time.
- **D)** It eliminates the need to visit all cities.

#### Question 2
What is the state definition of $\text{dp}[\text{mask}][u]$ in the Held-Karp algorithm?
- **A)** The number of cities in `mask` that have an edge to city $u$.
- **B)** The minimum cost to visit all cities in subset `mask`, starting at city $0$ and currently ending at city $u$.
- **C)** The maximum edge weight connected to vertex $u$.
- **D)** The bitwise representation of the shortest path from $u$ to $0$.

#### Question 3
How many total states exist in the Held-Karp dynamic programming table for an $N$-city problem?
- **A)** $N!$
- **B)** $2^N$
- **C)** $N \cdot 2^N$
- **D)** $N^2$

#### Question 4
In C#, which bitwise operation checks whether the $k$-th city has been visited in integer `mask`?
- **A)** `mask | (1 << k)`
- **B)** `((mask >> k) & 1) == 1`
- **C)** `mask ^ (1 << k)`
- **D)** `mask & (mask - 1)`

#### Question 5
Why does iterating `for (int mask = 1; mask < (1 << N); mask++)` automatically guarantee that subproblems are solved in topological order?
- **A)** Because the compiler automatically sorts loops using quicksort.
- **B)** Because any strict submask $\text{mask}' \subset \text{mask}$ has a strictly smaller integer value than $\text{mask}$, ensuring all dependencies were evaluated in earlier loop iterations.
- **C)** Because masks with fewer ones are processed on the GPU.
- **D)** Because odd masks always precede even masks.

#### Question 6
In [LeetCode 847] (Shortest Path Visiting All Nodes), why is standard topological Bitmask DP replaced by Multi-Source BFS over state $\langle u, \text{mask} \rangle$?
- **A)** Because BFS uses less memory than DP.
- **B)** Because vertices and edges can be revisited, which creates cycles in the state graph; since edge weights are uniform ($1$), BFS finds the shortest path without topological DAG sorting.
- **C)** Because the graph is directed.
- **D)** Because $N$ is greater than 100.

#### Question 7
In [LeetCode 943] (Find the Shortest Superstring), how is the problem reduced to Asymmetric TSP?
- **A)** By sorting words alphabetically.
- **B)** By treating each word as a vertex, with directed edge weight equal to $|v| - \text{overlap}(u, v)$, and finding the Hamiltonian path that minimizes total string length.
- **C)** By concatenating all words together and removing vowels.
- **D)** By building a Trie of all prefixes.

#### Question 8
What is the total number of operations executed when iterating over all submasks of all masks using the nested loop `for (int sub = mask; sub > 0; sub = (sub - 1) & mask)`?
- **A)** $\mathcal{O}(2^N)$
- **B)** $\mathcal{O}(4^N)$
- **C)** $\mathcal{O}(3^N)$
- **D)** $\mathcal{O}(N^3)$

#### Question 9
What does the bitwise expression `mask & (mask - 1)` compute in a single CPU cycle?
- **A)** It inverts all bits in `mask`.
- **B)** It clears the lowest set bit (the least significant 1-bit) in `mask`.
- **C)** It counts the total number of set bits.
- **D)** It multiplies `mask` by 2.

#### Question 10
What is the maximum practical input size $N$ for exact Held-Karp Bitmask DP in technical interviews, and why?
- **A)** $N \le 5$, because bitwise operations are slow.
- **B)** $N \le 20$ to $22$, because the $N \cdot 2^N$ state space fits within standard RAM limits (e.g., $N=20 \implies 80\text{ MB}$, $N=22 \implies 350\text{ MB}$) and executes in under 1 second.
- **C)** $N \le 100$, because 64-bit integers support 100 bits.
- **D)** $N \le 10^5$, because dynamic programming always runs in linear time.

---

### Mastery Key & Detailed Explanations

1. **B is correct.** Naive permutation search evaluates all $N!$ orders. Held-Karp reduces this to $\mathcal{O}(N^2 \cdot 2^N)$ by grouping paths that have visited the exact same set of vertices and ended at the same vertex into a single optimal subproblem state.
2. **B is correct.** $\text{dp}[\text{mask}][u]$ represents the minimum cost among all paths starting at 0, visiting every node whose bit is set in `mask`, and currently ending at node $u$.
3. **C is correct.** There are $2^N$ possible subsets, and for each subset there are up to $N$ possible terminating cities, yielding exactly $N \cdot 2^N$ states in the DP matrix.
4. **B is correct.** Shifting `mask` right by $k$ positions places the $k$-th bit at position 0. Bitwise AND with 1 isolates this bit: if it equals 1, city $k$ is present in the subset.
5. **B is correct.** If subset $A$ is a strict subset of $B$, the numerical value of $A$ as an integer is strictly less than $B$. Thus, iterating the integer `mask` from 1 to $2^N - 1$ visits all subsets of size $k$ after their respective submasks of size $< k$ have already been processed.
6. **B is correct.** In graphs where nodes and edges can be revisited, paths can cycle back. A regular DP table would encounter circular dependencies. However, because edge transitions cost 1 step, a Multi-Source BFS exploration over state $(u, \text{mask})$ finds the shortest path without recursion cycles.
7. **B is correct.** Appending word $v$ immediately after word $u$ costs $|v| - \text{overlap}(u, v)$ extra characters. Finding the shortest superstring that includes all words is equivalent to finding a Hamiltonian path of minimum total weight through the overlap graph.
8. **C is correct.** By the binomial theorem, $\sum_{k=0}^N \binom{N}{k} 2^k = (1 + 2)^N = 3^N$. Submask enumeration avoids testing non-subsets, cutting complexity from $\mathcal{O}(4^N)$ to $\mathcal{O}(3^N)$.
9. **B is correct.** Subtracting 1 flips the lowest set bit and all trailing zeros to ones. Performing bitwise AND with the original mask clears the lowest set bit while keeping all higher bits unchanged.
10. **B is correct.** At $N = 20$, $N \cdot 2^N = 20 \times 1,048,576 \approx 2.09 \times 10^7$ integers, consuming $\approx 80\text{ MB}$ of memory and requiring $\approx 4.19 \times 10^8$ operations, which easily runs in $\approx 200\text{ ms}$. Beyond $N = 22$, memory consumption exceeds 1 GB and execution exceeds interview time limits.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 246 (Week 36)` |
| **Title** | Week 36 — Day 246: Bitmask DP Foundations: State Compression for N <= 20, Hamiltonian Paths & Traveling Salesperson (TSP) |
| **Phase / Week** | Phase 08 Dynamic Programming — Week 36 Bitmask Dp Tree Dp Digit Dp |
| **Direct Prerequisite** | [day-245-interval-dp-split-invariants-45-minute-interview](../week-35-interval-dp-matrix-chain/day-245-interval-dp-split-invariants-45-minute-interview.md) |
| **Primary Concrete Artifacts** | `BitmaskTspEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `BitmaskTspEngine`.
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
| **Baseline Comparison** | Benchmark custom `BitmaskTspEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten 2D `dp[,]` into 1D `T[]`, apply rolling-row space reduction (from $O(NM)$ to $O(\min(N, M))$) when reconstruction isn't needed, and keep inner loops sequential in memory.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
