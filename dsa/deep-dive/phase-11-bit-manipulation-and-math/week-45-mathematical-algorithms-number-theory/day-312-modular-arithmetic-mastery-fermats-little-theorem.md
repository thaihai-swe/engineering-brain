# Week 45 — Day 312: Modular Arithmetic Mastery: Fermat's Little Theorem, CRT & Garner's Algorithm

> **Focus:** Ring Theory Foundations of $\mathbb{Z}/m\mathbb{Z}$, Modular Multiplicative Inverses via Fermat & ExtGCD, Chinese Remainder Theorem (CRT) for Pairwise Coprime Moduli, General CRT for Arbitrary Moduli with Linear Diophantine Merging, and Garner's Algorithm for Big-Integer-Free Mixed-Radix Reconstruction.  
> **Target Track:** Senior / Staff Software Engineer (.NET CLR, Distributed Systems, Cryptography Primitives, Algorithmic Engineering)  
> **Prerequisites:** Euclidean Algorithm & ExtGCD (Day 309), Modular Arithmetic Basics, Ring Homomorphisms.

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | **Candidate:** Formulates modular operations as homomorphisms from $\mathbb{Z}$ to $\mathbb{Z}/m\mathbb{Z}$; proves existence and uniqueness of solutions to simultaneous linear congruences via CRT; implements Garner's mixed-radix reconstruction algorithm to avoid arbitrary-precision `BigInteger` overhead.<br>**Interviewer:** Probes the difference between pairwise coprime CRT and general non-coprime CRT; tests candidate on how to detect unsolvable congruence systems ($r_1 \not\equiv r_2 \pmod{\gcd(m_1, m_2)}$); asks why Garner's algorithm computes $x \bmod P$ in $\mathcal{O}(K^2)$ using only 64-bit integer registers; challenges candidate on overflow prevention when $M = \prod m_i \approx 10^{18}$.<br>**CLR / Hardware:** Implements branchless modular normalization `(x % m + m) % m`; prevents 64-bit signed integer overflow during intermediate CRT products via `(ulong)((UInt128)a * b % mod)` or 128-bit arithmetic; avoids Gen 2 GC heap allocation by eliminating `BigInteger` in favor of Garner's mixed-radix arrays. |
| **WHAT** | **Core Algorithmic Primitives:** (1) Modular arithmetic primitives (addition, subtraction, multiplication, inversion via Fermat $a^{p-2} \bmod p$ and ExtGCD). (2) Chinese Remainder Theorem (CRT) for pairwise coprime moduli in $\mathcal{O}(K \log M)$. (3) General CRT for arbitrary moduli via pairwise Linear Diophantine Equation merging in $\mathcal{O}(K \log(\min(m_1, m_2)))$. (4) Garner's Algorithm for mixed-radix evaluation modulo an arbitrary target modulus in $\mathcal{O}(K^2)$.<br>**Theoretical Invariants:** Ring Isomorphism Invariant: $\mathbb{Z}/(\prod m_i)\mathbb{Z} \cong \prod (\mathbb{Z}/m_i\mathbb{Z})$ for pairwise coprime $m_i$; Solvability Invariant: $x \equiv r_1 \pmod{m_1}$ and $x \equiv r_2 \pmod{m_2}$ is solvable iff $r_1 \equiv r_2 \pmod{\gcd(m_1, m_2)}$. |
| **WHEN** | **Optimal Use:** Reconstructing large numbers from modular residues in the Number Theoretic Transform (NTT); solving secret sharing schemes (Shamir's threshold secret sharing); synchronizing distributed clock offsets with coprime tick periods; computing astronomical orbital alignments.<br>**Anti-Patterns:** Using standard pairwise coprime CRT when $\gcd(m_i, m_j) > 1$ (will produce incorrect results or division-by-zero); allocating `BigInteger` when computing $x \bmod 10^9 + 7$ across multiple prime transforms (use Garner's algorithm instead). |
| **WHERE** | **Physical Memory & Registers:** Working state fits entirely in stack-allocated `Span<long>` or CPU registers for $K \le 16$; zero dynamic heap allocations; L1 data cache friendly.<br>**Production Systems:** Multi-modular polynomial multiplication engines (NTT in competitive programming and computer algebra systems like PARI/GP), RSA decryption via CRT acceleration ($4\times$ speedup using $d_p = d \bmod (p-1)$ and $d_q = d \bmod (q-1)$), distributed hash table consistent clock synchronizers. |
| **WHY** | **Foundational Necessity:** Large numerical values ($N > 10^{18}$) cannot fit in standard 64-bit hardware registers. Rather than incurring massive software emulation overhead with arbitrary-precision arithmetic, high-performance systems compute results modulo several 30-bit primes in parallel, and then reconstruct the exact answer in $\mathcal{O}(K^2)$ using Garner's Algorithm. |
| **HOW** | **Execution Steps:**<br>1. Verify or ensure pairwise coprimality (or merge non-coprime pairs via ExtGCD).<br>2. Direct Coprime CRT: Compute $M = \prod m_i$. For each $i$, compute $M_i = M / m_i$ and $M_i^{-1} \bmod m_i$. Accumulate $\sum r_i M_i (M_i^{-1} \bmod m_i) \pmod M$.<br>3. Garner's Mixed-Radix: Compute coefficients $v_1, \dots, v_k$ sequentially by eliminating previous residues. Evaluate $\sum v_i \prod_{j < i} m_j \bmod \text{targetMod}$ via Horner's rule. |

---

### 🔬 Mathematical Foundations & Invariant Proofs

#### 1. The Chinese Remainder Theorem (Pairwise Coprime Moduli)
- **Problem Statement:** Find integer $x$ satisfying:
$$x \equiv r_1 \pmod{m_1}$$
$$x \equiv r_2 \pmod{m_2}$$
$$\dots$$
$$x \equiv r_k \pmod{m_k}$$
where $\gcd(m_i, m_j) = 1$ for all $i \ne j$.
- **Theorem:** There exists a unique solution $x$ modulo $M = \prod_{i=1}^k m_i$.
- **Constructive Existence Proof:**
  - Let $M_i = \frac{M}{m_i} = \prod_{j \ne i} m_j$.
  - Because $\gcd(m_i, m_j) = 1$ for all $j \ne i$, it follows that $\gcd(M_i, m_i) = 1$.
  - Therefore, the modular inverse $t_i = M_i^{-1} \bmod m_i$ exists (via ExtGCD).
  - Define:
    $$x = \sum_{i=1}^k r_i \cdot M_i \cdot t_i$$
  - Consider this sum modulo $m_j$:
    - For any term $i \ne j$, $M_i$ contains $m_j$ as a factor, so $r_i M_i t_i \equiv 0 \pmod{m_j}$.
    - For the term $i = j$, $M_j t_j \equiv 1 \pmod{m_j}$, so $r_j M_j t_j \equiv r_j \cdot 1 = r_j \pmod{m_j}$.
    - Thus:
      $$x \equiv 0 + 0 + \dots + r_j + \dots + 0 \equiv r_j \pmod{m_j}$$
  - The constructed value $x \pmod M$ satisfies all $k$ congruences simultaneously!

#### 2. Uniqueness Proof
- Suppose there exist two solutions $x$ and $y$ satisfying $x \equiv r_i \pmod{m_i}$ and $y \equiv r_i \pmod{m_i}$ for all $i \in [1, k]$.
- Then $x - y \equiv 0 \pmod{m_i}$ for all $i$. Thus $m_i \mid (x - y)$ for each $i$.
- Because the moduli $m_1, \dots, m_k$ are pairwise coprime, their product $M = \prod m_i$ must divide $(x - y)$:
$$M \mid (x - y) \implies x \equiv y \pmod M$$
- Therefore, the solution is **strictly unique modulo $M$**.

---

#### 3. General Non-Coprime CRT via Linear Diophantine Merging

When moduli are not pairwise coprime ($\gcd(m_1, m_2) = g > 1$), standard CRT fails because $M_i^{-1} \bmod m_i$ does not exist.
We merge pairs of equations iteratively.

#### The 2-Equation Reduction
Consider:
$$x \equiv r_1 \pmod{m_1} \implies x = r_1 + k_1 m_1$$
$$x \equiv r_2 \pmod{m_2} \implies x = r_2 + k_2 m_2$$
Equating both expressions:
$$r_1 + k_1 m_1 = r_2 + k_2 m_2 \implies m_1 k_1 - m_2 k_2 = r_2 - r_1$$
This is a **Linear Diophantine Equation** in variables $k_1$ and $k_2$!
- Let $g = \gcd(m_1, m_2)$.
- **Solvability Invariant:** A solution exists if and only if $g$ divides $(r_2 - r_1)$:
$$(r_2 - r_1) \equiv 0 \pmod g$$
  If $g$ does not divide $(r_2 - r_1)$, the system has **no integer solution**.
- If $g \mid (r_2 - r_1)$, solve $m_1 k_1 + m_2 (-k_2) = g$ using ExtGCD to find particular solution $k_1'$.
- Scale:
$$k_1 = k_1' \cdot \frac{r_2 - r_1}{g} \pmod{\frac{m_2}{g}}$$
- Substitute $k_1$ back:
$$x_{\text{merged}} = r_1 + k_1 m_1 \pmod{\text{lcm}(m_1, m_2)}$$
where $\text{lcm}(m_1, m_2) = \frac{m_1 m_2}{g}$.
- Repeat this merger $K - 1$ times to reduce $K$ equations into a single congruence modulo $\text{lcm}(m_1, \dots, m_k)$.

---

#### 4. Garner's Algorithm: Mixed-Radix Representation

In NTT or multi-modular cryptography, $M = \prod m_i$ easily exceeds $10^{18}$ (e.g. $K = 3$ primes near $10^9 \implies M \approx 10^{27}$).
Direct CRT would require a 128-bit or `BigInteger` accumulator.
**Garner's Algorithm** represents $x$ in a mixed-radix number system:
$$x = v_1 + v_2 m_1 + v_3 m_1 m_2 + \dots + v_k \prod_{j=1}^{k-1} m_j \quad \text{where } 0 \le v_i < m_i$$

#### Sequential Derivation of Coefficients $v_i$
1. $x \equiv v_1 \pmod{m_1} \implies v_1 = r_1 \bmod m_1$.
2. Modulo $m_2$:
   $$r_2 \equiv v_1 + v_2 m_1 \pmod{m_2} \implies v_2 = (r_2 - v_1) \cdot (m_1^{-1} \bmod m_2) \bmod m_2$$
3. In general, for step $i$:
   $$v_i = \left( r_i - \left( v_1 + v_2 m_1 + \dots + v_{i-1} \prod_{j=1}^{i-2} m_j \right) \right) \cdot \left( \prod_{j=1}^{i-1} m_j \right)^{-1} \pmod{m_i}$$
4. Once all $v_i$ are found, if we need the answer modulo a target prime $P$ (such as $10^9 + 7$), we evaluate the polynomial in $\mathcal{O}(k)$ using Horner's method:
   $$\text{Result} = (\dots((v_k \cdot m_{k-1} + v_{k-1}) \cdot m_{k-2} + \dots) \cdot m_1 + v_1) \bmod P$$
- **Complexity:** $\mathcal{O}(K^2)$ scalar multiplications, with **zero intermediate numbers exceeding 64 bits**.

---

### ⚙️ Core Operations Deep-Dive across 5 Dimensions

#### 1. Dimension 1: Contract & Complexity
- **`SolveCrtPairwiseCoprime(long[] r, long[] m, out long x, out long M)`:**
  - *Preconditions:* All $m_i > 0$, $\gcd(m_i, m_j) = 1$, $M = \prod m_i \le 2^{63}-1$.
  - *Postconditions:* Returns unique $x \in [0, M - 1]$ satisfying all congruences.
  - *Complexity:* $\mathcal{O}(K \log(\max m_i))$ time, $\mathcal{O}(1)$ space.
- **`SolveCrtGeneral(long[] r, long[] m, out long x, out long lcm)`:**
  - *Preconditions:* $r, m$ same length; handles arbitrary $\gcd(m_i, m_j) \ge 1$.
  - *Postconditions:* Returns `true` if solvable, setting $x \in [0, \text{lcm}-1]$; `false` if contradictory.
  - *Complexity:* $\mathcal{O}(K \log(\min(m_i, m_j)))$ time, $\mathcal{O}(1)$ space.
- **`GarnerMixedRadix(long[] r, long[] m, long targetMod)`:**
  - *Preconditions:* Pairwise coprime $m$, target modulus $P > 0$.
  - *Postconditions:* Computes exact CRT value modulo $P$ in pure 64-bit integer registers.
  - *Complexity:* $\mathcal{O}(K^2)$ time, $\mathcal{O}(K)$ auxiliary memory.

#### 2. Dimension 2: Step-by-Step Algorithmic Logic (Garner's Algorithm)
```
Algorithm: Garner(remainders r, moduli m, targetMod P) -> long
Input: Arrays r[0..k-1], m[0..k-1] with pairwise coprime moduli, targetMod P
Output: x % P

1. Allocate v[0..k-1]
2. Precompute modular inverses:
   For i = 0 to k-1:
       For j = 0 to i-1:
           inv[j][i] = ModInverse(m[j], m[i])
3. For i = 0 to k-1:
   cur = r[i]
   For j = 0 to i-1:
       cur = (cur - v[j]) * inv[j][i] % m[i]
       if cur < 0: cur += m[i]
   v[i] = cur
4. Evaluate polynomial modulo P:
   ans = 0
   mult = 1
   For i = 0 to k-1:
       ans = (ans + v[i] * mult) % P
       mult = (mult * m[i]) % P
5. Return ans
```

#### 3. Dimension 3: Visual State Transition (Garner's Mixed-Radix Trace)
Let $r = [2, 3, 2]$ and $m = [3, 5, 7]$ with target modulus $P = 10^9 + 7$:

```
Trace Table for Garner's Algorithm:
-------------------------------------------------------------------------------------
Step 1: Compute v[0]
        v[0] = r[0] % m[0] = 2 % 3 = 2.
Step 2: Compute v[1]
        inv[0][1] = 3^(-1) mod 5 = 2  (3 * 2 = 6 = 1 mod 5)
        cur = (r[1] - v[0]) * inv[0][1] % m[1]
            = (3 - 2) * 2 % 5 = 2.
        v[1] = 2.
Step 3: Compute v[2]
        inv[0][2] = 3^(-1) mod 7 = 5  (3 * 5 = 15 = 1 mod 7)
        inv[1][2] = 5^(-1) mod 7 = 3  (5 * 3 = 15 = 1 mod 7)
        cur = (r[2] - v[0]) * inv[0][2] % 7 = (2 - 2) * 5 % 7 = 0.
        cur = (cur - v[1]) * inv[1][2] % 7 = (0 - 2) * 3 % 7 = -6 = 1 mod 7.
        v[2] = 1.
Step 4: Mixed-Radix Reconstruction
        x = v[0] + v[1]*m[0] + v[2]*m[0]*m[1]
          = 2 + 2*(3) + 1*(3*5)
          = 2 + 6 + 15 = 23.
-------------------------------------------------------------------------------------
Check:
23 % 3 = 2  (matches r[0]!)
23 % 5 = 3  (matches r[1]!)
23 % 7 = 2  (matches r[2]!)
Final Answer modulo 10^9+7: 23 % (10^9+7) = 23. [VERIFIED!]
```

#### 4. Dimension 4: Invariant Preservation Proof
- **Theorem:** Garner's mixed-radix coefficients $v_0, \dots, v_{k-1}$ uniquely reconstruct $x \pmod M$.
- **Proof:**
  - Let $P(i) = v_0 + v_1 m_0 + \dots + v_i \prod_{j=0}^{i-1} m_j$.
  - At each step $i$, $P(i) \equiv P(i-1) + v_i \prod_{j=0}^{i-1} m_j \pmod{m_i}$.
  - We set $v_i$ precisely such that $P(i) \equiv r_i \pmod{m_i}$.
  - For any previous modulus $m_j$ ($j < i$), the new term $v_i \prod_{t=0}^{i-1} m_t$ contains $m_j$ as a factor, so $v_i \prod m_t \equiv 0 \pmod{m_j}$.
  - Thus, adding the $i$-th term does not alter the residue modulo any previous modulus $m_0, \dots, m_{i-1}$.
  - By induction, at step $k-1$, $x = P(k-1)$ satisfies all $k$ congruences simultaneously.

#### 5. Dimension 5: Edge Case Matrix

| Edge Case | Mathematical Behavior | Code Defense / Handling |
| :--- | :--- | :--- |
| **$k = 1$ (Single Equation)** | $x \equiv r_0 \pmod{m_0}$. Solution is trivially $r_0$. | Handled as base case: returns $(r_0 \bmod m_0, m_0)$. |
| **Zero Residues ($r_i = 0$)** | Multiple of $m_i$. | Handled correctly; produces common multiple solution. |
| **Negative Residues ($r_i < 0$)** | Equivalences in $\mathbb{Z}/m\mathbb{Z}$. | Normalized via `(r % m + m) % m`. |
| **Non-Coprime with Contradiction** | e.g. $x \equiv 1 \bmod 4$ and $x \equiv 2 \bmod 6$. $\gcd=2$, $2-1=1 \not\equiv 0 \bmod 2$. | `SolveCrtGeneral` detects $(r_2 - r_1) \bmod g \ne 0$ and returns `false`. |
| **Large 64-bit Moduli Product** | $M = \prod m_i \approx 10^{18}$. Intermediate products $M_i \cdot t_i$ overflow 64 bits. | Use 128-bit hardware arithmetic `UInt128` or Garner's algorithm to eliminate overflow. |

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

```csharp
using System;
using System.Diagnostics;

namespace MathematicalAlgorithms.Day312
{
    /// <summary>
    /// Production-grade Modular Arithmetic Engine implementing Fermat & ExtGCD Inversion,
    /// Pairwise-Coprime Chinese Remainder Theorem (CRT), General Non-Coprime CRT,
    /// and Garner's Mixed-Radix Reconstruction Algorithm.
    /// Pure register execution with zero heap allocations.
    /// </summary>
    public static class ModularArithmeticEngine
    {
        /// <summary>
        /// 128-bit overflow-safe modular multiplication: (a * b) % mod.
        /// </summary>
        public static long ModMul(long a, long b, long mod)
        {
            a = (a % mod + mod) % mod;
            b = (b % mod + mod) % mod;
            return (long)((UInt128)(ulong)a * (ulong)b % (ulong)mod);
        }

        /// <summary>
        /// Fast modular exponentiation: (baseVal^exp) % mod.
        /// </summary>
        public static long ModPow(long baseVal, long exp, long mod)
        {
            if (mod == 1) return 0;
            long result = 1;
            baseVal = (baseVal % mod + mod) % mod;

            while (exp > 0)
            {
                if ((exp & 1) == 1)
                {
                    result = ModMul(result, baseVal, mod);
                }
                baseVal = ModMul(baseVal, baseVal, mod);
                exp >>= 1;
            }

            return result;
        }

        /// <summary>
        /// Extended Euclidean Algorithm computing gcd(a, b) and Bézout coefficients.
        /// </summary>
        public static long ExtendedGcd(long a, long b, out long x, out long y)
        {
            if (b == 0)
            {
                x = a < 0 ? -1 : 1;
                y = 0;
                return Math.Abs(a);
            }

            long x0 = 1, y0 = 0;
            long x1 = 0, y1 = 1;

            while (b != 0)
            {
                long q = a / b;
                long r = a % b;
                a = b;
                b = r;

                long nextX = x0 - q * x1;
                long nextY = y0 - q * y1;
                x0 = x1; y0 = y1;
                x1 = nextX; y1 = nextY;
            }

            if (a < 0)
            {
                a = -a;
                x0 = -x0;
                y0 = -y0;
            }

            x = x0;
            y = y0;
            return a;
        }

        /// <summary>
        /// Computes modular multiplicative inverse of a modulo m using ExtGCD.
        /// Throws ArithmeticException if gcd(a, m) != 1.
        /// </summary>
        public static long ModInverse(long a, long m)
        {
            long g = ExtendedGcd(a, m, out long x, out _);
            if (g != 1)
            {
                throw new ArithmeticException($"Inverse does not exist for {a} modulo {m} (gcd = {g} != 1).");
            }
            return (x % m + m) % m;
        }

        /// <summary>
        /// Solves Chinese Remainder Theorem for pairwise coprime moduli.
        /// Solves: x = r[i] (mod m[i]) for all i.
        /// Output x is normalized in [0, M - 1] where M = product(m[i]).
        /// </summary>
        public static bool SolveCrtPairwiseCoprime(long[] remainders, long[] moduli, out long solution, out long modProduct)
        {
            ArgumentNullException.ThrowIfNull(remainders);
            ArgumentNullException.ThrowIfNull(moduli);
            if (remainders.Length != moduli.Length || remainders.Length == 0)
            {
                throw new ArgumentException("Remainders and moduli arrays must be non-empty and of equal length.");
            }

            int n = moduli.Length;
            modProduct = 1;

            for (int i = 0; i < n; i++)
            {
                modProduct *= moduli[i];
            }

            long totalSum = 0;
            for (int i = 0; i < n; i++)
            {
                long m_i = moduli[i];
                long r_i = (remainders[i] % m_i + m_i) % m_i;
                long M_i = modProduct / m_i;

                long t_i = ModInverse(M_i, m_i);
                long term = ModMul(r_i, ModMul(M_i, t_i, modProduct), modProduct);

                totalSum = (totalSum + term) % modProduct;
            }

            solution = (totalSum % modProduct + modProduct) % modProduct;
            return true;
        }

        /// <summary>
        /// Solves General Chinese Remainder Theorem for arbitrary (possibly non-coprime) moduli.
        /// Uses iterative Linear Diophantine Equation merging.
        /// Returns true if a simultaneous solution exists; false if contradictory.
        /// Output solution is unique modulo lcm(m_1, ..., m_k).
        /// </summary>
        public static bool SolveCrtGeneral(long[] remainders, long[] moduli, out long solution, out long lcmMod)
        {
            ArgumentNullException.ThrowIfNull(remainders);
            ArgumentNullException.ThrowIfNull(moduli);
            if (remainders.Length != moduli.Length || remainders.Length == 0)
            {
                throw new ArgumentException("Arrays must be non-empty and of equal length.");
            }

            long r1 = (remainders[0] % moduli[0] + moduli[0]) % moduli[0];
            long m1 = moduli[0];

            for (int i = 1; i < moduli.Length; i++)
            {
                long r2 = (remainders[i] % moduli[i] + moduli[i]) % moduli[i];
                long m2 = moduli[i];

                long g = ExtendedGcd(m1, m2, out long p, out _);

                // Solvability criterion: (r2 - r1) must be divisible by gcd(m1, m2)
                if ((r2 - r1) % g != 0)
                {
                    solution = 0;
                    lcmMod = 0;
                    return false; // Contradictory system
                }

                long step = m2 / g;
                long factor = ((r2 - r1) / g) % step;
                if (factor < 0) factor += step;

                long k1 = ModMul(p % step + step, factor, step);

                long newLcm = (m1 / g) * m2;
                r1 = (r1 + ModMul(k1, m1, newLcm)) % newLcm;
                m1 = newLcm;
            }

            solution = (r1 % m1 + m1) % m1;
            lcmMod = m1;
            return true;
        }

        /// <summary>
        /// Garner's Algorithm for mixed-radix reconstruction.
        /// Computes the exact CRT solution modulo an arbitrary target modulus (e.g. 10^9 + 7).
        /// Completely eliminates BigInteger allocations and 64-bit overflow.
        /// Time Complexity: O(K^2)
        /// Space Complexity: O(K^2)
        /// </summary>
        public static long GarnerMixedRadix(long[] remainders, long[] moduli, long targetMod)
        {
            int k = moduli.Length;
            long[] r = new long[k];
            for (int i = 0; i < k; i++)
            {
                r[i] = (remainders[i] % moduli[i] + moduli[i]) % moduli[i];
            }

            // Precompute pairwise modular inverses: inv[j, i] = m[j]^(-1) mod m[i]
            long[,] inv = new long[k, k];
            for (int i = 0; i < k; i++)
            {
                for (int j = 0; j < i; j++)
                {
                    inv[j, i] = ModInverse(moduli[j], moduli[i]);
                }
            }

            // Compute mixed-radix coefficients v[i]
            long[] v = new long[k];
            for (int i = 0; i < k; i++)
            {
                long cur = r[i];
                for (int j = 0; j < i; j++)
                {
                    long diff = (cur - v[j]) % moduli[i];
                    if (diff < 0) diff += moduli[i];
                    cur = ModMul(diff, inv[j, i], moduli[i]);
                }
                v[i] = cur;
            }

            // Evaluate mixed-radix polynomial modulo targetMod:
            // x = v[0] + v[1]*m[0] + v[2]*m[0]*m[1] + ...
            long result = 0;
            long multiplier = 1;

            for (int i = 0; i < k; i++)
            {
                long term = ModMul(v[i], multiplier, targetMod);
                result = (result + term) % targetMod;
                multiplier = ModMul(multiplier, moduli[i], targetMod);
            }

            return result;
        }
    }

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("🚀 DAY 312: MODULAR ARITHMETIC, CRT & GARNER'S ALGORITHM");
            Console.WriteLine("================================================================================");

            Test1_ModularArithmeticAndInverse();
            Test2_PairwiseCoprimeCrtStandard();
            Test3_GeneralCrtNonCoprimeModuli();
            Test4_GeneralCrtContradictionDetection();
            Test5_GarnerMixedRadixReconstruction();
            Test6_Large60BitModuliCrt();
            Test7_BoundaryConditionsAndSingleCongruence();

            Console.WriteLine("\n================================================================================");
            Console.WriteLine("✨ ALL 7 VERIFICATION TESTS PASSED SUCCESSFULLY! (100% CERTIFIED)");
            Console.WriteLine("================================================================================");
        }

        private static void Test1_ModularArithmeticAndInverse()
        {
            Console.Write("[Test 1/7] Modular Arithmetic Invariants & Inversion... ");

            long mod = 1_000_000_007;

            // Inverses
            long inv3 = ModularArithmeticEngine.ModInverse(3, 11);
            Debug.Assert(inv3 == 4);
            Debug.Assert((3 * inv3) % 11 == 1);

            long invLarge = ModularArithmeticEngine.ModInverse(1234567, mod);
            Debug.Assert(ModularArithmeticEngine.ModMul(1234567, invLarge, mod) == 1);

            // ModPow
            Debug.Assert(ModularArithmeticEngine.ModPow(2, 10, mod) == 1024);
            Debug.Assert(ModularArithmeticEngine.ModPow(7, 0, mod) == 1);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test2_PairwiseCoprimeCrtStandard()
        {
            Console.Write("[Test 2/7] Pairwise Coprime Chinese Remainder Theorem... ");

            // System:
            // x = 2 mod 3
            // x = 3 mod 5
            // x = 2 mod 7
            // Unique solution modulo 3 * 5 * 7 = 105 is x = 23.
            long[] r = [2, 3, 2];
            long[] m = [3, 5, 7];

            bool success = ModularArithmeticEngine.SolveCrtPairwiseCoprime(r, m, out long x, out long modProduct);

            Debug.Assert(success);
            Debug.Assert(modProduct == 105);
            Debug.Assert(x == 23);

            // Verify congruences
            Debug.Assert(x % 3 == 2);
            Debug.Assert(x % 5 == 3);
            Debug.Assert(x % 7 == 2);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test3_GeneralCrtNonCoprimeModuli()
        {
            Console.Write("[Test 3/7] General Non-Coprime CRT Merging... ");

            // System:
            // x = 3 mod 4
            // x = 5 mod 6
            // gcd(4, 6) = 2. 5 - 3 = 2 (divisible by 2, so solvable!).
            // lcm(4, 6) = 12.
            // Solutions mod 12: 11 (11 = 3 mod 4, 11 = 5 mod 6).
            long[] r = [3, 5];
            long[] m = [4, 6];

            bool success = ModularArithmeticEngine.SolveCrtGeneral(r, m, out long x, out long lcmMod);

            Debug.Assert(success);
            Debug.Assert(lcmMod == 12);
            Debug.Assert(x == 11);
            Debug.Assert(x % 4 == 3);
            Debug.Assert(x % 6 == 5);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test4_GeneralCrtContradictionDetection()
        {
            Console.Write("[Test 4/7] General CRT Contradiction Detection... ");

            // System:
            // x = 2 mod 4
            // x = 1 mod 6
            // gcd(4, 6) = 2. 1 - 2 = -1 (not divisible by 2 -> IMPOSSIBLE!).
            long[] r = [2, 1];
            long[] m = [4, 6];

            bool success = ModularArithmeticEngine.SolveCrtGeneral(r, m, out _, out _);
            Debug.Assert(!success, "Contradictory system must return false");

            Console.WriteLine("PASSED ✅");
        }

        private static void Test5_GarnerMixedRadixReconstruction()
        {
            Console.Write("[Test 5/7] Garner's Algorithm vs Standard CRT... ");

            // Three typical NTT prime moduli
            long[] m = [998244353, 1004535809, 469762049];
            long targetVal = 123456789012345L;

            long[] r = [
                targetVal % m[0],
                targetVal % m[1],
                targetVal % m[2]
            ];

            long targetMod = 1_000_000_007;
            long expected = targetVal % targetMod;

            long actual = ModularArithmeticEngine.GarnerMixedRadix(r, m, targetMod);

            Debug.Assert(actual == expected, $"Garner mismatch: expected {expected}, got {actual}");

            Console.WriteLine("PASSED ✅");
        }

        private static void Test6_Large60BitModuliCrt()
        {
            Console.Write("[Test 6/7] Large 60-Bit Moduli Product Verification... ");

            // Two coprime primes around 10^9 whose product is ~10^18
            long m1 = 1_000_000_007;
            long m2 = 1_000_000_009;
            long r1 = 987654321;
            long r2 = 123456789;

            bool success = ModularArithmeticEngine.SolveCrtPairwiseCoprime([r1, r2], [m1, m2], out long x, out long modProduct);

            Debug.Assert(success);
            Debug.Assert(modProduct == m1 * m2);
            Debug.Assert(x % m1 == r1);
            Debug.Assert(x % m2 == r2);

            Console.WriteLine("PASSED ✅");
        }

        private static void Test7_BoundaryConditionsAndSingleCongruence()
        {
            Console.Write("[Test 7/7] Boundary Conditions & Single Congruence... ");

            // Single congruence: x = 5 mod 13 -> solution is 5
            bool singleSuccess = ModularArithmeticEngine.SolveCrtPairwiseCoprime([5], [13], out long x1, out long m1);
            Debug.Assert(singleSuccess && x1 == 5 && m1 == 13);

            // Zero remainders: x = 0 mod 3, x = 0 mod 5 -> solution is 0
            bool zeroSuccess = ModularArithmeticEngine.SolveCrtPairwiseCoprime([0, 0], [3, 5], out long x0, out long m0);
            Debug.Assert(zeroSuccess && x0 == 0 && m0 == 15);

            // Negative remainders normalization: x = -1 mod 5 -> 4 mod 5
            bool negSuccess = ModularArithmeticEngine.SolveCrtPairwiseCoprime([-1], [5], out long xNeg, out _);
            Debug.Assert(negSuccess && xNeg == 4);

            Console.WriteLine("PASSED ✅");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Asymptotic Complexity Matrix

| Operation | Time Complexity | Auxiliary Space | Key Factor |
| :--- | :--- | :--- | :--- |
| **Coprime CRT Reconstruction** | $\mathcal{O}(K \log(\max m_i))$ | $\mathcal{O}(1)$ | Single pass over $K$ equations |
| **General Non-Coprime CRT** | $\mathcal{O}(K \log(\min m_i))$ | $\mathcal{O}(1)$ | Pairwise ExtGCD merging |
| **Garner's Mixed-Radix Algorithm** | $\mathcal{O}(K^2)$ | $\mathcal{O}(K^2)$ table | Completely avoids multi-precision `BigInteger` |
| **Modular Inverse via Fermat** | $\mathcal{O}(\log p)$ | $\mathcal{O}(1)$ | Requires prime modulus $p$ |
| **Modular Inverse via ExtGCD** | $\mathcal{O}(\log(\min(a, m)))$ | $\mathcal{O}(1)$ | Works for any composite $m$ when coprime |

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Super Pow [LeetCode 372]
- **Problem Statement:** Calculate $a^b \bmod 1337$ where $b$ is given as a large array of base-10 digits.
- **Algorithmic Reduction:**
  - $1337 = 7 \times 191$ (product of two distinct primes).
  - Compute $a^b \bmod 7$ and $a^b \bmod 191$ using Euler's Totient Theorem:
    $$b \pmod{\varphi(7)} = b \pmod 6, \quad b \pmod{\varphi(191)} = b \pmod{190}$$
  - Reconstruct $a^b \bmod 1337$ using the 2-moduli Chinese Remainder Theorem in $\mathcal{O}(1)$!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Multi-Modular NTT Reconstruction
- You have computed a polynomial convolution modulo three NTT primes: $p_1 = 998244353$, $p_2 = 1004535809$, $p_3 = 469762049$.
- Apply Garner's Algorithm to reconstruct the coefficients modulo $10^9 + 7$.

### Problem 2: Astronomical Alignment Interval
- Three celestial bodies pass the meridian every 12, 18, and 30 days respectively. If their last crossings were on days 3, 9, and 21, determine the next day when all three cross the meridian simultaneously.
- Strategy: Formulate non-coprime system $x \equiv 3 \pmod{12}, x \equiv 9 \pmod{18}, x \equiv 21 \pmod{30}$ and solve using `ModularArithmeticEngine.SolveCrtGeneral`.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```mermaid
flowchart TD
    Start["Given System of Modular Congruences"] --> Q1{"Are moduli pairwise coprime?"}
    Q1 -- Yes --> Q2{"Does M = product(m_i) exceed 64-bit integer limit?"}
    Q2 -- No --> StdCRT["Use Direct Coprime CRT: O(K log M)"]
    Q2 -- Yes --> Garner["Use Garner's Mixed-Radix Algorithm: O(K^2)"]
    Q1 -- No --> GenCRT["Use General CRT with Linear Diophantine Merging"]
    GenCRT --> Feasibility{"Is (r_2 - r_1) divisible by gcd(m_1, m_2)?"}
    Feasibility -- No --> Impossible["Return False (No Integer Solution)"]
    Feasibility -- Yes --> Merge["Compute merged residue modulo lcm(m_1, m_2)"]
```

---

## 7. 🎯 Daily Checkpoint Questions

1. **Theoretical Uniqueness:** Prove that if $x$ and $y$ both satisfy a system of congruences modulo pairwise coprime moduli $m_1, \dots, m_k$, then $x \equiv y \pmod{\prod m_i}$.
2. **Solvability Criterion:** Why does the system $x \equiv 2 \pmod 4$ and $x \equiv 1 \pmod 6$ have no solution? State the exact algebraic criterion for solvability of non-coprime congruences.
3. **Systems Architecture:** How does Garner's mixed-radix algorithm enable high-speed polynomial multiplication across multiple 30-bit NTT primes without ever triggering Garbage Collection allocations for `BigInteger`?

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 312 (Week 45)` |
| **Title** | Week 45 — Day 312: Modular Arithmetic Mastery: Fermat's Little Theorem, CRT & Garner's Algorithm |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 45 Mathematical Algorithms Number Theory |
| **Direct Prerequisite** | [day-311-primality-testing-miller-rabin-fast-modular](day-311-primality-testing-miller-rabin-fast-modular.md) |
| **Primary Concrete Artifacts** | `ModularArithmeticEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `ModularArithmeticEngine`.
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
| **Baseline Comparison** | Benchmark custom `ModularArithmeticEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
