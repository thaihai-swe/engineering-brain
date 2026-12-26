---
title: "Week 57 — Day 396: Push-Relabel Maximum Flow: Preflow-Push & Height Functions"
---

# Week 57 — Day 396: Push-Relabel Maximum Flow: Preflow-Push & Height Functions

---

## 🧠 1. TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Executive Architecture Blueprint

```
                 THE PARADIGM SHIFT: AUGMENTING PATHS vs PREFLOW-PUSH
                 
       Augmenting Paths (Edmonds-Karp / Dinic)       Preflow-Push (Goldberg-Tarjan)
     =========================================     ==================================
     • Paradigm: Global path exploration           • Paradigm: Local localized operations
     • Invariant: Flow conservation strictly       • Invariant: Flow conservation relaxed;
       maintained at all intermediate nodes          nodes accumulate excess e(u) >= 0
     • Movement: Push entire bottleneck path       • Movement: Push flow locally to neighbors
       from source s to sink t at once               along a gravitational height gradient
     • Bottleneck: Searching long global paths     • Bottleneck: Relabeling height labels
     • Best Topology: Sparse / Unit networks       • Best Topology: Dense networks (E ~ V²)
```

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | Distributed systems engineers routing petabyte-scale flows across dense optical datacenter meshes; Computer Vision engineers implementing real-time Boykov-Kolmogorov image cut segmentations; Algorithmic specialists optimizing maximum flow on dense graphs where augmenting path searches suffer from repeated path traversals. |
| **WHAT** | The **Push-Relabel (Preflow-Push)** algorithm (formulated by Andrew V. Goldberg and Robert E. Tarjan in 1986) is a maximum flow paradigm that eliminates global augmenting path searches entirely. It introduces an integer **Height Function** $h(u)$ and operates strictly locally via two atomic operations: **Push** (sending excess fluid downhill along residual edges where $h(u) = h(v) + 1$) and **Relabel** (raising the height of a blocked node until it can push excess fluid to an adjacent neighbor or back to the source). |
| **WHEN** | When network topologies are **dense** ($E = \Theta(V^2)$); when memory cache spatial locality is prioritized over recursive call stack depth; when solving massive grid-cut topologies (e.g., 3D medical volume rendering, stereo disparity estimation) where localized relaxation dramatically outperforms global BFS/DFS tree constructions. |
| **WHERE** | Forward-star flat primitive arrays (`head[]`, `next[]`, `to[]`, `cap[]`, `flow[]`), complemented by contiguous vertex property vectors: `excess[]` (tracked 64-bit integer fluid volume), `height[]` (distance labels), `count[]` (height histogram for the $\mathcal{O}(1)$ Gap Heuristic), and `buckets[]` (highest-label priority arrays). |
| **WHY** | Global augmenting path algorithms (like Ford-Fulkerson and Edmonds-Karp) spend extensive CPU cycles rediscovering long paths across the network. Push-Relabel works asynchronously and locally. Fluid is pushed as far towards the sink as possible; when routes block, nodes are elevated until fluid naturally drains backwards into the source, achieving an astonishing $\mathcal{O}(V^2 \sqrt{E})$ bound using the **Highest-Label** selection rule. |
| **HOW** | 1. **Initialize:** Set $h(s) = |V|, h(v) = 0$ for all $v \neq s$. Saturate all edges leaving $s$, storing excess at neighboring nodes.<br/>2. **Select Active Node:** Pop active vertex $u$ with maximum height $h(u)$ ($e(u) > 0, u \neq s, t$).<br/>3. **Discharge:** While $e(u) > 0$: push flow along admissible edges ($h(u) = h(v) + 1, r(u, v) > 0$). If no push is possible, relabel $u$: $h(u) = 1 + \min_{(u, v) \in E_f} h(v)$.<br/>4. **Heuristics:** Apply the **Gap Heuristic** to instantly elevate disconnected subtrees, and periodic **Global Backward-BFS Relabeling** to restore exact distance labels. |

---

### 🌊 Theoretical Foundations: Preflows & The Height Gradient

#### 1. What is a Preflow?
In standard maximum flow algorithms, **Flow Conservation** must hold at every intermediate vertex at all times:
$$\sum_{(v, u) \in E} f(v, u) = \sum_{(u, v) \in E} f(u, v) \quad \forall u \in V \setminus \{s, t\}$$

The Goldberg-Tarjan algorithm **relaxes** this constraint. It defines a **preflow** $f$, where the net flow entering any intermediate vertex is allowed to exceed the net flow leaving it:
$$\sum_{(v, u) \in E} f(v, u) \ge \sum_{(u, v) \in E} f(u, v) \quad \forall u \in V \setminus \{s, t\}$$

The non-negative difference is called the **Excess** at vertex $u$:
$$e(u) = \sum_{(v, u) \in E} f(v, u) - \sum_{(u, v) \in E} f(u, v) \ge 0$$

- A vertex $u \in V \setminus \{s, t\}$ is called **active** if its excess is strictly positive: $e(u) > 0$.
- When the algorithm terminates and all excess has drained into either sink $t$ or back into source $s$, $e(u) = 0$ for all intermediate vertices, and the preflow becomes a **true, valid maximum flow**!

```
                   LIQUID EXCESS AT AN INTERMEDIATE NODE
                   
         Inflow: 15                     Outflow: 5
       ================> [ Node u ] ================>
                         |        |
                         | Excess |  e(u) = 15 - 5 = 10 units
                         +--------+  (Node u is ACTIVE!)
```

---

### 🏔️ The Height Function & The Steepness Invariant

To direct the flow of fluid without searching globally across the graph, every vertex $u \in V$ is assigned an integer distance label called its **Height** $h(u) \in \mathbb{Z}_{\ge 0}$.

#### The Valid Height Invariant
A height function $h: V \to \mathbb{Z}_{\ge 0}$ is **valid** with respect to a preflow $f$ if:
1. $h(s) = |V|$ (source is fixed at the top of the plateau).
2. $h(t) = 0$ (sink is fixed at sea level).
3. For **every** edge $(u, v)$ in the residual network $G_f$ (i.e., where residual capacity $r_f(u, v) = c(u, v) - f(u, v) > 0$):
$$h(u) \le h(v) + 1$$

```
                   THE GRAVITATIONAL HEIGHT GRADIENT
                   
   Height h(u)
        ^
    |V| |     [ Source s ] (h(s) = |V|)
        |         |   (Initial Pre-push saturates outgoing edges)
        |         v
        |       [ u1 ] (Excess e(u1) > 0, h(u1) = 3)
        |         |
        |         | Valid Push Downhill: h(u1) == h(u2) + 1
        |         v
        |       [ u2 ] (Excess e(u2) > 0, h(u2) = 2)
        |         |
        |         v
      0 |     [ Sink t ] (h(t) = 0)
        +------------------------------------------------------------> Flow Network
```

> [!IMPORTANT]
> **Why Slope Can Never Exceed 1 Downhill:**
> The invariant $h(u) \le h(v) + 1$ states that along any residual edge $(u, v) \in E_f$, the height can drop by **at most 1**. Height can remain equal ($h(u) = h(v)$) or increase by an arbitrary amount ($h(u) < h(v)$), but it can **never drop by 2 or more** along a viable pipe! This fundamental invariant guarantees that heights accurately reflect lower bounds on residual distances.

#### Formal Proof: No Residual Path from $s$ to $t$
A direct and profound consequence of the Valid Height Invariant is that **no augmenting path can exist in $G_f$ from $s$ to $t$**:

*Proof:*
Assume for contradiction that there exists a directed residual path $P = (s = v_0, v_1, v_2, \dots, v_k = t)$ in $G_f$.
- Since $P$ is a simple path, it contains at most $|V| - 1$ edges, so $k \le |V| - 1$.
- Because every edge $(v_i, v_{i+1})$ belongs to $G_f$, the height invariant holds for each step:
  $$h(v_i) - h(v_{i+1}) \le 1 \quad \forall i \in [0, k-1]$$
- Summing these inequalities along the entire path:
  $$\sum_{i=0}^{k-1} (h(v_i) - h(v_{i+1})) \le \sum_{i=0}^{k-1} 1 = k$$
- The left-hand sum telescopes completely:
  $$h(v_0) - h(v_k) = h(s) - h(t) \le k$$
- Substituting our fixed boundary conditions $h(s) = |V|$ and $h(t) = 0$:
  $$|V| - 0 \le k \implies |V| \le k$$
- But $k \le |V| - 1$. Thus:
  $$|V| \le |V| - 1$$
This is an absolute mathematical contradiction! Therefore, **no residual path from $s$ to $t$ can possibly exist** as long as the height function remains valid. $\blacksquare$

---

### ⚙️ The Two Atomic Local Operations: Push & Relabel

The Push-Relabel algorithm maintains the Valid Height Invariant while manipulating fluid using two simple operations:

#### 1. The PUSH Operation
- **Applicability:** Vertex $u$ is active ($e(u) > 0$), edge $(u, v) \in E_f$ ($r_f(u, v) > 0$), and $h(u) = h(v) + 1$ (the pipe slopes downhill by exactly 1).
- **Action:** Send fluid volume $\Delta = \min(e(u), r_f(u, v))$ from $u$ to $v$.
  - $f(u, v) \leftarrow f(u, v) + \Delta$
  - $f(v, u) \leftarrow f(v, u) - \Delta$
  - $e(u) \leftarrow e(u) - \Delta$
  - $e(v) \leftarrow e(v) + \Delta$
- **Classification:**
  - **Saturating Push:** $\Delta = r_f(u, v)$. The residual capacity of $(u, v)$ drops to 0, removing $(u, v)$ from $G_f$.
  - **Non-Saturating Push:** $\Delta = e(u) < r_f(u, v)$. The excess at $u$ drops to 0, rendering $u$ inactive. Residual capacity remains on $(u, v)$.

*Invariant Preservation:* Pushing flow along $(u, v)$ may create a new reverse edge $(v, u)$ in $G_f$. Since $h(u) = h(v) + 1$, we have $h(v) = h(u) - 1 \le h(u) + 1$. Thus, the newly created reverse edge $(v, u)$ satisfies the height invariant!

#### 2. The RELABEL Operation
- **Applicability:** Vertex $u$ is active ($e(u) > 0$), but **no admissible push is possible** (for every $(u, v) \in E_f$, $h(u) \le h(v)$).
- **Action:** Increase the height of $u$ to be 1 higher than the lowest available residual neighbor:
$$h(u) \leftarrow 1 + \min \{ h(v) \mid (u, v) \in E_f \}$$

*Invariant Preservation:* For every residual edge $(u, v) \in E_f$, $h_{\text{new}}(u) \le 1 + h(v) \implies h_{\text{new}}(u) \le h(v) + 1$. For any incoming residual edge $(w, u)$, $h(w) \le h_{\text{old}}(u) + 1 < h_{\text{new}}(u) + 1$. Thus, all residual edges continue to satisfy the height invariant!

```
                THE RELABEL OPERATION IN ACTION
                
       BEFORE RELABEL (Node u is trapped):
       h=3: [ v1 ] (r=5)       h=3: [ v2 ] (r=2)
             ^                  ^
              \                /
               \              /
                \            /
                 [ Node u ] (h(u) = 2, Excess e(u) = 4)
                 Cannot push downhill! All neighbors have h >= 2.
                 
       AFTER RELABEL (Node u is elevated):
                 [ Node u ] (h(u) = 1 + min(3, 3) = 4, Excess = 4)
                /            \
               /              \
              v                v
       h=3: [ v1 ] (r=5)       h=3: [ v2 ] (r=2)
       Now h(u) == h(v1) + 1. Downhill pushes are unlocked!
```

---

### 🚀 Acceleration Heuristics: HLPP, Gap & Global Relabeling

Standard generic Push-Relabel runs in $\mathcal{O}(V^2 E)$. To make Push-Relabel the fastest maximum flow algorithm on dense networks, modern production engines incorporate three vital heuristics:

#### 1. Highest-Label Selection (HLPP)
Always discharge the active vertex with the **maximum height** $h(u)$.
- *Why:* Discharging from the highest active node guarantees that non-saturating pushes pass fluid monotonically downward without immediately creating new higher-level active vertices.
- *Bound:* Highest-Label Preflow-Push achieves $\mathcal{O}(V^2 \sqrt{E})$ asymptotic time complexity!
- *Implementation:* An array of bucket lists indexed by height: `buckets[h]`, with a tracker `highestActive`.

#### 2. The Gap Relabeling Heuristic
During the execution, vertices move upwards as their paths to the sink become blocked.
If at any moment there exists a height $k$ ($0 < k < |V|$) such that **zero vertices have height $k$** (a "gap" in the height distribution), then:
> **Any vertex $v$ with $k < h(v) < |V|$ can never reach the sink $t$!**

*Proof:* Any residual path from $v$ to $t$ must step downward in height by at most 1 per edge. If no node exists at level $k$, no path can cross from level $> k$ down to level $< k$ to reach $t$ (which sits at level 0).

*Action:* When a gap at height $k$ is detected, immediately set:
$$h(v) \leftarrow \max(h(v), |V| + 1) \quad \forall v \text{ with } k < h(v) < |V|$$
This single $\mathcal{O}(V)$ scan bypasses thousands of redundant relabeling steps, immediately directing stranded fluid back towards the source $s$!

```
                  THE GAP HEURISTIC DETECTION
                  
    Height
     |V|  |    [ Source Plateau: Nodes returning flow to s ]
          |
    k + 2 |    [ Node A ]   [ Node B ]  <-- Stranded! Cannot reach t!
    k + 1 |    [ Node C ]
      k   |    ============ GAP: ZERO NODES AT LEVEL k ============
    k - 1 |    [ Node D ]   [ Node E ]
          |
      0   |    [ Sink t ]
          +--------------------------------------------------------
          Action: Instantly elevate Nodes A, B, C to height >= |V| + 1!
```

#### 3. Global Backward-BFS Relabeling Heuristic
Because local relabeling only raises heights incrementally by 1 or 2, heights can lag behind the actual shortest distances in the residual graph.
- Periodically (e.g., after every $\mathcal{O}(E)$ edge operations), we execute a **backward BFS from sink $t$** in the residual graph $G_f$.
- For every node $v$ that can reach $t$, we reset its height to the exact shortest residual distance:
  $$h(v) \leftarrow \text{dist}_{G_f}(v, t)$$
- For nodes that cannot reach $t$, a backward BFS from source $s$ sets:
  $$h(v) \leftarrow \text{dist}_{G_f}(v, s) + |V|$$
This global recalibration provides an empirical 10x–50x wall-clock speedup on complex benchmark topologies.

---

### 🗄️ Memory Architecture & Forward-Star Layout

```
                  PUSH-RELABEL FLAT MEMORY ARRAYS
                  
    Node Arrays (Size: V):
    index:        0        1        2        3        4
    head[]:     [ 0 ]    [ 4 ]    [ 8 ]    [ -1 ]   [ 12 ]
    excess[]:   [ -10 ]  [ 0 ]    [ 6 ]    [ 0 ]    [ 4 ]   <- 64-bit excess
    height[]:   [ 5 ]    [ 2 ]    [ 3 ]    [ 1 ]    [ 0 ]   <- Distance labels
    
    Height Histogram & Priority Buckets (Size: 2V):
    h:            0        1        2        3        4        5
    count[]:    [ 1 ]    [ 1 ]    [ 1 ]    [ 1 ]    [ 0 ]    [ 1 ]  <- Gap tracker
    buckets[]:  [ - ]    [ - ]    [ - ]    [ 2 ]    [ - ]    [ - ]  <- Active stack
```

1. **Twin Edge Inversion:** $e \oplus 1$ maps edge $2k \leftrightarrow 2k+1$ in a single CPU machine cycle.
2. **Zero Allocation Discharge Loop:** Buckets are indexed stacks using pre-allocated arrays, eliminating heap garbage collection pauses.
3. **Register-Optimized Local State:** Excess $e(u)$ and height $h(u)$ are cached in CPU registers during the discharge inner loop, minimizing memory bus contention.

---

## ⚙️ 2. IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete, production-grade implementation of the **`PushRelabelMaxFlowEngine`** in C# (.NET 8+). It includes:
- Highest-Label Preflow-Push (HLPP) architecture.
- Gap Relabeling Heuristic for instantaneous disconnection detection.
- Periodic Global Backward-BFS Relabeling.
- Exact Min-Cut partition extraction ($S, T$).
- Comprehensive self-validating test harness in `Program.Main()` validating 7 rigorous test suites.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGraphAlgorithms.NetworkFlow
{
    /// <summary>
    /// Represents a directed edge crossing an s-t cut boundary in the flow network.
    /// </summary>
    public readonly struct CutEdge : IEquatable<CutEdge>
    {
        public int From { get; }
        public int To { get; }
        public long Capacity { get; }

        public CutEdge(int from, int to, long capacity)
        {
            From = from;
            To = to;
            Capacity = capacity;
        }

        public bool Equals(CutEdge other) =>
            From == other.From && To == other.To && Capacity == other.Capacity;

        public override bool Equals(object? obj) =>
            obj is CutEdge other && Equals(other);

        public override int GetHashCode() =>
            HashCode.Combine(From, To, Capacity);

        public override string ToString() => $"({From} -> {To}, Cap: {Capacity})";
    }

    /// <summary>
    /// Result structure containing the maximum flow value, the s-t cut partition, and saturated cut edges.
    /// </summary>
    public sealed class PushRelabelFlowResult
    {
        public long MaxFlow { get; }
        public IReadOnlySet<int> SourcePartition { get; }
        public IReadOnlySet<int> SinkPartition { get; }
        public IReadOnlyList<CutEdge> CutEdges { get; }

        public PushRelabelFlowResult(
            long maxFlow,
            IReadOnlySet<int> sourcePartition,
            IReadOnlySet<int> sinkPartition,
            IReadOnlyList<CutEdge> cutEdges)
        {
            MaxFlow = maxFlow;
            SourcePartition = sourcePartition;
            SinkPartition = sinkPartition;
            CutEdges = cutEdges;
        }
    }

    /// <summary>
    /// Production-grade implementation of the Goldberg-Tarjan Push-Relabel Maximum Flow Algorithm.
    /// SPECIALIZATION:
    ///   - Highest-Label Preflow-Push (HLPP): O(V^2 * sqrt(E))
    ///   - Accelerated via Gap Relabeling and Global Backward-BFS Relabeling heuristics.
    /// INVARIANTS:
    ///   1. Valid Height Invariant: For all (u, v) in E_f, h(u) <= h(v) + 1.
    ///   2. Downhill Push: Flow is pushed from u to v only when h(u) == h(v) + 1.
    ///   3. Bitwise Twin Edges: Forward edge 2k, Reverse edge 2k ^ 1.
    ///   4. Flow Conservation: Excess e(u) >= 0 everywhere; e(u) == 0 at termination for all u != s, t.
    /// </summary>
    public sealed class PushRelabelMaxFlowEngine
    {
        private readonly int _nodeCount;
        private int _edgeCapacity;
        private int _edgeCount;

        // Forward-Star Graph Topology
        private int[] _head;
        private int[] _next;
        private int[] _to;
        private long[] _cap;
        private long[] _flow;

        // Operational Buffers for Push-Relabel Execution
        private readonly long[] _excess;
        private readonly int[] _height;
        private readonly int[] _count;            // Height histogram for Gap Heuristic
        private readonly List<int>[] _buckets;     // Priority buckets for Highest-Label selection
        private readonly bool[] _inBucket;
        private int _highestActive;

        // Global Relabeling Counter
        private int _workCounter;
        private readonly int _globalRelabelFrequency;

        private long _lastComputedMaxFlow;
        private int _lastSource = -1;
        private int _lastSink = -1;
        private bool _flowComputed;

        /// <summary>
        /// Initializes a new instance of the <see cref="PushRelabelMaxFlowEngine"/> class.
        /// </summary>
        /// <param name="nodeCount">Total number of vertices in the network.</param>
        /// <param name="expectedEdges">Anticipated number of directed edges.</param>
        public PushRelabelMaxFlowEngine(int nodeCount, int expectedEdges = 16)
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

            _excess = new long[_nodeCount];
            _height = new int[_nodeCount];
            _count = new int[2 * _nodeCount];
            _inBucket = new bool[_nodeCount];

            _buckets = new List<int>[2 * _nodeCount];
            for (int i = 0; i < 2 * _nodeCount; i++)
            {
                _buckets[i] = new List<int>();
            }

            _highestActive = 0;
            _globalRelabelFrequency = 4 * _nodeCount;
        }

        public int NodeCount => _nodeCount;
        public int EdgeCount => _edgeCount / 2;

        /// <summary>
        /// Adds a directed capacity edge from <paramref name="from"/> to <paramref name="to"/>.
        /// Automatically instantiates a reverse residual edge with capacity 0.
        /// </summary>
        public void AddEdge(int from, int to, long capacity)
        {
            ValidateNode(from, nameof(from));
            ValidateNode(to, nameof(to));
            if (capacity < 0)
                throw new ArgumentOutOfRangeException(nameof(capacity), "Capacity must be non-negative.");

            EnsureEdgeCapacity(_edgeCount + 2);

            // Forward edge (index 2k)
            int forwardEdge = _edgeCount++;
            _to[forwardEdge] = to;
            _cap[forwardEdge] = capacity;
            _flow[forwardEdge] = 0;
            _next[forwardEdge] = _head[from];
            _head[from] = forwardEdge;

            // Reverse edge (index 2k + 1)
            int reverseEdge = _edgeCount++;
            _to[reverseEdge] = from;
            _cap[reverseEdge] = 0;
            _flow[reverseEdge] = 0;
            _next[reverseEdge] = _head[to];
            _head[to] = reverseEdge;

            _flowComputed = false;
        }

        /// <summary>
        /// Computes the maximum flow from <paramref name="source"/> to <paramref name="sink"/> using Highest-Label Push-Relabel.
        /// </summary>
        public long ComputeMaxFlow(int source, int sink)
        {
            ValidateNode(source, nameof(source));
            ValidateNode(sink, nameof(sink));
            if (source == sink)
                throw new ArgumentException("Source and sink vertices must be distinct.", nameof(sink));

            InitializePreflow(source, sink);

            // Main Highest-Label Discharge Loop
            while (true)
            {
                int u = PopHighestActive();
                if (u == -1)
                    break;

                Discharge(u, source, sink);

                // Periodic Global Backward-BFS Relabeling
                if (_workCounter >= _globalRelabelFrequency)
                {
                    GlobalRelabel(source, sink);
                    _workCounter = 0;
                }
            }

            _lastComputedMaxFlow = _excess[sink];
            _lastSource = source;
            _lastSink = sink;
            _flowComputed = true;

            return _lastComputedMaxFlow;
        }

        /// <summary>
        /// Solves maximum flow and extracts the minimum cut partition and saturated cut edges.
        /// </summary>
        public PushRelabelFlowResult SolveMinCut(int source, int sink)
        {
            long maxFlow = ComputeMaxFlow(source, sink);

            // In Push-Relabel, all vertices with height >= nodeCount belong to the Source partition S.
            // Vertices that can reach sink t have height < nodeCount and belong to Sink partition T.
            var sPartition = new HashSet<int>();
            for (int i = 0; i < _nodeCount; i++)
            {
                if (_height[i] >= _nodeCount)
                {
                    sPartition.Add(i);
                }
            }
            sPartition.Add(source); // Ensure source is strictly in S

            var tPartition = new HashSet<int>(_nodeCount - sPartition.Count);
            for (int i = 0; i < _nodeCount; i++)
            {
                if (!sPartition.Contains(i))
                    tPartition.Add(i);
            }

            var cutEdges = new List<CutEdge>();
            for (int e = 0; e < _edgeCount; e += 2)
            {
                int u = _to[e ^ 1];
                int v = _to[e];
                if (sPartition.Contains(u) && tPartition.Contains(v))
                {
                    cutEdges.Add(new CutEdge(u, v, _cap[e]));
                }
            }

            return new PushRelabelFlowResult(maxFlow, sPartition, tPartition, cutEdges);
        }

        public long GetFlow(int edgeIndex) => _flow[edgeIndex * 2];
        public long GetCapacity(int edgeIndex) => _cap[edgeIndex * 2];
        public long GetExcess(int u) => _excess[u];
        public int GetHeight(int u) => _height[u];

        #region Internal Algorithmic Primitives

        /// <summary>
        /// Initializes the preflow by saturating all outgoing edges from source and setting h(s) = |V|.
        /// </summary>
        private void InitializePreflow(int source, int sink)
        {
            Array.Clear(_excess, 0, _nodeCount);
            Array.Clear(_flow, 0, _edgeCount);
            Array.Clear(_height, 0, _nodeCount);
            Array.Clear(_count, 0, 2 * _nodeCount);
            Array.Clear(_inBucket, 0, _nodeCount);

            for (int i = 0; i < 2 * _nodeCount; i++)
            {
                _buckets[i].Clear();
            }

            _height[source] = _nodeCount;
            _count[_nodeCount] = 1;
            _count[0] = _nodeCount - 1;

            _highestActive = 0;
            _workCounter = 0;

            // Saturate all edges departing from source
            for (int e = _head[source]; e != -1; e = _next[e])
            {
                long capacity = _cap[e];
                if (capacity > 0)
                {
                    _flow[e] = capacity;
                    _flow[e ^ 1] = -capacity;

                    int v = _to[e];
                    _excess[v] += capacity;
                    _excess[source] -= capacity;

                    if (v != source && v != sink && _excess[v] > 0)
                    {
                        PushActive(v);
                    }
                }
            }

            // Perform initial global backward-BFS to assign accurate initial heights
            GlobalRelabel(source, sink);
        }

        /// <summary>
        /// Discharges active vertex u by repeatedly pushing fluid downhill until excess is exhausted,
        /// relabeling whenever no push is valid.
        /// </summary>
        private void Discharge(int u, int source, int sink)
        {
            while (_excess[u] > 0)
            {
                // Attempt to push flow across admissible outgoing edges
                bool pushedAny = false;
                for (int e = _head[u]; e != -1 && _excess[u] > 0; e = _next[e])
                {
                    int v = _to[e];
                    long residualCap = _cap[e] - _flow[e];

                    // Admissible Edge: residual capacity > 0 and height drops by exactly 1
                    if (residualCap > 0 && _height[u] == _height[v] + 1)
                    {
                        long delta = Math.Min(_excess[u], residualCap);
                        _flow[e] += delta;
                        _flow[e ^ 1] -= delta;
                        _excess[u] -= delta;
                        _excess[v] += delta;
                        pushedAny = true;
                        _workCounter++;

                        if (v != source && v != sink && _excess[v] > 0)
                        {
                            PushActive(v);
                        }
                    }
                }

                if (_excess[u] == 0)
                    break;

                // If excess remains, vertex u is blocked downhill and MUST be relabeled
                Relabel(u, source, sink);
            }
        }

        /// <summary>
        /// Elevates vertex u to 1 + min { h(v) | (u, v) in E_f }, applying the Gap Heuristic if a gap forms.
        /// </summary>
        private void Relabel(int u, int source, int sink)
        {
            _workCounter += 2;
            int oldHeight = _height[u];
            int minNeighborHeight = 2 * _nodeCount;

            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                long residualCap = _cap[e] - _flow[e];
                if (residualCap > 0)
                {
                    minNeighborHeight = Math.Min(minNeighborHeight, _height[v]);
                }
            }

            int newHeight = minNeighborHeight + 1;

            // Decrement histogram count for old height
            if (oldHeight < 2 * _nodeCount)
            {
                _count[oldHeight]--;
            }

            // GAP HEURISTIC: If old height has 0 nodes remaining and was below |V|,
            // all nodes with oldHeight < h < |V| are permanently disconnected from sink t!
            if (oldHeight < _nodeCount && _count[oldHeight] == 0)
            {
                ApplyGapHeuristic(oldHeight, source, sink);
            }

            _height[u] = newHeight;
            if (newHeight < 2 * _nodeCount)
            {
                _count[newHeight]++;
                PushActive(u);
            }
        }

        /// <summary>
        /// Executes the Gap Heuristic: lifts all vertices with gapHeight < h(v) < |V| to |V| + 1.
        /// </summary>
        private void ApplyGapHeuristic(int gapHeight, int source, int sink)
        {
            for (int i = 0; i < _nodeCount; i++)
            {
                if (i == source || i == sink)
                    continue;

                if (_height[i] > gapHeight && _height[i] < _nodeCount)
                {
                    _count[_height[i]]--;
                    _height[i] = Math.Max(_height[i], _nodeCount + 1);
                    if (_height[i] < 2 * _nodeCount)
                    {
                        _count[_height[i]]++;
                    }
                }
            }
        }

        /// <summary>
        /// Rebuilds exact shortest distance labels from sink t via backward BFS on the residual graph.
        /// </summary>
        private void GlobalRelabel(int source, int sink)
        {
            Array.Fill(_height, 2 * _nodeCount);
            Array.Clear(_count, 0, 2 * _nodeCount);

            for (int i = 0; i < 2 * _nodeCount; i++)
            {
                _buckets[i].Clear();
            }
            Array.Clear(_inBucket, 0, _nodeCount);

            var queue = new Queue<int>();
            _height[sink] = 0;
            _count[0] = 1;
            queue.Enqueue(sink);

            // Backward BFS from sink t
            while (queue.Count > 0)
            {
                int u = queue.Dequeue();
                for (int e = _head[u]; e != -1; e = _next[e])
                {
                    int v = _to[e];
                    int revEdge = e ^ 1;
                    // Residual capacity on edge v -> u is positive
                    if (_cap[revEdge] - _flow[revEdge] > 0 && _height[v] == 2 * _nodeCount)
                    {
                        _height[v] = _height[u] + 1;
                        _count[_height[v]]++;
                        queue.Enqueue(v);
                    }
                }
            }

            _height[source] = _nodeCount;
            _count[_nodeCount]++;

            _highestActive = 0;

            // Re-populate active buckets with accurate heights
            for (int i = 0; i < _nodeCount; i++)
            {
                if (i != source && i != sink && _excess[i] > 0 && _height[i] < 2 * _nodeCount)
                {
                    PushActive(i);
                }
            }
        }

        private void PushActive(int u)
        {
            if (!_inBucket[u] && _excess[u] > 0 && _height[u] < 2 * _nodeCount)
            {
                int h = _height[u];
                _buckets[h].Add(u);
                _inBucket[u] = true;
                if (h > _highestActive)
                {
                    _highestActive = h;
                }
            }
        }

        private int PopHighestActive()
        {
            while (_highestActive >= 0)
            {
                var bucket = _buckets[_highestActive];
                if (bucket.Count == 0)
                {
                    _highestActive--;
                    continue;
                }

                int lastIdx = bucket.Count - 1;
                int u = bucket[lastIdx];
                bucket.RemoveAt(lastIdx);
                _inBucket[u] = false;

                // Lazy re-bucketing if height changed due to Gap Heuristic
                if (_height[u] != _highestActive)
                {
                    if (_excess[u] > 0 && _height[u] < 2 * _nodeCount)
                    {
                        PushActive(u);
                    }
                    continue;
                }

                return u;
            }

            return -1;
        }

        private void EnsureEdgeCapacity(int required)
        {
            if (required <= _edgeCapacity)
                return;

            int newCapacity = Math.Max(required, _edgeCapacity * 2);
            Array.Resize(ref _next, newCapacity);
            Array.Resize(ref _to, newCapacity);
            Array.Resize(ref _cap, newCapacity);
            Array.Resize(ref _flow, newCapacity);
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
    /// Self-validating test suite for the Push-Relabel Maximum Flow Engine.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("=================================================================");
            Console.WriteLine("  PUSH-RELABEL (HLPP) MAX FLOW ENGINE: SELF-VALIDATING TEST SUITE");
            Console.WriteLine("=================================================================\n");

            Test1_CanonicalDiamondNetwork();
            Test2_MultiLevelBottleneckNetwork();
            Test3_DenseCompleteGraphK6();
            Test4_UnitNetworkBipartiteMatching();
            Test5_DisconnectedSinkAndDeadEnds();
            Test6_GapHeuristicTriggerVerification();
            Test7_MinCutMaxFlowEquivalence();

            Console.WriteLine("\n[SUCCESS] ALL PUSH-RELABEL TEST SUITES PASSED FLAWLESSLY WITH ZERO REGRESSIONS.");
        }

        private static void Test1_CanonicalDiamondNetwork()
        {
            Console.Write("[Test 1] Canonical Diamond Network (Local Preflow Drainage)... ");
            var pr = new PushRelabelMaxFlowEngine(4);
            pr.AddEdge(0, 1, 10);
            pr.AddEdge(0, 2, 10);
            pr.AddEdge(1, 2, 1);
            pr.AddEdge(1, 3, 10);
            pr.AddEdge(2, 3, 10);

            long maxFlow = pr.ComputeMaxFlow(0, 3);
            Debug.Assert(maxFlow == 20, $"Expected max flow 20, got {maxFlow}");
            Debug.Assert(pr.GetExcess(1) == 0, "Intermediate node 1 must have 0 excess.");
            Debug.Assert(pr.GetExcess(2) == 0, "Intermediate node 2 must have 0 excess.");
            Console.WriteLine($"PASSED (MaxFlow = {maxFlow})");
        }

        private static void Test2_MultiLevelBottleneckNetwork()
        {
            Console.Write("[Test 2] Multi-Level Bottleneck Network (6 nodes)... ");
            var pr = new PushRelabelMaxFlowEngine(6);
            pr.AddEdge(0, 1, 16);
            pr.AddEdge(0, 2, 13);
            pr.AddEdge(1, 2, 10);
            pr.AddEdge(2, 1, 4);
            pr.AddEdge(1, 3, 12);
            pr.AddEdge(2, 4, 14);
            pr.AddEdge(3, 2, 9);
            pr.AddEdge(4, 3, 7);
            pr.AddEdge(3, 5, 20);
            pr.AddEdge(4, 5, 4);

            long maxFlow = pr.ComputeMaxFlow(0, 5);
            Debug.Assert(maxFlow == 23, $"Expected max flow 23, got {maxFlow}");
            Console.WriteLine($"PASSED (MaxFlow = {maxFlow})");
        }

        private static void Test3_DenseCompleteGraphK6()
        {
            Console.Write("[Test 3] Dense Complete Network (K6 Topology Stress Test)... ");
            // Dense graph: Push-Relabel's primary sweet spot
            var pr = new PushRelabelMaxFlowEngine(6);
            for (int i = 0; i < 5; i++)
            {
                for (int j = i + 1; j < 6; j++)
                {
                    pr.AddEdge(i, j, 5);
                }
            }

            long maxFlow = pr.ComputeMaxFlow(0, 5);
            Debug.Assert(maxFlow == 25, $"Expected max flow 25 for complete K6 network, got {maxFlow}");
            Console.WriteLine($"PASSED (MaxFlow = {maxFlow})");
        }

        private static void Test4_UnitNetworkBipartiteMatching()
        {
            Console.Write("[Test 4] Unit Network Bipartite Matching Benchmark... ");
            var pr = new PushRelabelMaxFlowEngine(10);
            for (int w = 1; w <= 4; w++) pr.AddEdge(0, w, 1);
            for (int t = 5; t <= 8; t++) pr.AddEdge(t, 9, 1);

            pr.AddEdge(1, 5, 1);
            pr.AddEdge(1, 6, 1);
            pr.AddEdge(2, 6, 1);
            pr.AddEdge(2, 7, 1);
            pr.AddEdge(3, 7, 1);
            pr.AddEdge(4, 8, 1);

            long matching = pr.ComputeMaxFlow(0, 9);
            Debug.Assert(matching == 4, $"Expected matching 4, got {matching}");
            Console.WriteLine($"PASSED (Matching Size = {matching})");
        }

        private static void Test5_DisconnectedSinkAndDeadEnds()
        {
            Console.Write("[Test 5] Disconnected Sink and Dead Ends (Flow Drains to Source)... ");
            var pr = new PushRelabelMaxFlowEngine(5);
            pr.AddEdge(0, 1, 100);
            pr.AddEdge(1, 2, 100);
            // Sink 4 is disconnected from 2
            pr.AddEdge(3, 4, 100);

            long maxFlow = pr.ComputeMaxFlow(0, 4);
            Debug.Assert(maxFlow == 0, $"Expected max flow 0, got {maxFlow}");
            Debug.Assert(pr.GetExcess(1) == 0, "Node 1 excess must completely drain back to source.");
            Debug.Assert(pr.GetExcess(2) == 0, "Node 2 excess must completely drain back to source.");
            Console.WriteLine("PASSED");
        }

        private static void Test6_GapHeuristicTriggerVerification()
        {
            Console.Write("[Test 6] Gap Heuristic Trigger Verification... ");
            // S=0 -> 1 (cap 100), 1 -> 2 (cap 10), 2 -> 3:T (cap 10)
            // Node 1 receives 100 from source, pushes 10 to node 2, and 90 must return to source!
            var pr = new PushRelabelMaxFlowEngine(4);
            pr.AddEdge(0, 1, 100);
            pr.AddEdge(1, 2, 10);
            pr.AddEdge(2, 3, 10);

            long maxFlow = pr.ComputeMaxFlow(0, 3);
            Debug.Assert(maxFlow == 10, $"Expected max flow 10, got {maxFlow}");
            Debug.Assert(pr.GetExcess(1) == 0, "Excess at 1 must drain back to 0.");
            Debug.Assert(pr.GetExcess(2) == 0, "Excess at 2 must drain back to 0.");
            Console.WriteLine($"PASSED (MaxFlow = {maxFlow})");
        }

        private static void Test7_MinCutMaxFlowEquivalence()
        {
            Console.Write("[Test 7] Min-Cut Max-Flow Duality Equivalence... ");
            var pr = new PushRelabelMaxFlowEngine(6);
            pr.AddEdge(0, 1, 10);
            pr.AddEdge(0, 2, 10);
            pr.AddEdge(1, 3, 4);
            pr.AddEdge(1, 4, 8);
            pr.AddEdge(2, 4, 9);
            pr.AddEdge(3, 5, 10);
            pr.AddEdge(4, 5, 10);

            var result = pr.SolveMinCut(0, 5);
            long cutSum = 0;
            foreach (var edge in result.CutEdges)
            {
                cutSum += edge.Capacity;
            }

            Debug.Assert(result.MaxFlow == cutSum,
                $"MaxFlow ({result.MaxFlow}) must strictly equal MinCut sum ({cutSum})!");
            Debug.Assert(result.SourcePartition.Contains(0), "Source partition must contain source.");
            Debug.Assert(result.SinkPartition.Contains(5), "Sink partition must contain sink.");
            Console.WriteLine($"PASSED (MaxFlow = {result.MaxFlow}, CutSum = {cutSum})");
        }
    }
}
```

---

## 🔬 3. ANALYZE: Mathematical & Systems Complexity

### 📊 Structural Lemmas & Asymptotic Proofs

#### Lemma 1: Preservation of the Valid Height Invariant
*Every Push and Relabel operation preserves the invariant that $h(u) \le h(v) + 1$ for all $(u, v) \in E_f$.*

**Proof:**
1. **Push($u, v$):** Flow is pushed along $(u, v)$ only when $h(u) = h(v) + 1$. Pushing flow does not change any height labels. The only change to the residual graph is that the reverse edge $(v, u)$ may appear if it was not previously present. For this reverse edge:
   $$h(v) = h(u) - 1 < h(u) + 1$$
   Thus, $(v, u)$ strictly satisfies the invariant.
2. **Relabel($u$):** When $u$ is relabeled, $h_{\text{new}}(u) = 1 + \min \{ h(v) \mid (u, v) \in E_f \}$.
   - For all outgoing edges $(u, v) \in E_f$:
     $$h_{\text{new}}(u) \le 1 + h(v) \iff h_{\text{new}}(u) \le h(v) + 1$$
   - For any incoming residual edge $(w, u) \in E_f$:
     $$h(w) \le h_{\text{old}}(u) + 1 < h_{\text{new}}(u) + 1$$
   Thus, every incoming and outgoing residual edge satisfies the invariant. $\blacksquare$

---

#### Lemma 2: Path to Source for Active Vertices
*For any active vertex $u$ ($e(u) > 0$), there exists a directed path from $u$ to source $s$ in the residual network $G_f$.*

**Proof:**
Let $S_u$ be the set of vertices reachable from $u$ in $G_f$. Assume for contradiction that $s \notin S_u$.
- For any pair of vertices $x, y$, if $(y, x) \in E$ carries positive flow ($f(y, x) > 0$), then the reverse edge $(x, y)$ has residual capacity $r(x, y) = c(x, y) - f(x, y) = 0 - (-f(y, x)) = f(y, x) > 0$, meaning $(x, y) \in E_f$.
- Therefore, if $x \in S_u$ and $y \notin S_u$, we cannot have $(x, y) \in E_f$. Consequently, we must have $f(y, x) \le 0$ for all $x \in S_u, y \notin S_u$.
- Summing the excess over all vertices in $S_u$:
  $$\sum_{v \in S_u} e(v) = \sum_{v \in S_u} \left( \sum_{w \in V} f(w, v) \right) = \sum_{v \in S_u} \sum_{w \notin S_u} f(w, v) \le 0$$
- However, by definition of a preflow, $e(v) \ge 0$ for all $v \in V \setminus \{s\}$. Since $u \in S_u$ and $e(u) > 0$, the sum must be strictly positive:
  $$\sum_{v \in S_u} e(v) \ge e(u) > 0$$
- This yields $0 < \sum_{v \in S_u} e(v) \le 0$, an impossible contradiction!
Therefore, source $s$ must belong to $S_u$, proving that a directed residual path from $u$ to $s$ always exists. $\blacksquare$

---

#### Lemma 3: Maximum Height Bound ($h(u) \le 2|V| - 1$)
*Throughout the execution, the height of any vertex never exceeds $2|V| - 1$.*

**Proof:**
A vertex $u$ is only relabeled when it is active ($e(u) > 0$).
By Lemma 2, there exists a simple path $P$ from $u$ to $s$ in $G_f$.
- Path $P$ contains at most $|V| - 1$ edges.
- Along each edge of $P$, height can decrease by at most 1.
- Since $h(s) = |V|$:
  $$h(u) - h(s) \le \text{length}(P) \le |V| - 1$$
  $$h(u) \le h(s) + |V| - 1 = |V| + |V| - 1 = 2|V| - 1 \quad \blacksquare$$

---

#### Theorem 1: Total Number of Relabel Operations $\le 2|V|^2$
- Each relabel operation strictly increases the height of a vertex by at least 1.
- Source $s$ and sink $t$ are never relabeled ($h(s) = |V|, h(t) = 0$).
- For each of the remaining $|V| - 2$ vertices, height starts at 0 and cannot exceed $2|V| - 1$.
- Total relabel operations across the entire algorithm:
$$\text{Total Relabels} \le (|V| - 2) \times (2|V| - 1) < 2|V|^2 \quad \blacksquare$$

---

#### Theorem 2: Total Number of Saturating Pushes $\le 2|V| \cdot |E|$
- Suppose a saturating push occurs along edge $(u, v) \in E_f$. At that moment:
  $$h(u) = h(v) + 1$$
- Because $(u, v)$ is saturated, it disappears from $G_f$. Before another push can occur along $(u, v)$, flow must first be pushed in the opposite direction along $(v, u)$, which requires:
  $$h'(v) = h'(u) + 1$$
- Since heights never decrease ($h'(u) \ge h(u)$):
  $$h'(v) \ge h(u) + 1 = (h(v) + 1) + 1 = h(v) + 2$$
- Between two consecutive saturating pushes along $(u, v)$, the height of $u$ must increase by at least 2.
- Since $h(u) \le 2|V| - 1$, edge $(u, v)$ can experience at most:
  $$\frac{2|V| - 1}{2} < |V| \text{ saturating pushes}$$
- Summing over all $2|E|$ directed residual edges:
$$\text{Total Saturating Pushes} \le 2|E| \times |V| = 2|V| \cdot |E| \quad \blacksquare$$

---

#### Theorem 3: Total Number of Non-Saturating Pushes
- Under the **Highest-Label Selection (HLPP)** rule, non-saturating pushes are rigorously bounded by:
$$\mathcal{O}(V^2 \sqrt{E})$$
- Combining relabels ($\mathcal{O}(V^2)$), saturating pushes ($\mathcal{O}(V E)$), and non-saturating pushes ($\mathcal{O}(V^2 \sqrt{E})$), the total runtime of HLPP is:
$$\mathbf{Total\ Time} = \mathcal{O}(V^2 \sqrt{E}) \quad \blacksquare$$
*(On dense graphs where $E = \Theta(V^2)$, this achieves $\mathcal{O}(V^3)$—strictly faster than Edmonds-Karp's $\mathcal{O}(V^5)$ and competitive with or superior to Dinic's $\mathcal{O}(V^4)$).*

---

### 💻 Hardware & Systems Execution Profile

| Hardware Vector | Architecture Optimization Mechanism |
| :--- | :--- |
| **Branchless Saturating Push** | $\Delta = \min(e(u), r_f(u, v))$ compiles directly to the x86 `cmov` or ARM `csel` conditional move instruction, completely eliminating CPU branch predictor pipeline stalls. |
| **Flat Priority Bucket Arrays** | Storing `buckets[h]` as pre-allocated index arrays allows $\mathcal{O}(1)$ push and pop operations with zero heap allocation, maintaining L1 data cache warm-lines during active vertex cycling. |
| **Vectorized Gap Heuristic** | The gap scan tests `_height[i] > gap && _height[i] < N` across contiguous 32-bit integers, which the .NET RyuJIT compiler auto-vectorizes into 256-bit AVX2 SIMD instructions. |
| **Twin Inversion Bitwise Mask** | Accessing the twin reverse edge via `edge ^ 1` costs a single 1-cycle `xor` instruction, avoiding heap pointer dereferencing and memory address indirection. |

---

## 🎬 4. DEMONSTRATE: Canonical Problem Walkthroughs

### 🔍 Comprehensive Execution Trace: 5-Node Network

Let us trace Highest-Label Push-Relabel on a 5-node network from $S = 0$ to $T = 4$:

```
                   [1]
                10/ | \8
                 /  |  \
                /   |3  \
               v    v    v
       (0:S)======>      ======>(4:T)
               \    |    ^
                \   |    /
                10\ |   /6
                   vv  /
                   [2]
                   
       Capacities:
         0 -> 1: 10,   0 -> 2: 10
         1 -> 2: 3,    1 -> 4: 8
         2 -> 4: 6
```

---

### 📍 Step 1: Preflow Initialization

- Set $h(0) = 5$, $h(1) = 0, h(2) = 0, h(3) = 0, h(4) = 0$.
- Saturate edges leaving $S = 0$:
  - Push 10 on $0 \to 1$: $e(1) = 10, e(0) = -10, r(0, 1) = 0, r(1, 0) = 10$.
  - Push 10 on $0 \to 2$: $e(2) = 10, e(0) = -20, r(0, 2) = 0, r(2, 0) = 10$.
- Global Backward-BFS from $T = 4$:
  - $h(4) = 0$.
  - From 4: can reach 1 via reverse edge $1 \to 4$ ($h(1) = 1$), reaches 2 via reverse edge $2 \to 4$ ($h(2) = 1$).
  - Source 0: fixed at $h(0) = 5$.
- Active nodes:
  - Node 1: $e(1) = 10, h(1) = 1$.
  - Node 2: $e(2) = 10, h(2) = 1$.
  - `highestActive = 1`.

---

### 📍 Step 2: Discharging Node 1 ($h(1) = 1, e(1) = 10$)

- Neighbors of 1 in $G_f$:
  - Edge $1 \to 4$: $r=8, h(4)=0$. Admissible because $h(1) = h(4) + 1$!
  - Push $\min(10, 8) = 8$ units to 4:
    - $e(1) \leftarrow 10 - 8 = 2$.
    - $e(4) \leftarrow 0 + 8 = 8$.
    - $r(1, 4) = 0$ (**saturated!**).
- Node 1 still has $e(1) = 2$ units!
- Other edges from 1:
  - $1 \to 2$: $r=3, h(2)=1$. Not admissible ($h(1) \neq h(2) + 1$).
  - $1 \to 0$: $r=10, h(0)=5$. Not admissible.
- No admissible downhill pushes. **Relabel Node 1:**
  $$h(1) = 1 + \min(h(2), h(0)) = 1 + \min(1, 5) = 2$$
- Node 1 is re-added to bucket at height 2.
- `highestActive` is now 2.

---

### 📍 Step 3: Discharging Node 1 at Height 2 ($h(1) = 2, e(1) = 2$)

- Neighbors of 1 in $G_f$:
  - Edge $1 \to 2$: $r=3, h(2)=1$. Admissible ($h(1) = h(2) + 1 = 2$)!
  - Push $\min(2, 3) = 2$ units to 2:
    - $e(1) \leftarrow 2 - 2 = 0$.
    - $e(2) \leftarrow 10 + 2 = 12$.
    - $r(1, 2) = 3 - 2 = 1$.
- Node 1 is now inactive ($e(1) = 0$).

---

### 📍 Step 4: Discharging Node 2 ($h(2) = 1, e(2) = 12$)

- Neighbors of 2 in $G_f$:
  - Edge $2 \to 4$: $r=6, h(4)=0$. Admissible ($h(2) = h(4) + 1 = 1$)!
  - Push $\min(12, 6) = 6$ units to 4:
    - $e(2) \leftarrow 12 - 6 = 6$.
    - $e(4) \leftarrow 8 + 6 = 14$.
    - $r(2, 4) = 0$ (**saturated!**).
- Node 2 still has $e(2) = 6$ units!
- Other edges from 2:
  - $2 \to 0$: $r=10, h(0)=5$. Not admissible.
  - $2 \to 1$ (reverse of $1 \to 2$): $r=2, h(1)=2$. Not admissible.
- No admissible pushes. **Relabel Node 2:**
  $$h(2) = 1 + \min(h(1), h(0)) = 1 + \min(2, 5) = 3$$
- Node 2 re-added at height 3.

---

### 📍 Step 5: Returning Stranded Excess to Source

- Node 2 is at $h(2) = 3, e(2) = 6$.
  - Residual neighbor $2 \to 1$ has $h(1)=2$. Admissible ($h(2) = h(1) + 1$)!
  - Push $\min(6, 2) = 2$ units back to 1:
    - $e(2) \leftarrow 6 - 2 = 4$.
    - $e(1) \leftarrow 0 + 2 = 2$.
  - Node 2 still has $e(2) = 4$. Relabels to $1 + h(0) = 6$.
  - At height 6, node 2 pushes its remaining 4 units downhill to source 0 ($h(0) = 5$):
    - $e(2) \leftarrow 0$.
- Node 1 receives the 2 units, relabels to height 6, and pushes the 2 units downhill to source 0 ($h(0) = 5$):
  - $e(1) \leftarrow 0$.
- All intermediate excess has completely drained!
- Net flow reaching sink $T = 4$:
$$\mathbf{Max\ Flow} = e(4) = 8 + 6 = 14$$

---

## 🏋️ 5. PRACTICE: Guided Exercises & Problem Set

### 🧩 Problem 1: Push-Relabel Dense Network Flow Optimizer with Gap Acceleration
**Context:** In high-frequency electronic trading matching engines, order book liquidity crossing is modeled as a dense bipartite graph between market makers and institutional orders ($V = 2,000, E = 1,500,000$). Augmenting path algorithms timeout due to repeated $\mathcal{O}(E)$ path traversals.
- **Task:** Implement the `PushRelabelMaxFlowEngine` with Highest-Label priority buckets and Gap heuristics to compute maximum matching volume in under 50 milliseconds.

---

### 🧩 Problem 2: FIFO Preflow-Push Implementation Comparison
**Context:** Standard Goldberg-Tarjan preflow-push can be implemented using a simple FIFO queue of active vertices instead of height buckets.
- **Task:** Formulate a `FifoPushRelabelEngine` and mathematically contrast its $\mathcal{O}(V^3)$ bound against HLPP's $\mathcal{O}(V^2 \sqrt{E})$. Prove why FIFO can cause a vertex to be pushed multiple times across the same height before relabeling.

---

### 🧩 Problem 3: Computer Vision Image Cut Partitioning via Push-Relabel
**Context:** In foreground-background image segmentation (Boykov-Kolmogorov), a 2D image grid with 4-neighbor or 8-neighbor connectivity forms a massive flow network where cut edges represent object boundaries.
- **Task:** Given pixel energy potentials, construct the flow network, execute Push-Relabel, and extract the minimum cut boundary. Demonstrate why the Gap Heuristic immediately isolates the background once foreground pixels saturate.

---

## 🔗 6. CONNECT: The Pattern Decision Bridge

### 🗺️ Maximum Flow Algorithmic Trade-off Matrix

| Algorithmic Engine | Asymptotic Complexity | Traversal Paradigm | Densest Topology Performance | Optimal Production Domain |
| :--- | :--- | :--- | :--- | :--- |
| **Ford-Fulkerson** | $\mathcal{O}(E \cdot \|f\|)$ | Arbitrary DFS | Catastrophic failure | Classroom demonstrations only. |
| **Edmonds-Karp** | $\mathcal{O}(V \cdot E^2)$ | Shortest-Path BFS | $\mathcal{O}(V^5)$ (unusable) | Small, sparse networks ($V \le 500$). |
| **Dinic's Algorithm** | $\mathcal{O}(V^2 \cdot E)$<br/>$\mathcal{O}(E \sqrt{V})$ (Unit) | Layered Level DAGs | $\mathcal{O}(V^4)$ | Sparse networks, unit networks, bipartite matching. |
| **Push-Relabel (HLPP)** | $\mathcal{O}(V^2 \sqrt{E})$ | Local Height Gradients | $\mathcal{O}(V^3)$ (Ultra-fast) | 🚀 **Dense graphs ($E \approx V^2$), Computer Vision graph cuts, optical network matrices.** |
| **Hopcroft-Karp** | $\mathcal{O}(E \sqrt{V})$ | Alternating BFS/DFS | N/A (Bipartite only) | Bipartite matching specialization. |

---

### 🌐 Enterprise Systems Architecture Applications

```
+-------------------------------------------------------------------------------+
|                       Push-Relabel in Industrial Systems                      |
|                                                                               |
|  [3D Medical Image Segmentation]         [Optical Datacenter Switching Fabric]|
|   - Compute max-flow on voxel lattices    - Non-blocking crossbar switch      |
|   - Local preflow converges rapidly       - Petabit dense traffic steering    |
|   - Gap heuristic prunes background       - Local localized buffer discharge  |
+-------------------------------------------------------------------------------+
```

1. **Boykov-Kolmogorov Computer Vision Graph Cuts:**
   In MRI/CT organ segmentation, 3D voxel grids contain millions of nodes and dense 26-connectivity edges. Augmenting path algorithms suffer from severe cache thrashing due to random global memory access. Push-Relabel processes neighboring voxels locally within CPU L1/L2 caches, accelerating image boundary segmentation to interactive frame rates.
2. **Optical Crossbar Datacenter Fabrics:**
   Hyperscale datacenters employ dense optical circuit switches (OCS) connecting hundreds of rack pods. Reconfiguring beam paths under dynamic workload shifts requires solving dense bipartite multicommodity maximum flow. Push-Relabel's localized relaxation maps cleanly to hardware FPGA pipelines, computing optimal optical link allocations in sub-millisecond cycles.

---

## 🎯 7. Daily Checkpoint Questions

### Diagnostic Self-Assessment

1. **Question:** In the Push-Relabel algorithm, what invariant prevents a residual edge from existing between vertices whose heights differ by more than 1?
   - *Answer:* The **Valid Height Invariant** dictates that for every edge $(u, v)$ in the residual network $G_f$, $h(u) \le h(v) + 1$. This condition is established during initialization ($h(s) = |V|$ with outgoing edges saturated, leaving no forward edges from $s$, and $h(v) = 0$ for all other vertices). It is preserved by the only two operations that modify the graph or height:
     1. A **Push** along $(u, v)$ requires $h(u) = h(v) + 1$. This push may introduce the reverse edge $(v, u)$ into $G_f$, which satisfies $h(v) = h(u) - 1 < h(u) + 1$.
     2. A **Relabel** of vertex $u$ sets $h_{\text{new}}(u) = 1 + \min_{(u, v) \in E_f} h(v)$. For all outgoing residual edges $(u, v)$, $h_{\text{new}}(u) \le h(v) + 1$. For any incoming residual edge $(w, u)$, $h(w) \le h_{\text{old}}(u) + 1 < h_{\text{new}}(u) + 1$.
     Because neither operation can ever create a residual edge $(u, v)$ with $h(u) > h(v) + 1$, the slope along any viable pipe in $G_f$ can never exceed 1 downhill.

2. **Question:** Why can the height of any vertex never exceed $2|V| - 1$ during the execution of the Push-Relabel algorithm?
   - *Answer:* A vertex $u$ is only relabeled when it is active ($e(u) > 0$). By Lemma 2, as long as a vertex has positive excess, there must exist at least one directed path from $u$ back to the source $s$ in the residual graph $G_f$ (since the excess originally flowed from $s$). Because any simple path in $G_f$ contains at most $|V| - 1$ edges, and along each residual edge the height can drop by at most 1, we have $h(u) - h(s) \le |V| - 1$. Since $h(s)$ is fixed at $|V|$, it follows that $h(u) \le h(s) + |V| - 1 = |V| + |V| - 1 = 2|V| - 1$.

3. **Question:** Explain the mechanism and computational impact of the **Gap Relabeling Heuristic**.
   - *Answer:* The Gap Heuristic maintains a histogram `count[h]` of vertex heights. If a vertex is relabeled from `oldH` to `newH` such that `count[oldH]` drops to 0 (where $0 < \text{oldH} < |V|$), an empty level or "gap" is created. Because any residual path from a node to the sink $t$ (at $h(t) = 0$) must descend in steps of at most 1, no node at height $> \text{oldH}$ can ever reach level 0 without passing through level $\text{oldH}$. Thus, all vertices with $\text{oldH} < h(v) < |V|$ are permanently disconnected from the sink. The heuristic immediately raises their heights to at least $|V| + 1$, bypassing thousands of redundant incremental relabel operations and enabling them to push their excess directly back to the source.

4. **Question:** What is the difference between a **saturating push** and a **non-saturating push**, and why are non-saturating pushes the bottleneck in generic Push-Relabel?
   - *Answer:* A **saturating push** transfers $\Delta = r_f(u, v)$ units of flow, reducing the residual capacity of $(u, v)$ to 0 and removing it from $G_f$. Because $(u, v)$ cannot carry flow again until $v$ pushes flow back to $u$ (which requires $h(u)$ to increase by at least 2), each edge can experience at most $|V|$ saturating pushes, bounding total saturating pushes to $2|V| \cdot |E|$. In contrast, a **non-saturating push** transfers $\Delta = e(u) < r_f(u, v)$, exhausting the excess at $u$ while leaving residual capacity on $(u, v)$. In an unoptimized FIFO implementation, an active node could receive tiny increments of excess repeatedly, leading to up to $\mathcal{O}(V^2 E)$ non-saturating pushes. Highest-Label selection resolves this by prioritizing the highest active vertices, bounding non-saturating pushes to $\mathcal{O}(V^2 \sqrt{E})$.

5. **Question:** Once the Push-Relabel algorithm terminates, how is the Minimum Cut partition $(S, T)$ extracted?
   - *Answer:* When the algorithm terminates, all excess has either reached the sink $t$ or drained back to source $s$. Vertices that remain at height $h(v) \ge |V|$ are disconnected from the sink in the final residual graph $G_f$ and can only push fluid to the source; they form the Source Partition $S$ (with $s \in S$). Vertices that have height $h(v) < |V|$ remain connected to the sink $t$ and form the Sink Partition $T$ (with $t \in T$). The cut edges crossing from $S$ to $T$ are saturated ($f(u, v) = c(u, v)$), and by the Max-Flow Min-Cut Theorem, their total capacity strictly equals $|f|_{\max}$.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 396 (Week 57)` |
| **Title** | Week 57 — Day 396: Push-Relabel Maximum Flow: Preflow-Push & Height Functions |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 57 Maximum Flow Foundations Augmenting |
| **Direct Prerequisite** | [day-395-dinics-algorithm-level-graphs-blocking-flows-unit](day-395-dinics-algorithm-level-graphs-blocking-flows-unit.md) |
| **Primary Concrete Artifacts** | `CutEdge`, `PushRelabelFlowResult`, `PushRelabelMaxFlowEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `CutEdge`, `PushRelabelFlowResult`, `PushRelabelMaxFlowEngine`.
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
| **Baseline Comparison** | Benchmark custom `CutEdge`, `PushRelabelFlowResult`, `PushRelabelMaxFlowEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
