---
title: "Week 43 — Day 297: The XOR Principle & Linear Algebraic Duality: Single Number Variants & Parity Partitioning"
---

# Week 43 — Day 297: The XOR Principle & Linear Algebraic Duality: Single Number Variants & Parity Partitioning

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

Among all bitwise operators in computer architecture, the **Exclusive-OR (XOR / $\oplus$)** operator possesses the richest mathematical structure. While AND and OR are lossy operations (compressing information by discarding state), XOR is an **invertible, information-preserving involution**.

In this module, we formalize the algebraic group theory of XOR over the Galois Field $\text{GF}(2)$, deconstruct the complete canonical **Single Number Trilogy** ([LeetCode 136], [LeetCode 137], [LeetCode 260]), derive digital logic Finite State Machines (FSMs) directly from truth tables, and engineer parity partitioning algorithms that operate in $\mathcal{O}(N)$ time and strictly $\mathcal{O}(1)$ auxiliary memory.

---

### 1.1 The 5W1H Architectural Blueprint

```
                      THE 5W1H XOR ALGEBRA BLUEPRINT
                      
       +-------------------------------------------------------------+
       | 1. WHO: Cryptographers, Storage Architects & CLR Engineers  |
       |    - Involution operator: Self-inverse enables encryption   |
       |    - RAID-5: Single parity disk reconstructs any failed disk|
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 2. WHAT: Algebraic Invariants of XOR                        |
       |    - Commutative: a ^ b = b ^ a                             |
       |    - Associative: (a ^ b) ^ c = a ^ (b ^ c)                 |
       |    - Identity:    a ^ 0 = a                                 |
       |    - Self-Inverse: a ^ a = 0 (The Parity Annihilation Rule) |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 3. WHEN: Parity Deduplication & Unpaired Value Isolation    |
       |    - Exactly 1 unique element among pairs: Single Number I  |
       |    - Exactly 1 unique among triplets: Mod-3 FSM Bit Counter |
       |    - Exactly 2 unique among pairs: Bit Partitioning via LSB |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 4. WHERE: CPU Register File (Zero Memory Bus Traffic)       |
       |    - Operates entirely in general-purpose registers         |
       |    - Eliminates HashSet<T> heap allocations and GC pauses   |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 5. WHY: Vector Space Over GF(2)                             |
       |    - Bit strings are vector spaces; XOR is vector addition  |
       |    - Every element is its own additive inverse: v + v = 0   |
       +------------------------------+------------------------------+
                                      |
                                      v
       +-------------------------------------------------------------+
       | 6. HOW: Multi-State Bit Counters & Mask Partitioning        |
       |    - Mod-3 counter: ones = (ones ^ x) & ~twos               |
       |    - Parity split: diff = (a ^ b) & -(a ^ b)                |
       +-------------------------------------------------------------+
```

---

### 1.2 The Algebraic Structure of XOR: Abelian Group & Galois Field $\text{GF}(2)$

The Exclusive-OR operator $(\oplus)$ over $W$-bit integers satisfies the four formal axioms of an **Abelian Group** $\langle \{0, 1\}^W, \oplus \rangle$:
1. **Closure:** For all $a, b \in \{0, 1\}^W$, $a \oplus b \in \{0, 1\}^W$.
2. **Associativity:** $(a \oplus b) \oplus c = a \oplus (b \oplus c)$. Grouping of elements does not affect the final parity.
3. **Identity Element ($0$):** $a \oplus 0 = a$. Zero is the neutral element.
4. **Self-Inverse (Involution):** For every $a$, $a \oplus a = 0$. Every element is its own inverse!
5. **Commutativity:** $a \oplus b = b \oplus a$. Order of evaluation is completely irrelevant.

#### Vector Space Over Galois Field $\text{GF}(2)$
In abstract algebra, the field $\text{GF}(2)$ consists of two elements $\{0, 1\}$ with:
- Addition: $0+0=0, \quad 0+1=1, \quad 1+0=1, \quad 1+1=0$ (Identical to **XOR**).
- Multiplication: $0\cdot0=0, \quad 0\cdot1=0, \quad 1\cdot0=0, \quad 1\cdot1=1$ (Identical to **AND**).

A $W$-bit register is an element of the vector space $\text{GF}(2)^W$. XORing two integers is simply **vector addition** in this space. Because the characteristic of the field is 2 ($1 + 1 = 0$), adding any vector to itself yields the zero vector:
$$\mathbf{v} \oplus \mathbf{v} = \mathbf{0}$$

---

### 1.3 Algorithmic Deep-Dive 1: Single Number I ([LeetCode 136])

#### Problem Formalization
Given a non-empty array of integers `nums`, every element appears twice except for one unique element $u$. Find that unique element in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space.

#### Algebraic Annihilation Proof
Let the array contain $k$ duplicate pairs $\{p_1, p_1\}, \{p_2, p_2\}, \dots, \{p_k, p_k\}$ and one unique element $u$.
Compute the global XOR accumulation over the array:
$$X = \bigoplus_{i=1}^{2k+1} \text{nums}[i]$$
By commutativity and associativity, we can reorder the terms arbitrarily:
$$X = (p_1 \oplus p_1) \oplus (p_2 \oplus p_2) \oplus \dots \oplus (p_k \oplus p_k) \oplus u$$
By the Self-Inverse property ($p_i \oplus p_i = 0$):
$$X = 0 \oplus 0 \oplus \dots \oplus 0 \oplus u$$
By the Identity property ($0 \oplus u = u$):
$$X = \mathbf{u} \quad \blacksquare$$

Every duplicate pair annihilates itself to zero, leaving only the unique element.

---

### 1.4 Algorithmic Deep-Dive 2: Single Number II ([LeetCode 137]) & The Mod-3 FSM

#### Problem Formalization
Given an integer array `nums` where every element appears **three times** except for one element $u$ which appears exactly once, find $u$ in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ auxiliary space.

#### Why Simple XOR Fails
An element appearing 3 times does not annihilate under standard XOR:
$$x \oplus x \oplus x = (x \oplus x) \oplus x = 0 \oplus x = x \neq 0$$
To cancel triplets, each bit position must count occurrences **modulo 3**:
$$\text{Count } 0 \to \text{Count } 1 \to \text{Count } 2 \to \text{Count } 0 \pmod 3$$

#### Digital Logic Finite State Machine (FSM) Derivation
To represent 3 distinct count states ($0, 1, 2$) at each of the 32 bit positions simultaneously, we need **2 bit registers**:
- `ones`: Bit $k$ is 1 if the $k$-th bit has appeared $1 \pmod 3$ times.
- `twos`: Bit $k$ is 1 if the $k$-th bit has appeared $2 \pmod 3$ times.
- State $(0, 0)$: Bit has appeared $0 \pmod 3$ times.
- State $(1, 1)$: Invalid / transient state (count = 3), which must immediately reset to $(0, 0)$.

```
                     MODULO-3 BIT STATE TRANSITIONS
                     
                          +---------------+
                          | State 00 (0)  |
                          +---------------+
                            /           ^
                  input = 1/             \ input = 1
                          v               \
                  +---------------+     +---------------+
                  | State 01 (1)  | --> | State 10 (2)  |
                  +---------------+     +---------------+
                              input = 1
```

Let $x$ be an incoming bit. We derive the transition equations using boolean algebra:
1. **Transition for `ones`:**
   - If an incoming bit $x = 1$:
     - If current state is `00` (count 0), it transitions to `01` (`ones` becomes 1).
     - If current state is `01` (count 1), it transitions to `10` (`ones` becomes 0).
     - If current state is `10` (count 2), it transitions to `00` (`ones` stays 0).
   - Thus, `ones` toggles with $x$ (`ones ^ x`), but is **masked out** if `twos` is currently 1:
     $$\text{ones} = (\text{ones} \oplus x) \ \& \ \sim\text{twos}$$
2. **Transition for `twos`:**
   - Using the *updated* value of `ones`:
     - If `ones` just transitioned to 0 and $x = 1$, the count has advanced from 1 to 2, so `twos` must become 1.
     - If `twos` was 1 and $x = 1$, the count advances to 3 (reset), so `twos` must become 0.
   - Thus, `twos` toggles with $x$ (`twos ^ x`), but is **masked out** if the newly updated `ones` is currently 1:
     $$\text{twos} = (\text{twos} \oplus x) \ \& \ \sim\text{ones}$$

#### Final Output:
Elements appearing 3 times cycle through $0 \to 1 \to 2 \to 0$, ending with `ones = 0` and `twos = 0`.
The unique element $u$ appears once, cycling $0 \to 1$, leaving its bits recorded in **`ones`**!

---

### 1.5 Algorithmic Deep-Dive 3: Single Number III ([LeetCode 260]) & Parity Partitioning

#### Problem Formalization
Given an integer array `nums` in which exactly **two elements** ($a$ and $b$) appear once, and all other elements appear exactly twice, find $a$ and $b$ in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space.

#### The 3-Step Parity Partitioning Invariant
1. **Step 1: Compute Global XOR:**
   $$X = \bigoplus_{i=1}^N \text{nums}[i] = a \oplus b$$
   All duplicate pairs cancel to zero. Because $a \neq b$, at least one bit must differ between $a$ and $b$. Therefore, $X \neq 0$.
2. **Step 2: Isolate an Arbitrary Differing Bit:**
   We isolate the lowest set bit of $X$ using our Day 296 primitive:
   $$D = X \ \& \ (-X)$$
   *Invariant:* Bit $D$ is set to 1 in $X$. By definition of XOR, this means **exactly one** of $\{a, b\}$ has bit $D$ set to 1, and the other has bit $D$ set to 0!
   > [!WARNING]
   > **The `int.MinValue` Two's Complement Hazard:**
   > If $X = \text{int.MinValue}$ ($-2^{31}$), computing $-X$ in a 32-bit signed integer overflows!
   > Defensive fix: Cast $X$ to `long` before isolating the lowest set bit:
   > `long diff = (long)X & -(long)X;`
3. **Step 3: Partition the Stream into Two Disjoint Subsets:**
   We scan the array a second time, partitioning elements into two orthogonal buckets based on bit $D$:
   - **Bucket 0 (`(num & diff) == 0`):** Contains the element with bit $D = 0$ (say, $a$), plus all duplicate pairs where both copies have bit $D = 0$.
   - **Bucket 1 (`(num & diff) != 0`):** Contains the element with bit $D = 1$ (say, $b$), plus all duplicate pairs where both copies have bit $D = 1$.
   *Invariant Preservation:* For every duplicate pair $\{p, p\}$, both copies have the identical bit $D$. Thus, both copies land in the **same bucket** and annihilate each other to zero under XOR!
   XORing all numbers in Bucket 0 isolates $a$.
   XORing all numbers in Bucket 1 isolates $b$.

---

## 2. ⚙️ IMPLEMENT: Production-Grade From-Scratch Container(s)

Below is the complete, production-grade, compilable C# (.NET 8+) container: `XorParityPartitionEngine`.
It encapsulates:
1. `FindSingleNumberI`: Pair cancellation ([LeetCode 136]).
2. `FindSingleNumberII`: Mod-3 digital logic FSM bit counter ([LeetCode 137]).
3. `FindSingleNumberIII`: Parity partitioning via lowest set bit ([LeetCode 260]) with defensive 64-bit overflow prevention.
4. `FindMissingNumber`: Missing integer identification in range $[0, N]$ via index-value cancellation ([LeetCode 268]).
5. `FindSingleNumberModK`: Generalized bit-counting solver for any arbitrary repetition factor $K$.
6. Comprehensive `Main()` test suite with self-validating `Debug.Assert` tests covering negative numbers, zeros, duplicates, and edge cases.

```csharp
using System;
using System.Diagnostics;

namespace AdvancedAlgorithms.BitManipulation
{
    /// <summary>
    /// Production container for XOR-based parity algorithms, Galois Field GF(2) vector operations,
    /// and the canonical Single Number Trilogy in C# (.NET 8+).
    /// </summary>
    public static class XorParityPartitionEngine
    {
        // =========================================================================
        // 1. SINGLE NUMBER I: PAIR ANNIHILATION (LEETCODE 136)
        // =========================================================================

        /// <summary>
        /// Finds the unique element that appears once where all other elements appear twice.
        /// Asymptotic Complexity: O(N) Time, O(1) Auxiliary Space.
        /// </summary>
        public static int FindSingleNumberI(int[] nums)
        {
            if (nums == null || nums.Length == 0)
                throw new ArgumentException("Input array must contain at least one element.", nameof(nums));

            int result = 0;
            for (int i = 0; i < nums.Length; i++)
            {
                result ^= nums[i];
            }
            return result;
        }

        // =========================================================================
        // 2. SINGLE NUMBER II: MOD-3 FSM BIT COUNTER (LEETCODE 137)
        // =========================================================================

        /// <summary>
        /// Finds the unique element that appears once where all other elements appear three times.
        /// Synthesizes a digital logic Finite State Machine (FSM) simulating a modulo-3 counter across all 32 bits.
        /// Asymptotic Complexity: O(N) Time, O(1) Auxiliary Space.
        /// </summary>
        public static int FindSingleNumberII(int[] nums)
        {
            if (nums == null || nums.Length == 0)
                throw new ArgumentException("Input array must contain at least one element.", nameof(nums));

            int ones = 0; // Tracks bits that have appeared 1 (mod 3) times
            int twos = 0; // Tracks bits that have appeared 2 (mod 3) times

            for (int i = 0; i < nums.Length; i++)
            {
                int x = nums[i];

                // Update 'ones': Toggle with x, but clear if 'twos' is already set
                ones = (ones ^ x) & ~twos;

                // Update 'twos': Toggle with x, but clear if newly updated 'ones' is set
                twos = (twos ^ x) & ~ones;
            }

            return ones;
        }

        // =========================================================================
        // 3. SINGLE NUMBER III: PARITY PARTITIONING (LEETCODE 260)
        // =========================================================================

        /// <summary>
        /// Finds the two distinct unique elements that appear once where all others appear twice.
        /// Partitions the input stream into two orthogonal buckets using the lowest differing bit.
        /// Asymptotic Complexity: O(N) Time, O(1) Auxiliary Space.
        /// </summary>
        public static (int First, int Second) FindSingleNumberIII(int[] nums)
        {
            if (nums == null || nums.Length < 2)
                throw new ArgumentException("Input array must contain at least two elements.", nameof(nums));

            // Step 1: Compute cumulative global XOR = a ^ b
            int xorSum = 0;
            for (int i = 0; i < nums.Length; i++)
            {
                xorSum ^= nums[i];
            }

            // Step 2: Isolate lowest set bit where a and b differ.
            // Defensive Guard: Cast to long to prevent signed integer overflow if xorSum == int.MinValue (-2^31)
            long diffBit = (long)xorSum & -(long)xorSum;

            // Step 3: Partition elements into two buckets based on diffBit
            int a = 0;
            int b = 0;

            for (int i = 0; i < nums.Length; i++)
            {
                int val = nums[i];
                if ((val & diffBit) == 0)
                {
                    a ^= val; // Bucket 0: Elements with 0 at diffBit
                }
                else
                {
                    b ^= val; // Bucket 1: Elements with 1 at diffBit
                }
            }

            return (a, b);
        }

        // =========================================================================
        // 4. MISSING NUMBER IN RANGE [0, N] (LEETCODE 268)
        // =========================================================================

        /// <summary>
        /// Finds the solitary missing number in an array containing N distinct numbers in [0, N].
        /// Exploits XOR index-value cancellation: XOR of all indices [0..N] with all values.
        /// </summary>
        public static int FindMissingNumber(int[] nums)
        {
            if (nums == null) throw new ArgumentNullException(nameof(nums));
            int n = nums.Length;
            int xor = n; // Initialize with n

            for (int i = 0; i < n; i++)
            {
                xor ^= (i ^ nums[i]);
            }

            return xor;
        }

        // =========================================================================
        // 5. GENERALIZED MOD-K BIT COUNTER SIMULATOR
        // =========================================================================

        /// <summary>
        /// Generalization of Single Number II for any arbitrary repetition factor K.
        /// Counts occurrences of each bit modulo K across all 32 bit positions.
        /// Asymptotic Complexity: O(32 * N) = O(N) Time, O(1) Auxiliary Space.
        /// </summary>
        public static int FindSingleNumberModK(int[] nums, int k)
        {
            if (nums == null || nums.Length == 0)
                throw new ArgumentException("Input array cannot be empty.", nameof(nums));
            if (k <= 1)
                throw new ArgumentOutOfRangeException(nameof(k), "Repetition factor K must be > 1.");

            int result = 0;

            // For each of the 32 bit positions
            for (int bit = 0; bit < 32; bit++)
            {
                int bitMask = 1 << bit;
                int sum = 0;

                for (int i = 0; i < nums.Length; i++)
                {
                    if ((nums[i] & bitMask) != 0)
                    {
                        sum++;
                    }
                }

                // If sum % k != 0, this bit belongs to the unique element
                if (sum % k != 0)
                {
                    result |= bitMask;
                }
            }

            return result;
        }

        // =========================================================================
        // MASTER SELF-VALIDATING TEST SUITE
        // =========================================================================

        public static void Main()
        {
            Console.WriteLine("==========================================================================");
            Console.WriteLine("🧪 EXECUTING DAY 297: XOR PRINCIPLE & PARITY PARTITIONING TEST HARNESS");
            Console.WriteLine("==========================================================================");

            TestSingleNumberI();
            TestSingleNumberII();
            TestSingleNumberIII();
            TestMissingNumber();
            TestGeneralizedModK();

            Console.WriteLine("\n==========================================================================");
            Console.WriteLine("✅ ALL DAY 297 INVARIANTS & ALGORITHMS VERIFIED (100% SUCCESS)");
            Console.WriteLine("==========================================================================");
        }

        private static void TestSingleNumberI()
        {
            Console.WriteLine("\n--- 1. Testing Single Number I (LeetCode 136) ---");

            int[] tc1 = { 2, 2, 1 };
            Debug.Assert(FindSingleNumberI(tc1) == 1, "TC1 Failed");

            int[] tc2 = { 4, 1, 2, 1, 2 };
            Debug.Assert(FindSingleNumberI(tc2) == 4, "TC2 Failed");

            int[] tc3 = { -1, -1, -42 };
            Debug.Assert(FindSingleNumberI(tc3) == -42, "TC3 Failed with negative values");

            int[] tc4 = { 0 };
            Debug.Assert(FindSingleNumberI(tc4) == 0, "TC4 Single zero failed");

            Console.WriteLine("  Single Number I: Verified!");
        }

        private static void TestSingleNumberII()
        {
            Console.WriteLine("\n--- 2. Testing Single Number II (LeetCode 137 Mod-3 FSM) ---");

            int[] tc1 = { 2, 2, 3, 2 };
            Debug.Assert(FindSingleNumberII(tc1) == 3, "TC1 Failed");

            int[] tc2 = { 0, 1, 0, 1, 0, 1, 99 };
            Debug.Assert(FindSingleNumberII(tc2) == 99, "TC2 Failed");

            int[] tc3 = { -2, -2, 1, 1, 4, 1, -2 };
            Debug.Assert(FindSingleNumberII(tc3) == 4, "TC3 Negative triplets failed");

            int[] tc4 = { -4, -4, -4, -19 };
            Debug.Assert(FindSingleNumberII(tc4) == -19, "TC4 All negative failed");

            Console.WriteLine("  Single Number II (Mod-3 FSM): Verified!");
        }

        private static void TestSingleNumberIII()
        {
            Console.WriteLine("\n--- 3. Testing Single Number III (LeetCode 260 Parity Partitioning) ---");

            int[] tc1 = { 1, 2, 1, 3, 2, 5 };
            var (a1, b1) = FindSingleNumberIII(tc1);
            Console.WriteLine($"SingleNumberIII([1, 2, 1, 3, 2, 5]) -> ({a1}, {b1})");
            Debug.Assert((a1 == 3 && b1 == 5) || (a1 == 5 && b1 == 3), "TC1 Failed");

            int[] tc2 = { -1, 0 };
            var (a2, b2) = FindSingleNumberIII(tc2);
            Debug.Assert((a2 == -1 && b2 == 0) || (a2 == 0 && b2 == -1), "TC2 Negative and zero failed");

            // Extreme boundary case: int.MinValue and 1
            // Global XOR = int.MinValue ^ 1. Tests defensive long cast for LSB extraction.
            int[] tc3 = { 0, 1, int.MinValue, 0 };
            var (a3, b3) = FindSingleNumberIII(tc3);
            Debug.Assert((a3 == 1 && b3 == int.MinValue) || (a3 == int.MinValue && b3 == 1),
                "TC3 int.MinValue boundary failed");

            Console.WriteLine("  Single Number III (Parity Partitioning): Verified!");
        }

        private static void TestMissingNumber()
        {
            Console.WriteLine("\n--- 4. Testing Missing Number (LeetCode 268) ---");

            int[] tc1 = { 3, 0, 1 };
            Debug.Assert(FindMissingNumber(tc1) == 2, "TC1 Failed");

            int[] tc2 = { 0, 1 };
            Debug.Assert(FindMissingNumber(tc2) == 2, "TC2 Failed");

            int[] tc3 = { 9, 6, 4, 2, 3, 5, 7, 0, 1 };
            Debug.Assert(FindMissingNumber(tc3) == 8, "TC3 Failed");

            Console.WriteLine("  Missing Number: Verified!");
        }

        private static void TestGeneralizedModK()
        {
            Console.WriteLine("\n--- 5. Testing Generalized Mod-K Counter Simulator ---");

            // Elements appear 5 times, unique appears once
            int[] tc5 = { 7, 7, 7, 7, 7, 13, 42, 42, 42, 42, 42 };
            int res5 = FindSingleNumberModK(tc5, 5);
            Console.WriteLine($"FindSingleNumberModK(K=5) = {res5} (Expected: 13)");
            Debug.Assert(res5 == 13, "Mod-5 test failed");

            // Elements appear 4 times, unique appears once
            int[] tc4 = { -10, -10, -10, -10, 88, 5, 5, 5, 5 };
            int res4 = FindSingleNumberModK(tc4, 4);
            Debug.Assert(res4 == 88, "Mod-4 test failed");

            Console.WriteLine("  Generalized Mod-K Simulator: Verified!");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic & Execution Profile Matrix

| Algorithm | Time Complexity | Auxiliary Space | Register Allocation | Hardware Instructions | Branch Predictor Impact |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Single Number I** | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | 1 register (`EAX`) | 1 `XOR` per element | **0 (Zero branches)** |
| **Single Number II (FSM)** | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | 2 registers (`ones`, `twos`) | 6 bitwise instructions (`XOR`, `NOT`, `AND`) | **0 (Branchless loop body)** |
| **Single Number III (Partition)** | $\mathcal{O}(N)$ (Two passes) | $\mathcal{O}(1)$ | 3 registers (`xorSum`, `a`, `b`) | 2 `XOR` loops + 1 `TEST` branch | High branch predictability |
| **Missing Number (LC 268)** | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ | 1 register (`xor`) | 2 `XOR` instructions per loop | **0 (Zero branches)** |
| **Generalized Mod-$K$** | $\mathcal{O}(32 N) = \mathcal{O}(N)$ | $\mathcal{O}(1)$ | Array of 32 bits | $32 N$ test operations | Minimal (Nested loop) |

---

### 3.2 Micro-Architectural Deep-Dive: Register Symmetries vs Hash Tables

#### 1. Why Hash Tables Fail for Single Number in High-Throughput Pipelines
Consider solving Single Number II using a traditional `Dictionary<int, int>` or `HashSet<int>`:
- **Heap Allocations:** Every entry requires allocating node buckets, triggering Garbage Collection (GC) pressure.
- **Cache Locality:** Hash tables disperse lookups across large memory regions, causing L1/L2/L3 data cache misses and Translation Lookaside Buffer (TLB) page table walks.
- **Asymptotic Overhead:** While asymptotically $\mathcal{O}(N)$ average time, the constant factor is roughly $50\times$ to $100\times$ slower than primitive register operations.

#### 2. The Register File Advantage of the Mod-3 FSM
In `FindSingleNumberII`:
- The variables `ones` and `twos` reside directly in native CPU general-purpose registers (e.g. `EBX` and `ECX`).
- The entire inner loop body contains **zero memory writes**, zero function calls, and **zero data-dependent branches**:
  ```assembly
  ; Inner loop assembly for Single Number II:
  mov   edx, [rsi + rcx*4]   ; Load nums[i]
  xor   eax, edx             ; ones ^ x
  andn  eax, r8d, eax        ; (ones ^ x) & ~twos
  xor   r8d, edx             ; twos ^ x
  andn  r8d, eax, r8d        ; (twos ^ x) & ~ones
  ```
- Modern superscalar processors execute these operations at a sustained rate of **2 to 3 instructions per clock cycle**, processing hundreds of millions of integers per second.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Canonical Walkthrough 1: Single Number II FSM State Trace
**Input:** `nums = [2, 2, 3, 2]`
- Binary of $2$: `0010_2`
- Binary of $3$: `0011_2`
- Expected Unique: $\mathbf{3}$

```
                  SINGLE NUMBER II STEP-BY-STEP FSM TRACE
                  
   Step   Input x     ones Before   twos Before   ones After = (ones^x)&~twos   twos After = (twos^x)&~ones
  +-----+-----------+-------------+-------------+-----------------------------+-----------------------------+
  |  0  | (Initial) | 0000 (0)    | 0000 (0)    | 0000 (0)                    | 0000 (0)                    |
  |  1  | 0010 (2)  | 0000 (0)    | 0000 (0)    | (0000^0010)&~0 = 0010 (2)   | (0000^0010)&~2 = 0000 (0)   |
  |  2  | 0010 (2)  | 0010 (2)    | 0000 (0)    | (0010^0010)&~0 = 0000 (0)   | (0000^0010)&~0 = 0010 (2)   |
  |  3  | 0011 (3)  | 0000 (0)    | 0010 (2)    | (0000^0011)&~2 = 0001 (1)   | (0010^0011)&~1 = 0010 (2)   |
  |  4  | 0010 (2)  | 0001 (1)    | 0010 (2)    | (0001^0010)&~2 = 0011 (3)   | (0010^0010)&~3 = 0000 (0)   |
  +-----+-----------+-------------+-------------+-----------------------------+-----------------------------+
   FINAL STATE: ones = 0011_2 = 3. twos = 0000_2 = 0.
   RETURN: 3. Correct!
```

---

### 4.2 Canonical Walkthrough 2: Single Number III Parity Partitioning Trace
**Input:** `nums = [1, 2, 1, 3, 2, 5]`
- Unique elements: $a = 3$ (`0011_2`), $b = 5$ (`0101_2`).

#### Step 1: Global XOR
$$X = 1 \oplus 2 \oplus 1 \oplus 3 \oplus 2 \oplus 5 = (1 \oplus 1) \oplus (2 \oplus 2) \oplus (3 \oplus 5) = 0 \oplus 0 \oplus 6 = \mathbf{6} \quad (0110_2)$$

#### Step 2: Lowest Differing Bit
$$\text{diffBit} = X \ \& \ (-X) = 6 \ \& \ (-6) = 0110_2 \ \& \ 1010_2 = \mathbf{2} \quad (0010_2)$$
Bit 1 (weight 2) is 1 in $X$. This means one unique number has bit 1 set to 1, and the other has bit 1 set to 0.
- In $3$ (`0011_2`): bit 1 is **1** ($3 \ \& \ 2 \neq 0$).
- In $5$ (`0101_2`): bit 1 is **0** ($5 \ \& \ 2 == 0$).

#### Step 3: Stream Partitioning & Cancellation

| Element | Binary | `(val & 2) == 0`? | Target Bucket | Bucket 0 (`a`) Running XOR | Bucket 1 (`b`) Running XOR |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1** | `0001` | True (Bit 1 is 0) | Bucket 0 | $0 \oplus 1 = 1$ | $0$ |
| **2** | `0010` | False (Bit 1 is 1) | Bucket 1 | $1$ | $0 \oplus 2 = 2$ |
| **1** | `0001` | True (Bit 1 is 0) | Bucket 0 | $1 \oplus 1 = \mathbf{0}$ | $2$ |
| **3** | `0011` | False (Bit 1 is 1) | Bucket 1 | $0$ | $2 \oplus 3 = 1$ |
| **2** | `0010` | False (Bit 1 is 1) | Bucket 1 | $0$ | $1 \oplus 2 = \mathbf{3}$ |
| **5** | `0101` | True (Bit 1 is 0) | Bucket 0 | $0 \oplus 5 = \mathbf{5}$ | $3$ |

**Final Results:** Bucket 0 = $\mathbf{5}$, Bucket 1 = $\mathbf{3}$.
Both unique numbers isolated in strictly two sequential passes!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Exercise 5.1: Two Missing Numbers in Range $[1, N]$
- **Problem Statement:** You are given an array of size $N - 2$ containing distinct integers in the range $[1, N]$. Exactly two numbers in the range are missing. Find the two missing numbers in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ space.
- **Solution Strategy:**
  1. XOR all numbers in the array with all integers from $1$ to $N$.
  2. The resulting value is $X = a \oplus b$, where $a$ and $b$ are the two missing numbers.
  3. Isolate the lowest set bit $D = X \ \& \ (-X)$.
  4. Partition all numbers in the array AND all integers in $[1, N]$ into two buckets based on bit $D$.
  5. The XOR sum of each bucket yields $a$ and $b$!

### Exercise 5.2: In-Place Variable Swap & The Aliasing Danger
- **Problem Statement:** Explain how `a ^= b; b ^= a; a ^= b;` swaps two variables without temporary storage, and explain what happens if `a` and `b` reference the same memory address.
- **Analysis:**
  - Let $a = X, b = Y$.
  1. $a = X \oplus Y$
  2. $b = Y \oplus (X \oplus Y) = X$
  3. $a = (X \oplus Y) \oplus X = Y$. Swapped!
  - **The Aliasing Bug:** If $a$ and $b$ are references to the same array element (`Swap(ref arr[i], ref arr[j])` where $i == j$):
    Line 1 executes: `arr[i] = arr[i] ^ arr[i] = 0`.
    The value is instantly zeroed out and destroyed!
  - *Best Practice:* In modern C#, use tuple deconstruction `(a, b) = (b, a)`, which the compiler lowers directly to register swaps without aliasing risks.

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

```mermaid
flowchart TD
    Problem["Parity Problem Detected"] --> Q1{"How many times do duplicate elements appear?"}
    
    Q1 -- "Twice (Even Repetitions)" --> Q2{"How many unique elements exist?"}
    Q2 -- "Exactly 1 Unique" --> S1["Single Number I<br/>Global XOR Accumulation<br/>nums[0] ^ nums[1] ^ ..."]
    Q2 -- "Exactly 2 Unique" --> S3["Single Number III<br/>Global XOR -> Isolate LSB (x & -x)<br/>Partition array into two disjoint streams"]
    
    Q1 -- "Three Times (Odd Repetitions)" --> S2["Single Number II<br/>Digital Logic Mod-3 FSM<br/>ones = (ones ^ x) & ~twos<br/>twos = (twos ^ x) & ~ones"]
    
    Q1 -- "Arbitrary K Times" --> SK["Generalized Mod-K Solver<br/>Sum each bit position modulo K"]
```

### Industrial Systems Applications
1. **RAID-5 Disk Arrays:** In storage architectures, $N-1$ data disks are paired with 1 parity disk. The parity disk stores $P = D_1 \oplus D_2 \oplus \dots \oplus D_{N-1}$. If disk $k$ suffers catastrophic hardware failure, its contents are reconstructed on the fly by XORing the surviving $N-2$ disks with the parity disk: $D_k = P \oplus \bigoplus_{j \neq k} D_j$.
2. **Cryptographic Stream Ciphers:** In algorithms like ChaCha20 and AES-CTR, plaintext blocks are encrypted by XORing with pseudorandom keystream blocks: $C = P \oplus K$. Decryption is identical: $P = C \oplus K$, because $(P \oplus K) \oplus K = P \oplus 0 = P$.

---

## 7. 🎯 Daily Checkpoint Questions

### Checkpoint 1: Why XOR Cancels Duplicate Pairs
**Question:** Rigorously explain why the XOR operator cancels duplicate pairs regardless of their positions or order in an array.
**Answer:** *Because the XOR operator over $\{0, 1\}^W$ forms an Abelian Group satisfying commutativity ($a \oplus b = b \oplus a$) and associativity ($(a \oplus b) \oplus c = a \oplus (b \oplus c)$), any sequence of XOR operations can be reordered arbitrarily. By moving duplicate pairs adjacent to each other, the Self-Inverse property ($a \oplus a = 0$) causes every pair to collapse to the identity element $0$. Because $0 \oplus u = u$, only the unpaired element remains.*

### Checkpoint 2: Digital Logic of Single Number II
**Question:** In Single Number II, explain why the update formula for `ones` is `ones = (ones ^ x) & ~twos`.
**Answer:** *The register `ones` tracks whether a bit has appeared an odd number of times (state 1 mod 3). If incoming bit $x$ is 1, `ones` should toggle ($ones \oplus x$). However, if the current count is 2 (represented by `twos = 1`), adding $x=1$ advances the count to 3, which must reset to 0 mod 3. ANDing with `~twos` ensures that whenever `twos` is 1, `ones` is forced to 0 rather than becoming 1, enforcing the correct $2 \to 0$ transition.*

### Checkpoint 3: The Role of the Lowest Differing Bit in Single Number III
**Question:** In Single Number III, why does isolating the lowest set bit of $a \oplus b$ guarantee that $a$ and $b$ fall into different buckets?
**Answer:** *Let $X = a \oplus b$. Since $a \neq b$, $X \neq 0$, meaning $X$ has at least one bit set to 1. If bit $k$ is 1 in $X$, by definition of XOR, bit $k$ must be 1 in $a$ and 0 in $b$, or vice versa. Isolating this bit via $D = X \ \& \ (-X)$ gives a mask with exactly one set bit at index $k$. Testing $(val \ \& \ D) == 0$ will evaluate to true for one number and false for the other, placing them in opposite buckets.*

### Checkpoint 4: The int.MinValue Overflow Hazard in Single Number III
**Question:** In Single Number III, what happens if the two unique numbers produce $X = a \oplus b = \text{int.MinValue}$, and how is it resolved?
**Answer:** *`int.MinValue` is $-2^{31}$. In 32-bit signed Two's Complement, $-(-2^{31})$ overflows because $+2^{31}$ cannot be represented in a 32-bit signed integer. Calculating $X \ \& \ (-X)$ in checked mode throws an `OverflowException`; in unchecked mode, it returns `int.MinValue`. To prevent arithmetic overflow when negating, $X$ is promoted to a 64-bit signed integer (`long`) before computing the two's complement negation: `(long)X & -(long)X`.*

### Checkpoint 5: Generalized Mod-K Scalability
**Question:** When is the digital logic FSM approach superior to the 32-pass bit-counting loop for mod-$K$ single number problems?
**Answer:** *For $K = 3$, the digital logic FSM requires only 2 registers and processes the array in a single forward pass with 6 bitwise instructions per element, operating with zero branches and maximum cache efficiency. For large arbitrary $K$ (e.g. $K = 17$), designing an FSM requires $\lceil \log_2 K \rceil$ bit registers and complex multi-variable boolean equations, making the 32-pass bit-counting loop vastly simpler to implement and maintain with identical asymptotic $\mathcal{O}(32N) = \mathcal{O}(N)$ complexity.*

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 297 (Week 43)` |
| **Title** | Week 43 — Day 297: The XOR Principle & Linear Algebraic Duality: Single Number Variants & Parity Partitioning |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 43 Binary Arithmetic Bitwise Foundations |
| **Direct Prerequisite** | [day-296-fundamental-bit-manipulation-tricks-isolating](day-296-fundamental-bit-manipulation-tricks-isolating.md) |
| **Primary Concrete Artifacts** | `XorParityPartitionEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `XorParityPartitionEngine`.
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
| **Baseline Comparison** | Benchmark custom `XorParityPartitionEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
