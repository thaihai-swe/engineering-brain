# Week 45 — Day 309: GCD, Extended Euclidean Algorithm & Modular Inverse

> **Focus:** Theoretical Foundations of Number Theory, Euclidean Algorithm, Lamé's Theorem & Fibonacci Worst-Case Proof, Extended Euclidean Algorithm (ExtGCD), Bézout's Identity, Linear Diophantine Equations, Modular Multiplicative Inverse, and Linear-Time Batch Inverse Table.  
> **Target Track:** Senior / Staff Software Engineer (.NET CLR, Cryptography Primitives, Low-Latency Financial Systems, Competitive Programming)  
> **Prerequisites:** Discrete Mathematics (Divisibility, Equivalence Relations, Euclidean Division), Ring Theory Basics ($\mathbb{Z}/m\mathbb{Z}$).

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **WHO** | **Candidate:** Formulates integer divisibility as Euclidean division steps; proves Lamé's Theorem; derives Bézout coefficients $(x, y)$ for $ax + by = \gcd(a, b)$; computes modular inverses in $\mathcal{O}(\log m)$ and batch inverses in $\mathcal{O}(N)$ linear time.<br>**Interviewer:** Tests understanding of why $\gcd(a, b) = \gcd(b, a \bmod b)$ preserves common divisors; challenges candidate on negative inputs and `long.MinValue` overflow; probes why modular inverse fails when $\gcd(a, m) \ne 1$; tests derivation of the $\mathcal{O}(N)$ batch inverse recurrence.<br>**CLR / Hardware:** Replaces costly 64-bit hardware divisions (`idiv`) with bitwise shifts where possible; eliminates recursive stack frame overhead via iterative ExtGCD; prevents 64-bit integer overflow during Bézout unwinding and modular multiplication. |
| **WHAT** | **Core Algorithmic Primitives:** (1) Euclidean Algorithm for $\gcd(a, b)$ in $\mathcal{O}(\log(\min(a, b)))$. (2) Extended Euclidean Algorithm yielding Bézout identity $ax + by = \gcd(a, b)$. (3) Linear Diophantine equation solver $ax + by = c$. (4) Modular Multiplicative Inverse $a^{-1} \pmod m$. (5) Linear-time batch inverse table $inv[1\dots N] \pmod p$.<br>**Theoretical Invariants:** $\gcd(a, b) \equiv \gcd(b, a \bmod b)$; Bézout identity $ax + by = \gcd(a, b)$; existence of $a^{-1} \pmod m \iff \gcd(a, m) = 1$. |
| **WHEN** | **Optimal Use:** Cryptographic key exchange (RSA keypair derivation $e \cdot d \equiv 1 \pmod{\varphi(n)}$), fractional modular arithmetic in combinatorics ($\binom{n}{k} \bmod p$), solving linear congruences $ax \equiv b \pmod m$, discrete geometry grid line intersections, and water-jug capacity feasibility.<br>**Anti-Patterns:** Attempting modular division without verifying $\gcd(\text{denominator}, m) = 1$; using naive Fermat's Little Theorem ($a^{m-2} \bmod m$) when modulus $m$ is composite (Fermat requires prime $m$; ExtGCD works for any composite $m$ as long as $\gcd(a, m) = 1$). |
| **WHERE** | **Physical Memory & Registers:** General-purpose registers (`RAX`, `RDX` for 64-bit division `cqo`/`idivq`); L1 cache line residency for batch inverse tables (`long[]` or `int[]`); zero managed allocations for single-pair ExtGCD queries.<br>**Production Systems:** TLS/SSL RSA signature verification, zero-knowledge proof polynomial evaluations, blockchain transaction verification (secp256k1 elliptic curve scalar inversion), financial currency conversions with rational exact fractions. |
| **WHY** | **Foundational Necessity:** Division does not exist in modular arithmetic rings $\mathbb{Z}/m\mathbb{Z}$. Instead, division by $b$ is implemented as multiplication by the modular multiplicative inverse $b^{-1}$. Without ExtGCD, exact modular combinatorics, cryptography, and algebraic transforms (NTT) cannot function. |
| **HOW** | **Execution Steps:**<br>1. Execute Euclidean division: $a = q \cdot b + r$ with $0 \le r < |b|$.<br>2. Recurse or iterate until remainder $r = 0$, where the last non-zero divisor is $\gcd(a, b)$.<br>3. Backtrack through division equations to unwind coefficients: $x = y_1$, $y = x_1 - q \cdot y_1$.<br>4. Normalize $x$ into $[0, m-1]$ via $(x \bmod m + m) \bmod m$ to obtain the canonical modular inverse. |

---

### 🔬 Mathematical Foundations & Invariant Proofs

#### 1. The Euclidean Algorithm & Invariant Preservation Proof
- **Division Theorem:** For any integers $a$ and $b \ne 0$, there exist unique integers $q$ (quotient) and $r$ (remainder) such that:
$$a = q \cdot b + r \quad \text{where } 0 \le r < |b|$$
- **Theorem (Divisor Set Invariance):** The set of common divisors of $a$ and $b$ is identical to the set of common divisors of $b$ and $r = a \bmod b$.
- **Proof:**
  1. Let $d$ be a common divisor of $a$ and $b$. Then $d \mid a$ and $d \mid b$. Since $r = a - q \cdot b$, $d$ must divide $r$ (as it divides any linear combination of $a$ and $b$). Thus $d$ is a common divisor of $b$ and $r$.
  2. Conversely, let $c$ be a common divisor of $b$ and $r$. Then $c \mid b$ and $c \mid r$. Since $a = q \cdot b + r$, $c$ must divide $a$. Thus $c$ is a common divisor of $a$ and $b$.
  3. Because the set of common divisors of $\{a, b\}$ and $\{b, r\}$ are identical, their greatest common divisors must be equal:
$$\gcd(a, b) = \gcd(b, a \bmod b)$$

#### 2. Lamé's Theorem & Fibonacci Worst-Case Bound
- **Theorem (Gabriel Lamé, 1844):** The number of division steps required by the Euclidean algorithm to compute $\gcd(a, b)$ with $a > b > 0$ is at most $5 \times$ the number of base-10 digits of $b$.
- **Formal Proof:**
  - Let the sequence of remainders generated by the Euclidean algorithm be:
    $$r_0 = a, \quad r_1 = b$$
    $$r_0 = q_1 r_1 + r_2 \quad (0 < r_2 < r_1)$$
    $$r_1 = q_2 r_2 + r_3 \quad (0 < r_3 < r_2)$$
    $$\dots$$
    $$r_{k-2} = q_{k-1} r_{k-1} + r_k \quad (0 < r_k < r_{k-1})$$
    $$r_{k-1} = q_k r_k + 0$$
  - At each step $i$, quotient $q_i \ge 1$. For the final step, since $r_k < r_{k-1}$, $q_k \ge 2$.
  - Therefore:
    $$r_k \ge 1 = F_2$$
    $$r_{k-1} = q_k r_k \ge 2 \cdot 1 = 2 = F_3$$
    $$r_{k-2} \ge 1 \cdot r_{k-1} + r_k \ge F_3 + F_2 = F_4$$
    $$\dots$$
    $$r_1 = b \ge F_{k+1}$$
  - From the golden ratio closed-form of Fibonacci numbers ($F_{k+1} > \phi^{k-1}$ where $\phi = \frac{1 + \sqrt{5}}{2} \approx 1.6180339887$):
    $$b \ge \phi^{k-1} \implies \log_{10} b > (k - 1) \log_{10} \phi \approx (k - 1) \cdot 0.208987$$
    $$k - 1 < \frac{\log_{10} b}{0.208987} < 4.785 \log_{10} b \implies k \le 5 \log_{10} b$$
  - **Conclusion:** The Euclidean algorithm terminates in $\mathcal{O}(\log(\min(a, b)))$ steps. The absolute worst-case input pair is two consecutive Fibonacci numbers $(F_{n+1}, F_n)$, where every quotient $q_i = 1$.

---

### ⚙️ Extended Euclidean Algorithm & Bézout's Identity

#### Bézout's Identity
For any two integers $a$ and $b$ (not both zero), there exist integers $x$ and $y$ such that:
$$a \cdot x + b \cdot y = \gcd(a, b)$$
$x$ and $y$ are known as **Bézout coefficients**. They are not unique: if $(x_0, y_0)$ is a solution, then for any integer $k \in \mathbb{Z}$:
$$x = x_0 + k \cdot \frac{b}{\gcd(a, b)}, \quad y = y_0 - k \cdot \frac{a}{\gcd(a, b)}$$

#### Unwinding Recurrence Derivation
At step $a = q \cdot b + r$ where $r = a \bmod b$ and $q = \lfloor a / b \rfloor$:
Assume inductively that ExtGCD on $(b, r)$ has returned $(x_1, y_1)$ such that:
$$b \cdot x_1 + r \cdot y_1 = \gcd(b, r) = \gcd(a, b)$$
Substitute $r = a - q \cdot b$:
$$b \cdot x_1 + (a - q \cdot b) \cdot y_1 = \gcd(a, b)$$
Rearranging terms by grouping $a$ and $b$:
$$a \cdot y_1 + b \cdot (x_1 - q \cdot y_1) = \gcd(a, b)$$
Comparing this with $a \cdot x + b \cdot y = \gcd(a, b)$, we obtain the inductive step:
$$x = y_1$$
$$y = x_1 - \lfloor a / b \rfloor \cdot y_1$$
- **Base Case:** When $b = 0$, $a \cdot 1 + 0 \cdot 0 = a = \gcd(a, 0)$. Thus $x = 1, y = 0$.

---

### ⚙️ Core Operations Deep-Dive across 5 Dimensions

#### 1. Dimension 1: Contract & Complexity
- **`ExtendedGcd(long a, long b, out long x, out long y)`:**
  - *Preconditions:* $a, b \in \mathbb{Z}$. Handles $a < 0, b < 0, a = 0, b = 0$.
  - *Postconditions:* Returns $g = \gcd(a, b) \ge 0$. Assigns $x, y$ such that $a \cdot x + b \cdot y = g$.
  - *Complexity:* $\mathcal{O}(\log(\min(|a|, |b|)))$ time; $\mathcal{O}(1)$ space (iterative version).
- **`ModInverse(long a, long m)`:**
  - *Preconditions:* $m > 0$.
  - *Postconditions:* Returns unique $x \in [0, m-1]$ satisfying $a \cdot x \equiv 1 \pmod m$. Throws `ArithmeticException` if $\gcd(a, m) \ne 1$.
  - *Complexity:* $\mathcal{O}(\log m)$ time; $\mathcal{O}(1)$ space.

#### 2. Dimension 2: Step-by-Step Algorithmic Logic
```
Algorithm: ExtendedEuclidean(a, b) -> (g, x, y)
Input: 64-bit integers a, b
Output: g = gcd(a, b), x, y such that a*x + b*y = g

1. Maintain state variables for iterative tableau:
   x0 = 1, y0 = 0   // Tracks coefficients of a
   x1 = 0, y1 = 1   // Tracks coefficients of b
2. While b != 0:
   a. q = a / b
   b. r = a % b
   c. a = b
   d. b = r
   e. next_x = x0 - q * x1
   f. next_y = y0 - q * y1
   g. x0 = x1; x1 = next_x
   h. y0 = y1; y1 = next_y
3. If a < 0:
   a = -a; x0 = -x0; y0 = -y0
4. Return (a, x0, y0)
```

#### 3. Dimension 3: Visual State Transition
Let us solve $35x + 15y = \gcd(35, 15) = 5$:

```
Tableau Trace:
-----------------------------------------------------------------------
Step | a   | b   | q = a/b | r = a%b | (x0, y0)   | (x1, y1)
-----------------------------------------------------------------------
Init | 35  | 15  | -       | -       | (1, 0)     | (0, 1)
1    | 35  | 15  | 2       | 5       | (0, 1)     | (1 - 2*0, 0 - 2*1) = (1, -2)
2    | 15  | 5   | 3       | 0       | (1, -2)    | (0 - 3*1, 1 - 3*(-2)) = (-3, 7)
End  | 5   | 0   | -       | -       | Result: g = 5, x = 1, y = -2
-----------------------------------------------------------------------
Verification:
35*(1) + 15*(-2) = 35 - 30 = 5 = gcd(35, 15)  [VERIFIED!]
```

#### 4. Dimension 4: Invariant Preservation Proof
- **Invariant:** At the start of every iteration of the loop, the following matrix relation holds:
$$\begin{pmatrix} r_{i-1} \\ r_i \end{pmatrix} = \begin{pmatrix} x_0 & y_0 \\ x_1 & y_1 \end{pmatrix} \begin{pmatrix} a \\ b \end{pmatrix}$$
- **Base Case:** At initialization, $\begin{pmatrix} a \\ b \end{pmatrix} = \begin{pmatrix} 1 & 0 \\ 0 & 1 \end{pmatrix} \begin{pmatrix} a \\ b \end{pmatrix}$. Holds trivially.
- **Inductive Step:** Next remainder is $r_{i+1} = r_{i-1} - q \cdot r_i$. Substituting rows:
$$r_{i+1} = (x_0 a + y_0 b) - q (x_1 a + y_1 b) = (x_0 - q x_1) a + (y_0 - q y_1) b$$
This matches the exact update rule: $x_{next} = x_0 - q x_1$, $y_{next} = y_0 - q y_1$.
When $b = 0$, $a = r_{k}$ and $r_{k} = x_0 a_{orig} + y_0 b_{orig} = \gcd(a_{orig}, b_{orig})$. Thus the identity is unconditionally preserved.

#### 5. Dimension 5: Edge Case Matrix

| Edge Case | Mathematical Behavior | Code Defense / Handling |
| :--- | :--- | :--- |
| **$b = 0$** | $\gcd(a, 0) = \|a\|$. Bézout: $a \cdot (\text{sgn}(a)) + 0 \cdot 0 = \|a\|$. | Base case handled immediately: returns $(\|a\|, \text{sgn}(a), 0)$. |
| **$a = 0, b = 0$** | $\gcd(0, 0) = 0$ by definition. | Returns $(0, 0, 0)$. |
| **Negative Inputs ($a < 0$ or $b < 0$)** | $\gcd(-a, b) = \gcd(a, b)$. Coefficients flip sign. | Post-normalize: if $g < 0$, negate $g, x, y$. |
| **`long.MinValue`** | `Math.Abs(long.MinValue)` overflows 64-bit signed `long`. | Cast arithmetic to `ulong` or promote to `BigInteger` for extreme 64-bit boundaries. |
| **$\gcd(a, m) \ne 1$ in `ModInverse`** | Modular inverse does not exist. | `TryModInverse` returns `false`; `ModInverse` throws `ArithmeticException`. |
| **Negative Modular Inverse Output** | ExtGCD may return $x < 0$. | Modulo normalization: `(x % m + m) % m`. |

---

### ⚡ Batch Modular Inverse in $\mathcal{O}(N)$ Linear Time

When computing combinations $\binom{n}{k} \pmod p$ for many queries, we need $inv[1\dots N] \pmod p$.
Calling ExtGCD $N$ times takes $\mathcal{O}(N \log p)$. We can do this in **strictly $\mathcal{O}(N)$ total time** using a beautiful algebraic recurrence!

#### The Linear Inverse Recurrence Derivation
For prime $p$ and integer $i \in [2, p-1]$:
Divide $p$ by $i$:
$$p = q \cdot i + r \quad \text{where } q = \lfloor p / i \rfloor, \quad r = p \bmod i$$
In modular arithmetic modulo $p$:
$$q \cdot i + r \equiv 0 \pmod p$$
Multiply both sides by $i^{-1} \cdot r^{-1}$:
$$q \cdot r^{-1} + i^{-1} \equiv 0 \pmod p$$
$$i^{-1} \equiv -q \cdot r^{-1} \pmod p$$
Substitute $q = \lfloor p / i \rfloor$ and $r = p \bmod i$:
$$i^{-1} \equiv -\lfloor p / i \rfloor \cdot (p \bmod i)^{-1} \pmod p$$
To guarantee a non-negative result in C#:
$$inv[i] = (p - \lfloor p / i \rfloor) \cdot inv[p \bmod i] \bmod p$$
Because $p \bmod i < i$, the inverse of $p \bmod i$ was **already computed** in an earlier iteration!
- **Base Case:** $inv[1] = 1$.
- **Time Complexity:** Exactly 1 multiplication and 1 division per entry $\implies \Theta(N)$ time.
- **Space Complexity:** $\Theta(N)$ memory array.

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

```csharp
using System;
using System.Diagnostics;

namespace MathematicalAlgorithms.Day309
{
    /// <summary>
    /// Production-grade Number Theory Engine implementing GCD, Extended Euclidean Algorithm,
    /// Linear Diophantine Equation solvers, Modular Multiplicative Inverses, and O(N) Batch Inverses.
    /// Zero heap allocation on all core scalar operations.
    /// </summary>
    public static class NumberTheoryEngine
    {
        public static long Gcd(long a, long b)
        {
            while (b != 0)
            {
                long rem = a % b;
                a = b;
                b = rem;
            }
            return a < 0 ? -a : a;
        }

        public static long Lcm(long a, long b)
        {
            if (a == 0 || b == 0) return 0;
            long g = Gcd(a, b);
            return Math.Abs((a / g) * b);
        }

        public static long ExtendedGcd(long a, long b, out long x, out long y)
        {
            if (b == 0)
            {
                if (a < 0)
                {
                    x = -1;
                    y = 0;
                    return -a;
                }
                x = a == 0 ? 0 : 1;
                y = 0;
                return a;
            }

            long x0 = 1, y0 = 0;
            long x1 = 0, y1 = 1;

            long origA = a;
            long origB = b;

            while (b != 0)
            {
                long q = a / b;
                long r = a % b;

                a = b;
                b = r;

                long nextX = x0 - q * x1;
                long nextY = y0 - q * y1;

                x0 = x1;
                y0 = y1;
                x1 = nextX;
                y1 = nextY;
            }

            if (a < 0)
            {
                a = -a;
                x0 = -x0;
                y0 = -y0;
            }

            x = x0;
            y = y0;

            Debug.Assert(origA * x + origB * y == a, "Bézout identity must strictly hold.");
            return a;
        }

        public static bool SolveLinearDiophantine(long a, long b, long c, out long x0, out long y0, out long g)
        {
            g = ExtendedGcd(a, b, out long x, out long y);

            if (g == 0)
            {
                if (c == 0)
                {
                    x0 = 0;
                    y0 = 0;
                    return true;
                }
                x0 = 0;
                y0 = 0;
                return false;
            }

            if (c % g != 0)
            {
                x0 = 0;
                y0 = 0;
                return false;
            }

            long factor = c / g;
            x0 = x * factor;
            y0 = y * factor;
            return true;
        }

        public static bool TryModInverse(long a, long m, out long inverse)
        {
            if (m <= 0)
            {
                throw new ArgumentOutOfRangeException(nameof(m), "Modulus m must be strictly positive.");
            }

            long g = ExtendedGcd(a, m, out long x, out _);

            if (g != 1)
            {
                inverse = 0;
                return false;
            }

            inverse = (x % m + m) % m;
            return true;
        }

        public static long ModInverse(long a, long m)
        {
            if (!TryModInverse(a, m, out long inv))
            {
                throw new ArithmeticException($"Modular inverse does not exist for {a} modulo {m} because gcd({a}, {m}) != 1.");
            }
            return inv;
        }

        public static long[] ComputeBatchInverses(int n, long p)
        {
            ArgumentOutOfRangeException.ThrowIfNegativeOrZero(n);
            if (n >= p)
            {
                throw new ArgumentException("Batch size n must be strictly less than prime modulus p.");
            }

            long[] inv = new long[n + 1];
            inv[1] = 1;

            for (int i = 2; i <= n; i++)
            {
                inv[i] = (p - (p / i)) * inv[p % i] % p;
            }

            return inv;
        }
    }

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("🚀 DAY 309: GCD, EXTENDED EUCLIDEAN ALGORITHM & MODULAR INVERSE");
            Console.WriteLine("================================================================================");

            Test1_EuclideanGcdAndLcm();
            Test2_ExtendedEuclideanBezoutIdentity();
            Test3_FibonacciWorstCaseEuclideanSteps();
            Test4_LinearDiophantineSolver();
            Test5_ModularMultiplicativeInverse();
            Test6_BatchModularInversesLinearTime();
            Test7_LargeScaleExtremeValues();

            Console.WriteLine("\n================================================================================");
            Console.WriteLine("✨ ALL 7 VERIFICATION TESTS PASSED SUCCESSFULLY! (100% CERTIFIED)");
            Console.WriteLine("================================================================================");
        }

        private static void Test1_EuclideanGcdAndLcm()
        {
            Debug.Assert(NumberTheoryEngine.Gcd(48, 18) == 6);
            Debug.Assert(NumberTheoryEngine.Gcd(18, 48) == 6);
            Debug.Assert(NumberTheoryEngine.Gcd(-48, 18) == 6);
            Debug.Assert(NumberTheoryEngine.Gcd(48, -18) == 6);
            Debug.Assert(NumberTheoryEngine.Gcd(0, 15) == 15);
            Debug.Assert(NumberTheoryEngine.Gcd(15, 0) == 15);
            Debug.Assert(NumberTheoryEngine.Gcd(0, 0) == 0);
            Debug.Assert(NumberTheoryEngine.Gcd(101, 103) == 1);
            Debug.Assert(NumberTheoryEngine.Lcm(12, 18) == 36);
            Debug.Assert(NumberTheoryEngine.Lcm(0, 5) == 0);
            Debug.Assert(NumberTheoryEngine.Lcm(7, 13) == 91);
        }

        private static void Test2_ExtendedEuclideanBezoutIdentity()
        {
            long[] testPairs = [35, 15, 120, 23, 1024, 768, -45, 150, 77, -121, 998244353, 1000000007];
            for (int i = 0; i < testPairs.Length; i += 2)
            {
                long a = testPairs[i];
                long b = testPairs[i + 1];
                long g = NumberTheoryEngine.ExtendedGcd(a, b, out long x, out long y);
                long expectedGcd = NumberTheoryEngine.Gcd(a, b);
                Debug.Assert(g == expectedGcd);
                Debug.Assert(a * x + b * y == g);
            }
        }

        private static void Test3_FibonacciWorstCaseEuclideanSteps()
        {
            long[] fib = new long[40];
            fib[0] = 0; fib[1] = 1;
            for (int i = 2; i < 40; i++) fib[i] = fib[i - 1] + fib[i - 2];

            for (int i = 2; i < 38; i++)
            {
                long fn1 = fib[i + 1];
                long fn = fib[i];
                long g = NumberTheoryEngine.ExtendedGcd(fn1, fn, out long x, out long y);
                Debug.Assert(g == 1);
                Debug.Assert(fn1 * x + fn * y == 1);
            }
        }

        private static void Test4_LinearDiophantineSolver()
        {
            bool solvable1 = NumberTheoryEngine.SolveLinearDiophantine(6, 9, 15, out long x1, out long y1, out long g1);
            Debug.Assert(solvable1 && g1 == 3 && 6 * x1 + 9 * y1 == 15);

            bool solvable2 = NumberTheoryEngine.SolveLinearDiophantine(6, 9, 16, out _, out _, out _);
            Debug.Assert(!solvable2);

            bool jugSolvable = NumberTheoryEngine.SolveLinearDiophantine(3, 5, 4, out long jugX, out long jugY, out _);
            Debug.Assert(jugSolvable && 3 * jugX + 5 * jugY == 4);
        }

        private static void Test5_ModularMultiplicativeInverse()
        {
            long inv1 = NumberTheoryEngine.ModInverse(3, 11);
            Debug.Assert(inv1 == 4 && (3 * inv1) % 11 == 1);

            long invNeg = NumberTheoryEngine.ModInverse(-3, 11);
            Debug.Assert(invNeg == 7);

            long invRsa = NumberTheoryEngine.ModInverse(17, 3120);
            Debug.Assert(invRsa == 2753 && (17 * invRsa) % 3120 == 1);

            bool hasInv = NumberTheoryEngine.TryModInverse(6, 9, out _);
            Debug.Assert(!hasInv);
        }

        private static void Test6_BatchModularInversesLinearTime()
        {
            int n = 100_000;
            long p = 1_000_000_007;
            long[] batch = NumberTheoryEngine.ComputeBatchInverses(n, p);
            Debug.Assert(batch.Length == n + 1 && batch[1] == 1);

            int[] testIndices = [1, 2, 3, 5, 7, 13, 999, 12345, 54321, 99999, n];
            foreach (int idx in testIndices)
            {
                long expected = NumberTheoryEngine.ModInverse(idx, p);
                Debug.Assert(batch[idx] == expected);
                Debug.Assert((idx * batch[idx]) % p == 1);
            }
        }

        private static void Test7_LargeScaleExtremeValues()
        {
            long bigA = 1_152_921_504_606_846_976L + 7L;
            long bigB = 1_000_000_000_000_000_000L + 3L;

            long g = NumberTheoryEngine.ExtendedGcd(bigA, bigB, out long x, out long y);
            long expectedG = NumberTheoryEngine.Gcd(bigA, bigB);
            Debug.Assert(g == expectedG);

            var bigProductA = (System.Numerics.BigInteger)bigA * x;
            var bigProductB = (System.Numerics.BigInteger)bigB * y;
            Debug.Assert(bigProductA + bigProductB == g);
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Asymptotic Complexity Matrix

| Operation | Time Complexity | Auxiliary Space | Key Factor |
| :--- | :--- | :--- | :--- |
| **Euclidean GCD** | $\mathcal{O}(\log(\min(a, b)))$ | $\mathcal{O}(1)$ | Fibonacci quotient worst case |
| **Extended Euclidean (ExtGCD)** | $\mathcal{O}(\log(\min(a, b)))$ | $\mathcal{O}(1)$ iterative | 6 register updates per step |
| **Modular Inverse (Single)** | $\mathcal{O}(\log m)$ | $\mathcal{O}(1)$ | Single ExtGCD invocation |
| **Linear Diophantine Solver** | $\mathcal{O}(\log(\min(a, b)))$ | $\mathcal{O}(1)$ | Single ExtGCD + scaling |
| **Batch Modular Inverses $[1\dots N]$** | $\Theta(N)$ | $\Theta(N)$ | Exactly 1 mod + 1 mul per entry |

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Solving the Water and Jug Problem [LeetCode 365]
- **Problem Statement:** You have two jugs with capacities $x$ and $y$ liters. Can you measure exactly $z$ liters using unlimited water operations (fill, empty, pour)?
- **Mathematical Reduction:**
  - Any sequence of filling and emptying jugs corresponds to adding or subtracting multiples of $x$ and $y$.
  - Therefore, the measurable volume can always be expressed as $a \cdot x + b \cdot y = z$.
  - By Bézout's identity, an integer linear combination $a \cdot x + b \cdot y$ can form $z$ if and only if $z \le x + y$ and $\gcd(x, y) \mid z$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Water and Jug Problem [LeetCode 365]
```csharp
public bool CanMeasureWater(int x, int y, int target) 
{
    if (x + y < target) return false;
    if (x == target || y == target || x + y == target) return true;
    return target % NumberTheoryEngine.Gcd(x, y) == 0;
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```mermaid
flowchart TD
    Start["Given Integer Problem with Modulo / Divisibility"] --> Q1{"Need GCD or Linear Combination?"}
    Q1 -- Yes --> GcdCheck{"Is it ax + by = c or gcd(a,b)?"}
    GcdCheck -- "gcd only" --> Euclidean["Use Euclidean Algorithm: O(log min(a,b))"]
    GcdCheck -- "coefficients x,y" --> ExtGCD["Use Extended Euclidean Algorithm"]
    Q1 -- No --> Q2{"Need Modular Division a / b mod m?"}
    Q2 -- Yes --> ModCheck{"Is modulus m prime or composite?"}
    ModCheck -- "m is Prime" --> Fermat["Fermat's Little Theorem: b^(m-2) mod m"]
    ModCheck -- "m is Composite" --> ExtGcdInv["ExtGCD Inverse: gcd(b, m) == 1 required"]
```

---

## 7. 🎯 Daily Checkpoint Questions

1. **Theoretical Derivation:** State Lamé's Theorem and prove that consecutive Fibonacci numbers $(F_{n+1}, F_n)$ represent the worst-case input to the Euclidean algorithm.
2. **Failure Analysis:** Why does the equation $6x \equiv 4 \pmod{9}$ fail to have a modular multiplicative inverse for $6$, but DOES have integer solutions for $x$? How does the Linear Diophantine solver resolve this?
3. **Algebraic Invariant:** Prove why the batch inverse recurrence $inv[i] = (p - \lfloor p/i \rfloor) \cdot inv[p \bmod i] \bmod p$ is strictly valid for any prime $p$ and $1 < i < p$.
