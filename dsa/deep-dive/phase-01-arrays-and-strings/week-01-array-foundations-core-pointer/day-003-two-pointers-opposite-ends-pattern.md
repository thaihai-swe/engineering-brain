---
title: "Week 1 — Day 3: Two Pointers — Opposite Ends Pattern"
---

Welcome to Day 3! Today we master the **Opposite-Ends Two-Pointer Pattern** (sometimes called the Converging Pointers technique). This is one of the highest-frequency algorithmic patterns in technical interviews because it transforms naive $O(N^2)$ exhaustive pair searches into blazing fast $O(N)$ single-pass solutions with $O(1)$ auxiliary space.

---

## 1. 🧠 TEACH: The Mechanics of Opposite Pointers

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* The **Opposite-Ends Two-Pointer Pattern** coordinates two pointer indices converging from the extreme boundaries ($0$ and $N-1$) toward each other.
  - *Core Invariants:* Monotonic Convergence Invariant: Active search range is strictly $[left, right]$; incrementing $left$ strictly increases/relaxes the left parameter, decrementing $right$ strictly decreases/relaxes the right parameter; $left < right$ ensures termination.
  - *Misconception Check:* Two pointers from opposite ends do *not* work on unsorted arrays for pair-sum problems; sorting is a mandatory prerequisite because monotonicity of the sum is required to discard search space safely.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the combinatorial $O(N^2)$ exhaustive pair comparison bottleneck.
  - *Complexity Advantage:* Reduces pair search from $O(N^2)$ to $O(N)$ time by discarding an entire row or column of the 2D search matrix in each step.
- **3. WHEN:**
  - *When to Choose / Signal Words:* Sorted array, "find two numbers that sum to target", "container with most water", "reverse elements symmetrically".
  - *When to Avoid / Failure Modes:* Unsorted input where sorting is prohibited or exceeds $O(N)$ budget; problem requires finding all non-monotonic subarrays.
- **4. WHERE:**
  - *Physical CLR Memory:* Pointers reside in CPU registers; sequential access moves symmetrically inward across memory addresses, maintaining moderate cache line efficiency.
  - *Production Systems:* Dual-pivot quicksort partitioning, network packet boundary framing, image horizontal scanline mirroring.
- **5. WHO:**
  - *Spoken Script:* "On a sorted array, I initialize pointers at both extremities. In Two-Sum, if the current sum is less than the target, only incrementing the left pointer can increase it; if greater, only decrementing the right pointer can decrease it. This monotonic property eliminates an entire search branch at each step in $O(1)$ time."
  - *Interviewer Evaluation Lens:* Checks understanding of monotonic search space elimination, boundary conditions (`left < right`), and duplicate handling.
- **6. HOW:**
  - *Cost Model:* Time: $O(N)$ after sorting ($O(N \log N)$ total if unsorted); Space: $O(1)$ auxiliary memory.
  - *State Transition Trace:* `nums=[2, 7, 11, 15], target=9 -> L=0 (2), R=3 (15), sum=17 > 9 => R-- -> L=0 (2), R=2 (11), sum=13 > 9 => R-- -> L=0 (2), R=1 (7), sum=9 == target => return [0, 1]`.


### 1.1 Physical Mental Model: The Hydraulic Caliper & The Leaking Water Tank

The Opposite-Ends Two-Pointer technique collapses quadratic search spaces into linear scans through two concrete physical mechanisms:

```
       ======================================================================
         PHYSICAL ANALOGY A: THE HYDRAULIC CALIPER (TWO SUM II LC 167)
       ======================================================================

       A sorted array clamped by two caliper jaws:
       
       [Jaw L: 2] ---------->                       <---------- [Jaw R: 15]
       Index: 0       1       2       3       4       5       Index: 6
       Value: 2       7      11      15      19      24              30
       
       Measured Sum: 2 + 30 = 32. Target = 17.
       - Sum is TOO LARGE!
       - Can moving Jaw L right fix it? NO! Moving L right only INCREASES the sum!
       - The ONLY physical option to decrease the sum is to squeeze Jaw R inward!
       - In 1 step, we eliminate all pairs with 30: (0,6), (1,6), (2,6)... discarded!
```

```
       ======================================================================
         PHYSICAL ANALOGY B: THE LEAKING WOODEN WATER TANK (LC 11)
       ======================================================================

       Plank L (Height = 8)                              Plank R (Height = 3)
       +---+                                             +---+
       |   | ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ |   | <--- Shorter Plank!
       |   |                                             |   |      Water spills over!
       +---+                                             +---+
       Left                                              Right
       |<----------------- Width (R - L) --------------->|
       
       Area = Width * min(Height_L, Height_R) = Width * 3.
       - Moving inward ALWAYS decreases Width!
       - If you keep Plank R (Height 3) and move Plank L, width shrinks AND height
         is STILL capped at 3! Area is GUARANTEED to decrease.
       - The ONLY mathematical hope of finding a larger container is to abandon
         the bottleneck (the shorter plank!) and advance R inward: `right--`.
```

---

### 1.2 The Prerequisite: Monotonicity
The opposite-ends pattern places one pointer at the start (`left = 0`) and one pointer at the end (`right = n - 1`), marching them toward each other until they meet (`while (left < right)`).

For this technique to work, the problem domain must possess **monotonicity**:
> Moving a pointer in one direction must have a **predictable, single-directional effect** on the evaluation metric.

For example, in a sorted array:
- Moving `left++` moves to an element $\ge \text{nums}[left]$, which can **only increase (or keep equal)** the sum.
- Moving `right--` moves to an element $\le \text{nums}[right]$, which can **only decrease (or keep equal)** the sum.

```
       left ───>                               <─── right
Index:   0       1       2       3       4       5       6
Array: [ 2 ,     7 ,    11 ,    15 ,    19 ,    24 ,    30 ]  (Sorted)
       ▲                                                 ▲
   Smallest                                           Largest
```

---

### 1.2 Eliminating the 2D Search Space
When looking for a pair $(i, j)$ in an array of size $N$, there are $\approx \frac{N^2}{2}$ possible pairs. We can visualize this pair space as an upper-triangular matrix:

```
        j=0   j=1   j=2   j=3   j=4 (right)
i=0 (L)  --    (0,1) (0,2) (0,3) (0,4)  <-- We start here! sum = nums[0] + nums[4]
i=1            --    (1,2) (1,3) (1,4)
i=2                  --    (2,3) (2,4)
i=3                        --    (3,4)
```

Suppose `nums[left] + nums[right] > target`:
- Because the array is sorted, every other element before `right` paired with `nums[left]` would be smaller, BUT we know `nums[right]` is already too big when paired with `nums[left]`.
- More importantly: `nums[right]` paired with *any* index larger than `left` (e.g. `left + 1`, `left + 2`) would produce an even **larger** sum, which would also exceed `target`!
- Therefore, `nums[right]` can **never** be part of any valid solution with any index $\ge left$.
- We can safely **discard an entire column** of candidate pairs by doing `right--`!

Each step eliminates an entire row or an entire column of search space in $O(1)$ time, reducing the total search from $O(N^2)$ to at most $N$ steps: **$O(N)$**.

---

### 1.3 ⚙️ Core Operations Deep-Dive: Opposite-Ends Monotonic Search Space Pruning & Triplet Deduplication

#### Dimension 1: Operation Contract & Big-O Bounds

##### Coordinate Operations (`TwoSumSorted`, `ThreeSum`, `MaxArea`)
- **Signatures:**
  - `public int[] TwoSum(int[] numbers, int target)`: Discovers unique 1-based index pair $(i, j)$ where $i < j$ and $nums[i] + nums[j] == target$.
  - `public IList<IList<int>> ThreeSum(int[] nums)`: Discovers all unique triplets $[nums[i], nums[j], nums[k]]$ summing to zero without duplicate sets.
  - `public int MaxArea(int[] height)`: Maximizes $(R - L) \times \min(h[L], h[R])$ via greedy inward pointer contraction.
- **Preconditions:**
  - `numbers` sorted in non-decreasing order for `TwoSum`.
  - Triplet search requires pre-sorting in $O(N \log N)$ time.
  - Array length $N \ge 2$ for pairs, $N \ge 3$ for triplets.
- **Postconditions:**
  - Deterministic return of valid indices or coordinates; zero duplicate triplets in results.
  - Read-only traversal with strictly $O(1)$ auxiliary space (excluding result list).
- **Complexity Bounds:**

| Operation | Time Complexity | Auxiliary Space | Search Space Reduction | Space Policy |
| :--- | :--- | :--- | :--- | :--- |
| **`TwoSumSorted`** | $O(N)$ | $O(1)$ | 1 row/column per step | Strictly read-only |
| **`ThreeSum`** | $O(N^2)$ ($N$ two-sum scans) | $O(1)$ (ignoring output) | $O(N^3) \to O(N^2)$ | In-place pre-sort |
| **`MaxArea`** | $O(N)$ | $O(1)$ | Prunes all $(R-L-k)$ rectangles | Strictly read-only |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
               Opposite-Ends Search Space Pruning (`TwoSumSorted`)
                                       │
                             [left = 0; right = n - 1]
                                       │
                      ┌────────────────┴────────────────┐
                      ▼                                 │
                 [left < right?]                        │
                      │                                 │
           ┌──────────┴──────────┐                      │
          YES                    NO                     │
           │                     │                      │
   [sum = nums[left]             └──────────────► [Return empty: Not Found]
        + nums[right]]
           │
     ┌─────┼─────────────────────┐
     ▼     ▼                     ▼
 < target  == target          > target
     │     │                     │
 [left++]  [Return [left+1,     [right--]
            right+1]]
     │                           │
     └─────────────┬─────────────┘
                   │
                   └──► Loop back to [left < right?]
```

---

#### Dimension 3: Visual ASCII State Transitions

##### 1. 2D Upper-Triangular Elimination Matrix
```
Array: [ 2, 7, 11, 15 ], Target = 9
Search Matrix of Pair Sums:
        j=0(2)   j=1(7)   j=2(11)   j=3(15)
i=0(2)    --       9        13        17   <-- Start: nums[0]+nums[3] = 17 > 9
i=1(7)             --       18        22   <-- Discard Column j=3! (All pairs > 9)
i=2(11)                     --        26
i=3(15)                               --

Step 1: left=0, right=3 -> sum = 2 + 15 = 17 > 9.
  Since nums[k] >= nums[0] for all k >= 0, pairing with 15 produces sum >= 17.
  Entire Column j=3 is impossible! Prune column: right = 2.

Step 2: left=0, right=2 -> sum = 2 + 11 = 13 > 9.
  Pairing any future left with 11 produces sum >= 13.
  Entire Column j=2 is impossible! Prune column: right = 1.

Step 3: left=0, right=1 -> sum = 2 + 7 = 9 == target.
  Match discovered in 3 steps instead of 6 matrix cells!
```

##### 2. Triplet Deduplication Invariant (`ThreeSum`)
```
Sorted Array: [ -2, -2, 0, 0, 2, 2 ]

Outer Loop i = 0 (val = -2):
  Inner two-pointer on [-2, 0, 0, 2, 2]:
    left = 1 (-2), right = 5 (2) -> sum = -2 + (-2) + 2 = -2 < 0 -> left++
    left = 2 (0), right = 5 (2)  -> sum = -2 + 0 + 2 = 0 -> MATCH: [-2, 0, 2]!
    Deduplication skip:
      while (left < right && nums[left] == nums[left+1]) left++;   // skips index 3
      while (left < right && nums[right] == nums[right-1]) right--; // skips index 4
      left++; right--;

Outer Loop i = 1 (val = -2):
  nums[i] == nums[i-1] (-2 == -2) -> DUPLICATE PIVOT!
  Skip immediately: continue. Prevents identical triplet output!
```

---

#### Dimension 4: Invariant Preservation Proof

##### Theorem 1: Column/Row Discard Correctness Lemma
Let array $A$ be sorted non-decreasingly: $A[0] \le A[1] \le \dots \le A[N-1]$.
Consider pair candidates $(l, r)$ with $l < r$.
1. **Case A: $A[l] + A[r] > \text{target}$:**
   For any index $k$ such that $l \le k < r$:
   $$A[k] + A[r] \ge A[l] + A[r] > \text{target}$$
   Therefore, no index $k \ge l$ can pair with $r$ to achieve `target`. The element $A[r]$ cannot belong to any valid remaining pair in the search space. Decrementing `right` ($r \gets r - 1$) discards only invalid candidate pairs, eliminating zero true solutions.
2. **Case B: $A[l] + A[r] < \text{target}$:**
   For any index $m$ such that $l < m \le r$:
   $$A[l] + A[m] \le A[l] + A[r] < \text{target}$$
   Therefore, $A[l]$ cannot pair with any index $m \le r$ to achieve `target`. Incrementing `left` ($l \gets l + 1$) discards only invalid pairs.
By induction, the valid search space is monotonically contracted by 1 row or 1 column at every step, guaranteeing discovery of the solution in $\le N$ comparisons.

##### Theorem 2: Triplet Deduplication Sufficiency
A triplet is defined by indices $(i, j, k)$ with $i < j < k$.
- Fixing $i$ and advancing until $A[i] \ne A[i-1]$ ensures that the first element of any generated triplet is unique across outer iterations.
- For a fixed $i$, whenever a matching pair $(j, k)$ is found, advancing $j$ past all identical values $A[j] == A[j+1]$ and decrementing $k$ past all $A[k] == A[k-1]$ prevents producing identical pairs $(A[j], A[k])$.
- Because $A$ is sorted, identical values form contiguous blocks. Skipping contiguous duplicate runs is necessary and sufficient to guarantee that the multi-set of generated triplets contains zero duplicates.

---

#### Dimension 5: Edge Case Matrix

| Edge Case | State / Input | Algorithmic Mechanism | Invariant Preservation |
| :--- | :--- | :--- | :--- |
| **Integer Overflow on Sum** | $A[l] = 2 \times 10^9, A[r] = 2 \times 10^9$ | Cast to 64-bit: `long sum = (long)nums[l] + nums[r]` | Prevents 32-bit signed overflow wrapping to negative |
| **No Valid Pair Exists** | Sum never equals `target` | Loop exits when `left >= right`; returns `new int[0]` | Clean termination without array index exceptions |
| **Duplicate Values in Sorted Pair** | `[2, 3, 3, 4]`, target = 6 | Finds $3 + 3 = 6$ at indices 1 and 2 | Strict inequality $l < r$ prevents pairing element with itself |
| **All Zeroes in 3Sum** | `[0, 0, 0, 0]` | Generates `[0, 0, 0]` once; duplicate skips exhaust pointers | Produces exactly 1 triplet |
| **Minimum Length ($N=2$)** | Length 2 array | Exactly 1 comparison before termination | Evaluates in $O(1)$ time |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

---

### Problem 1: LeetCode 167 — Two Sum II - Input Array Is Sorted (Medium)

> Given a **1-indexed** array of integers `numbers` that is already **sorted in non-decreasing order**, find two numbers such that they add up to a specific `target` number.
> Return the indices of the two numbers, added by one, as an integer array `[index1, index2]` of length 2.
>
> **Constraint:** $O(1)$ extra space.

#### Brute Force ($O(N^2)$)
Test every pair $(i, j)$ with two nested loops.
For $N = 3 \times 10^4$, $N^2 \approx 9 \times 10^8$ operations $\to$ **Time Limit Exceeded**.

#### Hash Map Approach ($O(N)$ time, $O(N)$ space)
Store elements in a `Dictionary<int, int>`.
While this achieves $O(N)$ time, it allocates $O(N)$ memory and ignores the valuable given constraint: **the array is already sorted**.

#### Optimal: Opposite-Ends Two Pointers ($O(N)$ time, $O(1)$ space)

```
Invariant:
- If sum < target: nums[left] cannot pair with ANY remaining element to reach target -> left++
- If sum > target: nums[right] cannot pair with ANY remaining element to reach target -> right--
- If sum == target: Solution found!
```

#### Step-by-Step Visual Trace
Let `numbers = [2, 7, 11, 15]`, `target = 9`.

```
Initial: left = 0 (val 2), right = 3 (val 15)
Sum = 2 + 15 = 17
17 > target (9) -> sum is too large! Discard right -> right--

Step 1: left = 0 (val 2), right = 2 (val 11)
Sum = 2 + 11 = 13
13 > target (9) -> sum is too large! Discard right -> right--

Step 2: left = 0 (val 2), right = 1 (val 7)
Sum = 2 + 7 = 9
9 == target (9) -> MATCH!
Return [left + 1, right + 1] = [1, 2] (1-based index).
```

#### C# Implementation
```csharp
public class Solution {
    public int[] TwoSum(int[] numbers, int target) {
        int left = 0;
        int right = numbers.Length - 1;

        while (left < right) {
            int sum = numbers[left] + numbers[right];

            if (sum == target) {
                return new int[] { left + 1, right + 1 }; // 1-based indexing
            } else if (sum < target) {
                left++;  // Need a larger sum
            } else {
                right--; // Need a smaller sum
            }
        }

        return new int[0]; // No solution found
    }
}
```

---

### Problem 2: LeetCode 11 — Container With Most Water (Medium)

> You are given an integer array `height` of length $n$. There are $n$ vertical lines drawn such that the two endpoints of the $i$-th line are $(i, 0)$ and $(i, \text{height}[i])$.
> Find two lines that together with the x-axis form a container, such that the container contains the most water. Return the maximum amount of water a container can store.

#### The Formula for Area
The water contained between lines at indices $L$ and $R$ ($L < R$) is:
$$\text{Area} = (R - L) \times \min(\text{height}[L], \text{height}[R])$$

Notice:
1. **Width:** $(R - L)$ — decreases as the pointers move inward.
2. **Effective Height:** $\min(\text{height}[L], \text{height}[R])$ — limited strictly by the **shorter** line.

#### The Greedy Choice Invariant:
Start with maximum possible width: `left = 0, right = n - 1`.
Now, which pointer do we move?
- Suppose $\text{height}[left] < \text{height}[right]$ (the left line is strictly shorter).
- If we move `right` inward (e.g. `right - 1`, `right - 2`):
  - The width **strictly decreases** from $(R - L)$ to $(R - 1 - L)$.
  - The height can **at best** be $\text{height}[left]$ (since it's capped by the shorter side).
  - Therefore, any container formed by keeping `left` and moving `right` will have **strictly smaller area**!
- Conclusion: `left` can **never** be part of a larger container than the current one.
- **We must move the shorter pointer inward!**

```
h[L] = 1, h[R] = 7, Width = 8  --> Area = 8 * min(1, 7) = 8

If we move the taller pointer (R):
Width becomes 7, height is STILL capped at 1! Area <= 7 (strictly worse).
Moving R is a wasted dead end.
ONLY moving L has any mathematical chance of finding a taller wall to offset width loss.
```

#### Step-by-Step Visual Trace
Let `height = [1, 8, 6, 2, 5, 4, 8, 3, 7]`:

```
left = 0 (h=1), right = 8 (h=7), width = 8 -> Area = 8 * min(1, 7) = 8. Max = 8.
h[left] < h[right] -> left++

left = 1 (h=8), right = 8 (h=7), width = 7 -> Area = 7 * min(8, 7) = 49. Max = 49.
h[right] < h[left] -> right--

left = 1 (h=8), right = 7 (h=3), width = 6 -> Area = 6 * min(8, 3) = 18. Max = 49.
h[right] < h[left] -> right--

left = 1 (h=8), right = 6 (h=8), width = 5 -> Area = 5 * min(8, 8) = 40. Max = 49.
h[left] == h[right] -> move either (e.g. right--)

left = 1 (h=8), right = 5 (h=4), width = 4 -> Area = 4 * min(8, 4) = 16. Max = 49.
right--

left = 1 (h=8), right = 4 (h=5), width = 3 -> Area = 3 * min(8, 5) = 15. Max = 49.
right--

left = 1 (h=8), right = 3 (h=2), width = 2 -> Area = 2 * min(8, 2) = 4. Max = 49.
right--

left = 1 (h=8), right = 2 (h=6), width = 1 -> Area = 1 * min(8, 6) = 6. Max = 49.
right--

left == right (left = 1, right = 1) -> Loop ends.
Maximum Area = 49.
```

#### C# Implementation
```csharp
public class Solution {
    public int MaxArea(int[] height) {
        int left = 0;
        int right = height.Length - 1;
        int maxArea = 0;

        while (left < right) {
            int width = right - left;
            int currentHeight = Math.Min(height[left], height[right]);
            int currentArea = width * currentHeight;

            if (currentArea > maxArea) {
                maxArea = currentArea;
            }

            // Greedily discard the shorter line
            if (height[left] < height[right]) {
                left++;
            } else {
                right--;
            }
        }

        return maxArea;
    }
}
```

---

### Problem 3: LeetCode 977 — Squares of a Sorted Array (Easy)

> Given an integer array `nums` sorted in **non-decreasing** order, return an array of the **squares of each number** sorted in non-decreasing order.
>
> **Challenge:** $O(N)$ time instead of $O(N \log N)$ (square then sort).

#### Intuition:
Due to negative numbers (e.g., `[-7, -3, 2, 3, 11]`), the largest squares are at the **extreme ends**:
$(-7)^2 = 49$, $(11)^2 = 121$.
As you move inward toward 0, the squares decrease.

Thus, we can use two pointers at opposite ends, compare their squares, and fill the result array **from right to left** (largest to smallest).

#### C# Implementation
```csharp
public class Solution {
    public int[] SortedSquares(int[] nums) {
        int n = nums.Length;
        int[] result = new int[n];
        int left = 0;
        int right = n - 1;
        int write = n - 1; // Fill from the end

        while (left <= right) {
            int leftSquare = nums[left] * nums[left];
            int rightSquare = nums[right] * nums[right];

            if (leftSquare > rightSquare) {
                result[write] = leftSquare;
                left++;
            } else {
                result[write] = rightSquare;
                right--;
            }
            write--;
        }

        return result;
    }
}
```

---

## 3. 🏋️ PRACTICE: Edge Cases & Self-Check

### Edge Cases Checklist:
- **Two Sum II:**
  - Exact pair at boundaries: `left = 0, right = n - 1`.
  - Exact pair adjacent: `left = k, right = k + 1`.
  - Negative values included: works seamlessly because monotonicity of sum still holds.
- **Container With Most Water:**
  - Array of length 2: single container possible.
  - All walls identical height: moving either pointer is valid.
  - Decreasing heights or V-shaped heights.
- **Sorted Squares:**
  - All negative numbers: `[-5, -3, -1]` $\to$ squares reversed.
  - All positive numbers: `[1, 2, 3]` $\to$ squares identical order.
  - Mixed with zero: `[-4, 0, 1, 3]`.

---

## 4. 🎯 Day 3 Checkpoint Questions & Answers

### Question 1: Eliminating Search Space
- **Question:** In `Two Sum II`, when `numbers[left] + numbers[right] > target`, why are we guaranteed that `numbers[right]` cannot form a valid pair with *any* other index between `left` and `right - 1`?
- **Answer:**
  Since the array is sorted in non-decreasing order:
  $$\text{For any } k \ge \text{left}, \quad \text{numbers}[k] \ge \text{numbers}[left]$$
  Therefore:
  $$\text{numbers}[k] + \text{numbers}[right] \ge \text{numbers}[left] + \text{numbers}[right] > \text{target}$$
  Any other candidate index $k$ paired with `right` would yield a sum equal to or even greater than the current sum, which is already strictly larger than `target`. Hence, `right` cannot pair with any valid remaining element. Decrementing `right--` is provably safe.

---

### Question 2: Container With Most Water Greedy Proof
- **Question:** In `Container With Most Water`, when `height[left] == height[right]`, does it matter whether we increment `left` or decrement `right`?
- **Answer:**
  No, it does not matter. You can move either `left++` or `right--` (or even both).
  **Proof:**
  Suppose $\text{height}[left] == \text{height}[right] = H$. The current area is $W \times H$.
  If we only move one pointer (say `left++`), the width drops to $W - 1$. For any future container using the unchanged `right` pointer to beat the current area, it would need an effective height $> H$. But the effective height is capped by $\min(\text{height}[\text{new\_left}], \text{height}[right]) \le \text{height}[right] = H$.
  Since the height cannot exceed $H$ and the width has shrunk, keeping either pointer cannot produce a larger area. Thus, discarding either (or both) is completely safe.

---

### Question 3: Why Unsorted Arrays Break the Invariant
- **Question:** Can we use the opposite-ends two-pointer pattern directly on an unsorted array to solve Two Sum in $O(N)$ time and $O(1)$ space?
- **Answer:**
  No. On an unsorted array, the monotonicity property is lost. If `nums[left] + nums[right] < target`, incrementing `left` might give an element that is larger, smaller, or equal. You cannot know whether to advance `left` or decrement `right` to increase or decrease the sum without inspecting all remaining elements.
  To use two pointers, you must first sort the array ($O(N \log N)$), which also loses the original index positions unless stored as `(val, originalIndex)` pairs. That is why for unsorted Two Sum, a **Hash Map** ($O(N)$ time, $O(N)$ space) is the standard optimal approach.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 003 (Week 01)` |
| **Title** | Week 1 — Day 3: Two Pointers — Opposite Ends Pattern |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 01 Array Foundations Core Pointer |
| **Direct Prerequisite** | [day-002-array-reversal-rotation-place-partitioning](day-002-array-reversal-rotation-place-partitioning.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for the core algorithm/container structures implemented above.
- **Prerequisite Math & Syntax Refresher:** Contiguous address arithmetic ($\text{addr}[i] = \text{base} + i \cdot \text{sizeof}(T)$), geometric series sums ($\sum_{k=0}^{m} 2^k = 2^{m+1}-1$), and C# `Span<T>`, `Index`, and checked arithmetic.
- **In Scope:** Contiguous indexable sequences, in-place pointer invariants, capacity growth/shrink policies, and cache-line locality.
- **Out of Scope:** Lock-free concurrent resizing, persistent/immutable array trees, and disk-backed external arrays.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** indexed sequence $[a_0, \dots, a_{n-1}]$; **Interface:** `Get(i)`, `Set(i, v)`, `Add(v)`, `RemoveAt(i)`; **Representation:** contiguous heap buffer + `Count`/`Capacity`; **Implementation:** bounds-checked array backing with geometric growth and `default(T)` clearing.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-null array, $0 \le i < n$ for access/removal, $0 \le i \le n$ for insertion. Postconditions: relative order preserved unless explicitly unordered. Edge/invalid inputs: empty (`n = 0`), single element (`n = 1`), all-duplicate arrays, out-of-range indices throw `ArgumentOutOfRangeException`.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost Word-RAM ($w = 64$-bit words) for element comparisons and index math; explicit accounting of auxiliary space ($O(1)$ in-place vs $O(N)$ copy buffer) separate from output space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Mixed positive/negative array of length $n = 8$ exercising pointer advancement and swaps. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty array (`[]`), single-element array (`[x]`), and already-partitioned/all-equal arrays (`[k, k, k, k]`). | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Strict worst-case shift/reallocation sequence: repeated insertions at index `0` ($\Theta(N^2)$ total shifts) or alternating `Add`/`RemoveAt` right across a naive 50% shrink boundary (thrashing). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Loop/index partition invariants (e.g., processed prefix `[0..write)`, unprocessed `[read..n)`, capacity $0 \le \text{Count} \le \text{Capacity}$) proved via Initialization, Maintenance, and Termination.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Collections.Generic.List<T>`, `System.Span<T>`, `System.MemoryExtensions`, `System.Array`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/List.cs` (`Grow`, `AddWithResize`, `RemoveAt`)
  - `src/libraries/System.Private.CoreLib/src/System/MemoryExtensions.cs` (vectorized `IndexOf`, `Reverse`, `SequenceEqual`)
- **Runtime Guarantees, Optimizations & Limitations:** `List<T>` doubles capacity from default 4 up to `Array.MaxLength` (`0x7FFFFFC7`), clears trailing slots on removal when `RuntimeHelpers.IsReferenceOrContainsReferences<T>()`, and uses `_version` for fail-fast enumeration. It does **not** auto-shrink on removal (requires explicit `TrimExcess()`).

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random, already-sorted, reverse-sorted, and all-equal arrays. |
| **Scaling Sizes (`n`)** | $n \in \{10^2, 10^4, 10^5, 10^6\}$ (crossing L1 32KB, L2 256KB, L3 MB, and LOH $\ge 85{,}000$ B thresholds). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Replace indexed `T[]` loops with `Span<T>` / `MemoryMarshal.GetArrayDataReference` for JIT bounds-check elision, and use `ArrayPool<T>.Shared` for temporary buffers.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
