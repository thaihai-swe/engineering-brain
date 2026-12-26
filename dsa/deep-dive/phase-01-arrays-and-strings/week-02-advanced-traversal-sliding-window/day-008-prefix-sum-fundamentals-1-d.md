---
title: "Week 2 — Day 8: Prefix Sum Fundamentals (1D)"
---

Welcome to **Week 2**! In Week 1, you built an unshakeable foundation in array memory layout, in-place pointer coordination (Opposite-Ends, Fast & Slow), and sorting invariants.

This week, we elevate our traversal capabilities into **continuous range queries and windowing techniques**. Today's focus is **Prefix Sums (1D)** — one of the most elegant and frequently tested patterns in technical interviews. It converts expensive $O(N)$ range scans into instantaneous $O(1)$ queries through clever precomputation.

---

## 1. 🧠 TEACH: The Mechanics of Cumulative Sums

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* A **Prefix Sum Array** $P$ stores cumulative sums of elements: $P[i] = \sum_{k=0}^{i-1} nums[k]$, with 1-based indexing ($P[0] = 0$).
  - *Core Invariants:* Range Sum Invariant: $\text{Sum}(L \dots R) = P[R + 1] - P[L]$; Size Invariant: $\text{Length}(P) = \text{Length}(nums) + 1$; Dummy Base Invariant: $P[0] = 0$.
  - *Misconception Check:* 0-based prefix sums are prone to out-of-bounds branching when $L = 0$ ($P[R] - P[L-1]$ fails). Using 1-based indexing with $P[0] = 0$ universally eliminates all conditional branching at the zero boundary.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the $O(N)$ linear summation cost per range query.
  - *Complexity Advantage:* Preprocessing in $O(N)$ time allows answering any subsequent range sum query in strict $O(1)$ constant time.
- **3. WHEN:**
  - *When to Choose / Signal Words:* Static arrays, frequent range sum queries, finding pivot index, product of array except self (prefix/suffix products). Signal words: "range sum query immutable", "sum between indices i and j", "pivot index".
  - *When to Avoid / Failure Modes:* Dynamic arrays with frequent element updates (updating an element in $nums$ invalidates all subsequent prefix sums, costing $O(N)$; use Fenwick / Binary Indexed Tree or Segment Tree for $O(\log N)$ updates).
- **4. WHERE:**
  - *Physical CLR Memory:* Contiguous `long[]` buffer on managed heap. Always use 64-bit integers (`long`) if element sums can exceed $2 \times 10^9$ to prevent 32-bit integer overflow exceptions.
  - *Production Systems:* Database columnar query engines, financial ledger auditing, audio signal energy integration.
- **5. WHO:**
  - *Spoken Script:* "A prefix sum array precomputes running cumulative totals in $O(N)$ time, allowing any range sum from L to R to be answered in $O(1)$ time via $P[R+1] - P[L]$. I always size the prefix array to $N+1$ with $P[0]=0$ to eliminate boundary checks when querying ranges starting at index 0."
  - *Interviewer Evaluation Lens:* Checks proper handling of 1-based dummy indexing, integer overflow defense (`long`), and distinction between static and dynamic queries.
- **6. HOW:**
  - *Cost Model:* Build: $O(N)$ time, $O(N)$ space; Query: $O(1)$ time, $O(1)$ space.
  - *State Transition Trace:* `nums=[1, 2, 3, 4] -> P=[0, 1, 3, 6, 10] -> Query Range(1, 2) => P[3] - P[1] = 6 - 1 = 5`.


### 1.1 Physical Mental Model: Highway Mile Markers & The Zero-Marker Sentinel

Prefix sums convert repetitive range additions into instant constant-time distance lookups using the physical mechanic of highway mile markers:

```
       ======================================================================
         PHYSICAL ANALOGY: HIGHWAY MILE MARKERS & DISTANCE CALCULATION
       ======================================================================

       Town:          Origin       Town A       Town B       Town C       Town D
       Road Segments:        [ 10 mi ]    [ 25 mi ]    [ 15 mi ]    [ 30 mi ]
       
       MILE POSTS:    [ 0 ] -----> [ 10 ] -----> [ 35 ] -----> [ 50 ] -----> [ 80 ]
       Marker Index:    0            1            2            3            4
       
       QUESTION: How long is the drive between Town A and Town C?
       Naive: Walk and measure each segment: 25 + 15 = 40 miles (O(N) time).
       Prefix Post: Read Marker C (50) and Marker A (10):
                    Distance = Marker[3] - Marker[1] = 50 - 10 = 40 miles!
                    Calculated in 1 clock cycle: O(1) time!
```

```
       ======================================================================
         THE 1-BASED SENTINEL INVARIANT (P[0] = 0 ELIMINATES BRANCHING)
       ======================================================================

       Input Array nums (0-indexed, length N = 4):
       Index:        0      1      2      3
       nums:       [ 3 ,    1 ,    4 ,    2 ]

       Prefix Array P (Length N + 1 = 5):
       Index:        0      1      2      3      4
       P:          [ 0 ,    3 ,    4 ,    8 ,   10 ]
                     ^
                     +--- Sentinel 0 represents starting before driving any miles!

       Formula for ANY range [L .. R]:
         RangeSum(L, R) = P[R + 1] - P[L]
       
       Want sum(0 .. 2)? P[3] - P[0] = 8 - 0 = 8.
       Zero special cases! No "if (L == 0)" check needed!
```

---

### 1.2 The Bottleneck of Naive Range Queries

Imagine you are given an array of size $N$ and asked $Q$ queries of the form:
> *"What is the sum of elements from index $L$ to index $R$ inclusive?"*

```
nums = [ 3,  1,  4,  1,  5,  9,  2,  6 ]
          0   1   2   3   4   5   6   7
Query 1: Sum(2, 5) -> 4 + 1 + 5 + 9 = 19
Query 2: Sum(0, 4) -> 3 + 1 + 4 + 1 + 5 = 14
Query 3: Sum(3, 7) -> 1 + 5 + 9 + 2 + 6 = 23
```

- **Naive approach:** For every query $(L, R)$, loop from $L$ to $R$ and add the numbers.
- **Cost:** Each query takes $O(R - L + 1) = O(N)$ time.
- **Total Time:** For $Q$ queries, the overall runtime is **$O(Q \times N)$**.
- **The Failure:** If $N = 10^5$ and $Q = 10^5$, $Q \times N = 10^{10}$ operations $\to$ **Time Limit Exceeded (TLE)**. The CPU wastes vast amounts of cycles repeatedly summing the exact same overlapping sub-ranges.

---

### 1.2 The Core Insight: Subtraction Over Overlapping Intervals

Instead of computing the sum from $L$ to $R$ from scratch every time, observe the relationship between ranges starting from index $0$:

$$\sum_{k=L}^{R} \text{nums}[k] = \left(\sum_{k=0}^{R} \text{nums}[k]\right) - \left(\sum_{k=0}^{L-1} \text{nums}[k]\right)$$

```
Index:         0    1    2    3    4    5    6    7
nums:        [ 3 ,  1 ,  4 ,  1 ,  5 ,  9 ,  2 ,  6 ]
             ├──────────────────────────┤
             Prefix(5) = sum(0..5) = 23
             ├───┤
          Prefix(1) = sum(0..1) = 4
                  ├─────────────────────┤
                  Desired Range Sum(2..5) = Prefix(5) - Prefix(1) = 23 - 4 = 19!
```

If we precalculate the cumulative sum up to every position once in $O(N)$ time, any arbitrary range sum $(L \dots R)$ can be answered in **$O(1)$ constant time** using a single subtraction!

---

### 1.3 The 1-Based Dummy Prefix Array Pattern (Industry Standard)

A common stumbling block for candidates is handling the edge case where $L = 0$:
$$\text{Sum}(0 \dots R) = P[R] - P[-1] \quad \text{(Out of bounds index!)}$$

If you use a 0-indexed prefix array of size $N$, you are forced to add branching logic to every query:
```csharp
// Clunky & branch-heavy:
return (L == 0) ? prefix[R] : prefix[R] - prefix[L - 1];
```

#### The Clean Solution: Size $N + 1$ with Dummy Zero at Index 0

By convention in competitive programming and high-performance engineering, we allocate a prefix array of length **$N + 1$**, defining:
> **$P[i] = \text{sum of the first } i \text{ elements of nums}$**

```
Index i:       0    1    2    3    4    5    6    7    8
Prefix P:    [ 0 ,  3 ,  4 ,  8 ,  9 , 14 , 23 , 25 , 31 ]
               ▲    ▲
            Dummy  sum(0..0)
```

Now, the range sum of `nums[L .. R]` (where $L$ and $R$ are 0-based indices) is universally:
$$\text{Sum}(L \dots R) = P[R + 1] - P[L]$$

- To query `nums[0 .. 4]`: $P[4 + 1] - P[0] = P[5] - P[0] = 14 - 0 = 14$.
- To query `nums[2 .. 5]`: $P[5 + 1] - P[2] = P[6] - P[2] = 23 - 4 = 19$.

**Zero special conditions. Zero `if (L == 0)` branching.**

---

### 1.4 Trade-Offs: When to Use (and When NOT to Use) Prefix Sums

| Property | Prefix Sum Array | Direct Iteration | Fenwick Tree / Segment Tree |
| :--- | :--- | :--- | :--- |
| **Preprocessing Time** | $O(N)$ | $O(1)$ | $O(N)$ |
| **Range Query Time** | **$O(1)$** | $O(N)$ | $O(\log N)$ |
| **Single Element Update** | **$O(N)$** (rebuild prefix) | $O(1)$ | $O(\log N)$ |
| **Space Overhead** | $O(N)$ auxiliary | $O(1)$ | $O(N)$ |
| **Ideal Scenario** | **Immutable / Static array**, high query volume $Q \gg 1$ | Very few queries ($Q \approx 1$) | **Frequent updates mixed with frequent queries** |

---

### 1.5 ⚙️ Core Operations Deep-Dive: 1D Prefix Sum Construction & Difference Array Range Accumulation

#### Dimension 1: Operation Contract & Big-O Bounds

##### Range Sum & Difference Primitives (`NumArray`, `SumRange`, `RangeAdd`, `ReconstructArray`)
- **Signatures:**
  - `public NumArray(int[] nums)`: Precomputes prefix sum table of length $N+1$ in $\Theta(N)$ time.
  - `public int SumRange(int left, int right)`: Computes range sum $\sum_{i=left}^{right} nums[i]$ in strict $O(1)$ time.
  - `public void RangeAdd(int[] diff, int l, int r, int delta)`: Applies range addition $\Delta$ across $[l, r]$ in $O(1)$ time via dual boundary tags.
  - `public int[] Reconstruct(int[] diff)`: Restores original mutated array via single prefix accumulation pass in $O(N)$ time.
- **Preconditions:**
  - $0 \le left \le right < nums.Length$.
  - Prefix table allocated with length $N+1$; $P[0] = 0$.
  - Difference array allocated with size $N+1$ to allow branchless $r+1$ indexing.
- **Postconditions:**
  - `SumRange` returns exact algebraic range sum without modifying internal state.
  - `Reconstruct` produces array $A$ where $A[i] = A_{\text{orig}}[i] + \sum \Delta_{\text{applicable}}$.
- **Complexity Bounds:**

| Operation | Preprocessing | Query Time | Update Range | Auxiliary Space |
| :--- | :--- | :--- | :--- | :--- |
| **`NumArray` (Prefix Table)** | $\Theta(N)$ | **$O(1)$** | $O(N)$ (stale rebuild) | $O(N)$ auxiliary array |
| **`DifferenceArray` (Range Updates)** | $O(1)$ | $O(N)$ (requires prefix scan) | **$O(1)$** | $O(N)$ diff array |
| **Direct Iteration** | $O(1)$ | $O(N)$ | $O(1)$ | $O(1)$ |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
                     1D Prefix Sum Query Logic (`SumRange`)
                                       │
                         [Query indices: left, right]
                                       │
                      ┌────────────────┴────────────────┐
                      ▼                                 ▼
              [0 <= left <= right < N?]          [Out of Bounds?]
                      │                                 │
                     YES                               NO
                      │                                 │
            [Return P[right + 1]                 [Throw Exception]
                  - P[left]]
```

```
                 Difference Array Range Add & Accumulate
                                       │
                        [Apply RangeAdd(l, r, delta)]
                                       │
                               [diff[l] += delta;
                                diff[r + 1] -= delta]
                                       │
                                       ▼
                       [Reconstruct Array via Prefix Sum]
                                       │
                                  [curr = 0]
                                       │
                      ┌────────────────┴────────────────┐
                      ▼                                 │
                   [i < n?]                             │
                      │                                 │
           ┌──────────┴──────────┐                      │
          YES                    NO                     │
           │                     │                      │
   [curr += diff[i];             └──────────────► [Return result]
    result[i] = curr;
    i++]
           │
           └──► Loop back to [i < n?]
```

---

#### Dimension 3: Visual ASCII State Transitions

##### 1. Length $N+1$ Prefix Table Alignment & $O(1)$ Subtraction
```
Original Array (nums):
Index:       0      1      2      3      4      5
Values:    [ -2 ,   0 ,   3 ,  -5 ,   2 ,  -1 ] (N = 6)

Prefix Table (P, length 7):
Index:       0      1      2      3      4      5      6
Values:    [  0 ,  -2 ,  -2 ,   1 ,  -4 ,  -2 ,  -3 ]
              ▲
           Dummy 0

Query Range: SumRange(2, 4) -> sum of nums[2..4] (3 + -5 + 2 = 0)
Formula: P[4 + 1] - P[2] = P[5] - P[2]
         P[5] = -2  (Sum of elements nums[0..4])
         P[2] = -2  (Sum of elements nums[0..1])
Subtraction: (-2) - (-2) = 0! (Exact match in 1 subtraction).
```

##### 2. Difference Array Dual-Tag Propagation ($N=5$, Add $+3$ to $[1, 3]$)
```
Initial Diff Array: [ 0, 0, 0, 0, 0, 0 ]

Step 1: diff[1] += 3
        diff[3 + 1 = 4] -= 3
State:  [ 0 , +3 ,  0 ,  0 , -3 ,  0 ]
               ▲              ▲
            Start +3       Cancel -3

Prefix Accumulation Step:
i=0: curr = 0               -> result[0] = 0
i=1: curr = 0 + 3 = 3       -> result[1] = 3
i=2: curr = 3 + 0 = 3       -> result[2] = 3
i=3: curr = 3 + 0 = 3       -> result[3] = 3
i=4: curr = 3 - 3 = 0       -> result[4] = 0
Resultant: [ 0, 3, 3, 3, 0 ] -> Exactly +3 across range [1..3]!
```

---

#### Dimension 4: Invariant Preservation Proof

##### Theorem 1: Telescoping Sum Identity
Let $P[i] = \sum_{k=0}^{i-1} nums[k]$ for $i \in [1, N]$, with $P[0] = 0$.
For any query interval $[L, R]$ with $0 \le L \le R < N$:
$$P[R+1] - P[L] = \sum_{k=0}^R nums[k] - \sum_{k=0}^{L-1} nums[k]$$
Splitting the first summation at index $L - 1$:
$$\sum_{k=0}^R nums[k] = \sum_{k=0}^{L-1} nums[k] + \sum_{k=L}^R nums[k]$$
Substituting into the difference equation:
$$P[R+1] - P[L] = \left( \sum_{k=0}^{L-1} nums[k] + \sum_{k=L}^R nums[k] \right) - \sum_{k=0}^{L-1} nums[k] = \sum_{k=L}^R nums[k]$$
The prefix sums cancel telescopically, proving that $P[R+1] - P[L]$ computes the exact contiguous range sum in $O(1)$ operations with zero branching.

##### Theorem 2: Difference Array Differential Linearity
Define difference operator $D[i] = A[i] - A[i-1]$ with $A[-1] = 0$.
By fundamental theorem of discrete calculus, $A[k] = \sum_{j=0}^k D[j]$.
Adding $\Delta$ to $D[L]$ increases all subsequent prefix sums $\sum_{j=0}^k D[j]$ for $k \ge L$ by $\Delta$.
Subtracting $\Delta$ from $D[R+1]$ decrements all subsequent prefix sums for $k \ge R+1$ by $\Delta$.
The net change to prefix sums is:
- $k < L \implies 0$
- $L \le k \le R \implies +\Delta$
- $k > R \implies +\Delta - \Delta = 0$
Thus, modifying exactly two indices in $D$ achieves range addition across $[L, R]$ in $O(1)$ time.

---

#### Dimension 5: Edge Case Matrix

| Edge Case | State / Input | Algorithmic Mechanism | Invariant Preservation |
| :--- | :--- | :--- | :--- |
| **Single Element Range** | $L = R$ | Computes $P[L+1] - P[L] = nums[L]$ | Returns exact single element value |
| **Query Starting at Index 0** | $L = 0$ | $P[R+1] - P[0] = P[R+1] - 0 = P[R+1]$ | Sentinel 0 eliminates `if (L == 0)` special-case |
| **Query Entire Array** | $L = 0, R = N-1$ | $P[N] - P[0] = P[N]$ | Yields global array sum in $O(1)$ |
| **Difference Array $R = N-1$** | Range touches array tail | Size $N+1$ allows writing to `diff[N]` without boundary guard | Eliminates `if (r + 1 < n)` branching |
| **Integer Overflow on Sums** | Elements $\approx 10^9$ | Backing array must be typed `long[]` | Prevents 32-bit signed integer overflow |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

---

### Problem 1: LeetCode 303 — Range Sum Query - Immutable (Easy)

> Implement the `NumArray` class:
> - `NumArray(int[] nums)` Initializes the object with the integer array `nums`.
> - `int SumRange(int left, int right)` Returns the sum of the elements of `nums` between indices `left` and `right` inclusive ($left \le right$).

#### Visual Memory Layout:
```
nums:        [ -2,   0,   3,  -5,   2,  -1 ]   (Length = 6)
Indices:        0    1    2    3    4    5

prefix:      [  0,  -2,  -2,   1,  -4,  -2,  -3 ]   (Length = 7)
Indices:        0    1    2    3    4    5    6

Query: SumRange(0, 2)
Formula: prefix[right + 1] - prefix[left]
       = prefix[3] - prefix[0]
       = 1 - 0 = 1. (Verifying: -2 + 0 + 3 = 1. Correct!)

Query: SumRange(2, 5)
Formula: prefix[5 + 1] - prefix[2]
       = prefix[6] - prefix[2]
       = -3 - (-2) = -1. (Verifying: 3 + (-5) + 2 + (-1) = -1. Correct!)
```

#### Production C# Implementation:
```csharp
public class NumArray {
    private readonly int[] _prefix;

    // O(N) constructor precomputation
    public NumArray(int[] nums) {
        _prefix = new int[nums.Length + 1];

        // Invariant: _prefix[i] stores the sum of nums[0 .. i - 1]
        for (int i = 0; i < nums.Length; i++) {
            _prefix[i + 1] = _prefix[i] + nums[i];
        }
    }

    // O(1) query time
    public int SumRange(int left, int right) {
        return _prefix[right + 1] - _prefix[left];
    }
}
```

#### Complexity:
- **Constructor Time:** $O(N)$ — single pass over `nums`.
- **Constructor Space:** $O(N)$ — internal `_prefix` array of size $N + 1$.
- **`SumRange` Time:** $O(1)$ — single arithmetic subtraction.
- **`SumRange` Auxiliary Space:** $O(1)$.

---

### Problem 2: LeetCode 724 — Find Pivot Index (Easy)

> Given an array of integers `nums`, calculate the **pivot index** of this array.
> The **pivot index** is the index where the sum of all the numbers strictly to the left of the index is equal to the sum of all the numbers strictly to the index's right.
> If no such index exists, return `-1`. If there are multiple pivot indices, return the **left-most** pivot index.

#### The Mathematical Invariant:
For any candidate pivot index $i$:
$$\text{totalSum} = \text{leftSum} + \text{nums}[i] + \text{rightSum}$$
$$\text{rightSum} = \text{totalSum} - \text{leftSum} - \text{nums}[i]$$

The pivot condition $\text{leftSum} == \text{rightSum}$ simplifies to:
$$\text{leftSum} == \text{totalSum} - \text{leftSum} - \text{nums}[i]$$
$$\iff 2 \times \text{leftSum} + \text{nums}[i] == \text{totalSum}$$

This means we **do not need an auxiliary prefix array**! We can solve this with a single running scalar `leftSum` in **$O(1)$ auxiliary space**.

#### Step-by-Step Visual Trace:
`nums = [1, 7, 3, 6, 5, 6]`
1. `totalSum = 1 + 7 + 3 + 6 + 5 + 6 = 28`
2. Initialize `leftSum = 0`

| $i$ | `nums[i]` | `leftSum` | `rightSum = totalSum - leftSum - nums[i]` | `leftSum == rightSum`? | Action |
|:---:|:---:|:---:|:---:|:---:|:---:|
| **0** | 1 | 0 | $28 - 0 - 1 = 27$ | No ($0 \ne 27$) | `leftSum += 1` $\to 1$ |
| **1** | 7 | 1 | $28 - 1 - 7 = 20$ | No ($1 \ne 20$) | `leftSum += 7` $\to 8$ |
| **2** | 3 | 8 | $28 - 8 - 3 = 17$ | No ($8 \ne 17$) | `leftSum += 3` $\to 11$ |
| **3** | 6 | 11 | $28 - 11 - 6 = 11$ | **YES ($11 == 11$)** | **Return index 3** |

#### Production C# Implementation:
```csharp
public class SolutionPivotIndex {
    public int PivotIndex(int[] nums) {
        int totalSum = 0;
        for (int i = 0; i < nums.Length; i++) {
            totalSum += nums[i];
        }

        int leftSum = 0;
        for (int i = 0; i < nums.Length; i++) {
            // rightSum = totalSum - leftSum - nums[i]
            if (leftSum == totalSum - leftSum - nums[i]) {
                return i; // Left-most pivot found
            }
            leftSum += nums[i];
        }

        return -1;
    }
}
```

#### Complexity:
- **Time Complexity:** $O(N)$ — two sequential passes over `nums`.
- **Space Complexity:** $O(1)$ — only two integer accumulators (`totalSum`, `leftSum`).

---

### Problem 3: LeetCode 238 — Product of Array Except Self (Medium)

> Given an integer array `nums`, return an array `answer` such that `answer[i]` is equal to the product of all the elements of `nums` except `nums[i]`.
>
> **Constraints:**
> - Must run in **$O(N)$** time.
> - **Must NOT use the division operator `/`**.
> - Can you solve it in **$O(1)$ auxiliary memory** (the output array does not count as extra space)?

#### Why Division is a Trap:
If division were allowed, you might compute the total product of the array and divide by `nums[i]`. But:
1. What if `nums[i] == 0`? Division by zero crashes the program.
2. What if there are multiple zeroes? Every element becomes 0.
3. The prompt explicitly forbids `/` to force you into prefix/suffix product thinking!

#### The Prefix-Suffix Decomposition:
Notice that for any index $i$, the product of all elements except `nums[i]` is the product of everything to its left multiplied by everything to its right:

$$\text{answer}[i] = \underbrace{\left(\prod_{k=0}^{i-1} \text{nums}[k]\right)}_{\text{Prefix Product}} \times \underbrace{\left(\prod_{k=i+1}^{N-1} \text{nums}[k]\right)}_{\text{Suffix Product}}$$

#### Two-Pass Optimization to $O(1)$ Auxiliary Space:
- **Pass 1 (Left to Right):** Fill `answer[i]` with the product of all elements to the left of $i$.
- **Pass 2 (Right to Left):** Maintain a running scalar `suffixProduct`. Multiply `answer[i]` by `suffixProduct`, then update `suffixProduct *= nums[i]`.

#### Step-by-Step Visual Trace:
`nums = [1, 2, 3, 4]`

**Pass 1: Build Prefix Products into `answer`**
```
i = 0: answer[0] = 1 (no elements to the left)
i = 1: answer[1] = answer[0] * nums[0] = 1 * 1 = 1
i = 2: answer[2] = answer[1] * nums[1] = 1 * 2 = 2
i = 3: answer[3] = answer[2] * nums[2] = 2 * 3 = 6

After Pass 1: answer = [ 1,  1,  2,  6 ]
```

**Pass 2: Accumulate Suffix Products from the Right**
```
Initialize suffix = 1

i = 3: answer[3] = answer[3] * suffix = 6 * 1 = 6;  suffix = 1 * nums[3] = 4
i = 2: answer[2] = answer[2] * suffix = 2 * 4 = 8;  suffix = 4 * nums[2] = 12
i = 1: answer[1] = answer[1] * suffix = 1 * 12 = 12; suffix = 12 * nums[1] = 24
i = 0: answer[0] = answer[0] * suffix = 1 * 24 = 24; suffix = 24 * nums[0] = 24

Final answer: [ 24, 12, 8, 6 ]
```
Verification:
- $2 \times 3 \times 4 = 24$ (Matches `answer[0]`)
- $1 \times 3 \times 4 = 12$ (Matches `answer[1]`)
- $1 \times 2 \times 4 = 8$  (Matches `answer[2]`)
- $1 \times 2 \times 3 = 6$  (Matches `answer[3]`)

#### Production C# Implementation:
```csharp
public class SolutionProductExceptSelf {
    public int[] ProductExceptSelf(int[] nums) {
        int n = nums.Length;
        int[] result = new int[n];

        // Pass 1: Prefix products
        // result[i] contains the product of all elements to the left of index i
        result[0] = 1;
        for (int i = 1; i < n; i++) {
            result[i] = result[i - 1] * nums[i - 1];
        }

        // Pass 2: Suffix products via running scalar
        int suffix = 1;
        for (int i = n - 1; i >= 0; i--) {
            result[i] *= suffix;
            suffix *= nums[i];
        }

        return result;
    }
}
```

#### Complexity:
- **Time Complexity:** $O(N)$ — two non-nested linear passes ($2N$ operations).
- **Auxiliary Space:** $O(1)$ — output array does not count toward auxiliary memory per problem description. Only one scalar `suffix`.

---

## 3. 🏋️ PRACTICE: Your Daily Challenges

Apply these patterns right now on LeetCode:

### Problem 1 (Warmup): LeetCode 303 — Range Sum Query - Immutable (Easy)
- **Goal:** Precompute prefix sums of size $N+1$ with a leading dummy `0`.
- **Target Complexity:** $O(N)$ constructor, $O(1)$ query, $O(N)$ space.

### Problem 2 (Core Challenge): LeetCode 724 — Find Pivot Index (Easy)
- **Goal:** Identify the balance point where $\sum_{0}^{i-1} == \sum_{i+1}^{N-1}$.
- **Target Complexity:** $O(N)$ time, $O(1)$ auxiliary space.

### Problem 3 (Interview Favorite): LeetCode 238 — Product of Array Except Self (Medium)
- **Goal:** Deconstruct into prefix product $\times$ suffix product without division.
- **Target Complexity:** $O(N)$ time, $O(1)$ auxiliary space.

### Bonus / Extension Challenge: LeetCode 1732 — Find the Highest Altitude (Easy)
- **Goal:** Given net gain in altitude between points, find the maximum altitude reached starting at 0.
- **Hint:** This is finding the maximum running prefix sum.

---

## 4. 🔗 CONNECT: The Pattern Decision Bridge

Notice how **Prefix Sum** bridges between what we've already covered and what's coming:

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                               Array Traversal Strategy                                │
└────────────────────────────────────────────────────────────────────────────────────────┘
                 │
                 ├─► Pair / Triplet search in sorted array ────────► Two Pointers (Opposite Ends)
                 │
                 ├─► In-place element filtering / compression ─────► Two Pointers (Reader & Writer)
                 │
                 ├─► Static range queries (Sum of L..R) ───────────► 1D Prefix Sum (O(1) per query)
                 │
                 ├─► Prefix state decomposition (Left x Right) ────► Prefix & Suffix Accumulation
                 │
                 └─► Subarray sum equals K with NEGATIVE numbers ──► Prefix Sum + Hash Map (Day 9!)
```

### Preview for Day 9: Why Sliding Window Fails When Negatives Appear
In Day 11 and 12, we will study Sliding Window. Dynamic sliding window expands `right` to increase a sum and shrinks `left` to decrease it. But if the array contains **negative numbers**, adding an element might decrease the sum, and shrinking might increase it! **Monotonicity is destroyed.**
Tomorrow in **Day 9**, we will combine **Prefix Sums with Hash Maps** to solve `Subarray Sum Equals K` in $O(N)$ time, even in the presence of arbitrary negative numbers.

---

## 5. 🎯 Day 8 Checkpoint Questions

Before writing your solutions, check your intuition against these 3 questions:

1. **Dummy Index Mechanics:** Why does defining a prefix array of length $N + 1$ with $P[0] = 0$ eliminate boundary check bugs for ranges starting at $L = 0$? Show the algebraic substitution for `nums[0 .. 3]`.
2. **Space Optimization:** In LeetCode 724 (Pivot Index), why can we eliminate the $O(N)$ prefix array entirely and use just two scalar variables (`totalSum` and `leftSum`)?
3. **Prefix Product Zero Handling:** In LeetCode 238 (Product of Array Except Self), what happens inside the two passes if `nums` contains a single `0` (e.g., `[2, 0, 4, 5]`)? Does the algorithm produce the correct result without throwing an exception?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 008 (Week 02)` |
| **Title** | Week 2 — Day 8: Prefix Sum Fundamentals (1D) |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 02 Advanced Traversal Sliding Window |
| **Direct Prerequisite** | [day-007-retrospective-spaced-repetition-rest](../week-01-array-foundations-core-pointer/day-007-retrospective-spaced-repetition-rest.md) |
| **Primary Concrete Artifacts** | `NumArray` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `NumArray`.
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
| **Baseline Comparison** | Benchmark custom `NumArray` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Pre-size `Dictionary` capacity to $n + 1$, replace `Dictionary<char, int>` with `stackalloc int[128]` for ASCII, and use `CollectionsMarshal.GetValueRefOrAddDefault` to avoid double hashing.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
