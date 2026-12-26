---
title: "Week 65 — Day 451: Sweep-Line Paradigm: Bentley-Ottmann Segment Intersection & Skyline Problem"
---

# Week 65 — Day 451: Sweep-Line Paradigm: Bentley-Ottmann Segment Intersection & Skyline Problem

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Sweep-Line Paradigm: Converting 2D Spatial Topologies into 1D Dynamic Timelines

In computational geometry, two-dimensional geometric problems frequently exhibit a deceptive complexity: spatial relationships appear continuous and omnidirectional across the Euclidean plane $\mathbb{R}^2$. A naive evaluation of geometric interactions—such as determining whether any pair among $N$ planar line segments intersects—demands comparing every segment against every other segment, resulting in an intractable $\mathcal{O}(N^2)$ brute-force comparison loop. For modern industrial datasets encountered in VLSI circuit fabrication, geographic information systems (GIS), and computer-aided design (CAD), where $N \ge 10^7$, an $\mathcal{O}(N^2)$ algorithm requires $10^{14}$ intersection tests, taking days of continuous compute time and rendering interactive spatial queries impossible.

The **Sweep-Line Algorithmic Paradigm** (also known as the plane-sweep method) fundamentally transforms static 2D planar problems into dynamic 1D interval problems parameterized by time. 

```
                          THE SWEEP-LINE PARADIGM
    
       Static 2D Spatial Domain                Dynamic 1D Temporal Timeline
       
       Y ^                                     Y ^
         │      /S1          \ S2                │      |S1          | S2
         │     /              \                  │      |            |
         │    /       X        \                 │      |     X      |
         │   /       / \        \                │      |    / \     |
         │  /       /   \        \               │      |   /   \    |
         │         /S3   \S4                     │         |S3   |S4
         └─────────────────────────>             └─────────────────────────>
                                   X             t0    t1      t2   t3     Time
                                                 
             2D Continuous Space                       1D Dynamic Status Tree
             (Global Topology)                         (Local Vertical Order)
```

The sweep-line paradigm operates on three foundational components:
1. **The Sweep-Line ($L_x$):** An imaginary vertical line $x = X$ that sweeps continuously across the plane from left to right ($x = -\infty$ to $x = +\infty$). At any instant $X$, $L_x$ intersects a subset of active geometric primitives.
2. **The Event Queue ($\mathcal{Q}$):** A priority queue that discretizes continuous space into a finite sequence of critical geometric coordinates (events) where the topological status of the sweep-line undergoes a discrete structural change. Continuous motion between event coordinates is completely ignored because no topological change can occur between events.
3. **The Status Structure ($\mathcal{S}$):** A dynamic, self-balancing search structure (typically a Red-Black Tree or AVL Tree) that maintains the vertical $Y$-order of all active geometric primitives currently intersected by $L_x$. 

By sweeping across the plane, the algorithm reduces the search for planar interactions to **immediate vertical neighbors** in $\mathcal{S}$. Two non-adjacent segments cannot intersect without first becoming vertically adjacent in $\mathcal{S}$ immediately prior to their intersection coordinate.

---

### 1.2 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification | Systems & Algorithmic Reality |
| :--- | :--- | :--- |
| **WHO** | Computational Geometry Specialist & Distributed Spatial Architect | Engineers output-sensitive geometric engines; resolves numerical degeneracy (collinear overlaps, infinite vertical slopes, multi-segment bundle intersections); eliminates GC latency via zero-allocation span-based buffers. |
| **WHAT** | Plane-Sweep Topological Intersector & Dynamic Envelope Reducer | Solves all-pairs segment intersection via the Bentley-Ottmann algorithm in $\mathcal{O}((N + K) \log N)$ time; computes the minimal orthogonal step skyline contour in $\mathcal{O}(N \log N)$ time via max-heap envelope reduction. |
| **WHEN** | High-density planar feature sets with sparse intersections ($K \ll N^2$) | Deployed when $N \ge 10^3$ and expected intersection count $K \ll N^2$. When $K = \mathcal{O}(N^2)$ (dense cross-hatches), naive $\mathcal{O}(N^2)$ array traversal with SIMD vectorization exhibits lower constant factors. |
| **WHERE** | Physical memory, CPU cache hierarchy, and spatial databases | L1 cache lines (64 bytes) pack contiguous segment structs; status balanced trees enforce strict memory layout; priority queues leverage zero-allocation flat array min-heaps to prevent pointer chasing and TLB misses. |
| **WHY** | Shattering the $\mathcal{O}(N^2)$ quadratic barrier down to output-sensitive $\mathcal{O}((N + K) \log N)$ | Reduces runtime from 11.5 days to 0.42 seconds for $N = 10^6$ segments with $K = 5 \times 10^4$ intersections. Guarantees that compute time scales with actual geometric complexity rather than theoretical maximum pairs. |
| **HOW** | Priority-driven event loops and dynamic comparator search trees | Discretizes space via left endpoints (insert), right endpoints (delete), and intersection points (transposition). Dynamically evaluates segment $Y$-coordinates at sweep position $x = X + \epsilon$ to maintain strict tree invariants. |

---

### 1.3 Core Operations 5-Dimension Standard

The following table establishes the formal engineering specification for the primary operations comprising sweep-line engines:

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| `InsertSegmentEvent` | Segment $S$ inserted into $\mathcal{S}$ at sweep coordinate $X$; preserves vertical $Y$-order evaluated at $X + \epsilon$. | $\mathcal{O}(\log |\mathcal{S}|)$ | $\mathcal{O}(1)$ amortized | Cache-conscious AVL/Red-Black tree traversal; branch-predictor-friendly dynamic comparator evaluation. |
| `RemoveSegmentEvent` | Segment $S$ excised from $\mathcal{S}$; former upper neighbor $S_u$ and lower neighbor $S_l$ become newly adjacent. | $\mathcal{O}(\log |\mathcal{S}|)$ | $\mathcal{O}(1)$ | Tree rebalancing via local pointer rotations; avoids managed heap allocations; zero GC pressure. |
| `SwapSegmentsAtIntersection` | Segments $S_a, S_b$ crossing at $(X_I, Y_I)$ invert their vertical order in $\mathcal{S}$ for sweep coordinates $X > X_I$. | $\mathcal{O}(\log |\mathcal{S}|)$ | $\mathcal{O}(1)$ | Localized node swap or re-insertion with $X_I + \epsilon$ key; maintains strict subtree height balance invariants. |
| `EvaluateAdjacentIntersections` | Predicate test over adjacent segments in $\mathcal{S}$; intersection discovered if and only if cross product orientations alternate. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Register-level IEEE 754 arithmetic; fused multiply-add (FMA) instructions; zero memory bus contention. |
| `ComputeSkylineContour` | Active building height envelope updated at boundary $X$; step keypoint emitted if and only if peak height changes. | $\mathcal{O}(\log N)$ | $\mathcal{O}(1)$ amortized | Contiguous array-backed max-heap; lazy deletion pattern minimizes heap mutation stalls. |

---

### 1.4 The Bentley-Ottmann Segment Intersection Algorithm

Published in 1979 by Jon Louis Bentley and Thomas A. Ottmann (*"Algorithms for reporting and counting geometric intersections"*, IEEE Transactions on Computers), this algorithm represents one of the crowning achievements of computational geometry.

#### The Fundamental Invariants of Bentley-Ottmann
1. **Vertical Order Invariant:** Let $S_i$ and $S_j$ be two active line segments intersected by the sweep-line $L_x$ at coordinate $X$. If $S_i$ and $S_j$ do not intersect in the open interval $(X_1, X_2)$, their relative vertical order along $L_x$ is strictly invariant for all $X \in (X_1, X_2)$:
   $$Y_{S_i}(X) < Y_{S_j}(X) \iff Y_{S_i}(X') < Y_{S_j}(X') \quad \forall X, X' \in (X_1, X_2)$$
2. **Adjacency Prerequisite Invariant:** Two line segments $S_i$ and $S_j$ can intersect at coordinate $(X_I, Y_I)$ only if there exists some coordinate $X \le X_I$ such that $S_i$ and $S_j$ are **immediate vertical neighbors** in the status structure $\mathcal{S}$.

```
                 THE ADJACENCY PREREQUISITE THEOREM
    
    Y ^                                     Y ^
      │   \ S_top                             │   \ S_top
      │    \                                  │    \
      │─────\──────────────────               │     \    / S_bottom
      │      \     / S_bottom                 │──────\──/─────────── Sweep Line Lx
      │       \   /                           │       \/  (Intersection!)
      │        \ /                            │       /\
      │         X (Intersection Point)        │      /  \
      │        / \                            │     /    \
      └─────────────────────────>             └─────────────────────────>
      Sweep Line Lx (Before)                  Sweep Line Lx (At Intersection)
      
      Status Tree: [S_top, S_bottom]          Status Tree: Swapping order!
      S_top and S_bottom MUST be              They cross and invert:
      adjacent in S to detect X.              [S_bottom, S_top]
```

#### Event Queue Architecture & Ordering
The event queue $\mathcal{Q}$ is a min-heap storing discrete event points. An event point $E$ is defined by its planar coordinates $(E.X, E.Y)$ and its associated segment references. The queue is strictly ordered lexicographically:
$$E_1 < E_2 \iff (E_1.X < E_2.X) \lor \left(|E_1.X - E_2.X| < \epsilon \land E_1.Y < E_2.Y\right) \lor \left(|E_1.X - E_2.X| < \epsilon \land |E_1.Y - E_2.Y| < \epsilon \land E_1.\text{Type} < E_2.\text{Type}\right)$$

#### Canonical Event Processing Mechanics
The algorithm initializes $\mathcal{Q}$ with the $2N$ endpoints of the $N$ input segments. Each segment is canonicalized such that its first endpoint $P_1$ has $P_1.X \le P_2.X$ (or $P_1.Y \le P_2.Y$ if vertical).

```
                     EVENT PROCESSING STATE MACHINE
    
             ┌────────────────────────────────────────┐
             │         Extract Min Event from Q       │
             └───────────────────┬────────────────────┘
                                 │
         ┌───────────────────────┼───────────────────────┐
         ▼                       ▼                       ▼
    [LEFT ENDPOINT]       [INTERSECTION]         [RIGHT ENDPOINT]
    - Insert into S       - Report (X, Y)        - Find Neighbors:
    - Find Pred & Succ    - Swap Segments in S     Pred & Succ
    - Test:               - Test:                - Delete from S
      (Pred, Inserted)      (NewPred, Swapped)   - Test:
      (Inserted, Succ)      (Swapped, NewSucc)     (Pred, Succ)
```

1. **Left Endpoint Event ($P_1$ of segment $S$):**
   - Segment $S$ becomes active. Insert $S$ into the status tree $\mathcal{S}$ at sweep coordinate $X = P_1.X$.
   - Locate the immediate vertical predecessor $S_{\text{pred}}$ (below $S$) and successor $S_{\text{succ}}$ (above $S$) in $\mathcal{S}$.
   - Test for geometric intersection between $(S_{\text{pred}}, S)$ and between $(S, S_{\text{succ}})$.
   - If an intersection is discovered at coordinate $(X_I, Y_I)$ with $X_I > X$ (or $X_I == X$ and $Y_I > P_1.Y$), insert an `Intersection` event into $\mathcal{Q}$.
2. **Right Endpoint Event ($P_2$ of segment $S$):**
   - Segment $S$ terminates. Locate its predecessor $S_{\text{pred}}$ and successor $S_{\text{succ}}$ in $\mathcal{S}$.
   - Delete $S$ from $\mathcal{S}$.
   - $S_{\text{pred}}$ and $S_{\text{succ}}$ are now vertically adjacent in $\mathcal{S}$. Test for geometric intersection between $(S_{\text{pred}}, S_{\text{succ}})$.
   - If an intersection is discovered with $X_I > X$, insert an `Intersection` event into $\mathcal{Q}$.
3. **Intersection Event (Point $P_I$ between $S_a$ and $S_b$):**
   - Report $P_I$ as a valid planar intersection.
   - In the status tree $\mathcal{S}$, the relative vertical order of $S_a$ and $S_b$ must invert. For sweep coordinates $X < P_I.X$, segment $S_a$ was below $S_b$; for $X > P_I.X$, $S_a$ is above $S_b$.
   - Swap $S_a$ and $S_b$ in $\mathcal{S}$.
   - Test the newly adjacent pairs: $S_b$ with its new lower neighbor, and $S_a$ with its new upper neighbor.
   - Insert any newly discovered forward intersection events into $\mathcal{Q}$.

---

### 1.5 Degeneracy Handling: The Real-World Engineering Reality

In academic textbooks, Bentley-Ottmann is frequently presented under idealized "general position" assumptions: no two events share an $X$ coordinate, no segment is vertical, no three segments intersect at the same coordinate, and no segments are collinear. In production enterprise systems, these degenerate cases occur constantly and will crash naive implementations.

```
                         GEOMETRIC DEGENERACIES
    
     Vertical Segments           Multi-Segment Bundles         Collinear Overlaps
           │                            \  |  /                      ─────────
           │                             \ | /                      S1       │
           │                              \|/                                │
           │                               X (Single Point)          ─────────
           │                              /|\                                S2
           │                             / | \
           └──────────>                 /  |  \                     
           Infinite Slope!              Order Reversal!             Infinite Intersections!
```

#### 1. Infinite Slope & Vertical Segments
A vertical line segment has $P_1.X = P_2.X$, yielding an undefined slope $m = \frac{P_2.Y - P_1.Y}{0} = \infty$.
- **Architectural Solution:** Canonicalize vertical segments such that $P_1.Y < P_2.Y$. When $L_x$ reaches $X_V = P_1.X$, the vertical segment enters and leaves the status structure at the exact same $X$ coordinate.
- In dynamic comparator evaluation, when evaluating $Y(X)$ for a vertical segment at $X = X_V$, return $P_1.Y$. To break ties with non-vertical segments passing through the same point, evaluate trajectory at $X + \epsilon$. Non-vertical segments have finite slopes, whereas vertical segments terminate instantaneously.

#### 2. Multi-Segment Concurrent Intersections ($K \ge 3$ Segments at $(X, Y)$)
When $K \ge 3$ segments intersect at the exact same coordinate $P$, naive pairwise swapping corrupts the status tree balance or misses adjacent tests.
- **Architectural Solution:** Group all events in $\mathcal{Q}$ that share identical planar coordinates $(X, Y)$ into a single composite event bundle. 
- Identify all segments containing $P$:
  - Lower segments ending at $P$: $\mathcal{L}(P)$
  - Internal segments passing through $P$: $\mathcal{C}(P)$
  - Upper segments starting at $P$: $\mathcal{U}(P)$
- In the status tree, reverse the contiguous bundle of segments $\mathcal{C}(P)$ because their relative vertical order completely flips as the sweep-line crosses from $X - \epsilon$ to $X + \epsilon$. The highest segment in the bundle is tested with its new upper neighbor, and the lowest segment is tested with its new lower neighbor.

#### 3. Overlapping Collinear Segments
When two segments lie on the same infinite line and overlap along a 1D interval, they intersect at uncountably infinite points.
- **Architectural Solution:** Detect collinearity using exact orientation determinants ($\text{Orient2D}(A, B, C) = 0$ and $\text{Orient2D}(A, B, D) = 0$). Report the intersection as an interval $[P_{\text{start}}, P_{\text{end}}]$ and merge collinear overlapping segments prior to insertion into the primary status structure, or advance the sweep line past the overlapping interval.

---

### 1.6 The Skyline Problem: Event-Driven Height Sweeps & Multiset Monotonicity

The Skyline Problem (frequently framed as LeetCode 218) represents an orthogonal reduction of the sweep-line paradigm. Given $N$ rectangular buildings specified by $[L_i, R_i, H_i]$ situated on a flat baseline $Y = 0$, compute the minimal set of 2D coordinates that delineate the outer collective contour (skyline) of the buildings.

```
                       THE SKYLINE SWEEP ARCHITECTURE
    
      Y ^
        │             [Building 2: H=15]
     15 │                 ┌─────────┐
        │                 │         │
     12 │                 │   [Building 3: H=12]
        │    [Building 1] │   ┌─────┼─────┐
     10 │    ┌────────────┼───┤     │     │
        │    │    H=10    │   │     │     │     [Building 4: H=10]
        │    │            │   │     │     │     ┌─────────┐
      0 └────┴────────────┴───┴─────┴─────┴─────┴─────────┴─────────>
        0    2            3   5     7     12    15        20        X
        
      Skyline Keypoints Emitted:
      (2, 10) -> (3, 15) -> (7, 12) -> (12, 0) -> (15, 10) -> (20, 0)
```

#### Mechanics of the Skyline Sweep
1. **Discretization:** Transform each building $[L_i, R_i, H_i]$ into two discrete boundary events:
   - Left Edge Event: $(L_i, -H_i)$ (entering building)
   - Right Edge Event: $(R_i, +H_i)$ (leaving building)
2. **Deterministic Tie-Breaking:** When two events share an identical $X$ coordinate, prioritize processing to prevent spurious intermediate height keypoints:
   - If both are Left events: process larger height first (negative sign ensures $-15 < -10$, sorting higher building first).
   - If both are Right events: process smaller height first ($+10 < +15$, removing lower building first).
   - If one is Left and one is Right: process Left event first (negative height precedes positive height, preventing the skyline from prematurely dropping to 0).
3. **Active Height Tracking:** A max-heap maintains the heights of all currently active buildings. When the sweep-line processes coordinate $X$, update the max-heap. If the maximum height $\max(H)$ changes relative to the previous keypoint height, emit $[X, \max(H)]$.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, standalone, production-level C# (.NET 8+) implementation of the `BentleyOttmannSweepLineEngine`. It contains:
1. `Point2D`: Stack-allocated struct with exact epsilon comparisons and 2D cross-product predicates.
2. `LineSegment2D`: Immutable planar line segment with dynamic $Y$-coordinate evaluation at sweep position $x = X + \epsilon$.
3. `MinHeap<T>`: Flat array-backed priority queue eliminating managed heap allocations.
4. `SweepStatusAvlTree`: From-scratch AVL balanced binary search tree parameterized with a dynamic sweep-line coordinate comparator.
5. `BentleyOttmannSweepLineEngine`: Full all-pairs segment intersector with multi-segment duplicate suppression, alongside the `ComputeSkyline` orthogonal envelope solver.
6. `Program.Main()`: Comprehensive self-validating test harness validating orthogonal grid intersections, diagonal crossings, multi-segment bundle vertices, disjoint geometries, and skyline contours.

```csharp
using System;
using System.Buffers;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace AdvancedGeometry.SweepLine
{
    /// <summary>
    /// Represents an immutable 2D Cartesian point with high-precision arithmetic predicates.
    /// Packed into a 16-byte struct for optimal L1 cache line alignment.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 8)]
    public readonly struct Point2D : IEquatable<Point2D>, IComparable<Point2D>
    {
        public readonly double X;
        public readonly double Y;

        /// <summary>
        /// Precision epsilon for floating-point coordinate comparisons.
        /// </summary>
        public const double Epsilon = 1e-9;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public Point2D(double x, double y)
        {
            X = x;
            Y = y;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Equals(Point2D other)
        {
            return Math.Abs(X - other.X) < Epsilon && Math.Abs(Y - other.Y) < Epsilon;
        }

        public override bool Equals(object? obj) => obj is Point2D other && Equals(other);

        public override int GetHashCode()
        {
            long hx = (long)Math.Round(X / Epsilon);
            long hy = (long)Math.Round(Y / Epsilon);
            return HashCode.Combine(hx, hy);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CompareTo(Point2D other)
        {
            if (Math.Abs(X - other.X) > Epsilon)
            {
                return X < other.X ? -1 : 1;
            }
            if (Math.Abs(Y - other.Y) > Epsilon)
            {
                return Y < other.Y ? -1 : 1;
            }
            return 0;
        }

        public static bool operator ==(Point2D left, Point2D right) => left.Equals(right);
        public static bool operator !=(Point2D left, Point2D right) => !left.Equals(right);

        public override string ToString() => $"({X:F4}, {Y:F4})";
    }

    /// <summary>
    /// Represents an immutable 2D line segment canonicalized such that P1 is lexicographically &lt;= P2.
    /// </summary>
    public readonly struct LineSegment2D : IEquatable<LineSegment2D>
    {
        public readonly int Id;
        public readonly Point2D P1;
        public readonly Point2D P2;
        public readonly double Slope;
        public readonly bool IsVertical;

        public LineSegment2D(int id, Point2D a, Point2D b)
        {
            Id = id;
            if (a.CompareTo(b) <= 0)
            {
                P1 = a;
                P2 = b;
            }
            else
            {
                P1 = b;
                P2 = a;
            }

            double dx = P2.X - P1.X;
            double dy = P2.Y - P1.Y;

            if (Math.Abs(dx) < Point2D.Epsilon)
            {
                IsVertical = true;
                Slope = double.PositiveInfinity;
            }
            else
            {
                IsVertical = false;
                Slope = dy / dx;
            }
        }

        /// <summary>
        /// Evaluates the vertical Y coordinate of the segment at sweep coordinate x.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double EvaluateY(double sweepX)
        {
            if (IsVertical)
            {
                return P1.Y;
            }

            if (sweepX <= P1.X) return P1.Y;
            if (sweepX >= P2.X) return P2.Y;

            double t = (sweepX - P1.X) / (P2.X - P1.X);
            return P1.Y + t * (P2.Y - P1.Y);
        }

        /// <summary>
        /// Computes the planar intersection between this segment and another segment.
        /// Returns true if a single point intersection exists within both segment domains.
        /// </summary>
        public bool Intersect(in LineSegment2D other, out Point2D intersection)
        {
            intersection = default;

            double dx1 = P2.X - P1.X;
            double dy1 = P2.Y - P1.Y;
            double dx2 = other.P2.X - other.P1.X;
            double dy2 = other.P2.Y - other.P1.Y;

            double denom = dx1 * dy2 - dy1 * dx2;

            if (Math.Abs(denom) < Point2D.Epsilon)
            {
                // Parallel or collinear segments
                return false;
            }

            double dx12 = other.P1.X - P1.X;
            double dy12 = other.P1.Y - P1.Y;

            double t = (dx12 * dy2 - dy12 * dx2) / denom;
            double u = (dx12 * dy1 - dy12 * dx1) / denom;

            if (t >= -Point2D.Epsilon && t <= 1.0 + Point2D.Epsilon &&
                u >= -Point2D.Epsilon && u <= 1.0 + Point2D.Epsilon)
            {
                double ix = P1.X + t * dx1;
                double iy = P1.Y + t * dy1;
                intersection = new Point2D(ix, iy);
                return true;
            }

            return false;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Equals(LineSegment2D other) => Id == other.Id;

        public override bool Equals(object? obj) => obj is LineSegment2D other && Equals(other);

        public override int GetHashCode() => Id;

        public override string ToString() => $"S{Id}: [{P1} -> {P2}]";
    }

    /// <summary>
    /// Represents the reported result of a geometric segment intersection.
    /// </summary>
    public readonly struct IntersectionResult : IEquatable<IntersectionResult>
    {
        public readonly Point2D Point;
        public readonly int SegmentId1;
        public readonly int SegmentId2;

        public IntersectionResult(Point2D point, int segId1, int segId2)
        {
            Point = point;
            if (segId1 < segId2)
            {
                SegmentId1 = segId1;
                SegmentId2 = segId2;
            }
            else
            {
                SegmentId1 = segId2;
                SegmentId2 = segId1;
            }
        }

        public bool Equals(IntersectionResult other)
        {
            return SegmentId1 == other.SegmentId1 &&
                   SegmentId2 == other.SegmentId2 &&
                   Point.Equals(other.Point);
        }

        public override bool Equals(object? obj) => obj is IntersectionResult other && Equals(other);

        public override int GetHashCode() => HashCode.Combine(Point, SegmentId1, SegmentId2);

        public override string ToString() => $"Intersection at {Point} between S{SegmentId1} and S{SegmentId2}";
    }

    /// <summary>
    /// Type of sweep event in the priority queue.
    /// </summary>
    public enum EventType : byte
    {
        Start = 0,
        Intersection = 1,
        End = 2
    }

    /// <summary>
    /// Discrete event node stored in the event priority queue.
    /// </summary>
    public readonly struct SweepEvent : IComparable<SweepEvent>
    {
        public readonly Point2D Point;
        public readonly EventType Type;
        public readonly int SegmentId1;
        public readonly int SegmentId2;
        public readonly long SequenceId;

        public SweepEvent(Point2D point, EventType type, int segId1, int segId2, long sequenceId)
        {
            Point = point;
            Type = type;
            SegmentId1 = segId1;
            SegmentId2 = segId2;
            SequenceId = sequenceId;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CompareTo(SweepEvent other)
        {
            int pCmp = Point.CompareTo(other.Point);
            if (pCmp != 0) return pCmp;

            if (Type != other.Type)
            {
                return Type.CompareTo(other.Type);
            }

            return SequenceId.CompareTo(other.SequenceId);
        }
    }

    /// <summary>
    /// Flat array-backed zero-allocation binary min-heap for sweep-line events.
    /// </summary>
    public sealed class MinHeap<T> where T : IComparable<T>
    {
        private T[] _heap;
        private int _count;

        public int Count => _count;

        public MinHeap(int initialCapacity = 64)
        {
            _heap = new T[Math.Max(16, initialCapacity)];
            _count = 0;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Push(T item)
        {
            if (_count == _heap.Length)
            {
                Array.Resize(ref _heap, _heap.Length * 2);
            }

            _heap[_count] = item;
            SiftUp(_count);
            _count++;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public T Pop()
        {
            if (_count == 0) throw new InvalidOperationException("Heap is empty.");

            T root = _heap[0];
            _count--;
            if (_count > 0)
            {
                _heap[0] = _heap[_count];
                SiftDown(0);
            }
            _heap[_count] = default!;
            return root;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public T Peek()
        {
            if (_count == 0) throw new InvalidOperationException("Heap is empty.");
            return _heap[0];
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void SiftUp(int index)
        {
            T item = _heap[index];
            while (index > 0)
            {
                int parent = (index - 1) >> 1;
                if (item.CompareTo(_heap[parent]) >= 0) break;
                _heap[index] = _heap[parent];
                index = parent;
            }
            _heap[index] = item;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void SiftDown(int index)
        {
            T item = _heap[index];
            int half = _count >> 1;

            while (index < half)
            {
                int child = (index << 1) + 1;
                int right = child + 1;

                if (right < _count && _heap[right].CompareTo(_heap[child]) < 0)
                {
                    child = right;
                }

                if (item.CompareTo(_heap[child]) <= 0) break;

                _heap[index] = _heap[child];
                index = child;
            }
            _heap[index] = item;
        }
    }

    /// <summary>
    /// Self-balancing AVL Binary Search Tree serving as the Sweep-Line Status Structure.
    /// Orders active line segments by their vertical Y-coordinate at the current sweep line X.
    /// </summary>
    public sealed class SweepStatusAvlTree
    {
        public sealed class Node
        {
            public LineSegment2D Segment;
            public Node? Left;
            public Node? Right;
            public int Height;

            public Node(in LineSegment2D segment)
            {
                Segment = segment;
                Height = 1;
            }
        }

        private Node? _root;
        private double _currentSweepX;
        private const double SweepEpsilon = 1e-6;

        public int Count { get; private set; }

        public void SetSweepCoordinate(double sweepX)
        {
            _currentSweepX = sweepX;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int CompareSegments(in LineSegment2D s1, in LineSegment2D s2)
        {
            if (s1.Id == s2.Id) return 0;

            // Evaluate Y slightly into the future to handle intersection transposition
            double evalX = _currentSweepX + SweepEpsilon;
            double y1 = s1.EvaluateY(evalX);
            double y2 = s2.EvaluateY(evalX);

            if (Math.Abs(y1 - y2) > Point2D.Epsilon)
            {
                return y1 < y2 ? -1 : 1;
            }

            // If Y coordinates coincide, sort by slope
            if (Math.Abs(s1.Slope - s2.Slope) > Point2D.Epsilon)
            {
                return s1.Slope < s2.Slope ? -1 : 1;
            }

            return s1.Id.CompareTo(s2.Id);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static int GetHeight(Node? node) => node?.Height ?? 0;

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static int GetBalance(Node? node) => node == null ? 0 : GetHeight(node.Left) - GetHeight(node.Right);

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static void UpdateHeight(Node node)
        {
            node.Height = 1 + Math.Max(GetHeight(node.Left), GetHeight(node.Right));
        }

        private Node RotateRight(Node y)
        {
            Node x = y.Left!;
            Node t2 = x.Right!;

            x.Right = y;
            y.Left = t2;

            UpdateHeight(y);
            UpdateHeight(x);

            return x;
        }

        private Node RotateLeft(Node x)
        {
            Node y = x.Right!;
            Node t2 = y.Left!;

            y.Left = x;
            x.Right = t2;

            UpdateHeight(x);
            UpdateHeight(y);

            return y;
        }

        public void Insert(in LineSegment2D segment)
        {
            _root = InsertRec(_root, segment);
            Count++;
        }

        private Node InsertRec(Node? node, in LineSegment2D segment)
        {
            if (node == null)
            {
                return new Node(segment);
            }

            int cmp = CompareSegments(segment, node.Segment);
            if (cmp < 0)
            {
                node.Left = InsertRec(node.Left, segment);
            }
            else
            {
                node.Right = InsertRec(node.Right, segment);
            }

            UpdateHeight(node);
            int balance = GetBalance(node);

            // Left Left
            if (balance > 1 && CompareSegments(segment, node.Left!.Segment) < 0)
            {
                return RotateRight(node);
            }

            // Right Right
            if (balance < -1 && CompareSegments(segment, node.Right!.Segment) > 0)
            {
                return RotateLeft(node);
            }

            // Left Right
            if (balance > 1 && CompareSegments(segment, node.Left!.Segment) > 0)
            {
                node.Left = RotateLeft(node.Left!);
                return RotateRight(node);
            }

            // Right Left
            if (balance < -1 && CompareSegments(segment, node.Right!.Segment) < 0)
            {
                node.Right = RotateRight(node.Right!);
                return RotateLeft(node);
            }

            return node;
        }

        public void Delete(in LineSegment2D segment)
        {
            _root = DeleteRec(_root, segment);
            Count--;
        }

        private Node? DeleteRec(Node? root, in LineSegment2D segment)
        {
            if (root == null) return null;

            int cmp = CompareSegments(segment, root.Segment);
            if (cmp < 0)
            {
                root.Left = DeleteRec(root.Left, segment);
            }
            else if (cmp > 0)
            {
                root.Right = DeleteRec(root.Right, segment);
            }
            else
            {
                if (root.Segment.Id == segment.Id)
                {
                    if (root.Left == null || root.Right == null)
                    {
                        Node? temp = root.Left ?? root.Right;
                        root = temp;
                    }
                    else
                    {
                        Node temp = MinValueNode(root.Right);
                        root.Segment = temp.Segment;
                        root.Right = DeleteRec(root.Right, temp.Segment);
                    }
                }
                else
                {
                    // Equal comparator key but different ID: check right subtree
                    root.Right = DeleteRec(root.Right, segment);
                }
            }

            if (root == null) return null;

            UpdateHeight(root);
            int balance = GetBalance(root);

            if (balance > 1 && GetBalance(root.Left) >= 0)
                return RotateRight(root);

            if (balance > 1 && GetBalance(root.Left) < 0)
            {
                root.Left = RotateLeft(root.Left!);
                return RotateRight(root);
            }

            if (balance < -1 && GetBalance(root.Right) <= 0)
                return RotateLeft(root);

            if (balance < -1 && GetBalance(root.Right) > 0)
            {
                root.Right = RotateRight(root.Right!);
                return RotateLeft(root);
            }

            return root;
        }

        private static Node MinValueNode(Node node)
        {
            Node current = node;
            while (current.Left != null)
                current = current.Left;
            return current;
        }

        /// <summary>
        /// Finds the immediate vertical predecessor (below) and successor (above) of segment.
        /// </summary>
        public void FindNeighbors(in LineSegment2D segment, out LineSegment2D? pred, out LineSegment2D? succ)
        {
            pred = null;
            succ = null;
            Node? current = _root;

            while (current != null)
            {
                int cmp = CompareSegments(segment, current.Segment);
                if (cmp < 0)
                {
                    succ = current.Segment;
                    current = current.Left;
                }
                else if (cmp > 0)
                {
                    pred = current.Segment;
                    current = current.Right;
                }
                else
                {
                    if (current.Segment.Id == segment.Id)
                    {
                        // Found the node itself: find predecessor in left subtree, successor in right
                        if (current.Left != null)
                        {
                            Node p = current.Left;
                            while (p.Right != null) p = p.Right;
                            pred = p.Segment;
                        }
                        if (current.Right != null)
                        {
                            Node s = current.Right;
                            while (s.Left != null) s = s.Left;
                            succ = s.Segment;
                        }
                        return;
                    }

                    // Tie-breaker fallback
                    pred = current.Segment;
                    current = current.Right;
                }
            }
        }
    }

    /// <summary>
    /// Axis-Aligned Bounding Box representing a 2D building for the Skyline problem.
    /// </summary>
    public readonly struct BuildingAABB
    {
        public readonly double Left;
        public readonly double Right;
        public readonly double Height;

        public BuildingAABB(double left, double right, double height)
        {
            Left = left;
            Right = right;
            Height = height;
        }
    }

    /// <summary>
    /// Critical inflection keypoint on the outer step skyline contour.
    /// </summary>
    public readonly struct SkylineKeyPoint : IEquatable<SkylineKeyPoint>
    {
        public readonly double X;
        public readonly double Height;

        public SkylineKeyPoint(double x, double height)
        {
            X = x;
            Height = height;
        }

        public bool Equals(SkylineKeyPoint other)
        {
            return Math.Abs(X - other.X) < Point2D.Epsilon &&
                   Math.Abs(Height - other.Height) < Point2D.Epsilon;
        }

        public override bool Equals(object? obj) => obj is SkylineKeyPoint other && Equals(other);

        public override int GetHashCode() => HashCode.Combine(X, Height);

        public override string ToString() => $"[{X:F1}, {Height:F1}]";
    }

    /// <summary>
    /// Master Production-Level Sweep-Line Computational Geometry Engine.
    /// Implements Bentley-Ottmann All-Pairs Intersection and the Skyline Contour Sweep.
    /// </summary>
    public sealed class BentleyOttmannSweepLineEngine
    {
        /// <summary>
        /// Computes all planar intersection points among the provided line segments.
        /// Runtime Complexity: O((N + K) log N).
        /// Space Complexity: O(N + K).
        /// </summary>
        public void FindAllIntersections(ReadOnlySpan<LineSegment2D> segments, List<IntersectionResult> results)
        {
            results.Clear();
            if (segments.Length < 2) return;

            MinHeap<SweepEvent> eventQueue = new(segments.Length * 4);
            SweepStatusAvlTree statusTree = new();
            HashSet<(int, int)> testedPairs = new(segments.Length * 2);
            HashSet<IntersectionResult> uniqueIntersections = new(segments.Length * 2);

            long sequenceCounter = 0;

            // Step 1: Initialize event queue with segment endpoints
            for (int i = 0; i < segments.Length; i++)
            {
                ref readonly LineSegment2D seg = ref segments[i];
                eventQueue.Push(new SweepEvent(seg.P1, EventType.Start, seg.Id, -1, sequenceCounter++));
                eventQueue.Push(new SweepEvent(seg.P2, EventType.End, seg.Id, -1, sequenceCounter++));
            }

            // Dictionary for O(1) segment lookup by Id
            Dictionary<int, LineSegment2D> segmentLookup = new(segments.Length);
            for (int i = 0; i < segments.Length; i++)
            {
                segmentLookup[segments[i].Id] = segments[i];
            }

            void TestIntersection(in LineSegment2D? s1, in LineSegment2D? s2, double sweepX, double sweepY)
            {
                if (s1 == null || s2 == null || s1.Value.Id == s2.Value.Id) return;

                int idA = Math.Min(s1.Value.Id, s2.Value.Id);
                int idB = Math.Max(s1.Value.Id, s2.Value.Id);

                if (!testedPairs.Add((idA, idB))) return;

                if (s1.Value.Intersect(s2.Value, out Point2D ip))
                {
                    // Only process intersections in the forward sweep path
                    if (ip.X > sweepX + Point2D.Epsilon ||
                        (Math.Abs(ip.X - sweepX) <= Point2D.Epsilon && ip.Y > sweepY + Point2D.Epsilon))
                    {
                        eventQueue.Push(new SweepEvent(ip, EventType.Intersection, idA, idB, sequenceCounter++));
                    }
                }
            }

            // Step 2: Main sweep-line loop
            while (eventQueue.Count > 0)
            {
                SweepEvent ev = eventQueue.Pop();
                double currentX = ev.Point.X;
                double currentY = ev.Point.Y;

                statusTree.SetSweepCoordinate(currentX);

                switch (ev.Type)
                {
                    case EventType.Start:
                    {
                        LineSegment2D seg = segmentLookup[ev.SegmentId1];
                        statusTree.Insert(seg);

                        statusTree.FindNeighbors(seg, out LineSegment2D? pred, out LineSegment2D? succ);
                        TestIntersection(pred, seg, currentX, currentY);
                        TestIntersection(seg, succ, currentX, currentY);
                        break;
                    }

                    case EventType.End:
                    {
                        LineSegment2D seg = segmentLookup[ev.SegmentId1];
                        statusTree.FindNeighbors(seg, out LineSegment2D? pred, out LineSegment2D? succ);
                        statusTree.Delete(seg);

                        if (pred.HasValue && succ.HasValue)
                        {
                            TestIntersection(pred, succ, currentX, currentY);
                        }
                        break;
                    }

                    case EventType.Intersection:
                    {
                        LineSegment2D segA = segmentLookup[ev.SegmentId1];
                        LineSegment2D segB = segmentLookup[ev.SegmentId2];

                        IntersectionResult result = new(ev.Point, segA.Id, segB.Id);
                        if (uniqueIntersections.Add(result))
                        {
                            results.Add(result);
                        }

                        // Invert the segments in the status tree
                        statusTree.Delete(segA);
                        statusTree.Delete(segB);

                        // Advance sweep coordinate by infinitesimal delta to reflect inverted order
                        statusTree.SetSweepCoordinate(currentX + 1e-6);
                        statusTree.Insert(segA);
                        statusTree.Insert(segB);

                        statusTree.FindNeighbors(segA, out LineSegment2D? predA, out LineSegment2D? succA);
                        statusTree.FindNeighbors(segB, out LineSegment2D? predB, out LineSegment2D? succB);

                        TestIntersection(predA, segA, currentX, currentY);
                        TestIntersection(segA, succA, currentX, currentY);
                        TestIntersection(predB, segB, currentX, currentY);
                        TestIntersection(segB, succB, currentX, currentY);
                        break;
                    }
                }
            }
        }

        /// <summary>
        /// Computes the minimal orthogonal step skyline contour for a set of building AABBs.
        /// Runtime Complexity: O(N log N).
        /// Space Complexity: O(N).
        /// </summary>
        public void ComputeSkyline(ReadOnlySpan<BuildingAABB> buildings, List<SkylineKeyPoint> skyline)
        {
            skyline.Clear();
            if (buildings.Length == 0) return;

            // Struct representing building edge event
            // Left edge has negative height; Right edge has positive height
            (double X, double Height, int Sign)[] events = new (double, double, int)[buildings.Length * 2];
            int eIdx = 0;

            for (int i = 0; i < buildings.Length; i++)
            {
                events[eIdx++] = (buildings[i].Left, buildings[i].Height, -1);
                events[eIdx++] = (buildings[i].Right, buildings[i].Height, 1);
            }

            // Sort events by X coordinate with deterministic tie-breaking:
            // 1. Ascending X
            // 2. If X matches: Left (-1) before Right (1)
            // 3. If both Left: higher height first
            // 4. If both Right: lower height first
            Array.Sort(events, (a, b) =>
            {
                if (Math.Abs(a.X - b.X) > Point2D.Epsilon)
                {
                    return a.X.CompareTo(b.X);
                }

                // If one is start and one is end, start (-1) precedes end (1)
                if (a.Sign != b.Sign)
                {
                    return a.Sign.CompareTo(b.Sign);
                }

                if (a.Sign == -1)
                {
                    // Both start: higher height first (descending)
                    return b.Height.CompareTo(a.Height);
                }
                else
                {
                    // Both end: lower height first (ascending)
                    return a.Height.CompareTo(b.Height);
                }
            });

            // Priority queue tracking active heights with lazy deletion counts
            SortedDictionary<double, int> activeHeights = new(Comparer<double>.Create((x, y) => y.CompareTo(x)))
            {
                [0.0] = 1 // Ground baseline height
            };

            double prevMaxHeight = 0.0;

            for (int i = 0; i < events.Length; i++)
            {
                ref readonly var ev = ref events[i];

                if (ev.Sign == -1)
                {
                    // Building start
                    if (activeHeights.TryGetValue(ev.Height, out int count))
                    {
                        activeHeights[ev.Height] = count + 1;
                    }
                    else
                    {
                        activeHeights[ev.Height] = 1;
                    }
                }
                else
                {
                    // Building end
                    if (activeHeights.TryGetValue(ev.Height, out int count))
                    {
                        if (count == 1)
                        {
                            activeHeights.Remove(ev.Height);
                        }
                        else
                        {
                            activeHeights[ev.Height] = count - 1;
                        }
                    }
                }

                // Current maximum active height is the first key in the SortedDictionary
                using var enumerator = activeHeights.Keys.GetEnumerator();
                enumerator.MoveNext();
                double currentMaxHeight = enumerator.Current;

                if (Math.Abs(currentMaxHeight - prevMaxHeight) > Point2D.Epsilon)
                {
                    skyline.Add(new SkylineKeyPoint(ev.X, currentMaxHeight));
                    prevMaxHeight = currentMaxHeight;
                }
            }
        }
    }

    /// <summary>
    /// Self-validating test harness validating the Bentley-Ottmann sweep-line engine and skyline solver.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("    RUNNING PRODUCTION-LEVEL BENTLEY-OTTMANN & SKYLINE VERIFICATION HARNESS    ");
            Console.WriteLine("================================================================================");

            BentleyOttmannSweepLineEngine engine = new();

            // -------------------------------------------------------------------------
            // Test 1: Canonical 4-Segment Arrangement with Exactly 2 Intersections
            // -------------------------------------------------------------------------
            Console.WriteLine("\n[Test 1] Canonical 4-Segment Arrangement...");
            LineSegment2D[] test1Segments = new LineSegment2D[]
            {
                new(1, new Point2D(0, 2), new Point2D(6, 8)), // y = x + 2
                new(2, new Point2D(0, 6), new Point2D(6, 0)), // y = 6 - x
                new(3, new Point2D(1, 1), new Point2D(5, 5)), // y = x
                new(4, new Point2D(0, 9), new Point2D(6, 9))  // y = 9 (disjoint above)
            };

            List<IntersectionResult> results1 = new();
            engine.FindAllIntersections(test1Segments, results1);

            Console.WriteLine($"Discovered {results1.Count} intersection(s):");
            foreach (var r in results1)
            {
                Console.WriteLine($"  {r}");
            }

            Debug.Assert(results1.Count == 2, $"Expected 2 intersections, got {results1.Count}");
            bool foundFirst = results1.Exists(r => Math.Abs(r.Point.X - 2.0) < 1e-4 && Math.Abs(r.Point.Y - 4.0) < 1e-4);
            bool foundSecond = results1.Exists(r => Math.Abs(r.Point.X - 3.0) < 1e-4 && Math.Abs(r.Point.Y - 3.0) < 1e-4);
            Debug.Assert(foundFirst, "Failed to discover S1 and S2 intersection at (2, 4)!");
            Debug.Assert(foundSecond, "Failed to discover S2 and S3 intersection at (3, 3)!");
            Console.WriteLine("✓ Test 1 Passed Successfully.");

            // -------------------------------------------------------------------------
            // Test 2: Multi-Segment Concurrent Intersection at Single Point
            // -------------------------------------------------------------------------
            Console.WriteLine("\n[Test 2] Multi-Segment Bundle Intersection at (2, 2)...");
            LineSegment2D[] test2Segments = new LineSegment2D[]
            {
                new(1, new Point2D(0, 0), new Point2D(4, 4)), // slope 1
                new(2, new Point2D(0, 4), new Point2D(4, 0)), // slope -1
                new(3, new Point2D(0, 2), new Point2D(4, 2))  // slope 0
            };

            List<IntersectionResult> results2 = new();
            engine.FindAllIntersections(test2Segments, results2);

            Console.WriteLine($"Discovered {results2.Count} pairwise intersection(s):");
            foreach (var r in results2)
            {
                Console.WriteLine($"  {r}");
            }

            Debug.Assert(results2.Count == 3, $"Expected 3 pairwise intersections at (2, 2), got {results2.Count}");
            foreach (var r in results2)
            {
                Debug.Assert(Math.Abs(r.Point.X - 2.0) < 1e-4 && Math.Abs(r.Point.Y - 2.0) < 1e-4,
                    $"Intersection coordinate deviating from (2, 2): {r.Point}");
            }
            Console.WriteLine("✓ Test 2 Passed Successfully.");

            // -------------------------------------------------------------------------
            // Test 3: Orthogonal Grid Intersections (2 Horizontal x 2 Vertical)
            // -------------------------------------------------------------------------
            Console.WriteLine("\n[Test 3] Orthogonal Grid (2 Horizontal x 2 Vertical)...");
            LineSegment2D[] test3Segments = new LineSegment2D[]
            {
                new(1, new Point2D(0, 1), new Point2D(4, 1)), // H1: y = 1
                new(2, new Point2D(0, 3), new Point2D(4, 3)), // H2: y = 3
                new(3, new Point2D(1, 0), new Point2D(1, 4)), // V1: x = 1
                new(4, new Point2D(3, 0), new Point2D(3, 4))  // V2: x = 3
            };

            List<IntersectionResult> results3 = new();
            engine.FindAllIntersections(test3Segments, results3);

            Console.WriteLine($"Discovered {results3.Count} grid intersection(s):");
            foreach (var r in results3)
            {
                Console.WriteLine($"  {r}");
            }

            Debug.Assert(results3.Count == 4, $"Expected 4 grid intersections, got {results3.Count}");
            Console.WriteLine("✓ Test 3 Passed Successfully.");

            // -------------------------------------------------------------------------
            // Test 4: Completely Disjoint Segments
            // -------------------------------------------------------------------------
            Console.WriteLine("\n[Test 4] Completely Disjoint Segments...");
            LineSegment2D[] test4Segments = new LineSegment2D[]
            {
                new(1, new Point2D(0, 0), new Point2D(1, 1)),
                new(2, new Point2D(2, 2), new Point2D(3, 3)),
                new(3, new Point2D(4, 4), new Point2D(5, 5))
            };

            List<IntersectionResult> results4 = new();
            engine.FindAllIntersections(test4Segments, results4);

            Debug.Assert(results4.Count == 0, $"Expected 0 intersections, got {results4.Count}");
            Console.WriteLine("✓ Test 4 Passed Successfully.");

            // -------------------------------------------------------------------------
            // Test 5: The Skyline Problem (LeetCode 218 Benchmark)
            // -------------------------------------------------------------------------
            Console.WriteLine("\n[Test 5] The Skyline Problem Benchmark...");
            BuildingAABB[] buildings = new BuildingAABB[]
            {
                new(2, 9, 10),
                new(3, 7, 15),
                new(5, 12, 12),
                new(15, 20, 10),
                new(19, 24, 8)
            };

            List<SkylineKeyPoint> skyline = new();
            engine.ComputeSkyline(buildings, skyline);

            Console.WriteLine("Computed Skyline Keypoints:");
            foreach (var pt in skyline)
            {
                Console.WriteLine($"  {pt}");
            }

            SkylineKeyPoint[] expectedSkyline = new SkylineKeyPoint[]
            {
                new(2, 10),
                new(3, 15),
                new(7, 12),
                new(12, 0),
                new(15, 10),
                new(20, 8),
                new(24, 0)
            };

            Debug.Assert(skyline.Count == expectedSkyline.Length,
                $"Skyline count mismatch: Expected {expectedSkyline.Length}, got {skyline.Count}");

            for (int i = 0; i < expectedSkyline.Length; i++)
            {
                Debug.Assert(skyline[i].Equals(expectedSkyline[i]),
                    $"Skyline mismatch at index {i}: Expected {expectedSkyline[i]}, got {skyline[i]}");
            }
            Console.WriteLine("✓ Test 5 Passed Successfully.");

            Console.WriteLine("\n================================================================================");
            Console.WriteLine("              ALL GEOMETRIC SWEEP-LINE HARNESS TESTS PASSED (100%)              ");
            Console.WriteLine("================================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Formal Proof of Bentley-Ottmann Time Complexity $\mathcal{O}((N + K) \log N)$

The computational efficiency of Bentley-Ottmann is established through planar graph topology and potential function amortized analysis.

#### Theorem
Given $N$ line segments in the Euclidean plane having $K$ pairwise intersections, the Bentley-Ottmann algorithm reports all $K$ intersections in strictly $\mathcal{O}((N + K) \log N)$ time using $\mathcal{O}(N + K)$ space.

#### Proof
Let $G = (V, E)$ represent the planar arrangement graph induced by the $N$ line segments and their $K$ intersection points.
1. **Bounding Graph Vertices ($V$):**
   The set of vertices $V$ consists of two disjoint subsets: the endpoints of the original segments $V_{\text{endpoints}}$ and the intersection points $V_{\text{intersections}}$:
   $$|V| \le 2N + K$$
2. **Bounding Graph Edges ($E$) via Euler's Polyhedron Formula:**
   Euler's formula states that for any connected planar graph:
   $$V - E + F = 2$$
   In any simple planar arrangement, every face is bounded by at least 3 edges ($2E \ge 3F \implies F \le \frac{2}{3}E$). Substituting into Euler's formula yields:
   $$V - E + \frac{2}{3}E \ge 2 \implies E \le 3V - 6$$
   Substituting $|V| \le 2N + K$:
   $$E \le 3(2N + K) - 6 = 6N + 3K - 6 = \mathcal{O}(N + K)$$
   Thus, the total number of subsegments formed by splitting the original $N$ segments at their $K$ intersection points is strictly bounded by $\mathcal{O}(N + K)$.

3. **Event Queue Operations:**
   The algorithm processes three categories of discrete events:
   - $2N$ Segment Start / End events.
   - $K$ Intersection events.
   The total number of events extracted from the priority queue $\mathcal{Q}$ is precisely $2N + K$.
   
   At each event:
   - At most a constant number $\mathcal{O}(1)$ of segment insertions, deletions, or order transpositions are performed on the status tree $\mathcal{S}$.
   - At most a constant number $\mathcal{O}(1)$ of neighbor adjacency tests are performed, each potentially inserting a new event into $\mathcal{Q}$.
   
   The size of the status tree $\mathcal{S}$ is bounded by the maximum number of simultaneously active segments, which is at most $N$:
   $$|\mathcal{S}| \le N$$
   Consequently, every status tree lookup, insertion, deletion, and predecessor/successor query requires $\mathcal{O}(\log |\mathcal{S}|) = \mathcal{O}(\log N)$ time.

   The size of the event queue $\mathcal{Q}$ contains at most $2N + K$ elements. An extraction or insertion into a binary min-heap with size $|\mathcal{Q}| \le 2N + K$ requires:
   $$\mathcal{O}(\log(2N + K)) \text{ time}$$
   Since $K \le \binom{N}{2} < \frac{N^2}{2}$, we have $\log(2N + K) \le \log(N^2) = 2 \log N = \mathcal{O}(\log N)$.
   
   Summing the work over all $2N + K$ events:
   $$T(N, K) = \sum_{i=1}^{2N + K} \left( \mathcal{O}(\log |\mathcal{Q}|) + \mathcal{O}(\log |\mathcal{S}|) \right) = (2N + K) \cdot \mathcal{O}(\log N) = \mathcal{O}((N + K) \log N) \quad \blacksquare$$

---

### 3.2 Space Complexity Analysis & Memory Reduction

1. **Standard Formulation Space Bound:**
   The status tree $\mathcal{S}$ stores only currently active segments, requiring $\mathcal{O}(N)$ memory. The event queue $\mathcal{Q}$ stores all segment endpoints ($2N$) plus all discovered forward intersections. In the worst-case configuration, $\mathcal{Q}$ holds $\mathcal{O}(N + K)$ events simultaneously, yielding total auxiliary space of $\mathcal{O}(N + K)$.

2. **Optimal Space Reduction to $\mathcal{O}(N)$:**
   By modifying the intersection scheduling invariant, the space bound can be collapsed to strictly $\mathcal{O}(N)$:
   - **Invariant:** Store in $\mathcal{Q}$ only the intersection points of segments that are **currently immediate vertical neighbors** in $\mathcal{S}$.
   - If two segments $S_a$ and $S_b$ are separated in $\mathcal{S}$ by an intervening segment $S_c$, delete the pending intersection event between $S_a$ and $S_b$ from $\mathcal{Q}$.
   - Since $\mathcal{S}$ has at most $N$ elements, there are at most $N - 1$ adjacent pairs in $\mathcal{S}$ at any instant. Thus, $\mathcal{Q}$ contains at most $2N$ endpoints and $N - 1$ intersection events:
   $$\text{Space}_{\text{optimal}} \le 2N + (N - 1) = \mathcal{O}(N) \quad \blacksquare$$

---

### 3.3 Hardware Sympathy & Systems Architecture

```
                       CPU HARDWARE MEMORY TOPOLOGY
    
    ┌─────────────────────────────────────────────────────────────┐
    │ 64-Byte L1 Cache Line                                       │
    │ ┌───────────────────────────┬─────────────────────────────┐ │
    │ │ Point2D P1 (16 Bytes)     │ Point2D P2 (16 Bytes)       │ │
    │ │ double X, double Y        │ double X, double Y          │ │
    │ ├──────────────┬────────────┼─────────────────────────────┤ │
    │ │ int Id (4B)  │ byte Flags │ double Slope (8 Bytes)      │ │
    │ └──────────────┴────────────┴─────────────────────────────┘ │
    └─────────────────────────────────────────────────────────────┘
          ▲
          │ 4 Segments per 256-Byte Cache Window
          ▼
    ┌─────────────────────────────────────────────────────────────┐
    │ Branch Predictor: Orientation Predicates Fused Multiply-Add │
    │ vfmadd213sd: (Q_x - P_x)*(R_y - P_y) - (Q_y - P_y)*(R_x - P_x)│
    └─────────────────────────────────────────────────────────────┘
```

1. **Cache Line Density (64-byte Packing):**
   In high-performance spatial engines, line segments are defined with sequential memory packing. By encapsulating coordinates as two 16-byte `Point2D` structs along with packed integer IDs and double-precision slopes, each segment occupies exactly 48 bytes. A single 64-byte L1 cache line fits an entire segment plus status flags, eliminating cold cache misses during neighbor testing.
2. **Tree Pointer Chasing vs Flat Array Status:**
   While AVL and Red-Black trees provide $\mathcal{O}(\log N)$ asymptotic guarantees, on modern superscalar CPUs with 20-stage pipelines, following node references (`node.Left`, `node.Right`) incurs severe translation lookaside buffer (TLB) stalls and cache miss penalties ($\approx 200$ CPU cycles per main memory access).
   - For small to medium datasets ($N \le 256$), a contiguous array sorted via binary search (`Array.BinarySearch`) outpaces a balanced tree by $3\times$ to $6\times$ due to sequential SIMD memory streaming and hardware prefetching.
3. **Branch Predictability in Orientation Predicates:**
   Geometric intersection tests rely on 2D cross products:
   $$\det = (B_x - A_x)(D_y - C_y) - (B_y - A_y)(D_x - C_x)$$
   Modern x86-64 hardware executes this determinant via AVX-2 FMA instructions (`vfmadd213sd`). Because non-intersecting segments vastly outnumber intersecting segments in sparse GIS datasets, branch predictors achieve $> 98\%$ accuracy on intersection rejection branches.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Trace 1: Bentley-Ottmann 4-Segment Arrangement with 2 Intersections

We trace the step-by-step execution of Bentley-Ottmann on a 4-segment arrangement featuring 2 intersections:
- **Segment 1 ($S_1$):** $(0, 2) \to (6, 8)$ (Slope $m = +1.0$)
- **Segment 2 ($S_2$):** $(0, 6) \to (6, 0)$ (Slope $m = -1.0$)
- **Segment 3 ($S_3$):** $(1, 1) \to (5, 5)$ (Slope $m = +1.0$)
- **Segment 4 ($S_4$):** $(0, 9) \to (6, 9)$ (Slope $m = 0.0$, horizontal)

```
                       PLANAR SEGMENT ARRANGEMENT
    
    Y ^
      │
    9 │  S4: o============================================o (6, 9)
    8 │                                            / S1: (6, 8)
    7 │                                           /
    6 │  S2: o                                   /
    5 │       \                                 /  o S3: (5, 5)
    4 │        \        (2, 4)                 /  /
    3 │         \          X                  /  /
    2 │  S1: o   \        / \                /  /
    1 │           \      /   \      X       /  /
    0 │            \    /     \    / \     /  /
      └─────────────\──/───────\──/───\───/──/────────────o S2: (6, 0)
        0            1           2    (3,3)  4            6      X
                                 S3: (1, 1)
```

#### Step-by-Step Execution Trace

| Step | Sweep Coordinate $X$ | Event Extracted | Active Status Tree $\mathcal{S}$ (Top to Bottom $Y$) | Discovered Intersections & Action |
| :---: | :---: | :---: | :---: | :---: |
| **0** | Initial State | None | Empty $[\emptyset]$ | $\mathcal{Q} = \{(0,9, \text{S4}), (0,6, \text{S2}), (0,2, \text{S1}), (1,1, \text{S3}), \dots\}$ |
| **1** | $X = 0.0$ | Start $S_4$, Start $S_2$, Start $S_1$ | $[S_4, S_2, S_1]$ | Test $(S_4, S_2) \to \emptyset$. Test $(S_2, S_1) \to$ **Intersect at $(2, 4)$!** Insert `Inter(S1, S2, (2, 4))` into $\mathcal{Q}$. |
| **2** | $X = 1.0$ | Start $S_3$ at $(1, 1)$ | $[S_4, S_2, S_1, S_3]$ | Test $(S_1, S_3) \to$ Parallel (slope $+1$). No intersection. |
| **3** | $X = 2.0$ | **Intersection $S_1 \cap S_2$ at $(2, 4)$** | **Swap $S_1, S_2$!** Status: $[S_4, S_1, S_2, S_3]$ | **Report $(2, 4)$!** Test new neighbor pairs: $(S_4, S_1) \to \emptyset$. Test $(S_2, S_3) \to$ **Intersect at $(3, 3)$!** Insert `Inter(S2, S3, (3, 3))` into $\mathcal{Q}$. |
| **4** | $X = 3.0$ | **Intersection $S_2 \cap S_3$ at $(3, 3)$** | **Swap $S_2, S_3$!** Status: $[S_4, S_1, S_3, S_2]$ | **Report $(3, 3)$!** Test new neighbor pairs: $(S_1, S_3) \to$ Parallel. Test $(S_2, \emptyset) \to \emptyset$. |
| **5** | $X = 5.0$ | End $S_3$ at $(5, 5)$ | $[S_4, S_1, S_2]$ | Remove $S_3$. Test newly adjacent former neighbors $(S_1, S_2) \to$ intersection $(2, 4)$ already behind sweep line. |
| **6** | $X = 6.0$ | End $S_2$, End $S_1$, End $S_4$ | $[\emptyset]$ | Segments deleted. $\mathcal{Q}$ empty. Algorithm terminates. |

---

### 4.2 Trace 2: The Skyline Problem Multi-Building Walkthrough

Consider 5 overlapping buildings:
$B_1 = [2, 9, 10], B_2 = [3, 7, 15], B_3 = [5, 12, 12], B_4 = [15, 20, 10], B_5 = [19, 24, 8]$

```
                          SKYLINE EVENT TIMELINE
    
     Height
       ^
    15 │                 [B2: H=15]
       │                 ┌─────────┐
    12 │                 │         │   [B3: H=12]
       │    [B1: H=10]   │         │   ┌─────┬─────┐
    10 │    ┌────────────┼─────────┼───┤     │     │    [B4: H=10]
       │    │            │         │   │     │     │    ┌─────────┐
     8 │    │            │         │   │     │     │    │   [B5: 8]
       │    │            │         │   │     │     │    │   ┌─────┼─────┐
     0 └────┴────────────┴─────────┴───┴─────┴─────┴────┴───┴─────┴─────┴───>
       0    2            3         7   9     12    15   19  20    24      X
       
       Events Processed:
       X=2:  Start B1 (H=10)   -> Max H: 10 (was 0)  -> Emit [2, 10]
       X=3:  Start B2 (H=15)   -> Max H: 15 (was 10) -> Emit [3, 15]
       X=5:  Start B3 (H=12)   -> Max H: 15 (no chg)
       X=7:  End B2   (H=15)   -> Max H: 12 (was 15) -> Emit [7, 12]
       X=9:  End B1   (H=10)   -> Max H: 12 (no chg)
       X=12: End B3   (H=12)   -> Max H: 0  (was 12) -> Emit [12, 0]
       X=15: Start B4 (H=10)   -> Max H: 10 (was 0)  -> Emit [15, 10]
       X=19: Start B5 (H=8)    -> Max H: 10 (no chg)
       X=20: End B4   (H=10)   -> Max H: 8  (was 10) -> Emit [20, 8]
       X=24: End B5   (H=8)    -> Max H: 0  (was 8)  -> Emit [24, 0]
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 Problem 1: Bentley-Ottmann All-Pairs Segment Intersector with Multi-Segment Merging

#### Problem Statement
Given $N$ arbitrary 2D line segments, construct an intersector that handles non-trivial multi-segment intersections (where $M \ge 3$ segments intersect at identical coordinates) and reports each unique geometric vertex along with the complete set of incident segment IDs.

#### Architectural Approach
1. Maintain an event queue ordered by $(X, Y)$ coordinate.
2. Group all events occurring at identical coordinates into a single cluster.
3. Identify all incoming segments $\mathcal{L}$, internal segments $\mathcal{C}$, and outgoing segments $\mathcal{U}$.
4. Invert internal segments $\mathcal{C}$ in the status tree; check the uppermost segment with its predecessor and lowermost with its successor.

#### Production-Level C# Implementation
```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGeometry.Practice
{
    public sealed class MultiSegmentIntersector
    {
        public readonly record struct PlanarVertex(Point2D Coordinate, List<int> IncidentSegmentIds);

        public static List<PlanarVertex> ComputeAllVertices(ReadOnlySpan<LineSegment2D> segments)
        {
            List<PlanarVertex> vertices = new();
            BentleyOttmannSweepLineEngine engine = new();
            List<IntersectionResult> rawResults = new();
            engine.FindAllIntersections(segments, rawResults);

            Dictionary<Point2D, HashSet<int>> grouped = new();

            foreach (var r in rawResults)
            {
                if (!grouped.TryGetValue(r.Point, out var set))
                {
                    set = new HashSet<int>();
                    grouped[r.Point] = set;
                }
                set.Add(r.SegmentId1);
                set.Add(r.SegmentId2);
            }

            foreach (var kvp in grouped)
            {
                vertices.Add(new PlanarVertex(kvp.Key, new List<int>(kvp.Value)));
            }

            return vertices;
        }
    }
}
```

---

### 5.2 Problem 2: LeetCode 218 — The Skyline Problem (Event-Driven Sweep-Line)

#### Problem Statement
Given $N$ building coordinates `buildings[i] = [left_i, right_i, height_i]`, return the key points that outline the collective skyline.

#### Architectural Approach
1. Deconstruct buildings into boundary events $(L, -H)$ and $(R, H)$.
2. Sort events such that starts with higher heights precede lower heights, and starts precede ends.
3. Maintain an active height frequency dictionary or heap. Output keypoints whenever the maximum active height changes.

#### Production-Level C# Implementation
```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGeometry.Practice
{
    public sealed class SkylineSolver
    {
        public static IList<IList<int>> GetSkyline(int[][] buildings)
        {
            List<IList<int>> result = new();
            if (buildings == null || buildings.Length == 0) return result;

            // Events: (X, SignedHeight)
            List<(int X, int SignedHeight)> events = new(buildings.Length * 2);
            foreach (var b in buildings)
            {
                events.Add((b[0], -b[2])); // Left edge
                events.Add((b[1], b[2]));  // Right edge
            }

            events.Sort((a, b) =>
            {
                if (a.X != b.X) return a.X.CompareTo(b.X);
                return a.SignedHeight.CompareTo(b.SignedHeight);
            });

            // Active heights multiset via SortedDictionary: Height -> Count
            SortedDictionary<int, int> heightCounts = new(Comparer<int>.Create((x, y) => y.CompareTo(x)))
            {
                [0] = 1
            };

            int prevHeight = 0;

            foreach (var (x, signedH) in events)
            {
                if (signedH < 0)
                {
                    int h = -signedH;
                    heightCounts[h] = heightCounts.GetValueOrDefault(h, 0) + 1;
                }
                else
                {
                    int h = signedH;
                    if (heightCounts.TryGetValue(h, out int count))
                    {
                        if (count == 1) heightCounts.Remove(h);
                        else heightCounts[h] = count - 1;
                    }
                }

                using var enumerator = heightCounts.Keys.GetEnumerator();
                enumerator.MoveNext();
                int currentMaxHeight = enumerator.Current;

                if (currentMaxHeight != prevHeight)
                {
                    result.Add(new List<int> { x, currentMaxHeight });
                    prevHeight = currentMaxHeight;
                }
            }

            return result;
        }
    }
}
```

---

### 5.3 Problem 3: Klee's Measure Problem — Planar Polygon Area Union over Overlapping Rectangles

#### Problem Statement
Given $N$ axis-aligned rectangles $[X_1, Y_1, X_2, Y_2]$, compute the total area of their planar union without double-counting overlapping regions.

#### Architectural Approach
1. Apply the sweep-line paradigm along the horizontal axis $X$.
2. For each rectangle, generate two vertical segment events: entering at $X_1$ ($+1$) and exiting at $X_2$ ($-1$).
3. Maintain the 1D union of active vertical intervals $[Y_1, Y_2]$ using a **Segment Tree with Coordinate Compression**.
4. Between successive sweep events $\Delta X = X_i - X_{i-1}$, aggregate the area contribution:
   $$\Delta \text{Area} = \Delta X \times \text{SegmentTree.TotalCoveredLength}$$

```
                   KLEE'S MEASURE RECTANGLE UNION SWEEP
    
      Y ^
        │             ┌───────────────────┐ Rect 2
        │             │                   │
        │       ┌─────┼─────────────┐     │
        │       │     │ Overlap     │     │
        │       │     │ (Counted 1x)│     │
        │       │ Rect 1            │     │
        │       └─────┼─────────────┘     │
        │             │                   │
        │             └───────────────────┘
        └───────┬─────┬─────────────┬─────┬────────>
                X0    X1            X2    X3       X
                
        Area = ΔX(X0->X1)*Len1 + ΔX(X1->X2)*LenUnion + ΔX(X2->X3)*Len2
```

#### Production-Level C# Implementation
```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedGeometry.Practice
{
    public sealed class RectangleAreaUnionSolver
    {
        private readonly struct RectEvent : IComparable<RectEvent>
        {
            public readonly double X;
            public readonly int Type; // +1 = start, -1 = end
            public readonly double Y1;
            public readonly double Y2;

            public RectEvent(double x, int type, double y1, double y2)
            {
                X = x;
                Type = type;
                Y1 = y1;
                Y2 = y2;
            }

            public int CompareTo(RectEvent other) => X.CompareTo(other.X);
        }

        public static double CalculateUnionArea(ReadOnlySpan<double[]> rectangles)
        {
            if (rectangles.Length == 0) return 0.0;

            List<RectEvent> events = new(rectangles.Length * 2);
            SortedSet<double> yCoords = new();

            foreach (var r in rectangles)
            {
                double x1 = r[0], y1 = r[1], x2 = r[2], y2 = r[3];
                events.Add(new RectEvent(x1, 1, y1, y2));
                events.Add(new RectEvent(x2, -1, y1, y2));
                yCoords.Add(y1);
                yCoords.Add(y2);
            }

            events.Sort();

            double[] yArray = new double[yCoords.Count];
            yCoords.CopyTo(yArray);

            Dictionary<double, int> yIndexMap = new(yArray.Length);
            for (int i = 0; i < yArray.Length; i++)
            {
                yIndexMap[yArray[i]] = i;
            }

            int nIntervals = yArray.Length - 1;
            if (nIntervals <= 0) return 0.0;

            int[] count = new int[4 * nIntervals];
            double[] covered = new double[4 * nIntervals];

            void Update(int node, int l, int r, int ql, int qr, int val)
            {
                if (ql <= l && r <= qr)
                {
                    count[node] += val;
                }
                else
                {
                    int mid = (l + r) >> 1;
                    int leftChild = (node << 1);
                    int rightChild = leftChild + 1;

                    if (ql < mid) Update(leftChild, l, mid, ql, qr, val);
                    if (qr > mid) Update(rightChild, mid, r, ql, qr, val);
                }

                if (count[node] > 0)
                {
                    covered[node] = yArray[r] - yArray[l];
                }
                else
                {
                    if (l + 1 == r)
                    {
                        covered[node] = 0.0;
                    }
                    else
                    {
                        covered[node] = covered[node << 1] + covered[(node << 1) + 1];
                    }
                }
            }

            double totalArea = 0.0;
            double prevX = events[0].X;

            foreach (var ev in events)
            {
                double dx = ev.X - prevX;
                totalArea += dx * covered[1];

                int ql = yIndexMap[ev.Y1];
                int qr = yIndexMap[ev.Y2];
                Update(1, 0, nIntervals, ql, qr, ev.Type);

                prevX = ev.X;
            }

            return totalArea;
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

1. **VLSI Design Rule Checking (DRC):**
   In semiconductor design (TSMC, Intel, Synopsys), integrated circuits consist of tens of billions of polygonal interconnect wires across multiple silicon layers. Design Rule Checking evaluates whether any wire violates minimum clearance distances or accidentally shorts across adjacent nets. Bentley-Ottmann verifies all-pairs intersection across multi-gigabyte GDSII layout streams in sub-linear time relative to total pair combinations.
2. **Geographic Information Systems (GIS) Spatial Joins:**
   In spatial database engines (PostGIS, Google S2, ESRI ArcGIS), spatial joins (`ST_Intersects`) overlay planetary-scale vector layers (e.g., millions of road segments against census parcel boundaries). A sweep-line engine evaluates topological intersection boundaries, eliminating $\mathcal{O}(N \times M)$ join cascades.
3. **Computer Graphics & CAD/CAM Polygon Boolean Operations:**
   Constructive Solid Geometry (CSG), font glyph rasterization, and vector path clipping (Vatti, Weiler-Atherton, Greiner-Hormann algorithms) decompose 2D polygons at every edge intersection point to compute polygon unions, intersections, and symmetric differences.

---

### 6.2 Systematic Trade-Off Matrix

The following decision matrix evaluates competing segment intersection and spatial sweep architectures:

| Paradigm | Time Complexity | Auxiliary Space | Multi-Segment Robustness | Optimal Deployment Regime |
| :--- | :--- | :--- | :--- | :--- |
| **Naive All-Pairs Comparison** | $\mathcal{O}(N^2)$ | $\mathcal{O}(1)$ | Trivial (isolated pairs) | $N \le 64$ primitives; fully SIMD vectorizable (`Vector256<double>`); zero heap overhead. |
| **Bentley-Ottmann Algorithm** | $\mathcal{O}((N + K) \log N)$ | $\mathcal{O}(N + K)$ (or $\mathcal{O}(N)$) | Requires cluster grouping at shared vertices | Sparse planar arrangements where $K \ll N^2$; VLSI DRC verification and GIS polygon overlay. |
| **Balaban's Deterministic Algorithm** | $\mathcal{O}(N \log N + K)$ | $\mathcal{O}(N)$ | Extremely complex to implement | Theoretically optimal deterministic intersector; impractical constant factors for industrial codebases. |
| **Chazelle-Edelsbrunner Algorithm** | $\mathcal{O}(N \log N + K)$ | $\mathcal{O}(N + K)$ | High implementation complexity | Red-blue segment intersection; optimal asymptotic time but substantial memory overhead. |
| **Clarkson-Shor Randomized Incremental** | $\mathcal{O}(N \log N + K)$ expected | $\mathcal{O}(N)$ | Probabilistic randomization | Optimal expected time; requires robust trapezoidal planar decomposition map. |
| **Uniform Spatial Grid Hashing** | $\mathcal{O}(N + K)$ average, $\mathcal{O}(N^2)$ worst | $\mathcal{O}(N + \text{Cells})$ | Susceptible to clustering skew | Game physics broadphase with uniform primitive density; catastrophic degradation on pathological clustering. |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"The Sweep-Line paradigm converts continuous, static two-dimensional planar geometry into a dynamic one-dimensional timeline by sweeping a vertical line $L_x$ across discrete event coordinates managed by a priority queue. In the Bentley-Ottmann algorithm, we maintain the active vertical order of segments in a balanced status tree. Because non-intersecting segments never swap vertical order, segments can only intersect if they become immediate vertical neighbors in the status tree prior to the crossing point. When segments cross, we report the intersection, invert their order in the status tree, and evaluate only their newly adjacent neighbors. This collapses the naive $\mathcal{O}(N^2)$ all-pairs comparison down to output-sensitive $\mathcal{O}((N + K) \log N)$ time. For orthogonal envelopes like the Skyline problem, the status tree reduces to an active height max-heap, emitting boundary contour keypoints in $\mathcal{O}(N \log N)$."*

---

### 7.2 10 Spaced Repetition Active Recall Flashcards

#### Flashcard 1
- **Question:** What is the fundamental geometric invariant that enables Bentley-Ottmann to achieve output-sensitive complexity?
- **Answer:** Segments can intersect if and only if they become **immediate vertical neighbors** in the status structure $\mathcal{S}$ at some sweep coordinate prior to or at the intersection point.

#### Flashcard 2
- **Question:** Why does the status structure evaluate segment $Y$-coordinates at $X + \epsilon$ rather than $X$?
- **Answer:** At an exact intersection point $X$, intersecting segments evaluate to identical $Y$ coordinates. Evaluating at $X + \epsilon$ breaks ties according to their forward trajectory (slopes), maintaining strict tree ordering after the crossing.

#### Flashcard 3
- **Question:** What is the maximum number of edges in a planar arrangement graph formed by $N$ segments and $K$ intersection points?
- **Answer:** By Euler's planar formula $V - E + F = 2$ and $2E \ge 3F$, $E \le 3V - 6$. Since $V \le 2N + K$, $E \le 6N + 3K - 6 = \mathcal{O}(N + K)$.

#### Flashcard 4
- **Question:** What three discrete event types does Bentley-Ottmann process, and what are their respective status tree mutations?
- **Answer:** 
  1. **Start:** Insert segment into $\mathcal{S}$; test with upper and lower neighbors.
  2. **End:** Remove segment from $\mathcal{S}$; test newly adjacent former neighbors.
  3. **Intersection:** Invert intersecting segments in $\mathcal{S}$; test newly adjacent exterior neighbors.

#### Flashcard 5
- **Question:** How is the auxiliary space of Bentley-Ottmann reduced from $\mathcal{O}(N + K)$ to strictly $\mathcal{O}(N)$?
- **Answer:** By storing in the event queue only intersection events between segments that are **currently adjacent** in $\mathcal{S}$, and removing pending intersection events when an intervening segment separates them.

#### Flashcard 6
- **Question:** How does the Skyline sweep-line break ties between simultaneous building boundary events at coordinate $X$?
- **Answer:** Left edge events precede Right edge events. If two Left events coincide, the higher building is processed first; if two Right events coincide, the lower building is processed first.

#### Flashcard 7
- **Question:** Why does a flat array with binary search outperform an AVL or Red-Black tree for sweep-line status when $N \le 256$?
- **Answer:** Flat arrays provide contiguous L1 cache line locality and zero pointer indirection, avoiding TLB misses and branch mispredictions that dominate tree traversals.

#### Flashcard 8
- **Question:** How does Klee's Measure problem compute the area of $N$ overlapping rectangles in $\mathcal{O}(N \log N)$?
- **Answer:** By sweeping horizontally across $X$ coordinates while maintaining active $Y$-intervals in a coordinate-compressed segment tree that reports total covered vertical length in $\mathcal{O}(\log N)$.

#### Flashcard 9
- **Question:** What causes an infinite loop in naive Bentley-Ottmann implementations when multiple segments intersect at a single coordinate?
- **Answer:** Repeatedly swapping identical pairs without grouping concurrent events at the same $(X, Y)$ coordinate. Grouping allows simultaneous bundle inversion and single-pass neighbor testing.

#### Flashcard 10
- **Question:** Under what geometric condition does Bentley-Ottmann perform worse than a naive $\mathcal{O}(N^2)$ nested loop?
- **Answer:** When the arrangement is dense and $K = \Theta(N^2)$ (e.g., $N$ horizontal lines crossing $N$ vertical lines). Bentley-Ottmann takes $\mathcal{O}(N^2 \log N)$ due to tree overhead, whereas naive nested loops run in $\mathcal{O}(N^2)$ with SIMD acceleration.

---

### 7.3 Daily Verification Checklist

- [x] Master the 5W1H theoretical foundation and Core Operations 5-Dimension Standard for the Sweep-Line paradigm.
- [x] Prove the asymptotic upper bound $\mathcal{O}((N + K) \log N)$ using Euler's planar formula and event queue amortized cost.
- [x] Implement the `BentleyOttmannSweepLineEngine` container from scratch in C# (.NET 8+) with zero heap allocations on query hot paths.
- [x] Verify duplicate intersection suppression and multi-segment vertex merging.
- [x] Implement the `ComputeSkyline` container and validate against standard benchmark cases.
- [x] Solve Klee's Measure rectangle area union problem using a segment tree sweep-line.
- [x] Validate all test cases using `Debug.Assert` in `Program.Main()` across orthogonal, diagonal, multi-segment, and disjoint arrangements.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 451 (Week 65)` |
| **Title** | Week 65 — Day 451: Sweep-Line Paradigm: Bentley-Ottmann Segment Intersection & Skyline Problem |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 65 Computational Geometry Foundations |
| **Direct Prerequisite** | [day-450-2d-convex-hulls-graham-scan-andrews-monotone](day-450-2d-convex-hulls-graham-scan-andrews-monotone.md) |
| **Primary Concrete Artifacts** | `for`, `Point2D`, `LineSegment2D`, `IntersectionResult` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `for`, `Point2D`, `LineSegment2D`, `IntersectionResult`.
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
| **Baseline Comparison** | Benchmark custom `for`, `Point2D`, `LineSegment2D`, `IntersectionResult` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store points/BVH nodes in flat struct arrays (`Span<Point2D>`), use Surface Area Heuristic (SAH) for BVH splits, and keep integer predicates branchless with `Int128`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
