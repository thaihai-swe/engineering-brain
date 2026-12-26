---
title: "Week 3 — Day 21: Milestone Assessment & Mock Interview Simulation"
---

Welcome to Day 21! Today marks the **Milestone Assessment for Weeks 1–3**.

Over the last 20 days, you have systematically built an unshakeable foundation in:
- **Array Memory, Cache Locality & In-Place Traversals** (Days 1–7)
- **Cumulative Traversal: Prefix Sums & Sliding Windows** (Days 8–14)
- **String Memory Internals, Palindromes & Lexicographical Ordering** (Days 15–20)

Today, we transition from *learning* to *execution*. In this assessment, you will simulate a **strict 45-minute Big Tech coding round** with candidate-interviewer dialogue, real-time code drafting, manual dry-running, and a 20-point evaluation rubric.

---

## 1. 🧠 TEACH: The Big Tech 45-Minute Interview Protocol

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* Day 21 is the **Phase 1 Milestone Assessment & Mock Interview Simulation**, conducting a rigorous 90-minute timed technical interview simulation.
  - *Core Invariants:* Five-Phase Interview Protocol: 1. Exploration & Clarification; 2. Invariant Formulation; 3. Production C# Code; 4. Dry-Run Verification; 5. Big-O Complexity Derivation.
  - *Misconception Check:* Solving the problem is only 50% of the interview score. Communication clarity, invariant articulation, defensive coding, and proactive dry-running make the difference between "Hire" and "Strong Hire".
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates anxiety, silent coding habits, and unverified edge-case bugs under intense time pressure.
  - *Complexity Advantage:* Produces production-grade optimal solutions ($O(N)$ time, $O(1)$ space) while demonstrating senior engineering maturity.
- **3. WHEN:**
  - *When to Choose / Signal Words:* Milestone capstone assessment; testing interview readiness on benchmark Hard problems (LeetCode 76, LeetCode 42).
  - *When to Avoid / Failure Modes:* Do not rush to code before stating the core invariant and confirming complexity targets with the interviewer.
- **4. WHERE:**
  - *Physical CLR Memory:* Zero-allocation algorithms, cache line friendliness, reference loitering prevention, and safe boundary guards.
  - *Production Systems:* Real-world engineering trade-off evaluations (memory footprint vs. latency vs. code simplicity).
- **5. WHO:**
  - *Spoken Script:* "In Big Tech technical screens, I execute a structured five-step protocol: I clarify constraints and edge cases, formulate the mathematical invariant out loud, implement clean idiomatic C# with defensive guards, dry-run with an example, and formally derive time and space complexity."
  - *Interviewer Evaluation Lens:* Evaluates candidate against the 4 Senior Hire signals: Invariant Discovery (25%), Algorithmic Optimality (25%), Production Code Quality (25%), and Edge-Case Tracing (25%).
- **6. HOW:**
  - *Cost Model:* 45 minutes per problem (LC 76 Minimum Window Substring, LC 42 Trapping Rain Water).
  - *State Transition Trace:* `Understand -> Formulate Invariant -> Implement -> Trace Edge Cases -> Derive Complexity`.


### 1.1 Physical Mental Model: The Phase 1 Dual Capstone (The Terrain Reservoir & The Deficit Cart)

Phase 1 Milestone tests two pinnacle linear algorithms synthesizing all array and string pointer invariants:

```
       ======================================================================
         PHYSICAL ANALOGY A: THE CALIPER WATER RESERVOIR (LC 42)
       ======================================================================

       Mountain Peaks:
       leftMax = 2                                           rightMax = 3
       +----+                                                +----+
       |    | ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ ~  |    |
       |    |         +----+  ~ ~ ~  +----+                  |    |
       +----+         |    |         |    |                  +----+
       left                                                  right
       
       THE BOTTLENECK LAW:
       leftMax < rightMax guarantees the left wall is the binding bottleneck!
       Water at 'left' can never rise higher than leftMax, regardless of hidden
       interior peaks. Advance inward with zero risk: left++!
```

```
       ======================================================================
         PHYSICAL ANALOGY B: THE DEFICIT GROCERY CART (LC 76)
       ======================================================================

       Shopping List (Target): [ 'A': 1, 'B': 1, 'C': 1 ]
       
       PHASE 1: STRETCH HEAD (right++)
       Toss letters into cart until all items on checklist are satisfied:
       Cart: [ 'A', 'D', 'O', 'B', 'E', 'C' ]  ===> Checklist COMPLETE!
       
       PHASE 2: SQUEEZE TAIL (left++)
       Suck all air out of window from the left:
       - Drop 'A'? NO! Breaks checklist!
       - Stop here! Record minimum window length: 6!
       - Now drop 'A' intentionally to search for a tighter window down the road!
```

---

In interviews at Google, Meta, Amazon, and Microsoft, your score is **not** determined solely by passing test cases. Interviewers evaluate five distinct competencies:

```
┌───────────────────────────────────────────────────────────────────────────────┐
│                           45-Minute Interview Clock                           │
└───────────────────────────────────────────────────────────────────────────────┘
  00:00 - 05:00 │ Phase 1: Clarification, constraints, input bounds, edge cases
  05:00 - 12:00 │ Phase 2: Brute force -> Bottleneck -> Optimal Invariant proposal
  12:00 - 28:00 │ Phase 3: Clean, idiomatic, defensive implementation
  28:00 - 38:00 │ Phase 4: Structured manual dry-run with test case table
  38:00 - 43:00 │ Phase 5: Rigorous Time and Auxiliary Space complexity analysis
  43:00 - 45:00 │ Phase 6: Follow-up scaling considerations & wrap-up
```

### The Senior / Staff Differentiating Statement
When given a contiguous subarray problem:
> *"Before writing code, I want to clarify: **Can the array contain negative numbers?**
> If all numbers are non-negative, I can achieve $O(N)$ time and **$O(1)$ space** using a Variable Sliding Window.
> If the array contains negative numbers, sliding window monotonicity collapses, and I must use **Prefix Sum + Hash Map** which takes $O(N)$ time and **$O(N)$ space**."*

Stating this in the first 2 minutes immediately demonstrates pattern mastery.

---

### 1.2 ⚙️ Core Operations Deep-Dive: Phase 1 Part 1 Milestone Assessment: Window & Pointer Synthesis

#### Dimension 1: Operation Contract & Big-O Bounds

##### Core Milestone Primitives (`TwoSumSorted`, `SubarraySumEqualsK`, `MinWindowSubstring`)
- **Signatures:**
  - `public int[] TwoSum(int[] numbers, int target)`: Inward opposite-ends convergence in $\Theta(N)$ time and $O(1)$ space.
  - `public int SubarraySum(int[] nums, int k)`: Prefix-hash algebraic complement accumulation supporting negative values in $\Theta(N)$ time and $O(N)$ space.
  - `public string MinWindow(string s, string t)`: Deficit-driven variable sliding window in $\Theta(|s| + |t|)$ time and $O(|\Sigma|)$ space.
- **Preconditions:**
  - Array/string inputs conform to specified constraints (e.g. sorted vs unsorted, non-negative vs arbitrary integers).
  - Target values fit within 32-bit signed integer limits.
- **Postconditions:**
  - Evaluates global optimum without recursive stack explosion or Gen 0 heap allocation thrash.
  - Complete coverage of edge boundaries (empty inputs, duplicate targets, zero lengths).
- **Complexity Bounds:**

| Fundamental Milestone Pattern | Time Complexity | Auxiliary Space | Monotonicity Required? | Key State Tracker |
| :--- | :--- | :--- | :--- | :--- |
| **Opposite-Ends Pointers (Two Sum II)** | **$\Theta(N)$** | **$O(1)$** | **Yes** (Array sorted) | Inward converging $L, R$ |
| **Prefix Sum + Hash Map (LC 560)** | **$\Theta(N)$** | **$O(N)$** | **No** (Handles negatives) | Running sum + Hash table |
| **Deficit Sliding Window (LC 76)** | **$\Theta(|s| + |t|)$** | **$O(1)$ (128 ints)** | Yes (Deficit monotonicity) | Scalar `missing` + `need[128]` |
| **Monotonic Stack Reduction** | **$\Theta(N)$** | **$O(|\Sigma|)$** | Monotonic ordering | Top-of-stack comparator |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
              Phase 1 Milestone Pattern Synthesis Tree
                                  │
                 [Input: Array or String Sequence]
                                  │
         ┌────────────────────────┼────────────────────────┐
         ▼                        ▼                        ▼
  [Pair Matching]         [Contiguous Subarray]       [Subsequence / String]
         │                        │                        │
  [Array Sorted?]         [Negatives Present?]        [In-Place or Ordered?]
   ┌─────┴─────┐            ┌─────┴─────┐              ┌─────┴─────┐
   ▼           ▼            ▼           ▼              ▼           ▼
  YES          NO          YES          NO          In-Place    Ordered Stack
   │           │            │           │              │           │
[Opposite   [Hash Map   [Prefix Sum  [Sliding       [Reader/    [Monotonic
  Ends:      Lookup:     + Hash Map:  Window:        Writer      Stack:
  O(1) sp]   O(N) sp]    O(N) sp]     O(1) sp]       Pointers]   Greedy Opt]
```

---

#### Dimension 3: Visual ASCII State Transitions

##### Complete Big Tech Interview Trace: Minimum Window Substring (`s = "ADOBECODEBANC"`, `t = "ABC"`)
```
Target Multiset: [A:1, B:1, C:1], missing = 3

R=0 ('A'): need['A'] 1 -> 0, missing: 3 -> 2. Window: [A]
R=1 ('D'): need['D'] 0 -> -1. (Non-target)
R=2 ('O'): need['O'] 0 -> -1. (Non-target)
R=3 ('B'): need['B'] 1 -> 0, missing: 2 -> 1. Window: [A...B]
R=4 ('E'): need['E'] 0 -> -1. (Non-target)
R=5 ('C'): need['C'] 1 -> 0, missing: 1 -> 0. ──► VALID WINDOW! [A D O B E C] len = 6
  Contract L:
  L=0 ('A'): need['A'] == 0 (strictly required!).
  Save candidate: "ADOBECODEBANC"[0..5] = "ADOBEC" (len 6).
  Drop 'A': need['A'] 0 -> 1, missing: 0 -> 1, L=1. (Now invalid).

... R expands to 10 ('B'), 11 ('A'), 12 ('C') ...
L contracts past excess chars to isolate minimal window: "BANC" (len 4).
Final Global Minimum: "BANC".
```

---

#### Dimension 4: Invariant Preservation Proof

##### Unified Architectural Correctness:
1. **Opposite-Ends Pruning Correctness:**
   - At each step where $nums[L] + nums[R] < target$, the entire column $\{ (L, j) \mid j \le R \}$ is strictly less than $target$ due to array sorting ($nums[j] \le nums[R]$).
   - Hence, advancing $L \to L + 1$ safely discards $R - L$ suboptimal pairs without missing a solution.
2. **Prefix Sum Subarray Equation:**
   - Any contiguous subarray $nums[i \dots j]$ satisfies $\sum_{m=i}^j nums[m] = P[j] - P[i-1]$.
   - Setting $P[j] - P[i-1] = K \iff P[i-1] = P[j] - K$.
   - By querying the prefix hash table for count of $P[j] - K$, every valid subarray ending strictly at $j$ is accumulated in $O(1)$ time, totaling $O(N)$ across the array.
3. **Deficit Window Invariant:**
   - Invariant: `missing == 0` if and only if for all characters $c \in t$, $\text{freq}_W(c) \ge \text{freq}_t(c)$.
   - Because `missing` only decrements when $need[c] > 0$ and increments when $need[c] \ge 0$, negative values of $need[c]$ absorb excess characters harmlessly. Completeness is preserved. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Edge Case Scenario | Concrete Input | Danger / Failure Mode | Invariant Protection Mechanism |
| :--- | :--- | :--- | :--- |
| **No Valid Solution (Two Sum II)** | `numbers = [1, 2]`, $target = 10$ | Infinite loop or out of bounds | Loop condition `while (left < right)` terminates safely; returns empty array. |
| **Empty String Target (LC 76)** | `s = "a"`, `t = ""` | Division by zero or instant return | Pre-check `if (t.Length == 0) return ""` handles immediately. |
| **$t$ Longer Than $s$ (LC 76)** | `s = "a"`, `t = "aa"` | Impossible match traversal | Pre-check `if (s.Length < t.Length) return ""` eliminates pointless scan. |
| **Prefix Sum with $K = 0$** | `nums = [0, 0, 0]`, $k = 0$ | Zero prefix collisions | Map records multiple identical prefix occurrences; correctly evaluates $\frac{3 \times 4}{2} = 6$ subarrays. |
| **All Negative Input (LC 560)** | `nums = [-1, -1, 1]`, $k = 0$ | Non-monotonic prefix jumps | Hash map makes no monotonicity assumptions; correctly pairs prefix $P[0]=-1$ with $P[2]=-1$ to find `[-1, 1]`. |

---

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

#### Synthesis Drill: Phase 1 Milestone Synthesis (Arrays & Strings)
- **Signal Recognition in ≤ 5s:**
  - "Sorted array + pair target" $\implies$ Two Pointers opposite ends.
  - "Contiguous subarray with at most K distinct" $\implies$ Sliding Window.
  - "Number of subarrays summing to K" $\implies$ Prefix Sum + `Dictionary<int, int>`.
  - "Continuous maximum sum" $\implies$ Kadane's single-pass accumulator.


## 2. 🎬 DEMONSTRATE: The Mock Interview Simulation

---

### Interview Track 1 (20 Minutes): Two Sum II (LeetCode 167)

#### The Problem:
> Given a **1-indexed** array of integers `numbers` that is already **sorted in non-decreasing order**, find two numbers such that they add up to a specific `target` number. Return the indices added by one. Constraint: $O(1)$ extra memory.

#### Candidate-Interviewer Walkthrough Script:

**Candidate:** *"Let me verify the constraints: The array is already sorted in non-decreasing order. Is it guaranteed that exactly one valid solution exists, or could there be none?"*
**Interviewer:** *"Exactly one solution is guaranteed. You cannot use the same element twice."*

**Candidate:** *"Understood. A brute-force nested loop would compare all pairs in $O(N^2)$ time. A Hash Map achieves $O(N)$ time but uses $O(N)$ auxiliary space, violating our $O(1)$ constraint.*
*Because the array is sorted, we have **monotonicity**. I will place two pointers at opposite ends: `left = 0` and `right = numbers.Length - 1`.*
- *If `numbers[left] + numbers[right] < target`, the sum is too small. Because `numbers[right]` is the largest available element, `numbers[left]` cannot pair with any element to reach `target`. We safely eliminate it via `left++`.*
- *If `numbers[left] + numbers[right] > target`, the sum is too large. By the symmetric invariant, we eliminate `numbers[right]` via `right--`.*
- *When the sum matches, we return `[left + 1, right + 1]` in 1-based indexing.*
*This reduces the 2D search space from $O(N^2)$ to $O(N)$ time and $O(1)$ space."*

**Interviewer:** *"Sounds great. Please write the code."*

#### Production Implementation:
```csharp
public class SolutionTwoSumII {
    public int[] TwoSum(int[] numbers, int target) {
        int left = 0;
        int right = numbers.Length - 1;

        while (left < right) {
            int currentSum = numbers[left] + numbers[right];

            if (currentSum == target) {
                return new int[] { left + 1, right + 1 };
            } else if (currentSum < target) {
                left++;
            } else {
                right--;
            }
        }

        return Array.Empty<int>();
    }
}
```

#### Manual Dry-Run Trace:
`numbers = [2, 7, 11, 15]`, `target = 9`

| Step | `left` | `right` | `numbers[left]` | `numbers[right]` | `currentSum` | Comparison vs `target` | Action |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| Initial | 0 | 3 | 2 | 15 | 17 | $17 > 9$ | `right--` $\to 2$ |
| 1 | 0 | 2 | 2 | 11 | 13 | $13 > 9$ | `right--` $\to 1$ |
| 2 | 0 | 1 | 2 | 7 | 9 | $9 == 9$ | **Match! Return [1, 2]** |

---

### Interview Track 2 (25 Minutes): Subarray Sum Equals K (LeetCode 560)

#### The Problem:
> Given an array of integers `nums` and an integer `k`, return the total number of continuous subarrays whose sum equals `k`.

#### Candidate-Interviewer Walkthrough Script:

**Candidate:** *"Can the array contain negative numbers?"*
**Interviewer:** *"Yes, `nums[i]` can be negative, positive, or zero."*

**Candidate:** *"Because numbers can be negative, a sliding window is invalid. Adding an element may decrease the sum, and shrinking may increase it.*
*Instead, I will express the subarray sum from index $i$ to $j$ in terms of cumulative prefix sums:*
$$\sum_{m=i}^{j} \text{nums}[m] = P[j] - P[i - 1] = K \implies P[i - 1] = P[j] - K$$
*As I iterate through the array maintaining running sum $P[j]$, I look backward into a Hash Map to see how many previous prefix sums equaled $(P[j] - K)$.*
*Base Case: I must initialize `map[0] = 1` because an empty prefix before index 0 has a sum of 0. If $P[j] == K$, the subarray `nums[0 .. j]` is valid.*
*Time complexity: $O(N)$ with a single pass. Space complexity: $O(N)$ to store up to $N+1$ prefix sums."*

**Interviewer:** *"Excellent derivation. Go ahead and implement it."*

#### Production Implementation:
```csharp
public class SolutionSubarraySumEqualsKAssessment {
    public int SubarraySum(int[] nums, int k) {
        int count = 0;
        int runningSum = 0;

        // Key: prefix sum, Value: frequency of occurrence
        var prefixFreq = new Dictionary<int, int>();
        prefixFreq[0] = 1; // Base case for subarrays starting at index 0

        for (int i = 0; i < nums.Length; i++) {
            runningSum += nums[i];

            // If (runningSum - k) has occurred before, add its frequency
            int complement = runningSum - k;
            if (prefixFreq.TryGetValue(complement, out int freq)) {
                count += freq;
            }

            // Record current runningSum in map
            if (prefixFreq.TryGetValue(runningSum, out int currentCount)) {
                prefixFreq[runningSum] = currentCount + 1;
            } else {
                prefixFreq[runningSum] = 1;
            }
        }

        return count;
    }
}
```

#### Manual Dry-Run Trace:
`nums = [1, -1, 1, 1, 1]`, `k = 2`

| $i$ | `nums[i]` | `runningSum` | `complement = runningSum - 2` | `prefixFreq.ContainsKey(complement)` | `count` updated | `prefixFreq` state after step |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| Start | - | 0 | - | - | 0 | `{ 0: 1 }` |
| 0 | 1 | 1 | -1 | No | 0 | `{ 0:1, 1:1 }` |
| 1 | -1 | 0 | -2 | No | 0 | `{ 0:2, 1:1 }` |
| 2 | 1 | 1 | -1 | No | 0 | `{ 0:2, 1:2 }` |
| 3 | 1 | 2 | 0 | **YES! (freq = 2)** | $0 + 2 = \mathbf{2}$ | `{ 0:2, 1:2, 2:1 }` |
| 4 | 1 | 3 | 1 | **YES! (freq = 2)** | $2 + 2 = \mathbf{4}$ | `{ 0:2, 1:2, 2:1, 3:1 }` |

**Final Result: 4 valid subarrays.** Correct!

---

## 3. 📊 Self-Grading Evaluation Rubric (20 Points Total)

Score your performance honestly across these 5 categories:

| Category | Criteria (4 Points Each) | Points Earned |
| :--- | :--- | :---: |
| **1. Clarification & Edge Cases** | Asked about negatives, bounds, duplicates, empty array, single element before coding. | `/4` |
| **2. Invariant & Architecture** | Stated brute force, identified bottleneck, stated mathematical invariant before code. | `/4` |
| **3. Implementation Quality** | Idiomatic C#, zero syntax errors, descriptive variable names, defensive guards. | `/4` |
| **4. Manual Verification** | Traced concrete example step-by-step with a table before claiming completion. | `/4` |
| **5. Complexity & Trade-Offs** | Stated exact $O(N)$ time and $O(1)$ or $O(N)$ space with clear rationale. | `/4` |
| **TOTAL SCORE** | **Target: $\ge 16/20$ for Big Tech Interview Readiness** | **`/20`** |

### Benchmark Standards:
- **18–20 Points:** **Strong Hire** (Google L5 / Meta E5 caliber). Complete autonomy, zero prompting required.
- **15–17 Points:** **Hire** (L4 / E4 caliber). Solid algorithm, minor edge case prompting.
- **12–14 Points:** **Lean Hire** (L3 entry level). Correct intuition, but needed hints on invariants or base cases.
- **< 12 Points:** **Needs Review**. Repeat target daily drills before proceeding.

---

## 4. 🔗 CONNECT: Weeks 1–3 Complete Retrospective

### What You Have Mastered:
```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        MASTER TRAVERSAL & STRING PORTFOLIO                             │
└────────────────────────────────────────────────────────────────────────────────────────┘
  Array Foundations:
    • Memory address arithmetic: Addr(i) = Base + i * Size
    • L1/L2/L3 cache line spatial locality (row-major sequential iteration)
    • In-place pointer swaps, 3-step reversals (A^R B^R)^R = BA
    • Fast & Slow reader/writer pointer overwriting

  Range Calculations & Windows:
    • 1D Prefix Sum with (N+1) dummy zero: P[R+1] - P[L]
    • 2D Matrix Prefix Sum via Inclusion-Exclusion: +BR - TR - BL + TL
    • Prefix Sum + Hash Map (Two Sum on cumulative prefixes)
    • Fixed Window (K) incremental delta updates
    • Variable Window (Accordion) expansion & contraction
    • Frequency Map Windows with O(1) match counters & deficit vectors

  String Architecture:
    • Heap allocation mechanics, immutability, GC pressure
    • StringBuilder amortized geometric doubling
    • In-flight character skipping (zero heap allocations)
    • Outside-In verification vs Inside-Out center expansion (2N - 1 centers)
    • Multi-pointer waiting list bucket dispatch (O(|S| + Sum L))
    • Custom concatenation sorting comparator: (B + A).CompareTo(A + B)
```

---

## 5. 🎯 Looking Ahead: WEEKS 4–5 (Advanced Arrays, Binary Search & Matrices)

You have successfully completed the foundational phase of your DSA mastery!

In **Week 4**, we graduate to **Advanced Search & Multi-Dimensional Techniques**:
- **Binary Search on Arrays:** Search space reduction, lower/upper bounds, rotated sorted arrays, peak finding.
- **Advanced Two Pointers & Windows:** 3Sum, 4Sum, Trapping Rain Water, Minimum Window Substring scale-up.
- **Array Intervals:** Merge Intervals, Insert Intervals, Non-Overlapping Intervals, Meeting Rooms.
- **Matrix Traversals:** Spiral Matrix, In-Place Matrix Rotation, Search in 2D Matrix.

---

## 6. 🎯 Day 21 Checkpoint Questions

1. **The Diagnostic Test:** When presented with a subarray problem, what is the single most critical clarifying question you must ask the interviewer, and how does the answer dictate your choice between Sliding Window and Prefix Sum?
2. **The Base Case Invariant:** In `Subarray Sum Equals K`, why does omitting `prefixFreq[0] = 1` cause the algorithm to fail on any valid subarray that begins at index 0?
3. **Complexity Precision:** In LeetCode 179 (Largest Number), why is the time complexity $O(N \log N \cdot L)$ rather than just $O(N \log N)$?

Congratulations on completing **Weeks 1–3**! Share your self-grading score and let me know when you're ready to proceed to **Week 4 (Advanced Arrays & Binary Search)**!

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 021 (Week 03)` |
| **Title** | Week 3 — Day 21: Milestone Assessment & Mock Interview Simulation |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 03 String Fundamentals Classic String |
| **Direct Prerequisite** | [day-020-master-review-pattern-cross-mapping-integration](day-020-master-review-pattern-cross-mapping-integration.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, synthesize cross-pattern selection rules, verify invariants under combined constraints, and profile end-to-end tradeoffs.
- **Prerequisite Math & Syntax Refresher:** UTF-16 code units vs Unicode scalar values (`Rune`), polynomial rolling hashes modulo large primes, prefix-function border lengths ($\pi[i]$), and lexicographical order relations.
- **In Scope:** String memory layout, immutability vs mutable buffers, two-pointer/anagram techniques, rolling hash (Rabin-Karp), and linear-time pattern matching (KMP).
- **Out of Scope:** Locale-sensitive Unicode collation (ICU), regex NFA/DFA engine compilation, and suffix automata/trees (covered in Phase 13).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** finite sequence of characters over alphabet $\Sigma$; **Interface:** indexing, slicing, equality, substring search; **Representation:** immutable UTF-16 `System.String` or mutable `char[]`/`Span<char>`; **Implementation:** zero-copy `ReadOnlySpan<char>` slicing and integer-indexed $\pi$/hash tables.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-null text/pattern; clarify empty pattern (`""`) match semantics (matches at index `0`) and case/culture sensitivity (`StringComparison.Ordinal`). Edge inputs: surrogate pairs, empty strings, pattern longer than text.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM over UTF-16 code units (`char`, 2 bytes each); note alphabet-size dependence $O(|\Sigma|)$ where frequency tables are used, and modular arithmetic bit-width (64-bit `ulong` / `UInt128` for collision-resistant rolling hashes).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Text length $n = 12$, pattern length $m = 4$ with partial prefix overlap (e.g., `"ababcababd"` vs `"ababd"`). | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty pattern, pattern longer than text ($m > n$), single-character alphabet (`"aaaaaa"`), and non-ASCII UTF-16 surrogate pairs. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Naive $O(NM)$ matcher on `text = "a"*10000 + "b"`, `pattern = "a"*500 + "b"` (demonstrating why KMP's $\pi$-array or Rabin-Karp is required), plus single-hash birthday collision strings for Rabin-Karp. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** KMP border invariant ($\pi[i]$ is the longest proper prefix of `P[0..i]` that is also a suffix) and rolling-hash congruence invariant.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.String`, `System.ReadOnlySpan<char>`, `System.Text.StringBuilder`, `System.Buffers.SearchValues<char>` (.NET 8+).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/String.cs` & `String.Searching.cs`
  - `src/libraries/System.Private.CoreLib/src/System/SpanHelpers.Char.cs` (SIMD vectorized `IndexOf`)
- **Runtime Guarantees, Optimizations & Limitations:** .NET `string.IndexOf(..., StringComparison.Ordinal)` uses SIMD-accelerated two-way/vectorized search in `SpanHelpers`, outperforming textbook scalar KMP on typical inputs while maintaining bounded worst-case behavior. Always prefer `ReadOnlySpan<char>.Slice` over `string.Substring` to avoid heap allocations.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Natural English text, DNA 4-char alphabet (`ACGT`), and periodic adversarial strings (`"aaaa...ab"`). |
| **Scaling Sizes (`n`)** | Text $n \in \{10^4, 10^6\}$, pattern $m \in \{4, 64, 1024\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Replace `string.Substring` allocations with `ReadOnlySpan<char>`, use `SearchValues<char>` for character-class scans, and apply double-modulo hashing for adversarial Rabin-Karp.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
