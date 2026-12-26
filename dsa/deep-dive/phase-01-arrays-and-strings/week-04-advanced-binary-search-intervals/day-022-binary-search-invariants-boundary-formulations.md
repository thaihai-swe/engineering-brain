---
title: "Week 4 — Day 22: Binary Search Invariants and Boundary Formulations"
---

Welcome to **Week 4**! Over Weeks 1–3, you built an unshakeable foundation in linear data structures: memory layouts, pointer coordination (Opposite-Ends, Fast & Slow Reader/Writer), range accumulation (Prefix Sums, Difference Arrays), continuous windowing, and string runtime internals.

This week, we make the leap from $O(N)$ linear scans into **$O(\log N)$ logarithmic search spaces**.

Binary Search is universally famous, yet it is notorious for producing subtle **off-by-one errors**, **infinite loops**, and **boundary miscalculations** under interview pressure. Today, we demystify the algorithm from first principles, establishing **strict loop invariants** and mastering the **canonical boundary templates** that guarantee 100% correctness on every problem.

---

## 1. 🧠 TEACH: The Mechanics of Binary Search Invariants

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* **Binary Search** is a divide-and-conquer algorithm that locates an element or boundary in a monotonically ordered sequence by halving the candidate search domain in each step.
  - *Core Invariants:* Range Invariant: The active search range $[left, right]$ (closed) or $[left, right)$ (half-open) provably contains the target if it exists; Midpoint Formula: $mid = left + (right - left) / 2$ guarantees mathematical overflow immunity.
  - *Misconception Check:* `(left + right) / 2` causes integer overflow in C# when $left + right \ge 2^{31}$; three-way branching (`==`, `<`, `>`) does not cleanly adapt to lower/upper bound boundary searches.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the $O(N)$ linear scan bottleneck on sorted data.
  - *Complexity Advantage:* Reduces search complexity from $O(N)$ to strictly logarithmic $O(\log N)$ time.
- **3. WHEN:**
  - *When to Choose / Signal Words:* Sorted arrays, "find first element satisfying condition", "search in logarithmic time $O(\log N)$", "first bad version".
  - *When to Avoid / Failure Modes:* Unsorted arrays where sorting exceeds $O(N)$ budget; dynamic collections with expensive midpoint lookups (e.g. standard linked lists).
- **4. WHERE:**
  - *Physical CLR Memory:* Zero heap allocations; pointer indices (`left`, `mid`, `right`) live strictly in CPU registers. High branch prediction accuracy once search domain narrows.
  - *Production Systems:* B-Tree leaf node binary searches in SQL database engines, OS virtual memory page address lookups.
- **5. WHO:**
  - *Spoken Script:* "Binary search eliminates half the search space per iteration by evaluating a monotonic condition. I use half-open intervals $[left, right)$ where left advances to $mid + 1$ and right contracts to $mid$, terminating when $left == right$ at the exact lower bound."
  - *Interviewer Evaluation Lens:* Checks overflow-safe midpoint calculation, termination proof ($right - left$ strictly decreases), and mastery of lower vs. upper bound boundary logic.
- **6. HOW:**
  - *Cost Model:* Access: $O(1)$; Search: $O(\log N)$ time, $O(1)$ auxiliary space.
  - *State Transition Trace (Lower Bound):* `nums=[1, 3, 5, 6], target=2 -> L=0, R=4 -> mid=2 (5 >= 2 => R=2) -> L=0, R=2 -> mid=1 (3 >= 2 => R=1) -> L=0, R=1 -> mid=0 (1 < 2 => L=1) -> L=1==R => return index 1`.


### 1.1 Physical Mental Model: The Phone Book Paper Tear & The Guillotine Boundary

Binary search is fundamentally the physical act of repeatedly tearing a telephone book in half:

```
       ======================================================================
         PHYSICAL ANALOGY: TEARING A 1,000-PAGE TELEPHONE BOOK IN HALF
       ======================================================================

       Looking for "Smith" in an alphabetized 1,000-page book:
       
       STEP 1: Open to page 500 (Midpoint). It reads "Miller".
               Since "Smith" comes after "Miller":
               - Pages 1 to 500 CANNOT contain "Smith"!
               - Rip off pages 1 to 500 and toss into the incinerator!
               Remaining: 500 pages.

       STEP 2: Open to page 750 (Midpoint of remaining). It reads "Taylor".
               Since "Smith" comes before "Taylor":
               - Rip off pages 750 to 1,000 and toss into incinerator!
               Remaining: 250 pages.
       
       In just 10 paper tears, a 1,000-page book is reduced to EXACTLY 1 page!
       In 30 tears, a 1-billion-page library is reduced to 1 page! (log2 N).
```

```
       ======================================================================
         THE HALF-OPEN INTERVAL INVARIANT: [left, right)
       ======================================================================

       left = first possible answer candidate.
       right = first element KNOWN to be out-of-bounds / impossible.

       Range: [ left = 0 ----------------------------------> right = 4 )
       Indices:  0         1         2         3         [4: Void]
       Values: [ 10   |   20   |   30   |   40   ]

       Loop condition: `while (left < right)`
       When target <= nums[mid]: right = mid     (mid is a candidate, contract right!)
       When target >  nums[mid]: left = mid + 1  (mid is too small, advance left!)
       
       TERMINATION PROOF:
       Terminates when left == right! Both pointers land on the EXACT lower bound!
       Zero post-loop boundary guessing!
```

---

### 1.2 The Core Intuition: Halving the Hypothesis Space

Consider searching for a target value in a sorted array of size $N$:

```
Index:    0    1    2    3    4    5    6    7    8    9   10   11   12   13   14   15
nums:   [ 2,   5,   8,  12,  16,  23,  38,  45,  56,  67,  78,  82,  89,  91,  95,  99 ]
```

- **Linear Scan:** Inspects element by element from left to right. In the worst case, touches all $N$ elements $\to O(N)$ time.
- **Binary Search:** Exploits the **order invariant** (monotonicity). By querying the midpoint, we compare `nums[mid]` to `target`:
  - If `nums[mid] == target`: Found.
  - If `nums[mid] < target`: Because the array is sorted, every element at indices $\le mid$ is strictly $< target$. We can instantaneously discard the entire left half.
  - If `nums[mid] > target`: Every element at indices $\ge mid$ is strictly $> target$. Discard the entire right half.

Every single query **eliminates $50\%$ of the remaining search candidates**.

$$\frac{N}{2^k} = 1 \implies 2^k = N \implies \mathbf{k = \log_2 N}$$

- For $N = 1,000$, binary search takes at most $\approx 10$ steps.
- For $N = 1,000,000$, binary search takes at most $\approx 20$ steps.
- For $N = 10^9$ (one billion items), binary search takes at most $\approx 30$ steps!

---

### 1.2 The Integer Overflow Bug (The 20-Year-Old Flaw)

In 2006, Joshua Bloch (author of *Effective Java*) revealed that standard binary search implementations across JDK, C++, and textbook libraries had contained an integer overflow bug for over two decades:

```csharp
// ⚠️ THE OVERFLOW TRAP:
int mid = (left + right) / 2;
```

#### What goes wrong?
In 32-bit signed integers:
$$\text{int.MaxValue} = 2^{31} - 1 = 2,147,483,647$$

If an array is large (e.g., $N > 1.07 \times 10^9$) and both `left` and `right` are near the upper half of the array:
$$\text{left} = 1,500,000,000, \quad \text{right} = 1,800,000,000$$
$$\text{left} + \text{right} = 3,300,000,000 > 2^{31} - 1$$

In C# without `checked` arithmetic, 32-bit signed integer addition **wraps around into a negative number**:
$$\text{left} + \text{right} \to -994,967,296$$
$$\text{mid} = -994,967,296 / 2 = -497,483,648 \implies \mathbf{\text{IndexOutOfRangeException}!}$$

#### The Production Fix:
Distribute the subtraction so the sum never exceeds `right`:

$$\mathbf{\text{mid} = \text{left} + \frac{\text{right} - \text{left}}{2}}$$

- Since $\text{right} \ge \text{left}$, $(\text{right} - \text{left}) \ge 0$, and it cannot overflow.
- Alternatively, in modern C# / low-level code: `mid = (int)((uint)left + (uint)right >> 1)` (unsigned logical shift avoids sign overflow).

---

### 1.3 The Two Fundamental Search Paradigms

Binary search problems fall into two distinct categories:

```
┌────────────────────────────────────────────────────────────────────────┐
│                        Binary Search Paradigms                         │
└────────────────────────────────────────────────────────────────────────┘
                    │
                    ├─► 1. Exact Match:
                    │      "Find target, return -1 if missing"
                    │      Loop: while (left <= right)
                    │      Bounds: [left, right] fully inclusive
                    │
                    └─► 2. Boundary / Condition Search:
                           "Find FIRST position where condition P(x) is TRUE"
                           (Lower Bound, First Occurrence, Feasibility)
                           Loop: while (left < right)
                           Bounds: [left, right) half-open
```

---

### 1.4 Paradigm 1: Exact Match (`left <= right`)

Use this when you are searching for a specific target value, and the array contains distinct elements or you only care about returning *any* matching index.

#### The Invariant:
- The target, if it exists in the array, is guaranteed to lie within the **inclusive range** `[left, right]`.
- Initial state: `left = 0, right = nums.Length - 1`.
- When `nums[mid] < target`: `left = mid + 1` (discard `mid` because `nums[mid]` is not target).
- When `nums[mid] > target`: `right = mid - 1` (discard `mid`).
- Termination: Loop runs while `left <= right`. If `left > right`, the search range is empty $\implies$ return `-1`.

```
Range: [ left . . . . . . . . . mid . . . . . . . . . right ]
                                 ▲
                     If nums[mid] < target:
                     left = mid + 1
                                       [ left . . . . right ]
```

---

### 1.5 Paradigm 2: Lower Bound / First True (`left < right`)

In real-world Big Tech interviews, exact match accounts for only ~10% of binary search problems. 90% of problems ask for a **boundary**:
- *"Find the FIRST index where $nums[i] \ge \text{target}$."* (Lower Bound / Search Insert Position)
- *"Find the FIRST occurrence of a duplicate element."*
- *"Find the MINIMUM capacity where shipment is feasible."* (Answer Space)

Notice the boolean evaluation across the sorted array:

```
Index:        0      1      2      3      4      5      6
nums:       [ 2,     4,     7,     7,     7,     11,    15 ]
nums[i]>=7: False  False  True   True   True   True   True
                          ▲
                    FIRST TRUE (Index 2)
```

#### The Half-Open Invariant `[left, right)`:
- Range definition: `left` is inclusive, `right` is exclusive.
- Initial state: `left = 0, right = nums.Length` (if all elements are `False`, the answer is `nums.Length`).
- When `Condition(mid) == True`:
  - `mid` *could* be the first true, or the first true is to its left.
  - Therefore, we **keep `mid` in our search range**: `right = mid`.
- When `Condition(mid) == False`:
  - `mid` is definitely NOT the answer, and neither is anything to its left.
  - We discard `mid`: `left = mid + 1`.
- Termination: The loop continues while `left < right`. When `left == right`, the range has collapsed to a single point. `left` is guaranteed to be the index of the **first True**.

#### Why This Never Infinitely Loops:
- If `left < right`, then `mid = left + (right - left) / 2` satisfies:
  $$\text{left} \le \text{mid} < \text{right}$$
- When condition is True: `right = mid`. Since $\text{mid} < \text{right}$, `right` strictly decreases.
- When condition is False: `left = mid + 1`. Since $\text{mid} \ge \text{left}$, `left` strictly increases.
- In every iteration, the search interval length `right - left` strictly decreases by at least 1. It is mathematically impossible to infinite-loop.

---

### 1.6 ⚙️ Core Operations Deep-Dive: Binary Search Boundary Invariants & Lower/Upper Bound Monotonicity

#### Dimension 1: Operation Contract & Big-O Bounds

##### Bisection Primitives (`BinarySearchExact`, `LowerBound`, `UpperBound`, `CountOccurrences`)
- **Signatures:**
  - `public int Search(int[] nums, int target)`: Inclusive-bound $[L, R]$ exact match returning target index or -1 in $\Theta(\log N)$ time and $O(1)$ space.
  - `public int LowerBound(int[] nums, int target)`: Half-open $[L, R)$ bisection locating first index where $nums[i] \ge target$ in $\Theta(\log N)$ time.
  - `public int UpperBound(int[] nums, int target)`: Half-open $[L, R)$ bisection locating first index where $nums[i] > target$ in $\Theta(\log N)$ time.
- **Preconditions:**
  - Array $nums$ is sorted in non-decreasing order (monotonic domain).
  - Array size $0 \le N \le 10^9$; search indices fit in 32-bit signed integers.
- **Postconditions:**
  - `LowerBound` returns unique index $k \in [0, N]$ such that $nums[i] < target$ for all $i < k$, and $nums[i] \ge target$ for all $i \ge k$.
  - Exact count of duplicate target is algebraically evaluated as $\text{UpperBound}(nums, target) - \text{LowerBound}(nums, target)$ in $O(\log N)$ total time.
- **Complexity Bounds:**

| Paradigm / Algorithm | Loop Condition | Search Interval | On True / Match | Auxiliary Space | Best Time | Worst Time |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Exact Match** | `while (left <= right)` | $[left, right]$ (Closed) | Early return `mid` | $O(1)$ | $O(1)$ | $O(\log N)$ |
| **Lower Bound ($\ge T$)** | `while (left < right)` | $[left, right)$ (Half-open) | `right = mid` | $O(1)$ | $O(\log N)$ | $O(\log N)$ |
| **Upper Bound ($> T$)** | `while (left < right)` | $[left, right)$ (Half-open) | `right = mid` | $O(1)$ | $O(\log N)$ | $O(\log N)$ |
| **Linear Search** | `for (i = 0..N-1)` | $[0, N-1]$ | Early return `i` | $O(1)$ | $O(1)$ | $O(N)$ |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
               Lower Bound Monotonic Bisection Logic
                                  │
                  [Input: nums[], target, N = Length]
                                  │
                     [Init: left = 0, right = N]
                                  │
                        [left < right?]
                  ┌───────────────┴───────────────┐
                  ▼                               ▼
                 YES                              NO ──► [Return left]
                  │
      [mid = left + (right - left) / 2]
                  │
        [nums[mid] >= target?]
         ┌────────┴────────┐
        YES                NO
         │                 │
    (Candidate is     (Target must lie
     mid or left)      strictly right)
         │                 │
   [right = mid]     [left = mid + 1]
         │                 │
         └────────┬────────┘
                  ▼
           (Next Iteration)
```

```
               Duplicate Frequency via Dual Bisections
                                  │
                  [lower = LowerBound(nums, target)]
                                  │
                  [upper = UpperBound(nums, target)]
                                  │
                     [frequency = upper - lower]
                                  │
                                  ▼
                          [Return frequency]
```

---

#### Dimension 3: Visual ASCII State Transitions

##### Lower Bound vs Upper Bound on Duplicates: `nums = [1, 2, 4, 4, 4, 6, 7]`, `target = 4`
```
Indices:    0    1    2    3    4    5    6
Values:   [ 1,   2,   4,   4,   4,   6,   7 ]
P(x)>=4:  False False True True True True True
                      ▲
                LowerBound = 2 (First True where nums[i] >= 4)

P(x)>4:   False False False False False True True
                                        ▲
                                  UpperBound = 5 (First True where nums[i] > 4)

Target Interval: [LowerBound .. UpperBound - 1] = [2 .. 4]
Occurrences: UpperBound - LowerBound = 5 - 2 = 3 copies of '4'.
```

---

#### Dimension 4: Invariant Preservation Proof

##### Lower Bound Monotonic Convergence Theorem:
For any non-decreasing array $nums$ and target $T$, the algorithm with `while (left < right)` and invariant updates:
- if $nums[mid] \ge T \implies right = mid$
- if $nums[mid] < T \implies left = mid + 1$
terminates in $\lceil \log_2(N + 1) \rceil$ iterations with $left = k$, where $k$ is the smallest index such that $nums[k] \ge T$ (or $N$ if no such element exists).

##### Proof by Induction:
1. **Loop Invariant:**
   At the start of every iteration, the target first boundary index $k$ satisfies:
   $$k \in [left, right]$$
2. **Base Case:**
   Initially, $left = 0, right = N$. Since $0 \le k \le N$, $k$ is guaranteed to lie in $[0, N]$. Invariant holds.
3. **Inductive Step:**
   Let $mid = left + \lfloor (right - left) / 2 \rfloor$. Since $left < right$, we have $left \le mid < right$.
   - **Case 1 ($nums[mid] \ge T$):**
     By monotonicity, for all $j \ge mid$, $nums[j] \ge nums[mid] \ge T$.
     Therefore, the first occurrence $k$ cannot be strictly greater than $mid$. Thus $k \le mid$.
     The algorithm sets $right = mid$. The new interval is $[left, mid]$, which still contains $k$. Invariant is preserved.
     Furthermore, because $mid < right$, the upper bound strictly decreases: $right_{new} < right_{old}$.
   - **Case 2 ($nums[mid] < T$):**
     By monotonicity, for all $j \le mid$, $nums[j] \le nums[mid] < T$.
     Therefore, index $mid$ and all indices to its left cannot satisfy the condition. Thus $k > mid \implies k \ge mid + 1$.
     The algorithm sets $left = mid + 1$. The new interval is $[mid + 1, right]$, which still contains $k$. Invariant is preserved.
     Furthermore, because $mid \ge left$, the lower bound strictly increases: $left_{new} > left_{old}$.
4. **Termination & Correctness:**
   In every iteration, $(right - left)$ strictly decreases by at least 1. The loop must terminate when $left == right$.
   Because $k \in [left, right]$ holds at termination, $left = right = k$. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Edge Case Scenario | Concrete Input | Danger / Failure Mode | Invariant Protection Mechanism |
| :--- | :--- | :--- | :--- |
| **Empty Array ($N = 0$)** | `nums = []`, `target = 5` | Out of bounds / Access violation | $left = 0, right = 0$. Condition `left < right` ($0 < 0$) is immediately false. Returns $left = 0$. |
| **Target Smaller Than All Elements** | `nums = [3, 5, 7]`, `target = 1` | Negative return or index underflow | $nums[mid] \ge 1$ is true at all steps; $right$ collapses down to 0. Returns $left = 0$. |
| **Target Larger Than All Elements** | `nums = [3, 5, 7]`, `target = 9` | Off-by-one clipping at $N-1$ | $nums[mid] < 9$ is true at all steps; $left$ advances to $N = 3$. Returns $3$ (correct insert position). |
| **Two-Element Search Space ($N = 2$)** | `nums = [1, 3]`, `target = 3` | Infinite loop if `mid` rounds incorrectly | Integer division `0 + (1 - 0) / 2 = 0`. $nums[0] < 3 \to left = 1$. Next step $left = 1, right = 1 \to$ halts cleanly. |
| **All Elements Identical** | `nums = [2, 2, 2, 2]`, `target = 2` | Overshooting or landing in middle | LowerBound contracts $right$ aggressively, isolating index 0. UpperBound advances $left$, isolating index 4. |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

---

### Problem 1: LeetCode 704 — Binary Search (Easy)

> Given an array of integers `nums` which is sorted in ascending order, and an integer `target`, write a function to search `target` in `nums`. If `target` exists, then return its index. Otherwise, return `-1`. You must write an algorithm with $O(\log n)$ runtime complexity.

#### Visual Step-by-Step Trace:
`nums = [-1, 0, 3, 5, 9, 12]`, `target = 9`

```
Iteration 1:
 left = 0, right = 5
 mid = 0 + (5 - 0) / 2 = 2
 nums[mid] = nums[2] = 3
 3 < 9 (target) -> target is to the right.
 left = mid + 1 = 3

Iteration 2:
 left = 3, right = 5
 mid = 3 + (5 - 3) / 2 = 4
 nums[mid] = nums[4] = 9
 9 == 9 (Match found!)
 Return mid = 4.
```

#### Production C# Implementation:
```csharp
public class SolutionBinarySearchExact {
    public int Search(int[] nums, int target) {
        int left = 0;
        int right = nums.Length - 1; // Inclusive bounds [left, right]

        while (left <= right) {
            int mid = left + (right - left) / 2; // Overflow-safe

            if (nums[mid] == target) {
                return mid; // Target found
            }
            if (nums[mid] < target) {
                left = mid + 1; // Target lies in right half
            } else {
                right = mid - 1; // Target lies in left half
            }
        }

        return -1; // Target does not exist in array
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(\log N)$ — with each step, the search window halves ($N, N/2, N/4, \dots, 1$).
- **Space Complexity:** $O(1)$ — only three scalar pointers (`left`, `right`, `mid`).

---

### Problem 2: LeetCode 35 — Search Insert Position (Easy)

> Given a sorted array of distinct integers and a target value, return the index if the target is found. If not, return the index where it would be if it were inserted in order.
> You must write an algorithm with $O(\log n)$ runtime complexity.

#### Deep Insight:
This problem is not asking for exact match — it is asking for the **Lower Bound**:
> *"Find the first index $i$ such that $nums[i] \ge \text{target}$."*

If all elements are smaller than `target`, it should be inserted at the very end (`index = nums.Length`).

#### Visual Step-by-Step Trace:
`nums = [1, 3, 5, 6]`, `target = 2`

```
Target condition: nums[i] >= 2
nums:              [   1,       3,       5,       6   ]
nums[i] >= 2:        False    True     True     True
                               ▲
                      Desired insertion index = 1

Initialization: left = 0, right = 4  (half-open [0, 4))

Iteration 1:
 left = 0, right = 4
 mid = 0 + (4 - 0) / 2 = 2
 nums[2] = 5 >= 2 (True) -> right = mid = 2

Iteration 2:
 left = 0, right = 2
 mid = 0 + (2 - 0) / 2 = 1
 nums[1] = 3 >= 2 (True) -> right = mid = 1

Iteration 3:
 left = 0, right = 1
 mid = 0 + (1 - 0) / 2 = 0
 nums[0] = 1 >= 2 (False) -> left = mid + 1 = 1

Loop terminates: left == right == 1.
Return 1. (Correct!)
```

#### Production C# Implementation:
```csharp
public class SolutionSearchInsert {
    public int SearchInsert(int[] nums, int target) {
        int left = 0;
        int right = nums.Length; // Half-open range [0, nums.Length)

        // Invariant: The answer is always in [left, right]
        while (left < right) {
            int mid = left + (right - left) / 2;

            if (nums[mid] >= target) {
                right = mid; // First True could be at mid or to the left
            } else {
                left = mid + 1; // mid is strictly False, discard it
            }
        }

        // Upon termination, left == right, which is the index of the first True
        return left;
    }
}
```

#### Complexity:
- **Time Complexity:** $O(\log N)$ — logarithmic halving.
- **Space Complexity:** $O(1)$ — zero auxiliary memory.

---

### Problem 3: LeetCode 34 — Find First and Last Position of Element in Sorted Array (Medium)

> Given an array of integers `nums` sorted in non-decreasing order, find the starting and ending position of a given `target` value.
> If `target` is not found in the array, return `[-1, -1]`.
> You must write an algorithm with $O(\log n)$ runtime complexity.

#### The Dual Boundary Model:
```
nums = [ 5,  7,  7,  8,  8,  10 ],  target = 8
Indices: 0   1   2   3   4   5

1. First Position of 8:
   First index where nums[i] >= 8  -> returns Index 3

2. Last Position of 8:
   Equivalent to: (First index where nums[i] >= 9) - 1
   First index where nums[i] >= 9  -> returns Index 5
   Index 5 - 1 = Index 4.
```

Instead of writing two completely different, messy binary search functions with opposing boundary conditions, we can solve this with **one single clean helper function: `LowerBound(int[] nums, int target)`**!

$$\text{FirstPosition} = \text{LowerBound}(nums, target)$$
$$\text{LastPosition} = \text{LowerBound}(nums, target + 1) - 1$$

#### Visual Step-by-Step Trace:
`nums = [5, 7, 7, 8, 8, 10]`, `target = 8`

1. Call `first = LowerBound(nums, 8)`:
   - Condition: `nums[i] >= 8`
   - Returns index `3`.
   - Validate: Is `3 < nums.Length` and `nums[3] == 8`? **Yes**.
2. Call `last = LowerBound(nums, 9) - 1`:
   - Condition: `nums[i] >= 9`
   - Returns index `5`.
   - `last = 5 - 1 = 4`.
3. Return `[3, 4]`. Correct!

#### What if the target doesn't exist?
`nums = [5, 7, 7, 8, 8, 10]`, `target = 6`
- `first = LowerBound(nums, 6)`: first element $\ge 6$ is index `1` (`nums[1] = 7`).
- Validation check: `nums[first] == target` $\implies 7 == 6$ is **False**.
- We instantly return `[-1, -1]`.

#### Production C# Implementation:
```csharp
public class SolutionFirstAndLastPosition {
    public int[] SearchRange(int[] nums, int target) {
        int first = FindFirstGreaterOrEqual(nums, target);

        // Verification: Does target even exist in the array?
        if (first == nums.Length || nums[first] != target) {
            return new int[] { -1, -1 };
        }

        // Last position of target is one spot before the first element >= (target + 1)
        int last = FindFirstGreaterOrEqual(nums, target + 1) - 1;

        return new int[] { first, last };
    }

    // Canonical Lower Bound: First index where nums[i] >= target
    private int FindFirstGreaterOrEqual(int[] nums, int target) {
        int left = 0;
        int right = nums.Length; // Half-open [left, right)

        while (left < right) {
            int mid = left + (right - left) / 2;
            if (nums[mid] >= target) {
                right = mid; // Candidate found, try to find an earlier one
            } else {
                left = mid + 1; // Too small, must search right
            }
        }

        return left;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $2 \times O(\log N) = O(\log N)$ — two binary search passes.
- **Space Complexity:** $O(1)$ — constant memory.

---

## 3. 🏋️ PRACTICE: Your Daily Challenges

Solidify your boundary invariants on these selected LeetCode challenges:

### Problem 1 (Warmup): LeetCode 704 — Binary Search (Easy)
- **Goal:** Implement the exact match `while (left <= right)` template without looking at notes.
- **Target Complexity:** $O(\log N)$ time, $O(1)$ space.

### Problem 2 (Boundary Master): LeetCode 35 — Search Insert Position (Easy)
- **Goal:** Implement the lower-bound `while (left < right)` template.
- **Target Complexity:** $O(\log N)$ time, $O(1)$ space.

### Problem 3 (Dual Boundary): LeetCode 34 — Find First and Last Position of Element in Sorted Array (Medium)
- **Goal:** Reuse a single `LowerBound` function to find both start and end boundaries.
- **Target Complexity:** $O(\log N)$ time, $O(1)$ space.

### Bonus / Extension Challenge: LeetCode 278 — First Bad Version (Easy)
- **Goal:** Given an API `bool IsBadVersion(int version)`, find the first bad version using the minimum number of API calls.
- **Hint:** This is pure First True boundary search. Set `left = 1, right = n`.

---

## 4. 🔗 CONNECT: The Pattern Decision Bridge

Notice how binary search relates to array structures and sets up the rest of Week 4:

```
┌────────────────────────────────────────────────────────────────────────┐
│                        Binary Search Topography                        │
└────────────────────────────────────────────────────────────────────────┘
                 │
                 ├─► Target value in strictly sorted array ──────► Exact Match (left <= right)
                 │                                                 [LC 704]
                 │
                 ├─► First element satisfying predicate P(x) ────► Lower Bound (left < right)
                 │                                                 [LC 35, LC 34]
                 │
                 ├─► Inflection point / Pivot in shifted array ──► Rotated Binary Search (Day 23)
                 │                                                 [LC 153, LC 33]
                 │
                 └─► Minimize maximum capacity / Feasibility ────► Binary Search on Answer (Day 24)
                                                                   [LC 875, LC 1011, LC 410]
```

### Preview for Day 23: When the Array is NOT Fully Sorted
What happens when a sorted array is shifted, like `[4, 5, 6, 7, 0, 1, 2]`? The global monotonicity is broken!
Tomorrow in **Day 23**, we will discover that even when rotated, **at least one half of the array is ALWAYS strictly sorted**. We will learn how to identify the sorted half and route our search to achieve $O(\log N)$ in rotated arrays and peak finding.

---

## 5. 🎯 Day 22 Checkpoint Questions

Before moving on, verify your mastery by answering these 4 invariant questions:

1. **The Midpoint Bias:** In lower bound binary search, `mid = left + (right - left) / 2` integer division rounds down (biases toward `left`). Why is this rounding direction critical when `right = left + 1` to prevent an infinite loop when `left = mid + 1`?
2. **The Out-of-Bounds Meaning:** In `LowerBound(int[] nums, int target)` with range `[0, nums.Length)`, what does it mean if the function returns `nums.Length`?
3. **Upper Bound via Lower Bound:** Explain how you can find the index of the *last element $\le \text{target}$* using only a standard `LowerBound(nums, target + 1)` function.
4. **Boundary Contraction Invariant:** In the `while (left < right)` pattern, why must the True condition set `right = mid` while the False condition sets `left = mid + 1`? What would happen if the False branch set `left = mid`?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 022 (Week 04)` |
| **Title** | Week 4 — Day 22: Binary Search Invariants and Boundary Formulations |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 04 Advanced Binary Search Intervals |
| **Direct Prerequisite** | [day-021-milestone-mock-interview](../week-03-string-fundamentals-classic-string/day-021-milestone-mock-interview.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for the core algorithm/container structures implemented above.
- **Prerequisite Math & Syntax Refresher:** Discrete monotonicity ($P(x) \implies P(x+1)$), halving recurrence $T(n) = T(\lceil n/2 \rceil) + O(1) = \Theta(\log n)$, overflow-safe midpoint `lo + ((hi - lo) >> 1)`, and interval order algebra.
- **In Scope:** Boundary-formulation binary search, rotated/bitonic search, binary search on answer space, interval merging, and sweep-line event sorting.
- **Out of Scope:** Fractional cascading, dynamic interval trees (Phase 4), and continuous root-finding numerical analysis.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** first/last index satisfying monotone predicate $P$ or merged disjoint interval set; **Interface:** `LowerBound`, `UpperBound`, `MergeIntervals`, `SweepEvents`; **Representation:** sorted array or `(coord, delta)` event array; **Implementation:** half-open `[lo, hi)` or closed `[lo, hi]` invariant loop.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: input sorted (or predicate $P$ monotone on `[lo, hi]`); intervals satisfy `start <= end`. Edge inputs: empty range, target smaller than min / larger than max, all-duplicate targets, touching intervals `[1,2]` & `[2,3]`, `int.MaxValue` bounds.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; for binary search on answer space $[L, R]$, total time is $O(F(n) \cdot \log(R - L))$ where $F(n)$ is the feasibility check cost — clearly distinguish $\log(R - L)$ bit-length factor from $n$.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Sorted array of $n = 9$ with duplicates searching lower/upper bound, or 5 overlapping intervals sorted by start time. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty input, single element, target absent, `lo + hi` exceeding `int.MaxValue`, and coincident sweep-line start/end events at identical timestamps. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | All-duplicate rotated array (`[2, 2, 2, 0, 2, 2]`) degrading rotated search to $O(N)$, and wrong tie-breaking order in sweep-line events (processing start before end vs end before start). | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Search-space invariant (`P(lo - 1) == false` and `P(hi) == true` throughout `[lo, hi)`) and strict progress (`hi - lo` strictly decreases every iteration to prevent infinite loops).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.BinarySearch`, `System.MemoryExtensions.BinarySearch`, `List<T>.BinarySearch`, `Array.Sort`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (`BinarySearch`)
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs` (`InternalBinarySearch`)
- **Runtime Guarantees, Optimizations & Limitations:** BCL `Array.BinarySearch` returns the bitwise complement (`~index`) of the insertion point when absent, and does **not** guarantee returning the first occurrence when duplicates exist (unlike C++ `std::lower_bound`).

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform sorted keys, heavy duplicate clusters, and miss-heavy queries (absent keys). |
| **Scaling Sizes (`n`)** | $n \in \{10^3, 10^5, 10^7\}$ with $10^5$ queries per benchmark iteration. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Evaluate branchless binary search (`lo += (arr[mid] < target) ? step : 0`) to eliminate CPU branch mispredictions on random queries, and use Eytzinger layout for cache-friendly static search.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
