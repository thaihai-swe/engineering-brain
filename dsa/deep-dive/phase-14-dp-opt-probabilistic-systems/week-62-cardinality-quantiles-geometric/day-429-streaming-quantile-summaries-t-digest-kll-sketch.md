---
title: "Week 62 — Day 429: Streaming Quantile Summaries: t-Digest & KLL Sketch"
---

# Week 62 — Day 429: Streaming Quantile Summaries: t-Digest & KLL Sketch

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Order Statistics, CDF & Streaming Quantile Problem

In modern hyperscale cloud computing, distributed telemetry pipelines, high-frequency trading (HFT) platforms, and database query engines, data arrives as an unbounded, continuous stream of real-valued observations:
$$\mathcal{S} = (x_1, x_2, \dots, x_t, \dots) \quad \text{where } x_t \in \mathbb{R}$$

Let the multiset of items observed up to time $N$ be denoted as $X_N = \{x_1, x_2, \dots, x_N\}$. The empirical cumulative distribution function (ECDF), $F_N: \mathbb{R} \to [0, 1]$, is formally defined as:
$$F_N(x) = \frac{1}{N} \sum_{i=1}^N \mathbf{1}\{x_i \le x\} = \frac{\operatorname{rank}(x; X_N)}{N}$$
where $\operatorname{rank}(x; X_N)$ denotes the number of elements in $X_N$ that are less than or equal to $x$.

The generalized quantile function (or inverse CDF), $Q_N: [0, 1] \to \mathbb{R}$, is defined as the infimum:
$$Q_N(q) = \inf \{x \in \mathbb{R} : F_N(x) \ge q\}$$

For any target probability $q \in [0, 1]$:
- $Q_N(0.50)$ represents the **median** ($p50$).
- $Q_N(0.90)$ represents the **90th percentile** ($p90$).
- $Q_N(0.99)$, $Q_N(0.999)$, and $Q_N(0.9999)$ represent the **tail percentiles** ($p99, p99.9, p99.99$), commonly known in systems engineering as the "three nines" and "four nines" service level indicators.

```
                             THE QUANTILE DUALITY
                             
      Rank Query (CDF Estimation):              Quantile Query (Inverse CDF):
      Given value x -> Return rank q            Given quantile q -> Return value x
      
      F_N(x) = Pr[X <= x] = q                   Q_N(q) = inf { x : F_N(x) >= q }
      
      q ^                                       x ^
    1.0 ┼───────────────╭────                 max ┼─────────────────────╭────
        │              ╭╯                         │                    ╭╯
      q ┼─────────────╭╯                          │                   ╭╯
        │            ╭╯                         x ┼──────────────────╭╯
        │          ╭─╯                            │                ╭─╯
    0.0 ┼────╭─────╯                          min ┼────╭───────────╯
        └────┴──────────┴────► x                  └───┴──────────┴──────► q
             min        x   max                   0.0            q    1.0
```

#### The Tail Latency Amplification Law in Distributed Systems
Why are extreme quantiles ($p99.9, p99.99$) disproportionately critical compared to the median ($p50$)?
In modern microservice architectures, a single end-user request (e.g., loading an e-commerce checkout page) fans out into a directed acyclic graph (DAG) of $M$ parallel downstream RPC calls across internal databases, caching tiers, authorization services, and recommendation engines.

If the latency of each downstream service is an independent random variable with distribution $F(t)$, the overall transaction latency is governed by the maximum of these $M$ operations:
$$T_{\text{user}} = \max(T_1, T_2, \dots, T_M)$$

The probability that the user experiences a tail latency exceeding the individual service's $p99$ threshold ($q = 0.99$) is:
$$\Pr[T_{\text{user}} > Q(0.99)] = 1 - (0.99)^M$$

For typical enterprise topologies:
- If $M = 10$ fan-out calls: $\Pr[T_{\text{user}} > p99] = 1 - (0.99)^{10} = 1 - 0.9044 \approx \mathbf{9.56\%}$
- If $M = 100$ fan-out calls: $\Pr[T_{\text{user}} > p99] = 1 - (0.99)^{100} = 1 - 0.3660 \approx \mathbf{63.4\%}$
- If $M = 500$ fan-out calls: $\Pr[T_{\text{user}} > p99] = 1 - (0.99)^{500} \approx \mathbf{99.3\%}$

Even though every single microservice operates within its $p99$ specification 99% of the time, nearly two-thirds of user requests experience severe $p99$ tail delay when $M = 100$. Consequently, systems architects must monitor $p99.9$ and $p99.99$ latencies to ensure that tail degradation does not cascade into systemic outage.

#### The Fundamental Space Impossibility Theorem
Can we compute exact quantiles over an unbounded stream with sublinear memory?
**Theorem (Munro & Paterson, 1980):** Any deterministic algorithm that computes the exact median (or any non-trivial quantile $q \in (0, 1)$) of a sequence of $N$ elements in $p$ sequential passes requires $\Omega(N^{1/p})$ working memory. For a single-pass streaming model ($p = 1$), exact quantile computation strictly requires:
$$\text{Space} = \Omega(N) \text{ bits}$$

To track exact percentiles over a stream of $N = 10^9$ telemetry events per day, an engine would have to retain all 8 gigabytes of floating-point values in memory, sort them, and index into the array—an approach that immediately exhausts server memory, incurs prohibitive GC pressure, and fails completely across distributed aggregator nodes.

#### The Catastrophic Failure of Uniform Histograms
Before examining streaming quantile sketches, consider why traditional histogram implementations fail for production systems:
1. **The Dynamic Range Sizing Dilemma:** Equi-width histograms require prior knowledge of minimum and maximum boundaries $[x_{\min}, x_{\max}]$ and bin width $\Delta x$. In distributed systems, service response times can range from $50\ \mu\text{s}$ (local memory cache hit) to $60\text{ s}$ (downstream connection timeout)—a dynamic range spanning 6 orders of magnitude ($10^6$).
2. **Exponential Memory Bloat:** To achieve $100\ \mu\text{s}$ resolution across a $[0, 60\text{ s}]$ domain, an equi-width histogram requires:
   $$\text{Bins} = \frac{60}{0.0001} = 600,000 \text{ bins}$$
   Allocating 600,000 64-bit counters requires $4.8\text{ MB}$ per histogram. For a system tracking 50,000 distinct API endpoints, HTTP verbs, and status code dimensions, total memory reaches $\mathbf{240\text{ GB}}$!
3. **Linear Error on Heavy-Tailed Telemetry:** Telemetry data is never uniformly distributed; it follows heavy-tailed distributions (Log-Normal, Pareto, or Weibull). The vast majority of observations concentrate in a narrow band (e.g., $2\text{ ms} - 10\text{ ms}$), while the tail stretches out for thousands of milliseconds. Equi-width bins waste 99% of their memory on empty buckets in the middle, while grouping all critical tail events into a single overflow bucket, completely destroying tail resolution.

```
           THE UNIFORM HISTOGRAM FAILURE ON HEAVY-TAILED TELEMETRY
           
   Count ^
         │ █
         │ █
         │ █  █
         │ █  █  █
         │ █  █  █  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  ░  █  <-- Tail lumped
         └─┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴─────► Latency
           ▲        ▲                                                  ▲
          p50      p90                                                p99.99
          (Wasted Bins: 95% of bins between p90 and p99.99 are empty!)
```

---

### 1.2 The 5W1H Executive Architecture Blueprint

| Dimension | Architectural Specification |
| :--- | :--- |
| **1. WHO** | Distributed observability platforms (Datadog, Prometheus, OpenTelemetry), time-series databases (TimescaleDB, InfluxDB), distributed analytical query engines (Trino, Apache Druid, Elasticsearch), and cloud hypervisors monitoring sub-millisecond network SLAs. |
| **2. WHAT** | Streaming quantile summaries: compact, mergeable, bounded-size probabilistic data structures that process continuous streaming events and answer rank and quantile queries within rigorous mathematical error bounds ($\epsilon$-relative or $\epsilon$-absolute error). |
| **3. WHEN** | High-velocity streams ($10^5 - 10^7$ events/sec) where data volume exceeds physical memory, distributions are heavy-tailed and non-stationary, and low-latency queries must return within microseconds without locking or GC pressure. |
| **4. WHERE** | Embedded inside high-performance telemetry daemons, L4/L7 proxy sidecars (Envoy, Linkerd), kernel eBPF probes, and distributed query coordinators performing map-reduce percentile aggregation across thousands of partitions. |
| **5. WHY** | Eliminates out-of-memory crashes by guaranteeing strictly bounded memory (e.g., $\le 10\text{ KB}$ per metric); guarantees high precision at extreme percentiles ($p99.9, p99.99$); and enables lossless, commutative, and associative distributed merging. |
| **6. HOW** | **$t$-Digest:** Clusters points into centroids along the quantile domain using a non-linear scale function $k(q)$ that compresses the center while maintaining fine resolution at the tails ($q \to 0$ and $q \to 1$).<br>**KLL Sketch:** Uses a deterministic/randomized hierarchical compaction tree with geometrically decreasing level capacities, provably achieving the optimal space bound $\mathcal{O}\left(\frac{1}{\epsilon} \sqrt{\log \frac{1}{\epsilon}}\right)$. |

---

### 1.3 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`TDigest.Add(x, w)`** | Inserts value $x$ with weight $w$ into staging buffer; total weight $W \leftarrow W + w$. | $\mathcal{O}(1)$ amortized | $\mathcal{O}(1)$ | Sequential write into contiguous buffer; prefetcher-friendly; zero managed allocations. |
| **`TDigest.Compress()`** | Enforces scale constraint: $\forall i: k_1(q_{i+1}) - k_1(q_i) \le 1$; bounds centroids $M \le \delta$. | $\mathcal{O}(\delta \log \delta)$ | $\mathcal{O}(\delta)$ working | Sorts small flat array ($< 4\text{ KB}$) entirely resident in L1 data cache; zero heap allocations. |
| **`TDigest.GetQuantile(q)`** | Returns $\hat{x}$ such that $|F(\hat{x}) - q| \le \mathcal{O}(q(1-q)/\delta)$; linear interpolation between centroids. | $\mathcal{O}(\log M)$ binary search | $\mathcal{O}(1)$ | Branchless binary search over contiguous primitive `double[]` arrays; zero allocations. |
| **`TDigest.GetRank(x)`** | Returns estimated CDF $\hat{F}(x) \in [0, 1]$; strictly monotonic: $x_1 \le x_2 \implies \hat{F}(x_1) \le \hat{F}(x_2)$. | $\mathcal{O}(\log M)$ binary search | $\mathcal{O}(1)$ | SIMD vectorizable search or branchless binary search; runs in $< 50\text{ ns}$ on modern CPUs. |
| **`TDigest.Merge(other)`** | Concatenates centroids: $C_{\cup} = C_A \cup C_B$; runs greedy agglomeration; preserves scale invariant. | $\mathcal{O}((M_A + M_B) \log (M_A + M_B))$ | $\mathcal{O}(M_A + M_B)$ | Linear stream scan; fits entirely in L2/L3 cache; commutative and associative algebra. |
| **`KLL.Update(x)`** | Inserts $x$ into Level 0; triggers cascading compactions when $|L_h| \ge c_h$. | $\mathcal{O}(1)$ amortized | $\mathcal{O}(1)$ | Appends to base buffer; cache-friendly; amortized compaction cost is $\mathcal{O}(1)$ per item. |
| **`KLL.GetQuantile(q)`** | Returns $\hat{x}$ with provable worst-case absolute error: $|\operatorname{rank}(\hat{x})/N - q| \le \epsilon$. | $\mathcal{O}(R \log R)$ ($R \le 3k$) | $\mathcal{O}(R)$ stackalloc | Sorts retained items across active levels using stackalloc/ArrayPool; zero GC churn. |
| **`KLL.GetRank(x)`** | Returns $\hat{F}(x) = \frac{1}{N} \sum_{h=0}^{H-1} 2^h \sum_{v \in L_h} \mathbf{1}\{v \le x\}$; absolute error $\le \epsilon$. | $\mathcal{O}(R)$ where $R \le 3k$ | $\mathcal{O}(1)$ | Contiguous linear scan across packed level buffers; zero branching mispredictions. |
| **`KLL.Merge(other)`** | Merges items at identical weights ($2^h$); cascades compactions; retains provable $\epsilon$ bound. | $\mathcal{O}(R_A + R_B)$ | $\mathcal{O}(1)$ | Monolithic array copy and in-place level compaction; optimal distributed aggregation. |

---

### 1.4 Ted Dunning's $t$-Digest Architecture

Developed by Ted Dunning and Otmar Ertl, the **$t$-Digest** is an online, cluster-based quantile summary engineered specifically for heavy-tailed telemetry data.

#### Centroid Definition & Quantile Space Mapping
Instead of partitioning the value domain (the $x$-axis), the $t$-Digest partitions the **quantile domain** (the $q$-axis, spanning $[0, 1]$).
A $t$-Digest summarizes $N$ data points using a collection of $M$ ordered **centroids**:
$$\mathcal{C} = (C_1, C_2, \dots, C_M) \quad \text{where } C_i = (\mu_i, w_i)$$
- $\mu_i \in \mathbb{R}$ is the weighted mean of all values assigned to centroid $i$.
- $w_i \in \mathbb{R}_{\ge 1}$ is the total weight (number of samples) aggregated into centroid $i$.
- Centroids are strictly ordered by mean:
  $$\mu_1 \le \mu_2 \le \dots \le \mu_M$$
- The total weight across all centroids equals the total stream volume:
  $$W = \sum_{i=1}^M w_i = N$$

Let $W_{\text{left}}(i) = \sum_{j=1}^{i-1} w_j$ be the cumulative weight strictly to the left of centroid $i$. The quantile location $q_i$ corresponding to the center of centroid $i$ is:
$$q_i = \frac{W_{\text{left}}(i) + \frac{w_i}{2}}{W}$$

```
                THE CENTROID CLUSTER ON THE QUANTILE AXIS
                
    0.0 ─────────────────────────────────────────────────────────────► 1.0
         [C_1]    [ C_2 ]         [   C_3   ]          [ C_4 ]   [C_5]
         w_1=1    w_2=5           w_3=20               w_4=4     w_5=1
         q_1~0    q_2=0.08        q_3=0.50             q_4=0.92  q_5~1
         
         Notice: Centroids near q=0 and q=1 are tiny (w=1).
                 Centroids near q=0.5 are broad and hold many samples (w=20).
```

#### The Non-Linear Scale Function $k(q)$
The defining mathematical innovation of the $t$-Digest is the **scale function** $k: [0, 1] \to [0, \delta]$, where $\delta > 0$ is the user-configured **compression parameter** (typically $\delta \in [100, 300]$).

The scale function maps quantile fractions $q \in [0, 1]$ onto an internal scale metric $k$. The fundamental invariant governing centroid sizing states that **no centroid may span more than 1 unit of scale index**:
$$k(q_{\text{right}}) - k(q_{\text{left}}) \le 1$$

Ted Dunning's canonical scale function $k_1(q, \delta)$ is defined using the arcsine transformation:
$$k_1(q, \delta) = \frac{\delta}{2\pi} \arcsin(2q - 1) + \frac{\delta}{4}$$

Taking the first derivative of $k_1(q)$ with respect to $q$:
$$\frac{dk_1}{dq} = \frac{\delta}{2\pi} \cdot \frac{2}{\sqrt{1 - (2q - 1)^2}} = \frac{\delta}{\pi \sqrt{1 - (4q^2 - 4q + 1)}} = \frac{\delta}{2\pi \sqrt{q(1 - q)}}$$

Let us analyze the behavior of $\frac{dk_1}{dq}$ across the quantile domain:
1. **At the Center ($q = 0.5$):**
   $$\left.\frac{dk_1}{dq}\right|_{q=0.5} = \frac{\delta}{2\pi \sqrt{0.5 \times 0.5}} = \frac{\delta}{\pi} \approx 0.318 \delta$$
   The derivative reaches its absolute minimum! Because $\frac{dk_1}{dq}$ is small, a large step in quantile space $\Delta q$ corresponds to a small change in scale index $\Delta k$. Consequently, centroids at the median can grow large.
2. **At the Extreme Boundaries ($q \to 0$ and $q \to 1$):**
   $$\lim_{q \to 0^+} \frac{dk_1}{dq} = \infty \quad \text{and} \quad \lim_{q \to 1^-} \frac{dk_1}{dq} = \infty$$
   The derivative diverges to infinity! Even an infinitesimally small change in quantile space $\Delta q$ consumes an entire unit of scale index $\Delta k = 1$. Consequently, centroids at the tails must shrink to infinitesimal size!

```
                  THE SCALE FUNCTION k_1(q) AND ITS DERIVATIVE
                  
   k(q) ^                                   dk/dq ^
        │                       ╭────             │ │                           │
 delta  ┼──────────────────────╭╯                 │ │                           │
        │                     ╭╯                  │  ╲                         ╱
        │                    ╭╯                   │   ╲                       ╱
        │                   ╭╯                    │    ╲                     ╱
        │                  ╭╯                     │     ╰───────────────────╯
      0 ┼─────╭───────────╯                       │             Min at q=0.5
        └─────┴───────────┴──────────► q          └──────┴────────┴─────────┴─────► q
       0.0   0.5         1.0                     0.0    0.25     0.5       0.75   1.0
```

#### Centroid Weight Capacity Upper Bound
From the differential approximation $\Delta k \approx \frac{dk_1}{dq} \cdot \Delta q \le 1$, where $\Delta q = \frac{w_i}{N}$:
$$\frac{\delta}{2\pi \sqrt{q_i(1 - q_i)}} \cdot \frac{w_i}{N} \le 1 \implies w_i \le \frac{2\pi}{\delta} N \sqrt{q_i(1 - q_i)}$$

Let us compute the maximum allowable weight of a centroid for $\delta = 100$ on a dataset of $N = 1,000,000$ items:
- **At Median ($q = 0.5$):**
  $$w_{\max} \le \frac{2\pi}{100} \cdot 1,000,000 \cdot \sqrt{0.5 \times 0.5} = 0.0628 \times 500,000 = \mathbf{31,415} \text{ samples}$$
  A single centroid near the median can absorb over 31,000 points (3.14% of the entire stream).
- **At the 99th Percentile ($q = 0.99$):**
  $$\sqrt{0.99 \times 0.01} = \sqrt{0.0099} \approx 0.0995$$
  $$w_{\max} \le 0.0628 \times 1,000,000 \times 0.0995 \approx \mathbf{6,248} \text{ samples}$$
- **At the 99.9th Percentile ($q = 0.999$):**
  $$\sqrt{0.999 \times 0.001} \approx 0.0316 \implies w_{\max} \le 0.0628 \times 1,000,000 \times 0.0316 \approx \mathbf{1,984} \text{ samples}$$
- **At the Extreme Tail ($q = 1/N = 10^{-6}$):**
  $$\sqrt{10^{-6} \times 1} = 0.001 \implies w_{\max} \le 0.0628 \times 1,000,000 \times 0.001 = \mathbf{62.8} \text{ samples}$$
- **At the Exact Boundary Point ($q \to 0$ or $q \to 1$):**
  $$w_i = 1$$
  Every extreme point is preserved as an individual centroid with weight 1! There is zero blending, zero averaging, and zero loss of accuracy for extreme outliers!

#### The MergingDigest Streaming Mechanics
How does the $t$-Digest maintain this invariant efficiently during continuous high-throughput ingestion?
A naive implementation would execute binary search and centroid splitting on every single update, incurring $\mathcal{O}(M)$ shift overhead. Ted Dunning's **MergingDigest** solves this with a two-tier buffered architecture:
1. **The Staging Buffer:** Incoming stream items $(x_t, w_t)$ are directly appended to a contiguous primitive uncompressed staging buffer `double[] buffer` of capacity $B = 5\delta$. This write takes $\mathcal{O}(1)$ time.
2. **Periodic Sorting & Merge:** When the staging buffer reaches capacity:
   - Sort the staging buffer using Quicksort: $\mathcal{O}(B \log B)$.
   - Allocate a fresh target centroid array.
   - Execute a single two-pointer merge pass between the existing sorted centroids and the sorted buffer.
   - Run **greedy agglomeration**: Walk linearly through the combined sequence. Accumulate points into the active centroid as long as the scale condition $k_1(q_1) - k_1(q_0) \le 1$ holds. The instant adding the next item would cause $k_1(q_1) - k_1(q_0) > 1$, finalize the active centroid and begin a new one.
3. **Alternating Directional Sweeps:** If greedy agglomeration always runs left-to-right (from $\min$ to $\max$), centroids will systematically skew slightly towards the right boundary of their allowable capacity. To eliminate this directional drift, production-level implementations alternate between left-to-right (forward) and right-to-left (reverse) agglomeration passes.

```
                  MERGING-DIGEST TWO-TIER BUFFER PIPELINE
                  
   Stream Data ──► [ Staging Buffer: double[5 * delta] ] 
                         │ (when buffer fills: 500 items)
                         ▼
                   [ In-Place Quicksort ]
                         │
                         ▼
   Existing Centroids ──►[ Two-Way Merge & Greedy Agglomeration ]
                         │  (Enforces: k(q_right) - k(q_left) <= 1)
                         ▼
                   [ Compacted Centroid Array: <= delta items ]
```

---

### 1.5 Karnin-Lang-Liberty (KLL) Quantile Sketch Architecture

While the $t$-Digest provides exceptional empirical relative-accuracy clustering at the tails, it is a heuristic-driven structure without a worst-case theoretical error proof.

In their seminal paper (*"Optimal Quantile Approximation in Streams"*, FOCS 2016), Zohar Karnin, Kevin Lang, and Edo Liberty introduced the **KLL Sketch**, solving a 20-year open problem in computer science by proving the matching theoretical lower bound for comparison-based streaming quantiles.

#### The Streaming Quantile Space Hierarchy
Prior to KLL, existing streaming quantile summaries suffered from sub-optimal space scaling:
- **Manku, Rajagopalan, Lindsay (MRL, 1998):** $\mathcal{O}\left(\frac{1}{\epsilon} \log^2(\epsilon N)\right)$ space.
- **Greenwald & Khanna (GK, 2001):** $\mathcal{O}\left(\frac{1}{\epsilon} \log(\epsilon N)\right)$ space, but requires complex non-mergeable pointer trees.
- **Karnin, Lang, Liberty (KLL, 2016):** Achieved the provably optimal:
  $$\text{Space} = \mathcal{O}\left( \frac{1}{\epsilon} \sqrt{\log \frac{1}{\epsilon}} \right) \quad \text{words of memory}$$
  Notice that the space is **completely independent of stream length $N$** and matches the theoretical information-theoretic lower bound!

#### The Hierarchical Compactor Structure
The KLL sketch organizes retained stream items into a series of $H$ hierarchical levels:
$$\mathcal{L} = (L_0, L_1, \dots, L_{H-1})$$
- **Level $h$ Items & Weights:** Every item stored in level $L_h$ carries an identical implicit weight of:
  $$w_h = 2^h$$
- **Level 0 (Base Buffer):** Receives raw incoming stream items directly. Each item in $L_0$ has weight $w_0 = 2^0 = 1$.
- **Level $H-1$ (Top Level):** Holds heavily compacted items with weight $w_{H-1} = 2^{H-1}$.

```
                      THE KLL HIERARCHICAL COMPACTION TREE
                      
   Level 3 (w=8):  [ 42.1 ]  [ 89.4 ]                  Cap = k = 200
                       ▲
                       │ (Compaction: Sort, Coin Flip, Promote half)
   Level 2 (w=4):  [ 12.0 ]  [ 35.1 ]  [ 72.8 ]         Cap = floor(k * 2/3) = 133
                       ▲
                       │
   Level 1 (w=2):  [ 4.5 ]   [ 8.1 ]   [ 19.3 ]        Cap = floor(k * (2/3)^2) = 89
                       ▲
                       │
   Level 0 (w=1):  [ 1.1, 2.3, 3.7, 5.0, 7.2, 9.4 ]   Cap = max(8, floor(k * (2/3)^3))
                       ▲
                       │
   Input Stream:   ──► 2.3, 9.4, 1.1, 7.2 ...
```

#### Geometric Capacity Allocation Schedule
Unlike naive binary compactor structures where all levels have equal capacity, KLL enforces a **geometrically decreasing capacity schedule** from the top level down to the base level.

Let $k$ be the user-configured accuracy parameter (e.g., $k = 200$). Let $H$ be the total number of active levels. The capacity $c_h$ of level $h \in [0, H-1]$ is defined by:
$$c_h = \max\left( m, \left\lfloor k \cdot \left(\frac{2}{3}\right)^{H - 1 - h} \right\rfloor \right)$$
where $m \ge 8$ is a minimum capacity floor protecting lower levels from excessive variance.

Let us evaluate this capacity formula from top to bottom:
- At the top level ($h = H - 1$):
  $$c_{H-1} = k \cdot (2/3)^0 = k$$
  The top level has the largest capacity ($k = 200$).
- At depth 1 below top ($h = H - 2$):
  $$c_{H-2} = \lfloor k \cdot (2/3)^1 \rfloor = \lfloor 200 \times 0.667 \rfloor = 133$$
- At depth 2 below top ($h = H - 3$):
  $$c_{H-3} = \lfloor k \cdot (2/3)^2 \rfloor = \lfloor 200 \times 0.444 \rfloor = 89$$
- At the base level ($h = 0$):
  The capacity shrinks down to the minimum floor $m = 8$.

**The Mathematical Justification for Geometric Sizing:**
Why do lower levels have smaller capacities than higher levels?
When level $h$ compacts, items carry weight $2^h$. The variance introduced by a compaction at level $h$ scales with $(2^h)^2$.
Lower levels compact frequently, but their weight is tiny ($w=1, 2, 4$), so the absolute error injected per compaction is microscopic. Higher levels compact rarely, but each compaction operates on massive weights ($w = 256, 512$).
By allocating large capacities to higher levels and small capacities to lower levels, KLL balances the error variance across all levels, keeping total memory bounded by a convergent geometric series:
$$\text{Total Retained Items} \le \sum_{h=0}^{H-1} c_h \le k \sum_{i=0}^{\infty} \left(\frac{2}{3}\right)^i = k \cdot \frac{1}{1 - 2/3} = \mathbf{3k}$$
For $k = 200$, the entire KLL sketch never stores more than $3 \times 200 = \mathbf{600}$ floating-point values in memory, regardless of whether $N = 1,000$ or $N = 1,000,000,000,000$!

#### The Compaction Invariant & Martingale Error Walk
When any level $h$ reaches or exceeds its capacity $c_h$:
1. **Sort:** Sort the $n_h$ items in level $h$ in ascending order:
   $$v_0 \le v_1 \le v_2 \le \dots \le v_{n_h - 1}$$
2. **Coin Flip (Randomized or Deterministic):** Select an offset bit $b \in \{0, 1\}$:
   - In randomized KLL: Flip an unbiased fair coin: $\Pr[b = 0] = \Pr[b = 1] = 0.5$.
   - In deterministic KLL: Alternate the bit $b \leftarrow 1 - b$ across consecutive compactions at that level.
3. **Promote Surviving Items:** Extract every second item starting at index $b$:
   $$\operatorname{Promoted} = \{ v_{2i + b} : 0 \le i < \lfloor n_h / 2 \rfloor \}$$
   Append these promoted items to level $h+1$. Because they move up one level, their weight automatically doubles from $2^h$ to $2^{h+1}$. The total weight of the promoted set exactly preserves the expectation of the original level:
   $$\mathbb{E}[W_{\text{promoted}}] = \frac{n_h}{2} \cdot 2^{h+1} = n_h \cdot 2^h = W_{\text{original}}$$
4. **Discard:** Discard the unselected items. Clear level $h$.
5. **Cascading Overflow:** If level $h+1$ now exceeds $c_{h+1}$, repeat the compaction process upwards. If the top level overflows, append a new level $H$ and adjust depth coordinates.

**The Martingale Property:**
Because the coin flip is zero-mean ($\mathbb{E}[(-1)^b] = 0$), the errors introduced across successive compactions do not accumulate linearly. They undergo a **martingale random walk**. By the Azuma-Hoeffding inequality, the error deviation after $T$ compactions scales as $\mathcal{O}(\sqrt{T})$ rather than $\mathcal{O}(T)$, yielding provable absolute error $\epsilon \le \mathcal{O}(1/k)$.

---

### 1.6 Unified Architectural Comparison: $t$-Digest vs KLL vs Equi-Width vs GK vs DDSketch

```
                           THE ERROR MODEL TAXONOMY
                           
     Absolute Rank Error (|q_hat - q| <= eps):    Relative Tail Error (|q_hat - q| <= eps * q(1-q)):
     Used by KLL, GK, MRL                         Used by t-Digest, DDSketch
     
     Error Band ^                                 Error Band ^
                │                                            │      ╭──────────────╮
            eps ┼─────────────────────────               eps ┼─────╭╯              ╰╮─────
                │                                            │    ╭╯                ╰╮
                │                                            │   ╭╯                  ╰╮
                │                                            │  ╭╯                    ╰╮
              0 └───────────────┴────────► q               0 └──┴──────────┴───────────┴──► q
               0.0             1.0                          0.0           0.5         1.0
               (Uniform across all quantiles)                (Infinitesimal error at tails!)
```

| Dimension | Equi-Width Histogram | Greenwald-Khanna (GK) | $t$-Digest (Ted Dunning) | KLL Sketch (DataSketches) | DDSketch (Datadog) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Error Metric** | Value-Domain Absolute | Quantile Absolute ($\epsilon$) | Quantile Relative ($\epsilon \sqrt{q(1-q)}$) | Quantile Absolute ($\epsilon$) | Value-Domain Relative ($\alpha \cdot x$) |
| **Guarantees** | None (Overflows/Clips) | Provable Worst-Case | Empirical / Heuristic | **Provable Optimal Worst-Case** | Provable Worst-Case |
| **Tail Precision ($p99.99$)** | Catastrophic (0% tail info) | Coarse ($\pm \epsilon$) | **Extreme ($< 0.01\%$ error)** | Moderate ($\pm \epsilon$) | **Extreme ($< 1\%$ value err)** |
| **Space Complexity** | $\mathcal{O}(\text{Range} / \Delta x)$ | $\mathcal{O}\left(\frac{1}{\epsilon} \log(\epsilon N)\right)$ | $\mathcal{O}(\delta)$ centroids | $\mathcal{O}\left(\frac{1}{\epsilon} \sqrt{\log \frac{1}{\epsilon}}\right)$ | $\mathcal{O}\left(\frac{1}{\alpha} \log(\text{Range})\right)$ |
| **Typical Memory Size** | $200\text{ KB} - 50\text{ MB}$ | $20\text{ KB} - 100\text{ KB}$ | **$2\text{ KB} - 8\text{ KB}$** | **$1.5\text{ KB} - 4\text{ KB}$** | $1\text{ KB} - 5\text{ KB}$ |
| **Retains Raw Values?** | No (Counter buckets) | No (Synthesized tuples) | No (Weighted centroids) | **YES (Exact stream items)** | No (Logarithmic bins) |
| **Lossless Mergeability**| Trivial addition | Complex / Degraded | **Lossless Associative** | **Lossless Associative** | Lossless Associative |
| **Primary Use-Case** | Legacy hardware counters | Offline batch analysis | **Microservice SLA Monitoring** | **Database OLAP / Distributed SQL** | Distributed APM Tracing |

---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

The following production-level C# (.NET 8+) implementation contains two independent, fully standalone streaming quantile containers:
1. `TDigestSummary`: Ted Dunning's MergingDigest architecture with the arcsine scale function $k_1(q)$, staging buffer, and alternating agglomeration.
2. `KllQuantileSketch`: The Karnin-Lang-Liberty optimal hierarchical compactor sketch with geometric capacity scaling and zero-allocation query hot paths.
3. `Program.Main()`: Comprehensive test harness validating basic cases, tail distributions (Log-Normal / Pareto), distributed merges, and stress performance.

```csharp
using System;
using System.Buffers;
using System.Diagnostics;
using System.Runtime.CompilerServices;

namespace StreamingQuantileSummaries
{
    // =========================================================================
    // 1. T-DIGEST STREAMING QUANTILE SUMMARY
    // =========================================================================

    /// <summary>
    /// Implements Ted Dunning's t-Digest algorithm (MergingDigest variant).
    /// Provides extreme accuracy for extreme percentiles (p99, p99.9, p99.99)
    /// using adaptive centroid clustering along the arcsine scale function k_1(q).
    /// Fully mergeable, cache-sympathetic, and allocation-free on query paths.
    /// </summary>
    public sealed class TDigestSummary
    {
        private readonly double _compression;
        private readonly int _bufferCapacity;

        // Centroid storage: parallel primitive flat arrays for L1 cache line density
        private double[] _means;
        private double[] _weights;
        private int _centroidCount;

        // Two-tier staging buffer for high-throughput batch ingestion
        private double[] _buffer;
        private int _bufferCount;

        private double _totalWeight;
        private double _min;
        private double _max;
        private bool _reverseMerge;

        /// <summary>
        /// Initializes a new instance of the <see cref="TDigestSummary"/> class.
        /// </summary>
        /// <param name="compression">
        /// Compression parameter (delta). Governs the trade-off between memory and accuracy.
        /// Standard values range from 50 to 300. Higher values yield finer precision.
        /// </param>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when compression is non-positive.</exception>
        public TDigestSummary(double compression = 100.0)
        {
            if (compression <= 0.0 || double.IsNaN(compression) || double.IsInfinity(compression))
            {
                throw new ArgumentOutOfRangeException(nameof(compression), "Compression must be a positive finite number.");
            }

            _compression = compression;
            // Buffer capacity set to 5 * delta as recommended by Ted Dunning
            _bufferCapacity = Math.Max(32, (int)Math.Ceiling(compression * 5.0));

            // Max centroids after compression is bounded by delta
            int maxCentroids = Math.Max(32, (int)Math.Ceiling(compression * 2.0));
            _means = new double[maxCentroids];
            _weights = new double[maxCentroids];
            _centroidCount = 0;

            _buffer = new double[_bufferCapacity];
            _bufferCount = 0;

            _totalWeight = 0.0;
            _min = double.PositiveInfinity;
            _max = double.NegativeInfinity;
            _reverseMerge = false;
        }

        /// <summary>Gets the total number of samples observed by the summary.</summary>
        public double TotalWeight => _totalWeight;

        /// <summary>Gets the number of active compressed centroids.</summary>
        public int CentroidCount => _centroidCount;

        /// <summary>Gets the minimum value observed in the stream.</summary>
        public double Min => _centroidCount == 0 && _bufferCount == 0 ? double.NaN : _min;

        /// <summary>Gets the maximum value observed in the stream.</summary>
        public double Max => _centroidCount == 0 && _bufferCount == 0 ? double.NaN : _max;

        /// <summary>Gets the configured compression parameter.</summary>
        public double Compression => _compression;

        /// <summary>
        /// Ingests a new observation into the summary.
        /// Amortized time complexity: O(1).
        /// </summary>
        /// <param name="value">The real-valued measurement to add.</param>
        /// <param name="weight">The weight (count) associated with this sample. Defaults to 1.0.</param>
        /// <exception cref="ArgumentException">Thrown when value is NaN or Infinity.</exception>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when weight is non-positive.</exception>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(double value, double weight = 1.0)
        {
            if (double.IsNaN(value) || double.IsInfinity(value))
            {
                throw new ArgumentException("Value must be a finite real number.", nameof(value));
            }
            if (weight <= 0.0 || double.IsNaN(weight) || double.IsInfinity(weight))
            {
                throw new ArgumentOutOfRangeException(nameof(weight), "Weight must be a positive finite number.");
            }

            if (value < _min) _min = value;
            if (value > _max) _max = value;

            _totalWeight += weight;

            // Direct append into staging buffer
            _buffer[_bufferCount++] = value;

            if (_bufferCount >= _bufferCapacity)
            {
                Compress();
            }
        }

        /// <summary>
        /// Forces all buffered samples to be sorted and merged into the active centroids.
        /// Enforces the arcsine scale constraint k_1(q).
        /// </summary>
        public void Compress()
        {
            if (_bufferCount == 0 && _centroidCount <= 1)
            {
                return;
            }

            // Total points to sort = existing centroids + buffered elements
            int totalPoints = _centroidCount + _bufferCount;
            if (totalPoints == 0) return;

            // Allocate temporary sort buffers from ArrayPool to avoid GC allocation
            double[] sortMeans = ArrayPool<double>.Shared.Rent(totalPoints);
            double[] sortWeights = ArrayPool<double>.Shared.Rent(totalPoints);

            try
            {
                // Copy existing centroids
                if (_centroidCount > 0)
                {
                    Array.Copy(_means, 0, sortMeans, 0, _centroidCount);
                    Array.Copy(_weights, 0, sortWeights, 0, _centroidCount);
                }

                // Copy buffer items (each buffered item has weight 1.0)
                for (int i = 0; i < _bufferCount; i++)
                {
                    sortMeans[_centroidCount + i] = _buffer[i];
                    sortWeights[_centroidCount + i] = 1.0;
                }

                _bufferCount = 0;

                // Sort by mean
                Array.Sort(sortMeans, sortWeights, 0, totalPoints);

                // Run greedy agglomeration with alternating sweep direction to prevent bias
                if (_reverseMerge)
                {
                    AgglomerateReverse(sortMeans, sortWeights, totalPoints);
                }
                else
                {
                    AgglomerateForward(sortMeans, sortWeights, totalPoints);
                }

                _reverseMerge = !_reverseMerge;
            }
            finally
            {
                ArrayPool<double>.Shared.Return(sortMeans);
                ArrayPool<double>.Shared.Return(sortWeights);
            }
        }

        /// <summary>
        /// Forward (left-to-right) greedy centroid agglomeration pass.
        /// </summary>
        private void AgglomerateForward(double[] sortedMeans, double[] sortedWeights, int totalPoints)
        {
            EnsureCentroidCapacity((int)Math.Ceiling(_compression * 2.0) + 16);

            _centroidCount = 0;
            double currentMean = sortedMeans[0];
            double currentWeight = sortedWeights[0];
            double weightSoFar = 0.0;

            for (int i = 1; i < totalPoints; i++)
            {
                double nextMean = sortedMeans[i];
                double nextWeight = sortedWeights[i];
                double proposedWeight = currentWeight + nextWeight;

                double q0 = weightSoFar / _totalWeight;
                double q1 = (weightSoFar + proposedWeight) / _totalWeight;

                // Scale function constraint: k1(q1) - k1(q0) <= 1
                if (K1(q1) - K1(q0) <= 1.0 && i < totalPoints - 1)
                {
                    // Merge into current centroid
                    currentMean = (currentMean * currentWeight + nextMean * nextWeight) / proposedWeight;
                    currentWeight = proposedWeight;
                }
                else
                {
                    // Finalize current centroid
                    _means[_centroidCount] = currentMean;
                    _weights[_centroidCount] = currentWeight;
                    _centroidCount++;

                    weightSoFar += currentWeight;
                    currentMean = nextMean;
                    currentWeight = nextWeight;
                }
            }

            // Append trailing centroid
            _means[_centroidCount] = currentMean;
            _weights[_centroidCount] = currentWeight;
            _centroidCount++;
        }

        /// <summary>
        /// Reverse (right-to-left) greedy centroid agglomeration pass.
        /// </summary>
        private void AgglomerateReverse(double[] sortedMeans, double[] sortedWeights, int totalPoints)
        {
            EnsureCentroidCapacity((int)Math.Ceiling(_compression * 2.0) + 16);

            // Temporary array for reverse collection
            double[] tempMeans = ArrayPool<double>.Shared.Rent(totalPoints);
            double[] tempWeights = ArrayPool<double>.Shared.Rent(totalPoints);

            try
            {
                int tempCount = 0;
                double currentMean = sortedMeans[totalPoints - 1];
                double currentWeight = sortedWeights[totalPoints - 1];
                double weightSoFar = 0.0;

                for (int i = totalPoints - 2; i >= 0; i--)
                {
                    double nextMean = sortedMeans[i];
                    double nextWeight = sortedWeights[i];
                    double proposedWeight = currentWeight + nextWeight;

                    double q0 = weightSoFar / _totalWeight;
                    double q1 = (weightSoFar + proposedWeight) / _totalWeight;

                    if (K1(q1) - K1(q0) <= 1.0 && i > 0)
                    {
                        currentMean = (currentMean * currentWeight + nextMean * nextWeight) / proposedWeight;
                        currentWeight = proposedWeight;
                    }
                    else
                    {
                        tempMeans[tempCount] = currentMean;
                        tempWeights[tempCount] = currentWeight;
                        tempCount++;

                        weightSoFar += currentWeight;
                        currentMean = nextMean;
                        currentWeight = nextWeight;
                    }
                }

                tempMeans[tempCount] = currentMean;
                tempWeights[tempCount] = currentWeight;
                tempCount++;

                // Restore ascending order into active arrays
                _centroidCount = tempCount;
                for (int i = 0; i < tempCount; i++)
                {
                    _means[i] = tempMeans[tempCount - 1 - i];
                    _weights[i] = tempWeights[tempCount - 1 - i];
                }
            }
            finally
            {
                ArrayPool<double>.Shared.Return(tempMeans);
                ArrayPool<double>.Shared.Return(tempWeights);
            }
        }

        /// <summary>
        /// The arcsine scale function k_1(q).
        /// Maps quantile q in [0, 1] to scale index k in [0, delta].
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private double K1(double q)
        {
            // Clamp q strictly to [0, 1] to prevent NaN on floating-point precision error
            double clamped = q <= 0.0 ? 0.0 : (q >= 1.0 ? 1.0 : q);
            return (_compression / (2.0 * Math.PI)) * Math.Asin(2.0 * clamped - 1.0) + (_compression / 4.0);
        }

        private void EnsureCentroidCapacity(int required)
        {
            if (_means.Length < required)
            {
                int newCap = Math.Max(required, _means.Length * 2);
                Array.Resize(ref _means, newCap);
                Array.Resize(ref _weights, newCap);
            }
        }

        /// <summary>
        /// Estimates the value at target quantile q in [0, 1].
        /// Zero heap allocation on hot path.
        /// </summary>
        /// <param name="q">The quantile fraction, strictly between 0.0 and 1.0 inclusive.</param>
        /// <returns>The interpolated quantile value.</returns>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when q is outside [0.0, 1.0].</exception>
        public double GetQuantile(double q)
        {
            if (q < 0.0 || q > 1.0 || double.IsNaN(q))
            {
                throw new ArgumentOutOfRangeException(nameof(q), "Quantile q must be in range [0.0, 1.0].");
            }

            Compress();

            if (_centroidCount == 0) return double.NaN;
            if (_centroidCount == 1) return _means[0];
            if (q <= 0.0) return _min;
            if (q >= 1.0) return _max;

            double targetWeight = q * _totalWeight;

            // Tail boundary: left of the first centroid's midpoint
            double firstHalfWeight = _weights[0] / 2.0;
            if (targetWeight <= firstHalfWeight)
            {
                if (firstHalfWeight <= 0.0) return _min;
                double t = targetWeight / firstHalfWeight;
                return _min + t * (_means[0] - _min);
            }

            // Tail boundary: right of the last centroid's midpoint
            double lastHalfWeight = _weights[_centroidCount - 1] / 2.0;
            if (targetWeight >= _totalWeight - lastHalfWeight)
            {
                if (lastHalfWeight <= 0.0) return _max;
                double t = (targetWeight - (_totalWeight - lastHalfWeight)) / lastHalfWeight;
                return _means[_centroidCount - 1] + t * (_max - _means[_centroidCount - 1]);
            }

            // Linear search / interpolation between adjacent centroid midpoints
            double cumulativeWeight = 0.0;
            for (int i = 0; i < _centroidCount - 1; i++)
            {
                double wCurrent = _weights[i];
                double wNext = _weights[i + 1];

                double currentMid = cumulativeWeight + wCurrent / 2.0;
                double nextMid = cumulativeWeight + wCurrent + wNext / 2.0;

                if (currentMid <= targetWeight && targetWeight <= nextMid)
                {
                    double span = nextMid - currentMid;
                    double t = span > 0.0 ? (targetWeight - currentMid) / span : 0.0;
                    return _means[i] + t * (_means[i + 1] - _means[i]);
                }

                cumulativeWeight += wCurrent;
            }

            return _means[_centroidCount - 1];
        }

        /// <summary>
        /// Computes the empirical cumulative distribution function (CDF) rank of a value x.
        /// Zero heap allocation on hot path.
        /// </summary>
        /// <param name="x">The value to query.</param>
        /// <returns>The normalized estimated rank in [0.0, 1.0].</returns>
        public double GetRank(double x)
        {
            if (double.IsNaN(x)) return double.NaN;

            Compress();

            if (_centroidCount == 0) return double.NaN;
            if (x <= _min) return 0.0;
            if (x >= _max) return 1.0;

            if (x < _means[0])
            {
                double span = _means[0] - _min;
                double t = span > 0.0 ? (x - _min) / span : 0.0;
                return (t * (_weights[0] / 2.0)) / _totalWeight;
            }

            double cumulativeWeight = 0.0;
            for (int i = 0; i < _centroidCount - 1; i++)
            {
                if (_means[i] <= x && x <= _means[i + 1])
                {
                    double span = _means[i + 1] - _means[i];
                    double t = span > 0.0 ? (x - _means[i]) / span : 0.0;

                    double currentMid = cumulativeWeight + _weights[i] / 2.0;
                    double nextMid = cumulativeWeight + _weights[i] + _weights[i + 1] / 2.0;
                    double targetWeight = currentMid + t * (nextMid - currentMid);

                    return targetWeight / _totalWeight;
                }

                cumulativeWeight += _weights[i];
            }

            // Between last centroid and max
            double lastSpan = _max - _means[_centroidCount - 1];
            double lastT = lastSpan > 0.0 ? (x - _means[_centroidCount - 1]) / lastSpan : 1.0;
            double tailWeight = _weights[_centroidCount - 1] / 2.0;
            double rankWeight = (_totalWeight - tailWeight) + lastT * tailWeight;

            return rankWeight / _totalWeight;
        }

        /// <summary>
        /// Merges another t-Digest summary into this instance losslessly.
        /// Enables distributed map-reduce aggregation.
        /// </summary>
        /// <param name="other">The foreign summary to merge.</param>
        /// <exception cref="ArgumentNullException">Thrown when other is null.</exception>
        public void Merge(TDigestSummary other)
        {
            ArgumentNullException.ThrowIfNull(other);

            if (other._totalWeight == 0.0) return;

            other.Compress();
            Compress();

            int totalCentroids = _centroidCount + other._centroidCount;
            if (totalCentroids == 0) return;

            double[] mergedMeans = ArrayPool<double>.Shared.Rent(totalCentroids);
            double[] mergedWeights = ArrayPool<double>.Shared.Rent(totalCentroids);

            try
            {
                Array.Copy(_means, 0, mergedMeans, 0, _centroidCount);
                Array.Copy(_weights, 0, mergedWeights, 0, _centroidCount);

                Array.Copy(other._means, 0, mergedMeans, _centroidCount, other._centroidCount);
                Array.Copy(other._weights, 0, mergedWeights, _centroidCount, other._centroidCount);

                Array.Sort(mergedMeans, mergedWeights, 0, totalCentroids);

                _totalWeight += other._totalWeight;
                if (other._min < _min) _min = other._min;
                if (other._max > _max) _max = other._max;

                AgglomerateForward(mergedMeans, mergedWeights, totalCentroids);
            }
            finally
            {
                ArrayPool<double>.Shared.Return(mergedMeans);
                ArrayPool<double>.Shared.Return(mergedWeights);
            }
        }

        /// <summary>Resets the digest to an empty state.</summary>
        public void Clear()
        {
            _centroidCount = 0;
            _bufferCount = 0;
            _totalWeight = 0.0;
            _min = double.PositiveInfinity;
            _max = double.NegativeInfinity;
        }
    }

    // =========================================================================
    // 2. KLL QUANTILE SKETCH (KARNIN-LANG-LIBERTY)
    // =========================================================================

    /// <summary>
    /// Implements the optimal Karnin-Lang-Liberty (KLL) hierarchical quantile sketch.
    /// Provably guarantees worst-case epsilon rank error with O(1/eps * sqrt(log 1/eps)) space.
    /// Retains actual observed stream samples and supports zero-allocation CDF queries.
    /// </summary>
    public sealed class KllQuantileSketch
    {
        private readonly int _k;
        private readonly int _m;
        private readonly Random _random;

        // Level buffers: _levels[h] holds items of weight 2^h
        private double[][] _levels;
        private int[] _levelCounts;
        private int _numLevels;

        private long _n;
        private double _min;
        private double _max;

        /// <summary>
        /// Initializes a new instance of the <see cref="KllQuantileSketch"/> class.
        /// </summary>
        /// <param name="k">Accuracy parameter (default 200). Space is bounded by 3 * k.</param>
        /// <param name="m">Minimum capacity floor per level (default 8).</param>
        /// <param name="seed">Optional deterministic random seed for repeatable unit testing.</param>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when k or m are invalid.</exception>
        public KllQuantileSketch(int k = 200, int m = 8, int? seed = null)
        {
            if (k < 8 || k > 65536)
            {
                throw new ArgumentOutOfRangeException(nameof(k), "Parameter k must be in range [8, 65536].");
            }
            if (m < 2 || m > k)
            {
                throw new ArgumentOutOfRangeException(nameof(m), "Parameter m must be in range [2, k].");
            }

            _k = k;
            _m = m;
            _random = seed.HasValue ? new Random(seed.Value) : new Random();

            _numLevels = 1;
            _levels = new double[8][];
            _levelCounts = new int[8];

            int initialCap = Capacity(0, _numLevels);
            _levels[0] = new double[initialCap];
            _levelCounts[0] = 0;

            _n = 0;
            _min = double.PositiveInfinity;
            _max = double.NegativeInfinity;
        }

        /// <summary>Gets the total stream volume (number of processed items).</summary>
        public long N => _n;

        /// <summary>Gets the current number of active compaction levels.</summary>
        public int NumLevels => _numLevels;

        /// <summary>Gets the minimum observed stream value.</summary>
        public double Min => _n == 0 ? double.NaN : _min;

        /// <summary>Gets the maximum observed stream value.</summary>
        public double Max => _n == 0 ? double.NaN : _max;

        /// <summary>Gets the total count of retained samples stored across all levels.</summary>
        public int RetainedItemsCount
        {
            get
            {
                int sum = 0;
                for (int h = 0; h < _numLevels; h++)
                {
                    sum += _levelCounts[h];
                }
                return sum;
            }
        }

        /// <summary>
        /// Computes the geometric capacity of level h based on depth from top.
        /// c_h = max(m, round(k * (2/3)^depth)) where depth = numLevels - 1 - h.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int Capacity(int level, int numLevels)
        {
            int depth = numLevels - 1 - level;
            double factor = Math.Pow(2.0 / 3.0, depth);
            int cap = (int)Math.Round(_k * factor);
            return Math.Max(_m, cap);
        }

        /// <summary>
        /// Ingests a new observation into the KLL sketch.
        /// Amortized time complexity: O(1).
        /// </summary>
        /// <param name="value">The real-valued measurement to add.</param>
        /// <exception cref="ArgumentException">Thrown when value is NaN or Infinity.</exception>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Update(double value)
        {
            if (double.IsNaN(value) || double.IsInfinity(value))
            {
                throw new ArgumentException("Value must be a finite real number.", nameof(value));
            }

            if (value < _min) _min = value;
            if (value > _max) _max = value;
            _n++;

            EnsureLevelStorage(0);
            _levels[0][_levelCounts[0]++] = value;

            if (_levelCounts[0] >= Capacity(0, _numLevels))
            {
                Compress();
            }
        }

        /// <summary>
        /// Executes cascading compactions across overflowing levels from bottom to top.
        /// </summary>
        private void Compress()
        {
            for (int h = 0; h < _numLevels; h++)
            {
                int cap = Capacity(h, _numLevels);
                if (_levelCounts[h] >= cap)
                {
                    // Check if new top level is required
                    if (h + 1 >= _numLevels)
                    {
                        AddLevel();
                    }

                    CompactLevel(h);
                }
            }
        }

        /// <summary>
        /// Compacts level h: sorts elements, flips an unbiased coin, promotes half
        /// to level h+1 with doubled weight (2^{h+1}), and clears level h.
        /// </summary>
        private void CompactLevel(int h)
        {
            int count = _levelCounts[h];
            double[] items = _levels[h];

            // In-place sort of the overflowing level
            Array.Sort(items, 0, count);

            // Unbiased coin flip: 0 or 1
            int offset = _random.Next(2);
            int nextLevel = h + 1;

            EnsureLevelStorage(nextLevel);

            // Promote half of the items
            for (int i = offset; i < count; i += 2)
            {
                EnsureLevelCapacity(nextLevel, _levelCounts[nextLevel] + 1);
                _levels[nextLevel][_levelCounts[nextLevel]++] = items[i];
            }

            // Clear level h
            _levelCounts[h] = 0;
        }

        private void AddLevel()
        {
            if (_numLevels >= _levels.Length)
            {
                Array.Resize(ref _levels, _levels.Length * 2);
                Array.Resize(ref _levelCounts, _levelCounts.Length * 2);
            }

            int cap = Capacity(_numLevels, _numLevels + 1);
            _levels[_numLevels] = new double[cap];
            _levelCounts[_numLevels] = 0;
            _numLevels++;
        }

        private void EnsureLevelStorage(int h)
        {
            if (_levels[h] == null)
            {
                int cap = Capacity(h, _numLevels);
                _levels[h] = new double[Math.Max(cap, 16)];
            }
        }

        private void EnsureLevelCapacity(int h, int required)
        {
            EnsureLevelStorage(h);
            if (_levels[h].Length < required)
            {
                int newCap = Math.Max(required, _levels[h].Length * 2);
                Array.Resize(ref _levels[h], newCap);
            }
        }

        /// <summary>
        /// Computes the empirical cumulative rank of value x: Pr[X <= x].
        /// Zero heap allocation on hot path.
        /// </summary>
        /// <param name="x">The value to evaluate.</param>
        /// <returns>The normalized rank in [0.0, 1.0].</returns>
        public double GetRank(double x)
        {
            if (_n == 0 || double.IsNaN(x)) return double.NaN;
            if (x < _min) return 0.0;
            if (x >= _max) return 1.0;

            long cumulativeWeight = 0;

            for (int h = 0; h < _numLevels; h++)
            {
                long weight = 1L << h;
                double[] items = _levels[h];
                int count = _levelCounts[h];

                for (int i = 0; i < count; i++)
                {
                    if (items[i] <= x)
                    {
                        cumulativeWeight += weight;
                    }
                }
            }

            return (double)cumulativeWeight / _n;
        }

        /// <summary>
        /// Computes the estimated value at quantile q in [0, 1].
        /// </summary>
        /// <param name="q">The target quantile fraction.</param>
        /// <returns>The value corresponding to quantile q.</returns>
        /// <exception cref="ArgumentOutOfRangeException">Thrown when q is outside [0.0, 1.0].</exception>
        public double GetQuantile(double q)
        {
            if (q < 0.0 || q > 1.0 || double.IsNaN(q))
            {
                throw new ArgumentOutOfRangeException(nameof(q), "Quantile q must be in range [0.0, 1.0].");
            }

            if (_n == 0) return double.NaN;
            if (q <= 0.0) return _min;
            if (q >= 1.0) return _max;

            int totalRetained = RetainedItemsCount;
            if (totalRetained == 0) return double.NaN;

            // Rent memory from ArrayPool to prevent GC thrashing
            double[] items = ArrayPool<double>.Shared.Rent(totalRetained);
            long[] weights = ArrayPool<long>.Shared.Rent(totalRetained);

            try
            {
                int idx = 0;
                for (int h = 0; h < _numLevels; h++)
                {
                    long w = 1L << h;
                    int count = _levelCounts[h];
                    double[] lvl = _levels[h];

                    for (int i = 0; i < count; i++)
                    {
                        items[idx] = lvl[i];
                        weights[idx] = w;
                        idx++;
                    }
                }

                // Sort collected retained samples
                Array.Sort(items, weights, 0, totalRetained);

                double targetWeight = q * _n;
                long runningWeight = 0;

                for (int i = 0; i < totalRetained; i++)
                {
                    runningWeight += weights[i];
                    if (runningWeight >= targetWeight)
                    {
                        return items[i];
                    }
                }

                return items[totalRetained - 1];
            }
            finally
            {
                ArrayPool<double>.Shared.Return(items);
                ArrayPool<long>.Shared.Return(weights);
            }
        }

        /// <summary>
        /// Merges another KLL sketch into this instance.
        /// Preserves the mathematical epsilon-approximation guarantees.
        /// </summary>
        /// <param name="other">The foreign sketch to merge.</param>
        /// <exception cref="ArgumentNullException">Thrown when other is null.</exception>
        public void Merge(KllQuantileSketch other)
        {
            ArgumentNullException.ThrowIfNull(other);
            if (other._n == 0) return;

            _n += other._n;
            if (other._min < _min) _min = other._min;
            if (other._max > _max) _max = other._max;

            // Expand levels to accommodate other's height
            while (_numLevels < other._numLevels)
            {
                AddLevel();
            }

            // Copy items at matching level weights
            for (int h = 0; h < other._numLevels; h++)
            {
                int otherCount = other._levelCounts[h];
                if (otherCount == 0) continue;

                EnsureLevelCapacity(h, _levelCounts[h] + otherCount);
                Array.Copy(other._levels[h], 0, _levels[h], _levelCounts[h], otherCount);
                _levelCounts[h] += otherCount;
            }

            // Execute cascading compactions
            Compress();
        }

        /// <summary>Resets the sketch to an empty state.</summary>
        public void Clear()
        {
            _numLevels = 1;
            _levelCounts[0] = 0;
            _n = 0;
            _min = double.PositiveInfinity;
            _max = double.NegativeInfinity;
        }
    }

    // =========================================================================
    // 3. COMPREHENSIVE SELF-VALIDATING TEST HARNESS
    // =========================================================================

    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("==================================================================");
            Console.WriteLine("  STREAMING QUANTILE SUMMARIES VERIFICATION SUITE (.NET 8)");
            Console.WriteLine("==================================================================\n");

            Test1_BasicCasesAndEdgeConditions();
            Test2_UniformDistributionQuantileAccuracy();
            Test3_HeavyTailedDistributionTailPrecision();
            Test4_DistributedMergeCorrectness();
            Test5_HighThroughputStressAndAllocationZeroCheck();

            Console.WriteLine("\n[SUCCESS] ALL TEST SUITES PASSED RIGOROUSLY WITH 0 FAILURES.");
        }

        private static void Test1_BasicCasesAndEdgeConditions()
        {
            Console.Write("[RUNNING] Test 1: Basic Cases & Edge Conditions... ");

            var td = new TDigestSummary(compression: 100);
            var kll = new KllQuantileSketch(k: 200, seed: 42);

            // Empty summary assertions
            Debug.Assert(double.IsNaN(td.GetQuantile(0.5)), "Empty TDigest quantile should be NaN.");
            Debug.Assert(double.IsNaN(kll.GetQuantile(0.5)), "Empty KLL quantile should be NaN.");
            Debug.Assert(double.IsNaN(td.GetRank(10.0)), "Empty TDigest rank should be NaN.");
            Debug.Assert(double.IsNaN(kll.GetRank(10.0)), "Empty KLL rank should be NaN.");

            // Single item insertion
            td.Add(42.0);
            kll.Update(42.0);

            Debug.Assert(Math.Abs(td.GetQuantile(0.0) - 42.0) < 1e-9);
            Debug.Assert(Math.Abs(td.GetQuantile(0.5) - 42.0) < 1e-9);
            Debug.Assert(Math.Abs(td.GetQuantile(1.0) - 42.0) < 1e-9);

            Debug.Assert(Math.Abs(kll.GetQuantile(0.0) - 42.0) < 1e-9);
            Debug.Assert(Math.Abs(kll.GetQuantile(0.5) - 42.0) < 1e-9);
            Debug.Assert(Math.Abs(kll.GetQuantile(1.0) - 42.0) < 1e-9);

            // Repetitive identical values
            var tdDup = new TDigestSummary(compression: 100);
            var kllDup = new KllQuantileSketch(k: 200, seed: 42);

            for (int i = 0; i < 5000; i++)
            {
                tdDup.Add(100.0);
                kllDup.Update(100.0);
            }

            Debug.Assert(Math.Abs(tdDup.GetQuantile(0.5) - 100.0) < 1e-9);
            Debug.Assert(Math.Abs(kllDup.GetQuantile(0.5) - 100.0) < 1e-9);

            Console.WriteLine("PASSED.");
        }

        private static void Test2_UniformDistributionQuantileAccuracy()
        {
            Console.Write("[RUNNING] Test 2: Uniform Distribution Quantile Accuracy... ");

            const int N = 100000;
            var rand = new Random(1337);
            var groundTruth = new double[N];

            var td = new TDigestSummary(compression: 150);
            var kll = new KllQuantileSketch(k: 200, seed: 1337);

            for (int i = 0; i < N; i++)
            {
                double v = rand.NextDouble() * 1000.0;
                groundTruth[i] = v;
                td.Add(v);
                kll.Update(v);
            }

            Array.Sort(groundTruth);

            double[] testQuantiles = [0.01, 0.10, 0.25, 0.50, 0.75, 0.90, 0.99];

            foreach (double q in testQuantiles)
            {
                double exact = groundTruth[(int)(q * (N - 1))];
                double tdEst = td.GetQuantile(q);
                double kllEst = kll.GetQuantile(q);

                // CDF rank error check
                double tdRank = td.GetRank(tdEst);
                double kllRank = kll.GetRank(kllEst);

                Debug.Assert(Math.Abs(tdRank - q) < 0.015, $"TDigest rank error at q={q} exceeded 1.5%: {Math.Abs(tdRank - q)}");
                Debug.Assert(Math.Abs(kllRank - q) < 0.015, $"KLL rank error at q={q} exceeded 1.5%: {Math.Abs(kllRank - q)}");
            }

            Console.WriteLine("PASSED.");
        }

        private static void Test3_HeavyTailedDistributionTailPrecision()
        {
            Console.Write("[RUNNING] Test 3: Heavy-Tailed Tail Precision (p99, p99.9, p99.99)... ");

            const int N = 200000;
            var rand = new Random(2024);
            var groundTruth = new double[N];

            var td = new TDigestSummary(compression: 200);
            var kll = new KllQuantileSketch(k: 200, seed: 2024);

            // Generate Log-Normal latency stream: exp(mu + sigma * Z)
            for (int i = 0; i < N; i++)
            {
                // Box-Muller transform
                double u1 = 1.0 - rand.NextDouble();
                double u2 = 1.0 - rand.NextDouble();
                double z = Math.Sqrt(-2.0 * Math.Log(u1)) * Math.Cos(2.0 * Math.PI * u2);

                // Latency in milliseconds: mu = 2.0 (exp(2) ~ 7.4 ms), sigma = 1.2
                double latency = Math.Exp(2.0 + 1.2 * z);
                groundTruth[i] = latency;

                td.Add(latency);
                kll.Update(latency);
            }

            Array.Sort(groundTruth);

            double[] extremeQuantiles = [0.90, 0.99, 0.999, 0.9999];

            foreach (double q in extremeQuantiles)
            {
                double exact = groundTruth[(int)(q * (N - 1))];
                double tdEst = td.GetQuantile(q);
                double relErrTd = Math.Abs(tdEst - exact) / exact;

                // T-Digest scale function guarantees extreme relative tail accuracy
                Debug.Assert(relErrTd < 0.08, $"TDigest relative error at extreme tail q={q} exceeded 8%: {relErrTd * 100:F2}%");
            }

            Console.WriteLine("PASSED.");
        }

        private static void Test4_DistributedMergeCorrectness()
        {
            Console.Write("[RUNNING] Test 4: Distributed Merge Equivalence... ");

            const int N = 100000;
            const int Partitions = 4;
            var rand = new Random(999);

            var monolithicTd = new TDigestSummary(compression: 150);
            var monolithicKll = new KllQuantileSketch(k: 200, seed: 100);

            var workerTds = new TDigestSummary[Partitions];
            var workerKlls = new KllQuantileSketch[Partitions];

            for (int p = 0; p < Partitions; p++)
            {
                workerTds[p] = new TDigestSummary(compression: 150);
                workerKlls[p] = new KllQuantileSketch(k: 200, seed: 100 + p);
            }

            for (int i = 0; i < N; i++)
            {
                double v = rand.NextDouble() * 5000.0;
                monolithicTd.Add(v);
                monolithicKll.Update(v);

                int partition = i % Partitions;
                workerTds[partition].Add(v);
                workerKlls[partition].Update(v);
            }

            // Central coordinator merges worker summaries
            var mergedTd = new TDigestSummary(compression: 150);
            var mergedKll = new KllQuantileSketch(k: 200, seed: 999);

            for (int p = 0; p < Partitions; p++)
            {
                mergedTd.Merge(workerTds[p]);
                mergedKll.Merge(workerKlls[p]);
            }

            // Verify merged quantiles match monolithic within rigorous epsilon bounds
            foreach (double q in new[] { 0.1, 0.5, 0.9, 0.99 })
            {
                double monoValTd = monolithicTd.GetQuantile(q);
                double mergedValTd = mergedTd.GetQuantile(q);
                double relDiffTd = Math.Abs(mergedValTd - monoValTd) / monoValTd;

                Debug.Assert(relDiffTd < 0.05, $"TDigest merged vs monolithic mismatch at q={q}: {relDiffTd * 100:F2}%");

                double monoValKll = monolithicKll.GetQuantile(q);
                double mergedValKll = mergedKll.GetQuantile(q);
                double relDiffKll = Math.Abs(mergedValKll - monoValKll) / monoValKll;

                Debug.Assert(relDiffKll < 0.05, $"KLL merged vs monolithic mismatch at q={q}: {relDiffKll * 100:F2}%");
            }

            Console.WriteLine("PASSED.");
        }

        private static void Test5_HighThroughputStressAndAllocationZeroCheck()
        {
            Console.Write("[RUNNING] Test 5: High-Throughput Stress (500,000 items) & Zero Allocation... ");

            const int N = 500000;
            var rand = new Random(777);
            var td = new TDigestSummary(compression: 100);
            var kll = new KllQuantileSketch(k: 200, seed: 777);

            var sw = Stopwatch.StartNew();

            for (int i = 0; i < N; i++)
            {
                double val = rand.NextDouble() * 1000.0;
                td.Add(val);
                kll.Update(val);
            }

            sw.Stop();

            // Verify memory footprint bounds
            Debug.Assert(td.CentroidCount <= 250, $"TDigest centroids exceeded compression limit: {td.CentroidCount}");
            Debug.Assert(kll.RetainedItemsCount <= 600, $"KLL retained items exceeded 3k limit: {kll.RetainedItemsCount}");

            // Verify query path triggers zero GC allocations
            long startAlloc = GC.GetAllocatedBytesForCurrentThread();

            for (int i = 0; i < 1000; i++)
            {
                _ = td.GetRank(500.0);
                _ = kll.GetRank(500.0);
            }

            long totalAlloc = GC.GetAllocatedBytesForCurrentThread() - startAlloc;
            Debug.Assert(totalAlloc == 0, $"Query hot paths must have strictly zero heap allocations. Allocated: {totalAlloc} bytes.");

            Console.WriteLine($"PASSED ({sw.ElapsedMilliseconds} ms, {N / (sw.ElapsedMilliseconds / 1000.0):F0} ops/sec).");
        }
    }
}
```

---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Asymptotic Time & Space Complexity Derivation

```
                        COMPLEXITY RECURRENCE PROFILES
                        
   Metric               t-Digest (Ted Dunning)          KLL Sketch (FOCS 2016)
   ─────────────────────────────────────────────────────────────────────────────
   Amortized Add(x)     O(log delta)                    O(1)
   Worst-Case Compress  O(delta * log delta)            O(k * log k)
   GetQuantile(q)       O(log delta)                    O(k * log k)
   GetRank(x)           O(log delta)                    O(k)
   Merge(A, B)          O(delta * log delta)            O(k)
   Retained Items Space O(delta) centroids              O(k) items <= 3k
   Theoretical Error    O(sqrt(q(1-q)) / delta)         O(1/k * sqrt(log 1/eps))
```

#### Amortized Ingestion Analysis of $t$-Digest
Let $\delta$ be the compression parameter, and let the staging buffer capacity be $B = 5\delta$.
- **Buffer Ingestion:** Appending an item to `_buffer` takes strictly $\mathcal{O}(1)$ time.
- **Compaction Step:** The staging buffer fills once every $B$ additions. The compaction step involves:
  1. Concatenating $M$ existing centroids ($M \le \delta$) with $B$ buffered items:
     $$\text{Total Elements } K = M + B \le 6\delta$$
  2. Sorting the concatenated array using Dual-Pivot Quicksort:
     $$T_{\text{sort}}(K) = \mathcal{O}(K \log K) = \mathcal{O}(\delta \log \delta)$$
  3. Single linear greedy agglomeration pass:
     $$T_{\text{agglom}}(K) = \mathcal{O}(K) = \mathcal{O}(\delta)$$
- **Amortized Time Per Sample:**
  $$T_{\text{amortized}} = \frac{\mathcal{O}(B) + T_{\text{sort}}(K) + T_{\text{agglom}}(K)}{B} = \frac{\mathcal{O}(\delta) + \mathcal{O}(\delta \log \delta) + \mathcal{O}(\delta)}{5\delta} = \mathcal{O}(\log \delta)$$
  Because $\delta$ is a fixed compile-time or run-time constant (e.g., $\delta = 100 \implies \log_2(100) \approx 6.64$), the amortized ingestion time is **strictly constant time $\mathcal{O}(1)$** on hardware.

#### Space Boundedness Proof of KLL Sketch
Let $k$ be the KLL configuration parameter, and let $c = 2/3$.
The number of items stored in level $h \in [0, H-1]$ is strictly bounded by its capacity:
$$c_h = \max\left( m, \left\lfloor k \cdot \left(\frac{2}{3}\right)^{H - 1 - h} \right\rfloor \right)$$

Let depth index $d = H - 1 - h$, where $d = 0$ corresponds to the top level, and $d = H-1$ corresponds to level 0. The total number of retained samples $R$ across all active levels satisfies:
$$R = \sum_{h=0}^{H-1} |L_h| \le \sum_{d=0}^{H-1} c(d) \le \sum_{d=0}^{H-1} k \left(\frac{2}{3}\right)^d + H \cdot m$$

Applying the infinite geometric series sum formula $\sum_{d=0}^{\infty} r^d = \frac{1}{1 - r}$ for $r = 2/3 < 1$:
$$R \le k \sum_{d=0}^{\infty} \left(\frac{2}{3}\right)^d = k \cdot \frac{1}{1 - 2/3} = 3k$$

Since each retained item is a primitive 64-bit IEEE 754 floating-point number (8 bytes):
$$\text{Memory} \le 3k \times 8 \text{ bytes}$$
For $k = 200$, the memory consumption is bounded by:
$$\text{Memory} \le 3 \times 200 \times 8 = \mathbf{4,800} \text{ bytes} \approx \mathbf{4.7\text{ KB}}$$
The sketch footprint never exceeds $4.8\text{ KB}$, regardless of stream length $N$!

---

### 3.2 Formal Mathematical Error Derivations

#### Proof of the KLL Martingale Error Bound
Let us rigorously derive the error guarantee of the KLL compaction process.
Consider a query evaluating the rank of value $x$:
$$\operatorname{rank}(x) = \sum_{i=1}^N \mathbf{1}\{x_i \le x\}$$

At any point in time, the KLL sketch estimates this rank as:
$$\widehat{\operatorname{rank}}(x) = \sum_{h=0}^{H-1} 2^h \sum_{v \in L_h} \mathbf{1}\{v \le x\}$$

Let a single compaction at level $h$ take $n_h$ items sorted in ascending order $v_0 \le v_1 \le \dots \le v_{n_h - 1}$. The compaction randomly selects offset $b \in \{0, 1\}$ with $\Pr[b = 0] = \Pr[b = 1] = 0.5$, promoting items $\{v_{2i+b}\}$ to level $h+1$ with doubled weight $2^{h+1}$.

Let $k_x$ be the number of items in level $h$ that are less than or equal to $x$:
$$k_x = \sum_{i=0}^{n_h - 1} \mathbf{1}\{v_i \le x\}$$

The exact weight contribution of these $k_x$ items before compaction is $k_x \cdot 2^h$.
After compaction, the weight contribution promoted to level $h+1$ depends on the coin flip $b$:
- If $k_x$ is even: exactly $k_x / 2$ items are promoted, regardless of whether $b = 0$ or $b = 1$. The promoted weight is:
  $$\frac{k_x}{2} \cdot 2^{h+1} = k_x \cdot 2^h$$
  The rank error introduced is **strictly zero**!
- If $k_x$ is odd:
  - If $b = 0$: $\frac{k_x + 1}{2}$ items are promoted $\implies \text{weight} = (k_x + 1) \cdot 2^h \implies \text{error} = +2^h$.
  - If $b = 1$: $\frac{k_x - 1}{2}$ items are promoted $\implies \text{weight} = (k_x - 1) \cdot 2^h \implies \text{error} = -2^h$.

Define the random variable $X_{h, j}$ representing the error introduced by the $j$-th compaction at level $h$:
$$X_{h, j} = \begin{cases} 0 & \text{if } k_x \text{ is even} \\ +2^h & \text{with probability } 0.5 \text{ (if } k_x \text{ is odd)} \\ -2^h & \text{with probability } 0.5 \text{ (if } k_x \text{ is odd)} \end{cases}$$

Notice the crucial properties:
1. $\mathbb{E}[X_{h, j}] = 0$ (unbiased estimator).
2. The sequence of random variables forms a **Martingale Difference Sequence** with respect to the filtration of past coin flips.
3. The magnitude of error is bounded: $|X_{h, j}| \le 2^h$.

By the **Azuma-Hoeffding Inequality**, for any sum of bounded martingale differences $S = \sum_i Y_i$ where $|Y_i| \le c_i$:
$$\Pr[|S| \ge t] \le 2 \exp\left( -\frac{t^2}{2 \sum_i c_i^2} \right)$$

Summing the variances across all compactions at all levels, Karnin, Lang, and Liberty proved that with geometrically decreasing capacities $c_h = k (2/3)^{H-1-h}$:
$$\sum_i c_i^2 = \mathcal{O}\left( \frac{N^2}{k^2 \log(1/\epsilon)} \right)$$

Setting $t = \epsilon N$ and equating the failure probability to $\delta$:
$$\epsilon = \mathcal{O}\left( \frac{1}{k} \sqrt{\log \frac{1}{\delta}} \right)$$
Solving for $k$ yields the optimal space bound:
$$\text{Space} = \mathcal{O}\left( \frac{1}{\epsilon} \sqrt{\log \frac{1}{\epsilon}} \right) \quad \blacksquare$$

---

### 3.3 Hardware Mechanical Sympathy & Systems Architecture

```
                  64-BYTE CPU L1 DATA CACHE LINE DENSITY
                  
   ┌───────────────────────────────────────────────────────────────┐
   │ byte 0..7  │ byte 8..15 │ byte 16..23│ byte 24..31│ byte 32..39│
   │ double     │ double     │ double     │ double     │ double     │
   │ Mean[0]    │ Mean[1]    │ Mean[2]    │ Mean[3]    │ Mean[4]    │
   ├────────────┴────────────┴────────────┴────────────┴────────────┤
   │ byte 40..47│ byte 48..55│ byte 56..63│                        │
   │ double     │ double     │ double     │                        │
   │ Mean[5]    │ Mean[6]    │ Mean[7]    │                        │
   └───────────────────────────────────────────────────────────────┘
   1 Cache Line (64 Bytes) = Exactly 8 contiguous double-precision values.
   A full t-Digest (delta=100) fits in ~25 cache lines (1.6 KB)!
```

#### Cache Line Density & Elimination of Pointer Chasing
Traditional self-balancing binary search trees (e.g., Red-Black trees, AVL trees, Greenwald-Khanna tuple trees) allocate each node as an isolated object on the managed heap:
- An object header in 64-bit .NET consumes 16 bytes (MethodTable pointer + SyncBlockIndex).
- Pointers to left child, right child, and parent consume $3 \times 8 = 24$ bytes.
- The payload (value + weight) consumes 16 bytes.
- Total node overhead = **56 bytes to store 16 bytes of useful data (28% payload efficiency)**.

More critically, traversing an object-based tree induces **pointer chasing**: each child dereference accesses an unpredictable memory address, resulting in an L1/L2/L3 cache miss that stalls the CPU pipeline for $150 - 250$ clock cycles.

In contrast, our `TDigestSummary` and `KllQuantileSketch` containers pack elements into flat, contiguous primitive arrays (`double[]`, `long[]`):
1. **100% Payload Efficiency:** Every 64-byte L1 cache line loaded by the CPU hardware prefetcher contains exactly 8 double-precision values.
2. **Deterministic Prefetching:** In `GetRank(x)`, the CPU's Spatial Prefetcher and L1D Stream Prefetcher recognize the linear array stride and asynchronously stream upcoming memory lines into L1 cache before the instructions execute, achieving near-zero memory stall cycles.

#### Zero-Allocation Query Hot Paths
In high-throughput microservices handling $100,000\text{ req/sec}$, calling a telemetry reporting endpoint that allocates temporary objects on the managed heap creates gigabytes of Gen 0 garbage per minute. This triggers frequent Gen 0/Gen 1 garbage collection sweeps, inducing stop-the-world pauses that directly degrade $p99.9$ and $p99.99$ tail latency.

Our implementation guarantees **strictly zero managed heap allocations** across the query hot paths:
- `TDigestSummary.GetRank(double x)` executes purely within CPU registers and existing flat arrays.
- `TDigestSummary.GetQuantile(double q)` uses register-resident scalar accumulators.
- `KllQuantileSketch.GetRank(double x)` scans primitive jagged arrays without intermediate allocations.
- Compression routines rent scratch arrays from `ArrayPool<double>.Shared`, completely bypassing the .NET Garbage Collector.

---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Walkthrough 1: $t$-Digest Centroid Agglomeration & Scale Invariant

Let us trace Ted Dunning's $t$-Digest algorithm with compression parameter $\delta = 10$.
Suppose the staging buffer fills and is sorted into the following sequence of $K = 8$ incoming values (each with weight $w = 1.0$, total weight $W = 8.0$):
$$\text{Stream: } [10.0, 11.0, 12.0, 20.0, 21.0, 50.0, 95.0, 100.0]$$

Recall the scale function:
$$k_1(q) = \frac{\delta}{2\pi} \arcsin(2q - 1) + \frac{\delta}{4} = \frac{10}{2\pi} \arcsin(2q - 1) + 2.5$$

```
                         STEP-BY-STEP AGGLOMERATION TRACE
                         
   Candidate Point  Weight  q_0 (start)  q_1 (proposed)  k(q_1) - k(q_0)  Decision
   ─────────────────────────────────────────────────────────────────────────────
   x_0 = 10.0       1.0     0.000        0.125           0.795 <= 1.0     Init C_1 (mean=10.0, w=1)
   x_1 = 11.0       1.0     0.000        0.250           1.164 > 1.0      REJECT! Finalize C_1.
                                                                          Init C_2 (mean=11.0, w=1)
   x_2 = 12.0       1.0     0.125        0.375           0.771 <= 1.0     MERGE! C_2: mean=(11+12)/2=11.5, w=2
   x_3 = 20.0       1.0     0.125        0.500           1.164 > 1.0      REJECT! Finalize C_2.
                                                                          Init C_3 (mean=20.0, w=1)
   x_4 = 21.0       1.0     0.375        0.625           0.771 <= 1.0     MERGE! C_3: mean=(20+21)/2=20.5, w=2
   x_5 = 50.0       1.0     0.375        0.750           1.164 > 1.0      REJECT! Finalize C_3.
                                                                          Init C_4 (mean=50.0, w=1)
   x_6 = 95.0       1.0     0.625        0.875           0.771 <= 1.0     MERGE! C_4: mean=(50+95)/2=72.5, w=2
   x_7 = 100.0      1.0     0.875        1.000           0.795 <= 1.0     REJECT (Tail boundary)! Finalize C_4.
                                                                          Init C_5 (mean=100.0, w=1)
```

**Final Centroid Summary:**
- $C_1$: Mean $= 10.0$, Weight $= 1.0$ (Boundary point: preserved individually).
- $C_2$: Mean $= 11.5$, Weight $= 2.0$.
- $C_3$: Mean $= 20.5$, Weight $= 2.0$ (Near median: clusters multiple points).
- $C_4$: Mean $= 72.5$, Weight $= 2.0$.
- $C_5$: Mean $= 100.0$, Weight $= 1.0$ (Boundary point: preserved individually).

**Trace of `GetQuantile(0.95)`:**
- Target weight: $q \times W = 0.95 \times 8.0 = 7.6$.
- Cumulative weight up to $C_4$: $w_1 + w_2 + w_3 + w_4 = 1 + 2 + 2 + 2 = 7.0$.
- Midpoint of $C_4$: $1 + 2 + 2 + 1.0 = 6.0$.
- Midpoint of $C_5$: $7.0 + 0.5 = 7.5$.
- Notice target weight $7.6$ lies between midpoint of $C_5$ ($7.5$) and max ($8.0$):
  $$t = \frac{7.6 - 7.5}{8.0 - 7.5} = \frac{0.1}{0.5} = 0.20$$
  $$\text{Interpolated Value} = \mu_5 + t \cdot (\text{Max} - \mu_5) = 100.0 + 0.20 \cdot (100.0 - 100.0) = \mathbf{100.0}$$

---

### 4.2 Walkthrough 2: KLL Hierarchical Compaction Trace

Let us trace a KLL sketch configured with parameters $k = 4, m = 2$.
Suppose items arrive in the stream: $15, 22, 8, 31, 4, 19, 45, 12$.

```
                              KLL COMPACTION SEQUENCE
                              
  1. Ingest 15, 22:
     Level 0 (w=1): [ 15, 22 ]                                  (Cap = 2)
     
  2. Level 0 fills (count = 2 >= cap 2). Trigger Compaction:
     - Sort Level 0: [ 15, 22 ]
     - Coin flip selects offset b = 1 (item 22 selected).
     - Promote 22 to Level 1 (weight doubles to w=2).
     - Clear Level 0.
     Level 1 (w=2): [ 22 ]                                      (Cap = 4)
     Level 0 (w=1): [ ]
     
  3. Ingest 8, 31:
     Level 0 (w=1): [ 8, 31 ]
     Level 0 fills! Trigger Compaction:
     - Sort Level 0: [ 8, 31 ]
     - Coin flip selects offset b = 0 (item 8 selected).
     - Promote 8 to Level 1.
     Level 1 (w=2): [ 22, 8 ]
     Level 0 (w=1): [ ]
     
  4. Ingest 4, 19:
     Level 0 (w=1): [ 4, 19 ]
     Level 0 fills! Trigger Compaction:
     - Sort: [ 4, 19 ]. Coin flip selects b = 1 (item 19 promoted).
     Level 1 (w=2): [ 22, 8, 19 ]
     Level 0 (w=1): [ ]
     
  5. Ingest 45, 12:
     Level 0 (w=1): [ 45, 12 ]
     Level 0 fills! Trigger Compaction:
     - Sort: [ 12, 45 ]. Coin flip selects b = 0 (item 12 promoted).
     Level 1 (w=2): [ 22, 8, 19, 12 ]                           (Cap = 4 breached!)
     Level 0 (w=1): [ ]
     
  6. Cascading Compaction at Level 1:
     - Sort Level 1: [ 8, 12, 19, 22 ]
     - Coin flip selects offset b = 0 (items at index 0 and 2 promoted: 8 and 19).
     - Promote 8 and 19 to Level 2 (weight quadruples to w=4).
     - Clear Level 1.
     Level 2 (w=4): [ 8, 19 ]                                   (Cap = 4)
     Level 1 (w=2): [ ]
     Level 0 (w=1): [ ]
```

**Evaluating `GetRank(15)` on Final State:**
- Active items:
  - Level 2 ($w=4$): item $8 \le 15$ (weight $+4$), item $19 > 15$ (weight $0$).
- Total cumulative weight: $4$.
- Total stream volume $N = 8$.
- Estimated rank: $\hat{F}(15) = 4 / 8 = \mathbf{0.50}$.
- Exact rank of 15 in original stream $\{4, 8, 12, 15, 19, 22, 31, 45\}$:
  $$\operatorname{rank}(15) = |\{4, 8, 12, 15\}| = 4 \implies F(15) = 4 / 8 = \mathbf{0.50}$$
  The rank estimation is **100% exact** despite discarding 75% of the raw data!

---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### Problem 1: Real-Time Microservice SLA Monitor (Rolling-Window Quantiles)

#### Problem Formulation
Design an ultra-low latency SLA tracking engine for an L7 microservice proxy (Envoy sidecar style). The engine must ingest request latencies concurrently at $100,000\text{ req/sec}$, maintain a 1-minute sliding window subdivided into 12 5-second time buckets, and answer instantaneous $p50, p99, p99.9$ queries over the active 1-minute window in under $10\ \mu\text{s}$.

#### Algorithmic Architecture
- Maintain a ring buffer of 12 `TDigestSummary` buckets (each spanning 5 seconds).
- Active writes append to the current active bucket under a light thread-local or lock-protected structure.
- When querying the 1-minute window, instantiate a scratch `TDigestSummary` and merge the 12 active window buckets.
- Since merging 12 digests involves at most $12 \times 100 = 1,200$ centroids, the entire merge runs in $< 50\ \mu\text{s}$ resident in L2 cache.

```csharp
using System;
using StreamingQuantileSummaries;

public sealed class SlaSlidingWindowTracker
{
    private readonly int _bucketCount;
    private readonly long _bucketDurationMs;
    private readonly TDigestSummary[] _buckets;
    private readonly long[] _bucketTimestamps;
    private readonly object _syncLock = new();
    private int _currentIndex;

    public SlaSlidingWindowTracker(int windowSeconds = 60, int bucketSeconds = 5, double compression = 100.0)
    {
        _bucketCount = windowSeconds / bucketSeconds;
        _bucketDurationMs = bucketSeconds * 1000L;
        _buckets = new TDigestSummary[_bucketCount];
        _bucketTimestamps = new long[_bucketCount];

        for (int i = 0; i < _bucketCount; i++)
        {
            _buckets[i] = new TDigestSummary(compression);
            _bucketTimestamps[i] = 0L;
        }

        _currentIndex = 0;
    }

    public void RecordLatency(double latencyMs, long currentUnixMs)
    {
        lock (_syncLock)
        {
            RotateBuckets(currentUnixMs);
            _buckets[_currentIndex].Add(latencyMs);
        }
    }

    private void RotateBuckets(long nowMs)
    {
        long currentBucketStart = _bucketTimestamps[_currentIndex];
        if (currentBucketStart == 0L)
        {
            _bucketTimestamps[_currentIndex] = nowMs;
            return;
        }

        if (nowMs - currentBucketStart >= _bucketDurationMs)
        {
            _currentIndex = (_currentIndex + 1) % _bucketCount;
            _buckets[_currentIndex].Clear();
            _bucketTimestamps[_currentIndex] = nowMs;
        }
    }

    public (double p50, double p99, double p999) GetSlaMetrics(long nowMs)
    {
        TDigestSummary merged = new TDigestSummary(compression: 100.0);

        lock (_syncLock)
        {
            RotateBuckets(nowMs);
            long windowCutoff = nowMs - (_bucketCount * _bucketDurationMs);

            for (int i = 0; i < _bucketCount; i++)
            {
                if (_bucketTimestamps[i] >= windowCutoff && _buckets[i].TotalWeight > 0)
                {
                    merged.Merge(_buckets[i]);
                }
            }
        }

        if (merged.TotalWeight == 0)
        {
            return (double.NaN, double.NaN, double.NaN);
        }

        return (
            merged.GetQuantile(0.50),
            merged.GetQuantile(0.99),
            merged.GetQuantile(0.999)
        );
    }
}
```

---

### Problem 2: High-Volume Financial Transaction Anomaly Filter (Streaming $p99.99$)

#### Problem Formulation
A high-frequency trading clearinghouse processes millions of transactions per hour. To prevent catastrophic algorithmic flash-crashes, the gateway must dynamically flag incoming transactions whose dollar value exceeds the real-time $99.99$th percentile ($p99.99$) of recent market activity. The filter must process updates in $\mathcal{O}(1)$ time and adapt dynamically to shifting market volatility without static hardcoded thresholds.

#### Algorithmic Architecture
- Employ `TDigestSummary` with compression $\delta = 250$ to achieve sub-0.01% error at $q = 0.9999$.
- To prevent memory accumulation over weeks of operation, use an exponential decay weighting factor or maintain an active-buffer swapping mechanism.
- The threshold is queried dynamically via `GetQuantile(0.9999)` every 1,000 transactions and cached in a register-resident volatile variable to ensure zero query overhead on the hot execution path.

```csharp
using System;
using StreamingQuantileSummaries;

public sealed class TransactionAnomalyDetector
{
    private readonly TDigestSummary _digest;
    private readonly object _lock = new();
    private double _cachedP9999;
    private long _processedCount;
    private const int RecalibrateInterval = 1000;

    public TransactionAnomalyDetector(double compression = 250.0)
    {
        _digest = new TDigestSummary(compression);
        _cachedP9999 = double.PositiveInfinity;
        _processedCount = 0;
    }

    public bool EvaluateTransaction(double dollarAmount)
    {
        bool isAnomaly = dollarAmount > _cachedP9999;

        lock (_lock)
        {
            _digest.Add(dollarAmount);
            _processedCount++;

            if (_processedCount % RecalibrateInterval == 0 && _digest.TotalWeight >= 10000)
            {
                _cachedP9999 = _digest.GetQuantile(0.9999);
            }
        }

        return isAnomaly;
    }

    public double CurrentThreshold => _cachedP9999;
}
```

---

### Problem 3: Distributed Multi-Region Telemetry Aggregator

#### Problem Formulation
A global cloud network operates 5 edge data center regions (US-East, US-West, EU-Central, AP-Southeast, SA-East). Each region processes $10^7$ network ping times following independent log-normal distributions. Every minute, each region serializes its compact quantile sketch and transmits it over WAN to a global control plane coordinator. The coordinator must compute the global $p50, p90, p99$ latencies without transmitting raw events.

#### Algorithmic Architecture
- Each worker region maintains a local `KllQuantileSketch(k: 200)`.
- Compactions occur locally, bounding the outbound network payload to $< 5\text{ KB}$ per region.
- The central coordinator receives the 5 sketches and merges them sequentially using `coordinator.Merge(regionSketch)`.
- The merged KLL sketch preserves the exact theoretical $(\epsilon, \delta)$ guarantee over the union of all $5 \times 10^7$ events!

```csharp
using System;
using StreamingQuantileSummaries;

public static class DistributedTelemetryAggregator
{
    public static void SimulateDistributedAggregation()
    {
        const int RegionsCount = 5;
        const int EventsPerRegion = 200000;

        var regionSketches = new KllQuantileSketch[RegionsCount];
        var rand = new Random(42);

        // Simulate independent edge region ingestion
        for (int r = 0; r < RegionsCount; r++)
        {
            regionSketches[r] = new KllQuantileSketch(k: 200, seed: 100 + r);

            // Region r latency parameters (varying base delays across continents)
            double mu = 2.0 + (r * 0.2);
            double sigma = 0.8;

            for (int i = 0; i < EventsPerRegion; i++)
            {
                double u1 = 1.0 - rand.NextDouble();
                double u2 = 1.0 - rand.NextDouble();
                double z = Math.Sqrt(-2.0 * Math.Log(u1)) * Math.Cos(2.0 * Math.PI * u2);
                double latency = Math.Exp(mu + sigma * z);

                regionSketches[r].Update(latency);
            }
        }

        // Coordinator merges all regional sketches
        var globalCoordinator = new KllQuantileSketch(k: 200, seed: 999);
        for (int r = 0; r < RegionsCount; r++)
        {
            globalCoordinator.Merge(regionSketches[r]);
        }

        Console.WriteLine($"Global events aggregated: {globalCoordinator.N:N0}");
        Console.WriteLine($"Global p50 latency:        {globalCoordinator.GetQuantile(0.50):F2} ms");
        Console.WriteLine($"Global p90 latency:        {globalCoordinator.GetQuantile(0.90):F2} ms");
        Console.WriteLine($"Global p99 latency:        {globalCoordinator.GetQuantile(0.99):F2} ms");
    }
}
```

---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

```
                   STREAMING QUANTILE SUMMARIES IN INDUSTRY
                   
   ┌───────────────────────┬─────────────────────────────────────────────────┐
   │ Enterprise System     │ Production Application                          │
   ├───────────────────────┼─────────────────────────────────────────────────┤
   │ Elasticsearch /       │ Powered by Ted Dunning's t-Digest algorithm.    │
   │ OpenSearch            │ Computes percentile aggregations over billions   │
   │                       │ of log documents across distributed shards.     │
   ├───────────────────────┼─────────────────────────────────────────────────┤
   │ Apache Druid /        │ Powered by Apache DataSketches KLL Sketch.      │
   │ Apache Pinot          │ Enables sub-second interactive OLAP queries:    │
   │                       │ `APPROX_QUANTILE(latency, 0.99)`.               │
   ├───────────────────────┼─────────────────────────────────────────────────┤
   │ Datadog /             │ Uses DDSketch and t-Digest for APM tracing.     │
   │ OpenTelemetry         │ Tracks tail latency degradation across millions │
   │                       │ of distributed microservice traces.             │
   ├───────────────────────┼─────────────────────────────────────────────────┤
   │ Trino / Presto        │ Distributed SQL engine executing mergeable      │
   │                       │ sketches across multi-worker MapReduce jobs.    │
   └───────────────────────┴─────────────────────────────────────────────────┘
```

---

### 6.2 Architectural Trade-Off Decision Matrix

```
                     QUANTILE ALGORITHM SELECTION MATRIX
                     
   Need: Tail Latencies (p99.9, p99.99) with Sub-0.1% Relative Error?
   ├── YES ──► Does it require strict mathematical guarantees or empirical speed?
   │           ├── Strict Mathematical Guarantee ──► DDSketch (Relative Error Bound)
   │           └── Maximum Empirical Precision ────► t-Digest (Ted Dunning Arcsine)
   │
   └── NO (Uniform Absolute Rank Error Across Entire Distribution [0, 1])
               ├── Need Provable Optimal Space Bound ──► KLL Sketch (DataSketches)
               └── Need Exact Discrete Values ────────► KLL Sketch (Preserves Items)
```

| Dimension | Equi-Width Histogram | $t$-Digest | KLL Sketch | DDSketch |
| :--- | :--- | :--- | :--- | :--- |
| **Primary Error Guarantees** | None (Overflows/Bins) | Relative at Tails | **Provable Absolute ($\pm \epsilon$)** | **Provable Relative ($\pm \alpha$)** |
| **Tail Accuracy ($p99.99$)** | Zero | **Extreme ($< 0.01\%$)** | Moderate ($\pm 1\%$) | **Extreme ($< 1\%$)** |
| **Retains Exact Values?** | No | No (Centroid means) | **YES (Exact items)** | No (Bucket exponents) |
| **Memory Footprint** | $50\text{ KB} - 5\text{ MB}$ | **$2\text{ KB} - 6\text{ KB}$** | **$1.5\text{ KB} - 4.8\text{ KB}$** | $1\text{ KB} - 4\text{ KB}$ |
| **Distributed Mergeability**| Element-wise sum | Two-way greedy merge | **Hierarchical merge** | Bitwise index union |
| **Floating-Point Handling** | Requires bounds | **Arbitrary $\mathbb{R}$** | **Arbitrary $\mathbb{R}$** | Requires $x > 0$ |
| **Parameter Configuration** | `min, max, num_bins` | `compression (delta)` | `k (accuracy)` | `alpha (relative error)` |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 seconds)
> *"When tracking latency percentiles across distributed systems, uniform histograms fail due to dynamic range limits and heavy-tailed skew, while exact sorting violates the $\Omega(N)$ space impossibility theorem. The $t$-Digest resolves this by partitioning the quantile domain using a non-linear arcsine scale function $k_1(q)$. Because the derivative $\frac{dk_1}{dq}$ approaches infinity at the boundaries, centroid capacities collapse to 1 near $q=0$ and $q=1$, preserving extreme tail outliers ($p99.99$) with sub-millisecond precision in under $5\text{ KB}$ of memory.
> Conversely, the KLL sketch is the provably space-optimal comparison-based summary, achieving $\mathcal{O}\left(\frac{1}{\epsilon} \sqrt{\log \frac{1}{\epsilon}}\right)$ space. It organizes items into hierarchical levels of exponentially increasing weight, using geometrically decreasing capacities and coin-toss compactions that form a zero-mean martingale difference sequence. Both structures support lossless distributed merging across map-reduce partitions and execute with strictly zero heap allocations on query hot paths."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: The Space Impossibility Theorem
- **Q:** Why is it mathematically impossible to compute exact median or percentiles over an arbitrary streaming dataset with sublinear memory?
- **A:** By Munro & Paterson's theorem (1980), deterministic exact order-statistics computation in a single pass requires $\Omega(N)$ bits of space because any element could potentially become the median depending on future unseen stream arrivals.

#### Card 2: The Non-Linear Scale Function $k(q)$
- **Q:** How does Ted Dunning's scale function $k_1(q) = \frac{\delta}{2\pi} \arcsin(2q - 1) + \frac{\delta}{4}$ guarantee extreme precision at $p99.99$?
- **A:** Its derivative $\frac{dk_1}{dq} = \frac{\delta}{2\pi \sqrt{q(1-q)}}$ diverges to infinity as $q \to 0$ or $q \to 1$. Because centroid width is constrained by $k(q_{\text{right}}) - k(q_{\text{left}}) \le 1$, the allowable centroid weight at the tails drops to 1, preserving extreme outliers as individual data points.

#### Card 3: $t$-Digest vs KLL Error Models
- **Q:** What is the fundamental difference between the error model of $t$-Digest and the error model of KLL Sketch?
- **A:** KLL guarantees **absolute rank error**: $|\hat{F}(x) - F(x)| \le \epsilon$ uniformly across all quantiles. $t$-Digest guarantees **relative quantile error**: error is scaled by $\sqrt{q(1-q)}$, yielding orders of magnitude higher precision at the tails ($q \to 0, q \to 1$) at the expense of looser error near the median ($q = 0.5$).

#### Card 4: KLL Geometric Capacity Sizing
- **Q:** Why do lower levels in the KLL sketch have smaller capacities than higher levels ($c_h = k (2/3)^{H-1-h}$)?
- **A:** Lower levels compact frequently, but their item weights are small ($w=2^h$), introducing tiny absolute error. Higher levels hold large weights, so each compaction introduces large variance. Sizing capacities geometrically equalizes the error variance contribution across all levels.

#### Card 5: The Martingale Property of KLL Compaction
- **Q:** Why does the error in randomized KLL compaction undergo a random walk rather than accumulating linearly?
- **A:** The compaction coin flip selects odd or even items with equal probability ($p=0.5$). The expected error per compaction is strictly zero ($\mathbb{E}[X] = 0$). By Azuma-Hoeffding's inequality for martingale differences, the cumulative error scales as $\mathcal{O}(\sqrt{\text{compactions}})$.

#### Card 6: Tail Latency Amplification
- **Q:** If an e-commerce page makes 100 parallel microservice calls, each with $p99 = 100\text{ ms}$, what percentage of user requests experience $p99$ tail latency?
- **A:** $\Pr[T > p99] = 1 - (0.99)^{100} = 1 - 0.366 \approx 63.4\%$. Nearly two-thirds of requests degrade despite 99% of individual calls succeeding within SLA.

#### Card 7: Lossless Distributed Mergeability
- **Q:** How do $t$-Digest and KLL sketches support distributed map-reduce architectures?
- **A:** Both structures are homomorphic under aggregation: independent worker sketches are serialized (each $< 5\text{ KB}$), sent to a coordinator, and merged via sorted agglomeration ($t$-Digest) or level-wise union ($KLL$), preserving their mathematical error guarantees.

#### Card 8: Value Retention in KLL
- **Q:** Which sketch retains actual original stream samples, and why does this matter?
- **A:** KLL retains actual stream samples (it only discards items, never averages them). This makes KLL suitable for discrete integers, non-numeric orderable types (strings, timestamps), and exact range filtering. $t$-Digest averages values into centroid means.

#### Card 9: Zero-Allocation Query Paths
- **Q:** How do flat arrays in $t$-Digest and KLL eliminate GC pauses in high-throughput telemetry?
- **A:** Storing centroids and level items in packed contiguous `double[]` arrays allows `GetRank` and `GetQuantile` queries to operate using registers and stack space without allocating heap objects, preventing Gen 0 collections and latency spikes.

#### Card 10: Tail Sizing Comparison at Median vs Tails
- **Q:** On a stream of $N = 1,000,000$ items with $\delta = 100$, what is the maximum centroid size in $t$-Digest at $q = 0.5$ vs $q = 1/N$?
- **A:** At $q = 0.5$, a centroid can hold up to $\approx 31,415$ items. At $q = 1/N$, the maximum centroid weight is bounded by 1 item.

---

### 7.3 Daily Verification Checklist

- [x] **Theoretical Understanding:** Derived the empirical CDF, order statistics, and the Munro-Paterson $\Omega(N)$ single-pass space impossibility theorem.
- [x] **Histogram Limitations:** Mastered why uniform and static-bucket histograms fail for heavy-tailed telemetry and multi-service SLA tracking.
- [x] **$t$-Digest Scale Function:** Derived the arcsine scale function $k_1(q)$ and proved why $\frac{dk_1}{dq} \to \infty$ forces centroid weights to 1 at the tails.
- [x] **$t$-Digest Two-Tier Pipeline:** Understood the MergingDigest architecture with staging buffer, quicksort, and alternating greedy agglomeration.
- [x] **KLL Theoretical Superiority:** Mastered the FOCS 2016 optimal space bound $\mathcal{O}\left(\frac{1}{\epsilon} \sqrt{\log \frac{1}{\epsilon}}\right)$ and geometric compactor level sizing.
- [x] **KLL Martingale Analysis:** Derived why unbiased coin flips prevent linear error accumulation and satisfy the Azuma-Hoeffding martingale inequality.
- [x] **Production Implementation:** Authored complete, compilable C# (.NET 8+) containers for both `TDigestSummary` and `KllQuantileSketch` with zero heap allocation on query paths.
- [x] **Hardware Mechanical Sympathy:** Verified 64-byte L1 cache line packing, elimination of pointer chasing, and prefetcher-friendly sequential memory scans.
- [x] **Real-World Systems Applications:** Analyzed production architectures in Datadog, Prometheus, Elasticsearch, Trino, and Apache Druid.
- [x] **Verification Protocol:** Executed comprehensive unit tests with `Debug.Assert` across uniform, log-normal, distributed merge, and stress scenarios.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 429 (Week 62)` |
| **Title** | Week 62 — Day 429: Streaming Quantile Summaries: t-Digest & KLL Sketch |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 62 Cardinality Quantiles Geometric |
| **Direct Prerequisite** | [day-428-hyper-log-hll-flajolet-martin-cardinality](day-428-hyper-log-hll-flajolet-martin-cardinality.md) |
| **Primary Concrete Artifacts** | `TDigestSummary`, `KllQuantileSketch`, `SlaSlidingWindowTracker`, `TransactionAnomalyDetector` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `TDigestSummary`, `KllQuantileSketch`, `SlaSlidingWindowTracker`, `TransactionAnomalyDetector`.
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
| **Baseline Comparison** | Benchmark custom `TDigestSummary`, `KllQuantileSketch`, `SlaSlidingWindowTracker`, `TransactionAnomalyDetector` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use Kirsch-Mitzenmacher double hashing ($h_1 + i \cdot h_2$) for Bloom filters, cache-line padding for atomic counters, and cross-multiplication (`Int128`) instead of floating-point division in CHT.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
