---
title: "Week 8 — Day 52: Monotonic Stack Boundary Formulations & Area Problems"
---

In **Day 51**, we established the foundational mechanics of monotonic stacks to solve Next Greater and Smaller Element queries in amortized $O(N)$ time.

Today, we conquer one of the most celebrated geometric algorithmic patterns in Big Tech interviews:
1. **The Histogram Inversion Principle:** Transforming an $O(N^2)$ interval search into an $O(N)$ bottleneck height optimization.
2. **The Monotonic Increasing Stack:** Finding both the First Smaller to the Left ($L$) and First Smaller to the Right ($R$) in a single linear pass.
3. **The Width Invariant:** Proving why $\mathbf{\text{width} = (stack.Count == 0) \ ? \ i : i - stack.Peek() - 1}$ is mathematically bulletproof.
4. **The Virtual Zero Sentinel:** Eliminating edge cases and post-loop cleanup routines.
5. **2D Grid Reduction ([LeetCode 85]):** Projecting 2D binary matrices into running 1D histogram baselines.

---

## 1. 🧠 TEACH: Concept & Invariants

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* **Monotonic Stack Boundary Formulations** compute optimal geometric areas (histograms, rectangles) by using monotonic stacks to identify the maximal left and right extent of each element.
  - *Core Invariants:* Boundary Width Invariant: For bar $h$ popped at index $mid$, its right boundary is the arriving index $i$ and its left boundary is the remaining stack top: $\text{Width} = i - \text{stack.Peek()} - 1$; Virtual Sentinel Invariant: Appending a virtual 0-height bar at index $N$ (and $-1$ at bottom) forces all remaining bars to flush and calculate.
  - *Misconception Check:* The width is *not* simply $i - mid$; the width extends from the left boundary (the new stack top after popping $mid$) to the right boundary ($i$), because all bars in between were strictly taller and previously popped.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the $O(N^2)$ brute-force expansion of rectangular histogram areas.
  - *Complexity Advantage:* Reduces Largest Rectangle in Histogram from $O(N^2)$ to optimal $O(N)$ linear time.
- **3. WHEN:**
  - *When to Choose / Signal Words:* "Largest Rectangle in Histogram" (LC 84), "Maximal Rectangle" (LC 85). Signal words: "largest rectangle in histogram", "maximal rectangle of 1s in 2D binary matrix".
  - *When to Avoid / Failure Modes:* When bars cannot be treated as contiguous or when shapes are non-rectangular.
- **4. WHERE:**
  - *Physical CLR Memory:* Integer index stack on managed heap; appending virtual sentinel or flushing stack at array end.
  - *Production Systems:* Computer graphics silhouette bounding box aggregation, silicon chip floorplan area optimization, image processing morphological open operations.
- **5. WHO:**
  - *Spoken Script:* "In Largest Rectangle in Histogram, I maintain a monotonic increasing stack of bar indices. When a shorter bar arrives, it serves as the right boundary for the popped bar, while the remaining stack top serves as the left boundary. The width is $i - \text{top} - 1$, computing all areas in $O(N)$ time."
  - *Interviewer Evaluation Lens:* Checks derivation of the width formula $i - \text{top} - 1$, handling of empty stack left boundary, and virtual sentinel flushing.
- **6. HOW:**
  - *Cost Model:* Time: $O(N)$ single pass; Space: $O(N)$ auxiliary stack space.
  - *State Transition Trace (LC 84):* `heights=[2, 1, 5, 6, 2, 3] -> 1 pops 2: area = 2 * (1 - (-1) - 1) = 2 -> 2 pops 6: area = 6 * (4 - 2 - 1) = 6 -> 2 pops 5: area = 5 * (4 - 1 - 1) = 10 (Max Area!)`.


---

### 1.1 Physical Mental Model — The Horizontal Bridge Beam & The Two Shorter Columns

**Everyday Analogy: Laying Bridge Beams across Stone Pillars**

Imagine an array of stone pillars of varying heights standing side-by-side. You want to build the largest rectangular bridge span:
- For any pillar `mid` of height $H$, you try to lay a horizontal steel beam of height $H$ across the pillars.
- How far can that steel beam extend horizontally?
  - **To the Right:** It stretches across taller pillars, but the moment it encounters a pillar **SHORTER than $H$**, it has no support! It must STOP at the **First Shorter Pillar to the Right ($R$)**!
  - **To the Left:** It stretches backward until it hits the **First Shorter Pillar to the Left ($L$)**!
- The maximum span supported by pillar `mid` has:
  $$\text{Width} = R - L - 1$$
  $$\text{Area} = \text{height}[\text{mid}] \times (R - L - 1)$$

```
          L (Shorter Left Wall)               R (Shorter Right Wall)
          ▼                                   ▼
Pillars: [ 1 ]  [ 5 ]  [ 6 ]  [ 5 ]  [ 7 ]  [ 2 ]
                  ▲      ▲      ▲      ▲
                  └──────┴──────┴──────┘
                  Steel beam of height 5 stretches across 4 pillars!
                  Width = R - L - 1 = 5 - 0 - 1 = 4!
                  Area = 5 * 4 = 20!
```

---

**The Monotonic Stack's Dual-Boundary Revelation:**

How does a **Monotonic Increasing Stack** find both $L$ and $R$ in a single $O(1)$ pop?
- The stack stores pillar indices in strictly increasing order of height.
- When an incoming pillar $i$ is **shorter** than the stack's top pillar `mid`:
  1. **Right Wall Revealed ($R$):** The incoming pillar $i$ is the FIRST pillar shorter than `mid` to the right! So $R = i$.
  2. **Pop `mid`:** We pop `mid` from the stack.
  3. **Left Wall Revealed ($L$):** Who is now at the top of the stack? Because the stack was monotonically increasing, the person sitting directly beneath `mid` is the **FIRST pillar shorter than `mid` to the left!** So $L = \text{stack.Peek()}$!

```
BEFORE POP:                              AFTER POP:
Stack: [ L, mid ]                        Popped: mid
Incoming shorter bar i arrives:          Right Wall R = i
                                         Left Wall  L = stack.Peek()
                                         Width = i - stack.Peek() - 1!
```

Both boundaries $L$ and $R$ are extracted **simultaneously in $O(1)$ time** without a single lookahead!

---

### 1.2 The Histogram Optimization Dilemma

Given an array of non-negative integers `heights` where each bar has width 1, find the area of the largest rectangle that fits inside the histogram:

```
        ┌───┐
        │ 6 │
    ┌───┼───┤
    │ 5 │ 6 │
    │ 5 │ 6 │     ┌───┐
┌───┼───┼───┼───┬─┼───┤
│ 2 │ 1 │ 5 │ 6 │2│ 3 │
└───┴───┴───┴───┴─┴───┘
Index: 0   1   2   3   4   5
Heights: [2, 1, 5, 6, 2, 3]
```

- **The Naive Approach ($O(N^2)$):**
  - Check every possible span $[i \dots j]$.
  - The height of the rectangle is $\min(heights[i \dots j])$.
  - The area is $(j - i + 1) \times \min(heights[i \dots j])$.
  - With $O(N^2)$ pairs, this takes $O(N^2)$ time $\implies$ **TLE for $N = 10^5$**.

---

### 1.2 The Bottleneck Inversion Principle

Instead of asking: *"For each pair of endpoints, what is the minimum bar?"*
We **invert the perspective** and ask:

> [!TIP]
> **The Bottleneck Framing:** For each bar `mid`, what is the **widest rectangle** where `heights[mid]` is the **limiting (shortest) bar**?

For any bar `mid` to act as the bottleneck height of a rectangle, the rectangle can extend:
- **To the Right:** As long as subsequent bars have height $\ge heights[mid]$. It must stop at the **First Smaller Element to the Right** ($R$).
- **To the Left:** As long as preceding bars have height $\ge heights[mid]$. It must stop at the **First Smaller Element to the Left** ($L$).

```
           L (First Smaller Left)        R (First Smaller Right)
           ▼                             ▼
       ... 1 [ 5   6   5   7 ] 2 ...
                   ▲
                  mid (height = 5)

Width = R - L - 1
Area  = heights[mid] * (R - L - 1)
```

---

### 1.3 The Monotonic Increasing Stack Mechanics

How do we find both $L$ and $R$ for every bar in a single pass?
**We maintain a Monotonic Increasing Stack of Indices** (values increase from bottom to top).

#### The Discovery Moment:
When we encounter an incoming bar $i$ such that:
$$heights[i] < heights[stack.Peek()]$$
The bar at the top of the stack (`mid = stack.Pop()`) can **no longer extend to the right**!
1. **Right Boundary ($R$):** The incoming bar $i$ is precisely the **First Smaller Element to the Right** of `mid`! Thus, $R = i$.
2. **Left Boundary ($L$):** What is the First Smaller Element to the Left of `mid`?
   - Because the stack is strictly increasing, the element *immediately below* `mid` in the stack was the last element smaller than `mid`!
   - Thus, the new top of the stack (`stack.Peek()`) is $L$!
   - If the stack is empty after popping, it means there was **no smaller element to the left** (all preceding bars were $\ge heights[mid]$), so $L = -1$.

#### The Universal Width Formula:
$$\mathbf{\text{width} = (stack.Count == 0) \ ? \ i : i - stack.Peek() - 1}$$
$$\mathbf{\text{area} = heights[mid] \times \text{width}}$$

---

### 1.4 The Flush Trap & The Virtual Zero Sentinel

Consider a strictly increasing histogram: `heights = [1, 2, 3, 4, 5]`.
- Every incoming bar is greater than the previous bar.
- Every bar is pushed onto the stack.
- When the loop finishes, **zero bars have been popped**! No areas were computed!

#### The Sentinel Solution:
Run the loop from $i = 0$ to $i = N$ (inclusive, $N + 1$ iterations):
- At index $i = N$, define a virtual sentinel bar with **$height = 0$**.
- Because $0$ is strictly less than any valid histogram bar ($height \ge 0$), encountering $heights[N] = 0$ forces the `while` loop to pop and calculate the area for **every single bar remaining in the stack**!
- Zero post-loop cleanup code required!

---

### 1.5 2D Matrix Reduction: Maximal Rectangle ([LeetCode 85])

Given a 2D binary matrix of `'0'`s and `'1'`s, find the largest rectangle containing only `'1'`s.

```
Matrix:
1  0  1  0  0       Row 0 Histogram: [1, 0, 1, 0, 0] -> Max Area = 1
1  0  1  1  1  ──►  Row 1 Histogram: [2, 0, 2, 1, 1] -> Max Area = 3
1  1  1  1  1       Row 2 Histogram: [3, 1, 3, 2, 2] -> Max Area = 6!
1  0  0  1  0       Row 3 Histogram: [4, 0, 0, 3, 0] -> Max Area = 4
```

#### The Dynamic Histogram Baseline:
Treat each row of the matrix as the horizontal ground of a histogram:
- Maintain an array `int[] heights = new int[cols]`.
- For each row $r$:
  - If `matrix[r][c] == '1'`: `heights[c] += 1` (accumulate vertical height).
  - If `matrix[r][c] == '0'`: `heights[c] = 0` (ground is broken; height resets to 0!).
  - Run **LeetCode 84 (Largest Rectangle in Histogram)** on `heights`.
- Overall Time Complexity: $M$ rows $\times O(N)$ per row = $\mathbf{O(M \times N)}$.

---

### 1.6 Interview Spoken Drill (20–30 Seconds)

> *"To find the largest rectangle in a histogram in $O(N)$ time, I invert the problem: for each bar, I determine the widest span where that bar is the bottleneck height. I maintain a monotonic increasing stack of indices. When an incoming bar is shorter than the stack top, it establishes the right boundary for the popped bar, while the new stack top provides the left boundary. The span width is calculated as `i - stack.Peek() - 1`. By appending a virtual zero-height sentinel at index N, I ensure all remaining bars in the stack are fully evaluated without requiring post-loop cleanup."*

### 1.7 ⚙️ Core Operations Deep-Dive: Span Width Arithmetic & 2D Dynamic Histogram Reduction

#### Dimension 1: Operation Contract & Big-O Bounds
- **Operation Signatures:**
  1. `int LargestRectangleArea(int[] heights)`
  2. `int MaximalRectangle(char[][] matrix)`
- **Preconditions:**
  - `heights` contains non-negative integers.
  - `matrix` is an $M \times N$ 2D grid containing only characters `'0'` and `'1'`.
- **Postconditions:**
  - `LargestRectangleArea` returns the maximum rectangular area in a 1D histogram.
  - `MaximalRectangle` returns the maximum area of a rectangle consisting exclusively of `'1'`s in a 2D binary matrix.
- **Complexity Bounds:**
  - **1D Histogram Area:**
    - Time Complexity: $\Theta(N)$ amortized — each index is pushed once and popped once.
    - Auxiliary Space: $\Theta(N)$ for explicit index stack with sentinel.
  - **2D Maximal Rectangle:**
    - Time Complexity: $\Theta(M \cdot N)$ — $M$ rows, each executing an $O(N)$ histogram scan.
    - Auxiliary Space: $\Theta(N)$ — 1D height accumulator array and integer index stack.

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree
1. **2D Dynamic Histogram Reduction Flow:**
   - If `matrix.Length == 0 || matrix[0].Length == 0`, return `0`.
   - Allocate `int[] heights = new int[cols]`. Initialize `int maxArea = 0`.
   - For each row $r = 0$ to $rows - 1$:
     - *Column Height Update:*
       - For $c = 0$ to $cols - 1$:
         - If `matrix[r][c] == '1'`, `heights[c] += 1`.
         - Else (`matrix[r][c] == '0'`), `heights[c] = 0` (broken vertical continuity).
     - *Row Histogram Evaluation:*
       - `maxArea = Math.Max(maxArea, LargestRectangleArea(heights))`.
   - Return `maxArea`.
2. **1D Monotonic Increasing Stack Subroutine:**
   - Append virtual 0 sentinel at index $cols$.
   - While `top >= 0 && currentH < heights[stack[top]]`:
     - `int mid = stack[top--]`.
     - `int width = (top < 0) ? i : (i - stack[top] - 1)`.
     - Update max area with `heights[mid] * width`.
   - `stack[++top] = i`.

```
                    [Iterate Row r from 0 to M - 1]
                                  │
                 Update heights[c]:
                 matrix[r][c] == '1' ? heights[c] + 1 : 0
                                  │
                 Execute 1D LargestRectangleArea(heights)
                 via Monotonic Increasing Stack
                                  │
                 maxArea = max(maxArea, rowMaxArea)
```

#### Dimension 3: Visual ASCII State Transitions
```
MATRIX:
[ '1', '0', '1', '0', '0' ] -> Row 0 Heights: [ 1, 0, 1, 0, 0 ] -> Max = 1
[ '1', '0', '1', '1', '1' ] -> Row 1 Heights: [ 2, 0, 2, 1, 1 ] -> Max = 3
[ '1', '1', '1', '1', '1' ] -> Row 2 Heights: [ 3, 1, 3, 2, 2 ] -> Max = 6!
[ '1', '0', '0', '1', '0' ] -> Row 3 Heights: [ 4, 0, 0, 3, 0 ] -> Max = 4

ROW 2 HISTOGRAM [ 3, 1, 3, 2, 2 ]:
Columns 2, 3, 4 have heights [ 3, 2, 2 ].
Bottleneck height = 2 across 3 columns -> Area = 2 * 3 = 6!
```

#### Dimension 4: Invariant Preservation Proof
- **Span Width Formula Correctness ($i - \text{top} - 1$):**
  - When bar $mid$ is popped by bar $i$, $heights[i] < heights[mid]$. Thus, $i$ is the strict right boundary (first smaller bar to the right).
  - The bar remaining below $mid$ in the stack, denoted $L = stack[top]$, was pushed before $mid$ and satisfies $heights[L] < heights[mid]$. Thus, $L$ is the strict left boundary (first smaller bar to the left).
  - Any bars between $L$ and $mid$ were strictly taller than $heights[mid]$ and were popped when $mid$ was inserted.
  - Therefore, the contiguous interval where height is at least $heights[mid]$ is $(L, i) = [L + 1, i - 1]$.
  - Cardinality of this interval is $(i - 1) - (L + 1) + 1 = i - L - 1$, proving formula soundness.
- **Ground-Break Reset Invariant:**
  - A 2D rectangle of `'1'`s ending at row $r$ requires an unbroken contiguous vertical strip of `'1'`s from $r - h + 1$ to $r$.
  - If `matrix[r][c] == '0'`, no valid rectangle ending at row $r$ can include cell $(r, c)$.
  - Resetting `heights[c] = 0` guarantees that future rectangles cannot span across the zero cell, preserving geometric validity.

#### Dimension 5: Edge Case Matrix
| Edge Case Scenario | Input State | Algorithmic Behavior | Invariant Preservation |
| :--- | :--- | :--- | :--- |
| **Empty Matrix** | `matrix.Length == 0` | Boundary check fires; returns 0. | Prevents index out of range. |
| **All Zeroes** | $M \times N$ matrix of `'0'`s | `heights` remain 0 across all rows; returns 0. | Zero area accurately computed. |
| **All Ones** | $M \times N$ matrix of `'1'`s | `heights` increment by 1 on every row; on row $M-1$, area $= M \times N$. | Accurately finds full grid rectangle. |
| **Single Row Matrix** | $1 \times N$ grid | Runs 1 iteration of 1D histogram. | Equivalent to 1D problem. |
| **Single Column Matrix** | $M \times 1$ grid | Column height tracks consecutive ones; returns longest streak. | Degenerates to longest consecutive ones. |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

### 2.1 [LeetCode 84] Largest Rectangle in Histogram

Given an array of integers `heights` representing the histogram's bar height where the width of each bar is 1, return the area of the largest rectangle in the histogram.

#### Visual Execution Trace on `[2, 1, 5, 6, 2, 3]`:

```
Array with sentinel: [2, 1, 5, 6, 2, 3, 0 (sentinel at idx 6)]

i = 0 (h = 2): Stack empty -> Push 0. Stack: [0]
i = 1 (h = 1): 1 < 2!
  Pop 0 (h = 2). Stack empty -> width = 1. Area = 2 * 1 = 2.
  Push 1. Stack: [1]
i = 2 (h = 5): 5 > 1 -> Push 2. Stack: [1, 2]
i = 3 (h = 6): 6 > 5 -> Push 3. Stack: [1, 2, 3]
i = 4 (h = 2): 2 < 6!
  Pop 3 (h = 6). Left = 2. width = 4 - 2 - 1 = 1. Area = 6 * 1 = 6.
  2 < 5!
  Pop 2 (h = 5). Left = 1. width = 4 - 1 - 1 = 2. Area = 5 * 2 = 10! (MAX!)
  2 > 1 -> Push 4. Stack: [1, 4]
i = 5 (h = 3): 3 > 2 -> Push 5. Stack: [1, 4, 5]
i = 6 (h = 0, Sentinel):
  Pop 5 (h = 3). Left = 4. width = 6 - 4 - 1 = 1. Area = 3 * 1 = 3.
  Pop 4 (h = 2). Left = 1. width = 6 - 1 - 1 = 4. Area = 2 * 4 = 8.
  Pop 1 (h = 1). Stack empty -> width = 6. Area = 1 * 6 = 6.

Max Area Found = 10 (bars [5, 6] bounded by height 5 with width 2).
```

#### Production C# Implementation:

```csharp
public class SolutionLargestRectangle {
    /// <summary>
    /// Computes the largest rectangle area in a histogram in O(N) time and O(N) space
    /// using a monotonic increasing stack with a virtual zero sentinel.
    /// </summary>
    public int LargestRectangleArea(int[] heights) {
        if (heights == null || heights.Length == 0) return 0;

        int n = heights.Length;
        var stack = new Stack<int>(); // Monotonic increasing stack of INDICES
        int maxArea = 0;

        // Iterate up to n inclusive (index n acts as virtual height = 0 sentinel)
        for (int i = 0; i <= n; i++) {
            int currentHeight = (i == n) ? 0 : heights[i];

            // When current bar is shorter than the stack top, pop and calculate area
            while (stack.Count > 0 && currentHeight < heights[stack.Peek()]) {
                int mid = stack.Pop();
                int h = heights[mid];

                // Right boundary is i; Left boundary is stack.Peek() (or -1 if empty)
                int width = (stack.Count == 0) ? i : i - stack.Peek() - 1;

                int area = h * width;
                if (area > maxArea) {
                    maxArea = area;
                }
            }

            stack.Push(i);
        }

        return maxArea;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(N)$ — Every bar index is pushed exactly once and popped exactly once.
- **Space Complexity:** $O(N)$ — The stack holds at most $N + 1$ indices.

---

### 2.2 [LeetCode 85] Maximal Rectangle (2D Reduction)

Given a `rows x cols` binary `matrix` filled with `0`'s and `1`'s, find the largest rectangle containing only `1`'s and return its area.

#### Production C# Implementation:

```csharp
public class SolutionMaximalRectangle {
    /// <summary>
    /// Finds maximal rectangle in 2D binary matrix in O(R * C) time and O(C) space
    /// by reducing each row to a 1D histogram.
    /// </summary>
    public int MaximalRectangle(char[][] matrix) {
        if (matrix == null || matrix.Length == 0 || matrix[0].Length == 0) {
            return 0;
        }

        int rows = matrix.Length;
        int cols = matrix[0].Length;
        int[] heights = new int[cols];
        int maxArea = 0;

        for (int r = 0; r < rows; r++) {
            // Update running histogram heights for current row
            for (int c = 0; c < cols; c++) {
                if (matrix[r][c] == '1') {
                    heights[c] += 1;
                } else {
                    heights[c] = 0; // Continuity broken
                }
            }

            // Calculate largest rectangle for current histogram baseline
            int rowMaxArea = CalculateHistogramMaxArea(heights);
            if (rowMaxArea > maxArea) {
                maxArea = rowMaxArea;
            }
        }

        return maxArea;
    }

    private int CalculateHistogramMaxArea(int[] heights) {
        int n = heights.Length;
        var stack = new Stack<int>();
        int maxArea = 0;

        for (int i = 0; i <= n; i++) {
            int currentHeight = (i == n) ? 0 : heights[i];

            while (stack.Count > 0 && currentHeight < heights[stack.Peek()]) {
                int mid = stack.Pop();
                int h = heights[mid];
                int width = (stack.Count == 0) ? i : i - stack.Peek() - 1;
                maxArea = Math.Max(maxArea, h * width);
            }

            stack.Push(i);
        }

        return maxArea;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(R \times C)$ — We process $R$ rows; each row solves a histogram of size $C$ in $O(C)$ time.
- **Space Complexity:** $O(C)$ — Auxiliary `heights` array and stack of size $C + 1$.

---

### 2.3 Contrast: LeetCode 84 (Histogram) vs. LeetCode 42 (Trapping Rain Water)

Candidates often confuse these two classic problems because both involve bars:

| Dimension | [LeetCode 84] Largest Rectangle in Histogram | [LeetCode 42] Trapping Rain Water |
| :--- | :--- | :--- |
| **Bounding Principle** | Bounded by the **shortest** bar inside the span. | Bounded by the **two flanking peaks** on the left and right. |
| **Formula** | $\text{Area} = \min(heights) \times \text{width}$ | $\text{Water} = \min(\text{LeftMax}, \text{RightMax}) - \text{floor}$ |
| **Stack Invariant** | **Monotonic Increasing Stack** (pops on smaller element). | **Monotonic Decreasing Stack** (pops on larger element). |
| **Alternative Method**| Monotonic Stack is optimal ($O(N)$). | Two Pointers opposite-ends squeeze ($O(N)$ time, $O(1)$ space). |

---

## 3. 🏋️ PRACTICE: Your Daily Challenges

Master boundary-based area optimizations on LeetCode:

### Problem 1 (The Cornerstone): LeetCode 84 — Largest Rectangle in Histogram (Hard)
- **Goal:** Implement the monotonic increasing stack with the virtual 0-height sentinel.
- **Target Complexity:** $O(N)$ time, $O(N)$ space.

### Problem 2 (2D Projection): LeetCode 85 — Maximal Rectangle (Hard)
- **Goal:** Project a 2D binary grid into running 1D histograms and find the maximum area.
- **Target Complexity:** $O(R \times C)$ time, $O(C)$ space.

### Problem 3 (Subarray Score Optimization): LeetCode 1793 — Maximum Score of a Good Subarray (Hard)
- **Goal:** Find the maximum score of a subarray that contains index $k$, where score is $\min(nums[i \dots j]) \times (j - i + 1)$.
- **Target Complexity:** $O(N)$ time, $O(N)$ space (via Monotonic Stack) or $O(N)$ time, $O(1)$ space (via Two Pointers from $k$).

### Bonus Challenge: LeetCode 221 — Maximal Square (Medium)
- **Goal:** Find the largest square containing only 1s in a binary matrix.
- **Comparison:** Solve via 2D DP (`dp[i,j] = min(top, left, diag) + 1`) and contrast with histogram approach.

---

## 4. 🔗 CONNECT: The Pattern Decision Bridge

```
┌────────────────────────────────────────────────────────────────────────┐
│                   Geometric Area & Boundary Decision Tree              │
└────────────────────────────────────────────────────────────────────────┘
                   │
                   ├─► Largest rectangle bounded by internal minimum bar?
                   │   └─► Monotonic Increasing Stack (Width = i - Peek - 1) [LC 84]
                   │
                   ├─► Largest rectangle of 1s in 2D binary grid?
                   │   └─► Reduce each row to 1D Histogram + LC 84 [LC 85]
                   │
                   ├─► Trapped volume between external boundary peaks?
                   │   └─► Two Pointers / Monotonic Decreasing Stack [LC 42]
                   │
                   └─► Summing minimums across ALL possible subarrays?
                       └─► Range Contribution Model (Day 53) [LC 907, LC 2104]
```

### Preview for Day 53: Monotonic Stack Range Contribution & Subarray Aggregations
Tomorrow in **Day 53**, we extend monotonic boundary identification from geometric areas to **statistical subarray aggregations**:
- **The Contribution Model:** Instead of enumerating $O(N^2)$ subarrays, compute how many subarrays an element $A[i]$ serves as the absolute minimum.
- **The Formula:** $\mathbf{\text{Count} = (i - PLE) \times (NLE - i)}$.
- **The Duplicate Counting Trap:** How to use strict inequality on the left ($<$) and non-strict on the right ($\le$) to avoid double-counting identical numbers.
- **[LeetCode 907] Sum of Subarray Minimums (Medium) & [LeetCode 2104] Sum of Subarray Ranges (Medium).**

---

## 5. 🎯 Day 52 Checkpoint Questions

Verify your mastery of boundary and area formulations:

1. **Width Derivation:** In LeetCode 84, when `mid = stack.Pop()` is executed, explain why the left boundary of `mid` is `stack.Peek()` and NOT `mid - 1`. What happened to the elements between `stack.Peek()` and `mid`?
2. **Sentinel Mechanics:** Why does running the loop to $i = n$ with a virtual height of 0 guarantee that the stack is completely empty at termination?
3. **Empty Stack Width Invariant:** If `stack.Count == 0` after popping `mid`, why is the width simply equal to `i`?
4. **2D Continuity Reset:** In LeetCode 85, why is `heights[c] = 0` mandatory when `matrix[r][c] == '0'`, rather than simply keeping `heights[c]` unchanged?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 052 (Week 08)` |
| **Title** | Week 8 — Day 52: Monotonic Stack Boundary Formulations & Area Problems |
| **Phase / Week** | Phase 02 Linked Lists Stacks Queues — Week 08 Stack Call Semantics Monotonic Stacks |
| **Direct Prerequisite** | [day-051-monotonic-stack-fundamentals-next-greater-smaller](day-051-monotonic-stack-fundamentals-next-greater-smaller.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for the core algorithm/container structures implemented above.
- **Prerequisite Math & Syntax Refresher:** LIFO/FIFO order axioms, modular ring-buffer wraparound (`(head + 1) & (cap - 1)` for power-of-2 capacity), and amortized potential proofs for monotonic stacks/deques (each element pushed/popped at most once).
- **In Scope:** Array vs linked stacks/queues, circular ring buffers, monotonic stacks/deques, expression parsing, and BFS frontier queues.
- **Out of Scope:** Concurrent lock-free work-stealing deques (`ConcurrentQueue<T>` internals covered in Phase 14) and OS thread-stack unwinding.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** LIFO stack or FIFO queue / double-ended deque; **Interface:** `Push`/`Pop`/`Peek` or `Enqueue`/`Dequeue`; **Representation:** circular array (`_head`, `_tail`, `_size`) or linked nodes; **Implementation:** amortized $O(1)$ growth + reference clearing on pop/dequeue.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-empty container on `Pop`/`Dequeue`/`Peek` (otherwise throws `InvalidOperationException`). Postconditions: popped slot cleared to `default(T)` to prevent GC loitering; monotonic invariant strictly/weakly maintained.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; amortized $O(1)$ per push/pop via aggregate/potential method ($\Phi$ = number of elements currently on the monotonic stack/deque, bounded by $N$ total pops across $N$ pushes).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 6-element sequence `[2, 1, 5, 6, 2, 3]` traced through monotonic stack/deque push/pop events. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty container `Pop`/`Peek`, single element, full ring-buffer wraparound (`_tail < _head`) during resize, and strictly sorted vs reverse-sorted input. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Ascending sequence followed by a global minimum (forcing $N-1$ pops in a single step — illustrating worst-case $O(N)$ single step vs $O(1)$ amortized) and deep recursion overflowing the 1MB thread stack. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Ring-buffer index invariant (`_tail == (_head + _size) % _capacity`) and monotonic invariant (stored indices maintain strictly increasing/decreasing values).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Collections.Generic.Stack<T>`, `System.Collections.Generic.Queue<T>`, `System.Collections.Concurrent.ConcurrentQueue<T>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Collections/src/System/Collections/Generic/Stack.cs`
  - `src/libraries/System.Collections/src/System/Collections/Generic/Queue.cs` (`MoveNext`, `SetCapacity` circular copy)
- **Runtime Guarantees, Optimizations & Limitations:** .NET `Stack<T>` and `Queue<T>` are both array-backed (circular buffer for `Queue<T>`), grow by $2\times$, clear reference slots on removal, and expose `TryPop`/`TryDequeue`. .NET BCL does **not** ship a built-in `Deque<T>` (unlike C++ `std::deque` or Python `collections.deque`).

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Steady-state producer/consumer (constant size), bursty growth, and strictly monotonic inputs. |
| **Scaling Sizes (`n`)** | $n \in \{10^4, 10^6\}$ operations comparing array-backed circular buffer vs `LinkedList<T>`. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Enforce power-of-2 ring-buffer capacity to replace modulo `%` with bitmask `& (cap - 1)` and pre-allocate known upper-bound capacity.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
