# **Lesson 42 — Database Chaos Engineering**

**Phase 03 — Database Reliability Engineering (DBRE)**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Master curriculum progress

# **42 / 104**

40.4% curriculum coverage

Phase 03 progress

# **10 / 12**

83.3% phase coverage

Previous lesson

**41 — Database Incident Response**

Implementation milestone

**BankDBRE v0.9 → v0.10**

Senior / Principal Engineer level · No knowledge assessment

In Lesson 41, we established how to detect, investigate, mitigate and recover from production database incidents.

In Lesson 42, we move from **reactive incident response to proactive resilience validation**.

Instead of assuming that high availability, replication, backup, recovery and incident automation work correctly, we deliberately introduce controlled failures and collect evidence about how the system actually behaves.

The ultimate objective is not simply to demonstrate that a database survives a failure. It is to demonstrate that the entire banking platform maintains its required reliability and financial correctness properties under adverse conditions.

## **Lesson structure**

| Section | Engineering domain                        |
| ------- | ----------------------------------------- |
| 01      | Chaos engineering fundamentals            |
| 02      | Mathematical foundations                  |
| 03      | Fault injection architecture              |
| 04      | Database failure mechanisms               |
| 05      | Cross-platform fault injection            |
| 06      | Source-code investigation                 |
| 07      | BankDBRE v0.10 implementation             |
| 08      | Performance and resilience analysis       |
| 09      | Observability and experiment evidence     |
| 10      | Failure scenarios and production runbooks |
| 11      | Resilience optimization engineering       |
| 12      | Enterprise banking chaos engineering      |
| 13      | Controlled practical laboratories         |
| 14      | Production readiness and game days        |
| 15      | Engineering decision matrices and ADR     |
| 16      | References, conclusions and next lesson   |

# **01 — Chaos engineering fundamentals**

## **1.1 What is chaos engineering?**

Chaos engineering is the discipline of experimenting on a system to establish confidence in its ability to withstand turbulent and unexpected operating conditions.

The emphasis is on **controlled experimentation, measurable hypotheses and evidence**, rather than randomly breaking infrastructure.

A database chaos experiment should answer a specific engineering question.

For example:

> If the primary database becomes unavailable during peak payment processing, can the platform recover within five minutes without losing acknowledged payments or creating duplicate financial postings?

This question is considerably more useful than simply asking whether automatic failover works.

## **1.2 Chaos engineering versus related disciplines**

| Discipline                | Primary objective                                |
| ------------------------- | ------------------------------------------------ |
| Unit testing              | Verify isolated implementation behavior          |
| Integration testing       | Verify component interactions                    |
| Load testing              | Verify expected workload capacity                |
| Stress testing            | Identify behavior beyond capacity                |
| Fault injection           | Introduce a specific failure                     |
| Chaos engineering         | Validate system-level resilience hypotheses      |
| Disaster recovery testing | Validate recovery from major failures            |
| Game days                 | Validate technical and organizational response   |
| Incident response         | Manage actual operational incidents              |
| Formal verification       | Establish properties within a mathematical model |

Fault injection is a mechanism used by chaos engineering. It is not the entire discipline.

## **1.3 Fault, error and failure**

These terms describe different stages of an adverse condition.

A fault does not necessarily produce an externally visible failure. Redundancy, retry policies, error correction and failover mechanisms may successfully mask it.

Chaos engineering investigates whether those mechanisms actually work.

## **1.4 Failure models**

| Failure model       | Description                                    | Database example                         |
| ------------------- | ---------------------------------------------- | ---------------------------------------- |
| Crash-stop          | Component stops permanently                    | Primary process terminates               |
| Crash-recovery      | Component stops and restarts                   | Database crash recovery                  |
| Omission            | Expected message is not delivered              | Lost replication acknowledgement         |
| Timing              | Response exceeds expected timing               | Slow transaction log flush               |
| Partition           | Components cannot communicate                  | Primary isolated from quorum             |
| Resource exhaustion | Required capacity unavailable                  | Disk or worker exhaustion                |
| Gray failure        | Component partially functions                  | Storage responds with extreme latency    |
| Correlated failure  | Multiple components fail together              | Availability-zone outage                 |
| Byzantine failure   | Component behaves arbitrarily                  | Invalid or conflicting protocol behavior |
| Logical failure     | Infrastructure works but results are incorrect | Duplicate payment posting                |

Gray failures are especially important because traditional health checks may continue reporting that the component is available.

A database accepting TCP connections is not necessarily capable of processing payments within its required latency and correctness constraints.

## **1.5 The chaos engineering lifecycle**

## **1.6 Steady-state hypotheses**

Steady state should be defined in terms of externally meaningful behavior, not simply infrastructure metrics.

An illustrative banking experiment contract:

| Property                         | Normal steady state | Experiment acceptance              |
| -------------------------------- | ------------------- | ---------------------------------- |
| Payment availability             | 99.99%              | Scenario-specific threshold        |
| Payment p99 latency              | 150 ms              | At most 500 ms after recovery      |
| Payment throughput               | 2,000 TPS           | At least 1,800 TPS after recovery  |
| Missing acknowledged payments    | 0                   | 0 for local HA                     |
| Duplicate financial postings     | 0                   | 0                                  |
| Unbalanced ledger journals       | 0                   | 0                                  |
| Concurrent authoritative writers | 1                   | Never more than 1                  |
| Local failover RTO               | —                   | At most 300 seconds                |
| Local failover RPO               | —                   | Zero acknowledged transaction loss |

These are illustrative engineering targets consistent with our banking capstone, not regulatory requirements.

The availability threshold during a short experiment should be evaluated separately from the monthly SLO. A successful failover exercise does not prove that the monthly availability SLO will be achieved.

## **1.7 Experiment outcomes**

| Outcome      | Meaning                                                   |
| ------------ | --------------------------------------------------------- |
| PASS         | Sufficient evidence supports the hypothesis               |
| FAIL         | One or more acceptance conditions were violated           |
| ABORTED      | Experiment stopped because a safety condition was reached |
| INCONCLUSIVE | Evidence was insufficient or unreliable                   |
| INVALID      | Preconditions or experiment execution were incorrect      |

An experiment must not be classified as successful merely because the fault injection command completed successfully.

## **1.8 Blast-radius management**

Blast radius describes the scope of potential impact.

| Dimension         | Scope control                         |
| ----------------- | ------------------------------------- |
| Environment       | Isolated laboratory before production |
| Database          | Dedicated test database               |
| Infrastructure    | One node, container or replica        |
| Workload          | Synthetic transactions or test tenant |
| Network           | Specific proxy or connection path     |
| Duration          | Explicit maximum exposure             |
| Data              | Disposable or recoverable datasets    |
| Financial effects | Simulated settlement only             |

A mature program increases blast radius only after smaller experiments establish sufficient confidence.

Level 1 — Deterministic simulation

Level 2 — Disposable local database

Level 3 — Isolated integration environment

Level 4 — Production-like staging

Level 5 — Explicitly approved production experiment

Conceptual progression of experiment scope, not quantitative risk scores.

# **02 — Mathematical foundations**

## **2.1 Availability and failure frequency**

For a simplified repairable component:

\\[ A=\frac{MTBF}{MTBF+MTTR} \\]

Suppose mean time between failures is 720 hours and mean recovery time is five minutes.

\\[ A=\frac{720}{720+5/60} \approx99.9884\\% \\]

Reducing recovery time to one minute gives approximately 99.9977% availability under this model.

Chaos engineering primarily helps validate recovery behavior and discover failure mechanisms. It does not, by itself, establish the actual production failure frequency.

## **2.2 Experiment error-budget cost**

For a time-based 99.99% availability SLO over 30 days:

\\[ B=30\times24\times3600\times0.0001 \\]

\\[ B=259.2\text{ seconds} \\]

A production experiment causing 60 seconds of complete service unavailability would consume approximately 23.15% of that time-based budget.

For event-based SLOs, use failed eligible operations instead of downtime.

A chaos experiment must not assume that planned failures are automatically excluded from customer-facing SLO calculations.

## **2.3 Queue accumulation during failure**

Let normal incoming traffic be \\(\lambda\\), degraded processing capacity be \\(\mu_f\\), and fault duration be \\(T_f\\).

Under constant-rate assumptions:

\\[ Q_f=\max(0,\lambda-\mu_f)T_f \\]

If restored processing capacity is \\(\mu_r\\):

\\[ T\_{\text{drain}}=\frac{Q_f}{\mu_r-\lambda} \\]

This recovery is possible only when restored capacity exceeds incoming traffic.

Illustrative experiment:

| Parameter           | Value             |
| ------------------- | ----------------- |
| Incoming workload   | 2,000 TPS         |
| Degraded capacity   | 800 TPS           |
| Fault duration      | 30 seconds        |
| Accumulated backlog | 36,000 operations |
| Restored capacity   | 2,600 TPS         |
| Backlog drain time  | 60 seconds        |

010K20K30K40K0102030405060708090

Removing the fault at 30 seconds does not mean the service has recovered. The backlog remains until approximately 90 seconds in this simplified model.

## **2.4 Replication recovery capacity**

Let:

- \\(g\\): source log generation rate.
- \\(r\\): effective replica apply rate.
- \\(B\\): replication backlog.

Then:

\\[ T\_{\text{catchup}}=\frac{B}{r-g} \\]

For a replica disconnected for 120 seconds while the primary generates 50 MB/s:

\\[ B=120\times50=6000\text{ MB} \\]

If replica apply capacity is 80 MB/s:

\\[ T\_{\text{catchup}}=\frac{6000}{80-50}=200s \\]

If apply capacity is less than or equal to the ongoing generation rate, the replica cannot catch up without workload reduction or additional capacity.

## **2.5 Synchronous replication latency**

A simplified synchronous commit model is:

\\[ T\_{\text{commit}} \approx T\_{\text{execution}}+ \max(T\_{\text{local flush}},T\_{\text{remote ack}}) +T\_{\text{coordination}} \\]

The remote acknowledgement term can include network transport, replica queueing and durable log flush.

Adding 40 ms of one-way network delay can introduce approximately 80 ms of additional round-trip delay on an affected acknowledgement path.

The exact commit impact depends on protocol behavior, batching, concurrency, acknowledgement requirements and whether local and remote work overlap.

## **2.6 Quorum and partition tolerance**

For a static majority quorum:

\\[ Q=\left\lfloor\frac{N}{2}\right\rfloor+1 \\]

| Voters | Majority | Tolerated unavailable voters |
| ------ | -------- | ---------------------------- |
| 3      | 2        | 1                            |
| 5      | 3        | 2                            |
| 7      | 4        | 3                            |

A partition experiment must verify both availability and safety.

A majority alone does not guarantee safe promotion. The implementation must also enforce the required election, durability, history and fencing rules.

## **2.7 Statistical confidence in repeated experiments**

Suppose an experiment is repeated \\(n\\) times with zero observed failures.

Under independent, identically distributed Bernoulli trials, the one-sided 95% upper bound on failure probability is:

\\[ p\_{\text{upper}}=1-0.05^{1/n} \\]

For large \\(n\\), the rule of three approximates this as \\(3/n\\).

| Successful trials with no failures | Approximate 95% upper failure bound |
| ---------------------------------- | ----------------------------------- |
| 10                                 | 25.9%                               |
| 100                                | 2.95%                               |
| 1,000                              | 0.299%                              |
| 10,000                             | 0.030%                              |

Passing ten failover experiments does not establish five-nines reliability.

Real failure experiments may also be correlated, nonrepresentative or subject to changing configurations. Statistical confidence must be interpreted within those limitations.

# **03 — Fault injection architecture**

## **3.1 Enterprise chaos engineering platform**

A database chaos engineering platform requires a separate experiment control plane, bounded fault injection mechanisms, independent observability and business correctness validation.

### **Architectural responsibilities**

| Component            | Responsibility                            |
| -------------------- | ----------------------------------------- |
| Experiment catalog   | Versioned experiment definitions          |
| Policy controller    | Authorization and risk evaluation         |
| Target registry      | Verified infrastructure identities        |
| Orchestrator         | Experiment lifecycle management           |
| Fault adapter        | Apply and remove a bounded fault          |
| Safety controller    | Independently evaluate abort conditions   |
| Telemetry collector  | Capture system behavior                   |
| Workload generator   | Produce controlled representative traffic |
| Recovery validator   | Verify technical and business recovery    |
| Evidence repository  | Preserve reproducible experiment results  |
| Incident integration | Escalate unexpected impact                |

The safety controller should not depend exclusively on the orchestrator or the database being disrupted.

## **3.2 Experiment state machine**

\#chatgpt-mermaid-\_r_7nf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7nf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7nf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7nf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7nf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7nf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7nf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7nf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7nf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7nf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7nf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7nf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7nf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7nf\_ p{margin:0;}#chatgpt-mermaid-\_r_7nf\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7nf\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7nf\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7nf\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7nf\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_7nf\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_7nf\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_7nf\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_7nf\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7nf\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7nf\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_7nf\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_7nf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7nf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7nf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7nf\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_7nf\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7nf\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7nf\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7nf\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7nf\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7nf\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7nf\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7nf\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7nf\_ .cluster-label,#chatgpt-mermaid-\_r_7nf\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7nf\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7nf\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7nf\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7nf\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_7nf\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_7nf\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_7nf\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_7nf\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7nf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7nf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7nf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7nf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}DraftApprovedPreflightRejectedBaselineInjectingObservingAbortingRemovingFaultRecoveryIncidentValidatingPassedFailedInconclusiveArchivedPreconditions failInjection uncertainSafety thresholdDuration reachedCleanup uncertain

Experiment status and recovery status should remain separate.

An aborted experiment can recover successfully, while an experiment that completed its planned injection can fail recovery validation.

## **3.3 Experiment definition**

An illustrative versioned experiment specification:

```yaml
apiVersion: bankdbre/v1
kind: ChaosExperiment

metadata:
  name: payment-replica-network-latency
  version: 1

spec:
  environment: isolated-staging

  target:
    service: payment-database
    component: replica-02
    path: replication-test-proxy

  hypothesis:
    singleWriter: true
    acknowledgedPaymentLoss: 0
    duplicatePayments: 0
    recoveryTimeSeconds: 300

  fault:
    type: network-latency
    latencyMilliseconds: 40
    durationSeconds: 30

  preconditions:
    baselineHealthy: true
    telemetryAvailable: true
    backupValidated: true
    noConcurrentExperiment: true

  abort:
    maximumQueueDepth: 10000
    maximumErrorRatio: 0.05
    telemetryMissingSeconds: 10
    financialInvariantViolation: true

  approval:
    independentApproverRequired: true

  cleanup:
    verifyFaultRemoved: true
    escalateUnknownOutcome: true
```

This is a proposed BankDBRE contract, not a Kubernetes or Azure-native resource schema.

## **3.4 Safety controls**

A production-grade experiment platform requires:

| Control                    | Purpose                                             |
| -------------------------- | --------------------------------------------------- |
| Target allowlist           | Prevent accidental injection into unrelated systems |
| Environment verification   | Prevent unintended production execution             |
| Independent approval       | Separate experiment design from authorization       |
| Exclusive experiment lease | Prevent overlapping conflicting experiments         |
| Maximum duration           | Bound fault exposure                                |
| Independent watchdog       | Remove faults if the orchestrator fails             |
| Emergency stop             | Permit immediate operator intervention              |
| Telemetry freshness        | Stop experiments when visibility is lost            |
| Recovery readiness         | Ensure recovery mechanisms are available            |
| Cleanup verification       | Confirm that injected faults are removed            |
| Financial invariant gates  | Stop on suspected correctness violations            |

A Python `finally` block is useful for cleanup, but it cannot execute after every possible process termination or infrastructure failure.

External fault mechanisms should therefore have independent expiration or recovery controls where feasible.

## **3.5 Experiment reproducibility**

Every experiment should record:

- Experiment definition and version.
- Database engine version and configuration.
- Dataset identity and workload distribution.
- Infrastructure topology.
- Random seed, where applicable.
- Fault start, duration and removal timestamps.
- Actual observed fault characteristics.
- Baseline and recovery telemetry.
- Reconciliation results.
- Software and infrastructure changes.

Reproducibility means another engineer can reconstruct the relevant conditions. It does not mean distributed systems will always produce identical execution schedules.

# **04 — Database failure mechanisms**

## **4.1 Process crash versus graceful restart**

These are fundamentally different experiments.

| Property            | Graceful shutdown                 | Abrupt process crash                  |
| ------------------- | --------------------------------- | ------------------------------------- |
| New work            | Usually stopped cleanly           | Interrupted immediately               |
| Active transactions | Orderly termination or rollback   | Recovery required                     |
| Dirty pages         | May be flushed during shutdown    | May remain unwritten                  |
| Recovery            | Generally shorter                 | Depends on durable log and checkpoint |
| Client outcome      | Often predictable                 | Commit outcome may be unknown         |
| HA detection        | May receive explicit notification | Usually inferred from failure         |

A graceful restart validates operational restart behavior. It does not adequately validate crash recovery.

## **4.2 Write-ahead logging and crash recovery**

The precise recovery mechanism differs across engines.

### **SQL Server**

SQL Server uses transaction log-based recovery. Traditional recovery includes analysis, redo and undo concepts. Accelerated Database Recovery changes important rollback and recovery characteristics.

A crash experiment should examine:

- Recovery duration.
- Transaction log generation.
- Checkpoint behavior.
- Active transaction volume.
- Availability Group state.
- Acknowledged transaction preservation.
- Application reconnect behavior.

### **PostgreSQL**

PostgreSQL uses WAL replay to restore consistent physical database state after a crash.

Unlike a traditional undo-based engine, PostgreSQL does not generally perform physical rollback of every uncommitted heap change during crash recovery. Transaction visibility rules and transaction status determine whether tuple versions are visible.

Investigate WAL replay duration, checkpoint distance, transaction status, timeline continuity and startup behavior.

### **MySQL InnoDB**

InnoDB combines redo logging and undo-based transaction recovery.

A crash can require redo application and rollback of incomplete transactions. Recovery and rollback behavior can affect service availability and subsequent workload performance.

Relevant configuration includes:

```ini
innodb_flush_log_at_trx_commit = 1
sync_binlog = 1
```

These settings are important for durability, but guarantees also depend on storage behavior, replication configuration and the complete commit path.

## **4.3 Crash injection boundaries**

A useful conceptual test matrix:

| Crash boundary                        | Expected investigation                                 |
| ------------------------------------- | ------------------------------------------------------ |
| Before transaction begins             | No transaction effects                                 |
| During transaction execution          | No visible partial committed effects                   |
| Before durable commit                 | Transaction may be absent                              |
| After durable commit, before response | Committed transaction with unknown client outcome      |
| After acknowledgement                 | Must survive within the configured durability contract |
| During checkpoint                     | Recover consistent state                               |
| During replication apply              | Resume without unintended duplicate effects            |
| During backup                         | Incomplete backup must not be accepted as valid        |

These boundaries are particularly useful for deterministic simulation and source-level fault injection.

External process termination cannot reliably target every internal commit boundary without additional instrumentation.

## **4.4 Network failure mechanisms**

| Fault                    | Effect                              |
| ------------------------ | ----------------------------------- |
| Latency                  | Delayed request or acknowledgement  |
| Jitter                   | Variable response time              |
| Packet loss              | Retransmission and possible timeout |
| Bandwidth restriction    | Transport backlog                   |
| Connection reset         | Abrupt session termination          |
| Half-open connection     | Delayed failure detection           |
| Unidirectional partition | Asymmetric communication            |
| Bidirectional partition  | Complete path isolation             |
| DNS failure              | Endpoint resolution failure         |
| TLS failure              | Connection establishment failure    |

Packet loss and connection reset are not equivalent. TCP can recover from many lost packets without exposing an application-level failure, but recovery may increase latency substantially.

## **4.5 Network partition and split brain**

The most important partition invariant is:

\\[ |\text{authoritative writable leaders}|\leq1 \\]

During an experiment, verify that the minority partition cannot continue accepting authoritative writes after losing its right to lead.

Do not test this by allowing uncontrolled dual writers against real financial data.

## **4.6 CPU saturation**

CPU fault injection should establish whether the system can:

- Protect critical transactions.
- Bound runnable work.
- Reject excessive concurrency.
- Prevent retry amplification.
- Maintain administrative access.
- Recover after CPU capacity returns.

A CPU experiment should record throughput as well as utilization.

CPU utilization approaching 100% with stable throughput is different from 100% utilization with collapsing throughput.

## **4.7 Memory pressure**

Memory failure experiments can target:

| Layer                | Fault                            |
| -------------------- | -------------------------------- |
| Operating system     | Reduced available memory         |
| Container            | Memory limit pressure            |
| Database buffer pool | Reduced effective cache          |
| Execution workspace  | Concurrent sort/hash allocations |
| Application          | Excessive pending requests       |
| Connection layer     | High session concurrency         |

The expected effects may include increased physical I/O, execution spills, memory grant waits, paging or process termination.

An OOM termination is not equivalent to a controlled database memory reduction.

## **4.8 Storage latency and exhaustion**

Storage faults should be separated by subsystem.

| Storage subsystem        | Possible consequence              |
| ------------------------ | --------------------------------- |
| Data files               | Increased query latency           |
| Transaction log/WAL/redo | Commit delays                     |
| Temporary storage        | Sort/hash spill failures          |
| Undo storage             | Transaction and purge pressure    |
| Backup repository        | Backup or restore failure         |
| Replica log storage      | Replication transport/apply delay |

Injecting latency into the transaction log path can have a much greater effect on short OLTP transactions than introducing the same latency into a well-cached data-file path.

Disk exhaustion experiments must use disposable, quota-bounded storage. Never fill a shared host filesystem to test database behavior.

## **4.9 Transaction log exhaustion**

SQL Server log exhaustion may result from:

- Long-running transactions.
- Missing log backups.
- Replica progress constraints.
- Replication or CDC retention.
- Insufficient allocated log capacity.

An experiment should validate whether the monitoring system identifies the actual log reuse dependency before capacity is exhausted.

## **4.10 PostgreSQL WAL retention**

A stalled replication slot or failed archive destination can cause WAL retention.

The experiment should distinguish:

```plaintext
WAL generation
    → WAL transmission
    → WAL reception
    → Durable flush
    → Replay
    → Retention eligibility
```

Restoring transport does not necessarily immediately resolve retention if replay, slot progress or another retention dependency remains blocked.

## **4.11 MySQL redo, binary log and undo pressure**

MySQL experiments should distinguish:

| Mechanism  | Failure under investigation               |
| ---------- | ----------------------------------------- |
| Redo log   | Checkpoint pressure and write throughput  |
| Binary log | Replication history and PITR availability |
| Undo log   | Long-running snapshots and purge lag      |
| Relay log  | Replica receiver/applier backlog          |

A long-running read transaction can retain undo history even when it is not modifying any rows.

## **4.12 Backup and restore failures**

Useful experiments include incomplete backup artifacts, checksum mismatch, unavailable repositories, missing log history, unavailable encryption keys, interrupted restore and insufficient recovery capacity.

A backup platform should reject an incomplete artifact rather than silently treating it as recoverable.

# **05 — Cross-platform fault injection engineering**

All commands in this section are laboratory examples for disposable environments. They are not intended to be executed against production infrastructure.

## **5.1 Fault injection tooling comparison**

| Tool               | Layer             | Suitable experiments                                 |
| ------------------ | ----------------- | ---------------------------------------------------- |
| Toxiproxy          | TCP proxy         | Latency, bandwidth, timeout, connection interruption |
| Linux `tc netem`   | Network interface | Delay, jitter, packet loss, reordering               |
| Docker             | Container/process | Termination, pause, resource constraints             |
| Chaos Mesh         | Kubernetes        | Pod, network, stress and I/O experiments             |
| Azure Chaos Studio | Azure resources   | Supported service and agent-based faults             |
| Python             | Application/model | Deterministic failure injection                      |
| pytest/unittest    | Test harness      | Exceptions, timeouts and invariant validation        |

## **5.2 Toxiproxy architecture**

Toxiproxy introduces faults between a client and an upstream TCP service.

A proxy allows the experiment to affect one specific connection path without changing the entire host network.

### **Create an isolated PostgreSQL laboratory**

```bash
docker network create dbre-chaos-lab

docker run -d \
  --name chaos-pg \
  --network dbre-chaos-lab \
  -e POSTGRES_PASSWORD=lab-only-password \
  -e POSTGRES_DB=chaoslab \
  postgres:17
```

Start Toxiproxy:

```bash
docker run -d \
  --name chaos-proxy \
  --network dbre-chaos-lab \
  -p 127.0.0.1:8474:8474 \
  -p 127.0.0.1:15432:15432 \
  ghcr.io/shopify/toxiproxy:2.9.0
```

For repeatable CI experiments, pin verified image digests rather than relying solely on tags.

Create the proxy:

```bash
curl --fail-with-body \
  -X POST http://127.0.0.1:8474/proxies \
  -H 'Content-Type: application/json' \
  -d '{
    "name": "postgres-lab",
    "listen": "0.0.0.0:15432",
    "upstream": "chaos-pg:5432",
    "enabled": true
  }'
```

Applications on the host connect to port `15432` instead of directly connecting to PostgreSQL.

### **Inject downstream latency**

```bash
curl --fail-with-body \
  -X POST \
  http://127.0.0.1:8474/proxies/postgres-lab/toxics \
  -H 'Content-Type: application/json' \
  -d '{
    "name": "response-delay",
    "type": "latency",
    "stream": "downstream",
    "toxicity": 1.0,
    "attributes": {
      "latency": 100,
      "jitter": 20
    }
  }'
```

Remove the fault:

```bash
curl --fail-with-body \
  -X DELETE \
  http://127.0.0.1:8474/proxies/postgres-lab/toxics/response-delay
```

Verify the remaining toxics:

```bash
curl --fail-with-body \
  http://127.0.0.1:8474/proxies/postgres-lab/toxics
```

This experiment delays downstream TCP data. It does not necessarily add exactly 100 ms to every SQL statement, because database protocols and network buffering can involve multiple exchanges.

### **Cleanup**

```bash
docker rm -f chaos-proxy chaos-pg
docker network rm dbre-chaos-lab
```

Only remove the named disposable laboratory resources.

## **5.3 Linux traffic control**

Linux `netem` can emulate delay, jitter, packet loss and related network behavior.

On a dedicated Linux laboratory interface:

```bash
sudo tc qdisc add dev eth0 root netem \
  delay 40ms 10ms loss 0.1%
```

Inspect statistics:

```bash
tc -s qdisc show dev eth0
```

Remove the laboratory qdisc:

```bash
sudo tc qdisc del dev eth0 root
```

These commands affect the selected interface's outgoing traffic. Do not apply them to a shared host interface, remote administration path or production network.

On macOS, Linux `tc` experiments require a suitable Linux VM or container environment with the necessary networking capabilities.

## **5.4 Docker process failure experiments**

For an explicitly created disposable database container:

```bash
docker kill --signal=KILL chaos-pg
```

Restart the same container:

```bash
docker start chaos-pg
```

Inspect startup and recovery messages:

```bash
docker logs --timestamps chaos-pg
```

This is an abrupt process/container termination experiment. It does not simulate loss of the underlying storage device or prove power-loss durability.

A process crash and a storage failure must be tested separately.

## **5.5 Docker CPU constraints**

A controlled CPU reduction:

```bash
docker update --cpus=0.5 chaos-pg
```

Restore the intended laboratory allocation:

```bash
docker update --cpus=2 chaos-pg
```

Measure throughput, latency, scheduler pressure and application retries before, during and after the change.

Reducing CPU entitlement is not exactly equivalent to introducing competing CPU-intensive processes. Both can be useful experiments, but they model different resource conditions.

## **5.6 Kubernetes Chaos Mesh**

An illustrative bounded pod-failure experiment:

```yaml
apiVersion: chaos-mesh.org/v1alpha1
kind: PodChaos

metadata:
  name: dbre-replica-failure
  namespace: dbre-chaos-lab

spec:
  action: pod-failure
  mode: one

  selector:
    namespaces:
      - dbre-chaos-lab
    labelSelectors:
      app: banking-db-test
      chaos-approved: "true"

  duration: "30s"
```

This requires Chaos Mesh to be installed and the relevant CRDs and permissions to be configured.

The labels and namespace are illustrative. Verify that the selector resolves only to the intended disposable target before applying any experiment.

### **Network experiment**

```yaml
apiVersion: chaos-mesh.org/v1alpha1
kind: NetworkChaos

metadata:
  name: dbre-network-delay
  namespace: dbre-chaos-lab

spec:
  action: delay
  mode: one

  selector:
    namespaces:
      - dbre-chaos-lab
    labelSelectors:
      app: banking-db-test
      chaos-approved: "true"

  delay:
    latency: "100ms"
    jitter: "20ms"

  duration: "30s"
```

The precise network direction, runtime support and cleanup behavior must be checked against the installed Chaos Mesh version.

## **5.7 Azure Chaos Studio**

Azure Chaos Studio provides controlled experiments using supported fault types and Azure resource targets.

For managed database services, customers generally cannot inject arbitrary host-level faults.

Use supported service capabilities, approved failover mechanisms, application-side fault injection and network-path experiments.

| Azure database platform          | Suitable validation direction                                |
| -------------------------------- | ------------------------------------------------------------ |
| Azure SQL Database               | Supported failover/recovery operations and client resilience |
| Azure SQL Managed Instance       | Supported HA/DR exercises and application recovery           |
| Azure PostgreSQL Flexible Server | Supported HA failover and replica recovery                   |
| Azure MySQL Flexible Server      | Supported HA failover and replica recovery                   |
| SQL Server on Azure VM           | VM-level and database-level controlled experiments           |

The exact Chaos Studio fault catalog, regional support and service-tier restrictions are version-dependent. These have not been live-verified in this lesson.

## **5.8 SQL Server-specific laboratories**

### **Capture recovery and availability state**

```sql
SELECT
    name,
    state_desc,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases;
```

Availability Group diagnostics:

```sql
SELECT
    DB_NAME(database_id) AS database_name,
    is_local,
    synchronization_state_desc,
    synchronization_health_desc,
    log_send_queue_size,
    log_send_rate,
    redo_queue_size,
    redo_rate
FROM sys.dm_hadr_database_replica_states;
```

Capture these values before, during and after an approved HA experiment.

### **Log capacity monitoring**

```sql
SELECT
    total_log_size_in_bytes,
    used_log_space_in_bytes,
    used_log_space_in_percent
FROM sys.dm_db_log_space_usage;
```

For a log-pressure experiment, use a dedicated test database with a controlled size limit and a bounded workload.

Never disable the production backup chain simply to create log pressure.

## **5.9 PostgreSQL-specific laboratories**

On a dedicated physical standby, replay can be paused:

```sql
SELECT pg_wal_replay_pause();
```

Observe:

```sql
SELECT
    pg_is_in_recovery(),
    pg_last_wal_receive_lsn(),
    pg_last_wal_replay_lsn(),
    pg_last_xact_replay_timestamp();
```

Resume replay:

```sql
SELECT pg_wal_replay_resume();
```

This models an apply interruption, not necessarily a replication transport interruption.

WAL may continue arriving while replay is paused, so storage growth must be monitored and bounded.

On the primary:

```sql
SELECT
    application_name,
    state,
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

## **5.10 MySQL-specific laboratories**

On an isolated conventional asynchronous replica:

```sql
STOP REPLICA SQL_THREAD;
```

Inspect:

```sql
SHOW REPLICA STATUS;
```

Resume the applier:

```sql
START REPLICA SQL_THREAD;
```

To investigate receiver interruption separately, the receiver thread can be stopped and restarted in an appropriate laboratory topology.

These operations are not a general-purpose procedure for manipulating Group Replication internal channels.

Inspect worker state:

```sql
SELECT
    CHANNEL_NAME,
    WORKER_ID,
    SERVICE_STATE,
    LAST_ERROR_NUMBER,
    LAST_APPLIED_TRANSACTION,
    APPLYING_TRANSACTION
FROM
    performance_schema.replication_applier_status_by_worker;
```

## **5.11 Cross-engine experiment matrix**

| Experiment                  | SQL Server               | PostgreSQL              | MySQL                      |
| --------------------------- | ------------------------ | ----------------------- | -------------------------- |
| Abrupt process crash        | Disposable SQL container | Disposable PG container | Disposable MySQL container |
| Client latency              | TCP proxy                | TCP proxy               | TCP proxy                  |
| Replication transport delay | Isolated network path    | Isolated network path   | Isolated network path      |
| Apply interruption          | Controlled AG test       | Replay pause            | Stop replica SQL thread    |
| Log retention               | Log reuse dependency     | WAL slot/archive        | Binlog retention           |
| Version retention           | Version store/ADR        | MVCC snapshots          | Undo history               |
| Local failover              | AG/FCI test              | HA manager test         | InnoDB Cluster test        |
| Recovery validation         | Log/backup history       | WAL/timeline            | GTID/binlog history        |

# **06 — Database source-code investigation**

## **6.1 Why source-level fault injection matters**

External faults provide realistic system behavior, but they cannot always reproduce precise internal failure boundaries.

Source-level instrumentation allows experiments such as:

```plaintext
Crash immediately before log flush
Crash immediately after log flush
Return an I/O error during page write
Delay replication acknowledgement
Interrupt transaction publication
Fail during checkpoint completion
```

These experiments help validate storage and transaction invariants that may be difficult to exercise through ordinary network or process faults.

## **6.2 PostgreSQL source investigation**

| Source area                                 | Relevant mechanism               |
| ------------------------------------------- | -------------------------------- |
| `src/backend/access/transam/xlog.c`         | WAL management                   |
| `src/backend/access/transam/xlogrecovery.c` | WAL recovery                     |
| `src/backend/access/transam/xact.c`         | Transaction commit/abort         |
| `src/backend/storage/buffer/bufmgr.c`       | Buffer and dirty-page management |
| `src/backend/storage/lmgr/lock.c`           | Lock management                  |
| `src/backend/replication/walsender.c`       | WAL transmission                 |
| `src/backend/replication/walreceiver.c`     | WAL reception                    |
| `src/backend/replication/syncrep.c`         | Synchronous replication          |
| `src/backend/postmaster/checkpointer.c`     | Checkpoint orchestration         |

PostgreSQL's newer source trees also contain injection-point infrastructure and associated testing facilities. Investigate the version-specific implementation and build configuration before attempting to use them.

### **Source investigation sequence**

```plaintext
Transaction commit
    → WAL record construction
    → Required WAL flush
    → Transaction status publication
    → Synchronous replication wait, if required
    → Client response
```

The sequence is conceptual; inspect the selected PostgreSQL release for exact ordering and configuration-dependent paths.

## **6.3 MySQL InnoDB source investigation**

| Source area                         | Relevant mechanism                    |
| ----------------------------------- | ------------------------------------- |
| `storage/innobase/log/`             | Redo logging                          |
| `storage/innobase/trx/trx0trx.cc`   | Transaction lifecycle                 |
| `storage/innobase/trx/trx0roll.cc`  | Transaction rollback                  |
| `storage/innobase/trx/trx0purge.cc` | Undo purge                            |
| `storage/innobase/buf/buf0flu.cc`   | Dirty-page flushing                   |
| `storage/innobase/lock/`            | Locking                               |
| `sql/binlog.cc`                     | Binary log and commit coordination    |
| `sql/rpl_*`                         | Replication-related server components |

MySQL's debug builds and test infrastructure include mechanisms such as DBUG and Debug Sync that can help coordinate internal execution points.

A valuable investigation is the interaction between InnoDB transaction durability and binary log commit coordination.

## **6.4 SQL Server internal investigation**

SQL Server's proprietary source code is not generally available for this purpose.

Use supported evidence instead.

| Internal property       | Observable evidence                          |
| ----------------------- | -------------------------------------------- |
| Log flush               | `WRITELOG` and file I/O statistics           |
| Crash recovery          | Error logs and recovery progress             |
| Replica acknowledgement | HADR waits and replica DMVs                  |
| Worker pressure         | Scheduler DMVs and `THREADPOOL`              |
| Memory pressure         | Grant DMVs and memory clerks                 |
| Failover                | Availability Group state and Extended Events |
| Query interruption      | Session/request state and event traces       |

The source maps in this section are investigation guides. No database engine source checkout was inspected, modified or compiled in this lesson.

# **07 — Build from scratch: BankDBRE v0.10**

## **7.1 Actual implementation milestone**

## **BankDBRE v0.10**

Deterministic chaos experiment simulator

96 tests passed

Inherited tests

# **84**

New tests

# **12**

Test execution time

# **0.104s**

Actual execution against the extracted v0.9 package and new v0.10 modules. ZIP archive integrity verified.

Download BankDBRE v0.10 — complete source code and test results

The implementation was built by extracting the actual `bankdbre_v09.zip` package from Lesson 41 and adding new chaos experiment modules. All inherited Python source files were retained.

## **7.2 Capstone evolution**

| Version   | Lesson | Capability               |
| --------- | ------ | ------------------------ |
| v0.1      | 33     | DBRE fundamentals        |
| v0.2      | 34     | High availability        |
| v0.3      | 35     | Backup and restore       |
| v0.4      | 36     | Disaster recovery        |
| v0.5      | 37     | Replication              |
| v0.6      | 38     | Maintenance              |
| v0.7      | 39     | Capacity planning        |
| v0.8      | 40     | Observability            |
| v0.9      | 41     | Incident response        |
| **v0.10** | **42** | **Chaos engineering**    |
| v0.11     | 43     | Zero-downtime migration  |
| v1.0      | 44     | Integrated DBRE capstone |

## **7.3 Actual package structure**

```plaintext
bankdbre_v10/
├── ha_model.py
├── backup.py
├── dr.py
├── replication.py
├── maintenance.py
├── capacity.py
├── observability.py
├── incident.py
├── chaos.py                     NEW
│
├── test_ha_model.py
├── test_backup.py
├── test_dr.py
├── test_replication.py
├── test_maintenance.py
├── test_capacity.py
├── test_observability.py
├── test_incident.py
├── test_chaos.py                NEW
└── test-results.txt             UPDATED
```

## **7.4 Implementation scope**

The new module is a deliberately bounded, deterministic simulation.

| Capability                                  | Status          |
| ------------------------------------------- | --------------- |
| Immutable experiment specification          | Implemented     |
| Simulation-only environment restriction     | Implemented     |
| Independent approval check                  | Implemented     |
| Fault duration validation                   | Implemented     |
| Synthetic outage                            | Implemented     |
| Synthetic capacity degradation              | Implemented     |
| Synthetic partition as zero capacity        | Implemented     |
| Queue accumulation                          | Implemented     |
| Queue-based abort condition                 | Implemented     |
| Bounded recovery period                     | Implemented     |
| Missing telemetry preflight gate            | Implemented     |
| Financial reconciliation integration        | Implemented     |
| Incident validation and closure integration | Implemented     |
| Deterministic experiment trace              | Implemented     |
| Real network fault injection                | Not implemented |
| Real database failover                      | Not implemented |
| Durable experiment orchestration            | Not implemented |

## **7.5 Experiment specification**

The actual new module defines:

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Experiment:
    name: str
    fault: str
    duration: int

    arrivals: int = 100
    normal_capacity: int = 150
    fault_capacity: int = 0

    max_queue: int = 500
    recovery_limit: int = 30

    environment: str = "simulation"
```

All workload rates represent integer operations per simulated second.

The experiment does not use real wall-clock delays. A 30-second simulated experiment can execute almost immediately.

## **7.6 Safety policy**

The implementation rejects:

- Environments other than `simulation`.
- Missing or identical operator and approver names.
- Unsupported fault types.
- Fault durations exceeding 60 simulated seconds.
- Recovery limits exceeding 300 simulated seconds.
- Invalid or negative workload parameters.
- Normal capacity that cannot exceed incoming workload.
- Nonzero processing capacity for the modeled outage and partition faults.

These limits are educational design choices, not universal production chaos engineering thresholds.

## **7.7 Deterministic simulation algorithm**

The core queue model is:

```python
q = 0
trace = []
aborted = False
injected = 0

for tick in range(1, spec.duration + 1):
    q = max(
        0,
        q + spec.arrivals - spec.fault_capacity
    )

    injected = tick

    trace.append((tick, "fault", q))

    if q >= spec.max_queue:
        aborted = True
        break
```

The recovery phase restores normal processing capacity:

```python
recovery = 0

while q and recovery < spec.recovery_limit:
    recovery += 1

    q = max(
        0,
        q + spec.arrivals - spec.normal_capacity
    )

    trace.append((
        injected + recovery,
        "recovery",
        q
    ))
```

This is a discrete-time fluid queue model.

It does not simulate individual SQL statements, lock scheduling, network messages or transaction execution.

## **7.8 Interactive model of experiment behavior**

### **Deterministic chaos experiment laboratory**

Incoming operations per second

100

Normal processing capacity

150

Capacity during fault

0

Planned fault duration

3s

Abort queue threshold

500

Queue model outcome

RECOVERED

Fault exposure

Queue depth

Abort threshold

Peak backlog

# **300**

Actual fault exposure

# **3s**

Recovery observation

# **6s**

Remaining backlog

# **0**

Reset experimentIllustrative interactive queue model with a 60-second recovery observation limit. It does not execute the Python package or inject real faults.

Notice that the abort threshold is evaluated at discrete observation points. The queue may exceed the threshold before the fault is removed.

A real safety controller must account for sampling delay, telemetry transport delay and fault removal latency.

## **7.9 Financial reconciliation integration**

The actual module imports the existing Lesson 41 implementation:

```python
from incident import Incident, reconcile
```

Recovery evidence is evaluated using:

```python
evidence = (
    None
    if acknowledged is None or recovered is None
    else reconcile(
        acknowledged,
        recovered,
        settled
    )
)

correct = (
    evidence is not None
    and not any(evidence.values())
)
```

The inherited reconciliation function reports:

| Field             | Meaning                                      |
| ----------------- | -------------------------------------------- |
| `missing`         | Acknowledged operations absent from recovery |
| `uncertain`       | Recovered operations without acknowledgement |
| `mismatch`        | Different payload fingerprints               |
| `settled_missing` | External settlements absent from recovery    |

The simulator deliberately treats any unresolved discrepancy, including uncertain operations, as insufficient for a passing experiment.

An uncertain operation is not necessarily an incorrect transaction. In a real system, it requires authoritative outcome resolution.

## **7.10 Incident response integration**

The new module creates an instance of the existing incident model:

```python
incident = Incident(
    "synthetic-payments",
    operator
)
```

When the simulated queue is drained and supplied reconciliation evidence is clean:

```python
incident.validate(
    True,
    True,
    True,
    True
)

incident.close(operator)
```

This demonstrates integration with the inherited validation and closure lifecycle.

The boolean values are simulation assertions, not independently measured dependency health or rollback verification.

## **7.11 Execute a normal experiment**

```python
from chaos import Experiment, run

spec = Experiment(
    name="payment-outage",
    fault="outage",
    duration=3
)

result = run(
    spec,
    approved_by="reviewer",
    operator="operator",
    acknowledged={"PAY-001": "hash-A"},
    recovered={"PAY-001": "hash-A"}
)

print(result)
```

The expected deterministic trace is:

| Simulated second | Phase    | Queue |
| ---------------- | -------- | ----- |
| 1                | Fault    | 100   |
| 2                | Fault    | 200   |
| 3                | Fault    | 300   |
| 4                | Recovery | 250   |
| 5                | Recovery | 200   |
| 6                | Recovery | 150   |
| 7                | Recovery | 100   |
| 8                | Recovery | 50    |
| 9                | Recovery | 0     |

Expected outcome:

```plaintext
status: PASS
fault_seconds: 3
recovery_seconds: 6
queue: 0
incident: CLOSED
fault_removed: True
```

The six-second recovery result is simulated time, not an actual database recovery benchmark.

## **7.12 Abort experiment**

```python
from dataclasses import replace

bounded = replace(
    spec,
    max_queue=200
)

result = run(
    bounded,
    approved_by="reviewer",
    operator="operator",
    acknowledged={"PAY-001": "hash-A"},
    recovered={"PAY-001": "hash-A"}
)
```

Expected:

```plaintext
status: ABORTED
fault_seconds: 2
recovery_seconds: 4
queue: 0
incident: CLOSED
fault_removed: True
```

The experiment is aborted, even though the modeled service subsequently recovers.

## **7.13 Financial correctness failure**

```python
result = run(
    spec,
    approved_by="reviewer",
    operator="operator",
    acknowledged={"PAY-001": "hash-A"},
    recovered={},
    settled={"PAY-001"}
)
```

Expected:

```plaintext
status: FAIL
queue: 0
missing: PAY-001
settled_missing: PAY-001
incident: DECLARED
```

The queue has recovered, but the financial correctness condition has failed.

This illustrates why performance recovery and business recovery must be evaluated independently.

## **7.14 Actual test execution**

The following command was executed against the complete v0.10 package:

```bash
python -m unittest -v
```

Actual output:

```plaintext
----------------------------------------------------------------------
Ran 96 tests in 0.104s

OK
```

New tests:

| Test                                  | Actual result |
| ------------------------------------- | ------------- |
| Deterministic outage recovery         | PASS          |
| Repeatability                         | PASS          |
| Queue threshold abort                 | PASS          |
| Recovery deadline violation           | PASS          |
| Missing telemetry gate                | PASS          |
| Missing reconciliation evidence       | PASS          |
| Acknowledged and settled payment loss | PASS          |
| Payload mismatch                      | PASS          |
| Production scope rejection            | PASS          |
| Self-approval rejection               | PASS          |
| Invalid experiment bounds             | PASS          |
| Partial capacity degradation          | PASS          |

All 84 inherited tests also passed.

## **7.15 Implementation limitations**

The implementation is a simulation milestone, not a production chaos platform.

| Limitation                              | Required future capability                       |
| --------------------------------------- | ------------------------------------------------ |
| Fixed integer workload rates            | Representative stochastic workload model         |
| Partition modeled as zero capacity      | Explicit network topology and consensus behavior |
| Supplied acknowledgement evidence       | Independent transaction evidence collection      |
| No real transaction execution           | Engine-backed workload adapters                  |
| No actual financial ledger validation   | Executable financial invariants                  |
| No telemetry sampling during experiment | Continuous independent safety monitoring         |
| In-memory state                         | Durable experiment and action store              |
| Actor names are strings                 | Authenticated identity and authorization         |
| Fault removal is a model transition     | Real cleanup and readback verification           |
| No concurrent experiment coordination   | Distributed leases and scope locking             |
| No actual SLI measurements              | Instrumented workload and telemetry integration  |
| No enforced writer fencing              | Resource-level fencing                           |

The current reconciliation interface also permits empty supplied transaction maps to be considered clean. A production validator must require sufficient workload evidence and prove completeness.

The simulator does not independently verify that a real database has recovered.

# **08 — Performance and resilience analysis**

## **8.1 Measuring fault amplification**

A small infrastructure fault can produce a disproportionately large business impact.

Define latency amplification:

\\[ A_L=\frac{L\_{\text{fault}}}{L\_{\text{baseline}}} \\]

Throughput retention:

\\[ R_T=\frac{TPS\_{\text{fault}}}{TPS\_{\text{baseline}}} \\]

Illustrative measurements:

| Metric                 | Baseline  | During fault |
| ---------------------- | --------- | ------------ |
| Payment p99            | 100 ms    | 1,800 ms     |
| Throughput             | 2,000 TPS | 1,100 TPS    |
| CPU                    | 55%       | 90%          |
| Active connections     | 200       | 950          |
| Attempts per operation | 1.02      | 2.80         |

Then:

\\[ A_L=18 \\]

\\[ R_T=55\\% \\]

A relatively modest fault can trigger an 18-fold tail latency increase if application retries and queueing amplify it.

## **8.2 Recovery phases**

Successful operations/sAttempted operations/s

02K4K6K8K0102030405060708090

Illustrative response to a temporary database fault and retry amplification.

A typical recovery sequence includes fault onset, degradation, failure detection, mitigation, fault removal, reconnect, backlog drain and sustained steady-state validation.

Measure each phase independently.

## **8.3 Recovery time decomposition**

A simplified sequential model:

\\[ RTO\_{\text{actual}}= T_d+T_e+T_f+T_r+T_b+T_v \\]

Where:

| Term      | Meaning                    |
| --------- | -------------------------- |
| \\(T_d\\) | Failure detection          |
| \\(T_e\\) | Election or authorization  |
| \\(T_f\\) | Database failover/recovery |
| \\(T_r\\) | Application reconnection   |
| \\(T_b\\) | Backlog drain              |
| \\(T_v\\) | Business validation        |

Illustrative local failover:

| Stage                    | Duration  |
| ------------------------ | --------- |
| Detection                | 10 s      |
| Election                 | 5 s       |
| Database promotion       | 20 s      |
| Application reconnection | 15 s      |
| Backlog drain            | 40 s      |
| Business validation      | 30 s      |
| **Total**                | **120 s** |

Detection

10s

Election

5s

Promotion

20s

Reconnect

15s

Backlog drain

40s

Validation

30s

If stages overlap, calculate the recovery critical path rather than summing every duration.

## **8.4 Coordinated omission**

A closed-loop workload generator may stop issuing new requests while existing requests are blocked.

During a database outage, this can artificially reduce measured offered load and hide queueing delays.

Compare:

| Workload model    | Behavior                                                   |
| ----------------- | ---------------------------------------------------------- |
| Closed-loop       | Next operation follows previous completion                 |
| Open-loop         | Operations arrive according to an external schedule        |
| Bounded open-loop | Scheduled arrivals with explicit rejection or queue limits |

For chaos experiments, capture scheduled arrival time, actual dispatch time, completion time and rejected operations.

Latency should include relevant queueing time rather than only the database execution interval.

## **8.5 Experimental control**

A strong experiment compares equivalent workload conditions.

| Variable       | Control requirement                        |
| -------------- | ------------------------------------------ |
| Dataset        | Same distribution and size                 |
| Workload       | Same arrival schedule or reproducible seed |
| Cache state    | Comparable warm/cold conditions            |
| Engine version | Fixed                                      |
| Configuration  | Fixed except intended variable             |
| Maintenance    | Controlled or recorded                     |
| Infrastructure | Comparable capacity                        |
| Fault          | Measured duration and intensity            |

Avoid concluding that a resilience mechanism improved performance when the second experiment merely benefited from a warmer cache or lower workload.

# **09 — Observability and experiment evidence**

## **9.1 Chaos experiment telemetry**

Extend the observability architecture from Lesson 40 with experiment-specific metrics.

| Proposed metric                             | Type      |
| ------------------------------------------- | --------- |
| `dbre_chaos_experiments_total`              | Counter   |
| `dbre_chaos_active_experiments`             | Gauge     |
| `dbre_chaos_fault_duration_seconds`         | Histogram |
| `dbre_chaos_recovery_duration_seconds`      | Histogram |
| `dbre_chaos_aborts_total`                   | Counter   |
| `dbre_chaos_cleanup_failures_total`         | Counter   |
| `dbre_chaos_invariant_violations_total`     | Counter   |
| `dbre_chaos_last_success_timestamp_seconds` | Gauge     |
| `dbre_chaos_telemetry_age_seconds`          | Gauge     |

Use bounded labels such as environment, service, fault type and result.

Do not use individual payment identifiers or arbitrary experiment UUIDs as Prometheus metric labels. Preserve those identifiers in logs, traces and experiment evidence instead.

## **9.2 Experiment event schema**

```json
{
  "experiment_id": "CHAOS-0042",
  "experiment_version": 1,
  "event_type": "fault_removed",
  "environment": "isolated-staging",
  "target": "payment-test-replica",
  "fault_type": "network-latency",
  "event_time": "2026-12-25T07:00:30Z",
  "duration_seconds": 30,
  "cleanup_verified": true
}
```

These are illustrative identifiers and timestamps.

## **9.3 PromQL examples**

Experiment failure ratio:

```promql
sum(
  increase(dbre_chaos_experiments_total{
    result="failed"
  }[30d])
)
/
sum(
  increase(dbre_chaos_experiments_total[30d])
)
```

Define how aborted and inconclusive experiments are included in the denominator. Otherwise, the metric can conceal incomplete validation.

Recovery duration percentile:

```promql
histogram_quantile(
  0.95,
  sum by (le, fault_type) (
    rate(
      dbre_chaos_recovery_duration_seconds_bucket[7d]
    )
  )
)
```

Rare experiments may produce too few observations for meaningful percentile estimates. Preserve individual experiment durations as evidence.

## **9.4 Missing telemetry safety alert**

```yaml
- alert: ChaosExperimentTelemetryStale
  expr: |
    (dbre_chaos_active_experiments > 0)
    and on(service, environment)
    (dbre_chaos_telemetry_age_seconds > 10)
  for: 5s
  labels:
    severity: critical
  annotations:
    summary: Active experiment telemetry is stale
```

A separate absence detector is also required because the expression above cannot detect every situation in which the telemetry series disappears entirely.

An alert notification alone is not a sufficiently reliable emergency stop. The safety controller needs an independent mechanism to remove the fault.

## **9.5 Financial invariant alert**

```yaml
- alert: ChaosFinancialInvariantViolation
  expr: |
    increase(
      dbre_chaos_invariant_violations_total[1m]
    ) > 0
  labels:
    severity: critical
  annotations:
    summary: Financial correctness invariant violated
```

In a real experiment, correctness validation should be part of the immediate abort mechanism, not depend solely on Prometheus scrape and evaluation intervals.

## **9.6 Chaos engineering dashboard**

### **Database resilience experiment**

Recovered

Illustrative experiment dashboard — not live measurements

Fault exposure

# **30 s**

Business recovery

# **120 s**

Objective: 300 s

Missing acknowledged payments

# **0**

Duplicate financial postings

# **0**

**Service latency**

0 ms1.5K ms3K ms4.5K ms010203040506080100120

Fault removal verified

Single authoritative writer

Replication recovery verified

Payment reconciliation complete

Steady-state recovery confirmed

## **9.7 Evidence bundle**

A proposed experiment evidence directory:

```plaintext
evidence/
└── CHAOS-0042/
    ├── experiment.yaml
    ├── approval.json
    ├── environment.json
    ├── baseline-metrics.json
    ├── fault-events.jsonl
    ├── workload-results.csv
    ├── database-diagnostics/
    ├── replication-positions.json
    ├── recovery-metrics.json
    ├── reconciliation.json
    ├── cleanup-verification.json
    └── experiment-report.md
```

This evidence should be retained independently of the infrastructure being tested.

# **10 — Failure scenarios and production runbooks**

The following runbooks describe experiment designs and response policies, rather than instructions to disrupt production services.

## **10.1 CE-001 — Primary process crash**

| Stage         | Procedure                                                  |
| ------------- | ---------------------------------------------------------- |
| Preconditions | Healthy replica topology, valid backup, synthetic workload |
| Fault         | Abrupt termination of isolated primary process             |
| Observe       | Detection, election, promotion and client recovery         |
| Abort         | Conflicting writers or unexpected scope                    |
| Recovery      | Verify old primary fencing and new writer                  |
| Acceptance    | Required RPO/RTO and financial invariants                  |

An experiment that merely demonstrates successful process restart does not validate HA failover.

## **10.2 CE-002 — Graceful database restart**

Validate connection draining, application reconnect behavior, planned maintenance procedures and restart duration.

Compare graceful restart results with abrupt process crash results.

## **10.3 CE-003 — Network latency**

Inject a bounded delay into one controlled database connection path.

Measure client latency, commit latency, connection pool occupancy, retry behavior and timeout frequency.

Abort if the workload exceeds the predefined safety envelope.

## **10.4 CE-004 — Packet loss**

Introduce a small controlled packet-loss rate in an isolated network.

Observe retransmission, TCP throughput, connection timeout behavior and database request latency.

Do not assume that a 1% packet-loss rate produces a 1% transaction failure rate.

## **10.5 CE-005 — Network partition**

Validate quorum behavior, leader fencing, read routing and authoritative write ownership.

The key invariant is that conflicting authoritative writes are never accepted.

## **10.6 CE-006 — Connection reset**

Interrupt a controlled client connection while a transaction is in progress.

Validate whether the application distinguishes known failure, successful commit and unknown outcome.

## **10.7 CE-007 — CPU pressure**

Reduce CPU entitlement or introduce bounded synthetic CPU competition.

Observe runnable work, throughput, tail latency and admission control.

Verify that noncritical workloads do not starve critical transactions.

## **10.8 CE-008 — Memory pressure**

Use isolated container or database memory constraints.

Observe cache behavior, spills, query execution memory, process survival and recovery.

Verify that resource exhaustion does not produce silent transaction loss.

## **10.9 CE-009 — Storage latency**

Inject latency only through an approved disposable storage or I/O test mechanism.

Compare data-file latency with transaction log latency.

Monitor commit performance and application retry amplification.

## **10.10 CE-010 — Disk exhaustion**

Use a quota-limited disposable filesystem or test volume.

Validate capacity alerts, time-to-exhaustion forecasts, error handling and recovery procedures.

Never use the host root filesystem or shared production storage as the experiment target.

## **10.11 CE-011 — SQL Server log pressure**

Use a dedicated test database to reproduce a controlled log reuse dependency.

Verify that monitoring identifies the actual cause and that the response preserves the recovery chain.

## **10.12 CE-012 — PostgreSQL WAL retention**

Pause an isolated consumer or standby replay under bounded WAL generation.

Verify slot retention, filesystem capacity, alert timing and catch-up behavior.

## **10.13 CE-013 — InnoDB undo retention**

Hold a controlled long-running consistent snapshot while generating bounded updates.

Observe history list growth and purge recovery after the snapshot ends.

## **10.14 CE-014 — Replication transport failure**

Interrupt only the replication path.

Verify source-side retention, receiver progress, lag alerts and reconnection.

## **10.15 CE-015 — Replication apply failure**

Allow transport to continue while apply is interrupted.

Verify that monitoring distinguishes received data from applied data.

## **10.16 CE-016 — Backup failure**

Introduce a controlled failure into a disposable backup repository or synthetic backup operation.

Verify incomplete artifact rejection, recoverable-point monitoring and escalation.

## **10.17 CE-017 — Restore failure**

Interrupt an isolated restore or supply an intentionally invalid test artifact.

Verify that partial recovery is not published as a valid production database.

## **10.18 CE-018 — Application retry storm**

Use a synthetic workload and compare unbounded retry behavior with a bounded retry budget.

Verify that retry amplification does not prevent database recovery.

## **10.19 CE-019 — Cascading dependency failure**

Introduce a bounded database fault while monitoring application queues, connection pools, messaging consumers and downstream services.

Validate bulkheads and circuit breakers.

## **10.20 CE-020 — Chaos controller failure**

Terminate the experiment orchestrator during an active test.

Verify that an independent watchdog or expiration mechanism removes the fault.

This is one of the most important safety experiments for a production chaos platform.

## **10.21 Universal abort runbook**

\#chatgpt-mermaid-\_r_84f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_84f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_84f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_84f\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_84f\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_84f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_84f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_84f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_84f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_84f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_84f\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_84f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_84f\_ p{margin:0;}#chatgpt-mermaid-\_r_84f\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_84f\_ .label text,#chatgpt-mermaid-\_r_84f\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ .node rect,#chatgpt-mermaid-\_r_84f\_ .node circle,#chatgpt-mermaid-\_r_84f\_ .node ellipse,#chatgpt-mermaid-\_r_84f\_ .node polygon,#chatgpt-mermaid-\_r_84f\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .rough-node .label text,#chatgpt-mermaid-\_r_84f\_ .node .label text,#chatgpt-mermaid-\_r_84f\_ .image-shape .label,#chatgpt-mermaid-\_r_84f\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_84f\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .rough-node .label,#chatgpt-mermaid-\_r_84f\_ .node .label,#chatgpt-mermaid-\_r_84f\_ .image-shape .label,#chatgpt-mermaid-\_r_84f\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_84f\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_84f\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_84f\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_84f\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_84f\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_84f\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_84f\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_84f\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_84f\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_84f\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_84f\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_84f\_ .icon-shape,#chatgpt-mermaid-\_r_84f\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_84f\_ .icon-shape p,#chatgpt-mermaid-\_r_84f\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_84f\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_84f\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_84f\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_84f\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_84f\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_84f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_84f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_84f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_84f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_84f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_84f\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_84f\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_84f\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_84f\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_84f\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .node rect,#chatgpt-mermaid-\_r_84f\_ .node circle,#chatgpt-mermaid-\_r_84f\_ .node ellipse,#chatgpt-mermaid-\_r_84f\_ .node polygon,#chatgpt-mermaid-\_r_84f\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_84f\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_84f\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_84f\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_84f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_84f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Abort condition detectedStop further fault injectionRequest bounded faultremovalRemoval verified?Validate database andapplication recoveryDeclare operational incidentIndependent recoverymechanismCorrectness verified?Record aborted experimentand evidenceContain affected writes andreconcileYesNo or unknownYesNo

Do not start another experiment until the previous experiment's cleanup and recovery state are understood.

# **11 — Resilience optimization engineering**

## **11.1 Retry budgets**

Retry behavior should be treated as additional load, not free reliability.

For independent retryable failure probability \\(p\\) and at most \\(k\\) retries:

\\[ E[A]=\sum\_{i=0}^{k}p^i \\]

At \\(p=0.8\\) with three retries:

\\[ E[A]=2.952 \\]

A 2,000 TPS original workload could therefore generate approximately 5,904 attempts/s under the model.

No retry1 retry3 retries

02460%20%40%60%80%100%

Illustrative expected attempts per original operation under independent failure assumptions.

Retries should use bounded attempts, exponential backoff, jitter, deadline propagation and outcome-aware transaction handling.

## **11.2 Circuit breaker state machine**

Chaos experiments should verify that a circuit breaker opens under the intended failure conditions and that half-open probes do not overwhelm a recovering database.

Circuit breakers do not resolve unknown commit outcomes.

## **11.3 Bulkheads and workload isolation**

A banking database platform should isolate workloads according to business priority and resource demand.

| Workload         | Isolation mechanism                |
| ---------------- | ---------------------------------- |
| Payment posting  | Dedicated admission budget         |
| Balance inquiry  | Consistency-aware routing          |
| Customer history | Bounded concurrency                |
| Reporting        | Read replicas or separate platform |
| Settlement       | Reserved processing capacity       |
| Maintenance      | Resource and scheduling budget     |
| Reconciliation   | Controlled independent processing  |

Chaos experiments should verify that reporting or batch workloads cannot consume all resources required for payment posting.

## **11.4 N+1 capacity**

For \\(N\\) interchangeable capacity units, each providing capacity \\(C\\), with target maximum utilization \\(u\\):

\\[ D\leq(N-1)Cu \\]

For four nodes, each capable of 1,000 read operations/s, at 70% target utilization:

\\[ D\leq3\times1000\times0.7=2100 \\]

This model applies to a horizontally distributable workload. A single-writer database must independently ensure that every eligible primary can handle the required write workload.

## **11.5 Resilience engineering optimization matrix**

| Observed experiment failure         | Engineering improvement            |
| ----------------------------------- | ---------------------------------- |
| Excessive failover detection time   | Tune validated failure detection   |
| Slow reconnect                      | Improve endpoint and pool behavior |
| Retry storm                         | Retry budgets and backoff          |
| Backlog never drains                | Additional recovery headroom       |
| Replica cannot catch up             | Transport/apply optimization       |
| Administrative access unavailable   | Dedicated management path          |
| Fault cleanup uncertain             | Independent watchdog               |
| Unknown transaction outcomes        | Durable operation resolution       |
| Duplicate external effects          | Outbox and consumer idempotency    |
| Financial reconciliation incomplete | Independent evidence journal       |

## **11.6 Python fault injection pattern**

A useful application-level fault injector can be deterministic:

```python
class InjectedFailure(RuntimeError):
    pass


class FaultInjector:
    def __init__(self, fail_at):
        self.fail_at = set(fail_at)

    def checkpoint(self, name):
        if name in self.fail_at:
            raise InjectedFailure(name)
```

Example:

```python
def process_payment(repository, payment, faults):
    faults.checkpoint("before_begin")

    with repository.transaction() as tx:
        tx.insert_payment(payment)
        faults.checkpoint("after_payment_insert")

        tx.insert_ledger_entries(payment)
        faults.checkpoint("after_ledger_insert")

    faults.checkpoint("after_commit")
```

A failure at `after_commit` represents a different outcome from a failure before the transaction commits.

This example is an architectural illustration, not part of the executed BankDBRE package. Its correctness depends on the repository's actual transaction context-manager semantics.

# **12 — Enterprise banking chaos engineering**

## **12.1 Banking invariants**

A payment system must preserve safety properties even when availability is degraded.

| Invariant               | Requirement                                         |
| ----------------------- | --------------------------------------------------- |
| Atomic posting          | No partial committed financial transaction          |
| Double-entry balance    | Debits and credits balance per currency             |
| Idempotency             | Same operation cannot duplicate financial effects   |
| Payload identity        | Reused operation ID must match original payload     |
| Acknowledged durability | Required committed operations survive               |
| Single writer           | No conflicting authoritative histories              |
| Settlement consistency  | External effects reconcile with internal records    |
| Audit completeness      | Recovery and operational decisions remain traceable |

These invariants are not interchangeable with latency or availability SLOs.

## **12.2 Unknown commit outcome experiment**

Expected business behavior:

1. The client receives an unknown or pending outcome.
2. The retry uses the original operation identifier.
3. The application resolves the authoritative transaction state.
4. A previously committed payment is not posted again.
5. A conflicting payload using the same operation identifier is rejected.
6. Ledger and settlement effects remain consistent.

## **12.3 Financial reconciliation model**

Define:

- \\(A\\): independently acknowledged payment IDs.
- \\(R\\): recovered payment IDs.
- \\(S\\): externally settled payment IDs.

Missing acknowledged payments:

\\[ M=A\setminus R \\]

Uncertain recovered payments:

\\[ U=R\setminus A \\]

Externally settled but missing payments:

\\[ E=S\setminus R \\]

Matching identifiers alone does not prove matching financial effects.

Payload fingerprints, account assignments, currency, amounts, ledger entries and external settlement references must also be checked.

## **12.4 Case study — Peak settlement failure**

Consider an illustrative end-of-day settlement workload.

| Parameter                     | Value     |
| ----------------------------- | --------- |
| Normal payment traffic        | 2,000 TPS |
| Additional settlement traffic | 1,000 TPS |
| Total demand                  | 3,000 TPS |
| Normal processing capacity    | 4,000 TPS |
| Degraded capacity             | 1,500 TPS |
| Fault duration                | 60 s      |

Backlog:

\\[ (3000-1500)\times60=90,000 \\]

With normal capacity restored:

\\[ T\_{\text{drain}}= \frac{90,000}{4000-3000} =90s \\]

If settlement traffic is allowed to increase to 4,000 TPS during recovery, there is no remaining capacity to drain the backlog.

The experiment should validate reserved recovery capacity, workload admission, settlement deadlines and financial reconciliation.

## **12.5 Case study — Regional partition**

A banking platform uses synchronous local HA and asynchronous regional DR.

Experiment hypothesis:

- Local primary remains authoritative while quorum and fencing conditions hold.
- Isolated DR infrastructure does not become independently writable.
- Regional promotion requires explicit authorization.
- Recovery history and data-loss exposure are assessed.
- External settlement is reconciled before unrestricted processing resumes.

A successful regional promotion that creates two independent financial histories is a failed experiment.

## **12.6 Case study — Backup poisoning and incomplete recovery**

Use a disposable backup artifact from the existing BankDBRE backup module.

Introduce a checksum mismatch or incomplete manifest.

Expected behavior:

```plaintext
Restore requested
    → Manifest validation
    → Artifact verification
    → Corruption detected
    → Restore rejected
    → Destination not published
    → Recovery incident recorded
```

The inherited backup tests already exercise selected corruption and incomplete-artifact conditions. The v0.10 regression suite reran those tests, but it does not introduce a new integrated backup-chaos orchestrator.

## **12.7 Banking experiment priority matrix**

| Experiment            | Availability risk | Correctness risk | Priority |
| --------------------- | ----------------- | ---------------- | -------- |
| Unknown commit        | High              | Critical         | P0       |
| Network partition     | High              | Critical         | P0       |
| Primary crash         | Critical          | High             | P0       |
| Restore corruption    | High              | Critical         | P0       |
| Regional failover     | Critical          | Critical         | P0       |
| Retry storm           | Critical          | High             | P1       |
| Replication apply lag | High              | High             | P1       |
| Log exhaustion        | Critical          | Medium           | P1       |
| CPU pressure          | High              | Medium           | P1       |
| Memory pressure       | High              | Medium           | P1       |
| Reporting isolation   | Medium            | Low              | P2       |

The priorities are illustrative design decisions for the BankDBRE capstone.

# **13 — Controlled practical laboratories**

## **13.1 Common laboratory architecture**

```plaintext
Synthetic workload generator
          |
          v
Application / database driver
          |
          v
Controlled fault proxy
          |
          v
Disposable database cluster
          |
          +---- Independent acknowledgement journal
          |
          +---- Metrics, logs and traces
          |
          +---- Financial reconciliation validator
```

The acknowledgement journal should be outside the failure domain of the database under test.

## **13.2 Common SQL fixture**

The following portable schema is a simplified laboratory fixture.

```sql
CREATE TABLE chaos_payments (
    payment_id BIGINT PRIMARY KEY,
    operation_id VARCHAR(64) NOT NULL UNIQUE,
    payload_hash CHAR(64) NOT NULL,
    currency_code CHAR(3) NOT NULL,
    amount_units BIGINT NOT NULL,
    CHECK (amount_units > 0)
);

CREATE TABLE chaos_ledger_entries (
    entry_id BIGINT PRIMARY KEY,
    payment_id BIGINT NOT NULL,
    account_id BIGINT NOT NULL,
    currency_code CHAR(3) NOT NULL,
    amount_units BIGINT NOT NULL,
    FOREIGN KEY (payment_id)
        REFERENCES chaos_payments(payment_id)
);
```

Example payment:

```sql
INSERT INTO chaos_payments VALUES (
    1001,
    'CHAOS-PAY-1001',
    'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa',
    'SGD',
    10000
);

INSERT INTO chaos_ledger_entries VALUES
    (2001, 1001, 101, 'SGD', -10000),
    (2002, 1001, 202, 'SGD',  10000);
```

The payload hash is a placeholder, not an actual hash calculated from a canonical payment payload.

In the real workload generator, insert the payment and ledger effects within one transaction.

## **13.3 Financial invariant query**

```sql
SELECT
    p.payment_id,
    p.currency_code,
    COUNT(e.entry_id) AS entry_count,
    SUM(
        CAST(e.amount_units AS DECIMAL(38, 0))
    ) AS net_amount
FROM chaos_payments AS p
LEFT JOIN chaos_ledger_entries AS e
    ON e.payment_id = p.payment_id
GROUP BY
    p.payment_id,
    p.currency_code,
    p.amount_units
HAVING
    COUNT(e.entry_id) <> 2
    OR COALESCE(
        SUM(
            CAST(e.amount_units AS DECIMAL(38, 0))
        ), 0
    ) <> 0
    OR SUM(
        CASE
            WHEN e.currency_code = p.currency_code
            THEN 1 ELSE 0
        END
    ) <> 2
    OR SUM(
        CASE
            WHEN e.amount_units = p.amount_units
            THEN 1 ELSE 0
        END
    ) <> 1
    OR SUM(
        CASE
            WHEN e.amount_units = -p.amount_units
            THEN 1 ELSE 0
        END
    ) <> 1;
```

Expected result for the simple fixture: no rows.

This validates a restricted two-entry payment model. It does not validate account balances, expected account identities, entirely missing payments or external settlement completeness.

## **13.4 Lab 01 — Deterministic simulator**

Download and extract the actual package.

```bash
unzip bankdbre_v10.zip -d bankdbre_v10

cd bankdbre_v10

python -m unittest -v
```

Run only the new chaos tests:

```bash
python -m unittest -v test_chaos
```

Inspect the actual included execution report:

```bash
cat test-results.txt
```

## **13.5 Lab 02 — Recovery headroom**

Run the simulator with different normal capacities.

```python
from chaos import Experiment, run

for capacity in (110, 125, 150, 200):
    experiment = Experiment(
        name=f"capacity-{capacity}",
        fault="outage",
        duration=3,
        normal_capacity=capacity
    )

    result = run(
        experiment,
        approved_by="reviewer",
        operator="operator",
        acknowledged={"P1": "hash"},
        recovered={"P1": "hash"}
    )

    print(
        capacity,
        result["status"],
        result["recovery_seconds"]
    )
```

Expected results derived from the model:

| Normal capacity | Spare capacity | Recovery time |
| --------------- | -------------- | ------------- |
| 110/s           | 10/s           | 30 s          |
| 125/s           | 25/s           | 12 s          |
| 150/s           | 50/s           | 6 s           |
| 200/s           | 100/s          | 3 s           |

These values are calculated expectations, not separately timed database measurements.

## **13.6 Lab 03 — Controlled TCP latency**

Use the Toxiproxy setup in Section 05.

Procedure:

1. Warm the database and workload.
2. Record a baseline observation window.
3. Inject bounded downstream latency.
4. Record throughput, latency and errors.
5. Remove the toxic.
6. Verify cleanup.
7. Measure sustained recovery.
8. Reconcile transaction evidence.

## **13.7 Lab 04 — Abrupt database crash**

Use a disposable database container with persistent test storage.

Run a synthetic transaction workload with an independent acknowledgement journal.

Terminate the database process abruptly, restart it and compare acknowledged transaction IDs against recovered records.

Do not infer that every unacknowledged transaction was rolled back.

## **13.8 Lab 05 — PostgreSQL apply interruption**

On a dedicated physical standby:

```sql
SELECT pg_wal_replay_pause();
```

Generate a bounded write workload on the test primary.

Observe receive and replay positions, then resume replay:

```sql
SELECT pg_wal_replay_resume();
```

Measure backlog and catch-up duration.

Compare the observed result with the mathematical catch-up model from Section 02.

## **13.9 Lab 06 — MySQL apply interruption**

On an isolated asynchronous replica:

```sql
STOP REPLICA SQL_THREAD;
```

Generate bounded source transactions and inspect receiver/applier progress.

Resume:

```sql
START REPLICA SQL_THREAD;
```

Measure recovery and verify GTID/history consistency.

## **13.10 Lab 07 — SQL Server HA failover**

Use a dedicated Availability Group laboratory.

Capture:

- Current primary identity.
- Replica synchronization state.
- Log send and redo queues.
- Independent acknowledged operations.
- Application connection behavior.

Perform an approved planned failover first. Only after validating that path should an abrupt primary-failure experiment be considered in the isolated topology.

## **13.11 Complete laboratory roadmap**

| Lab | Experiment              | Primary evidence                |
| --- | ----------------------- | ------------------------------- |
| 01  | Deterministic simulator | Regression test report          |
| 02  | Recovery headroom       | Queue drain time                |
| 03  | TCP latency             | Latency and throughput          |
| 04  | Process crash           | Durable transaction recovery    |
| 05  | PostgreSQL apply pause  | WAL positions                   |
| 06  | MySQL apply pause       | GTID and applier state          |
| 07  | SQL Server failover     | AG state and RTO                |
| 08  | Packet loss             | Retransmission and latency      |
| 09  | Connection reset        | Unknown commit resolution       |
| 10  | Network partition       | Quorum and fencing              |
| 11  | CPU pressure            | Scheduling and throughput       |
| 12  | Memory pressure         | Spills and resource behavior    |
| 13  | Storage latency         | Commit and I/O latency          |
| 14  | Log/WAL capacity        | Retention and alerts            |
| 15  | Undo retention          | Purge recovery                  |
| 16  | Backup corruption       | Artifact rejection              |
| 17  | Interrupted restore     | Safe publication                |
| 18  | Retry storm             | Attempt amplification           |
| 19  | Controller failure      | Independent cleanup             |
| 20  | Full banking game day   | Recovery and financial evidence |

## **13.12 Actual laboratory execution status**

| Activity                           | Status        |
| ---------------------------------- | ------------- |
| Extracted actual v0.9 package      | Completed     |
| Implemented v0.10 simulator        | Completed     |
| Inherited regression tests         | 84 passed     |
| New chaos tests                    | 12 passed     |
| Archive integrity verification     | Completed     |
| Live SQL Server experiments        | Not executed  |
| Live PostgreSQL experiments        | Not executed  |
| Live MySQL experiments             | Not executed  |
| Toxiproxy experiments              | Not executed  |
| Linux network fault experiments    | Not executed  |
| Chaos Mesh deployment              | Not executed  |
| Azure Chaos Studio experiments     | Not executed  |
| Real database RPO/RTO measurements | Not performed |

# **14 — Production readiness and game days**

## **14.1 Chaos engineering maturity model**

**Level 1 — Manual recovery testing**

Occasional restart and restore exercises

**Level 2 — Repeatable laboratory faults**

Versioned experiments and controlled datasets

**Level 3 — Automated resilience validation**

CI experiments and invariant tests

**Level 4 — Guarded production experiments**

Approval, blast radius and independent abort controls

**Level 5 — Continuous resilience engineering**

Risk-driven experiments and verified operational learning

These are conceptual maturity levels, not a measured assessment of BankDBRE.

## **14.2 Game day design**

A game day combines technical failure experiments with operational response exercises.

Participants may include DBRE, application engineering, infrastructure engineering, incident command, business operations, security and recovery approvers.

An illustrative schedule:

| Time  | Activity                                |
| ----- | --------------------------------------- |
| 09:00 | Scope and safety briefing               |
| 09:15 | Baseline validation                     |
| 09:30 | Controlled primary-failure experiment   |
| 10:00 | Recovery and reconciliation             |
| 10:30 | Controlled application retry experiment |
| 11:00 | Incident communication exercise         |
| 11:30 | Evidence review                         |
| 12:00 | Corrective action assignment            |

A game day is not successful merely because the participants complete the planned schedule. Its value comes from the reliability evidence and weaknesses discovered.

## **14.3 Experiment governance**

| Role                 | Responsibility                     |
| -------------------- | ---------------------------------- |
| Experiment owner     | Hypothesis and design              |
| Independent approver | Risk and scope authorization       |
| Experiment operator  | Controlled execution               |
| Safety officer       | Abort authority                    |
| DBRE lead            | Database diagnosis                 |
| Application lead     | Client and workload validation     |
| Business owner       | Financial correctness requirements |
| Incident commander   | Unexpected impact coordination     |
| Evidence owner       | Results and audit preservation     |

The safety officer should have authority to abort an experiment without waiting for the experiment owner.

## **14.4 Production readiness checklist**

### **Chaos experiment readiness**

0/24

**Governance**

Experiment owner and independent approver assigned

Target environment and resource identities verified

Business impact and error-budget cost assessed

No conflicting maintenance or experiment activity

**Safety**

Maximum fault duration enforced

Blast radius explicitly bounded

Independent emergency stop available

Controller failure cleanup tested

Telemetry loss triggers safe abort

**Recovery**

Validated backup and recovery path available

Failover and fencing controls verified

Recovery capacity available

Fault removal readback implemented

Recovery deadlines defined

**Financial correctness**

Synthetic or explicitly authorized workload

Independent acknowledgement evidence retained

Idempotency and payload checks implemented

Ledger and account invariants verified

External settlement reconciliation available

**Evidence and learning**

Baseline and experiment configuration recorded

Actual fault intensity and duration measured

RPO and RTO evidence retained

Failed and inconclusive experiments tracked

Corrective actions independently verified

&#x20;Copy readiness checklistChecklist completion supports review but does not replace formal experiment authorization.

## **14.5 Experiment report template**

| Section            | Required content                          |
| ------------------ | ----------------------------------------- |
| Executive summary  | Hypothesis and outcome                    |
| Scope              | Environment, targets and exclusions       |
| Preconditions      | Approval, baseline and recovery readiness |
| Fault              | Intended and actual behavior              |
| Timeline           | Injection, detection, abort and recovery  |
| Performance        | Throughput, latency and resource pressure |
| Correctness        | Transaction and settlement reconciliation |
| Recovery           | RPO, RTO and cleanup verification         |
| Deviations         | Unexpected behavior                       |
| Conclusions        | Pass, fail, aborted or inconclusive       |
| Corrective actions | Owners and verification criteria          |

## **14.6 Corrective action examples**

| Finding                                 | Corrective action                | Verification                    |
| --------------------------------------- | -------------------------------- | ------------------------------- |
| Connection pool recovery takes too long | Improve reconnect strategy       | Repeat primary failure          |
| Retry storm overloads new primary       | Add bounded retry budget         | Repeat connection failure       |
| Replica lag alert is misleading         | Separate transport/apply metrics | Repeat replay interruption      |
| Experiment cleanup is uncertain         | Add independent watchdog         | Terminate orchestrator          |
| Payment outcome cannot be resolved      | Add durable operation lookup     | Repeat response-loss experiment |
| Backup accepted incomplete artifact     | Enforce completion manifest      | Repeat interrupted backup       |
| Recovery capacity insufficient          | Increase reserved headroom       | Repeat peak-load failover       |

# **15 — Engineering decision matrices and ADR**

## **15.1 Fault injection tool selection**

| Requirement                          | Preferred mechanism            |
| ------------------------------------ | ------------------------------ |
| Deterministic policy validation      | Python simulator               |
| Exact application failure boundary   | Application injection points   |
| Precise engine execution boundary    | Instrumented engine test build |
| Client connection latency            | Toxiproxy                      |
| Packet-level network behavior        | Linux `netem`                  |
| Disposable process crash             | Docker                         |
| Kubernetes pod/network fault         | Chaos Mesh                     |
| Supported Azure infrastructure fault | Azure Chaos Studio             |
| Organizational incident readiness    | Game day                       |

Use the lowest-risk mechanism capable of testing the intended hypothesis.

## **15.2 Experiment environment selection**

| Experiment            | Local           | Staging                  | Production                                     |
| --------------------- | --------------- | ------------------------ | ---------------------------------------------- |
| Policy state machine  | Preferred       | Optional                 | Unnecessary                                    |
| Transaction invariant | Preferred       | Required for integration | Observe or explicitly authorize                |
| Process crash         | Suitable        | Suitable                 | Restricted                                     |
| Network latency       | Suitable        | Suitable                 | Guarded                                        |
| Partition             | Suitable        | Preferred                | Exceptional authorization                      |
| Disk exhaustion       | Disposable only | Dedicated volume only    | Generally avoid                                |
| Data corruption       | Disposable only | Isolated restore only    | Never deliberately corrupt live financial data |
| Regional DR           | Simulation      | Required where feasible  | Approved exercise                              |
| Incident game day     | Suitable        | Suitable                 | Controlled operational exercise                |

## **15.3 Experiment acceptance matrix**

| Service recovered | Correctness verified | Cleanup verified | Outcome                      |
| ----------------- | -------------------- | ---------------- | ---------------------------- |
| Yes               | Yes                  | Yes              | Eligible to pass             |
| Yes               | No                   | Yes              | Fail or unresolved incident  |
| No                | Yes                  | Yes              | Fail recovery objective      |
| Yes               | Unknown              | Yes              | Inconclusive                 |
| Yes               | Yes                  | Unknown          | Unsafe unresolved experiment |
| No                | No                   | No               | Critical escalation          |

A planned abort remains an aborted experiment even when subsequent recovery succeeds.

## **15.4 ADR-DBRE-010 — Guarded database chaos engineering**

| Attribute                | Value                            |
| ------------------------ | -------------------------------- |
| ADR ID                   | ADR-DBRE-010                     |
| Phase                    | Database Reliability Engineering |
| Lesson                   | 42                               |
| Status                   | Proposed                         |
| Implementation milestone | BankDBRE v0.10                   |

### **Context**

The enterprise banking platform depends on high availability, disaster recovery, backup and restore, replication, application resilience and incident response mechanisms.

Documentation and configuration alone cannot establish that these mechanisms operate correctly under realistic failures.

Uncontrolled fault injection can create unacceptable operational and financial risks.

### **Decision**

Adopt hypothesis-driven chaos engineering with progressive experiment scope, bounded fault injection, independent safety controls, business-level observability and financial correctness validation.

### **Architectural decisions**

| ID  | Decision                                                    |
| --- | ----------------------------------------------------------- |
| D01 | Define steady state using business SLIs                     |
| D02 | Treat financial invariants as independent safety properties |
| D03 | Require versioned experiment specifications                 |
| D04 | Begin with deterministic and isolated experiments           |
| D05 | Verify target identity and environment                      |
| D06 | Require independent approval for disruptive experiments     |
| D07 | Bound fault duration and blast radius                       |
| D08 | Use independent abort and cleanup mechanisms                |
| D09 | Integrate unexpected impact with incident response          |
| D10 | Measure recovery through sustained business validation      |
| D11 | Verify acknowledged transaction preservation                |
| D12 | Resolve unknown transaction outcomes                        |
| D13 | Reconcile external financial effects                        |
| D14 | Preserve reproducible experiment evidence                   |
| D15 | Track corrective actions and repeat experiments             |

### **Alternatives considered**

| Alternative                         | Advantages                    | Disadvantages                              |
| ----------------------------------- | ----------------------------- | ------------------------------------------ |
| No fault injection                  | Minimal deliberate disruption | Untested resilience assumptions            |
| Manual ad hoc testing               | Simple initial adoption       | Inconsistent evidence                      |
| Random infrastructure disruption    | Broad exploratory behavior    | Difficult risk control and reproducibility |
| Deterministic simulation only       | Fast and safe                 | Limited real-world fidelity                |
| Guarded multi-layer experimentation | Stronger resilience evidence  | Requires substantial safety infrastructure |

### **Consequences**

The architecture improves confidence in recovery mechanisms, identifies hidden dependencies and exposes resilience weaknesses before real incidents occur.

It also requires investment in representative workloads, safe fault adapters, independent monitoring, recovery validation, approval workflows and evidence management.

### **Acceptance criteria**

Before production adoption, the platform must demonstrate:

- Authenticated authorization.
- Durable experiment state.
- Independently enforced fault expiration.
- Verified target identity.
- Reliable cleanup under controller failure.
- Real database and infrastructure adapters.
- Measured SLI, RPO and RTO evidence.
- Independent financial reconciliation.
- Tested incident escalation.

BankDBRE v0.10 implements a subset of these policy concepts in a deterministic simulator. It is not yet a production-ready experiment platform.

# **16 — References, conclusions and next lesson**

## **16.1 Official references**

The following official documentation and project repositories are reference destinations for deeper investigation. Their current contents, supported fault catalogs and version-specific commands were not live-verified during this lesson.

### **Chaos engineering and SRE**

| Reference                                                                                            | Subject                            |
| ---------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [Principles of Chaos Engineering](https://principlesofchaos.org/?utm_source=chatgpt.com)             | Foundational experiment principles |
| [Google SRE Book](https://sre.google/sre-book/table-of-contents/?utm_source=chatgpt.com)             | Reliability engineering            |
| [Google SRE Workbook](https://sre.google/workbook/table-of-contents/?utm_source=chatgpt.com)         | Practical reliability validation   |
| [AWS Fault Injection Service documentation](https://docs.aws.amazon.com/fis/?utm_source=chatgpt.com) | Cloud fault injection architecture |

### **Fault injection tools**

| Reference                                                                                          | Subject                           |
| -------------------------------------------------------------------------------------------------- | --------------------------------- |
| [Toxiproxy](https://github.com/Shopify/toxiproxy?utm_source=chatgpt.com)                           | TCP fault injection               |
| [Linux netem manual](https://man7.org/linux/man-pages/man8/tc-netem.8.html?utm_source=chatgpt.com) | Network emulation                 |
| [Docker documentation](https://docs.docker.com/?utm_source=chatgpt.com)                            | Container lifecycle and resources |
| [Chaos Mesh documentation](https://chaos-mesh.org/docs/?utm_source=chatgpt.com)                    | Kubernetes chaos engineering      |
| [Azure Chaos Studio](https://learn.microsoft.com/en-us/azure/chaos-studio/?utm_source=chatgpt.com) | Azure experiment orchestration    |

### **SQL Server**

| Reference                                                                                                                                                                                      | Subject                            |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [SQL Server documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                                                                                      | Database architecture and recovery |
| [Always On Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server?utm_source=chatgpt.com) | High availability                  |
| [Accelerated Database Recovery](https://learn.microsoft.com/en-us/sql/relational-databases/accelerated-database-recovery-concepts?utm_source=chatgpt.com)                                      | Recovery architecture              |

### **PostgreSQL**

| Reference                                                                                                                  | Subject                 |
| -------------------------------------------------------------------------------------------------------------------------- | ----------------------- |
| [PostgreSQL WAL](https://www.postgresql.org/docs/current/wal.html?utm_source=chatgpt.com)                                  | Durability and recovery |
| [Warm standby and streaming replication](https://www.postgresql.org/docs/current/warm-standby.html?utm_source=chatgpt.com) | Replication             |
| [Administrative functions](https://www.postgresql.org/docs/current/functions-admin.html?utm_source=chatgpt.com)            | Replay and control      |
| [PostgreSQL source repository](https://github.com/postgres/postgres?utm_source=chatgpt.com)                                | Internal mechanisms     |

### **MySQL**

| Reference                                                                                              | Subject              |
| ------------------------------------------------------------------------------------------------------ | -------------------- |
| [MySQL 8.4 reference manual](https://dev.mysql.com/doc/refman/8.4/en/?utm_source=chatgpt.com)          | Engine documentation |
| [InnoDB recovery](https://dev.mysql.com/doc/refman/8.4/en/innodb-recovery.html?utm_source=chatgpt.com) | Crash recovery       |
| [MySQL replication](https://dev.mysql.com/doc/refman/8.4/en/replication.html?utm_source=chatgpt.com)   | Transport and apply  |
| [MySQL source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                | Engine internals     |

## **16.2 Essential engineering principles**

The central conclusions from Lesson 42 are:

1. Chaos engineering validates hypotheses; it is not random infrastructure disruption.
2. Business SLIs are more meaningful than infrastructure health alone.
3. Financial correctness must remain an independent safety requirement.
4. Crash, restart, network partition and storage failure are different failure models.
5. Removing a fault does not necessarily restore steady state.
6. Recovery capacity determines whether accumulated backlog can drain.
7. A successful failover does not prove acknowledged transaction preservation.
8. Unknown commit outcomes require authoritative resolution.
9. Fault injection controllers must themselves be resilient to failure.
10. Missing telemetry must not be interpreted as successful recovery.
11. Aborted and inconclusive experiments must remain visible.
12. Passing simulations does not establish production reliability.
13. Repeated experiments require representative workloads and statistical caution.
14. Corrective actions should be validated by repeating the relevant experiment.

## **16.3 Phase 03 progress**

Database Reliability Engineering

# **83.3%**

10 of 12 lessons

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

43 — Zero-Downtime Database Migration

Next

44 — Enterprise DBRE Capstone

## **16.4 Overall master curriculum progress**

Covered

# **42**

Remaining

# **62**

Progress

# **40.4%**

01

Database Performance Engineering

20/20

02

Advanced Database Internals

12/12

03

Database Reliability Engineering

10/12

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

Progress represents curriculum coverage, not independently assessed mastery.

## **16.5 Lesson deliverables**

| Deliverable                     | Result          |
| ------------------------------- | --------------- |
| Technical learning standard     | 16 sections     |
| Mathematical resilience models  | Included        |
| Cross-engine fault injection    | Included        |
| Fault injection architecture    | Included        |
| Experiment runbooks             | 20 scenarios    |
| Practical laboratory designs    | 20 laboratories |
| Banking correctness scenarios   | Included        |
| Architecture decision record    | ADR-DBRE-010    |
| BankDBRE v0.10 implementation   | Created         |
| Actual regression tests         | 96 passed       |
| Live database chaos experiments | Not executed    |

**Implementation artifact:** Download BankDBRE v0.10 — source code and test results.

I chose a standard-library Python deterministic simulator consistent with the previous capstone implementations. The actual v0.9 package was available and used. The new implementation does not inject real faults, perform real database failovers or independently measure financial correctness. All performance scenarios and dashboard values are illustrative; the 96 passing tests and their 0.104-second execution duration are actual results.

# **Next lesson — Lesson 43: Zero-Downtime Database Migration**

Lesson 43 will combine database reliability, schema evolution, replication, observability, guarded incident response and chaos engineering into safe database change management.

The next implementation milestone is **BankDBRE v0.10 → v0.11**, followed by the integrated Phase 03 capstone in Lesson 44.

**Reusable prompt for the next lesson:**

Start Lesson 43 — Zero-Downtime Database Migration. Continue Phase 03 Database Reliability Engineering with SQL Server, PostgreSQL and MySQL InnoDB database migration principles, zero-downtime versus near-zero-downtime migration, schema evolution, backward and forward compatibility, expand-contract pattern, parallel change, online DDL, metadata locks, schema modification locks, transactional DDL, online and resumable index operations, PostgreSQL CREATE INDEX CONCURRENTLY, NOT VALID constraints, constraint validation, MySQL INSTANT and INPLACE DDL, gh-ost, pt-online-schema-change, shadow tables, dual writes, change data capture, logical replication, initial snapshots, incremental synchronization, high-water marks, backfill engineering, chunking, throttling, idempotent migration, migration checkpoints, replication lag, data transformation, data type changes, column renaming, table decomposition, partition migration, database engine upgrades, cross-engine migration, Azure Database Migration Service, Azure SQL migration, PostgreSQL and MySQL cloud migration, blue-green database deployment, canary migration, traffic switching, cutover orchestration, write fencing, rollback versus roll-forward, irreversible changes, migration state machines, guarded automation, approval workflows, migration observability, capacity planning, fault injection, financial transaction correctness, payment reconciliation, data completeness verification, checksums, financial invariants, enterprise banking scenarios, source-code investigation, controlled laboratories, production runbooks, architecture decision records and BankDBRE v0.10 to v0.11 implementation based on the actual previous package. Follow our established 16-section learning standard. Distinguish actual measurements from illustrative examples and execute available implementation tests. No knowledge assessment.
