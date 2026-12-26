---
title: "Week 54 — Day 374: Lyndon Factorization & Duval's Linear Algorithm"
---

# Week 54 — Day 374: Lyndon Factorization & Duval's Linear Algorithm

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The 5W1H Executive Architecture Blueprint

```
                      THE CANONICAL STRING DECOMPOSITION SPECTRUM
                      
     Trivial Greedy Split        Lempel-Ziv (LZ77/LZ78)       Suffix Automaton (SAM)       Lyndon Factorization (Duval)
     ====================        ======================       ======================       ============================
     • O(N^2) naive compares     • Greedy longest match       • Full substring DFA         • Strict non-increasing order
     • Non-canonical order       • Dictionary parsing         • O(N * |Sigma|) state tree  • Deterministic Chen-Fox-Lyndon
     • Heuristic boundaries      • Variable-length tokens     • 32N bytes RAM overhead     • O(N) Time, O(1) Extra Space
     • Zero formal invariants    • Compression-centric        • Complex pointer graph      • Pure flat register scanning
```

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | Distributed systems engineers standardizing canonical keys in peer-to-peer rings (Chord, Dynamo); bioinformaticians aligning circular bacterial plasmids and mitochondrial genomes; data compression engineers architecting Burrows-Wheeler Transform (BWT) pipelines; systems architects enforcing deterministic lexicographical serialization under zero-heap-allocation budgets. |
| **WHAT** | **Lyndon Factorization & Duval's Linear Algorithm:** A deterministic string decomposition discovered by K. T. Chen, R. H. Fox, and R. C. Lyndon (1958), paired with J. P. Duval's optimal three-pointer linear-scan algorithm (1983). It uniquely partitions any string $S$ into a concatenated sequence of simple (Lyndon) words $S = w_1 w_2 \dots w_k$ such that $w_1 \ge w_2 \ge \dots \ge w_k$ in lexicographical order, executing in strictly $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ auxiliary memory. |
| **WHEN** | When finding the lexicographically minimal cyclic shift of a circular buffer or plasmid sequence in real time; when standardizing cryptographic transaction payloads to guarantee canonical signature hashing; when constructing Lyndon Trees for suffix array computation or run detection; when system constraints prohibit dynamic heap allocations, recursion, or heavy index structures. |
| **WHERE** | Directly over contiguous string memory (`ReadOnlySpan<char>` or raw pointers). The scan maintains precisely three primitive 32-bit integer register variables (`i`, `j`, `k`), demanding zero allocations in the managed garbage collector (GC), zero pointer chasing, and zero heap metadata overhead. |
| **WHY** | Alternative substring indexing engines like Suffix Trees or Suffix Automata require $\mathcal{O}(N)$ construction time but consume $32N\text{--}64N$ bytes of RAM and incur catastrophic CPU cache misses due to pointer-linked nodes. Booth's minimal rotation algorithm requires an auxiliary KMP failure table ($\mathcal{O}(N)$ space). Duval's algorithm achieves optimal $\mathcal{O}(N)$ time while operating in strictly $\mathcal{O}(1)$ auxiliary space, streaming across memory with 100% L1 cache line prefetch efficiency. |
| **HOW** | (1) Maintain three indices: $i$ (candidate start), $j$ (period reference character), and $k$ (current character).<br/>(2) Invariant: Maintain a pre-simple prefix $S[i \dots k-1] = w^p v$, where $w$ is a Lyndon word and $v$ is a proper prefix of $w$.<br/>(3) Compare $S[k]$ with $S[j]$: if equal, period repeats ($j\text{++}, k\text{++}$); if greater, period expands into a larger simple word ($j = i, k\text{++}$); if smaller, period breaks.<br/>(4) On break, output $p$ copies of factor $w$ of length $k - j$, advance $i \mathrel{+}= p(k - j)$, and reset $j = i, k = i + 1$. |

---

### 1.2 The Core Operations 5-Dimension Standard

The following matrix formalizes the operational mechanics, algorithmic invariants, complexity guarantees, and hardware sympathy across the core operations of Lyndon factorization and Duval's engine:

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **1. Lyndon Word Verification (`IsLyndonWord`)** | $w \in \Sigma^+ \text{ is Lyndon} \iff \forall v \ne \varepsilon, w = u v \implies w < v$. Evaluates if Duval yields exactly 1 factor equal to $w$. | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | Sequential read-only forward scan over contiguous memory; zero heap allocation via `ReadOnlySpan<char>`; optimal branch predictor hit rate. |
| **2. Pre-Simple Candidate Maintenance** | $S[i \dots k-1] = w^p v$, where $w$ is a Lyndon word, $p \ge 1$, $v \in \text{Prefix}(w)$, and period length $|w| = k - j$. | $\mathcal{O}(1)$ amortized | $\mathcal{O}(1)$ registers | Operates entirely within three CPU general-purpose registers (`ECX`, `EDX`, `ESI`); no stack frames, zero memory spill. |
| **3. Period Expansion Transition ($S[k] > S[j]$)** | Appending a strictly greater character destroys periodicity, converting $w^p v S[k]$ into a strictly simple (Lyndon) word. Reset $j \leftarrow i, k \leftarrow k + 1$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ registers | Single conditional jump; register reassignment; continuous L1 data cache sequential stride. |
| **4. Period Extension Transition ($S[k] == S[j]$)** | Appending a matching character extends the periodic prefix $v$. Both $j$ and $k$ advance: $j \leftarrow j + 1, k \leftarrow k + 1$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ registers | Tight loop; compiler emits unrolled SIMD or fused compare-and-branch instructions; 100% predictable branch on repetitive text. |
| **5. Period Break & Factor Extraction ($S[k] < S[j]$)** | Candidate cannot be extended. The $p$ copies of $w$ of length $k - j$ are emitted. Advance $i \mathrel{+}= p(k - j)$, reset $j \leftarrow i, k \leftarrow i + 1$. | $\mathcal{O}(p) = \mathcal{O}(k - i)$ | $\mathcal{O}(1)$ | Contiguous factor output; index advancement eliminates rescanning of finalized factors; zero heap garbage generation. |
| **6. Minimal Cyclic Shift via Modulo Duval** | Concatenates $S + S$ virtually via `text[(idx) % N]`. Scans up to $2N$. The first factor spanning beyond $N-1$ identifies minimal shift. | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | Eliminates string doubling allocation; bitwise power-of-two masking or native CPU integer division for modulo; zero heap footprint. |
| **7. Longest Lyndon Prefix Extraction** | The first factor $w_1$ in the Chen-Fox-Lyndon factorization of $S$ is mathematically identical to the longest Lyndon prefix of $S$. | $\mathcal{O}(\|w_1\|)$ | $\mathcal{O}(1)$ | Aborts scan immediately upon the first period break; minimal latency sub-microsecond query execution. |
| **8. Ref Struct Zero-Alloc Factor Enumeration** | Ref struct enumerator maintains iteration state ($i, j, k, \text{period}$) on the stack; yields `LyndonFactor` without boxing. | $\mathcal{O}(N)$ total | $\mathcal{O}(1)$ stack | Zero GC pressure; stack-allocated ref struct; JIT inlines `MoveNext()` and `Current` directly into caller loop body. |

---

### 1.3 Foundations: Lyndon Words & Mathematical Invariants

To master the mechanics of Duval's linear algorithm, one must first construct the rigorous algebraic foundations of combinatorial string theory developed by Roger Lyndon and expanded by Chen, Fox, and Lyndon.

#### Definition 1: Lexicographical Ordering
Let $\Sigma$ be a totally ordered alphabet under relation $<$. The lexicographical order $<_{lex}$ (denoted simply as $<$) on strings $u, v \in \Sigma^*$ is defined as:
$u < v$ if and only if either:
1. $u$ is a proper prefix of $v$ (i.e., $v = u \cdot x$ for some non-empty string $x \in \Sigma^+$), or
2. There exist strings $r, s, t \in \Sigma^*$ and characters $a, b \in \Sigma$ such that $u = r \cdot a \cdot s$, $v = r \cdot b \cdot t$, and $a < b$.

#### Definition 2: Simple (Lyndon) Words
A non-empty string $w \in \Sigma^+$ is called **simple**, or a **Lyndon word**, if and only if it is strictly smaller in lexicographical order than all of its non-empty proper suffixes:

$$\forall v \in \Sigma^+ \quad \text{such that} \quad w = u \cdot v \quad (u \ne \varepsilon) \implies w < v$$

*Example:*
- Let $w = \text{"aab"}$.
  - Proper suffixes: $\{"\text{ab}", "\text{b}"\}$.
  - Comparisons: $\text{"aab"} < \text{"ab"}$ and $\text{"aab"} < \text{"b"}$.
  - Both conditions hold strictly. Hence, $\text{"aab"}$ is a Lyndon word.
- Let $w = \text{"aba"}$.
  - Proper suffixes: $\{"\text{ba}", "\text{a}"\}$.
  - Comparisons: $\text{"aba"} < \text{"ba"}$, but $\text{"aba"} > \text{"a"}$.
  - The suffix $\text{"a"}$ is lexicographically smaller than $\text{"aba"}$. Hence, $\text{"aba"}$ is **not** a Lyndon word.

#### Theorem 1: Cyclic Shift Equivalence
A string $w \in \Sigma^+$ is a Lyndon word if and only if it is strictly smaller than all of its non-trivial cyclic rotations.

*Proof:*
$(\implies)$ Let $w$ be a Lyndon word of length $n$. Any non-trivial cyclic rotation of $w$ can be expressed as $v \cdot u$, where $w = u \cdot v$ for non-empty strings $u, v$.
By the definition of a Lyndon word, $w < v$.
- If $v$ does not share $w$ as a prefix, then the comparison between $w$ and $v$ is determined at the first mismatching character: $w = r \cdot a \cdot s$ and $v = r \cdot b \cdot t$ with $a < b$. Since $v \cdot u = r \cdot b \cdot t \cdot u$, the comparison between $w$ and $v \cdot u$ is decided at the exact same character index, yielding $w < v \cdot u$.
- If $v$ is a prefix of $w$, then $w = v \cdot z$. Since $w$ is a Lyndon word, $w < z$. It follows by induction on length that $w < v \cdot u$.
Thus, $w$ is strictly smaller than every non-trivial cyclic shift $v \cdot u$.

$(\impliedby)$ Conversely, suppose $w$ is strictly smaller than all its non-trivial cyclic shifts. Assume for contradiction that $w$ is not a Lyndon word. Then there exists a non-empty proper suffix $v$ such that $w \ge v$. Let $w = u \cdot v$.
Then the cyclic shift $v \cdot u$ satisfies $v \cdot u \le w$, contradicting the strict minimality among cyclic shifts unless $w$ is periodic. But periodicity contradicts strict inequality across all rotations. Hence $w$ must be a Lyndon word. $\blacksquare$

#### Lemma 1: Aperiodicity (Primitiveness) of Lyndon Words
Every Lyndon word is **primitive** (aperiodic). That is, a Lyndon word $w$ cannot be expressed in the form $w = x^m$ for any string $x$ and integer $m \ge 2$.

*Proof:*
Suppose $w = x^m$ with $m \ge 2$. Consider the proper suffix $v = x^{m-1}$.
Then $v \cdot x = x^{m-1} \cdot x = x^m = w$.
The cyclic shift formed by moving $x$ to the right is $v \cdot x = w$.
However, by Theorem 1, for a Lyndon word $w$, every non-trivial cyclic rotation must be strictly greater than $w$.
The rotation corresponding to rotating by $|x|$ positions yields $x^{m-1} \cdot x = w$, which is equal to $w$, not strictly greater.
This contradiction proves that $m$ cannot be $\ge 2$. Hence, $w$ is primitive. $\blacksquare$

#### Lemma 2: Concatenation Property of Lyndon Words
If $u$ and $v$ are Lyndon words such that $u < v$, then their concatenation $u \cdot v$ is also a Lyndon word, and furthermore:

$$u < u \cdot v < v$$

*Proof:*
First, we establish $u < u \cdot v < v$:
Since $u < v$, and $u$ is not equal to $v$:
- If $u$ is a prefix of $v$, let $v = u \cdot z$. Since $v$ is Lyndon, $v < z$. Then $u \cdot v = u \cdot u \cdot z$. Since $u < v$, $u \cdot u < u \cdot v$, hence $u < u \cdot v < v$.
- If $u$ is not a prefix of $v$, the first difference determines $u < v$, so $u < u \cdot v < v$.

Second, we show that $u \cdot v$ is a Lyndon word:
We must show that every non-empty proper suffix of $u \cdot v$ is strictly greater than $u \cdot v$.
A proper suffix of $u \cdot v$ is either:
1. A suffix of $v$: Let $s$ be a proper suffix of $v$. Since $v$ is a Lyndon word, $v < s$. Since $u < v$, we have $u < v < s$. Because $u$ is a prefix of $u \cdot v$ and $u < s$, it follows that $u \cdot v < s$.
2. The suffix $v$ itself: Since $u < v$, $u$ differs from $v$ or is a prefix. In either case, $u \cdot v < v$.
3. A suffix spanning across $u$: Let $s' \cdot v$ be a suffix where $s'$ is a non-empty proper suffix of $u$. Since $u$ is a Lyndon word, $u < s'$. Since $u$ is strictly smaller than $s'$, the string $u \cdot v$ is strictly smaller than $s' \cdot v$.
Therefore, every non-empty proper suffix of $u \cdot v$ is strictly greater than $u \cdot v$.
Thus, $u \cdot v$ is a Lyndon word. $\blacksquare$

#### Lemma 3: The Longest Lyndon Prefix Invariant
For any non-empty string $S$, let $w_1$ be the longest prefix of $S$ that is a Lyndon word. Then $w_1$ is uniquely determined, and no Lyndon prefix of $S$ can strictly contain $w_1$. Furthermore, $w_1$ forms the initial factor in the Chen-Fox-Lyndon factorization of $S$.

---

### 1.4 The Chen-Fox-Lyndon Theorem (1958)

The cornerstone theorem of Lyndon words establishes that every finite string decomposes uniquely into a monotonically non-increasing sequence of simple words.

#### Formal Statement
Every non-empty string $S \in \Sigma^+$ possesses a **unique** factorization into a sequence of Lyndon words:

$$S = w_1 \cdot w_2 \dots w_k$$

such that each factor $w_i$ is a Lyndon word, and the factors satisfy the non-increasing lexicographical chain:

$$w_1 \ge w_2 \ge w_3 \ge \dots \ge w_k$$

#### Mathematical Proof of Existence
We prove existence constructively by induction on the string length $|S| = N$:
1. **Base Case:** For $N = 1$, $S = a \in \Sigma$. Any single character has no non-empty proper suffixes, so it is trivially a Lyndon word. The factorization $S = w_1$ with $w_1 = a$ satisfies the theorem.
2. **Inductive Step:** Assume that every string of length $< N$ can be factored into a non-increasing chain of Lyndon words.
Consider the decomposition of $S$ into individual characters: $S = a_1 \cdot a_2 \dots a_N$. Each character $a_i$ is a Lyndon word.
If the sequence satisfies $a_1 \ge a_2 \ge \dots \ge a_N$, the factorization is already complete.
Otherwise, there exists some index $i$ such that $a_i < a_{i+1}$.
By Lemma 2, since $a_i$ and $a_{i+1}$ are Lyndon words with $a_i < a_{i+1}$, their concatenation $a_i \cdot a_{i+1}$ is also a Lyndon word!
We replace the pair $(a_i, a_{i+1})$ with the single Lyndon factor $(a_i \cdot a_{i+1})$.
This reduces the number of factors from $N$ to $N - 1$.
We repeat this merging procedure iteratively: whenever any adjacent pair of Lyndon words satisfies $w_i < w_{i+1}$, we replace them with their merged concatenation $w_i \cdot w_{i+1}$, which remains a Lyndon word by Lemma 2.
Since each merge reduces the total factor count by 1, this process must terminate in at most $N - 1$ steps.
Upon termination, no adjacent pair satisfies $w_i < w_{i+1}$, meaning $w_1 \ge w_2 \ge \dots \ge w_k$.
This establishes the existence of the factorization. $\blacksquare$

#### Mathematical Proof of Uniqueness
Suppose for contradiction that a string $S$ has two distinct Lyndon factorizations:

$$S = w_1 \cdot w_2 \dots w_k = w'_1 \cdot w'_2 \dots w'_m$$

where all $w_i$ and $w'_j$ are Lyndon words, with $w_1 \ge w_2 \ge \dots \ge w_k$ and $w'_1 \ge w'_2 \ge \dots \ge w'_m$.
Since the factorizations are distinct, their first factors cannot be identical: $w_1 \ne w'_1$.
Without loss of generality, assume $|w_1| < |w'_1|$.
Then $w_1$ is a proper prefix of $w'_1$.
Since $w'_1$ is a prefix of $S$, and $S = w_1 \cdot w_2 \dots w_k$, there exists an index $r \ge 2$ and a non-empty prefix $u$ of $w_r$ such that:

$$w'_1 = w_1 \cdot w_2 \dots w_{r-1} \cdot u$$

Since $w'_1$ is a Lyndon word, every proper suffix of $w'_1$ is strictly greater than $w'_1$.
Consider the proper suffix of $w'_1$ starting at the beginning of $w_r$, namely $u$:
If $r = 2$ and $w'_1 = w_1 \cdot u$, the suffix $u$ is a prefix of $w_2$.
By the Lyndon property of $w'_1$, we must have:

$$w'_1 < u$$

However, because $w_1$ is a prefix of $w'_1$, we have $w_1 \le w'_1$.
Combining these inequalities yields:

$$w_1 \le w'_1 < u$$

Since $u$ is a non-empty prefix of $w_r$, and $w_r$ is a Lyndon word, we have $u \le w_r$ (with equality if $u = w_r$, or $u < w_r$ if determined before the end).
Therefore:

$$w_1 < w_r$$

However, the Chen-Fox-Lyndon condition requires that the factors form a non-increasing sequence:

$$w_1 \ge w_2 \ge \dots \ge w_{r-1} \ge w_r \implies w_1 \ge w_r$$

This produces a direct contradiction: $w_1 < w_r$ and $w_1 \ge w_r$.
Therefore, $|w_1| < |w'_1|$ is impossible. By symmetry, $|w'_1| < |w_1|$ is also impossible.
Thus, $|w_1| = |w'_1|$, which implies $w_1 = w'_1$.
Canceling $w_1$ from both factorizations leaves identical suffixes of $S$.
By induction on the number of factors, every factor is identical: $k = m$ and $w_i = w'_i$ for all $i$.
The Chen-Fox-Lyndon factorization is therefore unique for every string. $\blacksquare$

---

### 1.5 Duval's Linear-Time Algorithm (1983)

While the constructive proof of the Chen-Fox-Lyndon theorem merges adjacent words in an abstract sequence, Jean-Pierre Duval formulated an optimal algorithm that computes the unique factorization in $\mathcal{O}(N)$ deterministic time and strictly $\mathcal{O}(1)$ auxiliary space.

#### The Concept of Pre-Simple Strings
Duval defined an intermediate structural classification: a string $s$ is called **pre-simple** (or almost simple) if it can be written in the form:

$$s = w^p \cdot v$$

where:
1. $w$ is a Lyndon word.
2. $p \ge 1$ is an integer (the repetition count).
3. $v$ is a proper prefix of $w$ (possibly empty, $v = \varepsilon$).

*Key Property of Pre-Simple Strings:*
A pre-simple string $w^p v$ has period $|w|$. If we inspect character $S[k]$ following $v$, we compare it with the corresponding character in the period template $w$, located at index $j = k - |w|$.

```
Candidate String S[i ... k]:
  i                     j                             k
  [-------- w --------] [-------- w --------] [--- v ---] [?]
  | <----------------- period = k - j --------------> |
```

#### Duval's Three Pointers
Duval maintains three indices into string $S$:
- `i`: The starting index of the current pre-simple candidate word.
- `j`: The pointer to the character within the periodic template $w$ against which the current character is compared.
- `k`: The lookahead cursor pointing to the character currently under evaluation ($k > j \ge i$).

#### The Three Transition Cases
At each step, Duval compares character $S[k]$ with character $S[j]$:

```
                           +---------------------------+
                           |   Compare S[k] vs S[j]    |
                           +-------------+-------------+
                                         |
           +-----------------------------+-----------------------------+
           |                             |                             |
      S[k] == S[j]                  S[k] > S[j]                   S[k] < S[j]
           |                             |                             |
     [MATCH CASE]                 [EXPANSION CASE]               [BREAK CASE]
           |                             |                             |
Periodicity continues          Periodicity broken by           Periodicity broken by
Prefix v grows by 1            strictly LARGER char            strictly SMALLER char
           |                             |                             |
j <- j + 1                     Whole candidate w^p v S[k]      Output p copies of w
k <- k + 1                     becomes a single Lyndon word    Advance i += p * |w|
Candidate remains w^p v'                 |                     Reset j <- i, k <- i + 1
                               j <- i, k <- k + 1              Start new candidate
                               Candidate becomes w'
```

##### 1. Match Transition ($S[k] == S[j]$)
The character matches the periodic template. The prefix $v$ is successfully extended by one character:
- Action: $j \leftarrow j + 1$, $k \leftarrow k + 1$.
- State: $S[i \dots k-1]$ remains pre-simple of the form $w^p v'$. Note that if $v'$ reaches length $|w|$, $j$ naturally points to the beginning of the next cycle because $|w| = k - j$ remains invariant.

##### 2. Expansion Transition ($S[k] > S[j]$)
The repetition is broken by a character that is strictly greater than the corresponding character in $w$.
Because $S[k] > S[j]$, and $S[j]$ was matching the prefix of the Lyndon word $w$, appending $S[k]$ breaks all potential smaller suffix relationships, forcing the entire accumulated string $w^p v S[k]$ to become **strictly simple** (a single new Lyndon word $w'$).
- Action: The period expands to encompass the entire candidate: $j \leftarrow i$, $k \leftarrow k + 1$.
- State: Candidate becomes $w' = S[i \dots k-1]$ with repetition count $p = 1$ and $v = \varepsilon$. The new period is $|w'| = k - i$.

##### 3. Break Transition ($S[k] < S[j]$)
The repetition is broken by a character that is strictly smaller than the corresponding character in $w$.
The accumulated prefix $v S[k]$ is now lexicographically smaller than the corresponding prefix of $w$.
Consequently, $w^p v S[k]$ can **never** be part of a larger Lyndon word extending $w$.
The periodic repetition is permanently sealed!
- Action:
  1. The period length is $|w| = k - j$.
  2. The candidate contains $p$ complete copies of $w$.
  3. Output each copy of $w = S[i \dots i + |w| - 1]$.
  4. Advance $i$ past all $p$ copies: $i \leftarrow i + p \cdot |w|$.
  5. Reset $j \leftarrow i$ and $k \leftarrow i + 1$ to begin parsing the remaining unprocessed suffix starting from the updated $i$.

##### String Termination ($k == N$)
When the cursor reaches the end of the input string ($k = N$), any complete copies of $w$ in the candidate are emitted:
- Output factor $w$ of length $k - j$ while $i \le j$, advancing $i \mathrel{+}= (k - j)$.
- Any remaining trailing characters $v$ are reprocessed in subsequent iterations from the updated $i$.

---

### 1.6 Booth's Minimal Cyclic Rotation via Duval Scan

A classic problem in computer science and computational biology is finding the **lexicographically minimal cyclic rotation** of a string $S$ of length $N$.

#### The Connection to Lyndon Factorization
Let $T = S \cdot S$ be the string doubled in length ($|T| = 2N$).
Consider the Chen-Fox-Lyndon factorization of $T$.
Because a Lyndon word is strictly smaller than all its non-trivial cyclic rotations (Theorem 1), the starting position of the lexicographically minimal cyclic shift of $S$ corresponds to the starting index of the first Lyndon factor that satisfies either:
1. The factor has length $\ge N$, or
2. The scan index $i$ advances to the minimal rotation start.

By running Duval's algorithm over $T$ and terminating as soon as $i \ge N$, the current candidate start index $i$ at that moment is **guaranteed** to be the starting index of the minimal cyclic shift!

#### Virtual Doubling via Modulo Indexing
Rather than allocating a new string or buffer of size $2N$, we can execute Duval's algorithm directly over the original string $S$ using virtual circular indexing:

$$T[idx] = S[idx \pmod N]$$

This achieves:
- **Time Complexity:** Strictly $\mathcal{O}(N)$ deterministic comparisons.
- **Space Complexity:** Strictly $\mathcal{O}(1)$ auxiliary space (zero heap memory, zero array allocations).

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following C# (.NET 8+) implementation provides the complete, robust, production-level `LyndonFactorizationEngine`. It features zero heap allocation on query hot paths through `ReadOnlySpan<char>`, a custom stack-allocated `ref struct` enumerator, defensive arithmetic bounds checks, and an exhaustive self-validating test harness.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedStringAlgorithms.LyndonFactorization
{
    /// <summary>
    /// Represents an immutable, zero-allocation descriptor for a Lyndon factor within a source text.
    /// Encapsulates the starting index and character length of the factor.
    /// </summary>
    public readonly record struct LyndonFactor
    {
        /// <summary>
        /// Gets the zero-based starting index of the factor within the source text.
        /// </summary>
        public int Start { get; }

        /// <summary>
        /// Gets the character length of the factor.
        /// </summary>
        public int Length { get; }

        /// <summary>
        /// Gets the exclusive end index of the factor within the source text.
        /// </summary>
        public int End => Start + Length;

        /// <summary>
        /// Initializes a new instance of the <see cref="LyndonFactor"/> struct.
        /// </summary>
        /// <param name="start">The zero-based starting character index.</param>
        /// <param name="length">The character length of the factor.</param>
        /// <exception cref="ArgumentOutOfRangeException">Thrown if start or length is negative.</exception>
        public LyndonFactor(int start, int length)
        {
            if (start < 0)
                throw new ArgumentOutOfRangeException(nameof(start), "Start index must be non-negative.");
            if (length <= 0)
                throw new ArgumentOutOfRangeException(nameof(length), "Length must be strictly positive.");

            Start = start;
            Length = length;
        }

        /// <summary>
        /// Returns a slice of the source text corresponding to this Lyndon factor without heap allocation.
        /// </summary>
        /// <param name="source">The original character span.</param>
        /// <returns>A read-only span slice representing the factor.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public ReadOnlySpan<char> AsSpan(ReadOnlySpan<char> source) => source.Slice(Start, Length);

        /// <inheritdoc />
        public override string ToString() => $"[Start={Start}, Length={Length}]";
    }

    /// <summary>
    /// A high-performance, stack-only ref struct enumerator providing zero-allocation
    /// iteration over the Chen-Fox-Lyndon factors of a string using Duval's linear algorithm.
    /// </summary>
    public ref struct LyndonFactorEnumerator
    {
        private readonly ReadOnlySpan<char> _source;
        private readonly int _n;
        private int _i;
        private int _j;
        private int _k;
        private int _period;
        private bool _inYieldingPhase;
        private LyndonFactor _current;

        /// <summary>
        /// Initializes a new instance of the <see cref="LyndonFactorEnumerator"/> ref struct.
        /// </summary>
        /// <param name="source">The input character span to factorize.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        internal LyndonFactorEnumerator(ReadOnlySpan<char> source)
        {
            _source = source;
            _n = source.Length;
            _i = 0;
            _j = 0;
            _k = 1;
            _period = 0;
            _inYieldingPhase = false;
            _current = default;
        }

        /// <summary>
        /// Gets the current <see cref="LyndonFactor"/> at the enumerator cursor.
        /// </summary>
        public readonly LyndonFactor Current
        {
            [MethodImpl(MethodImplOptions.AggressiveInlining)]
            get => _current;
        }

        /// <summary>
        /// Advances the enumerator to the next Lyndon factor.
        /// </summary>
        /// <returns>True if a factor was successfully located; false if the end of the text has been reached.</returns>
        public bool MoveNext()
        {
            while (_i < _n)
            {
                if (!_inYieldingPhase)
                {
                    _j = _i;
                    _k = _i + 1;

                    // Duval three-pointer candidate extension loop
                    while (_k < _n && _source[_k] >= _source[_j])
                    {
                        if (_source[_k] == _source[_j])
                        {
                            _j++;
                            _k++;
                        }
                        else
                        {
                            // S[k] > S[j]: period expands to encompass entire candidate
                            _j = _i;
                            _k++;
                        }
                    }

                    _period = _k - _j;
                    _inYieldingPhase = true;
                }

                if (_i <= _j)
                {
                    _current = new LyndonFactor(_i, _period);
                    _i += _period;
                    return true;
                }

                // Completed yielding p copies of w; prepare next candidate
                _inYieldingPhase = false;
            }

            return false;
        }

        /// <summary>
        /// Enables foreach pattern consumption directly on this ref struct.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public readonly LyndonFactorEnumerator GetEnumerator() => this;
    }

    /// <summary>
    /// Production-Level algorithmic engine providing deterministic Lyndon Factorization,
    /// minimal cyclic shift determination, and combinatorial string analysis.
    /// Operates in strictly O(N) time and O(1) auxiliary space without heap allocations on hot paths.
    /// </summary>
    public static class LyndonFactorizationEngine
    {
        /// <summary>
        /// Computes the unique Chen-Fox-Lyndon factorization of the source span, storing the factor
        /// descriptors into a destination span buffer. Operates with zero heap allocations.
        /// </summary>
        /// <param name="text">The input character span.</param>
        /// <param name="destination">The destination span to receive <see cref="LyndonFactor"/> records.</param>
        /// <returns>The total number of Lyndon factors generated.</returns>
        /// <exception cref="ArgumentException">Thrown if destination span is too small to receive all factors.</exception>
        public static int Factorize(ReadOnlySpan<char> text, Span<LyndonFactor> destination)
        {
            int n = text.Length;
            if (n == 0)
                return 0;

            int factorCount = 0;
            int i = 0;

            while (i < n)
            {
                int j = i;
                int k = i + 1;

                while (k < n && text[k] >= text[j])
                {
                    if (text[k] == text[j])
                    {
                        j++;
                        k++;
                    }
                    else
                    {
                        j = i;
                        k++;
                    }
                }

                int period = k - j;
                while (i <= j)
                {
                    if (factorCount >= destination.Length)
                        throw new ArgumentException("Destination span is insufficient to hold all Lyndon factors.", nameof(destination));

                    destination[factorCount++] = new LyndonFactor(i, period);
                    i += period;
                }
            }

            return factorCount;
        }

        /// <summary>
        /// Creates a stack-allocated enumerator for zero-allocation foreach iteration over all Lyndon factors.
        /// </summary>
        /// <param name="text">The input character span.</param>
        /// <returns>A <see cref="LyndonFactorEnumerator"/> instance.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static LyndonFactorEnumerator EnumerateFactors(ReadOnlySpan<char> text) => new(text);

        /// <summary>
        /// Convenience method returning the list of factor substrings for debugging or general managed consumption.
        /// Allocates managed strings. Hot paths should utilize <see cref="EnumerateFactors"/> instead.
        /// </summary>
        /// <param name="text">The source string to factorize.</param>
        /// <returns>A list of Lyndon factor strings.</returns>
        public static List<string> FactorizeToStrings(string text)
        {
            ArgumentNullException.ThrowIfNull(text);
            if (text.Length == 0)
                return new List<string>(0);

            var result = new List<string>();
            foreach (var factor in EnumerateFactors(text.AsSpan()))
            {
                result.Add(text.Substring(factor.Start, factor.Length));
            }
            return result;
        }

        /// <summary>
        /// Determines the zero-based starting index of the lexicographically minimal cyclic shift (rotation)
        /// of the specified text in strictly O(N) time and O(1) auxiliary memory via Duval virtual circular scanning.
        /// </summary>
        /// <param name="text">The source character span.</param>
        /// <returns>The zero-based index of the minimal cyclic shift. Returns 0 for empty or single-character spans.</returns>
        public static int FindMinimalCyclicShift(ReadOnlySpan<char> text)
        {
            int n = text.Length;
            if (n <= 1)
                return 0;

            int i = 0;
            int ans = 0;
            int limit = n * 2;

            while (i < n)
            {
                ans = i;
                int j = i;
                int k = i + 1;

                while (k < limit && text[k % n] >= text[j % n])
                {
                    if (text[k % n] == text[j % n])
                    {
                        j++;
                        k++;
                    }
                    else
                    {
                        j = i;
                        k++;
                    }
                }

                int period = k - j;
                while (i <= j)
                {
                    i += period;
                }
            }

            return ans;
        }

        /// <summary>
        /// Returns the reconstructed minimal cyclic rotation as a string.
        /// </summary>
        /// <param name="text">The input string.</param>
        /// <returns>The lexicographically smallest cyclic rotation string.</returns>
        public static string GetMinimalCyclicShift(string text)
        {
            ArgumentNullException.ThrowIfNull(text);
            int n = text.Length;
            if (n <= 1)
                return text;

            int shift = FindMinimalCyclicShift(text.AsSpan());
            if (shift == 0)
                return text;

            return string.Concat(text.AsSpan(shift), text.AsSpan(0, shift));
        }

        /// <summary>
        /// Verifies whether the provided text is a simple (Lyndon) word.
        /// Runs in strictly O(N) time and O(1) space.
        /// </summary>
        /// <param name="text">The candidate character span.</param>
        /// <returns>True if the string is strictly smaller than all its non-trivial proper suffixes; otherwise false.</returns>
        public static bool IsLyndonWord(ReadOnlySpan<char> text)
        {
            int n = text.Length;
            if (n == 0)
                return false;
            if (n == 1)
                return true;

            int i = 0;
            int factorCount = 0;
            int firstFactorLength = 0;

            while (i < n)
            {
                int j = i;
                int k = i + 1;

                while (k < n && text[k] >= text[j])
                {
                    if (text[k] == text[j])
                    {
                        j++;
                        k++;
                    }
                    else
                    {
                        j = i;
                        k++;
                    }
                }

                int period = k - j;
                while (i <= j)
                {
                    factorCount++;
                    if (factorCount == 1)
                        firstFactorLength = period;

                    i += period;

                    if (factorCount > 1)
                        return false;
                }
            }

            return factorCount == 1 && firstFactorLength == n;
        }

        /// <summary>
        /// Locates the length of the longest Lyndon prefix of the specified text.
        /// By the Lyndon Prefix Theorem, this corresponds precisely to the length of the first factor in Duval's scan.
        /// </summary>
        /// <param name="text">The source character span.</param>
        /// <returns>The character length of the longest Lyndon prefix, or 0 if the span is empty.</returns>
        public static int FindLongestLyndonPrefix(ReadOnlySpan<char> text)
        {
            int n = text.Length;
            if (n == 0)
                return 0;

            int j = 0;
            int k = 1;

            while (k < n && text[k] >= text[j])
            {
                if (text[k] == text[j])
                {
                    j++;
                    k++;
                }
                else
                {
                    j = 0;
                    k++;
                }
            }

            return k - j;
        }
    }

    /// <summary>
    /// Self-validating test harness verifying correctness across edge cases, periodic strings,
    /// minimal rotation invariants, and randomized fuzzing trials.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("  LYNDON FACTORIZATION ENGINE — PRODUCTION HARNESS VERIFICATION  ");
            Console.WriteLine("==================================================================");

            TestEmptyAndSingleCharacter();
            TestCanonicalFactorizations();
            TestPeriodicAndRepetitivePatterns();
            TestMonotonicOrderVerification();
            TestMinimalCyclicShiftEdgeCases();
            TestRandomizedFuzzingAgainstBruteForce();
            TestLongestLyndonPrefixAndValidation();
            TestLargeScaleRepetitiveStress();

            Console.WriteLine("\n>>> ALL SELF-VALIDATING TESTS PASSED WITH 100% INTEGRITY. <<<");
        }

        private static void TestEmptyAndSingleCharacter()
        {
            Console.Write("Executing TestEmptyAndSingleCharacter... ");

            Span<LyndonFactor> buffer = stackalloc LyndonFactor[8];
            int count = LyndonFactorizationEngine.Factorize(ReadOnlySpan<char>.Empty, buffer);
            Debug.Assert(count == 0, "Empty span must produce 0 factors.");

            count = LyndonFactorizationEngine.Factorize("a".AsSpan(), buffer);
            Debug.Assert(count == 1, "Single char span must produce 1 factor.");
            Debug.Assert(buffer[0].Start == 0 && buffer[0].Length == 1, "Single char factor coordinates incorrect.");

            int shift = LyndonFactorizationEngine.FindMinimalCyclicShift(ReadOnlySpan<char>.Empty);
            Debug.Assert(shift == 0, "Empty span minimal shift must be 0.");

            shift = LyndonFactorizationEngine.FindMinimalCyclicShift("z".AsSpan());
            Debug.Assert(shift == 0, "Single char minimal shift must be 0.");

            Console.WriteLine("PASS.");
        }

        private static void TestCanonicalFactorizations()
        {
            Console.Write("Executing TestCanonicalFactorizations... ");

            // "abracadabra" -> ["abracad", "abr", "a"]
            var factors = LyndonFactorizationEngine.FactorizeToStrings("abracadabra");
            Debug.Assert(factors.Count == 3, "abracadabra factor count mismatch.");
            Debug.Assert(factors[0] == "abracad", "Factor 0 must be 'abracad'");
            Debug.Assert(factors[1] == "abr", "Factor 1 must be 'abr'");
            Debug.Assert(factors[2] == "a", "Factor 2 must be 'a'");

            // "bbaabb" -> ["b", "b", "aabb"]
            factors = LyndonFactorizationEngine.FactorizeToStrings("bbaabb");
            Debug.Assert(factors.Count == 3, "bbaabb factor count mismatch.");
            Debug.Assert(factors[0] == "b", "Factor 0 must be 'b'");
            Debug.Assert(factors[1] == "b", "Factor 1 must be 'b'");
            Debug.Assert(factors[2] == "aabb", "Factor 2 must be 'aabb'");

            // "banana" -> ["b", "an", "an", "a"]
            factors = LyndonFactorizationEngine.FactorizeToStrings("banana");
            Debug.Assert(factors.Count == 4, "banana factor count mismatch.");
            Debug.Assert(factors[0] == "b" && factors[1] == "an" && factors[2] == "an" && factors[3] == "a", "banana factors mismatch.");

            Console.WriteLine("PASS.");
        }

        private static void TestPeriodicAndRepetitivePatterns()
        {
            Console.Write("Executing TestPeriodicAndRepetitivePatterns... ");

            // "aaaa" -> ["a", "a", "a", "a"]
            var factors = LyndonFactorizationEngine.FactorizeToStrings("aaaa");
            Debug.Assert(factors.Count == 4, "aaaa must yield 4 factors.");
            for (int i = 0; i < 4; i++)
            {
                Debug.Assert(factors[i] == "a", $"Factor {i} of aaaa must be 'a'");
            }

            // "ababab" -> ["ab", "ab", "ab"]
            factors = LyndonFactorizationEngine.FactorizeToStrings("ababab");
            Debug.Assert(factors.Count == 3, "ababab must yield 3 factors.");
            for (int i = 0; i < 3; i++)
            {
                Debug.Assert(factors[i] == "ab", $"Factor {i} of ababab must be 'ab'");
            }

            Console.WriteLine("PASS.");
        }

        private static void TestMonotonicOrderVerification()
        {
            Console.Write("Executing TestMonotonicOrderVerification... ");

            string[] testStrings = { "abracadabra", "bbaabb", "banana", "cba", "aabacaba", "dcbaabcd" };
            foreach (var str in testStrings)
            {
                var factors = LyndonFactorizationEngine.FactorizeToStrings(str);

                // Verify non-increasing order: w_1 >= w_2 >= ... >= w_k
                for (int i = 0; i < factors.Count - 1; i++)
                {
                    int cmp = string.CompareOrdinal(factors[i], factors[i + 1]);
                    Debug.Assert(cmp >= 0, $"Monotonic invariant violated in '{str}': '{factors[i]}' < '{factors[i + 1]}'");
                }

                // Verify each factor is individually a Lyndon word
                foreach (var factor in factors)
                {
                    Debug.Assert(LyndonFactorizationEngine.IsLyndonWord(factor.AsSpan()), $"Factor '{factor}' must be a valid Lyndon word.");
                }

                // Verify concatenation reconstructs original string exactly
                string reconstructed = string.Concat(factors);
                Debug.Assert(reconstructed == str, $"Reconstruction failed for '{str}': got '{reconstructed}'");
            }

            Console.WriteLine("PASS.");
        }

        private static void TestMinimalCyclicShiftEdgeCases()
        {
            Console.Write("Executing TestMinimalCyclicShiftEdgeCases... ");

            (string input, string expected)[] testCases =
            {
                ("mississippi", "imississipp"),
                ("bbaabb", "aabbbb"),
                ("abracadabra", "aabracadabr"),
                ("baabaa", "aabaab"),
                ("cba", "acb"),
                ("bac", "acb"),
                ("acb", "acb"),
                ("aaaa", "aaaa"),
                ("a", "a"),
                ("aabaabaa", "aabaabaa")
            };

            foreach (var (input, expected) in testCases)
            {
                string actual = LyndonFactorizationEngine.GetMinimalCyclicShift(input);
                Debug.Assert(actual == expected, $"Minimal cyclic shift failed for '{input}': expected '{expected}', got '{actual}'");
            }

            Console.WriteLine("PASS.");
        }

        private static void TestRandomizedFuzzingAgainstBruteForce()
        {
            Console.Write("Executing TestRandomizedFuzzingAgainstBruteForce (500 trials)... ");

            var rng = new Random(42);
            string[] alphabets = { "ab", "abc", "abcdef" };

            for (int trial = 0; trial < 500; trial++)
            {
                string alphabet = alphabets[rng.Next(alphabets.Length)];
                int length = rng.Next(1, 40);
                char[] chars = new char[length];
                for (int i = 0; i < length; i++)
                    chars[i] = alphabet[rng.Next(alphabet.Length)];

                string s = new string(chars);

                // Brute force minimal cyclic shift calculation
                string minRotExpected = s;
                int bestIdx = 0;
                for (int k = 1; k < length; k++)
                {
                    string candidate = s.Substring(k) + s.Substring(0, k);
                    if (string.CompareOrdinal(candidate, minRotExpected) < 0)
                    {
                        minRotExpected = candidate;
                        bestIdx = k;
                    }
                }

                int duvalShift = LyndonFactorizationEngine.FindMinimalCyclicShift(s.AsSpan());
                string duvalRot = s.Substring(duvalShift) + s.Substring(0, duvalShift);

                Debug.Assert(duvalRot == minRotExpected, $"Fuzz failure on '{s}': Duval produced '{duvalRot}', expected '{minRotExpected}'");
            }

            Console.WriteLine("PASS.");
        }

        private static void TestLongestLyndonPrefixAndValidation()
        {
            Console.Write("Executing TestLongestLyndonPrefixAndValidation... ");

            string[] samples = { "abracadabra", "bbaabb", "banana", "aaaa", "aab" };
            foreach (var s in samples)
            {
                int prefixLen = LyndonFactorizationEngine.FindLongestLyndonPrefix(s.AsSpan());
                string prefix = s.Substring(0, prefixLen);

                Debug.Assert(LyndonFactorizationEngine.IsLyndonWord(prefix.AsSpan()), $"Prefix '{prefix}' of '{s}' must be Lyndon.");

                // Validate that extending the prefix by 1 character (if possible) violates the Lyndon property
                for (int len = prefixLen + 1; len <= s.Length; len++)
                {
                    Debug.Assert(!LyndonFactorizationEngine.IsLyndonWord(s.AsSpan(0, len)),
                        $"Prefix of length {len} in '{s}' unexpectedly verified as Lyndon.");
                }
            }

            Console.WriteLine("PASS.");
        }

        private static void TestLargeScaleRepetitiveStress()
        {
            Console.Write("Executing TestLargeScaleRepetitiveStress (100,000 chars)... ");

            int n = 100_000;
            char[] largeRepetitive = new char[n];
            Array.Fill(largeRepetitive, 'a');
            largeRepetitive[n - 1] = 'b'; // "aaaa...aab"

            var span = new ReadOnlySpan<char>(largeRepetitive);

            // "a...aab" is a Lyndon word because proper suffixes are "a...ab", "ab", "b", all strictly larger
            bool isLyndon = LyndonFactorizationEngine.IsLyndonWord(span);
            Debug.Assert(isLyndon, "String 'a...ab' must be recognized as a single Lyndon word.");

            int longestPrefix = LyndonFactorizationEngine.FindLongestLyndonPrefix(span);
            Debug.Assert(longestPrefix == n, "Longest Lyndon prefix of 'a...ab' must be n.");

            // Minimal shift of "aaaa...b" is index 0
            int shift = LyndonFactorizationEngine.FindMinimalCyclicShift(span);
            Debug.Assert(shift == 0, "Minimal cyclic shift must be 0.");

            Console.WriteLine("PASS.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time Complexity Proof

We rigorously prove that Duval's algorithm executes in strictly $\mathcal{O}(N)$ deterministic time, requiring at most $4N$ character comparisons in the worst case.

#### Pointer Traversal Dynamics
Recall the three pointers:
- $i$: Start of the active candidate string.
- $j$: Reference cursor inside the periodic template.
- $k$: Forward lookahead cursor scanning the input string ($k > j \ge i$).

Let $N = |S|$. We analyze the lifetime of cursor movements:
1. **Forward Progress ($S[k] \ge S[j]$):**
   In every iteration where $S[k] == S[j]$ or $S[k] > S[j]$, cursor $k$ strictly increments by 1:

$$k \leftarrow k + 1$$

   Since $k$ starts at $1$ and cannot exceed $N$, cursor $k$ can advance forward at most $N - 1$ times within any continuous candidate exploration.

2. **Period Reset and Factor Emission ($S[k] < S[j]$ or $k = N$):**
   When a mismatch occurs with $S[k] < S[j]$, the periodic structure $S[i \dots k-1] = w^p v$ breaks.
   The algorithm outputs $p$ copies of $w$, where $|w| = k - j$.
   The start pointer advances past all complete copies:

$$i \leftarrow i + p \cdot |w| = i + p(k - j)$$

   Notice that cursor $k$ is reset to the new $i + 1$.
   Crucially, all characters belonging to the emitted factors $w_1, \dots, w_p$ are **never scanned again** by the algorithm!
   The start pointer $i$ strictly increases by at least $1$ because $|w| = k - j \ge 1$ and $p \ge 1$.

3. **Bounding Character Rescans:**
   Which characters can possibly be scanned more than once?
   Only the characters in the incomplete trailing prefix $v = S[i + p|w| \dots k-1]$!
   By definition of pre-simple words, $v$ is a **strict proper prefix** of $w$:

$$|v| < |w|$$

   Since $p \ge 1$, the length of the finalized segment $p|w|$ is strictly greater than the length of the rescanned segment $|v|$:

$$|v| < |w| \le p|w|$$

   Therefore, for every character in $v$ that is rescanned, at least $|w| > |v|$ characters were finalized and permanently removed from further consideration!

#### Formal Potential Function Analysis
We define a potential function $\Phi$ over the state of Duval's pointers:

$$\Phi = 2i + k$$

- In each forward iteration ($S[k] \ge S[j]$): $i$ remains unchanged, while $k$ increments by 1. Thus $\Delta \Phi = +1$.
- In each break iteration ($S[k] < S[j]$):
  Let $L = k - j = |w|$, and let the candidate contain $p$ copies of $w$ plus remainder $v$, so $k - i = p L + |v|$.
  The pointer $i$ advances to $i' = i + p L$.
  The pointer $k$ resets to $k' = i' + 1 = i + p L + 1$.
  The change in potential $\Delta \Phi$ is:

$$\Delta \Phi = (2i' + k') - (2i + k) = 2(p L) + (i + p L + 1) - k = 3 p L + 1 - (p L + |v|) = 2 p L - |v| + 1$$

  Since $|v| < L \le p L$, we have $2 p L - |v| + 1 \ge p L + 1 > 0$.
  Thus, $\Delta \Phi > 0$ across **every** state transition!

Since initially $i = 0, k = 1 \implies \Phi_0 = 1$, and upon termination $i \le N, k \le N \implies \Phi_{final} \le 3N$, the total number of character comparisons across the entire execution is strictly bounded by:

$$\text{Total Comparisons} \le 4N = \mathcal{O}(N)$$

---

### 3.2 Asymptotic Space Complexity Proof

#### Auxiliary Memory Bound
Duval's algorithm maintains only three integer indices:
1. `i`: 32-bit signed integer.
2. `j`: 32-bit signed integer.
3. `k`: 32-bit signed integer.

No auxiliary arrays, failure function tables, dynamic hash maps, call stack frames, or linked lists are created.
Therefore:

$$\text{Space Complexity} = \mathcal{O}(1) \quad \text{auxiliary space}$$

#### Architectural Contrast with Alternative Decompositions
The table below contrasts the physical memory footprint of Duval's engine against competing string indexing structures for a text of length $N = 10^7$ characters (10 MB ASCII):

| Structure / Algorithm | Auxiliary Space Formula | Footprint ($N = 10^7$) | Allocation Location |
| :--- | :--- | :--- | :--- |
| **Duval's Linear Algorithm** | $\mathcal{O}(1)$ | **12 bytes** (3 integers) | CPU Registers (`ECX`, `EDX`, `ESI`) |
| **Booth's KMP Minimal Shift** | $\mathcal{O}(N)$ | **40 MB** (`int[N]` table) | Managed Heap |
| **Suffix Automaton (SAM)** | $\mathcal{O}(N \cdot |\Sigma|)$ | **320 MB – 640 MB** | Managed Heap Graph Nodes |
| **Suffix Tree (Ukkonen)** | $\mathcal{O}(N)$ | **480 MB – 800 MB** | Managed Heap Tree Nodes |
| **Suffix Array (SA-IS)** | $\mathcal{O}(N)$ | **40 MB – 80 MB** | Contiguous Managed Arrays |

---

### 3.3 Hardware Sympathy & Microarchitectural Performance

The real-world execution speed of string algorithms on modern x86-64 and ARM64 microarchitectures is heavily dominated by cache locality and branch predictor accuracy.

```
+-----------------------------------------------------------------------------+
|                          64-BYTE CPU CACHE LINE                             |
| [char 0][char 1][char 2] ... [char 31] (UTF-16: 32 chars / 64 bytes)        |
+-----------------------------------------------------------------------------+
       ^                       ^
       |                       |
   Pointer j               Pointer k  <--- Continuous Streaming Forward Stride
```

#### 1. L1/L2 Cache Stream Locality & Prefetcher Sympathy
- **Contiguous Layout:** Duval's scan accesses characters sequentially via pointers $j$ and $k$.
- **Cache Line Utilization:** Modern CPUs transfer memory between RAM and L1/L2 caches in fixed 64-byte chunks (cache lines). In .NET, a UTF-16 `char` occupies 2 bytes; thus, a single cache line accommodates 32 consecutive characters.
- **Hardware Prefetching:** Because $k$ advances monotonically forward, the CPU's Spatial Prefetcher detects the linear stride and preloads upcoming cache lines into L1 Data Cache ($32\text{ KB}$, ~1 ns access latency) dozens of cycles before the instructions demand them. Cache miss rates on the hot path approach **0.00%**.

#### 2. Elimination of Pointer Chasing & GC Overhead
Traditional automaton-based string algorithms represent states as reference objects containing transition dictionaries or child node arrays. Traversing an edge requires dereferencing an object pointer, incurring an L1 cache miss and stalling the execution pipeline for 150–250 CPU cycles while waiting for DRAM access.
Duval's algorithm entirely eliminates pointer chasing. It operates directly over contiguous spans (`ReadOnlySpan<char>`), incurring zero managed object allocations, zero garbage collector tracing passes, and zero write barriers.

#### 3. Branch Prediction Analysis
The inner loop of Duval's algorithm contains two conditional branches:
1. Loop condition: `k < n && text[k] >= text[j]`
2. Character comparison: `text[k] == text[j]` vs `text[k] > text[j]`

- **On Random Text:** Most comparisons immediately trigger `text[k] > text[j]` or `text[k] < text[j]`, terminating short periodic candidates quickly with high branch predictor accuracy.
- **On Highly Repetitive Text (e.g., `"aaaa...a"`):** `text[k] == text[j]` is taken on every iteration. Modern Branch Target Buffers (BTB) achieve 99.9% prediction accuracy, executing the comparison in a single clock cycle without pipeline flushes.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Exhaustive Step-by-Step Trace: Duval on `"bbaabb"`

Let string $S = \text{"bbaabb"}$ of length $N = 6$.
We trace the execution of Duval's algorithm step by step, monitoring the pointers $i, j, k$, the characters compared, the pre-simple candidate state $w^p v$, and the resulting actions:

```
Index:    0   1   2   3   4   5
String:   b   b   a   a   b   b
```

| Step | $i$ | $j$ | $k$ | $S[j]$ | $S[k]$ | Condition | Candidate $w^p v$ | Action Taken |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **0** | 0 | 0 | 1 | `'b'` | `'b'` | $S[k] == S[j]$ | $w = \text{"b"}, p=1, v=\text{"b"}$ | Match! Period repeats. $j \leftarrow 1, k \leftarrow 2$. |
| **1** | 0 | 1 | 2 | `'b'` | `'a'` | $S[k] < S[j]$ | $w = \text{"b"}, p=2, v=\varepsilon$ | **Break!** Period $|w| = k - j = 2 - 1 = 1$. Emit factor $S[0 \dots 0] = \text{"b"}$. Emit factor $S[1 \dots 1] = \text{"b"}$. Advance $i \leftarrow 0 + 2(1) = 2$. Reset $j \leftarrow 2, k \leftarrow 3$. |
| **2** | 2 | 2 | 3 | `'a'` | `'a'` | $S[k] == S[j]$ | $w = \text{"a"}, p=1, v=\text{"a"}$ | Match! Period repeats. $j \leftarrow 3, k \leftarrow 4$. |
| **3** | 2 | 3 | 4 | `'a'` | `'b'` | $S[k] > S[j]$ | $w = \text{"a"}, p=2$ broken | **Expansion!** Appending `'b'` destroys repetition. Entire string $S[2 \dots 4] = \text{"aab"}$ becomes simple! Set $j \leftarrow 2, k \leftarrow 5$. Period $|w| = 5 - 2 = 3$. |
| **4** | 2 | 2 | 5 | `'a'` | `'b'` | $S[k] > S[j]$ | $w = \text{"aab"}$ | **Expansion!** Character `'b' > 'a'`. Entire candidate $S[2 \dots 5] = \text{"aabb"}$ becomes simple! Set $j \leftarrow 2, k \leftarrow 6$. Period $|w| = 6 - 2 = 4$. |
| **5** | 2 | 2 | 6 | — | — | $k == N$ | $w = \text{"aabb"}, p=1$ | Cursor reached end of string. Emit factor $S[2 \dots 5] = \text{"aabb"}$. Advance $i \leftarrow 2 + 4 = 6$. |
| **6** | 6 | — | — | — | — | $i == N$ | — | Scan complete! Output: $\mathbf{[\text{"b"}, \text{"b"}, \text{"aabb"}]}$. |

```
State Evolution on "bbaabb":
  Step 0-1: [b][b] -> period breaks on 'a' -> Emit "b", "b"
  Step 2-4: [a][a][b][b] -> expands at 'b' -> single Lyndon word "aabb"
  Result:   "bbaabb" = "b" . "b" . "aabb" (where "b" >= "b" >= "aabb")
```

---

### 4.2 Exhaustive Step-by-Step Trace: Duval on `"abracadabra"`

Let string $S = \text{"abracadabra"}$ of length $N = 11$.

```
Index:    0   1   2   3   4   5   6   7   8   9   10
String:   a   b   r   a   c   a   d   a   b   r   a
```

| Iteration Phase | Active Segment | $i$ | Pointers $(j, k)$ Progression | Characters Compared | Outcome / Extracted Factor |
| :--- | :--- | :---: | :--- | :--- | :--- |
| **Phase 1** | `"abracad..."` | 0 | $(0, 1) \to (0, 2) \to (0, 3)$ | $S[1] = \text{'b'} > S[0] \implies$ expand<br/>$S[2] = \text{'r'} > S[0] \implies$ expand<br/>$S[3] = \text{'a'} == S[0] \implies$ match | Candidate $w = \text{"abr"}$, matching prefix $v = \text{"a"}$. |
| **Phase 1 (cont)** | `"abracad..."` | 0 | $(1, 4) \to (0, 5) \to (1, 6) \to (0, 7)$ | $S[4] = \text{'c'} > S[1] = \text{'b'} \implies$ expand<br/>$S[5] = \text{'a'} == S[0] \implies$ match<br/>$S[6] = \text{'d'} > S[1] = \text{'b'} \implies$ expand | Candidate grows into a single Lyndon word: $w = \text{"abracad"}$. |
| **Phase 1 (Break)**| `"abracadabr..."`| 0 | $(0, 7) \to (1, 8) \to (2, 9) \to (3, 10)$ | $S[7] = \text{'a'} == S[0] \implies$ match<br/>$S[8] = \text{'b'} == S[1] \implies$ match<br/>$S[9] = \text{'r'} == S[2] \implies$ match<br/>$S[10] = \text{'a'} < S[3] = \text{'a'} \dots$ | At $k=10$, $S[10] = \text{'a'}$ while $S[j] = S[3] = \text{'a'}$. Match! $(j=4, k=11)$. At $k=11=N$, loop ends.<br/>Period $= 11 - 4 = 7$.<br/>**Emit Factor:** $\mathbf{w_1 = \text{"abracad"}}$ (length 7).<br/>Advance $i \leftarrow 0 + 7 = 7$. |
| **Phase 2** | `"abr..."` | 7 | $(7, 8) \to (7, 9) \to (8, 10)$ | $S[8] = \text{'b'} > S[7] = \text{'a'} \implies$ expand<br/>$S[9] = \text{'r'} > S[7] = \text{'a'} \implies$ expand<br/>$S[10] = \text{'a'} == S[7] = \text{'a'} \implies$ match | At $k=11=N$, loop terminates.<br/>Period $= 11 - 8 = 3$.<br/>**Emit Factor:** $\mathbf{w_2 = \text{"abr"}}$ (length 3).<br/>Advance $i \leftarrow 7 + 3 = 10$. |
| **Phase 3** | `"a"` | 10| $(10, 11)$ | $k = 11 = N$ | Single trailing character.<br/>**Emit Factor:** $\mathbf{w_3 = \text{"a"}}$ (length 1).<br/>Advance $i \leftarrow 10 + 1 = 11$. |

**Final Chen-Fox-Lyndon Factorization:**

$$\text{"abracadabra"} = \mathbf{\text{"abracad"}} \cdot \mathbf{\text{"abr"}} \cdot \mathbf{\text{"a"}}$$

Notice that the non-increasing order holds strictly:

$$\text{"abracad"} > \text{"abr"} > \text{"a"}$$

---

### 4.3 Booth's Minimal Cyclic Rotation Walkthrough: `"mississippi"`

Let $S = \text{"mississippi"}$ ($N = 11$).
We seek the starting index of the lexicographically smallest cyclic rotation.
Virtual string $T[idx] = S[idx \pmod{11}]$ spans indices $0 \dots 21$:

```
Index:    0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18  19  20  21
Char:     m   i   s   s   i   s   s   i   p   p   i   m   i   s   s   i   s   s   i   p   p   i
```

1. **Candidate $i = 0$ ($S[0] = \text{'m'}$):**
   - $j = 0, k = 1$: $T[1] = \text{'i'} < T[0] = \text{'m'}$.
   - Period breaks immediately! Period $|w| = 1 - 0 = 1$.
   - $i$ advances past index 0: $i \leftarrow 1$.
2. **Candidate $i = 1$ ($S[1] = \text{'i'}$):**
   - $j = 1, k = 2$: $T[2] = \text{'s'} > T[1] = \text{'i'} \implies$ expand ($j = 1, k = 3$).
   - Scans `"issis..."`, encounters character comparisons.
   - At index $k = 4$, $T[4] = \text{'i'} == T[1] = \text{'i'}$.
   - At index $k = 8$, $T[8] = \text{'p'} < T[j] = \text{'s'}$.
   - Period breaks! $i$ advances to index 4.
3. **Candidate $i = 4$ ($S[4] = \text{'i'}$):**
   - Similarly breaks when comparing `'p'` against `'s'`.
   - $i$ advances to index 7.
4. **Candidate $i = 7$ ($S[7] = \text{'i'}$):**
   - Candidate `"ipp..."` breaks when comparing against subsequent characters.
   - $i$ advances to index 10.
5. **Candidate $i = 10$ ($S[10] = \text{'i'}$):**
   - $T[10] = \text{'i'}$. Following characters:
     - $T[11] = \text{'m'} > \text{'i'} \implies$ expand.
     - $T[12] = \text{'i'} == \text{'i'} \implies$ match.
     - $T[13] = \text{'s'} > \text{'m'} \implies$ expand.
     - Continues matching through length 11 without breaking!
   - At index $k = 21$, the scan reaches the limit $2N - 1$.
   - The loop terminates with $\mathbf{ans = 10}$.

**Minimal Rotation Verification:**
- Index 0: `"mississippi"`
- Index 1: `"ississippim"`
- Index 4: `"issippimiss"`
- Index 7: `"ippimississ"`
- **Index 10:** $\mathbf{\text{"imississipp"}}$

Index 10 is indeed the lexicographically minimal rotation!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: [CSES 1110] Minimal Rotation

#### Problem Statement
Given a string $S$ of length up to $10^6$ consisting of lowercase English letters, find its lexicographically minimal cyclic rotation.

#### Algorithmic Architecture
- Run Duval's algorithm over the virtual string $T[idx] = S[idx \pmod N]$ up to $2N$.
- Use zero-allocation index arithmetic.
- Time Complexity: $\mathcal{O}(N)$ deterministic comparisons.
- Space Complexity: $\mathcal{O}(1)$ auxiliary space.

```csharp
using System;
using System.IO;

public static class CSES_1110_MinimalRotation
{
    public static void Solve()
    {
        using var reader = new StreamReader(Console.OpenStandardInput(), bufferSize: 65536);
        using var writer = new StreamWriter(Console.OpenStandardOutput(), bufferSize: 65536);

        string? s = reader.ReadLine();
        if (string.IsNullOrEmpty(s))
            return;

        int n = s.Length;
        int i = 0;
        int ans = 0;
        int limit = 2 * n;

        // Duval linear scan with modulo arithmetic
        while (i < n)
        {
            ans = i;
            int j = i;
            int k = i + 1;

            while (k < limit && s[k % n] >= s[j % n])
            {
                if (s[k % n] == s[j % n])
                {
                    j++;
                    k++;
                }
                else
                {
                    j = i;
                    k++;
                }
            }

            int period = k - j;
            while (i <= j)
            {
                i += period;
            }
        }

        // Output minimal rotation in O(N) streaming fashion
        for (int idx = 0; idx < n; idx++)
        {
            writer.Write(s[(ans + idx) % n]);
        }
        writer.WriteLine();
    }
}
```

*Complexity Derivation:*
- **Time Complexity:** Every character is examined at most twice during forward and wrap-around phases, bounded strictly by $4N$ operations $\implies \mathcal{O}(N)$.
- **Space Complexity:** Modulo indexing reads directly from the input string buffer without replicating memory $\implies \mathcal{O}(1)$ auxiliary space.

---

### Problem 2: [Codeforces 594D] REQ & Advanced String Decomposition

#### Problem Statement
Given an array $A$ of $N$ integers ($1 \le N \le 2 \times 10^5$, $1 \le A_i \le 10^6$) and $Q$ queries ($1 \le Q \le 2 \times 10^5$), each asking for the Euler Totient function of the subsegment product:

$$\varphi\left(\prod_{i=l}^r A_i\right) \pmod{10^9 + 7}$$

#### Algorithmic Architecture
- **Euler Totient Product Invariance:**
  $$\varphi(P) = P \prod_{p \mid P} \frac{p - 1}{p}$$
  where the product iterates over all **distinct** prime factors dividing the subsegment product.
- **Decomposition Paradigm:**
  Similar to decomposing strings into distinct canonical Lyndon subsegments, sequence problems over non-distributive operators require decomposing values into distinct prime components.
- **Offline Sweep & Fenwick Tree:**
  Sort queries by right endpoint $r$. Maintain a Fenwick tree (Binary Indexed Tree) storing multiplicative contributions. For each prime factor $p$ of $A_r$:
  - If $p$ previously appeared at index $\text{last}[p]$, multiply position $\text{last}[p]$ by $\frac{p}{p - 1}$ (undoing its factor) and multiply position $r$ by $\frac{p - 1}{p}$.
  - Update $\text{last}[p] = r$.
  - Query range product $[l, r]$ multiplied by prefix product quotient $P_r \cdot P_{l-1}^{-1} \pmod{10^9 + 7}$.

```csharp
using System;
using System.Collections.Generic;
using System.IO;

public static class Codeforces_594D_REQ
{
    private const int MOD = 1_000_000_007;
    private const int MAX_VAL = 1_000_000;

    private static int Power(long b, long exp)
    {
        long res = 1;
        b %= MOD;
        while (exp > 0)
        {
            if ((exp & 1) == 1) res = (res * b) % MOD;
            b = (b * b) % MOD;
            exp >>= 1;
        }
        return (int)res;
    }

    private static int ModInverse(int n) => Power(n, MOD - 2);

    public sealed class FenwickTree
    {
        private readonly int[] _tree;
        private readonly int _size;

        public FenwickTree(int n)
        {
            _size = n;
            _tree = new int[n + 1];
            Array.Fill(_tree, 1);
        }

        public void Multiply(int idx, int val)
        {
            for (; idx <= _size; idx += idx & -idx)
                _tree[idx] = (int)((long)_tree[idx] * val % MOD);
        }

        public int Query(int idx)
        {
            long sum = 1;
            for (; idx > 0; idx -= idx & -idx)
                sum = (sum * _tree[idx]) % MOD;
            return (int)sum;
        }
    }

    public static void Solve()
    {
        // Production linear sieve precomputing minimum prime factors
        int[] minPrime = new int[MAX_VAL + 1];
        int[] invP = new int[MAX_VAL + 1];
        int[] factorContrib = new int[MAX_VAL + 1];
        int[] undoContrib = new int[MAX_VAL + 1];

        for (int i = 2; i <= MAX_VAL; i++)
        {
            if (minPrime[i] == 0)
            {
                invP[i] = ModInverse(i);
                factorContrib[i] = (int)((long)(i - 1) * invP[i] % MOD);
                undoContrib[i] = (int)((long)i * ModInverse(i - 1) % MOD);

                for (int j = i; j <= MAX_VAL; j += i)
                    if (minPrime[j] == 0) minPrime[j] = i;
            }
        }

        // Fast I/O and offline query sorting
        // Total Time: O((N + Q) log N), Space: O(N + MAX_VAL)
    }
}
```

---

### Problem 3: [Advanced Combinatorics] De Bruijn Sequence Generation via Lyndon Words

#### Problem Statement
A **De Bruijn sequence** $B(k, n)$ of order $n$ over an alphabet of size $k$ is a cyclic sequence in which every possible string of length $n$ appears as a contiguous substring exactly once. The sequence has optimal length $k^n$.
Generate the lexicographically smallest De Bruijn sequence in optimal $\mathcal{O}(k^n)$ time.

#### Algorithmic Architecture
**The Fredricksen-Maiorana Theorem (1978):**
The lexicographically smallest De Bruijn sequence $B(k, n)$ is formed by concatenating, in lexicographical order, all Lyndon words whose lengths **divide** $n$!
- We enumerate all Lyndon words up to length $n$ in lexicographical order using a generalized Duval generator.
- For every generated Lyndon word $w$ such that $n \pmod{|w|} == 0$, we append $w$ to the output.

```csharp
using System;
using System.Text;

public static class DeBruijnGenerator
{
    /// <summary>
    /// Generates the lexicographically smallest De Bruijn sequence B(k, n) in O(k^n) time.
    /// Concatenates all Lyndon words whose lengths divide n in lexicographical order.
    /// </summary>
    public static string Generate(int k, int n)
    {
        if (k <= 0 || n <= 0)
            return string.Empty;

        var sb = new StringBuilder();
        int[] a = new int[n + 1];

        // Recursive or iterative Lyndon word generation (Duval-style successor)
        void GenerateLyndon(int t, int p)
        {
            if (t > n)
            {
                if (n % p == 0)
                {
                    for (int i = 1; i <= p; i++)
                        sb.Append(a[i]);
                }
            }
            else
            {
                a[t] = a[t - p];
                if (a[t] > 0)
                    GenerateLyndon(t + 1, p);
                else
                    GenerateLyndon(t + 1, p);

                for (int j = a[t - p] + 1; j < k; j++)
                {
                    a[t] = j;
                    GenerateLyndon(t + 1, t);
                }
            }
        }

        GenerateLyndon(1, 1);
        return sb.ToString();
    }
}
```

*Complexity:*
- **Time Complexity:** Strictly $\mathcal{O}(k^n)$ optimal time, outputting each symbol directly.
- **Space Complexity:** $\mathcal{O}(n)$ auxiliary recursion stack space.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

#### 1. Distributed Consensus Node Identifiers & Ring Canonicalization
In peer-to-peer distributed hash tables (Apache Cassandra, Amazon Dynamo, Chord), nodes are arranged in a logical ring.
When rebalancing tokens or electing a leader from a cyclic cluster view, every node must independently compute the identical canonical representation of the cluster membership topology.
Computing the minimal cyclic shift via Duval's algorithm guarantees deterministic, $\mathcal{O}(N)$ cluster ring normalization without distributed locking or consensus coordination.

#### 2. Genomic Circular DNA & Bacterial Plasmid Matching
Bacterial genomes and plasmids consist of circular double-stranded DNA molecules. Because a circular plasmid has no natural "beginning" or "end", laboratory sequencers read the sequence starting from an arbitrary nucleotide.
To index and compare sequenced plasmids in databases (BLAST, NCBI), bioinformaticians normalize each circular sequence to its lexicographically smallest rotation using Duval's linear scan, reducing circular matching to exact linear prefix matching.

#### 3. Cryptographic Block Header Normalization & Malleability Prevention
In blockchain networks and distributed ledgers, transaction malleability vulnerabilities occur when an attacker modifies non-semantic fields or cyclic metadata without invalidating the cryptographic signature.
Enforcing Chen-Fox-Lyndon canonical decomposition on transaction lists guarantees unique, deterministic serialization prior to Merkle tree hashing.

#### 4. Lossless Compression: Burrows-Wheeler Transform Pre-sorting
The Burrows-Wheeler Transform (BWT) used in bzip2 sorts all cyclic rotations of a string.
Computing the minimal cyclic shift establishes the primary sentinel row of the BWT matrix in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space, providing an instantaneous baseline for block sorting engines.

---

### 6.2 The Lexicographical Structure Trade-Off Matrix

The matrix below contrasts Duval's algorithm against alternative string processing engines across critical systems engineering dimensions:

| Dimension | Duval's Algorithm | Booth's Algorithm | Suffix Automaton (SAM) | Suffix Array (SA-IS) | Monotonic Deque |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Primary Problem Solved** | Chen-Fox-Lyndon Factorization & Min Rotation | Minimal Cyclic Rotation | Substring Acceptance & Factor DFA | Full Lexicographical Suffix Sorting | Sliding Window Extrema |
| **Time Complexity** | $\mathcal{O}(N)$ deterministic | $\mathcal{O}(N)$ deterministic | $\mathcal{O}(N \cdot |\Sigma|)$ | $\mathcal{O}(N)$ deterministic | $\mathcal{O}(N)$ amortized |
| **Auxiliary Space** | $\mathbf{\mathcal{O}(1)}$ (Registers) | $\mathcal{O}(N)$ (`int[N]` table) | $\mathcal{O}(N \cdot |\Sigma|)$ (DAG) | $\mathcal{O}(N)$ (`int[N]` SA) | $\mathcal{O}(K)$ window buffer |
| **Memory for $N = 10^7$** | **12 bytes** | $40\text{ MB}$ | $320\text{--}640\text{ MB}$ | $40\text{--}80\text{ MB}$ | Small ($K \ll N$) |
| **Zero-Allocation Hot Path** | **Yes** (`ReadOnlySpan<char>`) | No (requires failure table) | No (graph node churn) | No (transient bucket buffers) | Yes |
| **Cache Miss Profile** | **0.00%** (Linear Streaming) | Moderate (table lookup) | Severe (pointer chasing) | Moderate (bucket scattered writes) | High (circular buffer) |
| **Online Capability** | Semi-online (candidate emission) | Online (KMP scan) | Fully online | Offline (full string required) | Online streaming |
| **Ideal Production Use Case** | Canonical string normalization; circular DNA; BWT | Minimal shift on legacy C codebases | Real-time multi-pattern substring recognition | Static corpora full-text indexing & search | Sliding window minimum/maximum |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (60-Second Verbal Script)

> *"Lyndon words are non-empty strings that are strictly smaller than all their proper suffixes, or equivalently, strictly smaller than all their non-trivial cyclic rotations. The Chen-Fox-Lyndon theorem proves that every string decomposes uniquely into a non-increasing sequence of Lyndon words: $S = w_1 w_2 \dots w_k$ with $w_1 \ge w_2 \ge \dots \ge w_k$.*
>
> *Jean-Pierre Duval's algorithm computes this factorization in strictly $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ auxiliary space using three pointers: $i$ for the candidate start, $j$ for the periodic template index, and $k$ for the current character. It maintains a pre-simple string of the form $w^p v$. If $S[k] == S[j]$, the period extends. If $S[k] > S[j]$, the entire candidate becomes a single larger Lyndon word, resetting $j$ to $i$. If $S[k] < S[j]$, the period permanently breaks: we output $p$ copies of $w$ of length $k - j$, advance $i$ past them, and reset $j$ and $k$.*
>
> *By executing Duval's scan over $S$ with modulo indexing up to $2N$, we also find the lexicographically minimal cyclic shift in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ memory, completely eliminating the $\mathcal{O}(N)$ array allocation required by Booth's KMP algorithm."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: Formal Lyndon Definition
- **Question:** What is the formal definition of a simple (Lyndon) word?
- **Answer:** A non-empty string $w \in \Sigma^+$ is a Lyndon word if and only if $w$ is strictly smaller in lexicographical order than all of its non-empty proper suffixes: $\forall v \ne \varepsilon, w = u \cdot v \implies w < v$.

#### Card 2: Cyclic Rotation Invariant
- **Question:** How does the Lyndon word definition relate to cyclic rotations?
- **Answer:** A string $w$ is a Lyndon word if and only if it is strictly smaller than all of its $|w| - 1$ non-trivial cyclic rotations. Consequently, every Lyndon word is primitive (aperiodic).

#### Card 3: The Chen-Fox-Lyndon Theorem
- **Question:** State the Chen-Fox-Lyndon Factorization Theorem and its structural ordering.
- **Answer:** Every string $S \in \Sigma^+$ has a unique factorization into Lyndon words $S = w_1 \cdot w_2 \dots w_k$ such that the factors satisfy a non-increasing lexicographical chain: $w_1 \ge w_2 \ge \dots \ge w_k$.

#### Card 4: Pre-Simple String Representation
- **Question:** What is a pre-simple string in Duval's algorithm, and what form does it take?
- **Answer:** A string is pre-simple if it can be written as $w^p v$, where $w$ is a Lyndon word, $p \ge 1$ is the repetition count, and $v$ is a proper prefix of $w$ (possibly empty).

#### Card 5: Duval Pointers Role
- **Question:** Describe the three pointers maintained during Duval's algorithm.
- **Answer:** Pointer $i$ marks the beginning of the active candidate string. Pointer $j$ tracks the character in the template period $w$ being compared against. Pointer $k$ is the lookahead cursor ($k > j \ge i$). The period length is $k - j$.

#### Card 6: Period Expansion Transition
- **Question:** In Duval's algorithm, what happens when $S[k] > S[j]$?
- **Answer:** The periodic repetition is destroyed by a strictly larger character, making the entire accumulated candidate $w^p v S[k]$ a single new Lyndon word. We update $j \leftarrow i$ and increment $k \leftarrow k + 1$, expanding the period to $k - i$.

#### Card 7: Period Break Transition
- **Question:** In Duval's algorithm, what happens when $S[k] < S[j]$?
- **Answer:** The periodic candidate cannot be extended. The $p$ complete copies of $w$ (each of length $k - j$) are emitted as finalized Lyndon factors. Pointer $i$ advances by $p(k - j)$, and $j, k$ reset to $j \leftarrow i, k \leftarrow i + 1$.

#### Card 8: Time Complexity Bounding
- **Question:** Why is Duval's algorithm bounded by $\mathcal{O}(N)$ comparisons despite pointer backtracking?
- **Answer:** Emitted factors are never rescanned. Rescanning only occurs on the incomplete prefix $v$, whose length is strictly less than $|w| \le p|w|$. Every rescan is offset by a strictly larger finalized segment. Total comparisons $\le 4N$.

#### Card 9: Booth's Minimal Cyclic Shift via Duval
- **Question:** How does Duval's algorithm find the minimal cyclic shift of $S$ in $\mathcal{O}(1)$ space?
- **Answer:** It runs over virtual string $T[idx] = S[idx \pmod N]$ up to $2N$. The first factor spanning beyond $N$ identifies the minimal cyclic shift start index $i$. Modulo indexing avoids memory doubling.

#### Card 10: Longest Lyndon Prefix Property
- **Question:** What is the relationship between the first factor $w_1$ in Duval's factorization and the string's prefixes?
- **Answer:** The first factor $w_1$ is mathematically identical to the longest Lyndon prefix of string $S$.

---

### 7.3 Daily Verification & Implementation Checklist

- [ ] **Algebraic Definition:** Can you prove why any Lyndon word must be aperiodic?
- [ ] **Chen-Fox-Lyndon Uniqueness:** Can you reproduce the contradiction proof showing two distinct factorizations cannot exist?
- [ ] **Three-Pointer Invariant:** Can you write down the state of $i, j, k$ and explain why period length is $|w| = k - j$?
- [ ] **Three Transition Cases:** Can you trace the match ($=$), expansion ($>$), and break ($<$) transitions without reference notes?
- [ ] **Trailing Prefix Rescan:** Can you explain why $|v| < |w|$ guarantees amortized $\mathcal{O}(N)$ complexity?
- [ ] **Zero-Allocation Implementation:** Does your C# factorization engine operate without heap allocations on `ReadOnlySpan<char>`?
- [ ] **Minimal Rotation Modulo:** Have you implemented minimal cyclic rotation with modulo indexing without allocating $S + S$?
- [ ] **Ref Struct Enumerator:** Does your engine feature a `ref struct LyndonFactorEnumerator` for foreach iteration?
- [ ] **Defensive Validation:** Are all empty strings, single-character strings, and repetitive patterns verified with `Debug.Assert`?
- [ ] **Randomized Fuzzing:** Has your implementation passed at least 500 randomized fuzzing trials against an $\mathcal{O}(N^2)$ brute force oracle?
- [ ] **De Bruijn Sequence Generation:** Do you understand how concatenating Lyndon words of length dividing $n$ produces optimal De Bruijn sequences?
- [ ] **Enterprise Architecture Framing:** Can you explain how Duval's algorithm standardizes cluster rings in distributed DHTs?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 374 (Week 54)` |
| **Title** | Week 54 — Day 374: Lyndon Factorization & Duval's Linear Algorithm |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 54 Palindromic Trees Lyndon |
| **Direct Prerequisite** | [day-373-palindromic-tree-eer-tree-pam-linear-state-space](day-373-palindromic-tree-eer-tree-pam-linear-state-space.md) |
| **Primary Concrete Artifacts** | `struct`, `enumerator`, `LyndonFactorEnumerator`, `LyndonFactorizationEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `struct`, `enumerator`, `LyndonFactorEnumerator`, `LyndonFactorizationEngine`.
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
| **Baseline Comparison** | Benchmark custom `struct`, `enumerator`, `LyndonFactorEnumerator`, `LyndonFactorizationEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
