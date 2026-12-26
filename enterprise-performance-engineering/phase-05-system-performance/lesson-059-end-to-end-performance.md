# **Lesson 59 — End-to-End Performance Engineering**

**Phase 05 — Application & System Performance Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension      | Scope                                                         |
| ----------------------- | ------------------------------------------------------------- |
| Lesson                  | 59 of 104                                                     |
| Phase                   | 05 of 08                                                      |
| Phase progress          | Lesson 01 of 16                                               |
| Previous milestone      | BankDDS v1.0                                                  |
| New engineering project | BankPerf v0.1                                                 |
| Primary languages       | Python, C#, SQL                                               |
| Learning standard       | 16 sections                                                   |
| Engineering focus       | Measurement, profiling, bottleneck isolation and optimization |
| Knowledge assessment    | None                                                          |

In Phases 01–04, we concentrated on database performance, database internals, reliability engineering and distributed data systems.

Phase 05 expands our engineering scope to the entire application execution stack, from the client request through operating system scheduling, application runtime, network communication, database execution and downstream services.

Our new project, **BankPerf**, will evolve throughout Lessons 59–74 into an educational end-to-end performance engineering laboratory.

The central principle of this phase is:

**Performance engineering is the systematic measurement, explanation and optimization of resource consumption, execution time, throughput and scalability under a defined workload and correctness contract.**

It is not simply making SQL queries faster, increasing CPU capacity or adding a cache.

## **1. End-to-end performance engineering fundamentals**

### **1.1 What is performance engineering?**

Performance engineering is a continuous engineering discipline involving workload characterization, measurement, mathematical modeling, diagnosis, optimization and regression prevention.

| Discipline               | Primary objective                                        |
| ------------------------ | -------------------------------------------------------- |
| Performance testing      | Measure behavior under workload                          |
| Load testing             | Evaluate expected operational demand                     |
| Stress testing           | Discover saturation and failure boundaries               |
| Spike testing            | Evaluate sudden workload changes                         |
| Soak testing             | Discover degradation over extended operation             |
| Capacity planning        | Predict sustainable future demand                        |
| Performance profiling    | Attribute execution cost to components                   |
| Performance optimization | Reduce resource consumption or latency                   |
| Performance engineering  | Integrate all these activities into the system lifecycle |

A performance engineer must explain not only **what is slow**, but also **why it is slow, under what conditions, and which intervention will improve it without compromising correctness**.

### **1.2 The complete application execution path**

**Client application**

Serialization, connection management, request scheduling

**Network and transport**

DNS, TCP, TLS, routing, retransmission

**Gateway and load balancer**

Routing, admission control, rate limiting

**ASP.NET Core**

Kestrel, middleware, authentication, endpoints

**.NET runtime**

JIT, garbage collection, ThreadPool, async continuations

**Business logic**

Validation, algorithms, synchronization, allocation

**Data access**

EF Core, ADO.NET, connection pools

**Data systems**

SQL Server, PostgreSQL, MySQL, Redis, messaging

**Operating system and hardware**

CPU, memory, scheduler, storage, network devices

Every layer can introduce execution time, waiting time, contention, amplification or failure.

### **1.3 Why database optimization alone is insufficient**

Consider a payment API with the following illustrative latency decomposition:

0 ms15 ms30 ms45 ms60 msNetworkGatewayApp queueBusiness logicConnection poolSQL executionResponse

Total response time: **150 ms**.

The database query consumes only 20 ms. Even eliminating its execution cost entirely would reduce the response time to 130 ms.

Connection-pool waiting and application queuing together account for 90 ms, or 60% of the total latency.

This illustrates why optimization must begin with end-to-end evidence rather than assumptions about the database.

### **1.4 Performance engineering terminology**

| Metric        | Definition                                              |
| ------------- | ------------------------------------------------------- |
| Latency       | Time required to complete an operation                  |
| Throughput    | Completed operations per unit of time                   |
| Concurrency   | Operations simultaneously in progress                   |
| Service time  | Time an operation occupies a modeled service resource   |
| Queue time    | Time spent waiting for service                          |
| Response time | Time from arrival to completion                         |
| Utilization   | Fraction of resource capacity occupied                  |
| Saturation    | Demand approaching or exceeding sustainable capacity    |
| Goodput       | Successful, useful business operations per unit of time |
| Scalability   | Ability to accommodate increasing demand                |
| Efficiency    | Useful work per unit of resource consumption            |

For financial systems, goodput is particularly important.

A system processing 20,000 HTTP requests per second is not necessarily processing 20,000 successful financial transactions per second. Retries, rejected commands and duplicate operations must be accounted for separately.

## **2. Mathematical foundations of performance engineering**

### **2.1 Latency decomposition**

For a sequential execution path:

\\[ R=T\_{network}+T\_{queue}+T\_{service}+T\_{response} \\]

At an individual resource:

\\[ R=W_q+S \\]

Where:

- \\(R\\): response time.
- \\(W_q\\): queue waiting time.
- \\(S\\): service time.

Service time must be interpreted relative to the resource being modeled. A thread occupying a worker slot while waiting for SQL Server is consuming worker capacity, even though it may not be consuming CPU.

### **2.2 Throughput**

\\[ X=\frac{N}{T} \\]

For 600,000 completed requests over 60 seconds:

\\[ X=10,000\ requests/s \\]

However, if 30,000 requests failed and another 20,000 were duplicate business operations:

\\[ Goodput=\frac{600,000-30,000-20,000}{60} \\]

\\[ Goodput=9,166.67\ operations/s \\]

Throughput and useful business throughput are different metrics.

### **2.3 Little's Law**

One of the most important relationships in performance engineering:

\\[ L=\lambda W \\]

Where \\(L\\) is the average number of operations in the system, \\(\lambda\\) is the average arrival rate and \\(W\\) is average residence time.

Consider a banking API processing 10,000 requests/s with an average response time of 80 ms:

\\[ L=10,000\times0.08=800 \\]

Approximately 800 requests are in progress on average.

### **Little's Law calculator**

Throughput

**10,000 requests/s**

Average response time

**80 ms**

Average in-flight requests

# **800**

\\(10000\times\frac{80}{1000}=800\\)Assumes a stable system and consistent measurement boundaries.

This does not mean the application needs 800 threads. Asynchronous I/O allows many in-flight operations to exist without each occupying a dedicated thread.

### **2.4 Utilization Law**

For a single service resource:

\\[ U=XS \\]

For \\(m\\) equivalent parallel resources:

\\[ U=\frac{XS}{m} \\]

Consider four workers, each requiring 10 ms per request.

\\[ X\_{max}=\frac{4}{0.01}=400\ requests/s \\]

| Arrival rate   | Offered utilization |
| -------------- | ------------------- |
| 100 requests/s | 25%                 |
| 200 requests/s | 50%                 |
| 300 requests/s | 75%                 |
| 360 requests/s | 90%                 |
| 400 requests/s | 100%                |
| 800 requests/s | 200%                |

At 800 requests/s, the offered workload is twice the theoretical service capacity.

The system must queue, reject, shed, redirect or otherwise reduce demand.

### **2.5 Queueing theory — M/M/1**

For a single server with Poisson arrivals and exponentially distributed service times:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

Equivalently:

\\[ W=\frac{S}{1-\rho} \\]

This explains nonlinear latency growth near saturation.

0 ms300 ms600 ms900 ms1.2K ms0%20%40%60%70%80%90%95%99%

Analytical M/M/1 model with 10 ms mean service time. Real systems may have multiple servers, bounded queues and non-exponential service distributions.

Increasing utilization from 90% to 99% increases modeled response time from 100 ms to 1,000 ms.

This is why maximizing resource utilization is not equivalent to maximizing operational performance.

### **2.6 Multi-server queueing — Erlang C**

For an M/M/c system:

\\[ a=\frac{\lambda}{\mu},\qquad \rho=\frac{a}{c} \\]

\\[ P_0= \left[ \sum\_{n=0}^{c-1}\frac{a^n}{n!} +\frac{a^c}{c!(1-\rho)} \right]^{-1} \\]

The probability of waiting is:

\\[ P\_{wait}=\frac{a^cP_0}{c!(1-\rho)} \\]

Average queue waiting time:

\\[ W_q=\frac{P\_{wait}}{c\mu-\lambda} \\]

For four workers, each serving 100 requests/s, and an arrival rate of 300 requests/s:

| Metric                 | Model result |
| ---------------------- | ------------ |
| Offered load           | 3 Erlangs    |
| Utilization            | 75%          |
| Probability of waiting | 50.94%       |
| Average queue time     | 5.09 ms      |
| Average service time   | 10 ms        |
| Average response time  | 15.09 ms     |

The BankPerf experiments later in this lesson use deterministic arrivals and synthetic sleep-based service, so Erlang C is an explanatory comparison rather than an exact prediction of those experiments.

### **2.7 Service-time variability**

For an M/G/1 queue, the Pollaczek–Khinchine formula gives:

\\[ W_q=\frac{\lambda E[S^2]}{2(1-\rho)} \\]

Since:

\\[ E[S^2]=Var(S)+E[S]^2 \\]

Higher service-time variance increases average queue waiting time, even when average service time remains unchanged.

A few unusually expensive database requests can therefore increase latency for many otherwise inexpensive requests sharing the same resource.

### **2.8 Amdahl's Law**

If a fraction \\(p\\) of total execution time is improved by a factor \\(s\\):

\\[ Speedup=\frac{1}{(1-p)+p/s} \\]

Suppose SQL execution represents 20% of total API latency and is optimized by a factor of ten:

\\[ Speedup=\frac{1}{0.8+0.2/10} =1.2195 \\]

A tenfold database improvement produces only approximately 22% end-to-end speedup.

### **Amdahl's Law calculator**

Optimizable execution fraction

**20%**

Component speedup

**10×**

Overall speedup

# **1.22×**

Maximum possible speedup

# **1.25×**

Assumes a fixed workload and additive execution-time fractions.

### **2.9 Universal Scalability Law**

The Universal Scalability Law extends simple linear scalability models with contention and coherency costs.

\\[ C(N)=\frac{N}{1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(N\\): concurrency or resource count.
- \\(\alpha\\): contention coefficient.
- \\(\beta\\): coherency coefficient.
- \\(C(N)\\): normalized capacity.

### **Universal Scalability Law explorer**

Contention coefficient α

**0.030**

Coherency coefficient β

**0.002**

Modeled capacity

Dashed: ideal linear scaling

Predicted continuous optimum

# **22.0 concurrency units**

In a banking application, coherency costs may originate from shared cache lines, distributed locking, replication coordination or shared database metadata.

The coefficients must be fitted against measured workload data before using the model for capacity predictions.

### **2.10 Percentile mathematics**

For sorted observations:

\\[ x_1\leq x_2\leq\cdots\leq x_n \\]

The nearest-rank percentile is:

\\[ P_p=x\_{\lceil pn/100\rceil} \\]

| Percentile | Interpretation                         |
| ---------- | -------------------------------------- |
| p50        | Median observation                     |
| p90        | 90% completed at or below this value   |
| p95        | 95% completed at or below this value   |
| p99        | 99% completed at or below this value   |
| p99.9      | 99.9% completed at or below this value |
| Maximum    | Slowest recorded observation           |

A p99.9 estimate based on only 100 observations is not a meaningful characterization of extreme-tail behavior.

Percentile calculation conventions also differ between libraries. BankPerf v0.1 explicitly uses nearest rank.

### **2.11 Tail-latency amplification**

Suppose an API calls \\(N\\) independent downstream services in parallel and waits for every result.

If each service has a 1% probability of exceeding a latency threshold:

\\[ P(any\ slow)=1-0.99^N \\]

0%25%50%75%100%15102050100200

A 100-way fan-out has approximately a 63.4% probability of encountering at least one slow dependency under these assumptions.

Correlated downstream failures invalidate the independence assumption and require a different model.

## **3. Internal architecture of application execution**

### **3.1 Complete request sequence**

DatabaseConnection poolApplicationKestrelGatewayClientDatabaseConnection poolApplicationKestrelGatewayClient#chatgpt-mermaid-\_r_dom\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dom\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dom\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dom\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dom\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dom\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dom\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dom\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dom\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dom\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dom\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dom\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dom\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dom\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dom\_ p{margin:0;}#chatgpt-mermaid-\_r_dom\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_dom\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_dom\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dom\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_dom\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_dom\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_dom\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_dom\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dom\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_dom\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_dom\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_dom\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_dom\_ .labelText,#chatgpt-mermaid-\_r_dom\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_dom\_ .loopText,#chatgpt-mermaid-\_r_dom\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_dom\_ .sectionTitle,#chatgpt-mermaid-\_r_dom\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_dom\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_dom\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dom\_ .noteText,#chatgpt-mermaid-\_r_dom\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_dom\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_dom\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_dom\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_dom\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_dom\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_dom\_ .actor-man circle,#chatgpt-mermaid-\_r_dom\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_dom\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dom\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dom\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dom\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dom\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dom\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dom\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dom\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP requestForward requestExecute middleware and endpointAcquire connectionConnection availableExecute financial transactionLock, execute, log, commitTransaction resultReturn connectionSerialize responseHTTP responseCompletion

### **3.2 DNS resolution**

Before establishing a new connection, the client may need to resolve the destination hostname.

Potential costs include resolver latency, cache misses, DNS retries and unavailable resolvers.

Long-lived connection reuse often removes DNS resolution from the per-request critical path, although DNS refresh and endpoint changes remain operational concerns.

### **3.3 TCP and TLS**

For a simplified new TCP connection using TLS 1.3:

| Stage                        | Approximate network cost                     |
| ---------------------------- | -------------------------------------------- |
| TCP connection establishment | 1 RTT                                        |
| TLS handshake                | 1 RTT                                        |
| Request and response         | At least approximately 1 RTT plus processing |

With a 40 ms RTT, these stages can contribute approximately 120 ms before accounting for DNS, payload transfer, server processing or retransmission.

Connection reuse can eliminate repeated handshake costs.

HTTP/3 uses QUIC and has different connection establishment and stream behavior.

### **3.4 HTTP protocol architecture**

| Protocol | Important performance property                                   |
| -------- | ---------------------------------------------------------------- |
| HTTP/1.1 | Persistent connections; limited practical request multiplexing   |
| HTTP/2   | Multiple streams multiplexed over TCP                            |
| HTTP/3   | QUIC streams reduce cross-stream transport head-of-line blocking |

HTTP/2 multiplexing does not eliminate TCP-level head-of-line blocking when packets are lost.

HTTP/3 reduces that specific coupling but does not eliminate congestion, application queues or downstream bottlenecks.

### **3.5 ASP.NET Core execution pipeline**

\#chatgpt-mermaid-\_r_dot\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dot\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dot\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dot\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dot\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dot\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dot\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dot\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dot\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dot\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dot\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dot\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dot\_ p{margin:0;}#chatgpt-mermaid-\_r_dot\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dot\_ .label text,#chatgpt-mermaid-\_r_dot\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ .node rect,#chatgpt-mermaid-\_r_dot\_ .node circle,#chatgpt-mermaid-\_r_dot\_ .node ellipse,#chatgpt-mermaid-\_r_dot\_ .node polygon,#chatgpt-mermaid-\_r_dot\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .rough-node .label text,#chatgpt-mermaid-\_r_dot\_ .node .label text,#chatgpt-mermaid-\_r_dot\_ .image-shape .label,#chatgpt-mermaid-\_r_dot\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dot\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .rough-node .label,#chatgpt-mermaid-\_r_dot\_ .node .label,#chatgpt-mermaid-\_r_dot\_ .image-shape .label,#chatgpt-mermaid-\_r_dot\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dot\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dot\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dot\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dot\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dot\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dot\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dot\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dot\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_dot\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dot\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dot\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dot\_ .icon-shape,#chatgpt-mermaid-\_r_dot\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dot\_ .icon-shape p,#chatgpt-mermaid-\_r_dot\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_dot\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dot\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dot\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dot\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dot\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dot\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dot\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dot\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dot\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dot\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dot\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dot\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .node rect,#chatgpt-mermaid-\_r_dot\_ .node circle,#chatgpt-mermaid-\_r_dot\_ .node ellipse,#chatgpt-mermaid-\_r_dot\_ .node polygon,#chatgpt-mermaid-\_r_dot\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dot\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dot\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dot\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dot\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dot\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Socket transportKestrelHTTP parserHttpContextMiddleware pipelineAuthenticationAuthorizationRouting and endpointApplication serviceSerializationResponse transport

Potential performance costs include:

| Component          | Possible bottleneck                        |
| ------------------ | ------------------------------------------ |
| Socket transport   | Network saturation                         |
| HTTP parsing       | CPU and allocation                         |
| Authentication     | Cryptographic computation or remote lookup |
| Middleware         | Excessive logging or synchronous blocking  |
| Model binding      | Parsing and allocation                     |
| Business logic     | Algorithmic complexity                     |
| Serialization      | CPU, memory and large payloads             |
| Response transport | Slow clients and backpressure              |

### **3.6 CLR execution architecture**

Managed application code passes through several execution layers:

\#chatgpt-mermaid-\_r_dou\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dou\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dou\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dou\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dou\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dou\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dou\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dou\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dou\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dou\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dou\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dou\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dou\_ p{margin:0;}#chatgpt-mermaid-\_r_dou\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dou\_ .label text,#chatgpt-mermaid-\_r_dou\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ .node rect,#chatgpt-mermaid-\_r_dou\_ .node circle,#chatgpt-mermaid-\_r_dou\_ .node ellipse,#chatgpt-mermaid-\_r_dou\_ .node polygon,#chatgpt-mermaid-\_r_dou\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .rough-node .label text,#chatgpt-mermaid-\_r_dou\_ .node .label text,#chatgpt-mermaid-\_r_dou\_ .image-shape .label,#chatgpt-mermaid-\_r_dou\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dou\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .rough-node .label,#chatgpt-mermaid-\_r_dou\_ .node .label,#chatgpt-mermaid-\_r_dou\_ .image-shape .label,#chatgpt-mermaid-\_r_dou\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dou\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dou\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dou\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dou\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dou\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dou\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dou\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dou\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_dou\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dou\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dou\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dou\_ .icon-shape,#chatgpt-mermaid-\_r_dou\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dou\_ .icon-shape p,#chatgpt-mermaid-\_r_dou\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_dou\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dou\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dou\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dou\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dou\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dou\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dou\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dou\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dou\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dou\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dou\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dou\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dou\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .node rect,#chatgpt-mermaid-\_r_dou\_ .node circle,#chatgpt-mermaid-\_r_dou\_ .node ellipse,#chatgpt-mermaid-\_r_dou\_ .node polygon,#chatgpt-mermaid-\_r_dou\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dou\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dou\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dou\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dou\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dou\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}C# sourceIL and metadataCLR loaderJIT compilerNative machine codeCPU executionGarbage collectorThreadPool

Performance can vary during startup because of JIT compilation, tiered compilation, profile-guided optimization, assembly loading and cache initialization.

These mechanisms will be investigated in depth in Lessons 63–65.

### **3.7 Asynchronous I/O versus synchronous blocking**

**Synchronous blocking**

**Asynchronous I/O**

Asynchronous programming improves the utilization of threads during I/O waits. It does not inherently make the underlying database query or network operation faster.

### **3.8 Database connection pooling**

A database connection pool is another finite service resource.

Suppose:

\\[ PoolSize=100 \\]

\\[ AverageConnectionHoldTime=50ms \\]

The idealized upper throughput bound is:

\\[ X\_{max}=\frac{100}{0.05}=2,000/s \\]

If the application receives 5,000 requests/s and each request needs one connection for 50 ms, increasing the ThreadPool size alone will not remove the connection bottleneck.

## **4. Performance engineering methodology**

### **4.1 The scientific optimization cycle**

\#chatgpt-mermaid-\_r_dp9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dp9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dp9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dp9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dp9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dp9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dp9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dp9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dp9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dp9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dp9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dp9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dp9\_ p{margin:0;}#chatgpt-mermaid-\_r_dp9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dp9\_ .label text,#chatgpt-mermaid-\_r_dp9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ .node rect,#chatgpt-mermaid-\_r_dp9\_ .node circle,#chatgpt-mermaid-\_r_dp9\_ .node ellipse,#chatgpt-mermaid-\_r_dp9\_ .node polygon,#chatgpt-mermaid-\_r_dp9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .rough-node .label text,#chatgpt-mermaid-\_r_dp9\_ .node .label text,#chatgpt-mermaid-\_r_dp9\_ .image-shape .label,#chatgpt-mermaid-\_r_dp9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dp9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .rough-node .label,#chatgpt-mermaid-\_r_dp9\_ .node .label,#chatgpt-mermaid-\_r_dp9\_ .image-shape .label,#chatgpt-mermaid-\_r_dp9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dp9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dp9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dp9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dp9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dp9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dp9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dp9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dp9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_dp9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dp9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dp9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dp9\_ .icon-shape,#chatgpt-mermaid-\_r_dp9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dp9\_ .icon-shape p,#chatgpt-mermaid-\_r_dp9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_dp9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dp9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dp9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dp9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dp9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dp9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dp9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dp9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dp9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dp9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dp9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dp9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dp9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dp9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dp9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dp9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .node rect,#chatgpt-mermaid-\_r_dp9\_ .node circle,#chatgpt-mermaid-\_r_dp9\_ .node ellipse,#chatgpt-mermaid-\_r_dp9\_ .node polygon,#chatgpt-mermaid-\_r_dp9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dp9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dp9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dp9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dp9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dp9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define workload and SLOEstablish baselineCollect measurementsIdentify bottleneckForm hypothesisChange one controlledvariableRepeat experimentImprovement verified?Validate correctnessCheck regressionsDocument and deployNoYes

An optimization without a baseline cannot reliably establish improvement.

### **4.2 Workload characterization**

A production workload is more than requests per second.

| Dimension            | Banking example                       |
| -------------------- | ------------------------------------- |
| Operation mix        | Balance reads, transfers, deposits    |
| Arrival distribution | Normal traffic plus salary-day spikes |
| Key distribution     | Hot merchant and settlement accounts  |
| Payload size         | Small transfers versus batch files    |
| Read/write ratio     | 80% reads, 20% writes                 |
| Transaction size     | Single-account versus multi-account   |
| Locality             | Repeated access to active accounts    |
| Retry behavior       | Timeout-driven payment retries        |
| Concurrency          | Simultaneous payment operations       |
| Correctness          | No duplicate or unbalanced postings   |

### **4.3 Open-loop versus closed-loop workload**

### **Closed-loop workload**

### **Open-loop workload**

Closed-loop load generators reduce their offered rate automatically when the system becomes slow.

Open-loop generators attempt to maintain a defined arrival schedule, exposing queue growth and rejection behavior.

Both models are useful, but they answer different engineering questions.

### **4.4 Coordinated omission**

Suppose a load generator normally issues one request every 10 ms, but waits for each request to complete before issuing the next.

If the server stalls for one second, the generator may record only one slow request.

Approximately 100 intended arrival opportunities occurred during that stall, but most were never generated.

This can produce an overly optimistic latency distribution.

BankPerf v0.1 addresses part of this problem by recording scheduled arrival time separately from actual dispatch time in open-loop mode.

It does not reconstruct rejected-request latency or provide a complete statistical correction for coordinated omission.

### **4.5 Benchmark phases**

| Phase          | Purpose                                 |
| -------------- | --------------------------------------- |
| Initialization | Create resources and configuration      |
| Warm-up        | Stabilize JIT, pools and caches         |
| Ramp-up        | Increase workload gradually             |
| Steady state   | Collect representative measurements     |
| Saturation     | Discover capacity boundaries            |
| Drain          | Complete accepted work                  |
| Validation     | Verify correctness and resource cleanup |

The initial BankPerf experiments use short finite batches, not fully warmed steady-state benchmarks.

### **4.6 Statistical uncertainty**

For repeated independent benchmark runs with mean \\(\bar{x}\\), standard deviation \\(s\\), and sample size \\(n\\):

\\[ SE=\frac{s}{\sqrt n} \\]

An approximate confidence interval for the mean under suitable assumptions is:

\\[ \bar{x}\pm t\_{n-1,0.975}SE \\]

Three runs are useful for exposing obvious variability, but insufficient for strong conclusions about production performance or extreme percentiles.

### **4.7 Benchmark reproducibility contract**

Every serious benchmark should record the workload configuration, software versions, hardware environment, resource limits, warm-up policy, measurement duration, arrival model, error rate, correctness checks and raw or aggregated results.

## **5. Cross-platform performance architecture**

### **5.1 SQL Server, PostgreSQL and MySQL**

| Dimension              | SQL Server              | PostgreSQL                          | MySQL InnoDB                       |
| ---------------------- | ----------------------- | ----------------------------------- | ---------------------------------- |
| Execution model        | SQLOS workers and tasks | Backend processes, parallel workers | Server threads and InnoDB workers  |
| CPU diagnostics        | DMVs and Query Store    | Statistics and execution plans      | Performance Schema                 |
| Memory pressure        | Buffer pool and grants  | Shared buffers and work memory      | Buffer pool and per-session memory |
| Transaction bottleneck | Locks and log flush     | Locks and WAL flush                 | Locks and redo flush               |
| Query diagnostics      | Actual execution plans  | EXPLAIN ANALYZE                     | EXPLAIN ANALYZE                    |
| Application bottleneck | Client connection pool  | Client pool or PgBouncer            | Client pool or proxy               |

A database can have low CPU utilization while experiencing severe transaction-log, locking or storage latency.

### **5.2 Redis**

Redis can reduce database read demand but introduces its own resource and correctness boundaries.

\\[ DatabaseReadRate=TotalReadRate(1-HitRatio) \\]

For 50,000 reads/s and a 98% hit ratio:

\\[ DatabaseReadRate=1,000/s \\]

If the cache becomes unavailable:

\\[ DatabaseReadRate=50,000/s \\]

The database experiences a potential 50-fold increase in read demand.

Cache resilience is therefore also a capacity-planning problem.

### **5.3 Kafka and RabbitMQ**

| Dimension           | Kafka                             | RabbitMQ                                  |
| ------------------- | --------------------------------- | ----------------------------------------- |
| Core abstraction    | Partitioned retained log          | Routed queues and streams                 |
| Throughput controls | Batching, partitions, compression | Prefetch, acknowledgements, concurrency   |
| Backlog signal      | Consumer lag                      | Queue depth and unacknowledged deliveries |
| Ordering            | Partition-local                   | Queue and consumer dependent              |
| Bottleneck examples | Disk, network, partition skew     | Queue leaders, memory, disk, consumers    |

The messaging performance lesson will investigate batching, acknowledgement costs, replication and consumer scaling in detail.

### **5.4 Cloud deployment bottlenecks**

| Layer                | Representative Azure component | Performance consideration            |
| -------------------- | ------------------------------ | ------------------------------------ |
| Edge                 | Front Door                     | Geographic latency                   |
| Gateway              | API Management                 | Policies and throttling              |
| Application          | App Service / AKS              | CPU quotas and scaling               |
| Relational authority | Azure SQL                      | Compute, log rate and storage limits |
| Cache                | Azure Managed Redis            | Memory and network capacity          |
| Messaging            | Service Bus / Event Hubs       | Throughput quotas and partitioning   |
| Analytics            | Azure Databricks               | Compute, shuffle and storage I/O     |

These are representative architectural comparisons, not live-verified service limits or measured Azure results.

## **6. Source-code investigation and execution internals**

### **6.1 Representative .NET source architecture**

The .NET runtime and ASP.NET Core are particularly useful for source-level performance engineering.

| Repository area                         | Investigation target           |
| --------------------------------------- | ------------------------------ |
| `dotnet/runtime/src/coreclr/jit`        | JIT compilation                |
| `dotnet/runtime/src/coreclr/gc`         | Garbage collection             |
| `System.Private.CoreLib`                | Core runtime libraries         |
| `System.Threading`                      | ThreadPool and synchronization |
| `System.Net.Http`                       | HTTP connections and pooling   |
| `dotnet/aspnetcore/src/Servers/Kestrel` | HTTP server                    |
| `dotnet/efcore/src/EFCore`              | ORM execution                  |
| `dotnet/SqlClient`                      | SQL Server client provider     |
| `npgsql/npgsql`                         | PostgreSQL client provider     |

### **6.2 ThreadPool investigation path**

A representative investigation should trace:

```plaintext
Work item submission
    → ThreadPool queue
    → Worker selection
    → Worker scheduling
    → Callback execution
    → Blocking or asynchronous completion
    → Continuation scheduling
```

Relevant mechanisms include global and local work queues, work stealing, worker injection and starvation detection.

### **6.3 Async state-machine investigation**

The C# compiler transforms an asynchronous method into a state machine.

Conceptually:

```csharp
public async Task<int> GetBalanceAsync()
{
    int balance = await ReadDatabaseAsync();
    return balance;
}
```

Becomes behavior resembling:

```plaintext
MoveNext()
    Execute until await
    If operation completed:
        Continue synchronously
    Otherwise:
        Save state
        Register continuation
        Return control

On completion:
    Resume state machine
    Produce result
```

This is a conceptual transformation, not actual generated IL.

### **6.4 Connection-pool investigation**

A useful source-level investigation traces:

```plaintext
OpenAsync()
    → Resolve pool identity
    → Attempt to acquire available connection
    → Wait or create physical connection
    → Authenticate if required
    → Return logical connection
    → Execute command
    → Dispose logical connection
    → Return or discard physical connection
```

Pool fragmentation can occur when connection strings or other pool identity attributes differ.

### **6.5 Investigation evidence boundary**

No upstream .NET, ASP.NET Core, database or messaging repository was downloaded or traced in this lesson.

The paths above are investigation guides. The actual inspected and executed code consists of the new BankPerf implementation and the existing BankDDS v1.0 financial workload adapter.

## **7. Build from scratch — BankPerf v0.1**

### **7.1 Actual implementation results**

## **BankPerf v0.1**

Local performance engineering laboratory

Download complete source package

Regression tests

# **10 / 10**

Test execution time

# **0.383 s**

Synthetic benchmark runs

# **9**

Actual BankDDS transfers

# **50**

&#x20;Archive integrity verified

&#x20;BankDDS financial reconciliation passed

The implementation uses Python 3.13.5 and the standard library. No additional Python packages are required.

### **7.2 Package structure**

```plaintext
bankperf_v01/
├── bankperf.py
├── test_bankperf.py
├── benchmark_bankdds.py
├── README.md
├── regression.txt
├── benchmarks.json
└── bankdds-benchmark.json
```

### **7.3 Internal architecture**

\#chatgpt-mermaid-\_r_dqk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dqk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dqk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dqk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dqk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dqk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dqk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dqk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dqk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dqk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dqk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dqk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dqk\_ p{margin:0;}#chatgpt-mermaid-\_r_dqk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dqk\_ .label text,#chatgpt-mermaid-\_r_dqk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ .node rect,#chatgpt-mermaid-\_r_dqk\_ .node circle,#chatgpt-mermaid-\_r_dqk\_ .node ellipse,#chatgpt-mermaid-\_r_dqk\_ .node polygon,#chatgpt-mermaid-\_r_dqk\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .rough-node .label text,#chatgpt-mermaid-\_r_dqk\_ .node .label text,#chatgpt-mermaid-\_r_dqk\_ .image-shape .label,#chatgpt-mermaid-\_r_dqk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dqk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .rough-node .label,#chatgpt-mermaid-\_r_dqk\_ .node .label,#chatgpt-mermaid-\_r_dqk\_ .image-shape .label,#chatgpt-mermaid-\_r_dqk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dqk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dqk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dqk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dqk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dqk\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dqk\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dqk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dqk\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_dqk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dqk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dqk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dqk\_ .icon-shape,#chatgpt-mermaid-\_r_dqk\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dqk\_ .icon-shape p,#chatgpt-mermaid-\_r_dqk\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_dqk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dqk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dqk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dqk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dqk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dqk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dqk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dqk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dqk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dqk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dqk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dqk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dqk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dqk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dqk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dqk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .node rect,#chatgpt-mermaid-\_r_dqk\_ .node circle,#chatgpt-mermaid-\_r_dqk\_ .node ellipse,#chatgpt-mermaid-\_r_dqk\_ .node polygon,#chatgpt-mermaid-\_r_dqk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dqk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dqk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dqk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dqk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dqk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Workload configurationLoad generatorArrival modeFixed workersScheduled arrivalsBounded queueWorker poolRejection counterWorkload callbackLatency recorderPercentile calculatorStructured JSON reportClosed loopOpen loop

### **7.4 Workload configuration**

The actual implementation defines:

```python
@dataclass(frozen=True)
class Config:
    requests: int = 200
    workers: int = 4
    capacity: int = 32
    rate: float = 0
    service: float = .01
```

| Parameter  | Meaning                                                 |
| ---------- | ------------------------------------------------------- |
| `requests` | Total attempted operations                              |
| `workers`  | Maximum active worker callbacks                         |
| `capacity` | Maximum waiting queue entries in open-loop mode         |
| `rate`     | Scheduled arrivals per second; zero selects closed loop |
| `service`  | Default synthetic sleep duration in seconds             |

The configuration rejects nonpositive worker counts, queue capacity and request counts, as well as negative or nonfinite rate and service values.

### **7.5 Actual percentile implementation**

```python
def percentile(values, p):
    if not 0 <= p <= 100:
        raise ValueError("percentile")

    if not values:
        return None

    s = sorted(values)

    return s[
        max(0, math.ceil(len(s) * p / 100) - 1)
    ]
```

The algorithm has sorting complexity:

\\[ O(N\log N) \\]

The implementation retains all completed observations in memory.

A later version should introduce bounded-memory histograms and streaming statistics.

### **7.6 Latency recording**

Each completed operation records four monotonic timestamps.

\\[ DispatchLag=a-d \\]

\\[ QueueTime=s-a \\]

\\[ ServiceTime=e-s \\]

\\[ ResponseTime=e-a \\]

\\[ ScheduledResponse=e-d \\]

Recording these separately helps distinguish generator scheduling problems from application queuing and workload execution.

### **7.7 Actual execution recorder**

```python
def execute(i, due, arrival):
    start = time.perf_counter()
    ok = True

    try:
        work(i)
    except Exception:
        ok = False

    end = time.perf_counter()

    with lock:
        records.append(
            (due, arrival, start, end, ok)
        )
```

The default workload is:

```python
lambda i: time.sleep(c.service)
```

This simulates waiting-based service occupancy. It does not simulate actual CPU-intensive computation.

### **7.8 Closed-loop generation**

```python
if c.rate == 0:
    for i in range(
        w,
        c.requests,
        c.workers
    ):
        now = time.perf_counter()

        execute(i, now, now)
```

Each worker completes its current request before starting another.

There is no application waiting queue in this mode. The measured queue interval is only the small local delay between timestamp creation and callback execution.

### **7.9 Open-loop generation**

```python
for i in range(c.requests):
    due = origin + i / c.rate

    time.sleep(
        max(0, due - time.perf_counter())
    )

    arrival = time.perf_counter()

    try:
        q.put_nowait(
            (i, due, arrival)
        )
    except queue.Full:
        rejected += 1
```

The producer attempts to maintain an independent deterministic arrival schedule.

If the waiting queue is full, the request is rejected rather than blocking the producer.

The active callback count is bounded by the worker count.

### **7.10 Backpressure versus load shedding**

The implemented queue behavior is **load shedding**, not blocking backpressure.

| Mechanism             | Behavior                                             |
| --------------------- | ---------------------------------------------------- |
| Unbounded queue       | Accept work until memory or another limit is reached |
| Blocking backpressure | Slow the producer                                    |
| Bounded rejection     | Reject excess arrivals                               |
| Admission control     | Accept work according to resource policy             |
| Adaptive concurrency  | Adjust admitted work based on observed saturation    |

BankPerf v0.1 uses bounded rejection to expose overload explicitly.

### **7.11 Structured measurement output**

The actual report contains:

```plaintext
config
elapsed_s
completed
success
failed
rejected
throughput
goodput
response
scheduled_response
queue
service
dispatch_lag
```

Each latency distribution contains mean, p50, p95, p99 and maximum values.

Failures are included in completed-operation latency statistics. Rejected operations are counted separately.

In this implementation, goodput means callbacks that returned without raising an exception. For a real business workload, additional domain-specific validation is required.

## **8. Controlled benchmark experiments — actual results**

### **8.1 Experimental configuration**

Three workload scenarios were executed, with three trials per scenario.

| Parameter              | Closed loop       | Open underload | Open overload |
| ---------------------- | ----------------- | -------------- | ------------- |
| Attempted requests     | 200               | 200            | 200           |
| Workers                | 4                 | 4              | 4             |
| Queue capacity         | Not used          | 32             | 32            |
| Scheduled arrival rate | Completion driven | 200/s          | 800/s         |
| Synthetic service      | 10 ms             | 10 ms          | 10 ms         |
| Ideal service capacity | 400/s             | 400/s          | 400/s         |

The theoretical capacity excludes Python overhead, OS scheduling and timer variability.

### **8.2 Actual measured results**

| Scenario    | Trial | Completed | Rejected | Goodput/s | p99 response |
| ----------- | ----- | --------- | -------- | --------- | ------------ |
| Closed loop | 1     | 200       | 0        | 384.1     | 12.31 ms     |
| Closed loop | 2     | 200       | 0        | 295.6     | 11.59 ms     |
| Closed loop | 3     | 200       | 0        | 391.4     | 10.82 ms     |
| Underload   | 1     | 200       | 0        | 198.6     | 39.75 ms     |
| Underload   | 2     | 200       | 0        | 198.7     | 11.50 ms     |
| Underload   | 3     | 200       | 0        | 198.9     | 12.20 ms     |
| Overload    | 1     | 133       | 67       | 329.9     | 156.58 ms    |
| Overload    | 2     | 131       | 69       | 380.7     | 96.34 ms     |
| Overload    | 3     | 131       | 69       | 384.2     | 96.88 ms     |

These are actual executions, not hypothetical benchmark results.

### **8.3 Throughput comparison**

Closed loop

Open underload

Open overload

0150300450Trial 1Trial 2Trial 3

Successful callbacks per second, including drain time.

### **8.4 Tail-latency comparison**

Closed loop

Open underload

Open overload

0 ms45 ms90 ms135 ms180 msTrial 1Trial 2Trial 3

### **8.5 Queue-time analysis**

| Scenario    | Trial 1 p99 | Trial 2 p99 | Trial 3 p99 |
| ----------- | ----------- | ----------- | ----------- |
| Closed loop | \~0 ms      | \~0 ms      | \~0 ms      |
| Underload   | 29.64 ms    | 0.58 ms     | 1.37 ms     |
| Overload    | 143.65 ms   | 86.08 ms    | 86.75 ms    |

The overload results demonstrate that queue waiting dominates the response-time increase.

For overload trial 2:

\\[ p99(Response)=96.34ms \\]

\\[ p99(Queue)=86.08ms \\]

The two percentile values cannot be subtracted to derive the exact p99 service time, because they may represent different requests.

### **8.6 Median trial summary**

| Metric                | Closed loop | Underload | Overload |
| --------------------- | ----------- | --------- | -------- |
| Median goodput        | 384.1/s     | 198.7/s   | 380.7/s  |
| Median p99 response   | 11.59 ms    | 12.20 ms  | 96.88 ms |
| Median rejected       | 0           | 0         | 69       |
| Median rejection rate | 0%          | 0%        | 34.5%    |

The overloaded workload achieves approximately the same median goodput as the closed-loop workload, but with substantially worse tail latency and significant rejection.

This is a fundamental saturation signature.

### **8.7 Why rejection was not exactly 50%**

The offered rate was 800/s and the idealized service capacity was 400/s.

Under an indefinitely sustained workload, the excess demand would approach 50% if no other resources were added.

However, the actual experiment attempted only 200 arrivals, allowed 32 waiting entries and drained accepted work after generation stopped.

The finite queue absorbed some excess demand, reducing the observed rejection fraction.

### **8.8 Queue capacity trade-off**

For a simplified four-worker service with 10 ms per operation:

\\[ ApproximateFullQueueDelay= \frac{QueueCapacity}{4}\times10ms \\]

### **Bounded queue sizing model**

Waiting queue capacity

**32 requests**

Approximate full-queue delay

# **80 ms**

Maximum active + waiting

# **36**

Idealized model, assuming four workers and deterministic 10 ms service. Larger queues absorb more bursts but can worsen latency.

### **8.9 Environmental variability**

The experiments also exposed significant run-to-run variability.

Closed-loop goodput ranged from 295.6 to 391.4 requests/s. One underload trial experienced a substantially higher p99 queue delay than the others.

The underlying cause was not independently profiled. Possible contributors include shared execution-environment scheduling, timer delays and other runtime interference.

The appropriate conclusion is that the environment is noisy, not that a specific operating-system bottleneck has been proven.

## **9. Actual BankDDS v1.0 benchmark integration**

### **9.1 Why use a financial workload?**

Synthetic sleep workloads are useful for demonstrating queueing, but they do not validate database transaction correctness or actual persistence costs.

BankDDS v1.0 provides an existing local financial authority with command deduplication, signed postings, CDC and reconciliation.

The actual previous package was available and used without modifying its inherited files.

### **9.2 Benchmark architecture**

\#chatgpt-mermaid-\_r_dsr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_dsr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dsr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_dsr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_dsr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_dsr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_dsr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_dsr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_dsr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_dsr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dsr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dsr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_dsr\_ p{margin:0;}#chatgpt-mermaid-\_r_dsr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_dsr\_ .label text,#chatgpt-mermaid-\_r_dsr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ .node rect,#chatgpt-mermaid-\_r_dsr\_ .node circle,#chatgpt-mermaid-\_r_dsr\_ .node ellipse,#chatgpt-mermaid-\_r_dsr\_ .node polygon,#chatgpt-mermaid-\_r_dsr\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .rough-node .label text,#chatgpt-mermaid-\_r_dsr\_ .node .label text,#chatgpt-mermaid-\_r_dsr\_ .image-shape .label,#chatgpt-mermaid-\_r_dsr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_dsr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .rough-node .label,#chatgpt-mermaid-\_r_dsr\_ .node .label,#chatgpt-mermaid-\_r_dsr\_ .image-shape .label,#chatgpt-mermaid-\_r_dsr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_dsr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_dsr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dsr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dsr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_dsr\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dsr\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dsr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dsr\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_dsr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_dsr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_dsr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_dsr\_ .icon-shape,#chatgpt-mermaid-\_r_dsr\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_dsr\_ .icon-shape p,#chatgpt-mermaid-\_r_dsr\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_dsr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_dsr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_dsr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_dsr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_dsr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_dsr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_dsr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_dsr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_dsr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dsr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_dsr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_dsr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dsr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_dsr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_dsr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_dsr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .node rect,#chatgpt-mermaid-\_r_dsr\_ .node circle,#chatgpt-mermaid-\_r_dsr\_ .node ellipse,#chatgpt-mermaid-\_r_dsr\_ .node polygon,#chatgpt-mermaid-\_r_dsr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_dsr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_dsr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_dsr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_dsr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_dsr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf workload generatorOne sequential workerBankDDS financial commandSQLite authoritativetransactionBalance and posting updatesCommand receipt and CDCjournalPost-benchmarksynchronizationFinancial audit

### **9.3 Actual workload adapter**

```python
with tempfile.TemporaryDirectory() as d:
    b = Bank(d)

    b.command("a", "open", "A")
    b.command("b", "open", "B")

    b.command(
        "deposit",
        "deposit",
        "A",
        100000
    )

    r = run(
        Config(50, 1, 4, 0, 0),
        lambda i: b.command(
            "t" + str(i),
            "transfer",
            "A",
            1,
            "B"
        )
    )

    b.sync()

    audit = b.audit()
```

The single worker preserves the previous BankDDS sequential-use contract.

### **9.4 Actual benchmark results**

### **BankDDS authoritative transfer benchmark**

Successful transfers

# **50 / 50**

Measured goodput

# **257.89/s**

Mean response

# **3.87 ms**

p99 response

# **8.46 ms**

0 ms3 ms6 ms9 msp50Meanp95p99Max

One local run, 50 sequential transactions. Initialization, CDC synchronization and audit excluded from timed execution.

### **9.5 Financial correctness validation**

| Account                | Initial balance | Final balance |
| ---------------------- | --------------- | ------------- |
| A                      | 100,000 cents   | 99,950 cents  |
| B                      | 0 cents         | 50 cents      |
| Total customer balance | 100,000 cents   | 100,000 cents |

The benchmark transferred one cent per operation for 50 operations.

Actual audit result:

```json
{
  "authority_errors": [],
  "head": 53,
  "target": 53,
  "broker": 53,
  "converged": true
}
```

The 53 journal positions consist of two account openings, one deposit and 50 transfers.

### **9.6 Interpretation**

This is a measured local persistent financial workload, unlike the synthetic sleep experiments.

However, it is not a SQL Server, PostgreSQL, MySQL or distributed database benchmark. It uses the existing educational BankDDS SQLite authority.

The p99 is also the maximum observation because the sample contains only 50 transactions and uses nearest-rank percentiles.

## **10. Performance observability and diagnostics**

### **10.1 Metrics, logs, traces and profiles**

| Signal              | Engineering question              |
| ------------------- | --------------------------------- |
| Metrics             | How much, how often and how fast? |
| Logs                | What happened?                    |
| Traces              | Where did the request spend time? |
| CPU profiles        | Which code consumed CPU?          |
| Allocation profiles | Which code allocated memory?      |
| Off-CPU profiles    | Why were threads waiting?         |
| Dumps               | What was the runtime state?       |

### **10.2 RED methodology**

For request-oriented services:

| Signal   | Meaning                       |
| -------- | ----------------------------- |
| Rate     | Requests per second           |
| Errors   | Failed or rejected operations |
| Duration | Response-time distribution    |

For financial APIs, extend RED with accepted commands, duplicate commands, successful postings and reconciliation errors.

### **10.3 USE methodology**

For system resources:

| Signal      | Meaning                       |
| ----------- | ----------------------------- |
| Utilization | Fraction of resource occupied |
| Saturation  | Queued or delayed work        |
| Errors      | Resource failures             |

Example:

| Resource        | Utilization           | Saturation                 |
| --------------- | --------------------- | -------------------------- |
| CPU             | Busy CPU time         | Runnable tasks             |
| Memory          | Used capacity         | Reclaim, paging, pressure  |
| Storage         | Device busy time      | Outstanding I/O            |
| Network         | Bandwidth consumption | Queues and retransmissions |
| Connection pool | Active connections    | Acquisition waiters        |
| ThreadPool      | Active workers        | Pending work items         |

### **10.4 Critical-path analysis**

Consider a request that executes two downstream calls concurrently.

Illustrative trace. The database call determines the downstream critical path.

Total latency:

\\[ 10+\max(70,40)+20=100ms \\]

Adding both downstream durations would incorrectly produce 140 ms.

Distributed traces must be interpreted as dependency graphs, not simply sums of span durations.

### **10.5 Inclusive versus exclusive time**

Inclusive time contains the duration of child operations.

Exclusive time attempts to isolate work attributable to the parent itself.

For parallel children, subtract the union of their covered intervals, rather than blindly subtracting their summed durations.

This extends the execution-plan timing principles introduced in Phase 01.

### **10.6 Wall-clock time versus CPU time**

Suppose an operation has:

| Metric              | Value  |
| ------------------- | ------ |
| Wall-clock duration | 500 ms |
| CPU consumption     | 25 ms  |

Most of its duration is not CPU execution.

Possible explanations include I/O waits, lock waits, queueing, scheduling delays and asynchronous dependencies.

CPU profiling alone cannot explain every latency problem.

## **11. .NET, operating system and database instrumentation**

### **11.1 High-resolution timing in C#**

Use `Stopwatch` for elapsed-time measurement.

```csharp
using System.Diagnostics;

long started = Stopwatch.GetTimestamp();

await ProcessPaymentAsync(cancellationToken);

TimeSpan elapsed =
    Stopwatch.GetElapsedTime(started);

Console.WriteLine(
    $"Elapsed: {elapsed.TotalMilliseconds:F3} ms"
);
```

Avoid using wall-clock timestamps such as `DateTime.Now` to calculate precise execution duration.

Wall-clock time may change because of synchronization or administrative adjustments.

### **11.2 Application metrics using Meter**

```csharp
using System.Diagnostics.Metrics;

public static class BankMetrics
{
    public static readonly Meter Meter =
        new("BankPerf.Payments", "1.0");

    public static readonly Counter<long> Completed =
        Meter.CreateCounter<long>(
            "bank.payment.completed"
        );

    public static readonly Histogram<double> Duration =
        Meter.CreateHistogram<double>(
            "bank.payment.duration",
            unit: "ms"
        );
}
```

Usage:

```csharp
long start = Stopwatch.GetTimestamp();

try
{
    await ExecutePaymentAsync(ct);

    BankMetrics.Completed.Add(
        1,
        new KeyValuePair<string, object?>(
            "outcome", "success"
        )
    );
}
finally
{
    BankMetrics.Duration.Record(
        Stopwatch.GetElapsedTime(start)
            .TotalMilliseconds
    );
}
```

Do not attach account IDs or unique transaction IDs as unrestricted metric labels. High-cardinality labels can create significant telemetry overhead.

### **11.3 Distributed tracing using ActivitySource**

```csharp
using System.Diagnostics;

public static class BankTracing
{
    public static readonly ActivitySource Source =
        new("BankPerf.Payments");
}
```

```csharp
using var activity =
    BankTracing.Source.StartActivity(
        "payment.transfer"
    );

activity?.SetTag(
    "payment.operation",
    "transfer"
);

await ExecuteTransferAsync(ct);
```

Sensitive financial identifiers and payloads should be excluded or handled according to an explicit data-governance policy.

### **11.4 OpenTelemetry integration**

Representative ASP.NET Core configuration:

```csharp
builder.Services
    .AddOpenTelemetry()
    .WithTracing(tracing =>
    {
        tracing
            .AddSource("BankPerf.Payments")
            .AddAspNetCoreInstrumentation()
            .AddHttpClientInstrumentation()
            .AddOtlpExporter();
    })
    .WithMetrics(metrics =>
    {
        metrics
            .AddMeter("BankPerf.Payments")
            .AddAspNetCoreInstrumentation()
            .AddRuntimeInstrumentation()
            .AddOtlpExporter();
    });
```

This requires compatible OpenTelemetry packages and exporter configuration.

### **11.5 .NET diagnostic tools**

| Tool              | Primary use                                  |
| ----------------- | -------------------------------------------- |
| `dotnet-counters` | Runtime metrics                              |
| `dotnet-trace`    | EventPipe traces and CPU investigation       |
| `dotnet-dump`     | Managed dump analysis                        |
| `dotnet-gcdump`   | Managed heap investigation                   |
| PerfView          | ETW and .NET performance analysis on Windows |
| BenchmarkDotNet   | Controlled .NET microbenchmarks              |

Representative commands:

```bash
dotnet-counters monitor --process-id 1234
```

```bash
dotnet-trace collect --process-id 1234
```

```bash
dotnet-dump collect --process-id 1234
```

Dump collection can be disruptive and may expose sensitive application data. Production use requires appropriate authorization and handling controls.

### **11.6 Linux diagnostic tools**

```bash
top -H -p 1234
```

```bash
pidstat -p 1234 -t 1
```

```bash
vmstat 1
```

```bash
iostat -xz 1
```

```bash
perf stat -p 1234 -- sleep 10
```

```bash
perf record -F 99 -g -p 1234 -- sleep 30
```

```bash
perf report
```

These commands illustrate CPU, scheduling, memory, I/O and profiling investigations. Availability depends on installed tools, permissions and kernel configuration.

### **11.7 macOS performance tools**

For a macOS development environment:

```bash
top -l 1
```

```bash
vm_stat 1
```

```bash
iostat -w 1
```

```bash
sample 1234 10
```

```bash
xcrun xctrace list templates
```

```bash
xcrun xctrace record \
  --template 'Time Profiler' \
  --attach 1234 \
  --time-limit 30s
```

Instruments provides deeper CPU, allocation, system trace and energy investigations.

### **11.8 SQL Server diagnostics**

Identify expensive cached query executions:

```sql
SELECT TOP (20)
    qs.execution_count,
    qs.total_worker_time / 1000.0
        AS total_cpu_ms,
    qs.total_elapsed_time / 1000.0
        AS total_elapsed_ms,
    qs.total_logical_reads,
    st.text
FROM sys.dm_exec_query_stats AS qs
CROSS APPLY sys.dm_exec_sql_text(
    qs.sql_handle
) AS st
ORDER BY qs.total_worker_time DESC;
```

This query provides cumulative cached-plan statistics, not complete historical workload evidence.

### **11.9 PostgreSQL diagnostics**

```sql
SELECT
    pid,
    application_name,
    state,
    wait_event_type,
    wait_event,
    query_start,
    query
FROM pg_stat_activity
WHERE state <> 'idle';
```

For aggregated query statistics, where `pg_stat_statements` is configured:

```sql
SELECT
    calls,
    total_exec_time,
    mean_exec_time,
    rows,
    query
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 20;
```

### **11.10 MySQL diagnostics**

```sql
SELECT
    DIGEST_TEXT,
    COUNT_STAR,
    SUM_TIMER_WAIT / 1000000000000
        AS total_seconds,
    AVG_TIMER_WAIT / 1000000000
        AS average_ms
FROM performance_schema
    .events_statements_summary_by_digest
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

Performance Schema timer values are normalized to picoseconds in these statement statistics.

### **11.11 Correlating application and database evidence**

\#chatgpt-mermaid-\_r_e24\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e24\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e24\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e24\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e24\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e24\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e24\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e24\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e24\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e24\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e24\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e24\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e24\_ p{margin:0;}#chatgpt-mermaid-\_r_e24\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_e24\_ .label text,#chatgpt-mermaid-\_r_e24\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ .node rect,#chatgpt-mermaid-\_r_e24\_ .node circle,#chatgpt-mermaid-\_r_e24\_ .node ellipse,#chatgpt-mermaid-\_r_e24\_ .node polygon,#chatgpt-mermaid-\_r_e24\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .rough-node .label text,#chatgpt-mermaid-\_r_e24\_ .node .label text,#chatgpt-mermaid-\_r_e24\_ .image-shape .label,#chatgpt-mermaid-\_r_e24\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_e24\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .rough-node .label,#chatgpt-mermaid-\_r_e24\_ .node .label,#chatgpt-mermaid-\_r_e24\_ .image-shape .label,#chatgpt-mermaid-\_r_e24\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_e24\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_e24\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e24\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e24\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_e24\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e24\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e24\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e24\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_e24\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_e24\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e24\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_e24\_ .icon-shape,#chatgpt-mermaid-\_r_e24\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e24\_ .icon-shape p,#chatgpt-mermaid-\_r_e24\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_e24\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_e24\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e24\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_e24\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_e24\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e24\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e24\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e24\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e24\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e24\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e24\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_e24\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_e24\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .node rect,#chatgpt-mermaid-\_r_e24\_ .node circle,#chatgpt-mermaid-\_r_e24\_ .node ellipse,#chatgpt-mermaid-\_r_e24\_ .node polygon,#chatgpt-mermaid-\_r_e24\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_e24\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_e24\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_e24\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_e24\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e24\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Slow API requestApplication traceConnection acquisition spanDatabase execution spanRuntime scheduling evidenceDatabase query identityExecution planDatabase waitsStorage and CPU metricsRoot-cause hypothesis

A complete diagnosis connects application-level waiting to the corresponding database execution and resource consumption.

## **12. Enterprise banking performance engineering**

### **12.1 Banking API latency budget**

Assume an illustrative internal transfer API has a p99 SLO of 200 ms.

A proposed engineering budget is:

| Stage                     | Budget |
| ------------------------- | ------ |
| Client network            | 20 ms  |
| Gateway                   | 10 ms  |
| Authentication            | 15 ms  |
| Application queuing       | 10 ms  |
| Business validation       | 15 ms  |
| Connection acquisition    | 10 ms  |
| Authoritative transaction | 60 ms  |
| Response serialization    | 10 ms  |
| Remaining margin          | 50 ms  |
| Total                     | 200 ms |

Individual component p99 values do not generally sum to the end-to-end p99. This table is an engineering budget, not a percentile identity.

### **12.2 Payment processing capacity**

Assume:

\\[ PeakTPS=20,000 \\]

Each payment consumes 2 ms of application CPU time.

\\[ CPUSecondsPerSecond=20,000\times0.002=40 \\]

At a target CPU utilization of 65%:

\\[ RequiredCores=\frac{40}{0.65}=61.54 \\]

At least approximately 62 effective CPU cores are required under the simplified assumptions.

This excludes redundancy, OS overhead, runtime pauses, sidecars and workload variation.

### **12.3 Connection-pool capacity**

If each transaction occupies a database connection for 12 ms:

\\[ ActiveConnections=20,000\times0.012=240 \\]

At a target occupancy of 70%:

\\[ PoolCapacity\approx\frac{240}{0.7}=343 \\]

This is an aggregate sizing estimate across application instances, not a recommendation to configure every instance with 343 connections.

The database must also be capable of sustaining the resulting concurrent workload.

### **12.4 Hot-account contention**

Consider a merchant settlement account that requires exclusive serialization for each update.

If each lock is held for 5 ms:

\\[ MaximumHotAccountThroughput \leq\frac{1}{0.005} =200/s \\]

Even if the overall system supports 20,000 TPS, this particular account may become a localized bottleneck.

Adding more application instances cannot remove a serialized financial invariant.

Possible architectural improvements include reducing lock duration, append-only postings, carefully designed batching and invariant-preserving escrow mechanisms.

### **12.5 Retry amplification**

Suppose the original request rate is 10,000/s and every attempt independently has a 20% probability of requiring another retry.

With unlimited retries under this simplified model:

\\[ EffectiveRate=\frac{10,000}{1-0.2} =12,500/s \\]

Real overload failures are often correlated, making retry amplification worse.

Retries should use bounded attempts, backoff, jitter and stable business operation identities.

### **12.6 Backlog recovery**

A downstream payment consumer processes 6,000 operations/s while new work arrives at 10,000/s.

\\[ BacklogGrowth=4,000/s \\]

After 15 minutes:

\\[ Backlog=4,000\times900=3.6M \\]

If recovery capacity increases to 15,000/s:

\\[ RecoveryTime=\frac{3.6M}{15,000-10,000} =720s \\]

Recovery requires 12 minutes while normal arrivals continue.

### **12.7 Financial performance invariants**

Performance improvements must preserve:

\\[ \sum Debit=\sum Credit \\]

\\[ Effects(OperationId)\leq1 \\]

\\[ Balance\geq0 \\]

Where applicable.

An optimization that doubles throughput by removing durable transaction logging or allowing duplicate postings is not a valid financial performance improvement.

## **13. Practical laboratories and regression testing**

### **13.1 Environment setup**

Download BankPerf v0.1.

```bash
unzip bankperf_v01.zip -d bankperf_v01

cd bankperf_v01

python3 -m unittest -v
```

### **13.2 Lab A — Closed-loop baseline**

```bash
python3 bankperf.py \
  --requests 200 \
  --workers 4 \
  --service 0.01
```

Inspect throughput, response time and service time.

### **13.3 Lab B — Open-loop underload**

```bash
python3 bankperf.py \
  --requests 200 \
  --workers 4 \
  --capacity 32 \
  --rate 200 \
  --service 0.01
```

The theoretical offered utilization is approximately 50%.

### **13.4 Lab C — Open-loop overload**

```bash
python3 bankperf.py \
  --requests 200 \
  --workers 4 \
  --capacity 32 \
  --rate 800 \
  --service 0.01
```

Compare rejection rate, scheduled response time and queue time with Lab B.

### **13.5 Lab D — Queue capacity experiment**

```bash
for capacity in 4 16 32 64 128
do
  python3 bankperf.py \
    --requests 1000 \
    --workers 4 \
    --capacity "$capacity" \
    --rate 800 \
    --service 0.01
done
```

Expected engineering trade-off: larger queues may reduce rejection during finite bursts while increasing accepted-request latency.

### **13.6 Lab E — Worker scaling experiment**

```bash
for workers in 1 2 4 8 16 32
do
  python3 bankperf.py \
    --requests 1000 \
    --workers "$workers" \
    --service 0.01
done
```

The default workload waits rather than performing CPU-intensive computation. Worker scaling here must not be interpreted as CPU scalability.

### **13.7 Lab F — CPU-intensive callback**

```python
from bankperf import Config, run
import hashlib
import json

def cpu_work(i):
    data = str(i).encode()

    for _ in range(10000):
        data = hashlib.sha256(data).digest()

result = run(
    Config(
        requests=200,
        workers=4
    ),
    cpu_work
)

print(json.dumps(result, indent=2))
```

Compare one worker against multiple workers.

On a conventional GIL-enabled CPython build, Python threading behavior for CPU-intensive workloads differs from that of sleep-based workloads. Native extensions may release the GIL under particular conditions.

### **13.8 Lab G — Variable service times**

```python
from bankperf import Config, run
import time

def variable_work(i):
    if i % 100 == 0:
        time.sleep(0.2)
    else:
        time.sleep(0.01)

result = run(
    Config(
        requests=1000,
        workers=4,
        capacity=32,
        rate=300
    ),
    variable_work
)

print(result)
```

This introduces deterministic slow requests into an otherwise fast workload.

### **13.9 Lab H — Actual BankDDS benchmark**

Using the existing BankDDS v1.0 package from Lesson 58:

```bash
PYTHONPATH=/path/to/bankdds_v1 \
python3 benchmark_bankdds.py
```

The adapter creates a temporary database, executes 50 transfers and validates the resulting financial state.

### **13.10 Actual regression suite**

| Test                 | Verified behavior                    | Result |
| -------------------- | ------------------------------------ | ------ |
| `test_percentile`    | Nearest-rank percentile              | Pass   |
| `test_empty`         | Empty sample handling                | Pass   |
| `test_invalid`       | Invalid worker configuration         | Pass   |
| `test_closed`        | Closed-loop completion               | Pass   |
| `test_open`          | Open-loop accounting                 | Pass   |
| `test_overload`      | Bounded queue rejection              | Pass   |
| `test_errors`        | Callback failure accounting          | Pass   |
| `test_bound`         | Active worker concurrency bound      | Pass   |
| `test_decomposition` | Mean latency decomposition           | Pass   |
| `test_unique`        | Unique closed-loop request execution | Pass   |

Actual execution output:

```plaintext
----------------------------------------------------------------------
Ran 10 tests in 0.383s

OK
```

### **13.11 Laboratory execution status**

| Experiment                             | Status             |
| -------------------------------------- | ------------------ |
| BankPerf complete regression suite     | Executed           |
| Closed-loop synthetic workload         | Executed, 3 trials |
| Open-loop underload                    | Executed, 3 trials |
| Open-loop overload                     | Executed, 3 trials |
| BankDDS sequential financial benchmark | Executed           |
| BankDDS post-benchmark reconciliation  | Executed           |
| Extended queue capacity sweep          | Proposed           |
| Extended worker scaling sweep          | Proposed           |
| CPU-intensive workload comparison      | Proposed           |
| Variable service-time experiment       | Proposed           |
| Native .NET profiling                  | Proposed           |
| Native database profiling              | Proposed           |
| Sustained production load benchmark    | Proposed           |

The displayed laboratory commands are reproducible exercises. Only the experiments marked executed constitute actual measurement evidence.

## **14. Performance incident response and production runbooks**

### **14.1 Runbook — payment API latency regression**

\#chatgpt-mermaid-\_r_e3v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e3v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e3v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e3v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e3v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e3v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e3v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e3v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e3v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e3v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e3v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e3v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e3v\_ p{margin:0;}#chatgpt-mermaid-\_r_e3v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_e3v\_ .label text,#chatgpt-mermaid-\_r_e3v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ .node rect,#chatgpt-mermaid-\_r_e3v\_ .node circle,#chatgpt-mermaid-\_r_e3v\_ .node ellipse,#chatgpt-mermaid-\_r_e3v\_ .node polygon,#chatgpt-mermaid-\_r_e3v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .rough-node .label text,#chatgpt-mermaid-\_r_e3v\_ .node .label text,#chatgpt-mermaid-\_r_e3v\_ .image-shape .label,#chatgpt-mermaid-\_r_e3v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_e3v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .rough-node .label,#chatgpt-mermaid-\_r_e3v\_ .node .label,#chatgpt-mermaid-\_r_e3v\_ .image-shape .label,#chatgpt-mermaid-\_r_e3v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_e3v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_e3v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e3v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e3v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_e3v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e3v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e3v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e3v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_e3v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_e3v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e3v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_e3v\_ .icon-shape,#chatgpt-mermaid-\_r_e3v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e3v\_ .icon-shape p,#chatgpt-mermaid-\_r_e3v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_e3v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_e3v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e3v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_e3v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_e3v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e3v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e3v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e3v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e3v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e3v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e3v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e3v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e3v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e3v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_e3v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_e3v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .node rect,#chatgpt-mermaid-\_r_e3v\_ .node circle,#chatgpt-mermaid-\_r_e3v\_ .node ellipse,#chatgpt-mermaid-\_r_e3v\_ .node polygon,#chatgpt-mermaid-\_r_e3v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_e3v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_e3v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_e3v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_e3v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e3v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment p99 exceeds SLOVerify errors and goodputCompare current workloadwith baselineInspect distributed tracesDominant latency componentInspect runtime and workersaturationInspect acquisition and holdtimesInspect plans, locks and I/OInspect RTT andretransmissionApply controlled mitigationValidate latency and financialcorrectnessApplication queueConnection poolDatabaseNetwork

### **14.2 Bottleneck signature matrix**

| Observation                        | Possible explanation          | Evidence to collect                |
| ---------------------------------- | ----------------------------- | ---------------------------------- |
| High CPU and runnable queue        | CPU saturation                | CPU profile, scheduler metrics     |
| Low CPU and high latency           | Waiting or contention         | Traces, off-CPU evidence           |
| Growing ThreadPool queue           | Worker starvation             | Runtime counters and stacks        |
| High connection acquisition time   | Pool saturation               | Active connections and hold times  |
| High SQL duration                  | Database execution bottleneck | Plans, waits and I/O               |
| High allocation rate               | Allocation-heavy code         | Allocation profile                 |
| Long GC pauses                     | Memory pressure               | GC events and heap statistics      |
| High retransmissions               | Network problems              | TCP and interface statistics       |
| Rising broker lag                  | Consumer capacity deficit     | Arrival and processing rates       |
| High rejection with stable goodput | Admission saturation          | Queue depth and worker utilization |

### **14.3 Runbook — ThreadPool starvation**

Common indicators include growing queued work, increasing worker count, high request latency and synchronous blocking stacks.

Potential mitigations include removing sync-over-async patterns, using genuine asynchronous I/O, limiting concurrent work and protecting downstream dependencies.

Increasing minimum ThreadPool threads can be a controlled mitigation in some cases, but it does not remove the underlying blocking behavior.

### **14.4 Runbook — database connection exhaustion**

Inspect:

```plaintext
Connection acquisition duration
Active and idle connections
Connection hold duration
Transaction duration
Leaked or undisposed connections
Pool fragmentation
Database session capacity
```

Do not automatically increase pool size. If the database is already saturated, larger pools can increase contention and reduce useful throughput.

### **14.5 Runbook — retry storm**

\#chatgpt-mermaid-\_r_e46\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e46\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e46\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e46\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e46\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e46\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e46\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e46\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e46\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e46\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e46\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e46\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e46\_ p{margin:0;}#chatgpt-mermaid-\_r_e46\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_e46\_ .label text,#chatgpt-mermaid-\_r_e46\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ .node rect,#chatgpt-mermaid-\_r_e46\_ .node circle,#chatgpt-mermaid-\_r_e46\_ .node ellipse,#chatgpt-mermaid-\_r_e46\_ .node polygon,#chatgpt-mermaid-\_r_e46\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .rough-node .label text,#chatgpt-mermaid-\_r_e46\_ .node .label text,#chatgpt-mermaid-\_r_e46\_ .image-shape .label,#chatgpt-mermaid-\_r_e46\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_e46\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .rough-node .label,#chatgpt-mermaid-\_r_e46\_ .node .label,#chatgpt-mermaid-\_r_e46\_ .image-shape .label,#chatgpt-mermaid-\_r_e46\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_e46\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_e46\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e46\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e46\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_e46\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e46\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e46\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e46\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_e46\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_e46\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e46\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_e46\_ .icon-shape,#chatgpt-mermaid-\_r_e46\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e46\_ .icon-shape p,#chatgpt-mermaid-\_r_e46\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_e46\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_e46\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e46\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_e46\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_e46\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e46\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e46\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e46\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e46\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e46\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_e46\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_e46\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .node rect,#chatgpt-mermaid-\_r_e46\_ .node circle,#chatgpt-mermaid-\_r_e46\_ .node ellipse,#chatgpt-mermaid-\_r_e46\_ .node polygon,#chatgpt-mermaid-\_r_e46\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_e46\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_e46\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_e46\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_e46\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e46\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Downstream slowdownRequest timeoutsClient retriesHigher offered loadLonger queues

Break the feedback loop using bounded retries, exponential backoff, jitter, circuit breakers, admission control and stable operation identities.

### **14.6 Runbook — bottleneck migration**

An optimization often exposes the next limiting resource.

Before optimization

After optimization

0%30%60%90%120%App CPUDB CPULog I/ONetwork

Illustrative bottleneck migration from database CPU to transaction-log I/O.

Performance engineering is iterative because system constraints change as workload and implementation change.

## **15. Engineering decisions, risk register and technical debt**

### **15.1 Optimization decision matrix**

| Bottleneck                 | Preferred initial intervention                 |
| -------------------------- | ---------------------------------------------- |
| CPU-heavy algorithm        | Profile and improve computational complexity   |
| Excessive allocation       | Reduce temporary objects and copies            |
| Synchronous I/O blocking   | Introduce genuine async I/O                    |
| Unbounded queue            | Bound admission and define rejection policy    |
| Database pool waiting      | Reduce connection hold duration                |
| Expensive SQL execution    | Apply Phase 01 optimization methodology        |
| Hot-account locking        | Reduce critical section or redesign invariants |
| Network handshake overhead | Reuse connections                              |
| Excessive serialization    | Reduce payload and copying                     |
| Cache miss amplification   | Controlled warming and source protection       |
| Messaging backlog          | Restore downstream capacity                    |
| Tail-latency fan-out       | Reduce unnecessary synchronous dependencies    |

### **15.2 Architecture decision records**

BankPerf introduces its own ADR sequence.

| ADR          | Decision                                                  |
| ------------ | --------------------------------------------------------- |
| ADR-PERF-001 | Separate workload generation from workload implementation |
| ADR-PERF-002 | Use monotonic elapsed-time measurement                    |
| ADR-PERF-003 | Support open-loop and closed-loop workloads               |
| ADR-PERF-004 | Bound active concurrency                                  |
| ADR-PERF-005 | Bound waiting queue capacity                              |
| ADR-PERF-006 | Count overload rejection explicitly                       |
| ADR-PERF-007 | Separate dispatch lag, queue and service time             |
| ADR-PERF-008 | Use nearest-rank percentile semantics                     |
| ADR-PERF-009 | Export structured JSON measurements                       |
| ADR-PERF-010 | Preserve BankDDS financial correctness boundaries         |
| ADR-PERF-011 | Distinguish synthetic and actual workload results         |
| ADR-PERF-012 | Preserve reproducible regression evidence                 |

### **15.3 Risk register**

| Risk                                      | Severity | Required control                 |
| ----------------------------------------- | -------- | -------------------------------- |
| Coordinated omission                      | High     | Scheduled-arrival measurement    |
| Incorrect percentile aggregation          | High     | Consistent histogram semantics   |
| Benchmark environment noise               | High     | Controlled repeated experiments  |
| Unbounded load generation                 | Critical | Admission and concurrency bounds |
| Hidden failed operations                  | Critical | Explicit failure accounting      |
| Incorrect goodput interpretation          | Critical | Business outcome validation      |
| Duplicate financial effects               | Critical | Durable idempotency              |
| Benchmarking cold startup unintentionally | High     | Defined warm-up policy           |
| Profiling overhead                        | Medium   | Measure instrumentation cost     |
| High-cardinality telemetry                | High     | Label governance                 |
| Sensitive financial data exposure         | Critical | Telemetry redaction              |
| Bottleneck migration                      | High     | Repeated end-to-end measurement  |
| Retry amplification                       | Critical | Retry budgets and backoff        |
| Misleading synthetic benchmarks           | High     | Representative real workloads    |

### **15.4 BankPerf technical debt**

| ID         | Outstanding capability                      | Priority |
| ---------- | ------------------------------------------- | -------- |
| PERF-TD001 | Explicit warm-up and steady-state phases    | High     |
| PERF-TD002 | Duration-based workloads                    | High     |
| PERF-TD003 | Poisson and burst arrival distributions     | High     |
| PERF-TD004 | Bounded-memory latency histograms           | High     |
| PERF-TD005 | Raw observation export                      | High     |
| PERF-TD006 | Confidence intervals                        | Medium   |
| PERF-TD007 | Success-only latency distributions          | High     |
| PERF-TD008 | Domain-specific goodput classification      | Critical |
| PERF-TD009 | Request deadlines and timeouts              | High     |
| PERF-TD010 | Cooperative cancellation                    | High     |
| PERF-TD011 | Graceful interruption handling              | High     |
| PERF-TD012 | Explicit rejection timing                   | High     |
| PERF-TD013 | Queue-depth time series                     | High     |
| PERF-TD014 | Runtime resource monitoring                 | High     |
| PERF-TD015 | CPU and memory profiling                    | High     |
| PERF-TD016 | Multiprocess load generation                | High     |
| PERF-TD017 | Asynchronous workload engine                | High     |
| PERF-TD018 | HTTP workload adapter                       | High     |
| PERF-TD019 | Native database workload adapters           | High     |
| PERF-TD020 | .NET benchmark integration                  | High     |
| PERF-TD021 | Automated baseline comparison               | High     |
| PERF-TD022 | Performance regression thresholds           | High     |
| PERF-TD023 | Distributed workload generation             | Medium   |
| PERF-TD024 | OpenTelemetry integration                   | High     |
| PERF-TD025 | Resource-limit and hardware metadata        | High     |
| PERF-TD026 | Extended concurrency and interruption tests | High     |

### **15.5 Actual implementation limitations**

The principal implementation decision was to use a small standard-library Python thread harness, allowing the first lesson to concentrate on measurement semantics rather than external benchmark infrastructure.

Important limitations:

- Synthetic sleep workloads model waiting-based service, not CPU execution or real network I/O.
- The workload generator uses deterministic scheduled arrivals rather than a stochastic arrival distribution.
- All completed observations are retained in memory.
- The current implementation has no explicit timeout, cancellation or warm-up mechanism.
- Throughput includes drain time and excludes worker creation.
- The nine synthetic trials were short and exhibited environmental variability.
- The BankDDS benchmark used one worker, 50 transfers and one measurement run. Synchronization and audit were performed afterward and excluded from timed results.
- The .NET runtime was not available in the execution environment. C# examples were not compiled.
- Native SQL Server, PostgreSQL, MySQL, Redis, Kafka, cloud deployment and operating-system profiling experiments were not executed.
- Upstream source-code paths were provided as investigation guidance rather than verified source traces.

These limitations define the scope of the actual results and the development priorities for subsequent BankPerf versions.

## **16. References, Phase 05 roadmap and next milestone**

### **16.1 Foundational literature**

| Reference                                            | Engineering contribution                          |
| ---------------------------------------------------- | ------------------------------------------------- |
| Systems Performance                                  | Operating system and application performance      |
| The Art of Computer Systems Performance Analysis     | Experimental design and measurement               |
| Quantitative System Performance                      | Queueing and capacity modeling                    |
| Analyzing Computer System Performance with Perl::PDQ | Performance modeling                              |
| The Tail at Scale                                    | Tail latency in distributed systems               |
| Universal Scalability Law                            | Contention and coherency modeling                 |
| Little's Law                                         | Concurrency, throughput and latency relationships |
| Amdahl's Law                                         | Limits of component optimization                  |

### **16.2 Official documentation and source repositories**

| Technology               | Reference                                                                                                                                |
| ------------------------ | ---------------------------------------------------------------------------------------------------------------------------------------- |
| .NET runtime             | [Source repository](https://github.com/dotnet/runtime?utm_source=chatgpt.com)                                                            |
| ASP.NET Core             | [Source repository](https://github.com/dotnet/aspnetcore?utm_source=chatgpt.com)                                                         |
| .NET diagnostics         | [Microsoft documentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/?utm_source=chatgpt.com)                             |
| ASP.NET Core performance | [Performance best practices](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/best-practices?utm_source=chatgpt.com)           |
| EF Core                  | [Performance documentation](https://learn.microsoft.com/en-us/ef/core/performance/?utm_source=chatgpt.com)                               |
| BenchmarkDotNet          | [Official documentation](https://benchmarkdotnet.org/?utm_source=chatgpt.com)                                                            |
| OpenTelemetry            | [Official documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                                          |
| Linux performance        | [Brendan Gregg's performance resources](https://www.brendangregg.com/linuxperf.html?utm_source=chatgpt.com)                              |
| Linux kernel             | [Kernel documentation](https://docs.kernel.org/?utm_source=chatgpt.com)                                                                  |
| Apple Instruments        | [Apple developer documentation](https://developer.apple.com/documentation/xcode/improving-your-app-s-performance?utm_source=chatgpt.com) |
| Python timing            | [Time module](https://docs.python.org/3/library/time.html?utm_source=chatgpt.com)                                                        |
| Python concurrency       | [Threading documentation](https://docs.python.org/3/library/threading.html?utm_source=chatgpt.com)                                       |
| HdrHistogram             | [Source repository](https://github.com/HdrHistogram/HdrHistogram?utm_source=chatgpt.com)                                                 |
| k6                       | [Official documentation](https://grafana.com/docs/k6/latest/?utm_source=chatgpt.com)                                                     |
| wrk2                     | [Source repository](https://github.com/giltene/wrk2?utm_source=chatgpt.com)                                                              |
| SQL Server               | [Microsoft SQL documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                             |
| PostgreSQL               | [Official documentation](https://www.postgresql.org/docs/?utm_source=chatgpt.com)                                                        |
| MySQL                    | [Reference documentation](https://dev.mysql.com/doc/?utm_source=chatgpt.com)                                                             |

These are reference entry points. Their current release-specific contents were not live-verified during this lesson.

### **16.3 Essential engineering principles**

| Principle                           | Engineering implication                 |
| ----------------------------------- | --------------------------------------- |
| Measure the complete execution path | Avoid isolated optimization assumptions |
| Throughput is not goodput           | Account for failures and duplicates     |
| Queuing dominates near saturation   | Maintain operational headroom           |
| Async is not faster computation     | Distinguish waiting from execution      |
| Percentiles are distributions       | Do not average p99 values across hosts  |
| Fan-out amplifies tail latency      | Control synchronous dependencies        |
| Benchmark arrivals matter           | Distinguish open and closed loops       |
| Rejection is part of performance    | Report offered and accepted demand      |
| Amdahl's Law limits improvements    | Optimize dominant execution costs       |
| Scalability is nonlinear            | Measure contention and coherency        |
| Profiling must match the bottleneck | Distinguish on-CPU and off-CPU costs    |
| Correctness precedes throughput     | Preserve financial invariants           |

### **16.4 BankPerf development roadmap**

The proposed version progression for Phase 05 is:

| Lesson | Topic                                  | BankPerf version |
| ------ | -------------------------------------- | ---------------- |
| 59     | End-to-End Performance Engineering     | v0.1             |
| 60     | Operating System Performance           | v0.2             |
| 61     | CPU & Memory Performance               | v0.3             |
| 62     | Network Performance Engineering        | v0.4             |
| 63     | .NET Runtime & CLR Internals           | v0.5             |
| 64     | .NET Garbage Collection                | v0.6             |
| 65     | C# Async/Await & Thread Pool Internals | v0.7             |
| 66     | ASP.NET Core Performance               | v0.8             |
| 67     | EF Core Performance Engineering        | v0.9             |
| 68     | ADO.NET & Connection Pooling           | v0.10            |
| 69     | Redis Performance Engineering          | v0.11            |
| 70     | Messaging Performance Engineering      | v0.12            |
| 71     | API & Microservices Performance        | v0.13            |
| 72     | Container & Kubernetes Performance     | v0.14            |
| 73     | Distributed Tracing & Profiling        | v0.15            |
| 74     | End-to-End Performance Capstone        | v1.0             |

### **16.5 Master curriculum progress**

Overall curriculum

# **56.73%**

59 of 104 lessons covered

Phase 05

# **6.25%**

1 of 16 lessons covered

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

14/14

05 — Application & System Performance Engineering

1/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

45 lessons remaining. Curriculum coverage does not represent independently assessed mastery.

# **Next lesson — Lesson 60: Operating System Performance**

Lesson 60 will investigate the operating system as the execution foundation of database engines, application runtimes and distributed services.

We will move below application-level timing into actual process execution, CPU scheduling, virtual memory, system calls, storage I/O and kernel resource accounting.

## **Proposed BankPerf v0.2 architecture**

\#chatgpt-mermaid-\_r_e6q\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_e6q\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e6q\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_e6q\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_e6q\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_e6q\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_e6q\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_e6q\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_e6q\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_e6q\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e6q\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e6q\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_e6q\_ p{margin:0;}#chatgpt-mermaid-\_r_e6q\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_e6q\_ .label text,#chatgpt-mermaid-\_r_e6q\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ .node rect,#chatgpt-mermaid-\_r_e6q\_ .node circle,#chatgpt-mermaid-\_r_e6q\_ .node ellipse,#chatgpt-mermaid-\_r_e6q\_ .node polygon,#chatgpt-mermaid-\_r_e6q\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .rough-node .label text,#chatgpt-mermaid-\_r_e6q\_ .node .label text,#chatgpt-mermaid-\_r_e6q\_ .image-shape .label,#chatgpt-mermaid-\_r_e6q\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_e6q\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .rough-node .label,#chatgpt-mermaid-\_r_e6q\_ .node .label,#chatgpt-mermaid-\_r_e6q\_ .image-shape .label,#chatgpt-mermaid-\_r_e6q\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_e6q\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_e6q\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e6q\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e6q\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_e6q\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e6q\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e6q\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e6q\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_e6q\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_e6q\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_e6q\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_e6q\_ .icon-shape,#chatgpt-mermaid-\_r_e6q\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_e6q\_ .icon-shape p,#chatgpt-mermaid-\_r_e6q\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_e6q\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_e6q\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_e6q\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_e6q\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_e6q\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_e6q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_e6q\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_e6q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_e6q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e6q\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_e6q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_e6q\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e6q\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_e6q\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_e6q\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_e6q\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .node rect,#chatgpt-mermaid-\_r_e6q\_ .node circle,#chatgpt-mermaid-\_r_e6q\_ .node ellipse,#chatgpt-mermaid-\_r_e6q\_ .node polygon,#chatgpt-mermaid-\_r_e6q\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_e6q\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_e6q\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_e6q\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_e6q\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_e6q\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankPerf v0.1 workloadengineBenchmark workloadProcess resource collectorSystem resource collectorCPU timeContext switchesPage faultsProcess memoryCPU schedulingMemory pressureStorage I/OCorrelated benchmark report

## **Complete Lesson 60 prompt**

Start Lesson 60 — Operating System Performance.

Continue Phase 05 — Application & System Performance Engineering of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Teach me in full technical detail, following our established 16-section learning standard.

Include operating system architecture, user mode and kernel mode, processes, threads, virtual address spaces, system calls, interrupts, exceptions, context switching, CPU scheduling, Linux CFS and EEVDF concepts, Windows scheduling, macOS XNU scheduling, processor affinity, CPU quotas, run queues, load averages, thread priorities, scheduling latency, preemption, CPU migrations and scheduler contention.

Include virtual memory, page tables, TLB fundamentals, page faults, demand paging, copy-on-write, memory mapping, anonymous and file-backed memory, page cache, dirty pages, writeback, memory reclaim, swapping, memory pressure, OOM handling, NUMA fundamentals and huge pages.

Include storage I/O architecture, buffered versus direct I/O, synchronous versus asynchronous I/O, fsync, block devices, I/O schedulers, queue depth, IOPS, bandwidth, latency, read-ahead, filesystem caching, durability boundaries, epoll, kqueue, IOCP and io_uring fundamentals.

Include mathematical models for CPU utilization, runnable queue length, context-switch overhead, scheduling delay, memory capacity, page-fault cost, storage throughput, I/O queueing, bandwidth-delay relationships and resource saturation.

Compare Linux, Windows and macOS operating-system behavior. Correlate OS resource measurements with SQL Server SQLOS, PostgreSQL backend processes, MySQL InnoDB threads, .NET ThreadPool, garbage collection, database buffer pools, transaction-log flushes and application execution.

Include source-code investigation of representative Linux kernel scheduler, virtual-memory and block-I/O components, .NET runtime operating-system integration and PostgreSQL operating-system interfaces. Distinguish actual inspected source, documented behavior and conceptual architecture.

Implement BankPerf v0.1 to v0.2 using the actual previous package. Inspect and preserve all inherited working files and regression tests. Execute the inherited baseline before implementation.

Add a portable process-resource measurement subsystem using supported Python and operating-system interfaces. Implement monotonic wall-clock measurement, user and system CPU time, process CPU utilization, context-switch counters, page-fault counters, memory measurements where available, resource capability detection, before-and-after snapshots, workload correlation, structured resource reports and explicit unsupported-metric handling.

Where supported, add Linux process and system collectors using procfs and other appropriate interfaces. Do not fabricate unavailable metrics or assume identical units across operating systems. Clearly distinguish process-wide measurements from individual request attribution.

Implement controlled CPU-intensive, waiting-based, memory-allocation and file-I/O workloads. Compare wall-clock time, CPU time, scheduling evidence, page faults and available memory or I/O metrics. Preserve the existing BankPerf open-loop and closed-loop workload semantics.

Execute actual regression tests and controlled experiments. Provide downloadable BankPerf v0.2 source code, documentation, complete regression evidence and structured benchmark results. Distinguish measured results from analytical models and proposed native-platform experiments.

Include Python and C# examples, Linux perf, pidstat, vmstat, iostat, sar, strace, eBPF, Windows Performance Monitor, ETW, Windows Performance Analyzer, macOS Instruments, sample, vm_stat and iostat examples.

Include enterprise banking scenarios, database and application resource correlation, production incident investigation, operating-system tuning risks, internal diagrams, worked calculations, practical laboratories, operational dashboards, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 01–59 without unnecessary repetition. Do not claim production-grade profiling or native platform measurements unless actually implemented and executed.

No knowledge assessment. Maximum 5,000 lines.

Start Lesson 60 — Operating System Performance&#x20;

## **Lesson 59 deliverables**

**BankPerf v0.1 — Complete package**

Seven files containing the implementation, tests, benchmark adapter, documentation and actual measurement evidence.

**Workload engine — bankperf.py**

Open-loop and closed-loop generation, bounded concurrency, latency recording and JSON reporting.

**Regression tests**

10 executable tests.

**Synthetic benchmark results**

All nine actual controlled benchmark runs.

**Actual BankDDS benchmark results**

50 persistent financial transfers, latency measurements and successful reconciliation.

BankDDS benchmark adapter

**Implementation documentation**

Execution instructions, measurement semantics and limitations.

**Actual regression evidence**

10 tests passed in 0.383 seconds.

**Lesson 59 completed. Phase 05 started. BankPerf v0.1 implemented and tested.**

The next milestone is operating-system resource attribution: understanding precisely where application execution time goes beneath the runtime and database layers.
