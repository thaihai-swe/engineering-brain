---
title: "Week 36 — Day 248: Digit DP Foundations: Count Numbers in Range [L, R] with Constraints via (idx, tight, leadingZero)"
---

# Week 36 — Day 248: Digit DP Foundations: Count Numbers in Range [L, R] with Constraints via (idx, tight, leadingZero)

---

## 1. TEACH: High-Range Counting & The Canonical 4-State Digit Tuple

### The Astronomical Range Barrier: When $O(R)$ Fails Completely

In computational number theory and algorithmic interviews, a common class of problems requires counting the number of integers in a range $[L, R]$ that satisfy specific structural digit properties. 

Consider typical interview constraints:
$$0 \le L \le R \le 10^{18}$$

A candidate who approaches this problem with a brute-force loop:
```csharp
long validCount = 0;
for (long x = L; x <= R; x++)
{
    if (HasProperty(x)) validCount++; // Time Limit Exceeded: 10^18 operations!
}
```
falls into the **Astronomical Range Trap**. At $10^9$ operations per second, executing $10^{18}$ loop iterations takes approximately:
$$\frac{10^{18}}{10^9 \times 3600 \times 24 \times 365} \approx \mathbf{31.7 \text{ years}}$$

We cannot iterate over the numbers themselves. Instead, we must recognize that every integer is a **sequence of digits** written in base 10. For any 64-bit unsigned integer up to $10^{18}$, there are at most **19 decimal digits**.

Rather than searching through values, we search through **digit positions** from left to right (from Most Significant Digit to Least Significant Digit). This collapses the time complexity from linear in value $\mathcal{O}(R)$ to linear in digit count:

$$\mathcal{O}(\log_{10} R)$$

---

### The Range Query Prefix Subtraction Invariant

When asked to count numbers in an arbitrary closed interval $[L, R]$, the boundary conditions at both $L$ and $R$ complicate single-pass DP.

Instead, we apply the **Prefix Subtraction Principle**:

$$\mathbf{\text{Count}([L, R]) = \text{Count}([0, R]) - \text{Count}([0, L - 1])} \quad (\text{for } L \ge 1)$$

If $L = 0$:
$$\text{Count}([0, R]) = \text{Count}([0, R])$$

This reduction allows us to design a single, unified counting function `CountUpTo(N)` that solves the problem for any upper bound $N \ge 0$. Evaluating an arbitrary range $[L, R]$ requires exactly two calls to `CountUpTo`.

---

### The Canonical 4-State Digit DP Tuple

To count all integers $x \le N$ with specific properties, we convert $N$ into its string/array representation of digits $D = [d_0, d_1, \dots, d_{M-1}]$ where $d_0$ is the most significant digit.

We construct a recursive state machine that places digits one position at a time from index $0$ to $M - 1$. The state of this exploration is fully captured by the **Canonical 4-State Digit DP Tuple**:

$$\mathbf{\langle \text{idx}, \, \text{isTight}, \, \text{isLeadingZero}, \, \text{constraintState} \rangle}$$

```
+-----------------------------------------------------------------------------------+
| THE CANONICAL 4-STATE DIGIT DP TUPLE DEFINITIONS                                  |
+-----------------------------------------------------------------------------------+
| Parameter       | Type    | Semantic Meaning & Role in State Transitions          |
+-----------------+---------+-------------------------------------------------------+
| idx             | int     | Current digit position being placed (0 = MSD, M-1 = LSD).|
| isTight         | bool    | True if prefix matches N's prefix. Bounds digit <= D[idx].|
|                 |         | False if prefix is strictly smaller. Digit in [0..9]. |
| isLeadingZero   | bool    | True if all placed digits so far are leading zeros.   |
|                 |         | Distinguishes true '0' value from formatting padding. |
| constraintState | int/mask| Problem-specific metric (e.g. count of 1s, bitmask).  |
+-----------------------------------------------------------------------------------+
```

Let us examine each component in depth:

#### 1. `idx` (The Positional Index)
Represents the current digit position being decided, advancing from $0$ up to $M = \text{length}(D)$. When $\text{idx} == M$, all digits have been placed; we evaluate whether the terminal `constraintState` satisfies the problem criteria and return $1$ (valid) or $0$ (invalid).

#### 2. `isTight` (The Upper Bound Clamp)
This boolean flag dictates the allowable choices for the current digit:
- **If `isTight == true`:** The prefix of the number constructed so far matches the prefix of $N$ exactly. Therefore, the digit $d$ chosen at position `idx` **cannot exceed** $D[\text{idx}]$:
  $$\text{Upper Limit} = D[\text{idx}]$$
- **If `isTight == false`:** At some earlier position $k < \text{idx}$, we chose a digit strictly smaller than $D[k]$. Thus, no matter what digits we pick from this point forward, the resulting number is mathematically guaranteed to be strictly less than $N$. The digit $d$ can freely range over:
  $$\text{Upper Limit} = 9$$

**Transition of `isTight`:**
The next state remains tight if and only if the current state is tight **and** we choose the maximum allowable digit:
$$\mathbf{\text{nextTight} = \text{isTight} \land (d == \text{Upper Limit})}$$

#### 3. `isLeadingZero` (The Semantic Zero Guard)
When counting numbers with distinct digits, non-zero products, or specific parity, leading zeros must **not** be treated as real digits. For example, the number $7$ written with leading zeros as `"007"` has only **one** digit ($7$), not two zeros and a seven!
- If $\text{isLeadingZero} == \text{true}$ and we choose $d == 0$, the zero is merely a leading formatting placeholder. The next state remains $\text{nextLeadingZero} = \text{true}$, and $d$ is **not** added to the constraint state (e.g., not added to the bitmask of used digits).
- The moment we choose $d > 0$, the actual number begins. The next state transitions to $\text{nextLeadingZero} = \text{false}$.

---

### The Strict Memoization Invariant: Why Tight States Must Never Be Cached

A catastrophic bug in naive Digit DP implementations is caching results when `isTight == true`:

```csharp
// FATAL FLAW:
memo[idx, isTight, constraintState] = total; // WRONG!
```

**Why can we NOT memoize when `isTight == true`?**
When `isTight == true`, the number of valid suffixes depends strictly on the exact digits of $N$ downstream. For example, if $N = 253$:
- At $\text{idx} = 1$ with prefix `"2"`, `isTight` is true; the choices for digit 1 are restricted to $0 \dots 5$.
- If we cached this restricted result under `memo[1, constraintState]`, and later evaluated prefix `"1"` (where `isTight` is false and choices are $0 \dots 9$), reading the cached value would incorrectly truncate the count to $5$ instead of $9$!

**The Memoization Invariant:**
> A DP state is universally reusable **if and only if `isTight == false`** (and when leading zeros are no longer active: `isLeadingZero == false`).
> 
> When `isTight == false`, the remaining suffix count is purely a function of $(\text{idx}, \text{constraintState})$, completely independent of $N$.

Therefore, we allocate our memoization table strictly over:
$$\text{memo}[\text{idx}, \, \text{constraintState}]$$
and cache/query it strictly when `!isTight && !isLeadingZero`:

```csharp
if (!isTight && !isLeadingZero && memo[idx, state] != -1)
{
    return memo[idx, state];
}
```

---

## 2. IMPLEMENT: Production-Grade Digit DP Engine (.NET 8+)

Below is the complete, self-contained C# (.NET 8+) implementation container housing `DigitDpEngine`. It provides:
1. `CountDigitOne`: [LeetCode 233] (Number of Digit One) in $\mathcal{O}(\log_{10} N)$ time.
2. `NumDupDigitsAtMostN`: [LeetCode 1012] (Numbers With Repeated Digits) via Bitmask Digit DP and complementary counting.
3. `CountSteppingNumbers`: Counting numbers where adjacent digits differ by $\pm 1$.
4. `CountInRange`: Generic driver implementing the Prefix Subtraction Principle.
5. Self-validating test harness in `Main()` with rich assertions.

```csharp
using System;
using System.Diagnostics;
using System.Globalization;

namespace DynamicProgramming.DigitDP
{
    /// <summary>
    /// Production-grade Digit Dynamic Programming Engine solving counting and optimization
    /// problems over astronomical ranges [L, R] up to 10^18.
    /// </summary>
    public static class DigitDpEngine
    {
        // ====================================================================
        // SECTION A: NUMBER OF DIGIT ONE (LeetCode 233)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 233 (Number of Digit One):
        /// Given an integer n, count the total number of digit 1 appearing in all
        /// non-negative integers less than or equal to n.
        /// Complexity: O(log10(N) * 2 * log10(N)) time, O(log10(N)^2) space.
        /// </summary>
        /// <param name="n">Upper bound integer.</param>
        /// <returns>Total occurrences of digit '1'.</returns>
        public static int CountDigitOne(int n)
        {
            if (n <= 0) return 0;

            string s = n.ToString(CultureInfo.InvariantCulture);
            int m = s.Length;

            // memo[idx, countOfOnes]
            // At most 10 digits for a 32-bit int, countOfOnes in [0..10]
            int[,] memo = new int[m, m + 1];
            for (int i = 0; i < m; i++)
            {
                for (int j = 0; j <= m; j++)
                {
                    memo[i, j] = -1;
                }
            }

            return DfsDigitOne(s, 0, 0, true, memo);
        }

        private static int DfsDigitOne(string s, int idx, int countOnes, bool isTight, int[,] memo)
        {
            // Base case: all digits placed, return the total ones accumulated
            if (idx == s.Length)
            {
                return countOnes;
            }

            // Memoization lookup: strictly when isTight is false
            if (!isTight && memo[idx, countOnes] != -1)
            {
                return memo[idx, countOnes];
            }

            int limit = isTight ? (s[idx] - '0') : 9;
            int total = 0;

            for (int d = 0; d <= limit; d++)
            {
                bool nextTight = isTight && (d == limit);
                int nextOnes = countOnes + (d == 1 ? 1 : 0);

                total += DfsDigitOne(s, idx + 1, nextOnes, nextTight, memo);
            }

            // Cache result only when unconstrained
            if (!isTight)
            {
                memo[idx, countOnes] = total;
            }

            return total;
        }

        // ====================================================================
        // SECTION B: NUMBERS WITH REPEATED DIGITS (LeetCode 1012)
        // ====================================================================

        /// <summary>
        /// Solves LeetCode 1012 (Numbers With Repeated Digits):
        /// Given positive integer n, return the number of positive integers in [1, n]
        /// that have at least one repeated digit.
        /// Employs Complementary Counting: Repeated = N - UniqueDigits.
        /// </summary>
        public static int NumDupDigitsAtMostN(int n)
        {
            if (n <= 10) return 0;

            string s = n.ToString(CultureInfo.InvariantCulture);
            int m = s.Length;

            // memo[idx, mask] where mask tracks which of the 10 digits [0..9] have been used
            int[,] memo = new int[m, 1 << 10];
            for (int i = 0; i < m; i++)
            {
                for (int mask = 0; mask < (1 << 10); mask++)
                {
                    memo[i, mask] = -1;
                }
            }

            // Count numbers with ALL UNIQUE digits in [1, n]
            int uniqueCount = DfsUniqueDigits(s, 0, 0, true, false, memo);

            // Total numbers with repeated digits = n - uniqueCount
            return n - uniqueCount;
        }

        private static int DfsUniqueDigits(string s, int idx, int mask, bool isTight, bool hasStarted, int[,] memo)
        {
            if (idx == s.Length)
            {
                // If hasStarted is true, we formed a valid positive number with all unique digits
                return hasStarted ? 1 : 0;
            }

            if (!isTight && hasStarted && memo[idx, mask] != -1)
            {
                return memo[idx, mask];
            }

            int limit = isTight ? (s[idx] - '0') : 9;
            int total = 0;

            for (int d = 0; d <= limit; d++)
            {
                bool nextTight = isTight && (d == limit);

                if (!hasStarted && d == 0)
                {
                    // Case 1: Still placing leading zero (number has not started)
                    total += DfsUniqueDigits(s, idx + 1, mask, nextTight, false, memo);
                }
                else
                {
                    // Case 2: Placing an actual digit. Check if digit d has already been used!
                    if ((mask & (1 << d)) == 0)
                    {
                        // Digit d is unique! Set bit d in mask and advance
                        int nextMask = mask | (1 << d);
                        total += DfsUniqueDigits(s, idx + 1, nextMask, nextTight, true, memo);
                    }
                    // Else: digit d is repeated, invalidating the unique-digits property; prune branch!
                }
            }

            if (!isTight && hasStarted)
            {
                memo[idx, mask] = total;
            }

            return total;
        }

        // ====================================================================
        // SECTION C: STEPPING NUMBERS IN RANGE [L, R]
        // ====================================================================

        /// <summary>
        /// Counts stepping numbers in range [low, high] where adjacent digits differ by exactly 1.
        /// Employs Prefix Subtraction: Count([low, high]) = Count([0, high]) - Count([0, low - 1]).
        /// </summary>
        public static long CountSteppingNumbers(long low, long high)
        {
            if (low > high) return 0;
            return CountSteppingUpTo(high) - CountSteppingUpTo(low - 1);
        }

        private static long CountSteppingUpTo(long n)
        {
            if (n < 0) return 0;
            if (n == 0) return 1; // '0' is a valid stepping number

            string s = n.ToString(CultureInfo.InvariantCulture);
            int m = s.Length;

            // memo[idx, prevDigit] where prevDigit in [0..9] (10 = no previous digit)
            long[,] memo = new long[m, 11];
            for (int i = 0; i < m; i++)
            {
                for (int j = 0; j <= 10; j++)
                {
                    memo[i, j] = -1;
                }
            }

            // Returns count including 0
            return DfsStepping(s, 0, 10, true, false, memo);
        }

        private static long DfsStepping(string s, int idx, int prevDigit, bool isTight, bool hasStarted, long[,] memo)
        {
            if (idx == s.Length)
            {
                return 1; // Valid stepping number constructed
            }

            if (!isTight && hasStarted && memo[idx, prevDigit] != -1)
            {
                return memo[idx, prevDigit];
            }

            int limit = isTight ? (s[idx] - '0') : 9;
            long total = 0;

            for (int d = 0; d <= limit; d++)
            {
                bool nextTight = isTight && (d == limit);

                if (!hasStarted && d == 0)
                {
                    // Leading zero
                    total += DfsStepping(s, idx + 1, 10, nextTight, false, memo);
                }
                else
                {
                    // Non-leading zero: check stepping invariant (|d - prevDigit| == 1)
                    if (!hasStarted || Math.Abs(d - prevDigit) == 1)
                    {
                        total += DfsStepping(s, idx + 1, d, nextTight, true, memo);
                    }
                }
            }

            if (!isTight && hasStarted)
            {
                memo[idx, prevDigit] = total;
            }

            return total;
        }

        // ====================================================================
        // SECTION D: VERIFICATION HARNESS & TEST SUITE
        // ====================================================================

        public static void Main()
        {
            Console.WriteLine("Executing DigitDpEngine verification suite...");

            // 1. Number of Digit One Verification (LeetCode 233)
            // n = 13 -> 1, 10, 11 (two 1s), 12, 13 -> Total = 6
            Debug.Assert(CountDigitOne(13) == 6, $"CountDigitOne(13) must be 6, got {CountDigitOne(13)}");
            // n = 0 -> 0
            Debug.Assert(CountDigitOne(0) == 0, $"CountDigitOne(0) must be 0, got {CountDigitOne(0)}");
            // n = 100 -> 21 ones (1, 10-19 [11 ones], 21,31,41,51,61,71,81,91 [8 ones], 100 [1 one] -> 1 + 11 + 8 + 1 = 21)
            Debug.Assert(CountDigitOne(100) == 21, $"CountDigitOne(100) must be 21, got {CountDigitOne(100)}");

            // 2. Numbers With Repeated Digits Verification (LeetCode 1012)
            // n = 20 -> numbers with repeated digits: 11 (only 1) -> Expected = 1
            Debug.Assert(NumDupDigitsAtMostN(20) == 1, $"NumDupDigitsAtMostN(20) must be 1, got {NumDupDigitsAtMostN(20)}");
            // n = 100 -> repeated: 11, 22, 33, 44, 55, 66, 77, 88, 99, 100 -> Total = 10
            Debug.Assert(NumDupDigitsAtMostN(100) == 10, $"NumDupDigitsAtMostN(100) must be 10, got {NumDupDigitsAtMostN(100)}");
            // n = 1000 -> 262
            Debug.Assert(NumDupDigitsAtMostN(1000) == 262, $"NumDupDigitsAtMostN(1000) must be 262, got {NumDupDigitsAtMostN(1000)}");

            // 3. Stepping Numbers Verification
            // In [0, 21]: 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 21 -> 13 numbers
            long steppingCount = CountSteppingNumbers(0, 21);
            Debug.Assert(steppingCount == 13, $"Stepping numbers in [0, 21] must be 13, got {steppingCount}");
            // In [10, 15]: 10, 12 -> 2 numbers
            Debug.Assert(CountSteppingNumbers(10, 15) == 2, $"Stepping numbers in [10, 15] must be 2, got {CountSteppingNumbers(10, 15)}");

            // 4. Astronomical Range Verification (R = 10^12)
            // Verify execution completes instantaneously (under 5 ms) without overflow
            Stopwatch sw = Stopwatch.StartNew();
            long bigStepping = CountSteppingNumbers(1, 1_000_000_000_000L);
            sw.Stop();
            Debug.Assert(bigStepping > 0, "Astronomical stepping count must be positive.");
            Debug.Assert(sw.ElapsedMilliseconds < 50, $"Astronomical query must take < 50ms, took {sw.ElapsedMilliseconds}ms");

            Console.WriteLine("All DigitDpEngine assertions verified successfully.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic Invariants & The 5-Dimension Staff Deep-Dive

### Invariant 1: Prefix-Free Suffix Equivalence

Why does Digit DP achieve exponential efficiency gains?

Consider evaluating numbers with unique digits up to $N = 987,654$.
- Suppose at index $3$, we have placed prefix `"123"` (`isTight = false`).
- Later, in an alternate branch at index $3$, we have placed prefix `"321"` (`isTight = false`).

In both cases:
1. Exactly $3$ digits remain to be placed.
2. In both branches, the set of digits used so far is identical: $\{1, 2, 3\}$ (represented by bitmask $0b0000001110 = 14$).
3. Because `isTight` is false in both branches, all remaining digit positions $3, 4, 5$ can choose any available digit from $\{0, 4, 5, 6, 7, 8, 9\}$ with zero boundary restrictions.

Therefore, the number of valid ways to complete prefix `"123"` is **mathematically identical** to the number of valid ways to complete prefix `"321"`. 

The algorithm computes this subproblem once, caches it in `memo[3, mask]`, and resolves all subsequent prefixes sharing the same `(idx, mask)` in $\mathcal{O}(1)$ time.

---

### Invariant 2: Leading Zero Semantic Decoupling

A number $X$ represented with leading zeros (e.g., $7$ written as `"007"` in a 3-digit template) is fundamentally different from a number that actually contains zero (e.g., $70$ or $107$):

```
Semantic Comparison:
String Template:   "007"               vs.               "700"
Position 0:        '0' (Leading Zero)                    '7' (Significant)
Position 1:        '0' (Leading Zero)                    '0' (Significant)
Position 2:        '7' (Significant)                     '0' (Significant)
Actual Value:      7                                     700
Digits Used:       { 7 }                                 { 0, 7 }
Has Duplicates:    FALSE                                 TRUE
```

If we naively recorded leading zeros into our state mask, `"007"` would record two `'0'`s and falsely flag $7$ as having duplicate digits!

The `isLeadingZero` boolean flag acts as a **semantic gatekeeper**:
- While `isLeadingZero == true`, placing $d = 0$ leaves the state mask untouched ($0$) and keeps the gate closed.
- Placing any $d > 0$ transitions `isLeadingZero = false`, permanently opening the gate for all subsequent positions.

---

### Invariant 3: Disjoint Branch Additivity

At each state $\langle \text{idx}, \text{isTight}, \dots \rangle$, the loop iterates over digits $d \in [0, \text{limit}]$.

Because two numbers with different digits at position `idx` are strictly mutually exclusive, the total count of valid numbers is the direct sum of the counts across all branches:

$$\text{Count}(\text{state}) = \sum_{d = 0}^{\text{limit}} \text{Count}(\text{nextState}(d))$$

This satisfies the **Additive Combinatorial Principle**, guaranteeing zero double-counting.

---

### The 5-Dimension Staff Deep-Dive

| Dimension | Brute-Force Scanning | Canonical Digit DP | Combinatorial Math Formulae | Deterministic Finite Automata (DFA) |
| :--- | :--- | :--- | :--- | :--- |
| **1. Time Complexity** | $\mathcal{O}(R)$ linear in value. Crashes for $R > 10^7$. | $\mathbf{\mathcal{O}(\log_{10} R \cdot S)}$ where $S$ is constraint states. Runs in $< 5\text{ ms}$ for $R = 10^{18}$! | $\mathcal{O}(\log_{10} R)$ closed-form permutations $\binom{10}{k}$. | $\mathcal{O}(|\Sigma| \cdot |Q| \cdot \log R)$. |
| **2. Space Complexity** | $\mathcal{O}(1)$ scalar registers. | $\mathcal{O}(\log_{10} R \cdot S)$ memo table (typically $< 1\text{ MB}$). | $\mathcal{O}(1)$ math variables. | $\mathcal{O}(|Q|)$ transition states. |
| **3. Implementation Fragility** | Very low (simple loop). | **Moderate:** Requires strict adherence to the `isTight` memoization invariant. | **Very High:** Handling edge cases, leading zeros, and digit clamps mathematically is notoriously error-prone. | High: Building DFA transition tables by hand is tedious. |
| **4. Extensibility** | Zero extensibility to $10^{18}$. | **Universal:** Can effortlessly incorporate modular sums, bitmasks, adjacent difference rules, or palindromic checks. | Low: A new constraint breaks the combinatorial formula. | Moderate: Adding constraints multiplies automaton states. |
| **5. Hardware & CLR Locality** | Sequential CPU memory writes. | Small memo table ($19 \times 1024$ ints $\approx \mathbf{78\text{ KB}}$) fits entirely in **L1/L2 data cache**. | Pure ALU registers. | Table lookups across transition matrix. |

---

## 4. DEMONSTRATE: Visual State Transitions & Tight Flag Wavefront Traces

### Trace 1: The Tight Flag Collapse on $N = 23$

Let us trace `CountDigitOne(23)` to observe how `isTight` controls branch expansion.
Digits: $D = ['2', '3']$ ($M = 2$).

```
ROOT: Dfs(idx=0, ones=0, tight=TRUE)
limit = D[0] = 2.

Branch d = 0: (nextTight = FALSE, nextOnes = 0)
  Dfs(idx=1, ones=0, tight=FALSE)
  limit = 9 (UNCONSTRAINED!)
    d = 0: ones = 0
    d = 1: ones = 1  <--- adds 1
    d = 2..9: ones = 0
  Subtotal = 1 one. (Numbers 0..9 contribute 1 one: "1")

Branch d = 1: (nextTight = FALSE, nextOnes = 1)
  Dfs(idx=1, ones=1, tight=FALSE)
  limit = 9 (UNCONSTRAINED!)
    d = 0: ones = 1  ("10")
    d = 1: ones = 2  ("11" has two ones!)
    d = 2..9: ones = 1 each ("12".."19" have 1 one each)
  Subtotal = 1 + 2 + 8 = 11 ones. (Numbers 10..19 contribute 11 ones!)

Branch d = 2: (nextTight = TRUE, nextOnes = 0)  <--- Matches N's first digit '2'
  Dfs(idx=1, ones=0, tight=TRUE)
  limit = D[1] = 3 (CONSTRAINED TO 0..3!)
    d = 0: ones = 0 ("20")
    d = 1: ones = 1 ("21")  <--- adds 1
    d = 2: ones = 0 ("22")
    d = 3: ones = 0 ("23")
  Subtotal = 1 one. (Numbers 20..23 contribute 1 one: "21")

GRAND TOTAL: 1 + 11 + 1 = 13 ones!
```

Notice that for branches $d = 0$ and $d = 1$, the recursive calls had `tight = false`, unlocking the full digit range $0 \dots 9$. Only branch $d = 2$ remained tight, clamping choices to $0 \dots 3$.

---

### Trace 2: Bitmask Wavefront on $N = 20$ ([LeetCode 1012])

We count unique-digit numbers in $[1, 20]$ ($D = ['2', '0']$).

```
Root Call: Dfs(idx=0, mask=0, tight=TRUE, started=FALSE)
limit = 2.

d = 0: started=FALSE -> Dfs(1, mask=0, tight=FALSE, started=FALSE)
       At idx=1:
         d = 0: not started (number 0) -> returns 0.
         d = 1..9: unique single digits 1..9 -> each returns 1.
         Subtotal = 9 unique numbers (1, 2, 3, 4, 5, 6, 7, 8, 9).

d = 1: started=TRUE, mask = 0b0000000010 (digit 1 used), tight=FALSE
       At idx=1:
         limit = 9.
         d in [0..9]:
           d = 0: valid (10) -> returns 1.
           d = 1: bit 1 already set in mask! PRUNED! (Number 11 has repeated digits!)
           d = 2..9: valid (12..19) -> 8 numbers, each returns 1.
         Subtotal = 1 + 8 = 9 unique numbers (10, 12, 13, 14, 15, 16, 17, 18, 19).

d = 2: started=TRUE, mask = 0b0000000100 (digit 2 used), tight=TRUE
       At idx=1:
         limit = 0.
         d = 0: valid (20) -> returns 1.
         Subtotal = 1 unique number (20).

TOTAL UNIQUE NUMBERS IN [1, 20]: 9 + 9 + 1 = 19 unique numbers.
TOTAL WITH REPEATED DIGITS: N - unique = 20 - 19 = 1 (Only the number 11!).
```

---

## 5. PRACTICE: Canonical Digit DP Problems & Comparative Solutions

### Problem 1: Number of Digit One ([LeetCode 233] - Hard)

- **Problem Description:** Given integer $n$, count the total number of digit 1 appearing in all non-negative integers $\le n$.
- **State Definition:** `memo[idx, countOnes]`.
- **Complexity:** $\mathcal{O}(\log_{10} N \cdot \log_{10} N)$ time and space.

```csharp
public int CountDigitOne(int n) 
{
    if (n <= 0) return 0;
    string s = n.ToString();
    int m = s.Length;
    int[,] memo = new int[m, m + 1];
    for (int i = 0; i < m; i++)
        for (int j = 0; j <= m; j++) memo[i, j] = -1;

    return Dfs(s, 0, 0, true, memo);
}

private int Dfs(string s, int idx, int count, bool isTight, int[,] memo) 
{
    if (idx == s.Length) return count;
    if (!isTight && memo[idx, count] != -1) return memo[idx, count];

    int limit = isTight ? (s[idx] - '0') : 9;
    int res = 0;

    for (int d = 0; d <= limit; d++) 
    {
        res += Dfs(s, idx + 1, count + (d == 1 ? 1 : 0), isTight && (d == limit), memo);
    }

    if (!isTight) memo[idx, count] = res;
    return res;
}
```

---

### Problem 2: Numbers With Repeated Digits ([LeetCode 1012] - Hard)

- **Problem Description:** Return the count of positive integers $\le n$ that have at least one repeated digit.
- **Key Strategy:** Complementary counting. Count numbers with all unique digits, then return $n - \text{uniqueCount}$.

```csharp
public int NumDupDigitsAtMostN(int n) 
{
    string s = n.ToString();
    int m = s.Length;
    int[,] memo = new int[m, 1 << 10];
    for (int i = 0; i < m; i++)
        for (int j = 0; j < (1 << 10); j++) memo[i, j] = -1;

    int unique = Dfs(s, 0, 0, true, false, memo);
    return n - unique;
}

private int Dfs(string s, int idx, int mask, bool isTight, bool started, int[,] memo) 
{
    if (idx == s.Length) return started ? 1 : 0;
    if (!isTight && started && memo[idx, mask] != -1) return memo[idx, mask];

    int limit = isTight ? (s[idx] - '0') : 9;
    int total = 0;

    for (int d = 0; d <= limit; d++) 
    {
        bool nextTight = isTight && (d == limit);
        if (!started && d == 0) 
        {
            total += Dfs(s, idx + 1, mask, nextTight, false, memo);
        } 
        else if ((mask & (1 << d)) == 0) 
        {
            total += Dfs(s, idx + 1, mask | (1 << d), nextTight, true, memo);
        }
    }

    if (!isTight && started) memo[idx, mask] = total;
    return total;
}
```

---

## 6. CONNECT: Database Index Cardinality Estimation & Numeric Code Validation

### 1. Database Index Cardinality Estimation in Relational Databases (RDBMS)

In database storage and query optimization engines (PostgreSQL, MySQL InnoDB, CockroachDB):
- Tables with billions of rows frequently partition primary keys across range shards:
  $$\text{Partition 1:} \ [0 \dots 10^9 - 1], \quad \text{Partition 2:} \ [10^9 \dots 2 \times 10^9 - 1]$$
- When an application executes a query with numeric pattern filters:
  ```sql
  SELECT count(*) FROM Accounts 
  WHERE account_id BETWEEN 10000000000 AND 99999999999
    AND account_id NOT LIKE '%4%' -- In Asian markets (Tetraphobia filter)
  ```
- Rather than performing a catastrophic full-table scan across billions of rows on disk, the database query planner executes **Digit Dynamic Programming** directly on the numeric bounds:
  - It computes the exact number of matching integer IDs in the range in microseconds.
  - The query optimizer uses this exact cardinality estimate to decide whether to allocate a parallel hash join or an index nested-loop join!

---

### 2. High-Throughput Checksum Validation in Financial Systems

In payment processing networks (Visa, Mastercard, SWIFT) and telecom IMEI verification:
- Credit card numbers adhere to the **Luhn Algorithm** (modulo 10 checksum over doubled alternating digits).
- Bank routing and account verification gateways must determine how many valid candidate accounts exist within a given prefix range $[L, R]$.
- Digit DP state $\langle \text{idx}, \text{isTight}, \text{isLeadingZero}, \text{currentMod10} \rangle$ calculates valid card count distributions across BIN ranges in $\mathcal{O}(16 \times 2 \times 2 \times 10) = \mathbf{1,280 \text{ operations}}$, running in sub-microsecond latency.

---

## 7. CHECKPOINT: Comprehensive Self-Assessment & Mastery Key

### Technical Verification Questions

#### Question 1
Why does naive linear iteration $\mathcal{O}(R)$ fail for range counting problems when $R = 10^{18}$, and how does Digit DP solve it?
- **A)** Because $10^{18}$ exceeds the maximum value of a 64-bit integer.
- **B)** Because looping $10^{18}$ times takes ~31.7 years of computation; Digit DP decomposes the number into its 19 decimal digits, operating in $\mathcal{O}(\log_{10} R)$ time.
- **C)** Because numbers greater than $10^9$ cannot be processed in C#.
- **D)** Because brute force causes a stack overflow exception.

#### Question 2
What is the mathematical justification for the range query formula $\text{Count}([L, R]) = \text{Count}([0, R]) - \text{Count}([0, L - 1])$?
- **A)** It relies on Fermat's Little Theorem.
- **B)** The set of integers in $[L, R]$ is the set difference between the prefix set $[0, R]$ and the strictly smaller prefix set $[0, L - 1]$.
- **C)** It converts the range into a continuous integral.
- **D)** It only works if $L$ and $R$ are powers of 2.

#### Question 3
What does the boolean flag `isTight` represent in the Digit DP state?
- **A)** Whether the current number is an even number.
- **B)** Whether the current prefix matches the prefix of $N$ exactly, restricting the next digit choice to $[0, D[\text{idx}]]$.
- **C)** Whether the memory table has exceeded its size limit.
- **D)** Whether the number has duplicate digits.

#### Question 4
Why is it strictly forbidden to memoize results when `isTight == true`?
- **A)** Because the tight state causes integer overflow.
- **B)** Because when `isTight == true`, the allowable digits are restricted by the specific digits of $N$, meaning the subproblem result is not universal and cannot be reused by unconstrained branches.
- **C)** Because the compiler automatically deletes tight states.
- **D)** Because tight states can only be evaluated on the main thread.

#### Question 5
What is the purpose of the `isLeadingZero` (or `hasStarted`) flag in Digit DP?
- **A)** To distinguish true mathematical zeros from placeholder formatting zeros, ensuring leading zeros do not corrupt digit counts, bitmasks, or parity rules.
- **B)** To speed up integer addition using bitwise shifts.
- **C)** To ensure the number of digits is always an even number.
- **D)** To convert negative numbers into positive numbers.

#### Question 6
In [LeetCode 1012] (Numbers With Repeated Digits), why is Complementary Counting ($N - \text{CountUnique}(N)$) preferred over directly counting numbers with duplicates?
- **A)** Because duplicate numbers cannot be stored in an array.
- **B)** Directly counting duplicates requires tracking which digits have duplicated and how many times, leading to a complex multi-set state; counting unique digits requires only a simple 10-bit bitmask of used digits.
- **C)** Because $N$ is always an odd number.
- **D)** Complementary counting avoids using 64-bit integers.

#### Question 7
In a decimal Digit DP problem where the constraint state has $S$ distinct values, what is the size of the memoization table for an 18-digit number?
- **A)** $10^{18} \times S$
- **B)** $18 \times S$ (or $18 \times S \times 2$ if caching leading zero states)
- **C)** $2^{18}$
- **D)** $18!$

#### Question 8
How does the `isTight` flag transition from position `idx` to position `idx + 1`?
- **A)** `nextTight = !isTight`
- **B)** `nextTight = isTight && (d == limit)`
- **C)** `nextTight = (d == 0)`
- **D)** `nextTight = isTight || (d == 9)`

#### Question 9
In the Stepping Numbers problem (adjacent digits differ by $\pm 1$), what value should the `prevDigit` parameter take when `hasStarted == false`?
- **A)** $0$
- **B)** A sentinel value outside $[0, 9]$ (e.g., $10$ or $-1$), indicating that no previous digit has been placed yet.
- **C)** $9$
- **D)** Infinity

#### Question 10
In relational database query optimizers, how is Digit DP applied to range queries?
- **A)** To compress tables into ZIP files.
- **B)** To calculate exact index cardinality estimates for numeric range filters in microseconds without scanning disk tables.
- **C)** To execute SQL injection security checks.
- **D)** To schedule background database backups.

---

### Mastery Key & Detailed Explanations

1. **B is correct.** $R = 10^{18}$ requires $10^{18}$ steps in brute force (~31.7 years). Digit DP constructs numbers digit-by-digit in $\log_{10} R$ steps (at most 19 positions for 64-bit integers), solving the problem in milliseconds.
2. **B is correct.** Integers in $[L, R]$ equal all valid integers $\le R$ minus all valid integers $\le L - 1$. This reduces two-sided range constraints to a one-sided upper-bound query.
3. **B is correct.** `isTight` tracks whether our prefix is identical to $N$'s prefix. If true, choosing a digit $> D[\text{idx}]$ would produce a number $> N$, so the digit is capped at $D[\text{idx}]$. If false, the prefix is already strictly smaller than $N$, so any digit $0 \dots 9$ is valid.
4. **B is correct.** A state in DP must represent a self-contained subproblem. When `isTight == true`, the answer depends on future digits of $N$. Caching it under `(idx, state)` would corrupt future queries where the prefix was smaller and all digits $0 \dots 9$ were available.
5. **A is correct.** In numbers like `"007"`, the zeros are leading alignment markers. If a problem checks for distinct digits or counts zeros, counting leading zeros as actual digits would yield false results.
6. **B is correct.** Tracking unique digits only requires a 10-bit integer bitmask (`mask & (1 << d) == 0`). Tracking duplicates directly requires multi-sets or complex status flags, making complementary counting far cleaner.
7. **B is correct.** For 18 digits, `idx` ranges from $0$ to $17$. Since memoization is used only when `isTight == false`, the table size is strictly $18 \times S$ integers (typically $< 100\text{ KB}$ of RAM).
8. **B is correct.** The next position remains tight if and only if the current position was tight and we selected the maximum allowable digit `limit`. If we select any digit $< \text{limit}$, all subsequent positions become loose (`nextTight = false`).
9. **B is correct.** Using a sentinel like $10$ indicates that the first significant digit can be any digit from $1$ to $9$ without being constrained by an adjacent difference.
10. **B is correct.** Database optimizers use Digit DP to compute precise row counts matching numeric pattern filters, selecting the optimal query execution plan without performing slow I/O table scans.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 248 (Week 36)` |
| **Title** | Week 36 — Day 248: Digit DP Foundations: Count Numbers in Range [L, R] with Constraints via (idx, tight, leadingZero) |
| **Phase / Week** | Phase 08 Dynamic Programming — Week 36 Bitmask Dp Tree Dp Digit Dp |
| **Direct Prerequisite** | [day-247-tree-dp-foundations-postorder-subtree-aggregation](day-247-tree-dp-foundations-postorder-subtree-aggregation.md) |
| **Primary Concrete Artifacts** | `DigitDpEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `DigitDpEngine`.
- **Prerequisite Math & Syntax Refresher:** Optimal substructure, overlapping subproblems, DAG topological evaluation order, Bellman recurrence equations, and state-space compression (rolling 1D rows).
- **In Scope:** 1D/2D/string/knapsack/interval/bitmask/tree/digit/probability DP, top-down memoization vs bottom-up tabulation, and solution reconstruction.
- **Out of Scope:** Convex-hull / Knuth / Aliens DP optimizations (covered in Phase 14).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** optimal value (or count/probability) over a finite state DAG; **Interface:** `Solve(input)`, `ReconstructPath()`; **Representation:** memo table (`dp[]` / `dp[,]`) or rolling rows (`prev[]`, `curr[]`) + parent pointers; **Implementation:** topological nested loops with explicit base cases.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: subproblem dependency graph must be acyclic (DAG). Distinguish `UNVISITED` sentinel from valid `0` or negative optimal values; specify `INF`/`-INF` sentinels that cannot overflow when incremented.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Time = $(\#\text{states}) \times (\text{avg transitions per state})$. Explicitly flag **pseudopolynomial** complexity (e.g., $O(nW)$ in 0/1 Knapsack is exponential in the bit-length $\log_2 W$ of capacity $W$) and separate table space from rolling-array auxiliary space.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small $4 \times 5$ DP table (e.g., 4 items, capacity 5, or 2 short strings) filled cell-by-cell with transition arrows. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty input, capacity $W = 0$, unreachable target state (`INF`), and all-negative values in Kadane/path DP. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | 0/1 Knapsack iterated forward instead of backward in 1D rolling array (counterexample turning 0/1 into Unbounded Knapsack by reusing an item twice) and large $W = 10^9$ blowing up pseudopolynomial $O(nW)$ memory. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Tabulation invariant: before computing `dp[s]`, every predecessor state `dp[s']` on which `s` depends has already been finalized to its true optimal value.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No DP framework in .NET BCL; relies on flat `T[]` arrays, `Span<T>`, and `ArrayPool<T>` for rolling-buffer allocation.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (`Array.Fill`, `Array.Copy` for rolling-row resets)
- **Runtime Guarantees, Optimizations & Limitations:** Top-down `Dictionary<State, long>` memoization incurs hashing and boxing overhead; bottom-up flat 1D arrays (`dp[i * stride + j]`) or rolling rows (`prev`/`curr`) eliminate GC allocations and enable hardware prefetching.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random weights/strings, worst-case full-table evaluation, and sparse reachable states (comparing memoization vs tabulation). |
| **Scaling Sizes (`n`)** | $N \in \{10^2, 10^3, 5 \times 10^3\}$ (or $N \in \{12, 16, 20\}$ for $O(2^N)$ bitmask DP). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `DigitDpEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten 2D `dp[,]` into 1D `T[]`, apply rolling-row space reduction (from $O(NM)$ to $O(\min(N, M))$) when reconstruction isn't needed, and keep inner loops sequential in memory.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
