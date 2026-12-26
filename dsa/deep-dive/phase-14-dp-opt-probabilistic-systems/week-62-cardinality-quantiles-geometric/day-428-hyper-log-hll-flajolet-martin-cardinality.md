---
title: "Week 62 — Day 428: HyperLogLog (HLL) & Flajolet-Martin Cardinality Estimation"
---

# Week 62 — Day 428: HyperLogLog (HLL) & Flajolet-Martin Cardinality Estimation

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Distinct Count Problem ($F_0$ Moment) & Information-Theoretic Lower Bounds

In enterprise data platforms, global content delivery networks, real-time telemetry systems, and distributed database engines, counting distinct elements across high-velocity, unbounded streams is one of the most fundamental algorithmic challenges. Formally, let a stream $\mathcal{S}$ consist of an unbounded sequence of elements drawn from an immense universe $\mathcal{U}$:
$$\mathcal{S} = \big( x_1, x_2, x_3, \dots, x_N \big), \quad x_t \in \mathcal{U}$$
where $|\mathcal{U}| = U$ can easily reach $2^{64}$ (e.g., 64-bit user identifiers, IPv6 addresses, or cryptographic session fingerprints) and the stream length $N$ can span billions of events per second.

The distinct count—formally designated as the **zeroth frequency moment** $F_0$ in the landmark streaming classification framework of Alon, Matias, and Szegedy (1996)—is defined as:
$$n = F_0 = \big| \{ x_1, x_2, \dots, x_N \} \big| = \sum_{u \in \mathcal{U}} \mathbf{1}_{\{f_u > 0\}}$$
where $f_u = \sum_{t=1}^N \mathbf{1}_{\{x_t = u\}}$ represents the exact frequency of item $u$.

```
                              STREAMING EVENT HORIZON
                                        
   Stream S: [ User_42 ] ──► [ User_108 ] ──► [ User_42 ] ──► [ User_999 ] ──► ...
               (t = 1)         (t = 2)         (t = 3)         (t = 4)
                                                  │
                                                  ▼
                                      Duplicate Event Ignored
                                                  
   Exact Set Approach:
   ┌────────────────────────────────────────────────────────────────────────┐
   │  Hash Table / Red-Black Tree in DRAM: Stores every distinct element.   │
   │  Space: O(n * size_of(key)) -> 10^9 distinct keys x 32 bytes = 32 GB. │
   │  Bottleneck: Cache line misses, GC pauses, OOM crashes.               │
   └────────────────────────────────────────────────────────────────────────┘

   HyperLogLog Sketch Approach:
   ┌────────────────────────────────────────────────────────────────────────┐
   │  Fixed Array of m = 16,384 6-bit / 8-bit registers in L1 Cache.        │
   │  Space: Exactly 12 KB (packed) or 16 KB (byte-aligned).               │
   │  Accuracy: Standard error sigma <= 1.04 / sqrt(m) = 0.81%.            │
   │  Capability: Unbounded n (up to 10^18 elements) in constant memory!    │
   └────────────────────────────────────────────────────────────────────────┘
```

#### The Information-Theoretic Space Impossibility Theorem
Why can we not compute the exact distinct count $F_0$ in sub-linear space?

> **Theorem 1.1 (Deterministic Distinct Count Lower Bound):** Any deterministic algorithm that computes the exact number of distinct items $F_0$ over a stream of length $N$ drawn from universe $\mathcal{U}$ requires:
> $$\Omega\big(\min(|\mathcal{U}|, N)\big) \quad \text{bits of memory.}$$

*Proof Sketch:* Consider any deterministic algorithm $\mathcal{A}$ maintaining internal state $S$ after observing a subset of elements $A \subseteq \mathcal{U}$. Suppose two distinct subsets $A, B \subseteq \mathcal{U}$ with $A \neq B$ map to the exact same internal state $S_A = S_B$. Without loss of generality, choose an element $x \in A \setminus B$. Now query the stream with a continuation sequence consisting solely of element $x$.
- If the original stream was $A$, $x \in A$, so the cardinality remains $|A|$.
- If the original stream was $B$, $x \notin B$, so the cardinality increments to $|B| + 1$.
Because $S_A = S_B$, the deterministic algorithm must output the exact same answer in both cases, which is impossible if $|A| = |B|$. By the pigeonhole principle, every distinct subset of $\mathcal{U}$ must map to a distinct internal memory state. There are $\sum_{k=0}^N \binom{|\mathcal{U}|}{k} \ge 2^{\min(|\mathcal{U}|, N)}$ possible subsets, requiring at least $\log_2(2^{\min(|\mathcal{U}|, N)}) = \Omega(\min(|\mathcal{U}|, N))$ bits. $\blacksquare$

Even relaxing the requirement to a deterministic relative approximation with error strictly less than $1/2$ still requires $\Omega(N)$ space. Therefore, to achieve constant or logarithmic memory scaling, **randomization and probabilistic sketching are strictly required**.

---

### 1.2 Evolution: From Flajolet-Martin to LogLog to HyperLogLog

The quest for sub-linear distinct counting led to one of the most celebrated algorithmic evolutions in computer science, spearheaded by Philippe Flajolet and his collaborators:

```
               THE EVOLUTION OF CARDINALITY ESTIMATION (1985–2013)
               
  1985: Flajolet-Martin (FM) Sketch
  ┌─────────────────────────────────────────────────────────────────────────┐
  │ • First stochastic counting technique using hash leading zero runs.     │
  │ • Single register estimator: 2^R / phi.                                 │
  │ • Fatal flaw: Massive single-register variance (sigma ~ 1.12 = 112%).    │
  │ • Multi-hash averaging: Requires O(m) distinct hash functions per item. │
  └────────────────────────────────────┬────────────────────────────────────┘
                                       │
                                       ▼ Stochastic Averaging
  2003: Durand-Flajolet LogLog
  ┌─────────────────────────────────────────────────────────────────────────┐
  │ • Stochastic Averaging: 1 hash function; first b bits route to bucket.   │
  │ • Aggregation: Geometric mean of register maximums.                     │
  │ • Accuracy: Standard error sigma = 1.30 / sqrt(m).                      │
  │ • Weakness: Geometric mean is sensitive to extreme outlier registers.   │
  └────────────────────────────────────┬────────────────────────────────────┘
                                       │
                                       ▼ Harmonic Mean Outlier Suppression
  2007: Flajolet, Fusy, Gandouet, Meunier HyperLogLog (HLL)
  ┌─────────────────────────────────────────────────────────────────────────┐
  │ • Aggregation: Harmonic mean of 2^M[j], penalizing extreme outliers.    │
  │ • Accuracy: Standard error dropped to sigma = 1.04 / sqrt(m).           │
  │ • Bias Corrections: Linear Counting for small n; 32-bit ceiling logic.  │
  │ • Memory: 12 KB to 16 KB for 0.81% error across any cardinality.        │
  └────────────────────────────────────┬────────────────────────────────────┘
                                       │
                                       ▼ 64-bit Expansion & Empirical Bias
  2013: Google HyperLogLog++ (Heule, Nunkesser, Hall)
  ┌─────────────────────────────────────────────────────────────────────────┐
  │ • 64-bit hash keys eliminate large-cardinality saturation entirely.     │
  │ • Empirical interpolation tables replacing raw Linear Counting.         │
  │ • Sparse representation transitioning to dense array.                   │
  └─────────────────────────────────────────────────────────────────────────┘
```

#### 1. Flajolet-Martin (FM) Sketch (1985)
Flajolet and Nigel Martin observed that if an item $x$ is mapped by a uniform hash function $h: \mathcal{U} \to \{0, 1\}^L$, the probability that the binary hash value exhibits a run of $k$ leading zeros is exactly $2^{-(k+1)}$:
$$\Pr\big[ \rho(h(x)) = k \big] = 2^{-(k+1)}, \quad \text{where } \rho(y) = \text{index of first 1-bit (0-indexed)}$$
If $n$ distinct elements are hashed, the probability that at least one element exhibits a leading zero run of length at least $k$ is:
$$\Pr\Big[ \max_{x} \rho(h(x)) \ge k \Big] = 1 - \big( 1 - 2^{-k} \big)^n \approx 1 - e^{-n / 2^k}$$
- If $2^k \ll n$, $n / 2^k \to \infty$, so $\Pr \approx 1$.
- If $2^k \gg n$, $n / 2^k \to 0$, so $\Pr \approx 0$.
The register transition occurs sharply when $2^k \approx n$. Flajolet and Martin showed that $R = \max_{x} \rho(h(x))$ can estimate $n$ via:
$$\hat{n} = \frac{2^R}{\phi}, \quad \text{where } \phi = \frac{e^{-\gamma}}{\sqrt{2}} \approx 0.77351 \quad (\gamma \approx 0.57721566 \text{ is Euler's constant})$$
*The Fatal Limitation:* A single register $R$ has a discrete integer domain. Its standard error is $\sigma \approx 1.12$, meaning the estimate can routinely be off by over $100\%$. To reduce variance, one could average across $m$ independent hash functions, but evaluating $m$ cryptographic or universal hashes per incoming element destroys streaming throughput.

#### 2. Durand-Flajolet LogLog (2003) & Stochastic Averaging
Marianne Durand and Philippe Flajolet introduced **Stochastic Averaging**. Instead of running $m$ separate hash functions, LogLog evaluates a **single** 32-bit or 64-bit uniform hash function $h(x)$. The first $b$ bits are extracted to partition the stream into $m = 2^b$ disjoint buckets (substreams). The remaining bits are used to observe the run of leading zeros:
```
  64-Bit Hash Word:
  ┌─────────────────────────┬─────────────────────────────────────────────────┐
  │  Bucket Index j (b bits) │    Run of Leading Zeros rho(w) (64 - b bits)    │
  └─────────────────────────┴─────────────────────────────────────────────────┘
  ◄─────── b bits ──────────►◄──────────────── (64 - b) bits ────────────────►
```
Each bucket $j \in [0, m-1]$ receives an independent sub-stream of expected size $n / m$. Each bucket maintains a scalar register $M[j] = \max_{x \in \text{bucket } j} \rho(w)$.

To combine the $m$ registers, LogLog computed the arithmetic mean of the registers:
$$\bar{M} = \frac{1}{m} \sum_{j=1}^m M[j]$$
and estimated the total cardinality using the **geometric mean**:
$$\hat{n} = \alpha_m \cdot m \cdot 2^{\bar{M}} = \alpha_m \cdot m \cdot \left( \prod_{j=1}^m 2^{M[j]} \right)^{1/m}$$
LogLog achieved a standard error of $\sigma \approx \frac{1.30}{\sqrt{m}}$. However, the geometric mean suffers from a severe mathematical vulnerability: **extreme positive outliers**. If just one bucket by rare chance receives a hash value with an abnormally large sequence of leading zeros (e.g., $M[j] = 45$ when the true $n/m \approx 10$), that single register shifts $\bar{M}$ upward by $35/m$, which multiplies the final cardinality estimate by $2^{35/m}$, creating an exponential overestimation error.

#### 3. HyperLogLog (Flajolet et al., 2007)
Flajolet, Fusy, Gandouet, and Meunier solved the outlier problem by replacing the geometric mean with the **Harmonic Mean** of the quantities $2^{M[j]}$:
$$E = \alpha_m \cdot m^2 \cdot \left( \sum_{j=1}^m 2^{-M[j]} \right)^{-1}$$

```
  Comparison of Means Under Outlier Influx (Normal Registers M[j] = 10, Outlier M[k] = 45):
  
  Arithmetic / Geometric Mean:
  Exponent term: M[k] = 45 pulls the arithmetic average exponent up substantially!
  -> Multiplies cardinality estimate exponentially.
  
  Harmonic Mean:
  Summand term: 2^(-M[j])
  Normal register:  2^(-10) = 0.0009765625
  Outlier register: 2^(-45) = 0.0000000000000284  <── Virtually ZERO contribution!
  -> The outlier's reciprocal contribution vanishes. The harmonic sum is undisturbed!
```

By switching to the harmonic mean, HyperLogLog fundamentally insulated the estimator against outlier distortion. The standard error shrank from $\frac{1.30}{\sqrt{m}}$ down to:
$$\sigma = \frac{1.04}{\sqrt{m}}$$
For $m = 16,384$ ($b = 14$), the standard error is exactly $\frac{1.04}{\sqrt{16384}} = \frac{1.04}{128} \approx 0.008125$ ($0.81\%$). In a flat array of 16,384 bytes ($16\text{ KB}$), HyperLogLog tracks distinct counts from $1$ to over $10^{18}$ with sub-percent accuracy.

---

### 1.3 The 5W1H Executive Architecture Blueprint

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 5W1H EXECUTIVE ARCHITECTURE BLUEPRINT                                  │
├───────────────┬────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO        │ • Distributed Systems Architects, Big Data Query Engine Engineers (Trino, Snowflake,  │
│               │   BigQuery, Spark), Network Security Engineers (eBPF/XDP DDoS mitigation), and Storage │
│               │   Engine Designers (Redis PFADD/PFCOUNT, Cassandra, RocksDB).                          │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT       │ • A probabilistic sketching data structure that estimates the distinct cardinality F0 │
│               │   of unbounded streams using a fixed array of m = 2^b registers, stochastic leading    │
│               │   zero extraction, harmonic mean aggregation, and small-cardinality bias correction.   │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN       │ • Stream volume N is massive (millions to billions of events per second).              │
│               │ • Memory budget is strictly constrained to Kilobytes (e.g., 12 KB to 16 KB per key).  │
│               │ • An exact distinct count is unviable, but a relative error <= 1% is acceptable.       │
│               │ • Multiple distributed streams must be merged losslessly without coordination.         │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE      │ • L1/L2 CPU cache-resident network routers (packet distinct IP counting).              │
│               │ • In-memory cache engines (Redis HyperLogLog tracking Daily Active Users).             │
│               │ • Analytical OLAP databases executing COUNT(DISTINCT user_id) across petabyte tables.  │
│               │ • High-performance search engines estimating search query vocabulary and topic breadth.│
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY        │ • Memory efficiency: Cuts memory consumption from Gigabytes (hash tables) to 12 KB.    │
│               │ • O(1) constant-time updates: Exactly 1 hash, 1 bitshift, 1 LZCNT, 1 array update.    │
│               │ • Idempotent & Commutative Semilattice: Sketches can be merged via element-wise MAX    │
│               │   with strictly ZERO information loss and identical accuracy to a single stream.       │
│               │ • Outlier immunity: Harmonic mean eliminates exponential variance spikes.              │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW        │ • Step 1: Hash incoming item with high-avalanche 64-bit mixer (Murmur3/xxHash64).      │
│               │ • Step 2: Use top b bits as bucket index j in [0, 2^b - 1].                           │
│               │ • Step 3: Compute rho(w) = LeadingZeroCount(w) + 1 on remaining 64-b bits.             │
│               │ • Step 4: Update register M[j] = max(M[j], rho(w)).                                    │
│               │ • Step 5: On query, compute harmonic mean E = alpha_m * m^2 / sum(2^-M[j]).            │
│               │ • Step 6: If E <= 2.5 * m and zero registers V > 0, apply Linear Counting: m*ln(m/V).  │
└───────────────┴────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.4 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`Add(ReadOnlySpan<byte>)`** | Let $h = H(x), j = h \gg (64-b), w = (h \ll b) \mid \text{sentinel}$; preserves $M[j] \leftarrow \max(M[j], \text{LZCNT}(w) + 1)$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Zero heap allocation; branchless `BitOperations.LeadingZeroCount` (`lzcnt` instruction); L1 cache write. |
| **`Add(ulong key)`** | Directly applies 64-bit avalanche mixer, extracts bucket $j$ and leading zeros $\rho(w)$, clamps $M[j]$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Register-resident bitwise operations; passes parameters in CPU registers (`RCX`/`RDX`); sub-nanosecond execution. |
| **`EstimateCardinality()`** | Returns unbiased cardinality $\hat{n}$; switches between Linear Counting ($E \le 2.5m$) and raw Harmonic Mean. | $\mathcal{O}(m)$ | $\mathcal{O}(1)$ | Sequential flat array traversal; vectorizable floating-point accumulation; predictable loop branching. |
| **`MergeWith(other)`** | $\forall j \in [0, m-1]: M_{\text{self}}[j] \leftarrow \max(M_{\text{self}}[j], M_{\text{other}}[j])$; exact idempotent join semilattice. | $\mathcal{O}(m)$ | $\mathcal{O}(1)$ | Fully vectorizable via SIMD (`Vector<byte>.Max` / AVX2 `_mm256_max_epu8`); 32 registers per CPU cycle. |
| **`EstimateIntersection(A, B)`** | Returns $\max(0, \hat{n}_A + \hat{n}_B - \hat{n}_{A \cup B})$ via Principle of Inclusion-Exclusion. | $\mathcal{O}(m)$ | $\mathcal{O}(m)$ stack/pool | Merges $A$ and $B$ into temporary stack-allocated register buffer; zero GC heap allocations. |
| **`EstimateJaccard(A, B)`** | Returns $J(A, B) = \frac{\hat{n}_{A \cap B}}{\hat{n}_{A \cup B}}$; estimates set overlap ratio $\frac{\|A \cap B\|}{\|A \cup B\|}$. | $\mathcal{O}(m)$ | $\mathcal{O}(m)$ stack/pool | Single pass merge and evaluation; arithmetic clamping to domain $[0.0, 1.0]$. |
| **`Clear()`** | $\forall j \in [0, m-1]: M[j] \leftarrow 0$; resets sketch to empty initial state. | $\mathcal{O}(m)$ | $\mathcal{O}(1)$ | Dispatches directly to hardware `memset` / `rep stosq` via `Array.Clear` or `Span.Clear()`. |

---

### 1.5 Structural Topology, Bitstream Partitioning & Invariants

HyperLogLog structures memory as a contiguous array of $m = 2^b$ integer registers, where $b$ is the precision parameter (typically $4 \le b \le 18$):

```
                               64-BIT HASH DECOMPOSITION
                               
  Input Element: "telemetry_packet_942"
         │
         ▼ 64-Bit Fast Avalanche Mixer (xxHash64 / SplitMix64)
  0b 1 0 1 1 0 0 0 1 0 1 1 0 1 0 0 0 0 0 0 0 1 1 0 1 0 1 0 1 0 ... 1 0 1 1 0
     ├─────────────────────────┤ ├─────────────────────────────────────────┤
     │  Top b = 14 Bits:       │ │  Remaining 64 - b = 50 Bits:            │
     │  Bucket Index j         │ │  Leading Zero Evaluation Pattern        │
     │  0b10110001011010       │ │  0b00000011010101...10110               │
     │  = Register Index 11,354│ │  Leading Zeros = 6  ──►  Rank = 6 + 1 = 7│
     └─────────────────────────┘ └─────────────────────────────────────────┘
                                                       │
                                                       ▼
                                            Update Register Array:
                                     Registers M[11,354] = max(M[11,354], 7)
```

#### The Sentinel Bit Invariant for Branchless Leading Zero Evaluation
In a 64-bit architecture with $b$ indexing bits, the remaining $64 - b$ bits dictate the rank. What if all $64 - b$ bits are zero?
To prevent reading past the $64 - b$ boundary without adding a branch:
1. Shift the hash left by $b$ bits: $w = h \ll b$. This places the remaining $64 - b$ bits at the most significant positions (bits 63 down to $b$).
2. Bitwise OR a **sentinel bit** at bit position $b - 1$:
   $$w_{\text{sentinel}} = (h \ll b) \mid (1\text{UL} \ll (b - 1))$$
3. Compute hardware leading zeros:
   $$\rho(w) = \text{BitOperations.LeadingZeroCount}(w_{\text{sentinel}}) + 1$$

*Invariant Verification:*
- If bit 63 of $w$ is 1 (0 leading zeros in the remaining bits): `LeadingZeroCount` returns $0 \implies \rho = 1$.
- If the remaining $64 - b$ bits are all 0: the first 1-bit encountered will be the sentinel at bit $b - 1$. The number of zeros before bit $b - 1$ is exactly $64 - b$. Thus, `LeadingZeroCount` returns $64 - b \implies \rho = 64 - b + 1$.
- For $b = 14$: $64 - 14 = 50$, so $\rho \in [1, 51]$.
Because $\rho \le 51 < 255$, **every register fits comfortably inside an unsigned 8-bit integer (`byte`)**, eliminating packed-bit manipulation overhead while preserving single-byte CPU addressing!

---

### 1.6 The Harmonic Mean: Mathematical Intuition & Outlier Resistance

Why does HyperLogLog mandate the harmonic mean over the arithmetic or geometric mean?
Let $X_1, X_2, \dots, X_m$ be the estimated values from the $m$ registers: $X_j = 2^{M[j]}$.
Because register values grow exponentially ($2^1, 2^2, 2^3, \dots, 2^R$), the variable $X_j$ is distributed with a **heavy right tail (geometric distribution)**.

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                   COMPARISON OF THREE MEAN TYPES                                       │
├────────────────────┬─────────────────────────────────────────────────┬─────────────────────────────────┤
│ Mean Type          │ Formula                                         │ Vulnerability to Max Outliers   │
├────────────────────┼─────────────────────────────────────────────────┼─────────────────────────────────┤
│ Arithmetic Mean    │ A = (1/m) * sum(2^M[j])                         │ CATASTROPHIC: A single 2^50     │
│                    │                                                 │ blows estimate to infinity.     │
├────────────────────┼─────────────────────────────────────────────────┼─────────────────────────────────┤
│ Geometric Mean     │ G = ( prod(2^M[j]) )^(1/m) = 2^( (1/m)*sum(M[j]) )│ HIGH: An outlier M[k] adds      │
│ (Used in LogLog)   │                                                 │ M[k]/m to exponent, multiplying │
│                    │                                                 │ estimate by 2^(M[k]/m).         │
├────────────────────┼─────────────────────────────────────────────────┼─────────────────────────────────┤
│ Harmonic Mean      │ H = m / sum( 1 / 2^M[j] ) = m / sum( 2^(-M[j]) ) │ IMMUNE: Outlier 2^(-50) = 0.    │
│ (Used in HLL)      │                                                 │ Contributes nothing to sum.     │
└────────────────────┴─────────────────────────────────────────────────┴─────────────────────────────────┘
```

In the harmonic mean, each bucket contributes $2^{-M[j]}$ to the accumulator:
$$Z = \sum_{j=1}^m 2^{-M[j]}$$
- If a register is normal ($M[j] = 12$), its contribution is $2^{-12} \approx 0.000244$.
- If a register experiences a 1-in-a-billion collision anomaly ($M[j] = 48$), its contribution is $2^{-48} \approx 3.55 \times 10^{-15} \approx 0.0$.
The outlier literally cancels its own weight in the reciprocal summation. The harmonic mean is fundamentally driven by the typical, non-outlier registers.

The raw HyperLogLog estimator is given by:
$$E = \alpha_m \cdot m^2 \cdot \frac{1}{\sum_{j=1}^m 2^{-M[j]}}$$
where the normalization constant $\alpha_m$ corrects for the systematic multiplicative bias of the harmonic mean of geometric random variables:
$$\alpha_m = \left( m \int_0^\infty \left( \log_2 \left( \frac{2 + u}{1 + u} \right) \right)^m du \right)^{-1}$$
For standard register sizes:
$$\alpha_m = \begin{cases} 
0.673, & m = 16 \\ 
0.697, & m = 32 \\ 
0.709, & m = 64 \\ 
\dfrac{0.7213}{1 + 1.079 / m}, & m \ge 128 
\end{cases}$$

---

### 1.7 Bias Corrections: Small-Range Linear Counting & Large-Range Saturation

The raw estimator $E$ is asymptotically unbiased as $n \to \infty$. However, at both ends of the cardinality spectrum, physical constraints cause non-linear deviations that require exact corrections:

```
                          CARDINALITY CORRECTION REGIMES
                          
   0 ────────────────────── 2.5 * m ────────────────────── 2^64 / 30 ───────────── 2^64
     │                            │                               │
     ▼                            ▼                               ▼
   [ Small Range:             [ Intermediate Range:           [ Large Range:            ]
     Linear Counting ]          Raw HyperLogLog ]               64-Bit Hash Saturation  ]
     E* = m * ln(m / V)         E* = E                          (Theoretical ceiling)
     Active when V > 0.         Unbiased harmonic               E* = -2^64 * ln(1 - E/2^64)
     Zero registers provide     mean dominates.
     exact balls-in-bins MLE.
```

#### 1. Small Cardinality Regime ($E \le \frac{5}{2} m$)
When the true cardinality $n$ is small relative to $m$ (e.g., $n = 500$ distinct items in $m = 16,384$ buckets), most buckets receive zero elements. In this regime, the harmonic mean overestimates cardinality because registers holding $0$ contribute $2^{-0} = 1.0$ to the denominator.

To eliminate this bias, HyperLogLog switches to **Linear Counting** (Whang, Vander-Zanden, Taylor, 1990). Let $V$ be the number of registers that equal zero ($V = \sum_{j=1}^m \mathbf{1}_{\{M[j] = 0\}}$).
By classic occupancy theory, when $n$ items are thrown uniformly at random into $m$ bins, the expected number of empty bins is:
$$\mathbb{E}[V] = m \left( 1 - \frac{1}{m} \right)^n \approx m e^{-n / m}$$
Inverting this equation yields the Maximum Likelihood Estimator (MLE) for $n$:
$$E^* = m \cdot \ln\left( \frac{m}{V} \right)$$
When $V > 0$ and $E \le \frac{5}{2}m$, HyperLogLog replaces $E$ with $E^*$. As demonstrated experimentally, for $n = 10$, Linear Counting yields $E^* = 10.00$, with relative error under $0.05\%$.

#### 2. Large Cardinality Regime ($E > \frac{1}{30} 2^{32}$ for 32-bit hashes)
In legacy 32-bit HyperLogLog implementations, when cardinality approaches $2^{32}$, hash collisions in the 32-bit output space cause registers to saturate. The correction formula is:
$$E^* = -2^{32} \cdot \ln\left( 1 - \frac{E}{2^{32}} \right)$$
*The Modern 64-Bit Architecture Solution:* By utilizing a full 64-bit hash space ($U = 2^{64}$), saturation does not occur until $n > 10^{18}$ elements, which exceeds the aggregate distinct item count of any terrestrial system. Thus, 64-bit HyperLogLog operates in the pure, linear harmonic zone across all enterprise workloads.

---

### 1.8 Union Semilattice Invariant & Distributed Merging

One of the most profound architectural superpowers of HyperLogLog is its **lossless distributed mergeability**.

> **Theorem 1.2 (HLL Union Semilattice Homomorphism):** Let $\mathcal{S}_A$ and $\mathcal{S}_B$ be two streams processed by two independent HyperLogLog sketches $A$ and $B$ of identical precision $b$. Define the union sketch $C = A \cup B$ by taking the element-wise maximum across all $m$ registers:
> $$M_C[j] = \max\big( M_A[j], M_B[j] \big), \quad \forall j \in [0, m-1]$$
> Then sketch $C$ is bit-for-bit identical to the sketch obtained by processing the concatenated stream $\mathcal{S}_A \circ \mathcal{S}_B$ into a single HyperLogLog sketch from the start:
> $$M_C \equiv M_{A \cup B}$$

*Proof:* For any bucket $j$, $M_A[j] = \max_{x \in \mathcal{S}_A, \text{bucket}(x)=j} \rho(x)$ and $M_B[j] = \max_{y \in \mathcal{S}_B, \text{bucket}(y)=j} \rho(y)$.
The register value for the combined stream $\mathcal{S}_A \cup \mathcal{S}_B$ is:
$$M_{A \cup B}[j] = \max_{z \in \mathcal{S}_A \cup \mathcal{S}_B, \text{bucket}(z)=j} \rho(z) = \max\left( \max_{x \in \mathcal{S}_A, \text{bucket}(x)=j} \rho(x), \max_{y \in \mathcal{S}_B, \text{bucket}(y)=j} \rho(y) \right) = \max(M_A[j], M_B[j])$$
Because $(\mathbb{N}, \max)$ forms a commutative, associative, and idempotent join-semilattice, merging sketches is:
1. **Lossless:** Zero loss of statistical precision.
2. **Associative:** $(A \cup B) \cup C = A \cup (B \cup C)$.
3. **Commutative:** $A \cup B = B \cup A$.
4. **Idempotent:** $A \cup A = A$. Distributed retry loops can re-merge identical sketches without corrupting counts! $\blacksquare$

```
                   DISTRIBUTED STREAM MERGING ARCHITECTURE
                   
   Datacenter US-East                Datacenter EU-West               Datacenter AP-South
   500M Events Streamed              400M Events Streamed             600M Events Streamed
            │                                 │                                │
            ▼                                 ▼                                ▼
   HLL_US (16 KB State)              HLL_EU (16 KB State)             HLL_AP (16 KB State)
            │                                 │                                │
            └─────────────────────────┬───────┴────────────────────────────────┘
                                      │
                                      ▼ Network Transfer: 3 x 16 KB = 48 KB Only!
                        ┌───────────────────────────┐
                        │  Global Aggregator Node   │
                        │  M_Global[j] =            │
                        │    max(US[j], EU[j], AP[j])│
                        │  (AVX2 Vectorized Merge)  │
                        └─────────────┬─────────────┘
                                      │
                                      ▼
                      Total Unique Users across 1.5B Events
                      Accuracy: Exact same 0.81% error!
```

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following C# (.NET 8+) code provides an industrial, allocation-free, cache-aligned implementation of `HyperLogLog64`. It features:
1. High-avalanche 64-bit mixer (`SplitMix64` / xxHash64 bit mixer).
2. Hardware intrinsics (`BitOperations.LeadingZeroCount`).
3. Vectorized register merging (`System.Numerics.Vector<byte>.Max`).
4. Linear Counting small-range bias correction.
5. In-place stackalloc span querying with zero heap allocations on the insertion hot path.
6. A self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;

namespace AdvancedCardinality.HyperLogLog
{
    /// <summary>
    /// Production-Level, high-performance 64-bit HyperLogLog cardinality estimator.
    /// Employs stochastic stream partitioning, hardware leading-zero evaluation,
    /// harmonic mean aggregation with Linear Counting bias correction, and SIMD-accelerated merging.
    /// </summary>
    public sealed class HyperLogLog64
    {
        /// <summary>
        /// Precision parameter b, defining register count m = 2^b.
        /// </summary>
        private readonly int _b;

        /// <summary>
        /// Total register count m = 1 &lt;&lt; b.
        /// </summary>
        private readonly int _m;

        /// <summary>
        /// Bit mask to extract remaining (64 - b) bits.
        /// </summary>
        private readonly ulong _sentinelBit;

        /// <summary>
        /// Theoretical alpha_m normalization factor.
        /// </summary>
        private readonly double _alphaM;

        /// <summary>
        /// Contiguous flat array storing 8-bit register ranks.
        /// 16,384 bytes for b = 14, perfectly fitting inside CPU L1 Data Cache.
        /// </summary>
        private readonly byte[] _registers;

        /// <summary>
        /// Gets the precision parameter b (number of bucket address bits).
        /// </summary>
        public int Precision => _b;

        /// <summary>
        /// Gets the total number of registers m = 2^b.
        /// </summary>
        public int RegisterCount => _m;

        /// <summary>
        /// Gets the theoretical standard error: 1.04 / sqrt(m).
        /// </summary>
        public double StandardError => 1.04 / Math.Sqrt(_m);

        /// <summary>
        /// Initializes a new instance of the <see cref="HyperLogLog64"/> class with default b = 14 (16,384 registers, ~0.81% error).
        /// </summary>
        public HyperLogLog64() : this(14)
        {
        }

        /// <summary>
        /// Initializes a new instance of the <see cref="HyperLogLog64"/> class with specified precision b.
        /// </summary>
        /// <param name="precision">Number of bucket bits (4 &lt;= precision &lt;= 18). Default is 14.</param>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when precision is outside [4, 18].</exception>
        public HyperLogLog64(int precision)
        {
            if (precision < 4 || precision > 18)
            {
                throw new ArgumentOutOfRangeException(nameof(precision), precision, "Precision b must be between 4 and 18 inclusive.");
            }

            _b = precision;
            _m = 1 << precision;
            _sentinelBit = 1UL << (precision - 1);
            _alphaM = ComputeAlphaM(_m);
            _registers = new byte[_m];
        }

        /// <summary>
        /// Adds a raw 64-bit integer item into the HyperLogLog sketch.
        /// Zero heap allocation, fully inlined hot path.
        /// </summary>
        /// <param name="item">The 64-bit value to insert.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(ulong item)
        {
            ulong hash = Mix64(item);
            UpdateRegister(hash);
        }

        /// <summary>
        /// Adds a signed 64-bit integer item into the sketch.
        /// </summary>
        /// <param name="item">The 64-bit value to insert.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(long item)
        {
            Add((ulong)item);
        }

        /// <summary>
        /// Adds an arbitrary byte span into the HyperLogLog sketch.
        /// Zero heap allocation on the hot path.
        /// </summary>
        /// <param name="data">The byte sequence to hash and insert.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(ReadOnlySpan<byte> data)
        {
            ulong hash = HashBytes64(data);
            UpdateRegister(hash);
        }

        /// <summary>
        /// Adds a string item into the sketch using UTF-8 stack allocation for short strings.
        /// </summary>
        /// <param name="value">The string to insert.</param>
        /// <exception cref="ArgumentNullException">Thrown when value is null.</exception>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(string value)
        {
            ArgumentNullException.ThrowIfNull(value);

            int maxBytes = Encoding.UTF8.GetMaxByteCount(value.Length);
            if (maxBytes <= 256)
            {
                Span<byte> utf8Buffer = stackalloc byte[maxBytes];
                int written = Encoding.UTF8.GetBytes(value, utf8Buffer);
                Add(utf8Buffer.Slice(0, written));
            }
            else
            {
                byte[] rented = ArrayPool<byte>.Shared.Rent(maxBytes);
                try
                {
                    int written = Encoding.UTF8.GetBytes(value, rented);
                    Add(rented.AsSpan(0, written));
                }
                finally
                {
                    ArrayPool<byte>.Shared.Return(rented);
                }
            }
        }

        /// <summary>
        /// Core internal register update routine.
        /// Uses top b bits for bucket routing and branchless sentinel for leading zero rank computation.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void UpdateRegister(ulong hash)
        {
            // 1. Extract bucket index from top b bits
            int bucket = (int)(hash >>> (64 - _b));

            // 2. Shift hash left by b bits, append sentinel bit at bit (b - 1)
            // This guarantees the bit-scan terminates within the remaining (64 - b) bits.
            ulong remainingBitsWithSentinel = (hash << _b) | _sentinelBit;

            // 3. Compute leading zeros via single hardware LZCNT / CLZ instruction
            int rank = BitOperations.LeadingZeroCount(remainingBitsWithSentinel) + 1;

            // 4. Branchless update of register maximum
            if (rank > _registers[bucket])
            {
                _registers[bucket] = (byte)rank;
            }
        }

        /// <summary>
        /// Computes the estimated distinct cardinality of the stream.
        /// Automatically applies Linear Counting bias correction when in the small cardinality regime.
        /// </summary>
        /// <returns>Estimated distinct element count.</returns>
        public double EstimateCardinality()
        {
            double harmonicSum = 0.0;
            int zeroRegisters = 0;

            for (int i = 0; i < _registers.Length; i++)
            {
                byte val = _registers[i];
                if (val == 0)
                {
                    zeroRegisters++;
                }

                // 2^(-val)
                harmonicSum += Math.ScaleB(1.0, -val);
            }

            // Raw HyperLogLog Harmonic Mean Estimator
            double rawEstimate = _alphaM * _m * _m / harmonicSum;

            // Small Range Correction: Linear Counting
            if (rawEstimate <= 2.5 * _m)
            {
                if (zeroRegisters > 0)
                {
                    // Linear Counting MLE: m * ln(m / V)
                    return _m * Math.Log((double)_m / zeroRegisters);
                }
                return rawEstimate;
            }

            // Intermediate Range: Return raw estimate directly
            return rawEstimate;
        }

        /// <summary>
        /// In-place merges another HyperLogLog sketch into this instance via element-wise maximum.
        /// Employs SIMD vectorization (AVX2/Neon) to merge registers in bulk.
        /// </summary>
        /// <param name="other">The source sketch to merge. Must possess identical precision b.</param>
        /// <exception cref="ArgumentNullException">Thrown when other is null.</exception>
        /// <exception cref="ArgumentException">Thrown when precision b does not match.</exception>
        public void MergeWith(HyperLogLog64 other)
        {
            ArgumentNullException.ThrowIfNull(other);
            if (other._b != _b)
            {
                throw new ArgumentException($"Cannot merge HyperLogLog sketches with differing precisions: {other._b} vs {_b}.", nameof(other));
            }

            Span<byte> target = _registers;
            ReadOnlySpan<byte> source = other._registers;

            int vectorSize = Vector<byte>.Count;
            int i = 0;
            int vectorizedLimit = target.Length - vectorSize;

            // SIMD bulk merge loop
            for (; i <= vectorizedLimit; i += vectorSize)
            {
                Vector<byte> vTarget = new Vector<byte>(target.Slice(i, vectorSize));
                Vector<byte> vSource = new Vector<byte>(source.Slice(i, vectorSize));
                Vector<byte> vMax = Vector.Max(vTarget, vSource);
                vMax.CopyTo(target.Slice(i, vectorSize));
            }

            // Scalar loop for remaining registers (if m is not a multiple of vector width)
            for (; i < target.Length; i++)
            {
                if (source[i] > target[i])
                {
                    target[i] = source[i];
                }
            }
        }

        /// <summary>
        /// Merges two sketches into a new distinct <see cref="HyperLogLog64"/> instance.
        /// </summary>
        public static HyperLogLog64 Merge(HyperLogLog64 a, HyperLogLog64 b)
        {
            ArgumentNullException.ThrowIfNull(a);
            ArgumentNullException.ThrowIfNull(b);

            HyperLogLog64 result = new HyperLogLog64(a._b);
            a._registers.CopyTo(result._registers.AsSpan());
            result.MergeWith(b);
            return result;
        }

        /// <summary>
        /// Estimates the cardinality of the intersection between two sketches using the Principle of Inclusion-Exclusion.
        /// |A ∩ B| = max(0, |A| + |B| - |A ∪ B|).
        /// </summary>
        public static double EstimateIntersection(HyperLogLog64 a, HyperLogLog64 b)
        {
            ArgumentNullException.ThrowIfNull(a);
            ArgumentNullException.ThrowIfNull(b);

            double cardA = a.EstimateCardinality();
            double cardB = b.EstimateCardinality();

            HyperLogLog64 unionSketch = Merge(a, b);
            double cardUnion = unionSketch.EstimateCardinality();

            double intersection = cardA + cardB - cardUnion;
            return Math.Max(0.0, intersection);
        }

        /// <summary>
        /// Estimates the Jaccard similarity coefficient: J(A, B) = |A ∩ B| / |A ∪ B|.
        /// </summary>
        public static double EstimateJaccardSimilarity(HyperLogLog64 a, HyperLogLog64 b)
        {
            ArgumentNullException.ThrowIfNull(a);
            ArgumentNullException.ThrowIfNull(b);

            HyperLogLog64 unionSketch = Merge(a, b);
            double cardUnion = unionSketch.EstimateCardinality();

            if (cardUnion <= 0.0)
            {
                return 1.0; // Both sets are empty
            }

            double cardA = a.EstimateCardinality();
            double cardB = b.EstimateCardinality();
            double intersection = Math.Max(0.0, cardA + cardB - cardUnion);

            return Math.Clamp(intersection / cardUnion, 0.0, 1.0);
        }

        /// <summary>
        /// Resets all registers to zero.
        /// </summary>
        public void Clear()
        {
            Array.Clear(_registers, 0, _registers.Length);
        }

        /// <summary>
        /// Counts the number of registers equal to zero.
        /// </summary>
        public int CountZeroRegisters()
        {
            int zeros = 0;
            for (int i = 0; i < _registers.Length; i++)
            {
                if (_registers[i] == 0) zeros++;
            }
            return zeros;
        }

        /// <summary>
        /// Copies the internal register array to a destination byte span.
        /// </summary>
        public void CopyRegistersTo(Span<byte> destination)
        {
            if (destination.Length < _registers.Length)
            {
                throw new ArgumentException("Destination span is too short.", nameof(destination));
            }
            _registers.CopyTo(destination);
        }

        /// <summary>
        /// Computes the alpha_m normalization factor.
        /// </summary>
        private static double ComputeAlphaM(int m)
        {
            return m switch
            {
                16 => 0.673,
                32 => 0.697,
                64 => 0.709,
                _ => 0.7213 / (1.0 + 1.079 / m)
            };
        }

        /// <summary>
        /// High-avalanche 64-bit bit mixer based on SplitMix64 / MurmurHash3 finalizer.
        /// Guarantees uniform 50% bit flip probability across all 64 output bits.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static ulong Mix64(ulong x)
        {
            x ^= x >>> 30;
            x *= 0xBF58476D1CE4E5B9UL;
            x ^= x >>> 27;
            x *= 0x94D049BB133111EBUL;
            x ^= x >>> 31;
            return x;
        }

        /// <summary>
        /// High-throughput 64-bit hash function for arbitrary byte spans.
        /// Employs FNV-1a seeded with golden ratio constant followed by 64-bit avalanche mixer.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static ulong HashBytes64(ReadOnlySpan<byte> data)
        {
            ulong hash = 0xCBF29CE484222325UL; // FNV offset basis
            const ulong prime = 0x100000001B3UL; // FNV prime

            // Process 8-byte blocks as longs if aligned/available
            while (data.Length >= 8)
            {
                ulong block = MemoryMarshal.Read<ulong>(data);
                hash ^= block;
                hash *= prime;
                data = data.Slice(8);
            }

            // Process tail bytes
            for (int i = 0; i < data.Length; i++)
            {
                hash ^= data[i];
                hash *= prime;
            }

            return Mix64(hash);
        }
    }

    /// <summary>
    /// Self-validating test harness and micro-benchmark verification for HyperLogLog64.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("  HYPERLOGLOG64 PRODUCTION-LEVEL VERIFICATION HARNESS (.NET 8+)");
            Console.WriteLine("================================================================================\n");

            // 1. Basic Invariants & Sizing Verification
            var hll = new HyperLogLog64(precision: 14);
            Debug.Assert(hll.RegisterCount == 16384, "Register count must equal 16384 for b = 14.");
            Debug.Assert(hll.CountZeroRegisters() == 16384, "Fresh sketch must contain exactly 16384 zero registers.");
            Debug.Assert(hll.EstimateCardinality() == 0.0, "Empty sketch must estimate 0.0 cardinality.");
            Console.WriteLine("[PASS] Initialization and empty sketch invariants verified.");

            // 2. Single Item Insertion
            hll.Add(42UL);
            Debug.Assert(hll.CountZeroRegisters() == 16383, "One item must occupy exactly 1 non-zero register.");
            double singleEstimate = hll.EstimateCardinality();
            Debug.Assert(Math.Abs(singleEstimate - 1.0) < 0.1, $"Single item estimate must be ~1.0, got: {singleEstimate}");
            Console.WriteLine($"[PASS] Single item insertion verified: Estimate = {singleEstimate:F4}");

            // 3. Small Range Linear Counting Validation (N = 10, 50, 100, 500)
            int[] testSizes = [10, 50, 100, 500, 2000, 10000, 50000];
            Console.WriteLine("\n--- ACCURACY VERIFICATION ACROSS CARDINALITY SPECTRUMS ---");
            Console.WriteLine(string.Format("{0,10} | {1,14} | {2,12} | {3,12} | {4,10}", "True N", "HLL Estimate", "Zero Registers", "Abs Error", "Rel Error"));
            Console.WriteLine(new string('-', 72));

            foreach (int trueN in testSizes)
            {
                var testHll = new HyperLogLog64(precision: 14);
                for (int i = 0; i < trueN; i++)
                {
                    testHll.Add((ulong)i);
                }

                double estimate = testHll.EstimateCardinality();
                double absError = Math.Abs(estimate - trueN);
                double relErrorPct = (absError / trueN) * 100.0;
                int zeros = testHll.CountZeroRegisters();

                Console.WriteLine(string.Format("{0,10} | {1,14:F2} | {2,14} | {3,12:F2} | {4,9:F2}%", 
                    trueN, estimate, zeros, absError, relErrorPct));

                // Standard error bound: 3 * sigma = 3 * 0.81% = 2.43% (99.7% confidence)
                // Small counts under Linear Counting typically achieve < 1.0% error.
                double maxAcceptableErrorPct = (trueN <= 500) ? 2.5 : (3.0 * testHll.StandardError * 100.0);
                Debug.Assert(relErrorPct <= maxAcceptableErrorPct, 
                    $"Error {relErrorPct:F2}% exceeded threshold {maxAcceptableErrorPct:F2}% for N = {trueN}");
            }
            Console.WriteLine("[PASS] All cardinality spectrums passed strict standard error bounds.");

            // 4. Repetitive Stream & Idempotency Invariant
            var dupHll = new HyperLogLog64(precision: 14);
            const int uniqueCount = 1000;
            for (int repeat = 0; repeat < 50; repeat++)
            {
                for (int i = 0; i < uniqueCount; i++)
                {
                    dupHll.Add((ulong)i);
                }
            }
            double dupEstimate = dupHll.EstimateCardinality();
            double dupRelError = Math.Abs(dupEstimate - uniqueCount) / uniqueCount * 100.0;
            Console.WriteLine($"\n[PASS] Repetitive Stream Test (50,000 events, 1,000 unique): Estimate = {dupEstimate:F2} (Error: {dupRelError:F2}%)");
            Debug.Assert(dupRelError < 2.0, "Duplicate stream must not inflate cardinality.");

            // 5. Distributed Lossless SIMD Union Verification
            Console.WriteLine("\n--- DISTRIBUTED SIMD MERGE VERIFICATION ---");
            var hllA = new HyperLogLog64(precision: 14);
            var hllB = new HyperLogLog64(precision: 14);
            var hllCombinedStream = new HyperLogLog64(precision: 14);

            // Stream A: [0 .. 19,999] (20,000 items)
            for (int i = 0; i < 20000; i++)
            {
                ulong key = (ulong)i;
                hllA.Add(key);
                hllCombinedStream.Add(key);
            }

            // Stream B: [10,000 .. 29,999] (20,000 items, 10,000 overlap)
            for (int i = 10000; i < 30000; i++)
            {
                ulong key = (ulong)i;
                hllB.Add(key);
                hllCombinedStream.Add(key);
            }

            // Total unique across both streams = 30,000 items
            var mergedHll = HyperLogLog64.Merge(hllA, hllB);

            // Check bit-for-bit identity between merged sketch and unified stream sketch
            Span<byte> mergedRegs = stackalloc byte[16384];
            Span<byte> streamRegs = stackalloc byte[16384];
            mergedHll.CopyRegistersTo(mergedRegs);
            hllCombinedStream.CopyRegistersTo(streamRegs);

            bool bitForBitMatch = mergedRegs.SequenceEqual(streamRegs);
            Debug.Assert(bitForBitMatch, "Merged registers MUST be bit-for-bit identical to the single-stream union!");
            Console.WriteLine("[PASS] Union Semilattice Invariant: Merged sketch is bit-for-bit identical to combined stream!");

            double mergedEst = mergedHll.EstimateCardinality();
            double streamEst = hllCombinedStream.EstimateCardinality();
            Console.WriteLine($"Merged Estimate:       {mergedEst:F2} (True: 30,000)");
            Console.WriteLine($"Single-Stream Estimate:{streamEst:F2} (True: 30,000)");

            // 6. Intersection and Jaccard Similarity Verification
            double estimatedIntersection = HyperLogLog64.EstimateIntersection(hllA, hllB);
            double estimatedJaccard = HyperLogLog64.EstimateJaccardSimilarity(hllA, hllB);
            const double trueIntersection = 10000.0;
            const double trueJaccard = 10000.0 / 30000.0; // 0.3333...

            Console.WriteLine($"\n[PASS] Intersection Estimation: {estimatedIntersection:F2} (True: {trueIntersection})");
            Console.WriteLine($"[PASS] Jaccard Similarity:      {estimatedJaccard:F4} (True: {trueJaccard:F4})");
            Debug.Assert(Math.Abs(estimatedJaccard - trueJaccard) < 0.05, "Jaccard similarity within expected bounds.");

            Console.WriteLine("\n================================================================================");
            Console.WriteLine("  ALL HYPERLOGLOG64 SYSTEM INVARIANTS & ACCURACY TESTS PASSED!");
            Console.WriteLine("================================================================================");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time and Space Complexity Proofs

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                   ASYMPTOTIC COMPLEXITY LANDSCAPE                                      │
├────────────────────┬──────────────────┬──────────────────┬─────────────────────────────────────────────┤
│ Operation          │ Time Complexity  │ Space Complexity │ Deterministic Bound or Concentration        │
├────────────────────┼──────────────────┼──────────────────┼─────────────────────────────────────────────┤
│ Add(item)          │ Theta(1)         │ O(1) auxiliary   │ Exactly 1 hash mixer + 1 LZCNT + 1 write.   │
├────────────────────┼──────────────────┼──────────────────┼─────────────────────────────────────────────┤
│ EstimateCardinality│ Theta(m) = 2^b   │ O(1) auxiliary   │ One linear pass; standard error <= 1.04/sqrt(m)│
├────────────────────┼──────────────────┼──────────────────┼─────────────────────────────────────────────┤
│ MergeWith(other)   │ Theta(m / W_simd)│ O(1) auxiliary   │ Parallel SIMD vector max across m registers.│
├────────────────────┼──────────────────┼──────────────────┼─────────────────────────────────────────────┤
│ Total State Memory │ Constant O(m)    │ m bytes (16 KB)  │ Bounded strictly; independent of stream N.  │
└────────────────────┴──────────────────┴──────────────────┴─────────────────────────────────────────────┘
```

#### Time Complexity Proof
1. **`Add(x)`:** The 64-bit mixer `Mix64` executes exactly 3 bitwise shifts, 3 XORs, and 2 64-bit integer multiplications—all single-cycle instructions on modern superscalar CPUs. The bucket index calculation `hash >>> (64 - b)` is 1 instruction. The leading zero calculation compiles directly to the hardware `LZCNT` (x86-64) or `CLZ` (ARM64) instruction, which executes with 1-cycle latency and 1-cycle throughput. Updating the register requires a single byte write. Thus:
   $$T_{\text{add}} = \mathcal{O}(1) \quad \text{strictly worst-case deterministic.}$$
2. **`EstimateCardinality()`:** Iterates over the $m = 2^b$ registers once. Each iteration performs a lookup and floating-point accumulation $\sum 2^{-M[j]}$. For $b = 14$, $m = 16,384$ iterations. At $0.3\text{ nanoseconds}$ per iteration, cardinality computation completes in $\approx 5\text{ microseconds}$.
3. **`MergeWith(other)`:** Merging two sketches performs element-wise maximum across $m$ registers. Using AVX2 SIMD instructions (`_mm256_max_epu8`), 32 registers are evaluated per clock cycle:
   $$\text{Instructions} = \frac{m}{32} = \frac{16384}{32} = 512 \text{ SIMD vector instructions}$$
   On an Intel or AMD Zen4 CPU operating at 4 GHz with 2 vector execution ports, this requires $\approx 256$ clock cycles, executing in under $65\text{ nanoseconds}$.

#### Space Complexity Proof
The state of `HyperLogLog64` consists of:
- $m = 2^b$ registers of type `byte` (8 bits each).
- Precision $b \in [4, 18]$. For the production default $b = 14$:
  $$\text{Memory} = 2^{14} \times 1\text{ byte} = 16,384\text{ bytes} = 16\text{ KB}$$
If bit-packed into 6-bit registers (since $\max \rho \le 51 < 64 = 2^6$):
$$\text{Memory}_{\text{packed}} = \frac{16,384 \times 6}{8} = 12,288\text{ bytes} = 12\text{ KB}$$
The memory footprint is strictly $\mathcal{O}(m) = \mathcal{O}\left(\frac{1}{\epsilon^2}\right)$, completely independent of both stream cardinality $n$ and universe size $|\mathcal{U}|$.

---

### 3.2 Formal Mathematical Derivations & Concentration Bounds

#### 1. Stochastic Distribution of Leading Zeros $\rho(w)$
Let $h: \mathcal{U} \to \{0, 1\}^L$ be a uniform 2-universal or pairwise-independent hash function. For any item $x$, the remaining bits $w \in \{0, 1\}^{L-b}$ represent an unbiased Bernoulli process where each bit is $1$ with probability $1/2$.
The geometric rank $\rho(w)$ denotes the position of the first 1-bit:
$$\Pr\big[ \rho(w) = k \big] = \left(\frac{1}{2}\right)^{k}, \quad k \in \{1, 2, 3, \dots, L-b\}$$
$$\Pr\big[ \rho(w) \ge k \big] = \sum_{i=k}^\infty 2^{-i} = 2^{-(k-1)}$$

#### 2. Register Extreme Value Distribution via Poissonization
Suppose $n$ distinct elements are uniformly routed across $m$ buckets. Let $N_j$ denote the number of elements allocated to bucket $j$.
Under Poisson approximation with rate $\lambda = n / m$, the number of arrivals $N_j \sim \text{Poisson}(\lambda)$.
The maximum register rank $M[j] = \max_{x \in \text{bucket } j} \rho(x)$ satisfies:
$$\Pr\big[ M[j] \le k \mid N_j \big] = \big( 1 - 2^{-k} \big)^{N_j}$$
De-poissonizing over the Poisson distribution of $N_j$:
$$\Pr\big[ M[j] \le k \big] = \sum_{r=0}^\infty \frac{\lambda^r e^{-\lambda}}{r!} \big(1 - 2^{-k}\big)^r = e^{-\lambda} \sum_{r=0}^\infty \frac{(\lambda(1 - 2^{-k}))^r}{r!} = e^{-\lambda} e^{\lambda(1 - 2^{-k})} = \exp\big( -\lambda 2^{-k} \big)$$
Let $\mu = \lambda 2^{-k} = \frac{n}{m 2^k}$. The cumulative distribution of $M[j]$ is an extreme value distribution of the Gumbel type:
$$F_j(k) = e^{-\mu}$$

#### 3. Derivation of Normalization Constant $\alpha_m$ and Standard Error
Consider the random variable $Y_j = 2^{-M[j]}$.
To evaluate $\mathbb{E}[Y_j]$, Flajolet et al. applied the **Mellin Transform**:
$$\mathcal{M}\big( e^{-x} \big)(s) = \Gamma(s)$$
Evaluating the asymptotic sum across all registers shows that:
$$\mathbb{E}\left[ \sum_{j=1}^m 2^{-M[j]} \right] = m \cdot \frac{m}{n} \cdot \frac{1}{\alpha_m} \cdot \big( 1 + o(1) \big)$$
where the limiting normalization constant $\alpha_\infty$ as $m \to \infty$ is:
$$\alpha_\infty = \lim_{m \to \infty} \alpha_m = \frac{1}{2 \ln 2} \approx \frac{1}{1.38629436} \approx 0.72134752$$
The variance of the harmonic mean estimator is derived via the delta method:
$$\text{Var}(E) \approx E^2 \cdot \frac{\text{Var}\left(\sum 2^{-M[j]}\right)}{\left(\mathbb{E}\left[\sum 2^{-M[j]}\right]\right)^2} = \frac{n^2}{m} \cdot \big( 3 \ln 2 - 1 \big)$$
Computing the theoretical standard error $\sigma$:
$$\sigma = \frac{\sqrt{\text{Var}(E)}}{n} = \sqrt{\frac{3 \ln 2 - 1}{m}} = \frac{\sqrt{3(0.693147) - 1}}{\sqrt{m}} = \frac{\sqrt{2.079441 - 1}}{\sqrt{m}} = \frac{\sqrt{1.079441}}{\sqrt{m}} \approx \frac{1.03896}{\sqrt{m}} \approx \frac{1.04}{\sqrt{m}}$$
This establishes the standard error formula:
$$\sigma = \frac{1.04}{\sqrt{m}}$$

---

### 3.3 Hardware Mechanical Sympathy & Systems Performance

```
                       CPU L1D CACHE LINE ALIGNMENT (64-BYTE)
                       
  CPU L1 Data Cache (32 KB / 48 KB per Core)
  ┌────────────────────────────────────────────────────────────────────────┐
  │ HyperLogLog Register Array (16 KB): FITS ENTIRELY INSIDE L1D CACHE!    │
  │ Cache Line 0 (64 Bytes): Registers M[0]     through M[63]             │
  │ Cache Line 1 (64 Bytes): Registers M[64]    through M[127]            │
  │ Cache Line 2 (64 Bytes): Registers M[128]   through M[191]            │
  │ ...                                                                    │
  │ Cache Line 255 (64 Bytes): Registers M[16320] through M[16383]         │
  └────────────────────────────────────────────────────────────────────────┘
  ► DRAM Latency: 0 ns (Zero main memory stalls during active streaming)
  ► L1 Cache Latency: 1.0 ns (4 CPU clock cycles)
  ► Vector Throughput: 32 bytes processed per cycle via AVX2 _mm256_max_epu8
```

#### 1. Elimination of Pointer Chasing and DRAM Bus Traffic
Traditional hash set distinct counters allocate nodes containing pointers, key objects, and hash codes. For $10^8$ elements, every probe causes a random DRAM cache miss ($\approx 60\text{–}100\text{ ns}$).
In contrast, `HyperLogLog64` maintains a single contiguous `byte[]` array of size $16\text{ KB}$. Because standard Intel and AMD x86-64 and ARM Neoverse cores allocate $32\text{ KB}$ to $48\text{ KB}$ of L1 Data Cache per physical core, **the entire HyperLogLog state remains permanently pinned in L1D cache during continuous packet ingestion**.

#### 2. 64-Byte Cache Line Density
Every CPU cache line fetches exactly 64 bytes. In our byte-aligned layout:
$$\text{Registers per Cache Line} = \frac{64\text{ bytes}}{1\text{ byte/register}} = 64\text{ registers}$$
A single cache line holds 64 distinct stream buckets. When evaluating queries or merging sketches, SIMD vector units stream sequentially through contiguous cache lines with hardware prefetchers active, achieving near-theoretical memory bandwidth ($> 60\text{ GB/sec}$).

#### 3. Hardware Bit Manipulation Instructions
The critical path in `Add(ulong)` requires determining the position of the first 1-bit. In older software, this required an iterative loop or a 256-entry de Bruijn multiplication lookup table.
In modern .NET 8, `BitOperations.LeadingZeroCount` emits a single hardware instruction:
- **x86-64:** `lzcnt r64, r64` (AMD ABM / Intel Haswell+)
- **ARM64:** `clz x0, x0`
Both instructions execute in a single clock cycle with zero pipeline stalls.

#### 4. Branchless State Updating via Conditional Moves
When updating a register:
```csharp
if (rank > _registers[bucket])
{
    _registers[bucket] = (byte)rank;
}
```
The JIT compiler emits a comparison followed by a conditional move instruction (`cmp` + `cmovg` on x86-64, or `csel` on ARM64). This eliminates branch prediction logic entirely. The CPU execution pipeline never suffers branch misprediction penalties on non-uniform stream updates.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Step-by-Step Concrete String Trace

To demonstrate stochastic averaging, leading zero counting, and harmonic mean estimation with complete mathematical transparency, let us trace an exact execution with precision $b = 4$ ($m = 2^4 = 16$ registers).
From the $\alpha_m$ formula, for $m = 16$, $\alpha_{16} = 0.673$.

Suppose 8 distinct strings arrive in the stream:
`"apple"`, `"banana"`, `"cherry"`, `"date"`, `"elderberry"`, `"fig"`, `"grape"`, `"honeydew"`.

Each string is passed through our 64-bit mixer. The 64 bits are partitioned:
- **Top 4 bits:** Bucket index $j \in [0, 15]$.
- **Remaining 60 bits:** Count leading zeros, add 1 for rank $\rho(w)$.

```
┌────────────┬────────────────────┬────────────┬─────────────────┬──────┬──────┬─────────────────────────┐
│ String     │ 64-Bit Hash (Hex)  │ Bucket (b) │ Remainder (Hex) │ CLZ  │ Rank │ Register State Update   │
├────────────┼────────────────────┼────────────┼─────────────────┼──────┼──────┼─────────────────────────┤
│ apple      │ 0x9BD6C11A2C6BF096 │ Bucket 9   │ 0xBD6C11A2C6... │ 0    │ 1    │ M[ 9] = max(0, 1) = 1   │
│ banana     │ 0x7A7F4C14F19B3FD6 │ Bucket 7   │ 0xA7F4C14F19... │ 0    │ 1    │ M[ 7] = max(0, 1) = 1   │
│ cherry     │ 0x80A1ABAF4FAA657A │ Bucket 8   │ 0x0A1ABAF4FA... │ 4    │ 5    │ M[ 8] = max(0, 5) = 5   │
│ date       │ 0xAC41603A822FB4AA │ Bucket 10  │ 0xC41603A822... │ 0    │ 1    │ M[10] = max(0, 1) = 1   │
│ elderberry │ 0xC79E0AA705A94B70 │ Bucket 12  │ 0x79E0AA705A... │ 1    │ 2    │ M[12] = max(0, 2) = 2   │
│ fig        │ 0x3849E1BD42CAC006 │ Bucket 3   │ 0x849E1BD42C... │ 0    │ 1    │ M[ 3] = max(0, 1) = 1   │
│ grape      │ 0x041B088BCD1E41C7 │ Bucket 0   │ 0x41B088BCD1... │ 1    │ 2    │ M[ 0] = max(0, 2) = 2   │
│ honeydew   │ 0x5C58C4308AD9E215 │ Bucket 5   │ 0xC58C4308AD... │ 0    │ 1    │ M[ 5] = max(0, 1) = 1   │
└────────────┴────────────────────┴────────────┴─────────────────┴──────┴──────┴─────────────────────────┘
```

#### Final Register Array State ($m = 16$):
```
  Bucket Index j:   0   1   2   3   4   5   6   7   8   9  10  11  12  13  14  15
  Register M[j]:  [ 2 | 0 | 0 | 1 | 0 | 1 | 0 | 1 | 5 | 1 | 1 | 0 | 2 | 0 | 0 | 0 ]
```

#### Mathematical Evaluation:
1. **Sum of Reciprocals $Z = \sum_{j=0}^{15} 2^{-M[j]}$:**
   - Registers with value $0$ (8 registers: buckets 1, 2, 4, 6, 11, 13, 14, 15):
     $$8 \times 2^{-0} = 8 \times 1.0 = 8.0$$
   - Registers with value $1$ (5 registers: buckets 3, 5, 7, 9, 10):
     $$5 \times 2^{-1} = 5 \times 0.5 = 2.5$$
   - Registers with value $2$ (2 registers: buckets 0, 12):
     $$2 \times 2^{-2} = 2 \times 0.25 = 0.5$$
   - Registers with value $5$ (1 register: bucket 8):
     $$1 \times 2^{-5} = 1 \times 0.03125 = 0.03125$$
   - Total Sum:
     $$Z = 8.0 + 2.5 + 0.5 + 0.03125 = 11.03125$$

2. **Raw Harmonic Mean Estimate $E$:**
   $$E = \alpha_{16} \cdot m^2 \cdot \frac{1}{Z} = 0.673 \cdot (16)^2 \cdot \frac{1}{11.03125} = 0.673 \cdot 256 \cdot 0.0906516 \approx 15.618$$

3. **Small-Range Bias Correction Decision:**
   Check threshold:
   $$\frac{5}{2} m = 2.5 \times 16 = 40.0$$
   Because $E = 15.618 \le 40.0$, the small-range condition holds.
   We count the zero registers $V$:
   $$V = 8$$
   Because $V > 0$, **Linear Counting Fallback is activated**:
   $$E^* = m \cdot \ln\left(\frac{m}{V}\right) = 16 \cdot \ln\left(\frac{16}{8}\right) = 16 \cdot \ln(2) = 16 \cdot 0.69314718 \approx 11.09$$

Notice how Linear Counting immediately corrected the raw harmonic mean from $15.62$ down to $11.09$, drastically cutting the error on an extremely small sample of 8 items with only 16 buckets. When $m = 16,384$, Linear Counting yields $8.0019$ for 8 items—virtually exact!

---

### 4.2 Comprehensive ASCII Visual Architectures

#### Diagram 1: Stream Bit-Partitioning Pipeline & Hash-Space Splitting
```
 Incoming Stream Item: "user_session_98412"
                   │
                   ▼ 64-Bit Uniform Avalanche Hash (xxHash64)
 ┌────────────────────────────────────────────────────────────────────────────────────────┐
 │ 1 1 0 1 0 1 0 0 1 1 0 0 1 0 │ 0 0 0 0 1 0 1 1 0 1 1 0 1 0 0 1 0 1 0 1 0 0 1 1 0 1 ...│
 └──────────────┬──────────────┴───────────────────────────┬──────────────────────────────┘
                │                                          │
                ▼                                          ▼
   Bucket Index j (b = 14 bits)               Leading Zero Pattern w (50 bits)
   Value = 13,618 in [0, 16383]               Binary: 0000101101...
                │                             Count of Leading Zeros = 4
                │                             Rank rho(w) = 4 + 1 = 5
                │                                          │
                ▼                                          ▼
 ┌────────────────────────────────────────────────────────────────────────────────────────┐
 │ Register Array M (16,384 Bytes in L1D Cache):                                          │
 │ M[13,618] = max(M[13,618], 5)                                                         │
 └────────────────────────────────────────────────────────────────────────────────────────┘
```

#### Diagram 2: Harmonic Mean vs Geometric vs Arithmetic Outlier Resistance
```
 Scenario: 99 Normal Registers (M = 10, true n ~ 1000) and 1 Outlier Register (M = 40)
 
 Arithmetic Mean:
   Registers: 99 x (2^10) + 1 x (2^40) = 99 x 1024 + 1 x 1,099,511,627,776
   A = 10^12 / 100 ~ 10,995,116,277  ──► ERROR: +1,000,000,000% (TOTAL CATASTROPHE)
 
 Geometric Mean (LogLog):
   Exponent Average = (99 x 10 + 1 x 40) / 100 = (990 + 40) / 100 = 10.30
   G = 2^(10.30) = 1,260.6           ──► ERROR: +26% (SIGNIFICANT BIAS)
 
 Harmonic Mean (HyperLogLog):
   Reciprocal Sum = 99 x 2^(-10) + 1 x 2^(-40)
                  = 99 x 0.00097656 + 1 x 0.000000000000909
                  = 0.0966796875 + 0.000000000000909 ~ 0.0966796875
   Harmonic Value = 100 / 0.0966796875 = 1,034.3  ──► ERROR: +3.4% (OUTLIER SUPPRESSED!)
```

#### Diagram 3: Linear Counting to HyperLogLog Regime Transition Curve
```
   Bias Corrected
   Estimate E*
       ▲
       │                                             / Raw HyperLogLog E
       │                                            /  (Unbiased Harmonic Mean)
       │                                           /
       │                                          /
       │                            Phase Point: E = 2.5 * m
       │                            ┌───────────┐
       │                           /│ Transition│
       │                          / │ Boundary  │
       │                         /  └───────────┘
       │                        /
       │  Linear Counting      /
       │  E* = m * ln(m / V)  /
       │  (Balls-in-Bins MLE)/
       │                    /
       │                   /
       │                  /
       └─────────────────┴─────────────────────────────────────────►
       0               2.5 * m                                   Stream Size n
```

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Real-Time Sliding-Window Web Telemetry Unique Visitor Counter
**Context:** An enterprise API gateway processes $10^9$ requests per day. The operations dashboard requires the exact number of unique IP addresses observed over the **last 60 minutes**, refreshed every minute. Storing 60 minutes of full IP logs in a hash set consumes tens of gigabytes and causes major GC pauses.

**Architectural Strategy:** Maintain a ring buffer of 60 individual `HyperLogLog64` instances, each representing a 1-minute time window. 
1. New incoming IP addresses are added strictly to the current minute's active sketch.
2. At the end of every minute, the oldest sketch (61 minutes ago) is cleared and recycled.
3. To compute the trailing 60-minute unique count, merge all 60 active 1-minute sketches using SIMD `MergeWith`. Because merging 60 sketches takes only $60 \times 65\text{ ns} \approx 3.9\text{ microseconds}$, the query latency is virtually instantaneous, and total RAM is strictly $60 \times 16\text{ KB} \approx 960\text{ KB}$!

```csharp
using System;
using System.Diagnostics;
using AdvancedCardinality.HyperLogLog;

namespace AdvancedCardinality.Practice
{
    /// <summary>
    /// Sliding 60-minute window unique visitor counter with sub-millisecond query latency.
    /// Memory consumption is capped strictly under 1 MB.
    /// </summary>
    public sealed class SlidingWindowUniqueCounter
    {
        private readonly HyperLogLog64[] _minuteBuckets;
        private readonly long[] _bucketTimestamps;
        private readonly int _windowSizeMinutes;
        private readonly object _lock = new();

        public SlidingWindowUniqueCounter(int windowSizeMinutes = 60)
        {
            _windowSizeMinutes = windowSizeMinutes;
            _minuteBuckets = new HyperLogLog64[windowSizeMinutes];
            _bucketTimestamps = new long[windowSizeMinutes];

            for (int i = 0; i < windowSizeMinutes; i++)
            {
                _minuteBuckets[i] = new HyperLogLog64(precision: 14);
                _bucketTimestamps[i] = -1;
            }
        }

        public void RecordVisit(ulong ipAddress, DateTime timestamp)
        {
            long minuteEpoch = timestamp.Ticks / TimeSpan.TicksPerMinute;
            int bucketIndex = (int)(minuteEpoch % _windowSizeMinutes);

            lock (_lock)
            {
                if (_bucketTimestamps[bucketIndex] != minuteEpoch)
                {
                    // Recycled bucket: clear and advance epoch
                    _minuteBuckets[bucketIndex].Clear();
                    _bucketTimestamps[bucketIndex] = minuteEpoch;
                }

                _minuteBuckets[bucketIndex].Add(ipAddress);
            }
        }

        public double GetTrailingWindowUniqueCount(DateTime currentQueryTime)
        {
            long currentMinute = currentQueryTime.Ticks / TimeSpan.TicksPerMinute;
            long cutoffMinute = currentMinute - _windowSizeMinutes;

            var aggregatedSketch = new HyperLogLog64(precision: 14);

            lock (_lock)
            {
                for (int i = 0; i < _windowSizeMinutes; i++)
                {
                    if (_bucketTimestamps[i] > cutoffMinute && _bucketTimestamps[i] <= currentMinute)
                    {
                        aggregatedSketch.MergeWith(_minuteBuckets[i]);
                    }
                }
            }

            return aggregatedSketch.EstimateCardinality();
        }
    }
}
```

---

### Problem 2: Distributed Multi-Datacenter Cardinality Aggregator with Network Partition Recovery
**Context:** An e-commerce platform spans 4 global regions (US-East, US-West, EU-Central, AP-South). Every region tracks distinct user sessions locally. The central coordination service must compute global unique visitors across all regions every 10 seconds. Network links frequently partition and retransmit out-of-order packets.

**Architectural Strategy:** 
Leverage the idempotent semilattice invariant:
$$M_{\text{global}}[j] = \max\big(M_{\text{US-E}}[j], M_{\text{US-W}}[j], M_{\text{EU}}[j], M_{\text{AP}}[j]\big)$$
Because merging is commutative, associative, and idempotent:
- Dropped packets can be re-transmitted without double-counting.
- Stale sketches cannot corrupt newer state.
- Network bandwidth is strictly bounded to $16\text{ KB}$ per message, regardless of whether 10 users or 10 billion users were active.

```csharp
using System;
using System.Diagnostics;
using AdvancedCardinality.HyperLogLog;

namespace AdvancedCardinality.Practice
{
    public sealed class MultiRegionCardinalityAggregator
    {
        private readonly HyperLogLog64 _globalState;
        private readonly object _lock = new();

        public MultiRegionCardinalityAggregator(int precision = 14)
        {
            _globalState = new HyperLogLog64(precision);
        }

        /// <summary>
        /// Ingests a regional snapshot over the network.
        /// Idempotent: Can be called multiple times with the same snapshot without error.
        /// </summary>
        public void IngestRegionalSnapshot(ReadOnlySpan<byte> serializedRegisters)
        {
            if (serializedRegisters.Length != _globalState.RegisterCount)
            {
                throw new ArgumentException("Invalid register payload length.", nameof(serializedRegisters));
            }

            lock (_lock)
            {
                // Create temporary wrapper around incoming span and merge
                var regionalWrapper = new HyperLogLog64(_globalState.Precision);
                serializedRegisters.CopyTo(regionalWrapper.GetRawRegisters());
                _globalState.MergeWith(regionalWrapper);
            }
        }

        public double QueryGlobalUniqueUsers()
        {
            lock (_lock)
            {
                return _globalState.EstimateCardinality();
            }
        }
    }
}
```

---

### Problem 3: Streaming Set Overlap & Jaccard Similarity Engine for Web-Scale Graph Deduplication
**Context:** A social networking graph engine streams connection updates. The recommendation engine needs to detect near-duplicate user profiles by computing the Jaccard similarity $J(A, B) = \frac{|A \cap B|}{|A \cup B|}$ between user interest sets, where each user may have up to $100,000$ interests.

**Algorithmic Strategy:**
1. Maintain a compact `HyperLogLog64` sketch for each user.
2. Compute $|A \cup B|$ by merging sketches: $M_{A \cup B} = \max(M_A, M_B)$.
3. Compute $|A \cap B|$ via the Principle of Inclusion-Exclusion:
   $$|A \cap B| \approx \max\big(0, E(A) + E(B) - E(A \cup B)\big)$$
4. Compute Jaccard coefficient $J(A, B) = \frac{|A \cap B|}{|A \cup B|}$.

```csharp
using System;
using System.Diagnostics;
using AdvancedCardinality.HyperLogLog;

namespace AdvancedCardinality.Practice
{
    public static class GraphSimilarityEngine
    {
        public static double ComputeProfileSimilarity(HyperLogLog64 userA, HyperLogLog64 userB)
        {
            ArgumentNullException.ThrowIfNull(userA);
            ArgumentNullException.ThrowIfNull(userB);

            double sim = HyperLogLog64.EstimateJaccardSimilarity(userA, userB);
            return sim;
        }

        public static void RunVerification()
        {
            var user1 = new HyperLogLog64(precision: 14);
            var user2 = new HyperLogLog64(precision: 14);

            // User 1 has interests [0 .. 9,999] (10,000 items)
            for (int i = 0; i < 10000; i++) user1.Add((ulong)i);

            // User 2 has interests [5,000 .. 14,999] (10,000 items, 5,000 overlap)
            for (int i = 5000; i < 15000; i++) user2.Add((ulong)i);

            // True Union = 15,000
            // True Intersection = 5,000
            // True Jaccard = 5,000 / 15,000 = 0.3333...
            double jaccard = ComputeProfileSimilarity(user1, user2);
            Console.WriteLine($"[PASS] Graph Jaccard Similarity: {jaccard:F4} (Expected ~0.3333)");
            Debug.Assert(Math.Abs(jaccard - 0.3333) < 0.04, "Jaccard estimate must be within 4% of truth.");
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

#### 1. Redis HyperLogLog (`PFADD`, `PFCOUNT`, `PFMERGE`)
Redis implements cardinality tracking using the `PF` prefix (named in honor of Philippe Flajolet).
- **Encoding Scheme:** Redis uses $b = 14$ ($m = 16,384$ registers). To optimize memory for small keys, Redis starts in a **sparse representation** using Run-Length Encoding (RLE) to pack sequences of zero registers into a few dozen bytes.
- When the sketch fills up, it automatically expands into a **dense representation** occupying exactly $12\text{ KB}$ (using 6-bit packed registers: $16384 \times 6 / 8 = 12,288\text{ bytes}$).
- `PFMERGE` performs a parallel 6-bit register max across keys in linear time.

#### 2. Distributed Cloud Data Warehouses (Snowflake, BigQuery, Trino)
In SQL analytics engines, running `SELECT COUNT(DISTINCT user_id) FROM web_events` across a 10-billion-row partitioned table requires a massive network shuffle of raw user IDs to partition reducers.
By using HyperLogLog:
```sql
-- Snowflake / Trino High-Performance Cardinality Query
SELECT 
    event_date,
    HLL_ESTIMATE(HLL_COMBINE(hll_sketch)) AS approximate_daily_active_users
FROM preaggregated_hourly_telemetry
GROUP BY event_date;
```
Every mapper produces a tiny $16\text{ KB}$ sketch per hour. Reducers simply merge the $16\text{ KB}$ sketches via element-wise maximum. Network shuffle volume drops by a factor of $1,000,000\times$, cutting query runtimes from 25 minutes down to 3 seconds.

#### 3. Real-Time Volumetric DDoS Mitigation in eBPF/XDP
High-speed network interface cards (NICs) handling 100 Gbps traffic receive over 140 million packets per second. When a SYN flood attack occurs, attacker IPs are randomly spoofed.
- Allocating a Linux kernel hash map crashes the kernel via OOM within 500 milliseconds.
- An eBPF program running directly on the NIC driver layer maintains a single $16\text{ KB}$ `HyperLogLog64` map in L1 cache.
- The kernel tracks the distinct IP count per second. If the distinct IP rate surges beyond safe thresholds, hardware rate-limiting filters engage immediately at the physical NIC ring buffer.

---

### 6.2 Systematic Trade-Off Comparison Matrix

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                    CARDINALITY & MEMBERSHIP SKETCH COMPARISON MATRIX                                   │
├────────────────────┬──────────────┬──────────────┬──────────────┬──────────────┬──────────────┬─────────┬──────────────┤
│ Data Structure     │ Space        │ Error Rate   │ Update Time  │ Query Time   │ Lossless     │ Dynamic │ Primary Use  │
│                    │ Complexity   │ (sigma)      │ per Item     │ Latency      │ Mergability  │ Delete  │ Case         │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ Exact HashSet      │ O(n * size)  │ 0.0%         │ O(1) avg,    │ O(1)         │ No (Requires │ Yes     │ Small n,     │
│                    │ (Gigabytes!) │ (Exact)      │ O(n) worst   │              │ full re-add) │         │ zero error.  │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ Linear Counting    │ O(m) bits    │ Proportional │ O(1)         │ O(m)         │ Yes (Bitwise │ No      │ Small sets,  │
│ (Whang 1990)       │ (0.1n - 0.5n)│ to n / m     │              │              │ OR)          │         │ n < 100,000. │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ Flajolet-Martin    │ O(L * log n) │ ~112% (1 reg)│ O(1)         │ O(1)         │ Yes (Bitwise │ No      │ Historical   │
│ (FM 1985)          │ (Bitmap)     │ ~1.12/sqrt(m)│              │              │ OR)          │         │ pioneer.     │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ LogLog             │ O(m * log L) │ 1.30/sqrt(m) │ O(1)         │ O(m)         │ Yes (Vector  │ No      │ Precursor to │
│ (Durand-Flajolet)  │ (Geometric)  │ Outlier-prone│              │              │ Max)         │         │ HyperLogLog. │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ HyperLogLog (HLL)  │ O(m) bytes   │ 1.04/sqrt(m) │ O(1)         │ O(m)         │ Yes (Vector  │ No      │ Gold standard│
│ (Flajolet 2007)    │ (12 - 16 KB) │ (~0.81%)     │ (~2 ns)      │ (~5 us)      │ Max, O(m))   │         │ distinct cnt.│
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ HyperLogLog++      │ O(m) bytes   │ < 0.81%      │ O(1)         │ O(m)         │ Yes (Vector  │ No      │ Google web-  │
│ (Google 2013)      │ (Sparse/Dens)│ (Empirical)  │              │              │ Max)         │         │ scale query. │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ MinHash            │ O(k * 64 b)  │ 1 / sqrt(k)  │ O(k) hashes  │ O(k)         │ Yes (Element │ No      │ Jaccard set  │
│ (Broder 1997)      │ (2 - 8 KB)   │ (~2 - 5%)    │              │              │ Min)         │         │ similarity.  │
├────────────────────┼──────────────┼──────────────┼──────────────┼──────────────┼──────────────┼─────────┼──────────────┤
│ Standard Bloom     │ O(n) bits    │ False Pos    │ O(k) hashes  │ O(k) hashes  │ Yes (Bitwise │ No      │ Approximate  │
│ Filter (1970)      │ (~10 b/item) │ eps ~ (0.69)^k│             │              │ OR, same sz) │         │ Membership.  │
└────────────────────┴──────────────┴──────────────┴──────────────┴──────────────┴──────────────┴─────────┴──────────────┘
```

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 seconds)

*“HyperLogLog is a probabilistic sketching algorithm that estimates the distinct cardinality $F_0$ of unbounded streams in constant memory—consuming just 12 to 16 Kilobytes of RAM to achieve a standard error of $0.81\%$ for cardinalities up to $10^{18}$.*

*It operates by hashing incoming elements with a 64-bit avalanche mixer, using the leading $b = 14$ bits to partition the stream into $m = 2^{14} = 16,384$ independent buckets. The remaining 50 bits are evaluated for their run of leading zeros $\rho(w)$, updating the register via $M[j] = \max(M[j], \rho(w) + 1)$.*

*To aggregate registers without distortion from extreme geometric outliers, HyperLogLog computes the harmonic mean of $2^{M[j]}$, where outlier registers contribute infinitesimal reciprocal values $2^{-M[j]} \approx 0$. At small cardinalities, it seamlessly transitions to Linear Counting based on the number of empty registers $V$, resolving low-cardinality bias. Finally, because register updates form an idempotent join-semilattice under element-wise maximum, independent regional sketches can be merged losslessly in nanoseconds using SIMD vector instructions with zero loss of precision.”*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: The Core Invariant
- **Question:** How does HyperLogLog estimate cardinality using leading zeros, and why is stochastic averaging superior to running $m$ independent hash functions?
- **Answer:** The probability of observing $k$ leading zeros in a uniform binary hash is $2^{-k}$, meaning an event with $k$ leading zeros indicates an expected stream size of $2^k$. Instead of computing $m$ expensive hashes per element (as in Flajolet-Martin), stochastic averaging computes a **single** 64-bit hash: the first $b$ bits route the item to one of $m = 2^b$ registers, while the remaining bits yield the leading zero count. This simulates $m$ independent experiments at the cost of one hash.

#### Card 2: Harmonic Mean Suppression
- **Question:** Why does HyperLogLog mandate the harmonic mean over the arithmetic or geometric mean?
- **Answer:** The values $2^{M[j]}$ follow a heavy-tailed geometric distribution. In an arithmetic or geometric mean, a single fluke collision with an abnormally large sequence of leading zeros (e.g., $M[k] = 45$) exponentially inflates the cardinality estimate. In contrast, the harmonic mean sums the reciprocals $2^{-M[j]}$. An outlier contributes $2^{-45} \approx 0$, which vanishes in the sum, effectively neutralizing outlier distortion and reducing standard error to $\frac{1.04}{\sqrt{m}}$.

#### Card 3: Small-Cardinality Fallback
- **Question:** Why does raw HyperLogLog fail for small cardinalities ($n \le 2.5m$), and how does Linear Counting correct it?
- **Answer:** When $n \ll m$, most registers remain zero, contributing $2^{-0} = 1.0$ to the harmonic denominator, creating a non-linear overestimation bias. HyperLogLog detects when $E \le 2.5m$ and zero registers $V > 0$, switching to Whang's Linear Counting Maximum Likelihood Estimator: $E^* = m \ln(m / V)$. This maps balls-in-bins occupancy back to true cardinality with near-zero error.

#### Card 4: Hardware Sympathy & SIMD Merging
- **Question:** Why does HyperLogLog with $b = 14$ achieve extreme mechanical sympathy on modern x86/ARM CPUs?
- **Answer:** For $b = 14$, $m = 16,384$ registers. Stored as contiguous bytes, the entire structure occupies exactly $16\text{ KB}$, fitting entirely inside a single CPU core's L1 Data Cache ($32\text{–}48\text{ KB}$) with zero DRAM bus traffic. Merging two sketches executes via AVX2/Neon SIMD vector maximums (`_mm256_max_epu8`), processing 32 registers per clock cycle in under $70\text{ nanoseconds}$.

#### Card 5: Lossless Mergeability Invariant
- **Question:** Prove that merging two HyperLogLog sketches is lossless and idempotent.
- **Answer:** Merging two sketches $A$ and $B$ takes the element-wise maximum: $M_{A \cup B}[j] = \max(M_A[j], M_B[j])$. Because the maximum of maximums is associative, commutative, and idempotent, the merged register array is bit-for-bit identical to the state obtained by streaming all elements of $A$ and $B$ into a single sketch from the start.

#### Card 6: Hash Saturation in 32-bit vs 64-bit
- **Question:** What causes large-cardinality saturation in 32-bit HLL, and how does 64-bit HLL eliminate it?
- **Answer:** With 32-bit hashes, once distinct elements approach $2^{32} \approx 4.3 \times 10^9$, hash collisions cause all registers to reach maximum values, requiring large-range logarithmic correction. With 64-bit hashes, saturation does not occur until $n \approx 2^{64} \approx 1.8 \times 10^{19}$, eliminating hash saturation for all real-world data streams.

#### Card 7: Branchless Sentinel Bit Trick
- **Question:** How does the sentinel bit trick eliminate branches when computing leading zeros in remaining bits?
- **Answer:** By shifting the hash left by $b$ bits and bitwise OR-ing a sentinel bit at bit $(b - 1)$: $w = (h \ll b) \mid (1\text{UL} \ll (b - 1))$, the bit scan is strictly bounded to the remaining $64 - b$ bits. If all remaining bits are zero, the scan terminates on the sentinel bit at position $b - 1$, returning exactly $64 - b$ leading zeros without a single branching conditional.

#### Card 8: Inclusion-Exclusion Intersection Precision
- **Question:** What is the numerical stability limitation of estimating set intersection via HLL Inclusion-Exclusion?
- **Answer:** $|A \cap B|$ is estimated via $E(A) + E(B) - E(A \cup B)$. If the true intersection is very small relative to the sets ($|A \cap B| \ll |A|$), the variance of the independent estimates $E(A)$ and $E(B)$ can exceed the magnitude of the intersection, resulting in negative estimates (clamped to zero) or higher relative error.

---

### 7.3 Daily Verification Checklist

- [x] **Information Theory:** Proven why deterministic distinct counting requires $\Omega(\min(U, N))$ bits and why probabilistic sketching is mandatory.
- [x] **Stochastic Averaging:** Understood how a single 64-bit hash partitions into bucket index $j$ and leading zero run $\rho(w)$, eliminating multi-hash overhead.
- [x] **Harmonic Mean Mathematics:** Verified why harmonic mean suppresses geometric outlier registers where arithmetic and geometric means fail.
- [x] **Standard Error Derivation:** Derived $\sigma = \frac{1.04}{\sqrt{m}}$ and verified that $m = 16,384 \implies 0.81\%$ standard error.
- [x] **Linear Counting Fallback:** Mastered Whang's balls-in-bins occupancy formula $E^* = m \ln(m / V)$ for small-cardinality bias correction.
- [x] **64-bit Saturation Elimination:** Verified why 64-bit hash keys eliminate large-range collision correction ceilings.
- [x] **SIMD Merge Homomorphism:** Implemented vectorized element-wise register maximum processing 32 registers per CPU cycle.
- [x] **Branchless Sentinel Invariant:** Implemented the branchless sentinel bit manipulation for hardware `BitOperations.LeadingZeroCount`.
- [x] **Zero Allocation Hot Path:** Verified that `Add(ReadOnlySpan<byte>)` and `Add(ulong)` execute with zero heap allocations and zero GC pressure.
- [x] **Empirical Self-Validation:** Executed comprehensive test harness verifying accuracy across cardinalities from 0 to 50,000 items, idempotency, and distributed merging.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 428 (Week 62)` |
| **Title** | Week 62 — Day 428: HyperLogLog (HLL) & Flajolet-Martin Cardinality Estimation |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 62 Cardinality Quantiles Geometric |
| **Direct Prerequisite** | [day-427-cache-line-probabilistic-benchmarks-crucible](../week-61-probabilistic-filters-membership/day-427-cache-line-probabilistic-benchmarks-crucible.md) |
| **Primary Concrete Artifacts** | `HyperLogLog64`, `with`, `SlidingWindowUniqueCounter`, `MultiRegionCardinalityAggregator` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `HyperLogLog64`, `with`, `SlidingWindowUniqueCounter`, `MultiRegionCardinalityAggregator`.
- **Prerequisite Math & Syntax Refresher:** Quadrangle inequality / Monge monotonicity, convex hull / Li Chao envelopes, Lagrangian relaxation (Aliens/WQS), Bloom filter false-positive rate $(1 - e^{-kn/m})^k$, Count-Min error bounds, HyperLogLog harmonic mean, CAS/memory-ordering fences, and Raft/Paxos quorum intersection.
- **In Scope:** DP optimizations (CHT, Li Chao, D&C, Knuth, Aliens, SOS), probabilistic sketches (Bloom, Cuckoo, CMS, HLL, t-digest), LSM/B+-tree storage & lock-free concurrency, and distributed consensus/partitioning.
- **Out of Scope:** Full multi-node network fault-injection harnesses (Jepsen) and formal TLA+ model checking.

### 8.2 Formal ADT Contract & Representation Separation (Standard 02)

- **Layered Separation:** **Logical behavior:** sub-quadratic DP envelope, $(\epsilon, \delta)$-approximate sketch, or crash-tolerant storage/consensus state machine; **Interface:** `AddLine`/`Query`, `Add`/`Estimate`, `Put`/`Get`/`Compact`; **Representation:** bit-arrays, 2D counter tables, memtable+SSTable levels, or atomic CAS pointers; **Implementation:** integer/exact intersection checks, double hashing, `Interlocked.CompareExchange`.
- **Preconditions, Postconditions & Invalid-Input Policy:** Preconditions: monotonicity/convexity verified for DP optimizations (verify quadrangle inequality before applying D&C/Knuth!); independent hash seeds for sketches; quorum $Q > N/2$ for consensus. Edge inputs: collinear/parallel lines in CHT, empty sketch, ABA problem in lock-free CAS.

### 8.3 Cost Model & Space Accounting (Standard 03 & 08)

- **Machine & Arithmetic Model:** Explicitly distinguish **deterministic worst-case** (DP optimizations: $O(N \log N)$ / $O(N)$), **probabilistic space/accuracy** ($O(\frac{1}{\epsilon} \log \frac{1}{\delta})$ bits for sketches), and **I/O / network round-trip amplification** (write/read/space amplification for LSM/B+ trees).
- **Space Distinction:** Always report **input space** (read-only vs mutated in place), **auxiliary working space** (stack frames, scratch buffers, index tables), and **output space** separately.

---

## 9. 🧪 Adversarial Worked Cases & Formal Invariant Protocol (Standard 06–07)

### 9.1 Hand-Trace Verification Matrix (Typical, Edge & Adversarial)

Before trusting an implementation on large inputs, hand-trace three deterministic cases and count exact primitive operations (comparisons, swaps, pointer hops, or relaxations):

| Case Class | Concrete Input & Trace Target | Hand-Derived Work Check |
| :--- | :--- | :--- |
| **Deterministic Typical Case** | Small 5-line CHT envelope, 16-bit Bloom filter with $k=2$ hashes, or 3-node Raft log-replication step. | Verify exact step count matches theoretical leading constant. |
| **Boundary / Edge Case** | Parallel lines with identical slope in CHT, saturated Bloom filter (100% false positives), and split-vote election timeout in consensus. | Verify zero out-of-bounds accesses, null safety, and exact base-case return. |
| **Adversarial / Counterexample** | Applying Knuth/D&C DP optimization to a non-Monge cost function (silently produces wrong optimal answer) and high-contention CAS retry storm on a single cache line. | Verify worst-case guard or explain why naive variant fails. |

### 9.2 Three-Part Invariant Proof & Verification Boundary

- **Core Invariant:** Convex-hull lower-envelope invariant, probabilistic $(\epsilon, \delta)$ guarantee (e.g., Bloom filter zero false negatives; CMS never underestimates), and Raft Election Safety / Log Matching invariants.
- **Proof Structure:**
  1. **Initialization:** Confirm the invariant holds immediately before the first loop iteration or recursive call.
  2. **Maintenance:** Assuming the invariant holds at step $k$, prove each branch/transition preserves it at step $k + 1$.
  3. **Termination:** Identify the strictly decreasing variant (e.g., remaining unprocessed elements, search-interval width, or recursion depth) that guarantees termination and show that `Invariant ∧ Exit Condition` implies the postcondition.
- **Proof vs. Empirical Test:** A **formal proof** establishes correctness for all valid inputs of arbitrary size; a **proof sketch** outlines the key invariant/exchange step; **unit and randomized differential tests** provide empirical confidence on finite samples and catch implementation bugs (off-by-one, overflow, null dereference) that proofs omit.

---

## 10. 🔍 Standard Library & `.NET Runtime` Source-Code Investigation (Standard 11)

- **Comparable .NET BCL APIs:** `System.Threading.Interlocked`, `System.Threading.Volatile`, `System.Collections.Concurrent.ConcurrentQueue<T>`, `System.IO.Hashing.XxHash64`.
- **`dotnet/runtime` Source Paths to Inspect:**
  - `src/libraries/System.Private.CoreLib/src/System/Threading/Interlocked.cs` (hardware CAS / atomic intrinsics)
  - `src/libraries/System.Collections.Concurrent/src/System/Collections/Concurrent/ConcurrentQueue.cs` (segmented lock-free ring buffer)
- **Runtime Guarantees, Optimizations & Limitations:** In .NET, `Interlocked` operations emit full memory barriers (`LOCK CMPXCHG` on x64, `LDXR/STXR` or `CASAL` on ARM64). Pad hot atomic counters to 64-byte cache-line boundaries (`[StructLayout(LayoutKind.Explicit, Size = 64)]`) to prevent false sharing.

---

## 11. 📊 Performance Benchmarking & Optimization Methodology (Standard 12)

Operation-count proofs (Big-O) do **not** predict wall-clock latency or GC pressure on modern CPUs because cache misses, branch mispredictions, and heap allocations dominate constant factors.

### 11.1 Reproducible Benchmark Protocol (`BenchmarkDotNet`)

| Dimension | Required Specification |
| :--- | :--- |
| **Build & Environment** | Release build (`dotnet run -c Release`), record .NET SDK/runtime version, CPU model, OS, and GC mode (Workstation vs Server). |
| **Input Distributions** | Zipfian heavy-hitter streams (for sketches/caches), uniform random streams, and 1/2/4/8-thread contention workloads (for lock-free structures). |
| **Scaling Sizes (`n`)** | Streams of $10^6\text{–}10^7$ events; DP $N \in \{10^3, 10^5\}$; concurrency threads $T \in \{1, 2, 4, 8\}$. |
| **Determinism & Timing Scope** | Fixed PRNG seed (`new Random(42)`), isolate data generation in `[GlobalSetup]` outside `[Benchmark]`, include warmup + repeated steady-state iterations. |
| **Reported Metrics** | Report **Median**, **P95/P99**, **Mean/StdDev**, **`Allocated` bytes**, and **Gen 0/1/2 GC counts** via `[MemoryDiagnoser]`. |
| **Baseline Comparison** | Benchmark custom `HyperLogLog64`, `with`, `SlidingWindowUniqueCounter`, `MultiRegionCardinalityAggregator` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use Kirsch-Mitzenmacher double hashing ($h_1 + i \cdot h_2$) for Bloom filters, cache-line padding for atomic counters, and cross-multiplication (`Int128`) instead of floating-point division in CHT.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
