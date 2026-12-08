# 📘 MASTER STUDY PLAN: WEEK 4–5 — ADVANCED ARRAY & STRING TECHNIQUES
> **Goal:** Transition from basic sequential traversals into high-yield algorithmic patterns: Binary Search on Answer Space, Sweep-Line & Interval Algebra, In-Place 2D Matrix Symmetries, String Automata & Polynomial Hashing, and Bitwise Array Tricks.
> **Target Track:** Big Tech Interview Prep (C# / .NET CLR Deep Dive)
> **Daily Commitment:** ~90–120 minutes per day (14 Days total: Day 22 to Day 35)

---

## 🧭 The 5W1H Master Pedagogical Framework

Every daily session and data structure in this study plan is mastered across all six dimensions of the **5W1H Framework**:
1. **WHO:**
   - *The Candidate:* Articulating thought processes under pressure through structured 20–30s spoken drills.
   - *The Interviewer:* Evaluating correctness, Big-O optimality, C# idioms, and boundary edge cases.
   - *The CLR Runtime / Hardware:* Memory allocation, GC Gen 0/1/2 behavior, and 64-byte CPU cache line prefetching.
2. **WHAT:**
   - Abstract Data Type (ADT) contract, formal mathematical definition, and core mental model.
   - Structural invariants that must remain true before and after every operation.
   - Misconception check: The 1–3 most common failure traps candidates fall into.
3. **WHEN:**
   - **When to Choose:** Problem pattern triggers and signal words in problem descriptions.
   - **When to Avoid / Failure Modes:** Anti-patterns, worst-case degradations, and when simpler structures suffice.
   - Input constraint boundaries ($N \le 20 \implies 2^N$ bitmask, $N \le 10^5 \implies O(N \log N)$, $N \le 10^9 \implies O(\log N)$).
4. **WHERE:**
   - **Physical Memory:** Managed Heap vs. Call Stack, 64-byte CPU cache lines, LOH threshold ($\ge 85,000$ B), 64-bit object headers.
   - **Production Systems Design:** Real-world system applications (Redis, OS schedulers, database B-tree indexes, LSM-tree storage engines, Git DAGs).
5. **WHY:**
   - Core motivation: What exact algorithmic or systems bottleneck does this structure eliminate?
   - Complexity derivation: Overcoming $\Omega(N)$ or $\Omega(\log N)$ physical limits.
   - Trade-offs: Why this structure beats nearby alternatives under specific constraints.
6. **HOW:**
   - Operations cost model (Best / Average / Worst case).
   - Dual from-scratch implementations (Array-backed vs. Linked-node).
   - State transition traces (`before -> operation -> after -> invariant still true`).
   - The 20–30 second verbal interview drill script.

---

## 📋 Standard 7-Section Daily Study Guide Structure

Every daily study guide file adheres strictly to these seven instructional sections:
1. `🧠 TEACH: Concept, Invariants & Memory Architecture` (5W1H Executive Architecture Blueprint)
2. `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)` *(for data_structure topics)*
3. `🔬 ANALYZE: Mathematical & Systems Complexity` (Proofs, GC pressure, trade-off matrices)
4. `🎬 DEMONSTRATE: Canonical Problem Walkthroughs` (Brute force to optimal progression, visual traces)
5. `🏋️ PRACTICE: Guided Exercises & Problem Set` (2–3 targeted practice problems)
6. `🔗 CONNECT: The Pattern Decision Bridge` (Real-world systems design integration)
7. `🎯 Daily Checkpoint Questions` (Diagnostic questions to test conceptual depth)

---

## 🎙️ The 20–30 Second Interview Spoken Drill Protocol

Every daily module equips the learner with a concise verbal articulation script answering:
> *"What is this structure/algorithm, what invariant does it enforce, and why would you choose it over alternatives?"*

### 🎤 Multi-Topic Synthesis Interview Drills (Week 4–5 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill: Binary Search on Index vs. Binary Search on Answer vs. 2D Matrix Search
- **Binary Search on Index:** Input array is physically sorted. Search space is array indices $[0 \dots N-1]$. Invariant: target index lies within $[lo, hi]$. $O(\log N)$.
- **Binary Search on Answer:** The solution space is monotonically feasible (predicate $P(x)$ transitions `false -> true` or `true -> false`). Search space is the numerical range $[\min\_ans \dots \max\_ans]$. Feasibility function `IsValid(mid)` runs in $O(N)$, yielding $O(N \log(\text{Range}))$. (Signals: *Koko Eating Bananas, Capacity to Ship Packages, Split Array Largest Sum*).
- **2D Sorted Matrix (Staircase / Saddleback Search):** In row-wise and column-wise sorted $M \times N$ matrix, start at Top-Right `(0, N-1)` or Bottom-Left `(M-1, 0)`. Discard an entire row or column in $O(1)$ comparison, achieving $O(M + N)$ without flattening.

#### Two Pointers vs. Sliding Window vs. Monotonic Deque
- **Fixed Window $K$:** Simple running accumulator / hash map window of exact width $K$. $O(N)$.
- **Dynamic Window:** Expand `R` until condition broken; shrink `L` until condition restored. (Signals: *longest substring with at most K distinct*).
- **Sliding Window Extrema:** Standard window cannot maintain min/max in $O(1)$. Use **Monotonic Deque** (store indices with monotonically decreasing/increasing values) for amortized $O(N)$ sliding window max/min.

---

## 🧠 Pattern Decision Matrix (Diagnostic Tree)

Before writing any code, match the problem statement against these diagnostic signals:

| Signal / Problem Clue | Likely Pattern | Why It Works | Failure Mode / Trap |
| :--- | :--- | :--- | :--- |
| **Sorted or monotonic array** + find target / boundary | **Binary Search (Boundary Variant)** | Discards half the search space per iteration in $O(\log N)$ | Off-by-one bounds, infinite loops when range doesn't shrink |
| **"Minimize the maximum"** or **"Maximize the minimum"** | **Binary Search on Answer Space** | Feasibility predicate $P(x)$ is monotonic: $P(x) \implies P(x+1)$ | Setting incorrect `[lo, hi]` bounds; greedy check violates monotonicity |
| **Rotated sorted array** | **Modified Binary Search** | At least one half (`[left, mid]` or `[mid, right]`) is strictly sorted | Array with duplicates (`[1, 0, 1, 1, 1]`) degrades to $O(N)$ |
| **Overlapping time intervals / ranges** | **Sort by Start + Greedy Merge** | Sorting eliminates 2D temporal disorder into a 1D sweep | Forgetting to update `end = Math.Max(end, next.end)` |
| **Concurrent events / Room allocation** | **Sweep-Line (Timeline Events / Min-Heap)** | Evaluates active overlapping state at discrete event boundaries | Double-counting when an end event and start event share the same timestamp |
| **2D Matrix Rotation / Reflection** | **Transpose + Reverse Invariant** | Linear algebra decomposition: $(i, j) \leftrightarrow (j, i)$ then reverse rows | Allocating an auxiliary matrix instead of $O(1)$ in-place swap |
| **Sorted rows and columns matrix** | **Saddleback Search** | Top-right corner provides two-way deterministic pruning | Starting at top-left where both down and right increase |
| **Exact substring match across large text** | **KMP ($\pi$-array) / Rabin-Karp** | Avoids backtracking in the text via prefix-suffix automaton / polynomial rolling hash | Hash collisions without verification; integer overflow in modulo arithmetic |
| **Find single unique / missing element** | **Bitwise XOR Properties** | $x \oplus x = 0$ and $x \oplus 0 = x$ cancels identical duplicates in $O(1)$ space | Assuming XOR works for duplicates appearing odd numbers of times |

---

## 📅 2-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 4: Advanced Binary Search, Intervals & Sweep-Line
*Theme: Logarithmic search spaces, boundary invariants, interval algebra, and event-driven timeline processing.*

#### Day 22: Binary Search Mechanics, Invariants & Boundary Formulations
- [ ] **Theory:** The 3 Binary Search templates (Exact match, First True / Lower Bound, Last True / Upper Bound). Proving loop termination via invariant: search space $R - L$ strictly decreases by at least 1 each iteration. Overflow-safe midpoint: `mid = left + (right - left) / 2`.
- [ ] **Operations:** Defining inclusive `[left, right]` vs half-open `[left, right)` boundaries; post-processing boundary verification.
- [ ] **Core Problems:**
  - [LeetCode 704] Binary Search (Easy) — *exact match baseline*
  - [LeetCode 35] Search Insert Position (Easy) — *lower bound / first position $\ge \text{target}$*
  - [LeetCode 34] Find First and Last Position of Element in Sorted Array (Medium) — *dual boundary search*
- [ ] **Daily Checkpoint:** Why does `mid = (left + right) / 2` cause an integer overflow in C# when `left + right > int.MaxValue`, and why does `left + (right - left) / 2` prevent it?

#### Day 23: Modified Binary Search — Rotated Arrays & Peak Finding
- [ ] **Theory:** Preserving binary search on non-fully sorted spaces. In a rotated sorted array, the midpoint divides the array into one strictly sorted half and one rotated half. Peak finding via gradient slope ($nums[mid] > nums[mid+1]$).
- [ ] **Operations:** Checking which half is sorted, then determining if target falls within that sorted range.
- [ ] **Core Problems:**
  - [LeetCode 153] Find Minimum in Rotated Sorted Array (Medium) — *inflection point detection*
  - [LeetCode 33] Search in Rotated Sorted Array (Medium) — *branching logic on sorted halves*
  - [LeetCode 162] Find Peak Element (Medium) — *binary search on an unsorted gradient*
- [ ] **Daily Checkpoint:** In LeetCode 33, what are the exact conditions that prove whether `nums[left..mid]` is normally sorted?

#### Day 24: Binary Search on Answer Space (Monotone Feasibility)
- [ ] **Theory:** Transforming an optimization problem into a sequence of decision problems. Monotonicity condition: if capacity $C$ is feasible, then any capacity $> C$ is also feasible. Defining $[lo, hi]$ search bounds: $lo = \max(nums)$ (minimum possible capacity), $hi = \sum nums$ (maximum capacity).
- [ ] **Operations:** Writing a greedy `bool IsFeasible(int[] nums, int capacity, int maxDays)` predicate.
- [ ] **Core Problems:**
  - [LeetCode 875] Koko Eating Bananas (Medium) — *discrete answer space search*
  - [LeetCode 1011] Capacity To Ship Packages Within D Days (Medium) — *greedy packing simulation*
  - [LeetCode 410] Split Array Largest Sum (Hard) — *min-max partition equivalence*
- [ ] **Daily Checkpoint:** Why must the lower bound $lo$ in LeetCode 1011 be initialized to $\max(weights)$ rather than $1$ or $0$?

#### Day 25: Advanced Multi-Pointer Reductions & Water Trapping
- [ ] **Theory:** Dimensionality reduction: sorting to reduce $O(N^3) \to O(N^2)$ via two pointers. Trapping Rain Water: transitioning from $O(N)$ prefix/suffix max arrays to $O(1)$ dual-pointer space optimization based on $\min(leftMax, rightMax)$.
- [ ] **Operations:** Duplicate pruning invariants (skipping `nums[i] == nums[i-1]` at the same loop level).
- [ ] **Core Problems:**
  - [LeetCode 15] 3Sum (Medium) — *sort + two-pointer with dual duplicate skipping*
  - [LeetCode 16] 3Sum Closest (Medium) — *difference tracking*
  - [LeetCode 42] Trapping Rain Water (Hard) — *two pointers with running boundary heights*
- [ ] **Daily Checkpoint:** In Trapping Rain Water, why can we safely compute water trapped at `left` knowing only `leftMax < rightMax`, without knowing the exact max to the right of `left`?

#### Day 26: Interval Algebra — Sorting, Merging & Insertion
- [ ] **Theory:** Interval overlap conditions: two intervals $[A, B]$ and $[C, D]$ overlap iff $\max(A, C) \le \min(B, D)$. Sorting by start time converts arbitrary intervals into a linear chain where each interval only interacts with its immediate predecessor.
- [ ] **Operations:** In-place interval extension: `last.end = Math.Max(last.end, cur.end)`; 3-phase interval insertion (before, overlap merge, after).
- [ ] **Core Problems:**
  - [LeetCode 56] Merge Intervals (Medium) — *canonical sort and sweep*
  - [LeetCode 57] Insert Interval (Medium) — *3-phase non-overlapping insertion*
  - [LeetCode 435] Non-overlapping Intervals (Medium) — *greedy interval scheduling by earliest end time*
- [ ] **Daily Checkpoint:** Why do we sort by *start time* for merging intervals (LeetCode 56), but sort by *end time* for removing minimum overlapping intervals (LeetCode 435)?

#### Day 27: Sweep-Line & Event-Driven Timeline Processing
- [ ] **Theory:** Transforming 2D interval overlap problems into 1D chronological event streams. Event representation: `(time, type)` where start = $+1$ and end = $-1$. Active resource tracking via min-heap / priority queue.
- [ ] **Operations:** Coordinate sorting with tie-breaking rules: end events must precede start events when timestamps collide to prevent false overlap.
- [ ] **Core Problems:**
  - [LeetCode 252] Meeting Rooms (Easy) — *adjacent interval overlap check*
  - [LeetCode 253] Meeting Rooms II (Medium) — *min-heap of end times vs two sorted arrays*
  - [LeetCode 732] My Calendar III (Hard) — *boundary count sweep using SortedDictionary*
- [ ] **Daily Checkpoint:** How does sorting arrivals and departures separately in LeetCode 253 achieve $O(N \log N)$ time and $O(1)$ auxiliary space without a priority queue?

#### Day 28: Week 4 Integration, Pattern Contrast & Timed Practice
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [ ] **Timed Simulation (60 mins):** Solve 2 problems without hints or IDE auto-complete:
  - [LeetCode 1283] Find the Smallest Divisor Given a Threshold (Medium) — *Binary Search on Answer*
  - [LeetCode 452] Minimum Number of Arrows to Burst Balloons (Medium) — *Interval Greedy*
- [ ] **Review & Contrast:** Build a comparison table: Binary Search on Index vs. Binary Search on Answer Space. Document failed edge cases.

---

### 🟢 WEEK 5: 2D Matrices, String Matching & Bitwise Array Tricks
*Theme: 2D coordinate spaces, linear-time string search automata, polynomial rolling hashes, and bitwise array invariants.*

#### Day 29: 2D Matrix Transformations & In-Place Symmetries
- [ ] **Theory:** Row-major memory layout in managed heaps (`int[,]` contiguous vs `int[][]` jagged array of references). Linear algebra symmetries: Transpose flips over the main diagonal $(i, j) \leftrightarrow (j, i)$; horizontal reflection reverses each row. Clockwise rotation = Transpose + Reverse Rows. Spiral order boundary unwrapping.
- [ ] **Sparse Matrix Architecture (CSR, COO, DOK):**
  - Why dense $M \times N$ buffers waste gigabytes when $>95\%$ of entries are zero.
  - Compressed Sparse Row (CSR) structure: 3 contiguous flat arrays (`values[]`, `colIndices[]`, `rowPointers[]`).
  - Matrix-vector multiplication in $O(\text{nnz})$ time (number of non-zero entries) with optimal CPU cache prefetching.
- [ ] **Strassen's Fast Matrix Multiplication:**
  - Standard matrix multiply takes $O(N^3)$ via 8 recursive sub-multiplications.
  - Strassen reduces multiplications from 8 to 7 using 10 additions/subtractions: $T(N) = 7T(N/2) + O(N^2) \implies O(N^{\log_2 7}) \approx O(N^{2.807})$.
- [ ] **Operations:** In-place 4-way coordinate rotation; maintaining 4 boundary pointers: `top, bottom, left, right`.
- [ ] **Core Problems:**
  - [LeetCode 48] Rotate Image (Medium) — *in-place transpose + row reflection*
  - [LeetCode 54] Spiral Matrix (Medium) — *boundary shrinking traversal*
  - [LeetCode 59] Spiral Matrix II (Medium) — *matrix construction*
  - [LeetCode 311] Sparse Matrix Multiplication (Medium) — *CSR/hash map sparse multiplication*
- [ ] **Daily Checkpoint:** Why is `int[][]` (jagged array) typically faster than `int[,]` (multidimensional array) in .NET runtimes despite the extra object headers? (Hint: JIT array bounds check elimination). How does CSR reduce memory footprint for sparse web graphs?

#### Day 30: 2D Matrix Search Patterns
- [ ] **Theory:** Saddleback Search: Starting at the top-right corner $(0, C-1)$. If `matrix[r, c] > target`, target cannot be in column $c$ (prune column: $c--$). If `matrix[r, c] < target`, target cannot be in row $r$ (prune row: $r++$). Strict sorted 2D matrix mapping: index $k \leftrightarrow (k / C, k \% C)$.
- [ ] **Operations:** $O(M + N)$ stair-climb search vs $O(\log(M \times N))$ virtual flattened binary search.
- [ ] **Core Problems:**
  - [LeetCode 74] Search a 2D Matrix (Medium) — *virtual 1D binary search*
  - [LeetCode 240] Search a 2D Matrix II (Medium) — *saddleback search from top-right*
- [ ] **Daily Checkpoint:** Why can we NOT treat LeetCode 240 as a single flattened 1D binary search like LeetCode 74?

#### Day 31: Rabin-Karp Rolling Hash & Polynomial Fingerprinting
- [ ] **Theory:** Polynomial rolling hash formula: $H(s) = \sum_{i=0}^{m-1} s[i] \cdot B^{m-1-i} \pmod M$. Rolling transition: remove old high-order character, multiply by base $B$, add new low-order character in $O(1)$. Double-hashing to eliminate hash collisions ($M_1 = 10^9+7, M_2 = 10^9+9$).
- [ ] **Operations:** Computing modular inverse, handling negative modulo in C# (`(val % M + M) % M`).
- [ ] **Core Problems:**
  - [LeetCode 28] Find the Index of the First Occurrence in a String (Medium) — *implement via Rabin-Karp*
  - [LeetCode 187] Repeated DNA Sequences (Medium) — *bit-packed rolling hash for 4-letter alphabet*
  - [LeetCode 1062] Longest Repeating Substring (Medium) — *binary search on length + rolling hash*
- [ ] **Daily Checkpoint:** How do we compute $(H - s[left] \cdot B^{m-1}) \cdot B + s[right]$ under modulo arithmetic without causing a negative result in C#?

#### Day 32: KMP Pattern Matching & The $\pi$-Array (Prefix Function)
- [ ] **Theory:** Knuth-Morris-Pratt (KMP) failure function $\pi[i]$: length of the longest proper prefix of $P[0..i]$ that is also a suffix of $P[0..i]$. State machine intuition: when mismatch occurs at $P[j]$, jump to $P[\pi[j-1]]$ instead of resetting to index 0, guaranteeing text pointer never moves backward.
- [ ] **Operations:** $O(M)$ failure function construction; $O(N)$ text matching loop.
- [ ] **Core Problems:**
  - [LeetCode 28] Find the Index of the First Occurrence in a String (Medium) — *implement via KMP*
  - [LeetCode 459] Repeated Substring Pattern (Easy) — *periodicity via $\pi$-array condition: $n \% (n - \pi[n-1]) == 0$*
  - [LeetCode 214] Shortest Palindrome (Hard) — *KMP prefix function on $S + '\#' + S^R$*
- [ ] **Daily Checkpoint:** If $\pi[n-1] = k$, why does $n - k$ represent the candidate minimum period of string $S$ of length $n$?

#### Day 33: Bit Manipulation Basics & Array XOR Patterns
- [ ] **Theory:** Bitwise operations at CPU register level (AND, OR, XOR, NOT, shifts). XOR algebraic group properties: commutative ($a \oplus b = b \oplus a$), associative, self-inverse ($a \oplus a = 0$), identity ($a \oplus 0 = a$). Isolating lowest set bit: `x & (-x)` via two's complement inversion. Clearing lowest set bit: `x & (x - 1)`.
- [ ] **Operations:** Linear pass XOR accumulator; partitioning numbers by differing bit.
- [ ] **Core Problems:**
  - [LeetCode 136] Single Number (Easy) — *XOR identity*
  - [LeetCode 268] Missing Number (Easy) — *index XOR value cancellation*
  - [LeetCode 260] Single Number III (Medium) — *two unique numbers via lowest set bit partition*
  - [LeetCode 191] Number of 1 Bits (Easy) — *Brian Kernighan's algorithm*
- [ ] **Daily Checkpoint:** In LeetCode 260, why does taking any set bit from `xorAll = a ^ b` guarantee that `a` and `b` will end up in different partitioned groups?

#### Day 34: Week 5 Integration, Pattern Contrast & Timed Practice
- [ ] **In-Place Array State-Encoding Tricks:**
  - **Sign-Flipping Invariant:** When values $\in [1, N]$, use the array as its own hash set: negate `nums[|nums[i]|-1]`. If already negative, a duplicate is found; if positive at end, index was missing.
  - **Cyclic Placement:** Place each number `nums[i]` at its canonical home `nums[nums[i]-1]` using while-loop swapping. Runs in amortized $O(N)$ time with strict $O(1)$ space.
- [ ] **Core State-Encoding Problems:**
  - [LeetCode 448] Find All Numbers Disappeared in an Array (Easy) — *sign-flipping in-place*
  - [LeetCode 442] Find All Duplicates in an Array (Medium) — *sign-flipping duplicate detection*
  - [LeetCode 41] First Missing Positive (Hard) — *cyclic placement canonical problem*
- [ ] **Timed Simulation (60 mins):** Solve 2 problems without hints:
  - [LeetCode 54] Spiral Matrix (Medium) — *matrix boundary control*
  - [LeetCode 137] Single Number II (Medium) — *bit counter modulo 3*
- [ ] **Review & Contrast:** Compare Rabin-Karp vs KMP: When does Rabin-Karp win (2D grid matching, multiple patterns of same length)? When does KMP win (guaranteed worst-case $O(N+M)$ with zero collision overhead)?

#### Day 35: Phase 1 Milestone Assessment & Mock Interview Simulation
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [ ] **Full Mock Interview Simulation (90 mins total):**
  - **Problem 1 (Arrays/BS, 45 min):** [LeetCode 4] Median of Two Sorted Arrays (Hard) — *binary search on partition cut*
  - **Problem 2 (Strings/Intervals, 45 min):** [LeetCode 76] Minimum Window Substring (Hard) OR [LeetCode 56] Merge Intervals (Medium)
- [ ] **Comprehensive Retrospective:**
  - Audit your personal Error Log from Days 1–35.
  - Verify confidence on all 8 core patterns from Phase 1.
  - Celebrate completing the foundational and advanced array & string curriculum!

---

## 🛠️ Canonical C# Production Templates

### 1. Binary Search — Lower Bound (First Element $\ge \text{Target}$)
```csharp
public static int LowerBound(int[] nums, int target) {
    int left = 0, right = nums.Length; // Half-open range [left, right)
    while (left < right) {
        int mid = left + (right - left) / 2; // Prevents 32-bit integer overflow
        if (nums[mid] >= target) {
            right = mid; // Narrow search space to left half
        } else {
            left = mid + 1; // Discard mid and search right half
        }
    }
    return left; // Returns index of first element >= target, or nums.Length if none
}
```

### 2. Binary Search on Answer Space (Greedy Feasibility)
```csharp
public int ShipWithinDays(int[] weights, int days) {
    int lo = 0, hi = 0;
    foreach (int w in weights) {
        lo = Math.Max(lo, w); // Must be at least as large as the heaviest package
        hi += w;              // Maximum possible capacity is the sum of all packages
    }

    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (IsFeasible(weights, mid, days)) {
            hi = mid; // Capacity is sufficient, try finding a smaller one
        } else {
            lo = mid + 1; // Capacity too small, must increase
        }
    }
    return lo;
}

private bool IsFeasible(int[] weights, int capacity, int maxDays) {
    int requiredDays = 1, currentLoad = 0;
    foreach (int w in weights) {
        if (currentLoad + w > capacity) {
            requiredDays++;
            currentLoad = 0;
        }
        currentLoad += w;
    }
    return requiredDays <= maxDays;
}
```

### 3. Interval Merging (Greedy Sort-by-Start)
```csharp
public int[][] Merge(int[][] intervals) {
    if (intervals.Length <= 1) return intervals;

    // Sort primarily by interval start time
    Array.Sort(intervals, (a, b) => a[0].CompareTo(b[0]));

    var merged = new List<int[]>();
    int[] current = intervals[0];
    merged.Add(current);

    for (int i = 1; i < intervals.Length; i++) {
        int[] next = intervals[i];
        if (next[0] <= current[1]) {
            // Overlapping intervals: extend the current interval's end
            current[1] = Math.Max(current[1], next[1]);
        } else {
            // Disjoint interval: commit next interval as active
            current = next;
            merged.Add(current);
        }
    }
    return merged.ToArray();
}
```

### 4. 2D Matrix In-Place 90° Clockwise Rotation
```csharp
public void Rotate(int[][] matrix) {
    int n = matrix.Length;

    // Step 1: Transpose matrix in-place over main diagonal (i, j) <-> (j, i)
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            int temp = matrix[i][j];
            matrix[i][j] = matrix[j][i];
            matrix[j][i] = temp;
        }
    }

    // Step 2: Reverse each row horizontally
    for (int i = 0; i < n; i++) {
        int left = 0, right = n - 1;
        while (left < right) {
            int temp = matrix[i][left];
            matrix[i][left] = matrix[i][right];
            matrix[i][right] = temp;
            left++;
            right--;
        }
    }
}
```

### 5. KMP Failure Function ($\pi$-Array) & Substring Search
```csharp
public static int[] BuildPiTable(string pattern) {
    int m = pattern.Length;
    int[] pi = new int[m];
    int len = 0; // Length of current longest prefix suffix

    for (int i = 1; i < m; i++) {
        while (len > 0 && pattern[i] != pattern[len]) {
            len = pi[len - 1]; // Fallback to shorter matching prefix
        }
        if (pattern[i] == pattern[len]) {
            len++;
        }
        pi[i] = len;
    }
    return pi;
}

public static int KmpSearch(string text, string pattern) {
    if (pattern.Length == 0) return 0;
    int[] pi = BuildPiTable(pattern);
    int j = 0; // Pointer in pattern

    for (int i = 0; i < text.Length; i++) {
        while (j > 0 && text[i] != pattern[j]) {
            j = pi[j - 1]; // Fallback without moving text pointer i
        }
        if (text[i] == pattern[j]) {
            j++;
        }
        if (j == pattern.Length) {
            return i - pattern.Length + 1; // Match found at starting index
        }
    }
    return -1;
}
```

---

## ⚙️ Core Operations & Internal Logic Deep-Dive: Advanced Array & String Mechanics

To master advanced two-pointer, partition, and coordinate-space algorithms beyond superficial templates, the core mechanics are codified under the **5-Dimension Operational Standard**:

### 1. Monotonic Sliding Window State Transitions & Shrink/Expand Invariant

```
   Array: [ 2,  1,  5,  2,  3,  2 ],  Target Sum >= 7
   
   [PHASE 1: Expand Right Pointer R until Condition Met]
   [ 2,  1,  5 ] 2,  3,  2   ──► sum = 8 >= 7 (Valid! Length = 3)
     ▲       ▲
     L       R
   
   [PHASE 2: Contract Left Pointer L while Condition Remains Valid]
     2 [ 1,  5,  2 ] 3,  2   ──► sum = 8 >= 7 (Valid! Length = 3, minLen = 3)
         ▲       ▲
         L       R
     2,  1 [ 5,  2 ] 3,  2   ──► sum = 7 >= 7 (Valid! Length = 2, minLen = 2)
             ▲   ▲
             L   R
     2,  1,  5 [ 2 ] 3,  2   ──► sum = 2 < 7  (Invalid! Stop contracting)
                 ▲
                L,R
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Finds an optimal contiguous subsegment $[L, R]$ satisfying predicate $P(W)$ over a collection of length $N$.
  - *Complexity:* Time: strictly $\Theta(N)$ (amortized $O(1)$ per pointer movement); Auxiliary Space: $O(1)$ scalar tracking, or $O(\Sigma)$ / $O(K)$ auxiliary frequency table where $\Sigma$ is the alphabet size.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize:* Set left boundary $L = 0$, window accumulator state $S = \text{Empty}$.
  2. *Outer Loop (Expansion):* Advance $R$ from $0$ to $N - 1$:
     - Incorporate element $A[R]$ into window state $S$.
     - *Decision Branch (Predicate Evaluation):*
       - **Pattern A (Minimum Window / Dynamic Shrink):** While $P(S)$ is **satisfied** (window is valid), record $\min(\text{length}, R - L + 1)$, evict $A[L]$ from $S$, and advance $L++$.
       - **Pattern B (Maximum Window / At-Most Constraint):** While $P(S)$ is **violated** (window is invalid), evict $A[L]$ from $S$, and advance $L++$. Once valid, record $\max(\text{length}, R - L + 1)$.
  3. *Return:* Accumulated optimum metric (or sentinel if no valid window existed).
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Window State Machine on Frequency Map: Target = Longest Substring with At Most 2 Distinct Characters
  String: " e  c  e  b  a "
  
  R=0 ('e'): Map={e:1} Distinct=1 <= 2 ──► Valid. Window [0..0]="e", len=1
  R=1 ('c'): Map={e:1,c:1} Distinct=2 <= 2 ──► Valid. Window [0..1]="ec", len=2
  R=2 ('e'): Map={e:2,c:1} Distinct=2 <= 2 ──► Valid. Window [0..2]="ece", len=3
  R=3 ('b'): Map={e:2,c:1,b:1} Distinct=3 > 2 ──► VIOLATION!
             Contract L:
             L=0 ('e'): Map={e:1,c:1,b:1} Distinct=3 > 2 (Continue)
             L=1 ('c'): Map={e:1,b:1}     Distinct=2 <= 2 (Recovered!)
             Valid Window [2..3]="eb", len=2, maxLen still 3.
  ```
- **Dimension 4 (Invariant Preservation Proof - Amortized Pointer Budget):**
  - *Monotonicity Invariant:* Both pointer $L$ and pointer $R$ only ever advance to the right; neither pointer ever decrements:
    $$L_0 \le L_1 \le L_2 \le \dots \le N, \quad R_0 \le R_1 \le R_2 \le \dots \le N$$
  - *Pointer Step Upper Bound:*
    - The outer `for` loop advances $R$ exactly $N$ times.
    - The inner `while` loop advances $L$. Because $L \le R$ at all times and $R < N$, $L$ can be incremented at most $N$ times across the entire execution of the algorithm.
  - *Total Cost:* Total state mutations $= (\text{advances of } R) + (\text{advances of } L) \le N + N = 2N$.
  - Therefore, the runtime is strictly bounded by $O(N)$ regardless of how many times the inner `while` loop fires in any single iteration.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Scenario | Algorithmic Behavior | Invariant Guarantee |
  | :--- | :--- | :--- |
  | **Empty Array / String ($N = 0$)** | Outer loop terminates at $0 < 0$; returns 0 or sentinel | Zero dereferences; no `IndexOutOfRangeException` |
  | **No Valid Subarray Exists** | Inner contraction never triggers; accumulator retains sentinel | Correctly identifies unsatisfiable constraints |
  | **Whole Array Satisfies Condition** | $L$ remains 0; $R$ sweeps $0 \dots N-1$; records length $N$ | Maximum window spans entirety in exactly $N$ steps |
  | **All Elements Identical** | Distinct counter remains 1; single bucket frequency increases | Window expands smoothly without redundant contractions |

---

### 2. Dutch National Flag (DNF) 3-Way Partitioning Pointer State Machine

```
   Array: [ 2,  0,  2,  1,  1,  0 ], Pivot = 1
   
   Zone Invariant:
   [ 0 .. low-1 ]      < Pivot  (0s)
   [ low .. mid-1 ]   == Pivot  (1s)
   [ mid .. high ]     UNPROCESSED (?)
   [ high+1 .. N-1 ]   > Pivot  (2s)

   Initial: low=0, mid=0, high=5
   [ ? , ? , ? , ? , ? , ? ]  (Entire array unprocessed)
     ▲
  low,mid                high
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Rearranges an array $A$ containing three distinct equivalence classes into three contiguous partitions: $\{x < \text{pivot}\}$, $\{x == \text{pivot}\}$, and $\{x > \text{pivot}\}$.
  - *Complexity:* Time: strictly $\Theta(N)$ (at most $N$ pointer steps); Auxiliary Space: strictly $\Theta(1)$ in-place swaps.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize 3 Pointers:* `low = 0`, `mid = 0`, `high = A.Length - 1`.
  2. *Loop Condition:* While `mid <= high`:
     - **Case 0 (`A[mid] < pivot`):**
       - `Swap(A, low, mid);`
       - `low++; mid++;`
       - *Rationale:* The element swapped from `low` was already inspected and is guaranteed to be $== \text{pivot}$ (because `low <= mid`). Thus both pointers can advance safely.
     - **Case 1 (`A[mid] == pivot`):**
       - `mid++;`
       - *Rationale:* Element is already in the correct middle partition.
     - **Case 2 (`A[mid] > pivot`):**
       - `Swap(A, mid, high);`
       - `high--;`
       - *CRITICAL INVARIANT RULE:* Do **NOT** increment `mid`! The element swapped from `high` was previously uninspected. It must be evaluated on the subsequent iteration.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  State Machine Step Trace on [2, 0, 1]: low=0, mid=0, high=2
  
  Step 1: A[mid] = A[0] = 2 (> 1, Case 2)
          Swap(mid, high) -> Swap(0, 2): Array becomes [1, 0, 2]
          high-- -> high=1. (mid remains 0!)
  
  Step 2: A[mid] = A[0] = 1 (== 1, Case 1)
          mid++ -> mid=1.
  
  Step 3: A[mid] = A[1] = 0 (< 1, Case 0)
          Swap(low, mid) -> Swap(0, 1): Array becomes [0, 1, 2]
          low++ -> low=1; mid++ -> mid=2.
  
  Termination: mid (2) > high (1) -> Loop ends. Result: [0, 1, 2] (Sorted!)
  ```
- **Dimension 4 (Invariant Preservation Proof):**
  - *Four-Zone Invariant:* At the start of every iteration:
    1. $\forall i \in [0, \text{low}-1]: A[i] < \text{pivot}$
    2. $\forall i \in [\text{low}, \text{mid}-1]: A[i] == \text{pivot}$
    3. $\forall i \in [\text{mid}, \text{high}]: A[i] \text{ is uninspected}$
    4. $\forall i \in [\text{high}+1, N-1]: A[i] > \text{pivot}$
  - *Progress & Termination:*
    - In Case 0: `mid` and `low` increment $\implies$ uninspected range $[\text{mid}, \text{high}]$ shrinks by 1.
    - In Case 1: `mid` increments $\implies$ uninspected range shrinks by 1.
    - In Case 2: `high` decrements $\implies$ uninspected range shrinks by 1.
    - The size of the uninspected interval $(\text{high} - \text{mid} + 1)$ decreases strictly by 1 in every iteration. Since the initial size is $N$, the algorithm terminates in exactly $N$ iterations. When $\text{mid} > \text{high}$, the uninspected zone is empty, proving complete partitioning.
- **Dimension 5 (Edge Case Matrix):**
  | Input State | Pointer Progression | Partition Invariant |
  | :--- | :--- | :--- |
  | **All Identical Elements (`[1, 1, 1]`)** | Case 1 fires exclusively; `mid` sweeps from 0 to $N$; zero swaps | Preserved in $N$ steps |
  | **Already Partitioned (`[0, 1, 2]`)** | Case 0 advances `low`/`mid`; Case 1 advances `mid`; Case 2 decrements `high` | Zero redundant moves; correctly halts |
  | **Reverse Partitioned (`[2, 1, 0]`)** | Alternating Case 2 and Case 0 swaps | Inverts to fully partitioned $[0, 1, 2]$ |
  | **Single Element Array (`[0]`)** | Single iteration executes, `mid` passes `high` | Halts safely without out-of-bounds |

---

### 3. Difference Array (1D & 2D) $O(1)$ Range Update Mutation Mechanics

```
   1D DIFFERENCE ARRAY: Add +V to Range [L, R]
   
   Original:       [  0,   0,   0,   0,   0,   0  ]
   Update [1..3] += 5:
   Diff Mutation:  Diff[L] += 5,  Diff[R + 1] -= 5
   
   Diff Array:     [  0,  +5,   0,   0,  -5,   0  ]
                          ▲               ▲
                          L              R+1
   Prefix Sum:     [  0,   5,   5,   5,   0,   0  ]  ──► Continuous Plateau Formed!
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Applies $K$ arbitrary range additions $[L_i, R_i, \Delta_i]$ onto an array of length $N$ in $O(1)$ time per update, then reconstructs the final modified array in $O(N)$ time.
  - *Complexity:* Range Update: strictly $\Theta(1)$ time and $O(1)$ space; Array Reconstruction: strictly $\Theta(N)$ time and $\Theta(N)$ auxiliary space (or $O(1)$ in-place over the difference array).
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Initialize:* Construct difference array $D$ of size $N + 1$ (or $N$). If starting from initial array $A$:
     $$D[0] = A[0], \quad D[i] = A[i] - A[i - 1] \quad (\forall i \ge 1)$$
  2. *Range Update $[L, R, \Delta]$:*
     - Apply positive step impulse at entry: `D[L] += delta;`
     - Apply negative cancelling step impulse at exit: `if (R + 1 < N) D[R + 1] -= delta;`
  3. *Reconstruct Array (Prefix Sum Sweep):*
     - Maintain running accumulator `current = 0`.
     - For $i = 0$ to $N - 1$:
       - `current += D[i];`
       - `result[i] = current;`
  4. *2D Matrix Generalization (Corner Updates):*
     - To add $\Delta$ to submatrix $[(r1, c1) \dots (r2, c2)]$:
       $$D[r1, c1] += \Delta, \quad D[r1, c2+1] -= \Delta$$
       $$D[r2+1, c1] -= \Delta, \quad D[r2+1, c2+1] += \Delta$$
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  2D Difference Matrix Update on Subgrid (r1, c1) to (r2, c2):
  
         c1          c2   c2+1
  r1   [ +Δ ] · · · · · · [ -Δ ]   (Row r1 turns ON at c1, turns OFF at c2+1)
         :                  :
  r2     :                  :
  r2+1 [ -Δ ] · · · · · · [ +Δ ]   (Row r2+1 cancels the row-sweep, restores 0)
  
  During 2D Prefix Sum Sweep:
  - Prefix along rows propagates +Δ from c1 to c2.
  - Prefix along columns propagates +Δ down from r1 to r2.
  - The (+Δ) at (r2+1, c2+1) prevents double-subtraction by Inclusion-Exclusion!
  ```
- **Dimension 4 (Invariant Preservation Proof - Telescoping Sum):**
  - *Definition:* Let $D[k] = A[k] - A[k-1]$ for all $k \ge 1$ with $D[0] = A[0]$.
  - The cumulative prefix sum up to index $k$ is:
    $$\sum_{j=0}^k D[j] = D[0] + \sum_{j=1}^k (A[j] - A[j-1]) = A[0] + (A[1] - A[0]) + \dots + (A[k] - A[k-1]) = A[k]$$
  - Now consider update $[L, R, \Delta]$:
    - For $k < L$: neither $D[L]$ nor $D[R+1]$ is included $\implies$ sum is unaffected ($\Delta = 0$).
    - For $L \le k \le R$: $D[L]$ is included in the sum, but $D[R+1]$ is not $\implies$ sum increases by exactly $+\Delta$.
    - For $k > R$: both $D[L] \ (+ \Delta)$ and $D[R+1] \ (- \Delta)$ are included $\implies \Delta - \Delta = 0 \implies$ net effect is zero.
  - The telescoping sum mathematically reconstructs the exact range update.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Edge Mechanism | Protection |
  | :--- | :--- | :--- |
  | **Right Edge Saturation ($R == N - 1$)** | Boundary check `R + 1 < N` skips negative cancel | Prevents `IndexOutOfRangeException` past buffer end |
  | **Point Update ($L == R$)** | $D[L] += \Delta$ and $D[L+1] -= \Delta$ | Correctly applies delta to a single index |
  | **Multiple Overlapping Updates** | Impulses accumulate linearly via superposition | Commutative property ensures exact total |
  | **Negative Delta ($\Delta < 0$)** | Works symmetrically with signed integers | Handles range decrements without special cases |

---

## ⚠️ Edge Case Checklist for Advanced Arrays & Strings

Before concluding any solution, verify your logic against these failure modes:

- [ ] **Binary Search Bounds:** Does your algorithm terminate when `left == right` or does it enter an infinite loop? (Check if `left = mid` or `right = mid` is used without reducing bounds).
- [ ] **Rotated Duplicates:** If array has duplicates (e.g. `[1, 0, 1, 1, 1]`), does your logic handle `nums[left] == nums[mid] == nums[right]` by gracefully shrinking bounds?
- [ ] **Empty / Point Intervals:** Does interval merging handle $[1, 1]$ or adjacent intervals where `end1 == start2`?
- [ ] **Matrix Odd Dimensions:** Does in-place matrix rotation properly handle odd $N \times N$ matrices without mutating the center element twice?
- [ ] **Polynomial Hash Modulo Negative Wrap:** In C#, does your rolling hash subtraction add $M$ before applying $\% M$ (i.e. `((val % M) + M) % M`)?
- [ ] **Negative / Extreme Capacities:** In Binary Search on Answer, does `lo` prevent division by zero or negative days?
- [ ] **Bitwise Signed Shift:** Are you using `>>` (arithmetic, sign-extending) when you intended `>>>` (logical unsigned shift in C# 11+ / .NET 7+)?

---

## 📈 Personal Progress Tracker (Weeks 4–5)

| Week | Primary Focus Area | Problems Solved | Mastered Invariant Templates | Confidence (1–5) |
| :--- | :--- | :---: | :--- | :---: |
| **Week 4** | Advanced Binary Search & Intervals | 0 / 14 | [ ] LowerBound [ ] Feasibility [ ] Merge | ⭐☆☆☆☆ |
| **Week 5** | 2D Matrices, String Matching & Bits | 0 / 14 | [ ] RotateMatrix [ ] KMP [ ] BitPartition | ⭐☆☆☆☆ |

---

## 🚀 How to Begin Right Now

1. Start with **Day 22: Binary Search Mechanics & Boundary Invariants**.
2. Review the Lower Bound template above and internalize why `left < right` eliminates off-by-one errors.
3. Open **LeetCode 35 (Search Insert Position)** and implement the boundary template from memory.
4. When you are ready for Day 22's deep-dive session, simply prompt:
   `"Let's start Week 4 Day 22: Binary Search Invariants and Boundary Formulations."`
