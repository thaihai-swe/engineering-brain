---
title: "Week 58 — Day 401: Primal-Dual MCMF with Dijkstra & Johnson's Potentials"
---

# Week 58 — Day 401: Primal-Dual MCMF with Dijkstra & Johnson's Potentials

---

## 🧠 1. TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Executive Architecture Blueprint

```
                      THE MCMF ALGORITHMIC ADVANCEMENT
                      
       Successive Shortest Path via SPFA             Primal-Dual MCMF via Dijkstra + Potentials
     ====================================          ==============================================
     • Traversal: Bellman-Ford FIFO queue          • Traversal: Binary Heap / PriorityQueue Dijkstra
     • Edge Weights: Direct raw costs w(u, v)      • Edge Weights: Non-negative reduced costs w_pi >= 0
     • Negative Edges: Handled via re-queueing     • Negative Edges: Reweighted to non-negative values
     • Complexity per Round: O(V · E)              • Complexity per Round: O(E log V)
     • Total Complexity: O(F · V E)                • Total Complexity: O(F · E log V)
     • Performance: Degrades on large F            • Performance: Industrial standard for large flow F
```

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | Distributed systems engineers routing petabytes of multi-cloud network traffic where flow volumes $F \gg 10^4$; Quantitative trading infrastructure architects balancing liquidity across global currency exchanges with sub-millisecond path latency; Algorithmic researchers solving large transportation networks where SPFA's $\mathcal{O}(V \cdot E)$ degrades unacceptably. |
| **WHAT** | The **Primal-Dual Minimum-Cost Maximum Flow (MCMF)** algorithm is an optimization paradigm that unlocks Dijkstra's $\mathcal{O}(E \log V)$ runtime on residual networks by applying **Johnson's Dual Potential Reweighting**. By maintaining a node potential function $\pi: V \to \mathbb{R}$, every residual edge is assigned a **reduced cost** $w_\pi(u, v) = w(u, v) + \pi(u) - \pi(v) \ge 0$. Potentials accumulate across augmentation rounds ($\pi_{\text{new}}(u) = \pi_{\text{old}}(u) + d(u)$), preserving non-negativity globally. |
| **WHEN** | When solving MCMF on networks with large flow volumes ($F \ge 10^3$) or dense topologies where SPFA's quadratic worst-case becomes a severe latency bottleneck; when exact optimal transportation bounds must be computed in predictable $\mathcal{O}(F \cdot E \log V)$ time. |
| **WHERE** | Forward-star flat arrays: `head[]`, `next[]`, `to[]`, `cap[]`, `flow[]`, `cost[]`, supplemented by node vectors: `pot[]` (dual potentials), `dist[]` (Dijkstra shortest reduced distances), and a standard .NET 8 `PriorityQueue<int, long>`. |
| **WHY** | Standard Successive Shortest Path (Day 316) requires SPFA because backward residual edges carry negative costs ($-w$). While SPFA handles negative edges, its worst-case runtime is $\mathcal{O}(V \cdot E)$ per augmentation. Johnson's potential transformation eliminates negative edge costs without changing the shortest path topology, unlocking Dijkstra's speed and rock-solid $\mathcal{O}(E \log V)$ stability. |
| **HOW** | 1. Initialize potentials $\pi(u) = 0$ (or run SPFA once if initial graph has negative costs).<br/>2. While $t$ is reachable from $s$:<br/>&nbsp;&nbsp;&nbsp;&nbsp;a. Run Dijkstra from $s$ using reduced costs $w_\pi(u, v) = w(u, v) + \pi(u) - \pi(v) \ge 0$.<br/>&nbsp;&nbsp;&nbsp;&nbsp;b. If $t$ is unreachable ($d[t] = \infty$), terminate.<br/>&nbsp;&nbsp;&nbsp;&nbsp;c. Update potentials: $\pi(u) \leftarrow \pi(u) + d[u]$ for all reachable $u$.<br/>&nbsp;&nbsp;&nbsp;&nbsp;d. Push bottleneck flow $\Delta$ along the shortest path.<br/>&nbsp;&nbsp;&nbsp;&nbsp;e. Accumulate cost: $\text{TotalCost} \leftarrow \text{TotalCost} + \Delta \cdot \pi[t]$. |

---

### ⚡ The SPFA Bottleneck & The Dijkstra Challenge

In Day 316, we saw that pushing flow along edge $(u, v)$ creates a backward residual edge $(v, u)$ with unit cost:
$$w_f(v, u) = -w(u, v)$$
Because backward edges carry **negative costs**, standard Dijkstra's algorithm cannot be used naively. Dijkstra relies on the greedy property that the shortest distance to a vertex is finalized the moment it is dequeued from the priority queue. If an edge has negative weight, a future path could reach that vertex with a smaller distance, invalidating the greedy assumption.

While SPFA accommodates negative edges by re-enqueuing vertices, its worst-case runtime is $\mathcal{O}(V \cdot E)$. Across $F$ augmentations, total runtime can degrade to:
$$\text{SPFA Total Time} = \mathcal{O}(F \cdot V E)$$
For a graph with $V = 1,000, E = 5,000$, and $F = 2,000$, this requires up to $2,000 \times (1,000 \times 5,000) = 10^{10}$ operations—completely prohibitive for real-time systems!

We require an algorithm that runs in $\mathcal{O}(E \log V)$ per round, bounding total runtime to:
$$\mathbf{\text{Primal-Dual Total Time} = \mathcal{O}(F \cdot E \log V)}$$
To achieve this, we must transform the residual edge costs so that **every edge weight becomes non-negative** ($w_\pi(e) \ge 0$) without altering the shortest paths!

---

### 📐 Johnson's Dual Potential Function & Reduced Costs

Let $\pi: V \to \mathbb{R}$ be an arbitrary real-valued function assigning a **potential** to each vertex $u \in V$.

#### Definition: Reduced Cost ($w_\pi$)
For any directed edge $(u, v) \in E_f$ with raw cost $w(u, v)$, the **Reduced Cost** with respect to potential function $\pi$ is defined as:
$$\mathbf{w_\pi(u, v) = w(u, v) + \pi(u) - \pi(v)}$$

```
                   JOHNSON'S POTENTIAL REWEIGHTING DUALITY
                   
        Original Residual Edge:                    Reweighted Reduced Cost Edge:
        
             w(u, v) = -3                               w_pi(u, v) = w(u, v) + pi(u) - pi(v)
       ( u ) ------------> ( v )                  ( u ) ----------------------------> ( v )
         |                   |                      |                                   |
       pi(u) = 10          pi(v) = 6              pi(u) = 10                          pi(v) = 6
       
       Reduced Cost: w_pi(u, v) = -3 + 10 - 6 = +1 >= 0! (Dijkstra is UNLOCKED!)
```

---

### 🔍 Proof 1: Shortest Paths are Preserved Under Reduced Costs

Why does finding the shortest path using reduced costs $w_\pi(u, v)$ yield the exact same shortest path as using original costs $w(u, v)$?

#### Formal Proof via Telescoping Sums:
Let $P = (s = v_0, v_1, v_2, \dots, v_k = t)$ be any directed path from source $s$ to sink $t$.
The total reduced cost of path $P$ is:
$$\text{Cost}_\pi(P) = \sum_{i=0}^{k-1} w_\pi(v_i, v_{i+1}) = \sum_{i=0}^{k-1} (w(v_i, v_{i+1}) + \pi(v_i) - \pi(v_{i+1}))$$
Distributing the summation:
$$\text{Cost}_\pi(P) = \sum_{i=0}^{k-1} w(v_i, v_{i+1}) + \sum_{i=0}^{k-1} (\pi(v_i) - \pi(v_{i+1}))$$
Notice that the second summation **telescopes completely**:
$$\sum_{i=0}^{k-1} (\pi(v_i) - \pi(v_{i+1})) = (\pi(v_0) - \pi(v_1)) + (\pi(v_1) - \pi(v_2)) + \dots + (\pi(v_{k-1}) - \pi(v_k))$$
$$= \pi(v_0) - \pi(v_k) = \pi(s) - \pi(t)$$

Therefore, the master relation between reduced path cost and original path cost is:
$$\mathbf{\text{Cost}_\pi(P) = \text{Cost}(P) + \pi(s) - \pi(t)}$$

> [!IMPORTANT]
> **The Constant Offset Invariant:**
> Notice that $\pi(s) - \pi(t)$ depends **only on the fixed terminals $s$ and $t$**, and is completely independent of the intermediate vertices traversed by $P$!
> For every single path connecting $s$ to $t$, the reduced cost differs from the original cost by the **exact same constant offset** $\pi(s) - \pi(t)$.
> Therefore, path $P$ minimizes $\text{Cost}_\pi(P)$ if and only if it minimizes $\text{Cost}(P)$!

---

### 🛡️ Proof 2: Non-Negativity of Reduced Costs ($w_\pi \ge 0$)

To use Dijkstra's algorithm, we must guarantee that:
$$w_\pi(u, v) \ge 0 \quad \forall (u, v) \in E_f$$

#### How Potentials Guarantee Non-Negativity:
Suppose $\pi(u)$ equals the shortest path distance from source $s$ to vertex $u$ in $G_f$ with respect to raw costs $w$.
By the **Triangle Inequality** on shortest paths:
$$\text{dist}(s, v) \le \text{dist}(s, u) + w(u, v)$$
$$\implies w(u, v) + \text{dist}(s, u) - \text{dist}(s, v) \ge 0$$
Setting $\pi(u) = \text{dist}(s, u)$ and $\pi(v) = \text{dist}(s, v)$:
$$w(u, v) + \pi(u) - \pi(v) \ge 0 \iff \mathbf{w_\pi(u, v) \ge 0} \quad \blacksquare$$

Every single residual edge has non-negative reduced cost! Dijkstra's algorithm can now execute safely with zero risk of negative weight failures.

---

### 🔄 Proof 3: The Potential Accumulation Invariant Across Rounds

When flow is augmented along path $P$:
1. Forward edges on $P$ lose residual capacity (and may disappear).
2. Backward residual edges $(v, u)$ are created with raw cost $-w(u, v)$.
3. Potentials must be updated so that all edges in the new residual network $G_{f'}$ continue to satisfy $w_{\pi_{\text{new}}} \ge 0$.

#### The Potential Update Rule:
Let $d(u)$ be the shortest reduced distance from source $s$ to vertex $u$ computed by Dijkstra in the current round using reduced costs $w_{\pi_{\text{old}}}$.
We update the potentials via:
$$\mathbf{\pi_{\text{new}}(u) = \pi_{\text{old}}(u) + d(u)}$$

#### Mathematical Proof of Invariant Preservation:

**Case A: For any existing residual edge $(u, v) \in E_f$:**
By the triangle inequality in the Dijkstra search with reduced costs $w_{\pi_{\text{old}}}$:
$$d(v) \le d(u) + w_{\pi_{\text{old}}}(u, v)$$
Substitute the definition of $w_{\pi_{\text{old}}}(u, v) = w(u, v) + \pi_{\text{old}}(u) - \pi_{\text{old}}(v)$:
$$d(v) \le d(u) + w(u, v) + \pi_{\text{old}}(u) - \pi_{\text{old}}(v)$$
Rearranging all potential terms to one side:
$$w(u, v) + (\pi_{\text{old}}(u) + d(u)) - (\pi_{\text{old}}(v) + d(v)) \ge 0$$
Substitute $\pi_{\text{new}}(u) = \pi_{\text{old}}(u) + d(u)$ and $\pi_{\text{new}}(v) = \pi_{\text{old}}(v) + d(v)$:
$$w(u, v) + \pi_{\text{new}}(u) - \pi_{\text{new}}(v) \ge 0$$
$$\mathbf{w_{\pi_{\text{new}}}(u, v) \ge 0}$$

**Case B: For any newly created reverse edge $(v, u)$ along augmenting path $P$:**
Because $(u, v)$ was an edge on the shortest path $P$, the triangle inequality held with **exact equality**:
$$d(v) = d(u) + w_{\pi_{\text{old}}}(u, v)$$
$$\implies w(u, v) + \pi_{\text{new}}(u) - \pi_{\text{new}}(v) = 0 \iff w_{\pi_{\text{new}}}(u, v) = 0$$
The raw cost of the newly created reverse edge is $w(v, u) = -w(u, v)$.
Its reduced cost under $\pi_{\text{new}}$ is:
$$w_{\pi_{\text{new}}}(v, u) = w(v, u) + \pi_{\text{new}}(v) - \pi_{\text{new}}(u) = -w(u, v) - (\pi_{\text{new}}(u) - \pi_{\text{new}}(v)) = -w_{\pi_{\text{new}}}(u, v)$$
Since $w_{\pi_{\text{new}}}(u, v) = 0$:
$$\mathbf{w_{\pi_{\text{new}}}(v, u) = -0 = 0 \ge 0}$$

Both existing edges and newly created reverse edges strictly satisfy $w_{\pi_{\text{new}}} \ge 0$!
The non-negativity invariant holds inductively across all augmentation rounds. $\blacksquare$

---

### 💵 True Cost Recovery Formula

Because we run Dijkstra on reduced costs, what is the **actual raw financial cost** of the augmenting path?
From the telescoping path cost property:
$$\text{Cost}_\pi(P) = d(t) = \text{Cost}(P) + \pi_{\text{old}}(s) - \pi_{\text{old}}(t)$$
Rearranging for true path cost $\text{Cost}(P)$:
$$\text{Cost}(P) = d(t) + \pi_{\text{old}}(t) - \pi_{\text{old}}(s)$$
Notice that after updating potentials ($\pi_{\text{new}}(t) = \pi_{\text{old}}(t) + d(t)$ and $\pi_{\text{new}}(s) = \pi_{\text{old}}(s) + d(s) = \pi_{\text{old}}(s) + 0$):
$$\mathbf{\text{Cost}(P) = \pi_{\text{new}}(t) - \pi_{\text{new}}(s)}$$

If we fix $\pi(s) = 0$ throughout the algorithm, the true unit cost of the augmenting path is **identically equal to the updated potential of the sink**:
$$\mathbf{\text{True\ Unit\ Path\ Cost} = \pi_{\text{new}}(t)}$$
Pushed cost is simply: $\Delta \cdot \pi_{\text{new}}(t)$.

---

### 🗄️ Memory Architecture & Forward-Star Layout

```
                  PRIMAL-DUAL FLAT MEMORY ARRAYS IN CACHE
                  
    Node Arrays (Size: V):
    u:            0        1        2        3
    head[]:     [ 0 ]    [ 4 ]    [ 8 ]    [ -1 ]
    pot[]:      [ 0 ]    [ 2 ]    [ 5 ]    [ 6 ]   <- Dual potentials pi(u)
    dist[]:     [ 0 ]    [ 0 ]    [ 1 ]    [ 1 ]   <- Dijkstra reduced distances d(u)
    pEdge[]:    [ -1 ]   [ 0 ]    [ 4 ]    [ 2 ]   <- Predecessor edge index
    
    Edge Arrays (Size: 2E, aligned in 64-byte L1 cache lines):
    edge:         0        1        2        3        4        5
    to[]:       [ 1 ]    [ 0 ]    [ 3 ]    [ 1 ]    [ 2 ]    [ 0 ]
    cap[]:      [ 10]    [ 0 ]    [ 10]    [ 0 ]    [ 10]    [ 0 ]
    flow[]:     [ 6 ]    [-6 ]    [ 6 ]    [-6 ]    [ 0 ]    [ 0 ]
    cost[]:     [ 2 ]    [-2 ]    [ 3 ]    [-3 ]    [ 5 ]    [-5 ]   <- Raw unit costs
    next[]:     [ 2 ]    [-1 ]    [-1 ]    [-1 ]    [ 6 ]    [-1 ]
```

1. **Twin Inversion Bitwise Mask:** Reverse edge index is accessed via `edge ^ 1` in 1 CPU machine cycle.
2. **Binary Heap Integration:** A standard min-heap prioritizes nodes based on reduced distance `d[u]`, executing in $\mathcal{O}(E \log V)$ time without node re-enqueuing.
3. **SIMD Potential Vector Updates:** After Dijkstra settles all reachable nodes, updating potentials $\pi(u) \leftarrow \pi(u) + d(u)$ maps directly to 256-bit AVX2 SIMD addition instructions across contiguous 64-bit integer buffers.

---

## ⚙️ 2. IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete, production-grade implementation of the **`PrimalDualMcmfEngine`** in C# (.NET 8+). It includes:
- Co-located Forward-Star graph storage (`_cap`, `_flow`, `_cost`, `_next`, `_to`).
- Johnson's dual potential management with reduced cost evaluation.
- High-performance Dijkstra solver utilizing `System.Collections.Generic.PriorityQueue<int, long>`.
- Single initial SPFA initialization pass to handle networks that contain initial negative edge costs.
- Both global maximum flow and target flow volume slicing (`ComputeMinCostFlowWithTarget`).
- Comprehensive self-validating test harness in `Program.Main()` testing 7 rigorous scenarios.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGraphAlgorithms.NetworkFlow
{
    /// <summary>
    /// Represents the result of a Primal-Dual Minimum-Cost Maximum Flow computation.
    /// </summary>
    public sealed class PrimalDualMcmfResult
    {
        public long MaxFlow { get; }
        public long MinCost { get; }
        public int AugmentationRounds { get; }

        public PrimalDualMcmfResult(long maxFlow, long minCost, int augmentationRounds)
        {
            MaxFlow = maxFlow;
            MinCost = minCost;
            AugmentationRounds = augmentationRounds;
        }

        public override string ToString() =>
            $"MaxFlow: {MaxFlow}, MinCost: ${MinCost}, Rounds: {AugmentationRounds}";
    }

    /// <summary>
    /// Production-grade implementation of the Primal-Dual Minimum-Cost Maximum Flow (MCMF) algorithm.
    /// SPECIALIZATION:
    ///   - O(F * E log V) time complexity using Dijkstra with Johnson's Dual Potentials.
    ///   - Reduced costs w_pi(u, v) = w(u, v) + pi(u) - pi(v) >= 0 unlock Dijkstra's greedy selection.
    ///   - Automatic initial SPFA pass handles networks with initial negative cost edges.
    /// </summary>
    public sealed class PrimalDualMcmfEngine
    {
        private const long Infinity = long.MaxValue / 4;

        private readonly int _nodeCount;
        private int _edgeCapacity;
        private int _edgeCount;

        // Forward-Star Graph Representation
        private int[] _head;
        private int[] _next;
        private int[] _to;
        private long[] _cap;
        private long[] _flow;
        private long[] _cost;

        // Operational Vectors for Primal-Dual Execution
        private readonly long[] _pot;          // Dual potentials pi(u)
        private readonly long[] _dist;         // Reduced distance d(u) from Dijkstra
        private readonly int[] _parentEdge;    // Predecessor edge for path augmentation
        private readonly PriorityQueue<int, long> _pq;

        private bool _hasNegativeEdge;

        /// <summary>
        /// Initializes a new instance of the <see cref="PrimalDualMcmfEngine"/> class.
        /// </summary>
        /// <param name="nodeCount">Total number of vertices in the network.</param>
        /// <param name="expectedEdges">Anticipated number of directed edges for buffer pre-allocation.</param>
        public PrimalDualMcmfEngine(int nodeCount, int expectedEdges = 16)
        {
            if (nodeCount <= 0)
                throw new ArgumentOutOfRangeException(nameof(nodeCount), "Node count must be strictly positive.");

            _nodeCount = nodeCount;
            _edgeCapacity = Math.Max(16, expectedEdges * 2);
            _edgeCount = 0;

            _head = new int[_nodeCount];
            Array.Fill(_head, -1);

            _next = new int[_edgeCapacity];
            _to = new int[_edgeCapacity];
            _cap = new long[_edgeCapacity];
            _flow = new long[_edgeCapacity];
            _cost = new long[_edgeCapacity];

            _pot = new long[_nodeCount];
            _dist = new long[_nodeCount];
            _parentEdge = new int[_nodeCount];
            _pq = new PriorityQueue<int, long>(_nodeCount);
            _hasNegativeEdge = false;
        }

        public int NodeCount => _nodeCount;
        public int EdgeCount => _edgeCount / 2;

        /// <summary>
        /// Adds a directed capacity edge with an associated unit transit cost.
        /// Automatically instantiates a reverse residual edge with capacity 0 and unit cost -unitCost.
        /// </summary>
        public void AddEdge(int from, int to, long capacity, long unitCost)
        {
            ValidateNode(from, nameof(from));
            ValidateNode(to, nameof(to));
            if (capacity < 0)
                throw new ArgumentOutOfRangeException(nameof(capacity), "Capacity must be non-negative.");

            EnsureEdgeCapacity(_edgeCount + 2);

            if (unitCost < 0)
                _hasNegativeEdge = true;

            // Forward edge (index 2k)
            int forwardEdge = _edgeCount++;
            _to[forwardEdge] = to;
            _cap[forwardEdge] = capacity;
            _flow[forwardEdge] = 0;
            _cost[forwardEdge] = unitCost;
            _next[forwardEdge] = _head[from];
            _head[from] = forwardEdge;

            // Reverse edge (index 2k + 1): capacity 0, cost -unitCost (Economic refund)
            int reverseEdge = _edgeCount++;
            _to[reverseEdge] = from;
            _cap[reverseEdge] = 0;
            _flow[reverseEdge] = 0;
            _cost[reverseEdge] = -unitCost;
            _next[reverseEdge] = _head[to];
            _head[to] = reverseEdge;
        }

        /// <summary>
        /// Computes the Minimum-Cost Maximum Flow from source to sink in O(F * E log V) time.
        /// </summary>
        public PrimalDualMcmfResult ComputeMinCostMaxFlow(int source, int sink)
        {
            return ComputeInternal(source, sink, long.MaxValue);
        }

        /// <summary>
        /// Computes the Minimum-Cost Flow for a specified target volume K.
        /// Halts augmentation as soon as the target flow is satisfied.
        /// </summary>
        public PrimalDualMcmfResult ComputeMinCostFlowWithTarget(int source, int sink, long targetFlow)
        {
            if (targetFlow < 0)
                throw new ArgumentOutOfRangeException(nameof(targetFlow), "Target flow must be non-negative.");

            return ComputeInternal(source, sink, targetFlow);
        }

        public long GetEdgeFlow(int edgeIndex) => _flow[edgeIndex * 2];
        public long GetEdgeCapacity(int edgeIndex) => _cap[edgeIndex * 2];
        public long GetEdgeCost(int edgeIndex) => _cost[edgeIndex * 2];

        /// <summary>
        /// Resets all computed flows and potentials to zero.
        /// </summary>
        public void Reset()
        {
            Array.Clear(_flow, 0, _edgeCount);
            Array.Clear(_pot, 0, _nodeCount);
        }

        #region Internal Algorithmic Primitives

        private PrimalDualMcmfResult ComputeInternal(int source, int sink, long targetFlow)
        {
            ValidateNode(source, nameof(source));
            ValidateNode(sink, nameof(sink));
            if (source == sink)
                throw new ArgumentException("Source and sink vertices must be distinct.", nameof(sink));

            Reset();

            // Establish initial potentials pi(u)
            if (_hasNegativeEdge)
            {
                // Run SPFA once to establish valid initial potentials when negative edges exist
                RunInitialSpfa(source);
            }

            long totalFlow = 0;
            long totalCost = 0;
            int rounds = 0;

            while (totalFlow < targetFlow && RunDijkstra(source, sink))
            {
                // Update potentials pi_new(u) = pi_old(u) + d(u)
                for (int u = 0; u < _nodeCount; u++)
                {
                    if (_dist[u] < Infinity)
                    {
                        _pot[u] += _dist[u];
                    }
                }

                // Determine bottleneck capacity along the shortest augmenting path
                long bottleneck = targetFlow - totalFlow;
                int curr = sink;
                while (curr != source)
                {
                    int e = _parentEdge[curr];
                    long residualCap = _cap[e] - _flow[e];
                    bottleneck = Math.Min(bottleneck, residualCap);
                    curr = _to[e ^ 1];
                }

                // Augment flow along the path
                curr = sink;
                while (curr != source)
                {
                    int e = _parentEdge[curr];
                    _flow[e] += bottleneck;
                    _flow[e ^ 1] -= bottleneck;
                    curr = _to[e ^ 1];
                }

                totalFlow += bottleneck;
                // True unit path cost equals the updated potential difference pi[sink] - pi[source]
                long unitPathCost = _pot[sink] - _pot[source];
                totalCost += bottleneck * unitPathCost;
                rounds++;
            }

            return new PrimalDualMcmfResult(totalFlow, totalCost, rounds);
        }

        /// <summary>
        /// Executes Dijkstra's algorithm on the residual graph using non-negative reduced costs:
        /// w_pi(u, v) = w(u, v) + pi(u) - pi(v) >= 0.
        /// </summary>
        private bool RunDijkstra(int source, int sink)
        {
            Array.Fill(_dist, Infinity);
            Array.Fill(_parentEdge, -1);
            _pq.Clear();

            _dist[source] = 0;
            _pq.Enqueue(source, 0);

            while (_pq.Count > 0)
            {
                if (!_pq.TryDequeue(out int u, out long d))
                    break;

                // Stale entry check
                if (d > _dist[u])
                    continue;

                for (int e = _head[u]; e != -1; e = _next[e])
                {
                    int v = _to[e];
                    long residualCap = _cap[e] - _flow[e];

                    if (residualCap > 0)
                    {
                        // Reduced cost calculation: w_pi(u, v) = w(u, v) + pi(u) - pi(v)
                        long reducedCost = _cost[e] + _pot[u] - _pot[v];

                        // Invariant verification: Reduced cost MUST be non-negative
                        Debug.Assert(reducedCost >= 0, $"Reduced cost negative: {reducedCost} on edge {u} -> {v}");

                        if (_dist[v] > _dist[u] + reducedCost)
                        {
                            _dist[v] = _dist[u] + reducedCost;
                            _parentEdge[v] = e;
                            _pq.Enqueue(v, _dist[v]);
                        }
                    }
                }
            }

            return _dist[sink] != Infinity;
        }

        /// <summary>
        /// Single initial SPFA pass used to establish valid initial potentials pi(u)
        /// when the input graph contains raw negative edge weights.
        /// </summary>
        private void RunInitialSpfa(int source)
        {
            Array.Fill(_pot, Infinity);
            var inQueue = new bool[_nodeCount];
            var queue = new Queue<int>();

            _pot[source] = 0;
            queue.Enqueue(source);
            inQueue[source] = true;

            int[] relaxCount = new int[_nodeCount];

            while (queue.Count > 0)
            {
                int u = queue.Dequeue();
                inQueue[u] = false;

                for (int e = _head[u]; e != -1; e = _next[e])
                {
                    int v = _to[e];
                    long capacity = _cap[e];
                    long edgeCost = _cost[e];

                    if (capacity > 0 && _pot[v] > _pot[u] + edgeCost)
                    {
                        _pot[v] = _pot[u] + edgeCost;
                        if (!inQueue[v])
                        {
                            queue.Enqueue(v);
                            inQueue[v] = true;
                            relaxCount[v]++;
                            if (relaxCount[v] >= _nodeCount)
                                throw new InvalidOperationException("Negative cost cycle detected in initial flow network!");
                        }
                    }
                }
            }
        }

        private void EnsureEdgeCapacity(int required)
        {
            if (required <= _edgeCapacity) return;

            int newCapacity = Math.Max(required, _edgeCapacity * 2);
            Array.Resize(ref _next, newCapacity);
            Array.Resize(ref _to, newCapacity);
            Array.Resize(ref _cap, newCapacity);
            Array.Resize(ref _flow, newCapacity);
            Array.Resize(ref _cost, newCapacity);
            _edgeCapacity = newCapacity;
        }

        private void ValidateNode(int node, string paramName)
        {
            if (node < 0 || node >= _nodeCount)
                throw new ArgumentOutOfRangeException(paramName, $"Node index {node} is outside [0, {_nodeCount - 1}].");
        }

        #endregion
    }

    /// <summary>
    /// Self-validating test harness for the Primal-Dual MCMF Engine.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("=================================================================");
            Console.WriteLine("   PRIMAL-DUAL MCMF (DIJKSTRA + POTENTIALS): SELF-VALIDATING TEST");
            Console.WriteLine("=================================================================\n");

            Test1_CanonicalDiamondCostTradeoff();
            Test2_MultiHopVsDirectLinkCostCompetition();
            Test3_ReverseEdgeFlowRefundVerification();
            Test4_TargetFlowConstraintEnforcement();
            Test5_MinimumCostBipartiteAssignment();
            Test6_InitialNegativeEdgeWithSpfaInitialization();
            Test7_DisconnectedSinkAndZeroCapacities();

            Console.WriteLine("\n[SUCCESS] ALL PRIMAL-DUAL MCMF TESTS PASSED FLAWLESSLY WITH ZERO REGRESSIONS.");
        }

        private static void Test1_CanonicalDiamondCostTradeoff()
        {
            Console.Write("[Test 1] Canonical Diamond Cost Trade-off Network... ");
            // S=0, A=1, B=2, T=3
            var pd = new PrimalDualMcmfEngine(4);
            pd.AddEdge(0, 1, 10, 2);
            pd.AddEdge(0, 2, 10, 5);
            pd.AddEdge(1, 3, 10, 3);
            pd.AddEdge(2, 3, 10, 1);
            pd.AddEdge(1, 2, 5, 1);

            var result = pd.ComputeMinCostMaxFlow(0, 3);
            Debug.Assert(result.MaxFlow == 20, $"Expected max flow 20, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 110, $"Expected min cost 110, got {result.MinCost}");
            Console.WriteLine($"PASSED (MaxFlow = {result.MaxFlow}, MinCost = ${result.MinCost}, Rounds = {result.AugmentationRounds})");
        }

        private static void Test2_MultiHopVsDirectLinkCostCompetition()
        {
            Console.Write("[Test 2] Multi-Hop vs Direct Link Cost Competition... ");
            var pd = new PrimalDualMcmfEngine(4);
            pd.AddEdge(0, 3, 5, 10);
            pd.AddEdge(0, 1, 10, 1);
            pd.AddEdge(1, 2, 10, 2);
            pd.AddEdge(2, 3, 10, 1);

            var result = pd.ComputeMinCostMaxFlow(0, 3);
            Debug.Assert(result.MaxFlow == 15, $"Expected max flow 15, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 90, $"Expected min cost 90, got {result.MinCost}");
            Console.WriteLine($"PASSED (MaxFlow = {result.MaxFlow}, MinCost = ${result.MinCost})");
        }

        private static void Test3_ReverseEdgeFlowRefundVerification()
        {
            Console.Write("[Test 3] Reverse Edge Flow Refund Verification... ");
            var pd = new PrimalDualMcmfEngine(4);
            pd.AddEdge(0, 1, 10, 1);
            pd.AddEdge(0, 2, 10, 10);
            pd.AddEdge(1, 2, 10, 1);
            pd.AddEdge(1, 3, 10, 10);
            pd.AddEdge(2, 3, 10, 1);

            var result = pd.ComputeMinCostMaxFlow(0, 3);
            Debug.Assert(result.MaxFlow == 20, $"Expected max flow 20, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 220, $"Expected min cost 220, got {result.MinCost}");
            Console.WriteLine($"PASSED (Flow Refunded via Potentials, MinCost = ${result.MinCost})");
        }

        private static void Test4_TargetFlowConstraintEnforcement()
        {
            Console.Write("[Test 4] Target Flow Parameter Enforcement (Flow Slicing)... ");
            var pd = new PrimalDualMcmfEngine(4);
            pd.AddEdge(0, 1, 10, 2);
            pd.AddEdge(1, 3, 10, 3);
            pd.AddEdge(0, 2, 10, 4);
            pd.AddEdge(2, 3, 10, 6);

            var result = pd.ComputeMinCostFlowWithTarget(0, 3, 6);
            Debug.Assert(result.MaxFlow == 6, $"Expected flow 6, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 30, $"Expected cost 30, got {result.MinCost}");
            Console.WriteLine($"PASSED (Achieved Target {result.MaxFlow} at Cost ${result.MinCost})");
        }

        private static void Test5_MinimumCostBipartiteAssignment()
        {
            Console.Write("[Test 5] Minimum-Cost Bipartite Assignment Benchmark... ");
            var pd = new PrimalDualMcmfEngine(8);
            for (int w = 1; w <= 3; w++) pd.AddEdge(0, w, 1, 0);
            for (int t = 4; t <= 6; t++) pd.AddEdge(t, 7, 1, 0);

            pd.AddEdge(1, 4, 1, 9);
            pd.AddEdge(1, 5, 1, 2);
            pd.AddEdge(1, 6, 1, 7);

            pd.AddEdge(2, 4, 1, 6);
            pd.AddEdge(2, 5, 1, 4);
            pd.AddEdge(2, 6, 1, 3);

            pd.AddEdge(3, 4, 1, 5);
            pd.AddEdge(3, 5, 1, 8);
            pd.AddEdge(3, 6, 1, 1);

            var result = pd.ComputeMinCostMaxFlow(0, 7);
            Debug.Assert(result.MaxFlow == 3, $"Expected matching 3, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 9, $"Expected min cost 9, got {result.MinCost}");
            Console.WriteLine($"PASSED (Optimal Assignment Cost = ${result.MinCost})");
        }

        private static void Test6_InitialNegativeEdgeWithSpfaInitialization()
        {
            Console.Write("[Test 6] Initial Negative Edge Handling via SPFA Initialization... ");
            // S=0, A=1, T=2
            // 0 -> 1: cap 5, cost -2 (Negative initial edge)
            // 1 -> 2: cap 5, cost 10
            // 0 -> 2: cap 5, cost 12
            var pd = new PrimalDualMcmfEngine(3);
            pd.AddEdge(0, 1, 5, -2);
            pd.AddEdge(1, 2, 5, 10);
            pd.AddEdge(0, 2, 5, 12);

            var result = pd.ComputeMinCostMaxFlow(0, 2);
            // Path 1: 0 -> 1 -> 2: cap 5, cost = -2 + 10 = 8. (5 * 8 = 40)
            // Path 2: 0 -> 2: cap 5, cost = 12. (5 * 12 = 60)
            // Total Flow = 10, Total Cost = 40 + 60 = 100
            Debug.Assert(result.MaxFlow == 10, $"Expected max flow 10, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 100, $"Expected min cost 100, got {result.MinCost}");
            Console.WriteLine($"PASSED (Negative Initial Edge Handled, MinCost = ${result.MinCost})");
        }

        private static void Test7_DisconnectedSinkAndZeroCapacities()
        {
            Console.Write("[Test 7] Disconnected Sink and Zero Capacity Links... ");
            var pd = new PrimalDualMcmfEngine(4);
            pd.AddEdge(0, 1, 10, 5);
            pd.AddEdge(2, 3, 10, 5);

            var result = pd.ComputeMinCostMaxFlow(0, 3);
            Debug.Assert(result.MaxFlow == 0, $"Expected flow 0, got {result.MaxFlow}");
            Debug.Assert(result.MinCost == 0, $"Expected cost 0, got {result.MinCost}");
            Console.WriteLine("PASSED");
        }
    }
}
```

---

## 🔬 3. ANALYZE: Mathematical & Systems Complexity

### 📊 Asymptotic Complexity Comparison

| Algorithm Phase | Successive Shortest Path (SPFA) | Primal-Dual (Dijkstra + Johnson) |
| :--- | :--- | :--- |
| **Shortest Path Engine** | SPFA (Bellman-Ford variant) | Dijkstra with Binary Heap Priority Queue |
| **Time per Augmentation** | $\mathcal{O}(V \cdot E)$ worst-case | $\mathcal{O}(E \log V)$ guaranteed |
| **Total Runtime ($F$ units flow)** | $\mathcal{O}(F \cdot V E)$ | $\mathbf{\mathcal{O}(F \cdot E \log V)}$ |
| **Initial Potential Cost** | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ (or $\mathcal{O}(V E)$ once if initial $w < 0$) |
| **Algorithmic Stability** | Pathological worst-cases can timeout | Rock-solid logarithmic heap bounds |

---

### 💻 Hardware & Systems Execution Profile

| Optimization Dimension | Production Implementation Rationale |
| :--- | :--- |
| **PriorityQueue Cache Locality** | .NET 8's `PriorityQueue<int, long>` stores parallel array buffers for elements and priorities, minimizing cache misses during heap sift-up and sift-down operations. |
| **Reduced Cost Registers** | In the Dijkstra relaxation loop, `reducedCost = cost[e] + pot[u] - pot[v]` is evaluated in CPU registers before memory writes, ensuring maximum instruction-level parallelism (ILP). |
| **SIMD-Vectorized Potential Update** | The loop updating $\pi(u) \leftarrow \pi(u) + d(u)$ iterates across contiguous 64-bit vectors, auto-vectorized by RyuJIT into 256-bit AVX2 SIMD addition instructions. |
| **Single-Cycle Flow Cancellation** | Reverse edge flow updates use `edge ^ 1`, generating branchless x86 `xor` machine instructions without pointer chasing or heap allocations. |

---

## 🎬 4. DEMONSTRATE: Canonical Problem Walkthroughs

### 🔍 Comprehensive Execution Trace: Diamond Cost Network

Let us trace Primal-Dual MCMF on the canonical 4-node network from Source $S = 0$ to Sink $T = 3$:
- Edges:
  - $0 \to 1$: cap 10, cost 2
  - $0 \to 2$: cap 10, cost 5
  - $1 \to 3$: cap 10, cost 3
  - $2 \to 3$: cap 10, cost 1
  - $1 \to 2$: cap 5, cost 1

---

### 📍 Round 1: Initial Potentials $\pi = [0, 0, 0, 0]$

Reduced costs equal original costs ($w_\pi(u, v) = w(u, v) \ge 0$).
1. **Dijkstra Search from 0:**
   - $d[0] = 0$.
   - Relax from 0: $d[1] = 0 + 2 = 2, d[2] = 0 + 5 = 5$.
   - Relax from 1: $d[2] = \min(5, 2 + 1) = \mathbf{3}$ (via edge $1 \to 2$!), $d[3] = 2 + 3 = 5$.
   - Relax from 2: $d[3] = \min(5, 3 + 1) = \mathbf{4}$ (via edge $2 \to 3$!).
   - Shortest path: $0 \to 1 \to 2 \to 3$.
   - $d = [0, 2, 3, 4]$.
2. **Update Potentials:**
   - $\pi = \pi + d = [0 + 0, 0 + 2, 0 + 3, 0 + 4] = \mathbf{[0, 2, 3, 4]}$.
3. **Augment Flow:**
   - Bottleneck capacity along $0 \to 1 \to 2 \to 3$: $\Delta_1 = \min(10, 5, 10) = \mathbf{5}$ (edge $1 \to 2$ saturated!).
   - Pushed: 5 units.
   - Cost: $5 \times \pi[3] = 5 \times 4 = \mathbf{\$20}$.
   - Total Flow = 5, Total Cost = $20.

---

### 📍 Round 2: Potentials $\pi = [0, 2, 3, 4]$

Evaluate reduced costs on residual edges:
- $w_\pi(0, 1) = 2 + 0 - 2 = \mathbf{0}$.
- $w_\pi(0, 2) = 5 + 0 - 3 = \mathbf{2}$.
- $w_\pi(1, 3) = 3 + 2 - 4 = \mathbf{1}$.
- $w_\pi(2, 3) = 1 + 3 - 4 = \mathbf{0}$.
- Reverse edge $2 \to 1$: $w_f(2, 1) = -1 \implies w_\pi(2, 1) = -1 + 3 - 2 = \mathbf{0} \ge 0$!

1. **Dijkstra Search from 0:**
   - $d[0] = 0$.
   - Relax from 0: $d[1] = 0 + 0 = 0, d[2] = 0 + 2 = 2$.
   - Relax from 1: $d[3] = 0 + 1 = 1$. (Edge $1 \to 2$ is saturated, cannot use).
   - Relax from 2: $d[1] = \min(0, 2 + 0) = 0, d[3] = \min(1, 2 + 0) = 1$.
   - Shortest path to 3: $0 \to 1 \to 3$ (length $d[3] = 1$).
   - $d = [0, 0, 1, 1]$.
2. **Update Potentials:**
   - $\pi = \pi + d = [0 + 0, 2 + 0, 3 + 1, 4 + 1] = \mathbf{[0, 2, 4, 5]}$.
3. **Augment Flow:**
   - Bottleneck along $0 \to 1 \to 3$: $\Delta_2 = \min(r(0, 1), r(1, 3)) = \min(5, 10) = \mathbf{5}$ (edge $0 \to 1$ saturated!).
   - Pushed: 5 units.
   - Cost: $5 \times \pi[3] = 5 \times 5 = \mathbf{\$25}$.
   - Total Flow = $5 + 5 = 10$, Total Cost = $20 + 25 = \mathbf{\$45}$.

---

### 📍 Round 3: Potentials $\pi = [0, 2, 4, 5]$

1. **Dijkstra Search from 0:**
   - $0 \to 1$ is saturated.
   - Only path from 0 is $0 \to 2 \to 3$:
     - $w_\pi(0, 2) = 5 + 0 - 4 = 1$.
     - $w_\pi(2, 3) = 1 + 4 - 5 = 0$.
     - Path reduced cost: $1 + 0 = 1$.
   - Shortest path: $0 \to 2 \to 3$.
   - $d = [0, 1, 1, 1]$.
2. **Update Potentials:**
   - $\pi = [0, 3, 5, 6]$.
3. **Augment Flow:**
   - Bottleneck along $0 \to 2 \to 3$: $\Delta_3 = \min(10, 5) = \mathbf{5}$ (edge $2 \to 3$ saturated!).
   - Pushed: 5 units.
   - Cost: $5 \times \pi[3] = 5 \times 6 = \mathbf{\$30}$.
   - Total Flow = $10 + 5 = 15$, Total Cost = $45 + 30 = \mathbf{\$75}$.

---

### 📍 Round 4: Potentials $\pi = [0, 3, 5, 6]$ (Reverse Edge Refund)

1. **Dijkstra Search from 0:**
   - From 0: only edge with residual capacity is $0 \to 2$ ($r = 5$).
     - $w_\pi(0, 2) = 5 + 0 - 5 = 0$.
   - From 2: edge $2 \to 3$ is saturated.
     - Reverse edge $2 \to 1$ has residual capacity 5!
     - $w_\pi(2, 1) = -1 + 5 - 3 = \mathbf{1} \ge 0$!
   - From 1: edge $1 \to 3$ has $r = 5$.
     - $w_\pi(1, 3) = 3 + 3 - 6 = 0$.
   - Path: $0 \to 2 \to 1 \to 3$.
   - Reduced distance: $0 + 1 + 0 = \mathbf{1}$.
   - $d = [0, 1, 0, 1]$.
2. **Update Potentials:**
   - $\pi = [0 + 0, 3 + 1, 5 + 0, 6 + 1] = \mathbf{[0, 4, 5, 7]}$.
3. **Augment Flow:**
   - Bottleneck: $\Delta_4 = \min(5, 5, 5) = \mathbf{5}$.
   - Pushed: 5 units.
   - Cost: $5 \times \pi[3] = 5 \times 7 = \mathbf{\$35}$.
   - Forward flow on $0 \to 2$ becomes 10 (**saturated!**).
   - Flow on $1 \to 2$ cancelled to 0 (**refunded!**).
   - Forward flow on $1 \to 3$ becomes 10 (**saturated!**).
   - Total Flow = $15 + 5 = \mathbf{20}$.
   - Total Cost = $75 + 35 = \mathbf{\$110}$.

---

### 📍 Round 5: Termination

Dijkstra finds sink 3 unreachable ($d[3] = \infty$).
$$\mathbf{Maximum\ Flow} = 20 \quad \mid \quad \mathbf{Minimum\ Cost} = \$110$$

---

## 🏋️ 5. PRACTICE: Guided Exercises & Problem Set

### 🧩 Problem 1: High-Throughput Primal-Dual MCMF on Dense Telecommunication Links
**Context:** A telecommunications spine router must allocate 10,000 circuits across 50 regional nodes with 500 fiber links. Each link has financial transit tariffs and bandwidth constraints.
- **Task:** Implement `PrimalDualMcmfEngine` and benchmark performance against SPFA on $F = 10,000$ augmentations, verifying sub-100 millisecond execution.

---

### 🧩 Problem 2: Optimal Transportation Problem with Multi-Commodity Demands
**Context:** A logistics hub must transport freight from 5 manufacturing plants to 8 retail distribution centers with specific shipping quotes per freight container.
- **Task:** Formulate the problem as a bipartite MCMF network, apply Johnson's potentials, and verify that the computed shipping plan minimizes aggregate transportation expenditure.

---

### 🧩 Problem 3: CDN Content Caching Cost Steering with Latency Penalties
**Context:** A streaming service routes user video chunk requests to edge cache POPs. Each edge POP has fixed server capacity and per-gigabyte egress costs.
- **Task:** Apply the target-flow parameter `ComputeMinCostFlowWithTarget(s, t, targetGbps)` to determine the cheapest cache allocation satisfying peak live-stream demand.

---

## 🔗 6. CONNECT: The Pattern Decision Bridge

### 🗺️ Algorithmic Decision Matrix

| Algorithmic Engine | Traversal Paradigm | Per-Round Cost | Overall Runtime | Best Production Use Case |
| :--- | :--- | :--- | :--- | :--- |
| **Dinic's Algorithm** | Layered DAG BFS/DFS | N/A | $\mathcal{O}(V^2 E)$ | Pure unweighted throughput; unweighted bipartite matching. |
| **Push-Relabel (HLPP)** | Local Height Gradients | N/A | $\mathcal{O}(V^2 \sqrt{E})$ | Dense graphs, Computer Vision image segmentation. |
| **SSP (SPFA)** | FIFO Queue Relaxation | $\mathcal{O}(V \cdot E)$ | $\mathcal{O}(F \cdot V E)$ | Small flow values ($F \le 500$), simple classroom prototypes. |
| **Primal-Dual (Dijkstra + Potentials)** | PriorityQueue Min-Heap | $\mathcal{O}(E \log V)$ | $\mathbf{\mathcal{O}(F \cdot E \log V)}$ | 🚀 **Universal Standard for Large-Scale Minimum-Cost Flow.** |
| **Hungarian Algorithm** | Dual Potentials & Slack | $\mathcal{O}(V)$ slack scans | $\mathcal{O}(V^3)$ | Complete bipartite assignment with dense cost matrices. |

---

### 🌐 Enterprise Systems Architecture Applications

```
+-------------------------------------------------------------------------------+
|                    Primal-Dual MCMF in Production Systems                     |
|                                                                               |
|  [Cloud Inter-Region Traffic Arbitrage]   [Automated Financial FX Clearing]   |
|   - Compute min-cost route for petabytes  - Multilateral payment netting      |
|   - Dynamic bandwidth link reweighting    - Currency conversion fee minimizer |
|   - Predictable O(F · E log V) latency    - Zero-allocation heap updates      |
+-------------------------------------------------------------------------------+
```

1. **Cloud Inter-Region Traffic Arbitrage:**
   Hyperscale enterprises lease dark fiber capacity alongside on-demand cloud transit. Primal-Dual MCMF dynamically routes petabytes of cross-region telemetry over the cheapest path, recalculating potentials across thousands of flow slices in sub-second intervals to minimize transit bills.
2. **Automated Financial Clearing Houses:**
   International payment networks (e.g., SWIFT, CLS) process millions of currency conversions daily. Modeling currency exchange rates and bank liquidity buffers as an MCMF network allows Primal-Dual engines to clear multi-billion dollar debt cycles at minimal conversion fees.

---

## 🎯 7. Daily Checkpoint Questions

### Diagnostic Self-Assessment

1. **Question:** Explain how Johnson's potential reweighting transforms negative residual costs into non-negative reduced costs, and prove why this preserves shortest path optimality.
   - *Answer:* For each vertex $u$, a dual potential $\pi(u)$ is assigned. The **reduced cost** of a directed edge $(u, v)$ is defined as $w_\pi(u, v) = w(u, v) + \pi(u) - \pi(v)$.
     - **Non-negativity:** When $\pi(u)$ equals shortest path distances, by the triangle inequality, $\text{dist}[v] \le \text{dist}[u] + w(u, v) \iff w(u, v) + \pi(u) - \pi(v) \ge 0$.
     - **Optimality Preservation:** For any path $P$ from $s$ to $t$, the sum of reduced costs telescopes: $\sum (w(v_i, v_{i+1}) + \pi(v_i) - \pi(v_{i+1})) = \text{Cost}(P) + \pi(s) - \pi(t)$. Because $\pi(s) - \pi(t)$ depends strictly on the fixed endpoints $s$ and $t$, the reduced cost of every $s$-$t$ path is offset by the exact same constant. Therefore, a path minimizes reduced costs if and only if it minimizes original costs.

2. **Question:** Why does updating potentials via $\pi_{\text{new}}(u) = \pi_{\text{old}}(u) + d(u)$ guarantee that newly created reverse residual edges have non-negative reduced costs?
   - *Answer:* For any forward edge $(u, v)$ on the shortest augmenting path $P$, Dijkstra achieves exact equality: $d(v) = d(u) + w_{\pi_{\text{old}}}(u, v)$. Substituting $w_{\pi_{\text{old}}}$ yields $w(u, v) + (\pi_{\text{old}}(u) + d(u)) - (\pi_{\text{old}}(v) + d(v)) = 0$, meaning $w_{\pi_{\text{new}}}(u, v) = 0$. The newly introduced reverse residual edge $(v, u)$ has raw cost $w(v, u) = -w(u, v)$. Its reduced cost under $\pi_{\text{new}}$ is $w_{\pi_{\text{new}}}(v, u) = -w(u, v) + \pi_{\text{new}}(v) - \pi_{\text{new}}(u) = -w_{\pi_{\text{new}}}(u, v) = -0 = 0 \ge 0$. Thus, all newly created reverse edges have reduced cost exactly 0, preserving non-negativity.

3. **Question:** In the Primal-Dual algorithm, how is the true physical unit cost of an augmenting path recovered from the dual potentials?
   - *Answer:* From the telescoping identity, the reduced distance to the sink satisfies $d(t) = \text{Cost}(P) + \pi_{\text{old}}(s) - \pi_{\text{old}}(t)$. Rearranging gives $\text{Cost}(P) = d(t) + \pi_{\text{old}}(t) - \pi_{\text{old}}(s)$. Since $\pi_{\text{new}}(t) = \pi_{\text{old}}(t) + d(t)$ and $\pi_{\text{new}}(s) = \pi_{\text{old}}(s) + d(s) = \pi_{\text{old}}(s) + 0$, this simplifies to $\text{Cost}(P) = \pi_{\text{new}}(t) - \pi_{\text{new}}(s)$. If source potential is normalized to $\pi(s) = 0$, the true unit cost of the augmenting path is identically equal to the updated potential of the sink: $\text{Cost}(P) = \pi_{\text{new}}(t)$.

4. **Question:** What should an implementation do if the original input graph contains negative edge costs before any flow has been pushed?
   - *Answer:* If the initial graph contains negative raw edge costs ($w(u, v) < 0$), potentials cannot be initialized to $\pi = 0$ (since reduced costs would equal raw negative costs). The engine executes a **single initial SPFA pass** from the source $s$ on the zero-flow network to compute initial shortest distances, setting $\pi_0(u) = \text{dist}_{\text{SPFA}}(s, u)$. This initial pass ensures that all initial reduced costs satisfy $w_{\pi_0}(u, v) \ge 0$. For all subsequent augmentation rounds, fast $\mathcal{O}(E \log V)$ Dijkstra is used exclusively.

5. **Question:** Why is Primal-Dual MCMF preferred over Successive Shortest Path (SPFA) in latency-critical production microservices?
   - *Answer:* SPFA has an unpredictable worst-case time complexity of $\mathcal{O}(V \cdot E)$ per augmentation round, and pathological graph inputs can cause the relaxation queue to blow up, leading to high latency spikes and timeouts. Primal-Dual MCMF guarantees a deterministic $\mathcal{O}(E \log V)$ bound per round using a binary min-heap. This predictability eliminates tail-latency degradation, avoids queue thrashing, and guarantees sub-millisecond execution times.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 401 (Week 58)` |
| **Title** | Week 58 — Day 401: Primal-Dual MCMF with Dijkstra & Johnson's Potentials |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 58 Minimum Cost Maximum Flow Circulation |
| **Direct Prerequisite** | [day-400-minimum-cost-maximum-flow-mcmf-foundations-cost](day-400-minimum-cost-maximum-flow-mcmf-foundations-cost.md) |
| **Primary Concrete Artifacts** | `PrimalDualMcmfResult`, `PrimalDualMcmfEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `PrimalDualMcmfResult`, `PrimalDualMcmfEngine`.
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
| **Baseline Comparison** | Benchmark custom `PrimalDualMcmfResult`, `PrimalDualMcmfEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
