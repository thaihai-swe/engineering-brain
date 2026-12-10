# 📘 MASTER STUDY PLAN: WEEKS 24–26 — ADVANCED GRAPH ALGORITHMS (Days 162 to 182)

> **Goal:** Master advanced weighted graph algorithms, disjoint set partitions, greedy edge relaxations, dynamic programming on graphs, structural network criticality, and heuristic pathfinding. Master Disjoint Set Union (DSU / Union-Find) with path compression and union by rank ($O(\alpha(N))$), Minimum Spanning Trees (Kruskal $O(E \log E)$, Prim $O((V+E) \log V)$), Single-Source Shortest Paths (Dijkstra $O((V+E) \log V)$, Bellman-Ford $O(V \cdot E)$, SPFA), All-Pairs Shortest Paths (Floyd-Warshall $O(V^3)$, Johnson's reweighting $O(V \cdot E \log V)$), Tarjan's bridges and articulation points ($O(V+E)$), A* heuristic search, and Bidirectional Dijkstra.
> **Target Track:** Big Tech Interview Prep (Senior / Staff Software Engineer, C# / .NET CLR & Systems Architecture)
> **Daily Commitment:** ~90–120 minutes per day (21 Days total: Day 162 to Day 182)

---

## 🧭 The 5W1H Master Pedagogical Framework

Every daily session and data structure in this study plan is mastered across all six dimensions of the **5W1H Framework**:
1. **WHO:**
   - *The Candidate:* Articulating greedy choice proofs, cut properties, and edge relaxation invariants in crisp 20–30s verbal scripts.
   - *The Interviewer:* Evaluating asymptotic derivations ($O(\alpha(N))$ vs $O(\log N)$, $O((V+E)\log V)$ vs $O(VE)$), edge case handling (negative cycles, disconnected components, zero-weight cycles), and choice of priority queue.
   - *The CLR Runtime / Hardware:* Memory locality (flat parent arrays vs pointer trees), 64-byte CPU cache lines, heap allocations in C# `PriorityQueue<TElement, TPriority>`, and lazy deletion memory overhead.
2. **WHAT:**
   - Abstract Data Type (ADT) contracts: Disjoint Set Union (`Find`, `Union`), Shortest Path Tree, Minimum Spanning Tree, Biconnected Components.
   - Structural invariants: Cut Property, Cycle Property, Triangle Inequality relaxation ($dist[v] \le dist[u] + w(u, v)$), Bellman-Ford $(V-1)$-hop bound, Ackermann inverse growth.
   - Misconception check: Why negative edges break Dijkstra; why Prim beats Kruskal on dense graphs; why DSU alone cannot find shortest paths.
3. **WHEN:**
   - **When to Choose:** Problem pattern triggers ("minimum cost to connect all nodes", "cheapest route with positive weights", "currency arbitrage / negative cycle", "critical connection / single point of failure", "heuristic grid navigation").
   - **When to Avoid / Failure Modes:** Using Dijkstra on negative edge weights (fails!); using Bellman-Ford on dense graphs without negative edges (wastes $O(VE)$ time); using Floyd-Warshall when $V > 500$ (triggers $O(V^3)$ TLE).
4. **WHERE:**
   - **Physical Memory:** Flat 1D primitive arrays (`parent[]`, `rank[]`, `dist[]`) maximizing CPU cache prefetching; contiguous adjacency lists vs CSR format; explicit min-heaps in managed memory.
   - **Production Systems Design:** BGP Internet routing protocols, Google Maps / Waze GPS road navigation, power grid cabling minimization, distributed network failure isolation, compiler register coalescing.
5. **WHY:**
   - Core motivation: Solving global optimization problems on networks where edges carry scalar costs, latencies, capacities, or constraints.
   - Complexity derivations: Proving why path compression plus rank bounding yields the ultra-slow-growing Inverse Ackermann bound $\alpha(N) \le 4$.
6. **HOW:**
   - Operations cost model (Amortized $O(\alpha(N))$ DSU, $O((V+E)\log V)$ Dijkstra/Prim, $O(VE)$ Bellman-Ford, $O(V^3)$ Floyd-Warshall).
   - From-scratch C# containers (`DisjointSetUnion<T>`, `KruskalMstSolver`, `DijkstraShortestPath`, `BellmanFordSolver`, `FloydWarshallSolver`, `TarjanBridgeDetector`, `AStarPathfinder`).
   - State transition traces (`before -> operation -> after -> invariant preserved`).
   - 20–30 second interview verbal drill scripts.

---

## 📋 Standard 7-Section Daily Study Guide Structure

Every daily study guide file adheres strictly to these seven instructional sections:
1. `🧠 TEACH: Concept, Invariants & Memory Architecture` (5W1H Executive Architecture Blueprint + Core Operations 5-Dimension Standard)
2. `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)` *(for data_structure / algorithm topics)*
3. `🔬 ANALYZE: Mathematical & Systems Complexity` (Proofs, cache line locality, GC pressure)
4. `🎬 DEMONSTRATE: Canonical Problem Walkthroughs` (Brute force to optimal progression, visual traces)
5. `🏋️ PRACTICE: Guided Exercises & Problem Set` (2–3 targeted practice problems)
6. `🔗 CONNECT: The Pattern Decision Bridge` (Real-world systems design integration)
7. `🎯 Daily Checkpoint Questions` (Diagnostic questions to test conceptual depth)

---

## 🎙️ The 20–30 Second Interview Spoken Drill Protocol

Every daily module equips the learner with a concise verbal articulation script answering:
> *"What is this structure/algorithm, what invariant does it enforce, and why would you choose it over alternatives?"*

### 🎤 Multi-Topic Synthesis Interview Drills (Weeks 24–26 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 1: Dijkstra vs. Bellman-Ford vs. Floyd-Warshall vs. A*
- **Interviewer Trigger:** *"How do you select the appropriate shortest path algorithm for a given graph problem?"*
- **Dijkstra:** Single-source, *non-negative edge weights* ($w \ge 0$). Greedy relaxation via min-heap in $O((V + E) \log V)$. Fails if any negative edge exists.
- **Bellman-Ford:** Single-source, *arbitrary edge weights* (handles negative edges). Relaxes all $E$ edges $V-1$ times in $O(V \cdot E)$. Detects negative weight cycles on the $V$-th pass.
- **Floyd-Warshall:** All-pairs shortest paths on small/medium graphs ($V \le 400$). Dynamic programming in $O(V^3)$ time and $O(V^2)$ space. Outermost $k$-loop ensures subproblems resolve monotonically.
- **A\* Search:** Single-pair shortest path guided by an *admissible heuristic* $h(n) \le h^*(n)$. Prioritizes states by $f(n) = g(n) + h(n)$, pruning exploration toward the target in GPS and game grids.

#### Synthesis Drill 2: Kruskal's vs. Prim's MST vs. Dijkstra's Shortest Path Tree
- **Interviewer Trigger:** *"What is the difference between a Minimum Spanning Tree and a Shortest Path Tree, and how do you choose between Kruskal and Prim?"*
- **MST vs. SPT:** An MST minimizes the *total weight of all edges* connecting all vertices ($G$ is undirected). An SPT minimizes the *individual distance from a single source* to each destination. An MST edge set is rarely an SPT!
- **Kruskal's Algorithm:** Edge-centric greedy algorithm. Sorts all edges in $O(E \log E)$ and uses Disjoint Set Union (DSU) to prevent cycles. Optimal for *sparse graphs* ($|E| \ll V^2$).
- **Prim's Algorithm:** Vertex-centric greedy algorithm. Grows a single connected tree frontier using a min-heap in $O((V + E) \log V)$ (or $O(V^2)$ with flat array). Optimal for *dense graphs* ($|E| \approx V^2$).

#### Synthesis Drill 3: Disjoint Set Union (DSU) vs. BFS/DFS for Dynamic Connectivity
- **Interviewer Trigger:** *"When would you choose Disjoint Set Union over BFS/DFS to track connected components?"*
- **BFS / DFS:** Static graphs only. Traverses pre-existing edges in $\Theta(V + E)$. If edges are added dynamically one by one, re-running BFS/DFS costs $O(E \cdot (V + E)) = O(E^2)$—catastrophically slow!
- **DSU (Union-Find):** Dynamic edge stream processing. Supports online edge insertions and connectivity queries in near-instant amortized $O(\alpha(N))$ time per operation. Enables cycle detection in undirected graphs during edge streaming without graph rebuilding.

---

## 📐 5W1H Taxonomy: Advanced Graph Algorithms & Weighted Optimization

- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definitions:*
    - **Minimum Spanning Tree (MST):** A subset of edges $T \subseteq E$ in a connected, weighted, undirected graph that connects all vertices $|V|$ with exactly $|V| - 1$ edges while minimizing $\sum_{e \in T} w(e)$.
    - **Single-Source Shortest Path (SSSP):** Finding the path $P$ from source $s$ to each vertex $v$ minimizing $\sum_{e \in P} w(e)$.
    - **Disjoint Set Union (DSU):** Data structure maintaining a collection of disjoint sets supporting `Find(x)` (determine representative) and `Union(x, y)` (merge two sets).
  - *Core Invariants:*
    - **The Cut Property:** For any cut $(S, V \setminus S)$ in graph $G$, the minimum-weight edge crossing the cut belongs to some MST of $G$.
    - **The Cycle Property:** For any cycle $C$ in graph $G$, the maximum-weight edge in $C$ does not belong to any MST (assuming distinct weights).
    - **Triangle Relaxation Invariant:** For any edge $(u, v) \in E$, the shortest path distances satisfy $dist[v] \le dist[u] + w(u, v)$.
    - **Bellman-Ford Convergence:** In a graph with no negative cycles, any simple shortest path contains at most $|V| - 1$ edges. Relaxing all edges $|V| - 1$ times guarantees convergence.
  - *Misconception Check:*
    - *Misconception 1:* "Adding a constant $C$ to all edge weights allows Dijkstra to solve graphs with negative edges." **Fatal error!** Paths with more edges receive more penalties ($k \times C$), altering the relative shortest path! Use Bellman-Ford or Johnson's potentials.
    - *Misconception 2:* "The shortest path tree from source $s$ is an MST." **False!** A star graph with edge weights 10 has MST weight $10(V-1)$; a direct path might have weight 11, giving a different tree topology entirely.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Unweighted BFS only measures hop counts, failing when real-world edges have varying physical lengths, toll costs, or latencies. Advanced graph algorithms solve optimization under non-uniform edge cost fields.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* Road navigation, network cable layouts, currency exchange rate arbitrage, clustering algorithms (K-means single linkage via MST), identifying network bridges.
  - *Signal Words:* "Min cost to connect all", "cheapest flights", "network delay time", "critical connections", "minimum effort path".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Memory Models:* Primitive flat 1D arrays (`int[] parent`, `int[] rank`, `int[] dist`) for maximal CPU cache line utilization; C# `PriorityQueue<TElement, TPriority>` with min-heap ordering.
  - *Production Systems:* BGP internet routing, OSPF protocol (Dijkstra), Google Maps routing engine, financial arbitrage detectors, power grid infrastructure.
- **5. WHO (20–30s Interview Spoken Drill Script):**
  - *Spoken Script:* "For weighted network optimization, I select algorithms based on edge weights and density: for non-negative shortest paths, I use Dijkstra with a min-heap in $O((V+E)\log V)$; for negative weights or cycle detection, I employ Bellman-Ford in $O(VE)$. To build minimum spanning trees, I choose Kruskal's with DSU for sparse graphs in $O(E \log E)$, or Prim's for dense graphs in $O((V+E)\log V)$."
- **6. HOW (Operations, Implementation & State Trace):**
  - *Complexity Profile:* DSU: $\Theta(\alpha(N))$ amortized; Dijkstra: $\Theta((V+E)\log V)$; Bellman-Ford: $\Theta(VE)$; Floyd-Warshall: $\Theta(V^3)$; Tarjan Bridges: $\Theta(V+E)$.

---

## ⚖️ Architectural Comparison: Shortest Path & MST Algorithms Matrix

| Algorithm | Problem Solved | Time Complexity | Space Complexity | Negative Weights? | Graph Density Preference | Key Data Structures |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Dijkstra** | Single-Source Shortest Path | $\mathbf{\Theta((V + E) \log V)}$ | $\Theta(V)$ | ❌ Strictly No ($w \ge 0$) | Sparse & Medium ($E \ll V^2$) | Min-Heap (`PriorityQueue<T, P>`), `dist[]` |
| **Bellman-Ford** | SSSP & Negative Cycle Detection | $\mathbf{\Theta(V \cdot E)}$ | $\Theta(V)$ | ✅ Yes (Detects negative cycles) | Any (required for negative edges) | Edge List `List<(u, v, w)>`, `dist[]` |
| **SPFA** | SSSP (Heuristic Bellman-Ford) | Avg: $O(E)$, Worst: $O(VE)$ | $\Theta(V)$ | ✅ Yes | Sparse random graphs | FIFO `Queue<int>`, `inQueue[]`, `dist[]` |
| **Floyd-Warshall** | All-Pairs Shortest Path | $\mathbf{\Theta(V^3)}$ | $\Theta(V^2)$ | ✅ Yes (Detects negative cycles) | Small graphs ($V \le 400$, dense) | 2D matrix `int[V, V]` |
| **Johnson's** | All-Pairs Shortest Path | $\mathbf{O(V \cdot E \log V)}$ | $\Theta(V^2)$ | ✅ Yes (via vertex potentials) | Sparse graphs ($E \ll V^2$) | Bellman-Ford + $V \times$ Dijkstra |
| **A\* Search** | Single-Pair Shortest Path | $O(b^d)$ (Heuristic pruned) | $O(b^d)$ | ❌ Strictly No | Grid / Spatial Graphs with coordinates | Min-Heap on $f(n) = g(n) + h(n)$ |
| **Kruskal's MST** | Minimum Spanning Tree | $\mathbf{\Theta(E \log E)}$ | $\Theta(V + E)$ | ✅ Yes (handles negative weights) | **Sparse graphs** ($E \ll V^2$) | `Edge[]` sort + `DisjointSetUnion` |
| **Prim's MST** | Minimum Spanning Tree | $\mathbf{\Theta((V + E) \log V)}$ | $\Theta(V)$ | ✅ Yes (handles negative weights) | **Dense graphs** ($E \approx V^2$) | Min-Heap (`PriorityQueue<T, P>`), `inMST[]` |

---

## 📅 The 3-Week / 21-Day Execution Roadmap (Days 162 to 182)

---

### 🟢 WEEK 24: Disjoint Set Union (DSU) & Minimum Spanning Trees (Days 162–168)
*Theme: Equivalence partitioning, near-constant time dynamic connectivity, cut property, and greedy spanning trees.*

#### Day 162: Disjoint Set Union (DSU / Union-Find): Naive Tree vs. Path Compression & Inverse Ackermann $\alpha(N)$
- [x] **Theory:** Equivalence Relations & Tree Partitioning:
  - Equivalence classes: Reflexivity, Symmetry, Transitivity.
  - The naive parent array representation: `parent[i] = i`.
  - The degeneration trap: skew trees forming $O(N)$ linear chains under sequential unions.
  - **Path Compression:** The recursive two-pass pointer flattening technique: `parent[x] = Find(parent[x])`.
  - The Inverse Ackermann Function $\alpha(N)$: Why $\alpha(N) \le 4$ for all $N \le 10^{80}$ (atoms in the observable universe!).
- [x] **From-Scratch Container:** `DisjointSetUnion` in C# with path compression.
- [x] **Core Problems:**
  - [LeetCode 547] Number of Provinces (Medium)
  - [LeetCode 684] Redundant Connection (Medium - First cycle edge in undirected graph)
- [x] **Daily Checkpoint:** State the mathematical definition of the Inverse Ackermann function $\alpha(N)$, and explain how path compression flattens tree depth during `Find`.

#### Day 163: DSU with Union by Rank & Size: Height Bounding Proof & Dynamic Connectivity
- [x] **Theory:** Balancing Tree Merges:
  - **Union by Rank:** Attaching the tree with smaller depth to the root of the tree with greater depth.
  - Mathematical Proof by Induction: A DSU tree of rank $r$ contains at least $2^r$ nodes $\implies$ tree height is strictly bounded by $\lfloor \log_2 N \rfloor$.
  - **Union by Size:** Attaching the tree with fewer nodes to the larger tree; tracking `size[]`.
  - Combining Path Compression + Union by Rank: Formal amortized complexity $O(\alpha(N))$ per operation.
  - Dynamic Connectivity vs Static Graph Traversals (DSU vs BFS/DFS).
- [x] **From-Scratch Container:** Enhanced `DisjointSetUnion` with rank, size, and component count.
- [x] **Core Problems:**
  - [LeetCode 1319] Number of Operations to Make Network Connected (Medium)
  - [LeetCode 200] Number of Islands (Medium - Solved via 2D to 1D index mapping DSU)
- [x] **Daily Checkpoint:** Prove that a DSU tree with rank $r$ constructed strictly using union by rank must contain at least $2^r$ vertices.

#### Day 164: Minimum Spanning Trees I: The Cut Property & Kruskal's Greedy Algorithm
- [x] **Theory:** Spanning Tree Theory & Edge Sorting:
  - Definition of a Cut $(S, V \setminus S)$ and cut-crossing edges.
  - **The Cut Property Theorem Proof:** Exchange argument proving that the lightest edge crossing any cut belongs to an MST.
  - **Kruskal's Algorithm:**
    1. Sort all edges by ascending weight in $O(E \log E)$.
    2. Iterate through sorted edges; use DSU to query if endpoints are already connected.
    3. If not connected, include edge in MST and union the sets; terminate when $|V| - 1$ edges are added.
- [x] **From-Scratch Container:** `KruskalMstSolver` in C#.
- [x] **Core Problems:**
  - [LeetCode 1584] Min Cost to Connect All Points (Medium/Hard - Complete Euclidean graph with Manhattan distance)
- [x] **Daily Checkpoint:** Prove the Cut Property of Minimum Spanning Trees using an exchange argument.

#### Day 165: Minimum Spanning Trees II: Prim's Algorithm & Greedy Cut Frontier Expansion
- [x] **Theory:** Growing Spanning Trees from a Root:
  - Contrast with Kruskal: Kruskal maintains an evolving forest; Prim grows a single connected component.
  - Frontier cut expansion: At every step, the cut is $(T, V \setminus T)$ where $T$ is the current tree.
  - Greedy choice: Min-heap selects the lightest edge crossing from $T$ to $V \setminus T$.
  - Density Trade-offs:
    - Kruskal: $O(E \log E)$ — optimal for sparse graphs.
    - Prim with Min-Heap: $O((V + E) \log V)$ — optimal for medium graphs.
    - Prim with Flat Matrix: $O(V^2)$ — optimal for dense complete graphs ($E \approx V^2$).
  - The Virtual Super-Source Pattern: Converting node installation costs (wells) into weighted edges to a virtual node 0.
- [x] **From-Scratch Container:** `PrimMstSolver` in C#.
- [x] **Core Problems:**
  - [LeetCode 1135] Connecting Cities With Minimum Cost (Medium)
  - [LeetCode 1168] Optimize Water Distribution in a Village (Hard - Virtual super-source technique)
- [x] **Daily Checkpoint:** Under what exact edge density conditions does Prim's algorithm outperform Kruskal's algorithm, and why?

#### Day 166: Advanced DSU: Potential Fields, Weighted DSU & Parity Relations
- [x] **Theory:** Augmenting DSU with Relative Offset Vectors:
  - Vector DSU / Weighted DSU: Tracking relative differences `diff[x] = value[x] - value[parent[x]]`.
  - Vector composition along path compression: `diff[x] += diff[oldParent]`.
  - Maintaining parity (mod 2) for 2-color bipartite dynamic connectivity.
  - Transitive ratio propagation: Evaluating division constraints ($A / B = 2.0, B / C = 3.0 \implies A / C = 6.0$).
- [x] **From-Scratch Container:** `WeightedDisjointSetUnion<T>` in C#.
- [x] **Core Problems:**
  - [LeetCode 399] Evaluate Division (Medium)
  - [LeetCode 990] Satisfiability of Equality Equations (Medium)
- [x] **Daily Checkpoint:** In a weighted DSU tracking ratios $x / \text{parent}[x]$, how do you update the ratio during path compression and set union?

#### Day 167: Offline Range & Connectivity Queries with DSU
- [x] **Theory:** Query Reordering to Overcome Static Barriers:
  - Online vs Offline queries: When queries can be batched and processed in non-chronological order.
  - Threshold Sorting: Sorting edge-length limited queries alongside edges by threshold weight.
  - Monotonic DSU growth: Adding edges into DSU as the query threshold increases; answering each query in $O(\alpha(N))$ without ever deleting edges.
- [x] **Core Problems:**
  - [LeetCode 1697] Checking Existence of Edge Length Limited Paths (Hard)
  - [LeetCode 2421] Number of Good Paths (Hard - Value-sorted vertex DSU)
- [x] **Daily Checkpoint:** Why does sorting queries offline enable DSU to answer edge-weight limited path queries without requiring edge deletions?

#### Day 168: Week 24 Synthesis, Network Spanning Benchmarking & Timed Interview Drill
- [x] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (25 Mins): [LeetCode 1584] Min Cost to Connect All Points
  - Challenge B (20 Mins): [LeetCode 684] Redundant Connection
- [x] **Systems Architecture:**
  - Designing an ultra-low-cost, fault-tolerant fiber-optic backbone connecting multi-region cloud datacenters using MST and biconnectivity.
- [x] **Daily Checkpoint:** In a multi-region cloud network, why is an MST alone insufficient for fault tolerance, and how do you augment it to withstand single link failures?

---

### 🟢 WEEK 25: Shortest Paths Masterclass: Dijkstra, Bellman-Ford & Floyd-Warshall (Days 169–175)
*Theme: Greedy relaxation proofs, negative cycle detection, dynamic programming on paths, and all-pairs matrices.*

#### Day 169: Dijkstra's Algorithm Foundations: Greedy Edge Relaxation & Contradiction Proof
- [x] **Theory:** Non-Negative Edge Relaxation Mechanics:
  - Single-Source Shortest Path (SSSP) formalization.
  - Tentative distance array `dist[]` initialized to $\infty$, `dist[src] = 0`.
  - Greedy choice: Always finalize the unvisited vertex $u$ with minimum tentative distance.
  - **Formal Proof of Correctness by Contradiction:** Why non-negative weights ($w \ge 0$) guarantee that a finalized vertex can never be undercut by future relaxations.
  - C# Implementation Nuance: .NET 6+ `PriorityQueue<TElement, TPriority>` lacks an efficient $O(\log N)$ `DecreaseKey` operation. The **Lazy Stale Deletion Pattern** (`if (d > dist[u]) continue;`) achieves $O((V + E) \log V)$ with zero custom heap overhead!
- [x] **From-Scratch Container:** `DijkstraShortestPath` in C#.
- [x] **Core Problems:**
  - [LeetCode 743] Network Delay Time (Medium)
- [x] **Daily Checkpoint:** Prove by contradiction that Dijkstra's algorithm always finds the shortest path on graphs with non-negative edge weights.

#### Day 170: Dijkstra on 2D Grids & State Spaces: Multi-Dimensional Relaxations
- [x] **Theory:** Continuous & Minimax Path Metrics:
  - Transitioning Dijkstra from additive path sums ($\sum w_i$) to minimax bottlenecks ($\max w_i$).
  - 2D grid coordinate vertices: `dist[r, c]`.
  - Path With Minimum Effort: Finding a path minimizing the maximum absolute height difference between consecutive cells.
  - Time-expanded state tuples: Combining physical coordinates with speed, fuel, or elevator states.
- [x] **Core Problems:**
  - [LeetCode 1631] Path With Minimum Effort (Medium)
  - [LeetCode 778] Swim in Rising Water (Hard - Minimax grid Dijkstra)
- [x] **Daily Checkpoint:** Why can Dijkstra's algorithm be adapted to solve the Minimax Path problem (minimizing the maximum edge weight) without altering its greedy correctness proof?

#### Day 171: Negative Edge Weights & The Bellman-Ford Algorithm ($O(V \cdot E)$)
- [x] **Theory:** Why Dijkstra Fails on Negative Edges:
  - Concrete failure trace: How a negative edge can undercut an already-finalized node, violating Dijkstra's greedy invariant.
  - The $(V - 1)$-Hop Theorem: In any graph without negative cycles, every simple shortest path contains at most $|V| - 1$ edges.
  - **The Bellman-Ford Procedure:**
    1. Initialize `dist[v] = ∞`, `dist[src] = 0`.
    2. Repeat $|V| - 1$ times: Relax every edge $(u, v, w) \in E$.
    3. The $V$-th pass: Relax all edges once more. If any distance decreases, **a negative weight cycle exists!**
- [x] **From-Scratch Container:** `BellmanFordSolver` in C#.
- [x] **Core Problems:**
  - [LeetCode 787] Cheapest Flights Within K Stops (Medium - Bellman-Ford with exact $K+1$ iterations using previous-level snapshot arrays to prevent multi-hop cascades)
- [x] **Daily Checkpoint:** Why does Bellman-Ford require exactly $V-1$ iterations to guarantee shortest path convergence in a graph without negative cycles?

#### Day 172: The Shortest Path Faster Algorithm (SPFA) & Its Adversarial Degradation
- [x] **Theory:** Queue-Optimized Bellman-Ford:
  - Motivation: In standard Bellman-Ford, relaxing edges whose sources haven't changed is wasted work.
  - SPFA Algorithm: Maintain a queue of updated vertices (`inQueue[]` bitset); relax only outgoing edges of recently updated nodes.
  - Average-case performance: $O(E)$ on random sparse graphs.
  - The Adversarial Trap: On dense grids or "long-chain" adversarial inputs, SPFA degrades to worst-case $\Theta(V \cdot E)$.
  - Small Label First (SLF) and Large Label Last (LLL) heuristics.
  - Currency Arbitrage: Transforming exchange rates $R_{i,j}$ via negative logarithms: $w(i, j) = -\ln(R_{i, j})$. A product of rates $> 1$ becomes a negative cycle!
- [x] **Core Problems:**
  - Currency Arbitrage Cycle Detection Simulator.
- [x] **Daily Checkpoint:** Explain how the negative logarithm transformation converts currency exchange rate maximization into a negative cycle detection problem.

#### Day 173: All-Pairs Shortest Paths: The Floyd-Warshall Algorithm ($O(V^3)$)
- [x] **Theory:** Dynamic Programming on Intermediate Vertices:
  - DP State Definition: $dp[k, i, j]$ = shortest path from $i$ to $j$ using only vertices from the prefix set $\{1, 2, \dots, k\}$ as intermediate transit nodes.
  - State Transition: $dp[k, i, j] = \min(dp[k-1, i, j], dp[k-1, i, k] + dp[k-1, k, j])$.
  - Space Optimization: Eliminating the $k$ dimension to use a single 2D matrix `dist[V, V]`.
  - **THE CRITICAL INVARIANT: WHY THE $k$-LOOP MUST BE THE OUTERMOST LOOP!**
    - If $i$ or $j$ is outermost, subproblems are used before their optimal intermediate paths are settled, producing completely invalid distances!
  - Negative Cycle Detection: A negative cycle exists if and only if $dist[i, i] < 0$ for any vertex $i$.
- [x] **From-Scratch Container:** `FloydWarshallSolver` in C# with path reconstruction predecessor matrix `next[i, j]`.
- [x] **Core Problems:**
  - [LeetCode 1334] Find the City With the Smallest Number of Neighbors at a Threshold Distance (Medium)
- [x] **Daily Checkpoint:** Prove why the intermediate vertex loop $k$ must be the outermost loop in the Floyd-Warshall algorithm.

#### Day 174: Johnson's Reweighting Algorithm & Sparse APSP Foundations
- [x] **Theory:** Combining Bellman-Ford Potentials with Fast Dijkstra:
  - The All-Pairs Bottleneck: Running Floyd-Warshall on sparse graphs ($E \ll V^2$) costs $O(V^3)$. Running Dijkstra from all $V$ nodes takes $O(V \cdot E \log V)$—much faster! But Dijkstra fails if negative edges exist.
  - **Johnson's Reweighting Magic:**
    1. Add virtual super-source $s$ with zero-weight edges to all $v \in V$.
    2. Run Bellman-Ford from $s$ to compute vertex potentials $h(u)$.
    3. Reweight every edge: $w'(u, v) = w(u, v) + h(u) - h(v)$.
    4. By the triangle inequality $h(v) \le h(u) + w(u, v)$, all reweighted edges are strictly non-negative: $w'(u, v) \ge 0$!
    5. Run Dijkstra $V$ times in $O(V \cdot E \log V)$.
    6. Restore true distances: $dist(u, v) = dist'(u, v) - h(u) + h(v)$.
- [x] **Core Problems:**
  - [LeetCode 1514] Path with Maximum Probability (Medium - Negative log transformation with Dijkstra)
- [x] **Daily Checkpoint:** Prove that Johnson's edge reweighting formula $w'(u, v) = w(u, v) + h(u) - h(v)$ preserves the relative shortest paths between all pairs of vertices.

#### Day 175: Week 25 Synthesis, Route Navigation Engines & Timed Interview Drill
- [x] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Timed Practice Drill (45 Mins):**
  - Challenge A (20 Mins): [LeetCode 743] Network Delay Time
  - Challenge B (25 Mins): [LeetCode 787] Cheapest Flights Within K Stops
- [x] **Systems Architecture:**
  - Designing a high-availability GPS road navigation routing engine (Google Maps / Waze) handling dynamic traffic slowdowns and road closures.
- [x] **Daily Checkpoint:** When edge weights change dynamically due to traffic congestion, how do production navigation systems update shortest paths without re-running Dijkstra from scratch?

---

### 🟢 WEEK 26: Bridges, A* Heuristic Search & Phase 6 Complete Capstone (Days 176–182)
*Theme: Critical infrastructure bridges, informed heuristic search, bidirectional Dijkstra, and Staff-level capstone.*

#### Day 176: Tarjan's Bridge Detection: Discovery Timestamps & Low-Link Invariants
- [x] **Theory:** Structural Graph Criticality & Bridges:
  - Definition: A **Bridge** (cut edge) is an edge whose removal strictly increases the number of connected components.
  - DFS Tree Traversal: Classifying edges into Tree Edges and Back Edges.
  - Timestamp Invariants:
    - Discovery time `disc[u]`: order in which vertex $u$ is first visited.
    - Low-link value `low[u]`: earliest discovery time reachable from $u$ through its subtree using at most one back edge.
  - **The Bridge Detection Theorem:** A tree edge $(u, v)$ is a bridge if and only if:
    $$low[v] > disc[u]$$
    (Meaning: $v$'s subtree has zero back edges reaching $u$ or any of $u$'s ancestors!).
- [x] **From-Scratch Container:** `TarjanBridgeDetector` in C#.
- [x] **Core Problems:**
  - [LeetCode 1192] Critical Connections in a Network (Hard)
- [x] **Daily Checkpoint:** State the mathematical condition on `low[v]` and `disc[u]` that identifies edge $(u, v)$ as a bridge, and explain the physical intuition behind it.

#### Day 177: Tarjan's Articulation Points (Cut Vertices) & Biconnected Components
- [x] **Theory:** Identifying Single Points of Network Failure:
  - Definition: An **Articulation Point** (cut vertex) is a vertex whose removal strictly increases the number of connected components.
  - **The Cut Vertex Conditions:**
    1. **Root of DFS Tree:** Vertex $r$ is an articulation point if and only if it has **two or more children** in the DFS tree.
    2. **Non-Root Vertex $u$:** Vertex $u$ is an articulation point if and only if it has a child $v$ in the DFS tree satisfying:
       $$low[v] \ge disc[u]$$
       (Meaning: $v$'s subtree cannot jump above $u$ without passing through $u$!).
  - Biconnected Components (2-vertex-connected blocks) and Block-Cut Trees.
- [x] **Core Problems:**
  - Critical Server Identification in Telecommunications Topologies.
- [x] **Daily Checkpoint:** Why does the root of a DFS tree have a different articulation point condition than non-root vertices?

#### Day 178: The A\* Search Algorithm: Admissible & Consistent Heuristics
- [x] **Theory:** Guided Best-First Heuristic Search:
  - Evaluation Function: $f(n) = g(n) + h(n)$ where $g(n)$ is the exact cost from start to $n$, and $h(n)$ is the estimated heuristic cost from $n$ to target.
  - **Admissibility Condition:** $h(n) \le h^*(n)$ (the heuristic must never overestimate the true remaining cost). Admissibility guarantees finding the globally optimal shortest path!
  - **Consistency (Monotonicity) Condition:** $h(u) \le w(u, v) + h(v)$ (satisfies triangle inequality). Consistency guarantees that when a node is expanded, its distance is final (no re-opening!).
  - Distance Heuristics for 2D Grids:
    - Manhattan Distance: $h = |x_1 - x_2| + |y_1 - y_2|$ (4-directional movement).
    - Chebyshev Distance: $h = \max(|x_1 - x_2|, |y_1 - y_2|)$ (8-directional movement).
    - Euclidean Distance: $h = \sqrt{\Delta x^2 + \Delta y^2}$ (arbitrary continuous angles).
  - Degeneration: When $h(n) = 0$, A* becomes standard Dijkstra; when all edge costs are uniform, A* becomes greedy BFS.
- [x] **From-Scratch Container:** `AStarPathfinder` in C#.
- [x] **Core Problems:**
  - 2D Grid Robot Motion Planning with Obstacles.
- [x] **Daily Checkpoint:** Distinguish between an admissible heuristic and a consistent (monotone) heuristic in A* search, and explain what happens if consistency is violated.

#### Day 179: Bidirectional Dijkstra: Dual-Frontier Weighted Search & Stopping Criteria
- [x] **Theory:** Symmetrical Weighted Search:
  - Expanding two Dijkstra frontiers simultaneously: forward from $src$ and backward from $tgt$.
  - **The Dangerous Pitfall:** In unweighted BFS, the algorithm terminates immediately when frontiers collide. In Bidirectional Dijkstra, **the first meeting node is NOT guaranteed to lie on the shortest path!**
  - **The Strict Termination Invariant:** Maintain a running best path cost $\mu = \min(dist_F[u] + w(u, v) + dist_B[v])$. The search can only terminate when:
    $$\min_{top}(pq_F) + \min_{top}(pq_B) \ge \mu$$
- [x] **From-Scratch Container:** `BidirectionalDijkstra` in C#.
- [x] **Core Problems:**
  - Continental Road Network Point-to-Point Querying.
- [x] **Daily Checkpoint:** Why cannot Bidirectional Dijkstra terminate immediately when the forward and backward frontiers encounter the same vertex?

#### Day 180: System Design Bridge: Global Traffic Routing & Transit Network Topologies
- [x] **Systems Architecture:**
  - Sub-Millisecond Road Queries: **Contraction Hierarchies (CH)**.
    - Preprocessing: Node ordering by importance; contracting nodes by adding shortcut edges.
    - Querying: Upward-only Dijkstra from $s$ and $t$; frontiers meet at the highest-rank transit node in $< 1$ millisecond on a continent-wide graph!
  - Multi-Modal Public Transit: Transfer graphs, time-dependent transit schedules, Connection Scan Algorithm (CSA).
- [x] **Daily Checkpoint:** How do Contraction Hierarchies (CH) achieve sub-millisecond query latencies across continental road graphs with tens of millions of vertices?

#### Day 181: Week 26 Timed Synthesis & Advanced Graph Problem Drill
- [x] **Timed Practice Drill (60 Mins):**
  - Challenge A (35 Mins): [LeetCode 1192] Critical Connections in a Network
  - Challenge B (25 Mins): [LeetCode 1631] Path With Minimum Effort
- [x] **Diagnostic Checkpoint:** Formally derive why the removal of a bridge strictly disconnects an undirected graph into two separate components.

#### Day 182: Phase 6 Complete Capstone Assessment & Big Tech Staff-Level Mock Interview Simulation
- [x] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [x] **Full Mock Interview Simulation (90 Mins Total):**
  - Problem 1 (Shortest Paths / Arbitrage, 45 min): [LeetCode 743] Network Delay Time (Dijkstra) / [LeetCode 787] Cheapest Flights (Bellman-Ford)
  - Problem 2 (Critical Infrastructure / Bridges, 45 min): [LeetCode 1192] Critical Connections in a Network (Tarjan's Low-Link)
- [x] **Phase 6 Grand Retrospective (Days 134 to 182):**
  - Master 49-Day Graph Decision Matrix (Representations, Traversals, Cycles, DAGs, Connectivity, Planarity, Implicit States, DSU, MST, SSSP, APSP, Bridges, A*).
  - 15 Spaced Repetition Active Recall Flashcards across all 49 days of Phase 6.
  - Comprehensive 49-Day Checkpoint Audit.
  - Final readiness evaluation for **Phase 7: Recursion, Backtracking & Search Space Mastery**!

---

## 🎯 Verification Plan & Quality Rubric

Every file generated in Weeks 24 through 26 must satisfy:
1. **7-Section Daily Structure:** Strict adherence to sections 1 through 7 (`TEACH`, `IMPLEMENT`, `ANALYZE`, `DEMONSTRATE`, `PRACTICE`, `CONNECT`, `CHECKPOINT`).
2. **5-Dimension Operational Standard:** Embedded directly into Section 1 for all core graph operations.
3. **From-Scratch C# Implementation:** Complete, standalone compilable containers with XML docs and `Debug.Assert` validation tests.
4. **Clean Code & Link Hygiene:** Zero tutor commands (`[hint]`, `[explain]`), zero grading rubrics (`Grade A/B/C`), and zero machine-specific absolute file paths.
5. **No Visual Archetype Card in Weekly Plans:** Preserved exclusively in `DSA-roadmap.md`.
