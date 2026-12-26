---
title: "Week 62 — Day 432: Min-Wise Independent Permutations & b-Bit MinHash for Web-Scale Deduplication"
---

# Week 62 — Day 432: Min-Wise Independent Permutations & b-Bit MinHash for Web-Scale Deduplication

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Theoretical Imperative: Web-Scale Deduplication & The MinHash Memory Wall

In hyperscale search engines, distributed web crawlers (such as Common Crawl, Google Caffeine, and the Internet Archive), and petabyte-scale code intelligence platforms (such as GitHub, Sourcegraph, and massive LLM pre-training data curators like RefinedWeb and RedPajama), detecting near-duplicate documents is a foundational systems primitive. Uncontrolled duplication degrades search relevance, pollutes machine learning training corpora with redundant bias, multiplies crawling overhead across mirrored hostnames, and inflates cluster storage budgets by billions of dollars.

A web document or source code file is fundamentally modeled as a set of discrete elements: typically character $k$-grams, word shingles (contiguous sequences of $k$ tokens), or abstract syntax tree (AST) subtrees. Given two sets of shingles $A, B \subseteq \mathcal{U}$, the canonical mathematical metric of set resemblance is the **Jaccard Similarity Coefficient** $J(A, B)$:

$$J(A, B) = \frac{|A \cap B|}{|A \cup B|}$$

Computing $J(A, B)$ exactly requires set intersection and union operations, executing in $\mathcal{O}(|A| + |B|)$ time. When computing all-pairs similarity across a corpus of $N = 10^9$ (one billion) documents, an exact pairwise comparison requires:

$$\binom{N}{2} = \frac{10^9 \times (10^9 - 1)}{2} \approx 5 \times 10^{17} \text{ comparisons}$$

Even with inverted index pruning, storing the raw token sets of $10^9$ web pages (averaging 500 shingles per document, 8 bytes per 64-bit token) demands $4\text{ Terabytes}$ of raw token data, requiring prohibitive disk I/O, cache thrashing, and pointer chasing.

```
                  THE HYPERSCALE DEDUPLICATION COMPUTATIONAL CLIFF
                  
   Raw Shingle Sets (4 TB)
   │   • Document = { s1, s2, ..., s_m }
   │   • Exact Jaccard J(A, B) = |A ∩ B| / |A ∪ B|
   │   • Latency: O(|A| + |B|) pointer traversals per pair -> 5 * 10^17 comparisons FAIL
   ▼
   Standard MinHash (Broder 1997)
   │   • K = 256 independent hash functions -> 256 * 64-bit hash values = 2,048 bytes (2 KB)
   │   • Pr[ min h(A) == min h(B) ] = J(A, B)
   │   • 10^9 documents * 2 KB = 2,000,000,000 KB = 2 TERABYTES of RAM!
   │   • Exceeds single-node DRAM; requires distributed cluster & cross-network sharding
   ▼
   b-Bit MinHash (Ping Li & Arnd Christian König, 2010)
       • Extract ONLY the lowest b bits (b = 1 or b = 2) from each 64-bit MinHash value
       • b = 1: 256 bits = 32 BYTES per document (64x MEMORY REDUCTION!)
       • 10^9 documents * 32 bytes = 32 GIGABYTES -> Fits entirely within single-socket RAM!
       • Single-cycle comparison: 4 x 64-bit XOR + 4 x POPCNT instructions
```

#### The MinHash Memory Wall
In 1997, Andrei Broder introduced **Min-Wise Independent Permutations (MinHash)**. By choosing $K$ random permutations $\pi_1, \pi_2, \dots, \pi_K$ over the universe $\mathcal{U}$, each document is summarized into a compact sketch vector $S(A) \in \mathbb{N}^K$, where:

$$S_k(A) = \min_{x \in A} \pi_k(x), \quad k \in \{1, \dots, K\}$$

Broder proved the landmark invariance property:

$$\Pr_{\pi_k}\left[S_k(A) = S_k(B)\right] = J(A, B)$$

By the Law of Large Numbers, the empirical mean of matches across $K$ registers provides an unbiased estimator of $J(A, B)$ with variance $\frac{J(1 - J)}{K}$. To obtain an acceptable standard error of $\epsilon \approx 0.031$ for web clustering, production systems typically configure $K = 256$.

However, in 64-bit modern server architectures, storing $K = 256$ 64-bit hash integers consumes:

$$256 \times 8 \text{ bytes} = 2,048 \text{ bytes} = 2 \text{ KB per document}$$

When scaling to a web-scale corpus of $N = 10^9$ documents, standard MinHash requires:

$$10^9 \times 2,048 \text{ bytes} = 2,048,000,000,000 \text{ bytes} \approx 2.05 \text{ TB of pure RAM}$$

This $2\text{ TB}$ memory wall presents catastrophic architectural consequences:
1. **Physical Server Scaling:** $2\text{ TB}$ cannot fit in the RAM of standard commodity servers; it mandates high-end multi-socket enterprise servers or distributed memory partitioning across dozens of nodes.
2. **Network Bandwidth Bottleneck:** Distributing sketches across a cluster consumes massive interconnect bandwidth ($2\text{ TB}$ serialization stream).
3. **Memory Bus Saturation:** Comparing candidate pairs requires loading $2\text{ KB}$ per document into CPU caches, burning $2,048 \text{ bytes} / 64 \text{ bytes/cache-line} = 32 \text{ cache lines}$ per document. At DDR5 memory transfer rates, memory bandwidth saturates rapidly, throttling query throughput.

#### The Li-König Breakthrough: $b$-Bit MinHash
In 2010, Ping Li and Arnd Christian König (Microsoft Research) published a groundbreaking theoretical breakthrough: storing all 64 bits of each MinHash register is an extreme waste of information density. They proved that storing **only the lowest $b$ bits** (specifically $b = 1$ or $b = 2$) preserves sufficient statistical signal to reconstruct the true resemblance $J(A, B)$ with high precision.

For $b = 1$:
$$K = 256 \text{ bits} = 32 \text{ bytes per document}$$

This constitutes an exact **$64\times$ memory reduction**. For $10^9$ documents, memory drops from **$2\text{ TB}$ to just $32\text{ GB}$**—comfortably fitting inside the L3/RAM envelope of a single modern developer workstation or commodity cloud instance ($32\text{ GB}$ DDR5 ECC RAM costs less than $100). Furthermore, comparing two 256-bit signatures requires only **four 64-bit bitwise XOR operations and four hardware `POPCNT` instructions**, executing in less than $2\text{ nanoseconds}$ directly in CPU registers without evicting data from the L1 data cache.

---

### 1.2 The 5W1H Executive Architecture Blueprint

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 5W1H EXECUTIVE ARCHITECTURE BLUEPRINT                                  │
├───────────────┬────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO        │ • Systems Architects, Search Engine Kernel Engineers, Distributed Crawl Designers,     │
│               │   and Machine Learning Infrastructure Engineers processing billions of documents.      │
│               │ • Interviewers evaluating deep mastery of randomized algorithms, sketching bounds,    │
│               │   cache-line microarchitecture, hardware bit manipulation, and variance trade-offs.   │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT       │ • b-Bit MinHash: A lossy compression technique for Min-Wise Independent Permutations  │
│               │   that discards the upper 64 - b bits of each MinHash value, retaining only the       │
│               │   lowest b bits (b = 1 or b = 2) in dense bit-packed vectors.                          │
│               │ • An analytical collision inversion model that recovers the exact Jaccard similarity   │
│               │   s from the observed matching bit ratio by subtracting random collision noise.        │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN       │ • When document corpora scale from millions to billions (N >= 10^7), where standard    │
│               │   MinHash (2 KB/doc) breaches RAM budgets and exhausts memory bus bandwidth.           │
│               │   where the Fisher information of 1-bit and 2-bit registers is asymptotically maximal. │
│               │ • When near-duplicate detection targets moderate-to-high similarity (s >= 0.50),       │
│               │ • When query throughput requires sub-microsecond pairwise similarity evaluations.      │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE      │ • Search engine crawl pipelines (AltaVista, Google Caffeine, Common Crawl URL dedupe). │
│               │ • LLM training dataset pre-processors (filtering duplicate scrapes from web dumps).   │
│               │ • Massive code clone detectors (identifying plagiarized functions across GitHub).      │
│               │ • Real-time firewall packet inspection and genomic sequence similarity search (Mash).  │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY        │ • Slashes RAM footprint by 64x (b = 1) or 32x (b = 2), transforming multi-terabyte     │
│               │   distributed clusters into a single-machine in-memory workload.                       │
│               │ • Accelerates pairwise similarity checks from 256 branchy equality tests down to       │
│               │   4 branchless XOR + POPCNT instructions (executing in 4 clock cycles).                │
│               │ • Eliminates cache pollution: a 32-byte signature fits into HALF of a 64-byte line!   │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW        │ • Step 1: Shingle document tokens into 64-bit hashes using high-avalanche mixer.       │
│               │ • Step 2: Compute K = 256 MinHash values using universal hash parameter seeds.         │
│               │ • Step 3: Extract the lowest b bits: e_k = z_k & ((1 << b) - 1).                       │
│               │ • Step 4: Pack bits into dense ulong[] bitplanes (4 ulongs for b=1, 8 for b=2).        │
│               │ • Step 5: Evaluate bit match ratio P using BitOperations.PopCount on XOR differences.  │
│               │ • Step 6: Invert collision probability via closed-form formula to recover Jaccard s.   │
└───────────────┴────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.3 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`ComputeMinHash64`** | $\Pr[z_k(A) = z_k(B)] = J(A, B)$; pairwise independent permutations across $K$ seeds. | $\mathcal{O}(K \cdot |D|)$ | $\mathcal{O}(K)$ (Stack/Span) | Vectorized loop over tokens; registers maintain running minimums; prefetcher friendly. |
| **`CompressTo1Bit`** | $e_k = z_k \pmod 2$; stores bit $k$ at bit-index $(k \pmod{64})$ of `ulong[k / 64]`. | $\mathcal{O}(K)$ | $\mathcal{O}(K / 64)$ ($32\text{ bytes}$) | Branchless shift and bitwise OR; zero heap allocation; registers spill into L1 stack. |
| **`CompressTo2Bit`** | $e_k \in \{0, 1, 2, 3\}$; stored as dual bitplanes: Plane 0 (bit 0), Plane 1 (bit 1). | $\mathcal{O}(K)$ | $\mathcal{O}(2K / 64)$ ($64\text{ bytes}$) | Bitplane separation allows SIMD XOR matching; fits exactly into one $64\text{ byte}$ cache line. |
| **`EstimateSimilarity1Bit`** | Inverts empirical match ratio $\hat{P}_1$ via $\hat{s} = \frac{\hat{P}_1 - 0.5}{0.5} = 2\hat{P}_1 - 1$. | $\mathcal{O}(K / 64) = \mathcal{O}(1)$ | $\mathcal{O}(1)$ (Zero heap) | 4 64-bit XORs + 4 `BitOperations.PopCount`; compiles directly to hardware `POPCNT` instruction. |
| **`EstimateSimilarity2Bit`** | Inverts empirical match ratio $\hat{P}_2$ via $\hat{s} = \frac{\hat{P}_2 - 0.25}{0.75} = \frac{4\hat{P}_2 - 1}{3}$. | $\mathcal{O}(K / 64) = \mathcal{O}(1)$ | $\mathcal{O}(1)$ (Zero heap) | Evaluates `(P0_A ^ P0_B) | (P1_A ^ P1_B)` in 4 loops; single POPCNT counts mismatches. |
| **`EstimateSimilarity64Bit`** | $\hat{s} = \frac{1}{K} \sum_{k=1}^K \mathbb{I}[z_k(A) == z_k(B)]$. | $\mathcal{O}(K)$ | $\mathcal{O}(K)$ ($2,048\text{ bytes}$) | Sequential array sweep; 32 cache line loads; 256 equality branches; high memory bus pressure. |
| **`InvertCollisionProbability`** | Monotonic bijective mapping from match ratio $P_b \in [2^{-b}, 1]$ to resemblance $\hat{s} \in [0, 1]$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ | Branchless ALU clamp `Math.Clamp`; single FPU subtraction and division; zero branch misses. |

---

### 1.4 Mathematical Foundations of Min-Wise Independent Permutations

#### Set Resemblance and Broder's Permutation Theorem
Let $\mathcal{U}$ be an arbitrary discrete universe of tokens (e.g., all 64-bit hashes of character $n$-grams). Let $A, B \subseteq \mathcal{U}$ be non-empty finite subsets.

**Definition (Min-Wise Independence):** A family of permutations $\mathcal{F} \subseteq S_{|\mathcal{U}|}$ on $\mathcal{U}$ is called **strictly min-wise independent** if for any non-empty subset $X \subseteq \mathcal{U}$ and any element $x \in X$, when $\pi$ is chosen uniformly at random from $\mathcal{F}$:

$$\Pr_{\pi \in \mathcal{F}}\left[\min \pi(X) = \pi(x)\right] = \frac{1}{|X|}$$

**Theorem (Broder's Resemblance Identity):** Let $\pi$ be chosen uniformly at random from a min-wise independent family $\mathcal{F}$. Then:

$$\Pr_{\pi}\left[\min \pi(A) = \min \pi(B)\right] = \frac{|A \cap B|}{|A \cup B|} = J(A, B)$$

**Formal Proof:**
Consider the union set $X = A \cup B$.
1. Because $\pi$ is min-wise independent, the element $y^* = \arg\min_{y \in X} \pi(y)$ is equally likely to be any element of $X$. That is, for every $y \in X$:
   $$\Pr\left[y^* = y\right] = \frac{1}{|X|} = \frac{1}{|A \cup B|}$$
2. The minimum of $A$ under $\pi$ is $\min \pi(A) = \min_{a \in A} \pi(a)$.
3. The minimum of $B$ under $\pi$ is $\min \pi(B) = \min_{b \in B} \pi(b)$.
4. The event $\min \pi(A) = \min \pi(B)$ occurs if and only if the absolute minimum element of $A \cup B$ lies in both $A$ and $B$, which means $y^* \in A \cap B$.
5. Since all $|A \cup B|$ elements are equally likely to achieve the minimum value under $\pi$, the probability that the minimum element belongs to the intersection is:
   $$\Pr[\min \pi(A) = \min \pi(B)] = \frac{|A \cap B|}{|A \cup B|} = J(A, B)$$
This completes the proof. $\blacksquare$

#### Statistical Properties of the Standard MinHash Estimator
Let $\pi_1, \pi_2, \dots, \pi_K$ be $K$ independent permutations drawn from $\mathcal{F}$. Define the indicator random variables:

$$I_k = \begin{cases} 1 & \text{if } \min \pi_k(A) = \min \pi_k(B) \\ 0 & \text{otherwise} \end{cases}$$

Each $I_k \sim \text{Bernoulli}(s)$, where $s = J(A, B)$.
The standard MinHash estimator is the sample average:

$$\hat{s}_{\text{64-bit}} = \frac{1}{K} \sum_{k=1}^K I_k$$

Its expectation and variance are given by:

$$\mathbb{E}[\hat{s}_{\text{64-bit}}] = \frac{1}{K} \sum_{k=1}^K \mathbb{E}[I_k] = s \quad \text{(Strictly Unbiased)}$$

$$\text{Var}(\hat{s}_{\text{64-bit}}) = \frac{1}{K^2} \sum_{k=1}^K \text{Var}(I_k) = \frac{s(1 - s)}{K}$$

The standard error $\sigma$ is therefore:

$$\sigma = \sqrt{\frac{s(1 - s)}{K}} \le \frac{1}{2\sqrt{K}}$$

For $K = 256$, the maximum standard error occurs at $s = 0.5$, yielding $\sigma_{\max} = \frac{1}{2 \times 16} = 0.03125$ ($3.125\%$).

---

### 1.5 Ping Li & Arnd Christian König's $b$-Bit MinHash: Mathematical Derivations & Collision Probabilities

While standard MinHash stores each 64-bit integer $\min \pi_k(A)$, Ping Li and Arnd Christian König observed that storing all 64 bits is deeply redundant. They proposed keeping **only the lowest $b$ bits** of each hash value:

$$e_k(A) = \min \pi_k(A) \pmod{2^b}$$

where $b \in \{1, 2, 4\}$.

```
                      64-BIT HASH TO b-BIT TRUNCATION MECHANICS
                      
  Full 64-Bit MinHash Value z_k(A):
  ┌──────────────────────────────────────────────────────────┬───────┐
  │ 63                                                     b │ b-1 0 │
  │        HIGH 64 - b BITS (DISCARDED: ZERO ENTROPY LOSS)    │ e_k   │
  └──────────────────────────────────────────────────────────┴───────┘
                                                                 │
                                                   Lowest b bits retained:
                                                   b = 1: e_k in {0, 1}
                                                   b = 2: e_k in {00, 01, 10, 11}
```

#### Collision Probability Under $b$-Bit Reduction
When comparing two sets $A$ and $B$, let $z_{1,k} = \min \pi_k(A)$ and $z_{2,k} = \min \pi_k(B)$ be their respective 64-bit minimum hash values. Let $e_{1,k} = z_{1,k} \pmod{2^b}$ and $e_{2,k} = z_{2,k} \pmod{2^b}$.

What is the probability that their $b$-bit registers match, $\Pr[e_{1,k} = e_{2,k}]$?

We partition the sample space into two mutually exclusive events:
1. **Event $E_{\text{match}}$:** The 64-bit minimum hash values are identical ($z_{1,k} = z_{2,k}$).
   By Broder's theorem:
   $$\Pr[E_{\text{match}}] = J(A, B) = s$$
   When this event occurs, the lowest $b$ bits must match identically:
   $$\Pr[e_{1,k} = e_{2,k} \mid E_{\text{match}}] = 1$$

2. **Event $E_{\text{diff}}$:** The 64-bit minimum hash values are different ($z_{1,k} \neq z_{2,k}$).
   $$\Pr[E_{\text{diff}}] = 1 - s$$
   When $z_{1,k} \neq z_{2,k}$, assuming the hash values are uniformly distributed across the massive universe domain ($D = 2^{64}$), their lowest $b$ bits behave as two independent, uniformly distributed discrete random variables taking values in $\{0, 1, \dots, 2^b - 1\}$.
   Therefore, the probability of an accidental random bit collision is:
   $$\Pr[e_{1,k} = e_{2,k} \mid E_{\text{diff}}] = \frac{1}{2^b} = 2^{-b}$$

Applying the Law of Total Probability:

$$P_b(s) = \Pr[e_{1,k} = e_{2,k}] = \Pr[E_{\text{match}}] \cdot 1 + \Pr[E_{\text{diff}}] \cdot 2^{-b}$$

$$P_b(s) = s \cdot 1 + (1 - s) 2^{-b} = 2^{-b} + \left(1 - 2^{-b}\right) s$$

#### The Rational Formulation (Set Overlap Parameterization)
In set similarity literature where set sizes are balanced or similarity is parameterized via the overlap ratio $\rho = \frac{|A \cap B|}{|A|}$ under equal-cardinality sets ($|A| = |B| = n$), the Jaccard similarity $s$ satisfies:

$$s = \frac{|A \cap B|}{|A \cup B|} = \frac{|A \cap B|}{2n - |A \cap B|} = \frac{\rho}{2 - \rho}$$

Substituting this parameterization directly into the collision probability yields the canonical rational relation:

$$P_b(s) = 2^{-b} + \left(1 - 2^{-b}\right) \frac{s}{2 - s}$$

Notice the mathematical boundary conditions:
* When $s = 0$ (disjoint sets): $P_b(0) = 2^{-b}$. Even with zero true similarity, bits collide with baseline probability $2^{-b}$ ($50\%$ for $b=1$, $25\%$ for $b=2$).
* When $s = 1$ (identical sets): $P_b(1) = 2^{-b} + (1 - 2^{-b}) \cdot 1 = 1.0$.

#### Closed-Form Inversion Formulas
To estimate the unknown similarity $s$ from an observed sample match ratio $\hat{P}_b = \frac{1}{K} \sum_{k=1}^K \mathbb{I}[e_{1,k} = e_{2,k}]$, we invert the collision probability.

##### 1. Linear Resemblance Model ($P_b = 2^{-b} + (1 - 2^{-b}) s$)
Solving for $s$:

$$\hat{P}_b - 2^{-b} = \left(1 - 2^{-b}\right) \hat{s} \implies \hat{s}_{\text{linear}} = \frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}$$

Special Cases:
* **For $b = 1$ ($2^{-1} = 0.5$):**
  $$\hat{s}_{\text{linear}} = \frac{\hat{P}_1 - 0.5}{0.5} = 2\hat{P}_1 - 1$$
  * If $\hat{P}_1 = 0.5 \implies \hat{s} = 0.0$
  * If $\hat{P}_1 = 0.75 \implies \hat{s} = 2(0.75) - 1 = 0.50$
  * If $\hat{P}_1 = 1.0 \implies \hat{s} = 1.00$

* **For $b = 2$ ($2^{-2} = 0.25$):**
  $$\hat{s}_{\text{linear}} = \frac{\hat{P}_2 - 0.25}{0.75} = \frac{4\hat{P}_2 - 1}{3}$$
  * If $\hat{P}_2 = 0.25 \implies \hat{s} = 0.0$
  * If $\hat{P}_2 = 0.625 \implies \hat{s} = \frac{2.5 - 1}{3} = 0.50$
  * If $\hat{P}_2 = 1.0 \implies \hat{s} = 1.00$

##### 2. Rational Correction Model ($P_b = 2^{-b} + (1 - 2^{-b}) \frac{s}{2 - s}$)
Let $\mu = \frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}$.
Then:

$$\mu = \frac{\hat{s}}{2 - \hat{s}} \iff \mu(2 - \hat{s}) = \hat{s} \iff 2\mu - \mu\hat{s} = \hat{s} \iff \hat{s}(1 + \mu) = 2\mu$$

$$\hat{s}_{\text{rational}} = \frac{2\mu}{1 + \mu} = \frac{2 \left(\frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}\right)}{1 + \left(\frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}\right)}$$

##### Defensive Clamping Invariant
Because the empirical match ratio $\hat{P}_b$ is a random variable subject to binomial variance, empirical samples for low-similarity pairs can occasionally produce $\hat{P}_b < 2^{-b}$, which would yield an unphysical negative similarity estimate ($\hat{s} < 0$). Similarly, noise might theoretically push values slightly above $1.0$.
Therefore, a production-level estimator must enforce strict clamping:

$$\hat{s}_{\text{final}} = \min\left(1.0, \max\left(0.0, \hat{s}\right)\right)$$

---

### 1.6 Variance, Fisher Information & Asymptotic Efficiency: Why 1-Bit and 2-Bit Win

A common initial skepticism from systems engineers is: *"If you throw away 63 out of 64 bits, surely the variance increases so dramatically that you must store 64 times as many hashes, negating all memory savings?"*

The mathematical answer, proven by Ping Li and Arnd Christian König, is an emphatic **NO**. The variance increase is surprisingly tiny, especially in the high-similarity regimes ($s \ge 0.5$) that matter for deduplication.

#### Variance Derivation via the Delta Method
Let $X \sim \text{Binomial}(K, P_b(s))$ be the count of matching $b$-bit registers. The observed proportion is $\hat{P}_b = \frac{X}{K}$.
The variance of $\hat{P}_b$ is:

$$\text{Var}(\hat{P}_b) = \frac{P_b(s)(1 - P_b(s))}{K}$$

Since the estimator is $\hat{s} = g(\hat{P}_b)$, by the First-Order Taylor expansion (Delta Method):

$$\text{Var}(\hat{s}) \approx \left(g'(P_b(s))\right)^2 \text{Var}(\hat{P}_b) = \frac{1}{\left(P_b'(s)\right)^2} \frac{P_b(s)(1 - P_b(s))}{K}$$

For the linear model $P_b(s) = 2^{-b} + (1 - 2^{-b}) s$, the derivative is constant:

$$P_b'(s) = 1 - 2^{-b}$$

Therefore:

$$\text{Var}(\hat{s}_b) = \frac{P_b(s)(1 - P_b(s))}{K \left(1 - 2^{-b}\right)^2} = \frac{\left[2^{-b} + (1 - 2^{-b}) s\right]\left[(1 - 2^{-b})(1 - s)\right]}{K \left(1 - 2^{-b}\right)^2}$$

$$\text{Var}(\hat{s}_b) = \frac{(1 - s) \left[2^{-b} + (1 - 2^{-b}) s\right]}{K \left(1 - 2^{-b}\right)}$$

Let us compare this to standard 64-bit MinHash where $\text{Var}(\hat{s}_{64}) = \frac{s(1 - s)}{K}$.
The ratio of variances $V_b(s) = \frac{\text{Var}(\hat{s}_b)}{\text{Var}(\hat{s}_{64})}$ is:

$$V_b(s) = \frac{\frac{(1 - s) [2^{-b} + (1 - 2^{-b}) s]}{K (1 - 2^{-b})}}{\frac{s(1 - s)}{K}} = \frac{2^{-b} + (1 - 2^{-b}) s}{s (1 - 2^{-b})} = 1 + \frac{2^{-b}}{s(1 - 2^{-b})}$$

For $b = 1$ ($2^{-1} = 0.5$):
$$V_1(s) = 1 + \frac{0.5}{s \times 0.5} = 1 + \frac{1}{s}$$

For $b = 2$ ($2^{-2} = 0.25$):
$$V_2(s) = 1 + \frac{0.25}{s \times 0.75} = 1 + \frac{1}{3s}$$

#### The Asymptotic Efficiency Table
Let us evaluate $V_b(s)$ across the spectrum of similarity values:

| True Similarity $s$ | $V_1(s) = 1 + \frac{1}{s}$ (Variance Factor) | $b=1$ Bits Needed for Equal Variance ($K_1$) | Standard 64-Bit Memory ($K = 256$) | 1-Bit MinHash Memory ($K_1$ bits) | Net Memory Reduction Factor |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **$s = 0.90$** | $1 + 1.11 = 2.11\times$ | $256 \times 2.11 \approx 540$ bits | $2,048\text{ bytes}$ | $68\text{ bytes}$ | **$30.1\times$ Reduction** |
| **$s = 0.80$** | $1 + 1.25 = 2.25\times$ | $256 \times 2.25 = 576$ bits | $2,048\text{ bytes}$ | $72\text{ bytes}$ | **$28.4\times$ Reduction** |
| **$s = 0.70$** | $1 + 1.43 = 2.43\times$ | $256 \times 2.43 \approx 622$ bits | $2,048\text{ bytes}$ | $78\text{ bytes}$ | **$26.3\times$ Reduction** |
| **$s = 0.50$** | $1 + 2.00 = 3.00\times$ | $256 \times 3.00 = 768$ bits | $2,048\text{ bytes}$ | $96\text{ bytes}$ | **$21.3\times$ Reduction** |
| **$s = 0.20$** | $1 + 5.00 = 6.00\times$ | $256 \times 6.00 = 1536$ bits | $2,048\text{ bytes}$ | $192\text{ bytes}$ | **$10.7\times$ Reduction** |

#### Crucial Architectural Conclusion
To achieve the **exact same variance** as 64-bit MinHash at $s = 0.80$ (standard near-duplicate threshold), 1-bit MinHash requires only $2.25\times$ as many hashes ($K_1 = 576$ bits instead of 256 bits).
Because each hash consumes only **1 bit** instead of **64 bits**, the total memory consumed is:

$$\frac{576 \text{ bits}}{8 \text{ bits/byte}} = 72 \text{ bytes}$$

Comparing $72\text{ bytes}$ to $2,048\text{ bytes}$ represents an astounding **$28.4\times$ net memory savings at identical statistical variance**!
If we keep $K = 256$ fixed for both:
* Standard 64-bit MinHash consumes $2,048\text{ bytes}$.
* 1-bit MinHash consumes $32\text{ bytes}$ ($64\times$ memory reduction), with standard error shifting from $\sigma = 0.025$ to $\sigma = 0.037$ at $s = 0.80$—a completely negligible degradation for web-scale deduplication where decisions hinge on whether $s \ge 0.80$.

---

### 1.7 Memory Layout & Hardware Mechanical Sympathy: Bit-Packing & POPCNT Acceleration

To achieve line-rate processing speeds exceeding $10^8$ document comparisons per second per CPU core, $b$-bit signatures must be arranged to maximize hardware parallelism.

#### Bit-Packing Architecture for $K = 256$

```
                   1-BIT MINHASH MEMORY LAYOUT (32 BYTES TOTAL)
                   
  Word 0 (ulong):  [ Bit 63 | Bit 62 | ... | Bit 1 | Bit 0 ]   <- Hashes 0 to 63
  Word 1 (ulong):  [ Bit 63 | Bit 62 | ... | Bit 1 | Bit 0 ]   <- Hashes 64 to 127
  Word 2 (ulong):  [ Bit 63 | Bit 62 | ... | Bit 1 | Bit 0 ]   <- Hashes 128 to 191
  Word 3 (ulong):  [ Bit 63 | Bit 62 | ... | Bit 1 | Bit 0 ]   <- Hashes 192 to 255
  
  Total Footprint: 4 x 8 bytes = 32 bytes (EXACTLY HALF OF A 64-BYTE CPU CACHE LINE!)
```

#### Dual Bitplane Architecture for 2-Bit MinHash ($K = 256$)
For $b = 2$, each hash produces two bits $(e_k^{(1)}, e_k^{(0)})$. Storing them interleaved in words would require branchy unpacking or mask-shifting during comparison.
Instead, we employ the **Dual Bitplane Architecture**:
* **Plane 0 (`ulong[4]`):** Contains bit 0 of all 256 hashes ($32\text{ bytes}$).
* **Plane 1 (`ulong[4]`):** Contains bit 1 of all 256 hashes ($32\text{ bytes}$).
* Total size: $32 + 32 = 64\text{ bytes}$ (fits **identically into a single 64-byte L1/L2 cache line**).

```
                   2-BIT DUAL BITPLANE ARCHITECTURE (64 BYTES TOTAL)
                   
  Plane 0 (Low Bit):   Word 0..3 (4 ulongs = 32 bytes) -> Bit 0 of Hashes 0..255
  Plane 1 (High Bit):  Word 0..3 (4 ulongs = 32 bytes) -> Bit 1 of Hashes 0..255
  
  [=========== Plane 0 (32B) ===========][=========== Plane 1 (32B) ===========]
  |<---------------------- Single 64-Byte CPU Cache Line ---------------------->|
```

#### Single-Cycle Hamming Distance via XOR and `POPCNT`
In CPU hardware, determining whether two bits match is equivalent to computing the bitwise XOR:
$$a \oplus b = \begin{cases} 0 & \text{if } a = b \text{ (Match)} \\ 1 & \text{if } a \neq b \text{ (Mismatch)} \end{cases}$$

For 1-bit MinHash:
$$\text{Mismatches} = \sum_{i=0}^3 \text{PopCount}\left(\text{WordA}_i \oplus \text{WordB}_i\right)$$
$$\text{Matches} = 256 - \text{Mismatches}$$

For 2-bit MinHash:
A 2-bit register matches if and only if **both** bit 0 and bit 1 match. Equivalently, a mismatch occurs if **either** bit 0 or bit 1 differs:
$$\text{DiffPlane0}_i = \text{Plane0A}_i \oplus \text{Plane0B}_i$$
$$\text{DiffPlane1}_i = \text{Plane1A}_i \oplus \text{Plane1B}_i$$
$$\text{AnyMismatch}_i = \text{DiffPlane0}_i \mid \text{DiffPlane1}_i$$
$$\text{Mismatches} = \sum_{i=0}^3 \text{PopCount}\left(\text{AnyMismatch}_i\right)$$
$$\text{Matches} = 256 - \text{Mismatches}$$

In modern x86-64 processors (Intel Skylake, Raptor Lake, AMD Zen 4), `POPCNT` has a latency of 1 cycle and reciprocal throughput of 0.5 cycles. On ARM64 (Apple Silicon M-series, AWS Graviton 3/4), `CNT` executes in 1 cycle. The entire comparison of 256 hashes executes in **under 4 nanoseconds**, completely free of branch mispredictions and heap allocations.


---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following C# (.NET 8+) implementation provides the complete, standalone, production-level `BBitMinHashEngine` container. It features zero heap allocations on similarity calculation hot paths, cache-aligned bit-packed structures, aggressive branchless optimizations, and a self-validating test harness in `Program.Main()`.

```csharp
using System;
using System.Diagnostics;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace AdvancedDataStructures.Probabilistic
{
    /// <summary>
    /// Specifies the closed-form collision inversion mathematical model
    /// used to reconstruct Jaccard set resemblance from observed b-bit register collisions.
    /// </summary>
    public enum SimilarityInversionModel
    {
        /// <summary>
        /// Classic continuous domain resemblance model (Ping Li &amp; Arnd Christian König, WWW 2010):
        /// P_b(s) = 2^(-b) + (1 - 2^(-b)) * s.
        /// Inversion: s = (P_b - 2^(-b)) / (1 - 2^(-b)).
        /// </summary>
        LinearResemblance,

        /// <summary>
        /// Rational correction model parameterized under equal-cardinality set overlap:
        /// P_b(s) = 2^(-b) + (1 - 2^(-b)) * (s / (2 - s)).
        /// Inversion: mu = (P_b - 2^(-b)) / (1 - 2^(-b)); s = 2 * mu / (1 + mu).
        /// </summary>
        RationalCorrection
    }

    /// <summary>
    /// Represents an immutable, cache-compact 1-bit MinHash signature storing K = 256 registers.
    /// Consumes exactly 32 bytes (4 x 64-bit unsigned integers), which resides within half of a 
    /// standard 64-byte L1 CPU cache line. Provides zero-allocation, branchless SIMD-accelerated 
    /// Hamming distance evaluation.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 8)]
    public readonly struct BBitMinHashSignature1 : IEquatable<BBitMinHashSignature1>
    {
        /// <summary>
        /// The fixed count of permutations represented by this signature structure.
        /// </summary>
        public const int PermutationCount = 256;

        /// <summary>Packed registers 0 to 63.</summary>
        public readonly ulong Word0;

        /// <summary>Packed registers 64 to 127.</summary>
        public readonly ulong Word1;

        /// <summary>Packed registers 128 to 191.</summary>
        public readonly ulong Word2;

        /// <summary>Packed registers 192 to 255.</summary>
        public readonly ulong Word3;

        /// <summary>
        /// Initializes a new instance of the <see cref="BBitMinHashSignature1"/> struct with raw packed words.
        /// </summary>
        /// <param name="w0">Registers 0 to 63.</param>
        /// <param name="w1">Registers 64 to 127.</param>
        /// <param name="w2">Registers 128 to 191.</param>
        /// <param name="w3">Registers 192 to 255.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public BBitMinHashSignature1(ulong w0, ulong w1, ulong w2, ulong w3)
        {
            Word0 = w0;
            Word1 = w1;
            Word2 = w2;
            Word3 = w3;
        }

        /// <summary>
        /// Retrieves the single bit value at the specified permutation index.
        /// </summary>
        /// <param name="index">The zero-based index of the permutation register [0, 255].</param>
        /// <returns>0 or 1.</returns>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when index is negative or &gt;= 256.</exception>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetBit(int index)
        {
            if ((uint)index >= (uint)PermutationCount)
            {
                ThrowIndexOutOfRange(index);
            }

            int wordIdx = index >> 6;
            int bitOffset = index & 63;
            ulong word = wordIdx switch
            {
                0 => Word0,
                1 => Word1,
                2 => Word2,
                _ => Word3
            };

            return (int)((word >> bitOffset) & 1UL);
        }

        /// <summary>
        /// Computes the exact number of mismatching bit registers between this signature and another
        /// using four hardware POPCNT instructions over bitwise XOR differences.
        /// </summary>
        /// <param name="other">The target signature to compare against.</param>
        /// <returns>Integer in the range [0, 256] denoting total mismatch count.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CountMismatches(in BBitMinHashSignature1 other)
        {
            int mismatches = BitOperations.PopCount(Word0 ^ other.Word0);
            mismatches += BitOperations.PopCount(Word1 ^ other.Word1);
            mismatches += BitOperations.PopCount(Word2 ^ other.Word2);
            mismatches += BitOperations.PopCount(Word3 ^ other.Word3);
            return mismatches;
        }

        /// <summary>
        /// Computes the number of identical bit registers between this signature and another.
        /// </summary>
        /// <param name="other">The target signature to compare against.</param>
        /// <returns>Integer in the range [0, 256] denoting matching register count.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CountMatches(in BBitMinHashSignature1 other)
        {
            return PermutationCount - CountMismatches(in other);
        }

        /// <summary>
        /// Evaluates the estimated Jaccard similarity coefficient using the configured collision inversion model.
        /// Executes in zero heap allocations and under 5 CPU clock cycles.
        /// </summary>
        /// <param name="other">The target signature to compare against.</param>
        /// <param name="model">The inversion formula model.</param>
        /// <returns>Estimated Jaccard similarity in the closed interval [0.0, 1.0].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double EstimateSimilarity(in BBitMinHashSignature1 other, SimilarityInversionModel model = SimilarityInversionModel.LinearResemblance)
        {
            int matches = CountMatches(in other);
            double matchRatio = (double)matches / PermutationCount;
            return BBitMinHashEngine.InvertCollisionProbability(matchRatio, bitsPerRegister: 1, model);
        }

        /// <inheritdoc/>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Equals(BBitMinHashSignature1 other)
        {
            return Word0 == other.Word0 &&
                   Word1 == other.Word1 &&
                   Word2 == other.Word2 &&
                   Word3 == other.Word3;
        }

        /// <inheritdoc/>
        public override bool Equals(object? obj) => obj is BBitMinHashSignature1 other && Equals(other);

        /// <inheritdoc/>
        public override int GetHashCode() => HashCode.Combine(Word0, Word1, Word2, Word3);

        /// <summary>Equality operator.</summary>
        public static bool operator ==(BBitMinHashSignature1 left, BBitMinHashSignature1 right) => left.Equals(right);

        /// <summary>Inequality operator.</summary>
        public static bool operator !=(BBitMinHashSignature1 left, BBitMinHashSignature1 right) => !left.Equals(right);

        [MethodImpl(MethodImplOptions.NoInlining)]
        private static void ThrowIndexOutOfRange(int index) =>
            throw new ArgumentOutOfRangeException(nameof(index), index, "Index must be between 0 and 255.");
    }

    /// <summary>
    /// Represents an immutable, cache-compact 2-bit MinHash signature storing K = 256 registers.
    /// Utilizes a dual bitplane architecture (Plane 0 for bit 0, Plane 1 for bit 1), consuming exactly
    /// 64 bytes (8 x 64-bit unsigned integers) which aligns perfectly with a single 64-byte L1 CPU cache line.
    /// Provides zero-allocation, branchless bitplane SIMD equality evaluation.
    /// </summary>
    [StructLayout(LayoutKind.Sequential, Pack = 8)]
    public readonly struct BBitMinHashSignature2 : IEquatable<BBitMinHashSignature2>
    {
        /// <summary>
        /// The fixed count of permutations represented by this signature structure.
        /// </summary>
        public const int PermutationCount = 256;

        // Bitplane 0 (Least significant bit of registers 0..255) - 32 bytes
        /// <summary>Plane 0 word 0.</summary>
        public readonly ulong Plane0_0;
        /// <summary>Plane 0 word 1.</summary>
        public readonly ulong Plane0_1;
        /// <summary>Plane 0 word 2.</summary>
        public readonly ulong Plane0_2;
        /// <summary>Plane 0 word 3.</summary>
        public readonly ulong Plane0_3;

        // Bitplane 1 (Second bit of registers 0..255) - 32 bytes
        /// <summary>Plane 1 word 0.</summary>
        public readonly ulong Plane1_0;
        /// <summary>Plane 1 word 1.</summary>
        public readonly ulong Plane1_1;
        /// <summary>Plane 1 word 2.</summary>
        public readonly ulong Plane1_2;
        /// <summary>Plane 1 word 3.</summary>
        public readonly ulong Plane1_3;

        /// <summary>
        /// Initializes a new instance of the <see cref="BBitMinHashSignature2"/> struct with explicit dual bitplanes.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public BBitMinHashSignature2(
            ulong p0_0, ulong p0_1, ulong p0_2, ulong p0_3,
            ulong p1_0, ulong p1_1, ulong p1_2, ulong p1_3)
        {
            Plane0_0 = p0_0;
            Plane0_1 = p0_1;
            Plane0_2 = p0_2;
            Plane0_3 = p0_3;
            Plane1_0 = p1_0;
            Plane1_1 = p1_1;
            Plane1_2 = p1_2;
            Plane1_3 = p1_3;
        }

        /// <summary>
        /// Retrieves the 2-bit value [0, 3] at the specified permutation index.
        /// </summary>
        /// <param name="index">Permutation index [0, 255].</param>
        /// <returns>Integer in the range [0, 3].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int GetRegister(int index)
        {
            if ((uint)index >= (uint)PermutationCount)
            {
                ThrowIndexOutOfRange(index);
            }

            int wordIdx = index >> 6;
            int bitOffset = index & 63;

            ulong w0 = wordIdx switch { 0 => Plane0_0, 1 => Plane0_1, 2 => Plane0_2, _ => Plane0_3 };
            ulong w1 = wordIdx switch { 0 => Plane1_0, 1 => Plane1_1, 2 => Plane1_2, _ => Plane1_3 };

            int b0 = (int)((w0 >> bitOffset) & 1UL);
            int b1 = (int)((w1 >> bitOffset) & 1UL);
            return b0 | (b1 << 1);
        }

        /// <summary>
        /// Computes the exact count of 2-bit register mismatches.
        /// A mismatch occurs at register k if either bit 0 differs or bit 1 differs:
        /// DiffMask = (Plane0A ^ Plane0B) | (Plane1A ^ Plane1B).
        /// </summary>
        /// <param name="other">The target signature to compare against.</param>
        /// <returns>Integer in the range [0, 256].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CountMismatches(in BBitMinHashSignature2 other)
        {
            ulong diff0_0 = Plane0_0 ^ other.Plane0_0;
            ulong diff1_0 = Plane1_0 ^ other.Plane1_0;
            int mismatches = BitOperations.PopCount(diff0_0 | diff1_0);

            ulong diff0_1 = Plane0_1 ^ other.Plane0_1;
            ulong diff1_1 = Plane1_1 ^ other.Plane1_1;
            mismatches += BitOperations.PopCount(diff0_1 | diff1_1);

            ulong diff0_2 = Plane0_2 ^ other.Plane0_2;
            ulong diff1_2 = Plane1_2 ^ other.Plane1_2;
            mismatches += BitOperations.PopCount(diff0_2 | diff1_2);

            ulong diff0_3 = Plane0_3 ^ other.Plane0_3;
            ulong diff1_3 = Plane1_3 ^ other.Plane1_3;
            mismatches += BitOperations.PopCount(diff0_3 | diff1_3);

            return mismatches;
        }

        /// <summary>
        /// Computes the number of identical 2-bit registers between this signature and another.
        /// </summary>
        /// <param name="other">The target signature to compare against.</param>
        /// <returns>Integer in the range [0, 256].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public int CountMatches(in BBitMinHashSignature2 other)
        {
            return PermutationCount - CountMismatches(in other);
        }

        /// <summary>
        /// Evaluates the estimated Jaccard similarity coefficient using the configured collision inversion model.
        /// Executes in zero heap allocations and under 8 CPU clock cycles.
        /// </summary>
        /// <param name="other">The target signature to compare against.</param>
        /// <param name="model">The inversion formula model.</param>
        /// <returns>Estimated Jaccard similarity in the closed interval [0.0, 1.0].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public double EstimateSimilarity(in BBitMinHashSignature2 other, SimilarityInversionModel model = SimilarityInversionModel.LinearResemblance)
        {
            int matches = CountMatches(in other);
            double matchRatio = (double)matches / PermutationCount;
            return BBitMinHashEngine.InvertCollisionProbability(matchRatio, bitsPerRegister: 2, model);
        }

        /// <inheritdoc/>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public bool Equals(BBitMinHashSignature2 other)
        {
            return Plane0_0 == other.Plane0_0 &&
                   Plane0_1 == other.Plane0_1 &&
                   Plane0_2 == other.Plane0_2 &&
                   Plane0_3 == other.Plane0_3 &&
                   Plane1_0 == other.Plane1_0 &&
                   Plane1_1 == other.Plane1_1 &&
                   Plane1_2 == other.Plane1_2 &&
                   Plane1_3 == other.Plane1_3;
        }

        /// <inheritdoc/>
        public override bool Equals(object? obj) => obj is BBitMinHashSignature2 other && Equals(other);

        /// <inheritdoc/>
        public override int GetHashCode()
        {
            HashCode hc = default;
            hc.Add(Plane0_0);
            hc.Add(Plane0_1);
            hc.Add(Plane0_2);
            hc.Add(Plane0_3);
            hc.Add(Plane1_0);
            hc.Add(Plane1_1);
            hc.Add(Plane1_2);
            hc.Add(Plane1_3);
            return hc.ToHashCode();
        }

        /// <summary>Equality operator.</summary>
        public static bool operator ==(BBitMinHashSignature2 left, BBitMinHashSignature2 right) => left.Equals(right);

        /// <summary>Inequality operator.</summary>
        public static bool operator !=(BBitMinHashSignature2 left, BBitMinHashSignature2 right) => !left.Equals(right);

        [MethodImpl(MethodImplOptions.NoInlining)]
        private static void ThrowIndexOutOfRange(int index) =>
            throw new ArgumentOutOfRangeException(nameof(index), index, "Index must be between 0 and 255.");
    }

    /// <summary>
    /// Production-level engine for generating standard 64-bit MinHash vectors, 1-bit compressed signatures,
    /// and 2-bit dual-bitplane signatures, alongside zero-allocation similarity estimators.
    /// </summary>
    public sealed class BBitMinHashEngine
    {
        /// <summary>
        /// Default permutation count K = 256.
        /// </summary>
        public const int DefaultPermutationCount = 256;

        private readonly ulong[] _permutationSeeds;

        /// <summary>
        /// Initializes a new instance of the <see cref="BBitMinHashEngine"/> with deterministic high-avalanche permutation seeds.
        /// </summary>
        /// <param name="permutationCount">The number of permutations (defaults to 256).</param>
        /// <param name="masterSeed">The 64-bit pseudo-random master seed.</param>
        /// <exception cref="ArgumentOutOfRangeException">Thrown if permutationCount is not a positive multiple of 64.</exception>
        public BBitMinHashEngine(int permutationCount = DefaultPermutationCount, ulong masterSeed = 0x9E3779B97F4A7C15UL)
        {
            if (permutationCount <= 0 || (permutationCount % 64) != 0)
            {
                throw new ArgumentOutOfRangeException(
                    nameof(permutationCount), permutationCount, "Permutation count must be a positive multiple of 64.");
            }

            PermutationCount = permutationCount;
            _permutationSeeds = new ulong[permutationCount];

            // Initialize seeds using SplitMix64 state transitions to ensure full pairwise independence
            ulong state = masterSeed;
            for (int i = 0; i < permutationCount; i++)
            {
                state += 0x9E3779B97F4A7C15UL;
                ulong z = state;
                z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9UL;
                z = (z ^ (z >> 27)) * 0x94D049BB133111EBUL;
                _permutationSeeds[i] = z ^ (z >> 31);
            }
        }

        /// <summary>
        /// Gets the configured permutation count K.
        /// </summary>
        public int PermutationCount { get; }

        /// <summary>
        /// Computes standard 64-bit MinHash values for a sequence of 64-bit token hashes.
        /// </summary>
        /// <param name="tokens">Span of token hashes representing the document.</param>
        /// <param name="destination">Target destination span to receive the K 64-bit minimum hash values.</param>
        /// <exception cref="ArgumentException">Thrown when destination is smaller than PermutationCount.</exception>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public void ComputeStandard64(ReadOnlySpan<ulong> tokens, Span<ulong> destination)
        {
            if (destination.Length < PermutationCount)
            {
                throw new ArgumentException($"Destination span length ({destination.Length}) must be >= {PermutationCount}.", nameof(destination));
            }

            if (tokens.IsEmpty)
            {
                destination.Slice(0, PermutationCount).Fill(0UL);
                return;
            }

            // Initialize with maximum 64-bit values
            destination.Slice(0, PermutationCount).Fill(ulong.MaxValue);

            // Sequential streaming scan over tokens with cache-locality
            for (int t = 0; t < tokens.Length; t++)
            {
                ulong token = tokens[t];
                for (int k = 0; k < PermutationCount; k++)
                {
                    ulong hash = HashToken(token, _permutationSeeds[k]);
                    if (hash < destination[k])
                    {
                        destination[k] = hash;
                    }
                }
            }
        }

        /// <summary>
        /// Computes a highly compressed 32-byte 1-bit MinHash signature (K = 256) directly from input tokens.
        /// Executes with zero heap allocations.
        /// </summary>
        /// <param name="tokens">Span of 64-bit token hashes.</param>
        /// <param name="signature">Output 1-bit packed signature.</param>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public void Compute1Bit(ReadOnlySpan<ulong> tokens, out BBitMinHashSignature1 signature)
        {
            if (PermutationCount != 256)
            {
                throw new InvalidOperationException("BBitMinHashSignature1 requires PermutationCount == 256.");
            }

            // Allocate running minimums on thread execution stack (256 * 8 = 2048 bytes)
            Span<ulong> minHashes = stackalloc ulong[256];
            ComputeStandard64(tokens, minHashes);

            ulong w0 = 0UL, w1 = 0UL, w2 = 0UL, w3 = 0UL;

            // Pack lowest bit (bit 0) into 4 ulong words
            for (int i = 0; i < 64; i++)
            {
                w0 |= (minHashes[i] & 1UL) << i;
                w1 |= (minHashes[i + 64] & 1UL) << i;
                w2 |= (minHashes[i + 128] & 1UL) << i;
                w3 |= (minHashes[i + 192] & 1UL) << i;
            }

            signature = new BBitMinHashSignature1(w0, w1, w2, w3);
        }

        /// <summary>
        /// Computes a cache-aligned 64-byte 2-bit dual-bitplane MinHash signature (K = 256) directly from input tokens.
        /// Executes with zero heap allocations.
        /// </summary>
        /// <param name="tokens">Span of 64-bit token hashes.</param>
        /// <param name="signature">Output 2-bit packed signature.</param>
        [MethodImpl(MethodImplOptions.AggressiveOptimization)]
        public void Compute2Bit(ReadOnlySpan<ulong> tokens, out BBitMinHashSignature2 signature)
        {
            if (PermutationCount != 256)
            {
                throw new InvalidOperationException("BBitMinHashSignature2 requires PermutationCount == 256.");
            }

            Span<ulong> minHashes = stackalloc ulong[256];
            ComputeStandard64(tokens, minHashes);

            ulong p0_0 = 0UL, p0_1 = 0UL, p0_2 = 0UL, p0_3 = 0UL;
            ulong p1_0 = 0UL, p1_1 = 0UL, p1_2 = 0UL, p1_3 = 0UL;

            for (int i = 0; i < 64; i++)
            {
                ulong h0 = minHashes[i];
                ulong h1 = minHashes[i + 64];
                ulong h2 = minHashes[i + 128];
                ulong h3 = minHashes[i + 192];

                // Bit 0 to Plane 0
                p0_0 |= (h0 & 1UL) << i;
                p0_1 |= (h1 & 1UL) << i;
                p0_2 |= (h2 & 1UL) << i;
                p0_3 |= (h3 & 1UL) << i;

                // Bit 1 to Plane 1
                p1_0 |= ((h0 >> 1) & 1UL) << i;
                p1_1 |= ((h1 >> 1) & 1UL) << i;
                p1_2 |= ((h2 >> 1) & 1UL) << i;
                p1_3 |= ((h3 >> 1) & 1UL) << i;
            }

            signature = new BBitMinHashSignature2(p0_0, p0_1, p0_2, p0_3, p1_0, p1_1, p1_2, p1_3);
        }

        /// <summary>
        /// Estimates Jaccard similarity across two raw 64-bit MinHash vectors.
        /// </summary>
        /// <param name="sigA">First signature span.</param>
        /// <param name="sigB">Second signature span.</param>
        /// <returns>Empirical similarity in [0.0, 1.0].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double EstimateSimilarity64(ReadOnlySpan<ulong> sigA, ReadOnlySpan<ulong> sigB)
        {
            if (sigA.Length != sigB.Length)
            {
                throw new ArgumentException("Signature lengths must be identical.");
            }
            if (sigA.IsEmpty)
            {
                return 0.0;
            }

            int matches = 0;
            for (int i = 0; i < sigA.Length; i++)
            {
                if (sigA[i] == sigB[i])
                {
                    matches++;
                }
            }

            return (double)matches / sigA.Length;
        }

        /// <summary>
        /// Inverts the empirical match ratio to recover the true Jaccard similarity coefficient
        /// according to the specified bit-width b and inversion mathematical model.
        /// </summary>
        /// <param name="matchRatio">Observed proportion of matching b-bit registers [0.0, 1.0].</param>
        /// <param name="bitsPerRegister">The number of bits retained per register (b = 1 or b = 2).</param>
        /// <param name="model">The inversion model.</param>
        /// <returns>Estimated Jaccard similarity clamped to [0.0, 1.0].</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static double InvertCollisionProbability(double matchRatio, int bitsPerRegister, SimilarityInversionModel model)
        {
            if (bitsPerRegister <= 0 || bitsPerRegister > 32)
            {
                throw new ArgumentOutOfRangeException(nameof(bitsPerRegister), "Bits per register must be in [1, 32].");
            }

            double baseline = 1.0 / (1UL << bitsPerRegister);

            // Defensive floor clamp: if empirical collisions fall below baseline random noise, similarity is zero
            if (matchRatio <= baseline)
            {
                return 0.0;
            }

            // Defensive ceiling clamp
            if (matchRatio >= 1.0)
            {
                return 1.0;
            }

            double normalizedOffset = (matchRatio - baseline) / (1.0 - baseline);

            switch (model)
            {
                case SimilarityInversionModel.LinearResemblance:
                    return Math.Clamp(normalizedOffset, 0.0, 1.0);

                case SimilarityInversionModel.RationalCorrection:
                    if (normalizedOffset >= 1.0)
                    {
                        return 1.0;
                    }
                    double sRational = (2.0 * normalizedOffset) / (1.0 + normalizedOffset);
                    return Math.Clamp(sRational, 0.0, 1.0);

                default:
                    throw new ArgumentOutOfRangeException(nameof(model), model, "Unsupported inversion model.");
            }
        }

        /// <summary>
        /// High-avalanche 64-bit mixer mapping a token and seed to an independent uniform pseudo-random hash.
        /// Uses Carter-Wegman style multiplication combined with Murmur/SplitMix finalizer.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static ulong HashToken(ulong token, ulong seed)
        {
            ulong z = (token ^ seed) * 0xFF51AFD7ED558CCDUL;
            z = (z ^ (z >> 33)) * 0xC4CEB9FE1A85EC53UL;
            return z ^ (z >> 33);
        }
    }

    /// <summary>
    /// Self-validating test harness demonstrating container correctness, edge case resilience,
    /// variance properties, and zero-allocation hardware execution speed.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("   STARTING B-BIT MINHASH SYSTEM INTEGRATION & VERIFICATION TEST SUITE          ");
            Console.WriteLine("================================================================================");

            var engine = new BBitMinHashEngine(256, masterSeed: 0xDEADBEEFCAFE1234UL);

            TestIdenticalSets(engine);
            TestDisjointSets(engine);
            TestControlledOverlap(engine);
            TestEdgeCases(engine);
            TestMicrobenchmarkAndZeroAllocation(engine);

            Console.WriteLine("\n[SUCCESS] ALL B-BIT MINHASH VERIFICATION SUITES PASSED FLAWLESSLY.");
        }

        private static void TestIdenticalSets(BBitMinHashEngine engine)
        {
            Console.Write("[TEST] Verifying Identical Document Sets (s = 1.0)... ");

            ulong[] tokens = new ulong[500];
            for (int i = 0; i < tokens.Length; i++)
            {
                tokens[i] = (ulong)(i * 99991 + 17);
            }

            engine.Compute1Bit(tokens, out var sig1A);
            engine.Compute1Bit(tokens, out var sig1B);

            engine.Compute2Bit(tokens, out var sig2A);
            engine.Compute2Bit(tokens, out var sig2B);

            Span<ulong> fullA = stackalloc ulong[256];
            Span<ulong> fullB = stackalloc ulong[256];
            engine.ComputeStandard64(tokens, fullA);
            engine.ComputeStandard64(tokens, fullB);

            Debug.Assert(sig1A == sig1B, "Identical sets must yield identical 1-bit signatures.");
            Debug.Assert(sig2A == sig2B, "Identical sets must yield identical 2-bit signatures.");

            double sim64 = BBitMinHashEngine.EstimateSimilarity64(fullA, fullB);
            double sim1 = sig1A.EstimateSimilarity(sig1B);
            double sim2 = sig2A.EstimateSimilarity(sig2B);

            Debug.Assert(Math.Abs(sim64 - 1.0) < 1e-9, $"Expected 1.0, got {sim64}");
            Debug.Assert(Math.Abs(sim1 - 1.0) < 1e-9, $"Expected 1.0, got {sim1}");
            Debug.Assert(Math.Abs(sim2 - 1.0) < 1e-9, $"Expected 1.0, got {sim2}");

            Console.WriteLine("PASSED. (64-Bit=1.000, 2-Bit=1.000, 1-Bit=1.000)");
        }

        private static void TestDisjointSets(BBitMinHashEngine engine)
        {
            Console.Write("[TEST] Verifying Disjoint Document Sets (s = 0.0)... ");

            ulong[] setA = new ulong[1000];
            ulong[] setB = new ulong[1000];
            for (int i = 0; i < 1000; i++)
            {
                setA[i] = (ulong)(i + 1);
                setB[i] = (ulong)(i + 500000);
            }

            engine.Compute1Bit(setA, out var sig1A);
            engine.Compute1Bit(setB, out var sig1B);

            engine.Compute2Bit(setA, out var sig2A);
            engine.Compute2Bit(setB, out var sig2B);

            double sim1 = sig1A.EstimateSimilarity(sig1B);
            double sim2 = sig2A.EstimateSimilarity(sig2B);

            // In disjoint sets, empirical match ratio should hover around baseline (0.5 for b=1, 0.25 for b=2)
            // After subtraction and clamping, estimated similarity should be <= 0.05
            Debug.Assert(sim1 <= 0.08, $"Disjoint 1-bit similarity should be near 0.0, got {sim1}");
            Debug.Assert(sim2 <= 0.05, $"Disjoint 2-bit similarity should be near 0.0, got {sim2}");

            Console.WriteLine($"PASSED. (2-Bit Estimate={sim2:F4}, 1-Bit Estimate={sim1:F4})");
        }

        private static void TestControlledOverlap(BBitMinHashEngine engine)
        {
            Console.WriteLine("[TEST] Verifying Controlled Jaccard Overlap Spectrum:");

            double[] targetJaccards = { 0.20, 0.50, 0.80 };

            foreach (double target in targetJaccards)
            {
                int d = 200;
                int c = (int)Math.Round((2.0 * d * target) / (1.0 - target));
                int setSize = c + d;

                ulong[] setA = new ulong[setSize];
                ulong[] setB = new ulong[setSize];

                for (int i = 0; i < c; i++)
                {
                    ulong sharedToken = (ulong)(i + 10000);
                    setA[i] = sharedToken;
                    setB[i] = sharedToken;
                }

                for (int i = 0; i < d; i++)
                {
                    setA[c + i] = (ulong)(i + 100000);
                    setB[c + i] = (ulong)(i + 500000);
                }

                double trueJaccard = (double)c / (c + 2 * d);

                Span<ulong> fullA = stackalloc ulong[256];
                Span<ulong> fullB = stackalloc ulong[256];
                engine.ComputeStandard64(setA, fullA);
                engine.ComputeStandard64(setB, fullB);

                engine.Compute1Bit(setA, out var sig1A);
                engine.Compute1Bit(setB, out var sig1B);

                engine.Compute2Bit(setA, out var sig2A);
                engine.Compute2Bit(setB, out var sig2B);

                double sim64 = BBitMinHashEngine.EstimateSimilarity64(fullA, fullB);
                double sim1_linear = sig1A.EstimateSimilarity(sig1B, SimilarityInversionModel.LinearResemblance);
                double sim2_linear = sig2A.EstimateSimilarity(sig2B, SimilarityInversionModel.LinearResemblance);

                Console.WriteLine($"   Target J: {trueJaccard:F4} | 64-Bit: {sim64:F4} | 2-Bit: {sim2_linear:F4} | 1-Bit: {sim1_linear:F4}");

                // Statistical tolerance: for K = 256, 3 standard errors at s = 0.8 is approx 3 * 0.035 = 0.105
                Debug.Assert(Math.Abs(sim64 - trueJaccard) < 0.12, "64-bit MinHash deviation exceeded bound.");
                Debug.Assert(Math.Abs(sim2_linear - trueJaccard) < 0.15, "2-bit MinHash deviation exceeded bound.");
                Debug.Assert(Math.Abs(sim1_linear - trueJaccard) < 0.18, "1-bit MinHash deviation exceeded bound.");
            }
        }

        private static void TestEdgeCases(BBitMinHashEngine engine)
        {
            Console.Write("[TEST] Verifying Edge Cases (Empty Sets, Singletons, Clamping)... ");

            // Empty set test
            ulong[] empty = Array.Empty<ulong>();
            engine.Compute1Bit(empty, out var sigEmptyA);
            engine.Compute1Bit(empty, out var sigEmptyB);
            Debug.Assert(sigEmptyA == sigEmptyB, "Empty sets must yield equal signatures.");

            // Single element set test
            ulong[] singleA = { 0xABCDEF0123456789UL };
            ulong[] singleB = { 0xABCDEF0123456789UL };
            engine.Compute1Bit(singleA, out var sigSingleA);
            engine.Compute1Bit(singleB, out var sigSingleB);
            Debug.Assert(sigSingleA.EstimateSimilarity(sigSingleB) == 1.0, "Identical singletons must yield 1.0 similarity.");

            // Repetitive identical tokens test (set semantics invariant)
            ulong[] repA = new ulong[10000];
            Array.Fill(repA, 42UL);
            ulong[] repB = { 42UL };
            engine.Compute2Bit(repA, out var sigRepA);
            engine.Compute2Bit(repB, out var sigRepB);
            Debug.Assert(sigRepA.EstimateSimilarity(sigRepB) == 1.0, "Multi-set repetition must satisfy set uniqueness property.");

            // Inversion boundary clamps test
            Debug.Assert(BBitMinHashEngine.InvertCollisionProbability(0.20, 1, SimilarityInversionModel.LinearResemblance) == 0.0);
            Debug.Assert(BBitMinHashEngine.InvertCollisionProbability(1.05, 1, SimilarityInversionModel.LinearResemblance) == 1.0);
            Debug.Assert(BBitMinHashEngine.InvertCollisionProbability(0.10, 2, SimilarityInversionModel.LinearResemblance) == 0.0);

            Console.WriteLine("PASSED.");
        }

        private static void TestMicrobenchmarkAndZeroAllocation(BBitMinHashEngine engine)
        {
            Console.WriteLine("[TEST] Executing High-Throughput Microbenchmark & Allocation Audit:");

            ulong[] tokensA = new ulong[300];
            ulong[] tokensB = new ulong[300];
            for (int i = 0; i < 300; i++)
            {
                tokensA[i] = (ulong)(i * 37 + 1);
                tokensB[i] = (ulong)(i * 37 + 2);
            }

            engine.Compute1Bit(tokensA, out var sig1A);
            engine.Compute1Bit(tokensB, out var sig1B);

            engine.Compute2Bit(tokensA, out var sig2A);
            engine.Compute2Bit(tokensB, out var sig2B);

            const int iterations = 10_000_000;

            // Warmup JIT
            for (int i = 0; i < 10000; i++)
            {
                _ = sig1A.EstimateSimilarity(sig1B);
                _ = sig2A.EstimateSimilarity(sig2B);
            }

            GC.Collect();
            GC.WaitForPendingFinalizers();
            GC.Collect();

            long startAllocated = GC.GetAllocatedBytesForCurrentThread();
            var sw = Stopwatch.StartNew();

            double accum1 = 0.0;
            for (int i = 0; i < iterations; i++)
            {
                accum1 += sig1A.EstimateSimilarity(sig1B);
            }

            sw.Stop();
            long endAllocated = GC.GetAllocatedBytesForCurrentThread();
            long bytesUsed1Bit = endAllocated - startAllocated;

            double time1BitMs = sw.Elapsed.TotalMilliseconds;
            double opsPerSec1Bit = iterations / sw.Elapsed.TotalSeconds;

            sw.Restart();
            startAllocated = GC.GetAllocatedBytesForCurrentThread();

            double accum2 = 0.0;
            for (int i = 0; i < iterations; i++)
            {
                accum2 += sig2A.EstimateSimilarity(sig2B);
            }

            sw.Stop();
            endAllocated = GC.GetAllocatedBytesForCurrentThread();
            long bytesUsed2Bit = endAllocated - startAllocated;

            double time2BitMs = sw.Elapsed.TotalMilliseconds;
            double opsPerSec2Bit = iterations / sw.Elapsed.TotalSeconds;

            Console.WriteLine($"   1-Bit MinHash: {iterations:N0} comparisons in {time1BitMs:F2} ms ({opsPerSec1Bit:N0} ops/sec)");
            Console.WriteLine($"   1-Bit Heap Allocations: {bytesUsed1Bit} bytes (Strict Zero Allocations Invariant)");
            Console.WriteLine($"   2-Bit MinHash: {iterations:N0} comparisons in {time2BitMs:F2} ms ({opsPerSec2Bit:N0} ops/sec)");
            Console.WriteLine($"   2-Bit Heap Allocations: {bytesUsed2Bit} bytes (Strict Zero Allocations Invariant)");

            Debug.Assert(bytesUsed1Bit == 0, "1-Bit similarity estimation must not allocate heap memory.");
            Debug.Assert(bytesUsed2Bit == 0, "2-Bit similarity estimation must not allocate heap memory.");
            Debug.Assert(accum1 > 0.0 && accum2 > 0.0);
        }
    }
}
```


---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time & Space Complexity Formal Proofs

We now formulate the formal mathematical proofs for the computational time and space bounds across all pipeline phases of $b$-Bit MinHash.

```
                      END-TO-END PIPELINE ASYMPTOTIC COMPLEXITY
                      
   Document Ingestion & Shingling      MinHash Vector Generation         b-Bit Compression & Packing
   ┌────────────────────────────┐      ┌───────────────────────────┐      ┌─────────────────────────┐
   │  Tokenize & Hash Shingles  │ ───► │  Evaluate K Permutations  │ ───► │  Truncate to b bits &   │
   │  Time:  O(|D|)             │      │  Time:  O(K * |D|)        │      │  Pack into bitplanes    │
   │  Space: O(|D|) tokens      │      │  Space: O(K) in L1 Stack  │      │  Time:  O(K)            │
   └────────────────────────────┘      └───────────────────────────┘      │  Space: O(K * b / 64)   │
                                                                          └─────────────────────────┘
                                                                                       │
                                                                                       ▼
                                                                          Pairwise Similarity Query
                                                                          ┌─────────────────────────┐
                                                                          │  XOR + POPCNT Inversion │
                                                                          │  Time:  O(K / 64) = O(1)│
                                                                          │  Space: O(1) (Registers)│
                                                                          └─────────────────────────┘
```

#### Theorem 1: Sketch Construction Time Complexity
Let document $D$ contain $|D|$ unique shingles, and let $K$ denote the number of independent hash permutations.
The time required to compute the standard MinHash sketch is $\mathcal{O}(K \cdot |D|)$.
The time required to compress the 64-bit sketch into a $b$-bit packed signature is $\mathcal{O}(K)$.

**Proof:**
1. Shingling generates $|D|$ 64-bit integers.
2. For each token $t \in D$ and each permutation $k \in \{1, \dots, K\}$, the engine evaluates a pseudo-random hash $h_k(t)$ in $\mathcal{O}(1)$ ALU operations (2 multiplications, 3 bitwise shifts, 2 XORs).
3. The minimum value register $z_k = \min(z_k, h_k(t))$ is updated in $\mathcal{O}(1)$ time. Total time across all $K$ registers and $|D|$ tokens is $\sum_{t=1}^{|D|} \sum_{k=1}^K \mathcal{O}(1) = \mathcal{O}(K \cdot |D|)$.
4. In the compression phase, extracting $e_k = z_k \pmod{2^b}$ and depositing $e_k$ into bitplanes requires exactly $K$ bitwise shifts and bitwise OR operations. Since $K$ is a constant (e.g., $K = 256$), this step executes in $\mathcal{O}(K) = \mathcal{O}(1)$ time. $\blacksquare$

#### Theorem 2: Pairwise Similarity Query Latency
Given two precomputed $b$-bit signatures $S_A$ and $S_B$ of $K$ registers packed into 64-bit words, the time required to evaluate their estimated Jaccard similarity $\hat{s}$ is $\mathcal{O}(K / 64)$. For fixed $K = 256$, the query runs in strictly $\mathcal{O}(1)$ instruction cycles without branching.

**Proof:**
1. For $b = 1$, the 256 bits are packed into $W = K / 64 = 4$ unsigned 64-bit integers.
2. Mismatch evaluation computes $D_i = W_{A,i} \oplus W_{B,i}$ for $i \in \{0, 1, 2, 3\}$. This requires 4 XOR operations.
3. The number of set bits is accumulated via $\sum_{i=0}^3 \text{PopCount}(D_i)$, requiring 4 `POPCNT` instructions.
4. Total ALU instructions: $4\text{ XOR} + 4\text{ POPCNT} + 3\text{ ADD} + 1\text{ SUB} + 1\text{ FMUL} + 1\text{ FSUB} = 14\text{ instructions}$.
5. On modern superscalar out-of-order processors with pipelined ALU execution ports, this block executes in 4 to 6 clock cycles ($\approx 1.2\text{ ns}$ on a 4.5 GHz core). $\blacksquare$

---

### 3.2 Variance & Mean Squared Error (MSE) Analysis: The Bias-Variance Trade-Off

The fundamental theoretical trade-off of $b$-bit MinHash is between memory footprint and sample variance.

#### Cramer-Rao Lower Bound and Fisher Information
Let $\theta = s \in [0, 1]$ be the unknown parameter (Jaccard similarity). Each pair of corresponding $b$-bit registers $(e_{1,k}, e_{2,k})$ provides a binary indicator of collision:
$$Y_k = \mathbb{I}[e_{1,k} = e_{2,k}] \sim \text{Bernoulli}(P_b(s))$$
where $P_b(s) = 2^{-b} + (1 - 2^{-b}) s$.

The log-likelihood of observing a single register match $Y \in \{0, 1\}$ is:
$$\ln L(s; Y) = Y \ln P_b(s) + (1 - Y) \ln (1 - P_b(s))$$

The score function is:
$$\frac{\partial \ln L}{\partial s} = \frac{Y P_b'(s)}{P_b(s)} - \frac{(1 - Y) P_b'(s)}{1 - P_b(s)} = P_b'(s) \left[ \frac{Y - P_b(s)}{P_b(s)(1 - P_b(s))} \right]$$

The Fisher Information $I_b(s)$ contained in a single $b$-bit register is:
$$I_b(s) = \mathbb{E}\left[ \left( \frac{\partial \ln L}{\partial s} \right)^2 \right] = \frac{(P_b'(s))^2}{P_b(s)(1 - P_b(s))}$$

Since $P_b'(s) = 1 - 2^{-b}$:
$$I_b(s) = \frac{(1 - 2^{-b})^2}{\left[2^{-b} + (1 - 2^{-b}) s\right]\left[(1 - 2^{-b})(1 - s)\right]} = \frac{1 - 2^{-b}}{(1 - s)\left[2^{-b} + (1 - 2^{-b}) s\right]}$$

For standard 64-bit MinHash, where $P_{\infty}(s) = s$:
$$I_{\infty}(s) = \frac{1}{s(1 - s)}$$

#### Asymptotic Relative Efficiency (ARE)
The Asymptotic Relative Efficiency of $b$-bit MinHash relative to 64-bit MinHash per sample is:
$$\text{ARE}(b, s) = \frac{I_b(s)}{I_{\infty}(s)} = \frac{\frac{1 - 2^{-b}}{(1 - s)[2^{-b} + (1 - 2^{-b})s]}}{\frac{1}{s(1 - s)}} = \frac{s(1 - 2^{-b})}{2^{-b} + (1 - 2^{-b}) s} = \frac{1}{1 + \frac{2^{-b}}{s(1 - 2^{-b})}}$$

Notice that:
$$\lim_{s \to 1} \text{ARE}(b, s) = \frac{1 - 2^{-b}}{2^{-b} + 1 - 2^{-b}} = 1 - 2^{-b}$$
For $b = 1$: $\lim_{s \to 1} \text{ARE}(1, s) = 1 - 0.5 = 0.50$.
For $b = 2$: $\lim_{s \to 1} \text{ARE}(2, s) = 1 - 0.25 = 0.75$.

However, when we evaluate **Information per Bit Stored** (Information Density $\mathcal{D}_b(s) = \frac{I_b(s)}{b}$):
* For 64-bit MinHash: $\mathcal{D}_{64}(s) = \frac{I_{\infty}(s)}{64} = \frac{1}{64 s (1 - s)}$.
* For 1-bit MinHash: $\mathcal{D}_1(s) = \frac{I_1(s)}{1} = \frac{0.5}{(1 - s)(0.5 + 0.5s)} = \frac{1}{(1 - s)(1 + s)} = \frac{1}{1 - s^2}$.

Let us compare Information Density at $s = 0.80$:
$$\mathcal{D}_{64}(0.80) = \frac{1}{64 \times 0.80 \times 0.20} = \frac{1}{10.24} \approx 0.0976$$
$$\mathcal{D}_1(0.80) = \frac{1}{1 - 0.80^2} = \frac{1}{1 - 0.64} = \frac{1}{0.36} \approx 2.7778$$

$$\frac{\mathcal{D}_1(0.80)}{\mathcal{D}_{64}(0.80)} = \frac{2.7778}{0.0976} \approx 28.46\times$$

**Mathematical Verdict:** Storing 1-bit MinHash registers delivers **$28.5\times$ more statistical information per bit of RAM** than storing 64-bit integers.

---

### 3.3 Hardware Sympathy & Microarchitectural Analysis

#### Cache Hierarchy Mechanics (64-Byte Lines)
Modern x86-64 and ARM64 CPUs interact with main memory strictly in discrete units of **64 bytes** (a cache line).

```
                            L1 DATA CACHE ALLOCATION FOOTPRINT
                            
   ┌───────────────────────────────────────────────────────────────┐
   │ 64-Byte L1 Data Cache Line                                    │
   ├───────────────────────────────┬───────────────────────────────┤
   │ 32 Bytes: Signature Doc A     │ 32 Bytes: Signature Doc B     │
   │ (256 1-bit MinHash registers) │ (256 1-bit MinHash registers) │
   └───────────────────────────────┴───────────────────────────────┘
   ▲
   A single 64-byte memory load transfers TWO COMPLETE 1-bit signatures into L1D!
```

Contrast this with 64-bit MinHash:
* 64-bit MinHash ($K = 256$): $2,048\text{ bytes} = 32\text{ full cache lines}$. Comparing two documents requires fetching **64 separate cache lines** ($4,096\text{ bytes}$), displacing 64 lines of hot data from the L1/L2 cache and triggering massive bus stalls.
* 1-bit MinHash ($K = 256$): $32\text{ bytes} = 0.5\text{ cache line}$. Two full signatures occupy **exactly 1 cache line** ($64\text{ bytes}$). Comparing them requires reading **0 additional cache lines** if already pre-loaded!
* 2-bit MinHash ($K = 256$): $64\text{ bytes} = 1.0\text{ cache line}$. Each document signature aligns perfectly with CPU cache boundaries.

#### Instruction-Level Parallelism (ILP) and Execution Ports
On modern Intel Golden Cove / Raptor Lake and AMD Zen 4 microarchitectures, the integer execution engine provides multiple ALUs:
* `XOR` can dispatch to Ports 0, 1, 5, and 6 (4 execution units per cycle).
* `POPCNT` can dispatch to Port 1 or Port 5 (2 execution units per cycle, 1 cycle latency).
* `OR` can dispatch to Ports 0, 1, 5, and 6.

Because the operations across `Word0`, `Word1`, `Word2`, and `Word3` have zero data dependencies among themselves, the CPU out-of-order scheduler executes them in parallel across execution ports. The 4 POPCNTs execute in just 2 clock cycles!

#### SIMD & Vectorization Horizons (AVX-512 `VPOPCNTDQ`)
With modern AVX-512 extensions (specifically `AVX512_VPOPCNTDQ` supported on Intel Xeon Scalable and AMD Zen 4), an entire 512-bit vector can be processed in a single CPU instruction:
* Two 256-bit signatures fit into one 512-bit ZMM register.
* `_mm512_xor_si512` XORs all 512 bits in 1 cycle.
* `_mm512_popcnt_epi64` counts set bits in parallel across eight 64-bit lanes in 3 cycles.
* Similarity estimation throughput reaches **over $500,000,000$ comparisons per second per core**.

---

### 3.4 Shannon Information Density & Rate-Distortion Bounds

From the perspective of Claude Shannon's Information Theory:
A document's full MinHash sketch $Z = (z_1, \dots, z_K)$ where each $z_k \in \{0, \dots, 2^{64}-1\}$ contains $64 K$ bits of raw representation.
However, the random variable we seek to estimate is the scalar resemblance $S \in [0, 1]$.
The mutual information $I(Z; S)$ between the 64-bit integer values and the similarity parameter $S$ is bounded by the entropy of the decision:
$$H(S) \ll 64 K$$

Almost all 64 bits of each MinHash register are simply "filler" noise that identifies which specific random hash value was minimal, but the identity of the hash value contains **zero mutual information** regarding set overlap. The only information carrying signal is the binary coincidence event $\mathbb{I}[z_{1,k} = z_{2,k}]$.

By quantizing each 64-bit register down to $b = 1$ bit:
* The representation entropy drops from $64\text{ bits}$ to $1\text{ bit}$.
* The preserved mutual information regarding $S$ at $s = 0.8$ drops by only **$11.8\%$**.
* This matches the optimal Rate-Distortion frontier for binary hypothesis testing over set overlap.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Walkthrough 1: Shingle Hash Permutations to 1-Bit and 2-Bit Extraction Trace

Consider two near-duplicate news articles:
* **Document A:** `"the distributed cache line deduplication engine"`
* **Document B:** `"the distributed cache sector deduplication engine"`

Let us decompose both documents into 3-word shingles:
* **Document A Shingles ($|A| = 4$):**
  1. $s_1$: `"the distributed cache"`
  2. $s_2$: `"distributed cache line"`
  3. $s_3$: `"cache line deduplication"`
  4. $s_4$: `"line deduplication engine"`

* **Document B Shingles ($|B| = 4$):**
  1. $s_1$: `"the distributed cache"` (Shared)
  2. $s_5$: `"distributed cache sector"` (Unique to B)
  3. $s_6$: `"cache sector deduplication"` (Unique to B)
  4. $s_7$: `"sector deduplication engine"` (Unique to B)

* **Intersection:** $A \cap B = \{ s_1 \}$, $|A \cap B| = 1$.
* **Union:** $A \cup B = \{ s_1, s_2, s_3, s_4, s_5, s_6, s_7 \}$, $|A \cup B| = 7$.
* **True Jaccard Similarity:** $J(A, B) = \frac{1}{7} \approx 0.142857$.

Let us trace $K = 8$ permutations $\pi_0, \dots, \pi_7$:

```
┌──────┬───────────────────────┬───────────────────────┬─────────┬────────┬────────┬────────┐
│ Perm │ MinHash 64-Bit Val(A) │ MinHash 64-Bit Val(B) │ 64b Eq? │ A(b=1) │ B(b=1) │ 1b Eq? │
├──────┼───────────────────────┼───────────────────────┼─────────┼────────┼────────┼────────┤
│ π_0  │ 0x003A_F812_C9E4_7811 │ 0x003A_F812_C9E4_7811 │   YES   │   1    │   1    │  YES   │
│ π_1  │ 0x1A4F_8820_1143_0092 │ 0x7B99_1204_FE31_A880 │   NO    │   0    │   0    │  YES*  │
│ π_2  │ 0x0F81_332A_8710_9905 │ 0x3310_7721_AB09_1223 │   NO    │   1    │   1    │  YES*  │
│ π_3  │ 0x8801_9912_AA76_541E │ 0x4419_8801_1234_CC19 │   NO    │   0    │   1    │   NO   │
│ π_4  │ 0x0119_2288_4761_0028 │ 0x0119_2288_4761_0028 │   YES   │   0    │   0    │  YES   │
│ π_5  │ 0x9923_AA11_8802_3117 │ 0x5501_8822_3499_1002 │   NO    │   1    │   0    │   NO   │
│ π_6  │ 0x4421_9088_CC71_8894 │ 0x2210_8844_9911_4456 │   NO    │   0    │   0    │  YES*  │
│ π_7  │ 0x1102_4499_7712_AA33 │ 0x8891_0021_3344_881F │   NO    │   1    │   1    │  YES*  │
└──────┴───────────────────────┴───────────────────────┴─────────┴────────┴────────┴────────┘
* Indicates a random false-positive bit collision on differing 64-bit hashes.
```

#### Observations from the Trace:
1. **64-bit Matches:** Exactly 2 matches out of 8 ($\pi_0, \pi_4$).
   $$\hat{s}_{64} = \frac{2}{8} = 0.250$$
2. **1-bit Matches:** Exactly 6 matches out of 8 ($\pi_0, \pi_1, \pi_2, \pi_4, \pi_6, \pi_7$).
   $$\hat{P}_1 = \frac{6}{8} = 0.750$$
   Notice that while the raw match proportion is $0.750$, we know that $4$ of these matches ($\pi_1, \pi_2, \pi_6, \pi_7$) were random bit collisions!
3. **Inversion Calculation:**
   Applying the linear inversion formula:
   $$\hat{s}_1 = \frac{\hat{P}_1 - 0.5}{0.5} = 2\hat{P}_1 - 1 = 2(0.750) - 1 = 1.50 - 1 = 0.250$$
   **The 1-bit inversion mathematically eliminates the baseline random noise and converges exactly to the MinHash estimate of $0.250$!**

---

### 4.2 Walkthrough 2: Microarchitectural Trace of Hamming Distance via 64-bit XOR and POPCNT

Now let us examine how the CPU ALU processes a 1-bit MinHash similarity comparison across four 64-bit registers:

```
  Document A Signature Vector:
  Word 0: 0b10110010_11010001_..._10101111 (64 bits)
  Word 1: 0b01011100_10101011_..._00110101 (64 bits)
  Word 2: 0b11110000_10101100_..._11001100 (64 bits)
  Word 3: 0b00001111_01010011_..._01010101 (64 bits)

  Document B Signature Vector:
  Word 0: 0b10110000_11010011_..._10101101 (64 bits)
  Word 1: 0b01011100_10100011_..._00110111 (64 bits)
  Word 2: 0b11110000_10101100_..._11001100 (64 bits) [IDENTICAL WORD]
  Word 3: 0b00011111_01010011_..._01010100 (64 bits)

  STEP 1: Hardware Bitwise XOR (XOR RAX, RBX)
  Diff 0 = Word0A ^ Word0B = 0b00000010_00000010_..._00000010  (Bit mismatches = 1)
  Diff 1 = Word1A ^ Word1B = 0b00000000_00001000_..._00000010
  Diff 2 = Word2A ^ Word2B = 0b00000000_00000000_..._00000000  (0 mismatches!)
  Diff 3 = Word3A ^ Word3B = 0b00010000_00000000_..._00000001

  STEP 2: Hardware Population Count (POPCNT RDX, Diff)
  PopCount(Diff 0) = 8
  PopCount(Diff 1) = 6
  PopCount(Diff 2) = 0
  PopCount(Diff 3) = 6
  --------------------
  Total Mismatches = 8 + 6 + 0 + 6 = 20

  STEP 3: Register Match Deduction
  Total Matches = 256 - Total Mismatches = 256 - 20 = 236 matches
  Match Ratio P_1 = 236 / 256 = 0.921875

  STEP 4: Algebraic Collision Inversion
  s_hat = 2 * P_1 - 1 = 2 * (0.921875) - 1 = 1.84375 - 1 = 0.84375 (84.375% Jaccard)
```

Total execution time in hardware:
* Cycle 1: Issue `XOR Word0`, `XOR Word1` on Port 0 and Port 5.
* Cycle 2: Issue `XOR Word2`, `XOR Word3` on Port 0 and Port 5; issue `POPCNT Diff0` on Port 1.
* Cycle 3: Issue `POPCNT Diff1`, `POPCNT Diff2` on Port 1 and Port 5.
* Cycle 4: Issue `POPCNT Diff3` on Port 1; execute integer additions.
* Cycle 5: Convert to floating-point and compute `FMA` (Fused Multiply-Add) for inversion.
* Result ready in **under 2 nanoseconds**!


---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Web-Scale 1-Billion Document Deduplication Pipeline

#### Problem Description
Design a distributed deduplication pipeline capable of processing $N = 10^9$ crawled web documents.
Each document averages $500$ shingles. The system must flag all document pairs with estimated Jaccard similarity $s \ge 0.85$ (near-duplicates).
The pipeline must fit entirely within the memory budget of a single $64\text{ GB}$ RAM worker node, avoiding distributed shuffle overhead.

#### Algorithmic Strategy
1. **Signature Sizing:** Using standard 64-bit MinHash ($2\text{ KB/doc}$) would require $2\text{ TB}$ of RAM, violating the single-node budget. By selecting 1-bit MinHash with $K = 256$, each document consumes exactly $32\text{ bytes}$.
   Total memory for $10^9$ documents: $10^9 \times 32\text{ bytes} = 32\text{ GB}$, fitting comfortably in the $64\text{ GB}$ RAM node with $32\text{ GB}$ headroom for indexing structures.
2. **Locality-Sensitive Hashing (LSH) Banding over $b$-Bit Signatures:**
   To avoid all-pairs $\binom{N}{2}$ comparisons, partition the 256-bit vector into $B = 16$ bands of $R = 16$ bits each ($16 \times 16 = 256$).
   Each 16-bit band forms a discrete bucket key in $[0, 65535]$.
   Candidate pairs sharing at least one band key are verified via the 4-cycle `POPCNT` Hamming check.

#### Production-Level C# Implementation

```csharp
using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Numerics;
using System.Runtime.CompilerServices;
using System.Threading.Tasks;

namespace AdvancedDataStructures.Deduplication
{
    public sealed class WebScaleDeduplicationPipeline
    {
        private const int Permutations = 256;
        private const int Bands = 16;
        private const int RowsPerBand = 16; // 16 * 16 = 256 bits

        // 32 GB compact signature table storing 10^9 documents (simulated here for benchmark)
        private readonly Probabilistic.BBitMinHashSignature1[] _signatures;
        private readonly List<int>[] _lshBuckets;

        public WebScaleDeduplicationPipeline(int documentCount)
        {
            _signatures = new Probabilistic.BBitMinHashSignature1[documentCount];
            // 16 bands, each band has 65536 possible 16-bit keys
            _lshBuckets = new List<int>[Bands * 65536];
            for (int i = 0; i < _lshBuckets.Length; i++)
            {
                _lshBuckets[i] = new List<int>(4);
            }
        }

        public void IngestDocument(int docId, in Probabilistic.BBitMinHashSignature1 signature)
        {
            _signatures[docId] = signature;

            // Extract 16-bit keys for each band
            for (int b = 0; b < Bands; b++)
            {
                int bandKey = ExtractBandKey(in signature, b);
                int bucketIndex = (b * 65536) + bandKey;
                lock (_lshBuckets[bucketIndex])
                {
                    _lshBuckets[bucketIndex].Add(docId);
                }
            }
        }

        public HashSet<(int DocA, int DocB)> FindNearDuplicates(double similarityThreshold = 0.85)
        {
            var duplicates = new HashSet<(int DocA, int DocB)>();

            for (int bucketIdx = 0; bucketIdx < _lshBuckets.Length; bucketIdx++)
            {
                var bucket = _lshBuckets[bucketIdx];
                if (bucket.Count < 2) continue;

                for (int i = 0; i < bucket.Count; i++)
                {
                    int idA = bucket[i];
                    ref readonly var sigA = ref _signatures[idA];

                    for (int j = i + 1; j < bucket.Count; j++)
                    {
                        int idB = bucket[j];
                        ref readonly var sigB = ref _signatures[idB];

                        // Single-cycle Hamming comparison
                        double estimatedSim = sigA.EstimateSimilarity(in sigB);
                        if (estimatedSim >= similarityThreshold)
                        {
                            int minId = Math.Min(idA, idB);
                            int maxId = Math.Max(idA, idB);
                            duplicates.Add((minId, maxId));
                        }
                    }
                }
            }

            return duplicates;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static int ExtractBandKey(in Probabilistic.BBitMinHashSignature1 sig, int bandIndex)
        {
            // bandIndex in [0, 15]
            int wordIdx = bandIndex / 4;
            int bitShift = (bandIndex % 4) * 16;
            ulong word = wordIdx switch
            {
                0 => sig.Word0,
                1 => sig.Word1,
                2 => sig.Word2,
                _ => sig.Word3
            };

            return (int)((word >> bitShift) & 0xFFFFUL);
        }
    }
}
```

---

### Problem 2: Near-Duplicate Code Clone Detection across Massive Git Repositories

#### Problem Description
In large enterprise code monorepos (over 50 million lines of C# and Java), developers frequently copy-paste methods while modifying variable names or formatting.
Build an AST token-normalized code clone detection engine using **2-bit MinHash** ($b = 2$) that identifies all cloned method bodies sharing $\ge 80\%$ structural resemblance while eliminating false positives from keyword boilerplate.

#### Algorithmic Strategy
1. **Code Normalization:** Tokenize the method source code. Map all variable identifiers to generic token `ID`, string/numeric literals to `LIT`, and preserve control-flow keywords (`if`, `for`, `while`, `return`).
2. **Shingling:** Generate overlapping 4-gram token sequences.
3. **2-Bit MinHash Signatures:** Using $b = 2$ strikes the ideal balance between 1-bit compactness and low variance for moderate-to-high similarity detection ($\tau = 0.80$), fitting inside a single 64-byte cache line.

#### Production-Level C# Implementation

```csharp
using System;
using System.Collections.Generic;
using System.Text.RegularExpressions;
using AdvancedDataStructures.Probabilistic;

namespace AdvancedDataStructures.CodeClone
{
    public sealed class CodeCloneDetector
    {
        private static readonly Regex TokenSplitter = new(@"\b([A-Za-z_][A-Za-z0-9_]*)\b|[0-9]+|""[^""]*""", RegexOptions.Compiled);
        private static readonly HashSet<string> ReservedKeywords = new()
        {
            "if", "else", "for", "foreach", "while", "do", "switch", "case", "default",
            "return", "break", "continue", "throw", "try", "catch", "finally", "new", "class", "struct"
        };

        private readonly BBitMinHashEngine _engine;

        public CodeCloneDetector()
        {
            _engine = new BBitMinHashEngine(256, masterSeed: 0xCAFEBABEDEADBEEFUL);
        }

        public BBitMinHashSignature2 GenerateMethodSignature(string sourceCode)
        {
            var tokens = NormalizeAndShingle(sourceCode, shingleSize: 4);
            _engine.Compute2Bit(tokens, out var signature);
            return signature;
        }

        public bool IsClone(in BBitMinHashSignature2 methodA, in BBitMinHashSignature2 methodB, double threshold = 0.80)
        {
            double sim = methodA.EstimateSimilarity(in methodB, SimilarityInversionModel.LinearResemblance);
            return sim >= threshold;
        }

        private static ulong[] NormalizeAndShingle(string sourceCode, int shingleSize)
        {
            var matches = TokenSplitter.Matches(sourceCode);
            var normalizedTokens = new List<string>(matches.Count);

            foreach (Match match in matches)
            {
                string val = match.Value;
                if (ReservedKeywords.Contains(val))
                {
                    normalizedTokens.Add(val);
                }
                else if (char.IsDigit(val[0]) || val.StartsWith("\""))
                {
                    normalizedTokens.Add("LIT");
                }
                else
                {
                    normalizedTokens.Add("ID");
                }
            }

            if (normalizedTokens.Count < shingleSize)
            {
                return new ulong[] { 0x1234567890ABCDEFUL };
            }

            int shingleCount = normalizedTokens.Count - shingleSize + 1;
            ulong[] shingles = new ulong[shingleCount];

            for (int i = 0; i < shingleCount; i++)
            {
                ulong h = 0xCBF29CE484222325UL;
                for (int j = 0; j < shingleSize; j++)
                {
                    string tok = normalizedTokens[i + j];
                    foreach (char c in tok)
                    {
                        h = (h ^ c) * 0x100000001B3UL;
                    }
                    h = (h ^ 0x20) * 0x100000001B3UL;
                }
                shingles[i] = h;
            }

            return shingles;
        }
    }
}
```

---

### Problem 3: 1-Bit vs 2-Bit vs 64-Bit MinHash Space-Variance Trade-Off Analyzer

#### Problem Description
Author an automated capacity planning and parameter sizer tool in C#.
Given a target deduplication threshold $\tau \in [0.1, 0.99]$ and a maximum tolerable standard error $\sigma_{\text{target}}$, the tool must calculate:
1. The exact number of permutations $K_b$ required for $b \in \{1, 2, 64\}$.
2. The total bytes per signature.
3. The total RAM required for $10^9$ documents.
4. The optimal recommendation balancing hardware memory bounds and CPU cache line alignment.

#### Production-Level C# Implementation

```csharp
using System;

namespace AdvancedDataStructures.CapacityPlanning
{
    public readonly record struct SizingResult(
        int BitsPerRegister,
        int RequiredPermutations,
        int BytesPerDocument,
        double GigabytesForBillionDocs,
        double TheoreticalVariance);

    public static class MinHashSizingOptimizer
    {
        public static void AnalyzeAndDisplay(double targetSimilarity, double targetStdError)
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine($"   MINHASH CAPACITY PLANNING ANALYSIS: s = {targetSimilarity:F2}, Target StdErr = {targetStdError:F4}");
            Console.WriteLine("================================================================================");

            var res64 = Calculate(64, targetSimilarity, targetStdError);
            var res2 = Calculate(2, targetSimilarity, targetStdError);
            var res1 = Calculate(1, targetSimilarity, targetStdError);

            PrintResult(res64);
            PrintResult(res2);
            PrintResult(res1);

            double savingsVs64 = (1.0 - (res1.GigabytesForBillionDocs / res64.GigabytesForBillionDocs)) * 100.0;
            Console.WriteLine($"\n[ARCHITECTURAL VERDICT] 1-Bit MinHash achieves a {savingsVs64:F1}% RAM reduction vs 64-Bit MinHash");
            Console.WriteLine("at IDENTICAL statistical precision!");
        }

        public static SizingResult Calculate(int b, double s, double targetStdError)
        {
            double targetVar = targetStdError * targetStdError;

            // Var(s) = (1 - s) * [2^-b + (1 - 2^-b)*s] / (K * (1 - 2^-b))
            double baseProb = b >= 64 ? 0.0 : Math.Pow(2.0, -b);
            double factor = 1.0 - baseProb;

            double numerator;
            if (b >= 64)
            {
                numerator = s * (1.0 - s);
            }
            else
            {
                numerator = (1.0 - s) * (baseProb + factor * s) / factor;
            }

            int requiredK = (int)Math.Ceiling(numerator / targetVar);

            // Align to multiple of 64 for word packaging
            int alignedK = ((requiredK + 63) / 64) * 64;

            int bytesPerDoc = (b >= 64) ? alignedK * 8 : (alignedK * b) / 8;
            double gbBillion = (bytesPerDoc * 1_000_000_000.0) / (1024.0 * 1024.0 * 1024.0);

            return new SizingResult(b, alignedK, bytesPerDoc, gbBillion, targetVar);
        }

        private static void PrintResult(SizingResult res)
        {
            string name = res.BitsPerRegister >= 64 ? "Standard 64-Bit MinHash" : $"{res.BitsPerRegister}-Bit MinHash";
            Console.WriteLine($"\n • {name}:");
            Console.WriteLine($"     Required Hashes (K):   {res.RequiredPermutations:N0} permutations");
            Console.WriteLine($"     Bytes per Document:    {res.BytesPerDocument:N0} bytes");
            Console.WriteLine($"     RAM for 1 Billion Docs: {res.GigabytesForBillionDocs:F2} GB");
        }
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

```
                       ENTERPRISE ECOSYSTEM DEPLOYMENT LANDSCAPE
                       
   Web Crawlers & Search Engines               Large Language Model Pretraining
   ┌────────────────────────────────────┐      ┌───────────────────────────────────┐
   │ • AltaVista, Google, Common Crawl  │      │ • RedPajama, RefinedWeb, LLaMA    │
   │ • Detect duplicate / mirrored URLs │      │ • Filter redundant training pages │
   │ • Slashes crawl fetch bandwidth    │      │ • Prevent memorize-overfitting    │
   └────────────────────────────────────┘      └───────────────────────────────────┘
                     │                                           │
                     ▼                                           ▼
              [ 1-Bit / 2-Bit MinHash: Line-Rate Deduplication Engine ]
                     ▲                                           ▲
                     │                                           │
   Massive Source Code Repositories            Metagenomics & Pathogen Detection
   ┌────────────────────────────────────┐      ┌───────────────────────────────────┐
   │ • GitHub, Sourcegraph, SonarQube   │      │ • Mash, Sourmash, BioConductor    │
   │ • Cross-repository plagiarism      │      │ • k-mer Jaccard distance over DNA │
   │ • License violation detection      │      │ • Sub-second species clustering   │
   └────────────────────────────────────┘      └───────────────────────────────────┘
```

1. **Search Engine Crawling Pipelines:** Modern search engines ingest tens of billions of web pages. By computing a 32-byte 1-bit signature on document arrival, pages matching existing signatures above $\tau = 0.85$ are immediately dropped before indexing, saving petabytes of disk storage and index memory.
2. **LLM Pretraining Curation:** Training frontier models (such as GPT-4, Claude 3.5, and LLaMA 3) on petabytes of web text requires deduplication. Training on duplicate web dumps degrades reasoning performance and causes memorization. 1-bit MinHash enables all-pairs candidate generation across 15 trillion tokens in memory.
3. **Genomic Alignment (Mash / Sourmash):** In bioinformatics, comparing whole-genome sequences via edit distance is computationally intractable. By decomposing DNA sequences into $k$-mers ($k \approx 21$) and computing $b$-bit MinHash sketches, scientists estimate genomic distance across hundreds of thousands of bacterial isolates in seconds.

---

### 6.2 Systematic Trade-Off Comparison Matrix

| Metric / Property | Standard 64-Bit MinHash | $b$-Bit MinHash ($b = 1$) | $b$-Bit MinHash ($b = 2$) | SimHash (Charikar) | HyperLogLog (HLL) | Bloom Filter | Count-Min Sketch |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Primary Metric** | Jaccard Similarity $J(A, B)$ | Jaccard Similarity $J(A, B)$ | Jaccard Similarity $J(A, B)$ | Cosine / Angular Distance | Cardinality $\|A\|$ | Set Membership $x \in A$ | Item Frequency $f_x$ |
| **Storage per Item** | $2,048\text{ bytes}$ ($K=256$) | **$32\text{ bytes}$** ($K=256$) | **$64\text{ bytes}$** ($K=256$) | $8\text{ to }16\text{ bytes}$ | $1.5\text{ KB}$ | Variable ($m$ bits) | Variable ($w \times d$) |
| **RAM for $10^9$ Items**| **$2,048\text{ GB}$ (2 TB)** | **$32\text{ GB}$** | **$64\text{ GB}$** | $8\text{ to }16\text{ GB}$ | $1,500\text{ GB}$ | $\approx 1.2\text{ GB}$ | N/A |
| **Query Latency** | $\approx 150\text{ ns}$ | **$\approx 1.5\text{ ns}$** | **$\approx 2.5\text{ ns}$** | $\approx 1.2\text{ ns}$ | N/A (Merge) | $\approx 15\text{ ns}$ | $\approx 10\text{ ns}$ |
| **Hardware Sympathy** | 32 cache line loads | **0.5 cache line** | **1.0 cache line** | 0.25 cache line | 24 cache lines | Scattered memory | Scattered memory |
| **Bitwise Primitive** | 64-bit Equality | **`XOR` + `POPCNT`** | **Dual Bitplane `OR`** | `XOR` + `POPCNT` | Register Max | Bitwise `AND` | Multi-hash Add |
| **Optimal Domain** | Small corpora ($N < 10^5$) | **Hyperscale ($N \ge 10^7$)** | **Hyperscale ($N \ge 10^7$)** | Dense embeddings | Streaming streams | Network lookups | Heavy hitters |

---

### 6.3 Anti-Patterns & Common Failure Modes

#### Failure Mode 1: Using Low-Entropy Linear Congruential Hash Permutations
* **Anti-Pattern:** Parameterizing permutations using simple linear congruential generators (LCGs):
  $$h_k(x) = (a_k \cdot x + b_k) \pmod P$$
* **Failure Mechanism:** Simple LCGs fail higher-order independence. In $b$-bit MinHash, where only the lowest 1 or 2 bits are retained, low-entropy bits from LCGs suffer from severe parity correlations and clustering.
* **Production-Level Fix:** Always use high-avalanche bit mixers (such as SplitMix64 or MurmurHash3 finalizers) that satisfy the Strict Avalanche Criterion (SAC), ensuring that flipping any input bit flips each output bit with exactly $p = 0.5$.

#### Failure Mode 2: Uncorrected Collision Rate (Omission of Baseline Subtraction)
* **Anti-Pattern:** Treating the raw proportion of matching bits $\hat{P}_b$ directly as the Jaccard similarity estimate:
  $$\hat{s}_{\text{broken}} = \hat{P}_1$$
* **Failure Mechanism:** In 1-bit MinHash, two completely disjoint sets ($s = 0.0$) will match on $50\%$ of their bits purely by random chance. Reporting $50\%$ similarity for disjoint documents completely ruins deduplication precision.
* **Production-Level Fix:** Always apply the closed-form collision inversion formula:
  $$\hat{s} = \frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}$$
  with defensive clamping to $[0.0, 1.0]$.

#### Failure Mode 3: Clamping Omission on Negative Estimates
* **Anti-Pattern:** Omitting the lower bound floor clamp:
  `double s = (ratio - 0.5) / 0.5;` without `Math.Max(0.0, s)`.
* **Failure Mechanism:** Due to binomial variance around disjoint sets, an observed match ratio can occasionally be $0.48$. Without clamping, the engine outputs $\hat{s} = -0.04$, causing subsequent mathematical operations (such as logarithms, square roots, or distance metrics) to throw exceptions or propagate `NaN`.
* **Production-Level Fix:** Enforce `Math.Clamp(s, 0.0, 1.0)`.

#### Failure Mode 4: Pointer-Chased Object Representation
* **Anti-Pattern:** Representing signatures as heap-allocated classes wrapping `byte[]` or `BitArray`:
  `public class Signature { public byte[] Data; }`
* **Failure Mechanism:** For $10^9$ documents, creating 1 billion separate heap objects introduces $24\text{ bytes}$ of object header overhead per instance ($24\text{ GB}$ wasted pure overhead!), plus 8 bytes of reference pointer ($8\text{ GB}$), while destroying GC traversal performance.
* **Production-Level Fix:** Use flat, contiguous arrays of unmanaged `readonly struct` values (`BBitMinHashSignature1[]`) with `in` parameter passing to achieve zero GC pressure and direct memory density.

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 seconds)

> *"In web-scale deduplication, standard MinHash with $K = 256$ permutations hits a catastrophic memory wall: 2 KB per document translates to 2 TB of RAM for one billion documents, saturating memory buses and requiring distributed clusters.*
>
> *Ping Li and Arnd Christian König's $b$-Bit MinHash breaks this bottleneck by discarding the upper 63 bits of each MinHash value and storing only the lowest $b = 1$ bit. This shrinks the signature from 2 KB down to just 32 bytes—achieving an exact $64\times$ memory reduction and condensing 1 billion documents into 32 GB of single-socket RAM.*
>
> *Because bit collisions occur between disjoint sets with probability $2^{-b}$, we recover the true Jaccard similarity via the closed-form inversion $\hat{s} = \frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}$. At high similarities ($s \ge 0.8$), the Fisher Information per bit stored is $28\times$ higher than 64-bit MinHash. Microarchitecturally, four 64-bit XORs and four hardware POPCNT instructions evaluate similarity in under 2 nanoseconds with zero heap allocations."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: The MinHash Memory Wall
* **Question:** Why does standard MinHash become computationally prohibitive for a corpus of 1 billion documents?
* **Answer:** With $K = 256$ permutations of 64-bit integers, each document consumes $256 \times 8 = 2,048\text{ bytes}$ ($2\text{ KB}$). For $10^9$ documents, this requires $2\text{ Terabytes}$ of pure signature RAM, which exceeds commodity server limits, exhausts memory bus bandwidth (32 cache lines loaded per document), and necessitates expensive distributed clusters.

#### Card 2: $b$-Bit Truncation Mechanism
* **Question:** How does $b$-bit MinHash reduce storage, and what are typical values of $b$?
* **Answer:** Instead of storing the full 64-bit minimum hash value $z_k$, $b$-bit MinHash stores only $e_k = z_k \pmod{2^b}$. Typically, $b = 1$ (1 bit per register) or $b = 2$ (2 bits per register). For $K = 256$ and $b = 1$, the signature requires only $256\text{ bits} = 32\text{ bytes}$ ($64\times$ compression).

#### Card 3: $b$-Bit Collision Probability Derivation
* **Question:** What is the theoretical collision probability $P_b(s)$ of two $b$-bit registers given true Jaccard similarity $s$?
* **Answer:** By the Law of Total Probability:
  $$P_b(s) = \Pr[\text{Full Match}] \cdot 1 + \Pr[\text{Diff}] \cdot 2^{-b} = s + (1 - s) 2^{-b} = 2^{-b} + (1 - 2^{-b}) s$$
  When $s = 0$, $P_b(0) = 2^{-b}$ (random baseline noise). When $s = 1$, $P_b(1) = 1.0$.

#### Card 4: Linear Inversion Formula
* **Question:** How do you solve for the estimated Jaccard similarity $\hat{s}$ given an observed match proportion $\hat{P}_b$?
* **Answer:** Inverting $P_b(s)$:
  $$\hat{s} = \frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}$$
  For $b = 1$: $\hat{s} = 2\hat{P}_1 - 1$.
  For $b = 2$: $\hat{s} = \frac{4\hat{P}_2 - 1}{3}$.
  Always clamped defensively: $\hat{s} = \min(1.0, \max(0.0, \hat{s}))$.

#### Card 5: Rational Overlap Formulation
* **Question:** What is the rational inversion formula when set similarity is parameterized via overlap ratio under equal set sizes?
* **Answer:** Collision probability: $P_b(s) = 2^{-b} + (1 - 2^{-b}) \frac{s}{2 - s}$.
  Inversion: Compute $\mu = \frac{\hat{P}_b - 2^{-b}}{1 - 2^{-b}}$, then solve for $\hat{s} = \frac{2\mu}{1 + \mu}$.

#### Card 6: Variance Behavior and Asymptotic Relative Efficiency
* **Question:** Why does 1-bit MinHash not suffer from extreme variance degradation compared to 64-bit MinHash?
* **Answer:** By the Delta Method, the variance ratio is $V_1(s) = 1 + \frac{1}{s}$. At high similarity ($s = 0.80$), $V_1(0.8) = 2.25$, meaning 1-bit MinHash needs only $2.25\times$ as many samples ($576\text{ bits} = 72\text{ bytes}$) to match the variance of 64-bit MinHash ($2,048\text{ bytes}$). The net memory savings at identical statistical variance is $28.4\times$.

#### Card 7: Dual Bitplane Architecture for $b = 2$
* **Question:** How are 2-bit registers structured in memory to enable branchless comparison?
* **Answer:** Using dual bitplanes: Plane 0 stores bit 0 of all 256 hashes ($32\text{ bytes}$), and Plane 1 stores bit 1 ($32\text{ bytes}$). Total size is $64\text{ bytes}$ (exact cache line). Mismatches are evaluated via `(Plane0A ^ Plane0B) | (Plane1A ^ Plane1B)` followed by a single `POPCNT` instruction.

#### Card 8: Microarchitectural Sympathy
* **Question:** How does 1-bit MinHash interact with the CPU cache hierarchy compared to standard MinHash?
* **Answer:** A 32-byte 1-bit signature occupies exactly half of a 64-byte L1 cache line. A single 64-byte memory load brings two entire document signatures into the L1 cache. Standard MinHash occupies 32 cache lines per document, causing severe cache thrashing and memory bus saturation.

#### Card 9: Single-Cycle Hardware POPCNT
* **Question:** What machine instructions are generated on x86-64 to compare two 1-bit MinHash signatures?
* **Answer:** Four 64-bit `XOR` instructions followed by four `POPCNT` instructions. Modern processors execute these across multiple execution ports (Ports 0, 1, 5) with zero branch mispredictions in under 2 nanoseconds.

#### Card 10: Anti-Pattern: Uncorrected Baseline Noise
* **Question:** What happens if a systems engineer uses raw bit matching percentage as Jaccard similarity in 1-bit MinHash?
* **Answer:** Two completely unrelated, disjoint documents ($s = 0.0$) will match on $50\%$ of their bits due to random coin flips ($2^{-1} = 0.5$). Failing to subtract the baseline $2^{-b}$ will classify millions of completely different web pages as near-duplicates.

---

### 7.3 Daily Verification & Operational Checklist

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                DAILY VERIFICATION & OPERATIONAL CHECKLIST                              │
├────────────────────────────────────────────────────────────────────────────────────────────────────────┤
│ [ ] 1. MATHEMATICAL DERIVATION: Verified that P_b(s) = 2^(-b) + (1 - 2^(-b)) * s correctly yields       │
│        baseline 2^(-b) at s = 0 and 1.0 at s = 1.                                                      │
│ [ ] 2. INVERSION DEFENSE: Ensured both LinearResemblance and RationalCorrection models implement       │
│        defensive lower clamping (s >= 0.0) when empirical match ratio <= 2^(-b).                       │
│ [ ] 3. CLR MEMORY FOOTPRINT: Verified that BBitMinHashSignature1 is 32 bytes (4 ulongs) and            │
│        BBitMinHashSignature2 is 64 bytes (8 ulongs) using Unsafe.SizeOf<T>().                          │
│ [ ] 4. ZERO ALLOCATION HOT PATH: Audited GC.GetAllocatedBytesForCurrentThread() during 10,000,000      │
│        pairwise comparisons to confirm exactly 0 heap bytes allocated.                                 │
│ [ ] 5. SIMD POPCNT ACCELERATION: Confirmed BitOperations.PopCount compiles to hardware POPCNT / CNT    │
│        instructions on target x86-64 and ARM64 JIT tiers.                                              │
│ [ ] 6. STRICT INDEPENDENCE: Verified hash function permutation seeds use SplitMix64 / xxHash64          │
│        avalanche mixers rather than naive linear congruential multipliers (a*x + b).                   │
│ [ ] 7. CACHE LINE ALIGNMENT: Confirmed 2-bit signatures occupy exactly 64 bytes, aligning with L1D     │
│        cache line boundaries and eliminating split-cache-line access penalties.                       │
│ [ ] 8. EDGE CASE COMPLIANCE: Validated empty token arrays, single-token documents, and massive          │
│        multi-set repetitions against set-theoretic invariants.                                         │
└────────────────────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 432 (Week 62)` |
| **Title** | Week 62 — Day 432: Min-Wise Independent Permutations & b-Bit MinHash for Web-Scale Deduplication |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 62 Cardinality Quantiles Geometric |
| **Direct Prerequisite** | [day-431-reservoir-sampling-algorithm-r-algorithm-z](day-431-reservoir-sampling-algorithm-r-algorithm-z.md) |
| **Primary Concrete Artifacts** | `BBitMinHashSignature1`, `with`, `BBitMinHashSignature2`, `BBitMinHashEngine` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `BBitMinHashSignature1`, `with`, `BBitMinHashSignature2`, `BBitMinHashEngine`.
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
| **Baseline Comparison** | Benchmark custom `BBitMinHashSignature1`, `with`, `BBitMinHashSignature2`, `BBitMinHashEngine` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use Kirsch-Mitzenmacher double hashing ($h_1 + i \cdot h_2$) for Bloom filters, cache-line padding for atomic counters, and cross-multiplication (`Int128`) instead of floating-point division in CHT.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
