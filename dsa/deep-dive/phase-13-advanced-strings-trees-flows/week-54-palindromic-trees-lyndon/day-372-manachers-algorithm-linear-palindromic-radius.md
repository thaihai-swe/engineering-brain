---
title: "Week 54 — Day 372: Manacher's Algorithm & Linear Palindromic Radius Invariant"
---

# Week 54 — Day 372: Manacher's Algorithm & Linear Palindromic Radius Invariant

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Palindromic Symmetry Challenge

A string $S[0 \dots N-1]$ over an alphabet $\Sigma$ is a **palindrome** if it reads identically forwards and backwards:
$$S[k] = S[N - 1 - k] \quad \forall k \in [0, N-1]$$
Palindromic subsegments form the structural foundation of numerous critical computational domains, including genomic sequence analysis (inverted repeats, hairpin pre-miRNA folds, and restriction enzyme target sites), linguistic morphology, data compression, and packet payload inspection.

```
                      THE PALINDROMIC LANDSCAPE
                      
       Odd Palindrome (Center: Character 'b')
              ┌───┬───┬───┬───┬───┬───┬───┐
              │ r │ a │ c │ e │ c │ a │ r │
              └───┴───┴───┴───┴───┴───┴───┘
                        ▲
                     Center C
             ◄─────── Radius R ───────►
             
       Even Palindrome (Center: Inter-character Boundary)
                  ┌───┬───┬───┬───┐
                  │ a │ b │ b │ a │
                  └───┴───┴───┴───┘
                        ▲
                 Virtual Center
```

#### The Combinatorial & Parity Obstacles

1. **Quadratic Explosion of Center Expansion:**  
   A string of length $N$ contains $\frac{N(N+1)}{2} = \Theta(N^2)$ candidate substrings. The naive algorithm evaluates palindromes by treating each of the $2N - 1$ potential centers (each single character and each inter-character boundary) and expanding outward symmetrically:
   $$\text{expand}(c_1, c_2) \implies \text{while } (S[l] == S[r]) \{ l--; r++; \}$$
   On degenerate inputs consisting of identical characters (e.g., $S = \text{"a"}^N$), every single expansion continues until reaching the string boundaries. The total number of character comparisons is:
   $$\sum_{i=1}^{N} i = \frac{N(N+1)}{2} = \Theta(N^2)$$
   For large datasets ($N = 10^5$), an $\mathcal{O}(N^2)$ approach requires approximately $5 \times 10^9$ operations, which immediately exceeds typical enterprise query SLAs and competitive execution time limits (e.g., 1.0s).

2. **The Parity Dichotomy & Branch Divergence:**  
   Palindromes manifest in two distinct topological classes:
   - **Odd Parity ($2k + 1$):** Centered on a concrete character index $c \in [0, N-1]$. The shortest non-trivial instance is length 1.
   - **Even Parity ($2k$):** Centered on an inter-character boundary $(c, c+1)$. The shortest non-trivial instance is length 2.
   
   Handling these two symmetries independently forces separate expansion functions, duplicative conditional branches, and off-by-one boundary risks. In high-performance CPU architectures, alternating between odd and even branch logic causes pipeline bubbles and instruction cache line bloat.

#### Glenn K. Manacher's Linear Discovery (1975)

In 1975, Glenn K. Manacher discovered that by exploiting the **mirror symmetry** of already processed palindromic substrings, one can eliminate redundant character comparisons entirely. Furthermore, by introducing a delimiter transformation, both odd and even palindromes can be unified into a single topological representation. Manacher's algorithm determines the maximum palindromic radius centered at **every** position in strictly $\mathcal{O}(N)$ time, performing at most $2N + 1$ successful character comparisons.

---

### 1.2 The 5W1H Executive Architecture Blueprint

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 5W1H EXECUTIVE ARCHITECTURE BLUEPRINT                                  │
├───────────────┬────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO        │ • The Candidate: Masters delimiter unification, tracks rightmost boundary R and center │
│               │   C, formulates the 4 mirror cases, and proves linear comparison bounds.               │
│               │ • The Interviewer: Tests depth of boundary invariant, probes for O(1) palindromic     │
│               │   range check derivation, and inspects zero-allocation memory discipline.             │
│               │ • The CLR / Hardware: Demands contiguous 1D flat int arrays for radius storage         │
│               │   (int[2N + 3]), leveraging 64-byte L1 cache line prefetching (16 ints/line).          │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT       │ • Linear Palindromic Engine operating on a padded array T of length 2N + 3.           │
│               │ • Delimiter Padding: Interleaves '#' and sentinels '^', '$' to unify odd/even parity.  │
│               │ • Radius Array P: P[i] stores the expansion radius of the maximal palindrome at i.    │
│               │ • Center-Radius Invariant: Maintains rightmost palindrome boundary R = C + P[C].       │
│               │ • Mirror Algebra: Inherits known radius from i' = 2C - i to initialize P[i].          │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN       │ • When to Use: Finding Longest Palindromic Substring (LPS) in O(N); counting all       │
│               │   palindromic substrings in O(N); O(1) range palindrome queries after precomputation;  │
│               │   identifying longest palindromic prefix or suffix (e.g., Shortest Palindrome).       │
│               │ • When to Avoid: Dynamic mutable strings with frequent insertions/deletions            │
│               │   (use Palindromic Tree or Suffix Automaton); streaming online queries without static │
│               │   buffers; multi-pattern palindromic factorization across disparate dictionaries.      │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE      │ • Physical Layout: Contiguous 32-bit integer array int[] _radius and char[] _padded.   │
│               │ • Systems: DNA inverted repeat / hairpin discovery; search typeahead lexical engines; │
│               │   obfuscated network signature inspection; computational linguistics phonetics.        │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY        │ • Reduces worst-case palindrome discovery from O(N^2) to strict, deterministic O(N).   │
│               │ • Guarantees at most 2N + 1 character comparisons across the entire string.            │
│               │ • Sentinel padding eliminates array boundary checks in inner expansion while loops.    │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW        │ • Step 1: Transform string S of length N into T = "^#" + s_0 + "#...#" + s_{N-1} + "#$"│
│               │ • Step 2: Initialize center C = 0, right boundary R = 0, radius array P[0..|T|-1] = 0. │
│               │ • Step 3: For i from 1 to |T|-2, set P[i] = min(R - i, P[2C - i]) if i < R else 0.     │
│               │ • Step 4: Expand P[i] while T[i + 1 + P[i]] == T[i - 1 - P[i]].                        │
│               │ • Step 5: If i + P[i] > R, update center C = i and right boundary R = i + P[i].        │
└───────────────┴────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.3 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`Preprocess(S, T)`** | Invariant: $T[0]=\text{'\^'}, T[2k+1]=\text{'\#'}, T[2k+2]=S[k], T[2N+1]=\text{'\#'}, T[2N+2]=\text{'\$'}$. Unifies odd and even palindromes. | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ scratch | Contiguous sequential memory writes; perfect SIMD loop unrolling candidate. |
| **`BuildRadiusTable()`** | Invariant: $\forall i \in [1, |T|-2], P[i] = \max \{ r \mid T[i-r \dots i+r] \text{ is palindrome} \}$. Total inner loop comparisons $\le 2N+1$. | $\mathcal{O}(N)$ deterministic | $\mathcal{O}(N)$ auxiliary | Linear streaming access on `int[]`; utilizes 64-byte L1 cache line prefetching. |
| **`GetLongestPalindromicSpan()`** | Identifies $\arg\max_i P[i]$. Invariant: Substring in $S$ starts at $(i - P[i])/2$ with length $P[i]$. | $\mathcal{O}(1)$ cached / $\mathcal{O}(N)$ scan | $\mathcal{O}(0)$ heap allocations | Zero allocation; returns a packed 16-byte `readonly record struct PalindromeSpan`. |
| **`CountTotalPalindromicSubstrings()`** | Invariant: Every center $i$ contributes exactly $\lfloor (P[i] + 1) / 2 \rfloor$ distinct palindromic subsegments in $S$. | $\mathcal{O}(N)$ scan / $\mathcal{O}(1)$ cached | $\mathcal{O}(0)$ heap allocations | Branchless summation loop: `total += (P[i] + 1) >> 1`; vectorized by RyuJIT. |
| **`IsPalindrome(start, length)`** | Center in $T$ is $c = 2 \cdot \text{start} + \text{length} + 1$. Substring $S[\text{start} \dots \text{start}+\text{length}-1]$ is palindrome iff $P[c] \ge \text{length}$. | $\mathcal{O}(1)$ deterministic | $\mathcal{O}(0)$ heap allocations | Exact single 32-bit array lookup; branchless arithmetic index evaluation. |
| **`GetLongestPalindromeRadiusAt(center, isEven)`**| Evaluates local maximal radius at original index $c$: odd center $i = 2c + 2$, even center $i = 2c + 3$. Returns $P[i]$. | $\mathcal{O}(1)$ deterministic | $\mathcal{O}(0)$ heap allocations | Direct indexed array read; zero cache miss if hot. |
| **`GetLongestPalindromicPrefix()`** | Maximum $P[i]$ satisfying $i - P[i] == 1$ (starts at index 0 of $S$). | $\mathcal{O}(N)$ scan | $\mathcal{O}(0)$ heap allocations | Single linear pass over flat array; critical for LeetCode 214 (Shortest Palindrome). |

---

### 1.4 Delimiter Padding Unification & Boundary Sentinels

The foundational innovation of Manacher's algorithm is transforming an arbitrary string $S$ of length $N$ into an augmented string $T$ of length $2N + 3$:

$$\mathcal{T}: \Sigma^N \to \left(\Sigma \cup \{\text{'\^'}, \text{'\$'}, \text{'\#'}\}\right)^{2N+3}$$

```
                           DELIMITER PADDING & SENTINEL LAYOUT
                           
    Original String S:   "a  b  a"   (Length N = 3)
                          0  1  2
    
    Padded String T:     "^  #  a  #  b  #  a  #  $"   (Length 2N + 3 = 9)
    Index in T:           0  1  2  3  4  5  6  7  8
                          │  │  │  │  │  │  │  │  │
    Start Sentinel ───────┘  │  │  │  │  │  │  │  └── End Sentinel
    Delimiter '#' ───────────┴──┼──┴──┼──┴──┼──┴───── Delimiter '#'
    Original Chars ─────────────┴─────┴─────┘
```

#### The Bijective Index Mapping

The transformation satisfies four structural invariants:
1. **Character Placement:** Every character $S[k]$ maps bijectively to index $2k + 2$ in $T$:
   $$S[k] \longleftrightarrow T[2k + 2] \quad \text{for } 0 \le k < N$$
2. **Boundary Placement:** Every inter-character boundary between $S[k-1]$ and $S[k]$ maps to delimiter index $2k + 1$ in $T$.
3. **Sentinels:** The unique sentinel character `^` is placed at index $0$, and `$` is placed at index $2N + 2$. Because `^`, `$`, and `#` are distinct from each other and do not exist in $\Sigma$, any outward expansion from any interior node will immediately fail when hitting a sentinel:
   $$T[0] = \text{'^'} \neq \text{'$'} = T[2N+2] \quad \text{and} \quad \forall c \in \Sigma, c \neq \text{'^'} \land c \neq \text{'$'}$$
   This eliminates explicit bounds checking (`l >= 0 && r < len`) from the inner expansion loop, removing two conditional branches per iteration.
4. **Length and Substring Mapping Equivalence:**  
   Let $P[i]$ denote the palindromic radius centered at index $i$ in $T$, defined as the number of matching positions extending outwards on each side:
   $$T[i - P[i] \dots i + P[i]] \text{ is a palindrome of length } 2P[i] + 1 \text{ in } T$$
   
   > [!IMPORTANT]
   > **The Palindrome Length Identity:**  
   > The value of the radius $P[i]$ in the transformed string $T$ is **strictly equal** to the length of the corresponding palindromic substring in the original string $S$:
   > $$\text{Length in } S = P[i]$$
   > Furthermore, the starting index in the original string $S$ is given by integer division:
   > $$\text{StartIndex in } S = \frac{i - P[i]}{2}$$

#### Proof of the Length Identity:
- **Case A: Odd Palindrome in $S$ (Centered at character $S[k]$).**  
  In $T$, the center is an even index $i = 2k + 2$. Since $T[i]$ is a character from $S$, the alternating pattern in $T$ implies that the palindrome $T[i - P[i] \dots i + P[i]]$ starts and ends with the delimiter `'#'`.  
  The subsegment in $T$ contains $P[i]$ delimiters and $P[i]$ original characters plus the center character. The total number of original characters is $\frac{(2P[i] + 1) - (P[i] + 1)}{1} = P[i]$.
- **Case B: Even Palindrome in $S$ (Centered at boundary between $S[k-1]$ and $S[k]$).**  
  In $T$, the center is an odd index $i = 2k + 1$ (a `'#'` delimiter). The palindrome $T[i - P[i] \dots i + P[i]]$ starts and ends with `'#'`. The number of original characters contained is $\frac{2P[i]}{2} = P[i]$.  
  Both cases yield an identical length $P[i]$.

---

### 1.5 Center-Radius Boundary Invariant & Mirror Algebra

Manacher's algorithm sweeps an index $i$ from $1$ to $|T| - 2$. As it proceeds, it maintains two critical global variables:
- **Center $C$:** The center index of the palindrome that currently has the rightmost reaching boundary in $T$.
- **Right Boundary $R$:** The rightmost boundary reached by the palindrome centered at $C$, defined as:
  $$R = C + P[C]$$
  (The palindrome centered at $C$ spans indices $[C - P[C], C + P[C]] = [2C - R, R]$).

```
                            THE MIRROR SYMMETRY WINDOW
                            
                     L = 2C - R                  R = C + P[C]
                         │                            │
                         ▼                            ▼
                 ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐
      Array T:   │   │   │ i'│   │   │ C │   │   │ i │   │
                 └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘
                           ▲           ▲           ▲
                           │◄── d ────►│◄── d ────►│
                           
                       Mirror Index Formula:  i' = 2C - i
```

#### Derivation of the Mirror Index $i'$:
Let $i$ be the current index under evaluation such that $C \le i < R$. Because the substring $T[L \dots R]$ is a palindrome centered at $C$, any position to the right of $C$ has an exact symmetric counterpart to the left of $C$.  
Let $d = i - C$ be the distance from center $C$ to $i$. The mirror position $i'$ lies at distance $d$ to the left of $C$:
$$i' = C - d = C - (i - C) = 2C - i$$

#### The Palindromic Reflection Theorem:
Because $T[L \dots R]$ is symmetric about $C$, for all offsets $\delta$ such that $C - \delta \ge L$ and $C + \delta \le R$:
$$T[C - \delta] = T[C + \delta]$$
Consequently, the local neighborhood around $i$ is identical to the inverted local neighborhood around $i'$, up to the boundary $R$.

---

### 1.6 The Four Mirror Cases (Exhaustive Proofs & ASCII Visualizations)

When computing $P[i]$, the algorithm queries the already calculated radius $P[i']$ of the mirror position $i' = 2C - i$. Four distinct geometric cases arise based on the relationship between the mirror's palindromic boundary and the global right boundary $R$.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                       THE FOUR MIRROR CASES                                            │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ Case 1: i + P[i'] < R  │ Mirror palindrome completely inside [L, R]. P[i] = P[i']. No expansion.      │
│ Case 2: i + P[i'] > R  │ Mirror palindrome extends beyond L. P[i] = R - i. No expansion.               │
│ Case 3: i + P[i'] == R │ Mirror palindrome touches L exactly. P[i] >= R - i. Explicit expansion needed.│
│ Case 4: i >= R         │ Current index at/outside boundary. P[i] = 0. Explicit expansion needed.       │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Case 1: Strict Interior Containment ($i + P[i'] < R$)

```
     L = 2C - R                                                 R
         │                                                      │
         ▼                                                      ▼
    ─────[──────────(─── i' ───)──────────── C ────────────(─── i ───)──────────]─────
                    ▲          ▲                           ▲         ▲
                    │◄─ P[i'] ─►│                           │◄─ P[i] ─►│
```

- **Condition:** The palindrome centered at $i'$ is strictly contained within $[L, R]$. Equivalently:
  $$i' - P[i'] > L \iff 2C - i - P[i'] > 2C - R \iff i + P[i'] < R$$
- **Formal Invariant:**
  $$P[i] = P[i']$$
- **Proof:**  
  Because the palindrome centered at $i'$ terminates strictly after $L$, the characters immediately bounding it ($T[i' - P[i'] - 1]$ and $T[i' + P[i'] + 1]$) lie entirely inside $[L, R]$. By definition of $P[i']$, these boundary characters mismatch:
  $$T[i' - P[i'] - 1] \neq T[i' + P[i'] + 1]$$
  By reflection across $C$:
  $$T[i - P[i'] - 1] = T[i' + P[i'] + 1] \quad \text{and} \quad T[i + P[i'] + 1] = T[i' - P[i'] - 1]$$
  Therefore:
  $$T[i - P[i'] - 1] \neq T[i + P[i'] + 1]$$
  The candidate palindrome at $i$ cannot expand beyond $P[i']$. Thus, $P[i] = P[i']$ exactly. **Zero character comparisons required.**

---

#### Case 2: Left Boundary Overflow ($i + P[i'] > R$)

```
             L = 2C - R                                         R
                 │                                              │
                 ▼                                              ▼
    ──────(──────[────── i' ──────)───────── C ────────────(────] i ────)────────
          ▲                       ▲                        ▲    ▲
          │◄─────── P[i'] ───────►│                        │◄───┤
                                                                R - i
```

- **Condition:** The palindrome centered at $i'$ extends strictly past the left boundary $L$:
  $$i' - P[i'] < L \iff i + P[i'] > R$$
- **Formal Invariant:**
  $$P[i] = R - i$$
- **Proof:**  
  The palindrome centered at $C$ extends up to $R$ and $L$. The characters just outside this boundary must mismatch, otherwise $C$'s radius would be larger:
  $$T[L - 1] \neq T[R + 1]$$
  Now consider the symmetry of $i'$: its palindrome extends beyond $L$, meaning that the character at $L - 1$ matches its symmetric counterpart around $i'$:
  $$T[L - 1] = T[i' - (i' - L + 1)] = T[i' + (i' - L + 1)]$$
  Since $i' + (i' - L + 1) = 2i' - L + 1 = 2(2C - i) - (2C - R) + 1 = 2C - 2i + R + 1$, its reflection around $C$ lands at:
  $$2C - (2C - 2i + R + 1) = 2i - R - 1$$
  However, looking at the right boundary of $i$ at distance $R - i + 1$:
  $$i + (R - i + 1) = R + 1$$
  Its counterpart to the left of $i$ is:
  $$i - (R - i + 1) = 2i - R - 1$$
  By symmetry across $C$, $T[2i - R - 1] = T[L - 1]$. But we established that $T[L - 1] \neq T[R + 1]$. Therefore:
  $$T[i - (R - i + 1)] \neq T[i + (R - i + 1)]$$
  The palindrome at $i$ cannot extend to radius $R - i + 1$. Thus, $P[i] = R - i$ strictly. **Zero character comparisons required.**

---

#### Case 3: Boundary Collision ($i + P[i'] == R$)

```
             L = 2C - R                                         R
                 │                                              │
                 ▼                                              ▼
    ─────────────[────── i' ──────)───────── C ────────────(────] i ────?────────
                 ▲                ▲                        ▲    ▲       ▲
                 │◄──── P[i'] ───►│                        │◄───┴───────┤
                                                                 P[i] >= R - i
```

- **Condition:** The mirror's palindrome touches the left boundary $L$ exactly:
  $$i' - P[i'] = L \iff i + P[i'] = R$$
- **Formal Invariant:**
  $$P[i] \ge R - i$$
- **Proof:**  
  Within the window $[L, R]$, the substring around $i$ matches the substring around $i'$ perfectly, ensuring $P[i] \ge R - i$. However, the characters beyond $R$ (i.e., $T[R+1], T[R+2], \dots$) have **never been compared** against the characters preceding $i - (R - i)$.  
  The mirror $i'$ provides no information regarding characters beyond $R$. Therefore, $P[i]$ must be initialized to $R - i$ and then explicitly expanded character-by-character using the inner while loop.

---

#### Case 4: Complete External Disjunction ($i \ge R$)

```
                                              R                 i
                                              │                 │
                                              ▼                 ▼
    ──────────────────────────────────────────]─────────────────?────────────────
                                                                P[i] >= 0
```

- **Condition:** The current index $i$ is at or beyond the rightmost reach $R$.
- **Formal Invariant:**
  $$P[i] \ge 0$$
- **Proof:**  
  Index $i$ falls outside the symmetric protection of center $C$. No prior palindromic information applies. We initialize $P[i] = 0$ and expand explicitly.

---

### 1.7 Formal Proof of Strictly $\mathcal{O}(N)$ Amortized Runtime

To prove that Manacher's algorithm runs in strictly $\mathcal{O}(N)$ deterministic time, we analyze the total number of character comparisons executed by the inner loop:
```csharp
while (T[i + 1 + P[i]] == T[i - 1 - P[i]])
{
    P[i]++;
}
```

#### Amortized Potential Function Formulation
Let $\Phi$ be the system potential function defined by the rightmost boundary $R$:
$$\Phi(i) = R$$
Notice the following properties:
1. $R$ begins at $0$ and never decreases ($R$ is monotonically non-decreasing).
2. The maximum value $R$ can ever achieve is the index of the end sentinel: $|T| - 1 = 2N + 2$.
3. Total possible increments to $R$ across the entire algorithm cannot exceed $2N + 2$.

Now, classify every comparison into two disjoint categories:

```
                          CHARACTER COMPARISON BREAKDOWN
                          
                       Total Inner Loop Comparisons
                                    │
                     ┌──────────────┴──────────────┐
                     ▼                             ▼
           Successful Comparisons         Failed Comparisons
           (T[left] == T[right])         (T[left] != T[right])
                     │                             │
                     ▼                             ▼
           Advances R by >= 1             Terminates while loop
           Total <= 2N + 2                At most 1 per outer index i
                                          Total <= 2N + 1
```

1. **Successful Character Comparisons ($T[i + 1 + P[i]] == T[i - 1 - P[i]]$):**  
   Each successful match increments $P[i]$ by $1$.
   - When does the inner loop execute a comparison? Only when $i + P[i] \ge R$.
   - Once $P[i]$ is incremented, the new candidate right boundary becomes $i + P[i] > R$.
   - At the conclusion of the expansion, if $i + P[i] > R$, the algorithm updates $R = i + P[i]$ and $C = i$.
   - Consequently, **every successful comparison advances the global right boundary $R$ by at least 1**.
   - Because $R \le 2N + 2$, the total number of successful comparisons over the entire execution is strictly bounded by:
     $$\mathcal{C}_{\text{success}} \le 2N + 2$$

2. **Failed Character Comparisons ($T[i + 1 + P[i]] \neq T[i - 1 - P[i]]$):**  
   When a comparison fails, the `while` loop condition evaluates to false, terminating the expansion for that index $i$.
   - The loop does not execute again for that specific value of $i$.
   - Since the outer loop index $i$ ranges from $1$ to $|T| - 2 = 2N + 1$, the inner loop can fail at most once per outer iteration.
   - Therefore, the total number of failed comparisons is strictly bounded by:
     $$\mathcal{C}_{\text{failed}} \le 2N + 1$$

#### Total Comparison Bound
Summing both bounds yields:
$$\mathcal{C}_{\text{total}} = \mathcal{C}_{\text{success}} + \mathcal{C}_{\text{failed}} \le (2N + 2) + (2N + 1) = 4N + 3 = \mathcal{O}(N)$$

Because the outer loop runs exactly $2N + 1$ iterations and every operation outside the inner comparison loop runs in $\mathcal{O}(1)$ time, the total running time of Manacher's algorithm is strictly $\Theta(N)$ in the worst case. There is no input that can degrade this algorithm to quadratic performance.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, runnable C# (.NET 8+) implementation of `ManacherPalindromeEngine`. It features:
- Delimiter padding unification with boundary sentinels `^` and `$` to eliminate range checks.
- Contiguous 1D flat integer array layout (`int[] _radius`) for CPU cache locality.
- Zero heap allocations on query hot paths utilizing `ReadOnlySpan<char>` and stack-allocated value types.
- $\mathcal{O}(1)$ range palindrome validity queries via index midpoint arithmetic.
- Arithmetic overflow protection and defensive argument validation.
- Complete self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace AdvancedStringAlgorithms.Manacher
{
    /// <summary>
    /// Represents the span coordinates of a palindromic substring within the original source text.
    /// Packed into a 16-byte readonly struct for zero-allocation value semantics.
    /// </summary>
    public readonly record struct PalindromeSpan(int StartIndex, int Length)
    {
        /// <summary>
        /// Gets an empty palindrome span representing a null or non-existent match.
        /// </summary>
        public static PalindromeSpan Empty => new(0, 0);

        /// <summary>
        /// Gets a value indicating whether this span represents a valid non-empty range.
        /// </summary>
        public bool IsEmpty => Length <= 0;

        /// <summary>
        /// Gets the exclusive end index in the original text (StartIndex + Length).
        /// </summary>
        public int EndIndex => StartIndex + Length;

        public override string ToString() => $"[Span: Start={StartIndex}, Length={Length}, End={EndIndex}]";
    }

    /// <summary>
    /// Production-Level Manacher Palindromic Radius Engine.
    /// Computes the linear palindromic radius table over an augmented sentinel array in strict O(N) time.
    /// Provides zero-allocation span-based queries, O(1) range palindromicity checks,
    /// and total palindrome counting.
    /// </summary>
    public sealed class ManacherPalindromeEngine
    {
        private const char StartSentinel = '^';
        private const char Delimiter = '#';
        private const char EndSentinel = '$';

        private readonly int _originalLength;
        private readonly char[] _transformed;
        private readonly int[] _radius;
        private PalindromeSpan _longestSpan;
        private long _totalPalindromes;
        private bool _isCalculated;

        /// <summary>
        /// Gets the length of the original source text.
        /// </summary>
        public int OriginalLength => _originalLength;

        /// <summary>
        /// Gets the length of the augmented sentinel-padded array (|T| = 2N + 3).
        /// </summary>
        public int TransformedLength => _transformed.Length;

        /// <summary>
        /// Initializes a new instance of the <see cref="ManacherPalindromeEngine"/> class
        /// and precomputes the palindromic radius array in linear O(N) time.
        /// </summary>
        /// <param name="text">The source text to analyze.</param>
        public ManacherPalindromeEngine(ReadOnlySpan<char> text)
        {
            _originalLength = text.Length;

            if (_originalLength == 0)
            {
                _transformed = [StartSentinel, Delimiter, EndSentinel];
                _radius = new int[3];
                _longestSpan = PalindromeSpan.Empty;
                _totalPalindromes = 0;
                _isCalculated = true;
                return;
            }

            // Checked arithmetic protects against integer overflow on extreme buffer allocations
            int transformedLength = checked(2 * _originalLength + 3);
            _transformed = new char[transformedLength];
            _radius = new int[transformedLength];

            PreprocessPadded(text, _transformed);
            BuildRadiusTable();
        }

        /// <summary>
        /// Constructs the sentinel-padded transformation T: "^#" + s[0] + "#...#" + s[N-1] + "#$".
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static void PreprocessPadded(ReadOnlySpan<char> source, Span<char> destination)
        {
            destination[0] = StartSentinel;
            destination[1] = Delimiter;

            int destIndex = 2;
            for (int i = 0; i < source.Length; i++)
            {
                destination[destIndex++] = source[i];
                destination[destIndex++] = Delimiter;
            }

            destination[destIndex] = EndSentinel;
        }

        /// <summary>
        /// Executes Manacher's Algorithm to construct the radius table in deterministic O(N) time.
        /// Maintains rightmost boundary R and center C, using the 4 mirror reflection cases.
        /// </summary>
        private void BuildRadiusTable()
        {
            int center = 0;
            int rightBoundary = 0;
            int maxRadius = 0;
            int maxCenterIndex = 0;
            long totalCount = 0;

            int n = _transformed.Length;

            for (int i = 1; i < n - 1; i++)
            {
                int mirrorIndex = 2 * center - i;

                // Step 1: Initialize radius using the Center-Radius Boundary Invariant
                if (rightBoundary > i)
                {
                    // Case 1, Case 2, and Case 3 bound
                    int distanceToBoundary = rightBoundary - i;
                    int mirrorRadius = _radius[mirrorIndex];
                    _radius[i] = (distanceToBoundary < mirrorRadius) ? distanceToBoundary : mirrorRadius;
                }
                else
                {
                    // Case 4: i is at or beyond rightBoundary
                    _radius[i] = 0;
                }

                // Step 2: Explicit expansion outward from center i.
                // Boundary sentinels ('^' at 0, '$' at n-1) strictly prevent array out-of-bounds.
                while (_transformed[i + 1 + _radius[i]] == _transformed[i - 1 - _radius[i]])
                {
                    _radius[i]++;
                }

                // Step 3: Advance global rightmost boundary R and center C if boundary exceeded
                if (i + _radius[i] > rightBoundary)
                {
                    center = i;
                    rightBoundary = i + _radius[i];
                }

                // Step 4: Track maximum palindrome and accumulate total palindromic substrings
                if (_radius[i] > maxRadius)
                {
                    maxRadius = _radius[i];
                    maxCenterIndex = i;
                }

                // Each center i contributes (radius[i] + 1) / 2 palindromic substrings in S
                totalCount += (_radius[i] + 1) / 2;
            }

            int longestStart = (maxCenterIndex - maxRadius) / 2;
            _longestSpan = new PalindromeSpan(longestStart, maxRadius);
            _totalPalindromes = totalCount;
            _isCalculated = true;
        }

        /// <summary>
        /// Retrieves the coordinates of the Longest Palindromic Substring (LPS).
        /// Runs in strictly O(1) time without heap allocations.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public PalindromeSpan GetLongestPalindromicSpan()
        {
            Debug.Assert(_isCalculated, "Radius table must be calculated.");
            return _longestSpan;
        }

        /// <summary>
        /// Slices and returns the Longest Palindromic Substring directly from the provided original span.
        /// Guarantees zero heap allocations.
        /// </summary>
        /// <param name="originalText">The original text matching this engine instance.</param>
        /// <returns>A read-only span slice containing the longest palindromic substring.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public ReadOnlySpan<char> GetLongestPalindromicSubstring(ReadOnlySpan<char> originalText)
        {
            if (_originalLength == 0)
            {
                return ReadOnlySpan<char>.Empty;
            }

            if (originalText.Length != _originalLength)
            {
                throw new ArgumentException(
                    $"Original text length ({originalText.Length}) does not match initialized engine length ({_originalLength}).",
                    nameof(originalText));
            }

            return originalText.Slice(_longestSpan.StartIndex, _longestSpan.Length);
        }

        /// <summary>
        /// Returns the total count of palindromic substrings (including single characters) present in the text.
        /// Runs in strictly O(1) time after construction.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long CountTotalPalindromicSubstrings()
        {
            Debug.Assert(_isCalculated, "Radius table must be calculated.");
            return _totalPalindromes;
        }

        /// <summary>
        /// Checks whether the arbitrary subsegment S[startIndex .. startIndex + length - 1] is a palindrome.
        /// Executes in strictly O(1) time with zero allocations via the midpoint index formula:
        /// center = 2 * startIndex + length + 1.
        /// </summary>
        /// <param name="startIndex">The 0-based starting index in the original text.</param>
        /// <param name="length">The length of the candidate subsegment.</param>
        /// <returns>True if the subsegment is a valid palindrome; otherwise, false.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool IsPalindrome(int startIndex, int length)
        {
            if (length <= 0)
            {
                return true;
            }

            if (startIndex < 0 || startIndex + length > _originalLength)
            {
                throw new ArgumentOutOfRangeException(
                    nameof(startIndex),
                    $"Range [{startIndex}..{startIndex + length}] is out of bounds for string of length {_originalLength}.");
            }

            // Map [startIndex .. startIndex + length - 1] to center index in T
            int centerInT = 2 * startIndex + length + 1;
            return _radius[centerInT] >= length;
        }

        /// <summary>
        /// Retrieves the radius of the maximal palindrome centered at the specified original character or boundary.
        /// </summary>
        /// <param name="originalIndex">The 0-based index in the original text.</param>
        /// <param name="isEven">True to evaluate boundary after originalIndex; false to evaluate character at originalIndex.</param>
        /// <returns>The maximal palindrome length centered at this location.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetLongestPalindromeRadiusAt(int originalIndex, bool isEven)
        {
            if (originalIndex < 0 || originalIndex >= _originalLength)
            {
                throw new ArgumentOutOfRangeException(nameof(originalIndex));
            }

            int centerInT = isEven ? (2 * originalIndex + 3) : (2 * originalIndex + 2);
            return _radius[centerInT];
        }

        /// <summary>
        /// Computes the length of the longest palindromic prefix of the string.
        /// A palindrome in T is a prefix of S if and only if i - radius[i] == 1.
        /// </summary>
        public int GetLongestPalindromicPrefixLength()
        {
            if (_originalLength == 0)
            {
                return 0;
            }

            int maxPrefixLen = 0;
            for (int i = 1; i < _transformed.Length - 1; i++)
            {
                if (i - _radius[i] == 1)
                {
                    if (_radius[i] > maxPrefixLen)
                    {
                        maxPrefixLen = _radius[i];
                    }
                }
            }

            return maxPrefixLen;
        }

        /// <summary>
        /// Computes the length of the longest palindromic suffix of the string.
        /// A palindrome in T is a suffix of S if and only if i + radius[i] == 2N + 1.
        /// </summary>
        public int GetLongestPalindromicSuffixLength()
        {
            if (_originalLength == 0)
            {
                return 0;
            }

            int targetBoundary = 2 * _originalLength + 1;
            int maxSuffixLen = 0;

            for (int i = 1; i < _transformed.Length - 1; i++)
            {
                if (i + _radius[i] == targetBoundary)
                {
                    if (_radius[i] > maxSuffixLen)
                    {
                        maxSuffixLen = _radius[i];
                    }
                }
            }

            return maxSuffixLen;
        }

        /// <summary>
        /// Internal diagnostic method exposing the computed radius table for verification.
        /// </summary>
        internal ReadOnlySpan<int> GetRawRadiusTable() => _radius;
    }

    /// <summary>
    /// Self-validating test harness demonstrating engine execution across canonical,
    /// degenerate, and stress test workloads.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 RUNNING MANACHER PALINDROME ENGINE VERIFICATION HARNESS");
            Console.WriteLine("==================================================================");

            TestOddPalindromes();
            TestEvenPalindromes();
            TestRepetitiveString();
            TestCompletelyDistinctString();
            TestSingleAndEmptyString();
            TestRangePalindromeQueries();
            TestPrefixAndSuffixExtraction();
            TestComprehensiveStress();

            Console.WriteLine("==================================================================");
            Console.WriteLine("✅ ALL HARNESS VERIFICATION SUITES PASSED FLAWLESSLY!");
            Console.WriteLine("==================================================================");
        }

        private static void TestOddPalindromes()
        {
            Console.Write("Testing odd palindromes ('babad', 'racecar')... ");

            string s1 = "babad";
            var engine1 = new ManacherPalindromeEngine(s1.AsSpan());
            var span1 = engine1.GetLongestPalindromicSpan();
            string lps1 = s1.Substring(span1.StartIndex, span1.Length);
            Debug.Assert(lps1 == "bab" || lps1 == "aba", $"Expected 'bab' or 'aba', got {lps1}");
            Debug.Assert(engine1.CountTotalPalindromicSubstrings() == 7, $"Expected 7, got {engine1.CountTotalPalindromicSubstrings()}");

            string s2 = "racecar";
            var engine2 = new ManacherPalindromeEngine(s2.AsSpan());
            var span2 = engine2.GetLongestPalindromicSpan();
            string lps2 = s2.Substring(span2.StartIndex, span2.Length);
            Debug.Assert(lps2 == "racecar", $"Expected 'racecar', got {lps2}");
            Debug.Assert(engine2.CountTotalPalindromicSubstrings() == 10, $"Expected 10, got {engine2.CountTotalPalindromicSubstrings()}");

            Console.WriteLine("PASSED.");
        }

        private static void TestEvenPalindromes()
        {
            Console.Write("Testing even palindromes ('cbbd', 'noon', 'abba')... ");

            string s1 = "cbbd";
            var engine1 = new ManacherPalindromeEngine(s1.AsSpan());
            var span1 = engine1.GetLongestPalindromicSpan();
            string lps1 = s1.Substring(span1.StartIndex, span1.Length);
            Debug.Assert(lps1 == "bb", $"Expected 'bb', got {lps1}");
            Debug.Assert(engine1.CountTotalPalindromicSubstrings() == 5, $"Expected 5, got {engine1.CountTotalPalindromicSubstrings()}");

            string s2 = "noon";
            var engine2 = new ManacherPalindromeEngine(s2.AsSpan());
            var span2 = engine2.GetLongestPalindromicSpan();
            string lps2 = s2.Substring(span2.StartIndex, span2.Length);
            Debug.Assert(lps2 == "noon", $"Expected 'noon', got {lps2}");
            Debug.Assert(engine2.CountTotalPalindromicSubstrings() == 6, $"Expected 6, got {engine2.CountTotalPalindromicSubstrings()}");

            string s3 = "abba";
            var engine3 = new ManacherPalindromeEngine(s3.AsSpan());
            var span3 = engine3.GetLongestPalindromicSpan();
            string lps3 = s3.Substring(span3.StartIndex, span3.Length);
            Debug.Assert(lps3 == "abba", $"Expected 'abba', got {lps3}");
            Debug.Assert(engine3.CountTotalPalindromicSubstrings() == 6, $"Expected 6, got {engine3.CountTotalPalindromicSubstrings()}");

            Console.WriteLine("PASSED.");
        }

        private static void TestRepetitiveString()
        {
            Console.Write("Testing homogeneous repetitive string ('aaaaa')... ");

            string s = "aaaaa";
            var engine = new ManacherPalindromeEngine(s.AsSpan());
            var span = engine.GetLongestPalindromicSpan();
            Debug.Assert(span.Length == 5 && span.StartIndex == 0, $"Expected full string, got length {span.Length}");
            // Palindromes in a^5: 5 of len 1, 4 of len 2, 3 of len 3, 2 of len 4, 1 of len 5 = 15 total
            Debug.Assert(engine.CountTotalPalindromicSubstrings() == 15, $"Expected 15, got {engine.CountTotalPalindromicSubstrings()}");

            Console.WriteLine("PASSED.");
        }

        private static void TestCompletelyDistinctString()
        {
            Console.Write("Testing anti-palindromic string ('abcdef')... ");

            string s = "abcdef";
            var engine = new ManacherPalindromeEngine(s.AsSpan());
            var span = engine.GetLongestPalindromicSpan();
            Debug.Assert(span.Length == 1, $"Expected length 1, got {span.Length}");
            Debug.Assert(engine.CountTotalPalindromicSubstrings() == 6, $"Expected 6, got {engine.CountTotalPalindromicSubstrings()}");

            Console.WriteLine("PASSED.");
        }

        private static void TestSingleAndEmptyString()
        {
            Console.Write("Testing edge cases (empty and single character)... ");

            string empty = "";
            var emptyEngine = new ManacherPalindromeEngine(empty.AsSpan());
            Debug.Assert(emptyEngine.GetLongestPalindromicSpan().IsEmpty, "Empty text must return empty span.");
            Debug.Assert(emptyEngine.CountTotalPalindromicSubstrings() == 0, "Empty text has 0 palindromes.");

            string single = "z";
            var singleEngine = new ManacherPalindromeEngine(single.AsSpan());
            var singleSpan = singleEngine.GetLongestPalindromicSpan();
            Debug.Assert(singleSpan.Length == 1 && singleSpan.StartIndex == 0, "Single character must have LPS of 1.");
            Debug.Assert(singleEngine.CountTotalPalindromicSubstrings() == 1, "Single character has 1 palindrome.");

            Console.WriteLine("PASSED.");
        }

        private static void TestRangePalindromeQueries()
        {
            Console.Write("Testing O(1) range palindrome queries across all substrings... ");

            string text = "abacabadaba";
            var engine = new ManacherPalindromeEngine(text.AsSpan());

            for (int i = 0; i < text.Length; i++)
            {
                for (int len = 1; len <= text.Length - i; len++)
                {
                    bool expected = IsPalindromeNaive(text, i, len);
                    bool actual = engine.IsPalindrome(i, len);
                    Debug.Assert(expected == actual,
                        $"Mismatch at [{i}..{i + len - 1}] ('{text.Substring(i, len)}'): expected {expected}, got {actual}");
                }
            }

            Console.WriteLine("PASSED.");
        }

        private static void TestPrefixAndSuffixExtraction()
        {
            Console.Write("Testing prefix and suffix palindrome extraction... ");

            string s = "aacecaaa";
            var engine = new ManacherPalindromeEngine(s.AsSpan());
            int prefixLen = engine.GetLongestPalindromicPrefixLength();
            Debug.Assert(prefixLen == 7, $"Expected 7 ('aacecaa'), got {prefixLen}");

            string s2 = "banana";
            var engine2 = new ManacherPalindromeEngine(s2.AsSpan());
            int suffixLen = engine2.GetLongestPalindromicSuffixLength();
            Debug.Assert(suffixLen == 5, $"Expected 5 ('anana'), got {suffixLen}");

            Console.WriteLine("PASSED.");
        }

        private static void TestComprehensiveStress()
        {
            Console.Write("Executing stress test with 2,000 characters... ");

            var rng = new Random(42);
            char[] chars = new char[2000];
            for (int i = 0; i < chars.Length; i++)
            {
                chars[i] = (char)('a' + rng.Next(4)); // 4-letter alphabet guarantees dense palindromes
            }

            string text = new(chars);
            var engine = new ManacherPalindromeEngine(text.AsSpan());
            var lpsSpan = engine.GetLongestPalindromicSpan();
            Debug.Assert(lpsSpan.Length >= 4, "Longest palindrome in dense alphabet must be non-trivial.");

            // Spot-check 1,000 random subsegments
            for (int k = 0; k < 1000; k++)
            {
                int start = rng.Next(text.Length);
                int maxLen = Math.Min(100, text.Length - start);
                int length = rng.Next(1, maxLen + 1);

                bool expected = IsPalindromeNaive(text, start, length);
                bool actual = engine.IsPalindrome(start, length);
                Debug.Assert(expected == actual, "Stress spot-check mismatch.");
            }

            Console.WriteLine("PASSED.");
        }

        private static bool IsPalindromeNaive(string s, int start, int len)
        {
            int l = start;
            int r = start + len - 1;
            while (l < r)
            {
                if (s[l] != s[r])
                {
                    return false;
                }
                l++;
                r--;
            }
            return true;
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Mathematical Complexity Formal Derivations

#### Space Complexity Proof:
- **Padded String Storage:** The transformed array $T$ has length $|T| = 2N + 3$. Each element is a 16-bit UTF-16 character (2 bytes):
  $$\mathcal{M}_T = (2N + 3) \times 2\text{ bytes} = 4N + 6\text{ bytes}$$
- **Radius Array Storage:** The integer radius array $P$ has length $|T| = 2N + 3$. Each element is a signed 32-bit integer (4 bytes):
  $$\mathcal{M}_P = (2N + 3) \times 4\text{ bytes} = 8N + 12\text{ bytes}$$
- **Total Auxiliary Footprint:**
  $$\mathcal{M}_{\text{total}} = 12N + 18\text{ bytes} = \mathcal{O}(N)$$
- **Comparative Economy:**  
  Consider an input string of $1\text{ MB}$ ($N = 10^6$ characters):
  - Ukkonen's Suffix Tree: Requires explicit node allocations, edge offsets, and suffix links, consuming $\approx 64\text{ MB}$.
  - Suffix Automaton (SAM): Requires state objects and alphabet transition maps, consuming $\approx 32\text{ MB}$.
  - Manacher Palindrome Engine: Consumes only $12\text{ MB}$ in contiguous flat arrays.

#### Query Time Invariants:
1. **Longest Palindromic Substring (LPS):**  
   The maximal radius $\max P[i]$ is identified during the initial construction loop. Querying the resulting `PalindromeSpan` takes strictly $\mathcal{O}(1)$ time. Slicing via `ReadOnlySpan<char>.Slice()` performs pointer arithmetic and executes in $\mathcal{O}(1)$ time with zero heap allocations.
2. **Arbitrary Subsegment Palindromicity Check (`IsPalindrome`):**  
   For any candidate substring $S[\text{start} \dots \text{start} + \text{length} - 1]$, its exact center in $T$ is computed arithmetically:
   $$\text{center} = 2 \cdot \text{start} + \text{length} + 1$$
   The check requires exactly one array lookup (`_radius[center] >= length`). Execution is strictly $\mathcal{O}(1)$ with no loop iterations.
3. **Total Substring Palindrome Count:**  
   The cumulative count $\sum \lfloor (P[i] + 1) / 2 \rfloor$ is tracked during construction, answering queries in strictly $\mathcal{O}(1)$ time.

---

### 3.2 Systems & Hardware Sympathy Architecture

#### 1. L1 Data Cache Line Density & Prefetching
On modern x86-64 (Intel Core / AMD Zen) and ARM64 (Apple Silicon, Neoverse) microarchitectures, the L1 Data Cache operates with a standard cache line size of $64\text{ bytes}$.

```
                      64-BYTE L1 CACHE LINE PACKING
                      
     ┌───────────────────────────────────────────────────────────────┐
     │  P[i]  │ P[i+1] │ P[i+2] │ P[i+3] │ ...... │ P[i+14]│ P[i+15]│
     └───────────────────────────────────────────────────────────────┘
     ◄────────────────────── 64 Bytes (16 x Int32) ──────────────────►
```

- **Contiguous Int32 Array:** Packing 32-bit integers contiguously guarantees that **16 consecutive radii** reside within a single cache line.
- **Sequential Spatial Locality:** The outer loop increments $i$ strictly linearly: $i \leftarrow i + 1$. The CPU hardware stream prefetcher detects the monotonic stride and pre-loads subsequent cache lines from L2/L3 into L1 before the core requests them, reducing cache miss latency to near zero.
- **Comparison to Node Pointers:** Linked node structures (e.g., node-based trees) incur pointer dereferencing delays ($\approx 200\text{ cycles}$ per L3 miss). A flat array access guarantees deterministic single-cycle L1 hits.

#### 2. Branch Predictability & Sentinel Elimination
The inner while loop expands palindromic radii:
```csharp
while (_transformed[i + 1 + _radius[i]] == _transformed[i - 1 - _radius[i]])
{
    _radius[i]++;
}
```
1. **Sentinel Guard Removal:** Traditional expansion requires:
   ```csharp
   while (left >= 0 && right < length && s[left] == s[right])
   ```
   This introduces two compound conditional branches (`left >= 0` and `right < length`) per comparison. Because `StartSentinel = '^'` and `EndSentinel = '$'` can never match any character or each other, the loop is guaranteed to terminate before exceeding array bounds. This strips $2$ branch instructions per comparison.
2. **Branch Predictor Warmth in Cases 1 and 2:**  
   In Case 1 ($i + P[i'] < R$) and Case 2 ($i + P[i'] > R$), the theoretical proof guarantees that the character immediately following the candidate radius mismatches. The CPU branch predictor rapidly learns that the while loop condition evaluates to false on the very first evaluation, avoiding branch misprediction pipeline flushes.

#### 3. Zero-Allocation Query Discipline
By accepting `ReadOnlySpan<char>` and returning a value-type `PalindromeSpan` or a sliced span, the query engine generates **zero garbage collector (GC) allocations**. In high-throughput microservices (e.g., ASP.NET Core request processing pipelines handling 100,000 RPS), eliminating heap allocations prevents Gen 0 collections and maintains predictable p99.9 latency under memory pressure.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: String `"babad"` (Odd Palindrome)

Let $S = \text{"babad"}$ with length $N = 5$.  
The sentinel-padded string is:
$$T = \text{"\text{\textasciicircum}\#b\#a\#b\#a\#d\#\$"}$$
Length $|T| = 2(5) + 3 = 13$.

```
                              INDEX COORDINATES FOR "babad"
                              
     Index i:   0   1   2   3   4   5   6   7   8   9  10  11  12
     T[i]:      ^   #   b   #   a   #   b   #   a   #   d   #   $
```

#### Step-by-Step Execution Trace Table:

| $i$ | $T[i]$ | Old $C$ | Old $R$ | $i'$ | Mirror Case | $P_{\text{init}}$ | Expansions | $P[i]$ | New $C$ | New $R$ | Action / Rationale |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---|
| **1** | `#` | 0 | 0 | -1 | **Case 4** ($i \ge R$) | 0 | 0 | **0** | 0 | 0 | $T[0]\text{('^')} \neq T[2]\text{('b')}$. Loop breaks. |
| **2** | `b` | 0 | 0 | 0 | **Case 4** ($i \ge R$) | 0 | 1 | **1** | 2 | 3 | $T[1]\text{('\#')} == T[3]\text{('\#')}$. $R$ updated to $2 + 1 = 3$. |
| **3** | `#` | 2 | 3 | 1 | **Case 4** ($i \ge R$) | 0 | 0 | **0** | 2 | 3 | $i = 3 \ge R$. $T[2]\text{('b')} \neq T[4]\text{('a')}$. |
| **4** | `a` | 2 | 3 | 0 | **Case 4** ($i \ge R$) | 0 | 3 | **3** | 4 | 7 | Expands 3 times: `#`, `b`, `#`. $R$ updated to $4 + 3 = 7$. |
| **5** | `#` | 4 | 7 | 3 | **Case 1** ($i + P[i'] < R$) | 0 | 0 | **0** | 4 | 7 | $i'=3, P[3]=0. 5 + 0 < 7 \implies P[5]=0$ directly. |
| **6** | `b` | 4 | 7 | 2 | **Case 3** ($i + P[i'] == R$)| 1 | 2 | **3** | 6 | 9 | $i'=2, P[2]=1. 6 + 1 = 7 == R$. Expands past $R$ to 3. New $R = 9$. |
| **7** | `#` | 6 | 9 | 5 | **Case 1** ($i + P[i'] < R$) | 0 | 0 | **0** | 6 | 9 | $i'=5, P[5]=0. 7 + 0 < 9 \implies P[7]=0$ directly. |
| **8** | `a` | 6 | 9 | 4 | **Case 2** ($i + P[i'] > R$) | 1 | 0 | **1** | 6 | 9 | $i'=4, P[4]=3. 8 + 3 = 11 > 9 \implies P[8] = 9 - 8 = 1$. |
| **9** | `#` | 6 | 9 | 3 | **Case 4** ($i \ge R$) | 0 | 0 | **0** | 6 | 9 | $i = 9 \ge R$. $T[8]\text{('a')} \neq T[10]\text{('d')}$. |
| **10**| `d` | 6 | 9 | 2 | **Case 4** ($i \ge R$) | 0 | 1 | **1** | 10 | 11 | $T[9]\text{('\#')} == T[11]\text{('\#')}$. $R$ updated to $10 + 1 = 11$. |
| **11**| `#` | 10 | 11| 9 | **Case 4** ($i \ge R$) | 0 | 0 | **0** | 10 | 11 | $T[10]\text{('d')} \neq T[12]\text{('\$')}$. End sentinel hit! |

```
                              ASCII TRACE AT KEY ITERATIONS
                              
    Iteration i = 4 (Center 'a'):
                 C = 4, R = 7
                 T[4] = 'a'
                 Palindromic span: "#  b  #  a  #  b  #"  (Radius P[4] = 3)
                 Original substring: "bab" (length 3, start = (4 - 3)/2 = 0)
                 
    Iteration i = 6 (Center 'b'):
                 Mirror index i' = 2(4) - 6 = 2
                 P[2] = 1. i + P[i'] = 6 + 1 = 7 == R (Case 3!)
                 Inherits initial radius = 1 ("#b#").
                 Expands outward: T[8] ('a') == T[4] ('a') -> radius 2
                                  T[9] ('#') == T[3] ('#') -> radius 3
                                  T[10] ('d') != T[2] ('b') -> terminates!
                 Final P[6] = 3 ("#a#b#a#"). Original substring: "aba"
```

Max radius observed: $P[4] = 3$ and $P[6] = 3$. Both represent maximal palindromes of length 3 ("bab" and "aba").

---

### 4.2 Canonical Walkthrough 2: String `"cbbd"` (Even Palindrome)

Let $S = \text{"cbbd"}$ with length $N = 4$.  
The sentinel-padded string is:
$$T = \text{"\text{\textasciicircum}\#c\#b\#b\#d\#\$"}$$
Length $|T| = 2(4) + 3 = 11$.

```
                              INDEX COORDINATES FOR "cbbd"
                              
     Index i:   0   1   2   3   4   5   6   7   8   9  10
     T[i]:      ^   #   c   #   b   #   b   #   d   #   $
```

#### Step-by-Step Execution Trace Table:

| $i$ | $T[i]$ | Old $C$ | Old $R$ | $i'$ | Mirror Case | $P_{\text{init}}$ | Expansions | $P[i]$ | New $C$ | New $R$ | Action / Rationale |
|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---|
| **1** | `#` | 0 | 0 | -1 | **Case 4** | 0 | 0 | **0** | 0 | 0 | Mismatch `^` vs `c`. |
| **2** | `c` | 0 | 0 | 0 | **Case 4** | 0 | 1 | **1** | 2 | 3 | Matches `#` vs `#`. $R$ updated to 3. |
| **3** | `#` | 2 | 3 | 1 | **Case 4** | 0 | 0 | **0** | 2 | 3 | Mismatch `c` vs `b`. |
| **4** | `b` | 2 | 3 | 0 | **Case 4** | 0 | 1 | **1** | 4 | 5 | Matches `#` vs `#`. $R$ updated to 5. |
| **5** | `#` | 4 | 5 | 3 | **Case 4** | 0 | 2 | **2** | 5 | 7 | Inter-character center! Matches `b` and `#`. $R = 7$. |
| **6** | `b` | 5 | 7 | 4 | **Case 3** | 1 | 0 | **1** | 5 | 7 | $i'=4, P[4]=1. 6 + 1 = 7 == R$. Expand fails at $T[8]\text{('d')} \neq T[4]\text{('b')}$. |
| **7** | `#` | 5 | 7 | 3 | **Case 4** | 0 | 0 | **0** | 5 | 7 | $i = 7 \ge R$. Mismatch `b` vs `d`. |
| **8** | `d` | 5 | 7 | 2 | **Case 4** | 0 | 1 | **1** | 8 | 9 | Matches `#` vs `#`. $R$ updated to 9. |
| **9** | `#` | 8 | 9 | 7 | **Case 4** | 0 | 0 | **0** | 8 | 9 | Mismatch `d` vs `$`. |

```
                          EVEN PALINDROME EXPANSION AT i = 5
                          
                                    C = 5 ('#')
                                         │
                                         ▼
                     T:   ... #   c   #   b   #   b   #   d   # ...
                                      │   │   │   │   │
                                      └───┼───┼───┼───┘
                                          │   │   │
                                          └───┴───┘
                                     ◄── Radius 2 ──►
                                     
         Padded subsegment: "#  b  #  b  #"  (Radius P[5] = 2)
         Original substring: Length = P[5] = 2
         Start index in S = (5 - 2) / 2 = 1 -> Substring S[1..2] = "bb"
```

The even palindrome `"bb"` is detected at center $i = 5$ with radius $P[5] = 2$. No special even-length logic or separate function was required.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 [LeetCode 5] Longest Palindromic Substring

#### Problem Architecture
Given a string `s`, return the longest palindromic substring in `s`.  
Constraints: $1 \le |s| \le 1000$, consisting of English letters and digits.

```
       Input:  s = "babad"
       Output: "bab" (or "aba")
       
       Input:  s = "cbbd"
       Output: "bb"
```

#### Algorithmic Invariant
By mapping `s` into sentinel-padded array `T`, every candidate palindrome corresponds to a center $i$ with radius $P[i]$. The maximal palindrome corresponds to:
$$i^* = \arg\max_{i} P[i]$$
The substring in `s` begins at $\frac{i^* - P[i^*]}{2}$ with length $P[i^*]$.

#### Production-Level C# Solution

```csharp
namespace AdvancedStringAlgorithms.Practice
{
    public sealed class LeetCode5Solution
    {
        /// <summary>
        /// Finds the longest palindromic substring in strictly O(N) time and O(N) space
        /// using Manacher's Algorithm.
        /// </summary>
        public string LongestPalindrome(string s)
        {
            if (string.IsNullOrEmpty(s) || s.Length <= 1)
            {
                return s;
            }

            // Step 1: Delimiter padding with sentinels
            int n = s.Length;
            int transformedLen = 2 * n + 3;
            char[] t = new char[transformedLen];

            t[0] = '^';
            t[1] = '#';
            int idx = 2;
            for (int k = 0; k < n; k++)
            {
                t[idx++] = s[k];
                t[idx++] = '#';
            }
            t[idx] = '$';

            // Step 2: Compute radius table
            int[] p = new int[transformedLen];
            int center = 0;
            int right = 0;

            int maxLen = 0;
            int maxCenter = 0;

            for (int i = 1; i < transformedLen - 1; i++)
            {
                int mirror = 2 * center - i;

                if (right > i)
                {
                    int dist = right - i;
                    p[i] = (dist < p[mirror]) ? dist : p[mirror];
                }
                else
                {
                    p[i] = 0;
                }

                // Expand outward
                while (t[i + 1 + p[i]] == t[i - 1 - p[i]])
                {
                    p[i]++;
                }

                // Advance boundary
                if (i + p[i] > right)
                {
                    center = i;
                    right = i + p[i];
                }

                if (p[i] > maxLen)
                {
                    maxLen = p[i];
                    maxCenter = i;
                }
            }

            // Step 3: Extract optimal substring
            int startIndex = (maxCenter - maxLen) / 2;
            return s.Substring(startIndex, maxLen);
        }
    }
}
```

#### Complexity Analysis
- **Time Complexity:** $\mathcal{O}(N)$ deterministic. Character comparisons strictly bounded by $2N + 1$.
- **Space Complexity:** $\mathcal{O}(N)$ auxiliary memory for arrays `t` and `p`.

---

### 5.2 [LeetCode 647] Palindromic Substrings

#### Problem Architecture
Given a string `s`, return the number of palindromic substrings in it. A substring is a contiguous sequence of characters within the string.  
Constraints: $1 \le |s| \le 1000$.

```
       Input:  s = "abc"
       Output: 3  ("a", "b", "c")
       
       Input:  s = "aaa"
       Output: 6  ("a", "a", "a", "aa", "aa", "aaa")
```

#### Mathematical Radius Contribution Lemma
For any center $i$ in the transformed array $T$:
1. If $T[i]$ is an original character ($i$ is even), the maximal palindrome in $S$ has odd length $L = P[i]$. Concentric odd sub-palindromes exist at lengths $1, 3, 5, \dots, L$. The number of such palindromes is:
   $$\text{Count}_{\text{odd}} = \frac{L + 1}{2} = \frac{P[i] + 1}{2}$$
2. If $T[i]$ is the delimiter `'#'` ($i$ is odd), the maximal palindrome in $S$ has even length $L = P[i]$. Concentric even sub-palindromes exist at lengths $2, 4, 6, \dots, L$. The number of such palindromes is:
   $$\text{Count}_{\text{even}} = \frac{L}{2} = \frac{P[i]}{2}$$

Notice that under integer division, for any even integer $L$, $\lfloor (L + 1) / 2 \rfloor = L / 2$. Therefore, the unified contribution formula for **every** center $i \in [1, |T|-2]$ is:
$$\text{Contribution}(i) = \left\lfloor \frac{P[i] + 1}{2} \right\rfloor$$
Summing this value across all indices in $T$ yields the exact count of palindromic substrings.

#### Production-Level C# Solution

```csharp
namespace AdvancedStringAlgorithms.Practice
{
    public sealed class LeetCode647Solution
    {
        /// <summary>
        /// Counts all palindromic substrings in strictly O(N) time and O(N) space.
        /// </summary>
        public int CountSubstrings(string s)
        {
            if (string.IsNullOrEmpty(s))
            {
                return 0;
            }

            int n = s.Length;
            int transformedLen = 2 * n + 3;
            char[] t = new char[transformedLen];

            t[0] = '^';
            t[1] = '#';
            int idx = 2;
            for (int k = 0; k < n; k++)
            {
                t[idx++] = s[k];
                t[idx++] = '#';
            }
            t[idx] = '$';

            int[] p = new int[transformedLen];
            int center = 0;
            int right = 0;
            int totalPalindromes = 0;

            for (int i = 1; i < transformedLen - 1; i++)
            {
                int mirror = 2 * center - i;

                if (right > i)
                {
                    int dist = right - i;
                    p[i] = (dist < p[mirror]) ? dist : p[mirror];
                }
                else
                {
                    p[i] = 0;
                }

                while (t[i + 1 + p[i]] == t[i - 1 - p[i]])
                {
                    p[i]++;
                }

                if (i + p[i] > right)
                {
                    center = i;
                    right = i + p[i];
                }

                // Invariant contribution: (p[i] + 1) / 2
                totalPalindromes += (p[i] + 1) >> 1;
            }

            return totalPalindromes;
        }
    }
}
```

#### Complexity Analysis
- **Time Complexity:** $\mathcal{O}(N)$ deterministic.
- **Space Complexity:** $\mathcal{O}(N)$ auxiliary memory.

---

### 5.3 [LeetCode 214] Shortest Palindrome

#### Problem Architecture
You are given a string `s`. You can convert `s` to a palindrome by adding characters in front of it. Return the shortest palindrome you can find by performing this transformation.  
Constraints: $0 \le |s| \le 5 \times 10^4$.

```
       Input:  s = "aacecaaa"
       Output: "aaacecaaa"
       
       Input:  s = "abcd"
       Output: "dcbabcd"
```

#### Algorithmic Invariant
To minimize the number of characters prepended to $S$, we must identify the **longest palindromic prefix** of $S$. Let the length of this prefix be $K$. The non-palindromic remainder is the suffix $S[K \dots N-1]$. Reversing this suffix and prepending it to $S$ creates the minimal valid palindrome.

In the transformed array $T$, a palindrome centered at $i$ corresponds to a prefix of $S$ if and only if its left boundary in $T$ reaches index $1$ (the delimiter preceding $S[0]$):
$$i - P[i] == 1$$
We scan $i \in [1, |T|-2]$, identify the maximum $P[i]$ satisfying $i - P[i] == 1$, and slice accordingly.

#### Production-Level C# Solution

```csharp
using System;
using System.Text;

namespace AdvancedStringAlgorithms.Practice
{
    public sealed class LeetCode214Solution
    {
        /// <summary>
        /// Constructs the shortest palindrome by prepending reversed suffix characters.
        /// Identifies the longest palindromic prefix using Manacher's radius table in O(N) time.
        /// </summary>
        public string ShortestPalindrome(string s)
        {
            if (string.IsNullOrEmpty(s) || s.Length <= 1)
            {
                return s;
            }

            int n = s.Length;
            int transformedLen = 2 * n + 3;
            char[] t = new char[transformedLen];

            t[0] = '^';
            t[1] = '#';
            int idx = 2;
            for (int k = 0; k < n; k++)
            {
                t[idx++] = s[k];
                t[idx++] = '#';
            }
            t[idx] = '$';

            int[] p = new int[transformedLen];
            int center = 0;
            int right = 0;
            int maxPrefixLen = 0;

            for (int i = 1; i < transformedLen - 1; i++)
            {
                int mirror = 2 * center - i;

                if (right > i)
                {
                    int dist = right - i;
                    p[i] = (dist < p[mirror]) ? dist : p[mirror];
                }
                else
                {
                    p[i] = 0;
                }

                while (t[i + 1 + p[i]] == t[i - 1 - p[i]])
                {
                    p[i]++;
                }

                if (i + p[i] > right)
                {
                    center = i;
                    right = i + p[i];
                }

                // Check prefix alignment invariant: reaches delimiter preceding index 0
                if (i - p[i] == 1)
                {
                    if (p[i] > maxPrefixLen)
                    {
                        maxPrefixLen = p[i];
                    }
                }
            }

            // Suffix remaining after the longest palindromic prefix
            string suffixToReverse = s.Substring(maxPrefixLen);
            char[] reversedChars = suffixToReverse.ToCharArray();
            Array.Reverse(reversedChars);

            var sb = new StringBuilder(reversedChars.Length + s.Length);
            sb.Append(reversedChars);
            sb.Append(s);
            return sb.ToString();
        }
    }
}
```

#### Complexity Analysis
- **Time Complexity:** $\mathcal{O}(N)$ deterministic. Linear traversal of $T$ followed by single suffix reversal.
- **Space Complexity:** $\mathcal{O}(N)$ auxiliary memory.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

1. **Genomic Biology & Bio-Informatics:**
   - **Inverted Repeats & Hairpin RNA Loops:** Single-stranded viral RNA (e.g., SARS-CoV-2) and pre-microRNAs fold back on themselves, forming double-stranded hairpin loops. These secondary structures are characterized by inverted palindromic repeats. Manacher's algorithm identifies potential stem centers in $\mathcal{O}(N)$ streaming time.
   - **Restriction Enzyme Target Sequences:** Type II restriction endonucleases recognize symmetric palindromic DNA target sites (e.g., $5'\text{-GAATTC-}3'$ for EcoRI). Manacher enables sub-millisecond scanning across full chromosome FASTA files.
2. **High-Throughput Search Typeahead & Lexical Normalization:**
   - E-commerce search query tokenizers normalize reversible slang, cyclic identifiers, and phonetic palindromes to compress inverted index postings.
3. **Network Intrusion Detection (DPI Firewalls):**
   - Certain polymorphic shellcode encoders generate symmetric XOR decryption stubs to evade signature scans. Manacher rapidly detects highly symmetric byte blocks in packet payloads.

---

### 6.2 Architectural Trade-Off Decision Matrix

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                              PALINDROMIC DATA STRUCTURE COMPARISON MATRIX                              │
├──────────────────────┬──────────────────┬──────────────────┬──────────────────┬────────────────────────┤
│ Dimension            │ Manacher's       │ Palindromic Tree │ Suffix Automaton │ Rolling Hash +         │
│                      │ Algorithm        │ (EerTree / PAM)  │ (SAM)            │ Binary Search          │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ Construction Time    │ O(N) strict      │ O(N log |Σ|) or  │ O(N |Σ|)         │ O(N) precomputation    │
│                      │ deterministic    │ O(N) flat array  │ deterministic    │ deterministic          │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ LPS Query Time       │ O(1) cached      │ O(1) cached      │ O(N) or O(1)     │ O(N log N) total       │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ Range IsPalindrome   │ O(1)             │ O(log N)         │ O(M)             │ O(1) probabilistic     │
│ Query (start, len)   │ deterministic    │ with binary lift │ matching text    │ (hash collision risk)  │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ Distinct Palindromes │ O(N) with post-  │ O(1) state count │ Requires link    │ O(N log N)             │
│ Count Tracking       │ processing hash  │ <= N states      │ tree DP          │ with hash set          │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ Online Character     │ No (requires     │ Yes (fully       │ Yes (fully       │ Yes (append rolling    │
│ Streaming Append     │ complete buffer) │ online O(1) amort)│ online O(1) amort)│ hash in O(1))          │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ Memory Footprint     │ 12 bytes / char  │ ~32-64 bytes/node│ ~32-48 bytes/node│ 8-16 bytes / char      │
│                      │ (Flat arrays)    │ (Tree edges)     │ (DFA edges)      │ (Prefix hash + powers) │
├──────────────────────┼──────────────────┼──────────────────┼──────────────────┼────────────────────────┤
│ Hardware Sympathy    │ Maximum (64B L1  │ Poor (Pointer    │ Poor (Graph node │ High (Flat array       │
│                      │ line density)    │ chasing in RAM)  │ pointer chasing) │ linear reads)          │
└──────────────────────┴──────────────────┴──────────────────┴──────────────────┴────────────────────────┘
```

---

### 6.3 Algorithmic Selection Decision Tree

```
                            PALINDROME PROBLEM TAXONOMY
                            
                         What is the primary query goal?
                                       │
            ┌──────────────────────────┴──────────────────────────┐
            ▼                                                     ▼
   Static Full-Text Analysis                             Dynamic Streaming Text
            │                                                     │
   ┌────────┴────────┐                                   ┌────────┴────────┐
   ▼                 ▼                                   ▼                 ▼
Find LPS, Count   Track Distinct                      Online Character    Rolling Hash
Total, or O(1)    Palindromes &                       Insertions & Suffix Query Validation
Range Queries     Palindrome Links                    Link Navigation
   │                 │                                   │                 │
   ▼                 ▼                                   ▼                 ▼
Manacher's        Palindromic Tree                    Palindromic Tree   Rabin-Karp Dual
Algorithm         (EerTree)                           (EerTree)          Mod 64-bit Hash
(Day 372)         (Day 373)                           (Day 373)
```

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 60-Second Spoken Technical Synthesis Drill

> **Prompt:** *"Can you explain how Manacher's algorithm achieves linear time complexity for palindrome detection and how it avoids worst-case quadratic behavior?"*

**Verbal Defense Script (Target Delivery Time: 45–55 seconds):**  
*"Manacher's algorithm achieves strict $\mathcal{O}(N)$ deterministic runtime by combining delimiter padding with mirror symmetry across a maintained center-radius boundary.*

*First, we interleave the string with delimiter characters and sentinels—such as `'^#a#b#a#$'`—which unifies odd and even palindromes into a single center representation and eliminates inner loop boundary checks.*

*Second, we maintain the palindrome that extends furthest to the right, tracked by center $C$ and right boundary $R = C + P[C]$. When processing index $i < R$, we reflect $i$ across $C$ to its mirror $i' = 2C - i$. By symmetry, the radius at $i$ inherits the radius at $i'$.*

*Crucially, if the mirror's palindrome is strictly contained within $[L, R]$, $P[i] = P[i']$ immediately with zero comparisons. If it extends past $L$, $P[i] = R - i$ with zero comparisons. Explicit character comparisons occur only when the mirror's palindrome touches or exceeds $R$.*

*Because every successful character comparison advances the global right boundary $R$, and $R$ never exceeds the string length $2N + 3$, the total number of successful comparisons is bounded by $2N + 1$. With at most one failed comparison per index, total comparisons cannot exceed $4N + 3$, guaranteeing strict linear time."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: Delimiter Transformation
- **Question:** Why does Manacher's algorithm pad the source string with delimiters `'#'` and boundary sentinels `'^'` and `'$'`?
- **Answer:** The delimiter `'#'` ensures that even-length palindromes have a concrete center at an odd index in $T$, eliminating parity branching. The sentinels `'^'` at index $0$ and `'$'` at index $2N + 2$ are distinct from `'#'` and all alphabet characters, guaranteeing that the inner expansion loop terminates naturally upon reaching boundaries without requiring conditional index checks.

#### Card 2: Length Identity
- **Question:** What is the relationship between the computed radius $P[i]$ in the transformed string $T$ and the actual palindrome length in the original string $S$?
- **Answer:** The radius $P[i]$ in $T$ is **strictly equal** to the length of the corresponding palindrome in $S$. The starting index in $S$ is computed as $\frac{i - P[i]}{2}$.

#### Card 3: Mirror Index Equation
- **Question:** How is the mirror index $i'$ derived with respect to current center $C$ and evaluation index $i$?
- **Answer:** Because $C$ is the midpoint between $i'$ and $i$, the distance $i - C$ equals $C - i'$. Rearranging yields $i' = 2C - i$.

#### Card 4: Case 1 Invariant
- **Question:** In Manacher's algorithm, what condition defines Case 1, and why are zero character comparisons executed?
- **Answer:** Case 1 occurs when $i + P[i'] < R$ (the mirror palindrome is strictly contained within $[2C - R, R]$). Because the entire neighborhood around $i'$ is symmetric to the neighborhood around $i$ and its boundary mismatch lies inside the verified window, $P[i] = P[i']$ exactly. Expansion is impossible.

#### Card 5: Case 2 Invariant
- **Question:** What condition defines Case 2, and what is the exact value of $P[i]$?
- **Answer:** Case 2 occurs when $i + P[i'] > R$ (the mirror palindrome extends strictly beyond the left boundary $L = 2C - R$). Because $T[L - 1] \neq T[R + 1]$, the candidate palindrome at $i$ cannot extend beyond $R$. Therefore, $P[i] = R - i$ strictly, requiring zero character comparisons.

#### Card 6: Case 3 Invariant
- **Question:** When does Case 3 occur, and why does it require the while loop?
- **Answer:** Case 3 occurs when $i + P[i'] == R$ (the mirror palindrome reaches the left boundary $L$ exactly). We know $P[i] \ge R - i$, but characters past $R$ have never been evaluated relative to $i$. The while loop must explicitly test characters starting from radius $R - i$.

#### Card 7: Total Comparison Upper Bound
- **Question:** What is the mathematical upper bound on character comparisons in Manacher's algorithm?
- **Answer:** At most $4N + 3$ comparisons. Each successful comparison increments $R$ (at most $2N + 2$ times), and each failed comparison terminates the while loop for index $i$ (at most $2N + 1$ times).

#### Card 8: Palindrome Substrings Counting
- **Question:** Why does center $i$ contribute exactly $\lfloor (P[i] + 1) / 2 \rfloor$ palindromic substrings to the original string?
- **Answer:** A maximal palindrome of length $L = P[i]$ contains concentric sub-palindromes of lengths $L, L-2, L-4, \dots$ down to $1$ (for odd centers) or $2$ (for even centers). In both cases, the count of concentric sub-palindromes is integer division $\lfloor (P[i] + 1) / 2 \rfloor$.

#### Card 9: Substring Palindromicity Query Formula
- **Question:** Given precomputed radius array $P$, how do you check if $S[\text{start} \dots \text{start} + \text{length} - 1]$ is a palindrome in $\mathcal{O}(1)$ time?
- **Answer:** Compute the center index in $T$: $\text{center} = 2 \cdot \text{start} + \text{length} + 1$. The substring is a palindrome if and only if $P[\text{center}] \ge \text{length}$.

#### Card 10: Prefix Palindrome Condition
- **Question:** How does Manacher's algorithm detect if a palindrome centered at $i$ is a prefix of the original string $S$?
- **Answer:** A palindrome in $T$ is a prefix of $S$ if and only if its left boundary touches the delimiter preceding index 0: $i - P[i] == 1$.

#### Card 11: Hardware Mechanical Sympathy
- **Question:** Why does Manacher's algorithm exhibit superior cache performance compared to tree-based palindromic structures?
- **Answer:** Manacher stores radii in a single contiguous `int[]` array. With $4\text{ bytes}$ per entry, a standard $64\text{ byte}$ L1 cache line holds $16$ consecutive radii. Sequential traversal triggers CPU hardware stream prefetchers with zero pointer dereference penalties.

#### Card 12: Manacher vs Palindromic Tree
- **Question:** When should you choose a Palindromic Tree (EerTree) over Manacher's Algorithm?
- **Answer:** Choose a Palindromic Tree when text is streamed character-by-character online, when tracking distinct palindromes and their transition links (e.g., longest proper palindromic suffix), or when performing dynamic programming over palindromic factorizations. Choose Manacher for static text LPS, range checks, and minimal memory overhead.

---

### 7.3 Daily Verification Checklist

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                       DAILY VERIFICATION CHECKLIST                                     │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ [x] 1. Delimiter & Sentinel Invariant:                                                                 │
│        Transformed T has length 2N + 3 with T[0] = '^', T[2N + 2] = '$', and alternating '#'.          │
│ [x] 2. Center-Radius Boundary Maintenance:                                                             │
│        Maintained C and R = C + P[C], ensuring R monotonically advances across iterations.             │
│ [x] 3. Mirror Reflection Calculation:                                                                  │
│        Correctly evaluated i' = 2C - i for all i in [1, |T| - 2].                                      │
│ [x] 4. Four Mirror Cases Implemented:                                                                  │
│        Handled Case 1 (< R), Case 2 (> R), Case 3 (== R), and Case 4 (i >= R) without edge bugs.        │
│ [x] 5. Strictly Linear Runtime Bound:                                                                  │
│        Proved comparison count is <= 4N + 3 using global right boundary potential function.            │
│ [x] 6. Zero-Allocation Hot Path Queries:                                                               │
│        Used ReadOnlySpan<char> and PalindromeSpan struct with no string.Substring in traversal.        │
│ [x] 7. O(1) Substring Range Check:                                                                     │
│        Verified center = 2 * start + length + 1 and P[center] >= length formula across all spans.       │
│ [x] 8. Palindromic Count Formula:                                                                      │
│        Accumulated total palindromic substrings using (P[i] + 1) >> 1.                                 │
│ [x] 9. Self-Validating Harness Tested:                                                                 │
│        Verified odd, even, repetitive ("aaaaa"), distinct ("abcdef"), single, and stress cases.       │
│ [x] 10. Technical Defense Delivery:                                                                    │
│        Delivered verbal defense drill on the Center-Radius Invariant in under 60 seconds.              │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 372 (Week 54)` |
| **Title** | Week 54 — Day 372: Manacher's Algorithm & Linear Palindromic Radius Invariant |
| **Phase / Week** | Phase 13 Advanced Strings Trees Flows — Week 54 Palindromic Trees Lyndon |
| **Direct Prerequisite** | [day-371-string-automata-benchmarks-crucible](../week-53-suffix-structures-linear-construction/day-371-string-automata-benchmarks-crucible.md) |
| **Primary Concrete Artifacts** | `for`, `struct`, `ManacherPalindromeEngine`, `LeetCode5Solution` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `for`, `struct`, `ManacherPalindromeEngine`, `LeetCode5Solution`.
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
| **Baseline Comparison** | Benchmark custom `for`, `struct`, `ManacherPalindromeEngine`, `LeetCode5Solution` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Store flow edges in flat CSR with `cur[]` current-arc pointers, use Hilbert-curve ordering for Mo's algorithm, and flatten SAM/Aho-Corasick transitions into fixed-stride `int[]` arrays.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
