---
title: "Week 57 — Day 398: Week 57 Synthesis & Timed Flow Drill: Bipartite Matching & Project Selection"
---

# Week 57 — Day 398: Week 57 Synthesis & Timed Flow Drill: Bipartite Matching & Project Selection

---

## 🧠 1. TEACH: Concept, Invariants & Memory Architecture

### 🎙️ Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

> **Spoken Synthesis Script for Senior / Staff Technical Interviews:**
> *"Network flow and matching algorithms form an algorithmic continuum structured around how they discover and augment bottlenecks:*
> 1. ***Augmenting Paths (Edmonds-Karp $\mathcal{O}(V E^2)$):** Operates globally, searching the residual network $G_f$ using BFS to push flow along single shortest paths, strictly maintaining flow conservation at all intermediate vertices.*
> 2. ***Level Graphs & Blocking Flows (Dinic $\mathcal{O}(V^2 E)$, $\mathcal{O}(E \sqrt{V})$ on Unit Networks):** Replaces single-path BFS with a layered DAG ($G_L$), pushing multi-path blocking flows using DFS with Current-Arc pointers (`cur[u]`), reducing total phases to at most $|V| - 1$.*
> 3. ***Preflow-Push (Goldberg-Tarjan $\mathcal{O}(V^2 \sqrt{E})$ via HLPP):** Relaxes flow conservation, allowing nodes to accumulate excess fluid $e(u) > 0$. Using height gradients ($h(u) \le h(v) + 1$), it pushes fluid locally downhill without global path searches, outperforming augmenting paths on dense graphs ($E \approx V^2$).*
> 4. ***Bipartite Matching Specialization (Hopcroft-Karp $\mathcal{O}(E \sqrt{V})$):** Combines alternating multi-source BFS with maximal vertex-disjoint augmenting DFS. By König's Theorem, maximum matching equals minimum vertex cover, extractable via alternating path reachability.*
> 5. ***Project Selection (Max-Weight Closure in DAGs):** Reduces complex dependency selection with profits and penalties to an $s$-$t$ Minimum Cut problem. Setting dependency edge capacities to $\infty$ guarantees closure validity, proving that $\text{Max Profit} = \sum_{p > 0} p - c(S, T)$."*

---

### 🗺️ Algorithmic Comparative Matrix

| Algorithmic Engine | Traversal Paradigm | Intermediate Invariant | Time Complexity | Optimal Domain |
| :--- | :--- | :--- | :--- | :--- |
| **Edmonds-Karp** | Single-Path BFS | $\sum f_{\text{in}} = \sum f_{\text{out}}$ | $\mathcal{O}(V \cdot E^2)$ | Baseline flow verification, small sparse networks ($V \le 10^3$). |
| **Dinic's Algorithm** | Layered DAG + DFS | $\sum f_{\text{in}} = \sum f_{\text{out}}$ | $\mathcal{O}(V^2 \cdot E)$<br/>$\mathcal{O}(E \sqrt{V})$ (Unit) | General high-throughput network flow, Project Selection, Unit graphs. |
| **Push-Relabel (HLPP)** | Local Height Gradients | Excess $e(u) \ge 0$ | $\mathcal{O}(V^2 \sqrt{E})$ | Dense graphs ($E \approx V^2$), Computer Vision image cut segmentation. |
| **Hopcroft-Karp** | Alternating BFS/DFS | Matching $M$ | $\mathcal{O}(E \sqrt{V})$ | Maximum Cardinality Bipartite Matching ($N \le 10^5$), König's Cover. |

---

### 📦 The Project Selection Problem (Maximum Weight Closure in DAGs)

The **Project Selection Problem** (also known as the **Maximum Weight Closure Problem**) is one of the most celebrated and ubiquitous reductions from combinatorial business optimization to the **$s$-$t$ Minimum Cut Problem**.

#### 1. Formal Mathematical Formulation
Let $V = \{1, 2, \dots, n\}$ be a set of candidate projects or components:
- Each project $i \in V$ has an associated weight or financial valuation $p_i \in \mathbb{R}$:
  - If $p_i > 0$, project $i$ generates a **profit** of $p_i$.
  - If $p_i < 0$, project $i$ incurs a **cost** or penalty of $|p_i| = -p_i$.
- **Dependency Constraints (DAG):** A directed edge $u \to v$ indicates that project $u$ **depends on** project $v$. If project $u$ is undertaken, project $v$ **must also be undertaken**.
- **Closed Set (Closure):** A subset $A \subseteq V$ is called a **closure** (or closed under dependencies) if for every $u \in A$ and every dependency $u \to v$, we must have $v \in A$.
- **Objective:** Find a closed subset $A^* \subseteq V$ that maximizes total net profit:
$$\max_{A \text{ is closed}} \text{Profit}(A) = \sum_{i \in A} p_i$$

```
                   PROJECT DEPENDENCY CLOSURE EXAMPLE
                   
      [ Feature A: +$100k ] --------+
             |                      |
             | requires             | requires
             v                      v
      [ Service X: -$60k ]   [ Service Y: -$70k ]
             ^                      ^
             | requires             | requires
             |                      |
      [ Feature B: +$80k ] ---------+
      
      Options:
      - Select {A, X}: Net Profit = 100 - 60 = +$40k.
      - Select {B, X, Y}: Net Profit = 80 - 60 - 70 = -$50k (Loss!).
      - Select {A, B, X, Y}: Net Profit = 100 + 80 - 60 - 70 = +$50k (OPTIMAL!).
```

---

### ✂️ Reduction to $s$-$t$ Minimum Cut

We construct a directed flow network $G' = (V', E')$ with source $s$ and sink $t$:
1. $V' = V \cup \{s, t\}$.
2. **Positive Profit Nodes ($p_i > 0$):**
   - Connect source $s$ to node $i$ with capacity:
     $$c(s, i) = p_i$$
3. **Negative Cost Nodes ($p_j < 0$):**
   - Connect node $j$ to sink $t$ with capacity equal to its absolute cost:
     $$c(j, t) = |p_j| = -p_j$$
4. **Prerequisite Dependencies ($u \to v$):**
   - For every dependency where $u$ requires $v$, connect $u \to v$ with **infinite capacity**:
     $$c(u, v) = \infty$$

```
                   PROJECT SELECTION NETWORK REDUCTION
                   
             Positive Profits (p_i > 0)           Negative Costs (p_j < 0)
             
                  +----- cap = p1 -----> [ Proj 1 ]
                  |                         |
                  |                         | cap = INF (Dependency: 1 requires 2)
                  v                         v
     [ Source S ] ------- cap = p3 -----> [ Proj 2 ] ------ cap = |p2| ----->+
                  |                                                          |
                  +----- cap = p4 -----> [ Proj 4 ] ------ cap = |p4| -----> [ Sink T ]
                  
   =============================================================================
   PROPERTIES OF THE CUT (S, T):
   1. If u in S and u requires v, then v MUST be in S (otherwise c(u, v) = INF is cut).
   2. Cutting edge (s, i) means rejecting project i (Foregone Profit = p_i).
   3. Cutting edge (j, t) means accepting project j (Incurred Cost = |p_j|).
   4. Net Profit = (Sum of all positive profits) - c(S, T).
```

---

### 📐 Formal Mathematical Proof: Duality of Min-Cut and Max-Profit

Let $(S, T)$ be an $s$-$t$ cut in $G'$ with finite capacity ($c(S, T) < \infty$), where $s \in S$ and $t \in T$.
Let $A = S \setminus \{s\}$ be the set of project nodes on the source side of the cut.

#### Step 1: $A$ is guaranteed to be a valid Closed Set.
Assume for contradiction that $A$ is not closed. Then there exists some project $u \in A$ that depends on project $v$, but $v \notin A$.
- Since $u \in A$, $u \in S$.
- Since $v \notin A$, $v \in T$.
- The dependency edge $u \to v$ crosses from $S$ to $T$.
- By construction, $c(u, v) = \infty$.
- Therefore, the capacity of the cut must be:
  $$c(S, T) \ge c(u, v) = \infty$$
- But we assumed $(S, T)$ has finite capacity. This contradiction proves that **no finite cut can sever a dependency edge**, meaning $A = S \setminus \{s\}$ is strictly a valid closed set!

#### Step 2: Algebraic Relation Between Cut Capacity and Net Profit.
Any edge crossing from $S$ to $T$ in a finite cut must belong to one of two categories:
1. Edges from source $s$ to positive profit nodes that were **not selected** ($i \in T$ where $p_i > 0$).
2. Edges from negative cost nodes that were **selected** ($j \in S$) to the sink $t$.

Therefore, the capacity of the cut is:
$$c(S, T) = \sum_{i \in T \setminus \{t\}, p_i > 0} p_i + \sum_{j \in S \setminus \{s\}, p_j < 0} |p_j|$$

Let $C = \sum_{i \in V, p_i > 0} p_i$ be the total potential profit across all positive projects.
Notice that the unselected positive projects can be expressed as:
$$\sum_{i \in T \setminus \{t\}, p_i > 0} p_i = C - \sum_{i \in S \setminus \{s\}, p_i > 0} p_i$$

Substitute this identity into the cut capacity equation:
$$c(S, T) = \left( C - \sum_{i \in A, p_i > 0} p_i \right) + \sum_{j \in A, p_j < 0} |p_j|$$
$$c(S, T) = C - \left( \sum_{i \in A, p_i > 0} p_i - \sum_{j \in A, p_j < 0} |p_j| \right)$$

Recall that for $p_j < 0$, $-|p_j| = p_j$. Thus:
$$\sum_{i \in A, p_i > 0} p_i - \sum_{j \in A, p_j < 0} |p_j| = \sum_{u \in A} p_u = \text{Profit}(A)$$

Substituting $\text{Profit}(A)$ gives the master equation:
$$c(S, T) = C - \text{Profit}(A)$$

Rearranging for net profit:
$$\mathbf{\text{Profit}(A) = C - c(S, T)}$$

#### Conclusion:
Since $C = \sum_{p_i > 0} p_i$ is a fixed constant:
$$\max_{A \text{ is closed}} \text{Profit}(A) \equiv C - \min_{S, T} c(S, T)$$

**Minimizing the cut capacity $c(S, T)$ directly maximizes the net profit!**
By the Max-Flow Min-Cut Theorem, $\min c(S, T) = |f|_{\max}$. Therefore:
$$\mathbf{\text{Maximum\ Net\ Profit} = \sum_{p_i > 0} p_i - |f|_{\max}} \quad \blacksquare$$

The optimal set of projects to execute is exactly $A^* = S \setminus \{s\}$, which consists of all project vertices reachable from source $s$ in the final residual graph $G_f$!

---

## ⚙️ 2. IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete, production-grade implementation of the **`Week45SynthesisDrillEngine`** in C# (.NET 8+). It houses:
1. `HopcroftKarpBipartiteSolver`: Dedicated $\mathcal{O}(E \sqrt{V})$ maximum matching engine for large sparse graphs.
2. `ProjectSelectionSolver`: Production maximum weight closure engine building the $s$-$t$ Min-Cut network, solving via Dinic's algorithm, and extracting the optimal project portfolio and maximum profit.
3. A comprehensive self-validating test harness in `Program.Main()` verifying 7 rigorous test suites.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGraphAlgorithms.NetworkFlow
{
    /// <summary>
    /// Result structure for the Project Selection (Maximum Weight Closure) Problem.
    /// </summary>
    public sealed class ProjectSelectionResult
    {
        public long MaxNetProfit { get; }
        public IReadOnlyList<int> SelectedProjects { get; }
        public long TotalPositiveProfit { get; }
        public long MinCutCapacity { get; }
        public long ForegoneProfit { get; }
        public long IncurredCost { get; }

        public ProjectSelectionResult(
            long maxNetProfit,
            List<int> selectedProjects,
            long totalPositiveProfit,
            long minCutCapacity,
            long foregoneProfit,
            long incurredCost)
        {
            MaxNetProfit = maxNetProfit;
            SelectedProjects = selectedProjects;
            TotalPositiveProfit = totalPositiveProfit;
            MinCutCapacity = minCutCapacity;
            ForegoneProfit = foregoneProfit;
            IncurredCost = incurredCost;
        }

        public override string ToString() =>
            $"MaxNetProfit: {MaxNetProfit}, Selected: [{string.Join(", ", SelectedProjects)}], MinCut: {MinCutCapacity}";
    }

    /// <summary>
    /// Production-grade engine implementing Week 57 synthesis algorithms:
    ///   1. Maximum Bipartite Matching via Hopcroft-Karp O(E * sqrt(V)).
    ///   2. Maximum Weight Closure (Project Selection) via s-t Minimum Cut.
    /// </summary>
    public static class Week45SynthesisDrillEngine
    {
        #region Project Selection Solver via Dinic Min-Cut

        /// <summary>
        /// Solves the Project Selection Problem (Maximum Weight Closure in DAGs).
        /// </summary>
        /// <param name="weights">Array of valuations: positive = profit, negative = cost.</param>
        /// <param name="dependencies">List of pairs (u, v) meaning project u requires project v.</param>
        /// <returns>A <see cref="ProjectSelectionResult"/> containing optimal projects and net profit.</returns>
        public static ProjectSelectionResult SolveProjectSelection(
            long[] weights,
            IReadOnlyList<(int Dependent, int Prerequisite)> dependencies)
        {
            if (weights == null) throw new ArgumentNullException(nameof(weights));
            if (dependencies == null) throw new ArgumentNullException(nameof(dependencies));

            int n = weights.Length;
            int source = n;
            int sink = n + 1;
            int totalNodes = n + 2;

            var dinic = new DinicCore(totalNodes);
            long totalPositiveProfit = 0;
            const long infinityCapacity = 1_000_000_000_000_000L; // 10^15

            // Step 1: Connect source to positive profit nodes; negative cost nodes to sink
            for (int i = 0; i < n; i++)
            {
                long w = weights[i];
                if (w > 0)
                {
                    totalPositiveProfit += w;
                    dinic.AddEdge(source, i, w);
                }
                else if (w < 0)
                {
                    dinic.AddEdge(i, sink, -w);
                }
            }

            // Step 2: Add prerequisite dependency edges with infinite capacity
            foreach (var (u, v) in dependencies)
            {
                if (u < 0 || u >= n) throw new ArgumentOutOfRangeException(nameof(dependencies), $"Invalid project {u}");
                if (v < 0 || v >= n) throw new ArgumentOutOfRangeException(nameof(dependencies), $"Invalid project {v}");
                dinic.AddEdge(u, v, infinityCapacity);
            }

            // Step 3: Compute s-t Minimum Cut via Dinic's Algorithm
            long minCutCapacity = dinic.ComputeMaxFlow(source, sink);

            // Step 4: Extract reachable set S from source in residual network G_f
            bool[] reachable = dinic.ExtractSourcePartition(source);
            var selectedProjects = new List<int>();
            long incurredCost = 0;
            long retainedProfit = 0;

            for (int i = 0; i < n; i++)
            {
                if (reachable[i])
                {
                    selectedProjects.Add(i);
                    if (weights[i] > 0)
                        retainedProfit += weights[i];
                    else if (weights[i] < 0)
                        incurredCost += -weights[i];
                }
            }

            long foregoneProfit = totalPositiveProfit - retainedProfit;
            long maxNetProfit = totalPositiveProfit - minCutCapacity;

            // Defensive Verification: Net Profit must equal retained profit minus incurred cost
            Debug.Assert(maxNetProfit == retainedProfit - incurredCost,
                $"Profit identity mismatch: {maxNetProfit} != {retainedProfit} - {incurredCost}");
            Debug.Assert(minCutCapacity == foregoneProfit + incurredCost,
                $"MinCut identity mismatch: {minCutCapacity} != {foregoneProfit} + {incurredCost}");

            return new ProjectSelectionResult(
                maxNetProfit,
                selectedProjects,
                totalPositiveProfit,
                minCutCapacity,
                foregoneProfit,
                incurredCost);
        }

        #endregion

        #region Hopcroft-Karp Large Bipartite Matching Solver

        /// <summary>
        /// Solves Maximum Cardinality Bipartite Matching on large sparse graphs.
        /// </summary>
        public static int SolveBipartiteMatching(
            int leftCount,
            int rightCount,
            IReadOnlyList<(int Left, int Right)> edges,
            out int[] pairL,
            out int[] pairR)
        {
            var solver = new HopcroftKarpCore(leftCount, rightCount, edges.Count);
            foreach (var (u, v) in edges)
            {
                solver.AddEdge(u, v);
            }

            int matchingSize = solver.ComputeMatching();
            pairL = solver.GetPairL();
            pairR = solver.GetPairR();
            return matchingSize;
        }

        #endregion

        #region Internal Algorithmic Cores

        private sealed class DinicCore
        {
            private readonly int _nodeCount;
            private int _edgeCapacity;
            private int _edgeCount;

            private int[] _head;
            private int[] _next;
            private int[] _to;
            private long[] _cap;
            private long[] _flow;

            private readonly int[] _level;
            private readonly int[] _cur;
            private readonly int[] _queue;

            public DinicCore(int nodeCount, int expectedEdges = 32)
            {
                _nodeCount = nodeCount;
                _edgeCapacity = Math.Max(32, expectedEdges * 2);
                _head = new int[_nodeCount];
                Array.Fill(_head, -1);

                _next = new int[_edgeCapacity];
                _to = new int[_edgeCapacity];
                _cap = new long[_edgeCapacity];
                _flow = new long[_edgeCapacity];

                _level = new int[_nodeCount];
                _cur = new int[_nodeCount];
                _queue = new int[_nodeCount];
            }

            public void AddEdge(int u, int v, long capacity)
            {
                EnsureCapacity(_edgeCount + 2);

                int fwd = _edgeCount++;
                _to[fwd] = v;
                _cap[fwd] = capacity;
                _flow[fwd] = 0;
                _next[fwd] = _head[u];
                _head[u] = fwd;

                int rev = _edgeCount++;
                _to[rev] = u;
                _cap[rev] = 0;
                _flow[rev] = 0;
                _next[rev] = _head[v];
                _head[v] = rev;
            }

            public long ComputeMaxFlow(int source, int sink)
            {
                long totalFlow = 0;
                while (Bfs(source, sink))
                {
                    Array.Copy(_head, _cur, _nodeCount);
                    while (true)
                    {
                        long pushed = Dfs(source, sink, long.MaxValue);
                        if (pushed == 0) break;
                        totalFlow += pushed;
                    }
                }
                return totalFlow;
            }

            public bool[] ExtractSourcePartition(int source)
            {
                var visited = new bool[_nodeCount];
                visited[source] = true;
                int head = 0, tail = 0;
                _queue[tail++] = source;

                while (head < tail)
                {
                    int u = _queue[head++];
                    for (int e = _head[u]; e != -1; e = _next[e])
                    {
                        int v = _to[e];
                        if (_cap[e] - _flow[e] > 0 && !visited[v])
                        {
                            visited[v] = true;
                            _queue[tail++] = v;
                        }
                    }
                }
                return visited;
            }

            private bool Bfs(int source, int sink)
            {
                Array.Fill(_level, -1);
                _level[source] = 0;
                int head = 0, tail = 0;
                _queue[tail++] = source;

                while (head < tail)
                {
                    int u = _queue[head++];
                    for (int e = _head[u]; e != -1; e = _next[e])
                    {
                        int v = _to[e];
                        if (_cap[e] - _flow[e] > 0 && _level[v] == -1)
                        {
                            _level[v] = _level[u] + 1;
                            _queue[tail++] = v;
                        }
                    }
                }
                return _level[sink] != -1;
            }

            private long Dfs(int u, int sink, long pushed)
            {
                if (pushed == 0 || u == sink) return pushed;
                for (int e = _cur[u]; e != -1; e = _next[e])
                {
                    _cur[u] = e;
                    int v = _to[e];
                    long res = _cap[e] - _flow[e];
                    if (_level[v] == _level[u] + 1 && res > 0)
                    {
                        long tr = Dfs(v, sink, Math.Min(pushed, res));
                        if (tr > 0)
                        {
                            _flow[e] += tr;
                            _flow[e ^ 1] -= tr;
                            return tr;
                        }
                    }
                }
                _level[u] = -1;
                return 0;
            }

            private void EnsureCapacity(int required)
            {
                if (required <= _edgeCapacity) return;
                int newCap = Math.Max(required, _edgeCapacity * 2);
                Array.Resize(ref _next, newCap);
                Array.Resize(ref _to, newCap);
                Array.Resize(ref _cap, newCap);
                Array.Resize(ref _flow, newCap);
                _edgeCapacity = newCap;
            }
        }

        private sealed class HopcroftKarpCore
        {
            private const int Infinity = int.MaxValue / 2;
            private readonly int _nl;
            private readonly int _nr;
            private int _edgeCapacity;
            private int _edgeCount;

            private int[] _head;
            private int[] _next;
            private int[] _to;

            private readonly int[] _pairL;
            private readonly int[] _pairR;
            private readonly int[] _dist;
            private readonly int[] _queue;

            public HopcroftKarpCore(int nl, int nr, int expectedEdges)
            {
                _nl = nl;
                _nr = nr;
                _edgeCapacity = Math.Max(16, expectedEdges);
                _head = new int[_nl];
                Array.Fill(_head, -1);
                _next = new int[_edgeCapacity];
                _to = new int[_edgeCapacity];

                _pairL = new int[_nl];
                _pairR = new int[_nr];
                Array.Fill(_pairL, -1);
                Array.Fill(_pairR, -1);

                _dist = new int[_nl];
                _queue = new int[_nl];
            }

            public void AddEdge(int u, int v)
            {
                if (_edgeCount >= _edgeCapacity)
                {
                    int newCap = _edgeCapacity * 2;
                    Array.Resize(ref _next, newCap);
                    Array.Resize(ref _to, newCap);
                    _edgeCapacity = newCap;
                }
                int e = _edgeCount++;
                _to[e] = v;
                _next[e] = _head[u];
                _head[u] = e;
            }

            public int ComputeMatching()
            {
                int matching = 0;
                while (Bfs(out int shortestLen))
                {
                    for (int u = 0; u < _nl; u++)
                    {
                        if (_pairL[u] == -1 && Dfs(u, shortestLen))
                            matching++;
                    }
                }
                return matching;
            }

            public int[] GetPairL() => (int[])_pairL.Clone();
            public int[] GetPairR() => (int[])_pairR.Clone();

            private bool Bfs(out int shortestLen)
            {
                int head = 0, tail = 0;
                shortestLen = Infinity;
                for (int u = 0; u < _nl; u++)
                {
                    if (_pairL[u] == -1)
                    {
                        _dist[u] = 0;
                        _queue[tail++] = u;
                    }
                    else _dist[u] = Infinity;
                }

                while (head < tail)
                {
                    int u = _queue[head++];
                    if (_dist[u] < shortestLen)
                    {
                        for (int e = _head[u]; e != -1; e = _next[e])
                        {
                            int v = _to[e];
                            int p = _pairR[v];
                            if (p == -1)
                                shortestLen = _dist[u] + 1;
                            else if (_dist[p] == Infinity)
                            {
                                _dist[p] = _dist[u] + 1;
                                _queue[tail++] = p;
                            }
                        }
                    }
                }
                return shortestLen != Infinity;
            }

            private bool Dfs(int u, int shortestLen)
            {
                for (int e = _head[u]; e != -1; e = _next[e])
                {
                    int v = _to[e];
                    int p = _pairR[v];
                    if (p == -1 || (_dist[p] == _dist[u] + 1 && Dfs(p, shortestLen)))
                    {
                        _pairL[u] = v;
                        _pairR[v] = u;
                        return true;
                    }
                }
                _dist[u] = Infinity;
                return false;
            }
        }

        #endregion
    }

    /// <summary>
    /// Self-validating test harness for Week 57 Synthesis Drill.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("=================================================================");
            Console.WriteLine("  WEEK 45 SYNTHESIS & TIMED FLOW DRILL: SELF-VALIDATING TEST     ");
            Console.WriteLine("=================================================================\n");

            Test1_CanonicalProjectSelectionMiningInfrastructure();
            Test2_ProjectSelectionThresholdDecision();
            Test3_AllPositiveProfitsNoDependencies();
            Test4_AllNegativeCostsEmptySelection();
            Test5_DeepDependencyChainWithSharedPrerequisites();
            Test6_HopcroftKarpLargeSparseBenchmark();
            Test7_MinCutOpportunityLossDualityEquivalence();

            Console.WriteLine("\n[SUCCESS] ALL WEEK 45 SYNTHESIS DRILL TESTS PASSED FLAWLESSLY.");
        }

        private static void Test1_CanonicalProjectSelectionMiningInfrastructure()
        {
            Console.Write("[Test 1] Canonical Project Selection (Mining Infrastructure)... ");
            // 4 projects:
            // Proj 0: Revenue +100, requires Service 1 (-60)
            // Proj 2: Revenue +80, requires Service 1 (-60) and Service 3 (-70)
            long[] weights = { 100, -60, 80, -70 };
            var deps = new List<(int, int)> { (0, 1), (2, 1), (2, 3) };

            var result = Week45SynthesisDrillEngine.SolveProjectSelection(weights, deps);
            Debug.Assert(result.MaxNetProfit == 50, $"Expected net profit 50, got {result.MaxNetProfit}");
            Debug.Assert(result.SelectedProjects.Count == 4, $"Expected all 4 projects selected, got {result.SelectedProjects.Count}");
            Console.WriteLine($"PASSED (MaxNetProfit = {result.MaxNetProfit}, Selected = [{string.Join(", ", result.SelectedProjects)}])");
        }

        private static void Test2_ProjectSelectionThresholdDecision()
        {
            Console.Write("[Test 2] Project Selection Threshold Decision (Prune Suboptimal Feature)... ");
            // Proj 0: +100, requires Service 1 (-60) -> Net +40
            // Proj 2: +50, requires Service 1 (-60) and Service 3 (-70) -> Adding 2 costs 70 for 50 (loss -20!)
            // Optimal portfolio must select only {0, 1} with profit +40
            long[] weights = { 100, -60, 50, -70 };
            var deps = new List<(int, int)> { (0, 1), (2, 1), (2, 3) };

            var result = Week45SynthesisDrillEngine.SolveProjectSelection(weights, deps);
            Debug.Assert(result.MaxNetProfit == 40, $"Expected net profit 40, got {result.MaxNetProfit}");
            Debug.Assert(result.SelectedProjects.Count == 2 && result.SelectedProjects.Contains(0) && result.SelectedProjects.Contains(1),
                "Expected projects {0, 1} selected.");
            Console.WriteLine($"PASSED (Pruned Feature 2, MaxNetProfit = {result.MaxNetProfit})");
        }

        private static void Test3_AllPositiveProfitsNoDependencies()
        {
            Console.Write("[Test 3] All Positive Profits Without Dependencies... ");
            long[] weights = { 10, 20, 30, 40 };
            var deps = new List<(int, int)>();

            var result = Week45SynthesisDrillEngine.SolveProjectSelection(weights, deps);
            Debug.Assert(result.MaxNetProfit == 100, $"Expected net profit 100, got {result.MaxNetProfit}");
            Debug.Assert(result.SelectedProjects.Count == 4, "All positive projects must be selected.");
            Console.WriteLine("PASSED");
        }

        private static void Test4_AllNegativeCostsEmptySelection()
        {
            Console.Write("[Test 4] All Negative Costs (Optimal Choice is Empty Portfolio)... ");
            long[] weights = { -10, -20, -30 };
            var deps = new List<(int, int)> { (0, 1), (1, 2) };

            var result = Week45SynthesisDrillEngine.SolveProjectSelection(weights, deps);
            Debug.Assert(result.MaxNetProfit == 0, $"Expected net profit 0 for empty portfolio, got {result.MaxNetProfit}");
            Debug.Assert(result.SelectedProjects.Count == 0, "No projects should be selected.");
            Console.WriteLine("PASSED");
        }

        private static void Test5_DeepDependencyChainWithSharedPrerequisites()
        {
            Console.Write("[Test 5] Deep Dependency Chain with Shared Prerequisites... ");
            // 0 (+200) -> 1 (-50) -> 2 (-50) -> 3 (-50) -> Net = +50
            // 4 (+40) -> 2 (-50) -> once 2 is paid by 0, 4 adds +40! -> Total Net = +90
            long[] weights = { 200, -50, -50, -50, 40 };
            var deps = new List<(int, int)> { (0, 1), (1, 2), (2, 3), (4, 2) };

            var result = Week45SynthesisDrillEngine.SolveProjectSelection(weights, deps);
            Debug.Assert(result.MaxNetProfit == 90, $"Expected net profit 90, got {result.MaxNetProfit}");
            Debug.Assert(result.SelectedProjects.Count == 5, "All 5 projects should be selected.");
            Console.WriteLine($"PASSED (MaxNetProfit = {result.MaxNetProfit})");
        }

        private static void Test6_HopcroftKarpLargeSparseBenchmark()
        {
            Console.Write("[Test 6] Hopcroft-Karp Timed Drill Benchmark (N=50,000, E=200,000)... ");
            int nl = 25000, nr = 25000;
            var edges = new List<(int, int)>(100000);
            for (int i = 0; i < nl; i++)
            {
                edges.Add((i, i));
                edges.Add((i, (i + 1) % nr));
                edges.Add((i, (i + 2) % nr));
                edges.Add((i, (i + 3) % nr));
            }

            var sw = Stopwatch.StartNew();
            int matching = Week45SynthesisDrillEngine.SolveBipartiteMatching(nl, nr, edges, out var pL, out var pR);
            sw.Stop();

            Debug.Assert(matching == nl, $"Expected perfect matching {nl}, got {matching}");
            Console.WriteLine($"PASSED (Matching = {matching} in {sw.ElapsedMilliseconds} ms)");
        }

        private static void Test7_MinCutOpportunityLossDualityEquivalence()
        {
            Console.Write("[Test 7] Min-Cut Opportunity Loss Duality Equivalence... ");
            // Verify: MinCut == Foregone Profit + Incurred Cost
            long[] weights = { 50, -30, 20, -40, 100 };
            var deps = new List<(int, int)> { (0, 1), (2, 3) };

            var result = Week45SynthesisDrillEngine.SolveProjectSelection(weights, deps);
            long expectedCut = result.ForegoneProfit + result.IncurredCost;
            Debug.Assert(result.MinCutCapacity == expectedCut,
                $"MinCut ({result.MinCutCapacity}) must strictly equal Foregone + Incurred ({expectedCut})!");
            Console.WriteLine($"PASSED (MinCut = {result.MinCutCapacity} == Foregone {result.ForegoneProfit} + Incurred {result.IncurredCost})");
        }
    }
}
```

---

## 🔬 3. ANALYZE: Mathematical & Systems Complexity

### 📊 Mathematical Proof: Closure Integrity Under Finite Cuts

#### Theorem
In the Project Selection flow network $G'$, every $s$-$t$ cut $(S, T)$ with finite capacity $c(S, T) < \infty$ defines a subset $A = S \setminus \{s\}$ that is strictly **closed under dependencies**.

#### Proof:
1. Let $u \in A$, and suppose project $u$ depends on project $v$ ($u \to v$).
2. By definition of $A$, $u \in S$.
3. By construction of the flow network $G'$, the dependency $u \to v$ is represented by a directed edge from node $u$ to node $v$ with capacity $c(u, v) = \infty$.
4. Assume for contradiction that $v \notin A$. Since $v \in V \setminus A$, we must have $v \in T$.
5. Therefore, the directed edge $(u, v)$ crosses from $S$ to $T$.
6. The capacity of cut $(S, T)$ must satisfy:
   $$c(S, T) \ge c(u, v) = \infty$$
7. This directly contradicts the assumption that $(S, T)$ is a cut of finite capacity!
8. Therefore, $v \in S \implies v \in A$.
9. Since this holds for every $u \in A$ and every dependency $u \to v$, $A$ is strictly a valid closed set. $\blacksquare$

---

### ⏱️ Asymptotic Complexity Analysis

| Component | Algorithmic Primitive | Complexity | Explanation |
| :--- | :--- | :--- | :--- |
| **Network Construction** | Direct Edge Insertion | $\mathcal{O}(V + D)$ | Adding $V$ source/sink edges and $D$ dependency edges takes linear time. |
| **Min-Cut Computation** | Dinic's Algorithm | $\mathcal{O}(V^2 (V + D))$ | $V' = V + 2$ vertices, $E' = V + D$ edges. In practice, layered DAG BFS/DFS runs orders of magnitude faster than theoretical worst-case. |
| **Portfolio Extraction** | Residual BFS from $s$ | $\mathcal{O}(V + D)$ | Single forward BFS traversal in final residual graph $G_f$. |
| **Total Engine Runtime** | End-to-End Pipeline | $\mathcal{O}(V^2 (V + D))$ | Bounded by Dinic's max-flow execution. For typical DAGs ($V \le 2,000, D \le 10,000$), executes in $< 10$ milliseconds. |

---

## 🎬 4. DEMONSTRATE: Canonical Problem Walkthroughs

### 🔍 Comprehensive Execution Trace: Enterprise Software Initiative

Consider an enterprise software engineering portfolio:
- **Revenue Features ($p_i > 0$):**
  - Feature 0: Core Analytics Dashboard (Revenue: $+\$100\text{k}$)
  - Feature 2: Predictive Forecasting AI (Revenue: $+\$80\text{k}$)
- **Cost Infrastructure ($p_j < 0$):**
  - Service 1: Kafka Event Streaming Pipeline (Cost: $-\$60\text{k}$)
  - Service 3: Vector Database Cluster (Cost: $-\$70\text{k}$)
- **Dependencies:**
  - Feature 0 requires Service 1: Edge $0 \to 1$ ($c = \infty$)
  - Feature 2 requires Service 1 and Service 3: Edges $2 \to 1$ ($c = \infty$), $2 \to 3$ ($c = \infty$)

```
                   FLOW NETWORK CONSTRUCTION
                   
            Positive Profits                       Negative Costs
            
                +---- cap = 100 ----> [ Feat 0 ]
                |                        |
                |                        | cap = INF
                v                        v
     [ Source S ]                        [ Serv 1 ] ---- cap = 60 ----+
                |                        ^                            |
                |                        | cap = INF                  v
                +---- cap = 80 -----> [ Feat 2 ]                 [ Sink T ]
                                         |                            ^
                                         | cap = INF                  |
                                         v                            |
                                         [ Serv 3 ] ---- cap = 70 ----+
```

Total Potential Profit $C = 100 + 80 = \$180\text{k}$.

---

### 📍 Step 1: Augmenting Flow Along Paths

1. **Path 1:** $S \to 0 \to 1 \to T$
   - Capacities: $c(S, 0) = 100, c(0, 1) = \infty, c(1, T) = 60$.
   - Bottleneck $\Delta_1 = \min(100, \infty, 60) = 60$.
   - Push 60 units:
     - Edge $(1, T)$ is **saturated** ($r(1, T) = 0$).
     - Edge $(S, 0)$ has residual capacity $r(S, 0) = 100 - 60 = 40$.
     - Total Flow = 60.

2. **Path 2:** $S \to 2 \to 3 \to T$
   - Capacities: $c(S, 2) = 80, c(2, 3) = \infty, c(3, T) = 70$.
   - Bottleneck $\Delta_2 = \min(80, \infty, 70) = 70$.
   - Push 70 units:
     - Edge $(3, T)$ is **saturated** ($r(3, T) = 0$).
     - Edge $(S, 2)$ has residual capacity $r(S, 2) = 80 - 70 = 10$.
     - Total Flow = $60 + 70 = 130$.

3. **Path 3:** Can any more flow reach Sink $T$?
   - All incoming edges to sink ($1 \to T$ and $3 \to T$) are saturated!
   - No path connects $S$ to $T$ in $G_f$.
   - Maximum Flow = **130**.
   - Minimum Cut Capacity $c(S, T) = \mathbf{130}$.

---

### ✂️ Step 2: Extracting the Minimum Cut Partition

Run BFS from Source $S$ in the residual graph $G_f$ (following edges with $r > 0$):
- From $S$:
  - Edge $(S, 0)$ has $r = 40 > 0 \implies$ reach **Node 0**.
  - Edge $(S, 2)$ has $r = 10 > 0 \implies$ reach **Node 2**.
- From Node 0:
  - Dependency edge $(0, 1)$ has residual capacity $\infty > 0 \implies$ reach **Node 1**.
- From Node 2:
  - Dependency edge $(2, 3)$ has residual capacity $\infty > 0 \implies$ reach **Node 3**.
- From Nodes 1 and 3:
  - Saturated edges $(1, T)$ and $(3, T)$ have $r = 0$, so $T$ is unreachable.

**Source Partition $S$:** $\{ s, 0, 1, 2, 3 \}$
**Sink Partition $T$:** $\{ t \}$

---

### 🏆 Step 3: Optimal Portfolio & Net Profit Calculation

- **Selected Projects:** $A^* = S \setminus \{s\} = \{ 0, 1, 2, 3 \}$ (All projects selected!).
- **Maximum Net Profit:**
$$\text{Net Profit} = C - c(S, T) = 180 - 130 = \mathbf{\$50\text{k}}$$
- **Direct Accounting Verification:**
  - Revenue: $\$100\text{k} + \$80\text{k} = \$180\text{k}$.
  - Infrastructure Costs: $\$60\text{k} + \$70\text{k} = \$130\text{k}$.
  - Net Profit: $\$180\text{k} - \$130\text{k} = \mathbf{\$50\text{k}}$.
  - Foregone Profit: $\$0$.
  - Incurred Cost: $\$130\text{k}$.
  - Cut Capacity: Foregone ($\$0$) + Incurred ($\$130\text{k}$) = $\$130\text{k} \equiv |f|_{\max}$.
  $\blacksquare$ **Min-Cut Duality perfectly satisfied.**

---

## 🏋️ 5. PRACTICE: 45-Minute Timed Drill Execution

### ⏱️ Problem 1 (25 Minutes): Maximum Bipartite Matching on Large Datasets
**Objective:** Implement the `HopcroftKarpCore` engine to solve maximum matching for $N = 50,000$ vertices and $E = 200,000$ edges in under 100 milliseconds.
- **Verification Criteria:** Matching size must match analytical optimum; zero heap allocation inside the augmentation loop; memory footprint $\le 8$ MB.

---

### ⏱️ Problem 2 (20 Minutes): Project Selection via Min-Cut Partitioning
**Objective:** Given $N$ software modules with profits and costs, and $M$ prerequisite dependency edges forming an arbitrary DAG, construct the flow network, execute Dinic's algorithm, and return:
1. The exact maximum net profit.
2. The list of optimal modules to develop.
3. The breakdown of foregone profits vs incurred costs.
- **Verification Criteria:** Prove that the selected modules form a valid closed set; verify that $\text{Net Profit} = \sum_{p > 0} p - c(S, T)$.

---

## 🔗 6. CONNECT: The Pattern Decision Bridge

### 🗺️ Business Optimization Decision Matrix

| Problem Characteristic | Algorithmic Formulation | Key Invariant |
| :--- | :--- | :--- |
| **All-or-Nothing Projects with Shared Dependencies** | **Project Selection via Min-Cut** | Dependency edges have capacity $\infty$; $\text{Max Profit} = \sum p^+ - c(S, T)$. |
| **1-to-1 Resource Assignment (No Dependencies)** | **Hopcroft-Karp Bipartite Matching** | Direct matching pairs; $\mathcal{O}(E \sqrt{V})$ runtime. |
| **Budget-Constrained Selection (No Dependencies)** | **0-1 Knapsack Dynamic Programming** | Pseudo-polynomial $\mathcal{O}(N \cdot W)$ DP table. |
| **Linear Order Execution (No Profits, Pure Feasibility)** | **Topological Sort** | In-degree queue; $\mathcal{O}(V + E)$ linear DAG traversal. |

---

### 🌐 Enterprise Systems Architecture Applications

```
+-------------------------------------------------------------------------------+
|                    Project Selection in Enterprise Systems                    |
|                                                                               |
|  [Cloud Infrastructure Decommissioning]   [High-Throughput Feature Gating]    |
|   - Compute savings of retired services   - Evaluate customer revenue upside  |
|   - Shared database dependency closures   - Shared platform engineering costs |
|   - Cut identifies optimal teardown plan  - Graph cut maximizes portfolio ROI |
+-------------------------------------------------------------------------------+
```

1. **Cloud Microservice & VM Decommissioning:**
   In enterprise cloud migrations, retiring obsolete microservices saves substantial hosting costs (positive value), but requires refactoring downstream consumers (negative cost penalties). Modeling legacy dependencies as a Project Selection DAG identifies the exact subset of services that can be safely retired with maximal net cloud cost reduction.
2. **Feature Gating & Strategic Product Roadmap Planning:**
   Tech product organizations evaluate thousands of feature requests. High-value enterprise customer deals (revenue) depend on shared platform engineering components (infrastructure investment). Solving the Project Selection closure via Min-Cut provides an unbiased, mathematically optimal product roadmap maximizing quarterly ROI.

---

## 🎯 7. Daily Checkpoint Questions

### Diagnostic Self-Assessment

1. **Question:** In the Project Selection problem, why do positive profit nodes connect from the source $s$, while negative penalty nodes connect to the sink $t$?
   - *Answer:* The $s$-$t$ Min-Cut formulation models **opportunity loss** (the penalty incurred by our decisions).
     - An edge from source $s$ to a positive node $i$ has capacity $p_i$. This edge is cut if and only if $i \in T$ (meaning we choose **not** to undertake project $i$). The capacity of the severed edge penalizes the cut by the foregone profit $p_i$.
     - An edge from a negative node $j$ with cost $|p_j|$ to sink $t$ has capacity $|p_j|$. This edge is cut if and only if $j \in S$ (meaning we choose **to** undertake project $j$). The capacity of the severed edge penalizes the cut by the incurred cost $|p_j|$.
     - Prerequisite dependency edges $u \to v$ have capacity $\infty$, ensuring that if $u \in S$, $v$ must also be in $S$ to prevent an infinite cut capacity.
     Therefore, the cut capacity strictly equals $c(S, T) = \text{Foregone Profits} + \text{Incurred Costs} = \sum_{p > 0} p - \text{Net Profit}$. Minimizing $c(S, T)$ directly maximizes the net profit!

2. **Question:** Why do dependency edges $u \to v$ in Project Selection receive capacity $\infty$?
   - *Answer:* The closure condition requires that if project $u$ is selected ($u \in S$), project $v$ must also be selected ($v \in S$). By assigning capacity $\infty$ to edge $u \to v$, any cut $(S, T)$ where $u \in S$ and $v \in T$ would have capacity $c(S, T) \ge \infty$. Because an empty project selection yields a finite cut capacity ($c(S, T) = \sum_{p > 0} p < \infty$), the minimum cut will never cut an edge of infinite capacity. Thus, finite minimum cuts are mathematically guaranteed to respect all dependency constraints.

3. **Question:** How are the optimal projects extracted once the minimum cut is computed?
   - *Answer:* Run a Breadth-First Search (BFS) or Depth-First Search (DFS) starting from source $s$ in the final residual network $G_f$, traversing only edges with strictly positive residual capacity ($r_f(u, v) > 0$). The set of all visited project vertices (excluding $s$) forms the Source Partition $A^* = S \setminus \{s\}$. This set $A^*$ is the unique, optimal subset of projects that maximizes net profit.

4. **Question:** What happens in Project Selection if all projects have negative valuations (costs)?
   - *Answer:* If all $p_i < 0$, no edges depart from the source ($C = \sum_{p > 0} p = 0$). All nodes connect directly to the sink $t$ with capacity $|p_i|$. The minimum cut isolates the source $s$ ($S = \{s\}, T = V \cup \{t\}$) with cut capacity $c(S, T) = 0$. The optimal portfolio is the empty set $A^* = \emptyset$, and the maximum net profit is $0 - 0 = 0$. This correctly reflects that the optimal financial decision is to undertake zero projects rather than incurring guaranteed losses.

5. **Question:** How does the time complexity of Project Selection via Dinic compare to Hopcroft-Karp for bipartite matching?
   - *Answer:* Project Selection reduces to a general flow network with non-unit capacities (the profits and costs are arbitrary integers or reals). Thus, it runs in $\mathcal{O}(V^2 E)$ using Dinic's algorithm (or $\mathcal{O}(V^2 \sqrt{E})$ using Push-Relabel). In contrast, Bipartite Matching is a unit network where every internal vertex carries at most 1 unit of flow, allowing Hopcroft-Karp to bound the total phases to $2\sqrt{V}$ and achieve an optimal $\mathcal{O}(E \sqrt{V})$ runtime.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 398 (Week 57)` |
| **Title** | Week 57 — Day 398: Week 57 Synthesis & Timed Flow Drill: Bipartite Matching & Project Selection |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 57 Maximum Flow Foundations Augmenting |
| **Direct Prerequisite** | [day-397-maximum-bipartite-matching-hopcroft-karp-konigs](day-397-maximum-bipartite-matching-hopcroft-karp-konigs.md) |
| **Primary Concrete Artifacts** | `ProjectSelectionResult`, `Week45SynthesisDrillEngine`, `DinicCore`, `HopcroftKarpCore` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `ProjectSelectionResult`, `Week45SynthesisDrillEngine`, `DinicCore`, `HopcroftKarpCore`.
- **Prerequisite Math & Syntax Refresher:** Suffix array/LCP Kasai invariant, Suffix Automaton endpos equivalence classes ($\le 2n-1$ states), Sqrt decomposition ($B = \sqrt{N}$), Heavy-Light Decomposition ($\le \log_2 N$ light edges), Max-Flow Min-Cut theorem, and Tarjan SCC/2-SAT implication graphs.
- **In Scope:** Suffix arrays/trees/automata, Aho-Corasick, Eertree/Lyndon, Mo's algorithm, HLD/Centroid/Link-Cut trees, Dinic/MCMF network flows, and SCC/2-SAT/Dominator trees.
- **Out of Scope:** External-memory FM-index bioinformatics pipelines and continuous LP interior-point solvers.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** linear/near-linear string index, path/subtree query engine, or flow network $G = (V, E, c)$; **Interface:** `Build`, `Query`, `AddEdge(u, v, cap, cost)`, `MaxFlow(s, t)`; **Representation:** flat integer transition/LCP arrays, CSR residual graph (`to[]`, `cap[]`, `rev[]`); **Implementation:** Dinic level-graph + current-arc pointer, SA-IS / doubling, Mo's Hilbert ordering.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-negative capacities in max-flow; valid $0 \le u, v < V$; no negative-cost cycles in initial MCMF (or use Bellman-Ford/SPFA potentials). Edge inputs: $s = t$, zero-capacity edges, disconnected $s$-$t$, empty/single-char strings.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; distinguish general Dinic $O(V^2 E)$ from unit-capacity $O(E \min(V^{2/3}, E^{1/2}))$ and bipartite $O(E \sqrt{V})$, and offline $O((N+Q)\sqrt{N})$ Mo's algorithm.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small 6-node flow network (showing residual reverse edges) or 7-char string `"banana$"` (showing suffix array + LCP / SAM states). | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Zero flow ($s$ disconnected from $t$), parallel/antiparallel edges in flow network, single-character string, and palindrome of length 1. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Ford-Fulkerson with large capacities ($10^9$) alternating across a unit middle edge ($2 \times 10^9$ augmentations vs 2 in Dinic/Edmonds-Karp) and naive Mo's block ordering without zig-zag/Hilbert parity. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Flow conservation & skew-symmetry invariant ($\sum f(u,v) = 0$ for $u \notin \{s,t\}$, $0 \le f \le c$), Dinic shortest-augmenting-path length strictly increasing per phase, and SAM `endpos` suffix-link containment.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No Suffix Automaton, HLD, or Max-Flow library exists in .NET BCL; compare with flat `int[]`/`long[]` struct-of-arrays designs and academic/production libraries (e.g., Google OR-Tools `MaxFlow`/`SimpleMinCostFlow`).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/MemoryExtensions.cs` (baseline string operations)
  - `src/libraries/System.Collections/src/System/Collections/Generic/Queue.cs` (Dinic BFS level-graph queue)
- **Runtime Guarantees, Optimizations & Limitations:** Pointer-heavy graph/automaton nodes (`Dictionary<char, Node>` per state) cause severe GC pressure; production C# implementations pack transitions/edges into contiguous `int[]` / `struct Edge[]` arrays.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Bipartite/layered flow networks, random/periodic/Fibonacci strings, and random tree topologies (balanced, caterpillar, star). |
| **Scaling Sizes (`n`)** | $N \in \{10^4, 10^5, 5 \times 10^5\}$ (strings/trees) and $|V| \in \{500, 5000\}$ (flows). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `ProjectSelectionResult`, `Week45SynthesisDrillEngine`, `DinicCore`, `HopcroftKarpCore` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
