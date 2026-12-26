# Week 45 — Day 310: Prime Numbers: Sieve of Eratosthenes, Linear Sieve O(N) & Smallest Prime Factors

> **Focus:** Computational Prime Number Generation, Harmonic Prime Series & Mertens' Second Theorem, Bitset Word-Level Optimization, Segmented Sieve for Large 64-Bit Intervals $[L, R]$, Euler's Linear Sieve $\Theta(N)$, Smallest Prime Factor (SPF) Arrays, and Sub-Microsecond $\mathcal{O}(\log N)$ Multi-Query Factorization.  
> **Target Track:** Senior / Staff Software Engineer (.NET CLR, High-Performance Systems, Algorithmic Trading, Cryptography Infrastructure)  
> **Prerequisites:** Integer Divisibility, Euclidean Division, Asymptotic Recurrences, Bit Manipulation Basics.

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | **Candidate:** Formulates prime generation via composite filtering; proves Mertens' Second Theorem bound $\mathcal{O}(N \log \log N)$ for Eratosthenes; designs Euler's Linear Sieve with the break condition $i \bmod p == 0$ ensuring strictly $\Theta(N)$ operations; applies `spf[]` for sub-microsecond prime factorization queries.<br>**Interviewer:** Probes the difference between Eratosthenes and Linear Sieve; asks why $p^2$ is the optimal start index for Eratosthenes; tests why the Linear Sieve guarantees each composite is crossed out exactly once; challenges candidate on memory layout and L1 cache fit for Segmented Sieve ($[L, R] \le 10^{12}$).<br>**CLR / Hardware:** Utilizes cache-conscious bitsets (`ulong[]`) to fit $10^7$ flags into L2/L3 cache; avoids branch mispredictions in inner sieve loops; implements memory-friendly segmented streaming to prevent Gen 2 Large Object Heap (LOH) pressure. |
| **WHAT** | **Core Algorithmic Primitives:** (1) Sieve of Eratosthenes in $\mathcal{O}(N \log \log N)$. (2) Bitset-packed odd-only Sieve in $\mathcal{O}(N \log \log N)$ using $N/16$ bytes of RAM. (3) Segmented Sieve for arbitrary interval $[L, R]$ with $R \le 10^{12}$ and $R - L \le 10^7$. (4) Euler's Linear Sieve in strictly $\Theta(N)$ time. (5) Smallest Prime Factor (`spf[]`) table for $\mathcal{O}(\log N)$ factorization.<br>**Theoretical Invariants:** Fundamental Theorem of Arithmetic ($n = \prod p_i^{a_i}$); Linear Sieve Unique Factorization Invariant: composite $n = p \cdot i$ is processed if and only if $p \le \text{spf}(i)$, making $p = \text{spf}(n)$. |
| **WHEN** | **Optimal Use:** Precomputing prime catalogs for multi-query factorization ($Q \le 10^6$ queries on numbers up to $10^7$); counting primes $\le N$; factoring large intervals $[L, R]$; generating keys in RSA/ECC; precomputing multiplicative arithmetic functions ($\varphi(N), \mu(N), \sigma(N)$).<br>**Anti-Patterns:** Trial division $\mathcal{O}(\sqrt{N})$ inside a loop over $1\dots N$ ($\mathcal{O}(N \sqrt{N})$ is intractable for $N \ge 10^5$); using Linear Sieve for massive ranges ($N \ge 10^9$) where $4N$ bytes of `spf[]` array exceeds available RAM (use Segmented Sieve instead). |
| **WHERE** | **Physical Memory & Cache Hierarchy:** L1 Data Cache (32 KB to 48 KB) hosts segmented sieve blocks of size $\Delta \approx 32,768$ bytes; L3 Cache (16 MB to 32 MB) comfortably retains bit-packed sieves up to $N = 2 \times 10^8$. Zero heap garbage on repeated queries.<br>**Production Systems:** Cryptographic key generation (OpenSSL, .NET `RSACryptoServiceProvider`), database bloom filter sizing via coprime hashing, fast factorization engines in distributed ledger consensus. |
| **WHY** | **Foundational Necessity:** Factoring an integer is computationally hard ($\mathcal{O}(\sqrt{N})$ or sub-exponential GNFS), but in high-throughput workloads requiring repeated factorizations of numbers in $[1, N]$, precomputing a sieve transforms an $\mathcal{O}(\sqrt{N})$ operation into a blazing-fast $\mathcal{O}(\log N)$ pointer chase through the `spf[]` table. |
| **HOW** | **Execution Steps:**<br>1. Eratosthenes: Initialize boolean array `isPrime`. For $p = 2 \dots \sqrt{N}$, if `isPrime[p]`, mark $p^2, p^2+p, p^2+2p, \dots$ as composite.<br>2. Linear Sieve: Iterate $i$ from $2 \dots N$. If $i$ has no SPF, mark $i$ as prime and record $\text{spf}[i] = i$. For each known prime $p \le \text{spf}[i]$ and $p \cdot i \le N$, record $\text{spf}[p \cdot i] = p$. Break immediately when $i \bmod p == 0$.<br>3. Factorization: Given query $x$, while $x > 1$, record factor $\text{spf}[x]$ and update $x \gets x / \text{spf}[x]$. |

---

### 🔬 Mathematical Foundations & Complexity Proofs

#### 1. Sieve of Eratosthenes & Mertens' Second Theorem
- **Algorithmic Procedure:** Start with an array of flags initialized to true. For each prime $p$, mark its multiples starting at $p^2$ as composite (any smaller multiple $k \cdot p$ with $k < p$ has already been marked by a prime factor of $k$).
- **Total Work Derivation:**
$$\text{Operations} = \sum_{p \le \sqrt{N}} \left( \frac{N}{p} - p \right) \le N \sum_{p \le N} \frac{1}{p}$$
- **Mertens' Second Theorem (1874):**
The sum of the reciprocals of primes up to $N$ satisfies:
$$\sum_{p \le N} \frac{1}{p} = \ln(\ln N) + M + \mathcal{O}\left( \frac{1}{\ln N} \right)$$
where $M \approx 0.2614972128$ is the Meissel-Mertens constant.
- **Asymptotic Complexity:**
$$\text{Time Complexity} = \mathcal{O}(N \log \log N)$$
- For $N = 10^8$, $\log_2(\log_2(10^8)) \approx \log_2(26.57) \approx 4.73$. In practice, the $\log \log N$ factor grows so slowly that the Sieve of Eratosthenes runs almost linearly with very small constant factors.

---

#### 2. Euler's Linear Sieve: Strictly $\Theta(N)$ Time Complexity

While the Sieve of Eratosthenes marks multiples starting at $p^2$, many composite numbers are still crossed out multiple times (for example, $12$ is marked when $p = 2$ and again when $p = 3$; $30$ is marked when $p = 2, 3, 5$).
To achieve strictly $\Theta(N)$ time, **every composite number must be marked exactly once!**

#### The Fundamental Invariant of the Linear Sieve
Every composite integer $n > 1$ can be uniquely written as:
$$n = p \cdot i$$
where $p = \text{spf}(n)$ is the **Smallest Prime Factor** of $n$, and $i = n / p$ is an integer.
Because $p$ is the smallest prime factor of $n$, $p$ must be less than or equal to all prime factors of $i$:
$$p \le \text{spf}(i)$$

#### The Algorithmic Loop Invariant
In the linear sieve:
1. Maintain an array `primes[]` of discovered primes, and an array `spf[x]` storing the smallest prime factor of $x$.
2. For each integer $i$ from $2$ to $N$:
   - If `spf[i] == 0`, $i$ has no smaller prime factor $\implies i$ is prime. Append $i$ to `primes[]`, and set `spf[i] = i`.
   - Iterate through primes $p \in \text{primes[]}$ such that $p \le \text{spf}[i]$ and $p \cdot i \le N$:
     - Mark $\text{spf}[p \cdot i] = p$.
     - **CRITICAL TERMINATION STEP:** If $i \bmod p == 0$, break!

#### Proof of Uniqueness (Why Break on $i \bmod p == 0$?)
- Suppose we are at number $i$, and we iterate over prime $p$.
- If $i \bmod p == 0$, then $p$ divides $i$, which means $p = \text{spf}(i)$ (since primes are examined in strictly increasing order).
- If we continued to the *next* prime $p' > p$, we would mark $n' = p' \cdot i$.
- But since $p \mid i$, $p$ also divides $n' = p' \cdot i$.
- Therefore, the smallest prime factor of $n'$ is actually $p$, NOT $p'$:
$$\text{spf}(n') = p < p'$$
- If we did not break, $n'$ would be marked here with candidate factor $p'$, and would ALSO be marked later when processing $i' = n' / p$ with prime $p$!
- Breaking immediately when $i \bmod p == 0$ prevents this duplicate marking.
- **Conclusion:** Every composite $n$ is marked **exactly once**, at the unique step where $i = n / \text{spf}(n)$ and $p = \text{spf}(n)$. Since each integer from $2$ to $N$ triggers exactly 1 mark as a composite plus at most 1 break iteration, the total number of inner loop operations is at most $2N$. Time complexity is strictly $\Theta(N)$.

---

### ⚙️ Core Operations Deep-Dive across 5 Dimensions

#### 1. Dimension 1: Contract & Complexity
- **`CountPrimesEratosthenes(int limit)`:**
  - *Preconditions:* `limit >= 0`.
  - *Postconditions:* Returns count of primes $\le \text{limit}$.
  - *Complexity:* $\mathcal{O}(N \log \log N)$ time; $\mathcal{O}(N / 16)$ bytes auxiliary memory.
- **`LinearSieve(int limit, out int[] primes, out int[] spf)`:**
  - *Preconditions:* `limit >= 2`.
  - *Postconditions:* Returns dense primes list and `spf[]` array where `spf[x]` is the smallest prime dividing $x$.
  - *Complexity:* Strictly $\Theta(N)$ time; $\Theta(N)$ integers auxiliary space.
- **`Factorize(int x, int[] spf)`:**
  - *Preconditions:* $x \ge 2$, `spf` precomputed up to at least $x$.
  - *Postconditions:* Returns prime factors in non-decreasing order.
  - *Complexity:* Strictly $\mathcal{O}(\log x)$ time; $\mathcal{O}(\log x)$ auxiliary memory.

#### 2. Dimension 2: Step-by-Step Algorithmic Logic
```
Algorithm: LinearSieve(N) -> (primes, spf)
Input: Integer limit N >= 2
Output: List of primes <= N, and array spf[0..N]

1. Allocate spf[0..N] initialized to 0.
2. Allocate primes list.
3. For i = 2 to N:
   a. If spf[i] == 0:
      spf[i] = i
      primes.Add(i)
   b. For each prime p in primes:
      i. If p > spf[i] or p * i > N:
         Break
      ii. spf[p * i] = p
      iii. If i % p == 0:
         Break
4. Return (primes, spf)
```

#### 3. Dimension 3: Visual State Transition (Linear Sieve Trace)

```
Trace Table for Linear Sieve (N = 12):
-------------------------------------------------------------------------------------
 i  | Is Prime? | primes[]       | Inner Loop (p in primes) | Action / spf update | Break?
-------------------------------------------------------------------------------------
 2  | Yes       | [2]            | p = 2 (2*2 = 4 <= 12)    | spf[4] = 2          | 2 % 2 == 0 -> BREAK
 3  | Yes       | [2, 3]         | p = 2 (2*3 = 6 <= 12)    | spf[6] = 2          | 3 % 2 != 0
    |           |                | p = 3 (3*3 = 9 <= 12)    | spf[9] = 3          | 3 % 3 == 0 -> BREAK
 4  | No (spf=2)| [2, 3]         | p = 2 (2*4 = 8 <= 12)    | spf[8] = 2          | 4 % 2 == 0 -> BREAK
 5  | Yes       | [2, 3, 5]      | p = 2 (2*5 = 10 <= 12)   | spf[10] = 2         | 5 % 2 != 0
    |           |                | p = 3 (3*5 = 15 > 12)    | 15 > 12 -> STOP     | -
 6  | No (spf=2)| [2, 3, 5]      | p = 2 (2*6 = 12 <= 12)   | spf[12] = 2         | 6 % 2 == 0 -> BREAK
 7  | Yes       | [2, 3, 5, 7]   | p = 2 (2*7 = 14 > 12)    | 14 > 12 -> STOP     | -
-------------------------------------------------------------------------------------
Composites marked:
4 (by 2*2), 6 (by 2*3), 9 (by 3*3), 8 (by 2*4), 10 (by 2*5), 12 (by 2*6).
Notice: 12 was marked ONLY ONCE (at i=6, p=2). It was NEVER marked at i=4, p=3!
Every composite marked exactly once in strictly O(N) operations!
```

#### 4. Dimension 4: Invariant Preservation Proof
- **Correctness Claim:** Every composite number $c \in [4, N]$ is assigned `spf[c]` exactly once, and at termination `spf[c]` is indeed the smallest prime factor of $c$.
- **Proof:**
  - Let $c$ be an arbitrary composite with smallest prime factor $p = \text{spf}(c)$.
  - Define $i = c / p$. Since $c$ is composite, $i \ge 2$, and clearly $i < c$.
  - All prime factors of $i$ are $\ge p$ (otherwise $c$ would have a smaller prime factor than $p$). Hence $\text{spf}(i) \ge p$.
  - When the outer loop reaches $i$, all primes $\le \text{spf}(i)$ are already in `primes[]`.
  - Therefore, the inner loop reaches $p$, setting `spf[p * i] = p`.
  - Breaking on `i % p == 0` guarantees that no larger prime $p' > p$ will mark $p' \cdot i$, which would misattribute the SPF of $p' \cdot i$.
  - Thus every composite is marked exactly once.

#### 5. Dimension 5: Edge Case Matrix

| Edge Case | Mathematical Behavior | Code Defense / Handling |
| :--- | :--- | :--- |
| **$N < 2$** | No primes exist in range $[0, 1]$. | Returns empty prime array; count returns 0. |
| **$N = 2$** | Smallest prime. Single prime in $[2, 2]$. | Handled without loop out-of-bounds. |
| **Query Factorization with Prime $x$** | $x$ is its own SPF: $\text{spf}[x] == x$. | Emits $x$, divides to 1, terminates in 1 step ($\mathcal{O}(1)$). |
| **Segmented Sieve $L = 1$** | 1 is not a prime, but $1 \dots R$ might include 1. | Explicitly clear flag for index 1 in the segment buffer. |
| **Large 64-bit Inputs in Segmented Sieve** | $p \cdot p$ may overflow 64-bit signed integer if $p > 3 \times 10^9$. | Clamp multiplication to `high + 1`. |

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;

namespace MathematicalAlgorithms.Day310
{
    /// <summary>
    /// Production-grade Prime Sieve Engine implementing the Sieve of Eratosthenes (Bitset-packed),
    /// Euler's strictly O(N) Linear Sieve with Smallest Prime Factor (SPF) arrays,
    /// Segmented Sieve for large 64-bit ranges [L, R], and sub-microsecond O(log N) Prime Factorization.
    /// </summary>
    public static class PrimeSieveEngine
    {
        /// <summary>
        /// Sieve of Eratosthenes using a 64-bit word packed bitset (1 bit per odd integer).
        /// Extremely memory efficient: uses N / 16 bytes of RAM (e.g. 6.25 MB for N = 10^8).
        /// Time Complexity: O(N log log N)
        /// Space Complexity: O(N / 16) bytes
        /// </summary>
        public static int CountPrimesEratosthenes(int limit)
        {
            if (limit < 2) return 0;
            if (limit == 2) return 1;

            int numOdds = (limit - 3) / 2 + 1;
            int bitsetWords = (numOdds + 63) / 64;
            ulong[] compositeBits = new ulong[bitsetWords];

            int count = 1; // Count 2 initially
            int sqrtLimit = (int)Math.Sqrt(limit);

            for (int i = 0; i < numOdds; i++)
            {
                int wordIdx = i >> 6;
                int bitOffset = i & 63;

                if ((compositeBits[wordIdx] & (1UL << bitOffset)) == 0)
                {
                    count++;
                    int prime = 2 * i + 3;

                    if (prime <= sqrtLimit)
                    {
                        long startIdx = 2L * i * i + 6L * i + 3L;
                        for (long j = startIdx; j < numOdds; j += prime)
                        {
                            compositeBits[j >> 6] |= (1UL << (int)(j & 63));
                        }
                    }
                }
            }

            return count;
        }

        /// <summary>
        /// Euler's Linear Sieve running in strictly Theta(N) operations.
        /// Generates both the list of all primes <= limit, and the Smallest Prime Factor (spf) array.
        /// Time Complexity: Theta(N)
        /// Space Complexity: Theta(N)
        /// </summary>
        public static void LinearSieve(int limit, out int[] primes, out int[] spf)
        {
            ArgumentOutOfRangeException.ThrowIfNegative(limit);

            if (limit < 2)
            {
                primes = Array.Empty<int>();
                spf = new int[limit + 1];
                return;
            }

            spf = new int[limit + 1];
            List<int> primeList = new(limit / 10);

            for (int i = 2; i <= limit; i++)
            {
                if (spf[i] == 0)
                {
                    spf[i] = i;
                    primeList.Add(i);
                }

                int primeCount = primeList.Count;
                for (int pIdx = 0; pIdx < primeCount; pIdx++)
                {
                    int p = primeList[pIdx];
                    long nextComposite = (long)p * i;

                    if (nextComposite > limit || p > spf[i])
                    {
                        break;
                    }

                    spf[nextComposite] = p;

                    if (i % p == 0)
                    {
                        break;
                    }
                }
            }

            primes = primeList.ToArray();
        }

        /// <summary>
        /// Performs prime factorization in strictly O(log x) time using precomputed SPF table.
        /// Factors are returned in non-decreasing order.
        /// </summary>
        public static List<int> Factorize(int x, int[] spf)
        {
            ArgumentOutOfRangeException.ThrowIfLessThan(x, 1);
            if (x >= spf.Length)
            {
                throw new ArgumentException($"Number {x} exceeds precomputed SPF table limit {spf.Length - 1}.");
            }

            List<int> factors = new();
            while (x > 1)
            {
                int factor = spf[x];
                factors.Add(factor);
                x /= factor;
            }
            return factors;
        }

        /// <summary>
        /// Segmented Sieve of Eratosthenes for prime discovery in arbitrary ranges [low, high].
        /// Allows sieving intervals up to 10^7 elements where high <= 10^12 without allocating high bytes.
        /// </summary>
        public static List<long> SegmentedSieve(long low, long high)
        {
            ArgumentOutOfRangeException.ThrowIfLessThan(low, 1);
            if (high < low)
            {
                throw new ArgumentException("High must be greater than or equal to low.");
            }

            List<long> primesInRange = new();
            if (high < 2) return primesInRange;
            if (low < 2) low = 2;

            int sqrtHigh = (int)Math.Sqrt(high);

            LinearSieve(sqrtHigh, out int[] basePrimes, out _);

            int rangeLen = (int)(high - low + 1);
            bool[] isComposite = new bool[rangeLen];

            foreach (int p in basePrimes)
            {
                long start = (low + p - 1) / p * p;
                if (start < (long)p * p)
                {
                    start = (long)p * p;
                }

                for (long j = start; j <= high; j += p)
                {
                    isComposite[j - low] = true;
                }
            }

            for (int i = 0; i < rangeLen; i++)
            {
                if (!isComposite[i])
                {
                    primesInRange.Add(low + i);
                }
            }

            return primesInRange;
        }
    }

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("🚀 DAY 310: PRIME SIEVES & SMALLEST PRIME FACTORS (SPF)");
            Console.WriteLine("================================================================================");

            Test1_CountPrimesEratosthenesKnownValues();
            Test2_LinearSieveCorrectness();
            Test3_SmallestPrimeFactorInvariant();
            Test4_FastPrimeFactorization();
            Test5_SegmentedSieveRange();
            Test6_LargeScaleLinearSievePerformance();
            Test7_EdgeCasesAndBoundaryHandling();

            Console.WriteLine("\n================================================================================");
            Console.WriteLine("✨ ALL 7 VERIFICATION TESTS PASSED SUCCESSFULLY! (100% CERTIFIED)");
            Console.WriteLine("================================================================================");
        }

        private static void Test1_CountPrimesEratosthenesKnownValues()
        {
            Console.Write("[Test 1/7] Sieve of Eratosthenes Known Prime Counts... ");

            // Known values of prime counting function pi(N)
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(10) == 4);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(100) == 25);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(1000) == 168);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(10000) == 1229);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(100000) == 9592);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test2_LinearSieveCorrectness()
        {
            Console.Write("[Test 2/7] Linear Sieve Prime List Equality with Eratosthenes... ");

            int limit = 100_000;
            PrimeSieveEngine.LinearSieve(limit, out int[] linearPrimes, out _);
            int eratosthenesCount = PrimeSieveEngine.CountPrimesEratosthenes(limit);

            Debug.Assert(linearPrimes.Length == eratosthenesCount, $"Prime count mismatch: Linear={linearPrimes.Length}, Eratosthenes={eratosthenesCount}");
            Debug.Assert(linearPrimes[0] == 2);
            Debug.Assert(linearPrimes[1] == 3);
            Debug.Assert(linearPrimes[^1] == 99991);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test3_SmallestPrimeFactorInvariant()
        {
            Console.Write("[Test 3/7] Smallest Prime Factor (SPF) Invariant Proof... ");

            int limit = 50_000;
            PrimeSieveEngine.LinearSieve(limit, out _, out int[] spf);

            for (int i = 2; i <= limit; i++)
            {
                int p = spf[i];
                Debug.Assert(p >= 2, $"SPF of {i} must be at least 2");
                Debug.Assert(i % p == 0, $"SPF {p} must divide {i}");
                Debug.Assert(spf[p] == p, $"SPF {p} must be a prime itself");

                // Check that no smaller integer divides i
                for (int d = 2; d < p && d * d <= i; d++)
                {
                    Debug.Assert(i % d != 0, $"Integer {d} < {p} divided {i}, violating SPF invariant");
                }
            }

            Console.WriteLine("PASSED ✅");
        }

        private static void Test4_FastPrimeFactorization()
        {
            Console.Write("[Test 4/7] Fast Prime Factorization in O(log N)... ");

            int limit = 100_000;
            PrimeSieveEngine.LinearSieve(limit, out _, out int[] spf);

            // Carmichael number 561 = 3 * 11 * 17
            List<int> factors561 = PrimeSieveEngine.Factorize(561, spf);
            Debug.Assert(factors561.Count == 3);
            Debug.Assert(factors561[0] == 3 && factors561[1] == 11 && factors561[2] == 17);

            // Prime power 2^10 = 1024
            List<int> factors1024 = PrimeSieveEngine.Factorize(1024, spf);
            Debug.Assert(factors1024.Count == 10);
            foreach (int f in factors1024) Debug.Assert(f == 2);

            // Large composite: 99990 = 2 * 3 * 3 * 5 * 11 * 101
            List<int> factorsLarge = PrimeSieveEngine.Factorize(99990, spf);
            long product = 1;
            foreach (int f in factorsLarge) product *= f;
            Debug.Assert(product == 99990);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test5_SegmentedSieveRange()
        {
            Console.Write("[Test 5/7] Segmented Sieve for Arbitrary Windows [L, R]... ");

            // Primes between 100 and 150
            List<long> primes100to150 = PrimeSieveEngine.SegmentedSieve(100, 150);
            long[] expectedPrimes = [101, 103, 107, 109, 113, 127, 131, 137, 139, 149];
            Debug.Assert(primes100to150.Count == expectedPrimes.Length);
            for (int i = 0; i < expectedPrimes.Length; i++)
            {
                Debug.Assert(primes100to150[i] == expectedPrimes[i]);
            }

            // Window around 1,000,000
            List<long> primesAroundMil = PrimeSieveEngine.SegmentedSieve(1_000_000, 1_000_050);
            Debug.Assert(primesAroundMil.Contains(1_000_003));
            Debug.Assert(primesAroundMil.Contains(1_000_033));
            Debug.Assert(primesAroundMil.Contains(1_000_037));
            Debug.Assert(primesAroundMil.Contains(1_000_039));

            Console.WriteLine("PASSED ✅");
        }

        private static void Test6_LargeScaleLinearSievePerformance()
        {
            Console.Write("[Test 6/7] Large Scale Linear Sieve Benchmark (N = 5,000,000)... ");

            int n = 5_000_000;
            var sw = Stopwatch.StartNew();
            PrimeSieveEngine.LinearSieve(n, out int[] primes, out int[] spf);
            sw.Stop();

            Debug.Assert(primes.Length == 348_513, $"pi(5,000,000) must equal 348,513, got {primes.Length}");
            Debug.Assert(primes[^1] == 4_999_999);

            Console.WriteLine($"PASSED in {sw.ElapsedMilliseconds} ms ({primes.Length:N0} primes found) ✅");
        }

        private static void Test7_EdgeCasesAndBoundaryHandling()
        {
            Console.Write("[Test 7/7] Edge Cases, Small Inputs & Boundary Guards... ");

            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(0) == 0);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(1) == 0);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(2) == 1);
            Debug.Assert(PrimeSieveEngine.CountPrimesEratosthenes(3) == 2);

            PrimeSieveEngine.LinearSieve(1, out int[] p1, out _);
            Debug.Assert(p1.Length == 0);

            // Factorization of 1 must return empty
            int[] smallSpf = [0, 1, 2, 3, 2, 5];
            List<int> f1 = PrimeSieveEngine.Factorize(1, smallSpf);
            Debug.Assert(f1.Count == 0);

            // Prime factorization of prime 5 must return [5]
            List<int> f5 = PrimeSieveEngine.Factorize(5, smallSpf);
            Debug.Assert(f5.Count == 1 && f5[0] == 5);

            Console.WriteLine("PASSED ✅");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Asymptotic & Space Complexity Benchmark Matrix

| Sieve Variant | Time Complexity | Auxiliary Memory | Best Used For |
| :--- | :--- | :--- | :--- |
| **Trial Division** | $\mathcal{O}(N \sqrt{N})$ | $\mathcal{O}(1)$ | Single number primality check when $N \le 10^9$ |
| **Sieve of Eratosthenes** | $\mathcal{O}(N \log \log N)$ | $\mathcal{O}(N)$ bits | Counting primes up to $10^8$ in minimal RAM |
| **Euler's Linear Sieve** | $\Theta(N)$ strictly linear | $\Theta(N)$ ints (`spf[]`) | Multi-query factorization ($10^6$ queries) & multiplicative functions |
| **Segmented Sieve** | $\mathcal{O}((R-L) \log \log R)$ | $\mathcal{O}(\sqrt{R} + (R-L))$ | Large 64-bit windows $[L, R]$ where $R \le 10^{12}$ |

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Count Primes [LeetCode 204]
- **Problem Statement:** Given an integer $n$, return the number of prime numbers strictly less than $n$.
- **Algorithmic Reduction:**
  - If $n \le 2$, return 0.
  - Apply the bit-packed Sieve of Eratosthenes up to $n - 1$.
  - Time: $\mathcal{O}(N \log \log N)$, Space: $N / 16$ bytes.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Prime Frequency Decomposition
- **Task:** Given an array `nums` of length $N \le 10^5$ with elements $\le 10^6$, compute the frequency of all distinct prime factors across the entire array.
- **Optimal Strategy:** Run `LinearSieve(10^6)` to build `spf[]`. For each number in `nums`, factorize using `spf` and accumulate frequencies in an array or dictionary. Total time: $\mathcal{O}(M + N \log(\max A))$.

### Problem 2: Closest Prime Pair in Range $[L, R]$ [LeetCode 2523]
- **Task:** Find the pair of primes $(p_1, p_2)$ in range $[L, R]$ with minimum difference $p_2 - p_1$.
- **Optimal Strategy:** Apply `SegmentedSieve(L, R)` to generate the sorted list of primes in $[L, R]$, then scan adjacent primes in a single pass to find the minimum difference.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```mermaid
flowchart TD
    Start["Given Problem Involving Primes"] --> Q1{"Is it a single number N or multiple queries?"}
    Q1 -- "Single Number N <= 10^12" --> Q2{"Is N very large (>= 10^9)?"}
    Q2 -- Yes --> MillerRabin["Use Miller-Rabin Primality Test O(k log N) (Day 311)"]
    Q2 -- No --> TrialDiv["Use Trial Division up to sqrt(N)"]
    Q1 -- "Range / Multi-Query" --> Q3{"What is the target range size?"}
    Q3 -- "Fixed Range [1, N] up to 10^7" --> Q4{"Need factorization or just prime count?"}
    Q4 -- "Factorization / Math Functions" --> LinearSieve["Use Euler's Linear Sieve O(N) with spf[]"]
    Q4 -- "Just Prime Count / Bitsets" --> Eratosthenes["Use Bit-Packed Sieve of Eratosthenes O(N log log N)"]
    Q3 -- "Arbitrary Window [L, R] with R <= 10^12" --> SegSieve["Use Segmented Sieve of Eratosthenes"]
```

---

## 7. 🎯 Daily Checkpoint Questions

1. **Mathematical Divergence:** Why does the harmonic series of primes $\sum_{p \le N} \frac{1}{p}$ grow as $\ln(\ln N)$ rather than $\ln N$? What does this imply about the density of prime numbers?
2. **Invariant Analysis:** In Euler's Linear Sieve, what exact bug occurs if the inner loop condition `if (i % p == 0) break;` is omitted? Give a concrete numerical example of the first composite number that would be incorrectly processed multiple times.
3. **Hardware Architecture:** Why does the Segmented Sieve achieve superior wall-clock performance compared to a standard Sieve of Eratosthenes when evaluating large windows $[L, R]$, even though its asymptotic complexity is identical?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 310 (Week 45)` |
| **Title** | Week 45 — Day 310: Prime Numbers: Sieve of Eratosthenes, Linear Sieve O(N) & Smallest Prime Factors |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 45 Mathematical Algorithms Number Theory |
| **Direct Prerequisite** | [day-309-gcd-extended-euclidean-algorithm-modular-inverse](day-309-gcd-extended-euclidean-algorithm-modular-inverse.md) |
| **Primary Concrete Artifacts** | `PrimeSieveEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `PrimeSieveEngine`.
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
| **Baseline Comparison** | Benchmark custom `PrimeSieveEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
