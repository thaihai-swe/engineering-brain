---
title: "Week 49 — Day 340: Multi-Structure Hybrid Architecture III: DSU + Offline Query Reordering"
---

# Week 49 — Day 340: Multi-Structure Hybrid Architecture III: DSU + Offline Query Reordering

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

Welcome to Day 340 of the master curriculum. In the preceding modules, we analyzed in-memory hybrid architectures operating in online streaming environments—pairing heaps with hash maps and balanced BSTs with doubly-linked lists. Today, we advance to an architectural paradigm shift: **Offline Query Reordering paired with Disjoint Set Union (DSU)**.

In computational graph theory, the *Dynamic Connectivity Problem* asks whether two vertices $u$ and $v$ belong to the same connected component under an arbitrary sequence of edge additions, edge deletions, and connectivity queries.
1. **Fully Dynamic Online Connectivity (Additions + Deletions):** Requires sophisticated data structures such as Holm-de Lichtenberg-Thorup (HDT) trees or Sleator-Tarjan Link-Cut Trees, carrying an asymptotic per-operation cost of $\mathcal{O}(\log^2 V)$ or $\mathcal{O}(\log V)$ with prohibitive constant factors and complex pointer structures.
2. **Incremental Online Connectivity (Additions Only):** Efficiently solved using standard Disjoint Set Union (DSU) with near-linear amortized time $\mathcal{O}(\alpha(V))$ per operation, where $\alpha$ is the Inverse Ackermann function.
3. **Threshold-Constrained Connectivity Queries:** An incoming stream of queries of the form: *"Is there a path between $u$ and $v$ using only edges with weight strictly less than $W$?"*

If answered online, each threshold query would require filtering edges and recomputing connectivity or executing Dijkstra / BFS searches in $\mathcal{O}(V + E)$ time per query, resulting in an unacceptable total runtime of $\mathcal{O}(Q \cdot (V + E))$.

By recognizing that **the queries do not modify the underlying graph** and **their response order can be arbitrary**, we decouple query arrival time from execution time. This is the essence of **Offline Query Transformation**:
- We record all $Q$ queries alongside their original 0-based index.
- We sort the entire edge set $E$ in ascending order of edge weight: $w(e_1) \le w(e_2) \le \dots \le w(e_m)$.
- We sort all queries $Q$ in ascending order of their threshold limit: $L_1 \le L_2 \le \dots \le L_q$.
- We maintain a single Disjoint Set Union (DSU) instance and execute a synchronized **Monotonic Two-Pointer Sweep**: edges are incrementally activated into the DSU exactly once. Because the threshold limits are monotonically non-decreasing, an edge activated for query $i$ remains valid for all subsequent queries $j \ge i$.
- Once all edges with weight $< L_k$ are unioned into the DSU, query $k$ is answered in $\mathcal{O}(\alpha(V))$ time via `Find(u) == Find(v)`.
- The boolean results are populated into an answer buffer at each query's original position.

This transforms an intractable $\mathcal{O}(Q \cdot (V + E))$ workload into an ultra-fast $\mathcal{O}(E \log E + Q \log Q + (E + Q)\alpha(V))$ algorithm with flat cache-friendly arrays.

```
========================================================================================================================
            OFFLINE QUERY REORDERING + DSU: THE SYNCHRONIZED MONOTONIC SWEEP ARCHITECTURE
========================================================================================================================

  EDGE LIST E (Sorted by Weight)                      QUERY LIST Q (Sorted by Threshold Limit)
  ┌─────────────────────────────────────────┐         ┌─────────────────────────────────────────┐
  │ [u1, v1, w=2]                           │         │ Query 0: (u=1, v=4, Limit=3) [OrigIdx=2]│
  │ [u2, v2, w=5]                           │         │ Query 1: (u=2, v=3, Limit=7) [OrigIdx=0]│
  │ [u3, v3, w=8]                           │         │ Query 2: (u=0, v=4, Limit=9) [OrigIdx=1]│
  └───────────────────┬─────────────────────┘         └────────────────────┬────────────────────┘
                      │                                                    │
                      ▼                                                    ▼
    ┌─────────────────────────────────────────────────────────────────────────────┐
    │                       SYNCHRONIZED TWO-POINTER SWEEP                        │
    │                                                                             │
    │   Edge Pointer:  eIdx ──► Advance while Edge[eIdx].Weight < Query.Limit     │
    │                                                                             │
    │                              │ Edge Activation                              │
    │                              ▼                                              │
    │               ┌──────────────────────────────┐                              │
    │               │  DISJOINT SET UNION (DSU)    │                              │
    │               │  • UnionBySize(u, v)         │                              │
    │               │  • Path Compression          │                              │
    │               │  • Amortized O(α(V)) cost    │                              │
    │               └──────────────┬───────────────┘                              │
    │                              │                                              │
    │   Query Evaluation:          ▼                                              │
    │   Is Connected?   dsu.Find(Query.U) == dsu.Find(Query.V)                    │
    └──────────────────────────────┬──────────────────────────────────────────────┘
                                   │
                                   ▼
             Write Answer to Output[Query.OriginalIndex]
             Zero backtracking! Each edge is unioned at most once!
========================================================================================================================
```

---

### 🎙️ The 20–30 Second Interview Spoken Drill Protocol

> *"When answering batch path queries with monotonic threshold constraints—such as verifying connectivity using only edges below weight $W$—an online approach costs $\mathcal{O}(Q(V+E))$ time. I transform the workload offline: I sort both the edge list and the query batch in ascending order of threshold limits, preserving original query indices. I then execute a synchronized two-pointer sweep over a Disjoint Set Union container equipped with path compression and union-by-rank. As the query threshold advances, edges are activated monotonically into the DSU without backtracking. Each edge is inserted at most once, and each query is answered in $\mathcal{O}(\alpha(V))$ time, reducing total time complexity to $\mathcal{O}(E \log E + Q \log Q)$ with flat array cache locality."*

---

### 📐 5W1H Taxonomy: DSU + Offline Query Reordering

1. **WHO:**
   - *The Senior/Staff Candidate:* Identifying that query operations lack inter-query state dependencies; recognizing that reordering answers preserves correctness; implementing zero-allocation struct-based sorting with index tracking; choosing union-by-size over union-by-rank to track connected component sizes.
   - *The Interviewer:* Asking why edges cannot be removed from DSU if queries have arbitrary limits; testing candidate's ability to handle edge limits that are $\le$ vs. strictly $<$; probing how the candidate maps reordered results back to caller order.
   - *The CLR Runtime & Hardware:* DSU operates over flat integer arrays (`int[] _parent`, `int[] _size`). Flat arrays maximize L1/L2 cache prefetching, eliminate managed object headers, and avoid pointer-chasing stalls seen in linked trees.

2. **WHAT:**
   - *Abstract Data Type Contracts:*
     - `DisjointSetUnion`: `Find(i)` with path compression; `Union(i, j)` with size balancing; `IsConnected(i, j)`; `GetComponentSize(i)`. All operations run in amortized $\mathcal{O}(\alpha(V))$ time.
     - `OfflineConnectivityEngine`: Takes vertices count $V$, edge array $E$, and query tuples $(u, v, \text{limit})$; returns `bool[] answers` matching initial query order.
   - *Core Invariants:*
     - **Monotonicity Invariant:** For query $q_k$, every edge $e$ currently in the DSU satisfies $w(e) < \text{limit}(q_k)$.
     - **Accumulation Invariant:** For any two consecutive sorted queries $q_k$ and $q_{k+1}$, $\text{limit}(q_k) \le \text{limit}(q_{k+1}) \implies \text{Edges}(q_k) \subseteq \text{Edges}(q_{k+1})$. No edge ever needs to be disconnected.
     - **Index Conservation Invariant:** $\forall i \in [0, Q-1]$, $\text{Result}[i] \equiv \text{Connectivity}(q_i.\text{U}, q_i.\text{V} \mid w < q_i.\text{Limit})$.

3. **WHEN:**
   - **When to Use:**
     - The entire batch of queries is available up-front (offline setting).
     - Edge constraints are monotonic (e.g., edge weight $< W$, edge capacity $\ge C$, or timestamp $\le T$).
     - The graph is static or edge-addition-only (monotonic filtration).
   - **When to Avoid:**
     - The problem is online streaming: queries must be answered immediately before subsequent queries or graph mutations arrive.
     - The workload includes edge deletions: standard DSU does not support deletion. (Requires DSU with Rollback via persistent stacks or Link-Cut Trees).
     - Queries ask for shortest path distance, not merely connectivity: DSU tracks equivalence classes, not path lengths.

4. **WHERE:**
   - **Physical Memory Layout:**
     - Exactly two contiguous memory buffers: `int[] parent` (initialized to $parent[i] = i$) and `int[] size` (initialized to $size[i] = 1$). Total memory is $2 \times 4 \times V = 8V$ bytes!
   - **Production Enterprise Systems:**
     - Network topology survivability simulations: testing telecommunication backbone connectivity as links degrade under increasing latency thresholds.
     - GIS and Road Network Routing: answering high-clearance vehicle routing queries (filtering tunnels by height clearance $< H$).
     - Cluster analysis in data science: Single-Linkage Hierarchical Clustering (building dendrograms via Kruskal-like sweep).

5. **WHY:**
   - Online BFS/Dijkstra per query requires $\mathcal{O}(Q(V+E))$ time, which for $V, E, Q \le 10^5$ is $\approx 10^{10}$ operations (TLETle - Time Limit Exceeded).
   - Offline sweep + DSU drops complexity to $\approx (10^5 \log 10^5 + 10^5 \alpha(10^5)) \approx 3 \times 10^6$ operations, running in under 25 milliseconds!

6. **HOW:**
   - Standard 4-Step Engineering Paradigm:
     1. Package queries into a value-type struct: `QueryItem(int Index, int U, int V, int Limit)`.
     2. Sort edge array by weight: `Array.Sort(edges, (a, b) => a.Weight.CompareTo(b.Weight))`.
     3. Sort query array by limit: `Array.Sort(queries, (a, b) => a.Limit.CompareTo(b.Limit))`.
     4. Iterate through queries with a monotonic edge index pointer `eIdx`, unioning all valid edges into DSU before querying `dsu.IsConnected(q.U, q.V)`.

---

### Disjoint Set Union: Path Compression & Union-by-Size Invariants

To achieve $\mathcal{O}(\alpha(N))$ amortized complexity, DSU requires two complementary optimizations:

#### 1. Two-Pass Path Compression (during `Find`)
```csharp
public int Find(int i)
{
    int root = i;
    while (root != _parent[root])
    {
        root = _parent[root];
    }

    // Path compression: flatten the path directly to the root
    int curr = i;
    while (curr != root)
    {
        int next = _parent[curr];
        _parent[curr] = root;
        curr = next;
    }

    return root;
}
```
*Microarchitectural Advantage:* Using iterative two-pass path compression avoids deep recursive call stack frames, preventing stack overflow on adversarial linear tree topologies while providing 100% path flattening.

#### 2. Union by Size
When combining two distinct tree components rooted at $r_1$ and $r_2$:
- If $\text{size}[r_1] < \text{size}[r_2]$, attach $r_1$ under $r_2$, incrementing $\text{size}[r_2] \mathrel{+}= \text{size}[r_1]$.
- Otherwise, attach $r_2$ under $r_1$, incrementing $\text{size}[r_1] \mathrel{+}= \text{size}[r_2]$.

*Proof of Tree Height Bound:* Union-by-size guarantees that a tree of size $S$ has height at most $\lfloor \log_2 S \rfloor$. An element's depth increases by 1 only when its component is merged into a component of equal or greater size, which at most doubles the component size. Doubling can occur at most $\lfloor \log_2 V \rfloor$ times. Combined with path compression, the amortized cost collapses to the Inverse Ackermann function $\alpha(V) \le 4$ for all physical universe inputs ($V < 10^{80}$).

---

### ⚙️ Core Operations & Internal Logic Deep-Dive

#### 1. Synchronized Monotonic Two-Pointer Edge Sweep
- **Dimension 1 (Contract & Complexity):** Sequentially activates edges into the DSU in non-decreasing weight order to satisfy query limits. Time Complexity: $\mathcal{O}(E \alpha(V) + Q \alpha(V))$ over the entire sweep; Auxiliary Space: $\mathcal{O}(V + Q)$.
- **Dimension 2 (Step-by-Step Algorithmic Logic):**
  1. Initialize `edgeIdx = 0`.
  2. For each query $q$ in the sorted query array:
     - While `edgeIdx < E` and `edges[edgeIdx].Weight < q.Limit`:
       - `dsu.Union(edges[edgeIdx].U, edges[edgeIdx].V)`.
       - Increment `edgeIdx++`.
     - Evaluate: `result[q.OriginalIndex] = dsu.IsConnected(q.U, q.V)`.
- **Dimension 3 (Visual State Transition):**
  ```
  Edges:   E0:(1,2, w=2), E1:(2,3, w=4), E2:(3,4, w=7), E3:(1,4, w=10)
  Queries: Q0:(1,3, Lim=5, Orig=0), Q1:(1,4, Lim=8, Orig=1)

  --- Step 1: Processing Q0 (Limit=5) ---
  Check E0 (w=2 < 5): DSU.Union(1, 2) -> Component {1, 2}
  Check E1 (w=4 < 5): DSU.Union(2, 3) -> Component {1, 2, 3}
  Check E2 (w=7 >= 5): STOP edge loop. (edgeIdx = 2)
  Query Evaluation: dsu.IsConnected(1, 3)? -> YES (Same component {1, 2, 3})
  Result[0] = true.

  --- Step 2: Processing Q1 (Limit=8) ---
  Resume edgeIdx at 2 (Zero redundant work!):
  Check E2 (w=7 < 8): DSU.Union(3, 4) -> Component {1, 2, 3, 4}
  Check E3 (w=10 >= 8): STOP edge loop. (edgeIdx = 3)
  Query Evaluation: dsu.IsConnected(1, 4)? -> YES (Same component {1, 2, 3, 4})
  Result[1] = true.
  ```
- **Dimension 4 (Invariant Preservation Proof):**
  *Completeness & Soundness:*
  - *Soundness:* Any edge present in DSU when answering query $q$ has $w < q.\text{Limit}$ because the inner while loop only admits edges with $w < q.\text{Limit}$ and edge weights are sorted monotonically.
  - *Completeness:* Any edge in the graph with $w < q.\text{Limit}$ has already been processed because the query array is sorted in ascending order of limits and the edge index sweeps until $w \ge q.\text{Limit}$. Thus, all and only valid edges are present in the DSU.
- **Dimension 5 (Edge Case Matrix):**
  - Query limit smaller than all edges: `edgeIdx` remains 0; queries evaluate disconnected unless $u == v$.
  - Query limit larger than all edges: All edges unioned; graph fully represented.
  - Identical query limits: Query answers evaluated against identical DSU states.
  - Duplicate edge weights: Correctly absorbed in order.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following complete C# (.NET 8+) implementation delivers two production-level containers:
1. `DisjointSetUnion`: Optimized DSU with iterative two-pass path compression, union-by-size, and component tracking.
2. `OfflineConnectivityEngine`: Dual monotonic sweep engine processing threshold connectivity queries with struct-based zero-allocation indexing.
3. Self-validating test harness in `Program.Main()` verifying all operations, edge cases, disconnected components, and index reordering invariants.

```csharp
using System;
using System.Diagnostics;

namespace CrossPatternMastery.Week49
{
    // =========================================================================
    // 1. GRAPH PRIMITIVES (VALUE-TYPE DATA STRUCTURES)
    // =========================================================================

    /// <summary>
    /// Represents an undirected weighted graph edge.
    /// Implemented as a readonly struct to guarantee zero heap allocation overhead during sorting.
    /// </summary>
    public readonly record struct Edge(int U, int V, int Weight) : IComparable<Edge>
    {
        public int CompareTo(Edge other)
        {
            return Weight.CompareTo(other.Weight);
        }
    }

    /// <summary>
    /// Represents an offline connectivity query decorated with its original caller index.
    /// </summary>
    public readonly record struct OfflineQuery(int OriginalIndex, int U, int V, int Limit) : IComparable<OfflineQuery>
    {
        public int CompareTo(OfflineQuery other)
        {
            return Limit.CompareTo(other.Limit);
        }
    }

    // =========================================================================
    // 2. DISJOINT SET UNION (DSU) PRODUCTION CONTAINER
    // =========================================================================

    /// <summary>
    /// Production-Level Disjoint Set Union (DSU / Union-Find) container.
    /// Implements iterative two-pass path compression and union-by-size.
    /// Guarantees amortized O(alpha(N)) operations with flat-array cache locality.
    /// </summary>
    public sealed class DisjointSetUnion
    {
        private readonly int[] _parent;
        private readonly int[] _size;
        private int _componentCount;

        public int NodeCount => _parent.Length;
        public int ComponentCount => _componentCount;

        public DisjointSetUnion(int nodeCount)
        {
            if (nodeCount <= 0) throw new ArgumentOutOfRangeException(nameof(nodeCount), "Node count must be positive.");

            _parent = new int[nodeCount];
            _size = new int[nodeCount];
            _componentCount = nodeCount;

            for (int i = 0; i < nodeCount; i++)
            {
                _parent[i] = i;
                _size[i] = 1;
            }
        }

        /// <summary>
        /// Finds the canonical representative of the component containing node i.
        /// Uses iterative two-pass path compression to prevent stack overflow on deep paths.
        /// </summary>
        public int Find(int i)
        {
            if ((uint)i >= (uint)_parent.Length) throw new ArgumentOutOfRangeException(nameof(i));

            // Pass 1: Find component root
            int root = i;
            while (root != _parent[root])
            {
                root = _parent[root];
            }

            // Pass 2: Compress path directly to root
            int curr = i;
            while (curr != root)
            {
                int next = _parent[curr];
                _parent[curr] = root;
                curr = next;
            }

            return root;
        }

        /// <summary>
        /// Unites the sets containing elements u and v using Union-by-Size.
        /// Returns true if u and v were previously in different components; otherwise false.
        /// </summary>
        public bool Union(int u, int v)
        {
            int rootU = Find(u);
            int rootV = Find(v);

            if (rootU == rootV) return false;

            // Union-by-Size: attach smaller tree under larger tree
            if (_size[rootU] < _size[rootV])
            {
                _parent[rootU] = rootV;
                _size[rootV] += _size[rootU];
            }
            else
            {
                _parent[rootV] = rootU;
                _size[rootU] += _size[rootV];
            }

            _componentCount--;
            return true;
        }

        /// <summary>
        /// Determines whether nodes u and v belong to the same connected component.
        /// </summary>
        public bool IsConnected(int u, int v)
        {
            return Find(u) == Find(v);
        }

        /// <summary>
        /// Returns the number of nodes in the component containing node u.
        /// </summary>
        public int GetComponentSize(int u)
        {
            return _size[Find(u)];
        }
    }

    // =========================================================================
    // 3. OFFLINE CONNECTIVITY ENGINE (SYNCHRONIZED MONOTONIC SWEEP)
    // =========================================================================

    /// <summary>
    /// High-performance engine that evaluates batch threshold connectivity queries
    /// in O(E log E + Q log Q + (E + Q) * alpha(V)) time and O(V + Q) auxiliary space.
    /// </summary>
    public static class OfflineConnectivityEngine
    {
        /// <summary>
        /// Evaluates edge-length limited connectivity queries over an undirected weighted graph.
        /// Each query asks: "Does there exist a path between U and V with all edge weights strictly less than Limit?"
        /// </summary>
        /// <param name="nodeCount">Total vertices in graph (0 to nodeCount - 1).</param>
        /// <param name="edgeList">Array of undirected weighted edges.</param>
        /// <param name="rawQueries">2D query array where each element is [u, v, limit].</param>
        /// <returns>Boolean array where answers[i] corresponds to rawQueries[i].</returns>
        public static bool[] DistanceLimitedPathsExist(int nodeCount, ReadOnlySpan<Edge> edgeList, int[][] rawQueries)
        {
            if (nodeCount <= 0) throw new ArgumentOutOfRangeException(nameof(nodeCount));
            ArgumentNullException.ThrowIfNull(rawQueries);

            int qCount = rawQueries.Length;
            if (qCount == 0) return Array.Empty<bool>();

            // 1. Copy and sort edges in ascending order of edge weight
            Edge[] edges = edgeList.ToArray();
            Array.Sort(edges);

            // 2. Package queries into indexed struct array and sort by limit
            OfflineQuery[] queries = new OfflineQuery[qCount];
            for (int i = 0; i < qCount; i++)
            {
                queries[i] = new OfflineQuery(i, rawQueries[i][0], rawQueries[i][1], rawQueries[i][2]);
            }
            Array.Sort(queries);

            // 3. Initialize DSU and output answer buffer
            var dsu = new DisjointSetUnion(nodeCount);
            bool[] results = new bool[qCount];

            int edgeIdx = 0;
            int totalEdges = edges.Length;

            // 4. Execute Synchronized Monotonic Two-Pointer Sweep
            for (int i = 0; i < qCount; i++)
            {
                ref readonly var query = ref queries[i];

                // Incrementally activate all edges whose weight is strictly less than query limit
                while (edgeIdx < totalEdges && edges[edgeIdx].Weight < query.Limit)
                {
                    dsu.Union(edges[edgeIdx].U, edges[edgeIdx].V);
                    edgeIdx++;
                }

                // Check connectivity in O(alpha(V)) time and record at original query index
                results[query.OriginalIndex] = dsu.IsConnected(query.U, query.V);
            }

            return results;
        }

        /// <summary>
        /// Computes the number of "Good Paths" in a graph where node values bound valid paths [LeetCode 2421].
        /// Demonstrates vertex-centric offline sorting + DSU component aggregation.
        /// </summary>
        public static int NumberOfGoodPaths(int[] vals, int[][] edges)
        {
            ArgumentNullException.ThrowIfNull(vals);
            ArgumentNullException.ThrowIfNull(edges);

            int n = vals.Length;
            if (n <= 1) return n;

            // Adjacency representation
            var adj = new System.Collections.Generic.List<int>[n];
            for (int i = 0; i < n; i++) adj[i] = new System.Collections.Generic.List<int>();

            foreach (var edge in edges)
            {
                adj[edge[0]].Add(edge[1]);
                adj[edge[1]].Add(edge[0]);
            }

            // Group nodes by value in ascending order
            var valToNodes = new System.Collections.Generic.SortedDictionary<int, System.Collections.Generic.List<int>>();
            for (int i = 0; i < n; i++)
            {
                if (!valToNodes.TryGetValue(vals[i], out var list))
                {
                    list = new System.Collections.Generic.List<int>();
                    valToNodes[vals[i]] = list;
                }
                list.Add(i);
            }

            var dsu = new DisjointSetUnion(n);
            int goodPaths = n; // Every single node is trivially a good path of length 0

            // Sweep through values in increasing order
            foreach (var kvp in valToNodes)
            {
                int val = kvp.Key;
                var nodes = kvp.Value;

                // Union each node with its neighbors that have value <= current val
                foreach (int u in nodes)
                {
                    foreach (int v in adj[u])
                    {
                        if (vals[v] <= val)
                        {
                            dsu.Union(u, v);
                        }
                    }
                }

                // Count how many nodes with value == val reside in each component root
                var componentCount = new System.Collections.Generic.Dictionary<int, int>();
                foreach (int u in nodes)
                {
                    int root = dsu.Find(u);
                    componentCount[root] = componentCount.GetValueOrDefault(root, 0) + 1;
                }

                // For each component with k nodes of this value, add C(k, 2) = k * (k - 1) / 2
                foreach (int count in componentCount.Values)
                {
                    goodPaths += count * (count - 1) / 2;
                }
            }

            return goodPaths;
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
            Console.WriteLine(" WEEK 49 DAY 340: DSU + OFFLINE QUERY REORDERING TEST HARNESS     ");
            Console.WriteLine("==================================================================");

            Test1_BasicDsuOperations();
            Test2_OfflineThresholdReachability();
            Test3_StrictThresholdExclusion();
            Test4_UnorderedQueryIndexPreservation();
            Test5_CompletelyDisconnectedIslands();
            Test6_LargeConnectedComponentMonotonicSweep();
            Test7_NumberOfGoodPathsCanonical();

            Console.WriteLine("\n[SUCCESS] All 7 DSU & Offline Reordering Test Suites Passed 100%!");
        }

        private static void Test1_BasicDsuOperations()
        {
            Console.Write("Test 1: DisjointSetUnion Path Compression & UnionBySize... ");

            var dsu = new DisjointSetUnion(6);
            Debug.Assert(dsu.ComponentCount == 6);
            Debug.Assert(!dsu.IsConnected(0, 1));

            Debug.Assert(dsu.Union(0, 1));
            Debug.Assert(dsu.Union(1, 2));
            Debug.Assert(!dsu.Union(0, 2), "Redundant union must return false");

            Debug.Assert(dsu.IsConnected(0, 2));
            Debug.Assert(dsu.GetComponentSize(0) == 3);
            Debug.Assert(dsu.ComponentCount == 4);

            Console.WriteLine("PASSED");
        }

        private static void Test2_OfflineThresholdReachability()
        {
            Console.Write("Test 2: Offline Threshold Reachability Sweep... ");

            // Graph: 0 -(2)- 1 -(4)- 2 -(8)- 3
            var edges = new Edge[]
            {
                new Edge(0, 1, 2),
                new Edge(1, 2, 4),
                new Edge(2, 3, 8)
            };

            // Queries:
            // Q0: 0 to 2, limit 5 -> Edges (2, 4) available -> Path exists (True)
            // Q1: 0 to 3, limit 5 -> Edge (8) unavailable -> No path (False)
            // Q2: 0 to 3, limit 10 -> All edges available -> Path exists (True)
            int[][] queries = new int[][]
            {
                new int[] { 0, 2, 5 },
                new int[] { 0, 3, 5 },
                new int[] { 0, 3, 10 }
            };

            bool[] ans = OfflineConnectivityEngine.DistanceLimitedPathsExist(4, edges, queries);

            Debug.Assert(ans.Length == 3);
            Debug.Assert(ans[0] == true);
            Debug.Assert(ans[1] == false);
            Debug.Assert(ans[2] == true);

            Console.WriteLine("PASSED");
        }

        private static void Test3_StrictThresholdExclusion()
        {
            Console.Write("Test 3: Strict Weight < Limit Boundary Verification... ");

            // Single edge of weight 5
            var edges = new Edge[] { new Edge(0, 1, 5) };

            // Query with limit 5 (strictly less required) -> must return false!
            // Query with limit 6 -> must return true!
            int[][] queries = new int[][]
            {
                new int[] { 0, 1, 5 },
                new int[] { 0, 1, 6 }
            };

            bool[] ans = OfflineConnectivityEngine.DistanceLimitedPathsExist(2, edges, queries);

            Debug.Assert(ans[0] == false, "Edge with weight equal to limit must be excluded.");
            Debug.Assert(ans[1] == true, "Edge with weight strictly less than limit must be included.");

            Console.WriteLine("PASSED");
        }

        private static void Test4_UnorderedQueryIndexPreservation()
        {
            Console.Write("Test 4: Original Query Index Preservation Under Reordering... ");

            var edges = new Edge[]
            {
                new Edge(0, 1, 10),
                new Edge(1, 2, 20),
                new Edge(2, 3, 30)
            };

            // Queries intentionally arranged in non-monotonic order of limits
            int[][] queries = new int[][]
            {
                new int[] { 0, 3, 100 }, // Q0: limit 100 -> True
                new int[] { 0, 3, 5 },   // Q1: limit 5   -> False
                new int[] { 0, 2, 25 },  // Q2: limit 25  -> True
                new int[] { 1, 3, 25 }   // Q3: limit 25  -> False (needs edge 2-3 weight 30)
            };

            bool[] ans = OfflineConnectivityEngine.DistanceLimitedPathsExist(4, edges, queries);

            Debug.Assert(ans[0] == true, "Q0 should be True");
            Debug.Assert(ans[1] == false, "Q1 should be False");
            Debug.Assert(ans[2] == true, "Q2 should be True");
            Debug.Assert(ans[3] == false, "Q3 should be False");

            Console.WriteLine("PASSED");
        }

        private static void Test5_CompletelyDisconnectedIslands()
        {
            Console.Write("Test 5: Completely Disconnected Graph Islands... ");

            // Graph with two disconnected components: {0, 1} and {2, 3}
            var edges = new Edge[]
            {
                new Edge(0, 1, 1),
                new Edge(2, 3, 1)
            };

            int[][] queries = new int[][]
            {
                new int[] { 0, 3, 1000 }, // Cross-island query -> False
                new int[] { 0, 1, 1000 }, // Intra-island query -> True
                new int[] { 2, 3, 1000 }  // Intra-island query -> True
            };

            bool[] ans = OfflineConnectivityEngine.DistanceLimitedPathsExist(4, edges, queries);

            Debug.Assert(ans[0] == false);
            Debug.Assert(ans[1] == true);
            Debug.Assert(ans[2] == true);

            Console.WriteLine("PASSED");
        }

        private static void Test6_LargeConnectedComponentMonotonicSweep()
        {
            Console.Write("Test 6: Dense Grid Monotonic Sweep Stress Test... ");

            const int n = 50;
            var edgeList = new System.Collections.Generic.List<Edge>();

            // Linear chain: 0-1, 1-2, ..., 48-49 with weight = index
            for (int i = 0; i < n - 1; i++)
            {
                edgeList.Add(new Edge(i, i + 1, i + 1));
            }

            var queries = new int[][]
            {
                new int[] { 0, 49, 50 }, // All edges included (weights 1 to 49 < 50) -> True
                new int[] { 0, 49, 49 }, // Edge (48, 49) excluded (weight 49 not < 49) -> False
                new int[] { 10, 20, 21 } // Path 10..20 requires max edge 20 < 21 -> True
            };

            bool[] ans = OfflineConnectivityEngine.DistanceLimitedPathsExist(n, edgeList.ToArray(), queries);

            Debug.Assert(ans[0] == true);
            Debug.Assert(ans[1] == false);
            Debug.Assert(ans[2] == true);

            Console.WriteLine("PASSED");
        }

        private static void Test7_NumberOfGoodPathsCanonical()
        {
            Console.Write("Test 7: LeetCode 2421 Number of Good Paths Verification... ");

            // Canonical Example:
            // vals = [1, 3, 2, 1, 3]
            // edges = [[0,1],[0,2],[2,3],[2,4]]
            // Good paths: 5 trivial single nodes + path (0, 3) with val 1 + path (1, 4) with val 3 = 6
            int[] vals = { 1, 3, 2, 1, 3 };
            int[][] edges = new int[][]
            {
                new int[] { 0, 1 },
                new int[] { 0, 2 },
                new int[] { 2, 3 },
                new int[] { 2, 4 }
            };

            int goodPaths = OfflineConnectivityEngine.NumberOfGoodPaths(vals, edges);
            Debug.Assert(goodPaths == 6, $"Expected 6 good paths, got {goodPaths}");

            Console.WriteLine("PASSED");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Online vs. Offline Dynamic Connectivity Comparison Matrix

| Algorithmic Paradigm | Data Structure Employed | Update Complexity | Query Complexity | Overall Batch Time ($E$ edges, $Q$ queries) | Space Footprint |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Naive Online Search** | Adjacency List + BFS/DFS | $\mathcal{O}(1)$ | $\mathcal{O}(V + E)$ | $\mathcal{O}(Q \cdot (V + E))$ | $\mathcal{O}(V + E)$ |
| **Fully Dynamic Online** | Link-Cut Tree (Sleator-Tarjan) | $\mathcal{O}(\log V)$ | $\mathcal{O}(\log V)$ | $\mathcal{O}((E + Q) \log V)$ | Heavy pointer overhead ($6\times$ pointers) |
| **Fully Dynamic (HDT)** | Spanning Forest Hierarchy | $\mathcal{O}(\log^2 V)$ | $\mathcal{O}\left(\frac{\log V}{\log \log V}\right)$ | $\mathcal{O}(E \log^2 V + Q \frac{\log V}{\log \log V})$ | Complex multi-level graph hierarchy |
| **DSU with Rollback** | Persistent / Stack-based DSU | $\mathcal{O}(\log V)$ | $\mathcal{O}(\log V)$ | $\mathcal{O}((E + Q) \log V)$ | $\mathcal{O}(E + V)$ mutation stack |
| **Offline Sorted Sweep (Ours)** | **Flat-Array DSU + Dual Pointer** | **Amortized $\mathcal{O}(\alpha(V))$** | **Amortized $\mathcal{O}(\alpha(V))$** | $\mathcal{O}(E \log E + Q \log Q + (E + Q)\alpha(V))$ | **Minimal:** Flat arrays ($8V$ bytes) |

---

### The Inverse Ackermann Function $\alpha(N)$: Formal Asymptotics

The Inverse Ackermann function $\alpha(N)$ is defined as the functional inverse of the diagonal Ackermann function $A(k) = A(k, k)$:
$$\alpha(N) = \min \{ k \in \mathbb{N} \mid A(k, k) \ge N \}$$
where the Ackermann hierarchy is defined by:
- $A(0, n) = n + 1$
- $A(k + 1, 0) = A(k, 1)$
- $A(k + 1, n + 1) = A(k, A(k + 1, n))$

The first few diagonal values grow at hyper-astronomical rates:
- $A(0, 0) = 1$
- $A(1, 1) = 3$
- $A(2, 2) = 7$
- $A(3, 3) = 61$
- $A(4, 4) = 2^{2^{2^{65536}}} - 3 \gg 10^{80}$ (vastly exceeding the number of atoms in the observable universe!)

Thus, for all practical computing constraints ($N \le 10^{18}$), $\alpha(N) \le 4$. In asymptotic systems analysis, $\alpha(N)$ is treated as an effective constant ($\le 4$), making DSU operations asymptotically indistinguishable from $\mathcal{O}(1)$.

---

### Mechanical Sympathy: Memory Hierarchy & Cache Locality

Why does the flat-array DSU outperform tree-based dynamic connectivity data structures by $20\times$ to $50\times$ in wall-clock time?
1. **Contiguous Buffer Allocation:** The two arrays `_parent` and `_size` are allocated as sequential, contiguous blocks of 32-bit integers.
2. **L1/L2 Hardware Prefetching:** When scanning consecutive edges and updating parents, the CPU's Spatial Prefetcher loads adjacent cache lines (64 bytes = 16 integers) before they are requested by execution units.
3. **Branch Elimination via Iterative Path Compression:** The two-pass path compression algorithm replaces deep function call frames with a tight, unrolled loop that modern hardware branch predictors easily speculates.
4. **Zero Garbage Collection (GC) Pressure:** Value-type structs `Edge` and `OfflineQuery` together with static arrays generate zero Gen-0/Gen-1 heap garbage during query processing.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: [LeetCode 1697] Checking Existence of Edge Length Limited Paths

#### Problem Statement
An undirected graph of $n$ nodes is given, numbered from $0$ to $n - 1$. You are given a 2D integer array `edgeList`, where $\text{edgeList}[i] = [u_i, v_i, \text{dis}_i]$. You are also given a 2D integer array `queries`, where $\text{queries}[j] = [p_j, q_j, \text{limit}_j]$.

Return a boolean array `answer`, where `answer[j]` is `true` if there exists a path between $p_j$ and $q_j$ such that every edge on the path has a distance strictly less than $\text{limit}_j$, and `false` otherwise.

#### Algorithmic Resolution
1. Package each query as an `OfflineQuery(originalIndex, p, q, limit)`.
2. Sort `edgeList` ascending by edge distance.
3. Sort `queries` ascending by limit.
4. Initialize `DisjointSetUnion(n)`.
5. Maintain an edge pointer `edgeIdx = 0`. For each query, advance `edgeIdx` while `edgeList[edgeIdx].Weight < query.Limit`, invoking `dsu.Union(u, v)`.
6. Record `result[query.OriginalIndex] = dsu.IsConnected(p, q)`.

```csharp
public class Solution
{
    public bool[] DistanceLimitedPathsExist(int n, int[][] edgeList, int[][] queries)
    {
        Edge[] edges = new Edge[edgeList.Length];
        for (int i = 0; i < edgeList.Length; i++)
        {
            edges[i] = new Edge(edgeList[i][0], edgeList[i][1], edgeList[i][2]);
        }

        return OfflineConnectivityEngine.DistanceLimitedPathsExist(n, edges.AsSpan(), queries);
    }
}
```

---

### Walkthrough 2: [LeetCode 2421] Number of Good Paths

#### Problem Statement
There is a tree of $n$ nodes numbered from $0$ to $n - 1$ having values given in array `vals`. You are given a 2D integer array `edges`. A "good path" is a simple path starting at node $a$ and ending at node $b$ such that:
1. The starting and ending nodes have the same value: $\text{vals}[a] == \text{vals}[b]$.
2. All nodes on the path between $a$ and $b$ have values less than or equal to the starting node's value: $\forall x \in \text{path}, \text{vals}[x] \le \text{vals}[a]$.

Return the number of distinct good paths.

#### Algorithmic Resolution
- Instead of edge weights, the threshold is the **vertex value**!
- Sort vertices in ascending order of their value.
- When considering vertices with value $V$, union each vertex with its adjacent neighbors whose values are $\le V$.
- Within each resulting connected component, count how many vertices share value $V$.
- If a component contains $k$ vertices of value $V$, the number of valid good paths between pairs of these vertices is $\binom{k}{2} = \frac{k(k - 1)}{2}$.
- Single-node paths trivially contribute $n$ paths.
- Total time complexity: $\mathcal{O}(N \log N + N \alpha(N))$.

```csharp
public class SolutionGoodPaths
{
    public int NumberOfGoodPaths(int[] vals, int[][] edges)
    {
        return OfflineConnectivityEngine.NumberOfGoodPaths(vals, edges);
    }
}
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Minimum Spanning Forest Bottleneck Path Queries
- **Challenge:** Given an undirected weighted graph and a set of queries $(u, v)$, find the *minimum bottleneck edge weight* (the minimax edge along any path connecting $u$ and $v$).
- **Pattern Trigger:** Sort queries offline or construct a Kruskal Minimum Spanning Tree / Tree-Path Binary Lifting (LCA). With offline queries, sort edges and queries, and identify the exact threshold when $u$ and $v$ first become connected.
- **Complexity Goal:** $\mathcal{O}(E \log E + Q \log Q + (E + Q)\alpha(V))$.

### Problem 2: Dynamic Edge Activation with Time-Window Snapshots
- **Challenge:** In a network where edges appear at time $T_{\text{start}}$ and remain active forever, process queries asking: *"What was the size of the component containing node $u$ at timestamp $T$?"*
- **Pattern Trigger:** Monotonic offline sweep sorting edges by appearance time and queries by timestamp. Component size is read in $\mathcal{O}(1)$ via `dsu.GetComponentSize(u)`.
- **Complexity Goal:** $\mathcal{O}(E \log E + Q \log Q + (E + Q)\alpha(V))$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Real-World Enterprise Systems Primitives

1. **BGP Routing Convergence & Routing Table Synthesis:**
   - In Border Gateway Protocol (BGP) simulations, autonomous systems evaluate route reachability under varying Autonomous System Path (AS-Path) length constraints. Simulating all queries offline against filtered AS-topology graphs allows network engineers to verify global convergence thresholds across millions of routes in seconds.
2. **VLSI Design Rule Checking (DRC) & Circuit Netlist Connectivity:**
   - In microchip layout design, billions of conductive polygon segments must be checked for short circuits and ground-plane connectivity at varying dielectric clearance thresholds. EDA tools (e.g., Synopsys, Cadence) sweep clearance parameters monotonically across layer netlists using DSU components.
3. **Graph Database Temporal Snapshot Queries (Neo4j, Amazon Neptune):**
   - In temporal knowledge graphs where relationships possess creation timestamps, batch historical audits (e.g., *"Did user A and user B share an interaction chain prior to timestamp T?"*) are evaluated via offline sweeps, avoiding expensive point-in-time graph traversal snapshots.

---

## 7. 🎯 Daily Checkpoint Questions

1. **Why is Offline Query Reordering invalid when queries interleave edge additions with edge deletions?**
   *Answer:* Offline sorting requires the graph state to be **monotonic**—edges added for query $k$ must remain valid for all subsequent queries $k+1, k+2, \dots$. If edges can be deleted, a monotonic sweep cannot maintain valid connectivity without rolling back or deleting edges from the DSU. Standard DSU does not support edge deletions. Handling deletions requires DSU with Rollback (via a mutation history stack) paired with a Divide-and-Conquer Segment Tree over the query timeline ($\mathcal{O}((V + E + Q) \log^2 V)$), or a dynamic Link-Cut Tree.

2. **Why does the combination of Path Compression AND Union-by-Size yield $\mathcal{O}(\alpha(N))$, whereas either optimization alone yields $\mathcal{O}(\log N)$?**
   *Answer:* Union-by-size alone guarantees tree height $\le \lfloor \log_2 N \rfloor$, ensuring $\mathcal{O}(\log N)$ worst-case per operation. Path compression alone flattens trees during lookups, but adversarial operations can still produce $\mathcal{O}(\log N)$ amortized trees. When applied together, Robert Tarjan proved that union-by-size restricts the rank/size distribution of subtrees, enabling path compression to collapse long chains across rank boundaries, asymptotically driving the amortized cost down to the Inverse Ackermann function $\alpha(N)$.

3. **In `DistanceLimitedPathsExist`, why must the query edge activation condition strictly use `Weight < Limit` rather than `Weight <= Limit`?**
   *Answer:* The problem specification mandates that all edges along the path have weights strictly less than the query limit ($w < L$). If an edge with $w = L$ were admitted into the DSU, it would create false positive connectivity for queries where the only connecting path utilizes an edge exactly equal to the threshold limit.

4. **What is the spatial and temporal cost of sorting queries in C# using a `readonly record struct OfflineQuery` compared to `class OfflineQuery`?**
   *Answer:* Using a value-type `struct` stores query instances inline in a single contiguous memory block (`OfflineQuery[]`), incurring zero object header overhead (saving $16\text{ bytes}$ per object on x64), zero GC allocations, and superior CPU cache locality during `Array.Sort`. A reference-type `class` allocates $Q$ separate heap objects, each with header and MethodTable pointers, causing pointer dereferencing and GC pressure during sorting.

5. **How does the `NumberOfGoodPaths` algorithm adapt the offline DSU technique when constraints are on vertices rather than edges?**
   *Answer:* Instead of sorting edges by weight, the algorithm sorts **vertices by their numerical value**. Vertices of value $V$ are activated, and edges connecting to already-active neighbors (having value $\le V$) are unioned into the DSU. Within each component, counting the number of nodes sharing value $V$ allows calculating the number of valid good paths using combination formula $\binom{k}{2} = \frac{k(k - 1)}{2}$.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 340 (Week 49)` |
| **Title** | Week 49 — Day 340: Multi-Structure Hybrid Architecture III: DSU + Offline Query Reordering |
| **Phase / Week** | Phase 12 Advanced Sorting And Synthesis — Week 49 Cross Pattern Problem Solving Pattern |
| **Direct Prerequisite** | [day-339-multi-structure-hybrid-architecture-ii-balanced](day-339-multi-structure-hybrid-architecture-ii-balanced.md) |
| **Primary Concrete Artifacts** | `to`, `struct`, `DisjointSetUnion`, `OfflineConnectivityEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `to`, `struct`, `DisjointSetUnion`, `OfflineConnectivityEngine`.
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
| **Baseline Comparison** | Benchmark custom `to`, `struct`, `DisjointSetUnion`, `OfflineConnectivityEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use 8-bit or 11-bit radix passes with `stackalloc int[256]` histograms, ping-pong two buffers to avoid extra copies, and parallelize run generation across CPU cores.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
