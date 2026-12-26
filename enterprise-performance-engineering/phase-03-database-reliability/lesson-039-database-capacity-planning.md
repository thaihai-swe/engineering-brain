# **Lesson 39 — Database Capacity Planning**

**Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum**

Phase 03 — Database Reliability Engineering (DBRE)

Curriculum position

# **39 / 104**

Phase 03 position

# **7 / 12**

Capstone evolution

**BankDBRE v0.6 → v0.7**

Engineering level

**Senior / Principal Engineer**

Target technology stack

SQL Server 2022/2025 · PostgreSQL 18 · MySQL 8.4 LTS · Python · C#/.NET · Azure database platforms

Capacity planning is the engineering discipline of ensuring that a system can satisfy its current and future workload requirements while preserving performance, availability, recoverability and acceptable operating costs.

It is considerably more sophisticated than monitoring CPU utilization and purchasing additional hardware when utilization exceeds 80%.

A mature database capacity engineering platform must answer five fundamental questions:

- How much workload can the database sustainably process?
- Which resource will become the next bottleneck?
- When will the database exhaust its available capacity?
- Can the surviving infrastructure handle production traffic after a failure?
- What is the most cost-effective way to increase sustainable capacity?

**The objective is not maximum resource utilization. It is maximum sustainable business throughput within reliability and correctness constraints.**

This lesson builds directly upon Lesson 37's replication engineering and Lesson 38's workload-aware maintenance policies.

# **1. Database capacity engineering fundamentals**

## **1.1 Capacity planning versus performance engineering**

| Discipline              | Primary question                                |
| ----------------------- | ----------------------------------------------- |
| Performance engineering | Why is the workload expensive or slow?          |
| Capacity planning       | How much workload can the system support?       |
| Scalability engineering | How does capacity change as resources increase? |
| Reliability engineering | Can capacity be preserved during failures?      |
| Workload management     | How should competing workloads share resources? |
| FinOps                  | What does sustainable capacity cost?            |

These disciplines are complementary.

For example, increasing CPU capacity may temporarily resolve a slow payment workload. Eliminating an inefficient execution plan may achieve the same result at substantially lower cost.

## **1.2 Capacity is multidimensional**

A database can experience capacity exhaustion even when CPU utilization is only 20%.

Examples include transaction-log throughput saturation, exhausted connection pools, lock contention, insufficient temporary storage and replication apply bottlenecks.

## **1.3 Types of capacity**

| Capacity type        | Description                                      |
| -------------------- | ------------------------------------------------ |
| Provisioned capacity | Resources purchased or allocated                 |
| Theoretical capacity | Ideal maximum under simplified assumptions       |
| Measured capacity    | Maximum demonstrated by experiments              |
| Sustainable capacity | Workload supported while meeting SLOs            |
| Burst capacity       | Temporarily available additional resources       |
| Failover capacity    | Capacity remaining after infrastructure failure  |
| Reserved capacity    | Resources protected for maintenance and recovery |
| Effective capacity   | Usable capacity after operational constraints    |

A system capable of processing 20,000 transactions per second for ten seconds does not necessarily have a sustainable capacity of 20,000 TPS.

## **1.4 Workload characterization**

Before calculating capacity, characterize the workload.

| Dimension             | Example                          |
| --------------------- | -------------------------------- |
| Business operation    | Payment posting                  |
| Arrival rate          | 5,000 requests/s                 |
| Read/write ratio      | 30:70                            |
| Transaction size      | Six modified rows                |
| CPU service demand    | 2 ms per transaction             |
| Physical reads        | Two pages per transaction        |
| Log generation        | 4 KB per transaction             |
| Latency SLO           | P99 ≤ 100 ms                     |
| Peak-to-average ratio | 3.5×                             |
| Growth rate           | 20% annually                     |
| Consistency           | Strong transactional correctness |

A workload description must distinguish application requests, SQL statements, database transactions and individual row modifications.

One business payment may execute multiple SQL statements within a single transaction.

## **1.5 Workload classes**

An enterprise banking database typically serves multiple workload classes.

| Workload              | Resource profile                   | Priority          |
| --------------------- | ---------------------------------- | ----------------- |
| Payment posting       | Log-intensive, transactional       | Critical          |
| Balance inquiry       | Read-intensive, latency-sensitive  | Critical          |
| Customer lookup       | Indexed random reads               | High              |
| Fraud detection       | Mixed transactional and analytical | High              |
| Reconciliation        | Large scans and aggregation        | High              |
| End-of-day settlement | CPU, I/O and log intensive         | Time-critical     |
| Regulatory reporting  | Analytical, large working sets     | Scheduled         |
| Index maintenance     | CPU, I/O and log intensive         | Adaptive          |
| Backup                | Sequential I/O and network         | Recovery-critical |

Capacity must be calculated for overlapping workloads, not just each workload independently.

## **1.6 Capacity engineering lifecycle**

\#chatgpt-mermaid-\_r_4e4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4e4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e4\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4e4\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4e4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4e4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4e4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4e4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4e4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e4\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4e4\_ p{margin:0;}#chatgpt-mermaid-\_r_4e4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4e4\_ .label text,#chatgpt-mermaid-\_r_4e4\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ .node rect,#chatgpt-mermaid-\_r_4e4\_ .node circle,#chatgpt-mermaid-\_r_4e4\_ .node ellipse,#chatgpt-mermaid-\_r_4e4\_ .node polygon,#chatgpt-mermaid-\_r_4e4\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .rough-node .label text,#chatgpt-mermaid-\_r_4e4\_ .node .label text,#chatgpt-mermaid-\_r_4e4\_ .image-shape .label,#chatgpt-mermaid-\_r_4e4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4e4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .rough-node .label,#chatgpt-mermaid-\_r_4e4\_ .node .label,#chatgpt-mermaid-\_r_4e4\_ .image-shape .label,#chatgpt-mermaid-\_r_4e4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4e4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4e4\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e4\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e4\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4e4\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4e4\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4e4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4e4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4e4\_ .icon-shape,#chatgpt-mermaid-\_r_4e4\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4e4\_ .icon-shape p,#chatgpt-mermaid-\_r_4e4\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4e4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4e4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4e4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4e4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4e4\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4e4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4e4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4e4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .node rect,#chatgpt-mermaid-\_r_4e4\_ .node circle,#chatgpt-mermaid-\_r_4e4\_ .node ellipse,#chatgpt-mermaid-\_r_4e4\_ .node polygon,#chatgpt-mermaid-\_r_4e4\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4e4\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4e4\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4e4\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4e4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Characterize businessworkloadMeasure resource demandIdentify saturation pointsForecast future demandModel failure scenariosSelect capacity strategyValidate with controlled testsDeploy and observe

Capacity planning is a continuous feedback process rather than an annual procurement exercise.

# **2. Mathematical foundations and queueing theory**

## **2.1 Fundamental terminology**

| Symbol        | Meaning                                | Unit             |
| ------------- | -------------------------------------- | ---------------- |
| \\(\lambda\\) | Arrival rate                           | Requests/s       |
| \\(X\\)       | Completed throughput                   | Requests/s       |
| \\(\mu\\)     | Service rate                           | Requests/s       |
| \\(S\\)       | Mean service time                      | Seconds          |
| \\(R\\)       | Mean response time                     | Seconds          |
| \\(W_q\\)     | Mean queueing time                     | Seconds          |
| \\(L\\)       | Average requests in system             | Requests         |
| \\(\rho\\)    | Resource utilization                   | Fraction         |
| \\(D\\)       | Service demand per completed operation | Resource-seconds |

Arrival rate and throughput are approximately equal in a stable, lossless system over a sufficiently long observation period.

They diverge during overload, queue accumulation, rejection and failure.

## **2.2 Little's Law**

\\[ L=\lambda W \\]

For a stable system, average concurrency equals throughput multiplied by average time spent in the system.

Suppose a payment service completes 5,000 transactions per second with a mean database residence time of 20 ms.

\\[ L=5000\times0.020=100 \\]

Approximately 100 transactions are in the database system on average.

Little's Law does not require exponentially distributed arrivals or service times. It does require consistent system boundaries and meaningful long-run averages.

Do not substitute P99 latency for mean residence time and interpret the result as average concurrency.

## **2.3 Utilization law**

For a single resource:

\\[ U=XD \\]

For \\(m\\) equivalent CPU cores:

\\[ U\_{\text{average}}=\frac{XD}{m} \\]

Suppose each transaction consumes 2 ms of CPU time and throughput is 5,000 TPS.

\\[ CPU\_{\text{demand}}=5000\times0.002=10 \\]

The workload consumes approximately ten fully utilized CPU-core equivalents.

With a 70% utilization target:

\\[ Cores\_{\text{required}} =\left\lceil\frac{10}{0.70}\right\rceil =15 \\]

This assumes measured service demand remains approximately constant and ignores additional nonlinear contention.

## **2.4 M/M/1 queueing model**

The M/M/1 model assumes:

- Poisson arrivals.
- Exponentially distributed service times.
- One server.
- A stable arrival rate below the service rate.
- An effectively unlimited queue.

Utilization:

\\[ \rho=\frac{\lambda}{\mu} \\]

Mean response time:

\\[ R=\frac{1}{\mu-\lambda} =\frac{S}{1-\rho} \\]

Mean queueing time:

\\[ W_q=\frac{\rho S}{1-\rho} \\]

Mean requests in the system:

\\[ L=\frac{\rho}{1-\rho} \\]

### **The saturation effect**

Assume a single serialized resource with a mean service time of 1 ms.

0 ms30 ms60 ms90 ms120 ms10%30%50%70%80%90%95%98%99%

| Utilization | Mean response | Mean queueing time |
| ----------- | ------------- | ------------------ |
| 50%         | 2 ms          | 1 ms               |
| 70%         | 3.33 ms       | 2.33 ms            |
| 90%         | 10 ms         | 9 ms               |
| 95%         | 20 ms         | 19 ms              |
| 99%         | 100 ms        | 99 ms              |

The relationship is nonlinear. Increasing utilization from 90% to 99% increases modeled mean response time tenfold.

This explains why preserving headroom is essential for latency-sensitive databases.

## **2.5 Tail latency under M/M/1 assumptions**

The stationary response-time percentile is:

\\[ R_p=\frac{-\ln(1-p)}{\mu-\lambda} \\]

For the preceding resource at 90% utilization:

\\[ R\_{99}=\frac{4.60517}{100} =46.05\text{ ms} \\]

The mean is only 10 ms, but the modeled P99 is approximately 46 ms.

Real database tail latency may be substantially worse because of correlated arrivals, locks, checkpoints, storage stalls, cache misses and heterogeneous transactions.

## **2.6 M/G/1 queueing model**

Database operations rarely have identical or exponentially distributed service times.

A balance inquiry might require 0.5 ms of CPU, while a reconciliation query might consume seconds.

The M/G/1 model permits a general service-time distribution.

The Pollaczek–Khinchine mean queueing formula is:

\\[ W_q= \frac{\lambda E[S^2]}{2(1-\rho)} \\]

Using the squared coefficient of variation:

\\[ C_s^2=\frac{\operatorname{Var}(S)}{E[S]^2} \\]

We obtain:

\\[ W_q= \frac{\rho S(1+C_s^2)} {2(1-\rho)} \\]

Mean response:

\\[ R=S+W_q \\]

For a mean service time of 1 ms and utilization of 80%:

| Service-time variability | \\(C_s^2\\) | Mean response |
| ------------------------ | ----------- | ------------- |
| Deterministic            | 0           | 3 ms          |
| Exponential              | 1           | 5 ms          |
| High variability         | 4           | 11 ms         |
| Extreme variability      | 9           | 21 ms         |

Low variabilityExponentialHigh variability

01530456020%40%60%80%90%95%

*Illustrative mean response times in milliseconds, with mean service time fixed at 1 ms.*

This provides a mathematical justification for separating long-running analytical workloads from latency-sensitive OLTP traffic.

## **2.7 Amdahl's Law**

If a fraction \\(p\\) of execution can be parallelized across \\(N\\) processors:

\\[ Speedup(N)=\frac{1}{(1-p)+p/N} \\]

If 95% of a workload is parallelizable:

| Processors | Ideal speedup |
| ---------- | ------------- |
| 1          | 1×            |
| 4          | 3.48×         |
| 8          | 5.93×         |
| 16         | 9.14×         |
| 32         | 12.55×        |
| 64         | 15.42×        |
| Infinite   | 20×           |

The serialized fraction limits the maximum possible speedup.

In databases, serialized work may include log coordination, lock management, hot-page latching, centralized metadata operations and other shared structures.

## **2.8 Universal Scalability Law**

The Universal Scalability Law extends the analysis to include contention and coherency costs.

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(N\\): concurrency or scaling units.
- \\(\alpha\\): contention coefficient.
- \\(\beta\\): coherency coefficient.
- \\(C(N)\\): normalized relative capacity.

When \\(\beta>0\\) and the parameters permit an interior maximum:

\\[ N\_{\text{peak}}= \sqrt{\frac{1-\alpha}{\beta}} \\]

For illustrative coefficients \\(\alpha=0.05\\) and \\(\beta=0.002\\):

\\[ N\_{\text{peak}}\approx21.79 \\]

Ideal linear scalingUSL modeled scaling

0204060801481622324864

Beyond the optimal concurrency, adding workers can reduce throughput.

This is retrograde scalability.

The coefficients should be fitted to measured throughput data. They are not universal constants or direct measurements of individual lock waits.

## **2.9 Bottleneck law**

For a workload requiring service from multiple resources:

\\[ X\_{\max}\leq\min_i\left(\frac{C_i}{D_i}\right) \\]

Where \\(C_i\\) is resource capacity and \\(D_i\\) is demand per transaction.

With utilization targets and fixed background workloads:

\\[ X\_{\text{safe}}= \min_i\left( \frac{C_iU_i-F_i}{D_i} \right) \\]

Consider the following illustrative database:

### **Resource-constrained transaction capacity**

CPU**5,000 TPS**

Storage IOPS**8,000 TPS**

Transaction log**3,500 TPS**

Network**12,000 TPS**

Replica apply**6,000 TPS**

Modeled sustainable throughput

# **3,500 TPS**

The transaction log is the limiting resource. Increasing CPU alone will not increase the modeled throughput ceiling.

This linear model is useful for initial capacity estimation. Real service demand can change with concurrency, execution plans, caching and resource contention.

# **3. CPU capacity, scheduler architecture and NUMA**

## **3.1 CPU utilization versus CPU saturation**

Utilization measures how much time CPU resources spend executing work.

Saturation measures the extent to which runnable work must wait for execution.

| Condition                | Utilization          | Saturation             |
| ------------------------ | -------------------- | ---------------------- |
| Idle system              | Low                  | Low                    |
| Healthy busy system      | Moderate/high        | Low                    |
| CPU bottleneck           | High                 | High                   |
| Single-thread bottleneck | Possibly low overall | High locally           |
| Lock bottleneck          | Possibly low         | Primarily lock waits   |
| CPU quota throttling     | May appear moderate  | High relative to quota |

A 32-core database server can experience a serialized CPU bottleneck while total utilization remains below 10%.

## **3.2 SQL Server SQLOS scheduling**

\#chatgpt-mermaid-\_r_4gn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4gn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4gn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4gn\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4gn\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4gn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4gn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4gn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4gn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4gn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4gn\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4gn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4gn\_ p{margin:0;}#chatgpt-mermaid-\_r_4gn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4gn\_ .label text,#chatgpt-mermaid-\_r_4gn\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ .node rect,#chatgpt-mermaid-\_r_4gn\_ .node circle,#chatgpt-mermaid-\_r_4gn\_ .node ellipse,#chatgpt-mermaid-\_r_4gn\_ .node polygon,#chatgpt-mermaid-\_r_4gn\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .rough-node .label text,#chatgpt-mermaid-\_r_4gn\_ .node .label text,#chatgpt-mermaid-\_r_4gn\_ .image-shape .label,#chatgpt-mermaid-\_r_4gn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4gn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .rough-node .label,#chatgpt-mermaid-\_r_4gn\_ .node .label,#chatgpt-mermaid-\_r_4gn\_ .image-shape .label,#chatgpt-mermaid-\_r_4gn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4gn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4gn\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4gn\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4gn\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4gn\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4gn\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4gn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4gn\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4gn\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4gn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4gn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4gn\_ .icon-shape,#chatgpt-mermaid-\_r_4gn\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4gn\_ .icon-shape p,#chatgpt-mermaid-\_r_4gn\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4gn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4gn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4gn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4gn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4gn\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4gn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4gn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4gn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4gn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4gn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4gn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4gn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4gn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .node rect,#chatgpt-mermaid-\_r_4gn\_ .node circle,#chatgpt-mermaid-\_r_4gn\_ .node ellipse,#chatgpt-mermaid-\_r_4gn\_ .node polygon,#chatgpt-mermaid-\_r_4gn\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4gn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4gn\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4gn\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4gn\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4gn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL requestsTasksSQLOS workersRunnable queuesSchedulersLogical processorsSuspended tasksResource available

SQL Server workers move between execution and waiting states.

Important concepts:

| State     | Meaning                                   |
| --------- | ----------------------------------------- |
| Running   | Currently executing                       |
| Runnable  | Ready but waiting for scheduler execution |
| Suspended | Waiting for a resource or event           |

Inspect scheduler pressure:

```sql
SELECT
    scheduler_id,
    cpu_id,
    parent_node_id,
    current_tasks_count,
    runnable_tasks_count,
    current_workers_count,
    active_workers_count,
    work_queue_count,
    pending_disk_io_count,
    load_factor
FROM sys.dm_os_schedulers
WHERE status = 'VISIBLE ONLINE'
ORDER BY runnable_tasks_count DESC;
```

A persistently elevated runnable queue combined with high CPU usage suggests CPU scheduling pressure.

Relevant waits include:

| Wait                  | Interpretation                            |
| --------------------- | ----------------------------------------- |
| `SOS_SCHEDULER_YIELD` | Cooperative scheduler yielding            |
| `THREADPOOL`          | Worker availability pressure              |
| `CXPACKET`            | Parallel execution coordination           |
| `CXCONSUMER`          | Parallel consumer coordination            |
| `LCK_M_*`             | Lock waiting, not directly CPU exhaustion |

A wait type alone does not establish the root cause.

## **3.3 Measure CPU demand per query**

```sql
SELECT TOP (20)
    qs.execution_count,
    qs.total_worker_time / 1000.0
        AS total_cpu_ms,
    qs.total_worker_time / 1000.0
        / NULLIF(qs.execution_count, 0)
        AS avg_cpu_ms,
    qs.total_elapsed_time / 1000.0
        / NULLIF(qs.execution_count, 0)
        AS avg_elapsed_ms,
    SUBSTRING(
        st.text,
        qs.statement_start_offset / 2 + 1,
        (
            CASE qs.statement_end_offset
                WHEN -1 THEN DATALENGTH(st.text)
                ELSE qs.statement_end_offset
            END
            - qs.statement_start_offset
        ) / 2 + 1
    ) AS statement_text
FROM sys.dm_exec_query_stats AS qs
CROSS APPLY sys.dm_exec_sql_text(
    qs.sql_handle
) AS st
ORDER BY qs.total_worker_time DESC;
```

These statistics are associated with cached plans and their lifetimes. For capacity planning, collect interval deltas and use Query Store for longer-term workload history.

Parallel query CPU time can exceed elapsed time because multiple workers execute simultaneously.

## **3.4 PostgreSQL CPU architecture**

PostgreSQL generally uses separate backend processes for client connections, with additional processes for parallel execution and background work.

\#chatgpt-mermaid-\_r_4h8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4h8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4h8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4h8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4h8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4h8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4h8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4h8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4h8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4h8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4h8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4h8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4h8\_ p{margin:0;}#chatgpt-mermaid-\_r_4h8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4h8\_ .label text,#chatgpt-mermaid-\_r_4h8\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ .node rect,#chatgpt-mermaid-\_r_4h8\_ .node circle,#chatgpt-mermaid-\_r_4h8\_ .node ellipse,#chatgpt-mermaid-\_r_4h8\_ .node polygon,#chatgpt-mermaid-\_r_4h8\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .rough-node .label text,#chatgpt-mermaid-\_r_4h8\_ .node .label text,#chatgpt-mermaid-\_r_4h8\_ .image-shape .label,#chatgpt-mermaid-\_r_4h8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4h8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .rough-node .label,#chatgpt-mermaid-\_r_4h8\_ .node .label,#chatgpt-mermaid-\_r_4h8\_ .image-shape .label,#chatgpt-mermaid-\_r_4h8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4h8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4h8\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4h8\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4h8\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4h8\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4h8\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4h8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4h8\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4h8\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4h8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4h8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4h8\_ .icon-shape,#chatgpt-mermaid-\_r_4h8\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4h8\_ .icon-shape p,#chatgpt-mermaid-\_r_4h8\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4h8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4h8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4h8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4h8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4h8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4h8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4h8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4h8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4h8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4h8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4h8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4h8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4h8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .node rect,#chatgpt-mermaid-\_r_4h8\_ .node circle,#chatgpt-mermaid-\_r_4h8\_ .node ellipse,#chatgpt-mermaid-\_r_4h8\_ .node polygon,#chatgpt-mermaid-\_r_4h8\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4h8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4h8\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4h8\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4h8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4h8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application connection poolBackend process 1Backend process 2Backend process NOS schedulerParallel workersAutovacuum workersBackground processesCPU cores

Inspect active backend distribution:

```sql
SELECT
    backend_type,
    state,
    wait_event_type,
    wait_event,
    COUNT(*) AS sessions
FROM pg_stat_activity
GROUP BY
    backend_type,
    state,
    wait_event_type,
    wait_event
ORDER BY sessions DESC;
```

An active backend without a reported wait event is not necessarily consuming CPU at that exact moment.

Combine database telemetry with operating-system measurements.

```bash
pidstat -u -w 1
mpstat -P ALL 1
vmstat 1
```

These commands are Linux-oriented.

With `pg_stat_statements` installed:

```sql
SELECT
    queryid,
    calls,
    total_exec_time,
    mean_exec_time,
    shared_blks_hit,
    shared_blks_read,
    temp_blks_written
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 20;
```

`total_exec_time` is elapsed execution time, not direct CPU service time.

## **3.5 MySQL CPU capacity**

MySQL commonly uses connection-associated execution threads, supplemented by InnoDB background threads.

Depending on deployment, a thread-pool implementation may alter this architecture.

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Threads_connected',
    'Threads_running',
    'Threads_created',
    'Max_used_connections',
    'Questions'
);
```

Statement workload:

```sql
SELECT
    DIGEST_TEXT,
    COUNT_STAR,
    SUM_TIMER_WAIT / 1000000000000
        AS total_elapsed_seconds,
    AVG_TIMER_WAIT / 1000000000
        AS avg_elapsed_ms,
    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT
FROM performance_schema
    .events_statements_summary_by_digest
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

Performance Schema timer values are normalized to picoseconds. Elapsed statement timers must not be interpreted as CPU time.

## **3.6 NUMA architecture**

Non-Uniform Memory Access systems contain multiple processor and memory domains.

Remote memory access can have higher latency and lower effective bandwidth than local access.

Capacity implications:

| Problem                       | Consequence                       |
| ----------------------------- | --------------------------------- |
| Uneven scheduler distribution | Local CPU saturation              |
| Remote memory access          | Higher service demand             |
| Shared cache contention       | Reduced scaling efficiency        |
| Cross-node synchronization    | Increased coherency overhead      |
| Memory bandwidth saturation   | Low benefit from additional cores |

Inspect Linux NUMA topology:

```bash
lscpu
numactl --hardware
numastat
```

SQL Server inspection:

```sql
SELECT
    node_id,
    memory_node_id,
    node_state_desc,
    online_scheduler_count,
    active_worker_count,
    avg_load_balance
FROM sys.dm_os_nodes;
```

SQL Server soft-NUMA scheduler groupings should not automatically be interpreted as separate physical memory domains.

## **3.7 CPU sizing example**

Suppose the workload consists of:

| Operation             | Rate/s | CPU demand | Core equivalents |
| --------------------- | ------ | ---------- | ---------------- |
| Payments              | 4,000  | 2 ms       | 8.0              |
| Balance inquiries     | 8,000  | 0.4 ms     | 3.2              |
| Customer queries      | 2,000  | 0.8 ms     | 1.6              |
| Background processing | —      | —          | 2.0              |
| Total                 |        |            | 14.8             |

At a target utilization of 70%:

\\[ Cores=\left\lceil\frac{14.8}{0.7}\right\rceil=22 \\]

A 24-vCPU configuration could be an initial candidate for benchmarking.

However, vCPUs, physical cores and SMT threads are not interchangeable capacity units. Measure the service demand on the target hardware or service tier.

# **4. Memory capacity and database working sets**

## **4.1 Memory architecture**

Database memory consumption extends beyond the buffer pool.

### **Illustrative 128 GB database server**

80

16

8

8

16

Buffer/cache

80 GB

Query execution

16 GB

Sessions and workers

8 GB

Maintenance and internal structures

8 GB

OS and safety reserve

16 GB

Illustrative accounting allocation, not a recommended engine configuration.

## **4.2 Working set versus database size**

The working set is the subset of database pages actively accessed within a relevant observation window.

A 10 TB database may have a 300 GB active working set.

Conversely, a 500 GB database may regularly scan almost all its data.

Capacity planning must consider:

- Access frequency and locality.
- Active index structures.
- Hot and cold partitions.
- Temporal access patterns.
- Concurrent query execution memory.
- Maintenance working sets.

## **4.3 Cache hit ratio**

\\[ HitRatio= \frac{CacheHits}{CacheHits+CacheMisses} \\]

Suppose an application performs 100,000 page accesses per second.

03K6K9K12K90%95%99%99.9%99.99%

Improving the hit ratio from 99% to 99.9% reduces modeled cache misses by 90%.

However, a cache miss is not necessarily one physical storage operation. Read-ahead, operating-system caching, storage caching and I/O coalescing complicate the relationship.

A high hit ratio can also coexist with inefficient queries that perform millions of unnecessary logical reads.

## **4.4 SQL Server memory capacity**

SQL Server memory includes:

| Component              | Function                                  |
| ---------------------- | ----------------------------------------- |
| Buffer pool            | Cached data and index pages               |
| Plan cache             | Compiled execution plans                  |
| Query workspace        | Sort, hash and other execution memory     |
| Lock manager           | Lock structures                           |
| Columnstore structures | Columnar processing and caching           |
| Versioning structures  | Applicable transaction-version management |
| Other memory clerks    | Internal subsystem allocations            |

Inspect memory clerks:

```sql
SELECT TOP (20)
    type,
    SUM(pages_kb) / 1024.0 AS allocated_mb
FROM sys.dm_os_memory_clerks
GROUP BY type
ORDER BY allocated_mb DESC;
```

Inspect process memory:

```sql
SELECT
    physical_memory_in_use_kb / 1024.0
        AS physical_memory_mb,
    available_commit_limit_kb / 1024.0
        AS available_commit_mb,
    process_physical_memory_low,
    process_virtual_memory_low
FROM sys.dm_os_process_memory;
```

`max server memory` is not a hard limit on every byte allocated by the SQL Server process.

Reserve memory for operating-system requirements and allocations outside the governed memory components.

## **4.5 Memory grants**

Memory-intensive queries may require execution workspace before they can run.

```sql
SELECT
    session_id,
    request_id,
    requested_memory_kb / 1024.0
        AS requested_mb,
    granted_memory_kb / 1024.0
        AS granted_mb,
    used_memory_kb / 1024.0
        AS used_mb,
    max_used_memory_kb / 1024.0
        AS max_used_mb,
    wait_time_ms,
    grant_time,
    dop
FROM sys.dm_exec_query_memory_grants
ORDER BY requested_memory_kb DESC;
```

A simple workspace calculation:

```plaintext
Available workspace:       16 GB
Average grant:            512 MB
Theoretical concurrency:  32 queries
```

This is not a precise SQL Server admission calculation. Resource pools, grant limits, query priorities and dynamic memory management influence actual behavior.

Insufficient grants can cause spills; excessive grants can reduce query concurrency.

## **4.6 PostgreSQL memory architecture**

Important settings:

```ini
shared_buffers = 16GB
work_mem = 16MB
maintenance_work_mem = 1GB
effective_cache_size = 48GB
```

These are illustrative settings, not a configuration prescription.

| Setting                | Meaning                                                |
| ---------------------- | ------------------------------------------------------ |
| `shared_buffers`       | Shared database buffer cache                           |
| `work_mem`             | Base memory budget for applicable execution operations |
| `hash_mem_multiplier`  | Multiplier for applicable hash memory budgets          |
| `maintenance_work_mem` | Memory budget for applicable maintenance operations    |
| `autovacuum_work_mem`  | Autovacuum-specific memory configuration               |
| `effective_cache_size` | Optimizer estimate, not allocated memory               |

### **The work_mem multiplication problem**

Suppose:

```plaintext
100 concurrent queries
4 memory-intensive operations per query
16 MB work_mem
```

A simplified simultaneous allocation scenario is:

\\[ 100\times4\times16=6400\text{ MB} \\]

Parallel workers and hash multipliers can increase demand further.

Not every operation allocates its maximum budget or runs simultaneously. Nevertheless, treating `work_mem` as a per-connection memory cap is incorrect.

Inspect temporary-file generation:

```sql
SELECT
    datname,
    temp_files,
    pg_size_pretty(temp_bytes) AS temp_size,
    stats_reset
FROM pg_stat_database
ORDER BY temp_bytes DESC;
```

Inspect cache activity:

```sql
SELECT
    datname,
    blks_read,
    blks_hit,
    ROUND(
        100.0 * blks_hit /
        NULLIF(blks_hit + blks_read, 0),
        2
    ) AS shared_buffer_hit_pct
FROM pg_stat_database;
```

PostgreSQL buffer reads may be satisfied by the operating-system page cache.

## **4.7 MySQL InnoDB memory architecture**

InnoDB's buffer pool caches data and index pages and manages dirty pages.

Additional memory is required for connection-associated buffers, sorting, joins, temporary tables, Performance Schema and other subsystems.

```sql
SHOW GLOBAL VARIABLES
WHERE Variable_name IN (
    'innodb_buffer_pool_size',
    'max_connections',
    'sort_buffer_size',
    'join_buffer_size',
    'tmp_table_size',
    'temptable_max_ram'
);
```

Inspect buffer pool metrics:

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_buffer_pool_read_requests',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_pages_total',
    'Innodb_buffer_pool_pages_dirty',
    'Innodb_buffer_pool_pages_free',
    'Innodb_buffer_pool_wait_free'
);
```

For memory instrumentation:

```sql
SELECT
    EVENT_NAME,
    CURRENT_NUMBER_OF_BYTES_USED,
    HIGH_NUMBER_OF_BYTES_USED
FROM performance_schema
    .memory_summary_global_by_event_name
ORDER BY CURRENT_NUMBER_OF_BYTES_USED DESC
LIMIT 20;
```

Instrumentation coverage depends on configuration and implementation.

## **4.8 Memory sizing model**

A useful planning approximation:

\\[ M\_{\text{total}}= M\_{\text{cache}}+ M\_{\text{execution}}+ M\_{\text{sessions}}+ M\_{\text{maintenance}}+ M\_{\text{internal}}+ M\_{\text{OS}}+ M\_{\text{reserve}} \\]

Do not calculate memory solely as a fixed percentage of database size.

Memory sizing should be validated using cache-miss behavior, spill rates, memory pressure, throughput and latency under realistic concurrency.

# **5. Storage capacity, IOPS, throughput and transaction logs**

## **5.1 Storage performance dimensions**

| Dimension      | Meaning                          |
| -------------- | -------------------------------- |
| Capacity       | Total bytes available            |
| IOPS           | I/O operations per second        |
| Throughput     | Bytes transferred per second     |
| Latency        | Time required for an I/O         |
| Queue depth    | Outstanding I/O operations       |
| Durability     | Persistence guarantees           |
| Burst capacity | Temporary additional performance |

A storage device can have sufficient free space but insufficient IOPS.

## **5.2 IOPS and throughput**

\\[ Throughput=IOPS\times AverageIOSize \\]

For 20,000 IOPS:

| Average I/O size | Throughput   |
| ---------------- | ------------ |
| 4 KiB            | 78.125 MiB/s |
| 8 KiB            | 156.25 MiB/s |
| 16 KiB           | 312.5 MiB/s  |
| 64 KiB           | 1,250 MiB/s  |

A storage service may enforce both IOPS and throughput limits.

The first limit reached determines effective capacity.

## **5.3 Storage performance envelope**

### **Storage capacity calculator**

Provisioned IOPS**20,000**

Throughput limit**500 MiB/s**

Average I/O size

4 KiB8 KiB16 KiB64 KiB

Effective IOPS ceiling

# **20,000**

Effective throughput

# **156.3 MiB/s**

**Limiting resource:** IOPS

Theoretical envelope excluding latency, workload variability and other storage limits.

## **5.4 Queue depth and storage latency**

Applying Little's Law:

\\[ QD=IOPS\times Latency \\]

At 20,000 IOPS and average latency of 2 ms:

\\[ QD=20000\times0.002=40 \\]

Approximately 40 I/O operations are outstanding on average.

Increasing queue depth can improve device utilization up to a point, but excessive queueing increases latency.

## **5.5 SQL Server file-level I/O diagnostics**

```sql
SELECT
    DB_NAME(v.database_id) AS database_name,
    f.name AS logical_file,
    f.type_desc,
    v.num_of_reads,
    v.num_of_writes,
    v.io_stall_read_ms /
        NULLIF(1.0 * v.num_of_reads, 0)
        AS avg_read_latency_ms,
    v.io_stall_write_ms /
        NULLIF(1.0 * v.num_of_writes, 0)
        AS avg_write_latency_ms,
    v.num_of_bytes_read / 1048576.0
        AS total_read_mib,
    v.num_of_bytes_written / 1048576.0
        AS total_written_mib
FROM sys.dm_io_virtual_file_stats(NULL, NULL) AS v
JOIN sys.master_files AS f
    ON f.database_id = v.database_id
   AND f.file_id = v.file_id;
```

Collect two snapshots separated by a known interval.

\\[ IOPS= \frac{\Delta Reads+\Delta Writes}{\Delta t} \\]

\\[ WriteLatency= \frac{\Delta WriteStall}{\Delta Writes} \\]

Lifetime averages can conceal recent storage degradation.

## **5.6 PostgreSQL storage diagnostics**

```sql
SELECT *
FROM pg_stat_io;
```

PostgreSQL's I/O statistics can distinguish backend types, I/O contexts and applicable I/O operations.

The available columns and units vary by PostgreSQL version.

Combine with:

```bash
iostat -xz 1
```

Important operating-system measurements include read/write IOPS, throughput, average request latency and queue depth.

On parallel devices, a reported device utilization percentage is not always a reliable indicator of remaining capacity.

## **5.7 MySQL storage diagnostics**

```sql
SELECT
    FILE_NAME,
    COUNT_READ,
    COUNT_WRITE,
    SUM_NUMBER_OF_BYTES_READ,
    SUM_NUMBER_OF_BYTES_WRITE,
    SUM_TIMER_READ,
    SUM_TIMER_WRITE
FROM performance_schema.file_summary_by_instance
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 20;
```

Use interval deltas and correlate with InnoDB buffer-pool behavior, dirty-page flushing, redo activity and foreground latency.

## **5.8 Transaction log throughput**

The transaction log can be the limiting resource even when data-file I/O remains healthy.

\\[ LogRate= TPS\times LogBytesPerTransaction \\]

Suppose:

```plaintext
Transaction rate:  8,000 TPS
Log per operation: 6 KiB
```

\\[ LogRate=46.875\text{ MiB/s} \\]

If maintenance adds another 30 MiB/s:

\\[ TotalLogRate=76.875\text{ MiB/s} \\]

Capacity must include both production and maintenance demand.

## **5.9 Group commit**

Multiple transactions may share a durable log flush.

A simplified upper-bound model:

\\[ TPS\_{\text{flush}}\approx \frac{AverageGroupSize}{FlushLatency} \\]

If a flush takes 2 ms and contains 20 transactions:

\\[ TPS\_{\text{flush}}\approx10000 \\]

Actual throughput also depends on log generation, concurrency, batching behavior, storage bandwidth and replication acknowledgment requirements.

Do not weaken durability settings merely to improve benchmark results for a financial ledger.

## **5.10 Log and WAL retention capacity**

A conservative retention estimate:

\\[ RequiredLogSpace= GenerationRate\times RetentionDuration \\]

At 100 MB/s for a two-hour replica outage:

\\[ 100\times7200=720000\text{ MB} \\]

Approximately 720 GB in decimal units.

| Engine     | Retention mechanisms to investigate                    |
| ---------- | ------------------------------------------------------ |
| SQL Server | Active transactions, log backups, AG replicas          |
| PostgreSQL | Replication slots, archiving, WAL retention            |
| MySQL      | Binary log retention, undo history, redo configuration |

MySQL redo, binary logs and undo are distinct structures. Their capacity and retention requirements must be calculated separately.

## **5.11 Temporary storage capacity**

Temporary storage is required by workloads including:

| SQL Server                       | PostgreSQL                | MySQL                            |
| -------------------------------- | ------------------------- | -------------------------------- |
| TempDB worktables                | Temporary execution files | Internal temporary tables        |
| Sort/hash spills                 | Sort/hash spills          | Sort and temporary-file activity |
| Version storage where applicable | Temporary relations       | Temporary tablespaces            |
| Integrity and maintenance work   | Index construction        | Online DDL and table rebuilds    |

A conservative budget:

\\[ TempCapacity\geq ConcurrentSpills+ MaintenanceScratch+ OtherTemporaryDemand+ Reserve \\]

Use observed peak simultaneous consumption rather than simply adding unrelated historical maxima without understanding workload overlap.

# **6. Connection capacity, network and replication**

## **6.1 Connections are not throughput**

Increasing the number of database connections does not automatically increase transaction throughput.

0 TPS2.5K TPS5K TPS7.5K TPS10K TPS102550100150200300500

At low concurrency, adding connections may increase resource utilization.

Beyond the saturation point, additional connections can introduce scheduling overhead, memory pressure, lock contention and longer queues.

## **6.2 Connection pool sizing**

Suppose an application performs 6,000 database operations per second and each operation holds a connection for an average of 15 ms.

\\[ L=6000\times0.015=90 \\]

Average connection occupancy is approximately 90.

A pool of 90 connections would not necessarily provide sufficient headroom for burst traffic.

The correct pool size must be established through workload measurements and latency objectives.

## **6.3 Distributed connection pool multiplication**

Consider a Kubernetes application:

| Parameter                      | Value |
| ------------------------------ | ----- |
| Application replicas           | 20    |
| Maximum pool size per replica  | 100   |
| Separate pools per replica     | 2     |
| Potential database connections | 4,000 |

A default pool setting can become dangerous when multiplied across many application instances.

\#chatgpt-mermaid-\_r_4mf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4mf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4mf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4mf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4mf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4mf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4mf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4mf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4mf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4mf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4mf\_ p{margin:0;}#chatgpt-mermaid-\_r_4mf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4mf\_ .label text,#chatgpt-mermaid-\_r_4mf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ .node rect,#chatgpt-mermaid-\_r_4mf\_ .node circle,#chatgpt-mermaid-\_r_4mf\_ .node ellipse,#chatgpt-mermaid-\_r_4mf\_ .node polygon,#chatgpt-mermaid-\_r_4mf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .rough-node .label text,#chatgpt-mermaid-\_r_4mf\_ .node .label text,#chatgpt-mermaid-\_r_4mf\_ .image-shape .label,#chatgpt-mermaid-\_r_4mf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4mf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .rough-node .label,#chatgpt-mermaid-\_r_4mf\_ .node .label,#chatgpt-mermaid-\_r_4mf\_ .image-shape .label,#chatgpt-mermaid-\_r_4mf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4mf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4mf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4mf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4mf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4mf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4mf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4mf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4mf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4mf\_ .icon-shape,#chatgpt-mermaid-\_r_4mf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4mf\_ .icon-shape p,#chatgpt-mermaid-\_r_4mf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4mf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4mf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4mf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4mf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4mf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4mf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4mf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4mf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4mf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4mf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4mf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4mf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4mf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4mf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .node rect,#chatgpt-mermaid-\_r_4mf\_ .node circle,#chatgpt-mermaid-\_r_4mf\_ .node ellipse,#chatgpt-mermaid-\_r_4mf\_ .node polygon,#chatgpt-mermaid-\_r_4mf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4mf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4mf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4mf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4mf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application autoscalerMore application replicasMore connection poolsMore database sessionsDatabase resource pressureSlower application requests

This can create a feedback loop in which application autoscaling worsens database saturation.

## **6.4 C# connection pooling and bounded concurrency**

A simplified application-level concurrency gate:

```csharp
using System.Threading;

public sealed class DatabaseConcurrencyGate
{
    private readonly SemaphoreSlim _gate;

    public DatabaseConcurrencyGate(int maxConcurrency)
    {
        _gate = new SemaphoreSlim(
            maxConcurrency,
            maxConcurrency);
    }

    public async Task<T> ExecuteAsync<T>(
        Func<CancellationToken, Task<T>> operation,
        CancellationToken cancellationToken)
    {
        await _gate.WaitAsync(cancellationToken);

        try
        {
            return await operation(cancellationToken);
        }
        finally
        {
            _gate.Release();
        }
    }
}
```

The gate limits concurrent work within one application process.

Production designs also require bounded request queues, acquisition deadlines, backpressure, overload rejection and coordination across application instances.

A semaphore alone does not provide a global database concurrency limit.

## **6.5 Bandwidth-delay product**

\\[ BDP=Bandwidth\times RTT \\]

For a 1 Gbit/s link with an 80 ms round-trip time:

\\[ BDP=1000000000\times0.08 =80000000\text{ bits} \\]

Approximately 10 MB of data must be in flight to utilize the link fully under idealized conditions.

This matters for:

- Cross-region replication.
- Backup uploads.
- Restore downloads.
- Distributed queries.
- Large result-set transfers.

## **6.6 Replication capacity pipeline**

Illustrative apply backlog growth: 30 MB/s. Durable receipt may remain healthy while applied-state freshness deteriorates.

The pipeline capacity is limited by its slowest stage.

\\[ ReplicationCapacity= \min(C\_{\text{transport}},C\_{\text{flush}},C\_{\text{apply}}) \\]

For each stage:

\\[ Backlog(t)= \max(0,B_0+(Generation-Processing)t) \\]

Model transport and apply backlogs independently because they have different implications for durability, RPO, read freshness and promotion readiness.

## **6.7 Engine-specific replication monitoring**

SQL Server:

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    synchronization_state_desc,
    synchronization_health_desc,
    log_send_queue_size,
    log_send_rate,
    redo_queue_size,
    redo_rate
FROM sys.dm_hadr_database_replica_states;
```

PostgreSQL:

```sql
SELECT
    application_name,
    state,
    sync_state,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(), write_lsn
    ) AS write_gap_bytes,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(), flush_lsn
    ) AS flush_gap_bytes,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(), replay_lsn
    ) AS replay_gap_bytes
FROM pg_stat_replication;
```

Run the PostgreSQL query on the primary.

MySQL:

```sql
SHOW REPLICA STATUS\G
```

```sql
SELECT *
FROM performance_schema
    .replication_applier_status_by_worker;
```

MySQL's replication architecture requires transaction-aware analysis. Binary-log byte volume does not necessarily represent equivalent replica execution cost.

# **7. Database growth forecasting and time-to-exhaustion**

## **7.1 Capacity forecasting architecture**

\#chatgpt-mermaid-\_r_4ng\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ng\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ng\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ng\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4ng\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ng\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ng\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ng\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ng\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ng\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ng\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ng\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ng\_ p{margin:0;}#chatgpt-mermaid-\_r_4ng\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4ng\_ .label text,#chatgpt-mermaid-\_r_4ng\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ .node rect,#chatgpt-mermaid-\_r_4ng\_ .node circle,#chatgpt-mermaid-\_r_4ng\_ .node ellipse,#chatgpt-mermaid-\_r_4ng\_ .node polygon,#chatgpt-mermaid-\_r_4ng\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .rough-node .label text,#chatgpt-mermaid-\_r_4ng\_ .node .label text,#chatgpt-mermaid-\_r_4ng\_ .image-shape .label,#chatgpt-mermaid-\_r_4ng\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4ng\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .rough-node .label,#chatgpt-mermaid-\_r_4ng\_ .node .label,#chatgpt-mermaid-\_r_4ng\_ .image-shape .label,#chatgpt-mermaid-\_r_4ng\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4ng\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4ng\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ng\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ng\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4ng\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ng\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ng\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ng\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4ng\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4ng\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ng\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4ng\_ .icon-shape,#chatgpt-mermaid-\_r_4ng\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ng\_ .icon-shape p,#chatgpt-mermaid-\_r_4ng\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4ng\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4ng\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ng\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4ng\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4ng\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ng\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ng\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ng\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ng\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ng\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ng\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ng\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ng\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ng\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4ng\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4ng\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .node rect,#chatgpt-mermaid-\_r_4ng\_ .node circle,#chatgpt-mermaid-\_r_4ng\_ .node ellipse,#chatgpt-mermaid-\_r_4ng\_ .node polygon,#chatgpt-mermaid-\_r_4ng\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ng\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4ng\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4ng\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4ng\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ng\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Historical telemetryClean and normalizeBusiness growthassumptionsSettlement calendarTrend estimationSeasonality estimationPeak workload modelingDemand forecastPrediction uncertaintyCapacity exhaustion forecastScaling decision

A forecast should include both the expected value and uncertainty.

## **7.2 Linear growth**

A simple linear regression model:

\\(\hat{y} = b_0 + b_1x\\)

\\(\hat{y} = \text{8.49} - \text{0.54}x\\)

Estimated intercept · R-squared = 0.72

Fit

InterceptThrough origin

Focus

DataLinePredictionsResiduals

Generate new data

Drag a point to refit the line.

2468102468PredictorResponse

Give feedback

The slope \\(b_1\\) estimates the rate of growth per observation interval.

\\[ b_1= \frac{\sum_i(x_i-\bar{x})(y_i-\bar{y})} {\sum_i(x_i-\bar{x})^2} \\]

\\[ b_0=\bar{y}-b_1\bar{x} \\]

Consider monthly database storage observations:

| Month | Used storage |
| ----- | ------------ |
| 0     | 400 GB       |
| 1     | 430 GB       |
| 2     | 460 GB       |
| 3     | 490 GB       |
| 4     | 520 GB       |
| 5     | 550 GB       |

The fitted growth rate is 30 GB/month.

If the operational capacity threshold is 800 GB:

\\[ T=\frac{800-550}{30}=8.33\text{ months} \\]

## **7.3 Time-to-exhaustion calculator**

### **Database storage exhaustion forecast**

Current usage**550 GB**

Provisioned capacity**1000 GB**

Protected reserve**20%**

Monthly growth**30 GB**

Operational threshold

# **800 GB**

Remaining usable headroom

# **250 GB**

Time to operational threshold

# **8.33 months**

Deterministic linear forecast. Does not include seasonal growth, sudden retention changes or uncertainty.

## **7.4 Compound growth**

Some workloads grow proportionally rather than linearly.

\\[ D(t)=D_0(1+r)^t \\]

Time to threshold:

\\[ t= \frac{\ln(D\_{\max}/D_0)} {\ln(1+r)} \\]

For 500 GB initial storage, 1,000 GB threshold and 5% monthly growth:

\\[ t\approx14.21\text{ months} \\]

Linear and compound forecasts can diverge substantially over long periods.

## **7.5 Exponential smoothing**

Simple exponential smoothing estimates the current demand level:

\\[ F\_{t+1}=\alpha Y_t+(1-\alpha)F_t \\]

Where \\(\alpha\\) controls sensitivity to recent observations.

For observations 100, 120, 140, 200 and \\(\alpha=0.3\\):

| Observation | Smoothed level |
| ----------- | -------------- |
| 100         | 100            |
| 120         | 106            |
| 140         | 116.2          |
| 200         | 141.34         |

Simple smoothing does not explicitly model a persistent trend.

Holt's method adds trend estimation, while Holt-Winters methods incorporate seasonality.

## **7.6 Seasonality**

Banking workloads often contain multiple seasonal patterns:

0 TPS2.5K TPS5K TPS7.5K TPS10K TPS00:0002:0004:0006:0008:0010:0012:0014:0016:0018:0020:0022:00

Daily seasonality alone may not capture:

| Event                 | Capacity implication          |
| --------------------- | ----------------------------- |
| Salary crediting      | Transaction spikes            |
| Month-end closing     | Reporting and reconciliation  |
| Quarter-end closing   | Extended analytical workloads |
| Public holidays       | Shifted settlement patterns   |
| Promotional campaigns | Unusual arrival rates         |
| Regulatory reporting  | Large extraction workloads    |

Use business-calendar features in addition to historical metrics.

## **7.7 Percentile forecasting**

Forecasting average CPU demand is insufficient for admission decisions.

Suppose a database has:

```plaintext
Mean CPU utilization: 45%
P95 CPU utilization:  72%
P99 CPU utilization:  91%
```

A maintenance job requiring an additional 20% CPU may appear safe under the mean but exceed capacity during peak intervals.

Use forecast distributions, time-aligned workload overlap and uncertainty-aware resource budgets.

Do not assume that the sum of two independent P99 measurements equals the P99 of their combined workload.

## **7.8 Prediction intervals**

For ordinary least-squares regression, under standard independent, homoscedastic normal-error assumptions:

\\[ \hat y(x\_\*)\pm t\_{1-\alpha/2,n-2}s \sqrt{ 1+\frac1n+ \frac{(x\_\*-\bar{x})^2} {\sum_i(x_i-\bar{x})^2} } \\]

The prediction interval estimates uncertainty for a future observation.

It differs from a confidence interval for the estimated mean trend.

450600750900JanFebMarAprMayJunJulAug

*Illustrative forecast in GB. The shaded uncertainty values are synthetic, not fitted statistical intervals.*

Capacity procurement should consider the upper forecast bound, implementation lead time and safety reserve.

## **7.9 Forecast validation**

Use chronological backtesting rather than random train/test splitting.

```plaintext
Train: January–June
Validate: July

Train: January–July
Validate: August

Train: January–August
Validate: September
```

Common evaluation metrics:

\\[ MAE=\frac1n\sum|y_i-\hat y_i| \\]

\\[ RMSE=\sqrt{\frac1n\sum(y_i-\hat y_i)^2} \\]

For capacity engineering, underprediction can be more expensive than overprediction. An asymmetric loss function may therefore be appropriate.

# **8. Reliability-aware capacity: N+1, failover, backup and maintenance**

## **8.1 N+1 capacity**

N+1 architecture provides an additional capacity unit beyond the number required to serve the workload.

Suppose three active, interchangeable nodes can each sustainably process 4,000 TPS.

Normal capacity:

\\[ 3\times4000=12000\text{ TPS} \\]

Capacity after one node fails:

\\[ 2\times4000=8000\text{ TPS} \\]

Normal operation

**Node 1**

4,000 TPS

**Node 2**

4,000 TPS

**Node 3**

4,000 TPS

## **12,000 TPS**

After one node failure

**Node 1**

4,000 TPS

**Node 2**

4,000 TPS

**Node 3**

Unavailable

## **8,000 TPS**

If the business requires 9,000 TPS during failure, this architecture is insufficient despite having 12,000 TPS during normal operation.

The additive model applies only when workload can be distributed across surviving capacity units.

It must not be applied directly to a single-writer SQL Server AG or PostgreSQL primary/standby topology.

## **8.2 Failover utilization**

For \\(N\\) equally loaded active nodes with one failure:

\\[ U\_{\text{failure}}= U\_{\text{normal}}\frac{N}{N-1} \\]

| Active nodes | Normal utilization | After one failure |
| ------------ | ------------------ | ----------------- |
| 2            | 50%                | 100%              |
| 3            | 50%                | 75%               |
| 4            | 50%                | 66.7%             |
| 5            | 50%                | 62.5%             |

For a three-node system with a post-failure utilization target of 75%:

\\[ U\_{\text{normal}}\leq 0.75\frac23=0.50 \\]

Normal utilization should remain at or below 50% under the simplified balanced-node model.

## **8.3 Primary/standby capacity**

A standby must support the workload that will be assigned to it after promotion.

\#chatgpt-mermaid-\_r_4pi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4pi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4pi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4pi\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4pi\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4pi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4pi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4pi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4pi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4pi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4pi\_ p{margin:0;}#chatgpt-mermaid-\_r_4pi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4pi\_ .label text,#chatgpt-mermaid-\_r_4pi\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .node rect,#chatgpt-mermaid-\_r_4pi\_ .node circle,#chatgpt-mermaid-\_r_4pi\_ .node ellipse,#chatgpt-mermaid-\_r_4pi\_ .node polygon,#chatgpt-mermaid-\_r_4pi\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .rough-node .label text,#chatgpt-mermaid-\_r_4pi\_ .node .label text,#chatgpt-mermaid-\_r_4pi\_ .image-shape .label,#chatgpt-mermaid-\_r_4pi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4pi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .rough-node .label,#chatgpt-mermaid-\_r_4pi\_ .node .label,#chatgpt-mermaid-\_r_4pi\_ .image-shape .label,#chatgpt-mermaid-\_r_4pi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4pi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4pi\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4pi\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4pi\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4pi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4pi\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4pi\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4pi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4pi\_ .icon-shape,#chatgpt-mermaid-\_r_4pi\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4pi\_ .icon-shape p,#chatgpt-mermaid-\_r_4pi\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4pi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4pi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4pi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4pi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4pi\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4pi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4pi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4pi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4pi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .node rect,#chatgpt-mermaid-\_r_4pi\_ .node circle,#chatgpt-mermaid-\_r_4pi\_ .node ellipse,#chatgpt-mermaid-\_r_4pi\_ .node polygon,#chatgpt-mermaid-\_r_4pi\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4pi\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4pi\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4pi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking applicationsPrimary databaseHA standbyDR standbyReplicationRegional replicationFailoverRegional disaster

A small standby may be sufficient to replay the primary's log but insufficient to execute its foreground workload.

Promotion eligibility must consider:

| Dimension   | Requirement                               |
| ----------- | ----------------------------------------- |
| Data state  | Required durable and applied progress     |
| CPU         | Peak foreground processing                |
| Memory      | Active working set and query execution    |
| Storage     | Data I/O and log throughput               |
| Connections | Full application connection demand        |
| Network     | Client traffic and downstream replication |
| Recovery    | Required recovery duration                |

## **8.4 Cold-cache failover**

Immediately after promotion, a standby may not have the same cache contents as the former primary.

Consequences include:

- Increased physical reads.
- Higher storage latency.
- Plan compilation and initialization overhead.
- Connection establishment bursts.
- Temporary throughput degradation.

Failover capacity should be validated during the transition period, not merely after the new primary reaches a warmed steady state.

## **8.5 Regional disaster capacity**

Suppose Region A serves 70% of traffic and Region B serves 30%.

During loss of Region A, Region B may need to absorb the full workload.

| Capacity                 | Region A   | Region B   |
| ------------------------ | ---------- | ---------- |
| Normal workload          | 7,000 TPS  | 3,000 TPS  |
| Sustainable capacity     | 10,000 TPS | 5,000 TPS  |
| Required after loss of A | —          | 10,000 TPS |

Region B has a 5,000 TPS deficit.

Possible solutions include pre-provisioned capacity, tested scale-up procedures, traffic prioritization and temporary suspension of noncritical workloads.

Autoscaling is only a valid recovery strategy if its actual completion time fits the RTO.

## **8.6 Backup capacity**

\\[ BackupTime\geq \frac{BackupBytes}{EffectiveBackupRate} \\]

A 4 TB decimal backup at an effective 400 MB/s:

\\[ T=\frac{4000000}{400}=10000s \\]

Approximately 2 hours and 47 minutes.

The effective rate is constrained by source reads, compression CPU, destination writes and network throughput.

## **8.7 Restore capacity**

Restore engineering is more important than backup speed alone.

A conservative sequential recovery model:

\\[ RTO\_{\text{actual}}= T\_{\text{provision}}+ T\_{\text{restore}}+ T\_{\text{replay}}+ T\_{\text{validation}}+ T\_{\text{routing}} \\]

Example:

| Recovery stage           | Duration |
| ------------------------ | -------- |
| Provision infrastructure | 10 min   |
| Restore data             | 120 min  |
| Replay logs              | 30 min   |
| Financial validation     | 20 min   |
| Traffic routing          | 5 min    |
| Total                    | 185 min  |

A three-hour RTO would not be satisfied.

Some stages may overlap, but that overlap must be demonstrated rather than assumed.

## **8.8 Maintenance capacity integration**

Lesson 38 established:

\\[ Budget_r=Capacity_r-Foreground_r-Reserve_r \\]

Lesson 39 extends foreground demand from a current observation to a workload forecast.

A conservative admission rule is:

\\[ Foreground\_{\text{admission}}= \max(Foreground\_{\text{observed}}, Foreground\_{\text{forecast}}) \\]

This prevents an optimistic forecast from overriding already-observed resource pressure.

The actual BankDBRE v0.7 implementation reuses the v0.6 maintenance policy to apply this rule to CPU and I/O.

# **9. Capacity observability and diagnostics**

## **9.1 USE and RED methodologies**

The USE method evaluates resources through:

| Signal      | Meaning                                  |
| ----------- | ---------------------------------------- |
| Utilization | Fraction of resource capacity consumed   |
| Saturation  | Additional work waiting for the resource |
| Errors      | Resource failures or rejected operations |

The RED method evaluates services through rate, errors and duration.

A DBRE capacity platform should combine both.

## **9.2 Unified capacity dashboard**

**BankDBRE capacity dashboard**

Illustrative telemetry

Business throughput

# **6,800 TPS**

Target capacity: 8,000 TPS

Payment P99

# **82 ms**

SLO: 100 ms

CPU

68%

Operational target: 75%

Memory

72%

Operational target: 85%

Data IOPS

61%

Operational target: 80%

Log throughput

87%

Operational target: 80%

Connections

54%

Operational target: 80%

Replica apply

92%

Operational target: 80%

Storage headroom

# **28 days**

Failover capacity deficit

# **1,800 TPS**

This is a proposed dashboard design using synthetic values, not telemetry from a deployed BankDBRE environment.

## **9.3 Normalized metrics**

| Proposed metric                      | Unit                 |
| ------------------------------------ | -------------------- |
| `bankdb_cpu_used_cores`              | CPU-core equivalents |
| `bankdb_cpu_capacity_cores`          | Cores                |
| `bankdb_storage_iops`                | Operations/s         |
| `bankdb_storage_iops_limit`          | Operations/s         |
| `bankdb_log_generation_bytes_total`  | Bytes                |
| `bankdb_storage_used_bytes`          | Bytes                |
| `bankdb_storage_capacity_bytes`      | Bytes                |
| `bankdb_connection_pool_in_use`      | Connections          |
| `bankdb_replication_backlog_bytes`   | Bytes                |
| `bankdb_capacity_safe_tps`           | Transactions/s       |
| `bankdb_capacity_failover_tps`       | Transactions/s       |
| `bankdb_capacity_exhaustion_seconds` | Seconds              |

These names define a proposed exporter contract, not native metrics shared by all engines.

## **9.4 Prometheus examples**

CPU utilization:

```promql
bankdb_cpu_used_cores
/
bankdb_cpu_capacity_cores
```

Log generation:

```promql
rate(
  bankdb_log_generation_bytes_total[5m]
)
```

Payment P99:

```promql
histogram_quantile(
  0.99,
  sum by (le, service) (
    rate(bank_payment_duration_seconds_bucket[5m])
  )
)
```

Storage forecast:

```promql
predict_linear(
  bankdb_storage_used_bytes[14d],
  30 * 24 * 3600
)
```

Compare the result with the operational capacity threshold.

`predict_linear` is a linear trend estimate, not a seasonal forecast or statistical prediction interval.

## **9.5 Example capacity alert**

```yaml
groups:
  - name: bankdb-capacity
    rules:
      - alert: DatabaseStorageExhaustionForecast
        expr: |
          predict_linear(
            bankdb_storage_used_bytes[14d],
            30 * 24 * 3600
          )
          >
          0.8 * bankdb_storage_capacity_bytes
        for: 1h
        labels:
          severity: warning
        annotations:
          summary: >
            Database storage may exceed its
            operational threshold within 30 days.
```

The 80% threshold and 30-day horizon are illustrative policy choices.

A production alert should consider telemetry completeness, forecast quality, provisioning lead time and storage-specific behavior.

## **9.6 Capacity bottleneck correlation**

| Observed condition                    | Likely investigation                |
| ------------------------------------- | ----------------------------------- |
| CPU high, runnable queues growing     | CPU saturation                      |
| CPU low, log flush latency high       | Log storage                         |
| High physical reads and cache misses  | Working-set pressure                |
| High spill activity                   | Execution memory or query plans     |
| High connection count, low throughput | Excessive concurrency               |
| High replica apply backlog            | Replica execution capacity          |
| Growing WAL or undo retention         | Cleanup or retention horizons       |
| Low CPU and I/O, high lock waits      | Transaction contention              |
| Throughput flat, latency rising       | Saturation or serialized bottleneck |

# **10. Load testing, stress testing and scalability measurement**

## **10.1 Types of capacity experiments**

| Test                  | Objective                                       |
| --------------------- | ----------------------------------------------- |
| Baseline              | Establish reference performance                 |
| Load test             | Validate expected production demand             |
| Stress test           | Identify overload behavior                      |
| Saturation test       | Locate throughput ceiling                       |
| Spike test            | Evaluate sudden arrival-rate increases          |
| Soak test             | Detect long-term resource accumulation          |
| Failover load test    | Validate surviving capacity                     |
| Maintenance load test | Validate resource overlap                       |
| Recovery load test    | Measure restoration under realistic constraints |

## **10.2 Open-loop versus closed-loop load**

### **Closed-loop**

Each worker submits a new operation after its previous operation completes.

```plaintext
Request → Response → Think time → Next request
```

When the system slows down, the generated arrival rate often decreases automatically.

### **Open-loop**

Requests are scheduled independently of previous response completion.

```plaintext
Arrival schedule → Request queue → Database
```

Open-loop testing can reveal queue accumulation that a closed-loop workload hides.

Both models are useful, but they answer different questions.

## **10.3 Coordinated omission**

Coordinated omission occurs when a load generator fails to measure delays associated with requests that should have arrived while the system was stalled.

For example:

```plaintext
Intended rate: 1,000 requests/s
Database stall: 5 seconds
```

An open arrival schedule would generate approximately 5,000 arrivals during the stall.

A single synchronous worker may record only one slow request.

This can substantially understate tail latency.

Use scheduled arrival timestamps, appropriate histogram recording and explicit accounting for dropped or unsubmitted work.

## **10.4 Saturation curve**

Completed TPSOffered TPS

03.5K7K10.5K14K1k2k4k6k8k10k12k

0 ms700 ms1.4K ms2.1K ms2.8K ms1k2k4k6k8k10k12k

These are synthetic saturation curves.

If the payment SLO is P99 ≤ 100 ms, the highest observed compliant load in this example is 6,000 offered TPS, not the maximum completed throughput of 8,100 TPS.

The exact sustainable boundary would require additional tests between 6,000 and 8,000 TPS.

## **10.5 Benchmark methodology**

A defensible database benchmark should control:

| Variable         | Requirement                              |
| ---------------- | ---------------------------------------- |
| Hardware         | Record CPU, memory and storage           |
| Database version | Record exact build                       |
| Configuration    | Preserve settings                        |
| Dataset          | Preserve size, skew and distribution     |
| Cache state      | Distinguish cold and warm                |
| Workload         | Preserve operation mix                   |
| Durability       | Preserve commit guarantees               |
| Isolation        | Preserve transactional semantics         |
| Replication      | Preserve acknowledgment configuration    |
| Warm-up          | Exclude initialization where appropriate |
| Measurement      | Use stable observation intervals         |
| Repetition       | Report variation across runs             |
| Correctness      | Validate business invariants             |

## **10.6 Benchmark tools**

| Tool                     | Application                                                 |
| ------------------------ | ----------------------------------------------------------- |
| HammerDB                 | SQL Server, PostgreSQL, MySQL and other database benchmarks |
| pgbench                  | PostgreSQL transactional workloads                          |
| sysbench                 | MySQL and applicable database workloads                     |
| BenchBase                | Extensible relational database benchmarking                 |
| k6                       | Application/API load                                        |
| fio                      | Storage subsystem benchmarking                              |
| Custom Python/C# harness | Domain-specific financial workloads                         |

Generic database benchmarks do not automatically represent banking production workloads.

A payment benchmark should preserve idempotency, transaction boundaries, account contention and double-entry correctness.

## **10.7 Benchmark evidence schema**

```json
{
  "run_id": "capacity-run-001",
  "engine": "postgresql",
  "workload": "payment-posting",
  "offered_tps": 6000,
  "completed_tps": 5950,
  "p99_ms": 42,
  "error_rate": 0.0001,
  "cpu_pct": 71,
  "log_mb_s": 48,
  "replica_backlog_mb": 120,
  "correctness_verified": true,
  "measurement_kind": "illustrative"
}
```

A production evidence record should additionally contain environment identifiers, measurement duration, exact configuration, workload version and raw measurement references.

# **11. Scaling architecture and Azure capacity economics**

## **11.1 Vertical scaling**

Vertical scaling increases resources available to a database instance.

```plaintext
8 vCPU / 32 GB
        ↓
16 vCPU / 64 GB
        ↓
32 vCPU / 128 GB
```

Advantages include relatively limited application changes and preservation of existing transaction boundaries.

Limitations include serialized bottlenecks, service-tier ceilings, larger failure domains and diminishing returns.

## **11.2 Horizontal scaling**

Horizontal scaling distributes workload across additional capacity units.

Horizontal scaling introduces routing, distributed consistency, cross-shard transactions, data movement and operational complexity.

## **11.3 Partitioning versus sharding**

| Strategy           | Capacity effect                                      |
| ------------------ | ---------------------------------------------------- |
| Table partitioning | Improves applicable pruning and lifecycle operations |
| Index partitioning | Enables applicable partition-level maintenance       |
| Read replicas      | Distribute eligible read workloads                   |
| Sharding           | Distributes data and write workload                  |
| Caching            | Reduces database demand                              |
| Archiving          | Reduces active data and maintenance requirements     |
| Query optimization | Reduces resource demand per operation                |

Table partitioning within one database does not inherently create additional CPU or storage bandwidth.

## **11.4 Scaling decision matrix**

| Bottleneck                       | Preferred first investigation            |
| -------------------------------- | ---------------------------------------- |
| Excessive CPU per query          | Query and index optimization             |
| Working set exceeds memory       | Memory increase or data lifecycle        |
| Read IOPS saturation             | Query efficiency, cache, storage scaling |
| Log throughput saturation        | Transaction design and log capacity      |
| Read-heavy workload              | Eligible read scaling                    |
| Single hot account or row        | Contention-aware domain design           |
| Database size limit              | Archiving, partitioning, sharding        |
| Single-writer throughput ceiling | Domain decomposition or sharding         |

Scaling the wrong resource increases cost without resolving the limiting constraint.

## **11.5 Azure SQL Database**

Important capacity dimensions include:

| Dimension            | Engineering consideration          |
| -------------------- | ---------------------------------- |
| Compute              | vCore or DTU model                 |
| Memory               | Service-tier and compute-dependent |
| Data storage         | Tier-specific maximum              |
| Log throughput       | Service-governed limits            |
| Data I/O             | Tier and hardware-dependent        |
| Workers and sessions | Resource governance limits         |
| TempDB               | Service configuration limits       |
| Replication          | Secondary processing capacity      |

Resource telemetry:

```sql
SELECT TOP (100)
    end_time,
    avg_cpu_percent,
    avg_data_io_percent,
    avg_log_write_percent,
    avg_memory_usage_percent,
    max_worker_percent,
    max_session_percent
FROM sys.dm_db_resource_stats
ORDER BY end_time DESC;
```

An Azure SQL Database can reach its log-write limit while CPU remains substantially below its maximum.

### **Service-tier considerations**

| Tier                       | Capacity characteristics                                   |
| -------------------------- | ---------------------------------------------------------- |
| General Purpose            | Compute and remote storage architecture                    |
| Business Critical          | Local-storage-oriented architecture and HA replicas        |
| Hyperscale                 | Disaggregated storage and specialized scaling architecture |
| Serverless where supported | Dynamic compute behavior and configured bounds             |

Exact limits depend on service tier, hardware generation, region and configuration.

## **11.6 Azure SQL Managed Instance**

Capacity planning must include both database-level workloads and instance-level resource sharing.

Consider:

- Aggregate CPU and memory demand.
- Data and log throughput.
- Instance storage capacity.
- TempDB usage.
- Concurrent maintenance across databases.
- Backup and restore operations.
- Failover-group capacity.

One noisy database can consume shared instance resources and degrade other databases.

## **11.7 Azure Database for PostgreSQL Flexible Server**

Key dimensions include compute tier, vCores, memory, storage capacity, storage performance, connection limits, WAL retention and replica capacity.

Monitor PostgreSQL-native statistics together with Azure Monitor metrics.

Connection pooling is especially important when many application instances connect to a process-oriented PostgreSQL architecture.

## **11.8 Azure Database for MySQL Flexible Server**

Capacity planning includes compute tier, buffer-pool memory, storage performance, connection concurrency, temporary storage, undo history and replication apply throughput.

For burstable configurations, CPU credit behavior can affect sustainable performance.

A short benchmark conducted while burst capacity is available may overestimate long-term capacity.

## **11.9 Cloud scaling economics**

The appropriate comparison is cost per sustainable unit of useful work.

\\[ CostPerMillionTransactions= \frac{HourlyCost\times1000000} {SustainableTPS\times3600} \\]

Illustrative configurations:

| Configuration | Hourly cost | Sustainable TPS | Cost/million transactions |
| ------------- | ----------- | --------------- | ------------------------- |
| A             | $2          | 2,000           | $0.278                    |
| B             | $3.50       | 5,000           | $0.194                    |
| C             | $6          | 6,000           | $0.278                    |

Configuration B has the lowest modeled compute cost per million transactions.

These are hypothetical costs, not current Azure prices.

A complete economic model includes storage, backups, network, replicas, licensing, idle capacity, operational complexity and failure-mode requirements.

## **11.10 Capacity planning for managed services**

Do not hard-code one universal maximum IOPS, connection count or log throughput value for an Azure database product.

A production capacity inventory should record the exact SKU, region, hardware generation, configured storage, applicable quotas and current documented service limits.

The official service-limit references are provided in Section 16. Exact current SKU limits and pricing have not been live-verified in this lesson.

# **12. Build from scratch — BankDBRE v0.6 → v0.7**

## **12.1 Actual implementation result**

I located and extracted the actual BankDBRE v0.6 package from Lesson 38, retained its ten Python source and test files, and added a capacity-engineering module and regression tests.

**Download BankDBRE v0.7 — Complete Python project**

HA, backup, DR, replication, maintenance and capacity engineering modules.

&#x20;All 59 automated tests passed

Individual implementation files:

capacity.py · test_capacity.py · Actual test results

## **12.2 Project structure**

```plaintext
bankdbre_v07/
├── ha_model.py
├── test_ha_model.py
├── backup.py
├── test_backup.py
├── dr.py
├── test_dr.py
├── replication.py
├── test_replication.py
├── maintenance.py
├── test_maintenance.py
├── capacity.py
├── test_capacity.py
└── test-results.txt
```

The implementation uses the Python standard library without third-party dependencies.

## **12.3 Capacity architecture**

\#chatgpt-mermaid-\_r_4t0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4t0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4t0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4t0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4t0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4t0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4t0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4t0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4t0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4t0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4t0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4t0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4t0\_ p{margin:0;}#chatgpt-mermaid-\_r_4t0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4t0\_ .label text,#chatgpt-mermaid-\_r_4t0\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ .node rect,#chatgpt-mermaid-\_r_4t0\_ .node circle,#chatgpt-mermaid-\_r_4t0\_ .node ellipse,#chatgpt-mermaid-\_r_4t0\_ .node polygon,#chatgpt-mermaid-\_r_4t0\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .rough-node .label text,#chatgpt-mermaid-\_r_4t0\_ .node .label text,#chatgpt-mermaid-\_r_4t0\_ .image-shape .label,#chatgpt-mermaid-\_r_4t0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4t0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .rough-node .label,#chatgpt-mermaid-\_r_4t0\_ .node .label,#chatgpt-mermaid-\_r_4t0\_ .image-shape .label,#chatgpt-mermaid-\_r_4t0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4t0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4t0\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4t0\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4t0\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4t0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4t0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4t0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4t0\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4t0\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4t0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4t0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4t0\_ .icon-shape,#chatgpt-mermaid-\_r_4t0\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4t0\_ .icon-shape p,#chatgpt-mermaid-\_r_4t0\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4t0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4t0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4t0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4t0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4t0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4t0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4t0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4t0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4t0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4t0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4t0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4t0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4t0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4t0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4t0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4t0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .node rect,#chatgpt-mermaid-\_r_4t0\_ .node circle,#chatgpt-mermaid-\_r_4t0\_ .node ellipse,#chatgpt-mermaid-\_r_4t0\_ .node polygon,#chatgpt-mermaid-\_r_4t0\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4t0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4t0\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4t0\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4t0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4t0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Measured resource servicedemandResource capacity modelWorkload forecastsOperational resource targetsBottleneck calculationFailover capacity calculationStorage exhaustion forecastCapacity decisionExisting v0.6 maintenancepolicy

The implemented components are deterministic mathematical models. Live telemetry collection and actual database orchestration remain outside the implementation.

## **12.4 Numeric input validation**

The new module rejects negative, non-finite and inappropriate Boolean numeric inputs.

Actual implementation:

```python
from dataclasses import dataclass, replace
from math import isfinite, log, sqrt, inf


def number(x, positive=False):
    if (
        isinstance(x, bool)
        or not isinstance(x, (int, float))
        or not isfinite(x)
        or x < 0
        or (positive and x == 0)
    ):
        raise ValueError("invalid numeric input")

    return x
```

Validation is important because invalid telemetry must not silently generate a favorable capacity decision.

## **12.5 Little's Law implementation**

```python
def little(throughput, residence_s):
    return (
        number(throughput)
        * number(residence_s)
    )
```

Usage:

```python
from capacity import little

print(little(5000, 0.020))
```

Expected result, covered by the executed test suite:

```plaintext
100.0
```

## **12.6 Queueing models**

Actual M/M/1 implementation:

```python
def mm1(arrival, service, percentile=.99):
    number(arrival)
    number(service, True)
    number(percentile, True)

    if arrival >= service or percentile >= 1:
        raise ValueError(
            "unstable queue or percentile"
        )

    return (
        1 / (service - arrival),
        -log(1 - percentile)
        / (service - arrival)
    )
```

The function returns mean response time and the selected response-time percentile in seconds.

Actual M/G/1 implementation:

```python
def mg1(arrival, mean_s, scv):
    rho = (
        number(arrival)
        * number(mean_s, True)
    )

    number(scv)

    if rho >= 1:
        raise ValueError("unstable queue")

    return (
        mean_s
        + rho * mean_s * (1 + scv)
        / (2 * (1 - rho))
    )
```

The M/G/1 function returns the mean response time, not a tail-latency percentile.

## **12.7 Interactive queueing model**

### **Database resource queueing simulator**

Arrival rate**800 requests/s**

Service rate**1000 requests/s**

Service-time variability (SCV)**1.0**

Utilization**80.0%**

M/M/1 mean

# **5.00 ms**

M/M/1 P99

# **23.03 ms**

M/G/1 mean

# **5.00 ms**

M/M/1 average concurrency

# **4.00**

Analytical single-server models. Not an execution benchmark of SQL Server, PostgreSQL or MySQL.

## **12.8 Universal Scalability Law implementation**

```python
def usl(n, alpha, beta):
    number(n, True)
    number(alpha)
    number(beta)

    if n < 1:
        raise ValueError("n must be >= 1")

    return n / (
        1
        + alpha * (n - 1)
        + beta * n * (n - 1)
    )
```

### **Universal Scalability Law explorer**

Contention coefficient α**0.050**

Coherency coefficient β**0.0020**

Concurrency units**22**

Relative capacity

# **7.40×**

Continuous theoretical peak

# **21.8 units**

Coefficients are adjustable illustrative parameters, not fitted production measurements.

## **12.9 Resource capacity model**

Actual implementation:

```python
@dataclass(frozen=True)
class Resource:
    name: str
    capacity: float
    target: float
    fixed: float
    per_tx: float

    def ceiling(self):
        number(self.capacity, True)
        number(self.target, True)
        number(self.fixed)
        number(self.per_tx)

        if not self.name or self.target > 1:
            raise ValueError("resource")

        available = (
            self.capacity * self.target
            - self.fixed
        )

        if available < 0:
            return 0.0

        return (
            available / self.per_tx
            if self.per_tx
            else inf
        )
```

The units must remain consistent within each resource.

| Field      | CPU example | Log example |
| ---------- | ----------- | ----------- |
| `capacity` | 16 cores    | 40 MB/s     |
| `target`   | 0.75        | 0.80        |
| `fixed`    | 2 cores     | 4 MB/s      |
| `per_tx`   | 0.002 CPU-s | 0.008 MB    |

The resulting ceiling is expressed in transactions per second.

## **12.10 Bottleneck identification**

```python
def bottleneck(resources):
    resources = tuple(resources)

    if (
        not resources
        or len({r.name for r in resources})
            != len(resources)
    ):
        raise ValueError("resources")

    return min(
        (
            (r.name, r.ceiling())
            for r in resources
        ),
        key=lambda x: x[1]
    )
```

Example:

```python
from capacity import Resource, bottleneck

resources = [
    Resource(
        "cpu", 16, 0.75, 2, 0.002
    ),
    Resource(
        "log", 40, 0.80, 4, 0.008
    )
]

for resource in resources:
    print(resource.name, resource.ceiling())

print(bottleneck(resources))
```

Expected output:

```plaintext
cpu 5000.0
log 3500.0
('log', 3500.0)
```

The bottleneck result is covered by an executed automated test.

## **12.11 Interactive capacity sizing**

### **BankDBRE resource capacity planner**

CPU capacity**16 cores**

CPU utilization target**75%**

CPU demand per transaction**2.0 ms**

Log throughput capacity**40 MB/s**

Log generation per transaction**8 KB**

Required business throughput**4,000 TPS**

CPU ceiling**5,000 TPS**

Log ceiling**3,500 TPS**

Modeled sustainable capacity

# **3,500 TPS**

**Capacity deficit: 500 TPS**

Fixed background demand: 2 CPU cores and 4 MB/s log throughput. Log utilization target: 80%. Decimal storage units.

## **12.12 Failover capacity implementation**

```python
def failover_capacity(nodes, lost, per_node):
    if (
        type(nodes) is not int
        or type(lost) is not int
        or not 0 <= lost < nodes
    ):
        raise ValueError("nodes")

    return (
        (nodes - lost)
        * number(per_node, True)
    )
```

Example:

```python
failover_capacity(3, 1, 4000)
```

Expected result:

```plaintext
8000
```

The function intentionally models homogeneous additive capacity units. It does not simulate quorum, routing, promotion or heterogeneous database roles.

## **12.13 Growth forecasting implementation**

Actual ordinary least-squares model:

```python
def trend(values):
    y = tuple(number(v) for v in values)
    n = len(y)

    if n < 3:
        raise ValueError(
            "need >=3 observations"
        )

    xm = (n - 1) / 2
    ym = sum(y) / n

    b = sum(
        (i - xm) * (v - ym)
        for i, v in enumerate(y)
    ) / sum(
        (i - xm) ** 2
        for i in range(n)
    )

    a = ym - b * xm

    sd = sqrt(
        sum(
            (v - a - b * i) ** 2
            for i, v in enumerate(y)
        ) / (n - 2)
    )

    return a, b, sd
```

The function returns the intercept, slope and residual standard deviation for equally spaced observations.

Example:

```python
trend([100, 110, 120, 130])
```

Expected:

```plaintext
(100.0, 10.0, 0.0)
```

The module does not implement seasonal forecasting or statistically calibrated prediction intervals.

## **12.14 Time-to-exhaustion implementation**

```python
def exhaustion(used, limit, growth):
    number(used)
    number(limit, True)

    if (
        isinstance(growth, bool)
        or not isinstance(growth, (int, float))
        or not isfinite(growth)
    ):
        raise ValueError("growth")

    if used >= limit:
        return 0.0

    return (
        (limit - used) / growth
        if growth > 0
        else inf
    )
```

Example:

```python
exhaustion(600, 900, 10)
```

Expected result:

```plaintext
30.0
```

The time unit depends on the growth-rate unit.

If growth is measured in GB/day, the result is in days.

## **12.15 Exponential smoothing implementation**

```python
def ewma(values, alpha):
    number(alpha, True)

    if alpha > 1:
        raise ValueError("alpha")

    vals = iter(values)

    try:
        s = number(next(vals))
    except StopIteration:
        raise ValueError("empty series")

    for v in vals:
        s = (
            alpha * number(v)
            + (1 - alpha) * s
        )

    return s
```

This is simple exponential smoothing of the observed level.

## **12.16 Integration with actual BankDBRE v0.6**

The new implementation imports and reuses the existing maintenance policy rather than duplicating its safety logic.

```python
def maintenance_at_load(
    sample,
    job,
    policy,
    forecast_cpu_pct,
    forecast_io_mb_s
):
    number(forecast_cpu_pct)
    number(forecast_io_mb_s)

    return policy.evaluate(
        replace(
            sample,
            cpu_pct=max(
                sample.cpu_pct,
                forecast_cpu_pct
            ),
            io_mb_s=max(
                sample.io_mb_s,
                forecast_io_mb_s
            )
        ),
        job
    )
```

Consider the original v0.6 maintenance example:

```python
from maintenance import Sample, Job, Policy
from capacity import maintenance_at_load

sample = Sample(
    1, 30, 100, 10,
    100000, 100, 20, 50, 1000
)

job = Job(
    "index",
    100, 20, 100, 1000, 10
)

policy = Policy()
```

Evaluate current demand:

```python
maintenance_at_load(
    sample, job, policy,
    forecast_cpu_pct=30,
    forecast_io_mb_s=100
)
```

Expected:

```plaintext
()
```

Evaluate the upcoming settlement workload:

```python
maintenance_at_load(
    sample, job, policy,
    forecast_cpu_pct=60,
    forecast_io_mb_s=100
)
```

Expected:

```plaintext
('CPU budget',)
```

Although current CPU utilization is only 30%, forecast CPU utilization plus the maintenance job's estimated 20% exceeds the existing 75% policy limit.

Both cases were covered by the actual executed integration test.

## **12.17 Actual regression test results**

Total tests

# **59**

Passed

# **59**

Failed

# **0**

High availability**8/8**

Backup and restore**8/8**

Disaster recovery**10/10**

Replication**10/10**

Production maintenance**10/10**

Capacity engineering**13/13**

Actual local regression execution: 0.116 seconds.

New tests:

| Test                           | Verified behavior               | Result |
| ------------------------------ | ------------------------------- | ------ |
| `test_little`                  | Average concurrency             | Pass   |
| `test_mm1`                     | Mean and P99 response           | Pass   |
| `test_unstable`                | Unstable queue rejection        | Pass   |
| `test_mg1`                     | Variable-service-time model     | Pass   |
| `test_usl`                     | Retrograde scalability          | Pass   |
| `test_bottleneck`              | Limiting resource selection     | Pass   |
| `test_fixed_overload`          | Background workload exhaustion  | Pass   |
| `test_failover`                | Surviving additive capacity     | Pass   |
| `test_trend`                   | Linear regression               | Pass   |
| `test_exhaustion`              | Threshold and growth handling   | Pass   |
| `test_ewma`                    | Exponential smoothing           | Pass   |
| `test_invalid`                 | Invalid numeric input rejection | Pass   |
| `test_maintenance_integration` | Forecast-aware admission        | Pass   |

Actual execution output:

```plaintext
----------------------------------------------------------------------
Ran 59 tests in 0.116s

OK
```

The generated ZIP archive also passed its compressed-data integrity check.

## **12.18 Execute locally**

```bash
unzip bankdbre_v07.zip -d bankdbre_v07

cd bankdbre_v07

python3 -m unittest discover -v
```

Run only the capacity tests:

```bash
python3 -m unittest test_capacity -v
```

## **12.19 Implementation limitations**

| Capability                        | Status          |
| --------------------------------- | --------------- |
| Actual v0.6 package reused        | Implemented     |
| Little's Law                      | Implemented     |
| M/M/1 mean and percentile         | Implemented     |
| M/G/1 mean                        | Implemented     |
| Universal Scalability Law         | Implemented     |
| Linear resource bottleneck model  | Implemented     |
| Homogeneous failover capacity     | Implemented     |
| Linear regression                 | Implemented     |
| Exponential smoothing             | Implemented     |
| Time-to-exhaustion                | Implemented     |
| Maintenance policy integration    | Tested          |
| Real telemetry adapters           | Not implemented |
| Automatic USL coefficient fitting | Not implemented |
| Seasonal forecasting              | Not implemented |
| Prediction interval calculation   | Not implemented |
| Multi-class nonlinear simulation  | Not implemented |
| Persistent capacity history       | Not implemented |
| Automated cloud scaling           | Not implemented |

Additional technical debt includes explicit unit types, more comprehensive boundary testing, handling heterogeneous nodes, reporting tied bottlenecks and validating extreme floating-point inputs.

The inherited v0.6 maintenance model also retains its original limitations, including single-job resource accounting and the absence of a distributed scheduler.

BankDBRE v0.7 is an educational capacity decision library, not a production autoscaler.

# **13. Enterprise banking capacity engineering scenarios**

## **13.1 Reference architecture**

\#chatgpt-mermaid-\_r_54i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_54i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_54i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_54i\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_54i\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_54i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_54i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_54i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_54i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_54i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_54i\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_54i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_54i\_ p{margin:0;}#chatgpt-mermaid-\_r_54i\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_54i\_ .label text,#chatgpt-mermaid-\_r_54i\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ .node rect,#chatgpt-mermaid-\_r_54i\_ .node circle,#chatgpt-mermaid-\_r_54i\_ .node ellipse,#chatgpt-mermaid-\_r_54i\_ .node polygon,#chatgpt-mermaid-\_r_54i\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .rough-node .label text,#chatgpt-mermaid-\_r_54i\_ .node .label text,#chatgpt-mermaid-\_r_54i\_ .image-shape .label,#chatgpt-mermaid-\_r_54i\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_54i\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .rough-node .label,#chatgpt-mermaid-\_r_54i\_ .node .label,#chatgpt-mermaid-\_r_54i\_ .image-shape .label,#chatgpt-mermaid-\_r_54i\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_54i\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_54i\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_54i\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_54i\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_54i\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_54i\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_54i\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_54i\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_54i\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_54i\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_54i\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_54i\_ .icon-shape,#chatgpt-mermaid-\_r_54i\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_54i\_ .icon-shape p,#chatgpt-mermaid-\_r_54i\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_54i\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_54i\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_54i\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_54i\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_54i\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_54i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_54i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_54i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_54i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_54i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_54i\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_54i\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_54i\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_54i\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_54i\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .node rect,#chatgpt-mermaid-\_r_54i\_ .node circle,#chatgpt-mermaid-\_r_54i\_ .node ellipse,#chatgpt-mermaid-\_r_54i\_ .node polygon,#chatgpt-mermaid-\_r_54i\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_54i\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_54i\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_54i\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_54i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_54i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile and internet bankingAPI gatewayPayment networksBranch systemsPayment servicesAccount servicesPrimary banking databaseLocal HA replicaRegional DR replicaReporting platformBackup platformCapacity engineeringplatformWorkload forecastResource utilizationReplication capacityFailure scenariosCapacity decisions

## **13.2 Scenario A — Payment-processing capacity**

Assume a database serves the following peak workload:

| Operation                | Rate/s | CPU ms | Log KB |
| ------------------------ | ------ | ------ | ------ |
| Payment posting          | 4,000  | 2.0    | 8      |
| Balance inquiry          | 8,000  | 0.4    | 0      |
| Customer update          | 500    | 1.5    | 4      |
| Reconciliation operation | 1,000  | 3.0    | 1      |

CPU demand:

\\[ 8+3.2+0.75+3=14.95\text{ cores} \\]

Log generation:

\\[ 32+2+1=35\text{ MB/s} \\]

Add two CPU-core equivalents of background demand:

\\[ CPU\_{\text{total}}=16.95 \\]

At a 70% CPU target:

\\[ Cores=\lceil16.95/0.7\rceil=25 \\]

At an 80% log throughput target:

\\[ LogCapacity\geq35/0.8=43.75\text{ MB/s} \\]

A 32-vCPU configuration with adequate log capacity could be a benchmark candidate, subject to actual hardware characteristics and other resource constraints.

## **13.3 Scenario B — End-of-day settlement overlap**

Foreground CPU %

Settlement CPU %

Maintenance CPU %

01530456020:0022:0000:0002:0004:00

At 02:00, modeled combined CPU demand is 95%.

The maintenance window is available, but the workload budget is insufficient.

A forecast-aware policy should defer discretionary maintenance until the settlement workload completes or additional capacity is available.

## **13.4 Scenario C — Salary-day arrival spike**

Suppose:

```plaintext
Normal payment arrival rate: 4,000 TPS
Salary-day arrival rate:     9,000 TPS
Sustainable database rate:   6,000 TPS
Peak duration:               10 minutes
```

Without rejection or workload reduction:

\\[ Backlog=(9000-6000)\times600 \\]

1.8 million operations accumulate.

If traffic subsequently returns to 4,000 TPS:

\\[ CatchupTime= \frac{1800000}{6000-4000} =900s \\]

15 minutes of additional catch-up.

This is a deterministic fluid approximation. It does not account for deadlines, retries, transaction dependencies or resource-demand changes.

The architecture may require bounded queues, business-priority scheduling, admission control and asynchronous processing where business semantics permit it.

## **13.5 Scenario D — Hot-account contention**

A single settlement account receives 20,000 updates per second.

If each update holds an exclusive serialized resource for 0.2 ms:

\\[ X\_{\max}\approx\frac1{0.0002}=5000 \\]

Even a large database server may be unable to process 20,000 updates per second against that serialized resource.

Potential domain-level improvements include partitioned settlement accounts, append-only journal designs and controlled aggregation.

Such changes must preserve financial correctness and accounting semantics. Sharding a balance counter without a correctness model is not an acceptable solution.

## **13.6 Scenario E — Ledger growth**

Suppose the bank processes 20 million payments daily.

Each payment creates:

| Structure          | Logical bytes/payment |
| ------------------ | --------------------- |
| Payment record     | 400                   |
| Two ledger entries | 480                   |
| Audit records      | 600                   |
| Index entries      | 320                   |
| Total              | 1,800                 |

Daily logical growth:

\\[ 20000000\times1800=36\text{ GB} \\]

Annual logical growth:

\\[ 36\times365=13.14\text{ TB} \\]

Physical allocation can differ because of compression, page overhead, versioning, fill factor and retention policies.

Backup copies, replicas and logs require separate accounting.

## **13.7 Scenario F — Regional failover during settlement**

Assume the regional standby can support 7,000 TPS.

During a regional disaster:

| Workload          | Required TPS |
| ----------------- | ------------ |
| Critical payments | 5,000        |
| Balance inquiries | 2,000        |
| Reporting         | 1,500        |
| Batch processing  | 2,500        |
| Total             | 11,000       |

The standby has a 4,000 TPS capacity deficit.

Suspending reporting and batch processing reduces demand to 7,000 TPS, exactly the modeled ceiling.

This still leaves no reserve for recovery overhead or workload variation.

The business continuity plan must explicitly define degraded-mode service priorities and validate them in failover exercises.

# **14. Controlled engineering laboratories**

The following live-engine laboratories are reproducible experiment designs. They have not been executed against live database instances in this lesson.

The Python regression suite in Section 12 was executed successfully.

## **Lab 01 — SQL Server workload CPU demand**

Capture interval CPU statistics for a controlled workload using `sys.dm_exec_query_stats` or Query Store.

Calculate:

\\[ CPUServiceDemand= \frac{\Delta CPUTime}{\Delta Executions} \\]

Then compare predicted CPU consumption with observed server CPU utilization.

Control execution-plan changes, cache state and parallelism.

## **Lab 02 — SQL Server scheduler saturation**

Run a disposable workload at concurrency levels:

```plaintext
1, 2, 4, 8, 16, 32, 64, 128
```

At each level collect throughput, P50/P95/P99 latency, CPU utilization, runnable tasks and wait statistics.

Plot throughput against concurrency and identify the first SLO violation.

## **Lab 03 — SQL Server execution-memory pressure**

Use a controlled sort or hash aggregation workload.

```sql
SELECT
    customer_id,
    SUM(amount_units) AS total_amount
FROM dbo.PaymentTransactions
GROUP BY customer_id
ORDER BY total_amount DESC;
```

Collect actual execution plans and memory-grant information.

Increase concurrency gradually and observe grant waiting, spills and throughput.

The table is an assumed laboratory fixture.

## **Lab 04 — SQL Server log throughput**

Collect interval measurements from:

```sql
SELECT *
FROM sys.dm_io_virtual_file_stats(
    DB_ID(), NULL
);
```

Run a bounded insert/update workload with durable commits.

Compare:

| Experiment | Commit pattern                   |
| ---------- | -------------------------------- |
| A          | One row per transaction          |
| B          | Ten rows per transaction         |
| C          | One hundred rows per transaction |

Measure transaction throughput and row throughput separately.

Larger batches change transaction semantics and must not be adopted solely for performance reasons.

## **Lab 05 — PostgreSQL pgbench baseline**

Initialize a disposable database:

```bash
createdb capacity_lab

pgbench -i -s 100 capacity_lab
```

Run:

```bash
pgbench \
  -c 16 \
  -j 4 \
  -T 120 \
  -P 10 \
  -r \
  capacity_lab
```

Repeat at multiple client counts.

The built-in pgbench workload is not a complete banking-payment benchmark.

## **Lab 06 — PostgreSQL rate-controlled workload**

```bash
pgbench \
  -c 64 \
  -j 8 \
  -T 120 \
  -R 3000 \
  -L 100 \
  -P 10 \
  -r \
  capacity_lab
```

Here `-R` specifies a target transaction rate and `-L` a latency limit in milliseconds.

Inspect skipped or late transactions and scheduling lag, not just reported successful TPS.

Repeat with increasing rates to identify the sustainable SLO-compliant workload.

## **Lab 07 — PostgreSQL execution-memory capacity**

In a disposable session:

```sql
SET work_mem = '4MB';

EXPLAIN (ANALYZE, BUFFERS)
SELECT
    aid,
    SUM(delta)
FROM pgbench_history
GROUP BY aid
ORDER BY SUM(delta) DESC;
```

Repeat with larger `work_mem` values and a sufficiently populated history table.

Measure temporary I/O, execution time and concurrent memory consumption.

## **Lab 08 — PostgreSQL WAL capacity**

```sql
SELECT
    wal_records,
    wal_fpi,
    wal_bytes,
    stats_reset
FROM pg_stat_wal;
```

Collect before-and-after snapshots during a controlled workload.

\\[ WALBytesPerTransaction= \frac{\Delta WALBytes}{CompletedTransactions} \\]

Checkpoint behavior and full-page images can materially change measured WAL generation.

## **Lab 09 — MySQL sysbench baseline**

Prepare a disposable MySQL database and use a restricted laboratory account.

```bash
sysbench oltp_read_write \
  --mysql-host=127.0.0.1 \
  --mysql-user=lab \
  --mysql-db=capacity_lab \
  --tables=10 \
  --table-size=100000 \
  prepare
```

Run:

```bash
sysbench oltp_read_write \
  --mysql-host=127.0.0.1 \
  --mysql-user=lab \
  --mysql-db=capacity_lab \
  --tables=10 \
  --table-size=100000 \
  --threads=32 \
  --time=120 \
  --report-interval=10 \
  --percentile=99 \
  run
```

Supply credentials using a secure method appropriate to the local tool configuration.

Repeat at different thread counts and capture P99 latency.

## **Lab 10 — MySQL buffer-pool capacity**

Collect interval deltas from:

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_buffer_pool_read_requests',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_wait_free'
);
```

Compare workloads whose active working sets fit inside and exceed the buffer pool.

Avoid assuming that dataset size alone determines working-set size.

## **Lab 11 — Storage performance envelope**

Use a dedicated disposable test file, never a live database file or production block device.

```bash
fio \
  --name=capacity-randread \
  --filename=/tmp/capacity-lab.bin \
  --size=2G \
  --rw=randread \
  --bs=8k \
  --ioengine=libaio \
  --direct=1 \
  --iodepth=16 \
  --runtime=60 \
  --time_based \
  --group_reporting
```

This example targets a compatible Linux environment. Ensure sufficient free space and initialize the test file appropriately before collecting meaningful read results.

Repeat with different I/O sizes and queue depths.

A file-level fio benchmark does not reproduce database durability or query behavior.

## **Lab 12 — Network capacity**

Between authorized laboratory hosts:

```bash
iperf3 -s
```

From the client:

```bash
iperf3 -c LAB_SERVER -t 30
```

Compare throughput at different network conditions and parallel-stream counts.

Measure RTT separately and calculate the bandwidth-delay product.

## **Lab 13 — Replication capacity**

Using a disposable primary/replica environment:

1. Establish normal replication throughput.
2. Increase write demand gradually.
3. Measure transport and apply backlog separately.
4. Return production demand to baseline.
5. Measure actual catch-up duration.

Compare observed catch-up time with the deterministic backlog model from Lesson 37.

## **Lab 14 — Failover capacity under load**

Run a steady workload that meets the normal service SLO.

Trigger an approved laboratory failover.

Measure connection recovery, cold-cache effects, transaction correctness, replica health and time until sustained throughput returns.

The failure event should be performed only in an isolated, recoverable test environment.

## **Lab 15 — Python resource capacity**

```python
from capacity import Resource, bottleneck

resources = [
    Resource("cpu", 32, .70, 3, .002),
    Resource("iops", 20000, .80, 1000, 2),
    Resource("log", 100, .80, 10, .008)
]

for r in resources:
    print(r.name, r.ceiling())

print(bottleneck(resources))
```

Calculated expected ceilings:

| Resource | TPS   |
| -------- | ----- |
| CPU      | 9,700 |
| IOPS     | 7,500 |
| Log      | 8,750 |

Storage IOPS is the modeled bottleneck.

## **Lab 16 — Growth forecasting**

```python
from capacity import trend, exhaustion

observations = [
    400, 430, 460,
    490, 520, 550
]

intercept, slope, residual_sd = trend(
    observations
)

print(intercept, slope, residual_sd)

print(
    exhaustion(
        used=550,
        limit=800,
        growth=slope
    )
)
```

Calculated expected time to threshold: approximately 8.33 observation intervals.

## **Lab 17 — Forecast-aware maintenance**

Run the actual integration test:

```bash
python3 -m unittest \
  test_capacity.CapacityTests.test_maintenance_integration \
  -v
```

This test passed in the executed 59-test regression suite.

## **Lab 18 — USL capacity fitting experiment**

Collect real throughput at increasing concurrency levels.

Fit:

\\[ C(N)= \frac{X(N)}{X(1)} \\]

against the Universal Scalability Law.

Use nonlinear least squares to estimate \\(\alpha\\) and \\(\beta\\), and validate the fitted model against held-out concurrency levels.

Coefficient fitting is a proposed experiment; it is not implemented in the current BankDBRE package.

## **Lab 19 — Enterprise banking benchmark**

Build a workload containing payment posting, balance inquiry, account lookup, reconciliation, backup activity and maintenance.

Measure all relevant resources and verify:

```sql
SELECT
    payment_id,
    COUNT(*) AS entry_count,
    SUM(
        CAST(amount_units AS DECIMAL(38, 0))
    ) AS net_amount
FROM ledger_entries
GROUP BY payment_id
HAVING COUNT(*) <> 2
    OR SUM(
        CAST(amount_units AS DECIMAL(38, 0))
    ) <> 0;
```

This query assumes the established simple two-entry payment model.

An empty result is necessary but insufficient for full correctness. Also verify acknowledged-payment completeness, idempotency, source/target correspondence and account reconciliation.

# **15. Production readiness, source investigation and architecture decisions**

## **15.1 Source-code investigation — PostgreSQL**

| Source path                               | Capacity-related responsibility |
| ----------------------------------------- | ------------------------------- |
| `src/backend/storage/buffer/bufmgr.c`     | Buffer management               |
| `src/backend/storage/buffer/freelist.c`   | Buffer replacement              |
| `src/backend/storage/lmgr/lock.c`         | Lock management                 |
| `src/backend/storage/lmgr/lwlock.c`       | Lightweight locks               |
| `src/backend/storage/ipc/procarray.c`     | Transaction/process state       |
| `src/backend/access/transam/xlog.c`       | WAL processing                  |
| `src/backend/access/transam/xloginsert.c` | WAL insertion                   |
| `src/backend/utils/sort/tuplesort.c`      | Sorting and spill behavior      |
| `src/backend/executor/nodeHash.c`         | Hash execution                  |
| `src/backend/optimizer/path/costsize.c`   | Optimizer cost calculations     |

Investigation objectives include locating memory budgets, synchronization points, queueing behavior and storage-access paths.

## **15.2 Source-code investigation — MySQL InnoDB**

| Source path                          | Responsibility        |
| ------------------------------------ | --------------------- |
| `storage/innobase/buf/buf0buf.cc`    | Buffer pool           |
| `storage/innobase/buf/buf0lru.cc`    | Buffer replacement    |
| `storage/innobase/buf/buf0flu.cc`    | Dirty-page flushing   |
| `storage/innobase/log/log0write.cc`  | Redo write processing |
| `storage/innobase/lock/lock0lock.cc` | Lock management       |
| `storage/innobase/trx/trx0purge.cc`  | Purge                 |
| `storage/innobase/os/os0file.cc`     | File I/O              |
| `sql/sql_executor.cc`                | SQL execution         |
| `sql/mdl.cc`                         | Metadata locking      |

These are source investigation starting points. Exact file organization and implementation details should be verified against the target release tag.

No version-specific source checkout was executed for this lesson.

## **15.3 SQL Server investigation approach**

SQL Server's core database engine is proprietary.

Investigate capacity using execution plans, Query Store, DMVs, Extended Events, performance counters, operating-system measurements and controlled experiments.

Distinguish documented engine behavior from conclusions inferred through observation.

## **15.4 Production runbook — Capacity saturation**

1. **Confirm business impact.** Determine affected services, throughput, latency and errors.
2. **Identify workload changes.** Compare current arrival rates, operation mix and execution plans with baseline.
3. **Identify the limiting resource.** Correlate utilization, saturation and wait signals.
4. **Protect critical workloads.** Defer discretionary maintenance and apply approved backpressure.
5. **Reduce unnecessary demand.** Investigate expensive queries, retries and excessive concurrency.
6. **Evaluate scaling.** Increase the limiting capacity where justified.
7. **Validate recovery.** Confirm SLOs, replication progress and financial correctness.
8. **Update the capacity model.** Record measured service demand and forecast error.

## **15.5 Production runbook — Storage exhaustion forecast**

| Step | Action                                                        |
| ---- | ------------------------------------------------------------- |
| 1    | Verify used, allocated and maximum storage                    |
| 2    | Identify growth contributors                                  |
| 3    | Separate live data, indexes, logs, undo and temporary storage |
| 4    | Forecast operational threshold crossing                       |
| 5    | Include maintenance and retention scenarios                   |
| 6    | Compare remaining time with provisioning lead time            |
| 7    | Select scaling or approved lifecycle action                   |
| 8    | Validate available capacity after the change                  |
| 9    | Update forecast and alert thresholds                          |

Never delete required financial records or recovery logs merely to resolve a capacity alert.

## **15.6 ADR-DBRE-012 — Resource-based capacity modeling**

| Field          | Decision                                                                |
| -------------- | ----------------------------------------------------------------------- |
| Status         | Proposed                                                                |
| Context        | CPU utilization alone cannot represent database capacity                |
| Decision       | Model CPU, memory, storage, log, connections and replication separately |
| Capacity limit | Minimum sustainable resource ceiling                                    |
| Validation     | Controlled workload experiments                                         |
| Benefit        | Bottleneck-aware scaling                                                |
| Trade-off      | Requires accurate resource-demand measurements                          |

## **15.7 ADR-DBRE-013 — Reliability-aware capacity reserve**

| Field       | Decision                                               |
| ----------- | ------------------------------------------------------ |
| Status      | Proposed                                               |
| Context     | Normal capacity may not survive infrastructure failure |
| Decision    | Validate normal, N+1 and regional failure scenarios    |
| Requirement | Critical workload remains within SLO                   |
| Recovery    | Include cold-cache and reconnection demand             |
| Scaling     | Include actual provisioning lead time                  |
| Trade-off   | Higher normal-state reserve capacity                   |

## **15.8 ADR-DBRE-014 — Forecast-aware maintenance admission**

| Field          | Decision                                                              |
| -------------- | --------------------------------------------------------------------- |
| Status         | Proposed                                                              |
| Context        | Current utilization can conceal upcoming workload peaks               |
| Decision       | Incorporate conservative workload forecasts into admission            |
| Rule           | Never reduce observed demand using a forecast                         |
| Integration    | Reuse BankDBRE v0.6 maintenance policy                                |
| Implementation | CPU and I/O forecast gates in v0.7                                    |
| Limitation     | Forecast uncertainty and concurrent reservations remain unimplemented |

## **15.9 Production readiness checklist**

**Capacity engineering readiness**

0/25 verified

**Workload characterization**

Business transaction classes identified

Peak arrival rates measured

Resource demand per operation measured

Latency distributions collected

Workload seasonality characterized

**Resource engineering**

CPU saturation measured

Memory working sets estimated

Storage IOPS and throughput limits verified

Transaction log capacity validated

Connection concurrency bounded

**Reliability capacity**

Replica transport and apply capacity tested

N+1 capacity validated

Regional failover capacity validated

Cold-cache recovery tested

Backup and restore capacity verified

**Forecasting**

Growth history retained

Forecasts backtested

Uncertainty included

Time-to-exhaustion monitored

Provisioning lead time included

**Operational governance**

Maintenance budgets enforced

Capacity dashboards implemented

Saturation tests reproducible

Financial invariants validated

Capacity runbooks approved

Operational readiness checklist, not a knowledge assessment.

# **16. Official references and engineering summary**

## **16.1 SQL Server references**

| Official documentation                                                                                                                                                                 | Subject               |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------- |
| [SQLOS schedulers](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-schedulers-transact-sql?utm_source=chatgpt.com)                | CPU scheduling        |
| [Query execution statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-query-stats-transact-sql?utm_source=chatgpt.com)   | Query resource demand |
| [Memory management architecture](https://learn.microsoft.com/en-us/sql/relational-databases/memory-management-architecture-guide?utm_source=chatgpt.com)                               | Memory internals      |
| [Server memory configuration](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/server-memory-server-configuration-options?utm_source=chatgpt.com)               | Memory limits         |
| [Query memory grants](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-query-memory-grants-transact-sql?utm_source=chatgpt.com)  | Execution workspace   |
| [Virtual file statistics](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-io-virtual-file-stats-transact-sql?utm_source=chatgpt.com) | Storage performance   |
| [Transaction log architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com)         | Log capacity          |
| [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?utm_source=chatgpt.com)                           | Workload history      |

## **16.2 PostgreSQL references**

| Official documentation                                                                                          | Subject              |
| --------------------------------------------------------------------------------------------------------------- | -------------------- |
| [Resource consumption](https://www.postgresql.org/docs/18/runtime-config-resource.html?utm_source=chatgpt.com)  | Memory and workers   |
| [Monitoring database activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com) | Database statistics  |
| [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)           | Statement workloads  |
| [pgbench](https://www.postgresql.org/docs/18/pgbench.html?utm_source=chatgpt.com)                               | Benchmarking         |
| [WAL configuration](https://www.postgresql.org/docs/18/wal-configuration.html?utm_source=chatgpt.com)           | WAL performance      |
| [Routine vacuuming](https://www.postgresql.org/docs/18/routine-vacuuming.html?utm_source=chatgpt.com)           | Cleanup capacity     |
| [High availability](https://www.postgresql.org/docs/18/high-availability.html?utm_source=chatgpt.com)           | Replica architecture |
| [PostgreSQL source code](https://github.com/postgres/postgres?utm_source=chatgpt.com)                           | Engine internals     |

## **16.3 MySQL references**

| Official documentation                                                                                                   | Subject               |
| ------------------------------------------------------------------------------------------------------------------------ | --------------------- |
| [InnoDB buffer pool](https://dev.mysql.com/doc/refman/8.4/en/innodb-buffer-pool.html?utm_source=chatgpt.com)             | Memory architecture   |
| [MySQL memory use](https://dev.mysql.com/doc/refman/8.4/en/memory-use.html?utm_source=chatgpt.com)                       | Memory capacity       |
| [InnoDB redo log](https://dev.mysql.com/doc/refman/8.4/en/innodb-redo-log.html?utm_source=chatgpt.com)                   | Redo capacity         |
| [InnoDB performance optimization](https://dev.mysql.com/doc/refman/8.4/en/optimizing-innodb.html?utm_source=chatgpt.com) | Resource optimization |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)             | Instrumentation       |
| [Replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)                           | Replication capacity  |
| [MySQL source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                        | Engine internals      |

## **16.4 Azure references**

| Official documentation                                                                                                                                               | Subject                     |
| -------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- |
| [Azure SQL Database vCore resource limits](https://learn.microsoft.com/en-us/azure/azure-sql/database/resource-limits-vcore-single-databases?utm_source=chatgpt.com) | Service capacity            |
| [Azure SQL Managed Instance resource limits](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/resource-limits?utm_source=chatgpt.com)              | Instance limits             |
| [Azure PostgreSQL compute and storage](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/concepts-compute-storage?utm_source=chatgpt.com)           | Compute and storage         |
| [Azure MySQL compute and storage](https://learn.microsoft.com/en-us/azure/mysql/flexible-server/concepts-compute-storage?utm_source=chatgpt.com)                     | Service capacity            |
| [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/?utm_source=chatgpt.com)                                                 | Reliability and performance |
| [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/?utm_source=chatgpt.com)                                                             | Capacity economics          |

## **16.5 Mathematical and systems references**

| Reference                                                                                                                          | Subject                   |
| ---------------------------------------------------------------------------------------------------------------------------------- | ------------------------- |
| John D. C. Little — *A Proof for the Queuing Formula: L = λW*                                                                      | Little's Law              |
| Leonard Kleinrock — *Queueing Systems, Volume 1: Theory*                                                                           | Queueing mathematics      |
| Gene Amdahl — *Validity of the Single Processor Approach to Achieving Large Scale Computing Capabilities*                          | Parallel scalability      |
| Neil Gunther — *Guerrilla Capacity Planning*                                                                                       | Universal Scalability Law |
| Brendan Gregg — *Systems Performance*, 2nd edition                                                                                 | Resource analysis         |
| Martin Kleppmann — *Designing Data-Intensive Applications*                                                                         | Distributed data systems  |
| Rob J. Hyndman and George Athanasopoulos — [Forecasting: Principles and Practice](https://otexts.com/fpp3/?utm_source=chatgpt.com) | Forecasting               |
| [HdrHistogram](https://github.com/HdrHistogram/HdrHistogram?utm_source=chatgpt.com)                                                | Latency distributions     |

## **16.6 Essential capacity formulas**

| Concept                       | Formula                              |
| ----------------------------- | ------------------------------------ |
| Little's Law                  | \\(L=\lambda W\\)                    |
| Utilization law               | \\(U=XD\\)                           |
| Multi-core utilization        | \\(U=XD/m\\)                         |
| M/M/1 utilization             | \\(\rho=\lambda/\mu\\)               |
| M/M/1 response                | \\(R=1/(\mu-\lambda)\\)              |
| M/M/1 percentile              | \\(R_p=-\ln(1-p)/(\mu-\lambda)\\)    |
| M/G/1 queueing                | \\(W_q=\lambda E[S^2]/(2(1-\rho))\\) |
| Amdahl's Law                  | \\(1/((1-p)+p/N)\\)                  |
| Universal Scalability Law     | \\(N/(1+\alpha(N-1)+\beta N(N-1))\\) |
| Resource ceiling              | \\((CU-F)/D\\)                       |
| Storage throughput            | \\(IOPS\times IOSize\\)              |
| Storage queue depth           | \\(IOPS\times Latency\\)             |
| Log generation                | \\(TPS\times LogBytesPerTx\\)        |
| Bandwidth-delay product       | \\(Bandwidth\times RTT\\)            |
| Replication backlog           | \\(\max(0,B_0+(g-r)t)\\)             |
| Linear exhaustion             | \\((Limit-Used)/Growth\\)            |
| Compound growth               | \\(D_0(1+r)^t\\)                     |
| Exponential smoothing         | \\(\alpha Y_t+(1-\alpha)F_t\\)       |
| Homogeneous failover capacity | \\((N-F)C\_{\text{node}}\\)          |
| Failover utilization          | \\(U\_{\text{normal}}N/(N-F)\\)      |
| Backup time lower bound       | \\(Bytes/EffectiveRate\\)            |

## **16.7 Critical engineering conclusions**

| Concept         | What to retain                                            |
| --------------- | --------------------------------------------------------- |
| Capacity        | Multidimensional, not just CPU                            |
| Throughput      | Completed useful work                                     |
| Concurrency     | Must be bounded by sustainable resources                  |
| Queueing        | Latency increases nonlinearly near saturation             |
| Variability     | Long operations can degrade short operations              |
| Scalability     | More workers can eventually reduce throughput             |
| Memory          | Size for working sets and concurrent execution            |
| Storage         | IOPS, throughput and latency are separate constraints     |
| Transaction log | Frequently an independent write bottleneck                |
| Replication     | Transport and apply require separate capacity models      |
| Forecasting     | Include seasonality, uncertainty and lead time            |
| Failover        | Surviving capacity must support critical workload         |
| Maintenance     | Forecast demand before admitting expensive operations     |
| Benchmarking    | Measure offered load, completed load and tail latency     |
| Cloud scaling   | Scale the limiting resource, not every resource           |
| Banking         | Financial correctness remains a non-negotiable constraint |

## **16.8 Verification and limitations**

| Area                                     | Verification status |
| ---------------------------------------- | ------------------- |
| Actual BankDBRE v0.6 archive located     | Confirmed           |
| Inherited Python files extracted         | 10                  |
| New capacity source and test files       | Created             |
| Inherited regression tests               | 46 passed           |
| New capacity tests                       | 13 passed           |
| Total actual execution                   | 59 passed           |
| Execution duration                       | 0.116 seconds       |
| ZIP archive integrity                    | Passed              |
| Live SQL Server benchmarks               | Not executed        |
| Live PostgreSQL benchmarks               | Not executed        |
| Live MySQL benchmarks                    | Not executed        |
| Azure capacity experiments               | Not executed        |
| Version-specific source inspection       | Not executed        |
| Official documentation live revalidation | Not performed       |

The charts, banking scenarios, resource thresholds and interactive calculators use illustrative models. They are not actual database performance measurements.

The actual implementation deliberately uses deterministic capacity formulas, equally spaced linear regression, simple exponential smoothing and conservative integration with the inherited maintenance policy. More advanced statistical forecasting, production telemetry collection and automated scaling remain future implementation work.

# **Learning progress**

Master curriculum coverage

# **39 / 104 lessons**

# **37.5%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

7/12

04 — Distributed Data Systems & Architecture

0/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

Phase 03 coverage: 58.3% · 65 lessons remaining. Curriculum coverage does not establish mastery or completion of every laboratory.

## **BankDBRE capstone evolution**

| Version  | Lesson | Capability               | Regression tests |
| -------- | ------ | ------------------------ | ---------------- |
| v0.1     | 33     | Reliability fundamentals | Baseline         |
| v0.2     | 34     | High availability        | 8                |
| v0.3     | 35     | Backup and restore       | 16               |
| v0.4     | 36     | Disaster recovery        | 26               |
| v0.5     | 37     | Replication              | 36               |
| v0.6     | 38     | Production maintenance   | 46               |
| **v0.7** | **39** | **Capacity planning**    | **59 passed**    |
| v0.8     | 40     | Observability            | Next             |
| v0.9     | 41     | Incident response        | Pending          |
| v0.10    | 42     | Chaos engineering        | Pending          |
| v0.11    | 43     | Zero-downtime migration  | Pending          |
| v1.0     | 44     | Enterprise DBRE capstone | Pending          |

020406080v0.2v0.3v0.4v0.5v0.6v0.7

# **Next lesson — Lesson 40**

## **Database Observability Engineering**

Lesson 40 will integrate the reliability, replication, maintenance and capacity models into a unified database observability architecture.

| Area                      | Upcoming coverage                                    |
| ------------------------- | ---------------------------------------------------- |
| Observability foundations | Metrics, logs, traces, profiles                      |
| Instrumentation           | Counters, gauges, histograms, exemplars              |
| SQL Server                | DMVs, Query Store, Extended Events                   |
| PostgreSQL                | Statistics views, pg_stat_statements, auto_explain   |
| MySQL                     | Performance Schema, sys schema, InnoDB metrics       |
| Telemetry engineering     | OpenTelemetry, collectors, exporters                 |
| Monitoring                | Prometheus, Grafana, Azure Monitor                   |
| Alert engineering         | SLO burn rates, anomaly detection, alert correlation |
| Capacity integration      | Saturation, growth and exhaustion monitoring         |
| Banking                   | Payment tracing, audit correlation and correctness   |
| Capstone                  | BankDBRE v0.7 → v0.8                                 |

### **Reusable lesson prompt**

Start Lesson 40 — Database Observability Engineering. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB observability architecture, monitoring versus observability, metrics, logs, distributed traces, continuous profiling, RED and USE methodologies, golden signals, counters, gauges, histograms, summaries, exemplars, metric cardinality, telemetry sampling, aggregation, percentiles, coordinated omission, telemetry pipelines, OpenTelemetry SDK and Collector, OTLP, Prometheus exporters, recording rules, PromQL, Grafana dashboards, Alertmanager, Azure Monitor, Log Analytics, KQL, SQL Server DMVs, Query Store, Extended Events, wait statistics, performance counters, PostgreSQL statistics collector architecture, pg_stat_activity, pg_stat_statements, pg_stat_io, auto_explain, logging and wait events, MySQL Performance Schema, sys schema, statement digests, InnoDB metrics, workload baselining, query fingerprinting, plan regression detection, blocking and deadlock diagnostics, CPU and memory pressure, storage latency, transaction log monitoring, replication transport and apply monitoring, backup and restore observability, maintenance telemetry, capacity forecasting integration, SLI and SLO instrumentation, multi-window multi-burn-rate alerting, anomaly detection, alert deduplication, alert fatigue, missing telemetry detection, observability platform reliability, sensitive financial data redaction, telemetry retention and cost, enterprise banking transaction correlation, production dashboards, source-code investigation, controlled laboratories, production runbooks, architecture decision records and BankDBRE v0.7 to v0.8 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 40&#x20;
