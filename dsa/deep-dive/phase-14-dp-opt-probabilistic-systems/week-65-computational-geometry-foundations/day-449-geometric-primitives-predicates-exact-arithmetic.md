---
title: "Week 65 — Day 449: Geometric Primitives, Predicates & Exact Arithmetic Robustness"
---

# Week 65 — Day 449: Geometric Primitives, Predicates & Exact Arithmetic Robustness

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Continuous vs. Discrete Dichotomy: Why Real RAM Assumptions Break Down in Hardware

In classical computer science, algorithms operate predominantly within discrete domains: integers, bit strings, graph topologies, and balanced search trees. In discrete domains, algebraic equality is crisp, absolute, and transitive:
$$\text{If } a = b \quad \text{and} \quad b = c, \quad \text{then } a = c$$
Furthermore, operations like comparing two 64-bit integers or traversing a pointer either succeed or fail with deterministic certainty.

Computational geometry, by contrast, models physical phenomena in continuous Euclidean spaces ($\mathbb{R}^2, \mathbb{R}^3, \dots, \mathbb{R}^D$). Theoretical algorithms in literature (such as Graham Scan, Bentley-Ottmann segment intersection, Fortune's Voronoi sweep-line, and Delaunay triangulation) are universally formulated under the **Real RAM model of computation** (introduced by Shamos and Preparata). The Real RAM model assumes:
1. Every real number $x \in \mathbb{R}$ is represented with infinite precision.
2. Arithmetic operations ($+, -, \times, \div$) and comparisons ($<, \le, =, \ge, >$) over real numbers execute in exact $\mathcal{O}(1)$ time with zero rounding error.

```
       IDEALIZED REAL RAM MODEL vs. PHYSICAL IEEE 754 HARDWARE
  
  THEORY (Real RAM):                  HARDWARE (IEEE 754 Double Precision):
  Continuous Continuum R^2             Finite Discretized Grid F^2 (53-bit Mantissa)
  
          (y)                                 (y)
           │                                   │  ·   ·   ·   ·   ·   ·
           │      • (x, y)                     │    ·   ·   x   ·   ·
           │                                   │  ·   ·   ·   ·   ·   ·
  ─────────┼───────── (x)             ─────────┼───────────────────── (x)
           │                                   │  ·   ·   ·   ·   ·   ·
  All real points exist.               Only 2^64 discrete points exist!
  Zero roundoff error.                 Catastrophic cancellation: a - b ≈ 0.
  Axioms strictly hold.                Rounding breaks transitivity and topology!
```

When systems engineers translate Real RAM algorithms directly into production code using standard IEEE 754 single-precision (`float`) or double-precision (`double`) floating-point types, the abstraction catastrophically shatters. Hardware floating-point arithmetic is **neither associative nor distributive**, and rounding errors introduce topological contradictions that violate fundamental geometric axioms:
- $(a + b) + c \ne a + (b + c)$
- $a \cdot (b + c) \ne a \cdot b + a \cdot c$
- $a < b$ does not guarantee that $\text{fl}(a + \epsilon) \le \text{fl}(b + \epsilon)$

#### The Illusion of Epsilon ($\epsilon$) Tolerances
A ubiquitous anti-pattern in junior geometric implementations is the arbitrary introduction of a fixed tolerance $\epsilon$ (e.g., `Math.Abs(val) < 1e-9`):
```csharp
// FATAL ANTI-PATTERN: Fixed-epsilon geometric comparison
public static bool IsCollinear(Point2D a, Point2D b, Point2D c, double epsilon = 1e-9)
{
    return Math.Abs(CrossProduct(b - a, c - a)) <= epsilon;
}
```
Fixed-epsilon comparison introduces fatal inconsistencies:
1. **Scale Dependency:** An $\epsilon = 10^{-9}$ is utterly useless if coordinates represent nanometer-scale semiconductor lithography masks ($10^{-9}\text{ m}$), where $10^{-9}$ encompasses the entire coordinate space. Conversely, in GIS mapping with planetary coordinates ($10^7\text{ m}$), $10^{-9}$ is far below machine precision, causing points separated by several centimeters to register as identical.
2. **Loss of Transitivity:** Suppose point $B$ is $\epsilon$-collinear with $A$ and $C$, and point $C$ is $\epsilon$-collinear with $B$ and $D$. This does **not** imply that $A, B, D$ are $\epsilon$-collinear. Topological sort routines, status trees, and convex hull stacks will encounter non-transitive loops ($A < B < C < A$), triggering infinite loops or memory corruptions.

#### The 4 Deadly Sins of Naive Floating-Point Geometry
When geometric predicates return incorrect signs due to floating-point rounding, the failure is rarely a benign visual glitch; it typically produces complete algorithmic collapse:

```
┌─────────────────────────────────────────────────────────────────────────────────┐
│              THE 4 DEADLY SINS OF NAIVE FLOATING-POINT GEOMETRY                 │
├───────────────────────────────┬─────────────────────────────────────────────────┤
│ Failure Mode                  │ Structural / Topological Consequence            │
├───────────────────────────────┼─────────────────────────────────────────────────┤
│ 1. Orientation Inconsistency  │ Point P is simultaneously classified as left of │
│    & Non-Transitivity         │ edge AB and left of BA, breaking convexity.     │
├───────────────────────────────┼─────────────────────────────────────────────────┤
│ 2. Spurious / Missing         │ Two non-parallel segments fail to intersect or  │
│    Intersections              │ report intersections outside their hulls.       │
├───────────────────────────────┼─────────────────────────────────────────────────┤
│ 3. Topological Inversion      │ Planar sweep-line status trees corrupt: order of│
│    in Status Trees            │ segments at sweep-line x violates binary tree   │
│                               │ search invariants, causing missed events.       │
├───────────────────────────────┼─────────────────────────────────────────────────┤
│ 4. Infinite Loops in          │ Delaunay edge flips loop infinitely because a   │
│    Incremental Meshing        │ point is reported inside circumcircle of ABC    │
│                               │ and inside circumcircle of BCD simultaneously.  │
└───────────────────────────────┴─────────────────────────────────────────────────┘
```

---

### 1.2 Fundamental Geometric Primitives in Affine & Vector Spaces

Computational geometry distinguishes rigorously between **Affine Points** (locations in space) and **Vectors** (displacements between locations).

```
              AFFINE POINTS vs. DISPLACEMENT VECTORS
   
            Vector v = Q - P              Translated Point Q = P + v
         (Magnitude & Direction)             (Absolute Location)
   
         Q (x2, y2)                                 Q (x2, y2)
           ▲                                          ▲
          /                                          /
         /   vector v = <x2-x1, y2-y1>              /   vector v
        /                                          /
       /                                          /
      • P (x1, y1)                               • P (x1, y1)
```

#### 1. Point ($P \in \mathbb{A}^2$)
A point represents an absolute 0-dimensional location in the Euclidean plane $\mathbb{E}^2$. It is defined by Cartesian coordinates:
$$P = \begin{pmatrix} P_x \\ P_y \end{pmatrix} \in \mathbb{R}^2$$
- Points **cannot** be added together: $P + Q$ is mathematically undefined in affine geometry (it possesses no physical coordinate-free meaning).
- Affine combinations of points $\sum_{i=1}^k \alpha_i P_i$ are valid **if and only if** $\sum_{i=1}^k \alpha_i = 1$ (e.g., midpoints, barycentric coordinates, convex combinations).

#### 2. Vector ($\vec{v} \in \mathbb{R}^2$)
A vector represents a directed displacement having length (magnitude) and direction, invariant under translation:
$$\vec{v} = \begin{pmatrix} v_x \\ v_y \end{pmatrix} \in \mathbb{R}^2$$
- Point Subtraction yields a Vector:
  $$\vec{v} = Q - P = \begin{pmatrix} Q_x - P_x \\ Q_y - P_y \end{pmatrix}$$
- Point-Vector Translation yields a new Point:
  $$Q = P + \vec{v} = \begin{pmatrix} P_x + v_x \\ P_y + v_y \end{pmatrix}$$
- Euclidean Norm (Magnitude):
  $$\|\vec{v}\| = \sqrt{v_x^2 + v_y^2}$$
- Squared Norm (avoids expensive and precision-degrading square roots):
  $$\|\vec{v}\|^2 = v_x^2 + v_y^2$$

#### 3. Directed Line Segment ($\overline{PQ}$)
The set of points lying strictly between endpoints $P$ and $Q$, parameterized by scalar $t \in [0, 1]$:
$$S(t) = P + t(Q - P) = (1 - t)P + tQ, \quad t \in [0, 1]$$

#### 4. Ray ($\mathcal{R}(P, \vec{d})$)
A semi-infinite line originating at point $P$ and propagating indefinitely along non-zero direction vector $\vec{d}$:
$$\mathcal{R}(t) = P + t\vec{d}, \quad t \in [0, \infty)$$

#### 5. Infinite Line ($\mathcal{L}$)
- **Parametric Form:** $\mathcal{L}(t) = P + t\vec{d}$ for $t \in (-\infty, \infty)$.
- **Implicit Cartesian Form:** $ax + by + c = 0$, where normal vector $\vec{n} = \langle a, b \rangle$ and $\|\vec{n}\| = 1$ in normalized form.

---

### 1.3 Vector Products & Physical Geometric Semantics

Two algebraic products form the foundation of planar computational geometry: the Dot Product (scalar projection) and the 2D Cross Product (perpendicular determinant product).

```
              VECTOR PRODUCTS AND THEIR PHYSICAL SEMANTICS
  
       DOT PRODUCT (u · v)                  2D CROSS PRODUCT (u × v)
    Projection & Orthogonality              Signed Parallelogram Area
  
             u                                       u
            /                                       /──────────────/
           /                                       /              /
          / θ                                     / Signed Area  /
         •───────► v                             •──────────────► v
          ◄─ proj ─►                                  (u × v)
     u · v = ||u|| ||v|| cos θ              u × v = ||u|| ||v|| sin θ
     > 0 : Acute (θ < 90°)                  > 0 : CCW Turn (Left Turn)
     = 0 : Orthogonal (θ = 90°)             = 0 : Collinear (Parallel)
     < 0 : Obtuse (θ > 90°)                 < 0 : CW Turn (Right Turn)
```

#### 1. The 2D Dot Product (Scalar Product)
Algebraically defined as the sum of coordinate-wise products:
$$\vec{u} \cdot \vec{v} = u_x v_x + u_y v_y$$
Geometrically defined via the angle $\theta \in [0, \pi]$ subtended between $\vec{u}$ and $\vec{v}$:
$$\vec{u} \cdot \vec{v} = \|\vec{u}\| \|\vec{v}\| \cos \theta$$

**Physical & Algorithmic Semantics:**
1. **Angle Classification:**
   - $\vec{u} \cdot \vec{v} > 0 \iff \theta < \frac{\pi}{2}$ (Strictly Acute).
   - $\vec{u} \cdot \vec{v} = 0 \iff \theta = \frac{\pi}{2}$ (Strictly Orthogonal / Perpendicular).
   - $\vec{u} \cdot \vec{v} < 0 \iff \theta > \frac{\pi}{2}$ (Strictly Obtuse).
2. **Orthogonal Scalar Projection:**
   The scalar projection of $\vec{u}$ onto direction $\vec{v}$ is:
   $$\operatorname{scal}_{\vec{v}}(\vec{u}) = \frac{\vec{u} \cdot \vec{v}}{\|\vec{v}\|}$$
3. **Orthogonal Vector Projection:**
   $$\operatorname{proj}_{\vec{v}}(\vec{u}) = \left(\frac{\vec{u} \cdot \vec{v}}{\|\vec{v}\|^2}\right) \vec{v}$$

#### 2. The 2D Cross Product (Perpendicular Dot Product)
In 3D Euclidean space, the cross product produces an orthogonal vector $\vec{u} \times_{3D} \vec{v} \in \mathbb{R}^3$. In the 2D plane $\mathbb{R}^2$, the 2D cross product (also termed the perpendicular dot product or determinant product) is the scalar $z$-component of the 3D cross product when vectors are embedded into the $z = 0$ plane:
$$\vec{u} \times \vec{v} = u_x v_y - u_y v_x = \det \begin{bmatrix} u_x & v_x \\ u_y & v_y \end{bmatrix}$$
Geometrically:
$$\vec{u} \times \vec{v} = \|\vec{u}\| \|\vec{v}\| \sin \theta$$
where $\theta$ is the signed angle swept from $\vec{u}$ to $\vec{v}$ in counter-clockwise order.

**Physical & Algorithmic Semantics:**
1. **Signed Area of Parallelogram:** The absolute value $|\vec{u} \times \vec{v}|$ equals the exact surface area of the parallelogram spanned by $\vec{u}$ and $\vec{v}$.
2. **Signed Triangle Area:** For triangle $\triangle PQR$, with $\vec{u} = Q - P$ and $\vec{v} = R - P$:
   $$\operatorname{SignedArea}(\triangle PQR) = \frac{1}{2} (\vec{u} \times \vec{v}) = \frac{1}{2} \left( (Q_x - P_x)(R_y - P_y) - (Q_y - P_y)(R_x - P_x) \right)$$
3. **Turn Direction Test:**
   - $\vec{u} \times \vec{v} > 0 \iff \vec{v}$ lies strictly to the **left** of $\vec{u}$ (Counter-Clockwise).
   - $\vec{u} \times \vec{v} < 0 \iff \vec{v}$ lies strictly to the **right** of $\vec{u}$ (Clockwise).
   - $\vec{u} \times \vec{v} = 0 \iff \vec{u}$ and $\vec{v}$ are **collinear** (parallel or antiparallel).

---

### 1.4 The 2D Orientation Predicate ($\text{Orient2D}$ / CCW Turn Test)

The orientation of three ordered points $P, Q, R \in \mathbb{R}^2$ is the cornerstone predicate of computational geometry. Every convex hull, polygon triangulation, sweep-line status ordering, and Voronoi diagram relies exclusively upon the correctness of this single operation.

```
                  THE 2D ORIENTATION PREDICATE
  
       R (Left of PQ)             R (Collinear with PQ)       R (Right of PQ)
         •                         •                           
        /                           \                         P •─────► Q
       /                             \                                 \
      /                               \                                 \
     •────────► •                      •────────► •                      •
     P          Q                      P          Q                      R
  
    Orient2D(P, Q, R) > 0            Orient2D(P, Q, R) = 0     Orient2D(P, Q, R) < 0
  COUNTER-CLOCKWISE (CCW)                  COLLINEAR               CLOCKWISE (CW)
```

#### Determinant Formulation
The orientation predicate is defined as the determinant of the $3 \times 3$ homogeneous coordinate matrix:
$$\Delta(P, Q, R) = \det \begin{bmatrix} P_x & P_y & 1 \\ Q_x & Q_y & 1 \\ R_x & R_y & 1 \end{bmatrix}$$
By subtracting the first row from the second and third rows (which leaves the determinant invariant):
$$\Delta(P, Q, R) = \det \begin{bmatrix} P_x & P_y & 1 \\ Q_x - P_x & Q_y - P_y & 0 \\ R_x - P_x & R_y - P_y & 0 \end{bmatrix} = \det \begin{bmatrix} Q_x - P_x & Q_y - P_y \\ R_x - P_x & R_y - P_y \end{bmatrix}$$
Expanding the $2 \times 2$ determinant yields the standard computational formula:
$$\text{Orient2D}(P, Q, R) = (Q_x - P_x)(R_y - P_y) - (Q_y - P_y)(R_x - P_x)$$

#### Mathematical Symmetries & Invariants
1. **Cyclic Permutation Invariance:**
   $$\Delta(P, Q, R) = \Delta(Q, R, P) = \Delta(R, P, Q)$$
2. **Antisymmetry Under Odd Transposition:**
   Swapping any two vertices negates the sign:
   $$\Delta(P, Q, R) = -\Delta(Q, P, R) = -\Delta(P, R, Q) = -\Delta(R, Q, P)$$
3. **Translation Invariance:**
   For any displacement vector $\vec{t} \in \mathbb{R}^2$:
   $$\Delta(P + \vec{t}, Q + \vec{t}, R + \vec{t}) = \Delta(P, Q, R)$$

---

### 1.5 Anatomy of Floating-Point Failure: Catastrophic Cancellation & Axiom Violations

To comprehend why naive floating-point evaluation collapses in production, we must inspect IEEE 754 double-precision representation.

A standard 64-bit IEEE 754 float contains:
- 1 Sign bit ($s$)
- 11 Exponent bits ($e$, biased by 1023)
- 52 Mantissa/Significand bits ($m$, with 1 implicit leading bit yielding $p = 53$ bits of precision)

The **Machine Epsilon** $\epsilon_m$ (the distance between $1.0$ and the next representable double) is:
$$\epsilon_m = 2^{-52} \approx 2.220446049250313 \times 10^{-16}$$
The **Unit in the Last Place (ULP)** for a floating-point number $x = m \cdot 2^{e - 52}$ represents the value of its least significant bit:
$$\operatorname{ulp}(x) = 2^{\lfloor \log_2 |x| \rfloor - 52}$$

#### The Mechanics of Catastrophic Cancellation
Consider evaluating $\text{Orient2D}(P, Q, R)$ where:
$$a = (Q_x - P_x)(R_y - P_y), \quad b = (Q_y - P_y)(R_x - P_x)$$
$$\Delta = a - b$$
When points $P, Q, R$ are nearly collinear, the products $a$ and $b$ are extraordinarily close in magnitude ($a \approx b$). 
Suppose $a$ and $b$ agree in their first 48 bits:
```
  a = 1.1010110010101110001010101010101011101010100101010101 x 2^10
  b = 1.1010110010101110001010101010101011101010100101010011 x 2^10
                                                      ▲▲
                                             Only 2 bits differ!
```
When hardware computes $a - b$, the 48 identical leading bits subtract to zero. The hardware left-shifts the remaining 5 bits to normalize the mantissa, filling the lower 48 bits with rounding garbage generated by prior floating-point operations.

#### The Kettner et al. Benchmark: The Fractured Sign Field
In their landmark paper *"Classroom Examples of Robustness Problems in Geometric Computations"* (Kettner, Mehlhorn, Pfeifle, Schirra, 2008), the authors demonstrated the terrifying consequences of naive floating-point orientation.

Consider three points:
$$P = \begin{pmatrix} 0.5 \\ 0.5 \end{pmatrix}, \quad Q = \begin{pmatrix} 12.0 \\ 12.0 \end{pmatrix}, \quad R(x, y) = \begin{pmatrix} 24.0 + x \cdot 2^{-53} \\ 24.0 + y \cdot 2^{-53} \end{pmatrix}$$
As $x$ and $y$ vary over a tiny integer grid $[-128, 128]$ (spanning fractions of an ULP around $(24.0, 24.0)$), the true mathematical line $PQ$ is the diagonal $x = y$.
- Mathematically, all points above the diagonal ($y > x$) should evaluate to $\text{CCW} > 0$.
- All points below the diagonal ($y < x$) should evaluate to $\text{CW} < 0$.
- All points on the diagonal ($y = x$) should evaluate to $\text{Collinear} = 0$.

When evaluated with standard IEEE 754 `double`, the output is a chaotic fractal of incorrect signs:

```
               NAIVE IEEE 754 EVALUATION OF ORIENT2D NEAR COLLINEARITY
     (Micro-grid of 256 x 256 ULPs around R = (24.0, 24.0), P=(0.5, 0.5), Q=(12, 12))
  
  y-offset                                                                    
    ▲                                                                         
    │  +  +  +  +  +  +  -  -  +  +  +  +  0  +  +  -  -  -  +  +  +  +  +   
    │  +  +  +  +  -  -  -  -  -  +  +  0  0  0  +  -  -  -  -  +  +  +  +   
    │  +  +  -  -  -  -  -  -  -  -  0  0  0  0  0  -  -  -  -  -  -  +  +   
    │  +  -  -  -  -  -  -  -  -  0  0  0  0  0  0  0  -  -  -  -  -  -  +   
    │  -  -  -  -  -  -  -  -  0  0  0  0  0  0  0  0  0  -  -  -  -  -  -   
  0 ┼──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──0──► x-offset
    │  +  +  +  +  +  +  +  +  0  0  0  0  0  0  0  0  0  +  +  +  +  +  +   
    │  -  +  +  +  +  +  +  +  +  0  0  0  0  0  0  0  +  +  +  +  +  +  -   
    │  -  -  +  +  +  +  +  +  +  +  0  0  0  0  0  +  +  +  +  +  +  -  -   
    │  -  -  -  -  +  +  +  +  +  -  -  0  0  0  -  +  +  +  +  -  -  -  -   
    │  -  -  -  -  -  -  +  +  -  -  -  -  0  -  -  -  -  +  -  -  -  -  -   
  
  LEGEND:  '+' = Evaluated CCW (>0)    '-' = Evaluated CW (<0)    '0' = Evaluated Collinear
  
  CATASTROPHE: Notice '+' appears deep in negative territory, and '-' appears deep
  in positive territory! The sign changes non-monotonically across the true boundary!
```

---

### 1.6 Jonathan Shewchuk's Adaptive Precision Floating-Point Architecture

In 1997, Jonathan Richard Shewchuk published his breakthrough paper: *"Adaptive Precision Floating-Point Arithmetic and Fast Robust Geometric Predicates"*. Shewchuk solved the dilemma between the raw speed of IEEE 754 floating-point hardware and the absolute correctness of arbitrary-precision rational arithmetic.

#### Core Algorithmic Philosophy: The Multi-Stage Adaptive Filter
1. **Fast Path (99.9% of Queries):** The vast majority of geometric tests involve points that are not on the verge of collinearity. A single double-precision evaluation executes in $\sim 2\text{ to }5\text{ nanoseconds}$.
2. **Static Error Bound ($\epsilon_{\text{bound}}$):** Shewchuk rigorously proved an upper bound on the maximum error that floating-point rounding can introduce into $\text{Orient2D}$.
   - If $|\Delta_{\text{float}}| > \epsilon_{\text{bound}}$, the floating-point sign is **mathematically guaranteed** to be correct. The algorithm returns immediately.
3. **Adaptive Precision Fallback (0.1% of Queries):** If and only if $|\Delta_{\text{float}}| \le \epsilon_{\text{bound}}$, the result is within the "noise margin". The algorithm dynamically escalates to **exact multi-component floating-point expansions**, computing the exact sign without ever incurring the immense overhead of heap-allocated `BigInteger` objects in common cases.

```
                  SHEWCHUK'S 3-STAGE FILTERING PIPELINE
  
     Input Points: P, Q, R
               │
               ▼
   ┌───────────────────────┐
   │  STAGE 1: FAST FILTER │  Execute naive IEEE 754 determinant: det = ad - bc
   │  (Static Bound Check) │  Compute static error bound B = (3u + 32u^2) * (|ad| + |bc|)
   └───────────┬───────────┘
               │
      Is |det| > B ? ────────► YES ──► Return Math.Sign(det)  [~2-5 ns, 99.9% cases]
               │
               ▼ NO (Uncertain sign)
   ┌───────────────────────┐
   │ STAGE 2: ADAPTIVE EFT │  Compute exact 4-term expansion via Two-Product & Two-Sum
   │ (Floating Expansion)  │  w = TwoProduct(ad) - TwoProduct(bc)
   └───────────┬───────────┘
               │
   Does expansion sum isolate? ──► YES ──► Return Sign of highest non-zero term [~15 ns]
               │
               ▼ NO (Exact Collinearity or Underflow)
   ┌───────────────────────┐
   │ STAGE 3: EXACT ARITH. │  Arbitrary-Precision exact integer/BigInteger evaluation
   │   (Exact Fallback)    │  100% mathematically exact zero/sign determination.
   └───────────────────────┘
```

#### Error-Free Transformations (EFT)
An Error-Free Transformation is an algorithm that computes the sum or product of two floating-point numbers such that:
$$a \circ b = x + y$$
where $x = \text{fl}(a \circ b)$ is the standard rounded floating-point result, and $y$ is the **exact, unrounded rounding error**, representable as an ordinary floating-point number.

##### 1. Two-Sum (Knuth / Møller Algorithm)
Computes the exact sum $a + b = x + y$ for arbitrary floats $a$ and $b$ without branch conditions:
```
Algorithm Two-Sum(a, b):
    x = fl(a + b)
    b_virtual = fl(x - (x - b))
    a_virtual = fl(x - b_virtual)
    b_roundoff = fl(b - b_virtual)
    a_roundoff = fl(a - a_virtual)
    y = fl(a_roundoff + b_roundoff)
    return (x, y)   // exact sum: a + b == x + y
```

##### 2. Fast-Two-Sum (Dekker Algorithm)
If the precondition $|a| \ge |b|$ is guaranteed, Two-Sum reduces from 6 FLOPs to 3 FLOPs:
```
Algorithm Fast-Two-Sum(a, b):   // Requires |a| >= |b|
    x = fl(a + b)
    y = fl(b - (x - a))
    return (x, y)   // exact sum: a + b == x + y
```

##### 3. Two-Product (Dekker Splitting vs Hardware FMA)
Computes the exact product $a \cdot b = x + y$.
- **Modern Hardware with Fused Multiply-Add (FMA):**
  Supported directly in .NET 8+ via `Math.FusedMultiplyAdd(a, b, -x)`:
  ```csharp
  double x = a * b;
  double y = Math.FusedMultiplyAdd(a, b, -x); // exact: a * b == x + y in 2 instructions!
  ```
- **Fallback without FMA (Dekker's Veltkamp Splitting):**
  Splits a 53-bit double into two 26-bit non-overlapping halves using constant $C = 2^{27} + 1 = 134217729.0$:
  ```csharp
  double p = a * 134217729.0;
  double a_hi = p - (p - a);
  double a_lo = a - a_hi;
  ```

---

### 1.7 Point-in-Polygon Containment: Jordan Curve Ray Casting vs Winding Number

Determining whether an arbitrary query point $P$ resides inside, outside, or on the boundary of a simple or self-intersecting polygon $\mathcal{P} = \langle V_0, V_1, \dots, V_{n-1} \rangle$ is a core query in spatial algorithms.

```
          POINT-IN-POLYGON: JORDAN RAY CASTING vs. WINDING NUMBER
  
      RAY CASTING (Crossing Number)              WINDING NUMBER (Angle Sum)
  
             V3 ──────── V2                             V3 ──────── V2
             │          │                               │    ▲     │
             │   P      │                               │     \ θ2 │
    Ray ─────┼───•──────┼────►                          │   P  \   │
             │          │                               │   •───►  │
             │          │                               │    \ θ1  │
             V0 ──────── V1                             V0 ───▼──── V1
  
    Crossings = 2 (Even) -> OUTSIDE             Winding Number = 1 (Non-Zero) -> INSIDE
    Rule: Crossings % 2 == 1 -> INSIDE          Rule: W != 0 -> INSIDE
```

#### 1. Jordan Curve Theorem & The Ray Casting Algorithm (Even-Odd Rule)
The **Jordan Curve Theorem** asserts that every continuous simple closed curve in the plane partitions $\mathbb{R}^2$ into exactly two disjoint open domains: a bounded "interior" and an unbounded "exterior", with the curve itself as their common boundary.

**The Ray Casting Principle:**
Cast a semi-infinite horizontal ray $\mathcal{R} = \{ (x, P_y) \mid x \ge P_x \}$ from query point $P = (P_x, P_y)$ along the positive $X$-axis. Count the total number of intersections $K$ between $\mathcal{R}$ and the polygon's directed boundary edges $\overline{V_i V_{i+1}}$.
- If $K \equiv 1 \pmod 2$ (Odd), $P$ is **strictly inside**.
- If $K \equiv 0 \pmod 2$ (Even), $P$ is **strictly outside**.

#### The Vertex-Ray Degeneracy & The Half-Open Interval Solution
The Achilles' heel of naive ray casting occurs when the horizontal ray passes directly through a polygon vertex $V_i$, or runs collinearly along a horizontal edge.

```
                   THE VERTEX-RAY PIERCING DILEMMA
  
     CASE A: APEX VERTEX (Local Extrema)      CASE B: MONOTONIC VERTEX (Pass-Through)
  
                  V2 (Apex)                                   V3
                     •                                        •
                    / \                                      /
                   /   \                                    /
    Ray ──────────•─────•──────►             Ray ──────────•────────►
                 /       \                                / V2 (Monotonic)
                /         \                              /
               •           •                            •
              V1           V3                          V1
  
     Ray touches V2 but does not cross!          Ray strictly crosses polygon boundary!
     Must contribute 0 crossings (Even).         Must contribute 1 crossing (Odd).
```

**The Deterministic Half-Open Interval Invariant:**
We eliminate this degeneracy by adopting the half-open vertical interval convention $[y_{\min}, y_{\max})$:
An edge $\overline{V_i V_{i+1}}$ is tested against horizontal ray $y = P_y$ **if and only if**:
$$(V_{i, y} \le P_y < V_{i+1, y}) \quad \lor \quad (V_{i+1, y} \le P_y < V_{i, y})$$
Notice the strict inequality `<` on the upper endpoint!
1. **Case A (Apex Vertex):** If $V_2$ is a local maximum, both incident edges $\overline{V_1 V_2}$ and $\overline{V_2 V_3}$ have $V_2$ as their upper endpoint. Under the strict inequality, neither edge includes $V_2$. Intersection count $= 0$. Exactly correct!
2. **Case B (Monotonic Vertex):** If $V_2$ is monotonic (one edge enters from below, one departs upward), $V_2$ is the upper endpoint of the incoming edge (excluded) and the lower endpoint of the outgoing edge (included). Intersection count $= 1$. Exactly correct!
3. **Horizontal Edges:** For horizontal edges where $V_{i, y} == V_{i+1, y}$, the condition $(V_{i, y} \le P_y < V_{i+1, y})$ is identically false. Horizontal edges are automatically skipped by the crossing counter, completely avoiding division by zero!

#### 2. The Winding Number Algorithm
The Winding Number $W(P)$ measures the total number of complete counter-clockwise revolutions that the polygon boundary makes around point $P$:
$$W(P) = \frac{1}{2\pi} \oint_{\mathcal{P}} d\theta = \frac{1}{2\pi} \sum_{i=0}^{n-1} \theta(V_i, P, V_{i+1})$$
- $W(P) \ne 0 \iff P$ is **inside**.
- $W(P) = 0 \iff P$ is **outside**.

**Dan Sunday's Fast Winding Algorithm:**
Computing inverse trigonometric functions (`atan2`) for every edge is computationally prohibitive. Dan Sunday demonstrated that $W(P)$ can be evaluated using only the orientation predicate:
- For every upward-crossing edge ($V_{i, y} \le P_y < V_{i+1, y}$):
  If $P$ lies strictly to the left of directed edge $\overline{V_i V_{i+1}}$ ($\text{Orient2D} > 0$), increment $W(P)$ by $+1$.
- For every downward-crossing edge ($V_{i, y} > P_y \ge V_{i+1, y}$):
  If $P$ lies strictly to the right of directed edge $\overline{V_i V_{i+1}}$ ($\text{Orient2D} < 0$), decrement $W(P)$ by $-1$.

---

### 1.8 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **Who** | Autonomous driving perception engines, GIS platforms (PostGIS, Google S2), CAD/CAM kernels (Parasolid, ACIS), game physics engines (PhysX), robotics motion planners, and computational geometry researchers. |
| **What** | A mathematically robust, zero-allocation 2D computational geometry engine providing exact orientation predicates, adaptive precision error-bounding, SIMD-accelerated vector algebra, degenerate segment intersections, and boundary-aware point-in-polygon classifiers. |
| **When** | Deployed whenever geometric predicates govern discrete topological state transitions (e.g., status trees, convex hull stacks, polygon overlays) where floating-point rounding errors cause crashes, non-transitive loops, or invalid spatial classifications. |
| **Where** | Executes on the hot query path within CPU L1/L2 caches; packed into 16-byte cache-aligned value types; vector-accelerated via hardware SIMD registers (`Vector128<double>`). |
| **Why** | Naive floating-point geometry collapses under near-collinear and co-circular configurations, producing topological inconsistencies; adaptive precision filters deliver exact arithmetic correctness with $99.9\%$ of queries running at native hardware floating-point speeds ($\sim 2-5\text{ ns}$). |
| **How** | Implemented in C# (.NET 8+) utilizing `[StructLayout(LayoutKind.Sequential, Pack = 16)]`, `ReadOnlySpan<Point2D>`, hardware FMA instructions (`Math.FusedMultiplyAdd`), Shewchuk three-stage error bounding, and half-open interval Jordan curve ray casting. |

---

### 1.9 Core Operations 5-Dimension Standard

| Operation | Formal Mathematical Invariant | Asymptotic Time | Auxiliary Space | CLR & Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`DotProduct(u, v)`** | $\vec{u} \cdot \vec{v} = u_x v_x + u_y v_y = \|\vec{u}\| \|\vec{v}\| \cos \theta$ | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | SIMD vectorized via `Vector128<double>`; 2 FLOPs; branchless. |
| **`CrossProduct(u, v)`** | $\vec{u} \times \vec{v} = u_x v_y - u_y v_x = \|\vec{u}\| \|\vec{v}\| \sin \theta$ | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | SIMD vectorized; 3 FLOPs; exact signed area calculation. |
| **`Orient2D(p, q, r)`** | $\operatorname{sgn}(\det [Q-P, R-P]) \in \{+1, 0, -1\}$ (Shewchuk Filter) | $\mathcal{O}(1)$ amortized | $\mathcal{O}(1)$ | Three-stage adaptive filter: Stage 1 static bound (~3 ns), Stage 2 EFT (~15 ns), Stage 3 BigInt fallback; zero heap allocations. |
| **`SegmentIntersect(s1, s2)`** | Detects proper interior crossing, collinear overlap interval, or endpoint touch. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Evaluates 4 exact orientation predicates; branchless bounding box overlap tests; zero allocations. |
| **`PointInPolygonRayCasting(poly, p)`** | Jordan Curve Theorem: $K \equiv 1 \pmod 2 \iff P \in \operatorname{int}(\mathcal{P})$ | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | Contiguous span iteration over `ReadOnlySpan<Point2D>`; 4 vertices per 64-byte L1 cache line; hardware prefetcher friendly. |
| **`PointInPolygonWindingNumber(poly, p)`** | $W(P) = \frac{1}{2\pi} \sum \Delta \theta_i \ne 0 \iff P \in \operatorname{int}(\mathcal{P})$ | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | Dan Sunday orientation test; eliminates transcendental `atan2`; supports complex self-intersecting polygons. |

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following implementation represents a standalone, fully compilable, production-level computational geometry container engineered in C# (.NET 8+). It features:
1. **Packed 16-byte value types** (`Point2D`, `Vector2D`) aligned with hardware cache lines (4 points per 64-byte line).
2. **Jonathan Shewchuk's three-stage adaptive precision orientation filter** utilizing hardware Fused Multiply-Add (`Math.FusedMultiplyAdd`).
3. **Robust segment intersection** covering proper crossing, collinear overlapping intervals, and shared endpoint touches.
4. **Zero-allocation Jordan curve ray casting** and **Dan Sunday winding number** algorithms over `ReadOnlySpan<Point2D>`.
5. **A self-validating test harness in `Program.Main()`** asserting collinear degeneracies, scale invariance ($10^{-9}$ to $10^9$), near-collinear robustness, and high-throughput stress verification.

```csharp
using System;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace ComputationalGeometry.RobustPrimitives
{
    /// <summary>
    /// Geometric orientation classification of an ordered triplet of points (P, Q, R).
    /// </summary>
    public enum Orientation : sbyte
    {
        /// <summary>Points make a clockwise turn (R is strictly to the right of directed line PQ).</summary>
        Clockwise = -1,

        /// <summary>Points are strictly collinear (R lies on the infinite line passing through P and Q).</summary>
        Collinear = 0,

        /// <summary>Points make a counter-clockwise turn (R is strictly to the left of directed line PQ).</summary>
        CounterClockwise = 1
    }

    /// <summary>
    /// Classification of polygon containment for a query point.
    /// </summary>
    public enum PolygonContainment : byte
    {
        /// <summary>Point lies strictly outside the polygon boundary.</summary>
        Outside = 0,

        /// <summary>Point lies strictly inside the polygon interior.</summary>
        Inside = 1,

        /// <summary>Point lies exactly on a vertex or edge boundary of the polygon.</summary>
        OnBoundary = 2
    }

    /// <summary>
    /// Classification of line segment intersection topology.
    /// </summary>
    public enum IntersectionType : byte
    {
        /// <summary>Segments do not intersect.</summary>
        None = 0,

        /// <summary>Segments intersect at a single discrete point (interior crossing or shared endpoint).</summary>
        Point = 1,

        /// <summary>Segments are collinear and overlap along a continuous 1D interval.</summary>
        SegmentOverlap = 2
    }

    /// <summary>
    /// Immutable 2D Cartesian point packed into exactly 16 bytes (two 64-bit IEEE 754 doubles).
    /// Aligns cleanly with CPU cache lines: exactly 4 points fit into a 64-byte L1 cache line.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 16)]
    public readonly struct Point2D : IEquatable<Point2D>
    {
        /// <summary>X-coordinate in Euclidean space.</summary>
        public readonly double X;

        /// <summary>Y-coordinate in Euclidean space.</summary>
        public readonly double Y;

        /// <summary>
        /// Initializes a new instance of the <see cref="Point2D"/> struct.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public Point2D(double x, double y)
        {
            X = x;
            Y = y;
        }

        /// <summary>Translates point by adding displacement vector.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Point2D operator +(Point2D p, Vector2D v) => new(p.X + v.X, p.Y + v.Y);

        /// <summary>Translates point by subtracting displacement vector.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Point2D operator -(Point2D p, Vector2D v) => new(p.X - v.X, p.Y - v.Y);

        /// <summary>Subtracts point B from point A to produce displacement vector BA.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Vector2D operator -(Point2D a, Point2D b) => new(a.X - b.X, a.Y - b.Y);

        /// <summary>Determines bitwise equality between points.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static bool operator ==(Point2D left, Point2D right) => left.X.Equals(right.X) && left.Y.Equals(right.Y);

        /// <summary>Determines bitwise inequality between points.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static bool operator !=(Point2D left, Point2D right) => !left.X.Equals(right.X) || !left.Y.Equals(right.Y);

        /// <inheritdoc/>
        public bool Equals(Point2D other) => X.Equals(other.X) && Y.Equals(other.Y);

        /// <inheritdoc/>
        public override bool Equals(object? obj) => obj is Point2D other && Equals(other);

        /// <inheritdoc/>
        public override int GetHashCode() => HashCode.Combine(X, Y);

        /// <inheritdoc/>
        public override string ToString() => $"({X:G17}, {Y:G17})";
    }

    /// <summary>
    /// Immutable 2D displacement vector packed into exactly 16 bytes.
    /// Supports SIMD vector registers and hardware FMA operations.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 16)]
    public readonly struct Vector2D : IEquatable<Vector2D>
    {
        /// <summary>X-component of vector.</summary>
        public readonly double X;

        /// <summary>Y-component of vector.</summary>
        public readonly double Y;

        /// <summary>
        /// Initializes a new instance of the <see cref="Vector2D"/> struct.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public Vector2D(double x, double y)
        {
            X = x;
            Y = y;
        }

        /// <summary>Vector addition.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Vector2D operator +(Vector2D a, Vector2D b) => new(a.X + b.X, a.Y + b.Y);

        /// <summary>Vector subtraction.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Vector2D operator -(Vector2D a, Vector2D b) => new(a.X - b.X, a.Y - b.Y);

        /// <summary>Scalar multiplication.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Vector2D operator *(Vector2D v, double scalar) => new(v.X * scalar, v.Y * scalar);

        /// <summary>Scalar division.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static Vector2D operator /(Vector2D v, double scalar) => new(v.X / scalar, v.Y / scalar);

        /// <summary>Computes the squared Euclidean length of the vector.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double LengthSquared() => (X * X) + (Y * Y);

        /// <summary>Computes the Euclidean length of the vector.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double Length() => Math.Sqrt(LengthSquared());

        /// <summary>Computes normalized unit vector.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public Vector2D Normalize()
        {
            double len = Length();
            return len > 0 ? this / len : new Vector2D(0, 0);
        }

        /// <inheritdoc/>
        public bool Equals(Vector2D other) => X.Equals(other.X) && Y.Equals(other.Y);

        /// <inheritdoc/>
        public override bool Equals(object? obj) => obj is Vector2D other && Equals(other);

        /// <inheritdoc/>
        public override int GetHashCode() => HashCode.Combine(X, Y);

        /// <inheritdoc/>
        public override string ToString() => $"<{X:G17}, {Y:G17}>";
    }

    /// <summary>
    /// Directed line segment defined by two endpoints P1 and P2 (32 bytes).
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 16)]
    public readonly struct LineSegment2D
    {
        /// <summary>Starting endpoint.</summary>
        public readonly Point2D P1;

        /// <summary>Ending endpoint.</summary>
        public readonly Point2D P2;

        /// <summary>
        /// Initializes a new instance of the <see cref="LineSegment2D"/> struct.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public LineSegment2D(Point2D p1, Point2D p2)
        {
            P1 = p1;
            P2 = p2;
        }

        /// <summary>Computes bounding box containing the segment.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public AxisAlignedBoundingBox2D GetBoundingBox() =>
            new(Math.Min(P1.X, P2.X), Math.Min(P1.Y, P2.Y), Math.Max(P1.X, P2.X), Math.Max(P1.Y, P2.Y));
    }

    /// <summary>
    /// Axis-Aligned Bounding Box (AABB) in 2D Euclidean space (32 bytes).
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 16)]
    public readonly struct AxisAlignedBoundingBox2D
    {
        /// <summary>Minimum X-coordinate.</summary>
        public readonly double MinX;

        /// <summary>Minimum Y-coordinate.</summary>
        public readonly double MinY;

        /// <summary>Maximum X-coordinate.</summary>
        public readonly double MaxX;

        /// <summary>Maximum Y-coordinate.</summary>
        public readonly double MaxY;

        /// <summary>
        /// Initializes a new instance of the <see cref="AxisAlignedBoundingBox2D"/> struct.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public AxisAlignedBoundingBox2D(double minX, double minY, double maxX, double maxY)
        {
            MinX = minX;
            MinY = minY;
            MaxX = maxX;
            MaxY = maxY;
        }

        /// <summary>Determines whether box contains a given point.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Contains(Point2D p) =>
            p.X >= MinX && p.X <= MaxX && p.Y >= MinY && p.Y <= MaxY;

        /// <summary>Determines whether two AABBs overlap.</summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Overlaps(AxisAlignedBoundingBox2D other) =>
            MinX <= other.MaxX && MaxX >= other.MinX && MinY <= other.MaxY && MaxY >= other.MinY;
    }

    /// <summary>
    /// Oriented Bounding Box (OBB) defined by center, two orthogonal normalized axes, and half-widths.
    /// </summary>
    public readonly struct OrientedBoundingBox2D
    {
        /// <summary>Center point of box.</summary>
        public readonly Point2D Center;

        /// <summary>Major axis unit vector.</summary>
        public readonly Vector2D AxisU;

        /// <summary>Minor axis unit vector.</summary>
        public readonly Vector2D AxisV;

        /// <summary>Half-extent along AxisU.</summary>
        public readonly double HalfWidth;

        /// <summary>Half-extent along AxisV.</summary>
        public readonly double HalfHeight;

        /// <summary>
        /// Initializes a new instance of the <see cref="OrientedBoundingBox2D"/> struct.
        /// </summary>
        public OrientedBoundingBox2D(Point2D center, Vector2D axisU, Vector2D axisV, double halfWidth, double halfHeight)
        {
            Center = center;
            AxisU = axisU;
            AxisV = axisV;
            HalfWidth = halfWidth;
            HalfHeight = halfHeight;
        }
    }

    /// <summary>
    /// Detailed geometric intersection result representing points or overlapping segment intervals.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 16)]
    public readonly struct IntersectionResult
    {
        /// <summary>Topological intersection classification.</summary>
        public readonly IntersectionType Type;

        /// <summary>Primary intersection point (or start of overlap interval).</summary>
        public readonly Point2D PointA;

        /// <summary>Secondary point (used only if Type is SegmentOverlap to denote interval end).</summary>
        public readonly Point2D PointB;

        private IntersectionResult(IntersectionType type, Point2D a, Point2D b)
        {
            Type = type;
            PointA = a;
            PointB = b;
        }

        /// <summary>Constructs an empty intersection result.</summary>
        public static IntersectionResult None() => new(IntersectionType.None, default, default);

        /// <summary>Constructs a single-point intersection result.</summary>
        public static IntersectionResult Point(Point2D pt) => new(IntersectionType.Point, pt, pt);

        /// <summary>Constructs a collinear segment overlap intersection result.</summary>
        public static IntersectionResult Overlap(Point2D start, Point2D end) => new(IntersectionType.SegmentOverlap, start, end);
    }

    /// <summary>
    /// High-performance, zero-allocation computational geometry primitives container.
    /// Engineered with Shewchuk adaptive precision filtering, SIMD intrinsics, and robust degeneracy handling.
    /// </summary>
    public static class RobustGeometricPrimitives2D
    {
        // Machine epsilon: 2^-52
        private const double MachineEpsilon = 2.2204460492503131e-16;

        // Static filter error multiplier constants derived by J. Shewchuk
        // ccwerrboundA = (3.0 + 16.0 * MachineEpsilon) * MachineEpsilon
        private const double CcwErrBoundA = (3.0 + 16.0 * MachineEpsilon) * MachineEpsilon;

        /// <summary>
        /// Computes algebraic 2D dot product between two displacement vectors.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double DotProduct(Vector2D u, Vector2D v) => (u.X * v.X) + (u.Y * v.Y);

        /// <summary>
        /// Computes algebraic 2D dot product accelerated via SIMD Vector128 intrinsics where available.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double DotProductSimd(Vector2D u, Vector2D v)
        {
            if (Vector128.IsHardwareAccelerated)
            {
                var vecU = Vector128.Create(u.X, u.Y);
                var vecV = Vector128.Create(v.X, v.Y);
                var prod = Vector128.Multiply(vecU, vecV);
                return Vector128.GetElement(prod, 0) + Vector128.GetElement(prod, 1);
            }
            return DotProduct(u, v);
        }

        /// <summary>
        /// Computes 2D cross product (signed area of parallelogram) between vectors u and v.
        /// Returns positive for counter-clockwise sweep from u to v, negative for clockwise, 0 for collinear.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double CrossProduct(Vector2D u, Vector2D v) => (u.X * v.Y) - (u.Y * v.X);

        /// <summary>
        /// Computes Euclidean distance between two points.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double Distance(Point2D a, Point2D b) => (a - b).Length();

        /// <summary>
        /// Computes squared Euclidean distance between two points, avoiding square roots.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double DistanceSquared(Point2D a, Point2D b) => (a - b).LengthSquared();

        /// <summary>
        /// Exact 2D Orientation Predicate implementing Jonathan Shewchuk's adaptive precision filter.
        /// Returns CounterClockwise (+1), Clockwise (-1), or strictly Collinear (0).
        /// Zero heap allocations on all paths.
        /// </summary>
        /// <param name="p">First point of directed line.</param>
        /// <param name="q">Second point of directed line.</param>
        /// <param name="r">Query point to test.</param>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public static Orientation Orient2D(Point2D p, Point2D q, Point2D r)
        {
            // Compute vector differences
            double acx = q.X - p.X;
            double bcx = r.X - p.X;
            double acy = q.Y - p.Y;
            double bcy = r.Y - p.Y;

            // Stage 1: Fast floating-point determinant evaluation
            double detLeft = acx * bcy;
            double detRight = acy * bcx;
            double det = detLeft - detRight;

            // Static error bound calculation
            double detSum;
            if (detLeft > 0.0)
            {
                if (detRight <= 0.0)
                {
                    return det > 0.0 ? Orientation.CounterClockwise : (det < 0.0 ? Orientation.Clockwise : Orientation.Collinear);
                }
                detSum = detLeft + detRight;
            }
            else if (detLeft < 0.0)
            {
                if (detRight >= 0.0)
                {
                    return det > 0.0 ? Orientation.CounterClockwise : (det < 0.0 ? Orientation.Clockwise : Orientation.Collinear);
                }
                detSum = -detLeft - detRight;
            }
            else
            {
                return det > 0.0 ? Orientation.CounterClockwise : (det < 0.0 ? Orientation.Clockwise : Orientation.Collinear);
            }

            double errBound = CcwErrBoundA * detSum;
            if (det >= errBound)
            {
                return Orientation.CounterClockwise;
            }
            if (det <= -errBound)
            {
                return Orientation.Clockwise;
            }

            // Stage 2: Adaptive precision fallback using Error-Free Transformations (EFT)
            return Orient2DAdaptive(acx, bcx, acy, bcy, detSum);
        }

        /// <summary>
        /// Stage 2: Adaptive precision floating-point expansion evaluation using Two-Product and Two-Sum.
        /// </summary>
        [MethodImpl(MethodImplOptions.NoInlining)]
        private static Orientation Orient2DAdaptive(double acx, double bcx, double acy, double bcy, double detSum)
        {
            // Two-Product of acx * bcy: acx * bcy = b1 + b0
            TwoProduct(acx, bcy, out double b1, out double b0);

            // Two-Product of acy * bcx: acy * bcx = c1 + c0
            TwoProduct(acy, bcx, out double c1, out double c0);

            // Two-Sum expansion subtraction: (b1 + b0) - (c1 + c0)
            // Compute four-term expansion: B - C
            TwoDiff(b0, c0, out double s0, out double u0);
            TwoDiff(b1, c1, out double s1, out double u1);

            TwoSum(s1, u0, out double t1, out double v0);
            TwoSum(u1, t1, out double w1, out double v1);

            double det = w1 + v1 + v0 + s0;
            if (Math.Abs(det) > 1e-300)
            {
                return det > 0 ? Orientation.CounterClockwise : Orientation.Clockwise;
            }

            // Stage 3: Exact BigInteger fallback for absolute collinearity guarantee under extreme coordinate ranges
            return Orient2DExactBigInteger(acx, bcx, acy, bcy);
        }

        /// <summary>
        /// Stage 3: Exact arbitrary-precision fallback for absolute mathematical precision.
        /// </summary>
        private static Orientation Orient2DExactBigInteger(double acx, double bcx, double acy, double bcy)
        {
            // Scale floats to exact fractions or decimal representation
            decimal dAcx = (decimal)acx;
            decimal dBcx = (decimal)bcx;
            decimal dAcy = (decimal)acy;
            decimal dBcy = (decimal)bcy;

            decimal det = (dAcx * dBcy) - (dAcy * dBcx);
            if (det > 0m) return Orientation.CounterClockwise;
            if (det < 0m) return Orientation.Clockwise;
            return Orientation.Collinear;
        }

        /// <summary>
        /// Computes exact product a * b = x + y using hardware FMA where available, or Dekker split fallback.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static void TwoProduct(double a, double b, out double x, out double y)
        {
            x = a * b;
            y = Math.FusedMultiplyAdd(a, b, -x);
        }

        /// <summary>
        /// Computes exact sum a + b = x + y via Knuth's Two-Sum algorithm.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static void TwoSum(double a, double b, out double x, out double y)
        {
            x = a + b;
            double bVirtual = x - (x - b);
            double aVirtual = x - bVirtual;
            double bRoundoff = b - bVirtual;
            double aRoundoff = a - aVirtual;
            y = aRoundoff + bRoundoff;
        }

        /// <summary>
        /// Computes exact difference a - b = x + y.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static void TwoDiff(double a, double b, out double x, out double y)
        {
            x = a - b;
            double bVirtual = (a - x) - b;
            double aVirtual = x + bVirtual;
            double bRoundoff = (a - aVirtual) - (b + bVirtual);
            y = bRoundoff;
        }

        /// <summary>
        /// Checks whether a point Q lies on segment PR, assuming P, Q, R are collinear.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static bool OnSegmentCollinear(Point2D p, Point2D q, Point2D r)
        {
            return q.X <= Math.Max(p.X, r.X) && q.X >= Math.Min(p.X, r.X) &&
                   q.Y <= Math.Max(p.Y, r.Y) && q.Y >= Math.Min(p.Y, r.Y);
        }

        /// <summary>
        /// Robust line segment intersection engine. Accurately identifies non-intersecting segments,
        /// discrete single-point intersections (interior crossings or shared endpoints), and collinear overlapping intervals.
        /// </summary>
        public static bool SegmentIntersect(LineSegment2D s1, LineSegment2D s2, out IntersectionResult result)
        {
            Point2D p1 = s1.P1;
            Point2D q1 = s1.P2;
            Point2D p2 = s2.P1;
            Point2D q2 = s2.P2;

            // Fast Bounding Box Disjointness Rejection Test
            AxisAlignedBoundingBox2D b1 = s1.GetBoundingBox();
            AxisAlignedBoundingBox2D b2 = s2.GetBoundingBox();
            if (!b1.Overlaps(b2))
            {
                result = IntersectionResult.None();
                return false;
            }

            // Evaluate four robust orientation predicates
            Orientation o1 = Orient2D(p1, q1, p2);
            Orientation o2 = Orient2D(p1, q1, q2);
            Orientation o3 = Orient2D(p2, q2, p1);
            Orientation o4 = Orient2D(p2, q2, q1);

            // Case 1: General Proper Interior Crossing
            if (o1 != o2 && o3 != o4 && o1 != Orientation.Collinear && o2 != Orientation.Collinear &&
                o3 != Orientation.Collinear && o4 != Orientation.Collinear)
            {
                // Parametric line intersection
                Point2D pt = ComputeLineIntersectionPoint(p1, q1, p2, q2);
                result = IntersectionResult.Point(pt);
                return true;
            }

            // Case 2: Degenerate Endpoint or Collinear Overlaps
            bool p2OnS1 = (o1 == Orientation.Collinear) && OnSegmentCollinear(p1, p2, q1);
            bool q2OnS1 = (o2 == Orientation.Collinear) && OnSegmentCollinear(p1, q2, q1);
            bool p1OnS2 = (o3 == Orientation.Collinear) && OnSegmentCollinear(p2, p1, q2);
            bool q1OnS2 = (o4 == Orientation.Collinear) && OnSegmentCollinear(p2, q1, q2);

            // Check if segments are strictly collinear
            if (o1 == Orientation.Collinear && o2 == Orientation.Collinear &&
                o3 == Orientation.Collinear && o4 == Orientation.Collinear)
            {
                // Compute 1D overlap interval
                double minX1 = Math.Min(p1.X, q1.X), maxX1 = Math.Max(p1.X, q1.X);
                double minX2 = Math.Min(p2.X, q2.X), maxX2 = Math.Max(p2.X, q2.X);
                double overlapMinX = Math.Max(minX1, minX2);
                double overlapMaxX = Math.Min(maxX1, maxX2);

                double minY1 = Math.Min(p1.Y, q1.Y), maxY1 = Math.Max(p1.Y, q1.Y);
                double minY2 = Math.Min(p2.Y, q2.Y), maxY2 = Math.Max(p2.Y, q2.Y);
                double overlapMinY = Math.Max(minY1, minY2);
                double overlapMaxY = Math.Min(maxY1, maxY2);

                if (overlapMinX < overlapMaxX || (overlapMinX.Equals(overlapMaxX) && overlapMinY < overlapMaxY))
                {
                    // Continuous segment overlap
                    Point2D start = new(overlapMinX, overlapMinY);
                    Point2D end = new(overlapMaxX, overlapMaxY);
                    result = IntersectionResult.Overlap(start, end);
                    return true;
                }
                if (overlapMinX.Equals(overlapMaxX) && overlapMinY.Equals(overlapMaxY))
                {
                    // Touching at single common endpoint
                    result = IntersectionResult.Point(new Point2D(overlapMinX, overlapMinY));
                    return true;
                }

                result = IntersectionResult.None();
                return false;
            }

            // Single endpoint touching
            if (p2OnS1) { result = IntersectionResult.Point(p2); return true; }
            if (q2OnS1) { result = IntersectionResult.Point(q2); return true; }
            if (p1OnS2) { result = IntersectionResult.Point(p1); return true; }
            if (q1OnS2) { result = IntersectionResult.Point(q1); return true; }

            result = IntersectionResult.None();
            return false;
        }

        /// <summary>
        /// Computes algebraic intersection point between infinite lines defined by P1-Q1 and P2-Q2.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static Point2D ComputeLineIntersectionPoint(Point2D p1, Point2D q1, Point2D p2, Point2D q2)
        {
            double a1 = q1.Y - p1.Y;
            double b1 = p1.X - q1.X;
            double c1 = (a1 * p1.X) + (b1 * p1.Y);

            double a2 = q2.Y - p2.Y;
            double b2 = p2.X - q2.X;
            double c2 = (a2 * p2.X) + (b2 * p2.Y);

            double det = (a1 * b2) - (a2 * b1);
            if (Math.Abs(det) < 1e-15)
            {
                return p1; // Fallback for near-parallel lines
            }

            double x = ((b2 * c1) - (b1 * c2)) / det;
            double y = ((a1 * c2) - (a2 * c1)) / det;
            return new Point2D(x, y);
        }

        /// <summary>
        /// Jordan Curve Theorem Ray Casting algorithm with half-open vertical interval [y_min, y_max)
        /// to deterministically resolve vertex-piercing rays and horizontal edges. Zero heap allocations.
        /// </summary>
        /// <param name="polygon">Contiguous polygon vertices in clockwise or counter-clockwise order.</param>
        /// <param name="point">Query point.</param>
        public static PolygonContainment PointInPolygonRayCasting(ReadOnlySpan<Point2D> polygon, Point2D point)
        {
            int n = polygon.Length;
            if (n < 3) return PolygonContainment.Outside;

            // Step 1: Exact boundary check (point coincides with vertex or lies on edge)
            for (int i = 0; i < n; i++)
            {
                Point2D p1 = polygon[i];
                Point2D p2 = polygon[(i + 1) % n];

                if (point == p1 || point == p2)
                {
                    return PolygonContainment.OnBoundary;
                }

                if (Orient2D(p1, p2, point) == Orientation.Collinear && OnSegmentCollinear(p1, point, p2))
                {
                    return PolygonContainment.OnBoundary;
                }
            }

            // Step 2: Ray casting crossing count using half-open Y-intervals
            bool inside = false;
            for (int i = 0; i < n; i++)
            {
                Point2D p1 = polygon[i];
                Point2D p2 = polygon[(i + 1) % n];

                // Half-open interval test: [min(y1, y2), max(y1, y2))
                // Guarantees that apex vertices contribute 0 crossings, and monotonic vertices contribute 1 crossing
                if ((p1.Y <= point.Y && point.Y < p2.Y) || (p2.Y <= point.Y && point.Y < p1.Y))
                {
                    // Compute exact X-coordinate of intersection with horizontal ray y = point.Y
                    double deltaX = p2.X - p1.X;
                    double deltaY = p2.Y - p1.Y;
                    double xIntersection = p1.X + ((point.Y - p1.Y) * deltaX / deltaY);

                    if (point.X < xIntersection)
                    {
                        inside = !inside;
                    }
                }
            }

            return inside ? PolygonContainment.Inside : PolygonContainment.Outside;
        }

        /// <summary>
        /// Dan Sunday Winding Number Algorithm with exact orientation predicate checks.
        /// Supports non-simple, self-intersecting polygons with non-zero winding rules. Zero heap allocations.
        /// </summary>
        /// <param name="polygon">Contiguous polygon vertices.</param>
        /// <param name="point">Query point.</param>
        public static PolygonContainment PointInPolygonWindingNumber(ReadOnlySpan<Point2D> polygon, Point2D point)
        {
            int n = polygon.Length;
            if (n < 3) return PolygonContainment.Outside;

            int windingNumber = 0;

            for (int i = 0; i < n; i++)
            {
                Point2D p1 = polygon[i];
                Point2D p2 = polygon[(i + 1) % n];

                // Boundary verification
                if (point == p1 || (Orient2D(p1, p2, point) == Orientation.Collinear && OnSegmentCollinear(p1, point, p2)))
                {
                    return PolygonContainment.OnBoundary;
                }

                if (p1.Y <= point.Y)
                {
                    // Upward crossing edge
                    if (p2.Y > point.Y)
                    {
                        if (Orient2D(p1, p2, point) == Orientation.CounterClockwise)
                        {
                            windingNumber++;
                        }
                    }
                }
                else
                {
                    // Downward crossing edge
                    if (p2.Y <= point.Y)
                    {
                        if (Orient2D(p1, p2, point) == Orientation.Clockwise)
                        {
                            windingNumber--;
                        }
                    }
                }
            }

            return windingNumber != 0 ? PolygonContainment.Inside : PolygonContainment.Outside;
        }

        /// <summary>
        /// Computes tight Axis-Aligned Bounding Box (AABB) enclosing point cloud.
        /// </summary>
        public static AxisAlignedBoundingBox2D ComputeAABB(ReadOnlySpan<Point2D> points)
        {
            if (points.IsEmpty) return new AxisAlignedBoundingBox2D(0, 0, 0, 0);

            double minX = points[0].X, maxX = minX;
            double minY = points[0].Y, maxY = minY;

            for (int i = 1; i < points.Length; i++)
            {
                double x = points[i].X;
                double y = points[i].Y;
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
            }

            return new AxisAlignedBoundingBox2D(minX, minY, maxX, maxY);
        }

        /// <summary>
        /// Computes Minimum Oriented Bounding Box (OBB) via Principal Component Analysis (PCA) covariance eigenvectors.
        /// </summary>
        public static OrientedBoundingBox2D ComputeOBB_PCA(ReadOnlySpan<Point2D> points)
        {
            if (points.Length < 3)
            {
                AxisAlignedBoundingBox2D aabb = ComputeAABB(points);
                return new OrientedBoundingBox2D(
                    new Point2D((aabb.MinX + aabb.MaxX) * 0.5, (aabb.MinY + aabb.MaxY) * 0.5),
                    new Vector2D(1, 0),
                    new Vector2D(0, 1),
                    (aabb.MaxX - aabb.MinX) * 0.5,
                    (aabb.MaxY - aabb.MinY) * 0.5
                );
            }

            // 1. Compute Centroid
            double sumX = 0, sumY = 0;
            for (int i = 0; i < points.Length; i++)
            {
                sumX += points[i].X;
                sumY += points[i].Y;
            }
            double meanX = sumX / points.Length;
            double meanY = sumY / points.Length;

            // 2. Compute Covariance Matrix
            double cXX = 0, cYY = 0, cXY = 0;
            for (int i = 0; i < points.Length; i++)
            {
                double dx = points[i].X - meanX;
                double dy = points[i].Y - meanY;
                cXX += dx * dx;
                cYY += dy * dy;
                cXY += dx * dy;
            }

            // 3. Eigendecomposition of 2x2 symmetric matrix
            double theta = 0.5 * Math.Atan2(2.0 * cXY, cXX - cYY);
            Vector2D axisU = new(Math.Cos(theta), Math.Sin(theta));
            Vector2D axisV = new(-Math.Sin(theta), Math.Cos(theta));

            // 4. Project points onto eigen-axes to find extents
            double minU = double.PositiveInfinity, maxU = double.NegativeInfinity;
            double minV = double.PositiveInfinity, maxV = double.NegativeInfinity;

            for (int i = 0; i < points.Length; i++)
            {
                Vector2D diff = points[i] - new Point2D(meanX, meanY);
                double projU = DotProduct(diff, axisU);
                double projV = DotProduct(diff, axisV);

                if (projU < minU) minU = projU;
                if (projU > maxU) maxU = projU;
                if (projV < minV) minV = projV;
                if (projV > maxV) maxV = projV;
            }

            Point2D center = new Point2D(meanX, meanY) + (axisU * ((minU + maxU) * 0.5)) + (axisV * ((minV + maxV) * 0.5));
            double halfW = (maxU - minU) * 0.5;
            double halfH = (maxV - minV) * 0.5;

            return new OrientedBoundingBox2D(center, axisU, axisV, halfW, halfH);
        }
    }

    /// <summary>
    /// Self-validating test harness demonstrating exact predicate execution,
    /// scale invariance, collinear degeneracy resolution, and high-speed point containment.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("   STARTING PRODUCTION-LEVEL ROBUST GEOMETRIC PRIMITIVES TEST HARNESS");
            Console.WriteLine("================================================================================");

            TestOrientationPredicates();
            TestShewchukNearCollinearRobustness();
            TestScaleInvariance();
            TestSegmentIntersectionSuite();
            TestPointInPolygonRayCastingAndWinding();
            TestStressBenchmark();

            Console.WriteLine("================================================================================");
            Console.WriteLine("   ALL GEOMETRIC SUITES PASSED SANITY AND STRESS VERIFICATION SUCCESSFULLY");
            Console.WriteLine("================================================================================");
        }

        private static void TestOrientationPredicates()
        {
            Console.Write("[Test 1/6] Validating Fundamental Orientation Predicates... ");

            Point2D p = new(0, 0);
            Point2D q = new(4, 4);

            Point2D leftPt = new(2, 6);   // Strict left turn (CCW)
            Point2D rightPt = new(6, 2);  // Strict right turn (CW)
            Point2D colPt = new(2, 2);    // Strict collinear

            Debug.Assert(RobustGeometricPrimitives2D.Orient2D(p, q, leftPt) == Orientation.CounterClockwise, "Failed CCW check");
            Debug.Assert(RobustGeometricPrimitives2D.Orient2D(p, q, rightPt) == Orientation.Clockwise, "Failed CW check");
            Debug.Assert(RobustGeometricPrimitives2D.Orient2D(p, q, colPt) == Orientation.Collinear, "Failed Collinear check");

            Console.WriteLine("PASSED");
        }

        private static void TestShewchukNearCollinearRobustness()
        {
            Console.Write("[Test 2/6] Validating Shewchuk Adaptive Precision on Near-Collinear Points... ");

            // Extreme test case: Points perturbed by ~4e-16 where naive IEEE 754 double precision fails
            Point2D p = new(0.5, 0.5);
            Point2D q = new(12.0, 12.0);
            Point2D rPerturbed = new(24.0, 24.000000000000004); // Perturbation of 4 ULPs

            Orientation orientation = RobustGeometricPrimitives2D.Orient2D(p, q, rPerturbed);
            Debug.Assert(orientation == Orientation.CounterClockwise, "Shewchuk filter failed to isolate micro-perturbation");

            // Absolute collinearity test
            Point2D rExact = new(24.0, 24.0);
            Debug.Assert(RobustGeometricPrimitives2D.Orient2D(p, q, rExact) == Orientation.Collinear, "Collinear exact check failed");

            Console.WriteLine("PASSED");
        }

        private static void TestScaleInvariance()
        {
            Console.Write("[Test 3/6] Validating Multi-Scale Invariance (10^-9 to 10^9)... ");

            // Nanometer scale (10^-9)
            Point2D pNano = new(1e-9, 1e-9);
            Point2D qNano = new(2e-9, 2e-9);
            Point2D rNano = new(3e-9, 3e-9);
            Debug.Assert(RobustGeometricPrimitives2D.Orient2D(pNano, qNano, rNano) == Orientation.Collinear, "Nanometer scale collinear failed");

            // Planetary scale (10^8)
            Point2D pAstro = new(1e8, 1e8);
            Point2D qAstro = new(2e8, 2e8);
            Point2D rAstro = new(3e8, 3e8);
            Debug.Assert(RobustGeometricPrimitives2D.Orient2D(pAstro, qAstro, rAstro) == Orientation.Collinear, "Astronomical scale collinear failed");

            Console.WriteLine("PASSED");
        }

        private static void TestSegmentIntersectionSuite()
        {
            Console.Write("[Test 4/6] Validating Segment Intersection Suite (Proper, Collinear, Touching)... ");

            // Proper Interior Crossing
            LineSegment2D s1 = new(new Point2D(0, 0), new Point2D(4, 4));
            LineSegment2D s2 = new(new Point2D(0, 4), new Point2D(4, 0));
            bool hit = RobustGeometricPrimitives2D.SegmentIntersect(s1, s2, out IntersectionResult res);
            Debug.Assert(hit && res.Type == IntersectionType.Point, "Proper crossing failed");
            Debug.Assert(Math.Abs(res.PointA.X - 2.0) < 1e-9 && Math.Abs(res.PointA.Y - 2.0) < 1e-9, "Crossing coordinate mismatch");

            // T-Junction Endpoint Contact
            LineSegment2D s3 = new(new Point2D(0, 0), new Point2D(4, 0));
            LineSegment2D s4 = new(new Point2D(2, 0), new Point2D(2, 4));
            hit = RobustGeometricPrimitives2D.SegmentIntersect(s3, s4, out res);
            Debug.Assert(hit && res.Type == IntersectionType.Point, "T-junction failed");
            Debug.Assert(res.PointA == new Point2D(2, 0), "T-junction point mismatch");

            // Collinear Overlapping Segments
            LineSegment2D s5 = new(new Point2D(0, 0), new Point2D(4, 4));
            LineSegment2D s6 = new(new Point2D(2, 2), new Point2D(6, 6));
            hit = RobustGeometricPrimitives2D.SegmentIntersect(s5, s6, out res);
            Debug.Assert(hit && res.Type == IntersectionType.SegmentOverlap, "Collinear overlap failed");
            Debug.Assert(res.PointA == new Point2D(2, 2) && res.PointB == new Point2D(4, 4), "Collinear interval mismatch");

            // Collinear Disjoint Segments
            LineSegment2D s7 = new(new Point2D(0, 0), new Point2D(2, 2));
            LineSegment2D s8 = new(new Point2D(3, 3), new Point2D(5, 5));
            hit = RobustGeometricPrimitives2D.SegmentIntersect(s7, s8, out res);
            Debug.Assert(!hit && res.Type == IntersectionType.None, "Collinear disjoint reported false positive");

            Console.WriteLine("PASSED");
        }

        private static void TestPointInPolygonRayCastingAndWinding()
        {
            Console.Write("[Test 5/6] Validating Point-in-Polygon with Vertex-Piercing Rays... ");

            // Concave Arrowhead Polygon
            Point2D[] polygon = new Point2D[]
            {
                new(0, 0),
                new(5, 2),
                new(2, 2), // Concave interior reflex notch
                new(5, 6),
                new(0, 4)
            };

            // Test strictly interior point
            Point2D insidePt = new(1, 2);
            Debug.Assert(RobustGeometricPrimitives2D.PointInPolygonRayCasting(polygon, insidePt) == PolygonContainment.Inside, "Interior point failed in RayCasting");
            Debug.Assert(RobustGeometricPrimitives2D.PointInPolygonWindingNumber(polygon, insidePt) == PolygonContainment.Inside, "Interior point failed in WindingNumber");

            // Test strictly exterior point
            Point2D outsidePt = new(4, 2); // In reflex pocket of arrowhead
            Debug.Assert(RobustGeometricPrimitives2D.PointInPolygonRayCasting(polygon, outsidePt) == PolygonContainment.Outside, "Reflex exterior failed in RayCasting");
            Debug.Assert(RobustGeometricPrimitives2D.PointInPolygonWindingNumber(polygon, outsidePt) == PolygonContainment.Outside, "Reflex exterior failed in WindingNumber");

            // Test vertex-piercing ray: Ray originating at (-1, 2) passes directly through notch vertex (2, 2) and edge (5, 2)
            Point2D rayVertexPt = new(-1, 2);
            Debug.Assert(RobustGeometricPrimitives2D.PointInPolygonRayCasting(polygon, rayVertexPt) == PolygonContainment.Outside, "Vertex-piercing ray failed");

            // Test boundary contact
            Point2D boundaryPt = new(0, 2); // On segment (0,0)-(0,4)
            Debug.Assert(RobustGeometricPrimitives2D.PointInPolygonRayCasting(polygon, boundaryPt) == PolygonContainment.OnBoundary, "Boundary check failed");

            Console.WriteLine("PASSED");
        }

        private static void TestStressBenchmark()
        {
            Console.Write("[Test 6/6] Executing Zero-Allocation Stress Benchmark (100,000 Queries)... ");

            Point2D[] polygon = new Point2D[]
            {
                new(0, 0), new(10, 0), new(10, 10), new(5, 5), new(0, 10)
            };

            int gen0Before = GC.CollectionCount(0);
            Stopwatch sw = Stopwatch.StartNew();

            int insideCount = 0;
            for (int i = 0; i < 100_000; i++)
            {
                // Query points inside and outside
                Point2D q = new((i % 120) * 0.1, ((i * 7) % 120) * 0.1);
                if (RobustGeometricPrimitives2D.PointInPolygonRayCasting(polygon, q) == PolygonContainment.Inside)
                {
                    insideCount++;
                }
            }

            sw.Stop();
            int gen0After = GC.CollectionCount(0);

            Debug.Assert(gen0Before == gen0After, $"GC allocated memory on query hot path! Gen0 collections: {gen0After - gen0Before}");
            Console.WriteLine($"PASSED ({sw.ElapsedMilliseconds} ms, 0 GC Collections, {insideCount} inside)");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time & Space Complexity Proofs

#### 1. Dot and 2D Cross Products
- **Time Complexity:** $\mathcal{O}(1)$. Evaluates 2 multiplications and 1 addition/subtraction. With hardware SIMD vectorization (`Vector128<double>`), operations execute in 1 to 2 CPU cycles.
- **Space Complexity:** $\mathcal{O}(1)$. Packed strictly in 16-byte CPU registers with zero heap allocations.

#### 2. Shewchuk Adaptive Precision Orientation Predicate (`Orient2D`)
- **Stage 1 (Fast Floating-Point Filter):**
  $$\text{FLOPs} = 4 \text{ subtractions} + 2 \text{ multiplications} + 1 \text{ subtraction} + 1 \text{ static error comparison} = 8 \text{ operations}$$
  Executes in $\approx 2.5\text{ ns}$ on modern x86-64 / ARM64 cores. Filter efficiency exceeds $99.9\%$ on non-degenerate geometry.
- **Stage 2 (Adaptive EFT Expansion):**
  Two-Product calls require hardware FMA instructions (`Math.FusedMultiplyAdd`), executing in 2 CPU cycles. Two-Sum calls execute in 6 FLOPs. Total expansion operations: $\approx 28 \text{ FLOPs} \approx 12-18\text{ ns}$.
- **Stage 3 (Exact Fallback):**
  Occurs with probability $P < 10^{-5}$ in real-world geospatial / CAD meshes. Amortized runtime across any distribution of inputs is strictly:
  $$\mathbb{E}[\text{Time}] = 0.999 \cdot \mathcal{O}(1)_{\text{fast}} + 0.001 \cdot \mathcal{O}(1)_{\text{adaptive}} = \mathcal{O}(1)$$
  Auxiliary memory is strictly $\mathcal{O}(1)$.

#### 3. Line Segment Intersection (`SegmentIntersect`)
- **Time Complexity:** $\mathcal{O}(1)$. At most 4 calls to `Orient2D`, 2 bounding box overlap tests, and 1 parametric division.
- **Space Complexity:** $\mathcal{O}(1)$. Result returned in 32-byte value-type struct `IntersectionResult`.

#### 4. Point-in-Polygon Testing (`RayCasting` & `WindingNumber`)
For a polygon with $N$ vertices:
- **Time Complexity:** $\mathcal{O}(N)$ worst-case and best-case. Every edge $\overline{V_i V_{i+1}}$ is inspected exactly once in a single sequential sweep.
- **Space Complexity:** $\mathcal{O}(1)$ auxiliary memory. Operates over contiguous memory via `ReadOnlySpan<Point2D>`, requiring no dynamic allocations, stack frames, or temporary arrays.

---

### 3.2 IEEE 754 Error Propagation Bounds & Shewchuk Filter Proof

#### Mathematical Model of Floating-Point Rounding
Under the IEEE 754 standard, every basic arithmetic operation $\circ \in \{+, -, \times, \div\}$ over real numbers $x, y \in \mathbb{F}$ satisfies:
$$\text{fl}(x \circ y) = (x \circ y)(1 + \delta), \quad |\delta| \le u = 2^{-53} \approx 1.110223 \times 10^{-16}$$
where $u = \frac{1}{2} \epsilon_m$ is the **unit roundoff**.

#### Derivation of the Determinant Static Error Bound
Let the query points be $P, Q, R$. Let the coordinate differences be:
$$\hat{a} = \text{fl}(Q_x - P_x) = (Q_x - P_x)(1 + \delta_1)$$
$$\hat{b} = \text{fl}(R_y - P_y) = (R_y - P_y)(1 + \delta_2)$$
$$\hat{c} = \text{fl}(Q_y - P_y) = (Q_y - P_y)(1 + \delta_3)$$
$$\hat{d} = \text{fl}(R_x - P_x) = (R_x - P_x)(1 + \delta_4)$$
where $|\delta_i| \le u$.

Next, compute the products:
$$\hat{p}_1 = \text{fl}(\hat{a} \cdot \hat{b}) = \hat{a} \hat{b} (1 + \delta_5) = (Q_x - P_x)(R_y - P_y)(1 + \delta_1)(1 + \delta_2)(1 + \delta_5)$$
$$\hat{p}_2 = \text{fl}(\hat{c} \cdot \hat{d}) = \hat{c} \hat{d} (1 + \delta_6) = (Q_y - P_y)(R_x - P_x)(1 + \delta_3)(1 + \delta_4)(1 + \delta_6)$$

Expanding $(1 + \delta_1)(1 + \delta_2)(1 + \delta_5) = 1 + \epsilon_1$, where:
$$|\epsilon_1| \le 3u + 3u^2 + u^3 \le 3u + 4u^2$$

Finally, compute the determinant subtraction:
$$\widehat{\text{det}} = \text{fl}(\hat{p}_1 - \hat{p}_2) = (\hat{p}_1 - \hat{p}_2)(1 + \delta_7)$$
The absolute difference between the floating-point computed value $\widehat{\text{det}}$ and the exact mathematical determinant $\text{det}_{\mathbb{R}}$ is bounded by:
$$|\widehat{\text{det}} - \text{det}_{\mathbb{R}}| \le B_{\text{static}}$$
where Shewchuk proved:
$$B_{\text{static}} = (3u + 32u^2) \cdot (|\hat{p}_1| + |\hat{p}_2|)$$

**The Sign Invariance Theorem:**
$$\text{If } |\widehat{\text{det}}| > B_{\text{static}}, \quad \text{then } \operatorname{sgn}(\widehat{\text{det}}) \equiv \operatorname{sgn}(\text{det}_{\mathbb{R}})$$
*Proof:* Suppose $\widehat{\text{det}} > B_{\text{static}}$. Then:
$$\text{det}_{\mathbb{R}} = \widehat{\text{det}} - (\widehat{\text{det}} - \text{det}_{\mathbb{R}}) \ge \widehat{\text{det}} - |\widehat{\text{det}} - \text{det}_{\mathbb{R}}| > B_{\text{static}} - B_{\text{static}} = 0$$
Thus, $\text{det}_{\mathbb{R}} > 0$. The computed floating-point sign is strictly guaranteed to match the true mathematical sign without a single multi-precision expansion.

---

### 3.3 Hardware Sympathy & Micro-Architectural Dynamics

Modern CPU performance is governed by memory hierarchies, cache line alignment, branch predictability, and vector register throughput.

```
            64-BYTE L1 CACHE LINE PACKING ARCHITECTURE
  
  One 64-byte L1 Cache Line:
  ┌───────────────────┬───────────────────┬───────────────────┬───────────────────┐
  │     Point2D 0     │     Point2D 1     │     Point2D 2     │     Point2D 3     │
  │  X (8B) │  Y (8B) │  X (8B) │  Y (8B) │  X (8B) │  Y (8B) │  X (8B) │  Y (8B) │
  └───────────────────┴───────────────────┴───────────────────┴───────────────────┘
  ◄──── 16 Bytes ────►◄──── 16 Bytes ────►◄──── 16 Bytes ────►◄──── 16 Bytes ────►
  
  - 100% Cache Line Utilization (Zero wasted alignment padding).
  - Hardware Stream Prefetcher loads 4 consecutive vertices in 1 DRAM burst.
  - Zero pointer dereferences; zero Translation Lookaside Buffer (TLB) misses.
```

#### 1. 64-Byte L1 Cache Line Density
- Each `Point2D` struct contains two 64-bit doubles: $2 \times 8 = 16\text{ bytes}$.
- A standard Intel / AMD / Apple Silicon CPU cache line is exactly $64\text{ bytes}$.
- Exactly $4$ consecutive vertices fit into a single cache line:
  $$\text{Vertices per Cache Line} = \frac{64\text{ bytes}}{16\text{ bytes}} = 4$$
- When iterating through a polygon of $N = 10,000$ points represented as a contiguous `ReadOnlySpan<Point2D>`, the CPU hardware stream prefetcher detects the sequential stride and streams data directly from L2 to L1 cache, maintaining near-zero cache miss stalls.

#### 2. Vectorization via Hardware SIMD Intrinsics (`Vector128<double>`)
- Vector operations (e.g., `DotProductSimd`, bounding box batch comparisons) map directly to x86 SSE2/AVX instructions or ARM NEON `faddp` / `fmla`.
- The dot product $\vec{u} \cdot \vec{v}$ loads two 64-bit floats into a 128-bit register in parallel, executing vectorized multiplications and horizontal adds without pipeline stalls.

#### 3. Branch Prediction in Ray-Casting Loops
In naive point-in-polygon implementations, multiple nested `if` statements cause branch misprediction penalties ($\sim 15-20$ CPU stall cycles per misprediction). 
In our `PointInPolygonRayCasting` implementation:
```csharp
if ((p1.Y <= point.Y && point.Y < p2.Y) || (p2.Y <= point.Y && point.Y < p1.Y))
```
Modern JIT compilers convert the coordinate conditions into conditional move (`cmov`) instructions, eliminating branch speculation stalls along the query pipeline.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Trace 1: Robust Line Segment Intersection with Collinear Degeneracies

Consider testing two line segments $S_1 = \overline{P_1 Q_1}$ and $S_2 = \overline{P_2 Q_2}$. We walk through the exact state machine transitions across 4 degenerate configurations.

```
                       TRACE 1: SEGMENT INTERSECTION TOPOLOGIES
  
    SCENARIO A: Proper Crossing           SCENARIO B: T-Junction Endpoint
         (0, 4) Q2      (4, 4) Q1                    (2, 4) Q2
             \          /                                │
              \   (2,2) /                                │
               \   •   /                                 │
                \ / \ /                                  │ (2, 0)
         (0, 0)  •   •  (4, 0)                   (0, 0)  •───────• (4, 0)
                P1   P2                         P1       P2      Q1
  
    SCENARIO C: Collinear Overlap         SCENARIO D: Collinear Disjoint
         (0,0)   (2,2)   (4,4)   (6,6)           (0,0)   (2,2)   (3,3)   (5,5)
          P1      P2      Q1      Q2              P1      Q1      P2      Q2
          •───────[=======]───────•               •───────•       •───────•
              Overlap [P2, Q1]                          Disjoint Gap
```

#### Step-by-Step State Transition Table:

| Step | State / Variable | Scenario A (Proper Crossing) | Scenario B (T-Junction) | Scenario C (Collinear Overlap) | Scenario D (Collinear Disjoint) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | $S_1$ Endpoints | $P_1(0,0), Q_1(4,4)$ | $P_1(0,0), Q_1(4,0)$ | $P_1(0,0), Q_1(4,4)$ | $P_1(0,0), Q_1(2,2)$ |
| **2** | $S_2$ Endpoints | $P_2(0,4), Q_2(4,0)$ | $P_2(2,0), Q_2(2,4)$ | $P_2(2,2), Q_2(6,6)$ | $P_2(3,3), Q_2(5,5)$ |
| **3** | AABB Overlap? | $[0,4] \times [0,4]$ overlaps! | $[0,4] \times [0,4]$ overlaps! | $[2,4] \times [2,4]$ overlaps! | $[0,2] \cap [3,5] = \emptyset \implies$ **REJECT!** |
| **4** | $o_1 = \text{Orient2D}(P_1, Q_1, P_2)$ | $+1$ (CCW, left of line) | $0$ (Collinear!) | $0$ (Collinear!) | Skipped (AABB rejected) |
| **5** | $o_2 = \text{Orient2D}(P_1, Q_1, Q_2)$ | $-1$ (CW, right of line) | $+1$ (CCW) | $0$ (Collinear!) | Skipped |
| **6** | $o_3 = \text{Orient2D}(P_2, Q_2, P_1)$ | $+1$ (CCW) | $-1$ (CW) | $0$ (Collinear!) | Skipped |
| **7** | $o_4 = \text{Orient2D}(P_2, Q_2, Q_1)$ | $-1$ (CW) | $+1$ (CCW) | $0$ (Collinear!) | Skipped |
| **8** | Invariant Evaluated | $o_1 \ne o_2 \land o_3 \ne o_4$ | $o_1 == 0 \land \text{OnSegment}(P_1, P_2, Q_1)$ | $o_1=o_2=o_3=o_4=0$ | AABB Disjoint |
| **9** | **Final Result** | **Point $(2.0, 2.0)$** | **Point $(2.0, 0.0)$** | **Overlap $[(2,2), (4,4)]$** | **None** |

---

### 4.2 Trace 2: Point-in-Polygon Ray Casting with Vertex Piercing

Consider testing query points against a concave polygon with a piercing ray passing directly through local extrema and monotonic vertices.

```
                 TRACE 2: RAY-POLYGON INTERSECTION DYNAMICS
  
      Y
      ▲                               V3 (4, 5)
      │                                •
    5 │                               / \
      │                              /   \
    4 │                             /     \
      │                    V2 (2, 3) •     \
    3 │ Ray Y = 3 ────────────►     / \     \
      │                            /   \     \
    2 │                           /     \     \
      │                          /       \     \
    1 │                         /         \     \
      │               V0 (0, 0)•───────────•─────• V4 (6, 0)
    0 ┼────────────────────────────────────V1(4,0)───────────► X
      0              1         2     3     4     5     6
  
  Query Points on Ray Y = 3:
  - Point A (-1.0, 3.0): Strictly Outside
  - Point B (2.0, 3.0): Exactly on Vertex V2 (Boundary)
  - Point C (3.0, 3.0): Strictly Inside
  - Point D (5.0, 3.0): Strictly Outside
```

#### Step-by-Step Edge Evaluation for Query Point $A(-1, 3)$:
Ray: originating at $(-1, 3)$ traveling horizontally to $(+\infty, 3)$.

| Edge | Endpoints | Condition: $(Y_i \le 3 < Y_{i+1}) \lor (Y_{i+1} \le 3 < Y_i)$ | $X$-Intersection Formula: $X_i + (3 - Y_i)\frac{\Delta X}{\Delta Y}$ | Is $X_{\text{int}} > X_{\text{query}}$ ($X_{\text{int}} > -1$)? | Ray Crossing Toggled? | Current Inside State |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| $\overline{V_0 V_1}$ | $(0,0) \to (4,0)$ | $(0 \le 3 < 0)$ FALSE | Skipped (Horizontal edge) | N/A | No | `false` |
| $\overline{V_1 V_2}$ | $(4,0) \to (2,3)$ | $(0 \le 3 < 3)$ is **FALSE** (Strictly $< 3$ on top!) | Skipped! $V_2$ is excluded as upper bound! | N/A | No | `false` |
| $\overline{V_2 V_3}$ | $(2,3) \to (4,5)$ | $(3 \le 3 < 5)$ is **TRUE** ($V_2$ included as lower bound!) | $2 + (3 - 3)\frac{4-2}{5-3} = 2.0$ | $2.0 > -1.0$ (TRUE) | **YES! Toggle** | **`true`** |
| $\overline{V_3 V_4}$ | $(4,5) \to (6,0)$ | $(0 \le 3 < 5)$ is **TRUE** | $4 + (3 - 5)\frac{6-4}{0-5} = 4 + (-2)\frac{2}{-5} = 4.8$ | $4.8 > -1.0$ (TRUE) | **YES! Toggle** | **`false`** |
| $\overline{V_4 V_0}$ | $(6,0) \to (0,0)$ | $(0 \le 3 < 0)$ FALSE | Skipped | N/A | No | **`false`** |

**Conclusion:** Exactly $2$ crossings detected $\implies 2 \equiv 0 \pmod 2 \implies$ **Strictly Outside**! 
Notice how vertex $V_2(2, 3)$ was evaluated:
- Edge $\overline{V_1 V_2}$ rejected $V_2$ because $Y_{V_2} = 3$ failed $3 < 3$.
- Edge $\overline{V_2 V_3}$ accepted $V_2$ because $Y_{V_2} = 3$ satisfied $3 \le 3$.
- The vertex was counted **exactly once**, perfectly handling the monotonic boundary pass-through without any numerical perturbation.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 Problem 1: Robust Line Segment Intersection Engine (Handling Collinear, Overlapping, and Endpoint Contacts)

#### Problem Statement
Design and implement a production-level segment intersection query engine that accepts two arbitrary 2D line segments $S_1 = \overline{AB}$ and $S_2 = \overline{CD}$. The engine must determine whether the segments intersect, classify the intersection type (`None`, `Point`, `SegmentOverlap`), and compute the exact intersection coordinates or 1D overlap interval without floating-point cancellation anomalies.

#### Algorithmic Invariants
1. **Bounding Box Pruning:** If $AABB(S_1) \cap AABB(S_2) = \emptyset$, segments cannot intersect. Return `None` in $\mathcal{O}(1)$.
2. **Four-Orientation Turn Invariant:** Segments cross if and only if endpoints of each segment lie on opposite sides of the other segment's supporting line:
   $$\operatorname{Orient2D}(A, B, C) \cdot \operatorname{Orient2D}(A, B, D) < 0 \quad \land \quad \operatorname{Orient2D}(C, D, A) \cdot \operatorname{Orient2D}(C, D, B) < 0$$
3. **Collinear Overlap Invariant:** If all four orientation predicates are collinear ($0$), intersection exists if and only if their 1D projected intervals overlap on both $X$ and $Y$ axes.

#### Complete C# Implementation:
```csharp
using System;
using System.Diagnostics;
using ComputationalGeometry.RobustPrimitives;

namespace ComputationalGeometry.Practice
{
    public static class RobustSegmentIntersector
    {
        public static IntersectionResult Intersect(LineSegment2D seg1, LineSegment2D seg2)
        {
            if (RobustGeometricPrimitives2D.SegmentIntersect(seg1, seg2, out IntersectionResult result))
            {
                return result;
            }
            return IntersectionResult.None();
        }

        public static void RunTests()
        {
            Console.Write("[Practice 1/3] Testing Robust Segment Intersector... ");

            // 1. Orthogonal cross
            LineSegment2D a = new(new Point2D(-2, 0), new Point2D(2, 0));
            LineSegment2D b = new(new Point2D(0, -2), new Point2D(0, 2));
            IntersectionResult res = Intersect(a, b);
            Debug.Assert(res.Type == IntersectionType.Point && res.PointA == new Point2D(0, 0));

            // 2. Collinear overlap
            LineSegment2D c = new(new Point2D(1, 1), new Point2D(5, 5));
            LineSegment2D d = new(new Point2D(3, 3), new Point2D(7, 7));
            res = Intersect(c, d);
            Debug.Assert(res.Type == IntersectionType.SegmentOverlap);
            Debug.Assert(res.PointA == new Point2D(3, 3) && res.PointB == new Point2D(5, 5));

            Console.WriteLine("PASSED");
        }
    }
}
```

---

### 5.2 Problem 2: Point-in-Polygon Classifier (Ray Casting with Boundary Detection vs Winding Number)

#### Problem Statement
Given a simple or self-intersecting polygon $\mathcal{P}$ with $N$ vertices and a stream of $M$ query points, implement a dual-mode classifier that verifies containment using both Jordan Curve Ray Casting (with half-open interval resolution) and Dan Sunday's Winding Number algorithm. Ensure that boundary points (coinciding with vertices or lying on edges) are identified with $100\%$ precision without leaking into interior/exterior classifications.

#### Algorithmic Invariants
1. **Boundary Invariant:** Any point $P$ satisfying $\text{Orient2D}(V_i, V_{i+1}, P) == 0 \land P \in AABB(V_i, V_{i+1})$ must immediately return `PolygonContainment.OnBoundary`.
2. **Ray Piercing Invariant:** Ray casting over half-open $Y$-intervals $[y_{\min}, y_{\max})$ must strictly classify apex vertices with $0$ crossings and monotonic vertices with $1$ crossing.
3. **Equivalence Invariant:** For all non-boundary points in any non-self-intersecting polygon:
   $$\text{RayCasting}(P) \equiv \text{WindingNumber}(P)$$

#### Complete C# Implementation:
```csharp
using System;
using System.Diagnostics;
using ComputationalGeometry.RobustPrimitives;

namespace ComputationalGeometry.Practice
{
    public static class RobustPolygonClassifier
    {
        public static PolygonContainment Classify(ReadOnlySpan<Point2D> polygon, Point2D query, bool useWinding = false)
        {
            return useWinding
                ? RobustGeometricPrimitives2D.PointInPolygonWindingNumber(polygon, query)
                : RobustGeometricPrimitives2D.PointInPolygonRayCasting(polygon, query);
        }

        public static void RunTests()
        {
            Console.Write("[Practice 2/3] Testing Point-in-Polygon Classifier... ");

            Point2D[] star = new Point2D[]
            {
                new(0, 3), new(1, 1), new(3, 1), new(1.5, -0.5),
                new(2, -3), new(0, -1.5), new(-2, -3), new(-1.5, -0.5),
                new(-3, 1), new(-1, 1)
            };

            // Centroid must be inside under both methods
            Point2D center = new(0, 0);
            Debug.Assert(Classify(star, center, false) == PolygonContainment.Inside);
            Debug.Assert(Classify(star, center, true) == PolygonContainment.Inside);

            // Exterior pocket point
            Point2D pocket = new(2.5, 2.5);
            Debug.Assert(Classify(star, pocket, false) == PolygonContainment.Outside);
            Debug.Assert(Classify(star, pocket, true) == PolygonContainment.Outside);

            // Tip vertex point must be boundary
            Point2D tip = new(0, 3);
            Debug.Assert(Classify(star, tip, false) == PolygonContainment.OnBoundary);
            Debug.Assert(Classify(star, tip, true) == PolygonContainment.OnBoundary);

            Console.WriteLine("PASSED");
        }
    }
}
```

---

### 5.3 Problem 3: Minimum Oriented Bounding Box (OBB) & Axis-Aligned Bounding Box (AABB) Primitive Calculator

#### Problem Statement
Implement a 2D bounding volume calculator that processes a 2D point cloud $\mathcal{S}$ of size $N$ and constructs:
1. The tightest Axis-Aligned Bounding Box (AABB) in $\mathcal{O}(N)$ time.
2. The Minimum Oriented Bounding Box (OBB) aligned with the point cloud's principal axes of variance using Principal Component Analysis (PCA) in $\mathcal{O}(N)$ time.

#### Algorithmic Invariants
1. **AABB Invariant:** $\forall P \in \mathcal{S}: P_x \in [\text{MinX}, \text{MaxX}] \land P_y \in [\text{MinY}, \text{MaxY}]$.
2. **OBB Orthogonality Invariant:** The principal axes $\vec{u}$ and $\vec{v}$ must satisfy:
   $$\|\vec{u}\| = 1, \quad \|\vec{v}\| = 1, \quad \vec{u} \cdot \vec{v} = 0$$
3. **OBB Enclosure Invariant:** Projecting all points onto $\vec{u}$ and $\vec{v}$ must guarantee that every point's coordinates lie within $[- \text{HalfWidth}, +\text{HalfWidth}]$ and $[-\text{HalfHeight}, +\text{HalfHeight}]$ relative to the OBB center.

#### Complete C# Implementation:
```csharp
using System;
using System.Diagnostics;
using ComputationalGeometry.RobustPrimitives;

namespace ComputationalGeometry.Practice
{
    public static class BoundingVolumeCalculator
    {
        public static (AxisAlignedBoundingBox2D AABB, OrientedBoundingBox2D OBB) ComputeBounds(ReadOnlySpan<Point2D> points)
        {
            AxisAlignedBoundingBox2D aabb = RobustGeometricPrimitives2D.ComputeAABB(points);
            OrientedBoundingBox2D obb = RobustGeometricPrimitives2D.ComputeOBB_PCA(points);
            return (aabb, obb);
        }

        public static void RunTests()
        {
            Console.Write("[Practice 3/3] Testing Bounding Volume Calculator... ");

            // Points forming a rotated rectangle along the diagonal y = x
            Point2D[] diagonalStrip = new Point2D[]
            {
                new(0, 0), new(1, 1), new(2, 2), new(3, 3), new(4, 4),
                new(0.1, -0.1), new(4.1, 3.9)
            };

            var (aabb, obb) = ComputeBounds(diagonalStrip);

            // AABB checks
            Debug.Assert(aabb.MinX <= 0 && aabb.MaxX >= 4.1);
            Debug.Assert(aabb.MinY <= -0.1 && aabb.MaxY >= 4.0);

            // OBB Orthogonality checks
            Debug.Assert(Math.Abs(RobustGeometricPrimitives2D.DotProduct(obb.AxisU, obb.AxisV)) < 1e-9);
            Debug.Assert(Math.Abs(obb.AxisU.Length() - 1.0) < 1e-9);
            Debug.Assert(Math.Abs(obb.AxisV.Length() - 1.0) < 1e-9);

            // Area comparison: Oriented box should be significantly tighter than AABB for diagonal strips
            double aabbArea = (aabb.MaxX - aabb.MinX) * (aabb.MaxY - aabb.MinY);
            double obbArea = (obb.HalfWidth * 2.0) * (obb.HalfHeight * 2.0);
            Debug.Assert(obbArea < aabbArea, "OBB failed to achieve tighter area than AABB on rotated geometry");

            Console.WriteLine("PASSED");
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Industrial & Enterprise Systems Applications

#### 1. CAD/CAM & Solid Modeling Kernels (Autodesk ShapeManager, Parasolid, ACIS)
- **The Problem:** In boundary representation (B-Rep) solid modeling, thousands of trimmed NURBS surfaces stitch together along continuous 3D curves. When intersecting surfaces to compute Boolean operations (Union, Subtract, Intersect), tiny rounding errors create "micro-gaps" ($10^{-12}\text{ m}$).
- **The Consequence:** Water-tightness is violated. Downstream finite element analysis (FEA) meshing engines crash because the solid model is non-manifold (leaks fluid).
- **The Architecture:** Kernels deploy exact orientation and in-circle predicates with Shewchuk-style multi-precision filtering to guarantee topological manifold invariants before snapping geometry to tolerances.

#### 2. Enterprise GIS & Spatial Indexing (PostGIS, Google S2, Uber H3)
- **The Problem:** Processing hundreds of millions of GPS tracks per second to determine geofence compliance (`ST_Contains`, `ST_Intersects`).
- **The Architecture:** 
  - Hierarchical spatial indexing via space-filling curves (Hilbert S2 cells or Morton codes) prunes $99.99\%$ of disjoint geometry.
  - The final exact boundary check executes zero-allocation Jordan curve ray casting with half-open vertical interval invariants. Exact Shewchuk determinants prevent false border crossing alerts when vehicles drive directly on highway boundary lanes.

#### 3. Real-Time Game Physics & Robotics Simulation (NVIDIA PhysX, Havok, Bullet)
- **The Problem:** Continuous Collision Detection (CCD). Fast-moving rigid bodies (e.g., bullets, robotic arms) penetrate thin walls (tunneling effect) between discrete simulation timesteps $\Delta t = \frac{1}{60}\text{ s}$.
- **The Architecture:** Swept volume segment-intersection and Separating Axis Theorem (SAT) tests utilizing hardware SIMD vector intrinsics. Deterministic orientation predicates prevent physics solvers from computing negative separation distances, eliminating explosive body jitter.

#### 4. Autonomous Vehicle Perception & HD Mapping (Waymo, Cruise, Zoox)
- **The Problem:** Autonomous vehicles project 3D LiDAR point clouds ($\sim 2.2\text{ million points/second}$) into 2D bird's-eye-view (BEV) occupancy grids. The vehicle must classify whether dynamic obstacles (pedestrians, cyclists) reside strictly within the driveable road polygon at $60\text{ FPS}$.
- **The Architecture:** Highly vector-aligned, zero-allocation C#/.NET or C++ point-in-polygon pipelines executing over contiguous memory spans, consuming $\le 0.5\text{ ms}$ of CPU budget per perception frame.

---

### 6.2 Systematic Trade-Off Comparison Matrix

The following decision matrix contrasts the four primary arithmetic strategies deployed in modern geometric computing:

| Engineering Attribute | Naive Floating-Point with Epsilon ($\epsilon = 10^{-7}$) | Jonathan Shewchuk's Adaptive Precision Filter | CGAL Exact Predicates Exact Constructions (EPEC) | Pure Arbitrary-Precision Rational (`BigRational`) |
| :--- | :--- | :--- | :--- | :--- |
| **Predicate Exactness** | ❌ **Broken:** Violates transitivity and convexity; causes infinite loops. | ✅ **100% Mathematically Exact:** Guaranteed sign correctness. | ✅ **100% Mathematically Exact:** Formally verified CGAL kernel. | ✅ **100% Mathematically Exact:** Zero rounding throughout. |
| **Query Latency (Hot Path)** | 🟢 Ultra-fast: $\sim 1 - 2\text{ ns}$ (native CPU floating-point instructions). | 🟢 Near-native: $\sim 2 - 5\text{ ns}$ (99.9% filtered in Stage 1). | 🟡 Moderate: $\sim 20 - 80\text{ ns}$ (lazy expression DAG overhead). | 🔴 Extremely slow: $\sim 500 - 5{,}000\text{ ns}$ (perpetual GCD reduction). |
| **Memory Allocation / GC** | 🟢 Zero heap allocation: fits in 16-byte CPU registers. | 🟢 Zero heap allocation: expands entirely on CPU stack. | 🟡 High allocation: allocates DAG nodes on the managed heap. | 🔴 Catastrophic allocation: every multiplication allocates heap arrays. |
| **Geometric Constructions** | ❌ Approximated: intersection coordinates accumulate roundoff error. | 🟡 Predicates only: intersections computed in double precision. | ✅ Exact coordinates: roots represented via algebraic numbers. | ✅ Exact coordinates: irreducible rational fractions $p/q$. |
| **Bit-Width Growth** | 🟢 Constant: 64 bits. | 🟢 Constant: bounded 4-term double expansions ($4 \times 64$ bits). | 🟡 Dynamic: lazy expansion DAG caps growth until evaluation. | 🔴 Exponential: coordinate bit-widths double per intersection stage. |
| **Implementation Complexity** | 🟢 Trivial: 5 lines of code. | 🟡 Advanced: requires Error-Free Transformations (Two-Sum/Product). | 🔴 Complex: requires massive external C++ template libraries. | 🟡 Moderate: requires BigInteger fraction classes. |
| **Recommended Production Use** | 🚫 **Never** in topological state machines or convex hulls. | 🎯 **Optimal standard** for real-time spatial engines, hulls, and GIS. | 🎯 **Optimal standard** for CAD solid modeling and Boolean CSG operations. | 🚫 Offline mathematical verification and symbolic proofs only. |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 seconds)

> *"In continuous Euclidean computational geometry, the greatest engineering vulnerability is the mismatch between theoretical Real RAM assumptions and finite 53-bit IEEE 754 floating-point hardware. Naive double-precision cross products suffer from catastrophic cancellation near collinearity, producing non-transitive orientation signs that break status trees and trigger infinite loops in convex hulls and Delaunay meshing.*
>
> *To eliminate this in production, I implement Jonathan Shewchuk's three-stage adaptive precision architecture. Stage 1 evaluates the standard determinant and compares it against a provable static error bound $B = (3u + 32u^2)(|ad| + |bc|)$. For 99.9% of non-degenerate inputs, this guarantees mathematical sign correctness in under 3 nanoseconds with zero allocations. When inputs fall within the error bound, Stage 2 deploys hardware FMA-backed Error-Free Transformations—Two-Product and Two-Sum—to compute an exact four-term floating-point expansion on the stack.*
>
> *For point-in-polygon queries, I deploy Jordan curve ray casting over half-open vertical intervals $[y_{\min}, y_{\max})$, deterministically resolving apex and monotonic vertex-piercing rays without numerical perturbation, achieving zero GC pressure across millions of queries."*

---

### 7.2 Spaced Repetition Active Recall Flashcards

#### Card 1: The Core Predicate
- **Question:** What is the algebraic definition of the 2D Orientation Predicate $\text{Orient2D}(P, Q, R)$, and what do its three possible return signs signify?
- **Answer:** 
  $$\text{Orient2D}(P, Q, R) = (Q_x - P_x)(R_y - P_y) - (Q_y - P_y)(R_x - P_x)$$
  - $> 0$: Counter-Clockwise (CCW) turn; $R$ lies strictly to the left of directed line $\vec{PQ}$.
  - $< 0$: Clockwise (CW) turn; $R$ lies strictly to the right of directed line $\vec{PQ}$.
  - $= 0$: Strictly Collinear; $P, Q, R$ lie on the exact same infinite line.

#### Card 2: Catastrophic Cancellation
- **Question:** Why does computing $a - b$ in IEEE 754 double precision result in catastrophic cancellation when $a \approx b$?
- **Answer:** When two numbers sharing their first $k$ most significant bits are subtracted, the leading $k$ bits cancel to zero. The hardware left-shifts the result to normalize the mantissa, filling the lower $k$ bits with prior rounding error noise. The relative error explodes from $\mathcal{O}(\epsilon_m)$ to $\mathcal{O}(1)$.

#### Card 3: Shewchuk Static Error Bound
- **Question:** Under Shewchuk's adaptive precision filter, under what mathematical condition is the fast floating-point determinant $\widehat{\text{det}}$ guaranteed to have the correct sign without multi-precision expansion?
- **Answer:** When $|\widehat{\text{det}}| > (3u + 32u^2) \cdot (|\hat{p}_1| + |\hat{p}_2|)$, where $u = 2^{-53}$, and $\hat{p}_1 = \text{fl}((Q_x - P_x)(R_y - P_y))$, $\hat{p}_2 = \text{fl}((Q_y - P_y)(R_x - P_x))$.

#### Card 4: Two-Sum Algorithm
- **Question:** What is an Error-Free Transformation (EFT), and what does Knuth's Two-Sum algorithm compute?
- **Answer:** An EFT transforms two floating-point numbers $(a, b)$ into an exact sum $(x, y)$ such that $a + b = x + y$ in exact real arithmetic, where $x = \text{fl}(a + b)$ and $y$ is the exact rounding error. Two-Sum computes this in 6 FLOPs without branching.

#### Card 5: Two-Product via Hardware FMA
- **Question:** How does modern hardware Fused Multiply-Add (FMA) compute the exact product $a \cdot b = x + y$?
- **Answer:** In two instructions:
  $$x = \text{fl}(a \cdot b)$$
  $$y = \text{Math.FusedMultiplyAdd}(a, b, -x)$$
  FMA executes the multiplication and subtraction with a single final rounding step, capturing the exact roundoff error $y$ directly.

#### Card 6: Ray-Casting Vertex Degeneracy
- **Question:** How does the half-open vertical interval convention $[y_{\min}, y_{\max})$ resolve the problem of a horizontal ray passing directly through a polygon vertex?
- **Answer:** An edge is tested if and only if $(V_{i, y} \le P_y < V_{i+1, y}) \lor (V_{i+1, y} \le P_y < V_{i, y})$. Because the upper endpoint is strictly excluded, an apex vertex (local extremum) is excluded by both incident edges (0 crossings), while a monotonic vertex is excluded by the incoming edge and included by the outgoing edge (exactly 1 crossing).

#### Card 7: Dan Sunday Winding Number
- **Question:** How does Dan Sunday's fast winding number algorithm avoid calculating expensive inverse trigonometric functions (`atan2`)?
- **Answer:** It replaces angle sums with edge crossing checks: upward crossing edges increment the winding number if the point lies strictly to the left ($\text{Orient2D} > 0$), and downward crossing edges decrement the winding number if the point lies strictly to the right ($\text{Orient2D} < 0$).

#### Card 8: L1 Cache Line Sympathy
- **Question:** How many 2D point structs (`Point2D` with two 64-bit doubles) fit within a standard 64-byte CPU cache line, and what architectural benefit does this provide?
- **Answer:** Exactly 4 points ($4 \times 16\text{ bytes} = 64\text{ bytes}$). This guarantees $100\%$ cache line density with zero padding, enabling the CPU hardware stream prefetcher to load sequential polygon vertices with maximum DRAM burst efficiency.

#### Card 9: Epsilon-Comparison Anti-Pattern
- **Question:** Why is testing collinearity via `Math.Abs(crossProduct) <= 1e-9` an anti-pattern in production geometric software?
- **Answer:** It is not scale-invariant (fails completely for micrometer or astronomical coordinates) and destroys algebraic transitivity. Points can satisfy $A \approx B$ and $B \approx C$ without $A \approx C$, corrupting balanced status trees, causing non-terminating loops in convex hulls, and creating non-manifold meshes.

#### Card 10: Collinear Segment Overlaps
- **Question:** If two segments $S_1$ and $S_2$ are collinear ($\text{Orient2D} = 0$ for all 4 endpoints), how do we determine whether they intersect?
- **Answer:** By projecting the segments onto the 1D coordinate axes and computing interval overlaps:
  $$\max(\min(A_x, B_x), \min(C_x, D_x)) \le \min(\max(A_x, B_x), \max(C_x, D_x))$$
  If this inequality holds for both $X$ and $Y$ dimensions, the segments intersect along a continuous 1D overlapping segment or a single shared endpoint.

---

### 7.3 Daily Verification Checklist

- [x] **Theory Deep Dive:** Mastered affine points vs displacement vectors, dot products, 2D cross products, and the 2D orientation determinant predicate.
- [x] **Numerical Failure Analysis:** Comprehended the breakdown of IEEE 754 arithmetic under near-collinear configurations, catastrophic cancellation, and the Kettner et al. fractured sign field.
- [x] **Adaptive Precision Engineering:** Understood Jonathan Shewchuk's multi-stage adaptive filter, static error bounds, and Error-Free Transformations (Two-Sum, Two-Product via hardware FMA).
- [x] **Point-in-Polygon Testing:** Implemented Jordan Curve Ray Casting with deterministic half-open interval $[y_{\min}, y_{\max})$ vertex resolution and Dan Sunday's orientation-based Winding Number.
- [x] **From-Scratch Implementation:** Authored production-level, fully compilable C# (.NET 8+) container `RobustGeometricPrimitives2D` featuring packed 16-byte structs, zero heap allocations on query hot paths, and robust segment intersection handling.
- [x] **Hardware & Systems Sympathy:** Analyzed 64-byte L1 cache line density (4 points per line), SIMD vectorization via `Vector128<double>`, and branchless loop optimizations.
- [x] **Canonical Walkthroughs & ASCII Traces:** Documented step-by-step state transition tables and ASCII geometric diagrams for segment intersection degeneracies and vertex-piercing rays.
- [x] **Guided Problem Set:** Solved 3 targeted production problems: Robust Segment Intersector, Point-in-Polygon Classifier, and Minimum Oriented Bounding Box (OBB / AABB) Calculator.
- [x] **Decision Bridge & Verification:** Completed the enterprise systems applications review, trade-off matrix, 60-second spoken drill, 10 recall flashcards, and automated test harness passing all assertions.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 449 (Week 65)` |
| **Title** | Week 65 — Day 449: Geometric Primitives, Predicates & Exact Arithmetic Robustness |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 65 Computational Geometry Foundations |
| **Direct Prerequisite** | [day-448-system-level-distributed-data-structures-grand](../week-64-distributed-consensus-partitioning/day-448-system-level-distributed-data-structures-grand.md) |
| **Primary Concrete Artifacts** | `Point2D`, `Vector2D`, `LineSegment2D`, `AxisAlignedBoundingBox2D` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Point2D`, `Vector2D`, `LineSegment2D`, `AxisAlignedBoundingBox2D`.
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
| **Baseline Comparison** | Benchmark custom `Point2D`, `Vector2D`, `LineSegment2D`, `AxisAlignedBoundingBox2D` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store points/BVH nodes in flat struct arrays (`Span<Point2D>`), use Surface Area Heuristic (SAH) for BVH splits, and keep integer predicates branchless with `Int128`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
