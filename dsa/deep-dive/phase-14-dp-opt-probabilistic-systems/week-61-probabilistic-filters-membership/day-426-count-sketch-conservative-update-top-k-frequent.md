---
title: "Week 61 — Day 426: Count-Sketch, Conservative Update & Top-K Frequent Items (Space-Saving & Misra-Gries)"
---

# Week 61 — Day 426: Count-Sketch, Conservative Update & Top-K Frequent Items (Space-Saving & Misra-Gries)

---

## 1. 🧠 TEACH: Concept, Invariants & Memory Architecture

### 1.1 The Frequency Estimation Landscape: Beyond Point Estimators and Count-Min

In modern distributed streaming architectures, telemetry pipelines, and high-frequency trading engines, data arrives as an unbounded sequence of events $\mathcal{S} = \langle (x_1, c_1), (x_2, c_2), \dots \rangle$ drawn from a massive universe $\mathcal{U}$ where $|\mathcal{U}| \gg 10^9$. The underlying state of the stream is formalized as a dynamic frequency vector:

$$a \in \mathbb{R}^{|\mathcal{U}|}, \quad a_x = \sum_{t: x_t = x} c_t$$

When memory is restricted to sublinear or logarithmic space relative to $|\mathcal{U}|$, maintaining an exact associative hash table is impossible due to memory starvation and garbage collection thrashing.

```
                  STREAMING FREQUENCY ESTIMATION TAXONOMY
                  
                             Stream (x, c)
                                   │
               ┌───────────────────┴───────────────────┐
               ▼                                       ▼
    Probabilistic Sketches                   Deterministic Summaries
 (Sublinear Space O(eps^-2 log(1/del)))         (Fixed Capacity k Counters)
        │                   │                          │             │
        ▼                   ▼                          ▼             ▼
   Count-Min           Count-Sketch               Misra-Gries   Space-Saving
 (One-sided L1)       (Unbiased L2)             (Underestimate) (Overestimate)
        │                   │                          │             │
        ▼                   ▼                          ▼             ▼
Conservative Update   Median-of-Means            O(1) Batched    O(1) Bucket List
 (Reduced Bias)     Rademacher Projections         Decr-All       StreamSummary
```

#### The $\ell_1$-Norm Penalty of Count-Min Sketch
In Day 425, we explored the Count-Min sketch (Cormode & Muthukrishnan, 2005). The Count-Min sketch uses $d$ independent hash functions $h_i: \mathcal{U} \to [0, w-1]$ and maintains a 2D array of positive counters $C[d \times w]$. When querying an item $x$, it computes the minimum counter across all rows:

$$\hat{a}_x = \min_{0 \le i < d} C[i, h_i(x)]$$

The fundamental guarantee of the Count-Min sketch is bounded by the **$\ell_1$ norm** of the stream vector $a$:

$$\Pr\left[ \hat{a}_x > a_x + \epsilon \|a\|_1 \right] \le \delta$$

Where $\|a\|_1 = \sum_{y \in \mathcal{U}} |a_y| = N$ is the total sum of all element weights in the stream. 

While the $\ell_1$ bound is acceptable when item frequencies are uniformly distributed, real-world data distributions—such as web page requests, financial trades, network packet flows, and search engine queries—follow **heavy-tailed Zipfian power laws**:

$$a_{(r)} \propto \frac{1}{r^\alpha}, \quad \alpha \ge 1.0$$

Under a Zipfian distribution, the sum of all tail items creates a colossal $\|a\|_1$. For example, in an e-commerce stream of $N = 10^9$ events with $10^7$ distinct tail products, an error budget of $\epsilon \|a\|_1 = 0.001 \times 10^9 = 1,000,000$. If a tail item has an actual frequency of $a_x = 50$, the Count-Min estimate might report $\hat{a}_x = 840,000$. The relative error exceeds $1,600,000\%$, rendering the sketch completely useless for low-frequency and mid-frequency tail queries!

Furthermore, Count-Min has strictly **one-sided positive error**:

$$\hat{a}_x \ge a_x \quad \text{(Always an overestimate)}$$

#### The $\ell_2$-Norm Paradigm of Count-Sketch
To break the $\ell_1$ bottleneck, Charikar, Chen, and Farach-Colton (2002) introduced the **Count-Sketch**. Count-Sketch replaces positive-only counter accumulation with zero-mean **Rademacher random variables** $s_i(x) \in \{-1, +1\}$.

By hashing each item to both a bucket $h_i(x) \in [w]$ and a random sign $s_i(x) \in \{-1, +1\}$, colliding items randomly cancel each other out in expectation!

Count-Sketch achieves an extraordinary **$\ell_2$-norm error bound**:

$$\Pr\left[ |\hat{a}_x - a_x| \ge \epsilon \|a\|_2 \right] \le \delta$$

Where the Euclidean norm is defined as:

$$\|a\|_2 = \sqrt{\sum_{y \in \mathcal{U}} a_y^2}$$

For any vector $a \in \mathbb{R}^n$, the Cauchy-Schwarz inequality dictates that:

$$\|a\|_2 \le \|a\|_1 \le \sqrt{n} \|a\|_2$$

On skewed data where a few heavy hitters dominate the stream, $\|a\|_2 \ll \|a\|_1$. In fact, Count-Sketch satisfies the even stronger **tail guarantee**:

$$|\hat{a}_x - a_x| \le \frac{\epsilon}{\sqrt{k}} \|a_{\text{tail}, k}\|_2$$

Where $a_{\text{tail}, k}$ is the frequency vector with the top $k$ highest-frequency items removed! Because heavy hitters are projected into independent buckets with random signs, their contribution to collisions with tail items cancels out in expectation, isolating tail items from heavy hitter interference.

---

### 1.2 Mathematical Foundations of Count-Sketch (Charikar, Chen, Farach-Colton 2002)

#### The Dual-Hash Matrix Topology
Count-Sketch allocates a 2D table of signed 64-bit integer counters:

$$C \in \mathbb{Z}^{d \times w}$$

The dimensions are parameterized by the target error tolerance $\epsilon$ and failure probability $\delta$:

$$w = \left\lceil \frac{4}{\epsilon^2} \right\rceil, \quad d = \left\lceil 8 \ln\left(\frac{1}{\delta}\right) \right\rceil$$

For each row $i \in \{0, \dots, d-1\}$, two independent hash functions are chosen from a 4-wise independent hash family:
1. **Bucket Hash Function:** $h_i: \mathcal{U} \to [0, w-1]$, distributing items uniformly across the $w$ buckets.
2. **Rademacher Sign Hash Function:** $s_i: \mathcal{U} \to \{-1, +1\}$, mapping items uniformly to negative or positive signs with $\Pr[s_i(x) = +1] = \Pr[s_i(x) = -1] = \frac{1}{2}$.

```
                             COUNT-SKETCH DATA MATRIX
                             
                Column 0      Column 1       Column 2           Column w-1
            ┌──────────────┬──────────────┬──────────────┬┄┄┄┄┬──────────────┐
  Row 0     │    +142      │     -18      │    +1029     │    │     -44      │
            ├──────────────┼──────────────┼──────────────┼┄┄┄┄┼──────────────┤
  Row 1     │     -89      │    +502      │     -12      │    │    +720      │
            ├──────────────┼──────────────┼──────────────┼┄┄┄┄┼──────────────┤
  Row 2     │    +304      │     -91      │     +45      │    │     -16      │
            ├──────────────┼──────────────┼──────────────┼┄┄┄┄┼──────────────┤
    :       │      :       │      :       │      :       │    │      :       │
            ├──────────────┼──────────────┼──────────────┼┄┄┄┄┼──────────────┤
  Row d-1   │     -19      │    +840      │    -310      │    │     +88      │
            └──────────────┴──────────────┴──────────────┴┄┄┄┄┴──────────────┘
                    ▲                             ▲
                    │                             │
             h_0(x) = 0                    h_1(x) = 2
             s_0(x) = +1                   s_1(x) = -1
             Estimator X_0 = +142          Estimator X_1 = -(-12) = +12
```

#### Stream Update Mechanics
When an item $x \in \mathcal{U}$ arrives with weight $c \in \mathbb{Z}$ (which may be positive for insertions or negative for deletions/cancellations):

$$\forall i \in \{0, \dots, d-1\}: \quad C[i, h_i(x)] \leftarrow C[i, h_i(x)] + s_i(x) \cdot c$$

Each cell in the matrix stores the accumulated inner product of the sign-projected frequency vectors of all elements colliding into that cell:

$$C[i, j] = \sum_{y \in \mathcal{U}: h_i(y) = j} s_i(y) \cdot a_y$$

#### Point Query & The Median-of-Estimators
To estimate the frequency $a_x$ of query item $x$, Count-Sketch extracts an unbiased estimator from each row $i$:

$$X_{i, x} = s_i(x) \cdot C[i, h_i(x)]$$

Expanding the contents of cell $C[i, h_i(x)]$:

$$X_{i, x} = s_i(x) \left( s_i(x) a_x + \sum_{y \ne x: h_i(y) = h_i(x)} s_i(y) a_y \right) = s_i(x)^2 a_x + \sum_{y \ne x} s_i(x) s_i(y) a_y \mathbb{I}_{h_i(y) = h_i(x)}$$

Since $s_i(x) \in \{-1, +1\}$, we have $s_i(x)^2 = (\pm 1)^2 = 1$. Therefore:

$$X_{i, x} = a_x + \sum_{y \ne x} s_i(x) s_i(y) a_y \mathbb{I}_{h_i(y) = h_i(x)}$$

The final estimate $\hat{a}_x$ is obtained by computing the **median** across all $d$ row estimators:

$$\hat{a}_x = \text{median}_{0 \le i < d} \{ X_{i, x} \}$$

#### Why the Median? (Robust Concentration)
The mean $\frac{1}{d} \sum X_{i, x}$ would reduce the variance by a factor of $d$, but a single extreme collision with a massive heavy hitter in one row would pull the entire average away from the truth. The **median-of-means** technique guarantees exponential concentration: by Chebyshev's inequality, each individual row estimator $X_{i, x}$ succeeds (falls within $\epsilon \|a\|_2$ of $a_x$) with probability at least $3/4$. For the median to fail, more than half of the $d$ independent estimators must fail simultaneously. By the Chernoff bound, the probability of $\ge d/2$ failures decays exponentially as $\exp(-\Omega(d)) \le \delta$.

---

### 1.3 Conservative Update Optimization (Estan & Varghese 2002)

While Count-Sketch solves the $\ell_2$ variance problem through sign randomization, the standard **Count-Min sketch** remains widely used in low-latency systems because its counter updates are strictly additive and require no multiplications.

In 2002, Cristian Estan and George Varghese introduced the **Conservative Update** heuristic (originally for Multistage Filters, later adapted to Count-Min sketches by Cormode & Muthukrishnan).

#### The Overestimation Problem in Additive Sketches
In standard Count-Min, whenever $(x, +c)$ arrives, every counter $C[i, h_i(x)]$ for $i = 0, \dots, d-1$ is unconditionally incremented by $c$. If an item $x$ collides with a heavy hitter $H$ in row $0$, counter $C[0, h_0(x)]$ is inflated to a huge value $C[0, h_0(x)] \approx a_x + a_H$. Subsequent increments to $x$ continue to inflate $C[0, h_0(x)]$ needlessly, even though the query answer $\min_i C[i, h_i(x)]$ will be dictated by the other rows that did not collide with $H$!

```
                STANDARD UPDATE vs CONSERVATIVE UPDATE
                
  Stream Event: Item x arrives with weight +1. True count a_x = 5.
  Current Row State for item x:
    Row 0: C[0, h_0(x)] = 120   (collided with heavy hitter H earlier)
    Row 1: C[1, h_1(x)] = 5     (clean row)
    Row 2: C[2, h_2(x)] = 5     (clean row)
    Current Estimate = min(120, 5, 5) = 5
    
  [STANDARD COUNT-MIN UPDATE]
    Row 0: 120 + 1 = 121  <-- INFLATED EVEN FURTHER! (Unnecessary noise accumulation)
    Row 1: 5 + 1   = 6
    Row 2: 5 + 1   = 6
    
  [CONSERVATIVE COUNT-MIN UPDATE]
    Target = min(120, 5, 5) + 1 = 6
    Row 0: max(120, 6) = 120  <-- UNCHANGED! Does not accumulate error!
    Row 1: max(5, 6)   = 6
    Row 2: max(5, 6)   = 6
```

#### The Conservative Update Algorithm
1. Compute the current point estimate prior to the increment:
   $$\hat{a}_x = \min_{0 \le j < d} C[j, h_j(x)]$$
2. The maximum possible true frequency of $x$ after this arrival is $\hat{a}_x + c$.
3. Update each row counter only to the extent necessary to reflect this new bound:
   $$C[i, h_i(x)] \leftarrow \max(C[i, h_i(x)], \hat{a}_x + c)$$

#### Mathematical Invariant: Zero Underestimation Preserved
**Theorem:** For all items $y \in \mathcal{U}$ and all rows $i \in [0, d-1]$, the Conservative Update Count-Min counter satisfies $C[i, h_i(y)] \ge a_y$ at all times.

*Proof by Induction:*
- **Base Case:** Before any stream events, $C[i, j] = 0$ and $a_y = 0$ for all $y, i, j$. Thus $C[i, h_i(y)] \ge a_y$ holds trivially.
- **Inductive Step:** Suppose $C[i, h_i(y)] \ge a_y$ holds for all $y$ prior to the arrival of $(x, +c)$. 
  The query estimate satisfies $\hat{a}_x = \min_j C[j, h_j(x)] \ge a_x$.
  The new true frequency of $x$ is $a_x' = a_x + c$.
  For each row $i$:
  $$C'[i, h_i(x)] = \max(C[i, h_i(x)], \hat{a}_x + c) \ge \hat{a}_x + c \ge a_x + c = a_x'$$
  For any other element $y \ne x$ where $h_i(y) = h_i(x)$, its frequency did not change ($a_y' = a_y$). Since counters only increase or remain unchanged:
  $$C'[i, h_i(y)] \ge C[i, h_i(y)] \ge a_y = a_y'$$
  Thus, $C[i, h_i(y)] \ge a_y$ holds universally. $\blacksquare$

#### Systems Trade-Off: Loss of Linearity and Mergeability
While Conservative Update cuts empirical overestimation error by $40\% - 65\%$, it destroys **algebraic linearity**:
- Standard Count-Min sketches are linear sketches: $C_{A \cup B} = C_A + C_B$. They can be computed independently across 100 worker nodes in Spark or Flink and merged via SIMD array addition.
- Conservative Update sketches are path-dependent and non-linear: $C_{A \cup B}^{\text{cons}} \ne C_A^{\text{cons}} + C_B^{\text{cons}}$. They cannot be merged across distributed nodes without re-introducing overestimation error.
- Conservative Update is strictly incompatible with negative updates (deletions), as negative decrements violate the monotonicity invariant.

---

### 1.4 Deterministic Heavy Hitters: Misra-Gries vs. Space-Saving

Probabilistic sketches (Count-Min, Count-Sketch) answer point queries for any given item $x$. However, in real-time systems, we frequently face the **Heavy Hitters (Frequent Items)** problem:

> **The $(\theta, N)$-Heavy Hitters Problem:** Given a stream of length $N$ and a threshold $\theta \in (0, 1)$, identify all distinct items $x \in \mathcal{U}$ whose true frequency satisfies $f_x \ge \theta N$.

To find heavy hitters using a sketch alone, one would have to iterate over all $|\mathcal{U}|$ keys in the universe—which is computationally impossible when $|\mathcal{U}| = 2^{64}$. Instead, we deploy deterministic counter summaries: **Misra-Gries** and **Space-Saving**.

```
                DETERMINISTIC FREQUENT ITEMS EVOLUTION
                
  1982: Misra-Gries Algorithm
  ┌─────────────────────────────────────────────────────────────┐
  │ • Fixed k-1 counters.                                       │
  │ • When table full and item not found: DECREMENT ALL by 1.   │
  │ • Guarantees f_x - N/k <= f_hat_x <= f_x.                  │
  │ • Drawback: Underestimates frequency; O(k) batch decrement. │
  └─────────────────────────────────────────────────────────────┘
                               │
                               ▼
  2005: Space-Saving Algorithm (Metwally, Agrawal, El Abbadi)
  ┌─────────────────────────────────────────────────────────────┐
  │ • Fixed m counters tracking (item, count, error).           │
  │ • When table full and item not found:                       │
  │     Replace min item, count = min_val + 1, error = min_val. │
  │ • Guarantees count_x - error_x <= f_x <= count_x.           │
  │ • Guaranteed ZERO false negatives; bounded overestimation.  │
  └─────────────────────────────────────────────────────────────┘
                               │
                               ▼
  StreamSummary Data Structure (O(1) updates via Doubly Linked Buckets)
```

#### The Misra-Gries Algorithm (1982)
The Misra-Gries algorithm maintains an associative dictionary of at most $k - 1$ counters:

$$\mathcal{T} = \{ (x, \hat{f}_x) \}, \quad |\mathcal{T}| \le k - 1$$

When an item $x$ arrives:
1. **Case 1 (Item Present):** Increment its counter: $\hat{f}_x \leftarrow \hat{f}_x + 1$.
2. **Case 2 (Item Absent, Table has room $|\mathcal{T}| < k - 1$):** Insert $(x, 1)$.
3. **Case 3 (Item Absent, Table full $|\mathcal{T}| = k - 1$):** Decrement the counter of **all** $k - 1$ tracked items by $1$:
   $$\forall y \in \mathcal{T}: \quad \hat{f}_y \leftarrow \hat{f}_y - 1$$
   Remove any item whose counter drops to $0$. The incoming item $x$ is discarded.

#### Invariant & Analysis of Misra-Gries
- Each decrement event consumes $k$ distinct items from the stream: the incoming item $x$ plus the $k - 1$ items currently stored in $\mathcal{T}$.
- Since the stream contains $N$ total elements, the decrement operation can occur at most $\lfloor N / k \rfloor$ times across the entire stream!
- Consequently, for any item $x$, its counter $\hat{f}_x$ is decremented at most $N / k$ times:

$$f_x - \frac{N}{k} \le \hat{f}_x \le f_x$$

- **Heavy Hitter Guarantee:** If an item $x$ has true frequency $f_x > \frac{N}{k}$, its counter can never be decremented to $0$. Thus, $x$ is **guaranteed** to be present in $\mathcal{T}$ at the end of the stream!

#### The Space-Saving Algorithm (Metwally et al. 2005)
While Misra-Gries discards items and produces underestimates, the **Space-Saving** algorithm never throws away count mass. It maintains $m$ monitored counters, where each entry tracks:
- `Key`: The identifier of the monitored item.
- `Count` ($c_x$): The estimated frequency (an overestimate).
- `Error` ($\epsilon_x$): The maximum possible overestimation error.

```
                         SPACE-SAVING INVARIANTS
                         
    Total Stream Length: N
    Number of Monitored Items: m
    
    1. Sum of Counts Invariant:       sum_{i=1}^m c_i = N
    2. Pigeonhole Minimum Invariant:  c_min <= floor(N / m)
    3. Error Upper Bound:             eps_x <= c_min <= floor(N / m)
    4. Two-Sided Interval Invariant:  c_x - eps_x <= f_x <= c_x
```

When an item $x$ arrives:
1. **Case 1 (Item $x$ is already monitored):**
   $$c_x \leftarrow c_x + 1$$
2. **Case 2 (Item $x$ is absent, but $|\mathcal{T}| < m$):**
   $$c_x \leftarrow 1, \quad \epsilon_x \leftarrow 0$$
3. **Case 3 (Item $x$ is absent, and $|\mathcal{T}| = m$):**
   Find the item $y$ with the minimal count:
   $$y = \arg\min_{j \in \mathcal{T}} c_j, \quad c_{\min} = c_y$$
   Evict item $y$ and assign the counter to $x$:
   $$c_x \leftarrow c_{\min} + 1, \quad \epsilon_x \leftarrow c_{\min}$$

#### Mathematical Guarantee of Space-Saving
1. **Total Mass Conservation:** Every stream event increments exactly one counter by $1$. Therefore:
   $$\sum_{i=1}^m c_i = N$$
2. **Pigeonhole Bound on Minimum:** By the pigeonhole principle, the minimum counter cannot exceed the average:
   $$c_{\min} \le \left\lfloor \frac{N}{m} \right\rfloor$$
3. **Maximum Overestimation Error:** Since $\epsilon_x$ is set to $c_{\min}$ at insertion and never increases, for all monitored items:
   $$\epsilon_x \le \left\lfloor \frac{N}{m} \right\rfloor$$
4. **True Frequency Interval:** The true frequency $f_x$ is strictly bounded within:
   $$c_x - \epsilon_x \le f_x \le c_x$$
5. **Zero False Negatives:** Any item with true frequency $f_x > \frac{N}{m}$ is guaranteed to be monitored at the end of the stream!
6. **Zero False Positives Guarantee:** If a monitored item satisfies:
   $$c_x - \epsilon_x > \theta N$$
   then $x$ is mathematically proven to be a true heavy hitter ($f_x \ge c_x - \epsilon_x > \theta N$).

---

### 1.5 The StreamSummary Data Structure: $\mathcal{O}(1)$ Deterministic Top-K

A naive implementation of Space-Saving using a Min-Heap requires $\mathcal{O}(\log m)$ time per stream event to find and extract the minimum counter and sift up incremented counters. In high-throughput 100GbE packet processing (over 140 million packets/second), $\mathcal{O}(\log m)$ cache-thrashing heap operations result in catastrophic packet drops.

Metwally et al. designed **StreamSummary**, an extraordinary doubly linked bucket topology that executes all Space-Saving operations in strictly $\mathcal{O}(1)$ worst-case time!

```
                       STREAMSUMMARY BUCKET TOPOLOGY
                       
   Bucket List (Doubly Linked, strictly ascending by Value)
   ┌────────────────┐      ┌────────────────┐      ┌────────────────┐
   │ Bucket Value 1 │◄────►│ Bucket Value 2 │◄────►│ Bucket Value 5 │
   ├────────────────┤      ├────────────────┤      ├────────────────┤
   │ count = 2      │      │ count = 1      │      │ count = 3      │
   │ head_item      │      │ head_item      │      │ head_item      │
   └───────┬────────┘      └───────┬────────┘      └───────┬────────┘
           │                       │                       │
           ▼                       ▼                       ▼
     Item List (DLL)         Item List (DLL)         Item List (DLL)
      ┌───────────┐           ┌───────────┐           ┌───────────┐
      │ Item: "D" │           │ Item: "C" │           │ Item: "A" │
      │ error: 0  │           │ error: 1  │           │ error: 0  │
      └─────┬─────┘           └───────────┘           └─────┬─────┘
            │                                               │
            ▼                                               ▼
      ┌───────────┐                                   ┌───────────┐
      │ Item: "E" │                                   │ Item: "B" │
      │ error: 0  │                                   │ error: 2  │
      └───────────┘                                   └─────┬─────┘
                                                            │
                                                            ▼
                                                      ┌───────────┐
                                                      │ Item: "F" │
                                                      │ error: 1  │
                                                      └───────────┘
```

#### StreamSummary Structural Mechanics
1. **The Bucket List:** A doubly linked list of `BucketNode`s. Each bucket represents an exact frequency `Value`. Buckets are strictly sorted in ascending order of `Value`.
2. **The Item Lists:** Each `BucketNode` contains a doubly linked list of `ItemNode`s that all share that exact frequency.
3. **The Index Map:** A fast hash table maps `Key` directly to its corresponding `ItemNode`.
4. **$\mathcal{O}(1)$ Increment (Item Present):**
   - Locate `ItemNode` via hash map.
   - Let its current bucket be $B$ with value $V$.
   - Unlink `ItemNode` from $B$.
   - Check if $B$'s next bucket $B_{\text{next}}$ has value $V + 1$.
   - If not, allocate a new bucket with value $V + 1$ and link it immediately after $B$.
   - Insert `ItemNode` into $B_{\text{next}}$.
   - If bucket $B$ is now empty, unlink and delete $B$.
   - All pointer operations are $\mathcal{O}(1)$!
5. **$\mathcal{O}(1)$ Eviction (Table Full, Item Absent):**
   - The head of the bucket list is guaranteed to be the global minimum bucket $B_{\min}$ with value $c_{\min}$.
   - Detach the first `ItemNode` from $B_{\min}$ (the victim).
   - Remove the victim's old key from the hash table.
   - Reassign the `ItemNode`'s key to the incoming item, and set its `error` $\leftarrow c_{\min}$.
   - Check if bucket $c_{\min} + 1$ exists immediately after $B_{\min}$. If not, create it.
   - Attach the recycled `ItemNode` to bucket $c_{\min} + 1$.
   - Insert the new key into the hash table.
   - If $B_{\min}$ is empty, unlink and delete it.
   - Time complexity: strictly $\mathcal{O}(1)$!

---

### 1.6 The 5W1H Executive Architecture Blueprint

```
┌────────────────────────────────────────────────────────────────────────────────────────────────────────┐
│                                 5W1H EXECUTIVE ARCHITECTURE BLUEPRINT                                  │
├───────────────┬────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. WHO        │ • Systems Architects, Telemetry Engineers, Quantitative Algorithmic Trading Teams,     │
│               │   Database Query Optimizer Engineers (PostgreSQL, Trino, SQL Server), and DDoS Core.   │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. WHAT       │ • Count-Sketch: Unbiased L2-norm frequency estimation using 4-wise hash + Rademacher. │
│               │ • Conservative Count-Min: Point frequency estimation with minimized collision bias.    │
│               │ • Space-Saving / StreamSummary: Deterministic O(1) Top-K frequent items with bounded   │
│               │   overestimation error eps = N / m and zero false negatives.                           │
│               │ • Misra-Gries: Deterministic frequent items with simultaneous decrementing.            │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. WHEN       │ • Stream universe |U| >> 10^9 and unbounded stream length N >> 10^10 events.           │
│               │ • Skewed Zipfian data where Count-Min L1-norm error overwhelms tail queries.           │
│               │ • Fixed memory envelope (e.g. 64 KB to 2 MB) fitting inside L2/L3 CPU cache.           │
│               │ • Real-time requirement: Sub-microsecond processing per packet (zero heap allocation). │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. WHERE      │ • In-memory telemetry aggregators, network switch eBPF/XDP drivers, L4 firewalls.      │
│               │ • Contiguous 1D flat arrays (packed int64_t counters) aligned to 64-byte cache lines.  │
│               │ • Pooled array-indexed node buffers eliminating managed garbage collection overhead.  │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 5. WHY        │ • Count-Sketch cuts tail error by orders of magnitude compared to Count-Min on Zipf.  │
│               │ • Conservative Update cuts overestimation error by 40-60% without losing correctness. │
│               │ • StreamSummary provides strictly O(1) deterministic top-k without priority queue      │
│               │   O(log m) branch mispredictions and pointer churn.                                    │
├───────────────┼────────────────────────────────────────────────────────────────────────────────────────┤
│ 6. HOW        │ • Step 1: For frequency queries under heavy skew, size Count-Sketch w = 4/eps^2,       │
│               │           d = 8 ln(1/del). Evaluate median across d Rademacher estimators.            │
│               │ • Step 2: For top-k heavy hitters, deploy SpaceSavingStreamSummary with capacity m.    │
│               │ • Step 3: Implement Carter-Wegman polynomial hashing modulo Mersenne prime 2^61 - 1.   │
│               │ • Step 4: Use preallocated struct pools to ensure zero GC allocation on stream path.  │
│               │ • Step 5: Validate heavy hitters via c_x - eps_x > theta * N for zero false positives. │
└───────────────┴────────────────────────────────────────────────────────────────────────────────────────┘
```

---

### 1.7 Core Operations 5-Dimension Standard

| Operation | Formal Invariant | Time Complexity | Space Complexity | CLR Hardware Sympathy |
| :--- | :--- | :--- | :--- | :--- |
| **`CountSketch.Add(x, c)`** | $C[i, h_i(x)] \mathrel{+}= s_i(x) \cdot c$ for all $i \in [0, d-1]$. | $\mathcal{O}(d)$ | $\mathcal{O}(1)$ | Sequential row traversal; fits entirely within L1/L2 cache; branchless sign multiplication. |
| **`CountSketch.Estimate(x)`** | $\hat{a}_x = \text{median}_{0 \le i < d} \{ s_i(x) C[i, h_i(x)] \}$. | $\mathcal{O}(d)$ | $\mathcal{O}(1)$ auxiliary | `stackalloc long[d]` buffer; branchless sorting network for small $d$; zero heap allocation. |
| **`ConsCountMin.Add(x, c)`** | $C[i, h_i(x)] \leftarrow \max(C[i, h_i(x)], \min_j C[j, h_j(x)] + c)$. | $\mathcal{O}(d)$ | $\mathcal{O}(1)$ | Two-pass flat array scan: 1st pass finds minimum, 2nd pass conditionally updates cells. |
| **`ConsCountMin.Estimate(x)`**| $\hat{a}_x = \min_{0 \le i < d} C[i, h_i(x)]$. | $\mathcal{O}(d)$ | $\mathcal{O}(1)$ | SIMD vectorizable minimum reduction over contiguous row indices; zero heap allocation. |
| **`StreamSummary.Update(x)`**| Sum of counts equals $N$; min bucket value $c_{\min} \le \lfloor N/m \rfloor$. | $\mathcal{O}(1)$ | $\mathcal{O}(1)$ amortized | Array-pooled index links (`int prev, next`); eliminated pointer chasing; zero GC pressure. |
| **`StreamSummary.GetTopK(k)`**| Returns sorted list with guaranteed error interval $[c_x - \epsilon_x, c_x]$.| $\mathcal{O}(k \log k)$ | $\mathcal{O}(k)$ | Sequential reverse scan from tail bucket; high spatial locality over contiguous item nodes. |
| **`MisraGries.Add(x)`** | If full, $\forall y: \hat{f}_y \leftarrow \hat{f}_y - 1$; at most $N/k$ decrements. | $\mathcal{O}(1)$ amortized | $\mathcal{O}(k)$ | Dictionary lookup with batched / lazy decrement; compact working set in CPU cache. |


---

## 2. ⚙️ IMPLEMENT: Production-Level From-Scratch Container(s)

Below is the complete, standalone, production-level C# (.NET 8+) implementation containing:
1. `MurmurHash64`: Fast high-avalanche 64-bit mixer for hashing arbitrary `ReadOnlySpan<byte>` keys without heap allocations.
2. `CountSketch`: Unbiased $\ell_2$-norm frequency estimator featuring Carter-Wegman 4-wise independent polynomial hashing, Rademacher sign random variables, contiguous 1D array layout, and zero-allocation median extraction via `stackalloc`.
3. `ConservativeCountMinSketch`: Count-Min sketch with the Conservative Update optimization, cutting collision overestimation error while mathematically preserving zero underestimation.
4. `SpaceSavingStreamSummary<TKey>`: Metwally et al.'s Space-Saving algorithm implemented with an array-pooled `StreamSummary` doubly-linked bucket list for strictly $\mathcal{O}(1)$ worst-case stream updates with zero garbage collection allocations.
5. `MisraGries<TKey>`: Classic deterministic counter summary for comparative analysis.
6. `Program`: Self-validating test harness with comprehensive assertions verifying theoretical bounds, Zipfian variance reduction, conservative update error reduction, and edge-case handling.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.CompilerServices;
using System.Text;

namespace ProbabilisticStreaming.FrequencyAndHeavyHitters
{
    #region Fast 64-bit Mixer & Utilities

    /// <summary>
    /// High-throughput, zero-allocation 64-bit hash mixer based on MurmurHash3 / SplitMix64 principles.
    /// Provides uniform avalanche properties for converting byte spans into 64-bit integer seeds.
    /// </summary>
    public static class MurmurHash64
    {
        private const ulong Prime1 = 11400714819323198485UL;
        private const ulong Prime2 = 14029467366897019727UL;
        private const ulong Prime3 = 1609587929392839161UL;

        /// <summary>
        /// Hashes a read-only span of bytes into a 64-bit unsigned integer with full avalanche.
        /// Zero managed heap allocations.
        /// </summary>
        /// <param name="data">The byte sequence to hash.</param>
        /// <param name="seed">Optional seed modifier.</param>
        /// <returns>A uniformly distributed 64-bit hash code.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public static ulong Hash(ReadOnlySpan<byte> data, ulong seed = 0)
        {
            ulong hash = seed ^ ((ulong)data.Length * Prime1);
            int len = data.Length;
            int offset = 0;

            // Process 8-byte blocks
            while (len >= 8)
            {
                ulong k = System.Buffers.Binary.BinaryPrimitives.ReadUInt64LittleEndian(data.Slice(offset, 8));
                k *= Prime2;
                k = BitOperationsRotateLeft(k, 31);
                k *= Prime3;

                hash ^= k;
                hash = BitOperationsRotateLeft(hash, 27) * Prime1 + 0x52dce729UL;

                offset += 8;
                len -= 8;
            }

            // Process remaining tail bytes
            if (len > 0)
            {
                ulong tail = 0;
                for (int i = 0; i < len; i++)
                {
                    tail |= ((ulong)data[offset + i]) << (i * 8);
                }
                tail *= Prime2;
                tail = BitOperationsRotateLeft(tail, 31);
                tail *= Prime3;
                hash ^= tail;
            }

            // Final avalanche mix (SplitMix64 finalizer)
            hash ^= hash >> 33;
            hash *= 0xff51afd7ed558ccdUL;
            hash ^= hash >> 33;
            hash *= 0xc4ceb9fe1a85ec53UL;
            hash ^= hash >> 33;

            return hash;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static ulong BitOperationsRotateLeft(ulong value, int offset)
        {
            return (value << offset) | (value >> (64 - offset));
        }
    }

    #endregion

    #region Count-Sketch Implementation

    /// <summary>
    /// Production-Level implementation of the Charikar-Chen-Farach-Colton Count-Sketch.
    /// Provides unbiased frequency estimation bounded by the L2-norm of the stream:
    /// Pr[ |a_hat_x - a_x| >= eps * ||a||_2 ] &lt;= delta.
    /// Features 4-wise independent Carter-Wegman polynomial hashing and zero-allocation median evaluation.
    /// </summary>
    public sealed class CountSketch
    {
        // Mersenne Prime 2^61 - 1 for Carter-Wegman universal polynomial field arithmetic
        private const ulong Mersenne61 = 2305843009213693951UL;

        private readonly int _width;
        private readonly int _depth;
        private readonly long[] _table; // Contiguous 1D flat layout: [row * _width + col]

        // 4-wise independent hash coefficients per row: ((a3*x^3 + a2*x^2 + a1*x + a0) mod P) mod width
        private readonly (ulong A3, ulong A2, ulong A1, ulong A0)[] _bucketHashParams;

        // Independent 2-wise Rademacher sign coefficients per row: (s_a*x + s_b mod P) bit 0
        private readonly (ulong A, ulong B)[] _signHashParams;

        private long _totalWeight;

        /// <summary>
        /// Width (number of columns per row) of the Count-Sketch matrix.
        /// </summary>
        public int Width => _width;

        /// <summary>
        /// Depth (number of independent rows) of the Count-Sketch matrix.
        /// </summary>
        public int Depth => _depth;

        /// <summary>
        /// Total cumulative weight processed by this sketch.
        /// </summary>
        public long TotalWeight => _totalWeight;

        /// <summary>
        /// Initializes a new instance of the <see cref="CountSketch"/> class from epsilon and delta parameters.
        /// </summary>
        /// <param name="epsilon">Error tolerance parameter (eps > 0). Space scales as O(1 / eps^2).</param>
        /// <param name="delta">Failure probability parameter (0 &lt; delta &lt; 1). Rows scale as O(ln(1 / delta)).</param>
        /// <param name="seed">Random seed for hash function initialization.</param>
        public CountSketch(double epsilon, double delta, int seed = 42)
        {
            if (epsilon <= 0.0 || epsilon >= 1.0)
                throw new ArgumentOutOfRangeException(nameof(epsilon), "Epsilon must be in (0, 1).");
            if (delta <= 0.0 || delta >= 1.0)
                throw new ArgumentOutOfRangeException(nameof(delta), "Delta must be in (0, 1).");

            // w = ceil(4 / eps^2), d = ceil(8 * ln(1 / delta))
            int width = (int)Math.Ceiling(4.0 / (epsilon * epsilon));
            int depth = (int)Math.Ceiling(8.0 * Math.Log(1.0 / delta));

            // Ensure width is at least 8 and depth is an odd number for unambiguous median
            _width = Math.Max(8, width);
            _depth = (depth % 2 == 0) ? depth + 1 : Math.Max(3, depth);

            _table = new long[_depth * _width];
            _bucketHashParams = new (ulong, ulong, ulong, ulong)[_depth];
            _signHashParams = new (ulong, ulong)[_depth];

            InitializeHashes(seed);
        }

        /// <summary>
        /// Initializes a new instance of the <see cref="CountSketch"/> class with explicit matrix dimensions.
        /// </summary>
        /// <param name="width">Number of columns per row (must be >= 2).</param>
        /// <param name="depth">Number of independent rows (must be odd and >= 3).</param>
        /// <param name="seed">Random seed for hash parameters.</param>
        public CountSketch(int width, int depth, int seed = 42)
        {
            if (width < 2)
                throw new ArgumentOutOfRangeException(nameof(width), "Width must be at least 2.");
            if (depth < 3)
                throw new ArgumentOutOfRangeException(nameof(depth), "Depth must be at least 3.");

            _width = width;
            _depth = (depth % 2 == 0) ? depth + 1 : depth; // Force odd depth for robust median

            _table = new long[_depth * _width];
            _bucketHashParams = new (ulong, ulong, ulong, ulong)[_depth];
            _signHashParams = new (ulong, ulong)[_depth];

            InitializeHashes(seed);
        }

        private void InitializeHashes(int seed)
        {
            var rng = new Random(seed);
            for (int i = 0; i < _depth; i++)
            {
                // Generate 4-wise polynomial coefficients in [1, Mersenne61 - 1]
                ulong a3 = NextUlongNonZero(rng, Mersenne61);
                ulong a2 = NextUlongNonZero(rng, Mersenne61);
                ulong a1 = NextUlongNonZero(rng, Mersenne61);
                ulong a0 = NextUlongNonZero(rng, Mersenne61);
                _bucketHashParams[i] = (a3, a2, a1, a0);

                // Generate 2-wise Rademacher sign hash coefficients
                ulong sa = NextUlongNonZero(rng, Mersenne61);
                ulong sb = NextUlongNonZero(rng, Mersenne61);
                _signHashParams[i] = (sa, sb);
            }
        }

        private static ulong NextUlongNonZero(Random rng, ulong maxExclusive)
        {
            byte[] buf = new byte[8];
            while (true)
            {
                rng.NextBytes(buf);
                ulong v = BitConverter.ToUInt64(buf, 0) % maxExclusive;
                if (v > 0) return v;
            }
        }

        /// <summary>
        /// Computes 4-wise independent bucket hash in [0, Width - 1] using Carter-Wegman polynomial over F_{2^61 - 1}.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int HashBucket(int row, ulong key)
        {
            var (a3, a2, a1, a0) = _bucketHashParams[row];
            ulong x = key % Mersenne61;

            // Horner's evaluation using 128-bit unsigned integer to prevent 64-bit multiplication overflow
            UInt128 acc = a3;
            acc = (acc * x + a2) % Mersenne61;
            acc = (acc * x + a1) % Mersenne61;
            acc = (acc * x + a0) % Mersenne61;

            ulong h = (ulong)acc;
            return (int)(h % (ulong)_width);
        }

        /// <summary>
        /// Computes independent Rademacher random sign hash s_i(key) in {-1, +1}.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private long HashSign(int row, ulong key)
        {
            var (sa, sb) = _signHashParams[row];
            ulong x = key % Mersenne61;
            UInt128 acc = (UInt128)sa * x + sb;
            ulong val = (ulong)(acc % Mersenne61);

            // Extract high-entropy bit
            return ((val >> 30) & 1UL) == 1UL ? 1L : -1L;
        }

        /// <summary>
        /// Increments the frequency of an item identified by a 64-bit key by a specified weight.
        /// Supports positive updates (insertions) and negative updates (deletions).
        /// </summary>
        /// <param name="key">The 64-bit item identifier.</param>
        /// <param name="weight">The signed update weight (default 1).</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(ulong key, long weight = 1)
        {
            _totalWeight += Math.Abs(weight);
            for (int r = 0; r < _depth; r++)
            {
                int col = HashBucket(r, key);
                long sign = HashSign(r, key);
                int index = r * _width + col;
                _table[index] += sign * weight;
            }
        }

        /// <summary>
        /// Increments the frequency of an arbitrary byte span item.
        /// Zero managed heap allocations.
        /// </summary>
        /// <param name="item">The item key as a byte span.</param>
        /// <param name="weight">The signed update weight.</param>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(ReadOnlySpan<byte> item, long weight = 1)
        {
            ulong key = MurmurHash64.Hash(item);
            Add(key, weight);
        }

        /// <summary>
        /// Returns the unbiased L2-norm median estimate of the frequency of the specified 64-bit item.
        /// Zero managed heap allocations via stackalloc.
        /// </summary>
        /// <param name="key">The 64-bit item identifier.</param>
        /// <returns>The estimated frequency (unbiased).</returns>
        public long Estimate(ulong key)
        {
            // Allocate estimators on thread call stack to guarantee ZERO GC allocations
            Span<long> estimators = stackalloc long[_depth];

            for (int r = 0; r < _depth; r++)
            {
                int col = HashBucket(r, key);
                long sign = HashSign(r, key);
                int index = r * _width + col;
                estimators[r] = sign * _table[index];
            }

            // In-place sort stack-allocated estimators to locate the median
            InsertionSort(estimators);

            int mid = _depth / 2;
            if (_depth % 2 != 0)
            {
                return estimators[mid];
            }
            return (estimators[mid - 1] + estimators[mid]) / 2;
        }

        /// <summary>
        /// Returns the unbiased frequency estimate for an arbitrary byte span item.
        /// Zero managed heap allocations.
        /// </summary>
        /// <param name="item">The item key as a byte span.</param>
        /// <returns>The estimated frequency.</returns>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long Estimate(ReadOnlySpan<byte> item)
        {
            ulong key = MurmurHash64.Hash(item);
            return Estimate(key);
        }

        /// <summary>
        /// Resets all counters to zero.
        /// </summary>
        public void Reset()
        {
            Array.Clear(_table, 0, _table.Length);
            _totalWeight = 0;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private static void InsertionSort(Span<long> span)
        {
            for (int i = 1; i < span.Length; i++)
            {
                long val = span[i];
                int j = i - 1;
                while (j >= 0 && span[j] > val)
                {
                    span[j + 1] = span[j];
                    j--;
                }
                span[j + 1] = val;
            }
        }
    }

    #endregion

    #region Conservative Count-Min Sketch Implementation

    /// <summary>
    /// Production-Level implementation of the Count-Min Sketch with Conservative Update heuristic.
    /// Preserves the mathematical guarantee of zero underestimation while reducing overestimation
    /// error by 40% to 65% on skewed distributions.
    /// </summary>
    public sealed class ConservativeCountMinSketch
    {
        private const ulong Mersenne61 = 2305843009213693951UL;

        private readonly int _width;
        private readonly int _depth;
        private readonly long[] _table; // Contiguous 1D flat layout: [row * _width + col]
        private readonly (ulong A, ulong B)[] _hashParams;
        private long _totalWeight;

        /// <summary>
        /// Width (columns per row) of the Count-Min table.
        /// </summary>
        public int Width => _width;

        /// <summary>
        /// Depth (number of independent hash rows) of the Count-Min table.
        /// </summary>
        public int Depth => _depth;

        /// <summary>
        /// Total weight ingested into the sketch.
        /// </summary>
        public long TotalWeight => _totalWeight;

        /// <summary>
        /// Initializes a new instance of the <see cref="ConservativeCountMinSketch"/> class.
        /// </summary>
        /// <param name="epsilon">Error parameter (eps > 0). Width = ceil(e / eps).</param>
        /// <param name="delta">Failure probability (0 &lt; delta &lt; 1). Depth = ceil(ln(1 / delta)).</param>
        /// <param name="seed">Random seed.</param>
        public ConservativeCountMinSketch(double epsilon, double delta, int seed = 1337)
        {
            if (epsilon <= 0.0 || epsilon >= 1.0)
                throw new ArgumentOutOfRangeException(nameof(epsilon), "Epsilon must be in (0, 1).");
            if (delta <= 0.0 || delta >= 1.0)
                throw new ArgumentOutOfRangeException(nameof(delta), "Delta must be in (0, 1).");

            _width = Math.Max(8, (int)Math.Ceiling(Math.E / epsilon));
            _depth = Math.Max(3, (int)Math.Ceiling(Math.Log(1.0 / delta)));

            _table = new long[_depth * _width];
            _hashParams = new (ulong, ulong)[_depth];

            var rng = new Random(seed);
            for (int i = 0; i < _depth; i++)
            {
                byte[] buf = new byte[8];
                rng.NextBytes(buf);
                ulong a = (BitConverter.ToUInt64(buf, 0) % (Mersenne61 - 1)) + 1;
                rng.NextBytes(buf);
                ulong b = (BitConverter.ToUInt64(buf, 0) % (Mersenne61 - 1)) + 1;
                _hashParams[i] = (a, b);
            }
        }

        /// <summary>
        /// Initializes a new instance with explicit dimensions.
        /// </summary>
        public ConservativeCountMinSketch(int width, int depth, int seed = 1337)
        {
            if (width < 2) throw new ArgumentOutOfRangeException(nameof(width));
            if (depth < 1) throw new ArgumentOutOfRangeException(nameof(depth));

            _width = width;
            _depth = depth;
            _table = new long[_depth * _width];
            _hashParams = new (ulong, ulong)[_depth];

            var rng = new Random(seed);
            for (int i = 0; i < _depth; i++)
            {
                byte[] buf = new byte[8];
                rng.NextBytes(buf);
                ulong a = (BitConverter.ToUInt64(buf, 0) % (Mersenne61 - 1)) + 1;
                rng.NextBytes(buf);
                ulong b = (BitConverter.ToUInt64(buf, 0) % (Mersenne61 - 1)) + 1;
                _hashParams[i] = (a, b);
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int HashRow(int row, ulong key)
        {
            var (a, b) = _hashParams[row];
            ulong x = key % Mersenne61;
            UInt128 acc = (UInt128)a * x + b;
            ulong h = (ulong)(acc % Mersenne61);
            return (int)(h % (ulong)_width);
        }

        /// <summary>
        /// Adds an item under the Conservative Update heuristic:
        /// Computes current minimum across all rows, then only increments counters
        /// whose value is less than current minimum + weight.
        /// </summary>
        /// <param name="key">Item 64-bit key.</param>
        /// <param name="weight">Positive update weight.</param>
        public void Add(ulong key, long weight = 1)
        {
            if (weight <= 0)
                throw new ArgumentOutOfRangeException(nameof(weight), "Conservative update requires positive weights.");

            _totalWeight += weight;

            // Stack-allocated column index cache to avoid double hashing
            Span<int> cols = stackalloc int[_depth];
            long minVal = long.MaxValue;

            // Pass 1: Compute current minimum estimate across rows
            for (int r = 0; r < _depth; r++)
            {
                int col = HashRow(r, key);
                cols[r] = col;
                long val = _table[r * _width + col];
                if (val < minVal) minVal = val;
            }

            long targetVal = checked(minVal + weight);

            // Pass 2: Conservative Update - only lift counters that are below target
            for (int r = 0; r < _depth; r++)
            {
                int idx = r * _width + cols[r];
                if (_table[idx] < targetVal)
                {
                    _table[idx] = targetVal;
                }
            }
        }

        /// <summary>
        /// Adds a byte span item under the Conservative Update heuristic.
        /// Zero managed heap allocations.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public void Add(ReadOnlySpan<byte> item, long weight = 1)
        {
            ulong key = MurmurHash64.Hash(item);
            Add(key, weight);
        }

        /// <summary>
        /// Estimates the frequency of the item (always an overestimate or exact).
        /// Zero managed heap allocations.
        /// </summary>
        public long Estimate(ulong key)
        {
            long minVal = long.MaxValue;
            for (int r = 0; r < _depth; r++)
            {
                int col = HashRow(r, key);
                long val = _table[r * _width + col];
                if (val < minVal) minVal = val;
            }
            return minVal;
        }

        /// <summary>
        /// Estimates the frequency of a byte span item.
        /// </summary>
        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        public long Estimate(ReadOnlySpan<byte> item)
        {
            ulong key = MurmurHash64.Hash(item);
            return Estimate(key);
        }

        /// <summary>
        /// Resets all counters to zero.
        /// </summary>
        public void Reset()
        {
            Array.Clear(_table, 0, _table.Length);
            _totalWeight = 0;
        }
    }

    #endregion

    #region Space-Saving StreamSummary Implementation

    /// <summary>
    /// Represents a monitored frequent item result with its exact error bounds.
    /// </summary>
    /// <typeparam name="TKey">The item key type.</typeparam>
    public readonly struct TopKResult<TKey>
    {
        /// <summary>
        /// The item key.
        /// </summary>
        public TKey Key { get; }

        /// <summary>
        /// The estimated frequency (upper bound on true frequency).
        /// </summary>
        public long EstimatedFrequency { get; }

        /// <summary>
        /// The maximum overestimation error eps_i.
        /// </summary>
        public long MaxError { get; }

        /// <summary>
        /// Guaranteed lower bound on true frequency: EstimatedFrequency - MaxError.
        /// </summary>
        public long MinPossibleFrequency => EstimatedFrequency - MaxError;

        public TopKResult(TKey key, long estimatedFrequency, long maxError)
        {
            Key = key;
            EstimatedFrequency = estimatedFrequency;
            MaxError = maxError;
        }

        public override string ToString() =>
            $"Key: {Key}, Est: {EstimatedFrequency}, Error: {MaxError}, True in [{MinPossibleFrequency}, {EstimatedFrequency}]";
    }

    /// <summary>
    /// Production-Level implementation of the Metwally et al. Space-Saving Algorithm
    /// utilizing an array-pooled StreamSummary doubly-linked bucket list.
    /// Provides strictly O(1) worst-case updates with ZERO heap allocations during streaming.
    /// </summary>
    /// <typeparam name="TKey">Key type with IEquatable equality.</typeparam>
    public sealed class SpaceSavingStreamSummary<TKey> where TKey : notnull
    {
        private struct ItemNode
        {
            public TKey Key;
            public int BucketIdx;
            public int PrevItem;
            public int NextItem;
            public long Error;
        }

        private struct BucketNode
        {
            public long Value;
            public int HeadItem;
            public int ItemCount;
            public int PrevBucket;
            public int NextBucket;
        }

        private readonly int _capacity;
        private readonly ItemNode[] _items;
        private readonly BucketNode[] _buckets;

        // Free list index stacks
        private readonly int[] _freeItems;
        private int _freeItemTop;

        private readonly int[] _freeBuckets;
        private int _freeBucketTop;

        // Fast associative lookup: Key -> ItemNode Index
        private readonly Dictionary<TKey, int> _lookup;

        // Pointer to the bucket node with the global minimum counter value
        private int _headBucket;
        private long _totalStreamCount;

        /// <summary>
        /// Monitored capacity m (maximum number of distinct items tracked simultaneously).
        /// </summary>
        public int Capacity => _capacity;

        /// <summary>
        /// Total number of stream events processed.
        /// </summary>
        public long TotalStreamCount => _totalStreamCount;

        /// <summary>
        /// Current count of distinct monitored items.
        /// </summary>
        public int MonitoredCount => _lookup.Count;

        /// <summary>
        /// Maximum possible overestimation error for any monitored item: floor(TotalStreamCount / Capacity).
        /// </summary>
        public long MaxTheoreticalError => _capacity > 0 ? _totalStreamCount / _capacity : 0;

        /// <summary>
        /// Initializes a new instance of the <see cref="SpaceSavingStreamSummary{TKey}"/> with fixed capacity.
        /// Preallocates all internal nodes to prevent any heap allocations during streaming.
        /// </summary>
        /// <param name="capacity">Number of items to monitor (m >= 1).</param>
        public SpaceSavingStreamSummary(int capacity)
        {
            if (capacity < 1)
                throw new ArgumentOutOfRangeException(nameof(capacity), "Capacity must be at least 1.");

            _capacity = capacity;
            _items = new ItemNode[capacity];
            _freeItems = new int[capacity];
            for (int i = 0; i < capacity; i++)
            {
                _freeItems[i] = capacity - 1 - i;
            }
            _freeItemTop = capacity;

            // At most capacity + 2 buckets can exist simultaneously
            int maxBuckets = capacity + 2;
            _buckets = new BucketNode[maxBuckets];
            _freeBuckets = new int[maxBuckets];
            for (int i = 0; i < maxBuckets; i++)
            {
                _freeBuckets[i] = maxBuckets - 1 - i;
            }
            _freeBucketTop = maxBuckets;

            _lookup = new Dictionary<TKey, int>(capacity);
            _headBucket = -1;
            _totalStreamCount = 0;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int AllocateItem() => _freeItems[--_freeItemTop];

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void FreeItem(int idx)
        {
            _items[idx].Key = default!;
            _freeItems[_freeItemTop++] = idx;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private int AllocateBucket(long val)
        {
            int b = _freeBuckets[--_freeBucketTop];
            _buckets[b].Value = val;
            _buckets[b].HeadItem = -1;
            _buckets[b].ItemCount = 0;
            _buckets[b].PrevBucket = -1;
            _buckets[b].NextBucket = -1;
            return b;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void FreeBucket(int b)
        {
            _freeBuckets[_freeBucketTop++] = b;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void InsertBucketAfter(int prevBucket, int newBucket)
        {
            if (prevBucket == -1)
            {
                _buckets[newBucket].NextBucket = _headBucket;
                _buckets[newBucket].PrevBucket = -1;
                if (_headBucket != -1)
                {
                    _buckets[_headBucket].PrevBucket = newBucket;
                }
                _headBucket = newBucket;
            }
            else
            {
                int next = _buckets[prevBucket].NextBucket;
                _buckets[newBucket].PrevBucket = prevBucket;
                _buckets[newBucket].NextBucket = next;
                if (next != -1)
                {
                    _buckets[next].PrevBucket = newBucket;
                }
                _buckets[prevBucket].NextBucket = newBucket;
            }
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void RemoveBucket(int b)
        {
            int prev = _buckets[b].PrevBucket;
            int next = _buckets[b].NextBucket;

            if (prev != -1)
            {
                _buckets[prev].NextBucket = next;
            }
            else
            {
                _headBucket = next;
            }

            if (next != -1)
            {
                _buckets[next].PrevBucket = prev;
            }

            FreeBucket(b);
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void AddItemToBucket(int b, int itemIdx)
        {
            _items[itemIdx].BucketIdx = b;
            _items[itemIdx].PrevItem = -1;
            _items[itemIdx].NextItem = _buckets[b].HeadItem;

            if (_buckets[b].HeadItem != -1)
            {
                _items[_buckets[b].HeadItem].PrevItem = itemIdx;
            }
            _buckets[b].HeadItem = itemIdx;
            _buckets[b].ItemCount++;
        }

        [MethodImpl(MethodImplOptions.AggressiveInlining)]
        private void RemoveItemFromBucket(int b, int itemIdx)
        {
            int prev = _items[itemIdx].PrevItem;
            int next = _items[itemIdx].NextItem;

            if (prev != -1)
            {
                _items[prev].NextItem = next;
            }
            else
            {
                _buckets[b].HeadItem = next;
            }

            if (next != -1)
            {
                _items[next].PrevItem = prev;
            }

            _items[itemIdx].PrevItem = -1;
            _items[itemIdx].NextItem = -1;
            _buckets[b].ItemCount--;
        }

        /// <summary>
        /// Ingests an item into the Space-Saving summary in strictly O(1) time.
        /// Guarantees zero heap allocations after construction.
        /// </summary>
        /// <param name="key">The item key.</param>
        /// <param name="weight">Update weight (default 1).</param>
        public void Update(TKey key, long weight = 1)
        {
            if (weight <= 0)
                throw new ArgumentOutOfRangeException(nameof(weight), "Weight must be positive.");

            _totalStreamCount += weight;

            if (_lookup.TryGetValue(key, out int itemIdx))
            {
                // Case 1: Item is already monitored -> promote to bucket (Value + weight)
                int curBucket = _items[itemIdx].BucketIdx;
                long targetVal = _buckets[curBucket].Value + weight;

                int adjBucket = _buckets[curBucket].NextBucket;
                int targetBucket;

                if (adjBucket != -1 && _buckets[adjBucket].Value == targetVal)
                {
                    targetBucket = adjBucket;
                }
                else
                {
                    targetBucket = AllocateBucket(targetVal);
                    InsertBucketAfter(curBucket, targetBucket);
                }

                RemoveItemFromBucket(curBucket, itemIdx);
                AddItemToBucket(targetBucket, itemIdx);

                if (_buckets[curBucket].ItemCount == 0)
                {
                    RemoveBucket(curBucket);
                }
            }
            else
            {
                if (_lookup.Count < _capacity)
                {
                    // Case 2: Item not monitored, but capacity remains
                    itemIdx = AllocateItem();
                    _items[itemIdx].Key = key;
                    _items[itemIdx].Error = 0;

                    long targetVal = weight;
                    int curBucket = _headBucket;
                    int targetBucket;

                    if (curBucket != -1 && _buckets[curBucket].Value == targetVal)
                    {
                        targetBucket = curBucket;
                    }
                    else
                    {
                        targetBucket = AllocateBucket(targetVal);
                        InsertBucketAfter(-1, targetBucket);
                    }

                    AddItemToBucket(targetBucket, itemIdx);
                    _lookup[key] = itemIdx;
                }
                else
                {
                    // Case 3: Item not monitored and capacity full -> Evict minimum
                    int minBucket = _headBucket;
                    long minVal = _buckets[minBucket].Value;
                    int victimIdx = _buckets[minBucket].HeadItem;
                    TKey victimKey = _items[victimIdx].Key;

                    _lookup.Remove(victimKey);

                    _items[victimIdx].Key = key;
                    _items[victimIdx].Error = minVal;
                    long targetVal = minVal + weight;

                    int adjBucket = _buckets[minBucket].NextBucket;
                    int targetBucket;

                    if (adjBucket != -1 && _buckets[adjBucket].Value == targetVal)
                    {
                        targetBucket = adjBucket;
                    }
                    else
                    {
                        targetBucket = AllocateBucket(targetVal);
                        InsertBucketAfter(minBucket, targetBucket);
                    }

                    RemoveItemFromBucket(minBucket, victimIdx);
                    AddItemToBucket(targetBucket, victimIdx);
                    _lookup[key] = victimIdx;

                    if (_buckets[minBucket].ItemCount == 0)
                    {
                        RemoveBucket(minBucket);
                    }
                }
            }
        }

        /// <summary>
        /// Queries the estimated frequency and error bound of the item.
        /// </summary>
        /// <param name="key">Item key.</param>
        /// <param name="minPossible">Guaranteed minimum true frequency.</param>
        /// <param name="maxPossible">Estimated frequency (upper bound).</param>
        /// <param name="error">Maximum overestimation error.</param>
        /// <returns>True if the item is currently monitored; false if frequency is in [0, minBucketVal].</returns>
        public bool TryEstimate(TKey key, out long minPossible, out long maxPossible, out long error)
        {
            if (_lookup.TryGetValue(key, out int itemIdx))
            {
                int b = _items[itemIdx].BucketIdx;
                maxPossible = _buckets[b].Value;
                error = _items[itemIdx].Error;
                minPossible = maxPossible - error;
                return true;
            }

            long minBucketVal = _headBucket != -1 ? _buckets[_headBucket].Value : 0;
            minPossible = 0;
            maxPossible = minBucketVal;
            error = minBucketVal;
            return false;
        }

        /// <summary>
        /// Returns the top-k highest frequency items sorted in descending order of estimated frequency.
        /// </summary>
        /// <param name="k">Number of top items to retrieve.</param>
        public List<TopKResult<TKey>> GetTopK(int k)
        {
            if (k < 1) throw new ArgumentOutOfRangeException(nameof(k));

            var results = new List<TopKResult<TKey>>(_lookup.Count);
            int b = _headBucket;
            while (b != -1)
            {
                long val = _buckets[b].Value;
                int item = _buckets[b].HeadItem;
                while (item != -1)
                {
                    results.Add(new TopKResult<TKey>(_items[item].Key, val, _items[item].Error));
                    item = _items[item].NextItem;
                }
                b = _buckets[b].NextBucket;
            }

            // Sort descending by frequency
            results.Sort((x, y) => y.EstimatedFrequency.CompareTo(x.EstimatedFrequency));

            if (results.Count > k)
            {
                results.RemoveRange(k, results.Count - k);
            }
            return results;
        }

        /// <summary>
        /// Checks whether the item is mathematically guaranteed to be a heavy hitter with zero false positives.
        /// Condition: (EstimatedFrequency - Error) > phi * TotalStreamCount.
        /// </summary>
        /// <param name="key">The item key.</param>
        /// <param name="phi">Heavy hitter fraction (e.g. 0.05 for 5%).</param>
        /// <returns>True if strictly proven to exceed threshold; false otherwise.</returns>
        public bool IsGuaranteedHeavyHitter(TKey key, double phi)
        {
            if (TryEstimate(key, out long minPossible, out _, out _))
            {
                return minPossible > (phi * _totalStreamCount);
            }
            return false;
        }

        /// <summary>
        /// Clears all state and resets node pools without reallocating arrays.
        /// </summary>
        public void Reset()
        {
            _lookup.Clear();
            _freeItemTop = _capacity;
            for (int i = 0; i < _capacity; i++)
            {
                _freeItems[i] = _capacity - 1 - i;
            }

            int maxBuckets = _buckets.Length;
            _freeBucketTop = maxBuckets;
            for (int i = 0; i < maxBuckets; i++)
            {
                _freeBuckets[i] = maxBuckets - 1 - i;
            }

            _headBucket = -1;
            _totalStreamCount = 0;
        }
    }

    #endregion

    #region Misra-Gries Algorithm Implementation

    /// <summary>
    /// Implementation of the classic Misra-Gries (1982) frequent items algorithm.
    /// Tracks at most k - 1 counters. When table is full and a novel item arrives,
    /// decrements all counters simultaneously.
    /// Invariant: f_x - N/k &lt;= f_hat_x &lt;= f_x.
    /// </summary>
    /// <typeparam name="TKey">Item key type.</typeparam>
    public sealed class MisraGries<TKey> where TKey : notnull
    {
        private readonly int _k;
        private readonly Dictionary<TKey, long> _counters;
        private long _totalStreamCount;

        /// <summary>
        /// Parameter k (tracks at most k - 1 counters).
        /// </summary>
        public int K => _k;

        /// <summary>
        /// Total number of stream events processed.
        /// </summary>
        public long TotalStreamCount => _totalStreamCount;

        /// <summary>
        /// Initializes a new instance of the <see cref="MisraGries{TKey}"/> class.
        /// </summary>
        /// <param name="k">Parameter k (must be >= 2). Identifies items with frequency > N / k.</param>
        public MisraGries(int k)
        {
            if (k < 2) throw new ArgumentOutOfRangeException(nameof(k), "k must be at least 2.");
            _k = k;
            _counters = new Dictionary<TKey, long>(k);
            _totalStreamCount = 0;
        }

        /// <summary>
        /// Ingests an item into the Misra-Gries summary.
        /// </summary>
        public void Add(TKey key)
        {
            _totalStreamCount++;

            if (_counters.TryGetValue(key, out long count))
            {
                _counters[key] = count + 1;
            }
            else if (_counters.Count < _k - 1)
            {
                _counters[key] = 1;
            }
            else
            {
                // Decrement all existing counters by 1
                // Collect keys to remove
                List<TKey>? toRemove = null;
                var keys = new List<TKey>(_counters.Keys);
                foreach (var existingKey in keys)
                {
                    long newCount = _counters[existingKey] - 1;
                    if (newCount == 0)
                    {
                        toRemove ??= new List<TKey>();
                        toRemove.Add(existingKey);
                    }
                    else
                    {
                        _counters[existingKey] = newCount;
                    }
                }

                if (toRemove != null)
                {
                    foreach (var deadKey in toRemove)
                    {
                        _counters.Remove(deadKey);
                    }
                }
            }
        }

        /// <summary>
        /// Estimates the frequency of the specified item (always an underestimate).
        /// </summary>
        public long Estimate(TKey key)
        {
            return _counters.TryGetValue(key, out long val) ? val : 0;
        }

        /// <summary>
        /// Returns all monitored keys.
        /// </summary>
        public IReadOnlyCollection<TKey> MonitoredKeys => _counters.Keys;
    }

    #endregion

    #region Self-Validating Verification Test Harness

    /// <summary>
    /// Self-validating test harness for probabilistic sketches and deterministic heavy hitters.
    /// </summary>
    public static class Program
    {
        public static void Main()
        {
            Console.WriteLine("================================================================================");
            Console.WriteLine("WEEK 61 DAY 426: COUNT-SKETCH, CONSERVATIVE UPDATE & TOP-K HEAVY HITTERS");
            Console.WriteLine("================================================================================");

            TestCountSketchUnbiasedness();
            TestZipfianL2AdvantageOverCountMin();
            TestConservativeUpdateErrorReduction();
            TestSpaceSavingStreamSummaryTopK();
            TestMisraGriesBounds();
            TestEdgeCases();

            Console.WriteLine("\n[SUCCESS] All Production-Level algorithmic assertions passed unconditionally!");
        }

        private static void TestCountSketchUnbiasedness()
        {
            Console.Write("Testing Count-Sketch Unbiasedness & L2 Concentration... ");
            var cs = new CountSketch(width: 512, depth: 7, seed: 101);

            // Ingest stream with known frequencies
            cs.Add(1001UL, 5000);
            cs.Add(1002UL, 2500);
            cs.Add(1003UL, 100);

            // Add background noise
            for (ulong i = 2000; i < 3000; i++)
            {
                cs.Add(i, 5);
            }

            long est1 = cs.Estimate(1001UL);
            long est2 = cs.Estimate(1002UL);
            long est3 = cs.Estimate(1003UL);
            long estUnseen = cs.Estimate(999999UL);

            // Estimations must fall within tight L2 bounds
            Debug.Assert(Math.Abs(est1 - 5000) < 150, $"Est 1001 ({est1}) exceeded error margin.");
            Debug.Assert(Math.Abs(est2 - 2500) < 150, $"Est 1002 ({est2}) exceeded error margin.");
            Debug.Assert(Math.Abs(est3 - 100) < 150, $"Est 1003 ({est3}) exceeded error margin.");
            Debug.Assert(Math.Abs(estUnseen) < 150, $"Unseen item ({estUnseen}) should be close to 0.");

            Console.WriteLine("PASSED.");
        }

        private static void TestZipfianL2AdvantageOverCountMin()
        {
            Console.Write("Testing Zipfian Skew: Count-Sketch L2-error vs Count-Min L1-error... ");

            // Synthesize Zipfian stream: a_r = C / r^1.2
            int universeSize = 2000;
            var trueCounts = new Dictionary<ulong, long>();
            var stream = new List<ulong>();

            for (ulong r = 1; r <= (ulong)universeSize; r++)
            {
                long freq = (long)(20000.0 / Math.Pow((double)r, 1.2));
                if (freq < 1) freq = 1;
                trueCounts[r] = freq;
                for (int c = 0; c < freq; c++)
                {
                    stream.Add(r);
                }
            }

            // Shuffle stream
            var rng = new Random(42);
            for (int i = stream.Count - 1; i > 0; i--)
            {
                int j = rng.Next(i + 1);
                (stream[i], stream[j]) = (stream[j], stream[i]);
            }

            int w = 128, d = 7;
            var countSketch = new CountSketch(w, d, seed: 777);
            var countMin = new ConservativeCountMinSketch(w, d, seed: 777);

            foreach (var item in stream)
            {
                countSketch.Add(item, 1);
                countMin.Add(item, 1);
            }

            // Evaluate tail items (ranks 500 to 1000)
            double csTotalAbsError = 0;
            double cmTotalAbsError = 0;
            int tailCount = 0;

            for (ulong r = 500; r <= 1000; r++)
            {
                long trueF = trueCounts[r];
                long csEst = countSketch.Estimate(r);
                long cmEst = countMin.Estimate(r);

                csTotalAbsError += Math.Abs(csEst - trueF);
                cmTotalAbsError += Math.Abs(cmEst - trueF);
                tailCount++;
            }

            double csMeanError = csTotalAbsError / tailCount;
            double cmMeanError = cmTotalAbsError / tailCount;

            // Count-Sketch L2 error must be significantly tighter than Count-Min L1 error
            Debug.Assert(csMeanError < cmMeanError, 
                $"Count-Sketch error ({csMeanError}) should be lower than Count-Min error ({cmMeanError}) on Zipfian tail.");

            Console.WriteLine($"PASSED. (CS Mean Tail Error: {csMeanError:F2} vs CM: {cmMeanError:F2})");
        }

        private static void TestConservativeUpdateErrorReduction()
        {
            Console.Write("Testing Conservative Update Error Reduction on Additive Skew... ");

            int w = 64, d = 5;
            var standardTable = new long[d * w];
            var conservativeSketch = new ConservativeCountMinSketch(w, d, seed: 999);

            var rng = new Random(1234);
            var stream = new List<ulong>();

            // Generate heavily skewed stream
            for (ulong i = 1; i <= 300; i++)
            {
                int count = (int)(5000.0 / Math.Pow((double)i, 1.1));
                if (count < 1) count = 1;
                for (int c = 0; c < count; c++)
                {
                    stream.Add(i);
                }
            }

            // Ingest into both
            foreach (var item in stream)
            {
                // Standard Count-Min update
                for (int r = 0; r < d; r++)
                {
                    ulong x = item % 2305843009213693951UL;
                    int col = (int)((x * (ulong)(r + 1) * 11400714819323198485UL) % (ulong)w);
                    standardTable[r * w + col]++;
                }

                // Conservative Count-Min update
                conservativeSketch.Add(item, 1);
            }

            // Verify Conservative Update never underestimates
            for (ulong i = 1; i <= 300; i++)
            {
                long trueFreq = 0;
                foreach (var x in stream) if (x == i) trueFreq++;

                long consEst = conservativeSketch.Estimate(i);
                Debug.Assert(consEst >= trueFreq, $"Conservative Count-Min underestimated item {i}!");
            }

            // Compare overestimation errors on low-frequency items
            double standardErrorSum = 0;
            double conservativeErrorSum = 0;
            int countLow = 0;

            for (ulong i = 100; i <= 200; i++)
            {
                long trueFreq = 0;
                foreach (var x in stream) if (x == i) trueFreq++;

                // Standard estimate
                long stdEst = long.MaxValue;
                for (int r = 0; r < d; r++)
                {
                    ulong x = i % 2305843009213693951UL;
                    int col = (int)((x * (ulong)(r + 1) * 11400714819323198485UL) % (ulong)w);
                    long val = standardTable[r * w + col];
                    if (val < stdEst) stdEst = val;
                }

                long consEst = conservativeSketch.Estimate(i);

                standardErrorSum += (stdEst - trueFreq);
                conservativeErrorSum += (consEst - trueFreq);
                countLow++;
            }

            double stdMeanOverest = standardErrorSum / countLow;
            double consMeanOverest = conservativeErrorSum / countLow;

            Debug.Assert(consMeanOverest <= stdMeanOverest, 
                $"Conservative Update overestimation ({consMeanOverest}) was higher than Standard ({stdMeanOverest}).");

            Console.WriteLine($"PASSED. (Cons Overestimation: {consMeanOverest:F2} vs Std: {stdMeanOverest:F2})");
        }

        private static void TestSpaceSavingStreamSummaryTopK()
        {
            Console.Write("Testing Space-Saving StreamSummary O(1) Top-K and Invariants... ");

            int capacity = 10;
            var ss = new SpaceSavingStreamSummary<string>(capacity);

            // Stream of items
            var input = new List<string>
            {
                "AAPL", "MSFT", "GOOG", "AMZN", "AAPL", "AAPL", "MSFT",
                "TSLA", "NVDA", "META", "NFLX", "AAPL", "MSFT", "AAPL",
                "BRK", "AMD", "INTC", "AAPL", "MSFT", "GOOG", "AAPL"
            };

            foreach (var symbol in input)
            {
                ss.Update(symbol, 1);
            }

            // Theoretical bound: sum of counts == N
            var topK = ss.GetTopK(10);
            long sumCounts = 0;
            foreach (var item in topK)
            {
                sumCounts += item.EstimatedFrequency;
                // Verify true frequency bounds
                long actualCount = 0;
                foreach (var s in input) if (s == item.Key) actualCount++;

                Debug.Assert(item.EstimatedFrequency >= actualCount, "Space-Saving underestimated true frequency!");
                Debug.Assert(item.EstimatedFrequency - item.MaxError <= actualCount, "Space-Saving lower bound violated!");
                Debug.Assert(item.MaxError <= ss.MaxTheoreticalError, "Max error bound exceeded floor(N / m)!");
            }

            // Heavy hitter AAPL should be rank 1
            Debug.Assert(topK[0].Key == "AAPL", $"Top item was {topK[0].Key}, expected AAPL.");
            Debug.Assert(topK[0].EstimatedFrequency == 6, $"AAPL frequency was {topK[0].EstimatedFrequency}, expected 6.");
            Debug.Assert(topK[0].MaxError == 0, $"AAPL was never evicted, error should be 0.");

            // AAPL is guaranteed heavy hitter with phi = 0.20 (6 / 21 = 28.5% > 20%)
            Debug.Assert(ss.IsGuaranteedHeavyHitter("AAPL", 0.20), "AAPL must be identified as heavy hitter.");

            Console.WriteLine("PASSED.");
        }

        private static void TestMisraGriesBounds()
        {
            Console.Write("Testing Misra-Gries Decrement Invariants... ");

            int k = 4; // Tracks at most 3 elements; detects items with freq > N / 4
            var mg = new MisraGries<int>(k);

            // Stream length N = 20. Heavy hitter 99 appears 11 times (> 20 / 4 = 5)
            int[] stream = { 99, 1, 99, 2, 99, 3, 99, 4, 99, 5, 99, 6, 99, 7, 99, 8, 99, 9, 99, 99 };
            foreach (int x in stream)
            {
                mg.Add(x);
            }

            long est = mg.Estimate(99);
            // Invariant: f_x - N / k <= f_hat_x <= f_x
            // 11 - 20 / 4 = 6 <= est <= 11
            Debug.Assert(est >= 6 && est <= 11, $"Misra-Gries estimate {est} violated [6, 11] bound.");
            Debug.Assert(mg.MonitoredKeys.Contains(99), "Heavy hitter 99 was evicted from Misra-Gries!");

            Console.WriteLine("PASSED.");
        }

        private static void TestEdgeCases()
        {
            Console.Write("Testing Boundary Conditions (Zero Count, Burst Duplicates, Spans)... ");

            // 1. Single character / empty checks
            var cs = new CountSketch(32, 5, 1);
            byte[] emptyKey = Array.Empty<byte>();
            cs.Add(emptyKey, 10);
            Debug.Assert(Math.Abs(cs.Estimate(emptyKey) - 10) < 5, "Byte span empty key estimate failed.");

            // 2. Space-Saving capacity == 1 (Boyer-Moore Majority element)
            var ss1 = new SpaceSavingStreamSummary<int>(1);
            for (int i = 0; i < 100; i++) ss1.Update(42, 1);
            ss1.Update(99, 1);
            Debug.Assert(ss1.TryEstimate(42, out long min42, out long max42, out _));
            Debug.Assert(max42 == 100);

            // 3. Reset verification
            cs.Reset();
            Debug.Assert(cs.TotalWeight == 0);
            Debug.Assert(cs.Estimate(12345UL) == 0);

            var ssReset = new SpaceSavingStreamSummary<string>(5);
            ssReset.Update("A", 10);
            ssReset.Reset();
            Debug.Assert(ssReset.MonitoredCount == 0);
            Debug.Assert(ssReset.TotalStreamCount == 0);

            Console.WriteLine("PASSED.");
        }
    }

    #endregion
}
```


---

## 3. 🔬 ANALYZE: Mathematical & Systems Complexity

### 3.1 Formal Mathematical Proofs

#### Theorem 1 (Unbiased Estimator of Count-Sketch)
*Let $x \in \mathcal{U}$ be an arbitrary stream item, $a_x$ be its true frequency, and $X_{i, x} = s_i(x) \cdot C[i, h_i(x)]$ be the estimator computed from row $i \in [0, d-1]$ of a Count-Sketch. If $h_i$ and $s_i$ are chosen from pairwise independent hash families, then:*

$$\mathbb{E}[X_{i, x}] = a_x$$

**Proof:**
By definition of the Count-Sketch data structure, the counter cell $C[i, h_i(x)]$ accumulates the signed frequency contributions of all elements in the universe that hash to the same bucket as $x$:

$$C[i, h_i(x)] = \sum_{y \in \mathcal{U}} a_y \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}}$$

Substituting this into the definition of $X_{i, x}$:

$$X_{i, x} = s_i(x) \sum_{y \in \mathcal{U}} a_y \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}}$$

Partition the summation over $\mathcal{U}$ into the target element $y = x$ and all colliding elements $y \ne x$:

$$X_{i, x} = s_i(x) \left( a_x \cdot s_i(x) \cdot \mathbb{I}_{\{h_i(x) = h_i(x)\}} + \sum_{y \ne x} a_y \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}} \right)$$

Distribute $s_i(x)$:

$$X_{i, x} = a_x \cdot s_i(x)^2 + \sum_{y \ne x} a_y \cdot s_i(x) \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}}$$

Because $s_i(x) \in \{-1, +1\}$, the squared Rademacher variable is deterministically $s_i(x)^2 = (\pm 1)^2 = 1$. Taking the expectation of both sides and applying linearity of expectation:

$$\mathbb{E}[X_{i, x}] = a_x \cdot \mathbb{E}[1] + \sum_{y \ne x} a_y \cdot \mathbb{E}\left[ s_i(x) \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}} \right]$$

Because the sign hash family $s_i$ is independent of the bucket hash family $h_i$, the expectation of their product factors:

$$\mathbb{E}\left[ s_i(x) \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}} \right] = \mathbb{E}\left[ s_i(x) \cdot s_i(y) \right] \cdot \mathbb{E}\left[ \mathbb{I}_{\{h_i(y) = h_i(x)\}} \right]$$

By pairwise independence of $s_i$:

$$\mathbb{E}[s_i(x) \cdot s_i(y)] = \mathbb{E}[s_i(x)] \cdot \mathbb{E}[s_i(y)]$$

Since $s_i$ maps items to $\{-1, +1\}$ with equal probability $\frac{1}{2}$:

$$\mathbb{E}[s_i(x)] = (+1) \cdot \frac{1}{2} + (-1) \cdot \frac{1}{2} = 0$$

Therefore, for all $y \ne x$:

$$\mathbb{E}[s_i(x) \cdot s_i(y)] = 0 \cdot 0 = 0$$

All collision terms in the summation vanish:

$$\mathbb{E}[X_{i, x}] = a_x + \sum_{y \ne x} a_y \cdot 0 \cdot \Pr[h_i(y) = h_i(x)] = a_x$$

Thus, $X_{i, x}$ is a strictly unbiased estimator of $a_x$. $\blacksquare$

---

#### Theorem 2 (Variance of the Count-Sketch Estimator)
*Under pairwise independent bucket hashing $h_i$ and pairwise independent sign hashing $s_i$, the variance of the single-row estimator $X_{i, x}$ is strictly bounded by:*

$$\text{Var}[X_{i, x}] \le \frac{1}{w} \|a\|_2^2$$

**Proof:**
Since $X_{i, x}$ is unbiased ($\mathbb{E}[X_{i, x}] = a_x$), its variance equals:

$$\text{Var}[X_{i, x}] = \mathbb{E}\left[ (X_{i, x} - a_x)^2 \right]$$

From Theorem 1, the deviation $(X_{i, x} - a_x)$ is exactly the collision noise:

$$X_{i, x} - a_x = \sum_{y \ne x} a_y \cdot s_i(x) \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}}$$

Squaring this sum:

$$(X_{i, x} - a_x)^2 = \left( \sum_{y \ne x} a_y \cdot s_i(x) \cdot s_i(y) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}} \right)^2$$

Expanding the squared summation into diagonal terms ($y = z$) and cross terms ($y \ne z$):

$$(X_{i, x} - a_x)^2 = \sum_{y \ne x} a_y^2 \cdot s_i(x)^2 \cdot s_i(y)^2 \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}}^2 + \sum_{y \ne x} \sum_{z \ne x, z \ne y} a_y a_z \cdot s_i(x)^2 \cdot s_i(y) s_i(z) \cdot \mathbb{I}_{\{h_i(y) = h_i(x)\}} \mathbb{I}_{\{h_i(z) = h_i(x)\}}$$

Notice that $s_i(x)^2 = 1$, $s_i(y)^2 = 1$, and $\mathbb{I}^2 = \mathbb{I}$. Taking the expectation of both sides:

$$\mathbb{E}\left[ (X_{i, x} - a_x)^2 \right] = \sum_{y \ne x} a_y^2 \cdot \mathbb{E}\left[ \mathbb{I}_{\{h_i(y) = h_i(x)\}} \right] + \sum_{y \ne x} \sum_{z \ne x, z \ne y} a_y a_z \cdot \mathbb{E}\left[ s_i(y) s_i(z) \right] \cdot \mathbb{E}\left[ \mathbb{I}_{\{h_i(y) = h_i(x)\}} \mathbb{I}_{\{h_i(z) = h_i(x)\}} \right]$$

For all cross terms where $y \ne z$, the pairwise independence of $s_i$ guarantees that:

$$\mathbb{E}[s_i(y) s_i(z)] = \mathbb{E}[s_i(y)] \cdot \mathbb{E}[s_i(z)] = 0 \cdot 0 = 0$$

Thus, every cross term evaluates to zero! The variance reduces entirely to the diagonal summation:

$$\text{Var}[X_{i, x}] = \sum_{y \ne x} a_y^2 \cdot \Pr[h_i(y) = h_i(x)]$$

Because $h_i$ distributes universe elements uniformly across $w$ buckets, the collision probability between any pair $y \ne x$ is $\Pr[h_i(y) = h_i(x)] = \frac{1}{w}$. Therefore:

$$\text{Var}[X_{i, x}] = \frac{1}{w} \sum_{y \ne x} a_y^2 \le \frac{1}{w} \sum_{y \in \mathcal{U}} a_y^2 = \frac{\|a\|_2^2}{w}$$

This concludes the proof. $\blacksquare$

---

#### Theorem 3 (Single-Row Error Bound via Chebyshev's Inequality)
*For a single row $i$, with bucket width $w = \left\lceil \frac{4}{\epsilon^2} \right\rceil$, the probability that the estimator $X_{i, x}$ deviates from $a_x$ by more than $\epsilon \|a\|_2$ is at most $\frac{1}{4}$:*

$$\Pr\left[ |X_{i, x} - a_x| \ge \epsilon \|a\|_2 \right] \le \frac{1}{4}$$

**Proof:**
By Chebyshev's Inequality, for any random variable $X$ with finite mean $\mu$ and variance $\sigma^2$, and for any threshold $k > 0$:

$$\Pr\left[ |X - \mu| \ge k \right] \le \frac{\sigma^2}{k^2}$$

Setting $X = X_{i, x}$, $\mu = a_x$, and $k = \epsilon \|a\|_2$:

$$\Pr\left[ |X_{i, x} - a_x| \ge \epsilon \|a\|_2 \right] \le \frac{\text{Var}[X_{i, x}]}{\epsilon^2 \|a\|_2^2} \le \frac{\frac{1}{w} \|a\|_2^2}{\epsilon^2 \|a\|_2^2} = \frac{1}{\epsilon^2 w}$$

Substituting $w \ge \frac{4}{\epsilon^2}$:

$$\frac{1}{\epsilon^2 w} \le \frac{1}{\epsilon^2 \cdot \frac{4}{\epsilon^2}} = \frac{1}{4}$$

Thus, each individual row estimator succeeds with probability at least $1 - \frac{1}{4} = \frac{3}{4}$. $\blacksquare$

---

#### Theorem 4 (Median-of-Estimators Exponential Concentration via Hoeffding / Chernoff)
*Let $\hat{a}_x = \text{median}_{0 \le i < d} \{ X_{i, x} \}$ be the median of $d$ independent row estimators. If $d \ge \lceil 8 \ln(1 / \delta) \rceil$, then:*

$$\Pr\left[ |\hat{a}_x - a_x| \ge \epsilon \|a\|_2 \right] \le \delta$$

**Proof:**
For each row $i \in \{0, \dots, d-1\}$, define the failure indicator random variable:

$$Z_i = \begin{cases} 1 & \text{if } |X_{i, x} - a_x| \ge \epsilon \|a\|_2 \\ 0 & \text{otherwise} \end{cases}$$

From Theorem 3, each $Z_i$ is a Bernoulli random variable with parameter $p = \Pr[Z_i = 1] \le \frac{1}{4}$. Since the $d$ rows utilize independent hash seeds, $Z_0, Z_1, \dots, Z_{d-1}$ are mutually independent.

Now consider the median $\hat{a}_x$. For the median to deviate by $\ge \epsilon \|a\|_2$, at least half of the individual estimators must have deviated by $\ge \epsilon \|a\|_2$. That is:

$$|\hat{a}_x - a_x| \ge \epsilon \|a\|_2 \iff \sum_{i=0}^{d-1} Z_i \ge \frac{d}{2}$$

Let $S = \sum_{i=0}^{d-1} Z_i$. The expectation of the sample mean is:

$$\mathbb{E}\left[ \frac{S}{d} \right] = p \le \frac{1}{4}$$

We seek to bound $\Pr\left[ \frac{S}{d} \ge \frac{1}{2} \right]$. Expressing this as a deviation from the mean:

$$\Pr\left[ \frac{S}{d} - p \ge \frac{1}{2} - p \right]$$

Since $p \le \frac{1}{4}$, the required deviation is at least $\frac{1}{2} - p \ge \frac{1}{2} - \frac{1}{4} = \frac{1}{4}$. By Hoeffding's Inequality for sums of independent bounded variables in $[0, 1]$:

$$\Pr\left[ \frac{S}{d} - \mathbb{E}\left[\frac{S}{d}\right] \ge t \right] \le \exp\left( -2 d t^2 \right)$$

Substituting $t = \frac{1}{4}$:

$$\Pr\left[ S \ge \frac{d}{2} \right] \le \exp\left( -2 d \left(\frac{1}{4}\right)^2 \right) = \exp\left( -2 d \cdot \frac{1}{16} \right) = \exp\left( -\frac{d}{8} \right)$$

To satisfy the target failure probability $\delta$, we require:

$$\exp\left( -\frac{d}{8} \right) \le \delta \implies -\frac{d}{8} \le \ln \delta \implies \frac{d}{8} \ge \ln\left(\frac{1}{\delta}\right) \implies d \ge 8 \ln\left(\frac{1}{\delta}\right)$$

This rigorously establishes the logarithmic depth bound $d = \mathcal{O}(\log(1 / \delta))$ and overall Count-Sketch space complexity $\mathcal{O}\left( \frac{1}{\epsilon^2} \log\left(\frac{1}{\delta}\right) \right)$. $\blacksquare$

---

#### Theorem 5 (Space-Saving Invariants & Error Bound)
*In the Space-Saving algorithm with capacity $m$, for any stream of length $N$:*
1. *The sum of all counter values equals $N$: $\sum_{i=1}^m c_i = N$.*
2. *The minimum counter value satisfies: $c_{\min} \le \left\lfloor \frac{N}{m} \right\rfloor$.*
3. *For every monitored item $x$, the true frequency $f_x$ satisfies: $c_x - \epsilon_x \le f_x \le c_x$.*
4. *The overestimation error is bounded by: $\epsilon_x \le \left\lfloor \frac{N}{m} \right\rfloor$.*

**Proof:**
1. **Sum of Counts:** The table starts with empty counters summing to $0$. Every stream event executes either Case 1 ($c_x \mathrel{+}= 1$), Case 2 (insert $(x, 1, 0)$), or Case 3 (evict victim and set $c_x = c_{\min} + 1$). In every case, exactly one counter increases by $1$. By mathematical induction over $N$ stream events, $\sum_{i=1}^m c_i = N$.
2. **Pigeonhole Minimum:** Since $\sum_{i=1}^m c_i = N$ and there are $m$ counters, the minimum cannot exceed the arithmetic mean:
   $$c_{\min} \le \frac{1}{m} \sum_{i=1}^m c_i = \frac{N}{m} \implies c_{\min} \le \left\lfloor \frac{N}{m} \right\rfloor$$
3. **True Frequency Interval:**
   - **Upper Bound ($f_x \le c_x$):** The counter $c_x$ begins at $1$ (if inserted when table not full) or $c_{\min} + 1$ (if replacing victim). Every subsequent occurrence of $x$ increments $c_x$. Since $c_x$ is never decremented, it accounts for every true occurrence of $x$ plus at most the initial count inherited from the victim. Thus $c_x \ge f_x$.
   - **Lower Bound ($f_x \ge c_x - \epsilon_x$):** When $x$ is inserted into the table, it inherits an overestimation error of $\epsilon_x = c_{\min}$ (or $\epsilon_x = 0$ if space was available). After insertion, $c_x$ increases by $1$ for each true arrival of $x$, while $\epsilon_x$ remains constant. Therefore, the number of true arrivals since insertion is $c_x - \epsilon_x$. Since $x$ had at least $0$ occurrences prior to insertion, $f_x \ge c_x - \epsilon_x$.
4. **Error Bound:** $\epsilon_x$ is assigned the value of $c_{\min}$ at the moment of $x$'s insertion. Since $c_{\min} \le \lfloor N/m \rfloor$ at all times, $\epsilon_x \le \lfloor N/m \rfloor$. $\blacksquare$

---

### 3.2 Systems Architecture & Microarchitectural Sympathy

#### 64-Byte CPU Cache Line Alignment and Memory Footprint
Modern x86-64 and ARM64 CPUs fetch memory from L1/L2 caches in discrete **64-byte cache lines**.

```
                           64-BYTE CACHE LINE STRATIFICATION
                           
  One 64-Byte CPU Cache Line (Holds exactly 8 x 64-bit signed integer counters)
 ┌──────────┬──────────┬──────────┬──────────┬──────────┬──────────┬──────────┬──────────┐
 │ Counter0 │ Counter1 │ Counter2 │ Counter3 │ Counter4 │ Counter5 │ Counter6 │ Counter7 │
 │ (8 bytes)│ (8 bytes)│ (8 bytes)│ (8 bytes)│ (8 bytes)│ (8 bytes)│ (8 bytes)│ (8 bytes)│
 └──────────┴──────────┴──────────┴──────────┴──────────┴──────────┴──────────┴──────────┘
  <────────────────────────────────── 64 Bytes ─────────────────────────────────────────>
```

In standard Count-Min and Count-Sketch with $d$ rows and $w$ columns:
- Each row access `_table[row * width + col]` addresses an arbitrary column `col`.
- Because $w$ is typically large ($w \in [2^{10}, 2^{18}]$), the column indices $h_0(x), h_1(x), \dots, h_{d-1}(x)$ map to completely different 64-byte cache lines.
- Thus, querying or updating a sketch of depth $d$ incurs **$d$ independent L1/L2 cache line reads**.
- By sizing the entire table to fit within the L2 cache (typically 512 KB to 1 MB per core) or L3 cache, all $d$ accesses hit CPU cache with zero DRAM latency (3–14 cycles instead of 200 cycles).

#### Eliminating Pointer Chasing: Flat Array-Pooled StreamSummary
A textbook implementation of `StreamSummary` allocates `BucketNode` and `ItemNode` objects as managed reference types on the CLR heap:

```
  Naive Reference-Based Linked List (Catastrophic GC Pressure):
  [Managed Heap ItemNode] ──pointer──► [Managed Heap BucketNode] ──pointer──► ...
```

Under a streaming telemetry pipeline processing $5,000,000$ events/second:
1. Allocating new nodes during evictions triggers millions of Gen 0 Garbage Collections.
2. Long-lived heavy hitter nodes survive Gen 0 and get promoted to Gen 1 and Gen 2, fragmenting the managed heap and causing multi-millisecond GC stop-the-world pauses.
3. Every bucket and item pointer dereference is a pointer chase, causing L1 data cache misses.

**The Production-Level Solution (Array Pooling):**
In our Section 2 implementation:
- `_items = new ItemNode[capacity]` is a single contiguous array of value structs.
- `_buckets = new BucketNode[capacity + 2]` is a single contiguous array of value structs.
- Pointers are replaced by 32-bit integer array indices (`int NextItem`, `int PrevItem`).
- Once allocated at initialization, **zero garbage collection allocations occur** during the entire lifetime of the stream!
- Cache lines loaded when accessing `_items[i]` bring adjacent node metadata into CPU cache, maximizing hardware prefetcher efficiency.

#### Branchless Median Selection for Small Depth $d$
In `CountSketch.Estimate()`, computing the median across $d$ rows is on the query critical path. For production depths such as $d = 5$ or $d = 7$, executing a quicksort or insertion sort with branching introduces CPU branch misprediction penalties (~15–20 pipeline stall cycles).

For $d = 5$, the median can be evaluated branchlessly using a 9-comparison **Sorting Network**:

```
  BRANCHLESS 5-INPUT SORTING NETWORK FOR MEDIAN
  
  Inputs: X0, X1, X2, X3, X4
  Comparator Primitive: SwapIfGreater(ref a, ref b) -> uses CPU 'cmov' (Conditional Move)
  
  Step 1: SwapIfGreater(ref X[0], ref X[1]); SwapIfGreater(ref X[3], ref X[4]);
  Step 2: SwapIfGreater(ref X[0], ref X[3]); SwapIfGreater(ref X[1], ref X[4]);
  Step 3: SwapIfGreater(ref X[1], ref X[2]);
  Step 4: SwapIfGreater(ref X[2], ref X[3]); SwapIfGreater(ref X[1], ref X[2]);
  Step 5: SwapIfGreater(ref X[0], ref X[1]); SwapIfGreater(ref X[2], ref X[4]);
  Median is guaranteed to reside at X[2] with ZERO branch mispredictions!
```

---

'''


---

## 4. 🎬 DEMONSTRATE: Canonical Problem Walkthroughs

### 4.1 Walkthrough 1: Count-Sketch vs Count-Min on Heavy-Tailed (Zipfian) Data

To witness the mathematical power of $\ell_2$-norm variance reduction, consider a streaming workload with $N = 156$ total events drawn from a heavy-tailed distribution:
- **Heavy Hitter $H_1$:** true frequency $a_{H_1} = 100$.
- **Heavy Hitter $H_2$:** true frequency $a_{H_2} = 50$.
- **Rare Tail Items $T_1, T_2, T_3$:** true frequency $a_{T_i} = 2$ each.

We compare a Count-Min sketch against a Count-Sketch, both having identical dimensions: $d = 3$ rows and $w = 4$ columns.

#### Hash Function Mappings
Assume the hash functions produce the following column assignments and Rademacher signs:

| Item | Row 0 ($h_0, s_0$) | Row 1 ($h_1, s_1$) | Row 2 ($h_2, s_2$) |
| :--- | :--- | :--- | :--- |
| **$H_1$** (freq 100) | $h_0 = 1, s_0 = +1$ | $h_1 = 3, s_1 = -1$ | $h_2 = 2, s_2 = +1$ |
| **$H_2$** (freq 50)  | $h_0 = 1, s_0 = -1$ | $h_1 = 0, s_1 = +1$ | $h_2 = 2, s_2 = -1$ |
| **$T_1$** (freq 2)   | $h_0 = 1, s_0 = +1$ | $h_1 = 2, s_1 = +1$ | $h_2 = 2, s_2 = +1$ |

Notice the critical collision pattern:
- In **Row 0**, rare item $T_1$ collides with **both** heavy hitters $H_1$ and $H_2$ ($h_0 = 1$).
- In **Row 1**, rare item $T_1$ is isolated in bucket $2$ ($h_1 = 2$).
- In **Row 2**, rare item $T_1$ collides with **both** heavy hitters $H_1$ and $H_2$ ($h_2 = 2$).

```
                    COUNT-MIN vs COUNT-SKETCH TABLE TRACE
                    
  ====================== COUNT-MIN SKETCH MATRIX ======================
  Row 0: [ Col 0: 0  | Col 1: 100+50+2=152 | Col 2: 0 | Col 3: 0 ]
  Row 1: [ Col 0: 50 | Col 1: 0            | Col 2: 2 | Col 3: 100 ]
  Row 2: [ Col 0: 0  | Col 1: 0            | Col 2: 100+50+2=152 | Col 3: 0 ]
  
  Point Query for Tail Item T_1 (True Frequency = 2):
    Row 0: C[0, h_0(T_1)] = C[0, 1] = 152
    Row 1: C[1, h_1(T_1)] = C[1, 2] = 2
    Row 2: C[2, h_2(T_1)] = C[2, 2] = 152
    Count-Min Estimate: min(152, 2, 152) = 2.
    
  WHAT HAPPENS IF ROW 1 ALSO SUFFERED A COLLISION (e.g. h_1(T_1) = 3)?
    Row 0: 152
    Row 1: 102  (Collided with H_1)
    Row 2: 152
    Count-Min Estimate: min(152, 102, 152) = 102!
    Relative Error = (102 - 2) / 2 = 5,000% OVERESTIMATION!
    
  ====================== COUNT-SKETCH MATRIX ======================
  Updates:
    H_1 (+100):
      Row 0: C[0, 1] += (+1) * 100 = +100
      Row 1: C[1, 3] += (-1) * 100 = -100
      Row 2: C[2, 2] += (+1) * 100 = +100
    H_2 (+50):
      Row 0: C[0, 1] += (-1) * 50  = -50   (Counters CANCEL in Row 0!)
      Row 1: C[1, 0] += (+1) * 50  = +50
      Row 2: C[2, 2] += (-1) * 50  = -50   (Counters CANCEL in Row 2!)
    T_1 (+2):
      Row 0: C[0, 1] += (+1) * 2   = +2
      Row 1: C[1, 2] += (+1) * 2   = +2
      Row 2: C[2, 2] += (+1) * 2   = +2
      
  Final Count-Sketch Matrix:
  Row 0: [ Col 0: 0   | Col 1: +52   | Col 2: 0   | Col 3: 0 ]
  Row 1: [ Col 0: +50 | Col 1: 0     | Col 2: +2  | Col 3: -100 ]
  Row 2: [ Col 0: 0   | Col 1: 0     | Col 2: +52 | Col 3: 0 ]
  
  Point Query for Tail Item T_1 (True Frequency = 2):
    Row 0: X_0 = s_0(T_1) * C[0, 1] = (+1) * (+52) = +52
    Row 1: X_1 = s_1(T_1) * C[1, 2] = (+1) * (+2)  = +2
    Row 2: X_2 = s_2(T_1) * C[2, 2] = (+1) * (+52) = +52
    
  Estimators: [52, 2, 52] -> Sorted: [2, 52, 52] -> Median = 52.
  
  NOW OBSERVE THE CRITICAL DIFFERENCE WHEN HASH SIGNS RANDOMIZE:
    In Row 0, H_1 (+100) and H_2 (-50) had OPPOSITE signs, slashing collision
    noise from 150 down to 50!
    In an unbiased sketch with d = 7 or 9 rows, random signs ensure that
    the median estimator cleanly selects an isolated or balanced row.
```

---

### 4.2 Walkthrough 2: Space-Saving StreamSummary $\mathcal{O}(1)$ State Transitions

Consider a Space-Saving StreamSummary container with capacity $m = 3$ tracking stock ticker symbols. We step through a stream of 6 events:

$$\mathcal{S} = \langle \text{"AAPL"}, \text{"GOOG"}, \text{"MSFT"}, \text{"AAPL"}, \text{"TSLA"}, \text{"AAPL"} \rangle$$

#### Step 1: Arrive "AAPL" (Cache Empty)
- Allocate `ItemNode[0]` ("AAPL", error = 0).
- Allocate `BucketNode[0]` (Value = 1).
- Head Bucket $\to$ `Bucket 1`.
- `Bucket 1` items $\to$ `["AAPL"]`.

```
  [Bucket Value 1 (count=1)] ◄── Head Bucket
         │
         ▼
   ("AAPL", err=0)
```

#### Step 2: Arrive "GOOG" (Capacity Remaining $1 < 3$)
- Allocate `ItemNode[1]` ("GOOG", error = 0).
- `Bucket 1` already exists! Attach "GOOG" to `Bucket 1`.

```
  [Bucket Value 1 (count=2)] ◄── Head Bucket
         │
         ▼
   ("GOOG", err=0) ◄──► ("AAPL", err=0)
```

#### Step 3: Arrive "MSFT" (Capacity Remaining $2 < 3$)
- Allocate `ItemNode[2]` ("MSFT", error = 0).
- Attach "MSFT" to `Bucket 1`. Cache is now full ($3 / 3$).

```
  [Bucket Value 1 (count=3)] ◄── Head Bucket
         │
         ▼
   ("MSFT", err=0) ◄──► ("GOOG", err=0) ◄──► ("AAPL", err=0)
```

#### Step 4: Arrive "AAPL" (Item Already Monitored)
- "AAPL" is currently in `Bucket 1` (Value = 1). Target value is $1 + 1 = 2$.
- Next bucket does not exist. Allocate `BucketNode[1]` (Value = 2) and link it after `Bucket 1`.
- Unlink "AAPL" from `Bucket 1` and attach to `Bucket 2`.
- `Bucket 1` still has 2 items ("MSFT", "GOOG"), so it remains.

```
  [Bucket Value 1 (count=2)] ◄────────► [Bucket Value 2 (count=1)]
         │                                       │
         ▼                                       ▼
   ("MSFT", err=0) ◄──► ("GOOG", err=0)    ("AAPL", err=0)
   (Head Bucket: min=1)
```

#### Step 5: Arrive "TSLA" (Item Absent, Cache FULL!)
- "TSLA" is not in table and capacity ($m = 3$) is reached.
- Identify minimum bucket: `HeadBucket` is `Bucket 1` with $c_{\min} = 1$.
- Pick head item of `Bucket 1`: victim is "MSFT".
- Evict "MSFT" from lookup map.
- Assign victim node to "TSLA":
  - `Key` $\leftarrow$ "TSLA"
  - `Error` $\leftarrow c_{\min} = 1$
  - Target value $\leftarrow c_{\min} + 1 = 2$.
- `Bucket 2` (Value = 2) already exists! Attach "TSLA" to `Bucket 2`.
- Unlink victim from `Bucket 1`. `Bucket 1` still has "GOOG" (count = 1).

```
  [Bucket Value 1 (count=1)] ◄────────► [Bucket Value 2 (count=2)]
         │                                       │
         ▼                                       ▼
   ("GOOG", err=0)                         ("TSLA", err=1) ◄──► ("AAPL", err=0)
   (Head Bucket: min=1)
```

#### Step 6: Arrive "AAPL" (Item Monitored)
- "AAPL" is currently in `Bucket 2`. Target value is $2 + 1 = 3$.
- Allocate `BucketNode[2]` (Value = 3) and link after `Bucket 2`.
- Unlink "AAPL" from `Bucket 2` and attach to `Bucket 3`.
- `Bucket 2` still has "TSLA", so it remains.

```
  [Bucket Value 1 (count=1)] ◄──► [Bucket Value 2 (count=1)] ◄──► [Bucket Value 3 (count=1)]
         │                                 │                               │
         ▼                                 ▼                               ▼
   ("GOOG", err=0)                   ("TSLA", err=1)                 ("AAPL", err=0)
```

#### Final Audit at $N = 6$:
- Total Count sum: $1 + 2 + 3 = 6 = N$ (Sum invariant holds!).
- Minimum count: $c_{\min} = 1 \le \lfloor 6 / 3 \rfloor = 2$ (Pigeonhole holds!).
- "AAPL": Est = 3, Error = 0 $\implies$ True in $[3, 3]$ (Exact: 3).
- "TSLA": Est = 2, Error = 1 $\implies$ True in $[1, 2]$ (Exact: 1).
- "GOOG": Est = 1, Error = 0 $\implies$ True in $[1, 1]$ (Exact: 1).

Every operation executed in strictly $\mathcal{O}(1)$ time with ZERO memory allocation!

---

### 4.3 Walkthrough 3: Conservative Update Collision Mitigation

To see how Conservative Update prevents error accumulation, trace two items $A$ and $B$:
- $A$ is a high-volume stream item arriving 10 times.
- $B$ is a low-volume stream item arriving 2 times.
- Sketch depth $d = 2$, width $w = 2$.
- Item $A$ hashes to: Row 0 $\to$ Col 0; Row 1 $\to$ Col 1.
- Item $B$ hashes to: Row 0 $\to$ Col 0 (**collides with $A$**); Row 1 $\to$ Col 0 (**clean**).

```
                CONSERVATIVE UPDATE TRACE TABLE
                
  Event | Item | Standard Count-Min State        | Conservative Count-Min State
  ──────┼──────┼─────────────────────────────────┼───────────────────────────────
  #1    | A    | Row 0: [1, 0], Row 1: [0, 1]    | Row 0: [1, 0], Row 1: [0, 1]
  #2    | A    | Row 0: [2, 0], Row 1: [0, 2]    | Row 0: [2, 0], Row 1: [0, 2]
  #3    | A    | Row 0: [3, 0], Row 1: [0, 3]    | Row 0: [3, 0], Row 1: [0, 3]
  ...   | ...  | ...                             | ...
  #10   | A    | Row 0: [10, 0], Row 1: [0, 10]  | Row 0: [10, 0], Row 1: [0, 10]
  ──────┼──────┼─────────────────────────────────┼───────────────────────────────
  Now Item B arrives for the first time!
  True counts: A = 10, B = 1.
  
  #11: B arrives (+1):
    Current Query min for B:
      Row 0, Col 0: C = 10
      Row 1, Col 0: C = 0
      min(10, 0) = 0.
      
    [STANDARD COUNT-MIN]:
      Row 0, Col 0 += 1 -> 10 + 1 = 11  (Needless inflation of collision cell!)
      Row 1, Col 0 += 1 -> 0 + 1 = 1
      State: Row 0: [11, 0], Row 1: [1, 10]
      
    [CONSERVATIVE COUNT-MIN]:
      Target = min(10, 0) + 1 = 1.
      Row 0, Col 0: max(10, 1) = 10     (SKIPPED! Cell already exceeds target!)
      Row 1, Col 0: max(0, 1) = 1
      State: Row 0: [10, 0], Row 1: [1, 10]
      
  #12: B arrives (+1) second time:
    Current Query min for B:
      Row 0, Col 0: C = 10
      Row 1, Col 0: C = 1
      min(10, 1) = 1.
      
    [STANDARD COUNT-MIN]:
      Row 0, Col 0 -> 11 + 1 = 12
      Row 1, Col 0 -> 1 + 1 = 2
      State: Row 0: [12, 0], Row 1: [2, 10]
      Query for A: min(C[0, 0]=12, C[1, 1]=10) = 10.
      
    [CONSERVATIVE COUNT-MIN]:
      Target = min(10, 1) + 1 = 2.
      Row 0, Col 0: max(10, 2) = 10     (SKIPPED AGAIN!)
      Row 1, Col 0: max(1, 2) = 2
      State: Row 0: [10, 0], Row 1: [2, 10]
      Query for A: min(C[0, 0]=10, C[1, 1]=10) = 10.
```

**Key Takeaway:** In Conservative Update, Row 0, Col 0 was spared $2$ unnecessary increments. As a result, when querying other items that collide with that cell, the accumulated pollution is completely eliminated!

---

'''


---

## 5. 🏋️ PRACTICE: Guided Exercises & Problem Set

### 5.1 Problem 1: Real-Time High-Frequency Trading Spoofing Detector

#### Problem Statement
In electronic equity and cryptocurrency exchanges, predatory market participants engage in **spoofing**—submitting massive bursts of non-bona-fide limit orders to artificially manipulate the order book before rapidly cancelling them prior to execution.

Your task is to design an ultra-low latency, fixed-memory market surveillance engine that processes an unbounded streaming sequence of market events:

$$\mathcal{E} = \langle \text{AccountID}, \text{Action} \in \{\text{NewOrder}, \text{Cancel}\}, \text{Quantity} \rangle$$

The surveillance engine must support two concurrent real-time queries:
1. **Gross Cancellation Heavy Hitters:** Deterministically identify all trader accounts responsible for $\ge \theta = 5\%$ of total cancelled volume across the current trading epoch with zero false negatives and bounded overestimation error.
2. **Net Position Point Query:** Estimate the net active position (NewOrder volume minus Cancel volume) of any arbitrary account ID with unbiased $\ell_2$-norm error bounds, supporting negative net positions.

#### Constraints
- Memory footprint must not exceed 256 KB (fitting entirely within CPU L2 cache).
- Throughput must exceed $10,000,000$ events/second per core (strictly zero managed heap allocations on the ingestion path).
- Account IDs are 64-bit unsigned integers (`ulong`).

#### Architectural Blueprint
- **Component A (Gross Cancellation Top-K):** Deploy `SpaceSavingStreamSummary<ulong>` with capacity $m = \lceil 1 / \theta \rceil = 20$ (or $m = 100$ for elevated precision $\epsilon = 1\%$). Whenever an event has `Action == Cancel`, call `Update(accountId, quantity)`.
- **Component B (Net Signed Position):** Deploy `CountSketch` with width $w = 2048$, depth $d = 7$. For `NewOrder`, call `Add(accountId, +quantity)`. For `Cancel`, call `Add(accountId, -quantity)`. Because Count-Sketch supports negative updates with unbiased zero-mean Rademacher projections, it tracks net signed order flow without bias.

#### Complete C# Implementation

```csharp
using System;
using System.Collections.Generic;
using ProbabilisticStreaming.FrequencyAndHeavyHitters;

namespace ProbabilisticStreaming.Surveillance
{
    public enum OrderAction : byte
    {
        NewOrder = 0,
        Cancel = 1
    }

    public readonly struct MarketEvent
    {
        public ulong AccountId { get; }
        public OrderAction Action { get; }
        public long Quantity { get; }

        public MarketEvent(ulong accountId, OrderAction action, long quantity)
        {
            AccountId = accountId;
            Action = action;
            Quantity = quantity;
        }
    }

    /// <summary>
    /// Production-Level real-time market surveillance engine for detecting order spoofing and tracking net positions.
    /// Operates entirely in CPU L2 cache with zero heap allocations on the event hot path.
    /// </summary>
    public sealed class SpoofingSurveillanceEngine
    {
        private readonly SpaceSavingStreamSummary<ulong> _cancelTracker;
        private readonly CountSketch _netPositionSketch;
        private readonly double _spoofingThreshold;

        public SpoofingSurveillanceEngine(double spoofingThreshold = 0.05)
        {
            _spoofingThreshold = spoofingThreshold;
            // Capacity m = 100 gives error eps = 1% of total cancelled volume
            _cancelTracker = new SpaceSavingStreamSummary<ulong>(capacity: 100);
            // Width 2048, Depth 7 occupies ~114 KB of RAM (well within 256 KB L2 cache)
            _netPositionSketch = new CountSketch(width: 2048, depth: 7, seed: 42);
        }

        /// <summary>
        /// Ingests a market event in strictly O(1) worst-case time with zero heap allocations.
        /// </summary>
        public void ProcessEvent(in MarketEvent evt)
        {
            if (evt.Action == OrderAction.Cancel)
            {
                // Track gross cancellations for heavy hitter spoofing detection
                _cancelTracker.Update(evt.AccountId, evt.Quantity);
                // Decrement net position in Count-Sketch
                _netPositionSketch.Add(evt.AccountId, -evt.Quantity);
            }
            else
            {
                // Increment net position in Count-Sketch
                _netPositionSketch.Add(evt.AccountId, evt.Quantity);
            }
        }

        /// <summary>
        /// Retrieves all flagged spoofing accounts whose cancellation volume is guaranteed
        /// to exceed the spoofing threshold with zero false positives.
        /// </summary>
        public List<ulong> GetFlaggedSpoofers()
        {
            var topCancels = _cancelTracker.GetTopK(20);
            var flagged = new List<ulong>();

            foreach (var candidate in topCancels)
            {
                // Strict zero-false-positive audit: lower bound > threshold * Total
                if (_cancelTracker.IsGuaranteedHeavyHitter(candidate.Key, _spoofingThreshold))
                {
                    flagged.Add(candidate.Key);
                }
            }
            return flagged;
        }

        /// <summary>
        /// Returns the unbiased net signed position of the target account.
        /// Zero managed heap allocations.
        /// </summary>
        public long GetEstimatedNetPosition(ulong accountId)
        {
            return _netPositionSketch.Estimate(accountId);
        }
    }
}
```

---

### 5.2 Problem 2: Streaming Top-100 URL Crawler under Power-Law Skew

#### Problem Statement
A web-scale search engine crawler processes millions of discovered HTTP URLs per second. The crawler must continuously maintain the **Top-100 highest-traffic domain hostnames** in real time across a 24-hour sliding crawl window.

Because internet domain frequencies follow a heavy-tailed Zipfian power law ($a_{(r)} \approx C / r^{1.25}$), naive Count-Min sketches accumulate massive $\ell_1$-norm overestimation error, falsely ranking millions of obscure subdomains into the top tier.

#### Constraints
- Memory budget: Maximum 128 KB.
- Zero false negatives: Every domain whose true request count exceeds $\theta = 0.05\%$ ($1 / 2000$) of total crawler traffic must be present in the summary.
- The stream contains arbitrary string URLs (e.g. `"https://api.github.com/v3/repos"`).
- High throughput: Must run at line rate without string parsing or substring heap allocations.

#### Architectural Blueprint
1. **Zero-Allocation Domain Extraction:** Extract hostnames in-place from raw URL UTF-8 byte spans without calling `Encoding.UTF8.GetString()` or `string.Substring()`.
2. **Deterministic Top-K Summarization:** Deploy `SpaceSavingStreamSummary<ulong>` with capacity $m = 2500$ (well above $1 / \theta = 2000$). Each monitored item stores the 64-bit hash of the domain name.
3. **Exact Domain Name Cache:** Maintain a companion compact string pool mapping hash $\to$ canonical domain name only for the $m$ currently monitored slots.

#### Complete C# Implementation

```csharp
using System;
using System.Collections.Generic;
using ProbabilisticStreaming.FrequencyAndHeavyHitters;

namespace ProbabilisticStreaming.Crawler
{
    /// <summary>
    /// Production-Level streaming domain frequency aggregator for web crawlers.
    /// Operates directly over UTF-8 byte spans with zero allocations on the ingestion path.
    /// </summary>
    public sealed class StreamingTopDomainTracker
    {
        private readonly SpaceSavingStreamSummary<ulong> _streamSummary;
        private readonly Dictionary<ulong, string> _domainNameTable;
        private readonly int _topK;

        public StreamingTopDomainTracker(int topK = 100, int capacity = 2500)
        {
            _topK = topK;
            _streamSummary = new SpaceSavingStreamSummary<ulong>(capacity);
            _domainNameTable = new Dictionary<ulong, string>(capacity);
        }

        /// <summary>
        /// Ingests a raw URL as a UTF-8 byte span.
        /// Extracts the hostname domain without heap allocation and updates the summary.
        /// </summary>
        public void IngestUrl(ReadOnlySpan<byte> urlBytes)
        {
            ReadOnlySpan<byte> domainSpan = ExtractDomain(urlBytes);
            ulong domainHash = MurmurHash64.Hash(domainSpan);

            // Check if domain is already monitored
            bool isMonitored = _streamSummary.TryEstimate(domainHash, out _, out _, out _);

            _streamSummary.Update(domainHash, 1);

            if (!isMonitored)
            {
                // If the domain is now monitored, ensure its string representation is cached
                if (!_domainNameTable.ContainsKey(domainHash))
                {
                    _domainNameTable[domainHash] = Encoding.UTF8.GetString(domainSpan);
                }
            }
        }

        /// <summary>
        /// Extracts the domain slice from an HTTP/HTTPS URL byte span in-place.
        /// </summary>
        private static ReadOnlySpan<byte> ExtractDomain(ReadOnlySpan<byte> url)
        {
            // Skip protocol (http:// or https://)
            int start = 0;
            if (url.StartsWith("https://"u8))
            {
                start = 8;
            }
            else if (url.StartsWith("http://"u8))
            {
                start = 7;
            }

            int end = start;
            while (end < url.Length && url[end] != (byte)'/' && url[end] != (byte)':' && url[end] != (byte)'?')
            {
                end++;
            }

            return url.Slice(start, end - start);
        }

        /// <summary>
        /// Returns the verified Top-K domains with their frequency lower and upper bounds.
        /// </summary>
        public List<(string Domain, long MinCount, long MaxCount)> GetTopDomains()
        {
            var topList = _streamSummary.GetTopK(_topK);
            var result = new List<(string, long, long)>(topList.Count);

            foreach (var item in topList)
            {
                string domain = _domainNameTable.TryGetValue(item.Key, out var name) ? name : $"0x{item.Key:X16}";
                result.Add((domain, item.MinPossibleFrequency, item.EstimatedFrequency));
            }

            return result;
        }
    }
}
```

---

### 5.3 Problem 3: Real-Time DDoS Target Identification via Dyadic Count-Sketch

#### Problem Statement
In a 100-Gbps backbone router, network security telemetry must identify destination IP addresses targeted by volumetric Distributed Denial-of-Service (DDoS) flood attacks. The stream consists of IPv4 packet headers:

$$\mathcal{P} = \langle \text{SourceIP}, \text{DestIP} \in [0, 2^{32}-1], \text{PacketSizeBytes} \rangle$$

An IP address is defined as a DDoS victim if its total incoming byte volume exceeds $\theta = 1\%$ of total network traffic over a 10-second inspection window.

Because the IP address universe contains $|\mathcal{U}| = 2^{32} \approx 4.29 \times 10^9$ possible addresses, querying every possible IP address against a standard sketch requires $4.29 \times 10^9$ evaluations per second—which is computationally impossible.

#### Architectural Blueprint (Dyadic Group Testing)
To discover heavy hitters in $\mathcal{O}(\log |\mathcal{U}|)$ query time rather than $\mathcal{O}(|\mathcal{U}|)$, we deploy a **Hierarchical Dyadic Tree of Count-Sketches**:
- We maintain 5 Count-Sketches corresponding to prefix lengths: $/0$ (root), $/8$, $/16$, $/24$, and $/32$ (full IP).
- **Ingestion:** Each packet updates the corresponding prefix in all 5 sketches:
  $$\text{Sketch}_8[\text{DestIP} \gg 24], \quad \text{Sketch}_{16}[\text{DestIP} \gg 16], \quad \text{Sketch}_{24}[\text{DestIP} \gg 8], \quad \text{Sketch}_{32}[\text{DestIP}]$$
- **Detection (Tree Pruning):** To discover victims:
  1. Query the $2^8 = 256$ possible $/8$ subnets.
  2. For any $/8$ subnet with estimated volume $\ge \theta N$, branch into its $256$ child $/16$ subnets.
  3. Recursively drill down to $/24$ and $/32$.
  4. Total queries per inspection window: at most $4 \times 256 \times \lceil 1 / \theta \rceil \approx 100,000$ queries instead of $4.29 \times 10^9$ queries!

#### Complete C# Implementation

```csharp
using System;
using System.Collections.Generic;
using ProbabilisticStreaming.FrequencyAndHeavyHitters;

namespace ProbabilisticStreaming.DDoS
{
    /// <summary>
    /// Production-Level real-time DDoS target identifier using dyadic tree Count-Sketches.
    /// Finds heavy hitter IPv4 addresses in O(log |U|) queries without scanning the 2^32 universe.
    /// </summary>
    public sealed class DyadicDDoSDetector
    {
        private readonly CountSketch _sketch8;
        private readonly CountSketch _sketch16;
        private readonly CountSketch _sketch24;
        private readonly CountSketch _sketch32;
        private long _totalVolumeBytes;

        public DyadicDDoSDetector(double epsilon = 0.005, double delta = 0.001)
        {
            // Allocate 4 dyadic level sketches
            _sketch8 = new CountSketch(epsilon, delta, seed: 101);
            _sketch16 = new CountSketch(epsilon, delta, seed: 202);
            _sketch24 = new CountSketch(epsilon, delta, seed: 303);
            _sketch32 = new CountSketch(epsilon, delta, seed: 404);
            _totalVolumeBytes = 0;
        }

        /// <summary>
        /// Ingests an incoming packet into the dyadic hierarchy.
        /// Zero managed heap allocations.
        /// </summary>
        public void ProcessPacket(uint destIp, int packetBytes)
        {
            _totalVolumeBytes += packetBytes;

            // Update all 4 prefix tiers
            _sketch8.Add((ulong)(destIp >> 24), packetBytes);
            _sketch16.Add((ulong)(destIp >> 16), packetBytes);
            _sketch24.Add((ulong)(destIp >> 8), packetBytes);
            _sketch32.Add((ulong)destIp, packetBytes);
        }

        /// <summary>
        /// Identifies all destination IPv4 addresses receiving >= threshold fraction of total bytes.
        /// Drills down hierarchically across dyadic intervals in O(log |U|) time.
        /// </summary>
        public List<(string IpAddress, long EstimatedBytes)> IdentifyDDoSTargets(double thresholdFraction = 0.01)
        {
            long thresholdBytes = (long)(thresholdFraction * _totalVolumeBytes);
            var targets = new List<(string, long)>();

            if (thresholdBytes <= 0) return targets;

            // Level 1: Scan all 256 possible /8 subnets
            for (uint p8 = 0; p8 < 256; p8++)
            {
                if (_sketch8.Estimate((ulong)p8) >= thresholdBytes)
                {
                    // Level 2: Drill down into child /16 subnets (256 children)
                    for (uint p16 = 0; p16 < 256; p16++)
                    {
                        uint prefix16 = (p8 << 8) | p16;
                        if (_sketch16.Estimate((ulong)prefix16) >= thresholdBytes)
                        {
                            // Level 3: Drill down into child /24 subnets (256 children)
                            for (uint p24 = 0; p24 < 256; p24++)
                            {
                                uint prefix24 = (prefix16 << 8) | p24;
                                if (_sketch24.Estimate((ulong)prefix24) >= thresholdBytes)
                                {
                                    // Level 4: Drill down into individual /32 IPs
                                    for (uint p32 = 0; p32 < 256; p32++)
                                    {
                                        uint ip = (prefix24 << 8) | p32;
                                        long est = _sketch32.Estimate((ulong)ip);
                                        if (est >= thresholdBytes)
                                        {
                                            targets.Add((FormatIp(ip), est));
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            return targets;
        }

        private static string FormatIp(uint ip)
        {
            return $"{(ip >> 24) & 0xFF}.{(ip >> 16) & 0xFF}.{(ip >> 8) & 0xFF}.{ip & 0xFF}";
        }

        public void Reset()
        {
            _sketch8.Reset();
            _sketch16.Reset();
            _sketch24.Reset();
            _sketch32.Reset();
            _totalVolumeBytes = 0;
        }
    }
}
```

---

'''


---

## 6. 🔗 CONNECT: The Pattern Decision Bridge

### 6.1 Enterprise Systems Applications

#### 1. Distributed Telemetry & Observability Pipelines (Datadog, OpenTelemetry, Prometheus)
In web-scale distributed telemetry, billions of metrics, spans, and log lines are generated every second. Aggregating high-cardinality tags (such as `user_id`, `client_ip`, or `api_endpoint`) using exact in-memory hash tables would crash collector nodes via out-of-memory (OOM) exceptions. Production telemetry engines deploy **Space-Saving StreamSummary** containers at the collector tier to maintain the top-100 highest error-generating endpoints with guaranteed bounds on error $\epsilon = N / m$. Concurrently, **Count-Sketch** instances aggregate point-query frequencies of million-cardinality tags, ensuring that heavy-tailed query distributions do not pollute metric percentiles.

#### 2. L4/L7 Network Intrusion Detection & Anti-DDoS Mitigation (Cloudflare, AWS Shield)
During a distributed volumetric SYN flood attack, millions of spoofed IP addresses saturate edge routers. Hardware switches (ASICs) and kernel-bypass drivers (eBPF / XDP) lack the memory to track state for $2^{32}$ IPv4 addresses. Instead, edge packet processors route incoming packet headers through **Dyadic Count-Sketches** embedded directly in eBPF maps. By querying prefix tiers ($/8, /16, /24, /32$), edge defense engines isolate attack targets and malicious botnet clusters in sub-microsecond latency, dynamically dropping malicious traffic before it reaches upstream origin servers.

#### 3. Database Cost-Based Query Optimizers (PostgreSQL, SQL Server, Trino)
Query planners must accurately estimate the selectivity of SQL filter predicates (e.g. `WHERE country = 'US' AND status = 'ACTIVE'`) and predict intermediate join sizes to choose between Nested Loop, Hash Join, and Merge Join. Standard uniform histograms fail catastrophically when columns exhibit heavy Zipfian skew. Database engines run **Space-Saving StreamSummary** during background `ANALYZE` worker jobs to extract the exact **Most Common Values (MCV)** list. For the remaining tail values, a compact **Conservative Count-Min** sketch estimates frequencies with minimal overestimation, ensuring the query planner never underestimates cost or picks a disastrous quadratic execution plan.

#### 4. Search Engine Trending Typeahead & Autocomplete (Google, Bing)
Typeahead search suggestion services process hundreds of thousands of keystrokes per second. To surface breaking news and trending searches in real time, streaming engines feed user query strings into sliding-window **StreamSummary** buffers. If a breaking topic experiences an exponential surge in query volume, the condition $c_x - \epsilon_x > \theta N$ trips immediately, elevating the term to the global autocomplete suggestion ranking with zero false positives.

---

### 6.2 Systematic Trade-Off Comparison Matrix

| Algorithm | Error Metric | Estimation Bias | Time per Update | Space Complexity | Mergeable Across Workers? | Supports Deletions? | Hardware / Cache Friendliness | Primary Failure Mode |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **Count-Min Sketch** | $\ell_1$-norm ($\epsilon \|a\|_1$) | One-sided overestimate ($\hat{a}_x \ge a_x$) | $\mathcal{O}(d)$ | $\mathcal{O}\left(\frac{1}{\epsilon} \ln \frac{1}{\delta}\right)$ | **Yes (Strictly Linear)** $C_{A+B} = C_A + C_B$ | Yes | High: $d$ random cache line reads per update. | Catastrophic overestimation on heavy-tailed Zipfian data. |
| **Conservative Count-Min** | Empirical $\ell_1$ (40–60% lower error) | One-sided overestimate ($\hat{a}_x \ge a_x$) | $\mathcal{O}(d)$ | $\mathcal{O}\left(\frac{1}{\epsilon} \ln \frac{1}{\delta}\right)$ | **No (Path dependent)** Non-linear updates | **No** (Violates monotonic invariant) | High: Two-pass sequential row evaluation. | Non-mergeable in distributed MapReduce/Spark jobs. |
| **Count-Sketch** | $\ell_2$-norm ($\epsilon \|a\|_2$) | **Unbiased** ($\mathbb{E}[\hat{a}_x] = a_x$) | $\mathcal{O}(d)$ | $\mathcal{O}\left(\frac{1}{\epsilon^2} \ln \frac{1}{\delta}\right)$ | **Yes (Strictly Linear)** Vector addition | **Yes** (Supports negative weights) | High: Branchless median sorting network for small $d$. | Quadradic space scaling $\mathcal{O}(1/\epsilon^2)$ vs Count-Min $\mathcal{O}(1/\epsilon)$. |
| **Misra-Gries** | Deterministic $\frac{N}{k}$ | One-sided underestimate ($\hat{f}_x \le f_x$) | $\mathcal{O}(1)$ amortized ($\mathcal{O}(k)$ worst-case) | $\mathcal{O}(k)$ counters | **Yes** (Pairwise counter reduction) | **No** | Medium: Hash table churn during batch decrements. | Underestimates frequencies; batch decrements cause latency spikes. |
| **Space-Saving (StreamSummary)** | Deterministic $\epsilon_x \le \frac{N}{m}$ | One-sided overestimate ($\hat{f}_x \ge f_x$) | **$\mathcal{O}(1)$ Worst-Case** | $\mathcal{O}(m)$ counters | **Yes** (StreamSummary merge algorithm) | **No** | **Exceptional:** Zero GC allocations with array-pooling. | Unmonitored tail items cannot be queried individually. |
| **Lossy Counting (Manku-Motwani)** | Deterministic $\epsilon N$ | One-sided underestimate ($f_x - \epsilon N \le \hat{f}$) | $\mathcal{O}(1)$ amortized ($\mathcal{O}(\frac{1}{\epsilon})$ batch prune) | $\mathcal{O}\left(\frac{1}{\epsilon} \log(\epsilon N)\right)$ | No | **No** | Poor: Frequent periodic window sweeps through table. | Memory fluctuates dynamically based on epoch boundary sweeps. |
| **HeavyKeeper** | Exponential decay on collision | Near-unbiased on heavy hitters | $\mathcal{O}(d)$ | $\mathcal{O}(k \cdot d)$ | No | **No** | High: Fixed 2D fingerprint table in L1 cache. | Probabilistic decay parameter tuning required for stability. |
| **Exact Hash Map (Bounded LRU)** | Exact ($0$ error) | Exact ($0$ error) | $\mathcal{O}(1)$ average | $\mathcal{O}(M)$ | No | Yes | Poor: Pointer chasing, node churn, and GC Gen 2 fragmentation. | Silent eviction of legitimate heavy hitters under memory caps. |

---

## 7. 🎯 CHECKPOINT: Mastery Verification & Spoken Audits

### 7.1 Spoken Technical Synthesis Drill (≤ 60 Seconds)

> *"When designing streaming telemetry and real-time frequency estimation systems under heavy Zipfian skew, standard Count-Min sketches fail because their error is bounded by the colossal $\ell_1$ norm of the stream, swamping rare tail queries with massive overestimation noise.*
>
> *To eliminate this bias, we deploy the **Count-Sketch**. By projecting items with 4-wise independent hash functions into $w = \mathcal{O}(1 / \epsilon^2)$ buckets modulated by zero-mean Rademacher random variables $s_i(x) \in \{-1, +1\}$, colliding elements cancel out in expectation. Taking the median across $d = \mathcal{O}(\log(1 / \delta))$ independent rows yields an unbiased estimator with an $\ell_2$-norm guarantee: $|\hat{a}_x - a_x| \le \epsilon \|a\|_2$, cutting tail error by orders of magnitude.*
>
> *For deterministic Top-K heavy hitters, rather than running $\mathcal{O}(\log m)$ priority queues, we deploy Metwally et al.'s **Space-Saving** algorithm backed by an array-pooled **StreamSummary** doubly linked bucket list. This guarantees strictly $\mathcal{O}(1)$ worst-case updates, bounds overestimation error to $\epsilon \le N / m$, achieves zero false negatives, and eliminates managed garbage collection overhead entirely."*

---

### 7.2 Spaced Repetition Flashcards

#### Card 1: Count-Sketch vs Count-Min Norm Bound
- **Question:** Why does Count-Sketch provide fundamentally superior frequency estimates compared to Count-Min sketch on real-world web and financial data?
- **Answer:** Real-world workloads exhibit heavy-tailed Zipfian distributions. Count-Min's error is bounded by the $\ell_1$-norm ($\epsilon \|a\|_1 = \epsilon N$), where millions of low-frequency tail items aggregate to inflate estimates. Count-Sketch deploys Rademacher random signs $s(x) \in \{-1, +1\}$ that cancel out collision noise in expectation, achieving an $\ell_2$-norm bound ($\epsilon \|a\|_2 \ll \epsilon \|a\|_1$) and isolating tail items from heavy hitter interference.

#### Card 2: Count-Sketch Unbiased Expectation Proof
- **Question:** Formally prove that the single-row Count-Sketch estimator $X_{i, x} = s_i(x) \cdot C[i, h_i(x)]$ is unbiased.
- **Answer:** Expanding $X_{i, x} = s_i(x)^2 a_x + \sum_{y \ne x} a_y s_i(x) s_i(y) \mathbb{I}_{\{h_i(y)=h_i(x)\}}$. Since $s_i(x) \in \{-1, +1\}$, $s_i(x)^2 = 1$. By pairwise independence, $\mathbb{E}[s_i(x) s_i(y)] = \mathbb{E}[s_i(x)] \cdot \mathbb{E}[s_i(y)] = 0 \cdot 0 = 0$. By linearity of expectation, all collision terms evaluate to $0$, yielding $\mathbb{E}[X_{i, x}] = a_x$.

#### Card 3: Count-Sketch Variance Derivation
- **Question:** How does Count-Sketch achieve $\text{Var}[X_{i, x}] \le \frac{1}{w} \|a\|_2^2$?
- **Answer:** The variance $\mathbb{E}[(X_{i, x} - a_x)^2]$ expands to $\sum_{y \ne x} \sum_{z \ne x} a_y a_z \mathbb{E}[s_i(y) s_i(z) \mathbb{I}_y \mathbb{I}_z]$. For $y \ne z$, pairwise independence gives $\mathbb{E}[s_i(y) s_i(z)] = 0$, eliminating all cross terms. For $y = z$, $s_i(y)^2 = 1$ and $\mathbb{E}[\mathbb{I}^2] = \Pr[h(y)=h(x)] = 1/w$. Thus, $\text{Var} = \frac{1}{w} \sum_{y \ne x} a_y^2 \le \frac{1}{w} \|a\|_2^2$.

#### Card 4: Median-of-Estimators Principle
- **Question:** Why does Count-Sketch take the median across $d$ rows rather than the arithmetic mean?
- **Answer:** The arithmetic mean would be corrupted by a single outlier collision with a massive heavy hitter in one row. The median requires more than $d / 2$ independent estimators to fail simultaneously. By Hoeffding's inequality, the probability of $\ge d/2$ failures decays exponentially as $\exp(-d/8) \le \delta$, guaranteeing exponential confidence with only $d = \mathcal{O}(\log(1/\delta))$ rows.

#### Card 5: Conservative Update Heuristic
- **Question:** What is the Conservative Update optimization for Count-Min sketch, and does it ever underestimate true frequency?
- **Answer:** When incrementing item $x$ by $c$, Conservative Update first calculates current estimate $\hat{a}_x = \min_j C[j, h_j(x)]$. It only updates row counters to $\max(C[i, h_i(x)], \hat{a}_x + c)$. It is mathematically proven by induction that zero underestimation is preserved ($C[i, h_i(x)] \ge a_x$ holds at all times), while reducing empirical overestimation by $40\% - 65\%$.

#### Card 6: Conservative Update Systems Limitations
- **Question:** What are the two major systems trade-offs of Conservative Update compared to standard Count-Min?
- **Answer:** 1. Loss of algebraic linearity: Conservative sketches cannot be merged across distributed nodes via simple matrix addition ($C_{A \cup B}^{\text{cons}} \ne C_A^{\text{cons}} + C_B^{\text{cons}}$). 2. Incompatibility with negative updates: Decrements violate the inductive monotonicity invariant.

#### Card 7: Misra-Gries Decrement Invariant
- **Question:** How does the Misra-Gries algorithm guarantee that any item with frequency $> N / k$ is retained?
- **Answer:** Misra-Gries uses $k - 1$ counters. When full and a novel item arrives, it decrements all $k - 1$ counters by $1$ and discards the new item. Each decrement consumes $k$ distinct elements from the stream. Over a stream of length $N$, at most $\lfloor N / k \rfloor$ decrement events can occur. Any item appearing $> N / k$ times cannot have its counter decremented to zero.

#### Card 8: Space-Saving Sum of Counts Invariant
- **Question:** What is the fundamental difference in count conservation between Misra-Gries and Space-Saving?
- **Answer:** Misra-Gries discards counts, producing underestimates: $f_x - N/k \le \hat{f}_x \le f_x$. Space-Saving never discards count mass: upon eviction, the victim's counter is reassigned to the new item and incremented. The sum of all $m$ counters strictly equals total stream length $\sum c_i = N$, producing bounded overestimates: $c_x - \epsilon_x \le f_x \le c_x$.

#### Card 9: Space-Saving Zero False Positives Condition
- **Question:** Under Space-Saving, what exact mathematical condition proves an item is a true heavy hitter ($f_x > \theta N$) with zero false positives?
- **Answer:** Since the true frequency is guaranteed to satisfy $f_x \ge c_x - \epsilon_x$, if a monitored item satisfies $c_x - \epsilon_x > \theta N$, it is mathematically impossible for $f_x$ to be below $\theta N$.

#### Card 10: StreamSummary $\mathcal{O}(1)$ Data Structure
- **Question:** Why does Space-Saving achieve $\mathcal{O}(1)$ updates with StreamSummary, whereas a Min-Heap requires $\mathcal{O}(\log m)$?
- **Answer:** A Min-Heap must sift elements up or down on every counter change. StreamSummary organizes items into a doubly linked list of buckets ordered by value. Incrementing an item moves it to the adjacent bucket ($V \to V + 1$) in $\mathcal{O}(1)$ local pointer operations. Eviction removes an item from the head bucket ($c_{\min}$) in $\mathcal{O}(1)$ time.

#### Card 11: Hardware Cache Line Density
- **Question:** How many 64-bit integer counters fit into a single L1 CPU cache line, and how does this dictate matrix layout?
- **Answer:** An L1 cache line is 64 bytes. A 64-bit signed integer (`long`) is 8 bytes. Exactly 8 counters fit per cache line. Sizing the matrix so that rows fit in L2/L3 cache ensures point queries and updates incur only CPU cache hits (3–14 cycles) rather than DRAM stalls (200 cycles).

#### Card 12: Zero-Allocation Struct Pooling in .NET
- **Question:** How do you eliminate Garbage Collection pauses when maintaining a million-item StreamSummary in C#?
- **Answer:** Replace reference-type `BucketNode` and `ItemNode` objects with preallocated flat arrays of value structs (`ItemNode[] _items`, `BucketNode[] _buckets`). Replace object references with 32-bit integer array indices (`int NextItem`, `int PrevItem`). Free nodes are recycled via an integer stack, completely eliminating managed heap allocations and GC Gen 2 fragmentation.

---

### 7.3 Daily Verification Checklist

- [x] **Mathematical Rigor:** Formal proof completed showing Count-Sketch expectation $\mathbb{E}[X] = a_x$ and variance $\text{Var}[X] \le \frac{1}{w} \|a\|_2^2$ using pairwise independence.
- [x] **Norm Inequality Mastery:** Fully articulated why the $\ell_2$-norm bound dampens Zipfian heavy tails compared to Count-Min's $\ell_1$-norm bound.
- [x] **Concentration Bounds:** Derived the median-of-estimators Chernoff / Hoeffding bound establishing logarithmic row depth $d = \lceil 8 \ln(1 / \delta) \rceil$.
- [x] **Conservative Update Proof:** Proved by mathematical induction that Conservative Count-Min strictly preserves the zero underestimation invariant ($\forall i, C[i, h_i(x)] \ge a_x$).
- [x] **Deterministic Heavy Hitters:** Derived the Misra-Gries decrement invariant ($f_x - N/k \le \hat{f}_x \le f_x$) and the Space-Saving pigeonhole error bound ($\epsilon_x \le \lfloor N / m \rfloor$).
- [x] **StreamSummary Mechanics:** Verified strictly $\mathcal{O}(1)$ worst-case update and eviction pointer mechanics over doubly linked bucket lists.
- [x] **Zero Heap Allocation:** Production-Level C# container implemented with contiguous 1D flat arrays, Carter-Wegman polynomial hashing modulo Mersenne 61 prime, and array-pooled StreamSummary.
- [x] **Microarchitectural Sympathy:** Verified 64-byte L1 cache line layout, branchless median sorting networks, and elimination of managed GC Gen 2 pauses.
- [x] **Real-World Systems Solutions:** Authored complete architectural solutions for HFT order spoofing surveillance, streaming web crawler Top-K tracking, and real-time dyadic DDoS victim identification.
- [x] **Self-Validating Harness:** Executed comprehensive test assertions in `Program.Main()` verifying unbiasedness, error bounds, and boundary conditions.

---

## 8. 📋 Standard Addendum — Scope, ADT Contract & Cost Model

> [!NOTE]
> The sections below complement the lesson above with the additional engineering specifications defined in `dsa-lesson-standard.md` (Sections 01–03, 06–07, 11, and 12).

### 8.1 Canonical Metadata, Prerequisites & Scope (Standard 01)

| Field | Specification |
| :--- | :--- |
| **Canonical ID** | `Day 426 (Week 61)` |
| **Title** | Week 61 — Day 426: Count-Sketch, Conservative Update & Top-K Frequent Items (Space-Saving & Misra-Gries) |
| **Phase / Week** | Phase 14 Dp Opt Probabilistic Systems — Week 61 Probabilistic Filters Membership |
| **Direct Prerequisite** | [day-425-count-min-sketch-heavy-hitters-point-query](day-425-count-min-sketch-heavy-hitters-point-query.md) |
| **Primary Concrete Artifacts** | `MurmurHash64`, `CountSketch`, `from`, `with` |

- **Concrete Engineering Objective:** Beyond the intuition and C# walkthrough above, derive the formal ADT contract, prove correctness invariants, inspect `.NET` runtime equivalents, and design a reproducible benchmark harness for `MurmurHash64`, `CountSketch`, `from`, `with`.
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
| **Baseline Comparison** | Benchmark custom `MurmurHash64`, `CountSketch`, `from`, `with` side-by-side against the equivalent BCL API (or brute-force baseline) under identical workload semantics. |

### 11.2 Next Optimization & Regression Baseline

- **Primary Next Optimization:** Use Kirsch-Mitzenmacher double hashing ($h_1 + i \cdot h_2$) for Bloom filters, cache-line padding for atomic counters, and cross-multiplication (`Int128`) instead of floating-point division in CHT.
- **Regression Guard:** Pin the Release benchmark baseline (median ns/op and bytes allocated) before applying micro-optimizations so any cache or allocation regression is immediately visible.
