# Week 45 — Day 314: Matrix Exponentiation: Linear Recurrences in $\mathcal{O}(K^3 \log N)$

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Framework Analysis

```
                              ┌────────────────────────────────────────┐
                              │           MATRIX EXPONENTIATION        │
                              │           IN O(K³ log N) TIME          │
                              └──────────────────┬─────────────────────┘
                                                 │
            ┌───────────────────────────┬────────┴────────────┬────────────────────────────┐
            ▼                           ▼                     ▼                            ▼
     [WHO / AUDIENCE]            [WHAT / CORE]          [WHEN TO USE]                [WHERE / MEMORY]
  • Staff Engineers           • Companion Matrix     • K-th order recurrences     • L1/L2 Cache Lines
  • Algorithmic Traders       • Binary Exponentiation  N up to 10¹⁸, K ≤ 50        • Flat 1D Array row-major
  • Systems Architects        • State-Vector Lifting • Graph walk counting        • Zero GC in inner loop
                                                     • Transfer-matrix DP         • SIMD auto-vectorization
                                                 │
                                                 ├─────────────────────────────────────────┐
                                                 ▼                                         ▼
                                          [WHY IT MATTERS]                           [HOW IT WORKS]
                                    • O(N) DP fails when N = 10¹⁸               • Transform recurrence to
                                    • Avoids floating-point precision loss        v_n = M · v_{n-1}
                                    • Unifies recurrences, graphs, strings      • Compute M^N via repeated
                                    • Strict modulo arithmetic preserves data     squaring in O(K³ log N)
```

#### 1. WHO
- **The Senior / Staff Software Engineer:** Must recognize when dynamic programming $\mathcal{O}(N)$ transitions with constant coefficients can be represented as linear transformations over a vector space, lifting the problem from intractable $\mathcal{O}(N)$ to instantaneous $\mathcal{O}(K^3 \log N)$.
- **The Competitive Programmer & Quantitative Researcher:** Exploits matrix exponentiation to evaluate long-horizon Markov chains, transition matrices in discrete state spaces, high-degree linear recurrences, and path counting in adjacency graphs with $N \ge 10^{18}$.
- **The CLR / Modern Hardware:** Maximizes CPU memory subsystem efficiency by structuring matrix multiplication with cache-friendly loop orders $(i, k, j)$ rather than textbook $(i, j, k)$, utilizing contiguous flat arrays (`long[]`) to eliminate reference indirection, and leveraging `UInt128` arithmetic to prevent 64-bit integer overflow during dot products.

#### 2. WHAT
- **Linear Recurrence of Order $K$:** A sequence defined by:
  $$a_n = c_1 a_{n-1} + c_2 a_{n-2} + \dots + c_K a_{n-K}$$
  where $c_1, \dots, c_K$ are constants, and initial values $a_0, a_1, \dots, a_{K-1}$ are provided.
- **Companion Matrix ($\mathbf{M}$):** A $K \times K$ matrix that advances the state vector $\mathbf{v}_{n-1} = [a_{n-1}, a_{n-2}, \dots, a_{n-K}]^T$ to $\mathbf{v}_n = [a_n, a_{n-1}, \dots, a_{n-K+1}]^T$:
  $$\mathbf{M} = \begin{pmatrix} c_1 & c_2 & c_3 & \dots & c_K \\ 1 & 0 & 0 & \dots & 0 \\ 0 & 1 & 0 & \dots & 0 \\ \vdots & \vdots & \ddots & \dots & \vdots \\ 0 & 0 & \dots & 1 & 0 \end{pmatrix}$$
- **Binary Exponentiation on Matrices:** Exploiting matrix associativity $((\mathbf{A} \cdot \mathbf{B}) \cdot \mathbf{C} = \mathbf{A} \cdot (\mathbf{B} \cdot \mathbf{C}))$ to compute $\mathbf{M}^n$ in $\mathcal{O}(\log n)$ matrix multiplications via repeated squaring.
- **Affine & Inhomogeneous Recurrences:** Extending the state vector with a dummy constant $1$ to absorb constant offsets $C$ or polynomial terms.
- **Prefix Sum Lifting:** Augmenting the companion matrix with an accumulator state $S_n = S_{n-1} + a_n$ to evaluate $\sum_{i=0}^n a_i \bmod m$ in $\mathcal{O}(K^3 \log N)$ without computing terms individually.

#### 3. WHEN
- **When to Use Matrix Exponentiation:**
  - $N$ is astronomical ($N \le 10^{18}$ or larger), rendering any linear $\mathcal{O}(N)$ loop impossible ($10^{18}$ operations take $> 30$ years on modern hardware).
  - The recurrence order $K$ is modest ($K \le 50$, typically $K \le 10$). Because matrix multiplication runs in $\mathcal{O}(K^3)$, $K = 100$ requires $\approx 10^6$ operations per multiplication, which is feasible for $\log N \approx 60$, but $K > 500$ demands polynomial modulus techniques (Bostan-Mori or Berlekamp-Massey).
  - The transitions are strictly **linear and time-invariant** (coefficients do not depend on $n$).
  - Graph walk queries: Counting paths of exact length $L$ between vertices in an unweighted or weighted graph.
  - Transfer-matrix method in string counting: Counting words of length $N$ accepted by a deterministic finite automaton (DFA).
- **When NOT to Use Matrix Exponentiation:**
  - $N$ is small ($N \le 10^7$): Simple iterative dynamic programming in $\mathcal{O}(N)$ runs orders of magnitude faster due to zero matrix overhead.
  - $K$ is large ($K \ge 500$): Use Fiduccia's algorithm or Bostan-Mori algorithm to achieve $\mathcal{O}(K \log K \log N)$ via NTT polynomial multiplication.
  - Recurrence coefficients vary with $n$ (e.g., $a_n = n \cdot a_{n-1}$): Coefficients are time-variant, breaking matrix power idempotence.

#### 4. WHERE
- **Physical Memory Architecture:**
  - A $K \times K$ matrix with $K = 10$ requires only $10 \times 10 \times 8 = 800$ bytes, fitting entirely within the L1 Data Cache ($32\text{ KB} - 48\text{ KB}$ per core).
  - Storing matrices as 1D contiguous arrays (`long[]`) guarantees sequential memory access, maximizing L1 cache line prefetching (64 bytes = 8 `long` values per cache line).
- **CPU Registers & SIMD:**
  - The inner loop computes dot products: $\sum_{k=0}^{K-1} A_{i,k} \cdot B_{k,j}$. Structuring loops as $(i, k, j)$ ensures the innermost loop accesses both $B_{k,j}$ and $C_{i,j}$ with stride 1, enabling the CLR JIT compiler and hardware prefetcher to auto-vectorize via AVX-2 / AVX-512.
- **Enterprise & Production Domains:**
  - Quantitative finance: Pricing discrete-time multi-state options and credit transition probabilities over thousands of periods.
  - Network routing: Evaluating path multiplicity and reliability bounds across multi-hop communication topologies.
  - Game engines & physics: Discrete state automata simulations over astronomical step counts.

#### 5. WHY
- **Exponential Compression of Time:** Transforming $\mathcal{O}(N)$ to $\mathcal{O}(K^3 \log N)$ reduces computation for $N = 10^{18}$ from $10^{18}$ steps to $60 \cdot K^3$ steps. For $K = 2$ (Fibonacci), $60 \times 8 = 480$ operations execute in less than 1 microsecond.
- **Algebraic Exactness:** Unlike floating-point approximations (e.g., Binet's formula $F_n = \frac{\phi^n - \psi^n}{\sqrt{5}}$ which suffers devastating catastrophic cancellation and precision collapse past $n = 75$), matrix exponentiation over $\mathbb{Z}/m\mathbb{Z}$ produces mathematically exact results for arbitrarily large $n$.

#### 6. HOW
- **The 4-Step Engineering Paradigm:**
  1. **Formulate the State Vector:** Identify the minimal historical window required to compute the next term: $\mathbf{v}_n = [a_n, a_{n-1}, \dots, a_{n-K+1}]^T$.
  2. **Construct the Transition Matrix ($\mathbf{M}$):** Derive the linear transformation such that $\mathbf{M} \mathbf{v}_{n-1} = \mathbf{v}_n$.
  3. **Establish Base Vector ($\mathbf{v}_{\text{base}}$):** Determine the initial state at $n = K-1$.
  4. **Exponentiate and Extract:** Compute $\mathbf{M}^{n - (K - 1)} \bmod m$ using binary exponentiation, multiply by $\mathbf{v}_{\text{base}}$, and read off the required element.

---

### 📐 Linear Recurrences & Companion Matrix Derivation

Let a linear homogeneous recurrence of order $K$ with constant coefficients be:
$$a_n = c_1 a_{n-1} + c_2 a_{n-2} + c_3 a_{n-3} + \dots + c_K a_{n-K}$$

To compute $a_n$ for $n \ge K$, we express the transition between adjacent state vectors in matrix form:

$$\begin{pmatrix} a_n \\ a_{n-1} \\ a_{n-2} \\ \vdots \\ a_{n-K+1} \end{pmatrix} = \begin{pmatrix} c_1 & c_2 & c_3 & \dots & c_{K-1} & c_K \\ 1 & 0 & 0 & \dots & 0 & 0 \\ 0 & 1 & 0 & \dots & 0 & 0 \\ \vdots & \vdots & \vdots & \ddots & \vdots & \vdots \\ 0 & 0 & 0 & \dots & 1 & 0 \end{pmatrix} \begin{pmatrix} a_{n-1} \\ a_{n-2} \\ a_{n-3} \\ \vdots \\ a_{n-K} \end{pmatrix}$$

Notice the structure of the transition matrix $\mathbf{M}$:
1. **Row 0:** The recurrence coefficients $[c_1, c_2, \dots, c_K]$. Dot product with $\mathbf{v}_{n-1}$ produces $a_n$.
2. **Rows $1 \dots K-1$:** Identity shift subdiagonal. Row $i$ has a $1$ at column $i-1$ and $0$ elsewhere. Dot product with $\mathbf{v}_{n-1}$ simply shifts $a_{n-i}$ forward, maintaining the sliding window invariant.

By induction, applying $\mathbf{M}$ repeatedly $p$ times yields:
$$\mathbf{v}_{K-1 + p} = \mathbf{M}^p \cdot \mathbf{v}_{K-1}$$

Setting $n = K - 1 + p \implies p = n - K + 1$:
$$\mathbf{v}_n = \mathbf{M}^{n - K + 1} \cdot \mathbf{v}_{K-1}$$

```
STATE VECTOR AT STEP (n-1):           COMPANION MATRIX M:             STATE VECTOR AT STEP n:
┌───────────┐                         ┌─────────────────────────┐     ┌───────────┐
│  a_{n-1}  │                         │ c₁   c₂   c₃  ...  c_K  │     │    a_n    │  <-- Computed by Row 0
│  a_{n-2}  │                         │  1    0    0  ...   0   │     │  a_{n-1}  │  <-- Shifted from a_{n-1}
│  a_{n-3}  │            x            │  0    1    0  ...   0   │  =  │  a_{n-2}  │  <-- Shifted from a_{n-2}
│    ...    │                         │ ...  ...  ... ...  ...  │     │    ...    │
│  a_{n-K}  │                         │  0    0   ...  1    0   │     │ a_{n-K+1} │
└───────────┘                         └─────────────────────────┘     └───────────┘
```

---

### ⚡ Canonical Examples: Fibonacci, Tribonacci & Affine Recurrences

#### 1. Fibonacci Sequence ($K = 2$)
Recurrence: $F_n = F_{n-1} + F_{n-2}$, with $F_0 = 0, F_1 = 1$.
Order $K = 2$, coefficients $c_1 = 1, c_2 = 1$.

$$\begin{pmatrix} F_n \\ F_{n-1} \end{pmatrix} = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix} \begin{pmatrix} F_{n-1} \\ F_{n-2} \end{pmatrix}$$

By unrolling from the base case $\mathbf{v}_1 = \begin{pmatrix} F_1 \\ F_0 \end{pmatrix} = \begin{pmatrix} 1 \\ 0 \end{pmatrix}$:
$$\begin{pmatrix} F_n \\ F_{n-1} \end{pmatrix} = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}^{n-1} \begin{pmatrix} 1 \\ 0 \end{pmatrix}$$

Since $\begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}^1 \begin{pmatrix} 1 \\ 0 \end{pmatrix} = \begin{pmatrix} 1 \\ 1 \end{pmatrix} = \begin{pmatrix} F_2 \\ F_1 \end{pmatrix}$, for any $n \ge 1$:
$$F_n = \left( \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}^{n-1} \right)_{0,0}$$

Alternatively, observing that $\begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}^n = \begin{pmatrix} F_{n+1} & F_n \\ F_n & F_{n-1} \end{pmatrix}$, we can compute $\mathbf{M}^n$ directly and extract $\mathbf{M}^n_{0,1}$ or $\mathbf{M}^n_{1,0}$.

#### 2. Tribonacci Sequence ($K = 3$)
Recurrence: $T_n = T_{n-1} + T_{n-2} + T_{n-3}$, with $T_0 = 0, T_1 = 1, T_2 = 1$.
Order $K = 3$, coefficients $c_1 = 1, c_2 = 1, c_3 = 1$.

$$\begin{pmatrix} T_n \\ T_{n-1} \\ T_{n-2} \end{pmatrix} = \begin{pmatrix} 1 & 1 & 1 \\ 1 & 0 & 0 \\ 0 & 1 & 0 \end{pmatrix} \begin{pmatrix} T_{n-1} \\ T_{n-2} \\ T_{n-3} \end{pmatrix}$$

Base vector at $n = 2$: $\mathbf{v}_2 = \begin{pmatrix} T_2 \\ T_1 \\ T_0 \end{pmatrix} = \begin{pmatrix} 1 \\ 1 \\ 0 \end{pmatrix}$.
For $n \ge 2$:
$$\mathbf{v}_n = \begin{pmatrix} 1 & 1 & 1 \\ 1 & 0 & 0 \\ 0 & 1 & 0 \end{pmatrix}^{n-2} \begin{pmatrix} 1 \\ 1 \\ 0 \end{pmatrix}$$

#### 3. Inhomogeneous / Affine Recurrences
Consider a recurrence with an additive constant $C$:
$$a_n = c_1 a_{n-1} + c_2 a_{n-2} + \dots + c_K a_{n-K} + C$$

We extend the state vector to dimension $K+1$ by appending $1$:
$$\mathbf{v}_n = \begin{pmatrix} a_n \\ a_{n-1} \\ \vdots \\ a_{n-K+1} \\ 1 \end{pmatrix}$$

The transition matrix becomes $(K+1) \times (K+1)$:
$$\mathbf{M} = \begin{pmatrix} c_1 & c_2 & \dots & c_K & C \\ 1 & 0 & \dots & 0 & 0 \\ 0 & 1 & \dots & 0 & 0 \\ \vdots & \vdots & \ddots & \vdots & \vdots \\ 0 & 0 & \dots & 0 & 1 \end{pmatrix}$$

The bottom row $[0, 0, \dots, 0, 1]$ preserves the constant $1$ across every multiplication ($1 \cdot 1 = 1$).

#### 4. Cumulative Prefix Sum Lifting
Suppose we wish to compute the prefix sum $S_n = \sum_{i=0}^n a_i$ where $a_i$ satisfies a linear recurrence of order $K$.
We know:
$$S_n = S_{n-1} + a_n = S_{n-1} + \sum_{j=1}^K c_j a_{n-j}$$

We lift $S_n$ into the state vector of size $K+1$:
$$\mathbf{v}_n = \begin{pmatrix} S_n \\ a_n \\ a_{n-1} \\ \vdots \\ a_{n-K+2} \end{pmatrix}$$

The transition matrix is:
$$\mathbf{M} = \begin{pmatrix} 1 & c_1 & c_2 & \dots & c_K \\ 0 & c_1 & c_2 & \dots & c_K \\ 0 & 1 & 0 & \dots & 0 \\ \vdots & \vdots & \ddots & \vdots & \vdots \\ 0 & 0 & \dots & 1 & 0 \end{pmatrix}$$

Row 0 computes $S_n = 1 \cdot S_{n-1} + c_1 a_{n-1} + \dots + c_K a_{n-K} = S_{n-1} + a_n$.
Row 1 computes $a_n = c_1 a_{n-1} + \dots + c_K a_{n-K}$.
Rows $2 \dots K$ shift previous terms.
Base vector at $n = K-1$: $\mathbf{v}_{K-1} = [S_{K-1}, a_{K-1}, \dots, a_0]^T$.
Then $\mathbf{v}_n = \mathbf{M}^{n - K + 1} \mathbf{v}_{K-1}$.

---

### 🌐 Graph Theory Connection: Adjacency Powers & Path Multiplicity

Let $G = (V, E)$ be a directed graph with adjacency matrix $\mathbf{A}$, where $\mathbf{A}[u, v]$ denotes the number of directed edges from $u$ to $v$.

```
Theorem: The (u, v)-th entry of the matrix power A^L equals the number of distinct walks of length L from vertex u to vertex v.
```

**Proof by Mathematical Induction on $L$:**
- **Base Case ($L = 1$):** $\mathbf{A}^1[u, v] = \mathbf{A}[u, v]$, which by definition is the number of walks of length 1 (direct edges) from $u$ to $v$.
- **Inductive Step:** Assume the theorem holds for $L - 1$: $\mathbf{A}^{L-1}[u, w]$ is the number of walks of length $L-1$ from $u$ to $w$.
  By matrix multiplication:
  $$\mathbf{A}^L[u, v] = (\mathbf{A}^{L-1} \cdot \mathbf{A})[u, v] = \sum_{w \in V} \mathbf{A}^{L-1}[u, w] \cdot \mathbf{A}[w, v]$$
  Every walk of length $L$ from $u$ to $v$ consists of a walk of length $L-1$ from $u$ to some intermediate vertex $w$, followed by a single edge from $w$ to $v$.
  By the multiplication and addition principles of combinatorics, the total number of such walks is precisely the sum over all $w \in V$. Hence $\mathbf{A}^L[u, v]$ accurately counts all walks of length $L$. $\blacksquare$

```mermaid
flowchart LR
    u(("u")) -->|"Walk of length L-1 (A^{L-1}[u, w])"| w(("w"))
    w -->|"Direct Edge (A[w, v])"| v(("v"))
```

---

### 💾 Hardware Cache Mechanics: The $(i, k, j)$ Loop Ordering Advantage

In high-performance computing, textbook matrix multiplication loops $(i, j, k)$ severely degrade performance due to cache misses.

```csharp
// ❌ NAIVE TEXTBOOK ORDER (i, j, k) - CATASTROPHIC CACHE MISSES
for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
        for (int k = 0; k < N; k++) {
            // b[k, j] traverses down columns! Stride is N * 8 bytes.
            // Every iteration jumps across cache lines.
            res[i, j] = (res[i, j] + a[i, k] * b[k, j]) % mod;
        }
    }
}

// ✅ HARDWARE-COHERENT ORDER (i, k, j) - OPTIMAL STRIDE-1 SEQUENTIAL ACCESS
for (int i = 0; i < N; i++) {
    for (int k = 0; k < N; k++) {
        long aik = a[i, k];
        if (aik == 0) continue; // Sparse skip optimization
        for (int j = 0; j < N; j++) {
            // Both b[k, j] and res[i, j] are traversed sequentially in memory (stride 1)!
            // CPU hardware prefetcher loads entire 64-byte cache line (8 longs).
            res[i, j] = (res[i, j] + aik * b[k, j]) % mod;
        }
    }
}
```

```
CACHE LINE TRAVERSAL COMPARISON:

(i, j, k) Order:
Matrix A: Stride 1 (horizontal)
Matrix B: Stride N (vertical) ──────> Cache Miss on almost every k!
                                     (Requires loading a fresh 64-byte line for 1 element)

(i, k, j) Order:
aik = scalar hoisted into register!
Matrix B: Stride 1 (horizontal) ────> Cache Line Hit 7 out of 8 times!
Matrix C: Stride 1 (horizontal) ────> Cache Line Hit 7 out of 8 times!
```

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the standalone enterprise production C# (.NET 8+) implementation. It contains:
1. `Matrix`: Flat 1D `long[]` backing store, cache-coherent $(i, k, j)$ multiplication with `UInt128` modular reduction, and binary exponentiation.
2. `MatrixExponentiationEngine`: Solvers for Fibonacci, Tribonacci, arbitrary $K$-th order linear recurrences, affine recurrences, prefix sums, and graph walk counting.
3. `Program.Main()`: 7 self-validating tests confirming all mathematical invariants.

```csharp
using System;
using System.Diagnostics;

namespace NumberTheory.MatrixExponentiation
{
    /// <summary>
    /// Represents a dense, row-major modular matrix backed by a contiguous 1D array.
    /// Memory layout guarantees optimal CPU cache line prefetching and zero reference indirection.
    /// </summary>
    public sealed class Matrix
    {
        public int Rows { get; }
        public int Cols { get; }
        private readonly long[] _data;

        public Matrix(int rows, int cols)
        {
            if (rows <= 0) throw new ArgumentOutOfRangeException(nameof(rows));
            if (cols <= 0) throw new ArgumentOutOfRangeException(nameof(cols));
            Rows = rows;
            Cols = cols;
            _data = new long[rows * cols];
        }

        public Matrix(int rows, int cols, long[] source) : this(rows, cols)
        {
            if (source == null) throw new ArgumentNullException(nameof(source));
            Array.Copy(source, _data, Math.Min(source.Length, _data.Length));
        }

        public Matrix(long[,] grid)
        {
            if (grid == null) throw new ArgumentNullException(nameof(grid));
            Rows = grid.GetLength(0);
            Cols = grid.GetLength(1);
            _data = new long[Rows * Cols];
            for (int r = 0; r < Rows; r++)
                for (int c = 0; c < Cols; c++)
                    _data[r * Cols + c] = grid[r, c];
        }

        public long this[int r, int c]
        {
            get => _data[r * Cols + c];
            set => _data[r * Cols + c] = value;
        }

        /// <summary>
        /// Creates an n x n Identity matrix: I_n
        /// </summary>
        public static Matrix Identity(int n)
        {
            var identity = new Matrix(n, n);
            for (int i = 0; i < n; i++)
                identity._data[i * n + i] = 1;
            return identity;
        }

        /// <summary>
        /// Multiplies two matrices modulo m using the cache-optimized (i, k, j) loop ordering.
        /// Stride-1 sequential reads and writes achieve near-peak memory bandwidth.
        /// UInt128 accumulator prevents 64-bit register overflow before reduction.
        /// </summary>
        public static Matrix Multiply(Matrix a, Matrix b, long mod)
        {
            if (a.Cols != b.Rows)
                throw new ArgumentException($"Inner matrix dimensions must agree. Got {a.Cols} and {b.Rows}.");
            if (mod <= 0)
                throw new ArgumentOutOfRangeException(nameof(mod), "Modulus must be positive.");

            int n = a.Rows;
            int p = a.Cols;
            int m = b.Cols;
            var res = new Matrix(n, m);

            for (int i = 0; i < n; i++)
            {
                int aRowOffset = i * p;
                int resRowOffset = i * m;
                for (int k = 0; k < p; k++)
                {
                    long aik = a._data[aRowOffset + k];
                    if (aik == 0) continue; // Sparse skip optimization

                    int bRowOffset = k * m;
                    for (int j = 0; j < m; j++)
                    {
                        // Hardware-optimized UInt128 modular multiply-accumulate
                        ulong term = (ulong)(((UInt128)aik * (ulong)b._data[bRowOffset + j]) % (ulong)mod);
                        ulong current = (ulong)res._data[resRowOffset + j];
                        res._data[resRowOffset + j] = (long)((current + term) % (ulong)mod);
                    }
                }
            }
            return res;
        }

        /// <summary>
        /// Computes a^exp modulo m in O(K^3 log exp) time via repeated squaring.
        /// </summary>
        public static Matrix Power(Matrix a, long exp, long mod)
        {
            if (a.Rows != a.Cols)
                throw new ArgumentException("Matrix must be square for exponentiation.");
            if (exp < 0)
                throw new ArgumentException("Negative exponents not supported in modular matrix exponentiation.");

            var res = Identity(a.Rows);
            var baseMat = a;
            long e = exp;

            while (e > 0)
            {
                if ((e & 1) == 1)
                    res = Multiply(res, baseMat, mod);
                
                baseMat = Multiply(baseMat, baseMat, mod);
                e >>= 1;
            }

            return res;
        }

        /// <summary>
        /// Multiplies matrix by a column vector: v_out = M * v_in mod m.
        /// </summary>
        public long[] MultiplyVector(long[] vec, long mod)
        {
            if (vec == null) throw new ArgumentNullException(nameof(vec));
            if (vec.Length != Cols)
                throw new ArgumentException($"Vector length ({vec.Length}) must equal matrix columns ({Cols}).");

            long[] res = new long[Rows];
            for (int i = 0; i < Rows; i++)
            {
                UInt128 sum = 0;
                int rowOffset = i * Cols;
                for (int j = 0; j < Cols; j++)
                {
                    long v = ((vec[j] % mod) + mod) % mod;
                    sum = (sum + (UInt128)_data[rowOffset + j] * (ulong)v) % (ulong)mod;
                }
                res[i] = (long)sum;
            }
            return res;
        }
    }

    /// <summary>
    /// Master engine for lifting and solving linear recurrences, affine dynamical systems,
    /// prefix sums, and graph walk counting in O(K^3 log N) time.
    /// </summary>
    public static class MatrixExponentiationEngine
    {
        /// <summary>
        /// Computes the n-th Fibonacci number F_n mod m in O(log n) time.
        /// F_0 = 0, F_1 = 1, F_2 = 1, F_3 = 2, ...
        /// </summary>
        public static long Fibonacci(long n, long mod)
        {
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));
            if (n == 0) return 0;
            if (n == 1) return 1 % mod;

            // Companion matrix for Fibonacci: [[1, 1], [1, 0]]
            var T = new Matrix(2, 2, new long[] { 1, 1, 1, 0 });
            var Tn = Matrix.Power(T, n - 1, mod);
            // [F_n, F_{n-1}]^T = T^{n-1} * [F_1, F_0]^T = T^{n-1} * [1, 0]^T
            return Tn[0, 0];
        }

        /// <summary>
        /// Computes the n-th Tribonacci number T_n mod m in O(3^3 log n) = O(log n) time.
        /// T_0 = 0, T_1 = 1, T_2 = 1, T_n = T_{n-1} + T_{n-2} + T_{n-3}
        /// </summary>
        public static long Tribonacci(long n, long mod)
        {
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));
            if (n == 0) return 0;
            if (n == 1 || n == 2) return 1 % mod;

            // Companion matrix of size 3x3
            var T = new Matrix(3, 3, new long[] {
                1, 1, 1,
                1, 0, 0,
                0, 1, 0
            });
            var Tn = Matrix.Power(T, n - 2, mod);
            long[] v2 = new long[] { 1, 1, 0 }; // [T_2, T_1, T_0]^T
            var vn = Tn.MultiplyVector(v2, mod);
            return vn[0];
        }

        /// <summary>
        /// Solves an arbitrary K-th order linear recurrence:
        /// a_n = c[0]*a_{n-1} + c[1]*a_{n-2} + ... + c[K-1]*a_{n-K}
        /// given K initial terms [a_0, a_1, ..., a_{K-1}].
        /// </summary>
        public static long SolveLinearRecurrence(long[] c, long[] init, long n, long mod)
        {
            if (c == null) throw new ArgumentNullException(nameof(c));
            if (init == null) throw new ArgumentNullException(nameof(init));
            int k = c.Length;
            if (init.Length != k)
                throw new ArgumentException("Initial terms count must match recurrence order K.");
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));
            if (n < k) return ((init[n] % mod) + mod) % mod;

            // Build K x K Companion Matrix
            var M = new Matrix(k, k);
            for (int j = 0; j < k; j++)
                M[0, j] = ((c[j] % mod) + mod) % mod;
            for (int i = 1; i < k; i++)
                M[i, i - 1] = 1;

            var Mn = Matrix.Power(M, n - k + 1, mod);
            long[] vk_minus_1 = new long[k];
            for (int i = 0; i < k; i++)
                vk_minus_1[i] = ((init[k - 1 - i] % mod) + mod) % mod;

            var vn = Mn.MultiplyVector(vk_minus_1, mod);
            return vn[0];
        }

        /// <summary>
        /// Solves an affine linear recurrence with an additive constant C:
        /// a_n = c[0]*a_{n-1} + ... + c[K-1]*a_{n-K} + C
        /// Lifts the state to dimension (K + 1) with an appended 1.
        /// </summary>
        public static long SolveAffineRecurrence(long[] c, long constantC, long[] init, long n, long mod)
        {
            if (c == null) throw new ArgumentNullException(nameof(c));
            if (init == null) throw new ArgumentNullException(nameof(init));
            int k = c.Length;
            if (init.Length != k)
                throw new ArgumentException("Initial terms count must match recurrence order K.");
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));
            if (n < k) return ((init[n] % mod) + mod) % mod;

            var M = new Matrix(k + 1, k + 1);
            for (int j = 0; j < k; j++)
                M[0, j] = ((c[j] % mod) + mod) % mod;
            M[0, k] = ((constantC % mod) + mod) % mod;

            for (int i = 1; i < k; i++)
                M[i, i - 1] = 1;
            M[k, k] = 1;

            var Mn = Matrix.Power(M, n - k + 1, mod);
            long[] v = new long[k + 1];
            for (int i = 0; i < k; i++)
                v[i] = ((init[k - 1 - i] % mod) + mod) % mod;
            v[k] = 1;

            var vn = Mn.MultiplyVector(v, mod);
            return vn[0];
        }

        /// <summary>
        /// Computes the prefix sum of a linear recurrence S_n = sum_{i=0}^n a_i mod m in O(K^3 log N) time.
        /// Lifts the cumulative sum into an augmented (K + 1) x (K + 1) state space.
        /// </summary>
        public static long PrefixSumOfRecurrence(long[] c, long[] init, long n, long mod)
        {
            if (c == null) throw new ArgumentNullException(nameof(c));
            if (init == null) throw new ArgumentNullException(nameof(init));
            int k = c.Length;
            if (init.Length != k)
                throw new ArgumentException("Initial terms count must match recurrence order K.");
            if (n < 0) return 0;

            long runningSum = 0;
            for (int i = 0; i < Math.Min(n + 1, k); i++)
                runningSum = (runningSum + init[i]) % mod;
            if (n < k) return ((runningSum % mod) + mod) % mod;

            int dim = k + 1;
            // State: [S_m, a_m, a_{m-1}, ..., a_{m-k+2}]^T
            var M = new Matrix(dim, dim);
            M[0, 0] = 1;
            for (int j = 0; j < k; j++)
            {
                long coef = ((c[j] % mod) + mod) % mod;
                M[0, j + 1] = coef;
                M[1, j + 1] = coef;
            }
            for (int i = 2; i < dim; i++)
                M[i, i - 1] = 1;

            var Mn = Matrix.Power(M, n - k + 1, mod);

            long[] v = new long[dim];
            long s_k_minus_1 = 0;
            for (int i = 0; i < k; i++)
                s_k_minus_1 = (s_k_minus_1 + init[i]) % mod;
            v[0] = ((s_k_minus_1 % mod) + mod) % mod;
            for (int i = 0; i < k; i++)
                v[i + 1] = ((init[k - 1 - i] % mod) + mod) % mod;

            var vn = Mn.MultiplyVector(v, mod);
            return vn[0];
        }

        /// <summary>
        /// Counts the number of distinct walks of length L from vertex u to vertex v
        /// in a graph defined by an adjacency matrix.
        /// </summary>
        public static long CountGraphWalks(long[,] adj, int u, int v, long length, long mod)
        {
            if (adj == null) throw new ArgumentNullException(nameof(adj));
            int n = adj.GetLength(0);
            if (u < 0 || u >= n || v < 0 || v >= n)
                throw new IndexOutOfRangeException("Vertex indices must fall within graph vertex bounds.");
            if (length < 0)
                throw new ArgumentOutOfRangeException(nameof(length), "Walk length must be non-negative.");

            var mat = new Matrix(adj);
            var powMat = Matrix.Power(mat, length, mod);
            return powMat[u, v];
        }
    }

    public class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 MATRIX EXPONENTIATION ENGINE: VERIFYING INVARIANTS & ACCURACY");
            Console.WriteLine("==================================================================");

            long mod = 1_000_000_007;

            // TEST 1: Identity & Multiplicative Associativity
            var m1 = new Matrix(2, 2, new long[] { 1, 2, 3, 4 });
            var id = Matrix.Identity(2);
            var prod = Matrix.Multiply(m1, id, mod);
            Debug.Assert(prod[0, 0] == 1 && prod[0, 1] == 2 && prod[1, 0] == 3 && prod[1, 1] == 4,
                "Test 1 Failed: Identity multiplication property violated.");
            Console.WriteLine("✅ Test 1 Passed: Identity & Multiplicative Invariance Verified.");

            // TEST 2: Repeated Squaring Matrix Power
            var mPow = Matrix.Power(m1, 3, mod);
            // m1^2 = [[7, 10], [15, 22]]
            // m1^3 = [[37, 54], [81, 118]]
            Debug.Assert(mPow[0, 0] == 37 && mPow[0, 1] == 54 && mPow[1, 0] == 81 && mPow[1, 1] == 118,
                "Test 2 Failed: Matrix repeated squaring power calculation incorrect.");
            Console.WriteLine("✅ Test 2 Passed: Repeated Squaring Power (m1^3) Verified.");

            // TEST 3: Fibonacci Sequence at Scale (O(log N))
            Debug.Assert(MatrixExponentiationEngine.Fibonacci(0, mod) == 0);
            Debug.Assert(MatrixExponentiationEngine.Fibonacci(1, mod) == 1);
            Debug.Assert(MatrixExponentiationEngine.Fibonacci(2, mod) == 1);
            Debug.Assert(MatrixExponentiationEngine.Fibonacci(10, mod) == 55);
            // F_50 = 12,586,269,025 = 586268941 mod 10^9 + 7
            Debug.Assert(MatrixExponentiationEngine.Fibonacci(50, mod) == 586268941,
                "Test 3 Failed: Fibonacci sequence at n=50 failed.");
            Console.WriteLine("✅ Test 3 Passed: Fibonacci Recurrence F_0 through F_50 Verified.");

            // TEST 4: Tribonacci Recurrence (Order K = 3)
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(0, mod) == 0);
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(1, mod) == 1);
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(2, mod) == 1);
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(3, mod) == 2);
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(4, mod) == 4);
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(5, mod) == 7);
            Debug.Assert(MatrixExponentiationEngine.Tribonacci(25, mod) == 1389537,
                "Test 4 Failed: Tribonacci T_25 verification mismatch.");
            Console.WriteLine("✅ Test 4 Passed: Tribonacci Order-3 Recurrence Verified.");

            // TEST 5: Arbitrary K-th Order Linear Recurrence
            // a_n = 2*a_{n-1} + 3*a_{n-2}, a_0 = 1, a_1 = 2
            // a_2 = 2*2 + 3*1 = 7
            // a_3 = 2*7 + 3*2 = 20
            // a_4 = 2*20 + 3*7 = 61
            long a4 = MatrixExponentiationEngine.SolveLinearRecurrence(new long[] { 2, 3 }, new long[] { 1, 2 }, 4, mod);
            Debug.Assert(a4 == 61, "Test 5 Failed: Arbitrary linear recurrence failed at n=4.");
            Console.WriteLine("✅ Test 5 Passed: Arbitrary 2nd-Order Companion Matrix Solver Verified.");

            // TEST 6: Affine Inhomogeneous Recurrence & Prefix Sum Lifting
            // Affine: a_n = a_{n-1} + 1 with a_0 = 0 -> a_n = n
            long aff5 = MatrixExponentiationEngine.SolveAffineRecurrence(new long[] { 1 }, 1, new long[] { 0 }, 5, mod);
            Debug.Assert(aff5 == 5, "Test 6A Failed: Affine recurrence a_n = a_{n-1} + 1 failed.");

            // Prefix Sum of Fibonacci: S_10 = sum_{i=0}^{10} F_i = 143
            long sumF10 = MatrixExponentiationEngine.PrefixSumOfRecurrence(new long[] { 1, 1 }, new long[] { 0, 1 }, 10, mod);
            Debug.Assert(sumF10 == 143, $"Test 6B Failed: Prefix sum S_10 expected 143, got {sumF10}.");
            Console.WriteLine("✅ Test 6 Passed: Affine Inhomogeneous & Prefix Sum Lifting Verified.");

            // TEST 7: Graph Walk Multiplicity & Path Counting
            // Triangle graph K_3: 0-1, 1-2, 2-0.
            // Walks of length 3 from 0 to 0: 0-1-2-0 and 0-2-1-0 => exactly 2 walks.
            // Walks of length 4 from 0 to 0: 6 walks.
            long[,] adj = new long[,] {
                { 0, 1, 1 },
                { 1, 0, 1 },
                { 1, 1, 0 }
            };
            long walks3 = MatrixExponentiationEngine.CountGraphWalks(adj, 0, 0, 3, mod);
            Debug.Assert(walks3 == 2, $"Test 7A Failed: Walks length 3 expected 2, got {walks3}.");

            long walks4 = MatrixExponentiationEngine.CountGraphWalks(adj, 0, 0, 4, mod);
            Debug.Assert(walks4 == 6, $"Test 7B Failed: Walks length 4 expected 6, got {walks4}.");
            Console.WriteLine("✅ Test 7 Passed: Graph Walk Counting Multiplicity Verified.");

            Console.WriteLine("==================================================================");
            Console.WriteLine("🎉 ALL 7 TEST SUITES PASSED! MATRIX ENGINE CERTIFIED PRODUCTION READY.");
            Console.WriteLine("==================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 📊 Asymptotic Complexity Matrix

| Operation | Time Complexity | Auxiliary Space | Bottleneck / Hardware Constraint |
| :--- | :--- | :--- | :--- |
| **Matrix Multiply $(K \times K)$** | $\mathcal{O}(K^3)$ | $\mathcal{O}(K^2)$ | Memory bandwidth / CPU vector registers |
| **Matrix Exponentiation $\mathbf{M}^N$** | $\mathcal{O}(K^3 \log N)$ | $\mathcal{O}(K^2)$ | $\approx 2 \log_2 N$ matrix multiplications |
| **Recurrence Solution $a_N$** | $\mathcal{O}(K^3 \log N)$ | $\mathcal{O}(K^2)$ | Companion matrix creation + matrix power |
| **Affine Recurrence $(K+1)$** | $\mathcal{O}((K+1)^3 \log N)$ | $\mathcal{O}((K+1)^2)$ | Augmented state space |
| **Prefix Sum Lifting** | $\mathcal{O}((K+1)^3 \log N)$ | $\mathcal{O}((K+1)^2)$ | Extended accumulator transition |
| **Graph Walk Counting ($V$ vertices)** | $\mathcal{O}(V^3 \log L)$ | $\mathcal{O}(V^2)$ | Adjacency matrix repeated squaring |

---

### 🧩 Cayley-Hamilton Theorem & High-Degree Recurrences ($K > 50$)

While matrix exponentiation is universally favored for $K \le 50$, what happens when $K = 1,000$ and $N = 10^{18}$?
Direct matrix multiplication requires $\mathcal{O}(K^3 \log N) \approx 10^9 \times 60 \approx 6 \times 10^{10}$ operations, which exceeds time limits in competitive programming and real-time systems.

Here, the **Cayley-Hamilton Theorem** provides deep mathematical insight:
```
Every square matrix satisfies its own characteristic equation:
P(λ) = det(λI - M) = λ^K - c₁ λ^{K-1} - c₂ λ^{K-2} - ... - c_K = 0
```
This means $\mathbf{M}^K = c_1 \mathbf{M}^{K-1} + c_2 \mathbf{M}^{K-2} + \dots + c_K \mathbf{I}$.
Consequently, any power $\mathbf{M}^N$ can be reduced modulo the characteristic polynomial $P(\lambda)$!
$$x^N \equiv Q(x) \cdot P(x) + R(x) \implies x^N \bmod P(x)$$
where $\deg(R(x)) < K$.

Using polynomial multiplication via NTT (Number Theoretic Transform):
- **Fiduccia's Algorithm:** Evaluates $x^N \bmod P(x)$ in $\mathcal{O}(K \log K \log N)$ time.
- **Bostan-Mori Algorithm:** Evaluates the coefficient of generating functions $\frac{P(x)}{Q(x)}$ in $\mathcal{O}(K \log K \log N)$ time with even smaller constant factors.

```
ALGORITHM SELECTION BOUNDARY:
      K ≤ 50:    Matrix Exponentiation (O(K³ log N))  <-- Simplest, cache-friendly, universal.
  50 < K ≤ 500:  Polynomial Modulo via Naive Mult   (O(K² log N))
     K > 500:    Bostan-Mori / NTT Polynomial Modulo (O(K log K log N))
```

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: [LeetCode 509] Fibonacci Number ($N \le 10^{18}$)

#### Problem Statement
The Fibonacci numbers satisfy $F_0 = 0, F_1 = 1$, and $F_n = F_{n-1} + F_{n-2}$ for $n \ge 2$. Given $N \le 10^{18}$ and $m = 10^9 + 7$, compute $F_N \bmod m$.

#### Step-by-Step Mathematical Trace ($N = 6$)
1. **Identify the Companion Matrix:**
   $$\mathbf{M} = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}$$
2. **Formula:**
   $$\begin{pmatrix} F_6 \\ F_5 \end{pmatrix} = \mathbf{M}^{6-1} \begin{pmatrix} F_1 \\ F_0 \end{pmatrix} = \mathbf{M}^5 \begin{pmatrix} 1 \\ 0 \end{pmatrix}$$
3. **Binary Decomposition of Exponent $5$:**
   $$5 = (101)_2 = 2^2 + 2^0 = 4 + 1$$
4. **Repeated Squaring Sequence:**
   - $\mathbf{M}^1 = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}$
   - $\mathbf{M}^2 = \mathbf{M}^1 \cdot \mathbf{M}^1 = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix} \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix} = \begin{pmatrix} 2 & 1 \\ 1 & 1 \end{pmatrix}$
   - $\mathbf{M}^4 = \mathbf{M}^2 \cdot \mathbf{M}^2 = \begin{pmatrix} 2 & 1 \\ 1 & 1 \end{pmatrix} \begin{pmatrix} 2 & 1 \\ 1 & 1 \end{pmatrix} = \begin{pmatrix} 5 & 3 \\ 3 & 2 \end{pmatrix}$
5. **Accumulate Result:**
   $$\mathbf{M}^5 = \mathbf{M}^1 \cdot \mathbf{M}^4 = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix} \begin{pmatrix} 5 & 3 \\ 3 & 2 \end{pmatrix} = \begin{pmatrix} 8 & 5 \\ 5 & 3 \end{pmatrix}$$
6. **Multiply by Initial Vector:**
   $$\begin{pmatrix} F_6 \\ F_5 \end{pmatrix} = \begin{pmatrix} 8 & 5 \\ 5 & 3 \end{pmatrix} \begin{pmatrix} 1 \\ 0 \end{pmatrix} = \begin{pmatrix} 8 \\ 5 \end{pmatrix}$$
   Hence $F_6 = 8$. Exact match! Total matrix multiplications: $3$.

---

### Walkthrough 2: String Counting Avoiding Forbidden Substrings (Transfer Matrix Method)

#### Problem Statement
How many binary strings of length $N$ exist that **do not contain** two consecutive `1`s (`"11"`)?

#### DFA Construction
We define a Deterministic Finite Automaton with states:
- State 0: Empty string or string ending in `0`.
- State 1: String ending in `1`.
- State 2: Forbidden state (contains `"11"`).

Transitions:
- From State 0:
  - Append `'0'` $\to$ State 0 (1 transition)
  - Append `'1'` $\to$ State 1 (1 transition)
- From State 1:
  - Append `'0'` $\to$ State 0 (1 transition)
  - Append `'1'` $\to$ State 2 (forbidden, drop)

Transfer Matrix $\mathbf{T}$ between valid states $\{0, 1\}$:
$$\mathbf{T} = \begin{pmatrix} 1 & 1 \\ 1 & 0 \end{pmatrix}$$
where $\mathbf{T}[next, prev]$ indicates transitions.
- Next State 0 can come from State 0 (append '0') or State 1 (append '0'): Row 0 is $[1, 1]$.
- Next State 1 can come only from State 0 (append '1'): Row 1 is $[1, 0]$.

State vector after length $N$: $\mathbf{v}_N = \mathbf{T}^N \mathbf{v}_0$ with initial state $\mathbf{v}_0 = \begin{pmatrix} 1 \\ 0 \end{pmatrix}$ (length 0 string is empty, ending in virtual `'0'`).
Notice that $\mathbf{T}$ is precisely the Fibonacci matrix!
The total valid strings of length $N$ is $F_{N+2}$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Number of Restricted Paths on a Bipartite Graph
Given a bipartite graph with vertex sets $U$ and $V$, find the total number of paths of length $L$ starting in $U$ and ending in $V$, modulo $10^9 + 7$.
- **Solution Strategy:**
  Construct adjacency matrix $\mathbf{A} = \begin{pmatrix} \mathbf{0} & \mathbf{B} \\ \mathbf{B}^T & \mathbf{0} \end{pmatrix}$.
  Compute $\mathbf{P} = \mathbf{A}^L \bmod (10^9 + 7)$.
  Sum $\sum_{u \in U} \sum_{v \in V} \mathbf{P}[u, v] \bmod (10^9 + 7)$.
  Time Complexity: $\mathcal{O}((|U|+|V|)^3 \log L)$.

### Problem 2: Knight Jump Multiplicity on Infinite Torus
On a $4 \times 4$ toroidal chessboard, compute the number of closed knight's tours of length $K$ starting and ending at square $(0, 0)$.
- **Solution Strategy:**
  There are 16 squares. Each square has exactly 8 legal knight moves on the torus.
  Form the $16 \times 16$ adjacency matrix $\mathbf{A}$.
  Evaluate $(\mathbf{A}^K)_{0, 0} \bmod m$ via matrix exponentiation.
  Time Complexity: $\mathcal{O}(16^3 \log K) \approx 4096 \times 60 \approx 2.4 \times 10^5$ operations.

### Problem 3: Tiling a $2 \times N$ Board with Dominos and Trominos
Count tilings of a $2 \times N$ strip using $2 \times 1$ dominos and L-trominos.
- **Solution Strategy:**
  Express board profile as states:
  - State 0: Fully covered column.
  - State 1: Top square protruding.
  - State 2: Bottom square protruding.
  By symmetry of states 1 and 2, derive the 3-state transition matrix and exponentiate to power $N$.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 🗺️ Algorithmic Technique Selection Flowchart

```mermaid
flowchart TD
    Start["Problem: Compute a_N mod m for large N"] --> CheckLinear{"Is transition linear with constant coefficients?"}
    
    CheckLinear -- "No (Time-variant or non-linear)" --> DP["Standard Dynamic Programming or Generating Functions"]
    CheckLinear -- "Yes" --> CheckK{"What is recurrence order K?"}
    
    CheckK -- "K ≤ 50, N ≤ 10¹⁸" --> MatExp["Matrix Exponentiation O(K³ log N)<br/>• Fast binary power<br/>• (i, k, j) cache locality<br/>• Companion Matrix"]
    CheckK -- "50 < K ≤ 500" --> PolyMod["Polynomial Modulo via FFT / Naive<br/>O(K² log N)<br/>Fiduccia's Algorithm"]
    CheckK -- "K > 500" --> BostanMori["Bostan-Mori Algorithm via NTT<br/>O(K log K log N)<br/>Rational Generating Functions"]
    
    MatExp --> Inhomogeneous{"Has additive constant C or Prefix Sum?"}
    Inhomogeneous -- "Yes" --> ExtendDim["Augment State Vector to (K+1) or (K+2)"]
    Inhomogeneous -- "No" --> StandardCompanion["Standard K x K Companion Matrix"]
```

---

## 7. 🎯 Daily Checkpoint Questions

### 1. Invariant & Algebraic Proof
> **Question:** Prove why the subdiagonal of a companion matrix contains $1$s while all other entries below Row 0 are $0$.
>
> **Answer:**
> For a recurrence of order $K$, the state vector at step $n$ is $\mathbf{v}_n = [a_n, a_{n-1}, \dots, a_{n-K+1}]^T$.
> Row 0 computes $a_n = \sum_{j=1}^K c_j a_{n-j}$ via the dot product with $\mathbf{v}_{n-1}$.
> For every subsequent row $i \in [1, K-1]$, the required value in $\mathbf{v}_n$ is simply the $(i-1)$-th element of $\mathbf{v}_{n-1}$ ($a_{n-i}$).
> Placing a $1$ at position $(i, i-1)$ and $0$ elsewhere computes:
> $$(\mathbf{M} \mathbf{v}_{n-1})_i = 1 \cdot (\mathbf{v}_{n-1})_{i-1} = a_{n-i}$$
> This perfectly shifts the historical window by 1 step without altering any scalar values.

---

### 2. Systems & Hardware Invariant
> **Question:** In matrix multiplication over 64-bit integers modulo $m$, why does loop ordering $(i, k, j)$ significantly outperform $(i, j, k)$ on modern x86-64 and ARM processors?
>
> **Answer:**
> In row-major matrix layout, memory is laid out sequentially along rows.
> In order $(i, j, k)$, the inner loop increments $k$, accessing $A[i, k]$ sequentially but jumping down column $j$ of matrix $B$ ($B[k, j]$). Each step advances memory by $K \times 8$ bytes. When $K$ exceeds the L1 cache line size (64 bytes), every iteration causes a cache miss, stalling the CPU instruction pipeline waiting for DRAM/L3.
> In order $(i, k, j)$, $A[i, k]$ is fixed across the inner loop and held in a CPU register. The inner loop increments $j$, accessing both $B[k, j]$ and $C[i, j]$ with unit stride (contiguous adjacent memory). The hardware prefetcher loads entire 64-byte cache lines ahead of time, achieving a cache hit rate of $87.5\%$ to $100\%$, and allowing the JIT/compiler to vectorize the inner loop using SIMD instructions.

---

### 3. Affine Recurrence State Extension
> **Question:** How does appending a constant $1$ to the state vector enable solving recurrences with constant offsets, such as $a_n = 2a_{n-1} + 5$?
>
> **Answer:**
> Without state augmentation, matrix multiplication $\mathbf{M} \mathbf{v}$ can only represent linear combinations without constant translations.
> By augmenting the state vector to $\begin{pmatrix} a_n \\ 1 \end{pmatrix}$, we define the transition matrix:
> $$\mathbf{M} = \begin{pmatrix} 2 & 5 \\ 0 & 1 \end{pmatrix}$$
> Matrix multiplication gives:
> $$\begin{pmatrix} 2 & 5 \\ 0 & 1 \end{pmatrix} \begin{pmatrix} a_{n-1} \\ 1 \end{pmatrix} = \begin{pmatrix} 2a_{n-1} + 5 \\ 1 \end{pmatrix} = \begin{pmatrix} a_n \\ 1 \end{pmatrix}$$
> The bottom row $[0, 1]$ preserves the invariant that the bottom coordinate remains $1$ after arbitrary powers $\mathbf{M}^p$, allowing affine transformations to be evaluated using purely linear matrix operations.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 314 (Week 45)` |
| **Title** | Week 45 — Day 314: Matrix Exponentiation: Linear Recurrences in $\mathcal{O}(K^3 \log N)$ |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 45 Mathematical Algorithms Number Theory |
| **Direct Prerequisite** | [day-313-combinatorics-modular-arithmetic-n-cr](day-313-combinatorics-modular-arithmetic-n-cr.md) |
| **Primary Concrete Artifacts** | `Matrix`, `MatrixExponentiationEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Matrix`, `MatrixExponentiationEngine`.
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
| **Baseline Comparison** | Benchmark custom `Matrix`, `MatrixExponentiationEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
