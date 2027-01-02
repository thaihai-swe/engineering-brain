# **Lesson 019 — Queueing Theory Fundamentals and Little's Law**

## **1. Introduction and engineering motivation**

Queueing theory is the mathematical study of systems in which work arrives, competes for limited resources, waits when those resources are unavailable, receives service and eventually leaves the system.

Almost every production software system contains queues, including systems that do not explicitly use a message broker.

When a customer initiates a banking transaction, the request may encounter:

- Network interface and operating-system queues.
- API gateway admission queues.
- Application thread-pool and CPU scheduling queues.
- Database connection-pool acquisition queues.
- Database transaction and lock queues.
- Storage I/O and transaction-log flush queues.
- External payment provider queues.
- Message broker and consumer queues.

Understanding these queues is fundamental to performance engineering, capacity planning, distributed systems, database reliability and solution architecture.

### **1.1 Why queueing theory matters**

Consider a database resource capable of processing 100 operations per second, with a mean service time of 10 milliseconds.

What happens as incoming traffic increases?

Mean response timeMean service time

0 ms300 ms600 ms900 ms1.2K ms020406070808590959899

This is the theoretical response-time curve for an M/M/1 queue.

| Arrival rate | Utilization | Mean service time | Mean response time |
| ------------ | ----------- | ----------------- | ------------------ |
| 20 RPS       | 20%         | 10 ms             | 12.5 ms            |
| 50 RPS       | 50%         | 10 ms             | 20 ms              |
| 80 RPS       | 80%         | 10 ms             | 50 ms              |
| 90 RPS       | 90%         | 10 ms             | 100 ms             |
| 95 RPS       | 95%         | 10 ms             | 200 ms             |
| 99 RPS       | 99%         | 10 ms             | 1,000 ms           |

The actual work performed by the resource has not become more expensive. The mean service time remains 10 ms.

The increase comes entirely from waiting.

**The fundamental engineering insight is that latency can increase nonlinearly even when workload increases linearly.**

This is why designing a system to operate continuously at its theoretical maximum throughput is generally unsuitable for latency-sensitive applications.

### **1.2 Relationship to previous lessons**

| Lesson                         | Foundation used in queueing theory                  |
| ------------------------------ | --------------------------------------------------- |
| 011 — Engineering calculations | Units, rates and dimensional analysis               |
| 012 — Latency                  | Service time, waiting time and response time        |
| 013 — Throughput               | Arrival rate, completion rate and service capacity  |
| 014 — Concurrency              | In-flight requests and resource occupancy           |
| 015 — Utilization              | Saturation and bottleneck identification            |
| 016 — Probability              | Expectations, variance and random variables         |
| 017 — Distributions            | Quantiles, histograms and probability distributions |
| 018 — Tail latency             | Queueing amplification, correlation and fan-out     |

Lesson 019 unifies these concepts into a mathematical framework that allows architects to reason about the behavior of systems under load.

## **2. Prerequisites and learning objectives**

The mathematical prerequisites are elementary probability, random variables, expectations, variance, exponential distributions, geometric series and basic integration.

The engineering prerequisites are an understanding of request processing, resource pools, concurrency, throughput and latency.

By the end of this lesson, you should understand how to construct analytical queueing models, derive Little's Law, calculate steady-state probabilities, estimate queue lengths and response times, model finite-capacity systems, analyze multi-server pools, implement discrete-event simulators and apply queueing theory to enterprise banking architectures.

We will distinguish three kinds of evidence throughout the lesson:

| Evidence     | Meaning                                          |
| ------------ | ------------------------------------------------ |
| Analytical   | Derived from a mathematical model                |
| Simulated    | Produced by executing a synthetic workload model |
| Illustrative | Assumed architecture or workload parameters      |

A simulation validates behavior under its modeled assumptions. It does not establish the performance of a real production banking system.

## **3. Queueing system terminology and foundations**

### **3.1 Basic queueing architecture**

A queueing system has an arrival process, a waiting area, one or more servers, a service-time distribution, a scheduling discipline, a capacity limit and a departure process.

A server in queueing theory is an abstract service resource. It does not necessarily mean a physical server.

For example, one server could represent a CPU core, an exclusive database lock, a database connection, a payment provider execution slot or a storage processing channel.

### **3.2 Standard mathematical notation**

| Symbol        | Meaning                                      | Unit          |
| ------------- | -------------------------------------------- | ------------- |
| \\(\lambda\\) | Arrival rate                                 | jobs/s        |
| \\(\mu\\)     | Service rate per server                      | jobs/s        |
| \\(X\\)       | Completion throughput                        | jobs/s        |
| \\(S\\)       | Random service duration                      | seconds       |
| \\(E[S]\\)    | Mean service duration                        | seconds       |
| \\(A\\)       | Inter-arrival duration                       | seconds       |
| \\(c\\)       | Number of parallel servers                   | count         |
| \\(K\\)       | Maximum total system capacity                | jobs          |
| \\(\rho\\)    | Traffic intensity per server                 | dimensionless |
| \\(L\\)       | Mean number in system                        | jobs          |
| \\(L_q\\)     | Mean number waiting                          | jobs          |
| \\(W\\)       | Mean time in system                          | seconds       |
| \\(W_q\\)     | Mean waiting time                            | seconds       |
| \\(P_n\\)     | Probability of \\(n\\) jobs in system        | probability   |
| \\(C_a^2\\)   | Squared coefficient of variation of arrivals | dimensionless |
| \\(C_s^2\\)   | Squared coefficient of variation of service  | dimensionless |

The mean service rate is:

\\[ \boxed{\mu=\frac{1}{E[S]}} \\]

For \\(c\\) identical parallel servers:

\\[ \boxed{\rho=\frac{\lambda}{c\mu}} \\]

For an infinite-buffer M/M/c queue, a stationary distribution exists when:

\\[ \lambda\<c\mu \\]

For finite-capacity systems, offered traffic can exceed capacity without an infinitely growing queue because excess arrivals are rejected.

### **3.3 Response-time decomposition**

For an individual request:

\\[ R_i=W\_{q,i}+S_i \\]

Taking expectations:

\\[ \boxed{W=W_q+E[S]} \\]

The expectation identity does not require waiting time and service time to be independent.

### **3.4 Kendall's notation**

Queueing systems are commonly classified using:

\\[ A/S/c/K/N/D \\]

| Position | Meaning                    |
| -------- | -------------------------- |
| A        | Inter-arrival distribution |
| S        | Service-time distribution  |
| c        | Number of servers          |
| K        | Total system capacity      |
| N        | Calling population size    |
| D        | Queue discipline           |

Common distribution symbols:

| Symbol    | Meaning                                          |
| --------- | ------------------------------------------------ |
| M         | Markovian: exponential inter-arrivals or service |
| D         | Deterministic                                    |
| G         | General distribution                             |
| GI        | General independent inter-arrivals               |
| \\(E_k\\) | Erlang distribution with \\(k\\) phases          |
| \\(H_k\\) | Hyperexponential distribution                    |

Common models:

| Model   | Description                                             |
| ------- | ------------------------------------------------------- |
| M/M/1   | Poisson arrivals, exponential service, one server       |
| M/M/c   | Poisson arrivals, exponential service, multiple servers |
| M/M/1/K | Single server, finite system capacity                   |
| M/M/c/c | Multiple servers, no waiting area                       |
| M/D/1   | Poisson arrivals, constant service duration             |
| M/G/1   | Poisson arrivals, general service distribution          |
| G/G/1   | General arrivals and service, one server                |

When omitted, capacity and calling population are conventionally infinite, and the scheduling discipline is commonly FCFS.

## **4. Mental models and queueing system behavior**

### **4.1 Empty, busy, saturated and overloaded systems**

**Idle**

Waiting

Empty

Servers

No requests are present.

**Busy**

Waiting

Empty

Servers

Some execution slots remain available.

**Saturated**

Waiting

Servers

Every execution slot is occupied.

**Overloaded**

Waiting

Servers

Offered demand exceeds sustainable processing capacity.

Saturation means all available service slots are occupied at a particular instant. Overload means incoming demand exceeds the system's sustainable processing capability over the relevant period.

A stable system can temporarily be saturated without being persistently overloaded.

### **4.2 Why queues exist below 100% utilization**

Suppose a server processes one request every 10 ms.

Four requests arrive at times 0, 1, 2 and 40 ms.

Waiting

Service

| Request | Arrival | Service begins | Departure | Waiting | Response |
| ------- | ------- | -------------- | --------- | ------- | -------- |
| 1       | 0       | 0              | 10        | 0       | 10       |
| 2       | 1       | 10             | 20        | 9       | 19       |
| 3       | 2       | 20             | 30        | 18      | 28       |
| 4       | 40      | 40             | 50        | 0       | 10       |

All values are milliseconds.

The server is busy for 40 out of 50 ms:

\\[ U=\frac{40}{50}=80\\% \\]

Nevertheless, requests 2 and 3 experience queueing.

This demonstrates that utilization alone is insufficient to determine latency. Arrival variability and service variability also matter.

### **4.3 Open versus closed queueing systems**

**Open system**

External arrivals occur independently of individual request completion.

**Closed system**

A fixed population repeatedly submits work and waits for completion.

An externally scheduled payment API workload is often modeled as open. A benchmark with 100 virtual users that each wait for a response before submitting the next request is closed.

This distinction will become particularly important in Lesson 020 when we investigate coordinated omission.

## **5. Mathematical foundations and complete derivations**

### **5.1 Arrival processes and inter-arrival times**

Let \\(N(t)\\) represent the number of arrivals during the interval \\((0,t]\\).

Let the arrival timestamps be:

\\[ T_1,T_2,\ldots,T_n \\]

The inter-arrival duration is:

\\[ A_i=T_i-T\_{i-1} \\]

For a renewal arrival process with finite mean inter-arrival time:

\\[ \boxed{\lambda=\frac1{E[A]}} \\]

For example, if the mean inter-arrival duration is 0.5 ms:

\\[ \lambda=\frac1{0.0005}=2000\text{ arrivals/s} \\]

However, knowing the mean inter-arrival duration does not tell us whether arrivals are evenly distributed, random, clustered or synchronized.

### **5.2 Poisson processes**

A homogeneous Poisson process with rate \\(\lambda\\) has the following properties:

1. \\(N(0)=0\\).
2. Arrivals in disjoint time intervals are independent.
3. Arrival counts depend on interval length rather than absolute time.
4. The probability of multiple arrivals in a sufficiently small interval is negligible relative to the interval length.

For a small interval \\(h\\):

\\[ P(N(h)=1)=\lambda h+o(h) \\]

\\[ P(N(h)=0)=1-\lambda h+o(h) \\]

\\[ P(N(h)\geq2)=o(h) \\]

The arrival-count distribution is:

\\[ \boxed{ P(N(t)=k)= \frac{(\lambda t)^ke^{-\lambda t}}{k!} } \\]

Its expectation and variance are:

\\[ E[N(t)]=\lambda t \\]

\\[ \operatorname{Var}(N(t))=\lambda t \\]

### **5.3 Interactive Poisson arrival calculator**

### **Poisson arrival distribution**

Arrival rate

100 RPS

Observation interval

50 ms

Expected arrivals

# **5.00**

Standard deviation

# **2.24**

Probability of zero arrivals

## **0.6738%**

Mean inter-arrival time

## **10.00 ms**

Bar heights represent relative probability. A constant average arrival rate still produces random short-term bursts.

### **5.4 Deriving exponential inter-arrival times**

Let \\(A\\) be the waiting time until the next Poisson arrival.

The event \\(A>t\\) means no arrival occurs during the next \\(t\\) seconds.

Therefore:

\\[ P(A>t)=P(N(t)=0) \\]

Using the Poisson probability formula:

\\[ P(A>t)=e^{-\lambda t} \\]

Consequently:

\\[ F_A(t)=1-e^{-\lambda t} \\]

Differentiating:

\\[ \boxed{f_A(t)=\lambda e^{-\lambda t}} \\]

Thus:

\\[ A\sim\operatorname{Exp}(\lambda) \\]

Using the survival integral:

\\[ E[A]=\int_0^\infty P(A>t)\\,dt \\]

\\[ =\int_0^\infty e^{-\lambda t}\\,dt \\]

\\[ \boxed{E[A]=\frac1\lambda} \\]

The variance is:

\\[ \boxed{\operatorname{Var}(A)=\frac1{\lambda^2}} \\]

The squared coefficient of variation is:

\\[ C_a^2= \frac{\operatorname{Var}(A)}{E[A]^2}=1 \\]

### **5.5 Memorylessness**

An exponential random variable satisfies:

\\[ P(A>s+t\mid A>s)=P(A>t) \\]

Proof:

\\[ \frac{P(A>s+t)}{P(A>s)} = \frac{e^{-\lambda(s+t)}}{e^{-\lambda s}} \\]

\\[ =e^{-\lambda t} \\]

This property is important because the remaining exponential service duration does not depend on how long the current job has already been receiving service.

It allows the number of jobs in an M/M/1 system to be sufficient to describe its Markov state.

For general service distributions, the number of jobs alone is usually insufficient. Residual service durations or additional state information may be necessary.

### **5.6 Poisson superposition and thinning**

Suppose independent arrival streams have rates:

\\[ \lambda_1,\lambda_2,\ldots,\lambda_n \\]

Their superposition is another Poisson process with rate:

\\[ \boxed{\lambda=\sum_i\lambda_i} \\]

If each arrival is independently classified into category \\(i\\) with probability \\(p_i\\), the resulting category stream is Poisson with rate:

\\[ \boxed{\lambda_i=p_i\lambda} \\]

Banking example:

\\[ \lambda=2000\text{ RPS} \\]

With independent workload classification:

\\[ \lambda\_{\text{balance}}=0.7(2000)=1400 \\]

\\[ \lambda\_{\text{transfer}}=0.2(2000)=400 \\]

\\[ \lambda\_{\text{statement}}=0.1(2000)=200 \\]

Real banking workloads may violate these assumptions because customers, scheduled jobs and external institutions generate correlated traffic.

### **5.7 Little's Law: fundamental definition**

Little's Law states:

\\[ \boxed{L=\lambda W} \\]

where:

- \\(L\\) is the long-run average number of jobs within a defined system boundary.
- \\(\lambda\\) is the long-run effective throughput through that boundary.
- \\(W\\) is the average time spent within that boundary.

For the waiting queue alone:

\\[ \boxed{L_q=\lambda W_q} \\]

For the service subsystem:

\\[ \boxed{L_s=\lambda E[S]} \\]

Therefore:

\\[ L=L_q+L_s \\]

\\[ =\lambda W_q+\lambda E[S] \\]

\\[ =\lambda W \\]

Little's Law is remarkably general. It does not require Poisson arrivals, exponential service, FCFS scheduling or independent waiting and service times.

It does require appropriate long-run averages, consistent population definitions and boundary conditions that make those averages meaningful.

### **5.8 Sample-path derivation of Little's Law**

Let \\(L(t)\\) be the number of jobs present at time \\(t\\).

Over an observation interval \\([0,T]\\), define the occupancy area:

\\[ A(T)=\int_0^T L(t)\\,dt \\]

This has units of job-seconds.

Each job contributes to the occupancy area for every instant it remains within the system.

For job \\(i\\), let \\(a_i\\) be its arrival time and \\(d_i\\) its departure time.

Its contribution within the observation window is:

\\[ w_i(T)= \max(0,\min(d_i,T)-\max(a_i,0)) \\]

Consequently, the exact finite-window identity is:

\\[ \boxed{ \int_0^T L(t)\\,dt=\sum_i w_i(T) } \\]

For a window containing complete lifetimes of \\(n\\) jobs and no boundary-crossing jobs:

\\[ \int_0^T L(t)\\,dt=\sum\_{i=1}^n W_i \\]

Divide both sides by \\(T\\):

\\[ \frac1T\int_0^T L(t)\\,dt = \frac nT \frac1n\sum\_{i=1}^nW_i \\]

Recognize the three quantities:

\\[ L_T=\frac1T\int_0^T L(t)\\,dt \\]

\\[ \lambda_T=\frac nT \\]

\\[ W_T=\frac1n\sum\_{i=1}^nW_i \\]

Therefore:

\\[ L_T=\lambda_TW_T \\]

Taking the appropriate long-run limits, with negligible boundary contributions:

\\[ \boxed{L=\lambda W} \\]

### **5.9 Numerical sample-path verification**

Using the four requests from Section 4:

\\[ \sum_i W_i=10+19+28+10=67\text{ job-ms} \\]

The observation interval is 50 ms.

Average occupancy:

\\[ L=\frac{67}{50}=1.34 \\]

Throughput:

\\[ \lambda=\frac4{0.05}=80\text{ jobs/s} \\]

Average response time:

\\[ W=\frac{67}{4}=16.75\text{ ms} \\]

Verify:

\\[ 80(0.01675)=1.34 \\]

The waiting area is:

\\[ 0+9+18+0=27\text{ job-ms} \\]

Therefore:

\\[ L_q=\frac{27}{50}=0.54 \\]

The service occupancy is:

\\[ L_s=\frac{40}{50}=0.8 \\]

And:

\\[ L=L_q+L_s=0.54+0.8=1.34 \\]

### **5.10 Interactive Little's Law calculator**

### **Little's Law engineering calculator**

OccupancyLatencyThroughput

Throughput (operations/s)

Mean time in system (ms)

Average system occupancy

# **108 jobs**

\\[ L=\lambda W \\]

Use mean latency, not p95 or p99. Throughput and occupancy must describe the same population and system boundary.Load banking baseline

### **5.11 Common mistakes when applying Little's Law**

| Incorrect application                                | Reason                                          |
| ---------------------------------------------------- | ----------------------------------------------- |
| \\(L=\lambda p99\\)                                  | Little's Law uses mean residence time           |
| Offered RPS × successful-request latency             | Populations may differ                          |
| API RPS × database holding time                      | Database visits per API request may differ      |
| Total registered customers × latency                 | Registered customers are not arrival throughput |
| Instantaneous RPS × historical mean latency          | Measurement windows may be inconsistent         |
| Using steady-state equations during growing overload | No stable long-run occupancy may exist          |

Little's Law is an accounting relationship, not a complete predictive queueing model.

It cannot independently determine all three quantities.

### **5.12 Operational laws**

Operational analysis derives relationships from observable system quantities without requiring a specific probability distribution.

Over an interval \\(T\\), define:

- \\(C\\): completed system requests.
- \\(C_i\\): completed operations at resource \\(i\\).
- \\(B_i\\): total busy time of resource \\(i\\).
- \\(V_i\\): average visits to resource \\(i\\) per completed request.

#### **Throughput law**

\\[ \boxed{X=\frac CT} \\]

#### **Utilization law**

For a single resource:

\\[ U_i=\frac{B_i}{T} \\]

Mean service time per operation:

\\[ S_i=\frac{B_i}{C_i} \\]

Resource throughput:

\\[ X_i=\frac{C_i}{T} \\]

Therefore:

\\[ \boxed{U_i=X_iS_i} \\]

For \\(c_i\\) equivalent servers, average utilization per server is:

\\[ \boxed{U_i=\frac{X_iS_i}{c_i}} \\]

#### **Forced-flow law**

\\[ V_i=\frac{C_i}{C} \\]

Therefore:

\\[ \boxed{X_i=V_iX} \\]

#### **Service-demand law**

The total service demand at resource \\(i\\) per system request is:

\\[ \boxed{D_i=V_iS_i} \\]

Combining the previous laws:

\\[ \boxed{U_i=\frac{XD_i}{c_i}} \\]

#### **Bottleneck law**

Since utilization cannot sustainably exceed one:

\\[ \frac{XD_i}{c_i}\leq1 \\]

Therefore:

\\[ \boxed{ X\_{\max}\leq\min_i\frac{c_i}{D_i} } \\]

This is an upper bound. Synchronization, contention, scheduling and other overheads may reduce achievable throughput.

#### **Interactive response-time law**

For a closed workload containing \\(N\\) users, mean response time \\(R\\) and mean think time \\(Z\\):

\\[ N=X(R+Z) \\]

Therefore:

\\[ \boxed{X=\frac{N}{R+Z}} \\]

and:

\\[ \boxed{R=\frac NX-Z} \\]

For 1,000 active users, each thinking for an average of four seconds and experiencing a mean response time of 200 ms:

\\[ X=\frac{1000}{4+0.2}=238.10\text{ RPS} \\]

The number of active users is not the same as the number of in-flight requests.

## **6. Markov chains, birth-death processes and internal state architecture**

### **6.1 Continuous-time Markov chains**

A continuous-time Markov chain, or CTMC, models transitions between discrete states at random times.

For an M/M/1 queue:

\\[ N(t)\in\\{0,1,2,\ldots\\} \\]

An arrival increases the state by one.

A service completion decreases the state by one, provided the system is nonempty.

### **6.2 Birth-death process**

For a general birth-death process:

\\[ n\rightarrow n+1 \\]

at rate \\(\lambda_n\\), and:

\\[ n\rightarrow n-1 \\]

at rate \\(\mu_n\\).

For M/M/1:

\\[ \lambda_n=\lambda \\]

\\[ \mu_n= \begin{cases} 0,&n=0\\\ \mu,&n\geq1 \end{cases} \\]

### **6.3 Transient state equations**

Let:

\\[ p_n(t)=P(N(t)=n) \\]

For state zero:

\\[ \frac{dp_0(t)}{dt} = -\lambda p_0(t)+\mu p_1(t) \\]

For \\(n\geq1\\):

\\[ \boxed{ \frac{dp_n(t)}{dt} = \lambda p\_{n-1}(t) +\mu p\_{n+1}(t) -(\lambda+\mu)p_n(t) } \\]

These equations describe how the probability distribution changes over time.

In matrix notation:

\\[ \mathbf p'(t)=\mathbf p(t)Q \\]

where \\(Q\\) is the infinitesimal generator matrix:

\\[ Q= \begin{bmatrix} -\lambda&\lambda&0&0&\cdots\\\ \mu&-(\lambda+\mu)&\lambda&0&\cdots\\\ 0&\mu&-(\lambda+\mu)&\lambda&\cdots\\\ \vdots&\vdots&\vdots&\vdots&\ddots \end{bmatrix} \\]

### **6.4 Steady-state probabilities**

At stationarity:

\\[ \frac{dp_n(t)}{dt}=0 \\]

For a birth-death chain, local balance gives:

\\[ \pi_n\lambda_n=\pi\_{n+1}\mu\_{n+1} \\]

Therefore:

\\[ \pi\_{n+1} = \pi_n\frac{\lambda_n}{\mu\_{n+1}} \\]

Repeated substitution gives:

\\[ \boxed{ \pi_n=\pi_0 \prod\_{i=0}^{n-1}\frac{\lambda_i}{\mu\_{i+1}} } \\]

The normalization condition is:

\\[ \sum\_{n=0}^{\infty}\pi_n=1 \\]

The sum must converge for a stationary probability distribution to exist.

### **6.5 PASTA property**

PASTA stands for **Poisson Arrivals See Time Averages**.

Under the appropriate nonanticipating system assumptions, a Poisson arrival observes the same state distribution as an independent observation at a random time.

Consequently:

\\[ P(\text{arrival sees }n\text{ jobs})=\pi_n \\]

This allows time-average occupancy probabilities to be used when calculating arrival waiting probabilities and blocking probabilities.

PASTA does not generally hold for arbitrary arrival processes.

For example, synchronized clients may systematically arrive during busy periods.

## **7. M/M/1 queue: complete analytical derivation**

### **7.1 Model assumptions**

The classical M/M/1 model assumes Poisson arrivals, independent exponential service durations, one server, infinite waiting capacity, FCFS scheduling and stationary rates.

Define:

\\[ \rho=\frac{\lambda}{\mu} \\]

Stability requires:

\\[ \boxed{\rho<1} \\]

### **7.2 Deriving the stationary occupancy distribution**

Local balance gives:

\\[ \lambda\pi_n=\mu\pi\_{n+1} \\]

Therefore:

\\[ \pi\_{n+1}=\rho\pi_n \\]

Repeated substitution:

\\[ \pi_n=\rho^n\pi_0 \\]

Normalization:

\\[ \pi_0\sum\_{n=0}^{\infty}\rho^n=1 \\]

For \\(\rho<1\\):

\\[ \sum\_{n=0}^{\infty}\rho^n=\frac1{1-\rho} \\]

Therefore:

\\[ \boxed{\pi_0=1-\rho} \\]

and:

\\[ \boxed{\pi_n=(1-\rho)\rho^n} \\]

### **7.3 Mean system occupancy**

\\[ L=\sum\_{n=0}^{\infty}n\pi_n \\]

Substitute the stationary distribution:

\\[ L=(1-\rho)\sum\_{n=0}^{\infty}n\rho^n \\]

Differentiate the geometric series:

\\[ \sum\_{n=1}^{\infty}n\rho^{n-1} = \frac1{(1-\rho)^2} \\]

Multiplying by \\(\rho\\):

\\[ \sum\_{n=1}^{\infty}n\rho^n = \frac{\rho}{(1-\rho)^2} \\]

Therefore:

\\[ \boxed{L=\frac{\rho}{1-\rho}} \\]

### **7.4 Mean queue length**

The expected number receiving service is:

\\[ L_s=P(N\geq1)=\rho \\]

Thus:

\\[ L_q=L-\rho \\]

\\[ =\frac{\rho}{1-\rho}-\rho \\]

\\[ \boxed{L_q=\frac{\rho^2}{1-\rho}} \\]

### **7.5 Mean response time**

Using Little's Law:

\\[ W=\frac L\lambda \\]

\\[ =\frac{\rho}{\lambda(1-\rho)} \\]

Since \\(\rho=\lambda/\mu\\):

\\[ \boxed{W=\frac1{\mu-\lambda}} \\]

### **7.6 Mean waiting time**

\\[ W_q=W-\frac1\mu \\]

\\[ =\frac1{\mu-\lambda}-\frac1\mu \\]

\\[ \boxed{ W_q=\frac{\lambda}{\mu(\mu-\lambda)} } \\]

Equivalently:

\\[ \boxed{ W_q=\frac{\rho}{1-\rho}E[S] } \\]

### **7.7 Response-time distribution**

An arriving request that observes \\(n\\) jobs must wait for their remaining service and its own service.

Because exponential service is memoryless:

\\[ R\mid N=n\sim\operatorname{Erlang}(n+1,\mu) \\]

The Laplace transform is:

\\[ E[e^{-sR}\mid N=n] = \left(\frac{\mu}{\mu+s}\right)^{n+1} \\]

Average over the geometric occupancy distribution:

\\[ E[e^{-sR}] = \sum\_{n=0}^{\infty} (1-\rho)\rho^n \left(\frac{\mu}{\mu+s}\right)^{n+1} \\]

Using the geometric-series identity:

\\[ E[e^{-sR}] = \frac{\mu-\lambda}{\mu-\lambda+s} \\]

This is the Laplace transform of an exponential distribution with rate \\(\mu-\lambda\\).

Consequently:

\\[ \boxed{R\sim\operatorname{Exp}(\mu-\lambda)} \\]

\\[ P(R>t)=e^{-(\mu-\lambda)t} \\]

The response-time quantile is:

\\[ \boxed{ Q_R(p)=\frac{-\ln(1-p)}{\mu-\lambda} } \\]

### **7.8 Waiting-time distribution**

An arrival has zero waiting time if it finds the server idle:

\\[ P(W_q=0)=1-\rho \\]

For positive waiting durations:

\\[ \boxed{ P(W_q>t)=\rho e^{-(\mu-\lambda)t} } \\]

The waiting-time distribution therefore contains a probability mass at zero and an exponential positive component.

Its quantile is:

\\[ Q\_{W_q}(p)= \begin{cases} 0,&p\leq1-\rho\\\ \frac{\ln(\rho/(1-p))}{\mu-\lambda}, &p>1-\rho \end{cases} \\]

### **7.9 Queue-length variance**

For the geometric stationary occupancy distribution:

\\[ \boxed{ \operatorname{Var}(N)= \frac{\rho}{(1-\rho)^2} } \\]

At 90% utilization:

\\[ E[N]=9 \\]

\\[ \operatorname{Var}(N)=90 \\]

\\[ \sigma_N=\sqrt{90}\approx9.49 \\]

The instantaneous queue population can vary considerably around its mean.

### **7.10 Interactive M/M/1 calculator**

### **M/M/1 queueing engineering calculator**

Arrival rate

80 RPS

Mean service duration

10 ms

Latency threshold

200 ms

Service capacity

# **100.00 RPS**

Traffic intensity

# **80.0%**

Mean response time

# **50.00 ms**

Mean waiting time

# **40.00 ms**

Mean system occupancy

# **4.00**

Mean queue length

# **3.20**

p95 response time

## **149.79 ms**

p99 response time

## **230.26 ms**

Probability of waiting

## **80.00%**

Latency threshold violations

## **1.832%**

Stationary system occupancy distributionRelative probability heights; probability of more than 20 jobs: 0.922%.Reset example

## **8. M/M/c multi-server queues and Erlang C**

### **8.1 Multi-server architecture**

Examples include worker pools, database connection pools, payment provider concurrency slots and multiple message consumers.

The key difference from M/M/1 is that several jobs can receive service simultaneously.

### **8.2 Offered traffic and utilization**

Define offered traffic:

\\[ a=\frac{\lambda}{\mu} \\]

The unit is Erlangs, representing the mean amount of offered service occupancy.

For \\(c\\) servers:

\\[ \boxed{\rho=\frac ac=\frac{\lambda}{c\mu}} \\]

Stability requires:

\\[ a\<c \\]

### **8.3 State-dependent departure rates**

For state \\(n\\):

\\[ \boxed{\mu_n=\min(n,c)\mu} \\]

If three servers exist and only two jobs are present, the total departure rate is \\(2\mu\\), not \\(3\mu\\).

The birth-death balance equations yield:

\\[ \pi_n= \begin{cases} \pi_0\frac{a^n}{n!},&0\leq n\<c\\\ \pi_0\frac{a^n}{c!c^{n-c}},&n\geq c \end{cases} \\]

For \\(n\geq c\\), rewrite:

\\[ \pi_n=\pi_0\frac{a^c}{c!}\rho^{n-c} \\]

### **8.4 Normalization**

Summing over all states:

\\[ 1=\pi_0 \left[ \sum\_{n=0}^{c-1}\frac{a^n}{n!} + \frac{a^c}{c!} \sum\_{j=0}^{\infty}\rho^j \right] \\]

Therefore:

\\[ \boxed{ \pi_0= \left[ \sum\_{n=0}^{c-1}\frac{a^n}{n!} + \frac{a^c}{c!(1-\rho)} \right]^{-1} } \\]

### **8.5 Erlang C waiting probability**

An arriving job waits if all servers are occupied.

Using PASTA:

\\[ P\_{\text{wait}}=P(N\geq c) \\]

Therefore:

\\[ \boxed{ C(c,a)= \frac{\frac{a^c}{c!(1-\rho)}} {\sum\_{n=0}^{c-1}\frac{a^n}{n!} +\frac{a^c}{c!(1-\rho)}} } \\]

This is the Erlang C formula.

### **8.6 Mean waiting and response times**

The positive waiting-time distribution is exponential with rate:

\\[ c\mu-\lambda \\]

Its unconditional survival function is:

\\[ \boxed{ P(W_q>t)=C(c,a)e^{-(c\mu-\lambda)t} } \\]

Integrating:

\\[ E[W_q]= \int_0^\infty P(W_q>t)\\,dt \\]

\\[ \boxed{ W_q=\frac{C(c,a)}{c\mu-\lambda} } \\]

Then:

\\[ \boxed{ W=W_q+\frac1\mu } \\]

\\[ \boxed{ L_q=\lambda W_q } \\]

\\[ \boxed{ L=L_q+a } \\]

### **8.7 M/M/c response-time distribution**

Let:

\\[ \alpha=c\mu-\lambda \\]

and \\(C=C(c,a)\\).

A request receives immediate service with probability \\(1-C\\).

Otherwise, it waits for an exponential duration with rate \\(\alpha\\), then receives exponential service with rate \\(\mu\\).

For \\(\alpha\neq\mu\\):

\\[ \boxed{ P(R>t)= (1-C)e^{-\mu t} + C\frac{\mu e^{-\alpha t}-\alpha e^{-\mu t}} {\mu-\alpha} } \\]

For \\(\alpha=\mu\\):

\\[ \boxed{ P(R>t)=e^{-\mu t}(1+C\mu t) } \\]

Response-time quantiles can be calculated using numerical root finding.

Do not substitute \\(c\mu-\lambda\\) into the M/M/1 response-time quantile formula and assume it gives the M/M/c response quantile.

### **8.8 Worked M/M/4 example**

Assume:

\\[ c=4,\quad\lambda=320,\quad\mu=100 \\]

Then:

\\[ a=3.2,\quad\rho=0.8 \\]

The normalization denominator is:

\\[ 1+3.2+\frac{3.2^2}{2!} +\frac{3.2^3}{3!} +\frac{3.2^4}{4!(0.2)} \\]

\\[ \approx36.6267 \\]

Erlang C:

\\[ C(4,3.2)\approx0.5964 \\]

Mean waiting:

\\[ W_q\approx\frac{0.5964}{400-320} \\]

\\[ \boxed{W_q\approx7.46\text{ ms}} \\]

Mean response:

\\[ \boxed{W\approx17.46\text{ ms}} \\]

Compare with four independently routed M/M/1 queues, each receiving 80 RPS:

\\[ W\_{\text{separate}}=\frac1{100-80}=50\text{ ms} \\]

A shared queue can significantly reduce waiting by allowing the next available server to process the next job.

### **8.9 Interactive Erlang C pool-sizing calculator**

### **Multi-server queue and connection-pool sizing**

Arrival rate

320 RPS

Mean holding time

10 ms

Parallel servers

4

Queue-wait threshold

10 ms

Offered service occupancy

# **3.20**

Utilization per server

# **80.00%**

Probability of waiting

# **59.643%**

Mean waiting time

# **7.455 ms**

Mean response time

# **17.455 ms**

Mean queue length

## **2.386**

Wait threshold violations

## **26.7994%**

p99 queue waiting

## **51.105 ms**

Minimum modeled server count for 99% of queue waits within 10 ms

# **6 servers**

Assumes independent exponential holding times, Poisson arrivals and one shared queue. This does not account for downstream capacity constraints.

### **8.10 Stable numerical evaluation**

Direct factorial calculations may overflow for large server counts.

A numerically convenient method begins with the Erlang B recurrence:

\\[ B_0=1 \\]

\\[ \boxed{ B_n=\frac{aB\_{n-1}}{n+aB\_{n-1}} } \\]

Erlang C can then be obtained through:

\\[ \boxed{ C(c,a)=\frac{B_c}{1-\rho+\rho B_c} } \\]

This avoids computing large factorials and powers directly.

## **9. Finite-capacity queues, blocking and Erlang B**

Infinite waiting queues are useful mathematical abstractions, but production systems have finite memory, finite connections, finite processing slots and finite customer deadlines.

Finite-capacity models allow us to analyze rejection and overload protection.

### **9.1 M/M/1/K queue**

An M/M/1/K system contains:

- One execution server.
- At most \\(K-1\\) waiting jobs.
- At most \\(K\\) jobs in the entire system.
- Rejection of arrivals when the system is full.

The state space is finite:

\\[ N(t)\in\\{0,1,\ldots,K\\} \\]

The arrival transition rate becomes:

\\[ \lambda_n= \begin{cases} \lambda,&n\<K\\\ 0,&n=K \end{cases} \\]

### **9.2 Stationary distribution**

As before:

\\[ \pi_n=\pi_0\rho^n \\]

But normalization uses a finite geometric series:

\\[ \pi_0\sum\_{n=0}^K\rho^n=1 \\]

For \\(\rho\neq1\\):

\\[ \boxed{ \pi_n= \frac{(1-\rho)\rho^n}{1-\rho^{K+1}} } \\]

For \\(\rho=1\\):

\\[ \boxed{\pi_n=\frac1{K+1}} \\]

Unlike the infinite-capacity M/M/1 model, this stationary distribution exists even when offered traffic exceeds service capacity.

The system remains bounded by rejecting excess work.

### **9.3 Blocking probability**

Using PASTA:

\\[ \boxed{ P\_{\text{block}}=\pi_K } \\]

Therefore:

\\[ P\_{\text{block}} = \frac{(1-\rho)\rho^K}{1-\rho^{K+1}} \\]

### **9.4 Effective throughput**

Not every offered arrival enters the system.

The admitted arrival rate is:

\\[ \boxed{ \lambda\_{\text{eff}} = \lambda(1-P\_{\text{block}}) } \\]

In steady state, assuming admitted jobs eventually complete:

\\[ X=\lambda\_{\text{eff}} \\]

Actual server utilization is:

\\[ \boxed{U=1-\pi_0} \\]

It is not necessarily equal to the offered traffic intensity \\(\rho\\), which may exceed one.

### **9.5 Mean occupancy**

For \\(\rho\neq1\\):

\\[ \boxed{ L= \frac{ \rho[1-(K+1)\rho^K+K\rho^{K+1}] }{ (1-\rho)(1-\rho^{K+1}) } } \\]

For \\(\rho=1\\):

\\[ \boxed{L=\frac K2} \\]

Applying Little's Law to admitted jobs:

\\[ \boxed{W=\frac L{\lambda\_{\text{eff}}}} \\]

Mean queue length:

\\[ L_q=L-U \\]

Mean queue waiting:

\\[ W_q=\frac{L_q}{\lambda\_{\text{eff}}} \\]

### **9.6 Interactive finite-capacity queue calculator**

### **Finite queue: latency versus rejection**

Offered arrival rate

120 RPS

Service capacity

100 RPS

Total system capacity

10 jobs

Blocking probability

# **19.26%**

Effective throughput

# **96.89 RPS**

Rejected requests/s

# **23.11**

Mean admitted response

# **69.26 ms**

Mean occupancy

## **6.71**

Actual server utilization

## **96.89%**

The final orange bar represents the full-system state. Increasing queue capacity can reduce blocking while increasing the latency of admitted requests.

### **9.7 Worked overload example**

Assume:

\\[ \lambda=120,\quad\mu=100,\quad K=10 \\]

Then:

\\[ \rho=1.2 \\]

The blocking probability is:

\\[ P\_{\text{block}}\approx19.2586\\% \\]

Effective throughput:

\\[ X=120(1-0.192586) \\]

\\[ \boxed{X\approx96.89\text{ RPS}} \\]

Approximately 23.11 requests per second are rejected.

The infinite-buffer version of this system has no finite stationary occupancy. The finite-buffer version maintains bounded occupancy at the cost of rejected work.

### **9.8 Erlang B loss system**

An M/M/c/c queue has \\(c\\) servers and no waiting area.

An arriving job is either admitted immediately or rejected.

The blocking probability is:

\\[ \boxed{ B(c,a)= \frac{a^c/c!} {\sum\_{n=0}^c a^n/n!} } \\]

This is the Erlang B formula.

Its stable recurrence is:

\\[ B_0=1 \\]

\\[ B_n=\frac{aB\_{n-1}}{n+aB\_{n-1}} \\]

The carried traffic is:

\\[ a\_{\text{carried}}=a(1-B(c,a)) \\]

Average server utilization:

\\[ U=\frac{a\_{\text{carried}}}{c} \\]

### **9.9 Erlang B versus Erlang C**

| Property              | Erlang B                    | Erlang C                  |
| --------------------- | --------------------------- | ------------------------- |
| Model                 | M/M/c/c                     | M/M/c                     |
| Waiting area          | None                        | Infinite                  |
| Excess arrivals       | Rejected                    | Wait                      |
| Primary probability   | Blocking                    | Waiting                   |
| Stability requirement | Finite-state model          | \\(\lambda\<c\mu\\)       |
| Typical use           | Immediate admission control | Worker and resource pools |

Erlang B also has an important insensitivity property: under the classical Poisson loss-system assumptions, blocking depends on mean service duration rather than the full service-time distribution. This does not extend generally to Erlang C waiting times.

## **10. General service distributions: M/D/1, M/G/1 and G/G/1**

### **10.1 Why exponential service is not always realistic**

Consider three resources with identical mean service time of 10 ms.

**Deterministic service**

Every job requires exactly 10 ms.

**Variable service**

Jobs have different service durations.

**Heavy-tailed service**

Most jobs are inexpensive, but occasional jobs occupy the resource for a long time.

The mean alone cannot explain their queueing behavior.

The second moment of service duration is particularly important.

### **10.2 Squared coefficient of variation**

For a random variable \\(S\\):

\\[ C_s^2= \frac{\operatorname{Var}(S)}{E[S]^2} \\]

Common examples:

| Service distribution       | SCV                      |
| -------------------------- | ------------------------ |
| Deterministic              | 0                        |
| Erlang with \\(k\\) phases | \\(1/k\\)                |
| Exponential                | 1                        |
| Lognormal                  | \\(e^{\sigma^2}-1\\)     |
| Hyperexponential           | Typically greater than 1 |

For Pareto distributions, variance may be infinite even when the mean exists.

### **10.3 Pollaczek–Khinchine formula**

For a stable M/G/1 FCFS queue with IID service times independent of Poisson arrivals:

\\[ \boxed{ W_q= \frac{\lambda E[S^2]}{2(1-\rho)} } \\]

where:

\\[ \rho=\lambda E[S] \\]

#### **Derivation using residual service time**

An arriving request may observe a job already receiving service.

The mean residual service duration, conditional on observing a busy server, is:

\\[ E[S\_{\text{res}}] = \frac{E[S^2]}{2E[S]} \\]

The unconditional expected residual service work is:

\\[ \rho E[S\_{\text{res}}] \\]

Substituting:

\\[ \rho\frac{E[S^2]}{2E[S]} = \frac{\lambda E[S^2]}2 \\]

The arriving request must also wait for the jobs already in the queue.

Expected queued service work:

\\[ L_qE[S] \\]

Therefore:

\\[ W_q= \frac{\lambda E[S^2]}2 + L_qE[S] \\]

Using Little's Law:

\\[ L_q=\lambda W_q \\]

Thus:

\\[ W_q= \frac{\lambda E[S^2]}2 + \lambda W_qE[S] \\]

Rearranging:

\\[ W_q(1-\rho)=\frac{\lambda E[S^2]}2 \\]

Finally:

\\[ \boxed{ W_q= \frac{\lambda E[S^2]}{2(1-\rho)} } \\]

### **10.4 SCV representation**

Since:

\\[ E[S^2]=E[S]^2+\operatorname{Var}(S) \\]

\\[ =E[S]^2(1+C_s^2) \\]

we obtain:

\\[ \boxed{ W_q= \frac{\rho}{1-\rho} \frac{1+C_s^2}{2}E[S] } \\]

This separates three major contributors to waiting:

\\[ \underbrace{\frac{\rho}{1-\rho}}\_{\text{utilization}} \quad \underbrace{\frac{1+C_s^2}{2}}\_{\text{variability}} \quad \underbrace{E[S]}\_{\text{service scale}} \\]

### **10.5 M/D/1 derivation**

For deterministic service:

\\[ C_s^2=0 \\]

Therefore:

\\[ \boxed{ W_q=\frac{\rho E[S]}{2(1-\rho)} } \\]

Compared with M/M/1 at the same arrival rate and mean service duration:

\\[ W_q^{M/D/1} = \frac12W_q^{M/M/1} \\]

The deterministic model has half the mean queue waiting time, although its total response time is not necessarily halved.

### **10.6 Service variability comparison**

At 80% utilization and 10 ms mean service time:

Mean waiting

Mean response

0 ms150 ms300 ms450 msSCV 0SCV 0.5SCV 1SCV 4SCV 9SCV 19

This is why separating short interactive transactions from long analytical workloads can improve latency even without adding CPU capacity.

### **10.7 Inspection paradox**

Suppose 99% of transactions hold a lock for 40 ms, while 1% hold it for two seconds.

The mean service duration is:

\\[ E[S]=0.99(0.04)+0.01(2) \\]

\\[ =0.0596\text{ s} \\]

The fraction of busy service time attributable to long transactions is:

\\[ \frac{0.01(2)}{0.0596} \\]

\\[ \boxed{33.56\\%} \\]

Although long transactions constitute only 1% of transactions, they consume approximately one-third of total lock-holding time.

An arriving request is disproportionately likely to encounter a long transaction in progress.

This length-biased observation is a manifestation of the inspection paradox.

### **10.8 Infinite variance and finite utilization**

For a Pareto service distribution with shape parameter:

\\[ 1<\alpha\leq2 \\]

the mean service duration is finite, but its second moment is infinite.

It is therefore possible to have:

\\[ \rho<1 \\]

while:

\\[ E[W_q]=\infty \\]

under the classical M/G/1 assumptions.

Stability does not automatically imply acceptable mean latency.

### **10.9 Kingman's approximation for G/G/1**

For general independent inter-arrival and service durations:

\\[ \boxed{ W_q\approx \frac{\rho}{1-\rho} \frac{C_a^2+C_s^2}{2}E[S] } \\]

This is commonly called Kingman's VUT approximation:

- V: variability.
- U: utilization.
- T: service time.

It is especially useful as a heavy-traffic approximation. It is not an exact general G/G/1 formula.

### **10.10 Interactive variability and utilization calculator**

### **Kingman VUT queueing calculator**

Utilization

80%

Arrival SCV

1.0

Service SCV

1.0

Mean service time

10 ms

Estimated mean waiting

# **40.00 ms**

Estimated mean response

# **50.00 ms**

Utilization multiplier

## **4.00×**

Variability multiplier

## **1.00×**

Deterministic service

Exponential service

Selected service SCV

Log-transformed waiting-time axis. The approximation becomes the exact M/G/1 mean-wait formula when arrivals are Poisson.

## **11. Queueing disciplines, scheduling and execution algorithms**

### **11.1 Scheduling discipline comparison**

| Discipline              | Mechanism                          | Principal trade-off                         |
| ----------------------- | ---------------------------------- | ------------------------------------------- |
| FCFS/FIFO               | Arrival order                      | Simple, but vulnerable to long-job blocking |
| LCFS/LIFO               | Most recent job first              | Older jobs may experience long delays       |
| SJF                     | Shortest job first                 | Requires service-time estimates             |
| SRPT                    | Shortest remaining processing time | Long jobs may be repeatedly delayed         |
| Round robin             | Fixed execution time slices        | Context-switch overhead                     |
| Processor sharing       | Capacity shared among active jobs  | Abstract idealization of time sharing       |
| Strict priority         | Highest-priority job first         | Low-priority starvation                     |
| Weighted fair queueing  | Weighted service allocation        | Additional scheduling complexity            |
| Earliest deadline first | Nearest deadline first             | Requires meaningful deadlines               |

### **11.2 Head-of-line blocking**

Suppose four jobs arrive simultaneously in this order:

\\[ S=[100,10,10,10]\text{ ms} \\]

FCFS mean response:

\\[ \frac{100+110+120+130}{4}=115\text{ ms} \\]

SJF mean response:

\\[ \frac{10+20+30+130}{4}=47.5\text{ ms} \\]

Total service demand remains unchanged. Scheduling changes who waits and for how long.

### **11.3 Nonpreemptive priority queue**

For an M/G/1 system with \\(P\\) strict nonpreemptive priority classes, define:

\\[ \rho_i=\lambda_iE[S_i] \\]

and:

\\[ W_0=\frac12\sum\_{i=1}^P\lambda_iE[S_i^2] \\]

For class \\(k\\), with class 1 being highest priority:

\\[ \boxed{ W\_{q,k}= \frac{W_0} {\left(1-\sum\_{i=1}^{k}\rho_i\right)  \left(1-\sum\_{i=1}^{k-1}\rho_i\right)} } \\]

Assume independent Poisson class arrivals, independent service times, FCFS within each class and total utilization below one.

Priority scheduling redistributes waiting rather than creating additional processing capacity.

In banking, payment authorization might receive higher priority than bulk statement generation. Lower-priority workloads still require fairness guarantees and bounded starvation.

### **11.4 Processor sharing**

Under ideal processor sharing, if \\(n\\) jobs are active, each receives:

\\[ \frac1n \\]

of the server's processing capacity.

For a classical M/G/1 processor-sharing queue, conditional mean response for a job requiring service \\(x\\) is:

\\[ \boxed{ E[R\mid S=x]=\frac{x}{1-\rho} } \\]

This is one reason processor sharing can protect short jobs from waiting behind a single large job.

Real operating systems approximate aspects of processor sharing through scheduling and time slicing, but incur overhead and have more complex policies.

### **11.5 Interactive scheduling simulator**

### **Scheduling and head-of-line blocking laboratory**

FCFSShortest job first

Long job service time

100 ms

Short job service time

10 ms

Number of short jobs

5

Mean response time

# **125.00 ms**

Mean waiting time

# **100.00 ms**

Total service demand

## **150 ms**

Final completion time

## **150 ms**

All jobs arrive at time zero. Service durations are known in advance, and scheduling is nonpreemptive.

## **12. Queueing networks and distributed system architecture**

### **12.1 Tandem queues**

A request may visit multiple service centers sequentially.

For a sequential path:

\\[ R=R_1+R_2+\cdots+R_n \\]

Therefore:

\\[ E[R]=\sum_iE[R_i] \\]

Independence is not required to add expectations.

However:

\\[ Q_R(0.99)\neq\sum_iQ\_{R_i}(0.99) \\]

in general.

This connects directly to Lesson 018's treatment of distributed latency amplification.

### **12.2 Routing and traffic equations**

Let:

- \\(\gamma_i\\) be the external arrival rate to node \\(i\\).
- \\(p\_{ji}\\) be the probability of routing from node \\(j\\) to node \\(i\\).
- \\(\lambda_i\\) be the total arrival rate at node \\(i\\).

Flow conservation gives:

\\[ \boxed{ \lambda_i=\gamma_i+\sum_j\lambda_jp\_{ji} } \\]

In vector form:

\\[ \boldsymbol\lambda = \boldsymbol\gamma+P^T\boldsymbol\lambda \\]

Therefore, for an appropriately open routing network:

\\[ \boxed{ \boldsymbol\lambda=(I-P^T)^{-1}\boldsymbol\gamma } \\]

### **12.3 Feedback and retry example**

A service receives 1,000 original requests per second.

After each attempt, a request independently returns for another attempt with probability 0.1.

Then:

\\[ \lambda=1000+0.1\lambda \\]

\\[ 0.9\lambda=1000 \\]

\\[ \boxed{\lambda=1111.11\text{ attempts/s}} \\]

This is equivalent to the unlimited geometric retry model from Lesson 018.

If the resource can process only 1,050 attempts per second, the feedback loop makes the infinite-buffer model unstable.

### **12.4 Burke's theorem**

For a stationary M/M/1 queue with Poisson arrivals at rate \\(\lambda\\), the departure process is also Poisson with rate \\(\lambda\\).

This important result helps explain why certain interconnected Markovian queueing systems remain analytically tractable.

It does not imply that departures from arbitrary application queues, batching systems or general-service queues are Poisson.

### **12.5 Open Jackson networks**

An open Jackson network consists of Markovian service centers, external Poisson arrivals and probabilistic routing satisfying the model's assumptions.

For stable nodes, the stationary joint occupancy distribution has product form:

\\[ \boxed{ P(N_1=n_1,\ldots,N_m=n_m) = \prod\_{i=1}^m\pi_i(n_i) } \\]

For single-server nodes:

\\[ \pi_i(n_i)=(1-\rho_i)\rho_i^{n_i} \\]

Consequently:

\\[ L\_{\text{network}}=\sum_iL_i \\]

For an external arrival rate \\(\gamma\\):

\\[ W\_{\text{network}}= \frac{L\_{\text{network}}}{\gamma} \\]

The product-form result is powerful but depends on specific assumptions. General microservice graphs with synchronized fan-out, shared databases, batching and correlated failures are not automatically Jackson networks.

### **12.6 Closed queueing networks**

A closed network contains a fixed population of circulating jobs.

For example, a load generator with 200 clients may repeatedly execute:

Client think timeApplication queueDatabase queueResponse

The total number of clients remains fixed.

Mean value analysis, or MVA, is a method for analyzing certain product-form closed queueing networks.

For single-server FCFS service centers with appropriate exponential-service assumptions:

\\[ R_i(N)=D_i[1+L_i(N-1)] \\]

Then:

\\[ R(N)=\sum_iR_i(N) \\]

\\[ X(N)=\frac{N}{Z+R(N)} \\]

\\[ L_i(N)=X(N)R_i(N) \\]

Start with:

\\[ L_i(0)=0 \\]

and iterate from population 1 through \\(N\\).

### **12.7 Bottleneck bounds for closed workloads**

Let:

\\[ D=\sum_iD_i \\]

and:

\\[ D\_{\max}=\max_iD_i \\]

For a single-server-center model:

\\[ \boxed{ X(N)\leq \min\left( \frac{N}{D+Z}, \frac1{D\_{\max}} \right) } \\]

Response-time lower bound:

\\[ \boxed{ R(N)\geq\max(D,ND\_{\max}-Z) } \\]

These bounds reveal why increasing client concurrency eventually produces little additional throughput but substantially more waiting.

## **13. Overload, backlog drainage and reliability engineering**

### **13.1 Queue growth under sustained overload**

A fluid approximation models queue growth as:

\\[ \frac{dQ(t)}{dt}=\lambda(t)-\mu(t) \\]

when the queue is nonempty and the resource is work-conserving.

For constant overload:

\\[ \lambda>\mu \\]

\\[ \boxed{ Q(t)=Q(0)+(\lambda-\mu)t } \\]

This is a deterministic fluid model, not the exact sample path of a stochastic queue.

### **13.2 Backlog drainage**

After the arrival rate decreases below service capacity:

\\[ \lambda\_{\text{recovery}}<\mu \\]

the net drainage rate is:

\\[ \mu-\lambda\_{\text{recovery}} \\]

Therefore:

\\[ \boxed{ T\_{\text{drain}}= \frac{Q_0}{\mu-\lambda\_{\text{recovery}}} } \\]

### **13.3 Interactive overload and recovery simulator**

### **Traffic burst and backlog recovery**

Normal arrival rate

800 RPS

Burst arrival rate

1600 RPS

Processing capacity

1000 RPS

Burst duration

10 s

Backlog after burst

# **6,000**

Recovery time

# **30.0 s**

Net recovery capacity

## **200 RPS**

Queue delay at burst end

## **6.00 s**

Fluid approximation with an initially empty queue, constant processing capacity and no rejection or retries.

### **13.4 Why large queues can be dangerous**

Suppose a payment service can process 500 requests per second and allows 10,000 requests to wait.

A request joining the back of a full queue may experience approximately:

\\[ \frac{10000}{500}=20\text{ seconds} \\]

of queue waiting under a constant-rate fluid approximation.

If the customer deadline is 300 ms, most of this queued work may already be useless by the time execution begins.

A queue should be sized according to latency budgets, memory limits, burst tolerance and business semantics—not merely available memory.

### **13.5 Admission control, backpressure and load shedding**

Incoming workload

Admission controller

Admitted

Bounded queue

Worker pool

Downstream resource

Capacity unavailable

Reject, defer or apply backpressure

Retry only under a controlled policy.

| Mechanism            | Purpose                                             |
| -------------------- | --------------------------------------------------- |
| Admission control    | Decide whether new work enters the system           |
| Rate limiting        | Bound arrivals over time                            |
| Concurrency limiting | Bound simultaneous execution                        |
| Backpressure         | Signal producers to reduce their sending rate       |
| Load shedding        | Discard or reject selected work                     |
| Deadline enforcement | Prevent expired work from consuming resources       |
| Bulkheads            | Isolate workloads and failure domains               |
| Durable deferral     | Preserve accepted business work for later execution |

For financial operations, load shedding must not silently discard an already accepted payment instruction.

A rejected request and a durably accepted pending transaction have different business semantics.

## **14. Technology comparison and implementation investigation**

### **14.1 Queueing mechanisms across the technology stack**

| Technology        | Queueing mechanism                   | Diagnostic signals                            |
| ----------------- | ------------------------------------ | --------------------------------------------- |
| Linux             | CPU run queues                       | Runnable tasks, CPU pressure, scheduler delay |
| .NET              | Thread pool                          | Queue length, thread count, completed work    |
| ASP.NET Core      | Request and concurrency limiters     | Queued, admitted and rejected requests        |
| HTTP client       | Connection acquisition               | Pending requests, connection duration         |
| SQL Server        | Locks, workers, memory grants        | Wait statistics, blocking, pending grants     |
| PostgreSQL        | Backend processes and locks          | Wait events, active sessions, lock queues     |
| MySQL InnoDB      | Locks and internal execution         | Performance Schema, lock waits                |
| Redis             | Command execution and client buffers | Command latency, slow log, buffer metrics     |
| Storage           | Device submission queues             | Queue depth, IOPS, latency                    |
| Kafka             | Partition and consumer backlogs      | Consumer lag, fetch and produce latency       |
| Azure Service Bus | Message queues                       | Active messages, throttling, delivery latency |

### **14.2 Application worker queues versus asynchronous I/O**

A blocked thread occupies a thread-pool resource while waiting.

An asynchronously suspended operation may release its execution thread but continue occupying other resources.

For example:

```plaintext
HTTP request
    |
    +-- CPU execution
    |
    +-- Await database connection
    |
    +-- Hold database connection
    |       |
    |       +-- Await database response
    |
    +-- Resume CPU execution
    |
    +-- Return response
```

Asynchronous execution can reduce thread occupancy without reducing database connection occupancy.

Different resources therefore require separate applications of Little's Law.

### **14.3 Database connection pools**

For a connection pool:

\\[ L\_{\text{connections}} = X\_{\text{acquisitions}} E[T\_{\text{holding}}] \\]

This holding time begins when the connection is acquired and ends when it is returned.

Connection acquisition waiting belongs to a different interval.

Increasing the pool size may reduce acquisition waiting but increase database CPU contention, lock contention and storage queueing.

### **14.4 Storage queue depth**

For a stable storage workload:

\\[ \boxed{ QD=\text{IOPS}\times E[T\_{\text{I/O}}] } \\]

For 6,400 IOPS and a mean I/O completion time of 2 ms:

\\[ QD=6400(0.002)=12.8 \\]

The device has an average of 12.8 outstanding I/O operations under the specified measurement boundary.

Modern SSDs and cloud storage services use parallel channels, caching, batching and complex internal scheduling. Treating an entire storage device as a single M/M/1 server is usually an oversimplification.

### **14.5 Source-code investigation targets**

| Repository                                                                         | Investigation area                       |
| ---------------------------------------------------------------------------------- | ---------------------------------------- |
| [dotnet/runtime](https://github.com/dotnet/runtime?utm_source=chatgpt.com)         | ThreadPool, Channels, SemaphoreSlim      |
| [dotnet/aspnetcore](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com)   | HTTP processing and admission middleware |
| [postgres/postgres](https://github.com/postgres/postgres?utm_source=chatgpt.com)   | Lock manager and process wait mechanisms |
| [mysql/mysql-server](https://github.com/mysql/mysql-server?utm_source=chatgpt.com) | InnoDB scheduling and lock management    |
| [apache/kafka](https://github.com/apache/kafka?utm_source=chatgpt.com)             | Request processing and partition queues  |
| [torvalds/linux](https://github.com/torvalds/linux?utm_source=chatgpt.com)         | CPU scheduling and block I/O             |

These are source investigation entry points. No specific repository revision was downloaded or inspected for this lesson.

## **15. Standalone C#/.NET queueing implementations**

### **15.1 Analytical queueing model library**

Create a standalone console application:

```bash
dotnet new console -n QueueingTheoryLab
cd QueueingTheoryLab
```

Replace `Program.cs` with the following implementation.

```csharp

using System;

var single = QueueModels.MM1(80, 100);

Console.WriteLine($"M/M/1: {single}");

var multi = QueueModels.MMc(320, 100, 4);

Console.WriteLine($"M/M/4: {multi}");

Console.WriteLine(
    $"Erlang B: {QueueModels.ErlangB(4, 3.2):P4}");

Console.WriteLine(
    $"M/G/1 wait: " +
    $"{QueueModels.MG1Wait(80, .01, 4) * 1000:F3} ms");

Console.WriteLine(
    $"Kingman wait: " +
    $"{QueueModels.Kingman(80, .01, 2, 4) * 1000:F3} ms");

public record QueueResult(
    double Utilization,
    double WaitProbability,
    double MeanWait,
    double MeanResponse,
    double MeanQueueLength,
    double MeanOccupancy);

public static class QueueModels
{
    public static QueueResult MM1(
        double lambda, double mu)
    {
        Validate(lambda, mu, 1);

        double rho = lambda / mu;
        double response = 1 / (mu - lambda);
        double wait = response - 1 / mu;

        return new QueueResult(
            rho,
            rho,
            wait,
            response,
            lambda * wait,
            lambda * response);
    }

    public static double ErlangB(
        int servers, double offeredTraffic)
    {
        if (servers < 1 ||
            !double.IsFinite(offeredTraffic) ||
            offeredTraffic < 0)
            throw new ArgumentOutOfRangeException();

        double blocking = 1;

        for (int n = 1; n <= servers; n++)
        {
            blocking =
                offeredTraffic * blocking /
                (n + offeredTraffic * blocking);
        }

        return blocking;
    }

    public static QueueResult MMc(
        double lambda,
        double mu,
        int servers)
    {
        Validate(lambda, mu, servers);

        double a = lambda / mu;
        double rho = a / servers;

        double b = ErlangB(servers, a);

        double c =
            b / (1 - rho + rho * b);

        double wait =
            c / (servers * mu - lambda);

        double response = wait + 1 / mu;

        return new QueueResult(
            rho,
            c,
            wait,
            response,
            lambda * wait,
            lambda * response);
    }

    public static double MG1Wait(
        double lambda,
        double meanService,
        double serviceScv)
    {
        Validate(lambda, 1 / meanService, 1);

        if (!double.IsFinite(serviceScv) ||
            serviceScv < 0)
            throw new ArgumentOutOfRangeException();

        double rho = lambda * meanService;

        return rho / (1 - rho)
             * (1 + serviceScv) / 2
             * meanService;
    }

    public static double Kingman(
        double lambda,
        double meanService,
        double arrivalScv,
        double serviceScv)
    {
        Validate(lambda, 1 / meanService, 1);

        if (!double.IsFinite(arrivalScv) ||
            !double.IsFinite(serviceScv) ||
            arrivalScv < 0 ||
            serviceScv < 0)
            throw new ArgumentOutOfRangeException();

        double rho = lambda * meanService;

        return rho / (1 - rho)
             * (arrivalScv + serviceScv) / 2
             * meanService;
    }

    private static void Validate(
        double lambda,
        double mu,
        int servers)
    {
        if (!double.IsFinite(lambda) ||
            !double.IsFinite(mu) ||
            lambda < 0 ||
            mu <= 0 ||
            servers < 1 ||
            lambda >= servers * mu)
        {
            throw new ArgumentException(
                "Invalid or unstable queue.");
        }
    }
}

```

All durations returned by the library are in seconds.

Expected analytical values include:

| Model                                    | Mean waiting | Mean response |
| ---------------------------------------- | ------------ | ------------- |
| M/M/1, 80% utilization                   | 40 ms        | 50 ms         |
| M/M/4, 80% utilization                   | 7.455 ms     | 17.455 ms     |
| M/G/1, SCV 4                             | 100 ms       | 110 ms        |
| Kingman, arrival SCV 2 and service SCV 4 | 120 ms       | 130 ms        |

### **15.2 Discrete-event simulation algorithm**

For a multi-server FCFS system, maintain a min-heap of server availability timestamps.

For every arriving request:

```plaintext
Generate next arrival time

Find earliest available server

Generate service duration

Start time = max(arrival, server availability)

Departure = start time + service duration

Update server availability

Record waiting time and response time
```

For \\(c\\) servers and \\(n\\) jobs:

\\[ \boxed{\text{Scheduling complexity}=O(n\log c)} \\]

The heap requires \\(O(c)\\) scheduling state. Recording all observations for exact empirical quantiles requires additional \\(O(n)\\) storage.

### **15.3 C# discrete-event simulator**

```csharp

using System;
using System.Collections.Generic;
using System.Linq;

foreach (int servers in new[] { 1, 4 })
{
    var result = Simulator.Run(
        seed: 1900,
        arrivalRate: servers * 80,
        serviceRate: 100,
        servers: servers,
        samples: 100_000,
        warmup: 10_000);

    Console.WriteLine(
        $"Servers: {servers}, " +
        $"Mean wait: {result.Wait * 1000:F3} ms, " +
        $"Mean response: {result.Response * 1000:F3} ms, " +
        $"p99: {result.P99 * 1000:F3} ms");
}

public static class Simulator
{
    public static (
        double Wait,
        double Response,
        double P99) Run(
        int seed,
        double arrivalRate,
        double serviceRate,
        int servers,
        int samples,
        int warmup)
    {
        if (arrivalRate <= 0 ||
            serviceRate <= 0 ||
            servers <= 0 ||
            samples <= 0 ||
            warmup < 0 ||
            arrivalRate >= servers * serviceRate)
            throw new ArgumentException();

        var random = new Random(seed);

        var available =
            new PriorityQueue<int, double>();

        for (int i = 0; i < servers; i++)
            available.Enqueue(i, 0);

        double arrival = 0;
        double totalWait = 0;

        var responses = new double[samples];

        for (int i = 0; i < samples + warmup; i++)
        {
            arrival += Exponential(
                random, arrivalRate);

            available.TryDequeue(
                out int server,
                out double freeAt);

            double start =
                Math.Max(arrival, freeAt);

            double service =
                Exponential(random, serviceRate);

            double departure = start + service;

            available.Enqueue(server, departure);

            if (i >= warmup)
            {
                totalWait += start - arrival;

                responses[i - warmup] =
                    departure - arrival;
            }
        }

        Array.Sort(responses);

        int index =
            (int)Math.Ceiling(.99 * samples) - 1;

        return (
            totalWait / samples,
            responses.Average(),
            responses[index]);
    }

    private static double Exponential(
        Random random, double rate)
    {
        return -Math.Log(1 - random.NextDouble())
               / rate;
    }
}

```

This simulator advances virtual time. It does not sleep for each service duration.

It can simulate thousands of seconds of modeled system behavior without waiting thousands of real seconds.

### **15.4 Bounded asynchronous queue using .NET Channels**

The analytical model explains queue behavior. The following implementation demonstrates an actual bounded queue mechanism.

```csharp

using System;
using System.Diagnostics;
using System.Threading;
using System.Threading.Channels;
using System.Threading.Tasks;

var channel = Channel.CreateBounded<Job>(
    new BoundedChannelOptions(100)
    {
        FullMode = BoundedChannelFullMode.Wait,
        SingleWriter = true,
        SingleReader = false
    });

long admitted = 0;
long rejected = 0;
long completed = 0;
long expired = 0;

var workers = new Task[4];

for (int i = 0; i < workers.Length; i++)
{
    workers[i] = Task.Run(async () =>
    {
        await foreach (
            Job job in channel.Reader.ReadAllAsync())
        {
            double elapsed = Stopwatch
                .GetElapsedTime(job.Arrival)
                .TotalMilliseconds;

            if (elapsed >= 300)
            {
                Interlocked.Increment(ref expired);
                continue;
            }

            // Synthetic asynchronous service.
            await Task.Delay(10);

            Interlocked.Increment(ref completed);
        }
    });
}

var clock = Stopwatch.StartNew();

for (int i = 0; i < 2000; i++)
{
    var job = new Job(
        i,
        Stopwatch.GetTimestamp());

    if (channel.Writer.TryWrite(job))
        admitted++;
    else
        rejected++;

    await Task.Delay(1);
}

channel.Writer.Complete();

await Task.WhenAll(workers);

Console.WriteLine($"Admitted: {admitted}");
Console.WriteLine($"Rejected: {rejected}");
Console.WriteLine($"Completed: {completed}");
Console.WriteLine($"Expired: {expired}");

Console.WriteLine(
    $"Elapsed: {clock.Elapsed.TotalSeconds:F3}s");

if (admitted != completed + expired)
    throw new InvalidOperationException(
        "Accounting invariant violated.");

record Job(int Id, long Arrival);

```

Important implementation details:

- `TryWrite` performs immediate admission or rejection when the bounded channel is full.
- Four consumers provide bounded execution concurrency.
- Expired jobs are discarded before service begins.
- The 300 ms check is an admission-to-service deadline check, not a complete end-to-end cancellation guarantee.
- `Task.Delay(1)` is not a precise open-loop workload generator.

This example is an in-memory synthetic workload. It is not a durable financial transaction processor.

**Execution limitation:** I checked the execution environment, and the .NET SDK is unavailable. These C# implementations have not been compiled or executed here.

## **16. Complete enterprise banking queueing and capacity case study**

### **16.1 Consolidated banking workload**

Continue the illustrative banking baseline established in Lessons 014–018.

| Workload            | Traffic share | Arrival rate | Mean response |
| ------------------- | ------------- | ------------ | ------------- |
| Balance inquiry     | 70%           | 1,400 RPS    | 20 ms         |
| Fund transfer       | 20%           | 400 RPS      | 100 ms        |
| Statement retrieval | 10%           | 200 RPS      | 200 ms        |
| Total               | 100%          | 2,000 RPS    | 54 ms         |

Weighted mean response:

\\[ W=0.7(20)+0.2(100)+0.1(200) \\]

\\[ \boxed{W=54\text{ ms}} \\]

Resource assumptions:

| Resource             | Baseline demand | Capacity         |
| -------------------- | --------------- | ---------------- |
| Application CPU      | 8.4 cores       | 24 cores         |
| Database CPU         | 5.8 cores       | 16 cores         |
| Database connections | 43.2            | 180              |
| Storage              | 6,400 IOPS      | 12,000 IOPS      |
| Transaction log      | 3.125 MiB/s     | 20 MiB/s         |
| Messaging            | 800 messages/s  | 2,000 messages/s |

These are planning assumptions, not production measurements.

### **16.2 Banking queueing architecture**

Each resource has its own arrival rate, service demand, capacity, queue discipline and waiting-time distribution.

The diagram is a queueing abstraction rather than a complete transaction protocol. Durable payment intent, funds reservation, idempotency and reconciliation remain necessary.

### **16.3 Customer-facing API occupancy**

Apply Little's Law separately to each workload.

Balance inquiries:

\\[ L_b=1400(0.02)=28 \\]

Transfers:

\\[ L_t=400(0.1)=40 \\]

Statements:

\\[ L_s=200(0.2)=40 \\]

Total:

\\[ \boxed{L=28+40+40=108} \\]

Mean customer-facing requests in flight

# **108 requests**

28

40

40

**Balance inquiries**70% of traffic

25.9% of occupancy

**Transfers**20% of traffic

37.0% of occupancy

**Statements**10% of traffic

37.0% of occupancy

Statement retrieval generates only 10% of arrivals but accounts for approximately 37% of mean request occupancy.

Traffic share and resource occupancy share are not interchangeable.

### **16.4 Application CPU queue**

The mean application CPU demand per API request is:

\\[ D\_{\text{app}}=\frac{8.4}{2000} \\]

\\[ =0.0042\text{ s}=4.2\text{ ms} \\]

With 24 cores:

\\[ \rho\_{\text{app}} = \frac{2000(0.0042)}{24} \\]

\\[ \boxed{\rho\_{\text{app}}=35\\%} \\]

The theoretical CPU-demand throughput bound is:

\\[ X\_{\max,\text{app}} = \frac{24}{0.0042} \\]

\\[ \boxed{X\_{\max,\text{app}}\approx5714\text{ RPS}} \\]

If we temporarily model each API request as one exponential CPU service visit to a shared 24-server pool, Erlang C predicts a waiting probability of approximately:

\\[ 0.0008492\\% \\]

This is an idealized model. Real CPU execution includes repeated scheduling visits, heterogeneous tasks, interrupts, cache effects and operating-system time sharing.

### **16.5 Database CPU queue**

Mean database CPU demand per API request:

\\[ D\_{\text{db}}=\frac{5.8}{2000} \\]

\\[ =2.9\text{ ms} \\]

Utilization:

\\[ \rho\_{\text{db}} = \frac{2000(0.0029)}{16} \\]

\\[ \boxed{\rho\_{\text{db}}=36.25\\%} \\]

The theoretical CPU-demand capacity bound:

\\[ X\_{\max,\text{db}} = \frac{16}{0.0029} \\]

\\[ \boxed{X\_{\max,\text{db}}\approx5517\text{ RPS}} \\]

Database CPU is not necessarily the limiting resource. Lock queues and storage queues may saturate before total database CPU.

### **16.6 Database connection-pool occupancy**

Baseline average occupancy:

\\[ L\_{\text{conn}}=43.2 \\]

Pool capacity:

\\[ c=180 \\]

Average utilization:

\\[ \rho=\frac{43.2}{180}=24\\% \\]

Introduce the illustrative assumption of one connection acquisition per API request.

Then:

\\[ E[S\_{\text{conn}}]=\frac{43.2}{2000} \\]

\\[ \boxed{E[S\_{\text{conn}}]=21.6\text{ ms}} \\]

The aggregate connection-pool model appears to have substantial headroom.

However, suppose there are six application instances, each with 30 connections.

If one instance receives 1,200 RPS:

\\[ a=1200(0.0216)=25.92 \\]

\\[ \rho=\frac{25.92}{30}=86.4\\% \\]

The local pool can approach saturation while aggregate pool utilization remains low.

This demonstrates the danger of aggregating capacity across resources that cannot freely share their queues.

### **16.7 Hot-account exclusive lock queue**

Retain the hot-account workload from Lesson 018:

\\[ \lambda\_{\text{hot}}=8\text{ TPS} \\]

Normal lock holding time:

\\[ S=40\text{ ms} \\]

Normal utilization:

\\[ \rho=8(0.04)=0.32 \\]

M/D/1 mean waiting:

\\[ W_q= \frac{8(0.04)^2}{2(1-0.32)} \\]

\\[ \boxed{W_q=9.412\text{ ms}} \\]

Now introduce a 1% probability of a two-second lock hold.

\\[ E[S]=0.0596\text{ s} \\]

\\[ E[S^2]=0.041584\text{ s}^2 \\]

\\[ \rho=8(0.0596)=47.68\\% \\]

Using Pollaczek–Khinchine:

\\[ W_q= \frac{8(0.041584)}{2(1-0.4768)} \\]

\\[ \boxed{W_q=317.920\text{ ms}} \\]

Mean total residence:

\\[ W=317.920+59.6 \\]

\\[ \boxed{W=377.520\text{ ms}} \\]

The account queue is stable but its mean latency already exceeds a 300 ms customer-facing objective.

### **16.8 Executed hot-account simulation**

I executed eight independent replications for each hot-account scenario, retaining 100,000 arrival observations per replication after a 10,000-arrival warm-up.

### **Hot-account queue: actual simulation results**

Normal mean waiting

# **9.454 ms**

Rare long-hold mean waiting

# **316.788 ms**

Normal simulated p99

# **120.546 ms**

Rare long-hold simulated p99

# **3,333.466 ms**

Mean response

p99 response

0 ms900 ms1.8K ms2.7K ms3.6K msNormalRare long holds

| Metric                   | Normal     | Rare long holds |
| ------------------------ | ---------- | --------------- |
| Theoretical mean wait    | 9.412 ms   | 317.920 ms      |
| Simulated mean wait      | 9.454 ms   | 316.788 ms      |
| Simulated mean response  | 49.454 ms  | 376.388 ms      |
| Mean of replication p99s | 120.546 ms | 3,333.466 ms    |

The rare-long-hold model increases simulated mean waiting by approximately 33.5 times.

The architectural response should focus on reducing lock holding time and its variability, not simply increasing application instances.

### **16.9 External payment provider concurrency**

Assume the provider receives:

\\[ \lambda=400\text{ requests/s} \\]

Mean provider holding time:

\\[ E[S]=100\text{ ms} \\]

Offered service occupancy:

\\[ a=400(0.1)=40 \\]

Compare provider concurrency allocations:

| Concurrency slots | Utilization | Erlang C waiting probability | Mean queue wait |
| ----------------- | ----------- | ---------------------------- | --------------- |
| 45                | 88.89%      | 34.07%                       | 6.814 ms        |
| 48                | 83.33%      | 15.60%                       | 1.950 ms        |
| 50                | 80.00%      | 8.70%                        | 0.870 ms        |
| 60                | 66.67%      | 0.204%                       | 0.010 ms        |

These results assume independent exponential provider holding times and a shared waiting queue.

A provider may impose additional RPS quotas independently of concurrency limits.

### **16.10 Interactive banking provider capacity planner**

### **Payment provider queue with retry amplification**

Original transfers/s

400

Mean provider holding time

100 ms

Provider concurrency limit

50

Retryable failure probability

5%

Provider attempts/s

# **421.00**

Offered occupancy

# **42.10**

Traffic intensity

# **84.20%**

Modeled attempt success within 3 attempts

## **99.987%**

Mean provider queue wait

# **2.139 ms**

p99 provider queue wait

# **35.787 ms**

Three total attempts, fixed independent failure probability, and a Poisson approximation for aggregate attempts. Real retry traffic can be correlated and more bursty.

At a 30% retryable failure probability:

\\[ E[A]=1+0.3+0.3^2=1.39 \\]

\\[ \lambda\_{\text{attempt}}=400(1.39)=556 \\]

A 50-slot provider pool with 100 ms mean holding time has capacity:

\\[ 50/0.1=500\text{ attempts/s} \\]

Therefore:

\\[ \rho=\frac{556}{500}=111.2\\% \\]

The retry policy destabilizes the infinite-buffer queue.

### **16.11 Storage I/O queue**

Baseline:

\\[ \lambda\_{\text{I/O}}=6400\text{ IOPS} \\]

Capacity:

\\[ 12000\text{ IOPS} \\]

Traffic intensity under a linear capacity approximation:

\\[ \rho=\frac{6400}{12000}=53.33\\% \\]

At a mean I/O latency of 2 ms:

\\[ L\_{\text{I/O}}=12.8 \\]

If I/O latency increases to 20 ms at unchanged throughput:

\\[ L\_{\text{I/O}}=128 \\]

Outstanding I/O occupancy increases tenfold.

This can propagate into database worker occupancy, connection holding time and customer-facing request concurrency.

### **16.12 Transaction-log flush queue**

Assume 400 committed transfers per second and an average of 8 KiB of transaction-log data per transfer.

\\[ 400(8192)=3,276,800\text{ bytes/s} \\]

\\[ \boxed{3.125\text{ MiB/s}} \\]

At 20 MiB/s log bandwidth:

\\[ U\_{\text{bandwidth}}=15.625\\% \\]

But log bandwidth is not the same as durable commit capacity.

Suppose one serialized log flush requires 4 ms and each flush commits one transaction.

\\[ \mu\_{\text{flush}}=\frac1{0.004}=250 \\]

At 400 TPS, the serialized one-transaction-per-flush model is overloaded.

With an average group size of four:

\\[ \text{Idealized commit capacity} = 250(4)=1000\text{ TPS} \\]

Group commit can increase throughput substantially, but batching introduces additional waiting and changes the arrival/service model.

A real database log subsystem should be investigated using flush frequency, flush duration, bytes per flush, commit group size and log-related waits.

### **16.13 Messaging consumer backlog**

Assume:

\\[ \lambda\_{\text{message}}=800\text{ messages/s} \\]

Eight consumers each process an average of 250 messages per second:

\\[ c\mu=8(250)=2000 \\]

Utilization:

\\[ \rho=\frac{800}{2000}=40\\% \\]

During a burst, producers emit 3,000 messages per second for 30 seconds.

Backlog accumulation:

\\[ Q=(3000-2000)(30) \\]

\\[ \boxed{Q=30000\text{ messages}} \\]

After traffic returns to 800 messages per second:

\\[ T\_{\text{drain}} = \frac{30000}{2000-800} \\]

\\[ \boxed{T\_{\text{drain}}=25\text{ seconds}} \\]

The burst ends after 30 seconds, but the queue requires another 25 seconds to recover.

### **16.14 End-to-end banking capacity planning**

For the established resource assumptions, calculate the maximum workload multiplier supported by each resource.

| Resource                  | Baseline utilization | Theoretical workload multiplier |
| ------------------------- | -------------------- | ------------------------------- |
| Application CPU           | 35%                  | 2.857×                          |
| Database CPU              | 36.25%               | 2.759×                          |
| Connections               | 24%                  | 4.167×                          |
| Storage IOPS              | 53.33%               | 1.875×                          |
| Transaction-log bandwidth | 15.625%              | 6.400×                          |
| Messaging                 | 40%                  | 2.500×                          |

Under proportional demand scaling:

\\[ X\_{\max}=2000(1.875) \\]

\\[ \boxed{X\_{\max}=3750\text{ API RPS}} \\]

Storage IOPS is the first aggregate resource to reach its modeled capacity.

This is not a guaranteed sustainable production throughput. Hot-account locks, log flush latency and external provider limits can introduce earlier bottlenecks.

### **16.15 Interactive banking capacity and headroom planner**

### **Enterprise banking resource capacity model**

Workload multiplier

1.00×

Planning utilization ceiling

70%

Offered API workload

# **2,000 RPS**

Offered transfer workload

# **400 TPS**

Application CPU

35.0%

Database CPU

36.3%

Connections

24.0%

Storage IOPS

53.3%

Log bandwidth

15.6%

Messaging

40.0%

Aggregate theoretical capacity bound

# **3,750 RPS**

Capacity at planning ceiling

# **2,625 RPS**

Linear resource-demand assumptions. The planning ceiling is configurable, not a universal utilization recommendation.

At a 70% planning ceiling:

\\[ X\_{\text{planning}}=3750(0.7) \\]

\\[ \boxed{X\_{\text{planning}}=2625\text{ RPS}} \\]

At the fixed 20% transfer mix:

\\[ 2625(0.2)=525\text{ offered transfer TPS} \\]

The external provider would require separate capacity validation before this traffic level could be considered sustainable.

### **16.16 Deriving capacity from a latency SLO**

For an M/M/1 resource:

\\[ P(R>t)=e^{-(\mu-\lambda)t} \\]

Require:

\\[ P(R>t)\leq\epsilon \\]

Taking logarithms:

\\[ -(\mu-\lambda)t\leq\ln\epsilon \\]

Therefore:

\\[ \boxed{ \mu\geq\lambda+\frac{-\ln\epsilon}{t} } \\]

For a resource receiving 80 RPS with a p99 target of 100 ms:

\\[ \mu\geq80+\frac{4.60517}{0.1} \\]

\\[ \boxed{\mu\geq126.052\text{ RPS}} \\]

Required mean service time:

\\[ E[S]\leq\frac1{126.052} \\]

\\[ \boxed{E[S]\leq7.933\text{ ms}} \\]

Alternatively, if service capacity is fixed at 100 RPS:

\\[ \lambda\_{\max,\text{SLO}} = 100-\frac{4.60517}{0.1} \\]

\\[ \boxed{\lambda\_{\max,\text{SLO}}=53.948\text{ RPS}} \\]

The latency-constrained capacity is considerably lower than the raw service capacity.

### **16.17 Interactive latency-constrained capacity calculator**

### **Capacity planning from a latency objective**

Service capacity

100 RPS

Response-time objective

100 ms

p95p99p99.9

Required spare service capacity

# **46.05 RPS**

SLO-constrained arrival rate

# **53.95 RPS**

Usable capacity: 53.9%Headroom: 46.1%

Exact for stationary FCFS M/M/1 response times. General service distributions and distributed paths require different models.

### **16.18 Fan-out queueing amplification**

Suppose a banking aggregator calls five independent M/M/1 resources.

Each has:

\\[ \lambda=80,\quad\mu=100 \\]

The individual response-time CDF is:

\\[ F(t)=1-e^{-20t} \\]

The maximum response time has CDF:

\\[ F\_{\max}(t)=(1-e^{-20t})^5 \\]

The p99 is:

\\[ Q\_{\max}(0.99) = -\frac{\ln(1-0.99^{1/5})}{20} \\]

\\[ \boxed{Q\_{\max}(0.99)\approx310.53\text{ ms}} \\]

The single-resource p99 is only:

\\[ 230.26\text{ ms} \\]

A five-way fan-out can therefore violate a 300 ms objective before gateway and orchestration overheads are included.

### **16.19 Banking engineering decisions**

| Observed problem             | Queueing interpretation                    | Architectural response                        |
| ---------------------------- | ------------------------------------------ | --------------------------------------------- |
| Hot-account latency          | High service-time second moment            | Shorter transactions and contention reduction |
| Provider overload            | Attempt arrival rate exceeds capacity      | Retry budget and concurrency control          |
| Uneven application instances | Fragmented resource pools                  | Load balancing and per-instance limits        |
| Slow statements              | Workload mixture and head-of-line blocking | Separate reporting execution resources        |
| Log flush bottleneck         | Serialized service center                  | Group commit and log-path investigation       |
| Message backlog              | Temporary arrival/service imbalance        | Consumer scaling and controlled recovery      |
| High distributed p99         | Queueing plus fan-out amplification        | Reduce dependencies and protect tail budgets  |

## **17. Practical laboratories and executed Python simulations**

### **17.1 Discrete-event simulation methodology**

A discrete-event simulation advances the simulated clock directly between meaningful events.

Unlike a real-time load test, it does not need to wait for the modeled service duration.

For this lesson, I executed eight configurations with eight independent replications per configuration.

Each replication used:

| Parameter                       | Value     |
| ------------------------------- | --------- |
| Warm-up arrivals                | 10,000    |
| Recorded offered arrivals       | 100,000   |
| Replications                    | 8         |
| Random seeds                    | 1900–1907 |
| Total configurations            | 8         |
| Total recorded offered arrivals | 6,400,000 |
| Total warm-up arrivals          | 640,000   |

The experiments use Python's standard-library random generator, heap-based FCFS scheduling and nearest-rank empirical p99.

### **17.2 Complete reproducible Python simulator**

```python

import random
import math
import statistics
import heapq

N = 100_000
WARMUP = 10_000
REPLICATIONS = 8


def simulate(
    seed,
    arrival_rate,
    service_rate,
    servers=1,
    kind="M",
    capacity=None
):
    rng = random.Random(seed)

    arrival = 0.0

    available = [0.0] * servers
    heapq.heapify(available)

    departures = []

    waits = []
    responses = []

    blocked = 0

    for i in range(N + WARMUP):

        arrival += rng.expovariate(
            arrival_rate
        )

        while departures and departures[0] <= arrival:
            heapq.heappop(departures)

        if (
            capacity is not None
            and len(departures) >= capacity
        ):
            if i >= WARMUP:
                blocked += 1
            continue

        if kind == "M":
            service = rng.expovariate(
                service_rate
            )

        elif kind == "D":
            service = 1 / service_rate

        else:
            # Banking hot-account mixture.
            service = (
                2.0
                if rng.random() < .01
                else .04
            )

        free_at = heapq.heappop(available)

        start = max(arrival, free_at)
        departure = start + service

        heapq.heappush(
            available, departure
        )

        heapq.heappush(
            departures, departure
        )

        if i >= WARMUP:
            waits.append(start - arrival)

            responses.append(
                departure - arrival
            )

    responses.sort()

    p99 = responses[
        math.ceil(.99 * len(responses)) - 1
    ]

    return (
        statistics.mean(waits),
        statistics.mean(responses),
        p99,
        blocked / N
    )


def summarize(values):
    mean = statistics.mean(values)

    # Student-t critical value:
    # 95% confidence, 7 degrees of freedom.
    half_width = (
        2.365
        * statistics.stdev(values)
        / math.sqrt(REPLICATIONS)
    )

    return mean, half_width


experiments = [
    ("MM1-50", (50, 100)),
    ("MM1-80", (80, 100)),
    ("MM1-95", (95, 100)),
    ("MD1-80", (80, 100, 1, "D")),
    ("MM4", (320, 100, 4)),
    ("MM1K", (120, 100, 1, "M", 10)),
    ("hot-normal", (8, 25, 1, "D")),
    ("hot-rare", (8, 25, 1, "G"))
]


for name, params in experiments:

    rows = [
        simulate(1900 + j, *params)
        for j in range(REPLICATIONS)
    ]

    print(name)

    for metric, values in zip(
        ["wait", "response", "p99", "blocked"],
        zip(*rows)
    ):
        mean, half_width = summarize(values)

        print(
            metric,
            f"{mean:.6f}",
            "+/-",
            f"{half_width:.6f}"
        )

```

This reproduces the executed experiment logic. All reported durations in the raw output are seconds.

### **17.3 Laboratory A — M/M/1 utilization comparison**

Actual simulation results:

| Utilization | Theoretical mean response | Simulated mean response | Approx. 95% CI half-width |
| ----------- | ------------------------- | ----------------------- | ------------------------- |
| 50%         | 20 ms                     | 20.059 ms               | 0.103 ms                  |
| 80%         | 50 ms                     | 50.091 ms               | 0.550 ms                  |
| 95%         | 200 ms                    | 199.195 ms              | 14.607 ms                 |

Analytical mean

Simulated mean

0 ms55 ms110 ms165 ms220 ms50%80%95%

The analytical predictions agree closely with the simulated mean response times.

However, simulation uncertainty increases substantially near saturation.

### **17.4 Laboratory B — Tail latency near saturation**

| Utilization | Theoretical p99 | Simulated p99 | Approx. 95% CI half-width |
| ----------- | --------------- | ------------- | ------------------------- |
| 50%         | 92.103 ms       | 92.443 ms     | 1.145 ms                  |
| 80%         | 230.259 ms      | 233.863 ms    | 8.607 ms                  |
| 95%         | 921.034 ms      | 888.998 ms    | 182.842 ms                |

Analytical

Simulated

Error bars: approximate 95% intervals across replications.

The large interval at 95% utilization demonstrates that 100,000 observations do not necessarily provide a highly precise tail estimate.

Queue observations are serially dependent. Long congestion episodes can affect thousands of consecutive requests.

### **17.5 Laboratory C — Deterministic versus exponential service**

Both configurations use:

\\[ \lambda=80,\quad E[S]=10\text{ ms} \\]

Actual results:

| Metric                   | M/M/1      | M/D/1      |
| ------------------------ | ---------- | ---------- |
| Theoretical mean waiting | 40 ms      | 20 ms      |
| Simulated mean waiting   | 40.091 ms  | 19.945 ms  |
| Simulated mean response  | 50.091 ms  | 29.945 ms  |
| Simulated p99            | 233.863 ms | 113.280 ms |

Exponential service

Deterministic service

0 ms65 ms130 ms195 ms260 msMean waitingMean responsep99

The deterministic service model reduces simulated p99 by approximately 51.6%.

The arrival rate, mean service time and utilization remain unchanged.

### **17.6 Laboratory D — Resource pooling**

Compare four independent M/M/1 queues at 80 RPS each with a shared M/M/4 queue receiving 320 RPS.

Both architectures have the same total service capacity.

| Metric                    | Separate queues | Shared queue |
| ------------------------- | --------------- | ------------ |
| Total arrival rate        | 320 RPS         | 320 RPS      |
| Total service capacity    | 400 RPS         | 400 RPS      |
| Utilization               | 80%             | 80%          |
| Theoretical mean response | 50 ms           | 17.455 ms    |
| Simulated mean response   | 50.091 ms       | 17.475 ms    |
| Simulated p99             | 233.863 ms      | 69.132 ms    |

The separate-queue simulation result uses the representative single-queue model; four physical independent queues were not separately deployed.

The shared-queue simulation reduces mean response by approximately 65.1%.

### **17.7 Laboratory E — Finite-capacity overload**

Configuration:

\\[ \lambda=120,\quad\mu=100,\quad K=10 \\]

Actual simulation:

| Metric                           | Result                   |
| -------------------------------- | ------------------------ |
| Theoretical blocking             | 19.2586%                 |
| Simulated blocking               | 19.0815%                 |
| Approx. 95% CI half-width        | 0.1817 percentage points |
| Simulated admitted mean wait     | 59.015 ms                |
| Simulated admitted mean response | 69.004 ms                |
| Simulated admitted p99           | 166.378 ms               |

Projected effective throughput using the simulated blocking fraction:

\\[ 120(1-0.190815) \\]

\\[ \boxed{97.1022\text{ RPS}} \\]

The system is offered 120 RPS despite having only 100 RPS service capacity.

Finite admission prevents unlimited queue growth.

### **17.8 Laboratory F — Hot-account contention**

The hot-account experiments were presented in Section 16.8.

Their statistical intervals are:

| Metric               | Normal lock holds  | Rare long holds        |
| -------------------- | ------------------ | ---------------------- |
| Mean waiting         | 9.454 ± 0.086 ms   | 316.788 ± 12.649 ms    |
| Mean response        | 49.454 ± 0.086 ms  | 376.388 ± 13.174 ms    |
| Mean replication p99 | 120.546 ± 0.768 ms | 3,333.466 ± 125.185 ms |

These are synthetic queueing results, not measurements from SQL Server, PostgreSQL or a deployed banking platform.

### **17.9 Laboratory G — Exact sample-path Little's Law verification**

The following standalone implementation verifies Little's Law over a finite observation window containing complete job lifetimes.

```python

import math

arrivals = [0.0, 0.001, 0.002, 0.040]
services = [0.010] * 4

departure = 0.0

events = []
responses = []

for arrival, service in zip(
    arrivals, services
):
    start = max(arrival, departure)
    departure = start + service

    events.append((arrival, 1))
    events.append((departure, -1))

    responses.append(
        departure - arrival
    )

events.sort()

occupancy = 0
area = 0.0
previous = 0.0

for time, change in events:
    area += occupancy * (time - previous)

    occupancy += change
    previous = time

duration = previous

L = area / duration
X = len(responses) / duration
W = sum(responses) / len(responses)

print("Occupancy:", L)
print("Throughput:", X)
print("Mean response:", W)
print("X * W:", X * W)

assert math.isclose(
    L, X * W, rel_tol=1e-12
)

```

Expected analytical output:

```plaintext
Occupancy: 1.34
Throughput: 80.0
Mean response: 0.01675
X * W: 1.34
```

This supplementary verification example is supplied for local execution; it was not part of the eight executed simulation configurations.

### **17.10 Laboratory H — Closed-network mean value analysis**

```python

def mean_value_analysis(
    population,
    think_time,
    demands
):
    occupancy = [0.0] * len(demands)

    results = []

    for n in range(1, population + 1):

        residence = [
            demand * (1 + queue)
            for demand, queue in zip(
                demands, occupancy
            )
        ]

        response = sum(residence)

        throughput = n / (
            think_time + response
        )

        occupancy = [
            throughput * value
            for value in residence
        ]

        results.append({
            "users": n,
            "throughput": throughput,
            "response_ms": response * 1000,
            "occupancy": occupancy.copy()
        })

    return results


results = mean_value_analysis(
    population=2000,
    think_time=0.5,
    demands=[0.001, 0.002, 0.004]
)

for n in [10, 50, 100, 200, 500, 1000, 2000]:
    print(results[n - 1])

```

The theoretical bottleneck capacity is:

\\[ X\_{\max}=\frac1{0.004}=250\text{ RPS} \\]

As the closed population increases, throughput approaches this bound while response time increases.

This is an additional analytical laboratory for local execution, not a newly measured experiment.

## **18. Software testing, statistical validation and result analysis**

### **18.1 Confidence interval derivation**

Let \\(Y_j\\) represent a statistic calculated from independent simulation replication \\(j\\).

For \\(r\\) replications:

\\[ \bar Y=\frac1r\sum\_{j=1}^rY_j \\]

Sample variance:

\\[ s_Y^2= \frac1{r-1} \sum\_{j=1}^r(Y_j-\bar Y)^2 \\]

Estimated standard error:

\\[ SE=\frac{s_Y}{\sqrt r} \\]

Approximate confidence interval:

\\[ \boxed{ \bar Y\pm t\_{1-\alpha/2,r-1} \frac{s_Y}{\sqrt r} } \\]

For eight replications and a 95% confidence level:

\\[ t\_{0.975,7}\approx2.365 \\]

This is the method used in the executed experiments.

The intervals for p99 describe uncertainty across replication-level p99 estimates. They are not exact nonparametric confidence intervals for a pooled population quantile.

### **18.2 Why independent replications matter**

Individual queue response times are not IID.

If a queue contains a large backlog, many successive arrivals experience related waiting times.

Consequently, the naive standard error:

\\[ \frac{s}{\sqrt n} \\]

computed from all individual observations can substantially underestimate uncertainty.

Independent simulation replications reduce this problem by treating entire replication statistics as the observations.

### **18.3 Warm-up bias**

A simulation initialized with an empty queue starts in an unusually favorable state.

At high utilization, the queue may take a long time to approach its stationary distribution.

A fixed warm-up period is a practical starting point, not proof of convergence.

More rigorous approaches include Welch's graphical method, batch means, regenerative simulation and sensitivity analysis across warm-up lengths.

### **18.4 Mathematical and implementation invariants**

| Invariant                 | Requirement                                         |
| ------------------------- | --------------------------------------------------- |
| Nonnegative waiting       | \\(W\_{q,i}\geq0\\)                                 |
| Response decomposition    | \\(R_i=W\_{q,i}+S_i\\)                              |
| Service ordering          | Departure cannot precede service start              |
| Finite capacity           | \\(N(t)\leq K\\)                                    |
| Flow conservation         | Admitted = departed + population change             |
| Probability normalization | \\(\sum_n\pi_n=1\\)                                 |
| Little's Law              | Consistent occupancy, throughput and residence time |
| Resource occupancy        | Busy servers cannot exceed configured servers       |
| Blocking accounting       | Offered = admitted + rejected                       |
| Financial correctness     | No duplicate committed transfer effects             |

### **18.5 Standalone analytical test suite**

```python

import math
import unittest


def mm1(lam, mu):
    if lam < 0 or mu <= 0 or lam >= mu:
        raise ValueError("Invalid or unstable queue")

    rho = lam / mu

    return {
        "rho": rho,
        "L": rho / (1 - rho),
        "W": 1 / (mu - lam),
        "Wq": rho / (mu - lam)
    }


def erlang_b(c, a):
    b = 1.0

    for n in range(1, c + 1):
        b = a * b / (n + a * b)

    return b


def erlang_c(c, a):
    if a >= c:
        raise ValueError("Unstable queue")

    b = erlang_b(c, a)
    rho = a / c

    return b / (1 - rho + rho * b)


class QueueTests(unittest.TestCase):

    def test_mm1_mean_response(self):
        self.assertAlmostEqual(
            mm1(80, 100)["W"], .05
        )

    def test_little_law(self):
        q = mm1(80, 100)

        self.assertAlmostEqual(
            q["L"], 80 * q["W"]
        )

    def test_wait_decomposition(self):
        q = mm1(80, 100)

        self.assertAlmostEqual(
            q["W"], q["Wq"] + .01
        )

    def test_unstable_queue(self):
        with self.assertRaises(ValueError):
            mm1(100, 100)

    def test_zero_load(self):
        q = mm1(0, 100)

        self.assertEqual(q["L"], 0)
        self.assertEqual(q["Wq"], 0)

    def test_erlang_c_single_server(self):
        self.assertAlmostEqual(
            erlang_c(1, .8), .8
        )

    def test_erlang_b_single_server(self):
        self.assertAlmostEqual(
            erlang_b(1, 2), 2 / 3
        )

    def test_erlang_c_reference(self):
        self.assertAlmostEqual(
            erlang_c(4, 3.2),
            .5964324717874046
        )

    def test_pool_scaling(self):
        self.assertLess(
            erlang_c(5, 3.2),
            erlang_c(4, 3.2)
        )

    def test_finite_probability(self):
        rho = 1.2
        K = 10

        p = [
            (1-rho)*rho**n
            / (1-rho**(K+1))
            for n in range(K+1)
        ]

        self.assertTrue(
            math.isclose(sum(p), 1)
        )


if __name__ == "__main__":
    unittest.main()

```

Run locally:

```bash
python -m unittest -v test_queue_models.py
```

This supplementary ten-test suite has not been executed in the current environment.

### **18.6 Experiment execution and limitations**

| Component                                         | Execution status       |
| ------------------------------------------------- | ---------------------- |
| M/M/1 simulations at three utilization levels     | Executed               |
| M/D/1 simulation                                  | Executed               |
| M/M/4 simulation                                  | Executed               |
| M/M/1/K overload simulation                       | Executed               |
| Two hot-account contention simulations            | Executed               |
| Independent-replication confidence calculations   | Executed               |
| Supplementary Little's Law and MVA programs       | Provided, not executed |
| C#/.NET programs                                  | Provided, not compiled |
| Actual database and payment provider benchmarking | Not performed          |

The eight executed configurations provide evidence for the modeled queueing mechanisms. They do not validate all production architecture assumptions.

## **19. Engineering best practices, anti-patterns and model selection**

### **19.1 Queueing model selection guide**

| Engineering problem                    | Starting model                    |
| -------------------------------------- | --------------------------------- |
| Single serialized resource             | M/M/1                             |
| Constant-duration exclusive lock       | M/D/1                             |
| Variable-duration exclusive lock       | M/G/1                             |
| Bursty arrivals and variable service   | G/G/1 approximation               |
| Shared worker or connection pool       | M/M/c                             |
| Bounded single-server admission queue  | M/M/1/K                           |
| Immediate admission or rejection       | Erlang B                          |
| Priority-based execution               | Priority M/G/1                    |
| Fixed virtual-user population          | Closed queueing network           |
| Sequential Markovian service centers   | Jackson network                   |
| Correlated fan-out and complex retries | Discrete-event simulation         |
| Actual production capacity             | Measurement and calibrated models |

The simplest model that captures the relevant bottleneck is usually the best starting point.

### **19.2 Common queueing anti-patterns**

| Anti-pattern                                      | Consequence                              | Better approach                          |
| ------------------------------------------------- | ---------------------------------------- | ---------------------------------------- |
| Designing for 100% sustained utilization          | Nonlinear latency growth                 | SLO-derived headroom                     |
| Unlimited queues                                  | Excessive waiting and memory consumption | Bounded admission                        |
| Increasing connection pools blindly               | Downstream saturation                    | End-to-end resource analysis             |
| Ignoring service variance                         | Underestimated waiting                   | Measure second moments and distributions |
| Treating all requests equally                     | Workload interference                    | Isolation and scheduling                 |
| Using aggregate utilization only                  | Hidden local saturation                  | Per-instance and per-partition metrics   |
| Using p99 in Little's Law                         | Invalid occupancy estimate               | Mean residence time                      |
| Counting retries as successful throughput         | Inflated goodput                         | Business-operation accounting            |
| Assuming all arrivals are Poisson                 | Underestimated burstiness                | Measure inter-arrival variability        |
| Ignoring warm-up bias                             | Optimistic simulation results            | Replications and convergence analysis    |
| Using theoretical capacity as production capacity | Missed contention and overhead           | Controlled load testing                  |

### **19.3 Queueing diagnosis methodology**

Customer latency increasesIdentify affected requestpopulationMeasure arrival andcompletion ratesMeasure queue occupancySeparate waiting and servicetimeWhich mechanismdominates?High utilizationHigh service variabilityBursty arrivalsLocal resource contentionCapacity and admissionanalysisReduce long service eventsBackpressure and burstcontrolIsolation and resourceredistributionValidate latency and goodput

### **19.4 Production metrics for every important queue**

| Metric                         | Engineering purpose                |
| ------------------------------ | ---------------------------------- |
| Offered arrival rate           | Detect incoming demand             |
| Admitted arrival rate          | Understand admission decisions     |
| Completion throughput          | Measure actual processing          |
| Business goodput               | Measure useful successful outcomes |
| Current queue depth            | Observe instantaneous backlog      |
| Time-weighted mean queue depth | Apply Little's Law                 |
| Oldest waiting job age         | Detect starvation                  |
| Waiting-time histogram         | Identify queue latency             |
| Service-time histogram         | Identify service variability       |
| Rejection count                | Measure overload protection        |
| Expiration count               | Identify useless queued work       |
| Resource holding time          | Estimate occupancy demand          |
| Busy resource count            | Measure utilization                |
| Retry attempt rate             | Detect workload amplification      |
| Backlog drainage rate          | Estimate recovery time             |

Queue depth alone is insufficient.

A queue of 1,000 messages processed at 100,000 messages per second is fundamentally different from a queue of 1,000 messages processed at ten messages per second.

### **19.5 Banking queueing engineering principles**

The architecture should preserve financial correctness while controlling queueing delay.

For interactive operations, prioritize bounded waiting, predictable service demand and deadline-aware admission.

For durable asynchronous operations, prioritize message age, backlog recovery, delivery semantics and reconciliation.

For hot accounts, prioritize transaction duration, lock granularity and contention reduction.

For external providers, prioritize attempt budgets, concurrency limits, idempotency and uncertain-outcome resolution.

For storage and database resources, measure actual service demand rather than relying solely on vendor-advertised capacity.

## **20. Summary, mathematical reference and next lesson**

### **20.1 Complete mathematical reference sheet**

| Concept                         | Formula                                                          |
| ------------------------------- | ---------------------------------------------------------------- |
| Mean arrival rate               | \\(\lambda=1/E[A]\\)                                             |
| Mean service rate               | \\(\mu=1/E[S]\\)                                                 |
| Poisson probability             | \\(e^{-\lambda t}(\lambda t)^k/k!\\)                             |
| Exponential survival            | \\(e^{-\mu t}\\)                                                 |
| Traffic intensity               | \\(\rho=\lambda/(c\mu)\\)                                        |
| Little's Law                    | \\(L=\lambda W\\)                                                |
| Queue Little's Law              | \\(L_q=\lambda W_q\\)                                            |
| Service occupancy               | \\(L_s=\lambda E[S]\\)                                           |
| Response decomposition          | \\(W=W_q+E[S]\\)                                                 |
| Utilization law                 | \\(U=XS/c\\)                                                     |
| Forced-flow law                 | \\(X_i=V_iX\\)                                                   |
| Service demand                  | \\(D_i=V_iS_i\\)                                                 |
| Bottleneck bound                | \\(X\_{\max}\leq\min_i(c_i/D_i)\\)                               |
| Interactive response law        | \\(N=X(R+Z)\\)                                                   |
| M/M/1 state probability         | \\((1-\rho)\rho^n\\)                                             |
| M/M/1 occupancy                 | \\(\rho/(1-\rho)\\)                                              |
| M/M/1 queue length              | \\(\rho^2/(1-\rho)\\)                                            |
| M/M/1 response                  | \\(1/(\mu-\lambda)\\)                                            |
| M/M/1 waiting                   | \\(\rho/(\mu-\lambda)\\)                                         |
| M/M/1 response quantile         | \\(-\ln(1-p)/(\mu-\lambda)\\)                                    |
| M/M/1 occupancy variance        | \\(\rho/(1-\rho)^2\\)                                            |
| M/M/c waiting                   | \\(C(c,a)/(c\mu-\lambda)\\)                                      |
| Erlang B recurrence             | \\(B_n=aB\_{n-1}/(n+aB\_{n-1})\\)                                |
| Erlang C from B                 | \\(B/(1-\rho+\rho B)\\)                                          |
| Finite queue blocking           | \\(P\_{\text{block}}=\pi_K\\)                                    |
| Effective throughput            | \\(\lambda(1-P\_{\text{block}})\\)                               |
| M/D/1 waiting                   | \\(\rho E[S]/[2(1-\rho)]\\)                                      |
| M/G/1 waiting                   | \\(\lambda E[S^2]/[2(1-\rho)]\\)                                 |
| Service SCV                     | \\(\operatorname{Var}(S)/E[S]^2\\)                               |
| Kingman approximation           | \\(\frac{\rho}{1-\rho}\frac{C_a^2+C_s^2}{2}E[S]\\)               |
| Network traffic equations       | \\(\boldsymbol\lambda=\boldsymbol\gamma+P^T\boldsymbol\lambda\\) |
| Backlog growth                  | \\((\lambda-\mu)t\\)                                             |
| Backlog drainage                | \\(Q_0/(\mu-\lambda)\\)                                          |
| M/M/1 SLO capacity              | \\(\lambda\_{\max}=\mu+\ln(1-p)/t\\)                             |
| Replication confidence interval | \\(\bar Y\pm t^\*s/\sqrt r\\)                                    |

### **20.2 Queueing model comparison**

| Model   | Arrival variability | Service variability | Servers  | Capacity   |
| ------- | ------------------- | ------------------- | -------- | ---------- |
| M/M/1   | Poisson             | Exponential         | 1        | Infinite   |
| M/D/1   | Poisson             | None                | 1        | Infinite   |
| M/G/1   | Poisson             | General             | 1        | Infinite   |
| G/G/1   | General             | General             | 1        | Infinite   |
| M/M/c   | Poisson             | Exponential         | Multiple | Infinite   |
| M/M/1/K | Poisson             | Exponential         | 1        | Finite     |
| M/M/c/c | Poisson             | Exponential         | Multiple | No waiting |

### **20.3 Essential engineering conclusions**

1

**Little's Law**Connects throughput, occupancy and mean residence time without requiring a specific arrival or service distribution.

2

**Utilization**As utilization approaches saturation, queueing delay can increase nonlinearly.

3

**Variability**Service-time variance and arrival burstiness can dominate waiting even at moderate utilization.

4

**Pooling**Shared queues can improve resource utilization and reduce waiting compared with fragmented queues.

5

**Finite capacity**Bounded queues trade rejection against waiting and protect systems from unlimited backlog growth.

6

**Scheduling**Execution order changes latency distribution and fairness without necessarily changing total service demand.

7

**Queueing networks**A distributed request consumes capacity across multiple resources, each with its own occupancy and bottlenecks.

8

**Capacity planning**Latency objectives, not raw maximum throughput alone, should determine sustainable operating capacity.

### **20.4 Recommended books**

| Book                                                                                     | Author                                | Relevant subject                                     |
| ---------------------------------------------------------------------------------------- | ------------------------------------- | ---------------------------------------------------- |
| Performance Modeling and Design of Computer Systems                                      | Mor Harchol-Balter                    | Queueing theory, scheduling and performance modeling |
| Queueing Systems, Volume 1: Theory                                                       | Leonard Kleinrock                     | Mathematical queueing foundations                    |
| Fundamentals of Queueing Theory                                                          | Gross and contributors                | Birth-death processes and classical queues           |
| Probability and Statistics with Reliability, Queueing, and Computer Science Applications | Kishor S. Trivedi                     | Stochastic models and reliability                    |
| Quantitative System Performance                                                          | Lazowska, Zahorjan, Graham and Sevcik | Operational laws and queueing networks               |
| Systems Performance                                                                      | Brendan Gregg                         | Production resource analysis                         |
| Designing Data-Intensive Applications                                                    | Martin Kleppmann and contributors     | Distributed data systems and contention              |

### **20.5 Foundational papers and technical references**

| Reference                                                                                                                                                                | Subject                                    |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------ |
| [A Proof for the Queuing Formula: L = λW — John D. C. Little](https://doi.org/10.1287/opre.9.3.383?utm_source=chatgpt.com)                                               | Formal foundation of Little's Law          |
| [The Single Server Queue in Heavy Traffic — J. F. C. Kingman](https://doi.org/10.1017/S0305004100036094?utm_source=chatgpt.com)                                          | Heavy-traffic queueing approximation       |
| [Quantitative System Performance](https://homes.cs.washington.edu/~lazowska/qsp/?utm_source=chatgpt.com)                                                                 | Operational analysis and queueing networks |
| [Google SRE — Handling Overload](https://sre.google/sre-book/handling-overload/?utm_source=chatgpt.com)                                                                  | Production overload management             |
| [Google SRE — Addressing Cascading Failures](https://sre.google/sre-book/addressing-cascading-failures/?utm_source=chatgpt.com)                                          | Queueing and failure amplification         |
| [AWS Builders' Library — Avoiding insurmountable queue backlogs](https://aws.amazon.com/builders-library/avoiding-insurmountable-queue-backlogs/?utm_source=chatgpt.com) | Distributed queue recovery                 |
| [.NET Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels?utm_source=chatgpt.com)                                                                | Bounded asynchronous queues                |
| [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?utm_source=chatgpt.com)                                                | Admission and concurrency control          |
| [Python heapq](https://docs.python.org/3/library/heapq.html?utm_source=chatgpt.com)                                                                                      | Priority queues for simulation             |
| [Brendan Gregg — USE Method](https://www.brendangregg.com/usemethod.html?utm_source=chatgpt.com)                                                                         | Utilization, saturation and errors         |

These are further-reading references. Their current version-specific documentation was not independently retrieved during this lesson.

### **20.6 Next lesson prompt**

**Lesson 020 — Benchmarking, Sampling, Measurement Bias and Coordinated Omission**

Start Lesson 020 — Benchmarking, Sampling, Measurement Bias and Coordinated Omission.

Continue Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.

Teach me in full technical detail, including benchmarking fundamentals, experimental design, microbenchmarks, component benchmarks, integration benchmarks, end-to-end benchmarks, workload modeling, synthetic versus production workloads, open-loop and closed-loop load generation, constant arrival rates, constant concurrency, Poisson arrivals, burst workloads, load testing, stress testing, spike testing, soak testing, endurance testing, saturation testing, warm-up periods, steady-state detection, cold-start effects, JIT compilation, garbage collection, cache warming, monotonic clocks, timer resolution, measurement overhead, observer effects, sampling theory, random sampling, systematic sampling, stratified sampling, sampling bias, selection bias, survivorship bias, measurement bias, coordinated omission, expected arrival timestamps, scheduling delay, missed arrivals, histogram correction, HdrHistogram, percentile estimation, confidence intervals, independent replications, batch means, bootstrap methods, statistical significance, effect size, outliers, workload reproducibility, performance regression detection and benchmark validity.

Include complete mathematical derivations, internal architecture diagrams, execution timelines, interactive benchmarking calculators, standalone C#/.NET and Python implementations, controlled open-loop versus closed-loop experiments, coordinated omission simulations, analytical-versus-measured comparisons and practical laboratories.

Include a complete enterprise banking performance benchmarking case study consolidating Lessons 011–019, covering API RPS, successful transfer TPS, business goodput, latency histograms, p50/p95/p99/p99.9, CPU utilization, connection occupancy, storage IOPS, transaction-log throughput, hot-account contention, queue depth, retry amplification, fan-out latency, workload mixtures, saturation points, customer-facing SLOs, capacity planning and performance regression analysis.

Distinguish actual execution results from theoretical models and illustrative assumptions. Complete Phase 02 with an integrated performance mathematics and measurement reference.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

Start Lesson 020&#x20;
