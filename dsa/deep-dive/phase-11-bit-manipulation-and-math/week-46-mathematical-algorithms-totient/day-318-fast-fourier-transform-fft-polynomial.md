# Week 46 — Day 318: Fast Fourier Transform (FFT): Polynomial Multiplication $\mathcal{O}(N \log N)$

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 🧭 The 5W1H Framework Analysis

```
                              ┌────────────────────────────────────────┐
                              │      FAST FOURIER TRANSFORM (FFT)      │
                              │     POLYNOMIAL MULTIPLICATION O(N log N)│
                              └──────────────────┬─────────────────────┘
                                                 │
            ┌───────────────────────────┬────────┴────────────┬────────────────────────────┐
            ▼                           ▼                     ▼                            ▼
     [WHO / AUDIENCE]            [WHAT / CORE]          [WHEN TO USE]                [WHERE / MEMORY]
  • Signal Processing Eng.    • Cooley-Tukey Radix-2 • Degree N ≤ 10⁶             • Contiguous Complex[]
  • Staff Algorithmic Eng.    • Bit-Reversal Indexing• Arbitrary BigInt Mult      • Value-type struct (16B)
  • Competitive Programmers   • Butterfly Network    • Wildcard String Matching   • Zero GC allocations
                              • Convolution Theorem  • Subset Sum Counts          • In-place buffer reuse
                                                 │
                                                 ├─────────────────────────────────────────┐
                                                 ▼                                         ▼
                                          [WHY IT MATTERS]                           [HOW IT WORKS]
                                    • Naive polynomial product is O(N²)         • Map coeffs to point-values
                                    • Evaluates at complex roots of unity       • Pointwise product in O(N)
                                    • Transforms convolution into dot product   • Inverse FFT interpolates back
                                    • Core of modern DSP & computer algebra       to coefficients in O(N log N)
```

#### 1. WHO
- **The Staff Algorithms & Systems Engineer:** Replaces naive $\mathcal{O}(N^2)$ convolution loops with $\mathcal{O}(N \log N)$ Fast Fourier Transforms, powering digital signal processing (DSP), computer algebra systems (CAS), string search with wildcards, and cryptographic big integer arithmetic.
- **The Competitive Programmer:** Converts complex combinatorial convolution problems (subset sum counting, string pattern matching with wildcards, tree path convolutions) into polynomial multiplication.
- **The CPU Hardware Subsystem:** Processes complex butterfly networks using contiguous arrays of value-type `Complex` structs (`16` bytes: two 64-bit IEEE 754 `double` fields). Eliminates heap indirection and object headers, maximizing L1/L2 data cache throughput.

#### 2. WHAT
- **Polynomial Representations:**
  - **Coefficient Representation:** $A(x) = a_0 + a_1 x + a_2 x^2 + \dots + a_{n-1} x^{n-1}$. Multiplying two polynomials of degree $< n$ naively requires $\mathcal{O}(n^2)$ scalar multiplications.
  - **Point-Value Representation:** A polynomial of degree $< n$ is uniquely determined by its values at $n$ distinct points: $\{(x_0, y_0), (x_1, y_1), \dots, (x_{n-1}, y_{n-1})\}$. Pointwise multiplication of two polynomials in this representation takes strictly $\mathcal{O}(n)$ time: $C(x_k) = A(x_k) \cdot B(x_k)$.
- **Discrete Fourier Transform (DFT):** Evaluates a polynomial $A(x)$ at the $n$ complex $n$-th **roots of unity**:
  $$\omega_n^k = e^{2\pi i k / n} = \cos\left(\frac{2\pi k}{n}\right) + i \sin\left(\frac{2\pi k}{n}\right) \quad (k = 0, 1, \dots, n-1)$$
- **The Cooley-Tukey Radix-2 Decimation-In-Time (DIT) Algorithm:**
  Splits $A(x)$ into even and odd index polynomials of degree $n/2$:
  $$A(x) = A_{\text{even}}(x^2) + x A_{\text{odd}}(x^2)$$
  Using the cancellation lemma $\omega_n^{2k} = \omega_{n/2}^k$ and symmetry lemma $\omega_n^{k + n/2} = -\omega_n^k$, both halves are evaluated in $\mathcal{O}(n \log n)$ time.
- **The Butterfly Network:** The elementary operational unit combining sub-results:
  $$A(\omega_n^k) = A_{\text{even}}(\omega_{n/2}^k) + \omega_n^k A_{\text{odd}}(\omega_{n/2}^k)$$
  $$A(\omega_n^{k + n/2}) = A_{\text{even}}(\omega_{n/2}^k) - \omega_n^k A_{\text{odd}}(\omega_{n/2}^k)$$
- **Bit-Reversal Permutation:** Reorders the input array in-place so that the Cooley-Tukey algorithm can be executed **iteratively** from bottom to top, eliminating recursion and call-stack overhead.
- **Inverse DFT (IDFT):** Interpolates point-values back into polynomial coefficients by applying the same FFT with conjugate roots of unity $\omega_n^{-k}$ and dividing the final amplitudes by $n$.
- **The Convolution Theorem:**
  $$A * B = \operatorname{IDFT}(\operatorname{DFT}(A) \odot \operatorname{DFT}(B))$$

#### 3. WHEN
- **When to Use FFT:**
  - Multiplying polynomials of degree $N \ge 64$ (where FFT outperforms naive $\mathcal{O}(N^2)$).
  - Multiplying arbitrary-precision integers with thousands of digits (Schönhage–Strassen / Karatsuba crossover).
  - String matching with wildcards (e.g., `'?'` matching any character).
  - Generating function convolutions where counts of combinations are required.
- **When NOT to Use FFT:**
  - Exact modular convolutions mod large primes where floating-point rounding errors would corrupt integers: Use the **Number Theoretic Transform (NTT)** instead.
  - Very small polynomials ($N < 64$): Naive multiplication has lower constant overhead and zero trigonometric setup costs.

#### 4. WHERE
- **Memory Architecture & Cache Footprint:**
  - `Complex` struct: 16 bytes (`double Real`, `double Imag`).
  - For $N = 2^{20} \approx 10^6$ elements, array size is $10^6 \times 16\text{ bytes} \approx 16\text{ MB}$, fitting within standard L3 CPU cache.
  - In-place bit-reversal and butterfly updates operate directly on the allocated buffer, requiring zero garbage collection during execution.
- **Production Systems:**
  - Audio processing, seismic imaging, and telecommunications (OFDM modulation).
  - High-performance computer algebra libraries (GMP, FLINT, SymPy).

#### 5. WHY
- **Compressing $\mathcal{O}(N^2)$ to $\mathcal{O}(N \log N)$:**
  For $N = 100,000$:
  - Naive convolution: $100,000^2 = 10,000,000,000$ operations ($\approx 10$ seconds).
  - FFT convolution: $2^{18} \cdot 18 \approx 4,700,000$ operations ($\approx 5$ milliseconds). A speedup of over $2,000\times$!

#### 6. HOW
- **The 4-Step Engineering Paradigm:**
  1. **Padding:** Pad coefficient arrays to the smallest power of 2 such that $N \ge \deg(A) + \deg(B) + 1$.
  2. **Forward FFT:** Transform $A$ and $B$ from coefficient form to point-value form: $\hat{A} = \operatorname{FFT}(A)$, $\hat{B} = \operatorname{FFT}(B)$.
  3. **Pointwise Multiplication:** Multiply frequency components: $\hat{C}[k] = \hat{A}[k] \cdot \hat{B}[k]$ for $0 \le k < N$.
  4. **Inverse FFT & Rounding:** Transform back $\tilde{C} = \operatorname{IFFT}(\hat{C})$, and round the real parts to the nearest integer: $c_k = \lfloor \operatorname{Re}(\tilde{C}[k]) + 0.5 \rfloor$.

---

### 📐 Complex Roots of Unity & The Butterfly Network

#### 1. Algebraic Properties of Roots of Unity
The complex numbers $\omega_n^k = e^{2\pi i k / n} = \cos(2\pi k / n) + i \sin(2\pi k / n)$ form a cyclic group of order $n$ under multiplication.
1. **Cancellation Lemma:** For any integers $n \ge 0, k \ge 0$, and $d > 0$:
   $$\omega_{dn}^{dk} = e^{2\pi i (dk) / (dn)} = e^{2\pi i k / n} = \omega_n^k$$
   In particular, for even $n$:
   $$\omega_n^{2k} = \omega_{n/2}^k$$
2. **Symmetry Lemma (Half-Period Negation):** For even $n > 0$ and any integer $k$:
   $$\omega_n^{k + n/2} = \omega_n^k \cdot \omega_n^{n/2} = \omega_n^k \cdot e^{i \pi} = -\omega_n^k$$
3. **Summation Lemma (Orthogonality):**
   $$\sum_{j=0}^{n-1} (\omega_n^k)^j = \begin{cases} n & \text{if } k \equiv 0 \pmod n \\ 0 & \text{if } k \not\equiv 0 \pmod n \end{cases}$$
   This orthogonality property is the exact mathematical reason why the Inverse DFT successfully recovers the original coefficients!

```
COMPLEX ROOTS OF UNITY ON THE UNIT CIRCLE (n = 8):

                       Im
                       │    ω₈² = i
                       │     •
             ω₈³ •     │     • ω₈¹
                       │
       ω₈⁴ = -1 ───────┼───────• ω₈⁰ = 1   Re
                       │
             ω₈⁵ •     │     • ω₈⁷
                       │     •
                       │    ω₈⁶ = -i
```

---

#### 2. The Butterfly Operation

```
                 u = a[i + k]
x[i + k]       ───────────────► ( + ) ──────────────► a[i + k] = u + v
                                  ▲
                                  │ v = w · a[i + k + n/2]
x[i + k + n/2] ───[ × w ]─────────┴──► ( - ) ─────────► a[i + k + n/2] = u - v
```

At stage length $L$, the twiddle factor step is $w_L = e^{\pm 2\pi i / L}$.
Within each block, for $k = 0 \dots L/2 - 1$:
$$u = a[i + k]$$
$$v = w \cdot a[i + k + L/2]$$
$$a[i + k] = u + v$$
$$a[i + k + L/2] = u - v$$
$$w \leftarrow w \cdot w_L$$

---

#### 3. Bit-Reversal Permutation
In a recursive radix-2 FFT, elements are recursively separated into even and odd positions.
For $n = 8$:
- Initial order: `0, 1, 2, 3, 4, 5, 6, 7`
- Split even/odd: `{0, 2, 4, 6}`, `{1, 3, 5, 7}`
- Split again: `{{0, 4}, {2, 6}}`, `{{1, 5}, {3, 7}}`
- Final leaves: `0, 4, 2, 6, 1, 5, 3, 7`

Notice the 3-bit binary representations:
- $0 = (000)_2 \to (000)_2 = 0$
- $1 = (001)_2 \to (100)_2 = 4$
- $2 = (010)_2 \to (010)_2 = 2$
- $3 = (011)_2 \to (110)_2 = 6$
- $4 = (100)_2 \to (001)_2 = 1$
- $5 = (101)_2 \to (101)_2 = 5$
- $6 = (110)_2 \to (011)_2 = 3$
- $7 = (111)_2 \to (111)_2 = 7$

Every leaf index is precisely the **bit-reversal** of its original position!
By permuting the array according to bit-reversal at the start, the algorithm proceeds bottom-up iteratively, achieving optimal cache locality and zero stack overhead.

```mermaid
flowchart TD
    subgraph IterativeFFT ["Iterative Radix-2 Cooley-Tukey FFT Pipeline"]
        A["Input Polynomial Coefficients"] --> B["Pad Length to Power of 2 (N = 2^k)"]
        B --> C["Bit-Reversal Permutation (In-Place Swap)"]
        C --> D["Length L = 2: 1-Butterfly Merges"]
        D --> E["Length L = 4: 2-Butterfly Merges"]
        E --> F["Length L = ... : Repeated Butterfly Doubling"]
        F --> G["Length L = N: Full Butterfly Merge"]
        G --> H["Point-Value Frequency Spectrum"]
    end
```

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the standalone enterprise production C# (.NET 8+) implementation containing:
1. `Complex`: Value-type struct with zero heap overhead and optimized arithmetic operators.
2. `FftEngine`: Iterative Cooley-Tukey FFT/IFFT, polynomial multiplication, arbitrary-precision integer multiplication, and 3-convolution wildcard string matching.
3. `Program.Main()`: 7 self-validating unit tests verifying every mathematical invariant.

```csharp
using System;
using System.Diagnostics;
using System.Collections.Generic;

namespace NumberTheory.FastFourierTransform
{
    /// <summary>
    /// Lightweight, zero-allocation value-type complex number struct.
    /// Eliminates managed reference indirection and GC pressure on hot numerical paths.
    /// </summary>
    public readonly struct Complex
    {
        public double Real { get; }
        public double Imag { get; }

        public Complex(double real, double imag)
        {
            Real = real;
            Imag = imag;
        }

        public static Complex FromPolar(double radius, double theta)
        {
            return new Complex(radius * Math.Cos(theta), radius * Math.Sin(theta));
        }

        public static Complex operator +(Complex a, Complex b) =>
            new Complex(a.Real + b.Real, a.Imag + b.Imag);

        public static Complex operator -(Complex a, Complex b) =>
            new Complex(a.Real - b.Real, a.Imag - b.Imag);

        public static Complex operator *(Complex a, Complex b) =>
            new Complex(a.Real * b.Real - a.Imag * b.Imag, a.Real * b.Imag + a.Imag * b.Real);

        public static Complex operator *(Complex a, double scalar) =>
            new Complex(a.Real * scalar, a.Imag * scalar);

        public static Complex operator /(Complex a, double scalar) =>
            new Complex(a.Real / scalar, a.Imag / scalar);

        public override string ToString() => $"({Real:F4}, {Imag:F4}i)";
    }

    /// <summary>
    /// Master engine for Fast Fourier Transform (FFT), high-speed polynomial convolution,
    /// arbitrary-precision large integer multiplication, and wildcard pattern matching.
    /// </summary>
    public static class FftEngine
    {
        /// <summary>
        /// In-place iterative Radix-2 Cooley-Tukey Fast Fourier Transform.
        /// Executes forward FFT if invert is false, or Inverse FFT (IFFT) if invert is true.
        /// Runs in strictly O(N log N) time and O(1) auxiliary space.
        /// </summary>
        public static void Fft(Complex[] a, bool invert)
        {
            int n = a.Length;
            if ((n & (n - 1)) != 0)
                throw new ArgumentException("Array length must be an exact power of 2.", nameof(a));

            // Phase 1: In-place Bit-Reversal Permutation
            for (int i = 1, j = 0; i < n; i++)
            {
                int bit = n >> 1;
                while ((j & bit) != 0)
                {
                    j ^= bit;
                    bit >>= 1;
                }
                j ^= bit;

                if (i < j)
                {
                    Complex temp = a[i];
                    a[i] = a[j];
                    a[j] = temp;
                }
            }

            // Phase 2: Iterative Butterfly Network
            for (int len = 2; len <= n; len <<= 1)
            {
                double angle = 2.0 * Math.PI / len * (invert ? -1.0 : 1.0);
                Complex wLen = Complex.FromPolar(1.0, angle);
                int half = len >> 1;

                for (int i = 0; i < n; i += len)
                {
                    Complex w = new Complex(1.0, 0.0);
                    for (int j = 0; j < half; j++)
                    {
                        Complex u = a[i + j];
                        Complex v = a[i + j + half] * w;
                        a[i + j] = u + v;
                        a[i + j + half] = u - v;
                        w = w * wLen;
                    }
                }
            }

            // Phase 3: Normalize inverse FFT by 1 / n
            if (invert)
            {
                for (int i = 0; i < n; i++)
                {
                    a[i] = a[i] / n;
                }
            }
        }

        /// <summary>
        /// Multiplies two polynomials A(x) and B(x) in O(N log N) time via FFT convolution.
        /// Automatically rounds floating-point results to nearest integers.
        /// </summary>
        public static long[] MultiplyPolynomials(long[] a, long[] b)
        {
            if (a == null || a.Length == 0) return Array.Empty<long>();
            if (b == null || b.Length == 0) return Array.Empty<long>();

            int resultDegree = a.Length + b.Length - 1;
            int n = 1;
            while (n < resultDegree) n <<= 1;

            Complex[] fa = new Complex[n];
            Complex[] fb = new Complex[n];

            for (int i = 0; i < a.Length; i++) fa[i] = new Complex(a[i], 0);
            for (int i = 0; i < b.Length; i++) fb[i] = new Complex(b[i], 0);

            // Forward Transform
            Fft(fa, invert: false);
            Fft(fb, invert: false);

            // Pointwise Multiplication in Frequency Domain
            for (int i = 0; i < n; i++)
            {
                fa[i] = fa[i] * fb[i];
            }

            // Inverse Transform
            Fft(fa, invert: true);

            // Extract rounded integer coefficients
            long[] result = new long[resultDegree];
            for (int i = 0; i < resultDegree; i++)
            {
                result[i] = (long)Math.Round(fa[i].Real);
            }

            return result;
        }

        /// <summary>
        /// Multiplies two colossal decimal integers represented as strings
        /// in O(N log N) time using FFT polynomial convolution with carry propagation.
        /// </summary>
        public static string MultiplyBigIntegers(string num1, string num2)
        {
            if (string.IsNullOrEmpty(num1) || string.IsNullOrEmpty(num2)) return "0";
            if (num1 == "0" || num2 == "0") return "0";

            bool negative = false;
            if (num1[0] == '-') { negative = !negative; num1 = num1.Substring(1); }
            if (num2[0] == '-') { negative = !negative; num2 = num2.Substring(1); }

            // Extract digits in reverse order (lowest degree first)
            long[] a = new long[num1.Length];
            for (int i = 0; i < num1.Length; i++)
                a[i] = num1[num1.Length - 1 - i] - '0';

            long[] b = new long[num2.Length];
            for (int i = 0; i < num2.Length; i++)
                b[i] = num2[num2.Length - 1 - i] - '0';

            long[] productCoeffs = MultiplyPolynomials(a, b);

            // Propagate carries along the digit array
            List<int> digits = new List<int>(productCoeffs.Length + 10);
            long carry = 0;

            for (int i = 0; i < productCoeffs.Length; i++)
            {
                long total = productCoeffs[i] + carry;
                digits.Add((int)(total % 10));
                carry = total / 10;
            }

            while (carry > 0)
            {
                digits.Add((int)(carry % 10));
                carry /= 10;
            }

            // Trim leading zeroes
            int lastIndex = digits.Count - 1;
            while (lastIndex > 0 && digits[lastIndex] == 0) lastIndex--;

            // Build result string
            var sb = new System.Text.StringBuilder(digits.Count + 1);
            if (negative) sb.Append('-');
            for (int i = lastIndex; i >= 0; i--)
            {
                sb.Append(digits[i]);
            }

            return sb.ToString();
        }

        /// <summary>
        /// Locates all 0-based match indices of pattern in text with wildcard '?' support.
        /// Uses 3 polynomial convolutions based on the Clifford-Clifford error metric:
        /// E(i) = ∑_{j=0}^{M-1} (T[i+j] - P[j])^2 * T[i+j] * P[j] == 0 iff match.
        /// </summary>
        public static List<int> StringMatchWildcard(string text, string pattern)
        {
            var matches = new List<int>();
            if (string.IsNullOrEmpty(text) || string.IsNullOrEmpty(pattern)) return matches;
            int n = text.Length;
            int m = pattern.Length;
            if (m > n) return matches;

            // Character encoder: 'a'..'z' -> 1..26, '?' -> 0
            long CharVal(char c) => (c == '?') ? 0 : (c - 'a' + 1);

            long[] t = new long[n];
            for (int i = 0; i < n; i++) t[i] = CharVal(text[i]);

            // Reverse pattern for convolution
            long[] p = new long[m];
            for (int i = 0; i < m; i++) p[i] = CharVal(pattern[m - 1 - i]);

            // Construct 3 component polynomials
            long[] t3 = new long[n];
            long[] t2 = new long[n];
            long[] t1 = new long[n];
            for (int i = 0; i < n; i++)
            {
                t1[i] = t[i];
                t2[i] = t[i] * t[i];
                t3[i] = t2[i] * t[i];
            }

            long[] p1 = new long[m];
            long[] p2 = new long[m];
            long[] p3 = new long[m];
            for (int i = 0; i < m; i++)
            {
                p1[i] = p[i];
                p2[i] = p[i] * p[i];
                p3[i] = p2[i] * p[i];
            }

            // Perform 3 FFT convolutions
            long[] c1 = MultiplyPolynomials(t3, p1);
            long[] c2 = MultiplyPolynomials(t2, p2);
            long[] c3 = MultiplyPolynomials(t1, p3);

            // Match at shift i occurs when error metric is exactly 0
            for (int i = 0; i <= n - m; i++)
            {
                int convIndex = i + m - 1;
                long score = c1[convIndex] - 2 * c2[convIndex] + c3[convIndex];
                if (score == 0)
                {
                    matches.Add(i);
                }
            }

            return matches;
        }
    }

    public class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("🧪 FFT POLYNOMIAL ENGINE: VERIFYING INVARIANTS & ACCURACY");
            Console.WriteLine("==================================================================");

            // TEST 1: Basic Polynomial Multiplication
            // (1 + 2x) * (3 + 4x) = 3 + 10x + 8x^2
            long[] polyA = { 1, 2 };
            long[] polyB = { 3, 4 };
            long[] prod1 = FftEngine.MultiplyPolynomials(polyA, polyB);
            Debug.Assert(prod1.Length == 3 && prod1[0] == 3 && prod1[1] == 10 && prod1[2] == 8,
                "Test 1 Failed: (1+2x)(3+4x) must equal 3 + 10x + 8x^2.");
            Console.WriteLine("✅ Test 1 Passed: Basic Polynomial Convolution Verified.");

            // TEST 2: Higher Power Expansion (1 + x)^3
            // (1 + x)^2 = 1 + 2x + x^2; (1 + 2x + x^2)(1 + x) = 1 + 3x + 3x^2 + x^3
            long[] binom1 = { 1, 1 };
            long[] binom2 = FftEngine.MultiplyPolynomials(binom1, binom1);
            long[] binom3 = FftEngine.MultiplyPolynomials(binom2, binom1);
            Debug.Assert(binom3.Length == 4 && binom3[0] == 1 && binom3[1] == 3 && binom3[2] == 3 && binom3[3] == 1,
                "Test 2 Failed: (1+x)^3 binomial expansion failed.");
            Console.WriteLine("✅ Test 2 Passed: Repeated Binomial Expansion (1+x)^3 Verified.");

            // TEST 3: Colossal BigInteger Multiplication via Convolution
            // 123456 * 654321 = 80779853376
            string bigProd = FftEngine.MultiplyBigIntegers("123456", "654321");
            Debug.Assert(bigProd == "80779853376", $"Test 3A Failed: Expected 80779853376, got {bigProd}.");

            // Square test: 999999999 * 999999999 = 999999998000000001
            string bigSquare = FftEngine.MultiplyBigIntegers("999999999", "999999999");
            Debug.Assert(bigSquare == "999999998000000001", $"Test 3B Failed: Big square mismatch, got {bigSquare}.");
            Console.WriteLine("✅ Test 3 Passed: BigInteger Convolution & Carry Propagation Verified.");

            // TEST 4: Identity & Impulse Convolution Invariance
            // [1] * [5, 4, 3, 2, 1] = [5, 4, 3, 2, 1]
            long[] impulse = { 1 };
            long[] signal = { 5, 4, 3, 2, 1 };
            long[] impRes = FftEngine.MultiplyPolynomials(impulse, signal);
            Debug.Assert(impRes.Length == 5);
            for (int i = 0; i < 5; i++) Debug.Assert(impRes[i] == signal[i]);
            Console.WriteLine("✅ Test 4 Passed: Delta Impulse Identity Invariance Verified.");

            // TEST 5: Self-Convolution (Squaring Quadratic Polynomial)
            // (1 + 2x + 3x^2)^2 = 1 + 4x + 10x^2 + 12x^3 + 9x^4
            long[] quad = { 1, 2, 3 };
            long[] quadSq = FftEngine.MultiplyPolynomials(quad, quad);
            long[] expectedQuadSq = { 1, 4, 10, 12, 9 };
            Debug.Assert(quadSq.Length == 5);
            for (int i = 0; i < 5; i++) Debug.Assert(quadSq[i] == expectedQuadSq[i]);
            Console.WriteLine("✅ Test 5 Passed: Quadratic Polynomial Squaring Verified.");

            // TEST 6: String Matching with Wildcards via 3 Convolutions
            // Text: "abcbabc", Pattern: "b?b"
            // Matches at shift 1 ("bcb") and shift 3 ("bab")
            var wildcardMatches = FftEngine.StringMatchWildcard("abcbabc", "b?b");
            Debug.Assert(wildcardMatches.Count == 2 && wildcardMatches[0] == 1 && wildcardMatches[1] == 3,
                "Test 6 Failed: Wildcard matching failed on 'abcbabc' with pattern 'b?b'.");
            Console.WriteLine("✅ Test 6 Passed: Wildcard String Matching via 3-Convolution Verified.");

            // TEST 7: High-Degree Polynomial Convolution (Degree 100)
            long[] deg100A = new long[100];
            long[] deg100B = new long[100];
            for (int i = 0; i < 100; i++)
            {
                deg100A[i] = i + 1;
                deg100B[i] = 100 - i;
            }
            long[] deg100Prod = FftEngine.MultiplyPolynomials(deg100A, deg100B);
            Debug.Assert(deg100Prod.Length == 199);
            // Verify c[0] = a[0] * b[0] = 1 * 100 = 100
            Debug.Assert(deg100Prod[0] == 100);
            // Verify c[1] = a[0]*b[1] + a[1]*b[0] = 1*99 + 2*100 = 299
            Debug.Assert(deg100Prod[1] == 299);
            Console.WriteLine("✅ Test 7 Passed: High-Degree Polynomial Convolution (Degree 100) Verified.");

            Console.WriteLine("==================================================================");
            Console.WriteLine("🎉 ALL 7 UNIT TESTS PASSED! FFT POLYNOMIAL ENGINE FULLY CERTIFIED.");
            Console.WriteLine("==================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 📊 Algorithmic Complexity Profile

| Operation / Subsystem | Time Complexity | Auxiliary Space | Bottleneck / Hardware Constraint |
| :--- | :--- | :--- | :--- |
| **Bit-Reversal Permutation** | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | In-place swaps |
| **Radix-2 Butterfly Network** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(1)$ | $\frac{N}{2} \log_2 N$ complex multiplications |
| **Polynomial Multiplication** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | 3 FFTs of length $2^{\lceil \log_2(A+B) \rceil}$ |
| **BigInteger String Product** | $\mathcal{O}(N \log N)$ | $\mathcal{O}(N)$ | Polynomial mult + carry loop |
| **Wildcard String Matching** | $\mathcal{O}((N + M) \log(N + M))$ | $\mathcal{O}(N + M)$ | 3 parallel FFT polynomial multiplications |

---

### 🌊 Precision Limitations of Floating-Point FFT

In standard IEEE 754 double-precision floating-point arithmetic:
- **Mantissa precision:** 53 bits (approximately 15–17 decimal digits of precision).
- During FFT convolution of length $N$, the maximum expected coefficient is approximately:
  $$C_{\max} \approx N \cdot A_{\max} \cdot B_{\max}$$
- If $C_{\max} > 2^{53} \approx 9 \times 10^{15}$, rounding error can cause the real component to deviate by $> 0.5$ from the true integer, leading to incorrect rounded coefficients (`(long)Math.Round(Real)`).
- For polynomials with arbitrary precision or exact modular coefficients (e.g., modulo $998244353$ or $10^9 + 7$), the **Number Theoretic Transform (NTT)** is strictly required to guarantee zero precision loss!

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: Multiplying $(1 + 2x)$ and $(3 + 4x)$

#### Problem Statement
Multiply $A(x) = 1 + 2x$ and $B(x) = 3 + 4x$ using radix-2 FFT.

#### Step-by-Step Algebraic Walkthrough
1. **Determine Padding Length:**
   $\deg(A) = 1$, $\deg(B) = 1$. Result degree $= 2$. Smallest power of 2 $\ge 3$ is $N = 4$.
   $A = [1, 2, 0, 0]$, $B = [3, 4, 0, 0]$.
2. **Roots of Unity for $N = 4$:**
   $\omega_4 = e^{2\pi i / 4} = i$. Roots: $\omega_4^0 = 1, \omega_4^1 = i, \omega_4^2 = -1, \omega_4^3 = -i$.
3. **Forward DFT of $A$:**
   - $\hat{A}[0] = 1 + 2(1) + 0 + 0 = 3$
   - $\hat{A}[1] = 1 + 2(i) + 0 + 0 = 1 + 2i$
   - $\hat{A}[2] = 1 + 2(-1) + 0 + 0 = -1$
   - $\hat{A}[3] = 1 + 2(-i) + 0 + 0 = 1 - 2i$
4. **Forward DFT of $B$:**
   - $\hat{B}[0] = 3 + 4(1) + 0 + 0 = 7$
   - $\hat{B}[1] = 3 + 4(i) + 0 + 0 = 3 + 4i$
   - $\hat{B}[2] = 3 + 4(-1) + 0 + 0 = -1$
   - $\hat{B}[3] = 3 + 4(-i) + 0 + 0 = 3 - 4i$
5. **Pointwise Multiplication $\hat{C}[k] = \hat{A}[k] \cdot \hat{B}[k]$:**
   - $\hat{C}[0] = 3 \cdot 7 = 21$
   - $\hat{C}[1] = (1 + 2i)(3 + 4i) = 3 + 4i + 6i - 8 = -5 + 10i$
   - $\hat{C}[2] = (-1)(-1) = 1$
   - $\hat{C}[3] = (1 - 2i)(3 - 4i) = 3 - 4i - 6i - 8 = -5 - 10i$
6. **Inverse DFT $\operatorname{IDFT}(\hat{C})$:**
   Roots are conjugate: $1, -i, -1, i$.
   - $c_0 = \frac{1}{4} [21 + (-5 + 10i) + 1 + (-5 - 10i)] = \frac{1}{4} [12] = 3$
   - $c_1 = \frac{1}{4} [21 + (-5 + 10i)(-i) + 1(-1) + (-5 - 10i)(i)] = \frac{1}{4} [21 + (10 + 5i) - 1 + (10 - 5i)] = \frac{1}{4} [40] = 10$
   - $c_2 = \frac{1}{4} [21 + (-5 + 10i)(-1) + 1(1) + (-5 - 10i)(-1)] = \frac{1}{4} [21 + 5 - 10i + 1 + 5 + 10i] = \frac{1}{4} [32] = 8$
   - $c_3 = \frac{1}{4} [21 + (-5 + 10i)(i) + 1(-1) + (-5 - 10i)(-i)] = \frac{1}{4} [21 - 10 - 5i - 1 - 10 + 5i] = \frac{1}{4} [0] = 0$
7. **Result:** $C(x) = 3 + 10x + 8x^2$. Exact match!

---

### Walkthrough 2: String Matching with Wildcards

#### Problem Statement
Find all occurrences of pattern $P = \text{"b?b"}$ in text $T = \text{"abcbabc"}$ where `'?'` matches any character.

#### Convolution Algebraic Transform
1. Encode characters: $'?' \to 0, 'a' \to 1, 'b' \to 2, 'c' \to 3$.
   - $T = [1, 2, 3, 2, 1, 2, 3]$
   - $P = [2, 0, 2]$. Reversed pattern: $P^R = [2, 0, 2]$.
2. The match metric for shift $i$ is:
   $$E(i) = \sum_{j=0}^{M-1} (T[i+j] - P[j])^2 T[i+j] P[j]$$
   - If $P[j] = 0$ (wildcard), the term is identically $0$.
   - If $P[j] \ne 0$ and $T[i+j] = P[j]$, $(T[i+j] - P[j])^2 = 0$, so the term is $0$.
   - If $T[i+j] \ne P[j]$, the term is strictly positive ($> 0$).
   Therefore, $E(i) = 0 \iff$ pattern matches text at shift $i$!
3. Expanding the polynomial:
   $$E(i) = \sum_{j=0}^{M-1} T[i+j]^3 P[j] - 2 \sum_{j=0}^{M-1} T[i+j]^2 P[j]^2 + \sum_{j=0}^{M-1} T[i+j] P[j]^3$$
   Each of the three summations is a standard polynomial convolution between powers of $T$ and powers of $P^R$.
4. Evaluating shifts:
   - At shift 1: Substring is `"bcb"` ($T = [2, 3, 2]$). Pattern is `"b?b"` ($P = [2, 0, 2]$).
     $j=0: (2 - 2)^2 \cdot 2 \cdot 2 = 0$
     $j=1: (3 - 0)^2 \cdot 3 \cdot 0 = 0$ (wildcard)
     $j=2: (2 - 2)^2 \cdot 2 \cdot 2 = 0$
     Total $E(1) = 0 \implies$ **Match at shift 1!**
   - At shift 3: Substring is `"bab"` ($T = [2, 1, 2]$). Pattern is `"b?b"` ($P = [2, 0, 2]$).
     $j=0: 0$, $j=1: 0$, $j=2: 0$. Total $E(3) = 0 \implies$ **Match at shift 3!**
   - All other shifts produce $E(i) > 0$.

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Subset Sum Multiplicity Counting
Given an array of $N \le 10^5$ positive integers with values $\le 10^5$, count the number of pairs $(i, j)$ such that $a[i] + a[j] = S$ for all possible target sums $S$.
- **Solution Strategy:**
  Construct polynomial $P(x) = \sum_{i=0}^{N-1} x^{a[i]}$.
  Square the polynomial via FFT: $Q(x) = P(x)^2$.
  The coefficient of $x^S$ in $Q(x)$ represents the number of ordered pairs summing to $S$.
  Subtract duplicate self-pairs ($a[i] + a[i]$) and divide by 2 for unordered pairs.
  Total runtime: $\mathcal{O}(M \log M)$ where $M = \max(a_i)$.

### Problem 2: String Difference Metric (Hamming Distances)
Given two binary strings $S$ and $T$ of length $N$, compute the Hamming distance between $S$ and all cyclic shifts of $T$.
- **Solution Strategy:**
  Map $0 \to -1$ and $1 \to 1$.
  The inner product $\sum S[i] \cdot T[i + k]$ can be computed for all shifts $k$ simultaneously via a single FFT convolution.
  The Hamming distance is directly derived as $\frac{N - \text{InnerProduct}}{2}$.

### Problem 3: All-Pairs Manhattan Distances
Given $N$ points on a 1D line with coordinates $x_i \in [0, M]$, count the frequency of every possible distance $|x_i - x_j|$.
- **Solution Strategy:**
  Let $P(x) = \sum x^{x_i}$. Then $P(x) \cdot P(x^{-1}) = \sum \sum x^{x_i - x_j}$.
  Shift exponents by $M$ to maintain non-negative polynomial degrees: $Q(x) = P(x) \cdot x^M P(1/x)$.
  A single FFT convolution recovers all distances in $\mathcal{O}(M \log M)$ time.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 🗺️ Convolution & Transformation Selection Matrix

```mermaid
flowchart TD
    Start["Problem requires computing convolutions ∑ a[k] b[n - k]"] --> CheckField{"Are coefficients exact integers modulo p?"}
    
    CheckField -- "Yes, mod 998244353 or similar" --> NTT["Use Number Theoretic Transform (NTT)<br/>• Integer modular arithmetic<br/>• Zero floating-point rounding error<br/>• Primitive root g = 3"]
    CheckField -- "No, real / complex / arbitrary big ints" --> CheckSize{"What is max coefficient amplitude C_max?"}
    
    CheckSize -- "C_max ≤ 10¹⁴ and degree ≤ 10⁵" --> FFT["Use Fast Fourier Transform (FFT)<br/>• Cooley-Tukey Radix-2<br/>• Bit-Reversal Permutation<br/>• Value-type Complex struct"]
    CheckSize -- "C_max > 10¹⁴ (Extreme Precision)" --> MultiNTT["Use Multi-Modular NTT + CRT<br/>• Convolve over 3 NTT primes<br/>• Garner's Algorithm reconstruction"]
```

---

## 7. 🎯 Daily Checkpoint Questions

### 1. Invariant & Algebraic Proof
> **Question:** Prove why the Bit-Reversal permutation correctly aligns elements for the iterative bottom-up Cooley-Tukey algorithm.
>
> **Answer:**
> In the decimation-in-time decomposition, an array of size $2^k$ is split into even and odd indices. The least significant bit (LSB) of the index determines whether the element goes to the left half (LSB = 0) or the right half (LSB = 1).
> In the subsequent recursive step, the second LSB determines whether the element goes to the left or right sub-branch.
> Thus, after $k$ recursive splits, the final position of an element in the leaf array is determined by reading its index bits from LSB to MSB.
> Reversing the $k$-bit binary representation of each index $i$ maps its original position directly to its leaf position, allowing the tree to be processed iteratively from the leaves upward without recursion.

---

### 2. Numerical Stability & Floating-Point Drift
> **Question:** In the Inverse FFT, why does dividing by $n$ at the end of the transform sometimes produce small non-zero imaginary parts for real polynomial multiplication, and how is this handled robustly?
>
> **Answer:**
> Floating-point arithmetic on IEEE 754 `double` values has a 53-bit mantissa. Trigonometric evaluations ($\cos(2\pi / n)$, $\sin(2\pi / n)$) involve transcendental numbers that cannot be represented exactly in binary floating-point.
> Over $\log_2 n$ butterfly stages, rounding errors accumulate in both real and imaginary components.
> For purely real inputs, the true mathematical output has zero imaginary component. In practice, the imaginary component evaluates to small epsilon values (e.g., $10^{-15}$).
> To handle this robustly:
> 1. Discard the imaginary part entirely.
> 2. Round the real component to the nearest integer using `Math.Round(Real)`.
> 3. Ensure the maximum coefficient does not exceed $2^{53} / n$ so that the accumulated error remains strictly $< 0.5$.

---

### 3. Algorithmic Extension: BigInteger Arithmetic
> **Question:** How does FFT polynomial multiplication accelerate arbitrary-precision multiplication of $N$-digit numbers from $\mathcal{O}(N^2)$ to $\mathcal{O}(N \log N)$?
>
> **Answer:**
> A large integer can be viewed as a polynomial evaluated at base $B = 10$ (or $B = 10^4$ for base-10,000 packing):
> $$N = \sum_{i=0}^{k-1} d_i B^i = P(B)$$
> The product of two large numbers $X$ and $Y$ is the product of their corresponding polynomials evaluated at $B$:
> $$X \cdot Y = P_X(B) \cdot P_Y(B) = (P_X * P_Y)(B)$$
> By treating the digits as polynomial coefficients, FFT computes the convolution of the two digit arrays in $\mathcal{O}(N \log N)$ time.
> A single final linear pass ($\mathcal{O}(N)$) then propagates carries from lowest degree to highest degree, producing the exact base-$B$ representation of the product.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 318 (Week 46)` |
| **Title** | Week 46 — Day 318: Fast Fourier Transform (FFT): Polynomial Multiplication $\mathcal{O}(N \log N)$ |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 46 Mathematical Algorithms Totient |
| **Direct Prerequisite** | [day-317-mobius-function-n-mobius-inversion-divisor](day-317-mobius-function-n-mobius-inversion-divisor.md) |
| **Primary Concrete Artifacts** | `Complex`, `FftEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Complex`, `FftEngine`.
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
| **Baseline Comparison** | Benchmark custom `Complex`, `FftEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
