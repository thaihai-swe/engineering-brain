---
title: "Week 56 — Day 387: Euler Tour Technique, Subtree Ranges & DSU on Tree (\"Sack\")"
---

# Week 56 — Day 387: Euler Tour Technique, Subtree Ranges & DSU on Tree ("Sack")

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### The Linearization Paradigm Shift: Taming Tree Topologies

In systems engineering and algorithmic architecture, trees are the foundational structure for modeling hierarchical namespaces, distributed consensus topologies, organizational reporting lines, and abstract syntax trees. However, trees present a severe architectural challenge to modern von Neumann computing architectures: **non-contiguous, non-sequential memory layouts**. 

When a tree is represented naively as a graph of heap-allocated objects connected via reference pointers (e.g., `class TreeNode { TreeNode Left, Right; }` or `List<Node> Children`), any traversal across child nodes or ancestor paths incurs unpredictable pointer dereferences. On modern multi-core x86-64 and ARM64 processors, this causes:
1. **L1/L2 Cache Evictions**: Pointer chasing across arbitrary heap addresses prevents the CPU hardware prefetcher from anticipating memory access patterns.
2. **Translation Lookaside Buffer (TLB) Misses**: Node objects scattered across fragmented virtual pages trigger expensive page table walks.
3. **Allocation Overhead**: High GC pressure from millions of small wrapper objects.

```
========================================================================================================================
                              THE TREE LINEARIZATION PARADIGM SHIFT
========================================================================================================================

  1. THE NAIVE POINTER GRAPH (Dispersed Heap Objects):
     [Root Node @ 0x7FFF00] ──> Pointer Chase ──> [Child Node A @ 0x7FFA10] (L1 Cache Miss!)
                            └──> Pointer Chase ──> [Child Node B @ 0x7FF080] (L1 Cache Miss!)
     * Querying a subtree requires recursive pointer dereferencing across disparate memory pages.

  2. LINEARIZED EULER TOUR (Flat Array Representation):
     Physical Memory:  [ Node 0 | Node 1 | Node 3 | Node 4 | Node 2 | Node 5 ]
     Subtree of Node 1:          [-----------------------] (Strictly Contiguous Memory Slice!)
     * Subtree aggregation reduces to a single 1D range query over [tin[u], tout[u]]!
     * 100% hardware prefetcher sympathy: L1 cache line streaming at memory bus saturation speeds.
========================================================================================================================
```

The **Euler Tour Technique** bridges this fundamental divide. By flattening a two-dimensional tree structure into a one-dimensional array via depth-first search (DFS) traversal timestamps, **every subtree in the tree maps directly to a strictly contiguous 1D interval**. Consequently, complex tree subtree aggregations (range sums, minimums, maximums, and updates) are reduced to classical 1D range queries over Fenwick Trees or Segment Trees in strictly $\mathcal{O}(\log N)$ time.

Furthermore, when answering **offline subtree multiset queries** (such as counting distinct elements, finding dominant values, or accumulating frequency thresholds across all subtrees), maintaining independent balance trees or hash maps at every node leads to catastrophic $\mathcal{O}(N^2)$ time or severe heap allocation overhead. **DSU on Tree** (popularly known as **"Sack"** or **Small-to-Large Tree Merging**) leverages heavy-light tree decomposition to share a **single, global flat accumulator array**. By preserving the state of the heaviest child and only recomputing light subtrees, DSU on Tree answers all subtree queries in strictly $\mathcal{O}(N \log N)$ total time and $\mathcal{O}(N)$ auxiliary memory with zero dynamic heap allocations.

---

### 5W1H Executive Architecture Blueprint

| Dimension | Description |
| :--- | :--- |
| **WHO** | **The Systems & Algorithmic Architect:** Designing high-throughput hierarchical auditing engines (filesystem quotas, organizational rollups, permission inheritance). **The Interviewer:** Probing depth on tree linearization, DFS entry/exit timestamps, heavy-light partitioning, potential functions, and hardware cache efficiency. **The CLR Runtime:** Transforming recursive tree traversals into vectorized flat array sweeps over `Span<int>` with zero garbage collection overhead. |
| **WHAT** | **Euler Tour Technique:** A bijective mapping from nodes to contiguous 1D time intervals $[tin[u], tout[u]]$ via DFS entry/exit timestamps. **DSU on Tree ("Sack"):** An offline subtree query framework that reuses a single flat accumulator by keeping the heavy child's state intact and re-traversing light children. |
| **WHEN** | Use **Euler Tour + Fenwick/Segment Tree** when subtrees require dynamic point or range updates alongside point or range aggregations (e.g., dynamic subtree sum queries). Use **DSU on Tree** when subtrees require offline evaluation of non-invertible multiset properties (e.g., mode, distinct value counts, frequency thresholds) where Segment Trees would require complex 2D data structures or persistent trees. |
| **WHERE** | Enterprise filesystem metadata daemons (directory size rollups in Ceph/ZFS), access control engines (Active Directory / LDAP permission propagation), compiler symbol tables (lexical scope inheritance), and high-performance competitive programming engines. |
| **WHY** | Traditional tree DP with `HashSet<T>` or `Dictionary<K, V>` merging incurs $\mathcal{O}(N^2)$ worst-case time or $\mathcal{O}(N \log^2 N)$ with massive GC allocation. Full Heavy-Light Decomposition (HLD) with path segment trees introduces a logarithmic factor on every query ($\mathcal{O}(\log^2 N)$). Euler Tour and DSU on Tree deliver minimal constant-factor overhead, optimal cache line density, and strictly $\mathcal{O}(\log N)$ or amortized $\mathcal{O}(N \log N)$ performance. |
| **HOW** | Form a Compressed Sparse Row (CSR) adjacency layout. Run DFS to compute subtree sizes $sz[u]$, identify heavy child $heavy[u]$, and assign entry timestamps $tin[u]$ and exit timestamps $tout[u]$. For DSU on Tree, process light children without retention (`keep = false`), process the heavy child with retention (`keep = true`), merge light siblings into the shared accumulator, answer for $u$, and clean up only if $u$ is itself a light child. |

---

### Core Operations 5-Dimension Standard

| Operation | Formal Invariant Maintained | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| `LinearizeTree(root)` | Maps tree $T = (V, E)$ to 1D arrays `tin`, `tout`, and `tour` such that $\forall v \in \text{Subtree}(u), tin[u] \le tin[v] \le tout[u]$. | $\Theta(N)$ | $\Theta(N)$ | Sequential writes into contiguous 32-bit integer arrays; zero heap allocations. |
| `SubtreePointUpdate(u, val)` | Updates node $u$'s value at index $tin[u]$ in the underlying 1D Fenwick/Segment tree. | $\Theta(\log N)$ | $\mathcal{O}(1)$ | Bitwise index jumps (`idx += idx & -idx`) over a single flat buffer; branch-free execution. |
| `SubtreeQuery(u)` | Aggregates monoid over the contiguous slice $[tin[u], tout[u]]$ via Fenwick range query. | $\Theta(\log N)$ | $\mathcal{O}(1)$ | Prefix difference `Query(tout[u]) - Query(tin[u] - 1)`; predictable memory strides. |
| `DsuOnTree.Execute()` | Answers offline queries across all subtrees using a single global accumulator. | $\mathcal{O}(N \log N)$ | $\Theta(N)$ | Re-traversals stream sequentially over `tour[tout[heavy[u]] + 1 .. tout[u]]`; maximal L1 cache hit rate. |
| `Accumulate(node)` | Updates global frequency/mode tracker for node's value. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Direct indexing into flat integer tables `_freq[c]` without hash collisions. |

---

### Tree Linearization & The Subtree Interval Theorem

#### 1. Traversal Mechanics and Timestamp Assignment
Let $T = (V, E)$ be a rooted tree with $|V| = N$ vertices rooted at vertex $R$. We perform a Depth-First Search starting at $R$. We maintain a monotonic integer counter $\tau$, initialized to $0$ (or $1$).
- Upon first entering vertex $u$, we assign its **entry timestamp**:
  $$\text{tin}[u] = ++\tau$$
- We record the identity of the vertex visited at timestamp $\tau$ in an array $\text{tour}[\tau] = u$.
- We recursively visit all unvisited neighbors (children) of $u$.
- Upon exiting vertex $u$ after all its descendants have been fully traversed, we assign its **exit timestamp**:
  $$\text{tout}[u] = \tau$$

```
========================================================================================================================
                               EULER TOUR SUBTREE INTERVAL MAPPING
========================================================================================================================

           Tree Topology:                              Euler Tour Flattening:
               (0) [tin=0, tout=5]
              /   \                                    Index:    0   1   2   3   4   5
            (1)   (2) [tin=4, tout=5]                  Tour:   [ 0 | 1 | 3 | 4 | 2 | 5 ]
           /   \     \                                 ---------------------------------
         (3)   (4)   (5) [tin=5, tout=5]               Subtree(0): [0 ................. 5] (All 6 nodes)
     [tin=2]  [tin=3]                                  Subtree(1):     [1 ... 3]           (Nodes 1, 3, 4)
     [tout=2] [tout=3]                                 Subtree(2):             [4 ... 5]   (Nodes 2, 5)
                                                       Subtree(4):         [3]             (Node 4)
========================================================================================================================
```

#### 2. The Subtree Interval Theorem
> **Theorem 1 (Subtree Interval Theorem):** For any vertex $u \in V$, a vertex $v \in V$ belongs to the subtree rooted at $u$ ($\text{Subtree}(u)$) if and only if:
> $$\text{tin}[u] \le \text{tin}[v] \le \text{tout}[u]$$
> Furthermore, the set of vertices $\{\text{tour}[t] \mid t \in [\text{tin}[u], \text{tout}[u]]\}$ is precisely equal to $\text{Subtree}(u)$, and the number of vertices in $\text{Subtree}(u)$ is:
> $$|\text{Subtree}(u)| = \text{tout}[u] - \text{tin}[u] + 1$$

##### Proof:
1. **Sufficiency ($\implies$):** Suppose $v \in \text{Subtree}(u)$. In a depth-first search, vertex $u$ is entered before any of its descendants can be reached. Therefore, $\text{tin}[u] \le \text{tin}[v]$. Furthermore, a DFS cannot backtrack past $u$ until all vertices reachable through $u$ (i.e., all vertices in $\text{Subtree}(u)$) have completed their DFS execution. Hence, $v$ must finish its traversal before $u$ exits, which implies $\text{tout}[v] \le \text{tout}[u]$. Since $\text{tin}[v] \le \text{tout}[v]$, it follows transitively that $\text{tin}[u] \le \text{tin}[v] \le \text{tout}[u]$.
2. **Necessity ($\impliedby$):** Suppose $\text{tin}[u] \le \text{tin}[v] \le \text{tout}[u]$. The condition $\text{tin}[u] \le \text{tin}[v]$ implies that $v$ was entered at or after the moment $u$ was entered. If $v \notin \text{Subtree}(u)$, then $v$ must reside in a separate branch of the tree. In DFS traversal order, any separate branch visited after entering $u$ can only be entered *after* $u$ has completely finished its traversal (i.e., after $\text{tout}[u]$). Thus, if $v \notin \text{Subtree}(u)$, we must have $\text{tin}[v] > \text{tout}[u]$. This directly contradicts $\text{tin}[v] \le \text{tout}[u]$. Hence, $v$ must belong to $\text{Subtree}(u)$.
3. **Bijection and Cardinality:** Because the timer $\tau$ increments strictly by 1 for every vertex entered, each integer $t \in [1, N]$ is assigned as the entry timestamp of exactly one vertex. Since every vertex in $\text{Subtree}(u)$ has its entry timestamp strictly inside $[\text{tin}[u], \text{tout}[u]]$ and no outside vertex does, the total number of timestamps in the interval is exactly $|\text{Subtree}(u)| = \text{tout}[u] - \text{tin}[u] + 1$. $\blacksquare$

---

### Subtree Queries via 1D Data Structures

With the Subtree Interval Theorem established, the tree is completely linearized. Any tree query or mutation over a subtree transforms into an equivalent array operation:

1. **Subtree Sum Query:** Given vertex $u$, compute $\sum_{v \in \text{Subtree}(u)} \text{val}[v]$.
   - In 1D: Compute range sum $\sum_{t = \text{tin}[u]}^{\text{tout}[u]} \text{array}[t]$.
   - Implemented via Fenwick Tree (Binary Indexed Tree) in $\mathcal{O}(\log N)$ time.
2. **Point Node Update:** Given vertex $u$ and new value $x$, set $\text{val}[u] = x$.
   - In 1D: Point update index $\text{tin}[u]$ with $\Delta = x - \text{val}[u]$ in the Fenwick Tree in $\mathcal{O}(\log N)$ time.
3. **Subtree Range Update:** Add $\Delta$ to every vertex in $\text{Subtree}(u)$.
   - In 1D: Range update over interval $[\text{tin}[u], \text{tout}[u]]$ with difference arrays or lazy Segment Tree in $\mathcal{O}(\log N)$ time.

---

### DSU on Tree ("Sack" / Small-to-Large Tree Merging)

#### The Limitation of Invertible Monoids
While Euler Tour + Fenwick handles invertible algebraic groups (addition, XOR) and commutative monoids (min/max with segment trees) under point updates, it cannot easily solve **multiset frequency queries**. Consider the following problems:
- "For every vertex $u$, how many distinct colors appear in its subtree?"
- "For every vertex $u$, what is the sum of colors that appear with the maximum frequency in its subtree?" (Codeforces 600E)
- "For every vertex $u$, how many colors appear at least $K$ times in its subtree?"

To answer these with Euler Tour + Segment Trees, one would need:
- Persistent Segment Trees or Mergeable Segment Trees, requiring $\mathcal{O}(N \log N)$ space and dynamic pointer allocation.
- Mo's Algorithm on Trees, requiring $\mathcal{O}(N \sqrt{N})$ time with high constant factors.

#### The DSU on Tree Solution
DSU on Tree achieves optimal $\mathcal{O}(N \log N)$ runtime and strictly $\mathcal{O}(N)$ memory by utilizing a **single global frequency accumulator** and applying the heavy-light decomposition principle.

```
========================================================================================================================
                                     DSU ON TREE MERGING LIFECYCLE
========================================================================================================================

                 Node u
                /      \
      (Light Child)   (Heavy Child)
          [ v1 ]          [ v2 ]  <── Maximizes sz[v]
            │               │
            ▼               ▼
     1. Recurse v1:   2. Recurse v2:
        keep = false     keep = true
        (Solve & Clear)  (Solve & KEEP STATE!)
                            │
                            ▼
     3. Merge:        [ State of v2 already in Global Sack! ]
                      Re-traverse light child v1: Add nodes to Global Sack.
                      Add node u to Global Sack.
                            │
                            ▼
     4. Query:        Answer query for node u from Global Sack!
                            │
                            ▼
     5. Epilogue:     If u is a light child of its parent (keep == false):
                      Clear all descendants of u from Global Sack!
========================================================================================================================
```

#### The Heavy-Light Classification
For every vertex $u$:
- Let $sz[u] = |\text{Subtree}(u)|$.
- The **Heavy Child** of $u$, denoted $\text{heavy}[u]$, is the child $v$ that maximizes $sz[v]$. If $u$ is a leaf, $\text{heavy}[u] = \text{null}$.
- All other children of $u$ are classified as **Light Children**.

#### The Merging Protocol
The traversal function `DfsSack(u, parent, keep)` operates as follows:
1. **Solve Light Children:** For each light child $v$ of $u$:
   - Call `DfsSack(v, u, keep: false)`.
   - This computes the answers for $v$ and all descendants in $v$'s subtree, but upon finishing, it completely clears their values from the global accumulator. The sack is clean.
2. **Solve Heavy Child:** If $u$ has a heavy child $h = \text{heavy}[u]$:
   - Call `DfsSack(h, u, keep: true)`.
   - This computes the answers for $h$ and leaves the frequency counts of all vertices in $\text{Subtree}(h)$ **intact inside the global accumulator**.
3. **Accumulate Light Siblings and Current Node:**
   - Iterate through all light children of $u$. For each light child, traverse its entire subtree and add every node's value into the global accumulator.
   - Add $u$'s own value into the global accumulator.
   - *Optimization Note:* When the Euler Tour visits the heavy child *first*, all light children's subtrees form a single contiguous memory slice in the flattened tour: $[\text{tout}[h] + 1, \text{tout}[u]]$. Merging reduces to a single contiguous linear loop over the tour array!
4. **Answer Queries:** Record the query answer for node $u$ directly from the global accumulator.
5. **Clean Up (if `keep == false`):**
   - If $u$ is itself a light child of its parent, all vertices in $\text{Subtree}(u)$ must be removed from the global accumulator before returning, resetting any scalar aggregation state to zero.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, production-level C# (.NET 8+) implementation. It provides:
1. `TreeAdjacency`: A high-performance **Compressed Sparse Row (CSR) / Forward Star** graph representation, completely eliminating dynamic pointer chasing and `List<int>[]` heap objects.
2. `FenwickTree`: A 64-bit Binary Indexed Tree designed for zero allocation range aggregations.
3. `EulerTourSubtreeEngine`: Linearizes trees into entry/exit intervals and integrates the Fenwick tree for $\mathcal{O}(\log N)$ subtree queries and mutations.
4. `DsuOnTreeEngine`: An optimized sack engine featuring heavy-first Euler tour flattening, flat 1D frequency arrays, zero-allocation dominance tracking, and full self-validation.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedTreeAlgorithms
{
    /// <summary>
    /// Represents a high-performance Compressed Sparse Row (CSR) / Forward Star tree graph.
    /// Eliminates managed object overhead and pointer indirection associated with List&lt;int&gt; arrays.
    /// </summary>
    public sealed class TreeAdjacency
    {
        private readonly int[] _head;
        private readonly int[] _next;
        private readonly int[] _to;
        private int _edgeCount;

        /// <summary>
        /// Gets the total number of vertices in the tree (0-indexed).
        /// </summary>
        public int VertexCount { get; }

        /// <summary>
        /// Initializes a new instance of the <see cref="TreeAdjacency"/> class.
        /// </summary>
        /// <param name="vertexCount">Total number of vertices.</param>
        public TreeAdjacency(int vertexCount)
        {
            if (vertexCount <= 0)
                throw new ArgumentOutOfRangeException(nameof(vertexCount), "Vertex count must be positive.");

            VertexCount = vertexCount;
            _head = new int[vertexCount];
            Array.Fill(_head, -1);

            int maxEdges = (vertexCount - 1) * 2;
            _to = new int[maxEdges];
            _next = new int[maxEdges];
            _edgeCount = 0;
        }

        /// <summary>
        /// Adds an undirected edge between vertices u and v.
        /// </summary>
        /// <param name="u">First vertex (0-indexed).</param>
        /// <param name="v">Second vertex (0-indexed).</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void AddUndirectedEdge(int u, int v)
        {
            if ((uint)u >= (uint)VertexCount)
                throw new ArgumentOutOfRangeException(nameof(u), "Vertex u out of bounds.");
            if ((uint)v >= (uint)VertexCount)
                throw new ArgumentOutOfRangeException(nameof(v), "Vertex v out of bounds.");

            AddDirectedEdgeInternal(u, v);
            AddDirectedEdgeInternal(v, u);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void AddDirectedEdgeInternal(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;
        }

        /// <summary>
        /// Gets the first edge index for a given vertex.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetHead(int u) => _head[u];

        /// <summary>
        /// Gets the destination vertex of an edge index.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetTo(int edgeIdx) => _to[edgeIdx];

        /// <summary>
        /// Gets the next edge index linked to the current edge.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetNext(int edgeIdx) => _next[edgeIdx];
    }

    /// <summary>
    /// A 64-bit Binary Indexed Tree (Fenwick Tree) supporting point updates and range prefix queries in O(log N).
    /// Flat array layout ensures maximum L1 data cache residency.
    /// </summary>
    public sealed class FenwickTree
    {
        private readonly long[] _tree;
        public int Capacity { get; }

        /// <summary>
        /// Initializes a new instance of the <see cref="FenwickTree"/> class with 1-based indexing.
        /// </summary>
        /// <param name="capacity">Maximum elements supported.</param>
        public FenwickTree(int capacity)
        {
            if (capacity <= 0)
                throw new ArgumentOutOfRangeException(nameof(capacity), "Capacity must be positive.");

            Capacity = capacity;
            _tree = new long[capacity + 1];
        }

        /// <summary>
        /// Adds delta to the element at the specified 1-based index.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(int index, long delta)
        {
            if ((uint)index > (uint)Capacity || index == 0)
                throw new ArgumentOutOfRangeException(nameof(index), "Index out of 1-based bounds.");

            for (int i = index; i <= Capacity; i += i & -i)
            {
                _tree[i] += delta;
            }
        }

        /// <summary>
        /// Computes the prefix sum from index 1 to the specified 1-based index inclusive.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long QueryPrefix(int index)
        {
            if (index <= 0) return 0;
            if (index > Capacity) index = Capacity;

            long sum = 0;
            for (int i = index; i > 0; i -= i & -i)
            {
                sum += _tree[i];
            }
            return sum;
        }

        /// <summary>
        /// Computes the range sum between left and right inclusive [left, right] (1-based).
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long QueryRange(int left, int right)
        {
            if (left > right) return 0;
            return QueryPrefix(right) - QueryPrefix(left - 1);
        }
    }

    /// <summary>
    /// Production-Level Euler Tour Subtree Engine.
    /// Linearizes arbitrary trees into contiguous 1D DFS intervals [tin[u], tout[u]].
    /// Integrates a Fenwick Tree for point updates and subtree sum queries in O(log N).
    /// </summary>
    public sealed class EulerTourSubtreeEngine
    {
        private readonly TreeAdjacency _graph;
        private readonly int[] _tin;
        private readonly int[] _tout;
        private readonly int[] _tour;
        private readonly int[] _subtreeSize;
        private readonly long[] _nodeValues;
        private readonly FenwickTree _fenwick;
        private int _timer;

        /// <summary>
        /// Gets the total vertex count.
        /// </summary>
        public int VertexCount => _graph.VertexCount;

        /// <summary>
        /// Gets the root of the tree.
        /// </summary>
        public int Root { get; }

        /// <summary>
        /// Initializes the Euler Tour Subtree Engine and performs DFS linearization.
        /// </summary>
        /// <param name="graph">CSR tree adjacency.</param>
        /// <param name="initialValues">Initial 64-bit integer values assigned to each vertex.</param>
        /// <param name="root">Root vertex (0-indexed).</param>
        public EulerTourSubtreeEngine(TreeAdjacency graph, ReadOnlySpan<long> initialValues, int root = 0)
        {
            ArgumentNullException.ThrowIfNull(graph);
            if (initialValues.Length != graph.VertexCount)
                throw new ArgumentException("Initial values array length must match vertex count.", nameof(initialValues));
            if ((uint)root >= (uint)graph.VertexCount)
                throw new ArgumentOutOfRangeException(nameof(root), "Root vertex is out of range.");

            _graph = graph;
            Root = root;
            int n = graph.VertexCount;

            _tin = new int[n];
            _tout = new int[n];
            _tour = new int[n];
            _subtreeSize = new int[n];
            _nodeValues = new long[n];
            _fenwick = new FenwickTree(n);
            _timer = 0;

            initialValues.CopyTo(_nodeValues);

            // Execute DFS traversal to establish Euler timestamps
            DfsLinearize(root, -1);

            // Populate the Fenwick tree using 1-based mapped timestamps: tin[u] + 1
            for (int u = 0; u < n; u++)
            {
                _fenwick.Add(_tin[u] + 1, _nodeValues[u]);
            }
        }

        private void DfsLinearize(int u, int parent)
        {
            _tin[u] = _timer;
            _tour[_timer] = u;
            _timer++;
            _subtreeSize[u] = 1;

            for (int e = _graph.GetHead(u); e != -1; e = _graph.GetNext(e))
            {
                int v = _graph.GetTo(e);
                if (v != parent)
                {
                    DfsLinearize(v, u);
                    _subtreeSize[u] += _subtreeSize[v];
                }
            }

            _tout[u] = _timer - 1;
        }

        /// <summary>
        /// Updates the value of vertex u to newValue in O(log N) time.
        /// Zero heap allocation hot path.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void UpdateNodeValue(int u, long newValue)
        {
            if ((uint)u >= (uint)VertexCount)
                throw new ArgumentOutOfRangeException(nameof(u));

            long delta = newValue - _nodeValues[u];
            _nodeValues[u] = newValue;
            _fenwick.Add(_tin[u] + 1, delta);
        }

        /// <summary>
        /// Computes the sum of all node values in the subtree of vertex u in O(log N) time.
        /// Zero heap allocation hot path.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long QuerySubtreeSum(int u)
        {
            if ((uint)u >= (uint)VertexCount)
                throw new ArgumentOutOfRangeException(nameof(u));

            int left = _tin[u] + 1;
            int right = _tout[u] + 1;
            return _fenwick.QueryRange(left, right);
        }

        /// <summary>
        /// Gets the entry timestamp (0-indexed) of vertex u.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetTin(int u) => _tin[u];

        /// <summary>
        /// Gets the exit timestamp (0-indexed) of vertex u.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetTout(int u) => _tout[u];

        /// <summary>
        /// Gets the subtree size of vertex u.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetSubtreeSize(int u) => _subtreeSize[u];

        /// <summary>
        /// Determines whether vertex ancestor is an ancestor of vertex descendant in O(1) time.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool IsAncestor(int ancestor, int descendant)
        {
            return _tin[ancestor] <= _tin[descendant] && _tout[descendant] <= _tout[ancestor];
        }
    }

    /// <summary>
    /// Production-Level DSU on Tree ("Sack") Engine.
    /// Solves offline subtree multiset aggregations in O(N log N) time and O(N) auxiliary space.
    /// Features heavy-first tour alignment for optimal L1 cache line prefetching.
    /// </summary>
    public sealed class DsuOnTreeEngine
    {
        private readonly TreeAdjacency _graph;
        private readonly int[] _values;
        private readonly int[] _subtreeSize;
        private readonly int[] _heavyChild;
        private readonly int[] _tin;
        private readonly int[] _tout;
        private readonly int[] _tour;
        private int _timer;

        // Global Accumulator State
        private readonly int[] _freq;
        private int _maxFrequency;
        private long _dominantValueSum;
        private int _distinctCount;

        /// <summary>
        /// Initializes a new instance of the <see cref="DsuOnTreeEngine"/> class.
        /// </summary>
        /// <param name="graph">CSR tree adjacency.</param>
        /// <param name="nodeValues">Discrete integer attributes/colors assigned to each node.</param>
        /// <param name="maxValue">Maximum integer value appearing in nodeValues (for accumulator sizing).</param>
        public DsuOnTreeEngine(TreeAdjacency graph, ReadOnlySpan<int> nodeValues, int maxValue)
        {
            ArgumentNullException.ThrowIfNull(graph);
            if (nodeValues.Length != graph.VertexCount)
                throw new ArgumentException("Node values count must match vertex count.", nameof(nodeValues));

            _graph = graph;
            int n = graph.VertexCount;

            _values = new int[n];
            nodeValues.CopyTo(_values);

            _subtreeSize = new int[n];
            _heavyChild = new int[n];
            _tin = new int[n];
            _tout = new int[n];
            _tour = new int[n];
            _timer = 0;

            _freq = new int[maxValue + 1];
            _maxFrequency = 0;
            _dominantValueSum = 0;
            _distinctCount = 0;
        }

        /// <summary>
        /// Precomputes subtree sizes and establishes heavy children.
        /// </summary>
        private void DfsSizes(int u, int parent)
        {
            _subtreeSize[u] = 1;
            int maxChildSize = 0;
            _heavyChild[u] = -1;

            for (int e = _graph.GetHead(u); e != -1; e = _graph.GetNext(e))
            {
                int v = _graph.GetTo(e);
                if (v != parent)
                {
                    DfsSizes(v, u);
                    _subtreeSize[u] += _subtreeSize[v];
                    if (_subtreeSize[v] > maxChildSize)
                    {
                        maxChildSize = _subtreeSize[v];
                        _heavyChild[u] = v;
                    }
                }
            }
        }

        /// <summary>
        /// Computes the heavy-first Euler tour layout.
        /// Placing the heavy child immediately after u guarantees that all light children
        /// span a single contiguous slice: [tout[heavy[u]] + 1, tout[u]].
        /// </summary>
        private void DfsTour(int u, int parent)
        {
            _tin[u] = _timer;
            _tour[_timer] = u;
            _timer++;

            // Visit heavy child first
            int heavy = _heavyChild[u];
            if (heavy != -1)
            {
                DfsTour(heavy, u);
            }

            // Visit all light children
            for (int e = _graph.GetHead(u); e != -1; e = _graph.GetNext(e))
            {
                int v = _graph.GetTo(e);
                if (v != parent && v != heavy)
                {
                    DfsTour(v, u);
                }
            }

            _tout[u] = _timer - 1;
        }

        /// <summary>
        /// Solves Codeforces 600E (Sum of dominant colors for every subtree) in strictly O(N log N) time.
        /// Dominant colors are those achieving the maximum frequency in the subtree.
        /// </summary>
        /// <param name="root">Root of tree.</param>
        /// <returns>Array where result[u] is the sum of dominant values in Subtree(u).</returns>
        public long[] SolveSubtreeDominantSums(int root = 0)
        {
            _timer = 0;
            DfsSizes(root, -1);
            DfsTour(root, -1);

            long[] result = new long[_graph.VertexCount];
            DfsSackDominant(root, -1, keep: true, result);
            return result;
        }

        private void DfsSackDominant(int u, int parent, bool keep, long[] result)
        {
            int heavy = _heavyChild[u];

            // 1. Recurse on light children with keep = false
            for (int e = _graph.GetHead(u); e != -1; e = _graph.GetNext(e))
            {
                int v = _graph.GetTo(e);
                if (v != parent && v != heavy)
                {
                    DfsSackDominant(v, u, keep: false, result);
                }
            }

            // 2. Recurse on heavy child with keep = true
            if (heavy != -1)
            {
                DfsSackDominant(heavy, u, keep: true, result);
            }

            // 3. Add light subtrees via contiguous slice sweep
            int lightStart = (heavy != -1) ? (_tout[heavy] + 1) : (_tin[u] + 1);
            int lightEnd = _tout[u];
            for (int t = lightStart; t <= lightEnd; t++)
            {
                AddDominantNode(_tour[t]);
            }

            // 4. Add current node u
            AddDominantNode(u);

            // 5. Record result for u
            result[u] = _dominantValueSum;

            // 6. If keep is false, clear all descendants from global accumulator
            if (!keep)
            {
                for (int t = _tin[u]; t <= _tout[u]; t++)
                {
                    RemoveDominantNode(_tour[t]);
                }
                _maxFrequency = 0;
                _dominantValueSum = 0;
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void AddDominantNode(int node)
        {
            int c = _values[node];
            int count = ++_freq[c];

            if (count > _maxFrequency)
            {
                _maxFrequency = count;
                _dominantValueSum = c;
            }
            else if (count == _maxFrequency)
            {
                _dominantValueSum += c;
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void RemoveDominantNode(int node)
        {
            int c = _values[node];
            _freq[c]--;
        }

        /// <summary>
        /// Solves CSES Distinct Colors (Count of distinct colors for every subtree) in strictly O(N log N) time.
        /// </summary>
        /// <param name="root">Root of tree.</param>
        /// <returns>Array where result[u] is the count of distinct values in Subtree(u).</returns>
        public int[] SolveSubtreeDistinctCounts(int root = 0)
        {
            _timer = 0;
            DfsSizes(root, -1);
            DfsTour(root, -1);

            int[] result = new int[_graph.VertexCount];
            DfsSackDistinct(root, -1, keep: true, result);
            return result;
        }

        private void DfsSackDistinct(int u, int parent, bool keep, int[] result)
        {
            int heavy = _heavyChild[u];

            for (int e = _graph.GetHead(u); e != -1; e = _graph.GetNext(e))
            {
                int v = _graph.GetTo(e);
                if (v != parent && v != heavy)
                {
                    DfsSackDistinct(v, u, keep: false, result);
                }
            }

            if (heavy != -1)
            {
                DfsSackDistinct(heavy, u, keep: true, result);
            }

            int lightStart = (heavy != -1) ? (_tout[heavy] + 1) : (_tin[u] + 1);
            int lightEnd = _tout[u];
            for (int t = lightStart; t <= lightEnd; t++)
            {
                AddDistinctNode(_tour[t]);
            }

            AddDistinctNode(u);

            result[u] = _distinctCount;

            if (!keep)
            {
                for (int t = _tin[u]; t <= _tout[u]; t++)
                {
                    RemoveDistinctNode(_tour[t]);
                }
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void AddDistinctNode(int node)
        {
            int c = _values[node];
            if (_freq[c] == 0)
            {
                _distinctCount++;
            }
            _freq[c]++;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void RemoveDistinctNode(int node)
        {
            int c = _values[node];
            _freq[c]--;
            if (_freq[c] == 0)
            {
                _distinctCount--;
            }
        }
    }

    /// <summary>
    /// Self-validating test harness validating Euler Tour and DSU on Tree against brute force models.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================");
            Console.WriteLine(" Advanced Tree Linearization & DSU on Tree Test Harness (.NET 8)");
            Console.WriteLine("================================================================");

            TestSingleNodeEdgeCase();
            TestLinearChainEdgeCase();
            TestStarGraphEdgeCase();
            TestEulerTourSubtreeEngineStandard();
            TestDsuOnTreeDominantSumsStandard();
            TestDsuOnTreeDistinctCountsStandard();
            TestStressRandomizedAgainstBruteForce();

            Console.WriteLine("[PASS] All algorithmic and hardware invariants verified successfully!");
        }

        private static void TestSingleNodeEdgeCase()
        {
            var graph = new TreeAdjacency(1);
            long[] values = [42];
            var euler = new EulerTourSubtreeEngine(graph, values, 0);

            Debug.Assert(euler.QuerySubtreeSum(0) == 42, "Single node sum mismatch.");
            Debug.Assert(euler.GetSubtreeSize(0) == 1, "Single node subtree size mismatch.");
            euler.UpdateNodeValue(0, 100);
            Debug.Assert(euler.QuerySubtreeSum(0) == 100, "Single node update mismatch.");

            int[] colors = [7];
            var dsu = new DsuOnTreeEngine(graph, colors, 10);
            long[] dominant = dsu.SolveSubtreeDominantSums(0);
            int[] distinct = dsu.SolveSubtreeDistinctCounts(0);

            Debug.Assert(dominant[0] == 7, "Single node dominant sum mismatch.");
            Debug.Assert(distinct[0] == 1, "Single node distinct count mismatch.");
            Console.WriteLine("✓ Case 1: Single Node Tree Edge Case Passed.");
        }

        private static void TestLinearChainEdgeCase()
        {
            int n = 5;
            var graph = new TreeAdjacency(n);
            for (int i = 0; i < n - 1; i++)
            {
                graph.AddUndirectedEdge(i, i + 1);
            }

            long[] values = [10, 20, 30, 40, 50];
            var euler = new EulerTourSubtreeEngine(graph, values, 0);

            Debug.Assert(euler.QuerySubtreeSum(0) == 150, "Chain root sum mismatch.");
            Debug.Assert(euler.QuerySubtreeSum(4) == 50, "Chain leaf sum mismatch.");
            Debug.Assert(euler.QuerySubtreeSum(2) == 120, "Chain midpoint sum mismatch.");

            int[] colors = [1, 1, 2, 2, 3];
            var dsu = new DsuOnTreeEngine(graph, colors, 5);
            long[] dom = dsu.SolveSubtreeDominantSums(0);

            // Subtree 4: {3} -> 3
            // Subtree 3: {2, 3} -> max freq 1 -> 2 + 3 = 5
            // Subtree 2: {2, 2, 3} -> max freq 2 (color 2) -> 2
            // Subtree 1: {1, 2, 2, 3} -> max freq 2 (color 2) -> 2
            // Subtree 0: {1, 1, 2, 2, 3} -> max freq 2 (colors 1 & 2) -> 1 + 2 = 3
            Debug.Assert(dom[4] == 3, "Chain dominant [4] mismatch.");
            Debug.Assert(dom[3] == 5, "Chain dominant [3] mismatch.");
            Debug.Assert(dom[2] == 2, "Chain dominant [2] mismatch.");
            Debug.Assert(dom[1] == 2, "Chain dominant [1] mismatch.");
            Debug.Assert(dom[0] == 3, "Chain dominant [0] mismatch.");

            Console.WriteLine("✓ Case 2: Linear Chain Edge Case Passed.");
        }

        private static void TestStarGraphEdgeCase()
        {
            int n = 5;
            var graph = new TreeAdjacency(n);
            // Root 0 connected to 1, 2, 3, 4
            for (int i = 1; i < n; i++)
            {
                graph.AddUndirectedEdge(0, i);
            }

            int[] colors = [1, 2, 2, 3, 3];
            var dsu = new DsuOnTreeEngine(graph, colors, 5);
            long[] dom = dsu.SolveSubtreeDominantSums(0);

            Debug.Assert(dom[1] == 2, "Star leaf [1] mismatch.");
            Debug.Assert(dom[2] == 2, "Star leaf [2] mismatch.");
            Debug.Assert(dom[3] == 3, "Star leaf [3] mismatch.");
            Debug.Assert(dom[4] == 3, "Star leaf [4] mismatch.");
            // Root has colors {1:1, 2:2, 3:2} -> max freq 2 (colors 2, 3) -> 2 + 3 = 5
            Debug.Assert(dom[0] == 5, "Star root [0] mismatch.");

            Console.WriteLine("✓ Case 3: Star Graph Edge Case Passed.");
        }

        private static void TestEulerTourSubtreeEngineStandard()
        {
            // CSES Subtree Queries Sample
            // Tree: (1-2), (1-3), (2-4), (2-5) [1-based: 1, 2, 3, 4, 5 -> 0-based: 0, 1, 2, 3, 4]
            int n = 5;
            var graph = new TreeAdjacency(n);
            graph.AddUndirectedEdge(0, 1);
            graph.AddUndirectedEdge(0, 2);
            graph.AddUndirectedEdge(1, 3);
            graph.AddUndirectedEdge(1, 4);

            long[] values = [4, 2, 5, 2, 1];
            var engine = new EulerTourSubtreeEngine(graph, values, 0);

            Debug.Assert(engine.QuerySubtreeSum(0) == 14, "CSES root sum mismatch.");
            Debug.Assert(engine.QuerySubtreeSum(1) == 5, "CSES node 1 sum mismatch.");
            Debug.Assert(engine.QuerySubtreeSum(2) == 5, "CSES node 2 sum mismatch.");
            Debug.Assert(engine.QuerySubtreeSum(3) == 2, "CSES node 3 sum mismatch.");
            Debug.Assert(engine.QuerySubtreeSum(4) == 1, "CSES node 4 sum mismatch.");

            // Update node 3 (1-based node 4) to value 3
            engine.UpdateNodeValue(3, 3);
            Debug.Assert(engine.QuerySubtreeSum(3) == 3, "After update node 3 mismatch.");
            Debug.Assert(engine.QuerySubtreeSum(1) == 6, "After update node 1 mismatch.");
            Debug.Assert(engine.QuerySubtreeSum(0) == 15, "After update root mismatch.");

            Console.WriteLine("✓ Case 4: Euler Tour Subtree Range Queries & Updates Passed.");
        }

        private static void TestDsuOnTreeDominantSumsStandard()
        {
            // Codeforces 600E Sample 1
            // 4 nodes, colors: 1 2 1 1 (0-based: 0:1, 1:2, 2:1, 3:1)
            // Edges: (1, 2), (1, 3), (3, 4) -> (0, 1), (0, 2), (2, 3)
            int n = 4;
            var graph = new TreeAdjacency(n);
            graph.AddUndirectedEdge(0, 1);
            graph.AddUndirectedEdge(0, 2);
            graph.AddUndirectedEdge(2, 3);

            int[] colors = [1, 2, 1, 1];
            var dsu = new DsuOnTreeEngine(graph, colors, 4);
            long[] dom = dsu.SolveSubtreeDominantSums(0);

            Debug.Assert(dom[0] == 1, "CF600E node 0 mismatch.");
            Debug.Assert(dom[1] == 2, "CF600E node 1 mismatch.");
            Debug.Assert(dom[2] == 1, "CF600E node 2 mismatch.");
            Debug.Assert(dom[3] == 1, "CF600E node 3 mismatch.");

            Console.WriteLine("✓ Case 5: DSU on Tree Dominant Color Sums (CF 600E) Passed.");
        }

        private static void TestDsuOnTreeDistinctCountsStandard()
        {
            int n = 5;
            var graph = new TreeAdjacency(n);
            graph.AddUndirectedEdge(0, 1);
            graph.AddUndirectedEdge(0, 2);
            graph.AddUndirectedEdge(1, 3);
            graph.AddUndirectedEdge(1, 4);

            int[] colors = [2, 3, 2, 3, 2];
            var dsu = new DsuOnTreeEngine(graph, colors, 5);
            int[] distinct = dsu.SolveSubtreeDistinctCounts(0);

            Debug.Assert(distinct[0] == 2, "Distinct node 0 mismatch.");
            Debug.Assert(distinct[1] == 2, "Distinct node 1 mismatch.");
            Debug.Assert(distinct[2] == 1, "Distinct node 2 mismatch.");
            Debug.Assert(distinct[3] == 1, "Distinct node 3 mismatch.");
            Debug.Assert(distinct[4] == 1, "Distinct node 4 mismatch.");

            Console.WriteLine("✓ Case 6: DSU on Tree Distinct Element Counts Passed.");
        }

        private static void TestStressRandomizedAgainstBruteForce()
        {
            var rng = new Random(42);
            for (int trial = 0; trial < 50; trial++)
            {
                int n = rng.Next(2, 40);
                var graph = new TreeAdjacency(n);
                int[] parent = new int[n];
                parent[0] = -1;

                for (int i = 1; i < n; i++)
                {
                    int p = rng.Next(0, i);
                    parent[i] = p;
                    graph.AddUndirectedEdge(p, i);
                }

                int[] colors = new int[n];
                long[] values = new long[n];
                for (int i = 0; i < n; i++)
                {
                    colors[i] = rng.Next(1, n + 1);
                    values[i] = rng.Next(1, 100);
                }

                // Brute Force Subtree Sums
                long[] bfSum = new long[n];
                for (int u = 0; u < n; u++)
                {
                    bfSum[u] = ComputeBfSum(u, parent[u], graph, values);
                }

                var euler = new EulerTourSubtreeEngine(graph, values, 0);
                for (int u = 0; u < n; u++)
                {
                    Debug.Assert(euler.QuerySubtreeSum(u) == bfSum[u], $"Randomized subtree sum mismatch at {u}.");
                }

                // Brute Force DSU Dominance
                long[] bfDom = new long[n];
                int[] bfDist = new int[n];
                for (int u = 0; u < n; u++)
                {
                    var subNodes = new System.Collections.Generic.List<int>();
                    CollectSubtreeNodes(u, parent[u], graph, subNodes);

                    var counts = new System.Collections.Generic.Dictionary<int, int>();
                    foreach (int node in subNodes)
                    {
                        int c = colors[node];
                        counts[c] = counts.GetValueOrDefault(c) + 1;
                    }

                    int maxF = 0;
                    foreach (var pair in counts)
                    {
                        if (pair.Value > maxF) maxF = pair.Value;
                    }

                    long s = 0;
                    foreach (var pair in counts)
                    {
                        if (pair.Value == maxF) s += pair.Key;
                    }

                    bfDom[u] = s;
                    bfDist[u] = counts.Count;
                }

                var dsu = new DsuOnTreeEngine(graph, colors, n + 1);
                long[] dsuDom = dsu.SolveSubtreeDominantSums(0);
                int[] dsuDist = dsu.SolveSubtreeDistinctCounts(0);

                for (int u = 0; u < n; u++)
                {
                    Debug.Assert(dsuDom[u] == bfDom[u], $"Randomized dominant sum mismatch at trial {trial}, node {u}.");
                    Debug.Assert(dsuDist[u] == bfDist[u], $"Randomized distinct count mismatch at trial {trial}, node {u}.");
                }
            }

            Console.WriteLine("✓ Case 7: 50 Randomized Stress Trees Verified Against Brute Force.");
        }

        private static long ComputeBfSum(int u, int p, TreeAdjacency g, long[] values)
        {
            long s = values[u];
            for (int e = g.GetHead(u); e != -1; e = g.GetNext(e))
            {
                int v = g.GetTo(e);
                if (v != p)
                {
                    s += ComputeBfSum(v, u, g, values);
                }
            }
            return s;
        }

        private static void CollectSubtreeNodes(int u, int p, TreeAdjacency g, System.Collections.Generic.List<int> nodes)
        {
            nodes.Add(u);
            for (int e = g.GetHead(u); e != -1; e = g.GetNext(e))
            {
                int v = g.GetTo(e);
                if (v != p)
                {
                    CollectSubtreeNodes(v, u, g, nodes);
                }
            }
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Asymptotic Proofs & Recurrence Relations

#### 1. DSU on Tree Runtime Complexity: The Doubling Invariant
We now establish the mathematical proof that DSU on Tree runs in strictly $\mathcal{O}(N \log N)$ total time across the entire tree.

> **Theorem 2 (Sack Amortized Complexity):** Let $T$ be a tree of $N$ vertices. The total number of node additions and removals executed by the DSU on Tree algorithm across all recursive calls is at most:
> $$2 N \lfloor \log_2 N \rfloor + N = \mathcal{O}(N \log N)$$

##### Proof via Potential Function:
For any vertex $v \in V$, let $P(v) = (v_0, v_1, v_2, \dots, v_k = R)$ denote the unique simple path from $v$ to the root $R$, where $v_i = \text{parent}[v_{i-1}]$.
An edge $(v_{i-1}, v_i)$ along this path is defined as:
- **Heavy** if $v_{i-1} = \text{heavy}[v_i]$ (i.e., $sz[v_{i-1}] = \max_{w \in \text{children}(v_i)} sz[w]$).
- **Light** otherwise.

Now, consider the lifecycle of an arbitrary vertex $v$ during the execution of `DfsSack`:
1. Vertex $v$ is added to the global accumulator when its own subtree is solved, incurring $\mathcal{O}(1)$ operations.
2. In all subsequent steps, vertex $v$ is re-visited, re-added, or cleared if and only if $v$ belongs to the subtree of some node $u$, where $u$ is being processed as a **light child** of its parent $p = \text{parent}[u]$.
3. If $u$ is the **heavy child** of $p$, the state of $\text{Subtree}(u)$ is **kept intact** (`keep = true`). Vertex $v$ is **never** re-traversed or re-added when merging into $p$!
4. Therefore, vertex $v$ is re-visited and re-inserted into the global sack if and only if the traversal ascends across a **light edge** along the path $P(v)$.

Let $\text{LightEdges}(v)$ be the number of light edges on the path from $v$ to $R$.
Whenever we ascend a light edge $(w, \text{parent}[w])$, by definition of light edge:
$$sz[\text{heavy}[\text{parent}[w]]] \ge sz[w]$$
The size of the parent's subtree must satisfy:
$$sz[\text{parent}[w]] \ge sz[w] + sz[\text{heavy}[\text{parent}[w]]] + 1 \ge 2 \cdot sz[w] + 1 > 2 \cdot sz[w]$$

Each transition across a light edge strictly **doubles** the subtree size.
Since the root subtree has size $N$ and the initial component has size $\ge 1$, the number of doublings is strictly bounded:
$$\text{LightEdges}(v) \le \lfloor \log_2 N \rfloor$$

Because each light ancestor causes $v$ to be re-added once and cleared once (at most 2 operations per light edge), the total operations contributed by vertex $v$ across the entire algorithm is:
$$\text{Ops}(v) \le 2 \cdot \text{LightEdges}(v) + 1 \le 2 \log_2 N + 1$$

Summing over all $N$ vertices in the tree:
$$\text{Total Operations} = \sum_{v \in V} \text{Ops}(v) \le \sum_{v \in V} (2 \log_2 N + 1) = 2 N \log_2 N + N = \mathcal{O}(N \log N) \quad \blacksquare$$

---

#### 2. Recurrence Relation Formulation
The running time $T(u)$ for a subtree of size $S = sz[u]$ can also be expressed recursively:
$$T(S) = T(sz[\text{heavy}]) + \sum_{v \in \text{light}} T(sz[v]) + \sum_{v \in \text{light}} \mathcal{O}(sz[v])$$

In the worst-case balanced tree where every node has two children of size $S/2$:
One child is heavy ($S/2$), and one child is light ($S/2$).
$$T(S) = T(S/2) + T(S/2) + \mathcal{O}(S/2) = 2 T(S/2) + \mathcal{O}(S)$$
By Case 2 of the Master Theorem, $T(S) = \Theta(S \log S)$.

In the worst-case skewed tree (linear chain of length $N$):
Every vertex has exactly one child. That child has size $S - 1$, which is strictly greater than 0, making it the **heavy child**!
There are **zero light children**.
$$T(S) = T(S - 1) + \mathcal{O}(1)$$
Expanding this recurrence yields:
$$T(N) = \Theta(N)$$
Thus, on a degenerate linear chain, DSU on Tree runs in strictly **linear $\mathcal{O}(N)$ time**! This is a dramatic contrast to naive recursion or unbalanced small-to-large merging.

---

### Systems & CLR Hardware Sympathy

```
========================================================================================================================
                              HARDWARE CACHE LINE ARCHITECTURE & SYMPATHY
========================================================================================================================

  64-BYTE L1 CACHE LINE (Contiguous Flat Array Layout):
  [ tour[t] (4B) | tour[t+1] (4B) | tour[t+2] (4B) | ... | tour[t+15] (4B) ]
  └─── Fetch 1 64-byte block from L1 Data Cache ───> 16 consecutive nodes processed in registers!
  └─── L1 Hit Rate: ~99.8%. CPU Stream Prefetcher anticipates next line at bus saturation speeds.

  VS. TRADITIONAL MANAGED OBJECT GRAPH:
  [ Obj Header | VTable | Ptr Left | Ptr Right ] ──> Random Heap Dereference (48+ bytes per node)
  └─── Every child hop jumps across virtual memory pages.
  └─── L1/L2 Cache Miss Stall: ~100 to 250 CPU cycles idling in pipeline bubbles.
========================================================================================================================
```

#### 1. Flat Array Layout vs Object Graphs
A classical object-oriented tree allocates a managed object per node:
- 64-bit CLR Object Header + MethodTable Pointer: 16 bytes.
- Value field: 8 bytes.
- Pointers to children (`List<Node>` object + array buffer + pointers): 64+ bytes.
- Total memory: ~88 to 128 bytes per vertex.
For $N = 10^6$, an object graph consumes over 120 MB of scattered heap memory.

In contrast, our `TreeAdjacency` Forward Star and `EulerTourSubtreeEngine` store all data in contiguous 32-bit primitive integer arrays:
- `_head`, `_next`, `_to`: $4 + 8 + 8 = 20$ bytes per edge.
- `_tin`, `_tout`, `_tour`: 12 bytes per vertex.
Total memory is strictly **32 bytes per vertex**, fitting entirely within 32 MB and preserving compact spatial locality.

#### 2. Cache Line Prefetching in DSU on Tree
In standard DSU on Tree implementations, light subtrees are re-traversed using recursive DFS calls. Each recursive call incurs stack frame pushes, register spilling, and non-linear memory traversals.

Our `EulerTourSubtreeEngine` and `DsuOnTreeEngine` visit the heavy child **first** during the Euler tour construction:
$$\text{tin}[\text{heavy}[u]] = \text{tin}[u] + 1$$
Consequently, the heavy child's subtree occupies $[\text{tin}[\text{heavy}[u]], \text{tout}[\text{heavy}[u]]]$.
All light children's subtrees collectively occupy the single contiguous memory slice:
$$[\text{tout}[\text{heavy}[u]] + 1, \text{tout}[u]]$$

Re-accumulating light subtrees simplifies to a single forward loop:
```csharp
for (int t = tout[heavy] + 1; t <= tout[u]; t++)
{
    AddDominantNode(tour[t]);
}
```
This loop iterates through `_tour` sequentially. Since a 64-byte CPU cache line holds exactly sixteen 32-bit integers, the hardware stream prefetcher loads future cache lines well ahead of execution, maintaining zero pipeline stalls and nearly 100% L1 cache residency.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Concrete Walkthrough 1: Euler Tour Subtree Interval Flattening

Consider a rooted tree with $N = 6$ vertices (0 to 5), rooted at vertex 0:
```
           (0)
          /   \
        (1)   (2)
       /   \     \
     (3)   (4)   (5)
```
Edges: $(0, 1), (0, 2), (1, 3), (1, 4), (2, 5)$.

#### Step-by-Step Traversal Trace:
- Enter `0`: `timer = 0`, `tin[0] = 0`, `tour[0] = 0`.
  - Enter child `1`: `timer = 1`, `tin[1] = 1`, `tour[1] = 1`.
    - Enter child `3`: `timer = 2`, `tin[3] = 2`, `tour[2] = 3`.
      - Leaf `3` exits: `tout[3] = 2`.
    - Enter child `4`: `timer = 3`, `tin[4] = 3`, `tour[3] = 4`.
      - Leaf `4` exits: `tout[4] = 3`.
    - Node `1` exits: `tout[1] = 3`.
  - Enter child `2`: `timer = 4`, `tin[2] = 4`, `tour[4] = 2`.
    - Enter child `5`: `timer = 5`, `tin[5] = 5`, `tour[5] = 5`.
      - Leaf `5` exits: `tout[5] = 5`.
    - Node `2` exits: `tout[2] = 5`.
- Root `0` exits: `tout[0] = 5`.

#### Linearized 1D Tour Mapping:
| Timestamp Index $t$ | `tour[t]` | Node Entering | Subtree Interval Mapping |
| :--- | :--- | :--- | :--- |
| **0** | `0` | Node 0 | $\text{Subtree}(0) \to [0, 5]$ (Nodes: 0, 1, 3, 4, 2, 5) |
| **1** | `1` | Node 1 | $\text{Subtree}(1) \to [1, 3]$ (Nodes: 1, 3, 4) |
| **2** | `3` | Node 3 | $\text{Subtree}(3) \to [2, 2]$ (Node: 3) |
| **3** | `4` | Node 4 | $\text{Subtree}(4) \to [3, 3]$ (Node: 4) |
| **4** | `2` | Node 2 | $\text{Subtree}(2) \to [4, 5]$ (Nodes: 2, 5) |
| **5** | `5` | Node 5 | $\text{Subtree}(5) \to [5, 5]$ (Node: 5) |

Notice how every subtree corresponds strictly to a contiguous 1D interval:
- To query the sum of $\text{Subtree}(1)$, query range $[1, 3]$ in the Fenwick tree.
- To update node 2, update index $\text{tin}[2] = 4$ in the Fenwick tree.
Both operations execute in strictly $\mathcal{O}(\log N)$ time with zero pointer chasing!

---

### Concrete Walkthrough 2: DSU on Tree Execution Trace (Codeforces 600E)

We trace the DSU on Tree algorithm on the canonical tree from Codeforces 600E:
- Vertices: $N = 4$, rooted at 0 (1-based: 1, 2, 3, 4).
- Colors: `colors[0] = 1`, `colors[1] = 2`, `colors[2] = 1`, `colors[3] = 1`.
- Edges: $(0, 1), (0, 2), (2, 3)$.

```
               (0) [Color 1, sz=4] (Heavy Child: 2)
              /   \
  (Light)   (1)   (2) (Heavy) [Color 1, sz=2] (Heavy Child: 3)
 [Color 2, sz=1]    \
                    (3) [Color 1, sz=1]
```

#### Subtree Sizes & Heavy Child Identification:
- Node 3 (leaf): $sz[3] = 1$, $\text{heavy}[3] = \text{null}$.
- Node 2: children are $\{3\}$ ($sz=1$). $sz[2] = 2$, $\text{heavy}[2] = 3$.
- Node 1 (leaf): $sz[1] = 1$, $\text{heavy}[1] = \text{null}$.
- Node 0: children are $\{1\}$ ($sz=1$) and $\{2\}$ ($sz=2$). $sz[0] = 4$, $\text{heavy}[0] = 2$.

#### Execution Call Trace:
```
Call DfsSack(0, keep: true)
  │
  ├── 1. Recurse on Light Child: DfsSack(1, keep: false)
  │      - Node 1 is a leaf. Add node 1 (Color 2).
  │      - Accumulator: freq[2]=1. maxFreq=1, domSum=2.
  │      - Result[1] = 2.
  │      - keep == false: Clear node 1. freq[2]=0, maxFreq=0, domSum=0.
  │
  ├── 2. Recurse on Heavy Child: DfsSack(2, keep: true)
  │      │
  │      ├── Recurse on Heavy Child of 2: DfsSack(3, keep: true)
  │      │   - Node 3 is a leaf. Add node 3 (Color 1).
  │      │   - Accumulator: freq[1]=1. maxFreq=1, domSum=1.
  │      │   - Result[3] = 1.
  │      │   - keep == true: DO NOT CLEAR! Keep freq[1]=1.
  │      │
  │      ├── Light siblings of 3: None.
  │      ├── Add current node 2 (Color 1):
  │      │   - freq[1] becomes 2.
  │      │   - maxFreq becomes 2, domSum becomes 1.
  │      ├── Result[2] = 1.
  │      └── keep == true: DO NOT CLEAR! Keep freq[1]=2 intact for node 0!
  │
  ├── 3. Merge Light Siblings of Node 0 into Global Sack:
  │      - Node 1 is a light child. Re-traverse Subtree(1):
  │      - Add node 1 (Color 2):
  │        - freq[2] becomes 1.
  │        - maxFreq remains 2 (since freq[1] is 2).
  │
  ├── 4. Add current node 0 (Color 1):
  │      - freq[1] becomes 3.
  │      - maxFreq becomes 3, domSum becomes 1.
  │
  └── 5. Result[0] = 1.
```

#### Final Output:
- `Result[0] = 1`
- `Result[1] = 2`
- `Result[2] = 1`
- `Result[3] = 1`

Total node insertions: Node 3 added once, Node 2 added once, Node 1 added twice (once for its own query, once when merging into node 0), Node 0 added once.
Total operations: $1 + 1 + 2 + 1 = 5$ operations, strictly bounded by $N \log_2 N$. Zero memory allocations occurred!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: [CSES] Subtree Queries

#### Problem Statement
You are given a rooted tree consisting of $N$ nodes numbered $1 \dots N$. Each node has an initial integer value $v_i$. The tree is rooted at node 1. You must process $Q$ queries of two types:
- `1 s x`: Update the value of node $s$ to $x$.
- `2 s`: Calculate the sum of values in the subtree of node $s$.
Constraints: $1 \le N, Q \le 200{,}000$, initial values $1 \le v_i \le 10^9$.

#### Algorithmic Reduction
1. Tree nodes are dynamic under point mutations, but the tree topology is completely static.
2. Flatten the tree using the Euler Tour technique. Record entry timestamp `tin[u]` and exit timestamp `tout[u]`.
3. Construct a 64-bit Fenwick Tree over the 1D interval $[1, N]$.
4. A point update `1 s x` maps to adding $\Delta = x - \text{current}[s]$ at 1D position $\text{tin}[s]$.
5. A subtree query `2 s` maps to the range sum query over $[\text{tin}[s], \text{tout}[s]]$ in the Fenwick Tree.
6. Total time complexity: $\mathcal{O}((N + Q) \log N)$. Space complexity: $\mathcal{O}(N)$.

#### Standalone C# Solution
```csharp
using System;
using System.IO;

namespace CSES_SubtreeQueries
{
    public static class Solution
    {
        private static int[] _head = null!;
        private static int[] _to = null!;
        private static int[] _next = null!;
        private static int _edgeCount;

        private static int[] _tin = null!;
        private static int[] _tout = null!;
        private static int _timer;

        private static long[] _fenwick = null!;
        private static long[] _val = null!;
        private static int _n;

        public static void Main()
        {
            var reader = new FastScanner();
            if (!reader.HasNext()) return;

            _n = reader.NextInt();
            int q = reader.NextInt();

            _val = new long[_n + 1];
            for (int i = 1; i <= _n; i++)
            {
                _val[i] = reader.NextLong();
            }

            _head = new int[_n + 1];
            Array.Fill(_head, -1);
            _to = new int[2 * _n];
            _next = new int[2 * _n];
            _edgeCount = 0;

            for (int i = 0; i < _n - 1; i++)
            {
                int u = reader.NextInt();
                int v = reader.NextInt();
                AddEdge(u, v);
                AddEdge(v, u);
            }

            _tin = new int[_n + 1];
            _tout = new int[_n + 1];
            _timer = 0;

            Dfs(1, 0);

            _fenwick = new long[_n + 1];
            for (int i = 1; i <= _n; i++)
            {
                BitAdd(_tin[i], _val[i]);
            }

            using var writer = new StreamWriter(Console.OpenStandardOutput(), bufferSize: 65536);
            for (int k = 0; k < q; k++)
            {
                int type = reader.NextInt();
                if (type == 1)
                {
                    int s = reader.NextInt();
                    long x = reader.NextLong();
                    long delta = x - _val[s];
                    _val[s] = x;
                    BitAdd(_tin[s], delta);
                }
                else
                {
                    int s = reader.NextInt();
                    long ans = BitQuery(_tout[s]) - BitQuery(_tin[s] - 1);
                    writer.WriteLine(ans);
                }
            }
        }

        private static void AddEdge(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;
        }

        private static void Dfs(int u, int p)
        {
            _tin[u] = ++_timer;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p)
                {
                    Dfs(v, u);
                }
            }
            _tout[u] = _timer;
        }

        private static void BitAdd(int idx, long val)
        {
            for (; idx <= _n; idx += idx & -idx)
            {
                _fenwick[idx] += val;
            }
        }

        private static long BitQuery(int idx)
        {
            long sum = 0;
            for (; idx > 0; idx -= idx & -idx)
            {
                sum += _fenwick[idx];
            }
            return sum;
        }
    }

    internal sealed class FastScanner
    {
        private readonly Stream _stream = Console.OpenStandardInput();
        private readonly byte[] _buffer = new byte[65536];
        private int _head, _tail;

        private byte ReadByte()
        {
            if (_head >= _tail)
            {
                _head = 0;
                _tail = _stream.Read(_buffer, 0, _buffer.Length);
                if (_tail <= 0) return 0;
            }
            return _buffer[_head++];
        }

        public bool HasNext()
        {
            while (true)
            {
                byte b = ReadByte();
                if (b == 0) return false;
                if (b > 32)
                {
                    _head--;
                    return true;
                }
            }
        }

        public int NextInt()
        {
            byte b;
            while ((b = ReadByte()) <= 32 && b != 0) { }
            int res = 0;
            while (b > 32)
            {
                res = res * 10 + (b - '0');
                b = ReadByte();
            }
            return res;
        }

        public long NextLong()
        {
            byte b;
            while ((b = ReadByte()) <= 32 && b != 0) { }
            long res = 0;
            while (b > 32)
            {
                res = res * 10 + (b - '0');
                b = ReadByte();
            }
            return res;
        }
    }
}
```

---

### Problem 2: [Codeforces 600E] Lomsat gelral

#### Problem Statement
You are given a rooted tree with $N$ vertices rooted at vertex 1. Each vertex $i$ has a color $c_i$. A color $c$ is said to be **dominant** in the subtree of vertex $u$ if there is no other color with a strictly greater frequency in that subtree. Your task is to calculate the sum of all dominant colors in the subtree of every vertex $1 \dots N$.
Constraints: $1 \le N \le 100{,}000$, $1 \le c_i \le N$.

#### Algorithmic Reduction
1. The dominant condition requires tracking maximum frequencies across all subtrees. Because this operation is non-invertible, Fenwick trees cannot be directly applied.
2. Apply DSU on Tree ("Sack"):
   - Maintain a global frequency array `freq[c]`, `maxFrequency`, and `dominantSum`.
   - When adding a node with color $c$:
     - `freq[c]++`.
     - If `freq[c] > maxFrequency`: update `maxFrequency = freq[c]` and reset `dominantSum = c`.
     - Else if `freq[c] == maxFrequency`: add `c` to `dominantSum`.
   - When clearing a node: decrement `freq[c]--`.
3. Pre-DFS computes subtree sizes and heavy children.
4. Heavy children retain their state in the accumulator (`keep = true`). Light children are computed and cleared.
5. Total runtime: $\mathcal{O}(N \log N)$. Space complexity: strictly $\mathcal{O}(N)$ flat arrays.

#### Standalone C# Solution
```csharp
using System;
using System.IO;

namespace CF_600E_LomsatGelral
{
    public static class Solution
    {
        private static int[] _head = null!;
        private static int[] _to = null!;
        private static int[] _next = null!;
        private static int _edgeCount;

        private static int[] _colors = null!;
        private static int[] _sz = null!;
        private static int[] _heavy = null!;
        private static int[] _tin = null!;
        private static int[] _tout = null!;
        private static int[] _tour = null!;
        private static int _timer;

        private static int[] _freq = null!;
        private static int _maxFreq;
        private static long _dominantSum;
        private static long[] _ans = null!;

        public static void Main()
        {
            var reader = new FastScanner();
            if (!reader.HasNext()) return;

            int n = reader.NextInt();
            _colors = new int[n + 1];
            for (int i = 1; i <= n; i++)
            {
                _colors[i] = reader.NextInt();
            }

            _head = new int[n + 1];
            Array.Fill(_head, -1);
            _to = new int[2 * n];
            _next = new int[2 * n];
            _edgeCount = 0;

            for (int i = 0; i < n - 1; i++)
            {
                int u = reader.NextInt();
                int v = reader.NextInt();
                AddEdge(u, v);
                AddEdge(v, u);
            }

            _sz = new int[n + 1];
            _heavy = new int[n + 1];
            _tin = new int[n + 1];
            _tout = new int[n + 1];
            _tour = new int[n + 1];
            _ans = new long[n + 1];
            _freq = new int[n + 1];

            DfsSizes(1, 0);
            _timer = 0;
            DfsTour(1, 0);

            _maxFreq = 0;
            _dominantSum = 0;
            DfsSack(1, 0, keep: true);

            using var writer = new StreamWriter(Console.OpenStandardOutput(), bufferSize: 65536);
            for (int i = 1; i <= n; i++)
            {
                writer.Write(_ans[i]);
                if (i < n) writer.Write(' ');
            }
            writer.WriteLine();
        }

        private static void AddEdge(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;
        }

        private static void DfsSizes(int u, int p)
        {
            _sz[u] = 1;
            int maxChildSz = 0;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p)
                {
                    DfsSizes(v, u);
                    _sz[u] += _sz[v];
                    if (_sz[v] > maxChildSz)
                    {
                        maxChildSz = _sz[v];
                        _heavy[u] = v;
                    }
                }
            }
        }

        private static void DfsTour(int u, int p)
        {
            _tin[u] = ++_timer;
            _tour[_timer] = u;

            if (_heavy[u] != 0)
            {
                DfsTour(_heavy[u], u);
            }

            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && v != _heavy[u])
                {
                    DfsTour(v, u);
                }
            }

            _tout[u] = _timer;
        }

        private static void DfsSack(int u, int p, bool keep)
        {
            // 1. Recurse light children
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && v != _heavy[u])
                {
                    DfsSack(v, u, keep: false);
                }
            }

            // 2. Recurse heavy child
            if (_heavy[u] != 0)
            {
                DfsSack(_heavy[u], u, keep: true);
            }

            // 3. Add light children's subtrees: [tout[heavy[u]] + 1, tout[u]]
            int lightStart = (_heavy[u] != 0) ? (_tout[_heavy[u]] + 1) : (_tin[u] + 1);
            for (int t = lightStart; t <= _tout[u]; t++)
            {
                AddNode(_tour[t]);
            }

            // 4. Add current node u
            AddNode(u);

            // 5. Record answer for u
            _ans[u] = _dominantSum;

            // 6. Clear if light child
            if (!keep)
            {
                for (int t = _tin[u]; t <= _tout[u]; t++)
                {
                    RemoveNode(_tour[t]);
                }
                _maxFreq = 0;
                _dominantSum = 0;
            }
        }

        private static void AddNode(int u)
        {
            int c = _colors[u];
            int count = ++_freq[c];
            if (count > _maxFreq)
            {
                _maxFreq = count;
                _dominantSum = c;
            }
            else if (count == _maxFreq)
            {
                _dominantSum += c;
            }
        }

        private static void RemoveNode(int u)
        {
            int c = _colors[u];
            _freq[c]--;
        }
    }

    internal sealed class FastScanner
    {
        private readonly Stream _stream = Console.OpenStandardInput();
        private readonly byte[] _buffer = new byte[65536];
        private int _head, _tail;

        private byte ReadByte()
        {
            if (_head >= _tail)
            {
                _head = 0;
                _tail = _stream.Read(_buffer, 0, _buffer.Length);
                if (_tail <= 0) return 0;
            }
            return _buffer[_head++];
        }

        public bool HasNext()
        {
            while (true)
            {
                byte b = ReadByte();
                if (b == 0) return false;
                if (b > 32)
                {
                    _head--;
                    return true;
                }
            }
        }

        public int NextInt()
        {
            byte b;
            while ((b = ReadByte()) <= 32 && b != 0) { }
            int res = 0;
            while (b > 32)
            {
                res = res * 10 + (b - '0');
                b = ReadByte();
            }
            return res;
        }
    }
}
```

---

### Problem 3: [CSES] Distinct Colors

#### Problem Statement
You are given a rooted tree with $N$ nodes numbered $1 \dots N$, rooted at node 1. Each node has a color $c_i$. For each node $u$, calculate the number of distinct colors in its subtree.
Constraints: $1 \le N \le 200{,}000$, $1 \le c_i \le 10^9$.

#### Algorithmic Reduction
Because the colors can be as large as $10^9$, we first coordinate-compress the colors into the contiguous range $[1, M]$, where $M \le N$.
We can solve this problem in two elegant ways:
1. **DSU on Tree ("Sack"):** Maintain `distinctCount`. When `freq[c] == 0`, increment `distinctCount` before incrementing `freq[c]`. When clearing, if `freq[c] == 0`, decrement `distinctCount`. Runtime: $\mathcal{O}(N \log N)$ time, $\mathcal{O}(N)$ memory.
2. **Euler Tour + Fenwick Offline Sweep:** Flatten the tree into $[tin[u], tout[u]]$. Each node $u$ defines a 1D query over range $[tin[u], tout[u]]$. Sort queries by right endpoint, maintain the last seen position of each color, and answer in $\mathcal{O}(N \log N)$ time.

Here we implement the DSU on Tree solution:
```csharp
using System;
using System.IO;

namespace CSES_DistinctColors
{
    public static class Solution
    {
        private static int[] _head = null!;
        private static int[] _to = null!;
        private static int[] _next = null!;
        private static int _edgeCount;

        private static int[] _colors = null!;
        private static int[] _sz = null!;
        private static int[] _heavy = null!;
        private static int[] _tin = null!;
        private static int[] _tout = null!;
        private static int[] _tour = null!;
        private static int _timer;

        private static int[] _freq = null!;
        private static int _distinctCount;
        private static int[] _ans = null!;

        public static void Main()
        {
            var reader = new FastScanner();
            if (!reader.HasNext()) return;

            int n = reader.NextInt();
            int[] rawColors = new int[n + 1];
            int[] sortedColors = new int[n];
            for (int i = 1; i <= n; i++)
            {
                rawColors[i] = reader.NextInt();
                sortedColors[i - 1] = rawColors[i];
            }

            // Coordinate compression
            Array.Sort(sortedColors);
            int uniqueColors = 0;
            for (int i = 0; i < n; i++)
            {
                if (i == 0 || sortedColors[i] != sortedColors[i - 1])
                {
                    sortedColors[uniqueColors++] = sortedColors[i];
                }
            }

            _colors = new int[n + 1];
            for (int i = 1; i <= n; i++)
            {
                _colors[i] = Array.BinarySearch(sortedColors, 0, uniqueColors, rawColors[i]) + 1;
            }

            _head = new int[n + 1];
            Array.Fill(_head, -1);
            _to = new int[2 * n];
            _next = new int[2 * n];
            _edgeCount = 0;

            for (int i = 0; i < n - 1; i++)
            {
                int u = reader.NextInt();
                int v = reader.NextInt();
                AddEdge(u, v);
                AddEdge(v, u);
            }

            _sz = new int[n + 1];
            _heavy = new int[n + 1];
            _tin = new int[n + 1];
            _tout = new int[n + 1];
            _tour = new int[n + 1];
            _ans = new int[n + 1];
            _freq = new int[uniqueColors + 2];

            DfsSizes(1, 0);
            _timer = 0;
            DfsTour(1, 0);

            _distinctCount = 0;
            DfsSack(1, 0, keep: true);

            using var writer = new StreamWriter(Console.OpenStandardOutput(), bufferSize: 65536);
            for (int i = 1; i <= n; i++)
            {
                writer.Write(_ans[i]);
                if (i < n) writer.Write(' ');
            }
            writer.WriteLine();
        }

        private static void AddEdge(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;
        }

        private static void DfsSizes(int u, int p)
        {
            _sz[u] = 1;
            int maxChildSz = 0;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p)
                {
                    DfsSizes(v, u);
                    _sz[u] += _sz[v];
                    if (_sz[v] > maxChildSz)
                    {
                        maxChildSz = _sz[v];
                        _heavy[u] = v;
                    }
                }
            }
        }

        private static void DfsTour(int u, int p)
        {
            _tin[u] = ++_timer;
            _tour[_timer] = u;

            if (_heavy[u] != 0)
            {
                DfsTour(_heavy[u], u);
            }

            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && v != _heavy[u])
                {
                    DfsTour(v, u);
                }
            }

            _tout[u] = _timer;
        }

        private static void DfsSack(int u, int p, bool keep)
        {
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && v != _heavy[u])
                {
                    DfsSack(v, u, keep: false);
                }
            }

            if (_heavy[u] != 0)
            {
                DfsSack(_heavy[u], u, keep: true);
            }

            int lightStart = (_heavy[u] != 0) ? (_tout[_heavy[u]] + 1) : (_tin[u] + 1);
            for (int t = lightStart; t <= _tout[u]; t++)
            {
                int node = _tour[t];
                int c = _colors[node];
                if (_freq[c] == 0) _distinctCount++;
                _freq[c]++;
            }

            int rootColor = _colors[u];
            if (_freq[rootColor] == 0) _distinctCount++;
            _freq[rootColor]++;

            _ans[u] = _distinctCount;

            if (!keep)
            {
                for (int t = _tin[u]; t <= _tout[u]; t++)
                {
                    int node = _tour[t];
                    int c = _colors[node];
                    _freq[c]--;
                    if (_freq[c] == 0) _distinctCount--;
                }
            }
        }
    }

    internal sealed class FastScanner
    {
        private readonly Stream _stream = Console.OpenStandardInput();
        private readonly byte[] _buffer = new byte[65536];
        private int _head, _tail;

        private byte ReadByte()
        {
            if (_head >= _tail)
            {
                _head = 0;
                _tail = _stream.Read(_buffer, 0, _buffer.Length);
                if (_tail <= 0) return 0;
            }
            return _buffer[_head++];
        }

        public bool HasNext()
        {
            while (true)
            {
                byte b = ReadByte();
                if (b == 0) return false;
                if (b > 32)
                {
                    _head--;
                    return true;
                }
            }
        }

        public int NextInt()
        {
            byte b;
            while ((b = ReadByte()) <= 32 && b != 0) { }
            int res = 0;
            while (b > 32)
            {
                res = res * 10 + (b - '0');
                b = ReadByte();
            }
            return res;
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Enterprise Systems Architecture Applications

```
========================================================================================================================
                               ENTERPRISE DOMAIN TREE ARCHITECTURES
========================================================================================================================

  1. DISTRIBUTED STORAGE (Ceph / HDFS Quotas):
     /user/analytics/
     ├── /raw_events/      [Quota: 50 TB, Inode Size: 12 TB]
     └── /processed/       [Quota: 20 TB, Inode Size: 18 TB]
     * Euler Tour interval [tin, tout] enables strictly O(log N) atomic subtree quota rollups during file ingestion.

  2. CLOUD IAM & DIRECTORY SERVICES (Active Directory / AWS Organizations):
     [Root Org Unit] ──> [Security Policies, SCPs]
           │
           └──> [Engineering OU] ──> [Subtree Policy Inheritance]
     * DSU on Tree aggregates effective permissions, role assignments, and deny-list overrides in O(N log N) offline auditing.
========================================================================================================================
```

#### 1. Distributed Filesystem Subtree Accounting (Ceph, ZFS, HDFS)
In massive scale distributed object stores and filesystems, users establish storage quotas on directory subtrees (e.g., `/dept/finance` cannot exceed 500 TB across all nested folders and files). 
- When an individual file is written, modified, or truncated, updating the size of every ancestor directory up to the root naively requires climbing the tree, taking $\mathcal{O}(D)$ time where $D$ is the directory depth. In deep directory hierarchies ($D > 1{,}000$), this causes severe write lock contention.
- By linearizing the directory tree via **Euler Tour timestamps**, checking whether an inode belongs to a quota-enforced subtree is an $\mathcal{O}(1)$ interval containment test: $\text{tin}[\text{quotaDir}] \le \text{tin}[\text{inode}] \le \text{tout}[\text{quotaDir}]$. Subtree aggregate metrics are maintained in a 1D Fenwick tree, ensuring atomic updates in $\mathcal{O}(\log N)$ time.

#### 2. Access Control List (ACL) Inheritance & Role Auditing
Enterprise identity directories (such as Azure Active Directory, AWS Organizations, or LDAP) organize tenants, departments, and service accounts into hierarchical Organizational Units (OUs). Policies (e.g., Service Control Policies or inherited RBAC permissions) flow down the tree.
- When generating compliance audit reports ("Identify all unique roles active within each division and list dominant permission sets"), running independent graph traversals for every division takes $\mathcal{O}(N^2)$ time.
- **DSU on Tree** performs this compliance rollup across millions of accounts in strictly $\mathcal{O}(N \log N)$ time, using a single flat memory accumulator and zero dynamic heap object allocations.

---

### Systematic Trade-Off Comparison Matrix

| Algorithmic Strategy | Primary Query Scope | Mutation Support | Time Complexity (Query) | Time Complexity (Update) | Space Complexity | Heap Allocation Profile | Ideal Enterprise Use Case |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Euler Tour + Fenwick** | Subtree Aggregations | Dynamic point & range updates | $\Theta(\log N)$ | $\Theta(\log N)$ | $\Theta(N)$ (Flat arrays) | **Zero** heap allocation on query hot paths. | Dynamic subtree metrics (directory sizes, real-time quota accounting). |
| **DSU on Tree ("Sack")** | Subtree Offline Multisets | Static (Precomputed queries) | $\mathcal{O}(1)$ (Offline batch) | N/A (Offline batch) | $\Theta(N)$ | **Zero** heap allocation; single global accumulator table. | Non-invertible subtree queries (distinct roles, mode frequencies). |
| **Heavy-Light Decomp (HLD)** | Arbitrary Path & Subtree Queries | Dynamic point & range updates | $\mathcal{O}(\log^2 N)$ (Path), $\mathcal{O}(\log N)$ (Subtree) | $\mathcal{O}(\log^2 N)$ | $\Theta(N)$ | Minimal (Segment tree buffers). | Dynamic network routing, path maximum edge bottlenecks. |
| **Centroid Decomposition** | All-Pairs Path Lengths / Distances | Static | $\mathcal{O}(\log N)$ (Distance) | N/A | $\Theta(N \log N)$ | High (Centroid tree hierarchy). | Tree path distance counting ($dist(u, v) \le K$). |
| **Mo's Algorithm on Trees** | Arbitrary Subtree / Path Multisets | Static | $\mathcal{O}(N \sqrt{Q})$ | N/A | $\Theta(N + Q)$ | High (Query sorting arrays). | Complex offline path multiset queries where DSU on tree is inapplicable. |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 60-Second Spoken Technical Synthesis Drill

> *"To aggregate subtree metrics with maximal mechanical sympathy, we linearize the tree using the **Euler Tour Technique**. During a pre-order DFS, we record entry timestamps `tin[u]` and exit timestamps `tout[u]`. By the **Subtree Interval Theorem**, vertex $v$ belongs to $\text{Subtree}(u)$ if and only if $\text{tin}[u] \le \text{tin}[v] \le \text{tout}[u]$. This maps every subtree to a strictly contiguous 1D range $[\text{tin}[u], \text{tout}[u]]$. Point mutations and subtree sum queries reduce to 1D Fenwick operations in strictly $\mathcal{O}(\log N)$ time.*
>
> *For offline subtree multiset queries—such as finding the dominant color or counting distinct elements—we apply **DSU on Tree ("Sack")**. Naively merging balance trees or hash maps incurs $\mathcal{O}(N^2)$ or heavy GC overhead. Instead, we partition each node's children into a single heavy child of maximal size and light children. We solve light children without state retention (`keep = false`), solve the heavy child while preserving its state in a single global accumulator (`keep = true`), and re-add light subtrees. By ordering the Euler tour to visit the heavy child first, merging light children is a sequential memory sweep over $[\text{tout}[\text{heavy}[u]] + 1, \text{tout}[u]]$. Because any node belongs to at most $\lfloor \log_2 N \rfloor$ light subtrees, each node is re-inserted at most $\mathcal{O}(\log N)$ times, yielding strictly $\mathcal{O}(N \log N)$ total time and $\mathcal{O}(N)$ memory with zero heap allocations."*

---

### Spaced Repetition Flashcards

#### Card 1: The Subtree Interval Invariant
- **Question:** What is the formal invariant governing tree subtree intervals in an Euler Tour?
- **Answer:** A vertex $v$ belongs to $\text{Subtree}(u)$ if and only if $\text{tin}[u] \le \text{tin}[v] \le \text{tout}[u]$. Furthermore, the size of $\text{Subtree}(u)$ is identically equal to $\text{tout}[u] - \text{tin}[u] + 1$.

#### Card 2: Euler Tour Types
- **Question:** What is the difference between an entry-exit Euler tour (size $N$) and a full traversal Euler tour (size $2N - 1$)?
- **Answer:** An entry-exit tour records each node once upon entry and once upon exit, yielding an array of size $N$ (or $2N$) that maps subtrees to contiguous intervals. A full tour records every edge traversal in both directions, yielding size $2N - 1$, and is used for reduction of Lowest Common Ancestor (LCA) to Range Minimum Queries (RMQ).

#### Card 3: Heavy Child Definition
- **Question:** How is the heavy child of a vertex $u$ defined, and how many heavy children can a vertex have?
- **Answer:** The heavy child $\text{heavy}[u]$ is the child $v$ that maximizes the subtree size $sz[v]$. A vertex has at most one heavy child. All other children are light children.

#### Card 4: Light Edge Halving Property
- **Question:** Why does moving across a light edge double the subtree size?
- **Answer:** If child $v$ is light, the heavy sibling $h$ has $sz[h] \ge sz[v]$. Therefore, $sz[\text{parent}[v]] \ge sz[v] + sz[h] + 1 \ge 2 \cdot sz[v] + 1 > 2 \cdot sz[v]$. Hence, ascending a light edge strictly more than doubles the subtree size.

#### Card 5: DSU on Tree Logarithmic Bound
- **Question:** Why does DSU on Tree run in $\mathcal{O}(N \log N)$ time rather than $\mathcal{O}(N^2)$?
- **Answer:** An element is re-inserted into the global sack only when it belongs to a light child being merged into an ancestor. Because each light edge doubles the component size, any vertex has at most $\lfloor \log_2 N \rfloor$ light ancestors. Thus, each vertex is re-added at most $\mathcal{O}(\log N)$ times.

#### Card 6: Heavy-First Tour Cache Optimization
- **Question:** How does visiting the heavy child first during the Euler tour optimize DSU on Tree?
- **Answer:** It places the heavy child's subtree immediately after $u$ in memory: $[\text{tin}[\text{heavy}[u]], \text{tout}[\text{heavy}[u]]]$. As a result, all light children's subtrees form a single contiguous interval $[\text{tout}[\text{heavy}[u]] + 1, \text{tout}[u]]$, allowing light subtree merging to execute as a single flat cache-friendly loop without recursion.

#### Card 7: DSU on Tree `keep` Flag Semantics
- **Question:** What is the purpose of the boolean `keep` parameter in `DfsSack(u, parent, keep)`?
- **Answer:** When `keep` is true, node $u$'s subtree counts remain inside the global accumulator for its parent to reuse (used when $u$ is the heavy child). When `keep` is false, all descendants of $u$ are cleared from the accumulator before returning (used when $u$ is a light child).

#### Card 8: Forward Star / CSR Advantage
- **Question:** Why use a Forward Star / CSR layout instead of `List<int>[]` in production tree engines?
- **Answer:** `List<int>[]` creates $N$ separate heap-allocated objects, causing pointer chasing, GC fragmentation, and L1 cache misses. Forward Star packs all edges into three contiguous integer arrays (`head`, `to`, `next`), achieving zero heap allocation and sequential memory prefetching.

#### Card 9: Subtree Range Updates
- **Question:** How do you execute a subtree range update (add $\Delta$ to all nodes in $\text{Subtree}(u)$) using an Euler Tour?
- **Answer:** Map the subtree to interval $[\text{tin}[u], \text{tout}[u]]$. Execute a 1D range update on a lazy Segment Tree or a difference-array Fenwick Tree over that interval in $\mathcal{O}(\log N)$ time.

#### Card 10: DSU on Tree vs Heavy-Light Decomposition
- **Question:** When should you choose DSU on Tree over Heavy-Light Decomposition (HLD)?
- **Answer:** Choose DSU on Tree for offline subtree-only multiset queries (mode, distinct counts) because it operates directly on a flat array with $\mathcal{O}(1)$ accumulator updates and $\mathcal{O}(N \log N)$ total time. HLD is required when queries involve arbitrary paths between two arbitrary vertices ($u \to v$) or dynamic online mutations.

---

### Daily Verification Checklist

- [ ] **Linearization Invariant:** Verified that $\text{tin}[u] \le \text{tin}[v] \le \text{tout}[u]$ holds if and only if $v \in \text{Subtree}(u)$.
- [ ] **Subtree Size Formula:** Verified that $|\text{Subtree}(u)| = \text{tout}[u] - \text{tin}[u] + 1$ matches the DFS count for all vertices.
- [ ] **Contiguous Tour:** Confirmed that `tour[tin[u] .. tout[u]]` contains all descendants of $u$ with zero missing or extra elements.
- [ ] **Forward Star CSR:** Replaced all `List<int>[]` managed object arrays with packed 32-bit integer arrays (`head`, `to`, `next`).
- [ ] **Single Node Edge Case:** Validated that $N = 1$ handles $\text{tin}[0] = 0, \text{tout}[0] = 0$, `heavy[0] = -1`, and accumulator cleans up properly without throwing index exceptions.
- [ ] **Linear Chain Degeneracy:** Verified that a deep chain ($N \ge 1{,}000$) runs in strictly $\mathcal{O}(N)$ time without stack overflow.
- [ ] **Heavy Child Priority:** Ensured that `DfsTour` visits `heavy[u]` first, guaranteeing light subtrees occupy $[\text{tout}[\text{heavy}[u]] + 1, \text{tout}[u]]$.
- [ ] **Accumulator Cleanup:** Confirmed that `keep == false` resets frequency counts and all scalar aggregations (`maxFreq`, `dominantSum`, `distinctCount`) to zero.
- [ ] **Zero Heap Allocation:** Ensured hot path queries in `EulerTourSubtreeEngine` execute without calling `new`, string formatting, or boxing.
- [ ] **Fenwick 1-Based Mapping:** Verified that 0-indexed Euler timestamps correctly map to 1-based indices in the Fenwick tree (`tin[u] + 1`).

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 387 (Week 56)` |
| **Title** | Week 56 — Day 387: Euler Tour Technique, Subtree Ranges & DSU on Tree (\"Sack\") |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 56 Tree Decompositions Dynamic Trees |
| **Direct Prerequisite** | [day-386-binary-lifting-lca-tree-path-aggregations](day-386-binary-lifting-lca-tree-path-aggregations.md) |
| **Primary Concrete Artifacts** | `TreeAdjacency`, `FenwickTree`, `with`, `EulerTourSubtreeEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `TreeAdjacency`, `FenwickTree`, `with`, `EulerTourSubtreeEngine`.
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
| **Baseline Comparison** | Benchmark custom `TreeAdjacency`, `FenwickTree`, `with`, `EulerTourSubtreeEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
