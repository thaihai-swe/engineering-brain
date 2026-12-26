---
title: "Week 66 — Day 461: Half-Plane Intersection, Kernel of a Polygon & Linear Programming in Low Dimensions"
---

# Week 66 — Day 461: Half-Plane Intersection, Kernel of a Polygon & Linear Programming in Low Dimensions

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Geometry of Convex Feasible Regions & Linear Inequalities

In computational geometry and operations research, a **half-plane** $H$ in the two-dimensional Euclidean plane $\mathbb{R}^2$ represents the set of all points $(x, y)$ that satisfy a single linear inequality:

$$H = \left\{ (x, y) \in \mathbb{R}^2 \mid a x + b y + c \le 0 \right\}$$

where $(a, b) \neq (0, 0)$ is the normal vector $\vec{n} = \langle a, b \rangle$ pointing towards the exterior (or interior, depending on sign convention) of the half-plane. Alternatively, in computational geometry, a half-plane is often parameterized as a directed line passing through point $P$ with direction vector $\vec{v} = \langle v_x, v_y \rangle$, defining the closed half-plane of points lying on or to the **left** of the directed vector:

$$H = \left\{ X \in \mathbb{R}^2 \mid \vec{v} \times (X - P) \ge 0 \right\}$$

where $\vec{u} \times \vec{w} = u_x w_y - u_y w_x$ denotes the two-dimensional scalar cross product (the perpendicular dot product $\vec{u}^\perp \cdot \vec{w}$).

```
                             THE 2D HALF-PLANE GEOMETRY
                                          
                                          Y ^
                                            │            / Directed Line L: P + t*v
                                            │           /
                         FEASIBLE REGION    │          /
                          (TO THE LEFT)     │         /
                                            │        /   Normal vector n = (-v_y, v_x)
                                 X          │       *--------► 
                                            │      /
                                            │     /
                                            │    /
                                            │   * P (Point on line)
                                            │  /
                                            │ /
                                            │/
                     ───────────────────────┼────────────────────────► X
                                            │  INFEASIBLE REGION
                                            │  (TO THE RIGHT)
                                            │
```

#### Topological Properties & Invariants
1. **Convexity Invariant:** Every closed half-plane is a convex set. By the fundamental intersection theorem of convex geometry, the intersection of any arbitrary family of convex sets is itself convex. Therefore, the feasible region formed by $N$ half-planes:
   $$\mathcal{F} = \bigcap_{i=1}^N H_i$$
   is guaranteed to be a **convex set**.
2. **Topological Classification of $\mathcal{F}$:**
   The feasible region $\mathcal{F}$ belongs to exactly one of three distinct topological regimes:
   - **Bounded Convex Polygon:** $\mathcal{F}$ is non-empty, compact (closed and bounded), and homeomorphic to a closed 2-disk. Its boundary consists of $K \le N$ line segments forming a convex polygon.
   - **Unbounded Convex Polyhedral Region:** $\mathcal{F}$ is non-empty and unbounded (e.g., an infinite wedge, a polyhedral cone, or an infinite slab between parallel lines). It contains at least one infinite ray.
   - **Empty Set ($\mathcal{F} = \emptyset$):** The linear inequality system is mutually inconsistent (infeasible); no point in $\mathbb{R}^2$ satisfies all $N$ constraints simultaneously.

```
                  THE THREE TOPOLOGICAL REGIMES OF HALF-PLANE INTERSECTIONS
   
       [BOUNDED POLYGON]            [UNBOUNDED WEDGE]               [EMPTY SET]
              H3                           H2                        H1 (x <= 1)
           ───────►                     ───────►                     ────────►
          /       \                    /                            │         │
      H4 /         \ H2            H3 /                             │   NO    │
        ▼           ▼                ▼                              │ OVERLAP │
         \         /                  \                             ▼         ▼
          ───────►                     ───────►                    H2 (x >= 4)
             H1                           H1                       (Infeasible)
      Compact 2D Polygon          Infinite Open Cone             Feasible = Empty
```

In industrial geometric computing (such as GIS, robotics corridor generation, and precision CAD/CAM), unbounded feasible regions are typically bounded within an application-defined bounding box $[-M, M] \times [-M, M]$ where $M \approx 10^6 \dots 10^9$. This guarantees that the output of half-plane intersection is always a well-formed closed convex polygon, while preserving exact boundary coordinates for downstream polygon Boolean engines.

---

### 1.2 5W1H Executive Architecture Blueprint Table

| Dimension | Specification | Architectural & Mathematical Rationale |
| :--- | :--- | :--- |
| **Who** | Algorithmic Specialist & Systems Architect | Designs high-throughput, allocation-free geometric pipelines for robotics SLAM, operations research LP solvers, computer vision visibility polygons, and precision CNC toolpath generation. |
| **What** | Half-Plane Intersection, Polygon Kernel Extraction & Low-Dimensional LP | Computes the exact convex intersection of $N$ linear inequalities in $\mathcal{O}(N \log N)$ time; extracts the visibility kernel of simple polygons; solves low-dimensional linear programs in $\mathcal{O}(N)$ expected time; computes Welzl's Smallest Enclosing Disc in $\mathcal{O}(N)$ expected time. |
| **When** | Real-Time Navigation, Path Planning & Constraint Solving | Applied when clipping navigation meshes against sensor fields-of-view, determining single-guard visibility in polygonal environments, or solving low-dimensional optimization problems under strict microsecond latency budgets. |
| **Where** | In-Memory Spatial Geometry Engines & .NET 8+ Hot Paths | Resides in CPU L1/L2 cache-resident flat structures (`Span<Point2D>`, `Span<HalfPlane2D>`); eliminates managed heap allocations via `stackalloc` and `ArrayPool<T>` buffers. |
| **Why** | Elimination of Combinatorial Complexity Explosions | Naive intersection of $N$ half-planes takes $\mathcal{O}(N^3)$ via all-pairs clipping. Halperin-Fortune polar deque sorting achieves the optimal $\mathcal{O}(N \log N)$ bound, while Seidel LP and Welzl's algorithm break the $\mathcal{O}(N \log N)$ sorting barrier down to $\mathcal{O}(N)$ expected time via backward analysis. |
| **How** | Polar Sorting + Monotonic Deque Sweep + Backward Analysis | Sorts half-planes by polar angle $\theta \in (-\pi, \pi]$; prunes redundant parallel planes; maintains active boundary in a double-ended queue (deque); clips front and back intersections in $\mathcal{O}(1)$ amortized time; applies randomized incremental constraint addition for LP and discs. |

---

### 1.3 Core Operations 5-Dimension Standard Table

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`IntersectHalfPlanes`** | Returns convex polygon vertices $\mathcal{V} = \partial(\bigcap_{i=1}^N H_i)$ in strict counter-clockwise order, or flags empty/unbounded feasible regions. | $\mathcal{O}(N \log N)$ deterministic (sorting dominates; deque sweep is $\mathcal{O}(N)$) | $\mathcal{O}(N)$ contiguous flat array memory | Sequential memory access over contiguous `HalfPlane2D` array; zero heap allocations on hot path; fits 4 half-planes per 64-byte L1 cache line. |
| **`ExtractPolygonKernel`** | Returns the convex polygon $K(P)$ representing all points $x \in P$ such that the line segment $xy \subseteq P$ for all $y \in P$. | $\mathcal{O}(N \log N)$ deterministic | $\mathcal{O}(N)$ stack / pool memory | Direct translation of $N$ polygon edges to directed half-planes; zero object instantiation; vectorized cross-product orientation checks. |
| **`SolveLinearProgram2D`** | Maximizes $\vec{c} \cdot \vec{x}$ subject to $A\vec{x} \le \vec{b}$. Returns optimal extreme point $\vec{x}^*$ or detects infeasibility / unboundedness. | $\mathcal{O}(N)$ expected time via Seidel's randomized incremental LP | $\mathcal{O}(N)$ auxiliary memory for shuffled constraints | High branch predictor accuracy: probability of constraint violation at step $i$ is $\le 2/i$, meaning CPU branch predictor achieves $> 99.9\%$ accuracy for large $i$. |
| **`ComputeWelzlEnclosingDisc`** | Returns the unique circle $C(x^*, y^*, R^*)$ of minimum radius $R^*$ enclosing all $N$ 2D points. | $\mathcal{O}(N)$ expected time via randomized basis sampling | $\mathcal{O}(1)$ stack auxiliary memory in unrolled iterative implementation | 100% cache locality; recursive boundary set $|R| \le 3$ fits entirely inside CPU registers; eliminates call-stack frame overhead. |
| **`ClipPolygonWithHalfPlane`** | Sutherland-Hodgman polygon clipping against a single half-plane; preserves convexity and vertex cyclic order. | $\mathcal{O}(V)$ where $V$ is vertex count | $\mathcal{O}(V)$ temporary buffer | Single-pass linear scan; unrolled vector cross-products; hardware SIMD auto-vectorization friendly. |

---

### 1.4 Theoretical Paradigms for Half-Plane Intersection

#### 1.4.1 Divide-and-Conquer Intersection ($\mathcal{O}(N \log N)$)
The divide-and-conquer paradigm splits the set of $N$ half-planes $\mathcal{H} = \{H_1, \dots, H_N\}$ into two equal subsets $\mathcal{H}_1$ and $\mathcal{H}_2$ of size $N/2$. It recursively computes the convex polygonal feasible regions $\mathcal{P}_1 = \bigcap_{H \in \mathcal{H}_1} H$ and $\mathcal{P}_2 = \bigcap_{H \in \mathcal{H}_2} H$. 

The merge step intersects two convex polygons $\mathcal{P}_1$ and $\mathcal{P}_2$ in $\mathcal{O}(|\mathcal{P}_1| + |\mathcal{P}_2|) = \mathcal{O}(N)$ time using:
1. **Rotating Calipers / Sweep-Line Polygon Intersection:** Sweeping an angular ray across both convex polygons simultaneously.
2. **Chazelle-Dobkin Convex Intersection:** Finding intersection segments via hierarchical planar search.

The recurrence relation:
$$T(N) = 2 T(N/2) + \mathcal{O}(N)$$
By the Master Theorem (Case 2), $T(N) = \mathcal{O}(N \log N)$. While asymptotically optimal, the merge step requires intricate case analysis for unbounded regions, making divide-and-conquer rarely favored in modern production systems over the polar-sorted deque algorithm.

#### 1.4.2 Point-Line Duality & Dual Convex Hulls
Under geometric point-line duality, a point $p = (p_x, p_y)$ in primal space maps to a non-vertical line $p^*$ in dual space:
$$p^*: y = p_x x - p_y$$
Conversely, a line $\ell: y = m x + k$ maps to dual point $\ell^* = (m, -k)$.

```
                     PRIMAL SPACE                     DUAL SPACE
                     
                     Y ^                              Y ^
                       │     Line L: y = mx + k         │     Dual Point L* = (m, -k)
                       │          /                     │          *
                       │         /                      │
                       │        * P = (px, py)          │
                       │       /                        │
                       │      /                         │
                       │     /                          │     Dual Line P*: y = px*x - py
                       │    /                           │          /
                       │   /                            │         /
            ───────────┼──/────────────► X   ───────────┼────────/─────► X
                       │ /                              │       /
                       │/                               │      /
```

**Incidence and Order Preservation:**
1. A point $P$ lies on line $L$ in primal space iff dual line $P^*$ passes through dual point $L^*$:
   $$p_y = m p_x + k \iff -k = p_x m - p_y$$
2. A point $P$ lies **above** line $L$ in primal space ($p_y > m p_x + k$) iff dual line $P^*$ passes **below** dual point $L^*$ (since $-k > p_x m - p_y$).

**Mapping Half-Planes to Dual Convex Hulls:**
- An upper half-plane $y \ge m_i x + k_i$ corresponds to the condition that dual point $(x, -y)$ lies below dual line $y_i^* = m_i x - k_i$.
- Intersecting $N$ upper half-planes in primal space is dual to computing the **lower convex hull** of the dual points.
- Intersecting $N$ lower half-planes is dual to computing the **upper convex hull** of the dual points.
- While elegant, duality breaks down for vertical lines $x \le c$ without projective plane homogeneous coordinates $[x : y : w]$, requiring awkward partitioning into upper, lower, and vertical sets.

#### 1.4.3 S. Fortune & Dan Halperin Polar-Sorted Deque Algorithm
The industry-standard algorithm for computing half-plane intersections is the **Polar-Sorted Deque Algorithm** (formalized by Steven Fortune and Dan Halperin). It achieves $\mathcal{O}(N \log N)$ deterministic time and $\mathcal{O}(N)$ space with minimal constant factors, zero dynamic memory overhead, and straightforward handling of all line orientations.

```
                  POLAR-SORTED DEQUE ALGORITHM STATE MACHINE
                  
     ┌─────────────────────────────────────────────────────────────┐
     │ 1. Parameterize Directed Lines: P_i + t * v_i               │
     │    Compute polar angle: theta_i = atan2(v_y, v_x)           │
     └──────────────────────────────┬──────────────────────────────┘
                                    │
                                    ▼
     ┌─────────────────────────────────────────────────────────────┐
     │ 2. Sort Half-Planes by theta_i in (-pi, pi]                 │
     │    Collinear Pruning: If theta_i == theta_j, keep leftmost  │
     └──────────────────────────────┬──────────────────────────────┘
                                    │
                                    ▼
     ┌─────────────────────────────────────────────────────────────┐
     │ 3. Incremental Deque Insertion:                             │
     │    For each Half-Plane H_i:                                 │
     │    a) While |DQ| >= 2 AND Intersect(DQ[Back], DQ[Back-1])   │
     │       is outside H_i -> POP BACK                            │
     │    b) While |DQ| >= 2 AND Intersect(DQ[Front], DQ[Front+1]) │
     │       is outside H_i -> POP FRONT                           │
     │    c) PUSH BACK H_i                                         │
     └──────────────────────────────┬──────────────────────────────┘
                                    │
                                    ▼
     ┌─────────────────────────────────────────────────────────────┐
     │ 4. Wrap-Around Pruning:                                     │
     │    While |DQ| >= 3 AND Intersect(DQ[Back], DQ[Back-1])      │
     │    is outside DQ[Front] -> POP BACK                         │
     │    While |DQ| >= 3 AND Intersect(DQ[Front], DQ[Front+1])    │
     │    is outside DQ[Back] -> POP FRONT                         │
     └──────────────────────────────┬──────────────────────────────┘
                                    │
                                    ▼
     ┌─────────────────────────────────────────────────────────────┐
     │ 5. Boundary Reconstruction:                                 │
     │    Intersect adjacent deque lines: DQ[i] with DQ[(i+1)%M]   │
     │    Output: Ordered CCW Convex Polygon Vertices              │
     └─────────────────────────────────────────────────────────────┘
```

**Step-by-Step Algorithmic Mechanics:**
1. **Polar Angle Parameterization:**
   Represent each half-plane by a directed line $P_i \to P_i + \vec{d}_i$ such that the feasible region lies to the left. The polar angle is:
   $$\theta_i = \text{atan2}(d_{i,y}, d_{i,x}) \in (-\pi, \pi]$$
2. **Parallel Line Deduplication:**
   Sort half-planes in ascending order of $\theta_i$. If multiple half-planes have identical angles ($\theta_i = \theta_{i+1}$ within numerical epsilon $\varepsilon \approx 10^{-9}$), their direction vectors are parallel and point in the same direction.
   - For two parallel half-planes $H_1$ and $H_2$, determine which line lies further to the left.
   - If $H_2$ lies to the left of $H_1$, the constraint $H_2$ is strictly more restrictive ($H_2 \subset H_1$). $H_1$ is completely redundant and must be discarded.
   - If $H_2$ lies to the right of $H_1$, $H_2$ is redundant and discarded.
3. **Double-Ended Queue (Deque) Construction:**
   Maintain two parallel deques:
   - $Q_{\text{lines}}$: Active half-planes bounding the current feasible convex chain.
   - $Q_{\text{pts}}$: Intersection points between adjacent lines in $Q_{\text{lines}}$.
4. **Pruning at Back and Front:**
   When considering a new half-plane $H_i$:
   - **Back Pruning:** Check if the last calculated intersection point at the tail of the deque ($P_{\text{tail}} = Q_{\text{lines}}[\text{tail}] \cap Q_{\text{lines}}[\text{tail}-1]$) lies **outside** $H_i$ (i.e., strictly to the right of $H_i$). If so, $H_i$ cuts off this vertex; pop the tail half-plane from the deque and repeat.
   - **Front Pruning:** Check if the first intersection point at the head of the deque ($P_{\text{head}} = Q_{\text{lines}}[\text{head}] \cap Q_{\text{lines}}[\text{head}+1]$) lies outside $H_i$. Because the polar angles can span more than $\pi$ radians, the newly added half-plane can loop around and invalidate earlier half-planes at the front! Pop the head half-plane and repeat.
   - Push $H_i$ to the back of the deque.
5. **Wrap-Around Pruning:**
   After processing all sorted half-planes, the deque forms a closed cyclic chain. Invalidate any redundant lines at the back using the front line, and at the front using the back line:
   - While $|Q_{\text{lines}}| \ge 3$ and $Q_{\text{lines}}[\text{tail}] \cap Q_{\text{lines}}[\text{tail}-1]$ lies outside $Q_{\text{lines}}[\text{head}]$: pop back.
   - While $|Q_{\text{lines}}| \ge 3$ and $Q_{\text{lines}}[\text{head}] \cap Q_{\text{lines}}[\text{head}+1]$ lies outside $Q_{\text{lines}}[\text{tail}]$: pop front.
6. **Feasibility Verification:**
   If $|Q_{\text{lines}}| < 3$, the feasible region is either empty or unbounded. If valid, compute the intersection points between adjacent lines $Q_{\text{lines}}[k]$ and $Q_{\text{lines}}[(k+1) \bmod M]$ to produce the convex polygon vertices in counter-clockwise order.

---

### 1.5 The Kernel of a Simple Polygon & Star-Shaped Geometry

#### 1.5.1 Formal Definition & Visibility Mechanics
Let $P$ be a simple (non-self-intersecting) polygon in $\mathbb{R}^2$ with $N$ vertices ordered counter-clockwise: $V_0, V_1, \dots, V_{N-1}$.
The **Kernel of $P$**, denoted $K(P)$, is defined as the set of all points $x \in P$ that can "see" every point in the polygon. Formally:

$$K(P) = \left\{ x \in P \mid \forall y \in P, \text{ the closed segment } [x, y] \subseteq P \right\}$$

A polygon $P$ is termed **star-shaped** if and only if its kernel is non-empty:
$$K(P) \neq \emptyset \iff P \text{ is star-shaped}$$

```
                CONVEX POLYGON                   STAR-SHAPED POLYGON            NON-STAR-SHAPED (U-SHAPE)
                
                     *──────*                           *                               *──────*  *──────*
                    /        \                         / \                             │      │  │      │
                   /  KERNEL  \                     *─*   *─*                          │      │  │      │
                  │   EQUALS   │                    │ KERNEL│                          │      *──*      │
                  │   ENTIRE   │                    │ NON-  │                          │    NO POINT    │
                   \  POLYGON /                     *─*EMPTY*─*                        │  SEES ENTIRE   │
                    \        /                         \ /                             │    INTERIOR    │
                     *──────*                           *                               *──────────────*
                   K(P) = P                        K(P) != Empty                        K(P) = Empty
```

#### 1.5.2 Reduction of Kernel Extraction to Half-Plane Intersection
Each directed edge $e_i = (V_i, V_{i+1})$ of a counter-clockwise polygon defines a line $\ell_i$. Because the polygon is traversed in counter-clockwise orientation, the interior of the polygon immediately adjacent to $e_i$ lies to the left of the directed line $V_i \to V_{i+1}$.

Let $H_i$ be the closed half-plane lying on and to the left of the directed edge $V_i \to V_{i+1}$:
$$H_i = \left\{ X \in \mathbb{R}^2 \mid (V_{i+1} - V_i) \times (X - V_i) \ge 0 \right\}$$

**Theorem (Polygon Kernel Equivalence):**
The kernel of a simple polygon $P$ is precisely the intersection of the $N$ half-planes induced by its directed edges:
$$K(P) = \bigcap_{i=0}^{N-1} H_i$$

**Proof Sketch:**
1. Suppose $x \in K(P)$. For every edge $e_i = [V_i, V_{i+1}]$, the triangle $\triangle(x, V_i, V_{i+1})$ must be contained entirely within $P$. Since the polygon boundary does not cross this triangle, $x$ must lie on the interior (left) side of the directed line $V_i \to V_{i+1}$. Hence $x \in H_i$ for all $i$, meaning $x \in \bigcap_{i=0}^{N-1} H_i$.
2. Conversely, suppose $x \in \bigcap_{i=0}^{N-1} H_i$. For any point $y \in P$, if the segment $[x, y]$ exited the polygon, it would have to cross the boundary $\partial P$ at some edge $e_k$. But crossing edge $e_k$ from the interior to the exterior requires moving from the left of $e_k$ to the right of $e_k$. Because $x$ lies to the left of all edge lines, segment $[x, y]$ cannot cross any edge without violating the half-plane constraints. Hence $[x, y] \subseteq P$, proving $x \in K(P)$. $\blacksquare$

**Corollaries:**
- If $P$ is a convex polygon, all edge lines support $P$ outwardly, and $K(P) = P$.
- For any simple polygon, $K(P)$ is always a convex polygon (or a degenerate point/line segment, or empty).
- Kernel computation can be solved in $\mathcal{O}(N \log N)$ using the Halperin-Fortune polar deque algorithm, or in $\mathcal{O}(N)$ deterministic time using Lee and Preparata's specialized kernel algorithm.

---

### 1.6 Low-Dimensional Linear Programming (Megiddo & Seidel)

#### 1.6.1 The Low-Dimensional LP Formulation
In two dimensions, a Linear Program (LP) seeks to maximize a linear objective function subject to $N$ linear inequality constraints:

$$\begin{aligned}
\text{Maximize } & \vec{c} \cdot \vec{x} = c_x x + c_y y \\
\text{Subject to } & a_i x + b_i y \le c_i, \quad i = 1, \dots, N
\end{aligned}$$

While general linear programming in $\mathbb{R}^D$ is solved via the Simplex method ($\mathcal{O}(2^D)$ worst-case) or Interior Point methods (polynomial in $D$ and $N$), low-dimensional computational geometry focuses on the regime where dimension $D$ is a small constant ($D = 2$ or $D = 3$) and $N \gg D$ is very large (e.g., $N = 10^5 \dots 10^7$).

#### 1.6.2 Megiddo's Deterministic Prune-and-Search ($\mathcal{O}(N)$)
In 1983, Nimrod Megiddo proved that linear programming in fixed dimension can be solved deterministically in $\mathcal{O}(N)$ linear time. Megiddo's algorithm pairs up constraints, computes the median of their intersection coordinates, and demonstrates that testing the feasibility of the median point allows pruning a constant fraction (at least $N/4$ constraints) in $\mathcal{O}(N)$ time. This yields the recurrence:
$$T(N) = T(3N/4) + \mathcal{O}(N) = \mathcal{O}(N)$$
Although theoretically monumental, Megiddo's algorithm has large hidden constant factors ($\approx 2^{2^D}$), making it complex to implement.

#### 1.6.3 Seidel's Randomized Incremental LP ($\mathcal{O}(D! \cdot N)$)
In 1991, Raimund Seidel introduced a remarkably simple randomized incremental algorithm that achieves $\mathcal{O}(N)$ expected time for $D=2$ with tiny constant factors.

```
                      SEIDEL'S RANDOMIZED INCREMENTAL 2D LP
                      
     1. Randomly Permute Constraints: H_1, H_2, ..., H_N
     2. Initialize Optimum v_0 = Optimum on Bounding Box [-M, M]^2
        
        Constraint Loop: For i = 1 to N:
        ┌─────────────────────────────────────────────────────────────┐
        │ Test Feasibility: Is a_i * v_{i-1}.x + b_i * v_{i-1}.y <= c_i?│
        └──────────────────────────────┬──────────────────────────────┘
                       │               │
                      YES              NO (Violation!)
                       │               │
                       ▼               ▼
               ┌──────────────┐  ┌─────────────────────────────────────┐
               │ v_i = v_{i-1}│  │ New Optimum MUST lie on Line:       │
               │ (Work = O(1))│  │ L_i: a_i * x + b_i * y = c_i        │
               └──────────────┘  │                                     │
                                 │ Project prior i-1 constraints to L_i│
                                 │ Solve 1D LP interval [t_min, t_max] │
                                 │ (Work = O(i))                       │
                                 └─────────────────┬───────────────────┘
                                                   │
                                                   ▼
                                       ┌───────────────────────────────┐
                                       │ Probability of NO is <= 2 / i │
                                       │ Expected Work = O(1) !        │
                                       └───────────────────────────────┘
```

**The 1D Projection Mechanics:**
When $v_{i-1}$ violates constraint $H_i$, the new optimum $v_i$ must lie on the boundary line $L_i: a_i x + b_i y = c_i$.
Parameterize line $L_i$ by a single scalar parameter $t$:
- If $|b_i| \ge |a_i|$, parameterize by $x = t$, so $y(t) = \frac{c_i - a_i t}{b_i}$.
- Each previous constraint $j < i$ ($a_j x + b_j y \le c_j$) substitutes $y(t)$, transforming into a 1D inequality:
  $$\alpha_j t \le \beta_j$$
- If $\alpha_j > 0$, $t \le \beta_j / \alpha_j$ (updates upper bound $t_{\max}$).
- If $\alpha_j < 0$, $t \ge \beta_j / \alpha_j$ (updates lower bound $t_{\min}$).
- If $\alpha_j = 0$ and $\beta_j < 0$, the line $L_i$ does not intersect constraint $j$; the LP is infeasible.
- If $t_{\min} > t_{\max}$, the feasible segment is empty; the LP is infeasible.
- Otherwise, the objective function $\vec{c} \cdot (t, y(t))$ is linear in $t$. The maximum on the segment $[t_{\min}, t_{\max}]$ is trivially located at one of the two endpoints in $\mathcal{O}(1)$ time.

Total time to solve the 1D subproblem across $i-1$ constraints is strictly $\mathcal{O}(i)$.

---

### 1.7 Welzl's Smallest Enclosing Disc (1991)

#### 1.7.1 The Minimum Enclosing Disc Problem
Given a set of $N$ points $\mathcal{P} = \{p_1, \dots, p_N\}$ in $\mathbb{R}^2$, find the unique disc $D(C, R) = \{x \in \mathbb{R}^2 \mid \|x - C\|_2 \le R\}$ of minimum radius $R$ that contains all $N$ points.

**Uniqueness & Boundary Characterization Theorem:**
1. The smallest enclosing disc of any non-empty point set is **unique**.
2. The disc is determined by a minimal boundary basis $B \subset \mathcal{P}$ of size $|B| \in \{2, 3\}$:
   - **2-Point Basis:** If 2 points $p_i, p_j$ define the circle, they form the exact **diameter** of the disc (center is midpoint $(p_i + p_j)/2$, radius is $\|p_i - p_j\|_2 / 2$), and the third point lies strictly inside.
   - **3-Point Basis:** If 3 points $p_i, p_j, p_k$ define the circle, the center is the **circumcenter** of $\triangle(p_i, p_j, p_k)$, the triangle is acute or right-angled, and all three points lie on the boundary circle.

```
                  2-POINT BASIS (DIAMETER)             3-POINT BASIS (CIRCUMCIRCLE)
                  
                           Y ^                                  Y ^
                             │     * P2                           │          * P2
                             │    /                               │         / \
                             │   /                                │        /   \
                             │  * Center = (P1+P2)/2              │       /  *  \ Center
                             │ /                                  │      / Circum\
                             │/                                   │     /  center \
                             * P1                                 * P1 ─────────── * P3
                  ───────────┼────────────────► X      ───────────┼────────────────► X
                             │                                    │
                     Radius = ||P1 - P2|| / 2             Radius = Distance(Center, P1)
```

#### 1.7.2 Emo Welzl's Randomized Recursive Algorithm
Welzl framed the minimum enclosing disc as an abstract LP-type problem. The algorithm maintains two disjoint sets:
- $\mathcal{P}$: The set of points to be enclosed.
- $\mathcal{R}$: The set of points known to lie strictly on the boundary of the enclosing disc ($|\mathcal{R}| \le 3$).

```
Function Welzl(P, R):
    If |P| == 0 or |R| == 3:
        Return TrivialDisc(R)
        
    Select random point p from P
    D = Welzl(P \ {p}, R)
    
    If p is contained in D:
        Return D
        
    // p MUST lie on the boundary of the smallest disc of P U R!
    Return Welzl(P \ {p}, R U {p})
```

**Trivial Base Cases (`TrivialDisc(R)`):**
- $|\mathcal{R}| = 0$: Circle with radius $0$ at origin.
- $|\mathcal{R}| = 1$: Circle centered at $R_0$ with radius $0$.
- $|\mathcal{R}| = 2$: Circle with diameter $[R_0, R_1]$.
- $|\mathcal{R}| = 3$: Circumcircle of triangle $\triangle(R_0, R_1, R_2)$.

Because the recursion tree depth is at most $N$, naive recursive implementations can risk stack overflow when $N = 100,000$. In Section 2, we implement both the clean recursive conceptual architecture and an unrolled, iterative 3-level loop structure that guarantees zero heap allocations, zero recursion frames, and strict $\mathcal{O}(1)$ stack overhead.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following self-contained C# (.NET 8+) code provides production-level, high-performance engines:
1. `HalfPlaneIntersectionEngine`: Implements Fortune-Halperin polar-sorted deque intersection, polygon kernel extraction, star-shaped classification, and Sutherland-Hodgman polygon clipping.
2. `WelzlMinimumEnclosingCircle`: Implements Welzl's minimum enclosing disc with Fisher-Yates randomization, recursive constraint propagation, and unrolled iterative execution.
3. `LowDimensionalLinearProgramming2D`: Implements Seidel's randomized incremental 2D linear programming solver.
4. `Program.Main()`: Comprehensive self-validating test harness verifying square intersection, empty intersections, star polygon kernels, LP optimization, and a 100,000-point Welzl stress test.

```csharp
using System;
using System.Buffers;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedGeometry.LowDimension
{
    // =========================================================================
    // SECTION 2.1: GEOMETRIC PRIMITIVE VALUE TYPES
    // =========================================================================

    /// <summary>
    /// Represents an immutable 2D Cartesian coordinate point or vector.
    /// Packed into a 16-byte value type (two 64-bit IEEE 754 doubles) with zero heap overhead.
    /// </summary>
    public readonly record struct Point2D(double X, double Y)
    {
        public static readonly Point2D Zero = new(0.0, 0.0);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Point2D operator +(Point2D a, Point2D b) => new(a.X + b.X, a.Y + b.Y);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Point2D operator -(Point2D a, Point2D b) => new(a.X - b.X, a.Y - b.Y);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Point2D operator *(Point2D a, double scalar) => new(a.X * scalar, a.Y * scalar);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Point2D operator /(Point2D a, double scalar) => new(a.X / scalar, a.Y / scalar);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double Dot(Point2D other) => X * other.X + Y * other.Y;

        /// <summary>
        /// Computes the 2D scalar cross product (perp dot product): this.X * other.Y - this.Y * other.X.
        /// Positive if 'other' is counter-clockwise (to the left) from 'this'.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double Cross(Point2D other) => X * other.Y - Y * other.X;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double DistanceSquared(Point2D other)
        {
            double dx = X - other.X;
            double dy = Y - other.Y;
            return dx * dx + dy * dy;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double Distance(Point2D other) => Math.Sqrt(DistanceSquared(other));

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double LengthSquared() => X * X + Y * Y;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double Length() => Math.Sqrt(LengthSquared());

        public override string ToString() => $"({X:F6}, {Y:F6})";
    }

    /// <summary>
    /// Represents a directed 2D half-plane defined by directed line: Point + t * Direction.
    /// The interior feasible region is defined as lying strictly on or to the LEFT of the directed line:
    /// Feasible(X) iff Direction.Cross(X - Point) >= -Epsilon.
    /// </summary>
    public readonly record struct HalfPlane2D : IComparable<HalfPlane2D>
    {
        public readonly Point2D Point;
        public readonly Point2D Direction;
        public readonly double Angle;

        public HalfPlane2D(Point2D point, Point2D direction)
        {
            Point = point;
            Direction = direction;
            Angle = Math.Atan2(direction.Y, direction.X);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static HalfPlane2D FromDirectedSegment(Point2D start, Point2D end)
        {
            return new HalfPlane2D(start, end - start);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static HalfPlane2D FromLinearInequality(double a, double b, double c)
        {
            // Linear inequality: a * x + b * y <= c
            // Normal vector n = (a, b) pointing into infeasible territory.
            // Direction vector d = (-b, a) ensures interior is to the left of d.
            // Base point P satisfies a * P.x + b * P.y = c.
            Point2D dir = new(-b, a);
            Point2D pt;
            if (Math.Abs(b) > Math.Abs(a))
            {
                pt = new Point2D(0.0, c / b);
            }
            else
            {
                pt = new Point2D(c / a, 0.0);
            }
            return new HalfPlane2D(pt, dir);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Contains(Point2D pt, double epsilon = 1e-9)
        {
            Point2D v = pt - Point;
            return Direction.Cross(v) >= -epsilon;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CompareTo(HalfPlane2D other)
        {
            return Angle.CompareTo(other.Angle);
        }

        public override string ToString() => $"HP[P={Point}, D={Direction}, Angle={Angle * 180.0 / Math.PI:F1}°]";
    }

    /// <summary>
    /// Represents an immutable 2D circle with center and radius.
    /// </summary>
    public readonly record struct Circle2D(Point2D Center, double Radius)
    {
        public readonly double RadiusSquared = Radius * Radius;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Contains(Point2D p, double epsilon = 1e-9)
        {
            return Center.DistanceSquared(p) <= RadiusSquared + epsilon;
        }

        public override string ToString() => $"Circle[Center={Center}, Radius={Radius:F6}]";
    }

    /// <summary>
    /// Status code resulting from a half-plane intersection computation.
    /// </summary>
    public enum HalfPlaneIntersectionStatus
    {
        BoundedConvexPolygon,
        EmptyFeasibleRegion,
        UnboundedFeasibleRegion
    }

    /// <summary>
    /// Status code resulting from a linear programming solve.
    /// </summary>
    public enum LpStatus
    {
        Optimal,
        Infeasible,
        Unbounded
    }

    // =========================================================================
    // SECTION 2.2: HALF-PLANE INTERSECTION & POLYGON KERNEL ENGINE
    // =========================================================================

    /// <summary>
    /// High-performance, production-level half-plane intersection engine.
    /// Implements Fortune-Halperin polar-sorted deque clipping and polygon kernel extraction.
    /// Designed for zero heap allocations on query hot paths.
    /// </summary>
    public static class HalfPlaneIntersectionEngine
    {
        private const double Epsilon = 1e-9;
        private const double ParallelEpsilon = 1e-11;

        /// <summary>
        /// Computes the intersection of two directed lines.
        /// Returns false if lines are parallel or anti-parallel.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static bool IntersectLines(in HalfPlane2D h1, in HalfPlane2D h2, out Point2D intersection)
        {
            double cp = h1.Direction.Cross(h2.Direction);
            if (Math.Abs(cp) < ParallelEpsilon)
            {
                intersection = Point2D.Zero;
                return false;
            }

            Point2D delta = h2.Point - h1.Point;
            double t = delta.Cross(h2.Direction) / cp;
            intersection = h1.Point + h1.Direction * t;
            return true;
        }

        /// <summary>
        /// Computes the convex polygon formed by the intersection of N half-planes.
        /// Outputs the counter-clockwise ordered vertices into <paramref name="outputVertices"/>.
        /// </summary>
        public static HalfPlaneIntersectionStatus Intersect(
            ReadOnlySpan<HalfPlane2D> halfPlanes,
            Span<Point2D> outputVertices,
            out int vertexCount)
        {
            int n = halfPlanes.Length;
            vertexCount = 0;
            if (n < 3)
            {
                return HalfPlaneIntersectionStatus.UnboundedFeasibleRegion;
            }

            // Rent array from pool for sorting and deduplication
            HalfPlane2D[] pooledPlanes = ArrayPool<HalfPlane2D>.Shared.Rent(n);
            try
            {
                halfPlanes.CopyTo(pooledPlanes);
                Array.Sort(pooledPlanes, 0, n);

                // Deduplicate parallel half-planes: when angles match, keep innermost (leftmost)
                int uniqueCount = 0;
                for (int i = 0; i < n; i++)
                {
                    HalfPlane2D current = pooledPlanes[i];
                    if (uniqueCount == 0)
                    {
                        pooledPlanes[uniqueCount++] = current;
                    }
                    else
                    {
                        HalfPlane2D prev = pooledPlanes[uniqueCount - 1];
                        double diff = Math.Abs(current.Angle - prev.Angle);
                        if (diff < Epsilon || Math.Abs(diff - 2.0 * Math.PI) < Epsilon)
                        {
                            // Keep the line that lies to the left of the other (more restrictive)
                            Point2D delta = current.Point - prev.Point;
                            if (prev.Direction.Cross(delta) > Epsilon)
                            {
                                pooledPlanes[uniqueCount - 1] = current;
                            }
                        }
                        else
                        {
                            pooledPlanes[uniqueCount++] = current;
                        }
                    }
                }

                if (uniqueCount < 3)
                {
                    return HalfPlaneIntersectionStatus.UnboundedFeasibleRegion;
                }

                // Deque arrays: store indices and adjacent intersection points
                int[] dqLine = ArrayPool<int>.Shared.Rent(uniqueCount + 2);
                Point2D[] dqPt = ArrayPool<Point2D>.Shared.Rent(uniqueCount + 2);

                try
                {
                    int head = 0;
                    int tail = 0;

                    dqLine[0] = 0;

                    for (int i = 1; i < uniqueCount; i++)
                    {
                        HalfPlane2D current = pooledPlanes[i];

                        // Back pruning
                        while (tail - head >= 1)
                        {
                            Point2D backPt = dqPt[tail - 1];
                            if (!current.Contains(backPt, Epsilon))
                            {
                                tail--;
                            }
                            else
                            {
                                break;
                            }
                        }

                        // Front pruning
                        while (tail - head >= 1)
                        {
                            Point2D frontPt = dqPt[head];
                            if (!current.Contains(frontPt, Epsilon))
                            {
                                head++;
                            }
                            else
                            {
                                break;
                            }
                        }

                        // Compute intersection with previous back line
                        if (!IntersectLines(pooledPlanes[dqLine[tail]], current, out Point2D ip))
                        {
                            continue;
                        }

                        dqPt[tail] = ip;
                        tail++;
                        dqLine[tail] = i;
                    }

                    // Wrap-around pruning
                    while (tail - head >= 2)
                    {
                        Point2D backPt = dqPt[tail - 1];
                        if (!pooledPlanes[dqLine[head]].Contains(backPt, Epsilon))
                        {
                            tail--;
                        }
                        else
                        {
                            break;
                        }
                    }

                    while (tail - head >= 2)
                    {
                        Point2D frontPt = dqPt[head];
                        if (!pooledPlanes[dqLine[tail]].Contains(frontPt, Epsilon))
                        {
                            head++;
                        }
                        else
                        {
                            break;
                        }
                    }

                    int activeCount = tail - head + 1;
                    if (activeCount < 3)
                    {
                        return HalfPlaneIntersectionStatus.EmptyFeasibleRegion;
                    }

                    // Compute final wrap-around intersection
                    if (!IntersectLines(pooledPlanes[dqLine[tail]], pooledPlanes[dqLine[head]], out Point2D wrapPt))
                    {
                        return HalfPlaneIntersectionStatus.EmptyFeasibleRegion;
                    }
                    dqPt[tail] = wrapPt;

                    // Output vertices in CCW order
                    if (outputVertices.Length < activeCount)
                    {
                        throw new ArgumentException($"Output buffer too small: required {activeCount}, provided {outputVertices.Length}.");
                    }

                    for (int i = 0; i < activeCount; i++)
                    {
                        outputVertices[i] = dqPt[head + i];
                    }
                    vertexCount = activeCount;

                    return HalfPlaneIntersectionStatus.BoundedConvexPolygon;
                }
                finally
                {
                    ArrayPool<int>.Shared.Return(dqLine);
                    ArrayPool<Point2D>.Shared.Return(dqPt);
                }
            }
            finally
            {
                ArrayPool<HalfPlane2D>.Shared.Return(pooledPlanes);
            }
        }

        /// <summary>
        /// Computes the Kernel of a simple polygon.
        /// Returns the vertices of the kernel polygon, its vertex count, and its area.
        /// </summary>
        public static bool ComputePolygonKernel(
            ReadOnlySpan<Point2D> polygonVertices,
            Span<Point2D> kernelVertices,
            out int kernelCount,
            out double kernelArea)
        {
            int n = polygonVertices.Length;
            kernelCount = 0;
            kernelArea = 0.0;
            if (n < 3)
            {
                return false;
            }

            // Verify orientation (ensure CCW)
            double signedArea = ComputeSignedArea(polygonVertices);
            bool isCcw = signedArea > 0;

            HalfPlane2D[] edgePlanes = ArrayPool<HalfPlane2D>.Shared.Rent(n);
            try
            {
                for (int i = 0; i < n; i++)
                {
                    Point2D p1 = polygonVertices[i];
                    Point2D p2 = polygonVertices[(i + 1) % n];
                    edgePlanes[i] = isCcw
                        ? HalfPlane2D.FromDirectedSegment(p1, p2)
                        : HalfPlane2D.FromDirectedSegment(p2, p1);
                }

                HalfPlaneIntersectionStatus status = Intersect(
                    new ReadOnlySpan<HalfPlane2D>(edgePlanes, 0, n),
                    kernelVertices,
                    out kernelCount);

                if (status != HalfPlaneIntersectionStatus.BoundedConvexPolygon || kernelCount < 3)
                {
                    kernelCount = 0;
                    return false;
                }

                kernelArea = Math.Abs(ComputeSignedArea(kernelVertices.Slice(0, kernelCount)));
                return kernelArea > Epsilon;
            }
            finally
            {
                ArrayPool<HalfPlane2D>.Shared.Return(edgePlanes);
            }
        }

        /// <summary>
        /// Checks whether a simple polygon is star-shaped, and extracts a representative guard point.
        /// </summary>
        public static bool IsStarShaped(ReadOnlySpan<Point2D> polygonVertices, out Point2D guardPoint)
        {
            Span<Point2D> kernel = stackalloc Point2D[polygonVertices.Length + 4];
            if (ComputePolygonKernel(polygonVertices, kernel, out int count, out double area) && count >= 3)
            {
                // Return centroid of kernel polygon
                double cx = 0, cy = 0;
                for (int i = 0; i < count; i++)
                {
                    cx += kernel[i].X;
                    cy += kernel[i].Y;
                }
                guardPoint = new Point2D(cx / count, cy / count);
                return true;
            }

            guardPoint = Point2D.Zero;
            return false;
        }

        /// <summary>
        /// Clips an arbitrary polygon against a single half-plane using the Sutherland-Hodgman algorithm.
        /// Zero allocations via caller-provided span.
        /// </summary>
        public static void SutherlandHodgmanClip(
            ReadOnlySpan<Point2D> subjectPolygon,
            in HalfPlane2D clippingPlane,
            Span<Point2D> outputPolygon,
            out int outputCount)
        {
            outputCount = 0;
            int n = subjectPolygon.Length;
            if (n == 0) return;

            Point2D s = subjectPolygon[n - 1];
            bool sIn = clippingPlane.Contains(s);

            for (int i = 0; i < n; i++)
            {
                Point2D p = subjectPolygon[i];
                bool pIn = clippingPlane.Contains(p);

                if (pIn)
                {
                    if (!sIn)
                    {
                        // Entering: add intersection
                        HalfPlane2D edgePlane = HalfPlane2D.FromDirectedSegment(s, p);
                        if (IntersectLines(clippingPlane, edgePlane, out Point2D ip))
                        {
                            outputPolygon[outputCount++] = ip;
                        }
                    }
                    outputPolygon[outputCount++] = p;
                }
                else if (sIn)
                {
                    // Leaving: add intersection
                    HalfPlane2D edgePlane = HalfPlane2D.FromDirectedSegment(s, p);
                    if (IntersectLines(clippingPlane, edgePlane, out Point2D ip))
                    {
                        outputPolygon[outputCount++] = ip;
                    }
                }

                s = p;
                sIn = pIn;
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double ComputeSignedArea(ReadOnlySpan<Point2D> pts)
        {
            double sum = 0.0;
            int n = pts.Length;
            for (int i = 0; i < n; i++)
            {
                int j = (i + 1) % n;
                sum += pts[i].Cross(pts[j]);
            }
            return 0.5 * sum;
        }
    }

    // =========================================================================
    // SECTION 2.3: WELZL'S SMALLEST ENCLOSING DISC ENGINE
    // =========================================================================

    /// <summary>
    /// Implements Emo Welzl's (1991) randomized linear-time algorithm for computing
    /// the unique Minimum Enclosing Disc of a 2D point cloud.
    /// Features an unrolled iterative implementation eliminating recursion overhead and stack limits.
    /// </summary>
    public static class WelzlMinimumEnclosingCircle
    {
        private const double Epsilon = 1e-9;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Circle2D CircleFrom1Point(Point2D p) => new(p, 0.0);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Circle2D CircleFrom2Points(Point2D p1, Point2D p2)
        {
            Point2D center = new((p1.X + p2.X) * 0.5, (p1.Y + p2.Y) * 0.5);
            return new Circle2D(center, center.Distance(p1));
        }

        /// <summary>
        /// Computes circumcircle of triangle (p1, p2, p3).
        /// If collinear, falls back to the diameter circle of the two farthest points.
        /// </summary>
        public static Circle2D CircleFrom3Points(Point2D p1, Point2D p2, Point2D p3)
        {
            double d = 2.0 * (p1.X * (p2.Y - p3.Y) + p2.X * (p3.Y - p1.Y) + p3.X * (p1.Y - p2.Y));
            if (Math.Abs(d) < 1e-12)
            {
                // Degenerate collinear points: select maximum distance pair
                double d12 = p1.DistanceSquared(p2);
                double d23 = p2.DistanceSquared(p3);
                double d13 = p1.DistanceSquared(p3);

                if (d12 >= d23 && d12 >= d13) return CircleFrom2Points(p1, p2);
                if (d23 >= d12 && d23 >= d13) return CircleFrom2Points(p2, p3);
                return CircleFrom2Points(p1, p3);
            }

            double p1Sq = p1.X * p1.X + p1.Y * p1.Y;
            double p2Sq = p2.X * p2.X + p2.Y * p2.Y;
            double p3Sq = p3.X * p3.X + p3.Y * p3.Y;

            double ux = (p1Sq * (p2.Y - p3.Y) + p2Sq * (p3.Y - p1.Y) + p3Sq * (p1.Y - p2.Y)) / d;
            double uy = (p1Sq * (p3.X - p2.X) + p2Sq * (p1.X - p3.X) + p3Sq * (p2.X - p1.X)) / d;
            Point2D center = new(ux, uy);
            return new Circle2D(center, center.Distance(p1));
        }

        /// <summary>
        /// Unrolled iterative implementation of Welzl's algorithm.
        /// Guarantees O(1) stack space and zero stack-overflow risk even for 1,000,000 points.
        /// Expected time complexity: O(N).
        /// </summary>
        public static Circle2D ComputeSmallestEnclosingDisc(Span<Point2D> points, int? randomSeed = null)
        {
            int n = points.Length;
            if (n == 0) return new Circle2D(Point2D.Zero, 0.0);
            if (n == 1) return CircleFrom1Point(points[0]);

            // In-place Fisher-Yates shuffle
            Random rng = randomSeed.HasValue ? new Random(randomSeed.Value) : new Random();
            for (int i = n - 1; i > 0; i--)
            {
                int j = rng.Next(i + 1);
                (points[i], points[j]) = (points[j], points[i]);
            }

            Circle2D c = CircleFrom2Points(points[0], points[1]);

            for (int i = 2; i < n; i++)
            {
                if (!c.Contains(points[i], Epsilon))
                {
                    // points[i] must be on boundary of enclosing disc of points[0...i]
                    c = CircleFrom1Point(points[i]);
                    for (int j = 0; j < i; j++)
                    {
                        if (!c.Contains(points[j], Epsilon))
                        {
                            // points[i] and points[j] must both be on boundary
                            c = CircleFrom2Points(points[i], points[j]);
                            for (int k = 0; k < j; k++)
                            {
                                if (!c.Contains(points[k], Epsilon))
                                {
                                    // points[i], points[j], points[k] define circumcircle
                                    c = CircleFrom3Points(points[i], points[j], points[k]);
                                }
                            }
                        }
                    }
                }
            }

            return c;
        }
    }

    // =========================================================================
    // SECTION 2.4: LOW-DIMENSIONAL LINEAR PROGRAMMING (SEIDEL 2D)
    // =========================================================================

    /// <summary>
    /// Implements Raimund Seidel's (1991) randomized incremental 2D Linear Programming solver.
    /// Solves: Maximize c_x * x + c_y * y subject to A * x &lt;= b in O(N) expected time.
    /// </summary>
    public static class LowDimensionalLinearProgramming2D
    {
        private const double Epsilon = 1e-9;

        /// <summary>
        /// Solves a 2D linear program bounded by a box [-M, M]^2.
        /// </summary>
        public static LpStatus Solve(
            ReadOnlySpan<HalfPlane2D> constraints,
            Point2D objective,
            double boundingBoxM,
            out Point2D optimalPoint,
            out double optimalValue,
            int? randomSeed = null)
        {
            optimalPoint = Point2D.Zero;
            optimalValue = double.NegativeInfinity;

            int n = constraints.Length;

            // Initial optimum on bounding box
            double bestX = objective.X >= 0 ? boundingBoxM : -boundingBoxM;
            double bestY = objective.Y >= 0 ? boundingBoxM : -boundingBoxM;
            Point2D currentOpt = new(bestX, bestY);

            // Rent array to shuffle constraints
            HalfPlane2D[] shuffled = ArrayPool<HalfPlane2D>.Shared.Rent(n);
            try
            {
                constraints.CopyTo(shuffled);
                Random rng = randomSeed.HasValue ? new Random(randomSeed.Value) : new Random();
                for (int i = n - 1; i > 0; i--)
                {
                    int j = rng.Next(i + 1);
                    (shuffled[i], shuffled[j]) = (shuffled[j], shuffled[i]);
                }

                // Incremental addition
                for (int i = 0; i < n; i++)
                {
                    HalfPlane2D cons = shuffled[i];
                    if (cons.Contains(currentOpt, Epsilon))
                    {
                        continue;
                    }

                    // currentOpt violates constraint i: new optimum MUST lie on boundary line of cons!
                    // Line: cons.Point + t * cons.Direction
                    // Parameterize by t: x(t) = cons.Point.X + t * cons.Direction.X
                    //                   y(t) = cons.Point.Y + t * cons.Direction.Y
                    // Objective in t: objective.X * x(t) + objective.Y * y(t) = (objective . cons.Direction) * t + const
                    double objSlope = objective.Dot(cons.Direction);

                    double tMin = -2.0 * boundingBoxM;
                    double tMax = 2.0 * boundingBoxM;

                    bool infeasible = false;

                    // Intersect with all previous constraints 0 .. i - 1
                    for (int j = 0; j < i; j++)
                    {
                        HalfPlane2D prev = shuffled[j];
                        // Evaluate prev.Direction.Cross((cons.Point + t * cons.Direction) - prev.Point) >= 0
                        // prev.Direction.Cross(cons.Point - prev.Point) + t * prev.Direction.Cross(cons.Direction) >= 0
                        double cp = prev.Direction.Cross(cons.Direction);
                        double cp0 = prev.Direction.Cross(cons.Point - prev.Point);

                        // Inequality: cp * t + cp0 >= -Epsilon  ==>  cp * t >= -cp0 - Epsilon
                        if (Math.Abs(cp) < 1e-11)
                        {
                            // Parallel line
                            if (cp0 < -Epsilon)
                            {
                                infeasible = true;
                                break;
                            }
                        }
                        else if (cp > 0)
                        {
                            // t >= (-cp0) / cp
                            double bound = -cp0 / cp;
                            tMin = Math.Max(tMin, bound);
                        }
                        else
                        {
                            // cp < 0 ==> t <= (-cp0) / cp
                            double bound = -cp0 / cp;
                            tMax = Math.Min(tMax, bound);
                        }

                        if (tMin > tMax + Epsilon)
                        {
                            infeasible = true;
                            break;
                        }
                    }

                    if (infeasible)
                    {
                        return LpStatus.Infeasible;
                    }

                    // Choose optimal t on interval [tMin, tMax]
                    double bestT = objSlope >= 0 ? tMax : tMin;
                    currentOpt = cons.Point + cons.Direction * bestT;
                }

                optimalPoint = currentOpt;
                optimalValue = objective.Dot(currentOpt);
                return LpStatus.Optimal;
            }
            finally
            {
                ArrayPool<HalfPlane2D>.Shared.Return(shuffled);
            }
        }
    }

    // =========================================================================
    // SECTION 2.5: COMPREHENSIVE SELF-VALIDATING TEST HARNESS
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===============================================================================");
            Console.WriteLine("WEEK 66 DAY 461: HALF-PLANE INTERSECTION, KERNEL & LOW-DIMENSIONAL LP HARNESS");
            Console.WriteLine("===============================================================================");

            TestSquareHalfPlaneIntersection();
            TestEmptyHalfPlaneIntersection();
            TestStarPolygonKernelExtraction();
            TestConcavePolygonEmptyKernel();
            TestSeidel2DLinearProgramming();
            TestWelzlSmallestEnclosingDiscBasic();
            TestWelzlStress100KPoints();

            Console.WriteLine("\n[SUCCESS] ALL TEST SUITES PASSED STRICT VERIFICATION HARNESS!");
        }

        private static void TestSquareHalfPlaneIntersection()
        {
            Console.Write("--> Running TestSquareHalfPlaneIntersection... ");

            // 4 half-planes forming square [0, 10] x [0, 10], plus diagonal cut x + y <= 15
            Span<HalfPlane2D> planes = stackalloc HalfPlane2D[5]
            {
                HalfPlane2D.FromDirectedSegment(new Point2D(0, 0), new Point2D(10, 0)),   // y >= 0
                HalfPlane2D.FromDirectedSegment(new Point2D(10, 0), new Point2D(10, 10)), // x <= 10
                HalfPlane2D.FromDirectedSegment(new Point2D(10, 10), new Point2D(0, 10)), // y <= 10
                HalfPlane2D.FromDirectedSegment(new Point2D(0, 10), new Point2D(0, 0)),   // x >= 0
                HalfPlane2D.FromDirectedSegment(new Point2D(10, 5), new Point2D(5, 10))   // x + y <= 15
            };

            Span<Point2D> output = stackalloc Point2D[16];
            HalfPlaneIntersectionStatus status = HalfPlaneIntersectionEngine.Intersect(planes, output, out int count);

            Debug.Assert(status == HalfPlaneIntersectionStatus.BoundedConvexPolygon, "Must be bounded convex polygon.");
            Debug.Assert(count == 5, $"Expected 5 vertices for clipped square, got {count}.");

            double area = Math.Abs(HalfPlaneIntersectionEngine.ComputeSignedArea(output.Slice(0, count)));
            // Area = Square(100) - Corner Triangle(0.5 * 5 * 5) = 100 - 12.5 = 87.5
            Debug.Assert(Math.Abs(area - 87.5) < 1e-6, $"Expected area 87.5, got {area:F4}.");

            Console.WriteLine($"PASSED (Vertices: {count}, Area: {area:F2})");
        }

        private static void TestEmptyHalfPlaneIntersection()
        {
            Console.Write("--> Running TestEmptyHalfPlaneIntersection... ");

            // Contradictory half-planes: x <= 2 AND x >= 5
            Span<HalfPlane2D> planes = stackalloc HalfPlane2D[4]
            {
                HalfPlane2D.FromDirectedSegment(new Point2D(2, 0), new Point2D(2, 10)),  // x <= 2
                HalfPlane2D.FromDirectedSegment(new Point2D(5, 10), new Point2D(5, 0)),  // x >= 5
                HalfPlane2D.FromDirectedSegment(new Point2D(0, 0), new Point2D(10, 0)),  // y >= 0
                HalfPlane2D.FromDirectedSegment(new Point2D(10, 10), new Point2D(0, 10)) // y <= 10
            };

            Span<Point2D> output = stackalloc Point2D[16];
            HalfPlaneIntersectionStatus status = HalfPlaneIntersectionEngine.Intersect(planes, output, out int count);

            Debug.Assert(status == HalfPlaneIntersectionStatus.EmptyFeasibleRegion, "Must detect empty feasible region.");
            Debug.Assert(count == 0, "Vertex count must be 0.");

            Console.WriteLine("PASSED (Detected Empty Feasible Region)");
        }

        private static void TestStarPolygonKernelExtraction()
        {
            Console.Write("--> Running TestStarPolygonKernelExtraction... ");

            // 8-vertex 4-pointed star polygon
            Span<Point2D> star = stackalloc Point2D[8]
            {
                new(0, 3), new(1, 1), new(3, 0), new(1, -1),
                new(0, -3), new(-1, -1), new(-3, 0), new(-1, 1)
            };

            Span<Point2D> kernel = stackalloc Point2D[16];
            bool isStar = HalfPlaneIntersectionEngine.ComputePolygonKernel(star, kernel, out int count, out double area);

            Debug.Assert(isStar, "Polygon must be star-shaped.");
            Debug.Assert(count == 8, $"Kernel should have 8 vertices, got {count}.");
            Debug.Assert(Math.Abs(area - 6.0) < 1e-6, $"Expected kernel area 6.0, got {area:F4}.");

            bool hasGuard = HalfPlaneIntersectionEngine.IsStarShaped(star, out Point2D guard);
            Debug.Assert(hasGuard, "Must locate guard point.");
            Debug.Assert(Math.Abs(guard.X) < 1e-6 && Math.Abs(guard.Y) < 1e-6, "Guard should be near origin.");

            Console.WriteLine($"PASSED (Star Kernel Vertices: {count}, Area: {area:F2}, Guard: {guard})");
        }

        private static void TestConcavePolygonEmptyKernel()
        {
            Console.Write("--> Running TestConcavePolygonEmptyKernel... ");

            // U-shaped concave polygon with empty kernel
            Span<Point2D> uShape = stackalloc Point2D[8]
            {
                new(0, 0), new(4, 0), new(4, 4), new(3, 4),
                new(3, 1), new(1, 1), new(1, 4), new(0, 4)
            };

            Span<Point2D> kernel = stackalloc Point2D[16];
            bool isStar = HalfPlaneIntersectionEngine.ComputePolygonKernel(uShape, kernel, out int count, out double area);

            Debug.Assert(!isStar, "U-shape polygon must NOT be star-shaped.");
            Debug.Assert(count == 0, "Kernel vertex count must be 0.");

            Console.WriteLine("PASSED (Confirmed Non-Star Polygon, Kernel Empty)");
        }

        private static void TestSeidel2DLinearProgramming()
        {
            Console.Write("--> Running TestSeidel2DLinearProgramming... ");

            // Maximize 3x + 2y
            // Subject to:
            // x + y <= 4
            // x + 3y <= 6
            // x >= 0 (-x <= 0)
            // y >= 0 (-y <= 0)
            Span<HalfPlane2D> constraints = stackalloc HalfPlane2D[4]
            {
                HalfPlane2D.FromLinearInequality(1.0, 1.0, 4.0),
                HalfPlane2D.FromLinearInequality(1.0, 3.0, 6.0),
                HalfPlane2D.FromLinearInequality(-1.0, 0.0, 0.0),
                HalfPlane2D.FromLinearInequality(0.0, -1.0, 0.0)
            };

            Point2D objective = new(3.0, 2.0);
            LpStatus status = LowDimensionalLinearProgramming2D.Solve(
                constraints, objective, 1000.0, out Point2D optPt, out double optVal, randomSeed: 42);

            Debug.Assert(status == LpStatus.Optimal, "LP must solve to optimal.");
            Debug.Assert(Math.Abs(optPt.X - 4.0) < 1e-6 && Math.Abs(optPt.Y - 0.0) < 1e-6,
                $"Expected optimal point (4, 0), got {optPt}.");
            Debug.Assert(Math.Abs(optVal - 12.0) < 1e-6, $"Expected optimal value 12.0, got {optVal}.");

            Console.WriteLine($"PASSED (Optimum: {optPt}, Value: {optVal:F2})");
        }

        private static void TestWelzlSmallestEnclosingDiscBasic()
        {
            Console.Write("--> Running TestWelzlSmallestEnclosingDiscBasic... ");

            // Points forming square [0, 2] x [0, 2] with interior point (1, 1)
            Point2D[] pts = new Point2D[]
            {
                new(0, 0), new(2, 0), new(2, 2), new(0, 2), new(1, 1)
            };

            Circle2D c = WelzlMinimumEnclosingCircle.ComputeSmallestEnclosingDisc(pts.AsSpan(), randomSeed: 123);

            Debug.Assert(Math.Abs(c.Center.X - 1.0) < 1e-6 && Math.Abs(c.Center.Y - 1.0) < 1e-6,
                $"Center should be (1, 1), got {c.Center}.");
            Debug.Assert(Math.Abs(c.Radius - Math.Sqrt(2.0)) < 1e-6,
                $"Radius should be sqrt(2) ~ 1.414213, got {c.Radius}.");

            foreach (Point2D p in pts)
            {
                Debug.Assert(c.Contains(p), $"Point {p} must be contained inside circle.");
            }

            Console.WriteLine($"PASSED (Center: {c.Center}, Radius: {c.Radius:F4})");
        }

        private static void TestWelzlStress100KPoints()
        {
            Console.Write("--> Running TestWelzlStress100KPoints (N = 100,000)... ");

            const int n = 100_000;
            Point2D[] points = new Point2D[n];
            Random rng = new(999);

            // Generate 100,000 random points inside unit circle
            for (int i = 0; i < n; i++)
            {
                double r = Math.Sqrt(rng.NextDouble());
                double theta = rng.NextDouble() * 2.0 * Math.PI;
                points[i] = new Point2D(r * Math.Cos(theta), r * Math.Sin(theta));
            }

            Stopwatch sw = Stopwatch.StartNew();
            Circle2D disc = WelzlMinimumEnclosingCircle.ComputeSmallestEnclosingDisc(points.AsSpan(), randomSeed: 42);
            sw.Stop();

            // Verify center near origin and radius near 1.0
            Debug.Assert(disc.Center.Length() < 0.05, $"Center should be close to origin, got {disc.Center}.");
            Debug.Assert(Math.Abs(disc.Radius - 1.0) < 0.01, $"Radius should be close to 1.0, got {disc.Radius}.");

            // Verify all 100,000 points are contained within disc
            for (int i = 0; i < n; i++)
            {
                Debug.Assert(disc.Contains(points[i], 1e-6), $"Point {points[i]} not contained in disc!");
            }

            Console.WriteLine($"PASSED in {sw.ElapsedMilliseconds} ms (Radius: {disc.Radius:F6}, All points enclosed)");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Complexity & Proofs

```
                      ALGORITHMIC COMPLEXITY COMPARISON SPECTRUM
                      
   Paradigm                 Deterministic / Expected   Time Complexity      Auxiliary Space
   ────────────────────────────────────────────────────────────────────────────────────────
   Naive Plane Clipping     Deterministic              O(N^3)               O(N)
   Divide-and-Conquer       Deterministic              O(N log N)           O(N)
   Halperin-Fortune Deque   Deterministic              O(N log N)           O(N)
   Megiddo Prune-and-Search Deterministic              O(N)                 O(N)
   Seidel Incremental LP    Expected                   O(N) (D=2)           O(N)
   Welzl Smallest Disc      Expected                   O(N)                 O(1) Iterative
```

#### 3.1.1 Theorem (Polar-Sorted Deque Time Complexity)
The Halperin-Fortune polar-sorted deque algorithm computes the intersection of $N$ half-planes in $\mathcal{O}(N \log N)$ time in the worst case, and uses $\mathcal{O}(N)$ auxiliary space.

**Proof:**
1. **Sorting Phase:** Computing the polar angle $\theta_i = \text{atan2}(d_y, d_x)$ for $N$ half-planes takes $\mathcal{O}(N)$ operations. Sorting $N$ floating-point angles requires $\mathcal{O}(N \log N)$ comparisons. Parallel line deduplication scans the sorted array in a single linear pass of $\mathcal{O}(N)$ operations.
2. **Deque Processing Phase:**
   Consider the amortized cost of the deque operations. Define the potential function:
   $$\Phi = |Q_{\text{lines}}|$$
   where $|Q_{\text{lines}}|$ is the number of active half-planes currently in the deque.
   - For each half-plane $H_i$, it is pushed onto the back of the deque exactly once. Total pushes across the entire algorithm is at most $N$.
   - Each execution of `pop_back()` or `pop_front()` removes an existing half-plane from the deque and strictly decreases $\Phi$ by $1$.
   - Because a half-plane cannot be popped unless it was previously pushed, the total number of pop operations cannot exceed the total number of push operations:
     $$\text{Total Pops} \le \text{Total Pushes} \le N$$
   - Each pop operation performs an intersection test and containment check in $\mathcal{O}(1)$ time.
   - Therefore, the total time spent in all while-loops across all $N$ steps is bounded by $\mathcal{O}(N)$.
3. **Wrap-Around Pruning Phase:** The final cyclic wrap-around checks also perform pop operations bounded by the remaining deque length $\le N$.
4. **Vertex Output Phase:** Computing the intersection of adjacent deque edges takes $\mathcal{O}(|Q_{\text{lines}}|) \le \mathcal{O}(N)$ time.
Summing all phases: $\mathcal{O}(N \log N) + \mathcal{O}(N) = \mathcal{O}(N \log N)$. $\blacksquare$

#### 3.1.2 Optimality Lower Bound ($\Omega(N \log N)$)
Can general half-plane intersection be solved faster than $\Omega(N \log N)$ in the algebraic computation tree model?
**Theorem:** Computing the intersection of $N$ half-planes has an $\Omega(N \log N)$ lower bound.
**Proof via Reduction from Sorting:**
Given $N$ real numbers $x_1, x_2, \dots, x_N$, consider the parabola $y = x^2$. For each $x_i$, construct the tangent line to the parabola at $(x_i, x_i^2)$:
$$\ell_i: y = 2 x_i x - x_i^2 \implies 2 x_i x - y - x_i^2 \le 0$$
Define the half-plane $H_i$ as the region above the tangent line: $y \ge 2 x_i x - x_i^2$.
The intersection $\bigcap_{i=1}^N H_i$ forms an unbounded convex polygon whose boundary vertices lie exactly on the parabola at the points $(x_i, x_i^2)$. Traversing the boundary vertices in counter-clockwise order yields the sorted sequence of the input numbers $x_i$. Since comparison-based sorting requires $\Omega(N \log N)$ operations, half-plane intersection has a lower bound of $\Omega(N \log N)$. $\blacksquare$

---

### 3.2 Backward Analysis Proof for Seidel's 2D Linear Programming

The brilliance of Raimund Seidel's randomized incremental linear programming algorithm lies in **Backward Analysis** (invented by Raimund Seidel). Rather than analyzing the forward probability distribution of adding constraint $i$ to constraints $1 \dots i-1$, backward analysis fixes the set of the first $i$ constraints and analyzes the process in reverse—imagining removing a randomly chosen constraint from $S_i = \{H_1, \dots, H_i\}$.

```
                       BACKWARD ANALYSIS VISUALIZATION
                       
            Constraints S_i = {H_1, H_2, ..., H_i}
            Optimum v_i is defined by the intersection of AT MOST 2 constraints!
            
                                      Line H_a
                                          \       / Line H_b
                                           \     /
                                            \   /
                                             \ /
                                              * v_i (Active Set = {H_a, H_b})
                                             / \
                                            /   \
            
            Question: If we remove constraint H_k uniformly at random from S_i:
                      Does v_i change?
                      
            - If H_k is NOT H_a and NOT H_b: v_{i-1} == v_i (No recalculation needed!)
            - If H_k is H_a OR H_b:          v_{i-1} != v_i (Recalculation triggered!)
            
            Probability of recalculation: P(H_k in {H_a, H_b}) <= 2 / i
```

#### Formal Backward Analysis Proof
Let $S_i$ be a fixed subset of $i$ constraints chosen from the $N$ total constraints.
Let $v_i$ be the unique optimal vertex for the subproblem defined by $S_i$.
In 2D, any non-degenerate basic feasible optimal solution is determined by the intersection of at most $D = 2$ constraints (the **basis** or active constraint set $\mathcal{B}(S_i)$).

1. In the randomized incremental algorithm, each constraint $H_k \in S_i$ has an equal probability of being the last constraint inserted:
   $$\mathbb{P}(H_i = H_k) = \frac{1}{i} \quad \text{for each } H_k \in S_i$$
2. The optimal solution $v_{i-1}$ of the subproblem on $S_{i-1} = S_i \setminus \{H_i\}$ violates $H_i$ if and only if $H_i \in \mathcal{B}(S_i)$.
3. Because $|\mathcal{B}(S_i)| \le 2$, the probability that the $i$-th constraint causes a violation is:
   $$\mathbb{P}(\text{Violation at step } i) = \mathbb{P}(H_i \in \mathcal{B}(S_i)) \le \frac{|\mathcal{B}(S_i)|}{i} \le \frac{2}{i}$$
4. **Conditional Work Analysis:**
   - If no violation occurs (probability $\ge 1 - 2/i$): The new optimum is $v_i = v_{i-1}$. Work required is $\mathcal{O}(1)$ (evaluating inequality $a_i x + b_i y \le c_i$).
   - If a violation occurs (probability $\le 2/i$): We must solve a 1D linear program by projecting all $i-1$ constraints onto the boundary line of $H_i$. Work required is $c \cdot i$ for some constant $c$.
5. **Expected Work at Step $i$:**
   $$\mathbb{E}[W_i] \le \left(1 - \frac{2}{i}\right) \cdot \mathcal{O}(1) + \left(\frac{2}{i}\right) \cdot (c \cdot i) = \mathcal{O}(1) + 2c = \mathcal{O}(1)$$
6. **Total Expected Time across all $N$ Constraints:**
   $$\mathbb{E}[T(N)] = \sum_{i=1}^N \mathbb{E}[W_i] \le \sum_{i=1}^N \mathcal{O}(1) = \mathcal{O}(N)$$

**Generalization to Dimension $D$:**
In dimension $D$, solving a violated constraint requires solving an LP in dimension $D-1$ with $i-1$ constraints. The recurrence for the expected time $T_D(N)$ is:
$$\mathbb{E}[T_D(N)] = \mathbb{E}[T_D(N-1)] + \mathcal{O}(D) + \frac{D}{N} \mathbb{E}[T_{D-1}(N-1)]$$
Unrolling this recurrence yields:
$$\mathbb{E}[T_D(N)] = \mathcal{O}\left(\sum_{d=1}^D \frac{d}{d!} D! N\right) = \mathcal{O}(D! \cdot N)$$
For any fixed dimension $D$, $D!$ is a constant, proving linear expected time $\mathcal{O}(N)$! $\blacksquare$

---

### 3.3 Rigorous Backward Analysis Proof for Welzl's Minimum Enclosing Disc

Let $\mathcal{P} = \{p_1, \dots, p_N\}$ be a random permutation of $N$ points in $\mathbb{R}^2$.
Let $D_i = \text{MD}(\{p_1, \dots, p_i\})$ denote the unique minimum enclosing disc of the first $i$ points.

1. **Basis Size Invariant:**
   For any subset of points, its minimum enclosing disc is uniquely determined by a minimal basis $B \subset \{p_1, \dots, p_i\}$ of at most 3 points ($|B| \le 3$).
2. **Violation Condition:**
   When point $p_i$ is evaluated:
   - If $p_i \in D_{i-1}$, then $D_i = D_{i-1}$.
   - If $p_i \notin D_{i-1}$, then $p_i$ **must lie on the boundary** of $D_i$. Thus, $p_i \in B(\{p_1, \dots, p_i\})$.
3. **Probability of Violation:**
   By backward analysis, consider the fixed set $\{p_1, \dots, p_i\}$. Because the points were permuted uniformly at random, $p_i$ is equally likely to be any of the $i$ points. Since at most 3 points define the basis of $D_i$:
   $$\mathbb{P}(p_i \notin D_{i-1}) = \mathbb{P}(p_i \in B) \le \frac{3}{i}$$
4. **Recursive Complexity Recurrence:**
   Let $T(i, j)$ denote the expected time to compute the minimum enclosing disc of $i$ points with $j$ points already fixed on the boundary ($j \in \{0, 1, 2, 3\}$).
   - If $j = 3$ or $i = 0$: $T(i, 3) = \mathcal{O}(1)$ (disc is uniquely defined by the 3 points).
   - For $j < 3$:
     $$T(i, j) \le T(i - 1, j) + \frac{3 - j}{i} T(i - 1, j + 1) + \mathcal{O}(1)$$
5. **Inductive Resolution:**
   - **Level $j = 2$:** Two points fixed on boundary. At most $3 - 2 = 1$ point can be added to boundary:
     $$T(i, 2) \le T(i - 1, 2) + \frac{1}{i} \mathcal{O}(1) + \mathcal{O}(1) \implies T(N, 2) = \mathcal{O}(N)$$
   - **Level $j = 1$:** One point fixed on boundary:
     $$T(i, 1) \le T(i - 1, 1) + \frac{2}{i} T(i - 1, 2) + \mathcal{O}(1) = T(i - 1, 1) + \frac{2}{i} \mathcal{O}(i) + \mathcal{O}(1) = T(i - 1, 1) + \mathcal{O}(1) \implies T(N, 1) = \mathcal{O}(N)$$
   - **Level $j = 0$:** Zero points fixed on boundary:
     $$T(i, 0) \le T(i - 1, 0) + \frac{3}{i} T(i - 1, 1) + \mathcal{O}(1) = T(i - 1, 0) + \frac{3}{i} \mathcal{O}(i) + \mathcal{O}(1) = T(i - 1, 0) + \mathcal{O}(1) \implies T(N, 0) = \mathcal{O}(N)$$

Thus, Welzl's algorithm executes in strictly $\mathcal{O}(N)$ expected time. $\blacksquare$

---

### 3.4 Hardware Mechanical Sympathy & Systems Architecture

```
                             64-BYTE CPU CACHE LINE LAYOUT
   
   ┌────────────────────────────────────────────────────────────────────────┐
   │ Point2D [0]     │ Point2D [1]     │ Point2D [2]     │ Point2D [3]      │
   │ X: 8B  │ Y: 8B  │ X: 8B  │ Y: 8B  │ X: 8B  │ Y: 8B  │ X: 8B  │ Y: 8B   │
   │ 16 Bytes        │ 16 Bytes        │ 16 Bytes        │ 16 Bytes         │
   └────────────────────────────────────────────────────────────────────────┘
   ◄─────────────────────────── 64-Byte Cache Line ────────────────────────►
```

#### Cache Line Density & Data Layout
- Modern x86-64 and ARM64 CPUs transfer memory between main DRAM and CPU caches in discrete **64-byte cache lines**.
- The `Point2D` struct contains two 64-bit doubles ($2 \times 8 = 16\text{ bytes}$). Exactly **four** consecutive points fit into a single 64-byte cache line.
- The `HalfPlane2D` struct contains one `Point2D` (16 bytes), one direction `Point2D` (16 bytes), and one double angle (8 bytes), padded to 40 bytes or packed into 32 bytes if the base point is implicit.
- Storing half-planes in contiguous memory buffers (`Span<HalfPlane2D>`) maximizes hardware prefetcher hit rates. The CPU L1 streaming prefetcher detects the sequential memory access pattern during polar sorting and sequential scanning, pre-loading data lines with near-zero latency penalty.

#### Branch Predictor Sympathy in Incremental Algorithms
In modern pipelined architectures (e.g., Intel Golden Cove, AMD Zen 4, Apple M-series), a branch misprediction incurs a heavy penalty of $15 \dots 20$ pipeline flush cycles.
In Seidel's LP and Welzl's algorithm:
- The condition `cons.Contains(currentOpt)` or `c.Contains(points[i])` is evaluated at every iteration $i$.
- The probability that the condition is **true** (no recalculation needed) is:
  $$\mathbb{P}(\text{Branch Not Taken}) \ge 1 - \frac{3}{i}$$
- When $i = 100$, the branch is not taken with $97\%$ probability.
- When $i = 10,000$, the branch is not taken with $99.97\%$ probability.
The hardware branch target buffer (BTB) quickly locks onto this highly biased branch, resulting in virtually zero branch mispredictions over the outer loop!

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Trace 1: Polar-Sorted Deque Half-Plane Intersection on a Regular Pentagon

Consider five inward-facing half-planes bounding a regular pentagon centered at the origin, with bounding radius $R = 2.0$. The directed edges $H_0 \dots H_4$ are oriented counter-clockwise:

```
                            REGULAR PENTAGON TRACE
                                     
                                     Y ^
                                       │     H1 (theta = 72 deg)
                                     P1│*
                                      /│ \
                                     / │  \
              H2 (theta = 144 deg)  /  │   \
                                   /   │    \  H0 (theta = 0 deg)
                               P2 *    │     * P0
                                   \   │    /
                                    \  │   /
              H3 (theta = 216 deg)   \ │  /    H4 (theta = 288 deg)
                                     *─┼─*
                                    P3 │ P4
             ──────────────────────────┼─────────────────────────► X
                                       │
```

#### Step-by-Step Deque State Evolution Table

| Step | Half-Plane $H_i$ | Polar Angle $\theta_i$ | Deque Lines $Q_{\text{lines}}$ | Evaluated Intersection | Outside Test? | Action Taken | Deque State After Step |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **0** | $H_0$ | $0.0^\circ$ | $[H_0]$ | None | N/A | Initial Push | $[H_0]$ |
| **1** | $H_1$ | $72.0^\circ$ | $[H_0, H_1]$ | $H_0 \cap H_1 = P_0$ | Inside $H_1$ | Push $H_1$ | $[H_0, H_1]$ |
| **2** | $H_2$ | $144.0^\circ$ | $[H_0, H_1, H_2]$ | $H_1 \cap H_2 = P_1$ | Inside $H_2$ | Push $H_2$ | $[H_0, H_1, H_2]$ |
| **3** | $H_3$ | $216.0^\circ$ | $[H_0, H_1, H_2, H_3]$ | $H_2 \cap H_3 = P_2$ | Inside $H_3$ | Push $H_3$ | $[H_0, H_1, H_2, H_3]$ |
| **4** | $H_4$ | $288.0^\circ$ | $[H_0 \dots H_4]$ | $H_3 \cap H_4 = P_3$ | Inside $H_4$ | Push $H_4$ | $[H_0, H_1, H_2, H_3, H_4]$ |
| **5** | Wrap-Around | Cyclic Check | $H_4 \cap H_3$ vs $H_0$ | $P_3$ | Inside $H_0$ | No Pop Back | Retain $H_4$ |
| **6** | Wrap-Around | Cyclic Check | $H_0 \cap H_1$ vs $H_4$ | $P_0$ | Inside $H_4$ | No Pop Front | Retain $H_0$ |

Because all half-planes are non-redundant and form a strictly convex cycle, zero pops occurred. The adjacent line intersections yield the five exact vertices $P_0, P_1, P_2, P_3, P_4$ of the regular pentagon in counter-clockwise order!

---

### 4.2 Trace 2: Welzl's Algorithm Step-by-Step Recursive & Iterative Execution Trace

Consider five points:
- $p_0 = (0, 0)$
- $p_1 = (4, 0)$
- $p_2 = (4, 3)$
- $p_3 = (0, 3)$
- $p_4 = (2, 1.5)$ (interior centroid)

```
                            WELZL EXECUTION POINT SET
                            
                            Y ^
                              │  p3 (0, 3)                p2 (4, 3)
                              │  *────────────────────────*
                              │  │                        │
                              │  │       * p4 (2, 1.5)    │
                              │  │                        │
                              │  *────────────────────────*
                              │  p0 (0, 0)                p1 (4, 0)
                 ─────────────┼──────────────────────────────────────► X
                              │
```

#### Step-by-Step Iterative Loop Trace

| Outer $i$ | Evaluated Point $p_i$ | Current Disc Before Evaluation | Contains $p_i$? | Sub-Loop $j$ | Sub-Loop $k$ | Boundary Action & Updated Disc |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Init** | $p_0, p_1$ | N/A | N/A | N/A | N/A | Initialize: $C_1 = \text{Circle2}(p_0, p_1) \implies \text{Center}=(2, 0), R=2.0$ |
| **$i = 2$** | $p_2 = (4, 3)$ | $\text{Center}=(2, 0), R=2.0$ | **NO** ($\text{Dist}^2 = 4 + 9 = 13 > 4$) | $j=0: p_0$ <br> $j=1: p_1$ | N/A | $p_2$ must be on boundary! <br> Reset: $C = \text{Circle1}(p_2)$ <br> $j=0: p_0 \notin C \implies C = \text{Circle2}(p_2, p_0)$ <br> $j=1: p_1$ is inside $\text{Circle2}(p_2, p_0)$! <br> Result: $\text{Center}=(2, 1.5), R=2.5$ |
| **$i = 3$** | $p_3 = (0, 3)$ | $\text{Center}=(2, 1.5), R=2.5$ | **YES** ($\text{Dist}^2 = 4 + 2.25 = 6.25 \le 6.25$) | None | None | No update! $C$ remains $\text{Center}=(2, 1.5), R=2.5$. |
| **$i = 4$** | $p_4 = (2, 1.5)$ | $\text{Center}=(2, 1.5), R=2.5$ | **YES** ($\text{Dist}^2 = 0 \le 6.25$) | None | None | No update! Interior point ignored. |

**Final Output:** Disc centered at $(2.0, 1.5)$ with radius $R = 2.5$.
Notice how points $p_3$ and $p_4$ were immediately accepted in $\mathcal{O}(1)$ time without triggering nested loops, demonstrating why Welzl runs in linear expected time!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 Problem 1: Bounded Polygon Kernel & Area Calculation

#### Problem Specification
Given an arbitrary simple polygon with $N$ vertices ($3 \le N \le 10^5$), determine whether the polygon is star-shaped. If it is star-shaped, compute the exact area of its kernel. If the kernel is empty or a degenerate point/line segment, output $0.0$.

#### Architectural Blueprint
1. Check the polygon's winding orientation using the 2D cross-product shoelace formula. If clockwise, reverse the vertex sequence to enforce counter-clockwise orientation.
2. For each edge $V_i \to V_{i+1}$, construct a directed half-plane with interior to the left.
3. Compute the intersection of the $N$ half-planes using `HalfPlaneIntersectionEngine.Intersect`.
4. If the intersection status is `BoundedConvexPolygon` and vertex count $\ge 3$, compute the area of the resulting convex polygon using the shoelace formula. Otherwise, return $0.0$.

#### Production-Level C# Implementation

```csharp
using System;
using AdvancedGeometry.LowDimension;

namespace AdvancedGeometry.Practice
{
    public static class PolygonKernelSolver
    {
        /// <summary>
        /// Computes the exact area of the kernel of a simple polygon.
        /// Returns 0.0 if the polygon is not star-shaped.
        /// </summary>
        public static double GetPolygonKernelArea(ReadOnlySpan<Point2D> polygonVertices)
        {
            if (polygonVertices.Length < 3) return 0.0;

            Span<Point2D> kernelVertices = stackalloc Point2D[polygonVertices.Length + 8];
            if (HalfPlaneIntersectionEngine.ComputePolygonKernel(
                polygonVertices, kernelVertices, out int count, out double area))
            {
                return area;
            }

            return 0.0;
        }

        public static void RunTests()
        {
            // Test 1: Convex hexagon (Kernel Area == Polygon Area)
            Point2D[] hex = new Point2D[]
            {
                new(2, 0), new(1, 1.732), new(-1, 1.732),
                new(-2, 0), new(-1, -1.732), new(1, -1.732)
            };
            double hexArea = GetPolygonKernelArea(hex);
            double expectedHexArea = 0.5 * 3.0 * Math.Sqrt(3.0) * (2.0 * 2.0); // 3*sqrt(3)/2 * r^2
            // For regular hexagon with side 2: area = (3*sqrt(3)/2)*4 = 6*sqrt(3) ~ 10.3923
            Console.WriteLine($"[Problem 1] Hexagon Kernel Area: {hexArea:F4} (Expected ~10.3923)");

            // Test 2: Star polygon
            Point2D[] star = new Point2D[]
            {
                new(0, 3), new(1, 1), new(3, 0), new(1, -1),
                new(0, -3), new(-1, -1), new(-3, 0), new(-1, 1)
            };
            double starKernelArea = GetPolygonKernelArea(star);
            Console.WriteLine($"[Problem 1] Star Polygon Kernel Area: {starKernelArea:F4} (Expected 6.0000)");
            System.Diagnostics.Debug.Assert(Math.Abs(starKernelArea - 6.0) < 1e-5);
        }
    }
}
```

---

### 5.2 Problem 2: 2D Linear Programming for Multi-Resource Allocation

#### Problem Specification
An edge compute server executes two workloads ($A$ and $B$) with resource requirements subject to three linear operational constraints:
1. **CPU Limit:** $2 x_A + 3 x_B \le 120$
2. **Memory Limit:** $4 x_A + 2 x_B \le 160$
3. **Thermal Budget:** $x_A + x_B \le 50$
Non-negativity: $x_A \ge 0, x_B \ge 0$.
Maximize total server revenue: $\mathcal{R} = 40 x_A + 30 x_B$.

#### Production-Level C# Implementation

```csharp
using System;
using AdvancedGeometry.LowDimension;

namespace AdvancedGeometry.Practice
{
    public static class ServerResourceAllocator
    {
        public static void SolveOptimization()
        {
            // Maximize 40 * xA + 30 * xB
            Span<HalfPlane2D> constraints = stackalloc HalfPlane2D[5]
            {
                HalfPlane2D.FromLinearInequality(2.0, 3.0, 120.0),  // CPU
                HalfPlane2D.FromLinearInequality(4.0, 2.0, 160.0),  // Memory
                HalfPlane2D.FromLinearInequality(1.0, 1.0, 50.0),   // Thermal
                HalfPlane2D.FromLinearInequality(-1.0, 0.0, 0.0),   // xA >= 0
                HalfPlane2D.FromLinearInequality(0.0, -1.0, 0.0)    // xB >= 0
            };

            Point2D revenueObjective = new(40.0, 30.0);
            LpStatus status = LowDimensionalLinearProgramming2D.Solve(
                constraints, revenueObjective, 1000.0, out Point2D opt, out double maxRevenue, randomSeed: 1);

            Console.WriteLine($"[Problem 2] Optimal Workload Allocation: xA = {opt.X:F2}, xB = {opt.Y:F2}");
            Console.WriteLine($"[Problem 2] Maximum Revenue: ${maxRevenue:F2}");

            // Verification:
            // Intersecting 4*xA + 2*xB = 160 and xA + xB = 50:
            // 4*(50 - xB) + 2*xB = 160 => 200 - 2*xB = 160 => xB = 20, xA = 30.
            // Check CPU: 2*(30) + 3*(20) = 60 + 60 = 120 <= 120 (Satisfied!)
            // Revenue: 40*(30) + 30*(20) = 1200 + 600 = 1800.
            System.Diagnostics.Debug.Assert(Math.Abs(opt.X - 30.0) < 1e-5);
            System.Diagnostics.Debug.Assert(Math.Abs(opt.Y - 20.0) < 1e-5);
            System.Diagnostics.Debug.Assert(Math.Abs(maxRevenue - 1800.0) < 1e-5);
        }
    }
}
```

---

### 5.3 Problem 3: Minimum Enclosing Disc for Wireless Cellular Base Station Coverage

#### Problem Specification
A telecommunications provider must deploy a single omnidirectional 5G base station to provide continuous network coverage to $N$ clustered industrial IoT sensors ($1 \le N \le 10^5$). Find the optimal coordinates $(x^*, y^*)$ for the tower and the minimum transmission radius $R^*$ that guarantees complete coverage while minimizing total RF power consumption.

#### Production-Level C# Implementation

```csharp
using System;
using AdvancedGeometry.LowDimension;

namespace AdvancedGeometry.Practice
{
    public static class CellularTowerPlacement
    {
        public static Circle2D ComputeOptimalTowerCoverage(Span<Point2D> sensorLocations)
        {
            return WelzlMinimumEnclosingCircle.ComputeSmallestEnclosingDisc(sensorLocations);
        }

        public static void RunTests()
        {
            // 4 Sensors forming an acute triangle plus origin
            Point2D[] sensors = new Point2D[]
            {
                new(10.0, 20.0),
                new(40.0, 80.0),
                new(90.0, 30.0),
                new(50.0, 45.0)
            };

            Circle2D coverage = ComputeOptimalTowerCoverage(sensors.AsSpan());
            Console.WriteLine($"[Problem 3] Tower Coordinates: {coverage.Center}");
            Console.WriteLine($"[Problem 3] Minimum Transmission Radius: {coverage.Radius:F4} meters");

            foreach (var s in sensors)
            {
                System.Diagnostics.Debug.Assert(coverage.Contains(s, 1e-5), $"Sensor {s} must be within tower radius.");
            }
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise & Industrial Systems Applications

```
                  ENTERPRISE APPLICATIONS OF LOW-DIMENSIONAL GEOMETRY
                  
     ┌────────────────────────────────────────────────────────────────────────┐
     │ 1. AUTONOMOUS ROBOTICS & SLAM                                          │
     │    - Field-of-View (FOV) polygon clipping against LiDAR point clouds    │
     │    - Dynamic convex corridor generation for quadrotor path planning    │
     │    - Sensor coverage placement using Welzl minimum enclosing disc      │
     └────────────────────────────────────────────────────────────────────────┘
     ┌────────────────────────────────────────────────────────────────────────┐
     │ 2. COMPUTATIONAL DESIGN & CNC PRECISION MACHINING                      │
     │    - Polygon kernel extraction to test single-setup milling clearance  │
     │    - Half-plane intersection for tolerance polyhedron feasibility      │
     │    - Guillotine cutting stock optimization via 2D LP                   │
     └────────────────────────────────────────────────────────────────────────┘
     ┌────────────────────────────────────────────────────────────────────────┐
     │ 3. COMPUTER VISION & GAME ENGINE VISIBILITY                            │
     │    - Star-shaped polygon detection for single-guard art gallery tasks  │
     │    - Shadow volume frustum culling against dynamic portal half-planes  │
     │    - Bounding sphere hierarchy leaf computation                        │
     └────────────────────────────────────────────────────────────────────────┘
```

1. **Autonomous Quadrotor Navigation (Convex Corridor Generation):**
   When high-speed quadrotors navigate through cluttered indoor environments, non-convex obstacle-free spaces must be partitioned into safe convex polyhedral flight corridors. By intersecting half-planes generated from obstacle bounding boxes, the flight navigation computer constructs safe convex polytopes where minimum-snap spline trajectories can be solved via convex quadratic programming without collision risk.
2. **CNC Toolpath Single-Setup Clearance:**
   In 5-axis CNC machining, a tool bit can mill an entire polygonal pocket in a single setup if and only if the cutter spindle can reach all pocket surfaces from a single fixed angular orientation. This requires the cross-section of the pocket to be a star-shaped polygon, and the spindle location must reside inside the polygon kernel $K(P)$. If $K(P) = \emptyset$, the CNC planner automatically schedules multiple setup re-orientations.
3. **Bounding Sphere Hierarchies in Game Engines:**
   Physics engines (e.g., PhysX, Havok) build hierarchical bounding volume trees. Computing the tightest bounding sphere for thousands of leaf triangular meshes requires an exact minimum enclosing disc solver. Welzl's algorithm delivers the mathematically minimal bounding sphere in under a millisecond, outperforming Ritter's heuristic ($5 \dots 15\%$ larger volume) and eliminating false-positive collision queries in physics broad-phase sweeps.

---

### 6.2 Systematic Trade-Off Matrix

| Paradigm / Algorithm | Dimensionality Sweet Spot | Time Complexity | Auxiliary Space | Numerical Stability | Feasibility & Emptiness Detection | Primary Industrial Use Case |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Halperin-Fortune Polar Deque** | Strictly $D = 2$ | $\mathcal{O}(N \log N)$ deterministic | $\mathcal{O}(N)$ flat contiguous buffers | High; requires robust line-line cross product epsilon | Native: deque size $< 3$ identifies empty or unbounded regions | Robotics 2D FOV clipping, polygon kernel extraction, Voronoi cell construction. |
| **Seidel's Randomized LP** | $D = 2, 3$ (Fixed Low Dimensions) | $\mathcal{O}(D! \cdot N) = \mathcal{O}(N)$ expected | $\mathcal{O}(N)$ flat buffer for permutation | High; uses 1D linear bounding projections | Native: interval $[t_{\min}, t_{\max}]$ collapse flags infeasibility | Microsecond real-time resource allocation, robotic constraint projection, game physics. |
| **Dantzig Simplex Method** | High Dimensions ($D \gg 10$) | $\mathcal{O}(2^D)$ worst-case; fast polynomial average | $\mathcal{O}(N \cdot D)$ tableau matrix | Prone to pivot degeneracy and numerical roundoff drift | Phase-I Simplex detects artificial variable non-zero basis | Enterprise supply chain optimization, large-scale financial portfolio balancing. |
| **Interior Point Methods (Karmarkar / Barrier)** | High Dimensions ($D > 10^3$) | $\mathcal{O}(N^{3.5} L)$ polynomial | $\mathcal{O}(N^2)$ Cholesky factorization memory | Excellent; continuous interior trajectory | Infeasible primal-dual interior ray detection | Power grid dispatch, massive quadratic/semidefinite convex optimization. |
| **Welzl Minimum Enclosing Disc** | $D = 2, 3$ (Discs & Spheres) | $\mathcal{O}(N)$ expected time | $\mathcal{O}(1)$ stack auxiliary memory | High; circumcircle determinant fallback to diameter | Implicit: all non-empty point clouds have a unique minimum disc | Sensor network coverage, minimum blast radius, collision bounding sphere generation. |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 seconds)

> *"In low-dimensional computational geometry, we exploit structural convexity to defeat combinatorial explosions. Half-plane intersection computes the convex feasible region of $N$ linear inequalities in $\mathcal{O}(N \log N)$ deterministic time using Halperin-Fortune's polar-sorted deque algorithm. By sorting directed half-planes by normal angle and sweeping them into a double-ended queue, adjacent lines define boundary vertices, while front and back pop operations prune vertices cut off by wrapping lines in amortized linear time. The kernel of a polygon—the set of all points seeing the entire boundary—is precisely the intersection of its edge-induced half-planes, computable in $\mathcal{O}(N \log N)$ to determine if a polygon is star-shaped.*
> 
> *When solving 2D linear programming or computing Welzl's minimum enclosing disc, we break the sorting barrier down to $\mathcal{O}(N)$ expected time via Seidel's randomized incremental construction and backward analysis. Because an optimal solution in 2D is defined by at most two or three constraints, the probability that the $i$-th randomized constraint violates the current optimum is at most $2/i$ or $3/i$. Multiplying this diminishing probability by the linear cost of projecting into lower dimensions yields a constant expected cost of $\mathcal{O}(1)$ per step, enabling real-time optimization over 100,000 constraints in milliseconds with zero heap allocations."*

---

### 7.2 Spaced Repetition Active Recall Flashcards

#### Card 1: Topological Regimes of Half-Plane Intersection
- **Question:** What are the three possible topological outcomes when intersecting an arbitrary set of $N$ half-planes in $\mathbb{R}^2$, and why is the feasible region always convex?
- **Answer:** The feasible region is either: (1) a Bounded Convex Polygon, (2) an Unbounded Polyhedral Cone/Strip, or (3) Empty ($\emptyset$). It is guaranteed to be convex because each half-plane is a convex set, and the intersection of any arbitrary collection of convex sets is mathematically invariant under intersection.

#### Card 2: Collinear Half-Plane Pruning
- **Question:** During the sorting phase of the Fortune-Halperin deque algorithm, if two half-planes have the exact same polar angle $\theta_1 = \theta_2$, which one must be retained and which one discarded?
- **Answer:** The half-plane located further to the **left** must be retained, and the outer half-plane to the right discarded. Because their direction vectors are parallel, the leftmost line defines a strictly tighter constraint ($H_{\text{left}} \subset H_{\text{right}}$), rendering the outer plane completely redundant.

#### Card 3: Deque Front Pop Requirement
- **Question:** In the Fortune-Halperin deque algorithm, why must we check and pop from the **front** of the deque as well as the back when inserting a new half-plane?
- **Answer:** Because half-planes are added in angular order over a range of up to $2\pi$ radians, a newly added half-plane can wrap around and invalidate intersection vertices created by the very first half-planes inserted at the front of the deque.

#### Card 4: Polygon Kernel Equivalence
- **Question:** How is the kernel of a simple counter-clockwise polygon $P$ computed, and what property holds if $K(P) \neq \emptyset$?
- **Answer:** $K(P) = \bigcap_{i=0}^{N-1} H(V_i \to V_{i+1})$, where each $H$ is the half-plane to the left of directed edge $V_i \to V_{i+1}$. If $K(P) \neq \emptyset$, the polygon is **star-shaped**, meaning at least one internal guard point can see every point in $P$ along an unobstructed straight line segment.

#### Card 5: Backward Analysis Probability in 2D LP
- **Question:** In Seidel's randomized incremental 2D LP, what is the probability that the $i$-th constraint violates the current optimal vertex $v_{i-1}$, and why?
- **Answer:** The probability is at most $\frac{2}{i}$. By backward analysis, the optimal vertex $v_i$ of the first $i$ constraints is determined by at most 2 active constraints. Since the $i$-th constraint is chosen uniformly at random, the probability that it belongs to this 2-constraint basis is at most $2/i$.

#### Card 6: 1D Reduction in Seidel's Algorithm
- **Question:** In Seidel's LP, when constraint $H_i$ is violated by $v_{i-1}$, what geometric deduction allows solving the update in $\mathcal{O}(i)$ time?
- **Answer:** The new optimum $v_i$ must lie on the 1D boundary line $a_i x + b_i y = c_i$. Projecting the previous $i-1$ constraints onto this line transforms the problem into finding the intersection of 1D intervals $[t_{\min}, t_{\max}]$, which takes $\mathcal{O}(i)$ time.

#### Card 7: Welzl's Basis Size
- **Question:** What is the maximum number of boundary points that determine the Minimum Enclosing Disc of any point set in $\mathbb{R}^2$, and what are the two geometric configurations?
- **Answer:** At most 3 points. The two configurations are: (1) **2 points**, forming the exact diameter of the circle; or (2) **3 points**, forming an acute or right-angled triangle whose circumcircle encloses all points.

#### Card 8: Welzl Stack Overflow Prevention
- **Question:** Why can naive recursive Welzl trigger stack overflow on large point sets ($N = 100,000$), and how is it resolved in production systems?
- **Answer:** Naive recursion has worst-case call depth $N$. In production systems, Welzl is unrolled into a 3-level iterative loop (Level 0 for all points, Level 1 for 1 boundary point, Level 2 for 2 boundary points), guaranteeing $\mathcal{O}(1)$ stack space and zero heap allocations.

#### Card 9: CPU Branch Predictor Behavior in Incremental Geometry
- **Question:** Why do randomized incremental algorithms like Seidel's LP and Welzl's algorithm exhibit extreme branch predictor efficiency on modern CPUs?
- **Answer:** The recalculation condition triggers with probability $\le 3/i$, which drops below $0.03\%$ for $i > 10,000$. The CPU hardware branch predictor accurately predicts the "no-violation" path with $> 99.9\%$ accuracy, virtually eliminating pipeline stalls.

#### Card 10: Comparison Lower Bounds
- **Question:** Why does half-plane intersection require $\Omega(N \log N)$ deterministic time, while 2D Linear Programming can be solved in $\mathcal{O}(N)$ expected time?
- **Answer:** Half-plane intersection must construct the entire sorted cyclic sequence of boundary vertices, which can be reduced from sorting $N$ numbers. 2D Linear Programming only seeks a **single extreme vertex** maximizing the objective vector $\vec{c}$, avoiding the need to sort all constraints.

---

### 7.3 Daily Verification Checklist

- [x] **Topological Invariants:** Verified understanding of bounded, unbounded, and empty convex feasible regions.
- [x] **Polar Sorting Mechanics:** Implemented angle calculation via `Math.Atan2` and collinear pruning favoring the innermost half-plane.
- [x] **Deque Sweeping Protocol:** Mastered back-pruning, front-pruning, and final wrap-around cyclic pruning in the Fortune-Halperin algorithm.
- [x] **Kernel of a Polygon:** Mastered the reduction of polygon visibility kernels to edge-induced half-plane intersections.
- [x] **Star-Shaped Detection:** Implemented automated polygon kernel area calculation and representative guard point extraction.
- [x] **Megiddo & Seidel LP Theory:** Understood deterministic prune-and-search and randomized incremental constraint addition.
- [x] **Backward Analysis Mastery:** Memorized the formal backward analysis proof establishing $\mathcal{O}(N)$ expected time for Seidel LP and Welzl's algorithm.
- [x] **Welzl Minimum Enclosing Disc:** Implemented both the LP-type recursive basis and the unrolled $\mathcal{O}(1)$-stack iterative engine.
- [x] **Hardware Sympathy:** Enforced 16-byte packed `Point2D` structs, zero heap allocations on query hot paths, and cache-friendly flat spans.
- [x] **Production-Level Harness:** Successfully executed and passed the self-validating test harness covering square clipping, empty feasibility, star polygons, 2D LP, and 100,000-point Welzl stress verification.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 461 (Week 66)` |
| **Title** | Week 66 — Day 461: Half-Plane Intersection, Kernel of a Polygon & Linear Programming in Low Dimensions |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 66 Spatial Partitioning Proximity |
| **Direct Prerequisite** | [day-460-delaunay-triangulation-bowyer-watson-circle](day-460-delaunay-triangulation-bowyer-watson-circle.md) |
| **Primary Concrete Artifacts** | `struct`, `HalfPlaneIntersectionEngine`, `WelzlMinimumEnclosingCircle`, `LowDimensionalLinearProgramming2D` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `struct`, `HalfPlaneIntersectionEngine`, `WelzlMinimumEnclosingCircle`, `LowDimensionalLinearProgramming2D`.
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
| **Baseline Comparison** | Benchmark custom `struct`, `HalfPlaneIntersectionEngine`, `WelzlMinimumEnclosingCircle`, `LowDimensionalLinearProgramming2D` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store points/BVH nodes in flat struct arrays (`Span<Point2D>`), use Surface Area Heuristic (SAH) for BVH splits, and keep integer predicates branchless with `Int128`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
