---
title: "Week 5 — Day 34: Week 5 Integration & Timed Simulation"
---

Welcome to **Day 34: Week 5 Integration & Timed Simulation**.

Over the past 5 days, you mastered advanced 2D coordinate geometry, string search automata, polynomial rolling hashes, and register-level bit manipulation:
- **Day 29:** 2D Matrix Transformations & In-Place Symmetries (Rotate 90°, Transpose, Spiral)
- **Day 30:** 2D Matrix Search Patterns (Virtual 1D Binary Search vs. Saddleback Search)
- **Day 31:** Rabin-Karp Rolling Hash & Polynomial Fingerprinting
- **Day 32:** KMP Pattern Matching & The $\pi$-Array (Prefix Failure Automata)
- **Day 33:** Bit Manipulation Basics & Array XOR Patterns

Today is your **Integration and Timed Practice Day**. We synthesize these paradigms, contrast their trade-offs under Big Tech interview conditions, and simulate two targeted medium-level interview problems under a strict 60-minute clock.

---

## 1. 🧠 RETROSPECTIVE: The Week 5 Pattern Contrast Matrix

### 🧭 5W1H Executive Architecture Blueprint
- **1. WHAT:**
  - *Formal Definition:* Day 34 is the **Week 5 Integration, Contrast & Timed Simulation Module**, synthesizing 2D Matrix transformations, string matching automata, and register-level bitwise operations.
  - *Core Invariants:* Synthesis Invariants: In-place 2D rotation $\implies$ Transpose + Reverse; Sorted 2D search $\implies$ Top-right Saddleback ($O(M+N)$); Non-backtracking pattern matching $\implies$ KMP $\pi$-Automata ($O(N+M)$); Parity / Single unique discovery $\implies$ XOR algebraic reduction ($O(1)$ space).
  - *Misconception Check:* Do not treat string matching or bit manipulation as isolated tricks; they are formal state machines and algebraic rings that guarantee zero-allocation performance under Big Tech review.
- **2. WHY:**
  - *Bottleneck Solved:* Eliminates hesitation when transitioning between multidimensional geometries, string state automata, and hardware bitwise primitives.
  - *Complexity Advantage:* Instantly derives the optimal invariant and proves time/space bounds within 30–60 seconds.
- **3. WHEN:**
  - *When to Choose / Signal Words:* Week 5 integration checkpoint; timed simulation testing multi-topic synthesis.
  - *When to Avoid / Failure Modes:* Writing code without verifying operator precedence (especially in bitwise expressions) or boundary invariants.
- **4. WHERE:**
  - *Physical CLR Memory:* In-place matrix memory layout, CPU cache lines, KMP $\pi$-array buffer, and ALU bitwise instructions.
  - *Production Systems:* Computer vision rendering pipelines, high-throughput string parsers, low-level systems programming.
- **5. WHO:**
  - *Spoken Script:* "Week 5 integrates 2D transformations, string matching automata, and bitwise logic: we use transpose + reverse for in-place rotations; top-right saddleback for 2D search; KMP $\pi$-array for non-backtracking pattern matching; and XOR properties to isolate unique values in $O(1)$ space."
  - *Interviewer Evaluation Lens:* Evaluates candidate's speed of invariant discovery, execution fluency across diverse paradigms, and defensive coding discipline.
- **6. HOW:**
  - *Cost Model:* 60-minute timed simulation drill (LeetCode 48 Rotate Image and LeetCode 260 Single Number III).
  - *State Transition Trace:* Problem Prompt $\to$ Coordinate / State Check $\to$ Invariant Formulation $\to$ Implementation $\to$ Verification.

### 1.1 Physical Mental Model: The Multidimensional & Bitwise Toolbelt

Understanding multidimensional matrices, string automata, and bitwise manipulations is intuitive when grounded in physical objects:

```
1. MATRIX ROTATION: THE SQUARE ORIGAMI NAPKIN
   [Step 1: Diagonal Fold]           [Step 2: Left-Right Mirror Flip]
   ┌─────────┐   Reflect across      ┌─────────┐   Reverse each row   ┌─────────┐
   │ 1  2  3 │   main diagonal       │ 1  4  7 │   horizontally       │ 7  4  1 │
   │ 4  5  6 │ ───────────────────>  │ 2  5  8 │ ───────────────────> │ 8  5  2 │
   │ 7  8  9 │   (Transpose)         │ 3  6  9 │   (Reverse)          │ 9  6  3 │
   └─────────┘                       └─────────┘                      └─────────┘
   Result: Exactly 90° Clockwise Rotation in O(1) Auxiliary Space!

2. SADDLEBACK SEARCH: THE MOUNTAIN PASS
   Stand at the North-East Summit (r = 0, c = C - 1):
            Col 0   Col 1   Col 2   Col 3 (Max of row 0, Min of col 3)
   Row 0: [  10,     20,     30,   (40) ] <── If Target (25) < 40: Prune Col 3! (c--)
   Row 1: [  15,     25,     35,    45  ]
   Row 2: [  27,     29,     37,    48  ]
   Row 3: [  32,     33,     39,    50  ]
   Every step eliminates an entire row (down) or column (left) -> O(M + N).

3. BITWISE XOR: MATTER-ANTIMATTER ANNIHILATION
   Array: [4, 7, 2, 7, 4]
   Stream: (4 ⊕ 4) ⊕ (7 ⊕ 7) ⊕ 2
              │         │
          Annihilate Annihilate   Lone Survivor
              0    ⊕    0       ⊕ 2  =  2
   Zero memory allocated. Instant ALU execution.
```

#### Memory Layout: Contiguous Row-Major vs. CPU Registers

```
2D ROW-MAJOR MEMORY IN CACHE:
Index:   [0][0] [0][1] [0][2]   [1][0] [1][1] [1][2]   [2][0] [2][1] [2][2]
RAM:    |  1  |  2  |  3  |  |  4  |  5  |  6  |  |  7  |  8  |  9  |
         └─────── Cache Line 1 ───────┘ └─────── Cache Line 2 ───────┘
Linear sequential access (row reversal) is cache-friendly; transpositions cross stride boundaries.

BITWISE REGISTER EXECUTION:
CPU Register EAX:  [ 0 0 1 0 1 0 0 0 ]  (Input X = 40)
Two's Complement:  [ 1 1 0 1 1 0 0 0 ]  (-X = ~X + 1)
ALU AND (X & -X):  [ 0 0 0 0 1 0 0 0 ]  (Isolates lowest set bit = 8)
Clock Cycles: Exactly 1 CPU instruction, 0 byte heap allocations!
```

#### Step-by-Step State Evolution: Two-Number XOR Partitioning
```
Problem: Find [3, 5] from [3, 5, 2, 2]
Step 1 (XOR All):
  xorSum = 3 ⊕ 5 ⊕ 2 ⊕ 2 = 3 ⊕ 5 = (011)_2 ⊕ (101)_2 = (110)_2 = 6

Step 2 (Isolate Differentiating Bit):
  diffBit = 6 & (-6) = (010)_2 = 2
  (Bit 1 differs between 3 and 5: 3 has 1, 5 has 0)

Step 3 (Bucket Partition & Annihilate):
  Group A (Bit 1 set):     [3, 2, 2] -> 3 ⊕ 2 ⊕ 2 = 3
  Group B (Bit 1 unset):   [5]       -> 5
Result: {3, 5} discovered in O(N) time and O(1) space!
```

Study this comparative matrix before starting the timed simulation:

| Pattern | Input Precondition | Key Signals / Problem Words | Time Complexity | Core Invariant to State in Interview |
| :--- | :--- | :--- | :---: | :--- |
| **In-Place Matrix Rotation** ([LC 48]) | $N \times N$ square matrix | Rotate 90° clockwise in $O(1)$ space | $O(N^2)$ | $\text{Rotate} = \text{Transpose} + \text{Reverse Rows}$. Swap `matrix[i][j]` with `matrix[j][i]` for all $j > i$. |
| **Spiral Traversal** ([LC 54], [LC 59]) | Arbitrary $M \times N$ matrix | Layer-by-layer peeling or matrix generation | $O(M \times N)$ | 4-boundary pointers (`top, bottom, left, right`). **Must guard Steps 3 and 4** with `if (top <= bottom)` and `if (left <= right)`. |
| **Virtual 1D Binary Search** ([LC 74]) | Globally sorted matrix (Row $0$ < Row $1$ < ...) | Search target in $O(\log(MN))$ | $O(\log(MN))$ | Virtual range $[0 \dots MN - 1]$. Project index: $\mathbf{r = mid / C, \ c = mid \% C}$. Zero memory overhead. |
| **Saddleback Search** ([LC 240], [LC 378]) | Rows and columns independently sorted | Search target in $O(M + N)$; count elements $\le mid$ | $O(M + N)$ | Start at top-right $(0, C-1)$. If $> target$, prune column (`c--`); if $< target$, prune row (`r++`). |
| **Rabin-Karp Rolling Hash** ([LC 28], [LC 187], [LC 1062]) | Strings / Substring matching | Find substring; repeated patterns; 2D grids | $O(N + M)$ avg | Polynomial base-$B$ hash. Slide window in $O(1)$ via $\big((H - S[\text{out}] \cdot B^{M-1}) \cdot B + S[\text{in}]\big) \pmod M$. |
| **KMP Pattern Matching** ([LC 28], [LC 459], [LC 214]) | Strings / Substring matching | Exact match; periodic strings; palindrome prefix | $O(N + M)$ worst | Deterministic prefix function $\pi[i]$. **Text pointer never moves backward**. Mismatch at $j$ jumps to $\pi[j-1]$. |
| **Bitwise XOR Stream** ([LC 136], [LC 268]) | Array with paired duplicates | Find single unique; missing integer in $[0 \dots N]$ | $O(N)$ | XOR is associative, commutative, and self-inverse ($A \oplus A = 0$). Eliminates hash tables down to $O(1)$ space. |
| **Bit-Mask Partitioning** ([LC 260]) | Array with two unique elements | Find two elements appearing once | $O(N)$ | $\text{xorAll} = A \oplus B$. Isolate lowest set bit with $X \ \& \ (-X)$. Partition array into two independent XOR streams. |

---

### Deep Dive: Rabin-Karp vs. KMP — When Does Each Win?

An interviewer may ask: *"Why would you choose Rabin-Karp over KMP, or vice-versa?"*

| Dimension | Rabin-Karp | KMP (Knuth-Morris-Pratt) |
| :--- | :--- | :--- |
| **Worst-Case Time** | $O(N \times M)$ on pathological hash collisions | **Guaranteed $O(N + M)$** under all inputs |
| **Space Overhead** | **$O(1)$** auxiliary space | $O(M)$ auxiliary space for $\pi$-table |
| **Multiple Patterns** | **Excellent:** Can check multiple patterns of same length simultaneously in $O(1)$ via a HashSet of pattern hashes | Poor: Requires Aho-Corasick automaton to handle multiple patterns |
| **2D Matrix Matching** | **Excellent:** Can compute 2D rolling hashes over subgrids | Inapplicable: Cannot easily generalize 1D failure functions to 2D |
| **Periodicity Analysis** | Poor: Cannot easily extract minimal repeating periods | **Excellent:** $\pi[N-1]$ directly provides minimal repeating periods ([LC 459]) |

---

### 1.2 ⚙️ Core Operations Deep-Dive: 2D Matrix & Bitwise Matching Synthesis

To dominate Big Tech technical simulations covering multidimensional geometry, string automata, and register-level bitwise operations, candidates must move beyond conceptual familiarity into formal, deterministic execution. Below is the rigorous operational specification governing the core transformation, search, and bitwise synthesis primitives of Week 5.

```
====================================================================================================
                        WEEK 5 CORE OPERATIONS SYNTHESIS ARCHITECTURE
====================================================================================================
               ┌────────────────────────────────────────────────────────┐
               │         INPUT PROBLEM SPECIFICATION & TOPOLOGY         │
               └───────────────────────────┬────────────────────────────┘
                                           │
         ┌─────────────────────────────────┼─────────────────────────────────┐
         ▼                                 ▼                                 ▼
 ┌───────────────┐                 ┌───────────────┐                 ┌───────────────┐
 │  2D MATRICES  │                 │STRING AUTOMATA│                 │BIT MANIPULAT. │
 └───────┬───────┘                 └───────┬───────┘                 └───────┬───────┘
         │                                 │                                 │
 ┌───────┴───────┐                 ┌───────┴───────┐                 ┌───────┴───────┐
 │• Transpose    │                 │• KMP π-Table  │                 │• Single Num II│
 │  + Reverse    │                 │• Rolling Hash │                 │  (Mod-3 FSM)  │
 │• Spiral Peel  │                 │  (Horner)     │                 │• Low-Set-Bit  │
 │• Saddleback   │                 │• Fallback DFA │                 │  Partition    │
 └───────────────┘                 └───────────────┘                 └───────────────┘
====================================================================================================
```

---

#### Dimension 1: Operation Contract & Big-O Bounds

##### 1. In-Place Matrix Rotation (`RotateClockwise90`)
- **Signature:** `void RotateClockwise90(int[][] matrix)`
- **Pre-conditions:** `matrix` is non-null, square ($N \times N$, $N \ge 1$), and all inner rows have identical length $N$.
- **Post-conditions:** The input matrix is mutated in-place such that each original cell at coordinate $(r, c)$ is mapped to coordinate $(c, N - 1 - r)$ without allocating an auxiliary 2D grid.
- **Invariants:**
  1. *Transposition Invariant:* For all $0 \le r < N$ and $r < c < N$, swapping $\text{matrix}[r][c] \leftrightarrow \text{matrix}[c][r]$ reflects elements across the main diagonal.
  2. *Row Reversal Invariant:* For each row $r \in [0, N-1]$, reversing elements along columns $0 \le c < \lfloor N/2 \rfloor$ maps cell $(r, c) \to (r, N - 1 - c)$.

##### 2. Spiral Matrix Traversal (`SpiralOrder`)
- **Signature:** `IList<int> SpiralOrder(int[][] matrix)`
- **Pre-conditions:** `matrix` is non-null, $M \times N$ with $M \ge 1, N \ge 1$.
- **Post-conditions:** Returns a 1D sequence of length $M \times N$ visiting every element in perimeter-first clockwise order without duplicate or omitted cells.
- **Invariants:**
  1. *Boundary Enclosure:* At any outer loop iteration, unvisited elements are strictly bounded by $[r_{\text{top}}, r_{\text{bottom}}] \times [c_{\text{left}}, c_{\text{right}}]$.
  2. *Directional Guard:* Bottom horizontal traversal executes if and only if $r_{\text{top}} \le r_{\text{bottom}}$; left vertical traversal executes if and only if $c_{\text{left}} \le c_{\text{right}}$.

##### 3. Modulo-3 Single Number FSM (`SingleNumberII`)
- **Signature:** `int SingleNumberII(ReadOnlySpan<int> nums)`
- **Pre-conditions:** `nums` contains integers where every value appears exactly 3 times except for exactly one element appearing exactly once.
- **Post-conditions:** Returns the single unique integer in $O(N)$ time and $O(1)$ auxiliary space.
- **Invariants:**
  1. *Bit Accumulator State:* For each bit position $b \in [0, 31]$, the pair of accumulator bits $(\text{twos}_b, \text{ones}_b)$ represents the count of set bits seen so far modulo 3: $(0,0) \to (0,1) \to (1,0) \to (0,0)$.

##### 4. Lowest Set Bit Two-Element Partition (`SingleNumberIII`)
- **Signature:** `(int A, int B) SingleNumberIII(ReadOnlySpan<int> nums)`
- **Pre-conditions:** `nums` contains integers where every value appears exactly twice except for two distinct elements $A \ne B$ appearing exactly once.
- **Post-conditions:** Returns the tuple $(A, B)$ in $O(N)$ time and $O(1)$ auxiliary space.
- **Invariants:**
  1. *XOR Summation:* $\text{xorAll} = \bigoplus_{x \in nums} x = A \oplus B \ne 0$.
  2. *Orthogonal Separation:* For $\text{mask} = \text{xorAll} \ \& \ (-\text{xorAll})$, exactly one of $\{A, B\}$ has $(A \ \& \ \text{mask}) \ne 0$, and all duplicate pairs fall into the same partition bucket.

##### Big-O Operational Complexity Matrix
| Operation | Time (Best) | Time (Avg) | Time (Worst) | Aux Space | Primary Computational Bottleneck |
| :--- | :---: | :---: | :---: | :---: | :--- |
| **RotateClockwise90** | $O(N^2)$ | $O(N^2)$ | $O(N^2)$ | $O(1)$ | Cache-line spatial locality during vertical transposition swaps |
| **SpiralOrder** | $O(M \cdot N)$ | $O(M \cdot N)$ | $O(M \cdot N)$ | $O(1)$ | Direction boundary checks & non-contiguous column memory reads |
| **SingleNumberII (FSM)** | $O(N)$ | $O(N)$ | $O(N)$ | $O(1)$ | Register ALU bitwise operations across 32-bit words |
| **SingleNumberIII (Mask)** | $O(N)$ | $O(N)$ | $O(N)$ | $O(1)$ | Two sequential linear scans over memory buffer |

---

#### Dimension 2: Step-by-Step Algorithmic Logic & Decision Tree

```
====================================================================================================
                    WEEK 5 PATTERN SELECTION DECISION TREE
====================================================================================================
Does the problem provide a 2D Matrix or a 1D Stream / Register Array?
   │
   ├─► [2D Grid / Matrix]
   │      │
   │      ├─► Is the matrix square (N x N) and requiring in-place spatial transformation?
   │      │      └─► YES: Apply Reflection Geometry:
   │      │                 • Clockwise 90°: Transpose across main diagonal -> Reverse each row.
   │      │                 • Counter-Clockwise 90°: Transpose across main diagonal -> Reverse each column.
   │      │                 • 180°: Reverse rows -> Reverse columns.
   │      │
   │      ├─► Is the query asking for perimeter/layer traversal?
   │      │      └─► YES: Apply 4-Boundary Peeling (top, bottom, left, right):
   │      │                 • Traverse L -> R along top; top++
   │      │                 • Traverse T -> B along right; right--
   │      │                 • IF top <= bottom: Traverse R -> L along bottom; bottom--
   │      │                 • IF left <= right: Traverse B -> T along left; left++
   │      │
   │      └─► Is the matrix sorted monotonically?
   │             ├─► Strictly sorted row-to-row (matrix[r][C-1] < matrix[r+1][0]):
   │             │      └─► Virtual 1D Binary Search: mid -> (mid / C, mid % C). O(log(M*N)).
   │             └─► Independently sorted rows and columns:
   │                    └─► Saddleback Elimination: Start at (0, C-1). O(M + N).
   │
   └─► [1D Stream / Bitwise / String]
          │
          ├─► Does it involve duplicate numbers with single unique(s)?
          │      ├─► Elements appear twice, one unique: Single XOR stream (xorAll ^= x).
          │      ├─► Elements appear twice, two unique: xorAll = A ^ B -> Mask = x & (-x) -> 2-bucket XOR.
          │      └─► Elements appear 3 times, one unique: Modulo-3 FSM (ones, twos bitwise adder).
          │
          └─► Does it involve exact substring pattern discovery?
                 ├─► Single pattern, worst-case linear guarantee needed: KMP with π-array (O(N + M)).
                 └─► Multiple patterns of fixed length or 2D window: Rabin-Karp Rolling Hash (O(N + M) avg).
====================================================================================================
```

---

#### Dimension 3: Visual ASCII State Transitions

##### Trace A: $3 \times 3$ In-Place Clockwise 90° Rotation (Transpose + Row Reversal)
Given Initial Matrix:
```
Initial State:
[ 1,  2,  3 ]
[ 4,  5,  6 ]
[ 7,  8,  9 ]
```

**Step 1: Transposition across Main Diagonal ($r < c$ swaps):**
```
Swap (0,1)<->(1,0): 2 <-> 4
Swap (0,2)<->(2,0): 3 <-> 7
Swap (1,2)<->(2,1): 6 <-> 8

After Transpose:
[ 1,  4,  7 ]
[ 2,  5,  8 ]
[ 3,  6,  9 ]
```

**Step 2: Horizontal Row Reversal (Reverse columns $c \in [0, \lfloor N/2 \rfloor)$):**
```
Row 0: Swap (0,0) and (0,2): 1 <-> 7  ===> [ 7, 4, 1 ]
Row 1: Swap (1,0) and (1,2): 2 <-> 8  ===> [ 8, 5, 2 ]
Row 2: Swap (2,0) and (2,2): 3 <-> 9  ===> [ 9, 6, 3 ]

Final 90° Clockwise Rotated Matrix:
[ 7,  4,  1 ]
[ 8,  5,  2 ]
[ 9,  6,  3 ]
(Verification: Original top row [1, 2, 3] is now right column [1, 2, 3]^T. Invariant Preserved).
```

---

##### Trace B: Bitwise Modulo-3 Finite Automaton (`SingleNumberII`)
Input Stream: `[2, 2, 3, 2]` (Binary: $2 = 0010_2$, $3 = 0011_2$). Unique element is $3$.
State variables: `ones = 0`, `twos = 0`.
Transition equations:
$$\text{ones} = (\text{ones} \oplus x) \ \& \ (\sim\text{twos})$$
$$\text{twos} = (\text{twos} \oplus x) \ \& \ (\sim\text{ones})$$

```
State Trace Table:
+--------+--------+-------------------+-------------------+------------------+
| Step   | Input  | (ones ^ x) & ~twos| (twos ^ x) & ~ones| State (twos,ones)|
+--------+--------+-------------------+-------------------+------------------+
| Init   |  ---   |       ---         |       ---         |      (00, 00)    |
| x = 2  |  0010  | (0000^0010)&~0000 | (0000^0010)&~0010 |                  |
|        |        | = 0010 & 1111=0010| = 0010 & 1101=0000|      (00, 0010)  |
+--------+--------+-------------------+-------------------+------------------+
| x = 2  |  0010  | (0010^0010)&~0000 | (0000^0010)&~0000 |                  |
|        |        | = 0000 & 1111=0000| = 0010 & 1111=0010|      (0010, 00)  |
+--------+--------+-------------------+-------------------+------------------+
| x = 3  |  0011  | (0000^0011)&~0010 | (0010^0011)&~0001 |                  |
|        |        | = 0011 & 1101=0001| = 0001 & 1110=0000|      (00, 0001)  |
+--------+--------+-------------------+-------------------+------------------+
| x = 2  |  0010  | (0001^0010)&~0000 | (0000^0010)&~0011 |                  |
|        |        | = 0011 & 1111=0011| = 0010 & 1100=0000|      (00, 0011)  |
+--------+--------+-------------------+-------------------+------------------+
Result: ones = 0011_2 = 3. Exactly the single unique value!
```

---

#### Dimension 4: Invariant Preservation Proof

##### 1. Algebraic Proof of 90° Clockwise Rotation by Reflection Composition
Let a 2D Cartesian coordinate in an $N \times N$ matrix be indexed as $(r, c)$ where $r$ is the row index and $c$ is the column index ($0 \le r, c < N$).
- **Target Transformation:** Clockwise 90° rotation maps cell $(r, c)$ to coordinate $(r', c')$ such that:
  $$r' = c, \quad c' = N - 1 - r$$
- **Operation 1 (Diagonal Transposition):** Swapping cell $(r, c)$ with $(c, r)$ defines map $T$:
  $$T(r, c) = (c, r)$$
- **Operation 2 (Horizontal Reflection / Row Reversal):** For each row, reversing column indices defines map $H$:
  $$H(r, c) = (r, N - 1 - c)$$
- **Composition $H \circ T$:**
  $$(H \circ T)(r, c) = H(T(r, c)) = H(c, r) = (c, N - 1 - r)$$
Since $(H \circ T)(r, c) \equiv (c, N - 1 - r) \equiv (r', c')$, the composition of diagonal transposition followed by row reversal is mathematically identical to a rigid 90° clockwise rotation for all cells $(r, c) \in [0, N-1]^2$. $\blacksquare$

##### 2. Boolean Algebra Proof of Modulo-3 Register Counter FSM
For any individual bit position, let state $S \in \{0, 1, 2\}$ represent the count of set bits received modulo 3. We encode $S$ using two binary registers $(T, O)$ representing $(\text{twos}, \text{ones})$:
- Count $0 \implies (0, 0)$
- Count $1 \implies (0, 1)$
- Count $2 \implies (1, 0)$
- State $(1, 1)$ is invalid / unreachable.

When a new bit $x \in \{0, 1\}$ arrives:
1. If $x = 0$, state must remain unchanged: $(T', O') = (T, O)$.
2. If $x = 1$, state transitions cyclically: $(0,0) \to (0,1) \to (1,0) \to (0,0)$.

Truth table for next state $(T_{\text{next}}, O_{\text{next}})$ given $(T, O, x)$:
```
 Current State (T, O) | Input x | Next State (T', O')
----------------------+---------+---------------------
        0   0         |    0    |        0   0
        0   0         |    1    |        0   1
        0   1         |    0    |        0   1
        0   1         |    1    |        1   0
        1   0         |    0    |        1   0
        1   0         |    1    |        0   0
```
Evaluating $O'$:
$O' = 1 \iff (T, O, x) \in \{(0, 0, 1), (0, 1, 0)\}$.
Thus, $O' = (\bar{T} \land \bar{O} \land x) \lor (\bar{T} \land O \land \bar{x}) = \bar{T} \land ((\bar{O} \land x) \lor (O \land \bar{x})) = (O \oplus x) \land \bar{T}$.
Evaluating $T'$ after $O$ has transitioned to $O'$:
If $O'$ is computed first, then when $x = 1$ transitioning from state $1 \to 2$, $O'$ becomes $0$. $T'$ must become $1$.
$T' = (T \oplus x) \land \bar{O'}$.
Thus, the sequential execution:
$$\text{ones} \leftarrow (\text{ones} \oplus x) \ \& \ (\sim\text{twos})$$
$$\text{twos} \leftarrow (\text{twos} \oplus x) \ \& \ (\sim\text{ones})$$
preserves the exact modulo-3 counting invariant across all 32 bit registers concurrently without overflow or branching. $\blacksquare$

---

#### Dimension 5: Edge Case Matrix

| Edge Case Archetype | Concrete Input Instance | Failure Mode / Danger | Defensive Guard & Mitigation |
| :--- | :--- | :--- | :--- |
| **$1 \times 1$ Degenerate Matrix** | `matrix = [[42]]` | Spiral loop terminates early or duplicates; rotation out-of-bounds | Boundary loops evaluate $r_{\text{top}} \le r_{\text{bottom}}$ correctly; $N=1$ loops range $0 < 0$ and safely no-op |
| **Single Row / Single Column Spiral** | `matrix = [[1, 2, 3, 4]]` ($1 \times 4$) | Traverse right, then traverse left over the exact same cells | Explicit directional guards `if (top <= bottom)` and `if (left <= right)` before bottom/left loops |
| **Negative Values in Bitwise Streams** | `nums = [-2, -2, 1, 1, -3, 2]` | Two's complement sign-bit corruption in shifts | Use bitwise logical operators (`^`, `&`, `~`) which operate uniformly on raw 32-bit patterns regardless of sign |
| **Lowest Set Bit Overflow on `int.MinValue`** | `diff = int.MinValue` ($-2^{31}$) | `-diff` causes `System.OverflowException` in checked arithmetic | Compute mask via unsigned cast: `int mask = (int)((uint)diff & (uint)(-diff))` or `diff & (-diff)` in unchecked block |
| **KMP Pattern Equals Text** | `text = "abc", pat = "abc"` | Pointer increments out of range on exact terminal match | Check `j == pat.Length` immediately; text loop condition strictly $i < N$ |
| **Rabin-Karp Pathological Collisions** | `text = "aaaa...", pat = "aaaa"` | $O(N \cdot M)$ worst-case degradation from naive collisions | Enforce full string equality check (`text.AsSpan().SequenceEqual(pat)`) only when polynomial hashes match |

---

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)

#### Synthesis Drill: 2D Matrix Traversal vs. Coordinate Binary Search
- **Staircase / Saddleback Search:** Matrix sorted row-wise and column-wise. Start at Top-Right `(0, N-1)`. Compare with target: if smaller, move down (`r++`); if larger, move left (`c--`). Discards an entire row or column in $O(1)$ time, achieving $O(M + N)$ total search time.
- **Flattened 2D Binary Search:** If each row's first element > previous row's last element, treat as flat 1D array of size $M 	imes N$: `row = mid / N`, `col = mid % N`. $O(\log(M \cdot N))$.


## 2. ⏱️ TIMED SIMULATION DRILL (60 Minutes Total)

Simulate a Big Tech technical screen. Allocate **25–30 minutes per problem**:

---

### Challenge A (30 Mins): LeetCode 54 — Spiral Matrix (Medium)

> Given an `m x n` `matrix`, return all elements of the `matrix` in **spiral order**.
>
> **Constraints:**
> - $m == matrix.Length$
> - $n == matrix[i].Length$
> - $1 \le m, n \le 10$
> - $-100 \le matrix[i][j] \le 100$

#### The 60-Second Diagnostic:
- Matrix is non-square ($M \ne N$ possible).
- Layer-by-layer peeling requires 4 boundary pointers: `top = 0, bottom = m - 1, left = 0, right = n - 1`.
- When $M = 1$ (single row) or $N = 1$ (single column), backward sweeps will re-read elements if not guarded by `top <= bottom` and `left <= right`.

#### Production C# Implementation:
```csharp
public class SolutionSpiralSimulation {
    public IList<int> SpiralOrder(int[][] matrix) {
        var result = new List<int>();
        if (matrix == null || matrix.Length == 0) return result;

        int top = 0;
        int bottom = matrix.Length - 1;
        int left = 0;
        int right = matrix[0].Length - 1;

        while (top <= bottom && left <= right) {
            // 1. Traverse Right across top boundary
            for (int c = left; c <= right; c++) {
                result.Add(matrix[top][c]);
            }
            top++;

            // 2. Traverse Down along right boundary
            for (int r = top; r <= bottom; r++) {
                result.Add(matrix[r][right]);
            }
            right--;

            // 3. Traverse Left across bottom boundary (Guard against single-row duplicate)
            if (top <= bottom) {
                for (int c = right; c >= left; c--) {
                    result.Add(matrix[bottom][c]);
                }
                bottom--;
            }

            // 4. Traverse Up along left boundary (Guard against single-col duplicate)
            if (left <= right) {
                for (int r = bottom; r >= top; r--) {
                    result.Add(matrix[r][left]);
                }
                left++;
            }
        }

        return result;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(M \times N)$ — each element is added to the result exactly once.
- **Space Complexity:** $O(1)$ auxiliary space (excluding the output list).

---

### Challenge B (30 Mins): LeetCode 137 — Single Number II (Medium)

> Given an integer array `nums` where every element appears **three times** except for one, which appears **exactly once**. Find the single element and return it.
> You must implement a solution with a linear runtime complexity and use only **constant extra space**.
>
> **Constraints:**
> - $1 \le nums.Length \le 3 \times 10^4$
> - $-2^{31} \le nums[i] \le 2^{31} - 1$

#### The 60-Second Diagnostic:
1. **Why standard XOR fails:** If numbers appear 3 times, $x \oplus x \oplus x = x$ (they do not cancel to zero!).
2. **Modulo 3 Bit Counting:**
   - Every bit position across all numbers will have a sum of set bits equal to either $3k$ (if the unique number had a `0` at that bit) or $3k + 1$ (if the unique number had a `1` at that bit).
   - If we sum the bits at each of the 32 bit positions modulo 3, the result is the exact binary representation of the unique number!
3. **The Optimal Finite State Machine ($O(1)$ Space):**
   - We need to count set bits modulo 3 ($0 \to 1 \to 2 \to 0$).
   - A single bit cannot count to 2. We need **two bits** to represent 3 states:
     - State 0: `ones = 0, twos = 0` (0 times)
     - State 1: `ones = 1, twos = 0` (1 time)
     - State 2: `ones = 0, twos = 1` (2 times)
     - Reset: When incoming bit arrives at State 2 $\to$ resets to State 0!
   - State transition logic:
     - `ones = (ones ^ num) & ~twos;`
     - `twos = (twos ^ num) & ~ones;`

#### Production C# Implementation:
```csharp
public class SolutionSingleNumberII {
    public int SingleNumber(int[] nums) {
        int ones = 0; // Tracks bits that have appeared 1 time (mod 3)
        int twos = 0; // Tracks bits that have appeared 2 times (mod 3)

        foreach (int num in nums) {
            // Add num to ones; if it was already in twos, reset to 0
            ones = (ones ^ num) & ~twos;

            // Add num to twos; if it is now in ones, reset to 0
            twos = (twos ^ num) & ~ones;
        }

        // 'ones' holds the bits of the number that appeared exactly 1 time
        return ones;
    }
}
```

#### Complexity Analysis:
- **Time Complexity:** $O(N)$ — single pass over `nums`.
- **Space Complexity:** **$O(1)$ auxiliary space** — strictly two 32-bit integer registers (`ones`, `twos`).

---

## 3. 🔍 Common Interview Failure Modes & Root Cause Analysis

### Bug 1: Non-Square Spiral Duplicate Reading
- **Symptom:** On a $1 \times 4$ matrix `[[1, 2, 3, 4]]`, code outputs `[1, 2, 3, 4, 3, 2, 1]`.
- **Root Cause:** Step 1 increments `top` from $0 \to 1$, making `top > bottom`. Without an explicit `if (top <= bottom)` check before Step 3, the bottom loop runs in reverse on the same row.
- **Fix:** Always verify `top <= bottom` before Step 3, and `left <= right` before Step 4.

### Bug 2: Operator Precedence with Bit Shifts
- **Symptom:** `int mask = 1 << 20 - 1;` evaluates to `1 << 19` instead of $2^{20} - 1$ ($1,048,575$)!
- **Root Cause:** In C#, subtraction `-` has **higher operator precedence** than bit shift `<<`! So `1 << 20 - 1` is parsed as `1 << (20 - 1)`.
- **Fix:** Always explicitly parenthesize bit shifts: `(1 << 20) - 1`.

### Bug 3: Negative Remainder in Rolling Hashes
- **Symptom:** Rolling hash produces negative numbers, failing hash comparisons.
- **Root Cause:** In C#, `-5 % 10 = -5`.
- **Fix:** Universally wrap with `((val % MOD) + MOD) % MOD`.

### Bug 4: Subtraction Overflow in Comparers
- **Symptom:** Sorting `points` in LeetCode 452 fails with `-2147483648`.
- **Root Cause:** `a[0] - b[0]` overflows 32-bit signed integers.
- **Fix:** Always use `a[0].CompareTo(b[0])`.

---

## 4. 📈 Week 5 Milestone Audit & Confidence Scorecard

Evaluate your readiness across Week 5 competencies:

| Day | Topic | Can you code it in 15 mins without hints? | Invariant Understood? |
| :---: | :--- | :---: | :---: |
| **Day 29** | In-Place Matrix Rotation & Spiral Matrix | [ ] Yes | [ ] Yes |
| **Day 30** | Virtual 1D Binary Search & Saddleback Search | [ ] Yes | [ ] Yes |
| **Day 31** | Rabin-Karp Rolling Hash & Safe Modulo | [ ] Yes | [ ] Yes |
| **Day 32** | KMP Pattern Matching & The $\pi$-Array | [ ] Yes | [ ] Yes |
| **Day 33** | Bit Manipulation Basics & Array XOR | [ ] Yes | [ ] Yes |
| **Day 34** | Integration & Modulo-3 Bit State Machine | [ ] Yes | [ ] Yes |

---

## 5. 🎯 Capstone Checkpoint Questions

Before stepping into the Day 35 Phase 1 Milestone Assessment, test your mastery:

1. **State Machine Bit Derivation:** In LeetCode 137, trace the values of `ones` and `twos` when the stream of numbers is `[5, 5, 5]`. Show how the state resets to `(0, 0)` after the third 5.
2. **KMP vs Rabin-Karp Worst Case:** Construct a pathological input pair for `haystack` and `needle` that causes a naive Rabin-Karp implementation (without double-hashing) to degrade to $O(N \times M)$ time. Why does KMP remain strictly $O(N + M)$ on this same input?
3. **Saddleback Search vs Virtual 1D:** What single constraint in a 2D matrix allows you to upgrade from $O(M + N)$ Saddleback Search to $O(\log(M \times N))$ Virtual 1D Binary Search?
4. **Spiral Boundary Invariant:** In an $N \times N$ matrix where $N$ is odd (e.g. $3 \times 3$), how many full boundary cycles occur, and which pointer values identify the final center element?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 034 (Week 05)` |
| **Title** | Week 5 — Day 34: Week 5 Integration & Timed Simulation |
| **Phase / Week** | Phase 01 Arrays And Strings — Week 05 2d Matrices String Matching Bitwise |
| **Direct Prerequisite** | [day-033-bit-manipulation-basics-array-xor-patterns](day-033-bit-manipulation-basics-array-xor-patterns.md) |
| **Primary Concrete Artifacts** | the core algorithm/container structures implemented above |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, synthesize cross-pattern selection rules, verify invariants under combined constraints, and profile end-to-end tradeoffs.
- **Prerequisite Math & Syntax Refresher:** Row-major index flattening (`idx = r * cols + c`), transpose/reflection symmetries, two's complement representation, and XOR abelian group identities ($x \oplus x = 0$, $x \oplus 0 = x$).
- **In Scope:** 2D matrix traversal/in-place symmetry transforms, saddleback search, and fundamental bitwise/XOR array patterns.
- **Out of Scope:** Dense BLAS/Strassen linear algebra (Phase 9) and SIMD hardware intrinsics/SWAR (Phase 11).

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** $R \times C$ grid $M[r, c]$ or bit-vector word; **Interface:** `Get(r, c)`, `Rotate90()`, `Search(target)`, bitwise masks; **Representation:** jagged `T[][]` vs rectangular `T[,]` vs flat 1D `T[R * C]`; **Implementation:** cache-friendly row-major traversal and in-place 4-way cycle swaps.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: non-null rectangular matrix ($R \ge 0, C \ge 0$), square ($R = C$) for in-place 90-degree rotation. Edge inputs: $0 \times 0$, $1 \times 1$, $1 \times N$ row vector, $N \times 1$ column vector, `int.MinValue` sign-bit negation.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Unit-cost Word-RAM ($w = 64$); explicitly account for spatial locality (row-major $O(RC/B)$ cache transfers vs column-major cache misses).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | $4 \times 4$ matrix traced across 4-way layer rotation or staircase search from top-right corner. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | $1 \times 1$ matrix, rectangular $2 \times 5$ matrix, and `int.MinValue` (`-2147483648`) under bitwise negation. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Column-major traversal of a $4096 \times 4096$ matrix causing power-of-2 cache-set conflict thrashing compared to row-major or tiled traversal. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Layer/boundary shrinking invariant (`top <= bottom`, `left <= right`) and staircase elimination invariant (each step strictly eliminates one full row or column).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Span<T>` over flat `T[]`, `System.Numerics.BitOperations`, `System.Buffers.ArrayPool<T>`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs` (`PopCount`, `TrailingZeroCount`, `LeadingZeroCount`)
  - `src/libraries/System.Private.CoreLib/src/System/Array.cs` (rectangular vs SZArray layout)
- **Runtime Guarantees, Optimizations & Limitations:** In .NET, multi-dimensional `T[,]` arrays incur extra bounds/stride math compared to jagged `T[][]` or flattened 1D `T[r * cols + c]` via `Span<T>`. `BitOperations` maps directly to hardware instructions (`POPCNT`, `TZCNT`, `LZCNT`) on x64/ARM64.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Square and skewed rectangular matrices ($R \gg C$ and $C \gg R$). |
| **Scaling Sizes (`n`)** | $N \times N$ with $N \in \{64, 512, 2048, 4096\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom the core algorithm/container structures implemented above side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Flatten `T[,]` to 1D `T[]` with `r * cols + c` indexing and apply cache blocking (32x32 or 64x64 tiles) for in-place/out-of-place transposes.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
