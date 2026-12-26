# Week 46 — Day 316: Euler's Totient Function $\varphi(N)$ & Multiplicative Number Theory

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Framework Analysis

```
                              ┌────────────────────────────────────────┐
                              │       EULER'S TOTIENT FUNCTION φ(N)    │
                              │    & MULTIPLICATIVE NUMBER THEORY      │
                              └──────────────────┬─────────────────────┘
                                                 │
            ┌───────────────────────────┬────────┴────────────┬────────────────────────────┐
            ▼                           ▼                     ▼                            ▼
     [WHO / AUDIENCE]            [WHAT / CORE]          [WHEN TO USE]                [WHERE / MEMORY]
  • Staff Cryptographers      • Order of (ℤ/Nℤ)ˣ     • Coprime counting           • Contiguous int[]
  • Security Engineers        • Euler Product Formula• Huge exponent mod m        • 40 MB for N = 10⁷
  • Competitive Programmers   • Linear Sieve O(N)    • RSA Key Pair (e, d)        • Zero L3 cache stalls
                              • Euler's Theorem      • Primitive roots            • SIMD bitset primes
                                                 │
                                                 ├─────────────────────────────────────────┐
                                                 ▼                                         ▼
                                          [WHY IT MATTERS]                           [HOW IT WORKS]
                                    • Foundation of Public-Key Crypto           • Multiplicative: φ(mn)=φ(m)φ(n)
                                    • Generalizes Fermat's Little Theorem       • φ(p^k) = p^k - p^{k-1}
                                    • Solves power towers a^{b^c} mod m         • Linear sieve updates via SPF
                                    • Gauss invariant: ∑_{d|n} φ(d) = n         • Generalized power reduction
```

#### 1. WHO
- **The Staff Security Engineer / Cryptographer:** Applies Euler's totient function to construct the RSA public-key trapdoor permutation, deriving private decryption exponents $d \equiv e^{-1} \pmod{\varphi(n)}$ and determining cyclic subgroup orders in finite fields.
- **The Competitive Programmer:** Employs the Euler product formula for fast $\mathcal{O}(\sqrt{N})$ factorizations, the $\mathcal{O}(N)$ linear totient sieve for precomputing prefix tables up to $10^7$, and generalized power reduction for evaluating power towers ($a^{b^{c \dots}} \bmod m$) with non-coprime bases.
- **The Hardware Subsystem:** Processes contiguous primitive arrays (`int[] phi`) using sequential L1 cache line bursts (64 bytes = 16 32-bit integers per cache line), eliminating pointer indirection and GC allocation overhead.

#### 2. WHAT
- **Euler's Totient Function $\varphi(N)$:** Counts the number of positive integers $k \in \{1, 2, \dots, N\}$ that are coprime to $N$ ($\gcd(k, N) = 1$):
  $$\varphi(N) = |\{ k \in \{1, \dots, N\} : \gcd(k, N) = 1 \}|$$
- **Algebraic Meaning:** $\varphi(N)$ is the order of the multiplicative group of units modulo $N$:
  $$|(\mathbb{Z}/N\mathbb{Z})^\times| = \varphi(N)$$
- **Euler's Product Formula:** For prime factorization $N = p_1^{a_1} p_2^{a_2} \cdots p_k^{a_k}$:
  $$\varphi(N) = N \prod_{p \mid N} \left(1 - \frac{1}{p}\right) = \prod_{i=1}^k p_i^{a_i - 1}(p_i - 1)$$
- **Multiplicative Arithmetic Function:** A function $f: \mathbb{N} \to \mathbb{C}$ such that:
  $$\gcd(m, n) = 1 \implies f(m \cdot n) = f(m) \cdot f(n)$$
  $\varphi$ is multiplicative, but **not completely multiplicative** (since $\varphi(p^2) = p(p-1) \ne \varphi(p)^2 = (p-1)^2$).
- **Gauss' Divisor Sum Theorem:** The sum of totient values across all positive divisors of $N$ equals $N$:
  $$\sum_{d \mid N} \varphi(d) = N$$
- **Euler's Totient Theorem:** For any integer $a$ coprime to $m$ ($\gcd(a, m) = 1$):
  $$a^{\varphi(m)} \equiv 1 \pmod m$$
- **Generalized Euler Power Reduction:** When $\gcd(a, m) > 1$ and exponent $b \ge \varphi(m)$:
  $$a^b \equiv a^{(b \bmod \varphi(m)) + \varphi(m)} \pmod m$$

#### 3. WHEN
- **When to Use Euler's Totient:**
  - Finding the order of units in modular arithmetic.
  - Reducing astronomical exponents $a^B \bmod m$ where $B$ is given as a string, array, or power tower ($a^{b^c}$).
  - RSA key generation: Computing private exponent $d$ from public exponent $e$ such that $e \cdot d \equiv 1 \pmod{\varphi(n)}$.
  - Determining whether primitive roots exist modulo $n$ (primitive roots exist iff $n \in \{1, 2, 4, p^k, 2p^k\}$ for odd prime $p$).
  - Solving coprime pairs counting: $\sum_{i=1}^N \sum_{j=1}^N [\gcd(i, j) = 1] = 2 \sum_{k=1}^N \varphi(k) - 1$.
- **When NOT to Use Euler's Totient:**
  - When $m$ is prime: Euler's theorem degenerates to Fermat's Little Theorem ($a^{p-1} \equiv 1 \pmod p$), which is simpler.
  - When computing discrete logarithms for large composites: Index calculus or Pohlig-Hellman requires deeper prime factorization structures.

#### 4. WHERE
- **Memory Architecture & Cache Locality:**
  - Precomputing $\varphi$ for $N \le 10^7$ requires an `int[]` array of size $10^7 \times 4\text{ bytes} \approx 40\text{ MB}$, which fits comfortably into L3 cache on modern server and desktop CPUs.
  - The linear sieve access pattern visits each composite $i \cdot p$ exactly once, maximizing spatial cache locality.
- **Production Systems:**
  - TLS / SSL cryptographic handshakes (RSA / Diffie-Hellman parameter generation).
  - High-frequency financial trading systems performing cyclic phase alignments and discrete Fourier hashing.

#### 5. WHY
- **Unlocking Non-Prime Modular Exponentiation:** Fermat's Little Theorem fails when the modulus is composite. Euler's theorem provides the universal algebraic identity governing all finite rings $\mathbb{Z}/m\mathbb{Z}$.
- **Taming Colossal Exponents:** Evaluating $a^{b^{c}} \bmod m$ naively is impossible because $b^c$ overflows any integer register. By applying Euler's reduction recursively:
  $$b^c \pmod{\varphi(m)} \implies c \pmod{\varphi(\varphi(m))}$$
  the tower collapses logarithmically!

#### 6. HOW
- **The Linear Sieve Engineering Paradigm:**
  To compute $\varphi(i)$ for all $i \in [1, N]$ in strictly $\mathcal{O}(N)$ time:
  1. If $i$ is prime: $\varphi(i) = i - 1$.
  2. For every prime $p \le \text{SPF}[i]$:
     - If $p \mid i$: $p$ is already among the prime factors of $i$. The factor $(1 - 1/p)$ was already incorporated in $\varphi(i)$. Thus $\varphi(i \cdot p) = \varphi(i) \cdot p$.
     - If $p \nmid i$: $p$ is coprime to $i$. By the multiplicative property, $\varphi(i \cdot p) = \varphi(i) \cdot \varphi(p) = \varphi(i) \cdot (p - 1)$.

---

### 📐 Rigorous Proofs & Mathematical Foundations

#### 1. Proof of the Euler Product Formula via Inclusion-Exclusion (PIE)

Let the prime factorization of $N$ be:
$$N = p_1^{a_1} p_2^{a_2} \cdots p_k^{a_k}$$

An integer $x \in \{1, \dots, N\}$ is coprime to $N$ if and only if $\gcd(x, N) = 1$, which is equivalent to saying that $x$ is not divisible by any prime $p_i$ for $i \in \{1, \dots, k\}$.

Let $S = \{1, 2, \dots, N\}$. For each prime $p_i$, define the set $A_i$ of multiples of $p_i$ in $S$:
$$A_i = \{ x \in S : p_i \mid x \}$$
The cardinality of $A_i$ is:
$$|A_i| = \frac{N}{p_i}$$

Similarly, for any distinct primes $p_i, p_j$:
$$|A_i \cap A_j| = \frac{N}{p_i p_j}$$
and for any subset of distinct primes $p_{i_1}, \dots, p_{i_r}$:
$$|A_{i_1} \cap \dots \cap A_{i_r}| = \frac{N}{p_{i_1} p_{i_2} \cdots p_{i_r}}$$

The set of integers in $S$ coprime to $N$ is the complement of the union of all $A_i$:
$$\varphi(N) = \left| S \setminus \bigcup_{i=1}^k A_i \right|$$

By the **Principle of Inclusion-Exclusion**:
$$\left| \bigcup_{i=1}^k A_i \right| = \sum_{1 \le i \le k} |A_i| - \sum_{1 \le i < j \le k} |A_i \cap A_j| + \sum_{1 \le i < j < l \le k} |A_i \cap A_j \cap A_l| - \dots + (-1)^{k-1} |A_1 \cap \dots \cap A_k|$$

Therefore:
$$\varphi(N) = N - \sum_{i} \frac{N}{p_i} + \sum_{i < j} \frac{N}{p_i p_j} - \sum_{i < j < l} \frac{N}{p_i p_j p_l} + \dots + (-1)^k \frac{N}{p_1 \dots p_k}$$

Factoring out $N$:
$$\varphi(N) = N \left( 1 - \sum \frac{1}{p_i} + \sum \frac{1}{p_i p_j} - \dots + (-1)^k \frac{1}{p_1 \dots p_k} \right)$$

Recognizing the algebraic expansion of the product:
$$\prod_{i=1}^k \left( 1 - \frac{1}{p_i} \right) = 1 - \sum \frac{1}{p_i} + \sum \frac{1}{p_i p_j} - \dots + (-1)^k \frac{1}{p_1 \dots p_k}$$

We arrive directly at Euler's Product Formula:
$$\varphi(N) = N \prod_{p \mid N} \left( 1 - \frac{1}{p} \right) \quad \blacksquare$$

---

#### 2. Proof of Multiplicativity: $\gcd(m, n) = 1 \implies \varphi(mn) = \varphi(m)\varphi(n)$

Let $m$ and $n$ be positive coprime integers: $\gcd(m, n) = 1$.
Then $m$ and $n$ share no common prime factors.
Let the prime factors of $m$ be $P_m = \{p_1, \dots, p_r\}$ and the prime factors of $n$ be $P_n = \{q_1, \dots, q_s\}$.
Since $\gcd(m, n) = 1$, $P_m \cap P_n = \emptyset$.
The prime factors of $mn$ are precisely $P_m \cup P_n$.

Applying the Euler Product Formula to $mn$:
$$\varphi(mn) = (mn) \prod_{p \in P_m \cup P_n} \left( 1 - \frac{1}{p} \right)$$
Because $P_m$ and $P_n$ are disjoint:
$$\prod_{p \in P_m \cup P_n} \left( 1 - \frac{1}{p} \right) = \left( \prod_{p \in P_m} \left( 1 - \frac{1}{p} \right) \right) \left( \prod_{q \in P_n} \left( 1 - \frac{1}{q} \right) \right)$$
Regrouping:
$$\varphi(mn) = \left( m \prod_{p \in P_m} \left( 1 - \frac{1}{p} \right) \right) \cdot \left( n \prod_{q \in P_n} \left( 1 - \frac{1}{q} \right) \right) = \varphi(m) \cdot \varphi(n) \quad \blacksquare$$

---

#### 3. Proof of Gauss' Divisor Sum Identity: $\sum_{d \mid N} \varphi(d) = N$

Consider the set of integers $S = \{1, 2, \dots, N\}$.
For each integer $k \in S$, the greatest common divisor $\gcd(k, N)$ is a divisor of $N$.
Let $d$ be any positive divisor of $N$ ($d \mid N$).
Define the set $C_d$ of integers in $S$ whose greatest common divisor with $N$ is $d$:
$$C_d = \{ k \in \{1, 2, \dots, N\} : \gcd(k, N) = d \}$$

Since every integer $k \in \{1, \dots, N\}$ has a unique greatest common divisor with $N$, the sets $C_d$ partition $S$:
$$S = \bigcup_{d \mid N} C_d \implies |S| = \sum_{d \mid N} |C_d| = N$$

Now we determine the cardinality $|C_d|$:
$$k \in C_d \iff \gcd(k, N) = d \iff \gcd\left(\frac{k}{d}, \frac{N}{d}\right) = 1$$
Let $k' = k/d$. Since $1 \le k \le N$, we have $1 \le k' \le N/d$.
Thus, $|C_d|$ is the number of integers $k' \in \{1, \dots, N/d\}$ that are coprime to $N/d$.
By definition of the totient function:
$$|C_d| = \varphi\left(\frac{N}{d}\right)$$

Substituting into the partition sum:
$$\sum_{d \mid N} \varphi\left(\frac{N}{d}\right) = N$$
As $d$ runs over all positive divisors of $N$, $N/d$ also runs over all positive divisors of $N$ in reverse order.
Therefore:
$$\sum_{d \mid N} \varphi(d) = N \quad \blacksquare$$

---

#### 4. Proof of Euler's Totient Theorem: $a^{\varphi(m)} \equiv 1 \pmod m$

Let $R = \{r_1, r_2, \dots, r_{\varphi(m)}\}$ be the set of all positive integers less than $m$ that are coprime to $m$ (the **reduced residue system modulo $m$**).
Let $a$ be an integer coprime to $m$: $\gcd(a, m) = 1$.
Multiply each element of $R$ by $a$:
$$a R = \{a r_1, a r_2, \dots, a r_{\varphi(m)}\}$$

We establish two claims regarding $a R$:
1. **Coprimality:** For each $i$, $\gcd(a r_i, m) = 1$ because $\gcd(a, m) = 1$ and $\gcd(r_i, m) = 1$.
2. **Distinctness:** If $a r_i \equiv a r_j \pmod m$, then multiplying by the modular inverse $a^{-1} \pmod m$ (which exists since $\gcd(a, m) = 1$) yields $r_i \equiv r_j \pmod m$. Since all $r_i \in R$ are distinct modulo $m$, all elements of $a R$ are distinct modulo $m$.

Since $a R$ contains $\varphi(m)$ distinct residue classes modulo $m$, each coprime to $m$, the set $a R \bmod m$ is a permutation of $R$:
$$\{a r_1 \bmod m, \dots, a r_{\varphi(m)} \bmod m\} = \{r_1, \dots, r_{\varphi(m)}\}$$

Taking the product of all elements in both sets modulo $m$:
$$\prod_{i=1}^{\varphi(m)} (a r_i) \equiv \prod_{i=1}^{\varphi(m)} r_i \pmod m$$
$$a^{\varphi(m)} \left( \prod_{i=1}^{\varphi(m)} r_i \right) \equiv \prod_{i=1}^{\varphi(m)} r_i \pmod m$$

Let $P = \prod_{i=1}^{\varphi(m)} r_i$. Since each $r_i$ is coprime to $m$, their product $P$ is also coprime to $m$: $\gcd(P, m) = 1$.
Therefore, $P$ has a modular inverse modulo $m$. Multiplying both sides by $P^{-1}$:
$$a^{\varphi(m)} \equiv 1 \pmod m \quad \blacksquare$$

---

#### 5. Generalized Euler Power Reduction Theorem ($\gcd(a, m) > 1$)

```
Theorem: For any positive integers a, m, and any exponent b ≥ φ(m):
         a^b ≡ a^{(b mod φ(m)) + φ(m)} (mod m)
```

This theorem is essential for evaluating expressions like $a^B \bmod m$ where $B$ is a colossal integer ($B \ge 10^{18}$) and $\gcd(a, m) > 1$.

```mermaid
flowchart TD
    A["Compute a^b mod m"] --> B{"Is gcd(a, m) == 1?"}
    B -- "Yes" --> C["Apply Euler's Theorem:<br/>a^b ≡ a^{b mod φ(m)} mod m"]
    B -- "No" --> D{"Is b < φ(m)?"}
    D -- "Yes" --> E["Evaluate directly:<br/>ModPow(a, b, m)"]
    D -- "No" --> F["Generalized Euler Reduction:<br/>a^b ≡ a^{(b mod φ(m)) + φ(m)} mod m"]
```

---

### 🏛️ The Linear Sieve State Transition Architecture

In the classical sieve, computing $\varphi$ takes $\mathcal{O}(N \log \log N)$ by visiting multiples of each prime. The **Linear Sieve** achieves strictly $\mathcal{O}(N)$ operations by ensuring that **every composite integer $c$ is visited exactly once — by its Smallest Prime Factor (SPF)**.

```
LINEAR SIEVE RECURRENCE FOR φ(x):

                  ┌─── [x is prime p] ────────────► φ(p) = p - 1
                  │
For candidate     │
x = i * p  ───────┼─── [p divides i] ─────────────► φ(i * p) = φ(i) * p
                  │    (p is already in factorization of i; (1 - 1/p) already applied)
                  │
                  └─── [p does not divide i] ─────► φ(i * p) = φ(i) * (p - 1)
                       (p is coprime to i; multiplicative property applies)
```

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete standalone enterprise production C# (.NET 8+) implementation containing:
1. `EulerTotientEngine`: High-performance totient calculations ($\mathcal{O}(\sqrt{N})$ factorizer, $\mathcal{O}(N)$ linear sieve, generalized `SuperPow`, Gauss identity validator, and RSA keypair generator).
2. `Program.Main()`: 7 self-validating unit tests verifying every mathematical invariant.

```csharp
using System;
using System.Diagnostics;
using System.Collections.Generic;

namespace NumberTheory.EulerTotient
{
    /// <summary>
    /// Master engine for Euler's Totient Function φ(N), multiplicative number theory,
    /// linear totient sieves, generalized power reductions, and RSA key derivation.
    /// </summary>
    public static class EulerTotientEngine
    {
        /// <summary>
        /// Computes Euler's Totient φ(n) for a single 64-bit integer in O(√n) time
        /// using trial division and the Euler Product Formula: φ(n) = n * ∏(1 - 1/p).
        /// </summary>
        public static long Phi(long n)
        {
            if (n <= 0) return 0;
            if (n == 1) return 1;

            long result = n;
            long temp = n;

            // Check factor 2
            if (temp % 2 == 0)
            {
                while (temp % 2 == 0) temp /= 2;
                result -= result / 2;
            }

            // Check odd factors up to √temp
            for (long p = 3; p * p <= temp; p += 2)
            {
                if (temp % p == 0)
                {
                    while (temp % p == 0) temp /= p;
                    result -= result / p;
                }
            }

            // If remaining temp > 1, it must be prime
            if (temp > 1)
            {
                result -= result / temp;
            }

            return result;
        }

        /// <summary>
        /// Computes φ(i) for all integers i in [0, n] in strictly O(n) time
        /// using the Linear Sieve (Euler's Sieve) with Smallest Prime Factor (SPF).
        /// </summary>
        public static int[] LinearSievePhi(int n, out List<int> primes)
        {
            if (n < 0) throw new ArgumentOutOfRangeException(nameof(n));

            int[] phi = new int[n + 1];
            bool[] isComposite = new bool[n + 1];
            primes = new List<int>(n / 10);

            if (n >= 1) phi[1] = 1;

            for (int i = 2; i <= n; i++)
            {
                if (!isComposite[i])
                {
                    primes.Add(i);
                    phi[i] = i - 1; // φ(p) = p - 1 for prime p
                }

                for (int j = 0; j < primes.Count; j++)
                {
                    int p = primes[j];
                    if ((long)i * p > n) break;

                    isComposite[i * p] = true;

                    if (i % p == 0)
                    {
                        // p divides i: p is already a prime factor of i
                        // φ(i * p) = φ(i) * p
                        phi[i * p] = phi[i] * p;
                        break; // Crucial: ensures strictly O(n) linear complexity
                    }
                    else
                    {
                        // p does not divide i: p is coprime to i
                        // φ(i * p) = φ(i) * φ(p) = φ(i) * (p - 1)
                        phi[i * p] = phi[i] * (p - 1);
                    }
                }
            }

            return phi;
        }

        /// <summary>
        /// Evaluates a^B mod m for astronomical exponents B (given as decimal digits)
        /// using the Generalized Euler Power Reduction:
        /// a^B ≡ a^{(B mod φ(m)) + φ(m)} (mod m) when B ≥ φ(m).
        /// Handles non-coprime bases where gcd(a, m) > 1.
        /// </summary>
        public static long SuperPow(long a, string exponentDigits, long mod)
        {
            if (mod <= 0) throw new ArgumentOutOfRangeException(nameof(mod));
            if (string.IsNullOrWhiteSpace(exponentDigits)) return 1 % mod;

            long phiM = Phi(mod);
            long reducedExp = 0;
            bool exceededPhi = false;

            // Parse exponent digits and evaluate modulo φ(m)
            foreach (char c in exponentDigits)
            {
                if (!char.IsDigit(c)) continue;
                int digit = c - '0';
                reducedExp = reducedExp * 10 + digit;
                if (reducedExp >= phiM)
                {
                    exceededPhi = true;
                    reducedExp %= phiM;
                }
            }

            // Apply generalized Euler reduction if exponent exceeded φ(m)
            long effectiveExp = exceededPhi ? (reducedExp + phiM) : reducedExp;

            return ModPow(a, effectiveExp, mod);
        }

        /// <summary>
        /// Fast modular exponentiation (repeated squaring) in O(log exp) time.
        /// Uses UInt128 to prevent intermediate 64-bit integer overflow.
        /// </summary>
        public static long ModPow(long baseVal, long exp, long mod)
        {
            if (mod == 1) return 0;
            long res = 1;
            baseVal = ((baseVal % mod) + mod) % mod;

            while (exp > 0)
            {
                if ((exp & 1) == 1)
                    res = (long)(((UInt128)res * (ulong)baseVal) % (ulong)mod);
                baseVal = (long)(((UInt128)baseVal * (ulong)baseVal) % (ulong)mod);
                exp >>= 1;
            }
            return res;
        }

        /// <summary>
        /// Verifies Gauss' Divisor Sum Identity: ∑_{d | n} φ(d) = n.
        /// Returns true if the invariant holds exactly.
        /// </summary>
        public static bool ValidateGaussIdentity(int n, int[] phiTable)
        {
            if (n <= 0 || n >= phiTable.Length) return false;
            long sum = 0;
            for (int d = 1; d * d <= n; d++)
            {
                if (n % d == 0)
                {
                    sum += phiTable[d];
                    if (d * d != n)
                    {
                        sum += phiTable[n / d];
                    }
                }
            }
            return sum == n;
        }

        /// <summary>
        /// Generates RSA Public and Private Keys from two prime numbers p and q.
        /// Modulus n = p * q.
        /// Totient φ(n) = (p - 1) * (q - 1).
        /// Private exponent d ≡ e⁻¹ (mod φ(n)).
        /// </summary>
        public static (long n, long e, long d) RsaGenerateKeys(long p, long q, long e = 65537)
        {
            long n = p * q;
            long phi = (p - 1) * (q - 1);

            if (Gcd(e, phi) != 1)
            {
                // Fallback to smaller public exponent if 65537 is not coprime
                e = 3;
                while (e < phi && Gcd(e, phi) != 1)
                {
                    e += 2;
                }
            }

            long d = ModInverse(e, phi);
            return (n, e, d);
        }

        /// <summary>
        /// RSA Encryption: c = m^e mod n.
        /// </summary>
        public static long RsaEncrypt(long message, long e, long n)
        {
            if (message >= n) throw new ArgumentException("Message must be strictly less than modulus n.");
            return ModPow(message, e, n);
        }

        /// <summary>
        /// RSA Decryption: m = c^d mod n.
        /// </summary>
        public static long RsaDecrypt(long ciphertext, long d, long n)
        {
            return ModPow(ciphertext, d, n);
        }

        /// <summary>
        /// Computes greatest common divisor via Euclidean algorithm.
        /// </summary>
        public static long Gcd(long a, long b)
        {
            while (b != 0)
            {
                long temp = b;
                b = a % b;
                a = temp;
            }
            return Math.Abs(a);
        }

        /// <summary>
        /// Computes modular inverse using Extended Euclidean Algorithm.
        /// </summary>
        private static long ModInverse(long a, long m)
        {
            long m0 = m;
            long y = 0, x = 1;
            if (m == 1) return 0;

            while (a > 1)
            {
                long q = a / m;
                long t = m;
                m = a % m;
                a = t;
                t = y;
                y = x - q * y;
                x = t;
            }
            if (x < 0) x += m0;
            return x;
        }

        /// <summary>
        /// Computes the sum of totients ∑_{i=1}^n φ(i) using precomputed linear sieve table.
        /// </summary>
        public static long SumPhi(int n, int[] phiTable)
        {
            long sum = 0;
            for (int i = 1; i <= n; i++)
                sum += phiTable[i];
            return sum;
        }
    }

    public class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 EULER'S TOTIENT ENGINE: VERIFYING INVARIANTS & RSA CRYPTOGRAPHY");
            Console.WriteLine("==================================================================");

            // TEST 1: Single-Query Factorization φ(n) Accuracy
            Debug.Assert(EulerTotientEngine.Phi(1) == 1, "Test 1A Failed: φ(1) must be 1.");
            Debug.Assert(EulerTotientEngine.Phi(13) == 12, "Test 1B Failed: φ(13) for prime 13 must be 12.");
            Debug.Assert(EulerTotientEngine.Phi(36) == 12, "Test 1C Failed: φ(36) = 36 * (1 - 1/2) * (1 - 1/3) = 12.");
            Debug.Assert(EulerTotientEngine.Phi(100) == 40, "Test 1D Failed: φ(100) = 100 * (1/2) * (4/5) = 40.");
            Console.WriteLine("✅ Test 1 Passed: Single-Query φ(n) Values Verified.");

            // TEST 2: Linear Sieve O(N) Identity with Trial Division
            int testLimit = 10_000;
            var phiTable = EulerTotientEngine.LinearSievePhi(testLimit, out var primes);
            Debug.Assert(primes.Count == 1229, $"Test 2A Failed: Primes up to 10,000 must be 1229, got {primes.Count}.");
            for (int x = 1; x <= 1000; x++)
            {
                long expected = EulerTotientEngine.Phi(x);
                Debug.Assert(phiTable[x] == expected, $"Test 2B Failed at x={x}: Linear sieve {phiTable[x]} != trial division {expected}.");
            }
            Console.WriteLine("✅ Test 2 Passed: Linear Sieve O(N) Matches Trial Division Across 1,000 Samples.");

            // TEST 3: Gauss' Divisor Sum Invariant: ∑_{d | n} φ(d) = n
            int[] testComposites = { 12, 36, 100, 128, 561, 1024, 7200 };
            foreach (int n in testComposites)
            {
                bool valid = EulerTotientEngine.ValidateGaussIdentity(n, phiTable);
                Debug.Assert(valid, $"Test 3 Failed: Gauss divisor sum invariant violated for n={n}.");
            }
            Console.WriteLine("✅ Test 3 Passed: Gauss' Divisor Sum Identity (∑_{d|n} φ(d) = n) Verified.");

            // TEST 4: Euler's Totient Theorem: a^φ(m) ≡ 1 (mod m) for gcd(a, m) = 1
            (long a, long m)[] coprimePairs = { (3, 10), (7, 12), (5, 18), (11, 26), (17, 35) };
            foreach (var (baseVal, mod) in coprimePairs)
            {
                long phiM = phiTable[mod];
                long res = EulerTotientEngine.ModPow(baseVal, phiM, mod);
                Debug.Assert(res == 1, $"Test 4 Failed: {baseVal}^φ({mod}) mod {mod} expected 1, got {res}.");
            }
            Console.WriteLine("✅ Test 4 Passed: Euler's Totient Theorem (a^φ(m) ≡ 1 mod m) Verified.");

            // TEST 5: Generalized Euler Power Reduction for gcd(a, m) > 1 & Huge Exponents
            // a = 6, m = 10 -> gcd(6, 10) = 2 > 1. φ(10) = 4.
            // 6^100 mod 10: 100 ≥ 4 -> 6^{(100 mod 4) + 4} = 6^{0 + 4} = 6^4 = 1296 ≡ 6 (mod 10).
            long superRes = EulerTotientEngine.SuperPow(6, "100", 10);
            Debug.Assert(superRes == 6, $"Test 5A Failed: 6^100 mod 10 expected 6, got {superRes}.");

            // Huge exponent test: 2^(10^12) mod 15 -> φ(15) = 8. gcd(2, 15) = 1 -> 2^(0) = 1 mod 15.
            long hugeExpRes = EulerTotientEngine.SuperPow(2, "1000000000000", 15);
            Debug.Assert(hugeExpRes == 1, $"Test 5B Failed: 2^(10^12) mod 15 expected 1, got {hugeExpRes}.");
            Console.WriteLine("✅ Test 5 Passed: Generalized Euler Power Reduction Verified.");

            // TEST 6: RSA Public/Private Key Derivation, Encryption & Decryption
            long p = 61, q = 53; // Primes
            var (rsaN, rsaE, rsaD) = EulerTotientEngine.RsaGenerateKeys(p, q, e: 17);
            Debug.Assert(rsaN == 3233, $"Test 6A Failed: RSA modulus expected 3233, got {rsaN}.");
            Debug.Assert(rsaD == 2753, $"Test 6B Failed: RSA private key expected 2753, got {rsaD}.");

            long secretMessage = 65; // 'A' in ASCII
            long ciphertext = EulerTotientEngine.RsaEncrypt(secretMessage, rsaE, rsaN);
            Debug.Assert(ciphertext == 2790, $"Test 6C Failed: Ciphertext expected 2790, got {ciphertext}.");

            long decrypted = EulerTotientEngine.RsaDecrypt(ciphertext, rsaD, rsaN);
            Debug.Assert(decrypted == secretMessage, $"Test 6D Failed: Decrypted message {decrypted} != original {secretMessage}.");
            Console.WriteLine("✅ Test 6 Passed: RSA Key Generation, Encryption & Decryption Verified.");

            // TEST 7: Totient Prefix Sum ∑_{i=1}^N φ(i)
            long sum1000 = EulerTotientEngine.SumPhi(1000, phiTable);
            Debug.Assert(sum1000 == 304192, $"Test 7 Failed: Sum of φ up to 1000 expected 304192, got {sum1000}.");
            Console.WriteLine("✅ Test 7 Passed: Totient Prefix Sum (∑_{i=1}^{1000} φ(i) = 304192) Verified.");

            Console.WriteLine("==================================================================");
            Console.WriteLine("🎉 ALL 7 UNIT TESTS PASSED! EULER TOTIENT ENGINE FULLY CERTIFIED.");
            Console.WriteLine("==================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 📊 Algorithmic Complexity Comparison

| Algorithm / Query | Time Complexity | Auxiliary Space | Bottleneck / Hardware Constraint |
| :--- | :--- | :--- | :--- |
| **Single $\varphi(n)$ Factorization** | $\mathcal{O}(\sqrt{n})$ | $\mathcal{O}(1)$ | Trial division up to $\sqrt{n}$ |
| **Classical Totient Sieve** | $\mathcal{O}(N \log \log N)$ | $\mathcal{O}(N)$ | Multiple passes over outer prime loop |
| **Linear Totient Sieve (SPF)** | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ | Strictly 1 visit per composite; cache line friendly |
| **Generalized `SuperPow`** | $\mathcal{O}(\text{digits} + \log m)$ | $\mathcal{O}(1)$ | Exponent parsing + repeated squaring |
| **Gauss Divisor Sum Test** | $\mathcal{O}(\sqrt{n})$ | $\mathcal{O}(1)$ | Divisor pairing |
| **RSA Key Derivation** | $\mathcal{O}(\log \varphi(n))$ | $\mathcal{O}(1)$ | Extended Euclidean Algorithm |

---

### 💾 Cache Line & Memory Footprint Analysis

In high-performance applications, precomputing $\varphi$ arrays up to $N = 10^7$ requires evaluating the memory hierarchy:
- Array allocation: `int[10_000_001]` consumes $4 \times 10^7 \text{ bytes} \approx 38.15\text{ MB}$.
- Boolean composite tracking: `bool[10_000_001]` consumes $\approx 9.54\text{ MB}$ (or $1.19\text{ MB}$ using `BitArray`).
- Primes list: There are $664,579$ primes up to $10^7$, occupying $\approx 2.53\text{ MB}$.
- **Total Working Set:** $\approx 50.2\text{ MB}$.
- On modern server processors (AMD EPYC, Intel Xeon, Apple M-series Max/Pro), L3 cache ranges from $32\text{ MB}$ to $128\text{ MB}$. The entire totient table fits in L3 cache, eliminating DRAM bus saturation.
- Sequential iteration along `phi` ensures stride-1 cache line prefetching: 16 contiguous `int` values per 64-byte L1 cache line!

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: [LeetCode 372] Super Pow

#### Problem Statement
Given an integer $a$ and a massive exponent represented as an array of decimal digits `b = [1, 0, 0, 0, ...]`, compute $a^b \bmod 1337$.

#### Mathematical Reduction
1. Modulus $m = 1337 = 7 \times 191$. Both 7 and 191 are prime.
2. Totient $\varphi(1337) = (7 - 1) \times (191 - 1) = 6 \times 190 = 1140$.
3. Check if exponent $b \ge 1140$:
   - For any array with length $\ge 4$, $b > 1140$.
4. Evaluate $b \bmod 1140$ using Horner's rule:
   $$R = \left( \sum_{i=0}^{k-1} b[i] \cdot 10^{k-1-i} \right) \bmod 1140$$
5. Effective Exponent:
   $$E = R + 1140$$
6. Compute $a^E \bmod 1337$ in $\mathcal{O}(\log 2280) \approx 11$ multiplications!
   From potentially $10^5$ multiplications down to 11 multiplications.

---

### Walkthrough 2: RSA 64-Bit Public-Key Cryptosystem

#### Parameter Selection & Step-by-Step Execution
1. Select two distinct prime numbers:
   $$p = 61, \quad q = 53$$
2. Compute the RSA modulus $n$:
   $$n = p \cdot q = 61 \cdot 53 = 3233$$
3. Compute Euler's totient $\varphi(n)$:
   $$\varphi(n) = (p - 1)(q - 1) = 60 \cdot 52 = 3120$$
4. Choose public encryption exponent $e$ coprime to $\varphi(n)$:
   Let $e = 17$. Verify: $\gcd(17, 3120) = 1$.
5. Compute private decryption exponent $d \equiv e^{-1} \pmod{\varphi(n)}$:
   Using Extended Euclidean Algorithm on $17 d + 3120 y = 1$:
   $$d = 2753$$
   Check: $(17 \cdot 2753) \bmod 3120 = 46801 \bmod 3120 = 1$. Correct!
6. **Encrypt Message $m = 65$:**
   $$c = m^e \bmod n = 65^{17} \bmod 3233 = 2790$$
7. **Decrypt Ciphertext $c = 2790$:**
   $$m' = c^d \bmod n = 2790^{2753} \bmod 3233 = 65$$
   The decrypted plaintext matches the original message $65$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Sum of Totients up to $10^9$ (Du's Sieve / Min_25 Sieve Concept)
Compute $\Phi(N) = \sum_{i=1}^N \varphi(i)$ for $N = 10^9$ modulo $10^9 + 7$.
- **Insight:** An $\mathcal{O}(N)$ sieve is too slow for $N = 10^9$. Using Gauss' identity $\sum_{d \mid n} \varphi(d) = n$, we sum over all $n \le N$:
  $$\sum_{n=1}^N n = \sum_{n=1}^N \sum_{d \mid n} \varphi(d) = \sum_{d=1}^N \varphi(d) \left\lfloor \frac{N}{d} \right\rfloor$$
  $$\frac{N(N+1)}{2} = \Phi(N) + \sum_{d=2}^N \Phi\left(\left\lfloor \frac{N}{d} \right\rfloor\right)$$
  $$\Phi(N) = \frac{N(N+1)}{2} - \sum_{d=2}^N \Phi\left(\left\lfloor \frac{N}{d} \right\rfloor\right)$$
  Applying block division (square root decomposition) and memoizing with hash table solves $\Phi(N)$ in $\mathcal{O}(N^{2/3})$ time!

### Problem 2: Length of the Farey Sequence of Order $N$
The Farey sequence $F_N$ is the sequence of completely reduced fractions between 0 and 1 with denominators $\le N$.
- **Solution:** Every irreducible fraction $p/q \in (0, 1]$ has $\gcd(p, q) = 1$.
  The number of such fractions with denominator $q$ is $\varphi(q)$.
  Including $0/1$, the total length is:
  $$|F_N| = 1 + \sum_{q=1}^N \varphi(q)$$

### Problem 3: Power Tower Evaluation $a^{b^{c^d}} \bmod m$
Evaluate the tower of powers modulo $m$.
- **Solution:** Apply the generalized power reduction theorem recursively:
  $b^{c^d} \bmod \varphi(m)$, which requires $c^d \bmod \varphi(\varphi(m))$.
  Since $\varphi(k)$ is strictly smaller than $k$ and even for all $k > 2$, $\varphi$ reaches 1 in at most $\mathcal{O}(\log m)$ recursive steps!

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 🗺️ The Modular Exponentiation Decision Matrix

```mermaid
flowchart TD
    Start["Evaluate a^B mod m"] --> CheckPrime{"Is modulus m prime?"}
    
    CheckPrime -- "Yes" --> Fermat["Fermat's Little Theorem:<br/>Exponent reduction: B mod (p - 1)"]
    CheckPrime -- "No (Composite)" --> CheckCoprime{"Is gcd(a, m) == 1?"}
    
    CheckCoprime -- "Yes" --> Euler["Euler's Totient Theorem:<br/>Exponent reduction: B mod φ(m)"]
    CheckCoprime -- "No" --> Generalized["Generalized Euler Reduction:<br/>• If B < φ(m): evaluate directly<br/>• If B ≥ φ(m): B' = (B mod φ(m)) + φ(m)"]
```

---

## 7. 🎯 Daily Checkpoint Questions

### 1. Invariant & Algebraic Proof
> **Question:** Why does the Linear Sieve for $\varphi(n)$ have two branches when checking `i % p == 0`? Prove why $\varphi(i \cdot p) = \varphi(i) \cdot p$ when $p \mid i$.
>
> **Answer:**
> By the Euler Product Formula: $\varphi(x) = x \prod_{q \mid x} (1 - 1/q)$.
> When $p \mid i$, the prime $p$ is already a prime factor of $i$.
> Thus, the set of distinct prime factors of $i \cdot p$ is identical to the set of distinct prime factors of $i$:
> $$\{ q : q \mid (i \cdot p) \} = \{ q : q \mid i \}$$
> Therefore, the product term $\prod_{q \mid (i \cdot p)} (1 - 1/q)$ is identical to $\prod_{q \mid i} (1 - 1/q)$.
> Substituting:
> $$\varphi(i \cdot p) = (i \cdot p) \prod_{q \mid i} \left(1 - \frac{1}{q}\right) = p \left( i \prod_{q \mid i} \left(1 - \frac{1}{q}\right) \right) = p \cdot \varphi(i)$$
> When $p \nmid i$, $p$ is a new prime factor coprime to $i$, so the multiplicative property gives $\varphi(i \cdot p) = \varphi(i) \cdot \varphi(p) = \varphi(i)(p - 1)$.

---

### 2. Cryptographic Trapdoor Mechanics
> **Question:** In the RSA cryptosystem with modulus $n = p \cdot q$, why is knowledge of $\varphi(n)$ computationally equivalent to factoring $n$?
>
> **Answer:**
> We know:
> $$n = p \cdot q$$
> $$\varphi(n) = (p - 1)(q - 1) = pq - (p + q) + 1 = n - (p + q) + 1$$
> From this, the sum of the two primes is directly computed as:
> $$p + q = n - \varphi(n) + 1$$
> We now have both the product $pq = n$ and the sum $p + q = S$.
> The primes $p$ and $q$ are the roots of the quadratic equation:
> $$x^2 - S x + n = 0$$
> Using the quadratic formula, $p$ and $q$ can be calculated in $\mathcal{O}(1)$ time. Thus, discovering $\varphi(n)$ is strictly equivalent to factoring $n$, which breaks RSA.

---

### 3. Edge-Case Boundary Invariant
> **Question:** Why does the generalized formula $a^b \equiv a^{(b \bmod \varphi(m)) + \varphi(m)} \pmod m$ require the precondition $b \ge \varphi(m)$?
>
> **Answer:**
> Consider $a = 2, m = 12, b = 2$.
> Here $\gcd(2, 12) = 2 > 1$.
> $\varphi(12) = 12 \times (1 - 1/2) \times (1 - 1/3) = 4$.
> Actual value: $2^2 \bmod 12 = 4$.
> If we blindly applied the reduction without checking $b \ge \varphi(m)$:
> $(b \bmod \varphi(m)) + \varphi(m) = (2 \bmod 4) + 4 = 6$.
> $2^6 \bmod 12 = 64 \bmod 12 = 4$.
> However, for $b = 0$: actual value is $2^0 \bmod 12 = 1$.
> But $(0 \bmod 4) + 4 = 4$, and $2^4 \bmod 12 = 16 \bmod 12 = 4 \ne 1$!
> The reduction works because the powers of non-coprime bases enter a cyclic attractor of period dividing $\varphi(m)$ only after an initial transient tail of length at most $\log_2 m \le \varphi(m)$. Preconditioning $b \ge \varphi(m)$ guarantees that the exponent has entered this periodic cycle.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 316 (Week 46)` |
| **Title** | Week 46 — Day 316: Euler's Totient Function $\varphi(N)$ & Multiplicative Number Theory |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 46 Mathematical Algorithms Totient |
| **Direct Prerequisite** | [day-315-number-theory](../week-45-mathematical-algorithms-number-theory/day-315-number-theory.md) |
| **Primary Concrete Artifacts** | `EulerTotientEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `EulerTotientEngine`.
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
| **Baseline Comparison** | Benchmark custom `EulerTotientEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
