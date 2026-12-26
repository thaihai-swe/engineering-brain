---
title: "Week 56 — Day 389: Centroid Decomposition & Tree Path Divide-and-Conquer"
---

# Week 56 — Day 389: Centroid Decomposition & Tree Path Divide-and-Conquer

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The 5W1H Executive Architecture Blueprint

```
                      CENTROID DECOMPOSITION & TREE DIVIDE-AND-CONQUER
  
    Original Arbitrary Tree T (N Vertices)
            (1) Compute Subtree Sizes sz[u] via Depth-First Search
            (2) Locate Centroid C: sz[v] <= floor(N / 2) for all branches
                                         │
                    ┌────────────────────┴────────────────────┐
                    ▼                                         ▼
            Centroid Vertex C                      Component Forest {T_1, T_2, ...}
         (Marked as Decomposed:                 Each Disconnected Subtree Satisfies:
          _removed[C] = true)                          |V(T_i)| <= floor(N / 2)
                    │                                         │
                    │               Recurse Decompose(T_i)    │
                    ├─────────────────────────────────────────┘
                    ▼
     CENTROID DECOMPOSITION TREE (C-Tree):
     • Depth strictly bounded: Height <= floor(log2 N) + 1
     • Parent-Child Link: C is parent of centroids C_1, C_2, ... of components {T_i}
     • Invariant: Any simple path u <~~~> v in T passes through LCA_centroid(u, v)
  
                        [ C_root ] (Level 0)
                       ┌────┴────┐
                       ▼         ▼
                    [ C_1 ]   [ C_2 ] (Level 1: size <= N/2)
                   ┌───┴───┐     │
                   ▼       ▼     ▼
                 [C_11]  [C_12] [C_21] (Level 2: size <= N/4)
  
      =========================================================================
                           THE PATH DIVIDE-AND-CONQUER PROTOCOL
      =========================================================================
      Paths passing through Centroid C:
      (Type 1) Paths starting at C and terminating at u in T_i: dist(C, u)
      (Type 2) Paths crossing C between u in T_i and v in T_j (i != j): dist(u, C) + dist(C, v)
      
      Aggregation Pattern:
      Process subtrees T_1, T_2, ... sequentially:
        1. Query: For each u in T_i, query partial counts matching target constraint (K - dist(C, u)).
        2. Insert: Accumulate distances from T_i into global frequency buffer.
        3. Rollback: Reset only modified buffer cells in O(|T_i|) to prevent O(N) wipes.
```

#### WHO: The Stakeholder Perspectives
*   **The Candidate:** Designs, proves, and articulates an optimal tree path divide-and-conquer architecture. Demonstrates rigorous understanding of tree separator theorems, Camille Jordan's centroid existence theorem, height-bounded centroid tree structures, and cache-sympathetic zero-allocation recursion patterns.
*   **The Big Tech Interviewer (Staff / Principal Level Bar):** Evaluates whether the candidate understands *why* naive path enumeration explodes to $\mathcal{O}(N^2)$ across degenerate path graphs, how centroid decomposition strictly partitions tree diameter and path lengths into subproblems halving in size ($\le \lfloor N / 2 \rfloor$), how to avoid quadratic subtree aggregation bugs via sequential subtree processing or intra-component subtraction, and whether the candidate eliminates managed memory churn through flat contiguous arrays.
*   **The CLR Runtime & Hardware:** Demands absolute mechanical sympathy. Rejects pointer-heavy object graphs (`class TreeNode { List<TreeNode> Children; }`) which inflict 24-byte object headers, 8-byte reference pointers, GC generation tracing overhead, and severe L1/L2 data cache thrashing. Mandates a flat Compressed Sparse Row (CSR) or Forward-Star adjacency array representation (`_head`, `_next`, `_to`, `_weight`) with cache line packing (16 contiguous 4-byte integers per 64-byte line) and zero heap allocation recursion.

#### WHAT: Structural Foundations & Core Invariants
*   **Tree Centroid:** Given an unrooted tree $T = (V, E)$ with $|V| = N$, a vertex $C \in V$ is defined as a centroid if and only if removing $C$ partitions $T$ into a forest of connected components where every component has size at most $\lfloor N / 2 \rfloor$.
*   **Jordan's Centroid Theorem (1869):** Every tree has at least one centroid, and at most two centroids. If a tree has two centroids, they are strictly adjacent, and the edge connecting them partitions the tree into two equal components of size $N / 2$ (which necessitates that $N$ is even).
*   **Centroid Tree (C-Tree):** A rooted hierarchy formed by choosing the centroid $C$ of $T$ as the root, removing $C$, and recursively setting the centroids of each disconnected sub-component as the direct children of $C$.
*   **Centroid Tree Depth Invariant:** Because component sizes strictly halve at each recursive decomposition step ($|V(T_i)| \le \lfloor N / 2 \rfloor$), the maximum height of the Centroid Tree is strictly bounded by:
    $$\text{Height}(C\text{-Tree}) \le \lfloor \log_2 N \rfloor + 1$$
    For $N = 10^5$, $\text{Height} \le 17$. For $N = 2 \cdot 10^5$, $\text{Height} \le 18$. For $N = 10^6$, $\text{Height} \le 20$.
*   **The Centroid Path Property:** For any two vertices $u, v \in V$, the unique simple path between $u$ and $v$ in the original tree $T$ passes through their Lowest Common Ancestor in the Centroid Tree:
    $$C = \text{LCA}_{C\text{-Tree}}(u, v)$$
    Consequently, tree distance decomposes additively:
    $$\text{dist}_T(u, v) = \text{dist}_T(u, C) + \text{dist}_T(C, v)$$
*   **The Subtree Isolation Invariant:** At any recursive divide-and-conquer step at centroid $C$, two vertices $u$ and $v$ residing in the same connected sub-component $T_i$ are **never** combined through $C$; their path does not cross $C$, and their mutual path relationship is deferred entirely to deeper recursive subproblems inside $T_i$.

#### WHEN: Workload Fitment & Anti-Patterns
*   **Optimal Workloads:**
    1.  **Static Tree Path Counting / Optimization:** Counting the number of simple paths satisfying a distance or edge constraint (e.g., length $= K$, length $\le K$, path weight $\le W$, path $\gcd = 1$) in $\mathcal{O}(N \log N)$ total time.
    2.  **Dynamic Vertex Color / Mark Distance Queries:** Trees where vertices dynamically toggle states (e.g., painted white/black, servers going online/offline) and queries demand the distance to the nearest marked node in $\mathcal{O}(\log^2 N)$ or $\mathcal{O}(\log N)$ time.
    3.  **Global Tree Diameter & Weighted Radius Optimization:** Finding maximum path values or optimal facility placement without maintaining full quadratic pair matrices.
*   **Anti-Patterns & Inferior Alternatives:**
    1.  **Dynamic Path Modifications (Range Updates on Paths):** If edges or vertices along paths receive arbitrary additions and range aggregations, **Heavy-Light Decomposition (HLD)** with Segment Trees is vastly superior ($\mathcal{O}(\log^2 N)$ updates and queries). Centroid Tree edges do not reflect edge adjacency in $T$, making path segment updates unviable.
    2.  **Dynamic Topology (Link/Cut Trees):** Centroid decomposition assumes a static underlying graph topology. If edges are dynamically inserted or deleted (tree cuts/links), rebuilding the centroid tree takes $\mathcal{O}(N \log N)$; **Link-Cut Trees** (splay-based) must be used instead ($\mathcal{O}(\log N)$ amortized).
    3.  **Subtree Aggregate Queries:** For pure subtree value queries (e.g., subtree distinct color counts, subtree sums), Euler Tour Flattening with Segment Trees or **DSU on Tree (Sack / Small-to-Large)** runs in $\mathcal{O}(N \log N)$ with simpler $\mathcal{O}(1)$ interval lookups.

#### WHERE: Memory Topography & Cache Layout
*   **Forward-Star Packed Graph Layout:** Edges are represented in four parallel 32-bit integer arrays (`_head`, `_next`, `_to`, `_weight`). This avoids all heap allocation during tree traversal, maximizes CPU cache prefetching across contiguous memory blocks, and avoids reference dereferences.
*   **State Tracking Arrays:** Subtree sizes (`_sz`), decomposition status (`_removed`), centroid parents (`_centroidParent`), and centroid depths (`_centroidLevel`) are stored in flat 1D arrays of size $N + 1$.
*   **Ancestor Distance Matrix:** A compact flattened array `_distToCentroid[MaxDepth * (N + 1)]` stores the precalculated tree distance from vertex $u$ to each of its $\le 18$ centroid ancestors, enabling $\mathcal{O}(1)$ distance queries without LCA or binary lifting overhead.

#### WHY: Overcoming the Quadratic Barrier
In an arbitrary tree of $N$ vertices, the number of simple paths is $\binom{N}{2} = \frac{N(N-1)}{2} = \Theta(N^2)$.
Naive tree traversals (such as running BFS or DFS from every vertex) consume $\Theta(N^2)$ time and cause quadratic latency explosions for $N \ge 10^5$.
Centroid Decomposition exploits topological balance:
By recursively splitting the tree at balanced separator vertices (centroids), every simple path between any pair of vertices $(u, v)$ is uniquely assigned to the highest centroid $C$ that separates $u$ and $v$. Because the tree depth is strictly $\mathcal{O}(\log N)$, each vertex participates in at most $\mathcal{O}(\log N)$ subproblems.
Hence, the global aggregate work across all $N$ vertices is:
$$\sum_{\text{level } l = 0}^{\lfloor \log_2 N \rfloor} \sum_{C \in \text{Centroids}(l)} \mathcal{O}(|V(C)|) = \sum_{l=0}^{\lfloor \log_2 N \rfloor} \mathcal{O}(N) = \mathcal{O}(N \log N)$$
This reduces path enumeration and optimization problems from several hours to milliseconds.

#### HOW: Lifecycle & Operational Protocol
1.  **Graph Ingestion:** Ingest $N - 1$ undirected edges into the forward-star adjacency arrays.
2.  **Size Computation DFS:** For an active component rooted at $u$, compute subtree sizes `_sz[v]` ignoring vertices already marked as `_removed[v] == true`.
3.  **Centroid Descent:** Start at root $u$ with total component size $M$. Greedily step to any adjacent non-removed child $v$ where `_sz[v] > M / 2`. The node with no such child is the centroid $C$.
4.  **Separator Isolation:** Set `_removed[C] = true`. Vertex $C$ acts as a cut vertex isolating its adjacent subtrees.
5.  **Ancestor Distance Recording:** Run a DFS from $C$ throughout the active component to record `dist(C, v)` into the ancestor distance matrix at level `_centroidLevel[C]`.
6.  **Path Aggregation / Divide-and-Conquer:** Compute paths passing through $C$ by processing adjacent branches sequentially and updating frequency buffers with rollback tracking.
7.  **Recursive Linking:** For each non-removed neighbor $v$ of $C$, recursively call `Decompose(v)` and record $C$ as the centroid parent of the resulting child centroid.

---

### 1.2 The Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity (Worst Case) | Space Complexity (Auxiliary) | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`BuildGraph(edges)`** | Flat forward-star arrays represent all $2(N-1)$ directed edges. `_head[u]` points to edge list head; `_next[e]` links successive incident edges. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ contiguous arrays | Sequential writes to pre-allocated buffers; zero Gen0 GC pressure; excellent write-combining cache bandwidth. |
| **`ComputeSubtreeSizes(u, p)`** | For all active vertices $v$ in component, `_sz[v] = 1 + ∑ _sz[child]`. Vertices with `_removed[child] == true` are bypassed. | $\mathcal{O}(M)$ where $M$ is active component size | $\mathcal{O}(M)$ recursion depth stack | Linear array reads from `_sz` and `_head`; fits entirely within L1 data cache for typical subproblems ($M < 32\text{k}$). |
| **`LocateCentroid(u, p, M)`** | Identifies node $C$ where $\max_{v \in N(C), v \text{ active}} sz[v] \le \lfloor M / 2 \rfloor$. At most one branch can have $sz > M / 2$. | $\mathcal{O}(M)$ worst case | $\mathcal{O}(1)$ beyond call stack | Greedy downward pointer traversal; strictly monotonic descent terminating in $\le \text{depth}$ iterations. |
| **`Decompose(u, parent, level)`** | Marks `_removed[C] = true`, attaches $C$ to `parent` in C-Tree at `level`, computes ancestor distances, and recurses on all cut components. | $\mathcal{O}(M \log M)$ cumulative | $\mathcal{O}(\log N)$ call frame stack | Tail-call/branch prediction friendly; stack usage strictly bounded by $\lfloor \log_2 N \rfloor + 1$ frames. |
| **`CountPathsOfLength(k)`** | For each centroid $C$, counts pairs $(u, v)$ such that $\text{dist}_T(u, v) = k$ with $C = \text{LCA}_{C\text{-Tree}}(u, v)$. No intra-component duplicate paths counted. | $\mathcal{O}(N \log N)$ total | $\mathcal{O}(N)$ frequency buffer + rollback stack | Sequential access over distance arrays; rollback avoids dirty cache line flushes and eliminates array clearing overhead. |
| **`UpdateMark(v, isMarked)`** | Ascends all $\le \lfloor \log_2 N \rfloor + 1$ centroid ancestors of $v$, inserting or invalidating $v$'s distance entry in each ancestor's local heap. | $\mathcal{O}(\log^2 N)$ worst case | $\mathcal{O}(\log N)$ per marked vertex | Traversal follows `_centroidParent` indices; cached ancestor distances avoid expensive tree LCA calculations. |
| **`QueryNearestMarked(u)`** | Evaluates $\min_{A \in \text{Anc}(u)} (\text{dist}_T(u, A) + \min_{m \in \text{Marked}(A)} \text{dist}_T(A, m))$. Returns global minimum distance to marked node. | $\mathcal{O}(\log^2 N)$ worst (or $\mathcal{O}(\log N)$) | $\mathcal{O}(1)$ | Hot-path iteration over at most 18 ancestors; reads contiguous precomputed distance table; zero heap allocations. |

---

### 1.3 Structural Foundations & Mathematical Proofs

#### Camille Jordan's 1869 Centroid Existence Theorem
In 1869, the French mathematician Camille Jordan proved a fundamental structural theorem concerning trees:

> [!IMPORTANT]
> **Theorem (Jordan, 1869):** Every tree $T = (V, E)$ with $|V| = N$ possesses at least one centroid vertex $C$ such that every connected component of $T \setminus \{C\}$ contains at most $\lfloor N / 2 \rfloor$ vertices. Furthermore, a tree contains either:
> 1.  Exactly **one** centroid, or
> 2.  Exactly **two** centroids, in which case the two centroids are directly adjacent in $T$, $N$ is even, and the edge connecting them splits $T$ into two equal components of size $N / 2$.

```
                 CASE 1: UNIQUE CENTROID (N = 7)
                 
                                (1) [sz = 7]
                                 │
                                (2) [CENTROID C]  <-- Removing (2) leaves:
                               ┌─┴─┐                  Comp 1: {(1)} [size 1 <= 3]
                              (3) (4)                 Comp 2: {(3), (5)} [size 2 <= 3]
                               │   │                  Comp 3: {(4), (6), (7)} [size 3 <= 3]
                              (5) (6)
                                   │                  Every component size <= floor(7 / 2) = 3!
                                  (7)

                 CASE 2: BICENTROIDAL TREE (N = 6, EVEN)
                 
                           Component A                 Component B
                           (Size = 3)                  (Size = 3)
                           (1) ─── (2) ══════════════ (3) ─── (4)
                                    │   [HEAVY EDGE]   │
                                   (5)                (6)
                                    ▲                  ▲
                                Centroid 1         Centroid 2
                                
                  Removing (2): leaves {1, 5} (size 2) and {3, 4, 6} (size 3 <= 3).
                  Removing (3): leaves {4, 6} (size 2) and {1, 2, 5} (size 3 <= 3).
                  Both (2) and (3) are centroids, and they are adjacent!
```

#### Rigorous Mathematical Proof of Jordan's Theorem

##### Part 1: Existence via Potential Function Minimization
Let $T = (V, E)$ be an unrooted tree with $|V| = N$.
For any vertex $u \in V$, let $N(u)$ denote the set of neighbors of $u$. Removing $u$ splits $T$ into $|N(u)|$ connected components.
For each neighbor $v \in N(u)$, let $T_{u \to v}$ denote the connected component containing $v$ when $u$ is removed.
Define the **maximum component potential function** $\Phi: V \to \mathbb{Z}^+$ as:
$$\Phi(u) = \max_{v \in N(u)} |V(T_{u \to v})|$$
Notice that:
$$\sum_{v \in N(u)} |V(T_{u \to v})| = N - 1$$
We wish to prove that there exists a vertex $C \in V$ such that $\Phi(C) \le \lfloor N / 2 \rfloor$.

Consider an arbitrary starting vertex $r \in V$.
If $\Phi(r) \le \lfloor N / 2 \rfloor$, then $r$ is a centroid, and existence is proved.
Suppose $\Phi(r) > \lfloor N / 2 \rfloor$.
Then there exists a neighbor $w \in N(r)$ such that:
$$|V(T_{r \to w})| > \lfloor N / 2 \rfloor$$
Because the sum of component sizes is $N - 1$, and $|V(T_{r \to w})| > \lfloor N / 2 \rfloor \ge \frac{N-1}{2}$, there can be **at most one** such neighbor $w$.
Now consider moving from $r$ to $w$:
When $w$ is removed, the component containing $r$ is $T_{w \to r} = (V \setminus V(T_{r \to w}))$.
Its size is strictly:
$$|V(T_{w \to r})| = N - |V(T_{r \to w})| < N - \frac{N}{2} = \frac{N}{2} \le \left\lfloor \frac{N}{2} \right\rfloor$$
What about the other neighbors $z \in N(w) \setminus \{r\}$?
All such components $T_{w \to z}$ are strict subgraphs of $T_{r \to w}$. Specifically:
$$\sum_{z \in N(w) \setminus \{r\}} |V(T_{w \to z})| = |V(T_{r \to w})| - 1$$
Therefore, for every $z \in N(w) \setminus \{r\}$:
$$|V(T_{w \to z})| < |V(T_{r \to w})|$$
Now inspect the potential function value $\Phi(w)$:
$$\Phi(w) = \max \left( |V(T_{w \to r})|, \max_{z \in N(w) \setminus \{r\}} |V(T_{w \to z})| \right)$$
Since $|V(T_{w \to r})| \le \lfloor N / 2 \rfloor < |V(T_{r \to w})|$ and every $|V(T_{w \to z})| \le |V(T_{r \to w})| - 1$, the maximum component size along the direction pointing back to $r$ has dropped below $\lfloor N / 2 \rfloor$, and all forward branches have strictly fewer vertices than $|V(T_{r \to w})|$.

If $\Phi(w) \le \lfloor N / 2 \rfloor$, then $w$ is our centroid.
If $\Phi(w) > \lfloor N / 2 \rfloor$, the unique heavy neighbor must lie strictly within $N(w) \setminus \{r\}$.
We can repeat this stepping procedure. In each step, the size of the heavy component strictly decreases:
$$|V(T_{v_0 \to v_1})| > |V(T_{v_1 \to v_2})| > |V(T_{v_2 \to v_3})| > \dots \ge 1$$
Because $V$ is finite and the heavy component size decreases by at least 1 at each step, this descent cannot cycle (as trees are acyclic) and cannot continue indefinitely.
It must terminate at a vertex $C$ where no neighbor $v \in N(C)$ has $|V(T_{C \to v})| > \lfloor N / 2 \rfloor$.
At this vertex:
$$\Phi(C) = \max_{v \in N(C)} |V(T_{C \to v})| \le \lfloor N / 2 \rfloor$$
Thus, at least one centroid $C$ unconditionally exists. $\blacksquare$

##### Part 2: Multiplicity and Adjacency Bound
Suppose a tree has two distinct centroids $C_1 \neq C_2$.
By definition of a centroid:
1.  Removing $C_1$ leaves no component larger than $\lfloor N / 2 \rfloor$.
2.  Removing $C_2$ leaves no component larger than $\lfloor N / 2 \rfloor$.

Consider the unique simple path between $C_1$ and $C_2$ in $T$.
Let the path be $C_1 = u_0 - u_1 - \dots - u_k = C_2$ where $k \ge 1$.
When $C_1$ is removed, $C_2$ lies in the component $T_{C_1 \to u_1}$.
Because $C_1$ is a centroid:
$$|V(T_{C_1 \to u_1})| \le \lfloor N / 2 \rfloor \le \frac{N}{2}$$
When $C_2$ is removed, $C_1$ lies in the component $T_{C_2 \to u_{k-1}}$.
Because $C_2$ is a centroid:
$$|V(T_{C_2 \to u_{k-1}})| \le \lfloor N / 2 \rfloor \le \frac{N}{2}$$
Notice that $V(T_{C_1 \to u_1})$ and $V(T_{C_2 \to u_{k-1}})$ are disjoint sets of vertices except if they partition the entire tree!
Specifically:
$$V(T_{C_2 \to u_{k-1}}) \subseteq V \setminus V(T_{C_1 \to u_1})$$
which implies:
$$|V(T_{C_2 \to u_{k-1}})| \le N - |V(T_{C_1 \to u_1})|$$
Rearranging:
$$|V(T_{C_1 \to u_1})| + |V(T_{C_2 \to u_{k-1}})| \le N$$
However, if $k > 1$ (the distance between $C_1$ and $C_2$ is 2 or more), there exists an intermediate vertex $u_1$.
Then $u_1 \notin V(T_{C_2 \to u_{k-1}})$ and $u_1 \notin V \setminus V(T_{C_1 \to u_1})$.
The sum of disjoint sets would satisfy:
$$|V(T_{C_1 \to u_1})| + |V(T_{C_2 \to u_{k-1}})| \le N - |\{u_1, \dots, u_{k-1}\}| \le N - 1$$
For both $|V(T_{C_1 \to u_1})| \le N/2$ and $|V(T_{C_2 \to u_{k-1}})| \le N/2$ to hold while neither exceeds $N/2$, their union can only equal $N$ if:
$$k = 1 \quad \text{and} \quad |V(T_{C_1 \to C_2})| = |V(T_{C_2 \to C_1})| = \frac{N}{2}$$
This proves that:
1.  $k = 1$, meaning $C_1$ and $C_2$ must be directly connected by an edge $(C_1, C_2)$.
2.  $N$ must be an even integer, and removing edge $(C_1, C_2)$ divides $T$ into two equal components of size exactly $N / 2$.
3.  No third centroid can exist, as a third centroid would have to be adjacent to both $C_1$ and $C_2$, forming a triangle $K_3$, which violates the acyclic property of trees. $\blacksquare$

---

#### Linear $\mathcal{O}(M)$ Centroid Discovery Algorithm
The proof above directly yields an optimal, linear-time algorithm to discover the centroid of any active connected component of size $M$:

```
                      GREEDY CENTROID SEARCH TRAVERSAL
  
                      (Root r, total = M)
                               │
                               ▼
                        sz[child_1] <= M/2? ──YES──► Safe branch
                               │
                              NO (sz[v] > M/2)
                               │
                               ▼
                        Descend to v:
                        Parent component size = M - sz[v] < M/2
                               │
                               ▼
                        sz[v_child] <= M/2 for all children?
                              ┌┴┐
                             YES NO
                              │  └─► Recurse downward (at most 1 branch > M/2)
                              ▼
                         FOUND CENTROID C!
```

##### Algorithmic Protocol:
1.  **Step 1 (Subtree Size DFS):** Root the active component at an arbitrary active vertex $r$. Compute `_sz[u]` for every active vertex via standard post-order traversal:
    $$\text{\_sz}[u] = 1 + \sum_{v \in N(u), v \neq p, \neg \text{\_removed}[v]} \text{\_sz}[v]$$
    Let $M = \text{\_sz}[r]$ be the total number of vertices in this active component.
2.  **Step 2 (Greedy Descent):** Initialize current vertex $u = r$, parent $p = 0$.
    Iterate over each active neighbor $v \in N(u) \setminus \{p\}$:
    *   If $\text{\_sz}[v] > \lfloor M / 2 \rfloor$:
        Set $p = u, u = v$, and repeat Step 2 from $v$.
    *   If no neighbor $v$ satisfies $\text{\_sz}[v] > \lfloor M / 2 \rfloor$, then **$u$ is guaranteed to be a centroid**. Return $u$.

##### Proof of Correctness:
*   Because $\sum_{v \in \text{children}(u)} \text{\_sz}[v] = \text{\_sz}[u] - 1 < M$, at most **one** child can satisfy $\text{\_sz}[v] > M / 2$. Thus, the descent path is deterministic and never branches.
*   When descending from parent $p$ to child $u$, the component containing $p$ upon removing $u$ has size:
    $$M_{\text{parent}} = M - \text{\_sz}[u]$$
    Because we stepped into $u$ only because $\text{\_sz}[u] > M / 2$, it follows immediately that:
    $$M_{\text{parent}} = M - \text{\_sz}[u] < M - \frac{M}{2} = \frac{M}{2} \le \left\lfloor \frac{M}{2} \right\rfloor$$
    Therefore, the parent component always satisfies the centroid size constraint!
*   When the loop terminates, no child branch has size $> \lfloor M / 2 \rfloor$, and the parent branch has size $\le \lfloor M / 2 \rfloor$. Thus, all components formed by removing $u$ have size $\le \lfloor M / 2 \rfloor$. Node $u$ is a valid centroid.
*   **Time Complexity:** Exactly two DFS sweeps over the component of size $M$: $\mathcal{O}(M) + \mathcal{O}(M) = \mathcal{O}(M)$.

---

#### Centroid Tree Construction & Height Bound
When the centroid $C$ of an active component of size $M$ is removed, the remaining tree decomposes into $k$ disconnected subtrees $T_1, T_2, \dots, T_k$.
By definition of the centroid:
$$|V(T_i)| \le \left\lfloor \frac{M}{2} \right\rfloor \quad \forall i \in \{1, \dots, k\}$$

We construct the **Centroid Tree** recursively:
1.  Identify centroid $C$ of $T$. Mark $C$ as removed (`_removed[C] = true`).
2.  For each active neighbor $v$ of $C$, the component containing $v$ is a tree $T_i$ with $|V(T_i)| \le \lfloor N / 2 \rfloor$.
3.  Recursively find the centroid $C_i$ of $T_i$, assign $C$ as the parent of $C_i$ in the Centroid Tree, and set $\text{level}[C_i] = \text{level}[C] + 1$.

```
               TREE SIZE CONTRACTION ACROSS CENTROID TREE LEVELS
  
   Level 0:  Root Centroid C_0  ─────── Component Size <= N
                                          │
             ┌────────────────────────────┼────────────────────────────┐
             ▼                            ▼                            ▼
   Level 1:  C_1 (Size <= N/2)            C_2 (Size <= N/2)            C_3 (Size <= N/2)
             │                            │                            │
       ┌─────┴─────┐                ┌─────┴─────┐                ┌─────┴─────┐
       ▼           ▼                ▼           ▼                ▼           ▼
   Level 2:  C_11        C_12       C_21        C_22             C_31        C_32
   (Size <= N/4)                                                 (Size <= N/4)
       │                                                               │
      ...                                                             ...
       │                                                               │
   Level H:  Leaves (Size = 1)
```

##### Theorem: Strict Height Bound
Let $H(N)$ denote the maximum height (maximum number of edges on a path from root to leaf) of the Centroid Tree for any tree of $N$ vertices.
$$H(N) \le \lfloor \log_2 N \rfloor$$
The maximum depth (number of vertices from root to leaf) is strictly:
$$\text{MaxDepth}(N) \le \lfloor \log_2 N \rfloor + 1$$

> [!IMPORTANT]
> **Proof by Strong Mathematical Induction:**
> *   **Base Case ($N = 1$):** A single-vertex tree has height $H(1) = 0$.
>     $\lfloor \log_2 1 \rfloor = 0$. The base case holds with equality.
> *   **Inductive Hypothesis:** Assume that for all integers $1 \le k < N$, the maximum height of a Centroid Tree on $k$ vertices satisfies $H(k) \le \lfloor \log_2 k \rfloor$.
> *   **Inductive Step:** Consider a tree of size $N \ge 2$.
>     The root centroid $C$ partitions the tree into components $T_1, \dots, T_k$, where each $|V(T_i)| \le \lfloor N / 2 \rfloor$.
>     The height of the Centroid Tree is:
>     $$H(N) = 1 + \max_{1 \le i \le k} H(|V(T_i)|)$$
>     By the inductive hypothesis:
>     $$H(|V(T_i)|) \le \left\lfloor \log_2 |V(T_i)| \right\rfloor \le \left\lfloor \log_2 \left\lfloor \frac{N}{2} \right\rfloor \right\rfloor \le \left\lfloor \log_2 \left( \frac{N}{2} \right) \right\rfloor = \lfloor \log_2 N - 1 \rfloor = \lfloor \log_2 N \rfloor - 1$$
>     Substituting this into the height formula:
>     $$H(N) \le 1 + (\lfloor \log_2 N \rfloor - 1) = \lfloor \log_2 N \rfloor$$
>     This completes the induction. $\blacksquare$

##### Centroid Tree Height Across Scales
| Tree Vertices ($N$) | $\lfloor \log_2 N \rfloor$ | Max Centroid Tree Height | Max Ancestor Path Length |
| :--- | :--- | :--- | :--- |
| **$10$** | 3 | 3 | 4 vertices |
| **$100$** | 6 | 6 | 7 vertices |
| **$1,000$** | 9 | 9 | 10 vertices |
| **$10,000$** | 13 | 13 | 14 vertices |
| **$100,000$** | 16 | 16 | 17 vertices |
| **$200,000$** | 17 | 17 | 18 vertices |
| **$1,000,000$** | 19 | 19 | 20 vertices |

---

#### The Centroid Path Property
The central reason Centroid Decomposition solves tree path problems is the **Centroid Path Invariant**:

> [!IMPORTANT]
> **Theorem (The Centroid Path Property):**
> Let $T = (V, E)$ be an arbitrary unrooted tree, and let $\mathcal{T}_C$ denote its Centroid Tree.
> For every pair of distinct vertices $u, v \in V$, the unique simple path between $u$ and $v$ in $T$ passes through their Lowest Common Ancestor in the Centroid Tree:
> $$C = \text{LCA}_{\mathcal{T}_C}(u, v)$$
> Moreover, in the recursive divide-and-conquer execution, the path between $u$ and $v$ is considered and processed **if and only if** the subproblem at centroid $C$ is executed.

```
       ORIGINAL TREE T                        CENTROID TREE T_C
                                                    [ C ]  <-- LCA_C(u, v)
        u <~~~~~~~~~> C <~~~~~~~~~> v              ┌──┴──┐
        └──────┬──────┘ └──────┬──────┘            ▼     ▼
          Path in T_1     Path in T_2            [...]  [...]
                                                   │      │
        The simple path between u and v            ▼      ▼
        is split into two independent             [u]    [v]
        radial paths emanating from C!
```

##### Topological Proof:
1.  Consider the recursion tree of the centroid decomposition. At the root of the Centroid Tree (the global centroid $C_{\text{root}}$), the tree $T$ is whole.
2.  If $u = C_{\text{root}}$ or $v = C_{\text{root}}$, then the path between $u$ and $v$ obviously contains $C_{\text{root}}$, and $C_{\text{root}} = \text{LCA}_{\mathcal{T}_C}(u, v)$.
3.  If neither $u$ nor $v$ is $C_{\text{root}}$:
    *   **Case A (Different Components):** If $u$ and $v$ end up in different disconnected components $T_i$ and $T_j$ ($i \neq j$) upon removing $C_{\text{root}}$, then because $T$ is a tree and $C_{\text{root}}$ was the unique cut vertex separating $T_i$ and $T_j$, **every** path in $T$ between a vertex in $T_i$ and a vertex in $T_j$ must cross $C_{\text{root}}$.
        Furthermore, in the Centroid Tree, $u$ is in the subtree of $C_i$ and $v$ is in the subtree of $C_j$. Because $C_i$ and $C_j$ are distinct children of $C_{\text{root}}$, their lowest common ancestor in $\mathcal{T}_C$ is precisely $C_{\text{root}}$.
    *   **Case B (Same Component):** If $u$ and $v$ both lie within the same component $T_i$, then the simple path between them does not touch $C_{\text{root}}$. Both $u$ and $v$ descend into the recursive subproblem on $T_i$.
4.  By induction on the recursion depth, there exists a unique recursive step where $u$ and $v$ are separated for the first time by a centroid $C$.
5.  At that exact step, $C$ separates $u$ and $v$, so the simple path between $u$ and $v$ in $T$ must pass through $C$. In the Centroid Tree, $u$ and $v$ branch into different subtrees at $C$, making $C = \text{LCA}_{\mathcal{T}_C}(u, v)$. $\blacksquare$

##### Corollaries:
1.  **Additive Metric Decomposition:**
    $$\text{dist}_T(u, v) = \text{dist}_T(u, C) + \text{dist}_T(C, v) \quad \text{where } C = \text{LCA}_{\mathcal{T}_C}(u, v)$$
2.  **No Path Omission:** Because every pair $(u, v)$ has a unique lowest common ancestor in $\mathcal{T}_C$, every simple path in $T$ is processed at **exactly one** centroid $C$. No paths are omitted, and no paths are processed as cross-paths more than once!

---

#### Path Divide-and-Conquer Aggregation & Intra-Component De-duplication
When evaluating paths at centroid $C$ with incident active subtrees $T_1, T_2, \dots, T_k$, any path passing through $C$ falls into one of two categories:
1.  **Monolithic Paths:** Paths that originate at $C$ and terminate at some vertex $u \in T_i$:
    $$\text{Length} = \text{dist}(C, u)$$
2.  **Bilateral Paths:** Paths connecting $u \in T_i$ and $v \in T_j$ with $i \neq j$:
    $$\text{Length} = \text{dist}(u, C) + \text{dist}(C, v)$$

```
                          INTRA-COMPONENT COLLISION HAZARD
  
                  Centroid C
                 ┌────┴────┐
                 ▼         ▼
             Subtree T_1  Subtree T_2
                /   \
               u     v
  
      HAZARD: dist(u, C) + dist(C, v) is NOT a simple path between u and v!
      The path u <~~~> C <~~~> v traverses the edge between C and T_1 twice!
      It is an illegal backtracking walk, NOT a simple path.
  
      PREVENTION STRATEGY: SEQUENTIAL SUBTREE ACCUMULATION
      Maintain global frequency buffer: Buffer[d] = count of nodes at dist d from C.
      Initialize Buffer[0] = 1 (representing centroid C itself).
      
      For each subtree T_i:
        Phase 1: For each node u in T_i, Query Buffer[K - dist(C, u)].
                 (Pairs u with nodes in PREVIOUSLY processed subtrees T_1..T_{i-1} and C).
        Phase 2: For each node u in T_i, Increment Buffer[dist(C, u)].
        
      Intra-component pairs (u, v in T_i) NEVER see each other in Buffer!
```

##### Rollback Protocol for Linear Subproblem Time:
If a tree has size $N = 200,000$ and we clear the entire frequency array `Array.Clear(Buffer, 0, N + 1)` at every recursive centroid call, the cleanup time would be:
$$\sum_{\text{all centroids}} \mathcal{O}(N) = N \cdot \mathcal{O}(N) = \mathcal{O}(N^2)$$
This completely destroys the $\mathcal{O}(N \log N)$ complexity!
**The Rollback Invariant:**
We must track all depths modified during the processing of component $C$ in a temporary list or rollback stack. Upon completing all subtrees of $C$, we iterate solely through the touched depths and set `Buffer[d] = 0`.
This guarantees that cleanup runs in $\mathcal{O}(|V(C)|)$ time, preserving the strict $\mathcal{O}(N \log N)$ total time bound.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

### 2.1 Architectural Design Principles
The production-level container `CentroidDecompositionEngine` is engineered for ultra-high-throughput tree analytics in .NET 8+. It enforces the following core architectural standards:
1.  **Zero Heap Allocation on Hot Paths:** Tree traversals, centroid descent, path distance aggregations, and rollback operations utilize flat pre-allocated contiguous arrays (`int[]`, `bool[]`). Hot path queries never call `string.Substring`, never instantiate LINQ expressions, and never allocate managed wrappers.
2.  **Cache Line Packing via Forward-Star CSR:** Incident edges are stored in four parallel 32-bit arrays (`_head`, `_to`, `_next`, `_weight`). This guarantees contiguous packing in 64-byte L1 CPU cache lines, eliminating the 24-byte object header and 8-byte reference pointer overhead of `class Node` and `List<Edge>`.
3.  **Flat Ancestor Distance Matrix:** Precomputes the tree distance between each vertex $u$ and all its centroid ancestors in a 1D array of dimensions `[MaxLevels * (N + 1)]`. Any distance query between a vertex and its centroid ancestor resolves in $\mathcal{O}(1)$ via direct array indexing `level * (N + 1) + u`.
4.  **Versioned Priority Queues for Dynamic Marks:** Nearest marked vertex queries operate via per-centroid lazy priority queues. Toggling a vertex's mark increments its monotonic version counter, achieving $\mathcal{O}(\log^2 N)$ worst-case dynamic updates and queries without expensive tree-wide rebuilds.

### 2.2 Complete Production-Level Implementation

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedTreeAlgorithms
{
    /// <summary>
    /// Production-Level Centroid Decomposition Engine for trees of arbitrary topology.
    /// Provides linear-logarithmic static path divide-and-conquer and logarithmic dynamic distance queries.
    /// </summary>
    public sealed class CentroidDecompositionEngine
    {
        // =========================================================================
        // CONSTANTS & CAPACITY BOUNDS
        // =========================================================================
        private const int MaxSupportedLevels = 25; // Supports trees up to 2^24 (~16.7 million nodes)
        private const int NullVertex = 0;
        private const int NullEdge = -1;

        // =========================================================================
        // FORWARD-STAR ADJACENCY LIST (ZERO MANAGED OBJECT OVERHEAD)
        // =========================================================================
        private readonly int _nodeCount;
        private readonly int[] _head;
        private readonly int[] _to;
        private readonly int[] _next;
        private readonly int[] _weight;
        private int _edgeCount;

        // =========================================================================
        // DECOMPOSITION & CENTROID TREE STATE
        // =========================================================================
        private readonly int[] _sz;
        private readonly bool[] _removed;
        private readonly int[] _centroidParent;
        private readonly int[] _centroidLevel;
        private int _centroidRoot;

        // Flattened 2D table: _distToAncestor[level * (_nodeCount + 1) + u]
        private readonly int[] _distToAncestor;

        // =========================================================================
        // PATH AGGREGATION & ROLLBACK BUFFERS
        // =========================================================================
        private readonly int[] _pathCountBuffer;
        private readonly int[] _depthBuffer;
        private int _depthBufferCount;
        private readonly int[] _rollbackBuffer;
        private int _rollbackBufferCount;

        // =========================================================================
        // DYNAMIC MARKED VERTICES TRACKING
        // =========================================================================
        private readonly bool[] _isMarked;
        private readonly int[] _markVersion;
        private readonly PriorityQueue<(int Dist, int Node, int Version), int>[] _centroidHeaps;

        /// <summary>
        /// Gets the total number of vertices in the tree (1-indexed: 1 to NodeCount).
        /// </summary>
        public int NodeCount => _nodeCount;

        /// <summary>
        /// Gets the root centroid of the constructed Centroid Tree.
        /// </summary>
        public int CentroidRoot => _centroidRoot;

        /// <summary>
        /// Initializes a new instance of the <see cref="CentroidDecompositionEngine"/> for an N-vertex tree.
        /// </summary>
        /// <param name="nodeCount">Total number of vertices in the tree (N >= 1).</param>
        /// <exception cref="ArgumentOutOfRangeException">Thrown if nodeCount is less than 1.</exception>
        public CentroidDecompositionEngine(int nodeCount)
        {
            if (nodeCount < 1)
            {
                throw new ArgumentOutOfRangeException(nameof(nodeCount), "Node count must be at least 1.");
            }

            _nodeCount = nodeCount;
            int maxEdges = Math.Max(2, 2 * (nodeCount - 1));

            // Forward-star graph layout
            _head = new int[nodeCount + 1];
            Array.Fill(_head, NullEdge);
            _to = new int[maxEdges];
            _next = new int[maxEdges];
            _weight = new int[maxEdges];
            _edgeCount = 0;

            // Centroid tree structures
            _sz = new int[nodeCount + 1];
            _removed = new bool[nodeCount + 1];
            _centroidParent = new int[nodeCount + 1];
            _centroidLevel = new int[nodeCount + 1];
            _centroidRoot = NullVertex;

            // Ancestor distance matrix
            _distToAncestor = new int[MaxSupportedLevels * (nodeCount + 1)];

            // Path counting buffers
            _pathCountBuffer = new int[nodeCount + 1];
            _depthBuffer = new int[nodeCount + 1];
            _rollbackBuffer = new int[nodeCount + 1];
            _depthBufferCount = 0;
            _rollbackBufferCount = 0;

            // Dynamic tracking
            _isMarked = new bool[nodeCount + 1];
            _markVersion = new int[nodeCount + 1];
            _centroidHeaps = new PriorityQueue<(int, int, int), int>[nodeCount + 1];
            for (int i = 1; i <= nodeCount; i++)
            {
                _centroidHeaps[i] = new PriorityQueue<(int, int, int), int>();
            }
        }

        /// <summary>
        /// Adds an undirected edge between vertices u and v with an optional weight.
        /// </summary>
        /// <param name="u">First endpoint (1 &lt;= u &lt;= NodeCount).</param>
        /// <param name="v">Second endpoint (1 &lt;= v &lt;= NodeCount).</param>
        /// <param name="weight">Weight or length of the edge (weight >= 0). Defaults to 1.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void AddEdge(int u, int v, int weight = 1)
        {
            if (u < 1 || u > _nodeCount)
                throw new ArgumentOutOfRangeException(nameof(u), $"Vertex {u} is out of bounds [1, {_nodeCount}].");
            if (v < 1 || v > _nodeCount)
                throw new ArgumentOutOfRangeException(nameof(v), $"Vertex {v} is out of bounds [1, {_nodeCount}].");
            if (weight < 0)
                throw new ArgumentOutOfRangeException(nameof(weight), "Edge weight cannot be negative.");

            AddDirectedEdge(u, v, weight);
            AddDirectedEdge(v, u, weight);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void AddDirectedEdge(int u, int v, int weight)
        {
            int edgeIdx = _edgeCount++;
            _to[edgeIdx] = v;
            _weight[edgeIdx] = weight;
            _next[edgeIdx] = _head[u];
            _head[u] = edgeIdx;
        }

        /// <summary>
        /// Constructs the Centroid Decomposition Tree in O(N log N) time and O(N log N) space.
        /// Precomputes ancestor distance matrices for O(1) distance lookups.
        /// </summary>
        public void BuildDecomposition()
        {
            Array.Fill(_removed, false);
            Array.Fill(_centroidParent, NullVertex);
            Array.Fill(_centroidLevel, 0);

            _centroidRoot = Decompose(1, NullVertex, 0);
        }

        /// <summary>
        /// Recursive divide-and-conquer kernel that isolates the centroid of the active component,
        /// records ancestor distances, and links the resulting Centroid Tree hierarchy.
        /// </summary>
        private int Decompose(int entryNode, int parentCentroid, int level)
        {
            if (level >= MaxSupportedLevels)
            {
                throw new InvalidOperationException($"Tree depth exceeded maximum supported levels ({MaxSupportedLevels}).");
            }

            int componentSize = ComputeSubtreeSizes(entryNode, NullVertex);
            int centroid = LocateCentroid(entryNode, NullVertex, componentSize);

            _centroidParent[centroid] = parentCentroid;
            _centroidLevel[centroid] = level;

            // Precompute distances from this centroid to all vertices in this component at current level
            ComputeAncestorDistances(centroid, NullVertex, 0, level);

            // Mark centroid as cut vertex
            _removed[centroid] = true;

            // Recurse into all disconnected sub-components
            for (int e = _head[centroid]; e != NullEdge; e = _next[e])
            {
                int neighbor = _to[e];
                if (!_removed[neighbor])
                {
                    Decompose(neighbor, centroid, level + 1);
                }
            }

            return centroid;
        }

        /// <summary>
        /// Computes subtree sizes for all active nodes in the current component.
        /// </summary>
        private int ComputeSubtreeSizes(int u, int parent)
        {
            _sz[u] = 1;
            for (int e = _head[u]; e != NullEdge; e = _next[e])
            {
                int v = _to[e];
                if (v != parent && !_removed[v])
                {
                    _sz[u] += ComputeSubtreeSizes(v, u);
                }
            }
            return _sz[u];
        }

        /// <summary>
        /// Greedily locates the centroid node within the active component of size totalComponentSize.
        /// </summary>
        private int LocateCentroid(int u, int parent, int totalComponentSize)
        {
            int half = totalComponentSize / 2;
            for (int e = _head[u]; e != NullEdge; e = _next[e])
            {
                int v = _to[e];
                if (v != parent && !_removed[v])
                {
                    if (_sz[v] > half)
                    {
                        return LocateCentroid(v, u, totalComponentSize);
                    }
                }
            }
            return u;
        }

        /// <summary>
        /// Precomputes distances from the active centroid to all active vertices in its component.
        /// </summary>
        private void ComputeAncestorDistances(int u, int parent, int currentDist, int level)
        {
            int slot = (level * (_nodeCount + 1)) + u;
            _distToAncestor[slot] = currentDist;

            for (int e = _head[u]; e != NullEdge; e = _next[e])
            {
                int v = _to[e];
                if (v != parent && !_removed[v])
                {
                    ComputeAncestorDistances(v, u, currentDist + _weight[e], level);
                }
            }
        }

        /// <summary>
        /// Gets the precomputed tree distance between a vertex and one of its centroid ancestors.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetDistanceToCentroidAncestor(int vertex, int ancestor)
        {
            int level = _centroidLevel[ancestor];
            int slot = (level * (_nodeCount + 1)) + vertex;
            return _distToAncestor[slot];
        }

        /// <summary>
        /// Gets the parent of vertex u in the Centroid Tree (0 if u is the centroid root).
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetCentroidParent(int u) => _centroidParent[u];

        /// <summary>
        /// Gets the depth of vertex u in the Centroid Tree (0-indexed).
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetCentroidLevel(int u) => _centroidLevel[u];

        // =========================================================================
        // STATIC PATH COUNTING: O(N log N) DIVIDE-AND-CONQUER
        // =========================================================================

        /// <summary>
        /// Counts the total number of unordered vertex pairs (u, v) with u &lt; v such that
        /// the simple tree path between u and v has an unweighted edge length of exactly targetLength.
        /// </summary>
        /// <param name="targetLength">The exact edge count of the path (targetLength >= 1).</param>
        /// <returns>The total number of matching simple paths in the tree.</returns>
        public long CountPathsOfLength(int targetLength)
        {
            if (targetLength < 1 || targetLength >= _nodeCount)
                return 0;

            Array.Fill(_removed, false);
            return SolvePathCountDivideAndConquer(1, targetLength);
        }

        private long SolvePathCountDivideAndConquer(int entryNode, int targetLength)
        {
            int totalSize = ComputeSubtreeSizes(entryNode, NullVertex);
            int centroid = LocateCentroid(entryNode, NullVertex, totalSize);
            _removed[centroid] = true;

            long pathCount = 0;

            // Global frequency buffer for distances from centroid.
            // Distance 0 represents the centroid itself.
            _pathCountBuffer[0] = 1;
            _rollbackBuffer[0] = 0;
            _rollbackBufferCount = 1;

            // Sequential subtree accumulation prevents intra-component duplicates
            for (int e = _head[centroid]; e != NullEdge; e = _next[e])
            {
                int neighbor = _to[e];
                if (!_removed[neighbor])
                {
                    _depthBufferCount = 0;
                    CollectDepths(neighbor, centroid, 1, targetLength);

                    // Phase 1: Query matching pairs from previously processed subtrees
                    for (int i = 0; i < _depthBufferCount; i++)
                    {
                        int d = _depthBuffer[i];
                        int needed = targetLength - d;
                        if (needed >= 0 && needed <= _nodeCount)
                        {
                            pathCount += _pathCountBuffer[needed];
                        }
                    }

                    // Phase 2: Insert current subtree depths into global frequency buffer
                    for (int i = 0; i < _depthBufferCount; i++)
                    {
                        int d = _depthBuffer[i];
                        if (_pathCountBuffer[d] == 0)
                        {
                            _rollbackBuffer[_rollbackBufferCount++] = d;
                        }
                        _pathCountBuffer[d]++;
                    }
                }
            }

            // Phase 3: Rollback modified buffer slots in O(|Component|) time
            for (int i = 0; i < _rollbackBufferCount; i++)
            {
                _pathCountBuffer[_rollbackBuffer[i]] = 0;
            }
            _rollbackBufferCount = 0;

            // Recurse on remaining disconnected sub-components
            for (int e = _head[centroid]; e != NullEdge; e = _next[e])
            {
                int neighbor = _to[e];
                if (!_removed[neighbor])
                {
                    pathCount += SolvePathCountDivideAndConquer(neighbor, targetLength);
                }
            }

            return pathCount;
        }

        private void CollectDepths(int u, int parent, int currentDepth, int maxDepth)
        {
            if (currentDepth > maxDepth)
                return;

            _depthBuffer[_depthBufferCount++] = currentDepth;

            for (int e = _head[u]; e != NullEdge; e = _next[e])
            {
                int v = _to[e];
                if (v != parent && !_removed[v])
                {
                    CollectDepths(v, u, currentDepth + 1, maxDepth);
                }
            }
        }

        // =========================================================================
        // DYNAMIC NEAREST MARKED VERTEX QUERIES: O(log^2 N)
        // =========================================================================

        /// <summary>
        /// Updates the marked state of vertex u (true = marked, false = unmarked).
        /// Propagates the update across all centroid ancestors in O(log^2 N) time.
        /// </summary>
        /// <param name="u">The vertex to mark or unmark (1 &lt;= u &lt;= NodeCount).</param>
        /// <param name="isMarked">The new state of the vertex.</param>
        public void UpdateMark(int u, bool isMarked)
        {
            if (u < 1 || u > _nodeCount)
                throw new ArgumentOutOfRangeException(nameof(u), $"Vertex {u} is out of bounds.");

            if (_isMarked[u] == isMarked)
                return;

            _isMarked[u] = isMarked;
            _markVersion[u]++;

            int current = u;
            while (current != NullVertex)
            {
                if (isMarked)
                {
                    int dist = GetDistanceToCentroidAncestor(u, current);
                    _centroidHeaps[current].Enqueue((dist, u, _markVersion[u]), dist);
                }
                current = _centroidParent[current];
            }
        }

        /// <summary>
        /// Queries the shortest tree path distance from vertex u to any currently marked vertex in the tree.
        /// Evaluates all centroid ancestors in O(log^2 N) time. Returns -1 if no vertex is marked.
        /// </summary>
        /// <param name="u">The query source vertex (1 &lt;= u &lt;= NodeCount).</param>
        /// <returns>Shortest distance to a marked vertex, or -1 if no vertices are marked.</returns>
        public int QueryNearestMarked(int u)
        {
            if (u < 1 || u > _nodeCount)
                throw new ArgumentOutOfRangeException(nameof(u), $"Vertex {u} is out of bounds.");

            int bestDistance = int.MaxValue;
            int current = u;

            while (current != NullVertex)
            {
                var heap = _centroidHeaps[current];

                // Lazy eviction of outdated or unmarked entries from the top of the heap
                while (heap.Count > 0)
                {
                    var top = heap.Peek();
                    if (!_isMarked[top.Node] || top.Version != _markVersion[top.Node])
                    {
                        heap.Dequeue();
                    }
                    else
                    {
                        break;
                    }
                }

                if (heap.Count > 0)
                {
                    int distToAncestor = GetDistanceToCentroidAncestor(u, current);
                    int distAncestorToMarked = heap.Peek().Dist;
                    int candidate = distToAncestor + distAncestorToMarked;
                    if (candidate < bestDistance)
                    {
                        bestDistance = candidate;
                    }
                }

                current = _centroidParent[current];
            }

            return bestDistance == int.MaxValue ? -1 : bestDistance;
        }
    }

    /// <summary>
    /// Self-validating test harness validating the production container against edge cases,
    /// mathematical invariants, and brute-force reference solutions.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("  STARTING CENTROID DECOMPOSITION ENGINE PRODUCTION TEST HARNESS   ");
            Console.WriteLine("===================================================================");

            TestSingleNodeEdgeCase();
            TestStarGraphEdgeCase();
            TestLineGraphEdgeCase();
            TestBalancedBinaryTree();
            StressTestPathCountingAgainstBruteForce();
            StressTestDynamicMarkedQueriesAgainstBFS();

            Console.WriteLine("===================================================================");
            Console.WriteLine("  ALL VERIFICATION TESTS COMPLETED SUCCESSFULLY! ZERO DEFECTS.    ");
            Console.WriteLine("===================================================================");
        }

        private static void TestSingleNodeEdgeCase()
        {
            var engine = new CentroidDecompositionEngine(1);
            engine.BuildDecomposition();

            Debug.Assert(engine.CentroidRoot == 1, "Root centroid must be 1 for N=1.");
            Debug.Assert(engine.GetCentroidParent(1) == 0, "Root centroid must have null parent.");
            Debug.Assert(engine.GetCentroidLevel(1) == 0, "Root centroid must be at level 0.");
            Debug.Assert(engine.CountPathsOfLength(1) == 0, "No paths of length 1 in single node tree.");
            Debug.Assert(engine.QueryNearestMarked(1) == -1, "No marked nodes initially.");

            engine.UpdateMark(1, true);
            Debug.Assert(engine.QueryNearestMarked(1) == 0, "Distance to self when marked must be 0.");

            engine.UpdateMark(1, false);
            Debug.Assert(engine.QueryNearestMarked(1) == -1, "Distance after unmarking must be -1.");

            Console.WriteLine("[PASS] Single Node Edge Case Verified.");
        }

        private static void TestStarGraphEdgeCase()
        {
            // Star graph: Node 1 connected to 2, 3, 4, 5, 6, 7, 8
            int n = 8;
            var engine = new CentroidDecompositionEngine(n);
            for (int i = 2; i <= n; i++)
            {
                engine.AddEdge(1, i);
            }
            engine.BuildDecomposition();

            // Node 1 removal leaves 7 components of size 1 <= 4. Node 1 is the unique centroid!
            Debug.Assert(engine.CentroidRoot == 1, "Center of star graph must be root centroid.");
            for (int i = 2; i <= n; i++)
            {
                Debug.Assert(engine.GetCentroidParent(i) == 1, "Leaves of star graph must be children of center in C-Tree.");
                Debug.Assert(engine.GetCentroidLevel(i) == 1, "Leaves must be at level 1 in C-Tree.");
            }

            // Path counts:
            // Paths of length 1: exactly 7 edges (between center and each leaf)
            long paths1 = engine.CountPathsOfLength(1);
            Debug.Assert(paths1 == 7, $"Expected 7 paths of length 1, got {paths1}.");

            // Paths of length 2: between any pair of leaves: C(7, 2) = 21
            long paths2 = engine.CountPathsOfLength(2);
            Debug.Assert(paths2 == 21, $"Expected 21 paths of length 2, got {paths2}.");

            // Paths of length 3: star graph diameter is 2, so 0 paths of length 3
            long paths3 = engine.CountPathsOfLength(3);
            Debug.Assert(paths3 == 0, $"Expected 0 paths of length 3, got {paths3}.");

            Console.WriteLine("[PASS] Star Graph Edge Case Verified.");
        }

        private static void TestLineGraphEdgeCase()
        {
            // Line graph: 1 - 2 - 3 - 4 - 5 - 6 - 7
            int n = 7;
            var engine = new CentroidDecompositionEngine(n);
            for (int i = 1; i < n; i++)
            {
                engine.AddEdge(i, i + 1);
            }
            engine.BuildDecomposition();

            // In line graph of size 7, centroid is node 4 (splits into {1, 2, 3} and {5, 6, 7})
            Debug.Assert(engine.CentroidRoot == 4, $"Root centroid of 7-node line must be 4, got {engine.CentroidRoot}.");

            // Check centroid tree height <= floor(log2 7) + 1 = 3
            for (int i = 1; i <= n; i++)
            {
                Debug.Assert(engine.GetCentroidLevel(i) <= 3, $"Node {i} level {engine.GetCentroidLevel(i)} exceeds height bound.");
            }

            // Path counts in line graph: exactly (n - k) paths of length k
            for (int k = 1; k < n; k++)
            {
                long count = engine.CountPathsOfLength(k);
                long expected = n - k;
                Debug.Assert(count == expected, $"Line graph length {k}: expected {expected}, got {count}.");
            }

            Console.WriteLine("[PASS] Line Graph Edge Case Verified.");
        }

        private static void TestBalancedBinaryTree()
        {
            // Complete binary tree of 15 nodes
            int n = 15;
            var engine = new CentroidDecompositionEngine(n);
            for (int i = 1; i <= 7; i++)
            {
                engine.AddEdge(i, 2 * i);
                engine.AddEdge(i, 2 * i + 1);
            }
            engine.BuildDecomposition();

            // Height of centroid tree on 15 nodes must be <= floor(log2 15) + 1 = 4
            for (int i = 1; i <= n; i++)
            {
                Debug.Assert(engine.GetCentroidLevel(i) <= 4, $"Node {i} depth exceeds log2(15) bound.");
            }

            Console.WriteLine("[PASS] Balanced Binary Tree Verified.");
        }

        private static void StressTestPathCountingAgainstBruteForce()
        {
            int n = 60;
            var random = new Random(42);
            var edges = GenerateRandomTree(n, random);

            var engine = new CentroidDecompositionEngine(n);
            foreach (var (u, v) in edges)
            {
                engine.AddEdge(u, v);
            }
            engine.BuildDecomposition();

            // Reference brute force BFS all-pairs distance
            int[,] bfDist = ComputeAllPairsDistance(n, edges);

            for (int k = 1; k <= 8; k++)
            {
                long expected = 0;
                for (int u = 1; u <= n; u++)
                {
                    for (int v = u + 1; v <= n; v++)
                    {
                        if (bfDist[u, v] == k) expected++;
                    }
                }

                long actual = engine.CountPathsOfLength(k);
                Debug.Assert(actual == expected, $"Stress PathCount mismatch at k={k}: expected {expected}, got {actual}.");
            }

            Console.WriteLine("[PASS] Stress Path Counting Verified against O(N^2) Brute Force.");
        }

        private static void StressTestDynamicMarkedQueriesAgainstBFS()
        {
            int n = 50;
            var random = new Random(1337);
            var edges = GenerateRandomTree(n, random);

            var engine = new CentroidDecompositionEngine(n);
            foreach (var (u, v) in edges)
            {
                engine.AddEdge(u, v);
            }
            engine.BuildDecomposition();

            int[,] bfDist = ComputeAllPairsDistance(n, edges);
            bool[] markedRef = new bool[n + 1];

            // 150 randomized dynamic operations
            for (int op = 0; op < 150; op++)
            {
                int action = random.Next(3);
                int targetNode = random.Next(1, n + 1);

                if (action == 0) // Mark
                {
                    markedRef[targetNode] = true;
                    engine.UpdateMark(targetNode, true);
                }
                else if (action == 1) // Unmark
                {
                    markedRef[targetNode] = false;
                    engine.UpdateMark(targetNode, false);
                }
                else // Query
                {
                    int actual = engine.QueryNearestMarked(targetNode);

                    // Compute reference distance
                    int expected = int.MaxValue;
                    for (int v = 1; v <= n; v++)
                    {
                        if (markedRef[v])
                        {
                            expected = Math.Min(expected, bfDist[targetNode, v]);
                        }
                    }
                    if (expected == int.MaxValue) expected = -1;

                    Debug.Assert(actual == expected, $"Dynamic query mismatch for node {targetNode}: expected {expected}, got {actual}.");
                }
            }

            Console.WriteLine("[PASS] Stress Dynamic Nearest Marked Queries Verified against BFS.");
        }

        private static List<(int, int)> GenerateRandomTree(int n, Random random)
        {
            var edges = new List<(int, int)>();
            for (int i = 2; i <= n; i++)
            {
                int parent = random.Next(1, i);
                edges.Add((parent, i));
            }
            return edges;
        }

        private static int[,] ComputeAllPairsDistance(int n, List<(int, int)> edges)
        {
            var adj = new List<int>[n + 1];
            for (int i = 1; i <= n; i++) adj[i] = new List<int>();
            foreach (var (u, v) in edges)
            {
                adj[u].Add(v);
                adj[v].Add(u);
            }

            int[,] dist = new int[n + 1, n + 1];
            for (int start = 1; start <= n; start++)
            {
                for (int j = 1; j <= n; j++) dist[start, j] = -1;
                var q = new Queue<int>();
                dist[start, start] = 0;
                q.Enqueue(start);

                while (q.Count > 0)
                {
                    int curr = q.Dequeue();
                    foreach (int nxt in adj[curr])
                    {
                        if (dist[start, nxt] == -1)
                        {
                            dist[start, nxt] = dist[start, curr] + 1;
                            q.Enqueue(nxt);
                        }
                    }
                }
            }

            return dist;
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Formal Asymptotic Complexity Derivations

#### Theorem 1: Total Centroid Tree Construction Time is Strictly $\mathcal{O}(N \log N)$
Let $T(M)$ denote the worst-case running time to find the centroid, precompute distances, and partition an active connected component of $M$ vertices.
The recurrence relation governing the construction is:
$$T(M) = c \cdot M + \sum_{i=1}^k T(S_i)$$
subject to the topological partition constraints:
1.  $\sum_{i=1}^k S_i = M - 1$ (the vertices partition into $k$ disjoint components plus the centroid $C$).
2.  $S_i \le \left\lfloor \frac{M}{2} \right\rfloor$ for all $i \in \{1, \dots, k\}$ (by definition of the tree centroid).

```
                      RECURSION TREE WORK DISTRIBUTION
  
   Level 0:  [ Size N ] ────────────────────────────────────────── Work = c * N
                   │
         ┌─────────┴─────────┐
         ▼                   ▼
   Level 1:  [ Size S_1 ]       [ Size S_2 ] ... (∑ S_i <= N-1) ── Work <= c * N
               │                    │
         ┌─────┴─────┐        ┌─────┴─────┐
         ▼           ▼        ▼           ▼
   Level 2:  [ S_11 ]  [ S_12 ]   [ S_21 ]  [ S_22 ] ... (∑ S_ij <= N) ── Work <= c * N
         │                    │
        ...                  ...
         │                    │
   Level H:  Components of size 1 (H <= floor(log2 N)) ─────────── Work <= c * N
  
   =============================================================================
   TOTAL WORK = (Number of Levels) * (Work per Level)
              = (floor(log2 N) + 1) * (c * N)
              = O(N log N)
   =============================================================================
```

##### Formal Proof by Induction across Tree Levels:
*   **Level Definition:** Define level 0 as the root centroid $C_{\text{root}}$ operating on the entire tree $V_0 = V$ of size $N_0 = N$.
    For any depth $l \ge 0$, level $l$ consists of the set of centroids $\mathcal{C}_l$ chosen to partition the components generated by centroids at level $l-1$.
*   **Disjoint Partitioning at Level $l$:**
    For any level $l$, the active components associated with all centroids in $\mathcal{C}_l$ are pairwise vertex-disjoint subgraphs of $T$.
    Therefore:
    $$\sum_{C \in \mathcal{C}_l} |V(C)| \le N$$
*   **Linear Work per Level:**
    For each component of size $M = |V(C)|$, the algorithm performs:
    1.  Subtree size calculation: $\mathcal{O}(M)$ visits.
    2.  Greedy centroid descent: $\mathcal{O}(M)$ visits.
    3.  Ancestor distance recording DFS: $\mathcal{O}(M)$ visits.
    Thus, total work performed by centroid $C$ at level $l$ is $c \cdot |V(C)|$ for some constant $c$.
    Summing across all centroids at level $l$:
    $$W(l) = \sum_{C \in \mathcal{C}_l} c \cdot |V(C)| = c \sum_{C \in \mathcal{C}_l} |V(C)| \le c \cdot N = \mathcal{O}(N)$$
*   **Strict Bound on Level Count:**
    Because each sub-component size satisfies $|V(T_i)| \le \lfloor M / 2 \rfloor$, any component at level $l$ has size at most:
    $$M_l \le \frac{N}{2^l}$$
    Recursion terminates when $M_l < 1$, which occurs when:
    $$2^l > N \implies l > \log_2 N$$
    The maximum level index is $H = \lfloor \log_2 N \rfloor$. Total levels $= \lfloor \log_2 N \rfloor + 1$.
*   **Total Running Time:**
    $$T(N) = \sum_{l=0}^{\lfloor \log_2 N \rfloor} W(l) \le \sum_{l=0}^{\lfloor \log_2 N \rfloor} c \cdot N = c \cdot N (\lfloor \log_2 N \rfloor + 1) = \mathcal{O}(N \log N) \quad \blacksquare$$

---

#### Theorem 2: Space Complexity
1.  **Forward-Star Adjacency Arrays:**
    For a tree with $N$ vertices, there are $N - 1$ undirected edges, translating to $2(N - 1)$ directed arcs.
    Arrays `_to`, `_next`, and `_weight` each require $2(N - 1) \times 4$ bytes.
    Array `_head` requires $(N + 1) \times 4$ bytes.
    Total graph storage $= 3 \times 2(N - 1) \times 4 + (N + 1) \times 4 = 28N$ bytes $\implies \mathcal{O}(N)$.
2.  **Centroid Tree State Arrays:**
    Arrays `_sz`, `_removed`, `_centroidParent`, and `_centroidLevel` each require $(N + 1) \times 4$ bytes (or 1 byte for bool).
    Total state storage $\approx 13N$ bytes $\implies \mathcal{O}(N)$.
3.  **Ancestor Distance Matrix:**
    Since the Centroid Tree height is bounded by $\lfloor \log_2 N \rfloor + 1 \le 20$ for any $N \le 10^6$, the flattened array `_distToAncestor` requires:
    $$\text{MaxLevels} \times (N + 1) \times 4 \text{ bytes} \le 20 \times (N + 1) \times 4 \approx 80N \text{ bytes}$$
    This consumes $\mathcal{O}(N \log N)$ space. For $N = 200,000$, this is only $16\text{ MB}$, fitting comfortably in modern RAM.
4.  **Overall Auxiliary Space:**
    $$\mathcal{O}(N \log N) \text{ auxiliary words} = \Theta(N \log N) \text{ space}$$
    *(Note: If memory is ultra-constrained, the ancestor distance table can be omitted entirely, replacing it with an $\mathcal{O}(1)$ LCA query engine over $T$, reducing space to strictly $\mathcal{O}(N)$).*

---

### 3.2 Hardware Mechanical Sympathy & Systems Architecture

```
                  CACHE ARCHITECTURE SYMPATHY ANALYSIS
  
   64-Byte CPU Cache Line:
   ┌──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┬──────┐
   │ e_0  │ e_1  │ e_2  │ e_3  │ e_4  │ e_5  │ e_6  │ e_7  │ e_8  │ e_9  │ e_10 │ e_11 │ e_12 │ e_13 │ e_14 │ e_15 │
   └──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┴──────┘
   ◄──────────────────────────────── Contiguous 16 Ints (64 Bytes) ────────────────────────────────►
   
   • Forward-Star CSR Density: 16 contiguous edge targets loaded per single L1 cache miss!
   • Standard Pointer-Based Graph:
     Node Object: 24-byte CLR header + 8-byte pointer = 32 bytes overhead per node.
     List<Edge>: 24-byte object + internal array pointer + GC tracking = 48 bytes overhead.
     RESULT: 80+ bytes wasted before storing a single edge! Severe CPU cache thrashing.
```

#### 1. L1/L2 Cache Line Packing
Modern x86-64 and ARM64 CPUs load memory from DRAM into CPU caches in units of **64-byte cache lines**.
In `CentroidDecompositionEngine`:
*   All adjacency records are stored in contiguous 32-bit integer arrays.
*   A single 64-byte cache line holds exactly 16 edge records ($16 \times 4$ bytes).
*   When traversing a high-degree vertex (such as the hub of a star graph or a dense cluster router), the CPU hardware prefetcher streams successive elements of `_to` and `_next` into the L1 Data Cache with zero latency penalty and zero TLB thrashing.

#### 2. Elimination of Managed Object References & GC Generation 0/1 Churn
*   In naive C# graph implementations, each node is allocated as an object:
    `class TreeNode { public int Id; public List<TreeNode> Children; }`
*   In .NET 8 (64-bit architecture), every heap object incurs:
    *   8-byte MethodTable pointer (TypeHandle)
    *   8-byte SyncBlock index
    *   8 bytes padding/alignment
    *   Total overhead = **24 bytes per object**, even before any fields are allocated.
*   Furthermore, each recursive step allocating temporary `new List<int>()` or `new HashSet<int>()` generates millions of transient objects, triggering severe **Garbage Collection (GC) Gen0/Gen1 pauses**.
*   Our container uses pre-allocated flat arrays and a strict **Rollback Stack** pattern:
    Only touched indices are recorded in `_rollbackBuffer` and reset to 0 upon completion of a centroid subproblem.
    **Zero allocations occur during path divide-and-conquer queries!**

#### 3. Monotonic Greedy Centroid Descent & Branch Predictor Sympathy
In `LocateCentroid`:
```csharp
int half = totalComponentSize / 2;
for (int e = _head[u]; e != NullEdge; e = _next[e])
{
    int v = _to[e];
    if (v != parent && !_removed[v])
    {
        if (_sz[v] > half)
        {
            return LocateCentroid(v, u, totalComponentSize);
        }
    }
}
return u;
```
*   Because at most **one** neighbor can satisfy `_sz[v] > half`, the conditional branch `if (_sz[v] > half)` evaluates to `false` for almost all branches, allowing the hardware branch predictor (e.g., TAGE branch predictor in modern cores) to achieve near-100% prediction accuracy.
*   When the condition evaluates to `true`, the search immediately tail-recurses into $v$.
*   The search path length is strictly bounded by the tree diameter of the active component ($\le M$), eliminating CPU pipeline stalls.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Concrete 14-Node Tree Construction Walkthrough
Consider the following 14-node unrooted tree $T = (V, E)$ with $|V| = 14$:

```
                                ORIGINAL TREE T (N = 14)
  
                                       (1)
                                      /   \
                                    (2)   (3)
                                   /   \     \
                                 (4)   (5)   (6)
                                 / \     │   / \
                               (7) (8)  (9)(10)(11)
                                        │
                                      (12)
                                      /  \
                                    (13) (14)
```

#### Step 1: Initial DFS & First Centroid Selection
*   **Total Component Size:** $M = 14$. Threshold $\lfloor M / 2 \rfloor = \lfloor 14 / 2 \rfloor = 7$.
*   We run `ComputeSubtreeSizes(1, 0)`.
    *   Subtree sizes from root (1):
        *   `sz[3] = 4` (nodes: 3, 6, 10, 11) $\le 7$
        *   `sz[2] = 9` (nodes: 2, 4, 5, 7, 8, 9, 12, 13, 14) $> 7$
*   `LocateCentroid(1)` detects `sz[2] = 9 > 7`, so it descends to vertex **(2)**.
*   At vertex (2):
    *   Component towards (1) has size $14 - 9 = 5 \le 7$.
    *   Child branch (4) has `sz[4] = 3` (nodes: 4, 7, 8) $\le 7$.
    *   Child branch (5) has `sz[5] = 5` (nodes: 5, 9, 12, 13, 14) $\le 7$.
*   Since **no** adjacent branch from (2) exceeds 7, vertex **(2)** is the global centroid!
*   **Root Centroid:** $C_0 = \mathbf{(2)}$.
*   Mark `_removed[2] = true`.

```
                    PARTITIONING BY REMOVING CENTROID (2)
  
      Component Alpha (Size = 5)       Centroid (2)       Component Beta (Size = 3)
         (1) ─── (3) ─── (6)             [REMOVED]               (4)
                         / \                                     / \
                       (10)(11)                                (7) (8)
  
                        Component Gamma (Size = 5)
                            (5) ─── (9) ─── (12)
                                            /  \
                                          (13) (14)
```

#### Step 2: Recursive Centroid Discovery on Isolated Components
Removing (2) creates 3 disconnected components:
1.  **Component Alpha:** $\{1, 3, 6, 10, 11\}$, size $M = 5$.
    *   Threshold $\lfloor 5 / 2 \rfloor = 2$.
    *   Sizes from (1): `sz[3] = 4 > 2` $\implies$ descend to (3).
    *   At (3): component towards (1) has size 1; component towards (6) has size 3 (nodes: 6, 10, 11) $> 2$ $\implies$ descend to (6).
    *   At (6): component towards (3) has size 2; children (10) and (11) each have size 1.
    *   No branch $> 2$. Centroid of Component Alpha is **(6)**!
    *   Attach (6) as child of (2) in C-Tree.
2.  **Component Beta:** $\{4, 7, 8\}$, size $M = 3$.
    *   Threshold $\lfloor 3 / 2 \rfloor = 1$.
    *   At (4): branches (7) and (8) each have size $1 \le 1$.
    *   Centroid of Component Beta is **(4)**!
    *   Attach (4) as child of (2) in C-Tree.
3.  **Component Gamma:** $\{5, 9, 12, 13, 14\}$, size $M = 5$.
    *   Threshold $\lfloor 5 / 2 \rfloor = 2$.
    *   Descending from (5) $\to$ (9) $\to$ (12):
    *   At (12): branch towards (9) has size 2; branches (13) and (14) each have size 1.
    *   No branch $> 2$. Centroid of Component Gamma is **(12)**!
    *   Attach (12) as child of (2) in C-Tree.

#### Step 3: Complete Centroid Tree Representation

```
                           THE FULL CENTROID TREE (C-Tree)
  
                                      [ 2 ]  (Level 0)
                      ┌─────────────────┼─────────────────┐
                      ▼                 ▼                 ▼
                    [ 6 ]             [ 4 ]             [ 12 ] (Level 1)
                   ┌──┴──┐           ┌──┴──┐           ┌──┴──┐
                   ▼     ▼           ▼     ▼           ▼     ▼
                  [3]  [10] [11]    [7]   [8]         [9]  [13] [14] (Level 2)
                   │                                   │
                  [1]                                 [5] (Level 3)
  
   MAXIMUM DEPTH = 4 vertices (Level 0 through Level 3).
   Height = 3 edges <= floor(log2 14) = 3!
   The height invariant holds strictly!
```

---

### 4.2 Path Divide-and-Conquer Trace: Target Path Length $K = 3$
We trace `CountPathsOfLength(3)` at the root centroid $C = \mathbf{(2)}$.
Vertices connected directly to (2) in the active component:
*   Neighbor (1) leading to Subtree Alpha: $\{1, 3, 6, 10, 11\}$
*   Neighbor (4) leading to Subtree Beta: $\{4, 7, 8\}$
*   Neighbor (5) leading to Subtree Gamma: $\{5, 9, 12, 13, 14\}$

```
                     SUBTREE RADIAL DISTANCES FROM CENTROID (2)
  
     Centroid (2) [Dist = 0]
       │
       ├─► Subtree Alpha (via Node 1):
       │     dist(2, 1) = 1
       │     dist(2, 3) = 2
       │     dist(2, 6) = 3
       │     dist(2, 10) = 4
       │     dist(2, 11) = 4
       │
       ├─► Subtree Beta (via Node 4):
       │     dist(2, 4) = 1
       │     dist(2, 7) = 2
       │     dist(2, 8) = 2
       │
       └─► Subtree Gamma (via Node 5):
             dist(2, 5) = 1
             dist(2, 9) = 2
             dist(2, 12) = 3
             dist(2, 13) = 4
             dist(2, 14) = 4
```

#### Step-by-Step Frequency Buffer Execution ($K = 3$):
Initial state: `Buffer[0] = 1`, all other `Buffer[d] = 0`. Total paths $= 0$.

##### Subtree Alpha Processing:
*   Depths in Alpha: $\{1, 2, 3, 4, 4\}$. Filter $\le 3$: $\{1, 2, 3\}$.
*   **Query Phase:**
    *   Node (1), $d = 1$: Needed $= 3 - 1 = 2$. `Buffer[2] = 0` $\implies +0$.
    *   Node (3), $d = 2$: Needed $= 3 - 2 = 1$. `Buffer[1] = 0` $\implies +0$.
    *   Node (6), $d = 3$: Needed $= 3 - 3 = 0$. `Buffer[0] = 1` $\implies \mathbf{+1}$ (Path: $6 \leftrightarrow 2$).
*   **Insert Phase:**
    *   Increment `Buffer[1]++` (now 1)
    *   Increment `Buffer[2]++` (now 1)
    *   Increment `Buffer[3]++` (now 1)
    *   `Buffer` contents: `{0: 1, 1: 1, 2: 1, 3: 1}`. Total paths $= 1$.

##### Subtree Beta Processing:
*   Depths in Beta: $\{1, 2, 2\}$.
*   **Query Phase:**
    *   Node (4), $d = 1$: Needed $= 3 - 1 = 2$. `Buffer[2] = 1` $\implies \mathbf{+1}$ (Pairs with Node 3: path $4 \leftrightarrow 2 \leftrightarrow 3$, length 3).
    *   Node (7), $d = 2$: Needed $= 3 - 2 = 1$. `Buffer[1] = 1` $\implies \mathbf{+1}$ (Pairs with Node 1: path $7 \leftrightarrow 4 \leftrightarrow 2 \leftrightarrow 1$, length 3).
    *   Node (8), $d = 2$: Needed $= 3 - 2 = 1$. `Buffer[1] = 1` $\implies \mathbf{+1}$ (Pairs with Node 1: path $8 \leftrightarrow 4 \leftrightarrow 2 \leftrightarrow 1$, length 3).
*   **Insert Phase:**
    *   Increment `Buffer[1]++` (now 2)
    *   Increment `Buffer[2] += 2` (now 3)
    *   `Buffer` contents: `{0: 1, 1: 2, 2: 3, 3: 1}`. Total paths $= 1 + 3 = 4$.

##### Subtree Gamma Processing:
*   Depths in Gamma: $\{1, 2, 3, 4, 4\}$. Filter $\le 3$: $\{1, 2, 3\}$.
*   **Query Phase:**
    *   Node (5), $d = 1$: Needed $= 3 - 1 = 2$. `Buffer[2] = 3` $\implies \mathbf{+3}$ (Pairs with Node 3, Node 7, Node 8: paths $5 \leftrightarrow 2 \leftrightarrow 3$, $5 \leftrightarrow 2 \leftrightarrow 7$, $5 \leftrightarrow 2 \leftrightarrow 8$).
    *   Node (9), $d = 2$: Needed $= 3 - 2 = 1$. `Buffer[1] = 2` $\implies \mathbf{+2}$ (Pairs with Node 1, Node 4: paths $9 \leftrightarrow 5 \leftrightarrow 2 \leftrightarrow 1$, $9 \leftrightarrow 5 \leftrightarrow 2 \leftrightarrow 4$).
    *   Node (12), $d = 3$: Needed $= 3 - 3 = 0$. `Buffer[0] = 1` $\implies \mathbf{+1}$ (Path: $12 \leftrightarrow 9 \leftrightarrow 5 \leftrightarrow 2$, length 3).
*   Total paths passing through Centroid (2) $= 4 + 6 = \mathbf{10}$.
*   **Rollback Phase:**
    *   Reset `Buffer[0] = 0, Buffer[1] = 0, Buffer[2] = 0, Buffer[3] = 0`.
    *   Total cleanup operations: 4 operations. Notice that we **never** traversed the 14 slots of the full array!

Every single path of length 3 crossing centroid (2) was counted with **zero duplicates**, and **no intra-component illegal backtracking paths** were ever formed!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 [Codeforces 321C] Ciel the Commander

#### Problem Formulation
Fox Ciel is commanding an army with $N$ officers located in a tree network of $N$ cities ($1 \le N \le 10^5$).
Each officer must be assigned a rank from `'A'` to `'Z'`. Rank `'A'` is the highest rank, followed by `'B'`, `'C'`, down to `'Z'`.
**Constraint:** For any two distinct officers $u$ and $v$ assigned the **exact same rank**, the simple path between them in the tree must contain at least one officer with a **strictly higher rank** (a lexicographically smaller letter).
Determine whether a valid rank assignment exists, and output the rank of each officer.

```
                         RANK HIERARCHY AS A CENTROID TREE
  
       Centroid Level 0 ──────────────► Rank 'A' (Global Centroid)
                                              │
                    ┌─────────────────────────┴─────────────────────────┐
                    ▼                                                   ▼
       Centroid Level 1 ────────► Rank 'B'                 Rank 'B' ◄──────── Centroid Level 1
                    │                                                   │
             ┌──────┴──────┐                                     ┌──────┴──────┐
             ▼             ▼                                     ▼             ▼
       Centroid Level 2 (Rank 'C')                         Centroid Level 2 (Rank 'C')
       
       • Invariant: Any path between two Rank 'B' vertices passes through LCA_C(u, v) = Rank 'A'!
       • Since Centroid Tree depth <= floor(log2 100,000) + 1 = 17 <= 26, the 26 English
         alphabet ranks 'A' through 'Z' are guaranteed to suffice for any tree up to N = 10^5!
```

#### Algorithmic Invariants & Proof of Feasibility
1.  **Direct Mapping to Centroid Tree Levels:**
    Assign rank `'A' + level` to each vertex, where `level` is the depth of the vertex in the Centroid Tree.
    *   Root centroid $C_{\text{root}} \implies \text{Rank } 'A'$
    *   Level 1 centroids $\implies \text{Rank } 'B'$
    *   Level 2 centroids $\implies \text{Rank } 'C'$
2.  **Correctness Proof:**
    Let $u$ and $v$ be two distinct vertices assigned the same rank $R$.
    Because rank corresponds to depth in the Centroid Tree, $u$ and $v$ lie at the exact same level $L$:
    $$\text{level}[u] = \text{level}[v] = L$$
    By the **Centroid Path Property**, the simple path between $u$ and $v$ in $T$ passes through their lowest common ancestor in the Centroid Tree:
    $$C = \text{LCA}_{\mathcal{T}_C}(u, v)$$
    Because $u \neq v$ and both are at level $L$, their common ancestor $C$ must be a strict ancestor in the Centroid Tree.
    Therefore, the level of $C$ is strictly smaller:
    $$\text{level}[C] < L$$
    In our assignment, a smaller level corresponds to a lexicographically smaller character (a strictly higher rank).
    Thus, $C$ lies on the simple path between $u$ and $v$ and possesses a strictly higher rank than $R$. The condition is unconditionally satisfied!
3.  **Depth Feasibility:**
    For $N = 10^5$:
    $$\text{MaxDepth} \le \lfloor \log_2 100,000 \rfloor + 1 = 16 + 1 = 17$$
    Since $17 \le 26$ (the number of letters in the English alphabet), an assignment is **always** possible for every valid tree of size $N \le 10^5$. A "Impossible!" result can never occur!

#### Production-Level C# Implementation

```csharp
using System;
using System.IO;

namespace PracticeProblems
{
    public static class CielTheCommanderSolver
    {
        private const int MaxN = 100005;
        private static int[] _head = new int[MaxN];
        private static int[] _to = new int[2 * MaxN];
        private static int[] _next = new int[2 * MaxN];
        private static int _edgeCount;

        private static int[] _sz = new int[MaxN];
        private static bool[] _removed = new bool[MaxN];
        private static char[] _rank = new char[MaxN];

        public static void Solve(TextReader reader, TextWriter writer)
        {
            string line = reader.ReadLine();
            if (string.IsNullOrWhiteSpace(line)) return;
            int n = int.Parse(line.Trim());

            Array.Fill(_head, 0, n + 1, -1);
            _edgeCount = 0;

            for (int i = 0; i < n - 1; i++)
            {
                var parts = reader.ReadLine().Trim().Split(' ');
                int u = int.Parse(parts[0]);
                int v = int.Parse(parts[1]);
                AddEdge(u, v);
            }

            Array.Fill(_removed, 0, n + 1, false);
            Decompose(1, 0);

            // Output ranks
            for (int i = 1; i <= n; i++)
            {
                writer.Write(_rank[i]);
                if (i < n) writer.Write(' ');
            }
            writer.WriteLine();
        }

        private static void AddEdge(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;

            _to[_edgeCount] = u;
            _next[_edgeCount] = _head[v];
            _head[v] = _edgeCount++;
        }

        private static void Decompose(int entryNode, int level)
        {
            int totalSize = GetSubtreeSizes(entryNode, 0);
            int centroid = FindCentroid(entryNode, 0, totalSize);

            _rank[centroid] = (char)('A' + level);
            _removed[centroid] = true;

            for (int e = _head[centroid]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (!_removed[v])
                {
                    Decompose(v, level + 1);
                }
            }
        }

        private static int GetSubtreeSizes(int u, int p)
        {
            _sz[u] = 1;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    _sz[u] += GetSubtreeSizes(v, u);
                }
            }
            return _sz[u];
        }

        private static int FindCentroid(int u, int p, int total)
        {
            int half = total / 2;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    if (_sz[v] > half)
                    {
                        return FindCentroid(v, u, total);
                    }
                }
            }
            return u;
        }
    }
}
```

#### Complexity Analysis
*   **Time Complexity:** $\mathcal{O}(N \log N)$ strictly. The centroid decomposition traverses each level in $\mathcal{O}(N)$, and the centroid tree depth is bounded by $\lfloor \log_2 N \rfloor + 1 \le 17$.
*   **Space Complexity:** $\mathcal{O}(N)$ strictly. Uses flat pre-allocated arrays of size $N$ for graph representation and size tracking. Zero dynamic heap memory is allocated during decomposition.

---

### 5.2 [CSES] Fixed-Length Paths I

#### Problem Formulation
Given an unrooted tree of $N$ nodes ($1 \le N \le 2 \cdot 10^5$) and an integer $K$ ($1 \le K \le N$), calculate the number of distinct simple paths that consist of **exactly $K$ edges**.

#### Algorithmic Invariants & Proof of Strategy
1.  **Decomposition at Centroid $C$:**
    Any simple path of length $K$ in $T$ either:
    *   Passes through $C$ (or starts/ends at $C$).
    *   Lies entirely within one of the components formed by removing $C$.
2.  **Sequential Subtree Accumulation:**
    To count paths passing through $C$ without double counting or forming invalid intra-component walks:
    *   Maintain a global frequency array `_countBuffer[d]` storing the count of vertices at distance $d$ from $C$ in previously visited subtrees.
    *   Initialize `_countBuffer[0] = 1` representing centroid $C$.
    *   For each adjacent branch $v \in N(C)$:
        *   Traverse the subtree rooted at $v$ to collect node depths up to $K$.
        *   For each node at depth $d$, add `_countBuffer[K - d]` to the global answer.
        *   Add all node depths from this subtree into `_countBuffer`.
3.  **Strict $\mathcal{O}(M)$ Rollback Invariant:**
    To prevent $\mathcal{O}(N)$ overhead per recursive centroid step, record the maximum depth reached in a variable `maxDepth` and reset only indices `0` through `maxDepth` in `_countBuffer`.

#### Production-Level C# Implementation

```csharp
using System;
using System.IO;

namespace PracticeProblems
{
    public static class FixedLengthPathsSolver
    {
        private const int MaxN = 200005;
        private static int[] _head = new int[MaxN];
        private static int[] _to = new int[2 * MaxN];
        private static int[] _next = new int[2 * MaxN];
        private static int _edgeCount;

        private static int[] _sz = new int[MaxN];
        private static bool[] _removed = new bool[MaxN];
        private static int[] _depthCount = new int[MaxN];

        private static long _totalMatchingPaths;
        private static int _targetK;
        private static int _maxDepthSeen;

        public static void Solve(TextReader reader, TextWriter writer)
        {
            string line = reader.ReadLine();
            if (string.IsNullOrWhiteSpace(line)) return;
            var parts = line.Trim().Split(' ');
            int n = int.Parse(parts[0]);
            _targetK = int.Parse(parts[1]);

            Array.Fill(_head, 0, n + 1, -1);
            _edgeCount = 0;

            for (int i = 0; i < n - 1; i++)
            {
                var edgeParts = reader.ReadLine().Trim().Split(' ');
                int u = int.Parse(edgeParts[0]);
                int v = int.Parse(edgeParts[1]);
                AddEdge(u, v);
            }

            Array.Fill(_removed, 0, n + 1, false);
            _totalMatchingPaths = 0;

            Decompose(1);

            writer.WriteLine(_totalMatchingPaths);
        }

        private static void AddEdge(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;

            _to[_edgeCount] = u;
            _next[_edgeCount] = _head[v];
            _head[v] = _edgeCount++;
        }

        private static void Decompose(int entryNode)
        {
            int totalSize = ComputeSubtreeSizes(entryNode, 0);
            int centroid = FindCentroid(entryNode, 0, totalSize);
            _removed[centroid] = true;

            // Initialize frequency array for centroid C
            _depthCount[0] = 1;
            _maxDepthSeen = 0;

            for (int e = _head[centroid]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (!_removed[v])
                {
                    // Phase 1: Query matching pairs from previously processed subtrees
                    QuerySubtreeDepths(v, centroid, 1);
                    // Phase 2: Insert current subtree depths into frequency buffer
                    UpdateSubtreeDepths(v, centroid, 1);
                }
            }

            // Phase 3: Rollback modified buffer cells in O(maxDepth) time
            for (int d = 0; d <= _maxDepthSeen; d++)
            {
                _depthCount[d] = 0;
            }

            // Recurse into child components
            for (int e = _head[centroid]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (!_removed[v])
                {
                    Decompose(v);
                }
            }
        }

        private static int ComputeSubtreeSizes(int u, int p)
        {
            _sz[u] = 1;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    _sz[u] += ComputeSubtreeSizes(v, u);
                }
            }
            return _sz[u];
        }

        private static int FindCentroid(int u, int p, int total)
        {
            int half = total / 2;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    if (_sz[v] > half)
                    {
                        return FindCentroid(v, u, total);
                    }
                }
            }
            return u;
        }

        private static void QuerySubtreeDepths(int u, int p, int depth)
        {
            if (depth > _targetK) return;

            int needed = _targetK - depth;
            if (needed >= 0)
            {
                _totalMatchingPaths += _depthCount[needed];
            }

            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    QuerySubtreeDepths(v, u, depth + 1);
                }
            }
        }

        private static void UpdateSubtreeDepths(int u, int p, int depth)
        {
            if (depth > _targetK) return;

            _depthCount[depth]++;
            if (depth > _maxDepthSeen)
            {
                _maxDepthSeen = depth;
            }

            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    UpdateSubtreeDepths(v, u, depth + 1);
                }
            }
        }
    }
}
```

#### Complexity Analysis
*   **Time Complexity:** $\mathcal{O}(N \log N)$ strictly. Across all $\lfloor \log_2 N \rfloor + 1$ levels of the centroid decomposition, every vertex participates in at most two DFS sweeps (query and insert) per level. Cleanup is bounded by $\mathcal{O}(\text{component size})$, preventing quadratic degradation.
*   **Space Complexity:** $\mathcal{O}(N)$ strictly. Uses 1D arrays of size $N$ for depth buffers and graph representation.

---

### 5.3 [Codeforces 342E / SPOJ QTREE5] Dynamic Nearest Marked Node

#### Problem Formulation
Given a tree of $N$ nodes ($1 \le N \le 10^5$), each node is initially colored white (or unmarked), except for node 1 which is marked.
Process $M$ operations ($1 \le M \le 10^5$) of two types:
*   `1 u`: Mark node $u$ (color it red / active).
*   `2 u`: Query the minimum distance from node $u$ to any currently marked node in the tree.

#### Algorithmic Invariants & Proof of Strategy
1.  **Centroid Tree Ancestor Routing:**
    Let $m^*$ be the closest marked node to query node $u$.
    By the **Centroid Path Property**, the unique simple path between $u$ and $m^*$ in $T$ passes through their Lowest Common Ancestor in the Centroid Tree:
    $$A = \text{LCA}_{\mathcal{T}_C}(u, m^*)$$
    Because $A$ is an ancestor of $u$ in the Centroid Tree, $A \in \text{Ancestors}_{\mathcal{T}_C}(u)$.
    Therefore:
    $$\text{dist}_T(u, m^*) = \text{dist}_T(u, A) + \text{dist}_T(A, m^*)$$
2.  **Per-Centroid Best Tracker:**
    For each centroid node $C$, maintain:
    $$\text{best}[C] = \min_{m \in \text{MarkedNodes in } C\text{'s centroid subtree}} \text{dist}_T(C, m)$$
3.  **Logarithmic Updates and Queries:**
    *   **Update ($u$):** Ascend the $\le \lfloor \log_2 N \rfloor + 1$ centroid ancestors $A$ of $u$. Update $\text{best}[A] = \min(\text{best}[A], \text{dist}_T(A, u))$.
    *   **Query ($u$):** Ascend all centroid ancestors $A$ of $u$. The global minimum is:
        $$\text{Ans}(u) = \min_{A \in \text{Ancestors}(u)} \left( \text{dist}_T(u, A) + \text{best}[A] \right)$$
    *   Because each vertex has at most $\lfloor \log_2 N \rfloor + 1 \le 17$ ancestors, updates and queries take at most 17 operations!

#### Production-Level C# Implementation

```csharp
using System;
using System.IO;

namespace PracticeProblems
{
    public static class DynamicNearestMarkedSolver
    {
        private const int MaxN = 100005;
        private const int MaxLevels = 20;

        private static int[] _head = new int[MaxN];
        private static int[] _to = new int[2 * MaxN];
        private static int[] _next = new int[2 * MaxN];
        private static int _edgeCount;

        private static int[] _sz = new int[MaxN];
        private static bool[] _removed = new bool[MaxN];
        private static int[] _centroidParent = new int[MaxN];
        private static int[] _centroidLevel = new int[MaxN];
        private static int[,] _distToCentroid = new int[MaxLevels, MaxN];
        private static int[] _bestDistInCentroidSubtree = new int[MaxN];

        public static void Solve(TextReader reader, TextWriter writer)
        {
            string line = reader.ReadLine();
            if (string.IsNullOrWhiteSpace(line)) return;
            var parts = line.Trim().Split(' ');
            int n = int.Parse(parts[0]);
            int m = int.Parse(parts[1]);

            Array.Fill(_head, 0, n + 1, -1);
            _edgeCount = 0;

            for (int i = 0; i < n - 1; i++)
            {
                var edgeParts = reader.ReadLine().Trim().Split(' ');
                int u = int.Parse(edgeParts[0]);
                int v = int.Parse(edgeParts[1]);
                AddEdge(u, v);
            }

            Array.Fill(_removed, 0, n + 1, false);
            Array.Fill(_bestDistInCentroidSubtree, 0, n + 1, int.MaxValue / 2);

            Decompose(1, 0, 0);

            // Initially node 1 is marked
            UpdateMark(1);

            for (int q = 0; q < m; q++)
            {
                var qParts = reader.ReadLine().Trim().Split(' ');
                int type = int.Parse(qParts[0]);
                int v = int.Parse(qParts[1]);

                if (type == 1)
                {
                    UpdateMark(v);
                }
                else
                {
                    writer.WriteLine(QueryNearest(v));
                }
            }
        }

        private static void AddEdge(int u, int v)
        {
            _to[_edgeCount] = v;
            _next[_edgeCount] = _head[u];
            _head[u] = _edgeCount++;

            _to[_edgeCount] = u;
            _next[_edgeCount] = _head[v];
            _head[v] = _edgeCount++;
        }

        private static void Decompose(int entryNode, int parentCentroid, int level)
        {
            int totalSize = ComputeSubtreeSizes(entryNode, 0);
            int centroid = FindCentroid(entryNode, 0, totalSize);

            _centroidParent[centroid] = parentCentroid;
            _centroidLevel[centroid] = level;

            ComputeDistances(centroid, 0, 0, level);

            _removed[centroid] = true;

            for (int e = _head[centroid]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (!_removed[v])
                {
                    Decompose(v, centroid, level + 1);
                }
            }
        }

        private static int ComputeSubtreeSizes(int u, int p)
        {
            _sz[u] = 1;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    _sz[u] += ComputeSubtreeSizes(v, u);
                }
            }
            return _sz[u];
        }

        private static int FindCentroid(int u, int p, int total)
        {
            int half = total / 2;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    if (_sz[v] > half)
                    {
                        return FindCentroid(v, u, total);
                    }
                }
            }
            return u;
        }

        private static void ComputeDistances(int u, int p, int dist, int level)
        {
            _distToCentroid[level, u] = dist;
            for (int e = _head[u]; e != -1; e = _next[e])
            {
                int v = _to[e];
                if (v != p && !_removed[v])
                {
                    ComputeDistances(v, u, dist + 1, level);
                }
            }
        }

        private static void UpdateMark(int u)
        {
            int curr = u;
            while (curr != 0)
            {
                int lvl = _centroidLevel[curr];
                int dist = _distToCentroid[lvl, u];
                if (dist < _bestDistInCentroidSubtree[curr])
                {
                    _bestDistInCentroidSubtree[curr] = dist;
                }
                curr = _centroidParent[curr];
            }
        }

        private static int QueryNearest(int u)
        {
            int best = int.MaxValue / 2;
            int curr = u;
            while (curr != 0)
            {
                int lvl = _centroidLevel[curr];
                int distToCurr = _distToCentroid[lvl, u];
                int candidate = distToCurr + _bestDistInCentroidSubtree[curr];
                if (candidate < best)
                {
                    best = candidate;
                }
                curr = _centroidParent[curr];
            }
            return best;
        }
    }
}
```

#### Complexity Analysis
*   **Time Complexity:**
    *   Preprocessing (Centroid Decomposition + Ancestor Distances): $\mathcal{O}(N \log N)$ strictly.
    *   Update Operation: $\mathcal{O}(\log N)$ strictly (at most 17 loop iterations).
    *   Query Operation: $\mathcal{O}(\log N)$ strictly (at most 17 loop iterations).
    *   Total runtime for $M$ operations: $\mathcal{O}((N + M) \log N)$.
*   **Space Complexity:** $\mathcal{O}(N \log N)$ strictly for the distance matrix `_distToCentroid[20, N]`, which consumes less than $8\text{ MB}$ of memory.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

```
                  DISTRIBUTED SYSTEMS TOPOLOGY & ROUTING FABRIC
  
       Enterprise Core Router (Centroid Level 0) ── Minimax Latency Backbone Hub
                          │
          ┌───────────────┴───────────────┐
          ▼                               ▼
    Regional Gateway Alpha          Regional Gateway Beta (Centroid Level 1)
    (Subtree Size <= N/2)           (Subtree Size <= N/2)
          │                               │
    ┌─────┴─────┐                   ┌─────┴─────┐
    ▼           ▼                   ▼           ▼
  Rack Hub 1  Rack Hub 2          Rack Hub 3  Rack Hub 4 (Centroid Level 2)
  (Size <= N/4)                   (Size <= N/4)
```

#### 1. Telecommunication Backbone Hub Placement & Minimax Latency Routing
*   **Problem:** In wide-area telecommunication backbones (optical fiber tree topologies) or power distribution grids, placement of core routing engines or regional telemetry collectors must minimize the worst-case propagation delay to all endpoint nodes.
*   **System Architecture:** The tree centroid minimizes the maximum component size and provides the minimax distance bounds in unweighted graphs. Furthermore, organizing WAN routers into a Centroid Tree hierarchy establishes bounded $\mathcal{O}(\log N)$ inter-regional hop routing tables, guaranteeing that packet latency across arbitrary client endpoints never exceeds $2 \cdot \text{Height} \approx 2 \log_2 N$ router hops.

#### 2. Genomic Phylogenetic Tree Distance Analysis & Evolutionary Divergence
*   **Problem:** Bioinformatic pipelines comparing whole-genome sequences across millions of taxa organize evolutionary relationships into hierarchical phylogenetic trees ($N \ge 10^6$ species). Calculating pairwise genetic divergence distances between newly sequenced viral mutations and known reference strains across massive trees causes severe computational bottlenecks if solved naively ($\mathcal{O}(N^2)$).
*   **System Architecture:** Centroid Decomposition precomputes an ancestor distance matrix across only $\approx 20$ levels. Querying the divergence between any strain and any cluster centroid executes in $\mathcal{O}(1)$, and locating the nearest marked reference strain executes in $\mathcal{O}(\log N)$ time, enabling real-time pathogen classification during pandemic outbreaks.

#### 3. Distributed Microservice Cluster Topologies & Failover Routing
*   **Problem:** High-availability microservice fabrics operating in hierarchical multi-datacenter, multi-rack environments require dynamic discovery of the nearest active replica when nodes fail or undergo maintenance.
*   **System Architecture:** Centroid trees represent failure domains (Datacenter $\to$ Availability Zone $\to$ Server Rack $\to$ Host Node). When a service instance crashes or recovers, `UpdateMark` propagates the state change across at most 16 ancestor failure domains in sub-microsecond time. Clients querying `QueryNearestMarked` locate the closest healthy service replica with minimal network hop latency.

---

### 6.2 Systematic Trade-Off Comparison Matrix

| Algorithmic Paradigm | Preprocessing Time | Auxiliary Space | Path Query Complexity | Path Update / Mutation Complexity | Dynamic Edge/Weight Mutation | Dynamic Tree Topology (Link/Cut) | Cache Locality & Memory Layout | Optimal Problem Archetypes |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Centroid Decomposition** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N \log N)$ (or $\mathcal{O}(N)$) | $\mathcal{O}(\log N)$ to $\mathcal{O}(\log^2 N)$ | $\mathcal{O}(\log N)$ to $\mathcal{O}(\log^2 N)$ (vertex marks) | Impractical (requires full C-Tree rebuild) | Unsupported ($\mathcal{O}(N \log N)$ rebuild) | Excellent (flat array traversal, bounded stack depth) | Global path length counting; nearest marked node queries; path property divide-and-conquer. |
| **Heavy-Light Decomposition (HLD)** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | $\mathcal{O}(\log^2 N)$ (Segment Tree) | $\mathcal{O}(\log^2 N)$ (arbitrary path range updates) | Excellent ($\mathcal{O}(\log^2 N)$ via Segment Tree) | Unsupported ($\mathcal{O}(N)$ rebuild) | Outstanding (heavy chains mapped to contiguous 1D segment tree intervals) | Arbitrary path range updates and range aggregations (e.g., path sum, path max, edge color flips). |
| **Binary Lifting (Ancestry Doubling)** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N \log N)$ | $\mathcal{O}(\log N)$ (LCA / path aggregate) | Infeasible on paths ($\mathcal{O}(N)$ propagation) | Poor (requires partial table recomputation) | Unsupported | Moderate (pointer chasing through $2^k$ ancestor jumps) | Static LCA queries, ancestor jumps, static path min/max without dynamic updates. |
| **DSU on Tree (Sack / Small-to-Large)** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Offline only ($\mathcal{O}(1)$ post-visit) | Unsupported (offline traversal only) | Unsupported (offline) | Unsupported | Good (depth-first traversal with heavy child preservation) | Subtree frequency queries (e.g., distinct colors in subtree, subtree value frequencies). |
| **Link-Cut Tree (Splay Decomposed)** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | $\mathcal{O}(\log N)$ amortized | $\mathcal{O}(\log N)$ amortized | Outstanding ($\mathcal{O}(\log N)$ amortized) | Native support ($\mathcal{O}(\log N)$ Link & Cut) | Poor (splay rotations induce pointer manipulation and cache invalidations) | Fully dynamic forest topology; online edge insertions/deletions; dynamic connectivity. |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"Centroid Decomposition is a tree divide-and-conquer strategy that partitions an unrooted tree of $N$ vertices into a balanced hierarchy of subproblems with height strictly bounded by $\lfloor \log_2 N \rfloor + 1$.*
> 
> *A tree centroid is a vertex whose removal leaves no connected component larger than $\lfloor N / 2 \rfloor$. By Camille Jordan's 1869 theorem, every tree contains at least one centroid, discovered in linear $\mathcal{O}(N)$ time by computing subtree sizes and greedily descending into any child branch whose size exceeds $N / 2$.*
> 
> *The foundational invariant is the Centroid Path Property: every simple path between two vertices $u$ and $v$ passes through their Lowest Common Ancestor in the Centroid Tree: $C = \text{LCA}_{C\text{-Tree}}(u, v)$. This decouples any arbitrary path query into two radial sub-paths emanating from $C$.*
> 
> *By aggregating paths at each centroid using sequential subtree accumulation and linear rollback stacks, we count paths of length $K$ in $\mathcal{O}(N \log N)$ total time and answer dynamic nearest marked vertex queries in $\mathcal{O}(\log^2 N)$ time, completely eliminating quadratic latency while preserving zero heap allocations on hot paths."*

---

### 7.2 Spaced Repetition Flashcards (Q&A Format)

#### Card 1: Centroid Formal Definition
*   **Question:** What is the formal definition of a tree centroid?
*   **Answer:** For an unrooted tree $T = (V, E)$ with $|V| = N$, a vertex $C \in V$ is a centroid if and only if removing $C$ breaks $T$ into a forest of connected components where each component contains at most $\lfloor N / 2 \rfloor$ vertices.

#### Card 2: Jordan's Centroid Theorem & Multiplicity
*   **Question:** What does Camille Jordan's 1869 theorem state regarding the existence and number of centroids in a tree?
*   **Answer:** Every tree has either exactly one centroid, or exactly two centroids. If two centroids exist, they are directly adjacent, $N$ is even, and the edge between them splits the tree into two equal components of size $N / 2$.

#### Card 3: Linear Centroid Discovery Algorithm
*   **Question:** How is a centroid found in linear $\mathcal{O}(M)$ time in a tree component of size $M$?
*   **Answer:** Perform a post-order DFS to compute subtree sizes `sz[u]`. Start at an arbitrary root. Greedily descend into any child $v$ satisfying `sz[v] > M / 2`. Because at most one child can satisfy this, the descent path is unique. The first node encountered with no child exceeding $M / 2$ is guaranteed to be a centroid.

#### Card 4: Centroid Tree Depth Bound
*   **Question:** What is the maximum height of a Centroid Tree on $N$ vertices, and why?
*   **Answer:** $\text{Height} \le \lfloor \log_2 N \rfloor$ (depth $\le \lfloor \log_2 N \rfloor + 1$). At each level of decomposition, removing the centroid guarantees that every resulting component has size $\le \lfloor M / 2 \rfloor$. The component size strictly halves at each step, so recursion terminates in at most $\lfloor \log_2 N \rfloor + 1$ levels.

#### Card 5: The Centroid Path Property
*   **Question:** Why does every simple path between vertices $u$ and $v$ pass through $\text{LCA}_{C\text{-Tree}}(u, v)$?
*   **Answer:** In the Centroid Tree, $C = \text{LCA}_{C\text{-Tree}}(u, v)$ is the first centroid in the recursive decomposition that separates $u$ and $v$ into different components (or is identical to $u$ or $v$). Because $C$ is the cut vertex that isolated the components containing $u$ and $v$, the simple path in the original tree must traverse $C$.

#### Card 6: Additive Distance Decomposition
*   **Question:** How does the Centroid Path Property simplify tree distance calculations?
*   **Answer:** $\text{dist}_T(u, v) = \text{dist}_T(u, C) + \text{dist}_T(C, v)$ where $C = \text{LCA}_{C\text{-Tree}}(u, v)$. This decomposes an arbitrary path into two independent radial distances measured directly from the separator vertex $C$.

#### Card 7: Preventing Intra-Component Duplicate Paths
*   **Question:** During centroid path divide-and-conquer, how do we prevent counting invalid paths between two vertices in the same child subtree?
*   **Answer:** Process child subtrees sequentially. For the current subtree $T_i$, query matching distances against a global frequency buffer populated only by previously processed subtrees $T_1 \dots T_{i-1}$ and $C$. After querying, insert $T_i$'s depths into the buffer. This ensures nodes in the same subtree never see each other in the buffer.

#### Card 8: Linear Rollback Protocol
*   **Question:** Why is clearing the distance buffer with `Array.Clear` an anti-pattern, and what is the optimal solution?
*   **Answer:** Clearing the full buffer of size $N$ at every recursive step takes $\mathcal{O}(N)$ per centroid, leading to $N \times \mathcal{O}(N) = \mathcal{O}(N^2)$ worst-case time. The optimal solution records touched depths in a rollback stack or tracks `maxDepthSeen` and resets only those modified slots, guaranteeing $\mathcal{O}(|V(C)|)$ cleanup time and preserving $\mathcal{O}(N \log N)$ total time.

#### Card 9: Dynamic Nearest Marked Vertex Mechanism
*   **Question:** How are dynamic nearest marked vertex queries answered in $\mathcal{O}(\log^2 N)$ time?
*   **Answer:** For each centroid node, maintain a priority queue of marked nodes in its centroid subtree. When vertex $v$ is marked, ascend all $\le 18$ centroid ancestors of $v$ and insert $( \text{dist}(v, A), v )$. When querying node $u$, evaluate $\min_{A \in \text{Anc}(u)} (\text{dist}(u, A) + \text{best}[A])$. Precomputed ancestor distances eliminate LCA calls, yielding $\mathcal{O}(\log^2 N)$ updates and queries.

#### Card 10: Comparison: Centroid Decomposition vs Heavy-Light Decomposition
*   **Question:** When must you choose Heavy-Light Decomposition over Centroid Decomposition?
*   **Answer:** Choose HLD when queries involve arbitrary modifications or aggregations along specific paths (e.g., add $+X$ to all edges on the path from $u$ to $v$, query maximum edge weight). HLD preserves path adjacency in 1D segment trees. Centroid Tree edges do not correspond to original tree edges, making path range updates unfeasible.

#### Card 11: Hardware Cache Friendliness
*   **Question:** Why does a Forward-Star CSR representation vastly outperform pointer-based `Node` objects on modern hardware?
*   **Answer:** Forward-star stores edges in contiguous 32-bit arrays (`_to`, `_next`), packing 16 edge records into a single 64-byte L1 CPU cache line. Pointer-based `Node` objects incur 24-byte CLR object headers, 8-byte reference pointers, memory fragmentation, and GC tracing overhead, thrashing CPU caches and stalling execution pipelines.

#### Card 12: Centroid Decomposition vs DSU on Tree
*   **Question:** What is the primary operational difference between Centroid Decomposition and DSU on Tree (Sack)?
*   **Answer:** DSU on Tree is an offline technique designed exclusively for **subtree queries** (aggregating data in subtrees rooted at $u$). Centroid Decomposition is a divide-and-conquer framework designed for **path queries** and global distance metrics spanning across different subtrees.

---

### 7.3 Daily Verification Checklist

- [ ] **Jordan's Centroid Theorem Proof:** Can you derive why every tree has either 1 centroid, or 2 adjacent centroids, using potential function descent?
- [ ] **Linear Discovery Invariant:** Can you explain why descending into the unique child with $sz[v] > M / 2$ guarantees finding a centroid in $\mathcal{O}(M)$ time?
- [ ] **Centroid Tree Depth Bound:** Can you prove by mathematical induction that $\text{Height} \le \lfloor \log_2 N \rfloor + 1$?
- [ ] **Centroid Path Invariant:** Can you prove why every simple path $u \rightsquigarrow v$ must pass through $\text{LCA}_{C\text{-Tree}}(u, v)$?
- [ ] **Sequential Subtree Aggregation:** Can you explain why querying before inserting prevents intra-component illegal backtracking paths?
- [ ] **Rollback Invariant:** Does your implementation reset only touched buffer indices in $\mathcal{O}(|T_i|)$ to avoid quadratic $\mathcal{O}(N^2)$ cleanup loops?
- [ ] **Flat Memory Architecture:** Are edges stored in flat forward-star arrays (`_head`, `_to`, `_next`) to maximize 64-byte L1 cache line density?
- [ ] **Zero Heap Allocations on Hot Paths:** Does your path query kernel run with zero object allocations, zero LINQ calls, and zero GC pressure?
- [ ] **Dynamic Mark Ancestor Routing:** Can you explain how maintaining local heaps at each centroid ancestor enables $\mathcal{O}(\log^2 N)$ nearest marked vertex queries?
- [ ] **Defensive Boundary Testing:** Has the container been validated against single-node trees, star graphs, line graphs, and random trees against brute-force BFS?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 389 (Week 56)` |
| **Title** | Week 56 — Day 389: Centroid Decomposition & Tree Path Divide-and-Conquer |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 56 Tree Decompositions Dynamic Trees |
| **Direct Prerequisite** | [day-388-heavy-light-decomposition-hld-segment-tree](day-388-heavy-light-decomposition-hld-segment-tree.md) |
| **Primary Concrete Artifacts** | `CentroidDecompositionEngine`, `CielTheCommanderSolver`, `FixedLengthPathsSolver`, `DynamicNearestMarkedSolver` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `CentroidDecompositionEngine`, `CielTheCommanderSolver`, `FixedLengthPathsSolver`, `DynamicNearestMarkedSolver`.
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
| **Baseline Comparison** | Benchmark custom `CentroidDecompositionEngine`, `CielTheCommanderSolver`, `FixedLengthPathsSolver`, `DynamicNearestMarkedSolver` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
