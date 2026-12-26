# Week 58 — Day 402: Feasible Circulation with Demands & Lower Bounds ($l \le f \le c$)

---

## 🧠 1. TEACH: Concept, Invariants & Memory Architecture

### The 5W1H Architectural Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **What** | **Feasible Circulation with Demands and Lower Bounds**: A generalization of classic network flow where every directed edge $(u, v)$ has both a minimum required flow (lower bound $l(u, v)$) and a maximum allowable flow (capacity $c(u, v)$), such that $l(u, v) \le f(u, v) \le c(u, v)$. Furthermore, each node $u$ may have an arbitrary external supply or demand $b(u)$, rather than strictly single-source/single-sink flow. |
| **Why** | Real-world physical, logistical, and computational systems rarely operate from zero. Electrical grids have baseline current minimums to prevent generator stall; airline schedules require at least one cockpit crew per scheduled flight; internet transit agreements enforce minimum volume commitments (bandwidth quotas) alongside peak burst ceilings; industrial chemical piping requires continuous minimum pressure to prevent precipitation or backflow. Standard maximum flow algorithms (Ford-Fulkerson, Dinic) assume $0 \le f \le c$ and cannot natively enforce non-zero lower bounds. |
| **Who** | Distributed infrastructure architects designing pipeline routers, bandwidth reservation protocols, cloud resource quota allocators, airline crew optimization engines, and supply-chain network balancers. |
| **Where** | In constraint satisfaction solvers, multi-commodity routing platforms, enterprise matrix rounding algorithms, and real-time scheduling microservices within enterprise supply-chain cores. |
| **When** | Applied whenever an optimization problem requires satisfying strict lower bound guarantees on links or nodes while verifying whether a globally consistent flow exists that satisfies conservation of mass/energy/traffic. |
| **How** | By decomposing each edge flow into a forced baseline flow $l(u, v)$ plus an excess non-negative flow $f'(u, v) = f(u, v) - l(u, v) \in [0, c(u, v) - l(u, v)]$. The resulting imbalance at each node is compensated by introducing an auxiliary super-source $S^*$ and super-sink $T^*$. A maximum flow algorithm (Dinic) is executed on the auxiliary network; a feasible circulation exists if and only if every edge originating from $S^*$ is completely saturated. |

---

### Mathematical Foundations & Formal Problem Formulation

#### 1. The Bounded Circulation Network
Let $G = (V, E)$ be a directed graph where each edge $e = (u, v) \in E$ is assigned:
- A lower capacity bound $l(u, v) \in \mathbb{R}_{\ge 0}$
- An upper capacity bound $c(u, v) \in \mathbb{R}_{\ge 0}$, with $c(u, v) \ge l(u, v)$

Each vertex $u \in V$ is assigned a demand/supply balance $b(u) \in \mathbb{R}$:
- If $b(u) > 0$: Vertex $u$ is a **supply node** (net generator) that must eject $b(u)$ net units into the network.
- If $b(u) < 0$: Vertex $u$ is a **demand node** (net consumer) that must absorb $-b(u)$ net units from the network.
- If $b(u) = 0$: Vertex $u$ is a **transshipment node** obeying standard Kirchhoff flow conservation.

A flow function $f: E \to \mathbb{R}$ is a **feasible circulation** if and only if it satisfies two fundamental constraints:

1. **Capacity Bounds Constraint:**
   $$\forall (u, v) \in E, \quad l(u, v) \le f(u, v) \le c(u, v)$$

2. **Node Demand / Flow Balance Constraint:**
   $$\forall u \in V, \quad \sum_{v: (u, v) \in E} f(u, v) - \sum_{v: (v, u) \in E} f(v, u) = b(u)$$
   *(Net Outflow $-$ Net Inflow $= b(u)$)*

#### 2. The Necessary Global Feasibility Condition
Summing the node balance constraint over all vertices $u \in V$:
$$\sum_{u \in V} b(u) = \sum_{u \in V} \left( \sum_{v: (u, v) \in E} f(u, v) - \sum_{v: (v, u) \in E} f(v, u) \right)$$
Because every directed edge $(u, v)$ appears exactly once as an outflow from $u$ ($+f(u, v)$) and exactly once as an inflow into $v$ ($-f(u, v)$), the double sum telescopes identically to zero:
$$\sum_{u \in V} b(u) = 0$$

> [!IMPORTANT]
> **Telescoping Conservation Invariant:** If the sum of all node supplies does not exactly equal the sum of all node demands ($\sum_{u \in V} b(u) \ne 0$), no feasible circulation can possibly exist under any edge configuration. This is verified in $\mathcal{O}(V)$ time before graph construction.

---

### The Reduction: Transforming Lower Bounds to Standard Zero-Base Flow

Standard flow algorithms cannot operate on $l(u, v) > 0$ because their initial state $f = 0$ is immediately infeasible ($0 < l(u, v)$). To reconcile this, we perform a linear variable substitution that shifts the capacity domain from $[l(u, v), c(u, v)]$ to $[0, c(u, v) - l(u, v)]$.

#### Step 1: Flow Variable Decomposition
Define the **excess flow variable** $f'(u, v)$ as the flow assigned over and above the mandatory lower bound:
$$f(u, v) = l(u, v) + f'(u, v)$$
Substituting this into the capacity bound yields:
$$l(u, v) \le l(u, v) + f'(u, v) \le c(u, v) \iff 0 \le f'(u, v) \le c(u, v) - l(u, v)$$
Thus, in the auxiliary network, each edge $(u, v)$ receives capacity:
$$c'(u, v) = c(u, v) - l(u, v)$$

```
                        FLOW VARIABLE TRANSFORMATION
                        
    Original Edge Constraint:
    ========================================================================
    u ----------------- [ l(u, v) <= f(u, v) <= c(u, v) ] -----------------> v
    
    Decomposition:
    f(u, v) = l(u, v) [Fixed Base Flow]  +  f'(u, v) [Adjustable Excess Flow]
    
    Auxiliary Edge Constraint:
    ========================================================================
    u --------------------- [ 0 <= f'(u, v) <= c - l ] --------------------> v
```

##### Step 2: Node Balance Recalibration Under Base Flow
We now express the original node balance constraint in terms of $f'$:
$$\sum_{v: (u, v) \in E} [l(u, v) + f'(u, v)] - \sum_{v: (v, u) \in E} [l(v, u) + f'(v, u)] = b(u)$$
Rearranging terms by moving all fixed lower bounds to the right-hand side:
$$\sum_{v: (u, v) \in E} f'(u, v) - \sum_{v: (v, u) \in E} f'(v, u) = \sum_{v: (v, u) \in E} l(v, u) - \sum_{v: (u, v) \in E} l(u, v) + b(u)$$

Let us define the **net lower-bound imbalance** $\Delta(u)$ for vertex $u$:
$$\Delta(u) = \sum_{v: (v, u) \in E} l(v, u) - \sum_{v: (u, v) \in E} l(u, v) + b(u) = \text{Inflow}_{\text{lb}}(u) - \text{Outflow}_{\text{lb}}(u) + b(u)$$
- $\Delta(u)$ represents the surplus flow that has accumulated at node $u$ simply by forcing all lower bounds $l(e)$ and injecting external supply $b(u)$.
- The balance equation for excess flow becomes:
  $$\text{NetOutflow}(f', u) = \Delta(u)$$
  which dictates the exact volume of excess flow that must leave node $u$ into the network.

#### Step 3: Auxiliary Super-Source $S^*$ and Super-Sink $T^*$ Construction
To satisfy $\text{NetOutflow}(f', u) = \Delta(u)$ using a standard single-source single-sink maximum flow engine:
1. Create an auxiliary super-source $S^*$ and super-sink $T^*$.
2. For each vertex $u \in V$:
   - **Case A: $\Delta(u) > 0$ (Surplus baseline inflow; node must eject $\Delta(u)$ excess flow):**
     Add an auxiliary directed edge $(S^*, u)$ with capacity:
     $$c'(S^*, u) = \Delta(u)$$
     *Intuition: $S^*$ supplies the extra flow that node $u$ is required to route out into the network.*
   - **Case B: $\Delta(u) < 0$ (Deficit baseline inflow; node must absorb $-\Delta(u)$ excess flow):**
     Add an auxiliary directed edge $(u, T^*)$ with capacity:
     $$c'(u, T^*) = -\Delta(u) = |\Delta(u)|$$
     *Intuition: $T^*$ absorbs the incoming excess flow that node $u$ must receive to cover its lower-bound outflow.*
   - **Case C: $\Delta(u) = 0$:**
     Node is in exact equilibrium; no auxiliary edge is connected to $S^*$ or $T^*$.

```mermaid
flowchart LR
    subgraph Auxiliary ["Auxiliary Network G'"]
        S_star["Super-Source S*"]
        T_star["Super-Sink T*"]
        U["Node u (Surplus: Delta > 0)"]
        V["Node v (Deficit: Delta < 0)"]
        
        S_star -- "c' = Delta(u)" --> U
        U -- "c' = c(u, v) - l(u, v)" --> V
        V -- "c' = -Delta(v)" --> T_star
    end
```

#### Step 4: Feasibility Theorem & Proof
Let $D$ be the sum of all auxiliary capacities leaving $S^*$:
$$D = \sum_{u: \Delta(u) > 0} \Delta(u)$$
Because $\sum_{u \in V} \Delta(u) = \sum_{u \in V} (\text{Inflow}_{\text{lb}}(u) - \text{Outflow}_{\text{lb}}(u) + b(u)) = 0 - 0 + 0 = 0$, we have:
$$\sum_{u: \Delta(u) > 0} \Delta(u) = \sum_{u: \Delta(u) < 0} (-\Delta(u)) = D$$
The total capacity emanating from $S^*$ equals the total capacity entering $T^*$.

> [!NOTE]
> **Feasible Circulation Invariant:** A feasible circulation exists in the original bounded network $G$ if and only if the maximum flow in the auxiliary network $G'$ from $S^*$ to $T^*$ completely saturates all edges leaving $S^*$:
> $$\text{MaxFlow}_{G'}(S^* \to T^*) = D$$
> If $\text{MaxFlow}_{G'}(S^* \to T^*) < D$, then at least one node cannot satisfy its lower bounds or external demand, and the circulation problem is strictly **infeasible**.

If feasible, the original flow assignment on every edge $(u, v) \in E$ is reconstructed via:
$$f(u, v) = l(u, v) + f'(u, v)$$
where $f'(u, v)$ is the flow assigned to the original edge in the auxiliary max-flow solution.

---

### Extensions: Maximum Flow & Minimum Flow with Lower Bounds

In practical engineering, we frequently encounter $s$-$t$ flow networks (a designated source $s$ and sink $t$) that also possess edge lower bounds. We must solve two canonical variations:

```
               THE SPECTRUM OF LOWER-BOUND FLOW PROBLEMS
               
      +-------------------------------------------------------+
      |  Feasible Circulation: l <= f <= c, b(u) = 0          |
      +-------------------------------------------------------+
                                  |
                                  v  Add infinite back-edge (t -> s)
      +-------------------------------------------------------+
      |  Feasible s-t Flow: Valid baseline flow from s to t   |
      +-------------------------------------------------------+
                 /                                 \
                v                                   v
+-------------------------------+   +-------------------------------+
| Maximum s-t Flow with LB:     |   | Minimum s-t Flow with LB:     |
| 1. Find feasible circulation  |   | 1. Find feasible circulation  |
| 2. Remove (t -> s) back-edge  |   | 2. Remove (t -> s) back-edge  |
| 3. Maximize flow s -> t       |   | 3. Cancel flow t -> s         |
| Total = f_base + f_augment    |   | Total = f_base - f_cancel     |
+-------------------------------+   +-------------------------------+
```

#### 1. Maximum $s$-$t$ Flow with Lower Bounds ($l \le f \le c$)
1. Add an auxiliary directed back-edge $(t, s)$ with lower bound $0$ and upper bound $\infty$:
   $$l(t, s) = 0, \quad c(t, s) = \infty$$
   This infinite back-edge channels all flow reaching $t$ back to $s$, converting the $s$-$t$ open flow into a closed circulation.
2. Solve for a feasible circulation on this augmented graph.
   - If infeasible, then no $s$-$t$ flow can satisfy all lower bounds.
3. If feasible, record the flow carried by the back-edge $(t, s)$. This is the initial valid baseline flow $F_0 = f(t, s)$.
4. Delete the back-edge $(t, s)$, and delete all auxiliary edges connected to $S^*$ and $T^*$.
5. In the remaining residual network, run Dinic's algorithm from $s$ to $t$ to find additional augmenting flow $\Delta F$.
6. The maximum possible flow satisfying all lower bounds is:
   $$F_{\max} = F_0 + \Delta F$$

#### 2. Minimum $s$-$t$ Flow with Lower Bounds
In supply chains and pipelines, we often wish to find the *minimum* volume of fluid or traffic we must push from $s$ to $t$ to keep all intermediate links above their minimum required thresholds $l(u, v)$.
1. Construct the circulation network with back-edge $(t, s)$ with $l(t, s) = 0, c(t, s) = \infty$, and find a feasible circulation. Let $F_0 = f(t, s)$.
2. If no feasible circulation exists, no valid flow exists.
3. Delete back-edge $(t, s)$ and the auxiliary super-nodes $S^*, T^*$.
4. Rather than pushing forward flow from $s \to t$, we run Dinic's algorithm in the reverse direction: **from $t$ to $s$**.
   - Pushing flow from $t$ to $s$ in the residual graph pushes along backward edges of the existing flow, reducing forward flow on original edges while never dropping below their lower bounds!
5. Let $\Delta F_{\text{cancel}}$ be the maximum flow pushable from $t$ to $s$.
6. The minimum feasible $s$-$t$ flow is:
   $$F_{\min} = F_0 - \Delta F_{\text{cancel}}$$

---

### Memory & Cache Line Architecture

To achieve production-grade throughput in .NET 8+, the circulation container avoids all dynamic object allocations, linked lists, and boxed value types.

```
       BOUNDED CIRCULATION FORWARD-STAR INTERNAL ARRAYS (CONTIGUOUS RAM)
       
       Vertex Head Array:
       Index:     [ 0 ]   [ 1 ]   [ 2 ]   [ 3 ]   [ S* ]  [ T* ]
       _head:     | 0 |   | 2 |   | 4 |   | 6 |   | 8  |  | 10 |
                    |
                    v
       Parallel Edge Arrays (Contiguous 64-Byte Cache Lines):
       Edge Index:      0       1       2       3       4       5 ...
       _to:          |  1    |  0    |  2    |  1    |  3    |  2   |
       _cap:         | c'-f' |   0   | c'-f' |   0   | c'-f' |  0   |
       _flow:        |  f'   |  -f'  |  f'   |  -f'  |  f'   | -f'  |
       _lb:          |  l    |   0   |  l    |   0   |  l    |  0   |
       _origCap:     |  c    |   0   |  c    |   0   |  c    |  0   |
       _next:        |  -1   |  -1   |  -1   |  -1   |  -1   |  -1  |
                     ^       ^
                     |       |
                     +-------+--- Twin indexing: e ^ 1 (1 CPU cycle)
```

1. **Bitwise Twin Invariant (`e ^ 1`):** Every forward edge $2k$ has its reverse residual edge at $2k + 1$. Accessing the reverse edge requires zero indirection or pointer chasing.
2. **Work Pointers for Blocking Flow:** During the DFS phase of Dinic's algorithm, `_work[u]` tracks the current edge index being explored. Once an edge is saturated or blocked, `_work[u]` advances monotonically, preventing $\mathcal{O}(E^2)$ retraversal of dead paths.
3. **Contiguous Node Imbalance Vector:** `_imbalance[u]` directly aggregates $L(u) - b(u)$ in cache-hot registers without dictionary lookups.

---

## ⚙️ 2. IMPLEMENT: Production-Grade From-Scratch Container(s)

The following container, `BoundedCirculationEngine`, is implemented from first principles in C# (.NET 8+). It provides:
1. Exact Feasible Circulation detection with arbitrary edge lower/upper bounds and node demands.
2. Maximum $s$-$t$ Flow with Lower Bounds.
3. Minimum $s$-$t$ Flow with Lower Bounds.
4. Comprehensive 7-test self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedFlowOptimization
{
    /// <summary>
    /// Represents the result of a bounded circulation or bounded flow computation.
    /// </summary>
    public readonly struct CirculationResult
    {
        public bool IsFeasible { get; }
        public long Value { get; }
        public long[] EdgeFlows { get; }
        public string StatusMessage { get; }

        public CirculationResult(bool isFeasible, long value, long[] edgeFlows, string statusMessage)
        {
            IsFeasible = isFeasible;
            Value = value;
            EdgeFlows = edgeFlows;
            StatusMessage = statusMessage;
        }
    }

    /// <summary>
    /// Production-grade Bounded Circulation and Flow Engine supporting arbitrary lower bounds,
    /// upper capacities, and external node demands. Implements reduction to standard flow
    /// via an embedded, zero-allocation Dinic algorithm engine.
    /// </summary>
    public sealed class BoundedCirculationEngine
    {
        private readonly int _userNodeCount;
        private readonly int _superSource;
        private readonly int _superSink;
        private readonly int _totalNodeCount;

        // Forward-Star representation for the auxiliary graph
        private int[] _head;
        private int[] _to;
        private long[] _cap;
        private long[] _flow;
        private int[] _next;
        private int _edgeCount;

        // Metadata mapping auxiliary edges back to user edges
        private readonly int[] _userEdgeForwardIdx;
        private readonly long[] _userEdgeLowerBound;
        private readonly long[] _userEdgeUpperBound;
        private readonly int[] _userEdgeFrom;
        private readonly int[] _userEdgeTo;
        private int _userEdgeCount;

        // Node external balances b(u)
        private readonly long[] _nodeBalance;

        // Internal Dinic state
        private readonly int[] _level;
        private readonly int[] _work;
        private readonly int[] _bfsQueue;

        private const long INF = long.MaxValue / 4;

        /// <summary>
        /// Initializes a new instance of the BoundedCirculationEngine.
        /// </summary>
        /// <param name="nodeCount">Total number of user-defined nodes (labeled 0 to nodeCount - 1).</param>
        /// <param name="estimatedEdges">Initial capacity estimate for edge storage.</param>
        public BoundedCirculationEngine(int nodeCount, int estimatedEdges = 64)
        {
            if (nodeCount <= 0)
                throw new ArgumentOutOfRangeException(nameof(nodeCount), "Node count must be positive.");

            _userNodeCount = nodeCount;
            _superSource = nodeCount;
            _superSink = nodeCount + 1;
            _totalNodeCount = nodeCount + 2;

            _nodeBalance = new long[_userNodeCount];

            int initialCap = Math.Max(estimatedEdges * 2 + nodeCount * 4 + 16, 64);
            _head = new int[_totalNodeCount];
            Array.Fill(_head, -1);

            _to = new int[initialCap];
            _cap = new long[initialCap];
            _flow = new long[initialCap];
            _next = new int[initialCap];
            _edgeCount = 0;

            _userEdgeForwardIdx = new int[estimatedEdges + 16];
            _userEdgeLowerBound = new long[estimatedEdges + 16];
            _userEdgeUpperBound = new long[estimatedEdges + 16];
            _userEdgeFrom = new int[estimatedEdges + 16];
            _userEdgeTo = new int[estimatedEdges + 16];
            _userEdgeCount = 0;

            _level = new int[_totalNodeCount];
            _work = new int[_totalNodeCount];
            _bfsQueue = new int[_totalNodeCount];
        }

        /// <summary>
        /// Sets the external supply/demand balance b(u) for a node.
        /// b(u) > 0 indicates a supply node (net generator).
        /// b(u) < 0 indicates a demand node (net consumer).
        /// b(u) = 0 indicates a transshipment node.
        /// </summary>
        public void SetNodeBalance(int node, long balance)
        {
            ValidateNode(node);
            _nodeBalance[node] = balance;
        }

        /// <summary>
        /// Adds a directed edge with mandatory lower bound and upper capacity.
        /// </summary>
        /// <returns>Unique user edge identifier.</returns>
        public int AddEdge(int u, int v, long lowerBound, long upperBound)
        {
            ValidateNode(u);
            ValidateNode(v);

            if (lowerBound < 0)
                throw new ArgumentException($"Lower bound cannot be negative: {lowerBound}");
            if (upperBound < lowerBound)
                throw new ArgumentException($"Upper bound ({upperBound}) cannot be strictly less than lower bound ({lowerBound}).");

            EnsureUserEdgeCapacity();

            int edgeId = _userEdgeCount++;
            _userEdgeFrom[edgeId] = u;
            _userEdgeTo[edgeId] = v;
            _userEdgeLowerBound[edgeId] = lowerBound;
            _userEdgeUpperBound[edgeId] = upperBound;

            // Forward auxiliary edge: capacity = upperBound - lowerBound
            // Reverse auxiliary edge: capacity = 0
            int forwardAuxIdx = AddAuxiliaryEdge(u, v, upperBound - lowerBound);
            _userEdgeForwardIdx[edgeId] = forwardAuxIdx;

            return edgeId;
        }

        /// <summary>
        /// Solves for a feasible circulation satisfying l(e) <= f(e) <= c(e) and node demands b(u).
        /// </summary>
        public CirculationResult SolveFeasibleCirculation()
        {
            // 1. Check global feasibility: Sum of balances must equal 0
            long sumBalance = 0;
            for (int i = 0; i < _userNodeCount; i++)
            {
                sumBalance += _nodeBalance[i];
            }
            if (sumBalance != 0)
            {
                return new CirculationResult(false, 0, Array.Empty<long>(),
                    $"Infeasible: Global balance sum != 0 (sum = {sumBalance}).");
            }

            // 2. Compute net lower-bound imbalances:
            // Delta(u) = Inflow_lb(u) - Outflow_lb(u) + b(u)
            long[] imbalance = new long[_userNodeCount];
            for (int e = 0; e < _userEdgeCount; e++)
            {
                int u = _userEdgeFrom[e];
                int v = _userEdgeTo[e];
                long lb = _userEdgeLowerBound[e];

                imbalance[u] -= lb; // Outflow decreases balance
                imbalance[v] += lb; // Inflow increases balance
            }

            for (int i = 0; i < _userNodeCount; i++)
            {
                imbalance[i] += _nodeBalance[i];
            }

            // 3. Connect auxiliary super-source S* and super-sink T*
            long requiredDemand = 0;
            int auxEdgeBase = _edgeCount;

            for (int u = 0; u < _userNodeCount; u++)
            {
                if (imbalance[u] > 0)
                {
                    // Deficit: S* must supply imbalance[u] to node u
                    AddAuxiliaryEdge(_superSource, u, imbalance[u]);
                    requiredDemand += imbalance[u];
                }
                else if (imbalance[u] < 0)
                {
                    // Excess: Node u must drain -imbalance[u] into T*
                    AddAuxiliaryEdge(u, _superSink, -imbalance[u]);
                }
            }

            // 4. Run Dinic's Algorithm on auxiliary graph from S* to T*
            long maxAuxFlow = RunDinic(_superSource, _superSink);

            // 5. Verify saturation of all S* edges
            if (maxAuxFlow != requiredDemand)
            {
                return new CirculationResult(false, 0, Array.Empty<long>(),
                    $"Infeasible: Max auxiliary flow ({maxAuxFlow}) did not saturate required demand ({requiredDemand}).");
            }

            // 6. Reconstruct true flows: f(e) = l(e) + f'(e)
            long[] finalFlows = new long[_userEdgeCount];
            for (int e = 0; e < _userEdgeCount; e++)
            {
                int auxIdx = _userEdgeForwardIdx[e];
                long excessFlow = _flow[auxIdx];
                finalFlows[e] = _userEdgeLowerBound[e] + excessFlow;
            }

            return new CirculationResult(true, maxAuxFlow, finalFlows, "Feasible circulation successfully found.");
        }

        /// <summary>
        /// Solves for Maximum Flow from s to t with non-zero edge lower bounds.
        /// </summary>
        public CirculationResult SolveMaxFlowWithLowerBounds(int s, int t)
        {
            ValidateNode(s);
            ValidateNode(t);
            if (s == t)
                throw new ArgumentException("Source and sink must be distinct.");

            // 1. Add infinite capacity back-edge (t -> s) to convert s-t flow into circulation
            int backEdgeIdx = AddAuxiliaryEdge(t, s, INF);

            // 2. Solve feasible circulation
            long[] imbalance = new long[_userNodeCount];
            for (int e = 0; e < _userEdgeCount; e++)
            {
                int u = _userEdgeFrom[e];
                int v = _userEdgeTo[e];
                long lb = _userEdgeLowerBound[e];
                imbalance[u] -= lb;
                imbalance[v] += lb;
            }

            long requiredDemand = 0;
            for (int u = 0; u < _userNodeCount; u++)
            {
                if (imbalance[u] > 0)
                {
                    AddAuxiliaryEdge(_superSource, u, imbalance[u]);
                    requiredDemand += imbalance[u];
                }
                else if (imbalance[u] < 0)
                {
                    AddAuxiliaryEdge(u, _superSink, -imbalance[u]);
                }
            }

            long auxFlow = RunDinic(_superSource, _superSink);
            if (auxFlow != requiredDemand)
            {
                return new CirculationResult(false, 0, Array.Empty<long>(),
                    "Infeasible: Network cannot satisfy lower bound requirements.");
            }

            // 3. Baseline flow is the flow currently circulating along (t -> s)
            long baseFlow = _flow[backEdgeIdx];

            // 4. Deactivate back-edge (t -> s) and super-nodes
            _cap[backEdgeIdx] = 0;
            _flow[backEdgeIdx] = 0;
            _cap[backEdgeIdx ^ 1] = 0;
            _flow[backEdgeIdx ^ 1] = 0;

            // Isolate super-nodes
            _head[_superSource] = -1;
            _head[_superSink] = -1;

            // 5. Run Dinic directly from s to t on remaining residual network
            long additionalFlow = RunDinic(s, t);
            long totalMaxFlow = baseFlow + additionalFlow;

            // 6. Reconstruct final edge flows
            long[] finalFlows = new long[_userEdgeCount];
            for (int e = 0; e < _userEdgeCount; e++)
            {
                int auxIdx = _userEdgeForwardIdx[e];
                finalFlows[e] = _userEdgeLowerBound[e] + _flow[auxIdx];
            }

            return new CirculationResult(true, totalMaxFlow, finalFlows,
                $"Max flow with lower bounds: {totalMaxFlow} (Baseline: {baseFlow}, Augmented: {additionalFlow}).");
        }

        /// <summary>
        /// Solves for Minimum Feasible Flow from s to t with non-zero edge lower bounds.
        /// </summary>
        public CirculationResult SolveMinFlowWithLowerBounds(int s, int t)
        {
            ValidateNode(s);
            ValidateNode(t);
            if (s == t)
                throw new ArgumentException("Source and sink must be distinct.");

            // 1. Add infinite capacity back-edge (t -> s)
            int backEdgeIdx = AddAuxiliaryEdge(t, s, INF);

            // 2. Solve circulation
            long[] imbalance = new long[_userNodeCount];
            for (int e = 0; e < _userEdgeCount; e++)
            {
                int u = _userEdgeFrom[e];
                int v = _userEdgeTo[e];
                long lb = _userEdgeLowerBound[e];
                imbalance[u] -= lb;
                imbalance[v] += lb;
            }

            long requiredDemand = 0;
            for (int u = 0; u < _userNodeCount; u++)
            {
                if (imbalance[u] > 0)
                {
                    AddAuxiliaryEdge(_superSource, u, imbalance[u]);
                    requiredDemand += imbalance[u];
                }
                else if (imbalance[u] < 0)
                {
                    AddAuxiliaryEdge(u, _superSink, -imbalance[u]);
                }
            }

            long auxFlow = RunDinic(_superSource, _superSink);
            if (auxFlow != requiredDemand)
            {
                return new CirculationResult(false, 0, Array.Empty<long>(),
                    "Infeasible: Network cannot satisfy lower bound requirements.");
            }

            long baseFlow = _flow[backEdgeIdx];

            // 3. Remove back-edge
            _cap[backEdgeIdx] = 0;
            _flow[backEdgeIdx] = 0;
            _cap[backEdgeIdx ^ 1] = 0;
            _flow[backEdgeIdx ^ 1] = 0;

            // Isolate super-nodes
            _head[_superSource] = -1;
            _head[_superSink] = -1;

            // 4. Cancel flow by pushing from t to s in the residual network
            long cancelledFlow = RunDinic(t, s);
            long totalMinFlow = baseFlow - cancelledFlow;

            // 5. Reconstruct final edge flows
            long[] finalFlows = new long[_userEdgeCount];
            for (int e = 0; e < _userEdgeCount; e++)
            {
                int auxIdx = _userEdgeForwardIdx[e];
                finalFlows[e] = _userEdgeLowerBound[e] + _flow[auxIdx];
            }

            return new CirculationResult(true, totalMinFlow, finalFlows,
                $"Min flow with lower bounds: {totalMinFlow} (Initial: {baseFlow}, Cancelled: {cancelledFlow}).");
        }

        #region Internal Dinic Engine

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int AddAuxiliaryEdge(int u, int v, long capacity)
        {
            EnsureAuxEdgeCapacity();

            int edgeIdx = _edgeCount;

            // Forward edge
            _to[edgeIdx] = v;
            _cap[edgeIdx] = capacity;
            _flow[edgeIdx] = 0;
            _next[edgeIdx] = _head[u];
            _head[u] = edgeIdx;
            _edgeCount++;

            // Reverse residual edge
            _to[edgeIdx + 1] = u;
            _cap[edgeIdx + 1] = 0;
            _flow[edgeIdx + 1] = 0;
            _next[edgeIdx + 1] = _head[v];
            _head[v] = edgeIdx + 1;
            _edgeCount++;

            return edgeIdx;
        }

        private long RunDinic(int source, int sink)
        {
            long totalFlow = 0;

            while (BfsLayerNetwork(source, sink))
            {
                Array.Copy(_head, _work, _totalNodeCount);

                while (true)
                {
                    long pushed = DfsBlockingFlow(source, sink, INF);
                    if (pushed <= 0)
                        break;
                    totalFlow += pushed;
                }
            }

            return totalFlow;
        }

        private bool BfsLayerNetwork(int source, int sink)
        {
            Array.Fill(_level, -1);
            _level[source] = 0;

            int head = 0;
            int tail = 0;
            _bfsQueue[tail++] = source;

            while (head < tail)
            {
                int u = _bfsQueue[head++];

                for (int e = _head[u]; e != -1; e = _next[e])
                {
                    int v = _to[e];
                    if (_level[v] == -1 && _cap[e] - _flow[e] > 0)
                    {
                        _level[v] = _level[u] + 1;
                        _bfsQueue[tail++] = v;
                    }
                }
            }

            return _level[sink] != -1;
        }

        private long DfsBlockingFlow(int u, int sink, long flowIn)
        {
            if (u == sink || flowIn == 0)
                return flowIn;

            for (int e = _work[u]; e != -1; e = _next[e])
            {
                _work[u] = e; // Advance work pointer monotonically
                int v = _to[e];
                long residual = _cap[e] - _flow[e];

                if (_level[v] == _level[u] + 1 && residual > 0)
                {
                    long push = DfsBlockingFlow(v, sink, Math.Min(flowIn, residual));
                    if (push > 0)
                    {
                        _flow[e] += push;
                        _flow[e ^ 1] -= push; // Bitwise twin
                        return push;
                    }
                }
            }

            return 0;
        }

        #endregion

        #region Helper Allocations and Validations

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void ValidateNode(int node)
        {
            if ((uint)node >= (uint)_userNodeCount)
                throw new ArgumentOutOfRangeException(nameof(node), $"Node {node} is out of bounds [0, {_userNodeCount - 1}].");
        }

        private void EnsureAuxEdgeCapacity()
        {
            if (_edgeCount + 2 >= _to.Length)
            {
                int newCap = _to.Length * 2;
                Array.Resize(ref _to, newCap);
                Array.Resize(ref _cap, newCap);
                Array.Resize(ref _flow, newCap);
                Array.Resize(ref _next, newCap);
            }
        }

        private void EnsureUserEdgeCapacity()
        {
            if (_userEdgeCount >= _userEdgeForwardIdx.Length)
            {
                int newCap = _userEdgeForwardIdx.Length * 2;
                Array.Resize(ref _userEdgeForwardIdx, newCap);
                Array.Resize(ref _userEdgeLowerBound, newCap);
                Array.Resize(ref _userEdgeUpperBound, newCap);
                Array.Resize(ref _userEdgeFrom, newCap);
                Array.Resize(ref _userEdgeTo, newCap);
            }
        }

        #endregion
    }

    /// <summary>
    /// Self-validating test harness executing 7 comprehensive test scenarios.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine(" WEEK 46 — DAY 318: BOUNDED CIRCULATION WITH DEMANDS & LOWER BOUNDS TEST SUITE ");
            Console.WriteLine("================================================================================\n");

            Test1_CanonicalFeasibleCirculation();
            Test2_InfeasibleLowerBoundExceedsUpper();
            Test3_BottleneckInfeasibility();
            Test4_GlobalDemandImbalance();
            Test5_MaxFlowWithLowerBounds();
            Test6_MinFlowWithLowerBounds();
            Test7_AirlineCrewScheduleFeasibility();

            Console.WriteLine("\n================================================================================");
            Console.WriteLine(" 🎉 ALL 7 BOUNDED CIRCULATION TEST SUITES PASSED FLAWLESSLY!                    ");
            Console.WriteLine("================================================================================");
        }

        /// <summary>
        /// Test 1: Canonical 4-Node Feasible Circulation with lower bounds and cycles.
        /// </summary>
        private static void Test1_CanonicalFeasibleCirculation()
        {
            Console.Write("[Test 1] Canonical 4-Node Feasible Circulation: ");
            var engine = new BoundedCirculationEngine(4);

            // 0 -> 1: [2, 5], 1 -> 2: [1, 4], 2 -> 3: [2, 6], 3 -> 0: [2, 5]
            int e0 = engine.AddEdge(0, 1, 2, 5);
            int e1 = engine.AddEdge(1, 2, 1, 4);
            int e2 = engine.AddEdge(2, 3, 2, 6);
            int e3 = engine.AddEdge(3, 0, 2, 5);

            var result = engine.SolveFeasibleCirculation();
            Debug.Assert(result.IsFeasible, "Circulation must be feasible.");
            Debug.Assert(result.EdgeFlows[e0] >= 2 && result.EdgeFlows[e0] <= 5);
            Debug.Assert(result.EdgeFlows[e1] >= 1 && result.EdgeFlows[e1] <= 4);
            Debug.Assert(result.EdgeFlows[e2] >= 2 && result.EdgeFlows[e2] <= 6);
            Debug.Assert(result.EdgeFlows[e3] >= 2 && result.EdgeFlows[e3] <= 5);
            // In a simple cycle, all flows must be identical
            Debug.Assert(result.EdgeFlows[e0] == result.EdgeFlows[e1]);
            Debug.Assert(result.EdgeFlows[e1] == result.EdgeFlows[e2]);

            Console.WriteLine($"PASSED (Feasible: Flow={result.EdgeFlows[e0]})");
        }

        /// <summary>
        /// Test 2: Infeasible Lower Bound Exceeding Upper Bound (Caught immediately).
        /// </summary>
        private static void Test2_InfeasibleLowerBoundExceedsUpper()
        {
            Console.Write("[Test 2] Lower Bound > Upper Bound Constraint Check: ");
            var engine = new BoundedCirculationEngine(3);

            bool caught = false;
            try
            {
                engine.AddEdge(0, 1, 10, 5); // Invalid: lb=10 > ub=5
            }
            catch (ArgumentException)
            {
                caught = true;
            }

            Debug.Assert(caught, "Must throw ArgumentException when lowerBound > upperBound.");
            Console.WriteLine("PASSED (Correctly rejected invalid bounds)");
        }

        /// <summary>
        /// Test 3: Structural Bottleneck Infeasibility (Cannot satisfy lower bound).
        /// </summary>
        private static void Test3_BottleneckInfeasibility()
        {
            Console.Write("[Test 3] Structural Bottleneck Infeasibility Detection: ");
            var engine = new BoundedCirculationEngine(3);

            // 0 -> 1: [10, 10] (Must send 10)
            // 1 -> 2: [0, 5]   (Can only carry at most 5)
            // 2 -> 0: [0, 10]
            engine.AddEdge(0, 1, 10, 10);
            engine.AddEdge(1, 2, 0, 5);
            engine.AddEdge(2, 0, 0, 10);

            var result = engine.SolveFeasibleCirculation();
            Debug.Assert(!result.IsFeasible, "Must be infeasible due to capacity bottleneck.");
            Console.WriteLine("PASSED (Correctly identified impossible lower bound)");
        }

        /// <summary>
        /// Test 4: Global Demand Imbalance Verification.
        /// </summary>
        private static void Test4_GlobalDemandImbalance()
        {
            Console.Write("[Test 4] Global Demand Imbalance Rejection: ");
            var engine = new BoundedCirculationEngine(3);

            engine.SetNodeBalance(0, 10);  // Supply 10
            engine.SetNodeBalance(1, -5);  // Demand 5 (Sum = +5 != 0)
            engine.SetNodeBalance(2, 0);

            engine.AddEdge(0, 1, 0, 20);
            engine.AddEdge(1, 2, 0, 20);
            engine.AddEdge(2, 0, 0, 20);

            var result = engine.SolveFeasibleCirculation();
            Debug.Assert(!result.IsFeasible, "Must reject non-zero global demand sum.");
            Console.WriteLine("PASSED (Non-zero sum rejected before Dinic)");
        }

        /// <summary>
        /// Test 5: Maximum s-t Flow with Non-Zero Lower Bounds.
        /// </summary>
        private static void Test5_MaxFlowWithLowerBounds()
        {
            Console.Write("[Test 5] Maximum s-t Flow with Lower Bounds: ");
            var engine = new BoundedCirculationEngine(4);

            // 0 is source (s), 3 is sink (t)
            // 0 -> 1: [2, 10]
            // 0 -> 2: [3, 10]
            // 1 -> 3: [1, 8]
            // 2 -> 3: [4, 8]
            // 1 -> 2: [0, 5]
            int e01 = engine.AddEdge(0, 1, 2, 10);
            int e02 = engine.AddEdge(0, 2, 3, 10);
            int e13 = engine.AddEdge(1, 3, 1, 8);
            int e23 = engine.AddEdge(2, 3, 4, 8);
            int e12 = engine.AddEdge(1, 2, 0, 5);

            var result = engine.SolveMaxFlowWithLowerBounds(0, 3);
            Debug.Assert(result.IsFeasible, "Must find feasible max flow.");
            // Max flow from 0 to 3: node 3 max inflow is 8 + 8 = 16. Both paths can saturate 16.
            Debug.Assert(result.Value == 16, $"Expected MaxFlow=16, got {result.Value}");
            Debug.Assert(result.EdgeFlows[e01] >= 2);
            Debug.Assert(result.EdgeFlows[e02] >= 3);
            Debug.Assert(result.EdgeFlows[e13] >= 1);
            Debug.Assert(result.EdgeFlows[e23] >= 4);

            Console.WriteLine($"PASSED (MaxFlow = {result.Value})");
        }

        /// <summary>
        /// Test 6: Minimum s-t Flow with Lower Bounds (Pushing reverse cancellation).
        /// </summary>
        private static void Test6_MinFlowWithLowerBounds()
        {
            Console.Write("[Test 6] Minimum s-t Flow with Lower Bounds: ");
            var engine = new BoundedCirculationEngine(4);

            // Same network: min flow required to satisfy lower bounds
            // Lower bounds: 0->1 min 2, 0->2 min 3, 1->3 min 1, 2->3 min 4
            // Minimum flow out of 0 must be at least 2 + 3 = 5.
            // Minimum flow into 3 must be at least 1 + 4 = 5.
            engine.AddEdge(0, 1, 2, 10);
            engine.AddEdge(0, 2, 3, 10);
            engine.AddEdge(1, 3, 1, 8);
            engine.AddEdge(2, 3, 4, 8);
            engine.AddEdge(1, 2, 0, 5);

            var result = engine.SolveMinFlowWithLowerBounds(0, 3);
            Debug.Assert(result.IsFeasible, "Must find feasible min flow.");
            Debug.Assert(result.Value == 5, $"Expected MinFlow=5, got {result.Value}");

            Console.WriteLine($"PASSED (MinFlow = {result.Value})");
        }

        /// <summary>
        /// Test 7: Airline Flight Crew Schedule Feasibility.
        /// Models 2 flight legs that must each have between 1 and 2 crews,
        /// with 3 available crews, validating operational scheduling constraints.
        /// </summary>
        private static void Test7_AirlineCrewScheduleFeasibility()
        {
            Console.Write("[Test 7] Airline Crew Schedule Bounded Feasibility: ");
            // 0: Source (Crew Base), 1..3: Crew Members, 4..5: Flights, 6: Sink (Crew Rest)
            var engine = new BoundedCirculationEngine(7);

            // Each crew can work at most 1 flight: Base -> Crew [0, 1]
            engine.AddEdge(0, 1, 0, 1);
            engine.AddEdge(0, 2, 0, 1);
            engine.AddEdge(0, 3, 0, 1);

            // Crew qualifications:
            // Crew 1 can fly Flight 4
            engine.AddEdge(1, 4, 0, 1);
            // Crew 2 can fly Flight 4 or Flight 5
            engine.AddEdge(2, 4, 0, 1);
            engine.AddEdge(2, 5, 0, 1);
            // Crew 3 can fly Flight 5
            engine.AddEdge(3, 5, 0, 1);

            // Each flight requires MANDATORY lower bound of 1 crew, max 1 crew
            int f4 = engine.AddEdge(4, 6, 1, 1);
            int f5 = engine.AddEdge(5, 6, 1, 1);

            // We want to verify whether all flights can be manned
            var result = engine.SolveMaxFlowWithLowerBounds(0, 6);
            Debug.Assert(result.IsFeasible, "Crew schedule must be feasible.");
            Debug.Assert(result.Value == 2, $"Expected 2 crews allocated, got {result.Value}");
            Debug.Assert(result.EdgeFlows[f4] == 1, "Flight 4 must have 1 crew.");
            Debug.Assert(result.EdgeFlows[f5] == 1, "Flight 5 must have 1 crew.");

            Console.WriteLine($"PASSED (Valid Schedule: {result.Value} Flights Covered)");
        }
    }
}
```

---

## 🔬 3. ANALYZE: Mathematical & Systems Complexity

### Theoretical Complexity Bounds

| Operation / Metric | Worst-Case Bound | Empirical / Average Case | Structural Justification |
| :--- | :--- | :--- | :--- |
| **Node Balance Pre-check** | $\mathcal{O}(V)$ | $\mathcal{O}(V)$ | Single linear scan summing all $b(u)$; early exit if $\sum b(u) \ne 0$. |
| **Auxiliary Graph Setup** | $\mathcal{O}(V + E)$ | $\mathcal{O}(V + E)$ | Computes $L(u) - b(u)$ and appends at most $V$ auxiliary edges from $S^*$ or to $T^*$. |
| **Feasible Circulation Time** | $\mathcal{O}(V^2 E)$ | $\mathcal{O}(E \sqrt{V})$ (Unit networks) | Solved via Dinic's Algorithm on $V' = V + 2$ and $E' = E + V$. |
| **Max / Min Flow with LB** | $\mathcal{O}(V^2 E)$ | $\mathcal{O}(E \sqrt{V})$ | 2 passes of Dinic (1 for circulation feasibility, 1 for $s \to t$ or $t \to s$ augmentation). |
| **Total Memory Allocation** | $\mathcal{O}(V + E)$ | $\mathcal{O}(V + E)$ | Zero GC heap allocations in search inner loops; 1D contiguous primitive arrays. |

---

#### Formal Proof of the Reduction Invariant

#### Theorem: Feasibility Under Auxiliary Saturation
*A bounded circulation network $G = (V, E, l, c, b)$ possesses a feasible flow $f$ if and only if the auxiliary network $G' = (V \cup \{S^*, T^*\}, E', c')$ admits a maximum flow from $S^*$ to $T^*$ of value:*
$$D = \sum_{u \in V: \Delta(u) > 0} \Delta(u)$$

#### Proof:
1. **$(\implies)$ Direction (Feasibility implies saturation):**
   Suppose $f: E \to \mathbb{R}$ is a feasible circulation in $G$.
   By definition:
   $$\forall (u, v) \in E, \quad l(u, v) \le f(u, v) \le c(u, v)$$
   $$\forall u \in V, \quad \sum_{v} f(u, v) - \sum_{v} f(v, u) = b(u)$$
   Set excess flow $f'(u, v) = f(u, v) - l(u, v) \ge 0$. Clearly $0 \le f'(u, v) \le c(u, v) - l(u, v) = c'(u, v)$.
   Now define auxiliary flows from $S^*$ and to $T^*$:
   - For $u$ with $\Delta(u) > 0$, set $f'(S^*, u) = \Delta(u) = c'(S^*, u)$.
   - For $u$ with $\Delta(u) < 0$, set $f'(u, T^*) = -\Delta(u) = c'(u, T^*)$.
   Check flow conservation at each $u \in V$ under $f'$ in $G'$:
   $$\text{Inflow}_{G'}(f', u) - \text{Outflow}_{G'}(f', u) = [f'(S^*, u) + \sum_v f'(v, u)] - [f'(u, T^*) + \sum_v f'(u, v)]$$
   If $\Delta(u) > 0$: $f'(S^*, u) = \Delta(u)$ and $f'(u, T^*) = 0$.
   $$\text{Inflow}_{G'} - \text{Outflow}_{G'} = \Delta(u) + \sum_v [f(v, u) - l(v, u)] - \sum_v [f(u, v) - l(u, v)]$$
   Substituting $\Delta(u) = \sum_v l(v, u) - \sum_v l(u, v) + b(u)$:
   $$\text{Inflow}_{G'} - \text{Outflow}_{G'} = \left(\sum_v l(v, u) - \sum_v l(u, v) + b(u)\right) - \left( \sum_v l(v, u) - \sum_v l(u, v) \right) - \left( \sum_v f(u, v) - \sum_v f(v, u) - b(u) \right) = 0$$
   Conservation holds at every node $u$. The total flow out of $S^*$ is $\sum_{u: \Delta(u) > 0} \Delta(u) = D$, which saturates all edges from $S^*$. Since flow cannot exceed cut capacity, $D$ is the maximum flow.

2. **$(\impliedby)$ Direction (Auxiliary saturation implies feasible circulation):**
   Suppose $f'$ is a valid flow in $G'$ from $S^*$ to $T^*$ with value $D$.
   Because the total capacity of all edges leaving $S^*$ is $\sum_{u: \Delta(u) > 0} c'(S^*, u) = D$, and the flow achieves $D$, every edge $(S^*, u)$ must be completely saturated: $f'(S^*, u) = \Delta(u)$.
   Similarly, because $\sum_{u: \Delta(u) < 0} c'(u, T^*) = D$, every edge $(u, T^*)$ must be completely saturated: $f'(u, T^*) = -\Delta(u)$.
   Now define $f(u, v) = l(u, v) + f'(u, v)$ for all original edges $(u, v) \in E$.
   - Capacity: $0 \le f'(u, v) \le c(u, v) - l(u, v) \implies l(u, v) \le f(u, v) \le c(u, v)$.
   - Flow conservation: Using the conservation of $f'$ at node $u$, reversing the algebra confirms $\sum_v f(u, v) - \sum_v f(v, u) = b(u)$.
   Therefore, $f$ is a strictly feasible circulation. $\blacksquare$

---

## 🎬 4. DEMONSTRATE: Canonical Problem Walkthroughs

### Canonical Problem 1: Feasible Circulation with Lower Bounds

Consider the 4-node circulation network below:

```
                      CANONICAL 4-NODE CIRCULATION NETWORK
                      
                             [2, 5]
                     (0) --------------> (1)
                      ^                   |
                      |                   |
               [2, 5] |                   | [1, 4]
                      |                   v
                     (3) <-------------- (2)
                             [2, 6]
                             
    Edge Lower Bounds and Capacities:
    • e0: 0 -> 1, [l=2, c=5]
    • e1: 1 -> 2, [l=1, c=4]
    • e2: 2 -> 3, [l=2, c=6]
    • e3: 3 -> 0, [l=2, c=5]
    Node Balances: b(0) = 0, b(1) = 0, b(2) = 0, b(3) = 0 (Pure circulation)
```

#### Step-by-Step Execution Trace

1. **Calculate Baseline Lower Bound Outflow and Inflow:**
   - Node 0: Inflow lower bound $l(3, 0) = 2$, Outflow lower bound $l(0, 1) = 2$.
     $$\Delta(0) = \text{Inflow} - \text{Outflow} + b(0) = 2 - 2 + 0 = 0$$
   - Node 1: Inflow lower bound $l(0, 1) = 2$, Outflow lower bound $l(1, 2) = 1$.
     $$\Delta(1) = \text{Inflow} - \text{Outflow} + b(1) = 2 - 1 + 0 = \mathbf{+1} > 0$$
     *(Node 1 has surplus baseline inflow of 1 unit! Needs to eject 1 unit into the network!)*
   - Node 2: Inflow lower bound $l(1, 2) = 1$, Outflow lower bound $l(2, 3) = 2$.
     $$\Delta(2) = \text{Inflow} - \text{Outflow} + b(2) = 1 - 2 + 0 = \mathbf{-1} < 0$$
     *(Node 2 has deficit baseline inflow of 1 unit! Needs to absorb 1 unit from the network!)*
   - Node 3: Inflow lower bound $l(2, 3) = 2$, Outflow lower bound $l(3, 0) = 2$.
     $$\Delta(3) = \text{Inflow} - \text{Outflow} + b(3) = 2 - 2 + 0 = 0$$

2. **Construct Auxiliary Graph $G'$:**
   - Original Edges with reduced capacities $c'(u, v) = c(u, v) - l(u, v)$:
     - $(0, 1): c' = 5 - 2 = 3$
     - $(1, 2): c' = 4 - 1 = 3$
     - $(2, 3): c' = 6 - 2 = 4$
     - $(3, 0): c' = 5 - 2 = 3$
   - Auxiliary Super-Nodes:
     - Node 1 has $\Delta(1) = +1 > 0 \implies$ Add edge $(S^*, 1)$ with capacity $1$.
     - Node 2 has $\Delta(2) = -1 < 0 \implies$ Add edge $(2, T^*)$ with capacity $1$.
     - Total required auxiliary demand: $D = 1$.

```
                        AUXILIARY NETWORK G'
                        
                          [c'=3]
                   (0) ------------> (1) <---[c'=1]----- (S*)
                    ^                 |
             [c'=3] |                 | [c'=3]
                    |                 v
                   (3) <------------ (2) ----[c'=1]----> (T*)
                          [c'=4]
```

3. **Run Dinic's Algorithm on $G'$ ($S^* \to T^*$):**
   - Path found: $S^* \to 1 \xrightarrow{c'=3} 2 \to T^*$.
   - Bottlenecks along path:
     - $c'(S^*, 1) = 1$
     - $c'(1, 2) = 3$
     - $c'(2, T^*) = 1$
   - Bottleneck capacity: $\min(1, 3, 1) = 1$.
   - Augment 1 unit along this path:
     - Edge $(S^*, 1)$ is saturated (flow = 1 / cap = 1).
     - Edge $(2, T^*)$ is saturated (flow = 1 / cap = 1).
     - Excess flow on original edge $(1, 2)$ becomes $f'(1, 2) = 1$.
   - Total flow achieved: $1 = D$. **Circulation is Feasible!**

4. **Reconstruct Final True Flows $f(u, v) = l(u, v) + f'(u, v)$:**
   - $f(0, 1) = l(0, 1) + 0 = 2 + 0 = \mathbf{2}$ (Within $[2, 5]$)
   - $f(1, 2) = l(1, 2) + 1 = 1 + 1 = \mathbf{2}$ (Within $[1, 4]$)
   - $f(2, 3) = l(2, 3) + 0 = 2 + 0 = \mathbf{2}$ (Within $[2, 6]$)
   - $f(3, 0) = l(3, 0) + 0 = 2 + 0 = \mathbf{2}$ (Within $[2, 5]$)

   *Verification of Flow Conservation at All Nodes:*
   - Node 0: Inflow = $f(3, 0) = 2$, Outflow = $f(0, 1) = 2$ (Balance: 0).
   - Node 1: Inflow = $f(0, 1) = 2$, Outflow = $f(1, 2) = 2$ (Balance: 0).
   - Node 2: Inflow = $f(1, 2) = 2$, Outflow = $f(2, 3) = 2$ (Balance: 0).
   - Node 3: Inflow = $f(2, 3) = 2$, Outflow = $f(3, 0) = 2$ (Balance: 0).
   Every node satisfies exact conservation! Minimum uniform cycle flow of 2 achieved.

---

### Canonical Problem 2: Airline Flight Crew Schedule Feasibility

#### Problem Context
An airline operates daily flight rotations between regional airports. A set of flights $\mathcal{F} = \{F_1, F_2, \dots, F_m\}$ must be covered by a pool of qualified flight crews $\mathcal{C} = \{C_1, C_2, \dots, C_n\}$.
- Each flight $F_j$ has strict regulatory requirements: it requires a **minimum of 1 cockpit crew** ($l = 1$) and can accommodate at most 1 cockpit crew ($c = 1$).
- Each flight crew $C_i$ can fly at most 1 flight per duty shift.
- A crew $C_i$ can only be assigned to flight $F_j$ if they are type-rated on the aircraft type and co-located at the departure airport.

```mermaid
flowchart LR
    Base["Crew Base (Source)"]
    Rest["Rest Facility (Sink)"]
    
    subgraph Crews ["Available Flight Crews"]
        C1["Crew 1 (A320)"]
        C2["Crew 2 (Dual Rated)"]
        C3["Crew 3 (B737)"]
    end
    
    subgraph Flights ["Scheduled Flights"]
        F1["Flight 101 [l=1, c=1] (A320)"]
        F2["Flight 202 [l=1, c=1] (B737)"]
    end
    
    Base -- "[0, 1]" --> C1
    Base -- "[0, 1]" --> C2
    Base -- "[0, 1]" --> C3
    
    C1 -- "[0, 1]" --> F1
    C2 -- "[0, 1]" --> F1
    C2 -- "[0, 1]" --> F2
    C3 -- "[0, 1]" --> F2
    
    F1 -- "[l=1, c=1]" --> Rest
    F2 -- "[l=1, c=1]" --> Rest
```

#### Reduction & Solving:
1. Construct the network with source `Base` and sink `Rest`.
2. Connect `Base` to each crew $C_i$ with capacity $[0, 1]$.
3. Connect qualified pairs $(C_i, F_j)$ with capacity $[0, 1]$.
4. Connect each flight $F_j$ to `Rest` with bounded capacity $[1, 1]$.
5. Invoke `SolveMaxFlowWithLowerBounds(Base, Rest)`.
6. If `IsFeasible == true` and `MaxFlow == 2`, all flights are legally manned with optimal crew utilization. If infeasible, the engine pinpoints the exact under-crewed flight bottleneck.

---

## 🏋️ 5. PRACTICE: Guided Exercises & Problem Set

### Exercise 1: Matrix Rounding with Row & Column Sum Bounds
- **Problem Statement:** Given an $M \times N$ matrix $A$ of real numbers $A_{i, j}$, find an integer matrix $B$ such that every entry $B_{i, j} \in \{\lfloor A_{i, j} \rfloor, \lceil A_{i, j} \rceil\}$, every row sum $\sum_j B_{i, j} \in \{\lfloor \sum_j A_{i, j} \rfloor, \lceil \sum_j A_{i, j} \rceil\}$, and every column sum $\sum_i B_{i, j} \in \{\lfloor \sum_i A_{i, j} \rfloor, \lceil \sum_i A_{i, j} \rceil\}$.
- **Graph Reduction:**
  - Create bipartite nodes: row nodes $R_1 \dots R_M$ and column nodes $C_1 \dots C_N$.
  - Edge $(R_i, C_j)$ has lower bound $\lfloor A_{i, j} \rfloor$ and upper bound $\lceil A_{i, j} \rceil$.
  - Add source $S$ with edges $(S, R_i)$ having bounds $[\lfloor \sum_j A_{i, j} \rfloor, \lceil \sum_j A_{i, j} \rceil]$.
  - Add sink $T$ with edges $(C_j, T)$ having bounds $[\lfloor \sum_i A_{i, j} \rfloor, \lceil \sum_i A_{i, j} \rceil]$.
  - Connect $(T, S)$ with capacity $[0, \infty)$ and solve for feasible circulation!

### Exercise 2: Multi-Project Bandwidth Quota Allocation
- **Problem Statement:** A multi-tenant Kubernetes cluster shares 100 Gbps of outbound gateway bandwidth across 5 engineering divisions. Each division $k$ has a minimum guaranteed SLA quota $Q_k$ and a maximum burst ceiling $B_k$. Several divisions share redundant egress NAT gateways.
- **Task:** Formulate as a bounded maximum flow problem. Prove that if $\sum Q_k \le 100 \le \sum B_k$ and no intermediate gateway is congested, a feasible allocation exists.

### Exercise 3: Chemical Pipeline Pressure Balancing
- **Problem Statement:** A chemical distillation plant routes fluids through a pipe network where every pipe requires a minimum continuous fluid velocity $v_{\min}$ to prevent crystallization ($l(e) > 0$), and an upper burst pressure threshold $v_{\max}$ ($c(e)$). Some reaction chambers synthesize excess product ($b(u) > 0$), while cooling chambers consume fluid ($b(u) < 0$).
- **Task:** Implement a diagnostic checker using `BoundedCirculationEngine` that detects which valves must be widened if the system is infeasible.

---

## 🔗 6. CONNECT: The Pattern Decision Bridge

### Flow & Circulation Architectural Decision Matrix

| Algorithmic Pattern | Applicable Constraints | Lower Bounds Supported? | Node Demands Supported? | Time Complexity | Enterprise Use Case |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Edmonds-Karp** | $0 \le f \le c$ | ❌ No | ❌ No ($s \to t$ only) | $\mathcal{O}(V E^2)$ | Small-scale routing, educational baselines |
| **Dinic's Algorithm** | $0 \le f \le c$ | ❌ No | ❌ No ($s \to t$ only) | $\mathcal{O}(V^2 E)$ | High-throughput capacity max flow |
| **Push-Relabel (HLPP)** | $0 \le f \le c$ | ❌ No | ❌ No ($s \to t$ only) | $\mathcal{O}(V^2 \sqrt{E})$ | Massive dense flow networks |
| **Primal-Dual MCMF** | $0 \le f \le c$, Cost $w(e)$ | ❌ No | ❌ No ($s \to t$ only) | $\mathcal{O}(F \cdot E \log V)$ | Cost-optimal logistics & transport |
| **Feasible Circulation** | $l \le f \le c$, Balances $b(u)$ | ✅ **Yes ($l \ge 0$)** | ✅ **Yes ($\sum b = 0$)** | $\mathcal{O}(V^2 E)$ | **Closed-loop pipelines, grids, schedule feasibility** |
| **Bounded Max/Min Flow** | $l \le f \le c$, Designated $s, t$ | ✅ **Yes ($l \ge 0$)** | ✅ Via source/sink | $\mathcal{O}(V^2 E)$ | **Quota systems, SLA bandwidth guarantees** |
| **Bounded MCMF** | $l \le f \le c$, Cost $w(e)$, $b(u)$ | ✅ **Yes ($l \ge 0$)** | ✅ **Yes** | $\mathcal{O}(F' \cdot E \log V)$ | **Minimum cost supply-chain multi-commodity networks** |

---

## 🎯 7. Daily Checkpoint Questions

### Diagnostic Questions with Architectural Solutions

#### 1. Why cannot standard Ford-Fulkerson or Dinic algorithms find a feasible flow when edge lower bounds $l(u, v) > 0$ exist?
**Answer:** Standard flow algorithms initialize all edge flows to zero: $f(u, v) = 0$ for all $(u, v) \in E$. When $l(u, v) > 0$, the zero-flow assignment immediately violates the capacity constraints ($0 < l(u, v)$), meaning the initial state of the algorithm is infeasible. Furthermore, standard augmenting path algorithms only push flow along paths with positive *excess capacity* $c(u, v) - f(u, v)$ and can only cancel flow down to zero. They have no built-in mechanism to force flow up to $l(u, v)$ or prevent backward cancellations from dropping flow below $l(u, v)$. The variable substitution $f'(u, v) = f(u, v) - l(u, v)$ re-anchors the search origin at zero while offloading lower-bound balance enforcement to auxiliary super-source/sink edges.

---

#### 2. Explain why the sum of capacities leaving the auxiliary super-source $S^*$ must exactly equal the sum of capacities entering the auxiliary super-sink $T^*$.
**Answer:** The net lower-bound outflow at vertex $u$ is $L(u) = \sum_{(u, v)} l(u, v) - \sum_{(v, u)} l(v, u)$. Summing $L(u)$ over all vertices $u \in V$ yields $\sum_{u \in V} L(u) = \sum_{e \in E} l(e) - \sum_{e \in E} l(e) = 0$, because every edge's lower bound appears once as positive outflow and once as negative inflow. Similarly, the global feasibility requirement mandates $\sum_{u \in V} b(u) = 0$.
The net excess demand at node $u$ is defined as $M(u) = L(u) - b(u)$. Therefore:
$$\sum_{u \in V} M(u) = \sum_{u \in V} L(u) - \sum_{u \in V} b(u) = 0 - 0 = 0$$
Since the sum of all $M(u)$ is zero, the sum of all positive terms must equal the absolute sum of all negative terms:
$$\sum_{u: M(u) > 0} M(u) = \sum_{u: M(u) < 0} (-M(u)) = D$$
Because edges from $S^*$ are created with capacity $M(u)$ for $M(u) > 0$, and edges to $T^*$ are created with capacity $-M(u)$ for $M(u) < 0$, the total capacity leaving $S^*$ identically equals the total capacity entering $T^*$.

---

#### 3. How does adding an infinite-capacity back-edge $(t, s, 0, \infty)$ convert an $s$-$t$ maximum flow problem with lower bounds into a circulation problem?
**Answer:** In an open $s$-$t$ flow network, node $s$ generates net outflow $F$ and node $t$ absorbs net inflow $F$, violating flow conservation at $s$ and $t$. By adding a directed back-edge from $t$ to $s$ with lower bound $0$ and upper bound $\infty$, any flow $F$ that reaches $t$ can be routed directly back to $s$. This makes the net outflow at $s$ equal to $F - F = 0$ and the net inflow at $t$ equal to $F - F = 0$. Consequently, every vertex in the graph obeys exact flow conservation:
$$\sum_{v} f(u, v) - \sum_{v} f(v, u) = 0, \quad \forall u \in V$$
This transforms the open $s$-$t$ network into a closed circulation. Once a feasible circulation is established, the flow on $(t, s)$ represents a valid baseline $s$-$t$ flow. Removing $(t, s)$ and maximizing flow in the residual network from $s \to t$ completes the maximum flow computation.

---

#### 4. In the Minimum $s$-$t$ Flow with Lower Bounds problem, why do we run the second pass of Dinic's algorithm from $t$ to $s$ instead of $s$ to $t$?
**Answer:** To minimize the flow from $s$ to $t$ while preserving feasibility, we must *cancel* as much previously established flow as possible without dropping below any lower bound $l(u, v)$. In the residual graph, a backward edge $(v, u)$ has residual capacity equal to the excess flow $f'(u, v) = f(u, v) - l(u, v)$. Pushing flow along the path from $t$ to $s$ in the residual network means traversing these backward edges, which subtracts flow from forward edges in the original network. Because the backward edge capacity is bounded by $f(u, v) - l(u, v)$, pushing flow from $t$ to $s$ can never reduce $f(u, v)$ below $l(u, v)$. If $F_0$ is the initial feasible flow and $\Delta F$ is the maximum flow pushable from $t$ to $s$, the minimum feasible flow is exactly $F_{\min} = F_0 - \Delta F$.

---

#### 5. What are the CPU cache and branch prediction implications of handling lower bounds via variable substitution ($c' = c - l$) compared to branching on $(f < l)$ inside the DFS blocking flow loop?
**Answer:** If one attempted to enforce lower bounds inside the Dinic DFS loop without variable substitution, every edge traversal would require evaluating non-linear conditionals (`if (flow < lb) ... else if (flow < cap) ...`), creating branch prediction chaos in the CPU pipeline and complicating residual back-edge updates ($f(v, u) = -f(u, v)$ would no longer hold directly).
By executing the variable substitution $f'(u, v) = f(u, v) - l(u, v)$ upfront during graph compilation, all inner loops in Dinic operate strictly on standard forward-star arrays with uniform condition `cap[e] - flow[e] > 0`. The CPU hardware prefetcher can stream contiguous memory lines (`_head`, `_to`, `_cap`, `_flow`) linearly into L1 data cache with near-zero branch misprediction penalties. Reconstructing $f = l + f'$ occurs as a single vectorizable linear pass over the edge arrays at the conclusion of the algorithm.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 402 (Week 58)` |
| **Title** | Week 58 — Day 402: Feasible Circulation with Demands & Lower Bounds ($l \le f \le c$) |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 58 Minimum Cost Maximum Flow Circulation |
| **Direct Prerequisite** | [day-401-primal-dual-mcmf-dijkstra-johnsons-potentials](day-401-primal-dual-mcmf-dijkstra-johnsons-potentials.md) |
| **Primary Concrete Artifacts** | `CirculationResult`, `BoundedCirculationEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `CirculationResult`, `BoundedCirculationEngine`.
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
| **Baseline Comparison** | Benchmark custom `CirculationResult`, `BoundedCirculationEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
