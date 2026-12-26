---
title: "Week 5 — Day 29: 2D Matrix Transformations & In-Place Symmetries"
---

Welcome to **Week 5**! Over Weeks 1–4, you mastered 1D linear array techniques, continuous windowing, prefix sums, binary search in all its variants, multi-pointer combinations, and interval sweep-lines.

This week, we elevate our spatial reasoning to **2D Matrices, String Matching Automata, and Bitwise Array Invariants**.

Today, we dive into **2D Matrix Transformations & In-Place Symmetries**.
Matrix manipulation is a favorite among Big Tech interviewers because it tests whether you can handle multidimensional coordinate indexing without allocating expensive auxiliary memory ($O(1)$ space), understand CPU cache line locality in row-major memory, and maintain strict boundary invariants in complex traversals like **Spiral Order**.

---

## 1. 🧠 TEACH: 2D Memory Layouts, Symmetries & In-Place Algebra

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* **2D Matrix Transformations** perform in-place spatial reflections and index permutations on 2D grids without secondary matrix allocation.
  - *Core Invariants:* Transpose Invariant: Swapping $(r, c) \leftrightarrow (c, r)$ reflects elements across the main diagonal; Clockwise $90^\circ$ Rotation Invariant: $\text{Rotate} = \text{ReverseRows}(\text{Transpose}(M))$; Spiral Peeling Invariant: 4 bounding walls (`top`, `bottom`, `left`, `right`) shrink monotonically until boundaries cross.
  - *Misconception Check:* In spiral matrix traversal, when `top` and `bottom` (or `left` and `right`) become equal, processing the return sweep without checking `top <= bottom` and `left <= right` causes duplicate elements to be added.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the $O(M \times N)$ auxiliary memory allocation required to instantiate a copy of the matrix.
  - *Complexity Advantage:* Reduces memory complexity from $O(M \times N)$ to strictly $O(1)$ auxiliary space while traversing every cell in $\Theta(M \times N)$ time.
- **3. WHEN:**
  - *When to Choose / Signal Words:* "Rotate Image" (LC 48), "Spiral Matrix" (LC 54), "Set Matrix Zeroes" (LC 73). Signal words: "rotate matrix 90 degrees in-place", "spiral order", "modify matrix in-place".
  - *When to Avoid / Failure Modes:* Non-square rectangular matrices for in-place 90-degree rotations (in-place rotation of $M \times N$ where $M \ne N$ requires complex cyclic cycle leader permutation).
- **4. WHERE:**
  - *Physical CLR Memory:* 2D row-major array in managed heap; row-by-row traversal maximizes CPU cache line spatial locality. In Set Matrix Zeroes, use row 0 and column 0 as in-place bit flags to achieve $O(1)$ space.
  - *Production Systems:* Computer vision image rotation filters, matrix transposition in BLAS linear algebra libraries, display framebuffer rotation.
- **5. WHO:**
  - *Spoken Script:* "To rotate an $N \times N$ matrix 90 degrees clockwise in-place, I transpose the matrix by swapping elements across the main diagonal, then reverse each row horizontally. For spiral traversal, I maintain four shrinking boundaries—top, bottom, left, and right—peeling outer perimeter layers until the boundaries cross."
  - *Interviewer Evaluation Lens:* Checks in-place swap coordinate discipline, boundary crossing guards in spiral traversal, and $O(1)$ auxiliary space implementation in Set Matrix Zeroes.
- **6. HOW:**
  - *Cost Model:* Transpose + Reverse: $O(N^2)$ time, $O(1)$ space; Spiral: $O(M \times N)$ time, $O(1)$ space.
  - *State Transition Trace (Rotate 90 Deg):* `[[1,2],[3,4]] -> Transpose: [[1,3],[2,4]] -> Reverse rows: [[3,1],[4,2]]`.


### 1.1 Physical Mental Model: The Diagonal Mirror Fold & The Peeling Onion Spiral

Matrix transformations and traversals are best visualized through two tactile physical manipulations:

```
       ======================================================================
         PHYSICAL ANALOGY A: THE 2-STEP ROTATION DANCE (ROTATE 90 DEG CLOCKWISE)
       ======================================================================

       Problem: Rotate an N x N matrix 90 degrees clockwise in-place with O(1) space!

       STEP 1: TRANSPOSE (Fold across the main diagonal \)
       Original:                  Transposed (Swap (r,c) with (c,r)):
       [ 1   2   3 ]              [ 1   4   7 ]
       [ 4   5   6 ]   =======>   [ 2   5   8 ]
       [ 7   8   9 ]              [ 3   6   9 ]
       (Rows become columns!)

       STEP 2: HORIZONTAL MIRROR FLIP (Reverse each individual row)
       Transposed:                Reversed Rows (90-deg Clockwise!):
       [ 1   4   7 ]              [ 7   4   1 ]
       [ 2   5   8 ]   =======>   [ 8   5   2 ]
       [ 3   6   9 ]              [ 9   6   3 ]
       
       Total Time: O(N^2) time, ZERO extra allocations!
```

```
       ======================================================================
         PHYSICAL ANALOGY B: THE PEELING ONION PERIMETER (SPIRAL MATRIX LC 54)
       ======================================================================

       Think of peeling a square onion from the outside layer inward:
       
       top ===>  [ 1 ---> 2 ---> 3 ]
                 [ 8             4 ]  <=== right
       bot ===>  [ 7 <--- 6 <--- 5 ]
                   ^
                  left
       
       1. March Top Wall:   left -> right. Peel top layer: top++!
       2. March Right Wall: top -> bottom. Peel right layer: right--!
       3. March Bot Wall:   right -> left. Peel bottom layer: bot--!
       4. March Left Wall:  bottom -> top. Peel left layer: left++!
       
       Boundary Guard: Stop immediately when top > bottom OR left > right!
```

---

### 1.2 Physical Memory Reality of 2D Grids

Physical RAM is strictly **one-dimensional**. A 2D matrix does not exist in hardware as a grid; it is mapped to a contiguous strip of linear memory addresses:

```
Logical 2D Grid (3 x 3):
[ (0,0)  (0,1)  (0,2) ]
[ (1,0)  (1,1)  (1,2) ]
[ (2,0)  (2,1)  (2,2) ]

Physical 1D RAM Layout (Row-Major Order):
[ (0,0), (0,1), (0,2),  (1,0), (1,1), (1,2),  (2,0), (2,1), (2,2) ]
├─── Row 0 ──────────┤ ├─── Row 1 ──────────┤ ├─── Row 2 ──────────┤
```

#### The Hardware Indexing Formula:
For a matrix with $R$ rows and $C$ columns, the physical memory offset of element `(r, c)` is:
$$\mathbf{\text{Offset}(r, c) = r \times C + c}$$
Conversely, any 1D linear index $k \in [0 \dots R \times C - 1]$ maps back to 2D coordinates via:
$$\mathbf{r = k / C, \quad c = k \% C}$$

#### Why Cache Line Locality Dictates Loop Order:
CPU cache lines load 64 contiguous bytes at a time:
- **Row-by-Row Scan (`matrix[r][c]` with inner loop `c`):** Moves sequentially along contiguous memory. The first element loads 16 consecutive integers into L1 cache $\implies$ **15 cache hits out of 16!**
- **Column-by-Column Scan (`matrix[r][c]` with inner loop `r`):** Strides by $C \times 4$ bytes on every step. Jumps across memory lines $\implies$ **Cache miss on almost every access!** Up to **10× slower** on large matrices!

---

### 1.2 C# Runtime Internals: `int[,]` vs `int[][]` (The Performance Paradox)

In .NET / C#, there are two distinct ways to represent a 2D matrix:

1. **Multidimensional Array (`int[,]`):**
   - Allocated as a single contiguous block of memory on the managed heap.
   - Has a single object header.
   - *The Trap:* Every access `matrix[r, c]` incurs a hidden method call (`Get`/`Set`) and multidimensional bounds checks that the .NET JIT compiler struggles to vectorize or optimize away.

2. **Jagged Array (`int[][]` — Array of Arrays):**
   - An outer array where each element is a reference pointing to an independent 1D row array.
   - *The Advantage:* The .NET JIT compiler easily performs **Bounds Check Elimination (BCE)** on 1D arrays and vectorizes loops with SIMD.
   - In practice, **`int[][]` is typically 20% to 50% faster than `int[,]`** in .NET benchmarks, and is the standard format on LeetCode and in Big Tech interviews.

---

### 1.3 The Linear Algebra Decomposition Trick (90° Rotation in $O(1)$ Space)

Suppose an interviewer asks you to rotate an $N \times N$ matrix by **90 degrees clockwise in-place** without allocating any new matrix ($O(1)$ auxiliary space).

Attempting to track 4-way coordinate rotation cycles `(r, c) -> (c, n-1-r) -> ...` directly is error-prone and easy to mess up under pressure.

#### The Elegant Mathematical Decomposition:
A 90° clockwise rotation can be factored into two elementary geometric operations:
$$\mathbf{\text{Rotate } 90^\circ \text{ Clockwise} = \text{Transpose} + \text{Reflect Horizontally (Reverse Rows)}}$$

```
Original Matrix:          Step 1: Transpose (Flip Main Diag)   Step 2: Reverse Each Row
[ 1,  2,  3 ]             [ 1,  4,  7 ]                       [ 7,  4,  1 ]
[ 4,  5,  6 ]    ───►     [ 2,  5,  8 ]              ───►     [ 8,  5,  2 ]
[ 7,  8,  9 ]             [ 3,  6,  9 ]                       [ 9,  6,  3 ]
```

#### How to Transpose In-Place:
Swap elements across the main diagonal ($i == j$ stays unchanged):
$$\text{Swap } \text{matrix}[i][j] \longleftrightarrow \text{matrix}[j][i] \quad \text{for all } j > i$$

#### How to Reflect Horizontally:
For each row $i$, reverse the row using standard two pointers (`left = 0, right = N - 1`).

#### What about 90° Counter-Clockwise?
$$\mathbf{\text{Rotate } 90^\circ \text{ Counter-Clockwise} = \text{Transpose} + \text{Reflect Vertically (Reverse Columns)}}$$
*(Or reverse each row first, then transpose).*

---

### 1.4 The 4-Boundary Invariant Model for Spiral Traversal

Spiral Matrix requires peeling layers of a grid inward like an onion:

```
   top ──────►  [  1   2   3   4  ]  ───┐
                [ 10  11  12   5  ]     │
bottom ──────►  [  9   8   7   6  ]  ◄──┘
                   ▲           ▲
                  left       right
```

#### The 4-Phase Invariant Cycle:
Maintain 4 boundary pointers:
- `top = 0, bottom = R - 1`
- `left = 0, right = C - 1`

While `top <= bottom` and `left <= right`:
1. **Left $\to$ Right along `top`:** Read `matrix[top][col]` for `col` from `left` to `right`. Then contract boundary: `top++`.
2. **Top $\to$ Bottom along `right`:** Read `matrix[row][right]` for `row` from `top` to `bottom`. Then contract boundary: `right--`.
3. **Right $\to$ Left along `bottom`:**
   ⚠️ **CRITICAL GUARD:** Check `if (top <= bottom)` before executing! Read `matrix[bottom][col]` for `col` from `right` down to `left`. Then contract: `bottom--`.
4. **Bottom $\to$ Top along `left`:**
   ⚠️ **CRITICAL GUARD:** Check `if (left <= right)` before executing! Read `matrix[row][left]` for `row` from `bottom` down to `top`. Then contract: `left++`.

#### Why the Guards in Steps 3 and 4 are Mandatory:
For non-square matrices (e.g., $1 \times 4$ or $3 \times 1$):
- In a $1 \times 4$ matrix, Step 1 reads the only row and increments `top` from $0 \to 1$.
- Now `top > bottom`. If you do not guard Step 3 with `if (top <= bottom)`, it will traverse the row **a second time in reverse**, producing duplicate outputs!

---

### 1.5 Interview Spoken Drill (20–30 Seconds)

> *"To rotate an $N \times N$ matrix 90 degrees clockwise in-place, I decompose the rotation into two linear algebra operations: transpose followed by a horizontal row reversal. First, I swap `matrix[i][j]` with `matrix[j][i]` for all $j > i$ to flip over the main diagonal. Then, I reverse each individual row using two pointers. This achieves the exact 90-degree rotation in $O(N^2)$ time with strictly $O(1)$ auxiliary space."*

---

### 1.6 Sparse Matrix Architecture: CSR, COO, and DOK Representations

In large-scale data engineering (graph adjacency matrices, recommender embeddings, natural language term-document matrices), matrices are often **over 99% zeroes**.
Allocating a full $M \times N$ matrix of integers requires $4 \times M \times N$ bytes. For a $100,000 \times 100,000$ matrix, dense storage requires **40 Gigabytes**, resulting in immediate `OutOfMemoryException`.

#### The 3 Canonical Sparse Formats:
1. **COO (Coordinate List):**
   - Stores a list of tuples: `(row, col, value)`.
   - Ideal for constructing matrices incrementally by appending non-zero entries.
   - Poor for random access or row-by-row matrix operations.
2. **DOK (Dictionary of Keys):**
   - Hash table mapping `(row, col) -> value`.
   - $O(1)$ average random access, but incurs substantial memory overhead due to hash bucket structures.
3. **CSR (Compressed Sparse Row) — The Production Gold Standard:**
   - Stores data using **three contiguous flat 1D arrays**:
     - `values[]`: The non-zero elements in row-major order (size $=\text{nnz}$).
     - `colIndices[]`: The column index for each element in `values[]` (size $=\text{nnz}$).
     - `rowPointers[]`: Pointers into `values[]` indicating where each row begins (size $= M + 1$).
   - **Memory Advantage:** Total memory is $O(\text{nnz} + M)$, dropping 40 GB to mere megabytes.
   - **Cache Efficiency:** Matrix-vector multiplication $y = A \cdot x$ iterates contiguously across `values` and `colIndices` with near-perfect hardware prefetching:
     ```csharp
     // CSR Matrix-Vector Multiply: O(nnz) time!
     for (int r = 0; r < M; r++) {
         double sum = 0;
         for (int idx = rowPointers[r]; idx < rowPointers[r + 1]; idx++) {
             sum += values[idx] * x[colIndices[idx]];
         }
         y[r] = sum;
     }
     ```

---

### 1.7 Strassen's Fast Matrix Multiplication Recurrence

Standard matrix multiplication of two $N \times N$ matrices requires 8 sub-matrix multiplications of size $(N/2) \times (N/2)$ plus additions:
$$T(N) = 8T(N/2) + O(N^2) \implies O(N^{\log_2 8}) = O(N^3)$$

Volker Strassen discovered that 8 sub-matrix multiplications can be reduced to **7 multiplications** by computing 10 clever linear combinations of sub-matrices:
$$T(N) = 7T(N/2) + O(N^2)$$
By the Master Theorem ($a = 7, b = 2, d = 2$):
$$\log_b a = \log_2 7 \approx 2.807 > 2 \implies \mathbf{O(N^{\log_2 7}) \approx O(N^{2.807})}$$
While Strassen's algorithm incurs higher constant factors and numerical instability for small matrices, it forms the theoretical foundation for all fast sub-cubic matrix algebra in scientific computing.

---

### 1.8 In-Place Array State-Encoding: Sign-Flipping & Cyclic Placement

A recurring Big Tech interview theme is eliminating $O(N)$ space when finding duplicates or missing elements in an array where values are constrained to $[1, N]$:

1. **Sign-Flipping Invariant:**
   - Since values are in $[1, N]$, each value $x$ can be treated as a valid 0-based index `abs(x) - 1`.
   - To mark an index as "seen", negate the value at that index: `nums[idx] = -nums[idx]`.
   - If `nums[idx]` is *already* negative, we have detected a duplicate!
   - Canonical problems: [LeetCode 448] Find All Numbers Disappeared in an Array, [LeetCode 442] Find All Duplicates.

2. **Cyclic Placement Invariant:**
   - In a zero-indexed array of length $N$ with elements $[1, N]$, every element $x$ belongs at canonical index $x - 1$.
   - Using a while-loop swap: `while (nums[i] > 0 && nums[i] <= N && nums[nums[i]-1] != nums[i]) Swap(nums, i, nums[i]-1)`.
   - Each swap places at least one element into its permanent home.
   - Total swaps $\le N \implies$ strictly **$O(N)$ time and $O(1)$ space**.
   - Canonical problem: [LeetCode 41] First Missing Positive (Hard).

---

### 1.9 ⚙️ Core Operations Deep-Dive: In-Place Matrix Transposition, Symmetry Reflections & Spiral Peeling

#### Dimension 1: Operation Contract & Big-O Bounds

##### 2D In-Place Geometric Primitives (`RotateImage`, `SpiralOrder`, `SetZeroes`)
- **Signatures:**
  - `public void Rotate(int[][] matrix)`: $90^\circ$ clockwise in-place rotation via Transpose + Horizontal Reflection in $\Theta(N^2)$ time and $O(1)$ space.
  - `public IList<int> SpiralOrder(int[][] matrix)`: 4-boundary onion-peel traversal in $\Theta(M \times N)$ time and $O(1)$ auxiliary space.
  - `public void SetZeroes(int[][] matrix)`: Boundary-flagged zero projection in $\Theta(M \times N)$ time and $O(1)$ auxiliary space.
- **Preconditions:**
  - `Rotate`: Square matrix ($N \times N$, $N \ge 1$).
  - `SpiralOrder`: Rectangular matrix ($M \times N$, $M, N \ge 1$).
  - `matrix` references are valid non-null jagged arrays with uniform row lengths.
- **Postconditions:**
  - For `Rotate`: Every element at $(r, c)$ is mapped to $(c, N - 1 - r)$ with zero heap allocations.
  - For `SpiralOrder`: Emits all $M \times N$ elements in strictly clockwise order without duplicate or omitted cells.
- **Complexity Bounds:**

| Strategy | Time Complexity | Auxiliary Space | Heap Allocations | Cache Locality Pattern |
| :--- | :--- | :--- | :--- | :--- |
| **Transpose + Row Reverse** | **$\Theta(N^2)$** | **$O(1)$** | **Zero** | Row-major transpose + sequential swap |
| **Direct 4-Cycle Ring Swap**| $\Theta(N^2)$ | $O(1)$ | Zero | Strided 4-way coordinate hopping |
| **Auxiliary Output Buffer** | $\Theta(N^2)$ | $O(N^2)$ | $N \times N$ matrix | Disallowed by in-place constraints |
| **4-Boundary Spiral Sweep** | $\Theta(M \times N)$ | $O(1)$ extra | 1 List for output | Mixed horizontal/vertical scans |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
               Transpose + Reverse 90° Clockwise Flow
                                 │
                   [Input: int[][] matrix (N x N)]
                                 │
                   [Phase 1: Transpose In-Place]
                     [For r = 0 to N - 1]
                       [For c = r + 1 to N - 1]
                         [Swap matrix[r][c] <-> matrix[c][r]]
                                 │
                   [Phase 2: Reverse Each Row]
                     [For r = 0 to N - 1]
                       [left = 0, right = N - 1]
                       [While left < right]
                         [Swap matrix[r][left] <-> matrix[r][right]]
                         [left++, right--]
                                 │
                                 ▼
                     [Matrix Rotated In-Place!]
```

```
               4-Boundary Spiral Peeling Logic
                                │
                 [Init: top = 0, bottom = M - 1,
                        left = 0, right = C - 1]
                                │
                 [top <= bottom AND left <= right?]
                ┌───────────────┴───────────────┐
                ▼                               ▼
               YES                              NO ──► [Return result]
                │
     1. Traverse [left..right] on 'top' row ──► [top++]
                │
     2. Traverse [top..bottom] on 'right' col ──► [right--]
                │
     3. [top <= bottom?]
       ┌────────┴────────┐
      YES                NO
       │                 │
     [Traverse [right..left] on 'bottom' row; bottom--]
       │                 │
       └────────┬────────┘
                ▼
     4. [left <= right?]
       ┌────────┴────────┐
      YES                NO
       │                 │
     [Traverse [bottom..top] on 'left' col; left++]
       │                 │
       └────────┬────────┘
                ▼
         (Next Ring Loop)
```

---

#### Dimension 3: Visual ASCII State Transitions

##### 1. Coordinate Algebra Decomposition: $90^\circ$ Clockwise
```
Original Coordinates: (r, c)
Matrix 3x3:
(0,0)  (0,1)  (0,2)
(1,0)  (1,1)  (1,2)
(2,0)  (2,1)  (2,2)

Step 1: Transpose (Flip across main diagonal: r <-> c):
(r, c) ──► (c, r)
(0,0)  (1,0)  (2,0)
(0,1)  (1,1)  (2,1)
(0,2)  (1,2)  (2,2)

Step 2: Reverse Each Row (Horizontal Reflection: c' = N - 1 - c):
(c, r) ──► (c, N - 1 - r)
(2,0)  (1,0)  (0,0)
(2,1)  (1,1)  (0,1)
(2,2)  (1,2)  (0,2)

Composite Transformation: (r, c) ──► (c, N - 1 - r).
Matches 90° Clockwise Rotation Identically!
```

---

#### Dimension 4: Invariant Preservation Proof

##### Theorem (Composition of Involutions for Grid Rotation):
Let $T$ be matrix transposition and $R_H$ be horizontal reflection across the vertical bisector. The operator composition $R_H \circ T$ is an exact $90^\circ$ clockwise rotation.

##### Mathematical Proof:
1. Define the coordinate transformation functions for an $N \times N$ matrix:
   $$T(r, c) = (c, r)$$
   $$R_H(r, c) = (r, N - 1 - c)$$
2. Evaluating the function composition $(R_H \circ T)(r, c)$:
   $$(R_H \circ T)(r, c) = R_H(T(r, c)) = R_H(c, r)$$
3. Applying the definition of $R_H$ where the row input is $c$ and the column input is $r$:
   $$R_H(c, r) = (c, N - 1 - r)$$
4. A rigid clockwise rotation by $90^\circ$ around the matrix center maps Cartesian unit vectors:
   - Row $r$ becomes Column $N - 1 - r$.
   - Column $c$ becomes Row $c$.
   Hence, $(r, c) \mapsto (c, N - 1 - r)$.
5. Since the algebraic mappings are identical:
   $$R_H \circ T \equiv \text{Rotate}_{90^\circ\text{CW}}$$
6. Both $T$ and $R_H$ are involutions ($T^2 = I$ and $R_H^2 = I$) operating purely via in-place pairwise swaps.
7. Therefore, the sequence of swaps preserves all values without loss or auxiliary storage, executing in $\frac{N(N-1)}{2} + N \cdot \frac{N}{2} = N^2 - \frac{N}{2} \in \Theta(N^2)$ time and $O(1)$ space. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Edge Case Scenario | Concrete Input | Danger / Failure Mode | Invariant Protection Mechanism |
| :--- | :--- | :--- | :--- |
| **$1 \times 1$ Matrix** | `[[1]]` | Transpose loop `c = r + 1` out of bounds | Transpose condition `c < 1` fails for $r=0$; row reverse $0 < 0$ fails. Operates safely as no-op. |
| **$1 \times N$ Matrix (Spiral)** | `[[1, 2, 3, 4]]` | Duplicate backward read | Step 1 increments `top = 1 > bottom = 0`. Step 3 guard `if (top <= bottom)` prevents reverse duplicate scan. |
| **$N \times 1$ Matrix (Spiral)** | `[[1], [2], [3]]` | Duplicate upward read | Step 2 decrements `right = -1 < left = 0`. Step 4 guard `if (left <= right)` prevents upward duplicate scan. |
| **Even Matrix ($2 \times 2$)** | `[[1, 2], [3, 4]]` | Center inversion | Transpose swaps (0,1) with (1,0); row reverses swap row 0 and row 1. Accurately maps to `[[3, 1], [4, 2]]`. |
| **Matrix with Zeros in Row 0 / Col 0** | `[[0, 1], [1, 1]]` | Premature overwrite in `SetZeroes` | Use two separate boolean flags `rowZero`, `colZero` before using row 0 / col 0 as state indicators. |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

---

### Problem 1: LeetCode 48 — Rotate Image (Medium)

> You are given an `n x n` 2D `matrix` representing an image, rotate the image by **90 degrees (clockwise)**.
> You have to rotate the image **in-place**, which means you have to modify the input 2D matrix directly. **DO NOT** allocate another 2D matrix and do the rotation.

#### Visual Step-by-Step Trace:
`matrix = [[1, 2, 3], [4, 5, 6], [7, 8, 9]]`

**Step 1: In-Place Transpose (Main Diagonal Reflection)**
```
Only swap where j > i:
i = 0, j = 1: Swap matrix[0][1] (2) and matrix[1][0] (4)
i = 0, j = 2: Swap matrix[0][2] (3) and matrix[2][0] (7)
i = 1, j = 2: Swap matrix[1][2] (6) and matrix[2][1] (8)

Matrix after Transpose:
[ 1,  4,  7 ]
[ 2,  5,  8 ]
[ 3,  6,  9 ]
```

**Step 2: Reverse Each Row Horizontally**
```
Row 0: Reverse [1, 4, 7] -> [7, 4, 1]
Row 1: Reverse [2, 5, 8] -> [8, 5, 2]
Row 2: Reverse [3, 6, 9] -> [9, 6, 3]

Final Matrix:
[ 7,  4,  1 ]
[ 8,  5,  2 ]
[ 9,  6,  3 ]  (Correct!)
```

#### Production C# Implementation:
```csharp
public class SolutionRotateImage {
    public void Rotate(int[][] matrix) {
        int n = matrix.Length;

        // Step 1: Transpose matrix in-place (swap over main diagonal)
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                int temp = matrix[i][j];
                matrix[i][j] = matrix[j][i];
                matrix[j][i] = temp;
            }
        }

        // Step 2: Reverse each row using opposite-ends two pointers
        for (int i = 0; i < n; i++) {
            int left = 0;
            int right = n - 1;
            while (left < right) {
                int temp = matrix[i][left];
                matrix[i][left] = matrix[i][right];
                matrix[i][right] = temp;
                left++;
                right--;
            }
        }
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(N^2)$ — Transpose visits $\frac{N(N-1)}{2}$ pairs; reversing rows touches all $N^2$ elements. Total operations $\approx 1.5 N^2 = O(N^2)$.
- **Space Complexity:** **$O(1)$ auxiliary space** — strictly in-place coordinate swaps.

---

### Problem 2: LeetCode 54 — Spiral Matrix (Medium)

> Given an `m x n` `matrix`, return all elements of the `matrix` in **spiral order**.

#### Visual Step-by-Step Trace on Non-Square Matrix:
`matrix = [[1, 2, 3, 4], [5, 6, 7, 8], [9, 10, 11, 12]]` ($3 \times 4$)
Initialize: `top = 0, bottom = 2, left = 0, right = 3`

```
Cycle 1:
 1. Left -> Right on top (0): [1, 2, 3, 4]  --> top becomes 1
 2. Top -> Bottom on right (3): [8, 12]     --> right becomes 2
 3. Right -> Left on bottom (2):
    Check: top (1) <= bottom (2)? YES.
    Read: [11, 10, 9]                       --> bottom becomes 1
 4. Bottom -> Top on left (0):
    Check: left (0) <= right (2)? YES.
    Read: [5]                               --> left becomes 1

Cycle 2:
 Bounds are now: top = 1, bottom = 1, left = 1, right = 2
 1. Left -> Right on top (1): [6, 7]        --> top becomes 2
 2. Top -> Bottom on right (2):
    row from top (2) to bottom (1) -> loop does not execute -> right becomes 1
 3. Right -> Left on bottom (1):
    Check: top (2) <= bottom (1)? FALSE!
    Guard triggers! Prevents duplicate re-reading of [6, 7].
 4. Bottom -> Top on left (1):
    Check: left (1) <= right (1)? But loop condition top (2) <= bottom (1) terminates!

Result: [1, 2, 3, 4, 8, 12, 11, 10, 9, 5, 6, 7]  (12 elements, complete!)
```

#### Production C# Implementation:
```csharp
public class SolutionSpiralMatrix {
    public IList<int> SpiralOrder(int[][] matrix) {
        var result = new List<int>();
        if (matrix == null || matrix.Length == 0) return result;

        int top = 0;
        int bottom = matrix.Length - 1;
        int left = 0;
        int right = matrix[0].Length - 1;

        while (top <= bottom && left <= right) {
            // 1. Traverse Right across the top boundary
            for (int col = left; col <= right; col++) {
                result.Add(matrix[top][col]);
            }
            top++;

            // 2. Traverse Down along the right boundary
            for (int row = top; row <= bottom; row++) {
                result.Add(matrix[row][right]);
            }
            right--;

            // 3. Traverse Left across the bottom boundary (Guard against single-row duplicates)
            if (top <= bottom) {
                for (int col = right; col >= left; col--) {
                    result.Add(matrix[bottom][col]);
                }
                bottom--;
            }

            // 4. Traverse Up along the left boundary (Guard against single-col duplicates)
            if (left <= right) {
                for (int row = bottom; row >= top; row--) {
                    result.Add(matrix[row][left]);
                }
                left++;
            }
        }

        return result;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(M \times N)$ — each element is visited and added to `result` exactly once.
- **Space Complexity:** $O(1)$ auxiliary space (excluding the output list of size $M \times N$).

---

### Problem 3: LeetCode 59 — Spiral Matrix II (Medium)

> Given a positive integer `n`, generate an `n x n` `matrix` filled with elements from `1` to `n^2` in spiral order.

#### The Inverse Formulation:
Instead of reading from a matrix into a list, we maintain a running counter `num = 1 \dots n^2` and write into `matrix[row][col]` following the exact same 4-boundary contraction model!

#### Production C# Implementation:
```csharp
public class SolutionSpiralMatrixII {
    public int[][] GenerateMatrix(int n) {
        int[][] matrix = new int[n][];
        for (int i = 0; i < n; i++) {
            matrix[i] = new int[n];
        }

        int top = 0, bottom = n - 1;
        int left = 0, right = n - 1;
        int val = 1;

        while (top <= bottom && left <= right) {
            // Left to Right
            for (int col = left; col <= right; col++) {
                matrix[top][col] = val++;
            }
            top++;

            // Top to Bottom
            for (int row = top; row <= bottom; row++) {
                matrix[row][right] = val++;
            }
            right--;

            // Right to Left
            if (top <= bottom) {
                for (int col = right; col >= left; col--) {
                    matrix[bottom][col] = val++;
                }
                bottom--;
            }

            // Bottom to Top
            if (left <= right) {
                for (int row = bottom; row >= top; row--) {
                    matrix[row][left] = val++;
                }
                left++;
            }
        }

        return matrix;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(N^2)$ — fills all $N^2$ cells once.
- **Space Complexity:** $O(1)$ auxiliary space (excluding the required $N \times N$ output matrix).

---

### Problem 4: LeetCode 41 — First Missing Positive (Hard) ⭐⭐⭐

> Given an unsorted integer array `nums`, return the smallest positive integer that is not present in `nums`.
> You must implement an algorithm that runs in **$O(N)$ time** and uses **$O(1)$ auxiliary space**.

#### Algorithmic Invariant: Cyclic Placement
The smallest missing positive must lie in the range $[1, N + 1]$.
We can use the array itself as a hash table: each positive number $x \in [1, N]$ belongs at index $x - 1$.
We place each number at its correct index using in-place swaps.

```csharp
public class SolutionFirstMissingPositive {
    public int FirstMissingPositive(int[] nums) {
        int n = nums.Length;

        // Phase 1: Cyclic placement
        for (int i = 0; i < n; i++) {
            // While nums[i] is a valid 1-based target and not already at its home
            while (nums[i] > 0 && nums[i] <= n && nums[nums[i] - 1] != nums[i]) {
                int targetIndex = nums[i] - 1;
                // Swap nums[i] and nums[targetIndex]
                int temp = nums[i];
                nums[i] = nums[targetIndex];
                nums[targetIndex] = temp;
            }
        }

        // Phase 2: Identify the first index where nums[i] != i + 1
        for (int i = 0; i < n; i++) {
            if (nums[i] != i + 1) {
                return i + 1;
            }
        }

        // If all 1..n are placed correctly, missing is n + 1
        return n + 1;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(N)$ — Although there is a nested while loop, each swap places at least one element into its permanent destination where it will never be swapped again. Total swaps across the entire loop cannot exceed $N \implies 2N$ total operations.
- **Space Complexity:** $O(1)$ — modifies input array strictly in-place.

---

## 3. 🏋️ PRACTICE: Your Daily Challenges

Apply 2D matrix transformations on LeetCode:

### Problem 1 (In-Place Symmetries): LeetCode 48 — Rotate Image (Medium)
- **Goal:** Rotate $N \times N$ matrix 90° clockwise in $O(1)$ auxiliary space.
- **Target Complexity:** $O(N^2)$ time, $O(1)$ space.

### Problem 2 (Boundary Contraction): LeetCode 54 — Spiral Matrix (Medium)
- **Goal:** Read arbitrary $M \times N$ matrix in spiral order with boundary guard conditions.
- **Target Complexity:** $O(M \times N)$ time, $O(1)$ space.

### Problem 3 (Matrix Construction): LeetCode 59 — Spiral Matrix II (Medium)
- **Goal:** Fill an $N \times N$ matrix with $1 \dots N^2$ in spiral order.
- **Target Complexity:** $O(N^2)$ time, $O(1)$ space.

### Problem 4 (In-Place State Encoding): LeetCode 41 — First Missing Positive (Hard)
- **Goal:** Find the first missing positive in $O(N)$ time and $O(1)$ auxiliary space using cyclic placement.
- **Target Complexity:** $O(N)$ time, $O(1)$ space.

### Bonus / Extension Challenge: LeetCode 73 — Set Matrix Zeroes (Medium)
- **Goal:** If `matrix[r][c] == 0`, set its entire row and column to 0 **in-place with $O(1)$ extra space**.
- **Hint:** Use the first row (`matrix[0]`) and first column (`matrix[][0]`) as in-place storage flags! Use two boolean variables `firstRowZero` and `firstColZero` to track whether row 0 and col 0 themselves had zeroes.

---

## 4. 🔗 CONNECT: The Pattern Decision Bridge

```
┌────────────────────────────────────────────────────────────────────────┐
│                        2D Matrix Problem Taxonomy                      │
└────────────────────────────────────────────────────────────────────────┘
                   │
                   ├─► Rotate 90° Clockwise in-place ───────────► Transpose + Reverse Rows [LC 48]
                   │
                   ├─► Rotate 90° Counter-Clockwise in-place ───► Transpose + Reverse Columns
                   │
                   ├─► Layer-by-layer peeling / construction ──► 4-Boundary Pointers (Top, Bottom, Left, Right)
                   │                                             [LC 54, LC 59]
                   │
                   ├─► In-place state marking with O(1) space ──► Use Row 0 & Col 0 as flag bitsets [LC 73]
                   │                                             or Cyclic Placement / Sign-Flipping [LC 41, LC 448]
                   │
                   ├─► Massive sparse matrices (>95% zeroes) ──► Compressed Sparse Row (CSR) Layout
                   │
                   └─► Search in row/column sorted matrix ──────► Saddleback Search / 1D Binary Search (Day 30)
                                                                 [LC 74, LC 240]
```

### Preview for Day 30: 2D Matrix Search Patterns
Today we operated on matrix transformations and geometric rotations.
Tomorrow in **Day 30**, we tackle **Searching in 2D Matrices**:
- When rows and columns are strictly sorted sequentially $\implies$ **Virtual 1D Binary Search** in $O(\log(M \times N))$.
- When only individual rows and columns are sorted independently $\implies$ **Saddleback Search** starting from the top-right corner in $O(M + N)$.

---

## 5. 🎯 Day 29 Checkpoint Questions

Verify your mastery of 2D memory layouts and geometric invariants:

1. **JIT Bounds Check Elimination:** Why is `int[][]` typically faster than `int[,]` in modern .NET runtimes, despite the extra pointer dereference per row?
2. **Transpose Range Invariant:** In `Rotate Image`, why does the transpose inner loop iterate `for (int j = i + 1; j < n; j++)` starting at `i + 1` instead of `0`? What catastrophic bug happens if it starts at `0`?
3. **The Non-Square Spiral Trap:** Trace what happens in LeetCode 54 (Spiral Matrix) on a $1 \times 4$ matrix `[[1, 2, 3, 4]]` if you remove the guard condition `if (top <= bottom)` before Step 3.
4. **Counter-Clockwise Formula:** Express a 90° counter-clockwise rotation as a combination of Transpose and row/column reflection. What are the two valid combinations?
5. **CSR Structure:** What are the three 1D arrays that compose Compressed Sparse Row (CSR) format, and why does CSR matrix-vector multiplication achieve $O(\text{nnz})$ time instead of $O(M \times N)$?
6. **Cyclic Placement Invariant:** In LeetCode 41 (First Missing Positive), why is the total number of swaps across all iterations of the outer loop bounded by $N$, despite the inner `while` loop?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 029 (Week 05)` |
| **Title** | Week 5 — Day 29: 2D Matrix Transformations & In-Place Symmetries |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 05 2d Matrices String Matching Bitwise |
| **Direct Prerequisite** | [day-028-integration](../week-04-advanced-binary-search-intervals/day-028-integration.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for the core algorithm/container structures implemented above.
- **Prerequisite Math & Syntax Refresher:** Row-major index flattening (`idx = r * cols + c`), transpose/reflection symmetries, two's complement representation, and XOR abelian group identities ($x \oplus x = 0$, $x \oplus 0 = x$).
- **In Scope:** 2D matrix traversal/in-place symmetry transforms, saddleback search, and fundamental bitwise/XOR array patterns.
- **Out of Scope:** Dense BLAS/Strassen linear algebra (Phase 9) and SIMD hardware intrinsics/SWAR (Phase 11).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** $R \times C$ grid $M[r, c]$ or bit-vector word; **Interface:** `Get(r, c)`, `Rotate90()`, `Search(target)`, bitwise masks; **Representation:** jagged `T[][]` vs rectangular `T[,]` vs flat 1D `T[R * C]`; **Implementation:** cache-friendly row-major traversal and in-place 4-way cycle swaps.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-null rectangular matrix ($R \ge 0, C \ge 0$), square ($R = C$) for in-place 90-degree rotation. Edge inputs: $0 \times 0$, $1 \times 1$, $1 \times N$ row vector, $N \times 1$ column vector, `int.MinValue` sign-bit negation.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost Word-RAM ($w = 64$); explicitly account for spatial locality (row-major $O(RC/B)$ cache transfers vs column-major cache misses).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | $4 \times 4$ matrix traced across 4-way layer rotation or staircase search from top-right corner. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | $1 \times 1$ matrix, rectangular $2 \times 5$ matrix, and `int.MinValue` (`-2147483648`) under bitwise negation. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Column-major traversal of a $4096 \times 4096$ matrix causing power-of-2 cache-set conflict thrashing compared to row-major or tiled traversal. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Layer/boundary shrinking invariant (`top <= bottom`, `left <= right`) and staircase elimination invariant (each step strictly eliminates one full row or column).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Span<T>` over flat `T[]`, `System.Numerics.BitOperations`, `System.Buffers.ArrayPool<T>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs` (`PopCount`, `TrailingZeroCount`, `LeadingZeroCount`)
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (rectangular vs SZArray layout)
- **Runtime Guarantees, Optimizations & Limitations:** In .NET, multi-dimensional `T[,]` arrays incur extra bounds/stride math compared to jagged `T[][]` or flattened 1D `T[r * cols + c]` via `Span<T>`. `BitOperations` maps directly to hardware instructions (`POPCNT`, `TZCNT`, `LZCNT`) on x64/ARM64.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Square and skewed rectangular matrices ($R \gg C$ and $C \gg R$). |
| **Scaling Sizes (`n`)** | $N \times N$ with $N \in \{64, 512, 2048, 4096\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten `T[,]` to 1D `T[]` with `r * cols + c` indexing and apply cache blocking (32x32 or 64x64 tiles) for in-place/out-of-place transposes.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
