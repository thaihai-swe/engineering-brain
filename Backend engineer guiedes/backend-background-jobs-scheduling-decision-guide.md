# Backend Engineering Handbook — Guide 15: Background Jobs & Scheduling

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis. **Audience:** backend engineers and architects. **Prerequisites:** Guides 05, 08–10, 12–14. All examples use synthetic banking data; no actual payment rail is contacted. Code is instructional and requires integration verification before deployment.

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

## 05. Practical implementation examples and laboratories

### Lab A — Environment and durable schema

Use a disposable SQL Server 2022 Developer instance, .NET 10 SDK, Redis local container, and two worker processes. Install compatible stable EF Core 10 and SqlClient versions; pin restored versions in lock files. Example commands (do not expose database or Redis ports publicly):

```bash
dotnet new web -n JobsLab -f net10.0
cd JobsLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Data.SqlClient
dotnet add package StackExchange.Redis
dotnet restore --use-lock-file
```

Set connection string through environment/user secrets (`ConnectionStrings__Bank`); use TLS and trusted certificates outside isolated development. Run SQL in SSMS/sqlcmd with batch separators. Schema is intentionally fresh-install only. Model settlement as a local transfer from clearing account to settlement account; no actual rail. Each job is one instruction, with stable GUID, tenant-scoped external business key, immutable payload and bounded attempts. Amounts are integer SGD cents. A separate business-date run manifest is introduced in Lab H.

```sql
CREATE DATABASE JobsDecisionLab;
GO
ALTER DATABASE JobsDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE JobsDecisionLab;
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
 Priority int NOT NULL DEFAULT 0, DueUtc datetime2(3) NOT NULL,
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
 IF @@TRANCOUNT<>0 THROW 51000,'Transaction ownership violation',1;
 IF @TenantId IS NULL OR @BusinessKey IS NULL OR LEN(@BusinessKey)=0 OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 1000000000 OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId OR @DueUtc IS NULL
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
CREATE OR ALTER PROCEDURE dbo.ClaimJob @Owner uniqueidentifier,@LeaseSeconds int=30
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR @Owner IS NULL OR @LeaseSeconds NOT BETWEEN 1 AND 600 OR @LeaseSeconds IS NULL THROW 51000,'Invalid claim',1;
 DECLARE @now datetime2(3)=SYSUTCDATETIME();
 -- Reap exhausted expired claims. Bounded sweep; production separate indexed sweeper.
 UPDATE TOP(100) dbo.Job SET State='Dead',Owner=NULL,LeaseUntil=NULL,LastError='attempts.exhausted'
 WHERE State='Running' AND LeaseUntil<=@now AND Attempt>=MaxAttempts;
 ;WITH candidate AS(
 SELECT TOP(1) * FROM dbo.Job WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE Attempt<MaxAttempts AND ((State='Ready' AND DueUtc<=@now) OR (State='Running' AND LeaseUntil<=@now))
 ORDER BY Priority DESC,DueUtc,JobId)
 UPDATE candidate SET State='Running',Owner=@Owner,LeaseUntil=DATEADD(second,@LeaseSeconds,SYSUTCDATETIME()),
 Attempt=Attempt+1,Fence=Fence+1
 OUTPUT inserted.JobId,inserted.Fence,inserted.Attempt,inserted.LeaseUntil;
END;
GO
CREATE OR ALTER PROCEDURE dbo.RenewJob @JobId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@LeaseSeconds int=30
AS
BEGIN
 SET NOCOUNT ON;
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
 SET NOCOUNT ON;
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
 IF @@TRANCOUNT<>0 THROW 51000,'Transaction ownership violation',1;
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
builder.Services.AddSingleton(new JobStore(cs));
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
app.Run("http://127.0.0.1:5080");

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
public sealed class JobStore(string connectionString) {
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
        Call<Claim?>("dbo.ClaimJob", p => p.Add("@Owner",SqlDbType.UniqueIdentifier).Value=owner,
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

Run with `ASPNETCORE_ENVIRONMENT=Development dotnet run --no-launch-profile`; use a second process on a different port (modify loopback port or use the Worker template and register the same store/worker). Test `curl -H 'Content-Type: application/json' -d '{"key":"settle-001","sourceId":1,"destinationId":2,"amountMinor":12500}' http://127.0.0.1:5080/jobs`; follow Location; expect eventually Succeeded and balances 87500/62500. Replay identical payload, expect same JobId, not a second debit. Changed amount returns 409. On database timeout HTTP outcome may be unknown: retry original key, not a new identity. This lab does not implement full HTTP error mapping (see Guide 12). The singleton JobStore holds only an immutable connection string. For scoped collaborators use `await using var scope = scopeFactory.CreateAsyncScope(); await scope.ServiceProvider.GetRequiredService<Handler>().RunAsync(ct);` inside each job, not a captured scoped service. Long-running external work needs lease renewal supervised alongside work; this short local SQL transaction deliberately does not renew.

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
 SET NOCOUNT ON;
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
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),LeaseOwner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND SentUtc IS NULL AND LeaseOwner=@Owner AND Fence=@Fence AND LeaseUntil>SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Changed;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ConsumeSettlement @EventId uniqueidentifier,@JobId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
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

### Lab H — Durable business calendar, batch checkpoints and end-of-day workflow

A run must identify a frozen input manifest. For a real settlement workflow, freeze eligible instructions at a documented cutoff using a consistent source snapshot; persist source identifiers, amount/currency, source version, expected total and immutable manifest checksum. For this lab create the manifest manually from synthetic instructions; scheduling code is an extension, not a complete market calendar engine.

```sql
CREATE TABLE dbo.BusinessRun(
 TenantId int NOT NULL, BusinessDate date NOT NULL, RunVersion int NOT NULL,
 State varchar(16) NOT NULL CHECK(State IN ('Planning','Frozen','Processing','Review','Closed')),
 ExpectedCount int NOT NULL CHECK(ExpectedCount>=0), ExpectedMinor bigint NOT NULL CHECK(ExpectedMinor>=0),
 CalendarVersion varchar(30) NOT NULL, ManifestHash binary(32) NULL,
 PRIMARY KEY(TenantId,BusinessDate,RunVersion));
CREATE TABLE dbo.RunItem(
 TenantId int NOT NULL, BusinessDate date NOT NULL, RunVersion int NOT NULL,
 ItemNo int NOT NULL, JobId uniqueidentifier NOT NULL UNIQUE REFERENCES dbo.Job(JobId),
 ExpectedMinor bigint NOT NULL CHECK(ExpectedMinor>0),
 PRIMARY KEY(TenantId,BusinessDate,RunVersion,ItemNo),
 FOREIGN KEY(TenantId,BusinessDate,RunVersion) REFERENCES dbo.BusinessRun(TenantId,BusinessDate,RunVersion));
```

Production materializer must insert job and manifest association atomically (use a caller-owned enqueue variant, not the transaction-owning dbo.EnqueueJob inside another transaction). Freeze immutable manifest and move to Processing only once complete. The sample Job table permits immediate claiming; for production add eligibility gated by run state and ensure all scheduler entry points use the gate. Do not mark run Closed based only on scheduler success. Reconcile each item against Job, Receipt, Posting and external settlement confirmation, then close in a guarded transaction; refuse closure on mismatches, missing items or outstanding jobs. Use ordered, immutable item numbers; checkpoint contiguous completed prefix only if all preceding items completed, or store per-item completion independently. Parallel chunks need independent item receipts; never checkpoint MAX(ItemNo) while earlier chunks unfinished.

Calendar discovery pseudocode (explicit extension): for each approved date up to current cutoff and within recovery horizon, compare BusinessRun keys against expected calendar; atomically create missing run and jobs; skip already frozen runs, resume incomplete planning idempotently; alert on dates beyond automated horizon. Use calendar version and unique run key. For DST use `TimeZoneInfo.IsInvalidTime` and `IsAmbiguousTime`, decide approved offset before converting to UTC. Use `DateOnly` for business date and `DateTimeOffset` for occurrence. Test fake clock forward/backward, leap day, month-end holiday and repeated time. For dependencies A→B, B claim must verify durable completion of A; a failed A leaves B blocked and visible, not silently skipped. Reject cycles in dependency graph during definition validation.

### Lab I — SQL Server Agent, reconciliation and operational recovery

SQL Agent example for a database-only reconciliation report (not settlement submission). Run as approved Agent administrator on supported instance, grant job owner only required rights. Create once in msdb; remove after lab. Agent schedules use server-local scheduling semantics; verify timezone and DST policy, not assume UTC.

```sql
USE msdb;
GO
EXEC dbo.sp_add_job @job_name=N'JobsLab Reconcile';
EXEC dbo.sp_add_jobstep @job_name=N'JobsLab Reconcile',@step_name=N'Check journals',
 @subsystem=N'TSQL',@database_name=N'JobsDecisionLab',
 @command=N'IF EXISTS(SELECT JobId FROM dbo.Posting GROUP BY JobId HAVING COUNT(*)<>2 OR SUM(DeltaMinor)<>0) THROW 51020, ''Unbalanced journal'', 1;';
EXEC dbo.sp_add_jobschedule @job_name=N'JobsLab Reconcile',@name=N'Daily reconciliation',
 @freq_type=4,@freq_interval=1,@active_start_time=030000;
EXEC dbo.sp_add_jobserver @job_name=N'JobsLab Reconcile';
GO
```

Full reconciliation below catches missing receipts, mismatched postings, wrong tenant/accounts, duplicate side effects and per-account balance divergence (lab opening balances fixed). Run with workers paused or a transaction-level consistent snapshot (enable snapshot isolation explicitly if using it). Combined balance alone is not enough.

```sql
USE JobsDecisionLab;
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

## 07. Performance, security and operations

### 7.1 Capacity calculations

For arrival rate λ jobs/s, mean service time S seconds and c independent consumers, ideal capacity μ=c/S. Utilization ρ=λ/μ; choose headroom from measured variance and SLO, not a universal percentage. At 500 jobs/s and S=0.04 s, 32 workers have ideal capacity 800/s, utilization 62.5%. A 5-minute outage accumulates 150,000 jobs; with arrivals continuing, spare 300/s drains in 500 s (8.33 min). If μ≤λ backlog cannot drain. Little's Law L=λW applies to stable steady state: 500/s × 0.15 s =75 in-flight jobs. At 2 SQL operations/job each occupying 25 ms, mean occupied connections=25, excluding retries and unrelated work. Do not size pool only from means. Four replicas with 100 pool limit can permit 400 physical connections for one pool per process; cap concurrency to SQL resource budget. A 256-item in-memory buffer at 4 KiB per retained object consumes at least 1 MiB excluding overhead; blocked producers also consume memory. Queue age and pending bytes matter more than count alone.

For 1 million items with chunk size 500, 2,000 chunk commits; 40 ms fixed transaction overhead means 80 seconds aggregate overhead, excluding row operations. Larger chunks reduce round trips but increase lock duration, log bursts and rollback cost. Measure. With 10% independent retry failure and 3 total attempts, expected attempts=1+0.1+0.01=1.11; 500 logical jobs/s implies 555 attempts/s. Three nested layers each with 3 attempts can cause 27 downstream attempts per job. Outbox at 500 events/s and 800 bytes/event grows 34.56 GB/day before indexes and logs; retention requires audited policy. Polling 20 idle workers every second causes ~20 claims/s; add bounded jitter/adaptive polling. Do not confuse scheduler firing rate with worker throughput.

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

Tests T27, T30–37, T39–40, T42–44 require production extensions described above. Test clock logic with FakeTimeProvider and deterministic calendars. Property-based tests generate valid schedules, duplicate requests, arbitrary interleavings of claim/expire/complete and assert at most one receipt, no negative balances, conserved totals, monotonic fence, legal state transitions. Use barriers rather than sleeps for deterministic application thread races; SQL leases require controlled time or bounded waits. Chaos testing only in isolated environments with blast-radius controls, stop conditions and verified backups. Kill worker/container, pause worker beyond lease, partition Redis, interrupt broker acknowledgement, saturate SQL pool, restart scheduler, simulate clock skew; compare committed effects and recovery time before/after. Do not intentionally corrupt or fail over a production banking database as a training exercise.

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

## 11. Architecture Decision Record — ADR-BE-015

**Status:** Proposed. **Context:** banking services need scheduled and deferred work with reliable business effects, independent worker scaling and explicit recovery. Simple in-memory maintenance differs from settlement obligations. **Decision:** use .NET hosted services for bounded execution, persistent scheduling (Quartz for complex calendars, Hangfire for application jobs where justified), and SQL-owned durable occurrence/receipt/fencing for financial workflows. Use SQL Agent for appropriate database maintenance only. Redis is advisory. Persist business date and frozen manifest, enforce local atomic effects, integrate external rails through durable workflow and outbox/inbox. Use explicit retries, quarantine and reconciliation; no detached HTTP tasks for durable obligations.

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

**Verification status:** Markdown structure checked programmatically. Microsoft hosted-service, .NET 10 startup change, Worker, timer and SQL Agent guidance and Quartz trigger/cluster guidance were located during research; remaining links are further reading, not individually verified. No C# compilation, SQL execution, Redis/broker execution, Mermaid rendering or performance measurement has been performed. Core lab uses fixed tenant identity, synthetic same-currency internal transfers and one database; calendar materialization, full workflow, external broker/rail, authentication, DLQ operator tooling and online DR are explicit extensions. Pin package versions and validate examples against chosen releases before production use.
