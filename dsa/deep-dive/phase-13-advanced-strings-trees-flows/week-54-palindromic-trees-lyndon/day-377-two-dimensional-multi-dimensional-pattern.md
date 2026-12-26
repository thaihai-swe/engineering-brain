---
title: "Week 54 — Day 377: Two-Dimensional & Multi-Dimensional Pattern Matching (Baker-Bird)"
---

# Week 54 — Day 377: Two-Dimensional & Multi-Dimensional Pattern Matching (Baker-Bird)

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Two-Dimensional Pattern Matching Challenge

In high-performance computing, pattern matching extends far beyond one-dimensional text streams. Modern engineering pipelines—including computer vision template matching, silicon wafer lithography verification, satellite raster scan surveillance, medical radiographic analysis, and optical character recognition (OCR)—operate on matrices of pixels, glyphs, and sensor measurements:

> **The Two-Dimensional Exact Pattern Matching Problem:**  
> Given a two-dimensional text matrix $T$ of size $M \times N$ ($M$ rows by $N$ columns) and a two-dimensional pattern matrix $P$ of size $R \times C$ ($R$ rows by $C$ columns) over a finite alphabet $\Sigma$, locate **all** pairs of coordinates $(r, c)$ such that:
> $$T[r + i, c + j] = P[i, j] \quad \forall i \in \{0, 1, \dots, R-1\}, \forall j \in \{0, 1, \dots, C-1\}$$
> where $0 \le r \le M - R$ and $0 \le c \le N - C$.

```
                           THE 2D PATTERN MATCHING LANDSCAPE
                           
     Text Matrix T (M x N = 5 x 7):                     Pattern Matrix P (R x C = 3 x 3):
        0   1   2   3   4   5   6                               0   1   2
     ┌───┬───┬───┬───┬───┬───┬───┐                           ┌───┬───┬───┐
  0  │ a │ b │ c │ a │ b │ c │ d │                        0  │ b │ c │ a │
     ├───┼───┼───┼───┼───┼───┼───┤                           ├───┼───┼───┤
  1  │ b │ b │ c │ a │ x │ y │ z │                        1  │ c │ a │ b │
     ├───┼───┼───┼───┼───┼───┼───┤                           ├───┼───┼───┤
  2  │ c │ c │ a │ b │ m │ n │ p │                        2  │ a │ b │ c │
     ├───┼───┼───┼───┼───┼───┼───┤                           └───┴───┴───┘
  3  │ a │ a │ b │ c │ q │ r │ s │                             Target Subgrid:
     ├───┼───┼───┼───┼───┼───┼───┤                             Top-Left: (1, 1)
  4  │ x │ y │ z │ w │ 0 │ 1 │ 2 │                             Bottom-Right: (3, 3)
     └───┴───┴───┴───┴───┴───┴───┘
               │       │
               └───┬───┘
                   ▼
     Match found at top-left origin (r=1, c=1)!
```

#### Why Naive 2D Sliding-Window Matching Collapses

The elementary approach to 2D pattern matching slides the $R \times C$ pattern window over all possible $(M - R + 1) \times (N - C + 1)$ candidate top-left origins in $T$. For each candidate position $(r, c)$, it performs a character-by-character comparison:

$$\mathcal{O}\Big((M - R + 1) \cdot (N - C + 1) \cdot R \cdot C\Big) \approx \mathcal{O}(M \cdot N \cdot R \cdot C)$$

In enterprise imaging systems where an aerial satellite orthophoto is $M = N = 8192$ and an object template is $R = C = 256$:
- Number of text cells: $M \cdot N \approx 6.71 \times 10^7$ pixels.
- Template cells: $R \cdot C = 65,536$ pixels.
- Total brute-force comparisons: $\approx 4.4 \times 10^{12}$ operations.

At a processing rate of $10^9$ operations per second, a single frame requires over **4,400 seconds (1.2 hours)** of CPU time. Real-time video processing and high-throughput automated optical inspection (AOI) require deterministic, sub-second responses.

#### The Baker-Bird Paradigm (1977/1978)

Independently discovered by **Theodore P. Baker** (1978) and **R. S. Bird** (1977), the **Baker-Bird Algorithm** broke this computational barrier by reducing two-dimensional pattern matching into a synthesis of two one-dimensional string matching automata:

1. **Horizontal Dimension:** Multi-string matching via an **Aho-Corasick Automaton** across all rows of the pattern.
2. **Vertical Dimension:** Single-string matching via a **Knuth-Morris-Pratt (KMP) Automaton** down each column.

By decomposing the 2D problem into orthogonal 1D passes, the Baker-Bird algorithm achieves strictly optimal linear time:
$$\mathcal{O}\big(M \cdot N + R \cdot C \cdot |\Sigma|\big)$$
completely independent of the pattern dimensions during text scanning!

---

### 1.2 The 5W1H Executive Architecture Blueprint

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 5W1H EXECUTIVE ARCHITECTURE BLUEPRINT                                  │
├───────────────┬────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO        │ • The Engineer: Constructs a 2D multi-scale search engine combining Aho-Corasick      │
│               │   row reduction and KMP column tracking.                                               │
│               │ • The Compiler / JIT: Generates vectorized, branch-free array indexing for            │
│               │   flat state transition lookups.                                                       │
│               │ • The CPU Hardware: Leverages L1/L2 cache line spatial locality (64 bytes/line)        │
│               │   by streaming text in pure row-major order.                                           │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT       │ • A dual-automaton pipeline:                                                           │
│               │   1. Aho-Corasick DFA: Maps each row of pattern P to a discrete integer Token ID.      │
│               │   2. 1D KMP Automaton: Treats the vertical sequence of row IDs as a 1D string.         │
│               │   3. Column State Vector: Maintains length-N KMP active states across streaming rows.  │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN       │ • When to Use: Exact 2D matrix matching, multi-dimensional grid search, PCB optical    │
│               │   inspection, OCR font verification, satellite raster scan feature extraction.         │
│               │ • When to Avoid: Non-rigid image deformation (use SIFT/ORB); inexact/fuzzy image match │
│               │   with noise (use 2D FFT Normalized Cross-Correlation or Convolutional Neural Nets).   │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE      │ • Physical Layout: Flat packed 1D arrays for DFA transitions (`int[stateCount * 256]`)  │
│               │   and column KMP state buffer (`int[N]`) rented from `ArrayPool<int>.Shared`.          │
│               │ • Target Systems: Embedded image processing DSPs, high-throughput AOI systems, WAFs.  │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY        │ • Drops asymptotic time from O(M * N * R * C) down to strictly O(M * N + R * C * |S|). │
│               │ • Streaming support: Never stores intermediate M x N matrix; requires only O(N) memory │
│               │   for the active column frontier.                                                      │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW        │ • Step 1: Assign unique integer IDs in [1, <= R] to distinct rows of pattern P.        │
│               │ • Step 2: Build Aho-Corasick automaton on the distinct rows.                           │
│               │ • Step 3: Build 1D KMP failure table on sequence D = [id(P_0), ..., id(P_{R-1})].      │
│               │ • Step 4: Stream text row-by-row through AC; update column KMP state vector in place.  │
│               │ • Step 5: When column state reaches R, emit match at (r - R + 1, c - C + 1).           │
└───────────────┴────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.3 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`BuildAhoCorasick()`** | Distinct pattern rows $P_0, \dots, P_{R-1}$ inserted into Trie; DFA transition table $\delta(u, c)$ fully flattened via BFS. | $\mathcal{O}(R \cdot C \cdot \|\Sigma\|)$ | $\mathcal{O}(R \cdot C \cdot \|\Sigma\|)$ | Flat 1D packed array `int[states * 256]` guarantees sequential writes and zero pointer chasing. |
| **`BuildKmpFailure()`** | $\pi[i] = \max \{k < i : D[0 \dots k-1] = D[i-k+1 \dots i]\}$ for pattern row sequence $D$. | $\mathcal{O}(R)$ | $\mathcal{O}(R)$ | Small integer array `int[R]` fits entirely in L1 data cache (32 KB). |
| **`ScanRowCharacters()`** | Invariant state $u' = \delta(u, T[r, c])$. State uniquely encodes longest Trie prefix matching row suffix ending at $c$. | $\mathcal{O}(1)$ per cell | $\mathcal{O}(0)$ heap allocations | Exact 1 array lookup: `_transitions[u * 256 + ch]`. Highly branch-predictable. |
| **`UpdateColumnKmp()`** | $k' = \text{KMP\_Step}(k, \text{token})$. Invariant: $k'$ is length of longest prefix of $D$ matching vertical suffix ending at $(r, c)$. | $\mathcal{O}(1)$ amortized | $\mathcal{O}(0)$ heap allocations | Zero-reset branch: if $\text{token} = 0$, $k' = 0$ instantly without failure loop traversal. |
| **`StreamMatches()`** | Match emitted at $(r - R + 1, c - C + 1) \iff \text{colState}[c] = R$. | $\mathcal{O}(1)$ per match | $\mathcal{O}(0)$ heap allocations | Pure stack-allocated callback / coordinate struct; zero garbage collection pressure. |

---

### 1.4 Structural Invariants & Theoretical Foundations

The Baker-Bird algorithm rests upon three foundational invariants that link horizontal row-tokenization with vertical column-automata.

```
                  THE BAKER-BIRD TWO-STAGE AUTOMATON REDUCTION
                  
      Pattern Matrix P (R x C):
      ┌─────────────────────────┐
   0  │  P[0, 0] ... P[0, C-1]  │ ===> String Row 0 ───┐
      ├─────────────────────────┤                       │
   1  │  P[1, 0] ... P[1, C-1]  │ ===> String Row 1 ───┼─► Aho-Corasick Trie/DFA
      ├─────────────────────────┤                       │   Maps row strings to
   2  │  P[2, 0] ... P[2, C-1]  │ ===> String Row 2 ───┘   integer IDs: {1, 2, ..., k}
      └─────────────────────────┘
                                                              │
                                                              ▼
                                                   Pattern ID Sequence D:
                                                   [ id_0, id_1, ..., id_{R-1} ]
                                                              │
                                                              ▼
                                                   1D KMP Failure Automaton
                                                   Tracks vertical prefix of D
                                                              │
      Text Scanning (Row by Row):                             │
      Row r: [ T[r, 0], T[r, 1], ..., T[r, N-1] ]             │
                       │                                      │
                       ▼ (Aho-Corasick DFA)                   │
      Row Tokens: [ tok_0, tok_1, ..., tok_{N-1} ]            │
                       │                                      │
                       ▼                                      ▼
      Column State Vector: colState[c] = KMP_Step(colState[c], tok_c)
      If colState[c] == R ===> Emit 2D Match at (r - R + 1, c - C + 1)!
```

#### Invariant 1: Suffix-Row Equivalence Invariant
All rows of the pattern $P$ have identical length $C$. Therefore:
1. No distinct pattern row can be a proper suffix of another pattern row.
2. In the Aho-Corasick automaton, all terminal states representing pattern rows reside at depth $C$.
3. When scanning row $r$ of text $T$, reaching a state $u$ with $\text{output}[u] = \text{id} \neq 0$ at column $c$ proves that:
   $$T[r, c - C + 1 \dots c] = P[\text{row with this id}, 0 \dots C-1]$$
   and this match ends precisely at column $c$.

#### Invariant 2: Vertical Sequence Reduction Invariant
Let $D = [d_0, d_1, \dots, d_{R-1}]$ be the sequence of integer IDs assigned to the rows of pattern $P$ ($d_i = \text{id}(P_i)$).
A two-dimensional match of $P$ with its top-left origin at $(r - R + 1, c - C + 1)$ in $T$ occurs if and only if:
$$\forall i \in \{0, 1, \dots, R-1\}, \quad \text{the string } P_i \text{ ends at } T[r - R + 1 + i, c]$$
Equivalently, the vertical sequence of row tokens ending at column $c$ across rows $r - R + 1 \dots r$ is identical to $D$:
$$\big[ \text{token}(r - R + 1, c),\, \text{token}(r - R + 2, c),\, \dots,\, \text{token}(r, c) \big] = [d_0, d_1, \dots, d_{R-1}]$$

#### Invariant 3: Streaming Column Locality & Zero-Reset Invariant
To test whether the vertical sequence ending at $(r, c)$ matches $D$, we can run a 1D KMP automaton down column $c$.
Let $\text{colState}[c] \in \{0, 1, \dots, R\}$ denote the length of the longest prefix of $D$ that matches a suffix of row tokens observed in column $c$ up to row $r$.

> [!IMPORTANT]
> **The Zero-Reset Invariant:**  
> Every valid token ID in pattern sequence $D$ satisfies $d_i \ge 1$. A token value of $0$ indicates that *no* pattern row matches ending at $(r, c)$.
> Because $0 \notin D$, no prefix of $D$ can end with $0$.  
> Consequently, whenever $\text{token}(r, c) = 0$, the longest matching prefix of $D$ immediately drops to length $0$:
> $$\text{token}(r, c) = 0 \implies \text{colState}[c] = 0$$
> This guarantees an instant $\mathcal{O}(1)$ branchless reset without executing the KMP failure chain loop!

---

### 1.5 Generalization to $d$-Dimensional Pattern Matching

The Baker-Bird decomposition is not restricted to 2D matrices; it generalizes inductively to any $d$-dimensional space $\mathbb{R}^d$:

```
                             INDUCTIVE DIMENSION REDUCTION
                             
     d-Dimensional Grid   ───► Flatten (d-1)-D Slices via (d-1)-D Matcher
                               Assign unique integer ID to each distinct slice
                                      │
                                      ▼
                               1D Integer Sequence along dimension d
                                      │
                                      ▼
                               1D KMP Automaton along axis d
```

1. **Base Case ($d = 1$):** Knuth-Morris-Pratt (KMP) or Aho-Corasick achieves linear time $\mathcal{O}(N + M)$.
2. **Inductive Step ($d \to d+1$):**
   - Given pattern hypercube $P[L_1 \times L_2 \times \dots \times L_d]$ and text $T[N_1 \times N_2 \times \dots \times N_d]$.
   - Treat each $(d-1)$-dimensional sub-hypercube along the first $d-1$ axes as a discrete generalized symbol.
   - Use the $(d-1)$-dimensional multi-pattern matcher to assign discrete integer IDs to distinct slices.
   - Run a 1D KMP automaton along the $d$-th dimension over the resulting sequence of integer IDs.
3. **Total Asymptotic Complexity:**
   $$\mathcal{O}\left(\prod_{i=1}^d N_i + \left(\prod_{i=1}^d L_i\right) \cdot |\Sigma|\right)$$
   Linear in the size of the text and pattern hypercubes!

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, runnable C# (.NET 8+) implementation of the `BakerBird2DMatcher`.

It features:
- **Zero Heap Allocations on Query Hot Paths:** Column states are rented from `ArrayPool<int>.Shared` and characters are scanned using `ReadOnlySpan<char>`.
- **Contiguous Flat-Array DFA Layout:** Pre-computed transition table `int[stateCount * 256]` eliminates pointer chasing and ensures branch-free state lookups.
- **Defensive Bounds and Arithmetic Protection:** Thorough validation checks against empty, ragged, or out-of-bounds input matrices.
- **Comprehensive Self-Validating Test Harness:** Executed directly in `Program.Main()` with `Debug.Assert` coverage across all edge cases and randomized comparisons against a 2D brute-force baseline.

```csharp
using System;
using System.Buffers;
using System.Collections.Generic;
using System.Diagnostics;

namespace AdvancedStringAlgorithms.TwoDimensionalMatching;

/// <summary>
/// Represents a zero-based coordinate origin (top-left corner) of a 2D pattern match.
/// </summary>
/// <param name="Row">The zero-based row index in the text matrix.</param>
/// <param name="Col">The zero-based column index in the text matrix.</param>
public readonly record struct MatchCoordinate(int Row, int Col)
{
    public override string ToString() => $"({Row}, {Col})";
}

/// <summary>
/// Production-Level Two-Dimensional Pattern Matching Container implementing the Baker-Bird Algorithm.
/// Preprocesses an R x C pattern into an Aho-Corasick row DFA and a vertical 1D KMP automaton,
/// then streams an M x N text matrix in strictly O(M * N) time and O(N) auxiliary query space.
/// </summary>
public sealed class BakerBird2DMatcher
{
    private const int AlphabetSize = 256;

    private readonly int _patternRows;
    private readonly int _patternCols;
    private readonly int[] _patternRowIds;
    private readonly int[] _kmpPi;
    private readonly int[] _dfaTransitions;
    private readonly int[] _rowOutput;
    private readonly int _stateCount;

    /// <summary>
    /// Gets the number of rows in the pattern matrix.
    /// </summary>
    public int PatternRows => _patternRows;

    /// <summary>
    /// Gets the number of columns in the pattern matrix.
    /// </summary>
    public int PatternCols => _patternCols;

    /// <summary>
    /// Initializes a new instance of the <see cref="BakerBird2DMatcher"/> class from a 2D character matrix.
    /// </summary>
    /// <param name="pattern">The 2D pattern character array of size R x C.</param>
    /// <exception cref="ArgumentNullException">Thrown when <paramref name="pattern"/> is null.</exception>
    /// <exception cref="ArgumentException">Thrown when pattern dimensions are zero or negative.</exception>
    public BakerBird2DMatcher(char[,] pattern)
    {
        ArgumentNullException.ThrowIfNull(pattern);
        int r = pattern.GetLength(0);
        int c = pattern.GetLength(1);

        if (r <= 0 || c <= 0)
        {
            throw new ArgumentException("Pattern dimensions must be strictly positive.", nameof(pattern));
        }

        _patternRows = r;
        _patternCols = c;

        // Convert 2D char array rows to strings for dictionary tokenization
        string[] rowStrings = new string[r];
        for (int i = 0; i < r; i++)
        {
            char[] rowBuf = new char[c];
            for (int j = 0; j < c; j++)
            {
                char ch = pattern[i, j];
                if (ch >= AlphabetSize)
                {
                    throw new ArgumentOutOfRangeException(nameof(pattern), $"Character '{ch}' exceeds 8-bit ASCII limit ({AlphabetSize}).");
                }
                rowBuf[j] = ch;
            }
            rowStrings[i] = new string(rowBuf);
        }

        // Step 1: Assign unique integer IDs to distinct row strings
        var uniqueRowToId = new Dictionary<string, int>(r, StringComparer.Ordinal);
        _patternRowIds = new int[r];
        var distinctPatterns = new List<string>(r);
        int nextId = 1;

        for (int i = 0; i < r; i++)
        {
            string rowStr = rowStrings[i];
            if (!uniqueRowToId.TryGetValue(rowStr, out int assignedId))
            {
                assignedId = nextId++;
                uniqueRowToId[rowStr] = assignedId;
                distinctPatterns.Add(rowStr);
            }
            _patternRowIds[i] = assignedId;
        }

        // Step 2: Build Aho-Corasick Automaton over distinct rows
        BuildAhoCorasickDfa(distinctPatterns, uniqueRowToId, out _dfaTransitions, out _rowOutput, out _stateCount);

        // Step 3: Build 1D KMP Failure Table over the pattern row ID sequence
        _kmpPi = new int[r];
        BuildKmpFailureTable(_patternRowIds, _kmpPi);
    }

    /// <summary>
    /// Initializes a new instance of the <see cref="BakerBird2DMatcher"/> class from an array of row strings.
    /// </summary>
    /// <param name="patternRows">Array of strings representing pattern rows. All rows must have identical length.</param>
    public BakerBird2DMatcher(string[] patternRows)
    {
        ArgumentNullException.ThrowIfNull(patternRows);
        int r = patternRows.Length;
        if (r == 0)
        {
            throw new ArgumentException("Pattern row count must be positive.", nameof(patternRows));
        }

        int c = patternRows[0].Length;
        if (c == 0)
        {
            throw new ArgumentException("Pattern column count must be positive.", nameof(patternRows));
        }

        for (int i = 1; i < r; i++)
        {
            if (patternRows[i].Length != c)
            {
                throw new ArgumentException($"All pattern rows must have equal width. Row {i} has width {patternRows[i].Length}, expected {c}.", nameof(patternRows));
            }
        }

        _patternRows = r;
        _patternCols = c;

        var uniqueRowToId = new Dictionary<string, int>(r, StringComparer.Ordinal);
        _patternRowIds = new int[r];
        var distinctPatterns = new List<string>(r);
        int nextId = 1;

        for (int i = 0; i < r; i++)
        {
            string rowStr = patternRows[i];
            if (!uniqueRowToId.TryGetValue(rowStr, out int assignedId))
            {
                assignedId = nextId++;
                uniqueRowToId[rowStr] = assignedId;
                distinctPatterns.Add(rowStr);
            }
            _patternRowIds[i] = assignedId;
        }

        BuildAhoCorasickDfa(distinctPatterns, uniqueRowToId, out _dfaTransitions, out _rowOutput, out _stateCount);

        _kmpPi = new int[r];
        BuildKmpFailureTable(_patternRowIds, _kmpPi);
    }

    /// <summary>
    /// Searches for all occurrences of the pattern matrix within the text matrix,
    /// streaming matches to an allocation-free action callback.
    /// </summary>
    /// <param name="text">The 2D text character array of size M x N.</param>
    /// <param name="onMatch">Action invoked for every detected top-left match coordinate (row, col).</param>
    public void FindAllMatches(char[,] text, Action<MatchCoordinate> onMatch)
    {
        ArgumentNullException.ThrowIfNull(text);
        ArgumentNullException.ThrowIfNull(onMatch);

        int textRows = text.GetLength(0);
        int textCols = text.GetLength(1);

        if (textRows < _patternRows || textCols < _patternCols)
        {
            return; // Text smaller than pattern in at least one dimension: zero matches possible.
        }

        // Rent column state vector from shared pool to guarantee zero heap allocations
        int[] rentedColStates = ArrayPool<int>.Shared.Rent(textCols);
        Array.Clear(rentedColStates, 0, textCols);

        try
        {
            // Allocate single-row buffer for zero-copy row span access
            char[] rowBuffer = ArrayPool<char>.Shared.Rent(textCols);
            try
            {
                for (int r = 0; r < textRows; r++)
                {
                    for (int c = 0; c < textCols; c++)
                    {
                        rowBuffer[c] = text[r, c];
                    }

                    ProcessScanline(rowBuffer.AsSpan(0, textCols), r, rentedColStates, onMatch);
                }
            }
            finally
            {
                ArrayPool<char>.Shared.Return(rowBuffer);
            }
        }
        finally
        {
            ArrayPool<int>.Shared.Return(rentedColStates);
        }
    }

    /// <summary>
    /// Searches for all occurrences of the pattern matrix within an array of text row strings.
    /// </summary>
    /// <param name="textRows">Array of strings representing text rows.</param>
    /// <param name="onMatch">Action invoked for every detected match origin.</param>
    public void FindAllMatches(string[] textRows, Action<MatchCoordinate> onMatch)
    {
        ArgumentNullException.ThrowIfNull(textRows);
        ArgumentNullException.ThrowIfNull(onMatch);

        int m = textRows.Length;
        if (m < _patternRows)
        {
            return;
        }

        int n = textRows[0].Length;
        if (n < _patternCols)
        {
            return;
        }

        int[] rentedColStates = ArrayPool<int>.Shared.Rent(n);
        Array.Clear(rentedColStates, 0, n);

        try
        {
            for (int r = 0; r < m; r++)
            {
                ReadOnlySpan<char> scanline = textRows[r].AsSpan();
                ProcessScanline(scanline, r, rentedColStates, onMatch);
            }
        }
        finally
        {
            ArrayPool<int>.Shared.Return(rentedColStates);
        }
    }

    /// <summary>
    /// Searches for all occurrences of the pattern and returns a materialized list of match coordinates.
    /// </summary>
    public List<MatchCoordinate> FindAllMatches(char[,] text)
    {
        var matches = new List<MatchCoordinate>();
        FindAllMatches(text, match => matches.Add(match));
        return matches;
    }

    /// <summary>
    /// Core streaming scanline processor: processes a single text row across the Aho-Corasick DFA
    /// and feeds resulting tokens into the vertical column KMP state vectors.
    /// </summary>
    private void ProcessScanline(
        ReadOnlySpan<char> scanline,
        int r,
        int[] colStates,
        Action<MatchCoordinate> onMatch)
    {
        int acState = 0;
        int n = scanline.Length;
        int targetR = _patternRows;
        int targetC = _patternCols;
        int[] transitions = _dfaTransitions;
        int[] rowOutput = _rowOutput;
        int[] patternRowIds = _patternRowIds;
        int[] kmpPi = _kmpPi;

        for (int c = 0; c < n; c++)
        {
            char ch = scanline[c];
            int charCode = ch < AlphabetSize ? (int)ch : 0;

            // Step Aho-Corasick DFA: strictly 1 flat array lookup
            acState = transitions[acState * AlphabetSize + charCode];
            int rowId = rowOutput[acState];

            if (rowId == 0)
            {
                // Invariant: Non-matching row token breaks consecutive vertical sequence immediately
                colStates[c] = 0;
            }
            else
            {
                // Step 1D KMP on column state
                int k = colStates[c];
                while (k > 0 && patternRowIds[k] != rowId)
                {
                    k = kmpPi[k - 1];
                }

                if (patternRowIds[k] == rowId)
                {
                    k++;
                }

                if (k == targetR)
                {
                    // Full 2D match detected! Top-left origin: (r - R + 1, c - C + 1)
                    int matchRow = r - targetR + 1;
                    int matchCol = c - targetC + 1;
                    onMatch(new MatchCoordinate(matchRow, matchCol));

                    // Advance state using failure link to allow vertical overlaps
                    k = kmpPi[targetR - 1];
                }

                colStates[c] = k;
            }
        }
    }

    /// <summary>
    /// Constructs the Aho-Corasick DFA transition table and terminal output table.
    /// </summary>
    private static void BuildAhoCorasickDfa(
        List<string> distinctPatterns,
        Dictionary<string, int> rowToId,
        out int[] transitions,
        out int[] rowOutput,
        out int stateCount)
    {
        // Compute upper bound on state count: 1 (root) + sum of pattern lengths
        int maxStates = 1;
        foreach (string p in distinctPatterns)
        {
            maxStates += p.Length;
        }

        // Temporary Trie adjacency lists
        int[] trieFail = new int[maxStates];
        int[] tempRowOut = new int[maxStates];
        int[,] trieNext = new int[maxStates, AlphabetSize];

        int allocatedStates = 1; // 0 is root

        foreach (string pattern in distinctPatterns)
        {
            int curr = 0;
            for (int i = 0; i < pattern.Length; i++)
            {
                int c = pattern[i];
                if (trieNext[curr, c] == 0)
                {
                    trieNext[curr, c] = allocatedStates++;
                }
                curr = trieNext[curr, c];
            }
            tempRowOut[curr] = rowToId[pattern];
        }

        stateCount = allocatedStates;

        // Flatten into a complete DFA transition table: transitions[state * AlphabetSize + c]
        transitions = new int[stateCount * AlphabetSize];
        rowOutput = new int[stateCount];
        Array.Copy(tempRowOut, rowOutput, stateCount);

        var queue = new Queue<int>(stateCount);

        // Root transitions (depth 1)
        for (int c = 0; c < AlphabetSize; c++)
        {
            int nxt = trieNext[0, c];
            if (nxt != 0)
            {
                transitions[0 * AlphabetSize + c] = nxt;
                trieFail[nxt] = 0;
                queue.Enqueue(nxt);
            }
            else
            {
                transitions[0 * AlphabetSize + c] = 0;
            }
        }

        // BFS level-order traversal to build failure transitions and flatten DFA
        while (queue.Count > 0)
        {
            int u = queue.Dequeue();
            int failU = trieFail[u];

            for (int c = 0; c < AlphabetSize; c++)
            {
                int nxt = trieNext[u, c];
                if (nxt != 0)
                {
                    // Set DFA transition edge
                    transitions[u * AlphabetSize + c] = nxt;

                    // Set failure link for the child node
                    trieFail[nxt] = transitions[failU * AlphabetSize + c];
                    queue.Enqueue(nxt);
                }
                else
                {
                    // Flatten: missing edge points to failure state's transition
                    transitions[u * AlphabetSize + c] = transitions[failU * AlphabetSize + c];
                }
            }
        }
    }

    /// <summary>
    /// Constructs the Knuth-Morris-Pratt (KMP) prefix function array for a sequence of integer row IDs.
    /// </summary>
    private static void BuildKmpFailureTable(int[] patternRowIds, int[] pi)
    {
        int r = patternRowIds.Length;
        pi[0] = 0;
        int j = 0;

        for (int i = 1; i < r; i++)
        {
            while (j > 0 && patternRowIds[i] != patternRowIds[j])
            {
                j = pi[j - 1];
            }

            if (patternRowIds[i] == patternRowIds[j])
            {
                j++;
            }

            pi[i] = j;
        }
    }
}

/// <summary>
/// Self-validating test harness for the Baker-Bird 2D Matching container.
/// </summary>
public static class Program
{
    public static void Main()
    {
        Console.WriteLine("==================================================================");
        Console.WriteLine("  BAKER-BIRD 2D PATTERN MATCHING — PRODUCTION-LEVEL TEST HARNESS  ");
        Console.WriteLine("==================================================================");

        TestBasicCanonicalWalkthrough();
        TestSingleCellPattern();
        TestSingleRowAndSingleColumnPatterns();
        TestRepetitiveOverlappingPatterns();
        TestDuplicatePatternRows();
        TestTextSmallerThanPattern();
        TestDisjointAlphabetsNoMatch();
        TestRectangularAspectRatios();
        TestStressAgainstBruteForceRandomized();

        Console.WriteLine("\n[SUCCESS] All Baker-Bird 2D validation suites executed and passed flawlessly.");
    }

    private static void TestBasicCanonicalWalkthrough()
    {
        Console.Write("Executing TestBasicCanonicalWalkthrough... ");
        string[] text = [
            "abcab",
            "bcabc",
            "abcab",
            "xyzab"
        ];

        string[] pattern = [
            "bca",
            "abc"
        ];

        var matcher = new BakerBird2DMatcher(pattern);
        var matches = new List<MatchCoordinate>();
        matcher.FindAllMatches(text, m => matches.Add(m));

        // Subgrid bca / abc occurs at row 1, col 0:
        // text[1] -> "bcabc" (cols 0..2 = "bca")
        // text[2] -> "abcab" (cols 0..2 = "abc")
        Debug.Assert(matches.Count == 1, $"Expected 1 match, found {matches.Count}");
        Debug.Assert(matches[0] == new MatchCoordinate(1, 0), $"Expected (1, 0), found {matches[0]}");

        Console.WriteLine("PASSED.");
    }

    private static void TestSingleCellPattern()
    {
        Console.Write("Executing TestSingleCellPattern (1x1)... ");
        char[,] text = {
            { 'a', 'b', 'a' },
            { 'c', 'a', 'd' }
        };
        char[,] pattern = { { 'a' } };

        var matcher = new BakerBird2DMatcher(pattern);
        var matches = matcher.FindAllMatches(text);

        Debug.Assert(matches.Count == 3, $"Expected 3 matches for 'a', found {matches.Count}");
        Debug.Assert(matches.Contains(new MatchCoordinate(0, 0)));
        Debug.Assert(matches.Contains(new MatchCoordinate(0, 2)));
        Debug.Assert(matches.Contains(new MatchCoordinate(1, 1)));

        Console.WriteLine("PASSED.");
    }

    private static void TestSingleRowAndSingleColumnPatterns()
    {
        Console.Write("Executing TestSingleRowAndSingleColumnPatterns (1xC and Rx1)... ");

        // 1x3 horizontal pattern
        string[] textH = [
            "abcdef",
            "xyzabc"
        ];
        string[] patH = [ "abc" ];
        var matcherH = new BakerBird2DMatcher(patH);
        var matchesH = new List<MatchCoordinate>();
        matcherH.FindAllMatches(textH, m => matchesH.Add(m));

        Debug.Assert(matchesH.Count == 2);
        Debug.Assert(matchesH[0] == new MatchCoordinate(0, 0));
        Debug.Assert(matchesH[1] == new MatchCoordinate(1, 3));

        // 3x1 vertical pattern
        string[] textV = [
            "a",
            "b",
            "c",
            "a",
            "b",
            "c"
        ];
        string[] patV = [ "a", "b", "c" ];
        var matcherV = new BakerBird2DMatcher(patV);
        var matchesV = new List<MatchCoordinate>();
        matcherV.FindAllMatches(textV, m => matchesV.Add(m));

        Debug.Assert(matchesV.Count == 2);
        Debug.Assert(matchesV[0] == new MatchCoordinate(0, 0));
        Debug.Assert(matchesV[1] == new MatchCoordinate(3, 0));

        Console.WriteLine("PASSED.");
    }

    private static void TestRepetitiveOverlappingPatterns()
    {
        Console.Write("Executing TestRepetitiveOverlappingPatterns... ");
        // 3x4 grid of 'A's with 2x2 pattern of 'A's
        // Expected matches: (3 - 2 + 1) * (4 - 2 + 1) = 2 * 3 = 6 matches
        string[] text = [
            "AAAA",
            "AAAA",
            "AAAA"
        ];
        string[] pattern = [
            "AA",
            "AA"
        ];

        var matcher = new BakerBird2DMatcher(pattern);
        var matches = new List<MatchCoordinate>();
        matcher.FindAllMatches(text, m => matches.Add(m));

        Debug.Assert(matches.Count == 6, $"Expected 6 overlapping matches, found {matches.Count}");
        for (int r = 0; r < 2; r++)
        {
            for (int c = 0; c < 3; c++)
            {
                Debug.Assert(matches.Contains(new MatchCoordinate(r, c)), $"Missing match at ({r}, {c})");
            }
        }

        Console.WriteLine("PASSED.");
    }

    private static void TestDuplicatePatternRows()
    {
        Console.Write("Executing TestDuplicatePatternRows (Row 0 == Row 2)... ");
        string[] pattern = [
            "aba",
            "cdc",
            "aba"
        ];

        string[] text = [
            "abaaba",
            "cdccdc",
            "abaaba",
            "cdccdc",
            "abaaba"
        ];

        var matcher = new BakerBird2DMatcher(pattern);
        var matches = new List<MatchCoordinate>();
        matcher.FindAllMatches(text, m => matches.Add(m));

        // Matches should occur at:
        // (0, 0), (0, 3)
        // (2, 0), (2, 3)
        Debug.Assert(matches.Count == 4, $"Expected 4 matches, found {matches.Count}");
        Debug.Assert(matches.Contains(new MatchCoordinate(0, 0)));
        Debug.Assert(matches.Contains(new MatchCoordinate(0, 3)));
        Debug.Assert(matches.Contains(new MatchCoordinate(2, 0)));
        Debug.Assert(matches.Contains(new MatchCoordinate(2, 3)));

        Console.WriteLine("PASSED.");
    }

    private static void TestTextSmallerThanPattern()
    {
        Console.Write("Executing TestTextSmallerThanPattern... ");
        string[] pattern = [
            "abcd",
            "efgh"
        ];
        string[] textTooShort = [ "abc" ];
        string[] textTooNarrow = [ "a", "e" ];

        var matcher = new BakerBird2DMatcher(pattern);
        var matches1 = new List<MatchCoordinate>();
        matcher.FindAllMatches(textTooShort, m => matches1.Add(m));
        Debug.Assert(matches1.Count == 0);

        var matches2 = new List<MatchCoordinate>();
        matcher.FindAllMatches(textTooNarrow, m => matches2.Add(m));
        Debug.Assert(matches2.Count == 0);

        Console.WriteLine("PASSED.");
    }

    private static void TestDisjointAlphabetsNoMatch()
    {
        Console.Write("Executing TestDisjointAlphabetsNoMatch... ");
        string[] pattern = [ "xxx", "yyy" ];
        string[] text = [ "aaaa", "bbbb", "cccc" ];

        var matcher = new BakerBird2DMatcher(pattern);
        var matches = new List<MatchCoordinate>();
        matcher.FindAllMatches(text, m => matches.Add(m));
        Debug.Assert(matches.Count == 0);

        Console.WriteLine("PASSED.");
    }

    private static void TestRectangularAspectRatios()
    {
        Console.Write("Executing TestRectangularAspectRatios (Tall vs Wide)... ");

        // Wide pattern: 2 rows x 4 cols
        string[] widePattern = [
            "1234",
            "5678"
        ];
        string[] wideText = [
            "00123400",
            "00567800",
            "12340000",
            "56780000"
        ];
        var wideMatcher = new BakerBird2DMatcher(widePattern);
        var wideMatches = new List<MatchCoordinate>();
        wideMatcher.FindAllMatches(wideText, m => wideMatches.Add(m));
        Debug.Assert(wideMatches.Count == 2);
        Debug.Assert(wideMatches.Contains(new MatchCoordinate(0, 2)));
        Debug.Assert(wideMatches.Contains(new MatchCoordinate(2, 0)));

        // Tall pattern: 4 rows x 2 cols
        string[] tallPattern = [
            "12",
            "34",
            "56",
            "78"
        ];
        string[] tallText = [
            "1200",
            "3400",
            "5600",
            "7800"
        ];
        var tallMatcher = new BakerBird2DMatcher(tallPattern);
        var tallMatches = new List<MatchCoordinate>();
        tallMatcher.FindAllMatches(tallText, m => tallMatches.Add(m));
        Debug.Assert(tallMatches.Count == 1);
        Debug.Assert(tallMatches[0] == new MatchCoordinate(0, 0));

        Console.WriteLine("PASSED.");
    }

    private static void TestStressAgainstBruteForceRandomized()
    {
        Console.Write("Executing TestStressAgainstBruteForceRandomized (100 trials)... ");
        var rng = new Random(42);
        const string alphabet = "abc";

        for (int trial = 0; trial < 100; trial++)
        {
            int textRows = rng.Next(5, 25);
            int textCols = rng.Next(5, 25);
            int patRows = rng.Next(2, Math.Min(6, textRows));
            int patCols = rng.Next(2, Math.Min(6, textCols));

            char[,] text = new char[textRows, textCols];
            for (int r = 0; r < textRows; r++)
            {
                for (int c = 0; c < textCols; c++)
                {
                    text[r, c] = alphabet[rng.Next(alphabet.Length)];
                }
            }

            char[,] pattern = new char[patRows, patCols];
            for (int r = 0; r < patRows; r++)
            {
                for (int c = 0; c < patCols; c++)
                {
                    pattern[r, c] = alphabet[rng.Next(alphabet.Length)];
                }
            }

            // Ground truth via 2D Brute Force
            var expectedMatches = BruteForce2D(text, pattern);

            // Solution via Baker-Bird
            var matcher = new BakerBird2DMatcher(pattern);
            var actualMatches = matcher.FindAllMatches(text);

            Debug.Assert(expectedMatches.Count == actualMatches.Count,
                $"Trial {trial} failed: count mismatch. Expected {expectedMatches.Count}, got {actualMatches.Count}.");

            for (int i = 0; i < expectedMatches.Count; i++)
            {
                Debug.Assert(actualMatches.Contains(expectedMatches[i]),
                    $"Trial {trial} failed: missing coordinate {expectedMatches[i]}.");
            }
        }

        Console.WriteLine("PASSED.");
    }

    private static List<MatchCoordinate> BruteForce2D(char[,] text, char[,] pattern)
    {
        int tRows = text.GetLength(0);
        int tCols = text.GetLength(1);
        int pRows = pattern.GetLength(0);
        int pCols = pattern.GetLength(1);

        var matches = new List<MatchCoordinate>();

        for (int r = 0; r <= tRows - pRows; r++)
        {
            for (int c = 0; c <= tCols - pCols; c++)
            {
                bool match = true;
                for (int i = 0; i < pRows; i++)
                {
                    for (int j = 0; j < pCols; j++)
                    {
                        if (text[r + i, c + j] != pattern[i, j])
                        {
                            match = false;
                            break;
                        }
                    }
                    if (!match) break;
                }

                if (match)
                {
                    matches.Add(new MatchCoordinate(r, c));
                }
            }
        }

        return matches;
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Formal Proof of Asymptotic Linear Complexity

We establish the rigorous mathematical proof that the Baker-Bird algorithm runs in strictly linear time:
$$\mathcal{O}\big(M \cdot N + R \cdot C \cdot |\Sigma|\big)$$

```
                           COMPLEXITY COMPONENT BREAKDOWN
                           
      ┌───────────────────────────────┬────────────────────────────────────────────┐
      │ Phase                         │ Asymptotic Time Complexity                 │
      ├───────────────────────────────┼────────────────────────────────────────────┤
      │ 1. Trie Insertion of Rows     │ O(R * C)                                   │
      │ 2. Flatten AC DFA via BFS     │ O(States * |Sigma|) = O(R * C * |Sigma|)   │
      │ 3. 1D KMP Table Construction  │ O(R)                                       │
      │ 4. Text Scan (AC DFA)         │ O(M * N) (strictly 1 lookup per char)      │
      │ 5. Column KMP Vector Updates  │ O(M * N) (amortized 1 step per cell)       │
      ├───────────────────────────────┼────────────────────────────────────────────┤
      │ TOTAL TIME                    │ O(M * N + R * C * |Sigma|)                 │
      └───────────────────────────────┴────────────────────────────────────────────┘
```

#### Theorem 1: Total Preprocessing Time
*The preprocessing phase requires $\mathcal{O}(R \cdot C \cdot |\Sigma|)$ time and space.*

*Proof:*
1. The pattern consists of $R$ rows, each of length $C$. The total number of characters across all pattern rows is $R \cdot C$.
2. Inserting $R$ strings of length $C$ into a Trie creates at most $V \le 1 + R \cdot C$ states. Trie construction takes $\mathcal{O}(R \cdot C)$ operations.
3. The Breadth-First Search (BFS) explores each state $u \in [0, V-1]$. For each state, it evaluates all $|\Sigma|$ transitions. In our implementation, $|\Sigma| = 256$. Flattening missing edges $\delta(u, c) = \delta(\text{fail}(u), c)$ and assigning failure links takes $\mathcal{O}(V \cdot |\Sigma|) = \mathcal{O}(R \cdot C \cdot |\Sigma|)$ operations.
4. The Knuth-Morris-Pratt prefix function on the sequence of row IDs $D$ of length $R$ runs in classical $\mathcal{O}(R)$ time.
5. Summing these terms yields:
   $$\mathcal{O}(R \cdot C + R \cdot C \cdot |\Sigma| + R) = \mathcal{O}(R \cdot C \cdot |\Sigma|) \quad \blacksquare$$

#### Theorem 2: Total Query Scanning Time
*Scanning an $M \times N$ text matrix requires strictly $\mathcal{O}(M \cdot N)$ operations.*

*Proof:*
Scanning proceeds row by row for $r \in [0, M-1]$ and column by column for $c \in [0, N-1]$, processing exactly $M \cdot N$ cells.
For each cell $(r, c)$:
1. **Aho-Corasick DFA Transition:**  
   Because the transition table $\delta$ is completely flattened, transitioning from state $u$ on character $T[r, c]$ is a single 32-bit array lookup:
   $$u' = \text{transitions}[u \cdot |\Sigma| + T[r, c]]$$
   This operation is strictly deterministic $\mathcal{O}(1)$ with no loops.
2. **Column KMP State Update:**  
   Let $w = \text{rowOutput}[u']$ be the row token.
   - **Case A ($w = 0$):** By Invariant 3, $\text{colStates}[c] = 0$ in $\mathcal{O}(1)$ without looping.
   - **Case B ($w \ge 1$):** We execute the standard KMP failure link loop:
     ```csharp
     while (k > 0 && patternRowIds[k] != w) k = kmpPi[k - 1];
     if (patternRowIds[k] == w) k++;
     ```
   To analyze Case B across the entire matrix, we define a non-negative potential function for each column $c$:
   $$\Phi_c(r) = \text{colStates}[c] \quad \text{after processing row } r$$
   Notice that:
   - In each row step, the variable $k$ can increase by **at most 1** (when `patternRowIds[k] == w`).
   - Every iteration of the `while` loop strictly decreases $k$ by at least 1, because $\pi[k - 1] < k$.
   - Since $k \ge 0$ at all times, the total number of decrements across all $M$ rows in column $c$ cannot exceed the total number of increments.
   - Total increments in column $c$ over $M$ rows $\le M$.
   - Therefore, the total number of `while` loop iterations in column $c$ over the entire text traversal is at most $M$.
3. Summing across all $N$ columns:
   $$\sum_{c=0}^{N-1} (\text{Total KMP steps in column } c) \le 2 \cdot M \cdot N = \mathcal{O}(M \cdot N)$$
4. Combining the AC DFA step and the KMP step, the entire search phase runs in strictly $\mathcal{O}(M \cdot N)$ time. $\blacksquare$

---

### 3.2 Auxiliary Space Complexity & Memory Footprint

A common pitfall in naive Baker-Bird implementations is allocating an intermediate $M \times N$ integer matrix $A$ to store the row tokens before scanning columns. For an $8192 \times 8192$ matrix, storing $A$ as a 32-bit integer array requires:
$$8192 \times 8192 \times 4\text{ bytes} = 268,435,456\text{ bytes} = 256\text{ MB}$$

Our container completely eliminates this intermediate matrix by streaming the text scanlines.

```
                           STREAMING COLUMN FRONTIER MEMORY
                           
      Text Matrix T:
      Row 0  ──► [ c0, c1, c2, ..., c_{N-1} ] ──► Update colStates[0..N-1]
      Row 1  ──► [ c0, c1, c2, ..., c_{N-1} ] ──► Update colStates[0..N-1]
      ...                                             │
      Row M-1──► [ c0, c1, c2, ..., c_{N-1} ] ──► Update colStates[0..N-1]
                                                      │
                                                      ▼
                                       colStates array: ONLY N integers!
```

#### Exact Memory Footprint Breakdown:
1. **DFA Transitions:**  
   $\text{stateCount} \le R \cdot C + 1$. Each state stores 256 integer transitions.  
   $\text{Size}_{\text{DFA}} = (R \cdot C + 1) \times 256 \times 4\text{ bytes}$.  
   For a $32 \times 32$ template ($R \cdot C = 1024$):
   $$1025 \times 256 \times 4\text{ bytes} \approx 1.05\text{ MB}$$
2. **KMP Table & Pattern Row IDs:**  
   $2 \times R \times 4\text{ bytes} = 8R\text{ bytes} \le 1\text{ KB}$.
3. **Active Query Memory:**  
   The `colStates` array requires exactly $N \times 4\text{ bytes}$.  
   For $N = 8192$, this is merely $32\text{ KB}$—which fits entirely inside the CPU L1 data cache!
4. **Total Auxiliary Space:**
   $$\mathcal{O}\big(R \cdot C \cdot |\Sigma| + N\big)$$

---

### 3.3 Hardware Mechanical Sympathy: Cache Locality & SIMD Prefetching

```
                     ROW-MAJOR SCANNING VS 64-BYTE CACHE LINES
                     
     Memory Address:  0x0000          0x0010          0x0020          0x0030
     Text Row:       [ c0, c1, c2, c3 | c4, c5, c6, c7 | c8, c9,cA, cB | cC, cD, cE, cF ]
                     └──────────────────────────────────────────────────────────────────┘
                                        ONE 64-BYTE CACHE LINE
                     Sequential Memory Access: 100% Cache Line Utilization (16 chars/line)
```

1. **Row-Major Memory Alignment:**  
   In .NET and modern x86-64 / ARM64 architectures, 2D matrices and scanlines are laid out contiguously in memory in row-major format ($T[r, c]$ adjacent to $T[r, c+1]$).  
   Streaming character by character along row $r$ allows the hardware **Spatial Prefetcher** (Streamer and L2 Next-Line Prefetcher) to fetch subsequent cache lines into L1 before the CPU executes the instruction. Every 64-byte cache line transfer satisfies 32 16-bit characters (`char`) or 64 8-bit bytes.

2. **Elimination of Pointer Chasing:**  
   Traditional object-oriented Trie structures allocate individual node objects connected via heap references:
   ```csharp
   class TrieNode { TrieNode[] Children; int Output; } // Anti-Pattern: 32 bytes object header + reference bloat
   ```
   Dereferencing linked node pointers forces random memory hops, causing frequent L1/L2 cache misses ($~100-250$ CPU cycles stall per pointer dereference).  
   Our packed flat integer array:
   ```csharp
   int nextState = _transitions[currentState * 256 + charCode];
   ```
   maps transitions to contiguous 32-bit integers. States explored in BFS order are allocated sequentially, maximizing cache line density.

3. **Zero Garbage Collection (GC) Overhead:**  
   By renting the active `colStates` buffer from `ArrayPool<int>.Shared` and returning it upon completion, zero memory is allocated on the managed Gen 0 heap during queries. High-frequency image processing loops can run at 120 FPS without triggering Gen 0/1/2 GC collections or STW (Stop-The-World) pauses.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Step-by-Step Canonical Trace

Let us walk through an end-to-end trace of Baker-Bird matching on concrete matrices.

#### Input Data:
- **Text Matrix $T$ ($4 \times 5$):**
  ```
          c0   c1   c2   c3   c4
     r0:   a    b    c    a    b
     r1:   b    c    a    b    c
     r2:   a    b    c    a    b
     r3:   x    y    z    a    b
  ```
- **Pattern Matrix $P$ ($2 \times 3$):**
  ```
          c0   c1   c2
     r0:   b    c    a
     r1:   a    b    c
  ```

---

### 4.2 Step 1: Row Tokenization & Aho-Corasick Automaton

The pattern rows are:
- Row 0: `"bca"` $\implies$ assigned **Token ID = 1**
- Row 1: `"abc"` $\implies$ assigned **Token ID = 2**

Both rows are distinct, so the dictionary of rows is $\mathcal{D} = \{\text{"bca"}, \text{"abc"}\}$.

```
                       AHO-CORASICK TRIE FOR PATTERN ROWS
                       
                                     (0) [Root]
                                   /     \
                                'b'       'a'
                                /           \
                              (1)           (4)
                              /               \
                           'c'                 'b'
                           /                     \
                         (2)                     (5)
                         /                         \
                      'a'                           'c'
                      /                               \
                   *(3) [Token 1: "bca"]           *(6) [Token 2: "abc"]
                   
       Failure Links:
         fail(1) = 0 ('b')
         fail(2) = 0 ('bc')
         fail(3) = 4 ('bca' suffix is 'a', node 4)
         fail(4) = 0 ('a')
         fail(5) = 1 ('ab' suffix is 'b', node 1)
         fail(6) = 2 ('abc' suffix is 'bc', node 2)
```

---

### 4.3 Step 2: KMP Automaton on Pattern Row IDs

The vertical sequence of row IDs for $P$ is:
$$D = [ \text{id}(P_0),\, \text{id}(P_1) ] = [ 1,\, 2 ]$$
Pattern length $R = 2$.

The KMP failure table $\pi$ for $D = [1, 2]$:
- $\pi[0] = 0$
- $D[1] = 2 \neq D[0] = 1 \implies \pi[1] = 0$
$$\pi = [0, 0]$$

---

### 4.4 Step 3 & 4: Text Scanning & Streaming Column KMP States

We initialize `colStates = [0, 0, 0, 0, 0]`.

```
========================================================================================
 ROW r = 0: Text Scanline = [ 'a', 'b', 'c', 'a', 'b' ]
========================================================================================
 Column c = 0: char = 'a'
   AC State: 0 -> 4. Row Output: 0 (no row match ends here)
   colStates[0] = 0 (reset by Invariant 3)

 Column c = 1: char = 'b'
   AC State: 4 -> 5 ("ab"). Row Output: 0
   colStates[1] = 0

 Column c = 2: char = 'c'
   AC State: 5 -> 6 ("abc"). Row Output = 2 ("abc" matched!)
   KMP update on colStates[2] (current k = 0):
     D[0] = 1 != rowId 2 -> match fails! k remains 0.
   colStates[2] = 0

 Column c = 3: char = 'a'
   AC State: 6 ("abc") -> fail(6)=2 ("bc") -> on 'a' goes to state 3 ("bca")!
   Row Output = 1 ("bca" matched!)
   KMP update on colStates[3] (current k = 0):
     D[0] = 1 == rowId 1 -> match! k becomes 1.
   colStates[3] = 1

 Column c = 4: char = 'b'
   AC State: 3 ("bca") -> fail(3)=4 ("a") -> on 'b' goes to state 5 ("ab")!
   Row Output = 0
   colStates[4] = 0

 State of colStates after Row 0:
   colStates = [ 0, 0, 0, 1, 0 ]
```

```
========================================================================================
 ROW r = 1: Text Scanline = [ 'b', 'c', 'a', 'b', 'c' ]
========================================================================================
 Column c = 0: char = 'b'
   AC State: 0 -> 1 ("b"). Row Output = 0
   colStates[0] = 0

 Column c = 1: char = 'c'
   AC State: 1 -> 2 ("bc"). Row Output = 0
   colStates[1] = 0

 Column c = 2: char = 'a'
   AC State: 2 -> 3 ("bca"). Row Output = 1 ("bca" matched!)
   KMP update on colStates[2] (current k = 0):
     D[0] = 1 == rowId 1 -> match! k becomes 1.
   colStates[2] = 1

 Column c = 3: char = 'b'
   AC State: 3 ("bca") -> fail(3)=4 ("a") -> on 'b' goes to state 5 ("ab")!
   Row Output = 0
   colStates[3] = 0 (reset)

 Column c = 4: char = 'c'
   AC State: 5 -> 6 ("abc"). Row Output = 2 ("abc" matched!)
   KMP update on colStates[4] (current k = 0):
     D[0] = 1 != rowId 2 -> k remains 0.
   colStates[4] = 0

 State of colStates after Row 1:
   colStates = [ 0, 0, 1, 0, 0 ]
```

```
========================================================================================
 ROW r = 2: Text Scanline = [ 'a', 'b', 'c', 'a', 'b' ]
========================================================================================
 Column c = 0: char = 'a'
   AC State: 0 -> 4. Row Output = 0
   colStates[0] = 0

 Column c = 1: char = 'b'
   AC State: 4 -> 5 ("ab"). Row Output = 0
   colStates[1] = 0

 Column c = 2: char = 'c'
   AC State: 5 -> 6 ("abc"). Row Output = 2 ("abc" matched!)
   KMP update on colStates[2] (current k = 1 from previous row!):
     Check D[k] = D[1] = 2.
     Does D[1] == rowId 2? YES! Match!
     k advances: k = 1 + 1 = 2 == R!
     
   ********************************************************************************
   *** MATCH DETECTED!                                                          ***
   *** Current (r, c) = (2, 2)                                                  ***
   *** Pattern Dimensions: R = 2, C = 3                                         ***
   *** Top-Left Origin: (r - R + 1, c - C + 1) = (2 - 2 + 1, 2 - 3 + 1) = (1, 0) ***
   ********************************************************************************
   
   After reporting match, k resets via pi: k = pi[R - 1] = pi[1] = 0.
   colStates[2] = 0.

 Column c = 3: char = 'a'
   AC State: 6 -> state 3 ("bca"). Row Output = 1
   KMP update on colStates[3] (current k = 0):
     D[0] = 1 == rowId 1 -> k becomes 1.
   colStates[3] = 1

 Column c = 4: char = 'b'
   AC State: 3 -> state 5 ("ab"). Row Output = 0
   colStates[4] = 0

 State of colStates after Row 2:
   colStates = [ 0, 0, 0, 1, 0 ]
```

```
========================================================================================
 ROW r = 3: Text Scanline = [ 'x', 'y', 'z', 'a', 'b' ]
========================================================================================
 Characters 'x', 'y', 'z' reset AC state to 0. Row outputs are 0.
 Column c = 3 ('a') and c = 4 ('b') produce row output 0.
 All colStates reset to 0.
```

#### Final Output:
Exactly one 2D match origin detected at **$(1, 0)$**!

#### Verification in Text Grid:
- Origin at row 1, col 0:
  - Row $1 + 0 = 1$, cols $0 \dots 2$: `T[1, 0..2] = "bca"` $\equiv P[0]$!
  - Row $1 + 1 = 2$, cols $0 \dots 2$: `T[2, 0..2] = "abc"` $\equiv P[1]$!
- Both rows match completely. Mathematical and algorithmic correctness confirmed.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: 2D Subgrid Signature Matching in Line-Buffered Streaming Images

#### Problem Statement
In an automated semiconductor inspection line, a line-scan camera streams monochrome raster images row by row over a high-speed camera interface (e.g. CoaXPress). The image frame has width $W = 4096$ and height $H = 8192$.
You are given a defect template signature $P$ of dimensions $R \times C$ ($R \le 64, C \le 64$).
Because the camera streams continuous raster scanlines, your system cannot buffer the entire $H \times W$ image in memory.
Design and implement an event-driven `StreamingRasterMatcher` that ingests one scanline at a time, maintains an active $O(W)$ column state vector, and immediately triggers an alarm callback when a defect template match is detected.

#### Algorithmic Formulation
1. Preprocess template $P$ into an Aho-Corasick DFA and a KMP column failure table.
2. Maintain an internal `int[] _colStates` buffer of length $W$ and a scalar `_currentScanlineIndex`.
3. For each incoming scanline `ReadOnlySpan<byte>`, run the Aho-Corasick DFA across the scanline, update `_colStates[c]`, and emit defect alerts with global coordinates $(\text{scanline} - R + 1, c - C + 1)$.

#### Complete Production C# Solution

```csharp
using System;
using System.Buffers;
using System.Collections.Generic;

namespace AdvancedStringAlgorithms.TwoDimensionalMatching;

/// <summary>
/// High-throughput line-buffered 2D raster signature scanner for industrial inspection.
/// Ingests streaming scanlines row by row with strictly O(W) memory and O(W) time per line.
/// </summary>
public sealed class StreamingRasterMatcher
{
    private const int AlphabetSize = 256;

    private readonly int _patternRows;
    private readonly int _patternCols;
    private readonly int _scanlineWidth;
    private readonly int[] _patternRowIds;
    private readonly int[] _kmpPi;
    private readonly int[] _dfaTransitions;
    private readonly int[] _rowOutput;
    private readonly int[] _colStates;
    private int _currentScanline;

    public StreamingRasterMatcher(byte[,] pattern, int scanlineWidth)
    {
        ArgumentNullException.ThrowIfNull(pattern);
        if (scanlineWidth <= 0) throw new ArgumentOutOfRangeException(nameof(scanlineWidth));

        _patternRows = pattern.GetLength(0);
        _patternCols = pattern.GetLength(1);
        _scanlineWidth = scanlineWidth;
        _colStates = new int[scanlineWidth];
        _currentScanline = 0;

        // Group identical rows and assign IDs
        var rowSignatures = new List<byte[]>(_patternRows);
        var rowToId = new Dictionary<string, int>(_patternRows);
        _patternRowIds = new int[_patternRows];
        int nextId = 1;

        for (int i = 0; i < _patternRows; i++)
        {
            byte[] rowBytes = new byte[_patternCols];
            for (int j = 0; j < _patternCols; j++)
            {
                rowBytes[j] = pattern[i, j];
            }

            string rowKey = Convert.ToBase64String(rowBytes);
            if (!rowToId.TryGetValue(rowKey, out int id))
            {
                id = nextId++;
                rowToId[rowKey] = id;
                rowSignatures.Add(rowBytes);
            }
            _patternRowIds[i] = id;
        }

        // Build AC DFA
        BuildDfa(rowSignatures, rowToId, out _dfaTransitions, out _rowOutput);

        // Build KMP table
        _kmpPi = new int[_patternRows];
        BuildKmp(_patternRowIds, _kmpPi);
    }

    /// <summary>
    /// Ingests a single raster scanline from the camera interface and reports any detected defect origins.
    /// </summary>
    /// <param name="scanline">Span containing the pixel bytes of the current row.</param>
    /// <param name="onDefectDetected">Callback invoked with (globalRow, col) when a defect signature matches.</param>
    public void IngestScanline(ReadOnlySpan<byte> scanline, Action<int, int> onDefectDetected)
    {
        if (scanline.Length != _scanlineWidth)
        {
            throw new ArgumentException($"Scanline width {scanline.Length} does not match configured width {_scanlineWidth}.");
        }

        int r = _currentScanline++;
        int acState = 0;
        int targetR = _patternRows;
        int targetC = _patternCols;

        for (int c = 0; c < _scanlineWidth; c++)
        {
            byte b = scanline[c];
            acState = _dfaTransitions[acState * AlphabetSize + b];
            int rowId = _rowOutput[acState];

            if (rowId == 0)
            {
                _colStates[c] = 0;
            }
            else
            {
                int k = _colStates[c];
                while (k > 0 && _patternRowIds[k] != rowId)
                {
                    k = _kmpPi[k - 1];
                }

                if (_patternRowIds[k] == rowId)
                {
                    k++;
                }

                if (k == targetR)
                {
                    int matchRow = r - targetR + 1;
                    int matchCol = c - targetC + 1;
                    onDefectDetected(matchRow, matchCol);
                    k = _kmpPi[targetR - 1];
                }

                _colStates[c] = k;
            }
        }
    }

    private static void BuildDfa(List<byte[]> rows, Dictionary<string, int> rowToId, out int[] transitions, out int[] rowOutput)
    {
        int maxStates = 1;
        foreach (var r in rows) maxStates += r.Length;

        int[,] trieNext = new int[maxStates, AlphabetSize];
        int[] trieFail = new int[maxStates];
        int[] tempOut = new int[maxStates];
        int stateCount = 1;

        foreach (var row in rows)
        {
            int curr = 0;
            foreach (byte b in row)
            {
                if (trieNext[curr, b] == 0) trieNext[curr, b] = stateCount++;
                curr = trieNext[curr, b];
            }
            tempOut[curr] = rowToId[Convert.ToBase64String(row)];
        }

        transitions = new int[stateCount * AlphabetSize];
        rowOutput = new int[stateCount];
        Array.Copy(tempOut, rowOutput, stateCount);

        var queue = new Queue<int>(stateCount);
        for (int c = 0; c < AlphabetSize; c++)
        {
            int nxt = trieNext[0, c];
            if (nxt != 0)
            {
                transitions[c] = nxt;
                trieFail[nxt] = 0;
                queue.Enqueue(nxt);
            }
        }

        while (queue.Count > 0)
        {
            int u = queue.Dequeue();
            int failU = trieFail[u];

            for (int c = 0; c < AlphabetSize; c++)
            {
                int nxt = trieNext[u, c];
                if (nxt != 0)
                {
                    transitions[u * AlphabetSize + c] = nxt;
                    trieFail[nxt] = transitions[failU * AlphabetSize + c];
                    queue.Enqueue(nxt);
                }
                else
                {
                    transitions[u * AlphabetSize + c] = transitions[failU * AlphabetSize + c];
                }
            }
        }
    }

    private static void BuildKmp(int[] patternRowIds, int[] pi)
    {
        pi[0] = 0;
        int j = 0;
        for (int i = 1; i < patternRowIds.Length; i++)
        {
            while (j > 0 && patternRowIds[i] != patternRowIds[j]) j = pi[j - 1];
            if (patternRowIds[i] == patternRowIds[j]) j++;
            pi[i] = j;
        }
    }
}
```

#### Complexity Analysis
- **Time Complexity:** Preprocessing takes $\mathcal{O}(R \cdot C \cdot |\Sigma|)$. Ingesting each scanline takes strictly $\Theta(W)$ time (1 array lookup per pixel + amortized 1 KMP update). For an entire image of $H$ scanlines, total processing time is $\mathcal{O}(H \cdot W)$.
- **Space Complexity:** Auxiliary buffer is strictly $\mathcal{O}(W)$ for active column states, avoiding the allocation of the $H \times W$ frame buffer in application memory.

---

### Exercise 5.2: Multi-Pattern Baker-Bird for Multi-Font OCR Verification

#### Problem Statement
In high-speed Optical Character Recognition (OCR), document pages are scanned to recognize a dictionary of $K$ distinct character glyph templates $\{\mathcal{G}_1, \mathcal{G}_2, \dots, \mathcal{G}_K\}$.
Each glyph $\mathcal{G}_k$ is a binary grid of height $R$ and width $C$.
A naive approach would run Baker-Bird $K$ times independently, requiring $\mathcal{O}(K \cdot M \cdot N)$ time, which drops throughput by a factor of $K$.
Formulate and implement a **Multi-Pattern Baker-Bird Engine** that locates occurrences of **all** $K$ glyph templates simultaneously in strictly $\mathcal{O}(M \cdot N + \sum |\mathcal{G}_k| \cdot |\Sigma|)$ linear time.

#### Algorithmic Formulation
1. **Horizontal Phase:** Assign discrete integer IDs to all distinct rows across **all** $K$ glyph templates. Build a single combined horizontal Aho-Corasick automaton $\mathcal{AC}_{\text{row}}$ containing all distinct row strings.
2. **Vertical Phase:** Each glyph $\mathcal{G}_k$ is mapped to a vertical string of row IDs:
   $$S_k = \big[ \text{id}(\mathcal{G}_k[0]),\, \text{id}(\mathcal{G}_k[1]),\, \dots,\, \text{id}(\mathcal{G}_k[R-1]) \big]$$
   Instead of $K$ separate KMP automata, construct a **second vertical Aho-Corasick Automaton** $\mathcal{AC}_{\text{col}}$ whose alphabet consists of the row IDs $\{1, 2, \dots, \text{numUniqueRows}\}$!
3. **Scanning:** As text scanlines are streamed through $\mathcal{AC}_{\text{row}}$, each column maintains an active state in $\mathcal{AC}_{\text{col}}$. When $\mathcal{AC}_{\text{col}}$ reaches a terminal state, emit the matching glyph index and origin coordinate.

#### Complete Production C# Solution

```csharp
using System;
using System.Buffers;
using System.Collections.Generic;

namespace AdvancedStringAlgorithms.TwoDimensionalMatching;

/// <summary>
/// Represents a detected glyph match on the document page.
/// </summary>
public readonly record struct GlyphMatch(int GlyphIndex, int Row, int Col);

/// <summary>
/// Multi-Pattern Baker-Bird Container: Combines horizontal Aho-Corasick over row strings
/// with vertical Aho-Corasick over sequences of row IDs, achieving simultaneous multi-template matching.
/// </summary>
public sealed class MultiPatternBakerBirdMatcher
{
    private const int CharAlphabetSize = 256;

    private readonly int _glyphRows;
    private readonly int _glyphCols;
    private readonly int _glyphCount;

    // Horizontal AC Automaton
    private readonly int[] _hTransitions;
    private readonly int[] _hRowOutput;

    // Vertical AC Automaton
    private readonly Dictionary<(int State, int RowId), int> _vTransitions;
    private readonly int[] _vFail;
    private readonly List<int>[] _vTerminalGlyphs;

    public MultiPatternBakerBirdMatcher(IReadOnlyList<string[]> glyphs)
    {
        ArgumentNullException.ThrowIfNull(glyphs);
        if (glyphs.Count == 0) throw new ArgumentException("Glyph list cannot be empty.", nameof(glyphs));

        _glyphCount = glyphs.Count;
        _glyphRows = glyphs[0].Length;
        _glyphCols = glyphs[0][0].Length;

        // Step 1: Collect unique row strings across all glyphs
        var uniqueRowToId = new Dictionary<string, int>(StringComparer.Ordinal);
        var distinctRows = new List<string>();
        int nextRowId = 1;

        int[][] glyphRowIdSequences = new int[_glyphCount][];

        for (int g = 0; g < _glyphCount; g++)
        {
            var glyph = glyphs[g];
            if (glyph.Length != _glyphRows || glyph[0].Length != _glyphCols)
            {
                throw new ArgumentException($"All glyphs must share uniform dimensions ({_glyphRows}x{_glyphCols}).");
            }

            glyphRowIdSequences[g] = new int[_glyphRows];
            for (int r = 0; r < _glyphRows; r++)
            {
                string row = glyph[r];
                if (!uniqueRowToId.TryGetValue(row, out int id))
                {
                    id = nextRowId++;
                    uniqueRowToId[row] = id;
                    distinctRows.Add(row);
                }
                glyphRowIdSequences[g][r] = id;
            }
        }

        // Step 2: Build Horizontal Aho-Corasick DFA over character rows
        BuildHorizontalDfa(distinctRows, uniqueRowToId, out _hTransitions, out _hRowOutput);

        // Step 3: Build Vertical Aho-Corasick Automaton over sequences of row IDs
        BuildVerticalAutomaton(glyphRowIdSequences, out _vTransitions, out _vFail, out _vTerminalGlyphs);
    }

    public void FindAllGlyphs(string[] documentPage, Action<GlyphMatch> onMatch)
    {
        ArgumentNullException.ThrowIfNull(documentPage);
        ArgumentNullException.ThrowIfNull(onMatch);

        int m = documentPage.Length;
        if (m < _glyphRows) return;
        int n = documentPage[0].Length;
        if (n < _glyphCols) return;

        int[] colStates = ArrayPool<int>.Shared.Rent(n);
        Array.Clear(colStates, 0, n);

        try
        {
            for (int r = 0; r < m; r++)
            {
                ReadOnlySpan<char> scanline = documentPage[r].AsSpan();
                int acState = 0;

                for (int c = 0; c < n; c++)
                {
                    char ch = scanline[c];
                    int charCode = ch < CharAlphabetSize ? (int)ch : 0;
                    acState = _hTransitions[acState * CharAlphabetSize + charCode];
                    int rowId = _hRowOutput[acState];

                    // Transition vertical AC state in column c
                    int vState = colStates[c];
                    if (rowId == 0)
                    {
                        colStates[c] = 0;
                    }
                    else
                    {
                        // Step vertical AC automaton
                        while (vState > 0 && !_vTransitions.ContainsKey((vState, rowId)))
                        {
                            vState = _vFail[vState];
                        }

                        if (_vTransitions.TryGetValue((vState, rowId), out int nxt))
                        {
                            vState = nxt;
                        }
                        else
                        {
                            vState = 0;
                        }

                        // Check terminal matches in vertical automaton
                        if (_vTerminalGlyphs[vState].Count > 0)
                        {
                            int matchRow = r - _glyphRows + 1;
                            int matchCol = c - _glyphCols + 1;
                            foreach (int glyphIdx in _vTerminalGlyphs[vState])
                            {
                                onMatch(new GlyphMatch(glyphIdx, matchRow, matchCol));
                            }
                        }

                        colStates[c] = vState;
                    }
                }
            }
        }
        finally
        {
            ArrayPool<int>.Shared.Return(colStates);
        }
    }

    private static void BuildHorizontalDfa(List<string> distinctRows, Dictionary<string, int> rowToId, out int[] transitions, out int[] rowOutput)
    {
        int maxStates = 1;
        foreach (var s in distinctRows) maxStates += s.Length;

        int[,] trie = new int[maxStates, CharAlphabetSize];
        int[] fail = new int[maxStates];
        int[] tempOut = new int[maxStates];
        int stateCount = 1;

        foreach (var s in distinctRows)
        {
            int curr = 0;
            foreach (char ch in s)
            {
                int c = (int)ch;
                if (trie[curr, c] == 0) trie[curr, c] = stateCount++;
                curr = trie[curr, c];
            }
            tempOut[curr] = rowToId[s];
        }

        transitions = new int[stateCount * CharAlphabetSize];
        rowOutput = new int[stateCount];
        Array.Copy(tempOut, rowOutput, stateCount);

        var queue = new Queue<int>(stateCount);
        for (int c = 0; c < CharAlphabetSize; c++)
        {
            int nxt = trie[0, c];
            if (nxt != 0)
            {
                transitions[c] = nxt;
                queue.Enqueue(nxt);
            }
        }

        while (queue.Count > 0)
        {
            int u = queue.Dequeue();
            int failU = fail[u];

            for (int c = 0; c < CharAlphabetSize; c++)
            {
                int nxt = trie[u, c];
                if (nxt != 0)
                {
                    transitions[u * CharAlphabetSize + c] = nxt;
                    fail[nxt] = transitions[failU * CharAlphabetSize + c];
                    queue.Enqueue(nxt);
                }
                else
                {
                    transitions[u * CharAlphabetSize + c] = transitions[failU * CharAlphabetSize + c];
                }
            }
        }
    }

    private static void BuildVerticalAutomaton(
        int[][] glyphRowIdSequences,
        out Dictionary<(int, int), int> transitions,
        out int[] fail,
        out List<int>[] terminalGlyphs)
    {
        int maxStates = 1;
        foreach (var seq in glyphRowIdSequences) maxStates += seq.Length;

        transitions = new Dictionary<(int, int), int>(maxStates * 4);
        var trieChildren = new Dictionary<(int, int), int>(maxStates * 4);
        fail = new int[maxStates];
        terminalGlyphs = new List<int>[maxStates];
        for (int i = 0; i < maxStates; i++) terminalGlyphs[i] = new List<int>();

        int stateCount = 1;

        for (int g = 0; g < glyphRowIdSequences.Length; g++)
        {
            var seq = glyphRowIdSequences[g];
            int curr = 0;
            foreach (int rowId in seq)
            {
                if (!trieChildren.TryGetValue((curr, rowId), out int nxt))
                {
                    nxt = stateCount++;
                    trieChildren[(curr, rowId)] = nxt;
                    transitions[(curr, rowId)] = nxt;
                }
                curr = nxt;
            }
            terminalGlyphs[curr].Add(g);
        }

        // BFS to build vertical failure links
        var queue = new Queue<int>(stateCount);
        foreach (var kvp in trieChildren)
        {
            if (kvp.Key.Item1 == 0)
            {
                queue.Enqueue(kvp.Value);
                fail[kvp.Value] = 0;
            }
        }

        while (queue.Count > 0)
        {
            int u = queue.Dequeue();
            int failU = fail[u];

            // Propagate terminal glyphs across failure links
            terminalGlyphs[u].AddRange(terminalGlyphs[failU]);

            foreach (var kvp in trieChildren)
            {
                if (kvp.Key.Item1 == u)
                {
                    int rowId = kvp.Key.Item2;
                    int v = kvp.Value;

                    int f = failU;
                    while (f > 0 && !trieChildren.ContainsKey((f, rowId)))
                    {
                        f = fail[f];
                    }

                    if (trieChildren.TryGetValue((f, rowId), out int dest))
                    {
                        fail[v] = dest;
                    }
                    else
                    {
                        fail[v] = 0;
                    }

                    queue.Enqueue(v);
                }
            }
        }
    }
}
```

#### Complexity Analysis
- **Time Complexity:** Preprocessing all $K$ glyphs takes $\mathcal{O}(\sum |\mathcal{G}_k| \cdot |\Sigma|)$ operations. Ingesting the document page takes $\mathcal{O}(M \cdot N)$ operations, **completely invariant to the number of glyphs $K$**.
- **Space Complexity:** $\mathcal{O}(\sum |\mathcal{G}_k| + N)$ auxiliary memory.

---

### Exercise 5.3: Minimal 2D Periodic Unit / Tile Detection

#### Problem Statement
Given an $M \times N$ matrix $T$, find the dimensions $(r, c)$ of the minimal tile $P[r \times c]$ such that tiling the plane with $P$ produces $T$.

#### Algorithmic Formulation
1. For the horizontal period: evaluate the 1D KMP prefix function on each row of $T$. A column period $c$ is valid if and only if $N - \pi_i[N - 1]$ divides $N$ and is consistent across all rows.
2. For the vertical period: using the row IDs produced by Baker-Bird horizontal tokenization, evaluate the 1D KMP prefix function on the sequence of row IDs. The minimal row period is $M - \pi_D[M - 1]$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                   ENTERPRISE APPLICATION HORIZONS                                      │
├─────────────────────────┬──────────────────────────────────────────────────────────────────────────────┤
│ Computer Vision & AOI   │ • Printed Circuit Board (PCB) automated optical inspection.                  │
│                         │ • Silicon wafer lithographic mask alignment and defect detection.            │
│                         │ • High-speed conveyor camera template matching (bottling, packaging).        │
├─────────────────────────┼──────────────────────────────────────────────────────────────────────────────┤
│ Document Intelligence   │ • Font-independent glyph identification in OCR engines.                      │
│                         │ • Form layout landmark detection and tabular bounding-box anchoring.        │
├─────────────────────────┼──────────────────────────────────────────────────────────────────────────────┤
│ Geospatial & Defense    │ • Satellite raster scan target recognition (airfields, vessels).             │
│                         │ • Multi-spectral orthophoto alignment and terrain landmark registration.     │
├─────────────────────────┼──────────────────────────────────────────────────────────────────────────────┤
│ Deep Packet Inspection  │ • Multi-channel network telemetry matrices (flow duration vs packet size).   │
│                         │ • Two-dimensional matrix representation of protocol state transitions.       │
└─────────────────────────┴──────────────────────────────────────────────────────────────────────────────┘
```

---

### 6.2 The Algorithmic Trade-Off Matrix

The following decision matrix evaluates Baker-Bird against all major two-dimensional pattern matching algorithms:

| Dimension / Metric | Baker-Bird (1977) | 2D Rabin-Karp (Rolling Hash) | 2D FFT Cross-Correlation | 2D Brute Force | Baeza-Yates-Regnier (1993) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Preprocessing Time** | $\mathcal{O}(R \cdot C \cdot \|\Sigma\|)$ | $\mathcal{O}(R \cdot C)$ | $\mathcal{O}(M \cdot N \log(MN))$ | $\mathcal{O}(0)$ | $\mathcal{O}(R \cdot C)$ |
| **Scan Time (Average)**| $\Theta(M \cdot N)$ | $\mathcal{O}(M \cdot N)$ | $\mathcal{O}(M \cdot N \log(MN))$ | $\mathcal{O}(M \cdot N)$ | $\mathcal{O}\left(\frac{M \cdot N}{C}\right)$ (sublinear) |
| **Scan Time (Worst)**  | $\Theta(M \cdot N)$ (Guaranteed) | $\mathcal{O}(M \cdot N \cdot R \cdot C)$ (Collisions) | $\mathcal{O}(M \cdot N \log(MN))$ | $\mathcal{O}(M \cdot N \cdot R \cdot C)$ | $\mathcal{O}(M \cdot N \cdot R \cdot C)$ |
| **Auxiliary Space**    | $\mathcal{O}(R \cdot C \cdot \|\Sigma\| + N)$ | $\mathcal{O}(N)$ | $\mathcal{O}(M \cdot N)$ (Complex floats)| $\mathcal{O}(1)$ | $\mathcal{O}(R \cdot C + N)$ |
| **Streaming Scanlines**| **Native** (Line-by-line) | **Native** (Shift registers) | ❌ Requires full 2D frame | ❌ Requires $R$ scanlines | **Native** |
| **Exact vs Inexact**   | Exact 100% | Exact (hash collisions) | Inexact (floating noise) | Exact 100% | Exact 100% |
| **Hardware Sympathy**  | L1 cache-resident ($32\text{ KB}$) | SIMD 64-bit integer mult | GPU / AVX-512 vector FFT | Catastrophic L1/L2 thrashing | High L1 cache hits |
| **Multi-Pattern (K)**  | $\mathcal{O}(M \cdot N + \sum \|\mathcal{G}\|)$ | $\mathcal{O}(M \cdot N \cdot K)$ | $\mathcal{O}(K \cdot MN \log(MN))$ | $\mathcal{O}(K \cdot MN \cdot RC)$ | $\mathcal{O}(M \cdot N + \sum \|\mathcal{G}\|)$ |

---

### 6.3 Decision Tree: When to Choose Baker-Bird

```
                               2D PATTERN MATCHING DECISION TREE
                               
                                 Does the pattern match allow
                                  noise, rotation, or scale?
                                         /         \
                                       YES          NO (Exact Rigid Grid)
                                       /              \
                        [2D FFT Cross-Correlation]     Is the pattern dictionary
                        [or SIFT / Deep Vision]       a single template or multi?
                                                              /          \
                                                     SINGLE PATTERN     MULTI-PATTERN (K Glyphs)
                                                           /                     \
                                             Is alphabet small (e.g. DNA)     [Multi-Pattern Baker-Bird]
                                             or text extremely sparse?       (O(M * N) total scan time)
                                                    /            \
                                                  YES             NO (General ASCII / Pixels)
                                                  /                 \
                                    [2D Rabin-Karp Hash]       [Baker-Bird Algorithm]
                                   (Minimal memory footprint)  (Deterministic O(M * N) SLA)
```

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

When asked: *"How does the Baker-Bird algorithm solve two-dimensional pattern matching in linear time?"* deliver this defense:

> *"The Baker-Bird algorithm solves 2D pattern matching in strictly $\mathcal{O}(M \cdot N + R \cdot C \cdot |\Sigma|)$ linear time by decomposing the 2D grid into two orthogonal 1D automata.  
> First, it treats each row of the $R \times C$ pattern as an independent string and builds a flattened Aho-Corasick DFA over the distinct rows, assigning each distinct row an integer Token ID.  
> Second, it maps the pattern vertically into a sequence of row IDs and constructs a 1D KMP failure automaton over that sequence.  
> Third, as text scanlines are streamed in row-major order, each character transitions the Aho-Corasick DFA in $\mathcal{O}(1)$ time. At each column, if a row token is recognized, it advances an active KMP column state vector; if no token matches, the KMP state resets to zero immediately.  
> When any column KMP state reaches $R$, a complete 2D match is reported. By updating active column states in place, Baker-Bird achieves deterministic linear throughput while requiring only $\mathcal{O}(N)$ auxiliary memory."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: Core Reduction
- **Q:** How does Baker-Bird reduce two-dimensional pattern matching to one-dimensional string matching?
- **A:** It reduces the horizontal dimension by running an Aho-Corasick automaton across text rows to tokenize row matches into integer IDs, and reduces the vertical dimension by running 1D KMP down each column over the sequence of row IDs.

#### Card 2: Asymptotic Bounds
- **Q:** What are the exact time and auxiliary space complexities of the Baker-Bird algorithm?
- **A:** Preprocessing time is $\mathcal{O}(R \cdot C \cdot |\Sigma|)$, text scanning time is strictly $\Theta(M \cdot N)$, and auxiliary space is $\mathcal{O}(R \cdot C \cdot |\Sigma| + N)$ when streaming column states.

#### Card 3: The Zero-Reset Invariant
- **Q:** Why can `colStates[c]` be reset to 0 in $\mathcal{O}(1)$ whenever the horizontal row token is 0?
- **A:** Because every valid pattern row ID is $\ge 1$. Since $0 \notin D$, no non-empty prefix of pattern sequence $D$ can end with 0. A non-matching row token breaks consecutive vertical alignment instantly.

#### Card 4: Intermediate Matrix Elimination
- **Q:** Why is storing an intermediate $M \times N$ token matrix an anti-pattern?
- **A:** Storing the $M \times N$ matrix requires $\mathcal{O}(M \cdot N)$ memory (256 MB for $8192 \times 8192$), causing heap allocation and cache thrashing. Streaming the scanlines requires only an $\mathcal{O}(N)$ integer array ($32\text{ KB}$), which fits entirely inside the L1 CPU data cache.

#### Card 5: Amortized KMP Analysis
- **Q:** How is the $\mathcal{O}(M \cdot N)$ bound proven for column KMP updates if KMP can backtrack?
- **A:** In each column, the KMP state $k$ increments by at most 1 per row. Because $k \ge 0$, the total number of failure decrements over $M$ rows cannot exceed $M$. Summing across all $N$ columns yields at most $2 \cdot M \cdot N$ operations.

#### Card 6: Handling Identical Pattern Rows
- **Q:** How does Baker-Bird handle patterns with identical rows (e.g. Row 0 == Row 2)?
- **A:** Identical rows are assigned the exact same integer Token ID in the Aho-Corasick Trie. The vertical KMP automaton naturally processes identical integers in sequence $D = [1, 2, 1]$.

#### Card 7: Multi-Pattern Baker-Bird Extension
- **Q:** How does Baker-Bird generalize to searching for $K$ distinct $R \times C$ templates simultaneously?
- **A:** By using Aho-Corasick horizontally for all distinct row strings across all $K$ templates, and replacing the vertical 1D KMP automaton with a second Aho-Corasick automaton over the $K$ vertical sequences of row IDs. Total scan time remains $\mathcal{O}(M \cdot N)$.

#### Card 8: Cache Line Optimization
- **Q:** Why does row-major text traversal exhibit superior hardware mechanical sympathy?
- **A:** Adjacent characters in a scanline occupy contiguous memory addresses. The CPU hardware spatial prefetcher loads consecutive 64-byte cache lines ahead of execution, yielding 100% cache line utilization and zero pointer dereferencing overhead.

#### Card 9: Multi-Dimensional Induction
- **Q:** How does Baker-Bird generalize to $d$-dimensional hypercubes?
- **A:** By induction: use the $(d-1)$-dimensional matcher to assign scalar integer IDs to distinct $(d-1)$-dimensional slices, then run 1D KMP along the $d$-th dimension. Total time is $\mathcal{O}(\prod N_i + \prod L_i \cdot |\Sigma|)$.

#### Card 10: Comparison vs 2D Rabin-Karp
- **Q:** When is Baker-Bird preferred over 2D Rabin-Karp rolling hashes?
- **A:** When deterministic worst-case SLAs are mandatory (preventing hash collision degradation), when searching for multiple templates simultaneously, and when mission-critical systems cannot tolerate hash verification overhead.

---

### 7.3 Daily Verification Checklist

- [x] **5W1H Blueprint Mastered:** Articulated the Who, What, When, Where, Why, and How of 2D automaton reduction.
- [x] **Mathematical Proof Complete:** Proved $\mathcal{O}(M \cdot N + R \cdot C \cdot |\Sigma|)$ linear time via DFA flattening and column potential functions.
- [x] **Zero Heap Allocations Verified:** Implemented streaming column state buffers rented from `ArrayPool<int>.Shared`.
- [x] **Zero-Reset Optimization Integrated:** Verified instantaneous $\mathcal{O}(1)$ state clearance on non-matching row tokens.
- [x] **Mechanical Sympathy Confirmed:** Validated flat 1D transition array layouts against 64-byte CPU cache lines.
- [x] **Edge Cases Stress-Tested:** Validated $1 \times 1$, $1 \times C$, $R \times 1$, overlapping grids, and duplicate pattern rows.
- [x] **100 Randomized Trials Passed:** Verified 100% coordinate parity against 2D brute-force baselines.
- [x] **Multi-Pattern Generalization Understood:** Formulated horizontal AC + vertical AC for simultaneous multi-glyph recognition.
- [x] **60-Second Verbal Defense Rehearsed:** Delivered the technical synthesis drill fluently without notes.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 377 (Week 54)` |
| **Title** | Week 54 — Day 377: Two-Dimensional & Multi-Dimensional Pattern Matching (Baker-Bird) |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 54 Palindromic Trees Lyndon |
| **Direct Prerequisite** | [day-376-burrows-wheeler-transform-bwt-fm-index](day-376-burrows-wheeler-transform-bwt-fm-index.md) |
| **Primary Concrete Artifacts** | `struct`, `BakerBird2DMatcher`, `from`, `TrieNode` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `struct`, `BakerBird2DMatcher`, `from`, `TrieNode`.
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
| **Baseline Comparison** | Benchmark custom `struct`, `BakerBird2DMatcher`, `from`, `TrieNode` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
