# **Lesson 40 — Database Observability Engineering**

**Phase 03 — Database Reliability Engineering (DBRE)**\
Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Attribute            | Details                                                                          |
| -------------------- | -------------------------------------------------------------------------------- |
| Lesson               | 40 of 104                                                                        |
| Phase                | 03 — Lesson 8 of 12                                                              |
| Difficulty           | Advanced / Principal Engineer                                                    |
| Prerequisite         | Lesson 39 — Database Capacity Planning                                           |
| Database engines     | SQL Server, PostgreSQL, MySQL InnoDB                                             |
| Cloud platform       | Microsoft Azure                                                                  |
| Technology stack     | Python, C#/.NET, OpenTelemetry, Prometheus, Grafana, Alertmanager, Azure Monitor |
| Capstone             | BankDBRE v0.7 → v0.8                                                             |
| Learning standard    | 16-section engineering standard                                                  |
| Knowledge assessment | None                                                                             |

## **Learning objectives**

This lesson moves beyond monitoring individual database metrics toward designing an integrated observability platform capable of explaining production behavior, detecting reliability degradation and supporting evidence-based engineering decisions.

By the end of this lesson, we will have covered how to:

- Design database observability across applications, database engines, operating systems and cloud infrastructure.
- Understand metrics, logs, traces, profiles and their mathematical foundations.
- Investigate execution plans, waits, blocking, deadlocks, resource pressure and replication degradation.
- Implement telemetry collection, aggregation, normalization and correlation.
- Build SLO-based alerting, workload baselines and regression detection.
- Integrate the previous HA, backup, DR, replication, maintenance and capacity engineering capabilities.
- Design production dashboards and operational runbooks for enterprise banking systems.
- Extend the actual BankDBRE v0.7 project with observability primitives and automated regression tests.

## **Lesson structure**

| Section | Engineering area                                    |
| ------- | --------------------------------------------------- |
| 01      | Observability fundamentals                          |
| 02      | Mathematical foundations and telemetry semantics    |
| 03      | Internal observability architecture                 |
| 04      | OpenTelemetry and instrumentation engineering       |
| 05      | Prometheus, Grafana and Alertmanager                |
| 06      | SQL Server observability                            |
| 07      | PostgreSQL observability                            |
| 08      | MySQL InnoDB observability                          |
| 09      | Azure Monitor and cloud observability               |
| 10      | Workload baselining and regression detection        |
| 11      | SLI, SLO and alert engineering                      |
| 12      | BankDBRE v0.8 implementation                        |
| 13      | Enterprise banking observability architecture       |
| 14      | Controlled engineering laboratories                 |
| 15      | Production readiness, source investigation and ADRs |
| 16      | References, engineering summary and roadmap         |

# **1. Observability fundamentals**

## **1.1 What is database observability?**

Database observability is the engineering capability to understand the internal behavior of a database system through its externally available signals.

It should allow engineers to investigate not only whether a database is unhealthy, but also why it is unhealthy, which business operations are affected, and what corrective action is justified.

Consider a banking payment service experiencing elevated latency.

Traditional monitoring may report:

```plaintext
Database CPU:       45%
Memory utilization: 70%
Payment P99:       850 ms
Database status:   Online
```

All infrastructure health checks may still pass.

An observability investigation could reveal:

```plaintext
Payment P99 degradation
    └── Payment posting database operation
         └── Execution plan regression
              └── Cardinality estimation error
                   └── Nested-loop amplification
                        └── Repeated index lookups
                             └── Increased storage reads
                                  └── Longer transaction duration
                                       └── Lock queue accumulation
```

The second representation provides a causal hypothesis that can be tested against evidence.

Observability is not simply collecting more metrics. It is collecting signals that can be connected to explain system behavior.

## **1.2 Monitoring versus observability**

| Dimension        | Monitoring                           | Observability                                         |
| ---------------- | ------------------------------------ | ----------------------------------------------------- |
| Primary question | Is the system healthy?               | Why is the system behaving this way?                  |
| Typical method   | Predefined dashboards and thresholds | Exploratory investigation and correlation             |
| Failure coverage | Known failure conditions             | Known and previously unanticipated conditions         |
| Data             | Selected health indicators           | Contextualized telemetry                              |
| Diagnosis        | Often manual                         | Evidence-driven cross-layer investigation             |
| Example          | CPU exceeds 90%                      | Which query, plan and workload caused CPU saturation? |
| Business context | Often limited                        | Connected to affected business operations             |

Monitoring and observability are complementary capabilities, not competing alternatives.

## **1.3 The four major telemetry signals**

**Metrics**

Numerical behavior over time: TPS, latency, CPU, IOPS.

**Logs**

Discrete events: errors, deadlocks, failovers, backup results.

**Traces**

Request execution paths across services and database calls.

**Profiles**

Resource attribution to functions, stacks and execution paths.

| Signal   | Database example                       | Best suited for                   |
| -------- | -------------------------------------- | --------------------------------- |
| Metrics  | Log bytes generated per second         | Trends and alerting               |
| Logs     | Deadlock graph                         | Event investigation               |
| Traces   | Payment request and SQL execution span | Cross-service latency attribution |
| Profiles | CPU stack samples                      | Internal resource attribution     |

A distributed trace cannot replace a CPU profile. A CPU profile cannot establish whether an acknowledged payment was recovered correctly.

Each signal answers different engineering questions.

## **1.4 RED methodology**

RED is primarily service-oriented.

| Signal   | Meaning                  | Banking example             |
| -------- | ------------------------ | --------------------------- |
| Rate     | Operations per unit time | Payments per second         |
| Errors   | Failed operations        | Unexpected payment failures |
| Duration | Operation latency        | Payment posting P99         |

For a database-dependent service, measure RED at the application boundary as well as at the database boundary.

A successful SQL statement does not necessarily mean that the overall payment operation succeeded.

## **1.5 USE methodology**

USE is primarily resource-oriented.

| Resource    | Utilization                    | Saturation                | Errors               |
| ----------- | ------------------------------ | ------------------------- | -------------------- |
| CPU         | Busy CPU time                  | Runnable queue            | Hardware errors      |
| Memory      | Allocated/used memory          | Reclaim, grant waits      | OOM failures         |
| Storage     | IOPS and bandwidth utilization | Outstanding I/O           | I/O errors           |
| Network     | Bandwidth consumption          | Queues and retransmission | Packet errors        |
| Workers     | Active worker capacity         | Worker acquisition waits  | Rejected work        |
| Connections | Pool occupancy                 | Pool acquisition queue    | Connection failures  |
| Replication | Transport/apply utilization    | Replication backlog       | Replication failures |

Lesson 39 established resource-capacity models. USE provides the measurements needed to validate and update those models.

## **1.6 The four golden signals**

The four golden signals commonly used in SRE are latency, traffic, errors and saturation.

Latency

# **82 ms**

Payment P99

Traffic

# **6,800 TPS**

Completed transactions

Errors

# **0.02%**

Unexpected failures

Saturation

# **92%**

Replica apply capacity

Illustrative banking telemetry, not measurements from a live system.

## **1.7 White-box versus black-box observability**

Black-box observability measures externally visible behavior.

White-box observability measures internal system behavior.

\#chatgpt-mermaid-\_r_5io\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5io\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5io\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5io\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5io\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5io\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5io\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5io\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5io\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5io\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5io\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5io\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5io\_ p{margin:0;}#chatgpt-mermaid-\_r_5io\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5io\_ .label text,#chatgpt-mermaid-\_r_5io\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ .node rect,#chatgpt-mermaid-\_r_5io\_ .node circle,#chatgpt-mermaid-\_r_5io\_ .node ellipse,#chatgpt-mermaid-\_r_5io\_ .node polygon,#chatgpt-mermaid-\_r_5io\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .rough-node .label text,#chatgpt-mermaid-\_r_5io\_ .node .label text,#chatgpt-mermaid-\_r_5io\_ .image-shape .label,#chatgpt-mermaid-\_r_5io\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5io\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .rough-node .label,#chatgpt-mermaid-\_r_5io\_ .node .label,#chatgpt-mermaid-\_r_5io\_ .image-shape .label,#chatgpt-mermaid-\_r_5io\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5io\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5io\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5io\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5io\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5io\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5io\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5io\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5io\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5io\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5io\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5io\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5io\_ .icon-shape,#chatgpt-mermaid-\_r_5io\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5io\_ .icon-shape p,#chatgpt-mermaid-\_r_5io\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5io\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5io\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5io\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5io\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5io\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5io\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5io\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5io\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5io\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5io\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5io\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5io\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5io\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5io\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5io\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5io\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .node rect,#chatgpt-mermaid-\_r_5io\_ .node circle,#chatgpt-mermaid-\_r_5io\_ .node ellipse,#chatgpt-mermaid-\_r_5io\_ .node polygon,#chatgpt-mermaid-\_r_5io\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5io\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5io\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5io\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5io\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5io\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Black-box synthetic paymentprobeBanking APIConnection poolDatabase engineStorage and replicationApplication telemetryPool telemetryDatabase internal telemetryInfrastructure telemetryWhite-box investigation

Black-box monitoring can detect that payments are failing even when the database reports itself healthy.

White-box telemetry helps determine why.

## **1.8 Observability maturity model**

| Level | Capability                                   |
| ----- | -------------------------------------------- |
| 0     | Reactive manual troubleshooting              |
| 1     | Infrastructure monitoring                    |
| 2     | Database-specific monitoring                 |
| 3     | Application and database correlation         |
| 4     | SLO-driven observability                     |
| 5     | Predictive capacity and regression detection |
| 6     | Evidence-driven operational automation       |

BankDBRE v0.8 will establish educational building blocks for levels 3–5, without claiming a deployed production observability platform.

# **2. Mathematical foundations and telemetry semantics**

## **2.1 Metric types**

A metric is a numerical measurement associated with a timestamp and a set of identifying attributes.

A time series can be represented as:

\\[ M(t,L)=v \\]

Where:

- \\(t\\) is the observation timestamp.
- \\(L\\) is the set of identifying labels.
- \\(v\\) is the measured value.

For example:

```prometheus
bankdb_transactions_total{
    engine="postgresql",
    environment="production",
    operation="payment",
    outcome="good"
} 18392000
```

Every unique combination of metric name and label values creates a separate Prometheus time series.

## **2.2 Counter**

A counter represents a cumulative quantity that increases monotonically within a process or measurement epoch, except when reset.

Database examples include:

| Metric                 | Meaning                        |
| ---------------------- | ------------------------------ |
| Transactions committed | Cumulative successful commits  |
| Deadlocks              | Cumulative deadlock events     |
| WAL bytes              | Cumulative WAL generation      |
| Physical reads         | Cumulative storage reads       |
| Failed payments        | Cumulative unexpected failures |

08001.6K2.4K3.2K10:0010:0110:0210:0310:0410:0510:06

The decrease at 10:04 represents an illustrative process restart.

For observations within the same measurement epoch:

\\[ Rate=\frac{C_2-C_1}{t_2-t_1} \\]

For example:

\\[ \frac{2200-1600}{60}=10\text{ TPS} \\]

Prometheus `rate()` accounts for observed counter resets and extrapolates to the range boundaries.

A custom collector should also track process identity, database startup time or statistics-reset timestamps. A reset can occur without an observed decrease if sufficient activity happens before the next collection.

## **2.3 Gauge**

A gauge represents a value that can increase or decrease.

Examples include:

- Active database connections.
- Available storage.
- Current replication backlog.
- Memory consumption.
- Current CPU utilization.
- Outstanding I/O operations.

0459013518010:0010:0510:1010:1510:2010:2510:30

Do not apply counter-reset semantics to gauges.

A decrease in active connections is a legitimate observation, not a process restart.

## **2.4 Histogram**

A histogram records the distribution of observations across buckets.

Consider 1,000 payment operations:

### **Payment latency distribution**

0–10 ms

300

10–25 ms

350

25–50 ms

250

50–100 ms

80

100–250 ms

15

250–500 ms

4

\>500 ms

1

Total observations

**1,000**

Completed within 100 ms

**98%**

Prometheus classic histograms expose cumulative buckets.

```prometheus
bank_payment_duration_seconds_bucket{le="0.01"} 300
bank_payment_duration_seconds_bucket{le="0.025"} 650
bank_payment_duration_seconds_bucket{le="0.05"} 900
bank_payment_duration_seconds_bucket{le="0.1"} 980
bank_payment_duration_seconds_bucket{le="0.25"} 995
bank_payment_duration_seconds_bucket{le="0.5"} 999
bank_payment_duration_seconds_bucket{le="+Inf"} 1000

bank_payment_duration_seconds_count 1000
```

The `le` label means less than or equal to the bucket boundary.

Histograms normally also expose a `_sum` series containing the sum of observed values.

## **2.5 Histogram quantile estimation**

Suppose the desired percentile falls inside a histogram bucket.

For a classic histogram with linear interpolation:

\\[ Q_p\approx L+ (U-L) \frac{pN-C\_{\text{previous}}} {C\_{\text{current}}-C\_{\text{previous}}} \\]

Where:

- \\(L\\) and \\(U\\) are the lower and upper bucket boundaries.
- \\(N\\) is the total observation count.
- \\(C\_{\text{previous}}\\) is the cumulative count below the bucket.
- \\(C\_{\text{current}}\\) is the cumulative count at the upper boundary.

Using the previous example:

\\[ P99\approx100+ (250-100)\frac{990-980}{995-980} \\]

\\[ P99\approx200\text{ ms} \\]

The true P99 cannot be determined precisely from these bucket counts. The interpolation assumes a distribution within the bucket.

For a 150 ms latency SLO, include a bucket boundary at 150 ms. This allows direct calculation of the proportion of operations satisfying that threshold.

## **2.6 Interactive latency histogram**

### **Explore histogram percentiles**

P50P95P99P99.9

Target observation rank

# **990 / 1,000**

Estimated P99

# **200.0 ms**

Cumulative histogram with illustrative observations and linear interpolation.

## **2.7 Summary**

A summary can expose quantiles calculated within the instrumented process.

| Characteristic              | Histogram                         | Summary                                       |
| --------------------------- | --------------------------------- | --------------------------------------------- |
| Quantile calculation        | Usually at query time             | Usually at instrumentation time               |
| Distribution representation | Buckets                           | Precomputed quantiles                         |
| Cross-instance aggregation  | Supported with compatible buckets | Quantiles generally cannot be aggregated      |
| Accuracy                    | Depends on bucket configuration   | Depends on quantile algorithm                 |
| Cost                        | Depends on number of buckets      | Depends on algorithm and configured quantiles |

Never calculate fleet-wide P99 by averaging instance-level P99 values.

## **2.8 Why averaging percentiles is incorrect**

Consider two database application instances:

| Instance | Requests | P99 latency |
| -------- | -------- | ----------- |
| A        | 100,000  | 20 ms       |
| B        | 100      | 2,000 ms    |

The arithmetic average of the two P99 values is 1,010 ms.

That is not the fleet-wide P99.

Even weighting the percentiles by request count does not reconstruct the underlying distribution.

Aggregate compatible histogram buckets or mergeable distribution sketches before calculating the percentile.

## **2.9 Exemplars**

An exemplar associates a representative measurement with contextual information such as a trace identifier.

\#chatgpt-mermaid-\_r_5me\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5me\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5me\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5me\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5me\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5me\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5me\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5me\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5me\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5me\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5me\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5me\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5me\_ p{margin:0;}#chatgpt-mermaid-\_r_5me\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5me\_ .label text,#chatgpt-mermaid-\_r_5me\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ .node rect,#chatgpt-mermaid-\_r_5me\_ .node circle,#chatgpt-mermaid-\_r_5me\_ .node ellipse,#chatgpt-mermaid-\_r_5me\_ .node polygon,#chatgpt-mermaid-\_r_5me\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .rough-node .label text,#chatgpt-mermaid-\_r_5me\_ .node .label text,#chatgpt-mermaid-\_r_5me\_ .image-shape .label,#chatgpt-mermaid-\_r_5me\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5me\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .rough-node .label,#chatgpt-mermaid-\_r_5me\_ .node .label,#chatgpt-mermaid-\_r_5me\_ .image-shape .label,#chatgpt-mermaid-\_r_5me\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5me\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5me\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5me\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5me\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5me\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5me\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5me\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5me\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5me\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5me\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5me\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5me\_ .icon-shape,#chatgpt-mermaid-\_r_5me\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5me\_ .icon-shape p,#chatgpt-mermaid-\_r_5me\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5me\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5me\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5me\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5me\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5me\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5me\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5me\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5me\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5me\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5me\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5me\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5me\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5me\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5me\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5me\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5me\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .node rect,#chatgpt-mermaid-\_r_5me\_ .node circle,#chatgpt-mermaid-\_r_5me\_ .node ellipse,#chatgpt-mermaid-\_r_5me\_ .node polygon,#chatgpt-mermaid-\_r_5me\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5me\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5me\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5me\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5me\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5me\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Latency histogramSlow observation exemplarTrace IDDistributed traceDatabase execution spanQuery investigation

Exemplars allow an engineer to move from a latency spike on a Grafana dashboard to an example distributed trace.

Trace IDs should not be regular metric labels because they create extremely high cardinality.

## **2.10 Metric cardinality**

Suppose a metric contains the following dimensions:

| Label             | Possible values |
| ----------------- | --------------- |
| Environment       | 3               |
| Region            | 4               |
| Database instance | 50              |
| Operation         | 20              |
| Outcome           | 3               |

The theoretical maximum is:

\\[ 3\times4\times50\times20\times3=36000 \\]

Adding a customer identifier with five million possible values increases the theoretical combination count to 180 billion.

Not all combinations will exist, but the potential resource consumption is unacceptable.

### **Metric cardinality and ingestion calculator**

Database instances**50**

Operation label values**20**

Histogram bucket series, including +Inf**12**

Scrape interval

15 s30 s60 s

Potential time series

# **42,000**

Samples per day

# **241,920,000**

Assumes three outcome values, all combinations present, and classic histogram count and sum series. Excludes other metrics and replication overhead.

### **Label design policy**

| Recommended bounded labels | Avoid as metric labels      |
| -------------------------- | --------------------------- |
| Environment                | Customer ID                 |
| Region                     | Account number              |
| Database engine            | Payment ID                  |
| Service name               | Trace ID                    |
| Operation class            | Raw SQL                     |
| Outcome category           | Exception message           |
| Database role              | Arbitrary URL               |
| Approved workload group    | Unbounded query identifiers |

Query identifiers may be valuable in dedicated, bounded top-query telemetry, but should not be indiscriminately attached to every metric.

## **2.11 Telemetry sampling**

If a system generates 10,000 traces per second and uses a 1% independent head-sampling probability:

\\[ E[SampledTraces]=10000\times0.01=100 \\]

Expected sampled traces per day:

\\[ 100\times86400=8.64\text{ million} \\]

For a rare failure occurring \\(k\\) times, the probability of observing at least one occurrence under independent sampling is:

\\[ P=1-(1-p)^k \\]

At 1% sampling and ten failures:

\\[ P=1-0.99^{10}\approx9.56\\% \\]

This is why random head sampling alone can be insufficient for rare production incidents.

| Strategy                     | Characteristics                            |
| ---------------------------- | ------------------------------------------ |
| Head sampling                | Early decision, relatively low overhead    |
| Tail sampling                | Decision after observing more of the trace |
| Adaptive sampling            | Adjusts sampling to volume or conditions   |
| Error-prioritized sampling   | Retains selected failure traces            |
| Latency-prioritized sampling | Retains selected slow traces               |

Tail sampling cannot recover traces already discarded by upstream head sampling.

## **2.12 Coordinated omission**

As discussed in Lesson 39, a load generator can understate latency if it stops submitting requests while the system is stalled.

A related observability problem occurs when telemetry collection itself slows down during resource exhaustion.

The system can become least observable precisely when engineers need the most evidence.

Measure:

- Intended versus actual collection intervals.
- Dropped telemetry.
- Collector queue depth.
- Export failures.
- Sample age.
- Scheduled versus actual workload arrival time.

# **3. Internal observability architecture**

## **3.1 Enterprise database telemetry architecture**

\#chatgpt-mermaid-\_r_5n1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5n1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5n1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5n1\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5n1\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5n1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5n1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5n1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5n1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5n1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5n1\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5n1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5n1\_ p{margin:0;}#chatgpt-mermaid-\_r_5n1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5n1\_ .label text,#chatgpt-mermaid-\_r_5n1\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ .node rect,#chatgpt-mermaid-\_r_5n1\_ .node circle,#chatgpt-mermaid-\_r_5n1\_ .node ellipse,#chatgpt-mermaid-\_r_5n1\_ .node polygon,#chatgpt-mermaid-\_r_5n1\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .rough-node .label text,#chatgpt-mermaid-\_r_5n1\_ .node .label text,#chatgpt-mermaid-\_r_5n1\_ .image-shape .label,#chatgpt-mermaid-\_r_5n1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5n1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .rough-node .label,#chatgpt-mermaid-\_r_5n1\_ .node .label,#chatgpt-mermaid-\_r_5n1\_ .image-shape .label,#chatgpt-mermaid-\_r_5n1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5n1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5n1\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5n1\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5n1\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5n1\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5n1\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5n1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5n1\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5n1\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5n1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5n1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5n1\_ .icon-shape,#chatgpt-mermaid-\_r_5n1\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5n1\_ .icon-shape p,#chatgpt-mermaid-\_r_5n1\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5n1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5n1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5n1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5n1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5n1\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5n1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5n1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5n1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5n1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5n1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5n1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5n1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5n1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5n1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5n1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .node rect,#chatgpt-mermaid-\_r_5n1\_ .node circle,#chatgpt-mermaid-\_r_5n1\_ .node ellipse,#chatgpt-mermaid-\_r_5n1\_ .node polygon,#chatgpt-mermaid-\_r_5n1\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5n1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5n1\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5n1\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5n1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5n1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SourcesASP.NET Core applicationsSQL ServerPostgreSQLMySQLOS and container runtimeAzure managed servicesOpenTelemetry SDKDatabase exportersInfrastructure exportersAzure MonitorOpenTelemetry CollectorPrometheusTrace backendLog backendMetrics backendRecording and alert rulesAlertmanagerGrafanaIncident managementDBRE investigation

The architecture separates telemetry generation, collection, processing, storage, visualization and operational action.

## **3.2 Push versus pull**

| Characteristic        | Pull                                   | Push                                       |
| --------------------- | -------------------------------------- | ------------------------------------------ |
| Initiator             | Monitoring server                      | Instrumented producer or collector         |
| Example               | Prometheus scrape                      | OTLP export                                |
| Target health         | Scrape success directly observable     | Requires heartbeat or freshness monitoring |
| Network direction     | Collector connects to target           | Producer connects to receiver              |
| Short-lived processes | Can be difficult to scrape             | Often easier to export                     |
| Backpressure          | Scrape timeout and collection behavior | Queueing and retry policies                |

Both approaches can coexist within an enterprise architecture.

## **3.3 Telemetry processing pipeline**

Every stage can fail independently.

A healthy database does not imply a healthy telemetry pipeline.

## **3.4 Telemetry normalization**

Database engines expose different representations of similar concepts.

| Normalized signal   | SQL Server            | PostgreSQL                    | MySQL                              |
| ------------------- | --------------------- | ----------------------------- | ---------------------------------- |
| Active work         | Requests              | Active backends               | Running threads                    |
| Query history       | Query Store           | pg_stat_statements            | Statement digest summaries         |
| Log generation      | Transaction log       | WAL                           | Redo and binary log                |
| Memory pressure     | Memory grants, clerks | Execution memory, OS pressure | Buffer pool, thread memory         |
| Blocking            | Lock and request DMVs | pg_locks, pg_blocking_pids    | data_locks, data_lock_waits        |
| Replication backlog | Send/redo queues      | LSN gaps                      | Relay log and transaction progress |

Normalization must not erase semantic differences.

For example, SQL Server log bytes, PostgreSQL WAL bytes and MySQL binary-log bytes are not interchangeable measures of physical storage activity.

## **3.5 Telemetry timestamps**

A robust observation should distinguish:

| Timestamp       | Meaning                             |
| --------------- | ----------------------------------- |
| Event time      | When the underlying event occurred  |
| Collection time | When the exporter collected it      |
| Ingestion time  | When the backend received it        |
| Evaluation time | When an alert or query evaluated it |

Telemetry age:

\\[ Age=t\_{\text{evaluation}}-t\_{\text{collection}} \\]

Pipeline delay:

\\[ Delay=t\_{\text{ingestion}}-t\_{\text{event}} \\]

Clock synchronization is essential for cross-host correlation.

Use monotonic clocks for local duration measurements and synchronized UTC timestamps for cross-system events.

## **3.6 Measurement epochs**

A counter belongs to a particular measurement lifetime.

Potential epoch boundaries include database restart, failover, exporter restart, statistics reset, plan eviction and metric reinitialization.

A normalized counter sample might contain:

```json
{
  "metric": "database_transactions_total",
  "value": 182000,
  "collected_at": "2026-12-25T10:00:00Z",
  "instance": "bank-db-01",
  "epoch": "database-startup-001",
  "unit": "transactions"
}
```

The epoch prevents accidental comparison of counters from different lifetimes.

## **3.7 Observability platform reliability**

The telemetry system is itself a distributed production system.

Monitor its:

| Component       | Health indicators                         |
| --------------- | ----------------------------------------- |
| SDK             | Dropped spans, export errors              |
| Exporter        | Collection duration, collection failures  |
| Collector       | Queue size, refused telemetry, memory     |
| Prometheus      | Scrape failures, rule evaluation failures |
| Storage backend | Ingestion latency, rejected samples       |
| Alertmanager    | Notification delivery and peer health     |
| Dashboard       | Query errors and data freshness           |

For critical monitoring, use an independent heartbeat or watchdog path so that failure of the primary observability platform does not suppress its own failure notification.

# **4. OpenTelemetry and instrumentation engineering**

## **4.1 OpenTelemetry architecture**

OpenTelemetry provides APIs, SDKs, semantic conventions and collection components for producing and transporting telemetry.

It is not itself a complete telemetry storage and visualization platform.

\#chatgpt-mermaid-\_r_5nf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5nf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5nf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5nf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5nf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5nf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5nf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5nf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5nf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5nf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5nf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5nf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5nf\_ p{margin:0;}#chatgpt-mermaid-\_r_5nf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5nf\_ .label text,#chatgpt-mermaid-\_r_5nf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ .node rect,#chatgpt-mermaid-\_r_5nf\_ .node circle,#chatgpt-mermaid-\_r_5nf\_ .node ellipse,#chatgpt-mermaid-\_r_5nf\_ .node polygon,#chatgpt-mermaid-\_r_5nf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .rough-node .label text,#chatgpt-mermaid-\_r_5nf\_ .node .label text,#chatgpt-mermaid-\_r_5nf\_ .image-shape .label,#chatgpt-mermaid-\_r_5nf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5nf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .rough-node .label,#chatgpt-mermaid-\_r_5nf\_ .node .label,#chatgpt-mermaid-\_r_5nf\_ .image-shape .label,#chatgpt-mermaid-\_r_5nf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5nf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5nf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5nf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5nf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5nf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5nf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5nf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5nf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5nf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5nf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5nf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5nf\_ .icon-shape,#chatgpt-mermaid-\_r_5nf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5nf\_ .icon-shape p,#chatgpt-mermaid-\_r_5nf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5nf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5nf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5nf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5nf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5nf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5nf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5nf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5nf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5nf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5nf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5nf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5nf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .node rect,#chatgpt-mermaid-\_r_5nf\_ .node circle,#chatgpt-mermaid-\_r_5nf\_ .node ellipse,#chatgpt-mermaid-\_r_5nf\_ .node polygon,#chatgpt-mermaid-\_r_5nf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5nf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5nf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5nf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5nf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5nf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application codeOpenTelemetry APISDKProcessorExporterCollectorObservability backendOTLP

## **4.2 Distributed trace structure**

A trace consists of related spans representing operations.

A span typically contains a trace ID, span ID, parent relationship, start time, duration, status, attributes and events.

**Illustrative payment transaction trace**

The commit span consumes 75 ms of a 200 ms request. This suggests investigating log flush and synchronous replication, but does not independently prove either is the cause.

## **4.3 Inclusive versus exclusive duration**

For a span with sequential, non-overlapping child spans:

\\[ ExclusiveTime=ParentTime-\sum ChildTime \\]

For overlapping child spans, subtract the duration of their interval union rather than their summed durations.

Suppose two database calls run concurrently for 80 ms and 100 ms.

If they begin simultaneously, their combined contribution to wall-clock duration is 100 ms, not 180 ms.

Distributed trace analysis must distinguish:

| Measurement        | Meaning                                  |
| ------------------ | ---------------------------------------- |
| Wall-clock latency | User-visible elapsed time                |
| Inclusive duration | Span duration including descendants      |
| Exclusive duration | Span time outside child intervals        |
| CPU time           | Processor execution time                 |
| Critical path      | Dependencies determining completion time |

## **4.4 C#/.NET instrumentation**

Install the applicable packages in an ASP.NET Core application:

```bash
dotnet add package OpenTelemetry.Extensions.Hosting
dotnet add package OpenTelemetry.Instrumentation.AspNetCore
dotnet add package OpenTelemetry.Instrumentation.Http
dotnet add package OpenTelemetry.Instrumentation.SqlClient
dotnet add package OpenTelemetry.Exporter.OpenTelemetryProtocol
```

Pin mutually compatible package versions in production.

Example configuration:

```csharp
using OpenTelemetry.Metrics;
using OpenTelemetry.Resources;
using OpenTelemetry.Trace;

var builder = WebApplication.CreateBuilder(args);

builder.Services.AddOpenTelemetry()
    .ConfigureResource(resource => resource
        .AddService("bank-payment-api"))
    .WithTracing(tracing => tracing
        .AddSource("Banking.Payments")
        .AddAspNetCoreInstrumentation()
        .AddHttpClientInstrumentation()
        .AddSqlClientInstrumentation()
        .AddOtlpExporter())
    .WithMetrics(metrics => metrics
        .AddMeter("Banking.Payments")
        .AddAspNetCoreInstrumentation()
        .AddOtlpExporter());

var app = builder.Build();

app.Run();
```

Example OTLP configuration:

```bash
export OTEL_EXPORTER_OTLP_ENDPOINT=http://localhost:4317
export OTEL_EXPORTER_OTLP_PROTOCOL=grpc
```

The unencrypted localhost endpoint is appropriate only for a controlled local example. Production endpoints should use suitable transport security and authentication.

## **4.5 Custom business metrics**

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;

public static class PaymentTelemetry
{
    public static readonly ActivitySource Activities =
        new("Banking.Payments");

    private static readonly Meter Meter =
        new("Banking.Payments");

    public static readonly Counter<long> Operations =
        Meter.CreateCounter<long>(
            "bank.payment.operations");

    public static readonly Histogram<double> Duration =
        Meter.CreateHistogram<double>(
            "bank.payment.duration",
            unit: "s");
}
```

Instrument a payment operation:

```csharp
using System.Diagnostics;

public async Task<PaymentResult> PostPaymentAsync(
    PaymentRequest request,
    CancellationToken cancellationToken)
{
    using var activity =
        PaymentTelemetry.Activities.StartActivity(
            "payment.post");

    var start = Stopwatch.GetTimestamp();

    string outcome = "unknown";

    try
    {
        var result = await _repository.PostAsync(
            request,
            cancellationToken);

        outcome = result.IsExpectedOutcome
            ? "good"
            : "bad";

        return result;
    }
    catch
    {
        activity?.SetStatus(ActivityStatusCode.Error);
        outcome = "bad";
        throw;
    }
    finally
    {
        PaymentTelemetry.Operations.Add(
            1,
            new("outcome", outcome));

        PaymentTelemetry.Duration.Record(
            Stopwatch.GetElapsedTime(start).TotalSeconds,
            new("outcome", outcome));
    }
}
```

`PaymentRequest`, `PaymentResult` and the repository are assumed application types.

For financial systems, a technical timeout may leave the commit outcome unknown. The SLI can count the request as a failed user experience while a separate financial-outcome signal records that the transaction requires resolution.

## **4.6 OpenTelemetry Collector**

An illustrative collector configuration:

```yaml
receivers:
  otlp:
    protocols:
      grpc:
        endpoint: 0.0.0.0:4317
      http:
        endpoint: 0.0.0.0:4318

processors:
  memory_limiter:
    check_interval: 1s
    limit_mib: 512
    spike_limit_mib: 128

  batch:
    timeout: 5s
    send_batch_size: 1024

exporters:
  debug:
    verbosity: basic

extensions:
  health_check:
    endpoint: 0.0.0.0:13133

service:
  extensions: [health_check]

  pipelines:
    traces:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]

    metrics:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]

    logs:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
```

This is a laboratory configuration. The debug exporter is not a production storage backend, and the exposed listeners require appropriate network isolation.

Collector components vary between distributions.

## **4.7 Tail sampling architecture**

\#chatgpt-mermaid-\_r_5ol\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ol\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ol\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ol\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5ol\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ol\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ol\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ol\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ol\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ol\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ol\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ol\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ol\_ p{margin:0;}#chatgpt-mermaid-\_r_5ol\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5ol\_ .label text,#chatgpt-mermaid-\_r_5ol\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ .node rect,#chatgpt-mermaid-\_r_5ol\_ .node circle,#chatgpt-mermaid-\_r_5ol\_ .node ellipse,#chatgpt-mermaid-\_r_5ol\_ .node polygon,#chatgpt-mermaid-\_r_5ol\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .rough-node .label text,#chatgpt-mermaid-\_r_5ol\_ .node .label text,#chatgpt-mermaid-\_r_5ol\_ .image-shape .label,#chatgpt-mermaid-\_r_5ol\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5ol\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .rough-node .label,#chatgpt-mermaid-\_r_5ol\_ .node .label,#chatgpt-mermaid-\_r_5ol\_ .image-shape .label,#chatgpt-mermaid-\_r_5ol\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5ol\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5ol\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ol\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ol\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5ol\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5ol\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ol\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ol\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5ol\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5ol\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ol\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5ol\_ .icon-shape,#chatgpt-mermaid-\_r_5ol\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5ol\_ .icon-shape p,#chatgpt-mermaid-\_r_5ol\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5ol\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5ol\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ol\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5ol\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5ol\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ol\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ol\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ol\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ol\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5ol\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5ol\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5ol\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5ol\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .node rect,#chatgpt-mermaid-\_r_5ol\_ .node circle,#chatgpt-mermaid-\_r_5ol\_ .node ellipse,#chatgpt-mermaid-\_r_5ol\_ .node polygon,#chatgpt-mermaid-\_r_5ol\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ol\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5ol\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5ol\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5ol\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ol\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application instance ATrace-aware routingApplication instance BApplication instance CCollector holding completetrace contextSampling policyRetainDiscardTrace backendErrorSlow requestRandom baseline sampleOtherwise

Tail sampling requires buffering trace data until a decision can be made.

All spans belonging to the same trace should reach the appropriate sampling decision point.

Capacity approximation:

\\[ BufferedBytes\approx TraceRate\times DecisionWait\times AverageTraceBytes \\]

At 5,000 traces/s, a 10-second decision wait and 4 KB per trace:

\\[ 5000\times10\times4000=200\text{ MB} \\]

Actual collector memory requirements are higher because of internal data structures, queues and processing overhead.

## **4.8 Continuous profiling**

Continuous profiling samples execution stacks to attribute resource consumption.

**Illustrative CPU flame graph**

Frame width represents sampled stack frequency, not necessarily elapsed request time. The function names and widths are synthetic.

| Profile type    | Investigation                       |
| --------------- | ----------------------------------- |
| CPU             | Expensive execution paths           |
| Allocation      | Memory allocation hotspots          |
| Heap            | Retained objects                    |
| Lock contention | Synchronization bottlenecks         |
| Off-CPU         | Time spent blocked or waiting       |
| I/O             | Storage and network execution paths |

Useful tools include Linux `perf`, eBPF-based profilers, .NET EventPipe, `dotnet-trace` and `dotnet-counters`.

Database profiling must be controlled because high-frequency instrumentation can itself affect workload performance.

# **5. Prometheus, Grafana and Alertmanager**

## **5.1 Prometheus architecture**

\#chatgpt-mermaid-\_r_5ot\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ot\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ot\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ot\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5ot\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ot\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ot\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ot\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ot\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ot\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ot\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ot\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ot\_ p{margin:0;}#chatgpt-mermaid-\_r_5ot\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5ot\_ .label text,#chatgpt-mermaid-\_r_5ot\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ .node rect,#chatgpt-mermaid-\_r_5ot\_ .node circle,#chatgpt-mermaid-\_r_5ot\_ .node ellipse,#chatgpt-mermaid-\_r_5ot\_ .node polygon,#chatgpt-mermaid-\_r_5ot\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .rough-node .label text,#chatgpt-mermaid-\_r_5ot\_ .node .label text,#chatgpt-mermaid-\_r_5ot\_ .image-shape .label,#chatgpt-mermaid-\_r_5ot\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5ot\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .rough-node .label,#chatgpt-mermaid-\_r_5ot\_ .node .label,#chatgpt-mermaid-\_r_5ot\_ .image-shape .label,#chatgpt-mermaid-\_r_5ot\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5ot\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5ot\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ot\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ot\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5ot\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5ot\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ot\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ot\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5ot\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5ot\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ot\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5ot\_ .icon-shape,#chatgpt-mermaid-\_r_5ot\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5ot\_ .icon-shape p,#chatgpt-mermaid-\_r_5ot\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5ot\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5ot\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ot\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5ot\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5ot\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ot\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ot\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ot\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ot\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5ot\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5ot\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5ot\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5ot\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .node rect,#chatgpt-mermaid-\_r_5ot\_ .node circle,#chatgpt-mermaid-\_r_5ot\_ .node ellipse,#chatgpt-mermaid-\_r_5ot\_ .node polygon,#chatgpt-mermaid-\_r_5ot\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ot\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5ot\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5ot\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5ot\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ot\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server exporterPrometheus scrapePostgreSQL exporterMySQL exporterTime-series databasePromQLGrafanaRecording rulesAlert rulesAlertmanager

Common exporter choices include PostgreSQL Exporter, MySQL Exporter, SQL Exporter, Node Exporter and Windows Exporter.

The exact SQL Server exporter implementation should be selected according to supported queries, authentication requirements and operational maintenance.

## **5.2 Scrape configuration**

```yaml
global:
  scrape_interval: 15s
  evaluation_interval: 15s

rule_files:
  - rules/database-recording.yml
  - rules/database-alerts.yml

scrape_configs:
  - job_name: sqlserver
    static_configs:
      - targets:
          - sqlserver-exporter:9399

  - job_name: postgresql
    static_configs:
      - targets:
          - postgres-exporter:9187

  - job_name: mysql
    static_configs:
      - targets:
          - mysql-exporter:9104

  - job_name: infrastructure
    static_configs:
      - targets:
          - node-exporter:9100
```

The exporter names and endpoints are illustrative deployment choices.

Production environments should use suitable service discovery, TLS, access controls and secret management.

## **5.3 PromQL fundamentals**

| Function or operator   | Purpose                                    |
| ---------------------- | ------------------------------------------ |
| `rate()`               | Per-second average counter increase        |
| `irate()`              | Rate from the last two samples             |
| `increase()`           | Estimated counter increase over a window   |
| `sum by()`             | Aggregate while preserving selected labels |
| `avg_over_time()`      | Average samples over a range               |
| `max_over_time()`      | Maximum observed sample                    |
| `histogram_quantile()` | Histogram-based quantile estimate          |
| `predict_linear()`     | Linear forecast for gauge values           |
| `resets()`             | Detect observed counter resets             |
| `absent_over_time()`   | Detect absence of matching samples         |

### **Transaction throughput**

```promql
sum by (service) (
  rate(bank_payment_operations_total[5m])
)
```

### **Unexpected failure ratio**

```promql
sum by (service) (
  rate(
    bank_payment_operations_total{
      outcome="bad"
    }[5m]
  )
)
/
sum by (service) (
  rate(bank_payment_operations_total[5m])
)
```

The instrumentation contract must define exactly which outcomes are eligible for the denominator.

### **P99 latency**

```promql
histogram_quantile(
  0.99,
  sum by (service, le) (
    rate(
      bank_payment_duration_seconds_bucket[5m]
    )
  )
)
```

Apply `rate()` before aggregating counters so that individual counter resets can be handled correctly.

### **Mean latency**

```promql
sum by (service) (
  rate(bank_payment_duration_seconds_sum[5m])
)
/
sum by (service) (
  rate(bank_payment_duration_seconds_count[5m])
)
```

## **5.4 Recording rules**

Recording rules precompute frequently used expressions.

```yaml
groups:
  - name: banking-recording
    interval: 30s

    rules:
      - record: service:payment_operations:rate5m
        expr: |
          sum by (service) (
            rate(bank_payment_operations_total[5m])
          )

      - record: service:payment_errors:ratio5m
        expr: |
          sum by (service) (
            rate(
              bank_payment_operations_total{
                outcome="bad"
              }[5m]
            )
          )
          /
          sum by (service) (
            rate(bank_payment_operations_total[5m])
          )

      - record: service:payment_latency:p99_5m
        expr: |
          histogram_quantile(
            0.99,
            sum by (service, le) (
              rate(
                bank_payment_duration_seconds_bucket[5m]
              )
            )
          )
```

Benefits include reduced dashboard query cost, consistent metric definitions and reusable alert expressions.

Recording rules also introduce additional time series and evaluation overhead.

## **5.5 Grafana dashboard hierarchy**

A mature database observability platform should organize dashboards around investigation workflows.

Level 1

**Business reliability**

Payments, errors, latency, SLO burn

Level 2

**Database fleet health**

Instances, roles, availability, replication

Level 3

**Resource diagnostics**

CPU, memory, I/O, logs, connections

Level 4

**Query investigation**

Fingerprints, plans, waits, blocking

Level 5

**Recovery and governance**

Backups, maintenance, capacity, evidence

## **5.6 Alertmanager**

Alertmanager manages alert grouping, routing, inhibition, deduplication and silencing.

Example:

```yaml
route:
  receiver: dbre-operations
  group_by:
    - alertname
    - service
    - environment

  group_wait: 30s
  group_interval: 5m
  repeat_interval: 4h

  routes:
    - matchers:
        - severity="critical"
      receiver: dbre-critical

inhibit_rules:
  - source_matchers:
      - alertname="DatabaseUnavailable"
    target_matchers:
      - alertname="DatabaseQueryLatencyHigh"
    equal:
      - instance
      - environment

receivers:
  - name: dbre-operations
    webhook_configs:
      - url: https://incident-gateway.example/dbre

  - name: dbre-critical
    webhook_configs:
      - url: https://incident-gateway.example/critical
```

These are placeholder endpoints.

Inhibition should suppress redundant symptoms, not independent financial correctness violations.

# **6. SQL Server observability engineering**

## **6.1 SQL Server telemetry architecture**

\#chatgpt-mermaid-\_r_5qj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5qj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5qj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5qj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5qj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5qj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5qj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5qj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5qj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5qj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5qj\_ p{margin:0;}#chatgpt-mermaid-\_r_5qj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5qj\_ .label text,#chatgpt-mermaid-\_r_5qj\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ .node rect,#chatgpt-mermaid-\_r_5qj\_ .node circle,#chatgpt-mermaid-\_r_5qj\_ .node ellipse,#chatgpt-mermaid-\_r_5qj\_ .node polygon,#chatgpt-mermaid-\_r_5qj\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .rough-node .label text,#chatgpt-mermaid-\_r_5qj\_ .node .label text,#chatgpt-mermaid-\_r_5qj\_ .image-shape .label,#chatgpt-mermaid-\_r_5qj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5qj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .rough-node .label,#chatgpt-mermaid-\_r_5qj\_ .node .label,#chatgpt-mermaid-\_r_5qj\_ .image-shape .label,#chatgpt-mermaid-\_r_5qj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5qj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5qj\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qj\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qj\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5qj\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5qj\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5qj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5qj\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5qj\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5qj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5qj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5qj\_ .icon-shape,#chatgpt-mermaid-\_r_5qj\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5qj\_ .icon-shape p,#chatgpt-mermaid-\_r_5qj\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5qj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5qj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5qj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5qj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5qj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5qj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5qj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5qj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5qj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5qj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5qj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5qj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .node rect,#chatgpt-mermaid-\_r_5qj\_ .node circle,#chatgpt-mermaid-\_r_5qj\_ .node ellipse,#chatgpt-mermaid-\_r_5qj\_ .node polygon,#chatgpt-mermaid-\_r_5qj\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5qj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5qj\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5qj\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5qj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5qj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL Server engineDynamic Management ViewsQuery StoreExtended EventsPerformance countersError logSQL Server AuditResource diagnosticsHistorical query and plananalysisEvent-level investigationOperational investigationSecurity and complianceevidence

| Mechanism            | Primary use                    | Important limitation                     |
| -------------------- | ------------------------------ | ---------------------------------------- |
| DMVs                 | Current and cumulative state   | Often reset or scoped to object lifetime |
| Query Store          | Historical queries and plans   | Aggregated runtime intervals             |
| Extended Events      | Selected detailed events       | Configuration-dependent overhead         |
| Performance counters | Resource and engine activity   | Counter-type-specific interpretation     |
| Error log            | Engine operational events      | Not comprehensive request telemetry      |
| SQL Server Audit     | Security and compliance events | Separate from performance monitoring     |

## **6.2 Active request investigation**

```sql
SELECT
    r.session_id,
    r.request_id,
    r.status,
    r.command,
    DB_NAME(r.database_id) AS database_name,
    r.cpu_time,
    r.total_elapsed_time,
    r.logical_reads,
    r.reads,
    r.writes,
    r.wait_type,
    r.wait_time,
    r.wait_resource,
    r.blocking_session_id,
    r.granted_query_memory,
    r.query_hash,
    r.query_plan_hash
FROM sys.dm_exec_requests AS r
WHERE r.session_id <> @@SPID
ORDER BY r.total_elapsed_time DESC;
```

Interpretation:

| Observation                | Investigation                     |
| -------------------------- | --------------------------------- |
| High CPU time              | Expensive execution               |
| High elapsed time, low CPU | Waiting or blocking               |
| High logical reads         | Access amplification              |
| High physical reads        | Storage access and cache behavior |
| Blocking session present   | Lock dependency                   |
| Large memory grant         | Execution workspace pressure      |

Request-level counters are not always equivalent to total application transaction resource consumption.

## **6.3 Wait statistics**

```sql
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms,
    wait_time_ms - signal_wait_time_ms
        AS resource_wait_ms
FROM sys.dm_os_wait_stats
WHERE waiting_tasks_count > 0
ORDER BY wait_time_ms DESC;
```

Wait statistics are cumulative.

For two snapshots:

\\[ WaitRate= \frac{\Delta WaitTime}{\Delta ObservationTime} \\]

Wait time can accumulate across multiple concurrent workers, so total wait milliseconds per second may exceed 1,000.

| Wait type             | Investigation                               |
| --------------------- | ------------------------------------------- |
| `PAGEIOLATCH_*`       | Data-page I/O                               |
| `WRITELOG`            | Log flush                                   |
| `HADR_SYNC_COMMIT`    | Synchronous replica acknowledgment          |
| `RESOURCE_SEMAPHORE`  | Execution-memory grant                      |
| `THREADPOOL`          | Worker availability                         |
| `LCK_M_*`             | Lock contention                             |
| `PAGELATCH_*`         | In-memory page latch contention             |
| `SOS_SCHEDULER_YIELD` | Scheduler and CPU demand                    |
| `ASYNC_NETWORK_IO`    | Client consumption or network-related delay |

The wait type identifies where work waited, not necessarily the ultimate root cause.

## **6.4 Wait correlation example**

WRITELOG wait ms/sHADR_SYNC_COMMIT wait ms/s

05501.1K1.6K2.2K10:0010:0510:1010:1510:2010:25

This synthetic example suggests that synchronous replication acknowledgment should be investigated before local log storage.

Confirm with replica transport, remote log flush, network latency and commit-span telemetry.

## **6.5 Query Store**

Query Store provides historical information about queries, plans and runtime statistics.

```sql
ALTER DATABASE [BankingLedger]
SET QUERY_STORE = ON;
```

Illustrative configuration:

```sql
ALTER DATABASE [BankingLedger]
SET QUERY_STORE (
    OPERATION_MODE = READ_WRITE,
    QUERY_CAPTURE_MODE = AUTO,
    MAX_STORAGE_SIZE_MB = 2048,
    INTERVAL_LENGTH_MINUTES = 15,
    WAIT_STATS_CAPTURE_MODE = ON
);
```

Select the actual storage budget and capture policy according to workload size and SQL Server version.

## **6.6 Historical plan performance**

```sql
SELECT
    q.query_id,
    p.plan_id,
    SUM(rs.count_executions) AS executions,

    SUM(
        CAST(rs.count_executions AS float)
        * rs.avg_duration
    )
    / NULLIF(SUM(rs.count_executions), 0)
    / 1000.0 AS weighted_avg_duration_ms,

    SUM(
        CAST(rs.count_executions AS float)
        * rs.avg_cpu_time
    )
    / NULLIF(SUM(rs.count_executions), 0)
    / 1000.0 AS weighted_avg_cpu_ms

FROM sys.query_store_query AS q
JOIN sys.query_store_plan AS p
    ON p.query_id = q.query_id
JOIN sys.query_store_runtime_stats AS rs
    ON rs.plan_id = p.plan_id
JOIN sys.query_store_runtime_stats_interval AS i
    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id

WHERE i.start_time >= DATEADD(
    hour, -24, SYSUTCDATETIME()
)
AND rs.execution_type = 0

GROUP BY q.query_id, p.plan_id
ORDER BY weighted_avg_duration_ms DESC;
```

This calculates execution-count-weighted averages across Query Store intervals.

Do not average interval averages without considering execution counts.

Query Store aggregated averages cannot reconstruct exact per-execution P99 latency.

## **6.7 Plan regression detection**

Suppose one query changes from Plan A to Plan B.

**Plan A — Baseline**

# **18 ms**

Average execution duration

**Plan B — Regression**

# **240 ms**

Average execution duration

Illustrative regression factor:

\\[ Regression=\frac{240}{18}=13.33 \\]

Investigate changes in parameters, statistics, data distribution, cardinality estimates, resource availability and execution plans.

Plan forcing may be an appropriate temporary mitigation after validating the previous plan against representative workloads.

```sql
EXEC sys.sp_query_store_force_plan
    @query_id = 42,
    @plan_id = 101;
```

The identifiers are placeholders. Do not force plans automatically solely because an average-duration threshold was exceeded.

## **6.8 Extended Events**

Extended Events provides event-based engine instrumentation.

A laboratory session for completed RPC calls:

```sql
CREATE EVENT SESSION [bank_slow_rpc]
ON SERVER

ADD EVENT sqlserver.rpc_completed (
    ACTION (
        sqlserver.database_id,
        sqlserver.session_id,
        sqlserver.query_hash
    )
    WHERE (
        [duration] >= 100000
    )
)

ADD TARGET package0.event_file (
    SET filename = N'D:\XE\bank_slow_rpc.xel',
        max_file_size = 100,
        max_rollover_files = 4
)

WITH (
    MAX_MEMORY = 4096 KB,
    MAX_DISPATCH_LATENCY = 5 SECONDS,
    STARTUP_STATE = OFF
);
```

Start the session:

```sql
ALTER EVENT SESSION [bank_slow_rpc]
ON SERVER STATE = START;
```

The duration threshold is intended as 100 ms for this event's microsecond duration field.

Validate event metadata, supported actions and target paths on the installed version.

Even when SQL text is not explicitly added as an action, an event may contain statement or parameter-related fields. Review event payloads before exporting financial workload telemetry.

## **6.9 Blocking diagnostics**

```sql
SELECT
    session_id,
    blocking_session_id,
    wait_type,
    wait_time,
    wait_resource,
    status
FROM sys.dm_exec_requests
WHERE blocking_session_id <> 0;
```

Illustrative blocking tree:

The root blocker may be a sleeping session with an open transaction and therefore absent from the active-request view.

Correlate `sys.dm_exec_sessions`, transaction DMVs and lock information.

## **6.10 Deadlock diagnostics**

SQL Server's `system_health` Extended Events session commonly captures deadlock reports on SQL Server installations.

A deadlock graph describes the participating processes, resources and victim.

\#chatgpt-mermaid-\_r_5sj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5sj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5sj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5sj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5sj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5sj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5sj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5sj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5sj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5sj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5sj\_ p{margin:0;}#chatgpt-mermaid-\_r_5sj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5sj\_ .label text,#chatgpt-mermaid-\_r_5sj\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ .node rect,#chatgpt-mermaid-\_r_5sj\_ .node circle,#chatgpt-mermaid-\_r_5sj\_ .node ellipse,#chatgpt-mermaid-\_r_5sj\_ .node polygon,#chatgpt-mermaid-\_r_5sj\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .rough-node .label text,#chatgpt-mermaid-\_r_5sj\_ .node .label text,#chatgpt-mermaid-\_r_5sj\_ .image-shape .label,#chatgpt-mermaid-\_r_5sj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5sj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .rough-node .label,#chatgpt-mermaid-\_r_5sj\_ .node .label,#chatgpt-mermaid-\_r_5sj\_ .image-shape .label,#chatgpt-mermaid-\_r_5sj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5sj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5sj\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sj\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sj\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5sj\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5sj\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sj\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5sj\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5sj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5sj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5sj\_ .icon-shape,#chatgpt-mermaid-\_r_5sj\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5sj\_ .icon-shape p,#chatgpt-mermaid-\_r_5sj\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5sj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5sj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5sj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5sj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5sj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5sj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5sj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5sj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5sj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5sj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5sj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5sj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5sj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5sj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5sj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .node rect,#chatgpt-mermaid-\_r_5sj\_ .node circle,#chatgpt-mermaid-\_r_5sj\_ .node ellipse,#chatgpt-mermaid-\_r_5sj\_ .node polygon,#chatgpt-mermaid-\_r_5sj\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5sj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5sj\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5sj\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5sj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5sj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction AResource 2Transaction BResource 1Waits forHeld byWaits forHeld by

Deadlocks differ from ordinary blocking because they contain a cyclic dependency.

Investigate inconsistent access ordering, unnecessarily long transactions, missing indexes and transaction isolation behavior.

## **6.11 Performance counters**

```sql
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value,
    cntr_type
FROM sys.dm_os_performance_counters
WHERE counter_name IN (
    'Batch Requests/sec',
    'Transactions/sec',
    'Log Bytes Flushed/sec',
    'Page life expectancy',
    'Memory Grants Pending',
    'User Connections'
);
```

Despite the `/sec` suffix, some DMV counter values are cumulative and require interval calculations.

Interpret the counter type and associated base counter where applicable.

## **6.12 Transaction log monitoring**

```sql
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases;
```

Inside the target database:

```sql
SELECT
    total_log_size_in_bytes,
    used_log_space_in_bytes,
    used_log_space_in_percent,
    log_space_in_bytes_since_last_backup
FROM sys.dm_db_log_space_usage;
```

Correlate log usage with log generation rate, backup continuity, active transactions, replication progress and storage headroom.

## **6.13 SQL Server observability matrix**

| Area               | Primary diagnostic source                |
| ------------------ | ---------------------------------------- |
| CPU saturation     | `sys.dm_os_schedulers`                   |
| Query CPU demand   | `sys.dm_exec_query_stats`                |
| Plan regression    | Query Store                              |
| Memory allocation  | `sys.dm_os_memory_clerks`                |
| Grant pressure     | `sys.dm_exec_query_memory_grants`        |
| Storage latency    | `sys.dm_io_virtual_file_stats`           |
| Blocking           | `sys.dm_exec_requests`, transaction DMVs |
| Deadlocks          | Extended Events                          |
| Log retention      | `sys.databases`, log-space DMVs          |
| HA and replication | HADR DMVs                                |
| Backup history     | `msdb` backup tables                     |
| Security events    | SQL Server Audit                         |

# **7. PostgreSQL observability engineering**

## **7.1 Statistics architecture**

Modern PostgreSQL versions use shared-memory-based cumulative statistics infrastructure.

Before PostgreSQL 15, PostgreSQL used a separate statistics collector process for cumulative statistics.

\#chatgpt-mermaid-\_r_5t3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5t3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5t3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5t3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5t3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5t3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5t3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5t3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5t3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5t3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5t3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5t3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5t3\_ p{margin:0;}#chatgpt-mermaid-\_r_5t3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5t3\_ .label text,#chatgpt-mermaid-\_r_5t3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ .node rect,#chatgpt-mermaid-\_r_5t3\_ .node circle,#chatgpt-mermaid-\_r_5t3\_ .node ellipse,#chatgpt-mermaid-\_r_5t3\_ .node polygon,#chatgpt-mermaid-\_r_5t3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .rough-node .label text,#chatgpt-mermaid-\_r_5t3\_ .node .label text,#chatgpt-mermaid-\_r_5t3\_ .image-shape .label,#chatgpt-mermaid-\_r_5t3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5t3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .rough-node .label,#chatgpt-mermaid-\_r_5t3\_ .node .label,#chatgpt-mermaid-\_r_5t3\_ .image-shape .label,#chatgpt-mermaid-\_r_5t3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5t3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5t3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5t3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5t3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5t3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5t3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5t3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5t3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5t3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5t3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5t3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5t3\_ .icon-shape,#chatgpt-mermaid-\_r_5t3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5t3\_ .icon-shape p,#chatgpt-mermaid-\_r_5t3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5t3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5t3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5t3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5t3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5t3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5t3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5t3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5t3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5t3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5t3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5t3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5t3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5t3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5t3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5t3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5t3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .node rect,#chatgpt-mermaid-\_r_5t3\_ .node circle,#chatgpt-mermaid-\_r_5t3\_ .node ellipse,#chatgpt-mermaid-\_r_5t3\_ .node polygon,#chatgpt-mermaid-\_r_5t3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5t3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5t3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5t3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5t3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5t3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Backend processesBackend-local statisticsBackground processesShared statistics structuresStatistics viewsExporterCurrent activity and waitstatepg_stat_activitypg_stat_statementsextension

Statistics may be cached within a transaction according to configuration and access behavior.

Avoid holding a monitoring transaction open indefinitely while expecting continuously refreshed statistics.

## **7.2 Database-level statistics**

```sql
SELECT
    datname,
    numbackends,
    xact_commit,
    xact_rollback,
    blks_read,
    blks_hit,
    tup_returned,
    tup_fetched,
    tup_inserted,
    tup_updated,
    tup_deleted,
    temp_files,
    temp_bytes,
    deadlocks,
    stats_reset
FROM pg_stat_database
WHERE datname IS NOT NULL;
```

Capture interval deltas.

\\[ TPS= \frac{\Delta Commits+\Delta Rollbacks}{\Delta t} \\]

This is a database transaction rate, not necessarily a business-payment rate.

## **7.3 Active sessions and wait events**

```sql
SELECT
    pid,
    datname,
    application_name,
    backend_type,
    state,
    wait_event_type,
    wait_event,
    clock_timestamp() - xact_start
        AS transaction_age,
    clock_timestamp() - query_start
        AS query_age
FROM pg_stat_activity
WHERE pid <> pg_backend_pid()
ORDER BY xact_start NULLS LAST;
```

Important wait-event categories include:

| Category  | Investigation               |
| --------- | --------------------------- |
| Lock      | Heavyweight lock dependency |
| LWLock    | Internal lightweight lock   |
| IO        | I/O operation               |
| Client    | Client communication        |
| IPC       | Interprocess coordination   |
| BufferPin | Buffer pin dependency       |
| Timeout   | Timed waiting               |
| Activity  | Background process activity |

An active backend without a reported wait event is not definitive proof of CPU consumption.

## **7.4 pg_stat_statements**

Enable the extension using the applicable server configuration:

```ini
shared_preload_libraries = 'pg_stat_statements'
compute_query_id = auto
pg_stat_statements.track = top
```

Preserve other required preload libraries when modifying this setting. Adding the library generally requires a restart.

```sql
CREATE EXTENSION IF NOT EXISTS pg_stat_statements;
```

Query workload summary:

```sql
SELECT
    queryid,
    calls,
    plans,
    total_exec_time,
    mean_exec_time,
    stddev_exec_time,
    rows,
    shared_blks_hit,
    shared_blks_read,
    temp_blks_read,
    temp_blks_written,
    wal_records,
    wal_bytes
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 30;
```

The query intentionally excludes the raw query text.

## **7.5 PostgreSQL query fingerprinting**

These statements have similar structural forms:

```sql
SELECT balance_units
FROM accounts
WHERE account_id = 1001;
```

```sql
SELECT balance_units
FROM accounts
WHERE account_id = 1002;
```

A normalized representation could be:

```sql
SELECT balance_units
FROM accounts
WHERE account_id = $1;
```

Fingerprinting groups structurally similar queries.

PostgreSQL query identifiers are implementation-dependent and should not be assumed stable across all versions, database objects or environments.

`pg_stat_statements` does not provide a complete historical execution-plan repository equivalent to SQL Server Query Store.

## **7.6 pg_stat_io**

```sql
SELECT *
FROM pg_stat_io
ORDER BY backend_type, object, context;
```

`pg_stat_io` provides I/O statistics across applicable backend types, objects and contexts.

It was introduced in PostgreSQL 16. Its available columns have evolved in subsequent versions.

Investigate:

| Dimension    | Examples                                                 |
| ------------ | -------------------------------------------------------- |
| Backend type | Client backend, autovacuum worker                        |
| Context      | Normal, bulk read, bulk write, vacuum                    |
| Object       | Applicable relation or WAL objects, depending on version |
| Operation    | Read, write, extend, fsync                               |
| Timing       | Applicable accumulated I/O time                          |

I/O timing instrumentation may require settings such as `track_io_timing` and `track_wal_io_timing`.

Evaluate their overhead on the target platform.

## **7.7 auto_explain**

The `auto_explain` module can capture plans for selected slow statements.

Illustrative configuration:

```ini
session_preload_libraries = 'auto_explain'

auto_explain.log_min_duration = '500ms'
auto_explain.log_analyze = off
auto_explain.log_format = 'json'
auto_explain.sample_rate = 0.05
```

For a controlled investigation:

```sql
LOAD 'auto_explain';

SET auto_explain.log_min_duration = '100ms';
SET auto_explain.log_analyze = on;
SET auto_explain.log_buffers = on;
SET auto_explain.log_timing = off;
```

Execution analysis can add overhead, including instrumentation for statements that ultimately do not exceed the logging threshold.

Captured plans may expose sensitive query literals and object names.

## **7.8 Structured logging**

Example settings:

```ini
logging_collector = on
log_destination = 'jsonlog'

log_min_duration_statement = 500
log_lock_waits = on
deadlock_timeout = '1s'

log_checkpoints = on
log_autovacuum_min_duration = '1s'
log_temp_files = '64MB'
```

Some settings require restart or reload.

Slow-statement logging should be configured according to the organization's sensitive-data handling policy.

## **7.9 Blocking diagnostics**

```sql
SELECT
    blocked.pid AS blocked_pid,
    blocker.pid AS blocker_pid,
    blocked.wait_event_type,
    blocked.wait_event,
    clock_timestamp() - blocked.query_start
        AS blocked_query_age,
    clock_timestamp() - blocker.xact_start
        AS blocker_transaction_age
FROM pg_stat_activity AS blocked
CROSS JOIN LATERAL
    unnest(pg_blocking_pids(blocked.pid))
    AS b(blocker_pid)
JOIN pg_stat_activity AS blocker
    ON blocker.pid = b.blocker_pid;
```

Inspect locks:

```sql
SELECT
    locktype,
    database,
    relation,
    page,
    tuple,
    transactionid,
    virtualxid,
    pid,
    mode,
    granted
FROM pg_locks
WHERE NOT granted;
```

PostgreSQL row-level contention may appear as transaction-ID lock waiting rather than a directly visible tuple lock.

## **7.10 Vacuum and transaction horizon monitoring**

```sql
SELECT
    schemaname,
    relname,
    n_live_tup,
    n_dead_tup,
    last_autovacuum,
    autovacuum_count,
    last_autoanalyze,
    autoanalyze_count
FROM pg_stat_user_tables
ORDER BY n_dead_tup DESC
LIMIT 30;
```

Inspect old transaction horizons:

```sql
SELECT
    pid,
    state,
    xact_start,
    backend_xmin,
    age(backend_xmin) AS xmin_age
FROM pg_stat_activity
WHERE backend_xmin IS NOT NULL
ORDER BY xmin_age DESC;
```

Long-lived snapshots can prevent cleanup of obsolete row versions.

This connects directly to the maintenance and capacity engineering models from Lessons 38 and 39.

## **7.11 WAL and replication observability**

```sql
SELECT
    wal_records,
    wal_fpi,
    wal_bytes,
    stats_reset
FROM pg_stat_wal;
```

Replication slots:

```sql
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_distance_bytes
FROM pg_replication_slots;
```

The LSN distance is an estimate of the WAL position span, not an exact measurement of disk space retained exclusively by that slot.

Primary replication view:

```sql
SELECT
    application_name,
    state,
    sync_state,

    pg_wal_lsn_diff(
        pg_current_wal_lsn(), sent_lsn
    ) AS unsent_bytes,

    pg_wal_lsn_diff(
        sent_lsn, write_lsn
    ) AS transport_gap_bytes,

    pg_wal_lsn_diff(
        write_lsn, flush_lsn
    ) AS flush_gap_bytes,

    pg_wal_lsn_diff(
        flush_lsn, replay_lsn
    ) AS replay_gap_bytes

FROM pg_stat_replication;
```

These values can be temporarily inconsistent because the observed positions are updated asynchronously.

## **7.12 PostgreSQL observability matrix**

| Area                      | Primary source                   |
| ------------------------- | -------------------------------- |
| Database transaction rate | `pg_stat_database`               |
| Current activity          | `pg_stat_activity`               |
| Query workload            | `pg_stat_statements`             |
| Execution plans           | `EXPLAIN`, `auto_explain`        |
| Storage activity          | `pg_stat_io`                     |
| Blocking                  | `pg_blocking_pids()`, `pg_locks` |
| Maintenance               | Statistics and progress views    |
| WAL                       | `pg_stat_wal`                    |
| Replication               | `pg_stat_replication`            |
| WAL retention             | `pg_replication_slots`           |
| Backup progress           | `pg_stat_progress_basebackup`    |
| CPU and process memory    | OS-level instrumentation         |

# **8. MySQL InnoDB observability engineering**

## **8.1 Performance Schema architecture**

Performance Schema instruments server execution and exposes collected information through in-memory tables.

\#chatgpt-mermaid-\_r_60c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_60c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_60c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_60c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_60c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_60c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_60c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_60c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_60c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_60c\_ p{margin:0;}#chatgpt-mermaid-\_r_60c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_60c\_ .label text,#chatgpt-mermaid-\_r_60c\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ .node rect,#chatgpt-mermaid-\_r_60c\_ .node circle,#chatgpt-mermaid-\_r_60c\_ .node ellipse,#chatgpt-mermaid-\_r_60c\_ .node polygon,#chatgpt-mermaid-\_r_60c\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .rough-node .label text,#chatgpt-mermaid-\_r_60c\_ .node .label text,#chatgpt-mermaid-\_r_60c\_ .image-shape .label,#chatgpt-mermaid-\_r_60c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_60c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .rough-node .label,#chatgpt-mermaid-\_r_60c\_ .node .label,#chatgpt-mermaid-\_r_60c\_ .image-shape .label,#chatgpt-mermaid-\_r_60c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_60c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_60c\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60c\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60c\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_60c\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60c\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60c\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_60c\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_60c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_60c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_60c\_ .icon-shape,#chatgpt-mermaid-\_r_60c\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_60c\_ .icon-shape p,#chatgpt-mermaid-\_r_60c\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_60c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_60c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_60c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_60c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_60c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_60c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_60c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_60c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_60c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_60c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_60c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_60c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_60c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_60c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .node rect,#chatgpt-mermaid-\_r_60c\_ .node circle,#chatgpt-mermaid-\_r_60c\_ .node ellipse,#chatgpt-mermaid-\_r_60c\_ .node polygon,#chatgpt-mermaid-\_r_60c\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_60c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_60c\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_60c\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_60c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_60c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MySQL execution threadsPerformance SchemainstrumentsInnoDB subsystemsConfigured consumersCurrent eventsEvent historySummary tablessys schema viewsDiagnostic queries

Performance Schema configuration determines what is instrumented and retained.

## **8.2 Instruments and consumers**

```sql
SELECT
    NAME,
    ENABLED,
    TIMED
FROM performance_schema.setup_instruments
WHERE NAME LIKE 'wait/io/file/innodb/%';
```

```sql
SELECT
    NAME,
    ENABLED
FROM performance_schema.setup_consumers;
```

Do not indiscriminately enable every instrument and consumer in production.

Select instrumentation based on the diagnostic objective and measured overhead.

## **8.3 Statement digest summaries**

```sql
SELECT
    SCHEMA_NAME,
    DIGEST,
    COUNT_STAR,

    SUM_TIMER_WAIT / 1000000000000
        AS total_elapsed_seconds,

    AVG_TIMER_WAIT / 1000000000
        AS avg_elapsed_ms,

    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT,
    SUM_CREATED_TMP_DISK_TABLES,
    SUM_NO_INDEX_USED,
    FIRST_SEEN,
    LAST_SEEN

FROM performance_schema
    .events_statements_summary_by_digest

ORDER BY SUM_TIMER_WAIT DESC
LIMIT 30;
```

Performance Schema timer values are normalized to picoseconds.

\\[ 1\text{ ms}=10^9\text{ ps} \\]

Elapsed timer measurements must not automatically be interpreted as CPU time.

## **8.4 Query access amplification**

A useful workload-efficiency indicator:

\\[ Amplification= \frac{RowsExamined}{RowsReturned} \\]

For example:

```plaintext
Rows examined: 50,000,000
Rows returned:     50,000
```

\\[ Amplification=1000 \\]

This can indicate inefficient access patterns, but aggregation queries and analytical scans may legitimately examine many more rows than they return.

## **8.5 sys schema**

The MySQL `sys` schema provides more accessible diagnostic views over Performance Schema and other server metadata.

```sql
SELECT
    query,
    exec_count,
    total_latency,
    avg_latency,
    rows_sent,
    rows_examined,
    tmp_disk_tables
FROM sys.statement_analysis
LIMIT 20;
```

Some `sys` views format durations as human-readable strings.

Use raw numeric sources or appropriate `x$` views for programmatic telemetry.

## **8.6 InnoDB buffer-pool monitoring**

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_buffer_pool_read_requests',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_pages_dirty',
    'Innodb_buffer_pool_pages_free',
    'Innodb_buffer_pool_wait_free'
);
```

Interval-based approximate buffer-pool hit ratio:

\\[ HitRatio= 1- \frac{\Delta InnodbBufferPoolReads} {\Delta InnodbBufferPoolReadRequests} \\]

A high hit ratio does not establish that the workload is efficient.

## **8.7 InnoDB internal metrics**

```sql
SELECT
    NAME,
    SUBSYSTEM,
    COUNT,
    TYPE,
    STATUS
FROM information_schema.INNODB_METRICS
WHERE STATUS = 'enabled'
ORDER BY SUBSYSTEM, NAME;
```

Important areas include buffer management, transactions, locking, redo logging, purge and flushing.

Metric names and enablement should be verified against the target MySQL release.

## **8.8 Blocking diagnostics**

```sql
SELECT
    REQUESTING_ENGINE_TRANSACTION_ID,
    BLOCKING_ENGINE_TRANSACTION_ID,
    REQUESTING_ENGINE_LOCK_ID,
    BLOCKING_ENGINE_LOCK_ID
FROM performance_schema.data_lock_waits;
```

Inspect the associated locks:

```sql
SELECT
    ENGINE_TRANSACTION_ID,
    OBJECT_SCHEMA,
    OBJECT_NAME,
    INDEX_NAME,
    LOCK_TYPE,
    LOCK_MODE,
    LOCK_STATUS
FROM performance_schema.data_locks;
```

For operational convenience:

```sql
SELECT *
FROM sys.innodb_lock_waits;
```

MySQL locking can involve record, gap and next-key locks, depending on isolation level and access patterns.

## **8.9 Deadlocks and InnoDB status**

```sql
SHOW ENGINE INNODB STATUS\G
```

Relevant sections can include:

| Section                  | Investigation                   |
| ------------------------ | ------------------------------- |
| Latest detected deadlock | Most recently reported deadlock |
| Transactions             | Transaction and lock activity   |
| Semaphores               | Internal synchronization        |
| File I/O                 | Pending and completed I/O       |
| Log                      | Redo and checkpoint progress    |
| Buffer pool and memory   | Cache and dirty-page behavior   |
| Row operations           | Foreground activity             |

`SHOW ENGINE INNODB STATUS` is a diagnostic snapshot, not a complete historical event store.

For controlled deadlock logging:

```sql
SET GLOBAL innodb_print_all_deadlocks = ON;
```

Review log volume and sensitive statement content before enabling this in production.

## **8.10 Redo, undo and binary-log monitoring**

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_os_log_written',
    'Innodb_log_waits',
    'Innodb_history_list_length'
);
```

Availability of individual status variables is version-dependent. History-list information can also be obtained through applicable InnoDB metrics and InnoDB status.

Distinguish the following:

| Structure  | Observability objective                        |
| ---------- | ---------------------------------------------- |
| Redo log   | Durable change logging and checkpoint pressure |
| Undo       | Version retention and purge progress           |
| Binary log | Replication and point-in-time recovery         |
| Relay log  | Replica receipt and apply backlog              |

They represent different internal mechanisms.

## **8.11 Replication monitoring**

```sql
SHOW REPLICA STATUS\G
```

```sql
SELECT *
FROM performance_schema
    .replication_connection_status;
```

```sql
SELECT *
FROM performance_schema
    .replication_applier_status_by_worker;
```

Investigate connection state, applier state, worker errors, transaction progress and GTID sets.

`Seconds_Behind_Source` alone is not a sufficient replication-health or RPO measurement.

A disconnected or stalled replica can have misleading or unavailable lag estimates.

## **8.12 MySQL observability matrix**

| Area                  | Primary source                         |
| --------------------- | -------------------------------------- |
| Query workload        | Statement digest summaries             |
| Current statements    | `events_statements_current`            |
| Historical statements | Configured statement history consumers |
| Memory                | Performance Schema memory summaries    |
| I/O                   | File summary tables                    |
| Blocking              | `data_locks`, `data_lock_waits`        |
| Deadlocks             | InnoDB status and error log            |
| Buffer pool           | Global status and InnoDB metrics       |
| Redo                  | InnoDB metrics and global status       |
| Undo                  | InnoDB history and purge metrics       |
| Replication           | Replication Performance Schema tables  |
| Operational views     | `sys` schema                           |

## **8.13 Cross-engine observability comparison**

| Capability                    | SQL Server                        | PostgreSQL                                           | MySQL                               |
| ----------------------------- | --------------------------------- | ---------------------------------------------------- | ----------------------------------- |
| Native query-plan history     | Query Store                       | Additional tooling generally needed                  | Additional tooling generally needed |
| Query fingerprint             | Query hash / Query Store identity | Query ID                                             | Statement digest                    |
| Current waits                 | Request/task DMVs                 | Wait events                                          | Performance Schema                  |
| Cumulative waits              | Wait-statistics DMVs              | Extension or sampled analysis for comparable history | Wait summary tables                 |
| Detailed event capture        | Extended Events                   | Logging and extensions                               | Performance Schema and logs         |
| Blocking graph                | DMV correlation                   | `pg_blocking_pids()`                                 | Data lock waits                     |
| OS CPU attribution            | SQLOS and OS                      | OS process profiling                                 | OS thread profiling                 |
| Native historical aggregation | Query Store                       | pg_stat_statements cumulative summaries              | Digest cumulative summaries         |

# **9. Azure Monitor and cloud observability**

## **9.1 Azure database telemetry architecture**

\#chatgpt-mermaid-\_r_632\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_632\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_632\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_632\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_632\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_632\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_632\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_632\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_632\_ p{margin:0;}#chatgpt-mermaid-\_r_632\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_632\_ .label text,#chatgpt-mermaid-\_r_632\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .node rect,#chatgpt-mermaid-\_r_632\_ .node circle,#chatgpt-mermaid-\_r_632\_ .node ellipse,#chatgpt-mermaid-\_r_632\_ .node polygon,#chatgpt-mermaid-\_r_632\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .rough-node .label text,#chatgpt-mermaid-\_r_632\_ .node .label text,#chatgpt-mermaid-\_r_632\_ .image-shape .label,#chatgpt-mermaid-\_r_632\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_632\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .rough-node .label,#chatgpt-mermaid-\_r_632\_ .node .label,#chatgpt-mermaid-\_r_632\_ .image-shape .label,#chatgpt-mermaid-\_r_632\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_632\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_632\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_632\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_632\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_632\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_632\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_632\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_632\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_632\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_632\_ .icon-shape,#chatgpt-mermaid-\_r_632\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_632\_ .icon-shape p,#chatgpt-mermaid-\_r_632\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_632\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_632\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_632\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_632\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_632\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_632\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_632\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_632\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_632\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_632\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_632\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_632\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .node rect,#chatgpt-mermaid-\_r_632\_ .node circle,#chatgpt-mermaid-\_r_632\_ .node ellipse,#chatgpt-mermaid-\_r_632\_ .node polygon,#chatgpt-mermaid-\_r_632\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_632\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_632\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_632\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_632\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_632\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Azure SQL DatabaseAzure Monitor MetricsAzure SQL Managed InstanceAzure PostgreSQL FlexibleServerAzure MySQL Flexible ServerDiagnostic settingsLog Analytics workspaceStorage archiveEvent HubAzure Monitor alertsKQL investigationsAzure WorkbooksAction groups

Azure Monitor platform metrics and resource logs complement engine-native telemetry.

Available metric names, diagnostic categories and supported destinations vary by resource type and configuration.

## **9.2 Azure SQL Database resource monitoring**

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

These metrics describe consumption relative to applicable service limits.

A database may reach 100% log-write utilization while CPU remains below 50%.

## **9.3 Azure SQL Managed Instance**

Instance-level monitoring should correlate database workloads sharing the same compute and storage resources.

Key signals include instance CPU, storage usage, log and data I/O, workers, TempDB, database-level Query Store history and failover-group health.

## **9.4 Azure PostgreSQL and MySQL Flexible Server**

Important monitoring areas include:

| Resource          | Signals                            |
| ----------------- | ---------------------------------- |
| Compute           | CPU utilization and throttling     |
| Memory            | Memory consumption and pressure    |
| Storage           | Used capacity, IOPS and throughput |
| Connections       | Active and failed connections      |
| Replication       | Lag and replication health         |
| Burstable compute | Applicable CPU credit metrics      |
| Availability      | Platform events and server health  |

Use engine-native views to determine which workload is responsible for platform-level saturation.

## **9.5 Log Analytics and KQL**

For platform metrics routed into a workspace containing the `AzureMetrics` table:

```kusto
AzureMetrics
| where TimeGenerated > ago(6h)
| where MetricName == "cpu_percent"
| summarize
    AverageCPU = avg(Average),
    PeakCPU = max(Maximum)
    by ResourceId, bin(TimeGenerated, 5m)
| order by TimeGenerated asc
```

This assumes that the selected resource emits the specified metric name and that the metric is exported to Log Analytics.

## **9.6 Application latency investigation**

For workspace-based Application Insights telemetry:

```kusto
AppRequests
| where TimeGenerated > ago(1h)
| summarize
    Requests = sum(ItemCount),
    Failures = sumif(ItemCount, Success == false),
    P95 = percentilew(DurationMs, ItemCount, 95),
    P99 = percentilew(DurationMs, ItemCount, 99)
    by Name, bin(TimeGenerated, 5m)
| extend FailureRatio =
    todouble(Failures) / Requests
| order by TimeGenerated asc
```

`ItemCount` accounts for applicable sampling weights.

Weighted percentiles from sampled telemetry remain estimates and depend on the sampling mechanism.

## **9.7 Application-to-database correlation**

```kusto
let slowOperations =
    AppRequests
    | where TimeGenerated > ago(1h)
    | where DurationMs > 500
    | distinct OperationId;

AppDependencies
| where TimeGenerated > ago(1h)
| where OperationId in (slowOperations)
| summarize
    DependencyCalls = count(),
    AverageDurationMs = avg(DurationMs),
    MaximumDurationMs = max(DurationMs)
    by DependencyType, Target, Name
| order by MaximumDurationMs desc
```

This is an investigation over observed telemetry records, not a sampling-corrected population estimate.

Avoid displaying dependency data containing raw SQL parameters or sensitive financial information.

## **9.8 Telemetry retention and cost**

Suppose a platform produces:

| Signal   | Daily ingestion |
| -------- | --------------- |
| Metrics  | 20 GB           |
| Logs     | 150 GB          |
| Traces   | 80 GB           |
| Profiles | 10 GB           |
| Total    | 260 GB          |

Thirty days of raw logical ingestion:

\\[ 260\times30=7800\text{ GB} \\]

Approximately 7.8 TB before compression, indexing, replication and storage overhead.

A generic cost model:

\\[ Cost= Ingestion+ Retention+ QueryProcessing+ Export+ Infrastructure \\]

Do not treat hypothetical cost-per-GB figures as current Azure prices.

A suitable retention strategy may use short retention for detailed performance telemetry, longer retention for aggregated operational history and separately governed retention for required audit evidence.

# **10. Workload baselining and regression detection**

## **10.1 Baseline engineering**

A baseline describes expected workload behavior under comparable conditions.

It should be segmented by meaningful workload characteristics:

| Dimension         | Example                             |
| ----------------- | ----------------------------------- |
| Operation         | Payment posting                     |
| Time              | Business hours                      |
| Calendar          | Month-end settlement                |
| Database role     | Primary                             |
| Deployment        | Application release                 |
| Query identity    | Normalized fingerprint              |
| Execution plan    | Plan identity                       |
| Data distribution | Typical versus high-skew parameters |

Comparing midnight settlement workload with ordinary daytime workload can generate misleading alerts.

## **10.2 Query fingerprinting architecture**

\#chatgpt-mermaid-\_r_63k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_63k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_63k\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_63k\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_63k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_63k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_63k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_63k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_63k\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63k\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_63k\_ p{margin:0;}#chatgpt-mermaid-\_r_63k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_63k\_ .label text,#chatgpt-mermaid-\_r_63k\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ .node rect,#chatgpt-mermaid-\_r_63k\_ .node circle,#chatgpt-mermaid-\_r_63k\_ .node ellipse,#chatgpt-mermaid-\_r_63k\_ .node polygon,#chatgpt-mermaid-\_r_63k\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .rough-node .label text,#chatgpt-mermaid-\_r_63k\_ .node .label text,#chatgpt-mermaid-\_r_63k\_ .image-shape .label,#chatgpt-mermaid-\_r_63k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_63k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .rough-node .label,#chatgpt-mermaid-\_r_63k\_ .node .label,#chatgpt-mermaid-\_r_63k\_ .image-shape .label,#chatgpt-mermaid-\_r_63k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_63k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_63k\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63k\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63k\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_63k\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_63k\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_63k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_63k\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_63k\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_63k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_63k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_63k\_ .icon-shape,#chatgpt-mermaid-\_r_63k\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_63k\_ .icon-shape p,#chatgpt-mermaid-\_r_63k\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_63k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_63k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_63k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_63k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_63k\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_63k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_63k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_63k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_63k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_63k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_63k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_63k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_63k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_63k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_63k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .node rect,#chatgpt-mermaid-\_r_63k\_ .node circle,#chatgpt-mermaid-\_r_63k\_ .node ellipse,#chatgpt-mermaid-\_r_63k\_ .node polygon,#chatgpt-mermaid-\_r_63k\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_63k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_63k\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_63k\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_63k\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_63k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database statementSQL parser or native queryidentityNormalize applicable literalsCanonical representationFingerprintWorkload aggregationHistorical baselineRegression detection

Do not rely on a simplistic regular expression to safely normalize every SQL dialect.

String literals, comments, quoted identifiers, dollar-quoted strings, procedural SQL and vendor-specific syntax require careful handling.

Prefer engine-native identifiers or a tested dialect-aware parser.

## **10.3 Weighted workload impact**

A query with the largest latency regression is not necessarily the highest-priority query.

\\[ Impact= ExecutionRate\times AdditionalServiceDemand \\]

Example:

| Query | Executions/min | Additional duration | Added aggregate elapsed time/min |
| ----- | -------------- | ------------------- | -------------------------------- |
| A     | 10             | 5,000 ms            | 50 s                             |
| B     | 10,000         | 20 ms               | 200 s                            |
| C     | 1,000          | 100 ms              | 100 s                            |

Query B has the largest aggregate elapsed-time increase.

This is not necessarily additional CPU time. For CPU prioritization, use additional CPU demand rather than elapsed duration.

## **10.4 Plan regression classification**

| Regression class           | Evidence                                      |
| -------------------------- | --------------------------------------------- |
| Plan change                | New plan identity and degraded resource usage |
| Data growth                | Same plan, increasing processed rows          |
| Parameter sensitivity      | Different parameter distributions             |
| Resource contention        | Same plan, increased waits                    |
| Cache degradation          | Increased physical reads                      |
| Infrastructure degradation | Higher storage or network latency             |
| Application regression     | Increased query calls per business operation  |

Plan changes and performance regressions can occur independently.

## **10.5 Median and median absolute deviation**

For historical observations \\(x_1,\ldots,x_n\\):

\\[ m=median(x) \\]

\\[ MAD=median(|x_i-m|) \\]

A robust standardized score is:

\\[ z\_{\text{robust}}= 0.67448975\frac{x-m}{MAD} \\]

For baseline observations:

```plaintext
9, 10, 11, 10, 12
```

Median = 10.

MAD = 1.

A new observation of 30 produces:

\\[ z\_{\text{robust}}\approx13.49 \\]

This is a substantial deviation from the small illustrative baseline.

A zero MAD requires special handling rather than division by zero.

## **10.6 Seasonal anomaly detection**

Expected P99Observed P99

0408012016008:0009:0010:0011:0012:0013:0014:00

Synthetic expected and observed latency in milliseconds. The band is illustrative, not a fitted prediction interval.

Anomaly detection should supplement, not replace, SLO alerts.

A statistically unusual event may have no business impact. A consistently poor service may cease to appear anomalous while still violating its SLO.

## **10.7 Correlation versus causation**

Drag points

2468102468\\(X\\)\\(Y\\)

Linear correlation is positive (r = 0.98).

NegativeNear zeroPositive

Give feedback

A positive correlation between storage latency and payment latency suggests an investigation path.

It does not establish causality.

Both signals could be driven by a third factor, such as a sudden increase in write-heavy workload.

Use temporal ordering, query-level evidence, controlled experiments and mechanism-based reasoning to validate a causal hypothesis.

## **10.8 Capacity forecasting integration**

Lesson 39 implemented linear regression and time-to-exhaustion calculations.

Observability supplies the time series used by these models.

\#chatgpt-mermaid-\_r_64j\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_64j\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_64j\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_64j\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_64j\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_64j\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_64j\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_64j\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_64j\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_64j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64j\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64j\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_64j\_ p{margin:0;}#chatgpt-mermaid-\_r_64j\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_64j\_ .label text,#chatgpt-mermaid-\_r_64j\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ .node rect,#chatgpt-mermaid-\_r_64j\_ .node circle,#chatgpt-mermaid-\_r_64j\_ .node ellipse,#chatgpt-mermaid-\_r_64j\_ .node polygon,#chatgpt-mermaid-\_r_64j\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .rough-node .label text,#chatgpt-mermaid-\_r_64j\_ .node .label text,#chatgpt-mermaid-\_r_64j\_ .image-shape .label,#chatgpt-mermaid-\_r_64j\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_64j\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .rough-node .label,#chatgpt-mermaid-\_r_64j\_ .node .label,#chatgpt-mermaid-\_r_64j\_ .image-shape .label,#chatgpt-mermaid-\_r_64j\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_64j\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_64j\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64j\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64j\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_64j\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_64j\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_64j\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_64j\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_64j\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_64j\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_64j\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_64j\_ .icon-shape,#chatgpt-mermaid-\_r_64j\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_64j\_ .icon-shape p,#chatgpt-mermaid-\_r_64j\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_64j\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_64j\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_64j\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_64j\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_64j\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_64j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_64j\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_64j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_64j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64j\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_64j\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_64j\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_64j\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_64j\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_64j\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_64j\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .node rect,#chatgpt-mermaid-\_r_64j\_ .node circle,#chatgpt-mermaid-\_r_64j\_ .node ellipse,#chatgpt-mermaid-\_r_64j\_ .node polygon,#chatgpt-mermaid-\_r_64j\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_64j\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_64j\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_64j\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_64j\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_64j\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Storage usage telemetryValidate freshness andcompletenessHistorical baselineGrowth modelTime-to-exhaustionCapacity alertProvisioning decision

Forecast alerts should consider both remaining time and provisioning lead time.

\\[ ActionRequired= T\_{\text{exhaustion}} \leq T\_{\text{provisioning}}+ T\_{\text{validation}}+ T\_{\text{reserve}} \\]

The BankDBRE v0.8 implementation reuses the actual v0.7 forecasting functions.

# **11. SLI, SLO and alert engineering**

## **11.1 Service-level indicators**

A service-level indicator measures an aspect of delivered service.

For availability:

\\[ SLI\_{\text{availability}}= \frac{GoodEligibleOperations} {EligibleOperations} \\]

For latency:

\\[ SLI\_{\text{latency}}= \frac{OperationsWithinThreshold} {EligibleOperations} \\]

For banking, define eligibility and expected business outcomes carefully.

A correctly rejected payment due to insufficient funds can be a good service outcome even though no payment was posted.

## **11.2 Error budget**

Suppose the payment availability SLO is 99.99% over 30 days.

\\[ ErrorBudgetFraction=1-0.9999=0.0001 \\]

For 10 million eligible operations:

\\[ AllowedBad=10000000\times0.0001=1000 \\]

Allowed bad operations

# **1,000**

Observed bad operations

# **600**

60% consumed

**400 remaining**

Illustrative event-based error budget.

Financial correctness violations should not be treated as ordinary acceptable error-budget consumption.

Duplicate payments, acknowledged data loss and unbalanced ledger entries require separate correctness controls and incident policies.

## **11.3 Burn rate**

Burn rate describes how quickly a service consumes its allowed error fraction.

\\[ BurnRate= \frac{ObservedErrorFraction} {1-SLO} \\]

For a 99.9% SLO:

| Observed error rate | Burn rate |
| ------------------- | --------- |
| 0.01%               | 0.1×      |
| 0.1%                | 1×        |
| 0.6%                | 6×        |
| 1.44%               | 14.4×     |
| 10%                 | 100×      |

For a 30-day window, under constant eligible-operation volume:

\\[ ExhaustionTime\approx \frac{30\text{ days}}{BurnRate} \\]

For event-based SLOs with variable traffic, actual budget consumption also depends on request volume.

## **11.4 Interactive error-budget calculator**

### **SLO burn-rate calculator**

Availability objective

99%99.9%99.99%

Observed error rate**0.10%**

Error budget burn

# **10.00×**

Full budget exhaustion

# **3.00 days**

Assumes a full 30-day error budget and constant traffic and error rate.

## **11.5 Multi-window multi-burn-rate alerting**

A single alert window introduces a trade-off between rapid detection and noise.

Short windows respond quickly but are sensitive to transient spikes.

Long windows are more stable but can detect severe failures too slowly.

A multi-window policy requires both a short and long window to exceed the corresponding threshold.

| Burn rate | Long window | Short window | Suggested handling           |
| --------- | ----------- | ------------ | ---------------------------- |
| 14.4×     | 1 hour      | 5 minutes    | Critical page                |
| 6×        | 6 hours     | 30 minutes   | Page                         |
| 3×        | 24 hours    | 2 hours      | Operational ticket           |
| 1×        | 72 hours    | 6 hours      | Sustained degradation ticket |

These are established SRE-style starting points, not universal banking requirements.

## **11.6 Why two windows matter**

5-minute burn rate1-hour burn rateThreshold

0918273610:0010:0510:1010:1510:2010:2510:3010:35

In this illustrative sequence, both windows exceed 14.4× at 10:25 and 10:30.

The earlier short-lived spike does not independently trigger the paired condition.

## **11.7 Prometheus burn-rate alert**

For a 99.99% availability SLO:

```yaml
groups:
  - name: payment-slo
    rules:
      - alert: PaymentAvailabilityFastBurn

        expr: |
          (
            (
              sum by (service) (
                rate(
                  bank_payment_operations_total{
                    outcome="bad"
                  }[5m]
                )
              )
              /
              sum by (service) (
                rate(bank_payment_operations_total[5m])
              )
            ) > (14.4 * 0.0001)
          )
          and on(service)
          (
            (
              sum by (service) (
                rate(
                  bank_payment_operations_total{
                    outcome="bad"
                  }[1h]
                )
              )
              /
              sum by (service) (
                rate(bank_payment_operations_total[1h])
              )
            ) > (14.4 * 0.0001)
          )

        labels:
          severity: critical

        annotations:
          summary: Payment availability fast burn
```

This example assumes a consistent eligible-operation metric contract and initialized outcome counters.

Production rules should also address minimum traffic, missing data, label scope and telemetry completeness.

## **11.8 Missing telemetry detection**

A missing metric is not equivalent to a zero metric.

| State                         | Meaning                   |
| ----------------------------- | ------------------------- |
| Zero errors, valid traffic    | Observed healthy behavior |
| Zero traffic, valid telemetry | No eligible operations    |
| Missing telemetry             | Health unknown            |
| Stale telemetry               | Current health unknown    |
| Exporter unreachable          | Collection failure        |

Prometheus scrape failure:

```promql
up{job="postgresql"} == 0
```

Job-level absence:

```promql
absent_over_time(
  up{job="postgresql"}[5m]
)
```

The second expression detects absence of the matching job, not necessarily disappearance of every individual expected target.

For fleet-wide completeness, compare observed targets against an independent expected-target inventory.

## **11.9 Alert deduplication and correlation**

A database failure can generate many symptoms.

\#chatgpt-mermaid-\_r_65u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_65u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_65u\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_65u\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_65u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_65u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_65u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_65u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_65u\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65u\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_65u\_ p{margin:0;}#chatgpt-mermaid-\_r_65u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_65u\_ .label text,#chatgpt-mermaid-\_r_65u\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ .node rect,#chatgpt-mermaid-\_r_65u\_ .node circle,#chatgpt-mermaid-\_r_65u\_ .node ellipse,#chatgpt-mermaid-\_r_65u\_ .node polygon,#chatgpt-mermaid-\_r_65u\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .rough-node .label text,#chatgpt-mermaid-\_r_65u\_ .node .label text,#chatgpt-mermaid-\_r_65u\_ .image-shape .label,#chatgpt-mermaid-\_r_65u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_65u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .rough-node .label,#chatgpt-mermaid-\_r_65u\_ .node .label,#chatgpt-mermaid-\_r_65u\_ .image-shape .label,#chatgpt-mermaid-\_r_65u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_65u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_65u\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65u\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65u\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_65u\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_65u\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_65u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_65u\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_65u\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_65u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_65u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_65u\_ .icon-shape,#chatgpt-mermaid-\_r_65u\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_65u\_ .icon-shape p,#chatgpt-mermaid-\_r_65u\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_65u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_65u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_65u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_65u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_65u\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_65u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_65u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_65u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_65u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_65u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_65u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .node rect,#chatgpt-mermaid-\_r_65u\_ .node circle,#chatgpt-mermaid-\_r_65u\_ .node ellipse,#chatgpt-mermaid-\_r_65u\_ .node polygon,#chatgpt-mermaid-\_r_65u\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_65u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_65u\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_65u\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_65u\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_65u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Primary database failureConnection errorsPayment failuresReplica lagApplication timeoutsBackground job failuresCorrelated incident

The goal is to reduce redundant notifications while retaining all relevant evidence.

Alert correlation is not proof that every symptom has the same root cause.

## **11.10 Alert fatigue**

| Poor alert design                | Improved design                                   |
| -------------------------------- | ------------------------------------------------- |
| Page for every CPU spike         | Page for sustained actionable saturation          |
| Alert on every slow query        | Aggregate workload impact                         |
| Page for all replica lag         | Alert according to RPO and freshness requirements |
| Alert on every maintenance event | Alert on failed or unsafe maintenance             |
| Treat missing data as healthy    | Explicit unknown-health condition                 |
| Suppress all downstream alerts   | Selective, dependency-aware inhibition            |

An alert should have an owner, business impact, severity, diagnostic context and actionable runbook.

# **12. Build from scratch — BankDBRE v0.7 → v0.8**

## **12.1 Actual implementation result**

The actual BankDBRE v0.7 ZIP package was available. I extracted it, retained its twelve existing Python source and test files, added the observability module and sixteen new tests, and executed the complete regression suite.

**Download BankDBRE v0.8 — Complete Python project**

HA, backup, DR, replication, maintenance, capacity and observability engineering.

&#x20;All 75 automated tests passed

Individual files:

Observability module · Observability tests · Actual regression results

## **12.2 Project structure**

```plaintext
bankdbre_v08/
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
├── observability.py
├── test_observability.py
└── test-results.txt
```

The implementation uses the Python standard library and existing BankDBRE modules.

## **12.3 Implementation architecture**

\#chatgpt-mermaid-\_r_669\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_669\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_669\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_669\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_669\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_669\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_669\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_669\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_669\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_669\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_669\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_669\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_669\_ p{margin:0;}#chatgpt-mermaid-\_r_669\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_669\_ .label text,#chatgpt-mermaid-\_r_669\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ .node rect,#chatgpt-mermaid-\_r_669\_ .node circle,#chatgpt-mermaid-\_r_669\_ .node ellipse,#chatgpt-mermaid-\_r_669\_ .node polygon,#chatgpt-mermaid-\_r_669\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .rough-node .label text,#chatgpt-mermaid-\_r_669\_ .node .label text,#chatgpt-mermaid-\_r_669\_ .image-shape .label,#chatgpt-mermaid-\_r_669\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_669\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .rough-node .label,#chatgpt-mermaid-\_r_669\_ .node .label,#chatgpt-mermaid-\_r_669\_ .image-shape .label,#chatgpt-mermaid-\_r_669\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_669\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_669\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_669\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_669\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_669\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_669\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_669\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_669\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_669\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_669\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_669\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_669\_ .icon-shape,#chatgpt-mermaid-\_r_669\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_669\_ .icon-shape p,#chatgpt-mermaid-\_r_669\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_669\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_669\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_669\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_669\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_669\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_669\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_669\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_669\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_669\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_669\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_669\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_669\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_669\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_669\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_669\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_669\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_669\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .node rect,#chatgpt-mermaid-\_r_669\_ .node circle,#chatgpt-mermaid-\_r_669\_ .node ellipse,#chatgpt-mermaid-\_r_669\_ .node polygon,#chatgpt-mermaid-\_r_669\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_669\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_669\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_669\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_669\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_669\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Telemetry samplesCounter and freshnessvalidationHistogram bucketsQuantile estimationSLI window countsBurn-rate evaluationHistorical observationsRobust baselinev0.7 capacity forecastingv0.5 replication modelReplication metricsv0.6 maintenance policyStructured eventAllowlisted event projection

## **12.4 Counter rate with measurement epochs**

Actual implementation:

```python
from dataclasses import dataclass
from capacity import number


@dataclass(frozen=True)
class Point:
    time: float
    value: float
    epoch: str


def counter_rate(a, b):
    for p in (a, b):
        number(p.time)
        number(p.value)

    if b.time <= a.time:
        raise ValueError("time order")

    if a.epoch != b.epoch or b.value < a.value:
        return None

    return (
        (b.value - a.value)
        / (b.time - a.time)
    )
```

Example:

```python
a = Point(100, 1000, "epoch-1")
b = Point(110, 1500, "epoch-1")

print(counter_rate(a, b))
```

Calculated output:

```plaintext
50.0
```

If the measurement epoch changes, the result is `None`.

This deliberately conservative implementation does not reconstruct activity across resets or reproduce Prometheus extrapolation behavior.

## **12.5 Telemetry freshness**

```python
def fresh(point, now, max_age):
    number(now)
    number(max_age)
    number(point.time)
    number(point.value)

    return 0 <= now - point.time <= max_age
```

Examples:

| Collection time | Evaluation time | Maximum age | Result                   |
| --------------- | --------------- | ----------- | ------------------------ |
| 90              | 100             | 30          | Fresh                    |
| 50              | 100             | 30          | Stale                    |
| 101             | 100             | 30          | Invalid future timestamp |
| 70              | 100             | 30          | Fresh at boundary        |

The function assumes timestamps use the same clock domain and unit.

## **12.6 Histogram quantile implementation**

Actual implementation:

```python
from math import inf


def histogram_quantile(bounds, counts, q):
    number(q)

    if (
        not 0 < q <= 1
        or len(bounds) != len(counts)
        or not bounds
        or bounds[-1] != inf
    ):
        raise ValueError("histogram")

    prev = 0
    low = 0

    for i, (b, c) in enumerate(
        zip(bounds, counts)
    ):
        if i < len(bounds) - 1:
            number(b, True)

        if (
            b <= low
            or type(c) is not int
            or c < prev
        ):
            raise ValueError("bucket order")

        low = b
        prev = c

    if not counts[-1]:
        return None

    rank = q * counts[-1]
    low = 0
    prev = 0

    for b, c in zip(bounds, counts):
        if c >= rank:
            if b == inf:
                return None

            return (
                low
                + (b - low)
                * (rank - prev)
                / (c - prev)
            )

        low = b
        prev = c
```

Example:

```python
histogram_quantile(
    [0.1, 0.2, inf],
    [80, 100, 100],
    0.90
)
```

Expected result:

```plaintext
0.15 seconds
```

The test suite verified this result.

The function returns `None` if the requested quantile falls into the unbounded overflow bucket. It does not attempt to reproduce every Prometheus histogram edge-case convention.

## **12.7 SLO observation windows**

```python
@dataclass(frozen=True)
class Window:
    eligible: int
    bad: int
    complete: bool = True

    def burn(self, slo):
        number(slo, True)

        if (
            slo >= 1
            or type(self.eligible) is not int
            or type(self.bad) is not int
            or not 0 <= self.bad <= self.eligible
        ):
            raise ValueError("SLI")

        if not self.complete or not self.eligible:
            return None

        return (
            self.bad
            / self.eligible
            / (1 - slo)
        )
```

The `complete` field distinguishes a known observation window from an incomplete telemetry window.

A zero-traffic window produces an unknown burn rate rather than an artificial zero.

## **12.8 Multi-window alert evaluation**

```python
def alert_pair(short, long, slo, threshold):
    number(threshold, True)

    a = short.burn(slo)
    b = long.burn(slo)

    if a is None or b is None:
        return "UNKNOWN"

    return (
        "FIRING"
        if min(a, b) >= threshold
        else "OK"
    )
```

Example:

```python
short = Window(
    eligible=10000,
    bad=200
)

long = Window(
    eligible=10000,
    bad=200
)

alert_pair(
    short,
    long,
    slo=0.999,
    threshold=14.4
)
```

Both windows have a 2% error rate.

The burn rate is approximately 20×.

Result:

```plaintext
FIRING
```

## **12.9 Interactive alert evaluator**

### **Multi-window alert evaluation**

99.9% SLO · 14.4× burn threshold

5-minute error rate**2.00%**

Short-window telemetry complete

1-hour error rate**1.00%**

Long-window telemetry complete

Short burn rate

# **20.0×**

Long burn rate

# **10.0×**

# **OK**

Demonstrates the implemented paired-window decision logic. No actual alert is sent.

## **12.10 Robust anomaly score**

```python
from statistics import median


def robust_score(history, value):
    values = [
        number(x)
        for x in history
    ]

    number(value)

    if len(values) < 5:
        raise ValueError("baseline too short")

    center = median(values)

    mad = median(
        abs(x - center)
        for x in values
    )

    return (
        0.67448975
        * (value - center)
        / mad
        if mad
        else None
    )
```

The implementation is intentionally simple.

It does not include seasonality, adaptive thresholds, statistically calibrated anomaly probabilities or automated incident classification.

## **12.11 Capacity integration**

Actual reuse of Lesson 39's functions:

```python
from capacity import trend, exhaustion


def storage_forecast(history, limit):
    values = tuple(history)

    _, slope, _ = trend(values)

    return exhaustion(
        values[-1],
        limit,
        slope
    )
```

Example:

```python
storage_forecast(
    [100, 110, 120],
    150
)
```

Result:

```plaintext
3.0
```

The unit is the interval between equally spaced observations.

This integration test passed.

## **12.12 Replication observability integration**

Actual reuse of the v0.5 replication model:

```python
def replica_metrics(
    replica,
    source_position
):
    transport, flush, apply = replica.gaps(
        source_position
    )

    return dict(
        transport_transactions=transport,
        flush_transactions=flush,
        apply_transactions=apply
    )
```

Suppose the primary position is 3 and a replica has received and flushed transaction 1 but has not applied it.

```plaintext
Source position:   3
Received position: 1
Flushed position:  1
Applied position:  0
```

Source

1

2

3

Received

1

2

3

Flushed

1

2

3

Applied

1

2

3

Transport gap

# **2**

Flush gap

# **0**

Apply gap

# **1**

Positions represent transactions in the educational model, not bytes or real engine LSNs.

## **12.13 Maintenance integration**

Actual integration with the previous maintenance and capacity modules:

```python
from capacity import maintenance_at_load


def maintenance_gate(
    sample,
    job,
    policy,
    now,
    cpu,
    io
):
    if not all(
        fresh(
            p,
            now,
            policy.max_age_s
        )
        for p in (cpu, io)
    ):
        return ("stale telemetry",)

    return maintenance_at_load(
        sample,
        job,
        policy,
        cpu.value,
        io.value
    )
```

This extends the previous maintenance admission logic with explicit freshness checks for the additional CPU and I/O observations.

Fresh telemetry and sufficient budget

**Eligible**

Stale CPU or I/O telemetry

**Rejected**

Fresh telemetry but insufficient CPU budget

**Rejected**

The function evaluates admission only. It does not execute or cancel database maintenance.

## **12.14 Sensitive-data protection**

Actual allowlisted event projection:

```python
def safe_event(event):
    allowed = {
        "engine": {
            "sqlserver",
            "postgresql",
            "mysql"
        },
        "operation": {
            "payment",
            "balance",
            "backup",
            "maintenance"
        },
        "outcome": {
            "good",
            "bad",
            "unknown"
        }
    }

    return {
        k: v
        for k, v in event.items()
        if (
            k in allowed
            and isinstance(v, str)
            and v in allowed[k]
        )
    }
```

Example input:

```python
event = {
    "engine": "mysql",
    "operation": "payment",
    "outcome": "good",
    "account": "123456",
    "sql": "SELECT sensitive_data",
    "customer_name": "Example Customer"
}
```

Projected output:

```json
{
  "engine": "mysql",
  "operation": "payment",
  "outcome": "good"
}
```

This is a strict projection of bounded categorical fields.

It is not a general-purpose PII detector, SQL sanitizer or complete telemetry security system.

## **12.15 Actual regression test results**

Total tests

# **75**

Passed

# **75**

Failed

# **0**

High availability**8/8**

Backup and restore**8/8**

Disaster recovery**10/10**

Replication**10/10**

Production maintenance**10/10**

Capacity engineering**13/13**

Observability engineering**16/16**

Actual local test execution: 0.109 seconds.

New test coverage:

| Test                     | Verified behavior                     | Result |
| ------------------------ | ------------------------------------- | ------ |
| `test_rate`              | Counter delta rate                    | Pass   |
| `test_reset`             | Measurement epoch change              | Pass   |
| `test_decrease`          | Counter decrease handling             | Pass   |
| `test_order`             | Invalid timestamp ordering            | Pass   |
| `test_fresh`             | Fresh, stale and future observations  | Pass   |
| `test_histogram`         | Quantile interpolation                | Pass   |
| `test_overflow`          | Unbounded bucket handling             | Pass   |
| `test_invalid_histogram` | Invalid cumulative counts             | Pass   |
| `test_burn`              | SLO burn-rate calculation             | Pass   |
| `test_pair`              | Paired-window alert evaluation        | Pass   |
| `test_unknown`           | Missing or incomplete observations    | Pass   |
| `test_baseline`          | Robust anomaly score                  | Pass   |
| `test_forecast`          | Capacity model integration            | Pass   |
| `test_replica`           | Replication-stage metrics             | Pass   |
| `test_gate`              | Freshness-aware maintenance admission | Pass   |
| `test_redaction`         | Allowlisted event projection          | Pass   |

Actual execution output:

```plaintext
----------------------------------------------------------------------
Ran 75 tests in 0.109s

OK
```

The generated ZIP archive also passed its compressed-data integrity check.

## **12.16 Execute locally**

```bash
unzip bankdbre_v08.zip -d bankdbre_v08

cd bankdbre_v08

python3 -m unittest discover -v
```

Run only the new observability tests:

```bash
python3 -m unittest test_observability -v
```

## **12.17 Implementation status**

| Capability                                | Status          |
| ----------------------------------------- | --------------- |
| Actual v0.7 package reused                | Implemented     |
| Counter-rate calculation                  | Implemented     |
| Measurement epoch handling                | Implemented     |
| Freshness validation                      | Implemented     |
| Histogram quantile estimation             | Implemented     |
| SLO burn-rate calculation                 | Implemented     |
| Paired-window alert evaluation            | Implemented     |
| Robust anomaly score                      | Implemented     |
| Capacity forecasting integration          | Tested          |
| Replication metrics integration           | Tested          |
| Maintenance policy integration            | Tested          |
| Bounded event projection                  | Tested          |
| Live SQL Server exporter                  | Not implemented |
| Live PostgreSQL exporter                  | Not implemented |
| Live MySQL exporter                       | Not implemented |
| OTLP ingestion service                    | Not implemented |
| Persistent time-series storage            | Not implemented |
| Alert delivery and deduplication          | Not implemented |
| Automated query-plan regression detection | Not implemented |
| Distributed trace backend                 | Not implemented |

The new module operates on supplied observations and existing educational models.

Additional limitations include caller-supplied measurement epochs and completeness flags, no automatic window construction, no verification that short and long windows overlap correctly, no distributed clock reconciliation, and no persistent telemetry state.

The actual project is an observability decision library, not a complete observability platform.

# **13. Enterprise banking observability architecture**

## **13.1 End-to-end reference architecture**

\#chatgpt-mermaid-\_r_6d0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6d0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6d0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6d0\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6d0\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6d0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6d0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6d0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6d0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6d0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6d0\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6d0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6d0\_ p{margin:0;}#chatgpt-mermaid-\_r_6d0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6d0\_ .label text,#chatgpt-mermaid-\_r_6d0\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ .node rect,#chatgpt-mermaid-\_r_6d0\_ .node circle,#chatgpt-mermaid-\_r_6d0\_ .node ellipse,#chatgpt-mermaid-\_r_6d0\_ .node polygon,#chatgpt-mermaid-\_r_6d0\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .rough-node .label text,#chatgpt-mermaid-\_r_6d0\_ .node .label text,#chatgpt-mermaid-\_r_6d0\_ .image-shape .label,#chatgpt-mermaid-\_r_6d0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6d0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .rough-node .label,#chatgpt-mermaid-\_r_6d0\_ .node .label,#chatgpt-mermaid-\_r_6d0\_ .image-shape .label,#chatgpt-mermaid-\_r_6d0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6d0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6d0\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6d0\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6d0\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6d0\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6d0\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6d0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6d0\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6d0\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6d0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6d0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6d0\_ .icon-shape,#chatgpt-mermaid-\_r_6d0\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6d0\_ .icon-shape p,#chatgpt-mermaid-\_r_6d0\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6d0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6d0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6d0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6d0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6d0\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6d0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6d0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6d0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6d0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6d0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6d0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6d0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6d0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6d0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6d0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6d0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .node rect,#chatgpt-mermaid-\_r_6d0\_ .node circle,#chatgpt-mermaid-\_r_6d0\_ .node ellipse,#chatgpt-mermaid-\_r_6d0\_ .node polygon,#chatgpt-mermaid-\_r_6d0\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6d0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6d0\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6d0\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6d0\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6d0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile bankingAPI gatewayPayment networkBranch systemsPayment serviceLedger servicePrimary databaseLocal HA replicaRegional DR replicaBackup platformReporting platformApplication telemetryDatabase telemetryRecovery evidenceObservability platformSLO evaluationCapacity and maintenanceIncident investigationFinancial reconciliation

## **13.2 Unified banking dashboard**

**BankDBRE — Production overview**

Synthetic data

Payment throughput

# **6,800 TPS**

Safe capacity: 8,000 TPS

Payment P99

# **184 ms**

Objective: 150 ms

Availability SLI

# **99.982%**

Objective: 99.99%

5-minute burn rate

# **18.2×**

1-hour burn: 16.1×

**Database resource health**

CPU

61%

Memory

74%

Data I/O

55%

Log throughput

94%

Replica apply

88%

Connection pool

67%

**Recovery and correctness**

Last successful backup

12 min ago

Last verified restore

2 days ago

Replication apply backlog

4.8 GB

Storage threshold forecast

28 days

Ledger invariant violations

0

Unresolved commit outcomes

12

Illustrative dashboard design. These values are not collected from a deployed BankDBRE environment.

## **13.3 Scenario A — Payment latency degradation**

Observed synthetic telemetry:

| Signal                  | Baseline | Incident |
| ----------------------- | -------- | -------- |
| Payment P99             | 80 ms    | 850 ms   |
| CPU                     | 45%      | 48%      |
| Log flush latency       | 2 ms     | 3 ms     |
| Synchronous commit wait | 5 ms     | 400 ms   |
| Replica network RTT     | 2 ms     | 150 ms   |

Investigation:

\#chatgpt-mermaid-\_r_6eb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6eb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6eb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6eb\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6eb\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6eb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6eb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6eb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6eb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6eb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6eb\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6eb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6eb\_ p{margin:0;}#chatgpt-mermaid-\_r_6eb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6eb\_ .label text,#chatgpt-mermaid-\_r_6eb\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ .node rect,#chatgpt-mermaid-\_r_6eb\_ .node circle,#chatgpt-mermaid-\_r_6eb\_ .node ellipse,#chatgpt-mermaid-\_r_6eb\_ .node polygon,#chatgpt-mermaid-\_r_6eb\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .rough-node .label text,#chatgpt-mermaid-\_r_6eb\_ .node .label text,#chatgpt-mermaid-\_r_6eb\_ .image-shape .label,#chatgpt-mermaid-\_r_6eb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6eb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .rough-node .label,#chatgpt-mermaid-\_r_6eb\_ .node .label,#chatgpt-mermaid-\_r_6eb\_ .image-shape .label,#chatgpt-mermaid-\_r_6eb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6eb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6eb\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6eb\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6eb\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6eb\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6eb\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6eb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6eb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6eb\_ .icon-shape,#chatgpt-mermaid-\_r_6eb\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6eb\_ .icon-shape p,#chatgpt-mermaid-\_r_6eb\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6eb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6eb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6eb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6eb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6eb\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6eb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6eb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6eb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .node rect,#chatgpt-mermaid-\_r_6eb\_ .node circle,#chatgpt-mermaid-\_r_6eb\_ .node ellipse,#chatgpt-mermaid-\_r_6eb\_ .node polygon,#chatgpt-mermaid-\_r_6eb\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6eb\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6eb\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6eb\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6eb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment latency elevatedInspect distributed traceCommit span dominatesInspect database waitstatisticsSynchronous commit waitelevatedInspect replication pipelineNetwork RTT elevatedValidate network and remoteflush behavior

A CPU scale-up would probably not address the demonstrated symptom pattern.

The evidence suggests investigating the synchronous replication path.

## **13.4 Scenario B — Query-plan regression after deployment**

| Signal                  | Before deployment | After deployment |
| ----------------------- | ----------------- | ---------------- |
| Query executions/s      | 1,000             | 1,050            |
| CPU per execution       | 0.5 ms            | 5 ms             |
| Logical reads/execution | 20                | 2,000            |
| Plan identity           | A                 | B                |
| Payment P99             | 40 ms             | 300 ms           |

Additional CPU demand:

\\[ 1050\times0.005-1000\times0.0005 =4.75\text{ cores} \\]

The investigation should determine whether the plan changed because of application SQL changes, parameter distribution, statistics or optimizer behavior.

## **13.5 Scenario C — Replica lag and read correctness**

Suppose:

```plaintext
Primary committed position: 100,000
Replica durable position:    99,980
Replica applied position:    95,000
```

The durable gap is 20 transactions.

The apply gap relative to durable receipt is 4,980 transactions.

A read replica may be durable enough for a particular recovery policy while still being too stale for balance inquiries requiring read-your-writes consistency.

Use transaction progress tokens and role-aware routing where required.

## **13.6 Scenario D — Backup success but recovery failure**

A backup dashboard reports 100% successful backup jobs.

However, the last restore verification failed.

| Signal                      | Status        |
| --------------------------- | ------------- |
| Backup job completion       | Healthy       |
| Backup artifact checksum    | Healthy       |
| Recovery-chain completeness | Unknown       |
| Restore verification        | Failed        |
| Financial reconciliation    | Not performed |

The service cannot claim verified recoverability based solely on successful backup jobs.

Observability must expose restore validation, recovery duration, achieved recovery point and reconciliation results.

## **13.7 Scenario E — End-of-day maintenance overlap**

CPU utilization %Log throughput utilization %Replica apply utilization %

030609012022:0023:0000:0001:0002:0003:0004:00

A maintenance scheduler that observes only CPU may fail to recognize transaction-log or replication saturation.

The integrated BankDBRE policy should evaluate multiple resource budgets and telemetry freshness before admitting discretionary work.

## **13.8 Financial transaction correlation**

A safe correlation architecture distinguishes operational identifiers from sensitive business data.

```json
{
  "service": "bank-payment-api",
  "operation": "payment.post",
  "trace_id": "example-trace-id",
  "database_engine": "sqlserver",
  "outcome": "unknown",
  "duration_ms": 850,
  "error_category": "commit_timeout"
}
```

An authorized financial investigation may use a separately controlled mapping between an opaque correlation token and the actual payment record.

Do not attach customer names, account numbers, card numbers, authentication tokens or raw financial payloads to general observability telemetry.

## **13.9 Financial correctness signals**

| Metric                          | Expected condition                 |
| ------------------------------- | ---------------------------------- |
| Duplicate payment violations    | Zero                               |
| Unbalanced journal entries      | Zero                               |
| Missing acknowledged operations | Zero                               |
| Reconciliation mismatch         | Investigated and resolved          |
| Unknown commit outcomes         | Resolved within approved deadlines |
| Unauthorized ledger mutations   | Zero                               |

For the established simplified two-entry ledger model:

```sql
SELECT
    p.payment_id,
    COUNT(l.entry_id) AS entry_count,
    COALESCE(
        SUM(
            CAST(l.amount_units AS DECIMAL(38, 0))
        ),
        0
    ) AS net_amount

FROM payments AS p
LEFT JOIN ledger_entries AS l
    ON l.payment_id = p.payment_id

GROUP BY p.payment_id

HAVING COUNT(l.entry_id) <> 2
    OR COALESCE(
        SUM(
            CAST(l.amount_units AS DECIMAL(38, 0))
        ),
        0
    ) <> 0;
```

The left join ensures that payments without ledger entries can be detected.

This is still only a partial invariant check. Validate account correspondence, exact amounts, currency, idempotency, acknowledged-payment completeness and balance reconciliation separately.

# **14. Controlled engineering laboratories**

The Python implementation tests have been executed. The following database and infrastructure laboratories are reproducible experiment designs, not completed live-engine experiments.

## **Lab 01 — Counter resets**

Use the actual BankDBRE implementation:

```python
from observability import Point, counter_rate

samples = [
    Point(0, 1000, "A"),
    Point(10, 1500, "A"),
    Point(20, 100, "B"),
    Point(30, 600, "B")
]

for a, b in zip(samples, samples[1:]):
    print(counter_rate(a, b))
```

Expected:

```plaintext
50.0
None
50.0
```

The reset-handling behavior was verified by automated tests.

## **Lab 02 — Histogram aggregation**

Create two compatible cumulative histograms:

```python
from math import inf
from observability import histogram_quantile

bounds = [0.1, 0.2, inf]

instance_a = [80, 100, 100]
instance_b = [10, 20, 20]

combined = [
    a + b
    for a, b in zip(instance_a, instance_b)
]

print(
    histogram_quantile(
        bounds,
        combined,
        0.95
    )
)
```

Calculated expected result: 0.18 seconds.

The correct approach aggregates bucket counts before calculating the quantile.

## **Lab 03 — SQL Server wait statistics**

Capture a baseline snapshot of `sys.dm_os_wait_stats`.

Run a controlled workload for 60 seconds.

Capture a second snapshot and calculate deltas for wait count, total wait time, signal wait time and resource wait time.

Do not clear instance-wide wait statistics on a shared production server for this experiment.

## **Lab 04 — SQL Server blocking investigation**

In an isolated laboratory database with a populated `accounts` table:

Session A:

```sql
BEGIN TRANSACTION;

UPDATE dbo.accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session B:

```sql
SET LOCK_TIMEOUT 10000;

UPDATE dbo.accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session C:

```sql
SELECT
    session_id,
    blocking_session_id,
    wait_type,
    wait_resource
FROM sys.dm_exec_requests
WHERE blocking_session_id <> 0;
```

Expected: Session B waits for a conflicting lock until Session A releases it or the lock timeout expires.

Clean up Session A:

```sql
ROLLBACK;
```

Use only disposable financial fixtures.

## **Lab 05 — SQL Server Query Store regression**

Execute a representative query repeatedly with a baseline plan.

Introduce a controlled laboratory change affecting statistics, indexing or query parameters.

Collect Query Store plan IDs, execution counts, duration, CPU and logical I/O.

Compare the plans using execution-count-weighted statistics.

Restore the original configuration afterward.

## **Lab 06 — Extended Events**

Create the bounded slow-RPC session from Section 6.

Execute a representative slow RPC workload.

Inspect the generated `.xel` files using SQL Server tooling or:

```sql
SELECT
    object_name,
    CAST(event_data AS XML) AS event_xml
FROM sys.fn_xe_file_target_read_file(
    N'D:\XE\bank_slow_rpc*.xel',
    NULL,
    NULL,
    NULL
);
```

Stop and remove the laboratory session:

```sql
ALTER EVENT SESSION [bank_slow_rpc]
ON SERVER STATE = STOP;

DROP EVENT SESSION [bank_slow_rpc]
ON SERVER;
```

## **Lab 07 — PostgreSQL workload statistics**

Enable `pg_stat_statements` in a disposable PostgreSQL environment.

Run:

```bash
pgbench -c 16 -j 4 -T 120 -P 10 capacity_lab
```

Collect before-and-after statistics for execution count, total execution time, shared-block reads, temporary blocks and WAL generation.

Use the same `capacity_lab` fixture from Lesson 39 or initialize a new disposable pgbench database.

## **Lab 08 — PostgreSQL blocking**

Session A:

```sql
BEGIN;

UPDATE accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session B:

```sql
SET lock_timeout = '10s';

UPDATE accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session C:

```sql
SELECT
    pid,
    pg_blocking_pids(pid),
    wait_event_type,
    wait_event
FROM pg_stat_activity
WHERE wait_event_type = 'Lock';
```

Roll back Session A when the observation is complete.

## **Lab 09 — PostgreSQL execution-plan capture**

Enable `auto_explain` for one controlled session.

Run representative queries with different parameter distributions.

Compare:

- Estimated versus actual rows.
- Buffer accesses.
- Join choices.
- Sort and hash behavior.
- Temporary-file activity.

Do not enable full execution analysis for the entire production workload without evaluating overhead.

## **Lab 10 — PostgreSQL WAL and replica monitoring**

Using a disposable primary/standby cluster, generate controlled write traffic.

Measure sent, written, flushed and replayed LSN positions at consistent intervals.

Compare backlog growth with the Lesson 37 replication model.

Observe whether the replica catches up after foreground demand returns to baseline.

## **Lab 11 — MySQL digest monitoring**

Run the Lesson 39 sysbench workload against a disposable MySQL database.

Collect statement digest summaries before and after the run.

Calculate interval execution rates, elapsed time per statement, rows examined per execution and temporary disk-table generation.

Avoid resetting shared Performance Schema summary tables on a production instance.

## **Lab 12 — MySQL lock investigation**

Session A:

```sql
START TRANSACTION;

UPDATE accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session B:

```sql
SET SESSION innodb_lock_wait_timeout = 10;

UPDATE accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session C:

```sql
SELECT *
FROM performance_schema.data_lock_waits;
```

Clean up with rollback in Session A.

## **Lab 13 — OpenTelemetry tracing**

Instrument a disposable ASP.NET Core payment application.

Configure the laboratory collector from Section 4.

Generate requests containing database calls.

Verify trace propagation, parent-child relationships, span duration, error status and absence of prohibited attributes.

Compare instrumented and uninstrumented workload performance to estimate telemetry overhead.

## **Lab 14 — Prometheus rule validation**

After saving the proposed recording and alert rules:

```bash
promtool check rules rules/database-recording.yml

promtool check rules rules/database-alerts.yml

promtool check config prometheus.yml
```

Create rule-test fixtures for normal traffic, fast burn, counter resets, missing metrics and zero traffic.

Execute them using:

```bash
promtool test rules rule-tests.yml
```

The rule-test fixture itself remains a proposed laboratory deliverable; it is not included in the Python ZIP package.

## **Lab 15 — Telemetry pipeline failure**

In an isolated observability deployment, interrupt communication between a test exporter and its collector.

Observe exporter errors, queue growth, dropped telemetry and stale observations.

Verify that the independent monitoring path detects the telemetry failure.

Confirm that maintenance admission does not treat missing telemetry as healthy.

## **Lab 16 — Robust anomaly detection**

```python
from observability import robust_score

history = [
    18, 19, 20, 20,
    21, 22, 23
]

for value in [20, 25, 40, 100]:
    print(
        value,
        robust_score(history, value)
    )
```

Compare the anomaly score with a separately defined latency SLO.

An anomaly and an SLO violation are different conditions.

## **Lab 17 — Forecast integration**

```python
from observability import storage_forecast

history = [
    400, 430, 460,
    490, 520, 550
]

print(
    storage_forecast(
        history,
        limit=800
    )
)
```

Expected result: approximately 8.33 observation intervals.

## **Lab 18 — Sensitive telemetry protection**

Execute the actual event-projection test:

```bash
python3 -m unittest \
  test_observability.ObservabilityTests.test_redaction \
  -v
```

This test passed in the executed regression suite.

For a production implementation, additionally test nested payloads, exception messages, SQL parameters, URLs, trace baggage, headers and collector debug output.

## **Lab 19 — End-to-end banking investigation**

Build an isolated banking workload with payment posting, balance inquiry, reconciliation, backup and maintenance activity.

Introduce one controlled performance degradation at a time.

Collect business RED metrics, database USE metrics, query fingerprints, plans, waits, traces, replication progress and financial invariant checks.

Produce an incident evidence record containing the observed symptoms, causal hypothesis, validation experiment, corrective action and before-and-after measurements.

# **15. Production readiness, source investigation and architecture decisions**

## **15.1 PostgreSQL source-code investigation**

The following paths are useful starting points for investigating modern PostgreSQL instrumentation.

| Source path                                       | Responsibility               |
| ------------------------------------------------- | ---------------------------- |
| `src/backend/utils/activity/pgstat.c`             | Statistics infrastructure    |
| `src/backend/utils/activity/pgstat_shmem.c`       | Shared statistics structures |
| `src/backend/utils/activity/backend_status.c`     | Backend activity information |
| `src/backend/utils/activity/wait_event.c`         | Wait-event infrastructure    |
| `src/backend/executor/instrument.c`               | Execution instrumentation    |
| `src/backend/commands/explain.c`                  | Execution-plan reporting     |
| `contrib/pg_stat_statements/pg_stat_statements.c` | Statement statistics         |
| `contrib/auto_explain/auto_explain.c`             | Automatic plan capture       |
| `src/backend/storage/lmgr/lock.c`                 | Lock management              |
| `src/backend/access/transam/xlog.c`               | WAL infrastructure           |

Example source checkout:

```bash
git clone --depth 1 \
  --branch REL_18_STABLE \
  https://github.com/postgres/postgres.git

cd postgres
```

Investigate statistics and instrumentation call sites:

```bash
rg "pgstat_report_wait_start" src

rg "InstrStartNode" src

rg "pgss_store" contrib/pg_stat_statements
```

These are proposed source investigations. No PostgreSQL source checkout was executed in this lesson.

## **15.2 MySQL source-code investigation**

| Source area                                  | Responsibility                    |
| -------------------------------------------- | --------------------------------- |
| `storage/perfschema/`                        | Performance Schema implementation |
| `storage/perfschema/pfs.cc`                  | Instrumentation infrastructure    |
| `storage/perfschema/pfs_digest.cc`           | Statement digest aggregation      |
| `storage/perfschema/table_esms_by_digest.cc` | Statement digest summary table    |
| `storage/innobase/srv/srv0mon.cc`            | InnoDB monitoring counters        |
| `storage/innobase/buf/buf0buf.cc`            | Buffer-pool internals             |
| `storage/innobase/lock/lock0lock.cc`         | Lock management                   |
| `storage/innobase/log/log0write.cc`          | Redo write processing             |
| `sql/sql_digest.cc`                          | SQL digest processing             |

Source organization should be checked against the exact release tag.

## **15.3 SQL Server investigation approach**

SQL Server core engine source code is proprietary.

Use documented interfaces, execution plans, Extended Events, Query Store, DMVs, controlled workloads and applicable OS profiling tools.

Do not present inferred SQL Server implementation details as verified source-code findings.

## **15.4 Observability security architecture**

\#chatgpt-mermaid-\_r_6iv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6iv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6iv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6iv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6iv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6iv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6iv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6iv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6iv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6iv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6iv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6iv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6iv\_ p{margin:0;}#chatgpt-mermaid-\_r_6iv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6iv\_ .label text,#chatgpt-mermaid-\_r_6iv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ .node rect,#chatgpt-mermaid-\_r_6iv\_ .node circle,#chatgpt-mermaid-\_r_6iv\_ .node ellipse,#chatgpt-mermaid-\_r_6iv\_ .node polygon,#chatgpt-mermaid-\_r_6iv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .rough-node .label text,#chatgpt-mermaid-\_r_6iv\_ .node .label text,#chatgpt-mermaid-\_r_6iv\_ .image-shape .label,#chatgpt-mermaid-\_r_6iv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6iv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .rough-node .label,#chatgpt-mermaid-\_r_6iv\_ .node .label,#chatgpt-mermaid-\_r_6iv\_ .image-shape .label,#chatgpt-mermaid-\_r_6iv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6iv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6iv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6iv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6iv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_6iv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6iv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6iv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6iv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_6iv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6iv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6iv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6iv\_ .icon-shape,#chatgpt-mermaid-\_r_6iv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6iv\_ .icon-shape p,#chatgpt-mermaid-\_r_6iv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_6iv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6iv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6iv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6iv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6iv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6iv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6iv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6iv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6iv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6iv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_6iv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6iv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6iv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .node rect,#chatgpt-mermaid-\_r_6iv\_ .node circle,#chatgpt-mermaid-\_r_6iv\_ .node ellipse,#chatgpt-mermaid-\_r_6iv\_ .node polygon,#chatgpt-mermaid-\_r_6iv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6iv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6iv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6iv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6iv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6iv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application instrumentationSource-side allowlistAuthenticated encryptedtransportCollector validation andredactionAccess-controlled backendOperational dashboardsRestricted investigationsRetention and deletion policy

Defense in depth is essential.

Redaction at the collector is useful, but sensitive data should ideally never be emitted by the application in the first place.

## **15.5 Telemetry classification**

| Data category                   | Handling                                 |
| ------------------------------- | ---------------------------------------- |
| CPU and memory metrics          | Operational telemetry                    |
| Database role and environment   | Internal infrastructure metadata         |
| Query fingerprints              | Controlled operational metadata          |
| Raw SQL and execution plans     | Potentially sensitive                    |
| Customer identifiers            | Restricted personal data                 |
| Account and payment information | Restricted financial data                |
| Credentials and tokens          | Must not be emitted                      |
| Audit evidence                  | Separately governed retention and access |

Hashing a predictable account number does not necessarily anonymize it. Pseudonymized data may still be personal or sensitive data.

## **15.6 Production runbook — Database latency incident**

1. **Confirm business impact.** Check payment throughput, errors, latency and SLO burn.
2. **Verify telemetry health.** Confirm sample freshness, collection success and expected target coverage.
3. **Identify the affected layer.** Inspect application traces, connection pools and database execution spans.
4. **Correlate resource signals.** Investigate CPU, memory, storage, log and replication pressure.
5. **Investigate query behavior.** Compare fingerprints, plans, execution counts and resource demand.
6. **Inspect blocking and dependencies.** Identify root blockers, transaction age and external service delays.
7. **Apply approved mitigation.** Select a reversible action addressing the demonstrated bottleneck.
8. **Validate recovery.** Confirm sustained business SLO recovery, replication health and financial correctness.
9. **Preserve evidence.** Record relevant observations, timestamps, changes and unresolved uncertainties.

## **15.7 Production runbook — Missing telemetry**

| Step | Action                                                   |
| ---- | -------------------------------------------------------- |
| 1    | Determine whether data is absent, stale or zero          |
| 2    | Compare expected and observed targets                    |
| 3    | Check exporter and collector health                      |
| 4    | Inspect credentials, network and TLS                     |
| 5    | Inspect queue saturation and dropped data                |
| 6    | Validate backend ingestion and rule evaluation           |
| 7    | Mark affected reliability decisions as unknown           |
| 8    | Defer discretionary automation requiring valid telemetry |
| 9    | Restore collection and verify freshness                  |
| 10   | Investigate monitoring coverage during the gap           |

## **15.8 Production runbook — Query regression**

| Step | Action                                           |
| ---- | ------------------------------------------------ |
| 1    | Identify the affected query fingerprint          |
| 2    | Quantify business impact and execution frequency |
| 3    | Compare baseline and current resource demand     |
| 4    | Compare execution plans where available          |
| 5    | Inspect parameters, statistics and data growth   |
| 6    | Correlate waits and infrastructure behavior      |
| 7    | Reproduce in a controlled environment            |
| 8    | Apply approved query, index or plan mitigation   |
| 9    | Verify performance and correctness               |
| 10   | Add regression coverage                          |

## **15.9 ADR-DBRE-015 — Unified observability architecture**

| Field           | Decision                                                                               |
| --------------- | -------------------------------------------------------------------------------------- |
| Status          | Proposed                                                                               |
| Context         | Engine-specific monitoring is fragmented                                               |
| Decision        | Normalize telemetry into shared operational semantics while preserving native evidence |
| Signals         | Metrics, logs, traces and profiles                                                     |
| Instrumentation | OpenTelemetry and engine-native diagnostics                                            |
| Benefits        | Cross-layer correlation and reusable operational tooling                               |
| Trade-off       | Additional pipeline and schema-governance complexity                                   |

## **15.10 ADR-DBRE-016 — SLO-driven alerting**

| Field             | Decision                                                        |
| ----------------- | --------------------------------------------------------------- |
| Status            | Proposed                                                        |
| Context           | Static resource thresholds generate noisy alerts                |
| Decision          | Prioritize business SLO burn and actionable resource saturation |
| Alert strategy    | Multi-window multi-burn-rate evaluation                         |
| Correctness       | Independent critical financial invariant alerts                 |
| Missing telemetry | Explicit unknown state                                          |
| Trade-off         | Requires reliable business instrumentation                      |

## **15.11 ADR-DBRE-017 — Telemetry security and cardinality governance**

| Field                 | Decision                                                                |
| --------------------- | ----------------------------------------------------------------------- |
| Status                | Proposed                                                                |
| Context               | Unbounded or sensitive telemetry creates operational and security risks |
| Decision              | Enforce bounded metric labels and source-side data minimization         |
| Logs and traces       | Access-controlled contextual information                                |
| Financial correlation | Opaque tokens and restricted mappings                                   |
| Retention             | Risk-based and policy-governed                                          |
| Trade-off             | Some diagnostic detail requires authorized retrieval                    |

## **15.12 ADR-DBRE-018 — Telemetry-aware automation**

| Field            | Decision                                                         |
| ---------------- | ---------------------------------------------------------------- |
| Status           | Proposed                                                         |
| Context          | Automated maintenance decisions can rely on stale measurements   |
| Decision         | Require valid and fresh telemetry before discretionary admission |
| Integration      | Reuse capacity and maintenance policies                          |
| Unknown state    | Fail closed for discretionary operations                         |
| Emergency action | Separately authorized and audited                                |
| Implementation   | Freshness-aware gate in BankDBRE v0.8                            |

ADR identifiers continue the numbering used in Lesson 39. They are proposed records, not approved enterprise architecture decisions.

## **15.13 Engineering decision matrix**

| Requirement                     | Preferred approach                        |
| ------------------------------- | ----------------------------------------- |
| Fleet-wide service health       | Business RED metrics                      |
| Resource saturation             | USE methodology                           |
| Historical SQL Server plans     | Query Store                               |
| PostgreSQL query aggregation    | pg_stat_statements                        |
| MySQL query aggregation         | Performance Schema digests                |
| Detailed request correlation    | Distributed tracing                       |
| CPU function attribution        | Continuous profiling                      |
| Fleet-wide latency percentiles  | Compatible histograms                     |
| Rare slow-request investigation | Tail or targeted sampling                 |
| Critical reliability alerting   | SLO burn rates                            |
| Capacity exhaustion             | Validated forecasting                     |
| Missing telemetry               | Independent freshness and coverage checks |
| Financial correctness           | Domain invariants and reconciliation      |
| Sensitive telemetry             | Allowlisting and restricted access        |

## **15.14 Production readiness checklist**

**Observability production readiness**

0/25 verified

**Instrumentation**

Business RED metrics defined

Database USE metrics collected

Histogram boundaries aligned with SLOs

Counter reset semantics handled

Trace context propagated

**Database diagnostics**

SQL Server Query Store configured

PostgreSQL statement statistics configured

MySQL Performance Schema reviewed

Blocking and deadlock evidence available

Query baselines retained

**Telemetry infrastructure**

Collector health monitored

Cardinality budgets enforced

Sampling policy documented

Missing telemetry detected

Independent monitoring heartbeat established

**Reliability engineering**

SLI eligibility defined

Multi-window burn alerts configured

Replication stages monitored

Restore verification monitored

Capacity and maintenance signals integrated

**Security and operations**

Sensitive attributes prohibited

Retention policy approved

Alert ownership assigned

Incident runbooks validated

Financial correctness signals monitored

Operational readiness checklist, not a knowledge assessment.

# **16. Official references and engineering summary**

## **16.1 SQL Server references**

| Documentation                                                                                                                                                                 | Subject                |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------- |
| [Dynamic Management Views](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/system-dynamic-management-views?utm_source=chatgpt.com) | Engine telemetry       |
| [sys.dm_exec_requests](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-requests-transact-sql?utm_source=chatgpt.com)   | Active requests        |
| [sys.dm_os_wait_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?utm_source=chatgpt.com)   | Wait statistics        |
| [Query Store monitoring](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?utm_source=chatgpt.com)       | Query and plan history |
| [Extended Events](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/extended-events?utm_source=chatgpt.com)                                          | Event instrumentation  |
| [Deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?utm_source=chatgpt.com)                                               | Deadlock investigation |
| [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine?utm_source=chatgpt.com)                      | Audit telemetry        |

## **16.2 PostgreSQL references**

| Documentation                                                                                                        | Subject                    |
| -------------------------------------------------------------------------------------------------------------------- | -------------------------- |
| [Monitoring database activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)      | Statistics and wait events |
| [pg_stat_statements](https://www.postgresql.org/docs/18/pgstatstatements.html?utm_source=chatgpt.com)                | Query aggregation          |
| [auto_explain](https://www.postgresql.org/docs/18/auto-explain.html?utm_source=chatgpt.com)                          | Plan capture               |
| [Error reporting and logging](https://www.postgresql.org/docs/18/runtime-config-logging.html?utm_source=chatgpt.com) | Structured logs            |
| [Explicit locking](https://www.postgresql.org/docs/18/explicit-locking.html?utm_source=chatgpt.com)                  | Blocking and deadlocks     |
| [EXPLAIN](https://www.postgresql.org/docs/18/sql-explain.html?utm_source=chatgpt.com)                                | Execution analysis         |
| [PostgreSQL source](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                     | Instrumentation internals  |

## **16.3 MySQL references**

| Documentation                                                                                                                               | Subject                |
| ------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------- |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com)                                | Server instrumentation |
| [Statement summary tables](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-statement-summary-tables.html?utm_source=chatgpt.com) | Query digests          |
| [sys schema](https://dev.mysql.com/doc/refman/8.4/en/sys-schema.html?utm_source=chatgpt.com)                                                | Operational views      |
| [InnoDB metrics](https://dev.mysql.com/doc/refman/8.4/en/innodb-information-schema-metrics-table.html?utm_source=chatgpt.com)               | Internal counters      |
| [InnoDB deadlocks](https://dev.mysql.com/doc/refman/8.4/en/innodb-deadlocks.html?utm_source=chatgpt.com)                                    | Deadlock behavior      |
| [MySQL source](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                                | Engine internals       |

## **16.4 Observability platform references**

| Documentation                                                                                               | Subject                  |
| ----------------------------------------------------------------------------------------------------------- | ------------------------ |
| [OpenTelemetry documentation](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                        | Telemetry architecture   |
| [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/?utm_source=chatgpt.com)                | C# instrumentation       |
| [Collector configuration](https://opentelemetry.io/docs/collector/configuration/?utm_source=chatgpt.com)    | Telemetry pipelines      |
| [Semantic conventions](https://opentelemetry.io/docs/specs/semconv/?utm_source=chatgpt.com)                 | Telemetry semantics      |
| [Prometheus metric types](https://prometheus.io/docs/concepts/metric_types/?utm_source=chatgpt.com)         | Metric primitives        |
| [Histograms and summaries](https://prometheus.io/docs/practices/histograms/?utm_source=chatgpt.com)         | Distribution measurement |
| [PromQL functions](https://prometheus.io/docs/prometheus/latest/querying/functions/?utm_source=chatgpt.com) | Time-series calculations |
| [Alertmanager](https://prometheus.io/docs/alerting/latest/alertmanager/?utm_source=chatgpt.com)             | Alert management         |
| [Grafana documentation](https://grafana.com/docs/grafana/latest/?utm_source=chatgpt.com)                    | Visualization            |
| [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/?utm_source=chatgpt.com)              | Cloud observability      |
| [Kusto Query Language](https://learn.microsoft.com/en-us/kusto/query/?utm_source=chatgpt.com)               | Log analysis             |

## **16.5 Engineering books and research**

| Reference                                                                                                                | Subject                       |
| ------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| Site Reliability Engineering                                                                                             | Monitoring and reliability    |
| [The Site Reliability Workbook — Alerting on SLOs](https://sre.google/workbook/alerting-on-slos/?utm_source=chatgpt.com) | Multi-window burn-rate alerts |
| Systems Performance                                                                                                      | USE methodology and profiling |
| Distributed Systems Observability                                                                                        | Distributed telemetry         |
| Observability Engineering                                                                                                | Production observability      |
| [HdrHistogram](https://github.com/HdrHistogram/HdrHistogram?utm_source=chatgpt.com)                                      | Latency distributions         |
| [W3C Trace Context](https://www.w3.org/TR/trace-context/?utm_source=chatgpt.com)                                         | Distributed trace propagation |

## **16.6 Essential observability formulas**

| Concept                            | Formula                                      |
| ---------------------------------- | -------------------------------------------- |
| Counter rate                       | \\(\Delta C/\Delta t\\)                      |
| Error fraction                     | \\(Bad/Eligible\\)                           |
| Availability SLI                   | \\(Good/Eligible\\)                          |
| Error budget                       | \\(1-SLO\\)                                  |
| Allowed bad events                 | \\(N(1-SLO)\\)                               |
| Burn rate                          | \\(ErrorFraction/(1-SLO)\\)                  |
| Constant-rate exhaustion           | \\(Window/BurnRate\\)                        |
| Mean latency                       | \\(TotalDuration/Count\\)                    |
| Weighted mean                      | \\(\sum n_ix_i/\sum n_i\\)                   |
| Histogram quantile                 | \\(L+(U-L)(pN-C_L)/(C_U-C_L)\\)              |
| Metric cardinality upper bound     | \\(\prod_i LabelValues_i\\)                  |
| Samples/day                        | \\(Series\times86400/Interval\\)             |
| Expected sampled traces            | \\(Np\\)                                     |
| Rare-event observation probability | \\(1-(1-p)^k\\)                              |
| Telemetry age                      | \\(t\_{\text{now}}-t\_{\text{collection}}\\) |
| Robust anomaly score               | \\(0.67449(x-m)/MAD\\)                       |
| Query workload impact              | \\(Rate\times AdditionalDemand\\)            |
| Storage exhaustion                 | \\((Limit-Used)/Growth\\)                    |

## **16.7 Critical engineering conclusions**

| Concept           | What to retain                                         |
| ----------------- | ------------------------------------------------------ |
| Observability     | Explain behavior rather than merely display health     |
| Metrics           | Quantitative trends and alerting                       |
| Logs              | Contextual event evidence                              |
| Traces            | Cross-service execution paths                          |
| Profiles          | Resource attribution                                   |
| Counters          | Respect measurement lifetimes and resets               |
| Histograms        | Aggregate distributions before calculating percentiles |
| Cardinality       | Bound dimensions before ingestion                      |
| Sampling          | Preserve important evidence without uncontrolled cost  |
| SQL Server        | Combine DMVs, Query Store and Extended Events          |
| PostgreSQL        | Combine statistics views, extensions and OS telemetry  |
| MySQL             | Combine Performance Schema, sys and InnoDB metrics     |
| SLO alerts        | Prioritize sustained business impact                   |
| Missing telemetry | Unknown is not healthy                                 |
| Capacity          | Forecast using validated observations                  |
| Maintenance       | Require fresh telemetry and sufficient resource budget |
| Banking           | Separate performance from financial correctness        |
| Security          | Prevent sensitive data from entering telemetry         |

## **16.8 Verification and limitations**

| Area                                      | Verification status |
| ----------------------------------------- | ------------------- |
| Actual BankDBRE v0.7 package located      | Confirmed           |
| Inherited Python source and test files    | 12 retained         |
| New Python implementation files           | 2 created           |
| Inherited regression tests                | 59 passed           |
| New observability tests                   | 16 passed           |
| Total actual tests                        | **75 passed**       |
| Actual execution duration                 | 0.109 seconds       |
| ZIP integrity check                       | Passed              |
| Live SQL Server experiments               | Not executed        |
| Live PostgreSQL experiments               | Not executed        |
| Live MySQL experiments                    | Not executed        |
| OpenTelemetry deployment                  | Not executed        |
| Prometheus rule validation                | Not executed        |
| C# compilation                            | Not executed        |
| Azure Monitor deployment                  | Not executed        |
| Version-specific engine source inspection | Not executed        |
| Official documentation live revalidation  | Not performed       |

All dashboards, traces, banking workload examples and performance charts in this lesson use illustrative data.

The implemented Python module deliberately uses conservative counter-reset handling, classic histogram interpolation, caller-provided SLI windows, a simple median-based anomaly model and existing BankDBRE capacity and maintenance functions. These choices keep the implementation testable without requiring a deployed telemetry platform.

# **Learning progress**

Master curriculum coverage

# **40 / 104 lessons**

# **38.5%**

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

8/12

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

Phase 03 coverage: 66.7% · 64 lessons remaining. Curriculum coverage does not establish mastery or completion of every laboratory.

## **BankDBRE capstone evolution**

| Version  | Lesson | Capability               | Regression tests |
| -------- | ------ | ------------------------ | ---------------- |
| v0.1     | 33     | Reliability fundamentals | Baseline         |
| v0.2     | 34     | High availability        | 8                |
| v0.3     | 35     | Backup and restore       | 16               |
| v0.4     | 36     | Disaster recovery        | 26               |
| v0.5     | 37     | Replication              | 36               |
| v0.6     | 38     | Production maintenance   | 46               |
| v0.7     | 39     | Capacity planning        | 59               |
| **v0.8** | **40** | **Observability**        | **75 passed**    |
| v0.9     | 41     | Incident response        | Next             |
| v0.10    | 42     | Chaos engineering        | Pending          |
| v0.11    | 43     | Zero-downtime migration  | Pending          |
| v1.0     | 44     | Enterprise DBRE capstone | Pending          |

020406080v0.2v0.3v0.4v0.5v0.6v0.7v0.8

## **Remaining Phase 03 lessons**

| Lesson | Topic                            | Capstone |
| ------ | -------------------------------- | -------- |
| 41     | Database Incident Response       | v0.9     |
| 42     | Database Chaos Engineering       | v0.10    |
| 43     | Zero-Downtime Database Migration | v0.11    |
| 44     | Enterprise DBRE Capstone         | v1.0     |

# **Next lesson — Lesson 41**

## **Database Incident Response**

Lesson 41 will transform the observability signals established in this lesson into structured incident detection, diagnosis, mitigation, recovery and evidence-driven operational workflows.

| Area                | Upcoming coverage                               |
| ------------------- | ----------------------------------------------- |
| Incident management | Severity, impact, ownership and command         |
| Detection           | SLO alerts and incident correlation             |
| Diagnostics         | Query, wait, blocking and resource forensics    |
| Mitigation          | Backpressure, workload isolation and failover   |
| Recovery            | Restore, replication and correctness validation |
| Automation          | Guarded incident-response state machines        |
| Governance          | Timelines, postmortems and corrective actions   |
| Banking             | Payment incidents and unknown commit outcomes   |
| Capstone            | BankDBRE v0.8 → v0.9                            |

### **Reusable lesson prompt**

Start Lesson 41 — Database Incident Response. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB production incident response, incident management architecture, incident severity and classification, business impact assessment, incident command system, incident roles and responsibilities, on-call engineering, SLO-driven incident detection, alert correlation, incident deduplication, incident timelines, evidence collection, hypothesis-driven troubleshooting, database performance forensics, query plan regressions, parameter sensitivity, CPU saturation, worker exhaustion, memory pressure, memory grants, storage latency, transaction log exhaustion, WAL retention, undo growth, connection exhaustion, blocking chains, deadlocks, replication lag, split brain, failover incidents, backup failures, restore failures, data corruption, accidental data deletion, application retry storms, cascading failures, load shedding, backpressure, workload isolation, emergency scaling, controlled query cancellation, transaction rollback, plan forcing, mitigation versus remediation, incident state machines, guarded automation, approval workflows, idempotent remediation, fencing, rollback verification, financial transaction correctness, unknown commit outcomes, payment reconciliation, RPO and RTO measurement, incident communication, evidence preservation, blameless postmortems, root cause analysis, contributing factors, corrective action tracking, operational learning, production runbooks, enterprise banking scenarios, source-code investigation, controlled incident laboratories, architecture decision records and BankDBRE v0.8 to v0.9 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.

&#x20;Copy promptStart Lesson 41&#x20;
