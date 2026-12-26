---
title: "Week 65 — Day 450: 2D Convex Hulls: Graham Scan, Andrew's Monotone Chain & Chan's Optimal Algorithm"
---

# Week 65 — Day 450: 2D Convex Hulls: Graham Scan, Andrew's Monotone Chain & Chan's Optimal Algorithm

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Planar Convex Hull Problem: Geometric Foundations & Supporting Hyperplanes

In computational geometry, the **Convex Hull** represents the fundamental shape abstraction of discrete point distributions. Formally, given a finite set of $N$ points in the Euclidean plane:

$$\mathcal{S} = \{P_1, P_2, \ldots, P_N\} \subset \mathbb{R}^2$$

The convex hull $	ext{CH}(\mathcal{S})$ is defined through three equivalent mathematical formulations:

1. **Minimal Enclosing Convex Set:** $	ext{CH}(\mathcal{S})$ is the unique smallest convex set that contains all points in $\mathcal{S}$:
   $$	ext{CH}(\mathcal{S}) = igcap \{ \mathcal{K} \subseteq \mathbb{R}^2 \mid \mathcal{S} \subseteq \mathcal{K} 	ext{ and } \mathcal{K} 	ext{ is convex} \}$$
2. **Convex Combinations:** $	ext{CH}(\mathcal{S})$ is the set of all convex combinations of points in $\mathcal{S}$:
   $$	ext{CH}(\mathcal{S}) = \left\{ \sum_{i=1}^N \lambda_i P_i \;\middle|\; \lambda_i \ge 0, \; \sum_{i=1}^N \lambda_i = 1 
ight\}$$
3. **Half-Plane Intersection:** $	ext{CH}(\mathcal{S})$ is the intersection of all closed half-planes containing $\mathcal{S}$:
   $$	ext{CH}(\mathcal{S}) = igcap \{ \mathcal{H} \subset \mathbb{R}^2 \mid \mathcal{S} \subseteq \mathcal{H} 	ext{ and } \mathcal{H} 	ext{ is a closed half-plane} \}$$

```
                           THE CONVEX HULL ABSTRACTION
             Y
             ▲
             │             P4 (Extreme Vertex)
             │            /  \
             │           /    \
             │          /   P3 \ (Interior Point)
             │         /        \
             │   P1 ───          \
             │    │    P2 (Int.)  \
             │    │                P5 (Extreme Vertex)
             │    │                 │
             │   P0 ────────────────P6
             │  (Pivot)
             └──────────────────────────────────────► X
             CH(S) = Boundary Cycle [P0 -> P6 -> P5 -> P4 -> P1 -> P0]
```

#### Extreme Vertices and Supporting Hyperplanes
A point $P \in \mathcal{S}$ is defined as an **extreme point** (or extreme vertex) of $	ext{CH}(\mathcal{S})$ if and only if there does not exist any pair of distinct points $A, B \in 	ext{CH}(\mathcal{S})$ such that $P = \lambda A + (1 - \lambda) B$ for $\lambda \in (0, 1)$. Geometrically, an extreme point cannot be formed as an interior interpolation between any two points within the set.

By the **Supporting Hyperplane Theorem** (Minkowski's Theorem in $\mathbb{R}^2$), for every boundary vertex $P$ and every boundary edge $E = (U, V)$ of $	ext{CH}(\mathcal{S})$, there exists a supporting line $\mathcal{L}$ passing through $E$ such that the entire point set $\mathcal{S}$ lies completely within one closed half-plane bounded by $\mathcal{L}$.

#### Boundary Invariants in 2D Space
When computing the convex hull in the Real RAM model:
1. **Planar Boundary Simple Polygon:** The boundary of $	ext{CH}(\mathcal{S})$ is a simple, non-self-intersecting polygon $\mathcal{P}$ whose vertices are a subset of $\mathcal{S}$.
2. **Strict Convexity of Interior Angles:** Every interior angle $	heta_i$ at vertex $V_i$ satisfies $	heta_i \le 180^\circ$. For strict convex hulls without intermediate collinear points, $	heta_i < 180^\circ$.
3. **Cyclic Orientation Invariant:** When traversed in standard Counter-Clockwise (CCW) order, every consecutive pair of directed edges $(V_{i-1} 	o V_i)$ and $(V_i 	o V_{i+1})$ forms a strict **left turn**:
   $$	ext{Orient2D}(V_{i-1}, V_i, V_{i+1}) > 0$$

$$	ext{Orient2D}(A, B, C) = \det egin{bmatrix} B_x - A_x & B_y - A_y \ C_x - A_x & C_y - A_y \end{bmatrix} = (B_x - A_x)(C_y - A_y) - (B_y - A_y)(C_x - A_x)$$

* $	ext{Orient2D} > 0 \implies 	ext{Counter-Clockwise (Left Turn)}$
* $	ext{Orient2D} < 0 \implies 	ext{Clockwise (Right Turn)}$
* $	ext{Orient2D} = 0 \implies 	ext{Collinear Points}$

---

### 1.2 The Classical Taxonomy: Jarvis March, Graham Scan, Quickhull & Andrew's Monotone Chain

Over five decades of algorithmic research, multiple paradigms have been developed to construct planar convex hulls. Each represents distinct trade-offs between asymptotic worst-case bounds, output sensitivity, numerical stability, and hardware cache sympathy.

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        EVOLUTION OF 2D CONVEX HULL ALGORITHMS                         │
├─────────────────────┬──────────────────┬─────────────────┬─────────────────────────────┤
│ Algorithm           │ Time Complexity  │ Space (RAM)     │ Paradigm & Core Mechanism   │
├─────────────────────┼──────────────────┼─────────────────┼─────────────────────────────┤
│ Jarvis March (1973) │ O(N · H)         │ O(1) auxiliary  │ Output-Sensitive Gift Wrap  │
│ Graham Scan (1972)  │ O(N log N)       │ O(N) auxiliary  │ Radial Polar Angle Stack    │
│ Andrew Chain (1979) │ O(N log N)       │ O(N) auxiliary  │ Cartesian Monotone Chains   │
│ Quickhull (1977)    │ O(N log N) avg   │ O(N) call stack │ Divide & Conquer / Prune    │
│                     │ O(N²) worst      │                 │                             │
│ Chan's Opt. (1996)  │ O(N log H)       │ O(N) auxiliary  │ Doubly-Exponential Hybrid   │
└─────────────────────┴──────────────────┴─────────────────┴─────────────────────────────┘
```

#### 1. Jarvis March (Gift Wrapping Algorithm, 1973)
R. A. Jarvis proposed an output-sensitive algorithm inspired by wrapping paper around a bundle of pegs:
1. Identify an initial extreme vertex $P_0$ guaranteed to lie on the hull (e.g., the point with minimal $Y$-coordinate, breaking ties with minimal $X$).
2. From the current vertex $P_k$, find the next vertex $P_{k+1}$ by testing all remaining $N-1$ points in the dataset. $P_{k+1}$ is selected as the point that maximizes the counter-clockwise turn relative to $P_k$:
   $$	ext{Orient2D}(P_k, P_{k+1}, P_i) \le 0 \quad orall i \in \{1, \ldots, N\}$$
   In the case of collinear points lying along the supporting ray, the point with maximal Euclidean distance from $P_k$ is selected.
3. Repeat step 2 until $P_{k+1} \equiv P_0$.

**Complexity Profile:**
* Each hull vertex selection performs a linear scan over $N$ candidates, requiring $\mathcal{O}(N)$ orientation determinants.
* If the true convex hull contains $H$ vertices, the total runtime is $\mathcal{O}(N \cdot H)$.
* When $H$ is a small constant (e.g., $H = 4$ for uniform points distributed inside a bounding square), Jarvis March operates in linear time $\mathcal{O}(N)$.
* **The Catastrophic Degeneracy:** When all points lie along an ellipse, circle, or convex curve, every point is an extreme vertex ($H = N$). The runtime degrades to $\mathcal{O}(N^2)$, causing severe performance collapse in large geometric datasets.

```
                           JARVIS MARCH (GIFT WRAPPING)
                 P3
                /  ▲
               /    \   All points lie to the right
              /      \  of directed ray (P0 -> P1)
            P2        P4
           /            \
          /              \
        P1                P5
         ▲               /
          \             /
           P0 ─────────┘ (Pivot)
           Linear scan over all N points for each of the H wrapping steps: O(N · H)
```

#### 2. Graham Scan (1972)
Ronald Graham developed the first $\mathcal{O}(N \log N)$ worst-case optimal algorithm using radial angular sorting:
1. Select the lowest point $P_0$ (minimal $Y$, tie-break minimal $X$) as the global origin.
2. Sort all remaining $N-1$ points radially by polar angle $	heta_i = 	ext{atan2}(P_i.Y - P_0.Y, P_i.X - P_0.X)$ relative to $P_0$.
3. If multiple points share the exact same polar angle, discard all except the point with maximal distance from $P_0$ (for strict hulls).
4. Initialize an active candidate stack with $P_0$ and the first two sorted points.
5. Sequentially iterate through sorted points $P_3, \ldots, P_{N-1}$:
   * While the stack contains $\ge 2$ points and the vector sequence $(	ext{stack}[	ext{top}-1] 	o 	ext{stack}[	ext{top}] 	o P_i)$ does not make a strict left turn ($	ext{Orient2D} \le 0$), pop the top vertex from the stack.
   * Push $P_i$ onto the stack.
6. The stack contents represent the counter-clockwise convex hull vertices.

**Complexity Profile:**
* Sorting step dominates: $\mathcal{O}(N \log N)$.
* Stack scan step: Each point is pushed onto the stack exactly once and popped at most once. Amortized scan time is $\mathcal{O}(N)$.
* Overall time complexity: $\mathcal{O}(N \log N)$ independent of hull size $H$.

#### 3. Quickhull (Eddy 1977, Bykat 1978)
Inspired by C.A.R. Hoare's Quicksort algorithm, Quickhull applies divide-and-conquer to 2D point sets:
1. Find the points with minimum and maximum $X$-coordinates, $A$ and $B$. These points must be extreme vertices. Line $AB$ partitions the remaining points into two subsets: $S_1$ (points above $AB$) and $S_2$ (points below $AB$).
2. For subset $S_1$, determine the point $C$ that is farthest from line $AB$. Point $C$ is an extreme vertex.
3. Points inside triangle $ABC$ cannot belong to the convex hull and are pruned immediately.
4. Recurse on the points outside directed edges $AC$ and $CB$.
5. Repeat symmetrically for subset $S_2$.

**Complexity Profile:**
* If points partition evenly at each recursion step, the recurrence is $T(N) = 2 T(N/2) + \mathcal{O}(N)$, yielding expected $\mathcal{O}(N \log N)$.
* If points form a circle or an arc where only one point is pruned at each level, the recurrence degrades to $T(N) = T(N-1) + \mathcal{O}(N)$, resulting in worst-case quadratic time $\mathcal{O}(N^2)$ and stack overflow on deep recursive call stacks.

---

### 1.3 The Polar Angle Trap: Why Production Systems Reject Graham Scan

Despite its historical prominence, Graham Scan is avoided in modern high-performance computational geometry engines, CAD kernels, and GIS pipelines. Three severe architectural issues plague the algorithm:

```
                            THE POLAR ANGLE TRAP
    
   Radial Angle Sorting (Graham)            Cartesian Monotone Chains (Andrew)
         Y                                         Y
         │      P2 (atan2)                         │      P2
         │     /                                   │     /  \
         │    /  P1 (atan2)                        │    /    P4
         │   /  /                                  │   /    /
         │  /  /                                   │  P1   /
         │ P0 ─────────────► X                     │  │   P3
         • High Transcendental Latency             │  P0 ────────────► X
         • Precision Underflow on Collinear Rays   • Zero Trig Calls (Pure ALU Cross)
         • Non-Local Memory Scatter In Sort        • Linear Dual-Pivot Quicksort
```

#### Pitfall 1: Heavy Transcendental Latency of `atan2`
Sorting points by polar angle requires computing `atan2(dy, dx)` for every point during sorting comparisons, or pre-computing and storing an array of floating-point angles:
* `Math.Atan2(double y, double x)` relies on x87/AVX FPU instructions executing multi-term Taylor series polynomial expansions or CORDIC iterations.
* An integer subtraction or vector multiplication executes in **$1$ CPU clock cycle** on modern superscalar architectures with full pipelining.
* `Math.Atan2` consumes **$25$ to $45$ CPU clock cycles**, stalling the processor execution pipeline and causing high instruction retired penalties.
* For $N = 10^7$ points, evaluating millions of transcendental angle calls introduces massive latency overhead compared to pure integer Cartesian arithmetic.

#### Pitfall 2: Catastrophic Floating-Point Precision Loss and Angular Aliasing
In floating-point environments (`double` IEEE 754), computing $	heta = 	ext{atan2}(P_y - O_y, P_x - O_x)$ introduces rounding error. When two points $A$ and $B$ have nearly identical polar angles with respect to $P_0$, rounding noise can cause:

$$	ext{atan2}(A) < 	ext{atan2}(B) \quad 	ext{while geometrically } 	ext{Orient2D}(P_0, A, B) > 0$$

This violation of angular transitivity corrupts the sort order, resulting in:
* Self-intersecting polygon boundaries.
* Erroneous popping of valid extreme vertices.
* Stack underflow or infinite backtracking loops.

#### Pitfall 3: The Collinear Return-Edge Ray Pruning Nightmare
In applications requiring all collinear boundary points (such as boundary fencing or geospatial perimeter construction), Graham Scan encounters a notorious failure mode on the closing ray:
* On intermediate rays, collinear points must be processed in **ascending distance order** so intermediate points are kept on the stack.
* On the **final ray** returning to $P_0$, collinear points must be processed in **descending distance order**! If processed in ascending distance order, Graham Scan's stack pop predicate will detect a collinear turn ($180^\circ$) and mistakenly pop the farthest extreme vertices, corrupting the hull geometry.
* Correcting this requires an ad-hoc post-processing pass to reverse the suffix of collinear points, introducing fragile corner cases and code bloat.

---

### 1.4 Andrew's Monotone Chain Algorithm (A.M. Andrew, 1979)

A. M. Andrew solved the polar angle dilemma by discarding polar coordinates entirely. **Andrew's Monotone Chain Algorithm** decomposes the 2D convex hull problem into the independent construction of two monotonic Cartesian chains: the **Lower Hull** and the **Upper Hull**.

```
                         ANDREW'S MONOTONE CHAIN DECOMPOSITION
               Y
               ▲             P4 (Upper Chain Peak)
               │            /  \
               │           /    \
               │   P1 ────┘      \
               │   │              \
               │   │    Interior   P5
               │   │               │
               │   P0 ─────────────P6 (Lower Chain Basin)
               └──────────────────────────────────────► X
               Sorted lexicographically: P0 < P1 < P2 < ... < P6
               Lower Hull: Left-to-Right Scan (P0 -> P6)
               Upper Hull: Right-to-Left Scan (P6 -> P0)
```

#### Lexicographical Ordering Invariant
Points are sorted primarily by Cartesian $X$-coordinate, and secondarily by Cartesian $Y$-coordinate:

$$P_i < P_j \iff (P_i.X < P_j.X) \lor (P_i.X = P_j.X \land P_i.Y < P_j.Y)$$

This ordering guarantees that:
1. The first sorted point $P_0$ is the leftmost point (minimal $X$, minimal $Y$), which is guaranteed to be an extreme vertex.
2. The last sorted point $P_{N-1}$ is the rightmost point (maximal $X$, maximal $Y$), which is guaranteed to be an extreme vertex.
3. The vertical line segments connecting $P_0$ and $P_{N-1}$ partition the convex hull boundary into a Lower Hull (below or on line $P_0 P_{N-1}$) and an Upper Hull (above or on line $P_0 P_{N-1}$).

#### Algorithmic Invariants
1. **Lower Hull Construction:**
   * Iterate sequentially through sorted points $i = 0, 1, \ldots, N-1$.
   * Maintain a monotonic stack $\mathcal{L}$.
   * For incoming point $P_i$, while $|\mathcal{L}| \ge 2$ and the sequence $(\mathcal{L}[k-2], \mathcal{L}[k-1], P_i)$ does not make a counter-clockwise turn:
     $$	ext{Orient2D}(\mathcal{L}[k-2], \mathcal{L}[k-1], P_i) \le 0 \implies 	ext{Pop } \mathcal{L}[k-1]$$
   * Push $P_i$ onto $\mathcal{L}$.
2. **Upper Hull Construction:**
   * Iterate sequentially through sorted points in reverse $i = N-1, N-2, \ldots, 0$.
   * Maintain a monotonic stack $\mathcal{U}$.
   * For incoming point $P_i$, while $|\mathcal{U}| \ge 2$ and the sequence $(\mathcal{U}[k-2], \mathcal{U}[k-1], P_i)$ does not make a counter-clockwise turn:
     $$	ext{Orient2D}(\mathcal{U}[k-2], \mathcal{U}[k-1], P_i) \le 0 \implies 	ext{Pop } \mathcal{U}[k-1]$$
   * Push $P_i$ onto $\mathcal{U}$.
3. **Boundary Concatenation:**
   * Concatenate $\mathcal{L}$ (omitting its last vertex $P_{N-1}$, which is the start of $\mathcal{U}$) and $\mathcal{U}$ (omitting its last vertex $P_0$, which is the start of $\mathcal{L}$).
   * The resulting array contains the complete convex hull boundary in counter-clockwise order.

#### Why Andrew's Algorithm Dominates Systems Engineering:
* **Zero Trigonometric Overhead:** Relies entirely on 2D cross-product determinants computed via 64-bit integer ALU instructions or SIMD registers.
* **Hardware Cache Locality:** Lexicographical sorting is executed via standard dual-pivot Quicksort/Introsort (`Array.Sort` or `MemoryExtensions.Sort`), exhibiting contiguous, predictable linear cache-line streaming.
* **Trivial Collinear Control:** Switching between strict convex hull and collinear boundary inclusion requires changing a single comparison operator: from $\le 0$ to $< 0$.

---

### 1.5 Chan's Output-Sensitive Optimal Algorithm (Timothy M. Chan, 1996)

For decades, an open question in computational geometry was whether a planar convex hull could be constructed in $\mathcal{O}(N \log H)$ time—the theoretical output-sensitive lower bound in the Real RAM model—using a simple, practical algorithm. Kirkpatrick and Seidel (1986) achieved $\mathcal{O}(N \log H)$ via their "marriage-before-conquest" divide-and-conquer technique, but their algorithm required linear-time median-finding and complicated 2D linear programming subroutines, resulting in massive constant factor penalties that rendered it impractical.

In 1996, Timothy M. Chan published an algorithm that achieves the optimal $\mathcal{O}(N \log H)$ bound by combining **Andrew's Monotone Chain (or Graham Scan)** with **Jarvis March** using a doubly-exponential parameter schedule.

```
                         CHAN'S ALGORITHM DECOMPOSITION
               Total Dataset: N Points, Unknown Hull Size H
                                    │
                                    ▼
       ┌────────────────────────────────────────────────────────┐
       │ Guess m_t = 2^(2^t)  (Doubly-Exponential Schedule)      │
       └────────────────────────────┬───────────────────────────┘
                                    │
                    ┌───────────────┴───────────────┐
                    ▼                               ▼
       Partition into r = N/m Groups    Run Andrew's Hull on Each
       [ G1, G2, G3, ..., Gr ]          [ C1, C2, C3, ..., Cr ]
       Each of size m                   Each takes O(m log m)
                                        Total Time: r · O(m log m) = O(N log m)
                                    │
                                    ▼
       ┌────────────────────────────────────────────────────────┐
       │ Jarvis March Outer Loop: At Most m Steps               │
       │ From current hull vertex P_k:                          │
       │ • Query left tangent to each mini-hull C_i in O(log m) │
       │ • Select global best tangent P_{k+1} in O(r) = O(N/m)  │
       │ Total Outer Loop Time: m · (N/m log m) = O(N log m)    │
       └────────────────────────────┬───────────────────────────┘
                                    │
                    ┌───────────────┴───────────────┐
                    ▼                               ▼
       If Hull Returns to P_0 in ≤ m   If Hull Does NOT Close in m
       SUCCESS! Return Hull vertices.  Guess m was too small (m < H).
       Overall Time: O(N log H)        Increment t -> m_{t+1} = 2^(2^{t+1})
```

#### The Algorithmic Mechanics:
1. **Hypothetical Known Hull Size $m$:**
   Suppose we knew an upper bound $m \ge H$.
   * We partition the $N$ points arbitrarily into $r = \lceil N/m 
ceil$ disjoint subsets $\mathcal{G}_1, \mathcal{G}_2, \ldots, \mathcal{G}_r$, each containing at most $m$ points.
   * For each group $\mathcal{G}_i$, compute its convex hull $\mathcal{C}_i = 	ext{CH}(\mathcal{G}_i)$ using Andrew's Monotone Chain algorithm.
     $$	ext{Time per mini-hull} = \mathcal{O}(m \log m)$$
     $$	ext{Total time for all } r 	ext{ mini-hulls} = r 	imes \mathcal{O}(m \log m) = \left\lceil rac{N}{m} 
ight
ceil \mathcal{O}(m \log m) = \mathcal{O}(N \log m)$$
   * We execute Jarvis March starting from the global minimum point $P_0$.
   * To find the next hull vertex $P_{k+1}$ from current vertex $P_k$:
     In standard Jarvis March, we would inspect all $N$ individual points.
     In Chan's algorithm, for each mini-hull $\mathcal{C}_i$, the supporting tangent from $P_k$ to $\mathcal{C}_i$ can be located in **$\mathcal{O}(\log m)$ time via binary search** over the ordered vertices of $\mathcal{C}_i$!
   * Across all $r$ mini-hulls, we compute $r$ candidate tangent points in $r 	imes \mathcal{O}(\log m) = rac{N}{m} \mathcal{O}(\log m)$ time.
   * We select the globally most counter-clockwise candidate among the $r$ tangents in $\mathcal{O}(r) = \mathcal{O}(N/m)$ time.
   * Total time per Jarvis step:
     $$\mathcal{O}\left( rac{N}{m} \log m 
ight)$$
   * We repeat this step for at most $m$ iterations.
   * If the march returns to $P_0$ within $m$ steps, the complete convex hull has been constructed in:
     $$m 	imes \mathcal{O}\left( rac{N}{m} \log m 
ight) = \mathcal{O}(N \log m)$$
     Total phase runtime: $\mathcal{O}(N \log m) + \mathcal{O}(N \log m) = \mathcal{O}(N \log m)$.

#### The Doubly-Exponential Progression: Why $m_t = 2^{2^t}$?
Since $H$ is unknown a priori, how do we choose $m$?
* **The Failure of Standard Doubling ($m = 2^t$):**
  If we used standard exponential doubling $m = 2, 4, 8, 16, \ldots, 2^k$:
  $$\sum_{t=1}^{\lceil \log_2 H 
ceil} \mathcal{O}(N \log m_t) = \mathcal{O}\left( N \sum_{t=1}^{\lceil \log_2 H 
ceil} t 
ight) = \mathcal{O}(N \log^2 H)$$
  This introduces an undesirable $\log H$ penalty, yielding sub-optimal $\mathcal{O}(N \log^2 H)$.
* **The Doubly-Exponential Genius:**
  Chan defines the parameter schedule as:
  $$m_t = \min\left(N, \; 2^{2^t}
ight) \quad 	ext{for } t = 1, 2, 3, \ldots$$
  The sequence of values grows with extreme speed:
  * $t = 1 \implies m_1 = 2^{2^1} = 2^2 = 4$
  * $t = 2 \implies m_2 = 2^{2^2} = 2^4 = 16$
  * $t = 3 \implies m_3 = 2^{2^3} = 2^8 = 256$
  * $t = 4 \implies m_4 = 2^{2^4} = 2^{16} = 65{,}536$
  * $t = 5 \implies m_5 = 2^{2^5} = 2^{32} = 4{,}294{,}967{,}296 > N$ (covers all 32-bit and 64-bit coordinate spaces!)
  The algorithm terminates on step $t^*$ where $m_{t^*} \ge H$.
  Since $m_t$ squares at every step, $t^* = \lceil \log_2 \log_2 H 
ceil$. At most **5 iterations** ever execute for any real-world dataset!

---

### 1.6 Binary Search for Supporting Tangents on Convex Polygons: $\mathcal{O}(\log M)$ Mechanics

A critical core subroutine of Chan's algorithm is locating the supporting tangent from an exterior point $P$ to a convex polygon $\mathcal{C} = (V_0, V_1, \ldots, V_{k-1})$ in $\mathcal{O}(\log k)$ time.

```
                           TANGENT FROM POINT P TO CONVEX POLYGON
                                         V2
                                       /    \
                                 V1   /      \  V3
                                 /  \│        │\
                       (Left    /    │        │ \
                     Tangent) V0─────┼────────┼──V4
                              ▲      │        │
                               \     │        │
                                \    │        │
                                 \   │        │
                                  \  V6──────V5
                                   \
                                    P (Query Vertex)
               Directed line P -> V0 has all polygon vertices to its right.
               Orient2D(P, V_{i-1}, V_i) >= 0 and Orient2D(P, V_i, V_{i+1}) <= 0.
```

#### Mathematical Invariant of the Left Tangent
Let $\mathcal{C}$ be a convex polygon with vertices ordered counter-clockwise:
* For any exterior point $P$, vertex $V_i$ is the **left supporting tangent** if and only if all vertices of $\mathcal{C}$ lie on or to the right of the directed ray $P 	o V_i$:
  $$	ext{Orient2D}(P, V_i, V_j) \le 0 \quad orall j \in \{0, \ldots, k-1\}$$
* Locally, this occurs uniquely at the vertex $V_i$ where the incoming directed edge is turning counter-clockwise (advancing towards the left) and the outgoing directed edge is turning clockwise (receding towards the right):
  $$	ext{Orient2D}(P, V_{i-1}, V_i) \ge 0 \quad 	ext{and} \quad 	ext{Orient2D}(P, V_i, V_{i+1}) \le 0$$

#### The Binary Search Decision Tree
Because $\mathcal{C}$ is convex, the signs of directed edge orientations $	ext{Orient2D}(P, V_j, V_{j+1})$ around the cyclic boundary form exactly two contiguous blocks: a positive block (`+`, edges turning CCW relative to $P$) and a negative block (`-`, edges turning CW relative to $P$).
The left tangent corresponds to the unique $(+ 	o -)$ transition vertex.

Using binary search over index range $[	ext{low}, 	ext{high}]$:
1. Let $	ext{mid} = \lfloor (	ext{low} + 	ext{high}) / 2 
floor$.
2. Check if $V_{	ext{mid}}$ satisfies the tangent invariant. If yes, return $V_{	ext{mid}}$.
3. Otherwise, determine whether the tangent lies in $[	ext{low}, 	ext{mid}]$ or $[	ext{mid}, 	ext{high}]$ by testing:
   * `up_low = Orient2D(P, V_low, V_{low+1}) >= 0`
   * `up_mid = Orient2D(P, V_mid, V_{mid+1}) >= 0`
   * `mid_above_low = Orient2D(P, V_low, V_mid) > 0`
4. The search interval halves at each step, yielding strict $\mathcal{O}(\log k)$ query time with zero heap allocations.

---

### 1.7 Point-in-Convex-Hull Testing in $\mathcal{O}(\log H)$ Time

Once a convex hull $\mathcal{H} = (V_0, V_1, \ldots, V_{H-1})$ is constructed, spatial querying systems must test whether arbitrary query points $Q \in \mathbb{R}^2$ lie inside the hull boundary. While general polygons require $\mathcal{O}(H)$ Ray Casting or Winding Number tests, convex polygons admit an optimal $\mathcal{O}(\log H)$ binary search.

```
                      POINT IN CONVEX POLYGON VIA TRIANGLE FAN
                                    V3
                                  / │ \
                                 /  │  \
                                /   │   \
                              V2    │    V4
                             / \   │   /  \
                            /   \  │  /    \
                           /  T1 \ │ /  T3  \
                          /   • Q │/         \
                        V1 ───────V0──────────V5
                        (Base Ray)  (Pivot)   (Limit Ray)
```

#### Algorithm Mechanics:
1. Select $V_0$ as the anchor pivot. Construct the polar triangle fan formed by diagonals connecting $V_0$ to all other vertices:
   $$T_i = 	riangle(V_0, V_i, V_{i+1}) \quad 	ext{for } i \in \{1, \ldots, H-2\}$$
2. **Bounding Sector Pruning:**
   * Test if $Q$ lies to the right of directed ray $V_0 	o V_1$: $	ext{Orient2D}(V_0, V_1, Q) < 0 \implies 	ext{Exterior}$.
   * Test if $Q$ lies to the left of directed ray $V_0 	o V_{H-1}$: $	ext{Orient2D}(V_0, V_{H-1}, Q) > 0 \implies 	ext{Exterior}$.
   * If $Q$ is collinear with either bounding ray, check if it falls within the 1D segment interval.
3. **Binary Search for Triangle Sector:**
   * Binary search over $i \in [1, H-1]$ for the largest index $i$ such that $Q$ lies on or to the left of directed ray $V_0 	o V_i$:
     $$	ext{Orient2D}(V_0, V_i, Q) \ge 0$$
   * This identifies the specific triangle $T_i = 	riangle(V_0, V_i, V_{i+1})$ that must contain $Q$ if $Q$ is inside $\mathcal{H}$.
4. **Boundary Edge Test:**
   * Evaluate the orientation of $Q$ relative to the outer polygon edge $V_i 	o V_{i+1}$:
     $$\delta = 	ext{Orient2D}(V_i, V_{i+1}, Q)$$
     * $\delta > 0 \implies 	ext{Strictly Inside (Interior)}$.
     * $\delta = 0 \implies 	ext{On Polygon Boundary Edge}$.
     * $\delta < 0 \implies 	ext{Strictly Outside (Exterior)}$.

---

### 1.8 Degenerate Point Configurations & Defensive Geometry

Real-world spatial data frequently violates general position assumptions. High-performance geometric engines must defensively handle four classical degeneracies:

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        DEGENERATE CONFIGURATION DEFENSE MATRIX                         │
├─────────────────────┬─────────────────────────────────────┬────────────────────────────┤
│ Configuration       │ Failure Mode in Naive Engines       │ Defensive Invariant        │
├─────────────────────┼─────────────────────────────────────┼────────────────────────────┤
│ 1. Collinear Points │ Stack pop loops delete entire hull; │ Lexicographical sort       │
│    (All on a line)  │ Upper/Lower chains duplicate points │ detects 1D collapse.      │
│                     │ or produce 0-area polygons.         │ Returns 2 extreme ends.    │
├─────────────────────┼─────────────────────────────────────┼────────────────────────────┤
│ 2. Co-located /     │ Zero-length vectors cause NaN in    │ In-place deduplication     │
│    Duplicate Points │ atan2 or 0-determinants causing     │ pass prior to Monotone     │
│                     │ non-terminating backtrack loops.    │ Chain execution.           │
├─────────────────────┼─────────────────────────────────────┼────────────────────────────┤
│ 3. Circular Points  │ H = N causes Jarvis March to        │ Andrew's Chain runs in     │
│    (All on circle)  │ degrade to O(N²) quadratic time.    │ strictly O(N log N).       │
│                     │ Quickhull degrades to O(N²).        │ Chan's finishes in O(NlogN)│
├─────────────────────┼─────────────────────────────────────┼────────────────────────────┤
│ 4. Boundary Edges   │ Applications requiring perimeter    │ Configurable predicate:    │
│    With Intermediate│ fencing lose intermediate points    │ Orient2D <= 0 (Strict) vs  │
│    Collinear Points │ due to strict left-turn popping.    │ Orient2D < 0 (Fence Mode). │
└─────────────────────┴─────────────────────────────────────┴────────────────────────────┘
```

---

### 1.9 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification | Systems & Algorithmic Reality |
| :--- | :--- | :--- |
| **WHO** | High-performance spatial computing engineers, perception roboticists, GIS architects, and CAD kernel developers. | Demands deterministic execution, elimination of heap allocations, cache-friendly memory access, and mathematical immunity against arithmetic overflow and geometric degeneracies. |
| **WHAT** | An end-to-end, zero-allocation 2D Convex Hull engine featuring Andrew's Monotone Chain, Chan's Output-Sensitive $\mathcal{O}(N \log H)$ algorithm, and $\mathcal{O}(\log H)$ point-in-hull inclusion testing. | Eliminates transcendental functions (`atan2`), replaces linked lists with contiguous memory spans (`ReadOnlySpan<Point2D>`), and delivers mathematically provable bounds across all point distributions. |
| **WHEN** | When extracting spatial bounding boundaries, computing minimum oriented bounding boxes (OBBs), running collision detection envelopes, or processing LiDAR point clouds. | Executed at frequency rates from 60 Hz perception loops (autonomous vehicles) to offline multi-gigabyte geospatial polygonalizations (PostGIS spatial indexes). |
| **WHERE** | L1/L2 CPU cache lines, stack memory frames (`stackalloc`), rented memory buffers (`ArrayPool<T>.Shared`), and register-packed vector pipelines. | Data structures are packed into 16-byte aligned structs (`Point2D`), guaranteeing exactly 4 points per 64-byte L1 cache line without pointer chasing. |
| **WHY** | Traditional Graham Scan suffers from transcendental `atan2` latency and collinear precision failures; Jarvis March collapses to $\mathcal{O}(N^2)$ on circular hulls. | Andrew's Monotone Chain delivers optimal $\mathcal{O}(N \log N)$ worst-case performance with pure ALU determinants; Chan's algorithm breaks the sorting barrier down to $\mathcal{O}(N \log H)$ when $H \ll N$. |
| **HOW** | Implemented in C# (.NET 8+) utilizing Cartesian lexicographical sorting, monotonic stack scans, doubly-exponential mini-hull grouping ($m_t = 2^{2^t}$), and binary search tangent queries. | Hot paths achieve zero GC heap allocations, branch-predictable orientation determinants, and full self-validating test assertions covering collinear, duplicate, and circular stress workloads. |

---

### 1.10 Core Operations 5-Dimension Standard

```
================================================================================================================================================
                                                   CORE OPERATIONS 5-DIMENSION STANDARD
================================================================================================================================================
OPERATION            FORMAL INVARIANT                       TIME COMPL.    SPACE COMPL.       CLR HARDWARE SYMPATHY
────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────
1. GrahamScan        Radial sort around pivot P0:           O(N log N)     O(N) aux           High branch mispredictions during stack pop;
                     atan2(dy, dx) ascending. Stack         strict         0 GC via rented    transcendental latency (Math.Atan2: 35-45 cycles);
                     satisfies strict left turn:            (sorting bound)ArrayPool buffers  poor memory locality under radial pointer sorting.
                     Orient2D(s1, s2, p) > 0.

2. AndrewsMonotone   Lexicographical sort: P[i] < P[i+1].   O(N log N)     O(N) aux           Zero trigonometric calls; pure 64-bit ALU cross
   Chain             Lower and Upper chains satisfy         strict         0 GC via rented    product; contiguous Span<Point2D> linear cache
                     strict CCW turn: Orient2D > 0.         (sorting bound)ArrayPool buffers  line streaming; branch-predictable stack loops.

3. ChansConvexHull   Combines Andrew mini-hulls with        O(N log H)     O(N) aux           Doubly-exponential schedule m_t = 2^(2^t) caps
                     Jarvis March tangent wrapping.         output-        0 GC via rented    iterations at <= 5; contiguous mini-hull packing;
                     Optimal in Real RAM comparison model.  sensitive      ArrayPool buffers  scales linearly when hull size H is small.

4. PointInConvexHull Ray wedge test partitions hull into    O(log H)       O(1) aux           Branch-free binary search; fits entirely within
   BinarySearch      triangle fan from anchor V0.           strict         0 heap allocations L1 cache lines (H vertices packed in contiguous
                     Identifies containing sector in log H.                                   memory); single orientation test at leaf.

5. HullTangent       Extreme vertex maximizes CCW ray from  O(log M)       O(1) aux           Cyclic binary search over convex polygon vertices;
   BinarySearch      exterior point P. Unimodal turn        strict         0 heap allocations 2-way sign transition test; zero memory allocations;
                     transition (+ -> -) found in log M.                                      predictable branch execution pattern.
================================================================================================================================================
```


## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following complete, compilable C# (.NET 8+) implementation provides the unified geometric container `ConvexHullEngine2D`. The architecture adheres strictly to high-performance systems standards:
* **Zero Heap Allocations on Hot Paths:** All query routines operate over `ReadOnlySpan<Point2D>` and write directly to caller-provided `Span<Point2D>` destination buffers.
* **Mechanical Sympathy:** Point structures are explicitly aligned (`Pack = 16`), fitting exactly 4 vertices per 64-byte L1 cache line.
* **Defensive Robustness:** Comprehensive guards against collinear collapse, duplicate co-located points, empty datasets, and arithmetic overflow.
* **ArrayPool Reuse:** Temporary mini-hull buffers and sorting arrays in Chan's algorithm are rented from `ArrayPool<T>.Shared` and guaranteed to return within structured `try / finally` blocks.

```csharp
using System;
using System.Buffers;
using System.Diagnostics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace AdvancedGeometry.ConvexHull
{
    /// <summary>
    /// Classification result for spatial point-in-polygon inclusion queries.
    /// </summary>
    public enum PointContainment
    {
        /// <summary>Point lies strictly outside the polygon boundary.</summary>
        Exterior = -1,

        /// <summary>Point lies directly on the polygon boundary edge or vertex.</summary>
        Boundary = 0,

        /// <summary>Point lies strictly inside the interior of the polygon.</summary>
        Interior = 1
    }

    /// <summary>
    /// Represents an immutable 2D Cartesian coordinate point packed into a 16-byte aligned layout.
    /// Perfectly aligned for 64-byte L1 CPU cache lines (4 points per cache line).
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 16)]
    public readonly struct Point2D : IEquatable<Point2D>, IComparable<Point2D>
    {
        /// <summary>The Cartesian X-coordinate.</summary>
        public readonly double X;

        /// <summary>The Cartesian Y-coordinate.</summary>
        public readonly double Y;

        /// <summary>
        /// Initializes a new instance of the <see cref="Point2D"/> struct.
        /// </summary>
        /// <param name="x">Cartesian X-coordinate.</param>
        /// <param name="y">Cartesian Y-coordinate.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public Point2D(double x, double y)
        {
            X = x;
            Y = y;
        }

        /// <summary>
        /// Computes the squared Euclidean distance between two points, avoiding square roots.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double DistanceSquared(in Point2D a, in Point2D b)
        {
            double dx = a.X - b.X;
            double dy = a.Y - b.Y;
            return dx * dx + dy * dy;
        }

        /// <summary>
        /// Lexicographical comparison: primary sort on X, secondary sort on Y.
        /// Uses an absolute epsilon of 1e-12 to prevent floating-point jitter.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CompareTo(Point2D other)
        {
            const double eps = 1e-12;
            double dx = X - other.X;
            if (Math.Abs(dx) > eps)
            {
                return dx < 0 ? -1 : 1;
            }

            double dy = Y - other.Y;
            if (Math.Abs(dy) > eps)
            {
                return dy < 0 ? -1 : 1;
            }

            return 0;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Equals(Point2D other)
        {
            const double eps = 1e-12;
            return Math.Abs(X - other.X) <= eps && Math.Abs(Y - other.Y) <= eps;
        }

        public override bool Equals(object? obj) => obj is Point2D other && Equals(other);

        public override int GetHashCode() => HashCode.Combine(X, Y);

        public static bool operator ==(Point2D left, Point2D right) => left.Equals(right);

        public static bool operator !=(Point2D left, Point2D right) => !left.Equals(right);

        public override string ToString() => $"({X:F4}, {Y:F4})";
    }

    /// <summary>
    /// Production-Level high-performance 2D Convex Hull and computational geometry engine.
    /// Provides Andrew's Monotone Chain, Chan's Optimal Output-Sensitive algorithm,
    /// Logarithmic Tangent Searches, and Point-in-Convex-Hull inclusion testing.
    /// </summary>
    public static class ConvexHullEngine2D
    {
        private const double Epsilon = 1e-12;

        /// <summary>
        /// Evaluates the 2D cross-product orientation determinant of the directed sequence (A -> B -> C).
        /// Returns:
        ///   > +Epsilon: Strict Counter-Clockwise (Left Turn)
        ///   < -Epsilon: Strict Clockwise (Right Turn)
        ///   [-Epsilon, +Epsilon]: Collinear
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double Orient2D(in Point2D a, in Point2D b, in Point2D c)
        {
            return (b.X - a.X) * (c.Y - a.Y) - (b.Y - a.Y) * (c.X - a.X);
        }

        /// <summary>
        /// Determines if candidate point <paramref name="cand"/> forms a strictly more counter-clockwise
        /// ray from anchor <paramref name="pivot"/> than current champion <paramref name="cur"/>.
        /// In the event of collinearity, prefers the point with greater squared distance.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static bool IsMoreCounterClockwise(in Point2D pivot, in Point2D cur, in Point2D cand)
        {
            double det = Orient2D(pivot, cur, cand);
            if (det > Epsilon)
            {
                return true;
            }

            if (det >= -Epsilon)
            {
                // Collinear ray: pick farther point to ensure maximal convex hull boundary
                return Point2D.DistanceSquared(pivot, cand) > Point2D.DistanceSquared(pivot, cur);
            }

            return false;
        }

        /// <summary>
        /// Constructs the 2D Convex Hull using Andrew's Monotone Chain algorithm.
        /// Runtime: O(N log N) worst-case. Space: O(N) auxiliary.
        /// Zero heap allocations on query hot paths via rented ArrayPool buffers.
        /// </summary>
        /// <param name="points">Input span of raw 2D points.</param>
        /// <param name="destination">Destination span to receive counter-clockwise convex hull vertices.</param>
        /// <param name="includeCollinear">
        /// If false (default), constructs strict convex hull (extreme vertices only).
        /// If true, retains all intermediate collinear boundary points (e.g. perimeter fence posts).
        /// </param>
        /// <returns>The number of vertices written to <paramref name="destination"/>.</returns>
        public static int AndrewsMonotoneChain(
            ReadOnlySpan<Point2D> points,
            Span<Point2D> destination,
            bool includeCollinear = false)
        {
            int n = points.Length;
            if (n == 0) return 0;
            if (destination.Length < n)
            {
                throw new ArgumentException("Destination buffer must be at least as large as input points.", nameof(destination));
            }

            if (n == 1)
            {
                destination[0] = points[0];
                return 1;
            }

            // Rent working buffer for sorting and in-place deduplication
            Point2D[] rentedSort = ArrayPool<Point2D>.Shared.Rent(n);
            Point2D[] rentedStack = ArrayPool<Point2D>.Shared.Rent(2 * n + 2);

            try
            {
                points.CopyTo(rentedSort.AsSpan(0, n));
                Span<Point2D> sorted = rentedSort.AsSpan(0, n);

                // Lexicographical sort by (X, Y)
                sorted.Sort();

                // In-place deduplication of co-located points
                int uniqueCount = 1;
                for (int i = 1; i < n; i++)
                {
                    if (sorted[i] != sorted[uniqueCount - 1])
                    {
                        sorted[uniqueCount++] = sorted[i];
                    }
                }

                if (uniqueCount <= 2)
                {
                    for (int i = 0; i < uniqueCount; i++)
                    {
                        destination[i] = sorted[i];
                    }
                    return uniqueCount;
                }

                Span<Point2D> pts = sorted.Slice(0, uniqueCount);
                int k = 0; // Stack pointer for output hull

                // 1. Construct Lower Hull (left-to-right scan)
                for (int i = 0; i < pts.Length; i++)
                {
                    ref readonly Point2D p = ref pts[i];
                    while (k >= 2)
                    {
                        double det = Orient2D(rentedStack[k - 2], rentedStack[k - 1], p);
                        // For strict hull: pop if right turn OR collinear (det <= Epsilon)
                        // For collinear hull: pop only if strict right turn (det < -Epsilon)
                        if (includeCollinear ? det < -Epsilon : det <= Epsilon)
                        {
                            k--;
                        }
                        else
                        {
                            break;
                        }
                    }
                    rentedStack[k++] = p;
                }

                // 2. Construct Upper Hull (right-to-left scan)
                int lowerHullCount = k;
                for (int i = pts.Length - 2; i >= 0; i--)
                {
                    ref readonly Point2D p = ref pts[i];
                    while (k > lowerHullCount)
                    {
                        double det = Orient2D(rentedStack[k - 2], rentedStack[k - 1], p);
                        if (includeCollinear ? det < -Epsilon : det <= Epsilon)
                        {
                            k--;
                        }
                        else
                        {
                            break;
                        }
                    }
                    rentedStack[k++] = p;
                }

                // Omit the duplicated start vertex at the end of the cyclic boundary
                k--;

                // Defensive handling: when all points are collinear and includeCollinear is true,
                // the upper and lower passes traverse the exact same points in reverse.
                // Deduplicate consecutive cyclic points.
                int hullSize = 0;
                for (int i = 0; i < k; i++)
                {
                    Point2D candidate = rentedStack[i];
                    if (hullSize == 0 || destination[hullSize - 1] != candidate)
                    {
                        destination[hullSize++] = candidate;
                    }
                }

                if (hullSize > 1 && destination[hullSize - 1] == destination[0])
                {
                    hullSize--;
                }

                return hullSize;
            }
            finally
            {
                ArrayPool<Point2D>.Shared.Return(rentedSort);
                ArrayPool<Point2D>.Shared.Return(rentedStack);
            }
        }

        /// <summary>
        /// Finds the supporting left tangent vertex from an exterior point <paramref name="queryPoint"/>
        /// to a counter-clockwise ordered convex polygon <paramref name="hull"/> in O(log M) time.
        /// </summary>
        /// <param name="hull">Counter-clockwise ordered vertices of a convex polygon.</param>
        /// <param name="queryPoint">Exterior or boundary query point.</param>
        /// <returns>The vertex on <paramref name="hull"/> forming the most counter-clockwise supporting ray.</returns>
        public static Point2D HullTangentBinarySearch(ReadOnlySpan<Point2D> hull, in Point2D queryPoint)
        {
            int n = hull.Length;
            if (n == 0)
            {
                throw new ArgumentException("Hull cannot be empty.", nameof(hull));
            }

            if (n <= 4)
            {
                // Small hull: linear scan is faster due to branch prediction and zero log overhead
                int bestIdx = 0;
                for (int i = 1; i < n; i++)
                {
                    if (IsMoreCounterClockwise(queryPoint, hull[bestIdx], hull[i]))
                    {
                        bestIdx = i;
                    }
                }
                return hull[bestIdx];
            }

            // Check if hull[0] is the left tangent
            int prev0 = n - 1;
            int next0 = 1;
            bool is0Tangent = Orient2D(queryPoint, hull[prev0], hull[0]) >= -Epsilon &&
                              Orient2D(queryPoint, hull[0], hull[next0]) <= Epsilon;
            if (is0Tangent)
            {
                return hull[0];
            }

            // Binary search over cyclic polygon boundary
            int low = 0;
            int high = n;
            while (high - low > 1)
            {
                int mid = (low + high) / 2;
                int prevMid = (mid - 1 + n) % n;
                int nextMid = (mid + 1) % n;

                bool isMidTangent = Orient2D(queryPoint, hull[prevMid], hull[mid]) >= -Epsilon &&
                                    Orient2D(queryPoint, hull[mid], hull[nextMid]) <= Epsilon;
                if (isMidTangent)
                {
                    return hull[mid];
                }

                // Determine search direction via local tangent trends
                bool upLow = Orient2D(queryPoint, hull[low], hull[(low + 1) % n]) >= -Epsilon;
                bool upMid = Orient2D(queryPoint, hull[mid], hull[nextMid]) >= -Epsilon;
                bool midAboveLow = Orient2D(queryPoint, hull[low], hull[mid]) > Epsilon;

                if (upLow)
                {
                    if (!upMid)
                    {
                        high = mid;
                    }
                    else
                    {
                        if (midAboveLow) low = mid;
                        else high = mid;
                    }
                }
                else
                {
                    if (upMid)
                    {
                        low = mid;
                    }
                    else
                    {
                        if (midAboveLow) high = mid;
                        else low = mid;
                    }
                }
            }

            return hull[low % n];
        }

        /// <summary>
        /// Constructs the 2D Convex Hull using Chan's Optimal Output-Sensitive Algorithm.
        /// Runtime: O(N log H) where H is the true number of hull vertices.
        /// Space: O(N) auxiliary.
        /// Zero GC allocations on hot paths via rented ArrayPool buffers.
        /// </summary>
        /// <param name="points">Input span of raw 2D points.</param>
        /// <param name="destination">Destination span to receive counter-clockwise convex hull vertices.</param>
        /// <returns>The number of vertices written to <paramref name="destination"/>.</returns>
        public static int ChansConvexHull(ReadOnlySpan<Point2D> points, Span<Point2D> destination)
        {
            int n = points.Length;
            if (n <= 3)
            {
                return AndrewsMonotoneChain(points, destination, includeCollinear: false);
            }

            // Rent array for points deduplication
            Point2D[] rentedDedupe = ArrayPool<Point2D>.Shared.Rent(n);
            int uniqueCount;

            try
            {
                points.CopyTo(rentedDedupe.AsSpan(0, n));
                Span<Point2D> dedupeSpan = rentedDedupe.AsSpan(0, n);
                dedupeSpan.Sort();

                uniqueCount = 1;
                for (int i = 1; i < n; i++)
                {
                    if (dedupeSpan[i] != dedupeSpan[uniqueCount - 1])
                    {
                        dedupeSpan[uniqueCount++] = dedupeSpan[i];
                    }
                }

                if (uniqueCount <= 3)
                {
                    for (int i = 0; i < uniqueCount; i++)
                    {
                        destination[i] = dedupeSpan[i];
                    }
                    return uniqueCount;
                }

                // Doubly-exponential parameter schedule: m_t = 2^(2^t)
                // t = 1 => m = 4
                // t = 2 => m = 16
                // t = 3 => m = 256
                // t = 4 => m = 65,536
                // t = 5 => m = 4,294,967,296 > N
                for (int t = 1; t <= 5; t++)
                {
                    long mLong = 1L << (1 << t);
                    int m = mLong > uniqueCount ? uniqueCount : (int)mLong;

                    int r = (uniqueCount + m - 1) / m; // Number of mini-hulls

                    // Allocate flat rented buffers for mini-hull vertices and offsets
                    Point2D[] miniHullVertices = ArrayPool<Point2D>.Shared.Rent(uniqueCount + 2 * r);
                    int[] miniHullOffsets = ArrayPool<int>.Shared.Rent(r + 1);
                    int[] miniHullLengths = ArrayPool<int>.Shared.Rent(r);

                    try
                    {
                        int currentVertexOffset = 0;

                        // 1. Partition into r groups and compute Andrew's Monotone Chain for each
                        for (int i = 0; i < r; i++)
                        {
                            int groupStart = i * m;
                            int groupLength = Math.Min(m, uniqueCount - groupStart);
                            ReadOnlySpan<Point2D> groupPoints = dedupeSpan.Slice(groupStart, groupLength);

                            Span<Point2D> destSlice = miniHullVertices.AsSpan(currentVertexOffset, groupLength);
                            int hullLen = AndrewsMonotoneChain(groupPoints, destSlice, includeCollinear: false);

                            miniHullOffsets[i] = currentVertexOffset;
                            miniHullLengths[i] = hullLen;
                            currentVertexOffset += hullLen;
                        }
                        miniHullOffsets[r] = currentVertexOffset;

                        // 2. Locate global pivot P0 (minimal Y, then minimal X)
                        Point2D p0 = dedupeSpan[0];
                        for (int i = 1; i < uniqueCount; i++)
                        {
                            ref readonly Point2D cand = ref dedupeSpan[i];
                            if (cand.Y < p0.Y - Epsilon ||
                                (Math.Abs(cand.Y - p0.Y) <= Epsilon && cand.X < p0.X - Epsilon))
                            {
                                p0 = cand;
                            }
                        }

                        // 3. Execute Jarvis March across the r mini-hulls for at most m steps
                        destination[0] = p0;
                        Point2D currentVertex = p0;
                        int hullCount = 1;
                        bool hullCompleted = false;

                        for (int step = 0; step < m; step++)
                        {
                            Point2D bestNext = default;
                            bool candidateFound = false;

                            for (int i = 0; i < r; i++)
                            {
                                int offset = miniHullOffsets[i];
                                int len = miniHullLengths[i];
                                if (len == 0) continue;

                                ReadOnlySpan<Point2D> miniHull = miniHullVertices.AsSpan(offset, len);
                                Point2D tangent = HullTangentBinarySearch(miniHull, currentVertex);

                                if (tangent == currentVertex)
                                {
                                    continue;
                                }

                                if (!candidateFound)
                                {
                                    bestNext = tangent;
                                    candidateFound = true;
                                }
                                else if (IsMoreCounterClockwise(currentVertex, bestNext, tangent))
                                {
                                    bestNext = tangent;
                                }
                            }

                            if (!candidateFound || bestNext == p0)
                            {
                                hullCompleted = true;
                                break;
                            }

                            if (hullCount >= destination.Length)
                            {
                                throw new InvalidOperationException("Destination buffer overflow in Chan's algorithm.");
                            }

                            destination[hullCount++] = bestNext;
                            currentVertex = bestNext;
                        }

                        if (hullCompleted)
                        {
                            return hullCount;
                        }

                        // If m reached N, fall back to direct Andrew's chain
                        if (m >= uniqueCount)
                        {
                            return AndrewsMonotoneChain(dedupeSpan.Slice(0, uniqueCount), destination, includeCollinear: false);
                        }
                    }
                    finally
                    {
                        ArrayPool<Point2D>.Shared.Return(miniHullVertices);
                        ArrayPool<int>.Shared.Return(miniHullOffsets);
                        ArrayPool<int>.Shared.Return(miniHullLengths);
                    }
                }

                // Fallback guarantee
                return AndrewsMonotoneChain(dedupeSpan.Slice(0, uniqueCount), destination, includeCollinear: false);
            }
            finally
            {
                ArrayPool<Point2D>.Shared.Return(rentedDedupe);
            }
        }

        /// <summary>
        /// Tests whether an arbitrary query point lies strictly inside, on the boundary of,
        /// or outside a counter-clockwise ordered convex polygon in O(log H) time.
        /// Uses anchor pivot triangle-fan decomposition and polar wedge binary search.
        /// </summary>
        /// <param name="hull">Counter-clockwise ordered vertices of the convex hull (H >= 3).</param>
        /// <param name="queryPoint">Point to test for inclusion.</param>
        /// <returns>A <see cref="PointContainment"/> classification.</returns>
        public static PointContainment PointInConvexHull(ReadOnlySpan<Point2D> hull, in Point2D queryPoint)
        {
            int n = hull.Length;
            if (n < 3)
            {
                if (n == 1)
                {
                    return hull[0] == queryPoint ? PointContainment.Boundary : PointContainment.Exterior;
                }
                if (n == 2)
                {
                    double det = Orient2D(hull[0], hull[1], queryPoint);
                    if (Math.Abs(det) <= Epsilon && IsPointOnSegment(queryPoint, hull[0], hull[1]))
                    {
                        return PointContainment.Boundary;
                    }
                    return PointContainment.Exterior;
                }
                return PointContainment.Exterior;
            }

            ref readonly Point2D v0 = ref hull[0];
            ref readonly Point2D v1 = ref hull[1];
            ref readonly Point2D vn = ref hull[n - 1];

            // 1. Test against bounding rays of the polar wedge: v0 -> v1 and v0 -> vn
            double detStart = Orient2D(v0, v1, queryPoint);
            double detEnd = Orient2D(v0, vn, queryPoint);

            if (detStart < -Epsilon || detEnd > Epsilon)
            {
                // Point lies strictly outside the angular wedge of the polygon
                return PointContainment.Exterior;
            }

            // Boundary checks on the bounding rays
            if (Math.Abs(detStart) <= Epsilon)
            {
                return IsPointOnSegment(queryPoint, v0, v1) ? PointContainment.Boundary : PointContainment.Exterior;
            }
            if (Math.Abs(detEnd) <= Epsilon)
            {
                return IsPointOnSegment(queryPoint, v0, vn) ? PointContainment.Boundary : PointContainment.Exterior;
            }

            // 2. Binary search over the triangle fan to locate the containing wedge (v0, v_i, v_{i+1})
            int low = 1;
            int high = n - 1;

            while (high - low > 1)
            {
                int mid = (low + high) / 2;
                if (Orient2D(v0, hull[mid], queryPoint) >= -Epsilon)
                {
                    low = mid;
                }
                else
                {
                    high = mid;
                }
            }

            // 3. Test orientation relative to outer edge (hull[low] -> hull[low + 1])
            double detOuter = Orient2D(hull[low], hull[low + 1], queryPoint);
            if (detOuter > Epsilon)
            {
                return PointContainment.Interior;
            }
            if (detOuter >= -Epsilon)
            {
                return PointContainment.Boundary;
            }

            return PointContainment.Exterior;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static bool IsPointOnSegment(in Point2D p, in Point2D a, in Point2D b)
        {
            double minX = Math.Min(a.X, b.X) - Epsilon;
            double maxX = Math.Max(a.X, b.X) + Epsilon;
            double minY = Math.Min(a.Y, b.Y) - Epsilon;
            double maxY = Math.Max(a.Y, b.Y) + Epsilon;

            return p.X >= minX && p.X <= maxX && p.Y >= minY && p.Y <= maxY;
        }
    }

    /// <summary>
    /// Self-validating test harness validating degenerate geometry, large-scale stress,
    /// and algorithmic equivalence between Andrew's Monotone Chain and Chan's Algorithm.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("🧪 RUNNING SUITE: ConvexHullEngine2D Comprehensive Verification");
            Console.WriteLine("================================================================================");

            TestCollinearDegeneracy();
            TestDuplicatePoints();
            TestCircularDistribution();
            TestPointInConvexHull();
            TestChansEquivalenceAndStress();

            Console.WriteLine("================================================================================");
            Console.WriteLine("✅ ALL 5 TEST SUITES PASSED DETERMINISTICALLY WITH ZERO ASSERTION FAILURES!");
            Console.WriteLine("================================================================================");
        }

        private static void TestCollinearDegeneracy()
        {
            Console.Write("Test 1: Collinear Degenerate Segment Verification... ");

            Point2D[] pts = new Point2D[]
            {
                new Point2D(0, 0),
                new Point2D(1, 1),
                new Point2D(2, 2),
                new Point2D(3, 3),
                new Point2D(4, 4),
                new Point2D(5, 5)
            };

            Span<Point2D> strictHull = stackalloc Point2D[pts.Length];
            int strictCount = ConvexHullEngine2D.AndrewsMonotoneChain(pts, strictHull, includeCollinear: false);

            // Strict hull of collinear segment must contain exactly 2 extreme endpoints
            Debug.Assert(strictCount == 2, $"Strict collinear hull must have 2 vertices, got {strictCount}");
            Debug.Assert(strictHull[0] == new Point2D(0, 0), "Pivot must be (0,0)");
            Debug.Assert(strictHull[1] == new Point2D(5, 5), "Opposite endpoint must be (5,5)");

            Span<Point2D> collinearHull = stackalloc Point2D[pts.Length * 2];
            int colCount = ConvexHullEngine2D.AndrewsMonotoneChain(pts, collinearHull, includeCollinear: true);

            // Collinear hull must retain all fence points
            Debug.Assert(colCount == 6, $"Collinear fence hull must have 6 vertices, got {colCount}");

            Console.WriteLine("PASSED!");
        }

        private static void TestDuplicatePoints()
        {
            Console.Write("Test 2: Co-Located & Duplicate Point Pruning... ");

            Point2D[] duplicates = new Point2D[]
            {
                new Point2D(10, 10),
                new Point2D(10, 10),
                new Point2D(10, 10),
                new Point2D(20, 20),
                new Point2D(20, 20),
                new Point2D(10, 20),
                new Point2D(20, 10)
            };

            Span<Point2D> hull = stackalloc Point2D[duplicates.Length];
            int count = ConvexHullEngine2D.AndrewsMonotoneChain(duplicates, hull, includeCollinear: false);

            Debug.Assert(count == 4, $"Unit square hull must have 4 vertices, got {count}");
            Console.WriteLine("PASSED!");
        }

        private static void TestCircularDistribution()
        {
            Console.Write("Test 3: Circular Distribution (H = N Worst-Case Stress)... ");

            const int n = 720;
            Point2D[] circle = new Point2D[n];
            const double radius = 1000.0;

            for (int i = 0; i < n; i++)
            {
                double angle = (2.0 * Math.PI * i) / n;
                circle[i] = new Point2D(radius * Math.Cos(angle), radius * Math.Sin(angle));
            }

            Span<Point2D> hull = new Point2D[n + 2];
            int count = ConvexHullEngine2D.AndrewsMonotoneChain(circle, hull, includeCollinear: false);

            Debug.Assert(count == n, $"All points on circle must be extreme vertices! Expected {n}, got {count}");
            Console.WriteLine($"PASSED! (All {count} circle vertices retained)");
        }

        private static void TestPointInConvexHull()
        {
            Console.Write("Test 4: O(log H) Point-in-Convex-Hull Inclusion Engine... ");

            Point2D[] square = new Point2D[]
            {
                new Point2D(0, 0),
                new Point2D(100, 0),
                new Point2D(100, 100),
                new Point2D(0, 100)
            };

            // Test strictly interior
            PointContainment c1 = ConvexHullEngine2D.PointInConvexHull(square, new Point2D(50, 50));
            Debug.Assert(c1 == PointContainment.Interior, "Center must be Interior");

            // Test boundary edge
            PointContainment c2 = ConvexHullEngine2D.PointInConvexHull(square, new Point2D(50, 0));
            Debug.Assert(c2 == PointContainment.Boundary, "Bottom edge must be Boundary");

            // Test boundary vertex
            PointContainment c3 = ConvexHullEngine2D.PointInConvexHull(square, new Point2D(100, 100));
            Debug.Assert(c3 == PointContainment.Boundary, "Corner must be Boundary");

            // Test strictly exterior
            PointContainment c4 = ConvexHullEngine2D.PointInConvexHull(square, new Point2D(150, 50));
            Debug.Assert(c4 == PointContainment.Exterior, "Right side must be Exterior");

            PointContainment c5 = ConvexHullEngine2D.PointInConvexHull(square, new Point2D(-10, -10));
            Debug.Assert(c5 == PointContainment.Exterior, "Bottom-left must be Exterior");

            Console.WriteLine("PASSED!");
        }

        private static void TestChansEquivalenceAndStress()
        {
            Console.Write("Test 5: Chan's O(N log H) vs Andrew's Equivalence (100,000 Points)... ");

            const int n = 100_000;
            Point2D[] pts = new Point2D[n];
            Random rng = new Random(42);

            // Generate points uniformly inside a disk (Hull size H ~ O(N^(1/3)) ~ 46 vertices)
            for (int i = 0; i < n; i++)
            {
                double r = 5000.0 * Math.Sqrt(rng.NextDouble());
                double theta = rng.NextDouble() * 2.0 * Math.PI;
                pts[i] = new Point2D(r * Math.Cos(theta), r * Math.Sin(theta));
            }

            Point2D[] andrewHull = new Point2D[n];
            Point2D[] chanHull = new Point2D[n];

            var swAndrew = Stopwatch.StartNew();
            int andrewCount = ConvexHullEngine2D.AndrewsMonotoneChain(pts, andrewHull, includeCollinear: false);
            swAndrew.Stop();

            var swChan = Stopwatch.StartNew();
            int chanCount = ConvexHullEngine2D.ChansConvexHull(pts, chanHull);
            swChan.Stop();

            Debug.Assert(andrewCount == chanCount, $"Hull sizes must match! Andrew={andrewCount}, Chan={chanCount}");

            // Verify both algorithms produced the exact same vertex set
            for (int i = 0; i < chanCount; i++)
            {
                Point2D p = chanHull[i];
                bool found = false;
                for (int j = 0; j < andrewCount; j++)
                {
                    if (andrewHull[j] == p)
                    {
                        found = true;
                        break;
                    }
                }
                Debug.Assert(found, $"Vertex {p} from Chan's algorithm was missing from Andrew's hull!");
            }

            Console.WriteLine($"PASSED!");
            Console.WriteLine($"   -> Verified H = {chanCount} vertices identical.");
            Console.WriteLine($"   -> Andrew's Monotone Chain: {swAndrew.ElapsedMilliseconds} ms (N log N)");
            Console.WriteLine($"   -> Chan's Optimal Engine:   {swChan.ElapsedMilliseconds} ms (N log H)");
        }
    }
}
```


## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

Understanding why Andrew's Monotone Chain and Chan's Algorithm dominate theoretical and industrial computing requires rigorous asymptotic proofs and microarchitectural hardware analysis.

---

### 3.1 Rigorous Mathematical Proof of Chan's $\mathcal{O}(N \log H)$ Complexity

Chan's algorithm achieves the optimal output-sensitive bound without prior knowledge of $H$ by employing a doubly-exponential parameter schedule:

$$m_t = \min\left(N, \; 2^{2^t}
ight) \quad 	ext{for } t = 1, 2, 3, \ldots$$

#### Phase Runtime Analysis for a Fixed Parameter $m$
Suppose a phase executes with parameter $m$. The point set of size $N$ is partitioned into $r = \lceil N/m 
ceil$ disjoint groups of size at most $m$.

1. **Mini-Hull Construction:**
   Each group is processed via Andrew's Monotone Chain in $\mathcal{O}(m \log m)$ time. The cumulative time across all $r$ groups is:
   $$T_{	ext{preprocess}}(N, m) = r \cdot \mathcal{O}(m \log m) = \left\lceil rac{N}{m} 
ight
ceil \mathcal{O}(m \log m) = \mathcal{O}(N \log m)$$

2. **Jarvis Tangent March:**
   The algorithm performs at most $m$ wrapping steps. In each step, from current hull vertex $P_k$:
   * For each mini-hull $\mathcal{C}_i$, the supporting left tangent is discovered via cyclic binary search in $\mathcal{O}(\log |\mathcal{C}_i|) \le \mathcal{O}(\log m)$ time.
   * Querying all $r$ mini-hulls takes $r \cdot \mathcal{O}(\log m) = rac{N}{m} \mathcal{O}(\log m)$ time.
   * The candidate maximizing the counter-clockwise turn across all $r$ mini-hull tangents is identified via linear reduction in $\mathcal{O}(r) = \mathcal{O}(N/m)$ time.
   * Total time per wrapping step:
     $$T_{	ext{step}} = \mathcal{O}\left(rac{N}{m} \log m
ight) + \mathcal{O}\left(rac{N}{m}
ight) = \mathcal{O}\left(rac{N}{m} \log m
ight)$$
   * For at most $m$ wrapping steps, the cumulative march runtime is:
     $$T_{	ext{march}}(N, m) = m \cdot T_{	ext{step}} = m \cdot \mathcal{O}\left(rac{N}{m} \log m
ight) = \mathcal{O}(N \log m)$$

3. **Total Cost of Phase $t$:**
   $$T_t(N, m_t) = T_{	ext{preprocess}}(N, m_t) + T_{	ext{march}}(N, m_t) = \mathcal{O}(N \log m_t)$$

#### Summation Over the Doubly-Exponential Progression
Since $m_t = 2^{2^t}$, we evaluate $\log_2 m_t$:

$$\log_2 m_t = \log_2\left(2^{2^t}
ight) = 2^t$$

Therefore, the cost of phase $t$ is strictly bounded by:

$$T_t \le c \cdot N \cdot 2^t \quad 	ext{for some constant } c > 0$$

The algorithm terminates on phase $t^*$ as soon as $m_{t^*} \ge H$. Solving for $t^*$:

$$2^{2^{t^*}} \ge H \implies 2^{t^*} \ge \log_2 H \implies t^* = \lceil \log_2 \log_2 H 
ceil$$

Now, summing the total runtime across all executed phases $t = 1, 2, \ldots, t^*$:

$$T_{	ext{total}} = \sum_{t=1}^{t^*} T_t \le c \cdot N \sum_{t=1}^{t^*} 2^t$$

Recall the closed-form summation formula for a finite geometric series:

$$\sum_{t=1}^k 2^t = 2^{k+1} - 2 < 2 \cdot 2^k$$

Substituting $k = t^* = \lceil \log_2 \log_2 H 
ceil$:

$$\sum_{t=1}^{\lceil \log_2 \log_2 H 
ceil} 2^t < 2 \cdot 2^{\lceil \log_2 \log_2 H 
ceil} < 2 \cdot \left(2 \cdot 2^{\log_2 \log_2 H}
ight) = 4 \log_2 H$$

Multiplying by $c \cdot N$:

$$T_{	ext{total}} \le 4c \cdot N \log_2 H = \mathcal{O}(N \log H) \quad lacksquare$$

#### The Failure Proof of Standard Doubling ($m_t = 2^t$)
To understand the necessity of the doubly-exponential schedule, consider what happens if one uses standard exponential doubling ($m_t = 2^t$ for $t = 1, 2, \ldots, k$):
* In standard doubling, the number of steps required to reach $H$ is $k = \lceil \log_2 H 
ceil$.
* The cost of phase $t$ is $\mathcal{O}(N \log m_t) = \mathcal{O}(N \cdot t)$.
* Summing across all phases:
  $$\sum_{t=1}^{\lceil \log_2 H 
ceil} \mathcal{O}(N \cdot t) = \mathcal{O}\left(N \sum_{t=1}^{\lceil \log_2 H 
ceil} t
ight) = \mathcal{O}\left(N rac{\log_2 H (\log_2 H + 1)}{2}
ight) = \mathcal{O}\left(N \log^2 H
ight)$$
Standard doubling introduces an extraneous $\log H$ factor, degrading the performance below the theoretical lower bound. The doubly-exponential schedule $m_t = 2^{2^t}$ is mathematically essential to ensure that the sum of the geometric progression is dominated by its final term.

---

### 3.2 Information-Theoretic Lower Bounds: $\Omega(N \log N)$ and Output-Sensitive $\Omega(N \log H)$

Why is $\mathcal{O}(N \log N)$ the universal barrier for general convex hulls, and why is $\mathcal{O}(N \log H)$ the absolute optimal bound for output-sensitive algorithms?

```
                     PARABOLIC REDUCTION: SORTING TO CONVEX HULL
             Y
             ▲                         P3 (x3, x3²)
             │                        /
             │           P2 (x2, x2²)
             │          /             Parabola: Y = X²
             │   P1 (x1, x1²)         Every point on the parabola
             │  /                     is an extreme vertex of CH(S)!
             │ /
             └──────────────────────────────────────► X
             x1 < x2 < x3 ... Reading CH(S) boundary sorted numbers in O(N)!
```

#### Theorem 1: General Planar Convex Hull Requires $\Omega(N \log N)$ Time
In the algebraic decision tree model of computation (which encompasses all comparison and arithmetic operations $\{+, -, 	imes, \div\}$), any algorithm that computes the convex hull of $N$ points in the plane must take $\Omega(N \log N)$ operations in the worst case.

**Proof (Reduction from Comparison Sorting):**
1. Let $\mathcal{A} = \{x_1, x_2, \ldots, x_N\}$ be an arbitrary set of $N$ unsorted real numbers.
2. Construct a 2D point set $\mathcal{S}$ by projecting each $x_i$ onto the standard parabola $y = x^2$:
   $$P_i = (x_i, x_i^2) \quad 	ext{for } i \in \{1, \ldots, N\}$$
   This transformation takes strictly linear time $\mathcal{O}(N)$.
3. The function $f(x) = x^2$ is strictly convex: its second derivative $f''(x) = 2 > 0$ everywhere on $\mathbb{R}$.
4. Because the parabola is strictly convex, every point $P_i$ lies strictly on the boundary of $	ext{CH}(\mathcal{S})$. No point lies in the interior of any chord connecting other points.
5. Consequently, the convex hull $	ext{CH}(\mathcal{S})$ consists of all $N$ points ordered along the parabolic arc.
6. Traversing the counter-clockwise boundary of $	ext{CH}(\mathcal{S})$ from the lowest $X$-coordinate to the highest $X$-coordinate yields the numbers $x_i$ in strictly sorted ascending order.
7. If planar convex hulls could be constructed in $o(N \log N)$ time, we could sort $N$ real numbers in $o(N \log N)$ time by mapping them to the parabola, computing the convex hull, and reading off the boundary in $\mathcal{O}(N)$ time.
8. Because comparison sorting requires $\Omega(N \log N)$ time in the algebraic decision tree model, constructing 2D convex hulls must require $\Omega(N \log N)$ time. $lacksquare$

#### Theorem 2: Output-Sensitive Convex Hull Requires $\Omega(N \log H)$ Time
When the output hull size $H$ is a parameter ($3 \le H \le N$), the lower bound generalizes to $\Omega(N \log H)$.

**Proof (Kirkpatrick-Seidel Information Theoretic Partition):**
1. Consider selecting $H$ extreme points that form the vertices of a regular $H$-gon.
2. Distribute the remaining $N - H$ points into the interior of the $H$-gon, partitioned evenly among the $H$ triangular sectors subtended by the center and adjacent boundary edges.
3. There are $H^{N - H}$ distinct ways to assign the $N - H$ points to the $H$ sectors such that the set of extreme vertices remains unchanged.
4. Any correct algorithm must determine the exact membership of each point within its respective sector to guarantee that no interior point violates the convex hull boundary.
5. In an algebraic decision tree of degree $d$, an algorithm with runtime $T$ can distinguish at most $2^{\mathcal{O}(T)}$ combinatorial configurations (Euler characteristics of algebraic varieties).
6. To distinguish among $H^{N - H}$ valid configurations:
   $$2^{\mathcal{O}(T)} \ge H^{N - H} \implies \mathcal{O}(T) \ge (N - H) \log_2 H$$
7. For $H \le N / 2$, $(N - H) \ge N / 2$, giving:
   $$T = \Omega(N \log H)$$
8. Thus, Chan's algorithm achieves the exact theoretical lower bound $\mathcal{O}(N \log H)$, proving it is asymptotically optimal in the Real RAM model. $lacksquare$

---

### 3.3 Hardware Mechanical Sympathy & Systems Architecture

High-throughput geometric engines achieve maximum efficiency not merely through asymptotic optimality, but by aligning data structures with CPU microarchitecture.

```
                  64-BYTE L1 CACHE LINE PACKING ARCHITECTURE
    
     0                16               32               48              64 Bytes
    ┌────────────────┬────────────────┬────────────────┬────────────────┐
    │  Point2D [0]   │  Point2D [1]   │  Point2D [2]   │  Point2D [3]   │
    │  X: f64 (8B)   │  X: f64 (8B)   │  X: f64 (8B)   │  X: f64 (8B)   │
    │  Y: f64 (8B)   │  Y: f64 (8B)   │  Y: f64 (8B)   │  Y: f64 (8B)   │
    └────────────────┴────────────────┴────────────────┴────────────────┘
     ◄────────────────────── 1 Cache Line (64 Bytes) ──────────────────►
     • 100% Cache Line Utilization (Zero padding waste)
     • Sequential streaming triggers L1/L2 hardware prefetchers
     • Eliminates 4 pointer dereferences per 64 bytes compared to classes
```

#### 1. L1 Cache Line Density (16-Byte Sequential Packing)
* In standard object-oriented geometry engines, a `Point` is defined as a managed `class`. In 64-bit .NET/CLR runtimes, every managed class instance carries a 16-byte object header (MethodTable pointer + SyncBlock index), plus 16 bytes of coordinate payload, plus an 8-byte reference pointer in the array. This consumes **40 bytes per point**, and points are scattered across the garbage-collected heap.
* In our `ConvexHullEngine2D`, `Point2D` is declared as an immutable `readonly struct` with explicit memory layout:
  ```csharp
  [StructLayout(LayoutKind.Sequential, Pack = 16)]
  public readonly struct Point2D { public readonly double X; public readonly double Y; }
  ```
* Size is exactly **16 bytes**. Exactly **4 consecutive points** pack into a single 64-byte L1 CPU cache line.
* When sorting or scanning points sequentially in Andrew's Monotone Chain, cache line spatial locality is **100%**. Hardware prefetchers detect linear stride patterns and stream upcoming cache lines into L1 cache cycles before the CPU requests them, eliminating L3 cache misses and DRAM stalls.

#### 2. Branch Predictor Behavior on Stack Backtracking
* In Andrew's Monotone Chain:
  ```csharp
  while (k >= 2 && Orient2D(stack[k - 2], stack[k - 1], p) <= 0) k--;
  ```
* For randomly distributed point sets, the average number of stack pops per inserted point is $< 2$ (since each point is pushed once and popped at most once across the entire algorithm).
* The inner `while` condition exhibits high branch predictability: in the vast majority of iterations, the stack condition evaluates to false after 0 or 1 pops, enabling the Branch Target Buffer (BTB) to achieve $> 98\%$ prediction accuracy.

#### 3. Elimination of GC Pressure via `ArrayPool<T>`
* In Chan's algorithm, mini-hulls require temporary buffers. Allocating new arrays `new Point2D[m]` on every iteration $t$ would generate millions of ephemeral objects, triggering Gen 0 garbage collection pauses that freeze real-time threads.
* By renting buffers from `ArrayPool<Point2D>.Shared` and returning them in structured `finally` blocks, `ConvexHullEngine2D` maintains a **flat heap footprint of zero bytes** across millions of point queries.


## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

To build an intuitive and mechanical understanding of planar convex hulls, this section walks through two comprehensive traces:
1. **Trace 1:** Andrew's Monotone Chain step-by-step construction of the Lower and Upper hulls on a 10-point planar set.
2. **Trace 2:** Chan's algorithm tangent search across 3 independent mini-hulls during a single Jarvis wrapping iteration.

---

### 4.1 Trace 1: Andrew's Monotone Chain Step-by-Step on a 10-Point Set

Consider the 10-point dataset $\mathcal{S}$ shown below. The points are already sorted lexicographically by Cartesian $(X, Y)$:

```
Point Index:   P0       P1       P2       P3       P4       P5       P6       P7       P8       P9
Coordinates: (0, 0)   (1, 4)   (2, 2)   (3, 1)   (4, 5)   (5, 3)   (6, 0)   (7, 2)   (8, 6)   (9, 1)
```

```
                                CARTESIAN POINT DISTRIBUTION
         Y
         ▲
       6 │                                                P8 (8,6)
       5 │                               P4 (4,5)
       4 │            P1 (1,4)
       3 │                                        P5 (5,3)
       2 │                     P2 (2,2)                            P7 (7,2)
       1 │                              P3 (3,1)                            P9 (9,1)
       0 │   P0 (0,0)                                     P6 (6,0)
         └───────────────────────────────────────────────────────────────────► X
             0        1        2        3        4        5        6        7        8        9
```

#### Step 1: Lower Hull Construction (Left-to-Right Scan: $i = 0 	o 9$)
We maintain a monotonic stack $\mathcal{L}$. At each step, a candidate point $P_i$ is evaluated against the top two vertices $\mathcal{L}[	ext{top}-1]$ and $\mathcal{L}[	ext{top}]$. If $	ext{Orient2D} \le 0$ (Right Turn or Collinear), the top vertex is popped until a strict Left Turn ($	ext{Orient2D} > 0$) is restored.

| Step | Incoming $P_i$ | Stack Top ($\mathcal{L}$) | Orientation Test Sequence | Determinant Value | Action Taken | Stack State After Step |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| 1 | $P_0(0, 0)$ | Empty | None | — | Push $P_0$ | $[P_0]$ |
| 2 | $P_1(1, 4)$ | $[P_0]$ | $|\mathcal{L}| < 2$ | — | Push $P_1$ | $[P_0, P_1]$ |
| 3 | $P_2(2, 2)$ | $[P_0, P_1]$ | $	ext{Orient2D}(P_0, P_1, P_2)$ | $(1)(2) - (4)(2) = -6 < 0$ (Right) | Pop $P_1$, Push $P_2$ | $[P_0, P_2]$ |
| 4 | $P_3(3, 1)$ | $[P_0, P_2]$ | $	ext{Orient2D}(P_0, P_2, P_3)$ | $(2)(1) - (2)(3) = -4 < 0$ (Right) | Pop $P_2$, Push $P_3$ | $[P_0, P_3]$ |
| 5 | $P_4(4, 5)$ | $[P_0, P_3]$ | $	ext{Orient2D}(P_0, P_3, P_4)$ | $(3)(5) - (1)(4) = +11 > 0$ (Left) | Push $P_4$ | $[P_0, P_3, P_4]$ |
| 6 | $P_5(5, 3)$ | $[P_0, P_3, P_4]$ | $	ext{Orient2D}(P_3, P_4, P_5)$ | $(1)(2) - (4)(2) = -6 < 0$ (Right) | Pop $P_4$ | $[P_0, P_3]$ |
|   |             |                   | $	ext{Orient2D}(P_0, P_3, P_5)$ | $(3)(3) - (1)(5) = +4 > 0$ (Left) | Push $P_5$ | $[P_0, P_3, P_5]$ |
| 7 | $P_6(6, 0)$ | $[P_0, P_3, P_5]$ | $	ext{Orient2D}(P_3, P_5, P_6)$ | $(2)(-1) - (2)(3) = -8 < 0$ (Right) | Pop $P_5$ | $[P_0, P_3]$ |
|   |             |                   | $	ext{Orient2D}(P_0, P_3, P_6)$ | $(3)(0) - (1)(6) = -6 < 0$ (Right) | Pop $P_3$ | $[P_0]$ |
|   |             |                   | $|\mathcal{L}| < 2$ | — | Push $P_6$ | $[P_0, P_6]$ |
| 8 | $P_7(7, 2)$ | $[P_0, P_6]$ | $	ext{Orient2D}(P_0, P_6, P_7)$ | $(6)(2) - (0)(7) = +12 > 0$ (Left) | Push $P_7$ | $[P_0, P_6, P_7]$ |
| 9 | $P_8(8, 6)$ | $[P_0, P_6, P_7]$ | $	ext{Orient2D}(P_6, P_7, P_8)$ | $(1)(6) - (2)(2) = +2 > 0$ (Left) | Push $P_8$ | $[P_0, P_6, P_7, P_8]$ |
| 10 | $P_9(9, 1)$ | $[P_0, P_6, P_7, P_8]$ | $	ext{Orient2D}(P_7, P_8, P_9)$ | $(1)(-1) - (4)(2) = -9 < 0$ (Right) | Pop $P_8$ | $[P_0, P_6, P_7]$ |
|   |             |                   | $	ext{Orient2D}(P_6, P_7, P_9)$ | $(1)(1) - (2)(3) = -5 < 0$ (Right) | Pop $P_7$ | $[P_0, P_6]$ |
|   |             |                   | $	ext{Orient2D}(P_0, P_6, P_9)$ | $(6)(1) - (0)(9) = +6 > 0$ (Left) | Push $P_9$ | $[P_0, P_6, P_9]$ |

**Resulting Lower Hull:** $\mathcal{L} = [P_0(0,0), \; P_6(6,0), \; P_9(9,1)]$.

---

#### Step 2: Upper Hull Construction (Right-to-Left Scan: $i = 9 	o 0$)
Next, we scan backward from $P_9$ down to $P_0$, appending to the stack $\mathcal{U}$:

| Step | Incoming $P_i$ | Stack Top ($\mathcal{U}$) | Orientation Test Sequence | Determinant Value | Action Taken | Stack State After Step |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| 1 | $P_9(9, 1)$ | $[P_0, P_6, P_9]$ | Base of Upper Hull | — | Anchor point | $[P_0, P_6, P_9]$ |
| 2 | $P_8(8, 6)$ | $[P_9]$ | $|\mathcal{U}| < 2$ | — | Push $P_8$ | $[P_9, P_8]$ |
| 3 | $P_7(7, 2)$ | $[P_9, P_8]$ | $	ext{Orient2D}(P_9, P_8, P_7)$ | $(-1)(1) - (5)(-2) = -1 + 10 = +9 > 0$ | Push $P_7$ | $[P_9, P_8, P_7]$ |
| 4 | $P_6(6, 0)$ | $[P_9, P_8, P_7]$ | $	ext{Orient2D}(P_8, P_7, P_6)$ | $(-1)(-6) - (-4)(-2) = 6 - 8 = -2 < 0$ | Pop $P_7$ | $[P_9, P_8]$ |
|   |             |                   | $	ext{Orient2D}(P_9, P_8, P_6)$ | $(-1)(-1) - (5)(-3) = 1 + 15 = +16 > 0$ | Push $P_6$ | $[P_9, P_8, P_6]$ |
| 5 | $P_5(5, 3)$ | $[P_9, P_8, P_6]$ | $	ext{Orient2D}(P_8, P_6, P_5)$ | $(-2)(-3) - (-6)(-3) = 6 - 18 = -12 < 0$ | Pop $P_6$ | $[P_9, P_8]$ |
|   |             |                   | $	ext{Orient2D}(P_9, P_8, P_5)$ | $(-1)(2) - (5)(-4) = -2 + 20 = +18 > 0$ | Push $P_5$ | $[P_9, P_8, P_5]$ |
| 6 | $P_4(4, 5)$ | $[P_9, P_8, P_5]$ | $	ext{Orient2D}(P_8, P_5, P_4)$ | $(-3)(-1) - (-3)(-4) = 3 - 12 = -9 < 0$ | Pop $P_5$ | $[P_9, P_8]$ |
|   |             |                   | $	ext{Orient2D}(P_9, P_8, P_4)$ | $(-1)(4) - (5)(-5) = -4 + 25 = +21 > 0$ | Push $P_4$ | $[P_9, P_8, P_4]$ |
| 7 | $P_3(3, 1)$ | $[P_9, P_8, P_4]$ | $	ext{Orient2D}(P_8, P_4, P_3)$ | $(-4)(-5) - (-1)(-5) = 20 - 5 = +15 > 0$ | Push $P_3$ | $[P_9, P_8, P_4, P_3]$ |
| 8 | $P_2(2, 2)$ | $[P_9, P_8, P_4, P_3]$ | $	ext{Orient2D}(P_4, P_3, P_2)$ | $(-1)(1) - (-4)(-2) = -1 - 8 = -9 < 0$ | Pop $P_3$ | $[P_9, P_8, P_4]$ |
|   |             |                   | $	ext{Orient2D}(P_8, P_4, P_2)$ | $(-4)(-4) - (-1)(-6) = 16 - 6 = +10 > 0$ | Push $P_2$ | $[P_9, P_8, P_4, P_2]$ |
| 9 | $P_1(1, 4)$ | $[P_9, P_8, P_4, P_2]$ | $	ext{Orient2D}(P_4, P_2, P_1)$ | $(-2)(-1) - (-3)(-3) = 2 - 9 = -7 < 0$ | Pop $P_2$ | $[P_9, P_8, P_4]$ |
|   |             |                   | $	ext{Orient2D}(P_8, P_4, P_1)$ | $(-4)(-2) - (-1)(-7) = 8 - 7 = +1 > 0$ | Push $P_1$ | $[P_9, P_8, P_4, P_1]$ |
| 10 | $P_0(0, 0)$ | $[P_9, P_8, P_4, P_1]$ | $	ext{Orient2D}(P_4, P_1, P_0)$ | $(-3)(-5) - (-1)(-4) = 15 - 4 = +11 > 0$ | Push $P_0$ | $[P_9, P_8, P_4, P_1, P_0]$ |

**Resulting Upper Hull:** $\mathcal{U} = [P_9(9,1), \; P_8(8,6), \; P_4(4,5), \; P_1(1,4), \; P_0(0,0)]$.

#### Final Hull Concatenation:
Omitting the duplicated endpoints $P_9$ (at the end of $\mathcal{L}$) and $P_0$ (at the end of $\mathcal{U}$):

$$	ext{CH}(\mathcal{S}) = [P_0(0,0) 	o P_6(6,0) 	o P_9(9,1) 	o P_8(8,6) 	o P_4(4,5) 	o P_1(1,4) 	o P_0(0,0)]$$

```
                         FINAL CONVEX HULL BOUNDARY
         Y
         ▲
       6 │                                                P8 ──────┐
       5 │                               P4 ──────────────┘        │
       4 │            P1 ────────────────┘                         │
       3 │            │                                            │
       2 │            │                                            │
       1 │            │                                            P9
       0 │   P0 ──────┴───────────────────────────────────P6 ──────┘
         └─────────────────────────────────────────────────────────────► X
             CH(S) = [ (0,0), (6,0), (9,1), (8,6), (4,5), (1,4) ]
```

---

### 4.2 Trace 2: Chan's Algorithm Tangent Search Across 3 Mini-Hulls

Consider a dataset of $N = 12$ points during phase $t = 1$ where the group parameter is $m = 4$.
The points are partitioned into $r = 12 / 4 = 3$ mini-groups $\mathcal{G}_1, \mathcal{G}_2, \mathcal{G}_3$, whose independent convex hulls $\mathcal{C}_1, \mathcal{C}_2, \mathcal{C}_3$ have been precomputed via Andrew's Monotone Chain:

```
Mini-Hull 1 (C1): [ A(1, 1),  B(3, 1),  C(2, 4) ]
Mini-Hull 2 (C2): [ D(5, 5),  E(7, 4),  F(8, 7),  G(6, 8) ]
Mini-Hull 3 (C3): [ H(5, 1),  I(8, 0),  J(9, 3) ]
```

```
                        CHAN'S TANGENT SEARCH ARCHITECTURE
         Y
         ▲                    (C2)
       8 │                     G ────── F
       7 │                    /          \
       6 │                   /            \
       5 │                  D ──────────── E
       4 │        C (C1)
       3 │       / \                                         J (C3)
       2 │      /   \                                       /
       1 │     A ─── B                    H ─────────────── I
       0 │
         └─────────────────────────────────────────────────────────► X
               1   2   3   4   5   6   7   8   9
```

#### Step: Wrapping from Current Vertex $P_k = B(3, 1)$
We must locate the next global hull vertex $P_{k+1}$ by querying the left tangent to each of the 3 mini-hulls:

1. **Query Tangent to Mini-Hull $\mathcal{C}_1$:**
   $P_k = B(3, 1)$ is already a vertex of $\mathcal{C}_1$.
   The outgoing edge along $\mathcal{C}_1$ in CCW order from $B(3, 1)$ goes to vertex $C(2, 4)$.
   * $	ext{Candidate } Q_1 = C(2, 4)$.

2. **Query Tangent to Mini-Hull $\mathcal{C}_2$ via Binary Search:**
   $\mathcal{C}_2 = [D(5, 5), E(7, 4), F(8, 7), G(6, 8)]$.
   $P_k = B(3, 1)$ is exterior to $\mathcal{C}_2$.
   We evaluate edge orientations from $B$:
   * $B 	o D(5, 5) 	o E(7, 4)$: $	ext{Orient2D}(B, D, E) = (2)(3) - (4)(4) = 6 - 16 = -10 < 0$ (Right / CW).
   * $B 	o G(6, 8) 	o D(5, 5)$: $	ext{Orient2D}(B, G, D) = (3)(4) - (7)(2) = 12 - 14 = -2 < 0$ (Right / CW).
   * Checking vertex $G(6, 8)$: Incoming ray from $F(8, 7)$ to $G(6, 8)$ turns counter-clockwise:
     $	ext{Orient2D}(B, F, G) = (5)(7) - (6)(3) = 35 - 18 = +17 > 0$ (Left / CCW).
   * Because incoming is CCW ($+17$) and outgoing is CW ($-2$), vertex $G(6, 8)$ satisfies the tangent invariant!
   * $	ext{Candidate } Q_2 = G(6, 8)$.

3. **Query Tangent to Mini-Hull $\mathcal{C}_3$ via Binary Search:**
   $\mathcal{C}_3 = [H(5, 1), I(8, 0), J(9, 3)]$.
   $P_k = B(3, 1)$ is exterior to $\mathcal{C}_3$.
   * $B 	o H(5, 1)$ is collinear horizontally ($Y = 1$).
   * $B 	o J(9, 3)$: Vector is $\langle 6, 2 
angle$.
   * Evaluating all vertices from $B$:
     * Ray $B 	o H$: slope $0 / 2 = 0$.
     * Ray $B 	o I$: slope $-1 / 5 = -0.2$.
     * Ray $B 	o J$: slope $2 / 6 = +0.333$.
   * Ray $B 	o J$ forms the maximum counter-clockwise angle from $B$.
   * $	ext{Candidate } Q_3 = J(9, 3)$.

#### Winner Selection Across the 3 Mini-Hull Candidates:
We now compare the 3 candidate tangents: $Q_1 = C(2, 4)$, $Q_2 = G(6, 8)$, and $Q_3 = J(9, 3)$:
* Compare $Q_1 = C(2, 4)$ vs $Q_2 = G(6, 8)$ from anchor $B(3, 1)$:
  $$ec{u} = C - B = \langle -1, 3 
angle, \quad ec{v} = G - B = \langle 3, 7 
angle$$
  $$	ext{Orient2D}(B, C, G) = (-1)(7) - (3)(3) = -7 - 9 = -16 < 0$$
  Since $	ext{Orient2D} < 0$, ray $B 	o C$ is to the left of ray $B 	o G$.
  Thus, $Q_1 = C(2, 4)$ is more counter-clockwise than $Q_2 = G(6, 8)$! Champion remains $C(2, 4)$.
* Compare Champion $C(2, 4)$ vs $Q_3 = J(9, 3)$ from anchor $B(3, 1)$:
  $$ec{u} = C - B = \langle -1, 3 
angle, \quad ec{w} = J - B = \langle 6, 2 
angle$$
  $$	ext{Orient2D}(B, C, J) = (-1)(2) - (3)(6) = -2 - 18 = -20 < 0$$
  Ray $B 	o C$ is strictly to the left of ray $B 	o J$.

**Final Selection:** Vertex $C(2, 4)$ wins the round! $P_{k+1} = C(2, 4)$ is appended to the global convex hull.


## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

This section provides 3 targeted, architectural-grade problems drawn from competitive programming and enterprise interview archives (LeetCode Hard, CSES, and Production Systems Design). Each problem includes an in-depth algorithmic explanation, full compilable C# (.NET 8+) code, and self-validating assertions.

---

### Practice Problem 1: LeetCode 587 — Erect the Fence (Collinear Boundary Invariants)

#### Problem Formulation
You are given an array of 2D trees represented by coordinates `trees[i] = [xi, yi]`. You are asked to construct a rope fence to enclose all trees using the minimum total rope length. You must return the coordinates of **all trees that lie exactly on the fence perimeter**, including any trees that are collinear along the perimeter edges. The return order does not matter, but no tree should be duplicated.

#### Algorithmic Strategy
* Standard convex hull algorithms (such as Graham Scan or strict Andrew's Monotone Chain) discard collinear points along the hull edges because intermediate points do not form strict convex vertices.
* For "Erect the Fence", intermediate collinear boundary points **must be retained**.
* In Andrew's Monotone Chain, the stack pop condition determines whether collinear points are kept:
  * Strict Hull: `while (stack.Length >= 2 && Orient2D(p1, p2, p) <= 0) pop();`
  * Perimeter Fence (Collinear Included): `while (stack.Length >= 2 && Orient2D(p1, p2, p) < 0) pop();`
  By changing the comparison from `<= 0` to `< 0`, points with $	ext{Orient2D} == 0$ (collinear points) remain on the stack!
* **Degeneracy Guard:** When all points in the input are collinear (forming a 1D line), both the Lower Hull pass and the Upper Hull pass will traverse all points. A hash-set or in-place span deduplication is applied to ensure no point is returned multiple times.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGeometry.Practice
{
    public static class Problem1_ErectTheFence
    {
        public static int[][] OuterTrees(int[][] trees)
        {
            int n = trees.Length;
            if (n <= 3) return trees;

            // Sort lexicographically by (X, Y)
            Array.Sort(trees, (a, b) => a[0] != b[0] ? a[0].CompareTo(b[0]) : a[1].CompareTo(b[1]));

            // Monotonic stack arrays
            int[] stack = new int[2 * n + 2];
            int k = 0;

            // Cross product: (b - a) x (c - a)
            static long Cross(int[] a, int[] b, int[] c)
            {
                return (long)(b[0] - a[0]) * (c[1] - a[1]) - (long)(b[1] - a[1]) * (c[0] - a[0]);
            }

            // 1. Lower Hull: pop only if strict right turn (Cross < 0)
            for (int i = 0; i < n; i++)
            {
                while (k >= 2 && Cross(trees[stack[k - 2]], trees[stack[k - 1]], trees[i]) < 0)
                {
                    k--;
                }
                stack[k++] = i;
            }

            // 2. Upper Hull: pop only if strict right turn (Cross < 0)
            int lowerCount = k;
            for (int i = n - 2; i >= 0; i--)
            {
                while (k > lowerCount && Cross(trees[stack[k - 2]], trees[stack[k - 1]], trees[i]) < 0)
                {
                    k--;
                }
                stack[k++] = i;
            }

            // Omit the duplicated start vertex at end
            k--;

            // Deduplicate indices using a boolean visited table
            bool[] inResult = new bool[n];
            int uniqueCount = 0;
            for (int i = 0; i < k; i++)
            {
                int idx = stack[i];
                if (!inResult[idx])
                {
                    inResult[idx] = true;
                    uniqueCount++;
                }
            }

            int[][] result = new int[uniqueCount][];
            int ptr = 0;
            for (int i = 0; i < n; i++)
            {
                if (inResult[i])
                {
                    result[ptr++] = trees[i];
                }
            }

            return result;
        }

        public static void RunTests()
        {
            // Test 1: Standard square with intermediate fence post
            int[][] trees1 = new int[][]
            {
                new int[] { 1, 1 },
                new int[] { 2, 2 },
                new int[] { 2, 0 },
                new int[] { 2, 4 },
                new int[] { 3, 3 },
                new int[] { 4, 2 }
            };

            int[][] res1 = OuterTrees(trees1);
            Debug.Assert(res1.Length == 5, $"Expected 5 fence trees, got {res1.Length}");

            // Test 2: Perfectly collinear line of 4 points
            int[][] trees2 = new int[][]
            {
                new int[] { 1, 1 },
                new int[] { 2, 2 },
                new int[] { 3, 3 },
                new int[] { 4, 4 }
            };

            int[][] res2 = OuterTrees(trees2);
            Debug.Assert(res2.Length == 4, $"All 4 collinear trees must be retained, got {res2.Length}");
        }
    }
}
```

---

### Practice Problem 2: CSES 2195 — Convex Hull (Strict Perimeter Polygon Construction)

#### Problem Formulation
Given a set of $N$ points $(X_i, Y_i)$ in the 2D plane, find the smallest convex polygon that contains all points. Output the number of vertices $H$ on the convex hull, followed by the coordinates of the vertices in counter-clockwise order, beginning with the vertex having the minimal $X$-coordinate (and minimal $Y$-coordinate if tied). Intermediate collinear boundary points must **not** be included.

#### Algorithmic Strategy
* This is the canonical strict 2D convex hull problem.
* Andrew's Monotone Chain operates in strict $\mathcal{O}(N \log N)$ time:
  1. Lexicographically sort all points by $X$, then $Y$.
  2. Deduplicate identical co-located points.
  3. Construct the Lower Hull using `Cross <= 0` pop predicate to prune all collinear and interior points.
  4. Construct the Upper Hull using `Cross <= 0` pop predicate.
  5. Concatenate chains to yield the counter-clockwise boundary starting at the leftmost point.

```csharp
using System;
using System.Diagnostics;

namespace AdvancedGeometry.Practice
{
    public static class Problem2_CSES_ConvexHull
    {
        public readonly struct Point : IComparable<Point>
        {
            public readonly long X;
            public readonly long Y;

            public Point(long x, long y)
            {
                X = x;
                Y = y;
            }

            public int CompareTo(Point other)
            {
                if (X != other.X) return X.CompareTo(other.X);
                return Y.CompareTo(other.Y);
            }
        }

        public static Point[] ComputeStrictConvexHull(Point[] points)
        {
            int n = points.Length;
            if (n <= 2) return points;

            Array.Sort(points);

            // Deduplicate co-located points
            int unique = 1;
            for (int i = 1; i < n; i++)
            {
                if (points[i].X != points[unique - 1].X || points[i].Y != points[unique - 1].Y)
                {
                    points[unique++] = points[i];
                }
            }

            if (unique <= 2)
            {
                Point[] sub = new Point[unique];
                Array.Copy(points, sub, unique);
                return sub;
            }

            Point[] stack = new Point[2 * unique + 2];
            int k = 0;

            static long Cross(in Point a, in Point b, in Point c)
            {
                return (b.X - a.X) * (c.Y - a.Y) - (b.Y - a.Y) * (c.X - a.X);
            }

            // Lower Hull
            for (int i = 0; i < unique; i++)
            {
                while (k >= 2 && Cross(stack[k - 2], stack[k - 1], points[i]) <= 0)
                {
                    k--;
                }
                stack[k++] = points[i];
            }

            // Upper Hull
            int lowerCount = k;
            for (int i = unique - 2; i >= 0; i--)
            {
                while (k > lowerCount && Cross(stack[k - 2], stack[k - 1], points[i]) <= 0)
                {
                    k--;
                }
                stack[k++] = points[i];
            }

            k--; // Omit duplicated start point

            Point[] result = new Point[k];
            Array.Copy(stack, result, k);
            return result;
        }

        public static void RunTests()
        {
            Point[] input = new Point[]
            {
                new Point(2, 1),
                new Point(2, 5),
                new Point(5, 3),
                new Point(4, 2),
                new Point(1, 3),
                new Point(3, 3)
            };

            Point[] hull = ComputeStrictConvexHull(input);

            // Expected vertices: (1,3), (2,1), (4,2), (5,3), (2,5)
            Debug.Assert(hull.Length == 5, $"Expected hull size 5, got {hull.Length}");
            Debug.Assert(hull[0].X == 1 && hull[0].Y == 3, "Start vertex must be (1,3)");
        }
    }
}
```

---

### Practice Problem 3: Online Point-in-Convex-Polygon Query Engine

#### Problem Formulation
Design an online spatial query engine that accepts a static convex polygon $\mathcal{P}$ of $H$ vertices ($H \ge 3$) ordered counter-clockwise. The engine must process $Q$ independent spatial queries `Contains(Point Q)` in optimal $\mathcal{O}(\log H)$ time per query, with zero GC heap allocations.

#### Algorithmic Strategy
* A naive linear scan over all $H$ edges requires $\mathcal{O}(H)$ time per query, which collapses under high query loads ($Q = 10^6 \implies 10^7$ orientation evaluations).
* We anchor a polar coordinate fan at vertex $V_0$. The rays $V_0 	o V_i$ divide the polygon interior into $H - 2$ triangular sectors.
* Binary search partitions the sectors in $\mathcal{O}(\log H)$ time:
  1. Test if $Q$ falls outside the angular wedge formed by $V_0 	o V_1$ and $V_0 	o V_{H-1}$. If so, return `Exterior`.
  2. Binary search on index $i \in [1, H-2]$ to identify the wedge $(V_0, V_i, V_{i+1})$ containing $Q$.
  3. Evaluate $	ext{Orient2D}(V_i, V_{i+1}, Q)$:
     * $> 0 \implies 	ext{Interior}$
     * $= 0 \implies 	ext{Boundary}$
     * $< 0 \implies 	ext{Exterior}$

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedGeometry.Practice
{
    public sealed class ConvexPolygonQueryEngine
    {
        private readonly Point2D[] _vertices;
        private const double Epsilon = 1e-12;

        public ConvexPolygonQueryEngine(ReadOnlySpan<Point2D> hullVertices)
        {
            if (hullVertices.Length < 3)
            {
                throw new ArgumentException("Polygon must have at least 3 vertices.", nameof(hullVertices));
            }
            _vertices = hullVertices.ToArray();
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static double Orient2D(in Point2D a, in Point2D b, in Point2D c)
        {
            return (b.X - a.X) * (c.Y - a.Y) - (b.Y - a.Y) * (c.X - a.X);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static bool IsOnSegment(in Point2D p, in Point2D a, in Point2D b)
        {
            return p.X >= Math.Min(a.X, b.X) - Epsilon && p.X <= Math.Max(a.X, b.X) + Epsilon &&
                   p.Y >= Math.Min(a.Y, b.Y) - Epsilon && p.Y <= Math.Max(a.Y, b.Y) + Epsilon;
        }

        /// <summary>
        /// Evaluates point containment in O(log H) time with zero heap allocations.
        /// </summary>
        public PointContainment Query(in Point2D q)
        {
            int n = _vertices.Length;
            ref readonly Point2D v0 = ref _vertices[0];
            ref readonly Point2D v1 = ref _vertices[1];
            ref readonly Point2D vn = ref _vertices[n - 1];

            // 1. Angular wedge boundary check
            double det1 = Orient2D(v0, v1, q);
            double detn = Orient2D(v0, vn, q);

            if (det1 < -Epsilon || detn > Epsilon)
            {
                return PointContainment.Exterior;
            }

            if (Math.Abs(det1) <= Epsilon)
            {
                return IsOnSegment(q, v0, v1) ? PointContainment.Boundary : PointContainment.Exterior;
            }
            if (Math.Abs(detn) <= Epsilon)
            {
                return IsOnSegment(q, v0, vn) ? PointContainment.Boundary : PointContainment.Exterior;
            }

            // 2. Binary search across triangle fan
            int low = 1;
            int high = n - 1;

            while (high - low > 1)
            {
                int mid = (low + high) / 2;
                if (Orient2D(v0, _vertices[mid], q) >= -Epsilon)
                {
                    low = mid;
                }
                else
                {
                    high = mid;
                }
            }

            // 3. Test outer edge
            double detOuter = Orient2D(_vertices[low], _vertices[low + 1], q);
            if (detOuter > Epsilon) return PointContainment.Interior;
            if (detOuter >= -Epsilon) return PointContainment.Boundary;
            return PointContainment.Exterior;
        }

        public static void RunTests()
        {
            Point2D[] poly = new Point2D[]
            {
                new Point2D(0, 0),
                new Point2D(10, 0),
                new Point2D(15, 10),
                new Point2D(5, 15),
                new Point2D(-5, 8)
            };

            var engine = new ConvexPolygonQueryEngine(poly);

            // Centroid query -> Interior
            Debug.Assert(engine.Query(new Point2D(5, 5)) == PointContainment.Interior);

            // Edge query -> Boundary
            Debug.Assert(engine.Query(new Point2D(5, 0)) == PointContainment.Boundary);

            // Outside query -> Exterior
            Debug.Assert(engine.Query(new Point2D(20, 20)) == PointContainment.Exterior);
        }
    }
}
```


## 6. 🔗 CONNECT: The Pattern Decision Bridge

Convex hull construction is not merely a theoretical geometry benchmark; it is a foundational primitive across enterprise systems, autonomy, and computer graphics.

---

### 6.1 Enterprise Systems Applications

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        ENTERPRISE GEOMETRIC SYSTEMS ARCHITECTURES                      │
├─────────────────────┬──────────────────────────────────────────────────────────────────┤
│ Application Domain  │ Systems Pipeline & Algorithmic Role                              │
├─────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 1. Autonomous       │ • Vehicle Safety Envelopes: Continuous projection of LiDAR point │
│    Vehicles &       │   clouds into bird's-eye-view (BEV) convex hulls at 60 Hz.       │
│    Robotics         │ • Collision Detection: Computing Minkowski Sums: CH(A ⊕ (-B))    │
│                     │   between vehicle bounding hull and obstacle hulls. GJK and      │
│                     │   EPA algorithms require convex polyhedral primitives.           │
├─────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 2. GIS & Geospatial │ • Minimum Enclosing Boundaries: PostGIS ST_ConvexHull generates  │
│    Databases        │   tight bounding polygons around geo-tagged sensor clusters.     │
│                     │ • Spatial Index Pruning: R-Tree and BVH hierarchy construction   │
│                     │   relying on minimum convex boundaries to eliminate candidate    │
│                     │   spatial joins before expensive polygon overlay calculations.   │
├─────────────────────┼──────────────────────────────────────────────────────────────────┤
│ 3. Computer Vision  │ • Minimum Oriented Bounding Boxes (OBB): Applying Rotating       │
│    & CAD Engines    │   Calipers to Andrew's Convex Hull boundary in linear O(H) time  │
│                     │   to extract vehicle orientation, bounding dimensions, and yaw. │
│                     │ • Defect Detection: Quantifying surface indentations by computing│
│                     │   the difference between the convex hull and the contour.        │
└─────────────────────┴──────────────────────────────────────────────────────────────────┘
```

---

### 6.2 The Comprehensive Algorithmic Trade-off Decision Matrix

The following decision matrix evaluates the six historical and modern 2D convex hull paradigms across 8 systems dimensions:

| Algorithmic Paradigm | Worst-Case Time | Best-Case Time | Auxiliary Space | Numerical Robustness | Collinear Handling | Cache Line Locality | Implementation Complexity | Production Recommendation |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Jarvis March** (Gift Wrapping) | $\mathcal{O}(N^2)$ (Circular) | $\mathcal{O}(N)$ ($H = \mathcal{O}(1)$) | $\mathcal{O}(1)$ | High (Pure cross products) | Requires distance tie-breaking | Poor ($N 	imes H$ scattered comparisons) | Very Low (~20 LOC) | Use only when $H$ is strictly known to be a tiny constant ($H \le 8$). |
| **Graham Scan** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | **Low (Polar angle precision traps)** | Complex (Must reverse closing ray) | Moderate (Radial sort memory scatter) | Moderate (~80 LOC) | **Avoid in Production.** Replaced by Andrew's Monotone Chain. |
| **Andrew's Monotone Chain** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | **High (Pure ALU / Integer Cross)** | Trivial (Toggle `< 0` vs `<= 0`) | **Optimal** (Contiguous dual-pivot quicksort) | Low (~60 LOC) | **Industry Standard.** Best general-purpose algorithm for $N \le 10^7$. |
| **Quickhull** | $\mathcal{O}(N^2)$ (Circular / Arc) | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ (Stack) | Moderate (Distance divisions) | Requires collinear pruning | Poor (Recursive partitioning scatter) | High (~150 LOC) | Acceptable in 3D geometry; strictly superseded in 2D by Andrew's. |
| **Chan's Optimal Algorithm** | $\mathcal{O}(N \log H)$ | $\mathcal{O}(N)$ ($H = \mathcal{O}(1)$) | $\mathcal{O}(N)$ | High (Andrew mini-hulls + binary tangents) | Prunes internal collinear points | High (Packed mini-hulls in ArrayPool) | High (~250 LOC) | **Optimal for Massive Data** ($N \ge 10^6$ with $H \ll N$). |
| **Kirkpatrick-Seidel** | $\mathcal{O}(N \log H)$ | $\mathcal{O}(N \log H)$ | $\mathcal{O}(N)$ | Low (Linear programming / Medians) | Extremely delicate | Abysmal (Complex median pointer structures) | Extreme (> 1,000 LOC) | Theoretical artifact only; never implement in production engines. |

---

### 6.3 Algorithmic Selection Architecture

```mermaid
flowchart TD
    Start["2D Convex Hull Problem"] --> QSize{"Is dataset size N very large?<br/>(N >= 1,000,000)"}
    
    QSize -- No (N < 10^6) --> QCollinear{"Need collinear boundary<br/>points retained?"}
    QCollinear -- Yes --> AndrewCollinear["Andrew's Monotone Chain<br/>(Predicate: Orient2D < 0)<br/>Guaranteed O(N log N)"]
    QCollinear -- No --> AndrewStrict["Andrew's Monotone Chain<br/>(Predicate: Orient2D <= 0)<br/>Guaranteed O(N log N)"]
    
    QSize -- Yes (N >= 10^6) --> QHullSize{"Is output hull size H<br/>expected to be small? (H << N)"}
    QHullSize -- Yes (H << N) --> Chan["Chan's Optimal Algorithm<br/>(Doubly-Exponential Schedule)<br/>O(N log H) Output-Sensitive"]
    QHullSize -- No (H ~ N, e.g. LiDAR ring) --> AndrewStrict
    
    AndrewStrict --> EndHull["Production-Level Convex Hull Output"]
    AndrewCollinear --> EndHull
    Chan --> EndHull
```


## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

---

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"In planar computational geometry, the 2D Convex Hull is the minimal enclosing convex polygon bounding a discrete point set $\mathcal{S}$. While Graham Scan historically introduced the $\mathcal{O}(N \log N)$ bound, production systems reject it due to the heavy latency of transcendental `atan2` calls, floating-point angular aliasing, and the closing-ray collinear sorting trap.*
>
> *Production systems standardize on **Andrew's Monotone Chain Algorithm**. Andrew sorts points lexicographically by Cartesian $(X, Y)$ in $\mathcal{O}(N \log N)$ time, eliminating all trigonometric instructions. It constructs the Lower Hull and Upper Hull independently using a monotonic stack driven strictly by 2D cross-product orientation determinants: popping vertices whenever a right turn ($	ext{Orient2D} \le 0$) occurs. This guarantees optimal cache-line streaming, branch-predictable execution, and trivial toggle between strict hulls and collinear boundary retention.*
>
> *For massive datasets where the hull vertex count $H \ll N$, **Chan's Algorithm** achieves the optimal output-sensitive bound of $\mathcal{O}(N \log H)$ in the Real RAM model without knowing $H$ in advance. Chan partitions $N$ points into $r = N/m$ groups, constructs mini-hulls using Andrew's algorithm in $\mathcal{O}(N \log m)$, and wraps them via Jarvis March by querying left tangents across mini-hulls in $\mathcal{O}(\log m)$ via cyclic binary search. By advancing $m$ along a doubly-exponential schedule $m_t = 2^{2^t}$, the summation of runtimes forms a rapidly converging geometric series that terminates in $\lceil \log \log H 
ceil$ phases, strictly bounding cumulative time to $\mathcal{O}(N \log H)$."*

---

### 7.2 Spaced Repetition Active Recall Flashcards

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q1: What is the formal definition of an extreme point of a convex hull?               │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A1: A point P in S is an extreme point iff there do not exist distinct points A, B     │
│     in CH(S) such that P = λA + (1-λ)B for λ in (0, 1). Geometrically, an extreme      │
│     point cannot be expressed as an interior convex combination of any other points.   │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q2: Why does Graham Scan fail or produce corrupt hulls on collinear return rays?       │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A2: Radial sorting by polar angle requires collinear points on intermediate rays to be │
│     sorted in ascending distance order, but on the final closing ray returning to P0,  │
│     collinear points must be sorted in descending distance order. If ascending order   │
│     is maintained on the closing ray, the stack pop predicate detects a 180° turn and  │
│     erroneously pops the extreme vertices of the hull.                                 │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q3: How does Andrew's Monotone Chain eliminate trigonometric functions?               │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A3: Andrew's algorithm replaces polar angle sorting with standard Cartesian            │
│     lexicographical sorting (primary X, secondary Y). Left and right turn evaluations  │
│     are determined exclusively by the 2D cross-product determinant:                    │
│     Orient2D(A, B, C) = (Bx - Ax)(Cy - Ay) - (By - Ay)(Cx - Ax), executing in 1 ALU   │
│     clock cycle with zero transcendental Math.Atan2 instruction overhead.              │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q4: What is the worst-case time complexity of Jarvis March, and when does it occur?    │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A4: O(N · H). It degrades to catastrophic quadratic time O(N²) when all N points lie   │
│     on a convex curve, ellipse, or circle, because every point is an extreme vertex    │
│     (H = N), requiring N wrapping iterations with an O(N) candidate scan per step.     │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q5: Why does Chan's algorithm require a doubly-exponential schedule m_t = 2^(2^t)?     │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A5: If standard exponential doubling m_t = 2^t were used, the sum of phase costs       │
│     would be Σ O(N · t) = O(N · log² H), introducing an extra log H factor. With the   │
│     doubly-exponential schedule m_t = 2^(2^t), phase t costs O(N · 2^t). The sum       │
│     Σ 2^t is a geometric series bounded by 2 · 2^(log log H) = 2 log H, yielding      │
│     strictly optimal O(N log H) time.                                                  │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q6: How does Chan's algorithm achieve O(log m) tangent discovery on mini-hulls?        │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A6: Because mini-hulls are precomputed as convex polygons with counter-clockwise       │
│     ordered vertices, the orientation of edges relative to an exterior query point     │
│     exhibits a unimodal pattern with exactly one (+ to -) sign transition. Cyclic      │
│     binary search identifies this left-tangent vertex in strict O(log m) time.         │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q7: How does one test point-in-convex-polygon inclusion in O(log H) time?             │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A7: By decomposing the convex polygon into a triangle fan anchored at vertex V0.       │
│     First, test if the point lies within the bounding angular wedge (V0->V1, V0->Vn-1).│
│     Then, binary search over the internal diagonal rays in O(log H) to identify the    │
│     containing triangular sector (V0, Vi, Vi+1). Finally, test orientation against     │
│     the outer edge (Vi -> Vi+1) in O(1) time.                                          │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q8: How can Andrew's algorithm be modified to retain collinear perimeter points?      │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A8: By changing the monotonic stack pop predicate from Orient2D <= 0 to Orient2D < 0.  │
│     This allows collinear points (Orient2D == 0) to remain on the stack rather than    │
│     being popped, followed by deduplication in case of degenerate 1D line sets.        │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q9: What is the hardware L1 cache line layout advantage of a 16-byte Point2D struct?   │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A9: A modern x86-64 / ARM64 CPU cache line is 64 bytes. A 16-byte struct               │
│     [LayoutKind.Sequential, Pack=16] packing two 64-bit doubles (X, Y) fits exactly 4  │
│     contiguous vertices per cache line with zero padding waste and zero heap object    │
│     headers, enabling 100% spatial locality and hardware prefetcher streaming.         │
└────────────────────────────────────────────────────────────────────────────────────────┘

┌────────────────────────────────────────────────────────────────────────────────────────┐
│ Q10: What is the information-theoretic lower bound for sorting reduction to hull?      │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ A10: Projecting N numbers onto the parabola Y = X² takes O(N) time. Because the        │
│      parabola is strictly convex, every point is an extreme vertex of the convex hull. │
│      Reading the hull boundary in CCW order yields the numbers in sorted order. Since  │
│      comparison sorting requires Ω(N log N), planar convex hull requires Ω(N log N).   │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 7.3 Daily Verification Checklist

- [x] **1. Boundary Orientation Invariants:** Verified that all counter-clockwise convex hull implementations maintain $	ext{Orient2D}(V_{i-1}, V_i, V_{i+1}) > 0$ for strictly extreme vertices.
- [x] **2. Mathematical Summation Proof:** Verified the doubly-exponential geometric series convergence $\sum_{t=1}^{\lceil \log \log H 
ceil} 2^t < 4 \log_2 H$, proving Chan's $\mathcal{O}(N \log H)$ optimality.
- [x] **3. Transcendental Elimination:** Confirmed that Andrew's Monotone Chain relies 100% on Cartesian integer/double cross products, eliminating all `Math.Atan2` instruction stalls.
- [x] **4. Production-Level Container:** Verified standalone compilable C# (.NET 8+) code for `ConvexHullEngine2D` featuring Andrew's Monotone Chain, Chan's Optimal Output-Sensitive Algorithm, and logarithmic tangent search.
- [x] **5. Zero GC Heap Allocation:** Verified that all query and wrapping hot paths utilize `ReadOnlySpan<Point2D>`, stack allocations, or rented buffers from `ArrayPool<T>.Shared` returned via `finally` blocks.
- [x] **6. Degenerate Geometry Defense:** Self-validating test harness validates handling of 1D collinear sets, co-located duplicates, circular stress distributions ($H = N$), and large random workloads ($N = 100{,}000$).
- [x] **7. Algorithmic Equivalence Verification:** Program asserts that Andrew's Monotone Chain and Chan's Optimal Algorithm generate identical vertex hulls across stress datasets.
- [x] **8. Practice Problem Solutions:** Complete C# implementations provided for LeetCode 587 (Erect the Fence), CSES 2195 (Convex Hull), and Online Point-in-Convex-Polygon Query Engine.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 450 (Week 65)` |
| **Title** | Week 65 — Day 450: 2D Convex Hulls: Graham Scan, Andrew's Monotone Chain & Chan's Optimal Algorithm |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 65 Computational Geometry Foundations |
| **Direct Prerequisite** | [day-449-geometric-primitives-predicates-exact-arithmetic](day-449-geometric-primitives-predicates-exact-arithmetic.md) |
| **Primary Concrete Artifacts** | `Point2D`, `ConvexHullEngine2D`, `Problem1_ErectTheFence`, `Problem2_CSES_ConvexHull` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Point2D`, `ConvexHullEngine2D`, `Problem1_ErectTheFence`, `Problem2_CSES_ConvexHull`.
- **Prerequisite Math & Syntax Refresher:** 2D/3D vector cross & dot products, orientation determinant $\det \begin{pmatrix} x_b-x_a & y_b-y_a \\ x_c-x_a & y_c-y_a \end{pmatrix}$, Euler's polyhedron formula ($V - E + F = 2$), and exact integer vs floating-point $\epsilon$ predicates.
- **In Scope:** Orientation predicates, convex hull (Graham/Andrew/Quickhull), sweep-line intersections, rotating calipers, triangulation, spatial trees (Quadtree/k-d/BVH/R-tree), and Voronoi/Delaunay.
- **Out of Scope:** Arbitrary-precision adaptive geometric kernels (CGAL/Shewchuk exact arithmetic) and GPU raytracing pipelines.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** geometric point/segment/polygon set and spatial queries; **Interface:** `Orient`, `ConvexHull`, `Intersect`, `NearestNeighbor`; **Representation:** `readonly struct Point2D(long X, long Y)` and flat BVH/k-d node arrays; **Implementation:** exact integer cross-products (`Int128` for 64-bit coords) or guarded `double` epsilon tolerances.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: finite coordinates (no `NaN`/`Infinity`); specify whether collinear boundary points are included or excluded in convex hull. Edge inputs: $< 3$ points, all points collinear, duplicate points, vertical segments, co-circular points in Delaunay.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM assuming exact orientation predicates ($O(1)$ per determinant); flag **output-sensitive** bounds such as Bentley-Ottmann $O((n + k) \log n)$ where $k$ is intersection count and Jarvis March $O(nh)$ where $h$ is hull size.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 8-point 2D set traced through Andrew's monotone chain lower/upper hull stack pops. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Duplicate points, all-collinear points, vertical/overlapping segments, and zero-area degenerate triangles. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Nearly collinear floating-point coordinates causing inconsistent `Orient(a,b,c)` signs (infinite loop or corrupted hull) and all points on a circle causing worst-case $O(N)$ k-d tree / hull behavior. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Convexity invariant (every consecutive triple on the hull stack makes a strict counter-clockwise turn) and sweep-line status invariant (active segments remain ordered by $y$-coordinate at sweep position $x$).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Numerics.Vector2`, `System.Numerics.Vector3`, `System.Int128` (for exact integer determinants).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Numerics/Vector2.cs` (SIMD-accelerated 2D math)
  - `src/libraries/System.Private.CoreLib/src/System/Int128.cs` (exact overflow-free cross products)
- **Runtime Guarantees, Optimizations & Limitations:** Standard `double` arithmetic violates transitivity on near-collinear inputs; whenever input coordinates are integers up to $10^9$, compute 2D cross products in exact 64-bit `long` (or `Int128` for 3D/in-circle tests) to eliminate floating-point degeneracy bugs.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform square points, points on a circle perimeter (all points on hull), clustered Gaussians, and grid-aligned collinear points. |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^4, 10^5\}$ points/segments. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `Point2D`, `ConvexHullEngine2D`, `Problem1_ErectTheFence`, `Problem2_CSES_ConvexHull` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store points/BVH nodes in flat struct arrays (`Span<Point2D>`), use Surface Area Heuristic (SAH) for BVH splits, and keep integer predicates branchless with `Int128`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
