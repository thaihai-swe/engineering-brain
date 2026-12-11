# Distributed Systems Engineering Handbook — Guide 15: Distributed Scheduling & Job Processing

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis. **Audience:** backend engineers and architects. **Prerequisites:** Distributed Systems Guides 04–07, 10–14 and Backend Guide 15. All examples use synthetic banking data; no actual payment rail is contacted. Code is instructional and requires integration verification before deployment.

**Scope and provenance:** This guide extends the earlier [Backend Guide 15](backend-background-jobs-scheduling-decision-guide.md) financial worker laboratory. The original local transfer, receipt, outbox and inbox mechanism is retained deliberately so that the distributed scheduling experiments use a familiar correctness baseline. New material covers fleet-wide scheduling, immutable manifests, partitioned batch claims, clock policy, dependency orchestration, deployment schedulers and regional recovery. The core models a synthetic SGD internal clearing transfer, not an external settlement rail or complete general ledger. Read the entire laboratory before assembling it; later labs add schema and standalone exercises. Proposed design, not a certified production implementation.

## 01. Core principles and mental models

A scheduler determines when work becomes eligible; a queue holds work; a worker executes it; a durable state machine records what happened. A schedule firing is not proof of completion. A job is an obligation with an identity, not a thread or Task. Distinguish scheduled occurrence (logical time), enqueue time, eligibility time, claim time, start time, completion time and business effective date. Every timestamp is useful for a different SLO.

- **Fire-and-forget:** caller does not wait for execution. For a financial obligation, acknowledge only after durable acceptance; never detach `Task.Run` from an HTTP request and promise completion.
- **Delayed job:** eligible at a specified instant, not guaranteed to start at that instant. **Recurring job:** rule generates occurrences, each with its own stable identity. **Batch:** finite set of items with explicit boundaries and reconciliation. **Workflow:** durable dependencies and business transitions, possibly spanning days.
- **At-least-once attempts:** worker crash after commit but before acknowledgement can cause a replay. Exactly-once business effects require atomic deduplication at the resource; a scheduler or broker cannot guarantee exactly-once effects at arbitrary external systems.
- **Idempotency:** same identity and equivalent payload produce the same intended effect; a changed payload with the same identity is a conflict. **Fencing:** a resource rejects outdated ownership tokens, even if a paused worker resumes.
- **Durability:** persisted schedule, persisted occurrence, persisted work and persisted effect are distinct guarantees. Redis persistence or broker durability alone does not establish financial accounting correctness.

```mermaid
flowchart LR
  S[Schedule rule] --> O[Durable occurrence]
  A[API request] --> O
  O --> Q[Eligible job]
  Q --> W[Claim and execute]
  W --> T[Atomic effect and receipt]
  T --> R[Reconcile]
  W -->|Transient| Q
  W -->|Permanent or exhausted| D[Quarantine]
```

Example: a daily settlement run for tenant 1 and business date 2026-12-07 has identity `settlement:1:2026-12-07:v1`. The run may execute at 01:00 UTC the next day, retry five times and finish late, but it still corresponds to one business date. A corrected run needs a governed correction identity, not deletion of the original receipt.

### 1.1 Distributed scheduling contracts

Separate **occurrence generation** from **execution attempts**. A highly available scheduler may issue two notifications for one occurrence, or none during an outage. The calendar plus the durable occurrence registry must detect either case. Define a logical key `(tenant, schedule, business date, occurrence ordinal)`; definition versions record how that key was calculated, not an excuse to rerun an already accepted instruction. A correction has a new approved identity and a relationship to its predecessor. A retry preserves the original payload and business key. A schedule update must define whether future, already materialized, or in-flight occurrences change; never reinterpret immutable accepted input under a new rule.

Distinguish **scheduled time SLO** (due to accepted), **start SLO** (due to claim), **completion SLO** (due to durable business effect), and **close SLO** (all expected instructions reconciled). A nightly process that starts punctually but closes with missing settlement instructions is a failure. Track accepted obligations independently of broker delivery and scheduler history. Acknowledgements are not the ledger.

| Invariant | Enforcement boundary | Counterexample |
|---|---|---|
| One accepted logical occurrence | Unique durable occurrence key | Two leaders fire the same cron tick |
| One effect per instruction | Receipt and financial mutation in one transaction | Crash after debit before ACK |
| No unauthorized debit | Conditional authoritative mutation | Cached balance approves two jobs |
| No obsolete owner mutation | Fence validated under resource lock | Paused worker resumes after reclaim |
| No missing batch member | Frozen manifest and exact receipt comparison | MAX checkpoint hides a hole |
| No unsafe release of funds | Verified provider finality | Timeout mistaken for rejection |

## 02. Architecture and internal mechanisms

### 2.1 Hosted services and runtime ownership

`IHostedService` exposes StartAsync and StopAsync; use it for explicit lifecycle hooks. `BackgroundService` supplies ExecuteAsync for long-running work. In .NET 10 the entire ExecuteAsync runs as a background task, unlike earlier behavior where the synchronous prefix ran during startup. Required startup gating belongs in StartAsync or IHostedLifecycleService; readiness must reflect actual prerequisites. Worker Service is a Generic Host project template, not a durable queue. Hosted services are singleton registrations; create a fresh async DI scope for each bounded job. Never hold a request DbContext, HttpContext, or user token indefinitely. Persist actor/tenant and authorize durable work according to a defined policy.

`PeriodicTimer` provides one asynchronous consumer; ticks can coalesce while processing. It is suitable for polling, not a reliable ledger of elapsed occurrences. `Task.Delay` after work is fixed delay; fixed-rate schedules calculate the next intended instant independently. `System.Threading.Timer` callbacks may overlap. Host shutdown is cooperative, not guaranteed after process kill. Set shutdown budget and stop admission, await bounded work, then allow unfinished leases to expire. Cancellation is not evidence of rollback. Unexpected background exceptions should normally stop the host rather than silently disable a critical worker; supervise and alert.

```mermaid
stateDiagram-v2
  [*] --> Ready
  Ready --> Running: atomic claim
  Running --> Succeeded: effect and receipt commit
  Running --> Ready: retry scheduled or lease expired
  Running --> Dead: permanent failure or budget exhausted
  Ready --> Cancelled: authorized cancel
  Dead --> Ready: audited redrive if eligible
  Succeeded --> [*]
  Cancelled --> [*]
```

### 2.2 Scheduling semantics and calendars

Cron is a calendar expression, not a duration. Dialects differ; validate with the actual engine. Standard five-field cron is minute, hour, day-of-month, month, day-of-week; Quartz includes seconds and optional year, supports `?`, `L`, `W`, `#` with engine-specific restrictions. Hangfire recurring schedules are checked at minute resolution; no second-level guarantee. Quartz trigger precision is not an execution deadline. Examples:

| Intent | Five-field cron | Quartz cron |
|---|---|---|
| Every 15 minutes | `*/15 * * * *` | `0 0/15 * * * ?` |
| Daily 02:30 | `30 2 * * *` | `0 30 2 * * ?` |
| Weekdays 18:00 | `0 18 * * 1-5` | `0 0 18 ? * MON-FRI` |
| Last day of month at 22:00 | Engine-specific | `0 0 22 L * ?` |

Use UTC instants for storage and durations; store business zone ID, local date/time, calendar version and policy separately. Singapore has no DST today; other market zones do. For New York on 2026-03-08 local 02:30 does not exist; 2026-11-01 local 01:30 maps to two instants. Decide skip, shift, run once with earlier/later offset or run twice. Test both. Business dates use market holidays, cutoffs and calendar overrides, not simply weekdays. Define behavior for clock skew, zone database changes and manual schedule edits. Use TimeProvider for testable clocks; SQL UTC clock is authoritative for SQL leases, not a monotonic clock for elapsed measurements.

| Misfire policy | Meaning | Example |
|---|---|---|
| Skip | Do not replay missed occurrences | Cache refresh |
| Fire once now | Coalesce missed occurrences | Recompute current metrics |
| Catch up each | Persist and execute each missed logical occurrence | Daily settlement |
| Bounded catch-up | Catch up up to approved budget, alert remainder | Historical reporting |
| Manual review | No automatic late execution | Expired market instruction |

Overlap policy: allow independent jobs; serialize by tenant/business scope; skip an occurrence only if loss acceptable; queue every occurrence for obligations. Quartz misfire instructions operate on triggers, not business obligations; Hangfire recurring job behavior depends on version/storage. For financial jobs enumerate missing business dates from durable calendar and compare receipts, irrespective of engine misfire behavior.

### 2.3 Distributed workers, leases and fencing

Competing consumers atomically claim distinct jobs; a lease includes owner, expiry and increasing fence. Claim and effect validation use SQL time and transaction locking. Renew only if owner, fence and unexpired lease match; loss means stop and discard uncommitted work. A lease timeout does not kill the previous process. The resource must validate current ownership in the same transaction as every protected effect. A fence issued by Redis INCR can regress after failover/restore; use SQL-authoritative fencing or a consensus-backed epoch mechanism. A restored database also requires disaster recovery writer fencing; do not assume local counters survive restoration monotonically.

```mermaid
sequenceDiagram
  participant A as Worker A
  participant Q as SQL job store
  participant B as Worker B
  A->>Q: Claim, fence 41
  Note over A: Paused beyond expiry
  B->>Q: Reclaim, fence 42
  A->>Q: Commit with fence 41
  Q-->>A: Reject stale owner
  B->>Q: Commit with fence 42
  Q-->>B: Durable receipt
```

Keep claims small and committed quickly; do not hold database locks while making network calls. Use `UPDLOCK` and `READPAST` with compatible isolation and indexing; READPAST skips row locks, not page locks, and is not strict FIFO. Under RCSI use documented READCOMMITTEDLOCK combination. Priority is best-effort under contention. Use separate worker pools or weighted fairness to avoid starvation; partition by tenant or resource key when ordering matters. Broker delivery lock renewal is not business fencing.

### 2.4 Retries, poison jobs, dependencies

Classify permanent input failure, transient transport failure, concurrency conflict, unknown outcome, operator cancellation and business rejection separately. For retryable operations use capped exponential backoff with full jitter: delay uniformly sampled from [0, min(cap, base * 2^(attempt-1))]. Define maximum total attempts and maximum age; retry budgets across layers multiply if uncoordinated. Unknown external outcome requires status verification with original external idempotency key, not a new payment. Poison jobs retain identity, sanitized failure code, attempts, payload reference and timestamps; quarantine, alert, repair and audited redrive. Do not advance dependent jobs while prerequisites unresolved.

```mermaid
flowchart TD
  A[Freeze input manifest] --> B[Validate totals]
  B --> C[Post settlement chunks]
  C --> D[Reconcile per instruction]
  D --> E{All match?}
  E -->|Yes| F[Close business date]
  E -->|No| G[Exception review]
  G --> D
```

Workflow orchestration owns durable state, transitions, deadlines and compensations. Choreography distributes decisions via events; complexity moves into contracts and reconciliation. A scheduler continuation is a convenience, not a substitute for domain state. Checkpoint every committed batch chunk in the same transaction as its effects; use stable input manifest and item keys, not offset over a changing set. Compensation appends authorized reversals rather than rewriting accounting history.

### 2.5 Framework-specific behavior

Hangfire persists job invocation metadata (method and arguments), uses storage-backed queues, supports enqueue, delay, recurring jobs and continuations. Server processes compete for jobs. Automatic retries and concurrency filters are not an exactly-once guarantee. Keep serialized arguments small and versioned, preferably IDs. Restrict dashboard access and protect job storage; deserialization and invocation are privileged surfaces. Keep stable entry point methods during rolling deployment. SQL storage schema upgrades need change control.

Quartz.NET separates JobDetail, Trigger, Calendar and Scheduler. RAMJobStore loses schedule on restart; AdoJobStore persists triggers and supports clustering with shared database, distinct instance IDs and consistent scheduler name/configuration. DisallowConcurrentExecution applies to a JobKey, not all instances of a class or arbitrary business resource. Choose cron misfire explicitly; recovery may reexecute work. Use compatible schema scripts for installed version, synchronized clocks and no nonclustered scheduler against clustered tables.

SQL Server Agent executes database administrative jobs and T-SQL schedules on supported SQL Server editions and Azure SQL Managed Instance (limitations apply). Azure SQL Database does not provide conventional SQL Agent; evaluate Elastic Jobs or external orchestration. Agent job history is not an application idempotency store. Avoid using sysadmin or broad proxies; manage msdb jobs as code and coordinate AG failover so only intended writer executes.

### 2.6 Scheduling control plane and execution data plane

```mermaid
flowchart TD
  C[Versioned calendar and schedule registry] --> M[Occurrence materializer replicas]
  M --> U[(Unique occurrence and immutable manifest)]
  U --> Q[(Durable work queues)]
  Q --> A[Settlement pool A]
  Q --> B[Settlement pool B]
  Q --> R[Reporting pool]
  A --> F[SQL authority: fence and receipt]
  B --> F
  R --> V[Derived views]
  F --> O[Outbox and independent consumers]
  O --> X[Reconciliation and close gate]
  U --> X
```

A leader-based scheduler reduces duplicate enumeration, centralizes calendar decisions and can maintain a durable next-due cursor. It must persist its cursor in the same transaction as occurrence creation or use idempotent enumeration from a lookback window. Leader election via etcd, Quartz clustering or an authoritative SQL lease does not eliminate stale leader execution. The occurrence unique key remains the invariant. If the cursor advances before durable occurrence creation, a crash permanently loses the occurrence; if it advances afterward, replay must be harmless. Prefer a calendar reconciliation sweep independent of the cursor.

An active-active materializer is often simpler when the number of schedules is small: each replica evaluates a bounded calendar range, attempts unique insertion, and backs off on contention. Large fleets partition schedule ownership using fixed buckets plus a versioned directory; a handoff is stop old claim, drain or fence, activate new epoch, publish directory. Hot schedules may need isolated capacity; never split one financial instruction across two writers merely to increase throughput.

Competing consumers scale execution independently of scheduling. A queue broker can deliver wake-up signals or carry commands, but the job registry is the durable obligation. Polling SQL is simpler for the local financial core; broker notification reduces empty polls and is safe only if periodic recovery still discovers unsignalled jobs. Broker delivery locks and SQL resource leases are separate. A worker must not reserve hundreds of jobs whose leases expire while waiting behind its own concurrency limiter.

| Topology | Failure mode | Design response |
|---|---|---|
| Single scheduler, many workers | Scheduler unavailable | Durable calendar catch-up, supervised restart |
| Elected scheduler | Split leadership or lost lease | Fenced schedule writes and unique occurrence key |
| Active-active scheduler | Duplicate materialization | Exact payload comparison and bounded attempts |
| Sharded scheduler | Stale routing on reassignment | Epoch-aware directory and durable cursor |
| Broker competing consumers | Duplicate delivery, expired lock | SQL receipt, resource-side fence |
| Partition-affine worker | Hot partition or owner failure | Bounded batches, controlled reassignment |

### 2.7 Time, drift and calendar correctness

Use monotonic elapsed time (`TimeProvider.GetTimestamp`) for local durations, wall-clock UTC for persisted due instants, and explicit market time zone plus calendar version for business dates. NTP reduces skew but does not prevent clock jumps. A forward database clock jump may expire many leases; a backward jump may delay recovery. SQL row locking and fences protect local correctness even if timing is inaccurate, but availability suffers. Failover to a restored database can regress both counters and history: separate recovery epoch and verified old-writer fencing are mandatory. Do not compare monotonic timestamps across machines or process restarts.

Fixed-rate interval: intended instants `t0 + k * period`, with explicit missed-slot policy. Fixed delay: next due = completion + delay; processing duration accumulates drift relative to the original phase. A 60 s fixed delay with 8 s work drifts 8 s per occurrence, or 480 s after 60 occurrences. Cron is not fixed-rate elapsed scheduling: it follows calendar fields. A daily New York 02:30 local trigger can be skipped or shifted during spring DST, depending on approved policy. A repeated 01:30 in autumn needs offset/ordinal disambiguation. For one settlement per business date, choose exactly one approved instant and use business date identity regardless of DST. For an hourly meter that must count both repeated hours, include offset or UTC occurrence identity.

The calendar registry must retain effective-dated holiday files, early close, exceptional closure, zone database version, cutoff and operator approval. Record the input calendar version on every run. A holiday correction after planning needs a governed cancellation or replacement process; silently changing a frozen manifest is forbidden. End-of-day cutoff is not necessarily midnight; transactions booked after cutoff belong to another business date under accounting policy. Business date, event time, processing time and scheduled instant are independent fields. Do not derive business date from the worker's current UTC date during replay.

### 2.8 DAGs, batch partitions and durable barriers

```mermaid
flowchart TD
  A[Freeze manifest] --> B[Validate approved inputs]
  B --> C[Partition 0]
  B --> D[Partition 1]
  B --> E[Partition 2]
  C --> J{Every expected item reconciled?}
  D --> J
  E --> J
  J -->|Yes| K[Close run atomically]
  J -->|No| L[Durable review and recovery]
  L --> J
```

A directed acyclic graph (DAG) describes dependencies, not merely a list of jobs. Validate no cycles and all referenced nodes exist before publishing a definition. A node becomes eligible only when its required predecessor receipts are durable, and any version-specific conditions hold. An all-success join requires all mandatory results; a quorum join is legal only for genuinely interchangeable results. Skipped, failed and cancelled predecessors are distinct terminal states. Persist branch identities `(run, node, partition, item)` and join policy. A duplicate completion notification may wake the join twice but must not create two downstream jobs. A crash between checking prerequisites and inserting the next job is repaired by replaying a transactional eligibility scan. The DAG example in Lab H validates definitions; the implemented batch barrier is all-items-success, not a general distributed DAG engine.

Partition input by stable manifest item number, account ownership or business group; use account-affine partitioning when ordering is required. Hashing distributes independent records but does not split a hot account's consistency boundary. Cross-partition dependencies require explicit durable barriers. For each chunk choose stable bounds, manifest generation and deterministic identity; commit the item effect with a receipt, not the entire day's work in one huge transaction. Store per-item completion or contiguous checkpoint. If positions 1, 2, 4 finish, prefix is 2, not 4. Restart from missing receipts. Aggregate counts and sums are useful but cannot prove exact instruction correspondence. Repartitioning must preserve item identities and ownership epochs. Do not recompute ranges over a mutable source using OFFSET.

### 2.9 Fair scheduling and admission

A priority queue serves higher priority first; strict priority can starve lower classes. Weighted fair queuing approximates fluid weighted shares by virtual finish times; deficit round robin (DRR) accumulates credit per active class and spends it on measured job cost. Equal job count is not equal resource consumption. Maintain class-specific concurrency limits, minimum reserved settlement capacity, maximum burst and queue age alerts. Use cost units (estimated SQL occupancy or bytes), then recalibrate with observed data. A work-conserving policy may lend spare capacity only if it can be reclaimed without violating deadlines. Do not let reporting borrow every SQL connection while settlement is blocked. Partition claims and pool limits reduce interference, but shared SQL transaction log, CPU and lock resources still need measured budgets.

Backpressure applies at acceptance, dispatch and downstream dependencies. For optional tasks reject or coalesce before durable acceptance; for accepted financial obligations retain durable work and slow consumption, never drop on a full in-memory buffer. Set broker prefetch close to actual active capacity; consider lease age at claim, not just execution start. A bounded Channel with FullMode.Wait still needs bounded producers. Use separate admission budgets for retries and ordinary new work. After dependency restoration, ramp workers gradually, preserve receipt lookup capacity, and monitor goodput rather than attempts. Refer to [Guide 11](distributed-rate-limiting-backpressure-flow-control-decision-guide.md) for adaptive concurrency and quota algorithms.

### 2.10 Regional and external effects

Active-active worker deployment does not mean active-active financial writes. Workers in multiple regions may compete against one authoritative database; if that database is partitioned, isolated workers cannot approve from cached state. Active-passive recovery requires a separately verified exclusive authority, non-regressing epoch and history reconciliation. A SQL fence within the restored store cannot fence an independently writable obsolete primary. Before reopening, compare accepted identities, financial receipts, outbound provider references and unmatched obligations. For external settlement, persist intent before send, preserve provider identity, hold funds while uncertain, and record definitive result before capture/release. Provider idempotency retention must cover recovery/replay; after expiry move to manual review instead of blindly submitting again. See [Guide 05](distributed-transactions-saga-patterns-decision-guide.md) and [Guide 14](distributed-workflow-orchestration-state-machines-decision-guide.md).

## 03. Capability comparison matrices

| Option | Durable by default? | Calendar support | Scale | Best fit |
|---|---|---|---|---|
| BackgroundService + PeriodicTimer | No | Interval | Per host | Polling, local maintenance |
| Bounded Channel | No | None | Per process | Loss-tolerant local buffering |
| Hangfire + SQL storage | Yes, configured | Recurring/delayed | Distributed servers | Application jobs and dashboard |
| Quartz + AdoJobStore | Yes, configured | Rich triggers/calendars | Clustered | Calendar-heavy scheduling |
| SQL Agent | Stored in msdb | SQL schedules | Instance oriented | DB maintenance |
| SQL custom queue | Designed explicitly | External materializer | Competing workers | Atomic domain-specific obligations |
| Broker + worker | Broker-dependent | Delayed features vary | Partitioned | Distributed integration |
| Durable workflow engine | Engine-dependent | Timers/dependencies | Distributed | Long-running orchestration |
| Kubernetes CronJob | Controller-managed Job objects | Cron + time zone | Job pods | Containerized recurring launch |
| Kubernetes Job | Controller-managed Job objects | External trigger | Parallel/Indexed | Finite container batch |
| Azure Container Apps Jobs | Managed execution records | UTC cron, manual or event | Replicas/executions | Managed finite container work |

Kubernetes CronJob concurrencyPolicy applies only to Jobs generated by that particular CronJob, not an independent CronJob or API entry point. Approximate scheduling can create duplicates or miss runs. Configure `startingDeadlineSeconds`, `.spec.timeZone`, Job `backoffLimit` and termination policy; make each job idempotent. Indexed Jobs expose a completion index but may execute an index more than once. Azure Container Apps scheduled jobs use five-field UTC cron; event-driven jobs use scaler rules to create executions, not a guarantee of one execution per message. `parallelism`, `replicaCompletionCount`, `replicaRetryLimit` and `replicaTimeout` apply to execution infrastructure, not accounting closure. See references in section 12.

| Deployment | Operational decision | Rejection condition |
|---|---|---|
| Hangfire SQL servers | Durable application invocations and dashboard | No controlled storage migrations or dashboard authorization |
| Quartz persistent cluster | Complex calendar triggers and explicit misfire policy | RAMJobStore or mixed clustered/nonclustered access |
| Kubernetes CronJob | Existing Kubernetes platform, finite jobs | Require exact one-time launch without business deduplication |
| ACA Jobs | Azure managed finite executions | Need continuous queue listener (use app/worker instead) |
| Custom SQL worker | Small domain-local atomic effects | Cannot measure queue contention or operate recovery |
| Workflow engine | Long-running dependencies, timers, human tasks | Treat engine activity retry as exactly-once financial mutation |



| Mechanism | Protects | Does not protect |
|---|---|---|
| Local SemaphoreSlim | One process admission | Other replicas |
| Redis SET NX PX | Advisory lease | Stale external effects |
| SQL claim transaction | Exclusive current claim | External call atomicity |
| SQL fence check | Protected SQL mutation | Uncooperative external resource |
| Unique receipt | Duplicate committed effects | Different request identities |
| Outbox/inbox | Local atomic messaging effects | Exactly-once transport |
| Scheduler nonoverlap | Trigger/job scope | Independent entry points |

| Workload | Timing guarantee | Failure action | Source of truth |
|---|---|---|---|
| Product cache refresh | Approximate | Skip/retry | Catalog DB |
| Statement export | Eventual within SLO | Resume chunks | Snapshot manifest |
| Settlement | Every eligible business date | Catch up/reconcile | Ledger and rail evidence |
| Fraud screening | Deadline-bound | Hold/manual review | Approved screening policy |
| DB index maintenance | Maintenance window | Abort/reschedule | DB operations telemetry |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A{Loss acceptable?} -->|Yes| B[Hosted timer or bounded channel]
  A -->|No| C{Complex calendar?}
  C -->|Yes| D[Quartz persistent scheduler]
  C -->|No| E{Application job dashboard needed?}
  E -->|Yes| F[Hangfire durable storage]
  E -->|No| G[SQL queue or broker]
  D --> H[Durable business occurrence]
  F --> H
  G --> H
  H --> I{Multiple resources or days?}
  I -->|Yes| J[Durable workflow and reconciliation]
  I -->|No| K[Local atomic effect and receipt]
```

Score candidates 1–5 against correctness (weight 35), calendar expressiveness (15), recovery (20), operational fit (15), throughput (10), cost (5). Reject any option lacking mandatory durability, access isolation or recovery regardless of weighted score. Example settlement scores: custom SQL queue plus calendar materializer 5/3/5/3/3/4 = 4.15; Quartz plus same durable domain layer 5/5/5/3/3/3 = 4.40. Scores are illustrative; compare implementations, not marketing names. Start with simplest architecture that satisfies business obligations; avoid combining three competing schedulers for one occurrence.

For finite jobs on an existing container platform, prefer the native launcher when it meets operational requirements. Use Quartz for rich calendar interpretation, Hangfire for application-level invocation management, a workflow engine for durable multi-step dependencies, and a SQL-owned receipt for every authoritative financial effect. A single workload can combine one launcher with one durable domain execution protocol. Do not confuse a Kubernetes Job status or ACA execution status with the business job receipt. Select one scheduler owner per schedule, even when multiple redundant launch mechanisms exist.

## 05. Practical implementation examples and laboratories

### Lab A — Environment and durable schema

Use a disposable SQL Server 2022 Developer instance, .NET 10 SDK, Redis local container, and two worker processes. Install compatible stable EF Core 10 and SqlClient versions; pin restored versions in lock files. Example commands (do not expose database or Redis ports publicly):

```bash
dotnet new web -n DistributedJobsLab -f net10.0
cd DistributedJobsLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Data.SqlClient
dotnet add package StackExchange.Redis
dotnet restore --use-lock-file
```

Set connection string through environment/user secrets (`ConnectionStrings__Bank`); use TLS and trusted certificates outside isolated development. Run SQL in SSMS/sqlcmd with batch separators. Schema is intentionally fresh-install only. Model settlement as a local transfer from clearing account to settlement account; no actual rail. Each job is one instruction, with stable GUID, tenant-scoped external business key, immutable payload and bounded attempts. Amounts are integer SGD cents. A separate business-date run manifest is introduced in Lab H.

```sql
CREATE DATABASE DistributedJobsDecisionLab;
GO
ALTER DATABASE DistributedJobsDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DistributedJobsDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor BETWEEN 0 AND 1000000000000),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Job(
 JobId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, BusinessKey varchar(100) COLLATE Latin1_General_100_BIN2 NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 1000000000),
 Priority int NOT NULL DEFAULT 0, PartitionId int NOT NULL DEFAULT 0 CHECK(PartitionId>=0), DueUtc datetime2(3) NOT NULL,
 State varchar(12) NOT NULL DEFAULT 'Ready' CHECK(State IN ('Ready','Running','Succeeded','Dead','Cancelled')),
 Attempt int NOT NULL DEFAULT 0 CHECK(Attempt>=0), MaxAttempts int NOT NULL DEFAULT 5 CHECK(MaxAttempts BETWEEN 1 AND 20),
 Fence bigint NOT NULL DEFAULT 0, Owner uniqueidentifier NULL, LeaseUntil datetime2(3) NULL,
 LastError varchar(80) NULL, CompletedUtc datetime2(3) NULL,
 CONSTRAINT UQ_Job_Business UNIQUE(TenantId,BusinessKey),
 CONSTRAINT CK_Job_Accounts CHECK(SourceId<>DestinationId),
 CONSTRAINT CK_Job_Lease CHECK((State='Running' AND Owner IS NOT NULL AND LeaseUntil IS NOT NULL) OR (State<>'Running' AND Owner IS NULL AND LeaseUntil IS NULL)),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE INDEX IX_Job_Ready ON dbo.Job(Priority DESC,DueUtc,JobId) INCLUDE(Attempt,MaxAttempts) WHERE State='Ready';
CREATE INDEX IX_Job_Partition ON dbo.Job(PartitionId,Priority DESC,DueUtc,JobId) INCLUDE(Attempt,MaxAttempts) WHERE State='Ready';
CREATE INDEX IX_Job_Expired ON dbo.Job(LeaseUntil,JobId) INCLUDE(Attempt,MaxAttempts) WHERE State='Running';
CREATE TABLE dbo.Receipt(JobId uniqueidentifier PRIMARY KEY REFERENCES dbo.Job(JobId), CommittedUtc datetime2(3) NOT NULL);
CREATE TABLE dbo.Posting(JobId uniqueidentifier NOT NULL REFERENCES dbo.Receipt(JobId),
 TenantId int NOT NULL, AccountId int NOT NULL, DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(JobId,AccountId), FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(EventId uniqueidentifier PRIMARY KEY, JobId uniqueidentifier NOT NULL UNIQUE REFERENCES dbo.Receipt(JobId),
 CreatedUtc datetime2(3) NOT NULL, SentUtc datetime2(3) NULL,
 LeaseOwner uniqueidentifier NULL, LeaseUntil datetime2(3) NULL, Fence bigint NOT NULL DEFAULT 0);
CREATE TABLE dbo.Inbox(Consumer varchar(50) NOT NULL, EventId uniqueidentifier NOT NULL,
 ProcessedUtc datetime2(3) NOT NULL, PRIMARY KEY(Consumer,EventId));
CREATE TABLE dbo.SettlementProjection(JobId uniqueidentifier PRIMARY KEY, ObservedUtc datetime2(3) NOT NULL);
INSERT dbo.Account VALUES(1,1,100000),(1,2,50000),(2,1,100000),(2,2,50000);
GO
```

### Lab B — Durable enqueue and competing consumers

A repeated enqueue compares the immutable business payload. Serialize on unique business key with UPDLOCK/HOLDLOCK; uniqueness remains the last line of defense. Ignore scheduling changes on replay; use a separately authorized reschedule API. Use transaction-owning procedures only, with no ambient transaction.

```sql
CREATE OR ALTER PROCEDURE dbo.EnqueueJob
 @TenantId int,@BusinessKey varchar(100),@SourceId int,@DestinationId int,
 @AmountMinor bigint,@DueUtc datetime2(3),@Priority int=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 IF @TenantId IS NULL OR @BusinessKey IS NULL OR LEN(@BusinessKey)=0 OR @BusinessKey LIKE 'batch:%' OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 1000000000 OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId OR @DueUtc IS NULL
  THROW 51001,'Invalid request',1;
 DECLARE @id uniqueidentifier;
 BEGIN TRY
 BEGIN TRAN;
 SELECT @id=JobId FROM dbo.Job WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND BusinessKey=@BusinessKey;
 IF @id IS NOT NULL
 BEGIN
  IF EXISTS(SELECT 1 FROM dbo.Job WHERE JobId=@id AND (SourceId<>@SourceId OR DestinationId<>@DestinationId OR AmountMinor<>@AmountMinor))
   THROW 51002,'Payload conflict',1;
 END
 ELSE
 BEGIN
  SET @id=NEWID();
  INSERT dbo.Job(JobId,TenantId,BusinessKey,SourceId,DestinationId,AmountMinor,DueUtc,Priority)
  VALUES(@id,@TenantId,@BusinessKey,@SourceId,@DestinationId,@AmountMinor,@DueUtc,@Priority);
 END
 COMMIT; SELECT @id AS JobId;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ClaimJob @Owner uniqueidentifier,@LeaseSeconds int=30,@PartitionId int=NULL
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 OR @Owner IS NULL OR @LeaseSeconds NOT BETWEEN 1 AND 600 OR @LeaseSeconds IS NULL THROW 51000,'Invalid claim',1;
 DECLARE @now datetime2(3)=SYSUTCDATETIME();
 -- Reap exhausted expired claims. Bounded sweep; production separate indexed sweeper.
 UPDATE TOP(100) dbo.Job SET State='Dead',Owner=NULL,LeaseUntil=NULL,LastError='attempts.exhausted'
 WHERE State='Running' AND LeaseUntil<=@now AND Attempt>=MaxAttempts;
 ;WITH candidate AS(
 SELECT TOP(1) * FROM dbo.Job WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE (@PartitionId IS NULL OR PartitionId=@PartitionId) AND Attempt<MaxAttempts AND ((State='Ready' AND DueUtc<=@now) OR (State='Running' AND LeaseUntil<=@now))
 ORDER BY Priority DESC,DueUtc,JobId)
 UPDATE candidate SET State='Running',Owner=@Owner,LeaseUntil=DATEADD(second,@LeaseSeconds,SYSUTCDATETIME()),
 Attempt=Attempt+1,Fence=Fence+1
 OUTPUT inserted.JobId,inserted.Fence,inserted.Attempt,inserted.LeaseUntil;
END;
GO
CREATE OR ALTER PROCEDURE dbo.RenewJob @JobId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@LeaseSeconds int=30
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 IF @LeaseSeconds IS NULL OR @LeaseSeconds NOT BETWEEN 1 AND 600 THROW 51001,'Invalid lease',1;
 UPDATE dbo.Job SET LeaseUntil=DATEADD(second,@LeaseSeconds,SYSUTCDATETIME())
 WHERE JobId=@JobId AND State='Running' AND Owner=@Owner AND Fence=@Fence AND LeaseUntil>SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Renewed;
END;
GO
CREATE OR ALTER PROCEDURE dbo.FailJob @JobId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,
 @Permanent bit,@DelaySeconds int,@Error varchar(80)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 IF @DelaySeconds IS NULL OR @DelaySeconds NOT BETWEEN 0 AND 3600 OR @Permanent IS NULL THROW 51001,'Invalid retry',1;
 UPDATE dbo.Job SET State=CASE WHEN @Permanent=1 OR Attempt>=MaxAttempts THEN 'Dead' ELSE 'Ready' END,
 DueUtc=DATEADD(second,@DelaySeconds,SYSUTCDATETIME()),Owner=NULL,LeaseUntil=NULL,LastError=@Error
 WHERE JobId=@JobId AND State='Running' AND Owner=@Owner AND Fence=@Fence AND LeaseUntil>SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Changed;
END;
GO
```

Note: SQL Server groups ROWLOCK and READCOMMITTEDLOCK among granularity hints; do not combine them. The claim uses only `READCOMMITTEDLOCK` from that group; page-level blocking remains possible. Output from DML can be returned before a failed statement finishes, so accept a claim only after successful command completion. The expiry sweep is intentionally simple; inspect its lock footprint under load. Claim uses statement-level atomicity and no user transaction; failed claim acknowledgement means lease expiry and recovery, not assumed ownership.

### Lab C — Atomic settlement effect and fencing

The worker passes only job identity and fence. The database reads immutable amount and accounts from the durable job. Lock job first, then accounts in deterministic order; all writers must use compatible locking protocol. Verify lease validity after acquiring the job lock; while that lock is held a replacement cannot claim. The transaction can finish after wall-clock expiry because reclaim is serialized behind the protected effect. Never make remote calls while holding this lock.

```sql
CREATE OR ALTER PROCEDURE dbo.CompleteJob @JobId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 DECLARE @tenant int,@src int,@dst int,@amount bigint,@state varchar(12),@actualOwner uniqueidentifier,
 @actualFence bigint,@until datetime2(3),@lo int,@hi int,@dummy bigint;
 BEGIN TRY
 BEGIN TRAN;
 SELECT @tenant=TenantId,@src=SourceId,@dst=DestinationId,@amount=AmountMinor,@state=State,
 @actualOwner=Owner,@actualFence=Fence,@until=LeaseUntil FROM dbo.Job WITH(UPDLOCK,HOLDLOCK) WHERE JobId=@JobId;
 IF @state='Succeeded' AND EXISTS(SELECT 1 FROM dbo.Receipt WHERE JobId=@JobId)
 BEGIN COMMIT; SELECT 'AlreadyCommitted' AS Outcome; RETURN; END;
 IF @state IS NULL OR @state<>'Running' OR @Owner IS NULL OR @Fence IS NULL OR @actualOwner<>@Owner OR @actualFence<>@Fence OR @until<=SYSUTCDATETIME()
  THROW 51003,'Lost ownership',1;
 SET @lo=CASE WHEN @src<@dst THEN @src ELSE @dst END;
 SET @hi=CASE WHEN @src<@dst THEN @dst ELSE @src END;
 SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@tenant AND AccountId=@lo;
 SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@tenant AND AccountId=@hi;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@amount WHERE TenantId=@tenant AND AccountId=@src AND BalanceMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51004,'Insufficient funds',1;
 IF @InjectFailure=1 THROW 51005,'Injected failure',1;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@amount WHERE TenantId=@tenant AND AccountId=@dst AND BalanceMinor<=1000000000000-@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Credit limit or missing account',1;
 INSERT dbo.Receipt VALUES(@JobId,SYSUTCDATETIME());
 INSERT dbo.Posting VALUES(@JobId,@tenant,@src,-@amount),(@JobId,@tenant,@dst,@amount);
 INSERT dbo.Outbox(EventId,JobId,CreatedUtc) VALUES(NEWID(),@JobId,SYSUTCDATETIME());
 UPDATE dbo.Job SET State='Succeeded',Owner=NULL,LeaseUntil=NULL,CompletedUtc=SYSUTCDATETIME(),LastError=NULL WHERE JobId=@JobId;
 COMMIT; SELECT 'Committed' AS Outcome;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Only the worker principal should execute CompleteJob; the AlreadyCommitted path returns a non-sensitive status to trusted workers, not a public authorization decision. Remove injection parameter from production procedure. Receipt, postings, balances, job completion and outbox are atomic. Rejected funds in this lab become a quarantined job, not an automatic infinite retry. Production may distinguish terminal business rejection from technical dead-letter state. A cancellation endpoint may cancel Ready jobs atomically; running jobs need a separate cancellation request and reconciliation, not forced status overwrite.

### Lab D — ASP.NET Core, EF Core and BackgroundService

Use a Worker Service (`dotnet new worker -f net10.0`) for an independently scaled deployment; the following combined host makes the lab easier to run. The HTTP endpoint is **development-only**, fixed tenant 1, loopback only; do not deploy it as an authenticated banking API. Production must derive tenant and permissions from trusted identity, enforce account entitlements, and expose receipt status only to authorized actors. Use a separate least-privilege worker identity. Add the following to Program.cs (top-level statements precede type definitions). SQL access is explicit for command procedures; EF Core supplies read-only job status. No implicit execution strategy is enabled for mutation calls; the durable job protocol controls retries.

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Hosting;

var builder = WebApplication.CreateBuilder(args);
var cs = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Missing Bank connection string");
builder.Services.AddSingleton(new JobStore(cs, builder.Configuration.GetValue<int?>("WorkerPartition")));
builder.Services.AddDbContextFactory<JobDb>(o => o.UseSqlServer(cs));
builder.Services.AddHostedService<SettlementWorker>();
builder.Services.Configure<HostOptions>(o => {
    o.ShutdownTimeout = TimeSpan.FromSeconds(35);
    o.BackgroundServiceExceptionBehavior = BackgroundServiceExceptionBehavior.StopHost;
});
var app = builder.Build();
if (!app.Environment.IsDevelopment())
    throw new InvalidOperationException("Lab host is development only");
app.MapPost("/jobs", async (SubmitJob request, JobStore store, CancellationToken ct) => {
    if (request.Key is null || request.Key.Length is < 1 or > 100 ||
        request.Key.Any(c => !char.IsAsciiLetterOrDigit(c) && c != '-' && c != ':') ||
        request.SourceId <= 0 || request.DestinationId <= 0 ||
        request.SourceId == request.DestinationId || request.AmountMinor is < 1 or > 1000000000)
        return Results.BadRequest();
    try {
        var id = await store.EnqueueAsync(request, ct);
        return Results.Accepted($"/jobs/{id}", new { jobId = id });
    } catch (SqlException e) when (e.Number == 51002) {
        return Results.Conflict(new { code = "job.key_conflict" });
    }
});
app.MapGet("/jobs/{id:guid}", async (Guid id, IDbContextFactory<JobDb> factory, CancellationToken ct) => {
    await using var db = await factory.CreateDbContextAsync(ct);
    var row = await db.Jobs.AsNoTracking().Where(x => x.TenantId == 1 && x.JobId == id)
        .Select(x => new { x.JobId, x.State, x.Attempt }).SingleOrDefaultAsync(ct);
    return row is null ? Results.NotFound() : Results.Ok(row);
});
app.Run($"http://127.0.0.1:{builder.Configuration.GetValue<int?>("LabPort") ?? 5080}");

public sealed record SubmitJob(string Key, int SourceId, int DestinationId, long AmountMinor);
public sealed class JobRow {
    public Guid JobId { get; set; }
    public int TenantId { get; set; }
    public string State { get; set; } = "";
    public int Attempt { get; set; }
}
public sealed class JobDb(DbContextOptions<JobDb> options) : DbContext(options) {
    public DbSet<JobRow> Jobs => Set<JobRow>();
    protected override void OnModelCreating(ModelBuilder b) {
        b.Entity<JobRow>().ToTable("Job", "dbo").HasKey(x => x.JobId);
    }
}
public sealed record Claim(Guid JobId, long Fence, int Attempt);
public sealed class JobStore(string connectionString, int? partition = null) {
    private async Task<T> Call<T>(string procedure, Action<SqlParameterCollection> bind,
        Func<SqlCommand, CancellationToken, Task<T>> execute, CancellationToken ct) {
        await using var connection = new SqlConnection(connectionString);
        await connection.OpenAsync(ct);
        await using var command = new SqlCommand(procedure, connection) {
            CommandType = CommandType.StoredProcedure, CommandTimeout = 15
        };
        bind(command.Parameters);
        return await execute(command, ct);
    }
    public Task<Guid> EnqueueAsync(SubmitJob x, CancellationToken ct) =>
        Call("dbo.EnqueueJob", p => {
            p.Add("@TenantId", SqlDbType.Int).Value = 1;
            p.Add("@BusinessKey", SqlDbType.VarChar, 100).Value = x.Key;
            p.Add("@SourceId", SqlDbType.Int).Value = x.SourceId;
            p.Add("@DestinationId", SqlDbType.Int).Value = x.DestinationId;
            p.Add("@AmountMinor", SqlDbType.BigInt).Value = x.AmountMinor;
            p.Add("@DueUtc", SqlDbType.DateTime2).Value = DateTime.UtcNow;
        }, async (c,t) => (Guid)(await c.ExecuteScalarAsync(t))!, ct);
    public Task<Claim?> ClaimAsync(Guid owner, CancellationToken ct) =>
        Call<Claim?>("dbo.ClaimJob", p => {
                p.Add("@Owner",SqlDbType.UniqueIdentifier).Value=owner;
                p.Add("@PartitionId",SqlDbType.Int).Value=(object?)partition ?? DBNull.Value;
            },
            async (c,t) => {
                await using var reader = await c.ExecuteReaderAsync(t);
                Claim? result = await reader.ReadAsync(t)
                    ? new(reader.GetGuid(0), reader.GetInt64(1), reader.GetInt32(2)) : null;
                // Drain result sets to observe terminal command errors.
                while (await reader.ReadAsync(t)) { }
                while (await reader.NextResultAsync(t)) while (await reader.ReadAsync(t)) { }
                return result;
            }, ct);
    private static void BindClaim(SqlParameterCollection p, Guid owner, Claim claim) {
        p.Add("@JobId",SqlDbType.UniqueIdentifier).Value=claim.JobId;
        p.Add("@Owner",SqlDbType.UniqueIdentifier).Value=owner;
        p.Add("@Fence",SqlDbType.BigInt).Value=claim.Fence;
    }
    public Task<string> CompleteAsync(Guid owner, Claim claim, CancellationToken ct) =>
        Call("dbo.CompleteJob", p => BindClaim(p,owner,claim),
            async (c,t) => (string)(await c.ExecuteScalarAsync(t))!,ct);
    public Task<int> FailAsync(Guid owner, Claim claim, bool permanent, string code, CancellationToken ct) =>
        Call("dbo.FailJob", p => {
            BindClaim(p,owner,claim);
            p.Add("@Permanent",SqlDbType.Bit).Value=permanent;
            p.Add("@DelaySeconds",SqlDbType.Int).Value=Random.Shared.Next(0, Math.Min(300, 1 << Math.Min(claim.Attempt,8))+1);
            p.Add("@Error",SqlDbType.VarChar,80).Value=code;
        }, async (c,t) => (int)(await c.ExecuteScalarAsync(t))!,ct);
}
public sealed class SettlementWorker(JobStore store, ILogger<SettlementWorker> log) : BackgroundService {
    protected override async Task ExecuteAsync(CancellationToken stoppingToken) {
        var owner = Guid.NewGuid();
        using var timer = new PeriodicTimer(TimeSpan.FromSeconds(1));
        try {
            do {
                // Bounded batch: no unlimited fan-out. Each call owns its connection.
                for (int i=0;i<16 && !stoppingToken.IsCancellationRequested;i++) {
                    Claim? claim;
                    try { claim = await store.ClaimAsync(owner, stoppingToken); }
                    catch (SqlException e) {
                        log.LogWarning("Claim failed: SQL {Number}", e.Number);
                        break; // Production: classify and circuit-break permanent failures.
                    }
                    if (claim is null) break;
                    try {
                        var outcome = await store.CompleteAsync(owner,claim,stoppingToken);
                        log.LogInformation("Job {JobId} outcome {Outcome}",claim.JobId,outcome);
                    } catch (SqlException e) when (e.Number == 51003) {
                        log.LogWarning("Lost ownership for job {JobId}",claim.JobId);
                    } catch (SqlException e) when (e.Number is 51004 or 51006 or 1205) {
                        // These specific errors are known to roll back CompleteJob.
                        try {
                            await store.FailAsync(owner,claim,e.Number != 1205,
                                $"sql.{e.Number}",stoppingToken);
                        } catch (SqlException) { /* Lease expiry recovers; alert in production. */ }
                    } catch (SqlException e) {
                        // Unknown outcome: do not mark failed or issue another business key.
                        log.LogWarning("Job {JobId} requires verification; SQL {Number}",claim.JobId,e.Number);
                        // Durable receipt or lease expiry resolves it; production adds explicit verification.
                    }
                }
            } while (await timer.WaitForNextTickAsync(stoppingToken));
        } catch (OperationCanceledException) when (stoppingToken.IsCancellationRequested) { }
    }
}
```

Run with `ASPNETCORE_ENVIRONMENT=Development dotnet run --no-launch-profile`; use a second process with `LabPort=5081` (or a Worker template and the same store/worker). Set `WorkerPartition=0` or `WorkerPartition=1` for partition-affine experiments; omit to claim from all partitions. Partition selection is a lab routing filter, not authorization or an exclusive assignment protocol. Test `curl -H 'Content-Type: application/json' -d '{"key":"settle-001","sourceId":1,"destinationId":2,"amountMinor":12500}' http://127.0.0.1:5080/jobs`; follow Location; expect eventually Succeeded and balances 87500/62500. Replay identical payload, expect same JobId, not a second debit. Changed amount returns 409. On database timeout HTTP outcome may be unknown: retry original key, not a new identity. This lab does not implement full HTTP error mapping (see Backend Guide 12 and Distributed Guide 12). The singleton JobStore holds only an immutable connection string and optional partition filter. For scoped collaborators use `await using var scope = scopeFactory.CreateAsyncScope(); await scope.ServiceProvider.GetRequiredService<Handler>().RunAsync(ct);` inside each job, not a captured scoped service. Long-running external work needs lease renewal supervised alongside work; this short local SQL transaction deliberately does not renew.

### Lab E — Hangfire, Quartz and hosted timer alternatives

Do not enable all schedulers for the same logical occurrence. Use separate sandbox projects and pin compatible packages. Hangfire example (`Hangfire.AspNetCore`, `Hangfire.SqlServer`):

```csharp
// Illustrative composition root extension; use a dedicated Hangfire database.
builder.Services.AddHangfire(c => c.UseSqlServerStorage(hangfireCs));
builder.Services.AddHangfireServer(o => {
    o.WorkerCount = 4;
    o.Queues = ["settlement", "default"];
});
builder.Services.AddTransient<OccurrenceJob>();
// After build, resolve scheduler from DI at composition root.
var jobs = app.Services.GetRequiredService<IBackgroundJobClient>();
jobs.Enqueue<OccurrenceJob>(j => j.MaterializeAsync("manual-001", CancellationToken.None));
jobs.Schedule<OccurrenceJob>(j => j.MaterializeAsync("delayed-001", CancellationToken.None), TimeSpan.FromMinutes(5));
var recurring = app.Services.GetRequiredService<IRecurringJobManager>();
recurring.AddOrUpdate<OccurrenceJob>("daily-discovery", j => j.DiscoverMissingAsync(CancellationToken.None),
    "30 2 * * *", new RecurringJobOptions { TimeZone = TimeZoneInfo.FindSystemTimeZoneById("Asia/Singapore") });
```

`OccurrenceJob` is an adapter to the durable occurrence materializer, not the financial mutation itself. Its illustrative methods must be implemented using Lab H's business date manifest (manual IDs map to approved dates); never use execution time alone to derive missed dates. Hangfire automatic retries can be configured via `AutomaticRetryAttribute`; choose one retry owner for each layer (materialization vs financial execution). Restrict dashboard to authenticated operations roles, audit requeue and delete. Avoid serializing secrets or full domain objects. Continuations can trigger dependent processing but must still verify durable prerequisite completion.

Quartz.NET example uses **3.x API family**, deliberately not a claim about the latest release. Install matching `Quartz.Extensions.Hosting` and `Quartz.Serialization.SystemTextJson`; verify actual package combination and apply official SQL Server schema first. RAM example below is for calendar experiments only.

```csharp
builder.Services.AddQuartz(q => {
    var key = new JobKey("settlement-discovery");
    q.AddJob<DiscoverJob>(o => o.WithIdentity(key));
    q.AddTrigger(t => t.ForJob(key).WithIdentity("daily-0230")
        .WithCronSchedule("0 30 2 * * ?", c => c
            .InTimeZone(TimeZoneInfo.FindSystemTimeZoneById("Asia/Singapore"))
            .WithMisfireHandlingInstructionFireAndProceed()));
});
builder.Services.AddQuartzHostedService(o => o.WaitForJobsToComplete = true);
// DiscoverJob implements IJob.Execute(IJobExecutionContext), calls durable discovery.
// [DisallowConcurrentExecution] on DiscoverJob prevents overlap for same JobKey.
```

For persistent cluster replace RAM configuration with `q.UsePersistentStore(s => { s.UseProperties = true; s.UseSqlServer(quartzCs); s.UseSystemTextJsonSerializer(); s.UseClustering(); });` and configure identical scheduler name, unique instance IDs, compatible version schema. Use separate Quartz DB, not the Hangfire storage. Validate API against pinned 3.x release. FireAndProceed coalesces missed firings into a single immediate firing; the durable discovery job independently enumerates each missing date. Experiment with DoNothing on a noncritical report trigger. Shutdown wait remains bounded by host/container termination budget. A timer-based alternative uses PeriodicTimer and a scoped discovery service; it does not persist missed ticks.

### Lab F — Transactional outbox and inbox

Extend SQL lab with an event relay. Claim one unsent event using SQL lease; publish outside transaction using stable EventId; mark sent only after durable broker acknowledgement. A crash after publish and before mark results in duplicate delivery. Never mark before publish. Example procedures:

```sql
CREATE OR ALTER PROCEDURE dbo.ClaimEvent @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 IF @Owner IS NULL THROW 51001,'Invalid owner',1;
 ;WITH q AS(SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE SentUtc IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME()) ORDER BY CreatedUtc,EventId)
 UPDATE q SET LeaseOwner=@Owner,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME()),Fence=Fence+1
 OUTPUT inserted.EventId,inserted.JobId,inserted.Fence;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkEventSent @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),LeaseOwner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND SentUtc IS NULL AND LeaseOwner=@Owner AND Fence=@Fence AND LeaseUntil>SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Changed;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ConsumeSettlement @EventId uniqueidentifier,@JobId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership violation',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Outbox WHERE EventId=@EventId AND JobId=@JobId) THROW 51007,'Invalid event identity',1;
 IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE Consumer='settlement-view' AND EventId=@EventId)
 BEGIN
  INSERT dbo.Inbox VALUES('settlement-view',@EventId,SYSUTCDATETIME());
  INSERT dbo.SettlementProjection VALUES(@JobId,SYSUTCDATETIME());
 END
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

The consumer validates against the source outbox only because the lab shares a database. A real separated consumer validates authenticated event envelope, schema, tenant and stable event identity; it stores a payload fingerprint to detect contradictory duplicates. Relay broker adapter is an extension exercise: implement a bounded publisher using Azure Service Bus or another approved broker, set message ID to EventId, await acknowledgement, mark via fenced procedure. Add bounded relay attempts, backoff, quarantine and alerts; the small sample intentionally omits relay retry exhaustion fields. Simulate by calling ConsumeSettlement twice with same EventId and JobId; expect one inbox and projection row. Do not delete outbox while consumers or rebuild tooling still depend on its history.

### Lab G — Redis advisory coordination and concurrency tests

Redis may suppress redundant discovery work, but must not replace SQL durable uniqueness. Use one shared ConnectionMultiplexer (DI singleton), acquire with `SET key token NX PX` via StringSetAsync, release only if token matches. No renewal in this short example; on expiry stop relying on ownership. Redis failover may lose lease state.

```csharp
using StackExchange.Redis;
// Method body: redis is an injected shared IConnectionMultiplexer.
var db = redis.GetDatabase();
RedisKey key = "jobs:discovery:tenant:1";
RedisValue token = Guid.NewGuid().ToString("N");
if (await db.StringSetAsync(key, token, TimeSpan.FromSeconds(10), When.NotExists)) {
    try {
        // Call durable discovery; SQL uniqueness remains authoritative even if lease expires.
        await DiscoverAsync(ct);
    } finally {
        await db.ScriptEvaluateAsync(
            "if redis.call('get',KEYS[1])==ARGV[1] then return redis.call('del',KEYS[1]) else return 0 end",
            [key], [token]);
    }
}
```

Treat release failure as lease-expiry recovery, log without exposing token. Never use DEL alone: another worker may have acquired the same key. Use TLS, ACLs, dedicated prefix, bounded command timeout. If Redis unavailable either skip advisory optimization and use SQL dedup or defer discovery with alert; do not bypass financial checks.

Multi-session tests: stop app workers while manually testing. Use fresh business keys and reset fixtures between independent experiments. Session A enqueue and claim with lease 2 seconds, save returned ID/fence/owner. Wait 3 seconds; session B claims same job, receives incremented fence. A calls CompleteJob with old fence before B completes: expect 51003 and no receipt. B completes: exactly one receipt, two postings and one outbox. A after B commit receives AlreadyCommitted (trusted status only). Next test inject failure after debit: call CompleteJob with @InjectFailure=1; verify original balances and no receipt/outbox; after expiry reclaim and complete. Repeat with competing 80000-cent jobs against opening balance 100000; exactly one commits, other receives insufficient funds if balances otherwise unchanged. Claim order is not guaranteed; record which job wins. Use two SSMS sessions and SQL `WAITFOR DELAY '00:00:03'` only in test orchestration, not inside production transactions.

```sql
-- Execute in session A, then copy returned claim to a scratchpad.
EXEC dbo.EnqueueJob 1,'fence-test-001',1,2,12500,'2000-01-01',10;
EXEC dbo.ClaimJob @Owner='11111111-1111-1111-1111-111111111111',@LeaseSeconds=2;
-- Session B after expiry:
EXEC dbo.ClaimJob @Owner='22222222-2222-2222-2222-222222222222',@LeaseSeconds=30;
-- Complete using actual returned JobId and Fence values, never guessed.
```

To test unknown acknowledgement, kill the client connection after observing receipt from a separate session (or use a test adapter that throws after successful completion). This is a simulation of lost acknowledgement, not proof of network timing. Restart worker, replay enqueue key, verify one financial effect. Expired final-attempt claims are swept to Dead only if no completed state exists; investigate unknown external work separately.

### Lab H — Durable business calendar, atomic manifests, DAGs and batch checkpoints

This lab adds a working SQL batch materializer and close barrier to Labs A–D. Stop the API workers before schema installation. The input is a small, prevalidated synthetic manifest, not a live settlement snapshot. In production the source must freeze a consistent, independently signed or hashed manifest at the accounting cutoff. Here exact persisted rows are the authoritative lab manifest. Every input instruction has a stable UUID that survives run retries and approved calendar edits; a correction is a distinct authorized instruction. The `batch:` prefix is reserved for this materializer, and the ordinary enqueue procedure rejects it. All job insertion and manifest association occur in one transaction. Workers cannot see any batch job before the entire manifest is committed. Do not grant direct table DML to workers or callers.

```sql
USE DistributedJobsDecisionLab;
GO
CREATE TABLE dbo.BusinessRun(
 TenantId int NOT NULL, BusinessDate date NOT NULL, RunVersion int NOT NULL,
 CalendarVersion varchar(30) NOT NULL, PartitionCount int NOT NULL CHECK(PartitionCount BETWEEN 1 AND 64),
 ExpectedCount int NOT NULL CHECK(ExpectedCount>0), ExpectedMinor bigint NOT NULL CHECK(ExpectedMinor>0),
 State varchar(12) NOT NULL CHECK(State IN ('Processing','Closed')),
 CreatedUtc datetime2(3) NOT NULL, ClosedUtc datetime2(3) NULL,
 PRIMARY KEY(TenantId,BusinessDate,RunVersion));
CREATE TABLE dbo.RunItem(
 TenantId int NOT NULL, BusinessDate date NOT NULL, RunVersion int NOT NULL,
 ItemNo int NOT NULL CHECK(ItemNo>0), InstructionId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL, AmountMinor bigint NOT NULL,
 JobId uniqueidentifier NOT NULL UNIQUE REFERENCES dbo.Job(JobId),
 PRIMARY KEY(TenantId,BusinessDate,RunVersion,ItemNo),
 UNIQUE(TenantId,InstructionId),
 FOREIGN KEY(TenantId,BusinessDate,RunVersion) REFERENCES dbo.BusinessRun(TenantId,BusinessDate,RunVersion));
GO
CREATE TYPE dbo.ManifestInput AS TABLE(
 ItemNo int PRIMARY KEY, InstructionId uniqueidentifier NOT NULL UNIQUE,
 SourceId int NOT NULL, DestinationId int NOT NULL, AmountMinor bigint NOT NULL);
GO
CREATE OR ALTER PROCEDURE dbo.MaterializeRun
 @TenantId int,@BusinessDate date,@RunVersion int,@CalendarVersion varchar(30),
 @Partitions int,@Items dbo.ManifestInput READONLY
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51100,'Transaction ownership',1;
 IF @TenantId IS NULL OR @BusinessDate IS NULL OR @RunVersion IS NULL OR @RunVersion<1
 OR @CalendarVersion IS NULL OR LEN(@CalendarVersion)=0 OR @Partitions IS NULL OR @Partitions NOT BETWEEN 1 AND 64
 OR NOT EXISTS(SELECT 1 FROM @Items) OR (SELECT COUNT_BIG(*) FROM @Items)>10000
 OR EXISTS(SELECT 1 FROM @Items WHERE ItemNo<1 OR SourceId=DestinationId OR AmountMinor NOT BETWEEN 1 AND 1000000000)
 THROW 51101,'Invalid manifest',1;
 DECLARE @count int=(SELECT COUNT(*) FROM @Items),@sum bigint=(SELECT SUM(AmountMinor) FROM @Items);
 IF (SELECT MAX(ItemNo) FROM @Items)<>@count THROW 51101,'Noncontiguous manifest',1;
 BEGIN TRY
 BEGIN TRAN;
 IF EXISTS(SELECT 1 FROM dbo.BusinessRun WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion)
 BEGIN
  IF EXISTS(SELECT 1 FROM dbo.BusinessRun WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion
   AND (CalendarVersion<>@CalendarVersion OR PartitionCount<>@Partitions OR ExpectedCount<>@count OR ExpectedMinor<>@sum))
  OR EXISTS(SELECT ItemNo,InstructionId,SourceId,DestinationId,AmountMinor FROM @Items
   EXCEPT SELECT ItemNo,InstructionId,SourceId,DestinationId,AmountMinor FROM dbo.RunItem WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion)
  OR EXISTS(SELECT ItemNo,InstructionId,SourceId,DestinationId,AmountMinor FROM dbo.RunItem WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion
   EXCEPT SELECT ItemNo,InstructionId,SourceId,DestinationId,AmountMinor FROM @Items)
   THROW 51102,'Manifest conflict',1;
  COMMIT; SELECT 'Existing' AS Outcome; RETURN;
 END;
 INSERT dbo.BusinessRun VALUES(@TenantId,@BusinessDate,@RunVersion,@CalendarVersion,@Partitions,@count,@sum,'Processing',SYSUTCDATETIME(),NULL);
 DECLARE @jobs table(ItemNo int PRIMARY KEY,JobId uniqueidentifier NOT NULL UNIQUE);
 INSERT @jobs SELECT ItemNo,NEWID() FROM @Items;
 INSERT dbo.Job(JobId,TenantId,BusinessKey,SourceId,DestinationId,AmountMinor,Priority,PartitionId,DueUtc)
 SELECT j.JobId,@TenantId,CONCAT('batch:',CONVERT(varchar(36),i.InstructionId)),i.SourceId,i.DestinationId,i.AmountMinor,
  10,(i.ItemNo-1)%@Partitions,SYSUTCDATETIME() FROM @Items i JOIN @jobs j ON j.ItemNo=i.ItemNo;
 INSERT dbo.RunItem SELECT @TenantId,@BusinessDate,@RunVersion,i.ItemNo,i.InstructionId,i.SourceId,i.DestinationId,i.AmountMinor,j.JobId
 FROM @Items i JOIN @jobs j ON j.ItemNo=i.ItemNo;
 COMMIT; SELECT 'Created' AS Outcome;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.CloseRun @TenantId int,@BusinessDate date,@RunVersion int
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51100,'Transaction ownership',1;
 DECLARE @state varchar(12),@count int,@sum bigint;
 BEGIN TRY
 BEGIN TRAN;
 SELECT @state=State,@count=ExpectedCount,@sum=ExpectedMinor FROM dbo.BusinessRun WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion;
 IF @state IS NULL THROW 51103,'Unknown run',1;
 -- Exact scope; immutable manifest and succeeded jobs are never changed by worker procedures.
 IF (SELECT COUNT(*) FROM dbo.RunItem WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion)<>@count
 OR (SELECT COALESCE(SUM(AmountMinor),0) FROM dbo.RunItem WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion)<>@sum
 THROW 51104,'Manifest mismatch',1;
 IF EXISTS(
 SELECT 1 FROM dbo.RunItem i JOIN dbo.Job j ON j.JobId=i.JobId
 LEFT JOIN dbo.Receipt r ON r.JobId=j.JobId LEFT JOIN dbo.Outbox o ON o.JobId=j.JobId
 WHERE i.TenantId=@TenantId AND i.BusinessDate=@BusinessDate AND i.RunVersion=@RunVersion
 AND (j.State<>'Succeeded' OR r.JobId IS NULL OR o.EventId IS NULL OR j.TenantId<>i.TenantId
 OR j.SourceId<>i.SourceId OR j.DestinationId<>i.DestinationId OR j.AmountMinor<>i.AmountMinor
 OR j.BusinessKey<>CONCAT('batch:',CONVERT(varchar(36),i.InstructionId))))
 THROW 51105,'Incomplete or mismatched job',1;
 IF EXISTS(
 SELECT i.JobId FROM dbo.RunItem i LEFT JOIN dbo.Posting p ON p.JobId=i.JobId
 WHERE i.TenantId=@TenantId AND i.BusinessDate=@BusinessDate AND i.RunVersion=@RunVersion
 GROUP BY i.JobId,i.TenantId,i.SourceId,i.DestinationId,i.AmountMinor
 HAVING COUNT(p.JobId)<>2 OR SUM(p.DeltaMinor)<>0
 OR SUM(CASE WHEN p.TenantId=i.TenantId AND p.AccountId=i.SourceId AND p.DeltaMinor=-i.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.TenantId=i.TenantId AND p.AccountId=i.DestinationId AND p.DeltaMinor=i.AmountMinor THEN 1 ELSE 0 END)<>1)
 THROW 51106,'Posting mismatch',1;
 IF @state='Processing' UPDATE dbo.BusinessRun SET State='Closed',ClosedUtc=SYSUTCDATETIME()
 WHERE TenantId=@TenantId AND BusinessDate=@BusinessDate AND RunVersion=@RunVersion;
 COMMIT; SELECT 'Closed' AS Outcome;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

This close gate establishes exact local job/posting/receipt completeness under the lab's immutable-row rules, not full external settlement or regulatory accounting closure. It does not require broker publication or downstream projections: define those as additional barriers if contractually required. Production must also compare independent source manifest and provider statements, run per-account reconciliation at a consistent cut, preserve accounting-period rules, and authorize closing. The job store uses a single SQL database, so cross-database atomicity is not claimed. Limit materializer batch size; a huge run needs staged planning with a durable eligibility gate and an atomic freeze, rather than a huge transaction. `RunVersion` is not permission to duplicate the same instruction; unique `(TenantId,InstructionId)` rejects such attempts.

Execute on a fresh lab (or choose a fresh approved business date and distinct instruction IDs). Stop workers first to demonstrate a blocked close, then run workers with `WorkerPartition=0 LabPort=5080` and `WorkerPartition=1 LabPort=5081` in separate terminals. The partition filter permits competing workers per partition; no exclusive partition assignment is assumed. All instructions use the same source account so the experiment still exercises account lock contention.

```sql
DECLARE @items dbo.ManifestInput;
INSERT @items VALUES
 (1,'10000000-0000-0000-0000-000000000001',1,2,12500),
 (2,'10000000-0000-0000-0000-000000000002',1,2,7500),
 (3,'10000000-0000-0000-0000-000000000003',1,2,5000);
EXEC dbo.MaterializeRun 1,'20261207',1,'SG-CAL-v1',2,@items;
EXEC dbo.MaterializeRun 1,'20261207',1,'SG-CAL-v1',2,@items; -- Existing
-- With workers stopped: must fail as incomplete. Run separately.
EXEC dbo.CloseRun 1,'20261207',1;
```

After processing, run the close procedure again. Expected on pristine accounts: three receipts, six postings, three outbox records, source 75,000 cents, destination 75,000 cents. `CloseRun` succeeds only after all three jobs finish; repeat closure is stable. Change one manifest amount with the same run identity: conflict. Use another run version with an already accepted instruction: unique violation and rollback of the entire new run. A dead job blocks closure. Do not manually change Job.State to Succeeded. Run reconciliation from Lab I before a real close; the simplified gate is deliberately local.

Checkpoint query (a read model, not a separate mutable cursor):

```sql
SELECT r.TenantId,r.BusinessDate,r.RunVersion,r.ExpectedCount,
 COALESCE(MIN(CASE WHEN j.State<>'Succeeded' OR x.JobId IS NULL THEN i.ItemNo END)-1,r.ExpectedCount) AS CompletedPrefix,
 SUM(CASE WHEN j.State='Succeeded' AND x.JobId IS NOT NULL THEN 1 ELSE 0 END) AS CompletedItems
FROM dbo.BusinessRun r JOIN dbo.RunItem i ON i.TenantId=r.TenantId AND i.BusinessDate=r.BusinessDate AND i.RunVersion=r.RunVersion
JOIN dbo.Job j ON j.JobId=i.JobId LEFT JOIN dbo.Receipt x ON x.JobId=j.JobId
GROUP BY r.TenantId,r.BusinessDate,r.RunVersion,r.ExpectedCount;
```

Use consistent snapshot for monitoring if coherent values matter. Prefix is a derived progress indicator; never use it alone for financial closure. If partition 1 completes item 2 before partition 0 completes item 1, the prefix remains 0. Partitioned batch recovery is per-item via the original durable job, not a new job generated from a mutable source. For large exports, atomically persist chunk output metadata and a checkpoint when the sink shares a transaction; otherwise use immutable output object names, checksums and idempotent publication of a final manifest.

#### Calendar and dependency algorithms (.NET 10, independent library exercise)

```csharp
public enum FoldPolicy { EarlierInstant, LaterInstant, Both }
public static class ScheduleMath
{
    public static IReadOnlyList<DateTimeOffset> Resolve(DateOnly date, TimeOnly time,
        TimeZoneInfo zone, FoldPolicy fold)
    {
        var local = date.ToDateTime(time, DateTimeKind.Unspecified);
        if (zone.IsInvalidTime(local)) return []; // Explicit SKIP policy; caller alerts for financial dates.
        if (!zone.IsAmbiguousTime(local))
            return [new DateTimeOffset(TimeZoneInfo.ConvertTimeToUtc(local,zone),TimeSpan.Zero)];
        var instants = zone.GetAmbiguousTimeOffsets(local)
            .Select(offset=>new DateTimeOffset(local,offset).ToUniversalTime())
            .OrderBy(x=>x).ToArray();
        return fold switch { FoldPolicy.EarlierInstant=>[instants[0]],
            FoldPolicy.LaterInstant=>[instants[^1]], FoldPolicy.Both=>instants,
            _=>throw new ArgumentOutOfRangeException(nameof(fold)) };
    }
    public static IEnumerable<DateOnly> MissingDates(DateOnly first, DateOnly last,
        IReadOnlySet<DateOnly> approvedDates, IReadOnlySet<DateOnly> materialized,
        int maxDays=366)
    {
        if (maxDays<1 || last<first || last.DayNumber-first.DayNumber+1>maxDays)
            throw new ArgumentException("Review calendar horizon");
        for (int i=first.DayNumber;i<=last.DayNumber;i++)
        {
            var d=DateOnly.FromDayNumber(i);
            if (approvedDates.Contains(d) && !materialized.Contains(d)) yield return d;
        }
    }
    public static IReadOnlyList<string> TopologicalOrder(
        IReadOnlyDictionary<string,string[]> prerequisites)
    {
        var indegree=prerequisites.ToDictionary(x=>x.Key,x=>x.Value.Distinct().Count(),StringComparer.Ordinal);
        var children=prerequisites.Keys.ToDictionary(x=>x,_=>new List<string>(),StringComparer.Ordinal);
        foreach(var (node,parents) in prerequisites)
            foreach(var parent in parents.Distinct())
            {
                if(!children.TryGetValue(parent,out var list)) throw new ArgumentException("Missing dependency");
                list.Add(node);
            }
        var ready=new SortedSet<string>(indegree.Where(x=>x.Value==0).Select(x=>x.Key),StringComparer.Ordinal);
        var result=new List<string>();
        while(ready.Count>0)
        {
            var node=ready.Min!; ready.Remove(node); result.Add(node);
            foreach(var child in children[node]) if(--indegree[child]==0) ready.Add(child);
        }
        if(result.Count!=prerequisites.Count) throw new ArgumentException("Dependency cycle");
        return result;
    }
}
```

`MissingDates` takes already approved calendar dates and a coherent observed occurrence set; caller must restrict last to completed cutoff and reconcile missing dates even after a scheduler cursor advances. For an invalid financial local instant, SKIP here means no automatic launch, not discard the obligation: alert and require an approved replacement instant. Calendar inputs must be finite, versioned and authenticated. DAG validation is pure and deterministic, not the durable executor. For arbitrary DAGs persist node receipts, dependency definitions and eligibility in one transaction; the lab implements only the all-items close barrier. Test DST folds/gaps with `America/New_York` (IANA zone mapping available on the chosen platform), Singapore market dates with `Asia/Singapore`, and fake time for late scans. Verify policy for historical and future zone rules; never assume all market zones share Singapore time.

#### .NET manifest adapter and bounded worker topology

Add this independent adapter to the lab infrastructure project; callers supply a previously approved and validated manifest, not an arbitrary HTTP request. A `DateOnly` business date is converted to a date parameter, not a UTC timestamp. The adapter uses the transaction-owning procedure without an outer EF transaction. Repeat after transport failure with exactly the same run identity and rows. A failed connection is not proof of absence.

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
public sealed record ManifestItem(int ItemNo, Guid InstructionId, int SourceId,
    int DestinationId, long AmountMinor);
public sealed class ManifestStore(string cs)
{
    public async Task<string> MaterializeAsync(int tenant, DateOnly businessDate,
        int runVersion, string calendarVersion, int partitions,
        IReadOnlyList<ManifestItem> items, CancellationToken ct)
    {
        if (items.Count is < 1 or > 10000 || calendarVersion.Length is < 1 or > 30)
            throw new ArgumentException("Invalid manifest envelope");
        using var table = new DataTable();
        table.Columns.Add("ItemNo",typeof(int));
        table.Columns.Add("InstructionId",typeof(Guid));
        table.Columns.Add("SourceId",typeof(int));
        table.Columns.Add("DestinationId",typeof(int));
        table.Columns.Add("AmountMinor",typeof(long));
        foreach (var i in items) table.Rows.Add(i.ItemNo,i.InstructionId,i.SourceId,i.DestinationId,i.AmountMinor);
        await using var db = new SqlConnection(cs);
        await db.OpenAsync(ct);
        await using var cmd = new SqlCommand("dbo.MaterializeRun",db) {
            CommandType=CommandType.StoredProcedure,CommandTimeout=30 };
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=tenant;
        cmd.Parameters.Add("@BusinessDate",SqlDbType.Date).Value=businessDate.ToDateTime(TimeOnly.MinValue);
        cmd.Parameters.Add("@RunVersion",SqlDbType.Int).Value=runVersion;
        cmd.Parameters.Add("@CalendarVersion",SqlDbType.VarChar,30).Value=calendarVersion;
        cmd.Parameters.Add("@Partitions",SqlDbType.Int).Value=partitions;
        var tvp=cmd.Parameters.Add("@Items",SqlDbType.Structured);
        tvp.TypeName="dbo.ManifestInput"; tvp.Value=table;
        return (string)(await cmd.ExecuteScalarAsync(ct) ?? throw new InvalidOperationException("Missing outcome"));
    }
}
```

The short SQL worker intentionally does not renew its lease because it performs only a local transaction. For longer nonfinancial work use supervised heartbeat and bounded cancellation; the following helper is a standalone method for the same JobStore class (uses its existing `Call` and `BindClaim` methods). A zero result means the resource no longer grants ownership. Run renewal on a separate connection; never concurrently operate one DbContext or one SqlConnection. For a long external call, losing a heartbeat means stop *new* side effects and verify the original provider reference; cancellation cannot retract already-dispatched work.

```csharp
public Task<int> RenewAsync(Guid owner, Claim claim, int seconds, CancellationToken ct) =>
    Call("dbo.RenewJob", p => {
        BindClaim(p,owner,claim);
        p.Add("@LeaseSeconds",SqlDbType.Int).Value=seconds;
    }, async (c,t) => (int)(await c.ExecuteScalarAsync(t))!,ct);
```

Supervision contract: acquire a claim; start a linked cancellation source and renewal loop; renew at a measured fraction of lease duration (e.g. 10 s for a 30 s lease); on timeout, failed renewal or shutdown cancel cooperative work; wait for both tasks to terminate or enforce host deadline; resolve any uncertain effect by receipt/status; resource still validates fence at commit. Do not assume a 10-second interval survives 30-second process suspension. A late renewal cannot revive an expired claim. Treat unknown renewal acknowledgement as loss of reliable ownership until independently verified. Avoid heartbeat traffic to the same overloaded pool without a reserve. The lab does not implement a complete heartbeat supervisor or external activity adapter.

A weighted fair scheduler can allocate a finite number of worker turns per class without starving low-priority work. This pure single-dispatcher teaching model is smooth weighted round robin for **equal-cost jobs**, not a distributed quota or WFQ implementation. Synchronize use if shared by threads. A real SQL job claim must use eligible class filtering and preserve durable identity; the current SQL worker uses best-effort priority and partition filtering only.

```csharp
public sealed class WeightedTurns(int[] weights)
{
    private readonly int[] w=weights is { Length:>0 } && weights.All(x=>x is >0 and <=100)
        ? (int[])weights.Clone() : throw new ArgumentException("Weights");
    private readonly long[] score=new long[weights.Length];
    public int Next(bool[] available)
    {
        if(available.Length!=w.Length) throw new ArgumentException("Availability");
        long total=0; int best=-1;
        for(int i=0;i<w.Length;i++)
        {
            if(!available[i]) { score[i]=0; continue; }
            total+=w[i]; score[i]+=w[i];
            if(best<0 || score[i]>score[best]) best=i;
        }
        if(best>=0) score[best]-=total;
        return best;
    }
}
```

For variable-cost work, DRR maintains a nonnegative deficit for each class: add quantum proportional to weight on each visit; while head cost fits deficit and resources are available, dispatch and subtract cost; reset deficit when queue empties; require a finite maximum cost and quantum greater than zero. Use measured cost classes to limit head-of-line blocking. A durable distributed fair scheduler requires transactionally allocated permits or an authoritative coordinator; a process-local weighted selector cannot enforce fleet-wide fairness. Reserve settlement permits separately and test worst-case priority floods.

#### Independent scheduling deployment exercises

Kubernetes example (replace image with your approved **finite** materializer executable; not the long-running web API). The materializer must load an independently approved manifest, call the idempotent SQL procedure, and exit with appropriate status. It is an adapter exercise, not an included container image.

```yaml
apiVersion: batch/v1
kind: CronJob
metadata:
  name: settlement-materializer
spec:
  schedule: "30 18 * * 1-5"
  timeZone: Asia/Singapore
  concurrencyPolicy: Forbid
  startingDeadlineSeconds: 1800
  successfulJobsHistoryLimit: 3
  failedJobsHistoryLimit: 5
  jobTemplate:
    spec:
      backoffLimit: 2
      activeDeadlineSeconds: 900
      template:
        spec:
          restartPolicy: Never
          containers:
          - name: materializer
            image: example.invalid/bank/materializer:lab
            resources:
              requests:
                cpu: "100m"
                memory: "128Mi"
              limits:
                cpu: "500m"
                memory: "256Mi"
```

Weekday cron is only a wake-up hint, not the market calendar. Compare missing approved business dates in the durable registry. With `Forbid`, a long previous job may cause missed launches; changing to `Replace` can interrupt a process after its financial effect committed, so never treat deletion as rollback. Inspect `kubectl get cronjobs,jobs,pods`, `kubectl describe cronjob settlement-materializer`, `kubectl logs job/<name>`. For Indexed Jobs set `completionMode: Indexed`, `completions: 4`, `parallelism: 2`; read `JOB_COMPLETION_INDEX` and bind to stable manifest partition. Duplicated index execution is absorbed by item receipts; a successful pod may not prove all domain items closed. Apply only in a disposable namespace, using an actual approved image and workload identity; remove afterward.

Azure Container Apps Jobs example (Azure CLI; environment, registry credentials/managed identity and actual image must be provisioned separately):

```bash
az containerapp job create --name settlement-materializer \
  --resource-group "$RG" --environment "$ENV" \
  --trigger-type Schedule --cron-expression '30 10 * * 1-5' \
  --image "$IMAGE" --cpu 0.5 --memory 1Gi \
  --replica-timeout 900 --replica-retry-limit 2 \
  --parallelism 1 --replica-completion-count 1
az containerapp job execution list --name settlement-materializer --resource-group "$RG"
az containerapp job start --name settlement-materializer --resource-group "$RG"
```

10:30 UTC corresponds to 18:30 Singapore under current UTC+8 rules. For DST-observing markets use frequent UTC wake-ups plus a zone-aware business calendar rather than fixed conversion. Manual start and scheduled start can overlap; the same run identity protects both. Event-triggered jobs use scaler-specific metadata, authentication and polling settings; configure supported queue scaler and finite batch receiver with bounded work, not one job per message assumptions. A continuously running queue consumer belongs in a Container App or Worker Service. Check installed CLI extension help, subscription quotas and supported region before deployment. These examples were not deployed.

### Lab I — SQL Server Agent, reconciliation and operational recovery

SQL Agent example for a database-only reconciliation report (not settlement submission). Run as approved Agent administrator on supported instance, grant job owner only required rights. Create once in msdb; remove after lab. Agent schedules use server-local scheduling semantics; verify timezone and DST policy, not assume UTC.

```sql
USE msdb;
GO
EXEC dbo.sp_add_job @job_name=N'DistributedJobsLab Reconcile';
EXEC dbo.sp_add_jobstep @job_name=N'DistributedJobsLab Reconcile',@step_name=N'Check journals',
 @subsystem=N'TSQL',@database_name=N'DistributedJobsDecisionLab',
 @command=N'IF EXISTS(SELECT JobId FROM dbo.Posting GROUP BY JobId HAVING COUNT(*)<>2 OR SUM(DeltaMinor)<>0) THROW 51020, ''Unbalanced journal'', 1;';
EXEC dbo.sp_add_jobschedule @job_name=N'DistributedJobsLab Reconcile',@name=N'Daily reconciliation',
 @freq_type=4,@freq_interval=1,@active_start_time=030000;
EXEC dbo.sp_add_jobserver @job_name=N'DistributedJobsLab Reconcile';
GO
```

Full reconciliation below catches missing receipts, mismatched postings, wrong tenant/accounts, duplicate side effects and per-account balance divergence (lab opening balances fixed). Run with workers paused or a transaction-level consistent snapshot (enable snapshot isolation explicitly if using it). Combined balance alone is not enough.

```sql
USE DistributedJobsDecisionLab;
SELECT j.JobId,j.State FROM dbo.Job j LEFT JOIN dbo.Receipt r ON r.JobId=j.JobId
WHERE (j.State='Succeeded' AND r.JobId IS NULL) OR (j.State<>'Succeeded' AND r.JobId IS NOT NULL);
SELECT r.JobId FROM dbo.Receipt r JOIN dbo.Job j ON j.JobId=r.JobId
LEFT JOIN dbo.Posting p ON p.JobId=r.JobId
GROUP BY r.JobId,j.TenantId,j.SourceId,j.DestinationId,j.AmountMinor
HAVING COUNT(p.JobId)<>2 OR SUM(p.DeltaMinor)<>0
 OR SUM(CASE WHEN p.TenantId=j.TenantId AND p.AccountId=j.SourceId AND p.DeltaMinor=-j.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.TenantId=j.TenantId AND p.AccountId=j.DestinationId AND p.DeltaMinor=j.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT r.JobId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o ON o.JobId=r.JobId WHERE o.JobId IS NULL;
SELECT a.TenantId,a.AccountId,a.BalanceMinor FROM dbo.Account a
LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor
HAVING a.BalanceMinor <> (CASE WHEN a.AccountId=1 THEN 100000 ELSE 50000 END)+COALESCE(SUM(p.DeltaMinor),0);
```

Dead job redrive: verify durable receipt and external outcome, obtain maker-checker approval, keep same immutable identity, record operator, reason, evidence, old attempt budget, new bounded budget and timestamp; requeue only if no committed effect and remediation approved. Never reset fences or reuse job IDs for different obligations. Sample intentionally does not expose a redrive endpoint. External rail unknown result requires query rail with original reference; do not release reserved funds or compensate until outcome known or authorized exception process. Corrections use new reversal entries linked to original.

### Lab J — Benchmark, architecture and failure testing

Run disposable test database with deterministic fixtures. Capture baseline with single worker, then 2/4/8 workers, vary polling delay, queue size and priority skew. Use identical payload distribution and initial balances; for sustained benchmark use alternating funded accounts or reset between runs, not repeated overdraft rejection. Capture successful effects separately from attempts and rejections. Use `SET STATISTICS IO,TIME ON` and actual execution plans for claim query; inspect sorts, scans, key lookups, lock escalation, index maintenance. Compare filtered index designs on representative ready/expired populations. Never use DBCC DROPCLEANBUFFERS on shared servers. See section 07 for measurement worksheet.

Architecture tests: production solution split Domain (no scheduler/EF/Redis dependencies), Application (ports and workflow rules), Infrastructure (SQL/Hangfire/Quartz/Redis adapters), Worker and Api composition roots. xUnit example after creating project references:

```csharp
[Fact]
public void DomainDoesNotReferenceInfrastructure() {
    var references = typeof(Bank.Domain.Settlement).Assembly.GetReferencedAssemblies();
    Assert.DoesNotContain(references, a => a.Name!.StartsWith("Microsoft.EntityFrameworkCore") ||
        a.Name.StartsWith("Hangfire") || a.Name.StartsWith("Quartz") ||
        a.Name.StartsWith("StackExchange.Redis") || a.Name.StartsWith("Bank.Infrastructure"));
}
```

This is a template for the split production solution, not directly runnable against the single-project lab. Add architecture tests forbidding worker direct table writes, scheduler APIs in domain, request-scoped services in singleton workers and multiple transaction owners. Test scope validation on startup. Build integration tests against actual SQL Server, not EF InMemory for transactional guarantees; use test containers or isolated database. For each fault capture before/after rows and receipt evidence; never assert success from a log alone.

#### Reproducible executable test and benchmark scaffolds

Create a class library `SchedulingRules` containing ScheduleMath and WeightedTurns from Lab H, then an xUnit project referencing it. These tests target pure logic and can run on macOS without SQL infrastructure. They are proposed and unexecuted here. Pin package versions and use `dotnet test` in the actual environment.

```csharp
using Xunit;
public sealed class ScheduleTests
{
    [Fact] public void SpringGapIsNotInvented()
    {
        var zone=TimeZoneInfo.FindSystemTimeZoneById("America/New_York");
        Assert.Empty(ScheduleMath.Resolve(new(2026,3,8),new(2,30),zone,FoldPolicy.Both));
    }
    [Fact] public void FallFoldHasTwoInstants()
    {
        var zone=TimeZoneInfo.FindSystemTimeZoneById("America/New_York");
        var times=ScheduleMath.Resolve(new(2026,11,1),new(1,30),zone,FoldPolicy.Both);
        Assert.Equal(2,times.Count);
        Assert.Equal(TimeSpan.FromHours(1),times[1]-times[0]);
    }
    [Fact] public void MissingDatesUseApprovedCalendar()
    {
        DateOnly a=new(2026,12,7), b=new(2026,12,8), c=new(2026,12,9);
        Assert.Equal(new[]{c},ScheduleMath.MissingDates(a,c,new HashSet<DateOnly>{a,c},new HashSet<DateOnly>{a}));
    }
    [Fact] public void RejectCycles() => Assert.Throws<ArgumentException>(()=>
        ScheduleMath.TopologicalOrder(new Dictionary<string,string[]> { ["A"]=["B"],["B"]=["A"] }));
    [Fact] public void EqualCostWeightsAreRespected()
    {
        var turns=new WeightedTurns([4,2,1]);
        var counts=new int[3];
        for(int i=0;i<700;i++) counts[turns.Next([true,true,true])]++;
        Assert.Equal(new[]{400,200,100},counts);
    }
}
```

Real SQL integration fixtures must install the full schema/procedures in a fresh database and reset accounts between tests. Use independent connections for competing materializers and claims; coordinate starts with a barrier, not one shared connection. Start two concurrent calls of the TVP adapter with the identical manifest and assert one Created, one Existing, one run, exactly N jobs and N items. In a second test change one amount and assert one original accepted run and one 51102 conflict, regardless of which caller won. Simulate lost response after committed MaterializeRun by discarding its returned outcome, then retry exact input. Concurrent CloseRun must either report incomplete or Closed; when all jobs complete it must succeed. Dead job never permits close. For actual connection loss, instrument a local fault proxy and record SQL outcomes rather than assuming which side committed. Use Testcontainers SQL Server or manually provisioned isolated server; container architecture compatibility on Apple Silicon may require a supported remote x64 SQL Server host.

BenchmarkDotNet independent console project (reference SchedulingRules; add BenchmarkDotNet package):

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<CalendarBench>();
[MemoryDiagnoser]
public class CalendarBench
{
    private readonly DateOnly first=new(2026,1,1);
    private readonly HashSet<DateOnly> approved=Enumerable.Range(0,365)
        .Select(i=>new DateOnly(2026,1,1).AddDays(i)).ToHashSet();
    private readonly HashSet<DateOnly> existing=[];
    [Benchmark] public int ScanYear()=>ScheduleMath.MissingDates(first,first.AddDays(364),approved,existing).Count();
}
```

Run `dotnet run -c Release` on a dedicated machine. This measures pure scan cost, not SQL throughput. Compare equivalent calendar semantics and report allocations plus distributions. For end-to-end acceptance use k6 constant arrival (below). Each iteration creates a distinct logical key; duplicates can be a separate workload. Run only against isolated dev APIs, fresh fixtures, and choose a new RUN_ID per independent benchmark. Source account starts with 100,000 cents; this default workload uses only about 600 cents, excluding other workloads. Do not use production credentials.

```javascript
import http from 'k6/http';
import { check } from 'k6';
import exec from 'k6/execution';
export const options = {
  scenarios: { submit: { executor:'constant-arrival-rate', rate:10, timeUnit:'1s',
    duration:'60s', preAllocatedVUs:10, maxVUs:30 } },
  thresholds: { checks:['rate>0.99'], http_req_duration:['p(95)<500'], dropped_iterations:['count==0'] }
};
export default function () {
  const run=__ENV.RUN_ID;
  if (!run) throw new Error('Set RUN_ID');
  const key=`bench-${run}-${exec.scenario.iterationInTest}`;
  const r=http.post((__ENV.BASE_URL || 'http://127.0.0.1:5080')+'/jobs',
    JSON.stringify({key,sourceId:1,destinationId:2,amountMinor:1}),
    {headers:{'Content-Type':'application/json'}});
  check(r, {'durably accepted':x=>x.status===202});
}
```

The k6 test measures acceptance, not eventual completion. After load ends, wait for bounded drain using the durable job store, record accepted keys and compare against committed unique receipts, exact postings and outbox. Record dropped iterations, 409 conflicts, errors and queue age. Repeat with two API nodes, balanced partition assignments, skew and worker failure. A passing HTTP threshold with missing receipts fails the financial experiment. Benchmark numbers and targets are illustrative, not measured results.

## 06. Enterprise banking scenarios

| Scenario | Design | Important failure handling |
|---|---|---|
| End-of-day settlement | Durable business-date run, frozen manifest, per-item receipts | Catch up missing dates, reconcile before close |
| External payment clearing | Saga, reservation, rail idempotency, status poll | Unknown outcomes held for verification |
| Statements | Immutable snapshot + chunk checkpoints | Resume without duplicate outputs; verify file hash |
| Interest accrual | Versioned rates and business calendar | Correct through adjustment entries, not overwrite |
| Fraud screening | High-priority isolated queue, deadline | Hold instruction if unavailable; no false approval |
| Reconciliation | Independent read role and controlled exceptions | Compare source, ledger, rail and projection |
| Cache warming | PeriodicTimer with jitter | Skip or coalesce; origin bulkhead |
| Index maintenance | SQL Agent in maintenance window | Abort/resume according to DBA runbook |
| Regulatory exports | Durable workflow and approved storage | Encrypt artifacts, retention, signed manifest |
| Multi-tenant SaaS | Tenant partition and quota | Prevent noisy neighbor starvation |

```mermaid
flowchart LR
  C[Approved calendar] --> R[Run manifest]
  R --> Q[Durable settlement jobs]
  Q --> W[Bounded workers]
  W --> L[Ledger and receipts]
  L --> O[Outbox relay]
  O --> P[External status or projection]
  L --> X[Reconciliation]
  P --> X
  X --> Z[Authorized close]
```

Financial closing rules: define book date vs value date vs settlement date; verify currency-specific integer scale or approved decimal precision; enforce balanced debit/credit per currency, no negative available funds unless approved credit facility, immutable receipts, reversal linkage, segregation of duties and audit trails. Lab's same-currency internal transfer is not a complete general ledger, reserve/capture model or external settlement protocol. Avoid treating positive combined balances as proof of individual correctness. Late arrivals belong in explicit next-run or correction policy, never silently alter frozen input.

### 6.1 End-of-day settlement operating protocol

| Stage | Durable evidence | Owner | Stop condition |
|---|---|---|---|
| Calendar approval | Market date, cutoff, version, exception audit | Operations | Unapproved calendar |
| Input freeze | Stable instruction IDs and independent expected totals | Ledger ingestion | Incomplete snapshot |
| Materialization | Atomic run and job manifest | Scheduler | Changed manifest for same run |
| Partition dispatch | Ready queue, bounded workers | Processing | Capacity or authority loss |
| Local settlement | Exact receipt and signed postings per instruction | Ledger | Missing/invalid effect |
| Rail confirmation (extension) | Final provider evidence with original reference | Settlement | Unknown outcome |
| Reconciliation | Independent comparison at consistent cut | Finance control | Any unexplained mismatch |
| Close | Authorized closure record | Finance approver | Missing mandatory evidence |

Example: approved Singapore business date 2026-12-07, cutoff 18:00 SGT, launch 18:30 SGT. Three lab instructions total S$250.00; create one immutable run with two partitions. Scheduler outage does not move obligations to the next date. Replay the same frozen run after recovery; two materializers converge on one manifest. A completed partition does not justify global closure if another is dead-lettered. Financial operations review the missing item and approve retry of the original identity or an explicit correction under policy. Only complete, reconciled evidence permits closing. A new version cannot automatically duplicate old accepted instructions. Full real settlement includes external rail finality, multiple currencies, clearing accounts, holidays, customer entitlements, reversals and segregation of duties; the local lab demonstrates only internal transfer semantics.

### 6.2 Regional operations and batch recovery

A cell owns a non-overlapping tenant subset. If cell A fails, cell B can accept new independent tenants only within provisioned capacity; moving A's obligations requires exclusive write authority and complete durable history. Restore from a lagging snapshot may lose acceptance, attempt and receipt history. Never regenerate identities from current time. Compare independent occurrence registry, input archive, provider records and existing ledger before replay. Freeze scheduling for uncertain scopes, drain or fence obsolete workers, recover missing manifests, validate exact effects, then reopen gradually. Assign separate operator and finance approver roles; record decisions and evidence. For legally required close deadlines, escalate a blocked close, never force status to satisfy a dashboard.

## 07. Performance, security and operations

### 7.1 Capacity calculations

For arrival rate λ jobs/s, mean service time S seconds and c independent consumers, ideal capacity μ=c/S. Utilization ρ=λ/μ; choose headroom from measured variance and SLO, not a universal percentage. At 500 jobs/s and S=0.04 s, 32 workers have ideal capacity 800/s, utilization 62.5%. A 5-minute outage accumulates 150,000 jobs; with arrivals continuing, spare 300/s drains in 500 s (8.33 min). If μ≤λ backlog cannot drain. Little's Law L=λW applies to stable steady state: 500/s × 0.15 s =75 in-flight jobs. At 2 SQL operations/job each occupying 25 ms, mean occupied connections=25, excluding retries and unrelated work. Do not size pool only from means. Four replicas with 100 pool limit can permit 400 physical connections for one pool per process; cap concurrency to SQL resource budget. A 256-item in-memory buffer at 4 KiB per retained object consumes at least 1 MiB excluding overhead; blocked producers also consume memory. Queue age and pending bytes matter more than count alone.

For 1 million items with chunk size 500, 2,000 chunk commits; 40 ms fixed transaction overhead means 80 seconds aggregate overhead, excluding row operations. Larger chunks reduce round trips but increase lock duration, log bursts and rollback cost. Measure. With 10% independent retry failure and 3 total attempts, expected attempts=1+0.1+0.01=1.11; 500 logical jobs/s implies 555 attempts/s. Three nested layers each with 3 attempts can cause 27 downstream attempts per job. Outbox at 500 events/s and 800 bytes/event grows 34.56 GB/day before indexes and logs; retention requires audited policy. Polling 20 idle workers every second causes ~20 claims/s; add bounded jitter/adaptive polling. Do not confuse scheduler firing rate with worker throughput.

Additional worked capacity and failure calculations (illustrative, no measured claims):

| Model | Inputs and calculation | Interpretation |
|---|---|---|
| Scheduler fan-out | 120,000 daily occurrences over 10 min = 200/s | Size materialization independently of execution |
| Clock skew | 30 s lease, 25 s pause, 10 s renewal interval | A pause near renewal boundary can exceed lease; fence is necessary |
| Heartbeat load | 2,000 active leases / 10 s = 200 renewals/s | Budget durable renewals and isolate from heavy jobs |
| Idle claim cost | 200 replicas / 2 s = 100 queries/s | Notification + jitter reduces empty poll pressure |
| Fixed-delay drift | 8 s processing × 60 occurrences = 480 s | Use intended time for fixed-rate phase |
| Calendar catch-up | 7 missed days × 80,000 jobs = 560,000 | Do not coalesce obligations into one job |
| N-1 capacity | 6 workers × 150/s; one lost leaves 750/s; demand 600/s | 80% surviving utilization, measure tail latency |
| Hot partition | 40% of 1,000/s = 400/s on one partition; its capacity 250/s | Backlog grows 150/s despite spare elsewhere |
| Equal-cost weighted fairness | 700/s × weights 4:2:1 → 400/200/100 | Not a guarantee with unequal service times |
| Settlement reserve | 32 SQL permits × 40% rounded up = 13 protected; remaining 19 | Admission must bound shared resource, not only worker count |
| Claim prefetch | 100 claimed, 10 concurrent, 1 s/job → last group starts ~9 s later | Lease must cover queue wait or claim on demand |
| Queue occupancy | 1,000 arrivals/s − 800 served/s = 200/s; 20,000 slots fill in 100 s | Reject optional work before saturation |
| Partition recovery | 600,000 items, capacity 1,500/s, new arrivals 1,000/s → 1,200 s | 20 min ideal recovery; isolate hot partitions |
| Deadline sizing | 600,000 items / 3,600 s = 166.7/s minimum; 70% target implies 239/s provisioned | Include retry, verification and reserve |
| Receipt storage | 250/s × 86,400 × 365 × 200 B = 1.5768 TB raw/year | Indexes, logs, backups add overhead; preserve identity |
| Unknown rail exposure | 5/s × 600 s × S$125 = S$375,000 reserved | Exposure is not necessarily loss; retain holds |
| RPO exposure | 10 s lag × 300 acceptances/s = up to 3,000 identities to investigate | Verify actual history; not a measured loss count |
| RTO phases | 30 s detect + 60 s fence + 180 s restore + 240 s reconcile + 30 s cutover = 540 s | 9 min sequential model; include business verification |
| DAG critical path | 30 s validate + max(90,120,70) s parallel branches + 45 s close = 195 s | Extra workers cannot shorten mandatory serial stages |
| Recovery concurrency | 800 effects/s × 0.04 s occupancy = 32 permits average; at 70% target ceil(32/.7)=46 | Actual pool and DB capacity may be smaller |

### 7.2 Measurement worksheet (unmeasured)

| Experiment | Inputs | Record |
|---|---|---|
| Polling baseline | 1,2,4,8 workers | successful TPS, p50/p95/p99 claim lag, reads/claim |
| Hot tenant | skew 90% to one account | lock waits, deadlocks, throughput, fairness |
| Retry storm | 5/20/50% faults | attempts/job, backlog age, dead count |
| Worker kill | 1/4 workers killed | reclaim delay, duplicate effects, recovery time |
| Chunk sizing | 100/500/2000 items | log bytes, commit time, lock duration |
| SQL failover | controlled test only | unknown outcomes, RPO/RTO, reconciliation |
| Redis outage | advisory lease unavailable | duplicate discovery, SQL pressure, correctness |
| Schedule catch-up | 1/7 missed dates | run completeness, time to close |
| Projection replay | 100k events | inbox throughput, lag, duplicates |

Record environment, commit hash, packages, SQL compatibility, isolation, indexes, hardware, seed, workload duration, warmup, concurrent clients, sample count and raw observations. Compare equivalent successful business effects. Run at least three repetitions, report spread. Use k6 for HTTP submission with stable unique keys, BenchmarkDotNet for pure scheduling/retry calculations, actual end-to-end load for database throughput. No synthetic benchmark numbers presented as measurements.

### 7.3 Diagnostics and security

Metrics: ready count and oldest due age, schedule lateness, start delay, runtime, completion rate, attempts, lease expiry/reclaim/fence rejection, dead-letter age, backlog per tenant/priority, receipt conflicts, outbox lag, reconciliation differences, DB pool wait, worker CPU/GC. Use low-cardinality labels (job kind, outcome, region); IDs only in protected structured logs/traces. Persist trace context and correlation/causation IDs with job envelope in production; new worker span links to producer context, never assume HttpContext survives. Redact payload and credentials. Job keys and external references may be sensitive. Use OpenTelemetry, dotnet-counters, dotnet-trace and SQL DMVs/Query Store/XEvents.

```sql
SELECT State,COUNT_BIG(*) AS Jobs,MIN(DueUtc) AS EarliestDue FROM dbo.Job GROUP BY State;
SELECT TOP(20) TenantId,Priority,COUNT_BIG(*) AS ReadyCount,MIN(DueUtc) AS OldestDue
FROM dbo.Job WHERE State='Ready' AND DueUtc<=SYSUTCDATETIME() GROUP BY TenantId,Priority ORDER BY OldestDue;
SELECT COUNT_BIG(*) AS ExpiredClaims FROM dbo.Job WHERE State='Running' AND LeaseUntil<=SYSUTCDATETIME();
SELECT MIN(CreatedUtc) AS OldestUnsent,COUNT_BIG(*) AS Pending FROM dbo.Outbox WHERE SentUtc IS NULL;
SELECT session_id,blocking_session_id,wait_type,wait_time FROM sys.dm_exec_requests WHERE database_id=DB_ID();
```

Restrict SQL procedures by role: API enqueue/status by tenant-authorized adapter; worker claim/complete; relay claim/mark; projection consumer; read-only auditor; audited operator redrive. Do not grant direct balance updates. Protect Hangfire dashboards/Quartz administration, Agent proxy credentials and Redis ACL/TLS. Validate job types against allowlist, schema version and payload bounds; never accept arbitrary method/type names from users. Encrypt backups and enforce retention, deletion/legal hold, tenant boundaries. Disaster recovery requires single-writer fencing across regions and restored receipt history reconciled against external side effects.

### 7.4 Runbooks

| Symptom | First response | Recovery evidence |
|---|---|---|
| Oldest due age rising | Inspect worker health, SQL waits and arrival rate; throttle noncritical jobs | Backlog drains within SLO |
| Lease expiries spike | Check GC pauses, worker kill, clock and timeout | Stale fences rejected; receipts unique |
| Poison job | Quarantine and stop automated retries | Approved repair/redrive, verified effect |
| Unknown rail outcome | Freeze duplicate submission, query original reference | Rail evidence matched to ledger |
| Missed schedule | Compare calendar with run manifest | All required dates accounted for |
| Overlapping run | Stop extra trigger, inspect run identity | One manifest per logical occurrence |
| Redis down | Disable advisory optimization; cap SQL discovery | No duplicate business effects |
| SQL failover | Fence old primary, restore connectivity, verify receipts | Ledger and external reconciliation |
| Outbox lag | Check broker acknowledgements, lease and retry budget | Inbox catches up, no missing events |
| Financial mismatch | Stop close/posting scope, preserve evidence, escalate | Maker-checker approved correction |
| Missing manifest despite green scheduler | Compare approved calendar against registry; inspect materializer commit/ack | Exact expected dates present, no duplicate identity |
| Batch prefix stalled | Find earliest missing item and partition; inspect job state and lease | All missing receipts resolved, correct prefix |
| Partition overloaded | Compare offered cost and SQL lock waits; limit noisy tenants | Protected settlement SLO and stable backlog |
| Definition deployment conflict | Halt incompatible workers, retain old version | Replay same manifest and original instruction IDs |
| Clock jump or skew | Inspect time sync, lease expiry patterns; pause unsafe dispatch | Verified authority, monotonic fences, reconciled effects |
| Close blocked | Do not force close; compare exact expected instructions and postings | Authorized reconciliation and closure evidence |

## 08. Best practices and anti-patterns

| Anti-pattern | Correction |
|---|---|
| Task.Run after HTTP response | Durable acceptance before 202 |
| Timer as durable schedule | Persist occurrences |
| Cron dialect copied blindly | Validate engine syntax |
| UTC date as market business date | Versioned business calendar |
| Ignore DST folds/gaps | Explicit policy and tests |
| Skip missed settlement days | Enumerate missing dates |
| Same trigger in every replica | Cluster or deduplicate materialization |
| Treat scheduler success as settlement | Reconcile actual effects |
| Unlimited worker count | Dependency capacity budget |
| Unbounded Channel | Bounded admission and durable queue |
| Singleton captures DbContext | Scope or factory per job |
| Parallel operations on one DbContext | Independent contexts |
| Hold SQL transaction during HTTP call | Short local transactions and saga |
| SELECT then UPDATE claim separately | Atomic claim |
| Lease as permanent ownership | Expiry and fencing |
| Redis lock as financial authority | SQL invariant enforcement |
| DEL Redis lock without token check | Atomic compare-delete |
| Ignore lease expiry | Stop work and verify |
| Reset fence on redrive | Monotonic ownership version |
| Mark complete before effect | Atomic receipt/effect/completion |
| New key on retry | Original stable identity |
| Retry all exceptions | Classify and bound |
| Nested independent retries | Coordinated total budget |
| Retry unknown rail payment blindly | Status verification |
| Poison job infinite retries | Quarantine and alert |
| Delete DLQ to clear alarm | Audited remediation |
| Highest priority forever | Fairness and isolated capacity |
| Strict FIFO assumed with READPAST | Define best-effort ordering |
| MAX checkpoint skips holes | Contiguous watermark or item receipts |
| Offset over changing batch | Frozen manifest and stable keys |
| Close date on combined total only | Per-item/account reconciliation |
| Publish before DB commit | Transactional outbox |
| Mark sent before broker ack | Mark after ack and dedup consumer |
| Ack before consumer commit | Atomic inbox and effect first |
| Shutdown means rollback | Verify durable state |
| Swallow worker fatal exception | Supervise and alert |
| Scheduler dashboard public | RBAC, audit, network restrictions |
| Serialize full entities/credentials | Versioned IDs and minimal data |
| Restore counters without epoch fencing | DR single-writer protocol |
| Benchmark attempts as successful TPS | Count committed unique effects |
| Increment schedule cursor before durable occurrence | Atomic cursor/materialization or recoverable enumeration |
| Treat CronJob Forbid as cross-cluster lock | Resource-side business identity |
| Assume ACA execution equals one queue message | Explicit finite receiver and durable receipts |
| Reuse one instruction under new run version | Permanent instruction uniqueness |
| Close after every pod reports success | Exact durable all-items barrier |
| Batch copy in several transactions without gate | Stage then atomically freeze eligibility |
| Claim too much work before execution | Claim on demand; bounded prefetch |
| Schedule leader clock used for all leases | Use resource authority time and fencing |
| Change holiday file without version | Effective-dated approved calendar |
| Rerun historical schedule from current clock | Persist intended business date and occurrence |
| Equal priority means equal resource usage | Weighted cost units and workload reservations |
| Regional worker routing equals write authority | Independent fencing and restored-history verification |
| Heartbeat cancellation treated as remote abort | Verify original provider outcome |
| DAG predecessor failed but successor forced | Explicit blocked state and governed resolution |

## 09. Testing and validation strategy

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Same key, same payload | Same JobId |
| T02 | Same key, changed amount | Conflict, original unchanged |
| T03 | Same key, different tenant | Independent identities |
| T04 | Invalid amount | No job accepted |
| T05 | Missing account | FK rejects |
| T06 | Source equals destination | Rejected |
| T07 | Delayed job before due | No claim |
| T08 | Due job | Eligible claim |
| T09 | Two consumers, one job | One current owner |
| T10 | Expired lease reclaim | Higher fence |
| T11 | Old fence completion | Rejected before newer completion |
| T12 | Completed job replay | Existing receipt |
| T13 | Renew with wrong owner | Zero affected rows |
| T14 | Renew after expiry | Zero affected rows |
| T15 | Transient failure | Ready with delayed due |
| T16 | Permanent rejection | Dead and visible |
| T17 | Max attempts exhausted | Dead, no hot loop |
| T18 | Kill worker before completion | Lease reclaim |
| T19 | Failure after debit | Full rollback |
| T20 | Lost commit acknowledgement | One receipt/effect |
| T21 | Competing debits | No overdraft |
| T22 | Opposite account order | Consistent lock order; inspect deadlocks |
| T23 | Credit limit | Rollback debit |
| T24 | Outbox duplicate publish | One consumer effect |
| T25 | Lost consumer ack | Inbox dedup |
| T26 | Stale relay mark | Zero affected rows |
| T27 | Poison event | Quarantine and no false progress |
| T28 | Redis lease expires | SQL dedup still protects |
| T29 | Redis failover/outage | Correctness retained |
| T30 | Missing business date | Catch-up manifest generated |
| T31 | DST nonexistent instant | Approved policy |
| T32 | DST repeated instant | Correct occurrence identity |
| T33 | Holiday override | Versioned calendar behavior |
| T34 | Overlapping trigger | No duplicate occurrence |
| T35 | Dependency fails | Dependent job blocked |
| T36 | Dependency cycle | Definition rejected |
| T37 | Batch hole | Checkpoint not advanced past hole |
| T38 | Shutdown with active job | Commit or reclaim, no lost obligation |
| T39 | Tenant access | Unauthorized status denied in production |
| T40 | Dashboard authorization | Operator role enforced |
| T41 | Reconcile account mismatch | Detected despite balanced total |
| T42 | SQL restore/failover | Writer fenced and receipts verified |
| T43 | Priority flood | Fairness SLO met |
| T44 | Load saturation | Bounded admission, observable lag |
| T45 | Architecture dependency test | Domain independent of infrastructure |
| T46 | Simultaneous materialize same manifest | One Created, one Existing, one run |
| T47 | Same run changed amount/metadata | 51102 conflict, original unchanged |
| T48 | Duplicate instruction under new run version | Unique constraint and full rollback |
| T49 | Manifest insertion failure after some rows | No visible partial run/jobs |
| T50 | Close with one incomplete item | 51105, remains Processing |
| T51 | Close with dead item | 51105, no false closure |
| T52 | All items succeed, concurrent close | Stable Closed result |
| T53 | Partition 1 completes before partition 0 | Prefix does not cross missing item |
| T54 | Worker partition filter | Claims only configured partition |
| T55 | Materializer response lost | Exact replay returns Existing |
| T56 | Manifest has missing item ordinal | Validation rejects |
| T57 | Ordinary enqueue attempts batch key | Reserved prefix rejected |
| T58 | Kubernetes duplicate scheduled execution | One manifest, no duplicate effect |
| T59 | CronJob controller misses deadline | Calendar reconciliation accounts for date |
| T60 | ACA manual and scheduled start overlap | One manifest |
| T61 | Lease renewal response lost | Stop new effects; verify ownership/outcome |
| T62 | Restore clock moves backward | Delayed reclaim monitored; stale fences rejected |
| T63 | Multi-region restore with missing receipts | Freeze, verify independent history before replay |
| T64 | Calendar version changes in-flight | Original manifest remains immutable |
| T65 | WeightedTurns all classes ready | 4:2:1 turns for equal-cost work |
| T66 | DAG missing predecessor/cycle | Definition rejected |
| T67 | Priority flood while settlement backlog grows | Measured reservation and fairness SLO |
| T68 | Worker pool saturated during shutdown | No lost accepted jobs; eventual reclaim |
| T69 | Compare expected manifest with wrong-account balanced journal | Exact-leg reconciliation detects discrepancy |
| T70 | Benchmark acceptance passes, receipt missing | Overall test fails |

Tests T27, T39–40, T42–44, T58–63, T67–68 require extensions or deployed infrastructure; T30–37 include pure algorithm/manifest tests and production calendar/DAG integration beyond the lab. All tests are proposals unless run in the user's environment. For the local simulation, check exact SQL output rather than only HTTP status. Test clock logic with FakeTimeProvider and deterministic calendars. Property-based tests generate valid schedules, duplicate requests, arbitrary interleavings of claim/expire/complete and assert at most one receipt, no negative balances, conserved totals, monotonic fence, legal state transitions. Use barriers rather than sleeps for deterministic application thread races; SQL leases require controlled time or bounded waits. Chaos testing only in isolated environments with blast-radius controls, stop conditions and verified backups. Kill worker/container, pause worker beyond lease, partition Redis, interrupt broker acknowledgement, saturate SQL pool, restart scheduler, simulate clock skew; compare committed effects and recovery time before/after. Do not intentionally corrupt or fail over a production banking database as a training exercise.

## 10. Production readiness checklist

- [ ] Every durable obligation has a stable identity and payload conflict rule.
- [ ] API acceptance occurs after durable commit.
- [ ] Actor and tenant are authorized at submission and execution according to policy.
- [ ] Schedule dialect and timezone explicitly configured.
- [ ] DST gaps/folds and holidays tested.
- [ ] Business date and cutoff are versioned.
- [ ] Misfire and catch-up policy documented.
- [ ] Overlap policy protects business scope.
- [ ] Unique occurrence constraint tested under races.
- [ ] Claims atomic and indexed.
- [ ] Lease duration and renewal budget measured.
- [ ] Fencing enforced at protected resource.
- [ ] DR writer fencing reviewed.
- [ ] Job payload immutable or versioned.
- [ ] Scoped services correctly owned.
- [ ] Worker concurrency and connection budgets enforced.
- [ ] Priority fairness and quotas tested.
- [ ] Cancellation/shutdown policy documented.
- [ ] Retry categories, jitter and total attempt budget set.
- [ ] Unknown outcomes reconciled before resubmission.
- [ ] DLQ ownership, alerts and audited redrive implemented.
- [ ] Dependencies and workflow state durable.
- [ ] Frozen manifest and checkpoint consistency tested.
- [ ] Financial postings and receipts atomic.
- [ ] External payment idempotency verified.
- [ ] Outbox claim and publish protocol tested.
- [ ] Inbox deduplication atomic.
- [ ] Reconciliation per account, instruction and currency.
- [ ] Scheduler/dashboard/Agent privileges minimized.
- [ ] Secrets, payloads and telemetry protected.
- [ ] Retention and legal hold approved.
- [ ] Package versions and migrations pinned.
- [ ] Alert thresholds and SLOs measured.
- [ ] Restore and chaos tests completed.
- [ ] Benchmark evidence attached to ADR.
- [ ] On-call runbooks exercised and owners assigned.

- [ ] Calendar catch-up is independent of scheduler cursor.
- [ ] Occurrence key is stable across failover and retries.
- [ ] Calendar source and manifest provenance approved.
- [ ] Ordinary enqueue cannot impersonate batch instruction identities.
- [ ] Manifest and job eligibility commit atomically.
- [ ] Same manifest replay compared exactly in both directions.
- [ ] Correction versions cannot reintroduce prior accepted instructions.
- [ ] Partition affinity and assignment changes tested.
- [ ] Checkpoints cannot skip incomplete positions.
- [ ] Every mandatory DAG predecessor enforced at durable join.
- [ ] Kubernetes CronJob duplicate and missed launches tested.
- [ ] ACA UTC schedule and finite execution semantics verified.
- [ ] Clustered scheduler storage migrations and clocks reviewed.
- [ ] Heartbeat load and lease loss behavior measured.
- [ ] Settlement capacity reserved under priority flood.
- [ ] Oldest pending accepted obligation has alert and owner.
- [ ] Regional recovery epoch is enforced outside obsolete writable store.
- [ ] Close gate verifies exact postings, not merely totals.
- [ ] Independent source and provider reconciliation required for real settlement.
- [ ] Acceptance throughput distinguished from completed goodput.
- [ ] Benchmark raw data and unexecuted experiments explicitly identified.

## 11. Architecture Decision Record — ADR-DS-015

**Status:** Proposed. **Context:** distributed banking services need scheduled and deferred work with reliable business effects, independent worker scaling, multi-node occurrence materialization, partitioned batch execution and explicit recovery. Simple in-memory maintenance differs from settlement obligations. **Decision:** use .NET hosted services for bounded execution, persistent scheduling (Quartz for complex calendars, Hangfire for application jobs where justified), and SQL-owned durable occurrence/receipt/fencing for financial workflows. Use SQL Agent for appropriate database maintenance only. Redis is advisory. Persist business date and frozen manifest atomically with work; use per-item receipts and exact close barriers, bounded partition-affine pools and independent calendar reconciliation. Use Kubernetes CronJobs or ACA Jobs as finite launchers where appropriate. Enforce local atomic effects, integrate external rails through durable workflow and outbox/inbox. Use explicit retries, quarantine and reconciliation; no detached HTTP tasks for durable obligations.

**Alternatives:** in-memory timer (rejected for durable obligations); scheduler-only idempotency (insufficient); distributed lock as financial authority (unsafe on expiry/failover); universal event/workflow engine (unnecessary for simple jobs); custom SQL queue (selected for this educational financial lab; production scale and maintenance must justify). **Consequences:** more durable state and operational work, additional storage and monitoring; predictable recovery and auditability; scheduler upgrades and SQL contention must be tested. **Acceptance criteria:** zero duplicate financial effects in failure tests, no missing approved dates, reconciliation passes, measured throughput/lag and recovery meet approved SLO, documented authorization and DR. Illustrative targets only: p95 start lag <30 s at nominal load, no unexplained settlement discrepancy, recovery backlog within 30 min of dependency restoration; business owners must approve actual SLO/RPO/RTO. Review when workload grows, calendar complexity changes, platform changes or recovery fails. **Owner:** backend architecture and payments operations (proposed).

Reusable ADR template: context; constraints; mandatory correctness gates; options and scores; decision; consequences; failure/recovery model; security; performance evidence; rollout and rollback; owner; review triggers; acceptance sign-off.

## 12. Official references and further reading

Microsoft documentation (baseline .NET 10 / SQL Server 2022 where applicable):

1. [ASP.NET Core hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0)
2. [.NET 10 BackgroundService ExecuteAsync change](https://learn.microsoft.com/en-us/dotnet/core/compatibility/extensions/10.0/backgroundservice-executeasync-task)
3. [Worker Services](https://learn.microsoft.com/en-us/dotnet/core/extensions/workers)
4. [IHostedService timer implementation](https://learn.microsoft.com/en-us/dotnet/core/extensions/timer-service)
5. [PeriodicTimer](https://learn.microsoft.com/en-us/dotnet/api/system.threading.periodictimer?view=net-10.0)
6. [Scoped services within BackgroundService](https://learn.microsoft.com/en-us/dotnet/core/extensions/scoped-service)
7. [Generic Host](https://learn.microsoft.com/en-us/dotnet/core/extensions/generic-host)
8. [Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels)
9. [Cancellation in managed threads](https://learn.microsoft.com/en-us/dotnet/standard/threading/cancellation-in-managed-threads)
10. [TimeProvider](https://learn.microsoft.com/en-us/dotnet/standard/datetime/timeprovider-overview)
11. [Ambiguous times](https://learn.microsoft.com/en-us/dotnet/standard/datetime/resolve-ambiguous-times)
12. [EF Core DbContext configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
13. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
14. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
15. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
16. [SQL Server table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table?view=sql-server-ver16)
17. [OUTPUT clause](https://learn.microsoft.com/en-us/sql/t-sql/queries/output-clause-transact-sql?view=sql-server-ver16)
18. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16)
19. [SQL Server Agent](https://learn.microsoft.com/en-us/ssms/agent/sql-server-agent)
20. [Create Agent jobs](https://learn.microsoft.com/en-us/ssms/agent/create-jobs)
21. [Schedule an Agent job](https://learn.microsoft.com/en-us/ssms/agent/schedule-a-job)
22. [Azure SQL automation options](https://learn.microsoft.com/en-us/azure/azure-sql/database/job-automation-overview)
23. [Competing Consumers pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/competing-consumers)
24. [Scheduler Agent Supervisor pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/scheduler-agent-supervisor)
25. [Priority Queue pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/priority-queue)
26. [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
27. [Compensating Transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
28. [Asynchronous Request-Reply pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/async-request-reply)
29. [Service Bus dead-letter queues](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues)
30. [Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
31. [OpenTelemetry in .NET](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-with-otel)
32. [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters)
33. [SQL Server Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?view=sql-server-ver16)

Vendor references:

- [Hangfire documentation](https://docs.hangfire.io/en/latest/)
- [Hangfire recurring jobs](https://docs.hangfire.io/en/latest/background-methods/performing-recurrent-tasks.html)
- [Hangfire exception handling](https://docs.hangfire.io/en/latest/background-processing/dealing-with-exceptions.html)
- [Quartz.NET documentation](https://www.quartz-scheduler.net/documentation/)
- [Quartz 3.x triggers](https://www.quartz-scheduler.net/documentation/quartz-3.x/tutorial/more-about-triggers.html)
- [Quartz best practices](https://www.quartz-scheduler.net/documentation/best-practices.html)
- [Redis distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/)
- [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)

Related handbook: [DI](backend-dependency-injection-ioc-decision-guide.md), [Transactions](backend-application-transaction-management-decision-guide.md), [CQRS](backend-cqrs-command-processing-decision-guide.md), [Events](backend-domain-events-event-sourcing-decision-guide.md), [Errors](backend-exception-handling-error-contracts-decision-guide.md), [Caching](backend-application-caching-strategy-decision-guide.md), [Concurrency](backend-concurrency-asynchronous-programming-decision-guide.md).

Additional distributed platform references (selected pages checked during this guide's research):

- [Kubernetes CronJob](https://kubernetes.io/docs/concepts/workloads/controllers/cron-jobs/)
- [Kubernetes Job](https://kubernetes.io/docs/concepts/workloads/controllers/job/)
- [CronJob API reference](https://kubernetes.io/docs/reference/kubernetes-api/batch/cron-job-v1/)
- [Azure Container Apps Jobs](https://learn.microsoft.com/en-us/azure/container-apps/jobs)
- [Create a job with Azure CLI](https://learn.microsoft.com/en-us/azure/container-apps/jobs-get-started-cli)
- [Azure CLI job commands](https://learn.microsoft.com/en-us/cli/azure/containerapp/job)
- [Azure background jobs best practices](https://learn.microsoft.com/en-us/azure/architecture/best-practices/background-jobs)
- [Quartz 3.x configuration reference](https://www.quartz-scheduler.net/documentation/quartz-3.x/configuration/reference.html)
- [Quartz 4.x cluster operations](https://www.quartz-scheduler.net/documentation/quartz-4.x/operations.html)
- [KEDA scalers](https://keda.sh/docs/latest/scalers/)
- [Kubernetes Pod termination](https://kubernetes.io/docs/concepts/workloads/pods/pod-lifecycle/)
- [Google SRE: Distributed periodic scheduling](https://sre.google/sre-book/distributed-periodic-scheduling/)
- [Google SRE: Handling overload](https://sre.google/sre-book/handling-overload/)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [k6 executors](https://grafana.com/docs/k6/latest/using-k6/scenarios/executors/)

Distributed handbook prerequisites: [Consensus](distributed-consensus-coordination-decision-guide.md), [Saga](distributed-transactions-saga-patterns-decision-guide.md), [Messaging](distributed-messaging-event-driven-architecture-decision-guide.md), [Sharding](distributed-data-partitioning-sharding-decision-guide.md), [Resilience](distributed-resilience-fault-tolerance-decision-guide.md), [Flow control](distributed-rate-limiting-backpressure-flow-control-decision-guide.md), [Idempotency](distributed-idempotency-deduplication-retry-decision-guide.md), [Ordering](distributed-ordering-stream-processing-decision-guide.md), [Workflow](distributed-workflow-orchestration-state-machines-decision-guide.md).

**Verification status:** Structural checks only. Selected SQL table-hint, Kubernetes CronJob, ACA Jobs and Quartz cluster documentation checked in current research; inherited and other links are further reading, not individually verified. No .NET SDK, Docker or sqlcmd available; no C# compilation, SQL execution, Redis/broker execution, Kubernetes/ACA deployment, Mermaid rendering or performance measurement performed. Core lab uses fixed tenant identity, synthetic same-currency internal transfers and one database. The batch materializer and all-items local close barrier are new instructional SQL; calendar retrieval and finite launcher adapters, general durable DAG execution, external broker/rail, production authentication, DLQ operator tooling, distributed DR epochs and full accounting remain extensions. Pin package versions and validate all examples against chosen releases before production use.
