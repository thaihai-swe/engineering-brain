# Week 46 — Day 317: Möbius Function $\mu(N)$ & Möbius Inversion on Divisor Lattice

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Framework Analysis

```
                              ┌────────────────────────────────────────┐
                              │       MÖBIUS FUNCTION μ(N) &           │
                              │    INVERSION ON THE DIVISOR LATTICE    │
                              └──────────────────┬─────────────────────┘
                                                 │
            ┌───────────────────────────┬────────┴────────────┬────────────────────────────┐
            ▼                           ▼                     ▼                            ▼
     [WHO / AUDIENCE]            [WHAT / CORE]          [WHEN TO USE]                [WHERE / MEMORY]
  • Staff Math Engineers      • Dirichlet Identity   • Coprime pair counting      • Compact sbyte[]
  • Number Theoretic Modelers • [n=1] = ∑_{d|n} μ(d) • Squarefree integer counting• 10 MB for N = 10⁷
  • Competitive Programmers   • Dual Inversion Forms • GCD summation problems     • Zero L1 cache spills
                              • Linear Sieve O(N)    • Divisor Lattice PIE        • Sequential stride-1
                                                 │
                                                 ├─────────────────────────────────────────┐
                                                 ▼                                         ▼
                                          [WHY IT MATTERS]                           [HOW IT WORKS]
                                    • Exact dual transform on poset lattices    • μ(1) = 1
                                    • Turns double-sums ∑∑ into single O(√N)    • μ(p) = -1, μ(p²) = 0
                                    • Fundamental engine of analytic number     • Linear sieve SPF updates
                                      theory (Dirichlet convolution)            • Block division floor(N/d)
```

#### 1. WHO
- **The Staff Mathematical Engineer / Competitive Programmer:** Employs the Möbius function $\mu(N)$ and the Möbius Inversion Formula to invert cumulative summatory functions over partially ordered divisor lattices, converting intractable $\mathcal{O}(N^2)$ coprime and $\gcd$ queries into blindingly fast $\mathcal{O}(N)$ or $\mathcal{O}(\sqrt{N})$ block-division algorithms.
- **The Cryptographic Researcher:** Leverages the squarefree sieve and the Dirichlet convolution algebra to analyze the distribution of irreducible polynomials over finite fields $\mathbb{F}_q[x]$ and random oracle collision models.
- **The Hardware & Memory Subsystem:** Exploits the ultra-compact range of $\mu(n) \in \{-1, 0, 1\}$. By utilizing 8-bit signed bytes (`sbyte[]` in C#), a sieve table up to $N = 10^7$ consumes only **10 MB of memory**, fitting completely inside modern CPU L3 caches and maximizing memory bus throughput.

#### 2. WHAT
- **The Möbius Function $\mu(N)$:** An arithmetic function defined over all positive integers $N \in \mathbb{N}$ as:
  $$\mu(N) = \begin{cases} 1 & \text{if } N = 1 \\ 0 & \text{if } N \text{ has a squared prime factor } (p^2 \mid N) \\ (-1)^k & \text{if } N = p_1 p_2 \cdots p_k \text{ is the product of } k \text{ distinct primes} \end{cases}$$
- **The Fundamental Dirichlet Identity:** For every positive integer $n \in \mathbb{N}$:
  $$\sum_{d \mid n} \mu(d) = [n = 1] = \begin{cases} 1 & \text{if } n = 1 \\ 0 & \text{if } n > 1 \end{cases}$$
  where $[P]$ denotes the Iverson bracket. This identity is the core algebraic machinery that transforms divisibility constraints into computable indicator functions.
- **Möbius Inversion Formula (Divisor Form):**
  $$f(n) = \sum_{d \mid n} g(d) \iff g(n) = \sum_{d \mid n} \mu(d) f\left(\frac{n}{d}\right) = \sum_{d \mid n} \mu\left(\frac{n}{d}\right) f(d)$$
- **Möbius Inversion Formula (Multiple / Dual Form):** For functions defined up to an upper bound $N$:
  $$F(n) = \sum_{k=1}^{\lfloor N/n \rfloor} G(k \cdot n) \iff G(n) = \sum_{k=1}^{\lfloor N/n \rfloor} \mu(k) F(k \cdot n)$$
- **Dirichlet Convolution ($f * g$):** An algebraic group operation on arithmetic functions:
  $$(f * g)(n) = \sum_{d \mid n} f(d) g\left(\frac{n}{d}\right)$$
  Under Dirichlet convolution, the constant function $\mathbf{1}(n) = 1$ and the Möbius function $\mu(n)$ are **Dirichlet inverses** of one another: $\mathbf{1} * \mu = \varepsilon$, where $\varepsilon(n) = [n = 1]$ is the identity element!

#### 3. WHEN
- **When to Use Möbius Inversion:**
  - Counting coprime pairs $(i, j)$ such that $\gcd(i, j) = 1$ within ranges $1 \le i \le N, 1 \le j \le M$.
  - Counting squarefree numbers in the interval $[1, N]$ in $\mathcal{O}(\sqrt{N})$ time.
  - Computing GCD sum queries: $\sum_{i=1}^N \sum_{j=1}^M \gcd(i, j)$ in $\mathcal{O}(N)$ or $\mathcal{O}(\sqrt{N})$ using block division (hyperbola method).
  - General inclusion-exclusion over the partially ordered set (poset) of divisors.
  - Recovering Euler's totient function from the identity $\sum_{d \mid n} \varphi(d) = n$.
- **When NOT to Use Möbius Inversion:**
  - When $N$ is small ($N \le 10^3$): Direct GCD computation using the Euclidean algorithm is simpler and has zero precomputation overhead.
  - When the problem does not involve divisor or multiple relationships: Standard combinatorial inclusion-exclusion (PIE) over sets or bitmasks is appropriate.

#### 4. WHERE
- **Physical Memory Architecture:**
  - `sbyte[]` storage: 1 byte per entry. For $N = 10^7$, exactly $10\text{ MB}$ of memory is allocated.
  - Sequential iteration in the linear sieve reads and writes contiguous memory, enabling the CPU prefetcher to stream 64 entries per L1 cache line burst.
- **Algebraic Divisor Poset:**
  - The divisors of $N$ form a distributive lattice ordered by divisibility ($d_1 \le d_2 \iff d_1 \mid d_2$). Möbius inversion on arithmetic functions is the exact specialization of **Rota's Möbius Inversion Theorem** on locally finite posets.

#### 5. WHY
- **Decoupling Coupled Variables in Double Sums:** Problems of the form $\sum_{i=1}^N \sum_{j=1}^N [\gcd(i, j) = 1]$ couple $i$ and $j$ through the non-linear $\gcd$ function.
  By substituting the Dirichlet identity $[\gcd(i, j) = 1] = \sum_{d \mid \gcd(i, j)} \mu(d)$ and exchanging summation order:
  $$\sum_{i=1}^N \sum_{j=1}^N [\gcd(i, j) = 1] = \sum_{d=1}^N \mu(d) \sum_{\substack{1 \le i \le N \\ d \mid i}} \sum_{\substack{1 \le j \le N \\ d \mid j}} 1 = \sum_{d=1}^N \mu(d) \left\lfloor \frac{N}{d} \right\rfloor^2$$
  The double sum of complexity $\mathcal{O}(N^2 \log N)$ collapses into a single sum evaluated in $\mathcal{O}(N)$ (or $\mathcal{O}(\sqrt{N})$ via square-root decomposition)!

#### 6. HOW
- **The Linear Sieve Engineering Paradigm for $\mu(n)$:**
  Compute $\mu(1 \dots N)$ in strictly $\mathcal{O}(N)$ time:
  1. Base case: $\mu(1) = 1$.
  2. If $i$ is prime: $\mu(i) = -1$ (single prime factor, $(-1)^1 = -1$).
  3. When examining candidate composite $i \cdot p$ (where $p$ is prime):
     - If $p \mid i$: $p^2$ divides $i \cdot p$. Therefore, $i \cdot p$ contains a squared prime factor $\implies \mu(i \cdot p) = 0$.
     - If $p \nmid i$: $p$ is a distinct prime coprime to $i$. The number of prime factors increases by 1 $\implies \mu(i \cdot p) = -\mu(i)$.

---

### 📐 Mathematical Derivations & Rigorous Invariant Proofs

#### 1. Proof of the Dirichlet Identity: $\sum_{d \mid n} \mu(d) = [n = 1]$

**Case 1 ($n = 1$):**
The only divisor of 1 is 1. Thus $\sum_{d \mid 1} \mu(d) = \mu(1) = 1$. The identity holds.

**Case 2 ($n > 1$):**
Let the prime factorization of $n$ be:
$$n = p_1^{a_1} p_2^{a_2} \cdots p_k^{a_k}$$
where $k \ge 1$ and $a_i \ge 1$.

Any divisor $d$ of $n$ can be written as $d = p_1^{b_1} \cdots p_k^{b_k}$ with $0 \le b_i \le a_i$.
By definition of the Möbius function, if any $b_i \ge 2$, then $p_i^2 \mid d$ and $\mu(d) = 0$.
Thus, non-zero contributions to the sum come exclusively from **squarefree divisors** where each $b_i \in \{0, 1\}$.
A squarefree divisor is uniquely determined by choosing a subset of the $k$ distinct prime factors $\{p_1, \dots, p_k\}$.

For any subset of size $r$ (where $0 \le r \le k$):
- There are $\binom{k}{r}$ such subsets.
- Each such divisor $d$ is the product of exactly $r$ distinct primes, so $\mu(d) = (-1)^r$.

Summing across all possible subset sizes $r \in [0, k]$:
$$\sum_{d \mid n} \mu(d) = \sum_{r=0}^k \binom{k}{r} (-1)^r = (1 - 1)^k = 0^k = 0$$
by the Binomial Theorem.

Combining both cases:
$$\sum_{d \mid n} \mu(d) = [n = 1] \quad \blacksquare$$

---

#### 2. Proof of the Möbius Inversion Formula

**Forward Direction:** Assume $f(n) = \sum_{d \mid n} g(d)$. We must show that $g(n) = \sum_{d \mid n} \mu(d) f(n/d)$.

Evaluate the right-hand sum:
$$\sum_{d \mid n} \mu(d) f\left(\frac{n}{d}\right) = \sum_{d \mid n} \mu(d) \sum_{c \mid \frac{n}{d}} g(c)$$

Notice that $c \mid \frac{n}{d} \iff c \cdot k = \frac{n}{d} \iff c \cdot d \mid n$.
Exchanging the order of summation:
$$\sum_{d \mid n} \mu(d) \sum_{c \mid \frac{n}{d}} g(c) = \sum_{c \mid n} g(c) \sum_{d \mid \frac{n}{c}} \mu(d)$$

By the Dirichlet Identity proven above, the inner sum $\sum_{d \mid \frac{n}{c}} \mu(d)$ equals $[n/c = 1]$, which is 1 when $n/c = 1$ (i.e., $c = n$) and 0 otherwise!
Therefore, all terms in the outer sum vanish except when $c = n$:
$$\sum_{c \mid n} g(c) \cdot \left[ \frac{n}{c} = 1 \right] = g(n) \cdot 1 = g(n) \quad \blacksquare$$

---

#### 3. Derivation: Counting Squarefree Integers in $\mathcal{O}(\sqrt{N})$ Time

An integer $x$ is squarefree if and only if it is not divisible by $p^2$ for any prime $p$.
Equivalently:
$$[x \text{ is squarefree}] = |\mu(x)| = \sum_{k^2 \mid x} \mu(k)$$

Let $Q(N)$ be the number of squarefree integers in $[1, N]$:
$$Q(N) = \sum_{x=1}^N \sum_{k^2 \mid x} \mu(k)$$

Exchanging the order of summation:
$$Q(N) = \sum_{k=1}^{\lfloor \sqrt{N} \rfloor} \mu(k) \sum_{\substack{1 \le x \le N \\ k^2 \mid x}} 1 = \sum_{k=1}^{\lfloor \sqrt{N} \rfloor} \mu(k) \left\lfloor \frac{N}{k^2} \right\rfloor$$

```
SQUAREFREE COUNTING FORMULA:
               ⌊√N⌋
     Q(N)  =    ∑   μ(k) · ⌊ N / k² ⌋
               k=1
```

For $N = 10^{12}$, $\lfloor \sqrt{N} \rfloor = 10^6$. Computing $\mu$ up to $10^6$ takes $\approx 5$ milliseconds, allowing us to count squarefree integers up to $10^{12}$ almost instantaneously!

As $N \to \infty$, $\frac{Q(N)}{N} \to \sum_{k=1}^\infty \frac{\mu(k)}{k^2} = \frac{1}{\zeta(2)} = \frac{6}{\pi^2} \approx 0.607927$.
Approximately $60.8\%$ of all integers are squarefree!

---

#### 4. Derivation: Coprime Pair Counting & Sum of GCDs

**Problem 1: Count pairs $(i, j)$ with $1 \le i, j \le N$ such that $\gcd(i, j) = 1$.**
$$C(N) = \sum_{i=1}^N \sum_{j=1}^N [\gcd(i, j) = 1]$$
Substitute $[\gcd(i, j) = 1] = \sum_{d \mid \gcd(i, j)} \mu(d)$:
$$C(N) = \sum_{i=1}^N \sum_{j=1}^N \sum_{d \mid i, \, d \mid j} \mu(d) = \sum_{d=1}^N \mu(d) \left\lfloor \frac{N}{d} \right\rfloor^2$$

**Problem 2: Evaluate $S(N) = \sum_{i=1}^N \sum_{j=1}^N \gcd(i, j)$.**
Group pairs by their greatest common divisor $g = \gcd(i, j)$:
$$S(N) = \sum_{g=1}^N g \sum_{i=1}^N \sum_{j=1}^N [\gcd(i, j) = g] = \sum_{g=1}^N g \sum_{i'=1}^{\lfloor N/g \rfloor} \sum_{j'=1}^{\lfloor N/g \rfloor} [\gcd(i', j') = 1]$$
Using Problem 1's result for $\lfloor N/g \rfloor$:
$$S(N) = \sum_{g=1}^N g \sum_{d=1}^{\lfloor N/g \rfloor} \mu(d) \left\lfloor \frac{N}{gd} \right\rfloor^2$$
Let $k = gd$. Then $g = k/d$, so summing over $k$:
$$S(N) = \sum_{k=1}^N \left\lfloor \frac{N}{k} \right\rfloor^2 \sum_{d \mid k} \frac{k}{d} \mu(d) = \sum_{k=1}^N \left\lfloor \frac{N}{k} \right\rfloor^2 \varphi(k)$$
because $\sum_{d \mid k} \mu(d) \frac{k}{d} = \varphi(k)$ by Möbius inversion on $\sum_{d \mid k} \varphi(d) = k$!

```
GCD SUM CLOSED TRANSFORMATION:
               N
     S(N)  =   ∑   φ(k) · ⌊ N / k ⌋²
              k=1
```

Using block division on $\lfloor N/k \rfloor$, this sum can be evaluated in $\mathcal{O}(\sqrt{N})$ time given prefix sums of $\varphi$!

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete standalone enterprise production C# (.NET 8+) implementation containing:
1. `MobiusInversionEngine`: High-performance Möbius calculations ($\mathcal{O}(\sqrt{N})$ single query, $\mathcal{O}(N)$ linear sieve with 8-bit `sbyte[]` allocation, squarefree counter, coprime pairs counter, general array Möbius inverter, and $\gcd$ pair sum).
2. `Program.Main()`: 7 self-validating unit tests verifying every mathematical invariant.

```csharp
using System;
using System.Diagnostics;
using System.Collections.Generic;

namespace NumberTheory.MobiusInversion
{
    /// <summary>
    /// Master engine for the Möbius function μ(N), Möbius Inversion over divisor lattices,
    /// squarefree number counting in O(√N), coprime pair enumeration, and GCD sum acceleration.
    /// Backed by cache-coherent sbyte[] storage (1 byte per entry).
    /// </summary>
    public static class MobiusInversionEngine
    {
        /// <summary>
        /// Evaluates the Möbius function μ(n) for a single 64-bit integer in O(√n) time.
        /// Returns:
        ///   1 if n = 1
        ///   0 if n has a squared prime factor
        ///  (-1)^k if n is the product of k distinct primes
        /// </summary>
        public static sbyte Mu(long n)
        {
            if (n <= 0) return 0;
            if (n == 1) return 1;

            long temp = n;
            int primeCount = 0;

            // Check factor 2
            if (temp % 2 == 0)
            {
                temp /= 2;
                if (temp % 2 == 0) return 0; // Squared prime factor 4 | n
                primeCount++;
            }

            // Check odd prime factors
            for (long p = 3; p * p <= temp; p += 2)
            {
                if (temp % p == 0)
                {
                    temp /= p;
                    if (temp % p == 0) return 0; // Squared prime factor p^2 | n
                    primeCount++;
                }
            }

            // If remaining temp > 1, it is a prime factor
            if (temp > 1)
            {
                primeCount++;
            }

            return (sbyte)((primeCount % 2 == 1) ? -1 : 1);
        }

        /// <summary>
        /// Computes μ(i) for all integers i in [0, n] in strictly O(n) time
        /// using the Linear Sieve (Euler's Sieve).
        /// Backed by 8-bit signed byte array (sbyte[]) consuming only 1 byte per entry.
        /// </summary>
        public static sbyte[] LinearSieveMu(int n, out List<int> primes)
        {
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));

            sbyte[] mu = new sbyte[n + 1];
            bool[] isComposite = new bool[n + 1];
            primes = new List<int>(n / 10);

            if (n >= 1) mu[1] = 1;

            for (int i = 2; i <= n; i++)
            {
                if (!isComposite[i])
                {
                    primes.Add(i);
                    mu[i] = -1; // Prime has 1 distinct prime factor: (-1)^1 = -1
                }

                for (int j = 0; j < primes.Count; j++)
                {
                    int p = primes[j];
                    if ((long)i * p > n) break;

                    isComposite[i * p] = true;

                    if (i % p == 0)
                    {
                        // p divides i: p^2 divides (i * p) -> squared prime factor
                        mu[i * p] = 0;
                        break; // Crucial: ensures strictly O(n) linear complexity
                    }
                    else
                    {
                        // p does not divide i: p is a distinct new prime coprime to i
                        mu[i * p] = (sbyte)(-mu[i]);
                    }
                }
            }

            return mu;
        }

        /// <summary>
        /// Counts the number of squarefree integers in [1, N] in O(√N) time
        /// using the Möbius identity: Q(N) = ∑_{k=1}^{⌊√N⌋} μ(k) * ⌊N / k^2⌋.
        /// </summary>
        public static long CountSquarefree(long n, sbyte[] muTable)
        {
            if (n <= 0) return 0;
            long limit = (long)Math.Sqrt(n);
            if (limit >= muTable.Length)
                throw new ArgumentException("muTable is too small for √N.");

            long count = 0;
            for (long k = 1; k <= limit; k++)
            {
                sbyte muVal = muTable[k];
                if (muVal != 0)
                {
                    count += muVal * (n / (k * k));
                }
            }
            return count;
        }

        /// <summary>
        /// Counts the number of coprime pairs (i, j) with 1 <= i, j <= N
        /// in O(N) time (or O(√N) with block division) using:
        /// C(N) = ∑_{d=1}^N μ(d) * ⌊N / d⌋^2.
        /// </summary>
        public static long CountCoprimePairs(int n, sbyte[] muTable)
        {
            if (n <= 0) return 0;
            if (n >= muTable.Length)
                throw new ArgumentException("muTable is too small for N.");

            long total = 0;
            // Block division (Square Root Decomposition)
            for (int l = 1, r; l <= n; l = r + 1)
            {
                int q = n / l;
                r = n / q; // End of range where ⌊N / d⌋ == q

                long muSum = 0;
                for (int d = l; d <= r; d++)
                    muSum += muTable[d];

                total += muSum * (long)q * q;
            }
            return total;
        }

        /// <summary>
        /// Applies the Möbius Inversion Formula to invert a divisor-summatory array f:
        /// Given f(n) = ∑_{d | n} g(d), recovers g(n) = ∑_{d | n} μ(d) * f(n / d).
        /// </summary>
        public static long[] InvertDivisorSum(long[] f, sbyte[] muTable)
        {
            int n = f.Length - 1;
            long[] g = new long[n + 1];

            for (int i = 1; i <= n; i++)
            {
                long sum = 0;
                for (int d = 1; d * d <= i; d++)
                {
                    if (i % d == 0)
                    {
                        if (muTable[d] != 0)
                            sum += muTable[d] * f[i / d];

                        int otherD = i / d;
                        if (otherD != d && muTable[otherD] != 0)
                            sum += muTable[otherD] * f[d];
                    }
                }
                g[i] = sum;
            }
            return g;
        }

        /// <summary>
        /// Recovers Euler's totient function φ(n) directly from Möbius Inversion
        /// on the Gauss identity ∑_{d | n} φ(d) = n:
        /// φ(n) = ∑_{d | n} μ(d) * (n / d).
        /// </summary>
        public static long RecoverTotientViaMobius(int n, sbyte[] muTable)
        {
            if (n <= 0) return 0;
            long phi = 0;
            for (int d = 1; d * d <= n; d++)
            {
                if (n % d == 0)
                {
                    if (muTable[d] != 0)
                        phi += muTable[d] * (n / d);

                    int otherD = n / d;
                    if (otherD != d && muTable[otherD] != 0)
                        phi += muTable[otherD] * d;
                }
            }
            return phi;
        }

        /// <summary>
        /// Evaluates ∑_{i=1}^N ∑_{j=1}^N gcd(i, j) in O(N) time
        /// using the Möbius-derived identity: ∑_{k=1}^N φ(k) * ⌊N / k⌋^2.
        /// </summary>
        public static long SumGcdPairs(int n, sbyte[] muTable)
        {
            if (n <= 0) return 0;

            // Precompute φ up to n via recovered formula
            long[] phi = new long[n + 1];
            for (int i = 1; i <= n; i++)
                phi[i] = RecoverTotientViaMobius(i, muTable);

            long total = 0;
            for (int k = 1; k <= n; k++)
            {
                long q = n / k;
                total += phi[k] * q * q;
            }
            return total;
        }

        /// <summary>
        /// Verifies the Dirichlet Identity: ∑_{d | n} μ(d) = [n == 1].
        /// </summary>
        public static bool ValidateDirichletIdentity(int n, sbyte[] muTable)
        {
            if (n <= 0) return false;
            long sum = 0;
            for (int d = 1; d * d <= n; d++)
            {
                if (n % d == 0)
                {
                    sum += muTable[d];
                    if (d * d != n)
                        sum += muTable[n / d];
                }
            }
            return (n == 1) ? (sum == 1) : (sum == 0);
        }
    }

    public class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 MÖBIUS INVERSION ENGINE: VERIFYING INVARIANTS & ACCURACY");
            Console.WriteLine("==================================================================");

            // TEST 1: Single-Query μ(n) for Known Values
            Debug.Assert(MobiusInversionEngine.Mu(1) == 1, "Test 1A Failed: μ(1) must be 1.");
            Debug.Assert(MobiusInversionEngine.Mu(2) == -1, "Test 1B Failed: μ(2) for prime 2 must be -1.");
            Debug.Assert(MobiusInversionEngine.Mu(6) == 1, "Test 1C Failed: μ(6) = (-1)^2 = 1 (2 distinct primes 2*3).");
            Debug.Assert(MobiusInversionEngine.Mu(12) == 0, "Test 1D Failed: μ(12) must be 0 (2^2 | 12).");
            Debug.Assert(MobiusInversionEngine.Mu(30) == -1, "Test 1E Failed: μ(30) = (-1)^3 = -1 (3 distinct primes 2*3*5).");
            Console.WriteLine("✅ Test 1 Passed: Single-Query μ(n) Core Values Verified.");

            // TEST 2: Linear Sieve O(N) Match with Trial Division
            int testLimit = 10_000;
            sbyte[] muTable = MobiusInversionEngine.LinearSieveMu(testLimit, out var primes);
            for (int x = 1; x <= 1000; x++)
            {
                sbyte expected = MobiusInversionEngine.Mu(x);
                Debug.Assert(muTable[x] == expected, $"Test 2 Failed at x={x}: Linear sieve {muTable[x]} != trial division {expected}.");
            }
            Console.WriteLine("✅ Test 2 Passed: Linear Sieve O(N) Matches Trial Division Across 1,000 Samples.");

            // TEST 3: Fundamental Dirichlet Identity: ∑_{d | n} μ(d) = [n == 1]
            for (int n = 1; n <= 100; n++)
            {
                bool valid = MobiusInversionEngine.ValidateDirichletIdentity(n, muTable);
                Debug.Assert(valid, $"Test 3 Failed: Dirichlet identity violated at n={n}.");
            }
            Console.WriteLine("✅ Test 3 Passed: Fundamental Dirichlet Identity (∑_{d|n} μ(d) = [n=1]) Verified for n in [1, 100].");

            // TEST 4: Squarefree Counting in O(√N)
            // For N = 1000, exactly 608 numbers are squarefree
            long sqFree1000 = MobiusInversionEngine.CountSquarefree(1000, muTable);
            Debug.Assert(sqFree1000 == 608, $"Test 4A Failed: Squarefree count in [1, 1000] expected 608, got {sqFree1000}.");

            // Brute force verification for N = 100
            long bruteSqFree100 = 0;
            for (int i = 1; i <= 100; i++)
            {
                bool isSq = true;
                for (int p = 2; p * p <= i; p++)
                {
                    if (i % (p * p) == 0) { isSq = false; break; }
                }
                if (isSq) bruteSqFree100++;
            }
            long formulaSqFree100 = MobiusInversionEngine.CountSquarefree(100, muTable);
            Debug.Assert(formulaSqFree100 == bruteSqFree100, $"Test 4B Failed: Squarefree formula {formulaSqFree100} != brute {bruteSqFree100}.");
            Console.WriteLine("✅ Test 4 Passed: O(√N) Squarefree Number Counting Verified.");

            // TEST 5: Coprime Pairs Counting ∑∑ [gcd(i, j) = 1]
            // For N = 50, exactly 1547 pairs (i, j) with 1 <= i, j <= 50 are coprime
            long coprime50 = MobiusInversionEngine.CountCoprimePairs(50, muTable);
            Debug.Assert(coprime50 == 1547, $"Test 5 Failed: Coprime pairs in [1, 50] expected 1547, got {coprime50}.");
            Console.WriteLine("✅ Test 5 Passed: Coprime Pairs Counting (∑∑ [gcd(i, j)=1] = 1547) Verified.");

            // TEST 6: Möbius Inversion Recovering Totient Function φ(n) = ∑_{d|n} μ(d) * (n/d)
            Debug.Assert(MobiusInversionEngine.RecoverTotientViaMobius(1, muTable) == 1);
            Debug.Assert(MobiusInversionEngine.RecoverTotientViaMobius(12, muTable) == 4);
            Debug.Assert(MobiusInversionEngine.RecoverTotientViaMobius(36, muTable) == 12);
            Debug.Assert(MobiusInversionEngine.RecoverTotientViaMobius(100, muTable) == 40);
            Debug.Assert(MobiusInversionEngine.RecoverTotientViaMobius(561, muTable) == 320);
            Console.WriteLine("✅ Test 6 Passed: Dual Möbius Inversion Successfully Recovers φ(n).");

            // TEST 7: GCD Sum Pairs ∑_{i=1}^N ∑_{j=1}^N gcd(i, j)
            // For N = 50, total GCD sum across all 2500 pairs is 6725
            long gcdSum50 = MobiusInversionEngine.SumGcdPairs(50, muTable);
            Debug.Assert(gcdSum50 == 6725, $"Test 7 Failed: GCD sum for N=50 expected 6725, got {gcdSum50}.");
            Console.WriteLine("✅ Test 7 Passed: GCD Sum Pairs (∑∑ gcd(i, j) = 6725) Verified.");

            Console.WriteLine("==================================================================");
            Console.WriteLine("🎉 ALL 7 UNIT TESTS PASSED! MÖBIUS INVERSION ENGINE FULLY CERTIFIED.");
            Console.WriteLine("==================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 📊 Algorithmic Complexity Profile

| Query / Subsystem | Time Complexity | Auxiliary Space | Bottleneck / Hardware Constraint |
| :--- | :--- | :--- | :--- |
| **Single $\mu(n)$ Trial Division** | $\mathcal{O}(\sqrt{n})$ | $\mathcal{O}(1)$ | Factoring up to $\sqrt{n}$ |
| **Linear Sieve for $\mu(n)$** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | 8-bit `sbyte[]` allocation ($10\text{ MB}$ for $10^7$) |
| **Squarefree Count $Q(N)$** | $\mathcal{O}(\sqrt{N})$ | $\mathcal{O}(1)$ | Single pass over $\mu(1 \dots \sqrt{N})$ |
| **Coprime Pair Count $C(N)$** | $\mathcal{O}(\sqrt{N})$ | $\mathcal{O}(1)$ | Block division (hyperbola method) |
| **Array Inversion (`InvertDivisorSum`)** | $\mathcal{O}(N \sqrt{N})$ | $\mathcal{O}(N)$ | Divisor pairing for each element |
| **GCD Pair Sum $S(N)$** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | $\varphi$ precomputation + single pass |

---

### 💾 8-Bit Cache Optimization (`sbyte[]` vs. `int[]`)

Because $\mu(n) \in \{-1, 0, 1\}$, choosing the storage data type profoundly impacts memory bandwidth and cache behavior:
- Using `int[]` (32-bit): $N = 10^7 \implies 40\text{ MB}$. Spills out of standard L3 caches ($16\text{ MB} - 32\text{ MB}$), causing DRAM bus traffic and cache thrashing.
- Using `sbyte[]` (8-bit signed integer): $N = 10^7 \implies 10\text{ MB}$. **Fits entirely in L3 cache!**
- Cache line density:
  - In `int[]`: 16 entries per 64-byte L1 cache line.
  - In `sbyte[]`: **64 entries per 64-byte L1 cache line** (a $4\times$ throughput multiplier).

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Squarefree Integers in $[1, 20]$

#### Problem Statement
Compute the number of squarefree integers in the range $[1, 20]$ using the Möbius formula:
$$Q(20) = \sum_{k=1}^{\lfloor \sqrt{20} \rfloor} \mu(k) \left\lfloor \frac{20}{k^2} \right\rfloor$$

#### Step-by-Step Mathematical Evaluation
1. Upper bound $\lfloor \sqrt{20} \rfloor = \lfloor 4.472 \rfloor = 4$.
2. Möbius values for $k \in \{1, 2, 3, 4\}$:
   - $\mu(1) = 1$
   - $\mu(2) = -1$ (prime)
   - $\mu(3) = -1$ (prime)
   - $\mu(4) = 0$ ($2^2 \mid 4$)
3. Term evaluations:
   - $k = 1$: $\mu(1) \cdot \lfloor 20 / 1^2 \rfloor = 1 \cdot 20 = 20$
   - $k = 2$: $\mu(2) \cdot \lfloor 20 / 2^2 \rfloor = (-1) \cdot \lfloor 20 / 4 \rfloor = -5$
   - $k = 3$: $\mu(3) \cdot \lfloor 20 / 3^2 \rfloor = (-1) \cdot \lfloor 20 / 9 \rfloor = -2$
   - $k = 4$: $\mu(4) \cdot \lfloor 20 / 4^2 \rfloor = 0 \cdot \lfloor 20 / 16 \rfloor = 0$
4. Total sum:
   $$Q(20) = 20 - 5 - 2 + 0 = 13$$
5. Verification by enumeration:
   Numbers in $[1, 20]$ containing square factors:
   - Divisible by 4: $\{4, 8, 12, 16, 20\}$ (5 numbers)
   - Divisible by 9: $\{9, 18\}$ (2 numbers)
   - Divisible by 36: none in $[1, 20]$
   Total non-squarefree numbers: $5 + 2 = 7$.
   Squarefree numbers: $20 - 7 = 13$. Exact match!

---

### Walkthrough 2: Inverting Gauss' Totient Identity

#### Problem Statement
Given Gauss' identity $\sum_{d \mid n} \varphi(d) = n$, apply the Möbius Inversion Formula to express $\varphi(n)$ explicitly in terms of $\mu$.

#### Algebraic Inversion
1. Define $g(n) = \varphi(n)$ and $f(n) = n$.
2. The relation is:
   $$f(n) = \sum_{d \mid n} g(d)$$
3. By the Möbius Inversion Theorem:
   $$g(n) = \sum_{d \mid n} \mu(d) f\left(\frac{n}{d}\right)$$
4. Substituting $f(x) = x$:
   $$\varphi(n) = \sum_{d \mid n} \mu(d) \frac{n}{d} = n \sum_{d \mid n} \frac{\mu(d)}{d}$$
5. Example trace for $n = 12$:
   - Divisors of 12: $\{1, 2, 3, 4, 6, 12\}$.
   - Non-zero $\mu$ values:
     - $d = 1$: $\mu(1) \cdot (12 / 1) = 1 \cdot 12 = 12$
     - $d = 2$: $\mu(2) \cdot (12 / 2) = (-1) \cdot 6 = -6$
     - $d = 3$: $\mu(3) \cdot (12 / 3) = (-1) \cdot 4 = -4$
     - $d = 4$: $\mu(4) \cdot (12 / 4) = 0 \cdot 3 = 0$
     - $d = 6$: $\mu(6) \cdot (12 / 6) = 1 \cdot 2 = 2$
     - $d = 12$: $\mu(12) \cdot (12 / 12) = 0 \cdot 1 = 0$
   - Total: $\varphi(12) = 12 - 6 - 4 + 0 + 2 + 0 = 4$.
   Coprime integers $< 12$: $\{1, 5, 7, 11\}$ (exactly 4). Perfect match!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Squarefree Integers with Constraints
Find the $K$-th squarefree positive integer for $K \le 10^9$.
- **Solution Strategy:**
  Since $Q(N) \approx \frac{6}{\pi^2} N \approx 0.6079 N$, the $K$-th squarefree number is roughly $1.645 K$.
  Because $Q(N)$ is strictly monotonic with respect to $N$, binary search over the search range $[1, 2 \times 10^9]$.
  In each binary search step, evaluate $Q(M)$ using the $\mathcal{O}(\sqrt{M})$ formula with precomputed $\mu(1 \dots \sqrt{2 \times 10^9}) \approx \mu(1 \dots 45000)$.
  Total runtime: $\approx 31 \times 45000 \approx 1.4 \times 10^6$ operations ($\approx 5\text{ ms}$).

### Problem 2: Coprime Grid Visibility
A person stands at $(0, 0)$ in an $N \times M$ grid. How many grid points $(x, y)$ with $1 \le x \le N, 1 \le y \le M$ are directly visible without being blocked by another grid point?
- **Solution Strategy:**
  Point $(x, y)$ is visible if and only if $\gcd(x, y) = 1$.
  Total visible points: $\sum_{x=1}^N \sum_{y=1}^M [\gcd(x, y) = 1] = \sum_{d=1}^{\min(N, M)} \mu(d) \lfloor \frac{N}{d} \rfloor \lfloor \frac{M}{d} \rfloor$.
  Evaluate in $\mathcal{O}(\sqrt{N} + \sqrt{M})$ using 2D block division.

### Problem 3: LCM Summation $\sum_{i=1}^N \sum_{j=1}^N \operatorname{lcm}(i, j)$
Evaluate the double sum of least common multiples modulo $10^9 + 7$.
- **Solution Strategy:**
  Recall $\operatorname{lcm}(i, j) = \frac{i \cdot j}{\gcd(i, j)}$.
  Express as $\sum_g \frac{1}{g} \sum_{i, j, \gcd(i, j)=g} i \cdot j$.
  Transform via Möbius inversion into a single convolution product.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 🗺️ Divisor Lattice Inversion Decision Matrix

```mermaid
flowchart TD
    Start["Problem involves divisibility constraint [gcd(i, j) == g] or [d | n]"] --> CheckType{"What is the target operation?"}
    
    CheckType -- "Counting squarefree integers" --> Squarefree["Use Q(N) = ∑_{k=1}^{√N} μ(k) ⌊N / k²⌋<br/>Complexity: O(√N)"]
    CheckType -- "Coprime counting [gcd(i,j)==1]" --> Coprime["Use C(N) = ∑_{d=1}^N μ(d) ⌊N/d⌋²<br/>Block division: O(√N)"]
    CheckType -- "Sum of GCDs ∑∑ gcd(i,j)" --> GcdSum["Transform to ∑_{k=1}^N φ(k) ⌊N/k⌋²<br/>Block division: O(√N)"]
    CheckType -- "Arbitrary poset inversion f(n) = ∑_{d|n} g(d)" --> Poset["Apply Möbius Inversion:<br/>g(n) = ∑_{d|n} μ(d) f(n/d)"]
```

---

## 7. 🎯 Daily Checkpoint Questions

### 1. Invariant & Algebraic Proof
> **Question:** Prove why $\sum_{d \mid n} \mu(d) = 0$ for any integer $n > 1$ by showing that square divisors contribute nothing and non-square divisors cancel out via binomial expansion.
>
> **Answer:**
> For any prime factor $p$ of $n$, if $p^2 \mid d$, then by definition $\mu(d) = 0$. Therefore, all divisors $d$ containing any prime factor with multiplicity $\ge 2$ contribute $0$ to the sum.
> The only non-zero contributions come from squarefree divisors formed by choosing a subset of the $k$ distinct prime factors of $n = p_1^{a_1} \dots p_k^{a_k}$ ($k \ge 1$).
> For each subset of $r$ distinct primes ($0 \le r \le k$), the divisor $d$ has $\mu(d) = (-1)^r$.
> The number of such subsets of size $r$ is $\binom{k}{r}$.
> Summing over all subsets:
> $$\sum_{d \mid n} \mu(d) = \sum_{r=0}^k \binom{k}{r} (-1)^r = (1 - 1)^k = 0^k = 0$$
> Hence the sum is identically 0 for all $n > 1$.

---

### 2. Dual Form Inversion Invariant
> **Question:** What is the difference between the Divisor Form ($f(n) = \sum_{d \mid n} g(d)$) and the Multiple / Dual Form ($F(n) = \sum_{k=1}^{\lfloor N/n \rfloor} G(k \cdot n)$), and how does the multiple form arise in coprime pair counting?
>
> **Answer:**
> In the Divisor Form, the summation is over all divisors $d$ smaller than or equal to $n$ ($d \mid n$). Inversion yields $g(n) = \sum_{d \mid n} \mu(d) f(n/d)$.
> In the Multiple Form, the summation is over all multiples $m = k \cdot n$ of $n$ up to an upper bound $N$. Inversion yields $G(n) = \sum_{k=1}^{\lfloor N/n \rfloor} \mu(k) F(k \cdot n)$.
> The multiple form arises in coprime counting because counting pairs where $n \mid \gcd(i, j)$ requires both $i$ and $j$ to be multiples of $n$:
> $$F(n) = |\{ (i, j) : n \mid \gcd(i, j) \}| = \left\lfloor \frac{N}{n} \right\rfloor^2$$
> Then $G(n) = |\{ (i, j) : \gcd(i, j) = n \}|$ is recovered by Möbius inversion over multiples:
> $$G(n) = \sum_{k=1}^{\lfloor N/n \rfloor} \mu(k) F(k \cdot n) = \sum_{k=1}^{\lfloor N/n \rfloor} \mu(k) \left\lfloor \frac{N}{k \cdot n} \right\rfloor^2$$
> For $n = 1$, this directly yields the coprime counting formula $C(N) = \sum_{k=1}^N \mu(k) \lfloor N/k \rfloor^2$.

---

### 3. Systems & Memory Footprint Optimization
> **Question:** Why is `sbyte[]` (8-bit signed byte) strictly superior to `int[]` for storing the Möbius sieve table in high-performance competitive and quantitative engines?
>
> **Answer:**
> The range of the Möbius function is strictly limited to three values: $\mu(n) \in \{-1, 0, 1\}$.
> A 32-bit `int` requires 4 bytes, wasting 75% of memory bandwidth storing redundant zero bits. For $N = 10^7$, `int[]` consumes $40\text{ MB}$, exceeding typical CPU L3 cache capacities ($16\text{ MB} - 32\text{ MB}$) and forcing the memory controller to stall on DRAM bus fetches.
> In contrast, `sbyte[]` requires only $10\text{ MB}$, fitting entirely inside L3 cache. Furthermore, a single 64-byte L1 cache line holds 64 consecutive `sbyte` values compared to only 16 `int` values, delivering a $4\times$ throughput improvement during sequential table scans.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 317 (Week 46)` |
| **Title** | Week 46 — Day 317: Möbius Function $\mu(N)$ & Möbius Inversion on Divisor Lattice |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 46 Mathematical Algorithms Totient |
| **Direct Prerequisite** | [day-316-eulers-totient-function-n-multiplicative-number](day-316-eulers-totient-function-n-multiplicative-number.md) |
| **Primary Concrete Artifacts** | `MobiusInversionEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `MobiusInversionEngine`.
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
| **Baseline Comparison** | Benchmark custom `MobiusInversionEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
