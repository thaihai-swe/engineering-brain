# **Lesson 020 — Benchmarking, Sampling, Measurement Bias and Coordinated Omission**

# **1. Context and Motivation**

Throughout Lessons 011–019, we developed the mathematical foundations required to understand the performance of computer systems.

We learned how to calculate latency, throughput, concurrency, resource utilization, capacity, probability distributions, percentiles, tail latency and queueing delay.

However, there is one fundamental engineering problem remaining:

> How do we know whether the performance numbers we calculate or measure actually represent the behavior of our system?

A system can have excellent benchmark results while providing a terrible production experience.

For example, a banking API might report:

| Metric               | Benchmark result | Production result |
| -------------------- | ---------------- | ----------------- |
| Average latency      | 25 ms            | 140 ms            |
| p95 latency          | 45 ms            | 600 ms            |
| p99 latency          | 80 ms            | 2,400 ms          |
| Throughput           | 5,000 RPS        | 2,800 RPS         |
| Successful requests  | 100%             | 96.5%             |
| Database utilization | 45%              | 95%               |

These illustrative differences do not necessarily indicate that the application changed.

The benchmark itself may have been incorrect.

Possible explanations include:

- Unrealistic workload distributions.
- Insufficient test duration.
- Warm caches that conceal production cache misses.
- Small database datasets.
- Missing account-level contention.
- Incorrect measurement boundaries.
- Ignored timeouts.
- Insufficient load-generator capacity.
- Sampling bias.
- Survivorship bias.
- Coordinated omission.
- Measuring average latency instead of tail latency.
- Measuring HTTP success instead of financial transaction correctness.

Performance engineering requires understanding not only how systems behave, but also how to collect trustworthy evidence about their behavior.

## **1.1 The engineering measurement lifecycle**

Business performancerequirementsDefine performanceobjectivesConstruct workload modelDesign controlled experimentExecute benchmarkCollect raw measurementsValidate measurementqualityStatistical analysisIdentify bottlenecksOptimize architectureRun regression benchmarkEvidence-based architecturedecision

An experienced solution architect or performance engineer should never accept a benchmark result without understanding:

1. What was measured.
2. How it was measured.
3. Which workload was used.
4. Which observations were excluded.
5. How much uncertainty exists.
6. Whether the experiment can be reproduced.

# **2. Prerequisites and Learning Objectives**

## **2.1 Relationship to Phase 02**

| Lesson | Foundation                               | Application in benchmarking                |
| ------ | ---------------------------------------- | ------------------------------------------ |
| 011    | Time, units and engineering calculations | Accurate measurement and unit conversion   |
| 012    | Latency decomposition                    | Correct timing boundaries                  |
| 013    | Throughput and goodput                   | Measuring successful work                  |
| 014    | Concurrency and parallelism              | Workload generation                        |
| 015    | Utilization and bottlenecks              | Detecting saturation                       |
| 016    | Statistics and probability               | Measurement uncertainty                    |
| 017    | Percentiles and histograms               | Latency distributions                      |
| 018    | Tail latency and amplification           | Distributed performance diagnosis          |
| 019    | Queueing theory and Little's Law         | Capacity and overload validation           |
| 020    | Benchmarking methodology                 | Producing trustworthy performance evidence |

## **2.2 Learning objectives**

By the end of this lesson, you will understand how to:

- Design scientifically meaningful performance experiments.
- Distinguish microbenchmarks from system-wide benchmarks.
- Construct open-loop, closed-loop and production-representative workloads.
- Measure actual, scheduled and successful throughput.
- Detect coordinated omission.
- Understand histogram correction and its limitations.
- Quantify experimental uncertainty.
- Recognize statistical and measurement biases.
- Identify performance regression.
- Validate architectural capacity calculations.
- Evaluate banking systems under normal, peak and overloaded conditions.
- Build standalone benchmarking tools using C#/.NET and Python.
- Translate benchmark evidence into system design decisions.

# **3. Terminology and Foundations**

## **3.1 What is a benchmark?**

A **benchmark** is a controlled experiment that measures the behavior of a system under a defined workload and environment.

Conceptually:

\\[ \text{Benchmark result}=f(S,W,E,M) \\]

Where:

- \\(S\\): system under test.
- \\(W\\): workload.
- \\(E\\): execution environment.
- \\(M\\): measurement methodology.

Changing any of these variables can change the result.

For example:

```plaintext
System:
    Banking Transfer API

Workload:
    400 transfer requests per second

Environment:
    3 application instances
    16 database CPU cores
    180 database connections

Measurement:
    End-to-end latency
    Committed transfer throughput
    CPU utilization
    Database lock wait time
    Error rate
```

A benchmark is not simply a large number of requests sent to an application.

It is an experiment with a specific engineering objective.

## **3.2 Benchmark types**

| Benchmark type        | Scope                        | Example                        |
| --------------------- | ---------------------------- | ------------------------------ |
| Microbenchmark        | Individual operation         | JSON serialization             |
| Component benchmark   | Individual subsystem         | Redis lookup                   |
| Integration benchmark | Interacting components       | API and SQL Server             |
| End-to-end benchmark  | Entire request path          | Bank transfer                  |
| System benchmark      | Complete deployed system     | Digital banking platform       |
| Comparative benchmark | Alternative implementations  | PostgreSQL versus SQL Server   |
| Regression benchmark  | Before and after a change    | Application release A versus B |
| Capacity benchmark    | Maximum sustainable workload | Maximum committed TPS          |

## **3.3 Types of performance testing**

| Test                      | Purpose                            | Typical workload                 |
| ------------------------- | ---------------------------------- | -------------------------------- |
| Baseline test             | Establish reference behavior       | Low or normal load               |
| Load test                 | Verify expected traffic            | Normal and peak load             |
| Stress test               | Discover operational limits        | Above expected load              |
| Spike test                | Evaluate sudden traffic increases  | Rapid load changes               |
| Soak test                 | Discover long-running degradation  | Sustained load for hours         |
| Endurance test            | Verify sustained reliability       | Long-duration realistic traffic  |
| Scalability test          | Measure effect of adding resources | Increasing load and capacity     |
| Saturation test           | Find constrained resources         | Gradually increasing load        |
| Recovery test             | Measure recovery after overload    | Overload followed by normal load |
| Failover performance test | Verify degraded infrastructure     | Load during instance loss        |

A soak test may detect a memory leak that a five-minute benchmark cannot detect.

A spike test may expose a connection pool limitation that a slowly ramped test misses.

## **3.4 Core performance terminology**

| Term                 | Definition                                                                           |
| -------------------- | ------------------------------------------------------------------------------------ |
| SUT                  | System under test                                                                    |
| DUT                  | Device under test                                                                    |
| Workload             | Distribution and pattern of operations                                               |
| Load generator       | Component generating test traffic                                                    |
| Test harness         | Software coordinating an experiment                                                  |
| Trial                | One execution of an experiment                                                       |
| Replication          | Repeated experimental run                                                            |
| Warm-up              | Period before steady-state measurements                                              |
| Measurement window   | Time interval used for reported statistics                                           |
| Cooldown             | Recovery interval between experiments                                                |
| Baseline             | Reference performance measurements                                                   |
| Control variable     | Variable held constant                                                               |
| Independent variable | Variable deliberately changed                                                        |
| Dependent variable   | Observed outcome                                                                     |
| Confounding variable | Uncontrolled factor affecting the result                                             |
| Observer effect      | Measurement altering the system being measured                                       |
| Coordinated omission | Measurement systematically missing observations associated with slow system behavior |

## **3.5 Types of throughput in a benchmark**

Suppose a test schedules 10,000 requests.

```plaintext
Scheduled requests             10,000
Actually dispatched             9,800
Admitted by server              9,500
Completed requests              9,400
Successful HTTP responses       9,200
Correct business transactions   9,100
```

Each count means something different.

For a 10-second measurement window:

| Measurement             | Rate      |
| ----------------------- | --------- |
| Offered workload        | 1,000 RPS |
| Dispatched workload     | 980 RPS   |
| Admitted workload       | 950 RPS   |
| Completion throughput   | 940 RPS   |
| HTTP success throughput | 920 RPS   |
| Business goodput        | 910 TPS   |

**Business goodput is not necessarily equivalent to HTTP success throughput.**

A bank transfer that returns HTTP 200 but creates incorrect journal entries is not successful business work.

# **4. Mental Models**

## **4.1 The benchmark is part of the system**

A performance test consists of more than the application.

Load GeneratorNetworkLoad BalancerApplicationDatabaseCacheMessage BrokerMeasurement SystemMetricsMetricsMetrics

The load generator has its own:

- CPU.
- Memory.
- Thread pool.
- Event loop.
- Network capacity.
- Connection pool.
- Scheduling delays.
- Garbage collection.
- Measurement overhead.

A benchmark may appear to reach maximum system throughput when the actual bottleneck is the load generator.

Always measure the generator as well as the target system.

## **4.2 Open-loop versus closed-loop workloads**

This is one of the most important distinctions in performance testing.

### **Closed-loop workload**

A client sends a request and waits until it completes before starting another.

```plaintext
Send request
     |
Wait for response
     |
Think time
     |
Send next request
```

ServerClientServerClientThink timeSlow processingRequest 1Response 1Request 2Response 2Request 3

If the server becomes slower, the client naturally sends fewer requests.

This is appropriate when modeling a fixed population of interactive users who cannot issue another operation until their previous one completes.

### **Open-loop workload**

Requests are scheduled independently of previous request completion.

ServerArrival SchedulerServerArrival SchedulerRequests accumulateRequest 1 at 0 msRequest 2 at 100 msRequest 3 at 200 msResponse 1Response 2Response 3

Even if the server slows down, new requests are still scheduled.

This is more representative of:

- Incoming payment messages.
- Independent mobile banking users.
- Market data feeds.
- Scheduled financial transactions.
- External banking integrations.
- Event streams.

| Characteristic            | Closed-loop                               | Open-loop                           |
| ------------------------- | ----------------------------------------- | ----------------------------------- |
| Control variable          | Client population                         | Arrival rate                        |
| Request scheduling        | Completion-dependent                      | Completion-independent              |
| Overload behavior         | Offered load decreases                    | Queue may accumulate                |
| Backpressure              | Naturally present                         | Must be explicitly modeled          |
| Coordinated omission risk | High when used for fixed-rate measurement | Lower with correct instrumentation  |
| Main application          | Interactive user populations              | External traffic and event arrivals |

Neither model is universally superior. They answer different engineering questions. This distinction is also reflected in k6's workload execution models.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://grafana.com\&sz=32)

Grafana k6 documentation



## **4.3 Constant concurrency is not constant throughput**

Using the interactive response-time law from Lesson 014:

\\[ N=X(R+Z) \\]

Therefore:

\\[ X=\frac{N}{R+Z} \\]

Where:

- \\(N\\): fixed client population.
- \\(X\\): throughput.
- \\(R\\): response time.
- \\(Z\\): think time.

Assume 100 clients and zero think time.

| Response time | Closed-loop throughput |
| ------------- | ---------------------- |
| 10 ms         | 10,000 RPS             |
| 20 ms         | 5,000 RPS              |
| 50 ms         | 2,000 RPS              |
| 100 ms        | 1,000 RPS              |
| 1 second      | 100 RPS                |

The benchmark automatically reduces offered load as the system becomes slower.

### **Interactive closed-loop throughput calculator**

Client population

100

Response time

50 ms

Think time

0 ms

Implied steady-state throughput

# **2,000 RPS**

\\[ X=\frac{100}{(50+0)/1000} \\]

This is an operational relationship, not a guarantee that the server can deliver the resulting throughput.

## **4.4 The feedback loop problem**

Server becomes overloadedResponse time increasesClosed-loop clients waitlongerFewer new requests aregeneratedServer offered loaddecreasesApparent performanceimproves

A benchmark designed to represent constant external traffic may hide the worst effects of overload if it uses this feedback loop.

That leads us to coordinated omission.

# **5. Mathematics and Formal Definitions**

## **5.1 Experimental variables**

Suppose we want to evaluate whether increasing the SQL database connection pool from 100 to 200 connections improves throughput.

The experiment is:

\\[ Y=f(X,C,\epsilon) \\]

Where:

- \\(X\\): connection pool size.
- \\(Y\\): measured performance outcome.
- \\(C\\): controlled environmental variables.
- \\(\epsilon\\): random experimental noise.

Controlled variables should include:

- Application version.
- Database version.
- CPU allocation.
- Memory allocation.
- Data volume.
- Indexes.
- Workload mixture.
- Arrival rate.
- Network topology.
- Cache conditions.
- Transaction isolation.
- Test duration.

If the pool size and database CPU capacity both change, we cannot confidently attribute the outcome to either one individually.

For more complex investigations, factorial experimental designs deliberately vary multiple factors so their individual effects and interactions can be estimated.

## **5.2 Measurement boundaries**

For request \\(i\\), define:

| Symbol    | Meaning                         |
| --------- | ------------------------------- |
| \\(a_i\\) | Intended request arrival time   |
| \\(d_i\\) | Actual dispatch time            |
| \\(r_i\\) | Server receipt time             |
| \\(b_i\\) | Processing start time           |
| \\(e_i\\) | Processing completion time      |
| \\(c_i\\) | Client-observed completion time |

The relevant durations are:

\\[ D\_{\text{schedule}}=d_i-a_i \\]

\\[ D\_{\text{network-in}}=r_i-d_i \\]

\\[ W_q=b_i-r_i \\]

\\[ S=e_i-b_i \\]

\\[ D\_{\text{network-out}}=c_i-e_i \\]

Therefore:

\\[ \boxed{ R\_{\text{intended}}=c_i-a_i } \\]

And:

\\[ R\_{\text{dispatch}}=c_i-d_i \\]

The difference is:

\\[ R\_{\text{intended}}-R\_{\text{dispatch}}=d_i-a_i \\]

Which is the load-generator scheduling delay.

The decomposition assumes a shared or correctly aligned time reference. In a real distributed system, do not subtract unsynchronized client and server clock timestamps to infer precise one-way network latency.

## **5.3 Workload arrival models**

### **Constant-rate arrivals**

For target rate \\(\lambda\\):

\\[ \Delta=\frac{1}{\lambda} \\]

\\[ a_i=a_0+i\Delta \\]

At 2,000 RPS:

\\[ \Delta=\frac{1}{2000}\text{ s} \\]

\\[ \boxed{\Delta=0.5\text{ ms}} \\]

### **Poisson arrivals**

For a Poisson arrival process, interarrival times follow an exponential distribution:

\\[ A\sim \operatorname{Exp}(\lambda) \\]

The probability density function is:

\\[ f_A(t)=\lambda e^{-\lambda t} \\]

The cumulative distribution function is:

\\[ F_A(t)=1-e^{-\lambda t} \\]

To generate exponential interarrival times from a uniform random number \\(U\\):

\\[ U=1-e^{-\lambda t} \\]

Rearranging:

\\[ e^{-\lambda t}=1-U \\]

\\[ \boxed{ t=-\frac{\ln(1-U)}{\lambda} } \\]

Poisson arrivals allow requests to arrive close together, creating queueing even when average arrival rate is below service capacity.

### **Bursty arrivals**

A simple piecewise arrival rate is:

\\[ \lambda(t)= \begin{cases} \lambda\_{\text{normal}},&0\le t\<t_1\\\ \lambda\_{\text{burst}},&t_1\le t\<t_2\\\ \lambda\_{\text{normal}},&t\ge t_2 \end{cases} \\]

More advanced workload models can include:

- Time-varying Poisson processes.
- Markov-modulated Poisson processes.
- Empirical interarrival distributions.
- Scheduled batch arrivals.
- Production trace replay.
- Correlated customer behavior.
- Hot-key and hot-account distributions.

Matching only average RPS does not reproduce production workload variability.

## **5.4 Sampling theory**

A population contains all observations of interest.

A sample is a subset of that population.

If the total population contains \\(N\\) requests and we collect \\(n\\) observations:

\\[ f=\frac{n}{N} \\]

This is the sampling fraction.

A simple random sample gives eligible observations an equal probability of selection.

### **Sampling methods**

| Method                 | Mechanism                                     | Advantage                        | Risk                               |
| ---------------------- | --------------------------------------------- | -------------------------------- | ---------------------------------- |
| Complete enumeration   | Record every request                          | Full observed distribution       | Collection overhead                |
| Simple random sampling | Select observations randomly                  | Reduces selection bias           | May miss rare events               |
| Bernoulli sampling     | Independently sample with probability \\(p\\) | Easy streaming implementation    | Variable sample count              |
| Systematic sampling    | Record every \\(k\\)-th observation           | Low complexity                   | Periodic workload aliasing         |
| Stratified sampling    | Separate workload into groups                 | Better minority-class visibility | Requires correct weighting         |
| Reservoir sampling     | Maintain bounded random sample                | Suitable for streams             | Does not preserve every rare event |
| Tail-based sampling    | Select slow or failed traces                  | Excellent diagnostic detail      | Biased performance distribution    |

Tail-based tracing is valuable for diagnosis, but its selected traces must not be used as an unbiased latency distribution unless the sampling design and appropriate weights are known.

## **5.5 Stratified statistical aggregation**

Consider 100,000 banking requests:

| Endpoint  | Population | Actual weight |
| --------- | ---------- | ------------- |
| Balance   | 70,000     | 70%           |
| Transfer  | 20,000     | 20%           |
| Statement | 10,000     | 10%           |

Suppose a tracing system collects 1,000 observations per endpoint.

The sample mixture is:

```plaintext
Balance      33.33%
Transfer     33.33%
Statement    33.33%
```

But the actual workload mixture is:

```plaintext
Balance      70%
Transfer     20%
Statement    10%
```

Given endpoint mean latencies of 20, 100 and 200 ms:

Unweighted estimate:

\\[ \bar R\_{\text{incorrect}}=\frac{20+100+200}{3} =106.67\text{ ms} \\]

Correct weighted estimate:

\\[ \bar R=\sum_h w_h\bar R_h \\]

\\[ =0.7(20)+0.2(100)+0.1(200) \\]

\\[ \boxed{\bar R=54\text{ ms}} \\]

For the full latency distribution:

\\[ F(x)=\sum_h w_hF_h(x) \\]

Quantiles must be computed from the resulting distribution, rather than directly averaging endpoint quantiles.

## **5.6 Sampling rare events**

Suppose a slow request occurs independently with probability \\(p\\).

The probability of observing no slow requests in \\(n\\) observations is:

\\[ P(K=0)=(1-p)^n \\]

Therefore:

\\[ P(K\ge1)=1-(1-p)^n \\]

To achieve detection probability \\(c\\):

\\[ 1-(1-p)^n\ge c \\]

\\[ (1-p)^n\le1-c \\]

Taking logarithms:

\\[ \boxed{ n\ge\frac{\ln(1-c)}{\ln(1-p)} } \\]

For rare events, \\(\ln(1-p)\approx-p\\), so:

\\[ n\approx-\frac{\ln(1-c)}{p} \\]

At 95% detection probability:

\\[ n\approx\frac{2.996}{p} \\]

| Slow-event probability | Approximate event frequency | Samples for 95% detection |
| ---------------------- | --------------------------- | ------------------------- |
| 1%                     | 1 in 100                    | 299                       |
| 0.1%                   | 1 in 1,000                  | 2,995                     |
| 0.01%                  | 1 in 10,000                 | 29,956                    |
| 0.001%                 | 1 in 100,000                | 299,572                   |

Detecting one event is not the same as reliably estimating its frequency or magnitude.

### **Interactive rare-event sampling calculator**

Event frequency

1 in 10,000

Detection probability

95%

Collected observations per second

200

Required observations

# **29,956**

Expected collection duration

# **2.50 min**

Assumes independent observations and a stationary event probability. Correlated slow periods can require a different sampling strategy.

## **5.7 Sampling percentiles**

At the true p99, approximately 1% of observations exceed the quantile.

Expected tail observation count:

\\[ E[K]=n(1-p) \\]

| Quantile | Samples in benchmark | Expected observations above quantile |
| -------- | -------------------- | ------------------------------------ |
| p95      | 10,000               | 500                                  |
| p99      | 10,000               | 100                                  |
| p99.9    | 10,000               | 10                                   |
| p99.99   | 10,000               | 1                                    |
| p99.99   | 1,000,000            | 100                                  |

A reported p99.99 from only 10,000 samples is usually highly uncertain.

Under independent observations, quantile estimation uncertainty approximately follows:

\\[ \operatorname{Var}(\hat q_p) \approx \frac{p(1-p)}{n[f(q_p)]^2} \\]

Where \\(f(q_p)\\) is the probability density at the true quantile.

If the tail density is very small, uncertainty in the estimated latency value can be large even with many observations.

## **5.8 Confidence intervals**

For independent observations with sample mean:

\\[ \bar x=\frac{1}{n}\sum\_{i=1}^n x_i \\]

Sample variance:

\\[ s^2=\frac{1}{n-1}\sum\_{i=1}^n(x_i-\bar x)^2 \\]

Standard error:

\\[ SE=\frac{s}{\sqrt n} \\]

A two-sided Student's \\(t\\) confidence interval for the mean is:

\\[ \boxed{ \bar x\pm t\_{1-\alpha/2,n-1}\frac{s}{\sqrt n} } \\]

This is particularly useful for replicated experiments, subject to the assumptions of the method. A 95% frequentist confidence interval describes the long-run coverage of the interval construction procedure, rather than assigning a 95% probability to a fixed parameter after observing the interval.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://itl.nist.gov\&sz=32)

itl.nist.gov



### **Example: repeated benchmark runs**

Suppose five independent trials produce:

```plaintext
98 ms, 101 ms, 99 ms, 105 ms, 97 ms
```

Mean:

\\[ \bar x=100\text{ ms} \\]

Sample variance:

\\[ s^2=\frac{4+1+1+25+9}{4}=10 \\]

Standard deviation:

\\[ s=\sqrt{10}=3.1623\text{ ms} \\]

Standard error:

\\[ SE=\frac{3.1623}{\sqrt5}=1.4142\text{ ms} \\]

For four degrees of freedom:

\\[ t\_{0.975,4}\approx2.776 \\]

Therefore:

\\[ CI\_{95\\%}=100\pm2.776(1.4142) \\]

\\[ \boxed{CI\_{95\\%}\approx[96.07,103.93]\text{ ms}} \\]

## **5.9 Confidence intervals for error and SLO violation rates**

For \\(k\\) failures in \\(n\\) independent trials:

\\[ \hat p=\frac{k}{n} \\]

A useful interval for binomial proportions is the Wilson interval:

\\[ \boxed{ \frac{ \hat p+\frac{z^2}{2n} \pm z\sqrt{\frac{\hat p(1-\hat p)}{n}+\frac{z^2}{4n^2}} }{ 1+\frac{z^2}{n} } } \\]

It generally behaves better than the simplest normal approximation near zero and one.

A special case is zero observed failures.

The approximate 95% upper confidence bound is:

\\[ p\_{\text{upper}}\approx\frac{3}{n} \\]

Therefore, zero failures in 1,000 independent observations does not prove perfect reliability.

The approximate upper bound is:

\\[ \frac{3}{1000}=0.003=0.3\\% \\]

This is sometimes called the rule of three.

It is especially important in banking systems where transaction failures may be rare.

## **5.10 Correlated measurements and effective sample size**

Latency samples often are not independent.

For example, a database stall may affect hundreds of consecutive requests.

Positive autocorrelation reduces the amount of independent information in the sample.

An approximate effective sample size for estimating a stationary process mean is:

\\[ n\_{\text{eff}}\approx \frac{n}{ 1+2\sum\_{k=1}^{\infty}\rho_k } \\]

Where \\(\rho_k\\) is the lag-\\(k\\) autocorrelation.

For an AR(1)-like process:

\\[ \rho_k=\rho^k \\]

Which gives:

\\[ n\_{\text{eff}}\approx n\frac{1-\rho}{1+\rho} \\]

If:

\\[ n=10000,\qquad \rho=0.9 \\]

Then:

\\[ n\_{\text{eff}}\approx526 \\]

Ten thousand correlated measurements may contain considerably less information about the mean than ten thousand independent observations.

Do not blindly apply independent-sample confidence formulas to every request in a queueing system.

## **5.11 Independent replications, batch means and bootstrap methods**

### **Independent replications**

Run the experiment multiple times using:

- Independent random seeds.
- Defined initial conditions.
- Identical workload configuration.
- Controlled environmental conditions.

Then construct intervals from the trial-level results.

### **Batch means**

For a long stationary run, divide observations into sufficiently large contiguous batches:

\\[ B_j=\frac{1}{m}\sum\_{i=(j-1)m+1}^{jm}X_i \\]

Analyze the batch means after verifying that residual correlation is sufficiently small.

### **Bootstrap**

Given observations \\(x_1,\dots,x_n\\):

1. Sample \\(n\\) observations with replacement.
2. Compute the desired statistic.
3. Repeat many times.
4. Analyze the resulting distribution of statistics.

A percentile bootstrap interval uses the appropriate lower and upper quantiles of that simulated statistic distribution.

Ordinary independent bootstrap resampling may destroy time dependence. Use suitable block-bootstrap methods for temporally correlated measurements.

## **5.12 Statistical significance versus engineering significance**

Suppose:

```plaintext
Release A: 100.0 ms
Release B:  99.8 ms
```

With millions of measurements, a 0.2 ms difference might be statistically distinguishable.

But it may have no meaningful business or architectural impact.

An engineering decision should consider:

- Effect size.
- Confidence interval.
- Customer-facing impact.
- SLO compliance.
- Infrastructure cost.
- Complexity introduced.
- Reliability and correctness risks.

For latency regression:

\\[ \text{Regression \\%} = \frac{R\_{\text{new}}-R\_{\text{old}}}{R\_{\text{old}}}\times100 \\]

For speedup:

\\[ \text{Speedup}=\frac{R\_{\text{old}}}{R\_{\text{new}}} \\]

These are different measurements.

Reducing latency from 100 ms to 80 ms means:

- Latency reduction: 20%.
- Speedup: 1.25 times.

# **6. Internal Architecture of a Benchmarking Platform**

## **6.1 High-level architecture**

Workload SpecificationExperiment OrchestratorArrival SchedulerEnvironment ProvisionerBounded Dispatch QueueConcurrent Request WorkersSystem Under TestLatency RecorderServer Metrics CollectorBusiness ReconciliationHistograms and Raw EventsResult AnalyzerBaseline ComparisonArchitecture Decision

### **Component responsibilities**

| Component               | Responsibility                                      |
| ----------------------- | --------------------------------------------------- |
| Experiment orchestrator | Configure and repeat the experiment                 |
| Arrival scheduler       | Generate intended arrival timestamps                |
| Workload generator      | Select operations, payloads and account identifiers |
| Dispatch queue          | Temporarily hold scheduled requests                 |
| Request workers         | Execute asynchronous network requests               |
| Timing recorder         | Capture measurement boundaries                      |
| Metrics collector       | Collect CPU, memory, I/O and queue metrics          |
| Histogram recorder      | Aggregate latency distributions                     |
| Reconciliation engine   | Verify financial correctness                        |
| Result analyzer         | Calculate confidence intervals and regressions      |

## **6.2 Measurement record design**

Each request should have a record resembling:

```csharp
public sealed record RequestMeasurement(
    string LogicalRequestId,
    int AttemptNumber,
    string Operation,
    long ScheduledTimestamp,
    long? DispatchTimestamp,
    long? CompletionTimestamp,
    int? HttpStatusCode,
    string Outcome,
    bool BusinessSucceeded
);
```

Possible outcomes:

```plaintext
Success
BusinessRejected
Timeout
NetworkError
ServerError
AdmissionRejected
GeneratorDropped
Cancelled
UnknownCommitOutcome
```

A logical business request may produce multiple network attempts.

Therefore, a request identifier and an attempt number are both required.

## **6.3 Measurement boundaries and clock selection**

Use monotonic elapsed-time measurements for durations.

### **C#/.NET**

```csharp
long start = Stopwatch.GetTimestamp();

// Measured operation

double elapsedMs =
    Stopwatch.GetElapsedTime(start).TotalMilliseconds;
```

`Stopwatch.GetElapsedTime` calculates elapsed duration from performance-counter timestamps.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



### **Python**

```python
from time import perf_counter_ns

start = perf_counter_ns()

# Measured operation

elapsed_ms = (perf_counter_ns() - start) / 1_000_000
```

Avoid using wall-clock time differences for precise local elapsed-duration measurements.

Wall clocks may be adjusted by synchronization mechanisms or administrative changes.

Use wall-clock timestamps for:

- Audit events.
- Trace correlation.
- Operational reporting.

Use monotonic counters for:

- Request duration.
- Service time.
- Timeouts.
- Scheduling drift.
- Benchmark interval duration.

## **6.4 Timer resolution, precision and accuracy**

These are different concepts.

| Concept    | Meaning                                       |
| ---------- | --------------------------------------------- |
| Resolution | Smallest detectable change                    |
| Precision  | Repeatability or representational granularity |
| Accuracy   | Closeness to the true duration                |
| Overhead   | Cost of performing a measurement              |

A nanosecond-valued timestamp does not guarantee nanosecond measurement accuracy.

A timing function also has its own execution cost.

For very small operations, measure many operations together:

\\[ \hat R= \frac{T\_{\text{batch}}-T\_{\text{overhead}}}{n} \\]

However, overhead subtraction is only valid when the overhead model is appropriate. Operation interactions, compiler optimizations and cache effects may prevent simple subtraction.

## **6.5 Warm-up and steady state**

A managed runtime benchmark may pass through several stages.

0 ms50 ms100 ms150 ms200 ms0s10s20s30s40s50s60s70s80s90s100s

*Illustrative warm-up behavior, not an actual measured trace.*

Warm-up effects include:

- JIT compilation.
- Tiered compilation.
- Profile-guided optimization.
- Database plan compilation.
- Buffer pool warming.
- DNS caching.
- Connection establishment.
- TLS session establishment.
- Application initialization.
- Lazy dependency initialization.

A benchmark can separately report cold-start performance and steady-state performance.

Do not discard every slow observation as warm-up. Garbage collection, cache eviction and recurring infrastructure pauses are part of steady-state behavior when they occur during normal operation.

A practical steady-state detector can evaluate consecutive windows of:

- Mean latency.
- p95 latency.
- Throughput.
- CPU utilization.
- Queue depth.
- Memory growth.

For example, declare a candidate stable interval when several consecutive windows have similar throughput and no sustained queue or memory growth. Validate it against the experiment's expected workload behavior.

## **6.6 Observer effect**

Instrumentation may affect system behavior.

Examples:

- Synchronous request logging.
- Allocating large trace objects per request.
- Calling the timer inside a tight loop.
- Capturing full stack traces.
- Profiling every allocation.
- Writing histogram samples to disk synchronously.

An analytical approximation is:

\\[ D\_{\text{instrumented}}= D\_{\text{original}}+D\_{\text{measurement}} \\]

Real overhead may be nonlinear because instrumentation also changes utilization, cache locality and contention.

## **6.7 Measurement pipeline optimization**

Production-grade benchmark collectors often use:

```plaintext
Worker-local counters
       |
Worker-local histograms
       |
Periodic snapshots
       |
Background aggregation
       |
Time-series database
```

This reduces shared-lock contention.

Histogram merges should preserve:

- Unit consistency.
- Bucket definitions or compatible histogram configuration.
- Observation counts.
- Time windows.
- Workload labels.
- Outcome classifications.

Do not average p99 values across servers and call the result global p99.

# **7. Algorithms and Execution Flows**

## **7.1 Closed-loop workload algorithm**

```plaintext
For each virtual user:
    While experiment is active:
        Select an operation
        Record start time
        Execute operation
        Wait for completion
        Record result and duration
        Wait for think time
```

The completion time of the current operation determines the next operation's start time.

## **7.2 Open-loop workload algorithm**

```plaintext
Initialize intended arrival time

While intended arrival time is inside the test window:
    Wait until intended arrival time, if necessary

    Create logical request
    Store intended arrival timestamp

    If dispatch queue has capacity:
        Enqueue request
    Otherwise:
        Record dropped arrival

    Calculate next intended arrival independently
```

Workers separately:

```plaintext
Read request from dispatch queue
Record actual dispatch timestamp
Execute request
Record completion timestamp and outcome
```

The critical property:

\\[ a\_{i+1}\text{ is independent of }c_i \\]

Provided this is the intended workload model.

A scheduler that silently waits for overloaded workers before calculating the next arrival is no longer faithfully generating that external arrival process.

## **7.3 Absolute scheduling versus relative delay**

Incorrect constant-rate scheduling:

```python
while running:
    await send_request()
    await asyncio.sleep(interval)
```

This is completion-dependent.

Even without awaiting the request itself, repeated relative sleeps can accumulate scheduling drift.

A better conceptual model:

```python
next_due = test_start + index * interval
delay = next_due - monotonic_time()
```

Record the original intended timestamp even if dispatch is late.

Remember that a normal operating system scheduler is not a hard real-time scheduler.

## **7.4 Overloaded generator handling**

If all worker slots are occupied, the generator can:

1. Queue the request.
2. Drop the request.
3. Reject the test configuration.
4. Scale generator capacity.

It must not silently omit the request.

The benchmark result should include separate counters for missed and dropped arrivals. Tools such as k6 expose dropped iterations when planned work cannot be started.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://grafana.com\&sz=32)

Grafana k6 documentation



## **7.5 Coordinated omission correction algorithm**

Suppose an observed latency is \\(L\\), and the expected measurement interval is \\(\Delta\\).

A histogram correction algorithm creates additional estimated observations:

\\[ L-\Delta,\quad L-2\Delta,\quad L-3\Delta,\dots \\]

Continue while the additional value is at least \\(\Delta\\).

The algorithm is:

```plaintext
Record actual latency L
missing = L - expected_interval

While missing >= expected_interval:
    Record synthetic latency missing
    missing -= expected_interval
```

This estimates observations that may have been missed while the measurement process was waiting.

**Important:** these are modeled observations, not actual requests.

HdrHistogram supports correction when recording values or afterward. Applying both methods to the same omission would double-correct the histogram.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



## **7.6 Coordinated omission is not always correctable**

Histogram correction cannot recover:

- Actual missing request payloads.
- True business outcomes.
- Account-level contention.
- Additional downstream requests.
- Database lock amplification.
- Retry storms.
- Real queueing work after the stall.
- Changes in priority scheduling.
- Unknown arrival patterns.

The preferred approach is to construct a benchmark with correct arrival scheduling and record all outcomes from the beginning.

# **8. Internal Diagrams and Coordinated Omission**

## **8.1 What is coordinated omission?**

**Coordinated omission** occurs when a measurement process systematically omits observations because its ability to collect them depends on the behavior of the system being measured.

The benchmark is effectively missing samples at the very moment when performance is worst.

Consider an application that normally responds in 10 ms. The external workload is supposed to issue one request every 100 ms.

A one-second server stall occurs.

### **Closed-loop measurement**

```plaintext
Time (ms)

0       100     200                 1000
|--------|-------|---------------------|
Request 1
  Response
        Request 2
          [---------- STALL ----------]
                                      Response
                                      Next request
```

The client records one unusually slow request but does not issue the other expected requests during the stall.

### **Open-loop measurement**

```plaintext
Time (ms)

0       100     200     300     400     500
|--------|-------|-------|-------|-------|

Request 1
        Request 2 [---- waits ------------>
                Request 3 [--- waits ----->
                        Request 4 [-- waits>
                                Request 5 [>
```

Requests continue arriving.

They experience different amounts of queueing delay.

## **8.2 Interactive coordinated omission demonstration**

The simplified demonstration below models:

- A periodic sampling stream.
- A stall affecting the completion of scheduled probes.
- No additional processing queue after the stall.

It compares a closed measurement process with reconstructed scheduled observations.

### **How coordinated omission hides slow requests**

Expected measurement interval

100 ms

System stall duration

1000 ms

Measurement window

10 s

Closed-loop observations

# **90**

10 scheduled observations omitted

Scheduled observations

# **100**

All intended observations represented

p50

Latency

Closed

10 ms

Scheduled

10 ms

p95

Latency

Closed

10 ms

Scheduled

510 ms

p99

Latency

Closed

1010 ms

Scheduled

910 ms

Illustrative fixed-grid probe model. Real queued requests consume service capacity and can experience even greater latency.

## **8.3 Load-generator scheduling delay versus server delay**

Suppose:

```plaintext
Intended arrival           100 ms
Actual dispatch            450 ms
Server receives request   455 ms
Processing begins         600 ms
Processing completes      620 ms
Client receives response  625 ms
```

Measured from dispatch:

\\[ R\_{\text{dispatch}}=625-450=175\text{ ms} \\]

Measured from intended arrival:

\\[ R\_{\text{intended}}=625-100=525\text{ ms} \\]

Measured from server processing start:

\\[ R\_{\text{processing}}=620-600=20\text{ ms} \\]

All three measurements are valid for their respective boundaries.

Only one captures the delay experienced relative to the benchmark's intended arrival.

## **8.4 Controlled discrete-event experiment**

I executed a deterministic Python simulation with:

| Parameter             | Value                    |
| --------------------- | ------------------------ |
| Arrival window        | 10 seconds               |
| Intended arrival rate | 10 RPS                   |
| Arrival interval      | 100 ms                   |
| Normal service time   | 10 ms                    |
| Server stall          | 5–6 seconds              |
| Server workers        | 1                        |
| Scheduling            | First come, first served |
| Percentile definition | Nearest rank             |

Three measurement approaches were compared:

1. Open-loop scheduled requests with actual simulated queueing.
2. Closed-loop paced client that does not catch up on missed arrivals.
3. Closed-loop histogram with synthetic omission correction.

Actual output from the simulation:

| Metric                   | Open-loop | Closed-loop | Corrected histogram |
| ------------------------ | --------- | ----------- | ------------------- |
| Observations             | 100       | 91          | 100                 |
| Mean                     | 70.60 ms  | 20.99 ms    | 65.00 ms            |
| p50                      | 10 ms     | 10 ms       | 10 ms               |
| p95                      | 560 ms    | 10 ms       | 510 ms              |
| p99                      | 920 ms    | 1,010 ms    | 910 ms              |
| p99.9                    | 1,010 ms  | 1,010 ms    | 1,010 ms            |
| Observations over 300 ms | 8         | 1           | 8                   |

Open-loop

Closed-loop

Corrected histogram

0 ms300 ms600 ms900 ms1.2K msMeanp50p95p99p99.9

### **Why is closed-loop p99 higher in this particular experiment?**

Because the closed-loop measurement contains only 91 observations.

Under nearest-rank quantiles:

\\[ \lceil0.99(91)\rceil=91 \\]

The p99 is therefore the maximum observation.

The p95 and mean, however, dramatically underestimate the affected part of the intended workload.

This is an important result:

> Coordinated omission does not guarantee every individual reported quantile will be smaller. It distorts the distribution and the apparent frequency of slow observations.

### **Why is the corrected histogram not identical to the open-loop result?**

The correction algorithm subtracts 100 ms for each synthetic observation.

But in the open-loop experiment, scheduled requests accumulate actual queueing work. Each queued request requires another 10 ms of service.

Consequently, reconstructed latencies are not exact replacements for actual queued requests.

These are executed simulation results, not measurements from a deployed network application.

# **9. Worked Engineering Calculations**

## **9.1 Benchmark duration estimation**

Suppose we want to collect one million requests to estimate high latency percentiles.

At 2,000 RPS:

\\[ T=\frac{N}{X} \\]

\\[ T=\frac{1,000,000}{2000}=500\text{ s} \\]

\\[ \boxed{T=8.33\text{ minutes}} \\]

However, if we only care about transfer requests, which represent 20% of traffic:

\\[ X\_{\text{transfer}}=2000(0.2)=400 \\]

\\[ T\_{\text{transfer}}=\frac{1,000,000}{400} \\]

\\[ \boxed{T\_{\text{transfer}}=41.67\text{ minutes}} \\]

This excludes warm-up, cooldown, test orchestration and independent replications.

## **9.2 Load-generator concurrency estimation**

Using Little's Law:

\\[ L=\lambda W \\]

Suppose:

- Target arrival rate: 2,000 RPS.
- Mean response time: 54 ms.

\\[ L=2000(0.054)=108 \\]

Approximately 108 requests are in flight on average during stable operation.

During overload, response time increases to two seconds:

\\[ L=2000(2)=4000 \\]

A generator that supports only 500 outstanding requests may not sustain the intended arrival rate.

Under a fixed concurrency ceiling and stable mean response time:

\\[ X\lesssim\frac{500}{2}=250\text{ RPS} \\]

The remainder must be queued, rejected or recorded as missed arrivals.

## **9.3 Interactive benchmark planning calculator**

### **Benchmark workload and measurement planner**

Target arrival rate

2,000 RPS

Expected mean response time

54 ms

Measurement duration

60 s

Transfer workload mixture

20%

Random trace sampling rate

10%

Mean in-flight requests

# **108**

Scheduled requests

# **120,000**

Expected transfer requests

## **24,000**

Expected sampled transfer traces

## **2,400**

Expected p99.9 tail observations among sampled transfers

## **2.40**

Arrival interval

## **0.500 ms**

Concurrency is a steady-state average, not a safe maximum worker allocation. Scheduled and sampled counts assume the configured workload is generated correctly.

## **9.4 Quantifying measurement bias**

An estimator's bias is:

\\[ \operatorname{Bias}(\hat\theta)=E[\hat\theta]-\theta \\]

Its mean squared error is:

\\[ \operatorname{MSE}(\hat\theta) =E[(\hat\theta-\theta)^2] \\]

Expanding:

\\[ \boxed{ \operatorname{MSE}= \operatorname{Var}(\hat\theta)+ \operatorname{Bias}(\hat\theta)^2 } \\]

Increasing sample size generally reduces variance under appropriate assumptions, but may not eliminate systematic bias.

For the controlled coordinated omission experiment, compare the observed arithmetic means:

\\[ 70.60-20.989=49.611\text{ ms} \\]

The closed-loop mean is approximately:

\\[ \frac{70.60-20.989}{70.60}\times100 \approx70.27\\% \\]

lower than the open-loop mean.

This is a difference between two deterministic experiment measurements, not a statistical estimate of expected bias across repeated trials.

## **9.5 Survivorship bias**

Suppose a banking benchmark produces:

| Outcome        | Requests | Mean observed duration |
| -------------- | -------- | ---------------------- |
| Successful     | 9,500    | 40 ms                  |
| Timeout        | 400      | 1,000 ms               |
| Server failure | 100      | 500 ms                 |

If we report only successes:

\\[ R\_{\text{success}}=40\text{ ms} \\]

But the mean observed time until a terminal client outcome is:

\\[ R\_{\text{all outcomes}} = \frac{9500(40)+400(1000)+100(500)}{10000} \\]

\\[ \boxed{R\_{\text{all outcomes}}=83\text{ ms}} \\]

This does not reveal the eventual duration of timed-out backend work. Those observations may be censored by the timeout.

A complete report must distinguish:

- Successful-request latency.
- Client-observed time to terminal outcome.
- Timeout and failure rates.
- Eventual backend completion.
- Unknown transaction outcomes.

## **9.6 Regression comparison calculator**

### **Performance regression calculator**

Baseline p99

280 ms

Candidate p99

320 ms

p99 SLO

300 ms

Relative latency change

# **+14.29%**

Candidate against SLO

## **Outside SLO**

This compares point estimates. Independent repeated trials are still required to quantify experimental uncertainty.

# **10. Engineering Alternatives and Trade-offs**

## **10.1 Synthetic versus production workloads**

| Dimension                      | Synthetic workload             | Production trace replay        |
| ------------------------------ | ------------------------------ | ------------------------------ |
| Control                        | High                           | Depends on trace quality       |
| Reproducibility                | High                           | Potentially high               |
| Realism                        | Depends on model               | Generally higher               |
| Rare workload behavior         | Explicitly configurable        | Preserved if captured          |
| Security                       | Easier with fabricated records | Requires strict sanitization   |
| Statistical isolation          | Easier                         | More difficult                 |
| Investigation of new workloads | Flexible                       | Limited by historical behavior |

A recommended enterprise strategy uses both:

- Synthetic workloads to isolate individual performance effects.
- Representative sanitized workload replay to validate assumptions.
- Controlled production observation to validate real operating behavior.

## **10.2 Constant-rate versus Poisson traffic**

Two workloads may both average 2,000 RPS.

| Property              | Constant-rate               | Poisson                      |
| --------------------- | --------------------------- | ---------------------------- |
| Interarrival variance | Zero                        | Positive                     |
| Bursts                | Absent if strictly periodic | Random short-term clustering |
| Queueing              | Often lower                 | Often higher                 |
| Reproducibility       | Very straightforward        | Reproducible with seed       |
| Best application      | Controlled baseline         | Random independent arrivals  |

Neither fully models correlated real-world bursts.

Bank salary-credit processing, market openings and scheduled settlement events may require additional nonstationary workload models.

## **10.3 Raw recording versus histograms**

| Property                       | Raw events                 | Histograms                              |
| ------------------------------ | -------------------------- | --------------------------------------- |
| Storage cost                   | High                       | Low to moderate                         |
| Arbitrary later analysis       | Excellent                  | Limited by aggregation                  |
| Time-order preservation        | Yes                        | Only with separate time windows         |
| Quantile precision             | Exact for observed samples | Approximate depending on representation |
| Distributed merging            | Expensive                  | Efficient with compatible schemas       |
| Coordinated omission diagnosis | Possible from arrival logs | Limited without scheduling metadata     |

An effective design may retain:

- Full request counters.
- Mergeable latency histograms.
- Random samples of successful requests.
- Detailed traces for selected errors.
- Full logical-request reconciliation in banking test environments.

## **10.4 Test duration versus test cost**

Short tests are useful for:

- Pull-request regression checks.
- Microbenchmarks.
- Quick component comparisons.

Long tests are required for:

- Memory leaks.
- Connection leaks.
- Periodic garbage collection.
- Database checkpoints.
- Compaction cycles.
- Transaction-log maintenance.
- Cache eviction cycles.
- Background jobs.
- End-of-day banking processing.

A five-minute test cannot establish the absence of defects that emerge after eight hours.

## **10.5 Controlled experiments versus realistic experiments**

A controlled experiment answers:

> Does changing this specific variable improve performance under these conditions?

A realistic end-to-end experiment answers:

> Does the resulting architecture satisfy our business requirements under representative operating conditions?

Both are necessary.

# **11. Performance, Capacity and Benchmark Interpretation**

## **11.1 Throughput saturation**

Under increasing offered load, a system generally passes through several operating regions.

Completed throughputIdeal throughput

0 RPS2.5K RPS5K RPS7.5K RPS10K RPS5001000200030003750450060008000

*Conceptual saturation and throughput-collapse curve. The post-saturation decline is possible, not inevitable.*

### **Performance regions**

| Region              | Behavior                                                |
| ------------------- | ------------------------------------------------------- |
| Underloaded         | Throughput closely follows arrivals                     |
| Efficient operation | Resources utilized with acceptable latency              |
| Saturation knee     | Queueing grows rapidly                                  |
| Saturation          | Resource capacity limits completion throughput          |
| Overload            | Queue growth, rejection and timeouts                    |
| Collapse            | Wasted work and contention may reduce useful throughput |

The capacity limit should not be determined solely from throughput.

A system may complete 3,750 RPS while violating all meaningful latency requirements.

## **11.2 Queue growth under overload**

If:

\\[ \lambda>\mu \\]

Then a fluid approximation of queue growth is:

\\[ \frac{dQ}{dt}=\lambda-\mu \\]

After time \\(t\\):

\\[ Q(t)\approx Q(0)+(\lambda-\mu)t \\]

Assume:

\\[ \lambda=4000,\qquad \mu=3750 \\]

After 60 seconds:

\\[ \Delta Q=(4000-3750)(60)=15000 \\]

Approximately 15,000 additional requests are accumulated under the simplified constant-rate fluid model.

This backlog is not eliminated merely because the benchmark's measurement window ends.

## **11.3 Interactive overload and recovery calculator**

### **Queue growth and overload recovery**

Offered load

4000 RPS

Service capacity

3750 RPS

Overload duration

60 s

Arrival rate after overload

2000 RPS

Offered demand / capacity

# **106.7%**

Estimated accumulated backlog

# **15,000**

Waiting time at end of burst

## **4.00 s**

Backlog recovery time

## **8.57 s**

Deterministic fluid approximation with an initially empty, unlimited FIFO queue, constant service capacity and no abandoned or dropped requests.

## **11.4 Maximum sustainable capacity**

Distinguish:

### **Theoretical capacity**

\\[ X\_{\max}=\min_j\frac{m_j}{D_j} \\]

This assumes modeled resources are the relevant constraints.

### **SLO-constrained capacity**

\\[ X\_{\text{SLO}} = \sup\\{X: q\_{0.99}(R_X)\le R\_{\text{target}}, \ e_X\le e\_{\text{target}}, \ \text{stable queues}\\} \\]

### **Operational capacity**

The workload that can safely be supported while accounting for:

- Failure scenarios.
- Traffic variability.
- Capacity headroom.
- Background processing.
- Resource quotas.
- Data growth.
- Deployment activity.
- Business-critical workload protection.

Therefore:

\\[ X\_{\text{operational}} \text{ may be substantially below } X\_{\max} \\]

## **11.5 Capacity versus useful work**

Suppose:

- 4,000 requests per second reach an API.
- 1,000 are retry attempts.
- 3,000 are distinct business operations.
- 2,700 business operations succeed.

Then:

\\[ X\_{\text{attempt}}=4000 \\]

\\[ X\_{\text{goodput}}=2700 \\]

\\[ \eta\_{\text{useful}}=\frac{2700}{4000}=67.5\\% \\]

Increasing attempted RPS without increasing successful business goodput is not necessarily an improvement.

# **12. Correctness and Benchmark Invariants**

A benchmark is software. It must itself satisfy correctness requirements.

## **12.1 Request conservation**

For a defined arrival cohort:

\\[ N\_{\text{scheduled}} = N\_{\text{dispatched}}+ N\_{\text{generator-dropped}}+ N\_{\text{pending-dispatch}}+ N\_{\text{cancelled-before-dispatch}} \\]

For dispatched attempts:

\\[ N\_{\text{dispatched}} = N\_{\text{terminal}}+ N\_{\text{outstanding}} \\]

After a complete drain, outstanding requests should either be zero or explicitly classified as unresolved.

These equations require mutually exclusive statuses.

Do not mix logical requests with individual retry attempts.

## **12.2 Outstanding request conservation**

For a time interval:

\\[ L(t_2)=L(t_1)+A(t_1,t_2)-C(t_1,t_2) \\]

Where departures include completions and other terminal outcomes that remove requests from the tracked system.

This equation helps validate queue metrics and reconcile arrival and completion counters.

## **12.3 Timing invariants**

For local monotonic timestamps:

\\[ c_i\ge d_i\ge a_i \\]

If the scheduler intentionally allows early dispatch, the last condition changes and early-arrival error should be measured separately.

Other invariants:

\\[ R_i\ge0 \\]

\\[ N\_{\text{histogram}}=N\_{\text{recorded outcomes}} \\]

For empirical quantiles:

\\[ q\_{0.50}\le q\_{0.95}\le q\_{0.99}\le q\_{0.999} \\]

## **12.4 Histogram consistency**

Suppose:

```plaintext
Recorded terminal outcomes: 100,000
Latency histogram count:      98,500
```

The missing 1,500 observations must be explained.

Perhaps failures were excluded intentionally, but this must be documented. An unexplained discrepancy indicates a measurement defect.

## **12.5 Banking correctness invariants**

Performance tests must not break the correctness foundations from Lesson 007.

For each posted transfer:

\\[ \sum \text{signed journal amounts}=0 \\]

For a fee-free internal transfer:

\\[ B\_{\text{source}}'+B\_{\text{destination}}' = B\_{\text{source}}+B\_{\text{destination}} \\]

Additional invariants:

- Each idempotency key has at most one successful financial effect.
- Each committed transfer has the required journal records.
- The transfer amount and currency are valid.
- Balance constraints are enforced.
- Audit records remain traceable.
- Financial reconciliation has no unexplained differences.

A benchmark that disables transaction durability, authentication or business validation is measuring a different system.

# **13. Failures, Reliability, Security and Measurement Bias**

## **13.1 Common sources of benchmark bias**

| Bias                 | Example                                      | Mitigation                                     |
| -------------------- | -------------------------------------------- | ---------------------------------------------- |
| Selection bias       | Test only fast endpoints                     | Representative workload                        |
| Survivorship bias    | Exclude failed requests                      | Record all terminal outcomes                   |
| Sampling bias        | Oversample successful requests               | Known sampling probabilities                   |
| Coordinated omission | Wait for slow response before sampling again | Correct open-loop scheduling where appropriate |
| Warm-cache bias      | Entire dataset fits in memory                | Representative dataset and cache states        |
| Temporal bias        | Test only during quiet periods               | Multiple operating periods                     |
| Workload bias        | Uniform random account access                | Model skew and hot accounts                    |
| Environment bias     | Test on oversized developer machine          | Match production resource constraints          |
| Observer effect      | Synchronous instrumentation                  | Measure and control collection overhead        |
| Order effects        | Run A before B every time                    | Randomize or alternate trial order             |
| Confirmation bias    | Publish only favorable trials                | Predefine analysis and acceptance criteria     |

## **13.2 Timeout censoring and unknown outcomes**

Consider a bank transfer:

```plaintext
0 ms       Client sends transfer
1000 ms    Client timeout
1200 ms    Database commits transfer
```

From the client's perspective, the request timed out.

From the database's perspective, the transaction succeeded.

The client's observed timeout duration is not an exact measurement of eventual backend completion time.

Retrying without idempotency protection could create a duplicate financial effect.

A reliable benchmark separates:

- Client failure.
- Server failure.
- Business failure.
- Unknown outcome.
- Eventual successful commit.
- Duplicate attempts.

## **13.3 Instrumentation failure**

Benchmark collection can itself fail because of:

- Full telemetry queues.
- Disk capacity exhaustion.
- Lost trace export.
- Metrics scraper gaps.
- Histogram overflow.
- Clock adjustments.
- Integer counter overflow.
- Worker crashes.
- Load-generator network errors.

The test should publish measurement completeness metrics alongside performance statistics.

## **13.4 Failure injection**

Benchmark scenarios should eventually include:

| Failure                     | Expected investigation                    |
| --------------------------- | ----------------------------------------- |
| Application instance loss   | N−1 capacity                              |
| Database failover           | Throughput interruption and recovery      |
| Slow fraud provider         | Fan-out tail amplification                |
| Cache outage                | Database demand amplification             |
| Storage pause               | Transaction backlog and commit latency    |
| Network degradation         | Retries and timeout amplification         |
| Message broker backpressure | Outbox backlog growth                     |
| Hot-account contention      | Serialized transaction throughput         |
| CPU throttling              | Increased processing and scheduling delay |

These experiments belong in authorized, isolated, controlled environments with safeguards.

## **13.5 Banking workload security**

Avoid:

- Production customer identifiers.
- Actual account balances.
- Real credentials.
- Sensitive authentication tokens.
- Unmasked transaction descriptions.
- Production payment destinations.

Use synthetic or appropriately anonymized transaction data and explicitly prevent test payment instructions from reaching real settlement networks.

Performance test reports should also exclude sensitive payloads and security secrets.

# **14. Technology Comparison and Implementation Investigation**

## **14.1 Benchmarking tools**

| Tool            | Main application                         | Important considerations                                     |
| --------------- | ---------------------------------------- | ------------------------------------------------------------ |
| BenchmarkDotNet | .NET microbenchmarks                     | Managed runtime warm-up, allocation and iteration controls   |
| Python `timeit` | Python microbenchmarks                   | Repeated local timing; limited system-wide scope             |
| pyperf          | Python performance experiments           | Isolated worker runs and stability analysis                  |
| k6              | API and end-to-end workload tests        | Open and closed workload executors                           |
| Apache JMeter   | API, integration and protocol tests      | Workload configuration and generator resource usage          |
| Gatling         | High-concurrency workload tests          | Arrival and concurrency modeling                             |
| wrk2            | HTTP throughput and latency benchmarking | Designed for rate-controlled HTTP workload measurement       |
| hey / wrk       | Simple HTTP load testing                 | Understand the specific tool's workload and timing semantics |
| HdrHistogram    | Latency recording                        | Quantile aggregation and optional omission correction        |
| Prometheus      | Time-series metric collection            | Histogram configuration and aggregation boundaries           |
| OpenTelemetry   | Distributed telemetry                    | Trace sampling and instrumentation overhead                  |
| fio             | Storage performance                      | Block size, read/write mix and I/O depth                     |
| pgbench         | PostgreSQL performance                   | Transaction definitions and database workload modeling       |
| SQLQueryStress  | SQL Server query workload generation     | Concurrency and database-specific workload design            |

Use a tool appropriate to the measurement question. A storage benchmark cannot establish full bank transfer throughput, and an HTTP benchmark cannot establish financial correctness by itself.

## **14.2 BenchmarkDotNet execution internals**

BenchmarkDotNet organizes microbenchmark execution into stages that include:

```plaintext
Build isolated benchmark target
           |
Launch benchmark process
           |
Determine invocation counts
           |
Evaluate measurement overhead
           |
Warm up workload
           |
Measure workload iterations
           |
Analyze results
```

Its isolated build and execution process, warm-up, overhead evaluation and measurement stages address many common managed-runtime benchmarking problems.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://benchmarkdotnet.org\&sz=32)

BenchmarkDotNet



This is preferable to simplistic single-call timing when investigating small C# operations.

## **14.3 HdrHistogram internals**

A conceptual architecture:

Latency valueMagnitude mappingBucket and sub-bucketIncrement countHistogram snapshotCumulative count scanApproximate quantileMerge compatiblehistograms

HdrHistogram represents a wide range of integer measurements with configurable significant-digit precision. It avoids retaining every raw observation and supports efficient statistical aggregation.

Important configuration choices:

- Lowest relevant measurement magnitude.
- Highest trackable latency.
- Number of significant digits.
- Time unit.
- Count range.
- Concurrent recording strategy.
- Whether and where omission correction is applied.

If a measurement exceeds the configured histogram range, handle that explicitly. Silently discarding extreme values would bias the tail.

## **14.4 Histogram versus distributed tracing**

Histogram:

```plaintext
How often did requests exceed 300 ms?
```

Distributed tracing:

```plaintext
Why did this particular request take 824 ms?
```

Metrics identify the scope of the problem.

Traces investigate individual execution paths.

Logs and business reconciliation explain detailed outcomes.

All three are useful, but they are not interchangeable.

# **15. Standalone C#/.NET and Python Implementations**

## **15.1 C# — coordinated omission simulator**

The following standalone application implements the deterministic experiment from Section 8.

It uses no external packages and is suitable for a modern .NET console project.

```bash
dotnet new console -n QueueingBenchmarkLab
cd QueueingBenchmarkLab
```

Replace `Program.cs`:

```csharp
using System;
using System.Collections.Generic;
using System.Linq;

static double Percentile(
    IReadOnlyCollection<long> values,
    double p)
{
    if (values.Count == 0)
        throw new ArgumentException("Empty sample");

    if (p <= 0 || p > 1)
        throw new ArgumentOutOfRangeException(nameof(p));

    long[] ordered = values.OrderBy(x => x).ToArray();

    int rank = (int)Math.Ceiling(p * ordered.Length);

    return ordered[rank - 1];
}

static List<long> Simulate(bool openLoop)
{
    const long interval = 100;
    const long serviceTime = 10;
    const long measurementEnd = 10_000;

    const long stallStart = 5_000;
    const long stallEnd = 6_000;

    long arrival = 0;
    long serverFree = 0;

    var latencies = new List<long>();

    while (arrival < measurementEnd)
    {
        long processingStart =
            Math.Max(arrival, serverFree);

        long completion =
            processingStart + serviceTime;

        bool intersectsStall =
            processingStart <= stallStart &&
            stallStart < completion;

        bool startsDuringStall =
            processingStart >= stallStart &&
            processingStart < stallEnd;

        if (intersectsStall || startsDuringStall)
        {
            completion =
                Math.Max(processingStart, stallEnd)
                + serviceTime;
        }

        latencies.Add(completion - arrival);

        serverFree = completion;

        arrival = openLoop
            ? arrival + interval
            : Math.Max(arrival + interval, completion);
    }

    return latencies;
}

static List<long> CorrectOmission(
    IEnumerable<long> recorded,
    long expectedInterval)
{
    if (expectedInterval <= 0)
        throw new ArgumentOutOfRangeException(
            nameof(expectedInterval));

    var corrected = new List<long>();

    foreach (long latency in recorded)
    {
        if (latency < 0)
            throw new ArgumentOutOfRangeException(
                nameof(recorded));

        corrected.Add(latency);

        for (
            long missing = latency - expectedInterval;
            missing >= expectedInterval;
            missing -= expectedInterval)
        {
            corrected.Add(missing);
        }
    }

    return corrected;
}

static void Report(string name, List<long> values)
{
    Console.WriteLine(name);
    Console.WriteLine($"Count: {values.Count}");
    Console.WriteLine($"Mean: {values.Average():F3} ms");
    Console.WriteLine($"p50: {Percentile(values, .50)} ms");
    Console.WriteLine($"p95: {Percentile(values, .95)} ms");
    Console.WriteLine($"p99: {Percentile(values, .99)} ms");
    Console.WriteLine($"p99.9: {Percentile(values, .999)} ms");
    Console.WriteLine($"Maximum: {values.Max()} ms");
    Console.WriteLine(
        $"Above 300 ms: {values.Count(x => x > 300)}");

    Console.WriteLine();
}

static void Require(bool condition, string message)
{
    if (!condition)
        throw new InvalidOperationException(message);
}

var open = Simulate(openLoop: true);
var closed = Simulate(openLoop: false);
var corrected = CorrectOmission(closed, 100);

Require(open.Count == 100, "Open count mismatch");
Require(closed.Count == 91, "Closed count mismatch");

Require(
    corrected.Count == 100,
    "Corrected count mismatch");

Require(
    Percentile(open, .95) == 560,
    "Open p95 mismatch");

Require(
    Percentile(closed, .95) == 10,
    "Closed p95 mismatch");

Require(
    Percentile(corrected, .95) == 510,
    "Corrected p95 mismatch");

Report("Open-loop", open);
Report("Closed-loop", closed);
Report("Corrected", corrected);
```

Run:

```bash
dotnet run -c Release
```

The expected results are the same deterministic values shown in Section 8.

**Execution status:** the algorithm was executed in Python. The C# version was not compiled or run in this environment because the .NET SDK is unavailable.

## **15.2 C# — BenchmarkDotNet microbenchmark**

To compare two equivalent summation implementations:

```bash
dotnet new console -n SumBenchmark
cd SumBenchmark
dotnet add package BenchmarkDotNet
```

`Program.cs`:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Linq;

BenchmarkRunner.Run<SumBenchmarks>();

[MemoryDiagnoser]
public class SumBenchmarks
{
    private int[] data = null!;

    [Params(100, 10_000, 1_000_000)]
    public int Count { get; set; }

    [GlobalSetup]
    public void Setup()
    {
        data = Enumerable.Range(0, Count).ToArray();
    }

    [Benchmark(Baseline = true)]
    public long ManualLoop()
    {
        long sum = 0;

        foreach (int value in data)
            sum += value;

        return sum;
    }

    [Benchmark]
    public long LinqSum()
    {
        return data.Sum(x => (long)x);
    }
}
```

Run:

```bash
dotnet run -c Release
```

Engineering details:

- Data generation is outside the measured methods.
- Both implementations return equivalent results.
- The accumulated result is `long`, avoiding overflow for the supplied ranges.
- Multiple dataset sizes are tested.
- Memory diagnostics are enabled.
- Release mode is used.

Do not assume either implementation is always faster across architectures, runtime versions and data sizes. Measure it.

## **15.3 Python — deterministic coordinated omission simulator**

This is the standalone Python implementation corresponding to the executed deterministic experiment.

```python
import math
from statistics import mean


def percentile(values, p):
    if not values:
        raise ValueError("Empty sample")

    if not 0 < p <= 1:
        raise ValueError("Invalid percentile")

    ordered = sorted(values)
    rank = math.ceil(p * len(ordered))

    return ordered[rank - 1]


def simulate(open_loop):
    interval = 100
    service = 10
    measurement_end = 10_000

    stall_start = 5_000
    stall_end = 6_000

    arrival = 0
    server_free = 0

    latencies = []

    while arrival < measurement_end:
        start = max(arrival, server_free)
        finish = start + service

        intersects_stall = (
            start <= stall_start < finish
        )

        starts_during_stall = (
            stall_start <= start < stall_end
        )

        if intersects_stall or starts_during_stall:
            finish = max(start, stall_end) + service

        latencies.append(finish - arrival)

        server_free = finish

        if open_loop:
            arrival += interval
        else:
            arrival = max(
                arrival + interval,
                finish
            )

    return latencies


def correct_omission(values, interval):
    if interval <= 0:
        raise ValueError("Interval must be positive")

    corrected = []

    for value in values:
        if value < 0:
            raise ValueError("Negative latency")

        corrected.append(value)

        missing = value - interval

        while missing >= interval:
            corrected.append(missing)
            missing -= interval

    return corrected


def report(name, values):
    print(
        name,
        {
            "count": len(values),
            "mean": round(mean(values), 3),
            "p50": percentile(values, .50),
            "p95": percentile(values, .95),
            "p99": percentile(values, .99),
            "p99.9": percentile(values, .999),
            "max": max(values),
            "above_300": sum(
                x > 300 for x in values
            )
        }
    )


if __name__ == "__main__":
    opened = simulate(True)
    closed = simulate(False)

    corrected = correct_omission(closed, 100)

    report("Open", opened)
    report("Closed", closed)
    report("Corrected", corrected)

    assert len(opened) == 100
    assert len(closed) == 91
    assert len(corrected) == 100

    assert percentile(opened, .95) == 560
    assert percentile(closed, .95) == 10
    assert percentile(corrected, .95) == 510
```

This simulation advances virtual time. It does not sleep for ten physical seconds.

That makes it deterministic, fast and suitable for algorithm verification.

## **15.4 Python — actual controlled CPU microbenchmark**

This experiment compares two implementations of integer summation.

```python
import random
import statistics
import time

data = list(range(10_000))


def manual_loop():
    total = 0

    for value in data:
        total += value

    return total


def builtin_sum():
    return sum(data)


assert manual_loop() == builtin_sum()
assert builtin_sum() == 49_995_000

# Warm-up, outside the measurement window.
for _ in range(30):
    manual_loop()
    builtin_sum()

randomizer = random.Random(7)

samples = {
    "manual_loop": [],
    "builtin_sum": [],
}

trials = 15
operations = 100

for _ in range(trials):
    functions = [manual_loop, builtin_sum]

    # Reduce systematic ordering bias.
    randomizer.shuffle(functions)

    for function in functions:
        start = time.perf_counter_ns()

        for _ in range(operations):
            function()

        elapsed = time.perf_counter_ns() - start

        microseconds_per_operation = (
            elapsed / operations / 1_000
        )

        samples[function.__name__].append(
            microseconds_per_operation
        )

for name, values in samples.items():
    print(name)
    print("Median:", statistics.median(values))
    print("Minimum:", min(values))
    print("Maximum:", max(values))
```

### **Actual execution results**

I ran the equivalent experiment with Python 3.12.16 in the current execution environment.

| Implementation     | Median time per operation | Minimum trial average | Maximum trial average |
| ------------------ | ------------------------- | --------------------- | --------------------- |
| Manual Python loop | 183.106 µs                | 177.253 µs            | 220.430 µs            |
| Built-in `sum`     | 67.835 µs                 | 65.683 µs             | 81.324 µs             |

0 µs50 µs100 µs150 µs200 µsManual loopBuilt-in sum

Measured median speedup:

\\[ \frac{183.106}{67.835}\approx2.70 \\]

Measured median latency reduction:

\\[ \frac{183.106-67.835}{183.106}\times100 \approx62.95\\% \\]

The built-in implementation was faster in this particular environment and workload.

Limitations:

- This is a real wall-duration microbenchmark, not a simulation.
- Each sample is a batch average, not an individual-operation latency.
- The environment was not a dedicated isolated benchmark machine.
- Fifteen rounds were executed in one process.
- Garbage collection, interpreter state and host scheduling were not fully isolated.
- The result should not be generalized to unrelated workloads or other runtimes.

The distinction between real measurements and virtual-time simulation results is essential.

# **16. Complete Enterprise Banking Performance Benchmarking Case Study**

This case study consolidates the engineering concepts from Lessons 011–019 and applies the benchmarking methodology of Lesson 020.

We will design and evaluate the performance of a digital banking platform supporting:

- Account balance inquiries.
- Internal money transfers.
- Account statement requests.
- Double-entry financial accounting.
- Fraud and risk evaluation.
- Transaction auditing.
- Asynchronous notifications.
- Database replication.

## **16.1 Business and performance requirements**

The following requirements are illustrative engineering targets for our banking system.

| Requirement                                               | Target                                               |
| --------------------------------------------------------- | ---------------------------------------------------- |
| Normal incoming API traffic                               | 2,000 RPS                                            |
| Peak workload                                             | 2,625 RPS                                            |
| Balance inquiry workload                                  | 70%                                                  |
| Transfer workload                                         | 20%                                                  |
| Statement workload                                        | 10%                                                  |
| Transfer p99 latency                                      | ≤ 300 ms                                             |
| Successful business transfer rate under normal conditions | ≥ 400 TPS offered, with an explicit success SLO      |
| Storage utilization operating target                      | ≤ 70%                                                |
| Application availability                                  | Survive one application instance failure             |
| Duplicate financial effects                               | Zero observed in correctness tests                   |
| Unexplained journal imbalance                             | Zero observed                                        |
| Sustained backlog growth                                  | Not acceptable under supported steady-state workload |

Latency objectives, correctness requirements and availability requirements must be satisfied together.

## **16.2 High-level architecture**

Mobile and Web BankingAPI GatewayLoad BalancerApplication 1 - 8 CPU coresApplication 2 - 8 CPU coresApplication 3 - 8 CPU coresDatabase Connection PoolsRedis CacheFraud and Risk ServicePrimary Database - 16 CPUcoresTransaction LogTransactional OutboxDatabase ReplicaMessage BrokerNotification ConsumersObservability PlatformTelemetryTelemetryTelemetryTelemetry

## **16.3 Workload characterization**

We retain the reference workload established in Lessons 016–019.

| Metric per request          | Balance   | Transfer | Statement |
| --------------------------- | --------- | -------- | --------- |
| Workload share              | 70%       | 20%      | 10%       |
| Arrival rate                | 1,400 RPS | 400 RPS  | 200 RPS   |
| Mean latency                | 20 ms     | 100 ms   | 200 ms    |
| Latency standard deviation  | 8 ms      | 60 ms    | 150 ms    |
| Application CPU demand      | 2 ms      | 8 ms     | 12 ms     |
| Database CPU demand         | 1 ms      | 6 ms     | 10 ms     |
| Connection holding time     | 8 ms      | 40 ms    | 80 ms     |
| Physical storage operations | 1         | 5        | 15        |

These are model inputs, not measurements from an actual deployed bank.

## **16.4 Weighted mean response time**

\\[ E[R]=\sum_k w_kE[R_k] \\]

\\[ E[R]=0.7(20)+0.2(100)+0.1(200) \\]

\\[ \boxed{E[R]=54\text{ ms}} \\]

## **16.5 In-flight requests**

Using Little's Law:

\\[ L_k=X_kR_k \\]

Balance:

\\[ L_B=1400(0.020)=28 \\]

Transfer:

\\[ L_T=400(0.100)=40 \\]

Statement:

\\[ L_S=200(0.200)=40 \\]

Total:

\\[ \boxed{L=108} \\]

This is mean request concurrency under the assumed stable workload.

## **16.6 Application CPU utilization**

CPU demand per second:

\\[ C\_{\text{app}}= 1400(0.002)+400(0.008)+200(0.012) \\]

\\[ =2.8+3.2+2.4 \\]

\\[ =8.4\text{ CPU-seconds per second} \\]

Provisioned application CPU:

\\[ m=3(8)=24 \\]

Average utilization:

\\[ U\_{\text{app}}=\frac{8.4}{24} \\]

\\[ \boxed{U\_{\text{app}}=35\\%} \\]

If one application instance fails:

\\[ U\_{\text{app,N-1}}=\frac{8.4}{16} \\]

\\[ \boxed{U\_{\text{app,N-1}}=52.5\\%} \\]

This assumes balanced traffic and unchanged service demands.

## **16.7 Database CPU utilization**

\\[ C\_{\text{DB}} = 1400(0.001)+400(0.006)+200(0.010) \\]

\\[ =1.4+2.4+2 \\]

\\[ =5.8 \\]

For 16 database CPU cores:

\\[ U\_{\text{DB}}=\frac{5.8}{16} \\]

\\[ \boxed{U\_{\text{DB}}=36.25\\%} \\]

## **16.8 Database connection occupancy**

\\[ L\_{\text{conn}}= 1400(0.008)+400(0.040)+200(0.080) \\]

\\[ =11.2+16+16 \\]

\\[ \boxed{L\_{\text{conn}}=43.2} \\]

With an aggregate pool capacity of 180 connections:

\\[ U\_{\text{pool}}=\frac{43.2}{180} \\]

\\[ \boxed{U\_{\text{pool}}=24\\%} \\]

This is mean occupancy. It does not guarantee that individual application pools cannot temporarily saturate.

## **16.9 Storage IOPS utilization**

Total I/O demand:

\\[ I= 1400(1)+400(5)+200(15) \\]

\\[ =1400+2000+3000 \\]

\\[ \boxed{I=6400\text{ IOPS}} \\]

With 12,000 provisioned IOPS:

\\[ U\_{\text{storage}}=\frac{6400}{12000} \\]

\\[ \boxed{U\_{\text{storage}}=53.33\\%} \\]

Average I/O demand per API request:

\\[ D\_{\text{IO}}=0.7(1)+0.2(5)+0.1(15) \\]

\\[ =3.2\text{ I/O operations/request} \\]

Theoretical storage-constrained API capacity:

\\[ X\_{\max,\text{storage}}=\frac{12000}{3.2} \\]

\\[ \boxed{X\_{\max,\text{storage}}=3750\text{ RPS}} \\]

At a 70% utilization target:

\\[ X\_{\text{target}}=\frac{12000(0.7)}{3.2} \\]

\\[ \boxed{X\_{\text{target}}=2625\text{ RPS}} \\]

This result is conditional on the workload mixture and storage service model remaining valid.

## **16.10 Transaction-log throughput**

Assume each committed transfer generates 8 KiB of transaction-log data.

\\[ B\_{\text{WAL}}=400(8\text{ KiB}) \\]

\\[ =3200\text{ KiB/s} \\]

\\[ \boxed{B\_{\text{WAL}}=3.125\text{ MiB/s}} \\]

With 20 MiB/s sustainable log bandwidth:

\\[ U\_{\text{WAL}}=\frac{3.125}{20} \\]

\\[ =15.625\\% \\]

Transaction-log bandwidth alone does not describe commit latency. Flush frequency, group commit, storage latency and synchronous replication also matter.

## **16.11 Financial journals, messaging and replication**

Each committed transfer produces two financial journal entries.

\\[ 400(2)=800\text{ journal entries/s} \\]

If each transfer also produces two outbox events:

\\[ 400(2)=800\text{ events/s} \\]

For a consumer capacity of 2,000 events/s:

\\[ U\_{\text{consumer}}=40\\% \\]

For one replica receiving the modeled transaction-log stream:

\\[ B\_{\text{replication,payload}}\approx3.125\text{ MiB/s} \\]

Actual replication traffic can differ due to compression, protocol overhead, retransmissions and additional database changes.

## **16.12 Resource capacity summary**

| Resource          | Normal demand | Provisioned capacity | Normal utilization | Modeled API limit |
| ----------------- | ------------- | -------------------- | ------------------ | ----------------- |
| Application CPU   | 8.4 cores     | 24 cores             | 35%                | 5,714 RPS         |
| Database CPU      | 5.8 cores     | 16 cores             | 36.25%             | 5,517 RPS         |
| DB connections    | 43.2          | 180                  | 24%                | 8,333 RPS         |
| Storage           | 6,400 IOPS    | 12,000 IOPS          | 53.33%             | 3,750 RPS         |
| Transaction log   | 3.125 MiB/s   | 20 MiB/s             | 15.63%             | 12,800 RPS        |
| Message consumers | 800 events/s  | 2,000 events/s       | 40%                | 5,000 RPS         |

### **Modeled resource utilization at 2,000 API RPS**

Storage IOPS

53.3%

Message consumers

40.0%

Database CPU

36.3%

Application CPU

35.0%

Database connections

24.0%

Transaction log

15.6%

Analytical estimates at the specified workload. External dependencies and account-level locks may become bottlenecks earlier.

## **16.13 Interactive banking resource-capacity model**

### **Banking capacity and bottleneck explorer**

Incoming API traffic

2000 RPS

Available application instances

3 instances2 instances1 instance

Transfer workload share

20%

Balance inquiries: 70% · Statements: 10%

Application CPU

35.0%

Database CPU

36.3%

DB connections

24.0%

Storage IOPS

53.3%

Transaction log

15.6%

Message consumers

40.0%

Most constrained modeled resource

## **Storage IOPS**

Values above 100% represent offered resource demand exceeding capacity, not physical utilization above 100%. The vertical marker indicates the 70% planning target.

## **16.14 External provider capacity and retries**

Storage is not necessarily the first real bottleneck.

Suppose each transfer requires a synchronous fraud evaluation.

- Provider concurrency: 50.
- Mean provider response time: 100 ms.

Provider capacity:

\\[ X\_{\max}=\frac{50}{0.1}=500\text{ requests/s} \\]

At 400 transfer TPS:

\\[ L=400(0.1)=40 \\]

\\[ U=\frac{40}{50}=80\\% \\]

At the nominal banking peak of 2,625 API RPS:

\\[ X\_{\text{transfer}}=2625(0.2)=525 \\]

This exceeds the modeled provider capacity even before retries.

If independent attempts fail with probability \\(p=0.3\\), with at most three attempts total:

\\[ E[A]=1+p+p^2 \\]

\\[ =1+0.3+0.09=1.39 \\]

At normal traffic:

\\[ X\_{\text{provider-attempts}}=400(1.39)=556 \\]

This also exceeds provider capacity.

Therefore, our proposed 2,625 RPS storage-headroom target is not an end-to-end capacity guarantee.

The synchronous provider requires a separate architectural decision:

- Increase provider concurrency or capacity.
- Reduce provider service time.
- Apply safe retry budgets.
- Introduce admission control.
- Use asynchronous processing only where business correctness and risk controls permit it.

## **16.15 Hot-account contention benchmark**

From Lesson 019, suppose eight transfers per second contend for a single account-level serialized resource.

For deterministic 40 ms lock holding time:

\\[ \rho=8(0.04)=0.32 \\]

For an M/D/1 model:

\\[ W_q=\frac{\lambda S^2}{2(1-\rho)} \\]

\\[ W_q=\frac{8(0.04)^2}{2(1-0.32)} \\]

\\[ \boxed{W_q=9.41\text{ ms}} \\]

Now introduce a rare long lock:

- 99% of holds: 40 ms.
- 1% of holds: 2 seconds.

\\[ E[S]=0.99(0.04)+0.01(2)=0.0596 \\]

\\[ E[S^2]=0.99(0.04)^2+0.01(2)^2 =0.041584 \\]

\\[ \rho=8(0.0596)=0.4768 \\]

Using Pollaczek–Khinchine:

\\[ W_q= \frac{\lambda E[S^2]}{2(1-\rho)} \\]

\\[ \boxed{W_q\approx317.92\text{ ms}} \\]

| Hot-account workload | Utilization | Mean modeled queueing delay |
| -------------------- | ----------- | --------------------------- |
| Constant 40 ms lock  | 32%         | 9.41 ms                     |
| Rare 2-second lock   | 47.68%      | 317.92 ms                   |

The utilization remains below 50%, but queueing latency increases dramatically because service-time variability increases.

A load test using only uniform account selection will miss this behavior.

## **16.16 Controlled banking workload simulation**

We now construct and execute a simplified discrete-event model.

### **Model assumptions**

- Poisson API arrivals.
- Workload mixture: 70% balance, 20% transfer, 10% statement.
- One aggregate FIFO storage service resource.
- Storage capacity: 12,000 operations/s.
- Each operation class has deterministic aggregate storage demand.
- Non-storage duration follows a lognormal distribution.
- No rejection, timeout or retry.
- All simulated requests eventually complete.
- Ten-second initial period followed by a 60-second arrival measurement window.
- Arrivals from the measurement window are included in latency statistics even if they finish afterward.

The simulation treats the earlier 20/100/200 ms latency values as non-storage latency parameters and then adds modeled storage service and queueing. This is a deliberately simplified, slightly different decomposition from the original whole-request baseline.

It does not simulate a real database engine, actual parallel disk operations, database CPU, financial transactions or the external fraud provider.

### **Mathematical storage service model**

\\[ S\_{\text{storage}}=\frac{I_k}{12000} \\]

For each workload class:

| Class     | Operations | Modeled storage demand |
| --------- | ---------- | ---------------------- |
| Balance   | 1          | 0.0833 ms              |
| Transfer  | 5          | 0.4167 ms              |
| Statement | 15         | 1.2500 ms              |

Mean service demand:

\\[ E[S]=\frac{3.2}{12000} \\]

\\[ =0.000266667\text{ s} \\]

Second moment:

\\[ E[S^2] = \frac{0.7(1^2)+0.2(5^2)+0.1(15^2)} {12000^2} \\]

\\[ =\frac{28.2}{144000000} \\]

\\[ \approx1.95833\times10^{-7}\text{ s}^2 \\]

At 2,000 RPS:

\\[ W_q= \frac{2000(1.95833\times10^{-7})} {2(1-0.533333)} \\]

\\[ \boxed{W_q\approx0.420\text{ ms}} \\]

At 2,625 RPS:

\\[ \boxed{W_q\approx0.857\text{ ms}} \\]

At 3,500 RPS:

\\[ \boxed{W_q\approx5.141\text{ ms}} \\]

At or above 3,750 RPS, the infinite-buffer M/G/1 model has no stationary finite mean waiting time for this workload.

## **16.17 Python banking queueing simulator**

```python
import math
import random
import statistics


def percentile(values, p):
    ordered = sorted(values)

    index = max(
        0,
        math.ceil(p * len(ordered)) - 1
    )

    return ordered[index]


def summarize(values):
    return {
        "mean": statistics.mean(values),
        "p50": percentile(values, 0.50),
        "p95": percentile(values, 0.95),
        "p99": percentile(values, 0.99),
        "p999": percentile(values, 0.999),
        "max": max(values),
    }


def simulate_banking(rate, seed=42):
    if rate <= 0:
        raise ValueError("Rate must be positive")

    randomizer = random.Random(seed)

    warmup = 10.0
    end = 70.0
    duration = end - warmup

    storage_iops = 12_000

    clock = 0.0
    storage_free = 0.0

    all_latencies = []
    transfer_latencies = []
    storage_waits = []

    completed_transfers = 0
    storage_busy_time = 0.0

    profiles = [
        (20, 8, 1),       # Balance
        (100, 60, 5),     # Transfer
        (200, 150, 15),   # Statement
    ]

    while True:
        clock += randomizer.expovariate(rate)

        if clock >= end:
            break

        u = randomizer.random()

        if u < .7:
            category = 0
        elif u < .9:
            category = 1
        else:
            category = 2

        mean_ms, sd_ms, io_count = profiles[category]

        # Convert arithmetic mean and SD to
        # lognormal distribution parameters.
        sigma_sq = math.log1p(
            (sd_ms / mean_ms) ** 2
        )

        mu = math.log(mean_ms) - sigma_sq / 2
        sigma = math.sqrt(sigma_sq)

        non_storage_ms = randomizer.lognormvariate(
            mu,
            sigma
        )

        start = max(clock, storage_free)

        wait = start - clock
        service = io_count / storage_iops

        storage_free = start + service

        # Clip service occupancy to measurement window.
        storage_busy_time += max(
            0,
            min(storage_free, end)
            - max(start, warmup)
        )

        completion = (
            storage_free
            + non_storage_ms / 1000
        )

        # Count completions within the wall-time window,
        # including requests arriving before warm-up ends.
        if category == 1:
            if warmup <= completion < end:
                completed_transfers += 1

        # Latency statistics use the arrival cohort.
        if clock >= warmup:
            latency_ms = (
                completion - clock
            ) * 1000

            all_latencies.append(latency_ms)
            storage_waits.append(wait * 1000)

            if category == 1:
                transfer_latencies.append(latency_ms)

    violations = sum(
        latency > 300
        for latency in transfer_latencies
    )

    return {
        "offered_rps": rate,
        "arrival_count": len(all_latencies),
        "global_latency": summarize(all_latencies),
        "transfer_latency": summarize(
            transfer_latencies
        ),
        "mean_storage_wait_ms": statistics.mean(
            storage_waits
        ),
        "storage_utilization_pct":
            100 * storage_busy_time / duration,
        "completed_transfer_tps":
            completed_transfers / duration,
        "transfer_slo_violation_pct":
            100 * violations / len(transfer_latencies),
        "remaining_storage_work_seconds":
            max(0, storage_free - end),
    }


if __name__ == "__main__":
    for rate in [2000, 2625, 3500, 3750, 4000]:
        result = simulate_banking(rate)

        print(result)
```

Notice that the model distinguishes two measurement definitions:

- **Latency:** requests arriving within the measurement window.
- **Completion throughput:** transfers completing within that window.

Those are not necessarily the same request population, especially during overload.

## **16.18 Actual executed simulation results**

The banking simulation was executed with Python and seed 42.

### **Global latency distribution**

All latency measurements are in milliseconds.

| Offered RPS | Mean     | p50      | p95      | p99      | p99.9    |
| ----------- | -------- | -------- | -------- | -------- | -------- |
| 2,000       | 54.63    | 23.52    | 200.99   | 387.31   | 747.62   |
| 2,625       | 54.86    | 23.95    | 200.12   | 384.43   | 753.92   |
| 3,500       | 59.21    | 28.95    | 205.36   | 389.70   | 762.06   |
| 3,750       | 166.51   | 138.24   | 358.38   | 532.26   | 879.58   |
| 4,000       | 2,743.93 | 2,687.90 | 4,658.18 | 4,772.72 | 5,014.31 |

### **Transfer-specific latency distribution**

| Offered RPS | Mean     | p50      | p95      | p99      | p99.9    |
| ----------- | -------- | -------- | -------- | -------- | -------- |
| 2,000       | 100.21   | 86.50    | 212.29   | 303.59   | 449.62   |
| 2,625       | 100.78   | 87.15    | 213.08   | 303.84   | 445.06   |
| 3,500       | 105.10   | 91.41    | 217.94   | 309.18   | 445.69   |
| 3,750       | 212.19   | 193.48   | 392.17   | 483.86   | 616.55   |
| 4,000       | 2,790.33 | 2,727.85 | 4,699.88 | 4,820.29 | 4,948.50 |

Transfer meanTransfer p99SLO threshold

0 ms1.5K ms3K ms4.5K ms6K ms20002,5003,00035004000

### **Resource utilization and completed transaction throughput**

| Offered RPS | Storage utilization | Mean storage wait | Completed transfer TPS in window | Transfer SLO violation rate |
| ----------- | ------------------- | ----------------- | -------------------------------- | --------------------------- |
| 2,000       | 53.43%              | 0.421 ms          | 396.93                           | 1.058%                      |
| 2,625       | 69.77%              | 0.842 ms          | 522.40                           | 1.078%                      |
| 3,500       | 93.41%              | 4.988 ms          | 697.08                           | 1.203%                      |
| 3,750       | 99.78%              | 112.322 ms        | 743.42                           | 20.264%                     |
| 4,000       | 100%                | 2,689.754 ms      | 745.15                           | 100%                        |

Expected offered transfer rateCompleted transfer rate

300 TPS450 TPS600 TPS750 TPS900 TPS20002,5003,00035004000

At 4,000 RPS, the completed-transfer rate is approximately the same as at 3,750 RPS, but latency is dramatically worse.

This is saturation.

### **Comparison with analytical queueing predictions**

| Arrival rate | Theoretical storage mean wait | Simulated mean wait |
| ------------ | ----------------------------- | ------------------- |
| 2,000 RPS    | 0.420 ms                      | 0.421 ms            |
| 2,625 RPS    | 0.857 ms                      | 0.842 ms            |
| 3,500 RPS    | 5.141 ms                      | 4.988 ms            |

The close agreement provides evidence that the simulated storage queue behaves consistently with the analytical model under the stated assumptions.

It does not establish that a real storage subsystem behaves like this model.

## **16.19 Independent replications and confidence intervals**

To investigate experimental variability, I also executed five independently seeded simulations at 2,000 and 2,625 RPS.

Seeds:

```plaintext
42, 43, 44, 45, 46
```

Results below are means across the five trial statistics, with approximate 95% Student's \\(t\\) confidence intervals.

| Metric                      | 2,000 RPS          | 2,625 RPS          |
| --------------------------- | ------------------ | ------------------ |
| Storage utilization         | 53.248% ± 0.279 pp | 69.889% ± 0.276 pp |
| Completed transfer TPS      | 397.717 ± 0.960    | 523.333 ± 2.779    |
| Mean trial transfer p99     | 309.048 ± 4.892 ms | 310.075 ± 4.788 ms |
| Transfer SLO violation rate | 1.180% ± 0.114 pp  | 1.196% ± 0.093 pp  |

Here, pp means percentage points.

These intervals summarize the variability of trial-level statistics in the specified synthetic model. The mean of trial p99 values is not the pooled p99, and five trials provide limited evidence about uncertainty.

### **Engineering interpretation**

The baseline has a performance problem even before storage saturation.

The transfer SLO requires:

\\[ P(R>300\text{ ms})\le0.01 \\]

The observed violation rates exceed 1%.

The baseline storage utilization is only approximately 53%.

Therefore:

> Increasing storage capacity alone is unlikely to eliminate the transfer SLO violation.

Investigate transfer-specific processing variability, synchronous dependencies and account-level contention first.

For the assumed lognormal non-storage distribution, the transfer p99 is already approximately 312 ms before storage queueing is added. This explains why the modeled latency objective is difficult to satisfy even at light load.

## **16.20 Normal versus overloaded operation**

Normal workload · 2,000 RPS

# **53.43%**

Storage utilizationTransfer p99

## **303.59 ms**

Mean storage waiting

## **0.421 ms**

SLO violations

## **1.058%**

Overloaded workload · 4,000 RPS

# **100%**

Storage utilizationTransfer p99

## **4,820.29 ms**

Mean storage waiting

## **2,689.75 ms**

SLO violations

## **100%**

At overload, approximately 4.75 seconds of aggregate storage work remained after the arrival window ended.

This is another example of the difference between ending a benchmark and completing its outstanding work.

## **16.21 Enterprise benchmark execution plan**

| Scenario         | Workload                | Measurement duration    | Main objective                  |
| ---------------- | ----------------------- | ----------------------- | ------------------------------- |
| Baseline         | 500 RPS                 | 10 min                  | Establish low-load latency      |
| Normal           | 2,000 RPS               | 30 min                  | Validate business requirements  |
| Peak             | 2,625 RPS               | 30 min                  | Validate peak capacity          |
| Near saturation  | 3,500 RPS               | 15 min                  | Detect queueing growth          |
| Saturation sweep | Variable                | 5–10 min per step       | Locate bottleneck knee          |
| Spike            | 2,000 → 4,000 RPS       | Controlled short period | Admission and recovery          |
| Soak             | 2,000 RPS               | 8 hrs                   | Leaks and long-term instability |
| N−1              | 2,000 RPS               | 30 min                  | Application failure capacity    |
| Hot account      | Skewed transfers        | 30 min                  | Transaction contention          |
| Slow provider    | Normal traffic          | 15 min                  | Tail and retry amplification    |
| Regression       | Identical A/B workloads | Repeated trials         | Release comparison              |

These are proposed test durations, not executed production tests. Eight-hour soak tests and other infrastructure experiments remain practical work to perform in a suitable environment.

## **16.22 Architecture performance decision**

Based on the models and executed simulations:

| Area                | Finding                                                       | Recommended decision                             |
| ------------------- | ------------------------------------------------------------- | ------------------------------------------------ |
| Application CPU     | Considerable modeled headroom                                 | Preserve N−1 capacity                            |
| Database CPU        | Below modeled saturation                                      | Monitor per-query demand                         |
| Connection pool     | Low mean occupancy                                            | Avoid increasing pool size without evidence      |
| Storage             | Modeled bottleneck at high workload                           | Benchmark IOPS and queue depth                   |
| External provider   | Potential earlier bottleneck                                  | Increase capacity or improve dependency strategy |
| Transfer latency    | Baseline p99 exceeds SLO                                      | Optimize request critical path and variability   |
| Hot accounts        | Rare long locks amplify waiting                               | Shorten lock-holding transactions                |
| Retry amplification | May destabilize provider                                      | Bound retries and preserve idempotency           |
| Benchmark validity  | Open-loop arrivals necessary for external workload simulation | Record planned arrivals, drops and outcomes      |

The architecture is not ready to be declared compliant with its performance requirements.

A proper deployment benchmark must verify the whole system, including real database transactions, provider calls, replication and business reconciliation.

# **17. Practical Laboratories**

## **Laboratory 020.1 — Microbenchmark fundamentals**

### **Objective**

Learn to measure equivalent operations with repeatable methodology.

### **Procedure**

1. Run the Python microbenchmark from Section 15.
2. Change dataset sizes to:

   -
   100.
   1) 1,000.
   2) 10,000.
   3) 100,000.
   4) 1,000,000.
3. Record minimum, median and maximum trial-average duration.
4. Normalize results into nanoseconds per element.
5. Repeat with additional independent processes.
6. Compare cold execution with warmed execution.

Normalization:

\\[ D\_{\text{element}}=\frac{D\_{\text{operation}}}{N} \\]

Investigate whether performance changes proportionally with data size.

## **Laboratory 020.2 — Closed-loop versus open-loop**

### **Objective**

Identify how a fixed client population changes offered traffic as response time increases.

### **Procedure**

Use the controlled simulator and vary:

```python
interval = 100
service = 10
stall_start = 5_000
stall_end = 6_000
```

Try:

| Experiment | Interval | Stall duration |
| ---------- | -------- | -------------- |
| A          | 100 ms   | 0 ms           |
| B          | 100 ms   | 500 ms         |
| C          | 100 ms   | 1,000 ms       |
| D          | 100 ms   | 3,000 ms       |
| E          | 50 ms    | 1,000 ms       |

Record:

- Actual requests generated.
- Missed arrivals.
- Mean latency.
- p95 and p99.
- SLO violations.
- Difference between corrected and actual open-loop distributions.

## **Laboratory 020.3 — Sampling bias**

Construct a dataset containing:

```python
balance = [20] * 70_000
transfer = [100] * 20_000
statement = [200] * 10_000
```

Compare:

1. Complete dataset mean.
2. Equal-size samples from each category.
3. Correctly weighted stratified mean.
4. Random request sampling.

You should obtain 54 ms for the population mean and approximately 106.67 ms for equal unweighted class sampling.

## **Laboratory 020.4 — Rare-event detection**

Generate independent synthetic failures at probability 0.001.

```python
import random

rng = random.Random(100)

def count_failures(n):
    return sum(
        rng.random() < 0.001
        for _ in range(n)
    )
```

Repeat the experiment independently with:

- 100 observations.
- 1,000 observations.
- 3,000 observations.
- 10,000 observations.

Compare the frequency of experiments observing zero failures against:

\\[ P(K=0)=0.999^n \\]

## **Laboratory 020.5 — Confidence intervals and bootstrap**

```python
import random
import statistics

def bootstrap_interval(
    data,
    statistic=statistics.mean,
    repetitions=5000,
    seed=7
):
    if not data:
        raise ValueError("Empty dataset")

    rng = random.Random(seed)
    estimates = []

    for _ in range(repetitions):
        sample = rng.choices(
            data,
            k=len(data)
        )

        estimates.append(
            statistic(sample)
        )

    estimates.sort()

    low = estimates[
        int(.025 * repetitions)
    ]

    high = estimates[
        int(.975 * repetitions)
    ]

    return low, high
```

Apply this teaching implementation to independent trial measurements.

Compare:

- Bootstrap confidence interval.
- Student's \\(t\\) interval.
- Variation across repetitions.

Do not assume ordinary bootstrap is reliable for correlated request sequences or tiny samples of extreme quantiles.

This laboratory code is provided for local execution; its bootstrap routine was not executed in the current session.

## **Laboratory 020.6 — Banking queueing capacity sweep**

Use `simulate_banking`.

Run traffic levels between 500 and 4,500 RPS in 250 RPS increments.

Collect:

- Storage utilization.
- Mean queue wait.
- Transfer p99.
- Global p99.9.
- Completion throughput.
- Remaining storage work.
- Transfer SLO violation percentage.

Identify the difference between:

1. The queueing saturation point.
2. The theoretical throughput ceiling.
3. The SLO-constrained operating region.

Then repeat with storage capacities of 8,000 and 16,000 IOPS.

## **Laboratory 020.7 — Workload mixture sensitivity**

Instead of the baseline 70/20/10 distribution, evaluate:

| Scenario         | Balance | Transfer | Statement |
| ---------------- | ------- | -------- | --------- |
| Normal           | 70%     | 20%      | 10%       |
| Payday           | 40%     | 50%      | 10%       |
| Statement period | 50%     | 20%      | 30%       |
| Balance-heavy    | 90%     | 5%       | 5%        |

For each mixture:

\\[ D=\sum_k w_kD_k \\]

\\[ X\_{\max}=\frac{12000}{D} \\]

The modeled storage capacity changes to:

| Scenario         | Mean I/O demand | Theoretical storage limit |
| ---------------- | --------------- | ------------------------- |
| Normal           | 3.2             | 3,750 RPS                 |
| Payday           | 4.4             | 2,727 RPS                 |
| Statement period | 6.0             | 2,000 RPS                 |
| Balance-heavy    | 1.9             | 6,316 RPS                 |

Capacity is a function of workload composition.

A capacity claim of 3,750 RPS without a workload definition is incomplete.

## **Laboratory 020.8 — Real HTTP open-loop benchmark using k6**

For an authorized local test environment, a basic rate-controlled workload can be configured as follows:

```javascript
import http from 'k6/http';
import { check } from 'k6';

export const options = {
  scenarios: {
    banking_load: {
      executor: 'constant-arrival-rate',
      rate: 200,
      timeUnit: '1s',
      duration: '2m',
      preAllocatedVUs: 100,
      maxVUs: 500,
    },
  },

  thresholds: {
    dropped_iterations: ['count==0'],
    http_req_failed: ['rate<0.01'],
    'http_req_duration{operation:transfer}': [
      'p(99)<300'
    ],
  },
};

const base = __ENV.BANK_TEST_URL;

export default function () {
  if (!base) {
    throw new Error(
      'BANK_TEST_URL is required'
    );
  }

  const choice = Math.random();

  let response;

  if (choice < 0.7) {
    response = http.get(
      `${base}/accounts/test/balance`,
      {
        tags: { operation: 'balance' }
      }
    );
  } else if (choice < 0.9) {
    response = http.post(
      `${base}/test/transfers`,
      JSON.stringify({
        source: 'synthetic-account-a',
        destination: 'synthetic-account-b',
        amount: 10
      }),
      {
        headers: {
          'Content-Type': 'application/json'
        },
        tags: { operation: 'transfer' }
      }
    );
  } else {
    response = http.get(
      `${base}/accounts/test/statement`,
      {
        tags: { operation: 'statement' }
      }
    );
  }

  check(response, {
    'expected test response': r =>
       r.status >= 200 && r.status < 300
  });
}
```

Run only against an isolated application explicitly designed for synthetic banking tests.

```bash
BANK_TEST_URL=http://localhost:8080 k6 run banking.js
```

This is a starting configuration, not a completed banking benchmark. The test application must provide the endpoints, adequate synthetic data, unique business-request identifiers, state reset and correctness verification. The built-in HTTP duration metric is also not a complete intended-arrival latency measurement.

# **18. Software Testing and Result Analysis**

## **18.1 Unit tests for percentile calculations**

```python
import unittest
import math

def percentile(values, p):
    if not values:
        raise ValueError("Empty sample")

    if not 0 < p <= 1:
        raise ValueError("Invalid percentile")

    ordered = sorted(values)
    return ordered[math.ceil(p * len(ordered)) - 1]


class PercentileTests(unittest.TestCase):

    def test_single_value(self):
        self.assertEqual(
            percentile([25], .99),
            25
        )

    def test_nearest_rank(self):
        self.assertEqual(
            percentile([10, 20, 30, 40], .50),
            20
        )

    def test_unsorted_data(self):
        self.assertEqual(
            percentile([40, 10, 30, 20], .75),
            30
        )

    def test_empty_sample(self):
        with self.assertRaises(ValueError):
            percentile([], .99)

    def test_invalid_probability(self):
        with self.assertRaises(ValueError):
            percentile([10], 1.1)

    def test_monotonic_quantiles(self):
        data = list(range(1, 101))

        p50 = percentile(data, .50)
        p95 = percentile(data, .95)
        p99 = percentile(data, .99)

        self.assertLessEqual(p50, p95)
        self.assertLessEqual(p95, p99)


if __name__ == "__main__":
    unittest.main()
```

## **18.2 Coordinated omission verification**

Useful correctness cases:

| Input     | Interval | Expected corrected observations |
| --------- | -------- | ------------------------------- |
| 10        | 100      | 10                              |
| 100       | 100      | 100                             |
| 200       | 100      | 200, 100                        |
| 350       | 100      | 350, 250, 150                   |
| 1,000     | 100      | 1,000 through 100               |
| Any value | 0        | Validation error                |

Verify that:

- Original observations are retained.
- Additional observations never become negative.
- Correction is applied only once.
- Smaller intervals generally generate more synthetic observations.
- Corrected histogram counts are distinguished from measured requests.

## **18.3 Actual execution versus supplied verification code**

| Experiment                                         | Execution status                                       |
| -------------------------------------------------- | ------------------------------------------------------ |
| Python coordinated omission simulation             | Executed                                               |
| Deterministic count and maximum-latency assertions | Passed after correcting the expected closed-loop count |
| Python CPU microbenchmark                          | Executed                                               |
| Equivalent summation result assertion              | Passed                                                 |
| Banking capacity sweep at five load levels         | Executed                                               |
| Five independent simulations at 2,000 RPS          | Executed                                               |
| Five independent simulations at 2,625 RPS          | Executed                                               |
| C# coordinated omission simulator                  | Supplied; not executed                                 |
| BenchmarkDotNet example                            | Supplied; not executed                                 |
| Expanded Python unit-test suite                    | Supplied; not executed                                 |
| Proposed HTTP banking load test                    | Supplied; not executed                                 |
| Actual database and payment reconciliation         | Not performed                                          |

During verification, the initial expected closed-loop request count was incorrectly set to 90. The deterministic execution produced 91, consistent with the immediate restart after the stalled request completes. I corrected the assertion and reran the experiment.

No actual banking service or database was available for end-to-end testing.

## **18.4 Performance regression testing methodology**

Suppose the original release produces:

```plaintext
Mean transfer latency: 95 ms
Transfer p99:         280 ms
Transfer goodput:     400 TPS
```

And a candidate release produces:

```plaintext
Mean transfer latency: 88 ms
Transfer p99:         340 ms
Transfer goodput:     400 TPS
```

| Metric  | Baseline | Candidate | Relative change |
| ------- | -------- | --------- | --------------- |
| Mean    | 95 ms    | 88 ms     | −7.37%          |
| p99     | 280 ms   | 340 ms    | +21.43%         |
| Goodput | 400 TPS  | 400 TPS   | 0%              |

The average latency improves, but p99 violates the proposed 300 ms SLO.

The candidate should not be accepted solely because its mean is lower.

## **18.5 Suggested regression acceptance gates**

These are example engineering policies, not universal thresholds.

| Metric                       | Candidate acceptance condition      |
| ---------------------------- | ----------------------------------- |
| Business correctness         | All defined invariants pass         |
| Duplicate transfers          | No duplicates observed              |
| Offered workload             | Matches test configuration          |
| Dropped arrivals             | Within explicitly defined allowance |
| Successful transfer TPS      | Meets target                        |
| Transfer p99                 | ≤ 300 ms                            |
| Transfer p99 regression      | No material degradation             |
| CPU demand per operation     | Within predefined tolerance         |
| Storage IOPS per transaction | No unexplained amplification        |
| Memory growth                | No sustained unexplained growth     |
| Queue depth                  | Stable under supported load         |
| Failure recovery             | Within defined objective            |

Use repeated, comparable trials and effect sizes when deciding whether a regression is real.

Avoid requiring exact equality between noisy benchmark measurements.

# **19. Best Practices and Limitations**

## **19.1 Benchmark validity checklist**

### **Workload design**

- Define offered arrival rate and client population separately.
- Preserve business operation mixture.
- Model realistic account distributions.
- Include hot accounts and correlated bursts.
- Include request payload sizes.
- Include realistic dataset sizes.
- Preserve transaction durability and validation.

### **Experimental controls**

- Record application and dependency versions.
- Record runtime version.
- Record CPU quota and actual resource availability.
- Record memory limits.
- Record database schema and indexes.
- Control initial database state.
- Document warm-up and measurement periods.
- Randomize or alternate experimental order.
- Use independent replications when practical.

### **Measurement**

- Use monotonic elapsed-time clocks.
- Record original intended arrival timestamps.
- Record actual dispatch timestamps.
- Record scheduling delay.
- Record dropped arrivals.
- Record errors and timeouts.
- Separate logical requests from retry attempts.
- Record per-class latency distributions.
- Measure load-generator utilization.
- Validate histogram counts.

### **Statistical analysis**

- Use distributions rather than averages alone.
- Report the quantile convention.
- Include sample counts.
- Quantify uncertainty.
- Account for correlated measurements.
- Use appropriate sampling weights.
- Do not discard outliers without a justified rule.
- Preserve unfavorable benchmark trials.

### **Architecture decisions**

- Identify useful work, not only attempted work.
- Find the limiting resource.
- Measure bottleneck migration.
- Validate failure-domain capacity.
- Preserve business correctness.
- Diagnose before adding infrastructure.
- Rebenchmark after architectural changes.

## **19.2 Common anti-patterns**

| Anti-pattern                                   | Problem                                    |
| ---------------------------------------------- | ------------------------------------------ |
| Reporting maximum RPS alone                    | Conceals latency and correctness failures  |
| Measuring only successful requests             | Hides timeout and failure experience       |
| Using closed-loop load for fixed external rate | Reduces traffic during slowdown            |
| Ignoring generator drops                       | Misrepresents actual offered workload      |
| Averaging server p99s                          | Produces incorrect global quantiles        |
| Correcting an already corrected histogram      | Creates duplicate synthetic observations   |
| Deleting all outliers                          | Hides legitimate tail behavior             |
| Benchmarking small cached data only            | Underestimates production I/O              |
| Running only one trial                         | Cannot characterize run-to-run variability |
| Testing only uniform account access            | Misses hot-account serialization           |
| Disabling database durability                  | Changes the tested correctness contract    |
| Treating a simulation as production evidence   | Overstates model validity                  |

## **19.3 Levels of performance evidence**

| Evidence                         | What it establishes                            |
| -------------------------------- | ---------------------------------------------- |
| Back-of-the-envelope calculation | Approximate resource feasibility               |
| Analytical queueing model        | Behavior under mathematical assumptions        |
| Discrete-event simulation        | Behavior of an explicitly implemented model    |
| Microbenchmark                   | Local operation performance                    |
| Component benchmark              | Subsystem performance                          |
| Integration benchmark            | Interaction between components                 |
| End-to-end workload test         | Deployed-system behavior under test conditions |
| Production observations          | Actual historical operating behavior           |

An experienced architect combines these evidence levels.

A simulation can identify promising architecture alternatives before deployment. A real controlled benchmark is then required to verify actual implementation behavior.

# **20. Phase 02 Integrated Performance Mathematics Reference, Summary and Next Lesson**

## **20.1 Integrated performance mathematics handbook**

This section consolidates the essential mathematical models from Lessons 011–020.

### **A. Units, time and bandwidth — Lesson 011**

| Concept                 | Formula                                              |
| ----------------------- | ---------------------------------------------------- |
| Bits                    | \\(b=8B\\)                                           |
| Binary data capacity    | \\(B=v(1024)^k\\)                                    |
| Decimal data capacity   | \\(B=v(1000)^k\\)                                    |
| Bandwidth in bits/s     | \\(BW=8B/t\\)                                        |
| Transfer duration       | \\(t=8B/BW\\)                                        |
| CPU cycles              | \\(C=f t\\)                                          |
| Bandwidth-delay product | \\(BDP=BW\times RTT\\)                               |
| Annual data growth      | \\(V_t=V_0(1+g)^t\\)                                 |
| Replicated storage      | \\(V\_{\text{physical}}=rV\_{\text{logical}}\\)      |
| Compression ratio       | \\(CR=V\_{\text{original}}/V\_{\text{compressed}}\\) |

### **B. Latency and critical paths — Lesson 012**

| Concept                  | Formula                               |
| ------------------------ | ------------------------------------- |
| Response time            | \\(R=S+W_q\\)                         |
| Sequential latency       | \\(R=\sum_i R_i\\)                    |
| Parallel fan-out latency | \\(R=\max_iR_i\\)                     |
| Critical path            | \\(R=\max\_{\pi}\sum\_{i\in\pi}R_i\\) |
| Propagation delay        | \\(t=d/v\\)                           |
| Transmission delay       | \\(t=L/BW\\)                          |
| Speedup                  | \\(R\_{\text{old}}/R\_{\text{new}}\\) |

Amdahl's Law:

\\[ \boxed{ S(N)=\frac{1}{(1-f)+f/N} } \\]

### **C. Throughput and goodput — Lesson 013**

| Concept                        | Formula                                   |
| ------------------------------ | ----------------------------------------- |
| Request throughput             | \\(X=C/T\\)                               |
| Business goodput               | \\(X_g=N\_{\text{successful}}/T\\)        |
| Useful work efficiency         | \\(\eta=X_g/X\_{\text{attempts}}\\)       |
| Storage throughput             | \\(BW=IOPS\times B\_{\text{operation}}\\) |
| Forced-flow law                | \\(X_k=V_kX_0\\)                          |
| Service demand                 | \\(D_k=V_kS_k\\)                          |
| Single-resource bottleneck law | \\(X\_{\max}\le1/D\_{\max}\\)             |

### **D. Concurrency and parallelism — Lesson 014**

Little's Law:

\\[ \boxed{L=XW} \\]

Interactive response-time law:

\\[ \boxed{N=X(R+Z)} \\]

Gustafson's Law:

\\[ \boxed{S(N)=N-(1-f)(N-1)} \\]

Here \\(f\\) is the parallel fraction under the scaled-work interpretation.

Universal Scalability Law:

\\[ \boxed{ C(N)=\frac{N} {1+\alpha(N-1)+\beta N(N-1)} } \\]

Where:

- \\(\alpha\\): contention coefficient.
- \\(\beta\\): coherency or interaction coefficient.

### **E. Utilization and capacity — Lesson 015**

Utilization law for one resource unit:

\\[ \boxed{U=XD} \\]

Average utilization of \\(m\\) equivalent parallel units:

\\[ \boxed{U=\frac{XD}{m}} \\]

Multiclass workloads:

\\[ \boxed{ U_j=\frac{\sum_kX_kD\_{jk}}{m_j} } \\]

Capacity constraint:

\\[ \sum_kX_kD\_{jk}\le m_j \\]

Resource-specific workload headroom:

\\[ X\_{\text{target}}=\frac{U\_{\text{target}}m}{D} \\]

CPU capacity with one instance failure:

\\[ U\_{N-1}=\frac{XD}{(N-1)m\_{\text{instance}}} \\]

Actual utilization cannot exceed 100% of defined capacity; a demand calculation above 100% indicates overload.

### **F. Statistics and probability — Lesson 016**

Arithmetic mean:

\\[ \bar x=\frac{1}{n}\sum_i x_i \\]

Weighted mean:

\\[ \bar x_w=\frac{\sum_iw_ix_i}{\sum_iw_i} \\]

Population variance:

\\[ \sigma^2=\frac{1}{N}\sum_i(x_i-\mu)^2 \\]

Sample variance:

\\[ s^2=\frac{1}{n-1}\sum_i(x_i-\bar x)^2 \\]

Coefficient of variation:

\\[ CV=\frac{\sigma}{\mu} \\]

Covariance:

\\[ \operatorname{Cov}(X,Y)=E[(X-E[X])(Y-E[Y])] \\]

Pearson correlation:

\\[ \rho\_{XY}=\frac{\operatorname{Cov}(X,Y)} {\sigma_X\sigma_Y} \\]

Bayes' theorem:

\\[ P(A\mid B)=\frac{P(B\mid A)P(A)}{P(B)} \\]

Law of total probability:

\\[ P(A)=\sum_iP(A\mid B_i)P(B_i) \\]

Poisson distribution:

\\[ P(K=k)=e^{-\lambda t}\frac{(\lambda t)^k}{k!} \\]

Exponential distribution:

\\[ F(t)=1-e^{-\lambda t} \\]

### **G. Percentiles and distributions — Lesson 017**

Empirical cumulative distribution function:

\\[ \hat F(x)=\frac{1}{n}\sum_i\mathbf1(X_i\le x) \\]

Generalized inverse quantile:

\\[ q_p=\inf\\{x:F(x)\ge p\\} \\]

Nearest-rank empirical quantile:

\\[ \boxed{ \hat q_p=x\_{(\lceil np\rceil)} } \\]

Workload mixture distribution:

\\[ \boxed{ F(x)=\sum_kw_kF_k(x) } \\]

Important:

\\[ q_p\left(\text{mixture}\right) \neq\sum_kw_kq_p(X_k) \\]

in general.

### **H. Tail latency and fan-out — Lesson 018**

For independent dependency latencies:

\\[ P(\max_iX_i\le t)=\prod_iF_i(t) \\]

For \\(n\\) independent identically distributed dependencies:

\\[ F\_{\max}(t)=F(t)^n \\]

Probability that at least one dependency exceeds threshold \\(t\\):

\\[ P(\max_iX_i>t)=1-F(t)^n \\]

Required individual dependency quantile probability for aggregate target \\(p\\):

\\[ p\_{\text{dependency}}=p^{1/n} \\]

Expected number of retry attempts with independent failure probability \\(p\\) and at most \\(m\\) total attempts:

\\[ \boxed{ E[A]=\sum\_{k=0}^{m-1}p^k } \\]

\\[ =\frac{1-p^m}{1-p} \\]

for \\(p\ne1\\).

Correlation between dependencies can invalidate independent fan-out and retry assumptions.

### **I. Queueing theory — Lesson 019**

M/M/1 utilization:

\\[ \rho=\frac{\lambda}{\mu} \\]

Mean response time:

\\[ \boxed{ W=\frac{1}{\mu-\lambda} } \\]

Mean queue wait:

\\[ \boxed{ W_q=\frac{\rho}{\mu-\lambda} } \\]

Mean number in system:

\\[ L=\frac{\rho}{1-\rho} \\]

Mean queue length:

\\[ L_q=\frac{\rho^2}{1-\rho} \\]

M/M/1 response-time quantile:

\\[ q_p=-\frac{\ln(1-p)}{\mu-\lambda} \\]

These stationary M/M/1 formulas require \\(\lambda<\mu\\).

M/G/1 Pollaczek–Khinchine:

\\[ \boxed{ W_q=\frac{\lambda E[S^2]}{2(1-\rho)} } \\]

Kingman's G/G/1 approximation:

\\[ \boxed{ W_q\approx \frac{\rho}{1-\rho} \frac{C_a^2+C_s^2}{2} E[S] } \\]

Fluid overload model:

\\[ \Delta Q\approx(\lambda-\mu)t \\]

when arrival demand exceeds capacity.

### **J. Benchmarking and statistical measurement — Lesson 020**

| Concept                    | Formula                                                 |
| -------------------------- | ------------------------------------------------------- |
| Constant arrival interval  | \\(\Delta=1/\lambda\\)                                  |
| Scheduled arrivals         | \\(a_i=a_0+i\Delta\\)                                   |
| Generator scheduling delay | \\(D_i=d_i-a_i\\)                                       |
| Intended-arrival latency   | \\(R_i=c_i-a_i\\)                                       |
| Dispatch-based latency     | \\(R_i=c_i-d_i\\)                                       |
| Sampling fraction          | \\(f=n/N\\)                                             |
| Expected tail observations | \\(n(1-p)\\)                                            |
| Rare-event detection       | \\(1-(1-p)^n\\)                                         |
| Standard error             | \\(s/\sqrt n\\)                                         |
| Latency regression         | \\((R\_{\text{new}}-R\_{\text{old}})/R\_{\text{old}}\\) |
| Mean squared error         | \\(\operatorname{Var}+\operatorname{Bias}^2\\)          |

Required sample count for rare-event detection:

\\[ \boxed{ n\ge\frac{\ln(1-c)}{\ln(1-p)} } \\]

Confidence interval for independently replicated mean estimates:

\\[ \boxed{ \bar x\pm t\_{1-\alpha/2,n-1} \frac{s}{\sqrt n} } \\]

## **20.2 How the Phase 02 concepts connect**

Time, units and data sizesService demand and latencyThroughputConcurrencyResource utilizationSaturation and queueingStatistics and probabilityLatency distributionsPercentiles and histogramsTail latencyBenchmark designMeasurement validationCapacity planningPerformance optimizationArchitecture decisions

The concepts form a unified performance engineering discipline.

## **20.3 Performance engineering diagnostic framework**

When a system becomes slow, follow this sequence:

| Step | Investigation                                       |
| ---- | --------------------------------------------------- |
| 1    | Confirm the business symptom and customer impact    |
| 2    | Validate measurement boundaries and instrumentation |
| 3    | Measure offered, admitted and completed throughput  |
| 4    | Examine latency distributions by workload class     |
| 5    | Calculate in-flight requests using Little's Law     |
| 6    | Examine resource utilization and saturation         |
| 7    | Identify queue accumulation                         |
| 8    | Analyze service-time variability and tail latency   |
| 9    | Investigate distributed fan-out and dependencies    |
| 10   | Verify whether retries amplify demand               |
| 11   | Identify the limiting resource                      |
| 12   | Design a controlled experiment                      |
| 13   | Quantify performance differences and uncertainty    |
| 14   | Verify business correctness                         |
| 15   | Make an evidence-based architecture decision        |

## **20.4 Final integrated interactive performance model**

This calculator brings together service time, arrival rate, utilization, queueing delay, throughput and tail latency using an M/M/1 queue.

### **Integrated Phase 02 performance calculator**

Arrival rate

80 requests/s

Mean service time

10 ms

Service capacity

# **100.0 RPS**

Offered demand / capacity

# **80.0%**

Mean response time

## **50.00 ms**

Mean queueing delay

## **40.00 ms**

Mean in-flight requests

## **4.00**

Mean queue length

## **3.20**

Response time p95

## **149.79 ms**

Response time p99

## **230.26 ms**

Response time p99.9

## **345.39 ms**

Spare service capacity

## **20.0 RPS**

Assumes Poisson arrivals, independent exponential service times, one server, FIFO scheduling and unlimited queue capacity.

## **20.5 The nonlinear relationship every system designer should understand**

For the M/M/1 model:

\\[ W=\frac{E[S]}{1-\rho} \\]

Therefore:

\\[ \frac{W}{E[S]}=\frac{1}{1-\rho} \\]

Add More

0.10.20.30.40.50.60.70.80.911020304050−10

Give feedback

The horizontal axis represents utilization as a fraction. The vertical axis represents response-time amplification relative to mean service time.

| Utilization | Response-time amplification |
| ----------- | --------------------------- |
| 10%         | 1.11×                       |
| 50%         | 2×                          |
| 70%         | 3.33×                       |
| 80%         | 5×                          |
| 90%         | 10×                         |
| 95%         | 20×                         |
| 99%         | 100×                        |

This is why performance engineering is not simply about maximizing resource utilization.

Running critical services close to their capacity limits can severely degrade customer experience.

These exact amplification factors are model-specific. Real systems with multiple workers, different arrival distributions and different scheduling policies may behave differently.

## **20.6 Phase 02 engineering outcomes**

The technical foundations covered in Phase 02 enable you to reason about:

### **As a software engineer**

- Measure application performance correctly.
- Identify unnecessary allocations and expensive operations.
- Understand asynchronous I/O and concurrency.
- Optimize latency and throughput.
- Write meaningful performance regression tests.

### **As a technical lead**

- Establish service performance targets.
- Review benchmark methodology.
- Identify architectural bottlenecks.
- Evaluate performance regression.
- Assess the consequences of workload growth.
- Guide teams toward measurable improvements.

### **As a solution architect**

- Estimate resource requirements.
- Design for peak and degraded operation.
- Establish capacity headroom.
- Evaluate architectural alternatives quantitatively.
- Understand distributed tail-latency risks.
- Challenge unrealistic performance claims.

### **In a big-tech system design interview**

You should now have the mathematical foundation to discuss:

- Peak RPS and TPS.
- Bandwidth and storage estimation.
- Database connection sizing.
- Concurrency and in-flight requests.
- Tail latency.
- Queue growth.
- Saturation boundaries.
- Performance bottlenecks.
- Capacity headroom.
- Measurement methodology.
- Overload protection.

Mastering Phase 02 provides a strong foundation, but solution architecture and senior system design interviews also require the remaining topics in our roadmap, including networking, databases, distributed systems, reliability, security and architectural trade-offs.

## **20.7 References and recommended reading**

### **Books**

| Book                                                  | Author                                                                   | Relevant subject                                                                  |
| ----------------------------------------------------- | ------------------------------------------------------------------------ | --------------------------------------------------------------------------------- |
| *Systems Performance, 2nd Edition*                    | Brendan Gregg                                                            | Performance methodology, benchmarking, CPU and I/O analysis                       |
| *The Art of Computer Systems Performance Analysis*    | Raj Jain                                                                 | Experimental design, workload characterization, statistics and measurement errors |
| *Performance Modeling and Design of Computer Systems* | Mor Harchol-Balter                                                       | Queueing theory, workload distributions and large-scale system performance        |
| *Quantitative System Performance*                     | Edward D. Lazowska, John Zahorjan, G. Scott Graham and Kenneth C. Sevcik | Operational analysis and capacity modeling                                        |
| *Designing Data-Intensive Applications*               | Martin Kleppmann                                                         | Distributed systems performance and data-system trade-offs                        |
| *Site Reliability Engineering*                        | Google SRE contributors                                                  | Monitoring, capacity planning, overload and service objectives                    |
| *Understanding Distributed Systems*                   | Roberto Vitillo                                                          | Distributed latency, scalability and reliability                                  |
| *Release It!, 2nd Edition*                            | Michael T. Nygard                                                        | Stabilizing production systems and avoiding cascading failures                    |
| *Computer Systems: A Programmer's Perspective*        | Randal E. Bryant and David R. O'Hallaron                                 | Measurement, hardware effects and application performance                         |

### **Research papers**

- Jeffrey Dean and Luiz André Barroso — *The Tail at Scale*.
- Neil J. Gunther — work on the Universal Scalability Law.
- John D. C. Little — *A Proof for the Queuing Formula: L = λW*.
- John F. C. Kingman — work on single-server queues in heavy traffic.

### **Technical documentation and resources**

- [BenchmarkDotNet execution methodology](https://benchmarkdotnet.org/articles/guides/how-it-works.html?utm_source=chatgpt.com)
- [HdrHistogram](https://github.com/HdrHistogram/HdrHistogram?utm_source=chatgpt.com)
- [k6 open and closed workload models](https://grafana.com/docs/k6/latest/using-k6/scenarios/concepts/open-vs-closed/?utm_source=chatgpt.com)
- [k6 dropped iterations](https://grafana.com/docs/k6/latest/using-k6/scenarios/concepts/dropped-iterations/?utm_source=chatgpt.com)
- [NIST Engineering Statistics Handbook — Confidence Limits for the Mean](https://itl.nist.gov/div898/handbook/eda/section3/eda352.htm?utm_source=chatgpt.com)
- [Microsoft .NET Stopwatch documentation](https://learn.microsoft.com/en-us/dotnet/api/system.diagnostics.stopwatch?utm_source=chatgpt.com)
- [Python time module](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)
- [Brendan Gregg's Systems Performance resources](https://www.brendangregg.com/systems-performance-2nd-edition-book.html?utm_source=chatgpt.com)
- [Google Site Reliability Engineering books](https://sre.google/books/?utm_source=chatgpt.com)
- [Our system design reference knowledge base](https://brain.tamnd.com/programming/system-design/?utm_source=chatgpt.com)

## **20.8 Next lesson — Begin Phase 03**

According to our System Design Engineering Master Roadmap, the next phase is:

### **Phase 03 — Computer Architecture, OS & Runtime**

Phase 02 taught us **how to measure and mathematically model system performance**.

Phase 03 will teach us **why computer systems consume resources and exhibit that performance internally**.

We will move below the application architecture into:

- CPU instructions and execution pipelines.
- Registers and hardware threads.
- Memory hierarchy.
- Cache lines and cache coherence.
- Operating system scheduling.
- Processes and threads.
- Virtual memory.
- Context switching.
- System calls.
- I/O architecture.
- Managed runtime internals.

The canonical Lesson 021 title in the available roadmap is **CPU, Instructions, Cores and Hardware Threads**.

### **Next lesson prompt**

```plaintext
Start Lesson 021 — CPU, Instructions, Cores and Hardware Threads.

Begin Phase 03 — Computer Architecture, OS and Runtime
of our System Design Engineering Master Roadmap and
follow our established 20-section learning standard.

Teach me in full technical detail, including computer
architecture fundamentals, Von Neumann architecture,
instruction set architecture (ISA), microarchitecture,
CPU registers, program counters, stack pointers,
arithmetic logic units, control units, machine
instructions, assembly language, instruction encoding,
fetch-decode-execute cycles, clock cycles, CPU
frequency, cycles per instruction (CPI), instructions
per cycle (IPC), instruction latency, instruction
throughput, instruction pipelines, pipeline hazards,
data dependencies, control dependencies, structural
hazards, branch prediction, branch misprediction,
speculative execution, superscalar execution,
out-of-order execution, execution ports, register
renaming, reorder buffers, retirement, instruction-level
parallelism, SIMD, vectorization, physical CPU cores,
logical processors, simultaneous multithreading (SMT),
hardware threads, multicore processors, CPU affinity,
frequency scaling, turbo boost, thermal throttling,
CPU time versus wall-clock time, hardware performance
counters, CPU-bound workloads, parallel speedup,
Amdahl's Law and CPU performance modeling.

Include mathematical derivations, internal CPU
architecture diagrams, instruction execution timelines,
interactive CPU pipeline and performance calculators,
standalone C#/.NET and Python implementations,
controlled CPU performance experiments, hardware
counter investigation where supported, enterprise
banking scenarios and practical laboratories.

Include a complete enterprise banking CPU capacity
case study covering API request processing, JSON
serialization, financial calculations, cryptographic
operations, transaction validation, CPU service demand,
physical cores versus logical processors, CPU
utilization, parallel execution, throughput saturation,
branch behavior and infrastructure capacity planning.

Distinguish actual execution results from theoretical
models and illustrative assumptions.

No introductory metadata card, cumulative engineering
project, ZIP files or knowledge assessment.
```

**Phase 02 — Performance, Mathematics and Measurement Fundamentals is now complete.**
