# 📘 MASTER STUDY PLAN: WEEK 1–3 — ARRAY & STRING FUNDAMENTALS
> **Goal:** Build rock-solid mental models, master essential patterns, and transition from brute-force thinking to optimal Big Tech interview-ready solutions.
> **Target Track:** Big Tech Interview Prep (C# / Language-Agnostic)
> **Daily Commitment:** ~90–120 minutes per day (21 Days total)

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

### 🎤 Multi-Topic Synthesis Interview Drills (Week 1–3 Focus)
Master cross-topic comparative articulation (deliverable in ≤ 60 seconds):

#### Synthesis Drill 4: Array vs. Linked List vs. Composite (LRU Cache Case Study)
- **Interviewer Trigger:** *"Why choose an Array over a Linked List, and when do we combine them?"*
- **Array / Dynamic Array:** Choose for instant $O(1)$ random access (`arr[i]`) and maximum CPU cache line locality (64-byte prefetching). Downside: $O(N)$ shift on mid-array mutations and reallocation spikes.
- **Linked List:** Choose when $O(1)$ boundary insertion/deletion without shifting is strictly required and size is completely unpredictable. Downside: scattered heap nodes, pointer-chasing cache misses, and 24–32B per-node CLR memory overhead.
- **Composite Solution (LRU Cache):** Combine `Dictionary<K, LinkedListNode<V>>` (for $O(1)$ key lookup) with a Doubly Linked List with permanent sentinels (for $O(1)$ node detachment and head-splicing).

#### Two Pointers vs. Binary Search Decision Framework
- **Sorted Array + Target Pair / Sum:** Use Two Pointers from opposite ends ($O(N)$ time, $O(1)$ space).
- **Sorted Array + Target Element / Boundary:** Use Binary Search ($O(\log N)$ time, $O(1)$ space).

---

## 📐 5W1H Taxonomy: The Array & Dynamic Array (`DynamicArray<T>`)
- **1. WHAT (Contract, Invariants & Misconceptions):**
  - *Formal Definition:* An **Array** is a linear collection of homogeneous elements allocated in contiguous physical memory addresses. A **Dynamic Array** (`List<T>`, `std::vector`) wraps a raw array with geometric buffer doubling.
  - *Core Invariants:* Contiguity Invariant ($i$ adjacent to $i-1, i+1$); $\Theta(1)$ Random Access Law ($\text{Address}(i) = \text{Base} + i \times \text{sizeof}(T)$); Capacity Invariant ($\text{Count} \le \text{Capacity}$).
  - *Misconception Check:* Appending is *not* worst-case $O(1)$; it is amortized $O(1)$ with occasional $O(N)$ reallocation spikes. Indexing is only $O(1)$ because of contiguous pointer arithmetic, not because of magic hardware hashing.
- **2. WHY (Motivation & Bottlenecks Solved):**
  - *Bottleneck Solved:* Eliminates the pointer chasing and cache-miss overhead of linked nodes, enabling hardware prefetchers to stream data directly into CPU L1/L2 caches.
  - *Mathematical Advantage:* Constant-time random access $\Theta(1)$ allows divide-and-conquer binary search in $\Theta(\log N)$, which is physically impossible in node-linked structures.
- **3. WHEN (Selection Triggers & Failure Modes):**
  - *When to Choose:* High read-to-write ratio, index-heavy access, known or bounded dataset size, sequential numerical processing, tight inner loops.
  - *When to Avoid / Failure Modes:* Frequent arbitrary insertions/deletions in the middle or head ($O(N)$ memory shift); unbounded streaming data where reallocation latency spikes violate real-time SLAs.
  - *Signal Words:* "Contiguous subarray", "pair sum in sorted array", "in-place compaction", "sliding window of size K".
- **4. WHERE (Memory Model & Systems Primitives):**
  - *Physical CLR Memory:* 64-bit .NET object heap: 8-byte `Object Header` + 8-byte `MethodTable Pointer` + 4-byte `Length` + 4-byte padding + raw contiguous elements. Elements fill 64-byte cache lines. Arrays $\ge 85,000$ B enter Gen 2 Large Object Heap (LOH).
  - *Production Systems:* Flat disk buffers in database page caches, OS paging tables, SIMD vectorization registers.
- **5. HOW (Operations, Implementation & Spoken Drill):**
  - *Operations Cost Model:* Access: $\Theta(1)$; Append: $\Theta(1)$ amortized; Insert/Delete at $i$: $\Theta(N)$; Search: $\Theta(N)$ unsorted, $\Theta(\log N)$ sorted.
  - *From-Scratch Implementation:* Geometric doubling ($2\times$ or $1.5\times$), 25% shrink heuristic, GC reference loitering prevention (`_items[size] = default(T)!`).
  - *Interview Spoken Drill (20–30s):* *"An array is a contiguous memory buffer providing $\Theta(1)$ direct address arithmetic. I choose dynamic arrays when cache locality and instant random access are paramount, accepting amortized $\Theta(1)$ appends via geometric doubling."*

---

## 🧠 Pattern Decision Matrix (Diagnostic Tree)

Keep this mental map in your head before writing code:

| Signal / Problem Clue | Likely Pattern | Why it works |
| :--- | :--- | :--- |
| **Sorted array** + find a pair / triplet | **Two Pointers (Opposite Ends)** | Eliminates search space in $O(N)$ instead of nested loops |
| **In-place array mutation** (remove dups, move zeroes) | **Two Pointers (Fast & Slow / Reader & Writer)** | Modifies elements in single pass with $O(1)$ extra space |
| **Contiguous subarray** + constraint (min/max size, target sum) + **non-negative numbers** | **Sliding Window (Dynamic)** | Monotonicity allows expanding right and shrinking left |
| **Contiguous subarray** + target sum + **contains negative numbers** | **Prefix Sum + Hash Map** | Monotonicity fails for sliding window; $P[j] - P[i-1] = K \implies P[i-1] = P[j] - K$ |
| **Contiguous subarray** + find maximum/minimum sum (arbitrary/negative numbers) | **Kadane's Algorithm (Local vs. Global Max)** | Invariant: $localMax = \max(nums[i], localMax + nums[i])$; optimal $O(N)$ time, $O(1)$ space |
| **3-way partitioning** (sort 0, 1, 2 or $<, =, >$ pivot) | **Dutch National Flag (DNF)** | 3 pointers (`low, mid, high`) maintain 4 invariant regions in single pass $O(N)$ time, $O(1)$ space |
| **Large sparse coordinate universe** ($[-10^9, 10^9]$) + range queries | **Coordinate Compression** | Sorts and deduplicates values to map to dense rank indices $[0, N)$ in $O(N \log N)$ |
| **Static range sum queries** (multiple queries on unchanged array) | **Prefix Sum Array** | Precomputes in $O(N)$, answers each query in $O(1)$ |
| **Character frequency matching / Anagrams** | **Fixed Frequency Array (`int[26]`)** | $O(1)$ alphabet-sized storage instead of expensive string allocations |
| **Symmetry / Palindrome verification** | **Two Pointers (Outside-In or Inside-Out)** | Compares mirror positions in $O(N)$ |

---

## 📅 3-Week Detailed Day-by-Day Schedule

---

### 🟢 WEEK 1: Array Foundations & Core Pointer Techniques
*Theme: Memory layout, cache locality, in-place manipulation, and pointer coordination.*

#### Day 1: Array Memory Model, From-Scratch Dynamic Array (List<T>) & Core Operations
- [ ] **Theory:** Contiguous memory, RAM addressing formula: $\text{Addr}(i) = \text{Base} + i \times \text{size}$, cache locality, static vs dynamic arrays (geometric doubling, amortized $O(1)$ resizing). Abstract Data Type (ADT) contract: indexer, capacity vs size, boundary invariants.
- [ ] **From-Scratch Implementations:**
  - **Dynamic Array (`DynamicArray<T>`)**: Dynamic contiguous buffer, geometric doubling ($2\times$ vs $1.5\times$), shrink-on-empty heuristic ($25\%$ threshold to prevent thrashing), memory boundary checks, GC reference clearing (`default(T)`) to prevent reference loitering, and fail-fast `_version` enumerator.
  - **Formal Proof:** Aggregate and potential method proofs for amortized $O(1)$ push.
- [ ] **Operations:** Indexer (`this[int]`), Add, Insert ($O(N)$), RemoveAt ($O(N)$), Remove, IndexOf, Contains, Clear, TrimExcess.
- [ ] **Core Problems:**
  - [LeetCode 1929] Concatenation of Array (Easy) — *warmup & resizing*
  - [LeetCode 27] Remove Element (Easy) — *in-place overwriting*
- [ ] **Daily Checkpoint:** Why is accessing `arr[i]` strictly $O(1)$ while `arr.Insert(0, val)` is $O(N)$? In `DynamicArray<T>.RemoveAt(int index)`, why is `_items[_size] = default(T)!` required to prevent GC reference loitering?

#### Day 2: Array Reversal, Rotation & In-Place Partitioning
- [ ] **Theory:** In-place modification, pointer swap idiom, array reversal trick for rotation $(A^R B^R)^R = BA$.
- [ ] **Core Problems:**
  - [LeetCode 189] Rotate Array (Medium) — *solve via reverse in $O(1)$ space*
  - [LeetCode 75] Sort Colors / Dutch National Flag (Medium) — *3-way partition: low, mid, high*
- [ ] **Daily Checkpoint:** Trace the 3-pointer invariant for Dutch National Flag on `[2,0,2,1,1,0]`.

#### Day 3: Two Pointers — Opposite Ends Pattern
- [ ] **Theory:** Invariant: the array is sorted (or monotonic). Moving `left++` increases sum, `right--` decreases sum.
- [ ] **Core Problems:**
  - [LeetCode 167] Two Sum II - Input Array Is Sorted (Medium)
  - [LeetCode 11] Container With Most Water (Medium) — *greedy pointer movement intuition*
  - [LeetCode 977] Squares of a Sorted Array (Easy) — *two pointers from both ends*
- [ ] **Daily Checkpoint:** Why do we always move the pointer pointing to the *shorter* line in Container With Most Water?

#### Day 4: Two Pointers — Fast & Slow (Reader / Writer)
- [ ] **Theory:** Slow pointer marks boundary of valid processed elements; Fast pointer scans and explores.
- [ ] **Core Problems:**
  - [LeetCode 26] Remove Duplicates from Sorted Array (Easy)
  - [LeetCode 283] Move Zeroes (Easy)
  - [LeetCode 80] Remove Duplicates from Sorted Array II (Medium) — *at most 2 occurrences*
- [ ] **Daily Checkpoint:** What is the invariant condition for the `writer` index in LeetCode 80?

#### Day 5: Basic Sorting & Order Invariants
- [ ] **Theory:** Bubble sort (bubble largest to end), Selection sort (find minimum to front), Insertion sort (build sorted prefix).
- [ ] **Coordinate Compression:** Mapping arbitrary large coordinate values (e.g. $[-10^9, 10^9]$) to dense contiguous rank indices $[0, K)$ where $K \le N$:
  - Collect values $\to$ Sort $\to$ Deduplicate (e.g., via `Distinct().ToArray()`).
  - Lookup dense rank in $O(\log K)$ using binary search (`Array.BinarySearch`).
  - Essential prerequisite for offline sweep-line, interval trees, and BIT/Segment Trees.
- [ ] **When to use:** Small $N \le 20$ (Insertion sort has tiny overhead), nearly sorted arrays ($O(N)$ for Insertion sort). In interview: always use built-in IntroSort/TimSort $O(N \log N)$ unless asked to implement from scratch.
- [ ] **Core Problems:**
  - [LeetCode 912] Sort an Array (Medium) — *implement Insertion Sort (for concept) & examine built-in sort*
  - [LeetCode 88] Merge Sorted Array (Easy) — *two pointers backwards from the end to avoid shifting*
  - [LeetCode 1331] Rank Transform of an Array (Easy) — *canonical coordinate compression implementation*
- [ ] **Daily Checkpoint:** Why does merging from back-to-front in LeetCode 88 eliminate the need for $O(N)$ extra space? How does coordinate compression convert an intractable $10^9$-range array into a space-efficient $O(N)$ problem?

#### Day 6: Week 1 Integration & Timed Practice
- [ ] **Simulation (45 mins):** Solve 2 problems without checking solutions or hints:
  - [LeetCode 15] 3Sum (Medium) — *sort + two pointers, handling duplicates cleanly*
  - [LeetCode 42] Trapping Rain Water (Hard - *Foundational Two-Pointer approach*)
- [ ] **Review:** Analyze off-by-one errors and duplicate skipping logic in 3Sum.

#### Day 7: Retrospective, Spaced Repetition & Rest
- [ ] **Active Recall:** Write down the Two Pointers (Opposite ends & Fast/Slow) templates from memory on paper.
- [ ] **Error Log Review:** Review failed edge cases from Days 1–6.
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.

---

### 🟡 WEEK 2: Advanced Traversal: Sliding Window & Prefix Sums
*Theme: Continuous range queries, cumulative state, monotonic expansion/contraction.*

#### Day 8: Prefix Sum Fundamentals (1D)
- [ ] **Theory:** Precomputing running sums. Invariant: $\text{Sum}(L \dots R) = P[R] - P[L-1]$. Handling the 1-based dummy index $P[0] = 0$.
- [ ] **Core Problems:**
  - [LeetCode 303] Range Sum Query - Immutable (Easy)
  - [LeetCode 724] Find Pivot Index (Easy)
  - [LeetCode 238] Product of Array Except Self (Medium) — *prefix product + suffix product*
- [ ] **Daily Checkpoint:** Why does prepending `0` at `P[0]` prevent out-of-bounds checks when querying from index 0?

#### Day 9: Prefix Sum + Hash Map (The Subarray Sum Pattern)
- [ ] **Theory:** Why sliding window fails with negative numbers. Transform $\sum_{k=i}^j A[k] = K$ into $P[j] - P[i-1] = K \implies P[i-1] = P[j] - K$.
- [ ] **Core Problems:**
  - [LeetCode 560] Subarray Sum Equals K (Medium) — *The canonical prefix + hashmap problem*
  - [LeetCode 525] Contiguous Array (Medium) — *turn 0 into -1 and find subarray with sum 0*
  - [LeetCode 974] Subarray Sums Divisible by K (Medium) — *modular arithmetic with negative remainders*
- [ ] **Daily Checkpoint:** In `Subarray Sum Equals K`, why must the hash map be initialized with `{0: 1}`?

#### Day 10: 2D Prefix Sums
- [ ] **Theory:** Principle of Inclusion-Exclusion for matrices.
  $\text{Prefix}[r][c] = \text{val} + P[r-1][c] + P[r][c-1] - P[r-1][c-1]$.
  $\text{Sum}(r_1, c_1 \dots r_2, c_2) = P[r_2][c_2] - P[r_1-1][c_2] - P[r_2][c_1-1] + P[r_1-1][c_1-1]$.
- [ ] **Core Problems:**
  - [LeetCode 304] Range Sum Query 2D - Immutable (Medium)
  - [LeetCode 1277] Count Square Submatrices with All Ones (Medium)
- [ ] **Daily Checkpoint:** Draw a $3 \times 3$ grid and shade the regions that get double-subtracted and need re-addition.

#### Day 11: Fixed-Size Sliding Window
- [ ] **Theory:** Window of fixed size $K$. Slide by adding `arr[right]` and dropping `arr[right - K]`. Exactly 1 element enters, 1 exits per step.
- [ ] **Core Problems:**
  - [LeetCode 643] Maximum Average Subarray I (Easy)
  - [LeetCode 1456] Maximum Number of Vowels in a Substring of Given Length (Medium)
  - [LeetCode 1343] Number of Sub-arrays of Size k and Average Greater than or Equal to Threshold (Medium)
- [ ] **Daily Checkpoint:** What is the condition on `right` when the first valid window of size $K$ has formed?

#### Day 12: Variable-Size Sliding Window (Expansion & Contraction)
- [ ] **Theory:** Dynamic window `[left, right]`. Expand `right` until constraint is violated (or met), shrink `left` until valid again.
- [ ] **Core Problems:**
  - [LeetCode 209] Minimum Size Subarray Sum (Medium) — *all positive numbers constraint*
  - [LeetCode 3] Longest Substring Without Repeating Characters (Medium) — *window + char set/map*
  - [LeetCode 1004] Max Consecutive Ones III (Medium) — *at most K zeroes flipped*
- [ ] **Daily Checkpoint:** Why would dynamic sliding window fail on `Minimum Size Subarray Sum` if the array contained negative numbers?

#### Day 13: Sliding Window with Frequency Map / Counter
- [ ] **Theory:** Maintaining frequency counts or a "matched characters" counter inside the window.
- [ ] **Core Problems:**
  - [LeetCode 438] Find All Anagrams in a String (Medium)
  - [LeetCode 567] Permutation in String (Medium)
  - [LeetCode 76] Minimum Window Substring (Hard - *Foundational pattern problem*)
- [ ] **Daily Checkpoint:** How does maintaining a single `matches` counter reduce window comparison from $O(26)$ to $O(1)$?

#### Day 14: Week 2 Checkpoint & Pattern Contrast
- [ ] **Synthesis:** Build a contrast table comparing when to pick **Sliding Window** vs **Prefix Sum + HashMap** vs **Kadane's Algorithm**.
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [ ] **Kadane's Algorithm Deep-Dive:**
  - Local vs. Global max tracking: $localMax = \max(nums[i], localMax + nums[i])$, $globalMax = \max(globalMax, localMax)$.
  - Invariant proof: $localMax$ is strictly the maximum subarray ending exactly at index $i$.
  - Extension to Circular Maximum Subarray (LC 918): $\max(\text{Kadane}(nums), \text{TotalSum} - \text{KadaneMin}(nums))$ with edge case when all numbers are negative.
- [ ] **Practice:**
  - [LeetCode 53] Maximum Subarray (Medium) — *canonical Kadane's algorithm*
  - [LeetCode 918] Maximum Sum Circular Subarray (Medium) — *Kadane max + Kadane min inverted*
  - [LeetCode 424] Longest Repeating Character Replacement (Medium)
  - [LeetCode 904] Fruit Into Baskets (Medium) — *at most 2 distinct elements*
- [ ] **Rest / Catchup:** Re-solve any problem that took $> 35$ minutes earlier this week.

---

### 🟣 WEEK 3: String Fundamentals & Classic String Patterns
*Theme: Character arrays, immutability, frequency arrays, palindromes, and string manipulation.*

#### Day 15: String Memory Internals, Character Arrays & From-Scratch Mutable String Buffer (StringBuilder)
- [ ] **Theory:** String immutability in managed languages (C#, Java, Python), heap allocation cost of string concatenation in loops ($O(N^2)$ trap), `StringBuilder` amortized append, ASCII (`0..127`) vs Unicode, `int[26]` frequency arrays (`c - 'a'`).
- [ ] **From-Scratch Implementations:**
  - **Mutable String Buffer (`CustomStringBuilder`)**: Growable mutable `char[]` buffer, geometric capacity doubling, in-place index manipulation, zero-allocation slicing with `ReadOnlySpan<char>`, and amortized $O(1)$ character/string appending.
- [ ] **Operations:** Append(string), Append(char), Append(int), Append(ReadOnlySpan<char>), Insert, Remove, Clear, ToString.
- [ ] **Core Problems:**
  - [LeetCode 387] First Unique Character in a String (Easy)
  - [LeetCode 383] Ransom Note (Easy)
  - [LeetCode 49] Group Anagrams (Medium) — *key generation: sorted string vs frequency tuple*
- [ ] **Daily Checkpoint:** Why is `s += c` inside a loop of length $N$ an $O(N^2)$ operation, and how does `StringBuilder` fix it? Why does `CustomStringBuilder` use a contiguous `char[]` buffer while .NET `StringBuilder` uses a linked chunk of buffers?

#### Day 16: Two-Pointer String Patterns & Palindromes
- [ ] **Theory:** Outside-in palindrome verification vs Inside-out palindrome expansion. Handling non-alphanumeric skips.
- [ ] **Core Problems:**
  - [LeetCode 125] Valid Palindrome (Easy) — *ignoring case & non-alphanumeric*
  - [LeetCode 680] Valid Palindrome II (Easy) — *at most 1 deletion allowed*
  - [LeetCode 5] Longest Palindromic Substring (Medium) — *expand around centers approach*
- [ ] **Daily Checkpoint:** Why are there $2N - 1$ possible palindrome centers in a string of length $N$?

#### Day 17: Subsequences vs Substrings
- [ ] **Theory:** Definitions: Substring (contiguous) vs Subsequence (relative order preserved, not necessarily contiguous) vs Subset (order does not matter).
- [ ] **Core Problems:**
  - [LeetCode 392] Is Subsequence (Easy) — *two pointers greedy matching*
  - [LeetCode 792] Number of Matching Subsequences (Medium) — *multi-pointer / bucket optimization*
  - [LeetCode 524] Longest Word in Dictionary through Deleting (Medium)
- [ ] **Daily Checkpoint:** When checking $K$ candidate subsequences against one long text of length $N$, why is linear scan inefficient and what data structure helps?

#### Day 18: String Transformation, Compression & Parsing
- [ ] **Theory:** In-place string mutation (via `char[]`), run-length encoding logic, handling boundary terminations.
- [ ] **Core Problems:**
  - [LeetCode 443] String Compression (Medium) — *read pointer, write pointer, count calculation*
  - [LeetCode 151] Reverse Words in a String (Medium) — *clean spaces + reverse entire string + reverse each word*
  - [LeetCode 14] Longest Common Prefix (Easy)
- [ ] **Daily Checkpoint:** How does the reverse-all-then-reverse-each-word trick solve LeetCode 151 in $O(1)$ auxiliary space?

#### Day 19: Anagrams, Rolling Counts & Edge Cases
- [ ] **Theory:** Comparing frequency state: array equality (`SequenceEqual`) vs diff counters. Substring matching edge cases (empty strings, single characters, repeated characters).
- [ ] **Core Problems:**
  - [LeetCode 242] Valid Anagram (Easy)
  - [LeetCode 451] Sort Characters By Frequency (Medium) — *bucket sort on counts*
  - [LeetCode 8] String to Integer (atoi) (Medium) — *handling whitespace, signs, and 32-bit integer overflow*
- [ ] **Daily Checkpoint:** How do you test for 32-bit integer overflow *before* multiplying by 10 and adding the next digit?

#### Day 20: Master Review & Pattern Cross-Mapping
- [ ] **Review:** Complete the **Master Array & String Code Template Sheet** (below).
- [ ] **Integration Challenge:**
  - [LeetCode 340] Longest Substring with At Most K Distinct Characters (Medium)
  - [LeetCode 1047] Remove All Adjacent Duplicates In String (Easy) — *two-pointer or stack-pointer approach*
- [ ] **Checkpoint:** Review your Error Log for all 3 weeks. Highlight the top 3 mistakes you made repeatedly.

#### Day 21: Week 1–3 Milestone Assessment (Mock Interview)
- [ ] 🎙️ **Spoken Synthesis Mastery:** Verbally deliver the weekly Multi-Topic Synthesis Drill in ≤ 60 seconds with zero notes.
- [ ] **Conditions:** 45-minute strict timer, no IDE auto-complete, talk out loud, state brute-force first, analyze time & space.
- [ ] **Problem 1 (20m):** LeetCode 167 (Two Sum II) or LeetCode 209 (Min Size Subarray Sum)
- [ ] **Problem 2 (25m):** LeetCode 3 (Longest Substring Without Repeating Characters) or LeetCode 560 (Subarray Sum Equals K)
- [ ] **Self-Grading:**
  - Did I explain my approach before coding?
  - Did I state time and space complexity correctly?
  - Did I trace code with a small test case before finishing?
  - Did I catch boundary/empty input edge cases?

---

## 🛠️ Canonical Code Templates (Ready for Reference)

### 1. Opposite-Ends Two Pointers
```csharp
public int[] TwoSumSorted(int[] numbers, int target) {
    int left = 0, right = numbers.Length - 1;
    while (left < right) {
        int sum = numbers[left] + numbers[right];
        if (sum == target) return new int[] { left + 1, right + 1 };
        else if (sum < target) left++;
        else right--;
    }
    return new int[0];
}
```

### 2. Fast / Slow (Reader / Writer) Pointer
```csharp
public int RemoveDuplicates(int[] nums) {
    if (nums.Length == 0) return 0;
    int write = 1;
    for (int read = 1; read < nums.Length; read++) {
        if (nums[read] != nums[read - 1]) {
            nums[write] = nums[read];
            write++;
        }
    }
    return write;
}
```

### 3. Dynamic Sliding Window (Variable Size)
```csharp
public int MinSubArrayLen(int target, int[] nums) {
    int left = 0, currentSum = 0, minLength = int.MaxValue;
    for (int right = 0; right < nums.Length; right++) {
        currentSum += nums[right]; // 1. Expand window

        while (currentSum >= target) { // 2. Shrink window while valid
            minLength = Math.Min(minLength, right - left + 1);
            currentSum -= nums[left];
            left++;
        }
    }
    return minLength == int.MaxValue ? 0 : minLength;
}
```

### 4. 1D Prefix Sum with Hash Map
```csharp
public int SubarraySum(int[] nums, int k) {
    var prefixCount = new Dictionary<int, int>();
    prefixCount[0] = 1; // Base case: prefix sum of 0 appears once

    int currentSum = 0, totalMatches = 0;
    foreach (int num in nums) {
        currentSum += num;
        if (prefixCount.TryGetValue(currentSum - k, out int count)) {
            totalMatches += count;
        }
        prefixCount[currentSum] = prefixCount.GetValueOrDefault(currentSum, 0) + 1;
    }
    return totalMatches;
}
```

### 5. From-Scratch Dynamic Array (`DynamicArray<T>`)
```csharp
public class DynamicArray<T> : IEnumerable<T> {
    private const int DefaultCapacity = 4;
    private T[] _items;
    private int _size;
    private int _version;

    public DynamicArray(int capacity = DefaultCapacity) {
        if (capacity < 0) throw new ArgumentOutOfRangeException(nameof(capacity));
        _items = capacity == 0 ? Array.Empty<T>() : new T[capacity];
        _size = 0;
    }

    public int Count => _size;
    public int Capacity => _items.Length;

    public T this[int index] {
        get {
            if ((uint)index >= (uint)_size) throw new ArgumentOutOfRangeException(nameof(index));
            return _items[index];
        }
        set {
            if ((uint)index >= (uint)_size) throw new ArgumentOutOfRangeException(nameof(index));
            _items[index] = value;
            _version++;
        }
    }

    public void Add(T item) {
        if (_size == _items.Length) EnsureCapacity(_size + 1);
        _items[_size++] = item;
        _version++;
    }

    public void Insert(int index, T item) {
        if ((uint)index > (uint)_size) throw new ArgumentOutOfRangeException(nameof(index));
        if (_size == _items.Length) EnsureCapacity(_size + 1);
        if (index < _size) Array.Copy(_items, index, _items, index + 1, _size - index);
        _items[index] = item;
        _size++;
        _version++;
    }

    public void RemoveAt(int index) {
        if ((uint)index >= (uint)_size) throw new ArgumentOutOfRangeException(nameof(index));
        _size--;
        if (index < _size) Array.Copy(_items, index + 1, _items, index, _size - index);
        _items[_size] = default(T)!; // Prevent GC reference loitering
        _version++;
    }

    public bool Remove(T item) {
        int idx = IndexOf(item);
        if (idx >= 0) { RemoveAt(idx); return true; }
        return false;
    }

    public int IndexOf(T item) {
        var comparer = EqualityComparer<T>.Default;
        for (int i = 0; i < _size; i++) {
            if (comparer.Equals(_items[i], item)) return i;
        }
        return -1;
    }

    public void Clear() {
        Array.Clear(_items, 0, _size);
        _size = 0;
        _version++;
    }

    private void EnsureCapacity(int minCapacity) {
        int newCap = _items.Length == 0 ? DefaultCapacity : _items.Length * 2;
        if (newCap < minCapacity) newCap = minCapacity;
        T[] newArr = new T[newCap];
        if (_size > 0) Array.Copy(_items, newArr, _size);
        _items = newArr;
    }

    public IEnumerator<T> GetEnumerator() {
        int version = _version;
        for (int i = 0; i < _size; i++) {
            if (version != _version) throw new InvalidOperationException("Collection modified during iteration.");
            yield return _items[i];
        }
    }
    System.Collections.IEnumerator System.Collections.IEnumerable.GetEnumerator() => GetEnumerator();
}
```

### 6. From-Scratch Mutable String Buffer (`CustomStringBuilder`)
```csharp
public class CustomStringBuilder {
    private const int DefaultCapacity = 16;
    private char[] _buffer;
    private int _length;

    public CustomStringBuilder(int capacity = DefaultCapacity) {
        _buffer = new char[Math.Max(capacity, DefaultCapacity)];
        _length = 0;
    }

    public int Length => _length;
    public int Capacity => _buffer.Length;

    public CustomStringBuilder Append(string? value) {
        if (string.IsNullOrEmpty(value)) return this;
        EnsureCapacity(_length + value.Length);
        value.CopyTo(0, _buffer, _length, value.Length);
        _length += value.Length;
        return this;
    }

    public CustomStringBuilder Append(char c) {
        EnsureCapacity(_length + 1);
        _buffer[_length++] = c;
        return this;
    }

    public CustomStringBuilder Append(ReadOnlySpan<char> span) {
        if (span.IsEmpty) return this;
        EnsureCapacity(_length + span.Length);
        span.CopyTo(_buffer.AsSpan(_length));
        _length += span.Length;
        return this;
    }

    public override string ToString() => new string(_buffer, 0, _length);

    private void EnsureCapacity(int minCapacity) {
        if (_buffer.Length >= minCapacity) return;
        int newCap = Math.Max(_buffer.Length * 2, minCapacity);
        char[] newBuf = new char[newCap];
        Array.Copy(_buffer, newBuf, _length);
        _buffer = newBuf;
    }
}
```

---

## ⚙️ Core Operations & Internal Logic Deep-Dive: Dynamic Array & Linear Buffer Mechanics

To ensure mastery beyond surface-level syntax and LeetCode pattern recognition, dynamic array (`List<T>`) and contiguous buffer operations are codified across the **5-Dimension Operational Standard**:

### 1. Geometric Buffer Resizing & Amortized Growth Mechanics (`Add(T item)`)

```
   [FULL BUFFER: Capacity=4, Count=4]
   Index:     0      1      2      3
   _items ──► [10] ─ [20] ─ [30] ─ [40]   ──► (Add(50) triggers overflow)
                               │
               ┌───────────────┴───────────────┐
               ▼                               ▼
   [STEP 1: Heap Allocation]        [STEP 2: Bulk Block Copy]
   newItems (Cap=8)                 newItems:
   [ ][ ][ ][ ][ ][ ][ ][ ]         [10][20][30][40][ ][ ][ ][ ]
                               │
                               ▼
   [STEP 3: Reference Swing & GC Gen 0 Eviction]
   _items ──► [10][20][30][40][50][ ][ ][ ]  (Count=5, Cap=8)
   (Old buffer unrooted ──► GC Gen 0 sweeps on next collection)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Appends `item` to logical index `_size`. If `_size == _items.Length`, expands buffer to $\max(4, 2 \times \text{Capacity})$ before insertion.
  - *Preconditions:* `_items != null`, `0 <= _size <= _items.Length`.
  - *Postconditions:* `_items[_size - 1] == item`, logical size incremented by 1, `_version` incremented.
  - *Complexity:* Amortized $O(1)$ time, Worst-Case $\Theta(N)$ time (when resizing triggers); Auxiliary Space: $O(1)$ in-place when capacity exists, temporary $\Theta(N)$ on the managed heap during reallocation.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Capacity Check:* Compare logical count `_size` with physical buffer capacity `_items.Length`.
  2. *Branch A (`_size < _items.Length`):* Directly assign `_items[_size++] = item; _version++; return;`.
  3. *Branch B (`_size == _items.Length` - Resizing Path):*
     - Compute `newCapacity = _items.Length == 0 ? 4 : _items.Length * 2`.
     - Guard against integer overflow: `if ((uint)newCapacity > Array.MaxLength) newCapacity = Array.MaxLength;`.
     - Allocate fresh array on CLR Managed Heap: `T[] newItems = new T[newCapacity];`.
     - Execute high-throughput block copy: `Array.Copy(_items, 0, newItems, 0, _size);` (calls optimized unmanaged `memmove` under the hood).
     - Swing the reference: `_items = newItems;`.
     - Assign new element: `_items[_size++] = item; _version++;`.
     - Old buffer loses its only GC root reference and becomes immediately eligible for Gen 0 reclamation.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  [STATE 0: Pre-condition - Saturated Buffer (Count=4, Cap=4)]
  _items ────────► [ 0xAA01 ] ──► [ 10 | 20 | 30 | 40 ]
  
  [STATE 1: Allocation & Unmanaged memmove Block Copy]
  newItems ──────► [ 0xBB02 ] ──► [ 10 | 20 | 30 | 40 |  0 |  0 |  0 |  0 ]
  _items ────────► [ 0xAA01 ] ──► [ 10 | 20 | 30 | 40 ]
  
  [STATE 2: Reference Swing & Element Append (Count=5, Cap=8)]
  _items ────────► [ 0xBB02 ] ──► [ 10 | 20 | 30 | 40 | 50 |  0 |  0 |  0 ]
  (Dangling 0xAA01 has 0 roots ──► Marked dead for Gen 0 GC sweep)
  ```
- **Dimension 4 (Invariant Preservation Proof - Potential Method):**
  - Define the potential function $\Phi(D) = 2 \cdot \text{size} - \text{capacity}$.
  - *Base Validity:* Immediately after doubling, $\text{capacity} = 2 \cdot \text{size} \implies \Phi = 2 \cdot \text{size} - 2 \cdot \text{size} = 0 \ge 0$.
  - *Saturation State:* Immediately before doubling, $\text{capacity} = \text{size} \implies \Phi = 2 \cdot \text{size} - \text{size} = \text{size} \ge 0$.
  - *Case 1 (Append without resize):* Actual cost $c_i = 1$. Change in potential $\Delta\Phi = (2(\text{size}+1) - \text{cap}) - (2\cdot\text{size} - \text{cap}) = 2$.
    $$\hat{c}_i = c_i + \Delta\Phi = 1 + 2 = 3 = O(1)$$
  - *Case 2 (Append with doubling from $N$ to $2N$):* Actual cost $c_i = N + 1$ (copying $N$ elements + inserting new item).
    $$\Delta\Phi = \Phi_{new} - \Phi_{old} = (2(N+1) - 2N) - N = 2 - N$$
    $$\hat{c}_i = c_i + \Delta\Phi = (N + 1) + (2 - N) = 3 = O(1)$$
  - Since the amortized cost $\hat{c}_i$ is bounded by a constant ($3$) in all operations, any sequence of $M$ appends takes $O(M)$ total time.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Condition | Internal Behavior | Correctness Guarantee |
  | :--- | :--- | :--- |
  | **Empty Buffer (`Cap=0`)** | Initial allocation selects default capacity 4 | Avoids thrashing allocations of sizes 1, 2, 3 |
  | **`Array.MaxLength` Reach** | Capacity clamped to $2^{31} - 57$ (CLR array limit) | Prevents arithmetic overflow to negative capacity |
  | **Reference Type Generics** | Old buffer reference copy blits 8-byte pointer | Managed objects are not deep-copied; reference targets remain identical |
  | **Struct Type Generics** | Raw memory blit via CPU vector registers (`memmove`) | Bitwise identical values copied without GC header overhead |

---

### 2. Contiguous Memory Shifts: In-Place `InsertAt` and `RemoveAt`

```
   InsertAt(1, 99) on [10, 20, 30, 40]
   1. Shift right [1..3] to [2..4]:   [10] [ HOLE ] [20] [30] [40]
   2. Assign slot 1:                  [10] [  99  ] [20] [30] [40]

   RemoveAt(1) on [10, 99, 20, 30, 40]
   1. Shift left [2..4] to [1..3]:    [10] [  20  ] [30] [40] [40]
   2. Clear tail slot default(T)!:    [10] [  20  ] [30] [40] [null]  (Prevents GC loitering!)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract `Insert(i, item)`:* Shifts elements in range $[i \dots \text{size}-1]$ rightward by 1 slot and writes `item` at physical index $i$.
  - *Contract `RemoveAt(i)`:* Shifts elements in range $[i+1 \dots \text{size}-1]$ leftward by 1 slot, zeroes the retired slot `_items[_size - 1] = default(T)!`, and decrements `_size`.
  - *Complexity:* Time: $O(N - i)$ element moves ($\Theta(N)$ worst-case at $i = 0$, $\Theta(1)$ best-case at $i = \text{size}$); Auxiliary Space: strict $O(1)$.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Unsigned Bounds Checking:*
     - For `Insert`: `if ((uint)index > (uint)_size) throw new ArgumentOutOfRangeException();`
     - For `RemoveAt`: `if ((uint)index >= (uint)_size) throw new ArgumentOutOfRangeException();`
  2. *Insert Logic Flow:*
     - If `_size == _items.Length`, call `EnsureCapacity(_size + 1)`.
     - If `index < _size`, execute backward memory shift: `Array.Copy(_items, index, _items, index + 1, _size - index);`.
     - Assign: `_items[index] = item; _size++; _version++;`.
  3. *RemoveAt Logic Flow:*
     - Decrement logical count: `_size--;`.
     - If `index < _size`, execute forward memory shift: `Array.Copy(_items, index + 1, _items, index, _size - index);`.
     - **GC Memory Neutralization (Loitering Prevention):** Assign `_items[_size] = default(T)!;` (for reference types, zeroes the 8-byte pointer to break GC root reachability; for value types, zeroes the struct bytes).
     - Invalidate active enumerators: `_version++;`.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  [OPERATION: RemoveAt(index: 1) on size=5 buffer]
  Before:
  Index:     0       1       2       3       4
  Array:  [ "A" ] [ "B" ] [ "C" ] [ "D" ] [ "E" ]    (size = 5)
  
  Step 1: Array.Copy(_items, 2, _items, 1, 3) - Leftward Block Shift:
  Index:     0       1       2       3       4
  Array:  [ "A" ] [ "C" ] [ "D" ] [ "E" ] [ "E" ]    (Duplicate ghost at tail!)
  
  Step 2: Clear retired tail slot (_items[4] = default!):
  Index:     0       1       2       3       4
  Array:  [ "A" ] [ "C" ] [ "D" ] [ "E" ] [ null ]   (size = 4, GC root severed!)
  ```
- **Dimension 4 (Invariant Preservation Proof - Contiguity Law):**
  - *Contiguity Invariant:* In a dynamic array, the logical element at index $k \in [0, \text{size}-1]$ MUST reside at physical address $\text{BaseAddress} + k \cdot \text{sizeof}(T)$.
  - In `Insert(i, item)`, after shifting elements at $[i \dots \text{size}-1]$ by $+1$, the vacant physical slot $i$ is populated by `item`. Any element previously at logical $k \ge i$ is now at $k+1$.
  - In `RemoveAt(i)`, elements at $[i+1 \dots \text{size}-1]$ are shifted to $[i \dots \text{size}-2]$. The contiguous address calculation $\text{Base} + k \cdot \text{sizeof}(T)$ remains strictly valid for all $k \in [0, \text{size}-1]$.
  - The invariant is preserved without gaps or internal memory fragmentation.
- **Dimension 5 (Edge Case Matrix):**
  | Boundary Scenario | Mechanics & Edge Behavior | Correctness Invariant |
  | :--- | :--- | :--- |
  | **Prepend (`Insert(0, item)`)** | Moves all $N$ elements rightward | Worst-case time $\Theta(N)$; index 0 overwritten cleanly |
  | **Append (`Insert(_size, item)`)** | Zero shifts performed (`_size - index == 0`) | Directly invokes $O(1)$ write |
  | **Remove Head (`RemoveAt(0)`)** | Shifts all $N-1$ elements leftward | Head updated; retired tail nullified |
  | **Remove Tail (`RemoveAt(_size - 1)`)** | Zero shifts performed | Tail slot immediately set to `default(T)!` in $O(1)$ |
  | **Negative / Over Index** | Fast unsigned cast `(uint)index >= (uint)_size` detects negative or out-of-bounds in 1 branch | Throws `ArgumentOutOfRangeException` before memory mutation |

---

### 3. `Span<T>` & `ReadOnlySpan<T>` Zero-Copy Interior Windowing

```
   MANAGED HEAP ARRAY:
   Byte Offsets:  [0..7] [8..15] [16..23] [24..31] [32..39] [40..47]
   int[] array:   [ 100 |  200  |  300   |  400   |  500   |  600  ]
                               ▲                   ▲
                               │                   │
   STACK-ALLOCATED SPAN:       └─── Length = 3 ────┘
   Span<int> slice = array.AsSpan(2, 3);
   ┌────────────────────────────────┐
   │ ref byte _pointer ──► 0x16     │ (Direct interior pointer)
   │ int      _length  ──► 3        │ (Bounds limited to 3 items: 300, 400, 500)
   └────────────────────────────────┘
   (Zero Heap Allocations! Zero GC Pressure! Strict O(1) Slicing!)
```

- **Dimension 1 (Contract & Big-O Bounds):**
  - *Contract:* Provides a type-safe, memory-safe, contiguous view over arbitrary linear memory (managed array, stack memory via `stackalloc`, or native unmanaged memory).
  - *Complexity:* Creation: $\Theta(1)$ time, $0$ bytes heap allocation; Indexing: $\Theta(1)$ direct dereference; Slicing: $\Theta(1)$ pointer arithmetic.
- **Dimension 2 (Step-by-Step Algorithmic Logic & Decision Tree):**
  1. *Interior Pointer Calculation:* Compute interior memory address:
     $$\text{TargetAddress} = \text{BasePointer} + \text{start} \times \text{sizeof}(T)$$
  2. *Bounds Check:* Ensure `(uint)start + (uint)length <= (uint)_length`. If violated, throw `ArgumentOutOfRangeException`.
  3. *Construct `ref struct`:* Package `ByReference<T>(_pointer)` and `_length` into the stack frame.
  4. *Mutation Pass-Through:* Writing `slice[0] = 999` directly modifies the backing storage at `TargetAddress` without intermediate copies.
- **Dimension 3 (Visual ASCII State Transitions):**
  ```
  Heap: [ 10 | 20 | 30 | 40 | 50 | 60 ]
                    ▲           ▲
  Span Slice(2, 2): │           │
  ┌─────────────────┴───────────┤
  │ ByReference: &array[2]      │ (Dereferences directly to 30)
  │ Length:      2              │ (Can only access index 0 -> 30, index 1 -> 40)
  └─────────────────────────────┘
  slice[0] = 777 Mutates Heap Directly:
  Heap: [ 10 | 20 | 777 | 40 | 50 | 60 ]
  ```
- **Dimension 4 (Invariant Preservation Proof - CLR `ref struct` Safety):**
  - *Escape Analysis Law:* In the .NET CLR, `Span<T>` is declared as a `ref struct`.
  - *Structural Invariant:* A `ref struct` can **only** exist on the thread call stack. It can never be boxed, cannot be stored in fields of normal classes or heap objects, cannot be captured in lambda closures, and cannot cross asynchronous `await` boundaries.
  - *Proof of Safety:* Because the span cannot escape the stack frame of its caller, it is mathematically impossible for the span's interior pointer to outlive the memory buffer it references (whether allocated via `stackalloc` on the current frame or pinned on the heap). Dangling pointer dereferences are structurally prevented by the compiler type system.
- **Dimension 5 (Edge Case Matrix):**
  | Scenario | Runtime Behavior | Safety Guarantee |
  | :--- | :--- | :--- |
  | **Empty Slice (`length == 0`)** | Returns `Span<T>.Empty` with null interior pointer and length 0 | Any indexing triggers bounds check failure |
  | **Full Slice (`start == 0, length == len`)** | Pointer points to base address; length equals source length | Zero overhead windowing over entire buffer |
  | **`stackalloc` Backing Memory** | Span points directly into current thread stack frame | Memory deallocated automatically on method exit; zero GC activity |
  | **Sub-slicing (`slice.Slice(1, 1)`)** | Adjusts interior pointer forward by $1 \times \text{sizeof}(T)$ and updates length | Chained $O(1)$ operations with zero intermediate allocations |

---

## ⚠️ Edge Case Checklist for Array & String Problems

Before declaring a solution complete, always test against this mental checklist:
- [ ] **Empty input:** `nums = []`, `s = ""`
- [ ] **Single element:** `nums = [1]`, `s = "a"`
- [ ] **Two elements:** minimum size to trigger two-pointer loops
- [ ] **All identical elements:** `nums = [1, 1, 1, 1]`, `s = "aaaa"`
- [ ] **Already sorted vs Reverse sorted:** `[1, 2, 3]` vs `[3, 2, 1]`
- [ ] **Negative numbers:** does the prefix sum or sliding window assumption break?
- [ ] **Duplicates:** are you double-counting combinations (like in 3Sum)?
- [ ] **Integer overflow:** could `sum` or `product` exceed $2^{31} - 1$?
- [ ] **String casing & special characters:** does problem specify alphanumeric only?

---

## 📈 Personal Progress Tracker

| Week | Focus Area | Problems Solved | Mastered Templates | Confidence (1-5) |
| :--- | :--- | :---: | :---: | :---: |
| **Week 1** | Two Pointers & In-Place Mutation | 0 / 12 | [ ] Opposite [ ] Fast/Slow | ⭐☆☆☆☆ |
| **Week 2** | Prefix Sums & Sliding Window | 0 / 14 | [ ] 1D Prefix [ ] Sliding Win | ⭐☆☆☆☆ |
| **Week 3** | String Patterns & Anagrams | 0 / 12 | [ ] Expand Center [ ] CharMap | ⭐☆☆☆☆ |

---

## 🚀 How to Begin Right Now

1. Pick **Week 1, Day 1**.
2. Read the theory on array memory layout and contiguous indexing.
3. Open **LeetCode 27 (Remove Element)** and apply the **Reader/Writer** fast-slow pointer pattern.
4. When ready for Day 1's detailed walkthrough, prompt:
   `"Let's start Week 1 Day 1: Array Basics and In-Place Traversal."`
