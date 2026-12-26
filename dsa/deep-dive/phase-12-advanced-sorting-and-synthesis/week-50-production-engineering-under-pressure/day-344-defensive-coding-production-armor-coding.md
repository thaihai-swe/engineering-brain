---
title: "Week 50 — Day 344: Defensive Coding & Production Armor in Coding Interviews — Overflow Guards, Nullability & Input Validation"
---

# Week 50 — Day 344: Defensive Coding & Production Armor in Coding Interviews — Overflow Guards, Nullability & Input Validation

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

Welcome to **Week 50: Production Engineering Under Pressure & Edge-Case Verification**. Over the previous 49 weeks, you mastered algorithmic paradigm selection, data structure hybridization, asymptotic optimization, and microarchitectural mechanics. However, in Staff- and Principal-level technical evaluations at top-tier engineering organizations (Google, Meta, Apple, Microsoft, Amazon), having code that merely satisfies the happy path on algorithmic competitive platforms is insufficient.

Interviewers at this level evaluate **Production Armor**:
1. Does the candidate anticipate hostile, adversarial, or out-of-spec inputs?
2. Does the candidate understand the physical boundaries of two's complement integer arithmetic?
3. Does the candidate write self-documenting, maintainable, idiomatically modern code that a production team would merge into a mission-critical repository?
4. Does the candidate handle boundary conditions defensively before executing complex algorithmic logic?

```
========================================================================================================================
                      THE DUAL PERSPECTIVES: LEETCODE HAPPY-PATH VS. PRODUCTION ARMOR
========================================================================================================================

   [NAIVE LEETCODE CODE]                                  [PRODUCTION-ARMORED CODE]
   int mid = (left + right) / 2;                          int mid = left + ((right - left) >> 1);
   • Overflows when left + right > 2,147,483,647!         • Mathematically identical, 100% overflow-immune!
   • Yields negative index -> IndexOutOfRangeException!   • Evaluates entirely in CPU registers with zero stalls.

   int val = int.Parse(str);                              if (string.IsNullOrWhiteSpace(str)) return false;
   • Uncaught FormatException / OverflowException.        • Explicit validation, sign parsing, and 32-bit clamping.
   • Crushes application thread pool under load.          • Zero exception allocation overhead.

   int result = a * b;                                    long wide = (long)a * b;
   • Silent 32-bit wraparound on multiplication.          if (wide > int.MaxValue || wide < int.MinValue)
   • 2,000,000,000 * 2 = -294,967,296 (Catastrophic bug!)     throw new OverflowException("Product exceeds 32-bit limit.");
========================================================================================================================
```

---

### 🎙️ The 20–30 Second Interview Spoken Drill Protocol

> *"In production systems, algorithms fail at the boundaries. Before implementing core algorithmic logic, I establish defensive guard clauses: validating nullability, empty spans, and parameter ranges using modern fail-fast idioms. To defend against silent two's complement integer wraparound, I replace naive midpoints with `left + ((right - left) >> 1)`, promote intermediate arithmetic to 64-bit `long` registers, and clamp or validate boundary conditions like `int.MinValue / -1`. This ensures zero unhandled exceptions, zero undefined wraparound states, and bulletproof production reliability under adversarial inputs."*

---

### 📐 5W1H Taxonomy: Defensive Coding & Production Armor

1. **WHO:**
   - *The Senior/Staff Candidate:* Writing modular functions with descriptive naming (`readPointer`, `writePointer`, `accumulator`); verifying input constraints before allocation; defending against 32-bit overflow using `checked` blocks or 64-bit promotion; articulating memory and latency costs of exception throwing.
   - *The Interviewer:* Probing what happens if `nums.Length == 0`, if integers are `int.MinValue`, if strings contain leading zeroes or unicode surrogate pairs; evaluating whether the candidate tests their own boundary assumptions without prompting.
   - *The CLR Runtime & Hardware:* CPU Overflow Flag (`OF`); IL instructions (`add.ovf`, `sub.ovf`, `mul.ovf`); exception dispatch stack unwinding overhead ($2,000\text{–}5,000$ CPU cycles vs. $1$ cycle branch check).

2. **WHAT:**
   - *Core Defenses:*
     - **Nullability and Argument Guards:** `ArgumentNullException.ThrowIfNull(arg)`, `ArgumentOutOfRangeException.ThrowIfNegative(val)`.
     - **Overflow-Proof Midpoint Invariant:** `mid = left + ((right - left) >> 1)`.
     - **Two's Complement Asymmetry Defense:** In 32-bit signed integers, $|\text{int.MinValue}| = 2,147,483,648$, but $\text{int.MaxValue} = 2,147,483,647$. Thus, `Math.Abs(int.MinValue)` or `-int.MinValue` overflows back to `int.MinValue`!
     - **Saturating Arithmetic vs. Checked Exceptions:** Choosing whether to clamp to `[int.MinValue, int.MaxValue]` or throw a managed `OverflowException`.
   - *Containers Delivered:*
     - `DefensiveAlgorithmHarness`: Suite containing `SafeArithmetic`, `SafeBinarySearch`, `RobustStringToIntParser` (`SafeAtoi`), `ArbitraryPrecisionMultiplier`, and `SafeBitwiseDivider`.

3. **WHEN:**
   - **When to Apply Defensive Guards:**
     - Always at public API boundaries, network gateways, and user-facing entry points.
     - When processing 32-bit signed integers undergoing multiplication, addition, division, or negation where input values can reach $\pm 10^9$.
     - When operating on references, collections, or spans where `null`, empty, or negative lengths are possible.
   - **When to Avoid Redundant Guards:**
     - Inside internal, private hot-loop micro-benchmarks where invariants have already been guaranteed by caller guards (to avoid branch misprediction penalties).

4. **WHERE:**
   - **Hardware Memory & Registers:**
     - 32-bit operations occur in CPU registers `EAX`, `EBX`, `ECX`. When two signed positive numbers sum to $> 2^{31} - 1$, the sign bit (bit 31) is set, corrupting the number into a negative value.
     - 64-bit promotion lifts values to `RAX`, `RBX`, where arithmetic up to $\pm 9 \times 10^{18}$ proceeds without overflow.
   - **Production Enterprise Systems:**
     - Core banking ledgers: micro-cents and satoshis represented as 64-bit integers with saturation and audit assertions.
     - High-frequency matching engines: price/quantity validation before order queue ingestion.
     - Aerospace and mission-critical telemetry: avoiding the infamous Ariane 5 64-bit to 16-bit floating-to-integer conversion catastrophe.

5. **WHY:**
   - Silent overflow bugs are the most dangerous defects in software engineering: they do not crash immediately; instead, they corrupt state, produce silent data corruption, bypass security checks (e.g., negative balance checks), and manifest as inexplicable runtime anomalies hours or days later.

6. **HOW:**
   - Standard 4-Step Defensive Protocol:
     1. **Audit Preconditions:** Check `null`, empty spans, negative lengths, and zero divisors.
     2. **Promote Intermediate Width:** Cast 32-bit operands to `long` before addition or multiplication.
     3. **Handle Two's Complement Asymmetry:** Guard specifically against `int.MinValue` before calling negation (`-x`) or division (`/ -1`).
     4. **Decompose and Isolate:** Break monolithic functions into modular, single-responsibility sub-methods with descriptive domain names.

---

### Deep Dive: The Arithmetic Overflow Cliff & Two's Complement Invariants

In modern computing, integers are represented using **Two's Complement** notation:
- A 32-bit signed integer spans the asymmetric range:
  $$[-2^{31}, 2^{31} - 1] = [-2,147,483,648, \quad +2,147,483,647]$$

```
========================================================================================================================
                            TWO'S COMPLEMENT ASYMMETRY: THE INT.MINVALUE TRAP
========================================================================================================================

  Hexadecimal Representation:
  int.MaxValue = 0x7FFFFFFF = 0111 1111 1111 1111 1111 1111 1111 1111  (+2,147,483,647)
  int.MinValue = 0x80000000 = 1000 0000 0000 0000 0000 0000 0000 0000  (-2,147,483,648)

  THE NEGATION PARADOX:
  Negating a number in Two's Complement: -x = ~x + 1
  ~int.MinValue = ~0x80000000 = 0x7FFFFFFF
  0x7FFFFFFF + 1 = 0x80000000 = int.MinValue!

  Therefore:
  -int.MinValue == int.MinValue  (TRUE!)
  Math.Abs(int.MinValue) == int.MinValue  (Throws OverflowException if checked; returns negative if unchecked!)
  int.MinValue / -1 == int.MinValue  (Throws System.OverflowException: Arithmetic operation resulted in an overflow!)
========================================================================================================================
```

#### Why Binary Search Midpoint Overflows
Consider binary search over an array of size $N = 1.5 \times 10^9$:
```csharp
int left = 1_000_000_000;
int right = 1_500_000_000;
int mid = (left + right) / 2; // BUG!
```
- `left + right` evaluates to $2,500,000,000$.
- In 32-bit signed integers, $2,500,000,000 > 2,147,483,647$ (`int.MaxValue`).
- It wraps around silently: $2,500,000,000 - 2^{32} = -1,794,967,296$.
- Dividing by 2 yields $-897,483,648$.
- Attempting to access `array[mid]` throws `IndexOutOfRangeException`!

**The Overflow-Proof Midpoint Identity:**
$$\text{mid} = \text{left} + \left\lfloor \frac{\text{right} - \text{left}}{2} \right\rfloor = \text{left} + ((\text{right} - \text{left}) \gg 1)$$
- Since $\text{left} \le \text{right}$, the difference $\text{right} - \text{left} \ge 0$ is strictly bounded and can never overflow.
- The shift operation `>> 1` is single-cycle, branchless, and immune to overflow.

---

### Deep Dive: Modern C# (.NET 8+) Defensive Guard Idioms

In modern enterprise C#, manual null checks (`if (x == null) throw new ...`) are replaced with high-performance, non-allocating static throw helpers:

```csharp
// Modern .NET 8+ Guard Clauses:
ArgumentNullException.ThrowIfNull(collection, nameof(collection));
ArgumentOutOfRangeException.ThrowIfNegative(windowSize, nameof(windowSize));
ArgumentOutOfRangeException.ThrowIfZero(capacity, nameof(capacity));
ArgumentOutOfRangeException.ThrowIfGreaterThan(index, maxAllowed, nameof(index));
ArgumentException.ThrowIfNullOrWhiteSpace(identifier, nameof(identifier));
```

#### Why Static Throw Helpers Are Superior:
1. **Instruction Cache Locality:** Compilers and JIT inliners recognize static throw helpers as cold paths. The exception instantiation and string formatting code are moved outside the hot loop body, keeping the instruction cache footprint small and tight.
2. **Zero Allocation on Success:** When arguments are valid, exactly 0 bytes are allocated and only a single condition branch executes.
3. **Consistency:** Standardizes error messages and parameter attribution across the codebase.

---

### Deep Dive: Modular Sub-Function Decomposition & Naming Standards

In interview settings under tight time constraints, candidates often collapse logic into single 60-line methods with single-letter variables: `int i, j, k, r, s, t;`. This leads to off-by-one errors, cognitive overload, and poor interviewer impression.

#### The Staff+ Naming Protocol:
- **Pointers & Indices:** `readIndex`, `writeIndex`, `leftBoundary`, `rightBoundary`, `candidatePivotIndex`.
- **Accumulators & Running State:** `accumulatedSum`, `activeWindowProduct`, `currentRunLength`, `runningFrequency`.
- **Loop Counters:** `itemIndex`, `passNumber`, `layerDepth`.
- **Predicates & Booleans:** `hasActiveBorrow`, `isNegativeSign`, `isOverflowImminent`, `canExtendWindow`.

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following complete C# (.NET 8+) implementation delivers two production-level containers:
1. `DefensiveAlgorithmHarness`: Comprehensive defensive suite showcasing safe arithmetic, overflow-immune binary search, arbitrary-precision string multiplication, 32-bit clamped string parsing (`SafeAtoi`), and bitwise integer division.
2. Complete self-validating test harness in `Program.Main()` certifying all operations, edge cases, `int.MinValue` extremes, and defensive exceptions.

```csharp
using System;
using System.Diagnostics;
using System.Text;

namespace ProductionArmor.Week50
{
    // =========================================================================
    // 1. DEFENSIVE ARITHMETIC PRIMITIVES & BOUNDS CHECKER
    // =========================================================================

    /// <summary>
    /// Provides production-level safe arithmetic operations, saturation math,
    /// and overflow-immune pointer/index calculations.
    /// </summary>
    public static class SafeArithmetic
    {
        /// <summary>
        /// Calculates the midpoint between two indices without 32-bit integer overflow.
        /// Guaranteed valid for all non-negative indices left &lt;= right.
        /// </summary>
        [System.Runtime.CompilerServices.MethodImpl(System.Runtime.CompilerServices.MethodImplOptions.AggressiveInlining)]
        public static int Midpoint(int left, int right)
        {
            if (left < 0) throw new ArgumentOutOfRangeException(nameof(left), "Index must be non-negative.");
            if (right < left) throw new ArgumentException("Right index cannot be smaller than left index.");

            return left + ((right - left) >> 1);
        }

        /// <summary>
        /// Safely adds two 32-bit signed integers, clamping to [int.MinValue, int.MaxValue] on overflow.
        /// </summary>
        public static int SaturatingAdd(int a, int b)
        {
            long sum = (long)a + b;
            if (sum > int.MaxValue) return int.MaxValue;
            if (sum < int.MinValue) return int.MinValue;
            return (int)sum;
        }

        /// <summary>
        /// Safely multiplies two 32-bit signed integers, clamping to [int.MinValue, int.MaxValue] on overflow.
        /// </summary>
        public static int SaturatingMultiply(int a, int b)
        {
            long product = (long)a * b;
            if (product > int.MaxValue) return int.MaxValue;
            if (product < int.MinValue) return int.MinValue;
            return (int)product;
        }
    }

    // =========================================================================
    // 2. PRODUCTION DEFENSIVE ALGORITHM HARNESS
    // =========================================================================

    /// <summary>
    /// Production-Level algorithmic suite containing defensive implementations of:
    /// 1. Safe Binary Search
    /// 2. Robust String-to-Integer Parser (Safe Atoi with 32-bit clamping)
    /// 3. Arbitrary-Precision String Multiplication
    /// 4. Safe Bitwise Integer Division (handling int.MinValue and overflow boundaries)
    /// </summary>
    public static class DefensiveAlgorithmHarness
    {
        // ---------------------------------------------------------------------
        // 1. OVERFLOW-PROOF BINARY SEARCH
        // ---------------------------------------------------------------------

        /// <summary>
        /// Executes binary search on a sorted span. Guaranteed zero overflow on large indices.
        /// </summary>
        public static int BinarySearch(ReadOnlySpan<int> sortedArray, int target)
        {
            int leftIndex = 0;
            int rightIndex = sortedArray.Length - 1;

            while (leftIndex <= rightIndex)
            {
                int midIndex = SafeArithmetic.Midpoint(leftIndex, rightIndex);
                int midValue = sortedArray[midIndex];

                if (midValue == target)
                {
                    return midIndex;
                }
                else if (midValue < target)
                {
                    leftIndex = midIndex + 1;
                }
                else
                {
                    rightIndex = midIndex - 1;
                }
            }

            return ~leftIndex; // Standard bitwise complement returning insertion point
        }

        // ---------------------------------------------------------------------
        // 2. SAFE STRING-TO-INTEGER PARSER (LEETCODE 8 ATOI)
        // ---------------------------------------------------------------------

        /// <summary>
        /// Parses an integer from a string representation defensively.
        /// Handles leading whitespace, optional signs, invalid characters, and clamps strictly to [int.MinValue, int.MaxValue].
        /// </summary>
        public static int SafeAtoi(ReadOnlySpan<char> input)
        {
            if (input.IsEmpty) return 0;

            int parseIndex = 0;
            int length = input.Length;

            // 1. Discard leading whitespace
            while (parseIndex < length && char.IsWhiteSpace(input[parseIndex]))
            {
                parseIndex++;
            }

            if (parseIndex == length) return 0;

            // 2. Parse sign indicator
            int sign = 1;
            char firstNonWhite = input[parseIndex];
            if (firstNonWhite == '-')
            {
                sign = -1;
                parseIndex++;
            }
            else if (firstNonWhite == '+')
            {
                parseIndex++;
            }

            // 3. Accumulate digits with overflow guard
            long accumulator = 0;
            const long maxLimit = int.MaxValue;
            const long minLimit = int.MinValue;

            while (parseIndex < length)
            {
                char currentChar = input[parseIndex];
                if (!char.IsAsciiDigit(currentChar))
                {
                    break; // Terminate reading on first non-digit character
                }

                int digitValue = currentChar - '0';
                accumulator = (accumulator * 10) + digitValue;

                // Defensive overflow check during accumulation
                if (sign == 1 && accumulator >= maxLimit)
                {
                    return int.MaxValue;
                }
                if (sign == -1 && -accumulator <= minLimit)
                {
                    return int.MinValue;
                }

                parseIndex++;
            }

            long signedResult = accumulator * sign;

            if (signedResult > int.MaxValue) return int.MaxValue;
            if (signedResult < int.MinValue) return int.MinValue;

            return (int)signedResult;
        }

        // ---------------------------------------------------------------------
        // 3. ARBITRARY-PRECISION MULTIPLICATION (LEETCODE 43)
        // ---------------------------------------------------------------------

        /// <summary>
        /// Multiplies two arbitrary-length non-negative numeric strings.
        /// Guaranteed zero intermediate integer overflow.
        /// </summary>
        public static string MultiplyStrings(string num1, string num2)
        {
            ArgumentNullException.ThrowIfNull(num1);
            ArgumentNullException.ThrowIfNull(num2);

            // Defensive validation of input syntax
            ValidateNumericString(num1, nameof(num1));
            ValidateNumericString(num2, nameof(num2));

            // Edge cases: either operand is zero
            if (num1 == "0" || num2 == "0") return "0";

            int len1 = num1.Length;
            int len2 = num2.Length;
            int[] productDigits = new int[len1 + len2];

            // Perform schoolbook column multiplication in reverse
            for (int i = len1 - 1; i >= 0; i--)
            {
                int digit1 = num1[i] - '0';

                for (int j = len2 - 1; j >= 0; j--)
                {
                    int digit2 = num2[j] - '0';
                    int currentProduct = digit1 * digit2;

                    int lowIndex = i + j + 1;
                    int highIndex = i + j;

                    int sum = currentProduct + productDigits[lowIndex];
                    productDigits[lowIndex] = sum % 10;
                    productDigits[highIndex] += sum / 10;
                }
            }

            // Build output string, skipping leading zeroes
            var sb = new StringBuilder(len1 + len2);
            int digitScanIndex = 0;

            while (digitScanIndex < productDigits.Length && productDigits[digitScanIndex] == 0)
            {
                digitScanIndex++;
            }

            while (digitScanIndex < productDigits.Length)
            {
                sb.Append(productDigits[digitScanIndex]);
                digitScanIndex++;
            }

            return sb.Length == 0 ? "0" : sb.ToString();
        }

        private static void ValidateNumericString(string s, string paramName)
        {
            if (s.Length == 0)
            {
                throw new ArgumentException("Numeric string cannot be empty.", paramName);
            }

            for (int i = 0; i < s.Length; i++)
            {
                if (!char.IsAsciiDigit(s[i]))
                {
                    throw new ArgumentException($"String contains non-digit character '{s[i]}' at index {i}.", paramName);
                }
            }
        }

        // ---------------------------------------------------------------------
        // 4. SAFE BITWISE INTEGER DIVISION (LEETCODE 29)
        // ---------------------------------------------------------------------

        /// <summary>
        /// Divides two 32-bit signed integers using bitwise subtraction without multiplication,
        /// division, or modulo operators. Defensively handles int.MinValue overflow.
        /// </summary>
        public static int SafeDivide(int dividend, int divisor)
        {
            // Defensive guard: division by zero
            if (divisor == 0)
            {
                throw new DivideByZeroException("Divisor cannot be zero.");
            }

            // The notorious Two's Complement overflow trap: int.MinValue / -1 = 2,147,483,648 > int.MaxValue
            if (dividend == int.MinValue && divisor == -1)
            {
                return int.MaxValue; // Mandated 32-bit signed integer clamp
            }

            if (dividend == divisor) return 1;
            if (divisor == 1) return dividend;

            // Determine sign of quotient
            bool isResultNegative = (dividend < 0) ^ (divisor < 0);

            // Promote to 64-bit unsigned/long to safely represent |int.MinValue| (2,147,483,648)
            long absDividend = Math.Abs((long)dividend);
            long absDivisor = Math.Abs((long)divisor);

            int quotient = 0;

            // Exponential doubling via bit shifts
            while (absDividend >= absDivisor)
            {
                long currentDivisor = absDivisor;
                int multipleShift = 0;

                // Shift divisor left as long as it does not exceed dividend
                while (absDividend >= (currentDivisor << 1))
                {
                    currentDivisor <<= 1;
                    multipleShift++;
                }

                absDividend -= currentDivisor;
                quotient += (1 << multipleShift);
            }

            return isResultNegative ? -quotient : quotient;
        }
    }

    // =========================================================================
    // 3. VERIFICATION HARNESS & TEST SUITE
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine(" WEEK 50 DAY 344: DEFENSIVE CODING & PRODUCTION ARMOR HARNESS     ");
            Console.WriteLine("==================================================================");

            Test1_MidpointOverflowSafety();
            Test2_SafeBinarySearchAtExtremeBounds();
            Test3_SafeAtoiClampingAndWhitespace();
            Test4_SafeAtoiInvalidSyntaxHandling();
            Test5_MultiplyStringsArbitraryPrecision();
            Test6_MultiplyStringsZeroAndValidation();
            Test7_SafeDivideEdgeCasesAndMinValue();

            Console.WriteLine("\n[SUCCESS] All 7 Production Armor Test Suites Passed 100%!");
        }

        private static void Test1_MidpointOverflowSafety()
        {
            Console.Write("Test 1: Midpoint calculation overflow immunity... ");

            // Two large indices that would overflow standard (L + R) / 2
            int left = 1_500_000_000;
            int right = 2_000_000_000;

            // Naive calculation: (1.5B + 2.0B) = 3.5B -> overflows to negative!
            int naiveMid = (left + right) / 2;
            Debug.Assert(naiveMid < 0, "Naive midpoint must overflow on large indices.");

            // Safe midpoint: 1.5B + (0.5B / 2) = 1.75B
            int safeMid = SafeArithmetic.Midpoint(left, right);
            Debug.Assert(safeMid == 1_750_000_000, $"Expected 1,750,000,000, got {safeMid}");

            // Boundary extremes: int.MaxValue
            int maxLeft = int.MaxValue - 2;
            int maxRight = int.MaxValue;
            int maxMid = SafeArithmetic.Midpoint(maxLeft, maxRight);
            Debug.Assert(maxMid == int.MaxValue - 1);

            Console.WriteLine("PASSED");
        }

        private static void Test2_SafeBinarySearchAtExtremeBounds()
        {
            Console.Write("Test 2: SafeBinarySearch with defensive indexing... ");

            int[] numbers = { -100, -50, 0, 25, 75, 100, 500 };
            Debug.Assert(DefensiveAlgorithmHarness.BinarySearch(numbers, 0) == 2);
            Debug.Assert(DefensiveAlgorithmHarness.BinarySearch(numbers, 500) == 6);
            Debug.Assert(DefensiveAlgorithmHarness.BinarySearch(numbers, -100) == 0);

            // Search missing target (returns bitwise complement insertion point)
            int missingResult = DefensiveAlgorithmHarness.BinarySearch(numbers, 50);
            Debug.Assert(missingResult < 0);
            int insertionIndex = ~missingResult;
            Debug.Assert(insertionIndex == 4); // 50 belongs at index 4

            Console.WriteLine("PASSED");
        }

        private static void Test3_SafeAtoiClampingAndWhitespace()
        {
            Console.Write("Test 3: SafeAtoi whitespace, sign, and 32-bit overflow clamp... ");

            // Normal values
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("42") == 42);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("   -42") == -42);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("4193 with words") == 4193);

            // Positive overflow clamping
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("91283472332") == int.MaxValue);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("2147483647") == int.MaxValue);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("2147483648") == int.MaxValue);

            // Negative overflow clamping
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("-91283472332") == int.MinValue);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("-2147483648") == int.MinValue);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("-2147483649") == int.MinValue);

            Console.WriteLine("PASSED");
        }

        private static void Test4_SafeAtoiInvalidSyntaxHandling()
        {
            Console.Write("Test 4: SafeAtoi empty, whitespace-only, and words before numbers... ");

            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("") == 0);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("   ") == 0);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("words and 987") == 0);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("+-12") == 0);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("+") == 0);
            Debug.Assert(DefensiveAlgorithmHarness.SafeAtoi("-") == 0);

            Console.WriteLine("PASSED");
        }

        private static void Test5_MultiplyStringsArbitraryPrecision()
        {
            Console.Write("Test 5: MultiplyStrings arbitrary-precision arithmetic... ");

            string res1 = DefensiveAlgorithmHarness.MultiplyStrings("2", "3");
            Debug.Assert(res1 == "6");

            string res2 = DefensiveAlgorithmHarness.MultiplyStrings("123", "456");
            Debug.Assert(res2 == "56088");

            // Large multiplication exceeding 64-bit integer limits: 10^20 * 10^20 = 10^40
            string bigNum1 = "100000000000000000000"; // 10^20
            string bigNum2 = "100000000000000000000"; // 10^20
            string bigProduct = DefensiveAlgorithmHarness.MultiplyStrings(bigNum1, bigNum2);
            string expectedProduct = "10000000000000000000000000000000000000000"; // 10^40
            Debug.Assert(bigProduct == expectedProduct, $"Mismatch: got {bigProduct}");

            Console.WriteLine("PASSED");
        }

        private static void Test6_MultiplyStringsZeroAndValidation()
        {
            Console.Write("Test 6: MultiplyStrings zero operands and defensive exception guards... ");

            Debug.Assert(DefensiveAlgorithmHarness.MultiplyStrings("0", "12345") == "0");
            Debug.Assert(DefensiveAlgorithmHarness.MultiplyStrings("9876", "0") == "0");
            Debug.Assert(DefensiveAlgorithmHarness.MultiplyStrings("0", "0") == "0");

            // Verify defensive exceptions on invalid inputs
            bool threwOnNull = false;
            try
            {
                DefensiveAlgorithmHarness.MultiplyStrings(null!, "123");
            }
            catch (ArgumentNullException)
            {
                threwOnNull = true;
            }
            Debug.Assert(threwOnNull);

            bool threwOnInvalidChar = false;
            try
            {
                DefensiveAlgorithmHarness.MultiplyStrings("123a", "456");
            }
            catch (ArgumentException)
            {
                threwOnInvalidChar = true;
            }
            Debug.Assert(threwOnInvalidChar);

            Console.WriteLine("PASSED");
        }

        private static void Test7_SafeDivideEdgeCasesAndMinValue()
        {
            Console.Write("Test 7: SafeDivide bitwise division and int.MinValue overflow guard... ");

            // Standard division
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(10, 3) == 3);
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(7, -3) == -2);
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(-15, -3) == 5);
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(0, 10) == 0);

            // Two's Complement extreme overflow: int.MinValue / -1 must clamp to int.MaxValue
            int overflowResult = DefensiveAlgorithmHarness.SafeDivide(int.MinValue, -1);
            Debug.Assert(overflowResult == int.MaxValue, $"Expected {int.MaxValue}, got {overflowResult}");

            // int.MinValue divided by positive numbers
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(int.MinValue, 1) == int.MinValue);
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(int.MinValue, 2) == -1073741824);
            Debug.Assert(DefensiveAlgorithmHarness.SafeDivide(int.MinValue, int.MinValue) == 1);

            // Divide by zero check
            bool threwDivZero = false;
            try
            {
                DefensiveAlgorithmHarness.SafeDivide(50, 0);
            }
            catch (DivideByZeroException)
            {
                threwDivZero = true;
            }
            Debug.Assert(threwDivZero);

            Console.WriteLine("PASSED");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### Asymptotics of Arithmetic Primitives & Production Defenses

| Algorithmic Operation | Standard Implementation | Defensive / Armored Implementation | Asymptotic Time | Asymptotic Space | Primary Failure Mode Mitigated |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Midpoint Calculation** | `(L + R) / 2` | `L + ((R - L) >> 1)` | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | 32-bit integer overflow; negative array indexing |
| **String to Int (Atoi)** | `int.Parse(s)` | `SafeAtoi` with 32-bit clamp | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | `FormatException`, `OverflowException`, unhandled whitespace |
| **Integer Division** | `a / b` | `SafeDivide` bitwise doubling | $\mathcal{O}(\log(\text{dividend}))$ | $\mathcal{O}(1)$ | `int.MinValue / -1` silent overflow, division by zero |
| **Large Multiplication** | `a * b` | `MultiplyStrings` Schoolbook | $\mathcal{O}(N \cdot M)$ | $\mathcal{O}(N + M)$ | Silent wraparound beyond $2^{63} - 1$ |
| **Karatsuba Multiplication** | Recursive divide-and-conquer | Tree with threshold fallback | $\mathcal{O}(N^{\log_2 3}) \approx \mathcal{O}(N^{1.585})$ | $\mathcal{O}(N)$ | Call stack depth, small-$N$ constant overhead |

---

### Hardware Sympathy: The Physical Latency of Exception Handling vs. Guard Clauses

In software engineering debates, candidates sometimes argue: *"Why not just wrap dangerous operations in a `try-catch` block?"*

In high-performance systems engineering, using exceptions for control flow or expected boundary cases is an anti-pattern known as the **Exception Allocation Cliff**:

```
========================================================================================================================
                          THE EXCEPTION ALLOCATION CLIFF (CLR BENCHMARK)
========================================================================================================================

  OPERATION                                         LATENCY (CLOCK CYCLES)     HEAP ALLOCATION
  ─────────────────────────────────────────────────────────────────────────────────────────────
  Defensive Guard Branch (`if (val > max) ...`)    ~1 cycle                   0 bytes
  64-bit Widened Multiply (`(long)a * b`)          ~3-4 cycles                0 bytes
  Bitwise Shift (`(right - left) >> 1`)            ~1 cycle                   0 bytes
  ─────────────────────────────────────────────────────────────────────────────────────────────
  Throwing & Catching a Managed Exception          ~2,500 - 6,000 cycles      ~160-320 bytes
  (Thread stack unwinding, symbol lookup, GC)
========================================================================================================================
```

- When an exception is thrown in the .NET CLR, the runtime must:
  1. Capture the thread stack trace (`System.Diagnostics.StackTrace`).
  2. Allocate the `Exception` object on the Gen 0 managed heap.
  3. Walk the call stack frames to locate a matching `catch` block handler.
  4. Invalidate instruction pipelines and trigger CPU register spills.
- A defensive guard clause checks a CPU condition flag in **$< 1\text{ nanosecond}$** without touching the managed heap or disturbing instruction prefetching caches.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### Walkthrough 1: [LeetCode 29] Divide Two Integers

#### Problem Statement
Given two integers `dividend` and `divisor`, divide two integers without using multiplication, division, and mod operator. Return the quotient after dividing `dividend` by `divisor`.

The integer division should truncate toward zero. If the quotient is strictly greater than $2^{31} - 1$, then return $2^{31} - 1$. If the quotient is strictly less than $-2^{31}$, then return $-2^{31}$.

#### Defensive Architectural Strategy
1. **The Critical Asymmetry Edge Case:**
   If `dividend == int.MinValue` and `divisor == -1`, mathematically:
   $$\frac{-2,147,483,648}{-1} = +2,147,483,648 > \text{int.MaxValue} \quad (2,147,483,647)$$
   This must be explicitly intercepted before any calculation and clamped to `int.MaxValue`.
2. **Promoting to 64-Bit:**
   To safely compute $| \text{int.MinValue} |$, we cast to `(long)` before calling `Math.Abs()`, yielding $+2,147,483,648\text{L}$.
3. **Exponential Bitwise Doubling:**
   Repeated subtraction takes $\mathcal{O}(N)$ time (e.g., $2^{31} / 1 = 2 \times 10^9$ subtractions $\to$ TLE). By shifting the divisor left (`currentDivisor << 1`), we double the subtraction step in $\mathcal{O}(1)$ time, reducing complexity to $\mathcal{O}(\log^2(\text{dividend}))$ or $\mathcal{O}(32) = \mathcal{O}(1)$ operations.

```csharp
public class SolutionDivide
{
    public int Divide(int dividend, int divisor)
    {
        return DefensiveAlgorithmHarness.SafeDivide(dividend, divisor);
    }
}
```

---

### Walkthrough 2: [LeetCode 8] String to Integer (atoi)

#### Problem Statement
Implement the `myAtoi(string s)` function, which converts a string to a 32-bit signed integer.
1. Read in and ignore any leading whitespace.
2. Check if the next character is `'-'` or `'+'`.
3. Read in next the characters until the next non-digit character or the end of the input is reached.
4. Convert these digits into an integer. If no digits were read, then the integer is $0$.
5. If the integer is out of the 32-bit signed integer range $[-2^{31}, 2^{31} - 1]$, clamp the integer so that it remains in the range.

#### Defensive Implementation
By leveraging `SafeAtoi`, we process the string as a `ReadOnlySpan<char>`, avoiding any intermediate string allocations. We accumulate values into a 64-bit `long` register and check overflow limits during each digit multiplication, immediately clamping if `accumulator >= int.MaxValue`.

```csharp
public class SolutionAtoi
{
    public int MyAtoi(string s)
    {
        return DefensiveAlgorithmHarness.SafeAtoi(s.AsSpan());
    }
}
```

---

### Walkthrough 3: [LeetCode 43] Multiply Strings

#### Problem Statement
Given two non-negative integers `num1` and `num2` represented as strings, return the product of `num1` and `num2`, also represented as a string. Note: You must not use any built-in BigInteger library or convert the inputs to integer directly.

#### Defensive Algorithmic Resolution
1. Validate that input strings are non-null, non-empty, and contain only ASCII decimal digits.
2. Observe that a number with $L_1$ digits multiplied by a number with $L_2$ digits has at most $L_1 + L_2$ digits.
3. Allocate an integer array `int[L1 + L2]` representing output column values.
4. For digit $i$ in `num1` and digit $j$ in `num2`, their product accumulates at indices $i + j$ (carry) and $i + j + 1$ (digit).
5. Build output string skipping leading zeroes.

```csharp
public class SolutionMultiply
{
    public string Multiply(string num1, string num2)
    {
        return DefensiveAlgorithmHarness.MultiplyStrings(num1, num2);
    }
}
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Safe Fixed-Point Currency Multiplier
- **Challenge:** Design a financial pricing calculator where monetary amounts are stored as 64-bit integers in hundredths of a cent (e.g., $\$10.50 = 105,000$ units). Implement a multiplication function `MultiplyCurrency(long amount, double rate)` that validates against fractional precision loss, detects 64-bit overflow, and rounds half-to-even (banker's rounding) without floating-point drift.
- **Pattern Trigger:** 64-bit checked arithmetic, BigInteger intermediate widening, banker's rounding invariant.
- **Complexity Goal:** $\mathcal{O}(1)$ time, zero heap allocations.

### Problem 2: Saturating Vectorized Dot Product
- **Challenge:** Given two integer vectors $A$ and $B$ of length $N \le 10^5$ with elements in $[-10^6, 10^6]$, compute their dot product $\sum A_i \cdot B_i$. If the accumulator exceeds `long.MaxValue` or underflows `long.MinValue`, clamp to the boundary without throwing exceptions.
- **Pattern Trigger:** Saturation math with `long` accumulator, SIMD vectorization bounds checking.
- **Complexity Goal:** $\mathcal{O}(N)$ linear time, $\mathcal{O}(1)$ memory.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### Real-World Enterprise Systems Primitives

1. **Core Banking & Financial Settlement Ledgers (Stripe, Adyen, FedNow):**
   - Financial ledgers never store account balances as IEEE-754 floating-point numbers (`double` or `float`) due to base-2 binary representation inaccuracies ($0.1 + 0.2 \ne 0.3$). Instead, balances are stored as signed 64-bit integers representing micro-units. Every debit, credit, and fee calculation is guarded by strict overflow detection and database transaction constraints.
2. **Aerospace & Embedded Flight Guidance Systems (NASA, ESA):**
   - The Ariane 5 Flight 501 rocket self-destructed 37 seconds after launch in 1996 due to a software exception caused by converting a 64-bit floating-point horizontal velocity value into a 16-bit signed integer. The value exceeded $32,767$, causing an unhandled overflow exception that shutdown the flight computer. Modern flight software mandates defensive saturation clamping on all numeric conversions.
3. **High-Throughput Public Web API Gateways (Cloudflare, AWS API Gateway):**
   - Front-door proxy servers parse millions of numeric headers (`Content-Length`, timestamp tokens, rate-limit nonces) per second. Vulnerabilities like HTTP Request Smuggling often exploit parser discrepancies where negative or overflowing `Content-Length` headers bypass security firewalls. Defensive zero-allocation parsers guarantee strict numeric verification.

---

## 7. 🎯 Daily Checkpoint Questions

1. **Why is `(left + right) / 2` an anti-pattern in binary search, and what exact failure occurs when `left + right > int.MaxValue`?**
   *Answer:* In 32-bit signed two's complement integer arithmetic, when the sum of `left` and `right` exceeds `int.MaxValue` ($2,147,483,647$), the most significant bit (bit 31, the sign bit) becomes $1$, causing the value to wrap around into a negative number. Dividing this negative number by 2 produces a negative midpoint index, which immediately throws an `IndexOutOfRangeException` when accessing the array. The overflow-immune formulation `left + ((right - left) >> 1)` guarantees that intermediate values never exceed `right`.

2. **Why does `Math.Abs(int.MinValue)` fail to return a positive number in unchecked C#?**
   *Answer:* In 32-bit two's complement, the range of representable numbers is $[-2,147,483,648, +2,147,483,647]$. The positive equivalent of $-2,147,483,648$ would be $+2,147,483,648$, which exceeds `int.MaxValue` by 1. In unchecked arithmetic, negating `0x80000000` (`int.MinValue`) inverts the bits to `0x7FFFFFFF` and adds 1, producing `0x80000000` again. Thus, `Math.Abs(int.MinValue)` silently returns `int.MinValue` (a negative number!), violating the contract of absolute value unless executed in a `checked` context where it throws an `OverflowException`.

3. **In [LeetCode 29] Divide Two Integers, why is `dividend == int.MinValue && divisor == -1` treated as a dedicated special case?**
   *Answer:* Dividing $-2,147,483,648$ by $-1$ results in $+2,147,483,648$. Since $+2,147,483,648$ cannot fit within a 32-bit signed integer, the hardware integer division instruction (`idiv`) triggers an overflow interrupt (`System.OverflowException`). The problem specification mandates that overflow must clamp to `int.MaxValue` ($2,147,483,647$). Handling this edge case explicitly prevents the hardware exception.

4. **Compare the performance and memory impact of using `try-catch` blocks for boundary control flow versus defensive guard clauses (`if (x == null) ...`).**
   *Answer:* Defensive guard clauses evaluate in $\approx 1$ clock cycle with zero heap allocations, allowing the CPU branch predictor to run at full pipeline efficiency. In contrast, throwing and catching an exception in the .NET CLR incurs an overhead of $2,500$ to $6,000$ clock cycles, allocates an `Exception` object on the Gen 0 managed heap, triggers stack frame unwinding, and flushes CPU instruction caches. Exceptions should be reserved strictly for exceptional system failures, never normal input validation or boundary control flow.

5. **How does `ReadOnlySpan<char>` improve performance in string parsing algorithms like `SafeAtoi` compared to traditional string methods like `s.Trim()` or `s.Substring()`?**
   *Answer:* Methods like `s.Trim()` and `s.Substring()` allocate brand-new `string` heap objects for every transformation, creating GC allocation pressure on the managed heap. A `ReadOnlySpan<char>` is a stack-only `ref struct` that represents a contiguous window over the underlying string memory (a pointer and a length). Slicing a span (`span.Slice(...)`) creates a new window in $\mathcal{O}(1)$ time with **zero heap allocations**, enabling high-throughput parsing with zero garbage collection overhead.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 344 (Week 50)` |
| **Title** | Week 50 — Day 344: Defensive Coding & Production Armor in Coding Interviews — Overflow Guards, Nullability & Input Validation |
| **Phase / Week** | Phase 12 Advanced Sorting And Synthesis — Week 50 Production Engineering Under Pressure |
| **Direct Prerequisite** | [day-343-45-minute-multi-pattern-crucible](../week-49-cross-pattern-problem-solving-pattern/day-343-45-minute-multi-pattern-crucible.md) |
| **Primary Concrete Artifacts** | `SafeArithmetic`, `DefensiveAlgorithmHarness` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `SafeArithmetic`, `DefensiveAlgorithmHarness`.
- **Prerequisite Math & Syntax Refresher:** Information-theoretic comparison lower bound ($\log_2(n!) = \Omega(n \log n)$), radix/counting sort $O(d(n + k))$, external I/O model ($O(\frac{N}{B} \log_{M/B} \frac{N}{B})$ block transfers), and cache-oblivious tall-cache bounds.
- **In Scope:** Non-comparison sorts (Counting, Radix, Bucket), external/cache-oblivious/parallel sorting, and cross-pattern production synthesis.
- **Out of Scope:** Distributed petabyte Terasort cluster orchestration.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** total-order permutation of sequence; **Interface:** `Sort(Span<T>)`, `ExternalSort(stream)`; **Representation:** contiguous buffer + histogram/prefix-count array or $k$-way merge runs; **Implementation:** LSD/MSD radix passes (base 256/65536) or parallel merge/sample sort.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: bounded key width $w$ for radix/counting sort; signed integers/floats require sign-bit flip (`key ^ int.MinValue`) for unsigned radix order. Clarify stability requirement.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Separate comparison count from RAM bandwidth and external I/O block transfers ($N/B$); note $O(n + k)$ auxiliary space for LSD radix sort.
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | 8 unsigned/signed 32-bit integers traced through base-16 or base-256 LSD radix counting passes. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Empty array, negative integers and IEEE-754 `-0.0`/`NaN` in radix sort, and all-equal keys. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Skewed bucket distribution (all keys falling into 1 bucket in Bucket Sort, degrading to $O(N^2)$) and cache-unfriendly random scatter in high-radix passes. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** LSD Radix Sort induction: after pass $d$, the array is stably sorted by its least-significant $d$ digits.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Array.Sort`, `System.MemoryExtensions.Sort`, `System.Linq.Enumerable.OrderBy`, `System.Threading.Tasks.Parallel`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs`
  - `src/libraries/System.Linq/src/System/Linq/OrderedEnumerable.cs` (stable merge/quicksort)
- **Runtime Guarantees, Optimizations & Limitations:** BCL `Array.Sort` is comparison-based IntroSort ($O(N \log N)$ worst-case, unstable, in-place). For large arrays of 32/64-bit integers, a 4-pass base-256 LSD Radix Sort often beats `Array.Sort` by 2–4x by eliminating branch mispredictions.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Uniform random 32/64-bit keys, Zipfian skewed keys, nearly-sorted, and all-equal keys. |
| **Scaling Sizes (`n`)** | $n \in \{10^4, 10^5, 10^6, 10^7\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `SafeArithmetic`, `DefensiveAlgorithmHarness` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use 8-bit or 11-bit radix passes with `stackalloc int[256]` histograms, ping-pong two buffers to avoid extra copies, and parallelize run generation across CPU cores.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
