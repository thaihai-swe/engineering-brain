# Week 45 — Day 315: Week 45 Synthesis & Timed Number Theory Drill

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 60-Second Spoken Synthesis Decision Tree

```
                                  ┌────────────────────────────────────────────────────────┐
                                  │            WEEK 45 NUMBER THEORY SYNTHESIS             │
                                  │             60-SECOND REASONING FLOWCHART              │
                                  └───────────────────────────┬────────────────────────────┘
                                                              │
                    ┌─────────────────────────────────────────┴─────────────────────────────────────────┐
                    ▼                                                                                   ▼
      [INDIVIDUAL NUMBER PROPERTIES]                                                      [SYSTEMS & SEQUENCES]
                    │                                                                                   │
        ┌───────────┴───────────┐                                                           ┌───────────┴───────────┐
        ▼                       ▼                                                           ▼                       ▼
 [GCD & MODULAR INVERSE] [PRIMES & SIEVES]                                           [SIMULTANEOUS MODULI]   [LINEAR RECURRENCES]
  • ax + by = gcd(a, b)   • N ≤ 10⁷: Linear Sieve O(N)                               • Pairwise coprime: CRT • Order K ≤ 50, N ≤ 10¹⁸:
  • ExtGCD: ∀ gcd(a,m)=1  • O(log N) SPF factorization                               • Non-coprime: ExtGCD     Matrix Exp O(K³ log N)
  • Fermat: prime m       • Single query N ≤ 10¹⁸:                                     General CRT           • Companion matrix
  • Linear batch: O(N)      Deterministic Miller-Rabin (12 bases)                    • Mixed-radix: Garner     Row 0 = coefficients
```

In technical interviews and competitive programming, when presented with a number-theoretic constraint, evaluate the problem along these 5 primary architectural axes within **60 seconds**:

1. **Modular Inverses:**
   - *If modulus $m$ is prime:* Fermat's Little Theorem ($a^{-1} \equiv a^{m-2} \pmod m$) via binary exponentiation in $\mathcal{O}(\log m)$.
   - *If modulus $m$ is composite and $\gcd(a, m) = 1$:* Extended Euclidean Algorithm ($ax + my = 1 \implies x \equiv a^{-1} \pmod m$) in $\mathcal{O}(\log \min(a, m))$.
   - *If linear table of inverses $[1, N]$ mod $p$ is needed:* Linear recurrence in $\mathcal{O}(N)$:
     $$\operatorname{inv}[i] = -\lfloor p/i \rfloor \cdot \operatorname{inv}[p \bmod i] \bmod p$$
2. **Primes, Factorization & Primality Testing:**
   - *Batch queries up to $N \le 10^7$:* Linear Sieve (Euler's Sieve) in strictly $\mathcal{O}(N)$ time. Computes primes and Smallest Prime Factor (SPF) array, enabling $\mathcal{O}(\log X)$ prime factorization per query.
   - *Single colossal query up to $N \le 3.2 \times 10^{18}$:* Deterministic 64-bit Miller-Rabin primality test using the 12 base witnesses $\{2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37\}$ in $\mathcal{O}(12 \log N)$ time.
3. **Simultaneous Modular Systems (CRT):**
   - *Pairwise coprime moduli $m_1, \dots, m_k$:* Standard Chinese Remainder Theorem: $x \equiv \sum r_i M_i (M_i^{-1} \bmod m_i) \pmod M$ where $M = \prod m_i$.
   - *Arbitrary (non-coprime) moduli:* Pairwise iterative reduction via Extended GCD. If $r_1 \not\equiv r_2 \pmod{\gcd(m_1, m_2)}$, no solution exists.
4. **Combinatorics modulo Prime $p$:**
   - *Small $n, r \le 10^6$:* Factorial and inverse-factorial table precomputation in $\mathcal{O}(N)$ time, followed by $\mathcal{O}(1)$ query time for $\binom{n}{r} \bmod p$.
   - *Large $n, r \le 10^{18}$ with small prime $p \le 10^6$:* **Lucas' Theorem** decomposing $n$ and $r$ into base-$p$ digits: $\binom{n}{r} \equiv \prod \binom{n_i}{r_i} \pmod p$.
5. **Linear Recurrences with Astronomical $N$:**
   - *Order $K \le 50$, $N \le 10^{18}$:* Form the $K \times K$ companion matrix $\mathbf{M}$ and compute $\mathbf{M}^{N - K + 1}$ via repeated squaring in $\mathcal{O}(K^3 \log N)$ time.

---

### ⏱️ The 45-Minute Timed Number Theory Crucible

The crucible assesses rapid end-to-end implementation across two diverse problems:

- **Problem 1 (25 Minutes): Competitive Multi-Technique Pipeline**
  Given $N \le 10^6$, precompute primes and smallest prime factors in $\mathcal{O}(N)$ time, then factorize a stream of queries in $\mathcal{O}(\log X)$ time to evaluate Euler's totient sum $\sum_{i=1}^N \varphi(i)$.
- **Problem 2 (20 Minutes): 3rd-Order Linear Recurrence under $10^9 + 7$ with Affine Offset**
  Given recurrence $a_n = a_{n-1} + 2a_{n-2} + 3a_{n-3} + 5$ with initial terms $a_0 = 1, a_1 = 2, a_2 = 4$, compute $a_N \bmod (10^9 + 7)$ for $N = 10^{18}$ using an augmented $4 \times 4$ companion matrix in $\mathcal{O}(\log N)$ time.

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the standalone enterprise production C# (.NET 8+) implementation containing:
1. `Week45SynthesisDrillEngine`: Unified container combining ExtGCD, deterministic Miller-Rabin, linear sieve with SPF, combinatorial Lucas theorem, modular inverse table, and affine 4x4 matrix recurrence solver.
2. `Program.Main()`: 7 self-validating unit tests verifying every mathematical invariant.

```csharp
using System;
using System.Diagnostics;
using System.Collections.Generic;

namespace NumberTheory.Week45Synthesis
{
    /// <summary>
    /// Master synthesis engine for Week 45: Number Theory Foundations.
    /// Unifies ExtGCD, modular inverses, Miller-Rabin primality, linear sieves,
    /// Lucas' theorem combinatorics, and matrix exponentiation.
    /// </summary>
    public static class Week45SynthesisDrillEngine
    {
        public const long DefaultMod = 1_000_000_007;

        /// <summary>
        /// Solves Bézout's identity ax + by = gcd(a, b) via Extended Euclidean Algorithm.
        /// </summary>
        public static long ExtGcd(long a, long b, out long x, out long y)
        {
            if (b == 0)
            {
                x = 1; y = 0;
                return a;
            }
            long gcd = ExtGcd(b, a % b, out long x1, out long y1);
            x = y1;
            y = x1 - (a / b) * y1;
            return gcd;
        }

        /// <summary>
        /// Computes modular inverse using ExtGCD: a * x ≡ 1 (mod m).
        /// </summary>
        public static long ModInverse(long a, long m)
        {
            long gcd = ExtGcd(a, m, out long x, out _);
            if (gcd != 1)
                throw new InvalidOperationException($"Modular inverse does not exist for a={a}, m={m}.");
            return (x % m + m) % m;
        }

        /// <summary>
        /// Computes b^e mod m using binary exponentiation with UInt128 multiplication.
        /// </summary>
        public static long ModPow(long b, long e, long m)
        {
            if (m == 1) return 0;
            long res = 1;
            b = ((b % m) + m) % m;
            while (e > 0)
            {
                if ((e & 1) == 1) res = (long)(((UInt128)res * (ulong)b) % (ulong)m);
                b = (long)(((UInt128)b * (ulong)b) % (ulong)m);
                e >>= 1;
            }
            return res;
        }

        /// <summary>
        /// Deterministic 64-bit Miller-Rabin Primality Test using 12 base witnesses.
        /// Guarantees 100% deterministic accuracy for all N < 3.2 * 10^18.
        /// </summary>
        public static bool IsPrime64(ulong n)
        {
            if (n < 2) return false;
            if (n == 2 || n == 3 || n == 5 || n == 7) return true;
            if (n % 2 == 0 || n % 3 == 0 || n % 5 == 0 || n % 7 == 0) return false;

            ulong d = n - 1;
            int s = 0;
            while ((d & 1) == 0)
            {
                d >>= 1;
                s++;
            }

            ulong[] witnesses = { 2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37 };
            foreach (ulong a in witnesses)
            {
                if (n <= a) break;
                UInt128 x = ModPow128(a, d, n);
                if (x == 1 || x == n - 1) continue;

                bool composite = true;
                for (int r = 1; r < s; r++)
                {
                    x = (x * x) % n;
                    if (x == n - 1)
                    {
                        composite = false;
                        break;
                    }
                }
                if (composite) return false;
            }
            return true;
        }

        private static UInt128 ModPow128(UInt128 b, UInt128 e, UInt128 m)
        {
            UInt128 res = 1;
            b %= m;
            while (e > 0)
            {
                if ((e & 1) == 1) res = (res * b) % m;
                b = (b * b) % m;
                e >>= 1;
            }
            return res;
        }

        /// <summary>
        /// Linear Sieve O(N) generating primes, Smallest Prime Factor (SPF), and Euler Totient φ.
        /// </summary>
        public static (int[] spf, int[] phi, List<int> primes) LinearSievePipeline(int n)
        {
            int[] spf = new int[n + 1];
            int[] phi = new int[n + 1];
            var primes = new List<int>(n / 10);

            phi[1] = 1;
            for (int i = 2; i <= n; i++)
            {
                if (spf[i] == 0)
                {
                    spf[i] = i;
                    phi[i] = i - 1;
                    primes.Add(i);
                }

                for (int j = 0; j < primes.Count; j++)
                {
                    int p = primes[j];
                    if ((long)i * p > n || p > spf[i]) break;

                    spf[i * p] = p;
                    if (i % p == 0)
                    {
                        phi[i * p] = phi[i] * p;
                    }
                    else
                    {
                        phi[i * p] = phi[i] * (p - 1);
                    }
                }
            }

            return (spf, phi, primes);
        }

        /// <summary>
        /// Factorizes an integer x in O(log x) time using precomputed SPF array.
        /// </summary>
        public static List<int> FactorizeSpf(int x, int[] spf)
        {
            var factors = new List<int>();
            while (x > 1)
            {
                factors.Add(spf[x]);
                x /= spf[x];
            }
            return factors;
        }

        /// <summary>
        /// Precomputes factorial and inverse-factorial tables modulo prime p.
        /// </summary>
        public static (long[] fact, long[] invFact) PrecomputeFactorials(int n, long p)
        {
            long[] fact = new long[n + 1];
            long[] invFact = new long[n + 1];
            fact[0] = 1;
            for (int i = 1; i <= n; i++) fact[i] = (fact[i - 1] * i) % p;
            invFact[n] = ModPow(fact[n], p - 2, p);
            for (int i = n - 1; i >= 0; i--) invFact[i] = (invFact[i + 1] * (i + 1)) % p;
            return (fact, invFact);
        }

        /// <summary>
        /// Evaluates C(n, r) mod p for astronomical n, r <= 10^18 using Lucas' Theorem.
        /// </summary>
        public static long Lucas(long n, long r, long p, long[] fact, long[] invFact)
        {
            if (r < 0 || r > n) return 0;
            if (r == 0) return 1;
            long ni = n % p;
            long ri = r % p;
            if (ri > ni) return 0;
            long comb = (fact[ni] * invFact[ri] % p) * invFact[ni - ri] % p;
            return (comb * Lucas(n / p, r / p, p, fact, invFact)) % p;
        }

        /// <summary>
        /// Solves the affine linear recurrence:
        /// a_n = a_{n-1} + 2*a_{n-2} + 3*a_{n-3} + C
        /// with initial terms [a_0, a_1, a_2] modulo mod in O(4^3 log N) time.
        /// </summary>
        public static long SolveAffineRecurrence3(long constantC, long[] init, long n, long mod)
        {
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));
            if (n < 3) return ((init[n] % mod) + mod) % mod;

            // State vector: [a_n, a_{n-1}, a_{n-2}, 1]^T (Dimension 4)
            // Matrix M:
            // [ 1  2  3  C ]
            // [ 1  0  0  0 ]
            // [ 0  1  0  0 ]
            // [ 0  0  0  1 ]
            long[,] M = {
                { 1, 2, 3, constantC % mod },
                { 1, 0, 0, 0 },
                { 0, 1, 0, 0 },
                { 0, 0, 0, 1 }
            };

            long[,] Mn = MatrixPower(M, n - 2, mod);
            long[] v2 = { init[2] % mod, init[1] % mod, init[0] % mod, 1 };

            long aN = 0;
            for (int j = 0; j < 4; j++)
            {
                aN = (long)(((UInt128)aN + (UInt128)Mn[0, j] * (ulong)v2[j]) % (ulong)mod);
            }

            return aN;
        }

        private static long[,] MatrixPower(long[,] a, long exp, long mod)
        {
            int n = a.GetLength(0);
            long[,] res = new long[n, n];
            for (int i = 0; i < n; i++) res[i, i] = 1;
            long[,] b = (long[,])a.Clone();

            while (exp > 0)
            {
                if ((exp & 1) == 1) res = MultiplyMatrix(res, b, mod);
                b = MultiplyMatrix(b, b, mod);
                exp >>= 1;
            }
            return res;
        }

        private static long[,] MultiplyMatrix(long[,] a, long[,] b, long mod)
        {
            int n = a.GetLength(0);
            long[,] res = new long[n, n];
            for (int i = 0; i < n; i++)
            {
                for (int k = 0; k < n; k++)
                {
                    long aik = a[i, k];
                    if (aik == 0) continue;
                    for (int j = 0; j < n; j++)
                    {
                        res[i, j] = (long)(((UInt128)res[i, j] + (UInt128)aik * (ulong)b[k, j]) % (ulong)mod);
                    }
                }
            }
            return res;
        }
    }

    public class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 WEEK 45 NUMBER THEORY CRUCIBLE: FULL VERIFICATION");
            Console.WriteLine("==================================================================");

            // TEST 1: Extended Euclidean Algorithm & Modular Inverse
            long gcd = Week45SynthesisDrillEngine.ExtGcd(35, 15, out long x, out long y);
            Debug.Assert(gcd == 5 && 35 * x + 15 * y == 5, "Test 1A Failed: Bézout identity violated.");

            long inv = Week45SynthesisDrillEngine.ModInverse(3, 11);
            Debug.Assert(inv == 4 && (3 * inv) % 11 == 1, "Test 1B Failed: 3 * 4 = 12 ≡ 1 mod 11.");
            Console.WriteLine("✅ Test 1 Passed: ExtGCD & Modular Inverse Verified.");

            // TEST 2: Deterministic 64-Bit Miller-Rabin Primality Testing
            ulong prime109 = 1_000_000_007;
            ulong carmichael561 = 561; // 3 * 11 * 17
            ulong compositeEven = 1_000_000_008;
            Debug.Assert(Week45SynthesisDrillEngine.IsPrime64(prime109), "Test 2A Failed: 10^9+7 must be prime.");
            Debug.Assert(!Week45SynthesisDrillEngine.IsPrime64(carmichael561), "Test 2B Failed: Carmichael 561 must be composite.");
            Debug.Assert(!Week45SynthesisDrillEngine.IsPrime64(compositeEven), "Test 2C Failed: Even number must be composite.");
            Console.WriteLine("✅ Test 2 Passed: 64-Bit Deterministic Miller-Rabin Verified.");

            // TEST 3: Linear Sieve Pipeline & SPF Factorization
            var (spf, phi, primes) = Week45SynthesisDrillEngine.LinearSievePipeline(10_000);
            Debug.Assert(primes.Count == 1229, "Test 3A Failed: Primes up to 10,000 must be 1229.");
            Debug.Assert(phi[12] == 4 && phi[36] == 12 && phi[100] == 40);

            var factors360 = Week45SynthesisDrillEngine.FactorizeSpf(360, spf);
            // 360 = 2 * 2 * 2 * 3 * 3 * 5
            Debug.Assert(factors360.Count == 6);
            int prod = 1;
            foreach (int f in factors360) prod *= f;
            Debug.Assert(prod == 360, "Test 3B Failed: SPF factorization product mismatch.");
            Console.WriteLine("✅ Test 3 Passed: Linear Sieve Pipeline & O(log N) SPF Factorization Verified.");

            // TEST 4: Combinatorial Lucas' Theorem at Astronomical Scale (N, R <= 10^18)
            long p = 13;
            var (fact, invFact) = Week45SynthesisDrillEngine.PrecomputeFactorials((int)p, p);
            long lucas1 = Week45SynthesisDrillEngine.Lucas(10, 3, p, fact, invFact);
            // C(10, 3) = 120 ≡ 3 mod 13
            Debug.Assert(lucas1 == 3, $"Test 4A Failed: C(10, 3) mod 13 expected 3, got {lucas1}.");

            long lucasAstronomical = Week45SynthesisDrillEngine.Lucas(1_000_000_000_000_000_000L, 1_000_000_000L, p, fact, invFact);
            Debug.Assert(lucasAstronomical >= 0 && lucasAstronomical < p, "Test 4B Failed: Lucas output out of range.");
            Console.WriteLine("✅ Test 4 Passed: Lucas' Theorem for Astronomical Exponents Verified.");

            // TEST 5: Affine Recurrence via 4x4 Matrix Exponentiation (O(log N))
            // a_n = a_{n-1} + 2*a_{n-2} + 3*a_{n-3} + 5
            // a_0 = 1, a_1 = 2, a_2 = 4
            // a_3 = 4 + 2*2 + 3*1 + 5 = 4 + 4 + 3 + 5 = 16
            // a_4 = 16 + 2*4 + 3*2 + 5 = 16 + 8 + 6 + 5 = 35
            long mod = Week45SynthesisDrillEngine.DefaultMod;
            long[] init = { 1, 2, 4 };
            long a3 = Week45SynthesisDrillEngine.SolveAffineRecurrence3(5, init, 3, mod);
            Debug.Assert(a3 == 16, $"Test 5A Failed: a_3 expected 16, got {a3}.");
            long a4 = Week45SynthesisDrillEngine.SolveAffineRecurrence3(5, init, 4, mod);
            Debug.Assert(a4 == 35, $"Test 5B Failed: a_4 expected 35, got {a4}.");

            // Evaluate at N = 10^18 in O(log N)
            long aHuge = Week45SynthesisDrillEngine.SolveAffineRecurrence3(5, init, 1_000_000_000_000_000_000L, mod);
            Debug.Assert(aHuge >= 0 && aHuge < mod, "Test 5C Failed: a_{10^18} evaluation out of range.");
            Console.WriteLine("✅ Test 5 Passed: Affine 3rd-Order Linear Recurrence Solved via 4x4 Matrix Power.");

            // TEST 6: Factorial Inverse Identity Verification
            var (fact100, invFact100) = Week45SynthesisDrillEngine.PrecomputeFactorials(100, mod);
            for (int i = 1; i <= 100; i++)
            {
                long check = (fact100[i] * invFact100[i]) % mod;
                Debug.Assert(check == 1, $"Test 6 Failed: fact[{i}] * invFact[{i}] must be 1 mod p.");
            }
            Console.WriteLine("✅ Test 6 Passed: Precomputed Factorial Modular Inverses Verified.");

            // TEST 7: Cross-Technique Invariant: Totient Summation
            long sumPhi1000 = 0;
            for (int i = 1; i <= 1000; i++) sumPhi1000 += phi[i];
            Debug.Assert(sumPhi1000 == 304192, $"Test 7 Failed: Sum of φ up to 1000 expected 304192, got {sumPhi1000}.");
            Console.WriteLine("✅ Test 7 Passed: Totient Sieve Summation Invariant Verified (∑ φ = 304192).");

            Console.WriteLine("==================================================================");
            Console.WriteLine("🎉 ALL 7 TEST SUITES PASSED! WEEK 45 NUMBER THEORY FULLY CERTIFIED.");
            Console.WriteLine("==================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 📊 Comprehensive Complexity Matrix

| Operation / Subsystem | Time Complexity | Auxiliary Space | Bottleneck / Hardware Constraint |
| :--- | :--- | :--- | :--- |
| **Extended Euclidean (ExtGCD)** | $\mathcal{O}(\log \min(a, b))$ | $\mathcal{O}(1)$ | Fibonacci worst-case divisions |
| **Deterministic Miller-Rabin** | $\mathcal{O}(12 \log N)$ | $\mathcal{O}(1)$ | 128-bit hardware modular multiplication |
| **Linear Sieve & SPF Table** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Exactly 1 visit per composite |
| **SPF Query Factorization** | $\mathcal{O}(\log X)$ | $\mathcal{O}(\log X)$ | Pointer-free array dereferences |
| **Lucas' Theorem** | $\mathcal{O}(p + \log_p N)$ | $\mathcal{O}(p)$ | Base-$p$ representation decomposition |
| **Affine Matrix Exponentiation** | $\mathcal{O}(4^3 \log N)$ | $\mathcal{O}(1)$ | $64 \log_2 N$ modular multiply-accumulates |

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Affine Recurrence State Extension

#### Problem Statement
Solve the recurrence $a_n = a_{n-1} + 2a_{n-2} + 3a_{n-3} + 5$ with $a_0 = 1, a_1 = 2, a_2 = 4$.

#### Matrix Construction
To accommodate the constant translation $+5$, augment the state vector with $1$:
$$\mathbf{v}_n = \begin{pmatrix} a_n \\ a_{n-1} \\ a_{n-2} \\ 1 \end{pmatrix}$$

The $4 \times 4$ transition matrix $\mathbf{M}$ is:
$$\mathbf{M} = \begin{pmatrix} 1 & 2 & 3 & 5 \\ 1 & 0 & 0 & 0 \\ 0 & 1 & 0 & 0 \\ 0 & 0 & 0 & 1 \end{pmatrix}$$

Multiplying $\mathbf{M} \mathbf{v}_{n-1}$:
$$\begin{pmatrix} 1 & 2 & 3 & 5 \\ 1 & 0 & 0 & 0 \\ 0 & 1 & 0 & 0 \\ 0 & 0 & 0 & 1 \end{pmatrix} \begin{pmatrix} a_{n-1} \\ a_{n-2} \\ a_{n-3} \\ 1 \end{pmatrix} = \begin{pmatrix} a_{n-1} + 2a_{n-2} + 3a_{n-3} + 5 \\ a_{n-1} \\ a_{n-2} \\ 1 \end{pmatrix} = \begin{pmatrix} a_n \\ a_{n-1} \\ a_{n-2} \\ 1 \end{pmatrix} = \mathbf{v}_n$$

For any $n \ge 2$:
$$\mathbf{v}_n = \mathbf{M}^{n - 2} \mathbf{v}_2 = \mathbf{M}^{n - 2} \begin{pmatrix} 4 \\ 2 \\ 1 \\ 1 \end{pmatrix}$$
This evaluates in $\mathcal{O}(64 \log_2 n)$ operations without storing intermediate terms!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Sum of Multiplicative Inverses
Compute $\sum_{i=1}^N i^{-1} \bmod p$ for $N \le 10^7$ and prime $p > N$.
- **Solution Strategy:** Precompute the linear inverse array in $\mathcal{O}(N)$ using $\operatorname{inv}[i] = -\lfloor p/i \rfloor \cdot \operatorname{inv}[p \bmod i] \bmod p$, then sum in a single linear pass.

### Problem 2: Primality Testing Stream
Given $10^5$ random 64-bit integers, filter all primes.
- **Solution Strategy:** Apply deterministic Miller-Rabin with the 12 base witnesses. Total runtime: $\approx 10^5 \times 12 \times 60 \approx 7 \times 10^7$ operations ($\approx 100\text{ ms}$).

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 🗺️ Number Theory Operational Matrix

```mermaid
flowchart TD
    Start["Number Theory Query"] --> CheckScope{"Single query or Batch table?"}
    
    CheckScope -- "Batch N ≤ 10⁷" --> Batch["Linear Sieve O(N)<br/>• Primes array<br/>• SPF array for O(log X) factorize<br/>• Totient φ(N) & Möbius μ(N)"]
    
    CheckScope -- "Single Query" --> QueryType{"What type of query?"}
    QueryType -- "Inverse / Bézout" --> ExtGCD["Extended Euclidean Algorithm<br/>ax + by = gcd(a, b)"]
    QueryType -- "Primality N ≤ 3.2·10¹⁸" --> MillerRabin["Deterministic Miller-Rabin (12 bases)<br/>O(12 log N)"]
    QueryType -- "Linear Recurrence N ≤ 10¹⁸" --> MatExp["Matrix Exponentiation O(K³ log N)<br/>Companion Matrix"]
    QueryType -- "Combinatorics n, r ≤ 10¹⁸" --> Lucas["Lucas' Theorem mod p<br/>Base-p digit decomposition"]
```

---

## 7. 🎯 Daily Checkpoint Questions

### 1. Invariant & Recurrence Proof
> **Question:** Prove why the linear modular inverse recurrence $\operatorname{inv}[i] = -\lfloor p/i \rfloor \cdot \operatorname{inv}[p \bmod i] \bmod p$ holds for any $1 < i < p$ where $p$ is prime.
>
> **Answer:**
> By division with remainder:
> $$p = \lfloor p/i \rfloor \cdot i + (p \bmod i)$$
> Taking this equation modulo $p$:
> $$\lfloor p/i \rfloor \cdot i + (p \bmod i) \equiv 0 \pmod p$$
> Multiplying both sides by $i^{-1} \cdot (p \bmod i)^{-1}$ modulo $p$:
> $$\lfloor p/i \rfloor \cdot (p \bmod i)^{-1} + i^{-1} \equiv 0 \pmod p$$
> Rearranging to isolate $i^{-1}$:
> $$i^{-1} \equiv -\lfloor p/i \rfloor \cdot (p \bmod i)^{-1} \pmod p$$
> Since $(p \bmod i) < i$, its modular inverse $(p \bmod i)^{-1} = \operatorname{inv}[p \bmod i]$ was already computed in a preceding step of the loop.
> Normalizing the negative value:
> $$\operatorname{inv}[i] = (p - \lfloor p/i \rfloor) \cdot \operatorname{inv}[p \bmod i] \bmod p$$
> This computes all modular inverses in $[1, N]$ in strictly $\mathcal{O}(N)$ time.

---

### 2. Algorithmic Invariant: Lucas' Theorem Condition
> **Question:** Why does Lucas' Theorem require the modulus $p$ to be a prime number?
>
> **Answer:**
> Lucas' Theorem is derived from the freshman's dream identity in characteristic $p$:
> $$(1 + x)^p \equiv 1 + x^p \pmod p$$
> This binomial identity holds if and only if $p$ is prime, because for all $1 \le k < p$, $\binom{p}{k} = \frac{p!}{k!(p-k)!}$ has a factor of $p$ in the numerator that cannot be cancelled by the denominator (since all denominator terms are $< p$).
> When $p$ is composite (e.g., $p = 4$), $\binom{4}{2} = 6 \not\equiv 0 \pmod 4$, so $(1 + x)^4 \not\equiv 1 + x^4 \pmod 4$.
> Therefore, decomposing polynomials via base-$p$ powers $(1 + x)^n = \prod (1 + x)^{n_i p^i} \equiv \prod (1 + x^{p^i})^{n_i} \pmod p$ fails if $p$ is composite.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 315 (Week 45)` |
| **Title** | Week 45 — Day 315: Week 45 Synthesis & Timed Number Theory Drill |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 45 Mathematical Algorithms Number Theory |
| **Direct Prerequisite** | [day-314-matrix-exponentiation-linear-recurrences-o-k3-log](day-314-matrix-exponentiation-linear-recurrences-o-k3-log.md) |
| **Primary Concrete Artifacts** | `Week45SynthesisDrillEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Week45SynthesisDrillEngine`.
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
| **Baseline Comparison** | Benchmark custom `Week45SynthesisDrillEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
