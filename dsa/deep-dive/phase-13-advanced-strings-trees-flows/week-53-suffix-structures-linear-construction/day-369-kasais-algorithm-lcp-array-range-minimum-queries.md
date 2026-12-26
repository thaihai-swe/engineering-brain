---
title: "Week 53 — Day 369: Kasai's Algorithm, LCP Array & Range Minimum Queries (RMQ)"
---

# Week 53 — Day 369: Kasai's Algorithm, LCP Array & Range Minimum Queries (RMQ)

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The 5W1H Executive Architecture Blueprint

```
                      SUFFIX ARRAY + LCP + RMQ FULL-TEXT INDEXING ENGINE
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│ WHO   │ Principal Distributed Systems Engineers, Search Architects, and High-Throughput Storage Leads   │
│       │ building zero-allocation full-text indices, genomic sequence matchers, and compression engines.│
├───────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ WHAT  │ Augmenting a Suffix Array (SA) with an Inverted Rank Array and a Longest Common Prefix (LCP)  │
│       │ Array constructed via Kasai's algorithm in strictly O(N) time, queried via Sparse Table RMQ    │
│       │ to evaluate the exact LCP of any arbitrary suffix pair in O(1) time with zero allocations.     │
├───────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ WHEN  │ Used in static and read-heavy corpora where pattern matching, distinct substring extraction,   │
│       │ maximal repetition discovery, and Burrows-Wheeler Transformations demand sub-microsecond       │
│       │ query latencies without the catastrophic 64-byte/char pointer overhead of Suffix Trees.        │
├───────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ WHERE │ In-memory search engines (Lucene, Elasticsearch), DNA sequence aligners (Bowtie, BLAST),      │
│       │ real-time packet inspection (Suricata, Snort), and data compressors (bzip2, zstd, FM-Index).  │
├───────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ WHY   │ A raw Suffix Array requires O(M log N) time for pattern queries and cannot count distinct      │
│       │ substrings in sub-quadratic time. Augmented with LCP and RMQ, pattern search drops to          │
│       │ O(M + log N), distinct substring counting takes O(1) arithmetic time, and arbitrary suffix   │
│       │ prefixes are resolved in exactly 2 memory lookups with zero heap allocations.                 │
├───────┼────────────────────────────────────────────────────────────────────────────────────────────────┤
│ HOW   │ 1. Construct Suffix Array SA via linear SA-IS or induced sorting in O(N) time.                │
│       │ 2. Compute Inverse Suffix Array: rank[SA[i]] = i in O(N) time.                                │
│       │ 3. Execute Kasai's algorithm exploiting the Decrement Inequality:                             │
│       │    LCP[rank[i]] >= LCP[rank[i - 1]] - 1, bounding comparisons to <= 2N in O(N) time.          │
│       │ 4. Build a contiguous flat 1D Sparse Table over LCP in O(N log N) time and space.              │
│       │ 5. Answer arbitrary LCP(SA[i], SA[j]) queries via RMQ(min(i,j)+1, max(i,j)) in O(1) time.    │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.2 Core Operations 5-Dimension Standard Matrix

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **Suffix Array Construction (SA-IS)** | Suffixes sorted strictly in lexicographical order: $S[SA[0] \dots] < S[SA[1] \dots] < \dots < S[SA[N-1] \dots]$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Dense flat integer array; zero object headers; high cache line density. |
| **Inverse Rank Array** | Exact bijection: $rank[SA[i]] = i \iff SA[rank[j]] = j$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Contiguous sequential memory writes; hardware streaming prefetch friendly. |
| **Kasai LCP Construction** | **Kasai Decrement Inequality:** $LCP[rank[i]] \ge LCP[rank[i-1]] - 1$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Predictable branch execution; character comparisons advance monotonically. |
| **Sparse Table RMQ Precomputation** | $ST[k, i] = \min(ST[k-1, i], ST[k-1, i + 2^{k-1}])$. | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N \log N)$ | Flat 1D layout `int[(logN + 1) * N]` eliminates double pointer indirection. |
| **Arbitrary Suffix LCP Query** | $LCP(i, j) = \min_{k=\min(rank[i], rank[j])+1}^{\max(rank[i], rank[j])} LCP[k]$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Branchless two-lookup query; uses `BitOperations.LeadingZeroCount` (`LZCNT`). |
| **Distinct Substring Count** | $\text{Distinct}(S) = \frac{N(N+1)}{2} - \sum_{i=1}^{N-1} LCP[i]$. | $\mathcal{O}(1)$ after build | $\mathcal{O}(1)$ | Pure arithmetic evaluated on 64-bit scalar registers with overflow safety. |
| **Longest Repeated Substring** | $\max_{i=1}^{N-1} LCP[i]$ yields length and lexicographical adjacent witness. | $\mathcal{O}(N)$ or $\mathcal{O}(1)$ cached | $\mathcal{O}(1)$ | Sequential scan of flat $LCP$ array; auto-vectorized by RyuJIT. |

---

### 1.3 Mathematical Foundations: From Suffix Arrays to the LCP Array

Let $S$ be a string of length $N$ indexed from $0$ to $N - 1$ over an ordered alphabet $\Sigma$. A suffix starting at position $i$ is denoted as $S_i = S[i \dots N - 1]$.

#### The Suffix Array ($SA$)
The **Suffix Array** $SA$ of $S$ is an integer array of length $N$ containing a permutation of the integers $\{0, 1, \dots, N - 1\}$ such that:
$$S_{SA[0]} < S_{SA[1]} < S_{SA[2]} < \dots < S_{SA[N-1]}$$
where $<$ denotes strict lexicographical comparison.

#### The Inverse Suffix Array ($rank$)
The **Inverse Suffix Array** (or $rank$ array) maps each text index $i$ to its lexicographical rank in $SA$:
$$rank[SA[j]] = j \quad \Longleftrightarrow \quad SA[rank[i]] = i$$
For any suffix $S_i$, its immediate lexicographical predecessor in the sorted suffix list is:
$$\text{pred}(i) = SA[rank[i] - 1] \quad (\text{defined for } rank[i] > 0)$$

#### The Longest Common Prefix ($LCP$) Array
The **Longest Common Prefix** between two strings $A$ and $B$, denoted $\text{lcp}(A, B)$, is the length of the longest string that is simultaneously a prefix of $A$ and a prefix of $B$.

The $LCP$ array of string $S$ is an integer array of length $N$ defined as:
$$LCP[0] = 0$$
$$LCP[i] = \text{lcp}\left(S_{SA[i]}, S_{SA[i-1]}\right) \quad \text{for } 1 \le i < N$$

Notice that $LCP[i]$ records the length of the shared prefix between **consecutively sorted** suffixes in the Suffix Array.

```
Text: "banana" (N = 6)
Indices:   0 1 2 3 4 5
String:    b a n a n a

Suffixes:
S_0 = "banana"
S_1 = "anana"
S_2 = "nana"
S_3 = "ana"
S_4 = "na"
S_5 = "a"

Lexicographically Sorted Suffixes:
Rank | SA[r] | Suffix S_{SA[r]} | LCP[r] | Common Prefix with S_{SA[r-1]}
-----+-------+------------------+--------+-------------------------------
  0  |   5   | "a"              |   0    | None (First suffix)
  1  |   3   | "ana"            |   1    | "a"
  2  |   1   | "anana"          |   3    | "ana"
  3  |   0   | "banana"         |   0    | None
  4  |   4   | "na"             |   0    | None
  5  |   2   | "nana"           |   2    | "na"

Inverse Rank Array:
Index i:    0  1  2  3  4  5
rank[i]:    3  2  5  1  4  0
```

---

### 1.4 Kasai's Decrement Inequality & Linear Construction Proof

Naive computation of $LCP[i]$ by comparing $S_{SA[i]}$ and $S_{SA[i-1]}$ character by character takes $\mathcal{O}(N)$ per pair, resulting in $\mathcal{O}(N^2)$ worst-case time (e.g., on periodic strings like `"aaaa...a"`).

In 2001, Toru Kasai, Gunho Lee, Hiroki Arimura, Setsuo Arikawa, and Kunsoo Park published a linear-time $\mathcal{O}(N)$ construction algorithm based on a profound structural invariant:

> [!IMPORTANT]
> **Theorem 1: Kasai's Decrement Inequality**
> Let $S$ be a string of length $N$, and let $rank[i]$ be the lexicographical rank of suffix $S_i$. If $rank[i] > 0$, then for the next suffix $S_{i+1}$ (with $i < N - 1$):
> $$\text{LCP}[rank[i + 1]] \ge \text{LCP}[rank[i]] - 1$$

#### Mathematical Proof of Kasai's Decrement Inequality:

```
Step 1: Focus on suffix S_i. Let its rank be r = rank[i] > 0.
        Its immediate predecessor in SA is suffix S_k where k = SA[r - 1].
        By definition:
            LCP[r] = lcp(S_i, S_k) = h

Step 2: If h <= 1, then h - 1 <= 0.
        Since LCP is always non-negative:
            LCP[rank[i + 1]] >= 0 >= h - 1
        The inequality holds trivially.

Step 3: Assume h > 1.
        Since lcp(S_i, S_k) = h > 1, suffixes S_i and S_k match on their first h characters:
            S[i + p] = S[k + p]  for all 0 <= p < h.
        In particular, S[i] = S[k], and S_k < S_i lexicographically.

Step 4: Now consider the shifted suffixes S_{i + 1} and S_{k + 1}.
        Since S[i] == S[k] and S_k < S_i, stripping the first character preserves their relative order:
            S_{k + 1} < S_{i + 1}
        Furthermore, stripping the first matching character leaves exactly h - 1 matching characters:
            lcp(S_{k + 1}, S_{i + 1}) = h - 1

Step 5: Where does S_{k + 1} appear in the Suffix Array relative to S_{i + 1}?
        Because S_{k + 1} < S_{i + 1}, the rank of S_{k + 1} is strictly less than the rank of S_{i + 1}:
            rank[k + 1] < rank[i + 1]

Step 6: Recall the Suffix Array Prefix Monotonicity Lemma:
        For any three suffixes with ranks x < y < z:
            lcp(S_{SA[x]}, S_{SA[z]}) = min( lcp(S_{SA[x]}, S_{SA[y]}), lcp(S_{SA[y]}, S_{SA[z]}) )
        In particular, for any suffix S_j appearing before S_{i + 1} in SA (rank[j] < rank[i + 1]):
            lcp(S_j, S_{i + 1}) <= LCP[rank[i + 1]]
        Because S_{k + 1} is one such suffix (since rank[k + 1] < rank[i + 1]):
            LCP[rank[i + 1]] >= lcp(S_{k + 1}, S_{i + 1}) = h - 1

Step 7: Substituting h = LCP[rank[i]]:
            LCP[rank[i + 1]] >= LCP[rank[i]] - 1.    Q.E.D.
```

```
VISUAL PROOF SCHEMA:
Suffix k:     [ c ] [ a_1 a_2 ... a_{h-1} ] [ X ... ]   (rank = r - 1)
Suffix i:     [ c ] [ a_1 a_2 ... a_{h-1} ] [ Y ... ]   (rank = r)
                     \___________________/
                        LCP = h characters

Strip leading character 'c':
Suffix k + 1:       [ a_1 a_2 ... a_{h-1} ] [ X ... ]   (rank < rank[i + 1])
Suffix i + 1:       [ a_1 a_2 ... a_{h-1} ] [ Y ... ]   (rank = rank[i + 1])
                     \___________________/
                    Shared prefix >= h - 1

Immediate predecessor of S_{i+1} in SA must share AT LEAST as much as S_{k+1}!
Therefore: LCP[rank[i + 1]] >= h - 1.
```

#### Amortized Complexity Analysis (The Potential Method):
Kasai's algorithm iterates over text positions $i = 0, 1, 2, \dots, N - 1$ in natural string order rather than Suffix Array order.
1. At each step $i$, we initialize the character comparison counter $h \leftarrow \max(0, h - 1)$.
2. We then increment $h$ while $S[i + h] == S[k + h]$ where $k = SA[rank[i] - 1]$.
3. Let $\Delta^+ h$ denote the sum of all increments to $h$, and $\Delta^- h$ denote the sum of all decrements to $h$.
4. In each of the $N$ iterations, $h$ decreases by at most $1$. Thus:
   $$\Delta^- h \le N$$
5. At any time, $0 \le h \le N$. The net value of $h$ satisfies:
   $$h_{\text{final}} = h_{\text{initial}} + \Delta^+ h - \Delta^- h$$
   $$\Delta^+ h = h_{\text{final}} - h_{\text{initial}} + \Delta^- h \le N - 0 + N = 2N$$
6. Each successful while loop comparison increments $h$ by $1$. Each iteration performs at most one failing comparison.
7. Total character comparisons:
   $$\text{Comparisons} \le \Delta^+ h + N \le 2N + N = 3N$$
8. Therefore, Kasai's algorithm executes in strictly $\mathcal{O}(N)$ time!

---

### 1.5 LCP of Arbitrary Suffixes & Reduction to Range Minimum Query (RMQ)

While the $LCP$ array only stores the common prefix between adjacent suffixes in $SA$, what is the common prefix between two arbitrary suffixes $S_{SA[i]}$ and $S_{SA[j]}$ (with $i < j$)?

> [!IMPORTANT]
> **Theorem 2: Arbitrary Suffix LCP Reduction**
> For any two suffixes with ranks $i < j$ in the Suffix Array:
> $$\text{lcp}\left(S_{SA[i]}, S_{SA[j]}\right) = \min_{k = i + 1}^{j} LCP[k]$$

#### Proof by Mathematical Induction:
- **Base Case ($j = i + 1$):**
  $\text{lcp}(S_{SA[i]}, S_{SA[i+1]}) = LCP[i + 1] = \min_{k=i+1}^{i+1} LCP[k]$. Holds by definition.
- **Inductive Step:**
  Assume the theorem holds for all ranges of length less than $j - i$.
  Let $A = S_{SA[i]}$, $B = S_{SA[j-1]}$, and $C = S_{SA[j]}$. Since $i \le j - 1 < j$, we have $A \le B \le C$.
  By prefix transitivity, any prefix common to both $A$ and $C$ must also be a prefix of $B$ (since $B$ is lexicographically sandwiched between them). Thus:
  $$\text{lcp}(A, C) = \min\left(\text{lcp}(A, B), \text{lcp}(B, C)\right)$$
  By the inductive hypothesis:
  $$\text{lcp}(A, B) = \min_{k = i + 1}^{j - 1} LCP[k]$$
  And by definition:
  $$\text{lcp}(B, C) = LCP[j]$$
  Combining them yields:
  $$\text{lcp}(A, C) = \min\left( \min_{k = i + 1}^{j - 1} LCP[k], LCP[j] \right) = \min_{k = i + 1}^{j} LCP[k]. \quad \text{Q.E.D.}$$

This fundamental theorem reduces the problem of finding the longest common prefix between any two suffixes to a **Range Minimum Query (RMQ)** over the interval $[i + 1, j]$ of the $LCP$ array.

---

### 1.6 Sparse Table Architecture for Strict $\mathcal{O}(1)$ RMQ

Because the text $S$ and its $LCP$ array are static once constructed, we can preprocess the $LCP$ array using a **Sparse Table**.

```
SPARSE TABLE POWER-OF-TWO INTERVAL COVERAGE
Query: RMQ(L = 2, R = 6) -> Length = 5.
FloorLog2(5) = 2 -> Interval length 2^2 = 4.

Interval 1: [L, L + 2^k - 1]         = [2, 2 + 4 - 1] = [2, 5]
Interval 2: [R - 2^k + 1, R]         = [6 - 4 + 1, 6] = [3, 6]

Indices:     0    1    2    3    4    5    6
Array:      [.]  [.]  [A]  [B]  [C]  [D]  [E]
                       |--------------|          Interval 1: ST[2, 2] (len 4)
                            |--------------|     Interval 2: ST[2, 3] (len 4)
                       \___________________/
                         Overlap: {3, 4, 5}
Min is idempotent: min(Interval 1, Interval 2) covers [2, 6] exactly!
```

#### The Idempotence Principle:
The minimum operation satisfies idempotency:
$$\min(x, x) = x$$
Unlike summation ($\sum$), which requires disjoint ranges to avoid double-counting, the minimum of two overlapping ranges covering $[L, R]$ is identical to the minimum of the entire range $[L, R]$.

For any range $[L, R]$ of length $\text{len} = R - L + 1$:
1. Compute $k = \lfloor \log_2(\text{len}) \rfloor = 31 - \text{LeadingZeroCount}(\text{len})$.
2. The range is completely covered by the union of two intervals of length $2^k$:
   $$[L, L + 2^k - 1] \cup [R - 2^k + 1, R] = [L, R]$$
3. The answer is obtained in strictly $\mathcal{O}(1)$ time with zero branching:
   $$\text{RMQ}(L, R) = \min\left( ST[k, L], ST[k, R - 2^k + 1] \right)$$

---

### 1.7 Distinct Substring Counting & Longest Repeated Substring

#### Distinct Substring Counting Formula:
A string of length $N$ has exactly $\frac{N(N + 1)}{2}$ total substrings (including duplicates).
Each suffix $S_{SA[i]}$ has length $N - SA[i]$, contributing $N - SA[i]$ distinct prefixes.
In the sorted Suffix Array, suffix $S_{SA[i]}$ shares a prefix of length $LCP[i]$ with its predecessor $S_{SA[i-1]}$.
Because of prefix monotonicity, any prefix shared with an even earlier suffix $S_{SA[j]}$ ($j < i$) is also shared with $S_{SA[i-1]}$ (since $\text{lcp}(S_{SA[j]}, S_{SA[i]}) \le LCP[i]$).
Thus, exactly $LCP[i]$ prefixes of $S_{SA[i]}$ have already appeared in preceding suffixes!
The number of *new* distinct substrings introduced by suffix $S_{SA[i]}$ is:
$$\text{New Substrings}(i) = (N - SA[i]) - LCP[i]$$
Summing over all suffixes $i \in [0, N - 1]$:
$$\text{Distinct}(S) = \sum_{i=0}^{N-1} (N - SA[i]) - \sum_{i=1}^{N-1} LCP[i] = \frac{N(N + 1)}{2} - \sum_{i=1}^{N-1} LCP[i]$$

This arithmetic evaluation executes in $\mathcal{O}(1)$ time after computing the sum of the $LCP$ array during Kasai's pass!

#### Longest Repeated Substring:
A substring is repeated if and only if it appears at least twice in $S$. Any repeated substring is a common prefix of at least two distinct suffixes.
In the sorted Suffix Array, if two suffixes share a common prefix, the adjacent suffixes between them also share at least that prefix.
Therefore, the maximum length of any repeated substring in $S$ is simply:
$$L_{\max} = \max_{1 \le i < N} LCP[i]$$
If $i^*$ achieves this maximum ($LCP[i^*] = L_{\max}$), then the substring $S[SA[i^*] \dots SA[i^*] + L_{\max} - 1]$ is the longest repeated substring, appearing at positions $SA[i^* - 1]$ and $SA[i^*]$.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, runnable C# (.NET 8+) implementation of `SuffixArrayLcpEngine`. It integrates:
1. Linear-time Suffix Array construction via **SA-IS (Induced Sorting)** with coordinate compression.
2. Inverted Rank Array computation.
3. Kasai's linear-time Longest Common Prefix ($LCP$) array construction.
4. Cache-aligned 1D flat Sparse Table for $\mathcal{O}(1)$ Range Minimum Queries.
5. Zero heap allocation query APIs utilizing `ReadOnlySpan<char>`.
6. Self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Buffers;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;

namespace AdvancedStringAlgorithms
{
    /// <summary>
    /// Production-Level Full-Text Indexing Engine integrating Suffix Array (SA-IS),
    /// Inverse Rank Array, Kasai's LCP Construction, and Flat 1D Sparse Table RMQ.
    /// Guarantees zero heap allocation on query hot paths.
    /// </summary>
    public sealed class SuffixArrayLcpEngine
    {
        private readonly string _text;
        private readonly int _n;
        private readonly int[] _sa;
        private readonly int[] _rank;
        private readonly int[] _lcp;
        private readonly int[] _sparseTable;
        private readonly int _levels;
        private readonly long _distinctSubstringCount;
        private readonly int _longestRepeatedLen;
        private readonly int _longestRepeatedSaIdx;

        /// <summary>
        /// Gets the length of the indexed text.
        /// </summary>
        public int Length => _n;

        /// <summary>
        /// Gets the Suffix Array as a read-only memory span.
        /// </summary>
        public ReadOnlySpan<int> SuffixArray => _sa.AsSpan(0, _n);

        /// <summary>
        /// Gets the Inverse Rank Array as a read-only memory span.
        /// </summary>
        public ReadOnlySpan<int> RankArray => _rank.AsSpan(0, _n);

        /// <summary>
        /// Gets the Longest Common Prefix (LCP) Array as a read-only memory span.
        /// </summary>
        public ReadOnlySpan<int> LcpArray => _lcp.AsSpan(0, _n);

        /// <summary>
        /// Initializes a new instance of the <see cref="SuffixArrayLcpEngine"/> class.
        /// Precomputes Suffix Array, Rank, LCP, and Sparse Table in O(N log N) total time.
        /// </summary>
        /// <param name="text">The source string to index. Must not be null.</param>
        public SuffixArrayLcpEngine(string text)
        {
            ArgumentNullException.ThrowIfNull(text);
            _text = text;
            _n = text.Length;

            if (_n == 0)
            {
                _sa = Array.Empty<int>();
                _rank = Array.Empty<int>();
                _lcp = Array.Empty<int>();
                _sparseTable = Array.Empty<int>();
                _levels = 0;
                _distinctSubstringCount = 0;
                _longestRepeatedLen = 0;
                _longestRepeatedSaIdx = -1;
                return;
            }

            if (_n == 1)
            {
                _sa = new int[] { 0 };
                _rank = new int[] { 0 };
                _lcp = new int[] { 0 };
                _sparseTable = new int[] { 0 };
                _levels = 1;
                _distinctSubstringCount = 1;
                _longestRepeatedLen = 0;
                _longestRepeatedSaIdx = -1;
                return;
            }

            // 1. Construct Suffix Array via linear SA-IS
            _sa = BuildSuffixArraySaIs(_text);

            // 2. Compute Inverse Rank Array
            _rank = new int[_n];
            for (int i = 0; i < _n; i++)
            {
                _rank[_sa[i]] = i;
            }

            // 3. Compute LCP Array via Kasai's Algorithm
            _lcp = ComputeLcpKasai(_text, _sa, _rank);

            // 4. Compute Aggregate Statistics: Distinct Substrings & Longest Repeated
            long totalSubstrings = ((long)_n * (_n + 1)) >> 1;
            long lcpSum = 0;
            int maxLcp = 0;
            int maxLcpIdx = -1;

            for (int i = 1; i < _n; i++)
            {
                int val = _lcp[i];
                lcpSum += val;
                if (val > maxLcp)
                {
                    maxLcp = val;
                    maxLcpIdx = i;
                }
            }

            _distinctSubstringCount = totalSubstrings - lcpSum;
            _longestRepeatedLen = maxLcp;
            _longestRepeatedSaIdx = maxLcpIdx;

            // 5. Precompute Flat 1D Sparse Table over LCP
            _levels = 32 - BitOperations.LeadingZeroCount((uint)_n);
            _sparseTable = new int[_levels * _n];
            BuildSparseTable();
        }

        #region Query APIs (Zero Allocation)

        /// <summary>
        /// Computes the Longest Common Prefix between suffixes starting at text indices
        /// <paramref name="suffixA"/> and <paramref name="suffixB"/> in strictly O(1) time.
        /// </summary>
        /// <param name="suffixA">Starting index of the first suffix.</param>
        /// <param name="suffixB">Starting index of the second suffix.</param>
        /// <returns>Length of the longest common prefix.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetLcp(int suffixA, int suffixB)
        {
            if ((uint)suffixA >= (uint)_n || (uint)suffixB >= (uint)_n)
            {
                throw new ArgumentOutOfRangeException(nameof(suffixA), "Suffix index out of bounds.");
            }

            if (suffixA == suffixB)
            {
                return _n - suffixA;
            }

            int rA = _rank[suffixA];
            int rB = _rank[suffixB];

            if (rA > rB)
            {
                (rA, rB) = (rB, rA);
            }

            // RMQ over LCP array in range [rA + 1, rB]
            return QueryRmq(rA + 1, rB);
        }

        /// <summary>
        /// Computes the Longest Common Prefix between two suffixes identified by their
        /// ranks <paramref name="rankA"/> and <paramref name="rankB"/> in strictly O(1) time.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetLcpByRank(int rankA, int rankB)
        {
            if ((uint)rankA >= (uint)_n || (uint)rankB >= (uint)_n)
            {
                throw new ArgumentOutOfRangeException(nameof(rankA), "Rank out of bounds.");
            }

            if (rankA == rankB)
            {
                return _n - _sa[rankA];
            }

            if (rankA > rankB)
            {
                (rankA, rankB) = (rankB, rankA);
            }

            return QueryRmq(rankA + 1, rankB);
        }

        /// <summary>
        /// Returns the exact count of unique substrings present in the text in O(1) arithmetic time.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long CountDistinctSubstrings() => _distinctSubstringCount;

        /// <summary>
        /// Finds the longest repeating substring in the text with zero heap allocations.
        /// </summary>
        /// <param name="firstOccurrence">Receives the text offset of the first occurrence.</param>
        /// <param name="secondOccurrence">Receives the text offset of the second occurrence.</param>
        /// <returns>A read-only span slice containing the longest repeated substring.</returns>
        public ReadOnlySpan<char> FindLongestRepeatedSubstring(out int firstOccurrence, out int secondOccurrence)
        {
            if (_longestRepeatedLen <= 0)
            {
                firstOccurrence = -1;
                secondOccurrence = -1;
                return ReadOnlySpan<char>.Empty;
            }

            int pos1 = _sa[_longestRepeatedSaIdx - 1];
            int pos2 = _sa[_longestRepeatedSaIdx];

            firstOccurrence = Math.Min(pos1, pos2);
            secondOccurrence = Math.Max(pos1, pos2);

            return _text.AsSpan(firstOccurrence, _longestRepeatedLen);
        }

        /// <summary>
        /// Searches for a pattern in the text using Suffix Array binary search.
        /// Operates with zero heap allocations in O(M log N) time.
        /// </summary>
        /// <param name="pattern">The pattern characters to search for.</param>
        /// <param name="saIndex">Receives the index in SA if found; otherwise -1.</param>
        /// <returns>True if pattern exists in text; otherwise false.</returns>
        public bool ContainsPattern(ReadOnlySpan<char> pattern, out int saIndex)
        {
            if (pattern.IsEmpty)
            {
                saIndex = 0;
                return true;
            }

            int low = 0;
            int high = _n - 1;
            ReadOnlySpan<char> textSpan = _text.AsSpan();

            while (low <= high)
            {
                int mid = low + ((high - low) >> 1);
                int suffixStart = _sa[mid];
                int cmpLen = Math.Min(pattern.Length, _n - suffixStart);

                ReadOnlySpan<char> suffixSlice = textSpan.Slice(suffixStart, cmpLen);
                int cmp = pattern.CompareTo(suffixSlice, StringComparison.Ordinal);

                if (cmp == 0)
                {
                    if (pattern.Length <= _n - suffixStart)
                    {
                        saIndex = mid;
                        return true;
                    }
                    // Pattern is longer than suffix, must search right
                    low = mid + 1;
                }
                else if (cmp < 0)
                {
                    high = mid - 1;
                }
                else
                {
                    low = mid + 1;
                }
            }

            saIndex = -1;
            return false;
        }

        /// <summary>
        /// Finds the contiguous range [left, right] in the Suffix Array where all suffixes
        /// share the specified pattern prefix. Returns (-1, -1) if pattern is absent.
        /// </summary>
        public (int left, int right) FindPatternRange(ReadOnlySpan<char> pattern)
        {
            if (pattern.IsEmpty)
            {
                return (0, _n - 1);
            }

            ReadOnlySpan<char> textSpan = _text.AsSpan();

            // Find lower bound
            int low = 0, high = _n - 1;
            int leftMatch = -1;
            while (low <= high)
            {
                int mid = low + ((high - low) >> 1);
                int suffixStart = _sa[mid];
                int cmpLen = Math.Min(pattern.Length, _n - suffixStart);
                int cmp = pattern.CompareTo(textSpan.Slice(suffixStart, cmpLen), StringComparison.Ordinal);

                if (cmp <= 0)
                {
                    if (cmp == 0 && pattern.Length <= _n - suffixStart)
                    {
                        leftMatch = mid;
                    }
                    high = mid - 1;
                }
                else
                {
                    low = mid + 1;
                }
            }

            if (leftMatch == -1)
            {
                return (-1, -1);
            }

            // Find upper bound
            low = leftMatch;
            high = _n - 1;
            int rightMatch = leftMatch;
            while (low <= high)
            {
                int mid = low + ((high - low) >> 1);
                int suffixStart = _sa[mid];
                int cmpLen = Math.Min(pattern.Length, _n - suffixStart);
                int cmp = pattern.CompareTo(textSpan.Slice(suffixStart, cmpLen), StringComparison.Ordinal);

                if (cmp == 0 && pattern.Length <= _n - suffixStart)
                {
                    rightMatch = mid;
                    low = mid + 1;
                }
                else if (cmp < 0)
                {
                    high = mid - 1;
                }
                else
                {
                    low = mid + 1;
                }
            }

            return (leftMatch, rightMatch);
        }

        #endregion

        #region Internal Algorithmic Core

        /// <summary>
        /// Executes Kasai's algorithm to compute the LCP array in strictly linear O(N) time.
        /// </summary>
        private static int[] ComputeLcpKasai(string text, int[] sa, int[] rank)
        {
            int n = text.Length;
            int[] lcp = new int[n];
            int h = 0;

            for (int i = 0; i < n; i++)
            {
                int r = rank[i];
                if (r > 0)
                {
                    int k = sa[r - 1];
                    // Compare characters advancing h
                    while (i + h < n && k + h < n && text[i + h] == text[k + h])
                    {
                        h++;
                    }

                    lcp[r] = h;

                    // Kasai's decrement invariant
                    if (h > 0)
                    {
                        h--;
                    }
                }
                else
                {
                    // Rank 0 is the lexicographically smallest suffix; no predecessor
                    h = 0;
                }
            }

            return lcp;
        }

        /// <summary>
        /// Precomputes the 1D flat Sparse Table over the LCP array.
        /// Flattened layout: element at [level, i] is stored at offset: (level * _n) + i.
        /// Eliminates double pointer indirection of jagged int[][] arrays.
        /// </summary>
        private void BuildSparseTable()
        {
            // Level 0: direct copy of LCP
            Array.Copy(_lcp, 0, _sparseTable, 0, _n);

            for (int level = 1; level < _levels; level++)
            {
                int span = 1 << (level - 1);
                int prevRow = (level - 1) * _n;
                int currRow = level * _n;
                int limit = _n - (1 << level) + 1;

                for (int i = 0; i < limit; i++)
                {
                    int val1 = _sparseTable[prevRow + i];
                    int val2 = _sparseTable[prevRow + i + span];
                    _sparseTable[currRow + i] = Math.Min(val1, val2);
                }
            }
        }

        /// <summary>
        /// Queries the minimum value in the LCP array over range [left, right] in O(1) time.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int QueryRmq(int left, int right)
        {
            int length = right - left + 1;
            int k = 31 - BitOperations.LeadingZeroCount((uint)length);
            int row = k * _n;

            int val1 = _sparseTable[row + left];
            int val2 = _sparseTable[row + right - (1 << k) + 1];

            return Math.Min(val1, val2);
        }

        #endregion

        #region Linear Suffix Array SA-IS Implementation

        /// <summary>
        /// Linear Suffix Array construction via SA-IS with coordinate compression.
        /// </summary>
        private static int[] BuildSuffixArraySaIs(string text)
        {
            int n = text.Length;

            // Coordinate compression of characters to minimize alphabet size K
            int[] chars = new int[n];
            for (int i = 0; i < n; i++)
            {
                chars[i] = text[i];
            }

            int[] sortedChars = (int[])chars.Clone();
            Array.Sort(sortedChars);

            int alphabetSize = 1;
            for (int i = 1; i < n; i++)
            {
                if (sortedChars[i] != sortedChars[i - 1])
                {
                    alphabetSize++;
                }
            }

            // Map each character to rank 1..alphabetSize; sentinel is 0
            int[] compressed = new int[n + 1];
            for (int i = 0; i < n; i++)
            {
                // Binary search for rank
                int low = 0, high = n - 1;
                int target = chars[i];
                int rank = 0;
                while (low <= high)
                {
                    int mid = low + ((high - low) >> 1);
                    if (sortedChars[mid] >= target)
                    {
                        if (sortedChars[mid] == target) rank = mid;
                        high = mid - 1;
                    }
                    else
                    {
                        low = mid + 1;
                    }
                }

                // Compress to unique values
                int uniqueRank = 1;
                for (int j = 1; j <= rank; j++)
                {
                    if (sortedChars[j] != sortedChars[j - 1]) uniqueRank++;
                }
                compressed[i] = uniqueRank;
            }

            compressed[n] = 0; // Sentinel $ is strictly smallest (0)
            int k = alphabetSize + 1;

            int[] saSentinel = new int[n + 1];
            SaIsCore(compressed, saSentinel, n + 1, k);

            // Suffix Array of original text is saSentinel[1..n]
            int[] sa = new int[n];
            Array.Copy(saSentinel, 1, sa, 0, n);
            return sa;
        }

        /// <summary>
        /// Recursive SA-IS core algorithm operating on integer tokens with sentinel 0.
        /// </summary>
        private static void SaIsCore(int[] s, int[] sa, int n, int k)
        {
            if (n == 1)
            {
                sa[0] = 0;
                return;
            }

            // Step 1: Classify characters into S-type (true) and L-type (false)
            bool[] isS = new bool[n];
            isS[n - 1] = true; // Sentinel is S-type

            for (int i = n - 2; i >= 0; i--)
            {
                if (s[i] < s[i + 1])
                {
                    isS[i] = true;
                }
                else if (s[i] > s[i + 1])
                {
                    isS[i] = false;
                }
                else
                {
                    isS[i] = isS[i + 1];
                }
            }

            // Step 2: Find all LMS (Left-Most S) positions
            int[] lmsMap = new int[n];
            Array.Fill(lmsMap, -1);
            int lmsCount = 0;

            for (int i = 1; i < n; i++)
            {
                if (isS[i] && !isS[i - 1])
                {
                    lmsMap[i] = lmsCount++;
                }
            }

            int[] lms = new int[lmsCount];
            int lmsIdx = 0;
            for (int i = 1; i < n; i++)
            {
                if (isS[i] && !isS[i - 1])
                {
                    lms[lmsIdx++] = i;
                }
            }

            // Step 3: Bucket counts
            int[] bucketCounts = new int[k];
            for (int i = 0; i < n; i++)
            {
                bucketCounts[s[i]]++;
            }

            int[] bucketHead = new int[k];
            int[] bucketEnd = new int[k];

            void ResetBuckets()
            {
                int sum = 0;
                for (int i = 0; i < k; i++)
                {
                    bucketHead[i] = sum;
                    sum += bucketCounts[i];
                    bucketEnd[i] = sum;
                }
            }

            void InduceSort(ReadOnlySpan<int> lmsItems)
            {
                Array.Fill(sa, -1);
                ResetBuckets();

                // Place LMS items at the end of their buckets
                for (int i = lmsItems.Length - 1; i >= 0; i--)
                {
                    int pos = lmsItems[i];
                    int ch = s[pos];
                    sa[--bucketEnd[ch]] = pos;
                }

                // Induce L-type items from left to right
                ResetBuckets();
                for (int i = 0; i < n; i++)
                {
                    int pos = sa[i] - 1;
                    if (pos >= 0 && !isS[pos])
                    {
                        int ch = s[pos];
                        sa[bucketHead[ch]++] = pos;
                    }
                }

                // Induce S-type items from right to left
                ResetBuckets();
                for (int i = n - 1; i >= 0; i--)
                {
                    int pos = sa[i] - 1;
                    if (pos >= 0 && isS[pos])
                    {
                        int ch = s[pos];
                        sa[--bucketEnd[ch]] = pos;
                    }
                }
            }

            // Step 4: Initial sort of LMS substrings
            InduceSort(lms);

            // Extract sorted LMS positions
            int[] orderedLms = new int[lmsCount];
            int ptr = 0;
            for (int i = 0; i < n; i++)
            {
                if (lmsMap[sa[i]] != -1)
                {
                    orderedLms[ptr++] = sa[i];
                }
            }

            // Step 5: Check LMS uniqueness and name LMS substrings
            int[] lmsNames = new int[lmsCount];
            int name = 0;
            lmsNames[lmsMap[orderedLms[0]]] = 0;

            bool LmsEqual(int i, int j)
            {
                int d = 0;
                while (true)
                {
                    if (s[i + d] != s[j + d] || isS[i + d] != isS[j + d])
                    {
                        return false;
                    }

                    if (d > 0 && ((isS[i + d] && !isS[i + d - 1]) || (isS[j + d] && !isS[j + d - 1])))
                    {
                        return (isS[i + d] && !isS[i + d - 1]) && (isS[j + d] && !isS[j + d - 1]);
                    }

                    d++;
                }
            }

            for (int i = 1; i < lmsCount; i++)
            {
                int prev = orderedLms[i - 1];
                int curr = orderedLms[i];
                if (!LmsEqual(prev, curr))
                {
                    name++;
                }
                lmsNames[lmsMap[curr]] = name;
            }

            // Step 6: If names are not unique, recurse on reduced LMS string
            if (name < lmsCount - 1)
            {
                int[] subSa = new int[lmsCount];
                SaIsCore(lmsNames, subSa, lmsCount, name + 1);

                for (int i = 0; i < lmsCount; i++)
                {
                    orderedLms[i] = lms[subSa[i]];
                }
            }

            // Step 7: Final induced sort with correctly sorted LMS suffixes
            InduceSort(orderedLms);
        }

        #endregion
    }

    /// <summary>
    /// Self-validating test harness for the SuffixArrayLcpEngine.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("===================================================================");
            Console.WriteLine(">>> Executing SuffixArrayLcpEngine Self-Validating Test Harness <<<");
            Console.WriteLine("===================================================================");

            TestEmptyString();
            TestSingleCharacter();
            TestHomogeneousString();
            TestClassicBanana();
            TestClassicAbracadabra();
            TestArbitraryLcpCorrectness();
            TestDistinctSubstringEquivalence();
            TestLongestRepeatedSubstring();
            TestPatternMatchingRange();
            TestRandomStress();

            Console.WriteLine("\n[PASS] All SuffixArrayLcpEngine production-level assertions succeeded!");
        }

        private static void TestEmptyString()
        {
            var engine = new SuffixArrayLcpEngine(string.Empty);
            Debug.Assert(engine.Length == 0);
            Debug.Assert(engine.CountDistinctSubstrings() == 0);
            var rep = engine.FindLongestRepeatedSubstring(out int p1, out int p2);
            Debug.Assert(rep.IsEmpty && p1 == -1 && p2 == -1);
            Console.WriteLine("[PASS] Empty string boundary verified.");
        }

        private static void TestSingleCharacter()
        {
            var engine = new SuffixArrayLcpEngine("a");
            Debug.Assert(engine.Length == 1);
            Debug.Assert(engine.CountDistinctSubstrings() == 1);
            Debug.Assert(engine.GetLcp(0, 0) == 1);
            var rep = engine.FindLongestRepeatedSubstring(out int p1, out int p2);
            Debug.Assert(rep.IsEmpty && p1 == -1 && p2 == -1);
            Console.WriteLine("[PASS] Single character boundary verified.");
        }

        private static void TestHomogeneousString()
        {
            string s = "aaaaa"; // N = 5
            var engine = new SuffixArrayLcpEngine(s);
            // Suffixes: "a", "aa", "aaa", "aaaa", "aaaaa"
            // Distinct substrings: "a", "aa", "aaa", "aaaa", "aaaaa" -> count = 5
            Debug.Assert(engine.CountDistinctSubstrings() == 5);
            // Longest repeated: "aaaa" (length 4)
            var rep = engine.FindLongestRepeatedSubstring(out int p1, out int p2);
            Debug.Assert(rep.SequenceEqual("aaaa".AsSpan()));
            Debug.Assert(p1 == 0 && p2 == 1);
            Console.WriteLine("[PASS] Homogeneous repetitive string verified.");
        }

        private static void TestClassicBanana()
        {
            string s = "banana";
            var engine = new SuffixArrayLcpEngine(s);

            // Suffix Array must be: [5, 3, 1, 0, 4, 2]
            // "a", "ana", "anana", "banana", "na", "nana"
            int[] expectedSa = { 5, 3, 1, 0, 4, 2 };
            for (int i = 0; i < s.Length; i++)
            {
                Debug.Assert(engine.SuffixArray[i] == expectedSa[i], $"SA[{i}] mismatch on banana.");
            }

            // LCP must be: [0, 1, 3, 0, 0, 2]
            int[] expectedLcp = { 0, 1, 3, 0, 0, 2 };
            for (int i = 0; i < s.Length; i++)
            {
                Debug.Assert(engine.LcpArray[i] == expectedLcp[i], $"LCP[{i}] mismatch on banana.");
            }

            // Total substrings: 6 * 7 / 2 = 21. Sum LCP = 1 + 3 + 0 + 0 + 2 = 6.
            // Distinct substrings = 21 - 6 = 15.
            Debug.Assert(engine.CountDistinctSubstrings() == 15);

            // Longest repeated substring: "ana" (length 3)
            var rep = engine.FindLongestRepeatedSubstring(out int p1, out int p2);
            Debug.Assert(rep.SequenceEqual("ana".AsSpan()));
            Debug.Assert(p1 == 1 && p2 == 3);

            Console.WriteLine("[PASS] Classic 'banana' indices, LCP, and repeats verified.");
        }

        private static void TestClassicAbracadabra()
        {
            string s = "abracadabra";
            var engine = new SuffixArrayLcpEngine(s);

            // Distinct substrings check
            Debug.Assert(engine.CountDistinctSubstrings() == 54);

            // Longest repeated substring: "abra" (length 4)
            var rep = engine.FindLongestRepeatedSubstring(out int p1, out int p2);
            Debug.Assert(rep.SequenceEqual("abra".AsSpan()));
            Debug.Assert(p1 == 0 && p2 == 7);

            Console.WriteLine("[PASS] Classic 'abracadabra' verified.");
        }

        private static void TestArbitraryLcpCorrectness()
        {
            string s = "abracadabracadabra";
            var engine = new SuffixArrayLcpEngine(s);

            for (int i = 0; i < s.Length; i++)
            {
                for (int j = 0; j < s.Length; j++)
                {
                    // Compute naive ground truth
                    int naive = 0;
                    while (i + naive < s.Length && j + naive < s.Length && s[i + naive] == s[j + naive])
                    {
                        naive++;
                    }

                    int fast = engine.GetLcp(i, j);
                    Debug.Assert(naive == fast, $"LCP mismatch at ({i}, {j}): naive={naive}, fast={fast}");
                }
            }

            Console.WriteLine("[PASS] All-pairs arbitrary suffix LCP queries verified against naive matching.");
        }

        private static void TestDistinctSubstringEquivalence()
        {
            string[] testCases = { "cacao", "mississippi", "xyzxyz", "abcde" };

            foreach (string word in testCases)
            {
                var engine = new SuffixArrayLcpEngine(word);

                // Brute force distinct substrings with HashSet
                var bruteSet = new System.Collections.Generic.HashSet<string>();
                for (int i = 0; i < word.Length; i++)
                {
                    for (int j = i + 1; j <= word.Length; j++)
                    {
                        bruteSet.Add(word.Substring(i, j - i));
                    }
                }

                long engineCount = engine.CountDistinctSubstrings();
                Debug.Assert(engineCount == bruteSet.Count,
                    $"Distinct substring mismatch on '{word}': engine={engineCount}, brute={bruteSet.Count}");
            }

            Console.WriteLine("[PASS] Distinct substring counts verified against brute-force sets.");
        }

        private static void TestLongestRepeatedSubstring()
        {
            string s = "banana";
            var engine = new SuffixArrayLcpEngine(s);
            var sub = engine.FindLongestRepeatedSubstring(out int pos1, out int pos2);

            Debug.Assert(sub.SequenceEqual("ana".AsSpan()));
            Debug.Assert(s.AsSpan(pos1, sub.Length).SequenceEqual(sub));
            Debug.Assert(s.AsSpan(pos2, sub.Length).SequenceEqual(sub));

            Console.WriteLine("[PASS] Longest repeated substring offsets and content verified.");
        }

        private static void TestPatternMatchingRange()
        {
            string text = "banana";
            var engine = new SuffixArrayLcpEngine(text);

            // Pattern "an" appears at indices 1 ("anana") and 3 ("ana")
            var (left, right) = engine.FindPatternRange("an".AsSpan());
            Debug.Assert(left != -1 && right != -1);
            Debug.Assert(right - left + 1 == 2);

            // Non-existent pattern
            var (noneL, noneR) = engine.FindPatternRange("xyz".AsSpan());
            Debug.Assert(noneL == -1 && noneR == -1);

            Console.WriteLine("[PASS] Pattern matching binary search range verified.");
        }

        private static void TestRandomStress()
        {
            var rand = new Random(42);
            for (int iter = 0; iter < 20; iter++)
            {
                int len = rand.Next(10, 80);
                char[] chars = new char[len];
                for (int i = 0; i < len; i++)
                {
                    chars[i] = (char)('a' + rand.Next(0, 4)); // Alphabet of size 4
                }
                string text = new string(chars);
                var engine = new SuffixArrayLcpEngine(text);

                // Verify distinct substrings
                var set = new System.Collections.Generic.HashSet<string>();
                for (int i = 0; i < len; i++)
                {
                    for (int j = i + 1; j <= len; j++)
                    {
                        set.Add(text.Substring(i, j - i));
                    }
                }
                Debug.Assert(engine.CountDistinctSubstrings() == set.Count);

                // Sample 50 random LCP pairs
                for (int q = 0; q < 50; q++)
                {
                    int i = rand.Next(0, len);
                    int j = rand.Next(0, len);
                    int naive = 0;
                    while (i + naive < len && j + naive < len && text[i + naive] == text[j + naive])
                    {
                        naive++;
                    }
                    Debug.Assert(engine.GetLcp(i, j) == naive);
                }
            }

            Console.WriteLine("[PASS] Randomized stress testing passed without discrepancies.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time Complexity Proofs

```
┌─────────────────────────────────┬───────────────────┬─────────────────────────────────────────────────┐
│ COMPONENT                       │ TIME COMPLEXITY   │ FORMAL DERIVATION & PROOF BASIS                 │
├─────────────────────────────────┼───────────────────┼─────────────────────────────────────────────────┤
│ 1. Coordinate Compression       │ O(N log N)        │ Array.Sort on unique alphabet tokens (N <= 64k).│
│ 2. SA-IS Construction           │ O(N)              │ T(N) = T(N / 2) + O(N) => O(N) geometric sum.   │
│ 3. Inverse Rank Array           │ O(N)              │ Single linear pass: rank[sa[i]] = i.            │
│ 4. Kasai LCP Construction       │ O(N)              │ Potential function Phi(h): <= 2N increments.    │
│ 5. Sparse Table Precomputation  │ O(N log N)        │ (log2 N + 1) levels, each evaluating N cells.   │
│ 6. Arbitrary Suffix LCP Query   │ O(1)              │ 2 table lookups + Math.Min via LZCNT.           │
│ 7. Distinct Substring Count     │ O(1)              │ Arithmetic formula using cached sum(LCP).       │
│ 8. Longest Repeated Substring   │ O(1)              │ Max LCP scanned once in O(N) during build.      │
└─────────────────────────────────┴───────────────────┴─────────────────────────────────────────────────┘
```

#### Detailed Proof of Kasai's $\mathcal{O}(N)$ Amortized Bounds:
Let the potential function $\Phi(i)$ denote the value of the matching length counter $h$ after processing text position $i$:
$$\Phi(i) = h_i \ge 0$$
At step $i = 0$, $h_{\text{initial}} \ge 0$.
When moving from step $i - 1$ to step $i$, Kasai's Decrement Inequality guarantees that $h$ decrements by at most 1:
$$h_{\text{start}} \ge h_{i-1} - 1$$
During the character extension loop, $h$ increases by some non-negative integer $c_i \ge 0$, performing $c_i + 1$ character comparisons (one mismatch terminates the loop).
Thus:
$$h_i = h_{\text{start}} + c_i \ge h_{i-1} - 1 + c_i$$
Rearranging for $c_i$:
$$c_i \le h_i - h_{i-1} + 1$$
Summing across all $N$ positions $i = 0, 1, \dots, N - 1$:
$$\sum_{i=0}^{N-1} c_i \le \sum_{i=0}^{N-1} (h_i - h_{i-1}) + \sum_{i=0}^{N-1} 1 = (h_{N-1} - h_{-1}) + N$$
Because $0 \le h_{N-1} \le N$ and $h_{-1} = 0$:
$$\sum_{i=0}^{N-1} c_i \le N + N = 2N$$
The total number of inner while-loop character comparisons is:
$$\text{Total Comparisons} = \sum_{i=0}^{N-1} (c_i + 1) = \sum_{i=0}^{N-1} c_i + N \le 2N + N = 3N = \mathcal{O}(N)$$

#### Detailed Proof of Sparse Table $\mathcal{O}(1)$ RMQ Complexity:
To answer $\text{RMQ}(L, R)$, the length of the query range is $\text{len} = R - L + 1$.
The highest power of two that fits within $\text{len}$ is:
$$k = \lfloor \log_2(\text{len}) \rfloor = 31 - \text{BitOperations.LeadingZeroCount}((uint)\text{len})$$
On modern x86-64 processors, `BitOperations.LeadingZeroCount` compiles directly to the single-cycle hardware instruction `LZCNT` (or `BSR` on older microarchitectures). On ARM64, it maps to `CLZ`.
The two intervals evaluated are:
$$I_1 = [L, L + 2^k - 1], \quad I_2 = [R - 2^k + 1, R]$$
Since $2^k \le \text{len} < 2^{k+1}$, these two intervals overlap and their union covers $[L, R]$ completely.
Because the lookup table `_sparseTable` is a single contiguous flat 1D array, the memory offset calculation is:
$$\text{offset}_1 = k \cdot N + L, \quad \text{offset}_2 = k \cdot N + (R - 2^k + 1)$$
The query consists of exactly two memory reads and one integer comparison (`Math.Min`), guaranteeing strict $\mathcal{O}(1)$ deterministic execution without branches.

---

### 3.2 Space Complexity & Memory Footprint Analysis

```
MEMORY FOOTPRINT COMPARISON (N = 1,000,000 ASCII Characters)
┌─────────────────────────────┬───────────────────────────┬─────────────────────────────────────────────┐
│ DATA STRUCTURE              │ FORMAL MEMORY FORMULA     │ FOOTPRINT FOR N = 1,000,000 CHARACTERS      │
├─────────────────────────────┼───────────────────────────┼─────────────────────────────────────────────┤
│ Suffix Tree (Ukkonen)       │ 40N to 80N bytes          │ 40.0 MB – 80.0 MB (Heavily pointer-bound)   │
│ Suffix Automaton (SAM/DAWG) │ 32N to 48N bytes          │ 32.0 MB – 48.0 MB (Graph nodes + edges)     │
│ Suffix Array + LCP Only     │ 8N bytes (SA + LCP)       │ 8.0 MB (Ultra-compact contiguous arrays)    │
│ Suffix Array + LCP + ST RMQ │ (12 + 4 * ceil(log2 N))N  │ 12 MB + 4 * 20 MB = 92.0 MB (Flat arrays)   │
└─────────────────────────────┴───────────────────────────┴─────────────────────────────────────────────┘
```

#### CLR Memory Alignment & The Flat 1D Array Layout:
In .NET 8, a multi-dimensional jagged array `int[levels][]` incurs severe runtime penalties:
1. **Object Header Overhead:** Each sub-array is an independent managed heap object carrying a 16-byte object header and an 8-byte method table pointer (total 24 bytes per row).
2. **Double Pointer Indirection:** Accessing `table[k][i]` requires dereferencing the outer array to obtain the row reference, followed by a second pointer offset to reach the integer. This introduces a mandatory dependent load stall in the CPU pipeline.
3. **Cache Line Dispersal:** Sub-arrays are allocated independently across different regions of the Small Object Heap (SOH), destroying spatial cache locality.

Our `SuffixArrayLcpEngine` flattens the Sparse Table into a **single 1D array**:
```csharp
private readonly int[] _sparseTable; // Length: levels * N
```
- Stride access `_sparseTable[row + i]` is converted by RyuJIT into a single base-plus-scaled-index machine instruction:
  `mov eax, [rdi + rdx*4]`
- Contiguous storage ensures that adjacent query elements share the same 64-byte L1 CPU cache lines.

---

### 3.3 Hardware Sympathy: Cache Lines, Branch Prediction & Vectorization

```
CPU L1 DATA CACHE LINE UTILIZATION (64 BYTES = 16 INTEGERS)
[ int 0 ][ int 1 ][ int 2 ][ int 3 ][ int 4 ][ int 5 ][ int 6 ][ int 7 ][ int 8 ][ int 9 ][int 10][int 11][int 12][int 13][int 14][int 15]
|<------------------------------------------ SINGLE 64-BYTE CACHE LINE ------------------------------------------>|
```

1. **Sequential Kasai Traversal:** In Kasai's algorithm, the loop iterates $i = 0, 1, \dots, N - 1$ sequentially through the string $S$. The hardware L1 Stream Prefetcher automatically detects this forward stride, fetching upcoming cache lines from L2/L3 before the CPU even requests them.
2. **Predictable Branching:** In the character comparison loop `while (i + h < n && k + h < n && text[i + h] == text[k + h])`, consecutive suffixes in the sorted Suffix Array share extensive prefixes. The hardware Two-Level Adaptive Branch Predictor quickly locks onto the matching branch condition, minimizing pipeline flush penalties.
3. **Elimination of Heap Allocations:** All query methods (`GetLcp`, `CountDistinctSubstrings`, `ContainsPattern`, `FindPatternRange`) accept and return `ReadOnlySpan<char>` or scalar integers, creating zero GC pressure and executing entirely in CPU registers and stack frames.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Step-by-Step Kasai Trace on `"banana$"`

Let $S = \text{"banana\$"}$ with length $N = 7$. Sentinel `$` is ASCII $36$ (strictly smaller than `'a'`).

```
Suffix Indices & Content:
0: "banana$"
1: "anana$"
2: "nana$"
3: "ana$"
4: "na$"
5: "a$"
6: "$"

Lexicographically Sorted Suffixes (Suffix Array SA):
r | SA[r] | Suffix S_{SA[r]}
--+-------+-----------------
0 |   6   | "$"
1 |   5   | "a$"
2 |   3   | "ana$"
3 |   1   | "anana$"
4 |   0   | "banana$"
5 |   4   | "na$"
6 |   2   | "nana$"

Inverse Rank Array (rank[i]):
i       | 0 | 1 | 2 | 3 | 4 | 5 | 6
rank[i] | 4 | 3 | 6 | 2 | 5 | 1 | 0
```

#### Detailed Execution Trace Table:

| Step $i$ | Suffix $S_i$ | Rank $r$ | Predecessor $k = SA[r-1]$ | Predecessor Suffix $S_k$ | Initial $h = \max(0, h-1)$ | Character Comparisons ($S[i+h] == S[k+h]$) | Final $h$ | Assigned Value | Next $h$ |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **0** | `"banana$"` | 4 | 1 | `"anana$"` | $0$ | $S[0]('b') \neq S[1]('a')$ | 0 | $LCP[4] = 0$ | 0 |
| **1** | `"anana$"` | 3 | 3 | `"ana$"` | $0$ | $S[1]('a') == S[3]('a') \implies h=1$<br>$S[2]('n') == S[4]('n') \implies h=2$<br>$S[3]('a') == S[5]('a') \implies h=3$<br>$S[4]('n') \neq S[6]('\$') \implies \text{Stop}$ | 3 | $LCP[3] = 3$ | 2 |
| **2** | `"nana$"` | 6 | 4 | `"na$"` | $2$ (Guaranteed by inequality!) | $h$ starts at 2! No check needed for first 2 chars!<br>$S[2+2]('n') \neq S[4+2]('\$') \implies \text{Stop}$ | 2 | $LCP[6] = 2$ | 1 |
| **3** | `"ana$"` | 2 | 5 | `"a$"` | $1$ (Guaranteed by inequality!) | $h$ starts at 1! No check needed for first char!<br>$S[3+1]('n') \neq S[5+1]('\$') \implies \text{Stop}$ | 1 | $LCP[2] = 1$ | 0 |
| **4** | `"na$"` | 5 | 0 | `"banana$"` | $0$ | $S[4]('n') \neq S[0]('b') \implies \text{Stop}$ | 0 | $LCP[5] = 0$ | 0 |
| **5** | `"a$"` | 1 | 6 | `"$"` | $0$ | $S[5]('a') \neq S[6]('\$') \implies \text{Stop}$ | 0 | $LCP[1] = 0$ | 0 |
| **6** | `"$"` | 0 | - | (None) | $0$ | $r = 0$, skip predecessor comparison | 0 | $LCP[0] = 0$ | 0 |

```
FINAL ARRAYS:
r        | 0 | 1  | 2   | 3     | 4       | 5   | 6
SA[r]    | 6 | 5  | 3   | 1     | 0       | 4   | 2
Suffix   | $ | a$ | ana$| anana$| banana$ | na$ | nana$
LCP[r]   | 0 | 0  | 1   | 3     | 0       | 0   | 2

Notice the power of the Decrement Inequality at Step 2:
At Step 1, S_1 ("anana$") and S_3 ("ana$") matched for 3 characters ("ana").
At Step 2, S_2 ("nana$") and S_4 ("na$") were guaranteed to match for at least 3 - 1 = 2 characters ("na")!
The algorithm skipped 2 comparisons entirely!
```

---

### 4.2 Step-by-Step Sparse Table Walkthrough on $LCP$

Consider the $LCP$ array computed for `"banana"` (without terminal sentinel, length $N = 6$):
$$LCP = [0, 1, 3, 0, 0, 2]$$

```
Level 0 (Length 2^0 = 1):
ST[0, i] = LCP[i]
ST[0] = [ 0, 1, 3, 0, 0, 2 ]

Level 1 (Length 2^1 = 2):
ST[1, i] = min(ST[0, i], ST[0, i + 1])
ST[1, 0] = min(0, 1) = 0
ST[1, 1] = min(1, 3) = 1
ST[1, 2] = min(3, 0) = 0
ST[1, 3] = min(0, 0) = 0
ST[1, 4] = min(0, 2) = 0
ST[1] = [ 0, 1, 0, 0, 0, - ]

Level 2 (Length 2^2 = 4):
ST[2, i] = min(ST[1, i], ST[1, i + 2])
ST[2, 0] = min(ST[1, 0], ST[1, 2]) = min(0, 0) = 0
ST[2, 1] = min(ST[1, 1], ST[1, 3]) = min(1, 0) = 0
ST[2, 2] = min(ST[1, 2], ST[1, 4]) = min(0, 0) = 0
ST[2] = [ 0, 0, 0, -, -, - ]

QUERY WALKTHROUGHS:

Query 1: What is LCP between suffix S_1 ("anana") and suffix S_3 ("ana")?
1. Lookup ranks: rank[1] = 2, rank[3] = 1.
2. Order ranks: rA = 1, rB = 2.
3. RMQ Range: [rA + 1, rB] = [2, 2].
4. Length = 1. k = floor(log2(1)) = 0.
5. Answer = min(ST[0, 2], ST[0, 2]) = 3.
Conclusion: "anana" and "ana" share a prefix of length 3 ("ana"). Correct!

Query 2: What is LCP between suffix S_1 ("anana") and suffix S_5 ("a")?
1. Lookup ranks: rank[1] = 2, rank[5] = 0.
2. Order ranks: rA = 0, rB = 2.
3. RMQ Range: [0 + 1, 2] = [1, 2].
4. Length = 2. k = floor(log2(2)) = 1.
5. Answer = min(ST[1, 1], ST[1, 2 - 2 + 1]) = min(ST[1, 1], ST[1, 1]) = 1.
Conclusion: "anana" and "a" share a prefix of length 1 ("a"). Correct!

Query 3: What is LCP between suffix S_0 ("banana") and suffix S_2 ("nana")?
1. Lookup ranks: rank[0] = 3, rank[2] = 5.
2. Order ranks: rA = 3, rB = 5.
3. RMQ Range: [3 + 1, 5] = [4, 5].
4. Length = 2. k = floor(log2(2)) = 1.
5. Answer = min(ST[1, 4], ST[1, 4]) = 0.
Conclusion: "banana" and "nana" share 0 common prefix characters. Correct!
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: [LeetCode 1062] Longest Repeating Substring

#### Problem Statement:
Given a string `s`, find out the length of the longest repeating substring(s). Return `0` if no repeating substring exists.
*Constraints:* $2 \le s.\text{length} \le 2000$, consisting of lowercase English letters.

#### Algorithmic Formulation:
Any repeating substring must appear at least twice in $s$. If a substring of length $L$ appears at two different indices $i$ and $j$, it is a common prefix of length at least $L$ between suffixes $S_i$ and $S_j$.
In the sorted Suffix Array, suffixes sharing long prefixes are adjacent. The maximum length of any repeated substring is simply the maximum element in the $LCP$ array:
$$\text{Result} = \max_{1 \le i < N} LCP[i]$$
Using Kasai's algorithm, this runs in strictly $\mathcal{O}(N)$ time and space, completely dominating the classic Binary Search + Rabin-Karp rolling hash approach ($\mathcal{O}(N \log N)$).

#### Production-Level C# Solution:

```csharp
public class LeetCode1062_LongestRepeatingSubstring
{
    public int LongestRepeatingSubstring(string s)
    {
        if (string.IsNullOrEmpty(s) || s.Length <= 1)
        {
            return 0;
        }

        int n = s.Length;

        // Step 1: Build Suffix Array using doubling or SA-IS
        int[] sa = BuildSuffixArray(s);

        // Step 2: Build Inverse Rank Array
        int[] rank = new int[n];
        for (int i = 0; i < n; i++)
        {
            rank[sa[i]] = i;
        }

        // Step 3: Run Kasai's Algorithm and track maximum LCP
        int maxLcp = 0;
        int h = 0;

        for (int i = 0; i < n; i++)
        {
            int r = rank[i];
            if (r > 0)
            {
                int k = sa[r - 1];
                while (i + h < n && k + h < n && s[i + h] == s[k + h])
                {
                    h++;
                }

                if (h > maxLcp)
                {
                    maxLcp = h;
                }

                if (h > 0)
                {
                    h--;
                }
            }
            else
            {
                h = 0;
            }
        }

        return maxLcp;
    }

    private static int[] BuildSuffixArray(string s)
    {
        int n = s.Length;
        int[] sa = new int[n];
        int[] rank = new int[n];

        for (int i = 0; i < n; i++)
        {
            sa[i] = i;
            rank[i] = s[i];
        }

        int[] tmpRank = new int[n];
        for (int k = 1; k < n; k <<= 1)
        {
            Array.Sort(sa, (a, b) =>
            {
                if (rank[a] != rank[b])
                    return rank[a].CompareTo(rank[b]);
                int ra = a + k < n ? rank[a + k] : -1;
                int rb = b + k < n ? rank[b + k] : -1;
                return ra.CompareTo(rb);
            });

            tmpRank[sa[0]] = 0;
            for (int i = 1; i < n; i++)
            {
                int prev = sa[i - 1];
                int curr = sa[i];
                bool diff = rank[prev] != rank[curr] ||
                            (prev + k < n ? rank[prev + k] : -1) != (curr + k < n ? rank[curr + k] : -1);
                tmpRank[curr] = tmpRank[prev] + (diff ? 1 : 0);
            }

            Array.Copy(tmpRank, rank, n);
            if (rank[sa[n - 1]] == n - 1) break;
        }

        return sa;
    }
}
```

*Complexity:*
- **Time Complexity:** $\mathcal{O}(N)$ using SA-IS + Kasai (or $\mathcal{O}(N \log^2 N)$ with doubling sort).
- **Space Complexity:** $\mathcal{O}(N)$ auxiliary memory for $SA$ and $rank$ arrays.

---

### Problem 2: [CSES 2102] Finding Patterns

#### Problem Statement:
Given a string $S$ of length $N$ and $K$ query patterns $P_1, P_2, \dots, P_K$ of lengths $M_i$, determine for each pattern whether it appears as a substring in $S$.
*Constraints:* $N \le 10^5$, $\sum M_i \le 5 \cdot 10^5$, lowercase English alphabet.

#### Algorithmic Formulation:
All occurrences of a pattern $P$ in string $S$ correspond to prefixes of suffixes in the Suffix Array.
Because the Suffix Array is lexicographically sorted, all suffixes starting with $P$ form a **contiguous range** in $SA$:
$$SA[\text{left} \dots \text{right}]$$
We can determine whether $P$ exists in $S$ using binary search over $SA$:
- In each step of binary search, compare $P$ against the suffix $S_{SA[\text{mid}]}$.
- A standard binary search takes $\mathcal{O}(M \log N)$ per query.
- For $K$ queries, total time is $\mathcal{O}(N + \sum M_i \log N)$, easily fitting within the 1.0s time limit.

#### Production-Level C# Solution:

```csharp
public sealed class CSES_FindingPatterns
{
    private readonly string _text;
    private readonly int[] _sa;
    private readonly int _n;

    public CSES_FindingPatterns(string text)
    {
        _text = text;
        _n = text.Length;
        _sa = BuildSuffixArray(text);
    }

    public bool Exists(ReadOnlySpan<char> pattern)
    {
        if (pattern.IsEmpty) return true;

        int low = 0;
        int high = _n - 1;
        ReadOnlySpan<char> textSpan = _text.AsSpan();

        while (low <= high)
        {
            int mid = low + ((high - low) >> 1);
            int suffixStart = _sa[mid];
            int cmpLen = Math.Min(pattern.Length, _n - suffixStart);

            ReadOnlySpan<char> suffixSlice = textSpan.Slice(suffixStart, cmpLen);
            int cmp = pattern.CompareTo(suffixSlice, StringComparison.Ordinal);

            if (cmp == 0)
            {
                if (pattern.Length <= _n - suffixStart)
                {
                    return true;
                }
                // Pattern is longer than suffix: pattern > suffix
                low = mid + 1;
            }
            else if (cmp < 0)
            {
                high = mid - 1;
            }
            else
            {
                low = mid + 1;
            }
        }

        return false;
    }

    private static int[] BuildSuffixArray(string s)
    {
        int n = s.Length;
        int[] sa = new int[n];
        int[] rank = new int[n];
        for (int i = 0; i < n; i++) { sa[i] = i; rank[i] = s[i]; }

        int[] tmp = new int[n];
        for (int k = 1; k < n; k <<= 1)
        {
            Array.Sort(sa, (a, b) =>
            {
                if (rank[a] != rank[b]) return rank[a].CompareTo(rank[b]);
                int ra = a + k < n ? rank[a + k] : -1;
                int rb = b + k < n ? rank[b + k] : -1;
                return ra.CompareTo(rb);
            });

            tmp[sa[0]] = 0;
            for (int i = 1; i < n; i++)
            {
                bool diff = rank[sa[i - 1]] != rank[sa[i]] ||
                            (sa[i - 1] + k < n ? rank[sa[i - 1] + k] : -1) != (sa[i] + k < n ? rank[sa[i] + k] : -1);
                tmp[sa[i]] = tmp[sa[i - 1]] + (diff ? 1 : 0);
            }
            Array.Copy(tmp, rank, n);
            if (rank[sa[n - 1]] == n - 1) break;
        }

        return sa;
    }
}
```

*Complexity:*
- **Preprocessing:** $\mathcal{O}(N \log^2 N)$ or $\mathcal{O}(N)$ using SA-IS.
- **Query Time:** $\mathcal{O}(M \log N)$ per pattern; zero heap allocations on query hot paths.
- **Space:** $\mathcal{O}(N)$ auxiliary memory.

---

### Problem 3: Longest Common Substring of Two Strings

#### Problem Statement:
Given two strings $S_1$ and $S_2$, find the length of their longest common substring.

#### Algorithmic Formulation:
1. Concatenate the two strings with an unused unique sentinel character:
   $$T = S_1 + \text{"#"} + S_2$$
2. Construct the Suffix Array and $LCP$ array of $T$ using Kasai's algorithm in $\mathcal{O}(|T|)$ time.
3. In the sorted Suffix Array, the longest common substring between $S_1$ and $S_2$ corresponds to the maximum $LCP[i]$ where suffix $SA[i]$ originates from $S_1$ and suffix $SA[i-1]$ originates from $S_2$ (or vice versa).
4. Suffix $SA[k]$ belongs to $S_1$ if $SA[k] < |S_1|$, and belongs to $S_2$ if $SA[k] > |S_1|$.

#### Production-Level C# Solution:

```csharp
public static class LongestCommonSubstringSolver
{
    public static int FindLongestCommonSubstring(string s1, string s2, out int offsetS1, out int offsetS2)
    {
        offsetS1 = -1;
        offsetS2 = -1;

        if (string.IsNullOrEmpty(s1) || string.IsNullOrEmpty(s2))
        {
            return 0;
        }

        int n1 = s1.Length;
        int n2 = s2.Length;
        string combined = s1 + "#" + s2;
        int totalLen = combined.Length;

        var engine = new SuffixArrayLcpEngine(combined);
        ReadOnlySpan<int> sa = engine.SuffixArray;
        ReadOnlySpan<int> lcp = engine.LcpArray;

        int maxLcs = 0;

        for (int i = 1; i < totalLen; i++)
        {
            int posA = sa[i];
            int posB = sa[i - 1];

            // Verify that one suffix is from s1 and the other is from s2
            bool aInS1 = posA < n1;
            bool bInS1 = posB < n1;
            bool aInS2 = posA > n1;
            bool bInS2 = posB > n1;

            if ((aInS1 && bInS2) || (aInS2 && bInS1))
            {
                int currentLcp = lcp[i];
                if (currentLcp > maxLcs)
                {
                    maxLcs = currentLcp;
                    offsetS1 = aInS1 ? posA : posB;
                    offsetS2 = (aInS2 ? posA : posB) - (n1 + 1);
                }
            }
        }

        return maxLcs;
    }
}
```

*Complexity:*
- **Time Complexity:** Strictly $\mathcal{O}(|S_1| + |S_2|)$ end-to-end.
- **Space Complexity:** $\mathcal{O}(|S_1| + |S_2|)$ contiguous memory.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

```
                                  ENTERPRISE SYSTEMS APPLICATIONS
┌──────────────────────────────┬───────────────────────────────────┬────────────────────────────────────────┐
│ DOMAIN                       │ ENTERPRISE ADOPTION               │ SYSTEM ARCHITECTURE IMPACT             │
├──────────────────────────────┼───────────────────────────────────┼────────────────────────────────────────┤
│ 1. Full-Text Search Engines  │ Lucene / Elasticsearch / Solr     │ Fast prefix and regex range evaluation │
│                              │                                   │ over dictionary term indices.          │
├──────────────────────────────┼───────────────────────────────────┼────────────────────────────────────────┤
│ 2. Genomic Sequence Search   │ BLAST, Bowtie, BWA-MEM            │ Finding Maximal Exact Matches (MEMs)   │
│                              │                                   │ between chromosome reads and reference.│
├──────────────────────────────┼───────────────────────────────────┼────────────────────────────────────────┤
│ 3. Lossless Data Compression │ bzip2, zstd, FM-Index             │ Burrows-Wheeler Transform (BWT)        │
│                              │                                   │ grouping identical characters for MTF. │
├──────────────────────────────┼───────────────────────────────────┼────────────────────────────────────────┤
│ 4. Plagiarism & Clone Engine │ SonarQube, MOSS                   │ Identifying maximal shared token       │
│                              │                                   │ substrings across codebases in O(N).   │
├──────────────────────────────┼───────────────────────────────────┼────────────────────────────────────────┤
│ 5. Network Intrusion (NIDS)  │ Snort, Suricata, Zeek             │ Deep packet multi-pattern payload      │
│                              │                                   │ signature filtering.                   │
└──────────────────────────────┴───────────────────────────────────┴────────────────────────────────────────┘
```

---

### 6.2 The Comprehensive String Indexing Trade-Off Matrix

```
FULL-TEXT INDEXING STRUCTURE COMPARISON
┌──────────────────────┬─────────────────┬──────────────────┬─────────────────┬──────────────────┬──────────────────┐
│ ATTRIBUTE            │ SUFFIX ARRAY    │ SUFFIX AUTOMATON │ SUFFIX TREE     │ AHO-CORASICK     │ FM-INDEX         │
│                      │ + LCP + RMQ     │ (SAM / DAWG)     │ (UKKONEN)       │ AUTOMATON        │ (BWT + WAVELET)  │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ Primary Role         │ Read-heavy,     │ Online dynamic   │ Theoretical     │ Multi-pattern    │ Ultra-compressed │
│                      │ arbitrary LCP   │ substring DFA    │ hierarchical    │ fixed dictionary │ genomic search   │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ Construction Time    │ O(N) SA-IS      │ O(N * |Sigma|)   │ O(N * |Sigma|)  │ O(Sum |P_i|)     │ O(N) via SA      │
│                      │ + O(N) Kasai    │ strictly online  │ offline Ukkonen │ offline BFS      │                  │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ Memory Footprint     │ 8N – 12N bytes  │ 32N – 48N bytes  │ 40N – 80N bytes │ 16N – 32N bytes  │ 0.5N – 1.5N bytes│
│ (Bytes per Char)     │ (Flat arrays)   │ (Graph states)   │ (Edge pointers) │ (Trie nodes)     │ (Compressed BWT) │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ Arbitrary Suffix LCP │ O(1) via RMQ    │ O(N) via LCA     │ O(1) via LCA    │ Not Supported    │ O(k) via LF-map  │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ Distinct Substrings  │ O(1) arithmetic │ O(States) DP     │ O(Nodes)        │ Not Supported    │ O(1) arithmetic  │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ Pattern Search Time  │ O(M log N) or   │ O(M)             │ O(M)            │ O(|Text| + Occ)  │ O(M) backward    │
│                      │ O(M + log N)    │ strictly linear  │ strictly linear │ simultaneous     │ search           │
├──────────────────────┼─────────────────┼──────────────────┼─────────────────┼──────────────────┼──────────────────┤
│ CPU Hardware Sympathy│ Exceptionally   │ Moderate         │ Extremely poor  │ Moderate         │ Excellent        │
│                      │ high (Flat 1D)  │ (Pointer chase)  │ (Pointer chase) │ (Array tables)   │ (Bit vectors)    │
└──────────────────────┴─────────────────┴──────────────────┴─────────────────┴──────────────────┴──────────────────┘
```

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"In full-text indexing, augmenting a Suffix Array with an LCP array enables sub-microsecond substring queries, but naive character comparisons take $\mathcal{O}(N^2)$ time. Kasai's algorithm achieves strictly linear $\mathcal{O}(N)$ construction by traversing the string in natural text order $i = 0 \dots N - 1$ and weaponizing the **Kasai Decrement Inequality**: $\text{LCP}[\text{rank}[i]] \ge \text{LCP}[\text{rank}[i-1]] - 1$.
> 
> Because stripping the leading matching character from two sorted suffixes preserves their relative lexicographical order, the matching prefix for the next suffix can decrease by at most 1. Over $N$ text positions, the comparison counter $h$ decrements at most $N$ times. Since $h$ is bounded by $N$, the total number of character increments is strictly bounded by $2N$, guaranteeing an $\mathcal{O}(N)$ comparison bound.
> 
> By building a flat 1D Sparse Table over the $LCP$ array in $\mathcal{O}(N \log N)$ time and exploiting the idempotence of the minimum operator ($\min(x, x) = x$), we resolve arbitrary suffix LCP queries in strictly $\mathcal{O}(1)$ time with zero heap allocations on high-throughput query hot paths."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: The Kasai Decrement Inequality
- **Question:** State Kasai's Decrement Inequality and explain its geometric meaning.
- **Answer:** $\text{LCP}[\text{rank}[i]] \ge \text{LCP}[\text{rank}[i - 1]] - 1$. When shifting from suffix $S_{i-1}$ to $S_i$, we drop the first character. The remaining $h - 1$ characters still match the shifted predecessor suffix $S_{k+1}$, which appears before $S_i$ in $SA$. The immediate predecessor of $S_i$ in $SA$ must share at least as many characters ($h - 1$).

#### Card 2: Kasai Amortized Complexity Bound
- **Question:** Why is the inner while-loop of Kasai's algorithm bounded by $2N$ increments?
- **Answer:** In each of the $N$ iterations, $h$ decreases by at most $1$ ($\Delta^- h \le N$). Since $h$ is bounded between $0$ and $N$, the total number of increments $\Delta^+ h = h_{\text{final}} - h_{\text{initial}} + \Delta^- h \le N - 0 + N = 2N$.

#### Card 3: Arbitrary Suffix LCP via RMQ
- **Question:** How is the LCP of two arbitrary suffixes $S_{SA[i]}$ and $S_{SA[j]}$ ($i < j$) calculated?
- **Answer:** $\text{lcp}(S_{SA[i]}, S_{SA[j]}) = \min_{k = i + 1}^j LCP[k]$. Proved by prefix monotonicity: any prefix shared by $S_{SA[i]}$ and $S_{SA[j]}$ must be shared by all intermediate lexicographically sandwiched suffixes.

#### Card 4: Idempotence in Sparse Table RMQ
- **Question:** Why can Range Minimum Query (RMQ) be answered in $\mathcal{O}(1)$ using a Sparse Table, while Range Sum Query (RSQ) cannot?
- **Answer:** The minimum operator is **idempotent** ($\min(x, x) = x$), meaning overlapping ranges do not alter the result. Two power-of-two ranges of length $2^k$ can overlap to cover $[L, R]$ completely. Summation is not idempotent and would double-count elements in the overlap.

#### Card 5: Distinct Substring Formula
- **Question:** What is the formula for counting distinct substrings via the LCP array, and why does it work?
- **Answer:** $\text{Distinct}(S) = \frac{N(N + 1)}{2} - \sum_{i=1}^{N-1} LCP[i]$. Each suffix $S_{SA[i]}$ contributes $N - SA[i]$ prefixes. Exactly $LCP[i]$ of these prefixes are duplicates already accounted for by previous suffixes in the sorted Suffix Array.

#### Card 6: Longest Repeated Substring Discovery
- **Question:** How do we extract the longest repeating substring using the LCP array?
- **Answer:** Find $i^* = \arg\max_{1 \le i < N} LCP[i]$. The length is $LCP[i^*]$, and the substring slice is $S[SA[i^*] \dots SA[i^*] + LCP[i^*] - 1]$. It occurs at both $SA[i^* - 1]$ and $SA[i^*]$.

#### Card 7: Flat 1D Array vs Jagged Array for RMQ
- **Question:** Why should a Sparse Table in C# be allocated as a flat 1D array `int[(levels) * N]` instead of a jagged array `int[][]`?
- **Answer:** A jagged array incurs $K$ separate object headers, $K$ pointer references, double indirection cache misses, and heap fragmentation. A flat 1D array has a single 24-byte object header, contiguous memory alignment, and transforms access into a single base-scaled offset instruction.

#### Card 8: Suffix Array + LCP vs Suffix Automaton
- **Question:** When should an architect select Suffix Array + LCP over a Suffix Automaton (SAM)?
- **Answer:** Suffix Array + LCP is preferred for static or read-heavy corpora requiring minimal memory footprint (8–12 bytes/char vs 32–48 bytes/char for SAM), memory-mapped disk persistence, or arbitrary suffix-pair LCP queries. Suffix Automaton is preferred for dynamic online streaming text and strictly linear $\mathcal{O}(M)$ single-pattern queries.

---

### 7.3 Daily Verification Checklist

- [x] **Theoretical Rigor:** Proved Kasai's Decrement Inequality step-by-step and derived the $2N$ comparison bound.
- [x] **Arbitrary LCP Reduction:** Formulated and proved the reduction of arbitrary suffix LCP to RMQ over the $LCP$ array.
- [x] **Production Implementation:** Built `SuffixArrayLcpEngine` with linear SA-IS, Kasai's algorithm, and flat 1D Sparse Table RMQ.
- [x] **Zero Allocation Guarantee:** Ensured query hot paths (`GetLcp`, `FindLongestRepeatedSubstring`, `FindPatternRange`) execute with zero heap allocations using `ReadOnlySpan<char>`.
- [x] **Hardware Mechanical Sympathy:** Verified contiguous 1D cache line packing, branchless RMQ execution via `BitOperations.LeadingZeroCount`, and GC avoidance.
- [x] **Comprehensive Testing:** Validated all edge cases (empty strings, single characters, repetitive homogeneous strings, classic `"banana"` and `"abracadabra"`, randomized stress tests) via self-validating assertions.
- [x] **Practice Problem Set:** Solved LeetCode 1062, CSES Finding Patterns, and Longest Common Substring with full complexity derivations.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 369 (Week 53)` |
| **Title** | Week 53 — Day 369: Kasai's Algorithm, LCP Array & Range Minimum Queries (RMQ) |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 53 Suffix Structures Linear Construction |
| **Direct Prerequisite** | [day-368-suffix-array-linear-construction-sa-is-algorithm](day-368-suffix-array-linear-construction-sa-is-algorithm.md) |
| **Primary Concrete Artifacts** | `SuffixArrayLcpEngine`, `LeetCode1062_LongestRepeatingSubstring`, `CSES_FindingPatterns`, `LongestCommonSubstringSolver` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `SuffixArrayLcpEngine`, `LeetCode1062_LongestRepeatingSubstring`, `CSES_FindingPatterns`, `LongestCommonSubstringSolver`.
- **Prerequisite Math & Syntax Refresher:** Suffix array/LCP Kasai invariant, Suffix Automaton endpos equivalence classes ($\le 2n-1$ states), Sqrt decomposition ($B = \sqrt{N}$), Heavy-Light Decomposition ($\le \log_2 N$ light edges), Max-Flow Min-Cut theorem, and Tarjan SCC/2-SAT implication graphs.
- **In Scope:** Suffix arrays/trees/automata, Aho-Corasick, Eertree/Lyndon, Mo's algorithm, HLD/Centroid/Link-Cut trees, Dinic/MCMF network flows, and SCC/2-SAT/Dominator trees.
- **Out of Scope:** External-memory FM-index bioinformatics pipelines and continuous LP interior-point solvers.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** linear/near-linear string index, path/subtree query engine, or flow network $G = (V, E, c)$; **Interface:** `Build`, `Query`, `AddEdge(u, v, cap, cost)`, `MaxFlow(s, t)`; **Representation:** flat integer transition/LCP arrays, CSR residual graph (`to[]`, `cap[]`, `rev[]`); **Implementation:** Dinic level-graph + current-arc pointer, SA-IS / doubling, Mo's Hilbert ordering.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-negative capacities in max-flow; valid $0 \le u, v < V$; no negative-cost cycles in initial MCMF (or use Bellman-Ford/SPFA potentials). Edge inputs: $s = t$, zero-capacity edges, disconnected $s$-$t$, empty/single-char strings.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost RAM; distinguish general Dinic $O(V^2 E)$ from unit-capacity $O(E \min(V^{2/3}, E^{1/2}))$ and bipartite $O(E \sqrt{V})$, and offline $O((N+Q)\sqrt{N})$ Mo's algorithm.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small 6-node flow network (showing residual reverse edges) or 7-char string `"banana$"` (showing suffix array + LCP / SAM states). | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Zero flow ($s$ disconnected from $t$), parallel/antiparallel edges in flow network, single-character string, and palindrome of length 1. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Ford-Fulkerson with large capacities ($10^9$) alternating across a unit middle edge ($2 \times 10^9$ augmentations vs 2 in Dinic/Edmonds-Karp) and naive Mo's block ordering without zig-zag/Hilbert parity. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Flow conservation & skew-symmetry invariant ($\sum f(u,v) = 0$ for $u \notin \{s,t\}$, $0 \le f \le c$), Dinic shortest-augmenting-path length strictly increasing per phase, and SAM `endpos` suffix-link containment.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** No Suffix Automaton, HLD, or Max-Flow library exists in .NET BCL; compare with flat `int[]`/`long[]` struct-of-arrays designs and academic/production libraries (e.g., Google OR-Tools `MaxFlow`/`SimpleMinCostFlow`).
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/MemoryExtensions.cs` (baseline string operations)
  - `src/libraries/System.Collections/src/System/Collections/Generic/Queue.cs` (Dinic BFS level-graph queue)
- **Runtime Guarantees, Optimizations & Limitations:** Pointer-heavy graph/automaton nodes (`Dictionary<char, Node>` per state) cause severe GC pressure; production C# implementations pack transitions/edges into contiguous `int[]` / `struct Edge[]` arrays.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Bipartite/layered flow networks, random/periodic/Fibonacci strings, and random tree topologies (balanced, caterpillar, star). |
| **Scaling Sizes (`n`)** | $N \in \{10^4, 10^5, 5 \times 10^5\}$ (strings/trees) and $|V| \in \{500, 5000\}$ (flows). |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `SuffixArrayLcpEngine`, `LeetCode1062_LongestRepeatingSubstring`, `CSES_FindingPatterns`, `LongestCommonSubstringSolver` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
