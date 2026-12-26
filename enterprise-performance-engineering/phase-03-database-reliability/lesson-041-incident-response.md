# **Lesson 41 — Database Incident Response**

**Phase 03 — Database Reliability Engineering (DBRE)**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Curriculum progress

# **41 / 104**

39.4% curriculum coverage with this lesson

Phase 03 progress

# **9 / 12**

75% phase coverage

Previous lesson

**40 — Database Observability Engineering**

Current implementation

**BankDBRE v0.8 → v0.9**

Technical level: Senior / Principal Engineer · No knowledge assessment

This lesson connects everything we have developed throughout Phase 03: high availability, backup and recovery, disaster recovery, replication, maintenance, capacity planning and observability.

The objective is to build the engineering capability to diagnose, contain, mitigate and recover from production database incidents **without introducing additional availability failures or compromising financial transaction correctness.**

Technology scope:

- SQL Server 2022/2025 and Azure SQL.
- PostgreSQL 17/18.
- MySQL 8.4 LTS and InnoDB.
- Python incident orchestration.
- C#/.NET application resilience.
- OpenTelemetry, Prometheus, Grafana and Alertmanager.
- Enterprise banking transaction processing and reconciliation.

## **Lesson structure**

| Section | Engineering domain                             |
| ------- | ---------------------------------------------- |
| 01      | Incident response fundamentals                 |
| 02      | Mathematical foundations and business impact   |
| 03      | Incident management architecture               |
| 04      | Database incident investigation internals      |
| 05      | Cross-platform diagnostic engineering          |
| 06      | Database source-code investigation             |
| 07      | BankDBRE v0.9 implementation                   |
| 08      | Performance forensics and cascading failures   |
| 09      | Incident detection, correlation and evidence   |
| 10      | Production failure scenarios and runbooks      |
| 11      | Mitigation, remediation and guarded automation |
| 12      | Enterprise banking incident response           |
| 13      | Controlled incident laboratories               |
| 14      | Production readiness and operational learning  |
| 15      | Engineering decision matrices and ADR          |
| 16      | References, conclusions and next lesson        |

# **01 — Incident response fundamentals**

## **1.1 What is database incident response?**

Database incident response is the coordinated engineering process of detecting, investigating, containing and resolving an unplanned event that threatens a database-backed service's availability, performance, durability, consistency, security or recoverability.

It is considerably broader than database troubleshooting.

| Discipline                 | Primary responsibility                             |
| -------------------------- | -------------------------------------------------- |
| Monitoring                 | Detect known abnormal conditions                   |
| Observability              | Understand system behavior from telemetry          |
| Troubleshooting            | Investigate symptoms and hypotheses                |
| Incident response          | Coordinate investigation and safe recovery         |
| Problem management         | Eliminate recurring underlying problems            |
| Disaster recovery          | Recover from major infrastructure or regional loss |
| Business continuity        | Maintain critical business capabilities            |
| Security incident response | Contain and investigate security compromise        |

A production database can be technically online while the business service is experiencing a critical incident.

Examples include a database accepting connections but taking 30 seconds to commit payments, a replica returning stale account balances, or a successful failover that loses acknowledged financial transactions.

## **1.2 The incident response lifecycle**

The lifecycle is not strictly linear. Investigation and mitigation often proceed concurrently. Failed validation can return the incident to investigation or containment.

## **1.3 Events, alerts, incidents and problems**

Consider the following example:

```plaintext
Event:
    SQL Server query execution time increases.

Alert:
    Payment posting p99 latency exceeds its threshold.

Incident:
    Payment processing is materially degraded.

Problem:
    A parameter-sensitive execution plan causes
    excessive reads and worker consumption.

Corrective action:
    Redesign the query and implement plan regression tests.
```

An alert is not necessarily an incident. Multiple alerts may describe one incident, while a business incident may exist before any infrastructure alert fires.

## **1.4 Incident severity classification**

The following is an illustrative enterprise banking severity policy, not a regulatory requirement.

| Severity | Business impact                                                                            | Response                      |
| -------- | ------------------------------------------------------------------------------------------ | ----------------------------- |
| SEV-1    | Critical service outage, suspected financial corruption, split brain or material data loss | Immediate incident command    |
| SEV-2    | Significant degradation or partial critical-service outage                                 | Urgent coordinated response   |
| SEV-3    | Limited degradation with manageable business impact                                        | Assigned engineering response |
| SEV-4    | Minor operational issue without material customer impact                                   | Normal operational workflow   |

Severity must be determined by business impact, not solely by infrastructure utilization.

For example:

| Condition                                            | Possible severity                |
| ---------------------------------------------------- | -------------------------------- |
| CPU 95%, service meeting SLO                         | Operational warning              |
| CPU 40%, all payments blocked                        | SEV-1                            |
| Reporting replica delayed 10 minutes                 | SEV-3                            |
| Settlement replica delayed beyond contractual cutoff | SEV-1 or SEV-2                   |
| One confirmed duplicate financial posting            | Potential SEV-1                  |
| Backup failure with other valid recovery paths       | Depends on recovery exposure     |
| No recoverable backup or log chain                   | Critical recoverability incident |

Financial correctness incidents may require the highest response priority even when only a small number of transactions are affected.

## **1.5 Incident classification taxonomy**

A mature DBRE platform should classify incidents along several independent dimensions.

| Dimension            | Examples                                                 |
| -------------------- | -------------------------------------------------------- |
| Resource             | CPU, memory, storage, network, workers                   |
| Workload             | OLTP, reporting, batch, settlement                       |
| Database subsystem   | Optimizer, execution engine, locks, WAL, buffer pool     |
| Failure domain       | Instance, node, zone, region                             |
| Business capability  | Payments, balances, reconciliation                       |
| Reliability property | Availability, latency, durability, correctness           |
| Trigger              | Deployment, traffic, maintenance, infrastructure failure |
| Recovery requirement | Mitigation, failover, restore, reconciliation            |

Do not confuse the initial classification with the confirmed root cause.

## **1.6 Incident roles and responsibilities**

| Role                    | Responsibility                                         |
| ----------------------- | ------------------------------------------------------ |
| Incident commander      | Owns coordination, priorities and incident state       |
| Database technical lead | Leads database diagnosis and technical recovery        |
| Application lead        | Investigates application behavior and dependencies     |
| Operations lead         | Coordinates approved operational changes               |
| Communications lead     | Maintains stakeholder communications                   |
| Scribe                  | Records decisions, evidence and timeline               |
| Business owner          | Assesses customer and financial impact                 |
| Security lead           | Handles suspected compromise and evidence requirements |
| Recovery approver       | Authorizes high-risk recovery operations               |

During a major incident, the incident commander should not become the sole engineer investigating individual SQL statements. Coordination and technical investigation are separate responsibilities.

## **1.7 Mitigation versus remediation**

**Mitigation** reduces immediate harm. **Remediation** addresses the underlying defect.

| Incident              | Mitigation                                        | Remediation                                   |
| --------------------- | ------------------------------------------------- | --------------------------------------------- |
| Plan regression       | Force a previously validated plan                 | Correct query/index/statistics design         |
| Blocking              | Stop or cancel an identified blocking workload    | Shorten transactions and improve access paths |
| Connection exhaustion | Bound admission and retries                       | Fix connection lifecycle and pool sizing      |
| Replication lag       | Route consistency-sensitive reads to primary      | Improve transport/apply capacity              |
| Log exhaustion        | Restore safe log reuse or add controlled capacity | Correct retention and transaction behavior    |
| Corruption            | Isolate affected data and recover                 | Resolve storage or software fault             |

The fastest mitigation is not always the safest mitigation.

A database restart might temporarily reduce CPU usage while simultaneously destroying diagnostic evidence, creating a reconnect storm and initiating lengthy crash recovery.

**Preserve evidence when feasible, but never delay an essential safety intervention merely to collect more telemetry.**

# **02 — Mathematical foundations and business impact**

## **2.1 Incident response time model**

Define:

- \\(t_0\\): actual impact begins.
- \\(t_d\\): impact detected.
- \\(t_a\\): incident acknowledged.
- \\(t_m\\): mitigation becomes effective.
- \\(t_r\\): business service recovery validated.
- \\(t_c\\): incident closed.

Then:

\\[ T\_{\text{detect}}=t_d-t_0 \\]

\\[ T\_{\text{ack}}=t_a-t_d \\]

\\[ T\_{\text{mitigate}}=t_m-t_0 \\]

\\[ T\_{\text{recover}}=t_r-t_0 \\]

MTTR is ambiguous across organizations: it can mean mean time to repair, restore, recover or resolve. Define the metric explicitly rather than assuming the acronym has one meaning.

### **Illustrative incident timeline**

Detection

# **2 min**

Mitigation

# **7 min**

Recovery

# **10 min**

A database becoming reachable at 10:07 does not establish that the business recovered at 10:07. Transaction correctness, dependency recovery and sustained service performance must also be validated.

## **2.2 SLO error-budget consumption**

For an event-based availability SLO:

\\[ B=N(1-S) \\]

Where \\(N\\) is the eligible event count and \\(S\\) is the target SLO.

For 10 million monthly operations and a 99.99% SLO:

\\[ B=10^7(1-0.9999)=1000 \\]

An incident causing 800 failed operations consumes 80% of that monthly error budget.

Burn rate is:

\\[ R=\frac{\text{observed bad-event fraction}}{1-S} \\]

At a 2% failure rate and a 99.99% SLO:

\\[ R=\frac{0.02}{0.0001}=200 \\]

The service is consuming its budget at 200 times the sustainable rate for the observed traffic.

### **Incident impact calculator**

Availability SLO99.99%

Operations per second

Failed operation rate

5%

Incident duration

10 minutes

Estimated failed operations

# **60,000**

Error-budget burn rate

# **500×**

Illustrative model assuming constant traffic and failure rate, not measured production data.

## **2.3 Queue growth and cascading failure**

Let:

- \\(\lambda\\): arrival rate.
- \\(\mu\\): processing capacity.
- \\(Q\\): queued requests.

When arrival rate exceeds processing capacity:

\\[ \frac{dQ}{dt}=\lambda-\mu \\]

For 2,000 requests/s arriving at a database capable of processing only 1,200 requests/s during an incident:

\\[ Q(60)=800\times60=48,000 \\]

If capacity subsequently recovers to 2,400 requests/s while traffic remains at 2,000 requests/s:

\\[ T\_{\text{drain}}=\frac{48,000}{2,400-2,000}=120s \\]

The database may have recovered its normal processing capability, but the service still needs two minutes to drain the backlog.

015K30K45K60K01530456090120150180

This fluid approximation assumes constant rates, no abandonment and no retries.

## **2.4 Retry amplification**

With independent retryable failure probability \\(p\\) and at most \\(k\\) retries:

\\[ E[A]=\sum\_{i=0}^{k}p^i \\]

For three retries and \\(p=0.8\\):

\\[ E[A]=1+0.8+0.64+0.512=2.952 \\]

At 2,000 original requests/s, the expected attempted workload becomes 5,904 requests/s under those assumptions.

In real incidents, failures are correlated, so independent probability models may substantially underestimate synchronized retry behavior.

## **2.5 RPO, RTO and financial exposure**

RPO measures recoverable data loss exposure. RTO measures recovery duration against the defined recovery objective.

An asynchronous replication lag of 45 seconds at 1,500 committed transactions/s suggests:

\\[ 45\times1500=67,500 \\]

potential transactions in the lag window.

This is not proof that 67,500 transactions were lost. Actual loss must be determined from durable transaction identifiers, recovery positions and independent acknowledgement evidence.

Financial exposure also cannot be calculated reliably from transaction count alone. Payment values, currencies, settlement states and external effects matter.

# **03 — Incident management architecture**

## **3.1 Enterprise incident response platform**

A production incident management platform should integrate observability, incident coordination, operational automation and business validation without allowing unrestricted telemetry-driven changes to critical infrastructure.

### **Architectural separation**

| Plane                  | Responsibility                              |
| ---------------------- | ------------------------------------------- |
| Telemetry plane        | Collect measurements and events             |
| Detection plane        | Identify abnormal behavior                  |
| Incident control plane | Coordinate incident state and ownership     |
| Policy plane           | Decide which operations are permitted       |
| Execution plane        | Perform authorized operational changes      |
| Validation plane       | Verify technical and business recovery      |
| Evidence plane         | Preserve investigation and decision records |

An important architectural rule is that a compromised or malfunctioning monitoring system should not automatically gain unrestricted database administrative access.

## **3.2 Incident state machine**

\#chatgpt-mermaid-\_r_6ul\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6ul\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ul\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6ul\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6ul\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6ul\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6ul\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6ul\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6ul\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6ul\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6ul\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ul\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ul\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6ul\_ p{margin:0;}#chatgpt-mermaid-\_r_6ul\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ul\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6ul\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6ul\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6ul\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_6ul\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_6ul\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_6ul\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_6ul\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6ul\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6ul\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_6ul\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_6ul\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_6ul\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ul\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_6ul\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_6ul\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ul\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ul\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6ul\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6ul\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6ul\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6ul\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_6ul\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_6ul\_ .cluster-label,#chatgpt-mermaid-\_r_6ul\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6ul\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6ul\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_6ul\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6ul\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_6ul\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_6ul\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_6ul\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_6ul\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ul\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6ul\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ul\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6ul\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}DetectedTriagedDeclaredDismissedInvestigatingMitigatingValidatingRecoveredResolvedPostmortemClosedValidation failedValidation passed

Each transition should define its authorized actor, required evidence, preconditions, side effects, audit requirements and failure behavior.

For example, transitioning from `VALIDATING` to `RECOVERED` may require:

- Payment availability and latency within recovery thresholds.
- No unresolved split-brain condition.
- Correct database writer identity.
- Financial reconciliation completed.
- Critical dependencies operational.
- Unknown remediation outcomes resolved.
- Required business and technical approvals recorded.

## **3.3 Incident data model**

A production incident management database could contain the following entities.

| Entity             | Important attributes                        |
| ------------------ | ------------------------------------------- |
| Incident           | ID, service, severity, state, commander     |
| Alert              | Fingerprint, source, first seen, last seen  |
| IncidentAlert      | Incident-to-alert relationship              |
| TimelineEvent      | Timestamp, actor, event type                |
| Evidence           | Artifact URI, checksum, collection metadata |
| Hypothesis         | Statement, supporting and opposing evidence |
| RemediationAction  | Target, parameters, risk, idempotency key   |
| Approval           | Approver, action hash, expiration           |
| ActionAttempt      | Execution state, outcome, fencing epoch     |
| RecoveryValidation | SLI, integrity and reconciliation results   |
| CorrectiveAction   | Owner, priority, due date, verification     |

The incident management database itself should not depend exclusively on the database cluster it is responsible for recovering.

## **3.4 On-call engineering**

A mature on-call operating model includes primary and secondary responders, documented escalation paths, current service ownership, access to production diagnostics, tested emergency credentials, shift handovers and sustainable paging policies.

The objective is not to make engineers available continuously. It is to ensure that incidents reach appropriately equipped responders within defined operational objectives.

# **04 — Database incident investigation internals**

## **4.1 Hypothesis-driven troubleshooting**

An inexperienced investigation often follows this pattern:

```plaintext
Observe high CPU
    → Assume missing index
    → Create index
    → Observe another symptom
    → Restart database
```

A disciplined investigation follows:

```plaintext
Observe symptom
    → Establish business impact
    → Collect baseline and incident evidence
    → Form competing hypotheses
    → Predict observable consequences
    → Test with minimally invasive diagnostics
    → Reject or strengthen hypotheses
    → Select bounded mitigation
    → Validate the result
```

For example, high CPU could result from a query plan regression, increased legitimate traffic, inefficient compilation, spinlock contention, parallel execution, retry amplification or maintenance activity.

| Hypothesis             | Expected evidence                     | Evidence against                 |
| ---------------------- | ------------------------------------- | -------------------------------- |
| Plan regression        | New plan, higher reads/execution      | Stable plans and resource use    |
| Traffic surge          | Increased original request rate       | Stable original request rate     |
| Retry storm            | Attempts rise faster than operations  | Stable attempts/operation ratio  |
| Compilation storm      | Compilation rate and CPU rise         | Stable compilation rate          |
| Maintenance contention | Overlapping maintenance activity      | No matching maintenance workload |
| Blocking cascade       | Long wait chains, growing concurrency | No meaningful lock waits         |

Correlation alone is insufficient to establish causality.

## **4.2 The database execution resource model**

A bottleneck in a lower layer can produce symptoms in every higher layer.

For instance, slow transaction log flushes can increase transaction duration, extend lock ownership, increase blocked sessions, consume workers and connections, trigger application timeouts and cause retries.

The visible connection exhaustion may therefore be a secondary failure rather than the original cause.

## **4.3 CPU saturation**

Common causes include excessive logical reads, inefficient joins, sorting, aggregation, compilation, excessive parallelism, expression evaluation, compression, encryption and contention.

CPU investigation must distinguish:

| Signal                                        | Interpretation                  |
| --------------------------------------------- | ------------------------------- |
| High CPU, growing runnable queue              | CPU scheduling pressure         |
| High CPU, stable latency                      | Possibly productive utilization |
| Low CPU, high request latency                 | Likely waiting elsewhere        |
| High CPU per execution                        | Expensive individual query      |
| Stable CPU per execution, increased total CPU | Workload volume growth          |
| Increased CPU and falling throughput          | Contention or inefficient work  |

For a query executed \\(f\\) times per second with mean CPU consumption \\(c\\) seconds:

\\[ C\_{\text{cores}}=f\times c \\]

A query executed 500 times/s using 20 ms of CPU per execution requires approximately ten CPU cores of execution capacity.

Parallel queries can consume more CPU time than elapsed wall-clock time.

## **4.4 Worker exhaustion**

Worker exhaustion occurs when execution requests cannot obtain the workers required to proceed.

SQL Server's `THREADPOOL` wait is a particularly important indicator.

A common failure sequence is:

```plaintext
Long blocking transaction
    → Hundreds of blocked requests
    → Worker resources become occupied
    → New requests cannot obtain workers
    → Monitoring queries become delayed
    → Application timeouts and retries
```

Increasing worker limits without resolving the underlying blockage can increase resource consumption and worsen the incident.

PostgreSQL generally uses a backend-process architecture rather than SQL Server's equivalent worker pool. MySQL commonly uses connection threads or a configured thread-pool implementation. Their resource-exhaustion mechanisms must not be treated as identical.

## **4.5 Memory pressure**

Memory pressure has several distinct forms.

| Memory category           | Possible failure                       |
| ------------------------- | -------------------------------------- |
| Buffer pool               | Increased physical reads               |
| Query execution workspace | Memory grant waits and spills          |
| Plan cache                | Recompilation and cache churn          |
| Connection memory         | Excessive concurrent sessions          |
| OS memory                 | Paging, reclaim or process termination |
| Container memory          | cgroup throttling or OOM termination   |

SQL Server `RESOURCE_SEMAPHORE` waits indicate query execution memory grant contention, not necessarily general buffer pool exhaustion.

PostgreSQL `work_mem` applies to individual eligible execution operations, potentially multiplied by concurrent queries and parallel workers.

MySQL connection-specific buffers and temporary execution structures can similarly produce workload-dependent memory growth.

### **Illustrative concurrency calculation**

Suppose 200 PostgreSQL queries each execute three memory-intensive operators, with `work_mem = 64 MB`.

A simple upper-envelope calculation is:

\\[ 200\times3\times64=38,400\text{ MB} \\]

This is approximately 37.5 GiB before shared buffers and other memory consumers.

It is not an exact memory prediction: operator lifetimes, hash memory multipliers, parallel workers and actual allocation behavior must be considered.

## **4.6 Storage latency**

Distinguish storage capacity, IOPS, throughput, latency and queue depth.

A storage volume may have unused capacity while its IOPS or throughput limit is exhausted.

Using Little's Law:

\\[ L=\lambda W \\]

At 10,000 I/O operations/s and 20 ms mean latency:

\\[ L=10,000\times0.020=200 \\]

Approximately 200 I/O operations are outstanding in a stable system under the assumptions of the model.

Common symptoms include SQL Server `PAGEIOLATCH_*` and `WRITELOG`, PostgreSQL I/O-related wait events, and MySQL Performance Schema file I/O waits.

## **4.7 Transaction log, WAL and undo pressure**

| Engine     | Retention mechanism                            | Typical incident                 |
| ---------- | ---------------------------------------------- | -------------------------------- |
| SQL Server | Transaction log reuse and truncation           | Log cannot truncate              |
| PostgreSQL | WAL recycling, archiving and replication slots | `pg_wal` growth                  |
| MySQL      | Redo capacity, binary logs and undo history    | Checkpoint pressure or purge lag |

These are related durability and retention mechanisms, but they are not interchangeable.

A long-running transaction can prevent SQL Server log truncation, retain PostgreSQL tuple versions and contribute to WAL retention in particular replication configurations, or prevent InnoDB purge from removing obsolete versions.

The correct mitigation depends on which retention dependency is responsible.

# **05 — Cross-platform diagnostic engineering**

All diagnostic examples below are intended for appropriately authorized sessions. Their availability and visibility depend on engine version, configuration and permissions.

The diagnostic queries are examples; they have not been executed against live database servers in this lesson.

## **5.1 SQL Server incident investigation**

### **Step 1 — Active requests**

```sql
SELECT
    r.session_id,
    r.request_id,
    r.status,
    r.command,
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
    DB_NAME(r.database_id) AS database_name,
    r.sql_handle,
    r.plan_handle
FROM sys.dm_exec_requests AS r
WHERE r.session_id <> @@SPID
ORDER BY r.total_elapsed_time DESC;
```

This identifies active requests but does not provide a complete picture of sleeping sessions holding open transactions.

### **Step 2 — Sessions and transaction ownership**

```sql
SELECT
    s.session_id,
    s.status,
    s.login_name,
    s.host_name,
    s.program_name,
    s.open_transaction_count,
    s.last_request_start_time,
    s.last_request_end_time,
    c.connect_time
FROM sys.dm_exec_sessions AS s
LEFT JOIN sys.dm_exec_connections AS c
    ON c.session_id = s.session_id
WHERE s.is_user_process = 1
ORDER BY s.open_transaction_count DESC;
```

A sleeping session with an open transaction can be the root blocker even though it is absent from the active-request list.

### **Step 3 — Worker and scheduler pressure**

```sql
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
WHERE status = 'VISIBLE ONLINE';
```

Repeated samples are more informative than a single snapshot.

### **Step 4 — Query memory grants**

```sql
SELECT
    session_id,
    request_id,
    requested_memory_kb,
    granted_memory_kb,
    required_memory_kb,
    used_memory_kb,
    max_used_memory_kb,
    wait_time_ms,
    grant_time,
    dop
FROM sys.dm_exec_query_memory_grants
ORDER BY requested_memory_kb DESC;
```

Investigate both requests waiting for grants and requests holding unusually large grants.

### **Step 5 — Wait statistics**

```sql
SELECT TOP (30)
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms,
    wait_time_ms - signal_wait_time_ms
        AS resource_wait_time_ms
FROM sys.dm_os_wait_stats
ORDER BY wait_time_ms DESC;
```

Instance wait statistics are cumulative. Capture deltas across a known interval, accounting for restarts and counter resets.

Do not clear production wait statistics merely to simplify an investigation.

### **Important SQL Server waits**

| Wait                     | Investigation direction                     |
| ------------------------ | ------------------------------------------- |
| `SOS_SCHEDULER_YIELD`    | CPU-intensive execution                     |
| `THREADPOOL`             | Worker availability                         |
| `RESOURCE_SEMAPHORE`     | Execution memory grants                     |
| `LCK_M_X`                | Exclusive lock acquisition                  |
| `LCK_M_S`                | Shared lock acquisition                     |
| `PAGEIOLATCH_SH`         | Data page read latency                      |
| `PAGELATCH_EX`           | In-memory page contention                   |
| `WRITELOG`               | Transaction log flush                       |
| `HADR_SYNC_COMMIT`       | Synchronous replica commit acknowledgement  |
| `ASYNC_NETWORK_IO`       | Result consumption or network-related delay |
| `CXPACKET`, `CXCONSUMER` | Parallel execution coordination             |

A wait type is an investigative clue, not a complete diagnosis.

### **Step 6 — File I/O statistics**

```sql
SELECT
    DB_NAME(v.database_id) AS database_name,
    f.name AS logical_file,
    f.type_desc,
    v.num_of_reads,
    v.num_of_writes,
    v.io_stall_read_ms,
    v.io_stall_write_ms,
    CAST(v.io_stall_read_ms AS decimal(20,2))
        / NULLIF(v.num_of_reads, 0)
        AS avg_read_ms,
    CAST(v.io_stall_write_ms AS decimal(20,2))
        / NULLIF(v.num_of_writes, 0)
        AS avg_write_ms
FROM sys.dm_io_virtual_file_stats(NULL, NULL) AS v
JOIN sys.master_files AS f
    ON f.database_id = v.database_id
   AND f.file_id = v.file_id;
```

Use interval deltas for incident analysis rather than relying on averages accumulated since instance startup.

### **Step 7 — Transaction log exhaustion**

```sql
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases
ORDER BY name;
```

Inside the affected database:

```sql
SELECT
    total_log_size_in_bytes,
    used_log_space_in_bytes,
    used_log_space_in_percent,
    log_space_in_bytes_since_last_backup
FROM sys.dm_db_log_space_usage;
```

Possible log reuse waits include:

| Reuse wait             | Investigation                        |
| ---------------------- | ------------------------------------ |
| `LOG_BACKUP`           | Log backup continuity                |
| `ACTIVE_TRANSACTION`   | Long-running transaction             |
| `AVAILABILITY_REPLICA` | Replica progress                     |
| `REPLICATION`          | Replication or CDC-related retention |
| `CHECKPOINT`           | Checkpoint and recovery conditions   |

Never assume shrinking the log file resolves a log reuse problem.

## **5.2 SQL Server Query Store forensics**

Query Store is especially useful when the expensive execution has already completed.

```sql
DECLARE @incident_start datetimeoffset =
    DATEADD(HOUR, -2, SYSDATETIMEOFFSET());

SELECT
    q.query_id,
    p.plan_id,
    p.is_forced_plan,
    SUM(rs.count_executions) AS executions,
    SUM(
        CONVERT(float, rs.avg_duration)
        * rs.count_executions
    ) / NULLIF(SUM(rs.count_executions), 0)
        / 1000.0 AS weighted_avg_duration_ms,
    SUM(
        CONVERT(float, rs.avg_cpu_time)
        * rs.count_executions
    ) / NULLIF(SUM(rs.count_executions), 0)
        / 1000.0 AS weighted_avg_cpu_ms,
    SUM(
        CONVERT(float, rs.avg_logical_io_reads)
        * rs.count_executions
    ) / NULLIF(SUM(rs.count_executions), 0)
        AS weighted_avg_logical_reads
FROM sys.query_store_query AS q
JOIN sys.query_store_plan AS p
    ON p.query_id = q.query_id
JOIN sys.query_store_runtime_stats AS rs
    ON rs.plan_id = p.plan_id
JOIN sys.query_store_runtime_stats_interval AS i
    ON i.runtime_stats_interval_id =
       rs.runtime_stats_interval_id
WHERE i.end_time >= @incident_start
  AND rs.execution_type = 0
GROUP BY
    q.query_id,
    p.plan_id,
    p.is_forced_plan
ORDER BY weighted_avg_cpu_ms DESC;
```

The query uses weighted averages instead of averaging averages. Its interval filter may include executions from a partially overlapping interval.

Investigate:

- Changes in `plan_id`.
- Runtime differences for comparable parameter distributions.
- CPU and logical read amplification.
- Plan forcing failures.
- Query Store capture and storage status.
- Runtime statistics intervals and execution counts.

### **Controlled plan forcing**

After validating the previous plan:

```sql
EXEC sys.sp_query_store_force_plan
    @query_id = 42,
    @plan_id = 17;
```

Rollback:

```sql
EXEC sys.sp_query_store_unforce_plan
    @query_id = 42,
    @plan_id = 17;
```

The identifiers are illustrative. Never copy them into an actual production incident without verifying the target query and plan.

Plan forcing is a mitigation, not proof that the original query defect has been fixed.

## **5.3 SQL Server deadlock evidence**

SQL Server's default `system_health` Extended Events session commonly captures `xml_deadlock_report` events.

A deadlock graph provides:

| Component       | Meaning                              |
| --------------- | ------------------------------------ |
| Victim list     | Transaction selected for termination |
| Process list    | Participating execution contexts     |
| Resource list   | Contested resources                  |
| Owner list      | Current lock owners                  |
| Waiter list     | Requested lock owners                |
| Execution stack | Statements involved                  |

Collect the relevant Extended Events files or ring-buffer evidence before retention removes the event.

Deadlock investigation should focus on transaction access order, index design, lock acquisition behavior, isolation level and transaction duration.

## **5.4 PostgreSQL incident investigation**

### **Active backend inspection**

```sql
SELECT
    pid,
    datname,
    usename,
    application_name,
    backend_type,
    state,
    wait_event_type,
    wait_event,
    now() - xact_start AS transaction_age,
    now() - query_start AS query_age,
    backend_xmin,
    pg_blocking_pids(pid) AS blockers
FROM pg_stat_activity
WHERE pid <> pg_backend_pid()
ORDER BY xact_start NULLS LAST;
```

Pay particular attention to:

```plaintext
active
idle in transaction
idle in transaction (aborted)
```

An idle transaction can retain snapshots and locks without actively executing a query.

### **Blocking relationships**

```sql
SELECT
    blocked.pid AS blocked_pid,
    blocker.pid AS blocker_pid,
    blocked.wait_event_type,
    blocked.wait_event,
    now() - blocked.query_start AS blocked_query_age,
    now() - blocker.xact_start AS blocker_xact_age,
    blocker.state AS blocker_state
FROM pg_stat_activity AS blocked
CROSS JOIN LATERAL
    unnest(pg_blocking_pids(blocked.pid))
    AS b(blocker_pid)
JOIN pg_stat_activity AS blocker
    ON blocker.pid = b.blocker_pid;
```

For large incidents, capture these relationships and construct a blocking graph offline rather than repeatedly executing expensive diagnostic queries.

### **Statement-level workload analysis**

Requires `pg_stat_statements` to be installed and configured.

```sql
SELECT
    queryid,
    calls,
    total_exec_time,
    mean_exec_time,
    rows,
    shared_blks_hit,
    shared_blks_read,
    temp_blks_read,
    temp_blks_written,
    wal_bytes
FROM pg_stat_statements
ORDER BY total_exec_time DESC
LIMIT 30;
```

Use differences between snapshots to identify incident-period consumption.

`pg_stat_statements` does not provide SQL Server Query Store's native historical plan repository. Plan evidence must be collected separately through mechanisms such as `auto_explain`, controlled `EXPLAIN`, or external monitoring.

### **I/O investigation**

```sql
SELECT
    backend_type,
    object,
    context,
    reads,
    read_time,
    writes,
    write_time,
    fsyncs,
    fsync_time
FROM pg_stat_io
ORDER BY read_time DESC NULLS LAST;
```

`pg_stat_io` was introduced in PostgreSQL 16. Exact columns and coverage vary by major version. I/O timing requires relevant timing configuration.

### **Replication and WAL retention**

```sql
SELECT
    application_name,
    state,
    sync_state,
    sent_lsn,
    write_lsn,
    flush_lsn,
    replay_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        replay_lsn
    ) AS replay_gap_bytes
FROM pg_stat_replication;
```

Inspect slots:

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
    ) AS retained_wal_bytes
FROM pg_replication_slots
WHERE restart_lsn IS NOT NULL;
```

A stalled slot can retain substantial WAL. Dropping it may destroy a consumer's ability to resume from its previous position and must be treated as a potentially disruptive operation.

### **Vacuum and old transactions**

```sql
SELECT
    schemaname,
    relname,
    n_live_tup,
    n_dead_tup,
    last_autovacuum,
    last_autoanalyze,
    autovacuum_count
FROM pg_stat_user_tables
ORDER BY n_dead_tup DESC
LIMIT 30;
```

These tuple counts are estimates, not exact physical row counts.

Inspect transaction ID age:

```sql
SELECT
    datname,
    age(datfrozenxid) AS xid_age
FROM pg_database
ORDER BY xid_age DESC;
```

Do not indiscriminately cancel anti-wraparound vacuum activity during a performance incident.

## **5.5 PostgreSQL controlled cancellation**

Cancel the currently executing statement:

```sql
SELECT pg_cancel_backend(12345);
```

Terminate the backend session:

```sql
SELECT pg_terminate_backend(12345);
```

These operations have different consequences. Cancellation does not necessarily end the session or immediately release all transaction-owned resources.

Before executing either operation, verify the PID, backend start time, application identity, current statement and business role. PIDs can be reused.

## **5.6 MySQL InnoDB incident investigation**

### **Connection and execution pressure**

```sql
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Threads_connected',
    'Threads_running',
    'Max_used_connections',
    'Aborted_connects',
    'Connection_errors_max_connections'
);
```

Interpret connected and actively running threads separately.

### **Current statements**

```sql
SELECT
    t.PROCESSLIST_ID,
    t.PROCESSLIST_USER,
    t.PROCESSLIST_DB,
    t.PROCESSLIST_COMMAND,
    t.PROCESSLIST_TIME,
    t.PROCESSLIST_STATE,
    e.EVENT_NAME,
    e.TIMER_WAIT,
    e.ROWS_EXAMINED,
    e.ROWS_SENT
FROM performance_schema.threads AS t
LEFT JOIN
    performance_schema.events_statements_current AS e
    ON e.THREAD_ID = t.THREAD_ID
WHERE t.TYPE = 'FOREGROUND'
ORDER BY t.PROCESSLIST_TIME DESC;
```

Performance Schema timer values are generally normalized to picoseconds.

### **Statement digest investigation**

```sql
SELECT
    SCHEMA_NAME,
    DIGEST,
    COUNT_STAR,
    SUM_TIMER_WAIT / 1000000000000
        AS total_seconds,
    AVG_TIMER_WAIT / 1000000000
        AS avg_ms,
    SUM_ROWS_EXAMINED,
    SUM_ROWS_SENT,
    SUM_CREATED_TMP_DISK_TABLES
FROM
    performance_schema.events_statements_summary_by_digest
ORDER BY SUM_TIMER_WAIT DESC
LIMIT 30;
```

Use snapshot differences to isolate the incident interval.

### **Lock waits**

```sql
SELECT
    waiting_pid,
    blocking_pid,
    locked_table,
    locked_index,
    waiting_lock_mode,
    blocking_lock_mode,
    wait_age_secs
FROM sys.innodb_lock_waits
ORDER BY wait_age_secs DESC;
```

Lower-level evidence is available through:

```sql
SELECT *
FROM performance_schema.data_lock_waits;
```

### **Long-running InnoDB transactions**

```sql
SELECT
    trx_id,
    trx_state,
    trx_started,
    trx_wait_started,
    trx_mysql_thread_id,
    trx_rows_locked,
    trx_rows_modified
FROM information_schema.innodb_trx
ORDER BY trx_started;
```

### **Undo and purge investigation**

```sql
SELECT
    NAME,
    COUNT,
    STATUS
FROM information_schema.innodb_metrics
WHERE NAME IN (
    'trx_rseg_history_len',
    'log_waits',
    'lock_deadlocks',
    'lock_timeouts'
);
```

Inspect:

```sql
SHOW ENGINE INNODB STATUS;
```

The history list length is an internal measure of retained undo history. It is not a direct count of obsolete rows or retained bytes.

### **Replication investigation**

```sql
SHOW REPLICA STATUS;
```

Additional worker-level diagnostics:

```sql
SELECT
    CHANNEL_NAME,
    WORKER_ID,
    SERVICE_STATE,
    LAST_ERROR_NUMBER,
    LAST_ERROR_MESSAGE,
    LAST_APPLIED_TRANSACTION,
    APPLYING_TRANSACTION
FROM
    performance_schema.replication_applier_status_by_worker;
```

Do not rely exclusively on `Seconds_Behind_Source`. Investigate receiver progress, applier progress, errors, GTID continuity and source-side transaction generation.

### **Controlled cancellation**

```sql
KILL QUERY 12345;
```

Terminate the connection:

```sql
KILL CONNECTION 12345;
```

Killing a statement and killing a connection have different transaction and rollback consequences.

## **5.7 Cross-engine diagnostic reference**

| Diagnostic area       | SQL Server                     | PostgreSQL             | MySQL                          |
| --------------------- | ------------------------------ | ---------------------- | ------------------------------ |
| Active execution      | `dm_exec_requests`             | `pg_stat_activity`     | Performance Schema             |
| Historical statements | Query Store                    | `pg_stat_statements`   | Statement digests              |
| Blocking              | DMVs                           | `pg_blocking_pids`     | `data_lock_waits`              |
| Deadlocks             | Extended Events                | Server logs            | InnoDB status/logs             |
| I/O                   | Virtual file statistics        | `pg_stat_io`           | File I/O instruments           |
| Execution memory      | Memory grant DMVs              | Plans and temp I/O     | Memory instruments             |
| Log retention         | `log_reuse_wait_desc`          | WAL slots/archive      | Redo/binlog/undo diagnostics   |
| Replication           | HADR DMVs                      | `pg_stat_replication`  | Replication Performance Schema |
| Cancel statement      | Client cancellation mechanisms | `pg_cancel_backend`    | `KILL QUERY`                   |
| Terminate session     | `KILL`                         | `pg_terminate_backend` | `KILL CONNECTION`              |

# **06 — Database source-code investigation**

## **6.1 Why source-code investigation matters**

Database documentation describes supported behavior. Source-code investigation can explain why particular failure modes occur.

For incident response, useful questions include how a blocked request is queued, how deadlocks are detected, when cancellation is checked, how rollback releases resources, and how a backend or worker becomes eligible to execute again.

## **6.2 PostgreSQL source-code map**

| Source location                         | Investigation subject                   |
| --------------------------------------- | --------------------------------------- |
| `src/backend/storage/lmgr/lock.c`       | Heavyweight locking                     |
| `src/backend/storage/lmgr/deadlock.c`   | Deadlock detection                      |
| `src/backend/storage/lmgr/proc.c`       | Process wait and lock coordination      |
| `src/backend/storage/lmgr/lwlock.c`     | Lightweight locking                     |
| `src/backend/storage/buffer/bufmgr.c`   | Buffer management                       |
| `src/backend/access/transam/xlog.c`     | WAL processing                          |
| `src/backend/access/transam/xact.c`     | Transaction lifecycle                   |
| `src/backend/postmaster/autovacuum.c`   | Autovacuum orchestration                |
| `src/backend/replication/walsender.c`   | WAL transmission                        |
| `src/backend/replication/walreceiver.c` | WAL reception                           |
| `src/backend/tcop/postgres.c`           | Query processing and interrupt handling |

A useful source investigation begins with `ProcessInterrupts()` and follows how cancellation requests become execution errors at interruptible points.

Cancellation is cooperative at relevant engine execution points; it is not necessarily instantaneous termination.

## **6.3 MySQL InnoDB source-code map**

| Source location                      | Investigation subject                 |
| ------------------------------------ | ------------------------------------- |
| `storage/innobase/lock/lock0lock.cc` | Lock manager                          |
| `storage/innobase/lock/lock0wait.cc` | Lock waits and deadlock investigation |
| `storage/innobase/trx/trx0trx.cc`    | Transaction management                |
| `storage/innobase/trx/trx0roll.cc`   | Rollback                              |
| `storage/innobase/trx/trx0purge.cc`  | Undo purge                            |
| `storage/innobase/buf/buf0buf.cc`    | Buffer pool                           |
| `storage/innobase/buf/buf0flu.cc`    | Dirty-page flushing                   |
| `storage/innobase/log/`              | Redo log subsystem                    |
| `storage/innobase/row/row0sel.cc`    | Row selection                         |
| `sql/sql_class.cc`                   | Server thread/session behavior        |

Investigate how a transaction is marked for interruption, how lock waits are interrupted and how rollback work continues after cancellation.

## **6.4 SQL Server internal investigation**

SQL Server is proprietary. Its engine source code is not generally available for this type of investigation.

Use supported external evidence:

| Internal subsystem | Observable evidence                           |
| ------------------ | --------------------------------------------- |
| SQLOS scheduler    | Scheduler DMVs and wait statistics            |
| Lock manager       | Lock DMVs and deadlock graphs                 |
| Optimizer          | Showplan XML and Query Store                  |
| Memory manager     | Memory clerks and grant DMVs                  |
| Storage engine     | File statistics and I/O waits                 |
| Log manager        | Log DMVs and log-related waits                |
| HADR subsystem     | Availability replica DMVs and Extended Events |

Distinguish documented behavior from inferred internal implementation.

The source locations above are a study map. No current source checkout was inspected or compiled during this lesson.

# **07 — Build from scratch: BankDBRE v0.9**

## **7.1 Implementation milestone**

We are extending the actual BankDBRE v0.8 package from Lesson 40 rather than creating an unrelated incident response project.

## **BankDBRE v0.9**

Incident response policy simulator

84 tests passed

Inherited tests

# **75**

New tests

# **9**

Execution time

# **0.108s**

&#x20; Download BankDBRE v0.9Actual Python unittest execution. Archive integrity also verified.

Download the complete BankDBRE v0.9 source package

## **7.2 Capstone evolution**

| Version  | Lesson | Capability                         |
| -------- | ------ | ---------------------------------- |
| v0.1     | 33     | DBRE fundamentals and SLO policies |
| v0.2     | 34     | High availability policy model     |
| v0.3     | 35     | Backup and restore                 |
| v0.4     | 36     | Disaster recovery                  |
| v0.5     | 37     | Replication                        |
| v0.6     | 38     | Maintenance                        |
| v0.7     | 39     | Capacity planning                  |
| v0.8     | 40     | Observability                      |
| **v0.9** | **41** | **Incident response**              |
| v0.10    | 42     | Chaos engineering                  |
| v0.11    | 43     | Safe migration                     |
| v1.0     | 44     | Integrated DBRE capstone           |

## **7.3 Actual package structure**

```plaintext
bankdbre_v09/
├── ha_model.py
├── backup.py
├── dr.py
├── replication.py
├── maintenance.py
├── capacity.py
├── observability.py
├── incident.py                  NEW
│
├── test_ha_model.py
├── test_backup.py
├── test_dr.py
├── test_replication.py
├── test_maintenance.py
├── test_capacity.py
├── test_observability.py
├── test_incident.py             NEW
└── test-results.txt             UPDATED
```

All inherited Python modules were retained from the previous archive.

## **7.4 Implementation requirements**

The new incident module implements an educational, single-process policy model with:

| Requirement                       | Implementation                       |
| --------------------------------- | ------------------------------------ |
| Incident state management         | Implemented                          |
| Independent action approval       | Implemented as actor-name comparison |
| Bounded action types              | Implemented                          |
| Action expiration                 | Implemented                          |
| Epoch validation                  | Implemented                          |
| Telemetry freshness gate          | Implemented using supplied assertion |
| Failover fencing gate             | Implemented using supplied assertion |
| Duplicate execution prevention    | Implemented in memory                |
| Unknown action outcome            | Implemented                          |
| Independent outcome resolution    | Implemented                          |
| Financial reconciliation report   | Implemented                          |
| SLO alert integration             | Reuses v0.8                          |
| Incident closure validation       | Implemented                          |
| Real database execution           | Not implemented                      |
| Durable distributed orchestration | Not implemented                      |

## **7.5 Action contract**

The actual implementation defines an immutable action:

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Action:
    key: str
    kind: str
    target: str
    epoch: int
    expires: float
```

Example:

```python
action = Action(
    key="INC-1042-A001",
    kind="cancel_query",
    target="session-generation-1",
    epoch=1,
    expires=100
)
```

An approval is bound to the complete action value, not merely its action type.

This prevents the same approved key from being reused for a different target within the model.

A production implementation would additionally bind approval to canonical action parameters, authenticated actor identity, service scope, risk classification and a cryptographic action hash.

## **7.6 Guarded execution architecture**

## **7.7 Unknown remediation outcomes**

Consider a failover request:

```plaintext
Automation sends failover command.
Database control plane accepts command.
Network connection fails before response arrives.
Automation receives timeout.
```

The automation cannot conclude that failover failed.

The actual v0.9 model records `UNKNOWN` before invoking the supplied adapter:

```python
self.state = "MITIGATING"
self.results[action.key] = "UNKNOWN"
self.audit.append(("started", action.key))

result = adapter(action)

if result not in ("APPLIED", "NOT_APPLIED"):
    raise ValueError("unknown result")

self.results[action.key] = result
```

If the adapter throws an exception, the action remains `UNKNOWN`.

A subsequent execution request with the same key returns the recorded outcome rather than blindly invoking the adapter again.

This is the same fundamental ambiguity encountered with financial transaction commits.

## **7.8 Financial reconciliation integration**

The implementation compares independently acknowledged transaction identifiers and payload fingerprints with recovered transactions.

```python
def reconcile(acknowledged, recovered, settled):
    return dict(
        missing=set(acknowledged) - set(recovered),
        uncertain=set(recovered) - set(acknowledged),
        mismatch={
            k
            for k in acknowledged.keys()
                     & recovered.keys()
            if acknowledged[k] != recovered[k]
        },
        settled_missing=set(settled) - set(recovered)
    )
```

Example:

```python
acknowledged = {
    "PAY-001": "hash-A",
    "PAY-002": "hash-B"
}

recovered = {
    "PAY-001": "hash-A",
    "PAY-003": "hash-C"
}

settled = {"PAY-002"}
```

Expected report:

```plaintext
missing:
    PAY-002

uncertain:
    PAY-003

mismatch:
    none

settled_missing:
    PAY-002
```

`PAY-003` is not automatically an invalid transaction. It could be a successfully committed operation whose acknowledgement was lost.

`PAY-002` requires urgent investigation because external settlement evidence exists but the recovered database does not contain the corresponding transaction.

## **7.9 Integration with Lesson 40 observability**

The new module imports the existing v0.8 alert evaluation logic:

```python
from observability import alert_pair

def detect(short, long, slo, threshold):
    return alert_pair(
        short,
        long,
        slo,
        threshold
    )
```

Example:

```python
from observability import Window
from incident import detect

short = Window(
    eligible=1000,
    bad=20
)

long = Window(
    eligible=1000,
    bad=20
)

result = detect(
    short,
    long,
    slo=0.9999,
    threshold=14.4
)

print(result)
```

Expected:

```plaintext
FIRING
```

If either required window lacks usable telemetry, the inherited evaluator returns `UNKNOWN` rather than falsely declaring the service healthy.

## **7.10 Actual test execution**

The following command was executed against the extracted v0.8 package plus the new incident implementation:

```bash
python -m unittest -v
```

Actual result:

```plaintext
----------------------------------------------------------------------
Ran 84 tests in 0.108s

OK
```

New tests:

| Test                                              | Result |
| ------------------------------------------------- | ------ |
| Approval and self-approval rejection              | PASS   |
| Duplicate execution prevention                    | PASS   |
| Expired approval, stale telemetry and wrong epoch | PASS   |
| Conflicting action key                            | PASS   |
| Failover fencing requirement                      | PASS   |
| Unknown outcome and independent resolution        | PASS   |
| Correctness validation and closure gate           | PASS   |
| SLO detection and missing telemetry               | PASS   |
| Financial reconciliation discrepancies            | PASS   |

All 75 inherited tests also passed.

## **7.11 Implementation limitations and technical debt**

The implementation is deliberately an educational policy simulator, not a production incident automation system.

| Limitation                      | Required production capability                     |
| ------------------------------- | -------------------------------------------------- |
| In-memory incident state        | Durable transactional state store                  |
| In-memory audit records         | Append-only, independently retained audit evidence |
| Actor names are strings         | Authenticated identity and RBAC                    |
| Caller-supplied freshness       | Verified timestamped telemetry                     |
| Caller-supplied fencing         | Real resource-enforced fencing                     |
| No concurrency protection       | Atomic claims and distributed coordination         |
| No real database adapters       | Engine-specific guarded execution                  |
| No automatic epoch advancement  | Integrated leadership lifecycle                    |
| No actual rollback operation    | Compensation and rollback verification             |
| Boolean recovery assertions     | Independent executable recovery checks             |
| No target identity verification | Session/resource generation validation             |

The action execution model prevents repeated calls within one process, but does not guarantee exactly-once execution across crashes or multiple automation instances.

These are important requirements for the later integrated DBRE capstone.

# **08 — Performance forensics and cascading failures**

## **8.1 Query plan regression**

Consider an illustrative payment history query whose execution plan changes after statistics updates.

0 ms400 ms800 ms1.2K ms1.6K ms09:4509:5009:5510:0010:0510:1010:1510:2010:2510:30

Illustrative incident: plan regression followed by controlled mitigation.

| Metric                  | Baseline   | Regressed  |
| ----------------------- | ---------- | ---------- |
| Execution frequency     | 500/s      | 500/s      |
| Logical reads/execution | 40         | 12,000     |
| CPU/execution           | 2 ms       | 60 ms      |
| Mean latency            | 20 ms      | 1,200 ms   |
| Plan                    | Index seek | Broad scan |

Logical read amplification:

\\[ A\_{\text{reads}}=\frac{12000}{40}=300 \\]

CPU demand changes from:

\\[ 500\times0.002=1\text{ core} \\]

to:

\\[ 500\times0.060=30\text{ cores} \\]

A single query family can therefore destabilize an entire 16-core database.

## **8.2 Parameter sensitivity**

Suppose the same query is used for both retail and corporate accounts.

```sql
SELECT
    payment_id,
    amount_units,
    created_at
FROM payments
WHERE account_id = @account_id;
```

Illustrative distribution:

| Account type             | Matching rows |
| ------------------------ | ------------- |
| Typical retail account   | 20            |
| Active business account  | 20,000        |
| Large settlement account | 5,000,000     |

An index seek with lookups may be excellent for the retail account and disastrous for the settlement account.

SQL Server parameter-sensitive plan optimization, PostgreSQL generic/custom plan behavior and MySQL prepared-statement optimization differ. Investigate each engine's actual planning behavior rather than applying the SQL Server concept of parameter sniffing indiscriminately.

## **8.3 Correlation is not causation**

Suppose CPU utilization and payment latency rise together.

Drag points

2468102468\\(X\\)\\(Y\\)

Linear correlation is positive (r = 0.98).

NegativeNear zeroPositive

Give feedback

A strong positive correlation supports further investigation, but it does not establish that CPU saturation caused the incident.

A third variable, such as an increase in query execution attempts, could cause both higher CPU and higher latency.

To strengthen causal evidence, compare timing, query-level resource consumption, workload changes, execution plans and the outcome of a controlled intervention.

## **8.4 Blocking-chain forensics**

Cancelling the leaf sessions may reduce resource consumption, but the root blocker remains.

However, terminating the root blocker is not automatically the correct response. It might be a critical settlement transaction with a very large rollback cost.

Investigate transaction ownership, age, affected records, modification volume, expected completion time and rollback implications.

## **8.5 Deadlocks versus blocking**

| Property             | Blocking                   | Deadlock                                         |
| -------------------- | -------------------------- | ------------------------------------------------ |
| Dependency graph     | May be acyclic             | Contains a cycle                                 |
| Natural resolution   | Possible                   | Requires intervention or victim selection        |
| Duration             | Potentially long           | Usually bounded by detection behavior            |
| Engine response      | Wait or timeout            | Abort selected participant                       |
| Application response | Deadline and bounded retry | Retry eligible transaction                       |
| Remediation          | Reduce contention          | Consistent access order and transaction redesign |

## **8.6 Application retry storms**

The appropriate mitigation may be to reduce incoming work before attempting database scaling.

## **8.7 Transaction rollback cost**

Terminating a session with a large active transaction can trigger significant undo or recovery work.

Potential consequences include continued lock retention during rollback, additional storage I/O, log activity, replica pressure and prolonged unavailability of affected records.

SQL Server can expose rollback progress for a killed session:

```sql
KILL 57 WITH STATUSONLY;
```

This reports rollback status for the identified session when applicable; it does not initiate another termination.

Repeatedly restarting an engine to interrupt rollback is generally not a sound recovery strategy.

# **09 — Incident detection, correlation and evidence**

## **9.1 SLO-driven incident detection**

Reuse the observability architecture from Lesson 40.

Example Prometheus recording rule:

```yaml
groups:
  - name: payment-slo
    rules:
      - record: payment:error_ratio:rate5m
        expr: |
          sum(rate(bank_payment_operations_total{
            outcome="bad"
          }[5m]))
          /
          sum(rate(bank_payment_operations_total[5m]))

      - record: payment:error_ratio:rate1h
        expr: |
          sum(rate(bank_payment_operations_total{
            outcome="bad"
          }[1h]))
          /
          sum(rate(bank_payment_operations_total[1h]))
```

This assumes the metric contains only eligible operations. If it includes other outcomes, filter the denominator according to the SLI contract.

Fast-burn alert:

```yaml
- alert: PaymentAvailabilityFastBurn
  expr: |
    (
      payment:error_ratio:rate5m
      > 14.4 * 0.0001
    )
    and
    (
      payment:error_ratio:rate1h
      > 14.4 * 0.0001
    )
  for: 2m
  labels:
    severity: critical
    service: payments
  annotations:
    summary: Payment availability error budget burning rapidly
```

Missing data and zero eligible traffic require separate handling.

## **9.2 Incident correlation**

A single database incident might generate alerts for:

```plaintext
Payment latency
Payment errors
Database CPU
Worker exhaustion
Connection pool saturation
Application retries
Replication delay
```

These should not automatically create seven independent incidents.

A useful correlation model includes service identity, failure domain, dependency relationships, temporal overlap, workload identity and alert fingerprint.

| Alert                      | Incident relationship      |
| -------------------------- | -------------------------- |
| Payment error SLO          | Primary business impact    |
| Database CPU saturation    | Candidate cause            |
| Connection pool exhaustion | Secondary symptom          |
| Retry amplification        | Contributing mechanism     |
| Replication delay          | Possible downstream impact |

Correlation must remain reversible because simultaneous independent incidents can occur.

## **9.3 Alertmanager grouping**

Illustrative configuration:

```yaml
route:
  receiver: dbre-oncall
  group_by:
    - environment
    - service
    - cluster
  group_wait: 15s
  group_interval: 5m
  repeat_interval: 2h

receivers:
  - name: dbre-oncall
```

The receiver requires a real notification integration before this configuration is operationally useful.

Grouping should reduce notification duplication without hiding independent financial correctness or security alerts.

## **9.4 Incident timeline design**

Store both event time and ingestion time.

```json
{
  "incident_id": "INC-1042",
  "event_type": "mitigation_started",
  "event_time": "2026-12-25T02:07:00Z",
  "ingested_at": "2026-12-25T02:07:02Z",
  "actor": "dbre-operator",
  "action_id": "INC-1042-A001",
  "target": "payment-primary",
  "outcome": "unknown"
}
```

The timestamp and identifiers are illustrative.

Clock skew, delayed log ingestion and telemetry buffering can change the apparent event order. Use monotonic clocks for local duration measurements and synchronized UTC timestamps for cross-system correlation.

## **9.5 Evidence preservation**

| Evidence                            | Purpose                            |
| ----------------------------------- | ---------------------------------- |
| Active session snapshot             | Identify current work and blockers |
| Wait-statistic deltas               | Identify resource pressure         |
| Query plans                         | Investigate optimizer behavior     |
| Statement statistics                | Identify expensive workload        |
| Deadlock graphs                     | Reconstruct lock cycles            |
| Deployment records                  | Correlate recent changes           |
| Replication positions               | Determine recovery exposure        |
| Backup manifests                    | Verify recovery chain              |
| Application traces                  | Correlate business operations      |
| Independent acknowledgement journal | Verify recovered transactions      |
| Action audit                        | Reconstruct operational decisions  |

Evidence should be encrypted, access-controlled, timestamped and retained according to policy.

For security-related incidents, coordinate chain-of-custody and forensic collection requirements with the security response team.

## **9.6 Azure Monitor and KQL**

An example for Application Insights workspace-based request telemetry:

```kusto
AppRequests
| where TimeGenerated > ago(1h)
| summarize
    Requests = sum(ItemCount),
    Failed = sumif(ItemCount, Success == false),
    P95DurationMs =
        percentilew(DurationMs, ItemCount, 95)
    by bin(TimeGenerated, 1m), AppRoleName
| extend ErrorRate =
    todouble(Failed) / Requests
| order by TimeGenerated asc
```

Correlate dependency failures:

```kusto
AppDependencies
| where TimeGenerated > ago(1h)
| summarize
    Calls = sum(ItemCount),
    Failed = sumif(ItemCount, Success == false),
    P95DurationMs =
        percentilew(DurationMs, ItemCount, 95)
    by bin(TimeGenerated, 1m),
       AppRoleName,
       DependencyType
| order by TimeGenerated asc
```

Workspace schemas and telemetry availability depend on the configured diagnostic settings and instrumentation.

## **9.7 Production incident dashboard**

An incident dashboard should prioritize business impact and diagnostic decision-making.

### **Payment platform — incident dashboard**

SEV-1

Illustrative dashboard snapshot — not live production data

Successful operations

# **94.2%**

Target 99.99%

Payment p99 latency

# **4,850 ms**

Target 150 ms

Error-budget burn

# **580×**

Replication apply lag

# **42 s**

**Resource pressure**

CPU utilization

96%

Connection pool utilization

98%

Worker utilization

92%

Transaction log utilization

71%

Storage throughput utilization

55%

**Recovery gates**

Single writer confirmed

Service performance validation pending

Financial reconciliation pending

# **10 — Production failure scenarios and runbooks**

## **10.1 Standard runbook structure**

Every production database incident runbook should specify its trigger, severity criteria, ownership, diagnostic commands, safety restrictions, mitigation alternatives, approval requirements, rollback procedure, recovery validation and escalation conditions.

## **10.2 Runbook IR-001 — CPU saturation**

| Stage       | Procedure                                       |
| ----------- | ----------------------------------------------- |
| Detect      | Business latency and CPU scheduling pressure    |
| Investigate | Query CPU deltas, execution frequency, plans    |
| Correlate   | Deployment, statistics update, traffic, retries |
| Contain     | Restrict noncritical workload                   |
| Mitigate    | Validated plan forcing or workload isolation    |
| Validate    | Throughput, latency, CPU and correctness        |
| Remediate   | Query/index design and regression tests         |

Do not automatically fail over merely because CPU is high. The same workload may overload the new primary.

## **10.3 Runbook IR-002 — Worker exhaustion**

Investigate blocked requests, root blockers, parallel worker consumption, connection growth and active transaction ownership.

For SQL Server, use the Dedicated Administrator Connection where configured and appropriate if ordinary connections cannot be established.

Prefer reducing incoming concurrency and addressing the identified bottleneck over immediately increasing worker limits.

## **10.4 Runbook IR-003 — Memory pressure**

| Condition             | Preferred investigation                  |
| --------------------- | ---------------------------------------- |
| Memory grant waits    | Requested versus granted memory          |
| Large spills          | Cardinality estimates and plan shape     |
| OS memory exhaustion  | Engine limits and other processes        |
| Excessive connections | Per-session allocation and pool behavior |
| Container OOM         | Memory limits and workload concurrency   |

Potential mitigations include reducing expensive query concurrency, isolating analytical workloads, correcting a regressed plan and carefully adjusting memory limits.

Do not indiscriminately clear caches.

## **10.5 Runbook IR-004 — Storage latency**

Determine whether data reads, log writes or temporary storage are affected. Compare database I/O latency with operating-system and cloud-volume metrics.

Check IOPS and throughput limits, queue depth, maintenance operations, replication traffic and storage errors.

Emergency scaling may help if the actual constraint is a provisioned storage limit. It will not necessarily help when the bottleneck is lock contention or inefficient query execution.

## **10.6 Runbook IR-005 — Transaction log exhaustion**

Avoid switching recovery models or deleting log files as an improvised space-recovery procedure.

If necessary, add approved temporary capacity while addressing the actual retention dependency.

## **10.7 Runbook IR-006 — PostgreSQL WAL retention**

Inspect replication slots, archiver failures, replication progress, WAL generation and filesystem capacity.

Estimate remaining time:

\\[ T\_{\text{full}}=\frac{\text{free bytes}}{\text{net growth bytes/s}} \\]

For 180 GB free and 150 MB/s net WAL growth:

\\[ T\_{\text{full}}=1200s=20\text{ minutes} \\]

This is an illustrative decimal-unit calculation.

Mitigate through restoring archiving or consumer progress, controlling write workload or adding capacity. Slot removal requires explicit assessment of downstream recovery consequences.

## **10.8 Runbook IR-007 — InnoDB undo growth**

Investigate the oldest transaction, consistent read views, history list trend, purge throughput and storage capacity.

An idle or long-running read transaction may prevent obsolete versions from being purged.

Terminate the transaction only after identifying its owner and evaluating business consequences.

## **10.9 Runbook IR-008 — Connection exhaustion**

Distinguish original requests from retry attempts and active database work from idle connections.

Mitigate through admission control, bounded pool usage, backpressure and circuit breaking.

Increasing `max_connections` may simply transfer the bottleneck from connections to memory, workers or CPU.

## **10.10 Runbook IR-009 — Blocking and deadlocks**

Capture the blocking graph, transaction ages, lock resources, application ownership and affected business operations.

For blocking, identify the root blocker and evaluate completion versus rollback.

For deadlocks, collect deadlock evidence and identify conflicting access order.

Do not use blanket session termination as a normal deadlock response.

## **10.11 Runbook IR-010 — Replication lag**

Separate:

\\[ L\_{\text{transport}} = P\_{\text{source}}-P\_{\text{received}} \\]

\\[ L\_{\text{apply}} = P\_{\text{received}}-P\_{\text{applied}} \\]

These equations represent abstract comparable positions within one valid replication history. Real LSN and GTID semantics are engine-specific.

| Bottleneck               | Mitigation direction               |
| ------------------------ | ---------------------------------- |
| Transport                | Network and receiver capacity      |
| Durable receive          | Replica log storage                |
| Apply                    | CPU, storage and replay contention |
| Large transaction        | Workload and transaction design    |
| Replica query contention | Isolate or reduce replica reads    |

For consistency-sensitive banking operations, route reads to an authoritative source or enforce the required consistency token.

## **10.12 Runbook IR-011 — Split brain**

Split brain is a critical correctness incident.

The priority is to prevent additional conflicting writes, not to maximize immediate availability.

Never blindly merge divergent financial transaction histories or overwrite one side without preserving its evidence.

## **10.13 Runbook IR-012 — Failover incident**

Validate old-primary fencing, new-primary identity, replication history, application routing, connection pool recovery, transaction loss exposure and external settlement consistency.

A successful database promotion is only one stage of business recovery.

## **10.14 Runbook IR-013 — Backup or restore failure**

A backup failure may be a recoverability incident even if production remains healthy.

Investigate the last independently validated recoverable point, chain continuity, repository availability, encryption keys, permissions and available restore capacity.

Escalate according to actual RPO exposure and recovery capability, not simply the number of failed jobs.

## **10.15 Runbook IR-014 — Data corruption**

Preserve evidence, restrict affected writes where necessary, determine corruption scope and assess the last verified recovery point.

| Engine     | Investigation tools                                         |
| ---------- | ----------------------------------------------------------- |
| SQL Server | `DBCC CHECKDB`, error logs, storage evidence                |
| PostgreSQL | Checksums, `amcheck`, server logs                           |
| MySQL      | InnoDB diagnostics, error logs, controlled integrity checks |

SQL Server repair options that allow data loss and MySQL forced-recovery modes are last-resort recovery mechanisms, not ordinary incident mitigation.

Prefer validated recovery from trustworthy backups when feasible.

## **10.16 Runbook IR-015 — Accidental deletion**

```plaintext
Stop further destructive changes
    → Preserve transaction history
    → Identify affected records and time window
    → Restore into an isolated environment
    → Compare recovered and current data
    → Reconcile later valid transactions
    → Apply approved repair
    → Verify financial correctness
```

Restoring an entire production database to an earlier time can remove valid transactions committed after the deletion. An isolated point-in-time restore followed by selective, validated recovery may be safer.

# **11 — Mitigation, remediation and guarded automation**

## **11.1 Mitigation risk hierarchy**

| Level | Example                                  | Authorization                               |
| ----- | ---------------------------------------- | ------------------------------------------- |
| R0    | Collect bounded diagnostic evidence      | Automated                                   |
| R1    | Increase sampling or notify responders   | Automated within limits                     |
| R2    | Reduce noncritical workload admission    | Preapproved policy                          |
| R3    | Cancel identified expensive query        | Guarded approval                            |
| R4    | Force plan or terminate session          | Explicit technical approval                 |
| R5    | Failover or recovery cutover             | Independent authorization                   |
| R6    | Destructive repair or accepted data loss | Exceptional business and technical approval |

This is a proposed policy hierarchy. Actual authorization must follow the organization's risk and governance model.

## **11.2 Load shedding and workload isolation**

During a banking database incident, not all requests have equal priority.

### **Illustrative degraded-mode workload policy**

**Payment posting**

Protect critical writes

100%

**Settlement processing**

Protect approved obligations

100%

**Balance inquiry**

Preserve consistency

70%

**Customer history**

Bound concurrency

40%

**Reporting**

Strongly restrict

10%

**Noncritical batch jobs**

Temporarily suspend

0%

Percentages represent illustrative admission limits relative to normal policy, not measured resource allocation.

Critical writes must still be stopped if their correctness cannot be guaranteed.

## **11.3 Backpressure**

Backpressure communicates that downstream capacity is limited.

| Mechanism            | Behavior                        |
| -------------------- | ------------------------------- |
| Bounded queue        | Limits pending work             |
| Concurrency limiter  | Limits simultaneous operations  |
| Rate limiter         | Limits arrival rate             |
| Circuit breaker      | Suppresses calls during failure |
| Deadline propagation | Prevents obsolete work          |
| Retry budget         | Bounds additional attempts      |
| Bulkhead             | Isolates workload classes       |

An unbounded queue is not a reliability mechanism. It can transform a temporary overload into a prolonged latency and memory incident.

## **11.4 C# bounded concurrency example**

```csharp
public sealed class PaymentAdmission
{
    private readonly SemaphoreSlim _gate;

    public PaymentAdmission(int maxConcurrent)
    {
        _gate = new SemaphoreSlim(
            maxConcurrent,
            maxConcurrent);
    }

    public async Task<T> ExecuteAsync<T>(
        Func<CancellationToken, Task<T>> operation,
        CancellationToken cancellationToken)
    {
        bool entered = await _gate.WaitAsync(
            TimeSpan.FromMilliseconds(100),
            cancellationToken);

        if (!entered)
        {
            throw new ServiceOverloadedException();
        }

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

This is an illustrative per-process concurrency limiter. A production application also needs bounded request admission, distributed capacity awareness where appropriate, deadlines and explicit overload handling.

The custom exception and surrounding application are not included or compiled here.

## **11.5 Guarded remediation contract**

A production action should carry information similar to:

```json
{
  "action_id": "INC-1042-A001",
  "incident_id": "INC-1042",
  "action_type": "cancel_query",
  "target": {
    "engine": "postgresql",
    "cluster": "payment-primary",
    "pid": 12345,
    "backend_start": "2026-12-25T01:00:00Z"
  },
  "preconditions": {
    "maximum_evidence_age_seconds": 15,
    "expected_writer_epoch": 42,
    "expected_query_fingerprint": "approved-fingerprint"
  },
  "approval": {
    "required": true,
    "independent_approver": true
  }
}
```

The example intentionally includes a session generation identifier to address PID reuse.

## **11.6 Idempotency and fencing**

Idempotency prevents a repeated action from creating unintended additional effects.

Fencing prevents an obsolete actor or leader from continuing to modify a protected resource.

They solve different problems.

```plaintext
Idempotency:
    Same action repeated → no additional unintended effect

Fencing:
    Stale actor attempts action → resource rejects action
```

A production fencing token must be enforced by the protected resource or an authoritative intermediary. Merely storing an epoch in an incident management database is insufficient.

## **11.7 Durable remediation execution**

A robust production design should use an action state machine:

\#chatgpt-mermaid-\_r_7bo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7bo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7bo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7bo\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7bo\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7bo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7bo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7bo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7bo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7bo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7bo\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bo\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7bo\_ p{margin:0;}#chatgpt-mermaid-\_r_7bo\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bo\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7bo\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7bo\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7bo\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_7bo\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_7bo\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_7bo\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_7bo\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7bo\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7bo\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_7bo\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_7bo\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7bo\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7bo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7bo\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_7bo\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bo\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bo\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7bo\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7bo\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7bo\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7bo\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bo\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7bo\_ .cluster-label,#chatgpt-mermaid-\_r_7bo\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7bo\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7bo\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7bo\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7bo\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_7bo\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_7bo\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_7bo\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_7bo\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bo\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7bo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7bo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7bo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7bo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7bo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProposedApprovedClaimedExecutingAppliedNotAppliedUnknownVerifiedCompensatingCompensatedVerified readbackVerified readback

Persist the action state before performing an external side effect.

Even with durable state, the automation database and target database generally do not share one atomic transaction. Unknown outcomes must remain a first-class state.

## **11.8 Emergency scaling**

Scaling should address a confirmed bottleneck.

| Bottleneck               | Potential scaling action                  |
| ------------------------ | ----------------------------------------- |
| CPU saturation           | Additional compute capacity               |
| Storage IOPS limit       | Higher IOPS provision                     |
| Storage throughput limit | Higher throughput provision               |
| Read workload            | Additional read capacity                  |
| Write contention         | Workload redesign or partitioning         |
| Worker exhaustion        | Resolve blocking and concurrency pressure |
| Log retention            | Resolve retention dependency              |

Scaling is not a substitute for correctness validation, and some scaling operations themselves cause interruptions or failovers.

# **12 — Enterprise banking incident response**

## **12.1 Banking reliability properties**

A payment platform must protect several independent properties:

| Property               | Requirement                                    |
| ---------------------- | ---------------------------------------------- |
| Availability           | Eligible operations can complete               |
| Atomicity              | Financial effects commit together              |
| Durability             | Acknowledged commits survive required failures |
| Idempotency            | Repeated requests do not duplicate effects     |
| Consistency            | Ledger and balance invariants hold             |
| Auditability           | Decisions and transactions remain traceable    |
| Recoverability         | Required data can be restored                  |
| Settlement consistency | Internal and external effects reconcile        |

A service can satisfy its availability SLO while violating a financial invariant. Such violations must not be treated as ordinary error-budget consumption.

## **12.2 Unknown commit outcome**

Consider this payment sequence.

The application must not assume that the payment failed merely because it did not receive a commit acknowledgement.

The appropriate state is an unknown or pending outcome until authoritative evidence resolves it.

## **12.3 Financial transaction recovery contract**

A robust payment transaction should persist the following together when applicable:

```plaintext
Operation ID
Canonical payload fingerprint
Payment record
Ledger entries
Balance effects
Outbox event
```

On a retry:

| Existing operation state                       | Response                              |
| ---------------------------------------------- | ------------------------------------- |
| Same ID and same payload, committed            | Return existing outcome               |
| Same ID and different payload                  | Reject conflict                       |
| Outcome not yet resolved                       | Return pending or continue resolution |
| Definitively absent from authoritative history | Evaluate safe retry                   |
| Present in external settlement only            | Reconcile before further effects      |

Absence from a stale replica is not proof that a transaction did not commit.

## **12.4 Financial reconciliation SQL**

Using the established payments and ledger model, a basic double-entry invariant check is:

```sql
SELECT
    payment_id,
    currency_code,
    COUNT(*) AS entry_count,
    SUM(
        CAST(amount_units AS DECIMAL(38, 0))
    ) AS net_amount
FROM ledger_entries
GROUP BY
    payment_id,
    currency_code
HAVING
    COUNT(*) < 2
    OR SUM(
        CAST(amount_units AS DECIMAL(38, 0))
    ) <> 0;
```

This detects some unbalanced journals but does not establish complete financial correctness.

It cannot detect an entirely missing balanced payment, a duplicate balanced journal, incorrect account assignment or missing external settlement.

A complete validation architecture requires independent transaction identities, payload comparison, expected account effects, currency checks, acknowledgement evidence and settlement reconciliation.

## **12.5 Enterprise case study — Payment plan regression**

The following case is illustrative, not an observed production incident.

| Time  | Event                                |
| ----- | ------------------------------------ |
| 09:55 | Statistics maintenance completes     |
| 10:00 | Payment history plan changes         |
| 10:02 | Payment latency alert fires          |
| 10:03 | Application retries increase         |
| 10:04 | CPU and worker pressure increase     |
| 10:05 | SEV-1 declared                       |
| 10:07 | Noncritical reporting restricted     |
| 10:09 | Previous plan validated              |
| 10:10 | Approved plan forcing applied        |
| 10:12 | CPU and latency recover              |
| 10:15 | Unknown payment outcomes reconciled  |
| 10:18 | Sustained service recovery validated |

Actual causal conclusions would require evidence that the plan changed, the new plan increased resource consumption, the change preceded the degradation and the mitigation reduced the predicted resource pressure.

The maintenance operation is a candidate trigger, not automatically the root cause.

## **12.6 Enterprise case study — Regional failover with settlement exposure**

Assume a regional outage causes asynchronous replication to lose a portion of the latest transaction history.

Independent evidence:

| Category                                    | Count   |
| ------------------------------------------- | ------- |
| Acknowledged payments                       | 100,000 |
| Recovered acknowledged payments             | 99,980  |
| Missing acknowledged payments               | 20      |
| Recovered payments without acknowledgement  | 12      |
| Missing payments already externally settled | 3       |

The incident is not resolved simply by promoting the secondary.

The recovery team must determine which transactions are missing, which recovered operations were successfully committed despite lost acknowledgements, and which external settlements require reconstruction or compensating financial procedures.

The three externally settled missing payments must not be resubmitted blindly.

## **12.7 Incident communication**

A useful stakeholder update is concise, timestamped and explicit about uncertainty.

Example:

```plaintext
Incident: INC-1042
Severity: SEV-1
Service: Payment processing

Impact:
Payment requests are experiencing elevated latency
and intermittent timeouts.

Current action:
Noncritical workload has been restricted.
The database team is validating a suspected
query plan regression.

Financial integrity:
Some payment outcomes remain unknown.
Reconciliation is in progress.
No conclusion about data loss has been established.

Next update:
10:20 UTC, or earlier if material conditions change.
```

Avoid declaring that no data was lost before independent evidence supports that conclusion.

Regulatory notification requirements must be assessed by the appropriate compliance and legal teams according to applicable jurisdiction, incident type and reporting thresholds.

# **13 — Controlled incident laboratories**

These laboratories are designed for isolated development or test environments. Do not deliberately introduce the described failures into production.

## **13.1 Common laboratory schema**

```sql
CREATE TABLE ir_accounts (
    account_id BIGINT PRIMARY KEY,
    currency_code CHAR(3) NOT NULL,
    balance_units BIGINT NOT NULL
);

INSERT INTO ir_accounts VALUES
    (1, 'SGD', 1000000),
    (2, 'SGD', 1000000),
    (3, 'SGD', 1000000);
```

## **13.2 Lab 01 — SQL Server blocking incident**

Session A:

```sql
BEGIN TRANSACTION;

UPDATE ir_accounts
SET balance_units = balance_units - 100
WHERE account_id = 1;

-- Keep transaction open temporarily.
```

Session B:

```sql
SET LOCK_TIMEOUT 10000;

UPDATE ir_accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session C runs the active-request and session diagnostic queries from Section 05.

Expected observations include a blocked request, a blocking session ID and transaction ownership.

Cleanup in Session A:

```sql
ROLLBACK TRANSACTION;
```

Session B may complete after the rollback if it has not already timed out. Reset the fixture after the experiment.

## **13.3 Lab 02 — PostgreSQL blocking incident**

Session A:

```sql
BEGIN;

UPDATE ir_accounts
SET balance_units = balance_units - 100
WHERE account_id = 1;
```

Session B:

```sql
SET lock_timeout = '10s';

UPDATE ir_accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session C:

```sql
SELECT
    pid,
    state,
    wait_event_type,
    wait_event,
    pg_blocking_pids(pid)
FROM pg_stat_activity
WHERE datname = current_database();
```

Cleanup:

```sql
ROLLBACK;
```

Reset the fixture and session timeout configuration afterward.

## **13.4 Lab 03 — MySQL blocking incident**

Session A:

```sql
START TRANSACTION;

UPDATE ir_accounts
SET balance_units = balance_units - 100
WHERE account_id = 1;
```

Session B:

```sql
SET SESSION innodb_lock_wait_timeout = 10;

UPDATE ir_accounts
SET balance_units = balance_units + 100
WHERE account_id = 1;
```

Session C:

```sql
SELECT
    waiting_pid,
    blocking_pid,
    locked_table,
    wait_age_secs
FROM sys.innodb_lock_waits;
```

Cleanup in Session A:

```sql
ROLLBACK;
```

## **13.5 Lab 04 — Deadlock reproduction**

Use two independent transactions.

```plaintext
Transaction A:
    Update account 1

Transaction B:
    Update account 2

Transaction A:
    Attempt update account 2

Transaction B:
    Attempt update account 1
```

Expected behavior is a lock cycle and engine-specific deadlock victim selection, provided deadlock detection is active and the timing creates the intended cycle.

Collect the deadlock graph or engine logs, roll back any remaining transaction and reset the fixture.

Then repeat with both transactions acquiring account locks in the same order.

## **13.6 Lab 05 — Query plan regression**

Create a skewed dataset and capture baseline plans for small and large account populations.

Measure:

| Metric         | Baseline | Regressed | Mitigated |
| -------------- | -------- | --------- | --------- |
| Execution plan | Record   | Record    | Record    |
| Estimated rows | Record   | Record    | Record    |
| Actual rows    | Record   | Record    | Record    |
| Logical reads  | Record   | Record    | Record    |
| CPU time       | Record   | Record    | Record    |
| Elapsed time   | Record   | Record    | Record    |
| Spill activity | Record   | Record    | Record    |

For SQL Server, investigate Query Store and controlled plan forcing. For PostgreSQL, compare generic and custom prepared-statement plans. For MySQL, compare supported optimizer plans and actual execution evidence.

Do not use `EXPLAIN ANALYZE` on an unknown expensive workload in production without considering that it executes the statement.

## **13.7 Additional incident laboratories**

| Lab | Scenario                | Required evidence                         |
| --- | ----------------------- | ----------------------------------------- |
| 06  | CPU saturation          | Throughput, CPU and runnable work         |
| 07  | Memory pressure         | Grants, spills, memory consumption        |
| 08  | Connection exhaustion   | Active sessions and pool waits            |
| 09  | Retry amplification     | Original requests versus attempts         |
| 10  | WAL retention           | Slot position and WAL growth              |
| 11  | Replication apply lag   | Receive/apply positions                   |
| 12  | Backup failure          | Recoverable-point freshness               |
| 13  | Unknown commit          | Durable operation lookup                  |
| 14  | Unknown remediation     | Action readback and deduplication         |
| 15  | Recovery reconciliation | Missing and mismatched transactions       |
| 16  | Full incident exercise  | Timeline, approvals and recovery evidence |

## **13.8 Execute the actual BankDBRE laboratory**

Download and extract the package:

```bash
unzip bankdbre_v09.zip -d bankdbre_v09

cd bankdbre_v09

python -m unittest -v
```

Run only the new incident tests:

```bash
python -m unittest -v test_incident
```

Inspect the included test report:

```bash
cat test-results.txt
```

## **13.9 Laboratory execution status**

| Laboratory category                | Status       |
| ---------------------------------- | ------------ |
| Actual previous package extraction | Completed    |
| Incident policy implementation     | Completed    |
| Inherited regression tests         | 75 passed    |
| New incident tests                 | 9 passed     |
| ZIP archive integrity              | Verified     |
| Live SQL Server laboratories       | Not executed |
| Live PostgreSQL laboratories       | Not executed |
| Live MySQL laboratories            | Not executed |
| Azure incident exercise            | Not executed |
| C# compilation and load testing    | Not executed |

The Python tests validate the educational model's behavior. They do not establish real-world database recovery times or production automation safety.

# **14 — Production readiness and operational learning**

## **14.1 Blameless postmortems**

A postmortem should explain how the system and organizational conditions allowed the incident to occur and persist.

Blameless does not mean absence of accountability. It means investigating decisions in their operational context rather than stopping at individual error.

## **14.2 Root cause versus contributing factors**

Consider a payment outage after a database deployment.

| Category            | Example                                  |
| ------------------- | ---------------------------------------- |
| Trigger             | Query plan changed                       |
| Technical mechanism | Cardinality estimation error             |
| Amplifier           | Unbounded application retries            |
| Detection weakness  | No query-level regression alert          |
| Recovery weakness   | Previous plan not immediately identified |
| Governance weakness | No representative workload validation    |
| Business impact     | Payment latency and unknown outcomes     |

A statement such as “an engineer deployed a bad query” is not a sufficient root cause analysis.

## **14.3 Five Whys example**

```plaintext
Why did payments time out?
    Database execution latency increased.

Why did execution latency increase?
    A query used a much more expensive plan.

Why was that plan selected?
    Estimates did not represent the parameter distribution.

Why was this not detected before deployment?
    Tests used only typical retail account values.

Why were skewed accounts absent?
    Performance test requirements did not include
    production workload distribution.
```

Five Whys is a useful starting technique but can oversimplify complex incidents. Combine it with causal graphs, timeline analysis, contributing-factor investigation and evidence.

## **14.4 Postmortem document structure**

| Section            | Content                                |
| ------------------ | -------------------------------------- |
| Executive summary  | What happened and why it mattered      |
| Impact             | Customers, transactions, duration, SLO |
| Detection          | How the incident became known          |
| Timeline           | Evidence-backed chronology             |
| Technical analysis | Mechanisms and contributing factors    |
| Mitigation         | Actions and observed outcomes          |
| Recovery           | Validation and reconciliation          |
| What worked        | Effective controls and practices       |
| What failed        | Missing or ineffective controls        |
| Corrective actions | Owners, priorities and verification    |
| Remaining risks    | Explicit unresolved exposure           |

## **14.5 Corrective action tracking**

| Action                                | Owner            | Priority | Verification               |
| ------------------------------------- | ---------------- | -------- | -------------------------- |
| Add skewed parameter regression tests | Application team | P1       | CI workload test           |
| Bound payment retries                 | API team         | P1       | Fault-injection test       |
| Add query plan regression alert       | DBRE             | P1       | Synthetic regression       |
| Improve blocking evidence capture     | DBRE             | P2       | Controlled blocking lab    |
| Test guarded plan forcing             | DBRE             | P2       | Approved recovery exercise |
| Validate unknown payment outcomes     | Payments team    | P1       | Reconciliation test        |

An action is not complete merely because code was merged. Its effectiveness must be demonstrated.

## **14.6 Incident response maturity model**

**Level 1 — Reactive**

Manual diagnosis and individual knowledge

**Level 2 — Standardized**

Runbooks, ownership and escalation

**Level 3 — Observable**

SLO detection and evidence pipelines

**Level 4 — Guarded automation**

Approval, fencing and verified recovery

**Level 5 — Continuously validated**

Chaos exercises and operational learning

These levels are conceptual maturity stages, not a measured maturity assessment of the BankDBRE project.

## **14.7 Production readiness checklist**

### **DBRE incident response readiness**

0/22

**Incident management**

Service ownership and on-call escalation defined

Severity and business impact policy approved

Incident commander and communication roles assigned

Runbooks maintained and exercised

**Observability and evidence**

Business SLIs and multi-window alerts configured

Missing telemetry detected independently

Query and wait-statistic baselines retained

Incident evidence protected and timestamped

**Safe mitigation**

Least-privilege diagnostic and execution identities

Action approval bound to exact parameters

Fencing enforced by authoritative resources

Unknown action outcomes handled without blind retry

Rollback or compensation procedures verified

**Banking correctness**

Durable payment operation identifiers

Independent acknowledgement evidence

Ledger and balance reconciliation

External settlement reconciliation

Business recovery validation before closure

**Operational learning**

Blameless postmortem process established

Corrective actions assigned and tracked

Recovery and fault-injection exercises scheduled

Corrective action effectiveness verified

&#x20;Copy checklist

# **15 — Engineering decision matrices and architecture decision record**

## **15.1 Incident mitigation decision matrix**

| Incident            | Preferred initial mitigation     | High-risk alternative        | Avoid                         |
| ------------------- | -------------------------------- | ---------------------------- | ----------------------------- |
| Plan regression     | Validated previous plan          | Emergency query deployment   | Global plan cache flush       |
| CPU saturation      | Restrict expensive workload      | Compute scaling              | Unnecessary failover          |
| Worker exhaustion   | Resolve blocking/admission       | Targeted session termination | Blind worker-limit increase   |
| Memory pressure     | Reduce expensive concurrency     | Memory reconfiguration       | Uncontrolled cache clearing   |
| Storage saturation  | Reduce I/O or scale storage      | Workload relocation          | Repeated restart              |
| Log exhaustion      | Resolve retention dependency     | Emergency capacity           | Delete log files              |
| WAL retention       | Restore consumer progress        | Approved slot removal        | Delete WAL files              |
| Undo growth         | Resolve old read views           | Terminate identified session | Unplanned engine restart      |
| Replication lag     | Correct bottleneck               | Rebuild replica              | Unsafe promotion              |
| Split brain         | Fence conflicting writers        | Controlled reconciliation    | Continue dual writes          |
| Corruption          | Isolate and validate recovery    | Exceptional repair           | Unverified destructive repair |
| Accidental deletion | Isolated PITR and reconciliation | Production rewind            | Overwrite later valid work    |

## **15.2 Automation decision matrix**

| Action                   | Unattended automation    | Guarded automation                |
| ------------------------ | ------------------------ | --------------------------------- |
| Collect metrics          | Suitable                 | Optional                          |
| Capture session metadata | Suitable within limits   | Optional                          |
| Create incident          | Suitable                 | Optional                          |
| Correlate alerts         | Suitable                 | Human override                    |
| Restrict reporting       | Policy-dependent         | Suitable                          |
| Cancel query             | Generally restricted     | Suitable                          |
| Force execution plan     | Generally restricted     | Suitable                          |
| Terminate transaction    | Restricted               | Explicit approval                 |
| Promote replica          | Only validated HA policy | Required for exceptional failover |
| Accept data loss         | Not suitable             | Exceptional authorization         |
| Financial repair         | Not suitable             | Independent validation            |

## **15.3 ADR-DBRE-009 — Guarded database incident response architecture**

| Attribute                | Value                            |
| ------------------------ | -------------------------------- |
| ADR ID                   | ADR-DBRE-009                     |
| Phase                    | Database Reliability Engineering |
| Lesson                   | 41                               |
| Status                   | Proposed                         |
| Implementation milestone | BankDBRE v0.9                    |

### **Context**

The enterprise banking platform depends on database services that must maintain availability, durability, recoverability and financial correctness during production incidents.

Manual operational actions can introduce additional failures. Fully autonomous remediation can amplify damage when telemetry is stale, diagnosis is incorrect, or the outcome of a previous action is unknown.

### **Decision**

Adopt an SLO-driven incident response architecture with explicit incident ownership, evidence-based diagnosis, guarded remediation, independent recovery validation and continuous operational learning.

### **Architectural requirements**

| ID  | Decision                                                         |
| --- | ---------------------------------------------------------------- |
| D01 | Detect incidents using business SLIs and infrastructure evidence |
| D02 | Separate incident command from technical execution               |
| D03 | Correlate alerts without suppressing independent critical risks  |
| D04 | Preserve relevant evidence and operational decisions             |
| D05 | Use hypothesis-driven investigation                              |
| D06 | Prefer bounded and reversible mitigation                         |
| D07 | Bind approvals to exact remediation actions                      |
| D08 | Validate telemetry freshness and target identity                 |
| D09 | Enforce authoritative fencing for leadership changes             |
| D10 | Persist remediation state and idempotency keys                   |
| D11 | Treat unknown action outcomes explicitly                         |
| D12 | Verify rollback or compensation                                  |
| D13 | Reconcile financial and settlement effects                       |
| D14 | Validate sustained business recovery before closure              |
| D15 | Track corrective actions and verify effectiveness                |

### **Alternatives considered**

| Alternative                        | Advantages                      | Disadvantages                                           |
| ---------------------------------- | ------------------------------- | ------------------------------------------------------- |
| Fully manual response              | Flexible human judgment         | Slow, inconsistent, difficult to scale                  |
| Unrestricted automated remediation | Fast execution                  | High blast radius and correctness risk                  |
| Guarded automation                 | Repeatable, controlled response | Requires policy, identity and validation infrastructure |
| Infrastructure-only response       | Simple monitoring model         | Misses business and financial correctness               |

### **Consequences**

Positive consequences include reduced repetitive operational work, improved evidence quality, bounded remediation risk and more consistent recovery.

Costs include maintaining runbooks, policy definitions, approval infrastructure, durable orchestration and independent validation systems.

### **Acceptance criteria**

Production acceptance requires demonstrated durable action state, authenticated approvals, real resource-enforced fencing, engine-specific adapters, safe behavior under process failure, tested rollback and independent business reconciliation.

The current BankDBRE v0.9 implementation demonstrates selected policy behavior but does not satisfy all production acceptance criteria.

# **16 — References, conclusions and next lesson**

## **16.1 Official technical references**

The following are official documentation and source repositories for further study. They are provided as reference destinations; their current contents and version-specific details were not live-verified during this lesson.

### **SQL Server**

| Reference                                                                                                                                                                     | Subject                         |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------- |
| [Dynamic management views](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/system-dynamic-management-views?utm_source=chatgpt.com) | Runtime diagnostics             |
| [Query Store monitoring](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?utm_source=chatgpt.com)       | Plan and workload history       |
| [Extended Events](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/extended-events?utm_source=chatgpt.com)                                          | Event-based evidence            |
| [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?utm_source=chatgpt.com)                                    | Deadlock internals              |
| [Microsoft SQL Server documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                                                           | Engine-specific troubleshooting |

### **PostgreSQL**

| Reference                                                                                                            | Subject                  |
| -------------------------------------------------------------------------------------------------------------------- | ------------------------ |
| [Monitoring database activity](https://www.postgresql.org/docs/current/monitoring-stats.html?utm_source=chatgpt.com) | Statistics and waits     |
| [Explicit locking](https://www.postgresql.org/docs/current/explicit-locking.html?utm_source=chatgpt.com)             | Blocking and deadlocks   |
| [Administrative functions](https://www.postgresql.org/docs/current/functions-admin.html?utm_source=chatgpt.com)      | Cancellation and control |
| [pg_stat_statements](https://www.postgresql.org/docs/current/pgstatstatements.html?utm_source=chatgpt.com)           | Statement statistics     |
| [Routine vacuuming](https://www.postgresql.org/docs/current/routine-vacuuming.html?utm_source=chatgpt.com)           | MVCC maintenance         |
| [PostgreSQL source code](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                | Engine internals         |

### **MySQL**

| Reference                                                                                                    | Subject                     |
| ------------------------------------------------------------------------------------------------------------ | --------------------------- |
| [MySQL 8.4 reference manual](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)                | Engine documentation        |
| [Performance Schema](https://dev.mysql.com/doc/refman/8.4/en/performance-schema.html?utm_source=chatgpt.com) | Runtime instrumentation     |
| [InnoDB deadlocks](https://dev.mysql.com/doc/refman/8.4/en/innodb-deadlocks.html?utm_source=chatgpt.com)     | Deadlock investigation      |
| [MySQL source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                            | Server and InnoDB internals |

### **SRE and incident management**

| Reference                                                                                       | Subject                 |
| ----------------------------------------------------------------------------------------------- | ----------------------- |
| [Google SRE Book](https://sre.google/sre-book/table-of-contents/?utm_source=chatgpt.com)        | Reliability engineering |
| [Google SRE Workbook](https://sre.google/workbook/table-of-contents/?utm_source=chatgpt.com)    | Practical SRE           |
| [Prometheus documentation](https://prometheus.io/docs/?utm_source=chatgpt.com)                  | Metrics and alerting    |
| [Alertmanager](https://prometheus.io/docs/alerting/latest/alertmanager/?utm_source=chatgpt.com) | Alert management        |
| [OpenTelemetry](https://opentelemetry.io/docs/?utm_source=chatgpt.com)                          | Telemetry architecture  |
| [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/?utm_source=chatgpt.com)  | Cloud observability     |

## **16.2 Essential engineering principles**

The most important conclusions from Lesson 41 are:

1. **Business impact determines incident severity**, not CPU utilization alone.
2. Incident command and technical troubleshooting are distinct responsibilities.
3. Database bottlenecks frequently create cascading symptoms across application and infrastructure layers.
4. Wait statistics, query plans and telemetry support hypotheses rather than automatically proving causes.
5. Mitigation should reduce harm before pursuing permanent remediation.
6. Killing a session can initiate expensive rollback rather than immediate recovery.
7. Retries must be bounded and aware of unknown transaction outcomes.
8. Automated remediation requires approval, idempotency, target verification and fencing.
9. An unknown action outcome must not be treated as a confirmed failure.
10. Successful database failover does not establish financial recovery.
11. Independent reconciliation is essential for banking systems.
12. Incident response is incomplete without verified corrective actions and operational learning.

## **16.3 Phase 03 progress**

Database Reliability Engineering

# **75%**

9 of 12 lessons

33 — DBRE Fundamentals

34 — Database High Availability Architecture

35 — Backup & Restore Engineering

36 — Disaster Recovery Engineering

37 — Database Replication Internals

38 — Advanced Production Maintenance

39 — Database Capacity Planning

40 — Database Observability Engineering

41 — Database Incident Response

42 — Database Chaos Engineering

Next

43 — Zero-Downtime Database Migration

44 — Enterprise DBRE Capstone

Curriculum coverage indicates lessons delivered, not independently assessed mastery.

## **16.4 Overall master roadmap progress**

### **Enterprise Engineering Master Curriculum**

# **41 / 104**

Lessons covered

# **63**

Remaining lessons

01

Database Performance Engineering

20/20

02

Advanced Database Internals

12/12

03

Database Reliability Engineering

9/12

04

Distributed Data Systems

0/14

05

Application & System Performance

0/16

06

Cloud Data Platform Engineering

0/10

07

Financial & Banking Data Engineering

0/12

08

Advanced Performance Masterclass

0/8

## **16.5 Lesson deliverables**

| Deliverable                         | Result          |
| ----------------------------------- | --------------- |
| 16-section technical lesson         | Completed       |
| Cross-engine incident diagnostics   | Included        |
| Mathematical foundations            | Included        |
| Production incident runbooks        | 15 scenarios    |
| Controlled laboratory designs       | 16 laboratories |
| Architecture decision record        | ADR-DBRE-009    |
| BankDBRE v0.9 source package        | Created         |
| Actual inherited and new tests      | 84 passed       |
| Live database incident measurements | Not performed   |

**Implementation artifact:** BankDBRE v0.9 — complete source code and test results.

The package was built from the actual previous v0.8 archive. I chose a standard-library Python, single-process policy simulator consistent with the preceding capstone implementations. Production adapters, persistent orchestration, authenticated approvals and real fencing remain outstanding. All incident graphs, dashboard values, banking scenarios and performance calculations are illustrative unless explicitly identified as actual test results.

## **Next lesson — Lesson 42: Database Chaos Engineering**

Lesson 41 established how to respond to incidents. Lesson 42 will investigate how to deliberately and safely reproduce failure conditions, test reliability hypotheses and validate the recovery mechanisms developed throughout Phase 03.

The next implementation milestone is **BankDBRE v0.9 → v0.10**.

**Reusable prompt for the next lesson:**

Start Lesson 42 — Database Chaos Engineering. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB chaos engineering principles, resilience engineering, failure modeling, steady-state hypotheses, controlled fault injection, experiment design, blast-radius management, safety constraints, abort conditions, fault injection architecture, process crashes, database restarts, network latency, packet loss, network partitions, connection failures, CPU saturation, memory pressure, storage latency, disk exhaustion, transaction log exhaustion, WAL retention, replication transport failures, replication apply failures, replica lag, primary failure, failover validation, split-brain prevention, backup and restore failure injection, application retry storms, cascading failures, workload isolation, circuit breakers, backpressure, fault injection tooling, Toxiproxy, Linux traffic control, Docker, Kubernetes Chaos Mesh, Azure Chaos Studio, Python fault injection frameworks, deterministic simulation, reproducible experiments, experiment orchestration, guarded automation, incident response integration, SLI and SLO validation, RPO and RTO measurement, financial transaction correctness, unknown commit outcomes, payment reconciliation, invariant testing, recovery evidence, game days, enterprise banking scenarios, source-code investigation, controlled laboratories, production runbooks, architecture decision records and BankDBRE v0.9 to v0.10 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.
