# **Lesson 004 — Non-functional Requirements and Quality Attributes**

From this lesson onward, we will start directly with the learning content. We will remove the introductory metadata card, MiniSystem development, ZIP files, project progress dashboards and project-specific regression reports.

We will retain our 20-section learning standard, detailed technical explanations, mathematics, internal diagrams, C#/.NET examples, enterprise banking scenarios and practical laboratories. No knowledge assessment.

# **1. Lesson context and engineering motivation**

## **1.1 What makes a system good?**

In Lesson 003, we studied functional and business requirements, which define what a system must accomplish.

However, two systems can implement exactly the same functional requirements while having completely different engineering characteristics.

Consider two hypothetical banking systems.

| Characteristic         | System A   | System B                 |
| ---------------------- | ---------- | ------------------------ |
| Transfer money         | Supported  | Supported                |
| Retrieve balance       | Supported  | Supported                |
| Generate statements    | Supported  | Supported                |
| p99 response time      | 5 seconds  | 100 milliseconds         |
| Throughput             | 100 TPS    | 50,000 TPS               |
| Availability           | 99%        | 99.999%                  |
| Recovery time          | 24 hours   | 30 seconds               |
| Deployment downtime    | 2 hours    | Zero                     |
| Horizontal scalability | Limited    | Supported                |
| Operational visibility | Basic logs | Metrics, logs and traces |

Both systems provide the same business functionality.

However, their architectures, infrastructure, algorithms, operational processes and engineering costs could be fundamentally different.

These differences are described through **non-functional requirements (NFRs) and quality attributes**.

## **1.2 Why quality attributes drive architecture**

Functional requirements frequently determine the responsibilities of components.

Quality attributes frequently determine how those components must be organized, deployed, connected, protected and operated.

Quality attributes influence architectural decisions across the entire system.

For example:

| Quality requirement   | Potential architectural tactics                 |
| --------------------- | ----------------------------------------------- |
| Low read latency      | Caching, indexing, data locality                |
| High write throughput | Partitioning, batching, asynchronous processing |
| High availability     | Redundancy, replication, failover               |
| Strong consistency    | Transactions, consensus, synchronization        |
| Fault tolerance       | Isolation, redundancy, fault detection          |
| Maintainability       | Modular architecture, stable interfaces         |
| Security              | Trust boundaries, access control, encryption    |
| Recoverability        | Backups, transaction logs, recovery automation  |

These mechanisms introduce costs and trade-offs. Adding replication may improve availability but increase consistency complexity. Adding caching may reduce latency but introduce stale data.

A solution architect must understand these relationships rather than simply memorize architectural patterns.

# **2. Prerequisites and learning objectives**

This lesson builds upon systems thinking, component boundaries, functional requirements, business rules and formal behavioral specifications.

By the end of the lesson, we will have covered the following engineering domains.

| Domain                   | Topics                                                    |
| ------------------------ | --------------------------------------------------------- |
| Requirements engineering | Functional requirements, NFRs, constraints                |
| Software quality         | ISO/IEC 25010, quality characteristics                    |
| Performance engineering  | Latency, throughput, utilization, saturation              |
| Scalability              | Vertical scaling, horizontal scaling, elasticity          |
| Reliability engineering  | Availability, reliability, durability, resilience         |
| Disaster recovery        | RPO, RTO, recovery mechanisms                             |
| Software architecture    | Quality attribute scenarios, architectural tactics        |
| Service reliability      | SLI, SLO, SLA, error budgets                              |
| Security                 | Confidentiality, integrity, authentication, authorization |
| Software engineering     | Maintainability, modifiability, testability               |
| Operations               | Observability, deployability, operability                 |
| Architecture evaluation  | ATAM, utility trees, sensitivity points                   |
| Economics                | Cost efficiency, unit economics, sustainability           |

We will introduce the mathematical foundations today and revisit them in much greater depth during Phase 02 — Performance, Mathematics and Measurement Fundamentals.

# **3. Terminology and foundational concepts**

## **3.1 Functional requirements versus non-functional requirements**

A functional requirement specifies a behavior that the system must provide.

A non-functional requirement specifies a quality, constraint or operating condition associated with the system.

| Functional requirement  | Non-functional requirement                                     |
| ----------------------- | -------------------------------------------------------------- |
| Authenticate a customer | Authentication p99 latency must not exceed 200 ms              |
| Transfer money          | Transfers must preserve financial invariants under concurrency |
| Retrieve transactions   | Support 10,000 queries per second                              |
| Store financial records | Committed records must survive specified failures              |
| Generate statements     | Complete daily processing before 06:00                         |
| Search customers        | Return results within 500 ms at p95                            |
| Upload documents        | Encrypt documents in transit and at rest                       |
| Process payments        | Recover service within 15 minutes after a regional outage      |

The distinction is not always absolute.

For example, authentication is functional behavior, while resistance to unauthorized access is a security quality. Security requirements can therefore contain both functional and non-functional elements.

## **3.2 Requirement, quality attribute, constraint and tactic**

These terms are related but not interchangeable.

| Concept               | Meaning                                       | Example                                      |
| --------------------- | --------------------------------------------- | -------------------------------------------- |
| Quality attribute     | Dimension of system quality                   | Performance                                  |
| Quality requirement   | Required level of quality                     | p99 latency ≤ 200 ms                         |
| Constraint            | Restriction on possible solutions             | Must operate within an approved Azure region |
| Architectural tactic  | Design decision intended to influence quality | Introduce caching                            |
| Architectural pattern | Reusable structural solution                  | Cache-aside                                  |
| Metric                | Quantitative measurement                      | Request duration                             |
| Target                | Desired metric value                          | 99.99% availability                          |
| Mechanism             | Concrete implementation                       | Redis cache                                  |

Consider this progression:

Quality attribute

**Performance**

Quality requirement

**p99 balance inquiry latency ≤ 100 ms**

Architectural tactic

**Reduce repeated storage access**

Architectural pattern

**Cache-aside**

Implementation mechanism

**Redis and ASP.NET Core**

Verification

**Measure latency and balance freshness under load**

A common engineering mistake is to confuse a mechanism with a requirement.

"Use Redis" is generally not a performance requirement. It is a proposed implementation decision.

## **3.3 Quality attribute taxonomy**

Quality attributes can be grouped into several engineering dimensions.

| Dimension            | Quality attributes                            |
| -------------------- | --------------------------------------------- |
| Runtime behavior     | Performance, responsiveness, throughput       |
| Growth               | Scalability, elasticity, capacity             |
| Dependability        | Availability, reliability, durability         |
| Failure management   | Resilience, fault tolerance, recoverability   |
| Trust                | Security, privacy, integrity, safety          |
| Evolution            | Maintainability, modifiability, extensibility |
| Engineering          | Testability, analyzability, reusability       |
| Operations           | Observability, operability, deployability     |
| Integration          | Compatibility, interoperability               |
| Environment          | Portability, adaptability                     |
| Human interaction    | Usability, accessibility                      |
| Economics            | Cost efficiency, resource efficiency          |
| Environmental impact | Sustainability, energy efficiency             |

Not every attribute is equally important for every system.

A payment ledger prioritizes correctness and durability. A video streaming platform may prioritize throughput, availability and playback continuity. A medical device may prioritize safety and predictable response times.

## **3.4 ISO/IEC 25010 software quality model**

ISO/IEC 25010 provides a standardized framework for evaluating system and software product quality.

The 2023 product quality model contains nine top-level characteristics.

### **ISO/IEC 25010:2023 — Product quality model**

**Functional suitability**

Completeness, correctness, appropriateness

**Performance efficiency**

Time behavior, resources, capacity

**Compatibility**

Coexistence and interoperability

**Interaction capability**

Learnability, interaction and user assistance

**Reliability**

Availability, fault tolerance and recovery

**Security**

Confidentiality, integrity and authenticity

**Maintainability**

Modularity, analysis, modification and testing

**Flexibility**

Adaptability, scalability and replaceability

**Safety**

Risk identification and safe operation

Top-level characteristics with selected explanatory examples, rather than an exhaustive reproduction of the standard.

The older 2011 edition is also widely referenced in architecture books. It has eight top-level characteristics and uses terms such as usability and portability.

The 2023 revision introduces an updated classification, including interaction capability, flexibility and safety.

Architects should identify which edition they are using when referencing a formal quality model.

# **4. Conceptual mental models**

## **4.1 Quality attributes are architectural drivers**

An architectural driver is a requirement or constraint that significantly influences the architecture.

For example, suppose we are designing a banking platform.

| Requirement                        | Architectural significance                              |
| ---------------------------------- | ------------------------------------------------------- |
| Support 100 users                  | May permit a simple application server                  |
| Support 10 million users           | Requires capacity and distribution analysis             |
| Survive a server failure           | Requires redundancy and failure detection               |
| Survive an entire region failure   | Requires regional recovery architecture                 |
| Prevent duplicate payments         | Requires durable idempotency semantics                  |
| Preserve acknowledged transactions | Requires appropriate durability guarantees              |
| Deploy without interruption        | Requires compatible deployment and migration mechanisms |

The more demanding the quality requirements, the more carefully the architecture must address failure domains, resource limits, coordination and operational complexity.

## **4.2 Quality attributes as a multidimensional optimization problem**

There is rarely one architecture that simultaneously maximizes every desirable property.

Simple centralized architecture

Distributed architecture

Illustrative qualitative scores only. Neither architecture universally possesses these characteristics.

A centralized architecture may offer simpler consistency and lower operational costs.

A distributed architecture may offer greater capacity and failure isolation but introduce network failures, coordination overhead and operational complexity.

The correct choice depends on the workload and requirements.

## **4.3 Local optimization versus global optimization**

Suppose an engineer optimizes a database query from 100 ms to 10 ms.

However, the complete request also spends:

| Component              | Original duration |
| ---------------------- | ----------------- |
| Network                | 50 ms             |
| Authentication         | 30 ms             |
| Application processing | 20 ms             |
| Database               | 100 ms            |
| External service       | 300 ms            |
| Total                  | 500 ms            |

After optimization, the request takes 410 ms.

The database operation improved by 90%, but end-to-end latency improved by only 18%.

This demonstrates why quality attributes must be evaluated at the system boundary, not merely at individual components.

## **4.4 Emergent quality attributes**

Many quality attributes emerge from interactions between components.

A service may be individually reliable, but the complete system may be unreliable because it depends synchronously on many other services.

A database may be fast, but the complete application may be slow because it performs hundreds of sequential database queries.

A component may be secure, but the system may be insecure because trust boundaries are incorrectly designed.

System-level quality is not simply the sum of component-level quality.

# **5. Mathematical foundations and formal definitions**

## **5.1 Multi-objective architecture optimization**

Let \\(x\\) represent an architectural configuration.

Its quality attributes can be modeled as a vector:

\\[ Q(x)= \begin{bmatrix} Latency(x)\\\ Throughput(x)\\\ Availability(x)\\\ Cost(x)\\\ Maintainability(x) \end{bmatrix} \\]

The architecture must satisfy constraints such as:

\\[ Latency\_{p99}(x)\leq200ms \\]

\\[ Throughput(x)\geq10000 \\]

\\[ Availability(x)\geq0.9999 \\]

\\[ Cost(x)\leq Budget \\]

There may be multiple feasible architectures.

A weighted utility function can help compare alternatives:

\\[ U(x)=\sum\_{i=1}^{n}w_i u_i(x) \\]

Where \\(w_i\\) is the importance assigned to a quality attribute and \\(u_i(x)\\) is its normalized utility.

Hard requirements should remain constraints. A high performance score should not compensate for violating a mandatory financial safety invariant.

## **5.2 Pareto optimality**

Architecture \\(A\\) dominates architecture \\(B\\) if \\(A\\) is at least as good in every considered objective and strictly better in at least one.

An architecture is Pareto optimal when no other candidate dominates it.

Pareto frontier

Dominated alternatives

Both cost and latency are minimized. Better alternatives are toward the lower-left.

Architecture A is inexpensive but relatively slow. Architecture D is fast but expensive. B and C represent intermediate trade-offs.

There is no universally best choice without additional business priorities.

## **5.3 Latency**

Latency measures elapsed time between defined events.

For an end-to-end request:

\\[ T\_{response}=T\_{completion}-T\_{arrival} \\]

A simplified decomposition is:

\\[ T\_{response}= T\_{network}+T\_{queue}+T\_{service} \\]

Service time may itself include CPU processing, database access, storage I/O and downstream calls.

The measurement boundary must always be specified.

## **5.4 Throughput**

Throughput is the number of completed operations per unit of time.

\\[ X=\frac{N\_{completed}}{\Delta t} \\]

For example:

\\[ X=\frac{600000}{60}=10000 \\]

The system completes 10,000 operations per second.

Common throughput units include:

| Unit     | Meaning                            |
| -------- | ---------------------------------- |
| RPS      | Requests per second                |
| QPS      | Queries per second                 |
| TPS      | Transactions per second            |
| IOPS     | Input/output operations per second |
| MB/s     | Megabytes transferred per second   |
| Events/s | Events processed per second        |

These units are not interchangeable. One business transaction may generate multiple requests, queries and storage operations.

## **5.5 Goodput**

Goodput measures useful successfully completed work.

\\[ Goodput=\frac{UsefulSuccessfulOperations}{Time} \\]

Suppose a system handles 10,000 requests per second, but 2,000 are retries and 500 are unsuccessful original operations.

Under the assumption that these categories do not overlap:

\\[ Goodput=10000-2000-500 \\]

\\[ Goodput=7500\ operations/s \\]

High throughput does not necessarily mean high business productivity.

## **5.6 Utilization**

For a single resource:

\\[ U=\frac{BusyTime}{ObservationTime} \\]

If a CPU core is busy for 80 seconds during a 100-second interval:

\\[ U=0.8=80\\% \\]

For a simplified homogeneous server pool:

\\[ \rho=\frac{\lambda}{c\mu} \\]

Where:

- \\(\lambda\\): arrival rate.
- \\(\mu\\): service rate per server.
- \\(c\\): number of servers.

As utilization approaches saturation, queueing delays can grow rapidly.

## **5.7 Little's Law**

For a stable system under appropriate long-run averaging conditions:

\\[ L=\lambda W \\]

Where \\(L\\) is the average number of operations in the system, \\(\lambda\\) is throughput and \\(W\\) is average time in the system.

### **Little's Law — Interactive engineering model**

Throughput

**1,000 requests/s**

Average response time

**100 ms**

Average in-flight operations

# **100**

Calculation\\(L=1000\times0.1\\)

Dots represent illustrative occupancy, not individual requests at large values.

This relationship is fundamental to connection pools, thread pools, queues and concurrency capacity planning.

## **5.8 Availability**

Time-based availability can be defined as:

\\[ A=\frac{Uptime}{Uptime+Downtime} \\]

Request-based availability may instead be defined as:

\\[ A=\frac{GoodRequests}{EligibleRequests} \\]

These definitions can produce different results, especially when traffic varies over time.

## **5.9 Reliability**

Reliability describes the probability that a system performs its required function without failure over a specified interval and under specified conditions.

\\[ R(t)=P(T\_{failure}>t) \\]

Under a constant failure-rate exponential model:

\\[ R(t)=e^{-\lambda_f t} \\]

Where \\(\lambda_f\\) is the failure rate.

The constant failure-rate assumption is a mathematical simplification, not a universal property of software systems.

## **5.10 Maintainability**

Maintainability can be modeled probabilistically as the ability to restore or modify a system within a specified period.

For a simplified exponential repair model:

\\[ M(t)=1-e^{-\mu_r t} \\]

Where \\(\mu_r\\) is the repair rate.

Real software maintenance time depends on code structure, documentation, team knowledge, tooling, deployment safety and incident complexity.

# **6. Internal architecture and quality attribute mechanisms**

## **6.1 Performance efficiency**

Performance efficiency describes how effectively a system satisfies timing and workload requirements using available resources.

It includes time behavior, resource utilization and capacity.

### **End-to-end request processing**

Every component contributes to end-to-end latency.

Typical sources of delay include CPU execution, cache misses, garbage collection, thread scheduling, queueing, lock contention, network round trips, disk I/O and external dependencies.

## **6.2 Latency distributions and percentiles**

An average can conceal severe delays affecting a minority of requests.

Consider 10,000 hypothetical requests.

| Latency  | Requests |
| -------- | -------- |
| 20 ms    | 5,000    |
| 40 ms    | 3,000    |
| 100 ms   | 1,500    |
| 500 ms   | 400      |
| 2,000 ms | 100      |

01.5K3K4.5K6K20 ms40 ms100 ms500 ms2,000 ms

The mean latency is:

\\[ \bar{x}= \frac{\sum_i n_i x_i}{\sum_i n_i} \\]

\\[ \bar{x}=77ms \\]

Using the nearest-rank percentile definition:

| Statistic | Latency  |
| --------- | -------- |
| Minimum   | 20 ms    |
| p50       | 20 ms    |
| p80       | 40 ms    |
| p95       | 100 ms   |
| p99       | 500 ms   |
| p99.9     | 2,000 ms |
| Maximum   | 2,000 ms |

The mean is only 77 ms, yet some customers experience two-second responses.

For user-facing systems, tail latency is often more informative than the average alone.

## **6.3 Interactive percentile visualization**

### **Understanding latency percentiles**

Selected percentile

# **p99**

Latency threshold

# **500 ms**

p50

p95

p100

At least 99% of requests complete within 500 ms in this illustrative dataset.

We will study quantile estimation, histogram structures, HDR histograms and measurement bias in Lesson 017.

## **6.4 Scalability**

Scalability is the ability of a system to accommodate increasing workload by changing its resource capacity or architecture while maintaining acceptable quality.

### **Vertical scaling versus horizontal scaling**

**Vertical scaling**

Increase CPU, memory or storage capacity of an individual node.

**Horizontal scaling**

Increase the number of cooperating nodes.

| Characteristic            | Vertical                   | Horizontal              |
| ------------------------- | -------------------------- | ----------------------- |
| Implementation complexity | Usually lower              | Usually higher          |
| Maximum capacity          | Hardware-limited           | Potentially much larger |
| Coordination overhead     | Lower                      | Higher                  |
| Failure isolation         | Limited without redundancy | Potentially better      |
| State management          | Simpler                    | More complex            |
| Scaling granularity       | Machine size               | Node count              |

## **6.5 Scalability efficiency**

Let \\(X(N)\\) be throughput with \\(N\\) processing nodes.

Speedup:

\\[ S(N)=\frac{X(N)}{X(1)} \\]

Scaling efficiency:

\\[ E(N)=\frac{S(N)}{N} \\]

Suppose one server processes 1,000 RPS and eight servers process 6,000 RPS.

\\[ S(8)=6 \\]

\\[ E(8)=\frac{6}{8}=75\\% \\]

The system scales, but not linearly.

## **6.6 Elasticity**

Elasticity describes the ability to adjust resource capacity dynamically in response to workload changes.

Scalability is about supporting growth. Elasticity is about matching capacity to changing demand over time.

Workload demandProvisioned capacity

030609012000:0003:0006:0009:0012:0015:0018:0021:0024:00

Illustrative autoscaling behavior. Capacity temporarily falls below demand because provisioning is not instantaneous.

Elasticity introduces control-system concerns:

| Mechanism          | Purpose                               |
| ------------------ | ------------------------------------- |
| Scaling threshold  | Determine when scaling is necessary   |
| Cooldown           | Prevent excessive scaling actions     |
| Hysteresis         | Prevent oscillation around thresholds |
| Minimum capacity   | Maintain baseline readiness           |
| Maximum capacity   | Bound cost and resource usage         |
| Predictive scaling | Provision ahead of expected demand    |
| Warm capacity      | Reduce startup delays                 |

Autoscaling cannot repair every bottleneck. Adding application servers may make an overloaded database worse.

## **6.7 Availability**

Availability measures whether a system is accessible and able to provide its required service when needed.

Availability can be improved through redundancy, health checks, failover, replication and fault isolation.

\#chatgpt-mermaid-\_r_5s6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5s6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5s6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5s6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5s6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5s6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5s6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5s6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5s6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5s6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5s6\_ p{margin:0;}#chatgpt-mermaid-\_r_5s6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5s6\_ .label text,#chatgpt-mermaid-\_r_5s6\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ .node rect,#chatgpt-mermaid-\_r_5s6\_ .node circle,#chatgpt-mermaid-\_r_5s6\_ .node ellipse,#chatgpt-mermaid-\_r_5s6\_ .node polygon,#chatgpt-mermaid-\_r_5s6\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .rough-node .label text,#chatgpt-mermaid-\_r_5s6\_ .node .label text,#chatgpt-mermaid-\_r_5s6\_ .image-shape .label,#chatgpt-mermaid-\_r_5s6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5s6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .rough-node .label,#chatgpt-mermaid-\_r_5s6\_ .node .label,#chatgpt-mermaid-\_r_5s6\_ .image-shape .label,#chatgpt-mermaid-\_r_5s6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5s6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5s6\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s6\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s6\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5s6\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5s6\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5s6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5s6\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5s6\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5s6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5s6\_ .icon-shape,#chatgpt-mermaid-\_r_5s6\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5s6\_ .icon-shape p,#chatgpt-mermaid-\_r_5s6\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5s6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5s6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5s6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5s6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5s6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5s6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5s6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5s6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5s6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5s6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5s6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5s6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5s6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5s6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .node rect,#chatgpt-mermaid-\_r_5s6\_ .node circle,#chatgpt-mermaid-\_r_5s6\_ .node ellipse,#chatgpt-mermaid-\_r_5s6\_ .node polygon,#chatgpt-mermaid-\_r_5s6\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5s6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5s6\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5s6\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5s6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientsLoad balancerApplication instance AApplication instance BApplication instance CDatabase primaryDatabase replica

This architecture contains redundant application instances, but its actual availability still depends on the load balancer, database failover mechanism, network, identity infrastructure and other dependencies.

Redundancy does not automatically eliminate single points of failure.

## **6.8 Reliability**

Reliability concerns uninterrupted correct operation over time.

Consider two systems during a 30-day period.

| System | Failures | Total downtime |
| ------ | -------- | -------------- |
| A      | 1        | 10 minutes     |
| B      | 100      | 10 minutes     |

Both have the same time-based availability.

However, System A has fewer interruptions and may be more reliable for long-running transactions.

Availability and reliability are related but distinct.

## **6.9 Durability**

Durability concerns whether acknowledged data survives specified failures.

For a banking transaction:

Durable transaction logDatabaseApplicationDurable transaction logDatabaseApplication#chatgpt-mermaid-\_r_5s7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5s7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5s7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5s7\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5s7\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5s7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5s7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5s7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5s7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5s7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5s7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5s7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s7\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5s7\_ p{margin:0;}#chatgpt-mermaid-\_r_5s7\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_5s7\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5s7\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5s7\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5s7\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5s7\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5s7\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5s7\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5s7\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5s7\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5s7\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5s7\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_5s7\_ .labelText,#chatgpt-mermaid-\_r_5s7\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5s7\_ .loopText,#chatgpt-mermaid-\_r_5s7\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5s7\_ .sectionTitle,#chatgpt-mermaid-\_r_5s7\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5s7\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_5s7\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5s7\_ .noteText,#chatgpt-mermaid-\_r_5s7\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5s7\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5s7\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5s7\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5s7\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5s7\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5s7\_ .actor-man circle,#chatgpt-mermaid-\_r_5s7\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_5s7\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5s7\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5s7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5s7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5s7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Commit transactionPersist required log recordsPersistence confirmedCommit acknowledged

A durability guarantee must identify the failures it covers.

| Failure                | Potential protection               |
| ---------------------- | ---------------------------------- |
| Application crash      | Persistent database                |
| Database process crash | WAL and crash recovery             |
| Operating system crash | Correct storage flush semantics    |
| Storage device failure | Storage redundancy                 |
| Server destruction     | Replication or recoverable backups |
| Regional disaster      | Cross-region recovery architecture |
| Accidental deletion    | Point-in-time recovery             |
| Malicious modification | Protected and immutable backups    |

Durability does not mean that data is impossible to lose under every conceivable failure.

## **6.10 Consistency**

Consistency has several meanings in system design.

| Type                   | Meaning                                                 |
| ---------------------- | ------------------------------------------------------- |
| Business consistency   | Domain invariants remain satisfied                      |
| ACID consistency       | Transactions preserve defined integrity constraints     |
| Linearizability        | Operations appear atomic and respect real-time ordering |
| Sequential consistency | Operations appear in a valid shared sequential order    |
| Causal consistency     | Causally related operations preserve their ordering     |
| Eventual consistency   | Replicas converge under appropriate conditions          |
| Bounded staleness      | Reads are limited by a defined staleness bound          |

A system can be eventually consistent across replicas while maintaining strict financial invariants within an authoritative transactional ledger.

Consistency must always be specified in relation to operations and observable guarantees.

## **6.11 Resilience, fault tolerance and recoverability**

| Attribute       | Central question                                                |
| --------------- | --------------------------------------------------------------- |
| Fault tolerance | Can the system continue operating despite specified faults?     |
| Resilience      | Can the system withstand, adapt to and recover from disruption? |
| Recoverability  | Can the system restore required service and data?               |
| Robustness      | Can the system handle invalid inputs and adverse conditions?    |
| Reliability     | How consistently does the system operate correctly?             |
| Availability    | Is the required service usable when needed?                     |

Resilience concerns the depth and duration of degradation as well as the ability to restore service.

## **6.12 RPO and RTO**

Recovery Point Objective (RPO) defines the acceptable recovery-point gap, commonly expressed as the maximum tolerable amount of data loss measured in time.

Recovery Time Objective (RTO) defines the target duration for restoring a disrupted service.

Suppose a disaster occurs at 10:00.

The latest recoverable data is from 09:55, and service is restored at 10:20.

The actual recovery-point gap is five minutes. The actual recovery time is twenty minutes.

If the requirements specify RPO ≤ 1 minute and RTO ≤ 15 minutes, both targets have been violated.

## **6.13 Security and privacy**

The classic security model is the CIA triad.

Confidentiality protects information from unauthorized disclosure. Integrity protects information from unauthorized or incorrect modification. Availability protects authorized access to required services.

Additional security properties include authenticity, accountability, authorization, non-repudiation and auditability.

Privacy concerns the appropriate collection, processing, retention, disclosure and deletion of personal information.

A system can be technically secure while still violating privacy expectations through excessive data collection or inappropriate processing.

## **6.14 Maintainability and modifiability**

Maintainability describes the effectiveness and efficiency with which a system can be analyzed, corrected, tested and evolved.

Modifiability focuses specifically on the effort and risk associated with changes.

Consider two dependency structures.

**Highly coupled**

A change may propagate across many components.

**Modular boundaries**

Explicit interfaces can localize changes.

Useful maintainability indicators include change lead time, dependency complexity, change amplification, test execution time, defect escape rate and the effort required to understand a component.

No single code metric establishes maintainability.

## **6.15 Testability**

Testability describes how effectively the system supports verification.

Architectural mechanisms include dependency injection, deterministic components, controllable clocks, replaceable external dependencies, test fixtures and observable outputs.

A service that depends directly on the system clock, production database and external network is harder to test than a service with explicit interfaces for those dependencies.

## **6.16 Observability and operability**

Observability concerns the ability to infer internal system behavior from externally available signals.

The principal telemetry types are:

| Signal          | Purpose                             |
| --------------- | ----------------------------------- |
| Metrics         | Quantitative behavior over time     |
| Logs            | Detailed event records              |
| Traces          | Request execution across components |
| Profiles        | Resource consumption within code    |
| Business events | Domain-level outcomes               |

Operability is broader. It concerns the ability to deploy, configure, monitor, diagnose, maintain and recover a system safely.

A highly observable system can still be difficult to operate if recovery procedures are manual and fragile.

## **6.17 Compatibility, interoperability and portability**

| Attribute        | Definition                                           | Example                                      |
| ---------------- | ---------------------------------------------------- | -------------------------------------------- |
| Compatibility    | Ability to coexist or work with other components     | Two applications share infrastructure safely |
| Interoperability | Ability to exchange and meaningfully use information | Banking APIs exchange payment messages       |
| Portability      | Ability to move between environments                 | Deploy application on Azure or AWS           |
| Adaptability     | Ability to accommodate environmental changes         | Support new operating environments           |
| Replaceability   | Ability to substitute a component                    | Replace a message broker behind an interface |

A containerized application is not automatically cloud-portable. It may still depend on proprietary identity, storage, messaging and database services.

## **6.18 Usability and accessibility**

Usability concerns how effectively and efficiently users accomplish their goals.

Accessibility concerns whether people with different abilities can use the system.

Potential measurable requirements include task completion rates, error rates, keyboard navigation, screen-reader compatibility, contrast and conformance to applicable WCAG criteria.

Accessibility should be considered during requirements and architecture design, not added only after implementation.

## **6.19 Cost efficiency and sustainability**

Cost efficiency measures useful outcomes relative to financial expenditure.

\\[ CostPerOperation= \frac{TotalAllocatedCost}{SuccessfulOperations} \\]

Sustainability may include energy consumption, carbon intensity, resource utilization and hardware lifecycle impacts.

A system with unnecessary replication, excessive telemetry and permanently overprovisioned infrastructure can be expensive and resource-inefficient.

These concerns must be balanced against reliability, safety and performance requirements.

# **7. Detailed algorithms and architectural tactics**

An architectural tactic is a design decision intended to influence a quality attribute.

A pattern usually combines multiple tactics into a reusable architectural structure.

## **7.1 Performance tactics**

| Tactic                     | Mechanism                                |
| -------------------------- | ---------------------------------------- |
| Reduce computational work  | Better algorithms and query optimization |
| Reduce repeated work       | Caching and memoization                  |
| Reduce communication       | Batching and data locality               |
| Increase concurrency       | Asynchronous I/O and parallel execution  |
| Increase resources         | Scale up or scale out                    |
| Manage demand              | Rate limiting and admission control      |
| Bound resource consumption | Bounded queues and connection pools      |
| Prioritize work            | Priority scheduling                      |
| Reduce data movement       | Compression and efficient serialization  |

## **7.2 Availability tactics**

Availability tactics can be divided into detecting faults, recovering from faults and preventing faults.

\#chatgpt-mermaid-\_r_5sp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5sp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5sp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5sp\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5sp\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5sp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5sp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5sp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5sp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5sp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sp\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5sp\_ p{margin:0;}#chatgpt-mermaid-\_r_5sp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5sp\_ .label text,#chatgpt-mermaid-\_r_5sp\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ .node rect,#chatgpt-mermaid-\_r_5sp\_ .node circle,#chatgpt-mermaid-\_r_5sp\_ .node ellipse,#chatgpt-mermaid-\_r_5sp\_ .node polygon,#chatgpt-mermaid-\_r_5sp\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .rough-node .label text,#chatgpt-mermaid-\_r_5sp\_ .node .label text,#chatgpt-mermaid-\_r_5sp\_ .image-shape .label,#chatgpt-mermaid-\_r_5sp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5sp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .rough-node .label,#chatgpt-mermaid-\_r_5sp\_ .node .label,#chatgpt-mermaid-\_r_5sp\_ .image-shape .label,#chatgpt-mermaid-\_r_5sp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5sp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5sp\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sp\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sp\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5sp\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5sp\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sp\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5sp\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5sp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5sp\_ .icon-shape,#chatgpt-mermaid-\_r_5sp\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5sp\_ .icon-shape p,#chatgpt-mermaid-\_r_5sp\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5sp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5sp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5sp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5sp\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5sp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5sp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5sp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5sp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5sp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5sp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5sp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5sp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5sp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .node rect,#chatgpt-mermaid-\_r_5sp\_ .node circle,#chatgpt-mermaid-\_r_5sp\_ .node ellipse,#chatgpt-mermaid-\_r_5sp\_ .node polygon,#chatgpt-mermaid-\_r_5sp\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5sp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5sp\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5sp\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5sp\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Availability tacticsDetect faultsRecover from faultsPrevent faultsHealth checksHeartbeatsTimeoutsFailoverReplicationRestart and recoveryResource isolationInput validationPredictive maintenance

A health check must be designed carefully. Incorrect health detection can trigger unnecessary failover and create additional failures.

## **7.3 Security tactics**

| Category  | Tactics                                |
| --------- | -------------------------------------- |
| Identify  | Authentication, identity federation    |
| Authorize | RBAC, ABAC, least privilege            |
| Protect   | Encryption, network segmentation       |
| Detect    | Security monitoring, anomaly detection |
| Resist    | Rate limiting, input validation        |
| Recover   | Credential rotation, protected backups |
| Audit     | Tamper-resistant audit records         |

## **7.4 Modifiability tactics**

| Tactic                        | Engineering effect                          |
| ----------------------------- | ------------------------------------------- |
| Encapsulation                 | Hide implementation decisions               |
| Information hiding            | Limit knowledge of internal state           |
| Stable interfaces             | Reduce dependency on implementation         |
| Dependency inversion          | Depend on abstractions                      |
| High cohesion                 | Group related responsibilities              |
| Low coupling                  | Reduce change propagation                   |
| Deferred binding              | Select implementation later                 |
| Configuration externalization | Change selected behavior without rebuilding |

## **7.5 Queue management and overload protection**

An unbounded queue may allow a service to accept work faster than it can complete it.

Suppose:

\\[ \lambda=1200\ requests/s \\]

\\[ \mu=1000\ requests/s \\]

The backlog grows at approximately:

\\[ \lambda-\mu=200\ requests/s \\]

After 60 seconds:

\\[ Backlog=12000 \\]

Without admission control, the system may experience increasing latency, memory consumption and eventual failure.

A bounded queue allows the system to reject or defer work when capacity is exhausted.

\#chatgpt-mermaid-\_r_5sq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5sq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5sq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5sq\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5sq\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5sq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5sq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5sq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5sq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5sq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sq\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5sq\_ p{margin:0;}#chatgpt-mermaid-\_r_5sq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5sq\_ .label text,#chatgpt-mermaid-\_r_5sq\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ .node rect,#chatgpt-mermaid-\_r_5sq\_ .node circle,#chatgpt-mermaid-\_r_5sq\_ .node ellipse,#chatgpt-mermaid-\_r_5sq\_ .node polygon,#chatgpt-mermaid-\_r_5sq\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .rough-node .label text,#chatgpt-mermaid-\_r_5sq\_ .node .label text,#chatgpt-mermaid-\_r_5sq\_ .image-shape .label,#chatgpt-mermaid-\_r_5sq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5sq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .rough-node .label,#chatgpt-mermaid-\_r_5sq\_ .node .label,#chatgpt-mermaid-\_r_5sq\_ .image-shape .label,#chatgpt-mermaid-\_r_5sq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5sq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5sq\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sq\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sq\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5sq\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5sq\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sq\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5sq\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5sq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5sq\_ .icon-shape,#chatgpt-mermaid-\_r_5sq\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5sq\_ .icon-shape p,#chatgpt-mermaid-\_r_5sq\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5sq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5sq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5sq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5sq\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5sq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5sq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5sq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5sq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5sq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5sq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5sq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5sq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5sq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .node rect,#chatgpt-mermaid-\_r_5sq\_ .node circle,#chatgpt-mermaid-\_r_5sq\_ .node ellipse,#chatgpt-mermaid-\_r_5sq\_ .node polygon,#chatgpt-mermaid-\_r_5sq\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5sq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5sq\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5sq\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5sq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestsCapacity available?Bounded queueReject or deferWorker poolCompleted requestsYesNo

Rejecting some requests can protect the availability and goodput of the overall system.

## **7.6 Retry and timeout interactions**

Retries can improve the probability of completing operations affected by transient failures.

However, retries also increase workload.

For an independent per-attempt failure probability \\(p\\) and at most \\(k\\) total attempts:

\\[ E[Attempts]=\sum\_{i=0}^{k-1}p^i \\]

With \\(p=0.2\\) and three total attempts:

\\[ E[Attempts]=1+0.2+0.04=1.24 \\]

The expected request amplification is 24%.

This model assumes independent failures. During a shared outage, failures are often correlated, making retry behavior considerably more dangerous.

Architectural controls include deadlines, exponential backoff, jitter, retry budgets, idempotency and circuit breakers.

# **8. Quality attribute scenarios and internal diagrams**

## **8.1 Why vague NFRs are insufficient**

Consider the following statements:

| Vague requirement               | Missing information                           |
| ------------------------------- | --------------------------------------------- |
| The system must be fast         | Which operation, workload and latency target? |
| The system must be scalable     | What growth and resource budget?              |
| The system must be reliable     | Which failures and observation period?        |
| The system must be secure       | Which assets, threats and controls?           |
| The system must be maintainable | Which changes and acceptable effort?          |
| The system must recover quickly | Which failure, RPO and RTO?                   |

A quality attribute scenario converts an abstract quality goal into a concrete, evaluable requirement.

## **8.2 Six-part quality attribute scenario**

The Software Engineering Institute architecture approach commonly describes scenarios using six elements.

| Element          | Description                             |
| ---------------- | --------------------------------------- |
| Source           | Entity generating the stimulus          |
| Stimulus         | Event or condition affecting the system |
| Environment      | Operating conditions when it occurs     |
| Artifact         | Affected system or component            |
| Response         | Required system behavior                |
| Response measure | Observable acceptance threshold         |

## **8.3 Performance scenario**

| Element          | Specification                              |
| ---------------- | ------------------------------------------ |
| Source           | Authenticated banking customers            |
| Stimulus         | Submit account balance inquiries           |
| Environment      | Peak workload of 10,000 RPS                |
| Artifact         | Balance inquiry API                        |
| Response         | Retrieve and return authoritative balances |
| Response measure | p99 ≤ 200 ms, technical error rate ≤ 0.1%  |

The scenario should additionally specify the workload distribution, dataset size, measurement boundary and observation window.

## **8.4 Availability scenario**

| Element          | Specification                                                           |
| ---------------- | ----------------------------------------------------------------------- |
| Source           | Infrastructure failure                                                  |
| Stimulus         | One application instance becomes unavailable                            |
| Environment      | Normal production workload                                              |
| Artifact         | Payment API                                                             |
| Response         | Remove failed instance and route traffic to healthy instances           |
| Response measure | Restore normal routing within 10 seconds; no lost acknowledged payments |

## **8.5 Modifiability scenario**

| Element          | Specification                                                        |
| ---------------- | -------------------------------------------------------------------- |
| Source           | Product engineering team                                             |
| Stimulus         | Introduce a new transaction fee policy                               |
| Environment      | Normal development and release process                               |
| Artifact         | Payment pricing component                                            |
| Response         | Implement and deploy policy without modifying ledger semantics       |
| Response measure | Complete within two engineer-days and pass relevant regression tests |

## **8.6 Security scenario**

| Element          | Specification                                          |
| ---------------- | ------------------------------------------------------ |
| Source           | Unauthorized client                                    |
| Stimulus         | Request another customer's account information         |
| Environment      | Normal production operation                            |
| Artifact         | Account inquiry API                                    |
| Response         | Deny unauthorized access and record the security event |
| Response measure | No protected account data disclosed                    |

## **8.7 Recoverability scenario**

| Element          | Specification                                      |
| ---------------- | -------------------------------------------------- |
| Source           | Regional infrastructure outage                     |
| Stimulus         | Primary deployment becomes unavailable             |
| Environment      | Peak business processing                           |
| Artifact         | Payment processing platform                        |
| Response         | Recover service in secondary region                |
| Response measure | RTO ≤ 15 minutes and recovery-point gap ≤ 1 minute |

These are illustrative engineering targets, not approved requirements for a real bank.

# **9. Worked calculations and engineering examples**

## **9.1 Availability and the nines**

Assuming a 365-day year and time-based availability:

\\[ Downtime=(1-A)\times365\times24\times60 \\]

| Availability | Annual downtime | Average monthly downtime |
| ------------ | --------------- | ------------------------ |
| 90%          | 36.5 days       | 73 hours                 |
| 99%          | 3.65 days       | 7.3 hours                |
| 99.9%        | 8.76 hours      | 43.8 minutes             |
| 99.95%       | 4.38 hours      | 21.9 minutes             |
| 99.99%       | 52.56 minutes   | 4.38 minutes             |
| 99.999%      | 5.256 minutes   | 26.28 seconds            |
| 99.9999%     | 31.536 seconds  | 2.628 seconds            |

### **Availability and downtime calculator**

Availability target

99%

99.9%

99.95%

99.99%

99.999%

99.9999%

Measurement window

7 days30 days365 days

Permitted downtime within the selected window

# **4.320 minutes**

\\(D=(1-99.99/100)\times30\times86400\\)Assumes time-based availability with all time included in the measurement window.

## **9.2 Series availability**

Suppose a request requires four independent components, all of which must be operational.

\\[ A\_{system}=\prod\_{i=1}^{n}A_i \\]

If every component has 99.9% availability:

\\[ A\_{system}=0.999^4 \\]

\\[ A\_{system}=99.6006\\% \\]

API gateway

**99.9%**

Application service

**99.9%**

Identity service

**99.9%**

Database

**99.9%**

Combined availability

# **99.6006%**

A system composed of highly available components does not necessarily have equally high end-to-end availability.

## **9.3 Parallel redundancy**

For two independent replicas where either one is sufficient:

\\[ A\_{parallel}=1-(1-A_1)(1-A_2) \\]

If each replica has 99% availability:

\\[ A\_{parallel}=1-(0.01)^2 \\]

\\[ A\_{parallel}=99.99\\% \\]

### **Series versus parallel availability**

Series dependenciesParallel replicas

Number of components

**3**

Individual component availability99.9%Combined theoretical availability

# **99.7002999%**

Every component must be operational.

Assumes independent failures, sufficient replica capacity and ideal routing or failover. Shared dependencies are excluded.

In production, correlated failures frequently invalidate these simple independence assumptions.

For example, two replicas sharing the same power supply, network, software defect or database may fail simultaneously.

## **9.4 MTBF, MTTF and MTTR**

| Metric | Definition                                              |
| ------ | ------------------------------------------------------- |
| MTTF   | Mean time to failure                                    |
| MTBF   | Mean time between failures                              |
| MTTR   | Mean time to repair or restore, depending on definition |
| MTTD   | Mean time to detect                                     |
| MTTA   | Mean time to acknowledge                                |

For an alternating up/down model:

\\[ A=\frac{E[Uptime]}{E[Uptime]+E[Downtime]} \\]

Using MTBF to mean average operating time between failures:

\\[ A=\frac{MTBF}{MTBF+MTTR} \\]

Suppose:

\\[ MTBF=1000h \\]

\\[ MTTR=1h \\]

Then:

\\[ A=\frac{1000}{1001}=99.9001\\% \\]

Reducing MTTR to six minutes:

\\[ A=\frac{1000}{1000.1}=99.9900\\% \\]

Improving recovery can significantly improve availability even when the failure frequency remains unchanged.

## **9.5 Reliability over time**

For a constant failure rate of 0.001 failures/hour:

\\[ R(t)=e^{-0.001t} \\]

0%30%60%90%120%0500100015002000

This represents failure-free mission reliability under the exponential model. It is not the availability of a repairable service.

# **10. Architectural alternatives and quality attribute trade-offs**

## **10.1 Performance versus consistency**

Caching can reduce latency but introduce stale data.

\#chatgpt-mermaid-\_r_5un\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5un\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5un\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5un\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5un\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5un\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5un\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5un\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5un\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5un\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5un\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5un\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5un\_ p{margin:0;}#chatgpt-mermaid-\_r_5un\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5un\_ .label text,#chatgpt-mermaid-\_r_5un\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ .node rect,#chatgpt-mermaid-\_r_5un\_ .node circle,#chatgpt-mermaid-\_r_5un\_ .node ellipse,#chatgpt-mermaid-\_r_5un\_ .node polygon,#chatgpt-mermaid-\_r_5un\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .rough-node .label text,#chatgpt-mermaid-\_r_5un\_ .node .label text,#chatgpt-mermaid-\_r_5un\_ .image-shape .label,#chatgpt-mermaid-\_r_5un\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5un\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .rough-node .label,#chatgpt-mermaid-\_r_5un\_ .node .label,#chatgpt-mermaid-\_r_5un\_ .image-shape .label,#chatgpt-mermaid-\_r_5un\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5un\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5un\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5un\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5un\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5un\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5un\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5un\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5un\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5un\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5un\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5un\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5un\_ .icon-shape,#chatgpt-mermaid-\_r_5un\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5un\_ .icon-shape p,#chatgpt-mermaid-\_r_5un\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5un\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5un\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5un\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5un\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5un\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5un\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5un\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5un\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5un\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5un\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5un\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5un\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5un\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5un\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5un\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5un\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .node rect,#chatgpt-mermaid-\_r_5un\_ .node circle,#chatgpt-mermaid-\_r_5un\_ .node ellipse,#chatgpt-mermaid-\_r_5un\_ .node polygon,#chatgpt-mermaid-\_r_5un\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5un\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5un\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5un\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5un\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5un\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientApplicationCacheAuthoritative databaseInvalidation or refresh

A customer profile may tolerate a short delay before an update becomes visible.

An authoritative available balance used to authorize a payment generally requires a much stronger correctness guarantee.

The architecture should classify data according to its consistency requirements rather than apply one caching policy to everything.

## **10.2 Availability versus consistency**

During a network partition, a distributed read-write system cannot simultaneously guarantee linearizable consistency and availability for every request to non-failing nodes under the formal CAP model.

The trade-off applies during partitions, not as a universal requirement to choose two arbitrary properties at all times.

For banking:

| Operation                      | Potential policy                     |
| ------------------------------ | ------------------------------------ |
| View product catalog           | Serve cached data                    |
| View historical statements     | Allow bounded staleness              |
| View pending payment status    | Allow temporary uncertainty          |
| Authorize withdrawal           | Require authoritative funds decision |
| Commit ledger transaction      | Preserve financial invariants        |
| Display exchange-rate estimate | Permit defined staleness             |

We will study CAP and PACELC formally in Lesson 098.

## **10.3 Durability versus latency**

Consider three illustrative acknowledgment strategies.

| Strategy                                         | Latency tendency   | Failure protection                   |
| ------------------------------------------------ | ------------------ | ------------------------------------ |
| Acknowledge after memory update                  | Low                | Limited                              |
| Acknowledge after local durable commit           | Higher             | Local crash recovery                 |
| Acknowledge after synchronous remote persistence | Potentially higher | Additional failure-domain protection |

Actual guarantees depend on storage semantics, replication protocols and commit configuration.

A faster acknowledgment is not necessarily a better business outcome if acknowledged transactions can subsequently disappear.

## **10.4 Security versus usability**

Additional authentication and authorization controls may increase user friction.

Risk-based authentication can help balance these concerns by requiring stronger verification for higher-risk operations.

Security controls should be proportionate to the threats, assets and applicable obligations.

## **10.5 Observability versus cost**

Collecting every request trace and detailed log can improve diagnostic visibility but increase CPU, network, storage and telemetry costs.

Suppose a platform processes 10,000 requests/s and generates 5 KB of telemetry per request.

\\[ Volume=10000\times5000\times86400 \\]

\\[ Volume=4.32\ TB/day \\]

This is before compression, indexing, replication and retention overhead.

Sampling, aggregation and appropriate retention policies are therefore architectural concerns.

## **10.6 Maintainability versus performance**

A clean abstraction can improve maintainability but introduce allocations, indirection or additional execution overhead.

Conversely, a highly specialized implementation may improve performance but increase complexity and modification risk.

Optimization should be guided by measured bottlenecks rather than speculative elimination of abstractions.

## **10.7 Quality attribute trade-off matrix**

| Architectural decision | Benefits                    | Potential disadvantages              |
| ---------------------- | --------------------------- | ------------------------------------ |
| Caching                | Latency, throughput         | Staleness, invalidation complexity   |
| Replication            | Availability, read capacity | Cost, coordination, lag              |
| Sharding               | Write scalability           | Distributed queries, rebalancing     |
| Microservices          | Independent deployment      | Network and operational complexity   |
| Encryption             | Confidentiality             | CPU and key-management overhead      |
| Synchronous calls      | Immediate outcomes          | Dependency coupling                  |
| Asynchronous messaging | Isolation, buffering        | Delayed outcomes, duplicate handling |
| Redundancy             | Failure tolerance           | Infrastructure cost                  |
| Detailed telemetry     | Diagnosability              | Resource consumption, privacy risk   |
| Aggressive autoscaling | Elasticity                  | Oscillation, cost variability        |

Every important architectural decision should document both its intended benefits and its adverse consequences.

# **11. Performance, scalability and capacity engineering**

## **11.1 Queueing behavior near saturation**

For an idealized M/M/1 queue:

\\[ \rho=\frac{\lambda}{\mu} \\]

\\[ W=\frac{1}{\mu-\lambda} \\]

Where \\(W\\) is mean time in the system, including service.

The model assumes Poisson arrivals, exponentially distributed service times, one server and a stable workload with \\(\lambda<\mu\\).

### **Why latency explodes near saturation**

Server utilization

**80%**

1%

50%

99%

Mean service time

1 ms10 ms50 ms

Mean response time

# **50.0 ms**

Mean queueing delay

# **40.0 ms**

Vertical axis uses a logarithmic scale showing response-time amplification. This is an analytical model, not a measured production benchmark.

For a mean service time of 10 ms:

| Utilization | Mean response time |
| ----------- | ------------------ |
| 10%         | 11.11 ms           |
| 50%         | 20 ms              |
| 70%         | 33.33 ms           |
| 80%         | 50 ms              |
| 90%         | 100 ms             |
| 95%         | 200 ms             |
| 99%         | 1,000 ms           |

The key lesson is that 99% resource utilization can be extremely undesirable for latency-sensitive services.

## **11.2 Amdahl's Law**

Amdahl's Law models the maximum speedup achievable by parallelizing part of a workload.

\\[ S(N)=\frac{1}{(1-p)+p/N} \\]

Where \\(p\\) is the parallelizable fraction.

### **Amdahl's Law — Limits of parallelism**

Parallelizable workload

**90%**

Processing units

**16**

Actual model speedup

# **6.40×**

Maximum theoretical

# **10.00×**

Efficiency

# **40.0%**

Dashed line represents ideal linear scaling. The model excludes additional communication and coordination overhead.

If 10% of a workload is inherently sequential, its theoretical maximum speedup is 10×, even with unlimited processors.

## **11.3 Universal Scalability Law**

The Universal Scalability Law extends scalability modeling to include contention and coherency overhead.

\\[ C(N)= \frac{N} {1+\alpha(N-1)+\beta N(N-1)} \\]

Where:

- \\(\alpha\\) represents contention.
- \\(\beta\\) represents coherency or coordination penalties.
- \\(N\\) represents concurrency or processing capacity.

### **Universal Scalability Law simulator**

Contention coefficient (α)

**0.050**

Coherency coefficient (β)

**0.005**

Best node count within 1–64

# **14**

Maximum modeled capacity

# **5.47×**

Illustrative model coefficients. Real coefficients should be estimated from controlled scalability measurements.

Unlike ideal linear scaling, this model can predict retrograde scalability: adding more nodes or concurrency eventually reduces total throughput.

## **11.4 Capacity headroom**

Suppose a service instance can sustain 2,000 RPS at its maximum tested capacity.

If we target 60% of that capacity:

\\[ Capacity\_{target}=2000\times0.6=1200 \\]

For a peak workload of 10,000 RPS:

\\[ N=\left\lceil\frac{10000}{1200}\right\rceil=9 \\]

If the system must survive losing one instance while remaining within its target capacity, at least ten instances are required under this simplified model.

Real capacity planning must also account for load imbalance, shared bottlenecks, autoscaling delay, maintenance and workload variation.

# **12. Correctness, consistency and service-level objectives**

## **12.1 SLI, SLO and SLA**

These are fundamental concepts in site reliability engineering.

**SLI — Service Level Indicator**

What is measured?

Proportion of eligible payment requests completing successfully.

**SLO — Service Level Objective**

What measurement target must be achieved?

At least 99.99% over a rolling 30-day window.

**SLA — Service Level Agreement**

What service commitment is agreed with customers?

Contractual service level, measurement rules and applicable consequences.

An SLA may contain several SLOs and commercial terms. Not every internal SLO is an SLA.

## **12.2 Request-based availability SLI**

\\[ SLI\_{availability}= \frac{GoodRequests}{EligibleRequests} \\]

The definitions of good and eligible requests are part of the specification.

A valid insufficient-funds rejection may count as a good service response even though the requested financial operation was not approved.

An HTTP 200 response containing an incorrect balance should not automatically count as a good business outcome.

## **12.3 Latency SLI**

A threshold-based latency indicator can be defined as:

\\[ SLI\_{latency}= \frac{RequestsWithLatency\leq T} {EligibleRequests} \\]

For example, at least 99% of eligible requests must complete within 200 ms.

This can be easier to aggregate across services and measurement windows than averaging independently calculated p99 values.

## **12.4 Error budgets**

An error budget is the amount of unreliability permitted by an SLO.

\\[ ErrorBudget=1-SLO \\]

For a 99.99% request-success SLO:

\\[ ErrorBudget=0.0001 \\]

If the system processes 100 million eligible requests:

\\[ AllowedBadRequests=100000000\times0.0001 \\]

\\[ AllowedBadRequests=10000 \\]

### **SLO and error budget calculator**

Request-success SLO99.99%Total eligible requests

Observed bad requests

Permitted bad requests

# **10,000**

Observed success rate

# **99.99650%**

Budget remaining

# **6,500**

Budget consumed

# **35.0%**

Within the specified error budget

## **12.5 Error budget burn rate**

Burn rate measures how quickly errors consume the permitted error budget.

\\[ BurnRate= \frac{ObservedErrorRate}{AllowedErrorRate} \\]

Suppose the SLO is 99.9%, allowing an error rate of 0.1%.

If the observed error rate is 1%:

\\[ BurnRate=\frac{1\\%}{0.1\\%}=10 \\]

The service is consuming its error budget at ten times the sustainable rate.

If that rate remains constant under uniform traffic, a 30-day budget would be exhausted in approximately three days.

## **12.6 Correctness is not merely an error budget**

Some properties must not be treated as ordinary reliability budgets.

For example:

\\[ \sum Debits=\sum Credits \\]

An enterprise bank should not interpret a 99.99% availability SLO as permission to corrupt 0.01% of financial transactions.

Financial invariants, mandatory authorization controls and other safety properties require their own enforcement and incident policies.

A service can be unavailable while remaining correct. In some circumstances, rejecting an operation is preferable to executing it incorrectly.

# **13. Failure scenarios, reliability and security engineering**

## **13.1 Fault, error and failure**

These terms describe different stages of dependability problems.

**Fault**

A defect or adverse condition exists.

Example: incorrect database connection configuration.

**Error**

Internal system state becomes incorrect.

Example: connection acquisition repeatedly fails.

**Failure**

Required externally observable service is not delivered.

Example: customers cannot retrieve balances.

Fault tolerance aims to prevent faults and errors from becoming externally visible failures where possible.

## **13.2 Cascading failures**

\#chatgpt-mermaid-\_r_60i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_60i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60i\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_60i\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_60i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_60i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_60i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_60i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_60i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60i\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_60i\_ p{margin:0;}#chatgpt-mermaid-\_r_60i\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_60i\_ .label text,#chatgpt-mermaid-\_r_60i\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ .node rect,#chatgpt-mermaid-\_r_60i\_ .node circle,#chatgpt-mermaid-\_r_60i\_ .node ellipse,#chatgpt-mermaid-\_r_60i\_ .node polygon,#chatgpt-mermaid-\_r_60i\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .rough-node .label text,#chatgpt-mermaid-\_r_60i\_ .node .label text,#chatgpt-mermaid-\_r_60i\_ .image-shape .label,#chatgpt-mermaid-\_r_60i\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_60i\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .rough-node .label,#chatgpt-mermaid-\_r_60i\_ .node .label,#chatgpt-mermaid-\_r_60i\_ .image-shape .label,#chatgpt-mermaid-\_r_60i\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_60i\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_60i\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60i\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60i\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_60i\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60i\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60i\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60i\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_60i\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_60i\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60i\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_60i\_ .icon-shape,#chatgpt-mermaid-\_r_60i\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60i\_ .icon-shape p,#chatgpt-mermaid-\_r_60i\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_60i\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_60i\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60i\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_60i\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_60i\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_60i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_60i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_60i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_60i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_60i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60i\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60i\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60i\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_60i\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_60i\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .node rect,#chatgpt-mermaid-\_r_60i\_ .node circle,#chatgpt-mermaid-\_r_60i\_ .node ellipse,#chatgpt-mermaid-\_r_60i\_ .node polygon,#chatgpt-mermaid-\_r_60i\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60i\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_60i\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_60i\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_60i\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database slowdownApplication requestsaccumulateConnection pools saturateRequest latency increasesClients retryIncoming workload increasesService overloadBroader outage

A positive feedback loop can turn a localized performance problem into a system-wide availability incident.

Protective tactics include bounded queues, deadlines, retry limits, circuit breakers, bulkheads, admission control and load shedding.

## **13.3 Failure domains**

A failure domain is a set of resources that may be affected by the same failure.

Multiple instances on the same host protect against some process failures but not host failure.

Multiple hosts within the same zone protect against some host failures but not every zone-level failure.

Multiple zones within a region do not automatically protect against regional outages or shared control-plane dependencies.

## **13.4 Failure mode and effects analysis**

FMEA is a structured method for investigating potential failure modes and their consequences.

| Component         | Failure mode       | Effect                  | Mitigation                         |
| ----------------- | ------------------ | ----------------------- | ---------------------------------- |
| API gateway       | Unavailable        | Requests cannot enter   | Redundant gateway deployment       |
| Application       | Memory exhaustion  | Instance failure        | Resource limits, isolation         |
| Database          | Storage failure    | Data unavailable        | Replication and recovery           |
| Cache             | Hot key overload   | Increased latency       | Request coalescing, partitioning   |
| Message broker    | Consumer lag       | Delayed processing      | Backpressure, capacity             |
| Identity provider | Outage             | Authentication failures | Defined dependency recovery policy |
| DNS               | Resolution failure | Connection failures     | Resilient DNS architecture         |
| Network           | Partition          | Coordination failure    | Explicit consistency policy        |

FMEA should also consider failure detectability, severity, likelihood, ownership and recovery evidence.

## **13.5 Graceful degradation**

A system may deliberately reduce nonessential functionality to preserve critical operations.

For example, during peak banking demand:

| Capability                | Degradation policy                           |
| ------------------------- | -------------------------------------------- |
| Ledger posting            | Preserve correctness and required guarantees |
| Payment authorization     | Preserve required controls                   |
| Account balance           | Serve only within defined consistency rules  |
| Personalized offers       | Temporarily disable                          |
| Historical analytics      | Defer                                        |
| Noncritical notifications | Queue for later processing                   |

Graceful degradation must be approved according to business priorities.

A system should not silently degrade financial correctness or mandatory security controls.

# **14. Technology comparison and architecture evaluation**

## **14.1 Quality attribute implementation mechanisms**

| Technology          | Relevant quality attributes                      |
| ------------------- | ------------------------------------------------ |
| ASP.NET Core        | Performance, testability, modularity             |
| SQL Server          | Transactions, durability, recovery               |
| PostgreSQL          | Integrity, extensibility, durability             |
| Redis               | Latency, read throughput                         |
| Kafka               | Throughput, buffering, replay                    |
| Kubernetes          | Deployment, recovery, resource management        |
| Azure Load Balancer | Traffic distribution, availability               |
| Azure Monitor       | Observability and operations                     |
| OpenTelemetry       | Instrumentation and interoperability             |
| Terraform / Bicep   | Repeatability and infrastructure maintainability |
| Prometheus          | Metrics and alerting                             |
| Grafana             | Operational visualization                        |

A technology enables mechanisms; it does not automatically guarantee the corresponding quality attribute.

For example, Kubernetes does not automatically make an application highly available, and a database replica does not automatically guarantee zero data loss.

## **14.2 ATAM — Architecture Tradeoff Analysis Method**

ATAM is a structured architecture evaluation method associated with the Software Engineering Institute.

Its purpose is to evaluate architectural decisions against business drivers and quality attribute scenarios.

A simplified evaluation process is:

\#chatgpt-mermaid-\_r_60v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_60v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60v\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_60v\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_60v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_60v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_60v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_60v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_60v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60v\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_60v\_ p{margin:0;}#chatgpt-mermaid-\_r_60v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_60v\_ .label text,#chatgpt-mermaid-\_r_60v\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ .node rect,#chatgpt-mermaid-\_r_60v\_ .node circle,#chatgpt-mermaid-\_r_60v\_ .node ellipse,#chatgpt-mermaid-\_r_60v\_ .node polygon,#chatgpt-mermaid-\_r_60v\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .rough-node .label text,#chatgpt-mermaid-\_r_60v\_ .node .label text,#chatgpt-mermaid-\_r_60v\_ .image-shape .label,#chatgpt-mermaid-\_r_60v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_60v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .rough-node .label,#chatgpt-mermaid-\_r_60v\_ .node .label,#chatgpt-mermaid-\_r_60v\_ .image-shape .label,#chatgpt-mermaid-\_r_60v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_60v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_60v\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60v\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60v\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_60v\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60v\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60v\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_60v\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_60v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_60v\_ .icon-shape,#chatgpt-mermaid-\_r_60v\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60v\_ .icon-shape p,#chatgpt-mermaid-\_r_60v\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_60v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_60v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_60v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_60v\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_60v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_60v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_60v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_60v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_60v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_60v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_60v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .node rect,#chatgpt-mermaid-\_r_60v\_ .node circle,#chatgpt-mermaid-\_r_60v\_ .node ellipse,#chatgpt-mermaid-\_r_60v\_ .node polygon,#chatgpt-mermaid-\_r_60v\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_60v\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_60v\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_60v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify business driversDescribe architectureIdentify architecturalapproachesBuild quality attribute utilitytreePrioritize scenariosAnalyze architecturaldecisionsIdentify risks and non-risksIdentify sensitivity pointsIdentify trade-off pointsDocument evaluationfindings

## **14.3 Quality attribute utility tree**

A utility tree organizes quality attributes into increasingly concrete scenarios.

\#chatgpt-mermaid-\_r_610\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_610\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_610\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_610\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_610\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_610\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_610\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_610\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_610\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_610\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_610\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_610\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_610\_ p{margin:0;}#chatgpt-mermaid-\_r_610\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_610\_ .label text,#chatgpt-mermaid-\_r_610\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ .node rect,#chatgpt-mermaid-\_r_610\_ .node circle,#chatgpt-mermaid-\_r_610\_ .node ellipse,#chatgpt-mermaid-\_r_610\_ .node polygon,#chatgpt-mermaid-\_r_610\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .rough-node .label text,#chatgpt-mermaid-\_r_610\_ .node .label text,#chatgpt-mermaid-\_r_610\_ .image-shape .label,#chatgpt-mermaid-\_r_610\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_610\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .rough-node .label,#chatgpt-mermaid-\_r_610\_ .node .label,#chatgpt-mermaid-\_r_610\_ .image-shape .label,#chatgpt-mermaid-\_r_610\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_610\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_610\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_610\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_610\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_610\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_610\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_610\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_610\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_610\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_610\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_610\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_610\_ .icon-shape,#chatgpt-mermaid-\_r_610\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_610\_ .icon-shape p,#chatgpt-mermaid-\_r_610\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_610\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_610\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_610\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_610\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_610\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_610\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_610\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_610\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_610\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_610\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_610\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_610\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_610\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_610\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_610\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_610\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_610\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .node rect,#chatgpt-mermaid-\_r_610\_ .node circle,#chatgpt-mermaid-\_r_610\_ .node ellipse,#chatgpt-mermaid-\_r_610\_ .node polygon,#chatgpt-mermaid-\_r_610\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_610\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_610\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_610\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_610\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_610\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Architecture utilityPerformanceAvailabilitySecurityModifiabilityp99 balance latency below200 msSupport 10000 requests persecondSurvive application nodefailureRecover regional outagewithin 15 minPrevent unauthorizedaccount accessChange fee policy within twoengineer-days

Scenarios can be prioritized according to business importance and architectural difficulty.

| Scenario                       | Importance | Difficulty |
| ------------------------------ | ---------- | ---------- |
| Preserve financial correctness | High       | High       |
| Survive regional outage        | High       | High       |
| Achieve p99 latency target     | High       | Medium     |
| Modify transaction fees        | Medium     | Medium     |
| Replace reporting dashboard    | Low        | Low        |

High-importance, high-difficulty scenarios deserve early architectural investigation.

## **14.4 Sensitivity points**

A sensitivity point is an architectural property or decision that significantly affects a quality attribute.

Examples include:

| Decision variable                 | Sensitive quality                 |
| --------------------------------- | --------------------------------- |
| Cache TTL                         | Freshness and latency             |
| Database connection pool size     | Throughput and queueing           |
| Replication acknowledgment policy | Durability and latency            |
| Timeout duration                  | Reliability and resource usage    |
| Batch size                        | Throughput and response time      |
| Partition key                     | Scalability and load distribution |
| Trace sampling rate               | Observability and cost            |

## **14.5 Trade-off points**

A trade-off point affects multiple quality attributes, potentially in conflicting ways.

For example, increasing the cache TTL may improve cache hit rate and reduce database load but increase data staleness.

Increasing synchronous replication requirements may improve durability against specified failures while increasing commit latency.

ATAM makes these relationships explicit rather than pretending architectural decisions have only positive consequences.

# **15. Practical C#/.NET implementations**

The following examples are standalone engineering demonstrations. They are not part of a cumulative project.

## **15.1 Measuring execution latency**

Use `Stopwatch` rather than subtracting wall-clock timestamps when measuring elapsed execution time.

```csharp
using System.Diagnostics;

var stopwatch = Stopwatch.StartNew();

await Task.Delay(100);

stopwatch.Stop();

Console.WriteLine(
    $"Elapsed: {stopwatch.Elapsed.TotalMilliseconds:F2} ms"
);
```

`Stopwatch` uses an elapsed-time counter suitable for duration measurement.

Wall-clock time may be adjusted by time synchronization or administrative changes.

## **15.2 ASP.NET Core latency instrumentation**

Modern .NET provides the `System.Diagnostics.Metrics` API.

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

var meter = new Meter("Banking.Api", "1.0");

var requestCount = meter.CreateCounter<long>(
    "banking.http.requests"
);

var requestDuration = meter.CreateHistogram<double>(
    "banking.http.request.duration",
    unit: "ms"
);

app.Use(async (context, next) =>
{
    long started = Stopwatch.GetTimestamp();

    try
    {
        await next(context);
    }
    finally
    {
        double elapsedMs =
            Stopwatch.GetElapsedTime(started)
                .TotalMilliseconds;

        requestCount.Add(1);
        requestDuration.Record(elapsedMs);
    }
});

app.MapGet("/balance/{id}", (string id) =>
{
    return Results.Ok(new
    {
        AccountId = id,
        Currency = "SGD",
        BalanceMinor = 100000
    });
});

app.Run();
```

This middleware measures elapsed time within its position in the application pipeline.

It does not include every network delay experienced by the client.

The example creates instruments but does not configure an OpenTelemetry exporter or monitoring backend.

## **15.3 Instrumentation architecture**

\#chatgpt-mermaid-\_r_61n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_61n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_61n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_61n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_61n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_61n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_61n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_61n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_61n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_61n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_61n\_ p{margin:0;}#chatgpt-mermaid-\_r_61n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_61n\_ .label text,#chatgpt-mermaid-\_r_61n\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .node rect,#chatgpt-mermaid-\_r_61n\_ .node circle,#chatgpt-mermaid-\_r_61n\_ .node ellipse,#chatgpt-mermaid-\_r_61n\_ .node polygon,#chatgpt-mermaid-\_r_61n\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .rough-node .label text,#chatgpt-mermaid-\_r_61n\_ .node .label text,#chatgpt-mermaid-\_r_61n\_ .image-shape .label,#chatgpt-mermaid-\_r_61n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_61n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .rough-node .label,#chatgpt-mermaid-\_r_61n\_ .node .label,#chatgpt-mermaid-\_r_61n\_ .image-shape .label,#chatgpt-mermaid-\_r_61n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_61n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_61n\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_61n\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_61n\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_61n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_61n\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_61n\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_61n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_61n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_61n\_ .icon-shape,#chatgpt-mermaid-\_r_61n\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_61n\_ .icon-shape p,#chatgpt-mermaid-\_r_61n\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_61n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_61n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_61n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_61n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_61n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_61n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_61n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_61n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_61n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_61n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .node rect,#chatgpt-mermaid-\_r_61n\_ .node circle,#chatgpt-mermaid-\_r_61n\_ .node ellipse,#chatgpt-mermaid-\_r_61n\_ .node polygon,#chatgpt-mermaid-\_r_61n\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_61n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_61n\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_61n\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_61n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_61n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ASP.NET Core applicationMetrics instrumentsActivity tracesStructured logsOpenTelemetry SDKTelemetry collectorMetrics backendTracing backendLogging backend

Instrumentation should use bounded-cardinality attributes.

Suitable metric attributes include HTTP method, normalized route and status code.

Avoid using customer identifiers, account numbers, request IDs or raw URLs as metric labels. They can create excessive cardinality and expose sensitive information.

## **15.4 Bounded concurrency**

A concurrency limiter prevents unlimited simultaneous execution.

```csharp
public sealed class ConcurrencyLimiter
{
    private readonly SemaphoreSlim _slots;

    public ConcurrencyLimiter(int maxConcurrency)
    {
        _slots = new SemaphoreSlim(
            maxConcurrency,
            maxConcurrency
        );
    }

    public async Task<T> ExecuteAsync<T>(
        Func<CancellationToken, Task<T>> operation,
        CancellationToken cancellationToken)
    {
        await _slots.WaitAsync(cancellationToken);

        try
        {
            return await operation(cancellationToken);
        }
        finally
        {
            _slots.Release();
        }
    }
}
```

Usage:

```csharp
var limiter = new ConcurrencyLimiter(100);

var result = await limiter.ExecuteAsync(
    async cancellationToken =>
    {
        await Task.Delay(50, cancellationToken);
        return "Completed";
    },
    CancellationToken.None
);
```

This limits concurrent execution to 100 operations.

However, it does not bound the number of callers waiting for a slot. A production design may additionally need a bounded queue, admission timeout and rejection policy.

## **15.5 Bounded queue using .NET Channels**

```csharp
using System.Threading.Channels;

var queue = Channel.CreateBounded<string>(
    new BoundedChannelOptions(1000)
    {
        FullMode = BoundedChannelFullMode.Wait,
        SingleReader = false,
        SingleWriter = false
    }
);

bool accepted = queue.Writer.TryWrite(
    "payment-request"
);

if (!accepted)
{
    Console.WriteLine("Queue capacity exhausted");
}
```

A bounded channel limits the amount of buffered work.

Using `TryWrite` allows the caller to reject work immediately when the queue is full.

An asynchronous `WriteAsync` approach can instead apply backpressure by waiting for capacity.

Neither mechanism alone provides durable message storage.

## **15.6 Deadline and cancellation propagation**

```csharp
public static async Task<string> CallServiceAsync(
    HttpClient client,
    string url,
    CancellationToken callerToken)
{
    using var deadline =
        CancellationTokenSource
            .CreateLinkedTokenSource(callerToken);

    deadline.CancelAfter(
        TimeSpan.FromMilliseconds(500)
    );

    using var response = await client.GetAsync(
        url,
        deadline.Token
    );

    response.EnsureSuccessStatusCode();

    return await response.Content.ReadAsStringAsync(
        deadline.Token
    );
}
```

A cancellation token communicates a request to stop processing.

It does not prove that a remote operation was cancelled or that a transaction did not commit.

For financial writes, timeout handling must account for unknown outcomes.

## **15.7 Liveness and readiness health checks**

```csharp
using Microsoft.AspNetCore.Diagnostics.HealthChecks;

var builder = WebApplication.CreateBuilder(args);

builder.Services.AddHealthChecks();

var app = builder.Build();

app.MapHealthChecks(
    "/health/live",
    new HealthCheckOptions
    {
        Predicate = _ => false
    }
);

app.MapHealthChecks(
    "/health/ready",
    new HealthCheckOptions
    {
        Predicate = check =>
            check.Tags.Contains("ready")
    }
);

app.Run();
```

Liveness indicates whether the process should continue running.

Readiness indicates whether the instance should receive traffic.

This example demonstrates endpoint separation. It does not register an actual dependency readiness check, so the readiness endpoint is not sufficient for production use.

## **15.8 Improving testability through clock abstraction**

Time-dependent business logic is difficult to test when it directly accesses the system clock.

.NET provides `TimeProvider` as an abstraction.

```csharp
public sealed class PaymentWindow
{
    private readonly TimeProvider _clock;

    public PaymentWindow(TimeProvider clock)
    {
        _clock = clock;
    }

    public bool IsOpen()
    {
        DateTimeOffset now = _clock.GetUtcNow();

        return now.Hour >= 1 && now.Hour < 22;
    }
}
```

A controlled clock can be supplied during testing.

This improves deterministic verification of time-dependent behavior without waiting for real time to pass.

The business window above is illustrative and does not account for local banking timezones, holidays or daylight-saving policies.

# **16. Enterprise banking engineering scenario**

## **16.1 Designing a quality-driven payment platform**

Consider a hypothetical enterprise bank serving ten million customers.

Its proposed workload is:

| Workload characteristic       | Requirement        |
| ----------------------------- | ------------------ |
| Registered customers          | 10 million         |
| Daily active customers        | 2 million          |
| Daily balance inquiries       | 20 million         |
| Daily payments                | 5 million          |
| Peak balance inquiry rate     | 10,000 RPS         |
| Peak payment rate             | 2,000 TPS          |
| Balance inquiry p99           | ≤ 200 ms           |
| Payment initiation p99        | ≤ 500 ms           |
| Critical service availability | 99.99%             |
| Regional recovery objective   | ≤ 15 minutes       |
| Recovery-point objective      | Operation-specific |

These are educational design assumptions.

## **16.2 Conceptual enterprise architecture**

\#chatgpt-mermaid-\_r_632\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_632\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_632\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_632\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_632\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_632\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_632\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_632\_ p{margin:0;}#chatgpt-mermaid-\_r_632\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_632\_ .label text,#chatgpt-mermaid-\_r_632\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .node rect,#chatgpt-mermaid-\_r_632\_ .node circle,#chatgpt-mermaid-\_r_632\_ .node ellipse,#chatgpt-mermaid-\_r_632\_ .node polygon,#chatgpt-mermaid-\_r_632\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .rough-node .label text,#chatgpt-mermaid-\_r_632\_ .node .label text,#chatgpt-mermaid-\_r_632\_ .image-shape .label,#chatgpt-mermaid-\_r_632\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_632\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .rough-node .label,#chatgpt-mermaid-\_r_632\_ .node .label,#chatgpt-mermaid-\_r_632\_ .image-shape .label,#chatgpt-mermaid-\_r_632\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_632\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_632\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_632\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_632\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_632\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_632\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_632\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_632\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_632\_ .icon-shape,#chatgpt-mermaid-\_r_632\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_632\_ .icon-shape p,#chatgpt-mermaid-\_r_632\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_632\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_632\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_632\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_632\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_632\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_632\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_632\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_632\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_632\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_632\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .node rect,#chatgpt-mermaid-\_r_632\_ .node circle,#chatgpt-mermaid-\_r_632\_ .node ellipse,#chatgpt-mermaid-\_r_632\_ .node polygon,#chatgpt-mermaid-\_r_632\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_632\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_632\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_632\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile and web clientsGlobal traffic managementWAF and API gatewayIdentity serviceAccount inquiry servicePayment serviceRead model and cacheAuthoritative ledgerTransactional outboxMessage brokerFraud and risk processingNotificationsReconciliationAnalytics platformDisaster recoveryinfrastructure

The architecture separates authoritative financial state from read-optimized and asynchronous capabilities.

This allows different quality requirements to be applied to different operations.

## **16.3 Operation-specific quality requirements**

| Operation               | Performance        | Consistency                 | Failure behavior                |
| ----------------------- | ------------------ | --------------------------- | ------------------------------- |
| Product catalog         | Low latency        | Eventual                    | Serve cached data               |
| Account balance inquiry | Low latency        | Explicit freshness contract | Reject or use approved fallback |
| Payment authorization   | Bounded latency    | Authoritative decision      | Fail safely                     |
| Ledger posting          | Controlled latency | Strong financial invariants | Recover transaction outcome     |
| Notifications           | Seconds to minutes | Eventual                    | Retry asynchronously            |
| Analytics               | Workload-specific  | Defined data freshness      | Replay or backfill              |
| Reconciliation          | Deadline-oriented  | Complete financial evidence | Recover and rerun safely        |

## **16.4 Banking latency budget**

Suppose the payment initiation API has an end-to-end p99 objective of 500 ms.

A preliminary engineering allocation might be:

### **500 ms latency budget**

Illustrative allocation

40

60

50

100

150

100

Network and gateway

40 ms

Authentication

60 ms

Application processing

50 ms

Risk validation

100 ms

Ledger commit

150 ms

Headroom and other delays

100 ms

This is a planning allocation, not a mathematical proof of the end-to-end p99.

Percentiles of individual components generally cannot be added to obtain the percentile of their combined latency. Dependencies, correlations and execution structure must be considered.

## **16.5 Tail latency amplification**

Suppose one request calls 100 independent downstream components in parallel.

Each component has a 99% probability of responding within 100 ms.

The probability that all 100 respond within that threshold is:

\\[ P(AllFast)=0.99^{100} \\]

\\[ P(AllFast)\approx36.6\\% \\]

Therefore:

\\[ P(AtLeastOneSlow)\approx63.4\\% \\]

### **Fan-out and tail latency amplification**

Parallel downstream calls

**100**

Probability each call meets its latency threshold

95%99%99.9%

All calls meet threshold

# **36.60%**

At least one slow call

# **63.40%**

Assumes independent downstream latency events and that the parent waits for every result.

This phenomenon is especially important in microservices, distributed databases, search engines and large-scale aggregation services.

## **16.6 Recovery-point requirements for financial data**

Not every banking dataset requires the same RPO.

| Dataset                          | Potential recovery requirement             |
| -------------------------------- | ------------------------------------------ |
| Acknowledged ledger transactions | No loss under explicitly covered failures  |
| Payment idempotency records      | Recover consistently with payment outcomes |
| Customer profile updates         | Business-defined recovery tolerance        |
| Product recommendations          | Rebuild from available data                |
| Cached balances                  | Reconstruct from authoritative state       |
| Analytics aggregates             | Replay or recompute                        |
| Temporary sessions               | Reauthentication may be acceptable         |

An RPO of zero for acknowledged ledger transactions must be backed by a precise failure model and verified persistence and replication mechanisms.

It is not established merely by enabling database backups.

## **16.7 Enterprise quality attribute requirements catalog**

| ID      | Attribute       | Proposed requirement                                    |
| ------- | --------------- | ------------------------------------------------------- |
| NFR-001 | Performance     | Balance inquiry p99 ≤ 200 ms at specified peak workload |
| NFR-002 | Capacity        | Support 2,000 successful payment TPS                    |
| NFR-003 | Availability    | Critical payment API meets 99.99% monthly request SLO   |
| NFR-004 | Correctness     | Every committed ledger transaction balances             |
| NFR-005 | Durability      | Preserve acknowledged postings under covered failures   |
| NFR-006 | Recoverability  | Restore regional payment service within 15 minutes      |
| NFR-007 | Security        | Prevent unauthorized financial operations               |
| NFR-008 | Privacy         | Enforce approved personal-data lifecycle policies       |
| NFR-009 | Observability   | Correlate payment execution across critical components  |
| NFR-010 | Maintainability | Modify approved fee policies without ledger redesign    |
| NFR-011 | Deployability   | Release compatible changes without planned interruption |
| NFR-012 | Cost            | Meet an approved cost-per-successful-payment target     |

Each requirement needs a defined owner, scope, measurement method, acceptance conditions and supporting evidence.

# **17. Practical laboratories and controlled experiments**

These laboratories can be executed independently on your own machine. They are engineering experiments rather than knowledge assessments.

## **Laboratory 01 — Measure latency percentiles using Python**

Create `latency_percentiles.py`.

```python
import math
import statistics

latencies = (
    [20] * 5000
    + [40] * 3000
    + [100] * 1500
    + [500] * 400
    + [2000] * 100
)

def percentile(values, p):
    ordered = sorted(values)
    index = math.ceil(
        p / 100 * len(ordered)
    ) - 1

    return ordered[max(0, index)]

print("Count:", len(latencies))
print("Mean:", statistics.mean(latencies))

for p in [50, 90, 95, 99, 99.9, 100]:
    print(f"p{p}: {percentile(latencies, p)} ms")
```

Run:

```bash
python latency_percentiles.py
```

Expected output, calculated from the supplied dataset:

```plaintext
Count: 10000
Mean: 77
p50: 20 ms
p90: 100 ms
p95: 100 ms
p99: 500 ms
p99.9: 2000 ms
p100: 2000 ms
```

Observe how the mean conceals the tail of the distribution.

## **Laboratory 02 — Simulate queue saturation**

The following Python program simulates an M/M/1 queue using a fixed random seed.

```python
import random
import statistics

def simulate(arrival_rate, service_rate,
             requests=100_000):

    rng = random.Random(42)

    arrival_time = 0.0
    departure_time = 0.0

    response_times = []

    for i in range(requests):

        arrival_time += rng.expovariate(
            arrival_rate
        )

        service_time = rng.expovariate(
            service_rate
        )

        start_time = max(
            arrival_time,
            departure_time
        )

        departure_time = (
            start_time + service_time
        )

        if i >= 10_000:
            response_times.append(
                departure_time - arrival_time
            )

    return statistics.mean(response_times)

service_rate = 100

for utilization in [
    0.1, 0.5, 0.7, 0.8, 0.9, 0.95, 0.99
]:
    arrival_rate = (
        service_rate * utilization
    )

    measured = simulate(
        arrival_rate,
        service_rate
    )

    theoretical = 1 / (
        service_rate - arrival_rate
    )

    print(
        f"Utilization={utilization:.0%} "
        f"Simulated={measured * 1000:.2f}ms "
        f"Theoretical={theoretical * 1000:.2f}ms"
    )
```

The simulated averages should broadly follow the analytical model, although finite-run variation becomes particularly significant near saturation.

The experiment demonstrates queueing effects, not the performance of a real database or application server.

## **Laboratory 03 — Calculate composite availability**

```python
from math import prod

def series_availability(components):
    return prod(components)

def parallel_availability(components):
    return 1 - prod(
        1 - a for a in components
    )

components = [0.999, 0.999, 0.999]

print(
    "Series:",
    series_availability(components)
)

print(
    "Parallel:",
    parallel_availability(components)
)
```

Theoretical results:

| Configuration                          | Availability |
| -------------------------------------- | ------------ |
| Three mandatory independent components | 99.7002999%  |
| Three independent redundant components | 99.9999999%  |

The parallel result is intentionally idealized. Shared dependencies, correlated failures and failover limitations can reduce actual availability substantially.

## **Laboratory 04 — ASP.NET Core load testing with k6**

Create a standalone application:

```bash
dotnet new web -n QualityLab

cd QualityLab
```

Replace `Program.cs` with:

```csharp
var builder = WebApplication.CreateBuilder(args);
var app = builder.Build();

app.MapGet("/work", async (
    CancellationToken cancellationToken) =>
{
    await Task.Delay(20, cancellationToken);

    return Results.Ok(new
    {
        Status = "completed"
    });
});

app.Run();
```

Start the application:

```bash
dotnet run -c Release \
  --urls http://localhost:5080
```

Create a k6 script named `load-test.js`.

```javascript
import http from 'k6/http';

export const options = {
    scenarios: {
        fixed_arrival_rate: {
            executor: 'constant-arrival-rate',
            rate: 1000,
            timeUnit: '1s',
            duration: '30s',
            preAllocatedVUs: 100,
            maxVUs: 500
        }
    },

    thresholds: {
        http_req_duration: [
            'p(95)<100',
            'p(99)<200'
        ],

        http_req_failed: [
            'rate<0.001'
        ],

        dropped_iterations: [
            'count==0'
        ]
    }
};

export default function () {
    http.get(
        'http://localhost:5080/work'
    );
}
```

Execute against your local test server:

```bash
k6 run load-test.js
```

Record throughput, p50, p95, p99, failed requests, dropped iterations, CPU usage and memory consumption.

Increase the arrival rate gradually to investigate saturation.

The artificial `Task.Delay` represents asynchronous waiting rather than CPU-intensive processing. Therefore, the experiment does not characterize computational throughput.

## **Laboratory 05 — Evaluate an SLO**

```python
total_requests = 10_000_000
bad_requests = 2_500

slo = 0.9999

observed_sli = (
    total_requests - bad_requests
) / total_requests

allowed_error_rate = 1 - slo

observed_error_rate = (
    bad_requests / total_requests
)

error_budget = (
    total_requests * allowed_error_rate
)

burn_rate = (
    observed_error_rate
    / allowed_error_rate
)

print("Observed SLI:", observed_sli)
print("Error budget:", round(error_budget))
print("Burn rate:", round(burn_rate, 2))
```

Calculated results:

| Metric                | Value   |
| --------------------- | ------- |
| Observed success rate | 99.975% |
| SLO                   | 99.99%  |
| Allowed bad requests  | 1,000   |
| Observed bad requests | 2,500   |
| Error budget consumed | 250%    |
| Burn rate             | 2.5×    |

The SLO is violated even though the success rate appears numerically high.

## **Laboratory 06 — Compare architectural alternatives**

Consider three hypothetical architectures for a payment platform.

| Characteristic         | Modular monolith | Microservices | Multi-region distributed |
| ---------------------- | ---------------- | ------------- | ------------------------ |
| Monthly cost           | $5,000           | $15,000       | $40,000                  |
| Tested capacity        | 2,000 TPS        | 10,000 TPS    | 25,000 TPS               |
| Availability target    | 99.9%            | 99.99%        | 99.999%                  |
| Operational complexity | Low              | High          | Very high                |

Use quality attribute scenarios and an ATAM-style utility tree to investigate which architecture is feasible for a given business workload.

These figures are hypothetical inputs for architecture analysis, not actual benchmark or cloud pricing data.

# **18. Software testing and engineering verification**

## **18.1 Quality attribute verification methods**

Functional testing verifies required behavior. Quality attribute testing investigates the conditions and effectiveness of that behavior.

| Attribute       | Verification technique                             |
| --------------- | -------------------------------------------------- |
| Performance     | Load testing, profiling                            |
| Scalability     | Controlled resource and workload variation         |
| Capacity        | Saturation testing                                 |
| Availability    | Failure injection and failover testing             |
| Reliability     | Long-duration operational testing                  |
| Durability      | Crash and recovery testing                         |
| Recoverability  | Backup restoration and disaster recovery exercises |
| Security        | Threat modeling and authorized security testing    |
| Maintainability | Change scenarios and dependency analysis           |
| Testability     | Deterministic and isolated execution               |
| Compatibility   | Contract and integration testing                   |
| Accessibility   | Automated checks and human evaluation              |
| Cost efficiency | Resource and cost measurement                      |

## **18.2 Performance testing categories**

**Load test**

Expected operating workload

**Stress test**

Increase demand beyond expected capacity

**Spike test**

Sudden changes in workload

**Soak test**

Sustained workload over a long duration

**Scalability test**

Compare workload capacity as resources change

Each test addresses a different engineering question.

A successful five-minute load test does not establish long-term reliability or prove that the system can survive infrastructure failures.

## **18.3 Open versus closed workload models**

In a closed workload model, a fixed population of users repeatedly submits requests, typically waiting for a response before submitting more work.

In an open workload model, requests arrive independently of completion times.

\#chatgpt-mermaid-\_r_66e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_66e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66e\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_66e\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_66e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_66e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_66e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_66e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_66e\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66e\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_66e\_ p{margin:0;}#chatgpt-mermaid-\_r_66e\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_66e\_ .label text,#chatgpt-mermaid-\_r_66e\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ .node rect,#chatgpt-mermaid-\_r_66e\_ .node circle,#chatgpt-mermaid-\_r_66e\_ .node ellipse,#chatgpt-mermaid-\_r_66e\_ .node polygon,#chatgpt-mermaid-\_r_66e\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .rough-node .label text,#chatgpt-mermaid-\_r_66e\_ .node .label text,#chatgpt-mermaid-\_r_66e\_ .image-shape .label,#chatgpt-mermaid-\_r_66e\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_66e\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .rough-node .label,#chatgpt-mermaid-\_r_66e\_ .node .label,#chatgpt-mermaid-\_r_66e\_ .image-shape .label,#chatgpt-mermaid-\_r_66e\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_66e\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_66e\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66e\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66e\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_66e\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_66e\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66e\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66e\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_66e\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_66e\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66e\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_66e\_ .icon-shape,#chatgpt-mermaid-\_r_66e\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_66e\_ .icon-shape p,#chatgpt-mermaid-\_r_66e\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_66e\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_66e\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_66e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_66e\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_66e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_66e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_66e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_66e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_66e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66e\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_66e\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_66e\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_66e\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_66e\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .node rect,#chatgpt-mermaid-\_r_66e\_ .node circle,#chatgpt-mermaid-\_r_66e\_ .node ellipse,#chatgpt-mermaid-\_r_66e\_ .node polygon,#chatgpt-mermaid-\_r_66e\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66e\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_66e\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_66e\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_66e\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}OpenClosedIndependent arrivalsSystemCompleted requestsFixed usersSystem

A closed workload can reduce its offered request rate when the system becomes slow.

An open workload continues generating demand, potentially revealing queueing and overload behavior more accurately for arrival-driven services.

## **18.4 Coordinated omission**

Coordinated omission is a measurement problem in which a load generator fails to record delays that would have affected requests during a system stall.

Suppose a service stalls for one second.

A synchronous test client may record only one slow request because it waits for that request before sending the next.

A real arrival-driven workload may have accumulated hundreds of delayed requests during the same stall.

The measured latency distribution can therefore appear much better than the actual user experience.

We will study this extensively in Lesson 020.

## **18.5 Verification evidence**

A credible quality attribute verification report should include:

| Evidence                      | Purpose                             |
| ----------------------------- | ----------------------------------- |
| Software and configuration    | Reproduce the tested system         |
| Hardware and infrastructure   | Establish resource conditions       |
| Dataset size and distribution | Establish representative state      |
| Workload model                | Define arrival patterns             |
| Warm-up period                | Separate initialization effects     |
| Measurement duration          | Establish observation window        |
| Latency distribution          | Identify tail behavior              |
| Throughput and goodput        | Measure useful capacity             |
| Error classification          | Distinguish failure categories      |
| Resource utilization          | Identify bottlenecks                |
| Failure injection conditions  | Establish covered failure scenarios |
| Limitations                   | Prevent unsupported generalization  |

**Execution status:** the code examples and laboratories in this lesson have not been executed here. Numerical results are analytical calculations, illustrative datasets or expected outcomes. No measured performance or production verification is claimed.

# **19. Best practices, anti-patterns and limitations**

## **19.1 Characteristics of well-defined NFRs**

A strong non-functional requirement identifies the affected operation, workload, environment, measurement boundary, observation window, numerical target, failure conditions and verification method.

Consider:

**Poor requirement:**

> The payment system must be fast and highly available.

**Improved requirement:**

> During the defined peak workload of 2,000 payment initiation requests per second, at least 99% of eligible requests shall receive a valid response within 500 ms, measured at the public API boundary over the agreed observation window.

A separate requirement should define financial completion, correctness and availability semantics.

## **19.2 Common engineering anti-patterns**

| Anti-pattern                  | Problem                       | Better approach                       |
| ----------------------------- | ----------------------------- | ------------------------------------- |
| Average latency only          | Conceals slow requests        | Measure distributions and percentiles |
| Unlimited concurrency         | Resource exhaustion           | Bound execution and waiting           |
| Unlimited retries             | Amplifies overload            | Retry budgets and deadlines           |
| Unbounded queues              | Memory and latency growth     | Backpressure and admission control    |
| Maximum utilization           | Queueing delays               | Maintain measured headroom            |
| Availability by replica count | Ignores shared failures       | Analyze failure domains               |
| Backups without restore tests | Recovery unverified           | Perform recovery exercises            |
| Cache everything              | Stale or incorrect data       | Operation-specific consistency        |
| Microservices by default      | Unnecessary complexity        | Requirements-driven decomposition     |
| Autoscaling everything        | May amplify bottlenecks       | Identify constrained resources        |
| Logging everything            | Cost and privacy exposure     | Structured, governed telemetry        |
| Treating HTTP 200 as success  | Ignores business correctness  | Define meaningful SLIs                |
| Zero downtime promises        | Undefined failure assumptions | Specify measurable scenarios          |
| Premature optimization        | Wasted complexity             | Profile and measure first             |
| Universal consistency policy  | Incorrect trade-offs          | Define operation-level guarantees     |

## **19.3 Quality attribute requirement checklist**

### **Architecture requirements review**

0/10

Business objective and accountable owner identified

Affected operation and system boundary defined

Workload and dataset characteristics specified

Numerical target and measurement window defined

Failure conditions and dependency assumptions documented

Correctness and security constraints preserved

Architectural alternatives and trade-offs analyzed

Verification method and required evidence established

Operational ownership and recovery procedures defined

Cost and resource implications evaluated

Reusable engineering review checklist for real architecture work, not a knowledge assessment. Copy checklist

## **19.4 Architectural decision records**

Important quality attribute trade-offs should be recorded in ADRs.

For example:

| ADR field    | Example                                                              |
| ------------ | -------------------------------------------------------------------- |
| Title        | Synchronous replication for authoritative ledger                     |
| Context      | Acknowledged postings must survive specified infrastructure failures |
| Decision     | Require an appropriate synchronous persistence guarantee             |
| Alternatives | Local persistence, asynchronous replication                          |
| Benefits     | Improved durability against covered failures                         |
| Consequences | Increased commit latency and coordination requirements               |
| Verification | Failure injection and recovery testing                               |
| Open risks   | Correlated failures, failover correctness, regional latency          |

The ADR should explain why a decision is appropriate rather than merely record the chosen technology.

# **20. Summary, further reading and next lesson**

## **20.1 Essential quality attributes**

| Attribute        | Fundamental engineering question                          |
| ---------------- | --------------------------------------------------------- |
| Performance      | How quickly and efficiently is work completed?            |
| Throughput       | How much work is completed per unit time?                 |
| Scalability      | Can the system accommodate increasing workload?           |
| Elasticity       | Can capacity adapt dynamically?                           |
| Availability     | Is the required service usable when needed?               |
| Reliability      | Can the system operate correctly without interruption?    |
| Durability       | Does acknowledged data survive specified failures?        |
| Consistency      | Which state and ordering guarantees are preserved?        |
| Fault tolerance  | Can service continue despite faults?                      |
| Resilience       | Can the system withstand and recover from disruption?     |
| Recoverability   | Can service and data be restored?                         |
| Security         | Are assets protected against relevant threats?            |
| Privacy          | Is personal information handled appropriately?            |
| Maintainability  | Can the system be understood and maintained efficiently?  |
| Modifiability    | Can required changes be introduced safely?                |
| Testability      | Can required behavior be verified effectively?            |
| Observability    | Can internal behavior be inferred from available signals? |
| Operability      | Can the system be managed safely in production?           |
| Deployability    | Can changes be released reliably?                         |
| Interoperability | Can systems exchange and use information?                 |
| Portability      | Can the system move between environments?                 |
| Accessibility    | Can people with different abilities use the system?       |
| Cost efficiency  | How much useful work is delivered per unit cost?          |
| Sustainability   | How efficiently are energy and physical resources used?   |

## **20.2 Engineering formula handbook**

| Concept                   | Formula                                     |
| ------------------------- | ------------------------------------------- |
| Response time             | \\(T=T\_{completion}-T\_{arrival}\\)        |
| Throughput                | \\(X=N/\Delta t\\)                          |
| Goodput                   | \\(G=N\_{useful}/\Delta t\\)                |
| Utilization               | \\(U=T\_{busy}/T\_{total}\\)                |
| Little's Law              | \\(L=\lambda W\\)                           |
| M/M/1 response time       | \\(W=1/(\mu-\lambda)\\)                     |
| Speedup                   | \\(S(N)=X(N)/X(1)\\)                        |
| Scaling efficiency        | \\(E(N)=S(N)/N\\)                           |
| Amdahl's Law              | \\(S(N)=1/((1-p)+p/N)\\)                    |
| Universal Scalability Law | \\(C(N)=N/[1+\alpha(N-1)+\beta N(N-1)]\\)   |
| Availability              | \\(A=Uptime/TotalTime\\)                    |
| Downtime                  | \\(D=(1-A)T\\)                              |
| Series availability       | \\(A=\prod_i A_i\\)                         |
| Parallel availability     | \\(A=1-\prod_i(1-A_i)\\)                    |
| Exponential reliability   | \\(R(t)=e^{-\lambda_f t}\\)                 |
| Steady-state availability | \\(A=MTBF/(MTBF+MTTR)\\)                    |
| Request SLI               | \\(SLI=GoodRequests/EligibleRequests\\)     |
| Error budget              | \\(B=1-SLO\\)                               |
| Burn rate                 | \\(BR=ObservedErrorRate/AllowedErrorRate\\) |
| Fan-out success           | \\(P=p^n\\)                                 |
| Cost per operation        | \\(C=TotalCost/SuccessfulOperations\\)      |

The formulas have different assumptions. They should not be applied indiscriminately to production systems.

## **20.3 Recommended reference books**

| Book                                                | Relevant topics                             |
| --------------------------------------------------- | ------------------------------------------- |
| Software Architecture in Practice                   | Quality attribute scenarios, tactics, ATAM  |
| Fundamentals of Software Architecture               | Architecture characteristics and trade-offs |
| Software Architecture: The Hard Parts               | Distributed architecture trade-offs         |
| Designing Data-Intensive Applications               | Reliability, scalability, maintainability   |
| Systems Performance                                 | Performance engineering and diagnostics     |
| Performance Modeling and Design of Computer Systems | Queueing theory and mathematical modeling   |
| Site Reliability Engineering                        | SLOs, error budgets and reliability         |
| The Site Reliability Workbook                       | Practical reliability engineering           |
| Release It!                                         | Stability patterns and production failures  |
| Building Secure and Reliable Systems                | Security and reliability architecture       |
| Understanding Distributed Systems                   | Distributed system quality attributes       |

## **20.4 Standards and engineering resources**

| Resource                                                                                                             | Focus                                          |
| -------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------- |
| ISO/IEC 25010:2023                                                                                                   | Product quality model                          |
| ISO/IEC/IEEE 29148                                                                                                   | Requirements engineering                       |
| [Software Engineering Institute](https://www.sei.cmu.edu/?utm_source=chatgpt.com)                                    | Quality attributes and architecture evaluation |
| [Google SRE Books](https://sre.google/books/?utm_source=chatgpt.com)                                                 | Reliability engineering                        |
| [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/?utm_source=chatgpt.com) | Cloud architecture quality pillars             |
| [AWS Well-Architected Framework](https://aws.amazon.com/architecture/well-architected/?utm_source=chatgpt.com)       | Cloud architectural best practices             |
| [AWS Builders' Library](https://aws.amazon.com/builders-library/?utm_source=chatgpt.com)                             | Production distributed systems                 |
| [OpenTelemetry](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                                               | Observability and instrumentation              |
| [Brendan Gregg](https://www.brendangregg.com/?utm_source=chatgpt.com)                                                | Systems performance                            |
| [WCAG 2.2](https://www.w3.org/TR/WCAG22/?utm_source=chatgpt.com)                                                     | Accessibility                                  |
| [System Design Reference](https://brain.tamnd.com/programming/system-design/?utm_source=chatgpt.com)                 | Supplementary system design material           |

These resources are further-reading recommendations. Their current contents and standard editions have not been independently re-audited during this lesson.

## **20.5 Recommended research papers**

| Paper                                                                                             | Engineering significance               |
| ------------------------------------------------------------------------------------------------- | -------------------------------------- |
| The Tail at Scale                                                                                 | Tail latency in distributed systems    |
| Amdahl's Law — Validity of the Single Processor Approach                                          | Limits of parallel speedup             |
| A General Theory of Computational Scalability Based on Rational Functions                         | Universal Scalability Law              |
| Harvest, Yield, and Scalable Tolerant Systems                                                     | Availability and graceful degradation  |
| Brewer's Conjecture and the Feasibility of Consistent, Available, Partition-Tolerant Web Services | Formal CAP result                      |
| Dapper, a Large-Scale Distributed Systems Tracing Infrastructure                                  | Distributed observability              |
| SEDA: An Architecture for Well-Conditioned, Scalable Internet Services                            | Queues, stages and overload management |

## **20.6 Key engineering principles**

The central principles of this lesson are:

- Functional requirements determine required behavior; quality attributes strongly influence architecture.
- Quality requirements must be measurable and tied to explicit operating conditions.
- Performance must be evaluated end to end, including tail latency and queueing.
- Scalability does not imply linear speedup.
- Availability, reliability, durability and consistency are distinct guarantees.
- Redundancy must be evaluated against realistic failure domains.
- SLOs and error budgets require meaningful service-level indicators.
- Financial correctness and mandatory security controls cannot be traded away as ordinary availability budgets.
- Every architectural tactic has benefits, limitations and costs.
- Quality attributes must be supported by engineering evidence rather than technology selection alone.

## **Next lesson**

**Lesson 005 — Client-Server Architecture and Request-Response Models**

We will investigate the fundamental communication architecture underlying web applications, APIs, databases, distributed services and cloud platforms.

Start Lesson 005 — Client-Server Architecture and Request-Response Models.

Follow our System Design Engineering Master Roadmap and established 20-section learning standard.

Teach me in full technical detail, including client-server fundamentals, client and server responsibilities, processes, sockets, endpoints, ports, request-response models, communication protocols, connection-oriented and connectionless communication, synchronous and asynchronous communication, blocking and non-blocking I/O, request lifecycle, serialization, protocol framing, connection establishment, persistent connections, connection pooling, multiplexing, server concurrency models, thread-per-request, thread pools, event loops, asynchronous I/O, reverse proxies, load balancers, latency decomposition, throughput, resource utilization, timeouts, cancellation, failure scenarios, mathematical models, internal architecture diagrams, C#/.NET implementations, enterprise banking scenarios and practical laboratories.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy next lesson prompt
