---
title: "Week 2 — Day 10: 2D Prefix Sums & Matrix Range Queries"
---

Welcome to Day 10! Today we expand prefix sums into **two dimensions**.

In [Day 8](day-008-prefix-sum-fundamentals-1-d.md), we precomputed a 1D prefix strip to answer range queries in $O(1)$ time. In 2D space (grids and matrices), calculating the sum of an arbitrary rectangular subgrid from $(r_1, c_1)$ to $(r_2, c_2)$ appears to require looping over rows and columns ($O(M \times N)$).

With the **Principle of Inclusion-Exclusion**, we can answer any 2D submatrix sum query in **strictly $O(1)$ constant time**.

---

## 1. 🧠 TEACH: The Principle of Inclusion-Exclusion on Grids

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* A **2D Prefix Sum Matrix** stores cumulative 2D rectangular sums from $(0, 0)$ to $(r-1, c-1)$ using the 2D inclusion-exclusion principle.
  - *Core Invariants:* Inclusion-Exclusion Build Invariant: $P[r+1, c+1] = \text{mat}[r, c] + P[r, c+1] + P[r+1, c] - P[r, c]$; Query Invariant: $\text{Sum}(r1, c1, r2, c2) = P[r2+1, c2+1] - P[r1, c2+1] - P[r2+1, c1] + P[r1, c1]$.
  - *Misconception Check:* Building a 2D prefix matrix does *not* require nested quad loops; it is constructed in a single $O(M \times N)$ pass using the exact same inclusion-exclusion subtraction.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the $O(R \times C)$ cell-by-cell iteration required for rectangular submatrix queries.
  - *Complexity Advantage:* Reduces submatrix query time from $O(M \times N)$ to strict $O(1)$ constant time.
- **3. WHEN:**
  - *When to Choose / Signal Words:* "Range sum query 2D - immutable", "maximum sum submatrix", "box blur image filter". Signal words: "submatrix sum", "2D rectangle query", "matrix area sum".
  - *When to Avoid / Failure Modes:* Frequently updated 2D matrices (updating a cell takes $O(M \times N)$; use 2D Fenwick Tree for $O(\log M \log N)$ updates).
- **4. WHERE:**
  - *Physical CLR Memory:* 2D contiguous `int[,]` array on managed heap; iterating rows sequentially (`r` outer, `c` inner) matches row-major memory layout, preventing CPU cache thrashing.
  - *Production Systems:* Computer graphics integral images for Viola-Jones face detection, GIS elevation map queries, spatial database query bounding boxes.
- **5. WHO:**
  - *Spoken Script:* "2D prefix sums use the inclusion-exclusion principle to answer arbitrary rectangle queries in $O(1)$ time. I build an $(M+1) \times (N+1)$ prefix table where each entry adds the top and left prefixes and subtracts the doubly-counted diagonal overlap. Querying subtracts the top and left strips and restores the overlap."
  - *Interviewer Evaluation Lens:* Checks correct 2D inclusion-exclusion formula derivation, 1-based indexing offset $(r+1, c+1)$, and row-major loop ordering.
- **6. HOW:**
  - *Cost Model:* Build: $O(M \times N)$ time and space; Query: $O(1)$ time and space.
  - *State Transition Trace:* `Query(r1=1, c1=1, r2=2, c2=2) = P[3, 3] - P[1, 3] - P[3, 1] + P[1, 1]`.


### 1.1 Physical Mental Model: The Overlapping Carpets & The Cutout Floor Patch

2D Prefix Sums are best understood as laying out and trimming giant rectangular carpets using the Inclusion-Exclusion Principle:

```
       ======================================================================
         PHYSICAL ANALOGY A: ROLLING OUT OVERLAPPING CARPETS (BUILDING)
       ======================================================================

       To calculate total weight on floor at cell (r, c):
       
       (0,0)                    c
         +----------------------+----+
         |                      |    |  1. Roll carpet from Top:    P[r-1][c]
         |      Overlap D       | B  |  2. Roll carpet from Left:   P[r][c-1]
         |                      |    |  3. Place new brick:         matrix[r-1][c-1]
       r +----------------------+----+
         |          A           |brick
         +----------------------+----+
       
       ⚠️ THE DOUBLE CARPET LAYER:
       Corner D has TWO layers of carpet on it!
       We must peel off one layer: - P[r-1][c-1].
       Formula: P[r][c] = brick + Top + Left - CornerOverlap.
```

```
       ======================================================================
         PHYSICAL ANALOGY B: CUTTING OUT A RUG (O(1) QUERYING)
       ======================================================================

       You want only the Golden Rug S:
       
       (0,0)            c1             c2
         +--------------+---------------+
         |      D       |       B       |
      r1 +--------------+---------------+
         |      A       | Golden Rug S  | <--- Want sum of this area!
      r2 +--------------+---------------+

       STEP 1: Take the giant master carpet (0,0) to (r2,c2):  + Total
       STEP 2: Cut off the top strip (D + B):                 - TopStrip
       STEP 3: Cut off the left strip (D + A):                - LeftStrip
       
       ⚠️ THE HOLE IN THE FLOOR:
       Corner D was cut away TWICE! (Once in TopStrip, once in LeftStrip).
       You must glue Corner D back on: + Corner D!
       
       Result: Golden Rug = Total - TopStrip - LeftStrip + CornerOverlap!
```

---

### 1.2 The Geometric Mental Model

Suppose we have an $M \times N$ matrix. We define our 2D prefix table $P[r][c]$ as:
> **$P[r][c] = \text{Sum of all elements in the subgrid from top-left } (0, 0) \text{ to } (r-1, c-1)$.**

To make this completely boundary-safe, we allocate a table of size **$(M + 1) \times (N + 1)$** with row 0 and column 0 padded with zeroes.

---

### 1.2 Building the 2D Prefix Table: $O(M \times N)$

To calculate the prefix sum for cell $(r, c)$ in the padded table:

```
        0        c-1       c
    0 ┌──────────┬────────┐
      │          │        │
      │    D     │   B    │
      │          │        │
  r-1 ├──────────┼────────┤
      │    A     │  val   │  <-- val = matrix[r-1][c-1]
    r └──────────┴────────┘
```

1. Add the current element: `matrix[r-1][c-1]`.
2. Add the rectangle above it: `P[r-1][c]` (contains regions $D + B$).
3. Add the rectangle to its left: `P[r][c-1]` (contains regions $D + A$).
4. **Notice the double count:** Region $D$ (the top-left diagonal subgrid $P[r-1][c-1]$) was included in **both** $P[r-1][c]$ and $P[r][c-1]$!
5. Therefore, we must subtract $D$ once.

$$\mathbf{P[r][c] = \text{matrix}[r-1][c-1] + P[r-1][c] + P[r][c-1] - P[r-1][c-1]}$$

---

### 1.3 Querying an Arbitrary Submatrix $(r_1, c_1)$ to $(r_2, c_2)$ in $O(1)$

Now suppose we want the sum of the shaded rectangular region bounded by top-left $(r_1, c_1)$ and bottom-right $(r_2, c_2)$ (using 0-based indices):

```
          0             c1            c2+1
      0 ┌───────────────┬───────────────┐
        │               │               │
        │       D       │       B       │
        │               │               │
     r1 ├───────────────┼───────────────┤
        │               │               │
        │       A       │    TARGET     │
        │               │    REGION     │
   r2+1 └───────────────┴───────────────┘
```

1. Start with the full bounding box from $(0, 0)$ to $(r_2, c_2)$:
   $$\text{Total} = P[r_2 + 1][c_2 + 1] \quad (\text{Contains } D + B + A + \text{TARGET})$$
2. Subtract the area above the target (Region $D + B$):
   $$- P[r_1][c_2 + 1]$$
3. Subtract the area to the left of the target (Region $D + A$):
   $$- P[r_2 + 1][c_1]$$
4. **Notice the double subtraction:** Region $D$ was subtracted **twice**!
5. Add back Region $D$ ($P[r_1][c_1]$) once to restore balance.

$$\mathbf{\text{Sum}(r_1, c_1 \dots r_2, c_2) = P[r_2 + 1][c_2 + 1] - P[r_1][c_2 + 1] - P[r_2 + 1][c_1] + P[r_1][c_1]}$$

> [!TIP]
> **Memory Trick:**
> - Construction: 2 additions, 1 subtraction ($+ \text{top} + \text{left} - \text{diagonal}$).
> - Query: 1 base, 2 subtractions, 1 addition ($+ \text{bottomRight} - \text{topRight} - \text{bottomLeft} + \text{topLeft}$).

---

### 1.4 Cache Locality & Row-Major Order

In modern CPU architecture, matrices are laid out in contiguous memory **row by row** (row-major order):

```
Matrix:
[ [ 1, 2, 3 ],
  [ 4, 5, 6 ] ]

RAM Layout:
[ 1 ][ 2 ][ 3 ][ 4 ][ 5 ][ 6 ]
◄── Row 0 ────►◄── Row 1 ────►
```

- When traversing a matrix, **always iterate rows in the outer loop and columns in the inner loop**:
  ```csharp
  for (int r = 0; r < rows; r++) {
      for (int c = 0; c < cols; c++) {
          // Sequential memory access: 100% cache line hit rate!
      }
  }
  ```
- If you invert the loops (`c` outer, `r` inner), the CPU must jump $N \times 4$ bytes on every iteration, causing frequent **cache misses** and up to a $5\times$ performance drop.

---

### 1.5 ⚙️ Core Operations Deep-Dive: 2D Inclusion-Exclusion Geometric Construction & Region Queries

#### Dimension 1: Operation Contract & Big-O Bounds

##### 2D Prefix Primitives (`NumMatrix`, `SumRegion`)
- **Signatures:**
  - `public NumMatrix(int[][] matrix)`: Precomputes a 2D prefix cumulative grid of size $(R+1) \times (C+1)$ in $\Theta(R \times C)$ time.
  - `public int SumRegion(int row1, int col1, int row2, int col2)`: Evaluates the exact sum of elements in the bounding box $[row1 \dots row2] \times [col1 \dots col2]$ in strict $O(1)$ time.
- **Preconditions:**
  - $0 \le row1 \le row2 < R$ and $0 \le col1 \le col2 < C$.
  - Matrix dimensions $R, C \ge 1$ (guard against empty inputs).
  - Prefix table allocated with dimension $(R+1) \times (C+1)$ with 0-padding on row 0 and column 0 to prevent boundary branching.
- **Postconditions:**
  - `SumRegion` returns the algebraic sum $\sum_{i=row1}^{row2} \sum_{j=col1}^{col2} M[i][j]$ without mutating internal state.
  - Idempotent and thread-safe for concurrent read queries.
- **Complexity Bounds:**

| Operation | Construction Time | Query Time | Cell Update Time | Auxiliary Space | Cache Locality |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **2D Prefix Table (`NumMatrix`)** | $\Theta(R \times C)$ | **$O(1)$** | $O(R \times C)$ | $\Theta(R \times C)$ | High (row-major flat scan) |
| **Row-by-Row 1D Prefix Array** | $\Theta(R \times C)$ | $O(R)$ | $O(C)$ | $\Theta(R \times C)$ | High |
| **Naive Direct Scan** | $O(1)$ | $O(R \times C)$ | $O(1)$ | $O(1)$ | Moderate to Low |
| **2D Fenwick Tree (Binary Indexed)**| $O(R \cdot C \log R \log C)$ | $O(\log R \cdot \log C)$ | **$O(\log R \cdot \log C)$** | $\Theta(R \times C)$ | Non-contiguous strided |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
               2D Prefix Table Geometric Construction
                                  │
                   [Input: int[][] matrix (R x C)]
                                  │
                       [Alloc P[R + 1][C + 1]]
                                  │
                  ┌───────────────┴───────────────┐
                  ▼                               ▼
       [Iterate r from 0 to R-1]        [Row 0 & Col 0 are 0]
                  │
       [Iterate c from 0 to C-1]
                  │
   [P[r+1][c+1] = matrix[r][c]
                + P[r][c+1]       (Top Strip Area)
                + P[r+1][c]       (Left Strip Area)
                - P[r][c]]        (Doubly Counted Top-Left)
                  │
                  ▼
         [Table Construction Complete: Return P]
```

```
               2D Arbitrary Submatrix Query (`SumRegion`)
                                  │
                 [Input: row1, col1, row2, col2]
                                  │
                 [Map to 1-based Prefix Indices:
                  r2 = row2 + 1, c2 = col2 + 1
                  r1 = row1,     c1 = col1]
                                  │
                  ┌───────────────┴───────────────┐
                  ▼                               ▼
     [Valid Bounds: 0 <= r1 < r2 <= R & 0 <= c1 < c2 <= C?]
                  │                               │
                 YES                              NO
                  │                               │
    [area = P[r2][c2]                    [Throw ArgumentException /
          - P[r1][c2]    (Sub Top)        Return 0]
          - P[r2][c1]    (Sub Left)
          + P[r1][c1]]   (Add Intersection)
                  │
                  ▼
            [Return area]
```

---

#### Dimension 3: Visual ASCII State Transitions

##### 1. Construction Phase: Inclusion-Exclusion Overlap
```
Evaluating P[r+1][c+1] for cell M[r][c]:

   0     c   c+1
0  ┌─────┬─────┐
   │  A  │  B  │   A = P[r][c] (Top-Left intersection)
   │     │     │   A + B = P[r][c+1] (Total Top Rectangle)
r  ├─────┼─────┤   A + C = P[r+1][c] (Total Left Rectangle)
   │  C  │ M   │   M = matrix[r][c] (Current cell)
r+1└─────┴─────┘

Formula Synthesis:
Total Area = (A + B) + (A + C) - A + M
           = P[r][c+1] + P[r+1][c] - P[r][c] + matrix[r][c]
```

##### 2. Query Phase: Extracting Arbitrary Submatrix `[r1..r2] x [c1..c2]`
```
Query Region: [r1..r2] x [c1..c2]

   0        c1          c2+1
0  ┌─────────┬───────────┐
   │         │           │
   │    A    │     B     │   Region A = P[r1][c1]
   │         │           │   Region A + B = P[r1][c2+1]
r1 ├─────────┼───────────┤   Region A + C = P[r2+1][c1]
   │         │  TARGET   │   Total (A + B + C + TARGET) = P[r2+1][c2+1]
   │    C    │  SUBGRID  │
   │         │  (Wanted) │
r2+1└────────┴───────────┘

Decomposition:
Target = Total - (A + B) - (A + C) + A
       = P[r2+1][c2+1] - P[r1][c2+1] - P[r2+1][c1] + P[r1][c1]
```

---

#### Dimension 4: Invariant Preservation Proof

##### Theorem:
For any grid $M$ of size $R \times C$ and zero-padded prefix grid $P$ of size $(R+1) \times (C+1)$ constructed via:
$$P[i][j] = M[i-1][j-1] + P[i-1][j] + P[i][j-1] - P[i-1][j-1]$$
the entry $P[i][j] = \sum_{x=0}^{i-1} \sum_{y=0}^{j-1} M[x][y]$ for all $0 \le i \le R, 0 \le j \le C$.

##### Proof by 2D Mathematical Induction:
1. **Base Case:**
   - For all $j \in [0, C]$, $P[0][j] = 0 = \sum_{\emptyset}$.
   - For all $i \in [0, R]$, $P[i][0] = 0 = \sum_{\emptyset}$. Invariant holds.
2. **Inductive Step:**
   - Assume $P[u][v] = \sum_{x=0}^{u-1} \sum_{y=0}^{v-1} M[x][y]$ holds for all $(u, v)$ lexicographically preceding $(i, j)$ where $i \ge 1, j \ge 1$.
   - By definition:
     $$\sum_{x=0}^{i-1} \sum_{y=0}^{j-1} M[x][y] = M[i-1][j-1] + \sum_{x=0}^{i-2} \sum_{y=0}^{j-1} M[x][y] + \sum_{x=0}^{i-1} \sum_{y=0}^{j-2} M[x][y] - \sum_{x=0}^{i-2} \sum_{y=0}^{j-2} M[x][y]$$
   - Applying inductive hypotheses:
     $$= M[i-1][j-1] + P[i-1][j] + P[i][j-1] - P[i-1][j-1]$$
   - This matches the construction assignment identically.
3. **Query Evaluation Invariant:**
   - Any bounding box $S = [r_1, r_2] \times [c_1, c_2]$ decomposes into 4 origin-anchored sets:
     $$S = [0, r_2] \times [0, c_2] \setminus \left( ([0, r_1-1] \times [0, c_2]) \cup ([0, r_2] \times [0, c_1-1]) \right)$$
   - By the Principle of Inclusion-Exclusion:
     $$|S| = P[r_2+1][c_2+1] - P[r_1][c_2+1] - P[r_2+1][c_1] + P[r_1][c_1]$$
   - The double subtraction of $[0, r_1-1] \times [0, c_1-1]$ is corrected by adding $+ P[r_1][c_1]$ exactly once. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Edge Case Scenario | Concrete Input | Danger / Failure Mode | Invariant Protection Mechanism |
| :--- | :--- | :--- | :--- |
| **$1 \times 1$ Matrix** | `[[5]]`, query `(0,0,0,0)` | IndexOutOfBounds on $P[1][1]$ | $(R+1) \times (C+1)$ dimensions ensure $P$ is $2 \times 2$. Query computes $P[1][1] - 0 - 0 + 0 = 5$. |
| **Single Row Query** | $1 \times C$ array, query `(0, 2, 0, 5)` | Misalignment between 1D and 2D indices | Subtraction cancels vertical neighbors: $P[1][6] - P[0][6] - P[1][2] + P[0][2]$. Zero padding prevents negative indices. |
| **Full Matrix Query** | `(0, 0, R-1, C-1)` | Edge offset omission ($r_1=0, c_1=0$) | Evaluates to $P[R][C] - P[0][C] - P[R][0] + P[0][0] = P[R][C] - 0 - 0 + 0 = P[R][C]$. |
| **Single Cell Query** | `(r, c, r, c)` | Over-subtraction resulting in negative values | Computes $(P[r+1][c+1] - P[r][c+1]) - (P[r+1][c] - P[r][c]) = M[r][c]$. Exact cell isolated. |
| **Negative Grid Values** | $M[i][j] \in [-10^5, 10^5]$ | Cumulative sum non-monotonicity | Prefix sums support arbitrary rings/fields (abelian group with addition & inverse). Monotonicity not required. |
| **Out-of-Bounds Queries** | $r_2 \ge R$ or $c_2 \ge C$ | Runtime memory fault | Precondition validation: assert $0 \le r_1 \le r_2 < R$ and $0 \le c_1 \le c_2 < C$. |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

---

### Problem 1: LeetCode 304 — Range Sum Query 2D - Immutable (Medium)

> Given a 2D matrix `matrix`, handle multiple queries of the following type:
> - Calculate the sum of the elements of `matrix` inside the rectangle defined by its **upper left corner** `(row1, col1)` and **lower right corner** `(row2, col2)`.
>
> Implement the `NumMatrix` class:
> - `NumMatrix(int[][] matrix)` Initializes the object with the integer matrix.
> - `int SumRegion(int row1, int col1, int row2, int col2)` Returns the sum in $O(1)$.

#### Visual Construction Example:
`matrix` ($3 \times 3$):
```
[ [ 3, 0, 1 ],
  [ 5, 6, 3 ],
  [ 1, 2, 0 ] ]
```

Padded `_prefix` table ($4 \times 4$):
```
r\c   0   1   2   3
0   [ 0,  0,  0,  0 ]
1   [ 0,  3,  3,  4 ]
2   [ 0,  8, 14, 18 ]
3   [ 0,  9, 17, 21 ]

Trace P[2][2] (bottom-right corresponds to matrix[1][1] = 6):
P[2][2] = matrix[1][1] + P[1][2] + P[2][1] - P[1][1]
        = 6 + 3 + 8 - 3 = 14.
Check subgrid sum: 3 + 0 + 5 + 6 = 14. Perfect!

Query: SumRegion(1, 1, 2, 2)  (Values: 6, 3, 2, 0 -> Sum = 11)
Formula: P[3][3] - P[1][3] - P[3][1] + P[1][1]
       = 21 - 4 - 9 + 3 = 11. Instant O(1)!
```

#### Production C# Implementation:
```csharp
public class NumMatrix {
    private readonly int[,] _prefix;

    public NumMatrix(int[][] matrix) {
        int m = matrix.Length;
        int n = matrix[0].Length;

        // (m + 1) x (n + 1) table to eliminate edge-case checks
        _prefix = new int[m + 1, n + 1];

        for (int r = 0; r < m; r++) {
            for (int c = 0; c < n; c++) {
                _prefix[r + 1, c + 1] = matrix[r][c]
                                      + _prefix[r, c + 1]
                                      + _prefix[r + 1, c]
                                      - _prefix[r, c];
            }
        }
    }

    public int SumRegion(int row1, int col1, int row2, int col2) {
        return _prefix[row2 + 1, col2 + 1]
             - _prefix[row1, col2 + 1]
             - _prefix[row2 + 1, col1]
             + _prefix[row1, col1];
    }
}
```

#### Complexity:
- **Constructor Time:** $O(M \times N)$ — single row-major pass.
- **Constructor Space:** $O(M \times N)$ — internal 2D prefix array.
- **`SumRegion` Time:** $O(1)$ — four table lookups and three arithmetic operations.
- **`SumRegion` Space:** $O(1)$ auxiliary.

---

### Problem 2: LeetCode 1277 — Count Square Submatrices with All Ones (Medium)

> Given an `m * n` matrix of ones and zeros, return *how many square submatrices have all ones*.

#### The Two Perspectives:

##### Approach A: 2D Prefix Sums ($O(M \times N \times \min(M, N))$)
- Precompute 2D prefix sum table in $O(M \times N)$.
- For every cell $(r, c)$ and every possible square length $L$:
  - Use `SumRegion` to check if sum equals $L^2$ in $O(1)$.
  - Time: $O(M \times N \times \min(M, N))$. While it passes small constraints, it is suboptimal.

##### Approach B: Optimal DP Invariant ($O(M \times N)$ time, $O(1)$ auxiliary space)
Let $dp[r][c]$ be the **maximum side length of an all-ones square whose bottom-right corner is at $(r, c)$**.

**The Geometric Invariant:**
A square of size $k$ ending at $(r, c)$ can only form if:
1. The cell $(r, c)$ is $1$.
2. The square ending at the top $(r-1, c)$ has size at least $k - 1$.
3. The square ending at the left $(r, c-1)$ has size at least $k - 1$.
4. The square ending at the diagonal $(r-1, c-1)$ has size at least $k - 1$.

```
              (r-1, c-1)  │ (r-1, c)
             ─────────────┼──────────
              (r, c-1)    │ (r, c)
```

$$\mathbf{dp[r][c] = 1 + \min(dp[r-1][c], dp[r][c-1], dp[r-1][c-1]) \quad (\text{if } \text{matrix}[r][c] == 1)}$$

**Why does this count ALL square submatrices?**
If the largest square ending at $(r, c)$ has side length $3$, it automatically contains:
- 1 square of size 1
- 1 square of size 2
- 1 square of size 3

Therefore:
$$\text{Total Squares} = \sum_{r} \sum_{c} dp[r][c]$$

#### Visual Trace:
`matrix`:
```
[ [ 0, 1, 1, 1 ],
  [ 1, 1, 1, 1 ],
  [ 0, 1, 1, 1 ] ]
```

`dp` matrix:
```
[ [ 0, 1, 1, 1 ],
  [ 1, 1, 2, 2 ],
  [ 0, 1, 2, 3 ] ]
```
Sum of all cells in `dp` = $0 + 1 + 1 + 1 + 1 + 1 + 2 + 2 + 0 + 1 + 2 + 3 = \mathbf{15}$.

#### Production C# Implementation:
```csharp
public class SolutionCountSquares {
    public int CountSquares(int[][] matrix) {
        int m = matrix.Length;
        int n = matrix[0].Length;
        int totalSquares = 0;

        // dp[r, c] represents the side length of the largest all-ones square
        // with its bottom-right corner at (r, c).
        int[,] dp = new int[m, n];

        for (int r = 0; r < m; r++) {
            for (int c = 0; c < n; c++) {
                if (matrix[r][c] == 1) {
                    if (r == 0 || c == 0) {
                        dp[r, c] = 1;
                    } else {
                        dp[r, c] = 1 + Math.Min(dp[r - 1, c - 1],
                                       Math.Min(dp[r - 1, c], dp[r, c - 1]));
                    }
                    totalSquares += dp[r, c];
                }
            }
        }

        return totalSquares;
    }
}
```

#### Complexity:
- **Time Complexity:** $O(M \times N)$ — single row-major traversal.
- **Space Complexity:** $O(M \times N)$ (can be optimized to $O(1)$ by mutating `matrix` in place or $O(N)$ with a single row buffer).

---

## 3. 🏋️ PRACTICE: Your Daily Challenges

Solve these targeted problems to master matrix ranges:

### Problem 1 (The Core Standard): LeetCode 304 — Range Sum Query 2D - Immutable (Medium)
- **Goal:** Implement $(M+1) \times (N+1)$ padded 2D prefix sum table for $O(1)$ queries.
- **Formula to memorize:** `P[r2+1, c2+1] - P[r1, c2+1] - P[r2+1, c1] + P[r1, c1]`.

### Problem 2 (Square Counting): LeetCode 1277 — Count Square Submatrices with All Ones (Medium)
- **Goal:** Count all squares of 1s in $O(M \times N)$.
- **Key Insight:** `dp[r, c]` represents both the maximum side length and the number of squares ending at $(r, c)$.

### Problem 3 (Maximum Area): LeetCode 221 — Maximal Square (Medium)
- **Goal:** Find the area of the largest square containing only 1s.
- **Hint:** Uses the identical DP invariant as LC 1277! Return $(\max dp[r, c])^2$.

### Problem 4 (Clamped Boundary Query): LeetCode 1314 — Matrix Block Sum (Medium)
- **Goal:** For each cell $(i, j)$, calculate sum of elements within distance $K$: $\max(0, i-K) \dots \min(M-1, i+K)$.
- **Hint:** Compute 2D prefix sum first, then evaluate clamped coordinates in $O(1)$ for each cell.

---

## 4. 🔗 CONNECT: Dimensional Progression

Notice the mathematical symmetry across dimensions:

| Dimension | Table Size | Construction Overlap | Query Formula Terms |
| :--- | :--- | :--- | :--- |
| **1D (Day 8)** | $N + 1$ | None: $P[i] = P[i-1] + \text{val}$ | 2 terms: $P[R+1] - P[L]$ |
| **2D (Day 10)** | $(M+1) \times (N+1)$ | 1 overlap: $+ \text{top} + \text{left} - \text{diag}$ | 4 terms: $+ \text{BR} - \text{TR} - \text{BL} + \text{TL}$ |
| **3D (Advanced)** | $(X+1) \times (Y+1) \times (Z+1)$ | 3 faces, 3 edges, 1 corner | 8 terms (Inclusion-Exclusion alternating signs) |

---

## 5. 🎯 Day 10 Checkpoint Questions

Test your matrix geometry intuition:

1. **Inclusion-Exclusion Trace:** Draw a $3 \times 3$ grid. If you query `SumRegion(1, 1, 2, 2)`, write out the four prefix coordinates accessed in `_prefix`. Which region was double-subtracted and needed re-addition?
2. **Padding Defense:** Why does allocating $(M + 1) \times (N + 1)$ with `_prefix[0, *] = 0` and `_prefix[*, 0] = 0` prevent index out-of-bounds exceptions when $r_1 = 0$ or $c_1 = 0$?
3. **Square Submatrix Invariant:** In LeetCode 1277, why does `dp[r, c] = 3` imply that there are *exactly 3* square submatrices of all 1s whose bottom-right corner is at $(r, c)$?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 010 (Week 02)` |
| **Title** | Week 2 — Day 10: 2D Prefix Sums & Matrix Range Queries |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 02 Advanced Traversal Sliding Window |
| **Direct Prerequisite** | [day-009-prefix-sum-hash-map-subarray-sum-pattern](day-009-prefix-sum-hash-map-subarray-sum-pattern.md) |
| **Primary Concrete Artifacts** | `NumMatrix` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `NumMatrix`.
- **Prerequisite Math & Syntax Refresher:** Telescoping sums ($\sum_{i=l}^{r} a_i = P[r+1] - P[l]$), 2D inclusion-exclusion, monotonicity conditions for two-pointer window contraction, and 64-bit overflow prevention (`long` accumulators).
- **In Scope:** Static range-sum preprocessing, fixed/variable sliding windows, frequency-map match counters, and prefix-hash subarray counting.
- **Out of Scope:** Mutable range updates (deferred to Fenwick/Segment Trees in Phase 4) and streaming approximate quantiles (Phase 14).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** contiguous subarray/submatrix query over $[l, r]$; **Interface:** `Build(arr)`, `RangeQuery(l, r)`, `WindowStep(r)`; **Representation:** 1D/2D prefix table or `[left, right]` window + frequency array/map; **Implementation:** 1-indexed prefix sentinel (`P[0] = 0`) and monotonic `left`/`right` cursors.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: $0 \le l \le r < n$; for variable-window contraction, target predicate must be monotonic under window expansion/shrinking. Invalid inputs (e.g., negative weights in positive-only sliding window) break monotonicity and require prefix-sum + hash map instead.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM with 64-bit `long` accumulators to avoid 32-bit signed overflow when $|a_i| \le 10^9$ and $n \le 10^5$ (sum up to $10^{14}$). Distinguish $O(N)$ auxiliary prefix/frequency space from $O(1)$ scalar outputs.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Length $n = 8$ array with target sum $k$ or window size $w = 3$, tracing every `right` expansion and `left` contraction. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Window size $w > n$, $w = 1$, empty subarray/target $k = 0$, and negative numbers causing non-monotonic prefix sums. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Input with negative elements fed to a naive positive-only variable sliding window (counterexample demonstrating missed optimal subarray) and `int.MaxValue` elements triggering 32-bit accumulator wraparound. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Window validity invariant (`window [left..right]` is minimal/maximal valid window ending at `right`) and prefix invariant (`P[k] = sum(arr[0..k-1])`).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Span<T>`, `System.Collections.Generic.Dictionary<TKey, TValue>`, `System.Numerics.TensorPrimitives` (.NET 8+).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/Dictionary.cs` (bucket lookup for prefix-sum maps)
  - `src/libraries/System.Numerics.Tensors/src/System/Numerics/Tensors/TensorPrimitives.cs` (SIMD prefix/sum primitives)
- **Runtime Guarantees, Optimizations & Limitations:** Dictionary-backed prefix sums provide expected $O(1)$ lookup but incur hash/bucket overhead and heap allocations; fixed-alphabet ASCII windows should use stack-allocated `Span<int>` (`stackalloc int[128]`) for zero GC pressure.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random (positive-only and signed), sparse matches, and all-zero arrays (worst-case match frequency). |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^5, 10^6\}$ with window widths $w \in \{8, 256, n/2\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `NumMatrix` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Pre-size `Dictionary` capacity to $n + 1$, replace `Dictionary<char, int>` with `stackalloc int[128]` for ASCII, and use `CollectionsMarshal.GetValueRefOrAddDefault` to avoid double hashing.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
