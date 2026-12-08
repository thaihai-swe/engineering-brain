---
status: learning
tags: [databases, query-profiler, reliability-and-scalability]
updated: 2026-12
---

# **Lesson 17 — Advanced Database Observability, Workload Profiling & Production Performance Troubleshooting**

Phase 7 — Enterprise Database Reliability & Performance Engineering

In Lessons 01–16, we studied execution plans, optimizer internals, cardinality estimation, memory architecture, CPU scheduling, storage engines, indexing, query rewriting and transaction concurrency.

Lesson 17 brings these disciplines together.

Instead of receiving a single slow SQL statement to optimize, imagine that you are responsible for an enterprise banking platform experiencing the following production symptoms:

- Payment processing latency has increased from 40 ms to 2,500 ms.
- Transaction throughput has dropped from 5,000 TPS to 1,200 TPS.
- Database CPU utilization fluctuates between 30% and 95%.
- Application connection pools are exhausted.
- Customers intermittently receive transaction timeouts.
- Some queries that previously completed quickly now take several seconds.
- Infrastructure monitoring reports that all database servers are operational.

Where should you begin?

Should you add indexes, increase memory, restart the database, change MAXDOP, increase connection-pool capacity or force an older execution plan?

Without evidence, any of these actions could make the incident worse.

**Database observability is the discipline of collecting, interpreting and correlating evidence to explain why a database system behaves the way it does.**

A senior database performance engineer must be capable of investigating the complete system, not merely recognizing expensive execution-plan operators.

## **Lesson roadmap**

| Section | Topic                                         |
| ------- | --------------------------------------------- |
| 01      | Monitoring versus observability               |
| 02      | Metrics, logs, traces and events              |
| 03      | Workload characterization                     |
| 04      | SLI, SLO, SLA and error budgets               |
| 05      | Latency percentiles and histograms            |
| 06      | Cumulative counters and delta analysis        |
| 07      | Query fingerprints and workload ranking       |
| 08      | SQL Server Query Store                        |
| 09      | SQL Server DMVs                               |
| 10      | SQL Server Extended Events                    |
| 11      | PostgreSQL pg_stat_statements                 |
| 12      | PostgreSQL pg_stat_activity                   |
| 13      | PostgreSQL pg_stat_io                         |
| 14      | PostgreSQL auto_explain                       |
| 15      | MySQL Performance Schema                      |
| 16      | MySQL sys schema                              |
| 17      | MySQL optimizer trace                         |
| 18      | Cross-engine wait-event analysis              |
| 19      | CPU saturation and scheduling                 |
| 20      | Memory pressure and spills                    |
| 21      | Disk I/O and storage bottlenecks              |
| 22      | Transaction-log and commit latency            |
| 23      | Connection-pool exhaustion                    |
| 24      | Blocking chains and deadlocks                 |
| 25      | Plan regressions and parameter sensitivity    |
| 26      | OpenTelemetry and distributed tracing         |
| 27      | Correlation and root-cause analysis           |
| 28      | Workload benchmarking                         |
| 29      | pgbench                                       |
| 30      | HammerDB                                      |
| 31      | sysbench                                      |
| 32      | Enterprise banking incident case studies      |
| 33      | Before-and-after optimization                 |
| 34      | Production incident runbook                   |
| 35      | Practical laboratories                        |
| 36      | Production readiness and technical references |

Reference platforms:

| Engine       | Reference version |
| ------------ | ----------------- |
| SQL Server   | 2022 / 2025       |
| PostgreSQL   | 18                |
| MySQL InnoDB | 8.4 LTS           |

We will continue using the established six-table e-commerce database and the financial transaction scenarios from Lesson 16.

All constructed incident statistics, execution plans and benchmark results will be identified as illustrative rather than measured production results.

There is no knowledge assessment.

# **1. Monitoring versus observability**

## **1.1 Monitoring**

Monitoring answers predefined operational questions.

For example:

| Metric                 | Alert condition            |
| ---------------------- | -------------------------- |
| CPU utilization        | Above 85% for five minutes |
| Database storage       | Less than 15% free         |
| Transaction latency    | p99 above 500 ms           |
| Connection utilization | Above 90%                  |
| Replication lag        | Above 30 seconds           |
| Failed transactions    | Above 1%                   |

These are example thresholds, not universal production recommendations.

Monitoring tells you that something measurable has changed.

## **1.2 Observability**

Observability helps explain unexpected behavior using the evidence emitted by a system.

Suppose monitoring detects that database CPU has increased.

An observability investigation might reveal:

```
CPU utilization increased
    ↓
One query family consumes 68% of database CPU
    ↓
Its execution plan changed after statistics maintenance
    ↓
Estimated cardinality fell from 150,000 to 300
    ↓
Optimizer selected Nested Loops instead of Hash Join
    ↓
150,000 repeated noncovering index lookups
    ↓
CPU and logical reads increased
    ↓
Application requests took longer
    ↓
Connection pool became exhausted
```

The original alert detected CPU utilization.

The investigation established a plausible causal mechanism.

## **1.3 Monitoring versus observability comparison**

| Dimension              | Monitoring         | Observability                           |
| ---------------------- | ------------------ | --------------------------------------- |
| Primary question       | What is wrong?     | Why is it wrong?                        |
| Typical starting point | Known thresholds   | Unexpected behavior                     |
| Information            | Predefined metrics | Metrics, logs, traces, plans and events |
| Query detail           | Often aggregated   | Potentially statement/operator-level    |
| Historical analysis    | Dashboards         | Workload and incident reconstruction    |
| Main outcome           | Detection          | Explanation and diagnosis               |

You need both.

A monitoring system without diagnostic evidence can produce thousands of alerts while offering little help with root-cause analysis.

## **1.4 The evidence hierarchy**

Different evidence sources answer different questions.

1

**Business symptoms**Which customers and operations are affected?

2

**Service-level measurements**How much have latency, throughput and errors changed?

3

**Workload attribution**Which query families account for the resource demand?

4

**Runtime evidence**Are requests running, waiting, blocked or retrying?

5

**Execution-plan evidence**Which operators and cardinality decisions explain the work?

6

**Controlled validation**Does addressing the suspected cause improve the workload?

An execution plan alone cannot tell you whether a query's production latency was caused by blocking.

A wait statistic alone cannot tell you which SQL rewrite is appropriate.

A CPU graph alone cannot tell you whether resource utilization is productive or wasteful.

The complete investigation connects these layers.

# **2. Metrics, logs, traces and events**

## **2.1 Four types of telemetry**

| Signal  | Example                               | Diagnostic purpose                     |
| ------- | ------------------------------------- | -------------------------------------- |
| Metrics | CPU 85%, TPS 2,000                    | Trends, rates and saturation           |
| Logs    | Serialization failure SQLSTATE 40001  | Specific errors and contextual records |
| Traces  | Payment request spans across services | End-to-end latency attribution         |
| Events  | Deadlock graph, spill warning         | Discrete engine behavior               |

Execution plans provide another important category of structured diagnostic evidence.

## **2.2 Observability pipeline**

\#chatgpt-mermaid-\_r_8ee\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8ee\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ee\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8ee\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8ee\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8ee\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8ee\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8ee\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8ee\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8ee\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ee\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ee\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8ee\_ p{margin:0;}#chatgpt-mermaid-\_r_8ee\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8ee\_ .label text,#chatgpt-mermaid-\_r_8ee\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ .node rect,#chatgpt-mermaid-\_r_8ee\_ .node circle,#chatgpt-mermaid-\_r_8ee\_ .node ellipse,#chatgpt-mermaid-\_r_8ee\_ .node polygon,#chatgpt-mermaid-\_r_8ee\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .rough-node .label text,#chatgpt-mermaid-\_r_8ee\_ .node .label text,#chatgpt-mermaid-\_r_8ee\_ .image-shape .label,#chatgpt-mermaid-\_r_8ee\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8ee\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .rough-node .label,#chatgpt-mermaid-\_r_8ee\_ .node .label,#chatgpt-mermaid-\_r_8ee\_ .image-shape .label,#chatgpt-mermaid-\_r_8ee\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8ee\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8ee\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ee\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ee\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8ee\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ee\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ee\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ee\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8ee\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8ee\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8ee\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8ee\_ .icon-shape,#chatgpt-mermaid-\_r_8ee\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8ee\_ .icon-shape p,#chatgpt-mermaid-\_r_8ee\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8ee\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8ee\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8ee\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8ee\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8ee\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8ee\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ee\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8ee\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8ee\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ee\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8ee\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8ee\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8ee\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .node rect,#chatgpt-mermaid-\_r_8ee\_ .node circle,#chatgpt-mermaid-\_r_8ee\_ .node ellipse,#chatgpt-mermaid-\_r_8ee\_ .node polygon,#chatgpt-mermaid-\_r_8ee\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8ee\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8ee\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8ee\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8ee\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8ee\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application servicesMetrics and tracesDatabase engineDMVs and statistics viewsLogs and diagnostic eventsExecution plansOperating system andstorageInfrastructure metricsTelemetry collectionTime-aligned storageDashboards and alertingIncident investigation

For enterprise environments, telemetry also needs:

- Consistent timestamps.
- Database instance and service identities.
- Environment and deployment identifiers.
- Retention policies.
- Access controls.
- Sensitive-data redaction.
- Sampling and collection-overhead controls.

## **2.3 Counters, gauges and histograms**

| Metric type  | Meaning                                             | Database example           |
| ------------ | --------------------------------------------------- | -------------------------- |
| Counter      | Accumulated events, normally increasing until reset | Completed transactions     |
| Gauge        | Current measured value                              | Active connections         |
| Histogram    | Observations grouped into value ranges              | Query latency distribution |
| Derived rate | Change in a counter over time                       | Transactions per second    |

Do not calculate these metric types in the same way.

For a cumulative counter, compute changes over an interval.

For a gauge, inspect current values, averages and maximums.

For a histogram, preserve its distribution rather than reducing everything to an arithmetic average.

## **2.4 Cross-engine telemetry architecture**

| Diagnostic layer          | SQL Server                 | PostgreSQL                                     | MySQL                                                |
| ------------------------- | -------------------------- | ---------------------------------------------- | ---------------------------------------------------- |
| Historical query workload | Query Store                | pg_stat_statements with external snapshots     | Performance Schema summaries with external snapshots |
| Active requests           | sys.dm_exec_requests       | pg_stat_activity                               | Performance Schema threads/current events            |
| Wait analysis             | Wait-stat DMVs             | Wait events and relevant extensions/monitoring | Performance Schema wait events                       |
| Storage activity          | File I/O DMVs              | pg_stat_io                                     | File I/O summaries                                   |
| Lock diagnostics          | sys.dm_tran_locks          | pg_locks                                       | data_locks                                           |
| Deadlocks                 | Extended Events            | Server logs                                    | InnoDB status and logs                               |
| Execution plans           | SHOWPLAN XML, actual plans | EXPLAIN ANALYZE                                | EXPLAIN ANALYZE                                      |
| Plan-selection reasoning  | Optimizer diagnostics      | Planner evidence and diagnostic settings       | optimizer_trace                                      |

These mechanisms are not interchangeable. In particular, pg_stat_statements and MySQL digest summaries are not direct equivalents of the historical multi-plan repository provided by SQL Server Query Store.

# **3. Workload characterization**

Before tuning a database, understand the workload it is expected to support.

## **3.1 OLTP versus OLAP**

| Characteristic       | OLTP                                   | OLAP                                        |
| -------------------- | -------------------------------------- | ------------------------------------------- |
| Primary purpose      | Transaction processing                 | Analytical processing                       |
| Typical access       | Small, selective queries               | Large scans and aggregations                |
| Transaction duration | Milliseconds to seconds                | Seconds to minutes or longer                |
| Concurrency          | Often high                             | Variable                                    |
| Main resources       | CPU, locks, log flushes, random I/O    | CPU, memory, scan throughput, temporary I/O |
| Example              | Debit a bank account                   | Calculate monthly revenue                   |
| Important SLI        | Transaction latency and successful TPS | Query duration and freshness                |

A mixed workload may exhibit both resource profiles.

For example, an end-of-month financial report scanning 150 million ledger entries may compete with latency-sensitive payments for CPU, storage bandwidth and memory.

## **3.2 Workload resource demand**

Suppose four query families execute against the same database.

| Query family     | Executions/sec | CPU/execution | CPU demand/sec |
| ---------------- | -------------- | ------------- | -------------- |
| Account lookup   | 5,000          | 0.2 ms        | 1,000 ms       |
| Payment posting  | 1,000          | 3 ms          | 3,000 ms       |
| Reconciliation   | 20             | 100 ms        | 2,000 ms       |
| Financial report | 2              | 2,000 ms      | 4,000 ms       |

Total CPU demand:

\\[ 1000+3000+2000+4000=10000 \\]

That represents approximately ten fully utilized CPU cores, assuming the measurements cover all relevant CPU work.

0 ms1K ms2K ms3K ms4K msAccount lookupPayment postingReconciliationFinancial report

The financial report executes only twice per second, but consumes 40% of the modeled CPU demand.

The account lookup executes 5,000 times per second, but consumes only 10%.

**Frequency alone does not determine optimization priority.**

## **3.3 Workload demand calculator**

### **Query-family CPU demand model**

Executions per second

**1,000**

Average CPU per execution

**3.0 ms**

Available CPU cores

**16**

CPU-core equivalents

# **3.00**

Modeled CPU utilization

# **18.8%**

Excludes other workload families, engine background tasks and hardware scheduling effects. Demand above capacity indicates that the offered workload cannot be sustained under these assumptions.

## **3.4 Workload dimensions to collect**

For each important query family, establish:

| Dimension                  | Why it matters                                 |
| -------------------------- | ---------------------------------------------- |
| Execution frequency        | Determines cumulative resource demand          |
| Average and maximum CPU    | Identifies computational cost                  |
| Latency distribution       | Detects intermittent slow executions           |
| Logical reads              | Estimates buffer-access work                   |
| Physical reads             | Indicates storage interaction                  |
| Rows examined and returned | Detects access amplification                   |
| Transaction duration       | Determines protection and connection occupancy |
| Parameter distribution     | Reveals skew and parameter sensitivity         |
| Error and retry rate       | Detects hidden unsuccessful work               |
| Plan history               | Identifies changes in physical strategy        |
| Application ownership      | Identifies affected business services          |

# **4. SLI, SLO, SLA and error budgets**

These concepts connect database performance to business reliability.

## **4.1 Definitions**

| Concept      | Full name                       | Meaning                                                   |
| ------------ | ------------------------------- | --------------------------------------------------------- |
| SLI          | Service Level Indicator         | Measured service behavior                                 |
| SLO          | Service Level Objective         | Target for that measured behavior                         |
| SLA          | Service Level Agreement         | Formal service commitment, potentially including remedies |
| Error budget | Permitted unsuccessful behavior | Difference between the objective and perfect reliability  |

Example banking payment service:

```
SLI:
Percentage of eligible payment requests
completed successfully within 200 ms.

SLO:
At least 99.9% over a rolling 30-day period.

SLA:
A contractual commitment defined separately
with the relevant customers.
```

A service SLO is not necessarily identical to its contractual SLA.

## **4.2 Request-based error budget**

Suppose the service processes 10 million eligible requests during a 30-day period.

SLO:

\\[ 99.9\\% \\]

Permitted bad-event fraction:

\\[ 1-0.999=0.001 \\]

Permitted bad requests:

\\[ 10000000\times0.001=10000 \\]

If 6,000 bad requests have already occurred:

```
Error budget consumed: 60%
Remaining error budget: 4,000 requests
```

## **4.3 Interactive error-budget calculator**

### **Service reliability and error budget**

SLO target

99%99.9%99.99%99.999%

Total eligible requests

Observed bad requests

Permitted bad requests

# **10,000**

Remaining budget

# **4,000**

Observed good-event rate

# **99.9400%**

Budget consumed

# **60.0%**

Request-based model. Good and bad events must be defined consistently, and the bad-event count should not exceed total eligible requests.

## **4.4 Time-based availability budget**

For a 30-day measurement window:

| Availability objective | Permitted unavailable time |
| ---------------------- | -------------------------- |
| 99%                    | 7 hours 12 minutes         |
| 99.9%                  | 43 minutes 12 seconds      |
| 99.95%                 | 21 minutes 36 seconds      |
| 99.99%                 | 4 minutes 19.2 seconds     |
| 99.999%                | 25.92 seconds              |

This assumes a time-based availability definition over exactly 30 days.

It is not interchangeable with a request-based latency or success SLO.

## **4.5 Error-budget burn rate**

Suppose your SLO allows 0.1% bad requests, but the current incident produces 2% bad requests.

\\[ \text{Burn rate} = \frac{2\\%}{0.1\\%} =20 \\]

The service is consuming its error budget at 20 times the permitted long-run rate.

This is often more meaningful than alerting on individual database utilization thresholds.

A database can reach 90% CPU while still meeting its service objectives. Conversely, one blocked payment workflow can violate an SLO while database-wide CPU remains at 10%.

# **5. Latency percentiles and histograms**

## **5.1 Why average latency is insufficient**

Suppose 100 payment requests have the following duration distribution:

| Number of requests | Duration |
| ------------------ | -------- |
| 90                 | 10 ms    |
| 5                  | 50 ms    |
| 4                  | 500 ms   |
| 1                  | 5,000 ms |

Average latency:

\\[ \frac{90(10)+5(50)+4(500)+5000}{100} =81.5\text{ ms} \\]

An average of 81.5 ms may appear acceptable.

But five customers waited 500 ms or longer, and one waited five seconds.

## **5.2 Percentile calculation**

Using the nearest-rank definition:

\\[ r=\lceil pN\rceil \\]

Where \\(p\\) is the percentile expressed as a fraction, and \\(N\\) is the number of observations.

For the example:

| Statistic | Latency  |
| --------- | -------- |
| p50       | 10 ms    |
| p90       | 10 ms    |
| p95       | 50 ms    |
| p99       | 500 ms   |
| Maximum   | 5,000 ms |

Different monitoring systems may use different interpolation or histogram-estimation methods.

Always understand how the metric was computed.

### **Illustrative payment latency distribution**

p50

# **10 ms**

p95

# **50 ms**

p99

# **500 ms**

Average: 81.5 ms. Maximum: 5,000 ms. Averages conceal the shape of the slow tail.

## **5.3 Interactive tail-latency model**

### **How a small slow population affects latency**

Fast requests

**95%**

Fast-request latency

**20 ms**

Slow-request latency

**2000 ms**

95% fast

5% slow

Mean latency

# **119.0 ms**

p50

# **20 ms**

p95

# **20 ms**

p99

# **2000 ms**

Model uses 100 requests split into two latency populations and the nearest-rank percentile definition.

## **5.4 Never average percentiles across instances**

Suppose:

```
Database A:
    100,000 requests
    p99 = 50 ms

Database B:
    100 requests
    p99 = 2,000 ms
```

This is invalid:

\\[ \text{Global p99}=(50+2000)/2 \\]

Even a request-count-weighted average of the two p99 values does not generally produce the global p99.

You need the combined observations or compatible mergeable histogram distributions.

The same principle applies when combining hourly p95 values into a daily p95.

## **5.5 Coordinated omission**

A load generator sends one request, waits for its response, then sends another.

If a request takes five seconds because the database is overloaded, that client stops generating additional requests during the five-second period.

The benchmark may underrepresent the latency experienced by a real workload whose requests continue arriving independently.

This is called coordinated omission.

For realistic performance testing, compare closed-loop concurrency tests with applicable rate-controlled arrival tests.

Include queued and delayed requests in end-to-end measurements.

# **6. Cumulative counters and delta-based analysis**

This is one of the most important techniques in production troubleshooting.

Many database diagnostic views expose accumulated statistics since startup, plan compilation, statistics reset or another lifecycle boundary.

Reading cumulative totals without considering their measurement period can produce completely incorrect conclusions.

## **6.1 Why cumulative statistics can be misleading**

Suppose SQL Server reports:

| Wait type      | Accumulated wait |
| -------------- | ---------------- |
| PAGEIOLATCH_SH | 8,000,000 ms     |
| WRITELOG       | 3,000,000 ms     |
| LCK_M_X        | 500,000 ms       |

You might conclude that data-file I/O is the dominant current problem.

However, suppose the server has been online for 60 days, and today's incident began five minutes ago.

The cumulative values mainly describe historical activity.

You need to measure the change during the incident.

## **6.2 Delta calculation**

Capture two snapshots.

| Counter        | 10:00:00  | 10:01:00  | Delta     |
| -------------- | --------- | --------- | --------- |
| PAGEIOLATCH_SH | 8,000,000 | 8,006,000 | 6,000 ms  |
| WRITELOG       | 3,000,000 | 3,003,000 | 3,000 ms  |
| LCK_M_X        | 500,000   | 560,000   | 60,000 ms |

Current interval:

0 ms15K ms30K ms45K ms60K msPAGEIOLATCH_SHWRITELOGLCK_M_X

Now the dominant problem is lock contention, not data-file I/O.

## **6.3 Fundamental formulas**

For counter \\(C\\):

\\[ \Delta C=C\_{t_2}-C\_{t_1} \\]

Rate:

\\[ \text{Rate}=\frac{\Delta C}{t_2-t_1} \\]

Average latency:

\\[ \text{Average latency} = \frac{\Delta \text{total duration}} {\Delta \text{operation count}} \\]

Average concurrency associated with accumulated wait:

\\[ \text{Average waiting workers} = \frac{\Delta \text{wait milliseconds}} {\text{interval milliseconds}} \\]

If a wait category accumulates 600,000 ms during a 60-second interval:

\\[ 600000/60000=10 \\]

That represents approximately ten concurrently waiting workers on average, under an appropriately aligned measurement model.

Accumulated wait time can exceed wall-clock time because multiple workers can wait simultaneously.

## **6.4 SQL Server wait-stat delta laboratory**

In one session:

```
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms

INTO #wait_before

FROM sys.dm_os_wait_stats;
```

Allow the workload to run for one minute:

```
WAITFOR DELAY '00:01:00';
```

Capture and compare:

```
SELECT
    a.wait_type,

    a.waiting_tasks_count
        - b.waiting_tasks_count
        AS delta_wait_count,

    a.wait_time_ms
        - b.wait_time_ms
        AS delta_wait_ms,

    a.signal_wait_time_ms
        - b.signal_wait_time_ms
        AS delta_signal_ms,

    (
        a.wait_time_ms
        - b.wait_time_ms
    )
    -
    (
        a.signal_wait_time_ms
        - b.signal_wait_time_ms
    )
        AS delta_resource_ms,

    1.0 *
    (
        a.wait_time_ms
        - b.wait_time_ms
    )
    /
    NULLIF
    (
        a.waiting_tasks_count
        - b.waiting_tasks_count,
        0
    )
        AS average_wait_ms

FROM sys.dm_os_wait_stats a

JOIN #wait_before b
    ON a.wait_type = b.wait_type

WHERE a.wait_time_ms >= b.wait_time_ms

  AND a.waiting_tasks_count
      >= b.waiting_tasks_count

ORDER BY delta_wait_ms DESC;
```

Cleanup:

```
DROP TABLE #wait_before;
```

The DMV exposes accumulated wait counts and durations, including signal-wait time.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



For a real monitoring collector, capture the actual sample timestamps and server startup identity rather than assuming the interval was exactly 60 seconds.

Categorize idle/background waits separately; do not interpret every high wait total as user-facing contention.

## **6.5 PostgreSQL transaction-rate delta**

Capture this query periodically:

```
SELECT
    clock_timestamp() AS collected_at,

    datid,
    datname,

    xact_commit,
    xact_rollback,

    blks_read,
    blks_hit,

    temp_files,
    temp_bytes,

    deadlocks,

    stats_reset

FROM pg_stat_database

WHERE datname = current_database();
```

Suppose:

```
Sample A xact_commit = 10,000,000
Sample B xact_commit = 10,120,000
Elapsed interval     = 60 seconds
```

Committed transactions per second:

\\[ (10120000-10000000)/60=2000 \\]

This is a database transaction-counter rate, not necessarily the successful business-payment rate.

It can include read-only transactions and application operations unrelated to payments.

## **6.6 MySQL status-counter delta**

```
SELECT
    VARIABLE_NAME,
    VARIABLE_VALUE

FROM performance_schema.global_status

WHERE VARIABLE_NAME IN
(
    'Questions',
    'Com_commit',
    'Com_rollback',
    'Threads_running',
    'Threads_connected',
    'Innodb_buffer_pool_reads',
    'Innodb_buffer_pool_read_requests',
    'Innodb_row_lock_waits',
    'Innodb_row_lock_time',
    'Uptime'
);
```

Distinguish:

```
Questions          → cumulative counter
Threads_running    → gauge
Threads_connected  → gauge
Uptime             → lifecycle indicator
```

Do not calculate a TPS metric from `Com_commit` alone unless its explicit-COMMIT semantics fit your workload. Autocommit and internal transactions complicate that interpretation.

## **6.7 Counter reset and lifecycle handling**

A negative delta can indicate a reset, restart, object replacement or plan eviction.

More subtly, a counter might reset and grow beyond its previous value before the next sample. A nonnegative delta alone cannot establish continuity.

Maintain a measurement identity containing:

```
Server identity
Server startup time
Database identity
Statistics-reset timestamp
Query or plan identity
Collection timestamp
```

When continuity cannot be established, mark the interval as missing or reset instead of inventing a rate.

# **7. Query fingerprints and workload ranking**

## **7.1 Why normalize SQL?**

Consider three statements:

```
SELECT balance FROM accounts WHERE account_id = 101;

SELECT balance FROM accounts WHERE account_id = 202;

SELECT balance FROM accounts WHERE account_id = 303;
```

These are distinct SQL texts, but they represent one logical query family.

A normalized representation might be:

```
SELECT balance FROM accounts WHERE account_id = ?;
```

Grouping related statements allows you to identify the dominant workload even when parameter values vary.

## **7.2 Cross-engine fingerprint identifiers**

| Engine     | Identifier                             |
| ---------- | -------------------------------------- |
| SQL Server | `query_hash`, Query Store `query_id`   |
| PostgreSQL | `queryid`                              |
| MySQL      | `DIGEST`, combined with schema context |

These identifiers have different normalization and lifecycle rules.

Do not assume a SQL Server query hash will equal a PostgreSQL query ID or that identifiers remain stable across all engine upgrades and schema changes.

## **7.3 Query identity versus plan identity**

One query family can produce multiple physical plans.

This is particularly important when investigating parameter sensitivity and plan regressions.

## **7.4 Ranking by cumulative workload cost**

Suppose the following statistics were collected over ten minutes.

| Query | Calls   | Average CPU | Total CPU |
| ----- | ------- | ----------- | --------- |
| Q1    | 100,000 | 0.5 ms      | 50 s      |
| Q2    | 10,000  | 10 ms       | 100 s     |
| Q3    | 100     | 2,000 ms    | 200 s     |
| Q4    | 1,000   | 500 ms      | 500 s     |

Total CPU:

\\[ 50+100+200+500=850\text{ seconds} \\]

Q4 contributes:

\\[ 500/850=58.82\\% \\]

Q1

Q2

Q3

Q4

Q3 is the most expensive individual execution, but Q4 is the largest cumulative CPU consumer.

Optimization priorities depend on the objective:

| Objective           | Rank by                                           |
| ------------------- | ------------------------------------------------- |
| Reduce total CPU    | Total CPU demand                                  |
| Reduce physical I/O | Total physical bytes/operations                   |
| Reduce p99 latency  | Slow execution distribution and critical requests |
| Improve throughput  | Bottleneck resource demand                        |
| Resolve blocking    | Blocking impact and transaction lifetime          |
| Improve scalability | Resource growth as concurrency increases          |

## **7.5 Amdahl's Law applied to workload optimization**

If Q4 consumes 58.82% of CPU and is made ten times cheaper:

\\[ \text{Modeled total speedup} = \frac{1}{(1-0.5882)+0.5882/10} \approx2.125 \\]

The remaining total CPU demand becomes:

```
Q1:  50 seconds
Q2: 100 seconds
Q3: 200 seconds
Q4:  50 seconds
Total: 400 seconds
```

CPU demand falls from 850 to 400 seconds, a reduction of approximately 52.94%.

This is a resource-demand comparison, not a guarantee that application elapsed time or throughput improves by the same factor.

# **8. SQL Server Query Store**

Query Store is one of the most valuable production troubleshooting mechanisms in SQL Server.

It provides historical evidence that ordinary plan-cache DMVs cannot reliably preserve across plan eviction and recompilation.

## **8.1 Internal architecture**

Query Store maintains query, plan and aggregated runtime information in database-managed storage. Wait-category history is also available on the relevant SQL Server versions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



## **8.2 Query Store configuration**

For a disposable database:

```
ALTER DATABASE ObservabilityLab

SET QUERY_STORE = ON;
```

Example configuration:

```
ALTER DATABASE ObservabilityLab

SET QUERY_STORE
(
    OPERATION_MODE = READ_WRITE,

    CLEANUP_POLICY =
    (
        STALE_QUERY_THRESHOLD_DAYS = 30
    ),

    DATA_FLUSH_INTERVAL_SECONDS = 900,

    INTERVAL_LENGTH_MINUTES = 15,

    MAX_STORAGE_SIZE_MB = 1024,

    QUERY_CAPTURE_MODE = AUTO,

    SIZE_BASED_CLEANUP_MODE = AUTO,

    WAIT_STATS_CAPTURE_MODE = ON
);
```

These are laboratory choices, not universal sizing recommendations.

A shorter aggregation interval improves temporal resolution but can increase stored statistics volume.

Capture policy, storage capacity and cleanup settings must match workload characteristics.

## **8.3 Query Store configuration diagnostics**

```
SELECT
    desired_state_desc,

    actual_state_desc,

    readonly_reason,

    current_storage_size_mb,

    max_storage_size_mb,

    interval_length_minutes,

    query_capture_mode_desc,

    stale_query_threshold_days,

    wait_stats_capture_mode_desc

FROM sys.database_query_store_options;
```

Investigate when:

```
Desired state = READ_WRITE
Actual state  = READ_ONLY
```

Possible factors include storage limits and other conditions that prevent normal capture.

A Query Store that has stopped capturing data cannot provide a complete recent incident history.

## **8.4 Important Query Store catalog views**

| View                                   | Contents                                 |
| -------------------------------------- | ---------------------------------------- |
| sys.query_store_query_text             | SQL text                                 |
| sys.query_store_query                  | Query identity and compilation metadata  |
| sys.query_store_plan                   | Stored execution plans and plan metadata |
| sys.query_store_runtime_stats          | Runtime aggregate statistics             |
| sys.query_store_runtime_stats_interval | Aggregation time windows                 |
| sys.query_store_wait_stats             | Historical wait categories               |
| sys.database_query_store_options       | Capture and storage configuration        |

## **8.5 Find expensive queries during a recent interval**

```
DECLARE @from DATETIMEOFFSET =
    DATEADD(HOUR, -1, SYSDATETIMEOFFSET());

SELECT TOP (20)

    q.query_id,

    p.plan_id,

    SUM(rs.count_executions)
        AS executions,

    SUM(
        rs.avg_cpu_time
        * rs.count_executions
    ) / 1000000.0
        AS total_cpu_seconds,

    SUM(
        rs.avg_duration
        * rs.count_executions
    ) /
    NULLIF(SUM(rs.count_executions), 0)
    / 1000.0
        AS weighted_avg_duration_ms,

    SUM(
        rs.avg_logical_io_reads
        * rs.count_executions
    )
        AS estimated_total_logical_reads,

    MAX(qt.query_sql_text)
        AS query_text

FROM sys.query_store_query q

JOIN sys.query_store_query_text qt

    ON qt.query_text_id =
       q.query_text_id

JOIN sys.query_store_plan p

    ON p.query_id = q.query_id

JOIN sys.query_store_runtime_stats rs

    ON rs.plan_id = p.plan_id

JOIN sys.query_store_runtime_stats_interval i

    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id

WHERE i.start_time >= @from

  AND rs.execution_type = 0

GROUP BY
    q.query_id,
    p.plan_id

ORDER BY total_cpu_seconds DESC;
```

Important details:

- Duration and CPU fields in these Query Store runtime statistics use microseconds.
- Logical I/O read metrics are expressed in pages.
- Multiplying average cost by execution count reconstructs an approximate cumulative total.
- Filtering `execution_type = 0` focuses on regular executions. Investigate aborted and exceptional executions separately.

The example includes intervals starting within the selected hour. It does not reconstruct partial historical intervals at the beginning of the requested period.

## **8.6 Weighted averages versus averages of averages**

Suppose Query Store contains:

| Interval | Executions | Average duration |
| -------- | ---------- | ---------------- |
| A        | 10,000     | 10 ms            |
| B        | 100        | 1,000 ms         |

Incorrect:

\\[ (10+1000)/2=505\text{ ms} \\]

Correct weighted average:

\\[ \frac{10000(10)+100(1000)}{10100} \approx19.80\text{ ms} \\]

An unweighted average of interval means can substantially misrepresent workload behavior.

## **8.7 Query Store wait attribution**

```
DECLARE @from DATETIMEOFFSET =
    DATEADD(HOUR, -1, SYSDATETIMEOFFSET());

SELECT TOP (30)

    p.query_id,

    w.plan_id,

    w.wait_category_desc,

    SUM(w.total_query_wait_time_ms)
        AS total_wait_ms

FROM sys.query_store_wait_stats w

JOIN sys.query_store_plan p

    ON p.plan_id = w.plan_id

JOIN sys.query_store_runtime_stats_interval i

    ON i.runtime_stats_interval_id =
       w.runtime_stats_interval_id

WHERE i.start_time >= @from

GROUP BY
    p.query_id,
    w.plan_id,
    w.wait_category_desc

ORDER BY total_wait_ms DESC;
```

This can identify which stored plans accumulated lock, CPU-related, I/O-related or other categorized waits during the selected period.

Query Store groups waits into categories rather than exposing an exact per-execution timeline of individual wait events.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **8.8 Detecting plan regressions**

Suppose query ID 815 has two historical plans.

| Metric           | Plan 1001 | Plan 1002 |
| ---------------- | --------- | --------- |
| Average duration | 20 ms     | 800 ms    |
| Average CPU      | 15 ms     | 450 ms    |
| Logical reads    | 120       | 24,000    |
| Executions       | 40,000    | 35,000    |

0 ms250 ms500 ms750 ms1K ms09:0009:1509:3009:4510:0010:1510:3010:45

At 10:00, the physical execution strategy changed.

Retrieve the stored plans:

```
SELECT
    query_id,
    plan_id,
    is_forced_plan,
    count_compiles,
    last_execution_time,

    TRY_CAST(query_plan AS XML)
        AS execution_plan

FROM sys.query_store_plan

WHERE query_id = 815;
```

Compare:

```
Estimated cardinality
Join order
Join algorithms
Index access paths
Memory grants
Parallelism
Parameter sensitivity
```

A stored Query Store plan generally represents compiled plan information, not a full historical actual execution plan for every individual execution.

You may need targeted runtime plan capture to confirm actual operator cardinalities and spills.

## **8.9 Emergency plan forcing**

If investigation establishes that a previously good plan remains appropriate for the affected workload:

```
EXEC sys.sp_query_store_force_plan

    @query_id = 815,

    @plan_id = 1001;
```

Monitor:

```
SELECT
    query_id,

    plan_id,

    is_forced_plan,

    force_failure_count,

    last_force_failure_reason_desc

FROM sys.query_store_plan

WHERE query_id = 815;
```

Rollback the mitigation:

```
EXEC sys.sp_query_store_unforce_plan

    @query_id = 815,

    @plan_id = 1001;
```

Plan forcing can be a useful incident mitigation, but it does not necessarily resolve the root cause.

A previously efficient plan may be inappropriate for a changed data distribution or a different parameter class. Microsoft provides further guidance on historical plan comparison and Query Store tuning.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



# **9. SQL Server Dynamic Management Views (DMVs)**

Query Store primarily helps investigate historical workload behavior.

DMVs help inspect current or accumulated engine state.

## **9.1 DMV architecture**

| Area                        | Common diagnostic view           |
| --------------------------- | -------------------------------- |
| Active requests             | sys.dm_exec_requests             |
| Sessions                    | sys.dm_exec_sessions             |
| Cached statement statistics | sys.dm_exec_query_stats          |
| Current waiting tasks       | sys.dm_os_waiting_tasks          |
| Cumulative waits            | sys.dm_os_wait_stats             |
| Scheduler activity          | sys.dm_os_schedulers             |
| Memory grants               | sys.dm_exec_query_memory_grants  |
| Memory allocation           | sys.dm_os_memory_clerks          |
| File I/O                    | sys.dm_io_virtual_file_stats     |
| Transaction locks           | sys.dm_tran_locks                |
| Active transactions         | sys.dm_tran_session_transactions |

## **9.2 Find active expensive requests**

```
SELECT TOP (30)

    r.session_id,

    DB_NAME(r.database_id)
        AS database_name,

    r.status,

    r.command,

    r.cpu_time,

    r.total_elapsed_time,

    r.logical_reads,

    r.reads,

    r.writes,

    r.wait_type,

    r.wait_time,

    r.last_wait_type,

    r.blocking_session_id,

    s.host_name,

    s.program_name,

    SUBSTRING
    (
        t.text,

        r.statement_start_offset / 2 + 1,

        (
            CASE
                WHEN r.statement_end_offset = -1

                THEN DATALENGTH(t.text)

                ELSE r.statement_end_offset
            END

            - r.statement_start_offset
        ) / 2 + 1
    )
        AS current_statement

FROM sys.dm_exec_requests r

JOIN sys.dm_exec_sessions s

    ON s.session_id = r.session_id

OUTER APPLY sys.dm_exec_sql_text
(
    r.sql_handle
) t

WHERE r.session_id <> @@SPID

  AND s.is_user_process = 1

ORDER BY r.total_elapsed_time DESC;
```

Interpret the distinction:

| Column              | Meaning                                                   |
| ------------------- | --------------------------------------------------------- |
| cpu_time            | CPU accumulated for the request                           |
| total_elapsed_time  | Wall-clock request age                                    |
| logical_reads       | Logical data-access work                                  |
| wait_type           | Applicable current request wait                           |
| blocking_session_id | Identified blocking session or special blocker identifier |
| status              | Request execution state                                   |

The request-level wait fields may not represent every parallel worker's current activity.

For parallel investigations, inspect waiting tasks as well.

## **9.3 Cached workload ranking**

```
SELECT TOP (20)

    qs.query_hash,

    qs.query_plan_hash,

    qs.execution_count,

    qs.total_worker_time / 1000000.0
        AS total_cpu_seconds,

    qs.total_elapsed_time / 1000000.0
        AS total_elapsed_seconds,

    1.0 * qs.total_worker_time

        / NULLIF(qs.execution_count, 0)

        / 1000.0
        AS avg_cpu_ms,

    qs.total_logical_reads,

    qs.creation_time,

    qs.last_execution_time,

    t.text AS batch_text

FROM sys.dm_exec_query_stats qs

CROSS APPLY sys.dm_exec_sql_text
(
    qs.sql_handle
) t

ORDER BY qs.total_worker_time DESC;
```

These are completed-execution statistics associated with cached plan entries, not an indefinitely retained workload history. CPU and elapsed counters use microseconds, with the documented timing accuracy limitations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The row may disappear when its plan is evicted.

A recompiled or replaced entry can establish a new measurement baseline.

## **9.4 Scheduler and worker diagnostics**

```
SELECT
    scheduler_id,

    cpu_id,

    status,

    current_tasks_count,

    runnable_tasks_count,

    current_workers_count,

    active_workers_count,

    work_queue_count,

    pending_disk_io_count

FROM sys.dm_os_schedulers

WHERE status = 'VISIBLE ONLINE'

ORDER BY scheduler_id;
```

Important signals:

```
runnable_tasks_count:
    Tasks ready to run, awaiting scheduler access.

work_queue_count:
    Work waiting for an available worker.

pending_disk_io_count:
    Pending I/O information for the scheduler.
```

A single sample is insufficient to establish sustained saturation.

Capture a time series and correlate with CPU usage, worker pressure, workload arrivals and throughput.

## **9.5 Current worker waits**

```
SELECT
    session_id,

    exec_context_id,

    wait_duration_ms,

    wait_type,

    blocking_session_id,

    resource_description

FROM sys.dm_os_waiting_tasks

WHERE session_id > 50

ORDER BY wait_duration_ms DESC;
```

This view helps reveal multiple waiting execution contexts associated with a parallel request.

The session ID filter is a simple laboratory convention; production collectors should identify user/system activity more deliberately.

## **9.6 Query Store versus DMVs**

| Requirement                                 | Better starting point                       |
| ------------------------------------------- | ------------------------------------------- |
| What is running now?                        | dm_exec_requests                            |
| Which statement currently blocks a session? | Requests, sessions, locks and waiting tasks |
| What consumed CPU since plan compilation?   | dm_exec_query_stats                         |
| What changed yesterday?                     | Query Store                                 |
| Which historical plan regressed?            | Query Store                                 |
| Which worker is waiting now?                | dm_os_waiting_tasks                         |
| How much memory is currently granted?       | dm_exec_query_memory_grants                 |

Use both mechanisms together.

# **10. SQL Server Extended Events**

Extended Events, commonly called XE, provides event-driven diagnostic instrumentation.

Where cumulative DMVs summarize activity, Extended Events can preserve specific occurrences and their associated context.

## **10.1 Event collection architecture**

\#chatgpt-mermaid-\_r_8jk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8jk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8jk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8jk\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8jk\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8jk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8jk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8jk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8jk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8jk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jk\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8jk\_ p{margin:0;}#chatgpt-mermaid-\_r_8jk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8jk\_ .label text,#chatgpt-mermaid-\_r_8jk\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ .node rect,#chatgpt-mermaid-\_r_8jk\_ .node circle,#chatgpt-mermaid-\_r_8jk\_ .node ellipse,#chatgpt-mermaid-\_r_8jk\_ .node polygon,#chatgpt-mermaid-\_r_8jk\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .rough-node .label text,#chatgpt-mermaid-\_r_8jk\_ .node .label text,#chatgpt-mermaid-\_r_8jk\_ .image-shape .label,#chatgpt-mermaid-\_r_8jk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8jk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .rough-node .label,#chatgpt-mermaid-\_r_8jk\_ .node .label,#chatgpt-mermaid-\_r_8jk\_ .image-shape .label,#chatgpt-mermaid-\_r_8jk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8jk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8jk\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jk\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jk\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8jk\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8jk\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8jk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8jk\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8jk\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8jk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8jk\_ .icon-shape,#chatgpt-mermaid-\_r_8jk\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8jk\_ .icon-shape p,#chatgpt-mermaid-\_r_8jk\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8jk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8jk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8jk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8jk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8jk\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8jk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8jk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8jk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8jk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8jk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8jk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .node rect,#chatgpt-mermaid-\_r_8jk\_ .node circle,#chatgpt-mermaid-\_r_8jk\_ .node ellipse,#chatgpt-mermaid-\_r_8jk\_ .node polygon,#chatgpt-mermaid-\_r_8jk\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8jk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8jk\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8jk\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8jk\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Engine activityEventPredicate matches?DiscardCollect event and actionsEvent buffersEvent file or ring bufferIncident analysisNoYes

An Extended Events session defines which events are collected, associated context, filtering and storage targets.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **10.2 Useful events**

| Event                         | Diagnostic purpose                     |
| ----------------------------- | -------------------------------------- |
| rpc_completed                 | Completed RPC calls                    |
| sql_batch_completed           | Completed SQL batches                  |
| sql_statement_completed       | Completed SQL statements               |
| sp_statement_completed        | Statements inside stored procedures    |
| xml_deadlock_report           | Deadlock graphs                        |
| blocked_process_report        | Blocking reports, when configured      |
| error_reported                | Engine errors                          |
| sort_warning                  | Applicable sort warnings               |
| hash_spill_details            | Applicable hash-spill details          |
| query_post_execution_showplan | Actual post-execution plan information |

Before using an event in a production collector, verify its availability and field definitions for the target platform.

## **10.3 Discover event metadata**

```
SELECT
    p.name AS package_name,

    o.name AS event_name,

    o.description

FROM sys.dm_xe_objects o

JOIN sys.dm_xe_packages p

    ON p.guid = o.package_guid

WHERE o.object_type = 'event'

  AND o.name IN
  (
      'rpc_completed',

      'sql_batch_completed',

      'xml_deadlock_report',

      'sort_warning',

      'hash_spill_details'
  );
```

Inspect fields:

```
SELECT
    object_name,
    name,
    type_name,
    description

FROM sys.dm_xe_object_columns

WHERE object_name = 'rpc_completed';
```

This is particularly important when checking units and version-specific event payloads.

## **10.4 Create a slow-query capture session**

Example for an installed SQL Server instance:

```
CREATE EVENT SESSION lab_slow_requests

ON SERVER

ADD EVENT sqlserver.rpc_completed
(
    ACTION
    (
        sqlserver.database_id,

        sqlserver.session_id,

        sqlserver.client_app_name,

        sqlserver.sql_text
    )

    WHERE
    (
        [duration] >= 500000
    )
),

ADD EVENT sqlserver.sql_batch_completed
(
    ACTION
    (
        sqlserver.database_id,

        sqlserver.session_id,

        sqlserver.client_app_name,

        sqlserver.sql_text
    )

    WHERE
    (
        [duration] >= 500000
    )
)

ADD TARGET package0.event_file
(
    SET filename = N'D:\XE\lab_slow_requests.xel',

        max_file_size = 100,

        max_rollover_files = 4
)

WITH
(
    MAX_MEMORY = 4096 KB,

    EVENT_RETENTION_MODE =
        ALLOW_SINGLE_EVENT_LOSS,

    MAX_DISPATCH_LATENCY = 5 SECONDS,

    STARTUP_STATE = OFF
);
```

The duration threshold for these completed events is 500,000 microseconds, or 500 ms.

Replace the file path with an existing writable location accessible to the SQL Server service.

Azure SQL Database uses database-scoped Extended Events and different target configuration.

Start:

```
ALTER EVENT SESSION lab_slow_requests

ON SERVER

STATE = START;
```

## **10.5 Read captured events**

```
WITH events AS
(
    SELECT
        CAST(event_data AS XML)
            AS x

    FROM sys.fn_xe_file_target_read_file
    (
        N'D:\XE\lab_slow_requests*.xel',

        NULL,
        NULL,
        NULL
    )
)
SELECT
    x.value
    (
        '(/event/@timestamp)[1]',
        'datetimeoffset(7)'
    )
        AS event_time,

    x.value
    (
        '(/event/@name)[1]',
        'nvarchar(100)'
    )
        AS event_name,

    x.value
    (
        '(/event/data[@name="duration"]/value)[1]',
        'bigint'
    ) / 1000.0
        AS duration_ms,

    x.value
    (
        '(/event/action[@name="sql_text"]/value)[1]',
        'nvarchar(max)'
    )
        AS sql_text

FROM events

ORDER BY event_time DESC;
```

Stop and remove the laboratory session:

```
ALTER EVENT SESSION lab_slow_requests

ON SERVER

STATE = STOP;
```

```
DROP EVENT SESSION lab_slow_requests

ON SERVER;
```

Microsoft's Extended Events quickstart provides additional examples of session configuration and event-file analysis.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **10.6 Extended Events overhead**

Avoid enabling unrestricted actual-plan capture for every execution on a busy production server.

Potential costs include:

```
Additional instrumentation CPU
Large XML payloads
Event-buffer pressure
Storage growth
Event loss
Exposure of sensitive query parameters
```

Prefer targeted predicates, bounded collection windows, appropriate retention and post-capture validation of event loss.

For an incident, capture the minimum sufficient evidence.

# **11. PostgreSQL pg_stat_statements**

`pg_stat_statements` is a foundational workload-profiling extension.

It provides normalized statement-level planning and execution statistics, including buffer activity, temporary I/O and WAL-related measurements.

## **11.1 Enable the extension**

Server configuration:

```
shared_preload_libraries = 'pg_stat_statements'

compute_query_id = auto

pg_stat_statements.max = 10000

pg_stat_statements.track = top
```

Adding the preload library ordinarily requires a PostgreSQL server restart.

Preserve any existing entries in `shared_preload_libraries` when changing the configuration.

Then, in the target database:

```
CREATE EXTENSION IF NOT EXISTS
    pg_stat_statements;
```

Planning statistics require the applicable tracking setting:

```
SET pg_stat_statements.track_planning = on;
```

Planning tracking may introduce additional overhead, especially with concurrent executions of the same normalized query.

Use it deliberately.

## **11.2 Find top execution-time consumers**

```
SELECT
    queryid,

    calls,

    plans,

    total_plan_time,

    total_exec_time,

    mean_exec_time,

    min_exec_time,

    max_exec_time,

    stddev_exec_time,

    rows,

    shared_blks_hit,

    shared_blks_read,

    temp_blks_read,

    temp_blks_written,

    wal_bytes,

    LEFT(query, 500)
        AS normalized_query

FROM pg_stat_statements

WHERE dbid =
(
    SELECT oid

    FROM pg_database

    WHERE datname = current_database()
)

ORDER BY total_exec_time DESC

LIMIT 20;
```

Timing fields are in milliseconds.

A critical distinction: `total_exec_time` is accumulated statement execution time, not a direct CPU-time counter. It can include execution-time waits.

The extension's fields and collection settings are described in the PostgreSQL 18 documentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **11.3 Interpreting query variance**

Suppose:

| Metric             | Q1     | Q2       |
| ------------------ | ------ | -------- |
| Calls              | 10,000 | 10,000   |
| Mean duration      | 100 ms | 100 ms   |
| Minimum            | 90 ms  | 2 ms     |
| Maximum            | 120 ms | 8,000 ms |
| Standard deviation | 5 ms   | 600 ms   |

The average durations are identical.

But Q2 exhibits much greater execution variability.

Potential investigations:

```
Parameter sensitivity
Blocking
Cold versus warm cache behavior
Temporary-file spills
Concurrent workload interference
Plan changes
```

High variance is an investigative signal, not proof of parameter sensitivity.

Standard deviation and maximum values also cannot reconstruct exact p95 or p99 latency.

## **11.4 Identify temporary-I/O consumers**

```
SELECT
    queryid,

    calls,

    total_exec_time,

    temp_blks_read,

    temp_blks_written,

    (
        temp_blks_read::numeric
        + temp_blks_written::numeric
    )

    * current_setting('block_size')::bigint

    / 1073741824.0
        AS temp_io_gib,

    LEFT(query, 300)
        AS query_text

FROM pg_stat_statements

WHERE temp_blks_read > 0

   OR temp_blks_written > 0

ORDER BY temp_io_gib DESC

LIMIT 20;
```

This estimates the cumulative logical temporary-block transfer volume represented by those counters.

It is not necessarily the same as temporary-file disk occupancy or physical storage-device traffic.

## **11.5 Query-level WAL generation**

```
SELECT
    queryid,

    calls,

    wal_records,

    wal_fpi,

    wal_bytes,

    wal_bytes / NULLIF(calls, 0)
        AS average_wal_bytes_per_call,

    LEFT(query, 300)
        AS query_text

FROM pg_stat_statements

ORDER BY wal_bytes DESC

LIMIT 20;
```

A statement with substantial WAL generation may be associated with:

```
Large modifications
Additional index maintenance
Full-page images
Heavy write amplification
Bulk maintenance operations
```

High WAL generation does not by itself establish that commit flush latency is the bottleneck.

## **11.6 Historical snapshot collection**

Unlike Query Store, a standard pg_stat_statements installation does not independently maintain a complete historical multi-plan timeline.

Build an external snapshot collector or store selected cumulative statistics in a monitoring database.

Laboratory snapshot table:

```
CREATE TABLE obs_pg_statement_samples
(
    collected_at TIMESTAMPTZ NOT NULL,

    server_started_at TIMESTAMPTZ NOT NULL,

    global_stats_reset TIMESTAMPTZ,

    dbid OID NOT NULL,

    userid OID NOT NULL,

    queryid BIGINT NOT NULL,

    toplevel BOOLEAN NOT NULL,

    stats_since TIMESTAMPTZ,

    calls BIGINT NOT NULL,

    total_exec_time DOUBLE PRECISION NOT NULL,

    shared_blks_read BIGINT NOT NULL,

    temp_blks_written BIGINT NOT NULL
);
```

Capture:

```
INSERT INTO obs_pg_statement_samples

SELECT
    statement_timestamp(),

    pg_postmaster_start_time(),

    i.stats_reset,

    s.dbid,

    s.userid,

    s.queryid,

    s.toplevel,

    s.stats_since,

    s.calls,

    s.total_exec_time,

    s.shared_blks_read,

    s.temp_blks_written

FROM pg_stat_statements s

CROSS JOIN pg_stat_statements_info i

WHERE s.queryid IS NOT NULL;
```

The example targets the extension version accompanying PostgreSQL 18. Older extension versions may not expose `stats_since`.

## **11.7 Calculate interval deltas**

```
WITH history AS
(
    SELECT
        *,

        LAG(collected_at) OVER w
            AS previous_time,

        LAG(calls) OVER w
            AS previous_calls,

        LAG(total_exec_time) OVER w
            AS previous_exec_time,

        LAG(shared_blks_read) OVER w
            AS previous_reads

    FROM obs_pg_statement_samples

    WINDOW w AS
    (
        PARTITION BY

            server_started_at,

            global_stats_reset,

            dbid,

            userid,

            queryid,

            toplevel,

            stats_since

        ORDER BY collected_at
    )
)
SELECT
    collected_at,

    queryid,

    calls - previous_calls
        AS delta_calls,

    (
        total_exec_time - previous_exec_time
    ) /

    NULLIF(calls - previous_calls, 0)
        AS interval_avg_exec_ms,

    (
        calls - previous_calls
    ) /

    NULLIF
    (
        EXTRACT
        (
            EPOCH FROM
            collected_at - previous_time
        ),

        0
    )
        AS calls_per_second,

    shared_blks_read - previous_reads
        AS delta_shared_reads

FROM history

WHERE previous_time IS NOT NULL

  AND calls > previous_calls

  AND total_exec_time >= previous_exec_time

  AND shared_blks_read >= previous_reads

ORDER BY collected_at DESC;
```

For production, add retention, collection identifiers, uniqueness constraints and safeguards against missed samples and per-entry eviction.

Avoid creating an unlimited monitoring workload inside the database you are trying to protect.

# **12. PostgreSQL pg_stat_activity**

`pg_stat_activity` is the primary starting point for understanding active sessions, statements, transactions and wait events.

## **12.1 Current activity**

```
SELECT
    pid,

    usename,

    application_name,

    client_addr,

    backend_type,

    state,

    xact_start,

    query_start,

    state_change,

    wait_event_type,

    wait_event,

    clock_timestamp() - xact_start
        AS transaction_age,

    CASE

        WHEN state = 'active'

        THEN clock_timestamp() - query_start

    END
        AS active_query_age,

    pg_blocking_pids(pid)
        AS blocking_pids,

    LEFT(query, 500)
        AS query_text

FROM pg_stat_activity

WHERE pid <> pg_backend_pid()

ORDER BY xact_start NULLS LAST;
```

## **12.2 Important session states**

| State                         | Interpretation                                           |
| ----------------------------- | -------------------------------------------------------- |
| active                        | Backend is executing a query, which may be waiting       |
| idle                          | Waiting for another client command                       |
| idle in transaction           | Transaction remains open while awaiting a client command |
| idle in transaction (aborted) | Failed transaction awaits cleanup                        |
| fastpath function call        | Applicable function execution state                      |
| disabled                      | Activity tracking disabled for that backend              |

An active state does not necessarily mean CPU execution.

A backend can be active while waiting for a lock, I/O or another resource.

## **12.3 Wait event example**

Suppose:

| PID  | State               | Wait event type | Wait event    |
| ---- | ------------------- | --------------- | ------------- |
| 5101 | active              | Lock            | transactionid |
| 5102 | active              | IO              | DataFileRead  |
| 5103 | idle in transaction | Client          | ClientRead    |
| 5104 | active              | NULL            | NULL          |

Interpretation:

- PID 5101 is waiting for a transaction-related lock.
- PID 5102 is waiting for an applicable data-file read.
- PID 5103 has an open transaction while waiting for its client.
- PID 5104 has no instrumented wait reported at that instant; it is not proof that it is continuously consuming CPU.

The complete PostgreSQL statistics and activity-view architecture is described in the monitoring documentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **12.4 Wait-event sampling**

A single pg_stat_activity query is a snapshot.

To estimate the distribution of active backend states, sample at an appropriate interval.

Suppose 100 equally spaced samples observe one backend:

| Observed state           | Samples |
| ------------------------ | ------- |
| Lock                     | 50      |
| IO                       | 20      |
| Active, no reported wait | 25      |
| Other                    | 5       |

The sampled distribution suggests lock waiting dominates that backend's observed activity.

It is not an exact event-duration measurement.

Sampling can miss short waits, introduce bias and fail to distinguish CPU-running from CPU-runnable time.

## **12.5 Find idle-in-transaction sessions**

```
SELECT
    pid,

    usename,

    application_name,

    state,

    xact_start,

    backend_xmin,

    clock_timestamp() - xact_start
        AS transaction_age,

    LEFT(query, 500)
        AS last_query

FROM pg_stat_activity

WHERE state LIKE 'idle in transaction%'

ORDER BY xact_start;
```

The last displayed statement is not necessarily responsible for every resource retained by the transaction.

Examine transaction history and application transaction boundaries.

# **13. PostgreSQL pg_stat_io**

`pg_stat_io` provides cumulative I/O information organized by backend type, object and I/O context.

It is particularly useful for separating foreground query activity from background maintenance activity.

## **13.1 I/O contexts**

Examples include:

```
normal
bulkread
bulkwrite
vacuum
```

Depending on the context and object, different operation types may be applicable.

## **13.2 Enable I/O timing where appropriate**

```
SHOW track_io_timing;
```

For a privileged laboratory session:

```
SET track_io_timing = on;
```

WAL timing has a separate relevant setting:

```
SHOW track_wal_io_timing;
```

Timing collection can add platform-dependent overhead. Evaluate the cost before enabling it broadly.

## **13.3 PostgreSQL 18 I/O investigation**

```
SELECT
    backend_type,

    object,

    context,

    reads,

    read_bytes,

    read_time,

    writes,

    write_bytes,

    write_time,

    hits,

    evictions,

    fsyncs,

    fsync_time,

    stats_reset

FROM pg_stat_io

ORDER BY
    COALESCE(read_time, 0)
    + COALESCE(write_time, 0)
    DESC;
```

PostgreSQL 18 provides byte counters in this view. Older releases of pg_stat_io use a different collection of fields, including operation-size information.

Use:

```
\d pg_stat_io
```

In `psql` to inspect the actual view definition before adapting a script across versions.

## **13.4 Delta-based storage latency**

Assume a 60-second interval reports:

```
Delta reads     = 60,000
Delta read_time = 120,000 ms
Delta read_bytes = 491,520,000
```

Average operation duration:

\\[ 120000/60000=2\text{ ms} \\]

Read operations per second:

\\[ 60000/60=1000 \\]

Read throughput:

\\[ 491520000/60/1048576 =7.8125\text{ MiB/s} \\]

These are the operations and timing represented by the PostgreSQL counters.

They do not necessarily equal physical storage-device IOPS because PostgreSQL can read data supplied by the operating-system cache, and I/O can be combined or split at different layers.

## **13.5 Diagnose background versus foreground I/O**

Suppose I/O demand is distributed as follows:

| Backend type      | Read throughput | Write throughput |
| ----------------- | --------------- | ---------------- |
| Client backend    | 500 MiB/s       | 20 MiB/s         |
| Autovacuum worker | 180 MiB/s       | 60 MiB/s         |
| Checkpointer      | 0               | 250 MiB/s        |
| Background writer | 0               | 80 MiB/s         |

You cannot conclude that the foreground query workload alone is responsible for storage pressure.

Correlate the activity with:

```
Long-running queries
Checkpoint activity
Autovacuum activity
Temporary-file generation
Operating-system storage latency
WAL generation
```

Remember that pg_stat_io is a cluster-wide perspective. Use statement and relation-level evidence when investigating a particular SQL family.

# **14. PostgreSQL auto_explain**

`auto_explain` is useful for capturing plans of slow queries that are difficult to reproduce manually.

## **14.1 Basic architecture**

\#chatgpt-mermaid-\_r_8nv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8nv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8nv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8nv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8nv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8nv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8nv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8nv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8nv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8nv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8nv\_ p{margin:0;}#chatgpt-mermaid-\_r_8nv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8nv\_ .label text,#chatgpt-mermaid-\_r_8nv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ .node rect,#chatgpt-mermaid-\_r_8nv\_ .node circle,#chatgpt-mermaid-\_r_8nv\_ .node ellipse,#chatgpt-mermaid-\_r_8nv\_ .node polygon,#chatgpt-mermaid-\_r_8nv\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .rough-node .label text,#chatgpt-mermaid-\_r_8nv\_ .node .label text,#chatgpt-mermaid-\_r_8nv\_ .image-shape .label,#chatgpt-mermaid-\_r_8nv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8nv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .rough-node .label,#chatgpt-mermaid-\_r_8nv\_ .node .label,#chatgpt-mermaid-\_r_8nv\_ .image-shape .label,#chatgpt-mermaid-\_r_8nv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8nv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8nv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8nv\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8nv\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8nv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8nv\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8nv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8nv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8nv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8nv\_ .icon-shape,#chatgpt-mermaid-\_r_8nv\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8nv\_ .icon-shape p,#chatgpt-mermaid-\_r_8nv\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8nv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8nv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8nv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8nv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8nv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8nv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8nv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8nv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8nv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8nv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8nv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .node rect,#chatgpt-mermaid-\_r_8nv\_ .node circle,#chatgpt-mermaid-\_r_8nv\_ .node ellipse,#chatgpt-mermaid-\_r_8nv\_ .node polygon,#chatgpt-mermaid-\_r_8nv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8nv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8nv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8nv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8nv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8nv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Statement executesRuntime instrumentationExceeds configuredthreshold?No matching plan logWrite execution-planinformation to logCorrelate with query ID andincident timelineNoYes

## **14.2 Session-level laboratory configuration**

In a privileged disposable session:

```
LOAD 'auto_explain';
```

```
SET auto_explain.log_min_duration = '500ms';

SET auto_explain.log_analyze = on;

SET auto_explain.log_buffers = on;

SET auto_explain.log_timing = off;

SET auto_explain.log_wal = on;

SET auto_explain.log_nested_statements = on;

SET auto_explain.log_format = 'json';

SET auto_explain.sample_rate = 0.1;
```

This captures eligible sampled executions exceeding the threshold.

For a deterministic laboratory demonstration, set `sample_rate = 1` and use a known slow statement.

## **14.3 Why log_timing can matter**

Per-node timing can require frequent clock measurements during query execution.

Disabling node timing can reduce some instrumentation overhead while retaining actual row counts and applicable buffer statistics.

However, enabling `log_analyze` still introduces runtime instrumentation. It is not cost-free, and sampled statements may incur instrumentation overhead even when they do not exceed the logging threshold.

PostgreSQL documents these options and their performance considerations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

log execution plans of slow queries



## **14.4 Example captured plan**

Illustrative output:

```
Query identifier: 815904302

Nested Loop
    Actual Rows: 600000

    -> Seq Scan on users
         Plan Rows: 300
         Actual Rows: 150000

    -> Index Scan on orders
         Actual Rows: 4
         Actual Loops: 150000

Shared blocks hit: 1,450,000
Shared blocks read: 50,000

Execution duration: 6,400 ms
```

The statement summary in pg_stat_statements tells you that the query family is expensive.

The captured plan reveals the cardinality error and repeated inner execution that may explain the expense.

This is the connection between workload observability and execution-plan engineering.

# **15. MySQL Performance Schema**

Performance Schema is MySQL's internal instrumentation framework for observing execution, waits, transactions, memory and other server activity.

For modern MySQL query profiling, it is more useful than relying on legacy `SHOW PROFILE` functionality.

## **15.1 Internal architecture**

Instrumentation identifies observable activity. Consumer configuration controls which eligible event information is maintained and exposed.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **15.2 Check instrumentation configuration**

```
SHOW VARIABLES LIKE 'performance_schema';
```

```
SELECT
    NAME,
    ENABLED

FROM performance_schema.setup_consumers

ORDER BY NAME;
```

```
SELECT
    NAME,
    ENABLED,
    TIMED

FROM performance_schema.setup_instruments

WHERE NAME LIKE 'statement/%'

ORDER BY NAME;
```

A missing event may indicate:

```
Instrumentation disabled
Consumer disabled
History capacity exhausted
Event already overwritten
Digest summary capacity reached
Insufficient visibility
```

An empty diagnostic view is not proof that the underlying activity never occurred.

## **15.3 MySQL timer units**

Many Performance Schema event timers are normalized to picoseconds.

\\[ 1\text{ second}=10^{12}\text{ picoseconds} \\]

\\[ 1\text{ millisecond}=10^9\text{ picoseconds} \\]

| Raw timer value   | Converted duration |
| ----------------- | ------------------ |
| 1,000,000,000     | 1 ms               |
| 100,000,000,000   | 100 ms             |
| 1,000,000,000,000 | 1 second           |

Be especially careful when combining telemetry from SQL Server, PostgreSQL and MySQL.

The same numerical value can represent very different durations.

## **15.4 Find expensive statement digests**

```
SELECT
    SCHEMA_NAME,

    DIGEST,

    DIGEST_TEXT,

    COUNT_STAR AS executions,

    SUM_TIMER_WAIT / 1000000000000.0
        AS total_elapsed_seconds,

    AVG_TIMER_WAIT / 1000000000.0
        AS avg_elapsed_ms,

    MAX_TIMER_WAIT / 1000000000.0
        AS max_elapsed_ms,

    SUM_ROWS_EXAMINED,

    SUM_ROWS_SENT,

    SUM_CREATED_TMP_TABLES,

    SUM_CREATED_TMP_DISK_TABLES,

    SUM_SORT_MERGE_PASSES,

    SUM_ERRORS,

    FIRST_SEEN,

    LAST_SEEN

FROM performance_schema
    .events_statements_summary_by_digest

WHERE DIGEST IS NOT NULL

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 20;
```

`SUM_TIMER_WAIT` represents accumulated measured statement duration. It should not be interpreted as pure CPU consumption.

Digest summaries normalize eligible statements and group their observed workload statistics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **15.5 Query access amplification**

```
SELECT
    SCHEMA_NAME,

    DIGEST_TEXT,

    COUNT_STAR,

    SUM_ROWS_EXAMINED,

    SUM_ROWS_SENT,

    SUM_ROWS_EXAMINED

        / NULLIF(SUM_ROWS_SENT, 0)

        AS examined_per_returned_row,

    SUM_TIMER_WAIT / 1e12
        AS total_elapsed_seconds

FROM performance_schema
    .events_statements_summary_by_digest

WHERE DIGEST IS NOT NULL

  AND SUM_ROWS_SENT > 0

ORDER BY SUM_ROWS_EXAMINED DESC

LIMIT 20;
```

Suppose:

```
Rows examined: 100 million
Rows returned: 10,000
```

Amplification:

\\[ 100000000/10000=10000 \\]

The query examines 10,000 records for each returned record in the summarized workload.

That may indicate inefficient access, but it is not automatically a defect.

A legitimate `COUNT(*)` aggregation can examine millions of rows to return one result.

Interpret the metric relative to the required relational work.

## **15.6 Find active statement executions**

```
SELECT
    t.THREAD_ID,

    t.PROCESSLIST_ID,

    t.PROCESSLIST_USER,

    t.PROCESSLIST_HOST,

    t.PROCESSLIST_DB,

    t.PROCESSLIST_STATE,

    e.EVENT_NAME,

    e.TIMER_WAIT / 1e9
        AS elapsed_ms,

    e.SQL_TEXT,

    e.ROWS_EXAMINED,

    e.ROWS_SENT

FROM performance_schema.threads t

JOIN performance_schema.events_statements_current e

    ON e.THREAD_ID = t.THREAD_ID

WHERE t.TYPE = 'FOREGROUND'

  AND e.END_EVENT_ID IS NULL

  AND t.PROCESSLIST_ID <> CONNECTION_ID()

ORDER BY e.TIMER_WAIT DESC;
```

Distinguish:

| Identifier     | Use                                         |
| -------------- | ------------------------------------------- |
| THREAD_ID      | Internal Performance Schema thread identity |
| PROCESSLIST_ID | Connection/process-list identity            |
| EVENT_ID       | Event identity within its thread context    |
| DIGEST         | Normalized statement family                 |

## **15.7 Statement, stage and wait hierarchy**

```
Transaction
└── Statement execution
    ├── Parsing / preparation stages
    ├── Optimization stages
    ├── Execution stages
    │   ├── File I/O waits
    │   ├── Synchronization waits
    │   └── Other instrumented waits
    └── Result completion
```

Events can be nested.

Adding statement duration, stage durations and wait durations without considering nesting can double-count the same elapsed time.

The hierarchy and current/history tables provide complementary instrumentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **15.8 Targeted statement-stage profiling**

For a controlled MySQL laboratory, record existing configuration first.

Enable the relevant consumers:

```
UPDATE performance_schema.setup_consumers

SET ENABLED = 'YES'

WHERE NAME IN
(
    'events_statements_current',

    'events_statements_history_long',

    'events_stages_current',

    'events_stages_history_long'
);
```

Enable stage timing:

```
UPDATE performance_schema.setup_instruments

SET
    ENABLED = 'YES',

    TIMED = 'YES'

WHERE NAME LIKE 'stage/sql/%';
```

Execute a representative query in the target session.

From a monitoring session, identify the statement:

```
SELECT
    THREAD_ID,

    EVENT_ID,

    SQL_TEXT,

    TIMER_WAIT / 1e9
        AS elapsed_ms

FROM performance_schema
    .events_statements_history_long

WHERE SQL_TEXT IS NOT NULL

ORDER BY TIMER_START DESC

LIMIT 20;
```

Given the observed thread and event identifiers:

```
SELECT
    EVENT_NAME,

    TIMER_WAIT / 1e9
        AS stage_ms

FROM performance_schema
    .events_stages_history_long

WHERE THREAD_ID = 123

  AND NESTING_EVENT_ID = 456

  AND NESTING_EVENT_TYPE = 'STATEMENT'

ORDER BY EVENT_ID;
```

Replace 123 and 456 with the actual identifiers.

The result can show how time was distributed across instrumented stages, subject to enabled instrumentation and history retention.

Restore the previous instrumentation configuration after the experiment. The setup-table changes affect collection beyond the individual diagnostic query.

## **15.9 Digest summary lifecycle**

Performance Schema digest summaries have finite capacity.

A NULL digest grouping may represent statements that could not receive an individual digest-summary entry.

Inspect its workload contribution:

```
SELECT
    COUNT_STAR,

    SUM_TIMER_WAIT / 1e12
        AS elapsed_seconds

FROM performance_schema
    .events_statements_summary_by_digest

WHERE DIGEST IS NULL;
```

If unattributed workload is significant, investigate digest capacity and instrumentation configuration before assuming that the ranked query list accounts for the complete workload.

# **16. MySQL sys schema**

The sys schema provides convenient diagnostic views over underlying MySQL instrumentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **16.1 Important views**

| View                                 | Purpose                               |
| ------------------------------------ | ------------------------------------- |
| sys.statement_analysis               | Statement workload analysis           |
| sys.statements_with_full_table_scans | Statements associated with full scans |
| sys.statements_with_temp_tables      | Temporary-table consumers             |
| sys.statements_with_sorting          | Sorting activity                      |
| sys.innodb_lock_waits                | InnoDB blocking relationships         |
| sys.schema_table_statistics          | Table access statistics               |
| sys.schema_index_statistics          | Index access statistics               |
| sys.io_global_by_file_by_latency     | File I/O latency analysis             |
| sys.memory_global_by_current_bytes   | Current instrumented memory usage     |
| sys.processlist                      | Session and activity diagnostics      |

## **16.2 Find expensive query families**

```
SELECT *

FROM sys.statement_analysis

LIMIT 20;
```

For programmatic analysis, many sys views have corresponding `x$` variants that expose unformatted values.

For example:

```
SELECT *

FROM sys.x$statement_analysis

ORDER BY total_latency DESC

LIMIT 20;
```

Human-readable duration strings are convenient for display, but raw values are preferable for numerical sorting and calculations.

## **16.3 Find queries using temporary tables**

```
SELECT *

FROM sys.statements_with_temp_tables

LIMIT 20;
```

Investigate:

```
Which query families create temporary tables?
Which also create disk-based temporary tables?
Are they high-frequency or low-frequency?
Do they perform GROUP BY, DISTINCT or window calculations?
Can an ordered access path or relational rewrite eliminate work?
```

A temporary-table operation is not automatically a performance problem.

In particular, an internal temporary table does not necessarily imply disk I/O.

## **16.4 Investigate table activity**

```
SELECT *

FROM sys.schema_table_statistics

LIMIT 20;
```

```
SELECT *

FROM sys.schema_index_statistics

LIMIT 20;
```

Use this evidence to identify heavily accessed tables and indexes.

An index with no observed usage during a short collection period is not necessarily redundant.

It may be required for:

```
Rare reporting operations
Foreign-key support
Uniqueness enforcement
Monthly or annual jobs
Disaster-recovery workloads
Other parameter classes
```

## **16.5 Investigate memory usage**

```
SELECT *

FROM sys.memory_global_by_current_bytes

LIMIT 20;
```

Performance Schema memory instrumentation does not necessarily account for every byte of operating-system process memory.

Correlate it with OS and container memory measurements.

# **17. MySQL optimizer trace**

Performance Schema explains what execution activity occurred.

Optimizer trace helps explain why the optimizer considered and selected a physical execution strategy.

## **17.1 Enable optimizer tracing**

```
SET SESSION optimizer_trace =
    'enabled=on';

SET SESSION optimizer_trace_max_mem_size =
    1048576;
```

Execute an EXPLAIN or appropriate traceable query:

```
EXPLAIN FORMAT=JSON

SELECT
    order_id,
    total_amount

FROM orders

WHERE user_id = 1001

  AND status = 'completed';
```

Retrieve the trace:

```
SELECT
    QUERY,

    TRACE,

    MISSING_BYTES_BEYOND_MAX_MEM_SIZE,

    INSUFFICIENT_PRIVILEGES

FROM information_schema.OPTIMIZER_TRACE;
```

Disable tracing:

```
SET SESSION optimizer_trace =
    'enabled=off';
```

The optimizer-trace interface and session controls are documented in the MySQL optimization manual.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone+1



## **17.2 Example optimizer alternatives**

An illustrative, simplified trace representation:

```
{
  "range_analysis": {
    "table_scan": {
      "rows": 50000000,
      "cost": 5000000
    },
    "range_scan_alternatives": [
      {
        "index": "ix_orders_user",
        "rows": 100000,
        "cost": 85000,
        "chosen": false
      },
      {
        "index": "ix_orders_user_status",
        "rows": 1000,
        "cost": 400,
        "chosen": true
      }
    ]
  }
}
```

This is not an actual emitted trace or a stable MySQL JSON schema. It illustrates the kind of alternative-access reasoning you should investigate.

## **17.3 What to investigate in a trace**

| Area                 | Diagnostic question                           |
| -------------------- | --------------------------------------------- |
| Range analysis       | Which indexes were considered?                |
| Row estimation       | Why did the optimizer expect this population? |
| Cost comparison      | Why was one access path cheaper?              |
| Join enumeration     | Which join orders were considered?            |
| Query transformation | Was a subquery merged or materialized?        |
| Rejected candidates  | Why were alternatives excluded?               |
| Trace truncation     | Was the configured memory insufficient?       |

## **17.4 Compare optimizer trace with actual execution**

\#chatgpt-mermaid-\_r_8sg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8sg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8sg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8sg\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8sg\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8sg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8sg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8sg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8sg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8sg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8sg\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8sg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8sg\_ p{margin:0;}#chatgpt-mermaid-\_r_8sg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8sg\_ .label text,#chatgpt-mermaid-\_r_8sg\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ .node rect,#chatgpt-mermaid-\_r_8sg\_ .node circle,#chatgpt-mermaid-\_r_8sg\_ .node ellipse,#chatgpt-mermaid-\_r_8sg\_ .node polygon,#chatgpt-mermaid-\_r_8sg\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .rough-node .label text,#chatgpt-mermaid-\_r_8sg\_ .node .label text,#chatgpt-mermaid-\_r_8sg\_ .image-shape .label,#chatgpt-mermaid-\_r_8sg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8sg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .rough-node .label,#chatgpt-mermaid-\_r_8sg\_ .node .label,#chatgpt-mermaid-\_r_8sg\_ .image-shape .label,#chatgpt-mermaid-\_r_8sg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8sg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8sg\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8sg\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8sg\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8sg\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8sg\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8sg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8sg\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8sg\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8sg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8sg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8sg\_ .icon-shape,#chatgpt-mermaid-\_r_8sg\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8sg\_ .icon-shape p,#chatgpt-mermaid-\_r_8sg\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8sg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8sg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8sg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8sg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8sg\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8sg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8sg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8sg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8sg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8sg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8sg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8sg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8sg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8sg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8sg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8sg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .node rect,#chatgpt-mermaid-\_r_8sg\_ .node circle,#chatgpt-mermaid-\_r_8sg\_ .node ellipse,#chatgpt-mermaid-\_r_8sg\_ .node polygon,#chatgpt-mermaid-\_r_8sg\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8sg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8sg\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8sg\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8sg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8sg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Optimizer traceWhy this plan was selectedEXPLAINWhat plan was selectedEXPLAIN ANALYZEHow the selected planactually executedPerformance SchemaHow the workload consumedtime and resourcesRoot-cause investigation

Example:

```
Trace:
    Selected index because estimated rows = 300.

EXPLAIN ANALYZE:
    Actual rows = 150,000.

Performance Schema:
    Query family dominates recent statement duration.

Conclusion:
    Investigate cardinality estimation and resulting access-path cost.
```

The optimizer made a decision based on its available estimates.

The actual plan establishes whether those estimates were accurate.

# **18. Cross-engine wait-event analysis**

This is where Lessons 11–16 become practical production troubleshooting.

A database request may spend time:

```
Executing on CPU
Waiting for CPU
Waiting for I/O
Waiting for a lock
Waiting for memory
Waiting for workers
Waiting for network/client activity
Waiting for an external dependency
```

The correct optimization depends on which condition dominates.

## **18.1 Request execution states**

## **18.2 Cross-engine wait mapping**

| Resource                 | SQL Server evidence                  | PostgreSQL evidence                              | MySQL evidence                                       |
| ------------------------ | ------------------------------------ | ------------------------------------------------ | ---------------------------------------------------- |
| CPU pressure             | SOS_SCHEDULER_YIELD, runnable queues | Active backends, OS CPU/run queue                | Statement workload, OS CPU/run queue                 |
| Data-file I/O            | PAGEIOLATCH\_\*                      | IO / DataFileRead and related events             | File I/O instrumentation                             |
| Transaction log          | WRITELOG                             | WALWrite, WALSync and applicable statistics      | Redo/binlog file and synchronization activity        |
| Row/key locking          | LCK_M\_\*                            | Lock / transactionid or tuple                    | data_lock_waits                                      |
| Internal page contention | PAGELATCH\_\*                        | LWLock / BufferContent and related waits         | InnoDB synchronization instrumentation               |
| Memory workspace         | RESOURCE_SEMAPHORE                   | Memory-intensive statements, temp I/O, OS memory | Memory instruments and internal temporary processing |
| Worker exhaustion        | THREADPOOL                           | Connection/process limits and OS scheduling      | Thread/connection capacity indicators                |
| Client/network           | ASYNC_NETWORK_IO                     | Client / ClientWrite or ClientRead               | Socket waits and connection state                    |

These are approximate diagnostic correspondences, not equivalent internal algorithms.

## **18.3 Resource versus signal waits in SQL Server**

SQL Server wait statistics distinguish accumulated signal-wait time from total wait time.

Conceptually:

```
Task requests resource
        ↓
Task waits for resource
        ↓
Resource becomes available
        ↓
Task is runnable
        ↓
Scheduler allows execution
```

Resource-wait duration:

\\[ \text{Resource wait}= \text{Total wait}-\text{Signal wait} \\]

Suppose:

```
Total accumulated wait: 100,000 ms
Signal wait:             35,000 ms
```

Resource wait:

\\[ 100000-35000=65000\text{ ms} \\]

Signal-wait share:

\\[ 35000/100000=35\\% \\]

This is a useful pressure indicator, but no single universal signal-wait percentage proves CPU saturation.

Correlate with runnable queues, CPU consumption and throughput.

## **18.4 MySQL global wait summary**

```
SELECT
    EVENT_NAME,

    COUNT_STAR,

    SUM_TIMER_WAIT / 1e12
        AS total_wait_seconds,

    AVG_TIMER_WAIT / 1e9
        AS avg_wait_ms

FROM performance_schema
    .events_waits_summary_global_by_event_name

WHERE COUNT_STAR > 0

  AND EVENT_NAME LIKE 'wait/%'

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 30;
```

Use two snapshots to analyze the incident interval.

Separate idle or expected background activity from waits associated with the affected foreground workload.

## **18.5 Wait statistics are not root causes**

Consider SQL Server `PAGEIOLATCH_SH`.

Possible causal explanations include:

```
Storage device slowdown
Insufficient buffer cache for active working set
Large table scans
A newly regressed execution plan
Unexpected reporting workload
Higher transaction volume
Data distribution changes
```

Buying faster storage may reduce symptoms, but eliminating an unnecessary scan could reduce the demand itself.

Always distinguish the resource being waited on from the reason the workload requires that resource.

# **19. CPU saturation and scheduler diagnostics**

CPU problems must be analyzed from both the operating-system perspective and the database-workload perspective.

## **19.1 CPU demand versus CPU utilization**

CPU utilization describes how busy the available processing capacity is.

CPU demand describes how much computation the offered workload requires.

Suppose a database has 16 available logical CPU scheduling contexts.

```
Offered workload: 4,000 queries/sec
CPU per query: 5 ms
```

CPU demand:

\\[ 4000\times0.005=20 \\]

Twenty CPU-core equivalents of work are being offered to sixteen scheduling contexts.

Under this simplified capacity model, demand exceeds available processing capacity.

Possible consequences:

```
Runnable queues grow
Latency increases
Throughput reaches a plateau
Timeouts and retries increase
Connection occupancy grows
```

Actual capacity also depends on hardware topology, SMT, CPU limits, engine synchronization and workload characteristics.

## **19.2 CPU utilization from process counters**

Suppose the database process consumes 480 CPU-seconds during a 60-second measurement interval.

On a machine with 16 available CPUs:

\\[ \text{CPU utilization} = \frac{480}{60\times16}\times100 =50\\% \\]

Average CPU-core consumption:

\\[ 480/60=8 \\]

This is different from one process's CPU display being shown as 800% by some operating-system utilities.

Normalize the metric before comparing platforms.

## **19.3 SQL Server CPU investigation**

First inspect:

```
SELECT
    scheduler_id,

    runnable_tasks_count,

    current_tasks_count,

    active_workers_count,

    work_queue_count

FROM sys.dm_os_schedulers

WHERE status = 'VISIBLE ONLINE';
```

Then capture recent wait deltas.

Investigate:

```
SOS_SCHEDULER_YIELD
THREADPOOL
Parallelism-related waits
Relevant signal-wait accumulation
```

Next use Query Store or cached statement statistics to identify the SQL families responsible for CPU demand.

## **19.4 PostgreSQL CPU investigation**

PostgreSQL ordinarily uses a process-oriented backend architecture.

Inspect active backends:

```
SELECT
    pid,

    application_name,

    state,

    wait_event_type,

    wait_event,

    query_start,

    LEFT(query, 300) AS query_text

FROM pg_stat_activity

WHERE state = 'active'

ORDER BY query_start;
```

On Linux, correlate with:

```
mpstat -P ALL 1
```

```
pidstat -u -w 1
```

```
vmstat 1
```

These commands require the relevant operating-system utilities to be installed.

Use PostgreSQL backend PIDs to correlate process CPU usage with database activity.

## **19.5 MySQL CPU investigation**

Start with:

```
SHOW GLOBAL STATUS LIKE 'Threads_running';
```

Then:

```
SELECT
    THREAD_ID,

    THREAD_OS_ID,

    PROCESSLIST_ID,

    PROCESSLIST_USER,

    PROCESSLIST_STATE,

    PROCESSLIST_INFO

FROM performance_schema.threads

WHERE TYPE = 'FOREGROUND';
```

Where OS thread identification is available, correlate `THREAD_OS_ID` with process/thread-level operating-system measurements.

Use statement summaries to rank candidate workloads by elapsed time, examined rows and other available resource measurements.

## **19.6 CPU versus elapsed time interpretation**

| CPU      | Elapsed  | Candidate explanation                        |
| -------- | -------- | -------------------------------------------- |
| 10 ms    | 12 ms    | Mostly computational execution               |
| 10 ms    | 5,000 ms | Waiting, client behavior or scheduling delay |
| 8,000 ms | 2,000 ms | Significant cumulative parallel CPU work     |
| 2,000 ms | 2,500 ms | CPU-heavy execution with additional delay    |

These are illustrative interpretations.

Do not simply subtract total parallel CPU time from elapsed time to calculate wait time. Multiple workers can consume CPU simultaneously.

## **19.7 CPU root-cause tree**

\#chatgpt-mermaid-\_r_8up\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8up\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8up\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8up\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8up\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8up\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8up\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8up\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8up\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8up\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8up\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8up\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8up\_ p{margin:0;}#chatgpt-mermaid-\_r_8up\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8up\_ .label text,#chatgpt-mermaid-\_r_8up\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ .node rect,#chatgpt-mermaid-\_r_8up\_ .node circle,#chatgpt-mermaid-\_r_8up\_ .node ellipse,#chatgpt-mermaid-\_r_8up\_ .node polygon,#chatgpt-mermaid-\_r_8up\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .rough-node .label text,#chatgpt-mermaid-\_r_8up\_ .node .label text,#chatgpt-mermaid-\_r_8up\_ .image-shape .label,#chatgpt-mermaid-\_r_8up\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8up\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .rough-node .label,#chatgpt-mermaid-\_r_8up\_ .node .label,#chatgpt-mermaid-\_r_8up\_ .image-shape .label,#chatgpt-mermaid-\_r_8up\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8up\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8up\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8up\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8up\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8up\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8up\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8up\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8up\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8up\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8up\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8up\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8up\_ .icon-shape,#chatgpt-mermaid-\_r_8up\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8up\_ .icon-shape p,#chatgpt-mermaid-\_r_8up\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8up\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8up\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8up\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8up\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8up\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8up\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8up\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8up\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8up\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8up\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8up\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8up\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8up\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8up\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8up\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8up\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .node rect,#chatgpt-mermaid-\_r_8up\_ .node circle,#chatgpt-mermaid-\_r_8up\_ .node ellipse,#chatgpt-mermaid-\_r_8up\_ .node polygon,#chatgpt-mermaid-\_r_8up\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8up\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8up\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8up\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8up\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8up\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}High CPUSustained runnablepressure?Identify dominant workloadfamiliesCheck localized hot cores ortransient peaksWork per executionincreased?Compare plans, estimatesand access pathsInvestigate executionfrequency and workloadgrowthReduce unnecessarycomputationCapacity, batching orworkload redesignInspect scheduling, skew andsynchronizationYesNoYesNo

# **20. Memory pressure and disk spills**

Memory-related incidents can involve several different mechanisms.

Treating every memory problem as insufficient RAM is a common mistake.

## **20.1 Distinguish memory categories**

| Category                  | Example                                                               |
| ------------------------- | --------------------------------------------------------------------- |
| Data cache                | SQL Server buffer pool, PostgreSQL shared_buffers, InnoDB buffer pool |
| Query workspace           | Sorts, hashes, aggregates                                             |
| Connection/session memory | Per-session execution and state                                       |
| Plan/metadata cache       | Compiled plans and metadata                                           |
| Transaction history       | Row versions and undo-related structures                              |
| Operating-system memory   | Filesystem cache and other processes                                  |

A query can spill because its workspace is too small even when the operating system has available memory.

Conversely, increasing per-query memory can worsen system-wide pressure.

## **20.2 SQL Server memory grant pipeline**

\#chatgpt-mermaid-\_r_8uq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8uq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8uq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8uq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8uq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8uq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8uq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8uq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8uq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8uq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8uq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8uq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8uq\_ p{margin:0;}#chatgpt-mermaid-\_r_8uq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8uq\_ .label text,#chatgpt-mermaid-\_r_8uq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ .node rect,#chatgpt-mermaid-\_r_8uq\_ .node circle,#chatgpt-mermaid-\_r_8uq\_ .node ellipse,#chatgpt-mermaid-\_r_8uq\_ .node polygon,#chatgpt-mermaid-\_r_8uq\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .rough-node .label text,#chatgpt-mermaid-\_r_8uq\_ .node .label text,#chatgpt-mermaid-\_r_8uq\_ .image-shape .label,#chatgpt-mermaid-\_r_8uq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8uq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .rough-node .label,#chatgpt-mermaid-\_r_8uq\_ .node .label,#chatgpt-mermaid-\_r_8uq\_ .image-shape .label,#chatgpt-mermaid-\_r_8uq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8uq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8uq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8uq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8uq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8uq\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8uq\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8uq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8uq\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_8uq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8uq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8uq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8uq\_ .icon-shape,#chatgpt-mermaid-\_r_8uq\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_8uq\_ .icon-shape p,#chatgpt-mermaid-\_r_8uq\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_8uq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8uq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_8uq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8uq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8uq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8uq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8uq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8uq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8uq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8uq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8uq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8uq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .node rect,#chatgpt-mermaid-\_r_8uq\_ .node circle,#chatgpt-mermaid-\_r_8uq\_ .node ellipse,#chatgpt-mermaid-\_r_8uq\_ .node polygon,#chatgpt-mermaid-\_r_8uq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8uq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8uq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8uq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8uq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8uq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Compile queryEstimate cardinality and rowwidthEstimate sort/hashworkspaceRequest execution memorygrantGrant available?RESOURCE_SEMAPHOREwaitExecute operatorsWorkspace sufficient?Applicable disk spillIn-memory processingRelease grantNoYesNoYes

## **20.3 SQL Server current memory grants**

```
SELECT
    mg.session_id,

    mg.request_id,

    mg.dop,

    mg.requested_memory_kb,

    mg.required_memory_kb,

    mg.granted_memory_kb,

    mg.used_memory_kb,

    mg.max_used_memory_kb,

    mg.wait_time_ms,

    mg.grant_time,

    t.text AS sql_text

FROM sys.dm_exec_query_memory_grants mg

OUTER APPLY sys.dm_exec_sql_text
(
    mg.sql_handle
) t

ORDER BY mg.requested_memory_kb DESC;
```

Look for:

```
Grant requested but not yet granted
Large grants with comparatively small maximum usage
Many concurrent memory-intensive queries
Small grants relative to actual operator input
```

The actual execution plan provides additional information such as memory-grant properties and applicable spill warnings.

## **20.4 Memory grant concurrency calculation**

Suppose a workload has 4 GiB available in a modeled execution-workspace budget.

Each query requests 512 MiB.

\\[ 4096/512=8 \\]

At most eight such grants fit simultaneously under this simple model.

If a relational rewrite reduces each request to 128 MiB:

\\[ 4096/128=32 \\]

The modeled workspace concurrency increases fourfold.

Actual SQL Server grant management includes different resource pools, minimum/desired grants, concurrency limits and engine policies.

## **20.5 Interactive workspace pressure model**

### **Query workspace concurrency calculator**

Modeled workspace budget

**4 GiB**

Requested memory per query

**512 MiB**

Concurrent memory-intensive queries

**24**

Full grants that fit

# **8**

Queries exceeding full-grant capacity

# **16**

Total requested workspace

# **12.00 GiB**

Conceptual fixed-grant model. Actual engines can reduce grants, queue requests, allocate workspace per operator or apply other policies.

## **20.6 PostgreSQL work_mem and concurrent operations**

Recall that `work_mem` is not a single fixed memory allocation for the entire PostgreSQL server or even the entire query.

Multiple eligible sort/hash operations can consume memory independently. Parallel workers may introduce further allocations. Hash operations can use an applicable `hash_mem_multiplier`.

Illustrative workload:

```
Concurrent queries: 40
Active sorts/query: 2
work_mem: 64 MiB
```

Potential modeled workspace:

\\[ 40\times2\times64=5120\text{ MiB} \\]

Approximately 5 GiB, excluding hash multipliers, parallel workers, shared buffers, sessions and other allocations.

## **20.7 PostgreSQL spill evidence**

```
EXPLAIN
(
    ANALYZE,
    BUFFERS,
    SETTINGS
)

SELECT
    user_id,

    SUM(total_amount)

FROM orders

GROUP BY user_id

ORDER BY SUM(total_amount) DESC;
```

Illustrative output:

```
Sort
  Sort Method: external merge
  Disk: 420000kB

  -> HashAggregate
       Batches: 17
       Memory Usage: 65536kB
       Disk Usage: 180000kB

       -> Seq Scan on orders
```

Investigate actual input cardinality, number of groups, row width, memory settings and whether an earlier relational reduction is possible.

A disk-based sort or hash aggregate is not always avoidable or uneconomical to eliminate.

## **20.8 MySQL temporary-memory investigation**

Relevant settings include:

```
SHOW VARIABLES LIKE 'sort_buffer_size';

SHOW VARIABLES LIKE 'join_buffer_size';

SHOW VARIABLES LIKE 'tmp_table_size';

SHOW VARIABLES LIKE 'temptable_max_ram';

SHOW VARIABLES LIKE 'temptable_max_mmap';

SHOW VARIABLES LIKE 'innodb_buffer_pool_size';
```

Inspect current and cumulative memory instrumentation:

```
SELECT
    EVENT_NAME,

    CURRENT_NUMBER_OF_BYTES_USED,

    HIGH_NUMBER_OF_BYTES_USED

FROM performance_schema
    .memory_summary_global_by_event_name

ORDER BY CURRENT_NUMBER_OF_BYTES_USED DESC

LIMIT 20;
```

A high temporary-table count, filesort or sort-merge-pass count should lead to a plan investigation.

`Using filesort` does not prove that sorting occurred on disk.

`Created_tmp_disk_tables` also does not capture every possible form of temporary storage used by MySQL's internal TempTable mechanisms.

## **20.9 Memory optimization order**

Prefer this investigative order:

```
Reduce unnecessary intermediate records
        ↓
Reduce unnecessary row width
        ↓
Improve estimates and access paths
        ↓
Eliminate avoidable sorts and hashes
        ↓
Review concurrency and workload isolation
        ↓
Adjust memory settings with measured capacity evidence
```

This preserves the distinction between reducing resource demand and increasing resource supply.

# **21. Disk I/O and storage bottlenecks**

A storage investigation requires three independent measurements:

- I/O operations per second.
- Transferred bytes per second.
- I/O operation duration.

None of these is sufficient alone.

## **21.1 Important formulas**

\\[ IOPS=\frac{\Delta\text{I/O operations}}{\Delta t} \\]

\\[ \text{Throughput}= \frac{\Delta\text{bytes}}{\Delta t} \\]

\\[ \text{Average I/O latency}= \frac{\Delta\text{I/O time}}{\Delta\text{operations}} \\]

Using Little's Law for an appropriately defined stable I/O subsystem:

\\[ \text{Average outstanding I/O} \approx IOPS\times\text{Mean I/O time} \\]

## **21.2 Worked storage example**

Suppose:

```
Read IOPS = 5,000
Average read request = 16 KiB
Average read latency = 4 ms
```

Throughput:

\\[ 5000\times16384/1048576 =78.125\text{ MiB/s} \\]

Approximate average outstanding reads:

\\[ 5000\times0.004=20 \\]

You can have high latency at low throughput if small random I/O requests saturate an operations-limited storage path.

You can also have high throughput at relatively low IOPS when reading large sequential blocks.

## **21.3 Interactive storage calculator**

### **Storage IOPS, throughput and concurrency**

I/O operations per second

**5,000**

Average request size

**16 KiB**

Average operation duration

**4 ms**

Modeled throughput

# **78.13**

MiB/s

Average outstanding I/O

# **20.0**

Operations

Little's Law approximation for the same stable measurement boundary. Outstanding I/O includes operations being serviced and potentially queued, depending on the latency definition.

## **21.4 SQL Server database-file latency**

```
SELECT
    DB_NAME(v.database_id)
        AS database_name,

    mf.name AS logical_file_name,

    mf.type_desc,

    mf.physical_name,

    v.num_of_reads,

    v.num_of_bytes_read,

    v.io_stall_read_ms,

    v.num_of_writes,

    v.num_of_bytes_written,

    v.io_stall_write_ms,

    1.0 * v.io_stall_read_ms

        / NULLIF(v.num_of_reads, 0)
        AS lifetime_avg_read_ms,

    1.0 * v.io_stall_write_ms

        / NULLIF(v.num_of_writes, 0)
        AS lifetime_avg_write_ms

FROM sys.dm_io_virtual_file_stats
(
    NULL,
    NULL
) v

JOIN sys.master_files mf

    ON mf.database_id = v.database_id

   AND mf.file_id = v.file_id

ORDER BY v.io_stall_read_ms DESC;
```

These cumulative averages describe the relevant counter lifetime.

For incident analysis, capture two snapshots and calculate differences in operations, bytes and stall time.

Microsoft's I/O troubleshooting guidance explains how to combine file-level evidence with waits and operating-system measurements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **21.5 PostgreSQL relation and I/O evidence**

For table-level access:

```
SELECT
    relname,

    heap_blks_read,

    heap_blks_hit,

    idx_blks_read,

    idx_blks_hit,

    toast_blks_read,

    toast_blks_hit

FROM pg_statio_user_tables

ORDER BY heap_blks_read DESC;
```

For workload attribution, combine with:

```
pg_stat_io
pg_stat_statements
EXPLAIN ANALYZE BUFFERS
Operating-system I/O statistics
```

A PostgreSQL shared-buffer miss can still be supplied by the operating-system cache.

Do not equate every shared-buffer read with a physical storage-device read.

## **21.6 MySQL file I/O summary**

```
SELECT
    FILE_NAME,

    EVENT_NAME,

    COUNT_READ,

    SUM_NUMBER_OF_BYTES_READ,

    SUM_TIMER_READ / 1e12
        AS total_read_seconds,

    SUM_TIMER_READ

        / NULLIF(COUNT_READ, 0)

        / 1e9
        AS avg_read_ms,

    COUNT_WRITE,

    SUM_NUMBER_OF_BYTES_WRITE,

    SUM_TIMER_WRITE

        / NULLIF(COUNT_WRITE, 0)

        / 1e9
        AS avg_write_ms

FROM performance_schema
    .file_summary_by_instance

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 20;
```

Again, calculate interval deltas for incident diagnosis.

## **21.7 Why cache-hit ratio alone is insufficient**

Suppose:

| Workload | Logical accesses/sec | Cache-hit ratio | Misses/sec |
| -------- | -------------------- | --------------- | ---------- |
| A        | 1,000,000            | 99%             | 10,000     |
| B        | 100,000              | 95%             | 5,000      |

Workload A has the better cache-hit ratio but twice as many modeled misses.

Cache-hit ratios do not establish whether the storage subsystem can service the miss population efficiently.

Measure absolute demand as well.

# **22. Transaction-log and commit-latency bottlenecks**

This section connects observability to the logging and durability mechanisms from Lessons 13 and 16.

## **22.1 Commit path**

\#chatgpt-mermaid-\_r_90m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_90m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_90m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_90m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_90m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_90m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_90m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_90m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_90m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_90m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_90m\_ p{margin:0;}#chatgpt-mermaid-\_r_90m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_90m\_ .label text,#chatgpt-mermaid-\_r_90m\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ .node rect,#chatgpt-mermaid-\_r_90m\_ .node circle,#chatgpt-mermaid-\_r_90m\_ .node ellipse,#chatgpt-mermaid-\_r_90m\_ .node polygon,#chatgpt-mermaid-\_r_90m\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .rough-node .label text,#chatgpt-mermaid-\_r_90m\_ .node .label text,#chatgpt-mermaid-\_r_90m\_ .image-shape .label,#chatgpt-mermaid-\_r_90m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_90m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .rough-node .label,#chatgpt-mermaid-\_r_90m\_ .node .label,#chatgpt-mermaid-\_r_90m\_ .image-shape .label,#chatgpt-mermaid-\_r_90m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_90m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_90m\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90m\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90m\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_90m\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_90m\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_90m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_90m\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_90m\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_90m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_90m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_90m\_ .icon-shape,#chatgpt-mermaid-\_r_90m\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_90m\_ .icon-shape p,#chatgpt-mermaid-\_r_90m\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_90m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_90m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_90m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_90m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_90m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_90m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_90m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_90m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_90m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_90m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_90m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_90m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_90m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_90m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_90m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .node rect,#chatgpt-mermaid-\_r_90m\_ .node circle,#chatgpt-mermaid-\_r_90m\_ .node ellipse,#chatgpt-mermaid-\_r_90m\_ .node polygon,#chatgpt-mermaid-\_r_90m\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_90m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_90m\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_90m\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_90m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_90m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Execute transactionmodificationsGenerate log / WAL / redorecordsCommit requestApplicable commitcoordinationDurable flush / synchronousreplication if requiredCommit acknowledgment

A transaction can perform very little data-access work and still experience substantial latency waiting for durability.

## **22.2 Group commit calculation**

Suppose a durable log flush takes 2 ms.

Without any grouping or overlapping commit benefit, a serialized flush path could support:

\\[ 1000/2=500\text{ flushes/sec} \\]

If each flush makes an average of 20 transactions durable:

\\[ 500\times20=10000\text{ commits/sec} \\]

This is a simplified upper-capacity model.

Actual group-commit size, CPU, log bandwidth, transaction arrival patterns and storage behavior affect realized throughput and latency.

## **22.3 SQL Server log bottleneck**

Look for:

```
WRITELOG
Log-file write latency
Log bytes flushed/sec
Log flushes/sec
Log flush wait statistics
HADR_SYNC_COMMIT where applicable
```

Inspect log-file measurements:

```
SELECT
    DB_NAME(v.database_id) AS database_name,

    mf.name AS log_file,

    v.num_of_writes,

    v.num_of_bytes_written,

    v.io_stall_write_ms,

    1.0 * v.io_stall_write_ms

        / NULLIF(v.num_of_writes, 0)
        AS avg_log_write_ms

FROM sys.dm_io_virtual_file_stats
(
    NULL,
    NULL
) v

JOIN sys.master_files mf

    ON mf.database_id = v.database_id

   AND mf.file_id = v.file_id

WHERE mf.type_desc = 'LOG';
```

Inspect log space:

```
SELECT
    total_log_size_in_bytes,

    used_log_space_in_bytes,

    used_log_space_in_percent,

    log_space_in_bytes_since_last_backup

FROM sys.dm_db_log_space_usage;
```

Log capacity, log retention and commit latency are distinct problems.

A large log file does not inherently imply slow log flushes.

## **22.4 PostgreSQL WAL evidence**

PostgreSQL 18:

```
SELECT
    wal_records,

    wal_fpi,

    wal_bytes,

    wal_buffers_full,

    stats_reset

FROM pg_stat_wal;
```

For applicable WAL I/O statistics:

```
SELECT
    backend_type,

    object,

    context,

    writes,

    write_bytes,

    write_time,

    fsyncs,

    fsync_time

FROM pg_stat_io

WHERE object = 'wal';
```

Correlate with current waits:

```
SELECT
    pid,

    state,

    wait_event_type,

    wait_event,

    LEFT(query, 300)

FROM pg_stat_activity

WHERE wait_event IN
(
    'WALWrite',
    'WALSync',
    'SyncRep'
);
```

WAL statistics view fields differ across PostgreSQL versions. In PostgreSQL 18, applicable WAL I/O information is available through pg_stat_io.

Check the relevant I/O timing configuration and statistics-reset boundaries.

## **22.5 MySQL InnoDB redo and binary log**

```
SELECT
    VARIABLE_NAME,

    VARIABLE_VALUE

FROM performance_schema.global_status

WHERE VARIABLE_NAME IN
(
    'Innodb_log_waits',

    'Innodb_os_log_written',

    'Innodb_log_write_requests',

    'Innodb_log_writes',

    'Innodb_buffer_pool_wait_free'
);
```

Inspect durability configuration:

```
SHOW VARIABLES LIKE
    'innodb_flush_log_at_trx_commit';

SHOW VARIABLES LIKE
    'sync_binlog';
```

The redo log and binary log can both affect the commit path when binary logging is enabled.

Use file instrumentation and InnoDB status to distinguish log-buffer pressure, redo-related waits, binary-log synchronization and storage latency.

## **22.6 Financial durability anti-pattern**

A payment database is experiencing high commit latency.

An unsafe response is to disable durability guarantees without understanding the resulting failure behavior.

For example, changes to delayed durability, PostgreSQL `synchronous_commit`, or MySQL redo/binlog flush settings can change whether an acknowledged transaction survives certain failures.

For financial systems, evaluate:

```
Recovery Point Objective (RPO)
Acknowledged payment guarantees
Replication and failover semantics
Power-loss behavior
Infrastructure durability
Regulatory and accounting requirements
```

Preserving financial correctness takes precedence over a benchmark throughput increase.

# **23. Connection-pool exhaustion**

Connection-pool exhaustion is often an application symptom of a database problem rather than the original database bottleneck.

## **23.1 Pool architecture**

When database service time rises, connections remain occupied for longer. Requests can queue before they even reach the database.

## **23.2 Little's Law applied to connection pools**

Normal workload:

```
Arrival rate: 1,000 requests/sec
Average connection hold time: 20 ms
```

Required average connection occupancy:

\\[ 1000\times0.020=20 \\]

During an incident:

```
Average connection hold time: 500 ms
```

Modeled occupancy:

\\[ 1000\times0.5=500 \\]

If the connection pool has only 100 connections, the original offered arrival rate cannot be sustained under these assumptions.

The theoretical closed-loop capacity of those 100 connections at a 500 ms hold time is:

\\[ 100/0.5=200\text{ requests/sec} \\]

## **23.3 Interactive connection-pool model**

### **Connection-pool saturation simulator**

Offered database requests/sec

**1,000**

Average connection hold time

**500 ms**

Pool size

**100 connections**

Modeled required connections

# **500.0**

Idealized pool throughput ceiling

# **200**

Requests/sec

Demand relative to connection capacity

**500.0%**

Assumes one connection per active database request, a stable average hold time and no other bottleneck. Increasing concurrency can itself increase hold time.

## **23.4 Why increasing pool size can worsen the incident**

Original causal chain:

```
Blocking increases transaction duration
    ↓
Connections remain occupied
    ↓
Pool becomes exhausted
```

Increasing pool size may permit more blocked transactions to enter the database.

```
More concurrent requests
    ↓
More lock waiters and memory demand
    ↓
More scheduling pressure
    ↓
Longer transaction duration
    ↓
Pool becomes exhausted again
```

The correct initial question is:

> Why are connections being held longer than normal?

## **23.5 Application metrics to collect**

| Metric                         | Purpose                                   |
| ------------------------------ | ----------------------------------------- |
| Pool maximum size              | Capacity                                  |
| Active/in-use connections      | Occupancy                                 |
| Idle connections               | Unused capacity                           |
| Pending acquisition requests   | Queue pressure                            |
| Connection acquisition latency | Time spent before database access         |
| Connection hold duration       | Resource occupancy                        |
| Acquisition timeout count      | Pool-level failures                       |
| Transaction duration           | Database/business critical-section length |
| Connection creation rate       | Churn or lifecycle problems               |

## **23.6 Cross-engine connection diagnostics**

SQL Server:

```
SELECT
    status,

    COUNT(*) AS session_count,

    SUM(open_transaction_count)
        AS open_transactions

FROM sys.dm_exec_sessions

WHERE is_user_process = 1

GROUP BY status;
```

PostgreSQL:

```
SELECT
    state,

    wait_event_type,

    COUNT(*)

FROM pg_stat_activity

WHERE backend_type = 'client backend'

GROUP BY
    state,
    wait_event_type

ORDER BY COUNT(*) DESC;
```

MySQL:

```
SELECT
    VARIABLE_NAME,

    VARIABLE_VALUE

FROM performance_schema.global_status

WHERE VARIABLE_NAME IN
(
    'Threads_connected',

    'Threads_running',

    'Max_used_connections',

    'Connection_errors_max_connections',

    'Aborted_connects'
);
```

Database session counts will not necessarily reveal requests still waiting in the application's connection-acquisition queue.

Collect telemetry from both layers.

# **24. Blocking chains and deadlocks**

Recall from Lesson 16 that blocking and deadlocks are different phenomena.

In production, a single root blocker can affect hundreds of requests without creating a deadlock cycle.

## **24.1 Blocking-chain architecture**

## **24.2 SQL Server root-blocker investigation**

```
SELECT
    r.session_id AS waiting_session,

    r.blocking_session_id,

    r.wait_type,

    r.wait_time,

    r.wait_resource,

    b.status AS blocker_status,

    b.open_transaction_count
        AS blocker_open_transactions,

    b.host_name AS blocker_host,

    b.program_name AS blocker_application,

    ib.event_info AS blocker_input_buffer

FROM sys.dm_exec_requests r

LEFT JOIN sys.dm_exec_sessions b

    ON b.session_id =
       r.blocking_session_id

OUTER APPLY sys.dm_exec_input_buffer
(
    CASE

        WHEN b.session_id IS NOT NULL

        THEN b.session_id

    END,

    NULL
) ib

WHERE r.blocking_session_id > 0

ORDER BY r.wait_time DESC;
```

This identifies positive session-based blockers, including sessions that may have no active request.

Other special blocking-session identifiers need separate interpretation.

The input buffer may show the latest submitted batch, not the complete transaction history.

## **24.3 Find transaction age for blockers**

```
SELECT
    st.session_id,

    at.transaction_id,

    at.transaction_begin_time,

    DATEDIFF
    (
        SECOND,

        at.transaction_begin_time,

        SYSDATETIME()
    )
        AS transaction_age_seconds,

    s.status,

    s.open_transaction_count,

    s.host_name,

    s.program_name

FROM sys.dm_tran_session_transactions st

JOIN sys.dm_tran_active_transactions at

    ON at.transaction_id = st.transaction_id

JOIN sys.dm_exec_sessions s

    ON s.session_id = st.session_id

WHERE s.is_user_process = 1

ORDER BY at.transaction_begin_time;
```

A transaction that began fifteen minutes ago may have executed its last UPDATE fourteen minutes ago.

The root cause could be:

```
Missing COMMIT or ROLLBACK
Application exception handling
External API call inside transaction
Connection-pool cleanup defect
Human interaction inside transaction
Unexpected long-running batch
```

## **24.4 PostgreSQL blocking relationships**

```
SELECT
    waiting.pid AS waiting_pid,

    blocker.pid AS blocking_pid,

    waiting.wait_event_type,

    waiting.wait_event,

    clock_timestamp() - waiting.query_start
        AS waiting_query_age,

    blocker.state
        AS blocker_state,

    blocker.xact_start
        AS blocker_transaction_start,

    LEFT(waiting.query, 300)
        AS waiting_query,

    LEFT(blocker.query, 300)
        AS blocking_session_last_query

FROM pg_stat_activity waiting

CROSS JOIN LATERAL
    unnest(pg_blocking_pids(waiting.pid))
    AS p(blocking_pid)

LEFT JOIN pg_stat_activity blocker

    ON blocker.pid = p.blocking_pid;
```

Follow the blocking relationships until the root blocking activity is identified.

A complex chain can contain multiple blockers or prepared-transaction-related conditions.

## **24.5 MySQL blocking relationships**

```
SELECT
    waiting_trx_id,

    waiting_pid,

    waiting_query,

    blocking_trx_id,

    blocking_pid,

    blocking_query,

    locked_table,

    locked_index,

    wait_age_secs

FROM sys.innodb_lock_waits

ORDER BY wait_age_secs DESC;
```

For additional information:

```
SELECT *

FROM information_schema.INNODB_TRX;
```

```
SELECT *

FROM performance_schema.data_lock_waits;
```

```
SHOW ENGINE INNODB STATUS;
```

Inspect the exact index involved in the conflict.

An unexpected index-range lock can indicate that the query used a much broader access path than intended.

## **24.6 Wait-chain versus deadlock investigation**

| Blocking chain                                | Deadlock                                             |
| --------------------------------------------- | ---------------------------------------------------- |
| May resolve naturally                         | Circular conflict requires intervention              |
| Can persist indefinitely without timeout      | Usually resolved through victim selection or timeout |
| Root blocker may be idle                      | Participants wait on one another                     |
| Diagnose current sessions and transaction age | Capture historical deadlock graph                    |
| Often application lifecycle-related           | Often resource-order or access-path-related          |

## **24.7 Incident mitigation caution**

Terminating a blocking session can initiate substantial rollback work.

A session holding many locks may continue to affect other work while its changes are being rolled back.

Before termination, determine:

```
Business operation involved
Transaction age
Modification volume
Recovery implications
Expected application retry behavior
Operational authorization
Alternative mitigations
```

Do not automatically terminate whichever session has the highest wait time. That session is often the victim rather than the cause.

# **25. Plan regressions and parameter sensitivity**

This section connects historical observability with the optimizer mechanisms from Lessons 08–10.

## **25.1 What is a plan regression?**

A plan regression occurs when a different execution plan produces worse performance for a relevant workload than a previous plan.

Potential triggers:

```
Statistics updates
Data growth
Index creation or removal
Schema changes
Compatibility-level changes
Parameter-sensitive compilation
Engine upgrades
Configuration changes
Plan-cache eviction
```

A plan change is not inherently a regression.

It must be evaluated against comparable workloads and parameter populations.

## **25.2 Two different failure mechanisms**

| Mechanism             | Meaning                                                 |
| --------------------- | ------------------------------------------------------- |
| Plan regression       | A new plan is worse for comparable execution inputs     |
| Parameter sensitivity | One plan is unsuitable for another parameter population |

A single physical plan can be excellent for a user with five orders and poor for a user with five million orders.

## **25.3 Worked example: customer order history**

```
SELECT
    order_id,
    total_amount

FROM orders

WHERE user_id = :user_id

  AND status = 'completed';
```

Parameter distribution:

| Parameter class     | Qualifying records |
| ------------------- | ------------------ |
| Ordinary user       | 5                  |
| Large customer      | 10,000             |
| Enterprise customer | 1,000,000          |

Potential physical strategies:

Conceptual access-cost comparison. The real crossover depends on coverage, locality, cache, row width, selectivity and storage.

## **25.4 SQL Server investigation**

Use Query Store to identify the affected query ID and plans.

Inspect:

```
SELECT
    query_id,

    plan_id,

    is_forced_plan,

    count_compiles,

    last_compile_start_time,

    last_execution_time

FROM sys.query_store_plan

WHERE query_id = 815;
```

Then compare representative actual plans.

For a controlled diagnostic experiment:

```
SELECT
    order_id,
    total_amount

FROM dbo.orders

WHERE user_id = @user_id

  AND status = 'completed'

OPTION (RECOMPILE);
```

If recompilation produces very different strategies for different parameter classes, investigate parameter sensitivity.

Depending on the SQL Server version and eligibility, consider:

```
Parameter Sensitive Plan optimization (PSP)
Optional Parameter Plan Optimization (OPPO)
Better statistics
Covering access paths
Specialized statement shapes
Targeted recompilation
Validated Query Store plan forcing or hints
```

Do not globally clear the plan cache simply to investigate one statement.

## **25.5 PostgreSQL generic versus custom plans**

```
PREPARE obs_order_history(BIGINT) AS

SELECT
    order_id,
    total_amount

FROM orders

WHERE user_id = $1

  AND status = 'completed';
```

Generic-plan experiment:

```
SET plan_cache_mode = force_generic_plan;

EXPLAIN
(
    ANALYZE,
    BUFFERS,
    SETTINGS
)

EXECUTE obs_order_history(1001);
```

Custom-plan experiment:

```
SET plan_cache_mode = force_custom_plan;

EXPLAIN
(
    ANALYZE,
    BUFFERS,
    SETTINGS
)

EXECUTE obs_order_history(1001);
```

Repeat for both selective and broad parameters.

Inspect prepared statement information:

```
SELECT
    name,

    statement,

    generic_plans,

    custom_plans

FROM pg_prepared_statements;
```

Cleanup:

```
DEALLOCATE obs_order_history;

RESET plan_cache_mode;
```

This establishes whether plan-cache selection contributes to the observed variability.

It does not justify forcing custom plans globally without considering compilation overhead.

## **25.6 MySQL plan investigation**

MySQL's prepared-statement and optimization architecture differs from SQL Server's cached-plan architecture.

Compare actual iterator behavior across representative values:

```
EXPLAIN ANALYZE

SELECT
    order_id,
    total_amount

FROM orders

WHERE user_id = 1001

  AND status = 'completed';
```

Repeat for a large customer.

Then investigate:

```
SHOW INDEX FROM orders;
```

```
ANALYZE TABLE orders;
```

Perform statistics refresh only in a controlled laboratory or appropriately authorized production change.

Use histograms where relevant:

```
ANALYZE TABLE orders

UPDATE HISTOGRAM ON status

WITH 100 BUCKETS;
```

Histograms on a low-cardinality column may describe its skew, but a single-column histogram does not necessarily capture correlation with `user_id`.

Compare optimizer traces before and after relevant changes.

## **25.7 Distinguish plan cost from runtime interference**

Suppose:

| Metric        | Before | During incident |
| ------------- | ------ | --------------- |
| Plan identity | A      | A               |
| Actual rows   | 100    | 100             |
| Logical reads | 120    | 125             |
| CPU           | 15 ms  | 16 ms           |
| Elapsed       | 20 ms  | 2,000 ms        |

This is not strong evidence of a physical-plan regression.

The more likely investigation areas include:

```
Blocking
Scheduler delay
Storage latency
Client/network delay
Memory or worker admission
```

If CPU and logical reads increased 100-fold alongside a changed plan and comparable parameters, plan regression becomes a stronger hypothesis.

# **26. OpenTelemetry and distributed tracing**

Database performance cannot always be explained using database telemetry alone.

The application may spend most of its time acquiring a connection, making an external call or waiting to consume results.

OpenTelemetry provides a common instrumentation framework for traces, metrics and logs across applications and dependencies.

## **26.1 Distributed trace architecture**

\#chatgpt-mermaid-\_r_96k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_96k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_96k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_96k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_96k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_96k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_96k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_96k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_96k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_96k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_96k\_ p{margin:0;}#chatgpt-mermaid-\_r_96k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_96k\_ .label text,#chatgpt-mermaid-\_r_96k\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ .node rect,#chatgpt-mermaid-\_r_96k\_ .node circle,#chatgpt-mermaid-\_r_96k\_ .node ellipse,#chatgpt-mermaid-\_r_96k\_ .node polygon,#chatgpt-mermaid-\_r_96k\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .rough-node .label text,#chatgpt-mermaid-\_r_96k\_ .node .label text,#chatgpt-mermaid-\_r_96k\_ .image-shape .label,#chatgpt-mermaid-\_r_96k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_96k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .rough-node .label,#chatgpt-mermaid-\_r_96k\_ .node .label,#chatgpt-mermaid-\_r_96k\_ .image-shape .label,#chatgpt-mermaid-\_r_96k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_96k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_96k\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96k\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96k\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_96k\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_96k\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_96k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_96k\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_96k\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_96k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_96k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_96k\_ .icon-shape,#chatgpt-mermaid-\_r_96k\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_96k\_ .icon-shape p,#chatgpt-mermaid-\_r_96k\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_96k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_96k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_96k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_96k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_96k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_96k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_96k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_96k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_96k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_96k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_96k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_96k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_96k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_96k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_96k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .node rect,#chatgpt-mermaid-\_r_96k\_ .node circle,#chatgpt-mermaid-\_r_96k\_ .node ellipse,#chatgpt-mermaid-\_r_96k\_ .node polygon,#chatgpt-mermaid-\_r_96k\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_96k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_96k\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_96k\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_96k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_96k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile banking clientAPI gatewayPayment serviceConnection poolDatabase serverExternal payment providerMessage brokerOpenTelemetry SDKOpenTelemetry CollectorTrace backendMetrics backendLog backend

Database-client instrumentation records application-observed operations.

Native database telemetry provides the complementary server-side execution and resource evidence.

## **26.2 Trace IDs and span IDs**

| Concept         | Purpose                                            |
| --------------- | -------------------------------------------------- |
| Trace ID        | Identifies a distributed request or operation      |
| Span ID         | Identifies an individual timed operation           |
| Parent span     | Establishes a causal relationship within the trace |
| Span attributes | Describe operation context                         |
| Span events     | Record significant events during an operation      |
| Span status     | Describes applicable operation outcome             |

A trace may contain several concurrent branches.

Summing every span's duration can exceed the root request duration.

Analyze the critical path instead.

## **26.3 Example payment trace waterfall**

### **Payment API — illustrative 920 ms trace**

All positions are relative to the beginning of the request.

Connection acquisition

# **600 ms**

Database transaction

# **70 ms**

The database transaction itself occupies only about 7.6% of this request's elapsed time, while acquiring a connection consumes about 65.2%.

Optimizing the SQL statement from 70 ms to 35 ms would save only 35 ms from the illustrated request if nothing else changes.

Investigating connection-pool pressure offers a larger potential improvement.

## **26.4 Database span attributes**

Relevant OpenTelemetry database semantic conventions include:

| Attribute         | Example                                      |
| ----------------- | -------------------------------------------- |
| db.system.name    | postgresql                                   |
| db.namespace      | banking                                      |
| db.operation.name | SELECT                                       |
| db.query.summary  | SELECT accounts                              |
| db.query.text     | Sanitized or appropriately parameterized SQL |
| server.address    | Database endpoint                            |
| server.port       | Database port                                |
| error.type        | Applicable error classification              |

Attribute availability depends on the instrumentation library and semantic-convention version.

The OpenTelemetry database conventions describe the expected span structure and query-related attributes.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry+1



## **26.5 Example Python application instrumentation**

Illustrative setup with SQLAlchemy and an OTLP trace exporter:

```
from sqlalchemy import create_engine, textfrom opentelemetry import tracefrom opentelemetry.sdk.resources import Resourcefrom opentelemetry.sdk.trace import TracerProviderfrom opentelemetry.sdk.trace.export import (    BatchSpanProcessor)from opentelemetry.exporter.otlp.proto.grpc.trace_exporter import (    OTLPSpanExporter)from opentelemetry.instrumentation.sqlalchemy import (    SQLAlchemyInstrumentor)import osresource = Resource.create(    {        "service.name": "payment-service",        "deployment.environment.name": "lab"    })provider = TracerProvider(resource=resource)provider.add_span_processor(    BatchSpanProcessor(        OTLPSpanExporter()    )
```

Measure pool acquisition separately:

```
def get_account_balance(account_id):    with tracer.start_as_current_span(        "account.balance.lookup"    ):        with tracer.start_as_current_span(            "db.connection.acquire"        ):            conn = engine.connect()        try:            return conn.execute(                text(                    """                    SELECT balance                    FROM accounts                    WHERE account_id = :account_id                    """                ),                {"account_id": account_id}            ).scalar_one()        finally:            conn.close()
```

Install compatible packages:

```
pip install sqlalchemy \
  opentelemetry-api \
  opentelemetry-sdk \
  opentelemetry-exporter-otlp \
  opentelemetry-instrumentation-sqlalchemy
```

Also install the appropriate database driver.

Use a configured OTLP collector or trace backend; the example does not include a running collector.

The database URL should be supplied securely rather than embedding credentials in source code.

## **26.6 Correlate client traces with database telemetry**

A practical correlation contract might include:

```
Trace ID
Application operation name
Application instance ID
Database instance/database identity
Normalized SQL fingerprint
Request timestamp
Server session identity where safely available
```

SQL Server session context example:

```
EXEC sys.sp_set_session_context

    @key = N'trace_id',

    @value = @trace_id;
```

This establishes session metadata. It does not automatically make the trace ID appear in Query Store or every Extended Events record.

A compatible collection strategy is still required.

With pooled connections, clear or overwrite request-specific context appropriately to prevent attribution to subsequent requests.

PostgreSQL can use a stable application name:

```
SET application_name = 'payment-service';
```

MySQL supports applicable connection attributes and Performance Schema connection instrumentation.

Use stable, low-cardinality service identities for workload grouping, and separate high-cardinality trace IDs into appropriate trace or log systems.

## **26.7 Sensitive-data protection**

Financial telemetry may expose:

```
Customer identifiers
Payment references
Account numbers
Personal information
SQL parameter values
Authentication material
```

Do not indiscriminately capture SQL parameter values or arbitrary nonparameterized query text.

Use redaction, access control, encryption, retention limits and approved sampling policies.

OpenTelemetry specifically distinguishes query summaries and query text, with attention to sensitivity and cardinality.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry



A trace system should not become an uncontrolled secondary database of customer financial information.

# **27. Correlation and root-cause analysis**

This is the most important analytical discipline in the lesson.

Two metrics increasing at the same time does not prove that one caused the other.

## **27.1 Example incident timeline**

CPU utilization (%)Connection-pool utilization (%)

2040608010009:5510:0010:0510:1010:1510:2010:2510:30

The time series suggests CPU pressure developed before connection-pool exhaustion.

But this is not sufficient to prove CPU caused the incident.

A third factor, such as a plan regression, might explain both symptoms.

## **27.2 Statistical correlation**

Pearson correlation measures the linear association between paired observations.

\\[ r= \frac{ \sum_i(x_i-\bar{x})(y_i-\bar{y}) }{ \sqrt{ \sum_i(x_i-\bar{x})^2 \sum_i(y_i-\bar{y})^2 } } \\]

Interpretation:

| Correlation | Meaning                             |
| ----------- | ----------------------------------- |
| +1          | Perfect positive linear association |
| 0           | No linear association               |
| -1          | Perfect negative linear association |

Drag points

2468102468\\(X\\)\\(Y\\)

Linear correlation is positive (r = 0.98).

NegativeNear zeroPositive

Give feedback

This is useful for investigating relationships such as CPU utilization and query latency, but correlation does not establish causation.

Time-series autocorrelation, common causes, delayed effects, changing workloads and nonlinear saturation can all complicate the interpretation.

## **27.3 Evidence-based causal chain**

Suppose a production deployment occurred at 10:00.

```
10:00 — Schema migration completes.

10:02 — Query Store records a new plan.

10:03 — Query-family logical reads increase 100×.

10:04 — CPU demand rises.

10:06 — Runnable queues grow.

10:08 — Transaction p99 increases.

10:10 — Connection acquisition queues grow.

10:12 — Customer timeouts increase.
```

This is a stronger explanation because it connects several independent observations through an identifiable mechanism.

Still, establish a counterfactual:

```
Restore previous validated plan.
Hold comparable workload conditions.
Measure whether reads, CPU, latency and pool occupancy improve.
```

If they do, the evidence supporting the hypothesis becomes stronger.

## **27.4 Root cause versus trigger versus symptom**

| Category             | Example                                                 |
| -------------------- | ------------------------------------------------------- |
| Root cause           | Incorrect cardinality estimate on correlated attributes |
| Trigger              | Statistics update changes optimizer estimate            |
| Mechanism            | Nested Loop executes excessive repeated lookups         |
| Resource bottleneck  | CPU and buffer-access pressure                          |
| Secondary symptom    | Connection-pool exhaustion                              |
| Customer impact      | Payment timeout                                         |
| Mitigation           | Temporarily force appropriate previous plan             |
| Permanent correction | Improve query shape, statistics and indexes             |

An incident report should distinguish these categories rather than simply stating that high CPU caused slow payments.

## **27.5 Time alignment**

When combining evidence:

```
Application spans: milliseconds
Query Store intervals: 15 minutes
OS CPU metrics: every 10 seconds
Database wait snapshots: every 60 seconds
Deployment logs: event timestamps
```

Do not pretend that all sources have identical temporal precision.

Normalize timestamps to a common timezone, usually UTC for collected telemetry, and present local Singapore time where useful for operational interpretation.

Also distinguish:

```
Event timestamp
Collection timestamp
Aggregation interval
Ingestion timestamp
```

A delayed telemetry ingestion event is not necessarily a delayed database operation.

# **28. Workload benchmarking**

A database benchmark is a controlled experiment designed to answer a performance question.

It is not simply a competition to produce the largest possible TPS number.

## **28.1 Benchmark objectives**

| Objective                        | Measurement                                   |
| -------------------------------- | --------------------------------------------- |
| Determine sustainable throughput | TPS under specified latency/error limits      |
| Compare indexes                  | Reads, CPU, execution plans, write cost       |
| Compare isolation strategies     | Throughput, blocking, retries and correctness |
| Identify saturation              | Throughput curve and latency growth           |
| Evaluate memory configuration    | Spills, grant waits and total memory          |
| Evaluate storage                 | IOPS, throughput and operation latency        |
| Validate incident mitigation     | Comparable before-and-after workload behavior |

## **28.2 Benchmark design pipeline**

\#chatgpt-mermaid-\_r_98b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_98b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_98b\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_98b\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_98b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_98b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_98b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_98b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_98b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98b\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_98b\_ p{margin:0;}#chatgpt-mermaid-\_r_98b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_98b\_ .label text,#chatgpt-mermaid-\_r_98b\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ .node rect,#chatgpt-mermaid-\_r_98b\_ .node circle,#chatgpt-mermaid-\_r_98b\_ .node ellipse,#chatgpt-mermaid-\_r_98b\_ .node polygon,#chatgpt-mermaid-\_r_98b\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .rough-node .label text,#chatgpt-mermaid-\_r_98b\_ .node .label text,#chatgpt-mermaid-\_r_98b\_ .image-shape .label,#chatgpt-mermaid-\_r_98b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_98b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .rough-node .label,#chatgpt-mermaid-\_r_98b\_ .node .label,#chatgpt-mermaid-\_r_98b\_ .image-shape .label,#chatgpt-mermaid-\_r_98b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_98b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_98b\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98b\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98b\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_98b\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_98b\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_98b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_98b\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_98b\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_98b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_98b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_98b\_ .icon-shape,#chatgpt-mermaid-\_r_98b\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_98b\_ .icon-shape p,#chatgpt-mermaid-\_r_98b\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_98b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_98b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_98b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_98b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_98b\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_98b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_98b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_98b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_98b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_98b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_98b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .node rect,#chatgpt-mermaid-\_r_98b\_ .node circle,#chatgpt-mermaid-\_r_98b\_ .node ellipse,#chatgpt-mermaid-\_r_98b\_ .node polygon,#chatgpt-mermaid-\_r_98b\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_98b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_98b\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_98b\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_98b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_98b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Define performanceobjectiveCreate representativedatasetChoose workload andparameter distributionEstablish baselineenvironmentWarm up workloadRun controlled experimentCapture application anddatabase telemetryValidate results andinvariantsRepeat and compare

## **28.3 Closed-loop versus open-loop workloads**

**Closed-loop**

Client submits request

Waits for response

Receives response

Submits next request

Offered throughput can fall automatically as response time rises.

**Rate-controlled arrivals**

Requests arrive at target rate

Requests enter queue

Available workers execute

Measure queue and response time

Better exposes overload when demand does not slow with service latency.

Both are useful.

Closed-loop tests help establish performance at fixed concurrency.

Rate-controlled tests help evaluate a service under an externally imposed demand rate.

## **28.4 Throughput versus latency saturation curve**

Illustrative benchmark:

| Concurrent clients | Throughput | p95 latency | p99 latency |
| ------------------ | ---------- | ----------- | ----------- |
| 1                  | 100 TPS    | 12 ms       | 20 ms       |
| 8                  | 780 TPS    | 15 ms       | 25 ms       |
| 16                 | 1,500 TPS  | 20 ms       | 35 ms       |
| 32                 | 2,750 TPS  | 35 ms       | 65 ms       |
| 64                 | 4,200 TPS  | 70 ms       | 130 ms      |
| 128                | 4,500 TPS  | 220 ms      | 650 ms      |
| 256                | 4,300 TPS  | 800 ms      | 2,500 ms    |

01.5K3K4.5K6K18163264128256

p95p99

0 ms650 ms1.3K ms2K ms2.6K ms18163264128256

The highest throughput occurs at 128 clients.

But if the SLO requires p99 below 200 ms, 64 clients produce the highest throughput among these measured configurations that satisfy the latency target.

This distinction is critical.

## **28.5 Benchmark controls**

Record and preserve:

| Control                          | Reason                               |
| -------------------------------- | ------------------------------------ |
| Engine version and configuration | Optimizer and execution behavior     |
| Available CPU and memory         | Capacity comparison                  |
| Storage configuration            | I/O and durability behavior          |
| Dataset size and skew            | Cardinality and cache behavior       |
| Indexes and statistics           | Physical access paths                |
| Transaction isolation            | Correctness and contention           |
| Durability settings              | Equivalent acknowledgment guarantees |
| Client placement and network     | Round-trip latency                   |
| Workload mix                     | Comparable operation demand          |
| Warm-up and run duration         | Stable measurement                   |
| Retry policy                     | Avoid hidden execution amplification |
| Result correctness               | Exclude invalid performance gains    |

Do not compare one engine with durable commits enabled against another configured for weaker durability and call the result an equivalent database benchmark.

## **28.6 Warm versus cold cache**

A warm-cache test measures a workload after relevant data and metadata have been populated into caches.

A cold-cache test attempts to measure startup or uncached access behavior.

These are different operating conditions.

Important:

- Database buffer-cache clearing does not necessarily clear the operating-system or storage cache.
- Restarting a database changes more than just cache state.
- A warm-cache benchmark may be more representative of steady-state OLTP.
- A larger-than-memory dataset helps study storage-dependent workloads.

Do not clear production caches for benchmarking.

Use an isolated environment.

## **28.7 Benchmark reproducibility**

Suppose three baseline runs produce:

```
1,980 TPS
2,020 TPS
2,000 TPS
```

Mean:

\\[ 2000\ TPS \\]

Three optimized runs:

```
2,480 TPS
2,520 TPS
2,500 TPS
```

Mean:

\\[ 2500\ TPS \\]

Improvement:

\\[ (2500-2000)/2000=25\\% \\]

The result is more convincing than a comparison based on two arbitrarily selected individual runs.

For rigorous capacity work, collect enough repeated trials and preserve the raw measurement distributions.

# **29. PostgreSQL benchmarking with pgbench**

`pgbench` is PostgreSQL's native benchmark utility.

It supports a built-in transaction workload and custom SQL scripts.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **29.1 Initialize a benchmark database**

Create a dedicated database:

```
createdb pgbench_lab
```

Initialize:

```
pgbench -i -s 100 pgbench_lab
```

At scale factor 100, the standard initialization produces approximately:

| Table            | Initial records |
| ---------------- | --------------- |
| pgbench_branches | 100             |
| pgbench_tellers  | 1,000           |
| pgbench_accounts | 10,000,000      |
| pgbench_history  | Initially empty |

Use a disposable database. Initialization creates and can replace pgbench-related objects.

## **29.2 Standard OLTP benchmark**

```
pgbench \
  -c 32 \
  -j 8 \
  -T 120 \
  -P 10 \
  -M prepared \
  pgbench_lab
```

| Option      | Meaning                             |
| ----------- | ----------------------------------- |
| -c 32       | Concurrent client sessions          |
| -j 8        | Benchmark client worker threads     |
| -T 120      | Run for 120 seconds                 |
| -P 10       | Progress reporting every 10 seconds |
| -M prepared | Prepared-statement protocol mode    |

Illustrative output:

```
Number of clients: 32

Duration: 120 s

Transactions processed: 330000

Latency average: 11.636 ms

TPS: 2750
```

This is a constructed example, not a benchmark executed for this lesson.

## **29.3 Read-only benchmark**

```
pgbench \
  -S \
  -c 32 \
  -j 8 \
  -T 120 \
  -P 10 \
  -M prepared \
  pgbench_lab
```

The select-only workload is useful for comparing access throughput without the same write/logging demands as the built-in mixed transaction workload.

## **29.4 Rate-controlled benchmark**

```
pgbench \
  -c 64 \
  -j 8 \
  -T 120 \
  -R 2000 \
  -L 200 \
  -P 10 \
  -l \
  pgbench_lab
```

Here:

```
Target rate: 2,000 transactions/sec
Latency limit: 200 ms
Transaction logging: enabled
```

When interpreting a latency-limited run, account for late, skipped and failed transactions rather than considering only successful low-latency observations.

The logs enable further latency analysis.

## **29.5 Calculate percentiles from transaction logs**

For the ordinary unaggregated pgbench log format, transaction duration is normally the third whitespace-separated field, in microseconds.

Example Python script:

```
from pathlib import Pathfrom math import ceillatencies_ms = []for path in Path(".").glob("pgbench_log.*"):    for line in path.read_text().splitlines():        fields = line.split()        if len(fields) < 3:            continue        try:            value = int(fields[2])        except ValueError:            # Non-numeric outcomes need separate accounting.            continue        if value >= 0:            latencies_ms.append(value / 1000)latencies_ms.sort()def percentile(p):    if not latencies_ms:        return None    rank = ceil(p * len(latencies_ms))    return latencies_ms[rank - 1]for p in [0.50, 0.95, 0.99, 0.999]:
```

Use only logs belonging to the selected run.

This illustrative parser assumes ordinary nonaggregated transaction logs; inspect the format for the actual pgbench version and flags. Separately account for skipped and failed transactions. Successful-transaction percentiles alone do not describe the complete offered workload.

## **29.6 Custom parameter-sensitivity benchmark**

Create a file named `order_lookup.sql`:

```
\set user_id random(1, 100000)

SELECT
    order_id,

    total_amount

FROM orders

WHERE user_id = :user_id

  AND status = 'completed';
```

Run against the relevant laboratory schema:

```
pgbench \
  -f order_lookup.sql \
  -c 32 \
  -j 8 \
  -T 120 \
  -P 10 \
  observability_lab
```

To investigate data skew, create separate scripts for selective and heavy-hitter parameters, then mix them in known proportions.

For example:

```
pgbench \
  -f ordinary_user.sql@95 \
  -f enterprise_user.sql@5 \
  -c 32 \
  -j 8 \
  -T 120 \
  observability_lab
```

This enables controlled investigation of a workload where only 5% of requests belong to a high-cardinality parameter class.

# **30. Cross-engine benchmarking with HammerDB**

HammerDB supports benchmarking across SQL Server, PostgreSQL, MySQL and other database systems.

Its TPROC-C workload is derived from the TPC-C workload design, but HammerDB results are not official audited TPC-C benchmark results.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://hammerdb.com\&sz=32)

HammerDB+1



## **30.1 TPROC-C workload**

The workload models an order-processing environment with transaction types associated with:

```
New orders
Payments
Order status
Delivery
Stock level
```

It is useful for evaluating an OLTP mix involving concurrent access, modifications, transactions, indexing and durability.

## **30.2 Important metrics**

| Metric        | Meaning                                                 |
| ------------- | ------------------------------------------------------- |
| NOPM          | New Orders Per Minute                                   |
| TPM           | Database transaction activity reported by the benchmark |
| Response time | Timing of applicable workload operations                |
| Virtual users | Benchmark workload concurrency                          |

For cross-engine comparisons, NOPM is generally more meaningful than comparing raw engine-specific TPM counters.

## **30.3 Laboratory workflow**

\#chatgpt-mermaid-\_r_9an\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9an\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9an\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9an\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9an\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9an\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9an\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9an\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9an\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9an\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9an\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9an\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9an\_ p{margin:0;}#chatgpt-mermaid-\_r_9an\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9an\_ .label text,#chatgpt-mermaid-\_r_9an\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ .node rect,#chatgpt-mermaid-\_r_9an\_ .node circle,#chatgpt-mermaid-\_r_9an\_ .node ellipse,#chatgpt-mermaid-\_r_9an\_ .node polygon,#chatgpt-mermaid-\_r_9an\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .rough-node .label text,#chatgpt-mermaid-\_r_9an\_ .node .label text,#chatgpt-mermaid-\_r_9an\_ .image-shape .label,#chatgpt-mermaid-\_r_9an\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9an\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .rough-node .label,#chatgpt-mermaid-\_r_9an\_ .node .label,#chatgpt-mermaid-\_r_9an\_ .image-shape .label,#chatgpt-mermaid-\_r_9an\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9an\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9an\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9an\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9an\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9an\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_9an\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9an\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9an\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_9an\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9an\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9an\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9an\_ .icon-shape,#chatgpt-mermaid-\_r_9an\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_9an\_ .icon-shape p,#chatgpt-mermaid-\_r_9an\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_9an\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9an\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9an\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9an\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9an\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9an\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9an\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9an\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9an\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9an\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9an\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9an\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9an\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9an\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9an\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9an\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .node rect,#chatgpt-mermaid-\_r_9an\_ .node circle,#chatgpt-mermaid-\_r_9an\_ .node ellipse,#chatgpt-mermaid-\_r_9an\_ .node polygon,#chatgpt-mermaid-\_r_9an\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9an\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9an\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9an\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9an\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9an\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Select database engineSelect TPROC-C workloadConfigure connection andschema optionsBuild schema with selectedwarehouse countConfigure virtual users andtimingRun warm-up and timedworkloadRecord NOPM, latency andengine telemetryRepeat at higherconcurrencyCompare performance andsaturation

HammerDB provides GUI and automation-oriented interfaces. Consult the documentation for the installed release and target database adapter before scripting the environment.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.hammerdb.com\&sz=32)

HammerDB



## **30.4 Suggested controlled experiment**

Use the same logical warehouse population and comparable durability requirements for each engine.

Example experiment:

| Run | Warehouses | Virtual users | Warm-up | Measurement |
| --- | ---------- | ------------- | ------- | ----------- |
| A   | 100        | 8             | 2 min   | 5 min       |
| B   | 100        | 16            | 2 min   | 5 min       |
| C   | 100        | 32            | 2 min   | 5 min       |
| D   | 100        | 64            | 2 min   | 5 min       |
| E   | 100        | 128           | 2 min   | 5 min       |

These are proposed starting settings, not guaranteed optimal configuration.

For larger datasets, the warm-up period may need to be considerably longer.

## **30.5 Compare before-and-after tuning**

Suppose a SQL Server environment produces:

| Metric                    | Baseline | Optimized |
| ------------------------- | -------- | --------- |
| NOPM                      | 100,000  | 135,000   |
| p99 transaction latency   | 180 ms   | 95 ms     |
| CPU utilization           | 88%      | 84%       |
| Deadlock retries/min      | 120      | 20        |
| Average log-write latency | 2.0 ms   | 2.1 ms    |

Interpretation:

```
Throughput increased 35%.
Tail latency fell approximately 47%.
CPU utilization did not rise.
Deadlock retry activity declined substantially.
Log-write latency remained approximately stable.
```

This suggests the optimization may have reduced wasted CPU or contention-related work rather than improving the physical log storage subsystem.

These figures are illustrative and are not an actual HammerDB result.

## **30.6 Cross-engine benchmarking cautions**

A cross-engine comparison must account for:

```
Different transaction implementations
Different locking and MVCC behavior
Different physical schema/index representation
Different optimizer strategies
Different connection architecture
Different checkpoint and log-flush behavior
Different durability and replication guarantees
```

The appropriate outcome is not simply to declare one database engine universally faster.

It is to determine which configuration best satisfies the intended workload and correctness requirements.

# **31. MySQL benchmarking with sysbench**

Sysbench is a scriptable benchmarking framework with Lua-based database workloads, including commonly used MySQL OLTP tests. It also supports other configured database drivers, including PostgreSQL.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://github.com\&sz=32)

GitHub



## **31.1 Prepare a dataset**

Create a disposable MySQL database and authorized benchmark account.

Example:

```
sysbench oltp_read_write \
  --db-driver=mysql \
  --mysql-host=127.0.0.1 \
  --mysql-port=3306 \
  --mysql-user=bench_user \
  --mysql-db=sysbench_lab \
  --tables=16 \
  --table-size=1000000 \
  prepare
```

Supply authentication through your approved configuration mechanism.

Avoid placing real passwords in command history or process arguments.

This configuration creates 16 benchmark tables containing a total of approximately 16 million initial records.

## **31.2 Execute a mixed OLTP benchmark**

```
sysbench oltp_read_write \
  --db-driver=mysql \
  --mysql-host=127.0.0.1 \
  --mysql-user=bench_user \
  --mysql-db=sysbench_lab \
  --tables=16 \
  --table-size=1000000 \
  --threads=32 \
  --time=120 \
  --warmup-time=30 \
  --report-interval=10 \
  --percentile=99 \
  run
```

Important settings:

| Option            | Purpose                     |
| ----------------- | --------------------------- |
| --threads         | Workload concurrency        |
| --time            | Measurement duration        |
| --warmup-time     | Warm-up duration            |
| --report-interval | Periodic result reporting   |
| --percentile      | Reported latency percentile |
| --tables          | Benchmark table count       |
| --table-size      | Records per table           |

## **31.3 Rate-controlled workload**

```
sysbench oltp_read_write \
  --db-driver=mysql \
  --mysql-host=127.0.0.1 \
  --mysql-user=bench_user \
  --mysql-db=sysbench_lab \
  --tables=16 \
  --table-size=1000000 \
  --threads=64 \
  --rate=2000 \
  --time=120 \
  --report-interval=10 \
  --percentile=99 \
  run
```

Compare achieved throughput, queue behavior, errors and latency against the target event rate.

A rate target is not a guarantee that the database can successfully sustain that rate.

## **31.4 Compare read-only and mixed workloads**

| Script            | Investigation                            |
| ----------------- | ---------------------------------------- |
| oltp_read_only    | Read access and CPU/cache behavior       |
| oltp_read_write   | Mixed transaction processing             |
| oltp_write_only   | Modification, contention and durability  |
| oltp_point_select | Point-lookup workload                    |
| Custom Lua script | Application-specific transaction pattern |

The installed script locations and supported options depend on the sysbench package/version.

Inspect:

```
sysbench oltp_read_write help
```

## **31.5 Cleanup**

After collecting all measurements:

```
sysbench oltp_read_write \
  --db-driver=mysql \
  --mysql-host=127.0.0.1 \
  --mysql-user=bench_user \
  --mysql-db=sysbench_lab \
  --tables=16 \
  cleanup
```

This removes the corresponding benchmark objects.

Do not run cleanup against production tables or a database containing unrelated workload data.

## **31.6 Benchmark-tool comparison**

| Feature             | pgbench                | HammerDB                       | sysbench                       |
| ------------------- | ---------------------- | ------------------------------ | ------------------------------ |
| SQL Server          | Not its native target  | Supported                      | Not a standard built-in driver |
| PostgreSQL          | Native                 | Supported                      | Supported with driver          |
| MySQL               | No                     | Supported                      | Supported with driver          |
| Built-in OLTP       | Yes                    | TPROC-C                        | Lua-based OLTP                 |
| Analytical workload | Custom scripts         | TPROC-H                        | Custom scripts                 |
| Custom workload     | SQL script             | Supported scripting interfaces | Lua                            |
| Best starting use   | PostgreSQL experiments | Cross-engine OLTP comparisons  | MySQL concurrency experiments  |

For your learning objective, I would use pgbench for PostgreSQL-specific internals, sysbench for MySQL-specific internals, and HammerDB for comparing all three engines under a common logical workload.

# **32. Enterprise banking production incident case studies**

We now apply the entire observability framework to realistic production incidents.

All incident measurements below are constructed teaching scenarios.

The objective is to learn how to move from symptoms to evidence, hypotheses, controlled mitigation and permanent correction.

## **Case study 01 — Payment timeouts caused by a sleeping SQL Server transaction**

### **Business environment**

```
Application: Payment processing service
Database: SQL Server
Workload: High-concurrency OLTP
Normal throughput: 5,000 TPS
Normal p99 latency: 80 ms
Application pool size: 300 connections
```

### **Step 1 — Identify customer impact**

Payment p99 latency

# **2,500 ms**

Baseline: 80 ms

Successful throughput

# **1,200 TPS**

Baseline: 5,000 TPS

Connection occupancy

# **100%**

300 of 300 connections

Database CPU

# **32%**

Not globally CPU-saturated

High latency and low CPU are strong reasons to investigate waiting rather than immediately adding compute capacity.

### **Step 2 — Measure current wait deltas**

60-second sample:

| Wait category       | Accumulated wait |
| ------------------- | ---------------- |
| LCK_M_X             | 9,000,000 ms     |
| LCK_M_U             | 3,000,000 ms     |
| WRITELOG            | 120,000 ms       |
| PAGEIOLATCH_SH      | 80,000 ms        |
| SOS_SCHEDULER_YIELD | 30,000 ms        |

Average lock-waiting worker equivalents:

\\[ (9000000+3000000)/60000=200 \\]

Approximately 200 workers are represented by the accumulated lock-wait duration during the interval, subject to counter attribution and interval-boundary effects.

The primary observed problem is locking.

### **Step 3 — Identify the blocker**

```
SELECT
    session_id,

    blocking_session_id,

    wait_type,

    wait_time,

    wait_resource

FROM sys.dm_exec_requests

WHERE blocking_session_id <> 0;
```

Illustrative result:

| Session | Blocker | Wait    | Duration |
| ------- | ------- | ------- | -------- |
| 81      | 72      | LCK_M_X | 45 s     |
| 82      | 72      | LCK_M_U | 42 s     |
| 83      | 72      | LCK_M_X | 40 s     |
| 84      | 81      | LCK_M_X | 38 s     |

Inspect session 72:

```
SELECT
    session_id,

    status,

    open_transaction_count,

    last_request_start_time,

    last_request_end_time,

    program_name

FROM sys.dm_exec_sessions

WHERE session_id = 72;
```

Result:

```
session_id             = 72
status                 = sleeping
open_transaction_count = 1
program_name           = PaymentService
```

### **Step 4 — Inspect the transaction context**

```
SELECT *

FROM sys.dm_exec_input_buffer(72, NULL);
```

Illustrative input buffer:

```
BEGIN TRANSACTION;

UPDATE dbo.SalesOrders

SET payment_status = 'processing'

WHERE order_id = 9001001;
```

No subsequent commit or rollback is apparent from this evidence.

A sleeping session with an open transaction is a strong indication that the application may have retained transactional resources while waiting for its next command.

Confirm the complete application path before establishing the cause.

### **Step 5 — Correlate the application trace**

Application trace:

```
BEGIN TRANSACTION
    ↓
UPDATE payment state
    ↓
External provider call
    ↓
Provider timeout
    ↓
Exception handler returns
    ↓
ROLLBACK not executed
```

The defect is an exception path that leaves the transaction open.

### **Step 6 — Root-cause diagram**

\#chatgpt-mermaid-\_r_9cp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9cp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9cp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9cp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9cp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9cp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9cp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9cp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9cp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9cp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9cp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9cp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9cp\_ p{margin:0;}#chatgpt-mermaid-\_r_9cp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9cp\_ .label text,#chatgpt-mermaid-\_r_9cp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ .node rect,#chatgpt-mermaid-\_r_9cp\_ .node circle,#chatgpt-mermaid-\_r_9cp\_ .node ellipse,#chatgpt-mermaid-\_r_9cp\_ .node polygon,#chatgpt-mermaid-\_r_9cp\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .rough-node .label text,#chatgpt-mermaid-\_r_9cp\_ .node .label text,#chatgpt-mermaid-\_r_9cp\_ .image-shape .label,#chatgpt-mermaid-\_r_9cp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9cp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .rough-node .label,#chatgpt-mermaid-\_r_9cp\_ .node .label,#chatgpt-mermaid-\_r_9cp\_ .image-shape .label,#chatgpt-mermaid-\_r_9cp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9cp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9cp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9cp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9cp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9cp\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_9cp\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9cp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9cp\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_9cp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9cp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9cp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9cp\_ .icon-shape,#chatgpt-mermaid-\_r_9cp\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_9cp\_ .icon-shape p,#chatgpt-mermaid-\_r_9cp\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_9cp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9cp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9cp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9cp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9cp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9cp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9cp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9cp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9cp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9cp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9cp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9cp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9cp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9cp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .node rect,#chatgpt-mermaid-\_r_9cp\_ .node circle,#chatgpt-mermaid-\_r_9cp\_ .node ellipse,#chatgpt-mermaid-\_r_9cp\_ .node polygon,#chatgpt-mermaid-\_r_9cp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9cp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9cp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9cp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9cp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9cp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}External provider timeoutApplication exceptionMissing transaction cleanupSleeping session retainslocksPayment requests blockConnections remainoccupiedPool exhaustionCustomer timeoutsAdditional retries

### **Step 7 — Mitigation**

After obtaining the appropriate operational authorization and assessing rollback impact, the database operations team can terminate or otherwise resolve the root blocking transaction.

Permanent correction:

```
Use guaranteed transaction cleanup.
Keep database critical sections short.
Move external coordination outside retained-lock scope where architecture permits.
Implement idempotent payment-state transitions.
Monitor open-transaction age.
```

### **Step 8 — Validate recovery**

| Metric                       | Incident | After correction |
| ---------------------------- | -------- | ---------------- |
| p99 payment latency          | 2,500 ms | 85 ms            |
| Successful TPS               | 1,200    | 4,900            |
| Pool utilization             | 100%     | 45%              |
| Lock-related waiting workers | 200      | 3                |
| Database CPU                 | 32%      | 68%              |

Notice that CPU utilization increased after the incident was resolved.

This is not necessarily a regression. The database is completing substantially more productive work instead of spending time waiting.

## **Case study 02 — PostgreSQL plan regression caused by correlated predicates**

### **Business environment**

This case revisits our six-table e-commerce workload as a financial merchant analytics report.

```
Users:       5 million
Orders:     50 million
Order items: 150 million
Products:  500,000
Reviews:    20 million
Categories: 5,000
```

A related operational query filters premium and enterprise customers from Singapore and Malaysia.

### **Step 1 — Detect regression**

1.5K ms3K ms4.5K ms6K ms7.5K ms08:3009:0009:3010:0010:3011:00

Application reports establish that the query family became slower around 10:00.

Historical pg_stat_statements snapshots establish an increase in execution duration and buffer demand.

### **Step 2 — Inspect actual execution plan**

```
Nested Loop
  (actual time=... rows=600000 loops=1)

  -> Seq Scan on users
       (rows=300)
       (actual rows=150000 loops=1)

       Filter:
         country_code IN ('SG', 'MY')
         AND tier IN ('premium', 'enterprise')

  -> Index Scan on orders
       (actual rows=4 loops=150000)

       Index Cond:
         user_id = users.user_id

       Filter:
         status = 'completed'

Buffers:
  shared hit=1450000
  shared read=50000

Execution Time: 6400 ms
```

This is an abbreviated illustrative plan.

### **Step 3 — Calculate cardinality error**

\\[ Q\text{-error} = \max \left( \frac{150000}{300}, \frac{300}{150000} \right) =500 \\]

The qualifying user population was underestimated 500-fold.

### **Step 4 — Quantify repeated work**

Suppose the inner iterator averages 0.037 ms per invocation:

\\[ 150000\times0.037=5550\text{ ms} \\]

That is 5.55 seconds of cumulative modeled inner execution.

The issue is not merely that a Nested Loop exists.

It is that a strategy estimated for a very small outer population is repeatedly executed against a much larger actual population.

### **Step 5 — Investigate correlated attributes**

If country and customer tier are correlated, independent single-column selectivity estimates may be inaccurate.

Inspect:

```
SELECT
    attname,

    n_distinct,

    most_common_vals,

    most_common_freqs,

    histogram_bounds

FROM pg_stats

WHERE tablename = 'users'

  AND attname IN
  (
      'country_code',
      'tier'
  );
```

Candidate extended statistics:

```
CREATE STATISTICS st_users_country_tier
(
    dependencies,
    mcv
)

ON country_code, tier

FROM users;
```

```
ANALYZE users;
```

Candidate supporting index:

```
CREATE INDEX ix_orders_user_status

ON orders
(
    user_id,
    status
)

INCLUDE(total_amount);
```

For the selected report, test both changes independently before combining them.

### **Step 6 — Compare optimized plan**

Potential alternative:

```
Hash Join
  (actual rows=600000 loops=1)

  -> Filtered orders access

  -> Hash
       -> Eligible users access
            estimated rows=145000
            actual rows=150000
```

Another valid outcome could be an improved covering-index Nested Loop.

The intended improvement is not necessarily forcing a particular join algorithm. It is improving the cost and accuracy of the selected plan.

### **Step 7 — Before-and-after results**

| Metric                   | Before  | Illustrative after |
| ------------------------ | ------- | ------------------ |
| Estimated eligible users | 300     | 145,000            |
| Actual eligible users    | 150,000 | 150,000            |
| Cardinality Q-error      | 500×    | 1.034×             |
| Shared-buffer accesses   | 1.5M    | 210K               |
| Elapsed time             | 6.4 s   | 1.9 s              |

Speedup:

\\[ 6.4/1.9=3.37 \\]

The improvement comes from a combination of better estimates and a more economical execution strategy.

## **Case study 03 — MySQL settlement queue suffers from excessive locking**

### **Business environment**

```
Database: MySQL 8.4 InnoDB
Operation: Claim pending settlement payments
Table size: 50 million payments
Workers: 64
Batch size: 100
Isolation: REPEATABLE READ
```

Original query:

```
SELECT
    payment_id,

    amount

FROM payments

WHERE merchant_id = 1001

  AND payment_status = 'pending'

ORDER BY created_at

LIMIT 100

FOR UPDATE;
```

Assume no suitable composite index exists.

### **Step 1 — Observe symptoms**

| Metric                | Normal | Incident |
| --------------------- | ------ | -------- |
| Settlement claims/sec | 500    | 90       |
| p99 claim latency     | 40 ms  | 2,100 ms |
| Lock-related waits    | Low    | High     |
| CPU utilization       | 55%    | 38%      |

### **Step 2 — Inspect current locks**

```
SELECT *

FROM sys.innodb_lock_waits;
```

Inspect exact indexes and held intervals:

```
SELECT
    ENGINE_TRANSACTION_ID,

    INDEX_NAME,

    LOCK_MODE,

    LOCK_STATUS,

    LOCK_DATA

FROM performance_schema.data_locks

WHERE OBJECT_NAME = 'payments';
```

Illustrative finding:

```
Workers are scanning overlapping index ranges
while searching for eligible pending records.
```

### **Step 3 — Inspect access plan**

```
EXPLAIN FORMAT=TREE

SELECT
    payment_id,

    amount

FROM payments

WHERE merchant_id = 1001

  AND payment_status = 'pending'

ORDER BY created_at

LIMIT 100

FOR UPDATE;
```

Possible original plan:

```
Limit: 100
  Sort: created_at
    Filter: merchant_id and payment_status
      Table scan on payments
```

A real optimizer may choose another access path.

The important question is whether it can locate the required 100 records without traversing a large unrelated population.

### **Step 4 — Introduce targeted access**

```
CREATE INDEX ix_payments_settlement_claim

ON payments
(
    merchant_id,

    payment_status,

    created_at,

    payment_id
);
```

Use deterministic ordering:

```
SELECT
    payment_id,

    amount

FROM payments

WHERE merchant_id = 1001

  AND payment_status = 'pending'

ORDER BY
    created_at,
    payment_id

LIMIT 100

FOR UPDATE SKIP LOCKED;
```

The `SKIP LOCKED` change is appropriate only if the work-queue contract allows workers to skip currently claimed records.

It does not provide a strict global first-in-first-out guarantee or a complete consistent report.

### **Step 5 — Change the transaction protocol**

Original:

```
Lock pending rows
Call external settlement provider
Update payment status
Commit
```

Improved design:

```
Short transaction:
    Claim eligible rows using durable ownership/lease
    Commit claim

External settlement processing

Short transaction:
    Validate claim ownership and result
    Apply valid state transition
    Commit
```

This separates slow external operations from long-held database locks.

It also introduces a requirement for abandoned-claim recovery and idempotent external processing.

### **Step 6 — Validate**

| Metric                      | Before   | Illustrative after |
| --------------------------- | -------- | ------------------ |
| Claim duration              | 450 ms   | 8 ms               |
| p99 claim latency           | 2,100 ms | 55 ms              |
| Settlement claim throughput | 90/sec   | 510/sec            |
| Lock footprint              | Broad    | More targeted      |
| External calls under locks  | Yes      | No                 |

This is a combined index, concurrency and architectural improvement.

## **Case study 04 — PostgreSQL memory pressure caused by large analytical reports**

### **Business environment**

```
Database memory capacity: 32 GiB
Shared buffers: 8 GiB
work_mem: 256 MiB
Concurrent analytical queries: 40
Active memory-intensive operations/query: approximately 3
```

Modeled workspace demand:

\\[ 40\times3\times256 =30720\text{ MiB} \\]

Approximately 30 GiB before accounting for shared buffers, background processes, session overhead, hash multipliers and parallel execution.

### **Step 1 — Observe symptoms**

```
Operating-system memory pressure
Elevated storage latency
Large temporary-file generation
Slow query completion
OLTP tail-latency increase
```

### **Step 2 — Identify expensive workloads**

```
SELECT
    queryid,

    calls,

    total_exec_time,

    temp_blks_written,

    temp_blks_read,

    LEFT(query, 300)

FROM pg_stat_statements

ORDER BY temp_blks_written DESC

LIMIT 20;
```

### **Step 3 — Inspect actual plans**

A report produces a many-to-many sales/review join expansion:

```
Eligible sales: 1.8 million rows

After joining reviews:
    72 million rows

Sort and aggregation:
    External merge / multiple batches
```

Recall Lesson 15: this expansion may be mathematically unnecessary and may also represent an incorrect financial aggregation grain.

### **Step 4 — Reduce relational work**

Aggregate review state independently before joining where the required semantics permit.

The modeled downstream population falls from 72 million to 1.8 million.

At an assumed 128 bytes per intermediate record:

\\[ 72000000\times128 =9.216\text{ GB} \\]

Approximately 8.58 GiB of logical payload.

After factorization:

\\[ 1800000\times128 =230.4\text{ MB} \\]

Approximately 219.73 MiB.

This is a 40-fold modeled payload reduction before execution-engine overhead.

### **Step 5 — Correct memory and workload policy**

Candidate actions:

```
Reduce the expanded join population.
Use narrower intermediate records.
Constrain reporting concurrency.
Set appropriate workload/session memory.
Validate parallel-worker allocation.
Separate analytical execution where appropriate.
```

Reducing `work_mem` alone might reduce peak memory demand but increase disk spills.

Increasing `work_mem` alone could worsen system-wide memory pressure.

### **Step 6 — Validate**

| Metric                     | Before | Illustrative after |
| -------------------------- | ------ | ------------------ |
| Major intermediate records | 72M    | 1.8M               |
| Temporary I/O              | 48 GiB | 0.3 GiB            |
| Report duration            | 180 s  | 6 s                |
| Modeled workspace pressure | High   | Reduced            |
| OLTP p99 latency           | 650 ms | 90 ms              |

The first optimization should address unnecessary relational work.

Resource configuration should complement it.

## **Case study 05 — Commit latency spikes during financial reconciliation**

### **Symptoms**

```
Payment statements consume little CPU.

Actual execution plans remain stable.

Logical reads per transaction remain stable.

Commit latency increases from 2 ms to 25 ms.

Storage write latency rises during a scheduled job.
```

### **Cross-engine investigation**

| Engine         | Evidence                                          |
| -------------- | ------------------------------------------------- |
| SQL Server     | WRITELOG, log-file write latency                  |
| PostgreSQL     | WAL-related waits, pg_stat_wal, pg_stat_io        |
| MySQL          | Redo/binlog file I/O and synchronization activity |
| Infrastructure | Write latency, throughput, outstanding I/O        |
| Application    | Commit-related request latency                    |

Suppose a large reconciliation job produces heavy data writes and competes with the log-flush path on a shared storage subsystem.

This is a plausible causal mechanism, but it needs validation using actual storage topology and measurements.

### **Illustrative time series**

Commit latencyStorage write latency

0 ms7 ms14 ms21 ms28 ms01:0001:0501:1001:1501:2001:2501:30

Candidate corrections include:

```
Reschedule or throttle the reconciliation workload.
Reduce unnecessary update and index-maintenance work.
Use suitable batch sizes.
Review storage provisioning and placement.
Investigate log-flush capacity and synchronous replication.
```

Do not weaken acknowledged transaction durability merely to make the latency chart look better.

# **33. Before-and-after optimization methodology**

The preceding cases demonstrate that production optimization must follow a controlled evidence-based process.

## **33.1 Establish comparable measurement boundaries**

Suppose you compare:

```
Before:
    100 users, cold cache, peak business hours.

After:
    10 users, warm cache, quiet maintenance window.
```

The measurements cannot establish the effect of the query optimization alone.

Use comparable workloads or explicitly account for the differences.

## **33.2 Workload performance decomposition**

| Metric                      | Baseline | Optimized |
| --------------------------- | -------- | --------- |
| Query executions/sec        | 1,000    | 1,000     |
| CPU per execution           | 8 ms     | 2 ms      |
| Logical reads per execution | 5,000    | 400       |
| p99 latency                 | 600 ms   | 80 ms     |
| Average lock-wait duration  | 50 ms    | 8 ms      |

CPU demand before:

\\[ 1000\times8/1000=8 \\]

Eight core equivalents.

After:

\\[ 1000\times2/1000=2 \\]

Two core equivalents.

CPU demand reduction:

\\[ 1-2/8=75\\% \\]

Logical-read reduction:

\\[ 1-400/5000=92\\% \\]

p99 reduction:

\\[ 1-80/600=86.67\\% \\]

These are different metrics and different improvement percentages. Do not replace them with one vague claim that the database is "four times faster."

## **33.3 Interactive benchmark comparison worksheet**

### **Production optimization comparison**

Replace these illustrative defaults with measurements from your own laboratory.

**Baseline**

Successful TPS

p99 latency (ms)

CPU utilization (%)

Logical reads/execution

**Optimized**

Successful TPS

p99 latency (ms)

CPU utilization (%)

Logical reads/execution

Throughput change

# **75.0%**

p99 reduction

# **85.0%**

CPU utilization change

# **-25.0 pp**

Logical-read reduction

# **92.0%**

&#x20;Copy benchmark results as CSV

CPU utilization changes are meaningful only when the measurement boundary and available processing capacity are comparable.

## **33.4 Optimization acceptance criteria**

A production improvement should preserve or explicitly satisfy:

| Category             | Acceptance criteria                             |
| -------------------- | ----------------------------------------------- |
| Correctness          | Equivalent or approved changed business results |
| Financial invariants | Zero duplicate or partial postings              |
| Latency              | Required p95/p99 objective                      |
| Throughput           | Sustainable successful transaction rate         |
| CPU and memory       | Within workload capacity                        |
| Durability           | Required acknowledged-commit guarantees         |
| Concurrency          | Acceptable blocking and retry behavior          |
| Operational risk     | Rollback and recovery procedures available      |

# **34. Production incident investigation runbook**

This section is intended to serve as a practical reference when you are responsible for a live database incident.

## **34.1 First five minutes — establish the incident**

Start with customer and service impact.

```
Which operations are affected?
When did the incident begin?
Is the impact regional or system-wide?
Is latency, throughput or error rate affected?
Did any deployments or maintenance tasks occur?
Are acknowledged transactions safe?
```

Record the incident start time and relevant monitoring interval.

Avoid destructive actions before preserving important diagnostic evidence.

## **34.2 First diagnostic decision**

\#chatgpt-mermaid-\_r_9gv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9gv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9gv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9gv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9gv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9gv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9gv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9gv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9gv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9gv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9gv\_ p{margin:0;}#chatgpt-mermaid-\_r_9gv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9gv\_ .label text,#chatgpt-mermaid-\_r_9gv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ .node rect,#chatgpt-mermaid-\_r_9gv\_ .node circle,#chatgpt-mermaid-\_r_9gv\_ .node ellipse,#chatgpt-mermaid-\_r_9gv\_ .node polygon,#chatgpt-mermaid-\_r_9gv\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .rough-node .label text,#chatgpt-mermaid-\_r_9gv\_ .node .label text,#chatgpt-mermaid-\_r_9gv\_ .image-shape .label,#chatgpt-mermaid-\_r_9gv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9gv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .rough-node .label,#chatgpt-mermaid-\_r_9gv\_ .node .label,#chatgpt-mermaid-\_r_9gv\_ .image-shape .label,#chatgpt-mermaid-\_r_9gv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9gv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9gv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9gv\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_9gv\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9gv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9gv\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_9gv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9gv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9gv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9gv\_ .icon-shape,#chatgpt-mermaid-\_r_9gv\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_9gv\_ .icon-shape p,#chatgpt-mermaid-\_r_9gv\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_9gv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9gv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_9gv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9gv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9gv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9gv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9gv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9gv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9gv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9gv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9gv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9gv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9gv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9gv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9gv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .node rect,#chatgpt-mermaid-\_r_9gv\_ .node circle,#chatgpt-mermaid-\_r_9gv\_ .node ellipse,#chatgpt-mermaid-\_r_9gv\_ .node polygon,#chatgpt-mermaid-\_r_9gv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9gv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9gv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9gv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9gv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9gv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database-dependent servicedegradedWhat changed?Inspect waiting and runtimestatesInspect serializedbottlenecks and resourcecapacityInspect errors, retries andconnectivityPrioritize correctness andcontain affected operationsCorrelate active sessions andapplication tracesPreserve evidence andvalidate integrityIdentify candidate causeLatency onlyThroughput collapseError increaseWrong business results

Financial correctness incidents may require pausing affected operations before attempting performance tuning.

## **34.3 Cross-engine first-response commands**

| Investigation             | SQL Server                   | PostgreSQL                      | MySQL                       |
| ------------------------- | ---------------------------- | ------------------------------- | --------------------------- |
| Active activity           | dm_exec_requests             | pg_stat_activity                | events_statements_current   |
| Root blockers             | Requests, sessions and locks | pg_blocking_pids                | sys.innodb_lock_waits       |
| Recent expensive workload | Query Store                  | pg_stat_statements deltas       | Digest-summary deltas       |
| Resource waits            | dm_os_wait_stats deltas      | Wait-event sampling             | Wait-summary deltas         |
| Storage pressure          | dm_io_virtual_file_stats     | pg_stat_io                      | File summaries              |
| Memory                    | Memory grants and clerks     | Temp I/O, settings, OS evidence | Memory summaries            |
| Historical failures       | Extended Events              | Server logs                     | Error log and InnoDB status |

## **34.4 Investigate dominant resource**

**CPU saturation**Rank CPU/workload consumers; compare plans, execution frequency, rows and runnable pressure.

**Lock contention**Find root blockers, transaction age, lock resources and access paths.

**Storage pressure**Measure interval IOPS, throughput and latency; attribute demand to queries or background work.

**Memory pressure**Inspect grants, active operators, spills, temporary I/O and workload concurrency.

**Commit/log pressure**Investigate log flushes, WAL/redo activity, durability and synchronous replication.

**Connection or network pressure**Separate pool acquisition, server execution, client consumption and external dependency time.

## **34.5 Build and test a hypothesis**

Example:

```
Hypothesis:
    A reporting plan regression increased
    logical reads and CPU consumption.

Supporting evidence:
    Query Store recorded new plan.
    Comparable query executions show higher reads.
    CPU pressure increased after plan change.
    Payment latency and pool waits followed.

Contradictory evidence to investigate:
    Workload volume also changed.
    Storage latency increased independently.
    Parameter distribution may have shifted.

Test:
    Restore validated plan for representative workload.
    Compare reads, CPU, throughput and tail latency.
```

A good troubleshooting process actively looks for evidence that could disprove its initial theory.

## **34.6 Mitigation versus permanent correction**

| Mitigation                                  | Permanent correction                           |
| ------------------------------------------- | ---------------------------------------------- |
| Pause expensive report                      | Workload isolation and query optimization      |
| Temporarily force appropriate previous plan | Correct statistics, indexes or query shape     |
| Resolve authorized root blocker             | Repair transaction lifecycle                   |
| Throttle workload                           | Capacity and admission-control redesign        |
| Reduce excessive retries                    | Correct underlying contention and retry policy |
| Fail over where operationally justified     | Correct infrastructure or availability failure |

A mitigation is successful if it restores acceptable service without unacceptable risk.

It need not eliminate the original defect immediately.

## **34.7 Actions to avoid during an unexplained incident**

| Action                                    | Risk                                           |
| ----------------------------------------- | ---------------------------------------------- |
| Clear entire plan cache                   | Compilation surge and lost diagnostic evidence |
| Restart database without diagnosis        | Recovery, disruption and evidence loss         |
| Reset all wait statistics                 | Destroy existing cumulative baseline           |
| Increase all memory settings              | System-wide memory exhaustion                  |
| Increase every connection-pool limit      | Admit more contention                          |
| Disable transaction durability            | Potential acknowledged-data loss               |
| Terminate arbitrary sessions              | Wrong victim or expensive rollback             |
| Create many missing indexes automatically | Write overhead and deployment contention       |
| Enable unrestricted actual-plan tracing   | Additional CPU, memory and storage overhead    |
| Read uncommitted financial data           | Incorrect business reporting                   |

There can be legitimate circumstances for some of these actions, but they require evidence, operational authorization and a recovery plan.

# **35. Practical laboratories**

The following laboratories are designed to build an operational performance-engineering skill set.

They are implementation exercises, not a knowledge assessment.

Use isolated SQL Server, PostgreSQL and MySQL databases. The scripts in this lesson have not been run against live instances of those three engines.

## **35.1 Common laboratory schema**

The following portable schema represents accounts and payment operations.

```
CREATE TABLE obs_accounts
(
    account_id BIGINT PRIMARY KEY,

    balance DECIMAL(19,4) NOT NULL,

    version_no BIGINT NOT NULL DEFAULT 0
);
```

```
CREATE TABLE obs_payments
(
    payment_id BIGINT PRIMARY KEY,

    account_id BIGINT NOT NULL,

    merchant_id BIGINT NOT NULL,

    payment_status VARCHAR(20) NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    created_at DATE NOT NULL
);
```

Create a ten-row number table:

```
CREATE TABLE obs_digits
(
    d INT PRIMARY KEY
);
```

```
INSERT INTO obs_digits

VALUES
    (0), (1), (2), (3), (4),
    (5), (6), (7), (8), (9);
```

Populate 10,000 accounts:

```
INSERT INTO obs_accounts
(
    account_id,
    balance
)

SELECT
    1
    + a.d
    + b.d * 10
    + c.d * 100
    + e.d * 1000,

    10000.0000

FROM obs_digits a

CROSS JOIN obs_digits b

CROSS JOIN obs_digits c

CROSS JOIN obs_digits e;
```

Populate one million payments:

```
INSERT INTO obs_payments
(
    payment_id,

    account_id,

    merchant_id,

    payment_status,

    amount,

    created_at
)
SELECT
    n + 1,

    MOD(n, 10000) + 1,

    CASE

        WHEN MOD(n, 10) = 0
        THEN 1001

        ELSE 2000 + MOD(n, 1000)

    END,

    CASE

        WHEN MOD(n, 1000) = 0
        THEN 'pending'

        WHEN MOD(n, 10) = 0
        THEN 'processing'

        ELSE 'completed'

    END,

    (MOD(n, 100000) + 1) / 100.0,

    CAST('2026-01-01' AS DATE)

FROM
(
    SELECT
        a.d
        + b.d * 10
        + c.d * 100
        + e.d * 1000
        + f.d * 10000
        + g.d * 100000 AS n

    FROM obs_digits a

    CROSS JOIN obs_digits b

    CROSS JOIN obs_digits c

    CROSS JOIN obs_digits e

    CROSS JOIN obs_digits f

    CROSS JOIN obs_digits g
) numbers;
```

For SQL Server, replace each `MOD(n, divisor)` expression with `(n % divisor)`.

MySQL should use InnoDB for the transactional experiments.

### **Expected distribution**

| Property                       | Count     |
| ------------------------------ | --------- |
| Accounts                       | 10,000    |
| Payments                       | 1,000,000 |
| Merchant 1001 payments         | 100,000   |
| Pending payments               | 1,000     |
| Processing payments            | 99,000    |
| Completed payments             | 900,000   |
| Merchant 1001 pending payments | 1,000     |

Verify:

```
SELECT
    payment_status,
    COUNT(*)

FROM obs_payments

GROUP BY payment_status;
```

The data is intentionally skewed and correlated to expose cardinality, access-path and concurrency problems.

All dates are identical to simplify this initial fixture. It is unsuitable for evaluating realistic date-range selectivity without further data generation.

## **35.2 Standard test statement**

```
SELECT
    payment_id,
    account_id,
    amount

FROM obs_payments

WHERE merchant_id = 1001

  AND payment_status = 'pending';
```

Without an appropriate secondary index, this statement may scan the full million-row population.

Later, compare a composite access path.

## **Laboratory 01 — Build a database observability inventory**

For each engine, document:

```
Database version
Server startup identity
CPU allocation
Memory settings
Storage layout
Isolation level
Durability settings
Available monitoring views
Enabled instrumentation
```

Useful commands:

SQL Server:

```
SELECT @@VERSION;
```

PostgreSQL:

```
SELECT version();
```

MySQL:

```
SELECT VERSION();
```

The resulting environment inventory becomes part of every subsequent benchmark.

## **Laboratory 02 — Capture a baseline execution plan**

Execute the standard test query.

SQL Server:

```
SET STATISTICS IO ON;

SET STATISTICS TIME ON;
```

Enable the actual execution plan in SSMS.

PostgreSQL:

```
EXPLAIN
(
    ANALYZE,
    BUFFERS,
    SETTINGS
)

SELECT
    payment_id,
    account_id,
    amount

FROM obs_payments

WHERE merchant_id = 1001

  AND payment_status = 'pending';
```

MySQL:

```
EXPLAIN ANALYZE

SELECT
    payment_id,
    account_id,
    amount

FROM obs_payments

WHERE merchant_id = 1001

  AND payment_status = 'pending';
```

Record access operator, estimated rows, actual rows, examined records where available and elapsed time.

## **Laboratory 03 — Measure latency percentiles**

Execute the same query repeatedly through a benchmark client.

Collect individual request durations, sort them and calculate:

```
Minimum
Mean
p50
p95
p99
Maximum
```

Repeat while another workload produces contention.

Observe how tail latency can deteriorate even when average execution time changes relatively little.

## **Laboratory 04 — Calculate an error budget**

Use a hypothetical SLO:

```
99.9% of eligible requests must
complete successfully within 200 ms.
```

Run a controlled workload and count bad requests.

Compare the measured good-event rate with the selected target.

Include unsuccessful requests rather than ignoring them in the latency calculation.

## **Laboratory 05 — SQL Server wait-stat deltas**

Use the two-snapshot script from Section 6.

Run an independent workload during the measurement window.

Compare:

```
Accumulated wait totals
Interval wait deltas
Average wait durations
Signal-wait share
```

Repeat with a deliberately blocked transaction.

Observe the increase in relevant lock waits.

## **Laboratory 06 — SQL Server Query Store baseline**

Enable Query Store in the disposable database.

Execute the standard query repeatedly.

Retrieve:

```
SELECT
    query_id,
    plan_id,
    last_execution_time

FROM sys.query_store_plan

ORDER BY last_execution_time DESC;
```

Capture the associated runtime intervals and query text.

Confirm how repeated executions are aggregated.

## **Laboratory 07 — SQL Server Query Store plan change**

After capturing the baseline, create:

```
CREATE INDEX ix_obs_payment_lookup

ON obs_payments
(
    merchant_id,
    payment_status
)

INCLUDE
(
    account_id,
    amount
);
```

Assume the primary key is the clustered row locator.

Execute the same statement repeatedly.

Compare its available Query Store plans and runtime statistics.

An index creation can produce a plan change, but whether the optimizer actually selects the new index is cost-dependent.

## **Laboratory 08 — SQL Server historical plan mitigation**

Using query and plan IDs identified in your own laboratory:

```
EXEC sys.sp_query_store_force_plan

    @query_id = <observed_query_id>,

    @plan_id = <observed_plan_id>;
```

The angle-bracket expressions are placeholders to replace with actual numeric IDs.

Execute the workload and inspect force status.

Remove the forcing afterward with `sys.sp_query_store_unforce_plan`.

Investigate what happens when a forced plan is no longer applicable.

## **Laboratory 09 — SQL Server current requests**

Run a sufficiently expensive SELECT in Session A.

From Session B, inspect:

```
SELECT
    session_id,

    cpu_time,

    total_elapsed_time,

    logical_reads,

    status,

    wait_type

FROM sys.dm_exec_requests

WHERE session_id <> @@SPID;
```

Sample repeatedly.

Compare current-request observations with completed-query statistics.

## **Laboratory 10 — SQL Server Extended Events**

Create the bounded slow-request XE session from Section 10.

Run:

```
WAITFOR DELAY '00:00:01';
```

Through a captured SQL batch.

Execute additional representative queries.

Read the event file, identify captured durations and compare with client-side measurements.

Stop and remove the session afterward.

## **Laboratory 11 — PostgreSQL pg_stat_statements**

Execute the standard query 100 times through a client or benchmark script.

Inspect:

```
SELECT
    queryid,

    calls,

    total_exec_time,

    mean_exec_time,

    shared_blks_hit,

    shared_blks_read,

    query

FROM pg_stat_statements

ORDER BY total_exec_time DESC

LIMIT 20;
```

Identify the normalized query family.

Repeat with different merchant IDs and observe grouping behavior.

## **Laboratory 12 — PostgreSQL historical workload snapshots**

Create the snapshot table from Section 11.

Capture at least three samples at known timestamps while a workload runs.

Calculate:

```
Calls per second
Interval average duration
Read-block delta
Temporary-block delta
```

Verify that your delta calculation handles a missing or reset measurement interval appropriately.

## **Laboratory 13 — PostgreSQL active waits**

Session A:

```
BEGIN;

UPDATE obs_accounts

SET balance = balance - 100

WHERE account_id = 1;
```

Leave the transaction open.

Session B:

```
UPDATE obs_accounts

SET balance = balance - 200

WHERE account_id = 1;
```

Session C:

```
SELECT
    pid,

    state,

    wait_event_type,

    wait_event,

    pg_blocking_pids(pid)

FROM pg_stat_activity;
```

Observe the blocking relationship.

Roll back A and allow B to finish, then restore the laboratory balance.

## **Laboratory 14 — PostgreSQL pg_stat_io**

Capture pg_stat_io.

Execute a workload consisting of:

```
Large table scans
Selective index lookups
Temporary-file-producing sort
```

Capture a second sample.

Compare the I/O operation counts, transferred bytes and timing where enabled.

Relate these measurements to actual plans and operating-system I/O telemetry.

## **Laboratory 15 — PostgreSQL auto_explain**

Enable auto_explain in a privileged laboratory session.

Use:

```
SET auto_explain.log_min_duration = 0;

SET auto_explain.sample_rate = 1;

SET auto_explain.log_analyze = on;

SET auto_explain.log_buffers = on;

SET auto_explain.log_timing = off;
```

Execute the standard query.

Retrieve its logged plan using the configured server-log collection mechanism.

Compare with manually executed EXPLAIN ANALYZE.

Restore the settings afterward.

A zero-duration threshold should remain confined to a controlled session or diagnostic environment.

## **Laboratory 16 — MySQL statement digest profiling**

Run the standard query repeatedly.

Inspect:

```
SELECT
    DIGEST_TEXT,

    COUNT_STAR,

    AVG_TIMER_WAIT / 1e9 AS avg_ms,

    SUM_ROWS_EXAMINED,

    SUM_ROWS_SENT

FROM performance_schema
    .events_statements_summary_by_digest

ORDER BY SUM_TIMER_WAIT DESC

LIMIT 20;
```

Calculate examined-row amplification.

Repeat after creating the composite index.

## **Laboratory 17 — MySQL stage profiling**

Use the targeted instrumentation experiment in Section 15.

Identify one completed statement and its associated stage events.

Compare the relative time spent in stages before and after an indexing change.

Do not add nested statement, stage and wait durations together as independent costs.

## **Laboratory 18 — MySQL sys schema investigation**

Execute:

```
SELECT *

FROM sys.statement_analysis

LIMIT 10;
```

```
SELECT *

FROM sys.statements_with_full_table_scans

LIMIT 10;
```

```
SELECT *

FROM sys.statements_with_temp_tables

LIMIT 10;
```

Compare the convenient sys views with their underlying Performance Schema evidence.

## **Laboratory 19 — MySQL optimizer trace**

Capture the optimizer trace for the standard query.

Create:

```
CREATE INDEX ix_obs_payment_lookup

ON obs_payments
(
    merchant_id,

    payment_status,

    account_id,

    amount
);
```

Repeat the trace and actual plan.

Compare:

```
Considered indexes
Estimated row population
Chosen access path
Actual iterator work
```

The InnoDB secondary index can use its stored primary-key information for applicable coverage of `payment_id`.

## **Laboratory 20 — Cross-engine covering-index benchmark**

Create the appropriate index in each engine.

SQL Server:

```
CREATE INDEX ix_obs_payment_lookup

ON obs_payments
(
    merchant_id,
    payment_status
)

INCLUDE
(
    account_id,
    amount
);
```

PostgreSQL:

```
CREATE INDEX ix_obs_payment_lookup

ON obs_payments
(
    merchant_id,
    payment_status
)

INCLUDE
(
    payment_id,
    account_id,
    amount
);
```

MySQL:

```
CREATE INDEX ix_obs_payment_lookup

ON obs_payments
(
    merchant_id,
    payment_status,
    account_id,
    amount
);
```

Use separate databases or skip creation if the index already exists from an earlier laboratory.

Expected qualifying population: 1,000 rows.

Compare:

| Metric                    | Before        | After         |
| ------------------------- | ------------- | ------------- |
| Required output rows      | 1,000         | 1,000         |
| Physical access strategy  | Record actual | Record actual |
| Examined candidates       | Measure       | Measure       |
| Buffer accesses           | Measure       | Measure       |
| CPU or execution duration | Measure       | Measure       |

PostgreSQL index-only access depends on visibility-map state and optimizer choice.

## **Laboratory 21 — Cardinality correlation**

The fixture intentionally correlates pending status with merchant 1001.

Expected marginal selectivities:

\\[ P(merchant=1001)=0.1 \\]

\\[ P(status=pending)=0.001 \\]

Under a simplistic independence model:

\\[ 1000000\times0.1\times0.001=100 \\]

Actual qualifying rows:

\\[ 1000 \\]

Q-error:

\\[ 1000/100=10 \\]

Compare actual optimizer estimates with this simple model.

The engines may use composite statistics, histograms, index information and other estimation mechanisms, so an actual estimate of exactly 100 is not guaranteed.

PostgreSQL extended statistics experiment:

```
CREATE STATISTICS st_obs_merchant_status
(
    dependencies,
    mcv
)

ON merchant_id, payment_status

FROM obs_payments;
```

```
ANALYZE obs_payments;
```

Observe whether estimates improve.

## **Laboratory 22 — Deliberate sort spill**

PostgreSQL:

```
SET work_mem = '1MB';
```

```
EXPLAIN
(
    ANALYZE,
    BUFFERS
)

SELECT
    payment_id,

    merchant_id,

    amount

FROM obs_payments

ORDER BY
    amount,
    payment_id;
```

Compare with a larger controlled session setting:

```
SET work_mem = '128MB';
```

Repeat, then:

```
RESET work_mem;
```

Inspect:

```
Sort Method
Disk usage
Temporary blocks read/written
Elapsed time
```

For SQL Server, compare actual sort spill warnings and grants using a suitable laboratory configuration.

For MySQL, investigate sort-buffer settings, filesort evidence and applicable sort-merge counters.

The same memory value does not imply the same allocation model across engines.

## **Laboratory 23 — SQL Server memory-grant concurrency**

Run several large grouping or sorting statements concurrently.

From another session:

```
SELECT *

FROM sys.dm_exec_query_memory_grants;
```

Record:

```
Requested memory
Granted memory
Maximum used memory
Grant waiting time
Concurrent query count
```

Then reduce unnecessary intermediate rows using an appropriate predicate or relational rewrite.

Compare admission delays and spills.

## **Laboratory 24 — CPU workload attribution**

Generate two query families:

```
A: Many inexpensive point lookups.
B: Fewer expensive aggregate queries.
```

Use the relevant engine-level profiler.

Compare rankings by:

```
Execution count
Average execution duration
Cumulative execution duration
CPU time where directly available
Logical reads
```

Observe why different workload objectives produce different optimization priorities.

## **Laboratory 25 — Storage latency and throughput**

Capture file or I/O counters at two timestamps.

Calculate:

\\[ IOPS=\Delta operations/\Delta seconds \\]

\\[ Throughput=\Delta bytes/\Delta seconds \\]

\\[ Latency=\Delta time/\Delta operations \\]

Compare database counters against operating-system tools such as:

```
iostat -xz 1
```

Where available.

Explain differences in measurement boundaries, cache behavior and I/O combination.

## **Laboratory 26 — Commit frequency and batching**

Use a disposable table and compare:

```
Variant A:
    10,000 individual committed updates.

Variant B:
    100 transactions containing 100 updates each.
```

Keep the actual logical modifications equivalent where possible.

Measure transaction duration, successful update rate, log generation and flush activity.

Batching changes the transaction atomicity boundary. Treat that difference explicitly rather than claiming the two variants are interchangeable for every business operation.

## **Laboratory 27 — Connection-pool saturation**

Configure a test application's pool size to 10 connections.

Generate concurrent requests with database connection hold times around:

```
10 ms
100 ms
500 ms
1,000 ms
```

Measure:

```
Connection acquisition latency
Database execution latency
Pool occupancy
Successful throughput
Timeout rate
```

Compare observed throughput with the simplified Little's Law capacity model.

## **Laboratory 28 — Sleeping root blocker**

Session A:

```
BEGIN;
```

Use the appropriate engine-specific begin syntax.

```
UPDATE obs_accounts

SET balance = balance - 100

WHERE account_id = 1;
```

Leave the transaction open without submitting another statement.

Start multiple conflicting modifications in other sessions.

Investigate the root blocker using the diagnostic SQL from Section 24.

Complete or roll back the original transaction and observe the recovery of waiting requests.

## **Laboratory 29 — Deadlock capture**

Session A locks account 1.

Session B locks account 2.

Then A requests account 2 while B requests account 1.

Capture the applicable engine evidence:

| Engine     | Diagnostic result                      |
| ---------- | -------------------------------------- |
| SQL Server | Deadlock XML graph                     |
| PostgreSQL | Deadlock error and server-log evidence |
| MySQL      | Latest detected deadlock report        |

Repeat using canonical account ordering.

Measure the difference between normal blocking and a circular dependency.

## **Laboratory 30 — Parameter sensitivity**

Choose two merchant values from the fixture with significantly different record populations.

Compare:

```
SELECT
    payment_id,
    amount

FROM obs_payments

WHERE merchant_id = :merchant_id;
```

Bind the parameter using the appropriate client or engine syntax.

Test selective and heavy-hitter parameters.

For SQL Server, inspect Query Store and applicable parameter-sensitive optimization.

For PostgreSQL, compare generic and custom plans.

For MySQL, compare actual plans and optimizer traces for representative values.

## **Laboratory 31 — OpenTelemetry trace correlation**

Instrument a small API or command-line application using the example from Section 26.

Create spans for:

```
Request
Connection acquisition
Database operation
Transaction commit
Response processing
```

Introduce a controlled blocking transaction.

Observe how application-level latency increases while database execution is waiting.

Compare trace evidence against engine-level blocking diagnostics.

## **Laboratory 32 — pgbench concurrency sweep**

Run pgbench at:

```
1, 8, 16, 32, 64 and 128 clients
```

Use the same data, duration and durability settings.

Collect achieved throughput, latency distribution, CPU, waits and I/O.

Plot the throughput and p99 curves.

Identify the highest measured throughput configuration that still satisfies your chosen SLO.

## **Laboratory 33 — sysbench concurrency sweep**

Run the same style of experiment against MySQL.

Compare:

```
oltp_read_only
oltp_read_write
oltp_point_select
```

Observe how the dominant resource changes with the workload mix.

For example, a point-select workload may become CPU-limited while a write-heavy workload becomes log or contention-limited.

## **Laboratory 34 — HammerDB cross-engine comparison**

Build comparable TPROC-C workloads on SQL Server, PostgreSQL and MySQL.

Document:

```
Physical hardware
Database version
Schema size
Virtual users
Durability
Isolation
NOPM
Response-time distribution
Resource consumption
```

Do not compare official TPC-C results with ordinary HammerDB measurements.

Use the same benchmark objective and relevant business guarantees.

## **Laboratory 35 — Full enterprise incident simulation**

Create a small payment workload with:

```
Account balance reads
Atomic debits and credits
Pending-payment queue
Settlement processing
Analytical merchant report
```

Inject one controlled problem at a time:

```
Missing composite index
Long-running transaction
Stale or inadequate statistics
Expensive analytical query
Small workspace
Excessive client concurrency
```

Use the complete investigation process.

For each scenario, produce a brief incident record:

```
Business impact:
Detection time:
Observed evidence:
Suspected cause:
Confirming experiment:
Mitigation:
Permanent correction:
Validation results:
```

## **Laboratory completion tracker**

### **Lesson 17 practical laboratories**

0 / 35

01 — Environment inventory

02 — Baseline execution plan

03 — Latency percentiles

04 — SLO and error budget

05 — SQL Server wait deltas

06 — Query Store baseline

07 — Query Store plan change

08 — Query Store mitigation

09 — SQL Server active requests

10 — Extended Events

11 — pg_stat_statements

12 — PostgreSQL historical snapshots

13 — PostgreSQL active waits

14 — pg_stat_io

15 — auto_explain

16 — MySQL digest profiling

17 — MySQL stage profiling

18 — MySQL sys schema

19 — Optimizer trace

20 — Cross-engine covering indexes

21 — Cardinality correlation

22 — Sort spills

23 — Memory-grant concurrency

24 — CPU workload attribution

25 — Storage latency

26 — Commit frequency

27 — Connection-pool saturation

28 — Sleeping root blocker

29 — Deadlock capture

30 — Parameter sensitivity

31 — OpenTelemetry tracing

32 — pgbench sweep

33 — sysbench sweep

34 — HammerDB comparison

35 — Enterprise incident simulation

&#x20;Copy laboratory checklist

# **36. Enterprise database observability architecture**

The previous sections focused on individual diagnostic mechanisms. A mature enterprise platform integrates them into a sustainable observability architecture.

## **36.1 Recommended logical architecture**

The architecture should preserve engine-specific evidence while normalizing measurements that can legitimately be compared.

For example, milliseconds can be normalized across engines, but SQL Server logical reads and MySQL examined rows are fundamentally different measurements.

## **36.2 Standard telemetry schema**

A conceptual cross-engine metric sample:

```
CREATE TABLE database_metric_samples
(
    collected_at_utc VARCHAR(40) NOT NULL,

    instance_id VARCHAR(100) NOT NULL,

    database_name VARCHAR(128),

    engine_name VARCHAR(30) NOT NULL,

    metric_name VARCHAR(150) NOT NULL,

    metric_type VARCHAR(20) NOT NULL,

    metric_unit VARCHAR(30) NOT NULL,

    metric_value DECIMAL(38,6) NOT NULL,

    counter_epoch VARCHAR(100)
);
```

The timestamp string is used here only to keep the teaching schema portable. A production implementation should use an appropriate native UTC timestamp representation.

A `counter_epoch` identifies the relevant reset or lifecycle boundary.

## **36.3 Query workload sample model**

```
CREATE TABLE database_query_samples
(
    collected_at_utc VARCHAR(40) NOT NULL,

    instance_id VARCHAR(100) NOT NULL,

    database_name VARCHAR(128),

    query_fingerprint VARCHAR(128),

    plan_identifier VARCHAR(128),

    execution_count BIGINT,

    total_elapsed_ms DECIMAL(38,6),

    total_cpu_ms DECIMAL(38,6),

    logical_read_count BIGINT,

    rows_examined BIGINT,

    temporary_io_bytes DECIMAL(38,0),

    counter_epoch VARCHAR(100)
);
```

Unavailable fields should be NULL rather than falsely reported as zero.

For example, pg_stat_statements does not directly provide an equivalent to SQL Server's per-query accumulated worker CPU counter.

## **36.4 Storage overhead calculation**

Suppose an observability platform collects:

```
Database instances: 100
Query fingerprints per instance: 1,000
Collection interval: 60 seconds
Modeled bytes per sample: 200
```

Daily samples:

\\[ 100\times1000\times1440 =144,000,000 \\]

Daily payload:

\\[ 144000000\times200 =28.8\text{ GB} \\]

Thirty-day payload:

\\[ 28.8\times30=864\text{ GB} \\]

This excludes indexes, replication, compression, storage metadata and other telemetry signals.

### **Observability storage-capacity model**

Database instances

**100**

Sampled query families per instance

**1,000**

Sampling interval

**60 seconds**

Retention period

**30 days**

Samples per day

# **144.00M**

Raw payload per day

# **28.80 GB**

Raw retained payload

# **864.00 GB**

Assumes 200 bytes per sample before compression, indexes and replication. The actual storage footprint depends on schema, cardinality and the telemetry backend.

Observability itself requires capacity engineering.

## **36.5 Proposed collection policy**

| Signal                    | Example collection policy                          |
| ------------------------- | -------------------------------------------------- |
| CPU and connection gauges | Every 10–30 seconds                                |
| Cumulative wait counters  | Every 30–60 seconds                                |
| Query workload summaries  | Every 1–5 minutes                                  |
| File I/O counters         | Every 30–60 seconds                                |
| Blocking relationships    | Event-driven or targeted sampling                  |
| Deadlock events           | Continuous bounded event capture                   |
| Actual execution plans    | Targeted sampling or incident-triggered collection |
| Distributed traces        | Risk- and volume-appropriate sampling              |
| SLO measurements          | Continuous application-level accounting            |

These are starting design choices, not mandatory frequencies.

Select intervals based on incident duration, telemetry cost, retention requirements and the diagnostic precision you need.

# **37. Production dashboard design**

An effective database dashboard should help engineers move from service impact to root cause.

## **37.1 Service overview dashboard**

### **Banking OLTP — example dashboard**

Illustrative incident

Payment processing service · example 30-minute window

Successful TPS

# **1,200**

−76% from baseline

p99 latency

# **2,500 ms**

Target: 200 ms

CPU utilization

# **32%**

Below normal peak

Pool occupancy

# **100%**

Acquisition queue growing

**Interval wait distribution**

Lock

**90.6%**

Transaction log

**4.1%**

Data I/O

**2.8%**

Other

**2.5%**

**Investigation priority**

The combination of low CPU, high latency, exhausted connections and lock-dominated waits warrants root-blocker investigation before capacity expansion.

## **37.2 Dashboard hierarchy**

| Dashboard         | Main questions                                                       |
| ----------------- | -------------------------------------------------------------------- |
| Business service  | Are payments succeeding within objectives?                           |
| Application       | Is the connection pool, network or downstream dependency slow?       |
| Database workload | Which query families dominate cost?                                  |
| Execution         | Which operators, plans and estimates are inefficient?                |
| Concurrency       | Who is waiting, who is blocking, and why?                            |
| Memory            | Are workspaces, caches or sessions causing pressure?                 |
| Storage           | Are I/O demand or operation latency increasing?                      |
| Durability        | Are commit and replication paths meeting requirements?               |
| Maintenance       | Are vacuum, checkpoints or scheduled jobs affecting foreground work? |
| Capacity          | How close is the system to sustainable workload limits?              |

# **38. Production observability anti-patterns**

| Anti-pattern                                              | Correct engineering practice                             |
| --------------------------------------------------------- | -------------------------------------------------------- |
| Monitor only CPU utilization                              | Measure service latency, throughput, waits and resources |
| Report only average latency                               | Preserve latency distributions and tail percentiles      |
| Average p99 values                                        | Merge compatible distributions or raw observations       |
| Analyze cumulative waits as current activity              | Calculate interval deltas                                |
| Ignore counter resets                                     | Preserve lifecycle and reset identities                  |
| Rank queries only by execution count                      | Rank by the relevant resource objective                  |
| Treat elapsed time as CPU time                            | Distinguish execution duration from worker CPU           |
| Assume a cached plan is historical evidence               | Preserve plan history explicitly                         |
| Assume a Query Store plan contains every actual execution | Collect targeted runtime operator evidence               |
| Treat every scan as inefficient                           | Evaluate selectivity and required relational work        |
| Treat every filesort as a disk spill                      | Inspect actual temporary-storage evidence                |
| Treat every buffer miss as physical I/O                   | Account for operating-system and storage caches          |
| Enable all diagnostic instrumentation                     | Use targeted, bounded collection                         |
| Use correlation as proof of causation                     | Establish mechanism and controlled validation            |
| Increase connection pools during blocking                 | Investigate connection hold time and root blockers       |
| Force plans without parameter testing                     | Validate representative parameter classes                |
| Kill the slowest query automatically                      | Determine whether it is victim or blocker                |
| Benchmark only maximum TPS                                | Apply latency, error and correctness constraints         |
| Compare different durability settings                     | Establish equivalent business guarantees                 |
| Collect unrestricted SQL literals                         | Apply approved redaction and sensitive-data controls     |
| Tune before validating correctness                        | Preserve results, transactions and financial invariants  |

# **39. Cross-engine observability cheat sheet**

## **39.1 Diagnostic mechanism matrix**

| Requirement                 | SQL Server                                 | PostgreSQL                                     | MySQL 8.4                                  |
| --------------------------- | ------------------------------------------ | ---------------------------------------------- | ------------------------------------------ |
| Historical query plans      | Query Store                                | External plan collection                       | External plan collection                   |
| Statement aggregates        | Query Store, query-stat DMVs               | pg_stat_statements                             | Digest summaries                           |
| Active query inspection     | dm_exec_requests                           | pg_stat_activity                               | events_statements_current                  |
| Active session inspection   | dm_exec_sessions                           | pg_stat_activity                               | threads                                    |
| Cumulative wait summaries   | dm_os_wait_stats                           | No directly equivalent comprehensive core view | Wait-summary tables                        |
| Current waits               | dm_os_waiting_tasks                        | pg_stat_activity wait events                   | events_waits_current                       |
| Historical event capture    | Extended Events                            | Server logs and extensions                     | Logs and Performance Schema history        |
| File I/O                    | dm_io_virtual_file_stats                   | pg_stat_io                                     | File summaries                             |
| Query workspace             | Memory grants DMV                          | work_mem, actual plans and temp I/O            | Memory and temporary-table instrumentation |
| Blocking chains             | Requests and transaction locks             | pg_blocking_pids                               | data_lock_waits                            |
| Deadlocks                   | XML deadlock reports                       | Server logs                                    | InnoDB status and logs                     |
| MVCC retention              | Version store/PVS                          | Vacuum and visibility horizons                 | Undo and purge                             |
| Actual execution plan       | Actual Showplan                            | EXPLAIN ANALYZE                                | EXPLAIN ANALYZE                            |
| Optimizer investigation     | Plans and applicable optimizer diagnostics | EXPLAIN, statistics and planner settings       | optimizer_trace                            |
| Native benchmark            | Various tools                              | pgbench                                        | sysbench commonly used                     |
| Cross-engine OLTP benchmark | HammerDB                                   | HammerDB                                       | HammerDB                                   |
| Distributed tracing         | OpenTelemetry                              | OpenTelemetry                                  | OpenTelemetry                              |

## **39.2 Measurement units reference**

| Measurement                                      | Common unit                                   |
| ------------------------------------------------ | --------------------------------------------- |
| SQL Server Query Store duration                  | Microseconds                                  |
| SQL Server dm_exec_query_stats CPU               | Microseconds                                  |
| SQL Server dm_exec_requests CPU                  | Milliseconds                                  |
| SQL Server wait statistics                       | Milliseconds                                  |
| SQL Server logical reads                         | Pages, normally 8 KiB                         |
| PostgreSQL pg_stat_statements execution time     | Milliseconds                                  |
| PostgreSQL EXPLAIN ANALYZE time                  | Milliseconds                                  |
| PostgreSQL block counts                          | Configured block size, normally 8 KiB         |
| MySQL Performance Schema timers                  | Picoseconds                                   |
| MySQL InnoDB default page size                   | 16 KiB                                        |
| OpenTelemetry database operation duration metric | Seconds under applicable semantic conventions |

Always verify the specific metric definition before converting it.

## **39.3 Essential formulas**

| Concept                    | Formula                                          |
| -------------------------- | ------------------------------------------------ |
| Counter delta              | New counter − previous counter                   |
| Event rate                 | Counter delta / elapsed seconds                  |
| Average operation duration | Delta duration / delta count                     |
| Weighted average           | Sum of value × weight / sum of weights           |
| CPU-core equivalents       | CPU seconds / wall-clock seconds                 |
| Workload CPU demand        | Calls/sec × CPU seconds/call                     |
| Cache-hit ratio            | Hits / (hits + misses)                           |
| Examined-row amplification | Examined rows / returned rows                    |
| Q-error                    | Larger of estimated/actual and actual/estimated  |
| IOPS                       | I/O operation delta / elapsed seconds            |
| Throughput                 | Byte delta / elapsed seconds                     |
| Average I/O duration       | I/O time delta / operation delta                 |
| Little's Law               | \\(L=\lambda W\\)                                |
| Error budget               | Eligible requests × (1 − SLO)                    |
| Burn rate                  | Observed bad-event fraction / permitted fraction |
| Speedup                    | Baseline duration / optimized duration           |
| Resource reduction         | 1 − optimized resource / baseline resource       |
| Throughput increase        | Optimized TPS / baseline TPS − 1                 |

These formulas require appropriate nonzero denominators and consistent measurement boundaries.

# **40. Production readiness checklist**

### **Enterprise observability readiness**

0/20

Business SLIs and SLOs are defined

Successful business TPS is distinguished from database transaction counters

Application and database latency are measured separately

p50, p95 and p99 distributions are preserved

Counter resets and lifecycle boundaries are tracked

Database telemetry units are normalized correctly

Historical query workload samples are retained

Important execution-plan changes can be investigated

Blocking and deadlock evidence is retained

CPU and scheduler pressure can be distinguished

Memory grants, temporary I/O and spills are observable

Data-file and log-file activity are separated

Connection-pool acquisition and hold times are measured

Database calls correlate with application traces

Sensitive SQL values are protected

Diagnostic overhead and retention are controlled

Representative benchmark workloads are reproducible

Financial invariants are independently validated

Incident mitigation and rollback procedures are documented

Monitoring works during database degradation

&#x20;Copy production checklist

# **41. Official technical references**

## **Microsoft SQL Server**

| Documentation                  | Subject                         |
| ------------------------------ | ------------------------------- |
| Query Store monitoring         | Historical query performance    |
| How Query Store collects data  | Runtime collection architecture |
| Query Store tuning             | Plan regressions and tuning     |
| Managing Query Store           | Capture and retention           |
| Query Store wait statistics    | Historical wait categories      |
| sys.dm_exec_query_stats        | Cached statement metrics        |
| sys.dm_os_wait_stats           | Cumulative waits                |
| Extended Events Quickstart     | Event capture                   |
| CREATE EVENT SESSION           | XE configuration                |
| SQL Server I/O troubleshooting | Storage diagnostics             |

## **PostgreSQL 18**

| Documentation                    | Subject                      |
| -------------------------------- | ---------------------------- |
| Monitoring Database Activity     | Observability overview       |
| Cumulative Statistics System     | Activity and I/O statistics  |
| pg_stat_statements               | Statement profiling          |
| Runtime Statistics Configuration | Collection settings          |
| auto_explain                     | Automatic plan capture       |
| EXPLAIN                          | Execution-plan investigation |
| pgbench                          | Workload benchmarking        |

## **MySQL 8.4**

| Documentation                  | Subject                      |
| ------------------------------ | ---------------------------- |
| Performance Schema             | Instrumentation architecture |
| Statement Digests              | Query normalization          |
| Performance Schema Quick Start | Configuration                |
| Statement Event Tables         | Runtime statements           |
| Query Profiling                | Stage-level profiling        |
| sys Schema                     | Diagnostic views             |
| Optimizer Tracing              | Optimizer reasoning          |
| EXPLAIN                        | Execution plans              |

## **Distributed tracing and benchmarking**

| Documentation                     | Subject                     |
| --------------------------------- | --------------------------- |
| OpenTelemetry Database Spans      | Database client tracing     |
| OpenTelemetry Database Metrics    | Database metric conventions |
| SQL Database Semantic Conventions | SQL instrumentation         |
| HammerDB Documentation            | Cross-engine benchmarking   |
| HammerDB TPROC-C Workload         | OLTP testing                |
| Comparing HammerDB Results        | NOPM and TPM                |
| Sysbench source and documentation | Scriptable benchmarking     |

**Validation scope:** I retained SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 as the reference platforms for continuity with our course. Version-dependent diagnostic mechanisms were checked against official documentation. The banking incidents, dashboard values, execution plans and benchmark results are illustrative, not measured production evidence. The SQL scripts, OpenTelemetry example and benchmark commands have not been executed against live instances in this lesson. Production collection frequencies, SLO targets, memory sizes and benchmark concurrency settings are illustrative design choices requiring workload-specific validation.

# **42. What you must remember from Lesson 17**

| Fundamental principle                         | Essential understanding                           |
| --------------------------------------------- | ------------------------------------------------- |
| Monitoring detects symptoms                   | Observability explains mechanisms                 |
| Percentiles expose tail latency               | Average latency alone is insufficient             |
| Cumulative counters need deltas               | Historical totals can hide current bottlenecks    |
| Query fingerprints enable attribution         | One query family can have multiple plans          |
| Query Store preserves history                 | DMVs expose complementary runtime evidence        |
| pg_stat_statements summarizes workload        | Actual plans reveal operator-level behavior       |
| Performance Schema provides instrumentation   | sys schema simplifies interpretation              |
| Optimizer trace explains selection            | Actual execution reveals estimation accuracy      |
| Waits identify resource delays                | They do not automatically establish root cause    |
| CPU and elapsed time differ                   | Parallelism and waiting affect interpretation     |
| Memory pressure is workload-dependent         | More workspace can reduce concurrency             |
| Storage demand and latency differ             | Measure IOPS, throughput and operation time       |
| Connection exhaustion can be secondary        | Investigate connection hold duration              |
| Blocking chains require root-blocker analysis | The slowest request may be a victim               |
| Correlation is not causation                  | Test a plausible mechanism                        |
| Benchmarks require equivalent conditions      | Include durability and correctness                |
| Successful TPS is the meaningful outcome      | Retries and failed transactions consume resources |

**The most important principle of Lesson 17 is that database performance troubleshooting is an evidence-driven engineering discipline. Never optimize a resource simply because its utilization is high. Identify the business impact, attribute the workload, understand the mechanism and validate the correction.**

# **Learning progress — Lessons 01–17**

01

Execution Plan Fundamentals

02

Reading Execution Plan Trees

03

Physical Access Operators

04

Join Algorithms

05

Sort, Aggregate, DISTINCT & Window Operators

06

Spool, Materialize & Memoize

07

Parallelism & Exchange Operators

08

Cardinality Estimation & Statistics

09

Cost-Based Optimization & Plan Search

10

Plan Caching & Adaptive Query Processing

11

Memory Architecture & Disk Spill Internals

12

CPU Scheduling, Waits & Runtime Diagnostics

13

Storage Engine, Logging & Recovery Internals

14

Advanced Index Engineering & Physical Design

15

Advanced SQL Rewriting & Relational Transformations

16

Advanced Transaction Processing, Isolation & MVCC

17

Database Observability & Production Troubleshooting

17 lessons covered. Practical laboratory completion and demonstrated engineering proficiency remain separate.

**Execution engine**

Lessons 01–07

**Query optimizer**

Lessons 08–10

**Runtime resource engineering**

Lessons 11–12

**Storage and recovery**

Lesson 13

**Physical database design**

Lesson 14

**Relational transformations**

Lesson 15

**Concurrency engineering**

Lesson 16

**Database reliability engineering**

Lesson 17

# **Next lesson — Lesson 18**

## **Advanced Database Scalability, Partitioning, Sharding & Distributed Query Processing**

So far, our lessons have primarily investigated the behavior and optimization of an individual database system.

The next stage is learning how to scale when a single database instance, table, storage subsystem or transaction-processing node can no longer efficiently support the required workload.

## **Proposed Lesson 18 roadmap**

| Topic                      | Deep-dive focus                                        |
| -------------------------- | ------------------------------------------------------ |
| Scalability theory         | Vertical versus horizontal scaling                     |
| Scalability limits         | Amdahl's Law and Universal Scalability Law             |
| Table partitioning         | Range, list and hash partitioning                      |
| SQL Server partitioning    | Partition functions, schemes and switching             |
| PostgreSQL partitioning    | Declarative partitioning and partition pruning         |
| MySQL partitioning         | Partition types, pruning and restrictions              |
| Partition elimination      | Compile-time and runtime elimination                   |
| Partition-wise joins       | Local versus cross-partition execution                 |
| Index architecture         | Aligned, local and global index concepts               |
| Sliding-window maintenance | Efficient historical retention                         |
| Sharding architecture      | Horizontal data distribution                           |
| Shard-key engineering      | Range, hash and directory-based routing                |
| Consistent hashing         | Virtual nodes and redistribution                       |
| Data skew                  | Hot shards, hot tenants and uneven load                |
| Distributed execution      | Scatter-gather and coordinator/worker architecture     |
| Distributed joins          | Broadcast, repartition and colocated joins             |
| Distributed aggregation    | Partial and final aggregation                          |
| Network cost               | Data transfer, shuffle and exchange calculations       |
| Distributed top-N          | Local reduction and global merge                       |
| Replication architecture   | Primary/replica and multi-primary approaches           |
| Read scaling               | Replica routing and stale reads                        |
| Distributed consistency    | Linearizability, causal and eventual consistency       |
| CAP and PACELC             | Consistency, availability and latency trade-offs       |
| Distributed transactions   | Two-phase commit and failure handling                  |
| Saga architecture          | Compensating operations and orchestration              |
| Rebalancing                | Online data migration and resharding                   |
| Multi-tenant banking       | Tenant isolation and shard routing                     |
| Distributed observability  | Cross-node plans, waits and network bottlenecks        |
| Enterprise case study      | Scaling a high-volume payment platform                 |
| Practical laboratories     | Partition pruning, skew, routing and distributed costs |

Start Lesson 18 — Database Scalability & Distributed Query Processing&#x20;
