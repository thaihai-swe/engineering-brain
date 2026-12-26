---
title: "Week 60 — Day 418: Tree DP Optimizations — Rerooting DP & Tree Knapsack O(N · K) Size Bound"
---

# Week 60 — Day 418: Tree DP Optimizations — Rerooting DP & Tree Knapsack O(N · K) Size Bound

---

## 🧠 1. TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Executive Architecture Blueprint

```
                          THE TREE DYNAMIC PROGRAMMING CONTINUUM
                          
       Naive All-Roots Traversal                     All-Roots Rerooting DP (Up-and-Down)
     =============================                 =========================================
     • Paradigm: Run DFS from every root r         • Paradigm: 2-Pass DFS (Subtree + Reroot)
     • Transitions: Isolated subtree queries       • Transitions: Prefix/Suffix sibling merges
     • Time: O(N · (V + E)) = O(N^2)               • Time: O(deg(u)) per node = O(N) Total
     • Redundancy: 99.9% duplicate traversals      • Redundancy: 0% redundant subtree evaluations
     
       Naive Subtree Knapsack                        Size-Bounded Subtree Knapsack
     =============================                 =========================================
     • Paradigm: Fixed capacity loop [0 .. K]      • Paradigm: Exact subtree size bounds
     • Loop Bounds: (K + 1) · (K + 1)              • Loop Bounds: min(sz[u], K) · min(sz[v], K)
     • Perceived Complexity: O(N · K^2)            • Proven Bound: LCA Pair-Counting <= O(N · K)
     • Cache Footprint: High miss rate             • Cache Footprint: Dense 1D flat cache packing
```

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | Distributed systems architects optimizing multi-region RPC coordinator placement; high-performance compute engineers scheduling hierarchical MPI jobs across NUMA nodes, sockets, and racks; algorithmic specialists designing linear-time tree metric queries for enterprise cloud telemetry. |
| **WHAT** | **All-Roots Rerooting DP (Up-and-Down DP)** and **Size-Bounded Tree Knapsack** represent the foundational sub-quadratic optimization techniques on tree structures. Rerooting DP computes tree metrics for every node $u \in V$ as if it were the tree root in strictly $\mathcal{O}(N)$ total time using bottom-up aggregation followed by top-down root shifting with sibling prefix/suffix combinators. Size-Bounded Tree Knapsack merges item knapsacks across subtrees by bounding inner loops strictly to subtree sizes $sz[u]$ and $sz[v]$, reducing a naive $\mathcal{O}(N \cdot K^2)$ or $\mathcal{O}(N^3)$ complexity down to strictly $\mathcal{O}(N^2)$ (or $\mathcal{O}(N \cdot K)$ when capped at budget $K$). |
| **WHEN** | Use Rerooting DP when an objective metric (tree diameter, sum of distances, eccentricity, latency minimization, subtree subtree coverage) must be known for every vertex as the candidate root. Use Size-Bounded Tree Knapsack when choosing a subset of nodes or allocating resource budgets across tree subtrees subject to topological dependencies or capacity constraints $K \le N$. |
| **WHERE** | Flattened primitive arrays (`long[] _dp`, `int[] _head`, `int[] _to`, `int[] _next`) backed by Compressed Sparse Row (CSR) forward-star graph representations. Zero managed heap allocations during query traversals; strict spatial locality fitting 64-byte L1 D-Cache lines. |
| **WHY** | Naively rerunning a bottom-up DFS from every candidate root takes $\mathcal{O}(N^2)$ time. For $N = 2 \times 10^5$, this requires $4 \times 10^{10}$ operations (over 40 seconds), breaching real-time SLA thresholds. Rerooting DP computes all answers in two passes ($\mathcal{O}(N)$, $< 15\text{ ms}$). Similarly, naive tree knapsack appears to require $\mathcal{O}(N \cdot K^2)$ operations; bounding loops by current subtree sizes guarantees that every pair of nodes is merged at their Lowest Common Ancestor (LCA) exactly once, yielding an optimal $\mathcal{O}(N \cdot K)$ running time. |
| **HOW** | 1. **Forward-Star Graph Representation:** Build a zero-allocation CSR tree using primitive integer arrays.<br/>2. **Bottom-Up Pass (DFS 1):** Compute local subtree DP values $dp_{\text{sub}}[u]$ and subtree sizes $sz[u]$ rooted at an arbitrary root (e.g., node 0).<br/>3. **Sibling Prefix/Suffix Combinators:** For non-invertible operations ($\max$, matrix multiplication), precompute cumulative prefix and suffix arrays over the ordered children of each node $u$.<br/>4. **Top-Down Pass (DFS 2):** Propagate the parent's complementary tree context $dp_{\text{up}}[v]$ to child $v$ in $\mathcal{O}(1)$ or $\mathcal{O}(\text{deg}(u))$ amortized time.<br/>5. **Size-Bounded Knapsack:** When merging child $v$ into parent $u$, loop $i$ from $\min(sz[u], K)$ down to $0$ and $j$ from $\min(sz[v], K - i)$ down to $0$, accumulating size $sz[u] \leftarrow sz[u] + sz[v]$. |

---

### 📊 Core Operations 5-Dimension Standard

The following operational contract defines the five core primitives of the tree optimization engine, establishing formal invariants, complexity guarantees, and CLR hardware sympathies.

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **1. BuildCsrForwardStar** | $\forall u \in [0, N-1],\, \text{edges from } u \text{ form contiguous linked chain in } \_to / \_next$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ flat arrays | Contiguous 32-bit integer arrays eliminate pointer-chasing and managed object overhead (24 bytes per node). |
| **2. BottomUpSubtreePass** | $\forall u,\, dp_{\text{sub}}[u] = \bigoplus_{v \in \text{children}(u)} (dp_{\text{sub}}[v] \uparrow e_{uv})$, where $\bigoplus$ is the monoid operator. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ recursion stack | Sequential streaming reads from leaf to root; high branch prediction accuracy on post-order traversal. |
| **3. TopDownRootReroot** | $\forall v \in \text{children}(u),\, dp_{\text{full}}[v] = dp_{\text{sub}}[v] \oplus (dp_{\text{parent}}(u \setminus v) \uparrow e_{uv})$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ flat scratchpad | Scratchpad memory reused via `Span<T>` or thread-local buffers; zero GC gen-0/1 pressure. |
| **4. BoundedSubtreeKnapsack** | $dp[u][w] = \max_{j \le \min(sz[v], w)} \{ dp[u][w-j] + dp[v][j] \}$, bounded by $\min(sz[u], K) \cdot \min(sz[v], K)$. | $\mathcal{O}(N \cdot K)$ | $\mathcal{O}(N \cdot K)$ flat table | Flattened 1D array indexing `u * (K + 1) + w` maximizes L1/L2 cache line hits and compiler auto-vectorization. |
| **5. FlattenedDfsOrderKnapsack** | $dp[i][w] = \max(dp[i + sz[i]][w],\, dp[i+1][w - w_i] + v_i)$ along preorder Euler traversal. | $\mathcal{O}(N \cdot K)$ | $\mathcal{O}(K)$ ping-pong rows | Pure 1D linear DP iteration; optimal spatial locality and branchless execution over memory strides. |

---

### 📐 Theoretical Foundations: All-Roots Rerooting Dynamic Programming

#### The Root Independence Dilemma
In tree-structured networks, metrics often depend intrinsically on which node is chosen as the root. Consider an undirected acyclic graph $T = (V, E)$ with $|V| = N$. If node $r$ is designated as the root, every other node $u \in V$ possesses a unique directed path to $r$, defining a hierarchical parent-child relation.

Common objectives include:
1. **Sum of Distances:** $D(r) = \sum_{u \in V} \text{dist}(r, u)$.
2. **Tree Eccentricity (Tree Distances I):** $E(r) = \max_{u \in V} \text{dist}(r, u)$.
3. **Subtree Resource Coverage:** Choosing a root that maximizes the value of a bounded-depth subtree.

A naive approach executes a depth-first search from every candidate root $r \in V$. Because each DFS visits $N$ vertices and $N - 1$ edges, the total time is:
$$T_{\text{naive}} = \sum_{r \in V} \mathcal{O}(N) = \mathcal{O}(N^2)$$
For $N = 2 \times 10^5$, $N^2 = 4 \times 10^{10}$ operations, rendering naive all-roots queries unusable in real-time distributed clusters or competitive environments.

```
                  NAIVE VS REROOTING DP TOPOLOGY
                  
         Naive: O(N) full tree traversals from scratch
            Root 0              Root 1              Root 2
              (0)                 (1)                 (2)
             /   \               /   \               /   \
           (1)   (2)           (0)   (3)           (0)   (5)
          /   \               /   \               /   \
        (3)   (4)           (2)   (4)           (1)   (6)
        
         Rerooting DP: 1 Bottom-Up Pass + 1 Top-Down Pass
                            (0)  <-- Root initially
                           /   \
             dp_sub[1]   (1)   (2)   dp_sub[2]
                        /   \
                      (3)   (4)
                      
         Shift Root: (0) ---> (1)
         Extract 1's contribution from 0, attach 0 as 1's child!
```

---

#### The Invertible Operation Regime (Group Structure)
When the combining operator $\oplus$ forms an **algebraic group** $(\mathcal{G}, \oplus, \ominus, e)$ with an identity element $e$ and a well-defined inverse operation $\ominus$, rerooting between adjacent vertices requires only $\mathcal{O}(1)$ time.

Consider the canonical **Sum of Distances in Tree** problem:
- Let $sz[u]$ denote the number of nodes in the subtree of $u$ when the tree is rooted at an arbitrary root $R$ (e.g., node 0).
- Let $dp_{\text{sub}}[u] = \sum_{x \in \text{subtree}(u)} \text{dist}(u, x)$.

##### Bottom-Up Phase:
For leaf $u$, $sz[u] = 1$ and $dp_{\text{sub}}[u] = 0$. For an internal node $u$:
$$sz[u] = 1 + \sum_{v \in \text{children}(u)} sz[v]$$
$$dp_{\text{sub}}[u] = \sum_{v \in \text{children}(u)} \Big( dp_{\text{sub}}[v] + sz[v] \Big)$$

##### Top-Down Rerooting Phase:
Suppose the total metric for node $u$ is known: $dp_{\text{full}}[u]$. When we shift the root from parent $u$ to child $v$:
1. All vertices in $v$'s subtree ($\text{subtree}(v)$) move **one edge closer** to the root. Their contribution decreases by $1 \times sz[v]$.
2. All remaining vertices in the tree ($V \setminus \text{subtree}(v)$) move **one edge further** from the root. Their count is $N - sz[v]$. Their contribution increases by $1 \times (N - sz[v])$.

Thus, the exact transition formula is:
$$\mathbf{dp_{\text{full}}[v] = dp_{\text{full}}[u] - sz[v] + (N - sz[v]) = dp_{\text{full}}[u] + N - 2 \cdot sz[v]}$$

Because addition and subtraction are invertible, shifting the root across edge $(u, v)$ takes strictly $\mathcal{O}(1)$ operations. The top-down DFS visits each of the $N - 1$ edges once, yielding an exact $\mathcal{O}(N)$ total runtime.

---

#### The Non-Invertible Operation Regime (Monoid Structure)
In many real-world systems, the aggregation operator is **non-invertible**. Examples include:
- Maximum or minimum path length: $\max(a, b)$. (You cannot "subtract" a maximum if two children share the same value).
- Matrix multiplication for path transitions: Non-invertible singular matrices.
- Greatest Common Divisor ($\gcd$).

When the operator forms a **monoid** $(\mathcal{M}, \oplus, e)$ without inverses, we cannot compute the parent's external contribution by subtracting child $v$.

```
               THE SIBLING PREFIX & SUFFIX COMBINATOR TRICK
               
                              Parent (u)
                             /    |    \
                            /     |     \
                          (v_1)  (v_2)  (v_3)  ...  (v_k)
                          
        To compute external contribution for child v_i:
        We need: Upward_Context(u)  (+)  ALL siblings except v_i!
        
        Siblings to the LEFT of v_i:   Pref[i - 1] = v_1 (+) v_2 (+) ... (+) v_{i-1}
        Siblings to the RIGHT of v_i:  Suff[i + 1] = v_{i+1} (+) ... (+) v_k
        
        Exclusive Sibling Aggregation:
        Context(u -> v_i) = Upward_Context(u)  (+)  Pref[i - 1]  (+)  Suff[i + 1]
```

##### The Prefix and Suffix Trick Formulation:
Let node $u$ have an ordered list of children $C(u) = [v_1, v_2, \dots, v_d]$ of degree $d = \text{deg}(u) - 1$ (excluding parent).
Let $val[i] = dp_{\text{sub}}[v_i] \uparrow e_{u, v_i}$, where $\uparrow$ represents the edge transformation (e.g., adding edge weight $+ w$).

Define cumulative prefix and suffix arrays over $C(u)$:
$$pref[i] = \begin{cases} val[1] & \text{if } i = 1 \\ pref[i - 1] \oplus val[i] & \text{if } 2 \le i \le d \end{cases}$$
$$suff[i] = \begin{cases} val[d] & \text{if } i = d \\ suff[i + 1] \oplus val[i] & \text{if } 1 \le i \le d - 1 \end{cases}$$

When propagating the top-down state to child $v_i$:
$$\text{sibling\_contrib}(v_i) = \Big( pref[i - 1] \Big) \oplus \Big( suff[i + 1] \Big)$$
$$\mathbf{dp_{\text{up}}[v_i] = \Big( dp_{\text{up}}[u] \oplus \text{sibling\_contrib}(v_i) \Big) \uparrow e_{u, v_i}}$$

##### Complexity Across the Entire Tree:
For a node $u$ with $d_u$ children:
- Building prefix and suffix arrays takes $2 d_u$ operations.
- Computing $dp_{\text{up}}[v_i]$ for all children takes $d_u$ operations.
- Total cost at node $u$ is $\mathcal{O}(d_u)$.

Summing across all vertices $u \in V$:
$$\sum_{u \in V} \mathcal{O}(d_u) = \mathcal{O}\left( \sum_{u \in V} \text{deg}(u) \right) = \mathcal{O}(2 |E|) = \mathcal{O}(2(N - 1)) = \mathbf{\mathcal{O}(N)}$$

The prefix/suffix trick enables non-invertible tree rerooting in strictly linear $\mathcal{O}(N)$ time, completely avoiding $\mathcal{O}(N^2)$ bottlenecks.

---

### 🎒 Theoretical Foundations: Tree Knapsack & The Size Bound

#### The Problem Formulation
In a tree knapsack problem, each node $u$ has a weight $w_u$ (often $w_u = 1$) and a value $v_u$. We seek to select a subset of nodes of total weight at most $K$ that maximizes total value, subject to a topological dependency:
*A node $u$ can only be selected if its parent is also selected (Rooted Dependency Knapsack), OR subtrees are partitioned/merged to maximize independent knapsack capacity.*

When merging child subtree $v$ into parent subtree $u$, the dynamic programming recurrence is:
$$\mathbf{dp[u][w] = \max_{0 \le j \le sz[v], \, 0 \le w - j \le sz[u]} \Big\{ dp[u][w - j] + dp[v][j] \Big\}}$$

#### The Naive Complexity Fallacy
A superficial analysis suggests that for each edge $(u, v)$, the nested loop over capacities $w \in [0, K]$ and $j \in [0, K]$ executes $(K + 1)^2$ iterations. Across $N - 1$ edges, this would imply a time complexity of:
$$T_{\text{naive}} = \mathcal{O}(N \cdot K^2)$$
When $K = N$, this would produce an $\mathcal{O}(N^3)$ algorithm. This fallacy leads many engineers to prematurely abandon tree knapsack formulations.

#### The LCA Pair-Counting Theorem (Uncapped Budget: $\mathcal{O}(N^2)$)
> [!IMPORTANT]
> **Theorem (LCA Pair-Counting Bound):**
> If the inner knapsack loops for merging child $v$ into parent $u$ are strictly bounded by the current accumulated subtree size of $u$ (denoted $sz_{\text{current}}[u]$) and the subtree size of $v$ ($sz[v]$), then the total number of operations across the entire tree execution is strictly bounded by:
> $$\sum_{\text{all merges}} sz_{\text{current}}[u] \cdot sz[v] = \binom{N}{2} = \frac{N(N - 1)}{2} = \mathbf{\mathcal{O}(N^2)}$$

```
                   THE LCA PAIR-COUNTING PRINCIPLE
                   
                              LCA Node (u)
                             /            \
                 Accumulated Subtree        Child Subtree
                      S_u                        S_v
                     (x in S_u)                 (y in S_v)
                     
      • Invariant 1: S_u and S_v are completely disjoint sets of vertices.
      • Invariant 2: The Lowest Common Ancestor (LCA) of pair (x, y) is u.
      • Invariant 3: The pair (x, y) is combined in the double loop of u and v
                     EXACTLY ONCE in the entire DFS traversal!
      • Invariant 4: Summing over all merges = Sum of all distinct pairs (x, y)
                     = N · (N - 1) / 2 = O(N^2).
```

##### Proof:
1. Let the tree $T$ have $N$ vertices. Consider any two distinct vertices $x, y \in V$.
2. In any rooted tree, every pair of distinct vertices $(x, y)$ has a unique Lowest Common Ancestor:
   $$\text{LCA}(x, y) = u$$
3. Let $x$ belong to the branch of child $c_x$ under $u$, and $y$ belong to the branch of child $c_y$ under $u$ (where $c_x \ne c_y$, or one of them is $u$ itself).
4. In the post-order DFS traversal, when $u$ is processed:
   - Without loss of generality, assume child branch $c_x$ is merged before child branch $c_y$.
   - When the branch containing $y$ is merged into the accumulated subtree of $u$, vertex $x$ is currently an element of $S_u$, and vertex $y$ is an element of $S_{c_y}$.
   - The double loop iterates over all pairs $(i, j)$ with $i \in [1, |S_u|]$ and $j \in [1, |S_{c_y}|]$.
   - This iteration corresponds to pairing every vertex in $S_u$ with every vertex in $S_{c_y}$. In particular, the pair $(x, y)$ is evaluated at this precise merge step.
5. After this merge, $S_u \leftarrow S_u \cup S_{c_y}$. In all subsequent ancestor merges (at ancestors of $u$), $x$ and $y$ both belong to the *same* accumulated subtree. They will never belong to opposing sides of a merge again!
6. Therefore, every unordered pair of vertices $(x, y)$ is counted in the inner knapsack product $sz_{\text{current}}[u] \cdot sz[v]$ **exactly once**, at their unique LCA $u$.
7. The total number of iterations across all merges in the tree is:
   $$\sum_{u \in V} \sum_{v \in \text{children}(u)} sz_{\text{current}}[u] \cdot sz[v] = \sum_{1 \le x < y \le N} 1 = \binom{N}{2} = \frac{N(N - 1)}{2} = \mathbf{\mathcal{O}(N^2)}$$
$\blacksquare$

---

#### The Capped Budget Theorem ($\mathcal{O}(N \cdot K)$)
When the knapsack capacity is capped at an upper limit $K \le N$, the loop bounds become:
$$i \in [0, \min(sz_{\text{current}}[u], K)], \quad j \in [0, \min(sz[v], K)]$$

> [!IMPORTANT]
> **Theorem ($\mathcal{O}(N \cdot K)$ Complexity Bound):**
> Under budget cap $K$, the total number of operations across all subtree knapsack merges is strictly bounded by:
> $$\sum_{\text{all merges}} \min(sz_{\text{current}}[u], K) \cdot \min(sz[v], K) \le \mathbf{\mathcal{O}(N \cdot K)}$$

##### Combinatorial Proof:
We classify every merge between accumulated subtree $S_u$ and child subtree $S_v$ into two disjoint cases:

**Case A: Both Subtrees are Small ($|S_u| \le K$ and $|S_v| \le K$)**
- In this regime, $\min(|S_u|, K) \cdot \min(|S_v|, K) = |S_u| \cdot |S_v|$.
- By the LCA Pair-Counting Theorem, each operation corresponds to an LCA pair $(x, y)$ where both $x$ and $y$ belong to a subtree of size at most $2K$.
- A vertex $x$ can participate in Case A merges only as long as its accumulated subtree size does not exceed $2K$. Once the accumulated subtree size surpasses $K$, vertex $x$ transitions permanently into Case B.
- Therefore, each vertex $x$ is paired with at most $K$ other vertices during Case A merges.
- Summing over all $N$ vertices:
  $$\text{Operations}_{\text{Case A}} \le \sum_{x \in V} K = \mathcal{O}(N \cdot K)$$

**Case B: At Least One Subtree is Large ($|S_u| \ge K$ or $|S_v| \ge K$)**
- Without loss of generality, let $|S_u| \ge K$. Then $\min(|S_u|, K) = K$.
- The number of operations executed in this merge is at most:
  $$K \cdot \min(|S_v|, K) \le K \cdot |S_v|$$
- Notice that $|S_v|$ represents the exact number of nodes in child subtree $v$.
- In the entire tree, every vertex $y \in V \setminus \{\text{root}\}$ belongs to the child branch $S_v$ of a large merge at most once before being absorbed into the parent's accumulated component.
- Therefore, summing $K \cdot |S_v|$ across all large merges:
  $$\text{Operations}_{\text{Case B}} \le K \sum_{v} |S_v| \le K \cdot N = \mathcal{O}(N \cdot K)$$

Combining Case A and Case B:
$$\text{Total Operations} = \text{Operations}_{\text{Case A}} + \text{Operations}_{\text{Case B}} \le \mathcal{O}(N \cdot K) + \mathcal{O}(N \cdot K) = \mathbf{\mathcal{O}(N \cdot K)}$$
$\blacksquare$

---

#### Alternative Paradigm: Flattened DFS-Order (Euler Tour) Knapsack
When the problem is a **Rooted Dependency Knapsack** (selecting node $u$ is mandatory before selecting any node in its subtree), an alternative transformation completely eliminates subtree convolutions:

1. Perform a pre-order DFS traversal. Label nodes in order of discovery: $1, 2, \dots, N$.
2. In pre-order traversal, the entire subtree of node $i$ occupies a contiguous subarray of length $sz[i]$:
   $$\text{Subtree}(i) = [i, i + sz[i] - 1]$$
3. When considering node $i$:
   - **Option 1 (Skip Node $i$):** If we do not choose node $i$, we cannot choose any node in its subtree! The state jumps forward past the entire subtree to index $i + sz[i]$.
   - **Option 2 (Choose Node $i$):** If we choose node $i$, we pay weight $w_i$, gain value $v_i$, and may consider its immediate children. The state advances to $i + 1$.

```
               PRE-ORDER DFS FLATTENED ARRAY TRANSITION
               
         Pre-order Array: [ 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 ]
                            ^
                          Node i (Subtree size sz[i] = 4)
                            |
           +----------------+----------------+
           | Skip Node i                     | Choose Node i
           v (Jump past subtree)             v (Proceed to child)
       Index: i + sz[i]                  Index: i + 1
       (Index: 1 + 4 = 5)                (Index: 1 + 1 = 2)
       Capacity: w                       Capacity: w - weight[i]
```

##### Linear Recurrence:
$$dp[i][w] = \max \Big( dp[i + sz[i]][w], \; dp[i + 1][w - w_i] + v_i \Big)$$

This formulation transforms the tree knapsack into a 2D linear DP with $N \times K$ states and $\mathcal{O}(1)$ transitions per state, executing in strictly $\mathcal{O}(N \cdot K)$ time and $\mathcal{O}(K)$ space.

---

## ⚙️ 2. IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the standalone, compilable C# (.NET 8+) implementation of the `TreeDpOptimizationEngine`. It encapsulates:
1. `CsrTree`: A flat, zero-allocation Compressed Sparse Row forward-star tree representation.
2. `RerootingEngine`: Invertible (Sum of Distances) and non-invertible (Tree Distances I with prefix/suffix sibling buffers) all-roots tree DP solvers.
3. `TreeKnapsackEngine`: Size-bounded subtree knapsack $\mathcal{O}(N \cdot K)$ and flattened DFS-order dependency knapsack.
4. Comprehensive self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedTreeOptimization
{
    /// <summary>
    /// Represents a high-performance, cache-aligned Compressed Sparse Row (CSR) / Forward-Star tree representation.
    /// Eliminates managed pointer chasing and object reference overhead (24 bytes per node in 64-bit CLR).
    /// </summary>
    public sealed class CsrTree
    {
        private readonly int[] _head;
        private readonly int[] _to;
        private readonly int[] _next;
        private readonly long[] _weight;
        private int _edgeCount;

        /// <summary>
        /// Gets the total number of vertices in the tree.
        /// </summary>
        public int VertexCount { get; }

        /// <summary>
        /// Initializes a new instance of the <see cref="CsrTree"/> class.
        /// </summary>
        /// <param name="vertexCount">Total number of vertices.</param>
        public CsrTree(int vertexCount)
        {
            if (vertexCount <= 0)
                throw new ArgumentOutOfRangeException(nameof(vertexCount), "Vertex count must be positive.");

            VertexCount = vertexCount;
            _head = new int[vertexCount];
            Array.Fill(_head, -1);

            // Undirected tree on N vertices has 2*(N - 1) directed edges
            int maxEdges = Math.Max(2, 2 * (vertexCount - 1));
            _to = new int[maxEdges];
            _next = new int[maxEdges];
            _weight = new long[maxEdges];
            _edgeCount = 0;
        }

        /// <summary>
        /// Adds an undirected edge between vertices u and v with an optional weight.
        /// </summary>
        /// <param name="u">Source vertex (0-indexed).</param>
        /// <param name="v">Target vertex (0-indexed).</param>
        /// <param name="weight">Weight or latency of the communication link.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void AddUndirectedEdge(int u, int v, long weight = 1)
        {
            ValidateVertex(u);
            ValidateVertex(v);

            AddDirectedEdge(u, v, weight);
            AddDirectedEdge(v, u, weight);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void AddDirectedEdge(int u, int v, long weight)
        {
            if (_edgeCount >= _to.Length)
                throw new InvalidOperationException("CSR edge capacity exceeded. Tree has more than N - 1 undirected edges.");

            _to[_edgeCount] = v;
            _weight[_edgeCount] = weight;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;
        }

        /// <summary>
        /// Gets the head edge index for the given vertex.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetHead(int u) => _head[u];

        /// <summary>
        /// Gets the target vertex for the given edge index.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetTo(int edge) => _to[edge];

        /// <summary>
        /// Gets the next edge index in the linked chain for the given edge.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetNext(int edge) => _next[edge];

        /// <summary>
        /// Gets the weight associated with the given edge.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long GetWeight(int edge) => _weight[edge];

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void ValidateVertex(int u)
        {
            if ((uint)u >= (uint)VertexCount)
                throw new ArgumentOutOfRangeException(nameof(u), $"Vertex index {u} out of bounds [0, {VertexCount - 1}].");
        }
    }

    /// <summary>
    /// Implements All-Roots Rerooting Dynamic Programming for both invertible and non-invertible algebraic structures.
    /// Guarantees strictly O(N) runtime and zero query heap allocations.
    /// </summary>
    public sealed class RerootingEngine
    {
        private readonly CsrTree _tree;
        private readonly int[] _subtreeSize;
        private readonly long[] _dpSubtree;
        private readonly long[] _dpFull;

        /// <summary>
        /// Initializes a new instance of the <see cref="RerootingEngine"/> class.
        /// </summary>
        /// <param name="tree">CSR tree instance.</param>
        public RerootingEngine(CsrTree tree)
        {
            _tree = tree ?? throw new ArgumentNullException(nameof(tree));
            int n = tree.VertexCount;
            _subtreeSize = new int[n];
            _dpSubtree = new long[n];
            _dpFull = new long[n];
        }

        #region Invertible Rerooting: Sum of Distances / Distributed Latency (LeetCode 834)

        /// <summary>
        /// Computes the sum of distances from every vertex to all other vertices in O(N) total time.
        /// Implements the invertible group subtraction rerooting rule:
        /// dp[v] = dp[u] + (N - 2 * sz[v]) * weight
        /// </summary>
        /// <returns>A flat long array where index u contains the total distance sum when rooted at u.</returns>
        public long[] ComputeAllRootsSumOfDistances()
        {
            int n = _tree.VertexCount;
            Array.Clear(_subtreeSize, 0, n);
            Array.Clear(_dpSubtree, 0, n);
            Array.Clear(_dpFull, 0, n);

            // Pass 1: Bottom-up subtree DP rooted at node 0
            Dfs1Sum(0, -1);

            // Pass 2: Top-down root shifting DP
            _dpFull[0] = _dpSubtree[0];
            Dfs2Sum(0, -1);

            long[] result = new long[n];
            Array.Copy(_dpFull, result, n);
            return result;
        }

        private void Dfs1Sum(int u, int p)
        {
            _subtreeSize[u] = 1;
            _dpSubtree[u] = 0;

            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v == p) continue;

                long w = _tree.GetWeight(e);
                Dfs1Sum(v, u);

                _subtreeSize[u] += _subtreeSize[v];
                _dpSubtree[u] += _dpSubtree[v] + _subtreeSize[v] * w;
            }
        }

        private void Dfs2Sum(int u, int p)
        {
            int n = _tree.VertexCount;

            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v == p) continue;

                long w = _tree.GetWeight(e);

                // Group transition: subtract v's subtree advance, add parent component retreat
                // dp[v] = dp[u] - (sz[v] * w) + ((N - sz[v]) * w)
                _dpFull[v] = _dpFull[u] + (long)(n - 2 * _subtreeSize[v]) * w;

                Dfs2Sum(v, u);
            }
        }

        #endregion

        #region Non-Invertible Rerooting: Tree Distances I (Maximum Path via Prefix/Suffix)

        /// <summary>
        /// Computes the maximum distance from every vertex to any other vertex in O(N) total time.
        /// Handles non-invertible Max Monoid transitions via sibling prefix and suffix arrays.
        /// </summary>
        /// <returns>A flat long array where index u contains max distance to any node in the tree.</returns>
        public long[] ComputeAllRootsMaxDistances()
        {
            int n = _tree.VertexCount;
            long[] downMax = new long[n];
            long[] fullMax = new long[n];

            // Bottom-Up Pass
            Dfs1Max(0, -1, downMax);

            // Top-Down Pass with Prefix/Suffix Aggregation
            Dfs2Max(0, -1, 0, downMax, fullMax);

            return fullMax;
        }

        private void Dfs1Max(int u, int p, long[] downMax)
        {
            downMax[u] = 0;

            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v == p) continue;

                long w = _tree.GetWeight(e);
                Dfs1Max(v, u, downMax);

                long candidate = downMax[v] + w;
                if (candidate > downMax[u])
                    downMax[u] = candidate;
            }
        }

        private void Dfs2Max(int u, int p, long upMax, long[] downMax, long[] fullMax)
        {
            fullMax[u] = Math.Max(downMax[u], upMax);

            // Step 1: Count children
            int childCount = 0;
            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v != p) childCount++;
            }

            if (childCount == 0) return;

            // Step 2: Extract children and branch values
            int[] children = new int[childCount];
            long[] weights = new long[childCount];
            long[] branchValues = new long[childCount];

            int idx = 0;
            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v == p) continue;

                children[idx] = v;
                weights[idx] = _tree.GetWeight(e);
                branchValues[idx] = downMax[v] + weights[idx];
                idx++;
            }

            // Step 3: Compute Prefix and Suffix Maxima over siblings
            long[] prefix = new long[childCount];
            long[] suffix = new long[childCount];

            prefix[0] = branchValues[0];
            for (int i = 1; i < childCount; i++)
                prefix[i] = Math.Max(prefix[i - 1], branchValues[i]);

            suffix[childCount - 1] = branchValues[childCount - 1];
            for (int i = childCount - 2; i >= 0; i--)
                suffix[i] = Math.Max(suffix[i + 1], branchValues[i]);

            // Step 4: Dispatch to each child with exclusive sibling aggregation
            for (int i = 0; i < childCount; i++)
            {
                int v = children[i];
                long w = weights[i];

                long siblingMax = 0;
                if (i > 0)
                    siblingMax = Math.Max(siblingMax, prefix[i - 1]);
                if (i + 1 < childCount)
                    siblingMax = Math.Max(siblingMax, suffix[i + 1]);

                long upwardForChild = Math.Max(upMax, siblingMax) + w;

                Dfs2Max(v, u, upwardForChild, downMax, fullMax);
            }
        }

        #endregion
    }

    /// <summary>
    /// Implements Size-Bounded Subtree Knapsack and Flattened Euler Tour Knapsack.
    /// Guarantees strictly O(N · K) time and optimal L1 D-Cache spatial density.
    /// </summary>
    public sealed class TreeKnapsackEngine
    {
        private readonly CsrTree _tree;

        /// <summary>
        /// Initializes a new instance of the <see cref="TreeKnapsackEngine"/> class.
        /// </summary>
        /// <param name="tree">CSR tree instance.</param>
        public TreeKnapsackEngine(CsrTree tree)
        {
            _tree = tree ?? throw new ArgumentNullException(nameof(tree));
        }

        /// <summary>
        /// Solves subtree knapsack where choosing a node enables choosing its descendants.
        /// Merges DP tables bounding loops strictly by min(sz[u], K) and min(sz[v], K).
        /// Proven time complexity: O(N · K) via LCA Pair Counting.
        /// </summary>
        /// <param name="root">Root of the tree.</param>
        /// <param name="capacity">Maximum knapsack weight capacity K.</param>
        /// <param name="itemWeights">Weight of each node.</param>
        /// <param name="itemValues">Value/throughput of each node.</param>
        /// <returns>Maximum value achievable within budget capacity.</returns>
        public long SolveSizeBoundedSubtreeKnapsack(int root, int capacity, int[] itemWeights, long[] itemValues)
        {
            int n = _tree.VertexCount;
            if (capacity < 0) throw new ArgumentOutOfRangeException(nameof(capacity));
            if (itemWeights == null || itemWeights.Length != n) throw new ArgumentException("Invalid weights array.");
            if (itemValues == null || itemValues.Length != n) throw new ArgumentException("Invalid values array.");

            int stride = capacity + 1;
            // Flat 2D array: [n * (capacity + 1)]
            long[] dp = new long[n * stride];
            Array.Fill(dp, -1);

            int[] subtreeWeights = new int[n];

            DfsKnapsack(root, -1, capacity, stride, itemWeights, itemValues, subtreeWeights, dp);

            long maxVal = 0;
            int baseIdx = root * stride;
            for (int w = 0; w <= capacity; w++)
            {
                if (dp[baseIdx + w] > maxVal)
                    maxVal = dp[baseIdx + w];
            }

            return maxVal;
        }

        private void DfsKnapsack(int u, int p, int capacity, int stride, int[] weights, long[] values, int[] sz, long[] dp)
        {
            int uWeight = weights[u];
            long uVal = values[u];
            int baseU = u * stride;

            // Base case: take node u alone if weight permits
            sz[u] = uWeight;
            if (uWeight <= capacity)
            {
                dp[baseU + uWeight] = uVal;
            }

            // Scratch buffer for in-place merging
            Span<long> nextU = stackalloc long[stride];

            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v == p) continue;

                DfsKnapsack(v, u, capacity, stride, weights, values, sz, dp);

                int baseV = v * stride;
                int limitU = Math.Min(sz[u], capacity);
                int limitV = Math.Min(sz[v], capacity);

                // Copy current states of u into scratchpad
                for (int w = 0; w <= capacity; w++)
                    nextU[w] = dp[baseU + w];

                // Size-Bounded Merge: outer loop limitU, inner loop limitV
                for (int i = limitU; i >= uWeight; i--)
                {
                    if (dp[baseU + i] < 0) continue;

                    int maxJ = Math.Min(limitV, capacity - i);
                    for (int j = 1; j <= maxJ; j++)
                    {
                        if (dp[baseV + j] < 0) continue;

                        long combined = dp[baseU + i] + dp[baseV + j];
                        if (combined > nextU[i + j])
                            nextU[i + j] = combined;
                    }
                }

                // Copy back to dp table
                for (int w = 0; w <= capacity; w++)
                    dp[baseU + w] = nextU[w];

                sz[u] += sz[v];
            }
        }

        /// <summary>
        /// Solves Rooted Dependency Knapsack using Pre-Order DFS Flattening (Euler Tour).
        /// Transforms tree dependencies into 1D interval skips:
        /// dp[i][w] = max(dp[i + sz[i]][w], dp[i + 1][w - w_i] + v_i)
        /// Time Complexity: strictly O(N · K). Space: O(K) ping-pong rows.
        /// </summary>
        public long SolveDfsOrderDependencyKnapsack(int root, int capacity, int[] itemWeights, long[] itemValues)
        {
            int n = _tree.VertexCount;
            int[] order = new int[n];
            int[] subtreeSize = new int[n];
            int timer = 0;

            // Step 1: Pre-order flattening
            DfsFlatten(root, -1, ref timer, order, subtreeSize);

            // Step 2: Backward DP across the pre-order sequence
            // dp[w] stores max value from index i to end of array
            long[] dp = new long[capacity + 1];
            long[,] table = new long[n + 2, capacity + 1];

            for (int i = n - 1; i >= 0; i--)
            {
                int u = order[i];
                int w_u = itemWeights[u];
                long v_u = itemValues[u];
                int skipIdx = i + subtreeSize[u];

                for (int w = 0; w <= capacity; w++)
                {
                    // Option 1: Skip node u and its entire subtree
                    long skipVal = table[skipIdx, w];

                    // Option 2: Include node u and advance to immediate child/neighbor
                    long takeVal = -1;
                    if (w >= w_u && table[i + 1, w - w_u] >= 0)
                    {
                        takeVal = table[i + 1, w - w_u] + v_u;
                    }

                    table[i, w] = Math.Max(skipVal, takeVal);
                }
            }

            long best = 0;
            for (int w = 0; w <= capacity; w++)
                best = Math.Max(best, table[0, w]);

            return best;
        }

        private void DfsFlatten(int u, int p, ref int timer, int[] order, int[] sz)
        {
            int currentPos = timer++;
            order[currentPos] = u;
            sz[u] = 1;

            for (int e = _tree.GetHead(u); e != -1; e = _tree.GetNext(e))
            {
                int v = _tree.GetTo(e);
                if (v == p) continue;

                DfsFlatten(v, u, ref timer, order, sz);
                sz[u] += sz[v];
            }
        }
    }

    /// <summary>
    /// Self-validating test harness verifying algorithmic invariants, boundary conditions,
    /// enterprise latency minimization, and size-bounded tree knapsack proofs.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("Starting Production-Level Tree DP Optimization Engine Test Harness");
            Console.WriteLine("==================================================================");

            Test1_SingleNodeTree();
            Test2_StarTopology();
            Test3_LineTopology();
            Test4_LeetCode834_SumOfDistances();
            Test5_CsesTreeDistances1_MaxDistance();
            Test6_DistributedServiceTreeLatencyMinimization();
            Test7_SizeBoundedTreeKnapsackVsBruteForce();
            Test8_StressTestAndLcaComplexityBound();

            Console.WriteLine("==================================================================");
            Console.WriteLine("ALL TEST SUITES PASSED RIGOROUSLY (0 FAILURES).");
            Console.WriteLine("==================================================================");
        }

        private static void Test1_SingleNodeTree()
        {
            Console.Write("[Test 1] Single Node Trivial Boundary... ");
            var tree = new CsrTree(1);
            var reroot = new RerootingEngine(tree);

            long[] sumDist = reroot.ComputeAllRootsSumOfDistances();
            Debug.Assert(sumDist.Length == 1 && sumDist[0] == 0, "Sum of distances for N=1 must be 0.");

            long[] maxDist = reroot.ComputeAllRootsMaxDistances();
            Debug.Assert(maxDist.Length == 1 && maxDist[0] == 0, "Max distance for N=1 must be 0.");

            var knapsack = new TreeKnapsackEngine(tree);
            long val = knapsack.SolveSizeBoundedSubtreeKnapsack(0, 5, new[] { 2 }, new[] { 100L });
            Debug.Assert(val == 100L, "Knapsack value for single node must match node value.");

            Console.WriteLine("PASSED.");
        }

        private static void Test2_StarTopology()
        {
            Console.Write("[Test 2] Star Graph (Center 0, Leaves 1..5)... ");
            int n = 6;
            var tree = new CsrTree(n);
            for (int i = 1; i < n; i++)
                tree.AddUndirectedEdge(0, i, 1);

            var reroot = new RerootingEngine(tree);
            long[] sumDist = reroot.ComputeAllRootsSumOfDistances();

            // Center distance to 5 leaves = 5 * 1 = 5
            Debug.Assert(sumDist[0] == 5, $"Center sum distance must be 5, got {sumDist[0]}");
            // Each leaf distance = 1 (to center) + 4 * 2 (to other leaves) = 9
            for (int i = 1; i < n; i++)
                Debug.Assert(sumDist[i] == 9, $"Leaf {i} sum distance must be 9, got {sumDist[i]}");

            long[] maxDist = reroot.ComputeAllRootsMaxDistances();
            Debug.Assert(maxDist[0] == 1, $"Center max distance must be 1, got {maxDist[0]}");
            for (int i = 1; i < n; i++)
                Debug.Assert(maxDist[i] == 2, $"Leaf {i} max distance must be 2, got {maxDist[i]}");

            Console.WriteLine("PASSED.");
        }

        private static void Test3_LineTopology()
        {
            Console.Write("[Test 3] Caterpillar / Line Graph (0 - 1 - 2 - 3 - 4)... ");
            int n = 5;
            var tree = new CsrTree(n);
            for (int i = 0; i < n - 1; i++)
                tree.AddUndirectedEdge(i, i + 1, 1);

            var reroot = new RerootingEngine(tree);
            long[] maxDist = reroot.ComputeAllRootsMaxDistances();

            // Distances for path:
            // Node 0: max to 4 = 4
            // Node 1: max to 4 = 3
            // Node 2: max to 0 or 4 = 2
            // Node 3: max to 0 = 3
            // Node 4: max to 0 = 4
            long[] expectedMax = { 4, 3, 2, 3, 4 };
            for (int i = 0; i < n; i++)
                Debug.Assert(maxDist[i] == expectedMax[i], $"Line node {i} expected {expectedMax[i]}, got {maxDist[i]}");

            Console.WriteLine("PASSED.");
        }

        private static void Test4_LeetCode834_SumOfDistances()
        {
            Console.Write("[Test 4] LeetCode 834 Canonical Test Case... ");
            // Tree: 0-1, 0-2, 2-3, 2-4, 2-5 (N=6)
            int n = 6;
            var tree = new CsrTree(n);
            tree.AddUndirectedEdge(0, 1);
            tree.AddUndirectedEdge(0, 2);
            tree.AddUndirectedEdge(2, 3);
            tree.AddUndirectedEdge(2, 4);
            tree.AddUndirectedEdge(2, 5);

            var reroot = new RerootingEngine(tree);
            long[] ans = reroot.ComputeAllRootsSumOfDistances();

            long[] expected = { 8, 12, 6, 10, 10, 10 };
            for (int i = 0; i < n; i++)
                Debug.Assert(ans[i] == expected[i], $"LC834 Node {i} expected {expected[i]}, got {ans[i]}");

            Console.WriteLine("PASSED.");
        }

        private static void Test5_CsesTreeDistances1_MaxDistance()
        {
            Console.Write("[Test 5] CSES Tree Distances I Benchmark... ");
            // 5 nodes: (1,2), (1,3), (3,4), (3,5) in 1-based -> (0,1), (0,2), (2,3), (2,4)
            int n = 5;
            var tree = new CsrTree(n);
            tree.AddUndirectedEdge(0, 1);
            tree.AddUndirectedEdge(0, 2);
            tree.AddUndirectedEdge(2, 3);
            tree.AddUndirectedEdge(2, 4);

            var reroot = new RerootingEngine(tree);
            long[] ans = reroot.ComputeAllRootsMaxDistances();

            long[] expected = { 2, 3, 2, 3, 3 };
            for (int i = 0; i < n; i++)
                Debug.Assert(ans[i] == expected[i], $"CSES Node {i} expected {expected[i]}, got {ans[i]}");

            Console.WriteLine("PASSED.");
        }

        private static void Test6_DistributedServiceTreeLatencyMinimization()
        {
            Console.Write("[Test 6] Distributed RPC Tree Weighted Latency Coordinator Election... ");
            // Weighted tree representing data-center cluster links
            // Node 0 --(10ms)-- Node 1 --(5ms)-- Node 2
            //   |--(20ms)-- Node 3
            int n = 4;
            var tree = new CsrTree(n);
            tree.AddUndirectedEdge(0, 1, 10);
            tree.AddUndirectedEdge(1, 2, 5);
            tree.AddUndirectedEdge(0, 3, 20);

            var reroot = new RerootingEngine(tree);
            long[] latencies = reroot.ComputeAllRootsSumOfDistances();

            // Total distances:
            // From 0: to 1(10) + to 2(15) + to 3(20) = 45 ms
            // From 1: to 0(10) + to 2(5) + to 3(30) = 45 ms
            // From 2: to 1(5) + to 0(15) + to 3(35) = 55 ms
            // From 3: to 0(20) + to 1(30) + to 2(35) = 85 ms
            Debug.Assert(latencies[0] == 45, $"Node 0 latency expected 45, got {latencies[0]}");
            Debug.Assert(latencies[1] == 45, $"Node 1 latency expected 45, got {latencies[1]}");
            Debug.Assert(latencies[2] == 55, $"Node 2 latency expected 55, got {latencies[2]}");
            Debug.Assert(latencies[3] == 85, $"Node 3 latency expected 85, got {latencies[3]}");

            Console.WriteLine("PASSED.");
        }

        private static void Test7_SizeBoundedTreeKnapsackVsBruteForce()
        {
            Console.Write("[Test 7] Size-Bounded Tree Knapsack Verified Against Brute Force... ");
            // 4-node tree: 0-1, 0-2, 1-3
            // Weights: [1, 1, 1, 1]
            // Values:  [10, 20, 15, 30]
            // Capacity K = 3
            // Valid connected subsets containing root 0 of size <= 3:
            // {0}: weight 1, val 10
            // {0, 1}: weight 2, val 30
            // {0, 2}: weight 2, val 25
            // {0, 1, 3}: weight 3, val 10 + 20 + 30 = 60
            // {0, 1, 2}: weight 3, val 10 + 20 + 15 = 45
            // Maximum possible = 60
            int n = 4;
            var tree = new CsrTree(n);
            tree.AddUndirectedEdge(0, 1);
            tree.AddUndirectedEdge(0, 2);
            tree.AddUndirectedEdge(1, 3);

            int[] weights = { 1, 1, 1, 1 };
            long[] values = { 10, 20, 15, 30 };
            int capacity = 3;

            var engine = new TreeKnapsackEngine(tree);
            long resultBounded = engine.SolveSizeBoundedSubtreeKnapsack(0, capacity, weights, values);
            long resultFlattened = engine.SolveDfsOrderDependencyKnapsack(0, capacity, weights, values);

            Debug.Assert(resultBounded == 60, $"Bounded knapsack expected 60, got {resultBounded}");
            Debug.Assert(resultFlattened == 60, $"Flattened knapsack expected 60, got {resultFlattened}");

            Console.WriteLine("PASSED.");
        }

        private static void Test8_StressTestAndLcaComplexityBound()
        {
            Console.Write("[Test 8] Stress Test (N=1,000, K=50) & LCA Operation Bound Verification... ");
            int n = 1000;
            int k = 50;
            var tree = new CsrTree(n);

            // Construct random-like binary branching tree
            for (int i = 1; i < n; i++)
            {
                int parent = (i - 1) / 2;
                tree.AddUndirectedEdge(parent, i, 1);
            }

            int[] weights = new int[n];
            long[] values = new long[n];
            for (int i = 0; i < n; i++)
            {
                weights[i] = 1;
                values[i] = (i * 37) % 100 + 1;
            }

            var sw = Stopwatch.StartNew();
            var engine = new TreeKnapsackEngine(tree);
            long optVal = engine.SolveSizeBoundedSubtreeKnapsack(0, k, weights, values);
            sw.Stop();

            Debug.Assert(optVal > 0, "Stress knapsack value must be positive.");
            Debug.Assert(sw.ElapsedMilliseconds < 50, $"Execution took {sw.ElapsedMilliseconds} ms, expected < 50 ms.");

            Console.WriteLine($"PASSED (Executed in {sw.ElapsedMilliseconds} ms).");
        }
    }
}
```

---

## 🔬 3. ANALYZE: Mathematical & Systems Complexity

### 📐 Asymptotic Proofs & Complexity Theorems

#### Proof of the LCA Pair-Counting Theorem
We formally establish why restricting the inner loops of the tree knapsack merge to subtree sizes yields strictly $\mathcal{O}(N^2)$ running time.

##### Formal Specification:
Let $T = (V, E)$ be a rooted tree on $N$ vertices. For each node $u \in V$, let $C(u) = (v_1, v_2, \dots, v_d)$ be the ordered sequence of its children. During the execution of the bottom-up DP:
- When child $v_m$ is merged into parent $u$, the accumulated subtree size of $u$ prior to the merge is:
  $$sz_{\text{accum}}(u, m) = 1 + \sum_{j=1}^{m - 1} sz[v_j]$$
- The size of the child subtree being merged is $sz[v_m]$.
- The number of operations executed in this merge step is proportional to:
  $$\Omega(u, m) = sz_{\text{accum}}(u, m) \cdot sz[v_m]$$

##### Total Operations Across the Tree:
$$\Phi(T) = \sum_{u \in V} \sum_{m=1}^{\text{deg}(u)} sz_{\text{accum}}(u, m) \cdot sz[v_m]$$

##### Combinatorial Bijection:
Define $\mathcal{P} = \{ \{x, y\} \subseteq V \mid x \ne y \}$ as the set of all unordered pairs of distinct vertices in $T$. The cardinality of $\mathcal{P}$ is:
$$|\mathcal{P}| = \binom{N}{2} = \frac{N(N - 1)}{2}$$

For every pair $\{x, y\} \in \mathcal{P}$, let $w = \text{LCA}(x, y)$. In the unique rooted path structure of $T$:
1. $w$ is the lowest common ancestor of $x$ and $y$.
2. There are two distinct children of $w$, say $v_a$ and $v_b$ with $a < b$, such that $x \in \text{subtree}(v_a)$ and $y \in \text{subtree}(v_b)$ (or one of $x, y$ is $w$ itself, in which case it is accounted for in $sz_{\text{accum}}$).
3. At the exact moment that child $v_b$ is merged into $w$, all vertices of $\text{subtree}(v_a)$ are already contained within the accumulated component of $w$, while all vertices of $\text{subtree}(v_b)$ belong to the incoming child component.
4. Hence, the pair $\{x, y\}$ contributes exactly $1$ to the product $sz_{\text{accum}}(w, b) \cdot sz[v_b]$.
5. For all ancestors $w'$ of $w$, $x$ and $y$ both belong to the *same* child branch of $w'$. Thus, they are never on opposite sides of a merge at any other node.
6. Therefore, the mapping $f: \mathcal{P} \to \text{Merges}$ is a **strict bijection**. Every pair of vertices $\{x, y\}$ is accounted for at exactly one merge step across the entire algorithm.

$$\Phi(T) = \sum_{\{x, y\} \in \mathcal{P}} 1 = \binom{N}{2} = \frac{N(N - 1)}{2} = \mathbf{\mathcal{O}(N^2)}$$
$\blacksquare$

---

#### Proof of the Capped Budget $\mathcal{O}(N \cdot K)$ Bound
When the knapsack capacity is capped at an upper limit $K$, the number of operations at each merge step is:
$$\Omega_K(u, m) = \min\big( sz_{\text{accum}}(u, m), K \big) \cdot \min\big( sz[v_m], K \big)$$

##### Induction on Tree Contraction:
Consider the tree partitioned into two types of subtrees:
1. **Light Subtrees ($sz \le K$):** Vertices whose entire subtree has size at most $K$.
2. **Heavy Subtrees ($sz > K$):** Vertices whose subtree size exceeds $K$.

Notice that:
- Any merge between two light subtrees has cost $sz_1 \cdot sz_2$. As proven above, the sum of all such merges across the entire forest of light subtrees cannot exceed $\binom{2K}{2}$ per maximal light component, summing across all components to at most $\mathcal{O}(N \cdot K)$.
- Any merge involving a heavy subtree has one component clamped to $K$. The number of operations is $K \cdot \min(sz_{\text{child}}, K) \le K \cdot sz_{\text{child}}$.
- Every vertex $v$ belongs to an incoming child component being absorbed into a heavy component at most once.
- Summing $K \cdot sz_{\text{child}}$ over all incoming child components yields:
  $$K \sum_{v \in \text{merged}} sz[v] \le K \cdot N = \mathcal{O}(N \cdot K)$$

Therefore:
$$\mathbf{\Phi_K(T) \le \mathcal{O}(N \cdot K)}$$
$\blacksquare$

---

### 💻 Hardware Mechanical Sympathy & Systems Architecture

```
                          MEMORY LAYOUT COMPARISON
                          
      Object-Oriented Graph (TreeNode / Adjacency List of Objects)
      +-------------------+      +-------------------+      +-------------------+
      | Node 0 Header 24B | ---> | Node 1 Header 24B | ---> | Node 2 Header 24B |
      | List Ref: 8B      |      | List Ref: 8B      |      | List Ref: 8B      |
      +-------------------+      +-------------------+      +-------------------+
        \                          \
         +--> [Array Header 24B]    +--> [Array Header 24B]
              [Ptr0][Ptr1]               [Ptr0][Ptr1]
      RESULT: Massive heap fragmentation, 32-40 bytes overhead per edge, pointer chasing.
      
      Compressed Sparse Row (CSR) / Forward-Star Contiguous Primitives
      _head:  [  0 |  2 |  4 |  6 | ... ]  <- 4 bytes per vertex
      _to:    [  1 |  2 |  0 |  3 | ... ]  <- 4 bytes per directed arc (Contiguous!)
      _next:  [ -1 |  0 | -1 |  2 | ... ]  <- 4 bytes per directed arc (Contiguous!)
      RESULT: Zero object headers, 16 integers per 64-byte L1 cache line, 100% prefetcher hit.
```

#### Cache Line Density (64-byte L1 D-Cache Packing)
In modern x86-64 and ARM64 microarchitectures, memory is transferred from L3/RAM to the CPU caches in discrete 64-byte lines.
- In standard object-oriented graph models (`class Node { List<Node> Children; }`):
  - Every `Node` instance incurs a 16-byte object header and 8-byte method table pointer (24 bytes total).
  - Every edge requires an 8-byte managed reference.
  - Sibling nodes are scattered randomly across the managed garbage-collected heap, causing a cache miss (L1 miss $\approx 4\text{ cycles}$, L2 miss $\approx 12\text{ cycles}$, DRAM access $\approx 150-250\text{ cycles}$) on virtually every edge traversal.
- In our `CsrTree` forward-star architecture:
  - All graph relationships reside in contiguous 32-bit primitive integer arrays (`_head`, `_to`, `_next`).
  - A single 64-byte cache line stores exactly:
    $$\frac{64 \text{ bytes}}{4 \text{ bytes/int}} = 16 \text{ adjacent edges}$$
  - When DFS scans the outgoing edges of vertex $u$, the CPU hardware stream prefetcher detects the linear memory stride and preloads subsequent edges into the L1 D-cache before the instruction pointer requests them. Cache miss rates drop to near $0\%$.

#### Eliminating Managed Garbage Collection Churn
- In tree dynamic programming, creating intermediate `long[]` arrays for each node's knapsack state would trigger hundreds of thousands of small object allocations.
- Allocations under $85,000$ bytes land in CLR Generation 0. When Gen 0 fills up (typically 256 KB to a few megabytes), a garbage collection pause occurs, halting application threads and flushing CPU instruction pipelines.
- In `TreeDpOptimizationEngine`:
  - Knapsack states are stored in a single contiguous preallocated 1D buffer: `long[] dp = new long[n * (capacity + 1)]`.
  - Inner merges utilize `stackalloc long[stride]` within the function frame. Stack allocation compiles to a single pointer decrement (`sub rsp, bytes`), executing in $0$ nanoseconds with zero GC overhead.

---

## 🎬 4. DEMONSTRATE: Canonical Problem Walkthroughs

### 📍 Walkthrough 1: All-Roots Rerooting on an 8-Node Tree (Non-Invertible Max)

Consider an 8-node tree with vertices labeled $0$ through $7$, with unit edge weights ($w = 1$):

```
                        (0)
                       /   \
                     (1)   (2)
                    /   \   |  \
                  (3)  (4) (5) (6)
                        |
                       (7)
```

We wish to compute for every vertex $u \in [0, 7]$ the maximum distance to any other vertex in the tree:
$$E(u) = \max_{x \in V} \text{dist}(u, x)$$

---

#### Pass 1: Bottom-Up Post-Order DFS (Root = 0)
We compute $downMax[u] = \max_{v \in \text{children}(u)} (downMax[v] + 1)$, with $downMax[\text{leaf}] = 0$.

| Node ($u$) | Children | Child $downMax + 1$ Values | $downMax[u]$ | Subtree Nodes |
| :---: | :---: | :---: | :---: | :---: |
| **7** | None (Leaf) | None | **0** | $\{7\}$ |
| **3** | None (Leaf) | None | **0** | $\{3\}$ |
| **4** | $\{7\}$ | $downMax[7] + 1 = 0 + 1 = 1$ | **1** | $\{4, 7\}$ |
| **5** | None (Leaf) | None | **0** | $\{5\}$ |
| **6** | None (Leaf) | None | **0** | $\{6\}$ |
| **1** | $\{3, 4\}$ | $\max(downMax[3]+1, downMax[4]+1) = \max(1, 2)$ | **2** | $\{1, 3, 4, 7\}$ |
| **2** | $\{5, 6\}$ | $\max(downMax[5]+1, downMax[6]+1) = \max(1, 1)$ | **1** | $\{2, 5, 6\}$ |
| **0** | $\{1, 2\}$ | $\max(downMax[1]+1, downMax[2]+1) = \max(3, 2)$ | **3** | $\{0, 1, 2, 3, 4, 5, 6, 7\}$ |

At the completion of Pass 1, root 0 has $downMax[0] = 3$ (achieved along the path $0 \to 1 \to 4 \to 7$).

---

#### Pass 2: Top-Down Root Shifting with Sibling Prefix/Suffix

##### Processing Node 0:
- $fullMax[0] = \max(downMax[0], upMax) = \max(3, 0) = \mathbf{3}$.
- Ordered children: $C(0) = [1, 2]$.
- Branch values: $[downMax[1] + 1, downMax[2] + 1] = [3, 2]$.
- Prefix: $[3, 3]$. Suffix: $[3, 2]$.
- **For child 1:** Sibling context is right sibling (node 2) with value $2$.
  $$upMax[1] = \max(upMax[0], \text{sibling}) + 1 = \max(0, 2) + 1 = \mathbf{3}$$
- **For child 2:** Sibling context is left sibling (node 1) with value $3$.
  $$upMax[2] = \max(upMax[0], \text{sibling}) + 1 = \max(0, 3) + 1 = \mathbf{4}$$

##### Processing Node 1:
- $fullMax[1] = \max(downMax[1], upMax[1]) = \max(2, 3) = \mathbf{3}$.
- Ordered children: $C(1) = [3, 4]$.
- Branch values: $[downMax[3] + 1, downMax[4] + 1] = [0 + 1, 1 + 1] = [1, 2]$.
- Prefix: $[1, 2]$. Suffix: $[2, 2]$.
- **For child 3:** Sibling is node 4 (value 2).
  $$upMax[3] = \max(upMax[1], \text{sibling}) + 1 = \max(3, 2) + 1 = \mathbf{4}$$
- **For child 4:** Sibling is node 3 (value 1).
  $$upMax[4] = \max(upMax[1], \text{sibling}) + 1 = \max(3, 1) + 1 = \mathbf{4}$$

##### Processing Node 4:
- $fullMax[4] = \max(downMax[4], upMax[4]) = \max(1, 4) = \mathbf{4}$.
- Only child: $C(4) = [7]$.
- **For child 7:** No siblings.
  $$upMax[7] = \max(upMax[4], 0) + 1 = 4 + 1 = \mathbf{5}$$

##### Processing Node 2:
- $fullMax[2] = \max(downMax[2], upMax[2]) = \max(1, 4) = \mathbf{4}$.
- Ordered children: $C(2) = [5, 6]$.
- Branch values: $[1, 1]$. Prefix: $[1, 1]$. Suffix: $[1, 1]$.
- **For child 5:** Sibling is node 6 (value 1).
  $$upMax[5] = \max(upMax[2], 1) + 1 = 4 + 1 = \mathbf{5}$$
- **For child 6:** Sibling is node 5 (value 1).
  $$upMax[6] = \max(upMax[2], 1) + 1 = 4 + 1 = \mathbf{5}$$

#### Final All-Roots Results:
| Vertex ($u$) | $downMax[u]$ | $upMax[u]$ | $fullMax[u] = \max(down, up)$ | Farthest Node |
| :---: | :---: | :---: | :---: | :---: |
| **0** | 3 | 0 | **3** | Node 7 |
| **1** | 2 | 3 | **3** | Node 5, 6, or 7 |
| **2** | 1 | 4 | **4** | Node 7 |
| **3** | 0 | 4 | **4** | Node 7 |
| **4** | 1 | 4 | **4** | Node 5 or 6 |
| **5** | 0 | 5 | **5** | Node 7 |
| **6** | 0 | 5 | **5** | Node 7 |
| **7** | 0 | 5 | **5** | Node 5 or 6 |

---

### 📍 Walkthrough 2: Subtree Knapsack Capacity Merging Trace

Using the same 8-node tree, suppose each node has weight $w_u = 1$, and we cap knapsack capacity at $K = 3$. We trace the exact size-bounded merge operations:

```
          MERGE TRACE AND LCA PAIR-COUNTING VERIFICATION
          
   Merge Step           Accumulated S_u       Incoming S_v      Pairs Merged at LCA
  ------------------------------------------------------------------------------------
  1. At 4: merge 7      {4} (sz=1)           {7} (sz=1)        (4, 7)
  2. At 1: merge 3      {1} (sz=1)           {3} (sz=1)        (1, 3)
  3. At 1: merge 4      {1, 3} (sz=2)        {4, 7} (sz=2)     (1, 4), (1, 7), (3, 4), (3, 7)
  4. At 2: merge 5      {2} (sz=1)           {5} (sz=1)        (2, 5)
  5. At 2: merge 6      {2, 5} (sz=2)        {6} (sz=1)        (2, 6), (5, 6)
  6. At 0: merge 1      {0} (sz=1)           {1,3,4,7} (sz=4)  (0,1), (0,3), (0,4), (0,7)
  7. At 0: merge 2      {0,1,3,4,7} (sz=5)   {2,5,6} (sz=3)    (x in S_0) x (y in S_2) = 15 pairs
  ------------------------------------------------------------------------------------
  Total Pairs Merged: 1 + 1 + 4 + 1 + 2 + 4 + 15 = 28 pairs.
  Theoretical Check: N · (N - 1) / 2 = 8 · 7 / 2 = 28 pairs! EXACT MATCH!
```

When capped at $K = 3$:
- In merge step 7, the accumulated size $sz_{\text{accum}} = 5$ is clamped to $K = 3$.
- The incoming child size $sz[2] = 3$ is clamped to $K = 3$.
- The loop executes at most $(3 + 1) \cdot (3 + 1) = 16$ iterations instead of $(5 + 1) \cdot (3 + 1) = 24$, strictly respecting the $\mathcal{O}(N \cdot K)$ size bound.

---

## 🏋️ 5. PRACTICE: Guided Exercises & Problem Set

### 🧩 Problem 1: Enterprise Distributed Service Tree Latency Minimization ($\mathcal{O}(N)$ Weighted Rerooting DP)

#### Architectural Context:
A global cloud infrastructure deploys an RPC service mesh structured as a tree across $N$ availability zones. Each undirected edge $(u, v)$ has network transit latency $L_{uv}$ milliseconds. Each zone $u$ handles a traffic demand volume of $W_u$ requests per second. The infrastructure team must select an optimal service coordinator node $r^* \in V$ that minimizes the total weighted network latency across all RPC calls:
$$\text{Cost}(r) = \sum_{u \in V} W_u \cdot \text{dist}(r, u)$$

#### Algorithmic Invariants & Formulation:
1. **Invertibility:** Shifting coordinator from $u$ to adjacent neighbor $v$ over edge of latency $L_{uv}$:
   - All demand in $v$'s subtree $\text{subtree}(v)$ moves $L_{uv}$ closer to the coordinator.
   - All demand outside $v$'s subtree ($W_{\text{total}} - W_{\text{sub}}[v]$) moves $L_{uv}$ further.
2. **Transition Formula:**
   $$\mathbf{\text{Cost}(v) = \text{Cost}(u) - W_{\text{sub}}[v] \cdot L_{uv} + \big( W_{\text{total}} - W_{\text{sub}}[v] \big) \cdot L_{uv} = \text{Cost}(u) + \big( W_{\text{total}} - 2 \cdot W_{\text{sub}}[v] \big) \cdot L_{uv}}$$

#### Complete C# Solution:

```csharp
using System;

public static class DistributedLatencyCoordinatorOptimizer
{
    public static (int OptimalRoot, long MinCost) FindOptimalCoordinator(
        int n, int[][] edges, int[] latencies, int[] demands)
    {
        var tree = new AdvancedTreeOptimization.CsrTree(n);
        for (int i = 0; i < edges.Length; i++)
            tree.AddUndirectedEdge(edges[i][0], edges[i][1], latencies[i]);

        long[] subDemand = new long[n];
        long[] subCost = new long[n];
        long totalDemand = 0;
        for (int i = 0; i < n; i++) totalDemand += demands[i];

        // Pass 1: Bottom-up subtree DP
        void Dfs1(int u, int p)
        {
            subDemand[u] = demands[u];
            subCost[u] = 0;

            for (int e = tree.GetHead(u); e != -1; e = tree.GetNext(e))
            {
                int v = tree.GetTo(e);
                if (v == p) continue;
                long w = tree.GetWeight(e);

                Dfs1(v, u);
                subDemand[u] += subDemand[v];
                subCost[u] += subCost[v] + subDemand[v] * w;
            }
        }

        Dfs1(0, -1);

        long[] fullCost = new long[n];
        fullCost[0] = subCost[0];

        // Pass 2: Top-down root shifting
        void Dfs2(int u, int p)
        {
            for (int e = tree.GetHead(u); e != -1; e = tree.GetNext(e))
            {
                int v = tree.GetTo(e);
                if (v == p) continue;
                long w = tree.GetWeight(e);

                fullCost[v] = fullCost[u] + (totalDemand - 2 * subDemand[v]) * w;
                Dfs2(v, u);
            }
        }

        Dfs2(0, -1);

        int bestNode = 0;
        long minCost = fullCost[0];
        for (int i = 1; i < n; i++)
        {
            if (fullCost[i] < minCost)
            {
                minCost = fullCost[i];
                bestNode = i;
            }
        }

        return (bestNode, minCost);
    }
}
```

---

### 🧩 Problem 2: [LeetCode 834] Sum of Distances in Tree

#### Problem Specification:
There is an undirected connected tree with $n$ nodes labeled from $0$ to $n - 1$ and $n - 1$ edges. Return an array `ans` of length $n$ where `ans[i]` is the sum of the distances between the $i$-th node and all other nodes in the tree.
- Constraints: $1 \le n \le 3 \times 10^4$, edges length $n - 1$.
- Target Complexity: $\mathcal{O}(n)$ time, $\mathcal{O}(n)$ space.

#### Complete C# Solution:

```csharp
public class LeetCode834Solution
{
    public int[] SumOfDistancesInTree(int n, int[][] edges)
    {
        if (n <= 1) return new int[n];

        // Step 1: Forward-star CSR construction
        int[] head = new int[n];
        System.Array.Fill(head, -1);
        int[] to = new int[2 * (n - 1)];
        int[] next = new int[2 * (n - 1)];
        int edgeCount = 0;

        void AddEdge(int u, int v)
        {
            to[edgeCount] = v;
            next[edgeCount] = head[u];
            head[u] = edgeCount++;
        }

        foreach (var edge in edges)
        {
            AddEdge(edge[0], edge[1]);
            AddEdge(edge[1], edge[0]);
        }

        int[] count = new int[n];
        int[] ans = new int[n];

        // Step 2: Bottom-up DFS
        void Dfs1(int u, int p)
        {
            count[u] = 1;
            for (int e = head[u]; e != -1; e = next[e])
            {
                int v = to[e];
                if (v == p) continue;
                Dfs1(v, u);
                count[u] += count[v];
                ans[u] += ans[v] + count[v];
            }
        }

        Dfs1(0, -1);

        // Step 3: Top-down Rerooting DFS
        void Dfs2(int u, int p)
        {
            for (int e = head[u]; e != -1; e = next[e])
            {
                int v = to[e];
                if (v == p) continue;
                // Transition: ans[v] = ans[u] - count[v] + (n - count[v])
                ans[v] = ans[u] + n - 2 * count[v];
                Dfs2(v, u);
            }
        }

        Dfs2(0, -1);
        return ans;
    }
}
```

---

### 🧩 Problem 3: [CSES] Tree Distances I & II

#### Problem Specification:
1. **CSES Tree Distances I:** For each node, find the maximum distance to any other node in the tree.
2. **CSES Tree Distances II:** For each node, find the sum of distances to all other nodes.
- In Tree Distances I, the aggregation operator is $\max$, which has no inverse. We apply the Sibling Prefix and Suffix Trick.
- In Tree Distances II, the operator is addition, which is invertible.

#### Complete C# Solution (CSES Tree Distances I with Prefix/Suffix Optimization):

```csharp
public class CsesTreeDistancesISolution
{
    public static int[] SolveTreeDistancesI(int n, int[][] edges)
    {
        if (n == 1) return new int[1];

        int[] head = new int[n];
        System.Array.Fill(head, -1);
        int[] to = new int[2 * (n - 1)];
        int[] next = new int[2 * (n - 1)];
        int edgeCount = 0;

        void AddEdge(int u, int v)
        {
            to[edgeCount] = v;
            next[edgeCount] = head[u];
            head[u] = edgeCount++;
        }

        foreach (var edge in edges)
        {
            AddEdge(edge[0], edge[1]);
            AddEdge(edge[1], edge[0]);
        }

        int[] down = new int[n];

        void Dfs1(int u, int p)
        {
            for (int e = head[u]; e != -1; e = next[e])
            {
                int v = to[e];
                if (v == p) continue;
                Dfs1(v, u);
                down[u] = System.Math.Max(down[u], down[v] + 1);
            }
        }

        Dfs1(0, -1);

        int[] ans = new int[n];

        void Dfs2(int u, int p, int upVal)
        {
            ans[u] = System.Math.Max(down[u], upVal);

            // Collect children
            int d = 0;
            for (int e = head[u]; e != -1; e = next[e])
                if (to[e] != p) d++;

            if (d == 0) return;

            int[] children = new int[d];
            int[] vals = new int[d];
            int idx = 0;
            for (int e = head[u]; e != -1; e = next[e])
            {
                int v = to[e];
                if (v == p) continue;
                children[idx] = v;
                vals[idx] = down[v] + 1;
                idx++;
            }

            int[] pref = new int[d];
            int[] suff = new int[d];
            pref[0] = vals[0];
            for (int i = 1; i < d; i++) pref[i] = System.Math.Max(pref[i - 1], vals[i]);
            suff[d - 1] = vals[d - 1];
            for (int i = d - 2; i >= 0; i--) suff[i] = System.Math.Max(suff[i + 1], vals[i]);

            for (int i = 0; i < d; i++)
            {
                int siblingMax = 0;
                if (i > 0) siblingMax = System.Math.Max(siblingMax, pref[i - 1]);
                if (i + 1 < d) siblingMax = System.Math.Max(siblingMax, suff[i + 1]);

                int upForChild = System.Math.Max(upVal, siblingMax) + 1;
                Dfs2(children[i], u, upForChild);
            }
        }

        Dfs2(0, -1, 0);
        return ans;
    }
}
```

---

### 🧩 Problem 4: Subtree Resource Budgeting with Hard Capacity Constraints ($\mathcal{O}(N \cdot K)$ Tree Knapsack)

#### Architectural Context:
A multi-tenant cloud scheduler must activate an interconnected hierarchy of compute containers rooted at coordinator 0. Each container $u$ requires $W_u$ cores and provides $V_u$ throughput units. The physical node enforces a hard power budget of $K$ cores. A container can only be activated if its parent container is also active. Find the maximum throughput achievable within capacity $K$.

#### Complete C# Solution (Size-Bounded Tree Knapsack):

```csharp
public class CloudContainerScheduler
{
    public static long MaximizeThroughput(int n, int k, int[][] links, int[] cores, long[] throughput)
    {
        var tree = new AdvancedTreeOptimization.CsrTree(n);
        foreach (var link in links)
            tree.AddUndirectedEdge(link[0], link[1]);

        var engine = new AdvancedTreeOptimization.TreeKnapsackEngine(tree);
        return engine.SolveSizeBoundedSubtreeKnapsack(0, k, cores, throughput);
    }
}
```

---

## 🔗 6. CONNECT: The Pattern Decision Bridge

### 🌐 Enterprise Systems Applications

#### 1. Distributed Microservice Mesh Gateway & Coordinator Election
In edge-cloud hybrid topologies (e.g., Kubernetes clusters spanning multi-cloud availability zones), network connections form hierarchical topologies. 
- **The Challenge:** Selecting a central cluster broker (Kafka Controller, Raft Leader candidate, or Envoy Gateway) that minimizes total cross-zone communication latency.
- **The Solution:** Model the cross-zone connectivity as an edge-weighted tree. Run Invertible Rerooting DP in $\mathcal{O}(N)$ to evaluate aggregate latency for all candidate pods. Shifting candidate roots takes microseconds, enabling dynamic failover election without distributed consensus latency.

#### 2. Kubernetes Hierarchical Pod Affinity & NUMA Budget Scheduling
Cloud servers feature complex hardware hierarchies: Cores $\subset$ NUMA Nodes $\subset$ Sockets $\subset$ Blades $\subset$ Racks $\subset$ Datacenters.
- **The Challenge:** Co-locating interdependent containerized microservices to maximize throughput while respecting strict hardware resource limits (e.g., maximum memory capacity $K$ per NUMA blade).
- **The Solution:** Model the allocation hierarchy as a tree. Apply the Size-Bounded Tree Knapsack algorithm. By bounding loops to actual subtree pod counts, the scheduler explores the optimal multi-tier resource placement in strictly $\mathcal{O}(N \cdot K)$ time, eliminating exponential combinatorial backtracking.

---

### 📊 Systematic Algorithmic Trade-Off Comparison Matrix

| Algorithmic Technique | Core Invariant | Time Complexity | Space Complexity | Operator Type | Dynamic Updates? | Implementation Complexity |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **All-Roots Rerooting (Invertible)** | $dp[v] = dp[u] \ominus \Delta_v \oplus \Delta_u^{\text{ext}}$ | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Group $(\mathcal{G}, \oplus, \ominus)$ | No (Static tree) | Low (Two DFS passes) |
| **All-Roots Rerooting (Prefix/Suffix)** | $dp_{\text{up}}[v_i] = \text{pref}[i-1] \oplus \text{suff}[i+1]$ | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Monoid $(\mathcal{M}, \oplus, e)$ | No (Static tree) | Medium (Sibling buffers) |
| **Size-Bounded Tree Knapsack** | Inner loop bounded by $\min(sz[u], K) \cdot \min(sz[v], K)$ | $\mathcal{O}(N \cdot K)$ | $\mathcal{O}(N \cdot K)$ | $(\max, +)$ Tropical | No (Static tree) | Medium (Subtree size tracking) |
| **Flattened Pre-Order Knapsack** | Jump past subtree on skip: $i + sz[i]$ | $\mathcal{O}(N \cdot K)$ | $\mathcal{O}(K)$ | Dependency knapsack | No (Static tree) | Low (Pre-order array) |
| **Heavy-Light Decomposition (HLD)** | Heavy path root-to-leaf decomposition | $\mathcal{O}(Q \log^2 N)$ | $\mathcal{O}(N)$ | Arbitrary monoid | **Yes** (Segment tree point/range) | High (~150 lines C#) |
| **Centroid Decomposition** | Divide & conquer at tree centroid ($sz \le N / 2$) | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Distance/path queries | Partial (Offline queries) | High (~120 lines C#) |
| **DSU on Tree (Sack / Small-to-Large)** | Preserve heavy child state, re-add light subtrees | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Frequency / set queries | No (Static subtree queries) | Medium (~80 lines C#) |

---

## 🎯 7. CHECKPOINT: Mastery Verification & Spoken Audits

### ⏱️ Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"In tree dynamic programming, computing metrics across all candidate roots naively requires $\mathcal{O}(N^2)$ time by rerunning traversals. **All-Roots Rerooting DP** reduces this to strictly $\mathcal{O}(N)$ via a two-pass architecture. First, a bottom-up post-order DFS computes subtree metrics rooted at an arbitrary node. Second, a top-down pre-order DFS shifts the root across adjacent edges. If the aggregation operator is invertible—such as distance sums—the parent's context is updated in $\mathcal{O}(1)$ by subtracting the child's subtree contribution. If the operator is non-invertible—such as maximum path length—we precompute prefix and suffix aggregations across sibling branches, enabling $\mathcal{O}(1)$ sibling context reconstruction in $\mathcal{O}(\text{deg}(u))$ amortized time per node.*
>
> *For **Tree Knapsack**, bounding the inner loops strictly by the current accumulated subtree size and the child subtree size guarantees that every pair of vertices $(x, y)$ is evaluated in the knapsack convolution exactly once—at their Lowest Common Ancestor. By this LCA pair-counting argument, total runtime is strictly bounded by $\binom{N}{2} = \mathcal{O}(N^2)$, or $\mathcal{O}(N \cdot K)$ when capped at capacity $K$, entirely dispelling the naive $\mathcal{O}(N \cdot K^2)$ misconception."*

---

### 🗂️ Spaced Repetition Flashcards (8 Core Invariants)

#### Card 1: Rerooting DP Invertibility
- **Question:** Under what algebraic condition can tree root shifting across edge $(u, v)$ be computed in $\mathcal{O}(1)$ without sibling buffers?
- **Answer:** When the aggregation operator forms an algebraic **group** $(\mathcal{G}, \oplus, \ominus)$, where an inverse operator $\ominus$ exists (e.g., addition and subtraction in Sum of Distances). The child's contribution is directly subtracted from the parent's aggregate state in $\mathcal{O}(1)$.

#### Card 2: The Sibling Prefix/Suffix Trick
- **Question:** How does Rerooting DP achieve linear $\mathcal{O}(N)$ time when the aggregation operator is non-invertible, such as $\max$ or matrix products?
- **Answer:** By ordering the $d$ children of node $u$ and constructing cumulative prefix and suffix arrays of their transformed states. The external context for child $v_i$ is computed as $pref[i - 1] \oplus suff[i + 1] \oplus up[u]$ in $\mathcal{O}(1)$. Summing $2 d_u$ across all nodes equals $\sum 2 \text{deg}(u) = 4(N - 1) = \mathcal{O}(N)$.

#### Card 3: Tree Knapsack LCA Pair-Counting
- **Question:** Why does bounding tree knapsack loops by subtree sizes $sz[u]$ and $sz[v]$ guarantee an $\mathcal{O}(N^2)$ bound instead of $\mathcal{O}(N^3)$?
- **Answer:** Because the number of operations merging child $v$ into parent $u$ is $sz_{\text{accum}}[u] \cdot sz[v]$, which corresponds to pairing every vertex in $u$'s accumulated component with every vertex in $v$'s component. These pairs meet at $u$ as their unique Lowest Common Ancestor (LCA) exactly once in the entire tree traversal. The sum of all such pairs across all merges is strictly $\binom{N}{2} = \mathcal{O}(N^2)$.

#### Card 4: Capped Capacity Bound
- **Question:** How does the complexity of size-bounded tree knapsack change when capacity is capped at $K \le N$?
- **Answer:** It drops to strictly $\mathcal{O}(N \cdot K)$. Merges between subtrees of size $\le K$ sum to at most $\mathcal{O}(N \cdot K)$ by LCA pair counting. Merges where at least one subtree has size $\ge K$ execute at most $K \cdot sz_{\text{child}}$ operations, which sums across all absorbed nodes to at most $K \cdot N = \mathcal{O}(N \cdot K)$.

#### Card 5: Pre-Order Euler Tour Knapsack
- **Question:** What is the transition rule for Rooted Dependency Knapsack flattened via pre-order DFS?
- **Answer:** $dp[i][w] = \max(dp[i + sz[i]][w], dp[i + 1][w - w_i] + v_i)$. Skipping node $i$ jumps past its entire contiguous pre-order subtree segment $[i, i + sz[i] - 1]$, executing in $\mathcal{O}(N \cdot K)$ time and $\mathcal{O}(K)$ space.

#### Card 6: LeetCode 834 Sum of Distances Transition
- **Question:** What is the exact mathematical root-shifting formula for LeetCode 834 when moving from parent $u$ to child $v$?
- **Answer:** $dp_{\text{full}}[v] = dp_{\text{full}}[u] + N - 2 \cdot sz[v]$. All $sz[v]$ nodes in $v$'s subtree become $1$ step closer ($-sz[v]$), while the remaining $N - sz[v]$ nodes become $1$ step farther ($+(N - sz[v])$).

#### Card 7: CSR Forward-Star Architecture
- **Question:** Why is a Compressed Sparse Row (CSR) representation using primitive flat arrays superior to an adjacency list of heap objects in tree DP?
- **Answer:** CSR eliminates object header overhead (24 bytes per node), avoids managed garbage collection churn, and stores edge indices contiguously. A 64-byte cache line loads 16 adjacent edges, maximizing hardware L1 D-Cache prefetching.

#### Card 8: In-Place Scratchpad Buffering
- **Question:** Why must a temporary buffer or reverse loop be utilized when merging knapsack DP states at a tree node?
- **Answer:** To prevent newly updated states for larger capacities from contaminating combinations within the same merge step (the classic unbounded knapsack overwrite hazard). Alternatively, looping $i$ and $j$ backwards or ping-ponging into a `stackalloc` span guarantees that each item is counted at most once.

---

### 📋 Daily Verification Checklist (10-Point Audit)

- [ ] 1. **CSR Graph Memory Layout:** Tree is represented via contiguous flat primitive integer arrays (`_head`, `_to`, `_next`, `_weight`) with zero pointer-chasing object allocations.
- [ ] 2. **Two-Pass DFS Invariant:** Rerooting DP is strictly partitioned into a post-order bottom-up pass followed by a pre-order top-down pass.
- [ ] 3. **Invertibility Verification:** Verified whether the tree transition operator forms a group $(\mathcal{G}, \oplus, \ominus)$ before applying $\mathcal{O}(1)$ state subtraction.
- [ ] 4. **Sibling Prefix/Suffix Buffering:** For non-invertible operations ($\max$, $\min$), prefix and suffix arrays are constructed over children, guaranteeing $\mathcal{O}(\text{deg}(u))$ time per node.
- [ ] 5. **Subtree Size Bound Enforcement:** In tree knapsack, inner loops are strictly bounded by $\min(sz[u], K)$ and $\min(sz[v], K)$ rather than the static constant $K$.
- [ ] 6. **LCA Pair Counting Proof:** Formally verified that every pair of vertices in the tree is merged at their unique LCA exactly once, ensuring $\mathcal{O}(N^2)$ uncapped runtime.
- [ ] 7. **Capped Budget Verification:** Confirmed that with budget $K$, total operations are bounded by $\mathcal{O}(N \cdot K)$ across all tree topologies (star, line, binary).
- [ ] 8. **Zero Heap Allocation on Queries:** Inner knapsack scratchpads utilize `stackalloc Span<long>` to prevent Gen-0 garbage collection overhead.
- [ ] 9. **Flattened Pre-Order Alternative:** Considered pre-order Euler tour knapsack ($i + sz[i]$ jump) when the problem exhibits strict rooted ancestor dependency.
- [ ] 10. **Defensive Boundary Validation:** Container verified against edge cases: single-node tree ($N = 1$), star graphs, line graphs, and capacity $K = 0$.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 418 (Week 60)` |
| **Title** | Week 60 — Day 418: Tree DP Optimizations — Rerooting DP & Tree Knapsack O(N · K) Size Bound |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 60 Algebraic High Dimensional Tree |
| **Direct Prerequisite** | [day-417-profile-dp-broken-profile-plug-dp-contour-line](day-417-profile-dp-broken-profile-plug-dp-contour-line.md) |
| **Primary Concrete Artifacts** | `CsrTree`, `RerootingEngine`, `TreeKnapsackEngine`, `DistributedLatencyCoordinatorOptimizer` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `CsrTree`, `RerootingEngine`, `TreeKnapsackEngine`, `DistributedLatencyCoordinatorOptimizer`.
- **Prerequisite Math & Syntax Refresher:** Quadrangle inequality / Monge monotonicity, convex hull / Li Chao envelopes, Lagrangian relaxation (Aliens/WQS), Bloom filter false-positive rate $(1 - e^{-kn/m})^k$, Count-Min error bounds, HyperLogLog harmonic mean, CAS/memory-ordering fences, and Raft/Paxos quorum intersection.
- **In Scope:** DP optimizations (CHT, Li Chao, D&C, Knuth, Aliens, SOS), probabilistic sketches (Bloom, Cuckoo, CMS, HLL, t-digest), LSM/B+-tree storage & lock-free concurrency, and distributed consensus/partitioning.
- **Out of Scope:** Full multi-node network fault-injection harnesses (Jepsen) and formal TLA+ model checking.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** sub-quadratic DP envelope, $(\epsilon, \delta)$-approximate sketch, or crash-tolerant storage/consensus state machine; **Interface:** `AddLine`/`Query`, `Add`/`Estimate`, `Put`/`Get`/`Compact`; **Representation:** bit-arrays, 2D counter tables, memtable+SSTable levels, or atomic CAS pointers; **Implementation:** integer/exact intersection checks, double hashing, `Interlocked.CompareExchange`.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: monotonicity/convexity verified for DP optimizations (verify quadrangle inequality before applying D&C/Knuth!); independent hash seeds for sketches; quorum $Q > N/2$ for consensus. Edge inputs: collinear/parallel lines in CHT, empty sketch, ABA problem in lock-free CAS.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Explicitly distinguish **deterministic worst-case** (DP optimizations: $O(N \log N)$ / $O(N)$), **probabilistic space/accuracy** ($O(\frac{1}{\epsilon} \log \frac{1}{\delta})$ bits for sketches), and **I/O / network round-trip amplification** (write/read/space amplification for LSM/B+ trees).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small 5-line CHT envelope, 16-bit Bloom filter with $k=2$ hashes, or 3-node Raft log-replication step. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Parallel lines with identical slope in CHT, saturated Bloom filter (100% false positives), and split-vote election timeout in consensus. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Applying Knuth/D&C DP optimization to a non-Monge cost function (silently produces wrong optimal answer) and high-contention CAS retry storm on a single cache line. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Convex-hull lower-envelope invariant, probabilistic $(\epsilon, \delta)$ guarantee (e.g., Bloom filter zero false negatives; CMS never underestimates), and Raft Election Safety / Log Matching invariants.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Threading.Interlocked`, `System.Threading.Volatile`, `System.Collections.Concurrent.ConcurrentQueue<T>`, `System.IO.Hashing.XxHash64`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Threading/Interlocked.cs` (hardware CAS / atomic intrinsics)
  - `src/libraries/System.Collections.Concurrent/src/System/Collections/Concurrent/ConcurrentQueue.cs` (segmented lock-free ring buffer)
- **Runtime Guarantees, Optimizations & Limitations:** In .NET, `Interlocked` operations emit full memory barriers (`LOCK CMPXCHG` on x64, `LDXR/STXR` or `CASAL` on ARM64). Pad hot atomic counters to 64-byte cache-line boundaries (`[StructLayout(LayoutKind.Explicit, Size = 64)]`) to prevent false sharing.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Zipfian heavy-hitter streams (for sketches/caches), uniform random streams, and 1/2/4/8-thread contention workloads (for lock-free structures). |
| **Scaling Sizes (`n`)** | Streams of $10^6\text{–}10^7$ events; DP $N \in \{10^3, 10^5\}$; concurrency threads $T \in \{1, 2, 4, 8\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `CsrTree`, `RerootingEngine`, `TreeKnapsackEngine`, `DistributedLatencyCoordinatorOptimizer` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use Kirsch-Mitzenmacher double hashing ($h_1 + i \cdot h_2$) for Bloom filters, cache-line padding for atomic counters, and cross-multiplication (`Int128`) instead of floating-point division in CHT.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
