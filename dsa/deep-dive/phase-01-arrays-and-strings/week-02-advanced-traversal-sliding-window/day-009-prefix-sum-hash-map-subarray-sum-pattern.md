---
title: "Week 2 — Day 9: Prefix Sum + Hash Map (The Subarray Sum Pattern)"
---

Welcome to Day 9! Today we study one of the most powerful and high-frequency array patterns asked in Big Tech interviews: **Prefix Sum combined with a Hash Map**.

Yesterday on [Day 8](day-008-prefix-sum-fundamentals-1-d.md), we explored static range sum queries using the property $\text{Sum}(L \dots R) = P[R] - P[L-1]$. Today, we invert that formula to locate sub-arrays dynamically in $O(N)$ time—**even when the array contains negative numbers**, a scenario where sliding window completely collapses.

---

## 1. 🧠 TEACH: The Synthesis of Running Sums and Hash Lookups

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* The **Prefix Sum + Hash Map Pattern** records the frequency or earliest index of cumulative prefix sums in a hash table to find subarrays satisfying exact mathematical conditions.
  - *Core Invariants:* Subarray Difference Invariant: If $P[j] - P[i] = K$, then $P[i] = P[j] - K$; Base Invariant: The hash map must be initialized with `{0: 1}` (or `{0: -1}` for length queries) to account for valid subarrays starting at index 0.
  - *Misconception Check:* Sliding window *cannot* solve LeetCode 560 when the array contains negative numbers. Negative numbers break monotonicity (adding an element can decrease the sum). Prefix Sum + Hash Map works universally regardless of signs.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates the $O(N^2)$ exhaustive search of all possible subarrays $(i, j)$.
  - *Complexity Advantage:* Converts an $O(N^2)$ search into an $O(N)$ single-pass linear scan with $O(N)$ space.
- **3. WHEN:**
  - *When to Choose / Signal Words:* "Subarray sum equals K", "continuous subarray sum divisible by K", "longest subarray with equal number of 0s and 1s" (transform 0 to -1). Signal words: "subarray sum equals k", "contains negative numbers", "count of subarrays".
  - *When to Avoid / Failure Modes:* When space complexity must strictly be $O(1)$ and elements are strictly positive (use variable sliding window instead).
- **4. WHERE:**
  - *Physical CLR Memory:* `Dictionary<long, int>` allocated on managed heap. Resizing triggers Gen 0 GC allocations; initialize dictionary with initial capacity if $N$ is known.
  - *Production Systems:* Distributed stream anomaly detection, transaction balance validation, network traffic packet burst detection.
- **5. WHO:**
  - *Spoken Script:* "When an array contains negative numbers, sliding window fails because sum monotonicity is broken. Instead, I maintain a running prefix sum and query a hash map for how many times $P[j] - K$ has occurred previously. I seed the map with `0: 1` to account for subarrays starting at index 0."
  - *Interviewer Evaluation Lens:* Checks why sliding window fails on negative numbers, proper map initialization with `{0: 1}`, and 64-bit integer overflow protection.
- **6. HOW:**
  - *Cost Model:* Time: $O(N)$ average; Space: $O(N)$ auxiliary space for dictionary.
  - *State Transition Trace:* `nums=[1, -1, 1, 1, 1], K=2 -> map={0:1} -> sum=1: map[1]=1 -> sum=0: count+=map[0-2]=0, map[0]=2 -> sum=1: count+=map[1-2]=0, map[1]=2 -> sum=2: count+=map[2-2]=2 (subarrays found!)`.


### 1.1 Physical Mental Model: The Mountain Altimeter & The Ghost Footprint Registry

When an array contains negative numbers, sliding windows fail because elevation fluctuates up and down. The Subarray Sum Equals $K$ pattern (LeetCode 560) solves this via an Altimeter and a Logbook:

```
       ======================================================================
         PHYSICAL ANALOGY: ALTIMETER ELEVATION & THE GHOST FOOTPRINT
       ======================================================================

       You are hiking an undulating mountain trail.
       Current standing altitude: 1,200 meters (Current Running Sum P[j]).
       Target elevation gain:     K = 500 meters.

       Altitude
        1200m |                                           (YOU ARE HERE!)
              |                                                 ^
         700m |    [Ghost Footprint 1]       [Ghost Footprint 2]|
              |             ^                         ^         | Gained 500m!
           0m |-[Start]-----+-------------------------+---------+----->
              Mile 0      Mile 2                    Mile 5    Mile 8

       QUESTION: How many continuous trail sections ending HERE gained 500m?
       Formula: CurrentAlt - PastAlt = K  ===>  PastAlt = CurrentAlt - K
                                                PastAlt = 1200 - 500 = 700m!

       Check your Logbook (Dictionary):
       "How many times did my altimeter read 700m in the past?"
       If the logbook says: { 700m : 2 times }, that means there are EXACTLY
       2 valid trail hikes ending right where you stand!
```

```
       ======================================================================
         ⚠️ THE TRAILHEAD INVARIANT: PRE-SEED {0 : 1} IN THE LOGBOOK!
       ======================================================================

       Before taking your first step (Mile 0), your altitude is 0 meters.
       You MUST log: `prefixMap[0] = 1;`
       
       Why? If your very first step climbs 500m, target PastAlt = 500 - 500 = 0.
       Without {0 : 1}, you would fail to recognize the hike that started at the trailhead!
```

---

### 1.2 The Critical Dilemma: Why Sliding Window Fails on Negative Numbers

Consider this problem:
> *Find the number of continuous subarrays that sum to $K = 5$.*
> `nums = [ 2, 3, -4, 4, 1, -1, 5 ]`

If you attempt to use a **Sliding Window** (Two Pointers moving right):
- When `currentSum < 5`, you expand `right++` assuming the sum will increase.
- But what if `nums[right]` is **negative** (e.g. $-4$)? The sum **decreases**!
- When `currentSum > 5`, you shrink `left++` assuming the sum will decrease.
- But what if `nums[left]` is **negative**? Subtracting a negative number **increases** the sum!

```
Sliding Window relies on MONOTONICITY:
  Expand right  ──> Sum strictly non-decreasing (requires nums[i] >= 0)
  Shrink left   ──> Sum strictly non-increasing (requires nums[i] >= 0)

With negative numbers, monotonicity is DESTROYED.
Greedy expansion and contraction no longer work!
```

---

### 1.2 The Algebraic Inversion: Two Sum on Prefix Sums

Recall the definition of a contiguous subarray sum from index $i$ to $j$:

$$\sum_{k=i}^{j} \text{nums}[k] = P[j] - P[i - 1] = K$$

Now, apply elementary algebra to isolate the unknown historical prefix:

$$P[i - 1] = P[j] - K$$

```
                                  Standing at index j
                                  Current running sum: P[j]
                                           ▼
┌──────────────────────────────────────────┬────────────────────────┐
│              nums[0 .. i-1]              │      nums[i .. j]      │
└──────────────────────────────────────────┴────────────────────────┘
◄────────── Prefix P[i-1] ────────────────►◄────── Subarray Sum ────►
          Target: Must equal (P[j] - K)                  Target: K
```

**The Core Epiphany:**
> As we iterate through the array and maintain the running sum $P[j]$, we do not search forward for what comes next. Instead, we look **backward** and ask:
>
> *"How many times have we previously seen a prefix sum equal to $(P[j] - K)$?"*

Every prior occurrence of $(P[j] - K)$ marks the start of a valid subarray ending exactly at $j$ that sums to $K$. By recording historical prefix sum frequencies in a **Hash Map**, this query takes **$O(1)$** time!

---

### 1.3 The Two Types of Hash Map Storage

Depending on what the problem asks for, the value stored in the Hash Map changes:

| Problem Goal | Hash Map Key | Hash Map Value | Action on Match |
| :--- | :--- | :--- | :--- |
| **Count total subarrays** (LC 560, LC 974) | `prefixSum` | **Frequency count** (`int`) | `totalCount += map[prefixSum - K]` |
| **Maximize subarray length** (LC 525, LC 325) | `prefixSum` | **First (earliest) index** (`int`) | `maxLen = Math.Max(maxLen, j - map[prefixSum - K])` |

> [!IMPORTANT]
> When maximizing length, **never overwrite** an existing key in the map! To maximize $j - i$, you want $i$ to be as small (as far to the left) as possible.

---

### 1.4 The Base Case Trap: Why Initialize `{0: 1}` or `{0: -1}`?

What happens if a subarray starting from the very first element (index $0$) sums to $K$?
- Let `nums = [5]`, $K = 5$.
- At index $j = 0$, $P[0] = 5$.
- We calculate target: $P[j] - K = 5 - 5 = 0$.
- If our map has no record of `0`, we will look up `map[0]`, find nothing, and fail to count the valid subarray `nums[0 .. 0]`!

```
Rule for Count Problems:
Initialize map[0] = 1.
Meaning: "A prefix sum of 0 has occurred 1 time before any elements were inspected (the empty prefix)."

Rule for Max Length Problems:
Initialize map[0] = -1.
Meaning: "A prefix sum of 0 conceptually occurs at dummy index -1. If P[j] == 0, the length is j - (-1) = j + 1."
```

---

### 1.5 ⚙️ Core Operations Deep-Dive: Prefix Complement Hash Table Lookup & Remainder Equivalence

#### Dimension 1: Operation Contract & Big-O Bounds

##### Hash-Accelerated Prefix Primitives (`SubarraySum`, `FindMaxLength`, `CheckSubarraySum`)
- **Signatures:**
  - `public int SubarraySum(int[] nums, int k)`: Counts contiguous subarrays with exact sum $k$ in single pass via complement frequency map.
  - `public int FindMaxLength(int[] nums)`: Maximizes contiguous subsegment with equal 0s and 1s by mapping 0 to -1 and recording earliest prefix index.
  - `public bool CheckSubarraySum(int[] nums, int k)`: Determines existence of contiguous subarray of length $\ge 2$ whose sum is a multiple of $k$.
- **Preconditions:**
  - Arrays may contain positive, zero, and negative values ($nums[i] \in [-10^4, 10^4]$).
  - Length $N \ge 1$.
- **Postconditions:**
  - `SubarraySum`: Count reflects all pairs $(i, j)$ satisfying $P[j] - P[i] = k$ where $i < j$.
  - Hash map records historical prefix sums without mutating the input array.
- **Complexity Bounds:**

| Operation | Time Complexity | Auxiliary Space | Hash Operations | In-Place? |
| :--- | :--- | :--- | :--- | :--- |
| **`SubarraySum`** | $O(N)$ average / $O(N^2)$ worst | $O(N)$ auxiliary hash table | $N$ lookups, $N$ inserts | No |
| **`FindMaxLength`** | $O(N)$ average | $O(N)$ | Earliest index preserved | No |
| **`CheckSubarraySum`** | $O(N)$ average | $O(\min(N, k))$ | Modulo remainder map | No |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
               Prefix Complement Hash Map Counting (`SubarraySum`)
                                       │
                      [runningSum = 0; count = 0;
                       map = new Dictionary(); map[0] = 1]
                                       │
                      ┌────────────────┴────────────────┐
                      ▼                                 │
                   [i < n?]                             │
                      │                                 │
           ┌──────────┴──────────┐                      │
          YES                    NO                     │
           │                     │                      │
  [runningSum += nums[i];        └──────────────► [Return count]
   complement = runningSum - k]
           │
           ▼
  [map.ContainsKey(complement)?]
           │
     ┌─────┴─────┐
    YES          NO
     │           │
[count +=        │
 map[complement]]│
     │           │
     └─────┬─────┘
           ▼
   [map[runningSum] =
    map.GetValueOrDefault(runningSum) + 1;
    i++]
           │
           └──► Loop back to [i < n?]
```

---

#### Dimension 3: Visual ASCII State Transitions

##### 1. Hash Table Frequency Evolution (`nums = [1, 2, 3, -2, 1, 2], k = 3`)
```
Base State: map = { 0: 1 }, count = 0

i=0 (val 1): runningSum = 1.
  complement = 1 - 3 = -2 (Not in map).
  map[1] = 1.

i=1 (val 2): runningSum = 3.
  complement = 3 - 3 = 0.
  0 is in map (freq 1)! count += 1 (counts subarray nums[0..1]: [1, 2]).
  map[3] = 1.

i=2 (val 3): runningSum = 6.
  complement = 6 - 3 = 3.
  3 is in map (freq 1)! count += 1 (counts subarray nums[2..2]: [3]).
  map[6] = 1.

i=3 (val -2): runningSum = 4.
  complement = 4 - 3 = 1.
  1 is in map (freq 1)! count += 1 (counts subarray nums[1..3]: [2, 3, -2]).
  map[4] = 1.
```

##### 2. Max Length Earliest-Index Invariant (`nums = [0, 1, 0, 1]`, mapped `0 -> -1`)
```
Mapped: [ -1, 1, -1, 1 ]
Base State: map = { 0: -1 }, maxLen = 0

i=0 (val -1): sum = -1. Not in map -> map[-1] = 0.
i=1 (val +1): sum = 0. In map! Earliest index = -1.
  len = 1 - (-1) = 2. maxLen = max(0, 2) = 2. (DO NOT overwrite map[0]!).
i=2 (val -1): sum = -1. In map! Earliest index = 0.
  len = 2 - 0 = 2. maxLen = 2. (DO NOT overwrite map[-1]!).
i=3 (val +1): sum = 0. In map! Earliest index = -1.
  len = 3 - (-1) = 4. maxLen = max(2, 4) = 4.
Global max length = 4 (entire array)!
```

---

#### Dimension 4: Invariant Preservation Proof

##### Theorem 1: Prefix Complement Algebraic Equivalence
Let $P[k] = \sum_{m=0}^k nums[m]$ be the prefix sum at index $k$, with $P[-1] = 0$.
A contiguous subarray $nums[i .. j]$ (where $0 \le i \le j < N$) has sum equal to $K$ if and only if:
$$\sum_{m=i}^j nums[m] = P[j] - P[i - 1] = K$$
Rearranging the algebraic relation:
$$P[i - 1] = P[j] - K$$
1. At step $j$, $P[j]$ is fixed. The count of valid subarrays ending at index $j$ with sum $K$ is strictly equal to the number of prior indices $i - 1 < j$ that produced prefix sum $P[j] - K$.
2. Because the hash table records prefix occurrences sequentially from index $-1$ up to $j - 1$, `map[P[j] - K]` returns the exact multiplicity of such prefixes.
3. Adding `map[P[j] - K]` to `count` accounts for all valid subarrays ending at $j$ with zero double-counting and zero omissions.

##### Theorem 2: Base Case Dummy Sentinel Necessity
- Consider a valid subarray spanning from the first element: $nums[0 .. j]$ with sum $K$.
- Then $P[j] = K$, requiring complement lookup $P[j] - K = K - K = 0$.
- The prefix preceding index 0 is the empty prefix with sum 0.
- Pre-populating `map[0] = 1` represents the unique empty prefix prior to array entry.
- Without `map[0] = 1`, all valid subarrays starting at index 0 would be erroneously omitted.
- Similarly, for max length, setting `map[0] = -1` yields length $j - (-1) = j + 1$, matching the exact cardinal length of $nums[0 .. j]$.

---

#### Dimension 5: Edge Case Matrix

| Edge Case | State / Input | Algorithmic Mechanism | Invariant Preservation |
| :--- | :--- | :--- | :--- |
| **Target Sum Zero ($K = 0$)** | Subarrays sum to 0 | Complement is $P[j] - 0 = P[j]$; counts duplicate prefix sums | Correctly detects zero-sum loops |
| **All Negative Values** | `[-1, -2, -3]`, $K = -3$ | Monotonicity fails for sliding window; hash map handles cleanly | Correctly finds `[-1, -2]` and `[-3]` |
| **First Element Equals $K$** | `nums[0] == K` | $P[0] - K = 0$; matched against initial `map[0] = 1` | Subarray `[0..0]` counted immediately |
| **Max Length Duplicate Prefix** | Same prefix sum appears at $i_1 < i_2$ | Condition `if (!map.ContainsKey(sum))` retains $i_1$ | Preserves earliest index to maximize span $j - i_1$ |
| **Modulo $K$ Negative Remainder** | `sum % k < 0` in C# | Normalize via `rem = (sum % k + k) % k` | Maps C# negative modulo to positive ring $[0, K-1]$ |

---

## 2. 🎬 DEMONSTRATE: Problem Walkthroughs

---

### Problem 1: LeetCode 560 — Subarray Sum Equals K (Medium)

> Given an array of integers `nums` and an integer `k`, return the *total number of subarrays whose sum equals to* `k`.
>
> A subarray is a contiguous **non-empty** sequence of elements within an array.

#### Visual Step-by-Step Trace:
Let `nums = [ 1,  2,  3, -2,  1,  2 ]`, `k = 3`.

Initialize:
- `count = 0`
- `runningSum = 0`
- `prefixFreq = { 0: 1 }` (base case)

```
───────────────────────────────────────────────────────────────────────────────
Step 1: i = 0, val = 1
  runningSum = 0 + 1 = 1
  target = runningSum - k = 1 - 3 = -2
  Is -2 in prefixFreq? No (0 times).
  count += 0 -> count = 0
  Record runningSum: prefixFreq[1] = 1
  prefixFreq state: { 0:1, 1:1 }
───────────────────────────────────────────────────────────────────────────────
Step 2: i = 1, val = 2
  runningSum = 1 + 2 = 3
  target = runningSum - k = 3 - 3 = 0
  Is 0 in prefixFreq? YES! (freq = 1).
  count += 1 -> count = 1   [Valid subarray: nums[0..1] -> (1 + 2 = 3)]
  Record runningSum: prefixFreq[3] = 1
  prefixFreq state: { 0:1, 1:1, 3:1 }
───────────────────────────────────────────────────────────────────────────────
Step 3: i = 2, val = 3
  runningSum = 3 + 3 = 6
  target = runningSum - k = 6 - 3 = 3
  Is 3 in prefixFreq? YES! (freq = 1).
  count += 1 -> count = 2   [Valid subarray: nums[2..2] -> (3 = 3)]
  Record runningSum: prefixFreq[6] = 1
  prefixFreq state: { 0:1, 1:1, 3:1, 6:1 }
───────────────────────────────────────────────────────────────────────────────
Step 4: i = 3, val = -2
  runningSum = 6 + (-2) = 4
  target = runningSum - k = 4 - 3 = 1
  Is 1 in prefixFreq? YES! (freq = 1).
  count += 1 -> count = 3   [Valid subarray: nums[1..3] -> (2 + 3 - 2 = 3)]
  Record runningSum: prefixFreq[4] = 1
  prefixFreq state: { 0:1, 1:1, 3:1, 4:1, 6:1 }
───────────────────────────────────────────────────────────────────────────────
Step 5: i = 4, val = 1
  runningSum = 4 + 1 = 5
  target = runningSum - k = 5 - 3 = 2
  Is 2 in prefixFreq? No.
  count += 0 -> count = 3
  Record runningSum: prefixFreq[5] = 1
  prefixFreq state: { 0:1, 1:1, 3:1, 4:1, 5:1, 6:1 }
───────────────────────────────────────────────────────────────────────────────
Step 6: i = 5, val = 2
  runningSum = 5 + 2 = 7
  target = runningSum - k = 7 - 3 = 4
  Is 4 in prefixFreq? YES! (freq = 1).
  count += 1 -> count = 4   [Valid subarray: nums[4..5] -> (1 + 2 = 3)]
  Record runningSum: prefixFreq[7] = 1

Final Result: count = 4.
```

#### Production C# Implementation:
```csharp
public class SolutionSubarraySumEqualsK {
    public int SubarraySum(int[] nums, int k) {
        int count = 0;
        int runningSum = 0;

        // Key: prefix sum, Value: number of times this prefix sum has occurred
        var prefixFreq = new Dictionary<int, int>();

        // Base case: an empty prefix has sum 0 occurring once
        prefixFreq[0] = 1;

        for (int i = 0; i < nums.Length; i++) {
            runningSum += nums[i];

            // If (runningSum - k) exists in history, those prefixes form valid subarrays
            int complement = runningSum - k;
            if (prefixFreq.TryGetValue(complement, out int freq)) {
                count += freq;
            }

            // Add current runningSum to frequency map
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

#### Complexity:
- **Time Complexity:** $O(N)$ — single pass; dictionary lookups and insertions are amortized $O(1)$.
- **Space Complexity:** $O(N)$ — up to $N + 1$ unique prefix sums stored in the dictionary.

---

### Problem 2: LeetCode 525 — Contiguous Array (Medium)

> Given a binary array `nums`, return the *maximum length of a contiguous subarray with an equal number of `0` and `1`*.

#### The Modeling Insight: Transform 0 into -1
If an array contains equal counts of zeroes and ones:
$$\text{count}(1) = \text{count}(0) \iff \text{count}(1) - \text{count}(0) = 0$$

If we replace every `0` with `-1`:
- Adding a `1` increments the sum by $+1$.
- Adding a `0` decrements the sum by $-1$.
- A subarray with equal zeroes and ones will have a sum of **strictly $0$**!

Now the problem simplifies to:
> *"Find the maximum length of a contiguous subarray with sum equal to $0$."*

$$\text{Sum}(i \dots j) = P[j] - P[i - 1] = 0 \iff P[j] = P[i - 1]$$

Whenever we see the **same prefix sum twice**, the elements between the first occurrence and the current index sum to $0$!

#### Visual Trace:
`nums = [ 0,  1,  0,  1,  1,  0 ]`
Converted: `[-1,  1, -1,  1,  1, -1 ]`

Initialize: `firstSeen = { 0: -1 }`, `maxLen = 0`, `runningSum = 0`

| $i$ | `nums[i]` | delta | `runningSum` | `firstSeen` lookup | `maxLen` update | `firstSeen` update |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| **0** | 0 | -1 | -1 | Not found | `maxLen = 0` | Add `-1: 0` |
| **1** | 1 | +1 | 0 | Found at `-1` | $1 - (-1) = \mathbf{2}$ | Already present, keep `0: -1` |
| **2** | 0 | -1 | -1 | Found at `0` | $\max(2, 2 - 0) = \mathbf{2}$ | Already present, keep `-1: 0` |
| **3** | 1 | +1 | 0 | Found at `-1` | $\max(2, 3 - (-1)) = \mathbf{4}$ | Already present, keep `0: -1` |
| **4** | 1 | +1 | +1 | Not found | `maxLen = 4` | Add `1: 4` |
| **5** | 0 | -1 | 0 | Found at `-1` | $\max(4, 5 - (-1)) = \mathbf{6}$ | Already present, keep `0: -1` |

**Result:** `maxLen = 6` (the entire array has three 0s and three 1s).

#### Production C# Implementation:
```csharp
public class SolutionContiguousArray {
    public int FindMaxLength(int[] nums) {
        int maxLen = 0;
        int runningSum = 0;

        // Key: prefix sum, Value: earliest index where this prefix sum occurred
        var firstSeen = new Dictionary<int, int>();

        // Base case: prefix sum 0 occurs before the array starts at index -1
        firstSeen[0] = -1;

        for (int i = 0; i < nums.Length; i++) {
            // Treat 1 as +1, and 0 as -1
            runningSum += (nums[i] == 1) ? 1 : -1;

            if (firstSeen.TryGetValue(runningSum, out int prevIndex)) {
                // Do not update map! Keep earliest index to maximize (i - prevIndex)
                maxLen = Math.Max(maxLen, i - prevIndex);
            } else {
                firstSeen[runningSum] = i;
            }
        }

        return maxLen;
    }
}
```

#### Complexity:
- **Time Complexity:** $O(N)$ — single pass.
- **Space Complexity:** $O(N)$ — auxiliary dictionary.

---

### Problem 3: LeetCode 974 — Subarray Sums Divisible by K (Medium)

> Given an integer array `nums` and an integer `k`, return the *number of non-empty subarrays that have a sum divisible by* `k`.

#### Mathematical Invariant: Modular Arithmetic
A subarray sum $\text{nums}[i \dots j]$ is divisible by $K$ if:

$$(P[j] - P[i - 1]) \pmod K = 0 \iff P[j] \pmod K = P[i - 1] \pmod K$$

If two prefix sums have the exact same remainder modulo $K$, the subarray between them is divisible by $K$!

#### The Negative Modulo Trap in C# / Java / C++:
In C#, `-7 % 5 = -2` (truncated toward zero), whereas mathematical modulo requires remainders to be strictly non-negative: $-7 \equiv 3 \pmod 5$.

If we don't normalize, $-2$ and $3$ won't match even though $(-2) - 3 = -5$ is divisible by 5!

**The Universal Non-Negative Modulo Formula:**
```csharp
int remainder = ((runningSum % k) + k) % k;
```

#### Array Optimization:
Since the remainder is guaranteed to be in $[0, K - 1]$, we do **not even need a `Dictionary`**! We can use a direct `int[k]` frequency array, achieving instant cache-friendly indexing.

#### Production C# Implementation:
```csharp
public class SolutionSubarraySumsDivisibleByK {
    public int SubarraysDivByK(int[] nums, int k) {
        int count = 0;
        int runningSum = 0;

        // Direct array lookup for remainders in [0 .. k - 1]
        int[] remainderFreq = new int[k];

        // Base case: remainder 0 occurs once before processing (empty prefix)
        remainderFreq[0] = 1;

        for (int i = 0; i < nums.Length; i++) {
            runningSum += nums[i];

            // Normalize remainder to range [0 .. k - 1]
            int remainder = ((runningSum % k) + k) % k;

            // Add count of previous prefixes having the same remainder
            count += remainderFreq[remainder];

            // Increment frequency for this remainder
            remainderFreq[remainder]++;
        }

        return count;
    }
}
```

#### Complexity:
- **Time Complexity:** $O(N)$ — single pass with $O(1)$ primitive array operations.
- **Space Complexity:** $O(K)$ — fixed-size array of length $K$.

---

## 3. 🏋️ PRACTICE: Your Daily Challenges

Solve these in order to cement the pattern:

### Problem 1 (The Canonical Classic): LeetCode 560 — Subarray Sum Equals K (Medium)
- **Goal:** Find number of contiguous subarrays summing to $K$.
- **Key Insight:** `target = runningSum - k`. Map stores frequency. Base case `map[0] = 1`.
- **Target Complexity:** $O(N)$ time, $O(N)$ space.

### Problem 2 (Sign Inversion Trick): LeetCode 525 — Contiguous Array (Medium)
- **Goal:** Maximum length of subarray with equal 0s and 1s.
- **Key Insight:** Convert `0` to `-1`. Target sum is $0$. Map stores earliest index. Do not overwrite existing keys.
- **Target Complexity:** $O(N)$ time, $O(N)$ space.

### Problem 3 (Modular Congruence): LeetCode 974 — Subarray Sums Divisible by K (Medium)
- **Goal:** Count subarrays whose sum is a multiple of $K$.
- **Key Insight:** Two prefixes with identical remainders yield a divisible subarray. Remember negative normalization: `((sum % k) + k) % k`.
- **Target Complexity:** $O(N)$ time, $O(K)$ space.

### Bonus Challenge: LeetCode 523 — Continuous Subarray Sum (Medium)
- **Goal:** Subarray of length **at least 2** whose sum is a multiple of $K$.
- **Hint:** Combine the earliest-index map from LC 525 with the remainder logic from LC 974, checking condition `i - map[rem] >= 2`.

---

## 4. 🔗 CONNECT: The Progression of Traversal Patterns

Observe the evolutionary hierarchy:

```
Level 1: Two Sum (Hash Map)
  Target: nums[i] + nums[j] == K  ──►  Look for (K - nums[j]) in map.

Level 2: 1D Prefix Sum (Day 8)
  Range sum: sum(L..R) = P[R] - P[L-1].

Level 3: Subarray Sum via Prefix Sum + Hash Map (Day 9)
  Target: P[j] - P[i-1] == K  ──►  Look for (P[j] - K) in map.
  It is literally Two Sum applied to the cumulative prefix sums!
```

---

## 5. 🎯 Day 9 Checkpoint Questions

Before you jump into coding, verify your intuition:

1. **The Base Case:** If `nums = [3, 4]`, `k = 3`, trace line-by-line what happens at index 0 if `prefixFreq` is initialized empty `{}` vs initialized with `{0: 1}`.
2. **Frequency vs Index:** Why does LeetCode 560 increment map frequencies (`map[sum]++`) on every step, while LeetCode 525 strictly refuses to overwrite an existing key in the map?
3. **Modulo Mechanics:** Why is `(-8 % 5)` problematic in C# for LeetCode 974, and how does `((sum % k) + k) % k` mathematically correct it?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 009 (Week 02)` |
| **Title** | Week 2 — Day 9: Prefix Sum + Hash Map (The Subarray Sum Pattern) |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 02 Advanced Traversal Sliding Window |
| **Direct Prerequisite** | [day-008-prefix-sum-fundamentals-1-d](day-008-prefix-sum-fundamentals-1-d.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for the core algorithm/container structures implemented above.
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
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Pre-size `Dictionary` capacity to $n + 1$, replace `Dictionary<char, int>` with `stackalloc int[128]` for ASCII, and use `CollectionsMarshal.GetValueRefOrAddDefault` to avoid double hashing.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
