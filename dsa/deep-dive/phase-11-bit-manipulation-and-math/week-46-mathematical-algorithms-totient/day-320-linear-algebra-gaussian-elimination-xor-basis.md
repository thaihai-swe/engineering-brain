# Week 46 — Day 320: Linear Algebra: Gaussian Elimination & XOR Basis over $\mathrm{GF}(2)$

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Framework Analysis

```
                              ┌────────────────────────────────────────┐
                              │      LINEAR ALGEBRA FOR ALGORITHMS     │
                              │   GAUSSIAN ELIMINATION & XOR BASIS GF(2)│
                              └──────────────────┬─────────────────────┘
                                                 │
            ┌───────────────────────────┬────────┴────────────┬────────────────────────────┐
            ▼                           ▼                     ▼                            ▼
     [WHO / AUDIENCE]            [WHAT / CORE]          [WHEN TO USE]                [WHERE / MEMORY]
  • Systems & Graphics Eng.   • Row Echelon Form (REF) • Systems Ax = b            • 64-bit ulong bitsets
  • Cryptanalytic Engineers   • Partial Pivoting       • Cyclic Markov Chains       • 64x Bit-Parallel ALUs
  • Competitive Programmers   • GF(2) Bit-Parallelism  • Maximum XOR Subsets        • L1 cache lines (dense)
                              • Linear XOR Basis       • Solvability on Graphs      • Stack-allocated arrays
                                                 │
                                                 ├─────────────────────────────────────────┐
                                                 ▼                                         ▼
                                          [WHY IT MATTERS]                           [HOW IT WORKS]
                                    • O(N³) forward elimination reduces systems • Partial pivoting avoids drift
                                    • 64x hardware acceleration via bitwise XOR • Invert candidate bits high to low
                                    • Greedy O(log max) queries over XOR space  • Insert into basis or discard
                                    • Solves cyclic probability DP exactly       if linearly dependent
```

#### 1. WHO
- **The Staff Systems & Competitive Algorithms Engineer:** Solves high-dimension coupled systems of linear equations arising in cyclic dynamic programming (expected values and hitting times on Markov graphs), circuit analysis (Kirchhoff's laws), and discrete game theory (Lights Out, Nim-sum spaces).
- **The Cryptanalyst:** Attacks stream ciphers and linear feedback shift registers (LFSRs) by solving linear congruence equations over the Galois field $\mathrm{GF}(2)$ using bit-parallel Gaussian elimination.
- **The CPU Hardware Subsystem:** Maps 64 simultaneous boolean equations into a single 64-bit machine word (`ulong`). Row elimination operations $(R_i \leftarrow R_i \oplus R_j)$ compile to a single hardware instruction (`xor reg, reg`), achieving a $64\times$ speedup over scalar boolean loops.

#### 2. WHAT
- **Gaussian Elimination over $\mathbb{R}$:** Transforms an augmented matrix $[A \mid b]$ into **Row Echelon Form (REF)** via elementary row operations:
  1. Row swapping ($R_i \leftrightarrow R_j$).
  2. Row scalar multiplication ($R_i \leftarrow c R_i$ where $c \ne 0$).
  3. Row linear addition ($R_i \leftarrow R_i + c R_j$).
- **Partial Pivoting:** At each column $c$, selects the row $r \ge c$ with the maximum absolute pivot $|A_{r, c}|$. This suppresses catastrophic floating-point cancellation and division-by-zero errors.
- **Gaussian Elimination over $\mathrm{GF}(2)$:** Replaces real arithmetic with the finite field of two elements $\mathbb{F}_2 = \{0, 1\}$:
  $$\text{Addition: } a \oplus b \quad (\text{XOR})$$
  $$\text{Multiplication: } a \wedge b \quad (\text{AND})$$
  Subtraction is identical to addition ($a - b \equiv a + b \equiv a \oplus b$).
- **Linear XOR Basis:** A minimal set of linearly independent vectors $B = \{b_0, b_1, \dots, b_{k-1}\}$ that spans the same subspace under bitwise XOR as an entire dataset $S$:
  $$\operatorname{span}(B) = \operatorname{span}(S) = \left\{ \bigoplus_{x \in T} x : T \subseteq S \right\}$$
  - The basis size is bounded by the number of bits: $|B| \le \log_2(\max(S)) \le 64$.
  - Insertion takes $\mathcal{O}(\text{bits}) = \mathcal{O}(1)$ time.
  - Maximum XOR subset sum query takes $\mathcal{O}(\text{bits}) = \mathcal{O}(1)$ time.
  - The total number of distinct XOR values obtainable from any subset of $S$ is exactly $2^{|B|}$.

#### 3. WHEN
- **When to Use Gaussian Elimination:**
  - Solving $Ax = b$ where $N \le 500$ ($\mathcal{O}(N^3) \approx 1.25 \times 10^8$ operations).
  - Calculating matrix determinants ($\det(A) = (-1)^{\text{swaps}} \prod A_{i, i}$).
  - Finding the stationary distribution or absorption probabilities of a finite Markov chain with cycles.
- **When to Use Linear XOR Basis:**
  - Finding the maximum/minimum XOR sum of any subset of an array.
  - Determining if a target value $K$ can be formed by XORing a subset of elements.
  - Finding the $K$-th smallest XOR sum of all subsets.
  - Counting distinct XOR subset values ($2^{|B|}$).

#### 4. WHERE
- **Physical Memory Architecture:**
  - In $\mathrm{GF}(2)$ systems, an $N \times N$ matrix with $N = 64$ requires only $64$ `ulong` integers ($64 \times 8 = 512$ bytes!), fitting entirely inside a single L1 data cache block (8 cache lines).
  - Linear XOR basis requires only an array of $64$ `ulong` elements (512 bytes), held in registers or L1 cache throughout algorithm execution.
- **Production Systems:**
  - Compiler register allocation (chordal graph coloring and matrix rank tests).
  - High-frequency market-making models solving linear Bellman systems for optimal execution.

#### 5. WHY
- **Taming Exponential Combinatorial Spaces:** An array of $N = 100,000$ integers has $2^{100,000}$ subsets. Testing all subsets for the maximum XOR sum is impossible. The Linear XOR Basis compresses the $2^{100,000}$ space into a basis of at most $64$ vectors, finding the absolute global maximum in $64$ greedy operations ($\approx 20$ nanoseconds).
- **Exact Cyclic Probability Resolution:** Dynamic programming fails when transitions form directed cycles ($dp[u]$ depends on $dp[v]$, and $dp[v]$ depends on $dp[u]$). Gaussian elimination solves these coupled cyclic systems in polynomial time $\mathcal{O}(V^3)$.

#### 6. HOW
- **The Linear XOR Basis Insertion Algorithm:**
  For candidate integer $x$:
  1. Scan bits from most significant (bit 63) down to least significant (bit 0).
  2. If the $i$-th bit of $x$ is 0, continue.
  3. If the $i$-th bit of $x$ is 1:
     - If `basis[i] == 0`: insert $x$ into `basis[i]`, increment `size`, and return `true` (linearly independent).
     - If `basis[i] != 0`: eliminate the $i$-th bit of $x$ by setting $x \leftarrow x \oplus \text{basis}[i]$, and continue scanning lower bits.
  4. If $x$ reduces to 0, $x$ was already in the span of the basis (linearly dependent, return `false`).

---

### 📐 Mathematical Derivations & Vector Space Invariants

#### 1. Invariance of Linear Span under Elementary Row Operations
Let $V$ be a vector space over field $\mathbb{F}$. Let $S = \{v_1, v_2, \dots, v_n\}$ be a set of vectors.
- **Operation 1 ($v_i \leftarrow v_i \oplus v_j$):**
  Any linear combination in $S$ is $\sum c_k v_k$.
  Replacing $v_i$ with $v_i \oplus v_j$:
  $$c_i (v_i \oplus v_j) \oplus (c_j \oplus c_i) v_j = c_i v_i \oplus c_i v_j \oplus c_j v_j \oplus c_i v_j = c_i v_i \oplus c_j v_j$$
  The span is preserved: $\operatorname{span}(S) = \operatorname{span}(S')$.
- **Theorem:** The greedy insertion algorithm maintains the invariant that at every step, the set of non-zero basis elements is **linearly independent**, and its span equals the span of all inserted elements.

#### 2. The Greedy Choice Property for Maximum XOR Subset
```
Theorem: Let basis[i] be the basis element with MSB at bit position i.
         The maximum XOR subset sum can be computed greedily:
         res = 0;
         for i = 63 down to 0:
             if (res ^ basis[i] > res)
                 res = res ^ basis[i];
```
**Proof:**
Suppose we are at bit position $i$.
If bit $i$ of `res` is currently 0, XORing `basis[i]` will turn bit $i$ into 1 (since `basis[i]` has its MSB at bit $i$).
Any decisions made at lower bits $j < i$ can affect only bits $< i$, whose sum is at most $\sum_{j=0}^{i-1} 2^j = 2^i - 1 < 2^i$.
Therefore, turning bit $i$ to 1 provides a value increase strictly greater than the sum of all lower bits combined.
Thus, making the greedy choice to flip bit $i$ to 1 whenever possible is globally optimal. $\blacksquare$

```
VECTOR SPACE COMPRESSION (GF(2)):

Input Set S: [x₁, x₂, x₃, ..., x_N]  (N can be 10⁶; 2^N subsets)
                      │
                      ▼ Linear Insertion (MSB to LSB)
Basis B:
Bit 63: 1xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
Bit 60: 0001xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
Bit 45: 0000000000000000001xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
...
Bit 2:  00000000000000000000000000000000000000000000000000000000000001xx
Bit 0:  0000000000000000000000000000000000000000000000000000000000000001

Maximum Basis Size: ≤ 64 vectors
Max XOR Query: 64 greedy steps!
```

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete standalone enterprise production C# (.NET 8+) implementation containing:
1. `LinearAlgebraEngine`:
   - Real Gaussian Elimination with partial pivoting (`SolveLinearSystem`, `Determinant`).
   - Bit-Parallel Gaussian Elimination over $\mathrm{GF}(2)$ using 64-bit `ulong` masks (`SolveGf2System`).
   - High-performance `XorBasis` struct (insertion, maximum XOR, minimum XOR, membership check, and distinct subset counting).
2. `Program.Main()`: 7 self-validating unit tests verifying every mathematical invariant.

```csharp
using System;
using System.Diagnostics;
using System.Collections.Generic;

namespace NumberTheory.LinearAlgebra
{
    /// <summary>
    /// Master engine for Gaussian Elimination over ℝ, bit-parallel Gaussian Elimination over GF(2),
    /// matrix determinants, and Linear XOR Basis vector spaces.
    /// </summary>
    public static class LinearAlgebraEngine
    {
        private const double Epsilon = 1e-9;

        /// <summary>
        /// Solves a system of linear equations A * x = b over ℝ in O(N³) time
        /// using Gaussian Elimination with Partial Pivoting.
        /// Returns null if the system is singular or inconsistent.
        /// </summary>
        public static double[]? SolveLinearSystem(double[,] A, double[] b)
        {
            int n = b.Length;
            if (A.GetLength(0) != n || A.GetLength(1) != n)
                throw new ArgumentException("Matrix A must be square with dimension matching vector b.");

            // Create augmented matrix [A | b]
            double[,] M = new double[n, n + 1];
            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                    M[i, j] = A[i, j];
                M[i, n] = b[i];
            }

            // Phase 1: Forward Elimination with Partial Pivoting
            for (int col = 0; col < n; col++)
            {
                // Find pivot row maximizing |M[row, col]|
                int pivotRow = col;
                double maxVal = Math.Abs(M[col, col]);
                for (int row = col + 1; row < n; row++)
                {
                    double val = Math.Abs(M[row, col]);
                    if (val > maxVal)
                    {
                        maxVal = val;
                        pivotRow = row;
                    }
                }

                // If pivot is near-zero, matrix is singular
                if (maxVal < Epsilon)
                    return null;

                // Swap current row with pivot row
                if (pivotRow != col)
                {
                    for (int j = col; j <= n; j++)
                    {
                        double temp = M[col, j];
                        M[col, j] = M[pivotRow, j];
                        M[pivotRow, j] = temp;
                    }
                }

                // Eliminate rows below pivot
                for (int row = col + 1; row < n; row++)
                {
                    double factor = M[row, col] / M[col, col];
                    M[row, col] = 0;
                    for (int j = col + 1; j <= n; j++)
                    {
                        M[row, j] -= factor * M[col, j];
                    }
                }
            }

            // Phase 2: Back-Substitution
            double[] x = new double[n];
            for (int i = n - 1; i >= 0; i--)
            {
                double sum = M[i, n];
                for (int j = i + 1; j < n; j++)
                {
                    sum -= M[i, j] * x[j];
                }
                x[i] = sum / M[i, i];
            }

            return x;
        }

        /// <summary>
        /// Computes the determinant of an N x N matrix over ℝ in O(N³) time.
        /// </summary>
        public static double Determinant(double[,] matrix)
        {
            int n = matrix.GetLength(0);
            if (matrix.GetLength(1) != n)
                throw new ArgumentException("Matrix must be square.");

            double[,] M = (double[,])matrix.Clone();
            double det = 1.0;

            for (int col = 0; col < n; col++)
            {
                int pivotRow = col;
                double maxVal = Math.Abs(M[col, col]);
                for (int row = col + 1; row < n; row++)
                {
                    if (Math.Abs(M[row, col]) > maxVal)
                    {
                        maxVal = Math.Abs(M[row, col]);
                        pivotRow = row;
                    }
                }

                if (maxVal < Epsilon) return 0.0;

                if (pivotRow != col)
                {
                    for (int j = col; j < n; j++)
                    {
                        double temp = M[col, j];
                        M[col, j] = M[pivotRow, j];
                        M[pivotRow, j] = temp;
                    }
                    det = -det; // Row swap flips determinant sign
                }

                det *= M[col, col];

                for (int row = col + 1; row < n; row++)
                {
                    double factor = M[row, col] / M[col, col];
                    for (int j = col + 1; j < n; j++)
                    {
                        M[row, j] -= factor * M[col, j];
                    }
                }
            }

            return det;
        }

        /// <summary>
        /// Solves an augmented system of boolean linear equations over GF(2).
        /// Each row is packed into a 64-bit unsigned integer (bit 0 is RHS, bits 1..cols are coefficients).
        /// Returns the rank of the system, or -1 if the system is inconsistent.
        /// </summary>
        public static int SolveGf2System(ulong[] matrix, int rows, int cols)
        {
            int rank = 0;

            for (int c = 1; c <= cols; c++)
            {
                int pivotRow = -1;
                ulong bitMask = 1UL << (cols - c + 1);

                for (int r = rank; r < rows; r++)
                {
                    if ((matrix[r] & bitMask) != 0)
                    {
                        pivotRow = r;
                        break;
                    }
                }

                if (pivotRow == -1) continue;

                // Swap pivot row into rank position
                ulong temp = matrix[rank];
                matrix[rank] = matrix[pivotRow];
                matrix[pivotRow] = temp;

                // Eliminate bit from all other rows using hardware XOR
                for (int r = 0; r < rows; r++)
                {
                    if (r != rank && (matrix[r] & bitMask) != 0)
                    {
                        matrix[r] ^= matrix[rank];
                    }
                }

                rank++;
            }

            // Consistency check: row of form [0 0 ... 0 | 1] has no solution
            for (int r = rank; r < rows; r++)
            {
                if ((matrix[r] & 1UL) != 0)
                    return -1; // Inconsistent
            }

            return rank;
        }

        /// <summary>
        /// Represents a high-speed Linear XOR Basis over GF(2) with up to 64 dimensions.
        /// </summary>
        public struct XorBasis
        {
            private readonly ulong[] _basis;
            public int Size { get; private set; }

            public XorBasis()
            {
                _basis = new ulong[64];
                Size = 0;
            }

            /// <summary>
            /// Attempts to insert x into the XOR basis.
            /// Returns true if x is linearly independent (basis expanded), false otherwise.
            /// Runs in strictly O(bits) = O(1) time.
            /// </summary>
            public bool Insert(ulong x)
            {
                for (int i = 63; i >= 0; i--)
                {
                    if ((x & (1UL << i)) == 0) continue;

                    if (_basis[i] == 0)
                    {
                        _basis[i] = x;
                        Size++;
                        return true;
                    }

                    x ^= _basis[i];
                }
                return false;
            }

            /// <summary>
            /// Returns the maximum possible XOR sum attainable from any subset of elements.
            /// Runs in O(64) greedy operations.
            /// </summary>
            public ulong GetMaxXor()
            {
                ulong res = 0;
                for (int i = 63; i >= 0; i--)
                {
                    if ((res ^ _basis[i]) > res)
                    {
                        res ^= _basis[i];
                    }
                }
                return res;
            }

            /// <summary>
            /// Returns the minimum non-zero XOR sum attainable from any non-empty subset.
            /// </summary>
            public ulong GetMinXor()
            {
                for (int i = 0; i < 64; i++)
                {
                    if (_basis[i] != 0) return _basis[i];
                }
                return 0;
            }

            /// <summary>
            /// Determines whether target value x can be represented as an XOR sum of a subset.
            /// </summary>
            public bool CanRepresent(ulong x)
            {
                for (int i = 63; i >= 0; i--)
                {
                    if ((x & (1UL << i)) == 0) continue;
                    if (_basis[i] == 0) return false;
                    x ^= _basis[i];
                }
                return true;
            }

            /// <summary>
            /// Returns the count of distinct XOR sums attainable by all subsets: 2^Size.
            /// </summary>
            public UInt128 CountDistinctSubsets()
            {
                return (UInt128)1 << Size;
            }
        }
    }

    public class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 LINEAR ALGEBRA & XOR BASIS ENGINE: VERIFYING INVARIANTS");
            Console.WriteLine("==================================================================");

            // TEST 1: Real Gaussian Elimination with Partial Pivoting
            // System:
            //   2x +  y =  5
            //    x + 3y = 10
            // Solution: x = 1, y = 3
            double[,] A1 = { { 2.0, 1.0 }, { 1.0, 3.0 } };
            double[] b1 = { 5.0, 10.0 };
            double[]? x1 = LinearAlgebraEngine.SolveLinearSystem(A1, b1);
            Debug.Assert(x1 != null);
            Debug.Assert(Math.Abs(x1[0] - 1.0) < 1e-6 && Math.Abs(x1[1] - 3.0) < 1e-6,
                "Test 1 Failed: Linear system solution [1.0, 3.0] incorrect.");
            Console.WriteLine("✅ Test 1 Passed: Real Gaussian Elimination with Partial Pivoting Verified.");

            // TEST 2: Real Matrix Determinant
            // det([[2, 1], [1, 3]]) = 2*3 - 1*1 = 5.0
            double det1 = LinearAlgebraEngine.Determinant(A1);
            Debug.Assert(Math.Abs(det1 - 5.0) < 1e-6, $"Test 2 Failed: Determinant expected 5.0, got {det1}.");
            Console.WriteLine("✅ Test 2 Passed: Real Matrix Determinant Calculation Verified.");

            // TEST 3: Singular System Detection
            // System with parallel rows: 2x + 4y = 6, x + 2y = 5 (Inconsistent)
            double[,] A3 = { { 2.0, 4.0 }, { 1.0, 2.0 } };
            double[] b3 = { 6.0, 5.0 };
            double[]? x3 = LinearAlgebraEngine.SolveLinearSystem(A3, b3);
            Debug.Assert(x3 == null, "Test 3 Failed: Singular inconsistent system should return null.");
            Console.WriteLine("✅ Test 3 Passed: Singular System Detection Verified.");

            // TEST 4: Linear XOR Basis Insertion & Maximum XOR Query
            // Elements: {12, 10, 5, 2}
            // 12 = 1100_2, 10 = 1010_2, 5 = 0101_2, 2 = 0010_2
            // Max XOR subset: 12 ^ 2 ^ 1 = 15
            var basis = new LinearAlgebraEngine.XorBasis();
            ulong[] testVals = { 12, 10, 5, 2 };
            foreach (ulong v in testVals)
            {
                basis.Insert(v);
            }
            ulong maxXor = basis.GetMaxXor();
            Debug.Assert(maxXor == 15, $"Test 4A Failed: Max XOR expected 15, got {maxXor}.");
            Debug.Assert(basis.Size == 4, $"Test 4B Failed: Expected basis size 4, got {basis.Size}.");
            Console.WriteLine("✅ Test 4 Passed: Linear XOR Basis Insertion & Max XOR Query Verified.");

            // TEST 5: Linear XOR Basis Membership & Subspace Representation
            Debug.Assert(basis.CanRepresent(12), "Test 5A Failed: Basis should represent 12.");
            Debug.Assert(basis.CanRepresent(10), "Test 5B Failed: Basis should represent 10.");
            Debug.Assert(basis.CanRepresent(12 ^ 10), "Test 5C Failed: Basis should represent 12 ^ 10.");
            Debug.Assert(basis.CanRepresent(15), "Test 5D Failed: Basis should represent 15.");
            Debug.Assert(!basis.CanRepresent(16), "Test 5E Failed: Basis cannot represent 16.");
            Console.WriteLine("✅ Test 5 Passed: Subspace Membership (CanRepresent) Verified.");

            // TEST 6: Distinct XOR Subset Count
            // 4 independent basis elements generate 2^4 = 16 distinct XOR values
            UInt128 distinctCount = basis.CountDistinctSubsets();
            Debug.Assert(distinctCount == 16, $"Test 6 Failed: Distinct subsets expected 16, got {distinctCount}.");
            Console.WriteLine("✅ Test 6 Passed: Distinct XOR Subspace Count (2^Size = 16) Verified.");

            // TEST 7: Bit-Parallel GF(2) System Solver
            // System of 3 equations in 3 variables over GF(2):
            //   x1 ^ x2      = 1   (pack: 110_2 << 1 | 1 = 0b1101 = 13)
            //        x2 ^ x3 = 0   (pack: 011_2 << 1 | 0 = 0b0110 = 6)
            //   x1      ^ x3 = 1   (pack: 101_2 << 1 | 1 = 0b1011 = 11)
            // Dependent equations (eq1 ^ eq2 = eq3), consistent with rank = 2
            ulong[] gf2Matrix = {
                (1UL << 3) | (1UL << 2) | (0UL << 1) | 1UL,
                (0UL << 3) | (1UL << 2) | (1UL << 1) | 0UL,
                (1UL << 3) | (0UL << 2) | (1UL << 1) | 1UL
            };
            int rank = LinearAlgebraEngine.SolveGf2System(gf2Matrix, 3, 3);
            Debug.Assert(rank == 2, $"Test 7 Failed: GF(2) rank expected 2, got {rank}.");
            Console.WriteLine("✅ Test 7 Passed: Bit-Parallel GF(2) Gaussian Elimination Verified.");

            Console.WriteLine("==================================================================");
            Console.WriteLine("🎉 ALL 7 UNIT TESTS PASSED! LINEAR ALGEBRA & XOR BASIS CERTIFIED.");
            Console.WriteLine("==================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 📊 Algorithmic Complexity Profile

| Algorithm / Component | Time Complexity | Auxiliary Space | Bottleneck / Hardware Constraint |
| :--- | :--- | :--- | :--- |
| **Real Gaussian Elimination** | $\mathcal{O}(N^3)$ | $\mathcal{O}(N^2)$ | Row elimination inner loop / memory writes |
| **Real Matrix Determinant** | $\mathcal{O}(N^3)$ | $\mathcal{O}(N^2)$ | Row swapping and pivot scaling |
| **Bit-Parallel GF(2) Solver** | $\mathcal{O}(N^3 / 64)$ | $\mathcal{O}(N)$ | Hardware 64-bit XOR execution units |
| **XOR Basis Insertion** | $\mathcal{O}(\text{bits}) = \mathcal{O}(1)$ | $\mathcal{O}(\text{bits}) = 512\text{ B}$ | 64 iterations of register shift/XOR |
| **XOR Basis Max Query** | $\mathcal{O}(\text{bits}) = \mathcal{O}(1)$ | $\mathcal{O}(1)$ | 64 greedy register comparisons |
| **XOR Basis CanRepresent** | $\mathcal{O}(\text{bits}) = \mathcal{O}(1)$ | $\mathcal{O}(1)$ | 64 iterations of reduction |

---

### ⚡ Bit-Parallelism: Why $\mathrm{GF}(2)$ is $64\times$ Faster

In real Gaussian elimination:
- Subtracting row $j$ from row $i$ requires $N$ floating-point multiplications and $N$ floating-point subtractions.
- For $N = 64$: $64$ double mults $+ 64$ double subs $= 128$ floating-point instructions.

In $\mathrm{GF}(2)$ with bit-packing:
- 64 boolean values fit inside a single `ulong` (64 bits).
- Adding row $j$ to row $i$ in $\mathrm{GF}(2)$ is evaluated as:
  ```csharp
  matrix[i] ^= matrix[j];
  ```
- **Exactly 1 CPU instruction (`xor`) eliminates 64 variables simultaneously!**
- This provides an asymptotic $64\times$ acceleration and keeps all $64$ rows inside a single 512-byte cache line block.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Solving $Ax = b$ with Partial Pivoting

#### Problem Statement
Solve the system:
$$2x + y = 5$$
$$x + 3y = 10$$

#### Step-by-Step Elimination
1. **Augmented Matrix $[A \mid b]$:**
   $$\begin{pmatrix} 2 & 1 & \bigm| & 5 \\ 1 & 3 & \bigm| & 10 \end{pmatrix}$$
2. **Column 0 Pivot:**
   Pivots: $|M[0, 0]| = 2$, $|M[1, 0]| = 1$. Maximum is at row 0. No swap needed.
   Factor for Row 1: $f = M[1, 0] / M[0, 0] = 1 / 2 = 0.5$.
   Row 1 update: $R_1 \leftarrow R_1 - 0.5 R_0$:
   - $M[1, 0] = 1 - 0.5(2) = 0$
   - $M[1, 1] = 3 - 0.5(1) = 2.5$
   - $M[1, 2] = 10 - 0.5(5) = 7.5$
   Upper triangular matrix:
   $$\begin{pmatrix} 2 & 1 & \bigm| & 5 \\ 0 & 2.5 & \bigm| & 7.5 \end{pmatrix}$$
3. **Back-Substitution:**
   - From Row 1: $2.5 y = 7.5 \implies y = 7.5 / 2.5 = 3$.
   - From Row 0: $2x + y = 5 \implies 2x + 3 = 5 \implies 2x = 2 \implies x = 1$.
   Solution: $x = 1, y = 3$. Exact match!

---

### Walkthrough 2: Linear XOR Basis Insertion Trace

#### Problem Statement
Insert numbers $S = \{12, 10, 5, 2\}$ into an XOR Basis and find the maximum XOR subset.

#### Trace
1. **Insert 12:** Binary $12 = (1100)_2$.
   - MSB is bit 3. `basis[3] == 0`.
   - Store: `basis[3] = 12` ($1100_2$).
2. **Insert 10:** Binary $10 = (1010)_2$.
   - MSB is bit 3. `basis[3]` is occupied ($1100_2$).
   - Reduce: $10 \oplus 12 = (1010)_2 \oplus (1100)_2 = (0110)_2 = 6$.
   - MSB of 6 is bit 2. `basis[2] == 0`.
   - Store: `basis[2] = 6` ($0110_2$).
3. **Insert 5:** Binary $5 = (0101)_2$.
   - MSB is bit 2. `basis[2]` is occupied ($0110_2$).
   - Reduce: $5 \oplus 6 = (0101)_2 \oplus (0110)_2 = (0011)_2 = 3$.
   - MSB of 3 is bit 1. `basis[1] == 0`.
   - Store: `basis[1] = 3` ($0011_2$).
4. **Insert 2:** Binary $2 = (0010)_2$.
   - MSB is bit 1. `basis[1]` is occupied ($0011_2$).
   - Reduce: $2 \oplus 3 = (0010)_2 \oplus (0011)_2 = (0001)_2 = 1$.
   - MSB of 1 is bit 0. `basis[0] == 0`.
   - Store: `basis[0] = 1` ($0001_2$).
5. **Final Basis Elements:**
   - `basis[3] = 12` ($1100_2$)
   - `basis[2] = 6`  ($0110_2$)
   - `basis[1] = 3`  ($0011_2$)
   - `basis[0] = 1`  ($0001_2$)
6. **Query Maximum XOR:**
   Start with `res = 0`:
   - Bit 3: `res ^ 12 = 12 > 0` $\implies$ `res = 12` ($1100_2$).
   - Bit 2: `res ^ 6 = 12 ^ 6 = 10 < 12` $\implies$ skip.
   - Bit 1: `res ^ 3 = 12 ^ 3 = 15 > 12` $\implies$ `res = 15` ($1111_2$).
   - Bit 0: `res ^ 1 = 15 ^ 1 = 14 < 15` $\implies$ skip.
   Global maximum XOR is **15**. Perfect match!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: [LeetCode 1835] Find XOR Sum of All Pairs Bitwise AND
Given two integer arrays `arr1` and `arr2`, find $(a_1 \wedge b_1) \oplus (a_1 \wedge b_2) \dots \oplus (a_n \wedge b_m)$.
- **Algebraic Insight:** The bitwise AND distributes over bitwise XOR!
  $$(a \wedge b) \oplus (a \wedge c) = a \wedge (b \oplus c)$$
  Therefore:
  $$\bigoplus_{i=1}^n \bigoplus_{j=1}^m (a_i \wedge b_j) = \left( \bigoplus_{i=1}^n a_i \right) \wedge \left( \bigoplus_{j=1}^m b_j \right)$$
  Computable in $\mathcal{O}(N + M)$ time with zero matrix operations!

### Problem 2: Expected Steps on Graph with Cycles (Markov Hitting Times)
In a directed graph, compute the expected number of steps to reach target node $T$ from start node $S$, where at each node $u$ we choose an outgoing edge uniformly at random.
- **Formulation:**
  For each vertex $u \ne T$:
  $$E[u] = 1 + \frac{1}{\operatorname{deg}(u)} \sum_{(u, v) \in E} E[v]$$
  Boundary condition: $E[T] = 0$.
  This is an $N \times N$ linear system $A x = b$.
  Solve using Gaussian elimination in $\mathcal{O}(V^3)$ time.

### Problem 3: The Lights Out Puzzle on an $N \times M$ Grid
A grid of lights are on or off. Toggling a light flips its state and the states of its 4 orthogonal neighbors. Determine the sequence of toggles to turn all lights off.
- **Formulation:**
  Each light $(r, c)$ has a binary toggle variable $x_{r, c} \in \{0, 1\}$.
  State equation for cell $(r, c)$:
  $$x_{r, c} \oplus \bigoplus_{(nr, nc) \in \text{neighbors}} x_{nr, nc} = \text{initial\_state}[r, c]$$
  Solve the resulting system over $\mathrm{GF}(2)$ using bit-parallel Gaussian elimination in $\mathcal{O}((NM)^3 / 64)$ time.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 🗺️ Linear Algebra Solver Decision Matrix

```mermaid
flowchart TD
    Start["Linear System Problem"] --> CheckType{"What is the underlying field / structure?"}
    
    CheckType -- "Real numbers ℝ (Probabilities, Continuous)" --> RealGauss["Gaussian Elimination with Partial Pivoting<br/>• O(N³) complexity<br/>• Determinant calculation<br/>• Check consistency |M[row, col]| < ε"]
    
    CheckType -- "Boolean GF(2) (Lights Out, Logic)" --> GF2Gauss["Bit-Parallel GF(2) Elimination<br/>• O(N³/64) complexity<br/>• 64 variables packed into ulong<br/>• Hardware XOR instructions"]
    
    CheckType -- "Subset XOR Optimization" --> XorBasis["Linear XOR Basis<br/>• Up to 64 basis elements<br/>• O(log max) greedy max/min<br/>• 2^Size distinct subset counts"]
```

---

## 7. 🎯 Daily Checkpoint Questions

### 1. Invariant & Algebraic Proof
> **Question:** In Gaussian elimination over $\mathbb{R}$, why is partial pivoting strictly necessary even when no diagonal element is exactly zero?
>
> **Answer:**
> In floating-point arithmetic, dividing by a pivot that is extremely small in magnitude (e.g., $10^{-14}$) causes the elimination factor $f = M[row, col] / M[col, col]$ to become enormous (e.g., $10^{14}$).
> When subtracting $f \cdot M[col, j]$ from $M[row, j]$, the high-order bits of the large product completely overshadow the original values in $M[row, j]$, causing catastrophic loss of precision (swamping) in the 53-bit mantissa.
> Partial pivoting guarantees that the pivot is the largest element in the column, ensuring $|f| \le 1.0$. This prevents numbers from exploding in magnitude and bounds numerical roundoff error.

---

### 2. Algorithmic Contrast: GF(2) vs. Real Elimination
> **Question:** Why does Gaussian elimination over $\mathrm{GF}(2)$ not require partial pivoting or floating-point epsilon comparisons?
>
> **Answer:**
> In $\mathrm{GF}(2)$, the only non-zero element is $1$.
> There are no varying scalar magnitudes, no transcendental values, and no intermediate rounding errors.
> A pivot is either $1$ (valid pivot) or $0$ (invalid pivot).
> Therefore, finding a pivot requires only locating any row with a $1$ at the target column. Swapping that row into the pivot position is exact, and row elimination via XOR is exact with zero numerical instability.

---

### 3. Space Complexity Invariant: XOR Basis Size
> **Question:** Prove why a Linear XOR Basis over 64-bit unsigned integers can contain at most 64 elements, regardless of how many millions of integers are inserted.
>
> **Answer:**
> The vector space of 64-bit unsigned integers under bitwise XOR is isomorphic to the vector space $(\mathbb{Z}_2)^{64}$ over the field $\mathbb{F}_2$.
> In linear algebra, the dimension of a vector space is the maximum number of linearly independent vectors it can contain.
> Since $(\mathbb{Z}_2)^{64}$ has dimension 64, any set of more than 64 vectors is guaranteed to be linearly dependent.
> In the basis algorithm, each non-zero basis element `basis[i]` has its most significant bit at a unique position $i \in [0, 63]$.
> Because there are only 64 distinct bit positions, at most 64 non-zero basis elements can ever exist. Any subsequent candidate will be reduced to 0 by the existing basis elements.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 320 (Week 46)` |
| **Title** | Week 46 — Day 320: Linear Algebra: Gaussian Elimination & XOR Basis over $\mathrm{GF}(2)$ |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 46 Mathematical Algorithms Totient |
| **Direct Prerequisite** | [day-319-number-theoretic-transform-ntt-fft-over-z-mod](day-319-number-theoretic-transform-ntt-fft-over-z-mod.md) |
| **Primary Concrete Artifacts** | `LinearAlgebraEngine`, `XorBasis` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `LinearAlgebraEngine`, `XorBasis`.
- **Prerequisite Math & Syntax Refresher:** Two's complement arithmetic, submask iteration (`for (int s = m; s > 0; s = (s - 1) & m)` summing to $3^n$), Euclidean GCD, Bézout's identity, Fermat/Euler modular inverses, Chinese Remainder Theorem, and Sieve of Eratosthenes ($O(n \log \log n)$).
- **In Scope:** Bitwise foundations, submask enumeration, SIMD/SWAR/hardware intrinsics, number theory (primes, modular arithmetic, totient, Möbius), and linear algebra (Gaussian elimination / matrix exponentiation).
- **Out of Scope:** Side-channel-resistant cryptographic implementations and arbitrary-precision symbolic algebra engines.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** exact bit-vector or algebraic ring/field operation; **Interface:** `PopCount`, `ModPow`, `ModInverse`, `Sieve`, `MatMul`; **Representation:** 64-bit `ulong` words, `Vector256<T>`, or `long[,]` mod $M$; **Implementation:** branchless bit intrinsics, binary exponentiation, and segmented sieves.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: modulus $M > 1$ (prime $M$ for Fermat inverse; $\gcd(a, M) = 1$ for extended-GCD inverse); shift counts masked to `0..63`. Edge inputs: $0$, $1$, `int.MinValue`, negative dividends in C# `%` (remainder can be negative: use `((x % m) + m) % m`).

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Explicitly distinguish **Word-RAM** ($O(1)$ per 64-bit word op) from **Bit-Cost model** ($O(\log n)$ bit ops for addition, $O((\log n)^2)$ or $O(\log n \log \log n)$ for arbitrary-precision `BigInteger` multiplication).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small modulus ($M = 10^9 + 7$ or $M = 13$) computing $a^e \bmod M$, extended GCD, or iterating all submasks of `0b10110`. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | $0^0$, negative operand modulo (`-3 % 5 == -3` in C#), `1 << 32` shift-count masking in C#, and non-invertible residue when $\gcd(a, M) > 1$. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Intermediate overflow in `(a * b) % m` when $m \approx 10^{18}$ (requires `UInt128` in .NET 7+ instead of `ulong`) and naive trial division on $10^{12}$ primes. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Binary exponentiation invariant (`result * base^exp == a^e (mod m)`), Euclidean invariant (`gcd(a, b) == gcd(b, a % b)`), and sieve invariant (all composites $\le p^2$ are already marked).
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Numerics.BitOperations`, `System.Runtime.Intrinsics` (`Vector128`/`Vector256`/`Avx2`/`ArmBase`), `System.Numerics.BigInteger`, `System.UInt128`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Numerics/BitOperations.cs`
  - `src/libraries/System.Runtime.Numerics/src/System/Numerics/BigInteger.cs`
  - `src/libraries/System.Private.CoreLib/src/System/UInt128.cs`
- **Runtime Guarantees, Optimizations & Limitations:** `BitOperations` compiles to single-cycle CPU instructions when supported; `UInt128` (.NET 7+) enables overflow-free 64-bit modular multiplication without `BigInteger` heap allocations. C# `%` is truncated remainder (keeps dividend sign), unlike Python's floored `%`.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Random 64-bit integers, worst-case Fibonacci pairs for Euclidean GCD, and dense vs sparse bitmasks. |
| **Scaling Sizes (`n`)** | $N \in \{10^5, 10^6, 10^7\}$ operations or sieve limits up to $10^7$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `LinearAlgebraEngine`, `XorBasis` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
