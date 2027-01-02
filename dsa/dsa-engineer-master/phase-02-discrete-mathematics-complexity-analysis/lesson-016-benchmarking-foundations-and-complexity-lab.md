# **Lesson 016 — Benchmarking Foundations & Complexity Lab**

# **01 — Learning Objectives and Prerequisites**

Benchmarking is the engineering discipline of measuring computational performance under controlled, reproducible conditions.

In previous lessons, we studied mathematical complexity, correctness proofs, resource accounting and amortized analysis. We now connect those theoretical foundations to actual software execution.

This lesson concludes **Phase 02 — Discrete Mathematics & Complexity Analysis**, following our 16-section learning standard with standalone C# implementations only.

## **1.1 Why benchmarking matters**

Consider two algorithms:

\\[ T_A(n)=100n \\]

\\[ T_B(n)=n^2 \\]

Algorithm A has linear complexity, while Algorithm B has quadratic complexity.

Nevertheless, Algorithm B performs less modeled work for sufficiently small inputs.

Linear: 100nQuadratic: n²

015K30K45K050100150200

The crossover point is:

\\[ 100n=n^2 \\]

For positive \\(n\\):

\\[ n=100 \\]

Therefore:

- Below 100 elements, Algorithm B performs less modeled work.
- At 100 elements, both perform equal modeled work.
- Above 100 elements, Algorithm A performs less modeled work.

This illustrates why asymptotic complexity alone cannot predict actual performance at every input size.

## **1.2 Learning objectives**

By the end of this lesson, you will understand:

| Domain                   | Technical objectives                                      |
| ------------------------ | --------------------------------------------------------- |
| Measurement fundamentals | Wall-clock time, CPU time, throughput, latency            |
| Runtime architecture     | JIT, tiered compilation, garbage collection               |
| Measurement instruments  | Stopwatch, hardware counters, BenchmarkDotNet             |
| Statistics               | Mean, median, variance, percentiles, confidence intervals |
| Experimental design      | Warmup, repetitions, controlled variables                 |
| Complexity validation    | Scaling ratios, empirical growth exponents                |
| Memory performance       | Allocations, cache locality, memory bandwidth             |
| C# engineering           | Standalone benchmark harnesses                            |
| Production engineering   | Reproducible performance regression experiments           |

## **1.3 Prerequisites**

This lesson integrates the preceding foundations:

| Lesson | Required foundation                    |
| ------ | -------------------------------------- |
| 005    | Algorithm correctness and invariants   |
| 007    | Testing, debugging and edge conditions |
| 009    | Discrete mathematics                   |
| 011    | Asymptotic time complexity             |
| 012    | Space complexity                       |
| 014    | Mathematical proof techniques          |
| 015    | Amortized and expected analysis        |

The central principle throughout this lesson is:

**Establish correctness first, analyze complexity second, measure performance third, and optimize using evidence.**

# **02 — Fundamental Concepts and Terminology**

## **2.1 What is a benchmark?**

A benchmark is a repeatable experiment that evaluates a specified workload using defined performance metrics.

Formally, an observed measurement can be modeled as:

\\[ Y=f(A,I,E,C)+\varepsilon \\]

where:

- \\(A\\): algorithm or implementation.
- \\(I\\): input and its distribution.
- \\(E\\): execution environment.
- \\(C\\): runtime configuration.
- \\(\varepsilon\\): measurement noise.
- \\(Y\\): observed performance.

A benchmark result is not an intrinsic property of an algorithm alone.

The same C# implementation may perform differently on different processors, runtime versions, input distributions and garbage collection configurations.

## **2.2 Types of benchmarking**

| Type                 | Scope                     | Example                            |
| -------------------- | ------------------------- | ---------------------------------- |
| Microbenchmark       | Small operation           | Array indexing                     |
| Component benchmark  | Individual subsystem      | Hash-table lookup                  |
| Macrobenchmark       | Complete workflow         | Transaction reconciliation         |
| Load benchmark       | Concurrent workload       | 10,000 requests per second         |
| Stress benchmark     | Beyond normal capacity    | Saturating a transaction processor |
| Soak benchmark       | Extended duration         | Continuous processing for 24 hours |
| Regression benchmark | Comparison across changes | Previous versus new implementation |

Our DSA laboratories primarily use microbenchmarks and component benchmarks.

## **2.3 Wall-clock time versus CPU time**

Wall-clock time measures elapsed real time between two observations.

\\[ T\_{\text{wall}}=t\_{\text{end}}-t\_{\text{start}} \\]

CPU time measures processor execution time attributed to a process or thread.

For a single-threaded workload:

\\[ T\_{\text{wall}}\approx T\_{\text{CPU}}+T\_{\text{off-CPU}} \\]

Off-CPU time can include scheduling delays, blocking and sleeping.

### **Illustrative execution timeline**

CPU

Wait

CPU

Wall-clock time

# **10 ms**

CPU time

# **7 ms**

Off-CPU time

# **3 ms**

For multithreaded workloads, total process CPU time can exceed elapsed wall-clock time.

Four threads each executing for one second simultaneously can consume approximately four CPU-seconds in one second of elapsed time.

## **2.4 Latency and throughput**

Latency is the time required to complete an operation.

Throughput is the number of completed operations per unit of time.

\\[ X=\frac{N}{T} \\]

For 100,000 sequential operations completed in 50 milliseconds:

\\[ X=\frac{100000}{0.05} =2,000,000\text{ operations/s} \\]

Mean elapsed time per operation:

\\[ \bar T=\frac{0.05}{100000} =500\text{ ns} \\]

The reciprocal relationship applies to this sequential batch model. Concurrent systems require additional consideration of in-flight work.

### **Latency and throughput calculator**

Completed operations

Elapsed milliseconds

Throughput

# **2,000,000**

operations/second

Mean elapsed cost

# **500**

nanoseconds/operation

## **2.5 Measurement terminology**

| Term            | Meaning                                                       |
| --------------- | ------------------------------------------------------------- |
| Accuracy        | Closeness to the quantity being measured                      |
| Precision       | Consistency or spread of repeated measurements                |
| Resolution      | Smallest distinguishable measurement increment                |
| Overhead        | Work introduced by measurement itself                         |
| Noise           | Uncontrolled variation in observations                        |
| Bias            | Systematic distortion of results                              |
| Warmup          | Preliminary execution before measurement                      |
| Iteration       | A defined measurement execution                               |
| Baseline        | Reference implementation or configuration                     |
| Reproducibility | Ability to recreate an experiment under documented conditions |

A timer can have high nominal resolution while the overall experiment remains noisy or biased.

# **03 — Mathematical Foundations of Benchmarking**

## **3.1 Measurement as a random variable**

Suppose we execute the same algorithm on the same input \\(m\\) times.

The observed execution times are:

\\[ X=\\{x_1,x_2,\ldots,x_m\\} \\]

Even if the algorithm performs exactly the same logical operations, its elapsed execution time may vary.

A simplified additive model is:

\\[ X_i=T\_{\text{algorithm}}+O_i+\varepsilon_i \\]

where \\(O_i\\) represents runtime and measurement overhead, and \\(\varepsilon_i\\) represents other variation.

In practice, runtime overhead can also interact with the algorithm rather than being purely additive.

## **3.2 Arithmetic mean**

The sample mean is:

\\[ \bar x=\frac1m\sum\_{i=1}^{m}x_i \\]

Consider ten synthetic benchmark observations, measured in milliseconds:

```plaintext
10, 11, 10, 12, 11, 10, 13, 11, 12, 50
```

The total is:

\\[ \sum x_i=150 \\]

Therefore:

\\[ \bar x=15\text{ ms} \\]

However, nine observations are between 10 and 13 milliseconds.

One unusually expensive observation significantly increases the mean.

## **3.3 Median**

First sort the observations:

```plaintext
10, 10, 10, 11, 11, 11, 12, 12, 13, 50
```

For an even sample count:

\\[ \operatorname{Median}(X) = \frac{x\_{(m/2)}+x\_{(m/2+1)}}2 \\]

Therefore:

\\[ \operatorname{Median}(X)=11 \\]

0 ms15 ms30 ms45 ms60 ms12345678910

| Statistic | Result |
| --------- | ------ |
| Minimum   | 10 ms  |
| Median    | 11 ms  |
| Mean      | 15 ms  |
| Maximum   | 50 ms  |

The median is more resistant to isolated extreme observations, but those observations may still represent genuine production costs.

## **3.4 Variance and standard deviation**

Population variance:

\\[ \sigma^2= \frac1m\sum\_{i=1}^{m}(x_i-\mu)^2 \\]

Sample variance:

\\[ s^2= \frac1{m-1}\sum\_{i=1}^{m}(x_i-\bar x)^2 \\]

For the preceding measurements:

\\[ \sum\_{i=1}^{10}(x_i-15)^2=1370 \\]

Therefore:

\\[ s^2=\frac{1370}{9}\approx152.222 \\]

\\[ s=\sqrt{152.222}\approx12.338\text{ ms} \\]

The standard deviation is large relative to the mean because of the 50 ms observation.

## **3.5 Coefficient of variation**

The coefficient of variation expresses standard deviation relative to the mean.

\\[ CV=\frac{s}{\bar x} \\]

Expressed as a percentage:

\\[ CV\_{\\%}=100\frac{s}{\bar x} \\]

For our example:

\\[ CV\_{\\%}\approx82.25\\% \\]

This indicates substantial variability.

There is no universal acceptable CV threshold. The appropriate threshold depends on the workload, measurement objective and environment.

## **3.6 Interactive statistical analyzer**

### **Benchmark statistics calculator**

Enter nonnegative execution times separated by commas or spaces.

10, 11, 10, 12, 11, 10, 13, 11, 12, 50

Samples

# **10**

Mean

# **15.000**

Median

# **11.000**

Std. deviation

# **12.338**

p95

# **33.350**

p99

# **46.670**

Minimum

## **10**

Maximum

## **50**

CV

## **82.25%**

Dashed line: arithmetic mean. Percentiles use linear interpolation with index (n − 1)p.

## **3.7 Percentiles and quantiles**

A percentile describes a position within a distribution.

For the nearest-rank definition:

\\[ Q(p)=x\_{(\lceil pm\rceil)} \\]

where \\(0\<p\leq1\\).

For linear interpolation, using zero-based sorted indices:

\\[ h=(m-1)p \\]

\\[ j=\lfloor h\rfloor \\]

\\[ Q(p)=x_j+(h-j)(x\_{\lceil h\rceil}-x_j) \\]

Different quantile definitions can produce different results, particularly with small samples.

For the ten-observation example:

| Percentile | Nearest rank | Linear interpolation |
| ---------- | ------------ | -------------------- |
| p50        | 11           | 11                   |
| p90        | 13           | 16.7                 |
| p95        | 50           | 33.35                |
| p99        | 50           | 46.67                |

Neither definition creates information that was not collected.

Ten measurements are insufficient to characterize rare p99.9 behavior reliably.

## **3.8 Standard error and confidence intervals**

Under independent, identically distributed observations with finite variance:

\\[ SE(\bar X)=\frac{s}{\sqrt m} \\]

An approximate confidence interval for the population mean is:

\\[ \bar x\pm t\_{1-\alpha/2,m-1} \frac{s}{\sqrt m} \\]

For a large sample, the normal approximation is often expressed as:

\\[ \bar x\pm1.96\frac{s}{\sqrt m} \\]

Important limitations:

- Consecutive benchmark measurements may be correlated.
- JIT transitions can make the distribution nonstationary.
- GC events may produce heavy-tailed distributions.
- More samples reduce random sampling uncertainty but do not eliminate systematic bias.

## **3.9 Outlier detection**

The interquartile range is:

\\[ IQR=Q_3-Q_1 \\]

Tukey's conventional fences are:

\\[ L=Q_1-1.5IQR \\]

\\[ U=Q_3+1.5IQR \\]

Observations outside these fences are candidates for investigation.

They should not automatically be deleted.

For example, a 50 ms observation caused by garbage collection may be precisely the performance behavior that a banking application needs to understand.

# **04 — Internal Architecture and Runtime Execution**

## **4.1 C# execution pipeline**

**C# source code**

Program.cs

**Roslyn compiler**

Syntax, semantic analysis and IL generation

**Managed assembly**

CIL instructions and metadata

**.NET runtime / CoreCLR**

Assembly loading and method resolution

**RyuJIT compiler**

Native code generation and optimization

**Processor**

Instructions, registers, caches and memory

A benchmark written in C# measures the resulting native execution, not simply the number of C# statements.

The runtime may transform the program substantially before the processor executes it.

## **4.2 Just-in-time compilation**

JIT compilation converts intermediate language into native machine instructions.

Common optimizations include:

| Optimization             | Purpose                                                        |
| ------------------------ | -------------------------------------------------------------- |
| Method inlining          | Eliminate method-call overhead and expose further optimization |
| Constant folding         | Evaluate known expressions during compilation                  |
| Dead-code elimination    | Remove computations without observable effects                 |
| Bounds-check elimination | Remove redundant array bounds checks                           |
| Register allocation      | Keep frequently used values in registers                       |
| Devirtualization         | Replace eligible virtual calls with direct calls               |
| Loop optimization        | Reduce repeated loop overhead                                  |
| SIMD optimization        | Process multiple values with vector instructions               |

These optimizations can change the relationship between theoretical operation counts and measured time.

## **4.3 Tiered compilation**

Modern .NET runtimes can compile methods at different optimization tiers.

A simplified model is:

```plaintext
First method invocation
        │
        ▼
Initial native compilation
        │
        ▼
Method executes repeatedly
        │
        ▼
Runtime gathers execution information
        │
        ▼
Optimized native compilation
        │
        ▼
Later invocations use optimized code
```

Dynamic profile-guided optimization can use observed runtime behavior to guide later compilation.

Consequently, early iterations may not represent steady-state performance.

0 ms10 ms20 ms30 ms40 ms123456789101112

Synthetic illustration of warmup and optimization transitions, not an actual .NET measurement.

Warmup helps reduce startup effects, but no fixed number of warmup iterations guarantees that every runtime transition has completed.

## **4.4 Debug versus Release**

| Characteristic        | Debug build                                  | Release build     |
| --------------------- | -------------------------------------------- | ----------------- |
| Compiler optimization | Typically reduced                            | Typically enabled |
| Debugging experience  | Prioritized                                  | Secondary         |
| Variable lifetime     | May be extended                              | May be optimized  |
| Assertions            | Often enabled                                | Often excluded    |
| Benchmark suitability | Usually unsuitable for production comparison | Preferred         |

Run ordinary performance experiments using:

```bash
dotnet run -c Release
```

A Release build does not mean every optimization is guaranteed.

Runtime configuration, debugger attachment and JIT settings also matter.

## **4.5 CPU memory hierarchy**

An array scan often benefits from spatial locality because adjacent elements occupy adjacent memory locations.

A linked structure may require pointer chasing across unrelated memory locations.

Both can have linear complexity:

\\[ T\_{\text{array}}(n)=\Theta(n) \\]

\\[ T\_{\text{linked}}(n)=\Theta(n) \\]

Yet their actual execution times may differ considerably.

## **4.6 Cache-line accounting**

Assume an illustrative machine with 64-byte cache lines.

An `int` occupies four bytes.

The number of integers per cache line is:

\\[ \frac{64}{4}=16 \\]

Scanning one million contiguous integers touches approximately:

\\[ \frac{1,000,000}{16}=62,500 \\]

cache lines, ignoring alignment effects.

For a randomly linked representation, a traversal might touch substantially more distinct cache lines.

Actual cache behavior depends on hardware, allocation layout, prefetching and cache residency.

## **4.7 Garbage collection**

The managed heap introduces allocation and reclamation costs.

```plaintext
Allocate objects
      │
      ▼
Managed heap occupancy increases
      │
      ▼
GC trigger conditions reached
      │
      ▼
Trace reachable objects
      │
      ▼
Reclaim and possibly compact memory
```

.NET's generational GC distinguishes short-lived and longer-lived objects using generations.

Relevant benchmark metrics include:

- Allocated bytes per operation.
- Generation 0, 1 and 2 collection counts.
- GC pause duration.
- Live heap size.
- Peak memory.
- Large-object allocations.

Allocated bytes and retained memory are not interchangeable.

An algorithm can allocate one gigabyte cumulatively while retaining only a small fraction at any particular instant.

# **05 — Benchmarking Mechanics and Execution Diagrams**

## **5.1 Stopwatch architecture**

C# provides the `System.Diagnostics.Stopwatch` class.

```csharp
using System.Diagnostics;

long start = Stopwatch.GetTimestamp();

// Workload

long end = Stopwatch.GetTimestamp();

double seconds =
    (end - start) / (double)Stopwatch.Frequency;
```

The timestamp frequency specifies the number of timer ticks per second.

\\[ T\_{\text{seconds}}= \frac{\Delta\text{ticks}}{f} \\]

For nanoseconds:

\\[ T\_{\text{ns}}= \frac{\Delta\text{ticks}}{f}\times10^9 \\]

The underlying timestamp mechanism is platform-dependent.

`Stopwatch.Frequency` should not be interpreted as the CPU clock frequency.

## **5.2 Timer resolution versus measurement overhead**

Suppose a hypothetical timer has frequency:

\\[ f=10^7\text{ ticks/s} \\]

Its nominal tick period is:

\\[ \frac1{10^7}=100\text{ ns} \\]

This does not establish that a 100 ns operation can be measured accurately in isolation.

Reading the timer, executing surrounding instructions and scheduling interference all contribute uncertainty.

## **5.3 Batch measurements**

Instead of timing one extremely short operation, execute it repeatedly within a single measurement interval.

```plaintext
Read timer
    │
    ▼
Execute operation 1
Execute operation 2
Execute operation 3
...
Execute operation K
    │
    ▼
Read timer
```

The estimated mean elapsed cost is:

\\[ \bar t=\frac{T\_{\text{batch}}}{K} \\]

If total timer overhead is \\(h\\), a simplified model is:

\\[ T\_{\text{batch}}=Kt+h \\]

Therefore:

\\[ \bar t=t+\frac hK \\]

Increasing \\(K\\) reduces the relative influence of fixed measurement overhead.

However, batching can change cache behavior and may not represent isolated request latency.

## **5.4 Complete benchmark lifecycle**

1

Define workload and measurement contract

2

Generate deterministic input

3

Validate implementation correctness

4

Initialize runtime and perform warmup

5

Calibrate operations per measurement

6

Collect repeated timing and allocation samples

7

Calculate statistics and scaling ratios

8

Investigate noise and document limitations

## **5.5 BenchmarkDotNet architecture**

BenchmarkDotNet automates many aspects of reliable .NET benchmarking.

Its conceptual execution pipeline is:

```plaintext
Benchmark declaration
        │
        ▼
Discover benchmark methods and parameters
        │
        ▼
Generate and build benchmark executable
        │
        ▼
Launch benchmark process
        │
        ▼
Pilot / calibration iterations
        │
        ▼
Warmup iterations
        │
        ▼
Actual measurement iterations
        │
        ▼
Statistical analysis
        │
        ▼
Reports and diagnostic results
```

Exact execution stages depend on the selected BenchmarkDotNet job, toolchain and version.

Important attributes include:

| Attribute                      | Purpose                                  |
| ------------------------------ | ---------------------------------------- |
| `[Benchmark]`                  | Identify benchmark method                |
| `[Benchmark(Baseline = true)]` | Establish comparison baseline            |
| `[Params]`                     | Define workload parameter values         |
| `[GlobalSetup]`                | Prepare benchmark state                  |
| `[GlobalCleanup]`              | Release benchmark state                  |
| `[MemoryDiagnoser]`            | Report managed allocation and GC metrics |
| `[DisassemblyDiagnoser]`       | Inspect generated machine code           |

# **06 — Step-by-Step Worked Examples**

## **6.1 Exact operation counts**

We compare four algorithms:

| Algorithm                                | Counted operation              | Exact count                                  |
| ---------------------------------------- | ------------------------------ | -------------------------------------------- |
| Linear scan                              | Element visits                 | \\(n\\)                                      |
| Binary search, missing key above maximum | Midpoint probes                | \\(\lfloor\log_2n\rfloor+1\\), for \\(n>0\\) |
| Merge sort, worst case at powers of two  | Key comparisons                | \\(n\log_2n-n+1\\)                           |
| Pair enumeration                         | Distinct unordered index pairs | \\(n(n-1)/2\\)                               |

These are algorithm-specific units. Comparing them does not establish that each unit takes equal physical time.

## **6.2 Complexity growth**

Linearn log₂ nPair enumeration

02.5K5K7.5K10K8386898128

For 1,024 elements:

\\[ C\_{\text{linear}}=1024 \\]

\\[ C\_{\text{binary}}=11 \\]

\\[ C\_{\text{merge,worst}}=9217 \\]

\\[ C\_{\text{pairs}}=523776 \\]

## **6.3 Scaling ratio**

Define:

\\[ R(n)=\frac{T(2n)}{T(n)} \\]

For a power-law complexity model:

\\[ T(n)=cn^k \\]

Then:

\\[ R(n)=\frac{c(2n)^k}{cn^k}=2^k \\]

Thus:

| Complexity   | Expected scaling ratio  |
| ------------ | ----------------------- |
| Constant     | 1                       |
| Logarithmic  | Approaches 1            |
| Linear       | 2                       |
| Linearithmic | Approaches 2 from above |
| Quadratic    | 4                       |
| Cubic        | 8                       |

For linearithmic complexity:

\\[ \begin{aligned} R(n) &=\frac{2n\log_2(2n)}{n\log_2n}\\\ &=2\left(1+\frac1{\log_2n}\right) \end{aligned} \\]

At \\(n=1024\\):

\\[ R(1024)=2.2 \\]

## **6.4 Empirical complexity exponent**

If measured performance approximately follows a power law:

\\[ T(n)\approx cn^k \\]

then:

\\[ k\approx\log_2\left(\frac{T(2n)}{T(n)}\right) \\]

More generally:

\\[ \hat k= \frac{\ln(T_2/T_1)}{\ln(n_2/n_1)} \\]

### **Empirical complexity calculator**

Initial input size

New input size

Initial execution time

New execution time

Time scaling ratio

# **4.000×**

Estimated exponent

# **2.000**

Two-point estimate only. It cannot prove an asymptotic complexity class.

## **6.5 Multi-point regression**

A more robust approach uses several input sizes.

Assume:

\\[ T(n)=cn^k \\]

Taking logarithms:

\\[ \ln T=\ln c+k\ln n \\]

Define:

\\[ x_i=\ln n_i,\qquad y_i=\ln T_i \\]

The least-squares slope is:

\\[ \hat k= \frac{\sum_i(x_i-\bar x)(y_i-\bar y)} {\sum_i(x_i-\bar x)^2} \\]

This estimates the observed power-law exponent over the measured range.

It still does not establish a formal complexity proof.

# **07 — Correctness Proofs and Benchmark Invariants**

## **7.1 Correctness precedes performance**

A faster incorrect algorithm is not an optimization.

Suppose a banking transaction reconciliation algorithm must calculate:

\\[ S=\sum\_{i=0}^{n-1}a_i \\]

An implementation that accidentally skips the final element may benchmark faster, but violates the specification.

The benchmark must verify:

\\[ A\_{\text{baseline}}(I)=A\_{\text{candidate}}(I) \\]

for the tested inputs and relevant output contract.

## **7.2 Linear scan invariant**

For a summation algorithm:

```csharp
long sum = 0;

for (int i = 0; i < data.Length; i++)
    sum += data[i];
```

The loop invariant is:

\\[ \text{sum}=\sum\_{j=0}^{i-1}a_j \\]

Initialization:

\\[ i=0,\quad\text{sum}=0 \\]

Maintenance:

\\[ \text{sum}'=\text{sum}+a_i \\]

Termination:

\\[ i=n \\]

Therefore:

\\[ \text{sum}=\sum\_{j=0}^{n-1}a_j \\]

This proof assumes representable intermediate arithmetic or an explicitly defined overflow policy.

## **7.3 Binary-search invariant**

For an ascending sorted array, maintain the candidate interval:

\\[ [low,high] \\]

If the target exists and has not been found, at least one matching index remains inside this interval.

At every unsuccessful iteration, the interval strictly decreases.

Therefore, the algorithm terminates.

The worst-case recurrence is:

\\[ T(n)=T(\lfloor n/2\rfloor)+\Theta(1) \\]

Hence:

\\[ T(n)=\Theta(\log n) \\]

## **7.4 Pair enumeration proof**

Consider:

```csharp
for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
        Process(i, j);
```

The algorithm enumerates every pair satisfying:

\\[ 0\leq i\<j\<n \\]

exactly once.

The total count is:

\\[ \sum\_{i=0}^{n-1}(n-i-1) \\]

\\[ =\sum\_{k=0}^{n-1}k \\]

\\[ =\frac{n(n-1)}2 \\]

Thus:

\\[ T(n)=\Theta(n^2) \\]

assuming constant-time pair processing.

## **7.5 Benchmark correctness invariants**

| Invariant              | Requirement                                                         |
| ---------------------- | ------------------------------------------------------------------- |
| Input equivalence      | Compared implementations receive equivalent inputs                  |
| Output equivalence     | Results satisfy the same contract                                   |
| Workload stability     | Timed iterations do not unintentionally change subsequent workloads |
| Measurement scope      | Setup and cleanup are consistently included or excluded             |
| Observable computation | Results are consumed so work is not trivially eliminated            |
| Arithmetic safety      | Counters and checksums do not silently overflow                     |
| Reproducibility        | Seeds, input sizes and runtime settings are recorded                |

For mutating algorithms such as sorting, reusing an already sorted array can invalidate a benchmark intended to measure random-input sorting.

# **08 — Time and Space Complexity Analysis**

## **8.1 Theoretical versus empirical complexity**

Theoretical complexity describes how required computational resources grow.

Empirical complexity describes observed scaling over a finite measurement range.

These are related but not identical.

A useful performance model is:

\\[ T(n)=a+bn+cn\log n+dn^2 \\]

where:

- \\(a\\): fixed overhead.
- \\(bn\\): linear work.
- \\(cn\log n\\): linearithmic work.
- \\(dn^2\\): quadratic work.

The dominant observed term may change with input size.

## **8.2 Fixed overhead distortion**

Consider:

\\[ T(n)=1000+n \\]

The underlying algorithm is linear.

But at \\(n=100\\):

\\[ R(100)=\frac{1200}{1100}\approx1.091 \\]

At \\(n=100000\\):

\\[ R(100000)=\frac{201000}{101000}\approx1.990 \\]

Small workloads can appear nearly constant-time because fixed overhead dominates.

## **8.3 Analytical complexity comparison**

| Input size | Binary-search worst probes | Linear visits | Merge-sort worst comparisons | Pair enumeration |
| ---------- | -------------------------- | ------------- | ---------------------------- | ---------------- |
| 256        | 9                          | 256           | 1,793                        | 32,640           |
| 512        | 10                         | 512           | 4,097                        | 130,816          |
| 1,024      | 11                         | 1,024         | 9,217                        | 523,776          |
| 2,048      | 12                         | 2,048         | 20,481                       | 2,096,128        |
| 4,096      | 13                         | 4,096         | 45,057                       | 8,386,560        |

These are analytically derived operation counts.

## **8.4 Space complexity and allocations**

| Algorithm                               | Auxiliary space              | Allocation behavior                   |
| --------------------------------------- | ---------------------------- | ------------------------------------- |
| Iterative binary search                 | \\(\Theta(1)\\)              | No required per-search allocation     |
| Linear summation                        | \\(\Theta(1)\\)              | No required per-scan allocation       |
| Merge sort                              | \\(\Theta(n)\\)              | Temporary merge buffer                |
| Pair enumeration without output storage | \\(\Theta(1)\\)              | No required pair collection           |
| Materialized pair enumeration           | \\(\Theta(n^2)\\) worst case | Output collection grows quadratically |

A benchmark must distinguish input storage, auxiliary storage, output storage and cumulative allocations.

# **09 — Standalone C# Implementation: Custom Benchmark Engine**

We will build a standalone benchmark harness using only the .NET standard library.

It measures four algorithm families, validates their results, performs warmup and calibration, records repeated samples and reports elapsed time and allocation statistics.

## **9.1 Complete&#x20;**`Program.cs`

Target .NET 8 or later.

```csharp
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;

public readonly record struct Sample(
    double NanosecondsPerOperation,
    double BytesPerOperation);

public static class Algorithms
{
    public static long LinearSum(int[] data)
    {
        long sum = 0;

        foreach (int value in data)
            sum += value;

        return sum;
    }

    public static int BinarySearch(
        int[] data, int target)
    {
        int low = 0;
        int high = data.Length - 1;

        while (low <= high)
        {
            int mid = low + (high - low) / 2;
            int value = data[mid];

            if (value == target)
                return mid;

            if (value < target)
                low = mid + 1;
            else
                high = mid - 1;
        }

        return -1;
    }

    public static long PairCount(
        int[] data, long target)
    {
        long count = 0;

        for (int i = 0; i < data.Length; i++)
        {
            for (int j = i + 1;
                 j < data.Length; j++)
            {
                if ((long)data[i] + data[j] == target)
                    count++;
            }
        }

        return count;
    }

    public static long MergeSortChecksum(int[] source)
    {
        int[] data = (int[])source.Clone();
        int[] buffer = new int[data.Length];

        Sort(data, buffer, 0, data.Length);

        return Checksum(data);
    }

    public static long Checksum(int[] data)
    {
        long hash = 17;

        unchecked
        {
            foreach (int value in data)
                hash = hash * 31 + value;
        }

        return hash;
    }

    private static void Sort(
        int[] data, int[] buffer,
        int left, int right)
    {
        if (right - left <= 1)
            return;

        int mid = left + (right - left) / 2;

        Sort(data, buffer, left, mid);
        Sort(data, buffer, mid, right);

        int i = left;
        int j = mid;
        int k = left;

        while (i < mid && j < right)
        {
            buffer[k++] = data[i] <= data[j]
                ? data[i++]
                : data[j++];
        }

        while (i < mid)
            buffer[k++] = data[i++];

        while (j < right)
            buffer[k++] = data[j++];

        Array.Copy(
            buffer, left,
            data, left,
            right - left);
    }
}

public static class Statistics
{
    public static double Mean(double[] values)
    {
        double sum = 0;

        foreach (double value in values)
            sum += value;

        return sum / values.Length;
    }

    public static double StandardDeviation(
        double[] values)
    {
        if (values.Length < 2)
            return double.NaN;

        double mean = Mean(values);
        double squared = 0;

        foreach (double value in values)
        {
            double delta = value - mean;
            squared += delta * delta;
        }

        return Math.Sqrt(
            squared / (values.Length - 1));
    }

    public static double Quantile(
        double[] values, double p)
    {
        if (values.Length == 0 ||
            p < 0 || p > 1)
            throw new ArgumentOutOfRangeException();

        double[] sorted = (double[])values.Clone();

        Array.Sort(sorted);

        double h = (sorted.Length - 1) * p;
        int lower = (int)Math.Floor(h);
        int upper = (int)Math.Ceiling(h);

        return sorted[lower] +
            (h - lower) *
            (sorted[upper] - sorted[lower]);
    }
}

public static class BenchmarkEngine
{
    private static long _sink;

    public static Sample Measure(
        Func<long> workload,
        int repetitions)
    {
        long allocatedBefore =
            GC.GetAllocatedBytesForCurrentThread();

        long start = Stopwatch.GetTimestamp();

        long checksum = 0;

        for (int i = 0; i < repetitions; i++)
        {
            unchecked
            {
                checksum += workload();
            }
        }

        long end = Stopwatch.GetTimestamp();

        long allocatedAfter =
            GC.GetAllocatedBytesForCurrentThread();

        Volatile.Write(ref _sink, checksum);

        double ns =
            (end - start) * 1_000_000_000.0 /
            Stopwatch.Frequency;

        return new Sample(
            ns / repetitions,
            (allocatedAfter - allocatedBefore)
                / (double)repetitions);
    }

    public static int Calibrate(
        Func<long> workload)
    {
        const double targetNs = 50_000_000;
        const int maximum = 1_048_576;

        int repetitions = 1;

        while (true)
        {
            Sample sample =
                Measure(workload, repetitions);

            double batchNs =
                sample.NanosecondsPerOperation *
                repetitions;

            if (batchNs >= targetNs ||
                repetitions >= maximum)
                return repetitions;

            repetitions *= 2;
        }
    }

    public static double Run(
        string name, Func<long> workload)
    {
        // Preliminary warmup.
        for (int i = 0; i < 10; i++)
            Volatile.Write(ref _sink, workload());

        int repetitions = Calibrate(workload);

        // Batch warmup.
        for (int i = 0; i < 3; i++)
            Measure(workload, repetitions);

        const int samples = 15;

        var times = new double[samples];
        var allocations = new double[samples];

        int gen0 = GC.CollectionCount(0);
        int gen1 = GC.CollectionCount(1);
        int gen2 = GC.CollectionCount(2);

        for (int i = 0; i < samples; i++)
        {
            Sample sample =
                Measure(workload, repetitions);

            times[i] =
                sample.NanosecondsPerOperation;

            allocations[i] =
                sample.BytesPerOperation;
        }

        int delta0 = GC.CollectionCount(0) - gen0;
        int delta1 = GC.CollectionCount(1) - gen1;
        int delta2 = GC.CollectionCount(2) - gen2;

        double mean = Statistics.Mean(times);
        double median = Statistics.Quantile(times, 0.5);
        double sd = Statistics.StandardDeviation(times);

        Console.WriteLine($"\n{name}");
        Console.WriteLine($"Batch size: {repetitions}");
        Console.WriteLine($"Mean ns/op: {mean:F3}");
        Console.WriteLine($"Median ns/op: {median:F3}");
        Console.WriteLine($"SD ns/op: {sd:F3}");

        Console.WriteLine(
            $"CV: {100 * sd / mean:F2}%");

        Console.WriteLine(
            $"p95 batch mean: " +
            $"{Statistics.Quantile(times, 0.95):F3}");

        Console.WriteLine(
            $"Mean bytes/op: " +
            $"{Statistics.Mean(allocations):F3}");

        Console.WriteLine(
            $"GC counts: {delta0}/{delta1}/{delta2}");

        Console.WriteLine(
            "Raw ns/op samples: " +
            string.Join(", ", times));

        return median;
    }
}

public static class Program
{
    private static void Require(
        bool condition, string message)
    {
        if (!condition)
            throw new InvalidOperationException(message);
    }

    public static void Main()
    {
        PrintEnvironment();
        Validate();

        var previous =
            new Dictionary<string, (int N, double Time)>();

        foreach (int n in new[]
                 { 256, 512, 1024, 2048, 4096 })
        {
            var random = new Random(16016);

            var unsorted = new int[n];

            for (int i = 0; i < n; i++)
                unsorted[i] = random.Next(-1000, 1001);

            var sorted = (int[])unsorted.Clone();
            Array.Sort(sorted);

            Run("LinearSum", n,
                () => Algorithms.LinearSum(unsorted),
                previous);

            Run("BinarySearch", n,
                () => Algorithms.BinarySearch(
                    sorted, 1001),
                previous);

            Run("MergeSort", n,
                () => Algorithms.MergeSortChecksum(
                    unsorted),
                previous);

            Run("PairCount", n,
                () => Algorithms.PairCount(
                    unsorted, 0),
                previous);
        }
    }

    private static void Run(
        string name, int n,
        Func<long> workload,
        Dictionary<string, (int N, double Time)> previous)
    {
        double median = BenchmarkEngine.Run(
            $"{name}, n={n}", workload);

        if (previous.TryGetValue(name, out var old) &&
            old.Time > 0 && median > 0)
        {
            double ratio = median / old.Time;

            double exponent =
                Math.Log(ratio) /
                Math.Log((double)n / old.N);

            Console.WriteLine(
                $"Scaling ratio: {ratio:F4}");

            Console.WriteLine(
                $"Local exponent: {exponent:F4}");
        }

        previous[name] = (n, median);
    }

    private static void Validate()
    {
        var random = new Random(42);

        for (int trial = 0; trial < 1000; trial++)
        {
            int n = random.Next(0, 65);
            var data = new int[n];

            for (int i = 0; i < n; i++)
                data[i] = random.Next(-20, 21);

            long expectedSum = 0;

            foreach (int value in data)
                expectedSum += value;

            Require(
                Algorithms.LinearSum(data) == expectedSum,
                "Sum mismatch");

            var sorted = (int[])data.Clone();
            Array.Sort(sorted);

            Require(
                Algorithms.MergeSortChecksum(data) ==
                Algorithms.Checksum(sorted),
                "Sort checksum mismatch");

            for (int target = -22;
                 target <= 22; target++)
            {
                int result =
                    Algorithms.BinarySearch(sorted, target);

                bool exists =
                    Array.IndexOf(sorted, target) >= 0;

                Require(
                    result == -1
                        ? !exists
                        : result >= 0 &&
                          result < sorted.Length &&
                          sorted[result] == target,
                    "Binary search mismatch");
            }

            long orderedPairs = 0;

            for (int i = 0; i < n; i++)
            {
                for (int j = 0; j < n; j++)
                {
                    if (i != j &&
                        (long)data[i] + data[j] == 0)
                        orderedPairs++;
                }
            }

            Require(
                Algorithms.PairCount(data, 0) ==
                orderedPairs / 2,
                "Pair count mismatch");
        }

        Console.WriteLine(
            "Deterministic validation completed.");
    }

    private static void PrintEnvironment()
    {
        Console.WriteLine(
            RuntimeInformation.FrameworkDescription);

        Console.WriteLine(
            RuntimeInformation.OSDescription);

        Console.WriteLine(
            RuntimeInformation.ProcessArchitecture);

        Console.WriteLine(
            $"Logical processors: " +
            $"{Environment.ProcessorCount}");

        Console.WriteLine(
            $"Timer frequency: {Stopwatch.Frequency}");

        Console.WriteLine(
            $"High-resolution timer: " +
            $"{Stopwatch.IsHighResolution}");

        Console.WriteLine(
            $"Server GC: " +
            $"{System.Runtime.GCSettings.IsServerGC}");
    }
}
```

## **9.2 Running the benchmark**

```bash
dotnet new console -n ComplexityLab
cd ComplexityLab
```

Replace `Program.cs` with the implementation.

```bash
dotnet build -c Release
dotnet run -c Release --no-build
```

## **9.3 Measurement contract**

| Configuration        | Value                                      |
| -------------------- | ------------------------------------------ |
| Input sizes          | 256 through 4,096                          |
| Input generation     | Seeded pseudorandom integers               |
| Preliminary warmup   | 10 invocations                             |
| Calibration target   | Approximately 50 ms minimum batch duration |
| Batch warmup         | 3 batches                                  |
| Measured samples     | 15 batches                                 |
| Timing unit          | Nanoseconds per workload invocation        |
| Allocation metric    | Current-thread allocated bytes             |
| Correctness precheck | 1,000 seeded test cases                    |
| Scaling analysis     | Adjacent input-size ratios                 |

## **9.4 Important limitations**

The custom engine includes delegate invocation, checksum accumulation and loop overhead in its timed measurements.

The merge-sort benchmark also includes input cloning, buffer allocation and checksum calculation.

The reported p95 describes the distribution of **batch-average execution times**, not the p95 latency of individual operations.

Checksum equality is a useful regression check but is not a collision-free proof of sorted-output equality. A production test suite should compare the complete sorted arrays.

The custom harness is educational and does not replace BenchmarkDotNet's more sophisticated measurement machinery.

# **10 — Standalone C# Implementation: BenchmarkDotNet**

This section replaces the former Python implementation section in our lesson standard.

## **10.1 Installation**

```bash
dotnet new console -n BenchmarkDotNetLab
cd BenchmarkDotNetLab

dotnet add package BenchmarkDotNet
```

Record the resolved package version in the project file for reproducibility.

## **10.2 Linear search versus binary search**

Both implementations must satisfy the same membership-query contract.

Given a sorted array \\(A\\) and target \\(t\\), return:

\\[ \exists i:A_i=t \\]

```csharp
using System;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

public enum SearchScenario
{
    First,
    Middle,
    Last,
    Missing
}

[MemoryDiagnoser]
public class SearchBenchmarks
{
    [Params(128, 1024, 8192, 65536)]
    public int N { get; set; }

    [Params(
        SearchScenario.First,
        SearchScenario.Middle,
        SearchScenario.Last,
        SearchScenario.Missing)]
    public SearchScenario Scenario { get; set; }

    private int[] _data = null!;
    private int _target;

    [GlobalSetup]
    public void Setup()
    {
        _data = new int[N];

        for (int i = 0; i < N; i++)
            _data[i] = 2 * i;

        _target = Scenario switch
        {
            SearchScenario.First => _data[0],
            SearchScenario.Middle => _data[N / 2],
            SearchScenario.Last => _data[N - 1],
            SearchScenario.Missing => -1,
            _ => throw new InvalidOperationException()
        };

        bool expected =
            Array.IndexOf(_data, _target) >= 0;

        if (LinearSearch() != expected ||
            BinarySearch() != expected)
        {
            throw new InvalidOperationException(
                "Correctness precheck failed.");
        }
    }

    [Benchmark(Baseline = true)]
    public bool LinearSearch()
    {
        foreach (int value in _data)
        {
            if (value == _target)
                return true;
        }

        return false;
    }

    [Benchmark]
    public bool BinarySearch()
    {
        int low = 0;
        int high = _data.Length - 1;

        while (low <= high)
        {
            int mid = low + (high - low) / 2;

            int value = _data[mid];

            if (value == _target)
                return true;

            if (value < _target)
                low = mid + 1;
            else
                high = mid - 1;
        }

        return false;
    }

    [Benchmark]
    public bool LibraryBinarySearch()
    {
        return Array.BinarySearch(
            _data, _target) >= 0;
    }
}

public static class Program
{
    public static void Main(string[] args)
    {
        BenchmarkSwitcher
            .FromAssembly(typeof(Program).Assembly)
            .Run(args);
    }
}
```

Execute:

```bash
dotnet run -c Release -- --filter "*SearchBenchmarks*"
```

## **10.3 Expected analytical behavior**

| Scenario        | Linear search                       | Binary search           |
| --------------- | ----------------------------------- | ----------------------- |
| First element   | One comparison                      | Up to logarithmic work  |
| Middle element  | Approximately \\(n/2\\) comparisons | Usually very few probes |
| Last element    | \\(n\\) comparisons                 | Logarithmic work        |
| Missing element | \\(n\\) comparisons                 | Logarithmic work        |

Binary search is not guaranteed to outperform linear search for every individual query.

The first-element scenario demonstrates this directly.

## **10.4 Benchmarking allocation and capacity reservation**

Add the following independent benchmark class to the same application.

```csharp
using System.Collections.Generic;
using BenchmarkDotNet.Attributes;

[MemoryDiagnoser]
public class CapacityBenchmarks
{
    [Params(1000, 10000, 100000)]
    public int N { get; set; }

    [Benchmark(Baseline = true)]
    public long DefaultCapacity()
    {
        var list = new List<long>();

        for (int i = 0; i < N; i++)
            list.Add(i);

        return list.Count + list[N - 1];
    }

    [Benchmark]
    public long ReservedCapacity()
    {
        var list = new List<long>(N);

        for (int i = 0; i < N; i++)
            list.Add(i);

        return list.Count + list[N - 1];
    }

    [Benchmark]
    public long FixedArray()
    {
        var data = new long[N];

        for (int i = 0; i < N; i++)
            data[i] = i;

        return data.Length + data[N - 1];
    }
}
```

Run:

```bash
dotnet run -c Release -- --filter "*CapacityBenchmarks*"
```

This experiment connects Lesson 015's amortized analysis to real allocation and execution measurements.

## **10.5 Understanding BenchmarkDotNet reports**

| Column    | Interpretation                                                           |
| --------- | ------------------------------------------------------------------------ |
| Mean      | Estimated mean execution duration                                        |
| Error     | Reported confidence-interval half-width under the selected configuration |
| StdDev    | Standard deviation                                                       |
| Median    | Middle measured value, when included                                     |
| Ratio     | Relative performance against baseline                                    |
| Gen0      | Normalized generation-0 collection metric                                |
| Gen1      | Normalized generation-1 collection metric                                |
| Gen2      | Normalized generation-2 collection metric                                |
| Allocated | Managed bytes allocated per operation                                    |

For example, a time ratio of 0.25 indicates that the candidate takes approximately one-quarter of the baseline time under the measured workload.

No actual BenchmarkDotNet report is presented here because the .NET execution toolchain is unavailable in the current environment.

# **11 — Standard Library and Runtime Source-Code Investigation**

## **11.1&#x20;**`Stopwatch`**&#x20;implementation**

The conceptual implementation maintains:

```plaintext
Stopwatch
├── Accumulated elapsed ticks
├── Start timestamp
├── Running state
├── Timestamp frequency
└── Timestamp conversion logic
```

For an active stopwatch:

\\[ \text{elapsed ticks} = \text{accumulated ticks} + (\text{current timestamp}-\text{start timestamp}) \\]

Inspect the relevant source at:

[.NET 8 — Stopwatch.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Diagnostics/Stopwatch.cs?utm_source=chatgpt.com)

The platform-specific partial implementations are also relevant when investigating the underlying operating-system timer.

## **11.2 Timer-read experiment**

```csharp
using System;
using System.Diagnostics;

const int n = 1_000_000;

long start = Stopwatch.GetTimestamp();

long checksum = 0;

for (int i = 0; i < n; i++)
{
    unchecked
    {
        checksum ^= Stopwatch.GetTimestamp();
    }
}

long end = Stopwatch.GetTimestamp();

double ns =
    (end - start) * 1e9 /
    Stopwatch.Frequency;

Console.WriteLine(
    $"Average ns per iteration: {ns / n:F3}");

Console.WriteLine($"Checksum: {checksum}");
```

This measures timer reads together with loop and checksum overhead.

It does not isolate the exact cost of the timestamp instruction.

## **11.3 Array sorting internals**

The production .NET sorting implementation uses optimized sorting machinery, including introspective sorting for relevant generic array paths.

Conceptually:

```plaintext
Introspective sort
├── Partition-based sorting
├── Insertion sort for small partitions
└── Heapsort fallback at excessive recursion depth
```

The purpose is to combine strong practical performance with protection against pathological partitioning behavior.

Relevant source:

[.NET 8 — ArraySortHelper.cs](https://github.com/dotnet/runtime/blob/v8.0.0/src/libraries/System.Private.CoreLib/src/System/Collections/Generic/ArraySortHelper.cs?utm_source=chatgpt.com)

## **11.4 Allocation accounting APIs**

```csharp
long before =
    GC.GetAllocatedBytesForCurrentThread();

var data = new long[100_000];

long after =
    GC.GetAllocatedBytesForCurrentThread();

Console.WriteLine(after - before);

GC.KeepAlive(data);
```

The array's element payload is:

\\[ 100000\times8=800000\text{ bytes} \\]

Actual allocation also includes implementation-specific object headers and alignment.

The API measures allocations attributed to the current thread, not all memory used by the process.

## **11.5 Runtime source investigation targets**

| Component          | Source                                                                                                                             |
| ------------------ | ---------------------------------------------------------------------------------------------------------------------------------- |
| CoreCLR JIT        | [src/coreclr/jit](https://github.com/dotnet/runtime/tree/v8.0.0/src/coreclr/jit?utm_source=chatgpt.com)                            |
| Garbage collector  | [src/coreclr/gc](https://github.com/dotnet/runtime/tree/v8.0.0/src/coreclr/gc?utm_source=chatgpt.com)                              |
| Tiered compilation | [tieredcompilation.cpp](https://github.com/dotnet/runtime/blob/v8.0.0/src/coreclr/vm/tieredcompilation.cpp?utm_source=chatgpt.com) |
| BenchmarkDotNet    | [GitHub repository](https://github.com/dotnet/BenchmarkDotNet?utm_source=chatgpt.com)                                              |

These are source-investigation targets. A fresh line-by-line source audit has not been performed during this lesson.

# **12 — Performance Benchmarking and Optimization**

## **12.1 Analytical scaling experiment**

The following table contains exact modeled work ratios when the input doubles.

| Input transition | Binary search | Linear scan | Merge-sort worst comparisons | Pair enumeration |
| ---------------- | ------------- | ----------- | ---------------------------- | ---------------- |
| 256 → 512        | 1.111×        | 2×          | 2.285×                       | 4.008×           |
| 512 → 1,024      | 1.100×        | 2×          | 2.250×                       | 4.004×           |
| 1,024 → 2,048    | 1.091×        | 2×          | 2.222×                       | 4.002×           |
| 2,048 → 4,096    | 1.083×        | 2×          | 2.200×                       | 4.001×           |

Binary searchLinear scanMerge sortPair enumeration

0246256→512512→10241024→20482048→4096

These are theoretical operation-count ratios, not measured runtime ratios.

## **12.2 Cache-sensitive traversal experiment**

A particularly useful laboratory compares sequential memory access with indirect access.

```csharp
using System;
using BenchmarkDotNet.Attributes;

[MemoryDiagnoser]
public class LocalityBenchmarks
{
    [Params(1024, 16384, 262144, 4194304)]
    public int N { get; set; }

    private int[] _data = null!;
    private int[] _indices = null!;

    [GlobalSetup]
    public void Setup()
    {
        _data = new int[N];
        _indices = new int[N];

        for (int i = 0; i < N; i++)
        {
            _data[i] = i % 1000;
            _indices[i] = i;
        }

        var random = new Random(42);

        for (int i = N - 1; i > 0; i--)
        {
            int j = random.Next(i + 1);

            (_indices[i], _indices[j]) =
                (_indices[j], _indices[i]);
        }

        if (Sequential() != Indirect())
            throw new InvalidOperationException(
                "Different sums.");
    }

    [Benchmark(Baseline = true)]
    public long Sequential()
    {
        long sum = 0;

        for (int i = 0; i < N; i++)
            sum += _data[i];

        return sum;
    }

    [Benchmark]
    public long Indirect()
    {
        long sum = 0;

        for (int i = 0; i < N; i++)
            sum += _data[_indices[i]];

        return sum;
    }
}
```

Both algorithms perform \\(n\\) additions and have linear time complexity.

However, indirect traversal introduces additional index loads, bounds checks where not eliminated, and potentially less favorable memory locality.

**Sequential access**

0 → 1 → 2 → 3 → …

**Indirect access**

0 → 15 → 6 → 12 → …

This experiment does not isolate cache effects perfectly because indirect access performs extra instructions. Hardware counters and disassembly would help distinguish the causes.

## **12.3 Memory working-set sizes**

| Elements  | Data array payload | Data plus index array |
| --------- | ------------------ | --------------------- |
| 1,024     | 4 KiB              | 8 KiB                 |
| 16,384    | 64 KiB             | 128 KiB               |
| 262,144   | 1 MiB              | 2 MiB                 |
| 4,194,304 | 16 MiB             | 32 MiB                |

The working-set sizes deliberately cover several possible cache-capacity regimes.

Actual cache boundaries depend on the processor.

## **12.4 Amdahl's law**

Optimizing one component does not necessarily improve the entire workload by the same factor.

Let \\(p\\) be the fraction of original execution time improved by factor \\(s\\).

The total speedup is:

\\[ S=\frac1{(1-p)+p/s} \\]

### **Amdahl's law calculator**

Optimizable fraction

80%

Component speedup

10×

Overall speedup

# **3.57×**

Time reduction

# **72.0%**

Original execution timeExecution time after optimization, on the same scale

Optimizable workUnchanged work

If 80% of execution time is improved tenfold:

\\[ S=\frac1{0.2+0.08} \\]

\\[ S\approx3.571 \\]

A tenfold component improvement produces only a 3.57-fold overall improvement.

## **12.5 Performance regression calculation**

For a baseline duration \\(T_b\\) and candidate duration \\(T_c\\):

\\[ \text{Regression percentage} = 100\frac{T_c-T_b}{T_b} \\]

Speedup:

\\[ S=\frac{T_b}{T_c} \\]

### **Performance comparison calculator**

Baseline time (ms)

Candidate time (ms)

Speedup

# **1.412×**

Time reduction

# **29.17%**

A regression threshold should account for measurement uncertainty and practical significance rather than treating every small difference as meaningful.

# **13 — Problem-Solving Patterns and Algorithm Selection**

## **13.1 Performance engineering methodology**

```plaintext
Specify correctness contract
            │
            ▼
Analyze theoretical complexity
            │
            ▼
Select representative workloads
            │
            ▼
Establish a baseline
            │
            ▼
Identify dominant cost
            │
            ▼
Form optimization hypothesis
            │
            ▼
Implement one controlled change
            │
            ▼
Validate correctness
            │
            ▼
Measure again
            │
            ▼
Accept, reject or investigate
```

The purpose of benchmarking is not simply to produce a performance number. It is to support an engineering decision.

## **13.2 Optimization hierarchy**

| Priority | Optimization domain            | Example                                 |
| -------- | ------------------------------ | --------------------------------------- |
| 1        | Algorithm selection            | Quadratic pair search → hash lookup     |
| 2        | Data structure selection       | Linear membership scan → indexed lookup |
| 3        | Avoid unnecessary work         | Early termination                       |
| 4        | Allocation reduction           | Capacity reservation                    |
| 5        | Memory locality                | Contiguous storage                      |
| 6        | Runtime optimization           | Reduce unnecessary abstraction overhead |
| 7        | Instruction-level optimization | SIMD or specialized operations          |

Changing complexity often provides greater long-term benefits than optimizing individual instructions.

However, for bounded small workloads, constants and allocation costs can dominate.

## **13.3 Common benchmarking mistakes**

| Mistake                                | Consequence                  | Correction                             |
| -------------------------------------- | ---------------------------- | -------------------------------------- |
| Measuring only one execution           | Noise dominates              | Repeat measurements                    |
| Including setup for only one candidate | Unfair comparison            | Define equivalent scope                |
| Measuring Debug builds                 | Unrepresentative performance | Use Release                            |
| Ignoring JIT warmup                    | Startup distortion           | Warmup and inspect stability           |
| Reusing mutated input                  | Different workload           | Restore input consistently             |
| Ignoring output correctness            | Invalid optimization         | Differential validation                |
| Removing every slow observation        | Conceals real costs          | Investigate outliers                   |
| Comparing different hardware           | Confounded results           | Control environment                    |
| Reporting only the fastest sample      | Optimistic bias              | Report distributions                   |
| Inferring complexity from two points   | Weak evidence                | Use multiple sizes and formal analysis |
| Reporting batch p99 as request p99     | Incorrect interpretation     | Measure individual requests separately |

## **13.4 Preprocessing versus query cost**

Binary search requires sorted input.

Suppose an unsorted collection receives \\(q\\) membership queries.

Repeated linear search:

\\[ T_L(n,q)=\Theta(qn) \\]

Sorting followed by binary search:

\\[ T_B(n,q)=\Theta(n\log n+q\log n) \\]

Using an idealized equal-coefficient operation model:

\\[ qn>n\log_2n+q\log_2n \\]

Solving for \\(q\\):

\\[ q> \frac{n\log_2n}{n-\log_2n} \\]

For large \\(n\\), this threshold is approximately \\(\log_2n\\).

Real break-even points depend on sorting costs, input distributions, search success rates and hardware.

### **Preprocessing break-even explorer**

Collection size

1001,00010,0001M

Number of queries

20

Repeated linear search

200,000

Sort once + binary search

133,143

Idealized modeled work. Sorting and searching units are assumed to have equal cost.

# **14 — Guided Practice**

No LeetCode assignments are included in this lesson.

The practical work focuses entirely on original C# implementations, controlled benchmark experiments and complexity analysis.

This completes the foundational mathematics and complexity phase without introducing interview-problem assignments or knowledge assessments.

# **15 — Practical Engineering Laboratories and Enterprise Banking Applications**

All laboratories use synthetic data and independent implementations.

## **Laboratory 15.1 — Transaction reconciliation complexity**

### **Business scenario**

A reconciliation process receives a batch of signed transaction amounts.

The task is to count every distinct pair of transaction indices whose amounts sum to zero.

For example:

```plaintext
Transaction amounts in cents:

10000, -10000, 5000, -5000, 10000
```

Valid pairs:

```plaintext
(0, 1)
(1, 4)
(2, 3)
```

Expected result:

```plaintext
3
```

### **Baseline algorithm**

Enumerate all unordered index pairs.

\\[ T(n)=\Theta(n^2) \\]

### **Optimized algorithm**

Maintain a frequency dictionary of previously encountered amounts.

For each amount \\(x\\), add the number of previous occurrences of \\(-x\\).

\\[ E[T(n)]=\Theta(n) \\]

assuming expected constant-time dictionary operations.

### **Complete standalone C# implementation**

```csharp
using System;
using System.Collections.Generic;

public static class Reconciliation
{
    public static long Quadratic(int[] amounts)
    {
        long count = 0;

        for (int i = 0; i < amounts.Length; i++)
        {
            for (int j = i + 1;
                 j < amounts.Length; j++)
            {
                if ((long)amounts[i] + amounts[j] == 0)
                    count++;
            }
        }

        return count;
    }

    public static long Indexed(int[] amounts)
    {
        var frequencies =
            new Dictionary<long, long>();

        long count = 0;

        foreach (int amount in amounts)
        {
            long value = amount;
            long complement = -value;

            if (frequencies.TryGetValue(
                complement, out long matches))
            {
                count += matches;
            }

            frequencies.TryGetValue(
                value, out long frequency);

            frequencies[value] = frequency + 1;
        }

        return count;
    }
}

public static class Program
{
    public static void Main()
    {
        int[] fixture =
        {
            10000, -10000,
            5000, -5000, 10000
        };

        Console.WriteLine(
            Reconciliation.Quadratic(fixture));

        Console.WriteLine(
            Reconciliation.Indexed(fixture));

        var random = new Random(42);

        for (int trial = 0; trial < 1000; trial++)
        {
            var data = new int[random.Next(0, 100)];

            for (int i = 0; i < data.Length; i++)
                data[i] = random.Next(-100, 101);

            if (Reconciliation.Quadratic(data) !=
                Reconciliation.Indexed(data))
            {
                throw new InvalidOperationException(
                    "Differential validation failed.");
            }
        }

        Console.WriteLine(
            "Validation completed.");
    }
}
```

### **Correctness invariant**

Before processing position \\(j\\):

\\[ F(v)=|\\{i:0\leq i\<j,\ a_i=v\\}| \\]

The algorithm adds:

\\[ F(-a_j) \\]

This counts exactly the valid pairs whose second index is \\(j\\).

Every valid pair is counted once, and no element is paired with itself.

### **Analytical workload comparison**

| Transactions | Quadratic pair checks | Indexed loop iterations |
| ------------ | --------------------- | ----------------------- |
| 100          | 4,950                 | 100                     |
| 1,000        | 499,500               | 1,000                   |
| 10,000       | 49,995,000            | 10,000                  |
| 100,000      | 4,999,950,000         | 100,000                 |
| 1,000,000    | 499,999,500,000       | 1,000,000               |

Dictionary operations introduce additional work, so these counts must not be interpreted as measured speedups.

The algorithm is also only a candidate-pair counting example. Real financial reconciliation requires transaction identifiers, currencies, timestamps, matching rules and auditability.

## **Laboratory 15.2 — Customer account membership index**

### **Scenario**

A service repeatedly checks whether a customer account exists within an authorized account collection.

Three approaches are available:

| Implementation | Construction                     | Query               |
| -------------- | -------------------------------- | ------------------- |
| Unsorted array | \\(\Theta(n)\\) input storage    | \\(O(n)\\)          |
| Sorted array   | \\(O(n\log n)\\) sorting         | \\(O(\log n)\\)     |
| HashSet        | Expected \\(O(n)\\) construction | Expected \\(O(1)\\) |

### **Benchmark class**

```csharp
using System;
using System.Collections.Generic;
using BenchmarkDotNet.Attributes;

[MemoryDiagnoser]
public class AccountLookupBenchmarks
{
    [Params(1000, 10000, 100000)]
    public int N { get; set; }

    private long[] _accounts = null!;
    private HashSet<long> _index = null!;
    private long[] _queries = null!;

    [GlobalSetup]
    public void Setup()
    {
        _accounts = new long[N];

        for (int i = 0; i < N; i++)
            _accounts[i] = 2L * i;

        _index = new HashSet<long>(_accounts);

        _queries = new long[1000];

        var random = new Random(42);

        for (int i = 0; i < _queries.Length; i++)
        {
            long id = 2L * random.Next(N);

            // Exactly half the queries are absent.
            _queries[i] = id + (i % 2);
        }

        if (Linear() != 500 ||
            Binary() != 500 ||
            Hashed() != 500)
        {
            throw new InvalidOperationException(
                "Lookup validation failed.");
        }
    }

    [Benchmark(Baseline = true)]
    public int Linear()
    {
        int found = 0;

        foreach (long id in _queries)
        {
            if (Array.IndexOf(_accounts, id) >= 0)
                found++;
        }

        return found;
    }

    [Benchmark]
    public int Binary()
    {
        int found = 0;

        foreach (long id in _queries)
        {
            if (Array.BinarySearch(_accounts, id) >= 0)
                found++;
        }

        return found;
    }

    [Benchmark]
    public int Hashed()
    {
        int found = 0;

        foreach (long id in _queries)
        {
            if (_index.Contains(id))
                found++;
        }

        return found;
    }
}
```

Each benchmark invocation performs 1,000 queries.

The measured duration therefore represents a complete query batch.

The benchmark excludes index construction because it occurs in `GlobalSetup`. A separate construction benchmark is necessary when evaluating short-lived collections or frequently rebuilt indexes.

## **Laboratory 15.3 — Row-oriented versus column-oriented memory layout**

### **Scenario**

A banking analytics service scans transaction amounts but does not require every transaction attribute.

Consider the following row-oriented representation:

```csharp
public readonly record struct Transaction(
    long Id,
    long AccountId,
    long AmountCents,
    long Timestamp);
```

An alternative stores attributes in separate arrays.

**Array of structures**

All fields stored together per transaction.

**Structure of arrays**

Amounts stored contiguously in a separate array.

### **Analytical memory accounting**

For one million transactions:

| Representation                | Relevant payload |
| ----------------------------- | ---------------- |
| Four-long transaction records | 32 MB            |
| Amount column alone           | 8 MB             |

Both summation algorithms perform one million additions.

But the amount-only column has a smaller relevant memory footprint and can improve cache utilization and vectorization opportunities.

This is closely related to the physical layout principles used in column-oriented analytical database engines.

### **Benchmark implementation**

```csharp
using System;
using BenchmarkDotNet.Attributes;

public readonly record struct Transaction(
    long Id,
    long AccountId,
    long AmountCents,
    long Timestamp);

[MemoryDiagnoser]
public class LayoutBenchmarks
{
    [Params(10000, 100000, 1000000)]
    public int N { get; set; }

    private Transaction[] _rows = null!;
    private long[] _amounts = null!;

    [GlobalSetup]
    public void Setup()
    {
        _rows = new Transaction[N];
        _amounts = new long[N];

        var random = new Random(42);

        for (int i = 0; i < N; i++)
        {
            long amount =
                random.Next(-10000, 10001);

            _rows[i] = new Transaction(
                i, i % 1000, amount, i);

            _amounts[i] = amount;
        }

        if (RowScan() != ColumnScan())
            throw new InvalidOperationException(
                "Sum mismatch.");
    }

    [Benchmark(Baseline = true)]
    public long RowScan()
    {
        long sum = 0;

        for (int i = 0; i < N; i++)
            sum += _rows[i].AmountCents;

        return sum;
    }

    [Benchmark]
    public long ColumnScan()
    {
        long sum = 0;

        for (int i = 0; i < N; i++)
            sum += _amounts[i];

        return sum;
    }
}
```

The predicted benefit is a hypothesis until actual measurements establish it.

## **Laboratory 15.4 — Cold versus warm execution**

### **Scenario**

A transaction-validation service has two performance requirements:

- Startup execution after deployment.
- Steady-state execution after prolonged operation.

These must be measured separately.

| Experiment          | Measurement boundary                      |
| ------------------- | ----------------------------------------- |
| Process cold start  | Process launch through completion         |
| First invocation    | First execution of target method          |
| Warm invocation     | After controlled warmup                   |
| Sustained execution | Repeated execution over a longer interval |

A conventional steady-state microbenchmark cannot establish process cold-start latency.

For cold-start experiments, launch a fresh process for each independent trial and explicitly define whether runtime initialization, configuration loading and input construction are included.

## **Laboratory 15.5 — Performance regression monitoring**

Suppose a synthetic banking service produces the following historical benchmark results.

80 ms100 ms120 ms140 ms160 msB01B02B03B04B05B06B07B08B09

Illustrative regression dataset, not actual measured build history.

At build B06:

\\[ \frac{145-100}{100}\times100=45\\% \\]

A 45% increase warrants investigation.

A production performance gate should consider:

| Criterion               | Example policy                                  |
| ----------------------- | ----------------------------------------------- |
| Correctness             | All functional validation must pass             |
| Runtime comparison      | Same hardware and runtime configuration         |
| Practical threshold     | Investigate median increases exceeding 10%      |
| Measurement uncertainty | Repeat noisy or inconclusive experiments        |
| Allocation budget       | Detect material bytes-per-operation increases   |
| Evidence                | Retain raw measurements and environment details |

The 10% threshold is an illustrative engineering policy, not a universal standard.

## **Laboratory 15.6 — Reproducible benchmark evidence**

A benchmark result should be accompanied by sufficient metadata to reproduce the experiment.

```json
{
  "experiment": "TransactionPairCounting",
  "status": "planned_not_executed",
  "language": "C#",
  "targetFramework": "net8.0",
  "configuration": "Release",
  "seed": 42,
  "inputSizes": [256, 512, 1024, 2048, 4096],
  "implementations": [
    "Quadratic",
    "Indexed"
  ],
  "metrics": [
    "MedianNanoseconds",
    "MeanNanoseconds",
    "AllocatedBytes",
    "ScalingRatio"
  ],
  "correctnessContract": "Count all index pairs i < j whose amounts sum to zero",
  "runtimeResults": null
}
```

For an executed experiment, additionally retain the exact source revision, runtime version, CPU model, operating system, GC configuration, benchmark package version and raw samples.

# **16 — Technical Summary, Official References and Next Lesson**

## **16.1 Essential mathematical formulas**

| Concept                  | Formula                         |
| ------------------------ | ------------------------------- |
| Elapsed time             | \\((t_2-t_1)/f\\)               |
| Throughput               | \\(N/T\\)                       |
| Mean                     | \\(\sum x_i/m\\)                |
| Sample variance          | \\(\sum(x_i-\bar x)^2/(m-1)\\)  |
| Standard deviation       | \\(\sqrt{s^2}\\)                |
| Coefficient of variation | \\(s/\bar x\\)                  |
| Standard error           | \\(s/\sqrt m\\)                 |
| Interquartile range      | \\(Q_3-Q_1\\)                   |
| Scaling ratio            | \\(T(2n)/T(n)\\)                |
| Empirical exponent       | \\(\ln(T_2/T_1)/\ln(n_2/n_1)\\) |
| Speedup                  | \\(T_b/T_c\\)                   |
| Regression percentage    | \\(100(T_c-T_b)/T_b\\)          |
| Amdahl's law             | \\(1/((1-p)+p/s)\\)             |

## **16.2 Complexity reference**

O(1)O(log n)O(n)O(n log n)O(n²)

03006009001.2K12481632

## **16.3 Most important engineering conclusions**

- Formal complexity describes growth, not exact execution duration.
- Benchmark results depend on the workload and execution environment.
- Correctness must be established before comparing performance.
- JIT compilation, garbage collection and cache locality influence actual measurements.
- Batch-average percentiles are not individual-operation latency percentiles.
- Amortized efficiency does not guarantee predictable individual-operation latency.
- Empirical scaling supports complexity investigation but cannot replace mathematical proof.
- Reproducible measurements require documented inputs, configuration and raw observations.

## **16.4 Official references**

**Microsoft .NET documentation**

| Resource                                                                                                                                                | Subject                                     |
| ------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------- |
| [Stopwatch](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.stopwatch?utm_source=chatgpt.com)                                           | High-resolution elapsed-time measurement    |
| [Runtime compilation configuration](https://learn.microsoft.com/en-us/dotnet/core/runtime-config/compilation?utm_source=chatgpt.com)                    | Tiered compilation and runtime optimization |
| [Garbage collection fundamentals](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/fundamentals?utm_source=chatgpt.com)             | Managed memory architecture                 |
| [GC.GetAllocatedBytesForCurrentThread](https://learn.microsoft.com/en-us/dotnet/api/system.gc.getallocatedbytesforcurrentthread?utm_source=chatgpt.com) | Allocation measurement                      |
| [.NET diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                                                   | Runtime observability                       |
| [.NET runtime source](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                                         | Runtime internals                           |

**BenchmarkDotNet and academic references**

| Resource                                                                                                                | Subject                                      |
| ----------------------------------------------------------------------------------------------------------------------- | -------------------------------------------- |
| [BenchmarkDotNet](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                  | Benchmarking framework                       |
| [BenchmarkDotNet documentation](https://benchmarkdotnet.org/articles/overview.html?utm_source=chatgpt.com)              | Configuration and measurement methodology    |
| [MIT 6.006](https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-spring-2020/?utm_source=chatgpt.com)           | Algorithm analysis                           |
| [NIST Engineering Statistics Handbook](https://www.itl.nist.gov/div898/handbook/?utm_source=chatgpt.com)                | Statistical analysis and experimental design |
| [Introduction to Algorithms](https://mitpress.mit.edu/9780262046305/introduction-to-algorithms/?utm_source=chatgpt.com) | Formal algorithmic foundations               |

## **16.5 Implementation and evidence status**

| Activity                          | Status                            |
| --------------------------------- | --------------------------------- |
| Mathematical derivations          | Provided                          |
| Analytical complexity comparisons | Provided                          |
| Standalone C# benchmark engine    | Implemented, not compiled         |
| BenchmarkDotNet implementations   | Implemented, not compiled         |
| Differential validation harnesses | Implemented, not executed         |
| Banking laboratories              | Implemented as synthetic examples |
| Actual elapsed-time measurements  | Unavailable                       |
| Actual allocation measurements    | Unavailable                       |
| Runtime source audit              | Reference targets provided        |

I checked the available x86-64 execution environment. It does not contain the .NET SDK, C# compiler or Mono runtime. Consequently, no C# execution, successful compilation, empirical speedup or allocation measurement is claimed.

The latest roadmap file was not reopened for this lesson; Lesson 016's title and scope were carried forward from Lesson 015. Section 10 continues the C#-only lesson format you requested.

# **Phase 02 — Completion**

## **Discrete Mathematics & Complexity Analysis**

Content completed

8 of 8 lessons covered

009

Discrete Mathematics for DSA

010

Counting and mathematical foundations

011

Asymptotic Time Complexity

012

Space Complexity & Resource Accounting

013

Recurrence analysis

014

Induction, Contradiction & Exchange Proofs

015

Amortized & Expected Analysis

016

Benchmarking Foundations & Complexity Lab

Overall curriculum coverage — 16 of 200 lessons

**8%**

You now have the mathematical and performance-engineering foundations needed to investigate data structures at the implementation level.

The completion indicator refers to lesson content covered, not independently assessed mastery.

# **Next Lesson — Lesson 017**

The next lesson begins the following phase of our DSA Engineering Master Roadmap. We will confirm its canonical title and scope from the updated roadmap before starting.

**Complete Lesson 017 prompt**

Start Lesson 017. Confirm its canonical title, phase and complete scope from our updated DSA Engineering Master Roadmap.

Follow our established 16-section lesson standard. Teach me in full technical detail, including mathematical foundations, internal architecture, memory layout, execution diagrams, worked examples, formal correctness proofs, time and space complexity, standalone C# implementations from scratch, .NET standard-library investigation, deterministic software validation, controlled BenchmarkDotNet experiments, enterprise banking scenarios and practical engineering laboratories.

Distinguish analytical evidence from actual execution results.

Use C# only. No Python implementations, cumulative projects, MiniDSA, ZIP files, introductory metadata cards, LeetCode assignments or knowledge assessment.

&#x20;Copy Lesson 017 promptStart Lesson 017&#x20;
