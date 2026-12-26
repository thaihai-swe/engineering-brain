---
title: "Week 54 — Day 376: Burrows-Wheeler Transform (BWT) & FM-Index"
---

# Week 54 — Day 376: Burrows-Wheeler Transform (BWT) & FM-Index

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The 5W1H Executive Architecture Blueprint

```
                     THE FULL-TEXT INDEXING MEMORY SPECTRUM
                     
   Suffix Tree (Ukkonen)         Suffix Automaton (SAM)         Suffix Array (SA)             FM-Index (BWT + Rank)
   =====================         ======================         =================             =====================
   • O(N) Construction           • O(N) Construction            • O(N) Construction (SA-IS)   • O(N) Construction
   • O(|P| * |Σ|) Match          • O(|P|) Match                 • O(|P| log N) Binary Search  • O(|P|) Backward Search
   • 32N - 64N bytes RAM         • 32N - 40N bytes RAM          • 4N bytes RAM                • 0.5N - 1.5N bytes RAM
   • Pointer chasing across      • Dense transition tables;     • Flat 32-bit int array;      • Bit-compressed Occ tables;
     disjoint heap nodes           heap node pointers             L1/L2 prefetcher friendly     hardware POPCOUNT accelerated
   • Unusable for human genome   • Memory-heavy on large text   • Fast, but still 4x text     • Self-indexing: fits 3.2 GB
     (> 100 GB RAM required)       (30-45 GB for human genome)    (13 GB for human genome)      human genome in < 2.5 GB RAM!
```

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | Computational biologists designing whole-genome short-read aligners (Bowtie, BWA); data compression systems engineers developing lossless block compressors (bzip2); Principal Distributed Systems Architects engineering compressed, in-memory log search engines that query petabyte-scale text without prior decompression. |
| **WHAT** | **The Burrows-Wheeler Transform (BWT)** is a reversible, bijective text permutation that groups characters preceding identical contexts together. **The Ferragina-Manzini Index (FM-Index)** augments the BWT with a cumulative character Count array $C$ and an Occurrence rank dictionary $\text{Occ}$, enabling exact substring counting in $\mathcal{O}(|P|)$ time and occurrence locating via a sampled Suffix Array, using memory smaller than the original uncompressed text. |
| **WHEN** | When indexing massive, static or semi-static corpora (e.g., human genome sequences of 3.2 billion base pairs, legal repositories, compressed server access logs) where RAM constraints make Suffix Trees ($32N\text{--}64N$ bytes) and Suffix Arrays ($4N$ bytes) prohibitive, but sub-millisecond query latency across millions of patterns is mandatory. |
| **WHERE** | Flat, contiguous 32-bit or 64-bit arrays. The BWT is stored as a raw byte array or 2-bit packed bitvector (for DNA $\Sigma = \{A, C, G, T\}$). The Occurrence dictionary is partitioned into sampled blocks with hardware-accelerated 64-bit word rank calculations (`BitOperations.PopCount`), achieving zero GC allocations and 100% L1/L2 CPU cache line alignment. |
| **WHY** | Standard full-text search indexes face an intractable trade-off: fast structures (Suffix Trees) consume catastrophic memory footprints due to pointer overhead, while compact representations (raw text) require $\mathcal{O}(N)$ linear scanning. The FM-Index is a **self-index**: it replaces the original text entirely, occupies space bounded by the text's high-order empirical entropy ($k$-th order entropy $H_k$), and answers substring match queries in time proportional strictly to pattern length $|P|$, completely independent of text length $N$. |
| **HOW** | (1) Construct Suffix Array $SA$ of text $S\$$ in linear time.<br/>(2) Project BWT column $L[i] = S[(SA[i] - 1 + N) \pmod N]$.<br/>(3) Compute Count array $C[c]$ (number of characters lexicographically smaller than $c$).<br/>(4) Build Occurrence rank table $\text{Occ}(c, i)$ tracking character counts in prefixes of $L$.<br/>(5) Execute Backward Search right-to-left: initialize $[sp, ep] = [0, N-1]$, and for each character $c$ from $P[m-1]$ down to $P[0]$, update $sp' = C[c] + \text{Occ}(c, sp)$ and $ep' = C[c] + \text{Occ}(c, ep + 1) - 1$.<br/>(6) Count is $ep - sp + 1$. Locate occurrences by walking backward via the Last-First (LF) mapping until hitting a sampled $SA$ index. |

---

### 1.2 The Core Operations 5-Dimension Standard

The table below defines the formal invariants, asymptotic complexities, and hardware characteristics for all operations comprising the BWT and FM-Index ecosystem:

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **1. BWT Forward Encoding** | $L[i] = S[(SA[i] - 1 + N) \pmod N]$, representing the last column of the lexicographically sorted cyclic rotation matrix $M(S\$)$. | $\mathcal{O}(N)$ via Suffix Array | $\mathcal{O}(N)$ bytes | Sequential linear traversal over $SA$; writes directly into destination byte span; sequential L1 cache streaming prefetch. |
| **2. LF Mapping Construction** | $LF[i] = C[L[i]] + \text{rank}_{L[i]}(L, i)$ maps row $i$ in $L$ to the identical character's row in first column $F$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ ints | Single linear pass tracking running frequencies in a 256-element register array; zero memory stalls. |
| **3. Inverse BWT Decoding** | Text reconstructed right-to-left: $S[N-1] = \$$; $S[N-1-k] = L[\text{curr}]$, where $\text{curr} \leftarrow LF[\text{curr}]$. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ ints ($LF$) | Pointer chasing through $LF$ array; cache misses mitigated when $LF$ fits within L2/L3 cache bounds ($4N$ bytes). |
| **4. Count Table Initialization** | $C[c] = \sum_{a < c} \text{freq}[a]$ marks the exact starting row index of character $c$'s bucket in column $F$. | $\mathcal{O}(N + |\Sigma|)$ | $\mathcal{O}(|\Sigma|)$ ints | Fits entirely within 1 to 4 L1 cache lines (128 to 256 elements = 512 to 1024 bytes); zero heap allocation. |
| **5. Occurrence Table ($\text{Occ}$) Build** | $\text{Occ}(c, i) = \sum_{k=0}^{i-1} [L[k] == c]$ stores the exact frequency of $c$ in prefix $L[0 \dots i-1]$. | $\mathcal{O}(N \cdot |\Sigma|)$ | $\mathcal{O}(N \cdot |\Sigma|)$ or $\mathcal{O}(N)$ sampled | Packed contiguous array or blocked bitvectors; sequential writes maximize memory bus burst bandwidth. |
| **6. Backward Search Counting** | Range $[sp_k, ep_k]$ in $SA$ matches suffix $P[k \dots m-1]$; $[sp_{k-1}, ep_{k-1}]$ prepends $P[k-1]$. | $\mathcal{O}(|P|)$ | $\mathcal{O}(1)$ transient | Exact, constant-time math per pattern character; zero GC pressure; accesses two elements in $\text{Occ}$ per step. |
| **7. Sampled SA Locating** | Text index for row $r \in [sp, ep]$ is $(SA[\text{curr}] + \text{steps}) \pmod N$, where $\text{curr}$ is sampled. | $\mathcal{O}(|P| + \text{occ} \cdot S_A)$ | $\mathcal{O}(N / S_A)$ ints | Bounded LF backward walk of at most $S_A - 1$ steps; predictable memory access footprint. |
| **8. Bitvector Rank Query** | $\text{Rank}_1(B, i) = \text{PopCount}(B[0 \dots \lfloor i/64 \rfloor - 1]) + \text{PopCount}(B[\lfloor i/64 \rfloor] \ \& \ ((1 \ll (i \% 64)) - 1))$. | $\mathcal{O}(1)$ | $\mathcal{O}(N / 64)$ 64-bit words | Compiles directly to x86-64 `POPCNT` or ARM64 `CNT` instruction; single-cycle execution latency. |

---

### 1.3 Foundations: The Burrows-Wheeler Transform (BWT)

Introduced in 1994 by Michael Burrows and David Wheeler as a preprocessing transformation for data compression, the **Burrows-Wheeler Transform (BWT)** is a reversible permutation of a string.

#### Formal Definition
Let $S$ be a string of length $N-1$ over an alphabet $\Sigma$. We append a unique sentinel character $\$$ to $S$, yielding $T = S\$$, where $|T| = N$. The sentinel $\$$ satisfies the minimality axiom:

$$\forall c \in \Sigma, \quad \$ < c$$

Consider the $N \times N$ **Cyclic Rotation Matrix** $M(T)$, whose rows consist of all $N$ cyclic shifts (rotations) of $T$:

$$M(T) = \begin{bmatrix} 
T[0 \dots N-1] \\
T[1 \dots N-1] \cdot T[0] \\
T[2 \dots N-1] \cdot T[0 \dots 1] \\
\vdots \\
T[N-1] \cdot T[0 \dots N-2]
\end{bmatrix}$$

We sort all rows of $M(T)$ in strict lexicographical order, producing the sorted rotation matrix $M_{\text{sorted}}(T)$.

```
Example: T = "banana$"   (N = 7)

All Cyclic Shifts:
Shift 0: banana$
Shift 1: anana$b
Shift 2: nana$ba
Shift 3: ana$ban
Shift 4: na$bana
Shift 5: a$banan
Shift 6: $banana

Lexicographically Sorted Matrix M_sorted(T):
Row    F                              L   Original Index (SA)
-------------------------------------------------------------
0      $   b   a   n   a   n   a      a   6  (Suffix: $)
1      a   $   b   a   n   a   n      n   5  (Suffix: a$)
2      a   n   a   $   b   a   n      n   3  (Suffix: ana$)
3      a   n   a   n   a   $   b      b   1  (Suffix: anana$)
4      b   a   n   a   n   a   $      $   0  (Suffix: banana$)
5      n   a   $   b   a   n   a      a   4  (Suffix: na$)
6      n   a   n   a   $   b   a      a   2  (Suffix: nana$)
       ^                              ^
       |                              |
     First                          Last
     Column                         Column (BWT)
```

#### Definition of Columns $F$ and $L$
1. **First Column ($F$):** Column 0 of $M_{\text{sorted}}(T)$. Because all rows are sorted lexicographically, $F$ contains all characters of $T$ in non-decreasing sorted order.
2. **Last Column ($L$):** Column $N-1$ of $M_{\text{sorted}}(T)$. **The sequence of characters in $L$ is precisely the Burrows-Wheeler Transform $\text{BWT}(T)$**.

#### Connection to the Suffix Array
Because the sentinel $\$$ appears exactly once and is strictly smaller than any valid character, no cyclic rotation can have another cyclic rotation as a proper prefix without $\$$ resolving the tie. Therefore:
- The sorted order of the cyclic shifts of $T = S\$$ is **identical** to the sorted order of the suffixes of $T$!
- If $SA[i]$ denotes the starting index in $T$ of the $i$-th lexicographically smallest suffix, then row $i$ in $M_{\text{sorted}}(T)$ begins at position $SA[i]$ in $T$.
- Since row $i$ is a cyclic shift starting at $SA[i]$, the last character of this rotation is the character immediately preceding $SA[i]$ in $T$:

$$BWT[i] = L[i] = T[(SA[i] - 1 + N) \pmod N]$$

When $SA[i] = 0$, the preceding character wraps around cyclically to $T[N-1] = \$$.

#### The Context Clustering Property
Why does BWT compress text so effectively?
In natural language, source code, and genomic DNA, characters preceding identical substrings are highly correlated. For instance, in an English text containing the word `"the"`, the character preceding `"he"` is almost invariably `'t'`.
In the sorted matrix $M_{\text{sorted}}(T)$, all rows beginning with `"he"` appear consecutively in adjacent rows. Consequently, their preceding characters appear grouped together in column $L$ as long runs of `'t'`.
This transforms complex context dependencies into long runs of identical characters, drastically reducing the zeroth-order empirical entropy $H_0(L)$ and making $L$ ideal for Run-Length Encoding (RLE) and Move-To-Front (MTF) compression (the core engine of `bzip2`).

---

### 1.4 The Last-First (LF) Mapping Property & Inversion Proof

The remarkable property of the BWT is that it is completely **invertible** without storing any auxiliary matrix or suffix trees, requiring only the string $L$ and the identity of the sentinel.

```
                    THE LAST-FIRST (LF) MAPPING PRINCIPLE
                    
    Column F (Sorted)                               Column L (BWT)
    ================                                ==============
    Row 0:  $ (1st $)  <----------------------------  Row 4: $ (1st $)
    Row 1:  a (1st a)  <--------------------+-------  Row 0: a (1st a)
    Row 2:  a (2nd a)  <------------+       |   +---  Row 5: a (2nd a)
    Row 3:  a (3rd a)  <----+       |       |   | +-- Row 6: a (3rd a)
    Row 4:  b (1st b)  <--+ |       |       |   | |
    Row 5:  n (1st n)  <- | | +-----|-------+   | |   Row 3: b (1st b)
    Row 6:  n (2nd n)  <- | | | +---|-----------|-+   Row 1: n (1st n)
                          | | | |   |           |     Row 2: n (2nd n)
                          | | | |   |           |
             Relative ranks among identical characters are PRESERVED!
```

#### Theorem: The Last-First (LF) Mapping Property
> **Theorem (LF Mapping):**
> For any character $c \in \Sigma$, the $k$-th occurrence of $c$ in the last column $L$ corresponds to the exact same text position as the $k$-th occurrence of $c$ in the first column $F$.

#### Mathematical Proof of LF Mapping
Let row $r_1$ and row $r_2$ in $M_{\text{sorted}}(T)$ both end with character $c$, such that $L[r_1] = L[r_2] = c$, with $r_1 < r_2$.
1. Let row $r_1$ correspond to the cyclic shift starting at position $p_1$ in $T$. Thus $T[p_1 \dots N-1] \cdot T[0 \dots p_1-1]$ is the rotation, and its last character is $T[p_1 - 1] = c$.
2. Let row $r_2$ correspond to the cyclic shift starting at position $p_2$ in $T$. Thus its last character is $T[p_2 - 1] = c$.
3. Since $r_1 < r_2$ in $M_{\text{sorted}}(T)$, the rotation at $p_1$ is strictly lexicographically smaller than the rotation at $p_2$:
   $$\text{rot}(p_1) < \text{rot}(p_2)$$
4. Now, consider the cyclic rotations starting at position $p_1 - 1$ and $p_2 - 1$.
   The first character of $\text{rot}(p_1 - 1)$ is $T[p_1 - 1] = c$, followed by the remainder of the rotation, which is precisely $\text{rot}(p_1)$:
   $$\text{rot}(p_1 - 1) = c \cdot \text{rot}(p_1)$$
   Similarly:
   $$\text{rot}(p_2 - 1) = c \cdot \text{rot}(p_2)$$
5. Both rotations begin with the identical character $c$. When comparing two strings that share the same first character, their lexicographical order is completely determined by the remainder of the strings:
   $$\text{rot}(p_1) < \text{rot}(p_2) \implies c \cdot \text{rot}(p_1) < c \cdot \text{rot}(p_2) \implies \text{rot}(p_1 - 1) < \text{rot}(p_2 - 1)$$
6. In $M_{\text{sorted}}(T)$, all rows beginning with character $c$ appear in column $F$ as a contiguous block sorted by the suffix following $c$.
   Because $\text{rot}(p_1 - 1) < \text{rot}(p_2 - 1)$, the row corresponding to $\text{rot}(p_1 - 1)$ MUST appear earlier in $M_{\text{sorted}}(T)$ than the row corresponding to $\text{rot}(p_2 - 1)$.
7. Therefore, the relative order of identical characters in $L$ is strictly preserved in $F$. If $L[r_1]$ is the $k$-th occurrence of $c$ in $L$, then $\text{rot}(p_1 - 1)$ is the $k$-th occurrence of $c$ in $F$. $\blacksquare$

---

### 1.5 The Inverse BWT Algorithm: Reconstructing Text in $\mathcal{O}(N)$ Time

Because column $L$ contains the predecessor character of each row's suffix in $F$, and the LF mapping tells us exactly which row in $F$ corresponds to any character in $L$, we can reconstruct the entire original text $T$ from right to left in strictly $N$ pointer jumps.

#### LF-Mapping Function Formulation
To compute $LF[i]$ for any row $i$:
1. Let $c = L[i]$.
2. Compute $C[c]$, the total number of characters in $T$ strictly smaller than $c$. In column $F$, character $c$'s contiguous block starts at row index $C[c]$.
3. Compute $\text{rank}_c(L, i)$, the number of occurrences of character $c$ in prefix $L[0 \dots i-1]$:
   $$LF[i] = C[L[i]] + \text{rank}_{L[i]}(L, i)$$

#### The Linear Decoding Procedure
1. Compute the character frequency histogram of $L$ to construct the Count table $C[c]$.
2. Perform a single forward pass over $L$ to compute $LF[i]$ for all $0 \le i < N$.
3. Find the row index of the sentinel $\$$ in $F$. Since $\$$ is the smallest character, its bucket in $F$ starts at index $C['\$'] = 0$.
4. Start at $\text{curr} = 0$.
   - The character preceding $\$$ in the text is $L[\text{curr}]$.
   - Jump backward: $\text{curr} \leftarrow LF[\text{curr}]$.
   - Repeat $N-1$ times to emit the characters of $S$ from right to left.
5. Total time: $\mathcal{O}(N)$ linear time. Total auxiliary space: $\mathcal{O}(N)$ integers for the $LF$ array.

---

### 1.6 The FM-Index (Ferragina & Manzini, 2000)

In 2000, Paolo Ferragina and Giovanni Manzini made a seminal discovery: the BWT and LF mapping can be combined with concise rank data structures to build a **compressed full-text search index** (the FM-Index).

The FM-Index answers substring queries without ever decompressing the text, using two core tables:
1. **Count Array $C[c]$:** For each character $c \in \Sigma$, $C[c]$ stores the count of characters in $T$ that are lexicographically strictly smaller than $c$. (Size: $|\Sigma|$ integers).
2. **Occurrence Table $\text{Occ}(c, i)$:** For each character $c \in \Sigma$ and row index $i \in [0, N]$, $\text{Occ}(c, i)$ stores the number of occurrences of $c$ in the prefix $L[0 \dots i-1]$. Note that $\text{Occ}(c, 0) = 0$.

```
Text: T = "banana$"   (N = 7)
BWT:  L = "annb$aa"

Count Table C:
C['$'] = 0
C['a'] = 1   (1 '$' < 'a')
C['b'] = 4   (1 '$' + 3 'a's < 'b')
C['n'] = 5   (1 '$' + 3 'a's + 1 'b' < 'n')

Occurrence Table Occ(c, i) across prefix lengths i = 0 to 7:
i:            0   1   2   3   4   5   6   7
L[i-1]:       -   a   n   n   b   $   a   a
--------------------------------------------
Occ('$', i):  0   0   0   0   0   1   1   1
Occ('a', i):  0   1   1   1   1   1   2   3
Occ('b', i):  0   0   0   0   1   1   1   1
Occ('n', i):  0   0   1   2   2   2   2   2
```

#### Backward Search: Why Right-to-Left?
In a standard Suffix Array, searching for a pattern $P$ is typically done left-to-right via binary search over prefixes.
In the FM-Index, searching is executed **backward** (from $P[m-1]$ down to $P[0]$).
**Why?**
- In $M_{\text{sorted}}(T)$, rows are sorted by their suffixes in column $F$.
- Column $L$ contains the character that immediately **precedes** each suffix in $F$.
- Therefore, when we have the range of rows matching suffix $P[i+1 \dots m-1]$, inspecting column $L$ tells us which of those suffixes are preceded by $P[i]$!
- The LF mapping then projects those predecessors into their corresponding rows in $F$, yielding the new sorted range matching $P[i \dots m-1]$.
- Backward search prepends characters one at a time using LF mapping!

#### Backward Search Mathematical Invariants
Let $P[0 \dots m-1]$ be the query pattern.
1. **Base Case:** For the empty pattern suffix, all rows in $M_{\text{sorted}}(T)$ are candidates:
   $$sp_m = 0, \quad ep_m = N - 1$$
2. **Inductive Step:** Given the matching row range $[sp_{i+1}, ep_{i+1}]$ for pattern suffix $P[i+1 \dots m-1]$:
   To prepend character $c = P[i]$, we locate all occurrences of $c$ in column $L$ within the interval $[sp_{i+1}, ep_{i+1}]$.
   - The number of occurrences of $c$ in $L$ before index $sp_{i+1}$ is $\text{Occ}(c, sp_{i+1})$.
   - The total number of occurrences of $c$ in $L$ up to index $ep_{i+1}$ is $\text{Occ}(c, ep_{i+1} + 1)$.
   - By the LF mapping property, these occurrences map to a contiguous range in $F$ inside character $c$'s bucket:
   $$sp_i = C[c] + \text{Occ}(c, sp_{i+1})$$
   $$ep_i = C[c] + \text{Occ}(c, ep_{i+1} + 1) - 1$$
3. **Termination:** If at any step $sp_i > ep_i$, the pattern does not occur in $T$. The search terminates immediately with count 0.
4. **Pattern Count:** When all $m$ characters have been matched, the total number of exact occurrences in $T$ is:
   $$\text{Count}(P) = ep_0 - sp_0 + 1$$
   **Total time: strictly $\mathcal{O}(|P|)$ operations**, completely independent of the text size $N$!

```
BACKWARD SEARCH TRACE: Pattern P = "ana" on Text "banana$"
----------------------------------------------------------
Initialization:
  Range [sp, ep] = [0, 6]  (Matches "")

Step 1: Prepend P[2] = 'a'
  sp = C['a'] + Occ('a', 0)     = 1 + 0 = 1
  ep = C['a'] + Occ('a', 6 + 1) - 1 = 1 + 3 - 1 = 3
  Range [sp, ep] = [1, 3]  (Matches "a")

Step 2: Prepend P[1] = 'n'
  sp = C['n'] + Occ('n', 1)     = 5 + 0 = 5
  ep = C['n'] + Occ('n', 3 + 1) - 1 = 5 + 2 - 1 = 6
  Range [sp, ep] = [5, 6]  (Matches "na")

Step 3: Prepend P[0] = 'a'
  sp = C['a'] + Occ('a', 5)     = 1 + 1 = 2
  ep = C['a'] + Occ('a', 6 + 1) - 1 = 1 + 3 - 1 = 3
  Range [sp, ep] = [2, 3]  (Matches "ana")

Result: Count = 3 - 2 + 1 = 2 occurrences!
```

#### Locating Occurrences via Sampled Suffix Array
Knowing that $P$ occurs 2 times in range $[2, 3]$ tells us how many matches exist, but where are they in the text?
If we stored the entire Suffix Array $SA$, we would simply read $SA[2]$ and $SA[3]$. But storing $SA$ requires $4N$ bytes, defeating the compression goal.
The FM-Index solves this via **Suffix Array Sampling**:
1. We choose a sampling factor $S_A$ (e.g., $S_A = 16$ or $32$).
2. We only store $SA[r]$ if the original text position satisfies:
   $$SA[r] \equiv 0 \pmod{S_A}$$
   This requires storing only $\approx N / S_A$ integers in a sparse lookup table or flat array!
3. To locate any row $r \in [sp, ep]$:
   - If row $r$ is sampled, its text position $pos$ is known immediately.
   - If row $r$ is NOT sampled, we apply the LF mapping:
     $$r \leftarrow LF[r] = C[L[r]] + \text{Occ}(L[r], r)$$
     Each LF step moves exactly 1 character backward in the original text ($pos - 1 \pmod N$).
   - We repeat this walk, tracking $\text{steps}$, until we hit a sampled row with known position $pos_{\text{sampled}}$.
   - The original text position is:
     $$pos_{\text{actual}} = (pos_{\text{sampled}} + \text{steps}) \pmod N$$
4. **Bounded Walk Guarantee:** Because every $S_A$-th text position is sampled, walking backward character by character is mathematically guaranteed to encounter a sampled text position in at most $S_A - 1$ steps!
   Time to locate each occurrence: $\mathcal{O}(S_A)$.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, self-contained, and production-level C# (.NET 8+) implementation of `FmIndexSearchEngine`. It includes an optimized Suffix Array builder, BWT encoder, linear inverse BWT decoder, flat packed Occurrence table, and zero-allocation span-based backward search query engines.

```csharp
using System;
using System.Buffers;
using System.Collections.Generic;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Text;

namespace AdvancedStringAlgorithms.FMIndex
{
    /// <summary>
    /// Represents a high-performance, memory-compact Ferragina-Manzini (FM) Index
    /// providing O(|P|) pattern counting and sampled O(S_A) occurrence locating
    /// over arbitrary ASCII text corpora.
    /// </summary>
    public sealed class FmIndexSearchEngine
    {
        private const int AlphabetSize = 128;
        private readonly int _length;
        private readonly char _sentinel;
        private readonly int _samplingRate;
        private readonly char[] _bwt;
        private readonly int[] _c;
        private readonly int[] _occ; // Flattened column-major: [c * (length + 1) + row]
        private readonly int[] _sampledSa;
        private readonly bool[] _isSampled;

        /// <summary>
        /// Gets the total length of the indexed text (including sentinel).
        /// </summary>
        public int Length => _length;

        /// <summary>
        /// Gets the sentinel character used for indexing.
        /// </summary>
        public char Sentinel => _sentinel;

        /// <summary>
        /// Gets the Burrows-Wheeler Transform as a read-only span of characters.
        /// </summary>
        public ReadOnlySpan<char> BwtSpan => _bwt.AsSpan();

        /// <summary>
        /// Initializes a new instance of the <see cref="FmIndexSearchEngine"/> class.
        /// </summary>
        /// <param name="text">The raw text corpus to index.</param>
        /// <param name="samplingRate">The suffix array sampling rate (default = 4).</param>
        /// <param name="sentinel">The lexicographically minimal sentinel character (default = '$').</param>
        /// <exception cref="ArgumentException">Thrown when text contains characters outside ASCII 0..127 or invalid sentinel.</exception>
        public FmIndexSearchEngine(ReadOnlySpan<char> text, int samplingRate = 4, char sentinel = '$')
        {
            if (samplingRate < 1)
            {
                throw new ArgumentOutOfRangeException(nameof(samplingRate), "Sampling rate must be >= 1.");
            }

            _sentinel = sentinel;
            _samplingRate = samplingRate;

            // Prepare text with sentinel appended if not already present
            string preparedText;
            if (text.Length > 0 && text[^1] == sentinel)
            {
                preparedText = text.ToString();
            }
            else
            {
                preparedText = string.Concat(text, sentinel);
            }

            _length = preparedText.Length;

            // Validate alphabet bounds
            for (int i = 0; i < _length; i++)
            {
                if (preparedText[i] >= AlphabetSize)
                {
                    throw new ArgumentException($"Character '{preparedText[i]}' at index {i} exceeds supported ASCII alphabet size (128).");
                }
            }

            // 1. Construct Suffix Array in O(N log N) deterministic time
            int[] sa = FastSuffixArray.BuildSuffixArray(preparedText);

            // 2. Project BWT: L[i] = T[(SA[i] - 1 + N) % N]
            _bwt = new char[_length];
            int[] charCounts = new int[AlphabetSize];

            for (int i = 0; i < _length; i++)
            {
                int prevPos = (sa[i] - 1 + _length) % _length;
                char ch = preparedText[prevPos];
                _bwt[i] = ch;
                charCounts[ch]++;
            }

            // 3. Construct Count Array C[c] = total characters strictly smaller than c
            _c = new int[AlphabetSize];
            int runningSum = 0;
            for (int c = 0; c < AlphabetSize; c++)
            {
                _c[c] = runningSum;
                runningSum += charCounts[c];
            }

            // 4. Construct Packed Flattened Occurrence Table Occ[c, row]
            // Storage layout: column-major per character [_occ[c * (_length + 1) + row]]
            // Provides perfect L1 streaming locality when evaluating a specific character c.
            _occ = new int[AlphabetSize * (_length + 1)];
            for (int c = 0; c < AlphabetSize; c++)
            {
                int baseOffset = c * (_length + 1);
                int count = 0;
                for (int row = 0; row < _length; row++)
                {
                    if (_bwt[row] == c)
                    {
                        count++;
                    }
                    _occ[baseOffset + row + 1] = count;
                }
            }

            // 5. Construct Sampled Suffix Array based on text position % samplingRate == 0
            _sampledSa = new int[_length];
            _isSampled = new bool[_length];

            for (int row = 0; row < _length; row++)
            {
                int pos = sa[row];
                if (pos % _samplingRate == 0)
                {
                    _isSampled[row] = true;
                    _sampledSa[row] = pos;
                }
            }
        }

        /// <summary>
        /// Computes the forward Burrows-Wheeler Transform of the given text string.
        /// Automatically appends the sentinel character if missing.
        /// </summary>
        /// <param name="text">The input text to transform.</param>
        /// <param name="sentinel">The sentinel character to append.</param>
        /// <returns>The BWT transformed string.</returns>
        public static string Transform(ReadOnlySpan<char> text, char sentinel = '$')
        {
            if (text.IsEmpty) return string.Empty;

            string input = text.EndsWith(sentinel) ? text.ToString() : string.Concat(text, sentinel);
            int n = input.Length;
            int[] sa = FastSuffixArray.BuildSuffixArray(input);

            char[] bwt = new char[n];
            for (int i = 0; i < n; i++)
            {
                int prev = (sa[i] - 1 + n) % n;
                bwt[i] = input[prev];
            }

            return new string(bwt);
        }

        /// <summary>
        /// Inverts the Burrows-Wheeler Transform back into the original text in strictly O(N) linear time
        /// using the Last-First (LF) mapping without storing full rotation matrices.
        /// </summary>
        /// <param name="bwt">The BWT string to invert.</param>
        /// <param name="sentinel">The sentinel character marking text termination.</param>
        /// <returns>The original decoded text string.</returns>
        public static string InverseTransform(ReadOnlySpan<char> bwt, char sentinel = '$')
        {
            if (bwt.IsEmpty) return string.Empty;

            int n = bwt.Length;

            // 1. Compute character frequency histogram
            int[] counts = new int[AlphabetSize];
            for (int i = 0; i < n; i++)
            {
                char ch = bwt[i];
                if (ch < AlphabetSize)
                {
                    counts[ch]++;
                }
            }

            // 2. Compute Count table C
            int[] cTable = new int[AlphabetSize];
            int total = 0;
            for (int c = 0; c < AlphabetSize; c++)
            {
                cTable[c] = total;
                total += counts[c];
            }

            // 3. Build LF mapping array: LF[i] = C[L[i]] + rank_L[i](L, i)
            int[] charSeen = new int[AlphabetSize];
            int[] lf = ArrayPool<int>.Shared.Rent(n);

            try
            {
                for (int i = 0; i < n; i++)
                {
                    char ch = bwt[i];
                    lf[i] = cTable[ch] + charSeen[ch];
                    charSeen[ch]++;
                }

                // 4. Reconstruct text backward starting from row of sentinel in F (which is row 0)
                char[] reconstructed = new char[n];
                reconstructed[n - 1] = sentinel;

                int curr = cTable[sentinel];
                for (int i = n - 2; i >= 0; i--)
                {
                    reconstructed[i] = bwt[curr];
                    curr = lf[curr];
                }

                return new string(reconstructed);
            }
            finally
            {
                ArrayPool<int>.Shared.Return(lf);
            }
        }

        /// <summary>
        /// Returns the number of occurrences of character c in prefix BWT[0 .. row - 1].
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetOcc(int c, int row)
        {
            if (row <= 0) return 0;
            if (row > _length) row = _length;
            return _occ[c * (_length + 1) + row];
        }

        /// <summary>
        /// Computes the contiguous Suffix Array interval [sp, ep] matching the pattern.
        /// Operates with zero heap allocations on the hot path.
        /// </summary>
        /// <param name="pattern">The search pattern to query.</param>
        /// <returns>A tuple (Start, End) of the inclusive index range, or (-1, -1) if not found.</returns>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public (int Start, int End) GetSuffixRange(ReadOnlySpan<char> pattern)
        {
            if (pattern.IsEmpty)
            {
                return (0, _length - 1);
            }

            int sp = 0;
            int ep = _length - 1;

            // Backward search from right to left
            for (int i = pattern.Length - 1; i >= 0; i--)
            {
                char ch = pattern[i];
                if (ch >= AlphabetSize)
                {
                    return (-1, -1);
                }

                int c = (int)ch;
                sp = _c[c] + GetOcc(c, sp);
                ep = _c[c] + GetOcc(c, ep + 1) - 1;

                if (sp > ep)
                {
                    return (-1, -1);
                }
            }

            return (sp, ep);
        }

        /// <summary>
        /// Counts the exact number of occurrences of the specified pattern in O(|P|) time.
        /// Zero heap allocation query engine.
        /// </summary>
        /// <param name="pattern">The pattern string to count.</param>
        /// <returns>The total frequency of pattern occurrences in the corpus.</returns>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public int CountOccurrences(ReadOnlySpan<char> pattern)
        {
            if (pattern.IsEmpty) return _length;

            var (sp, ep) = GetSuffixRange(pattern);
            if (sp < 0 || sp > ep) return 0;

            return ep - sp + 1;
        }

        /// <summary>
        /// Locates all starting text indices of the pattern occurrences into a caller-supplied destination span.
        /// Avoids heap allocations when destination span has sufficient capacity.
        /// </summary>
        /// <param name="pattern">The pattern string to locate.</param>
        /// <param name="destination">The destination span to receive text indices.</param>
        /// <returns>The number of occurrences located and written into destination.</returns>
        public int LocateOccurrences(ReadOnlySpan<char> pattern, Span<int> destination)
        {
            var (sp, ep) = GetSuffixRange(pattern);
            if (sp < 0 || sp > ep) return 0;

            int matchCount = ep - sp + 1;
            if (destination.Length < matchCount)
            {
                throw new ArgumentException($"Destination span too small. Required: {matchCount}, Available: {destination.Length}");
            }

            int written = 0;
            for (int row = sp; row <= ep; row++)
            {
                int curr = row;
                int steps = 0;

                // Walk backward via LF mapping until hitting a sampled Suffix Array index
                while (!_isSampled[curr])
                {
                    char ch = _bwt[curr];
                    int c = (int)ch;
                    curr = _c[c] + GetOcc(c, curr);
                    steps++;
                }

                int originalPos = (_sampledSa[curr] + steps) % _length;
                destination[written++] = originalPos;
            }

            return written;
        }

        /// <summary>
        /// Convenience heap-allocating overload that locates all pattern occurrences and returns an array.
        /// </summary>
        /// <param name="pattern">The pattern string to locate.</param>
        /// <returns>An array containing all zero-based starting text indices.</returns>
        public int[] LocateOccurrences(ReadOnlySpan<char> pattern)
        {
            int count = CountOccurrences(pattern);
            if (count == 0) return Array.Empty<int>();

            int[] result = new int[count];
            LocateOccurrences(pattern, result.AsSpan());
            Array.Sort(result);
            return result;
        }
    }

    /// <summary>
    /// Self-contained deterministic Suffix Array constructor utilizing Prefix Doubling with Radix/Counting Sort.
    /// Operates in O(N log N) time and minimal transient heap memory.
    /// </summary>
    internal static class FastSuffixArray
    {
        public static int[] BuildSuffixArray(string text)
        {
            int n = text.Length;
            int[] sa = new int[n];
            int[] rank = new int[n];
            int[] tmpRank = new int[n];

            for (int i = 0; i < n; i++)
            {
                sa[i] = i;
                rank[i] = text[i];
            }

            int[] count = ArrayPool<int>.Shared.Rent(Math.Max(n, 256) + 1);
            int[] tmpSa = ArrayPool<int>.Shared.Rent(n);

            try
            {
                for (int k = 1; k < n; k <<= 1)
                {
                    // Counting sort by second key: rank[i + k]
                    int maxRank = 0;
                    for (int i = 0; i < n; i++)
                    {
                        if (rank[i] > maxRank) maxRank = rank[i];
                    }

                    int countLimit = Math.Max(maxRank + 1, n);
                    Array.Clear(count, 0, countLimit + 1);

                    for (int i = 0; i < n; i++)
                    {
                        int secondKey = (i + k < n) ? rank[i + k] + 1 : 0;
                        count[secondKey]++;
                    }

                    for (int i = 1; i <= countLimit; i++)
                    {
                        count[i] += count[i - 1];
                    }

                    for (int i = n - 1; i >= 0; i--)
                    {
                        int secondKey = (sa[i] + k < n) ? rank[sa[i] + k] + 1 : 0;
                        tmpSa[--count[secondKey]] = sa[i];
                    }

                    // Counting sort by first key: rank[i]
                    Array.Clear(count, 0, countLimit + 1);

                    for (int i = 0; i < n; i++)
                    {
                        int firstKey = rank[tmpSa[i]];
                        count[firstKey]++;
                    }

                    for (int i = 1; i <= countLimit; i++)
                    {
                        count[i] += count[i - 1];
                    }

                    for (int i = n - 1; i >= 0; i--)
                    {
                        int firstKey = rank[tmpSa[i]];
                        sa[--count[firstKey]] = tmpSa[i];
                    }

                    // Reassign ranks
                    tmpRank[sa[0]] = 0;
                    for (int i = 1; i < n; i++)
                    {
                        int prev = sa[i - 1];
                        int curr = sa[i];

                        int prevK = (prev + k < n) ? rank[prev + k] : -1;
                        int currK = (curr + k < n) ? rank[curr + k] : -1;

                        bool isDifferent = (rank[curr] != rank[prev]) || (currK != prevK);
                        tmpRank[curr] = tmpRank[prev] + (isDifferent ? 1 : 0);
                    }

                    Array.Copy(tmpRank, rank, n);

                    // If all ranks are distinct, suffix array is completely sorted
                    if (rank[sa[n - 1]] == n - 1)
                    {
                        break;
                    }
                }

                return sa;
            }
            finally
            {
                ArrayPool<int>.Shared.Return(count);
                ArrayPool<int>.Shared.Return(tmpSa);
            }
        }
    }

    /// <summary>
    /// Self-validating test harness validating round-trip inversion, backward search counting,
    /// and sampled occurrence locating under comprehensive stress cases.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("       BURROWS-WHEELER TRANSFORM (BWT) & FM-INDEX TEST SUITE");
            Console.WriteLine("================================================================================");

            TestBwtRoundTrip();
            TestBackwardSearchCountAndLocate();
            TestRepetitiveAndEdgeCases();
            TestGenomicStressSequence();

            Console.WriteLine("\n[PASS] ALL PRODUCTION-LEVEL FM-INDEX SUITE VERIFICATIONS COMPLETED SUCCESSFULLY!");
        }

        private static void TestBwtRoundTrip()
        {
            Console.Write("--> Running BWT Inversion Round-Trip Verification... ");

            string[] testStrings = {
                "banana$",
                "panamabanana$",
                "mississippi$",
                "abracadabra$",
                "the quick brown fox jumps over the lazy dog$",
                "GATTACA$",
                "a$",
                "aaaaaa$",
                "ababababab$"
            };

            foreach (string s in testStrings)
            {
                string bwt = FmIndexSearchEngine.Transform(s);
                string recovered = FmIndexSearchEngine.InverseTransform(bwt);
                Debug.Assert(s == recovered, $"BWT inversion failure for '{s}': recovered '{recovered}'");
            }

            Console.WriteLine("PASSED.");
        }

        private static void TestBackwardSearchCountAndLocate()
        {
            Console.Write("--> Running Backward Search Count & Locate Invariant Verification... ");

            string corpus = "panamabanana$";
            var fm = new FmIndexSearchEngine(corpus, samplingRate: 3);

            // Test all possible substrings
            for (int len = 1; len <= corpus.Length; len++)
            {
                for (int start = 0; start <= corpus.Length - len; start++)
                {
                    string sub = corpus.Substring(start, len);

                    // Naive verification
                    int expectedCount = 0;
                    List<int> expectedLocs = new List<int>();
                    int searchIdx = 0;
                    while ((searchIdx = corpus.IndexOf(sub, searchIdx, StringComparison.Ordinal)) != -1)
                    {
                        expectedCount++;
                        expectedLocs.Add(searchIdx);
                        searchIdx++;
                    }

                    int actualCount = fm.CountOccurrences(sub);
                    Debug.Assert(expectedCount == actualCount,
                        $"Count mismatch for '{sub}' in '{corpus}': Expected {expectedCount}, Got {actualCount}");

                    int[] actualLocs = fm.LocateOccurrences(sub);
                    Debug.Assert(expectedLocs.Count == actualLocs.Length,
                        $"Locate count mismatch for '{sub}': Expected {expectedLocs.Count}, Got {actualLocs.Length}");

                    for (int i = 0; i < expectedLocs.Count; i++)
                    {
                        Debug.Assert(expectedLocs[i] == actualLocs[i],
                            $"Locate index mismatch for '{sub}' at match #{i}: Expected {expectedLocs[i]}, Got {actualLocs[i]}");
                    }
                }
            }

            Console.WriteLine("PASSED.");
        }

        private static void TestRepetitiveAndEdgeCases()
        {
            Console.Write("--> Running Boundary and Repetitive Edge-Case Tests... ");

            string rep = "aaaaaaaaaa$";
            var fmRep = new FmIndexSearchEngine(rep, samplingRate: 2);

            Debug.Assert(fmRep.CountOccurrences("a") == 10);
            Debug.Assert(fmRep.CountOccurrences("aa") == 9);
            Debug.Assert(fmRep.CountOccurrences("aaaaa") == 6);
            Debug.Assert(fmRep.CountOccurrences("aaaaaaaaaa") == 1);
            Debug.Assert(fmRep.CountOccurrences("b") == 0);
            Debug.Assert(fmRep.CountOccurrences("aaaaaaaaaaa") == 0);

            // Empty pattern matches full length
            Debug.Assert(fmRep.CountOccurrences("") == rep.Length);

            // Single character text
            string single = "x$";
            var fmSingle = new FmIndexSearchEngine(single, samplingRate: 1);
            Debug.Assert(fmSingle.CountOccurrences("x") == 1);
            Debug.Assert(fmSingle.CountOccurrences("$") == 1);
            Debug.Assert(fmSingle.CountOccurrences("y") == 0);

            Console.WriteLine("PASSED.");
        }

        private static void TestGenomicStressSequence()
        {
            Console.Write("--> Running DNA Genomic Sequence Stress Verification... ");

            // Synthetic genomic string with high repetition
            string dna = "ACGTACGTGACGTACGTACGTTTGACGTACGTACGT$";
            var fm = new FmIndexSearchEngine(dna, samplingRate: 4);

            string[] queries = { "ACGT", "CGTA", "TTTG", "GGGG", "A", "T", "G", "C", "ACGTACGT" };

            foreach (var q in queries)
            {
                int naiveCount = 0;
                List<int> naivePositions = new List<int>();
                int idx = 0;
                while ((idx = dna.IndexOf(q, idx, StringComparison.Ordinal)) != -1)
                {
                    naiveCount++;
                    naivePositions.Add(idx);
                    idx++;
                }

                int fmCount = fm.CountOccurrences(q);
                int[] fmPositions = fm.LocateOccurrences(q);

                Debug.Assert(naiveCount == fmCount, $"Genomic count failed for '{q}'");
                Debug.Assert(naivePositions.Count == fmPositions.Length, $"Genomic locate count failed for '{q}'");
                for (int i = 0; i < naivePositions.Count; i++)
                {
                    Debug.Assert(naivePositions[i] == fmPositions[i], $"Genomic locate mismatch for '{q}'");
                }
            }

            Console.WriteLine("PASSED.");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Formal Mathematical Proofs

#### Theorem 1: Invertibility and Bijectivity of the BWT
The Burrows-Wheeler Transform is a lossless, reversible bijection from strings of length $N$ to strings of length $N$.

*Proof:*
1. **Surjectivity and Sized Preservation:** Since $M(T)$ is an $N \times N$ matrix, column $L$ contains exactly $N$ characters, all drawn from the multiset of characters in $T$.
2. **Injectivity:** To prove injectivity, we show that no two distinct strings $T_1$ and $T_2$ can produce the same transformed string $L = \text{BWT}(T_1) = \text{BWT}(T_2)$.
   - Column $F$ is uniquely determined by sorting the multiset of characters in $L$.
   - The Count table $C[c]$ is uniquely derived from $F$.
   - The Occurrence counts $\text{Occ}(c, i)$ are directly computed by prefix counting on $L$.
   - The LF mapping $LF[i] = C[L[i]] + \text{Occ}(L[i], i)$ is a deterministic permutation on $\{0, 1, \dots, N-1\}$.
   - Because $T$ ends with a unique minimal sentinel $\$$, exactly one row in $F$ begins with $\$$, which is row 0.
   - The predecessor character of $\$$ in the text is uniquely given by $L[0]$.
   - By induction, the character preceding $T[N-1-k]$ is uniquely given by $L[LF^k(0)]$.
   - Since every character position in $T$ is recovered deterministically in reverse, $T$ is uniquely reconstructed from $L$.
   - Therefore, BWT is an injective mapping, and since domain and codomain sizes are identical, it is a true bijection. $\blacksquare$

#### Theorem 2: Backward Search Correctness Invariant
Let $P[0 \dots m-1]$ be a pattern. Let $[sp_k, ep_k]$ denote the contiguous range of rows in $M_{\text{sorted}}(T)$ whose suffixes have $P[k \dots m-1]$ as a prefix.
Then the interval updated via:
$$sp_{k-1} = C[P[k-1]] + \text{Occ}(P[k-1], sp_k)$$
$$ep_{k-1} = C[P[k-1]] + \text{Occ}(P[k-1], ep_k + 1) - 1$$
is precisely the contiguous range of rows whose suffixes have $P[k-1 \dots m-1]$ as a prefix.

*Proof:*
1. In $M_{\text{sorted}}(T)$, any row whose suffix begins with $P[k-1 \dots m-1]$ must:
   - Begin with character $c = P[k-1]$ in column $F$.
   - Be immediately followed by a suffix beginning with $P[k \dots m-1]$.
2. In the cyclic shifts, moving 1 character to the right corresponds to moving from column $F$ to the remainder of the rotation. Inversely, prepending character $c$ to a rotation that starts with $P[k \dots m-1]$ corresponds to taking a row $r \in [sp_k, ep_k]$ that has $L[r] = c$ and cyclically shifting it right by 1 character.
3. By the LF mapping theorem, if row $r$ ends with $c$, then shifting right by 1 produces a row in $M_{\text{sorted}}(T)$ whose first character is $c$, located at row index:
   $$LF[r] = C[c] + \text{rank}_c(L, r) = C[c] + \text{Occ}(c, r)$$
4. Because rows in $[sp_k, ep_k]$ are lexicographically sorted by their suffixes, their right-shifts by $c$ retain this exact relative lexicographical order.
5. The first occurrence of $c$ in $L[sp_k \dots ep_k]$ occurs at some index $r_{\text{first}} \ge sp_k$. The number of occurrences of $c$ before $sp_k$ in $L$ is $\text{Occ}(c, sp_k)$.
   Thus, its 0-indexed destination in character $c$'s bucket in $F$ is:
   $$sp_{k-1} = C[c] + \text{Occ}(c, sp_k)$$
6. Similarly, the total occurrences of $c$ up to $ep_k$ is $\text{Occ}(c, ep_k + 1)$. The last occurrence of $c$ within $[sp_k, ep_k]$ maps to:
   $$ep_{k-1} = C[c] + \text{Occ}(c, ep_k + 1) - 1$$
7. If $sp_{k-1} > ep_{k-1}$, no row in $[sp_k, ep_k]$ had $L[r] = c$, meaning $P[k-1 \dots m-1]$ does not appear as a substring in $T$.
   Thus, the invariant holds inductively for all $k$ from $m$ down to 0. $\blacksquare$

---

### 3.2 Asymptotic Complexity Analysis

| Phase / Operation | Time Complexity | Working Space Complexity | Asymptotic Derivation |
| :--- | :--- | :--- | :--- |
| **Suffix Array Construction** | $\mathcal{O}(N)$ (SA-IS) or $\mathcal{O}(N \log N)$ (Prefix Doubling) | $4N$ bytes | SA-IS reduces LMS substrings geometrically: $T(N) = T(N/2) + \mathcal{O}(N) = \mathcal{O}(N)$. Prefix doubling: $\log N$ sorting passes. |
| **BWT Projection** | $\mathcal{O}(N)$ | $N$ bytes | Single linear loop: $L[i] = T[(SA[i] - 1 + N) \pmod N]$. |
| **Count Array $C$ Construction** | $\mathcal{O}(N + |\Sigma|)$ | $|\Sigma|$ ints | Single frequency accumulation pass over $L$. |
| **Occurrence Table Build** | $\mathcal{O}(N \cdot |\Sigma|)$ (flat) or $\mathcal{O}(N)$ (compressed) | $N \cdot |\Sigma| \cdot 4$ bytes (flat) | Prefix sum matrix over alphabet. With bit-vectors: $\mathcal{O}(N \log |\Sigma|)$ bits. |
| **Backward Search Count** | $\mathcal{O}(|P|)$ | $\mathcal{O}(1)$ transient | Exactly $2 \cdot |P|$ lookups into $C$ and $\text{Occ}$; strictly independent of $N$. |
| **Backward Search Locate** | $\mathcal{O}(|P| + \text{occ} \cdot S_A)$ | $\mathcal{O}(1)$ transient | Bounded LF walk of at most $S_A - 1$ steps per occurrence match. |
| **Inverse BWT Decoding** | $\mathcal{O}(N)$ | $4N$ bytes ($LF$ array) | $N$ sequential pointer chases through $LF$ array. |

---

### 3.3 Hardware Sympathy & Cache Mechanics

#### 1. Flat Cache-Line Layout vs. Pointer Chasing
Consider searching a pattern of length $M = 20$ in a text of $N = 10^7$ characters:
- **Suffix Tree / Suffix Automaton:** Matching requires traversing 20 nodes. Each node is a distinct heap allocation. Dereferencing node pointers causes up to 20 random DRAM access stalls ($\sim 60\text{--}100\text{ ns}$ each). Total latency: $\sim 1500\text{ ns}$.
- **FM-Index Flat Array:** The Count array $C$ (128 integers = 512 bytes) permanently resides in the CPU L1 data cache (32 KB capacity). At each step, two values from $\text{Occ}(c, \cdot)$ are read. By storing $\text{Occ}$ in column-major layout per character (`_occ[c * (N + 1) + row]`), queries for a specific character $c$ access the exact same contiguous virtual memory buffer, keeping hot cache lines in L2/L3 cache.

#### 2. Vectorized Bitvector Rank with Hardware POPCOUNT
In compressed enterprise implementations (e.g., Bowtie), the Occurrence table is stored as bitvectors.
To find $\text{Occ}(c, i)$, instead of storing a full 32-bit integer per character per row:
- The bitvector $B_c$ stores a 1 if $L[k] == c$, else 0.
- Super-blocks store full counts every 512 bits (64 bytes = 1 cache line).
- Intra-block rank is computed by loading the 64-bit word, masking irrelevant bits, and invoking `BitOperations.PopCount`:
```csharp
[MethodImpl(MethodImplOptions.AggressiveInlining)]
public static int Rank64(ulong word, int indexInWord)
{
    // indexInWord in 0..63
    ulong mask = (1UL << indexInWord) - 1UL;
    return BitOperations.PopCount(word & mask);
}
```
On x86-64 CPUs, `BitOperations.PopCount` emits the native hardware instruction:
```assembly
popcnt rax, rdx
```
This instruction executes in **1 CPU clock cycle** with a reciprocal throughput of **0.5 cycles** on modern Intel/AMD architectures, completely eliminating memory lookup latency!

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Detailed Walkthrough: Forward BWT & LF-Mapping on "banana$"

Let text $T = \text{"banana\$"}$, with length $N = 7$.

#### Step 1: All Cyclic Rotations
```
Index 0: banana$
Index 1: anana$b
Index 2: nana$ba
Index 3: ana$ban
Index 4: na$bana
Index 5: a$banan
Index 6: $banana
```

#### Step 2: Lexicographically Sorted Rotation Matrix $M_{\text{sorted}}(T)$
```
Row    F                              L   Suffix Array (SA)   Suffix
---------------------------------------------------------------------
0      $   b   a   n   a   n   a      a   6                   $
1      a   $   b   a   n   a   n      n   5                   a$
2      a   n   a   $   b   a   n      n   3                   ana$
3      a   n   a   n   a   $   b      b   1                   anana$
4      b   a   n   a   n   a   $      $   0                   banana$
5      n   a   $   b   a   n   a      a   4                   na$
6      n   a   n   a   $   b   a      a   2                   nana$
```

From column $L$, we obtain:
$$\text{BWT}(T) = \text{"annb\$aa"}$$

#### Step 3: Count Array $C$ Construction
Characters in $T$: `$` (count 1), `'a'` (count 3), `'b'` (count 1), `'n'` (count 2).
- $C['\$'] = 0$
- $C['a'] = 1$
- $C['b'] = 1 + 3 = 4$
- $C['n'] = 1 + 3 + 1 = 5$

#### Step 4: Full LF Mapping Table
For each row $i$:
$$LF[i] = C[L[i]] + \text{rank}_{L[i]}(L, i)$$

| Row $i$ | $F[i]$ | $L[i]$ | $\text{rank}_{L[i]}(L, i)$ in $L$ | $C[L[i]]$ | $LF[i]$ | Suffix at $F[i]$ |
| :---: | :---: | :---: | :---: | :---: | :---: | :--- |
| **0** | `$` | `a` | 0 (1st 'a') | 1 | $1 + 0 = \mathbf{1}$ | `$` |
| **1** | `a` | `n` | 0 (1st 'n') | 5 | $5 + 0 = \mathbf{5}$ | `a$` |
| **2** | `a` | `n` | 1 (2nd 'n') | 5 | $5 + 1 = \mathbf{6}$ | `ana$` |
| **3** | `a` | `b` | 0 (1st 'b') | 4 | $4 + 0 = \mathbf{4}$ | `anana$` |
| **4** | `b` | `$` | 0 (1st '$') | 0 | $0 + 0 = \mathbf{0}$ | `banana$` |
| **5** | `n` | `a` | 1 (2nd 'a') | 1 | $1 + 1 = \mathbf{2}$ | `na$` |
| **6** | `n` | `a` | 2 (3rd 'a') | 1 | $1 + 2 = \mathbf{3}$ | `nana$` |

#### Step 5: Linear Inverse BWT Reconstruction Trace
Reconstructing $T$ right-to-left from $L = \text{"annb\$aa"}$:
1. Start at sentinel row in $F$: $\text{curr} = C['\$'] = 0$. $T[6] = '\$'$.
2. Step 1: Character is $L[0] = 'a'$. Jump: $\text{curr} \leftarrow LF[0] = 1$. $T[5] = 'a'$.
3. Step 2: Character is $L[1] = 'n'$. Jump: $\text{curr} \leftarrow LF[1] = 5$. $T[4] = 'n'$.
4. Step 3: Character is $L[5] = 'a'$. Jump: $\text{curr} \leftarrow LF[5] = 2$. $T[3] = 'a'$.
5. Step 4: Character is $L[2] = 'n'$. Jump: $\text{curr} \leftarrow LF[2] = 6$. $T[2] = 'n'$.
6. Step 5: Character is $L[6] = 'a'$. Jump: $\text{curr} \leftarrow LF[6] = 3$. $T[1] = 'a'$.
7. Step 6: Character is $L[3] = 'b'$. Jump: $\text{curr} \leftarrow LF[3] = 4$. $T[0] = 'b'$.
8. End of reconstruction: emitted string is **`"banana$"`**!

---

### 4.2 Detailed Walkthrough: Backward Search for Pattern $P = \text{"ana"}$

We search for $P = \text{"ana"}$ in $T = \text{"banana\$"}$ ($N = 7$).
Pattern length $m = 3$.

```
                       BACKWARD SEARCH STATE TRANSITIONS
                       
   Initial State: [sp, ep] = [0, 6]  (Matches "")
   ----------------------------------------------------------------------
   Row 0: $banana
   Row 1: a$banan
   Row 2: ana$ban
   Row 3: anana$b
   Row 4: banana$
   Row 5: na$bana
   Row 6: nana$ba
   
   Step 1: Match P[2] = 'a'
   sp' = C['a'] + Occ('a', 0)     = 1 + 0 = 1
   ep' = C['a'] + Occ('a', 6 + 1) - 1 = 1 + 3 - 1 = 3
   Interval: [1, 3]  (Rows starting with "a")
   ----------------------------------------------------------------------
   Row 1: a$banan
   Row 2: ana$ban
   Row 3: anana$b
   
   Step 2: Match P[1] = 'n'
   sp' = C['n'] + Occ('n', 1)     = 5 + 0 = 5
   ep' = C['n'] + Occ('n', 3 + 1) - 1 = 5 + 2 - 1 = 6
   Interval: [5, 6]  (Rows starting with "na")
   ----------------------------------------------------------------------
   Row 5: na$bana
   Row 6: nana$ba
   
   Step 3: Match P[0] = 'a'
   sp' = C['a'] + Occ('a', 5)     = 1 + 1 = 2
   ep' = C['a'] + Occ('a', 6 + 1) - 1 = 1 + 3 - 1 = 3
   Interval: [2, 3]  (Rows starting with "ana")
   ----------------------------------------------------------------------
   Row 2: ana$ban   --> Suffix Array SA[2] = 3
   Row 3: anana$b   --> Suffix Array SA[3] = 1
```

Final Result:
- Occurrence Count: $ep - sp + 1 = 3 - 2 + 1 = 2$.
- Text Locations: $SA[2] = 3$ (occurrence at index 3: `ban[ana]$`), $SA[3] = 1$ (occurrence at index 1: `b[ana]na$`).

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 Exercise 1: [LeetCode 1147] Longest Chunked Palindrome Decomposition

#### Problem Statement
You are given a string `text`. You should split it to $k$ substrings $(a_1, a_2, \dots, a_k)$ such that:
- `text == a_1 + a_2 + ... + a_k`
- $a_i == a_{k - i + 1}$ for all $1 \le i \le k$.

Return the largest possible $k$.

#### Constraints
- $1 \le \text{text.length} \le 1000$
- `text` consists only of lowercase English letters.

#### Algorithmic Architecture & Invariant Proof
This problem exhibits the **Greedy Choice Property**:
Whenever a prefix $T[0 \dots l-1]$ matches the suffix $T[N-l \dots N-1]$, greedily choosing this shortest match to form $a_1$ and $a_k$ is guaranteed to be optimal.
*Proof of Greedy Optimality:*
Suppose the optimal decomposition does not make this shortest cut, but instead cuts a longer prefix $A$ and suffix $A$, where $|A| > l$.
Since $T[0 \dots l-1] = T[N-l \dots N-1] = B$, and $B$ is a prefix of $A$ and also a suffix of $A$, we have $A = B \cdot X = Y \cdot B$.
If $X$ and $Y$ are non-empty, splitting $A$ into $B$, middle, $B$ can only increase the total number of chunks by at least 2. Hence, greedily taking the earliest match never hurts the optimal solution.

Using rolling hashes (Rabin-Karp) or zero-allocation `ReadOnlySpan<char>.SequenceEqual`, we can solve this in $\mathcal{O}(N)$ expected time and $\mathcal{O}(1)$ space.

```csharp
using System;

namespace AdvancedStringAlgorithms.Practice
{
    public sealed class ChunkedPalindromeDecomposition
    {
        /// <summary>
        /// Computes the maximum chunked palindrome decomposition count in O(N) time and O(1) auxiliary space.
        /// </summary>
        public static int LongestDecomposition(string text)
        {
            if (string.IsNullOrEmpty(text)) return 0;

            ReadOnlySpan<char> span = text.AsSpan();
            int n = span.Length;
            int chunks = 0;

            int leftStart = 0;
            int rightEnd = n;
            int currentLen = 1;

            while (leftStart + currentLen <= rightEnd - currentLen)
            {
                ReadOnlySpan<char> leftSub = span.Slice(leftStart, currentLen);
                ReadOnlySpan<char> rightSub = span.Slice(rightEnd - currentLen, currentLen);

                if (leftSub.SequenceEqual(rightSub))
                {
                    chunks += 2;
                    leftStart += currentLen;
                    rightEnd -= currentLen;
                    currentLen = 1;
                }
                else
                {
                    currentLen++;
                }
            }

            // If any characters remain in the center, they form 1 middle chunk
            if (leftStart < rightEnd)
            {
                chunks += 1;
            }

            return chunks;
        }
    }
}
```

---

### 5.2 Exercise 2: [CSES 2102] Counting Patterns (via FM-Index)

#### Problem Statement
Given a string $S$ of length $N \le 10^5$, and $K \le 5 \cdot 10^5$ query patterns $P_1, P_2, \dots, P_K$ with total length $\sum |P_i| \le 5 \cdot 10^5$.
For each query pattern, output the number of times it appears as a substring in $S$.

#### Algorithmic Architecture
- Traditional Suffix Automaton or Suffix Tree requires $\mathcal{O}(N \cdot |\Sigma|)$ transition pointers, consuming 20–40 MB of heap memory.
- The **FM-Index** indexes $S\$$ once in $\mathcal{O}(N \log N)$ or $\mathcal{O}(N)$ time.
- For each pattern $P_i$, Backward Search computes $[sp, ep]$ in $\mathcal{O}(|P_i|)$ time.
- Total runtime across all queries: $\mathcal{O}(N + \sum |P_i|)$, completely independent of $K \cdot N$.

```csharp
using System;
using System.IO;
using AdvancedStringAlgorithms.FMIndex;

namespace AdvancedStringAlgorithms.Practice
{
    public static class CsesCountingPatterns
    {
        public static void Solve(TextReader reader, TextWriter writer)
        {
            string? text = reader.ReadLine();
            if (string.IsNullOrEmpty(text)) return;

            string? kStr = reader.ReadLine();
            if (string.IsNullOrEmpty(kStr) || !int.TryParse(kStr, out int k)) return;

            // Build FM-Index with samplingRate = 8
            var fm = new FmIndexSearchEngine(text, samplingRate: 8);

            for (int i = 0; i < k; i++)
            {
                string? pattern = reader.ReadLine();
                if (pattern == null) continue;

                int count = fm.CountOccurrences(pattern);
                writer.WriteLine(count);
            }
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Real-World Enterprise & Bioinformatic Systems

```
                         THE GENOMIC ALIGNMENT REVOLUTION
                         
   Human Genome Size: 3.2 Billion Base Pairs (A, C, G, T)
   Next-Gen Sequencing (NGS): 1,000,000,000 short reads (100 bp each) per run
   
   Indexer Architecture         RAM Footprint       Desktop Alignable?
   ====================         =============       ==================
   Raw Suffix Tree (Ukkonen)    ~ 120 GB RAM        NO (Requires High-RAM Cluster)
   Uncompressed Suffix Array    ~ 13 GB RAM         NO (Exceeds Standard RAM)
   FM-Index (2-bit BWT + Pop)   ~ 2.2 GB RAM        YES (Runs on Laptop / Phone!)
   
   Aligners: Bowtie, Bowtie 2, BWA (Burrows-Wheeler Aligner), SOAP2
```

1. **Next-Generation DNA Sequencing (Bowtie / BWA):**
   The human genome contains 3.2 billion base pairs. A standard Suffix Tree requires 32 to 64 bytes per character, demanding $> 120\text{ GB}$ of RAM. In 2009, Langmead et al. (Bowtie) and Li & Durbin (BWA) introduced FM-indexes built on 2-bit packed nucleotide representations ($\Sigma = \{A, C, G, T\}$). The resulting FM-Index occupies only **2.2 GB of RAM**, fitting the entire human genome index into consumer L1/L2/L3-cached memory and aligning hundreds of millions of reads per hour.
2. **Lossless Block-Sorting Compression (bzip2):**
   Julian Seward's `bzip2` leverages the BWT forward transform as its primary stage. By clustering characters according to recurring context suffixes, the BWT produces long runs of identical characters. Following BWT with Move-to-Front (MTF) coding and Huffman encoding yields compression ratios exceeding standard Lempel-Ziv (gzip/zlib) on textual and structured binary data.
3. **High-Throughput Network Intrusion Detection (Suricata / Snort):**
   Deep Packet Inspection (DPI) engines search incoming packet streams against 100,000+ known vulnerability signatures. Using an FM-Index, signature matching against packet payloads requires only a few L1-cached backward steps per signature.

---

### 6.2 The Full-Text Indexing Decision Matrix

| Metric / Feature | FM-Index (Ferragina-Manzini) | Suffix Array (SA + LCP) | Suffix Automaton (SAM) | Suffix Tree (Ukkonen) | Aho-Corasick Automaton |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Construction Time** | $\mathcal{O}(N)$ or $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ (SA-IS) | $\mathcal{O}(N \cdot |\Sigma|)$ | $\mathcal{O}(N \cdot |\Sigma|)$ | $\mathcal{O}(\sum |P_i| \cdot |\Sigma|)$ |
| **Index RAM Footprint** | **$0.5N\text{--}1.5N$ bytes** (Compressed) | $4N\text{--}8N$ bytes | $32N\text{--}40N$ bytes | $32N\text{--}64N$ bytes | $\mathcal{O}(\sum |P_i| \cdot |\Sigma|)$ |
| **Pattern Match Time (Count)** | $\mathcal{O}(|P|)$ | $\mathcal{O}(|P| \log N)$ | $\mathcal{O}(|P|)$ | $\mathcal{O}(|P|)$ | $\mathcal{O}(|T| + \text{matches})$ |
| **Pattern Match Time (Locate)** | $\mathcal{O}(|P| + k \cdot S_A)$ | $\mathcal{O}(|P| \log N + k)$ | $\mathcal{O}(|P| + k)$ via DAG walk | $\mathcal{O}(|P| + k)$ via subtree | $\mathcal{O}(|T| + k)$ |
| **Online Construction** | No (Batch / Offline) | No (Batch / Offline) | **Yes (Online char-by-char)** | **Yes (Ukkonen Online)** | No (Pre-built dictionary) |
| **Memory Locality / Sympathy** | **Exceptional** (Flat arrays, POPCNT) | Excellent (Flat array) | Poor (Pointer graph) | Catastrophic (Disjoint nodes)| Good (Flat trie array) |
| **Primary Domain** | Massive static corpora, Genomics | Full-text static search | Substring automata, DP | Suffix link topological analysis | Multi-pattern streaming |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"The Burrows-Wheeler Transform (BWT) is a reversible permutation obtained by sorting all cyclic rotations of a sentinel-terminated string $S\$$ and taking the last column $L$. Because $L[i]$ contains the character immediately preceding the suffix starting at row $i$, the BWT exhibits the Last-First (LF) mapping property: the $k$-th occurrence of character $C$ in $L$ corresponds to the exact same text position as the $k$-th occurrence of $C$ in the sorted first column $F$.*
> 
> *The FM-Index augments the BWT with a Count array $C$ and an Occurrence rank table $\text{Occ}$. We search patterns backward—from $P[m-1]$ down to $P[0]$—because column $L$ holds predecessor characters. At each step, the candidate suffix array interval $[sp, ep]$ is updated in $\mathcal{O}(1)$ via $sp' = C[c] + \text{Occ}(c, sp)$ and $ep' = C[c] + \text{Occ}(c, ep + 1) - 1$. Substring counting runs in strictly $\mathcal{O}(|P|)$ time independent of text size $N$. Locating occurrences requires only a sampled suffix array, achieving a compressed footprint smaller than the original text."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: What is the formal relationship between the Suffix Array and the BWT?
- **Answer:**
  For a text $T$ of length $N$ terminated with sentinel $\$$, the $i$-th character of the BWT is the character cyclically preceding the $i$-th suffix in the sorted Suffix Array:
  $$BWT[i] = T[(SA[i] - 1 + N) \pmod N]$$

#### Card 2: What is the Last-First (LF) Mapping Property?
- **Answer:**
  The $k$-th occurrence of a character $C$ in the last column $L$ corresponds to the $k$-th occurrence of character $C$ in the first column $F$. This holds because all rows ending with $C$ maintain their relative lexicographical order when cyclically rotated right by one character (prepending $C$).

#### Card 3: What are the two core auxiliary data structures in the FM-Index?
- **Answer:**
  1. **Count Array $C[c]$:** Stores the total count of characters in the text strictly smaller than $c$, marking the start index of character $c$'s bucket in column $F$.
  2. **Occurrence Table $\text{Occ}(c, i)$:** Stores the number of times character $c$ appears in prefix $L[0 \dots i-1]$ of the BWT.

#### Card 4: What is the exact Backward Search formula to update range $[sp, ep]$ for character $c$?
- **Answer:**
  $$sp' = C[c] + \text{Occ}(c, sp)$$
  $$ep' = C[c] + \text{Occ}(c, ep + 1) - 1$$
  If $sp' > ep'$, the pattern does not exist in the text.

#### Card 5: Why is Backward Search conducted right-to-left rather than left-to-right?
- **Answer:**
  Because column $L$ contains the characters that immediately precede the suffixes in column $F$. Prepending a character to a known suffix matches the physical layout of the BWT rotation matrix, allowing the LF mapping to transition from suffix $P[i+1 \dots m-1]$ to $P[i \dots m-1]$.

#### Card 6: How does the FM-Index locate occurrences without storing the full Suffix Array?
- **Answer:**
  By sampling the Suffix Array every $S_A$ text positions ($pos \equiv 0 \pmod{S_A}$). If an index $r$ in range $[sp, ep]$ is not sampled, we jump backward via the LF mapping ($r \leftarrow LF[r]$) until hitting a sampled index. The original text position is $(pos_{\text{sampled}} + \text{steps}) \pmod N$. This requires at most $S_A - 1$ steps.

#### Card 7: How does hardware POPCOUNT accelerate the Occurrence table?
- **Answer:**
  Instead of storing full 32-bit integers, the BWT is partitioned into 64-bit words. Character rank within a word is computed using hardware `popcnt` instructions (`BitOperations.PopCount`) in a single CPU cycle, reducing memory footprint to $o(N)$ bits with zero memory stall overhead.

#### Card 8: What is the time complexity of counting occurrences of pattern $P$ in a text of length $N$?
- **Answer:**
  Strictly $\mathcal{O}(|P|)$ time, completely independent of the text length $N$.

#### Card 9: What is the time and space complexity of inverting the BWT back to original text?
- **Answer:**
  $\mathcal{O}(N)$ linear time and $\mathcal{O}(N)$ integer space by computing the $LF$ permutation array and walking backward from row 0.

#### Card 10: Why did the FM-Index replace Suffix Trees in Next-Generation Genomic Alignment?
- **Answer:**
  A Suffix Tree for the 3.2 GB human genome requires $> 120\text{ GB}$ of RAM due to pointer overhead. An FM-Index with 2-bit DNA encoding requires only $\approx 2.2\text{ GB}$ of RAM, allowing whole-genome alignment on commodity hardware with L1/L2 cache sympathy.

---

### 7.3 Daily Verification Checklist

- [x] **LF Mapping Proof Mastered:** Can mathematically prove why the relative order of identical characters in $L$ is preserved in $F$.
- [x] **Inverse BWT Implemented:** Verified that $S \to \text{BWT}(S) \to S$ runs in $\mathcal{O}(N)$ linear time without reconstructing the $N \times N$ matrix.
- [x] **Backward Search Derived:** Can write down the exact equations for $sp'$ and $ep'$ without hesitation.
- [x] **Zero-Allocation Architecture:** Container uses `ReadOnlySpan<char>` and contiguous flat arrays, avoiding string slicing in search paths.
- [x] **Suffix Array Sampling Understood:** Can articulate the trade-off between sampling rate $S_A$, query latency, and memory footprint.
- [x] **Genomic Sympathy Internalized:** Understands why Bowtie and BWA chose FM-Index over Suffix Trees and Suffix Automata.
- [x] **Hardware Intrinsics Verified:** Recognizes how `BitOperations.PopCount` enables single-cycle intra-block rank operations.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 376 (Week 54)` |
| **Title** | Week 54 — Day 376: Burrows-Wheeler Transform (BWT) & FM-Index |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 54 Palindromic Trees Lyndon |
| **Direct Prerequisite** | [day-375-main-lorentz-algorithm-runs-repetitions-strings](day-375-main-lorentz-algorithm-runs-repetitions-strings.md) |
| **Primary Concrete Artifacts** | `FmIndexSearchEngine`, `FastSuffixArray`, `ChunkedPalindromeDecomposition`, `CsesCountingPatterns` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `FmIndexSearchEngine`, `FastSuffixArray`, `ChunkedPalindromeDecomposition`, `CsesCountingPatterns`.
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
| **Baseline Comparison** | Benchmark custom `FmIndexSearchEngine`, `FastSuffixArray`, `ChunkedPalindromeDecomposition`, `CsesCountingPatterns` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
