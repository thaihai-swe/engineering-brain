# 📘 MASTER STUDY PLAN: WEEKS 45–46 — MATHEMATICAL ALGORITHMS (Days 309 to 322)

> **Curriculum Source:** `DSA-roadmap.md` lines 1558–1595 (`WEEK 45-46: MATHEMATICAL ALGORITHMS`)
> **Roadmap Alignment:** Strictly aligned with `WEEK 45-46` in `DSA-roadmap.md` (Days 309 to 322). In the physical workspace it occupies `WEEK 45: Mathematical Algorithms — Number Theory Foundations` (Days 309–315) and `WEEK 46: Mathematical Algorithms — Totient, Möbius, FFT & Linear Algebra` (Days 316–322).
> **Target Track:** Senior / Staff Software Engineer (Competitive Programming, Cryptography, High-Performance Numeric Computation, C# / .NET CLR)
> **Daily Commitment:** ~90–120 minutes per day (14 Days total: Day 309 to Day 322)

---

## 🧭 The 5W1H Master Pedagogical Framework

Every daily module, theoretical derivation, and production C# container in this curriculum is anchored in the **5W1H Framework**:

1. **WHO:**
   - *The Senior/Staff Candidate:* Proving GCD termination via the Fibonacci worst-case argument; deriving Bézout coefficients for modular inverses; constructing linear sieves in strictly $\mathcal{O}(N)$ time; formulating the Miller-Rabin compositeness witness; applying Fermat's Little Theorem and the Chinese Remainder Theorem to competitive programming; computing $\binom{n}{k} \bmod p$ in $\mathcal{O}(1)$ via precomputed factorial tables; lifting linear recurrences into matrix form and exponentiating in $\mathcal{O}(K^3 \log N)$; proving the Euler product formula for $\varphi(N)$; implementing FFT/NTT from scratch; constructing Gaussian elimination over $\mathrm{GF}(2)$ for XOR basis problems.
   - *The Interviewer:* Probing Carmichael number edge cases in primality testing; testing whether the candidate knows CRT requires pairwise coprime moduli; querying why NTT is preferred over FFT for exact integer convolutions; asking for the Möbius inversion formula and its applications; validating that matrix exponentiation can compute $F_N$ in $\mathcal{O}(\log N)$.
   - *The CLR Runtime & Hardware:* `long`/`ulong` overflow prevention during modular multiplication (`(long)a * b % mod`); `checked` arithmetic contexts for correctness validation; `ReadOnlySpan<long>` for zero-allocation polynomial slices; `ArrayPool<long>.Shared` for FFT butterfly work arrays.

2. **WHAT:**
   - *Algorithmic Primitives:*
     - GCD: Euclidean algorithm $\mathcal{O}(\log \min(a,b))$ (Fibonacci worst case)
     - Extended Euclidean Algorithm & Bézout Identity ($ax + by = \gcd(a,b)$)
     - Modular Inverse via ExtGCD and Fermat's Little Theorem
     - Sieve of Eratosthenes $\mathcal{O}(N \log \log N)$ — harmonic prime series
     - Linear Sieve $\mathcal{O}(N)$ — marking each composite by its smallest prime factor
     - Miller-Rabin Probabilistic Primality Testing (strong pseudoprime witnesses)
     - Fast Modular Exponentiation (Binary Exponentiation) $\mathcal{O}(\log N)$
     - Chinese Remainder Theorem (CRT): unique solution mod $\prod m_i$ for pairwise coprime moduli
     - Combinatorics mod $p$: $\binom{n}{k} \bmod p$ via precomputed factorials in $\mathcal{O}(1)$
     - Derangements $D_N = N! \sum_{k=0}^{N} \frac{(-1)^k}{k!}$; Burnside's Lemma for orbit counting
     - Matrix Exponentiation: $\mathbf{M}^k$ in $\mathcal{O}(K^3 \log k)$ for $K \times K$ matrices
     - Euler's Totient $\varphi(N)$: multiplicative, product formula, Euler's theorem
     - Möbius Function $\mu(N)$ and Möbius Inversion Formula
     - FFT via Cooley-Tukey Radix-2: $\mathcal{O}(N \log N)$ polynomial multiplication
     - NTT over $\mathbb{Z}/p\mathbb{Z}$ with $p = 998244353$: exact convolution
     - Gaussian Elimination $\mathcal{O}(N^3)$; XOR Basis over $\mathrm{GF}(2)$

3. **WHEN:**
   - **When to Use Number Theory:** When problems involve modular inverses, combinatorial counting mod $p$, prime factorization queries across $[1, N]$, or RSA-inspired key derivation.
   - **When to Use Matrix Exponentiation:** Linear recurrences with constant coefficients ($F_N$, tribonacci, recurrences with matrix of size $K \le 10$) where $N \le 10^{18}$.
   - **When to Use FFT/NTT:** Polynomial multiplication of degree $N \le 10^6$; large integer multiplication; string matching via convolution; subset sum counting over bounded value ranges.
   - **When to Use GF(2) Basis:** Maximum XOR of a subarray/subset; determining linear independence of binary vectors; counting XOR-distinct subsets.

4. **WHERE:**
   - **Physical Memory:** `long[]` work arrays for FFT butterflies fit into L2/L3 cache when $N \le 2^{20}$. Sieve of Eratosthenes: bitset representation (1 bit per number) reduces $10^8$ sieve from 100 MB to 12.5 MB.
   - **CLR Internals:** `System.Numerics.Complex` for floating-point FFT vs. `long` modular arithmetic for NTT; `Math.BigInteger` for arbitrary-precision integer validation.
   - **Production Systems:** Database query planning (prime factorization-based cardinality estimates), cryptography (RSA, Diffie-Hellman), signal processing (FFT-based convolution filters), competitive programming judges.

5. **WHY:**
   - Number theory is the backbone of modern cryptography (RSA, ECC), competitive programming (modular combinatorics, convolution), and algorithmic efficiency proofs (harmonic series, Euler product formula).
   - FFT/NTT is the single most powerful divide-and-conquer technique in algorithm competitions — enabling $\mathcal{O}(N \log N)$ solutions to problems naively $\mathcal{O}(N^2)$.

6. **HOW:**
   - Standard 4-Step Mathematical Algorithm Engineering Paradigm:
     1. **Identify the Algebraic Structure:** Ring, field, group? Modular arithmetic requires prime modulus for Fermat's theorem; NTT requires a prime with large power-of-2 factor.
     2. **Precompute Tables:** Factorial/inverse-factorial arrays, smallest prime factor (SPF) sieve, Euler totient sieve — all $\mathcal{O}(N)$ one-time cost, $\mathcal{O}(1)$ per query.
     3. **Zero-Allocation Implementation:** Use `Span<long>`, pooled arrays, and stack allocation for small sizes.
     4. **Defensive Edge Cases:** Handle $N = 0$, $N = 1$, negative modular values (normalize with `(x % mod + mod) % mod`), and overflow (`(long)a * b % mod` not `a * b % mod`).

---

## 📋 Standard 7-Section Daily Study Guide Structure

Every daily markdown study guide strictly adheres to the established 7-section curriculum standard:

1. `🧠 TEACH: Concept, Invariants & Memory Architecture`
2. `⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)`
3. `🔬 ANALYZE: Mathematical & Systems Complexity`
4. `🎬 DEMONSTRATE: Canonical Problem Walkthroughs`
5. `🏋️ PRACTICE: Guided Exercises & Problem Set`
6. `🔗 CONNECT: The Pattern Decision Bridge`
7. `🎯 Daily Checkpoint Questions`

---

## 🗓️ Detailed 14-Day Curriculum Breakdown (Days 309 to 322)

### 📌 Week 45: Number Theory Foundations (Days 309–315)

#### Day 309: GCD, Extended Euclidean Algorithm & Modular Inverse
- [x] **Theory:**
  - Euclidean algorithm: `gcd(a, b) = gcd(b, a mod b)`, terminates in $\mathcal{O}(\log \min(a,b))$ steps. Worst case: consecutive Fibonacci numbers.
  - Extended Euclidean (ExtGCD): finds integers $(x, y)$ satisfying Bézout's Identity $ax + by = \gcd(a, b)$.
  - Unwind recurrence: $x = y_1$, $y = x_1 - \lfloor a/b \rfloor y_1$.
  - Modular Inverse: $a^{-1} \bmod m$ exists $\iff \gcd(a, m) = 1$. Result: $(x \bmod m + m) \bmod m$.
  - Applications: solving linear Diophantine equations, CRT, computing $\binom{n}{k} \bmod p$.
- [x] **From-Scratch Container:** `NumberTheoryEngine` with iterative ExtGCD, modular inverse, and batch inverse computation.
- [x] **Core Problems:**
  - [LeetCode 365] Water and Jug Problem (Bézout/GCD feasibility)
  - Modular Inverse Table for $[1, N]$ via linear recurrence: $inv[i] = -(m / i) \cdot inv[m \% i] \bmod m$
- [x] **Daily Checkpoint:** Prove the termination of the Euclidean algorithm by showing each recursive call reduces the larger argument by at least half.

#### Day 310: Prime Numbers — Sieve of Eratosthenes & Linear Sieve
- [x] **Theory:**
  - Trial division: $\mathcal{O}(\sqrt{N})$ per number.
  - Sieve of Eratosthenes: cross out multiples of each prime $p$ starting at $p^2$. Total work $= \sum_{p \le N} N/p \approx N \log \log N$ (Mertens' second theorem).
  - Segmented Sieve: sieve primes up to $\sqrt{N}$, then process $[\ell, r]$ blocks of size $\mathcal{O}(\sqrt{N})$ fitting in L1 cache — enables sieving up to $10^{12}$.
  - Linear Sieve: guarantee each composite $n$ is crossed out exactly once — by its **smallest prime factor (SPF)**. Produces `spf[]` array enabling $\mathcal{O}(\log N)$ factorization per query.
- [x] **From-Scratch Container:** `PrimeSieveEngine` with Eratosthenes (bitset), segmented sieve, and linear sieve with SPF table.
- [x] **Core Problems:**
  - [LeetCode 204] Count Primes (Sieve of Eratosthenes)
  - Count distinct prime factors of all numbers in $[1, N]$ using SPF table
- [x] **Daily Checkpoint:** Explain why the Linear Sieve marks each composite exactly once, whereas the Sieve of Eratosthenes marks some composites multiple times (e.g., 12 is marked by both 2 and 3).

#### Day 311: Primality Testing — Miller-Rabin & Fast Modular Exponentiation
- [x] **Theory:**
  - Fast Modular Exponentiation (Binary Exponentiation): $a^n \bmod m$ in $\mathcal{O}(\log n)$ multiplications via repeated squaring.
  - Fermat's Little Theorem: $a^{p-1} \equiv 1 \pmod{p}$ for prime $p$, $\gcd(a, p) = 1$.
  - Fermat Primality Test weakness: Carmichael numbers (e.g., 561, 1105) pass Fermat's test for all $a$ coprime to $n$.
  - Miller-Rabin: Write $n - 1 = 2^s \cdot d$. Witness $a$ is a **strong witness** to compositeness if $a^d \not\equiv 1$ and $a^{2^r d} \not\equiv -1$ for all $r \in [0, s-1]$. Deterministic for $n < 3.2 \times 10^{18}$ with witnesses $\{2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37\}$.
- [x] **From-Scratch Container:** `PrimalityEngine` with 128-bit overflow-safe `ModMul`, `ModPow`, deterministic 64-bit Miller-Rabin using 12 base witnesses, and `NextPrime`.
- [x] **Core Problems:**
  - Deterministic primality test for 64-bit numbers using fixed witness set
  - [LeetCode 866] Prime Palindrome (combining primality check with palindrome generation)
- [x] **Daily Checkpoint:** Why do Carmichael numbers defeat the Fermat primality test but fail Miller-Rabin? Trace through $n = 561 = 3 \times 11 \times 17$ with witness $a = 2$.

#### Day 312: Modular Arithmetic Mastery — Fermat's Little Theorem, CRT & Modular Inverse
- [x] **Theory:**
  - Modular arithmetic properties: $(a + b) \bmod m$, $(a \cdot b) \bmod m$ — safe; $(a / b) \bmod m \ne (a \bmod m) / (b \bmod m)$ — use modular inverse instead.
  - Modular inverse via Fermat ($p$ prime): $a^{-1} \equiv a^{p-2} \pmod{p}$ in $\mathcal{O}(\log p)$.
  - Chinese Remainder Theorem (CRT): Given pairwise coprime $m_1, \ldots, m_k$ and residues $r_1, \ldots, r_k$, there exists a unique $x \bmod M$ (where $M = \prod m_i$) satisfying $x \equiv r_i \pmod{m_i}$.
  - CRT construction: $x = \sum r_i M_i (M_i^{-1} \bmod m_i) \bmod M$ where $M_i = M / m_i$.
  - Garner's algorithm: CRT reconstruction in mixed-radix form avoiding big-integer arithmetic.
- [x] **From-Scratch Container:** `ModularArithmeticEngine` with `ModPow`, `ModInverse` (Fermat + ExtGCD), `SolveCrtPairwiseCoprime`, `SolveCrtGeneral`, and `GarnerMixedRadix`.
- [x] **Core Problems:**
  - [LeetCode 372] Super Pow (modular exponentiation with large exponent array)
  - Multi-modular CRT reconstruction for NTT result lifting
- [x] **Daily Checkpoint:** State the CRT and prove uniqueness of the solution modulo $M = \prod m_i$.

#### Day 313: Combinatorics with Modular Arithmetic — $\binom{n}{k}$, Derangements & Burnside's Lemma
- [x] **Theory:**
  - Precomputed factorial table: `fact[i] = fact[i-1] * i % mod`, `inv_fact[N]` via Fermat inverse. Then $\binom{n}{k} = \text{fact}[n] \cdot \text{inv\_fact}[k] \cdot \text{inv\_fact}[n-k] \bmod p$ in $\mathcal{O}(1)$.
  - Lucas' Theorem: $\binom{n}{k} \bmod p$ when $n, k$ are large and $p$ is small prime: $\binom{n}{k} \equiv \prod \binom{n_i}{k_i} \pmod{p}$ in base-$p$ digits.
  - Derangements: $D_N = N!\sum_{k=0}^{N}\frac{(-1)^k}{k!}$. Recurrence: $D_N = (N-1)(D_{N-1} + D_{N-2})$.
  - Burnside's Lemma (Cauchy-Frobenius): Number of distinct colorings under symmetry group $G$ acting on $X$: $|X/G| = \frac{1}{|G|} \sum_{g \in G} |X^g|$ where $|X^g|$ is the count of configurations fixed by $g$.
- [x] **From-Scratch Container:** `CombinatoricsEngine` with factorial tables, $\mathcal{O}(1)$ nCr, Lucas' theorem, derangement DP, and Burnside's orbit counter.
- [x] **Core Problems:**
  - [LeetCode 62] Unique Paths via $\binom{m+n-2}{m-1} \bmod p$
  - Count distinct necklaces of $N$ beads with $K$ colors (Burnside + Euler's totient)
- [x] **Daily Checkpoint:** Derive the derangement recurrence $D_N = (N-1)(D_{N-1} + D_{N-2})$ from first principles using the principle of inclusion-exclusion.

#### Day 314: Matrix Exponentiation — Linear Recurrences in $\mathcal{O}(K^3 \log N)$
- [x] **Theory:**
  - Matrix multiplication: $(K \times K) \cdot (K \times K)$ in $\mathcal{O}(K^3)$; associativity enables fast exponentiation.
  - Matrix power $\mathbf{M}^n$ in $\mathcal{O}(K^3 \log n)$ via binary exponentiation on matrices.
  - Lifting recurrences: Fibonacci $\begin{pmatrix}F_{n+1} \\ F_n\end{pmatrix} = \begin{pmatrix}1 & 1 \\ 1 & 0\end{pmatrix}^n \begin{pmatrix}1 \\ 0\end{pmatrix}$. Generalizes to any $K$-order linear recurrence.
  - Applications: Fibonacci, Tribonacci, number of paths of length $N$ in a graph (adjacency matrix power), string counting with forbidden patterns (transfer matrix).
- [x] **From-Scratch Container:** `MatrixExponentiationEngine` with generic modular $K \times K$ matrix multiplication, fast matrix power, and Fibonacci / $K$-order recurrence specialization.
- [x] **Core Problems:**
  - [LeetCode 509] Fibonacci Number via Matrix Exponentiation ($\mathcal{O}(\log N)$)
  - Count strings of length $N$ over alphabet avoiding a forbidden pattern (transfer matrix)
- [x] **Daily Checkpoint:** How does lifting a linear recurrence into matrix form enable $\mathcal{O}(K^3 \log N)$ computation of the $N$-th term? Why is $K^3$ unavoidable with naive matrix multiplication?

#### Day 315: Week 45 Synthesis & Timed Number Theory Drill
- [x] **Theory Synthesis (≤ 60 seconds):** GCD/ModInverse → Sieve/SPF → Miller-Rabin → CRT → nCr mod p → Matrix Exp decision flowchart.
- [x] **45-Minute Timed Drill:**
  - **Problem 1 (25 min):** Competitive math pipeline — given $N$, compute $\sum_{k=1}^{N} \varphi(k)$ using linear sieve + Euler totient sieve.
  - **Problem 2 (20 min):** Matrix exponentiation for a 3rd-order linear recurrence mod $10^9 + 7$ with $N \le 10^{18}$.
- [x] **Daily Checkpoint:** When should you use `ModInverse` via ExtGCD vs. via Fermat's Little Theorem? State the precise condition under which each applies.

---

### 📌 Week 46: Advanced Math — Totient, Möbius, FFT & Linear Algebra (Days 316–322)

#### Day 316: Euler's Totient Function $\varphi(N)$ & Multiplicative Number Theory
- [x] **Theory:**
  - $\varphi(N)$ counts integers in $[1, N]$ coprime to $N$.
  - Euler product formula: $\varphi(N) = N \prod_{p \mid N} (1 - 1/p)$.
  - Multiplicative property: $\varphi(mn) = \varphi(m)\varphi(n)$ when $\gcd(m,n) = 1$.
  - Euler's theorem: $a^{\varphi(N)} \equiv 1 \pmod{N}$ when $\gcd(a, N) = 1$ (generalizes Fermat).
  - Totient sieve: Compute $\varphi(i)$ for all $i \in [1, N]$ in $\mathcal{O}(N \log \log N)$ using sieve-like marking, or $\mathcal{O}(N)$ via linear sieve SPF table.
  - Identity: $\sum_{d \mid N} \varphi(d) = N$.
  - Application: RSA public-key cryptography ($e \cdot d \equiv 1 \pmod{\varphi(N)}$), primitive roots, discrete logarithm.
- [x] **From-Scratch Container:** `EulerTotientEngine` with per-number factorization, totient sieve, and RSA key derivation demo.
- [x] **Core Problems:**
  - Compute $\sum_{k=1}^{N} \varphi(k)$ (Euler's totient sum via totient sieve)
  - [LeetCode 372] Super Pow generalization using Euler's theorem for $a^b \bmod m$ with $b$ huge
- [x] **Daily Checkpoint:** Prove the Euler product formula $\varphi(N) = N \prod_{p \mid N}(1 - 1/p)$ using inclusion-exclusion over prime factors.

#### Day 317: Möbius Function $\mu(N)$ & Möbius Inversion on the Divisor Lattice
- [x] **Theory:**
  - $\mu(N) = \begin{cases} 1 & N = 1 \\ (-1)^k & N = p_1 p_2 \cdots p_k \text{ (distinct primes)} \\ 0 & p^2 \mid N \end{cases}$
  - Möbius Inversion: If $f(n) = \sum_{d \mid n} g(d)$, then $g(n) = \sum_{d \mid n} \mu(n/d) f(d)$.
  - Fundamental identity: $\sum_{d \mid n} \mu(d) = [n = 1]$ (the Dirichlet identity).
  - Applications: counting squarefree numbers in $[1, N]$, computing $\gcd$ sum $\sum_{i,j} \gcd(i,j)$, inclusion-exclusion over divisor lattice.
- [x] **From-Scratch Container:** `MobiusInversionEngine` with linear sieve Möbius computation, Möbius inversion over arrays, and squarefree counting.
- [x] **Core Problems:**
  - Count pairs $(a, b)$ with $1 \le a, b \le N$ and $\gcd(a, b) = 1$ (coprime pair counting via Möbius)
  - Squarefree number counting in $[1, N]$ using Möbius
- [x] **Daily Checkpoint:** Use the Möbius inversion formula to recover $g(n) = \varphi(n)$ from the identity $\sum_{d \mid n} \varphi(d) = n$.

#### Day 318: Fast Fourier Transform — Polynomial Multiplication in $\mathcal{O}(N \log N)$
- [x] **Theory:**
  - DFT: Evaluates polynomial $A(x)$ at $N$ roots of unity $\omega_N^0, \omega_N^1, \ldots, \omega_N^{N-1}$ where $\omega_N = e^{2\pi i/N}$.
  - Cooley-Tukey Radix-2 FFT: Split even/odd coefficients: $A(\omega^k) = E(\omega^{2k}) + \omega^k O(\omega^{2k})$.
  - Butterfly network: $\mathcal{O}(\log N)$ stages of $N/2$ butterflies each — total $\mathcal{O}(N \log N)$.
  - Polynomial multiplication: FFT both polynomials, pointwise multiply, inverse FFT. Doubles coefficient array size to avoid cyclic convolution aliasing.
  - Floating-point precision: Coefficients $> \sqrt{N} \cdot \max\_coeff^2$ may lose precision — use `double` for values up to $\sim 10^{14}$, NTT for exact arithmetic.
- [x] **From-Scratch Container:** `FftEngine` with iterative bit-reversal Cooley-Tukey, polynomial multiply, and convolution-based string matching.
- [x] **Core Problems:**
  - Multiply two polynomials of degree $\le 10^5$ in $\mathcal{O}(N \log N)$
  - String matching via convolution: find all positions where pattern occurs in text
- [x] **Daily Checkpoint:** Explain how pointwise multiplication in the frequency domain corresponds to polynomial multiplication in the coefficient domain via the convolution theorem.

#### Day 319: Number Theoretic Transform — NTT over $\mathbb{Z}/998244353\mathbb{Z}$
- [x] **Theory:**
  - NTT = FFT over a prime field $\mathbb{Z}/p\mathbb{Z}$ using a **primitive root** $g$ instead of complex $\omega$.
  - NTT-friendly prime: $p = 998244353 = 119 \cdot 2^{23} + 1$. Primitive root $g = 3$. Supports NTT up to $2^{23} \approx 8 \times 10^6$ elements.
  - $\omega_N = g^{(p-1)/N} \bmod p$ (exists because $N \mid p-1$).
  - Advantages over FFT: exact integer arithmetic, no floating-point rounding, supports modular coefficient products directly.
  - Applications: polynomial multiplication mod $p$, subset sum counting over bounded ranges, XOR convolution (using Walsh-Hadamard Transform), AND/OR convolution.
- [x] **From-Scratch Container:** `NttEngine` with iterative NTT forward/inverse over 998244353, convolution, and XOR/AND convolution via Walsh-Hadamard Transform (WHT).
- [x] **Core Problems:**
  - Polynomial multiplication mod $998244353$ (NTT benchmark)
  - [Codeforces-style] Count subsets with sum $= S$ using AND-convolution over frequency arrays
- [x] **Daily Checkpoint:** Why does NTT require the modulus $p$ to satisfy $N \mid (p - 1)$? How does the primitive root $g = 3$ serve as the NTT analogue of the complex root of unity?

#### Day 320: Linear Algebra — Gaussian Elimination & XOR Basis over $\mathrm{GF}(2)$
- [x] **Theory:**
  - Gaussian Elimination over $\mathbb{R}$: $\mathcal{O}(N^3)$ row reduction to row echelon form (REF). Applications: solving $Ax = b$, computing matrix rank, determinant.
  - Gaussian Elimination over $\mathrm{GF}(2)$: Boolean arithmetic ($+ = \oplus$, $\cdot = \wedge$). Bit-parallel rows stored as `ulong` enable SIMD-width speedup.
  - XOR Basis (Linear Basis): A set of at most $\log_2(\max)$ vectors spanning the XOR space. Insert $x$: reduce $x$ by basis elements from high bit to low; if $x$ survives reduction, it is linearly independent — add to basis.
  - Applications: maximum XOR subarray sum, count XOR-distinct subsets ($2^{\text{basis size}}$), determine if target XOR is achievable.
- [x] **From-Scratch Container:** `LinearAlgebraEngine` with floating-point Gaussian elimination, $\mathrm{GF}(2)$ bit-parallel Gaussian elimination, and XOR linear basis insert/query.
- [x] **Core Problems:**
  - [LeetCode 1835] Find XOR Sum of All Pairs Bitwise AND
  - Maximum XOR of any subset of an array (XOR linear basis)
- [x] **Daily Checkpoint:** How does the XOR basis guarantee that the maximum XOR of any subset can be found greedily in $\mathcal{O}(\log \max)$ per query after $\mathcal{O}(N \log \max)$ basis construction?

#### Day 321: Week 46 Synthesis & Advanced Math Algorithms Drill
- [x] **Theory Synthesis (≤ 60 seconds):** Totient → Möbius → FFT vs. NTT → XOR Basis decision flowchart.
- [x] **45-Minute Timed Drill:**
  - **Problem 1 (25 min):** Compute $\sum_{i=1}^{N} \sum_{j=1}^{N} \gcd(i,j)$ using Euler totient + Möbius inversion in $\mathcal{O}(N \log N)$.
  - **Problem 2 (20 min):** NTT-based polynomial multiplication to count partitions of $N$ into distinct parts.
- [x] **Daily Checkpoint:** Describe a problem where NTT gives the exact answer but FFT would fail due to floating-point precision loss, and vice versa.

#### Day 322: Mathematical Algorithms Grand Capstone — Competitive Math Engine
- [x] **Theory:** Comprehensive Integration:
  - Design a `CompetitiveMathEngine` pipeline:
    1. **Number Theory Layer:** GCD/ExtGCD, Linear Sieve (primes + SPF), Miller-Rabin, Euler Totient sieve, Möbius function.
    2. **Modular Layer:** ModPow, ModInverse, Factorial tables, nCr, CRT/Garner.
    3. **Transform Layer:** FFT, NTT, WHT (XOR/AND/OR convolutions).
    4. **Linear Algebra Layer:** Gaussian Elimination (real + GF(2)), XOR Basis.
- [x] **From-Scratch Container:** `CompetitiveMathEngine` integrating all above layers with routing logic.
- [x] **Capstone Verification Suite:** 7 end-to-end integration tests.
- [x] **Daily Checkpoint & Retrospective:** Self-assessment across all 14 days of mathematical algorithms mastery.

---

## 🏗️ Enterprise C# (.NET 8+) Architectural Standards

1. **Overflow-Safe Modular Arithmetic:** Always use `(long)a * b % mod` — never `a * b % mod` (risks silent overflow for `int` values).
2. **Zero-Allocation Polynomial Buffers:** `ArrayPool<long>.Shared.Rent(n)` for FFT/NTT work arrays; always `Return` in `finally` blocks.
3. **GF(2) Bit-Parallelism:** Store boolean matrix rows as `ulong` — enables 64 simultaneous row XOR operations per instruction.
4. **Defensive Modular Normalization:** `(x % mod + mod) % mod` to ensure non-negative results for negative intermediate values.

---

## 📊 Master Progress Tracking Dashboard (Days 309 to 322)

| Day | Topic / Focus | Key Mathematical Invariant | C# Container | Status |
| :---: | :--- | :--- | :--- | :---: |
| **309** | GCD, ExtGCD & Modular Inverse | Bézout: $ax + by = \gcd(a,b)$ | `NumberTheoryEngine` | ✅ COMPLETE |
| **310** | Primes: Eratosthenes & Linear Sieve | Each composite crossed out by its unique SPF | `PrimeSieveEngine` | ✅ COMPLETE |
| **311** | Miller-Rabin & Fast ModPow | Strong pseudoprime witness set for $n < 3.2 \times 10^{18}$ | `PrimalityEngine` | ✅ COMPLETE |
| **312** | Modular Arithmetic, CRT & Garner | CRT unique solution mod $\prod m_i$ | `ModularArithmeticEngine` | ✅ COMPLETE |
| **313** | Combinatorics mod $p$, Derangements, Burnside | $\binom{n}{k} \bmod p$ in $\mathcal{O}(1)$ via factorial tables | `CombinatoricsEngine` | ✅ COMPLETE |
| **314** | Matrix Exponentiation | $\mathbf{M}^k \cdot \mathbf{v}_0 = \mathbf{v}_k$ in $\mathcal{O}(K^3 \log k)$ | `MatrixExponentiationEngine` | ✅ COMPLETE |
| **315** | Week 45 Synthesis & Number Theory Drill | Number Theory Speed Crucible | *Timed Drill* | ✅ COMPLETE |
| **316** | Euler Totient $\varphi(N)$ | $\varphi(N) = N\prod_{p\mid N}(1-1/p)$; $\sum_{d\mid N}\varphi(d)=N$ | `EulerTotientEngine` | ✅ COMPLETE |
| **317** | Möbius Function & Inversion | $\sum_{d\mid n}\mu(d) = [n=1]$ | `MobiusInversionEngine` | ✅ COMPLETE |
| **318** | FFT & Polynomial Multiplication | Cooley-Tukey butterfly: $A(\omega^k) = E(\omega^{2k}) + \omega^k O(\omega^{2k})$ | `FftEngine` | ✅ COMPLETE |
| **319** | NTT over $\mathbb{Z}/998244353$ | $\omega_N = 3^{(p-1)/N} \bmod p$ enables exact convolution | `NttEngine` | ✅ COMPLETE |
| **320** | Gaussian Elimination & XOR Basis | Row echelon invariant; XOR basis size $\le \log_2(\max)$ | `LinearAlgebraEngine` | ✅ COMPLETE |
| **321** | Week 46 Synthesis & Math Drill | Advanced Math Speed Crucible | *Timed Drill* | ✅ COMPLETE |
| **322** | Grand Capstone: Competitive Math Engine | Full-stack number theory + transform pipeline | `CompetitiveMathEngine` | ✅ COMPLETE |

---

## 🏁 Deliverables & Milestones Checklist

- [x] **Roadmap realignment approved and executed.**
- [x] **Master plan written:** `WEEK_45-46_MATHEMATICAL_ALGORITHMS_PLAN.md` in workspace root.
- [x] **Day 309 delivered and verified:** `NumberTheoryEngine` + Study Guide in `WEEK 45: Mathematical Algorithms — Number Theory Foundations`.
- [x] **13 Remaining Daily Study Guides (Days 310 to 322):** Complete all 7-section guides per day.
- [x] **13 Remaining Production C# Containers:** Compiling cleanly under .NET 8+ with 0 warnings.
- [x] **91 Remaining Self-Validating Tests:** 7 per container.
- [x] **Walkthrough updated** with Phase 13 (Mathematical Algorithms) progress dashboard.
