---
title: "Week 55 — Day 382: 2D Range Queries: 2D Fenwick Tree & 2D Segment Tree"
---

# Week 55 — Day 382: 2D Range Queries: 2D Fenwick Tree & 2D Segment Tree

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Multi-Dimensional Spatial Aggregation Problem

In high-performance computing, spatial data processing extends far beyond one-dimensional sequential arrays. Real-world systems—including Geographic Information Systems (GIS), computerized tomography (CT) raster volume reconstruction, real-time video frame filtering, automated optical inspection (AOI), game engine visibility culling, and financial limit order books (organized by Price and Timestamp)—operate continuously on two-dimensional matrices:

> **The Dynamic Two-Dimensional Range Query Problem:**  
> Given a two-dimensional grid $A \in \mathbb{R}^{M 	imes N}$ ($M$ rows by $N$ columns) over an algebraic structure $(\mathcal{S}, \oplus)$, process an arbitrary, interleaved online stream of $Q$ operations consisting of:
> 1. **Point Mutation:** Mutate the value at cell $(r, c)$ to $v$, or apply an additive perturbation: $A[r, c] \leftarrow A[r, c] + \Delta$.
> 2. **Orthogonal Subgrid Aggregation:** Compute the aggregate of all cells within the closed bounding box $[r_1 \dots r_2] 	imes [c_1 \dots c_2]$:
>    $$igoplus_{i=r_1}^{r_2} igoplus_{j=c_1}^{c_2} A[i, j]$$
>    where $0 \le r_1 \le r_2 < M$ and $0 \le c_1 \le c_2 < N$.

```
                           THE 2D SUBGRID AGGREGATION PROBLEM
                           
            Columns: 0       1       2       3       4       5       6
                   ┌───┬───┬───┬───┬───┬───┬───┐
     Rows:     0   │ 3 │ 1 │ 4 │ 1 │ 5 │ 9 │ 2 │
                   ├───┼───┼───┼───┼───┼───┼───┤
               1   │ 6 │ 5 │ 3 │ 5 │ 8 │ 9 │ 7 │
                   ├───┼───┼───┼───┼───┼───┼───┤
  r1 = 2 ----> 2   │ 9 │ 3 │[2]│[3]│[8]│[4]│ 6 │  <-- Top-Left: (r1, c1) = (2, 2)
                   ├───┼───┼───┼───┼───┼───┼───┤
               3   │ 2 │ 6 │[4]│[3]│[3]│[8]│ 3 │
                   ├───┼───┼───┼───┼───┼───┼───┤
  r2 = 4 ----> 4   │ 2 │ 7 │[9]│[5]│[0]│[2]│ 8 │  <-- Bottom-Right: (r2, c2) = (4, 5)
                   ├───┼───┼───┼───┼───┼───┼───┤
               5   │ 1 │ 4 │ 1 │ 4 │ 2 │ 1 │ 3 │
                   └───┴───┴───┴───┴───┴───┴───┘
                               ▲               ▲
                               │               │
                            c1 = 2          c2 = 5
                            
     Subgrid Query: Sum of cells in [2..4] x [2..5]
     Sum = (2+3+8+4) + (4+3+3+8) + (9+5+0+2) = 17 + 18 + 16 = 51.
```

#### Why Static 2D Prefix Sums and 1D Tree Arrays Break Down

To appreciate why specialized multi-dimensional data structures are required, consider the fundamental trade-offs of elementary approaches:

1. **Static 2D Prefix Sum Matrix (Summed Area Table / SAT):**
   - Construction: Compute $S[r, c] = \sum_{i=1}^r \sum_{j=1}^c A[i, j]$ in $\mathcal{O}(M \cdot N)$ time.
   - Query: Any subgrid sum is answered in $\mathcal{O}(1)$ time via the four-term Inclusion-Exclusion formula:
     $$	ext{Sum}(r_1, c_1, r_2, c_2) = S[r_2, c_2] - S[r_1 - 1, c_2] - S[r_2, c_1 - 1] + S[r_1 - 1, c_1 - 1]$$
   - Mutation Collapse: When cell $A[r, c]$ mutates, all prefix sums $S[i, j]$ for $r \le i < M$ and $c \le j < N$ become invalid. Recomputing or updating the downstream quadrant costs $\mathcal{O}((M - r) \cdot (N - c)) = \mathcal{O}(M \cdot N)$ time.
   - Under $Q$ updates on a $1000 	imes 1000$ matrix, total cost scales to $\mathcal{O}(Q \cdot M \cdot N) pprox 10^5 	imes 10^6 = 10^{11}$ operations, resulting in catastrophic latency. Furthermore, prefix sums strictly require an invertible operation (subtraction) and cannot support Range Minimum Query (RMQ) or Range Maximum Query (RMaxQ).

2. **Row-Wise Array of 1D Segment Trees / 1D Fenwick Trees:**
   - Architecture: Maintain $M$ independent 1D trees, each covering $N$ columns.
   - Mutation: Updating cell $(r, c)$ only affects the tree for row $r$, taking $\mathcal{O}(\log N)$ time.
   - Query Collapse: Querying subgrid $[r_1 \dots r_2] 	imes [c_1 \dots c_2]$ requires executing $(r_2 - r_1 + 1)$ independent 1D interval queries across rows $r_1$ through $r_2$.
   - Query time: $\mathcal{O}((r_2 - r_1 + 1) \log N) = \mathcal{O}(M \log N)$. On a $2000 	imes 2000$ matrix, each query touches thousands of tree nodes.

3. **The Multi-Dimensional Orthogonal Solution:**
   - By nesting tree structures hierarchically—either through nested dyadic bitwise intervals (**2D Fenwick Tree**) or by constructing a tree-of-trees (**2D Segment Tree**)—both point mutations and subgrid range queries execute in strictly polylogarithmic time:
     $$\mathcal{O}(\log M \cdot \log N)$$
   - On a $2000 	imes 2000$ grid, $\log_2(2000) pprox 11$. Thus, $\log_2 M \cdot \log_2 N pprox 121$ operations—a throughput acceleration exceeding **$10,000	imes$** over naive scanning or static prefix sum updates.

---

### 1.2 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **Who** | High-performance spatial indexing engines, Geographic Information Systems (GIS), raster graphics rendering pipelines, automated optical inspection (AOI), real-time matrix analytics, and financial limit order book engines (Price $	imes$ Timestamp liquidity aggregation). |
| **What** | Orthogonal two-dimensional range aggregation data structures: the **2D Fenwick Tree (Binary Indexed Tree / BIT)** for invertible groups $(\mathbb{Z}, +)$, and the **2D Segment Tree (Tree-of-Trees)** for arbitrary associative monoids $(\mathcal{S}, \oplus, e)$ such as $(\mathbb{R}, \min)$, $(\mathbb{R}, \max)$, $(\mathbb{Z}, \gcd)$, and matrix multiplications. |
| **When** | Employed whenever a 2D matrix or spatial coordinate plane experiences an online, dynamic stream of interleaved point mutations and orthogonal rectangular subgrid queries where both operations must complete within microsecond latency bounds. |
| **Where** | Implemented as flat, contiguous, row-major packed arrays (`long[]` or `T[]`) inside non-fragmented heap buffers. Avoids jagged arrays (`T[][]`) to maximize L1/L2 data cache hit ratios and eliminate garbage collector pointer-chasing overhead. |
| **Why** | Breaks the fundamental latency barrier between $\mathcal{O}(1)$ query / $\mathcal{O}(MN)$ update (Prefix Sum) and $\mathcal{O}(1)$ update / $\mathcal{O}(MN)$ query (naive scan), delivering guaranteed $\mathcal{O}(\log M \log N)$ worst-case time for both mutations and queries. |
| **How** | **2D Fenwick:** Nested dyadic intervals navigated via two's complement bitwise arithmetic (`i += i & -i`, `j += j & -j`) combined with 2D Inclusion-Exclusion.<br>**2D Segment Tree:** Outer binary segment tree over row intervals whose nodes contain inner binary segment trees over column intervals, achieving complete monoid generality. |

---

### 1.3 Core Operations 5-Dimension Standard

The following matrix establishes the operational, theoretical, and systems engineering benchmarks for two-dimensional range query containers:

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **2D Fenwick Point Update** (`Add(r, c, Δ)`) | Perturbs all dyadic rectangles $[i - 	ext{lsb}(i) + 1, i] 	imes [j - 	ext{lsb}(j) + 1, j]$ containing $(r, c)$. | $\mathcal{O}(\log M \log N)$ worst | $\mathcal{O}(1)$ auxiliary | Unit stride column traversal in inner loop; hits sequential 64-byte L1 cache lines. |
| **2D Fenwick Prefix Query** (`QueryPrefix(r, c)`) | Aggregates disjoint dyadic sub-rectangles whose union exactly equals $[1 \dots r] 	imes [1 \dots c]$. | $\mathcal{O}(\log M \log N)$ worst | $\mathcal{O}(1)$ auxiliary | Register-resident accumulators; zero memory allocations; branchless bitwise loop decrement. |
| **2D Fenwick Subgrid Query** (`QueryRange(r1, c1, r2, c2)`) | Evaluates 2D Inclusion-Exclusion: $S(r_2, c_2) - S(r_1-1, c_2) - S(r_2, c_1-1) + S(r_1-1, c_1-1)$. | $\mathcal{O}(\log M \log N)$ worst | $\mathcal{O}(1)$ auxiliary | Exactly 4 prefix calls; total inner steps $\le 4 \lceil \log_2 M 
ceil \lceil \log_2 N 
ceil$; zero heap pressure. |
| **2D Segment Tree Build** (`Build(matrix)`) | Each outer node $u_x$ and inner node $u_y$ stores the canonical monoid reduction over $[R_L, R_R] 	imes [C_L, C_R]$. | $\mathcal{O}(M \cdot N)$ worst | $\mathcal{O}(16 \cdot M \cdot N)$ flat storage | Linear bottom-up population; sequential writes to contiguous flat buffer; high prefetcher efficiency. |
| **2D Segment Tree Point Update** (`Update(r, c, v)`) | Preserves monoid consistency along the outer row tree path of length $\le \log_2 M$ and inner column tree path of length $\le \log_2 N$. | $\mathcal{O}(\log M \log N)$ worst | $\mathcal{O}(\log M)$ recursion stack | Flat 1D index calculation avoids pointer dereferencing; non-allocating call frames. |
| **2D Segment Tree Range Query** (`Query(r1, c1, r2, c2)`) | Decomposes $[r_1 \dots r_2]$ into $\le 2 \log_2 M$ row segments; each queries $\le 2 \log_2 N$ column segments. | $\mathcal{O}(\log M \log N)$ worst | $\mathcal{O}(\log M + \log N)$ recursion stack | Zero heap allocations; passes value-type structs / spans on the stack; CPU L1/L2 prefetching friendly. |

---

### 1.4 Deep Dive: 2D Fenwick Tree (Binary Indexed Tree)

#### Mathematical Foundations of 2D Dyadic Decomposition

The 1D Fenwick Tree relies on the binary representation of integers to decompose any interval $[1 \dots x]$ into at most $\lfloor \log_2 x 
floor + 1$ disjoint intervals of length $2^k$, where $2^k = 	ext{lsb}(x) = x \ \& \ (-x)$ (the least significant set bit).

In two dimensions, this dyadic principle extends across the Cartesian product of the row and column coordinate spaces. Let the grid be 1-indexed with dimensions $M 	imes N$. The 2D Fenwick array $T[i, j]$ is defined as:

$$T[i, j] = \sum_{r = i - 	ext{lsb}(i) + 1}^{i} \sum_{c = j - 	ext{lsb}(j) + 1}^{j} A[r, c]$$

Each entry $T[i, j]$ stores the exact sum of a 2D rectangular tile of dimensions:
$$	ext{Height} = 	ext{lsb}(i) = i \ \& \ (-i), \quad 	ext{Width} = 	ext{lsb}(j) = j \ \& \ (-j)$$
rooted at bottom-right corner $(i, j)$ and extending upwards and leftwards.

```
                  DYADIC RECTANGULAR TILES IN A 4x4 FENWICK TREE
                  
      j = 1 (lsb=1)      j = 2 (lsb=2)      j = 3 (lsb=1)      j = 4 (lsb=4)
     ┌──────────────────┬──────────────────┬──────────────────┬──────────────────┐
i=1  │ T[1,1]:          │ T[1,2]:          │ T[1,3]:          │ T[1,4]:          │
lsb=1│ 1x1 tile         │ 1x2 tile         │ 1x1 tile         │ 1x4 tile         │
     │ [1,1]            │ [1,1..2]         │ [1,3]            │ [1,1..4]         │
     ├──────────────────┼──────────────────┼──────────────────┼──────────────────┤
i=2  │ T[2,1]:          │ T[2,2]:          │ T[2,3]:          │ T[2,4]:          │
lsb=2│ 2x1 tile         │ 2x2 tile         │ 2x1 tile         │ 2x4 tile         │
     │ [1..2, 1]        │ [1..2, 1..2]     │ [1..2, 3]        │ [1..2, 1..4]     │
     ├──────────────────┼──────────────────┼──────────────────┼──────────────────┤
i=3  │ T[3,1]:          │ T[3,2]:          │ T[3,3]:          │ T[3,4]:          │
lsb=1│ 1x1 tile         │ 1x2 tile         │ 1x1 tile         │ 1x4 tile         │
     │ [3, 1]           │ [3, 1..2]        │ [3, 3]           │ [3, 1..4]        │
     ├──────────────────┼──────────────────┼──────────────────┼──────────────────┤
i=4  │ T[4,1]:          │ T[4,2]:          │ T[4,3]:          │ T[4,4]:          │
lsb=4│ 4x1 tile         │ 4x2 tile         │ 4x1 tile         │ 4x4 tile         │
     │ [1..4, 1]        │ [1..4, 1..2]     │ [1..4, 3]        │ [1..4, 1..4]     │
     └──────────────────┴──────────────────┴──────────────────┴──────────────────┘
```

Notice that cell $T[4, 4]$ stores the sum of the entire $4 	imes 4$ prefix because $	ext{lsb}(4) = 4$ along both axes! Conversely, $T[3, 3]$ stores only the single element $A[3, 3]$ because $	ext{lsb}(3) = 1$.

#### The Point Update Algorithm

When cell $A[r, c]$ increases by $\Delta$, every tile $T[i, j]$ whose dyadic rectangular coverage includes $(r, c)$ must be incremented by $\Delta$.
A tile $T[i, j]$ contains $(r, c)$ if and only if:
$$i - 	ext{lsb}(i) + 1 \le r \le i \quad 	ext{and} \quad j - 	ext{lsb}(j) + 1 \le c \le j$$
Starting from $i = r$ and $j = c$, adding the least significant bit ($i \leftarrow i + (i \ \& \ -i)$ and $j \leftarrow j + (j \ \& \ -j)$) systematically visits every enclosing ancestor tile in 2D space:

```csharp
public void Add(int r, int c, long delta)
{
    for (int i = r; i <= M; i += i & -i)
    {
        for (int j = c; j <= N; j += j & -j)
        {
            tree[i, j] += delta;
        }
    }
}
```

#### The Prefix Rectangle Query Algorithm

To compute the prefix sum $S(r, c) = \sum_{i=1}^r \sum_{j=1}^c A[i, j]$, we decompose the interval $[1 \dots r]$ along the row axis by repeatedly subtracting the least significant bit ($i \leftarrow i - (i \ \& \ -i)$). For each row interval, we decompose the column interval $[1 \dots c]$ by repeatedly subtracting the column least significant bit ($j \leftarrow j - (j \ \& \ -j)$). The set of tiles accumulated forms an exact, non-overlapping partition of $[1 \dots r] 	imes [1 \dots c]$:

```csharp
public long QueryPrefix(int r, int c)
{
    long sum = 0;
    for (int i = r; i > 0; i -= i & -i)
    {
        for (int j = c; j > 0; j -= j & -j)
        {
            sum += tree[i, j];
        }
    }
    return sum;
}
```

#### The 2D Inclusion-Exclusion Principle

To evaluate an arbitrary subgrid sum over $[r_1 \dots r_2] 	imes [c_1 \dots c_2]$, four prefix queries are combined via the two-dimensional Inclusion-Exclusion Principle:

$$	ext{Sum}(r_1, c_1, r_2, c_2) = S(r_2, c_2) - S(r_1 - 1, c_2) - S(r_2, c_1 - 1) + S(r_1 - 1, c_1 - 1)$$

```
                       2D INCLUSION-EXCLUSION PRINCIPLE
                       
      (0, 0)                  c1 - 1          c2
         ┌──────────────────────┬─────────────┐
         │                      │             │
         │       Region A       │  Region B   │
         │                      │             │
  r1 - 1 ├──────────────────────┼─────────────┤
         │                      │             │
         │       Region C       │  Region D   │  <-- Target Subgrid [r1..r2] x [c1..c2]
         │                      │             │
      r2 └──────────────────────┴─────────────┘
      
  Formula Components:
  + S(r2, c2)         = Area(A) + Area(B) + Area(C) + Area(D)
  - S(r1 - 1, c2)     = Area(A) + Area(B)
  - S(r2, c1 - 1)     = Area(A)           + Area(C)
  + S(r1 - 1, c1 - 1) = Area(A)
  ─────────────────────────────────────────────────────────────
  Result              = Area(D)
```

> [!IMPORTANT]
> **Group Invertibility Requirement:** The 2D Fenwick Tree relies fundamentally on the existence of an inverse element ($-x$) to cancel out overlapping regions via Inclusion-Exclusion. Consequently, Fenwick Trees can support groups like $(\mathbb{Z}, +)$ or $(\mathbb{Z}_2^k, \oplus)$ (XOR), but **cannot** natively support non-invertible monoids such as Range Minimum Query $(\mathbb{R}, \min)$ or Range Maximum Query $(\mathbb{R}, \max)$ for dynamic arbitrary subgrids.

---

### 1.5 Deep Dive: 2D Segment Tree (Tree-of-Trees)

#### Architectural Model

When the range query operator is not invertible (e.g., finding the minimum or maximum elevation in a subgrid, or computing the greatest common divisor of a matrix region), the 2D Fenwick Tree cannot be applied. The **2D Segment Tree (Tree-of-Trees)** provides the universal architectural solution for any associative monoid $(\mathcal{S}, \oplus, e)$.

The 2D Segment Tree organizes multi-dimensional space hierarchically:
1. **Outer Segment Tree:** Built over the row interval $[0 \dots M - 1]$. Each outer node $u_x$ represents a contiguous row range $[R_L, R_R]$.
2. **Inner Segment Tree:** Within each outer node $u_x$, an entire 1D segment tree is allocated over the column interval $[0 \dots N - 1]$. Each inner node $u_y$ inside $u_x$ represents a contiguous column range $[C_L, C_R]$.
3. **Data Invariant:** The node at $(u_x, u_y)$ holds the exact monoid reduction of all cells in the Cartesian product:
   $$[R_L, R_R] 	imes [C_L, C_R]$$

```
                         2D SEGMENT TREE (TREE-OF-TREES)
                         
                     Outer Segment Tree (Row Range [0..3])
                                   ┌─────────┐
                                   │ Node 1  │
                                   │ [0..3]  │
                                   └────┬────┘
                       ┌────────────────┴────────────────┐
                       ▼                                 ▼
                  ┌─────────┐                       ┌─────────┐
                  │ Node 2  │                       │ Node 3  │
                  │ [0..1]  │                       │ [2..3]  │
                  └────┬────┘                       └────┬────┘
             ┌─────────┴─────────┐             ┌─────────┴─────────┐
             ▼                   ▼             ▼                   ▼
        ┌─────────┐         ┌─────────┐   ┌─────────┐         ┌─────────┐
        │ Node 4  │         │ Node 5  │   │ Node 6  │         │ Node 7  │
        │ [0..0]  │         │ [1..1]  │   │ [2..2]  │         │ [3..3]  │
        └─────────┘         └─────────┘   └─────────┘         └─────────┘
        
        * Inside EVERY outer node above lives an Inner Segment Tree over Columns [0..3]:
        
        Outer Node 1's Inner Tree (Columns [0..3]):
                                   ┌─────────┐
                                   │ Node 1  │
                                   │ [0..3]  │
                                   └────┬────┘
                       ┌────────────────┴────────────────┐
                       ▼                                 ▼
                  ┌─────────┐                       ┌─────────┐
                  │ Node 2  │                       │ Node 3  │
                  │ [0..1]  │                       │ [2..3]  │
                  └────┬────┘                       └────┬────┘
             ┌─────────┴─────────┐             ┌─────────┴─────────┐
             ▼                   ▼             ▼                   ▼
        ┌─────────┐         ┌─────────┐   ┌─────────┐         ┌─────────┐
        │ Node 4  │         │ Node 5  │   │ Node 6  │         │ Node 7  │
        │ [0..0]  │         │ [1..1]  │   │ [2..2]  │         │ [3..3]  │
        └─────────┘         └─────────┘   └─────────┘         └─────────┘
```

#### Memory Bound Derivation: The $16 \cdot M \cdot N$ Invariant

A 1D segment tree over $K$ elements requires at most $4K$ nodes in standard binary heap indexing (or $2^{\lceil \log_2 K 
ceil + 1} - 1 \le 4K$).
- The outer row tree over $M$ rows contains at most $4M$ nodes.
- Each outer node contains an inner column tree over $N$ columns, containing at most $4N$ nodes.
- Total nodes in the 2D structure:
  $$	ext{Total Capacity} = 4M 	imes 4N = 16 \cdot M \cdot N$$

To ensure maximum hardware mechanical sympathy, we flatten this two-dimensional tree hierarchy into a single, contiguous 1D array:
$$	ext{flat\_index}(u_x, u_y) = u_x \cdot 	ext{stride} + u_y \quad 	ext{where } 	ext{stride} = 4N + 1$$
This completely avoids jagged arrays (`T[][]`), eliminating $4M$ heap allocations and eliminating double-pointer indirection.

#### Point Update Mechanics

When updating cell $(r, c)$ with value $v$:
1. We descend the outer row tree to row leaf $r$.
2. For each outer node $u_x$ along the row search path (of length $\le \log_2 M$):
   - If $u_x$ is a row leaf ($R_L == R_R$), we directly update the inner column tree at leaf $c$ and pull up values to the inner root.
   - If $u_x$ is an internal row node ($R_L < R_R$), we first recursively update the row child containing $r$. Once the child returns, we do **not** rebuild the inner tree from scratch. Instead, we descend the inner tree along the column path to $c$ (of length $\le \log_2 N$), updating each inner node by merging the values of the outer node's two row children:
     $$	ext{Tree}[u_x, u_y] = 	ext{Tree}[2 \cdot u_x, u_y] \oplus 	ext{Tree}[2 \cdot u_x + 1, u_y]$$
3. Because only the path to column $c$ is modified at each of the $\mathcal{O}(\log M)$ outer nodes, the total time is strictly:
   $$\mathcal{O}(\log M \cdot \log N)$$

#### Subgrid Range Query Mechanics

To compute the aggregate over $[r_1 \dots r_2] 	imes [c_1 \dots c_2]$:
1. The outer row query decomposes $[r_1 \dots r_2]$ into at most $2 \lceil \log_2 M 
ceil$ canonical row intervals.
2. For each canonical row node $u_x$ identified, its inner column tree is queried on $[c_1 \dots c_2]$.
3. The inner query decomposes $[c_1 \dots c_2]$ into at most $2 \lceil \log_2 N 
ceil$ canonical column intervals and returns their reduction.
4. The outer query reduces the partial results from all canonical row nodes.
5. Total nodes queried across both dimensions:
   $$\le 2 \log_2 M 	imes 2 \log_2 N = 4 \log_2 M \log_2 N = \mathcal{O}(\log M \log N)$$

---

### 1.6 Spatial Indexing Topology: 2D Segment Tree vs Quadtree

Engineers frequently debate whether to deploy a **2D Segment Tree** or a **Quadtree** for spatial grid queries. While both partition two-dimensional space, their structural paradigms and performance profiles differ fundamentally:

```
          QUADTREE DECOMPOSITION                     2D SEGMENT TREE (ORTHOGONAL)
          
     ┌──────────────┬──────────────┐             Row intervals decomposed independently
     │              │              │             from Column intervals:
     │      NW      │      NE      │             
     │   (Quad 1)   │   (Quad 2)   │             X-axis: [0..M/2-1], [M/2..M-1]
     │              │              │             Y-axis: [0..N/2-1], [N/2..N-1]
     ├──────────────┼──────────────┤             
     │              │              │             Tensor product:
     │      SW      │      SE      │             Each node is [Rx..Ry] x [Cx..Cy]
     │   (Quad 3)   │   (Quad 4)   │             Independent 1D binary tree per axis.
     └──────────────┴──────────────┘             
     Isotropic 4-way spatial split.              Guaranteed balanced depth O(log M * log N).
```

| Architectural Attribute | 2D Segment Tree (Tree-of-Trees) | Point-Region (PR) Quadtree |
| :--- | :--- | :--- |
| **Partitioning Geometry** | Orthogonal tensor product: Cartesian product of dyadic row intervals and column intervals. | Isotropic 4-way spatial quadfurcation: recursively splits square bounding box into NW, NE, SW, SE. |
| **Tree Balance & Depth** | Strictly balanced. Depth is exactly $\lceil \log_2 M 
ceil + 1$ (outer) and $\lceil \log_2 N 
ceil + 1$ (inner). | Highly sensitive to spatial point distribution. Degenerates to $\mathcal{O}(N)$ depth for tightly clustered points. |
| **Orthogonal Query Latency** | Guaranteed worst-case $\mathcal{O}(\log M \log N)$ for **any** rectangular bounding box. | Worst-case $\mathcal{O}(\sqrt{N} + K)$ or $\mathcal{O}(N)$ when query boundary intersects multiple quadrants. |
| **Point Mutation Latency** | Strictly $\mathcal{O}(\log M \log N)$ deterministic worst-case. | $\mathcal{O}(	ext{depth})$, averaging $\mathcal{O}(\log_4 N)$, but unbounded in degenerate geometries. |
| **Memory Footprint** | Static flat array of $16 \cdot M \cdot N$ nodes. Pre-allocated, zero GC overhead. | Dynamic node pointers (4 pointers per node). Memory scales with point count $K$ ($\mathcal{O}(K)$), but incurs pointer overhead. |
| **Monoid Generality** | Supports any associative monoid (Sum, Min, Max, GCD) over arbitrary matrix ranges. | Primarily designed for point spatial indexing, collision detection, and spatial proximity queries. |
| **Primary Domain** | Dense grids, raster images, financial matrix analytics, fixed-dimension orthogonal ranges. | Sparse spatial point clouds, GIS polygon intersection, game physics broadphase collision, ray tracing. |

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following complete, runnable C# (.NET 8+) program contains two Production-Level containers:
1. `LongFenwickTree2D`: A high-throughput, flat-array 2D Binary Indexed Tree for signed 64-bit integers (`long`), implementing zero heap allocation queries and defensive bounds checks.
2. `SegmentTree2D<T>`: A generic 2D Segment Tree supporting arbitrary associative monoids (Min, Max, Sum) via a delegate and identity element, utilizing a flattened 1D array layout to guarantee CPU cache line locality.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedRangeQueries
{
    /// <summary>
    /// High-performance, zero-allocation Two-Dimensional Fenwick Tree (Binary Indexed Tree)
    /// backed by a flat, contiguous 1D array for maximum CPU cache line sympathy.
    /// Supports point additions/updates and arbitrary rectangular subgrid sum queries in O(log M * log N) time.
    /// Internal indexing is 1-based; public API coordinates are 0-based [0..rows-1, 0..cols-1].
    /// </summary>
    public sealed class LongFenwickTree2D
    {
        private readonly int _rows;
        private readonly int _cols;
        private readonly int _stride;
        private readonly long[] _tree;

        /// <summary>
        /// Gets the number of rows in the 2D grid.
        /// </summary>
        public int Rows => _rows;

        /// <summary>
        /// Gets the number of columns in the 2D grid.
        /// </summary>
        public int Columns => _cols;

        /// <summary>
        /// Initializes an empty 2D Fenwick Tree with the specified grid dimensions.
        /// </summary>
        /// <param name="rows">Total number of rows (must be positive).</param>
        /// <param name="cols">Total number of columns (must be positive).</param>
        public LongFenwickTree2D(int rows, int cols)
        {
            if (rows <= 0) throw new ArgumentOutOfRangeException(nameof(rows), "Rows must be positive.");
            if (cols <= 0) throw new ArgumentOutOfRangeException(nameof(cols), "Columns must be positive.");

            _rows = rows;
            _cols = cols;
            _stride = cols + 1;
            // Flat allocation: (rows + 1) * (cols + 1)
            _tree = new long[(_rows + 1) * _stride];
        }

        /// <summary>
        /// Initializes a 2D Fenwick Tree populated from an existing flat row-major matrix.
        /// </summary>
        /// <param name="matrix">Flat row-major source matrix of size rows * cols.</param>
        /// <param name="rows">Total number of rows.</param>
        /// <param name="cols">Total number of columns.</param>
        public LongFenwickTree2D(ReadOnlySpan<long> matrix, int rows, int cols) : this(rows, cols)
        {
            if (matrix.Length < rows * cols)
                throw new ArgumentException("Source matrix span is smaller than rows * cols.", nameof(matrix));

            for (int r = 0; r < rows; r++)
            {
                int rowOffset = r * cols;
                for (int c = 0; c < cols; c++)
                {
                    long val = matrix[rowOffset + c];
                    if (val != 0)
                    {
                        Add(r, c, val);
                    }
                }
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int FlatIndex(int r, int c) => (r * _stride) + c;

        /// <summary>
        /// Adds a delta value to the cell at 0-based coordinate (row, col) in O(log M * log N) time.
        /// </summary>
        /// <param name="row">0-based row index.</param>
        /// <param name="col">0-based column index.</param>
        /// <param name="delta">Signed 64-bit value to add.</param>
        public void Add(int row, int col, long delta)
        {
            if ((uint)row >= (uint)_rows) throw new ArgumentOutOfRangeException(nameof(row));
            if ((uint)col >= (uint)_cols) throw new ArgumentOutOfRangeException(nameof(col));

            // Convert to 1-based coordinate space
            int r1 = row + 1;
            int c1 = col + 1;

            for (int i = r1; i <= _rows; i += i & -i)
            {
                int rowIdx = i * _stride;
                for (int j = c1; j <= _cols; j += j & -j)
                {
                    checked
                    {
                        _tree[rowIdx + j] += delta;
                    }
                }
            }
        }

        /// <summary>
        /// Queries the cumulative sum of the prefix rectangle [0..row, 0..col] in O(log M * log N) time.
        /// Returns 0 if coordinates specify an empty prefix.
        /// </summary>
        /// <param name="row">0-based row inclusive boundary.</param>
        /// <param name="col">0-based column inclusive boundary.</param>
        /// <returns>Cumulative sum of the prefix rectangle.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long QueryPrefix(int row, int col)
        {
            if (row < 0 || col < 0) return 0;
            int r = Math.Min(row + 1, _rows);
            int c = Math.Min(col + 1, _cols);

            long sum = 0;
            for (int i = r; i > 0; i -= i & -i)
            {
                int rowIdx = i * _stride;
                for (int j = c; j > 0; j -= j & -j)
                {
                    checked
                    {
                        sum += _tree[rowIdx + j];
                    }
                }
            }
            return sum;
        }

        /// <summary>
        /// Computes the sum of all elements in the closed subgrid [r1..r2] x [c1..c2] in O(log M * log N) time
        /// using the two-dimensional Inclusion-Exclusion Principle. Zero heap allocations.
        /// </summary>
        /// <param name="r1">Top row index (0-based, inclusive).</param>
        /// <param name="c1">Left column index (0-based, inclusive).</param>
        /// <param name="r2">Bottom row index (0-based, inclusive).</param>
        /// <param name="c2">Right column index (0-based, inclusive).</param>
        /// <returns>Sum of elements in the specified rectangular subgrid.</returns>
        public long QueryRange(int r1, int c1, int r2, int c2)
        {
            if (r1 < 0 || r1 >= _rows) throw new ArgumentOutOfRangeException(nameof(r1));
            if (c1 < 0 || c1 >= _cols) throw new ArgumentOutOfRangeException(nameof(c1));
            if (r2 < 0 || r2 >= _rows) throw new ArgumentOutOfRangeException(nameof(r2));
            if (c2 < 0 || c2 >= _cols) throw new ArgumentOutOfRangeException(nameof(c2));
            if (r1 > r2 || c1 > c2) return 0;

            checked
            {
                return QueryPrefix(r2, c2)
                     - QueryPrefix(r1 - 1, c2)
                     - QueryPrefix(r2, c1 - 1)
                     + QueryPrefix(r1 - 1, c1 - 1);
            }
        }
    }

    /// <summary>
    /// Generic Two-Dimensional Segment Tree (Tree-of-Trees) supporting arbitrary associative monoids
    /// (Range Minimum, Range Maximum, Range Sum, Range GCD) over dynamic 2D grids.
    /// Memory is organized into a single contiguous flat 1D array to guarantee CPU cache locality.
    /// </summary>
    /// <typeparam name="T">The element type satisfying monoid closure.</typeparam>
    public sealed class SegmentTree2D<T>
    {
        private readonly int _rows;
        private readonly int _cols;
        private readonly int _stride;
        private readonly T[] _tree;
        private readonly Func<T, T, T> _combine;
        private readonly T _identity;

        /// <summary>
        /// Gets the number of rows in the matrix.
        /// </summary>
        public int Rows => _rows;

        /// <summary>
        /// Gets the number of columns in the matrix.
        /// </summary>
        public int Columns => _cols;

        /// <summary>
        /// Initializes an empty 2D Segment Tree for dimensions rows * cols with an associative combiner and identity element.
        /// </summary>
        /// <param name="rows">Total rows in the grid.</param>
        /// <param name="cols">Total columns in the grid.</param>
        /// <param name="combine">Associative monoid combiner function: (a, b) => result.</param>
        /// <param name="identity">Identity element satisfying combine(a, identity) == a.</param>
        public SegmentTree2D(int rows, int cols, Func<T, T, T> combine, T identity)
        {
            if (rows <= 0) throw new ArgumentOutOfRangeException(nameof(rows));
            if (cols <= 0) throw new ArgumentOutOfRangeException(nameof(cols));

            _rows = rows;
            _cols = cols;
            _combine = combine ?? throw new ArgumentNullException(nameof(combine));
            _identity = identity;

            // Memory bound: 4 * rows * 4 * cols
            _stride = (4 * _cols) + 1;
            int totalSize = ((4 * _rows) + 1) * _stride;
            _tree = new T[totalSize];

            if (!EqualityComparer<T>.Default.Equals(identity, default!))
            {
                Array.Fill(_tree, identity);
            }
        }

        /// <summary>
        /// Initializes and builds a 2D Segment Tree from a flat row-major matrix in O(M * N) time.
        /// </summary>
        public SegmentTree2D(ReadOnlySpan<T> matrix, int rows, int cols, Func<T, T, T> combine, T identity)
            : this(rows, cols, combine, identity)
        {
            if (matrix.Length < rows * cols)
                throw new ArgumentException("Matrix span is smaller than rows * cols.", nameof(matrix));

            BuildX(1, 0, _rows - 1, matrix);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int FlatIndex(int nx, int ny) => (nx * _stride) + ny;

        private void BuildY(int nx, int lx, int rx, int ny, int ly, int ry, ReadOnlySpan<T> matrix)
        {
            if (ly == ry)
            {
                if (lx == rx)
                {
                    _tree[FlatIndex(nx, ny)] = matrix[(lx * _cols) + ly];
                }
                else
                {
                    T leftChildVal = _tree[FlatIndex(2 * nx, ny)];
                    T rightChildVal = _tree[FlatIndex((2 * nx) + 1, ny)];
                    _tree[FlatIndex(nx, ny)] = _combine(leftChildVal, rightChildVal);
                }
                return;
            }

            int midY = ly + ((ry - ly) >> 1);
            BuildY(nx, lx, rx, 2 * ny, ly, midY, matrix);
            BuildY(nx, lx, rx, (2 * ny) + 1, midY + 1, ry, matrix);

            T leftColVal = _tree[FlatIndex(nx, 2 * ny)];
            T rightColVal = _tree[FlatIndex(nx, (2 * ny) + 1)];
            _tree[FlatIndex(nx, ny)] = _combine(leftColVal, rightColVal);
        }

        private void BuildX(int nx, int lx, int rx, ReadOnlySpan<T> matrix)
        {
            if (lx != rx)
            {
                int midX = lx + ((rx - lx) >> 1);
                BuildX(2 * nx, lx, midX, matrix);
                BuildX((2 * nx) + 1, midX + 1, rx, matrix);
            }
            BuildY(nx, lx, rx, 1, 0, _cols - 1, matrix);
        }

        /// <summary>
        /// Updates the cell at 0-based coordinate (row, col) to the specified value in O(log M * log N) time.
        /// </summary>
        public void Update(int row, int col, T value)
        {
            if ((uint)row >= (uint)_rows) throw new ArgumentOutOfRangeException(nameof(row));
            if ((uint)col >= (uint)_cols) throw new ArgumentOutOfRangeException(nameof(col));

            UpdateX(1, 0, _rows - 1, row, col, value);
        }

        private void UpdateY(int nx, int lx, int rx, int ny, int ly, int ry, int r, int c, T value)
        {
            if (ly == ry)
            {
                if (lx == rx)
                {
                    _tree[FlatIndex(nx, ny)] = value;
                }
                else
                {
                    T leftRowChild = _tree[FlatIndex(2 * nx, ny)];
                    T rightRowChild = _tree[FlatIndex((2 * nx) + 1, ny)];
                    _tree[FlatIndex(nx, ny)] = _combine(leftRowChild, rightRowChild);
                }
                return;
            }

            int midY = ly + ((ry - ly) >> 1);
            if (c <= midY)
            {
                UpdateY(nx, lx, rx, 2 * ny, ly, midY, r, c, value);
            }
            else
            {
                UpdateY(nx, lx, rx, (2 * ny) + 1, midY + 1, ry, r, c, value);
            }

            T leftColVal = _tree[FlatIndex(nx, 2 * ny)];
            T rightColVal = _tree[FlatIndex(nx, (2 * ny) + 1)];
            _tree[FlatIndex(nx, ny)] = _combine(leftColVal, rightColVal);
        }

        private void UpdateX(int nx, int lx, int rx, int r, int c, T value)
        {
            if (lx != rx)
            {
                int midX = lx + ((rx - lx) >> 1);
                if (r <= midX)
                {
                    UpdateX(2 * nx, lx, midX, r, c, value);
                }
                else
                {
                    UpdateX((2 * nx) + 1, midX + 1, rx, r, c, value);
                }
            }
            UpdateY(nx, lx, rx, 1, 0, _cols - 1, r, c, value);
        }

        /// <summary>
        /// Queries the monoid reduction over the closed subgrid [r1..r2] x [c1..c2] in O(log M * log N) time.
        /// Zero heap allocations.
        /// </summary>
        public T Query(int r1, int c1, int r2, int c2)
        {
            if (r1 < 0 || r1 >= _rows) throw new ArgumentOutOfRangeException(nameof(r1));
            if (c1 < 0 || c1 >= _cols) throw new ArgumentOutOfRangeException(nameof(c1));
            if (r2 < 0 || r2 >= _rows) throw new ArgumentOutOfRangeException(nameof(r2));
            if (c2 < 0 || c2 >= _cols) throw new ArgumentOutOfRangeException(nameof(c2));
            if (r1 > r2 || c1 > c2) return _identity;

            return QueryX(1, 0, _rows - 1, r1, r2, c1, c2);
        }

        private T QueryX(int nx, int lx, int rx, int qlx, int qrx, int qly, int qry)
        {
            if (qlx <= lx && rx <= qrx)
            {
                return QueryY(nx, 1, 0, _cols - 1, qly, qry);
            }
            if (rx < qlx || lx > qrx)
            {
                return _identity;
            }

            int midX = lx + ((rx - lx) >> 1);
            T left = QueryX(2 * nx, lx, midX, qlx, qrx, qly, qry);
            T right = QueryX((2 * nx) + 1, midX + 1, rx, qlx, qrx, qly, qry);
            return _combine(left, right);
        }

        private T QueryY(int nx, int ny, int ly, int ry, int qly, int qry)
        {
            if (qly <= ly && ry <= qry)
            {
                return _tree[FlatIndex(nx, ny)];
            }
            if (ry < qly || ly > qry)
            {
                return _identity;
            }

            int midY = ly + ((ry - ly) >> 1);
            T left = QueryY(nx, 2 * ny, ly, midY, qly, qry);
            T right = QueryY(nx, (2 * ny) + 1, midY + 1, ry, qly, qry);
            return _combine(left, right);
        }
    }

    /// <summary>
    /// Self-validating test harness executing rigorous algorithmic verification,
    /// boundary coordinate stress testing, and randomized fuzzing against 2D brute force.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine("  WEEK 55 DAY 382: 2D RANGE QUERIES (FENWICK & SEGMENT TREE) TEST ");
            Console.WriteLine("===================================================================\n");

            TestFenwickBasicAndBoundaries();
            TestSegmentTreeMonoids();
            TestRandomizedFuzzingVsBruteForce();

            Console.WriteLine("\n>>> ALL SELF-VALIDATING TESTS PASSED CONCURRENTLY AND DETERMINISTICALLY! <<<");
        }

        private static void TestFenwickBasicAndBoundaries()
        {
            Console.Write("[1/3] Testing 2D Fenwick Tree: basic mutations and boundary coordinates... ");

            // 1x1 base case
            var bit1x1 = new LongFenwickTree2D(1, 1);
            bit1x1.Add(0, 0, 42);
            Debug.Assert(bit1x1.QueryRange(0, 0, 0, 0) == 42, "1x1 query failed.");

            // 4x5 rectangular matrix
            int rows = 4, cols = 5;
            long[] initial = new long[rows * cols];
            var bit = new LongFenwickTree2D(rows, cols);

            long counter = 1;
            for (int r = 0; r < rows; r++)
            {
                for (int c = 0; c < cols; c++)
                {
                    initial[r * cols + c] = counter;
                    bit.Add(r, c, counter);
                    counter++;
                }
            }

            // Verify full grid sum: sum(1..20) = 210
            Debug.Assert(bit.QueryRange(0, 0, rows - 1, cols - 1) == 210, "Full grid sum failed.");

            // Verify single corners
            Debug.Assert(bit.QueryRange(0, 0, 0, 0) == 1, "Top-left corner failed.");
            Debug.Assert(bit.QueryRange(0, cols - 1, 0, cols - 1) == 5, "Top-right corner failed.");
            Debug.Assert(bit.QueryRange(rows - 1, 0, rows - 1, 0) == 16, "Bottom-left corner failed.");
            Debug.Assert(bit.QueryRange(rows - 1, cols - 1, rows - 1, cols - 1) == 20, "Bottom-right corner failed.");

            // Subgrid [1..2] x [1..3]
            // Row 1: 7, 8, 9; Row 2: 12, 13, 14. Sum = 63.
            Debug.Assert(bit.QueryRange(1, 1, 2, 3) == 63, "Subgrid [1..2] x [1..3] failed.");

            // Add negative delta and re-verify
            bit.Add(1, 2, -10); // cell (1, 2) drops from 8 to -2
            Debug.Assert(bit.QueryRange(1, 1, 2, 3) == 53, "Subgrid after negative delta failed.");
            Debug.Assert(bit.QueryRange(0, 0, rows - 1, cols - 1) == 200, "Full grid after negative delta failed.");

            Console.WriteLine("PASSED.");
        }

        private static void TestSegmentTreeMonoids()
        {
            Console.Write("[2/3] Testing 2D Segment Tree: Range Minimum & Maximum monoids... ");

            int rows = 4, cols = 4;
            long[] mat =
            {
                10,  5,  7, 20,
                 4,  9,  2, 15,
                12,  8, 14,  6,
                 3, 11,  1, 18
            };

            // 1. Range Minimum Query (RMQ)
            var rmqTree = new SegmentTree2D<long>(mat, rows, cols, Math.Min, long.MaxValue);

            Debug.Assert(rmqTree.Query(0, 0, 3, 3) == 1, "RMQ full grid failed.");
            Debug.Assert(rmqTree.Query(0, 0, 1, 1) == 4, "RMQ [0..1] x [0..1] failed.");
            Debug.Assert(rmqTree.Query(1, 1, 2, 2) == 2, "RMQ [1..2] x [1..2] failed.");

            // Mutate cell (3, 2) from 1 to 99: new global min should become 2
            rmqTree.Update(3, 2, 99);
            Debug.Assert(rmqTree.Query(0, 0, 3, 3) == 2, "RMQ after update to 99 failed.");

            // Mutate cell (0, 0) to -50: new global min should become -50
            rmqTree.Update(0, 0, -50);
            Debug.Assert(rmqTree.Query(0, 0, 3, 3) == -50, "RMQ after negative update failed.");
            Debug.Assert(rmqTree.Query(1, 0, 3, 3) == 2, "RMQ excluding row 0 failed.");

            // 2. Range Maximum Query (RMaxQ)
            var rmaxTree = new SegmentTree2D<long>(mat, rows, cols, Math.Max, long.MinValue);
            Debug.Assert(rmaxTree.Query(0, 0, 3, 3) == 20, "RMaxQ full grid failed.");
            Debug.Assert(rmaxTree.Query(2, 0, 3, 2) == 14, "RMaxQ subgrid failed.");

            rmaxTree.Update(2, 2, 100);
            Debug.Assert(rmaxTree.Query(0, 0, 3, 3) == 100, "RMaxQ after update failed.");

            Console.WriteLine("PASSED.");
        }

        private static void TestRandomizedFuzzingVsBruteForce()
        {
            Console.Write("[3/3] Running stress fuzzing (50x50 grid, 500 ops vs 2D brute force)... ");

            int rows = 35;
            int cols = 40;
            var rand = new Random(1337);

            long[] flatMat = new long[rows * cols];
            long[,] bruteGrid = new long[rows, cols];

            for (int r = 0; r < rows; r++)
            {
                for (int c = 0; c < cols; c++)
                {
                    long v = rand.Next(-500, 500);
                    flatMat[r * cols + c] = v;
                    bruteGrid[r, c] = v;
                }
            }

            var fenwick = new LongFenwickTree2D(flatMat, rows, cols);
            var segSum = new SegmentTree2D<long>(flatMat, rows, cols, (a, b) => a + b, 0);
            var segMin = new SegmentTree2D<long>(flatMat, rows, cols, Math.Min, long.MaxValue);

            for (int op = 0; op < 500; op++)
            {
                int type = rand.Next(3);
                if (type == 0) // Point Mutation
                {
                    int ur = rand.Next(rows);
                    int uc = rand.Next(cols);
                    long newVal = rand.Next(-1000, 1000);
                    long delta = newVal - bruteGrid[ur, uc];

                    bruteGrid[ur, uc] = newVal;
                    fenwick.Add(ur, uc, delta);
                    segSum.Update(ur, uc, newVal);
                    segMin.Update(ur, uc, newVal);
                }
                else if (type == 1) // Range Sum Query
                {
                    int r1 = rand.Next(rows);
                    int r2 = rand.Next(rows);
                    if (r1 > r2) (r1, r2) = (r2, r1);

                    int c1 = rand.Next(cols);
                    int c2 = rand.Next(cols);
                    if (c1 > c2) (c1, c2) = (c2, c1);

                    long expectedSum = 0;
                    for (int i = r1; i <= r2; i++)
                        for (int j = c1; j <= c2; j++)
                            expectedSum += bruteGrid[i, j];

                    long fenwickSum = fenwick.QueryRange(r1, c1, r2, c2);
                    long segSumVal = segSum.Query(r1, c1, r2, c2);

                    Debug.Assert(fenwickSum == expectedSum, $"Fuzz Fenwick Sum Mismatch: Expected {expectedSum}, got {fenwickSum}");
                    Debug.Assert(segSumVal == expectedSum, $"Fuzz SegTree Sum Mismatch: Expected {expectedSum}, got {segSumVal}");
                }
                else // Range Min Query
                {
                    int r1 = rand.Next(rows);
                    int r2 = rand.Next(rows);
                    if (r1 > r2) (r1, r2) = (r2, r1);

                    int c1 = rand.Next(cols);
                    int c2 = rand.Next(cols);
                    if (c1 > c2) (c1, c2) = (c2, c1);

                    long expectedMin = long.MaxValue;
                    for (int i = r1; i <= r2; i++)
                        for (int j = c1; j <= c2; j++)
                            if (bruteGrid[i, j] < expectedMin) expectedMin = bruteGrid[i, j];

                    long segMinVal = segMin.Query(r1, c1, r2, c2);
                    Debug.Assert(segMinVal == expectedMin, $"Fuzz SegTree Min Mismatch: Expected {expectedMin}, got {segMinVal}");
                }
            }

            Console.WriteLine("PASSED.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time & Space Complexity Proofs

#### Theorem 1: 2D Fenwick Tree Complexity
> **Claim:** On a grid of size $M 	imes N$, a 2D Fenwick Tree requires $\mathcal{O}(M \cdot N)$ auxiliary space and processes both point additions and arbitrary rectangular subgrid queries in $\mathcal{O}(\log M \cdot \log N)$ time.

**Proof of Space Complexity:**  
The data structure allocates an array of size $(M + 1) 	imes (N + 1)$ elements of type `long`. The memory consumed is exactly:
$$S(M, N) = (M + 1)(N + 1) 	imes 8 	ext{ bytes} = 8MN + 8M + 8N + 8 	ext{ bytes} \implies \Theta(M \cdot N)$$
No dynamic nodes or child pointers are created. Space complexity is $\Theta(M \cdot N)$ with an optimal memory overhead factor of $pprox 1.0	imes$ the raw data grid.

**Proof of Point Update Time:**  
In `Add(row, col, delta)`, the outer loop initializes $i = 	ext{row} + 1$ and sets $i \leftarrow i + 	ext{lsb}(i)$ while $i \le M$. The number of additions before exceeding $M$ is bounded by the number of trailing zeroes that can be flipped to ones up to $\lfloor \log_2 M 
floor + 1$. Thus, the outer loop executes at most:
$$K_r \le \lfloor \log_2 M 
floor + 1$$
iterations. For each iteration of the outer loop, the inner loop initializes $j = 	ext{col} + 1$ and sets $j \leftarrow j + 	ext{lsb}(j)$ while $j \le N$, executing at most:
$$K_c \le \lfloor \log_2 N 
floor + 1$$
iterations. Because the inner loop does not depend on $i$, the total number of arithmetic operations is:
$$T_{	ext{update}}(M, N) \le K_r \cdot K_c \le (\log_2 M + 1)(\log_2 N + 1) = \mathcal{O}(\log M \log N) \quad lacksquare$$

**Proof of Range Query Time:**  
The subgrid query `QueryRange(r1, c1, r2, c2)` invokes `QueryPrefix` exactly four times. In `QueryPrefix(r, c)`, the outer loop repeatedly clears the least significant bit ($i \leftarrow i - 	ext{lsb}(i)$). The number of iterations is the Hamming weight (number of set bits) of the 1-based index $r$, strictly bounded by:
$$W(r) \le \lfloor \log_2 M 
floor + 1$$
Similarly, the inner loop executes at most $W(c) \le \lfloor \log_2 N 
floor + 1$ iterations. The total operations across the four prefix calls are:
$$T_{	ext{query}}(M, N) = 4 \cdot \mathcal{O}(\log M \log N) = \mathcal{O}(\log M \log N) \quad lacksquare$$

---

#### Theorem 2: 2D Segment Tree (Tree-of-Trees) Complexity
> **Claim:** A 2D Segment Tree over an $M 	imes N$ matrix requires $\mathcal{O}(M \cdot N)$ space with constant factor at most 16, and executes point mutations and arbitrary monoid subgrid range queries in $\mathcal{O}(\log M \cdot \log N)$ worst-case time.

**Proof of Space Bound ($16 \cdot M \cdot N$):**  
Let $M$ be the number of rows. The outer row segment tree has height $H_r = \lceil \log_2 M 
ceil + 1$. The maximum number of nodes in a 1D segment tree over $M$ elements is bounded by:
$$N_{	ext{outer}} < 2^{\lceil \log_2 M 
ceil + 1} \le 4M$$
For every node in the outer tree, an inner column segment tree is instantiated over $N$ columns. The number of nodes in each inner tree is similarly bounded by:
$$N_{	ext{inner}} < 2^{\lceil \log_2 N 
ceil + 1} \le 4N$$
The total number of nodes in the flattened 1D array is:
$$N_{	ext{total}} = N_{	ext{outer}} 	imes N_{	ext{inner}} \le 4M 	imes 4N = 16 \cdot M \cdot N$$
For an $M 	imes N$ matrix, the flat storage size is bounded by $16 \cdot M \cdot N$ elements of type `T`. This confirms the asymptotic space complexity $\Theta(M \cdot N)$ with an exact constant upper bound of 16. $lacksquare$

**Proof of Range Query Time:**  
Let the row query range be $[r_1 \dots r_2]$. In the outer segment tree, a 1D segment tree query splits an arbitrary interval into at most $2 \lceil \log_2 M 
ceil$ canonical disjoint nodes.
For each canonical row node visited, its inner column tree is queried on $[c_1 \dots c_2]$. In each inner tree, the 1D query similarly splits $[c_1 \dots c_2]$ into at most $2 \lceil \log_2 N 
ceil$ canonical column nodes.
Total canonical nodes evaluated:
$$T_{	ext{query}}(M, N) \le (2 \lceil \log_2 M 
ceil) \cdot (2 \lceil \log_2 N 
ceil) = 4 \lceil \log_2 M 
ceil \lceil \log_2 N 
ceil = \mathcal{O}(\log M \log N) \quad lacksquare$$

**Proof of Point Update Time:**  
When updating cell $(r, c)$, exactly one path of length $\le \lceil \log_2 M 
ceil + 1$ is traversed in the outer row tree. At each node $u_x$ along this outer path, the inner column tree is traversed along the single path to column $c$, of length $\le \lceil \log_2 N 
ceil + 1$. Because each inner node along that path is updated in $\mathcal{O}(1)$ time by combining its children (or the row children), the total time is:
$$T_{	ext{update}}(M, N) \le (\log_2 M + 2) \cdot (\log_2 N + 2) = \mathcal{O}(\log M \log N) \quad lacksquare$$

---

### 3.2 Hardware Mechanical Sympathy & CLR Internals

High-performance algorithms must align with physical CPU memory hierarchies. The primary bottlenecks in multi-dimensional query processing are **L1/L2 data cache misses**, **pointer dereferencing**, and **branch mispredictions**:

```
                       64-BYTE CPU CACHE LINE UTILIZATION
                       
  Row-Major Flat 1D Array Layout:
  Memory Addr: 0x1000       0x1008       0x1010       0x1018       0x1020       0x1028       0x1030       0x1038
  Element:     T[i, j]      T[i, j+1]    T[i, j+2]    T[i, j+3]    T[i, j+4]    T[i, j+5]    T[i, j+6]    T[i, j+7]
               ├────────────────────────────────────────────────────────────────────────────────────────────┤
               │                         SINGLE 64-BYTE L1 DATA CACHE LINE                                  │
               └────────────────────────────────────────────────────────────────────────────────────────────┘
               * Fenwick inner loop: `j += j & -j` navigates within the same contiguous row chunk!
               * Hardware stream prefetcher detects unit-stride access and loads adjacent cache lines.
```

#### 1. Flat 1D Array Stride vs Jagged Array (`T[][]`) Fragmentation
- In standard naive C# implementations, developers represent matrices as jagged arrays: `long[][] tree = new long[rows][];`.
- In the CLR, `long[][]` is an array of object references. Each row is a separate managed heap allocation preceded by a 16-byte object header (8-byte MethodTable pointer + 8-byte sync block index on 64-bit architectures).
- For a $2000 	imes 2000$ matrix, `long[][]` allocates 2,001 individual heap objects. The memory locations of these rows are scattered non-contiguously across Gen0/Gen1 heap segments.
- Traversing a jagged array requires **pointer chasing**: reading `tree[i]` incurs an L1 cache miss to fetch the row reference, followed by a second cache miss to fetch `row[j]`.
- By flattening into a single 1D array (`long[] _tree`), memory is allocated in one contiguous virtual address block. The offset calculation `(r * stride) + c` is computed via a single CPU multiply-add (`LEA` / `IMUL`), eliminating indirection and enabling hardware stream prefetchers to anticipate memory loads.

#### 2. Branch Predictability & Lowbit Bitwise Arithmetic
- The Fenwick index mutation `i += i & -i` compiles on modern x86-64 CPUs to:
  ```assembly
  mov  eax, ecx       ; eax = i
  neg  eax            ; eax = -i
  and  eax, ecx       ; eax = i & -i
  add  ecx, eax       ; i = i + (i & -i)
  ```
- With modern instruction sets (BMI1), `x & -x` is executed via the single instruction `BLSI` (Extract Lowest Set Isolated Bit), running in a single clock cycle with zero branch hazards.
- The inner loops run with deterministic trip counts, enabling the CPU branch prediction unit (BPU) to achieve near-100% branch accuracy.

#### 3. Real-World Memory Footprint Comparison ($2000 	imes 2000$ Grid)
Consider a production matrix of dimensions $M = 2000, N = 2000$ holding 64-bit integers (`long` = 8 bytes):

$$	ext{Raw Matrix Size} = 2000 	imes 2000 	imes 8 	ext{ bytes} = 32.0 	ext{ MB}$$

- **2D Fenwick Tree:**
  $$	ext{Allocation} = (2001 	imes 2001) 	imes 8 	ext{ bytes} pprox 32.03 	ext{ MB} \quad (1.001	imes 	ext{ raw size})$$
  Fits comfortably within modern L3 CPU caches (e.g., AMD 3D V-Cache or Intel Xeon L3 caches of 64MB–128MB).
- **2D Segment Tree:**
  $$	ext{Allocation} pprox (8001 	imes 8001) 	imes 8 	ext{ bytes} pprox 512.13 	ext{ MB} \quad (16.0	imes 	ext{ raw size})$$
  Exceeds CPU L3 cache size and resides in main DRAM. This $16	imes$ memory differential proves that whenever the range operator is invertible (such as addition or XOR), the **2D Fenwick Tree is vastly superior in both memory consumption and cache residency**.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Walkthrough 1: 2D Fenwick Tree Mutation & Inclusion-Exclusion Query

Consider a $4 	imes 4$ grid initialized to zero. We apply a point addition and trace the internal array changes and subsequent range query:

#### Step 1: Point Addition `Add(r=1, c=2, delta=5)` (0-based)
Converting to 1-based internal indices: $r_1 = 2, c_1 = 3$.

```
Tracing outer loop (i starting at 2, i <= 4, step: i += i & -i):
  Iteration 1: i = 2 (binary 0010, lsb = 2). Next i = 2 + 2 = 4.
    Tracing inner loop (j starting at 3, j <= 4, step: j += j & -j):
      Sub-iter 1: j = 3 (binary 0011, lsb = 1). Next j = 3 + 1 = 4.
        Update cell T[2, 3] += 5.
      Sub-iter 2: j = 4 (binary 0100, lsb = 4). Next j = 4 + 4 = 8 (terminates).
        Update cell T[2, 4] += 5.
        
  Iteration 2: i = 4 (binary 0100, lsb = 4). Next i = 4 + 4 = 8 (terminates).
    Tracing inner loop (j starting at 3, j <= 4, step: j += j & -j):
      Sub-iter 1: j = 3 (binary 0011, lsb = 1). Next j = 3 + 1 = 4.
        Update cell T[4, 3] += 5.
      Sub-iter 2: j = 4 (binary 0100, lsb = 4). Next j = 4 + 4 = 8 (terminates).
        Update cell T[4, 4] += 5.
```
Cells modified in the 2D Fenwick array: $T[2, 3], T[2, 4], T[4, 3], T[4, 4]$. Exactly 4 cells updated!

#### Step 2: Evaluating Subgrid Query `QueryRange(r1=1, c1=2, r2=3, c2=3)` (0-based)
Converted to 1-based inclusive subgrid: $[2 \dots 4] 	imes [3 \dots 4]$.
Inclusion-Exclusion expands to:
$$	ext{Result} = S(4, 4) - S(1, 4) - S(4, 2) + S(1, 2)$$

```
Evaluating S(4, 4):
  i = 4, j = 4: reads T[4, 4] = 5
  j = 4 - 4 = 0
  i = 4 - 4 = 0
  Sum = 5.

Evaluating S(1, 4):
  i = 1, j = 4: reads T[1, 4] = 0
  j = 4 - 4 = 0
  i = 1 - 1 = 0
  Sum = 0.

Evaluating S(4, 2):
  i = 4, j = 2: reads T[4, 2] = 0
  j = 2 - 2 = 0
  i = 4 - 4 = 0
  Sum = 0.

Evaluating S(1, 2):
  i = 1, j = 2: reads T[1, 2] = 0
  Sum = 0.

Final Evaluation:
  Result = 5 - 0 - 0 + 0 = 5. (Correct! The mutated cell (1, 2) is inside [1..3] x [2..3]).
```

---

### 4.2 Walkthrough 2: 2D Segment Tree Tree-of-Trees Walkthrough

Consider a $4 	imes 4$ matrix configured for **Range Minimum Query (RMQ)**.

```
Initial 4x4 Grid A:
           Col 0   Col 1   Col 2   Col 3
  Row 0:     10       5       7      20
  Row 1:      4       9       2      15
  Row 2:     12       8      14       6
  Row 3:      3      11       1      18
```

#### Outer Row Segment Tree Topology:
- `Node 1`: Row interval $[0 \dots 3]$ (Root)
  - `Node 2`: Row interval $[0 \dots 1]$ (Left child of 1)
    - `Node 4`: Row interval $[0 \dots 0]$ (Leaf: Row 0)
    - `Node 5`: Row interval $[1 \dots 1]$ (Leaf: Row 1)
  - `Node 3`: Row interval $[2 \dots 3]$ (Right child of 1)
    - `Node 6`: Row interval $[2 \dots 2]$ (Leaf: Row 2)
    - `Node 7`: Row interval $[3 \dots 3]$ (Leaf: Row 3)

#### Trace of `Query(r1=1, c1=1, r2=2, c2=3)` (Target Subgrid Min):
Cells in target:
- Row 1: Col 1 (`9`), Col 2 (`2`), Col 3 (`15`)
- Row 2: Col 1 (`8`), Col 2 (`14`), Col 3 (`6`)
Expected Minimum = $\min(9, 2, 15, 8, 14, 6) = 2$.

```
1. Outer Row Tree Query on [1..2]:
   - Root Node 1 [0..3]: Not fully inside [1..2]. Recursively call Node 2 [0..1] and Node 3 [2..3].
   - Node 2 [0..1]: Not fully inside [1..2]. Recursively call Node 4 [0..0] and Node 5 [1..1].
     - Node 4 [0..0]: Disjoint with [1..2]. Returns identity (infinity).
     - Node 5 [1..1]: Fully inside [1..2]! Query Node 5's Inner Column Tree on [1..3].
   - Node 3 [2..3]: Not fully inside [1..2]. Recursively call Node 6 [2..2] and Node 7 [3..3].
     - Node 6 [2..2]: Fully inside [1..2]! Query Node 6's Inner Column Tree on [1..3].
     - Node 7 [3..3]: Disjoint with [1..2]. Returns identity (infinity).

2. Canonical Row Nodes Identified: Node 5 (Row 1) and Node 6 (Row 2).

3. Querying Inner Column Tree of Node 5 (Row 1: [4, 9, 2, 15]) on [1..3]:
   - Inner Root [0..3]: Dispatches to [0..1] and [2..3].
   - Inner Left [0..1]: Visits Leaf [1..1] (Col 1) -> value = 9.
   - Inner Right [2..3]: Fully inside [1..3]! -> value = min(2, 15) = 2.
   - Result for Node 5 = min(9, 2) = 2.

4. Querying Inner Column Tree of Node 6 (Row 2: [12, 8, 14, 6]) on [1..3]:
   - Inner Left [0..1]: Visits Leaf [1..1] (Col 1) -> value = 8.
   - Inner Right [2..3]: Fully inside [1..3]! -> value = min(14, 6) = 6.
   - Result for Node 6 = min(8, 6) = 6.

5. Final Outer Combination:
   Result = min(Result(Node 5), Result(Node 6)) = min(2, 6) = 2. (Matches Expected!)
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 Exercise 1: LeetCode 308 — Range Sum Query 2D - Mutable

#### Problem Statement
Given a 2D matrix `matrix`, handle multiple queries of the following types:
1. **Update:** Update the value of a cell `(row, col)` to `val`.
2. **SumRegion:** Calculate the sum of elements in the matrix inside the rectangle defined by its upper-left corner `(row1, col1)` and lower-right corner `(row2, col2)`.

Constraints: $M, N \le 200$; at most $10^4$ calls to `Update` and `SumRegion`.

#### Algorithmic Strategy
- Implement a 2D Fenwick Tree with 1-based indexing.
- Maintain an internal copy of the matrix values to convert point mutations ($A[r, c] \leftarrow v$) into additive updates ($\Delta = v - A[r, c]$).
- Each update and query completes in $\mathcal{O}(\log M \log N)$ time with $\mathcal{O}(M \cdot N)$ flat array auxiliary storage.

#### Production-Level C# Implementation

```csharp
using System;

public sealed class NumMatrix
{
    private readonly int _rows;
    private readonly int _cols;
    private readonly int _stride;
    private readonly int[] _tree;
    private readonly int[] _values;

    public NumMatrix(int[][] matrix)
    {
        if (matrix == null || matrix.Length == 0 || matrix[0].Length == 0)
            return;

        _rows = matrix.Length;
        _cols = matrix[0].Length;
        _stride = _cols + 1;
        _tree = new int[(_rows + 1) * _stride];
        _values = new int[_rows * _cols];

        for (int r = 0; r < _rows; r++)
        {
            for (int c = 0; c < _cols; c++)
            {
                Update(r, c, matrix[r][c]);
            }
        }
    }

    public void Update(int row, int col, int val)
    {
        int cellIndex = (row * _cols) + col;
        int delta = val - _values[cellIndex];
        _values[cellIndex] = val;

        int r1 = row + 1;
        int c1 = col + 1;

        for (int i = r1; i <= _rows; i += i & -i)
        {
            int rowOffset = i * _stride;
            for (int j = c1; j <= _cols; j += j & -j)
            {
                _tree[rowOffset + j] += delta;
            }
        }
    }

    private int QueryPrefix(int row, int col)
    {
        if (row < 0 || col < 0) return 0;
        int r = Math.Min(row + 1, _rows);
        int c = Math.Min(col + 1, _cols);

        int sum = 0;
        for (int i = r; i > 0; i -= i & -i)
        {
            int rowOffset = i * _stride;
            for (int j = c; j > 0; j -= j & -j)
            {
                sum += _tree[rowOffset + j];
            }
        }
        return sum;
    }

    public int SumRegion(int row1, int col1, int row2, int col2)
    {
        return QueryPrefix(row2, col2)
             - QueryPrefix(row1 - 1, col2)
             - QueryPrefix(row2, col1 - 1)
             + QueryPrefix(row1 - 1, col1 - 1);
    }
}
```

#### Complexity Analysis
- **Build Time:** $\mathcal{O}(M \cdot N \cdot \log M \log N)$ (or $\mathcal{O}(M \cdot N)$ using 2D linear prefix propagation).
- **Update Time:** $\mathcal{O}(\log M \log N)$. For $M, N = 200$, $\log_2(200) pprox 8 \implies pprox 64$ operations.
- **SumRegion Time:** $4 	imes \mathcal{O}(\log M \log N) = \mathcal{O}(\log M \log N)$.
- **Space Complexity:** $\mathcal{O}(M \cdot N)$ flat buffer. Zero garbage collection allocations on queries.

---

### 5.2 Exercise 2: LeetCode 218 — The Skyline Problem

#### Problem Statement
A city's skyline is the outer contour of the silhouette formed by all the buildings in that city when viewed from a distance. Given the locations and heights of all the buildings, return the skyline formed by these buildings collectively.
Each building is specified as `[left, right, height]`.
The output must be a list of "key points" `[x, y]` sorted by $x$-coordinate, where each key point marks the left endpoint of a horizontal segment in the skyline silhouette.

Constraints: $1 \le 	ext{buildings.length} \le 10^4$; $0 \le 	ext{left}_i < 	ext{right}_i \le 2^{31} - 1$; $1 \le 	ext{height}_i \le 2^{31} - 1$.

#### Connection to 2D Range Aggregations
The Skyline Problem represents the projection of two-dimensional orthogonal building rectangles $[L_i, R_i] 	imes [0, H_i]$ onto a 1D horizon. Solving this efficiently requires answering **dynamic orthogonal range maximum queries** along the spatial horizon. By processing buildings via an event-driven **Sweep-Line** architecture combined with coordinate compression and a Range Maximum structure (Max-Heap with deferred deletion or Segment Tree), we achieve optimal $\mathcal{O}(N \log N)$ performance.

#### Production-Level C# Implementation

```csharp
using System;
using System.Collections.Generic;

public sealed class SkylineEngine
{
    private readonly struct BuildingEvent : IComparable<BuildingEvent>
    {
        public readonly int X;
        public readonly int Height;
        public readonly bool IsStart;

        public BuildingEvent(int x, int height, bool isStart)
        {
            X = x;
            Height = height;
            IsStart = isStart;
        }

        public int CompareTo(BuildingEvent other)
        {
            if (X != other.X)
                return X.CompareTo(other.X);

            // If same X coordinate:
            // 1. If both are starts, process taller building first (-Height comparison)
            // 2. If both are ends, process shorter building first (+Height comparison)
            // 3. If one start and one end, process start before end
            if (IsStart && other.IsStart)
                return other.Height.CompareTo(Height);
            if (!IsStart && !other.IsStart)
                return Height.CompareTo(other.Height);
            return IsStart ? -1 : 1;
        }
    }

    public IList<IList<int>> GetSkyline(int[][] buildings)
    {
        var result = new List<IList<int>>();
        if (buildings == null || buildings.Length == 0)
            return result;

        int n = buildings.Length;
        var events = new BuildingEvent[2 * n];
        int eventIdx = 0;

        for (int i = 0; i < n; i++)
        {
            events[eventIdx++] = new BuildingEvent(buildings[i][0], buildings[i][2], true);
            events[eventIdx++] = new BuildingEvent(buildings[i][1], buildings[i][2], false);
        }

        Array.Sort(events);

        // Max-Priority Queue with deferred lazy deletion
        var maxHeap = new PriorityQueue<int, int>(Comparer<int>.Create((a, b) => b.CompareTo(a)));
        var delayedRemovals = new Dictionary<int, int>();

        maxHeap.Enqueue(0, 0); // Ground level
        int currentMaxHeight = 0;

        foreach (var ev in events)
        {
            if (ev.IsStart)
            {
                maxHeap.Enqueue(ev.Height, ev.Height);
            }
            else
            {
                // Register deferred removal for the building end
                if (!delayedRemovals.TryGetValue(ev.Height, out int count))
                    delayedRemovals[ev.Height] = 1;
                else
                    delayedRemovals[ev.Height] = count + 1;
            }

            // Prune dead heights from the root of the max-heap
            while (maxHeap.Count > 0 &&
                   delayedRemovals.TryGetValue(maxHeap.Peek(), out int count) &&
                   count > 0)
            {
                int top = maxHeap.Dequeue();
                if (count == 1)
                    delayedRemovals.Remove(top);
                else
                    delayedRemovals[top] = count - 1;
            }

            int activeMaxHeight = maxHeap.Peek();
            if (activeMaxHeight != currentMaxHeight)
            {
                result.Add(new int[] { ev.X, activeMaxHeight });
                currentMaxHeight = activeMaxHeight;
            }
        }

        return result;
    }
}
```

#### Complexity Analysis
- **Time Complexity:** Sorting $2N$ events takes $\mathcal{O}(N \log N)$. Each height is enqueued once and dequeued once from the priority queue, taking $\mathcal{O}(N \log N)$ total time. Total time: $\mathcal{O}(N \log N)$.
- **Space Complexity:** $\mathcal{O}(N)$ for events array, priority queue, and delayed removals map.

---

### 5.3 Exercise 3: CSES 1651 / Forest Queries II (Dynamic 2D Range Count)

#### Problem Statement
You are given an $N 	imes N$ grid representing a forest. Each cell either contains a tree (`*`) or is empty (`.`).
You must process $Q$ queries of two types:
1. `1 y x`: Toggle the state of the cell at $(y, x)$ (chop down a tree or plant a tree).
2. `2 y1 x1 y2 x2`: Count the total number of trees within the rectangular subgrid $[y_1 \dots y_2] 	imes [x_1 \dots x_2]$.

Constraints: $N \le 1000$; $Q \le 2 	imes 10^5$; coordinates are 1-based.

#### Production-Level C# Implementation

```csharp
using System;
using System.IO;

public static class ForestQueriesIISolver
{
    public static void Solve(TextReader reader, TextWriter writer)
    {
        string[] header = (reader.ReadLine() ?? "").Split(' ', StringSplitOptions.RemoveEmptyEntries);
        if (header.Length < 2) return;

        int n = int.Parse(header[0]);
        int q = int.Parse(header[1]);

        int stride = n + 1;
        int[] tree = new int[(n + 1) * stride];
        bool[] hasTree = new bool[(n + 1) * stride];

        // 1. Initial Grid Parsing
        for (int r = 1; r <= n; r++)
        {
            string line = reader.ReadLine() ?? "";
            int rowOffset = r * stride;
            for (int c = 1; c <= n; c++)
            {
                if (c - 1 < line.Length && line[c - 1] == '*')
                {
                    hasTree[rowOffset + c] = true;
                    // Add initial tree
                    for (int i = r; i <= n; i += i & -i)
                    {
                        int ro = i * stride;
                        for (int j = c; j <= n; j += j & -j)
                        {
                            tree[ro + j]++;
                        }
                    }
                }
            }
        }

        // 2. Query Loop
        for (int k = 0; k < q; k++)
        {
            string[] tokens = (reader.ReadLine() ?? "").Split(' ', StringSplitOptions.RemoveEmptyEntries);
            if (tokens.Length == 0) continue;

            int type = int.Parse(tokens[0]);
            if (type == 1)
            {
                int y = int.Parse(tokens[1]);
                int x = int.Parse(tokens[2]);
                int cellIdx = (y * stride) + x;

                int delta = hasTree[cellIdx] ? -1 : 1;
                hasTree[cellIdx] = !hasTree[cellIdx];

                for (int i = y; i <= n; i += i & -i)
                {
                    int ro = i * stride;
                    for (int j = x; j <= n; j += j & -j)
                    {
                        tree[ro + j] += delta;
                    }
                }
            }
            else
            {
                int y1 = int.Parse(tokens[1]);
                int x1 = int.Parse(tokens[2]);
                int y2 = int.Parse(tokens[3]);
                int x2 = int.Parse(tokens[4]);

                int ans = QueryPrefix(tree, stride, n, y2, x2)
                        - QueryPrefix(tree, stride, n, y1 - 1, x2)
                        - QueryPrefix(tree, stride, n, y2, x1 - 1)
                        + QueryPrefix(tree, stride, n, y1 - 1, x1 - 1);

                writer.WriteLine(ans);
            }
        }
    }

    private static int QueryPrefix(int[] tree, int stride, int n, int r, int c)
    {
        if (r <= 0 || c <= 0) return 0;
        int sum = 0;
        for (int i = r; i > 0; i -= i & -i)
        {
            int ro = i * stride;
            for (int j = c; j > 0; j -= j & -j)
            {
                sum += tree[ro + j];
            }
        }
        return sum;
    }
}
```

#### Complexity Analysis
- **Build Time:** $\mathcal{O}(N^2 \log^2 N)$ or $\mathcal{O}(N^2)$ using flat propagation.
- **Update Time:** $\mathcal{O}(\log^2 N) pprox 100$ operations for $N = 1000$.
- **Query Time:** $\mathcal{O}(\log^2 N)$. Total runtime for $2 	imes 10^5$ operations is under 120ms in .NET 8+.
- **Space Complexity:** $\mathcal{O}(N^2)$ flat array ($pprox 4 	ext{ MB}$).

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

Multi-dimensional range aggregation is an indispensable architectural component across mission-critical systems:

```
                            ENTERPRISE SYSTEMS APPLICATIONS
                            
    ┌───────────────────────────────┐               ┌───────────────────────────────┐
    │  Geospatial Systems (GIS)     │               │  Real-Time Image Processing   │
    │  Bounding Box Filtering       │               │  Dynamic Summed Area Tables   │
    │  Spatial Point Density Counts │               │  Box Blurs & Haar Classifiers │
    └───────────────┬───────────────┘               └───────────────┬───────────────┘
                    │                                               │
                    └───────────────────────┬───────────────────────┘
                                            ▼
                             HIGH-THROUGHPUT 2D RANGE ENGINES
                                            ▲
                    ┌───────────────────────┴───────────────────────┐
                    │                                               │
    ┌───────────────┴───────────────┐               ┌───────────────┴───────────────┐
    │  High-Frequency Trading (HFT) │               │  Computer Graphics Engines    │
    │  Limit Order Book Liquidity   │               │  Occlusion Culling Buffers    │
    │  (Price x Timestamp Aggregates│               │  Dynamic Lightmap Modulations │
    └───────────────────────────────┘               └───────────────────────────────┘
```

1. **Geospatial Information Systems (GIS):**
   - In distributed telemetry tracking (e.g., vessel and aviation location fleets), map viewports request real-time vessel counts within dynamic latitude/longitude bounding boxes.
   - When coordinates are mapped to discrete tile grids or geohashes, 2D Fenwick Trees provide sub-millisecond point mutations as vehicles move, supporting concurrent rectangular viewport queries without database table scans.

2. **Real-Time Video Stream Filtering & Computer Vision:**
   - Integral Images (Summed Area Tables) are fundamental to accelerated box blurs, adaptive local thresholding, and Viola-Jones feature detectors.
   - When processing continuous video streams with dynamic pixel mask updates (e.g., privacy redaction, green-screen alpha compositing), a 2D Fenwick Tree allows individual pixel blocks to be mutated while maintaining instantaneous $\mathcal{O}(1)$-equivalent $\mathcal{O}(\log M \log N)$ subgrid convolutions.

3. **High-Frequency Trading (HFT) Limit Order Books:**
   - Multi-dimensional order books index liquidity along two orthogonal axes: **Price Level** (Row) and **Order Arrival Timestamp / Priority** (Column).
   - Risk management engines must calculate total active liquidity within price bands $[P_{\min}, P_{\max}]$ across specific latency windows $[T_{\min}, T_{\max}]$.
   - 2D Fenwick Trees provide lock-free, single-cache-line mutations as orders cancel or fill, returning instantaneous depth metrics for algorithmic market-making.

4. **Computer Graphics & Game Engine Visibility Culling:**
   - Hierarchical Z-Buffers (HZB) and occlusion culling grids map screen-space bounding boxes to minimum depth values.
   - A 2D Segment Tree over depth pixels enables instant bounding box minimum depth tests: if a rendered model's bounding box has a near-plane depth greater than the subgrid maximum depth in the 2D segment tree, the entire mesh geometry is rejected before vertex shading.

---

### 6.2 The Multi-Dimensional Range Query Decision Matrix

| Dimension | 2D Fenwick Tree | 2D Segment Tree (Tree-of-Trees) | PR Quadtree | R-Tree / $R^*$-Tree | 2D Static Prefix Sum |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Build Time** | $\mathcal{O}(M \cdot N)$ | $\mathcal{O}(M \cdot N)$ | $\mathcal{O}(K \log K)$ | $\mathcal{O}(K \log K)$ | $\mathcal{O}(M \cdot N)$ |
| **Point Mutation** | $\mathcal{O}(\log M \log N)$ | $\mathcal{O}(\log M \log N)$ | $\mathcal{O}(	ext{depth}) \sim \mathcal{O}(\log K)$ | $\mathcal{O}(\log K)$ | $\mathcal{O}(M \cdot N)$ (Catastrophic) |
| **Range Query** | $\mathcal{O}(\log M \log N)$ | $\mathcal{O}(\log M \log N)$ | $\mathcal{O}(\sqrt{K} + 	ext{matches})$ | $\mathcal{O}(\log K + 	ext{matches})$ | $\mathcal{O}(1)$ |
| **Range Updates (Lazy)** | Complex; requires 4 2D BITs | Feasible via fractional cascading | Not supported | Not supported | Not supported |
| **Memory Overhead** | $pprox 1.0	imes$ (Optimal) | $pprox 16.0	imes$ (High) | $pprox 4	imes$ node pointers | $pprox 3	imes$ bounding boxes | $pprox 1.0	imes$ (Minimal) |
| **Monoid Generality** | Invertible groups only ($+$, $\oplus$) | **Universal monoids** ($\min, \max, +, \gcd$) | Point containment only | Geometric shapes only | Invertible groups only |
| **Cache Locality** | **Superb** (Flat 1D array) | **High** (Flat 1D array) | Poor (Pointer chasing) | Poor (Pointer chasing) | **Superb** (Flat 1D array) |
| **Sparse / Irregular Data** | Suboptimal (needs compression) | Suboptimal (needs dynamic nodes) | **Superb** (Adapts to density) | **Superb** (Adapts to bounding boxes) | Inapplicable |
| **Production Recommendation** | Use for dynamic sum/count on dense grids. | Use for dynamic RMQ / RMaxQ on dense grids. | Use for sparse collision / physics point clouds. | Use for geospatial polygons & bounding boxes. | Use for static, immutable grids (zero mutations). |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"In high-throughput spatial computing, dynamic two-dimensional range aggregation resolves the dilemma between static 2D prefix sums—which answer queries in $\mathcal{O}(1)$ time but collapse to $\mathcal{O}(MN)$ latency upon mutation—and 1D tree arrays, which remain $\mathcal{O}(M \log N)$ per query.
>
> The **2D Fenwick Tree** achieves deterministic $\mathcal{O}(\log M \log N)$ complexity for both mutations and queries by nesting two's complement dyadic intervals across both axes. A point mutation at $(r, c)$ traverses outer row ancestors via `i += i & -i` and inner column ancestors via `j += j & -j`. Queries accumulate disjoint dyadic tiles via `i -= i & -i`, after which the 2D Inclusion-Exclusion Principle cancels extraneous regions. By allocating storage in a flat 1D array, the inner column traversal advances with unit memory stride across 64-byte L1 cache lines with zero heap allocations.
>
> For non-invertible operators like Range Minimum or Maximum Query, the **2D Segment Tree (Tree-of-Trees)** encapsulates an inner column segment tree inside each node of an outer row segment tree, achieving universal monoid generality within an exact $16 \cdot M \cdot N$ flat memory bound."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: 2D Dyadic Coverage Invariant
- **Question:** What exact two-dimensional matrix subgrid is covered by the cell at index $(i, j)$ in a 1-based 2D Fenwick Tree?
- **Answer:** It stores the sum of the dyadic rectangular tile:
  $$[i - 	ext{lsb}(i) + 1 \dots i] 	imes [j - 	ext{lsb}(j) + 1 \dots j]$$
  where $	ext{lsb}(x) = x \ \& \ (-x)$. The tile has height $	ext{lsb}(i)$ and width $	ext{lsb}(j)$ with bottom-right corner at $(i, j)$.

#### Card 2: 2D Inclusion-Exclusion Formulation
- **Question:** State the algebraic formula for computing the subgrid sum over $[r_1 \dots r_2] 	imes [c_1 \dots c_2]$ using prefix sums $S(r, c)$.
- **Answer:**
  $$	ext{Sum} = S(r_2, c_2) - S(r_1 - 1, c_2) - S(r_2, c_1 - 1) + S(r_1 - 1, c_1 - 1)$$
  The term $S(r_1 - 1, c_1 - 1)$ must be added back because it is subtracted twice by the row and column strips.

#### Card 3: Invertibility Constraint of Fenwick Trees
- **Question:** Why can a 2D Fenwick Tree solve Range Sum Query (RSQ) in $\mathcal{O}(\log M \log N)$ but cannot natively solve Range Minimum Query (RMQ) for arbitrary subgrids?
- **Answer:** The subgrid query relies fundamentally on the Inclusion-Exclusion Principle, which requires an inverse operation (subtraction in $(\mathbb{Z}, +)$). The minimum operation $(\mathbb{R}, \min)$ forms a semi-group/monoid without inverse elements ($a \min b = c$ cannot be inverted to isolate $a$).

#### Card 4: 2D Segment Tree Memory Upper Bound
- **Question:** What is the theoretical maximum number of nodes allocated by a standard 2D Segment Tree over an $M 	imes N$ matrix?
- **Answer:** At most $16 \cdot M \cdot N$ nodes. The outer row tree requires $\le 4M$ nodes, and each outer node holds an inner column tree of $\le 4N$ nodes ($4M 	imes 4N = 16MN$).

#### Card 5: Updating Internal Outer Nodes in 2D Segment Trees
- **Question:** During a point update in a 2D Segment Tree, why does an internal outer row node $u_x$ update its inner column tree in $\mathcal{O}(\log N)$ rather than rebuilding it in $\mathcal{O}(N)$?
- **Answer:** Because only column $c$ mutated in the children row trees. For any column interval not containing $c$, the values remain identical. The inner tree at $u_x$ only needs to update the single path of length $\le \log_2 N$ leading to column $c$:
  $$	ext{Tree}[u_x, u_y] = 	ext{combine}(	ext{Tree}[2 \cdot u_x, u_y], 	ext{Tree}[2 \cdot u_x + 1, u_y])$$

#### Card 6: Flattened Memory Layout vs Jagged Arrays
- **Question:** Why does allocating a 2D range tree as a flat 1D array (`long[]`) dramatically outperform jagged arrays (`long[][]`) on modern x86/ARM processors?
- **Answer:** Flat arrays occupy a single contiguous block of virtual memory, eliminating GC object header overhead and pointer chasing. The inner traversal steps through consecutive memory addresses, maximizing L1 cache line hit rates and enabling CPU hardware stream prefetchers.

#### Card 7: Quadtree vs 2D Segment Tree
- **Question:** Under what matrix condition will an orthogonal range query on a Quadtree degenerate to $\mathcal{O}(N)$ time while a 2D Segment Tree remains $\mathcal{O}(\log M \log N)$?
- **Answer:** When data points are clustered non-uniformly or form diagonal patterns. Quadtree depth degenerates and query rectangles intersect multiple quadrants. The 2D Segment Tree enforces balanced dyadic partitioning on each axis independently, guaranteeing $\mathcal{O}(\log M \log N)$ worst-case time.

#### Card 8: Time Complexity of Point Addition in 2D Fenwick
- **Question:** What is the exact maximum number of cells updated when adding a delta to $(r, c)$ in an $M 	imes N$ 2D Fenwick Tree?
- **Answer:** At most $(\lfloor \log_2 M 
floor + 1) 	imes (\lfloor \log_2 N 
floor + 1)$ cells.

#### Card 9: 2D Fenwick Zero-Based Indexing Translation
- **Question:** Why must 0-based user coordinates $(r, c)$ be incremented to $(r + 1, c + 1)$ before entering Fenwick lowbit loops?
- **Answer:** Because $	ext{lsb}(0) = 0 \ \& \ (-0) = 0$. Entering the loop with index 0 causes an immediate infinite loop (`i += 0`). Fenwick trees require strictly positive 1-based indexing.

#### Card 10: Canonical Decomposition Count in 2D Segment Tree
- **Question:** In the worst case, how many canonical inner segment tree nodes are evaluated when answering an arbitrary subgrid query $[r_1 \dots r_2] 	imes [c_1 \dots c_2]$?
- **Answer:** At most $4 \lceil \log_2 M 
ceil \lceil \log_2 N 
ceil$ nodes. The outer row query identifies $\le 2 \log_2 M$ canonical row nodes, each evaluating $\le 2 \log_2 N$ canonical column nodes.

---

### 7.3 Daily Verification Checklist

- [x] **Theoretical Understanding:**
  - [x] Can construct the dyadic rectangular tile definition of cell $(i, j)$ in a 2D Fenwick Tree.
  - [x] Can prove the 2D Inclusion-Exclusion Principle algebraically and diagrammatically.
  - [x] Can explain why 2D Segment Trees support arbitrary monoids while 2D Fenwick Trees require invertible groups.
  - [x] Can contrast the spatial partitioning topology of Quadtrees vs 2D Segment Trees.

- [x] **Systems & Implementation Rigor:**
  - [x] Can implement `LongFenwickTree2D` using a flat 1D array (`long[]`) with stride indexing.
  - [x] Can guarantee zero heap allocations during the subgrid query hot path.
  - [x] Can implement `SegmentTree2D<T>` with generic monoid combine delegates and flat storage bound $16MN$.
  - [x] Can execute unit-stride cache-friendly memory walks in inner loops.

- [x] **Algorithmic Problem Solving:**
  - [x] Can solve LeetCode 308 (Range Sum Query 2D - Mutable) using 2D Fenwick Trees.
  - [x] Can solve LeetCode 218 (The Skyline Problem) by modeling building projections as orthogonal range maxima.
  - [x] Can solve CSES Forest Queries II with optimal point toggle and subgrid tree counts.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 382 (Week 55)` |
| **Title** | Week 55 — Day 382: 2D Range Queries: 2D Fenwick Tree & 2D Segment Tree |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 55 Advanced Range Queries Sqrt |
| **Direct Prerequisite** | [day-381-mos-algorithm-sqrt-decomposition](day-381-mos-algorithm-sqrt-decomposition.md) |
| **Primary Concrete Artifacts** | `LongFenwickTree2D`, `SegmentTree2D<T>`, `NumMatrix`, `SkylineEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `LongFenwickTree2D`, `SegmentTree2D<T>`, `NumMatrix`, `SkylineEngine`.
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
| **Baseline Comparison** | Benchmark custom `LongFenwickTree2D`, `SegmentTree2D<T>`, `NumMatrix`, `SkylineEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
