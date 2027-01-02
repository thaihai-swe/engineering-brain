# **Lesson 016 — Mean, Median, Variance, Standard Deviation and Probability**

## **1. Lesson context and engineering motivation**

In Lessons 011–015, we established the mathematical foundations of system performance engineering:

| Lesson | Engineering foundation                                 |
| ------ | ------------------------------------------------------ |
| 011    | Time, units, data sizes and engineering calculations   |
| 012    | Latency, response time, service time and waiting time  |
| 013    | Throughput, goodput, bandwidth, RPS, QPS, TPS and IOPS |
| 014    | Concurrency, parallelism and in-flight requests        |
| 015    | Utilization, saturation, capacity and bottlenecks      |
| 016    | Statistics, probability and workload variability       |

Until now, many of our mathematical models have used average values.

For example, consider a banking API with the following performance characteristics:

- Throughput: 2,000 requests/second.
- Average response time: 100 ms.
- Average CPU demand: 4 ms/request.
- Average database connection holding time: 20 ms.
- Database connection pool: 100 connections.
- Application CPU capacity: 16 cores.

Using Little's Law:

\\[ L=\lambda W=2,000\times0.1=200 \\]

Using the utilization law:

\\[ U\_{\text{CPU}}=\frac{2,000\times0.004}{16}=50\\% \\]

These calculations are useful. However, they do not tell us whether individual requests behave consistently, whether traffic arrives in bursts, or whether the system experiences periods of resource saturation.

Consider two banking services with exactly the same average latency.

### **Same mean, different performance characteristics**

Service A — predictable latencyService B — highly variable latencyConceptual distributions illustrating the difference between concentrated and dispersed latency measurements.

Both services could report identical average latency, throughput and utilization, while providing substantially different customer experiences.

**Average-based performance engineering is necessary, but insufficient.**

Statistics and probability allow architects to reason about:

- Workload variability and burstiness.
- Unpredictable request processing times.
- Resource saturation probability.
- Customer-facing latency distributions.
- Database contention and hot accounts.
- Measurement uncertainty.
- Capacity planning under variable demand.
- Whether a performance improvement is statistically credible.

These concepts form the foundation for Lesson 017 on percentiles and distributions, Lesson 018 on tail latency, and Lesson 019 on queueing theory.

## **2. Prerequisites and learning objectives**

### **2.1 Prerequisites**

This lesson builds upon the following mathematical relationships.

| Concept                 | Formula             |
| ----------------------- | ------------------- |
| Throughput              | \\(X=N/T\\)         |
| Response time           | \\(R=S+W_q\\)       |
| Little's Law            | \\(L=\lambda R\\)   |
| Resource utilization    | \\(U=XD\\)          |
| Multicore utilization   | \\(U=XD/m\\)        |
| Resource service demand | \\(D=V S\\)         |
| CPU capacity            | \\(X\_{\max}=m/D\\) |
| Connection occupancy    | \\(L_c=XH\\)        |
| Capacity headroom       | \\(1-X/X\_{\max}\\) |

Where \\(H\\) is connection holding time, \\(V\\) is visits per request, and \\(m\\) is the number of equivalent resource units.

### **2.2 Learning objectives**

By the end of this lesson, you should understand how to characterize performance measurements mathematically, select appropriate probability distributions, quantify uncertainty, implement numerically stable statistical algorithms, aggregate metrics across distributed systems, and apply statistical models to enterprise banking capacity engineering.

The emphasis is on engineering applications rather than statistics as an isolated academic subject.

## **3. Terminology and foundational concepts**

### **3.1 Descriptive versus inferential statistics**

Statistics can be divided into two major disciplines.

**Statistics**

**Descriptive statistics**

Describes observed data.

Mean, median, variance, standard deviation, histograms, correlation

**Inferential statistics**

Draws conclusions about an underlying population or process.

Estimation, confidence intervals, sampling uncertainty, statistical models

Suppose we collect one million banking API response times.

Descriptive statistics answers questions such as what the average observed latency was and how much the observations varied.

Inferential statistics attempts to estimate the underlying performance characteristics and how uncertain those estimates are.

### **3.2 Population and sample**

A population is the complete collection of observations or outcomes relevant to an investigation.

A sample is a subset of observations taken from that population.

For example:

| Statistical concept  | Banking example                                    |
| -------------------- | -------------------------------------------------- |
| Population           | All transactions during a defined operating period |
| Sample               | 10,000 selected transactions                       |
| Observation          | One transaction's processing time                  |
| Population parameter | True mean processing time                          |
| Sample statistic     | Mean of the sampled processing times               |
| Sampling frame       | Transactions accessible through telemetry          |

A population may also represent a theoretical stochastic process generating future transactions, rather than a finite collection of historical records.

### **3.3 Statistical notation**

| Symbol         | Meaning                                                   |
| -------------- | --------------------------------------------------------- |
| \\(N\\)        | Population size                                           |
| \\(n\\)        | Sample size                                               |
| \\(x_i\\)      | Individual observation                                    |
| \\(\mu\\)      | Population mean                                           |
| \\(\bar{x}\\)  | Sample mean                                               |
| \\(\sigma^2\\) | Population variance                                       |
| \\(s^2\\)      | Sample variance                                           |
| \\(\sigma\\)   | Population standard deviation                             |
| \\(s\\)        | Sample standard deviation                                 |
| \\(X\\)        | Random variable                                           |
| \\(E[X]\\)     | Expected value                                            |
| \\(P(A)\\)     | Probability of event A                                    |
| \\(\lambda\\)  | Rate parameter                                            |
| \\(\rho\\)     | Resource utilization or correlation, depending on context |

### **3.4 Random variables**

A random variable is a mathematical function that maps outcomes from a sample space to numerical values.

\\[ X:\Omega\rightarrow\mathbb R \\]

For example, a banking request may complete successfully, fail, or time out.

Define:

\\[ X= \begin{cases} 1 & \text{successful request}\\\ 0 & \text{otherwise} \end{cases} \\]

The outcome is uncertain, but its numerical representation allows us to calculate probabilities and expectations.

### **3.5 Discrete and continuous random variables**

| Discrete variables            | Continuous variables       |
| ----------------------------- | -------------------------- |
| Requests per second           | Request latency            |
| Number of failed transactions | CPU processing time        |
| Number of active connections  | Network transfer duration  |
| Number of retries             | Database lock waiting time |
| Number of queued messages     | Interarrival time          |

Real-world continuous quantities are generally recorded at finite measurement precision. A latency measurement stored as integer microseconds is discrete in representation, even when modeled as continuous.

### **3.6 Measurement scales**

| Scale    | Meaning                    | Engineering example         |
| -------- | -------------------------- | --------------------------- |
| Nominal  | Unordered categories       | HTTP endpoint               |
| Ordinal  | Ordered categories         | Incident severity           |
| Interval | Meaningful differences     | Wall-clock timestamps       |
| Ratio    | Meaningful ratios and zero | Duration, bytes, throughput |

Latency is a ratio-scale measurement. Therefore, saying that 200 ms is twice 100 ms is meaningful.

## **4. Conceptual mental models**

### **4.1 A performance metric is a distribution**

Rather than thinking of latency as a single number, think of it as a collection of outcomes generated by a system.

A useful mental model is to distinguish three properties:

| Property         | Question                            | Metrics                  |
| ---------------- | ----------------------------------- | ------------------------ |
| Central tendency | Where is the distribution centered? | Mean, median, mode       |
| Dispersion       | How variable are observations?      | Variance, SD, MAD, range |
| Shape            | How is probability distributed?     | Skewness, kurtosis, CDF  |

### **4.2 Sources of performance variability**

Even identical API requests may require different amounts of processing time because of cache hits and misses, database execution plans, garbage collection, operating-system scheduling, network congestion, lock contention, retries and background workloads.

We can express response time as a random variable:

\\[ R=D\_{\text{CPU}}+W\_{\text{CPU}}+ D\_{\text{IO}}+W\_{\text{IO}}+ D\_{\text{network}}+W\_{\text{lock}}+\cdots \\]

This additive representation applies to sequential, nonoverlapping components of a request's critical path. Parallel branches require a different model, often involving a maximum rather than a sum.

Every component may have its own distribution and may be correlated with other components.

### **4.3 Deterministic versus stochastic models**

A deterministic model assumes that the same inputs produce the same modeled outcome.

\\[ D=5\text{ ms} \\]

A stochastic model represents uncertainty:

\\[ D\sim\operatorname{Exponential}(\lambda) \\]

Or:

\\[ P(D=2\text{ ms})=0.9 \\]

\\[ P(D=32\text{ ms})=0.1 \\]

The second model captures the fact that most requests are inexpensive while some require substantially more work.

## **5. Mathematical foundations of descriptive statistics**

### **5.1 Arithmetic mean**

For observations \\(x_1,x_2,\ldots,x_n\\):

\\[ \boxed{\bar{x}=\frac{1}{n}\sum\_{i=1}^{n}x_i} \\]

Consider ten API latency observations in milliseconds:

\\[ 10,12,12,14,15,16,18,20,23,60 \\]

The sum is:

\\[ \sum x_i=200 \\]

Therefore:

\\[ \bar{x}=\frac{200}{10}=20\text{ ms} \\]

The arithmetic mean is appropriate for additive quantities such as total CPU demand divided by completed requests.

An important mathematical property is:

\\[ \sum\_{i=1}^{n}(x_i-\bar{x})=0 \\]

The arithmetic mean also minimizes the sum of squared deviations:

\\[ \bar{x}=\arg\min_a\sum\_{i=1}^{n}(x_i-a)^2 \\]

To derive this, define:

\\[ f(a)=\sum\_{i=1}^{n}(x_i-a)^2 \\]

Differentiate:

\\[ f'(a)=-2\sum\_{i=1}^{n}(x_i-a) \\]

Set the derivative to zero:

\\[ \sum x_i-na=0 \\]

\\[ a=\frac{\sum x_i}{n}=\bar{x} \\]

Since \\(f''(a)=2n>0\\), this is a minimum.

### **5.2 Weighted arithmetic mean**

When observations represent different numbers of requests:

\\[ \boxed{ \bar{x}\_w=\frac{\sum\_{i=1}^{k}w_ix_i} {\sum\_{i=1}^{k}w_i} } \\]

Consider three banking API endpoints.

| Endpoint            | Requests | Mean latency |
| ------------------- | -------- | ------------ |
| Balance inquiry     | 8,000    | 10 ms        |
| Fund transfer       | 1,500    | 80 ms        |
| Statement retrieval | 500      | 200 ms       |

Incorrect aggregation:

\\[ \frac{10+80+200}{3}=96.67\text{ ms} \\]

Correct request-weighted aggregation:

\\[ \bar{x}\_w= \frac{8000(10)+1500(80)+500(200)} {10000} \\]

\\[ \boxed{\bar{x}\_w=30\text{ ms}} \\]

Averaging averages without their counts is one of the most common distributed observability errors.

### **5.3 Geometric mean**

For strictly positive observations:

\\[ \boxed{ G=\left(\prod\_{i=1}^{n}x_i\right)^{1/n} } \\]

A numerically preferable representation is:

\\[ G=\exp\left(\frac{1}{n}\sum\_{i=1}^{n}\ln x_i\right) \\]

The geometric mean is useful for multiplicative growth rates and normalized benchmark ratios.

Suppose throughput grows by 20%, decreases by 10%, and then grows by 30%.

The growth factors are:

\\[ 1.2,\quad0.9,\quad1.3 \\]

\\[ G=(1.2\times0.9\times1.3)^{1/3} \approx1.120 \\]

The equivalent compounded growth is approximately 12.0% per period.

### **5.4 Harmonic mean**

For positive observations:

\\[ \boxed{ H=\frac{n}{\sum\_{i=1}^{n}1/x_i} } \\]

The harmonic mean is useful when averaging rates over equal quantities of work.

Suppose a data-processing service processes two equal batches of 1,000 records.

| Batch | Processing rate | Duration |
| ----- | --------------- | -------- |
| A     | 100 records/s   | 10 s     |
| B     | 200 records/s   | 5 s      |

Overall throughput:

\\[ X=\frac{2000}{15}=133.33 \\]

Harmonic mean:

\\[ H=\frac{2}{1/100+1/200}=133.33 \\]

For equal-duration intervals, an arithmetic mean of rates is appropriate instead.

For positive values:

\\[ H\leq G\leq A \\]

Equality holds when all observations are equal.

### **5.5 Median**

Sort the observations:

\\[ x\_{(1)}\leq x\_{(2)}\leq\cdots\leq x\_{(n)} \\]

For odd \\(n\\):

\\[ \operatorname{Median}=x\_{((n+1)/2)} \\]

For even \\(n\\):

\\[ \operatorname{Median}= \frac{x\_{(n/2)}+x\_{(n/2+1)}}{2} \\]

Using our latency dataset:

\\[ 10,12,12,14,15,16,18,20,23,60 \\]

\\[ \operatorname{Median}=\frac{15+16}{2}=15.5 \\]

The median minimizes absolute deviations:

\\[ \operatorname{Median}\in \arg\min_a\sum_i|x_i-a| \\]

Unlike the mean, the median is relatively insensitive to extreme observations.

### **5.6 Mode, minimum, maximum and range**

The mode is the most frequently occurring observation.

For our dataset:

\\[ \operatorname{Mode}=12\text{ ms} \\]

\\[ \min(X)=10,\qquad\max(X)=60 \\]

\\[ \operatorname{Range}=60-10=50\text{ ms} \\]

Continuous distributions are often characterized by the location of their maximum probability density rather than repeated exact values.

### **5.7 Variance**

Variance measures the average squared distance from the mean.

Population variance:

\\[ \boxed{ \sigma^2=\frac{1}{N}\sum\_{i=1}^{N}(x_i-\mu)^2 } \\]

Sample variance:

\\[ \boxed{ s^2=\frac{1}{n-1}\sum\_{i=1}^{n}(x_i-\bar{x})^2 } \\]

For our ten observations:

| Observation | Deviation from 20 | Squared deviation |
| ----------- | ----------------- | ----------------- |
| 10          | -10               | 100               |
| 12          | -8                | 64                |
| 12          | -8                | 64                |
| 14          | -6                | 36                |
| 15          | -5                | 25                |
| 16          | -4                | 16                |
| 18          | -2                | 4                 |
| 20          | 0                 | 0                 |
| 23          | 3                 | 9                 |
| 60          | 40                | 1,600             |
| Total       | 0                 | 1,918             |

Population variance:

\\[ \sigma^2=\frac{1918}{10}=191.8\text{ ms}^2 \\]

Sample variance:

\\[ s^2=\frac{1918}{9}=213.11\text{ ms}^2 \\]

Notice that the single 60 ms observation contributes approximately 83.4% of the total squared deviation.

### **5.8 Bessel's correction**

Why does sample variance divide by \\(n-1\\) rather than \\(n\\)?

Assume independent, identically distributed observations with finite variance \\(\sigma^2\\).

We begin with:

\\[ \sum_i(X_i-\bar X)^2 = \sum_i(X_i-\mu)^2-n(\bar X-\mu)^2 \\]

Taking expectations:

\\[ E\left[\sum_i(X_i-\bar X)^2\right] =n\sigma^2-nE[(\bar X-\mu)^2] \\]

Because:

\\[ \operatorname{Var}(\bar X)=\frac{\sigma^2}{n} \\]

We obtain:

\\[ E\left[\sum_i(X_i-\bar X)^2\right] =(n-1)\sigma^2 \\]

Therefore:

\\[ E[s^2]=\sigma^2 \\]

The \\(n-1\\) denominator corrects the downward bias introduced by estimating the population mean from the same sample.

This does not imply that the sample standard deviation itself is an unbiased estimator of population standard deviation.

### **5.9 Standard deviation**

\\[ \boxed{\sigma=\sqrt{\sigma^2}} \\]

\\[ \boxed{s=\sqrt{s^2}} \\]

For our observations:

\\[ \sigma=\sqrt{191.8}\approx13.85\text{ ms} \\]

\\[ s=\sqrt{213.11}\approx14.60\text{ ms} \\]

Standard deviation restores the original measurement unit.

### **5.10 Coefficient of variation**

The coefficient of variation is a dimensionless measure of relative variability.

\\[ \boxed{CV=\frac{\sigma}{\mu}} \\]

For our dataset:

\\[ CV=\frac{13.85}{20}\approx0.6925 \\]

Or approximately 69.25%.

| Service | Mean latency | SD     | CV   |
| ------- | ------------ | ------ | ---- |
| A       | 10 ms        | 2 ms   | 0.20 |
| B       | 100 ms       | 20 ms  | 0.20 |
| C       | 100 ms       | 100 ms | 1.00 |

A and B have different absolute variability but identical relative variability.

CV is generally appropriate for ratio-scale quantities with a positive mean sufficiently far from zero.

### **5.11 Mean absolute deviation**

\\[ \operatorname{MeanAD} =\frac{1}{n}\sum_i|x_i-\bar{x}| \\]

For our dataset:

\\[ \operatorname{MeanAD}=8.6\text{ ms} \\]

Unlike variance, absolute deviations do not square the influence of large observations.

### **5.12 Median absolute deviation**

Median absolute deviation is a robust dispersion statistic.

\\[ \boxed{ MAD=\operatorname{Median} \left(|x_i-\operatorname{Median}(X)|\right) } \\]

For our dataset:

\\[ MAD=3.5\text{ ms} \\]

For normally distributed data, a consistent large-sample estimate of standard deviation can be obtained using:

\\[ \hat{\sigma}\_{\text{robust}}\approx1.4826MAD \\]

This scaling is specific to the normal-distribution reference model.

### **5.13 Interactive descriptive statistics calculator**

Enter a comma-separated collection of latency measurements. The calculator recomputes the central tendency, dispersion and distribution.

Latency observations (ms)

10, 12, 12, 14, 15, 16, 18, 20, 23, 60

Stable workloadExtreme outlierReset

PopulationSample

Mean

# **20.00 ms**

Median

# **15.50 ms**

Variance

# **191.80 ms²**

Standard deviation

# **13.85 ms**

Mean absolute deviation

# **8.60 ms**

Median absolute deviation

# **3.50 ms**

Range

# **50.00 ms**

Coefficient of variation

# **69.25%**

**Observed latency histogram**

10 observations. Ten equal-width histogram bins.

### **5.14 Skewness**

Skewness describes asymmetry.

Population moment skewness:

\\[ \gamma_1= \frac{E[(X-\mu)^3]}{\sigma^3} \\]

Negative skew

Symmetric

Positive skew

Latency distributions are frequently positively skewed because durations are bounded below by zero but may become very large during contention, retries or resource saturation.

### **5.15 Kurtosis**

Population kurtosis:

\\[ \beta_2= \frac{E[(X-\mu)^4]}{\sigma^4} \\]

Excess kurtosis:

\\[ \gamma_2=\beta_2-3 \\]

A normal distribution has kurtosis 3 and excess kurtosis 0.

Kurtosis is strongly influenced by extreme standardized deviations. It should not be interpreted simply as the height or sharpness of a distribution's peak.

### **5.16 Outliers and robust statistics**

An outlier may represent a measurement defect or a genuine rare event.

A 30-second payment timeout should not automatically be deleted from a latency dataset. It may be precisely the failure that performance engineering needs to investigate.

Common detection approaches include:

| Method          | Rule or principle                                 |
| --------------- | ------------------------------------------------- |
| Z-score         | \\(z=(x-\mu)/\sigma\\)                            |
| IQR             | Outside \\(Q_1-1.5IQR\\) or \\(Q_3+1.5IQR\\)      |
| Robust Z-score  | \\(0.6745(x-\text{median})/MAD\\)                 |
| Trimmed mean    | Remove a defined proportion from each tail        |
| Winsorized mean | Replace extreme observations with boundary values |

These methods identify candidates for investigation, not automatic grounds for deletion.

## **6. Internal architecture and statistical measurement mechanisms**

### **6.1 Where performance observations originate**

A production telemetry pipeline typically consists of instrumentation, local metric aggregation, export, collection, storage, querying and visualization.

### **6.2 Raw observations versus aggregated metrics**

Suppose a service processes 50,000 requests/second.

Each raw latency record occupies 24 bytes before serialization and indexing overhead.

\\[ 50,000\times24=1,200,000\text{ bytes/s} \\]

Daily storage:

\\[ 1,200,000\times86,400 =103.68\text{ GB/day} \\]

This is why production systems frequently aggregate measurements locally rather than storing every observation as an independent metric record.

A statistical accumulator can maintain:

\\[ (n,\mu,M_2,\min,\max) \\]

where:

\\[ M_2=\sum_i(x_i-\mu)^2 \\]

This requires constant memory for basic descriptive statistics.

Exact arbitrary quantiles, however, generally cannot be reconstructed from these five values. Histograms, sketches or raw observations are required.

### **6.3 Measuring duration correctly**

Use monotonic elapsed-time clocks for latency measurement.

In .NET, use `Stopwatch` or `Stopwatch.GetTimestamp()`.

In Python, use `time.perf_counter_ns()`.

Wall-clock timestamps may change due to clock synchronization or administrative adjustment. They are useful for event correlation but should not be the default mechanism for measuring elapsed durations.

### **6.4 Statistical aggregation across instances**

Each API instance can export count, sum and other mergeable statistics.

```plaintext
Instance A ── count, sum, M2 ──┐
                              │
Instance B ── count, sum, M2 ──┼── Aggregator
                              │       │
Instance C ── count, sum, M2 ──┘       ▼
                                Global statistics
```

The aggregator must account for aligned time windows, counter resets, missing observations, sampling probabilities, metric units and workload composition.

A global mean computed from cumulative counters over a window is:

\\[ \bar{x}= \frac{\sum_j\Delta\operatorname{sum}\_j} {\sum_j\Delta\operatorname{count}\_j} \\]

## **7. Probability theory and random-variable foundations**

### **7.1 Sample space and events**

A sample space \\(\Omega\\) contains all possible outcomes of an experiment.

For a transaction:

\\[ \Omega= \\{\text{success},\text{decline},\text{timeout}\\} \\]

An event is a subset of the sample space.

\\[ A=\\{\text{timeout}\\} \\]

\\[ B=\\{\text{decline},\text{timeout}\\} \\]

### **7.2 Probability axioms**

The Kolmogorov axioms establish the mathematical foundation of probability.

Nonnegativity:

\\[ P(A)\geq0 \\]

Normalization:

\\[ P(\Omega)=1 \\]

Countable additivity for mutually exclusive events:

\\[ P\left(\bigcup_i A_i\right)=\sum_iP(A_i) \\]

Derived relationships include:

\\[ P(A^c)=1-P(A) \\]

\\[ P(A\cup B)=P(A)+P(B)-P(A\cap B) \\]

### **7.3 Probability diagrams**

Example: A is a slow request; B is a request experiencing database lock contention.

### **7.4 Conditional probability**

\\[ \boxed{ P(A\mid B)=\frac{P(A\cap B)}{P(B)} } \\]

provided \\(P(B)>0\\).

Suppose:

\\[ P(\text{slow})=0.05 \\]

\\[ P(\text{lock contention})=0.10 \\]

\\[ P(\text{slow}\cap\text{lock contention})=0.04 \\]

Then:

\\[ P(\text{slow}\mid\text{lock contention}) =\frac{0.04}{0.10}=40\\% \\]

This does not by itself prove that contention causes the slow requests. Other factors may influence both events.

### **7.5 Independence**

Two events are independent if:

\\[ \boxed{P(A\cap B)=P(A)P(B)} \\]

Equivalently, when the conditional probability is defined:

\\[ P(A\mid B)=P(A) \\]

Mutually exclusive events with positive probability are not independent.

### **7.6 Law of total probability**

Suppose \\(B_1,\ldots,B_k\\) partition the sample space.

\\[ \boxed{ P(A)=\sum_iP(A\mid B_i)P(B_i) } \\]

Consider database requests with two possible cache outcomes.

\\[ P(\text{slow})=0.9(0.01)+0.1(0.30) \\]

\\[ \boxed{P(\text{slow})=3.9\\%} \\]

### **7.7 Bayes' theorem**

From the definition of conditional probability:

\\[ P(A\cap B)=P(A\mid B)P(B) \\]

and:

\\[ P(A\cap B)=P(B\mid A)P(A) \\]

Equating both expressions:

\\[ \boxed{ P(B\mid A)=\frac{P(A\mid B)P(B)}{P(A)} } \\]

For the previous example:

\\[ P(\text{miss}\mid\text{slow}) =\frac{0.30(0.10)}{0.039} \\]

\\[ \boxed{P(\text{miss}\mid\text{slow})\approx76.92\\%} \\]

Although only 10% of requests experience a cache miss, approximately 77% of slow requests experience one under this model.

### **7.8 Interactive Bayesian diagnostic calculator**

Cache miss probability

10%

Slow request probability given miss

30%

Slow request probability given hit

1%

Overall slow requests

# **3.90%**

Cache miss given slow request

# **76.92%**

Miss among slow requests

Hit among slow requests

Illustrative conditional-probability model, not measured production telemetry.

### **7.9 Expectation**

For a discrete random variable:

\\[ \boxed{E[X]=\sum_xxP(X=x)} \\]

For a continuous random variable:

\\[ \boxed{E[X]=\int\_{-\infty}^{\infty}xf_X(x)\\,dx} \\]

Consider CPU demand:

| Request outcome | Probability | CPU demand |
| --------------- | ----------- | ---------- |
| Cache hit       | 0.9         | 2 ms       |
| Cache miss      | 0.1         | 32 ms      |

\\[ E[D]=0.9(2)+0.1(32)=5\text{ ms} \\]

### **7.10 Linearity of expectation**

\\[ \boxed{E[aX+bY+c]=aE[X]+bE[Y]+c} \\]

Independence is not required.

This is particularly useful for calculating expected total CPU demand across multiple sequential processing stages.

### **7.11 Variance of a random variable**

\\[ \operatorname{Var}(X)=E[(X-E[X])^2] \\]

Expanding:

\\[ \operatorname{Var}(X) =E[X^2]-2E[X]E[X]+E[X]^2 \\]

Therefore:

\\[ \boxed{\operatorname{Var}(X)=E[X^2]-E[X]^2} \\]

For the CPU-demand model:

\\[ E[D^2]=0.9(4)+0.1(1024)=106 \\]

\\[ \operatorname{Var}(D)=106-25=81 \\]

\\[ \sigma_D=9\text{ ms} \\]

\\[ CV_D=\frac{9}{5}=1.8 \\]

Despite having a mean CPU demand of only 5 ms, this workload has substantial service-demand variability.

## **8. Probability distributions and visualization**

### **8.1 Probability mass function**

A PMF describes the probability of each possible discrete value.

\\[ p_X(x)=P(X=x) \\]

\\[ \sum_xp_X(x)=1 \\]

### **8.2 Probability density function**

A PDF describes the density of probability for a continuous random variable.

\\[ P(a\leq X\leq b)=\int_a^bf_X(x)\\,dx \\]

\\[ \int\_{-\infty}^{\infty}f_X(x)\\,dx=1 \\]

For a continuous distribution:

\\[ P(X=x)=0 \\]

The PDF value at a point is a density, not a probability, and can exceed 1.

### **8.3 Cumulative distribution function**

The CDF applies to both discrete and continuous random variables.

\\[ \boxed{F_X(x)=P(X\leq x)} \\]

The survival function is:

\\[ S_X(x)=P(X>x)=1-F_X(x) \\]

For performance engineering:

\\[ F_R(100\text{ ms})=0.98 \\]

means that 98% of requests complete within 100 ms under the modeled distribution.

### **PDF versus CDF**

Exponential response-time distribution with a mean of 50 msThe density decreases as duration increases, while cumulative probability increases toward 1.

### **8.4 Bernoulli distribution**

A Bernoulli random variable represents one binary trial.

\\[ X\sim\operatorname{Bernoulli}(p) \\]

\\[ P(X=1)=p,\qquad P(X=0)=1-p \\]

\\[ E[X]=p \\]

Because \\(X^2=X\\):

\\[ \operatorname{Var}(X)=p-p^2=p(1-p) \\]

Applications include cache hits, successful transactions, failed requests and retry occurrence.

### **8.5 Binomial distribution**

A binomial random variable counts successes across \\(n\\) independent Bernoulli trials with the same success probability.

\\[ X\sim\operatorname{Binomial}(n,p) \\]

\\[ \boxed{ P(X=k)=\binom nkp^k(1-p)^{n-k} } \\]

\\[ \binom nk=\frac{n!}{k!(n-k)!} \\]

Mean and variance:

\\[ E[X]=np \\]

\\[ \operatorname{Var}(X)=np(1-p) \\]

For 1,000 independent transactions with a failure probability of 0.001:

\\[ E[X]=1 \\]

The probability of at least one failure is:

\\[ P(X\geq1)=1-P(X=0) \\]

\\[ =1-(0.999)^{1000} \approx63.23\\% \\]

A small individual failure probability can become a substantial aggregate failure probability.

### **8.6 Poisson distribution**

The Poisson distribution models event counts over a fixed interval under suitable arrival-process assumptions.

\\[ X\sim\operatorname{Poisson}(\theta) \\]

\\[ \boxed{ P(X=k)=e^{-\theta}\frac{\theta^k}{k!} } \\]

\\[ E[X]=\operatorname{Var}(X)=\theta \\]

For a homogeneous Poisson process with arrival rate \\(\lambda\\):

\\[ N(t)\sim\operatorname{Poisson}(\lambda t) \\]

Assumptions include independent increments and a constant arrival intensity.

#### **Derivation from the binomial distribution**

Set:

\\[ p=\frac{\theta}{n} \\]

Then:

\\[ P(X=k)= \frac{n!}{k!(n-k)!} \left(\frac{\theta}{n}\right)^k \left(1-\frac{\theta}{n}\right)^{n-k} \\]

As \\(n\rightarrow\infty\\):

\\[ \frac{n!}{(n-k)!n^k}\rightarrow1 \\]

and:

\\[ \left(1-\frac{\theta}{n}\right)^n \rightarrow e^{-\theta} \\]

Therefore:

\\[ P(X=k)\rightarrow e^{-\theta}\frac{\theta^k}{k!} \\]

### **8.7 Uniform distribution**

For a continuous uniform random variable:

\\[ X\sim U(a,b) \\]

\\[ f_X(x)=\frac{1}{b-a},\quad a\leq x\leq b \\]

\\[ E[X]=\frac{a+b}{2} \\]

\\[ \operatorname{Var}(X)=\frac{(b-a)^2}{12} \\]

Uniform distributions are useful for modeling randomized retry jitter or artificial test workloads.

### **8.8 Exponential distribution**

The exponential distribution commonly models interarrival times in a homogeneous Poisson process.

\\[ X\sim\operatorname{Exponential}(\lambda) \\]

\\[ f_X(x)=\lambda e^{-\lambda x},\quad x\geq0 \\]

\\[ F_X(x)=1-e^{-\lambda x} \\]

\\[ E[X]=\frac{1}{\lambda} \\]

\\[ \operatorname{Var}(X)=\frac{1}{\lambda^2} \\]

\\[ CV=1 \\]

The exponential distribution has the memoryless property:

\\[ P(X>s+t\mid X>s)=P(X>t) \\]

Derivation:

\\[ \frac{e^{-\lambda(s+t)}}{e^{-\lambda s}} =e^{-\lambda t} \\]

This assumption is central to introductory M/M/1 and M/M/c queueing models.

### **8.9 Normal distribution**

\\[ X\sim\mathcal N(\mu,\sigma^2) \\]

\\[ \boxed{ f_X(x)= \frac{1}{\sigma\sqrt{2\pi}} e^{-\frac{(x-\mu)^2}{2\sigma^2}} } \\]

Standardization:

\\[ Z=\frac{X-\mu}{\sigma} \\]

\\[ Z\sim\mathcal N(0,1) \\]

### **Normal distribution and standard deviations**

The 68–95–99.7 rule applies to normal distributions, not arbitrary latency datasets.

### **8.10 Lognormal distribution**

If:

\\[ \ln X\sim\mathcal N(\mu,\sigma^2) \\]

then:

\\[ X\sim\operatorname{Lognormal}(\mu,\sigma^2) \\]

Its PDF is:

\\[ f_X(x)= \frac{1}{x\sigma\sqrt{2\pi}} e^{-\frac{(\ln x-\mu)^2}{2\sigma^2}} \\]

for \\(x>0\\).

Mean:

\\[ E[X]=e^{\mu+\sigma^2/2} \\]

Median:

\\[ \operatorname{Median}(X)=e^\mu \\]

Variance:

\\[ \operatorname{Var}(X)= (e^{\sigma^2}-1)e^{2\mu+\sigma^2} \\]

Lognormal distributions can represent positive, right-skewed durations generated by multiplicative variability.

### **8.11 Heavy-tailed distributions**

A heavy-tailed distribution has a tail that decays more slowly than an exponential tail in the standard probabilistic sense.

A classic example is the Pareto distribution.

\\[ P(X>x)=\left(\frac{x_m}{x}\right)^\alpha \\]

for \\(x\geq x_m\\).

Mean:

\\[ E[X]=\frac{\alpha x_m}{\alpha-1}, \quad\alpha>1 \\]

Variance:

\\[ \operatorname{Var}(X)= \frac{\alpha x_m^2}{(\alpha-1)^2(\alpha-2)} \\]

for \\(\alpha>2\\).

| Shape parameter     | Mathematical property          |
| ------------------- | ------------------------------ |
| \\(0<\alpha\leq1\\) | Infinite theoretical mean      |
| \\(1<\alpha\leq2\\) | Finite mean, infinite variance |
| \\(\alpha>2\\)      | Finite mean and variance       |

Real banking systems usually impose timeouts and resource limits, which truncate observed durations. Nevertheless, heavy-tailed models help explain extreme variability and why convergence of sample statistics may be slow.

### **8.12 Interactive distribution explorer**

DistributionExponential

Mean

50 ms

Latency threshold

100 ms

Density (PDF)Cumulative (CDF)

Completes within threshold

# **86.47%**

Exceeds threshold

# **13.53%**

Standard deviation: 50.00 ms.

### **8.13 Distribution selection summary**

| Distribution | Typical engineering application           | Mean                     | Variance            |
| ------------ | ----------------------------------------- | ------------------------ | ------------------- |
| Bernoulli    | Single failure or success                 | \\(p\\)                  | \\(p(1-p)\\)        |
| Binomial     | Failed requests in fixed trials           | \\(np\\)                 | \\(np(1-p)\\)       |
| Poisson      | Event counts per interval                 | \\(\theta\\)             | \\(\theta\\)        |
| Uniform      | Randomized jitter                         | \\((a+b)/2\\)            | \\((b-a)^2/12\\)    |
| Exponential  | Poisson interarrival times                | \\(1/\lambda\\)          | \\(1/\lambda^2\\)   |
| Normal       | Measurement averages under CLT conditions | \\(\mu\\)                | \\(\sigma^2\\)      |
| Lognormal    | Positive skewed durations                 | \\(e^{\mu+\sigma^2/2}\\) | Parameter-dependent |
| Pareto       | Heavy-tailed workload sizes               | Parameter-dependent      | May be infinite     |

A distribution is a modeling assumption. Its suitability must be checked against measured workload behavior.

## **9. Worked calculations and probability models**

### **9.1 Poisson transaction arrivals**

Assume a payment platform receives an average of 200 transactions per second according to a homogeneous Poisson process.

For a 100 ms observation window:

\\[ \theta=\lambda t=200(0.1)=20 \\]

Therefore:

\\[ N(0.1)\sim\operatorname{Poisson}(20) \\]

Expected transaction count:

\\[ E[N]=20 \\]

Standard deviation:

\\[ \sigma_N=\sqrt{20}=4.472 \\]

Probability of exactly 20 arrivals:

\\[ P(N=20)=e^{-20}\frac{20^{20}}{20!} \approx8.88\\% \\]

Probability of more than 30 arrivals:

\\[ P(N>30)=1-\sum\_{k=0}^{30} e^{-20}\frac{20^k}{k!} \\]

\\[ P(N>30)\approx1.35\\% \\]

Even with a constant underlying arrival intensity, the actual number of arrivals varies.

### **9.2 Interactive Poisson arrival and overload calculator**

Average arrival rate

200 TPS

Observation window

100 ms

Processing budget per window

30 transactions

Expected arrivals

# **20.00**

Standard deviation

# **4.47**

Probability of exceeding budget

# **1.347%**

Expected exceedance windows/hour

# **485.1**

Within budget

Exceeds budget

Arrival-count exceedance is not necessarily a system failure. Queues, unused capacity from adjacent windows and service-time variability affect actual overload behavior.

### **9.3 Interarrival-time calculations**

At 200 TPS:

\\[ T\sim\operatorname{Exponential}(200) \\]

Mean interarrival time:

\\[ E[T]=\frac1{200}=5\text{ ms} \\]

Probability that the next transaction arrives within 1 ms:

\\[ P(T\leq0.001)=1-e^{-200(0.001)} \\]

\\[ =18.13\\% \\]

Probability of an interarrival gap exceeding 10 ms:

\\[ P(T>0.01)=e^{-2}=13.53\\% \\]

An average interarrival time of 5 ms does not mean that transactions arrive regularly every 5 ms.

### **9.4 Hot-account collision probability**

Suppose:

- Total payment arrival rate: 200 TPS.
- Probability that a transaction targets a particular hot account: 5%.
- Exclusive account lock holding time: 20 ms.

Under independent account selection and Poisson arrivals, thinning gives:

\\[ \lambda\_{\text{hot}}=200(0.05)=10\text{ TPS} \\]

The expected number of additional hot-account arrivals during a 20 ms lock-holding interval is:

\\[ \theta=10(0.02)=0.2 \\]

Probability of at least one additional arrival:

\\[ P(N\geq1)=1-e^{-0.2} \\]

\\[ \boxed{P(N\geq1)=18.13\\%} \\]

Probability of at least two additional arrivals:

\\[ P(N\geq2)=1-e^{-0.2}(1+0.2) \\]

\\[ =1.75\\% \\]

This is an arrival-overlap probability during a specified lock interval, not the complete probability that a randomly arriving transaction waits for a lock.

### **9.5 Account-selection skew**

Suppose account \\(i\\) receives a proportion \\(p_i\\) of all transactions.

The probability that two independently selected transactions target the same account is:

\\[ \boxed{P(\text{same account})=\sum\_{i=1}^{m}p_i^2} \\]

For 10,000 equally popular accounts:

\\[ P(\text{same account}) =10000\left(\frac1{10000}\right)^2 =0.0001 \\]

For one account receiving 10% of transactions, with the remaining traffic evenly distributed:

\\[ P(\text{same account}) =0.1^2+\frac{0.9^2}{9999} \\]

\\[ \approx0.010081 \\]

The collision probability becomes approximately 101 times higher.

This explains why aggregate database utilization can remain low while a particular account, row, partition or lock becomes saturated.

## **10. Architectural alternatives, covariance and correlation**

### **10.1 Covariance**

Covariance measures how two variables vary together.

Population covariance:

\\[ \operatorname{Cov}(X,Y) =E[(X-\mu_X)(Y-\mu_Y)] \\]

Sample covariance:

\\[ s\_{XY}= \frac{\sum_i(x_i-\bar{x})(y_i-\bar{y})}{n-1} \\]

Positive covariance means that larger values of one variable tend to accompany larger values of the other.

Negative covariance means that larger values tend to accompany smaller values.

### **10.2 Variance of sums**

Consider:

\\[ Z=X+Y \\]

Then:

\\[ \operatorname{Var}(Z) =E[((X-\mu_X)+(Y-\mu_Y))^2] \\]

Expanding:

\\[ \boxed{ \operatorname{Var}(X+Y)= \operatorname{Var}(X)+ \operatorname{Var}(Y)+ 2\operatorname{Cov}(X,Y) } \\]

More generally:

\\[ \operatorname{Var}\left(\sum_iX_i\right) =\sum_i\operatorname{Var}(X_i) +2\sum\_{i\<j}\operatorname{Cov}(X_i,X_j) \\]

For independent variables, the covariance terms are zero.

### **10.3 Pearson correlation**

Pearson correlation normalizes covariance:

\\[ \boxed{ r=\frac{\operatorname{Cov}(X,Y)} {\sigma_X\sigma_Y} } \\]

Its range is:

\\[ -1\leq r\leq1 \\]

Negative

Weak linear

Positive

Correlation does not establish causation. Zero Pearson correlation does not generally imply independence.

For example, if \\(X\\) is symmetric around zero and \\(Y=X^2\\), the Pearson correlation can be zero despite a deterministic relationship.

### **10.4 Spearman rank correlation**

Spearman correlation computes Pearson correlation over the ranks of observations.

For data without tied ranks:

\\[ \boxed{ r_s=1-\frac{6\sum_i d_i^2}{n(n^2-1)} } \\]

where \\(d_i\\) is the difference between the ranks of paired observations.

With tied observations, assign average ranks and compute Pearson correlation over those ranks.

Spearman correlation is useful for identifying monotonic relationships that are not necessarily linear.

### **10.5 Architectural latency correlation**

Consider two sequential services:

\\[ R=R_A+R_B \\]

Assume:

\\[ E[R_A]=30\text{ ms},\quad \sigma_A=10\text{ ms} \\]

\\[ E[R_B]=50\text{ ms},\quad \sigma_B=20\text{ ms} \\]

Total mean:

\\[ E[R]=80\text{ ms} \\]

Total variance:

\\[ \sigma_R^2=100+400+2r(10)(20) \\]

\\[ =500+400r \\]

### **Effect of correlated service latency**

Correlation between services

0.00

−1

0

+1

Total mean latency

# **80 ms**

Total standard deviation

# **22.36 ms**

Service A

10.0 ms

Service B

20.0 ms

Combined

22.4 ms

Shared databases, network paths, CPU pools and synchronized traffic bursts can introduce positive correlation between service latencies.

### **10.6 Architectural alternatives**

| Architecture              | Statistical implications                                       |
| ------------------------- | -------------------------------------------------------------- |
| Shared resource pool      | Statistical multiplexing, but correlated contention            |
| Dedicated resource pools  | Greater isolation, potentially lower utilization efficiency    |
| Synchronous service chain | Additive latency and covariance                                |
| Parallel fan-out          | Completion depends on slowest required branch                  |
| Asynchronous messaging    | Separates response latency from processing latency             |
| Caching                   | Creates mixed hit/miss service-time distributions              |
| Sharding                  | Reduces some contention but introduces skew and hot partitions |
| Bulkheads                 | Limits the propagation of correlated failures                  |

Architectural choices change not only the mean performance but also the distribution and dependence structure of the workload.

## **11. Performance, scalability and capacity modeling**

### **11.1 Workload variability**

Two important coefficients of variation in performance engineering are:

\\[ C_a=\frac{\sigma_A}{E[A]} \\]

\\[ C_s=\frac{\sigma_S}{E[S]} \\]

where \\(A\\) represents interarrival time and \\(S\\) represents service time.

Their squares are often called squared coefficients of variation:

\\[ C_a^2,\qquad C_s^2 \\]

| Process                          | CV                         |
| -------------------------------- | -------------------------- |
| Perfectly periodic arrivals      | 0                          |
| Exponential interarrival times   | 1                          |
| Deterministic service time       | 0                          |
| Exponential service time         | 1                          |
| Highly variable mixture workload | Can exceed 1 substantially |

### **11.2 Why variability increases queueing delay**

For a stable M/G/1 queue with Poisson arrivals, independent identically distributed service times, a single server and FCFS scheduling, the Pollaczek–Khinchine mean waiting-time formula is:

\\[ \boxed{ E[W_q]=\frac{\lambda E[S^2]}{2(1-\rho)} } \\]

where:

\\[ \rho=\lambda E[S]<1 \\]

Since:

\\[ E[S^2]=\sigma_S^2+E[S]^2 \\]

and:

\\[ \sigma_S^2=C_s^2E[S]^2 \\]

we obtain:

\\[ \boxed{ E[W_q]= \frac{\rho}{1-\rho} \frac{1+C_s^2}{2}E[S] } \\]

This is a fundamental connection between statistics and system performance.

At the same mean service time and utilization, higher service-time variance produces higher mean queueing delay.

### **11.3 Worked comparison**

Assume:

\\[ E[S]=5\text{ ms} \\]

\\[ \lambda=160\text{ requests/s} \\]

\\[ \rho=160(0.005)=0.8 \\]

| Service-time distribution     | CV  | Mean queue wait | Mean response |
| ----------------------------- | --- | --------------- | ------------- |
| Deterministic                 | 0   | 10 ms           | 15 ms         |
| Exponential                   | 1   | 20 ms           | 25 ms         |
| CPU-demand mixture from §7.11 | 1.8 | 42.4 ms         | 47.4 ms       |
| Highly variable               | 3   | 100 ms          | 105 ms        |

All four systems have identical mean service demand and utilization.

Their predicted mean response times differ by a factor of seven.

### **11.4 Kingman's approximation**

For a stable G/G/1 queue, Kingman's approximation incorporates both arrival and service-time variability:

\\[ \boxed{ E[W_q]\approx \frac{\rho}{1-\rho} \frac{C_a^2+C_s^2}{2}E[S] } \\]

This is an approximation, particularly motivated by heavy-traffic behavior. It is not an exact general-purpose formula for multicore servers or correlated workloads.

### **11.5 Interactive variability and queueing calculator**

Resource utilization

80%

Mean service time

5 ms

Interarrival-time CV

1.0

Service-time CV

1.8

Mean queue wait

# **42.40 ms**

Mean response time

# **47.40 ms**

Arrival rate

## **160.0 RPS**

Mean in-flight requests

## **7.58**

M/D/1

M/M/1

Selected G/G/1

Kingman approximation. Curves exceeding the displayed vertical scale are clipped.

### **11.6 Arrival-count dispersion**

For a homogeneous Poisson process:

\\[ \operatorname{Var}(N)=E[N] \\]

Define the index of dispersion for counts:

\\[ IDC=\frac{\operatorname{Var}(N)}{E[N]} \\]

| IDC             | Interpretation                                            |
| --------------- | --------------------------------------------------------- |
| Approximately 1 | Consistent with Poisson count dispersion                  |
| Greater than 1  | Overdispersion; possible burstiness or changing intensity |
| Less than 1     | Underdispersion; more regular arrivals                    |

An IDC near 1 does not establish that the entire arrival process is Poisson.

### **11.7 Mixed workloads and total variance**

For a workload class \\(C\\):

\\[ E[X]=E[E[X\mid C]] \\]

The law of total variance is:

\\[ \boxed{ \operatorname{Var}(X)= E[\operatorname{Var}(X\mid C)] +\operatorname{Var}(E[X\mid C]) } \\]

The first term represents variability within workload classes.

The second term represents variability between workload classes.

This distinction is essential when aggregating metrics for balance inquiries, payments, statement queries and batch processing.

## **12. Statistical correctness, consistency and invariants**

### **12.1 Law of large numbers**

For independent identically distributed random variables with finite absolute expectation:

\\[ \bar X_n=\frac1n\sum\_{i=1}^{n}X_i \\]

The strong law of large numbers states:

\\[ \bar X_n\xrightarrow{\text{a.s.}}\mu \\]

The sample mean converges almost surely to the population mean as the sample size increases.

The law does not guarantee that every additional observation makes the sample mean closer to the true mean.

It also does not guarantee convergence to a single fixed mean when the workload process itself changes over time.

### **12.2 Central limit theorem**

Under the classical IID finite-variance assumptions:

\\[ \boxed{ \frac{\bar X_n-\mu}{\sigma/\sqrt n} \xrightarrow{d}\mathcal N(0,1) } \\]

Equivalently, for sufficiently large samples:

\\[ \bar X_n\approx \mathcal N\left(\mu,\frac{\sigma^2}{n}\right) \\]

The original observations do not need to follow a normal distribution.

### **Central limit theorem**

Conceptual sampling distributions for exponentially distributed observations with mean 5 ms.

**n = 1**

SE: 5.00

**n = 5**

SE: 2.24

**n = 30**

SE: 0.91

**n = 100**

SE: 0.50

Curves are individually normalized to their peak height to show shape and concentration. They are not plotted on a common density scale.

### **12.3 Sampling error and standard error**

Sampling error is the difference between a sample estimate and its underlying population parameter.

For the sample mean:

\\[ \text{Sampling error}=\bar X-\mu \\]

The standard error describes the standard deviation of the sampling distribution:

\\[ \boxed{ SE(\bar X)=\frac{\sigma}{\sqrt n} } \\]

When population standard deviation is unknown:

\\[ \widehat{SE}=\frac{s}{\sqrt n} \\]

Standard deviation describes variability between observations. Standard error describes uncertainty in an estimated mean.

### **12.4 Confidence intervals**

When population variance is known and normal-model or suitable large-sample conditions hold:

\\[ CI\_{1-\alpha} =\bar x\pm z\_{1-\alpha/2}\frac{\sigma}{\sqrt n} \\]

For unknown variance, the classical Student's t interval is:

\\[ \boxed{ CI\_{1-\alpha} =\bar x\pm t\_{n-1,1-\alpha/2}\frac{s}{\sqrt n} } \\]

The t interval is exact under IID normal sampling and often approximate for sufficiently large nonnormal samples.

Example:

\\[ n=100,\quad\bar x=80\text{ ms},\quad s=30\text{ ms} \\]

\\[ SE=\frac{30}{10}=3\text{ ms} \\]

Using \\(t\_{99,0.975}\approx1.984\\):

\\[ CI=80\pm1.984(3) \\]

\\[ \boxed{CI=[74.05,85.95]\text{ ms}} \\]

A 95% frequentist confidence interval refers to the long-run coverage of the interval-construction procedure. It does not mean that 95% of individual request latencies fall within this interval.

### **12.5 Sample-size planning**

For an approximate desired confidence-interval margin of error \\(e\\):

\\[ e=z\frac{\sigma}{\sqrt n} \\]

Rearranging:

\\[ \boxed{ n\geq\left(\frac{z\sigma}{e}\right)^2 } \\]

To estimate mean latency within ±1 ms at 95% confidence, assuming a standard deviation of 30 ms:

\\[ n\geq\left(\frac{1.96(30)}1\right)^2 \\]

\\[ n\geq3458 \\]

Halving the margin of error requires approximately four times as many independent observations.

### **12.6 Interactive confidence-interval calculator**

Sample mean

80 ms

Sample standard deviation

30 ms

Independent observations

100

90%95%99%

Approximate confidence interval for the population mean

# **74.12 – 85.88 ms**

Standard error

## **3.000 ms**

Margin of error

## **±5.880 ms**

Uses a large-sample normal approximation with independent observations. It is not a prediction interval for individual requests.

### **12.7 Autocorrelation and effective sample size**

Production performance measurements are frequently correlated over time.

A database stall may affect thousands of consecutive requests. Those requests do not provide the same amount of independent information as thousands of isolated experiments.

For a stationary series, an approximate effective sample size is:

\\[ n\_{\text{eff}}\approx \frac{n}{1+2\sum\_{k=1}^{\infty}\rho_k} \\]

where \\(\rho_k\\) represents lag-\\(k\\) autocorrelation, assuming the relevant sum converges.

For a stationary AR(1) model:

\\[ n\_{\text{eff}}\approx n\frac{1-r}{1+r} \\]

If \\(n=10,000\\) and \\(r=0.9\\):

\\[ n\_{\text{eff}}\approx526 \\]

Treating all 10,000 observations as independent would substantially underestimate uncertainty.

### **12.8 Statistical invariants**

A correctly implemented statistical accumulator should preserve these properties:

| Invariant            | Requirement                                                          |
| -------------------- | -------------------------------------------------------------------- |
| Count                | Nonnegative integer                                                  |
| Variance             | Nonnegative, apart from tiny floating-point errors                   |
| Mean                 | Between minimum and maximum                                          |
| Empty sample         | Mean and variance undefined                                          |
| Singleton population | Variance equals zero                                                 |
| Singleton sample     | Sample variance undefined                                            |
| Constant dataset     | Variance equals zero                                                 |
| Merge                | Counts and sufficient statistics preserved                           |
| Translation          | Adding a constant does not change variance                           |
| Scaling              | Multiplying observations by \\(a\\) multiplies variance by \\(a^2\\) |

## **13. Failure scenarios, measurement reliability and statistical pitfalls**

### **13.1 Simpson's paradox**

Simpson's paradox occurs when a trend observed within individual groups reverses after aggregation because the group weights change.

Consider two releases of a banking API.

| Endpoint        | Release A latency | A requests | Release B latency | B requests |
| --------------- | ----------------- | ---------- | ----------------- | ---------- |
| Balance inquiry | 10 ms             | 900        | 8 ms              | 100        |
| Fund transfer   | 100 ms            | 100        | 90 ms             | 900        |

Release B improves both endpoints individually.

However:

\\[ \bar R_A=\frac{900(10)+100(100)}{1000}=19 \\]

\\[ \bar R_B=\frac{100(8)+900(90)}{1000}=81.8 \\]

### **Simpson's paradox in API performance**

**Balance inquiry**

A

10 ms

B

8 ms

**Fund transfer**

A

100 ms

B

90 ms

**Global average**

A

19 ms

B

81.8 ms

Both endpoints improved, but the workload shifted toward the slower endpoint.

To compare releases fairly, use a common reference workload mix.

Using Release A's workload composition:

\\[ R\_{B,\text{standardized}}=0.9(8)+0.1(90)=16.2 \\]

Improvement:

\\[ \frac{19-16.2}{19}=14.74\\% \\]

### **13.2 Survivorship bias**

Suppose 1,000 payment requests are attempted:

- 990 complete in 20 ms.
- 10 time out after 5,000 ms.

Reporting successful requests only produces:

\\[ \bar R\_{\text{success}}=20\text{ ms} \\]

Including client-observed timeout durations:

\\[ \bar R\_{\text{all}}= \frac{990(20)+10(5000)}{1000} \\]

\\[ =69.8\text{ ms} \\]

The success-only mean hides the timeout experience.

A production dashboard should report success latency, overall attempt latency, timeout rate and failure rate separately.

### **13.3 Censoring**

A request terminated by a 5-second timeout does not establish that its natural server completion time was exactly 5 seconds.

If it would otherwise have continued, its underlying completion time is right-censored.

Treating all censored observations as completed requests at the timeout boundary can bias service-time distribution estimates.

### **13.4 Coordinated omission**

A closed-loop load generator may send its next request only after the previous request completes.

During a server stall, it sends fewer requests, omitting observations that would have occurred under an independent arrival schedule.

```plaintext
Intended arrivals:
  |  |  |  |  |  |  |  |  |  |

Closed-loop arrivals during stall:
  |  |  |-------------------|

Observed workload becomes artificially lighter.
```

This can underestimate queueing and latency during overload.

Lesson 020 will examine coordinated omission and benchmark design in greater detail.

### **13.5 Other statistical failure modes**

| Failure mode                    | Consequence                           | Mitigation                                      |
| ------------------------------- | ------------------------------------- | ----------------------------------------------- |
| Averaging instance averages     | Incorrect global mean                 | Merge sums and counts                           |
| Missing failed requests         | Optimistic performance                | Track all outcomes                              |
| Sampling only slow traces       | Biased population estimate            | Separate diagnostic and representative sampling |
| Mixing seconds and milliseconds | 1,000× measurement error              | Enforce metric units                            |
| Counter resets                  | Incorrect rates                       | Reset-aware aggregation                         |
| Correlated observations         | Narrow confidence intervals           | Block sampling or independent runs              |
| Nonstationary workload          | Misleading historical estimates       | Segment by workload regime                      |
| Removing genuine outliers       | Hidden production incidents           | Preserve and classify extremes                  |
| Assuming normal latency         | Incorrect tail estimates              | Inspect empirical distribution                  |
| High-cardinality metric labels  | Excess telemetry resource consumption | Use bounded dimensions                          |

## **14. Technology comparison and numerical stability**

### **14.1 Naive variance algorithm**

The mathematical identity:

\\[ \operatorname{Var}(X)=E[X^2]-E[X]^2 \\]

suggests this implementation:

```python
variance = sum(x * x for x in data) / n - mean * mean
```

Although algebraically correct, it can be numerically unstable.

Consider:

\\[ 10^{12}+1,\quad10^{12}+2,\quad10^{12}+3 \\]

The true population variance is:

\\[ \frac23 \\]

Both \\(E[X^2]\\) and \\(E[X]^2\\) are approximately \\(10^{24}\\).

Subtracting two nearly equal floating-point numbers may destroy the precision required to represent their small difference.

This is catastrophic cancellation.

### **14.2 Two-pass variance**

A more stable approach computes the mean first and squared deviations second.

```python
mean = math.fsum(data) / len(data)
variance = math.fsum(
    (x - mean) ** 2 for x in data
) / len(data)
```

Advantages:

- Straightforward implementation.
- Generally much more stable than the raw-moment subtraction formula.
- Useful when the entire dataset is available.

Disadvantages:

- Requires two passes.
- May require retaining observations.
- Cannot directly merge independent accumulators without additional mathematics.

### **14.3 Welford's online variance algorithm**

Welford's algorithm maintains three primary values:

\\[ n,\quad\mu_n,\quad M\_{2,n} \\]

where:

\\[ M\_{2,n}=\sum\_{i=1}^{n}(x_i-\mu_n)^2 \\]

For a new observation \\(x\\):

\\[ n'=n+1 \\]

\\[ \delta=x-\mu_n \\]

\\[ \mu\_{n'}=\mu_n+\frac{\delta}{n'} \\]

\\[ \delta_2=x-\mu\_{n'} \\]

\\[ \boxed{ M\_{2,n'}=M\_{2,n}+\delta\delta_2 } \\]

Population variance:

\\[ \sigma^2=\frac{M_2}{n} \\]

Sample variance:

\\[ s^2=\frac{M_2}{n-1} \\]

### **14.4 Mathematical derivation**

Let the previous mean be \\(\mu_n\\), and define:

\\[ d=\mu\_{n+1}-\mu_n=\frac{x-\mu_n}{n+1} \\]

For the existing observations:

\\[ \sum\_{i=1}^{n}(x_i-\mu\_{n+1})^2 = \sum\_{i=1}^{n}(x_i-\mu_n-d)^2 \\]

Expanding and using:

\\[ \sum\_{i=1}^{n}(x_i-\mu_n)=0 \\]

gives:

\\[ M\_{2,n}+nd^2 \\]

Including the new observation:

\\[ M\_{2,n+1} =M\_{2,n}+nd^2+(x-\mu\_{n+1})^2 \\]

Substituting \\(d=\delta/(n+1)\\):

\\[ M\_{2,n+1} =M\_{2,n}+\frac{n}{n+1}\delta^2 \\]

Since:

\\[ \delta_2=\frac{n}{n+1}\delta \\]

we obtain:

\\[ M\_{2,n+1}=M\_{2,n}+\delta\delta_2 \\]

### **14.5 Distributed statistical aggregation**

Suppose two instances maintain independent statistical accumulators:

\\[ A=(n_A,\mu_A,M\_{2,A}) \\]

\\[ B=(n_B,\mu_B,M\_{2,B}) \\]

Define:

\\[ n=n_A+n_B \\]

\\[ \delta=\mu_B-\mu_A \\]

The merged mean is:

\\[ \boxed{ \mu=\mu_A+\delta\frac{n_B}{n} } \\]

The merged squared-deviation accumulator is:

\\[ \boxed{ M_2=M\_{2,A}+M\_{2,B} +\delta^2\frac{n_An_B}{n} } \\]

The last term accounts for differences between the group means.

Each instance has a population variance of 4 ms². Averaging those variances would produce 4 ms², whereas the correct global variance is 104 ms².

### **14.6 Statistical implementation comparison**

| Algorithm               | Time             | Additional memory        | Mergeable               | Numerical behavior         |
| ----------------------- | ---------------- | ------------------------ | ----------------------- | -------------------------- |
| Raw-moment subtraction  | \\(O(n)\\)       | \\(O(1)\\)               | Yes                     | Vulnerable to cancellation |
| Two-pass variance       | \\(O(n)\\)       | \\(O(1)\\) if rereadable | Not directly            | Generally stable           |
| Welford                 | \\(O(n)\\)       | \\(O(1)\\)               | Yes, with merge formula | Generally stable           |
| Exact median by sorting | \\(O(n\log n)\\) | Implementation-dependent | Not from medians alone  | Exact ordering             |
| Histogram               | \\(O(n)\\)       | \\(O(b)\\)               | Yes, aligned bins       | Approximate distribution   |

### **14.7 Production technology investigation**

| Technology                        | Relevant capability                                        |
| --------------------------------- | ---------------------------------------------------------- |
| .NET `System.Diagnostics.Metrics` | Instrument measurements, counters and histograms           |
| OpenTelemetry                     | Standardized metric collection and export                  |
| Prometheus                        | Counter-based rates and histogram aggregation              |
| SQL Server                        | `AVG`, `VAR`, `VARP`, `STDEV`, `STDEVP`                    |
| PostgreSQL                        | `avg`, `var_samp`, `var_pop`, `corr`, covariance functions |
| Python `statistics`               | Mean, variance, standard deviation, correlation            |
| NumPy                             | Vectorized statistical computation                         |
| Apache Spark                      | Distributed statistical aggregation                        |
| Databricks                        | Large-scale workload and telemetry analysis                |

Check population versus sample semantics explicitly when comparing results across technologies.

## **15. Standalone C#/.NET implementation**

### **15.1 Mergeable online statistics accumulator**

The following standalone implementation supports streaming measurements, population variance, sample variance and distributed aggregation.

Create a console application:

```bash
dotnet new console -n StatisticsLab
cd StatisticsLab
```

Replace `Program.cs` with:

```csharp
using System;
using System.Linq;

var latency = new double[]
{
    10, 12, 12, 14, 15,
    16, 18, 20, 23, 60
};

var all = new OnlineStatistics();

foreach (double value in latency)
{
    all.Add(value);
}

Console.WriteLine($"Count: {all.Count}");
Console.WriteLine($"Mean: {all.Mean:F4}");
Console.WriteLine(
    $"Population variance: {all.PopulationVariance:F4}");
Console.WriteLine(
    $"Sample variance: {all.SampleVariance:F4}");
Console.WriteLine(
    $"Population SD: {all.PopulationStdDev:F4}");

var left = new OnlineStatistics();
var right = new OnlineStatistics();

foreach (var value in latency.Take(5))
    left.Add(value);

foreach (var value in latency.Skip(5))
    right.Add(value);

left.Merge(right);

AssertNear(left.Mean, all.Mean);
AssertNear(
    left.PopulationVariance,
    all.PopulationVariance);

var large = new OnlineStatistics();

foreach (double value in new[]
{
    1e12 + 1,
    1e12 + 2,
    1e12 + 3
})
{
    large.Add(value);
}

AssertNear(
    large.PopulationVariance,
    2.0 / 3.0);

Console.WriteLine("All assertions passed.");

static void AssertNear(
    double actual,
    double expected,
    double tolerance = 1e-9)
{
    if (!double.IsFinite(actual) ||
        Math.Abs(actual - expected) > tolerance)
    {
        throw new Exception(
            $"Expected {expected}, actual {actual}");
    }
}

public sealed class OnlineStatistics
{
    private double _mean;
    private double _m2;

    public long Count { get; private set; }

    public double Mean =>
        Count == 0 ? double.NaN : _mean;

    public double Min { get; private set; }
        = double.PositiveInfinity;

    public double Max { get; private set; }
        = double.NegativeInfinity;

    public double PopulationVariance =>
        Count == 0
            ? double.NaN
            : Math.Max(0, _m2 / Count);

    public double SampleVariance =>
        Count < 2
            ? double.NaN
            : Math.Max(0, _m2 / (Count - 1));

    public double PopulationStdDev =>
        Math.Sqrt(PopulationVariance);

    public double SampleStdDev =>
        Math.Sqrt(SampleVariance);

    public void Add(double x)
    {
        if (!double.IsFinite(x))
            throw new ArgumentException(
                "Observation must be finite.");

        Count = checked(Count + 1);

        double delta = x - _mean;

        _mean += delta / Count;

        double delta2 = x - _mean;

        _m2 += delta * delta2;

        Min = Math.Min(Min, x);
        Max = Math.Max(Max, x);
    }

    public void Merge(OnlineStatistics other)
    {
        if (ReferenceEquals(this, other))
            throw new ArgumentException(
                "Cannot merge accumulator with itself.");

        if (other.Count == 0)
            return;

        if (Count == 0)
        {
            Count = other.Count;
            _mean = other._mean;
            _m2 = other._m2;
            Min = other.Min;
            Max = other.Max;
            return;
        }

        long total = checked(Count + other.Count);

        double delta = other._mean - _mean;

        _m2 += other._m2 +
            delta * delta *
            ((double)Count / total) *
            other.Count;

        _mean += delta *
            ((double)other.Count / total);

        Count = total;

        Min = Math.Min(Min, other.Min);
        Max = Math.Max(Max, other.Max);
    }
}
```

Run:

```bash
dotnet run -c Release
```

Expected output:

```plaintext
Count: 10
Mean: 20.0000
Population variance: 191.8000
Sample variance: 213.1111
Population SD: 13.8492
All assertions passed.
```

This accumulator is not thread-safe. For high-throughput applications, use thread-local or partition-local accumulators and merge consistent snapshots.

It also assumes observations and accumulated moments remain within the representable floating-point range.

### **15.2 C# probability and distribution simulation**

A separate console application can generate synthetic service times and Poisson arrival counts.

```csharp
using System;
using System.Linq;

var random = new Random(42);

const int count = 100_000;

double[] exponential = Enumerable
    .Range(0, count)
    .Select(_ => Exponential(random, 5.0))
    .ToArray();

double[] mixture = Enumerable
    .Range(0, count)
    .Select(_ =>
        random.NextDouble() < 0.1
            ? 32.0
            : 2.0)
    .ToArray();

Describe("Exponential", exponential);
Describe("Mixture", mixture);

int[] arrivals = Enumerable
    .Range(0, 10_000)
    .Select(_ => Poisson(random, 20))
    .ToArray();

Describe(
    "Poisson arrivals",
    arrivals.Select(x => (double)x).ToArray());

static double Exponential(
    Random random,
    double mean)
{
    double u = 1.0 - random.NextDouble();

    return -mean * Math.Log(u);
}

static int Poisson(Random random, double lambda)
{
    // Knuth's algorithm:
    // suitable here for moderate lambda.

    double limit = Math.Exp(-lambda);
    double product = 1.0;
    int k = 0;

    do
    {
        k++;
        product *= random.NextDouble();
    }
    while (product > limit);

    return k - 1;
}

static void Describe(string name, double[] values)
{
    double mean = values.Average();

    double variance = values
        .Select(x => (x - mean) * (x - mean))
        .Average();

    double sd = Math.Sqrt(variance);

    Console.WriteLine(
        $"{name,-20} " +
        $"Mean={mean:F4}, " +
        $"SD={sd:F4}, " +
        $"CV={sd / mean:F4}");
}
```

Knuth's Poisson algorithm has expected computational cost proportional to its rate parameter. It is appropriate for this moderate-rate laboratory but is not the preferred generator for very large Poisson parameters.

### **15.3 Production ASP.NET Core instrumentation**

Use histograms to capture request-duration observations instead of exporting a separate metric series for every request.

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

public static class BankingMetrics
{
    private static readonly Meter Meter =
        new("Banking.Api");

    public static readonly Histogram<double>
        RequestDuration =
            Meter.CreateHistogram<double>(
                "banking.request.duration",
                unit: "s");

    public static readonly Counter<long>
        Requests =
            Meter.CreateCounter<long>(
                "banking.requests");
}
```

Example middleware:

```csharp
app.Use(async (context, next) =>
{
    long start = Stopwatch.GetTimestamp();

    string outcome = "completed";

    try
    {
        await next(context);
    }
    catch
    {
        outcome = "exception";
        throw;
    }
    finally
    {
        double seconds =
            Stopwatch.GetElapsedTime(start)
                .TotalSeconds;

        BankingMetrics.RequestDuration.Record(
            seconds,
            new KeyValuePair<string, object?>(
                "outcome", outcome));

        BankingMetrics.Requests.Add(
            1,
            new KeyValuePair<string, object?>(
                "outcome", outcome));
    }
});
```

A complete production implementation should additionally distinguish HTTP failure responses, cancellations and timeouts, use bounded route labels, and configure an OpenTelemetry exporter.

**Execution status:** The C# implementations are supplied as standalone runnable examples. The available execution environment does not contain the .NET SDK, so their compilation and runtime assertions have not been verified here.

## **16. Enterprise banking statistical performance case study**

We will consolidate the engineering foundations from Lessons 011–015 into a statistical capacity model.

All workload parameters in this case study are illustrative engineering assumptions, not measurements from an actual bank.

### **16.1 Banking architecture**

### **16.2 Workload specification**

| Workload class      | Traffic share | RPS   | Mean latency | Latency SD   |
| ------------------- | ------------- | ----- | ------------ | ------------ |
| Balance inquiry     | 70%           | 1,400 | 20 ms        | 8 ms         |
| Fund transfer       | 20%           | 400   | 100 ms       | 60 ms        |
| Statement retrieval | 10%           | 200   | 200 ms       | 150 ms       |
| Total               | 100%          | 2,000 | To calculate | To calculate |

Resource demands:

| Resource              | Balance | Transfer | Statement |
| --------------------- | ------- | -------- | --------- |
| Application CPU       | 2 ms    | 8 ms     | 12 ms     |
| Application CPU SD    | 1 ms    | 6 ms     | 10 ms     |
| DB connection holding | 8 ms    | 40 ms    | 80 ms     |
| Connection holding SD | 4 ms    | 30 ms    | 60 ms     |
| Database CPU          | 1 ms    | 6 ms     | 10 ms     |
| Physical storage I/O  | 1       | 5        | 15        |
| Transaction log       | 0       | 8 KiB    | 0         |
| Durable events        | 0       | 2        | 0         |

Physical I/O counts are assumed after caching effects. They are not logical database page accesses.

### **16.3 Workload-weighted latency**

\\[ E[R]=0.7(20)+0.2(100)+0.1(200) \\]

\\[ \boxed{E[R]=54\text{ ms}} \\]

Using the law of total variance:

\\[ \operatorname{Var}(R)= \sum_i p_i(\sigma_i^2+\mu_i^2)-\mu^2 \\]

Within-class variance:

\\[ 0.7(8^2)+0.2(60^2)+0.1(150^2) \\]

\\[ =3014.8 \\]

Between-class variance:

\\[ 0.7(20-54)^2+ 0.2(100-54)^2+ 0.1(200-54)^2 \\]

\\[ =3444 \\]

Total variance:

\\[ \boxed{\sigma_R^2=6458.8\text{ ms}^2} \\]

\\[ \boxed{\sigma_R\approx80.37\text{ ms}} \\]

\\[ CV_R=\frac{80.37}{54}\approx1.49 \\]

The global latency distribution is highly variable.

### **Sources of total latency variance**

46.7%

53.3%

Within-class variability

3,014.8 ms²

Between-class variability

3,444 ms²

More than half of the global variance comes from differences between request types.

### **16.4 Request latency samples**

Consider a small illustrative set of 20 fund-transfer response times:

```plaintext
42, 48, 51, 55, 58,
60, 62, 65, 68, 70,
75, 80, 85, 90, 95,
110, 125, 160, 240, 480
```

04812160–4950–99100–149150–199200–249250–299300–349350–399400–449450–499

Illustrative transfer latency histogram, in milliseconds.

The long-running transactions are important because they may hold database connections, locks or memory much longer than typical transactions.

This small sample should not be treated as representative evidence for the assumed population parameters.

### **16.5 In-flight API concurrency**

Using Little's Law:

\\[ L=\lambda E[R] \\]

\\[ L=2000(0.054)=108 \\]

Per workload class:

| Workload  | Arrival rate | Mean latency | Mean in-flight requests |
| --------- | ------------ | ------------ | ----------------------- |
| Balance   | 1,400        | 20 ms        | 28                      |
| Transfer  | 400          | 100 ms       | 40                      |
| Statement | 200          | 200 ms       | 40                      |
| Total     | 2,000        | 54 ms        | 108                     |

Statement retrieval accounts for only 10% of arrivals but approximately 37% of mean in-flight requests.

This demonstrates why traffic share and resource occupancy share are different.

### **16.6 Application CPU demand**

Mean CPU demand:

\\[ E[D]=0.7(2)+0.2(8)+0.1(12) \\]

\\[ \boxed{E[D]=4.2\text{ ms/request}} \\]

CPU-demand second moment:

\\[ E[D^2]= 0.7(1^2+2^2)+ 0.2(6^2+8^2)+ 0.1(10^2+12^2) \\]

\\[ =47.9 \\]

Variance:

\\[ \sigma_D^2=47.9-4.2^2=30.26 \\]

\\[ \sigma_D\approx5.50\text{ ms} \\]

\\[ CV_D\approx1.31 \\]

Total average CPU requirement:

\\[ C\_{\text{CPU}}=2000(0.0042)=8.4\text{ cores} \\]

With 24 provisioned application cores:

\\[ U=\frac{8.4}{24}=35\\% \\]

If one eight-core instance fails:

\\[ U\_{\text{failure}}=\frac{8.4}{16}=52.5\\% \\]

These are average CPU utilization estimates. They do not establish short-window saturation probabilities.

### **16.7 Compound Poisson CPU-demand model**

Suppose the number of arrivals during an interval is Poisson:

\\[ N\sim\operatorname{Poisson}(\lambda t) \\]

Each arrival requires an independent CPU demand \\(D_i\\).

Total CPU work:

\\[ Y=\sum\_{i=1}^{N}D_i \\]

Using conditional expectation:

\\[ E[Y]=E[E[Y\mid N]] \\]

\\[ \boxed{E[Y]=\lambda tE[D]} \\]

Using total variance:

\\[ \operatorname{Var}(Y) =E[N]\operatorname{Var}(D) +\operatorname{Var}(N)E[D]^2 \\]

Since \\(N\\) is Poisson:

\\[ \boxed{ \operatorname{Var}(Y)=\lambda tE[D^2] } \\]

For a one-second window:

\\[ E[Y]=2000(4.2)=8400\text{ CPU-ms} \\]

\\[ \operatorname{Var}(Y)=2000(47.9)=95800 \\]

\\[ \sigma_Y\approx309.52\text{ CPU-ms} \\]

The average workload requires 8.4 CPU-seconds per second, with modeled one-second CPU-demand standard deviation of approximately 0.310 CPU-seconds.

This model describes work associated with arrivals, not necessarily CPU work actually executed within that same window.

### **16.8 Database connection occupancy**

Mean holding time:

\\[ E[H]=0.7(8)+0.2(40)+0.1(80) \\]

\\[ \boxed{E[H]=21.6\text{ ms}} \\]

Average occupied connections:

\\[ L_c=2000(0.0216)=43.2 \\]

Second moment:

\\[ E[H^2]= 0.7(4^2+8^2)+ 0.2(30^2+40^2)+ 0.1(60^2+80^2) \\]

\\[ =1556 \\]

Variance:

\\[ \sigma_H^2=1556-21.6^2=1089.44 \\]

\\[ \sigma_H\approx33.01\text{ ms} \\]

\\[ CV_H\approx1.53 \\]

With 180 total provisioned connections:

\\[ U\_{\text{pool}}=\frac{43.2}{180}=24\\% \\]

With one API instance unavailable and 120 remaining connections:

\\[ U\_{\text{pool,failure}}=\frac{43.2}{120}=36\\% \\]

An important architectural qualification is that connection pools are generally local to individual application processes. Aggregate free connections do not guarantee that a particular instance's pool is not exhausted.

### **16.9 Database CPU capacity**

Weighted database CPU demand:

\\[ D\_{\text{DB}}=0.7(1)+0.2(6)+0.1(10) \\]

\\[ =2.9\text{ ms/request} \\]

Required CPU capacity:

\\[ 2000(0.0029)=5.8\text{ cores} \\]

Database utilization:

\\[ U\_{\text{DB}}=\frac{5.8}{16}=36.25\\% \\]

The theoretical CPU-only throughput ceiling is:

\\[ X\_{\max,\text{DB}}=\frac{16}{0.0029} \\]

\\[ \approx5517\text{ RPS} \\]

This is not necessarily the database's actual sustainable throughput.

### **16.10 Storage, log and messaging demand**

Physical I/O per request:

\\[ E[I]=0.7(1)+0.2(5)+0.1(15)=3.2 \\]

Storage demand:

\\[ 2000(3.2)=6400\text{ IOPS} \\]

Transaction-log demand:

\\[ 400(8\text{ KiB})=3200\text{ KiB/s} \\]

\\[ =3.125\text{ MiB/s} \\]

Messaging demand:

\\[ 400(2)=800\text{ messages/s} \\]

Assume the following resource capacities:

| Resource           | Current demand | Provisioned capacity | Utilization |
| ------------------ | -------------- | -------------------- | ----------- |
| Application CPU    | 8.4 cores      | 24 cores             | 35.0%       |
| DB connections     | 43.2           | 180                  | 24.0%       |
| Database CPU       | 5.8 cores      | 16 cores             | 36.25%      |
| Storage            | 6,400 IOPS     | 12,000 IOPS          | 53.33%      |
| Transaction log    | 3.125 MiB/s    | 20 MiB/s             | 15.63%      |
| Replication replay | 3.125 MiB/s    | 10 MiB/s             | 31.25%      |
| Messaging          | 800/s          | 2,000/s              | 40.0%       |

### **Normal operating resource utilization**

Application CPU

35.0%

DB connections

24.0%

Database CPU

36.3%

Storage IOPS

53.3%

Transaction log

15.6%

Replication

31.3%

Messaging

40.0%

Storage is the most utilized modeled resource at the normal workload mix.

### **16.11 Memory requirements and variability**

Assume request-local memory requirements:

| Workload  | Mean in-flight requests | Memory/request | Mean request memory |
| --------- | ----------------------- | -------------- | ------------------- |
| Balance   | 28                      | 64 KiB         | 1.75 MiB            |
| Transfer  | 40                      | 128 KiB        | 5 MiB               |
| Statement | 40                      | 512 KiB        | 20 MiB              |
| Total     | 108                     | —              | 26.75 MiB           |

If each application instance has a baseline working set of 1.5 GiB:

\\[ M\_{\text{total}}\approx4.5\text{ GiB}+26.75\text{ MiB} \\]

This excludes additional cache growth, connection buffers, allocator fragmentation, garbage collection headroom and other runtime overhead.

If statement retrieval latency increases from 200 ms to 2 seconds:

\\[ L\_{\text{statement}}=200(2)=400 \\]

Statement request memory becomes:

\\[ 400(512\text{ KiB})=200\text{ MiB} \\]

Thus, latency inflation can increase memory occupancy even when throughput and per-request memory allocation remain unchanged.

### **16.12 Statistical capacity uncertainty**

Assume the 2,000 RPS average is stable but workload composition varies.

If statement retrieval increases from 10% to 30%, with transfer share remaining 20%, the new mix becomes:

\\[ p_B=0.5,\quad p_T=0.2,\quad p_S=0.3 \\]

New CPU demand:

\\[ D\_{\text{CPU}}=0.5(2)+0.2(8)+0.3(12)=6.2 \\]

New storage demand:

\\[ D\_{\text{IO}}=0.5(1)+0.2(5)+0.3(15)=6 \\]

At 2,000 RPS:

\\[ I\_{\text{storage}}=12000\text{ IOPS} \\]

Storage reaches its assumed capacity without any increase in aggregate RPS.

This is why capacity planning must account for workload composition as well as total traffic.

### **16.13 Interactive banking statistical capacity calculator**

### **Banking workload and resource model**

Average offered traffic

2,000 RPS

Fund transfer share

20%

Statement retrieval share

10%

Balance 70%

Transfer 20%

Statement 10%

Available application instances

3 — Normal2 — N−11 — Degraded

Storage capacity

12,000 IOPS

Traffic burst multiplier

1.0×

Baseline weighted latency

# **54.0 ms**

Baseline latency SD

# **79.9 ms**

Resource-model ceiling

# **3,750 RPS**

Capacity headroom

# **46.7%**

Mean CPU work / second

## **8.40 core-s**

Poisson CPU work SD / second

## **0.310 core-s**

**Offered resource demand at 2000 RPS**

Application CPU

35.0%

DB connections

24.0%

Database CPU

36.3%

Storage IOPS

53.3%

Transaction log

15.6%

Replication

31.3%

Messaging

40.0%

**Modeled bottleneck:** Storage IOPS\
Offered mean demand is below the modeled resource ceilings. Burst tolerance and latency objectives still require validation.

Fixed-demand illustrative model. Baseline latency moments do not include additional queueing caused by saturation. Hot-account locks and other unmodeled constraints may lower actual capacity.

### **16.14 Bottleneck migration**

At the original workload mix:

\\[ X\_{\max,\text{storage}}=\frac{12000}{3.2}=3750 \\]

Application CPU ceiling:

\\[ X\_{\max,\text{CPU}}=\frac{24}{0.0042}=5714 \\]

Messaging ceiling:

\\[ X\_{\max,\text{messages}}=\frac{2000}{0.4}=5000 \\]

If storage capacity increases to 24,000 IOPS:

\\[ X\_{\max,\text{storage}}=7500 \\]

Messaging becomes the next modeled bottleneck at 5,000 RPS.

If one application instance then fails:

\\[ X\_{\max,\text{CPU,N-1}}=\frac{16}{0.0042} \approx3809.5 \\]

The bottleneck migrates to application CPU.

### **16.15 Hot-account contention**

Assume 2% of the 400 fund transfers per second target a single account:

\\[ \lambda\_{\text{hot}}=400(0.02)=8\text{ TPS} \\]

Assume an exclusive lock is held for a deterministic 40 ms:

\\[ \rho\_{\text{hot}}=8(0.04)=0.32 \\]

Arrival-overlap probability during one lock interval:

\\[ P(N\geq1)=1-e^{-0.32}=27.39\\% \\]

For an M/D/1 approximation:

\\[ E[W_q]= \frac{\rho}{1-\rho}\frac{E[S]}2 \\]

\\[ =\frac{0.32}{0.68}(20) \approx9.41\text{ ms} \\]

If the lock holding time has the same mean but \\(CV=2\\):

\\[ E[W_q]= \frac{0.32}{0.68}\frac{1+4}{2}(40) \\]

\\[ \approx47.06\text{ ms} \\]

The average lock holding time remains unchanged, but predicted queueing delay increases fivefold.

Actual database lock behavior is more complicated because of transaction dependencies, multiple lock modes, deadlocks and lock acquisition ordering.

### **16.16 Capacity headroom and failure-domain planning**

For normal operation, suppose the target storage utilization is 70%.

\\[ X\_{\text{sustainable,target}} =\frac{0.7(12000)}{3.2} \\]

\\[ =2625\text{ RPS} \\]

For application CPU under single-instance failure, also targeting 70%:

\\[ X\_{\text{CPU,N-1,target}} =\frac{0.7(16)}{0.0042} \\]

\\[ \approx2667\text{ RPS} \\]

The modeled capacity target is therefore limited to approximately 2,625 RPS by storage, assuming other resources also satisfy their operating objectives.

The 70% target is an illustrative planning choice, not a universal engineering standard.

## **17. Practical laboratories and controlled Python experiments**

### **17.1 Laboratory A — Standalone statistical engine**

Create `statistics_lab.py`.

```python
import math
import statistics
from dataclasses import dataclass


@dataclass
class OnlineStatistics:
    count: int = 0
    mean: float = 0.0
    m2: float = 0.0
    minimum: float = math.inf
    maximum: float = -math.inf

    def add(self, value: float) -> None:
        if not math.isfinite(value):
            raise ValueError("Observation must be finite")

        self.count += 1

        delta = value - self.mean

        self.mean += delta / self.count

        delta2 = value - self.mean

        self.m2 += delta * delta2

        self.minimum = min(self.minimum, value)
        self.maximum = max(self.maximum, value)

    @property
    def population_variance(self) -> float:
        if self.count == 0:
            return math.nan

        return max(0.0, self.m2 / self.count)

    @property
    def sample_variance(self) -> float:
        if self.count < 2:
            return math.nan

        return max(0.0, self.m2 / (self.count - 1))

    @property
    def standard_deviation(self) -> float:
        return math.sqrt(self.population_variance)

    def merge(self, other: "OnlineStatistics") -> None:
        if self is other:
            raise ValueError("Cannot merge with itself")

        if other.count == 0:
            return

        if self.count == 0:
            self.count = other.count
            self.mean = other.mean
            self.m2 = other.m2
            self.minimum = other.minimum
            self.maximum = other.maximum
            return

        total = self.count + other.count
        delta = other.mean - self.mean

        self.m2 += (
            other.m2
            + delta * delta
            * (self.count / total)
            * other.count
        )

        self.mean += delta * other.count / total

        self.count = total

        self.minimum = min(
            self.minimum, other.minimum
        )

        self.maximum = max(
            self.maximum, other.maximum
        )


def accumulate(values):
    result = OnlineStatistics()

    for value in values:
        result.add(value)

    return result


def describe(values):
    result = accumulate(values)

    median = statistics.median(values)

    mad = statistics.median(
        abs(x - median) for x in values
    )

    return {
        "count": result.count,
        "mean": result.mean,
        "median": median,
        "population_variance":
            result.population_variance,
        "sample_variance":
            result.sample_variance,
        "standard_deviation":
            result.standard_deviation,
        "median_absolute_deviation": mad,
    }


if __name__ == "__main__":
    values = [
        10, 12, 12, 14, 15,
        16, 18, 20, 23, 60
    ]

    for key, value in describe(values).items():
        print(f"{key}: {value:.6f}")

    left = accumulate(values[:5])
    right = accumulate(values[5:])

    left.merge(right)

    reference = accumulate(values)

    assert left.count == reference.count

    assert math.isclose(
        left.mean, reference.mean
    )

    assert math.isclose(
        left.population_variance,
        reference.population_variance
    )

    print("Merge assertions passed.")
```

Run:

```bash
python statistics_lab.py
```

The implementation uses only Python's standard library.

### **17.2 Laboratory B — Service-time variability simulation**

The objective is to compare three service-time distributions with the same theoretical mean of 5 ms.

Create `distribution_lab.py`.

```python
import math
import random
import statistics as stats


rng = random.Random(42)
n = 100_000


def describe(name, values):
    mean = stats.mean(values)
    sd = stats.pstdev(values)

    exceedance = sum(
        x > 20 for x in values
    ) / len(values)

    print(
        f"{name:12} "
        f"mean={mean:.6f} "
        f"sd={sd:.6f} "
        f"P(X>20)={exceedance:.6f}"
    )


generators = [
    ("constant", lambda: 5),
    (
        "exponential",
        lambda: rng.expovariate(0.2)
    ),
    (
        "mixture",
        lambda: 32 if rng.random() < 0.1 else 2
    )
]


for name, generator in generators:
    values = [
        generator()
        for _ in range(n)
    ]

    describe(name, values)


# Central limit theorem experiment

sample_means = [
    sum(
        rng.expovariate(0.2)
        for _ in range(100)
    ) / 100
    for _ in range(10_000)
]

print(
    "CLT:",
    stats.mean(sample_means),
    stats.pstdev(sample_means)
)


def poisson(rate):
    threshold = math.exp(-rate)
    product = 1.0
    k = 0

    while product > threshold:
        product *= rng.random()
        k += 1

    return k - 1


# Constant-intensity vs mixed-intensity arrivals

for name, rate_generator in [
    ("poisson", lambda: 20),
    (
        "bursty",
        lambda: 5 if rng.random() < 0.5 else 35
    )
]:
    counts = [
        poisson(rate_generator())
        for _ in range(10_000)
    ]

    print(
        name,
        stats.mean(counts),
        stats.pvariance(counts),
        sum(x > 30 for x in counts) / len(counts)
    )
```

### **17.3 Actual execution results**

I executed the corresponding Python simulation using seed 42, 100,000 service-time observations per distribution, and 10,000 observation windows for the arrival experiments.

### **Executed service-time simulation**

Constant mean

# **5.000**

ms

Exponential mean

# **5.007**

ms

Mixture mean

# **4.996**

ms

Observed standard deviation (ms)

036912ConstantExponentialMixture

Observed probability of service time exceeding 20 ms

0%3%6%9%12%ConstantExponentialMixture

| Distribution | Theoretical mean | Observed mean | Theoretical SD | Observed SD |
| ------------ | ---------------- | ------------- | -------------- | ----------- |
| Constant     | 5                | 5.0000        | 0              | 0           |
| Exponential  | 5                | 5.0074        | 5              | 5.0103      |
| Mixture      | 5                | 4.9955        | 9              | 8.9940      |

The experiment demonstrates that matching mean service times does not imply matching service-time distributions.

### **17.4 Laboratory C — Central limit theorem experiment**

The same executed simulation generated 10,000 independent sample means, each based on 100 exponential observations.

The theoretical standard error is:

\\[ SE=\frac5{\sqrt{100}}=0.5\text{ ms} \\]

Actual results:

| Metric               | Theoretical | Observed    |
| -------------------- | ----------- | ----------- |
| Mean of sample means | 5 ms        | 4.994943 ms |
| SD of sample means   | 0.5 ms      | 0.499123 ms |

The observed standard deviation of sample means is approximately one-tenth of the original service-time standard deviation.

### **17.5 Laboratory D — Poisson versus bursty arrivals**

The constant-intensity process uses:

\\[ N\sim\operatorname{Poisson}(20) \\]

The bursty model randomly selects one of two intensities per observation window:

\\[ \Theta= \begin{cases} 5 & p=0.5\\\ 35 & p=0.5 \end{cases} \\]

Then:

\\[ N\mid\Theta\sim\operatorname{Poisson}(\Theta) \\]

The unconditional mean is:

\\[ E[N]=E[\Theta]=20 \\]

Using total variance:

\\[ \operatorname{Var}(N) =E[\Theta]+\operatorname{Var}(\Theta) \\]

\\[ =20+225=245 \\]

Both models have the same theoretical mean arrival count.

Actual executed results:

| Metric                        | Poisson | Bursty mixture |
| ----------------------------- | ------- | -------------- |
| Mean arrivals/window          | 19.9733 | 20.3448        |
| Variance                      | 19.7604 | 247.0195       |
| Windows exceeding 30 arrivals | 1.20%   | 39.76%         |
| Observed dispersion index     | 0.989   | 12.142         |

065130195260PoissonBursty mixture

The bursty workload produced approximately 33 times as many windows exceeding the selected arrival budget.

This experiment models independently changing intensities between windows. Real workloads may also exhibit persistent bursts and temporal autocorrelation.

### **17.6 Laboratory E — Discrete-event queue simulation**

The following simulation connects service-time variability directly to resource waiting time.

Create `queue_lab.py`.

```python
import random
import statistics


rng = random.Random(42)

n = 200_000
warmup = 10_000

arrival_rate = 160.0

interarrival_times = [
    rng.expovariate(arrival_rate)
    for _ in range(n)
]


for name in [
    "constant",
    "exponential",
    "mixture"
]:
    arrival_time = 0.0
    previous_finish = 0.0

    waits = []

    for i, gap in enumerate(interarrival_times):
        arrival_time += gap

        waiting_time = max(
            0.0,
            previous_finish - arrival_time
        )

        if name == "constant":
            service_time = 0.005

        elif name == "exponential":
            service_time = rng.expovariate(200)

        else:
            service_time = (
                0.032
                if rng.random() < 0.1
                else 0.002
            )

        previous_finish = (
            arrival_time
            + waiting_time
            + service_time
        )

        if i >= warmup:
            waits.append(
                waiting_time * 1000
            )

    print(
        name,
        statistics.mean(waits)
    )
```

The recurrence implemented here is equivalent to the single-server FCFS waiting-time evolution.

\\[ W\_{i+1}=\max(0,W_i+S_i-A\_{i+1}) \\]

This is commonly known as Lindley's recursion.

### **17.7 Actual queue simulation results**

I executed this discrete-event experiment with 200,000 arrivals per distribution and excluded the first 10,000 observations as warm-up.

| Distribution | Theoretical mean queue wait | Observed mean queue wait |
| ------------ | --------------------------- | ------------------------ |
| Constant     | 10.00 ms                    | 9.9747 ms                |
| Exponential  | 20.00 ms                    | 19.9492 ms               |
| Mixture      | 42.40 ms                    | 39.8410 ms               |

Theoretical

Simulated

0 ms15 ms30 ms45 msConstantExponentialMixture

The mixture simulation differs from its theoretical steady-state value by approximately 6%.

This is a finite-run simulation with correlated queueing observations. Independent replications and confidence intervals would be needed to quantify the uncertainty of that discrepancy.

The key finding remains consistent with queueing theory: higher service-time variability increases waiting time at the same mean utilization.

These are actual software simulation results, not physical CPU, network, database or production banking benchmarks.

## **18. Software testing, regression testing and result analysis**

### **18.1 Numerical stability experiment**

I also executed a floating-point variance comparison using:

```python
import statistics

values = [
    1e12 + 1,
    1e12 + 2,
    1e12 + 3
]

mean = sum(values) / len(values)

naive = (
    sum(x * x for x in values) / len(values)
    - mean * mean
)

stable = statistics.pvariance(values)

print(naive)
print(stable)
```

Actual results:

| Method                            | Computed population variance |
| --------------------------------- | ---------------------------- |
| Naive raw-moment subtraction      | 134,217,728                  |
| Python stable population variance | 0.6666666666666666           |
| Mathematical reference            | 0.6666666666666667           |

The naive result is over 200 million times the correct variance.

This is a practical demonstration of catastrophic cancellation.

### **18.2 Automated regression tests**

Create `test_statistics_lab.py` alongside the earlier statistical engine.

```python
import math
import random
import statistics
import unittest

from statistics_lab import accumulate


class StatisticsTests(unittest.TestCase):

    def test_empty(self):
        result = accumulate([])

        self.assertEqual(result.count, 0)

        self.assertTrue(
            math.isnan(
                result.population_variance
            )
        )

    def test_singleton(self):
        result = accumulate([10])

        self.assertEqual(result.mean, 10)

        self.assertEqual(
            result.population_variance, 0
        )

        self.assertTrue(
            math.isnan(
                result.sample_variance
            )
        )

    def test_constant(self):
        result = accumulate([7] * 1000)

        self.assertEqual(
            result.population_variance, 0
        )

    def test_reference_dataset(self):
        values = [
            10, 12, 12, 14, 15,
            16, 18, 20, 23, 60
        ]

        result = accumulate(values)

        self.assertAlmostEqual(
            result.mean, 20
        )

        self.assertAlmostEqual(
            result.population_variance,
            191.8
        )

    def test_large_offset(self):
        result = accumulate([
            1e12 + 1,
            1e12 + 2,
            1e12 + 3
        ])

        self.assertAlmostEqual(
            result.population_variance,
            2 / 3
        )

    def test_translation_invariance(self):
        values = [1, 2, 3, 4, 5]

        original = accumulate(values)

        translated = accumulate([
            x + 1e9 for x in values
        ])

        self.assertAlmostEqual(
            original.population_variance,
            translated.population_variance
        )

    def test_scaling(self):
        original = accumulate([1, 2, 3])

        scaled = accumulate([10, 20, 30])

        self.assertAlmostEqual(
            scaled.population_variance,
            100 * original.population_variance
        )

    def test_distributed_merge(self):
        rng = random.Random(42)

        values = [
            rng.expovariate(0.2)
            for _ in range(10_000)
        ]

        global_result = accumulate([])

        for start in range(
            0, len(values), 100
        ):
            partial = accumulate(
                values[start:start + 100]
            )

            global_result.merge(partial)

        self.assertEqual(
            global_result.count,
            len(values)
        )

        self.assertAlmostEqual(
            global_result.mean,
            statistics.mean(values)
        )

        self.assertAlmostEqual(
            global_result.population_variance,
            statistics.pvariance(values)
        )

    def test_invalid_values(self):
        with self.assertRaises(ValueError):
            accumulate([math.nan])

        with self.assertRaises(ValueError):
            accumulate([math.inf])


if __name__ == "__main__":
    unittest.main()
```

Run:

```bash
python -m unittest -v
```

### **18.3 Regression validation results**

I executed nine equivalent regression scenarios against the online variance and merge algorithms.

## **9 of 9 scenarios passed**

Python statistical algorithm validation

Empty dataset handling

Passed

Singleton dataset handling

Passed

Constant dataset variance

Passed

Reference dataset accuracy

Passed

Large numerical offset

Passed

Translation invariance

Passed

Scaling invariance

Passed

Distributed aggregation

Passed

Invalid observation rejection

Passed

The validation used equivalent executable assertions rather than running the exact `unittest` file shown above.

### **18.4 Floating-point merge limitations**

The statistical merge operation is mathematically associative:

\\[ (A\oplus B)\oplus C=A\oplus(B\oplus C) \\]

However, floating-point arithmetic is not perfectly associative.

Consequently, different distributed aggregation orders can produce slightly different numerical results.

Regression tests should generally compare floating-point results using appropriate absolute and relative tolerances rather than requiring exact binary equality.

### **18.5 Statistical performance regression methodology**

When comparing two application releases, avoid drawing conclusions from one benchmark execution.

A stronger methodology is:

1. Fix the hardware, runtime configuration, dataset and workload composition.
2. Warm up both implementations consistently.
3. Use a representative arrival process.
4. Perform multiple independent benchmark runs.
5. Record latency, throughput, CPU demand and resource saturation.
6. Compare both central tendency and variability.
7. Estimate uncertainty using suitable statistical methods.
8. Investigate workload changes and correlated failures.
9. Validate that business correctness has not regressed.

For two independent sample means:

\\[ \Delta=\bar X_B-\bar X_A \\]

An estimated standard error for the difference is:

\\[ SE\_\Delta= \sqrt{\frac{s_A^2}{n_A}+\frac{s_B^2}{n_B}} \\]

A confidence interval can be constructed using Welch's t methodology when its assumptions are appropriate.

For paired benchmark observations, analyze the paired differences instead.

Statistical significance and engineering significance are different. A statistically credible improvement of 0.01 ms may have negligible business value.

### **18.6 Execution and verification boundaries**

| Component                                | Verification status         |
| ---------------------------------------- | --------------------------- |
| Service-time distribution simulation     | Executed                    |
| Central limit theorem simulation         | Executed                    |
| Poisson and bursty arrival simulation    | Executed                    |
| Discrete-event queue simulation          | Executed                    |
| Numerical cancellation experiment        | Executed                    |
| Nine equivalent regression scenarios     | Passed                      |
| C#/.NET examples                         | Supplied, not compiled here |
| Banking capacity case study              | Analytical model            |
| Interactive calculators                  | Formula-based illustrations |
| Actual SQL Server or Redis benchmarks    | Not performed               |
| Physical infrastructure saturation tests | Not performed               |

The experiments establish statistical and algorithmic behavior under controlled assumptions. They do not establish the production capacity of a real banking platform.

## **19. Engineering best practices, anti-patterns and limitations**

### **19.1 Select statistics according to the engineering question**

| Engineering question                 | Appropriate statistic                  |
| ------------------------------------ | -------------------------------------- |
| Total CPU work per request           | Arithmetic mean                        |
| Overall latency across endpoints     | Request-weighted mean                  |
| Typical customer experience          | Median                                 |
| Multiplicative benchmark improvement | Geometric mean                         |
| Rate across equal work quantities    | Harmonic mean                          |
| Absolute performance variability     | Standard deviation                     |
| Relative workload variability        | Coefficient of variation               |
| Robust dispersion                    | Median absolute deviation              |
| Resource dependency                  | Covariance and correlation             |
| Probability of failure               | Bernoulli or binomial model            |
| Random arrival counts                | Poisson model, when justified          |
| Mean estimation uncertainty          | Standard error and confidence interval |
| Extreme customer experience          | Tail probabilities and percentiles     |

### **19.2 Anti-pattern: average latency as the only SLI**

Consider two services with identical mean latency of 20 ms.

### **Identical averages can hide extreme customer experiences**

**Service A**

100% of requests: 20 ms

Mean: 20 ms · Standard deviation: 0 ms

**Service B**

99% of requests: 10 ms

Remaining 1%: 1,010 msMean: 20 ms · Standard deviation: 99.50 ms

For Service B:

\\[ E[R]=0.99(10)+0.01(1010)=20 \\]

Yet one in every hundred requests takes more than one second.

At 10,000 RPS, that corresponds to an expected 100 slow requests per second under this illustrative distribution.

### **19.3 Anti-pattern: averaging standard deviations**

The global standard deviation cannot generally be obtained by averaging individual standard deviations.

Correct aggregation requires counts, means and within-group squared deviations.

The law of total variance must account for differences between group means.

### **19.4 Anti-pattern: assuming all workloads are Poisson**

Real banking workloads may exhibit salary-day spikes, end-of-day settlement bursts, synchronized mobile-client retries, scheduled batch jobs, fraud events and traffic changes following an outage.

These patterns violate the assumptions of a homogeneous Poisson process.

More advanced alternatives include:

| Model                            | Application                               |
| -------------------------------- | ----------------------------------------- |
| Nonhomogeneous Poisson process   | Time-varying arrival intensity            |
| Renewal process                  | General interarrival-time distribution    |
| Mixed Poisson process            | Random arrival intensity                  |
| Markov-modulated Poisson process | Switching workload regimes                |
| Negative binomial count model    | Overdispersed counts                      |
| Empirical trace replay           | Reproduction of measured arrival patterns |

The simplest model should be used only when it is sufficiently accurate for the engineering decision.

### **19.5 Anti-pattern: treating confidence intervals as capacity guarantees**

Suppose a benchmark estimates mean CPU demand as:

\\[ 4.2\pm0.1\text{ ms/request} \\]

This interval quantifies uncertainty about the mean under its statistical assumptions.

It does not establish:

- The maximum CPU demand of individual requests.
- The probability of a traffic burst.
- The probability of a hot-account lock collision.
- The latency during single-instance failure.
- The safe capacity under correlated resource failures.

Capacity engineering requires a combination of statistical estimation, resource models, queueing analysis, workload forecasting and controlled load tests.

### **19.6 Distribution-free probability bounds**

When the distribution is unknown, some probability bounds can still be derived.

#### **Markov's inequality**

For a nonnegative random variable:

\\[ P(X\geq a)\leq\frac{E[X]}{a} \\]

If mean latency is 20 ms:

\\[ P(R\geq200)\leq\frac{20}{200}=10\\% \\]

This is an upper bound, not an estimated probability.

#### **Chebyshev's inequality**

For a random variable with finite variance:

\\[ \boxed{ P(|X-\mu|\geq k\sigma)\leq\frac1{k^2} } \\]

At least 75% of observations lie within two standard deviations of the mean, regardless of distribution shape.

At least approximately 88.89% lie within three standard deviations.

These guarantees are weaker than the normal-distribution 68–95–99.7 rule, but they require fewer assumptions.

#### **Cantelli's inequality**

A one-sided bound is:

\\[ P(X-\mu\geq a) \leq\frac{\sigma^2}{\sigma^2+a^2} \\]

For capacity engineering, one-sided bounds are often more relevant than symmetric deviation bounds because overload occurs above a resource-demand threshold.

### **19.7 Statistical performance optimization methodology**

**1. Specify workload**

Traffic mix, arrival process, service demands

**2. Instrument system**

Request duration, resource demand, errors, queues

**3. Characterize distributions**

Mean, median, variance, CV, empirical distribution

**4. Identify dependencies**

Correlation, contention, workload skew

**5. Build capacity models**

Resource ceilings, queueing, uncertainty

**6. Optimize bottleneck**

Reduce demand, variability or contention

**7. Validate experimentally**

Independent runs, uncertainty, regression checks

**8. Monitor production**

Detect distribution shifts and bottleneck migration

An effective optimization may reduce variance without substantially reducing mean service demand.

Examples include isolating expensive statement queries, limiting concurrent batch operations, avoiding synchronized retries, reducing lock-holding variability and eliminating pathological query execution plans.

Such changes can produce substantial queueing improvements even when average CPU consumption changes very little.

## **20. Summary, further reading and next lesson**

### **20.1 Core mathematical reference**

| Concept                  | Formula                                                             |
| ------------------------ | ------------------------------------------------------------------- |
| Arithmetic mean          | \\(\frac1n\sum x_i\\)                                               |
| Weighted mean            | \\(\frac{\sum w_ix_i}{\sum w_i}\\)                                  |
| Geometric mean           | \\(\exp(\frac1n\sum\ln x_i)\\)                                      |
| Harmonic mean            | \\(\frac{n}{\sum1/x_i}\\)                                           |
| Population variance      | \\(\frac{\sum(x_i-\mu)^2}{N}\\)                                     |
| Sample variance          | \\(\frac{\sum(x_i-\bar x)^2}{n-1}\\)                                |
| Standard deviation       | \\(\sqrt{\operatorname{Var}(X)}\\)                                  |
| Coefficient of variation | \\(\sigma/\mu\\)                                                    |
| Covariance               | \\(E[(X-\mu_X)(Y-\mu_Y)]\\)                                         |
| Pearson correlation      | \\(\operatorname{Cov}(X,Y)/(\sigma_X\sigma_Y)\\)                    |
| Conditional probability  | \\(P(A\cap B)/P(B)\\)                                               |
| Bayes' theorem           | \\(P(A\mid B)P(B)/P(A)\\)                                           |
| Expectation              | \\(\sum xp(x)\\) or \\(\int xf(x)dx\\)                              |
| Variance identity        | \\(E[X^2]-E[X]^2\\)                                                 |
| Variance of sum          | \\(\sigma_X^2+\sigma_Y^2+2\operatorname{Cov}(X,Y)\\)                |
| Total variance           | \\(E[\operatorname{Var}(X\mid C)]+\operatorname{Var}(E[X\mid C])\\) |
| Poisson PMF              | \\(e^{-\theta}\theta^k/k!\\)                                        |
| Exponential CDF          | \\(1-e^{-\lambda x}\\)                                              |
| Standard error           | \\(s/\sqrt n\\)                                                     |
| Confidence interval      | \\(\bar x\pm t^\*s/\sqrt n\\)                                       |
| Welford mean update      | \\(\mu'=\mu+\delta/n'\\)                                            |
| Welford M2 update        | \\(M_2'=M_2+\delta\delta_2\\)                                       |
| M/G/1 mean queue wait    | \\(\frac{\lambda E[S^2]}{2(1-\rho)}\\)                              |
| Kingman approximation    | \\(\frac{\rho}{1-\rho}\frac{C_a^2+C_s^2}{2}E[S]\\)                  |

### **20.2 Relationship between Lessons 011–016**

The mathematical progression is intentional. Before reasoning about tail latency, distributed scalability and queueing systems, an engineer must understand how variability changes system behavior.

### **20.3 Essential engineering conclusions**

**Mean determines average demand. Variance influences predictability and queueing. Probability quantifies uncertainty.**

The most important conclusions from this lesson are that equal averages do not imply equal performance; workload composition can change global metrics without changing individual endpoint behavior; variability increases queueing delay; distributed statistics must be aggregated using sufficient statistics; and capacity planning must consider bursts, correlated failures and resource-demand distributions rather than average utilization alone.

### **20.4 Recommended books**

| Book                                                | Author                             | Relevant topics                                         |
| --------------------------------------------------- | ---------------------------------- | ------------------------------------------------------- |
| Performance Modeling and Design of Computer Systems | Mor Harchol-Balter                 | Probability, stochastic processes, queueing             |
| Systems Performance                                 | Brendan Gregg                      | Performance statistics and observability                |
| Introduction to Probability                         | Joseph Blitzstein, Jessica Hwang   | Probability foundations                                 |
| All of Statistics                                   | Larry Wasserman                    | Statistical inference                                   |
| The Art of Computer Systems Performance Analysis    | Raj Jain                           | Measurement, simulation and experimental design         |
| Designing Data-Intensive Applications               | Martin Kleppmann and collaborators | Workload variability and distributed-system performance |

### **20.5 Technical references**

| Reference                                                                                                                                                       | Focus                                         |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------- |
| [NIST Engineering Statistics Handbook](https://www.itl.nist.gov/div898/handbook/?utm_source=chatgpt.com)                                                        | Statistical methods and experimental analysis |
| [MIT Introduction to Probability](https://ocw.mit.edu/courses/6-041sc-probabilistic-systems-analysis-and-applied-probability-fall-2013/?utm_source=chatgpt.com) | Probability and random variables              |
| [Python statistics documentation](https://docs.python.org/3/library/statistics.html?utm_source=chatgpt.com)                                                     | Statistical implementations                   |
| [.NET metrics instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/metrics-instrumentation?utm_source=chatgpt.com)                        | Production metric collection                  |
| [OpenTelemetry metrics specification](https://opentelemetry.io/docs/specs/otel/metrics/?utm_source=chatgpt.com)                                                 | Distributed metrics and aggregation           |
| [Prometheus histogram practices](https://prometheus.io/docs/practices/histograms/?utm_source=chatgpt.com)                                                       | Histogram-based measurement                   |
| [Brendan Gregg — USE Method](https://www.brendangregg.com/usemethod.html?utm_source=chatgpt.com)                                                                | Resource utilization and saturation           |
| [Apache Spark documentation](https://spark.apache.org/docs/latest/?utm_source=chatgpt.com)                                                                      | Distributed statistical processing            |

Foundational numerical algorithms worth investigating include B. P. Welford's 1962 work on corrected sums of squares and the 1983 variance algorithm analysis by Chan, Golub and LeVeque.

### **20.6 Phase 02 learning progression**

Phase 02 — Performance, Mathematics and Measurement Fundamentals

6/10

011 — Time, Units, Data Sizes and Engineering Calculations

012 — Latency, Response Time, Service Time and Waiting Time

013 — Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS

014 — Concurrency, Parallelism and In-Flight Requests

015 — Utilization, Saturation, Capacity and Bottlenecks

016 — Mean, Median, Variance, Standard Deviation and Probability

**017 — Percentiles, Quantiles, Histograms and Distributions**

Next lesson

018 — Tail Latency, Fan-Out, Jitter and Latency Amplification

019 — Queueing Theory Fundamentals and Little's Law

020 — Benchmarking, Sampling, Measurement Bias and Coordinated Omission

### **20.7 Next lesson prompt**

**Lesson 017 — Percentiles, Quantiles, Histograms and Distributions**

Start Lesson 017 — Percentiles, Quantiles, Histograms and Distributions.

Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.

Teach me in full technical detail, including order statistics, ranks, empirical cumulative distribution functions, survival functions, quantiles, percentiles, quartiles, deciles, interquartile range, p50, p75, p90, p95, p99, p99.9 and p99.99 latency, nearest-rank percentile algorithms, linear interpolation, quantile estimation conventions, exact quantile algorithms, sorting, selection algorithms, Quickselect, streaming quantile estimation, histogram construction, fixed-width buckets, exponential buckets, logarithmic buckets, cumulative histograms, probability density estimation, kernel density estimation fundamentals, histogram resolution, quantization error, percentile estimation error, rank error, relative value error, sample-size requirements for extreme percentiles, HDR Histogram, t-digest, Greenwald–Khanna, KLL sketches, DDSketch, distributed histogram aggregation, mergeable quantile sketches, why percentiles cannot be averaged, workload-weighted distributions, Prometheus classic and native histograms, OpenTelemetry explicit and exponential histograms, histogram_quantile, SQL Server PERCENTILE_CONT and PERCENTILE_DISC, PostgreSQL percentile functions, latency SLI design, percentile-based SLOs and production observability architecture.

Include detailed mathematical derivations, internal architecture diagrams, interactive percentile and histogram calculators, distribution plots, standalone C#/.NET and Python implementations, controlled quantile-estimation experiments, enterprise banking scenarios and practical laboratories.

Include a complete banking latency-distribution case study consolidating Lessons 011–016, covering endpoint-specific latency distributions, global workload-weighted distributions, exact versus approximate percentiles, histogram bucket selection, distributed metric aggregation, low-volume percentile instability, timeout handling, resource saturation, hot-account contention, latency SLO violations and the limitations of average-based monitoring.

Distinguish actual execution results from theoretical models and illustrative assumptions.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

Start Lesson 017&#x20;
