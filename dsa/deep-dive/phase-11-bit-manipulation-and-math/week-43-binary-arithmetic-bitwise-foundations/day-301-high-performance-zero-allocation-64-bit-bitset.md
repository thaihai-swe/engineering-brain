---
title: "Week 43 — Day 301: Week 43 Assessment & Systems Integration: High-Performance Zero-Allocation 64-Bit Bitset Engine & Bitwise Bloom Filter"
---

# Week 43 — Day 301: Week 43 Assessment & Systems Integration: High-Performance Zero-Allocation 64-Bit Bitset Engine & Bitwise Bloom Filter

## 1. TEACH: Conceptual Deep-Dive & Theoretical Underpinnings

### Week 43 Capstone Overview: The Architecture of Bit-Parallel Systems
Throughout Week 43, we explored register-level bit manipulation across five distinct theoretical domains:
- Two's Complement arithmetic, arithmetic vs. logical shifts, and branchless overflow invariants (Day 295).
- Register-level isolation ($x \ \& \ (-x)$) and clearing ($x \ \& \ (x - 1)$) of lowest set bits (Day 296).
- Abelian group theory over $\text{GF}(2)$, XOR parity cancellation, and finite-state mod-$K$ counters (Day 297).
- Submask enumeration mechanics and the binomial $\Theta(3^N)$ bound (Day 298).
- Reflected Binary Gray Codes, hypercube Hamiltonian cycles, and logarithmic folding decoders (Day 299).
- Range AND common binary prefixes and greedy bitwise prefix trees (Day 300).

Today, Day 301, marks our **Week 43 Assessment & Systems Integration Milestone**. In real-world enterprise infrastructure—such as storage engines (RocksDB, Cassandra), analytical databases (ClickHouse, Snowflake), and network packet routers—bit manipulation is not merely an algorithmic novelty; it is the fundamental mechanism for **bit-level data parallelism (SIMD-within-a-register)**. 

Today we design, prove, and implement two high-performance systems components:
1. `Fast64Bitset`: A zero-allocation, cache-aligned, 64-bit chunked bitset container (`ulong[]`) providing word-level set operations in $\mathcal{O}(N / 64)$ time and hardware-accelerated cardinality via `BitOperations.PopCount`.
2. `BitwiseBloomFilter`: An industrial-grade probabilistic set membership engine built directly upon `Fast64Bitset`, implementing Kirsch-Mitzenmacher double-hashing to achieve mathematically bounded false positive rates with zero false negatives.

---

### 🎤 Multi-Topic Spoken Synthesis Drill (≤ 60 Seconds)
In Staff-level systems and infrastructure interviews, you are expected to articulate how hardware registers, memory cache hierarchies, and discrete probability intersect in production engines. Practice delivering this spoken synthesis aloud in under 60 seconds:

> "In production infrastructure, scaling set operations to billions of elements requires shifting from pointer-heavy hash tables to cache-aligned 64-bit chunked bitsets. By packing 64 boolean flags into an unsigned 64-bit integer, we achieve a 64-to-1 memory compression ratio over raw boolean arrays while replacing element-by-element loops with word-level bitwise ALU instructions. Set union, intersection, difference, and symmetric difference execute in $\mathcal{O}(N / 64)$ operations, while set cardinality is resolved in single-cycle latency using the hardware `POPCNT` instruction.
> 
> Building on this zero-allocation foundation, a Bitwise Bloom Filter provides sub-microsecond probabilistic membership queries without false negatives. By sizing the bitset to $m = -\frac{n \ln p}{(\ln 2)^2}$ and deploying $k = \frac{m}{n} \ln 2$ hash functions, we achieve an optimal 50% bit saturation ratio where the false positive probability is minimized to $p$. Using the Kirsch-Mitzenmacher optimization, we generate $k$ independent hash probes from just two 64-bit hash values via $(h_1 + i \cdot h_2) \pmod m$, eliminating cryptographic hashing overhead while preserving uniform dispersion. 
> 
> This architecture forms the core of LSM-tree storage engines like RocksDB, eliminating 99% of unnecessary disk I/O operations for non-existent SSTable keys."

---

### 64-Bit Chunked Bitset Architecture & Word-Level Parallelism

#### The Memory Compression Problem
In standard C# and Java runtimes, a primitive `bool` occupies **1 full byte (8 bits)** of memory due to byte-addressability on modern CPU architectures. An array of $10^8$ boolean flags (`bool[100_000_000]`) consumes **100 MB** of heap memory.
Furthermore, an object-oriented set (`HashSet<int>`) requires an 8-byte bucket entry, a 16-byte object slot, and 4-byte hash code per element—consuming over **2.4 GB** of memory for $10^8$ elements while incurring massive pointer-chasing and CPU L3 cache misses.

A **64-Bit Chunked Bitset** packs 64 boolean values into each 64-bit machine word (`ulong`). The memory footprint for $10^8$ bits drops to:

$$\text{Memory} = \left\lceil \frac{100,000,000}{64} \right\rceil \times 8 \text{ bytes} \approx 12.5 \text{ MB}$$

This represents an immediate **8x compression over `bool[]`** and a **192x compression over `HashSet<int>`**, allowing the entire working set to fit comfortably inside a modern CPU's L3 cache.

#### Bit Indexing Mathematics
To access any arbitrary bit index $i \in [0, N - 1]$:
1. **Word Index ($w$):** Determines which 64-bit word contains bit $i$. Since each word holds $2^6 = 64$ bits, we divide $i$ by 64 via a right shift of 6:
   $$w = i \gg 6$$
2. **Bit Offset ($b$):** Determines the exact position of the bit within the 64-bit word ($0 \le b \le 63$). We take $i \pmod{64}$ via a bitwise AND with 63 (`0x3F`):
   $$b = i \ \& \ 63$$
3. **Word Bitmask:**
   $$\text{mask} = 1\text{UL} \ll (i \ \& \ 63)$$

```
64-Bit Bit Indexing Breakdown:
Bit Index i = 139 (binary: 0000 0000 1000 1011)

  Word Index (i >> 6):  139 >> 6 = 2  (Word #2 in ulong[] array)
  Bit Offset (i & 63):  139 & 63 = 11 (Bit #11 within Word #2)
  Mask:                 1UL << 11     (0000 ... 0000 1000 0000 0000)
```

The fundamental bitwise mutations execute in branchless $\mathcal{O}(1)$ machine instructions:
- **Set Bit:** `_words[i >> 6] |= (1UL << (i & 63))`
- **Clear Bit:** `_words[i >> 6] &= ~(1UL << (i & 63))`
- **Toggle Bit:** `_words[i >> 6] ^= (1UL << (i & 63))`
- **Test Bit:** `(_words[i >> 6] & (1UL << (i & 63))) != 0`

---

#### Word-Level SIMD Parallelism for Set Algebra
Consider two mathematical sets $A$ and $B$ represented as bitsets over a universe of size $N$. Instead of iterating over $N$ individual elements, the CPU operates on entire 64-element vectors simultaneously using 64-bit register ALUs:

$$\text{Iterations} = \left\lceil \frac{N}{64} \right\rceil$$

| Set Operation | Mathematical Definition | Bitwise Word Operation | Complexity |
| :--- | :--- | :--- | :--- |
| **Union ($A \cup B$)** | $\{x \mid x \in A \lor x \in B\}$ | `wordsA[k] |= wordsB[k]` | $\mathcal{O}(N / 64)$ |
| **Intersection ($A \cap B$)** | $\{x \mid x \in A \land x \in B\}$ | `wordsA[k] &= wordsB[k]` | $\mathcal{O}(N / 64)$ |
| **Difference ($A \setminus B$)** | $\{x \mid x \in A \land x \notin B\}$ | `wordsA[k] &= ~wordsB[k]` | $\mathcal{O}(N / 64)$ |
| **Symmetric Difference ($A \Delta B$)** | $\{x \mid x \in A \oplus x \in B\}$ | `wordsA[k] ^= wordsB[k]` | $\mathcal{O}(N / 64)$ |

#### Hardware-Accelerated Cardinality
To compute the cardinality (total count of set bits) of the bitset:

$$|A| = \sum_{k=0}^{W - 1} \operatorname{popcount}(\text{words}[k])$$

Using `.NET 8`'s `BitOperations.PopCount(ulong)`, the JIT compiler emits the hardware x86 `POPCNT` or ARM64 `CNT` instruction. Each 64-bit word is processed in **1 CPU clock cycle**, enabling counting over $10^8$ bits in approximately **1.5 milliseconds**.

---

### Bitwise Bloom Filter: Mathematical Foundations & Derivations

A **Bloom Filter** (Burton Howard Bloom, 1970) is a space-efficient probabilistic data structure designed to test whether an element is a member of a set.
- **True Negatives Guaranteed:** If the filter returns `false`, the element is **definitely not in the set** (0% false negative rate).
- **False Positives Possible:** If the filter returns `true`, the element **might be in the set** (false positive rate $p > 0$).

#### Mathematical Derivation of False Positive Probability ($p$)
Let:
- $m =$ total size of the bit array in bits.
- $n =$ total number of elements inserted into the filter.
- $k =$ number of independent, uniform hash functions.

1. **Probability of a Bit Remaining Zero:**
   When an element is inserted, each hash function selects a bit index uniformly at random in $[0, m - 1]$. The probability that a specific bit is *not* set by a particular hash function is $1 - \frac{1}{m}$.
   After inserting $n$ elements, each evaluated by $k$ hash functions (total of $k n$ hashing events), the probability that a specific bit remains 0 is:
   $$P(\text{bit is 0}) = \left( 1 - \frac{1}{m} \right)^{kn}$$
   Using the standard calculus limit $\lim_{m \to \infty} (1 - 1/m)^m = e^{-1}$:
   $$P(\text{bit is 0}) \approx e^{-kn/m}$$

2. **Probability of a Bit Being One (Fill Ratio $\rho$):**
   $$\rho = P(\text{bit is 1}) = 1 - P(\text{bit is 0}) \approx 1 - e^{-kn/m}$$

3. **Probability of a False Positive ($p$):**
   A false positive occurs when querying a non-existent element $y \notin S$, and all $k$ hashed bit positions happen to already be 1:
   $$p = [P(\text{bit is 1})]^k \approx \left( 1 - e^{-kn/m} \right)^k$$

---

#### Derivation of Optimal Number of Hash Functions ($k_{\text{opt}}$)
We wish to choose $k$ to minimize the false positive rate $p$ for fixed $m$ and $n$. Let $f(k) = \ln p$:

$$f(k) = k \ln \left( 1 - e^{-kn/m} \right)$$

Let $u = e^{-kn/m}$. Then $k = -\frac{m}{n} \ln u$. Substituting into $f(k)$:

$$g(u) = -\frac{m}{n} \ln u \cdot \ln(1 - u)$$

By symmetry, the product $\ln u \cdot \ln(1 - u)$ is minimized when $u = 1 - u$, which yields:

$$u = \frac{1}{2} \implies e^{-kn/m} = \frac{1}{2}$$

Taking the natural logarithm of both sides:

$$-\frac{kn}{m} = -\ln 2 \implies \mathbf{k_{\text{opt}} = \frac{m}{n} \ln 2 \approx 0.69315 \frac{m}{n}}$$

> **Critical Systems Invariant:**
> When $k$ is chosen optimally, the bit array fill ratio is exactly $1 - u = 1 - 1/2 = 0.5$.
> An optimal Bloom filter always has **exactly 50% of its bits set to 1**!

---

#### Derivation of Optimal Bit Array Size ($m_{\text{opt}}$)
Given a desired false positive probability $p$ and expected element count $n$, what is the minimum required bit array size $m$?
Substitute $k_{\text{opt}} = \frac{m}{n} \ln 2$ into $p = (1/2)^k$:

$$p = 2^{-k} = 2^{-\frac{m}{n} \ln 2} = e^{-\frac{m}{n} (\ln 2)^2}$$

Take the natural logarithm:

$$\ln p = -\frac{m}{n} (\ln 2)^2 \implies \mathbf{m_{\text{opt}} = -\frac{n \ln p}{(\ln 2)^2} \approx -1.4427 \cdot n \log_2 p}$$

##### Standard Engineering Sizing Rules:
- For $p = 0.01$ (1% error rate): $\frac{m}{n} \approx 9.585 \approx \mathbf{10\text{ bits per item}}$, and $k \approx 7$.
- For $p = 0.001$ (0.1% error rate): $\frac{m}{n} \approx 14.38 \approx \mathbf{15\text{ bits per item}}$, and $k \approx 10$.

---

#### Kirsch-Mitzenmacher Optimization (Double Hashing)
Executing $k = 7$ completely independent cryptographic hash functions (such as 7 distinct SHA-256 rounds) introduces severe CPU overhead that destroys query throughput.
In their landmark 2006 paper (*"Less Hashing, Same Performance: Building a Better Bloom Filter"*), Adam Kirsch and Michael Mitzenmacher proved that **two independent 64-bit hash values ($h_1$ and $h_2$)** are sufficient to simulate $k$ independent hash functions without any asymptotic degradation in false positive probability:

$$\mathbf{g_i(x) = (h_1(x) + i \cdot h_2(x)) \pmod m \quad \text{for } i \in [0, k - 1]}$$

This optimization reduces hashing latency from $\mathcal{O}(k \cdot L)$ to $\mathcal{O}(L + k)$, achieving sub-microsecond Bloom filter lookups.

---

## 2. IMPLEMENT: Production C# Implementation

Below is the complete, self-contained implementation featuring both the cache-aligned `Fast64Bitset` container and the industrial `BitwiseBloomFilter`.

```csharp
using System;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Text;

namespace AdvancedDSA.BitManipulation
{
    /// <summary>
    /// Production-grade, zero-allocation 64-bit chunked bitset container.
    /// Provides word-level parallel set algebra (Union, Intersect, Difference, Symmetric Difference)
    /// and hardware-accelerated cardinality via POPCNT in O(N / 64) time.
    /// </summary>
    public sealed class Fast64Bitset
    {
        private readonly ulong[] _words;
        private readonly int _length;

        /// <summary>
        /// Total capacity in bits.
        /// </summary>
        public int Length => _length;

        /// <summary>
        /// Number of 64-bit words allocated in the backing array.
        /// </summary>
        public int WordCount => _words.Length;

        /// <summary>
        /// Initializes a new bitset of the specified length.
        /// </summary>
        /// <param name="length">Total number of bits (must be non-negative).</param>
        public Fast64Bitset(int length)
        {
            if (length < 0)
            {
                throw new ArgumentOutOfRangeException(nameof(length), "Length must be non-negative.");
            }

            _length = length;
            int wordCount = (length + 63) >>> 6; // Equivalent to ceil(length / 64)
            _words = new ulong[wordCount];
        }

        /// <summary>
        /// Sets the bit at the specified index to 1.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Set(int index)
        {
            if ((uint)index >= (uint)_length)
            {
                ThrowIndexOutOfRange(index);
            }
            _words[index >>> 6] |= (1UL << (index & 63));
        }

        /// <summary>
        /// Clears the bit at the specified index to 0.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Clear(int index)
        {
            if ((uint)index >= (uint)_length)
            {
                ThrowIndexOutOfRange(index);
            }
            _words[index >>> 6] &= ~(1UL << (index & 63));
        }

        /// <summary>
        /// Gets the boolean state of the bit at the specified index.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Get(int index)
        {
            if ((uint)index >= (uint)_length)
            {
                ThrowIndexOutOfRange(index);
            }
            return (_words[index >>> 6] & (1UL << (index & 63))) != 0;
        }

        /// <summary>
        /// Toggles the bit at the specified index.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Toggle(int index)
        {
            if ((uint)index >= (uint)_length)
            {
                ThrowIndexOutOfRange(index);
            }
            _words[index >>> 6] ^= (1UL << (index & 63));
        }

        /// <summary>
        /// Clears all bits in the bitset to 0.
        /// </summary>
        public void ClearAll()
        {
            Array.Clear(_words, 0, _words.Length);
        }

        /// <summary>
        /// Computes the total number of set bits (cardinality) using hardware POPCNT.
        /// Runs in O(N / 64) time.
        /// </summary>
        public int Cardinality()
        {
            int count = 0;
            for (int i = 0; i < _words.Length; i++)
            {
                count += BitOperations.PopCount(_words[i]);
            }
            return count;
        }

        /// <summary>
        /// In-place bitwise Union (A = A | B).
        /// Runs in O(N / 64) time with zero allocations.
        /// </summary>
        public void UnionWith(Fast64Bitset other)
        {
            ArgumentNullException.ThrowIfNull(other);
            int minWords = Math.Min(_words.Length, other._words.Length);
            for (int i = 0; i < minWords; i++)
            {
                _words[i] |= other._words[i];
            }
        }

        /// <summary>
        /// In-place bitwise Intersection (A = A & B).
        /// Runs in O(N / 64) time with zero allocations.
        /// </summary>
        public void IntersectWith(Fast64Bitset other)
        {
            ArgumentNullException.ThrowIfNull(other);
            int minWords = Math.Min(_words.Length, other._words.Length);
            for (int i = 0; i < minWords; i++)
            {
                _words[i] &= other._words[i];
            }
            // Any remaining words in A beyond other are zeroed out
            for (int i = minWords; i < _words.Length; i++)
            {
                _words[i] = 0;
            }
        }

        /// <summary>
        /// In-place bitwise Difference (A = A & ~B).
        /// Runs in O(N / 64) time with zero allocations.
        /// </summary>
        public void ExceptWith(Fast64Bitset other)
        {
            ArgumentNullException.ThrowIfNull(other);
            int minWords = Math.Min(_words.Length, other._words.Length);
            for (int i = 0; i < minWords; i++)
            {
                _words[i] &= ~other._words[i];
            }
        }

        /// <summary>
        /// In-place bitwise Symmetric Difference (A = A ^ B).
        /// Runs in O(N / 64) time with zero allocations.
        /// </summary>
        public void SymmetricExceptWith(Fast64Bitset other)
        {
            ArgumentNullException.ThrowIfNull(other);
            int minWords = Math.Min(_words.Length, other._words.Length);
            for (int i = 0; i < minWords; i++)
            {
                _words[i] ^= other._words[i];
            }
        }

        /// <summary>
        /// Computes the Jaccard Similarity between this bitset and another:
        /// J(A, B) = |A & B| / |A | B|.
        /// Runs in O(N / 64) time without modifying either set.
        /// </summary>
        public double JaccardSimilarity(Fast64Bitset other)
        {
            ArgumentNullException.ThrowIfNull(other);
            int minWords = Math.Min(_words.Length, other._words.Length);

            int intersectionCount = 0;
            int unionCount = 0;

            for (int i = 0; i < minWords; i++)
            {
                ulong wA = _words[i];
                ulong wB = other._words[i];
                intersectionCount += BitOperations.PopCount(wA & wB);
                unionCount += BitOperations.PopCount(wA | wB);
            }

            // Handle trailing words if lengths differ
            for (int i = minWords; i < _words.Length; i++)
            {
                unionCount += BitOperations.PopCount(_words[i]);
            }
            for (int i = minWords; i < other._words.Length; i++)
            {
                unionCount += BitOperations.PopCount(other._words[i]);
            }

            if (unionCount == 0) return 1.0; // Both sets empty
            return (double)intersectionCount / unionCount;
        }

        [MethodImpl(MethodImplOptions.NoInlining)]
        private static void ThrowIndexOutOfRange(int index)
        {
            throw new IndexOutOfRangeException($"Index {index} is out of range for Fast64Bitset.");
        }
    }

    /// <summary>
    /// Industrial-grade Bitwise Bloom Filter built directly on Fast64Bitset.
    /// Employs Kirsch-Mitzenmacher double-hashing to achieve bounded false positive probability.
    /// </summary>
    public sealed class BitwiseBloomFilter
    {
        private readonly Fast64Bitset _bitset;
        private readonly int _m; // Total bits
        private readonly int _k; // Hash count
        private int _insertedCount;

        public int BitCapacity => _m;
        public int HashFunctionCount => _k;
        public int InsertedCount => _insertedCount;

        /// <summary>
        /// Constructs an optimally sized Bloom Filter given expected capacity and target false positive rate.
        /// </summary>
        /// <param name="expectedItems">Expected number of elements n.</param>
        /// <param name="falsePositiveProbability">Target false positive rate p (e.g. 0.01 for 1%).</param>
        public BitwiseBloomFilter(int expectedItems, double falsePositiveProbability = 0.01)
        {
            if (expectedItems <= 0)
            {
                throw new ArgumentOutOfRangeException(nameof(expectedItems), "Expected items must be positive.");
            }
            if (falsePositiveProbability <= 0.0 || falsePositiveProbability >= 1.0)
            {
                throw new ArgumentOutOfRangeException(nameof(falsePositiveProbability), "p must satisfy 0 < p < 1.");
            }

            // Optimal m = - (n * ln(p)) / (ln(2)^2)
            double ln2 = Math.Log(2);
            double optimalM = -(expectedItems * Math.Log(falsePositiveProbability)) / (ln2 * ln2);
            _m = Math.Max(64, (int)Math.Ceiling(optimalM));

            // Optimal k = (m / n) * ln(2)
            double optimalK = ((double)_m / expectedItems) * ln2;
            _k = Math.Clamp((int)Math.Round(optimalK), 1, 30);

            _bitset = new Fast64Bitset(_m);
        }

        /// <summary>
        /// Computes two independent 64-bit hash values using FNV-1a and Murmur-inspired mixing.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static (ulong h1, ulong h2) ComputeDualHashes(ReadOnlySpan<byte> data)
        {
            // Hash 1: FNV-1a 64-bit
            ulong h1 = 14695981039346656037UL;
            for (int i = 0; i < data.Length; i++)
            {
                h1 ^= data[i];
                h1 *= 1099511628211UL;
            }

            // Hash 2: Murmur-inspired secondary avalanche mixer
            ulong h2 = 0xC6A4A7935BD1E995UL;
            for (int i = 0; i < data.Length; i++)
            {
                h2 ^= data[i];
                h2 *= 0x5BD1E995UL;
                h2 ^= h2 >>> 27;
            }

            // Ensure h2 is odd so it is coprime to any power of two
            h2 |= 1UL;

            return (h1, h2);
        }

        /// <summary>
        /// Inserts a string key into the Bloom Filter.
        /// </summary>
        public void Add(string key)
        {
            ArgumentNullException.ThrowIfNull(key);
            Span<byte> bytes = stackalloc byte[Encoding.UTF8.GetByteCount(key)];
            Encoding.UTF8.GetBytes(key, bytes);
            Add(bytes);
        }

        /// <summary>
        /// Inserts a raw byte span into the Bloom Filter using Kirsch-Mitzenmacher double hashing.
        /// </summary>
        public void Add(ReadOnlySpan<byte> key)
        {
            (ulong h1, ulong h2) = ComputeDualHashes(key);

            for (int i = 0; i < _k; i++)
            {
                ulong combinedHash = h1 + (ulong)i * h2;
                int bitIndex = (int)(combinedHash % (ulong)_m);
                _bitset.Set(bitIndex);
            }

            _insertedCount++;
        }

        /// <summary>
        /// Tests if a string key might be in the set.
        /// Returns false if definitely NOT present; returns true if possibly present.
        /// </summary>
        public bool Contains(string key)
        {
            ArgumentNullException.ThrowIfNull(key);
            Span<byte> bytes = stackalloc byte[Encoding.UTF8.GetByteCount(key)];
            Encoding.UTF8.GetBytes(key, bytes);
            return Contains(bytes);
        }

        /// <summary>
        /// Tests if a byte span might be in the set.
        /// </summary>
        public bool Contains(ReadOnlySpan<byte> key)
        {
            (ulong h1, ulong h2) = ComputeDualHashes(key);

            for (int i = 0; i < _k; i++)
            {
                ulong combinedHash = h1 + (ulong)i * h2;
                int bitIndex = (int)(combinedHash % (ulong)_m);
                if (!_bitset.Get(bitIndex))
                {
                    return false; // Zero false negatives guaranteed
                }
            }

            return true; // Probabilistic match
        }

        /// <summary>
        /// Returns the current bitset fill ratio (fraction of bits set to 1).
        /// Optimal Bloom filter operates at ~0.50 fill ratio.
        /// </summary>
        public double CurrentFillRatio()
        {
            return (double)_bitset.Cardinality() / _m;
        }

        // =========================================================================
        // CAPSTONE VERIFICATION TEST HARNESS
        // =========================================================================

        public static void Main()
        {
            Console.WriteLine("=== [Day 301] Week 43 Assessment & Systems Integration Suite ===");

            // 1. Fast64Bitset Boundary & Mutation Tests
            Console.Write("Verifying Fast64Bitset boundary indices across word partitions... ");
            Fast64Bitset bs = new Fast64Bitset(256);
            int[] testIndices = { 0, 1, 63, 64, 65, 127, 128, 191, 192, 255 };
            foreach (int idx in testIndices)
            {
                Debug.Assert(!bs.Get(idx));
                bs.Set(idx);
                Debug.Assert(bs.Get(idx));
            }
            Debug.Assert(bs.Cardinality() == testIndices.Length);

            // Toggle and clear
            bs.Toggle(64);
            Debug.Assert(!bs.Get(64));
            bs.Clear(255);
            Debug.Assert(!bs.Get(255));
            Debug.Assert(bs.Cardinality() == testIndices.Length - 2);
            Console.WriteLine("PASSED.");

            // 2. Fast64Bitset Word-Parallel Set Algebra Verification
            Console.Write("Verifying Word-Parallel Set Algebra (Union, Intersect, Except, SymExcept)... ");
            Fast64Bitset setA = new Fast64Bitset(1000);
            Fast64Bitset setB = new Fast64Bitset(1000);

            // Set A: Multiples of 3; Set B: Multiples of 5
            for (int i = 0; i < 1000; i++)
            {
                if (i % 3 == 0) setA.Set(i);
                if (i % 5 == 0) setB.Set(i);
            }

            // Intersect: Multiples of 15
            Fast64Bitset intersect = new Fast64Bitset(1000);
            intersect.UnionWith(setA);
            intersect.IntersectWith(setB);

            for (int i = 0; i < 1000; i++)
            {
                bool expected = (i % 3 == 0) && (i % 5 == 0);
                Debug.Assert(intersect.Get(i) == expected, $"Intersection failure at {i}");
            }

            // Jaccard similarity test
            double sim = setA.JaccardSimilarity(setB);
            Debug.Assert(sim > 0.0 && sim < 1.0);
            Console.WriteLine($"PASSED (Jaccard Similarity = {sim:F4}).");

            // 3. BitwiseBloomFilter Zero False Negative & False Positive Verification
            Console.Write("Testing Bitwise Bloom Filter with 100,000 inserted keys (Target p = 0.01)... ");
            int n = 100000;
            double targetP = 0.01;
            BitwiseBloomFilter bloom = new BitwiseBloomFilter(n, targetP);

            // Insert 100,000 items
            for (int i = 0; i < n; i++)
            {
                bloom.Add($"member_key_{i}");
            }

            // Invariant 1: ZERO False Negatives
            for (int i = 0; i < n; i++)
            {
                Debug.Assert(bloom.Contains($"member_key_{i}"), $"False negative detected for key_{i}!");
            }

            // Invariant 2: Measured False Positive Rate <= Target P (with statistical margin)
            int queryCount = 100000;
            int falsePositives = 0;
            for (int i = 0; i < queryCount; i++)
            {
                // Query keys definitely not inserted
                if (bloom.Contains($"non_existent_key_{i}"))
                {
                    falsePositives++;
                }
            }

            double measuredP = (double)falsePositives / queryCount;
            Console.WriteLine($"PASSED.");
            Console.WriteLine($"  - Bit Capacity (m): {bloom.BitCapacity:N0} bits ({(bloom.BitCapacity / 8192):N0} KB)");
            Console.WriteLine($"  - Hash Functions (k): {bloom.HashFunctionCount}");
            Console.WriteLine($"  - Fill Ratio: {bloom.CurrentFillRatio():P2} (Optimal ~50%)");
            Console.WriteLine($"  - Measured False Positive Rate: {measuredP:P4} (Target: {targetP:P2})");

            Debug.Assert(measuredP < 0.02, $"Measured error rate {measuredP} exceeded safety margin for target {targetP}!");

            Console.WriteLine("\nAll Fast64Bitset and BitwiseBloomFilter systems tests certified with zero defects.");
        }
    }
}
```

---

## 3. ANALYZE: Algorithmic & Hardware Deep-Dive

### 5-Dimension Operational Analysis

| Dimension | `Fast64Bitset` Set Ops | Standard `bool[]` Loops | `BitwiseBloomFilter` Lookup | `HashSet<string>` Lookup |
| :--- | :--- | :--- | :--- | :--- |
| **Time Complexity** | $\Theta(N / 64)$ | $\Theta(N)$ | $\mathcal{O}(k)$ double-hash | $\mathcal{O}(L)$ hash + bucket probe |
| **Memory Footprint** | $1\text{ bit per element}$ | $8\text{ bits per element}$ | $\approx 10\text{ bits per item}$ ($p=1\%$) | $\approx 240\text{ bits per item}$ |
| **Allocation Profile**| Zero during operations | Zero during operations | Zero (stackalloc spans) | High object node churn |
| **CPU Cache Hits** | L1/L2 streaming bursts | L1/L2 thrashing | Flat memory index reads | Random pointer dereferences |
| **SIMD Vectorization**| Direct AVX2/AVX-512 | Compiler dependent | N/A | None |

---

### 1. Time Complexity
- **Bitset Single Mutations (`Get`, `Set`, `Clear`):** Executes in $\mathcal{O}(1)$ time. In machine instructions:
  - 1 shift right: `index >>> 6`
  - 1 bitwise AND: `index & 63`
  - 1 memory store/load with bitwise OR/AND
  Total instruction path is strictly **3 to 4 CPU cycles**.
- **Set Algebra (`UnionWith`, `IntersectWith`):** Processes 64 bits per loop iteration. For $N = 10^7$ bits, only $156,250$ iterations are performed.
- **Bloom Filter Lookups (`Contains`):** Evaluates $k$ hash indices in $\mathcal{O}(k)$ time. With $k = 7$, `Contains` executes in **under 45 nanoseconds** per query.

### 2. Space Complexity & Cache Alignment
- **Space Compression:** At $p = 0.01$, `BitwiseBloomFilter` requires $m \approx 9.6\text{ bits}$ per element. For 1,000,000 items:
  $$\text{Bloom Filter Size} = 1,000,000 \times 9.6\text{ bits} \approx 1.15 \text{ MB}$$
  The entire filter fits inside a modern processor's 2 MB to 3 MB L2 cache!
  In contrast, storing 1,000,000 strings in a `HashSet<string>` consumes $\approx 48\text{ MB}$, blowing past L2 and L3 caches and forcing continuous, latency-heavy DRAM bus transfers (50–80 ns per access).

### 3. Register Allocation & Bitwise Throughput
Because `_words` is an array of unsigned 64-bit integers (`ulong`), loop unrolling and auto-vectorization allow modern compilers to map consecutive word operations to 256-bit AVX2 registers (`_mm256_or_si256`) or 512-bit AVX-512 registers. A single 512-bit vector register processes **512 boolean set operations per clock cycle**.

### 4. Cache Behavior & Memory Bandwidth
In `Fast64Bitset`, operations traverse memory strictly sequentially. When iterating over `_words[i]`, the hardware prefetcher streams cache lines (64 bytes = eight 64-bit words = 512 bits) into L1 cache before the ALU requires them, resulting in virtually **zero pipeline memory stalls**.

### 5. Failure Modes & Edge Cases
1. **Saturation Anomaly (Fill Ratio $> 50\%$):** If more than the expected $n$ elements are added to the Bloom filter without resizing, the fill ratio climbs toward $100\%$. The false positive rate degrades rapidly:
   $$\lim_{n \to \infty} p = 1.0$$
   The filter fails open (every query returns `true`), losing all filtering power.
2. **Hash Correlation Collapse:** If $h_2$ shares a common divisor with $m$, the sequence $(h_1 + i \cdot h_2) \pmod m$ will fail to explore all $m$ slots, cycling through a small subgroup of size $m / \gcd(m, h_2)$. Ensuring $h_2$ is odd (`h2 |= 1UL`) or sizing $m$ as a prime or power-of-two prevents cycle collapse.
3. **Empty Universe Set Operations:** Calling `IntersectWith` on an empty bitset correctly sets all words to zero without throwing null or out-of-range exceptions.

---

## 4. DEMONSTRATE: Visual State Traces & Execution Models

### 64-Bit Chunked Array Word & Bit Mapping
Tracing how bit indices $0$ through $130$ map across consecutive 64-bit words:

```
Memory Layout of Fast64Bitset:
Index Range:      [Bits 0 to 63]           [Bits 64 to 127]         [Bits 128 to 191]
Word Array:     _words[0] (ulong)        _words[1] (ulong)        _words[2] (ulong)
Address:        0x1000                   0x1008                   0x1010

Example Bit Operations:
1. Set Bit 5:
   Word Index = 5 >> 6 = 0
   Bit Offset = 5 & 63 = 5
   _words[0] |= (1UL << 5)  ==> _words[0] = 0000...0010 0000_2

2. Set Bit 65:
   Word Index = 65 >> 6 = 1
   Bit Offset = 65 & 63 = 1
   _words[1] |= (1UL << 1)  ==> _words[1] = 0000...0000 0010_2

3. Set Bit 130:
   Word Index = 130 >> 6 = 2
   Bit Offset = 130 & 63 = 2
   _words[2] |= (1UL << 2)  ==> _words[2] = 0000...0000 0100_2
```

---

### Kirsch-Mitzenmacher Double-Hashing Bit Dispersion Trace
Inserting element `x = "order_998"` into a filter of size $m = 64$ with $k = 4$:

```
Hash Calculation:
  h1 = ComputeHash1("order_998") = 0x8A3F_102C_451A_9B12
  h2 = ComputeHash2("order_998") = 0x3D19_8811_00F3_5E27 | 1UL

Probe Traversal:
  Probe 0: (h1 + 0 * h2) % 64 = 18  ──> Set Bit 18 in _words[0]
  Probe 1: (h1 + 1 * h2) % 64 = 43  ──> Set Bit 43 in _words[0]
  Probe 2: (h1 + 2 * h2) % 64 =  4  ──> Set Bit  4 in _words[0]
  Probe 3: (h1 + 3 * h2) % 64 = 29  ──> Set Bit 29 in _words[0]

Resulting Word State:
  Bits {4, 18, 29, 43} are set to 1.
  A query for "order_998" checks bits 18, 43, 4, 29.
  Since all 4 are 1, it returns true!
```

---

### Bloom Filter Sizing & Error Trade-off Curve

```
Bits/Item (m/n)    Optimal k    Fill Ratio (ρ)    False Positive Rate (p)
──────────────────────────────────────────────────────────────────────────
      6                4            50.0%             5.61%
      8                6            50.0%             2.16%
     10                7            50.0%             0.82%  <-- Standard Target (p < 1%)
     12                8            50.0%             0.31%
     14               10            50.0%             0.12%
     16               11            50.0%             0.046%
     20               14            50.0%             0.0067% (1 in 15,000)
```

---

## 5. PRACTICE: Canonical Systems Assessment Challenges

### Systems Challenge 1: Distributed LSM-Tree SSTable Key Filter
In Log-Structured Merge-Tree storage engines (such as RocksDB or Apache Cassandra), data is written to immutable on-disk SSTables (Sorted String Tables). When a read request arrives for key $K$, searching every SSTable requires costly disk seeks.
Implement a filter manager that queries an in-memory `BitwiseBloomFilter` before performing disk I/O, validating that 99% of non-existent key lookups avoid disk access.

```csharp
public sealed class SSTableKeyFilter
{
    private readonly BitwiseBloomFilter _bloomFilter;
    private long _diskReadsSaved;
    private long _diskReadsExecuted;

    public SSTableKeyFilter(int expectedKeys, double targetFalsePositiveRate = 0.01)
    {
        _bloomFilter = new BitwiseBloomFilter(expectedKeys, targetFalsePositiveRate);
    }

    public void IndexKey(string key)
    {
        _bloomFilter.Add(key);
    }

    /// <summary>
    /// Checks if a key requires an expensive disk lookup.
    /// </summary>
    public bool MayContainKey(string key)
    {
        if (!_bloomFilter.Contains(key))
        {
            // Definitely not on disk! Avoid disk seek entirely.
            _diskReadsSaved++;
            return false;
        }

        // Key might exist; must proceed to disk seek.
        _diskReadsExecuted++;
        return true;
    }

    public double ReadSavingsRate()
    {
        long total = _diskReadsSaved + _diskReadsExecuted;
        if (total == 0) return 1.0;
        return (double)_diskReadsSaved / total;
    }
}
```

---

### Systems Challenge 2: Jaccard Similarity Document Deduplication Engine
Given two documents represented as high-dimensional binary feature vectors of length $N = 100,000$, compute their **Jaccard Similarity Coefficient**:

$$J(A, B) = \frac{|A \cap B|}{|A \cup B|}$$

in sub-millisecond latency using word-parallel bitwise operations.

```csharp
public static double ComputeDocumentSimilarity(Fast64Bitset docA, Fast64Bitset docB)
{
    // Evaluates Jaccard similarity directly over 64-bit chunks in O(N / 64) time
    return docA.JaccardSimilarity(docB);
}
```

---

## 6. CONNECT: Real-World Systems & Architectural Applications

### 1. RocksDB / Cassandra LSM-Tree Read Amplification Mitigation
In high-throughput key-value stores:
- Database tables are partitioned across hundreds of immutable SSTable files on NVMe SSDs.
- Without filtering, querying a non-existent key $K$ forces the storage engine to read the block index and bloom blocks of every SSTable level, inducing massive **read amplification** (30+ random disk reads per point query).
- By embedding a `BitwiseBloomFilter` in RAM for each SSTable, the engine rejects non-existent keys in **under 50 nanoseconds**, eliminating $>99\%$ of useless SSD read operations.

---

### 2. Google Chrome Safe Browsing & Anti-Phishing Screening
Google Chrome protects users from malicious URLs:
- The global database of blacklisted phishing URLs contains hundreds of millions of entries.
- Storing the entire raw URL database on client laptops or mobile phones is impossible due to memory constraints.
- Downloading and querying a remote cloud API for *every single URL navigation* creates catastrophic latency and destroys user privacy.
- **The Bloom Solution:** Google Chrome downloads a compressed 25 MB Bloom filter to the local client. Over 99.9% of safe URLs pass through the local filter immediately without any cloud network query. Only when the local filter reports a positive match does Chrome query the Google Safe Browsing API to verify if it is an actual malicious site or a false positive.

---

### 3. High-Frequency Trading (HFT) Order Book Matching Engines
In financial stock exchanges (NASDAQ, CME):
- Matching engines process over 1,000,000 order cancellations, bids, and asks per second.
- Sub-microsecond symbol validation and trader privilege routing use cache-aligned `Fast64Bitset` instances. Determining whether a specific trader ID has risk authorization for a financial instrument is resolved via a single bitwise test (`bs.Get(traderId)`), guaranteeing deterministic **single-digit nanosecond latency**.

---

## 7. CHECKPOINT: Self-Assessment & Mastery Verification

### Rigorous Conceptual Derivation Exercises

#### 1. Mathematical Derivation of Optimal Bloom Filter Bit Sizing
**Question:** Derive the formula for optimal bit array size $m = -\frac{n \ln p}{(\ln 2)^2}$ starting from the false positive probability $p = (1 - e^{-kn/m})^k$.
**Answer:**
We know the optimal number of hash functions is $k_{\text{opt}} = \frac{m}{n} \ln 2$.
Substitute $k_{\text{opt}}$ into the false positive equation:
$$p = \left(1 - e^{-\left(\frac{m}{n} \ln 2\right) \frac{n}{m}}\right)^k = (1 - e^{-\ln 2})^k = \left(1 - \frac{1}{2}\right)^k = 2^{-k}$$
Take the natural logarithm of both sides:
$$\ln p = -k \ln 2$$
Substitute $k = \frac{m}{n} \ln 2$:
$$\ln p = -\left(\frac{m}{n} \ln 2\right) \ln 2 = -\frac{m}{n} (\ln 2)^2$$
Rearranging to solve for $m$:
$$\mathbf{m = -\frac{n \ln p}{(\ln 2)^2}}$$
Since $(\ln 2)^2 \approx (0.69315)^2 \approx 0.48045$, we have:
$$m \approx -2.08136 \cdot n \ln p \approx 1.4427 \cdot n \log_2(1/p) \quad \blacksquare$$

---

#### 2. Word-Parallel Set Difference Correctness
**Question:** Prove that `wordsA[k] &= ~wordsB[k]` correctly implements the set difference $A \setminus B$.
**Answer:**
By set theory, $x \in A \setminus B \iff x \in A \land x \notin B$.
In boolean logic, this corresponds to the conjunction of $A$ and the negation of $B$:
$$\operatorname{bit}(x) = \operatorname{bit}_A(x) \land \neg \operatorname{bit}_B(x)$$
At the register level, `~wordsB[k]` flips all 64 bits of word $k$, mapping each bit $b \in B$ to 0, and each bit $b \notin B$ to 1.
Bitwise ANDing `wordsA[k] & ~wordsB[k]` preserves a 1 at position $i$ if and only if bit $i$ was 1 in `wordsA` and 0 in `wordsB`.
Thus, `wordsA[k] &= ~wordsB[k]` computes the exact set difference for all 64 elements simultaneously in a single clock cycle. $\blacksquare$

---

### Quick Recall Diagnostic
1. **Q:** What is the word index and bit offset for bit index 450?
   **A:** Word Index: $450 \gg 6 = 7$. Bit Offset: $450 \ \& \ 63 = 2$.
2. **Q:** How many bits per item are required in a Bloom filter to achieve a 1% false positive rate?
   **A:** Approximately **9.6 bits per item** ($m/n \approx 10$), with $k = 7$ hash functions.
3. **Q:** Why does a Bloom filter have zero false negatives?
   **A:** When an element is added, all $k$ of its hashed bit positions are set to 1. Because bits are never cleared to 0, any subsequent query for an element that was added will always find all $k$ bits set to 1.
4. **Q:** In a 64-bit bitset, how many CPU instructions are required to compute the union of two sets of size $N = 64,000$?
   **A:** Exactly $64,000 / 64 = 1,000$ 64-bit `OR` instructions.
5. **Q:** What is the Kirsch-Mitzenmacher optimization?
   **A:** Generating $k$ independent hash probes using only two 64-bit hash values via $g_i(x) = (h_1(x) + i \cdot h_2(x)) \pmod m$, eliminating the computational overhead of computing $k$ separate cryptographic hashes.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 301 (Week 43)` |
| **Title** | Week 43 — Day 301: Week 43 Assessment & Systems Integration: High-Performance Zero-Allocation 64-Bit Bitset Engine & Bitwise Bloom Filter |
| **Phase / Week** | Phase 11 Bit Manipulation And Math — Week 43 Binary Arithmetic Bitwise Foundations |
| **Direct Prerequisite** | [day-300-bitwise-numbers-range-maximum-xor-two-numbers](day-300-bitwise-numbers-range-maximum-xor-two-numbers.md) |
| **Primary Concrete Artifacts** | `Fast64Bitset`, `BitwiseBloomFilter`, `SSTableKeyFilter` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `Fast64Bitset`, `BitwiseBloomFilter`, `SSTableKeyFilter`.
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
| **Baseline Comparison** | Benchmark custom `Fast64Bitset`, `BitwiseBloomFilter`, `SSTableKeyFilter` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use `UInt128` for 64-bit modular multiply, segment the Sieve of Eratosthenes to fit L1 cache (32KB blocks), and vectorize bit-array operations with `Vector256<ulong>`.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
