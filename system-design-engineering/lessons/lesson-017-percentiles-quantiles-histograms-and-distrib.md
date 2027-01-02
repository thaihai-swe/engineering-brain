# **Lesson 017 — Percentiles, Quantiles, Histograms and Distributions**

## **1. Lesson context and engineering motivation**

In Lesson 016, we learned how to characterize system behavior using mean, median, variance, standard deviation, probability distributions and statistical aggregation.

However, even knowing the mean and standard deviation of request latency is insufficient to understand the complete customer experience.

Consider three banking APIs processing 10,000 requests each.

| Metric                    | API A | API B    | API C  |
| ------------------------- | ----- | -------- | ------ |
| Mean latency              | 50 ms | 50 ms    | 50 ms  |
| Minimum latency           | 50 ms | 10 ms    | 20 ms  |
| Median latency            | 50 ms | 10 ms    | 20 ms  |
| Maximum latency           | 50 ms | 4,010 ms | 320 ms |
| Requests exceeding 100 ms | 0%    | 1%       | 10%    |

All three APIs have identical average latency, but their performance characteristics are fundamentally different.

### **Three systems with identical mean latency**

**API A — Deterministic**

100% · 50 ms

Every customer experiences the same latency.

**API B — Rare extreme delays**

99% · 10 ms

1% of customers experience delays exceeding four seconds.

**API C — Frequent moderate delays**

90% · 20 ms

10% of customers experience noticeably slower responses.

All three distributions have an arithmetic mean of exactly 50 ms.

A solution architect must be able to answer questions such as:

- What latency do 99% of customers experience?
- How many transactions violate the 200 ms latency objective?
- Can latency percentiles from multiple application instances be combined?
- How accurately can a monitoring system estimate p99.99?
- How much memory is required to monitor millions of latency observations?
- Why does a system with low average CPU utilization still experience severe tail latency?
- How should a banking platform select histogram boundaries?

These questions require an understanding of **distributions, quantiles, histograms and statistical sketches**.

## **2. Prerequisites and learning objectives**

This lesson builds directly on the mathematical and performance foundations established in Lessons 011–016.

| Previous lesson                | Foundation used here                                 |
| ------------------------------ | ---------------------------------------------------- |
| 011 — Engineering calculations | Units, dimensions and measurement precision          |
| 012 — Latency                  | Response time, service time and waiting time         |
| 013 — Throughput               | Request rates and completed work                     |
| 014 — Concurrency              | In-flight requests and resource occupancy            |
| 015 — Capacity                 | Saturation and bottleneck identification             |
| 016 — Statistics               | Probability, expectation, variance and distributions |

By the end of this lesson, you should understand the mathematics of quantiles, implement exact and approximate percentile algorithms, design mergeable latency histograms, evaluate statistical sketches, interpret production telemetry and construct percentile-based latency objectives.

The engineering progression is:

**Raw observations**

Individual request durations

**Order statistics**

Sort observations and establish ranks

**Empirical distributions**

Describe cumulative probabilities

**Quantiles and percentiles**

Identify distribution boundaries

**Histograms and sketches**

Compress observations into summaries

**Distributed aggregation**

Combine measurements across instances

**SLIs and SLOs**

Translate distributions into reliability objectives

## **3. Terminology and foundational concepts**

### **3.1 Statistical distribution**

A statistical distribution describes how the possible values of a variable are allocated across its domain.

For request latency:

\\[ R=S+W \\]

where \\(S\\) is service time and \\(W\\) is waiting time.

The latency distribution describes the probability of observing different values of \\(R\\).

It may contain multiple behavioral regimes caused by cache hits, cache misses, database queries, lock contention, garbage collection, retries and network delays.

### **3.2 Fundamental terminology**

| Term              | Definition                                         |
| ----------------- | -------------------------------------------------- |
| Observation       | One measured value                                 |
| Rank              | Position of a value in an ordered dataset          |
| Order statistic   | Observation at a specified sorted position         |
| Quantile          | Boundary associated with a cumulative probability  |
| Percentile        | Quantile expressed as a percentage                 |
| Quartile          | Boundary dividing probability into quarters        |
| Decile            | Boundary dividing probability into tenths          |
| Histogram         | Counts of observations within value intervals      |
| Bucket            | A histogram interval                               |
| CDF               | Cumulative distribution function                   |
| ECDF              | Empirical cumulative distribution function         |
| Survival function | Probability of exceeding a threshold               |
| Quantile sketch   | Compact approximate representation of quantiles    |
| Rank error        | Error in cumulative probability or sorted position |
| Value error       | Error in the estimated numerical quantile          |

### **3.3 Common latency percentiles**

| Percentile | Quantile probability | Upper-tail fraction | Expected observations above boundary per million\* |
| ---------- | -------------------- | ------------------- | -------------------------------------------------- |
| p50        | 0.50                 | 50%                 | 500,000                                            |
| p75        | 0.75                 | 25%                 | 250,000                                            |
| p90        | 0.90                 | 10%                 | 100,000                                            |
| p95        | 0.95                 | 5%                  | 50,000                                             |
| p99        | 0.99                 | 1%                  | 10,000                                             |
| p99.9      | 0.999                | 0.1%                | 1,000                                              |
| p99.99     | 0.9999               | 0.01%               | 100                                                |
| p99.999    | 0.99999              | 0.001%              | 10                                                 |

*For continuous distributions with the corresponding exact population quantiles. Ties and discrete distributions can change the actual exceedance fraction.*

A p99 latency of 200 ms means that at least approximately 99% of observations are at or below 200 ms, according to the chosen quantile definition.

It does not mean that the slowest 1% of requests take exactly 200 ms.

## **4. Conceptual mental models**

### **4.1 Order statistics**

Consider ten banking request durations:

```plaintext
42, 10, 18, 12, 60, 15, 25, 11, 20, 100
```

After sorting:

\\[ 10,11,12,15,18,20,25,42,60,100 \\]

The notation \\(X\_{(k)}\\) represents the kth order statistic.

\\[ X\_{(1)}=10,\qquad X\_{(10)}=100 \\]

The rank tells us where an observation lies relative to other observations, rather than its absolute numerical magnitude.

### **4.2 PDF, CDF and survival function**

These are three different representations of a probability distribution.

### **Three views of an exponential latency distribution**

**Probability density function**

Where probability mass is concentrated.

**Cumulative distribution function**

Probability that latency is at or below x.

**Survival function**

Probability that latency exceeds x.

Illustrative exponential distribution with mean 50 ms. Horizontal axes represent latency in milliseconds.

The PDF answers where probability is concentrated. The CDF answers how much probability has accumulated. The survival function directly describes threshold violations.

### **4.3 Percentiles as inverse probability queries**

A CDF answers:

> What fraction of requests completes within 100 ms?

A quantile answers the inverse question:

> Within what latency do 99% of requests complete?

For performance engineering, both queries are essential.

## **5. Mathematical foundations and formal definitions**

### **5.1 Cumulative distribution function**

For a random variable \\(X\\):

\\[ \boxed{F_X(x)=P(X\leq x)} \\]

Every CDF satisfies:

\\[ 0\leq F_X(x)\leq1 \\]

\\[ x_1\leq x_2\implies F_X(x_1)\leq F_X(x_2) \\]

\\[ \lim\_{x\to-\infty}F_X(x)=0 \\]

\\[ \lim\_{x\to+\infty}F_X(x)=1 \\]

A CDF is also right-continuous.

For a continuous random variable with density \\(f_X(x)\\):

\\[ F_X(x)=\int\_{-\infty}^{x}f_X(t)\\,dt \\]

Where differentiable:

\\[ f_X(x)=\frac{dF_X(x)}{dx} \\]

### **5.2 Empirical cumulative distribution function**

Given observations \\(x_1,\ldots,x_n\\):

\\[ \boxed{ \widehat F_n(x)= \frac1n\sum\_{i=1}^{n} \mathbf1\_{\\{x_i\leq x\\}} } \\]

The indicator function equals one when the observation satisfies the threshold and zero otherwise.

For the sorted dataset:

\\[ 10,11,12,15,18,20,25,42,60,100 \\]

\\[ \widehat F_n(20)=\frac6{10}=0.6 \\]

Therefore, 60% of observed requests complete within 20 ms.

### **5.3 Survival function and complementary CDF**

The survival function is:

\\[ \boxed{ \overline F_X(x)=P(X>x)=1-F_X(x) } \\]

For latency objectives, this is particularly useful:

\\[ P(R>200\text{ ms})=1-F_R(200) \\]

If:

\\[ F_R(200)=0.997 \\]

then:

\\[ P(R>200)=0.003 \\]

At 10,000 RPS, the expected number of threshold violations is:

\\[ 10000(0.003)=30\text{ requests/s} \\]

### **5.4 Generalized inverse quantile function**

For \\(0\<p<1\\):

\\[ \boxed{ Q(p)=\inf\\{x:F_X(x)\geq p\\} } \\]

This definition works even when the CDF contains discontinuities or flat intervals.

The percentile at percentage \\(k\\) is:

\\[ P_k=Q\left(\frac{k}{100}\right) \\]

For a strictly increasing continuous CDF:

\\[ Q(p)=F_X^{-1}(p) \\]

For the empirical distribution, the generalized inverse produces the nearest-rank quantile.

### **5.5 Quantiles of an exponential distribution**

Suppose:

\\[ X\sim\operatorname{Exponential}(\lambda) \\]

The CDF is:

\\[ F(x)=1-e^{-\lambda x} \\]

Set \\(F(x)=p\\):

\\[ p=1-e^{-\lambda x} \\]

\\[ e^{-\lambda x}=1-p \\]

\\[ -\lambda x=\ln(1-p) \\]

Therefore:

\\[ \boxed{ Q(p)=\frac{-\ln(1-p)}{\lambda} } \\]

For mean latency of 50 ms:

\\[ \lambda=\frac1{50}=0.02\text{ ms}^{-1} \\]

| Percentile | Theoretical latency |
| ---------- | ------------------- |
| p50        | 34.66 ms            |
| p90        | 115.13 ms           |
| p95        | 149.79 ms           |
| p99        | 230.26 ms           |
| p99.9      | 345.39 ms           |
| p99.99     | 460.52 ms           |

### **5.6 Quantiles of a normal distribution**

For:

\\[ X\sim\mathcal N(\mu,\sigma^2) \\]

Standardization gives:

\\[ Z=\frac{X-\mu}{\sigma} \\]

Therefore:

\\[ \boxed{ Q_X(p)=\mu+\sigma\Phi^{-1}(p) } \\]

where \\(\Phi^{-1}\\) is the inverse standard normal CDF.

Normal models can be inappropriate for latency because they allow negative values and may underestimate right-tail behavior.

### **5.7 Quantiles of a lognormal distribution**

If:

\\[ \ln X\sim\mathcal N(\mu,\sigma^2) \\]

then:

\\[ \boxed{ Q_X(p)=e^{\mu+\sigma\Phi^{-1}(p)} } \\]

The mean is:

\\[ E[X]=e^{\mu+\sigma^2/2} \\]

The median is:

\\[ Q(0.5)=e^\mu \\]

Consequently:

\\[ \frac{E[X]}{\operatorname{Median}(X)} =e^{\sigma^2/2} \\]

Increasing log-scale variance separates the mean from the median and produces a longer right tail.

### **5.8 Quantiles of a Pareto distribution**

For a Pareto Type I distribution with minimum \\(x_m\\) and shape \\(\alpha>0\\):

\\[ F(x)=1-\left(\frac{x_m}{x}\right)^\alpha \\]

Solving for \\(x\\):

\\[ \boxed{ Q(p)=\frac{x_m}{(1-p)^{1/\alpha}} } \\]

The mean exists only when \\(\alpha>1\\), and variance exists only when \\(\alpha>2\\).

For \\(x_m=10\\) ms and \\(\alpha=1.5\\):

\\[ Q(0.99)\approx215.44\text{ ms} \\]

\\[ Q(0.9999)\approx4641.59\text{ ms} \\]

Extreme percentiles grow much faster than in an exponential distribution.

### **5.9 Distribution comparison**

ExponentialLognormalPareto

01.5K3K4.5K6Kp50p90p95p99p99.9p99.99

Illustrative population quantiles in milliseconds. All three distributions have mean latency of approximately 30 ms. The lognormal has log-scale SD 1; the Pareto has shape 1.5.

Equal mean latency does not imply equal tail latency.

### **5.10 Quartiles, deciles and interquartile range**

Quartiles:

\\[ Q_1=Q(0.25),\quad Q_2=Q(0.5),\quad Q_3=Q(0.75) \\]

The interquartile range is:

\\[ \boxed{IQR=Q_3-Q_1} \\]

Tukey's exploratory outlier fences are:

\\[ L=Q_1-1.5IQR \\]

\\[ U=Q_3+1.5IQR \\]

Values outside these fences are potential outliers, not automatically invalid measurements.

In a banking system, an outlier might represent a genuine deadlock, transaction-log stall or connection-pool timeout. Removing it may conceal the very problem that monitoring should reveal.

## **6. Internal architecture and component mechanisms**

### **6.1 Production latency measurement pipeline**

A distributed banking application cannot usually retain every raw latency measurement indefinitely.

Instead, measurements pass through an aggregation pipeline.

### **6.2 Raw measurement representation**

A latency observation may contain:

```json
{
  "service": "payment-api",
  "operation": "fund-transfer",
  "region": "primary",
  "duration_ms": 83.7,
  "outcome": "success"
}
```

Raw observations are useful for diagnostics and offline analysis. However, retaining every event at high throughput is expensive.

At 100,000 RPS and 200 bytes per observation:

\\[ 100000(200)=20,000,000\text{ bytes/s} \\]

\\[ 20,000,000(86400)=1.728\text{ TB/day} \\]

This excludes indexing, replication and storage overhead.

Histograms and sketches reduce the volume of statistical telemetry.

### **6.3 Histogram internal representation**

A fixed-boundary histogram typically maintains:

```plaintext
Count
Sum
Optional minimum and maximum
Bucket boundaries
Bucket counts
```

For example:

| Bucket       | Count |
| ------------ | ----- |
| 0–10 ms      | 120   |
| 10–25 ms     | 480   |
| 25–50 ms     | 250   |
| 50–100 ms    | 100   |
| 100–200 ms   | 40    |
| Above 200 ms | 10    |
| Total        | 1,000 |

The histogram retains approximate distribution information while discarding the exact individual observations.

### **6.4 Cumulative versus noncumulative buckets**

Noncumulative counts describe disjoint intervals.

Cumulative counts describe observations at or below a boundary.

| Upper boundary | Noncumulative | Cumulative |
| -------------- | ------------- | ---------- |
| 10 ms          | 120           | 120        |
| 25 ms          | 480           | 600        |
| 50 ms          | 250           | 850        |
| 100 ms         | 100           | 950        |
| 200 ms         | 40            | 990        |
| +∞             | 10            | 1,000      |

Interval count

Cumulative count

03006009001.2K102550100200+∞

Prometheus classic histograms expose cumulative bucket counts. OpenTelemetry explicit histograms use disjoint bucket counts in their data representation.

### **6.5 Instrumentation cost**

For \\(b\\) buckets:

- Linear bucket search costs \\(O(b)\\) per observation.
- Binary search costs \\(O(\log b)\\).
- Direct indexing for suitable uniform or logarithmic buckets can approach \\(O(1)\\).
- Histogram merging costs \\(O(b)\\) when boundaries align.

High-throughput instrumentation must also consider atomic increments, cache-line contention, thread-local aggregation, memory allocation and export frequency.

## **7. Detailed algorithms and execution flows**

### **7.1 Nearest-rank percentile algorithm**

For a sorted sample of size \\(n\\):

\\[ \boxed{ k=\lceil pn\rceil } \\]

\\[ Q(p)=x\_{(k)} \\]

For \\(p=0\\), implementations commonly return the minimum by convention.

Using:

\\[ 10,11,12,15,18,20,25,42,60,100 \\]

The p95 rank is:

\\[ k=\lceil0.95(10)\rceil=10 \\]

Therefore:

\\[ p95=100\text{ ms} \\]

### **7.2 Linear interpolation — Type 7**

A widely used quantile convention, commonly called Hyndman–Fan Type 7, uses the zero-based position:

\\[ h=(n-1)p \\]

Define:

\\[ j=\lfloor h\rfloor,\qquad g=h-j \\]

Then:

\\[ \boxed{ Q(p)=x_j+g(x\_{j+1}-x_j) } \\]

At the upper endpoint, return the maximum.

For p95:

\\[ h=9(0.95)=8.55 \\]

\\[ Q(0.95)=60+0.55(100-60) \\]

\\[ \boxed{p95=82\text{ ms}} \\]

Both 100 ms and 82 ms are valid answers under different quantile conventions.

### **7.3 Quantile estimation conventions**

| Convention | Description                                          |
| ---------- | ---------------------------------------------------- |
| Type 1     | Inverse empirical CDF                                |
| Type 2     | Averages at certain empirical discontinuities        |
| Type 3     | Nearest even order statistic                         |
| Type 4     | Linear interpolation of empirical plotting positions |
| Type 5     | Hazen plotting positions                             |
| Type 6     | Positions based on \\(k/(n+1)\\)                     |
| Type 7     | Positions based on \\((k-1)/(n-1)\\)                 |
| Type 8     | Approximately median-unbiased                        |
| Type 9     | Approximately unbiased for normal order statistics   |

There is no single universally adopted sample percentile algorithm.

When comparing results from databases, Python, monitoring platforms and application code, establish the quantile convention explicitly.

### **7.4 Interactive exact percentile calculator**

Latency observations (ms)

10, 11, 12, 15, 18, 20, 25, 42, 60, 100

Percentile

p50

p75

p90

p95

p99

p99.9

p99.99

Nearest rankLinear interpolation

Calculated p95

# **82.0000 ms**

Observations

## **10**

Zero-based position

## **8.5500**

Minimum

## **10 ms**

Maximum

## **100 ms**

Sorted: 10, 11, 12, 15, 18, 20, 25, 42, 60, 100

### **7.5 Exact quantiles using sorting**

```plaintext
Input: observations, percentile p

1. Validate observations.
2. Sort observations.
3. Calculate quantile position.
4. Retrieve required order statistics.
5. Apply the selected interpolation convention.
6. Return result.
```

Complexity:

\\[ T(n)=O(n\log n) \\]

Sorting is appropriate when many quantiles must be calculated from the same dataset.

### **7.6 Quickselect**

Quickselect finds the kth smallest observation without completely sorting the dataset.

It is based on the partitioning operation used by Quicksort.

Find the fifth smallest observation

42

10

18

12

60

15

25

11

20

100

Partition around pivot 20

10, 18, 12, 15, 11

Less than pivot

20

42, 60, 25, 100

Greater

Search only the left partition because the fifth smallest observation must be there.

## **Result: 18 ms**

Expected complexity with randomized pivots:

\\[ E[T(n)]=O(n) \\]

Worst-case complexity:

\\[ T\_{\text{worst}}(n)=O(n^2) \\]

Median-of-medians selection provides worst-case linear complexity, although its constants and implementation complexity can make randomized selection preferable in practice.

### **7.7 Exact streaming median**

An exact online median can be maintained using two heaps.

```plaintext
Max heap                 Min heap
Lower half               Upper half

      18                      20
     /  \                    /  \
   15    12                25    42
  /  \                    /  \
10   11                  60  100
```

The required invariants are:

\\[ \max(H\_{\text{lower}})\leq\min(H\_{\text{upper}}) \\]

\\[ \left||H\_{\text{lower}}|-|H\_{\text{upper}}|\right|\leq1 \\]

Insertion:

\\[ O(\log n) \\]

Median retrieval:

\\[ O(1) \\]

Memory:

\\[ O(n) \\]

This is exact but does not solve the unbounded-memory problem for continuous production telemetry.

## **8. Histogram construction, distribution diagrams and density estimation**

### **8.1 Fixed-width histograms**

For a domain starting at \\(a\\) with bucket width \\(w\\), the zero-based bucket index for left-closed, right-open intervals is:

\\[ \boxed{ i=\left\lfloor\frac{x-a}{w}\right\rfloor } \\]

Example with width 25 ms:

```plaintext
[0,25)
[25,50)
[50,75)
[75,100)
...
```

Fixed-width buckets are simple, but a single width may not represent both submillisecond operations and multi-second delays efficiently.

### **8.2 Exponential and logarithmic buckets**

Define boundaries:

\\[ b_i=b_0r^i \\]

where \\(r>1\\).

For \\(b_0=1\\) ms and \\(r=2\\):

\\[ 1,2,4,8,16,32,64,128,256,512,1024 \\]

Exponential buckets provide finer absolute resolution for small values and coarser absolute resolution for large values.

### **8.3 Histogram density normalization**

If bucket \\(i\\) has width \\(w_i\\), count \\(c_i\\) and total count \\(n\\):

\\[ \boxed{ \widehat f_i=\frac{c_i}{nw_i} } \\]

Then:

\\[ \sum_i\widehat f_iw_i=1 \\]

For unequal-width buckets, probability density should be represented using normalized heights. Plotting raw counts as though they were densities can misrepresent the distribution.

### **8.4 Bucket-width selection**

Common exploratory histogram rules include:

**Sturges' rule**

\\[ k=\lceil1+\log_2n\rceil \\]

**Scott's rule**

\\[ h=3.5sn^{-1/3} \\]

**Freedman–Diaconis rule**

\\[ \boxed{ h=2IQR\\,n^{-1/3} } \\]

Freedman–Diaconis uses the robust interquartile range rather than standard deviation.

These rules are useful for exploratory statistical visualization. Production telemetry buckets should additionally be selected according to SLO thresholds, latency ranges, accuracy requirements and storage budgets.

### **8.5 Kernel density estimation**

Kernel density estimation, or KDE, constructs a smooth density estimate:

\\[ \boxed{ \widehat f_h(x)= \frac1{nh}\sum\_{i=1}^{n} K\left(\frac{x-x_i}{h}\right) } \\]

For a Gaussian kernel:

\\[ K(u)=\frac1{\sqrt{2\pi}}e^{-u^2/2} \\]

The bandwidth \\(h\\) controls smoothness.

- Small bandwidth preserves local detail but can produce noisy estimates.
- Large bandwidth produces smoother curves but can hide distinct workload modes.

### **Interactive kernel density estimation**

Kernel bandwidth

12 ms

Two illustrative workload clusters. Gaussian KDE can assign density to negative latency near the boundary; boundary correction or a suitable transformation is needed for rigorous nonnegative latency modeling.

KDE is useful for offline distribution analysis. It is generally not the primary aggregation structure for high-volume operational latency metrics.

## **9. Worked calculations, histogram interpolation and estimation errors**

### **9.1 Estimating percentiles from histogram buckets**

Consider a histogram containing 1,000 banking requests.

| Upper boundary | Cumulative count | Cumulative probability |
| -------------- | ---------------- | ---------------------- |
| 10 ms          | 120              | 12%                    |
| 25 ms          | 600              | 60%                    |
| 50 ms          | 850              | 85%                    |
| 100 ms         | 950              | 95%                    |
| 200 ms         | 990              | 99%                    |
| 500 ms         | 998              | 99.8%                  |
| 1,000 ms       | 1,000            | 100%                   |

We want to estimate p97.

The target cumulative count is:

\\[ r=pn=0.97(1000)=970 \\]

The target falls inside the interval:

\\[ (100,200] \\]

The histogram contains 40 observations in this interval.

Assuming uniform distribution within the bucket:

\\[ \boxed{ \widehat Q(p)=L+ (U-L)\frac{pn-C\_{\text{previous}}} {C\_{\text{current}}-C\_{\text{previous}}} } \\]

Substituting:

\\[ \widehat Q(0.97)=100+ (200-100)\frac{970-950}{990-950} \\]

\\[ \boxed{p97\approx150\text{ ms}} \\]

The exact percentile could be anywhere inside that bucket. The interpolation assumption is not evidence that the observations are actually uniformly distributed.

### **9.2 Interactive histogram percentile calculator**

### **Histogram interpolation laboratory**

Edit the number of observations in each latency bucket.

0–10 ms

10–25 ms

25–50 ms

50–100 ms

100–200 ms

200–500 ms

500–1000 ms

Target percentile

p97

Estimated percentile

# **150.00 ms**

Observations

# **1,000**

Quantile bucket

## **100–200 ms**

Bucket uncertainty width

## **100 ms**

Reset exampleLinear interpolation estimates a value inside the bucket. It cannot recover the original observations.

### **9.3 Rank error versus value error**

Two fundamentally different accuracy guarantees exist.

A rank-error guarantee bounds the error in cumulative probability:

\\[ |\widehat p-p|\leq\epsilon \\]

For \\(\epsilon=0.01\\), a requested p99 quantile may correspond approximately to a rank between p98 and p100.

A value-error guarantee instead bounds the numerical error:

\\[ |\widehat Q(p)-Q(p)|\leq\epsilon \\]

A relative value-error guarantee takes the form:

\\[ \boxed{ \frac{|\widehat Q(p)-Q(p)|}{|Q(p)|} \leq\alpha } \\]

For a true p99 of 200 ms and relative error of 1%, the estimate lies between 198 and 202 ms.

These guarantees are not interchangeable.

### **9.4 Why small rank errors can create enormous latency errors**

For a differentiable, strictly increasing CDF:

\\[ F(Q(p))=p \\]

Differentiate both sides:

\\[ f(Q(p))Q'(p)=1 \\]

Therefore:

\\[ \boxed{ Q'(p)=\frac1{f(Q(p))} } \\]

For a small rank error \\(\Delta p\\):

\\[ \Delta Q\approx\frac{\Delta p}{f(Q(p))} \\]

When probability density near a quantile is small, a small rank error can produce a large numerical error.

For an exponential distribution:

\\[ Q'(p)=\frac1{\lambda(1-p)} \\]

With mean 50 ms:

| Quantile | Local derivative | Approximate value change for rank change 0.0001 |
| -------- | ---------------- | ----------------------------------------------- |
| p90      | 500 ms           | 0.05 ms                                         |
| p99      | 5,000 ms         | 0.5 ms                                          |
| p99.9    | 50,000 ms        | 5 ms                                            |
| p99.99   | 500,000 ms       | 50 ms                                           |

The final column is a local derivative approximation, not an exact finite-difference calculation.

### **9.5 Exponential bucket relative-error derivation**

Suppose a positive observation belongs to a bucket:

\\[ L\<x\leq U \\]

and:

\\[ U=\gamma L \\]

Choose a representative value \\(v\\) that balances the worst relative errors at both boundaries:

\\[ \frac{v-L}{L}=\frac{U-v}{U} \\]

Solving:

\\[ v=\frac{2LU}{L+U} \\]

The resulting worst-case relative error is:

\\[ \boxed{ \alpha=\frac{U-L}{U+L} =\frac{\gamma-1}{\gamma+1} } \\]

Rearranging:

\\[ \boxed{ \gamma=\frac{1+\alpha}{1-\alpha} } \\]

This is the mathematical basis of relative-error logarithmic bucketing used by algorithms such as DDSketch.

## **10. Architectural alternatives and streaming quantile algorithms**

Exact quantiles require retaining enough information to recover order statistics. In an unbounded stream, this generally requires unbounded memory unless the value domain is restricted.

Production systems therefore use approximate representations.

### **10.1 Greenwald–Khanna algorithm**

The Greenwald–Khanna algorithm, commonly called GK, maintains a sorted summary of tuples:

\\[ (v_i,g_i,\Delta_i) \\]

Here:

- \\(v_i\\) is a retained observation.
- \\(g_i\\) contributes to its minimum possible rank.
- \\(\Delta_i\\) represents additional rank uncertainty.

The rank bounds are:

\\[ r\_{\min}(v_i)=\sum\_{j\leq i}g_j \\]

\\[ r\_{\max}(v_i)=r\_{\min}(v_i)+\Delta_i \\]

The algorithm inserts observations into the summary and periodically compresses adjacent entries while maintaining rank-error invariants.

The classical GK algorithm provides deterministic rank-error guarantees with space complexity:

\\[ O\left(\frac1\epsilon\log(\epsilon n)\right) \\]

for the usual regime where \\(\epsilon n\\) is sufficiently large.

It is attractive when deterministic rank accuracy is important. The original algorithm is not straightforwardly fully mergeable in the same sense as modern distributed sketches.

### **10.2 KLL sketch**

The Karnin–Lang–Liberty sketch maintains multiple compaction levels.

At level \\(h\\), each retained observation represents weight:

\\[ w_h=2^h \\]

When a level fills:

1. Sort the observations in that level.
2. Randomly select alternating entries.
3. Discard the remaining entries.
4. Promote selected entries to the next level with doubled weight.

Conceptual compaction example. Real KLL implementations use level-specific capacities and randomized compaction policies.

KLL provides probabilistic rank-error guarantees and supports merging. Its theoretical space bounds improve on earlier quantile summaries.

### **10.3 t-digest**

A t-digest compresses observations into weighted centroids:

\\[ C_i=(\mu_i,w_i) \\]

where \\(\mu_i\\) is a centroid mean and \\(w_i\\) is its weight.

When two centroids merge:

\\[ \mu\_{\text{merged}} =\frac{w_A\mu_A+w_B\mu_B}{w_A+w_B} \\]

\\[ w\_{\text{merged}}=w_A+w_B \\]

A scale function limits centroid sizes according to their position in the cumulative distribution. Centroids near the tails are generally kept smaller than those near the center.

t-digest is widely used for approximate tail quantiles. Its empirical accuracy can be excellent, but it should not be treated as providing a universal deterministic relative-value error bound.

Merge order, compression configuration and data distribution can influence accuracy.

### **10.4 HDR Histogram**

High Dynamic Range Histogram, or HDR Histogram, uses a bucket and sub-bucket representation inspired by floating-point numbers.

It provides configurable significant-digit precision over a wide integer value range.

For example:

```plaintext
Lowest discernible value: 1 microsecond
Highest trackable value: 60 seconds
Significant digits: 3
```

It is particularly useful for latency benchmarking because it can represent very small and very large durations without allocating one counter per possible value.

Important characteristics include fast recording, bounded configured memory, high dynamic range, mergeable compatible histograms and optional coordinated-omission correction facilities.

The precision applies to recorded values, not to uncertainty about the population percentile.

### **10.5 DDSketch**

DDSketch maps positive observations into logarithmic bins.

For:

\\[ \gamma=\frac{1+\alpha}{1-\alpha} \\]

A possible indexing convention is:

\\[ k=\lceil\log\_\gamma x\rceil \\]

The bin represents:

\\[ \gamma^{k-1}\<x\leq\gamma^k \\]

Its representative is:

\\[ \widehat x=\frac{2\gamma^k}{1+\gamma} \\]

The resulting relative value error is bounded by \\(\alpha\\) for positive values in uncollapsed bins, subject to the mapping's numerical accuracy.

Compatible sketches merge by adding counts associated with the same bin indices.

Practical implementations additionally handle zero, negative values, floating-point boundary cases and bounded-memory collapsing stores. Collapsing bins can affect the accuracy guarantee for quantiles in the collapsed region.

### **10.6 Algorithm comparison**

| Algorithm       | Accuracy model                          | Mergeability                                    | Typical use                    |
| --------------- | --------------------------------------- | ----------------------------------------------- | ------------------------------ |
| Exact sorting   | Exact sample quantile                   | Requires observations or equivalent information | Offline analysis               |
| Quickselect     | Exact order statistic                   | Not a compact summary                           | Single quantile                |
| Fixed histogram | Bucket-dependent value resolution       | Yes, aligned boundaries                         | Operational metrics            |
| HDR Histogram   | Configured significant-digit resolution | Yes, compatible configurations                  | Latency benchmarks             |
| GK              | Deterministic rank error                | Limited in original form                        | Streaming statistics           |
| KLL             | Probabilistic rank error                | Yes                                             | Distributed analytics          |
| t-digest        | Empirical tail-focused accuracy         | Yes                                             | Approximate tail quantiles     |
| DDSketch        | Relative value error                    | Yes, compatible mapping                         | Distributed latency monitoring |

The correct algorithm depends on the required guarantee, memory budget, dynamic range, distribution shape and aggregation topology.

## **11. Performance, scalability and sample-size modeling**

### **11.1 Extreme percentiles and expected tail observations**

For \\(n\\) independent observations from a continuous distribution, the expected number exceeding the true population p-quantile is:

\\[ \boxed{E[K]=n(1-p)} \\]

For p99.99:

\\[ 1-p=0.0001 \\]

With 10,000 observations:

\\[ E[K]=1 \\]

This is not enough to obtain a stable estimate of extreme tail behavior.

### **11.2 Probability of observing the tail**

The number of observations exceeding the true population quantile follows:

\\[ K\sim\operatorname{Binomial}(n,1-p) \\]

Probability of observing no exceedances:

\\[ P(K=0)=p^n \\]

Probability of at least one exceedance:

\\[ \boxed{P(K\geq1)=1-p^n} \\]

For p99.99 and 10,000 observations:

\\[ P(K\geq1)=1-0.9999^{10000} \\]

\\[ \approx63.21\\% \\]

There is still approximately a 36.79% probability of observing no requests above the true p99.99 boundary.

### **11.3 Sample-size requirement**

To observe at least one exceedance with probability \\(c\\):

\\[ 1-p^n\geq c \\]

\\[ \boxed{ n\geq \frac{\ln(1-c)}{\ln p} } \\]

| Quantile | Samples for 95% chance of one exceedance | Samples for 100 expected exceedances |
| -------- | ---------------------------------------- | ------------------------------------ |
| p95      | 59                                       | 2,000                                |
| p99      | 299                                      | 10,000                               |
| p99.9    | 2,995                                    | 100,000                              |
| p99.99   | 29,956                                   | 1,000,000                            |
| p99.999  | 299,572                                  | 10,000,000                           |

Observing one exceedance is a much weaker requirement than estimating a quantile accurately.

### **11.4 Interactive extreme-percentile sample-size calculator**

Target percentile

p99p99.9p99.99p99.999

Endpoint request rate

100 RPS

Observation duration

60 seconds

Total observations

# **6,000**

Expected tail observations

# **0.60**

Chance of observing the tail

# **45.12%**

Chance of missing the tail

# **54.88%**

Samples for 95% chance of one exceedance

29,956

Time for 100 expected tail observations

166.67 min

Assumes independent observations from a stationary continuous distribution. Correlated incidents and changing workload composition can invalidate the model.

### **11.5 Quantile estimation uncertainty**

For independent observations and a sufficiently regular density near the true quantile:

\\[ \sqrt n(\widehat Q(p)-Q(p)) \xrightarrow{d} \mathcal N\left( 0,\frac{p(1-p)}{f(Q(p))^2} \right) \\]

Therefore, the approximate standard error is:

\\[ \boxed{ SE(\widehat Q(p))\approx \frac{\sqrt{p(1-p)}}{\sqrt n\\,f(Q(p))} } \\]

This connects three factors:

- Sample size.
- Quantile probability.
- Local probability density.

For an exponential latency distribution with mean 50 ms:

\\[ f(Q(p))=\lambda(1-p) \\]

Thus:

\\[ SE(\widehat Q(p)) \approx50\sqrt{\frac{p}{n(1-p)}} \\]

At one million observations:

| Quantile | Approximate standard error |
| -------- | -------------------------- |
| p95      | 0.218 ms                   |
| p99      | 0.497 ms                   |
| p99.9    | 1.580 ms                   |
| p99.99   | 5.000 ms                   |

This approximation becomes unreliable when the expected number of tail observations is very small.

### **11.6 Distribution-free ECDF uncertainty**

The Dvoretzky–Kiefer–Wolfowitz inequality gives a simultaneous bound for the empirical CDF under IID sampling:

\\[ P\left( \sup_x|\widehat F_n(x)-F(x)|>\epsilon \right) \leq2e^{-2n\epsilon^2} \\]

For confidence \\(1-\delta\\):

\\[ \boxed{ \epsilon=\sqrt{\frac{\ln(2/\delta)}{2n}} } \\]

At \\(n=100000\\) and 95% confidence:

\\[ \epsilon\approx0.00429 \\]

This bounds CDF error by approximately 0.429 percentage points simultaneously across thresholds. It is conservative for many individual queries and does not directly provide a small latency-value error in the extreme tail.

### **11.7 Histogram memory and telemetry cost**

Assume 30 finite bucket boundaries, one overflow bucket and two additional statistics: count and sum.

With 8-byte counters:

\\[ M=(30+1+2)(8)=264\text{ bytes} \\]

For 10,000 distinct metric label combinations:

\\[ M=2.64\text{ MB} \\]

This is only the theoretical counter storage, excluding labels, indexes, timestamps, synchronization and runtime object overhead.

For Prometheus classic histograms, those combinations would expose approximately:

\\[ 10000(33)=330000 \\]

time series.

At a 15-second scrape interval:

\\[ \frac{330000}{15}=22000 \\]

samples per second, or approximately 1.9 billion samples per day before compression and other storage effects.

Metric cardinality can dominate the cost of the histogram algorithm itself.

## **12. Distributed statistical aggregation and correctness**

### **12.1 Why percentiles cannot be averaged**

Consider two banking API instances.

| Instance | Requests | Latency distribution     | p99      |
| -------- | -------- | ------------------------ | -------- |
| A        | 9,900    | All requests at 10 ms    | 10 ms    |
| B        | 100      | All requests at 1,000 ms | 1,000 ms |

Arithmetic average of instance p99 values:

\\[ \frac{10+1000}{2}=505\text{ ms} \\]

Request-weighted average of instance p99 values:

\\[ 0.99(10)+0.01(1000)=19.9\text{ ms} \\]

However, the combined nearest-rank p99 is:

\\[ \boxed{p99\_{\text{global}}=10\text{ ms}} \\]

The combined p99.9 is 1,000 ms.

Neither averaging method reconstructs the global quantile.

### **12.2 Correct workload-weighted distribution**

Suppose workload class \\(i\\) has cumulative distribution \\(F_i(x)\\) and traffic weight \\(w_i\\).

The mixture distribution is:

\\[ \boxed{ F\_{\text{global}}(x)=\sum_iw_iF_i(x) } \\]

where:

\\[ \sum_iw_i=1 \\]

The global quantile is:

\\[ \boxed{ Q\_{\text{global}}(p) =\inf\left\\{x:\sum_iw_iF_i(x)\geq p\right\\} } \\]

In general:

\\[ Q\_{\text{global}}(p)\neq\sum_iw_iQ_i(p) \\]

The correct procedure is to aggregate distributions first and calculate quantiles afterward.

### **12.3 Interactive distributed percentile demonstration**

Fast instance · 10 ms/request

9,900

Slow instance · 1,000 ms/request

100

p95p99p99.9

Fast observations: 99.00% · Slow observations: 1.00%

Correct global p99

# **10 ms**

Incorrect averaged percentile

# **505 ms**

Incorrect weighted percentile

## **19.90 ms**

Global percentile rank

## **9,900**

### **12.4 Distributed histogram merging**

Consider three application instances with aligned bucket boundaries.

| Boundary | Instance A | Instance B | Instance C | Merged |
| -------- | ---------- | ---------- | ---------- | ------ |
| 10 ms    | 100        | 200        | 50         | 350    |
| 50 ms    | 400        | 500        | 100        | 1,000  |
| 100 ms   | 450        | 550        | 200        | 1,200  |
| 200 ms   | 490        | 590        | 290        | 1,370  |
| +∞       | 500        | 600        | 300        | 1,400  |

These are cumulative counts.

The global histogram is obtained by summing corresponding counts:

\\[ \boxed{ C\_{\text{global},j}=\sum_iC\_{i,j} } \\]

The merged p95 target rank is:

\\[ 0.95(1400)=1330 \\]

The target lies between 100 and 200 ms.

\\[ \widehat Q(0.95)=100+ 100\frac{1330-1200}{1370-1200} \\]

\\[ \boxed{p95\approx176.47\text{ ms}} \\]

### **12.5 Distributed aggregation invariants**

| Invariant               | Requirement                                                     |
| ----------------------- | --------------------------------------------------------------- |
| Count conservation      | Merged count equals sum of source counts                        |
| Boundary compatibility  | Same units and compatible bucket schemas                        |
| Monotonicity            | Cumulative counts never decrease with boundary                  |
| Quantile monotonicity   | Higher quantile probabilities cannot produce smaller values     |
| Window consistency      | Observations belong to the intended time interval               |
| Temporality consistency | Delta and cumulative representations are handled correctly      |
| Overflow accounting     | Observations beyond finite boundaries remain counted            |
| Outcome consistency     | Success, failure and timeout populations are explicitly defined |

Incompatible explicit histograms cannot generally be merged exactly into an arbitrary finer histogram. They may be coarsened to shared boundaries, but lost within-bucket information cannot be recovered.

### **12.6 Time-window aggregation**

A p99 for a one-minute window cannot be averaged with the p99 of another one-minute window to obtain a two-minute p99.

The correct operation is:

```plaintext
Window 1 histogram
        +
Window 2 histogram
        ↓
Merged two-minute histogram
        ↓
Calculate p99
```

For cumulative counters, compute reset-aware increases or rates before aggregating across independent processes.

## **13. Failure scenarios, reliability and measurement correctness**

### **13.1 Low-volume percentile instability**

A banking administrative endpoint receives only 20 requests per hour.

Its nearest-rank p99 is:

\\[ \lceil0.99(20)\rceil=20 \\]

Therefore, p99 is simply the maximum.

If one request changes from 200 ms to 5 seconds, the reported p99 changes dramatically.

The metric is mathematically valid but statistically unstable as an estimator of the underlying population p99.

Always display request count alongside extreme percentiles.

### **13.2 Timeout censoring**

Suppose 10,000 payment attempts produce:

| Outcome                  | Count |
| ------------------------ | ----- |
| Successful within 200 ms | 9,800 |
| Successful after 200 ms  | 150   |
| Timeout after 5 seconds  | 50    |

Success-only latency compliance:

\\[ \frac{9800}{9950}=98.49\\% \\]

All-attempt successful-and-fast compliance:

\\[ \frac{9800}{10000}=98\\% \\]

A successful-request percentile cannot represent the customer experience of failed or timed-out attempts.

A timeout can be recorded as a client-observed duration, but it does not establish the natural server completion time.

### **13.3 Coordinated omission**

Consider a load generator issuing requests every 10 ms under normal operation.

A server stalls for one second.

An open-loop workload continues scheduling requests during the stall. A closed-loop generator with one outstanding request may issue no additional requests until the stalled request completes.

The closed-loop generator omits many requests that would have experienced queueing during the stall.

HDR Histogram supports recording corrected values based on an expected observation interval, but correction is model-dependent. It does not replace representative workload generation.

### **13.4 Histogram overflow**

If the largest finite bucket is 1 second and 2% of observations exceed it, p99 lies in the overflow bucket.

The histogram establishes:

\\[ p99>1000\text{ ms} \\]

It cannot determine the exact percentile without additional information.

Some monitoring implementations return the highest finite boundary when the quantile falls in the overflow bucket. Such a returned value should not be interpreted as the actual latency.

### **13.5 Common production measurement failures**

| Failure                         | Effect                  | Mitigation                                   |
| ------------------------------- | ----------------------- | -------------------------------------------- |
| Different histogram boundaries  | Invalid aggregation     | Standardize schemas                          |
| Mixed time units                | Incorrect distribution  | Enforce seconds or milliseconds consistently |
| Averaged percentiles            | False global metrics    | Merge distributions                          |
| Missing timeout observations    | Optimistic tail latency | Record all relevant outcomes                 |
| Extremely coarse buckets        | Large value uncertainty | Add meaningful boundaries                    |
| Excessive bucket count          | Telemetry cost          | Match precision to requirements              |
| Account IDs as metric labels    | Cardinality explosion   | Use bounded route and outcome labels         |
| Counter resets                  | Incorrect window counts | Reset-aware queries                          |
| Unrepresentative trace sampling | Biased quantiles        | Separate tracing from population metrics     |
| Long aggregation windows        | Hidden short incidents  | Combine short and long windows               |

## **14. Technology comparison and implementation investigation**

### **14.1 Prometheus classic histograms**

A classic histogram might expose:

```plaintext
banking_request_duration_seconds_bucket{le="0.01"} 120
banking_request_duration_seconds_bucket{le="0.025"} 600
banking_request_duration_seconds_bucket{le="0.05"} 850
banking_request_duration_seconds_bucket{le="0.1"} 950
banking_request_duration_seconds_bucket{le="0.2"} 990
banking_request_duration_seconds_bucket{le="+Inf"} 1000
banking_request_duration_seconds_count 1000
banking_request_duration_seconds_sum 35.8
```

The `le` label represents the inclusive upper boundary.

Calculate service-wide p99 over five minutes:

```promql
histogram_quantile(
  0.99,
  sum by (le) (
    rate(
      banking_request_duration_seconds_bucket[5m]
    )
  )
)
```

Calculate endpoint-specific p99:

```promql
histogram_quantile(
  0.99,
  sum by (route, le) (
    rate(
      banking_request_duration_seconds_bucket[5m]
    )
  )
)
```

The aggregation must retain the `le` label for classic histograms.

### **14.2 Direct latency SLI calculation**

If the latency objective is 200 ms, include a bucket with boundary 0.2 seconds.

```promql
sum(
  rate(
    banking_request_duration_seconds_bucket{
      le="0.2",
      outcome="success"
    }[5m]
  )
)
/
sum(
  rate(
    banking_request_duration_seconds_count[5m]
  )
)
```

This calculates the fraction of recorded attempts that are both successful and within 200 ms.

Unlike an interpolated percentile, this ratio does not require estimating the distribution within a bucket when the threshold matches an explicit boundary.

### **14.3 Prometheus native histograms**

Native histograms represent distributions using a more compact histogram sample rather than exposing every bucket as a separate traditional time series.

For standard exponential schemas, bucket boundaries are based on powers of two.

A native histogram quantile query can take the form:

```promql
histogram_quantile(
  0.99,
  sum(
    rate(
      banking_request_duration_seconds[5m]
    )
  )
)
```

Native histograms support compatible schema aggregation and exponential interpolation for standard exponential buckets. Custom bucket configurations and zero buckets have different interpolation considerations.

Actual support depends on the Prometheus version, client library, ingestion path and configuration.

### **14.4 Prometheus summaries**

A summary may calculate configured quantiles within the instrumented process.

For example:

```plaintext
request_duration_seconds{quantile="0.95"} 0.18
request_duration_seconds{quantile="0.99"} 0.35
```

The count and sum can be aggregated across instances, but the exported quantile values cannot generally be combined into a global quantile.

For horizontally scaled banking services, mergeable histograms are often more appropriate.

### **14.5 OpenTelemetry explicit histograms**

An explicit histogram data point conceptually contains:

```json
{
  "count": 1000,
  "sum": 35.8,
  "explicitBounds": [0.01, 0.025, 0.05, 0.1, 0.2],
  "bucketCounts": [120, 480, 250, 100, 40, 10]
}
```

The number of bucket counts is one greater than the number of explicit boundaries.

The representation may also include minimum, maximum, exemplars, timestamps and aggregation temporality.

### **14.6 OpenTelemetry exponential histograms**

The exponential histogram base is:

\\[ \boxed{ b=2^{2^{-\text{scale}}} } \\]

Positive bucket index \\(i\\) represents:

\\[ (b^i,b^{i+1}] \\]

Higher scale provides finer resolution.

| Scale | Bucket ratio | Minimax relative value error |
| ----- | ------------ | ---------------------------- |
| 0     | 2.0000       | 33.33%                       |
| 1     | 1.4142       | 17.16%                       |
| 2     | 1.1892       | 8.64%                        |
| 3     | 1.0905       | 4.33%                        |
| 4     | 1.0443       | 2.17%                        |
| 5     | 1.0219       | 1.08%                        |

The error column describes the theoretical minimax representative for a positive bucket, not a guarantee that every backend uses that representative.

An important property is perfect subsetting: higher-resolution exponential buckets can be downscaled into compatible lower-resolution buckets without splitting their counts.

### **14.7 SQL Server percentile functions**

SQL Server supports continuous and discrete percentile calculations.

```sql
SELECT DISTINCT
    Endpoint,
    PERCENTILE_CONT(0.50)
        WITHIN GROUP (ORDER BY DurationMs)
        OVER (PARTITION BY Endpoint) AS P50,
    PERCENTILE_CONT(0.95)
        WITHIN GROUP (ORDER BY DurationMs)
        OVER (PARTITION BY Endpoint) AS P95,
    PERCENTILE_CONT(0.99)
        WITHIN GROUP (ORDER BY DurationMs)
        OVER (PARTITION BY Endpoint) AS P99
FROM dbo.RequestTelemetry;
```

`PERCENTILE_CONT` interpolates between observations.

`PERCENTILE_DISC` returns an observed value according to discrete cumulative rank.

SQL Server 2022 and later also provide approximate percentile aggregate functions. Verify availability and accuracy guarantees for the deployed database version.

### **14.8 PostgreSQL percentile functions**

```sql
SELECT
    endpoint,
    COUNT(*) AS request_count,
    AVG(duration_ms) AS mean_ms,
    percentile_cont(0.50)
        WITHIN GROUP (ORDER BY duration_ms) AS p50,
    percentile_cont(0.95)
        WITHIN GROUP (ORDER BY duration_ms) AS p95,
    percentile_disc(0.99)
        WITHIN GROUP (ORDER BY duration_ms) AS p99
FROM request_telemetry
GROUP BY endpoint;
```

PostgreSQL also supports passing an array of percentile probabilities to its ordered-set percentile aggregates.

Exact percentile computation over large datasets can require substantial sorting, memory and temporary storage. Approximate sketches may be preferable for high-volume telemetry analytics.

## **15. Standalone C#/.NET implementations**

### **15.1 Exact quantiles, Quickselect and mergeable histograms**

Create a standalone console application:

```bash
dotnet new console -n QuantileLab
cd QuantileLab
```

Replace `Program.cs` with the following implementation.

```csharp

using System;
using System.Linq;

double[] values =
{
    42, 10, 18, 12, 60,
    15, 25, 11, 20, 100
};

foreach (double p in new[] { 0.5, 0.95, 0.99 })
{
    Console.WriteLine(
        $"p{p * 100}: " +
        $"nearest={Quantiles.NearestRank(values, p):F2}, " +
        $"linear={Quantiles.Linear(values, p):F2}, " +
        $"select={Quantiles.SelectQuantile(values, p):F2}");
}

double[] boundaries =
{
    10, 25, 50, 100, 200, 500, 1000
};

var first = new LatencyHistogram(boundaries);
var second = new LatencyHistogram(boundaries);
var combined = new LatencyHistogram(boundaries);

foreach (double x in values.Take(5))
    first.Record(x);

foreach (double x in values.Skip(5))
    second.Record(x);

foreach (double x in values)
    combined.Record(x);

first.Merge(second);

if (!first.Counts.SequenceEqual(combined.Counts))
    throw new Exception("Histogram merge failed.");

if (first.Count != combined.Count)
    throw new Exception("Count conservation failed.");

Console.WriteLine(
    $"Merged histogram p95: " +
    $"{first.EstimateQuantile(0.95):F2}");

public static class Quantiles
{
    private static void Validate(
        double[] values, double p)
    {
        if (values.Length == 0)
            throw new ArgumentException("Empty dataset.");

        if (!double.IsFinite(p) || p < 0 || p > 1)
            throw new ArgumentOutOfRangeException(nameof(p));

        if (values.Any(x => !double.IsFinite(x)))
            throw new ArgumentException("Nonfinite observation.");
    }

    public static double NearestRank(
        double[] values, double p)
    {
        Validate(values, p);

        double[] sorted = values.OrderBy(x => x).ToArray();

        int k = Math.Max(
            0,
            (int)Math.Ceiling(p * sorted.Length) - 1);

        return sorted[k];
    }

    public static double Linear(
        double[] values, double p)
    {
        Validate(values, p);

        double[] sorted = values.OrderBy(x => x).ToArray();

        double h = (sorted.Length - 1) * p;

        int j = (int)Math.Floor(h);
        double g = h - j;

        if (j == sorted.Length - 1)
            return sorted[j];

        return sorted[j] * (1 - g)
             + sorted[j + 1] * g;
    }

    public static double SelectQuantile(
        double[] values, double p)
    {
        Validate(values, p);

        int k = Math.Max(
            0,
            (int)Math.Ceiling(p * values.Length) - 1);

        return Quickselect((double[])values.Clone(), k);
    }

    private static double Quickselect(
        double[] a, int k)
    {
        int left = 0;
        int right = a.Length - 1;

        while (left < right)
        {
            double pivot =
                a[Random.Shared.Next(left, right + 1)];

            int lt = left;
            int i = left;
            int gt = right;

            // Three-way partitioning handles duplicate values.
            while (i <= gt)
            {
                if (a[i] < pivot)
                {
                    (a[lt], a[i]) = (a[i], a[lt]);
                    lt++;
                    i++;
                }
                else if (a[i] > pivot)
                {
                    (a[i], a[gt]) = (a[gt], a[i]);
                    gt--;
                }
                else
                {
                    i++;
                }
            }

            if (k < lt)
                right = lt - 1;
            else if (k > gt)
                left = gt + 1;
            else
                return a[k];
        }

        return a[left];
    }
}

public sealed class LatencyHistogram
{
    private readonly double[] _bounds;
    private readonly long[] _counts;

    public long Count { get; private set; }
    public double Sum { get; private set; }

    public long[] Counts => (long[])_counts.Clone();

    public LatencyHistogram(double[] bounds)
    {
        if (bounds.Length == 0)
            throw new ArgumentException("No boundaries.");

        for (int i = 0; i < bounds.Length; i++)
        {
            if (!double.IsFinite(bounds[i]) ||
                bounds[i] <= 0 ||
                (i > 0 && bounds[i] <= bounds[i - 1]))
            {
                throw new ArgumentException(
                    "Boundaries must be positive and increasing.");
            }
        }

        _bounds = (double[])bounds.Clone();
        _counts = new long[bounds.Length + 1];
    }

    public void Record(double x)
    {
        if (!double.IsFinite(x) || x < 0)
            throw new ArgumentException("Invalid latency.");

        int i = Array.BinarySearch(_bounds, x);

        if (i < 0)
            i = ~i;

        _counts[i]++;
        Count++;
        Sum += x;
    }

    public void Merge(LatencyHistogram other)
    {
        if (ReferenceEquals(this, other))
            throw new ArgumentException("Self merge.");

        if (!_bounds.SequenceEqual(other._bounds))
            throw new ArgumentException(
                "Incompatible histogram boundaries.");

        for (int i = 0; i < _counts.Length; i++)
            _counts[i] += other._counts[i];

        Count += other.Count;
        Sum += other.Sum;
    }

    public double EstimateQuantile(double p)
    {
        if (!double.IsFinite(p) || p <= 0 || p > 1)
            throw new ArgumentOutOfRangeException(nameof(p));

        if (Count == 0)
            return double.NaN;

        double target = p * Count;
        long cumulative = 0;

        for (int i = 0; i < _counts.Length; i++)
        {
            long previous = cumulative;
            cumulative += _counts[i];

            if (_counts[i] == 0 || cumulative < target)
                continue;

            // Exact value cannot be bounded above
            // when the quantile is in the overflow bucket.
            if (i == _bounds.Length)
                return double.PositiveInfinity;

            double lower = i == 0 ? 0 : _bounds[i - 1];
            double upper = _bounds[i];

            double fraction =
                (target - previous) / _counts[i];

            return lower + fraction * (upper - lower);
        }

        return double.NaN;
    }
}

```

Run:

```bash
dotnet run -c Release
```

Expected exact-quantile results:

| Percentile | Nearest rank | Linear interpolation | Quickselect |
| ---------- | ------------ | -------------------- | ----------- |
| p50        | 18           | 19                   | 18          |
| p95        | 100          | 82                   | 100         |
| p99        | 100          | 96.4                 | 100         |

The histogram deliberately returns positive infinity for an unbounded overflow quantile. This is a sentinel indicating insufficient upper-bound information, not a measured infinite latency.

This implementation is educational. It is not thread-safe, does not guard every counter against integer overflow and does not implement rolling windows or distributed transport.

### **15.2 ASP.NET Core and OpenTelemetry histogram instrumentation**

A production application should normally use established instrumentation libraries rather than maintaining custom histogram state inside every request handler.

Install the relevant OpenTelemetry packages:

```bash
dotnet add package OpenTelemetry.Extensions.Hosting
dotnet add package OpenTelemetry.Exporter.Prometheus.AspNetCore --prerelease
```

The prerelease option is included because availability and stability of the exporter package can depend on the selected version. Pin compatible package versions for a reproducible deployment.

Example minimal ASP.NET Core application:

```csharp

using System.Diagnostics;
using System.Diagnostics.Metrics;
using OpenTelemetry.Metrics;

var builder = WebApplication.CreateBuilder(args);

var boundaries = new double[]
{
    0.001, 0.002, 0.005, 0.01,
    0.02, 0.025, 0.05, 0.075,
    0.1, 0.15, 0.2, 0.25,
    0.3, 0.5, 0.75, 1.0,
    2.0, 5.0, 10.0
};

builder.Services.AddOpenTelemetry()
    .WithMetrics(metrics => metrics
        .AddMeter("Banking.Api")
        .AddView(
            "banking.request.duration",
            new ExplicitBucketHistogramConfiguration
            {
                Boundaries = boundaries
            })
        .AddPrometheusExporter());

var app = builder.Build();

app.Use(async (context, next) =>
{
    long start = Stopwatch.GetTimestamp();
    string outcome = "failure";

    try
    {
        await next(context);

        outcome =
            context.Response.StatusCode >= 200 &&
            context.Response.StatusCode < 300
                ? "success"
                : "failure";
    }
    catch (OperationCanceledException)
    {
        outcome = "cancelled";
        throw;
    }
    finally
    {
        double elapsed =
            Stopwatch.GetElapsedTime(start).TotalSeconds;

        string route =
            (context.GetEndpoint() as RouteEndpoint)?
                .RoutePattern.RawText
            ?? "unmatched";

        BankingMetrics.Duration.Record(
            elapsed,
            new KeyValuePair<string, object?>(
                "route", route),
            new KeyValuePair<string, object?>(
                "outcome", outcome));
    }
});

app.MapGet("/accounts/{id}/balance",
    async (string id) =>
    {
        // Synthetic workload, not actual banking logic.
        await Task.Delay(Random.Shared.Next(10, 40));
        return Results.Ok(new { account = id, balance = 1000 });
    });

app.MapPrometheusScrapingEndpoint();

app.Run();

public static class BankingMetrics
{
    private static readonly Meter Meter =
        new("Banking.Api");

    public static readonly Histogram<double> Duration =
        Meter.CreateHistogram<double>(
            "banking.request.duration",
            unit: "s",
            description: "Observed request duration");
}

```

The route template is used as a metric dimension instead of the actual account identifier. This avoids creating one metric series per bank account.

Production refinements include explicit timeout classification, authentication, appropriate middleware ordering, exclusion of telemetry endpoints, protected metrics exposure and integration with the organization's collector architecture.

**Execution boundary:** The C# examples have not been compiled or executed here because the available environment does not contain the .NET SDK. Package-specific integration APIs should be checked against the versions selected for deployment.

## **16. Enterprise banking latency-distribution case study**

We will extend the banking capacity model established in Lessons 011–016 by introducing endpoint-specific latency distributions, exact and approximate percentiles, statistical uncertainty and latency SLOs.

The infrastructure and workload parameters are illustrative assumptions. The synthetic latency experiment below was actually executed.

### **16.1 Architecture and measurement points**

Measure end-to-end customer latency separately from internal resource latency. An internal database p99 is not necessarily the customer-facing p99.

### **16.2 Baseline workload**

| Workload            | Traffic share | RPS   | Mean latency | Latency SD |
| ------------------- | ------------- | ----- | ------------ | ---------- |
| Balance inquiry     | 70%           | 1,400 | 20 ms        | 8 ms       |
| Fund transfer       | 20%           | 400   | 100 ms       | 60 ms      |
| Statement retrieval | 10%           | 200   | 200 ms       | 150 ms     |
| Total               | 100%          | 2,000 | 54 ms        | 80.37 ms   |

The global mean and variance are inherited from Lesson 016.

### **16.3 Constructing endpoint-specific distributions**

For the synthetic experiment, model each endpoint using a lognormal distribution.

Given arithmetic mean \\(m\\) and standard deviation \\(s\\):

\\[ \sigma\_{\log}^2= \ln\left(1+\frac{s^2}{m^2}\right) \\]

\\[ \mu\_{\log}=\ln m-\frac{\sigma\_{\log}^2}{2} \\]

These follow from the lognormal moment equations:

\\[ m=e^{\mu+\sigma^2/2} \\]

\\[ s^2=(e^{\sigma^2}-1)m^2 \\]

The lognormal assumption is a modeling decision. Actual banking latency distributions can be multimodal, censored, correlated and affected by queueing.

### **16.4 Actual synthetic latency experiment**

I generated 100,000 latency observations using Python's standard library and random seed 43:

- 70,000 balance inquiries.
- 20,000 fund transfers.
- 10,000 statement requests.

All reported quantiles use the nearest-rank convention.

### **Executed banking latency simulation**

Observations

# **100,000**

Observed global mean

# **54.06 ms**

Observed global p99

# **389.43 ms**

Requests exceeding 200 ms

# **4.939%**

p50

p95

p99

0 ms250 ms500 ms750 ms1K msBalanceTransferStatementGlobal

Complete observed results:

| Metric       | Balance | Transfer | Statement | Global  |
| ------------ | ------- | -------- | --------- | ------- |
| Count        | 70,000  | 20,000   | 10,000    | 100,000 |
| Mean         | 19.98   | 100.39   | 199.92    | 54.06   |
| p50          | 18.56   | 86.10    | 160.13    | 23.00   |
| p95          | 34.90   | 214.09   | 477.52    | 198.84  |
| p99          | 45.34   | 308.90   | 778.71    | 389.43  |
| p99.9        | 61.46   | 476.63   | 1,212.28  | 779.57  |
| Above 200 ms | 0%      | 6.43%    | 36.53%    | 4.939%  |

All latency values are in milliseconds.

The zero observed balance violations do not establish a zero population violation probability.

### **16.5 Workload-weighted p99 calculation**

Incorrect approach:

\\[ 0.7(45.34)+0.2(308.90)+0.1(778.71) \\]

\\[ \approx171.39\text{ ms} \\]

Actual combined p99:

\\[ \boxed{389.43\text{ ms}} \\]

The weighted average of endpoint p99 values underestimates the actual global p99 by approximately 56%.

The global distribution must be reconstructed from observations or mergeable summaries.

### **16.6 Workload-weighted threshold violations**

Unlike quantiles, threshold violation probabilities can be weighted directly.

\\[ P(R>200)= \sum_iw_iP(R_i>200) \\]

Using the executed experiment:

\\[ =0.7(0)+0.2(0.0643)+0.1(0.3653) \\]

\\[ =0.04939 \\]

At 2,000 RPS:

\\[ 2000(0.04939)=98.78 \\]

This corresponds to an estimated 98.78 violations per second if the observed synthetic distribution remains representative.

Statement retrieval accounts for:

\\[ \frac{0.1(0.3653)}{0.04939} \approx73.96\\% \\]

of threshold violations, despite accounting for only 10% of traffic.

### **Contribution to 200 ms threshold violations**

26%

74%

Fund transfer

1,286 violations

Statement retrieval

3,653 violations

Executed synthetic sample: 4,939 total violations.

### **16.7 Interactive banking workload-distribution model**

The following calculator uses theoretical lognormal CDFs derived from the baseline endpoint means and standard deviations. It is separate from the executed random sample.

### **Banking workload mix and tail latency**

Fund transfer share

20%

Statement share

10%

Remaining balance inquiry share: 70%

Total offered traffic

2,000 RPS

Latency objective

200 ms

p50p95p99p99.9

Weighted mean latency

# **54.0 ms**

Global p99

# **386.5 ms**

Threshold violation rate

# **4.959%**

Expected violations/second

# **99.18**

Balance

Transfer

Statement

Global

Modeled storage demand

6,400 / 12,000 IOPS

Theoretical mixture model. Traffic rate affects expected violation counts and resource demand, but this calculator does not dynamically simulate queueing latency.

### **16.8 Consolidated resource capacity**

From Lesson 016:

| Resource             | Baseline demand | Capacity    | Utilization |
| -------------------- | --------------- | ----------- | ----------- |
| Application CPU      | 8.4 cores       | 24 cores    | 35%         |
| Database connections | 43.2 average    | 180         | 24%         |
| Database CPU         | 5.8 cores       | 16 cores    | 36.25%      |
| Storage              | 6,400 IOPS      | 12,000 IOPS | 53.33%      |
| Transaction log      | 3.125 MiB/s     | 20 MiB/s    | 15.63%      |
| Messaging            | 800/s           | 2,000/s     | 40%         |

Despite relatively low modeled average utilization, the synthetic global p99 is approximately 389 ms.

This illustrates why a utilization dashboard cannot replace a latency-distribution dashboard.

### **16.9 Resource occupancy and latency inflation**

Little's Law gives:

\\[ L=\lambda E[R] \\]

At the baseline mean of 54 ms:

\\[ L=2000(0.054)=108 \\]

Suppose a database incident causes 1% of all requests to experience an additional two seconds of waiting.

The additional mean latency is:

\\[ \Delta E[R]=0.01(2000)=20\text{ ms} \\]

The new mean becomes:

\\[ E[R']=74\text{ ms} \\]

The additional mean in-flight occupancy is:

\\[ \Delta L=2000(0.02)=40 \\]

This does not imply that every additional in-flight request holds a database connection. Resource occupancy depends on where the waiting occurs.

If the delay occurs while a connection or exclusive lock is held, the incident may amplify resource contention.

### **16.10 Hot-account contention and tail latency**

Retain the Lesson 016 assumptions:

\\[ \lambda\_{\text{hot}}=8\text{ TPS} \\]

\\[ E[S]=40\text{ ms} \\]

\\[ \rho=0.32 \\]

For deterministic lock holding:

\\[ P(\text{additional arrival during lock}) =1-e^{-0.32} \\]

\\[ =27.39\\% \\]

Now consider a rare lock-holding stall.

If 99% of lock holds last 40 ms and 1% last 2 seconds:

\\[ E[S]=0.99(0.04)+0.01(2) \\]

\\[ =0.0596\text{ seconds} \\]

Second moment:

\\[ E[S^2]=0.99(0.04^2)+0.01(2^2) \\]

\\[ =0.041584\text{ seconds}^2 \\]

Utilization:

\\[ \rho=8(0.0596)=0.4768 \\]

Using the M/G/1 mean waiting-time model:

\\[ E[W_q]=\frac{8(0.041584)}{2(1-0.4768)} \\]

\\[ \boxed{E[W_q]\approx317.92\text{ ms}} \\]

Compared with the original deterministic-lock model:

\\[ E[W_q]\approx9.41\text{ ms} \\]

The rare stall increases modeled mean waiting time by approximately 34 times.

The actual p99 waiting time cannot be derived from the mean alone. A queueing distribution calculation or discrete-event simulation is required.

### **16.11 Histogram bucket design for banking endpoints**

A possible explicit bucket schema, in milliseconds:

```plaintext
1, 2, 5, 10, 20, 25, 50, 75,
100, 150, 200, 250, 300, 500,
750, 1000, 2000, 5000, 10000
```

Design rationale:

| Boundary     | Purpose                                 |
| ------------ | --------------------------------------- |
| 1–10 ms      | Fast internal operations                |
| 20–50 ms     | Balance inquiry performance             |
| 100–200 ms   | Interactive banking objectives          |
| 250–500 ms   | Transfer and statement tail behavior    |
| 1–2 seconds  | Severe customer delays                  |
| 5–10 seconds | Timeout and degraded operation analysis |

This schema is a starting assumption. Actual boundaries should be refined using measured distributions and explicit business objectives.

### **16.12 Endpoint-specific SLO design**

Illustrative objectives:

| Endpoint            | Good-event definition      | Target |
| ------------------- | -------------------------- | ------ |
| Balance inquiry     | Successful within 50 ms    | 99%    |
| Fund transfer       | Successful within 300 ms   | 99%    |
| Statement retrieval | Successful within 1 second | 99%    |

The numerator is the number of successful requests satisfying the endpoint's threshold. The denominator is all eligible attempts.

Using the observed sample quantiles:

- Balance p99 is 45.34 ms, consistent with the latency-only threshold.
- Transfer p99 is 308.90 ms, exceeding the 300 ms threshold.
- Statement p99 is 778.71 ms, below the 1-second threshold.

The synthetic experiment contains no modeled failures, so it cannot validate a real successful-and-fast SLO.

### **16.13 Latency error budgets**

For a 99% latency SLO:

\\[ \text{Allowed bad-event fraction}=1-0.99=0.01 \\]

At 400 transfer attempts per second over 30 days:

\\[ N=400(30)(86400) \\]

\\[ =1,036,800,000 \\]

Allowed bad events:

\\[ 0.01N=10,368,000 \\]

The burn rate is:

\\[ \boxed{ B=\frac{\text{Observed bad-event fraction}} {\text{Allowed bad-event fraction}} } \\]

If a service with a 99% objective observes 4% bad events:

\\[ B=\frac{0.04}{0.01}=4 \\]

It is consuming its error budget four times faster than the sustainable rate, assuming that violation rate persists.

## **17. Practical laboratories and controlled Python experiments**

### **17.1 Laboratory A — Exact quantiles and mergeable histograms**

Create `quantile_lab.py`.

```python

import bisect
import math
import random


def validate(values, p):
    if not values:
        raise ValueError("Empty dataset")

    if not math.isfinite(p) or not 0 <= p <= 1:
        raise ValueError("Invalid quantile probability")

    if any(not math.isfinite(x) for x in values):
        raise ValueError("Nonfinite observation")


def nearest_rank(values, p):
    validate(values, p)

    ordered = sorted(values)
    index = max(0, math.ceil(p * len(ordered)) - 1)

    return ordered[index]


def linear_quantile(values, p):
    validate(values, p)

    ordered = sorted(values)

    h = (len(ordered) - 1) * p
    j = math.floor(h)
    g = h - j

    if j == len(ordered) - 1:
        return ordered[j]

    return (
        ordered[j] * (1 - g)
        + ordered[j + 1] * g
    )


def quickselect(values, k, seed=42):
    a = list(values)

    if not 0 <= k < len(a):
        raise IndexError("Invalid rank")

    if any(not math.isfinite(x) for x in a):
        raise ValueError("Nonfinite observation")

    rng = random.Random(seed)

    left = 0
    right = len(a) - 1

    while left < right:
        pivot = a[rng.randint(left, right)]

        lt = left
        i = left
        gt = right

        while i <= gt:
            if a[i] < pivot:
                a[lt], a[i] = a[i], a[lt]
                lt += 1
                i += 1

            elif a[i] > pivot:
                a[i], a[gt] = a[gt], a[i]
                gt -= 1

            else:
                i += 1

        if k < lt:
            right = lt - 1

        elif k > gt:
            left = gt + 1

        else:
            return a[k]

    return a[left]


class Histogram:
    def __init__(self, bounds):
        self.bounds = tuple(bounds)

        if not self.bounds:
            raise ValueError("Missing boundaries")

        if any(
            not math.isfinite(x) or x <= 0
            for x in self.bounds
        ):
            raise ValueError("Invalid boundaries")

        if any(
            a >= b for a, b in
            zip(self.bounds, self.bounds[1:])
        ):
            raise ValueError("Boundaries must increase")

        self.counts = [0] * (len(bounds) + 1)
        self.count = 0
        self.total = 0.0

    def record(self, x):
        if not math.isfinite(x) or x < 0:
            raise ValueError("Invalid latency")

        i = bisect.bisect_left(self.bounds, x)

        self.counts[i] += 1
        self.count += 1
        self.total += x

    def merge(self, other):
        if self is other:
            raise ValueError("Self merge")

        if self.bounds != other.bounds:
            raise ValueError("Incompatible boundaries")

        self.counts = [
            a + b
            for a, b in zip(self.counts, other.counts)
        ]

        self.count += other.count
        self.total += other.total

    def quantile(self, p):
        if not math.isfinite(p) or not 0 < p <= 1:
            raise ValueError("Invalid probability")

        if self.count == 0:
            return math.nan

        target = p * self.count
        cumulative = 0

        for i, count in enumerate(self.counts):
            previous = cumulative
            cumulative += count

            if count == 0 or cumulative < target:
                continue

            if i == len(self.bounds):
                return math.inf

            lower = self.bounds[i - 1] if i else 0
            upper = self.bounds[i]

            fraction = (target - previous) / count

            return lower + fraction * (upper - lower)

        return math.nan


if __name__ == "__main__":
    values = [
        42, 10, 18, 12, 60,
        15, 25, 11, 20, 100
    ]

    for p in [0.5, 0.95, 0.99]:
        k = math.ceil(p * len(values)) - 1

        print(
            p,
            nearest_rank(values, p),
            linear_quantile(values, p),
            quickselect(values, k)
        )

    a = Histogram([10, 25, 50, 100, 200])
    b = Histogram([10, 25, 50, 100, 200])

    for x in values[:5]:
        a.record(x)

    for x in values[5:]:
        b.record(x)

    a.merge(b)

    print("Merged counts:", a.counts)
    print("Estimated p95:", a.quantile(0.95))

```

Run:

```bash
python quantile_lab.py
```

### **17.2 Laboratory B — Simplified relative-error logarithmic sketch**

This implementation demonstrates the mathematical principle of DDSketch. It is not a complete production DDSketch implementation.

```python

import math
from collections import Counter


class RelativeSketch:
    def __init__(self, alpha=0.01):
        if not 0 < alpha < 1:
            raise ValueError("Invalid relative error")

        self.alpha = alpha
        self.gamma = (1 + alpha) / (1 - alpha)
        self.log_gamma = math.log(self.gamma)

        self.bins = Counter()
        self.zero_count = 0
        self.count = 0

    def record(self, x):
        if not math.isfinite(x) or x < 0:
            raise ValueError("Invalid observation")

        if x == 0:
            self.zero_count += 1
        else:
            index = math.ceil(
                math.log(x) / self.log_gamma
            )
            self.bins[index] += 1

        self.count += 1

    def merge(self, other):
        if self is other:
            raise ValueError("Self merge")

        if self.alpha != other.alpha:
            raise ValueError("Incompatible mappings")

        self.bins.update(other.bins)
        self.zero_count += other.zero_count
        self.count += other.count

    def quantile(self, p):
        if not math.isfinite(p) or not 0 <= p <= 1:
            raise ValueError("Invalid probability")

        if not self.count:
            return math.nan

        rank = max(1, math.ceil(p * self.count))

        cumulative = self.zero_count

        if rank <= cumulative:
            return 0.0

        for index in sorted(self.bins):
            cumulative += self.bins[index]

            if cumulative >= rank:
                upper = math.exp(
                    index * self.log_gamma
                )

                return 2 * upper / (1 + self.gamma)

        raise RuntimeError("Invalid sketch state")

```

The implementation supports nonnegative observations, compatible merging and approximate nearest-rank quantiles.

It does not implement negative-value stores, bounded-memory collapsing, optimized logarithmic mappings or robust handling of every extreme floating-point value.

### **17.3 Interactive relative-error sketch sizing**

For a positive latency range:

\\[ [x\_{\min},x\_{\max}] \\]

The approximate number of logarithmic bins needed to cover the range is:

\\[ B\approx \left\lceil \frac{\ln(x\_{\max}/x\_{\min})} {\ln((1+\alpha)/(1-\alpha))} \right\rceil+1 \\]

Relative value error

±1.0%

Minimum tracked latency1 microsecondMaximum tracked latency60 seconds

Bucket ratio

# **1.02020**

Approximate bins

# **897**

Dense 8-byte counter storage

## **7.01 KiB**

Error at 500 ms

## **±5.00 ms**

Estimates dense counter storage only. Sparse maps, indexes, metadata and runtime objects have different memory costs.

### **17.4 Laboratory C — Controlled histogram accuracy experiment**

The experiment compares exact nearest-rank quantiles with approximate fixed-boundary histogram quantiles.

Configuration:

| Parameter                    | Value                |
| ---------------------------- | -------------------- |
| Random seed                  | 42                   |
| Observations                 | 100,000              |
| Distribution                 | Lognormal            |
| Population median            | 20 ms                |
| Log-scale standard deviation | 1                    |
| Histogram interpolation      | Linear within bucket |

Reproduction script:

```python

import math
import random
import statistics
import bisect

rng = random.Random(42)

values = sorted(
    rng.lognormvariate(math.log(20), 1)
    for _ in range(100_000)
)

bounds = [
    5, 10, 20, 30, 50, 75,
    100, 150, 200, 300, 500,
    1000, 2000
]

cumulative = [
    bisect.bisect_right(values, b)
    for b in bounds
]

for p in [0.5, 0.95, 0.99, 0.999, 0.9999]:
    target = p * len(values)

    exact = values[math.ceil(target) - 1]

    i = bisect.bisect_left(
        cumulative, math.ceil(target)
    )

    if i == len(bounds):
        estimate = math.inf
    else:
        lower = bounds[i - 1] if i else 0
        previous = cumulative[i - 1] if i else 0

        estimate = lower + (
            bounds[i] - lower
        ) * (
            (target - previous)
            / (cumulative[i] - previous)
        )

    relative_error = (
        (estimate - exact) / exact * 100
    )

    print(
        f"p{100*p:g}",
        f"exact={exact:.4f}",
        f"estimated={estimate:.4f}",
        f"error={relative_error:.4f}%"
    )

print("Mean:", statistics.mean(values))
print("Maximum:", max(values))
print("Cumulative counts:", cumulative)

```

### **17.5 Actual executed histogram results**

I executed this experiment using the specified seed, distribution, sample count and bucket boundaries.

| Percentile | Exact    | Histogram estimate | Relative error |
| ---------- | -------- | ------------------ | -------------- |
| p50        | 20.0498  | 20.0680            | +0.09%         |
| p95        | 104.0035 | 106.7246           | +2.62%         |
| p99        | 201.2590 | 203.0986           | +0.91%         |
| p99.9      | 427.8008 | 466.2745           | +8.99%         |
| p99.99     | 738.1475 | 919.6429           | +24.59%        |

Exact quantile

Histogram estimate

0 ms250 ms500 ms750 ms1K msp50p95p99p99.9p99.99

0%7%14%21%28%p50p95p99p99.9p99.99

Additional actual results:

| Metric          | Observed value |
| --------------- | -------------- |
| Mean latency    | 32.8999 ms     |
| Maximum latency | 1,014.6312 ms  |
| Observations    | 100,000        |

The histogram provides excellent accuracy for some quantiles and poor accuracy for others.

In particular, the p99.99 estimate differs from the exact sample percentile by approximately 181.50 ms.

### **17.6 Why the p99.99 estimate was inaccurate**

The executed cumulative counts included:

| Boundary | Cumulative count |
| -------- | ---------------- |
| 300 ms   | 99,688           |
| 500 ms   | 99,943           |
| 1,000 ms | 99,999           |
| 2,000 ms | 100,000          |

The p99.99 target rank is:

\\[ r=99990 \\]

It falls within the interval:

\\[ (500,1000] \\]

The interpolation calculation is:

\\[ 500+ 500\frac{99990-99943}{99999-99943} \\]

\\[ =919.6429\text{ ms} \\]

The exact value is 738.1475 ms.

The bucket is too wide to resolve this extreme quantile accurately, and the within-bucket distribution is not uniform.

Increasing the sample count does not automatically eliminate this quantization error. The histogram schema must also provide sufficient resolution.

### **17.7 Laboratory D — Reproduce the banking case study**

```python

import math
import random
import statistics

rng = random.Random(43)

workloads = [
    ("balance", 70_000, 20, 8),
    ("transfer", 20_000, 100, 60),
    ("statement", 10_000, 200, 150)
]


def generate_lognormal(n, mean, sd):
    variance_log = math.log1p((sd / mean) ** 2)

    mu_log = math.log(mean) - variance_log / 2
    sigma_log = math.sqrt(variance_log)

    return sorted(
        rng.lognormvariate(mu_log, sigma_log)
        for _ in range(n)
    )


def report(name, values):
    n = len(values)

    quantiles = [
        values[math.ceil(p * n) - 1]
        for p in [0.5, 0.95, 0.99, 0.999]
    ]

    violations = sum(x > 200 for x in values)

    print(
        name,
        "count=", n,
        "mean=", statistics.mean(values),
        "quantiles=", quantiles,
        "violations=", violations,
        "violation_rate=", violations / n
    )


combined = []

for name, n, mean, sd in workloads:
    values = generate_lognormal(n, mean, sd)

    report(name, values)
    combined.extend(values)

report("global", sorted(combined))

```

The executed results are reported in Section 16.4.

### **17.8 Laboratory E — Investigating low-volume percentile instability**

The following experiment is provided for local execution.

It repeatedly samples from the same population and calculates p99 using different sample sizes.

```python
import random
import math
import statistics

rng = random.Random(44)

for n in [20, 100, 1000, 10000]:
    estimates = []

    for _ in range(200):
        values = sorted(
            rng.expovariate(1 / 50)
            for _ in range(n)
        )

        estimates.append(
            values[math.ceil(0.99 * n) - 1]
        )

    print(
        "n=", n,
        "mean p99=", statistics.mean(estimates),
        "SD of p99=", statistics.stdev(estimates),
        "min=", min(estimates),
        "max=", max(estimates)
    )
```

The theoretical population p99 is:

\\[ -50\ln(0.01)\approx230.26\text{ ms} \\]

Expected behavior is that estimates become more concentrated as the sample size grows, although small-sample bias and the discrete rank convention affect the results.

This additional experiment has not been executed here.

## **18. Software testing, regression testing and result analysis**

### **18.1 Quantile and histogram correctness properties**

A correct implementation should satisfy:

\\[ \min(X)\leq Q(p)\leq\max(X) \\]

for exact sample quantiles under the conventions used in this lesson.

Quantile monotonicity:

\\[ p_1\leq p_2 \implies Q(p_1)\leq Q(p_2) \\]

Translation equivariance:

\\[ Q\_{X+c}(p)=Q_X(p)+c \\]

Positive scaling equivariance:

\\[ Q\_{aX}(p)=aQ_X(p),\qquad a>0 \\]

Histogram count conservation:

\\[ \sum_i c_i=n \\]

Merge conservation:

\\[ H(A\cup B)=H(A)+H(B) \\]

where the union represents concatenation of observations and the histogram schemas are identical.

### **18.2 Automated regression suite**

Save this file as `test_quantile_lab.py` alongside the implementation from Laboratory A.

```python

import math
import random
import unittest

from quantile_lab import (
    nearest_rank,
    linear_quantile,
    quickselect,
    Histogram
)


class QuantileTests(unittest.TestCase):

    def test_reference_quantiles(self):
        x = [10, 11, 12, 15, 18, 20, 25, 42, 60, 100]

        self.assertEqual(nearest_rank(x, .95), 100)
        self.assertAlmostEqual(linear_quantile(x, .95), 82)

    def test_singleton(self):
        self.assertEqual(nearest_rank([7], .99), 7)
        self.assertEqual(linear_quantile([7], .99), 7)

    def test_empty(self):
        with self.assertRaises(ValueError):
            nearest_rank([], .99)

    def test_duplicate_values(self):
        x = [7] * 1000

        self.assertEqual(quickselect(x, 999), 7)
        self.assertEqual(nearest_rank(x, .99), 7)

    def test_quickselect_against_sort(self):
        rng = random.Random(42)

        for n in [1, 2, 10, 100, 1000]:
            x = [rng.randint(0, 50) for _ in range(n)]
            expected = sorted(x)

            for k in {0, n // 2, n - 1}:
                self.assertEqual(
                    quickselect(x, k),
                    expected[k]
                )

    def test_quantile_monotonicity(self):
        x = [10, 20, 30, 40, 100]

        q = [
            linear_quantile(x, i / 100)
            for i in range(101)
        ]

        self.assertEqual(q, sorted(q))

    def test_translation(self):
        x = [10, 20, 30, 100]

        self.assertAlmostEqual(
            linear_quantile([v + 50 for v in x], .95),
            linear_quantile(x, .95) + 50
        )

    def test_histogram_boundary(self):
        h = Histogram([10, 20, 50])

        for x in [0, 10, 10.1, 20, 50, 51]:
            h.record(x)

        self.assertEqual(h.counts, [2, 2, 1, 1])
        self.assertEqual(sum(h.counts), h.count)

    def test_histogram_merge(self):
        bounds = [10, 20, 50]

        a = Histogram(bounds)
        b = Histogram(bounds)
        expected = Histogram(bounds)

        values = [1, 10, 15, 20, 30, 50, 100]

        for x in values[:3]:
            a.record(x)

        for x in values[3:]:
            b.record(x)

        for x in values:
            expected.record(x)

        a.merge(b)

        self.assertEqual(a.counts, expected.counts)
        self.assertEqual(a.count, expected.count)
        self.assertEqual(a.total, expected.total)

    def test_overflow(self):
        h = Histogram([10, 20])

        h.record(100)

        self.assertTrue(math.isinf(h.quantile(.99)))

    def test_incompatible_merge(self):
        a = Histogram([10, 20])
        b = Histogram([10, 30])

        with self.assertRaises(ValueError):
            a.merge(b)

    def test_invalid_observation(self):
        h = Histogram([10, 20])

        for x in [-1, math.nan, math.inf]:
            with self.assertRaises(ValueError):
                h.record(x)


if __name__ == "__main__":
    unittest.main()

```

Run:

```bash
python -m unittest -v
```

The suite defines 12 regression scenarios. It is supplied for reproducible local validation; I have not executed this exact test suite.

### **18.3 Statistical accuracy has multiple layers**

When an approximate p99 is reported, distinguish three separate error sources.

\\[ \widehat Q\_{\text{sketch}}-Q\_{\text{population}} = \underbrace{ \widehat Q\_{\text{sketch}}-\widehat Q\_{\text{sample}} }\_{\text{Algorithm approximation}} + \underbrace{ \widehat Q\_{\text{sample}}-Q\_{\text{population}} }\_{\text{Sampling uncertainty}} \\]

Measurement bias is an additional concern when the sample itself is not representative.

**True production distribution**

The customer experience we want to characterize.

**Measured sample**

Affected by sampling, instrumentation, censoring and workload selection.

**Exact sample percentile**

Affected by finite sample size and quantile convention.

**Approximate reported percentile**

Additionally affected by histogram or sketch resolution.

A sketch with 1% relative error does not guarantee that its reported p99 is within 1% of the true production population p99.

### **18.4 Experiment verification boundaries**

| Component                                      | Status                           |
| ---------------------------------------------- | -------------------------------- |
| 100,000-observation histogram experiment       | Executed                         |
| 100,000-observation banking mixture experiment | Executed                         |
| Exact nearest-rank reference calculations      | Executed for both experiments    |
| Histogram estimation error analysis            | Calculated from executed results |
| Standalone Python algorithm examples           | Supplied                         |
| Twelve-scenario regression suite               | Supplied, not executed           |
| Low-volume repeated-sampling experiment        | Supplied, not executed           |
| C#/.NET implementations                        | Supplied, not compiled           |
| Prometheus and OpenTelemetry deployment        | Not performed                    |
| Banking capacity and contention calculations   | Analytical models                |

No physical banking infrastructure, database server or production monitoring environment was benchmarked.

## **19. Engineering best practices, anti-patterns and limitations**

### **19.1 Design a complete performance dashboard**

A production banking performance dashboard should combine central tendency, tail latency, traffic volume, errors and resource saturation.

The following dashboard combines actual synthetic latency results with the illustrative resource assumptions from our banking case study.

### **Banking API performance overview**

Illustrative dashboard

Offered traffic

# **2,000 RPS**

Mean latency

# **54.06 ms**

p50 latency

# **23.00 ms**

p95 latency

# **198.84 ms**

p99 latency

# **389.43 ms**

p99.9 latency

# **779.57 ms**

#### **Endpoint latency distribution**

| Endpoint  | p50    | p95    | p99    |
| --------- | ------ | ------ | ------ |
| Balance   | 18.56  | 34.90  | 45.34  |
| Transfer  | 86.10  | 214.09 | 308.90 |
| Statement | 160.13 | 477.52 | 778.71 |

Latency in milliseconds

#### **Modeled resource utilization**

Application CPU

35.0%

Database CPU

36.3%

Connections

24.0%

Storage IOPS

53.3%

Messaging

40.0%

200 ms threshold violations

# **4.939%**

Estimated violations/second

# **98.78**

Latency statistics come from the executed synthetic sample. Traffic and resource utilization are analytical assumptions, not live production telemetry.

A real dashboard should also include failure rate, timeout rate, successful throughput, queue depth, measurement window, observation count and SLO error-budget consumption.

### **19.2 Choose percentiles according to traffic volume**

| Metric  | Engineering application                           |
| ------- | ------------------------------------------------- |
| Mean    | Average demand and aggregate performance          |
| p50     | Typical customer experience                       |
| p75     | Distribution spread around common requests        |
| p90     | Common degraded experience                        |
| p95     | Broad latency reliability                         |
| p99     | Tail latency for high-volume services             |
| p99.9   | Rare performance degradation                      |
| p99.99  | Very rare events at sufficiently high volume      |
| Maximum | Incident investigation, with sample-count context |

Reporting more decimal places in a percentile probability does not create more statistical information.

### **19.3 Prefer direct threshold SLIs for reliability objectives**

Compare these two objectives:

**Percentile objective**

\\[ p99\leq200\text{ ms} \\]

**Good-event objective**

\\[ \frac{\text{Successful requests within 200 ms}} {\text{Eligible requests}} \geq99\\% \\]

Under an appropriate inverse-CDF convention and equivalent observation populations, the latency-only versions of these statements are closely related.

However, the good-event objective explicitly incorporates success and allows direct error-budget accounting.

When the threshold matches a histogram boundary, the good-event count can also be measured without within-bucket interpolation.

### **19.4 Anti-pattern: interpreting p99 as worst-case latency**

If:

\\[ p99=200\text{ ms} \\]

the slowest 1% may take 201 ms, 2 seconds or 30 seconds.

The percentile does not describe the severity of observations beyond its boundary.

Consider two theoretical services:

| Metric          | Service A | Service B |
| --------------- | --------- | --------- |
| 99% of requests | 200 ms    | 200 ms    |
| Remaining 1%    | 300 ms    | 30,000 ms |
| p99             | 200 ms    | 200 ms    |
| p99.9           | 300 ms    | 30,000 ms |
| Mean            | 201 ms    | 498 ms    |

The p99 values are identical, but Service B creates substantially worse customer experiences and potentially much greater resource occupancy.

### **19.5 Anti-pattern: adding service percentiles**

Suppose two sequential services have:

\\[ p99_A=50\text{ ms} \\]

\\[ p99_B=100\text{ ms} \\]

It is not generally valid to conclude:

\\[ p99\_{A+B}=150\text{ ms} \\]

The distribution of the sum depends on the component distributions and their dependence structure.

For independent continuous variables, the sum density is the convolution:

\\[ f\_{A+B}(z)= \int\_{-\infty}^{\infty} f_A(x)f_B(z-x)\\,dx \\]

For correlated components, their joint distribution is required.

This becomes even more important for parallel fan-out, where completion may depend on the maximum rather than the sum. Lesson 018 will investigate this in depth.

### **19.6 Anti-pattern: treating histogram resolution as sampling accuracy**

A histogram with very fine buckets can estimate the sample percentile accurately while still producing an unreliable population estimate.

Conversely, a very large sample can provide an accurate empirical distribution while coarse histogram buckets produce substantial approximation errors.

Both sample sufficiency and representation accuracy must be considered.

### **19.7 Production architecture decision matrix**

| Requirement                                | Suitable starting approach                              |
| ------------------------------------------ | ------------------------------------------------------- |
| Offline exact transaction analysis         | SQL ordered-set percentile functions or sorting         |
| High-throughput benchmark measurements     | HDR Histogram                                           |
| Prometheus-based operational monitoring    | Classic or native histograms                            |
| OpenTelemetry distributed instrumentation  | Explicit or exponential histograms                      |
| Distributed analytics with rank guarantees | KLL                                                     |
| Tail-focused approximate analytics         | t-digest                                                |
| Relative latency-value accuracy            | DDSketch                                                |
| Exact median of a small live dataset       | Two heaps                                               |
| Exploratory distribution visualization     | Histograms, ECDF and KDE                                |
| Financial reliability error budgets        | Direct good-event counters or threshold-aligned buckets |

### **19.8 Recommended engineering workflow**

**1. Define the observation population**

Eligible requests, endpoint, outcome, time window and units.

**2. Establish business thresholds**

Customer-facing latency objectives and timeout boundaries.

**3. Inspect empirical distributions**

ECDF, survival function, workload classes and tail behavior.

**4. Select aggregation structures**

Exact observations, explicit histograms or statistical sketches.

**5. Quantify approximation error**

Bucket resolution, rank error and relative value error.

**6. Validate distributed aggregation**

Compatible schemas, count conservation and reset handling.

**7. Establish latency SLIs and SLOs**

Good-event ratios, error budgets and percentile diagnostics.

**8. Correlate with resource behavior**

CPU, storage, locks, queues and connection pools.

## **20. Summary, further reading and next lesson**

### **20.1 Mathematical reference sheet**

| Concept                        | Formula                                        |
| ------------------------------ | ---------------------------------------------- |
| CDF                            | \\(F(x)=P(X\leq x)\\)                          |
| Empirical CDF                  | \\(\frac1n\sum_i\mathbf1\_{\\{x_i\leq x\\}}\\) |
| Survival function              | \\(1-F(x)\\)                                   |
| Generalized quantile           | \\(\inf\\{x:F(x)\geq p\\}\\)                   |
| Nearest rank                   | \\(k=\lceil np\rceil\\)                        |
| Type 7 position                | \\(h=(n-1)p\\)                                 |
| Interquartile range            | \\(Q_3-Q_1\\)                                  |
| Exponential quantile           | \\(-\ln(1-p)/\lambda\\)                        |
| Normal quantile                | \\(\mu+\sigma\Phi^{-1}(p)\\)                   |
| Lognormal quantile             | \\(e^{\mu+\sigma\Phi^{-1}(p)}\\)               |
| Pareto quantile                | \\(x_m/(1-p)^{1/\alpha}\\)                     |
| Histogram density              | \\(c_i/(nw_i)\\)                               |
| Histogram interpolation        | \\(L+(U-L)(pn-C_L)/(C_U-C_L)\\)                |
| Quantile derivative            | \\(Q'(p)=1/f(Q(p))\\)                          |
| Relative bucket error          | \\((\gamma-1)/(\gamma+1)\\)                    |
| Logarithmic bucket ratio       | \\((1+\alpha)/(1-\alpha)\\)                    |
| Expected tail observations     | \\(n(1-p)\\)                                   |
| Probability of observing tail  | \\(1-p^n\\)                                    |
| Quantile standard error        | \\(\sqrt{p(1-p)/n}/f(Q(p))\\)                  |
| Workload mixture CDF           | \\(\sum_iw_iF_i(x)\\)                          |
| OpenTelemetry exponential base | \\(2^{2^{-\text{scale}}}\\)                    |
| Good-event SLI                 | \\(N\_{\text{good}}/N\_{\text{eligible}}\\)    |
| Error-budget burn rate         | Observed bad fraction / allowed bad fraction   |

### **20.2 Algorithm complexity reference**

| Algorithm             | Recording or computation             | Query                         | Memory                                 |
| --------------------- | ------------------------------------ | ----------------------------- | -------------------------------------- |
| Exact sorting         | \\(O(n\log n)\\)                     | \\(O(1)\\) after sorting      | \\(O(n)\\) retained data               |
| Quickselect           | Expected \\(O(n)\\)                  | Included in selection         | \\(O(1)\\) auxiliary if in-place       |
| Two heaps             | \\(O(\log n)\\) per insert           | \\(O(1)\\) median             | \\(O(n)\\)                             |
| Explicit histogram    | \\(O(\log b)\\) with binary search   | \\(O(b)\\) scan               | \\(O(b)\\)                             |
| Logarithmic histogram | Approximately \\(O(1)\\) mapping     | Depends on bin representation | \\(O(b)\\)                             |
| GK                    | Implementation-dependent updates     | Summary search                | \\(O(\epsilon^{-1}\log(\epsilon n))\\) |
| KLL                   | Amortized compaction                 | Weighted rank search          | Configured accuracy-dependent          |
| t-digest              | Centroid insertion and compression   | Centroid interpolation        | Compression-dependent                  |
| DDSketch              | Logarithmic mapping and count update | Ordered bin scan or search    | Dynamic-range-dependent                |

Here, \\(n\\) is the number of observations and \\(b\\) is the number of represented buckets.

### **20.3 Essential engineering conclusions**

The most important principle from this lesson is:

**Aggregate distributions, not percentiles. Measure customer experience using both latency distributions and successful threshold compliance.**

Averages describe aggregate behavior but conceal tails. Exact percentiles describe sample order statistics, not guaranteed population boundaries. Histograms and sketches make distributed aggregation practical, but introduce representation error. Extreme percentiles require sufficient representative observations. Finally, latency reliability depends on workload composition, resource contention and failure behavior, not merely on average utilization.

### **20.4 Recommended books**

| Book                                                | Author             | Relevant material                                          |
| --------------------------------------------------- | ------------------ | ---------------------------------------------------------- |
| Systems Performance                                 | Brendan Gregg      | Latency distributions, histograms and performance analysis |
| Performance Modeling and Design of Computer Systems | Mor Harchol-Balter | Probability distributions and queueing                     |
| The Art of Computer Systems Performance Analysis    | Raj Jain           | Measurement and experimental design                        |
| All of Statistics                                   | Larry Wasserman    | Empirical distributions and statistical inference          |
| Site Reliability Engineering                        | Google SRE authors | SLIs, SLOs and production monitoring                       |
| The Site Reliability Workbook                       | Google SRE authors | Operational reliability and error budgets                  |

### **20.5 Technical references and research papers**

| Reference                                                                                                                               | Subject                                  |
| --------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------- |
| [Prometheus histogram practices](https://prometheus.io/docs/practices/histograms/?utm_source=chatgpt.com)                               | Histograms, summaries and aggregation    |
| [Prometheus query functions](https://prometheus.io/docs/prometheus/latest/querying/functions/?utm_source=chatgpt.com)                   | `histogram_quantile` and metric queries  |
| [OpenTelemetry metrics data model](https://opentelemetry.io/docs/specs/otel/metrics/data-model/?utm_source=chatgpt.com)                 | Explicit and exponential histograms      |
| [HDR Histogram](https://github.com/HdrHistogram/HdrHistogram?utm_source=chatgpt.com)                                                    | High dynamic range latency measurement   |
| [t-digest](https://github.com/tdunning/t-digest?utm_source=chatgpt.com)                                                                 | Centroid-based quantile approximation    |
| [Apache DataSketches](https://datasketches.apache.org/?utm_source=chatgpt.com)                                                          | KLL and distributed statistical sketches |
| [DDSketch implementation](https://github.com/DataDog/sketches-py?utm_source=chatgpt.com)                                                | Relative-error quantile sketches         |
| [PostgreSQL aggregate functions](https://www.postgresql.org/docs/current/functions-aggregate.html?utm_source=chatgpt.com)               | Ordered-set percentile aggregates        |
| [SQL Server PERCENTILE_CONT](https://learn.microsoft.com/en-us/sql/t-sql/functions/percentile-cont-transact-sql?utm_source=chatgpt.com) | Continuous percentile calculations       |
| [Google SRE — Service Level Objectives](https://sre.google/sre-book/service-level-objectives/?utm_source=chatgpt.com)                   | Reliability measurement                  |

Foundational research includes *Sample Quantiles in Statistical Packages* by Hyndman and Fan, *Space-Efficient Online Computation of Quantile Summaries* by Greenwald and Khanna, *Optimal Quantile Approximation in Streams* by Karnin, Lang and Liberty, and *DDSketch: A Fast and Fully-Mergeable Quantile Sketch with Relative-Error Guarantees* by Masson, Rim and Lee.

The technology references are provided for further investigation; their latest version-specific behavior was not independently checked during this lesson.

### **20.6 Relationship between Lessons 011–018**

011

Time, Units, Data Sizes and Engineering Calculations

Represent engineering quantities.

012

Latency, Response Time, Service Time and Waiting Time

Understand request duration.

013

Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS

Quantify completed work.

014

Concurrency, Parallelism and In-Flight Requests

Quantify simultaneous work.

015

Utilization, Saturation, Capacity and Bottlenecks

Understand resource constraints.

016

Mean, Median, Variance, Standard Deviation and Probability

Characterize variability.

017

**Percentiles, Quantiles, Histograms and Distributions**

Characterize complete latency distributions.

018

**Tail Latency, Fan-Out, Jitter and Latency Amplification**

Understand how distributed architectures amplify delays.

Lesson 017 establishes the mathematical foundation for understanding tail latency in distributed systems. The next lesson moves from individual latency distributions to their composition across networks, databases, microservices and parallel execution paths.

### **20.7 Next lesson prompt**

**Lesson 018 — Tail Latency, Fan-Out, Jitter and Latency Amplification**

Start Lesson 018 — Tail Latency, Fan-Out, Jitter and Latency Amplification.

Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.

Teach me in full technical detail, including tail latency fundamentals, long-tail and heavy-tailed latency distributions, latency amplification, sequential service composition, parallel fan-out and fan-in, critical-path latency, order statistics of minimum and maximum, distribution of sums, convolution, distribution of maximum latency, independent and correlated service latencies, joint probability, conditional probability, tail-at-scale mathematics, probability of at least one slow dependency, stragglers, head-of-line blocking, jitter, network jitter, CPU scheduling jitter, garbage collection pauses, database lock contention, connection-pool contention, storage latency variability, synchronized traffic bursts, queueing amplification, retry amplification, timeout propagation, deadline propagation, hedged requests, tied requests, speculative execution, redundant requests, cancellation, load amplification, tail-tolerant architecture, bulkheads, request prioritization, admission control, latency budgets, distributed tracing, critical-path analysis and production tail-latency diagnostics.

Include detailed mathematical derivations, internal architecture diagrams, sequence diagrams, distribution plots, interactive fan-out and tail-latency calculators, standalone C#/.NET and Python implementations, controlled statistical and discrete-event simulation experiments, enterprise banking scenarios and practical laboratories.

Include a complete enterprise banking distributed latency case study consolidating Lessons 011–017, covering API gateways, account services, payment services, fraud detection, database calls, external payment providers, sequential and parallel dependency calls, correlated resource contention, p95 and p99 latency amplification, hot-account locks, timeout budgets, retry storms, hedged-request trade-offs, resource utilization, capacity constraints and customer-facing latency SLOs.

Distinguish actual execution results from theoretical models and illustrative assumptions.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

Start Lesson 018&#x20;
