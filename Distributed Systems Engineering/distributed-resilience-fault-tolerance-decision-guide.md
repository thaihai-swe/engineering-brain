# Distributed Resilience & Fault Tolerance Decision Guide

Phase 03 — Distributed Systems Engineering Handbook | Guide 10 | ADR-DS-010 | December 2026

**Baseline:** C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 (compatibility 160), Redis, Polly v8. Synthetic SGD minor units. This is an engineering study guide, not production banking software. The financial and performance laboratory is adapted from [Backend Guide 19](backend-performance-resilience-decision-guide.md), adding distributed failure boundaries, a write epoch, receipt lookup and durable recovery exercises. All snippets and deployment exercises require assembly and verification; no runtime results are claimed.

## 01 — Core principles and mental models

A resilient system continues delivering **correct** useful outcomes within agreed degradation limits, and recovers obligations durably when it cannot. Fault tolerance is a mechanism for surviving specified faults; availability is an observed service property; reliability is correct service over time; recoverability is the ability to restore service and data. Durability means committed information survives the specified failures, not that a process stays online. Safety forbids bad outcomes (duplicate debit, overspend); liveness eventually makes progress under stated assumptions. A system can be safe but unavailable. Availability obtained by accepting an unverified debit is not financial resilience.

| Failure | What is observable | Appropriate action |
|---|---|---|
| Crash-stop | Process stops responding | Restart or route elsewhere; verify durable work |
| Crash-recovery | Process resumes with lost volatile state | Restore from durable state and reject obsolete ownership |
| Omission | Request or response disappears | Stable identity and outcome verification |
| Timing | Response arrives beyond deadline | Cancel waiting; do not infer rollback |
| Network partition | Some nodes cannot communicate | Preserve exclusive authority, bound waiting |
| Correlated | Shared DNS, credential, region or storage failure | Independent fault domains, test common dependencies |
| Byzantine | Arbitrary incorrect behavior | Explicit threat model, authentication, validation, specialized protocols |
| Overload | Queue and latency increase, useful throughput falls | Admit less work, prioritize obligations, shed optional work |
| Semantic | Healthy endpoint returns incorrect business outcome | Invariants, independent reconciliation, release rollback |

Partial failure means A can reach B but not C; even A→B and B→A may differ. A timeout is evidence of incomplete observation, not proof of failure. Distinguish failure before dispatch, definitive rejection, committed receipt, and unknown result. A request identifier must survive every transport attempt; a trace identifier is for diagnostics, not financial deduplication. The retry policy must understand whether an operation changes state and whether its participant provides durable replay semantics.

### Correctness hierarchy

1. Protect invariant and actor authorization at the authoritative resource.
2. Record the obligation atomically with its identity and effects.
3. Bound the work spent attempting it; stop synchronous waiting when budget expires.
4. Recover unknown outcomes using the original identity, not a newly generated command.
5. Independently reconcile exact instructions, postings, balances and external evidence.

A customer may see “pending verification” while operations investigate. A false “failed” response invites a second payment; a false “success” response hides missing funds. Both are worse than transparent uncertainty. A financial command can have a strict integrity SLO of zero unexplained discrepancies alongside a less stringent availability target; do not trade the former against an HTTP availability budget.

### Fault model and isolation budget

For each dependency document latency distribution, capacity, failure detection delay, cancellation semantics, retry owner, persistence boundary, security identity, topology and recovery owner. Identify shared fate: two API instances using one SQL primary do not protect against loss of that primary; two regions using a single identity, global configuration or DNS dependency are not independent. A process boundary alone is not a bulkhead if both workloads share exhausted database connections. Separate compute, connection pools, queues, credentials and quotas where justified, and measure remaining coupling. Static stability means surviving a failure with already provisioned healthy resources, rather than assuming an impaired control plane can launch capacity during an incident.

```mermaid
flowchart LR
 A[Dependency slowdown] --> B[Longer occupancy] --> C[Queue growth] --> D[Timeouts] --> E[Retries] --> A
 C --> F[Memory and pool saturation] --> G[Goodput collapse]
 H[Admission and retry budget] -. breaks .-> C
```

## 02 — Architecture and internal mechanisms

### 2.1 Cells, redundancy and failure domains

```mermaid
flowchart TB
 G[Global routing] --> A[Cell A ingress]
 G --> B[Cell B ingress]
 A --> AP[API and worker pools A]
 B --> BP[API and worker pools B]
 AP --> AD[(SQL authority A)]
 BP --> BD[(SQL authority B)]
 AP --> AR[(Redis A)]
 BP --> BR[(Redis B)]
 AD --> AQ[Durable outbox A]
 BD --> BQ[Durable outbox B]
 AQ --> R[Independent reconciliation]
 BQ --> R
```

Each cell owns a defined tenant/account range and its quotas, queue, cache and financial consistency boundary. This is a logical topology; physically shared infrastructure weakens isolation. Route by stable directory and verified epoch, not by whichever API is healthy. Cross-cell payment uses the clearing workflow of [Guide 07](distributed-data-partitioning-sharding-decision-guide.md). Replicate authority within a cell using supported database HA. Reserve capacity for the largest credible fault, including maintenance and deployment surge. Static stability requires pre-existing spare compute, database headroom, cached validated routing policy and credentials that survive the assumed outage; never cache revoked authorization as a shortcut. Control plane failure should prevent unsafe changes but need not stop existing valid data-plane flows.

### 2.2 Timeouts and deadlines

Connection timeout bounds establishment; per-attempt timeout bounds one call; total operation deadline bounds waiting across retries, queueing and serialization. Propagate remaining duration to trusted downstreams, clamped to local maximum; never let an external header expand the local budget. Use monotonic elapsed measurement (`TimeProvider.GetTimestamp`, `Stopwatch`), not wall clock subtraction. For a 500 ms request reserve 80 ms for gateway/app, 120 ms SQL and 30 ms response; the remaining 270 ms can accommodate two 100 ms attempts and a 50 ms retry delay with 20 ms slack. Quantile budgets are planning limits, not sums of measured p99. Cancellation is cooperative; it may stop waiting while a database command or remote service still executes. SQL command timeout is not proof of rollback, nor is it a strict whole-operation deadline. Never release a concurrency permit while detached work is still running unless a separate bound protects it.

```mermaid
sequenceDiagram
 participant C as Client
 participant A as API
 participant S as SQL
 C->>A: Transfer identity K
 A->>S: Execute K with budget
 S->>S: Commit receipt and postings
 Note over A,C: Response lost or deadline elapsed
 C->>A: Lookup K or replay same payload
 A->>S: Verify receipt K
 S-->>A: Committed receipt
 A-->>C: Authoritative result
```

### 2.3 Retries, jitter and budgets

Retry only classified transient failures and only within deadline, operation semantics and load budget. HTTP 429 may include Retry-After; honor it if it fits the remaining deadline, otherwise defer or reject. 503 may be transient but is not universal proof of safe replay. SQL deadlock 1205 means the victim transaction rolled back; retrying that entire transaction with stable identity is reasonable. A connection loss or timeout after dispatch is unknown, not necessarily a rollback. Do not retry permanent validation, authorization or insufficient funds blindly. A broker redelivery is another attempt; coordinate retry layers to avoid multiplication. Exponential delay d=min(cap,base*2^k), full jitter uniform [0,d], decorrelated jitter uses prior delay and cap. Jitter spreads load, not reduces total work. A retry budget grants a bounded number of extra attempts per interval or successful/original request; make the token scope explicit (process, cell, dependency). A budget must not block first attempts or durable recovery forever. Reserve dedicated redrive capacity and a bounded burst. Retry storms occur when retries increase load and timeout probability, creating positive feedback.

### 2.4 Circuit breakers and outlier detection

```mermaid
stateDiagram-v2
 [*] --> Closed
 Closed --> Open: failure ratio above threshold and minimum samples
 Open --> HalfOpen: break duration elapsed
 HalfOpen --> Closed: successful probe
 HalfOpen --> Open: failed probe
```

Circuit breakers reject calls to an unhealthy dependency rapidly; they do not limit concurrent calls when closed. Use a sampling window, minimum throughput and failure ratio. Treat cancellation by caller differently from dependency timeout; exclude expected business declines. Reuse breaker state for the correct dependency scope, do not instantiate per request. Half-open probes must be bounded; recovery may require ramping traffic gradually. Outlier detection ejects individual hosts on observed errors; cap ejected fraction, avoid ejecting every endpoint due to shared failure and understand fail-open behavior of the proxy. Active health checks measure eligibility, not capacity or permission. Use shallow liveness (process running), readiness for actual route requirements, startup for initialization. A global dependency outage should not restart every process. Distinguish optional catalog failure from financial readiness, and never expose privileged health details publicly.

### 2.5 Bulkheads, flow control and overload

```mermaid
flowchart LR
 A[Authenticated request] --> B{Admission}
 B -->|allowed| C[Bounded concurrency]
 B -->|rejected| D[429 or 503]
 C --> E[Dedicated dependency pool]
 E --> F[Durable effect or safe read]
```

Rate limits constrain arrivals per time; concurrency limits constrain in-flight work; queues absorb short bursts but consume memory and deadline; backpressure signals a producer to slow; load shedding rejects selected work before saturation. A token bucket permits burst B at refill r; a sliding window approximates recent arrivals; fixed windows allow boundary bursts. Bulkhead each expensive dependency and distinct financial/read workloads. Ingress limits alone do not bound downstream fan-out. Use bounded Channels for optional local tasks and durable queues for accepted obligations. For a queue with arrival lambda and service mu, stability requires lambda < mu; if not, backlog grows approximately (lambda-mu)t. Little's Law L=lambda W applies in a stable system with consistent boundaries. Track oldest age as well as depth. 429 signals quota, 503 signals capacity or service unavailability; document retry semantics. Do not shed already accepted financial obligations; defer them durably.

Adaptive concurrency uses a latency or queue signal to lower permits when saturation rises and recover slowly. A conservative AIMD controller increases by one after healthy windows, multiplies by 0.7 on sustained overload, clamps to tested min/max and has a cooldown. Use measured service time and separate dependency scope, not noisy end-to-end p99 alone; prevent oscillation between autoscaling and adaptive controllers. Do not shrink permits by blocking in-flight work. Use a fixed safety ceiling and test correlated feedback across replicas. A thundering herd occurs after cache expiry, circuit reopening or restart; use TTL jitter, single-flight, staged warmup, limited probe slots and controlled redrive. Overload collapse is loss of useful throughput as contention, retries, allocations and context switching dominate; reducing offered work can increase goodput.

### 2.6 Hedging and tail latency

Hedging starts an additional attempt after a delay and accepts the first semantically valid result. Cancel losing attempts but count their resource use until termination. Use only replay-safe, freshness-compatible reads on sufficiently independent endpoints with spare capacity; never hedge financial POSTs or unknown external settlement. A timeout retry is serial; a hedge overlaps work. For independent identical latency distributions, P(min(X,Y)>t)=P(X>t)^2 for two simultaneous attempts; delayed hedges require a different conditional model. Correlated failures remove much of the benefit. For fan-out to n independent dependencies, probability at least one exceeds t is 1-(1-p)^n; shared dependencies invalidate independence. Tail at scale requires bounded fan-out, deadlines and optional result omission with explicit completeness metadata. Do not report a partial financial aggregation as complete.

### 2.7 Graceful degradation and fallback contracts

| Workload | Allowed degradation | Forbidden fallback |
|---|---|---|
| Product catalog | Explicitly stale approved catalog or unavailable | Invented product or price |
| Payment display | Last observed version with age and label | Treat stale state as final authorization |
| Payment command | Reject or durable pending acceptance | Debit based on Redis balance |
| Fraud/risk check | Policy-defined hold or manual review | Bypass mandatory screening |
| Statement | Delay or explicit incomplete view | Present partial totals as complete |
| Settlement | Retry same reference, preserve hold | New provider reference after timeout |
| Telemetry | Drop bounded sampled diagnostics | Lose required durable financial audit |

Cache fallback has its own gate, deadline and priority. The worst case is simultaneous Redis loss plus cold L1 plus SQL failover. Protect command pool from optional reads; load-shed before exhausting it. Stale-if-error requires permitted representation, age limit and valid authorization. A hard freshness guarantee cannot be inferred from TTL alone. See [Guide 08](distributed-caching-state-management-decision-guide.md).

### 2.8 Multi-zone and regional recovery

```mermaid
flowchart LR
 A[Region A authority epoch 1] -->|replication| B[Region B standby]
 C[Independent recovery control] --> D[Fence old authority]
 D --> E[Verify durable history and reconcile]
 E --> F[Enable epoch 2]
 F --> G[Switch traffic]
```

Active-active compute does not imply active-active financial writes. Active-passive authority simplifies financial correctness; active-active disjoint cells permit independent writes only for disjoint ownership or formally allocated rights. Synchronous replication can reduce RPO under supported conditions but increases latency; asynchronous disaster recovery may lose acknowledged writes. SQL Server AG forced failover may lose data; a synchronized eligible replica and supported quorum are needed for lossless planned failover. RPO is tolerated data loss measured relative to business history; RTO is tolerated recovery duration including verification, not just database startup. Recovery epochs must not regress across backup restore. A fence stored only on a restored stale database cannot stop a separate old primary; use infrastructure/storage fencing and an independent authority registry that survives the failure model. Verify exact lost receipts and external settlement evidence before allowing new instructions. Failback is a new controlled promotion after reseeding, never a DNS reversal alone.

### 2.9 Durable workflows and messaging

```mermaid
flowchart LR
 A[Local transaction] --> B[Receipt and outbox]
 B --> C[Relay at least once]
 C --> D[Consumer inbox and effect transaction]
 D --> E[Acknowledge]
 C --> F[Quarantine and governed redrive]
```

Outbox records the committed intent. Relay claims need lease/fence, stable event ID, retry policy and broker confirmation; crash after send before mark creates duplicate delivery. Consumer atomically persists inbox and effects before ACK. A local queue is not durable acceptance. Preserve the original external provider reference for Saga settlement; an uncertain payment retains its hold and enters verification, not automatic compensation. A provider's idempotency window must cover retry and recovery horizons; otherwise escalate rather than resubmit. Use a persistent workflow version and state transitions. See [Guide 05](distributed-transactions-saga-patterns-decision-guide.md) and [Guide 06](distributed-messaging-event-driven-architecture-decision-guide.md). Reconciliation independently compares intent, source posting, destination/provider evidence, clearing balances and projection state.

### 2.10 .NET resilience pipeline composition

The standard HTTP handler layers rate limiting, total timeout, retry, circuit breaker and per-attempt timeout (outer to inner). Configure one handler per client; do not stack another standard handler or outer retry without accounting for amplified attempts. Retry and breaker handle different outcomes; a timeout strategy throws `TimeoutRejectedException`, while cancellation can produce `OperationCanceledException`. Polly v8 pipelines are reusable and support DI through Microsoft.Extensions.Resilience. The HTTP handler from Microsoft.Extensions.Http.Resilience supplies HTTP-specific defaults; override unsafe method retries explicitly. Default timeout values are not banking SLOs. A generic pipeline is appropriate for non-HTTP operations if the provider's cancellation and transaction semantics are understood. Do not wrap an EF execution strategy around an independently retrying stored procedure without a defined owner.

## 03 — Capability comparison matrices

| Pattern | Controls | Does not guarantee | Financial use |
|---|---|---|---|
| Timeout | Waiting duration | Remote rollback | Bound client wait |
| Retry | Transient recovery | Idempotency | Known rollback or durable replay |
| Breaker | Calls to unhealthy dependency | Capacity when closed | Optional dependency isolation |
| Bulkhead | Resource partition | Independent storage if shared | Separate read/write capacity |
| Rate limiter | Arrivals | In-flight bound | Tenant quota |
| Concurrency limiter | In-flight operations | Arrival fairness | SQL/rail protection |
| Backpressure | Producer pace | Infinite retention | Durable queue intake |
| Hedging | Tail latency | Correctness or independent endpoints | Safe read only |
| Fallback | Useful degraded response | Freshness | Explicitly stale catalog |
| Fencing | Obsolete owner rejection | Global authority by itself | SQL transaction guard |

| Topology | Failure survived | Trade-off | Verification |
|---|---|---|---|
| Single zone | Process crash | Zone shared fate | Restart and replay |
| Multi-zone active/passive | Zone loss with eligible replica | Spare capacity and coordination | Planned failover |
| Multi-zone active/active compute | Compute zone loss | Shared data authority may fail | N-1 load test |
| Multi-region active/passive data | Regional loss under policy | RPO/RTO, costly standby | Restore and fence |
| Multi-region independent cells | Partial regional failure | Cross-cell coordination | Clearing reconciliation |

| Tool | Scope | Decision |
|---|---|---|
| Polly v8 | Generic resilience pipeline | Reusable typed operation policy |
| Microsoft.Extensions.Resilience | DI and pipeline integration | Named generic pipelines |
| Microsoft.Extensions.Http.Resilience | HttpClient integration | Standard or customized handler |
| ASP.NET Core rate limiter | Ingress admission | Separate read/write policies |
| EF Core execution strategy | Provider retry | Only with explicit transaction/replay semantics |
| SQL Server AG | Data HA/DR | Supported topology and tested failover |
| Redis | Cache, advisory coordination | Never financial authority |
| Gateway/mesh | Network routing and egress | Single retry owner, independent authority |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A{Operation has financial effect?} -->|Yes| B{Durable identity and authority verified?}
 B -->|No| C[Reject or reconcile original]
 B -->|Yes| D[Bounded authoritative transaction]
 A -->|No| E{Approved stale representation?}
 E -->|Yes| F[Bounded cache fallback]
 E -->|No| G[Bounded authoritative read]
 D --> H{Outcome known?}
 H -->|No| I[Verify original receipt or durable workflow]
 H -->|Yes| J[Return known result]
```

```mermaid
flowchart TD
 A[Dependency failure] --> B{Permanent business rejection?}
 B -->|Yes| C[Return rejection]
 B -->|No| D{Replay safe and transient?}
 D -->|No| E[Verify or defer]
 D -->|Yes| F{Deadline and retry budget remain?}
 F -->|No| G[Reject or durable recovery]
 F -->|Yes| H[Backoff with jitter and attempt once]
```

Select cells only after identifying ownership and shared fate. Start with fixed limits and measure the saturation knee before adaptive tuning. Select hedging only if tail benefit exceeds extra work under fault load. Prefer local ACID for internal transfers; use Saga for external participants; use supported consensus and fencing for authority. Define failure-mode contract with product, security, operations and finance before implementation. Required decision evidence: request classes, legal state transitions, load envelope, independent failure domains, RPO/RTO, telemetry coverage, recovery drill and exact reconciliation. Reject design if the same unknown transaction can be resubmitted with another identity or if a health check can grant write authority.

## 05 — Practical implementation examples and laboratories

The following ten labs reuse the design patterns (not runtime-tested code) of Backend Guide 19. Run independently on a disposable fixture. The API uses a fixed synthetic tenant and is unauthenticated; keep all listeners loopback-only. Set `LabUrl` to a second loopback port (5089) for node B. Do not expose the fault simulator externally. The SQL gate models two API epochs in one database, not actual multi-region promotion.

### Lab A — Reproducible environment and workload contract

Use a disposable SQL Server 2022 instance, Redis on loopback, .NET 10 SDK, k6 and a separate load-generator machine for representative runs. Pin exact package patches and image digests in the real repository, record `dotnet --info`, SQL build/CU, Redis version, CPU quota, memory, connection string options, GC mode, OS and commit SHA. The example commands select package major versions; resolve compatible versions and commit the lock file before benchmarking. Never use production data or run stress tests against shared services.

```bash
dotnet new sln -n ResilienceDecisionLab
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet new console -n Bank.Bench -f net10.0
dotnet sln add Bank.Api Bank.Tests Bank.Bench
dotnet add Bank.Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Bank.Api package Microsoft.Extensions.Http.Resilience --version '10.*'
dotnet add Bank.Api package Microsoft.Extensions.Resilience --version '10.*'
dotnet add Bank.Api package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.*'
dotnet add Bank.Tests reference Bank.Api
dotnet add Bank.Bench package BenchmarkDotNet
dotnet restore --use-lock-file
```

Use C# 14 (default for net10.0). Set connection configuration through environment or user secrets, not source. For local SQL use a trusted certificate when possible; a self-signed development certificate exception must never be deployed. Set `ConnectionStrings__Bank` to the disposable database with `Max Pool Size=32;Connect Timeout=3;ConnectRetryCount=0;Encrypt=True` plus appropriate server and credentials. Set `ConnectionStrings__Redis` to your isolated Redis server. The sample API is unauthenticated, fixed tenant 1, loopback-only; do not expose to a network or use real accounts. A separate local dependency simulator is used in Lab F. All SQL amounts are integer SGD minor units. Fixed two-account universe for writes; separate immutable catalog for read load.

Workload profiles: (1) 90% catalog reads, 10% account reads; (2) unique transfers at controlled rate against replenished fixture; (3) duplicate receipt replay; (4) cache outage with steady read arrival; (5) hot account contention; (6) slow external read service. Measure each independently before mixing. Restore or reseed between write workloads; avoid benchmarking insufficient-funds rejections as successful posting throughput. Record durable committed transfers separately from HTTP success and replay counts.

### Lab B — Authoritative SQL schema and atomic payment boundary

Run once on a disposable instance with suitable privileges. All `GO` batches assume SSMS or sqlcmd. No direct application DML grants in production; use narrowly granted procedures and read projections.

```sql
CREATE DATABASE ResilienceDecisionLab;
GO
ALTER DATABASE ResilienceDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE ResilienceDecisionLab SET QUERY_STORE = ON;
GO
USE ResilienceDecisionLab;
GO
CREATE TABLE dbo.WriteGate(Id int PRIMARY KEY CHECK(Id=1), Epoch bigint NOT NULL, Enabled bit NOT NULL);
INSERT dbo.WriteGate VALUES(1,1,1);
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 Version rowversion,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,RequestId),
 CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Leg tinyint NOT NULL CHECK(Leg IN(1,2)), AccountId int NOT NULL,
 SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,RequestId,Leg),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL DEFAULT NEWID() PRIMARY KEY,
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2(3) NULL,
 UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
CREATE TABLE dbo.Catalog(
 TenantId int NOT NULL, ProductId int NOT NULL, Category int NOT NULL,
 DisplayName nvarchar(100) NOT NULL, Description nvarchar(1000) NOT NULL,
 PRIMARY KEY(TenantId,ProductId));
INSERT dbo.Account(TenantId,AccountId,OpeningMinor,BalanceMinor)
VALUES(1,1,100000,100000),(1,2,50000,50000),(2,1,100000,100000),(2,2,50000,50000);
WITH n AS (SELECT TOP (100000) ROW_NUMBER() OVER (ORDER BY (SELECT NULL)) n
 FROM sys.all_objects a CROSS JOIN sys.all_objects b)
INSERT dbo.Catalog(TenantId,ProductId,Category,DisplayName,Description)
SELECT 1,n,n%100,CONCAT(N'Product ',n),REPLICATE(N'x',500) FROM n;
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@RequestId uniqueidentifier,@SourceId int,
 @DestinationId int,@AmountMinor bigint,@InjectFailure bit=0,@Epoch bigint=1
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership required',1;
 SET XACT_ABORT ON;
 IF @TenantId IS NULL OR @TenantId<=0 OR @RequestId IS NULL OR @SourceId IS NULL
 OR @DestinationId IS NULL OR @SourceId=@DestinationId OR @AmountMinor IS NULL
 OR @AmountMinor NOT BETWEEN 1 AND 150000 THROW 51001,'Invalid transfer',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.WriteGate WITH(HOLDLOCK) WHERE Id=1 AND Enabled=1 AND Epoch=@Epoch) THROW 51007,'Write authority unavailable',1;
 DECLARE @lock int, @resource nvarchar(255)=CONCAT('transfer:',@TenantId,':',@RequestId);
 EXEC @lock=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',
   @LockOwner='Transaction',@LockTimeout=2000;
 IF @lock<0 THROW 51002,'Request lock unavailable',1;
 IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId)
 BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
     AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
     THROW 51003,'Request payload conflict',1;
   COMMIT;
   SELECT @RequestId AS RequestId,CAST(1 AS bit) AS Replayed;
   RETURN;
 END;
 DECLARE @lo int=IIF(@SourceId<@DestinationId,@SourceId,@DestinationId),
 @hi int=IIF(@SourceId<@DestinationId,@DestinationId,@SourceId), @found int;
 SELECT @found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND AccountId=@lo;
 IF @@ROWCOUNT<>1 THROW 51004,'Account missing',1;
 SELECT @found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND AccountId=@hi;
 IF @@ROWCOUNT<>1 THROW 51004,'Account missing',1;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor
 WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
 IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
 IF @InjectFailure=1 THROW 51006,'Injected failure',1;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor
 WHERE TenantId=@TenantId AND AccountId=@DestinationId;
 INSERT dbo.Receipt(TenantId,RequestId,SourceId,DestinationId,AmountMinor)
 VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
 INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@AmountMinor),
                         (@TenantId,@RequestId,2,@DestinationId,@AmountMinor);
 INSERT dbo.Outbox(TenantId,RequestId) VALUES(@TenantId,@RequestId);
 COMMIT;
 SELECT @RequestId AS RequestId,CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 THROW;
 END CATCH
END;
GO
```

The request lock serializes identical identities; sorted account locks reduce (not eliminate) deadlocks. Receipt, postings, balances and outbox commit together. The conditional debit protects funds even under concurrent requests. The cap prevents oversized requests but bigint destination overflow still throws and rolls back. Success receipts only: a previously rejected request may succeed later; durable terminal rejection policy is a separate product requirement. Never pass fault-injection switch from public API. This lab models internal transfer only, not a full general ledger, holds, FX, authorization or external settlement. Outbox relay and inbox are extended in Lab H.1; real broker adapters remain extensions.

### Lab C — ASP.NET Core, EF Core, Redis and admission control

Replace Bank.Api/Program.cs with the following minimal lab. Local read and write rate limits have distinct permits but still share SQL pool; ensure their sum and other consumers fit a measured database budget. No queue at ingress in this example. Cached catalog is immutable for lab duration; no cache for balances. Redis failure falls back only under a separate zero-wait bulkhead. No Redis credentials in source. A slow cache hit still needs a deadline; cancellation may stop waiting but underlying library operation can continue, so configure provider timeouts as well.

```csharp
using System.Data;
using System.Text.Json;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Caching.Distributed;
using Microsoft.Extensions.Http.Resilience;
using Polly;

var builder = WebApplication.CreateBuilder(args);
var sql = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Bank connection missing");
var redis = builder.Configuration.GetConnectionString("Redis")
    ?? throw new InvalidOperationException("Redis connection missing");
builder.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(sql,
    s => s.CommandTimeout(3)));
builder.Services.AddStackExchangeRedisCache(o => {
    o.Configuration = redis; o.InstanceName = "resilience-lab:v1:";
});
builder.Services.AddSingleton(new OriginGate(8));
builder.Services.AddSingleton(new TransferStore(sql, builder.Configuration.GetValue<long>("WriteEpoch",1)));
builder.Services.AddRateLimiter(o => {
    o.RejectionStatusCode = 503;
    o.AddConcurrencyLimiter("read", x => { x.PermitLimit=16; x.QueueLimit=0; });
    o.AddConcurrencyLimiter("write", x => { x.PermitLimit=8; x.QueueLimit=0; });
});
builder.Services.AddHttpClient("catalog-upstream", c => {
    c.BaseAddress = new Uri("http://127.0.0.1:5099/");
    c.Timeout = Timeout.InfiniteTimeSpan;
}).ConfigurePrimaryHttpMessageHandler(() => new SocketsHttpHandler {
    MaxConnectionsPerServer=8, PooledConnectionLifetime=TimeSpan.FromMinutes(2),
    ConnectTimeout=TimeSpan.FromMilliseconds(300), AllowAutoRedirect=false
}).AddStandardResilienceHandler(o => {
    o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(2);
    o.AttemptTimeout.Timeout=TimeSpan.FromMilliseconds(600);
    o.Retry.MaxRetryAttempts=1;
    o.Retry.Delay=TimeSpan.FromMilliseconds(100);
    o.Retry.BackoffType=DelayBackoffType.Exponential;
    o.Retry.UseJitter=true;
    o.Retry.DisableForUnsafeHttpMethods();
    o.CircuitBreaker.SamplingDuration=TimeSpan.FromSeconds(10);
    o.CircuitBreaker.MinimumThroughput=10;
    o.CircuitBreaker.FailureRatio=.5;
    o.CircuitBreaker.BreakDuration=TimeSpan.FromSeconds(5);
    o.RateLimiter.DefaultRateLimiterOptions.PermitLimit=8;
    o.RateLimiter.DefaultRateLimiterOptions.QueueLimit=0;
});
var app=builder.Build();
app.UseRouting(); app.UseRateLimiter();
app.MapGet("/live", () => Results.Ok());
app.MapGet("/catalog/{category:int}", async Task<IResult> (int category,
    IDbContextFactory<BankDb> factory, IDistributedCache cache,
    OriginGate gate, ILogger<Program> log, CancellationToken ct) => {
    if(category<0 || category>=100) return Results.BadRequest();
    string key=$"tenant:1:category:{category}:page:1";
    try {
        using var cacheCt=CancellationTokenSource.CreateLinkedTokenSource(ct);
        cacheCt.CancelAfter(TimeSpan.FromMilliseconds(100));
        var bytes=await cache.GetAsync(key,cacheCt.Token);
        if(bytes is not null && bytes.Length<=65536) {
            var value=JsonSerializer.Deserialize<ProductDto[]>(bytes);
            if(value is not null) return Results.Ok(value);
        }
    } catch(Exception ex) when(!ct.IsCancellationRequested &&
        ex is StackExchange.Redis.RedisException or OperationCanceledException or JsonException) {
        log.LogWarning("Catalog cache read unavailable: {Category}",category);
    }
    if(!await gate.Semaphore.WaitAsync(0,ct))
        return Results.Problem(statusCode:503,title:"Origin busy");
    ProductDto[] data;
    try {
        await using var db=await factory.CreateDbContextAsync(ct);
        data=await db.Catalog.AsNoTracking().TagWith("catalog.page.v1")
            .Where(x=>x.TenantId==1 && x.Category==category)
            .OrderBy(x=>x.ProductId).Take(50)
            .Select(x=>new ProductDto(x.ProductId,x.DisplayName)).ToArrayAsync(ct);
    } finally { gate.Semaphore.Release(); }
    try {
        using var cacheCt=CancellationTokenSource.CreateLinkedTokenSource(ct);
        cacheCt.CancelAfter(TimeSpan.FromMilliseconds(100));
        await cache.SetAsync(key,JsonSerializer.SerializeToUtf8Bytes(data),
            new DistributedCacheEntryOptions { AbsoluteExpirationRelativeToNow=
                TimeSpan.FromSeconds(20+Random.Shared.Next(0,11)) },cacheCt.Token);
    } catch(Exception ex) when(!ct.IsCancellationRequested &&
        ex is StackExchange.Redis.RedisException or OperationCanceledException) {
        log.LogWarning("Catalog cache fill unavailable: {Category}",category);
    }
    return Results.Ok(data);
}).RequireRateLimiting("read");
app.MapGet("/accounts/{id:int}",async Task<IResult> (int id,
    IDbContextFactory<BankDb> factory,CancellationToken ct) => {
    await using var db=await factory.CreateDbContextAsync(ct);
    var value=await db.Accounts.AsNoTracking().Where(x=>x.TenantId==1 && x.AccountId==id)
        .Select(x=>new { x.AccountId,x.BalanceMinor }).SingleOrDefaultAsync(ct);
    return value is null ? Results.NotFound() : Results.Ok(value);
}).RequireRateLimiting("read");
app.MapGet("/receipts/{id:guid}",async Task<IResult> (Guid id,TransferStore store,CancellationToken ct)=> {
    try { var receipt=await store.LookupAsync(id,ct); return receipt is null ? Results.NotFound() : Results.Ok(receipt); }
    catch(SqlException) { return Results.Problem(statusCode:503,title:"Receipt lookup unavailable"); }
}).RequireRateLimiting("read");
app.MapPost("/transfers",async Task<IResult> (Transfer command,TransferStore store,
    CancellationToken ct) => {
    if(command.RequestId==Guid.Empty || command.SourceId==command.DestinationId ||
       command.AmountMinor is <1 or >150000) return Results.BadRequest();
    try { return Results.Ok(await store.PostAsync(command,ct)); }
    catch(SqlException e) when(e.Number is 51001 or 51003 or 51004 or 51005) {
        return Results.Problem(statusCode:e.Number==51001?400:e.Number==51004?404:409,
            title:e.Number==51005?"Insufficient funds":"Transfer rejected");
    }
    catch(SqlException) {
        return Results.Problem(statusCode:503,title:"Outcome not established",
            extensions:new Dictionary<string,object?> { ["code"]="payment.outcome_unknown" });
    }
}).RequireRateLimiting("write");
app.Run(builder.Configuration["LabUrl"] ?? "http://127.0.0.1:5088");

public sealed record Transfer(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
public sealed record Receipt(Guid RequestId,bool Replayed);
public sealed record StoredReceipt(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
public sealed record ProductDto(int ProductId,string DisplayName);
public sealed class OriginGate(int permits) : IDisposable {
    public SemaphoreSlim Semaphore { get; }=new(permits,permits);
    public void Dispose()=>Semaphore.Dispose();
}
public sealed class Account {
    public int TenantId {get;set;} public int AccountId {get;set;}
    public long BalanceMinor {get;set;} public byte[] Version {get;set;}=[];
}
public sealed class CatalogRow {
    public int TenantId {get;set;} public int ProductId {get;set;}
    public int Category {get;set;} public string DisplayName {get;set;}="";
}
public sealed class BankDb(DbContextOptions<BankDb> options):DbContext(options) {
    public DbSet<Account> Accounts=>Set<Account>();
    public DbSet<CatalogRow> Catalog=>Set<CatalogRow>();
    protected override void OnModelCreating(ModelBuilder b) {
        b.Entity<Account>().ToTable("Account").HasKey(x=>new{x.TenantId,x.AccountId});
        b.Entity<Account>().Property(x=>x.Version).IsRowVersion();
        b.Entity<CatalogRow>().ToTable("Catalog").HasKey(x=>new{x.TenantId,x.ProductId});
    }
}
public sealed class TransferStore(string connection,long epoch=1) {
    public async Task<StoredReceipt?> LookupAsync(Guid id,CancellationToken ct) {
        await using var c=new SqlConnection(connection); await c.OpenAsync(ct);
        await using var cmd=new SqlCommand("SELECT SourceId,DestinationId,AmountMinor FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@id",c) { CommandTimeout=3 };
        cmd.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=id;
        await using var r=await cmd.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct) ? new StoredReceipt(id,r.GetInt32(0),r.GetInt32(1),r.GetInt64(2)) : null;
    }
    public async Task<Receipt> PostAsync(Transfer t,CancellationToken ct) {
        // Exactly one retry owner; only SQL deadlock victim is automatically retried.
        for(int attempt=1;;attempt++) {
            try { return await Execute(t,ct); }
            catch(SqlException e) when(e.Number==1205 && attempt<2) {
                await Task.Delay(Random.Shared.Next(20,81),ct);
            }
        }
    }
    private async Task<Receipt> Execute(Transfer t,CancellationToken ct) {
        await using var c=new SqlConnection(connection);
        await c.OpenAsync(ct);
        await using var cmd=new SqlCommand("dbo.PostTransfer",c) {
            CommandType=CommandType.StoredProcedure,CommandTimeout=3
        };
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        cmd.Parameters.Add("@Epoch",SqlDbType.BigInt).Value=epoch;
        cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=t.RequestId;
        cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=t.SourceId;
        cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=t.DestinationId;
        cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=t.AmountMinor;
        await using var reader=await cmd.ExecuteReaderAsync(ct);
        if(!await reader.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return new(reader.GetGuid(0),reader.GetBoolean(1));
    }
}
public partial class Program { }
```

The transfer endpoint has an attempt command timeout and bounded retry count, not a strict total deadline; production must add total budget accounting; the new receipt lookup is authoritative but absence does not prove failure. Client disconnect may prevent sending an outcome; replay original identity. Unclassified read failures currently surface as 500; add standardized error handling from Guide 12. Configure provider-specific Redis timeouts and test actual cancellation behavior. This minimal API does not enforce full payload limits or a global cross-instance retry budget. Test with `dotnet run --project Bank.Api -c Release` and curl `http://127.0.0.1:5088/catalog/5`. Only local synthetic data. HTTP client registration is consumed in Lab F.

### Lab D — Query plan and EF optimization

Use a fresh catalog fixture and measure cold application start separately from warmed database pages. Compare equivalent result rows. Do not clear production plan or buffer cache. In SSMS enable actual execution plan and run:

```sql
SET STATISTICS IO,TIME ON;
SELECT TOP(50) ProductId,DisplayName FROM dbo.Catalog
WHERE TenantId=1 AND Category=5 ORDER BY ProductId;
GO
CREATE INDEX IX_Catalog_Category ON dbo.Catalog(TenantId,Category,ProductId)
 INCLUDE(DisplayName);
GO
SELECT TOP(50) ProductId,DisplayName FROM dbo.Catalog
WHERE TenantId=1 AND Category=5 ORDER BY ProductId;
SET STATISTICS IO,TIME OFF;
```

Expected hypothesis: index aligns equality predicates and ordering, enables covered seek and avoids scanning unrelated categories; optimizer may choose differently. Verify actual plan and logical reads, elapsed/CPU, index storage and write cost. Capture before/after results and plan IDs; don't claim improvement without measurements. Compare EF tracking full entities vs no-tracking projected DTOs, but verify equivalent external fields and account for extra fields in first path. For same query shape compare compiled delegate:

```csharp
static readonly Func<BankDb,int,int,IAsyncEnumerable<ProductDto>> Compiled =
    EF.CompileAsyncQuery((BankDb db,int tenant,int category)=>
        db.Catalog.AsNoTracking().Where(x=>x.TenantId==tenant && x.Category==category)
        .OrderBy(x=>x.ProductId).Take(50)
        .Select(x=>new ProductDto(x.ProductId,x.DisplayName)));
// Consume with await foreach and WithCancellation(ct) within owned DbContext scope.
```

Run in a helper class. Do not share contexts. Benchmark after warmup. Compare sequential individual lookups vs set-based IN or TVP with equivalent results. Investigate parameter sensitivity by using skewed categories, not just uniformly seeded fixture. Query Store diagnostic:

```sql
SELECT TOP(20) q.query_id,p.plan_id,SUM(rs.count_executions) executions,
 SUM(CONVERT(float,rs.avg_duration)*rs.count_executions)/NULLIF(SUM(rs.count_executions),0) avg_us,
 SUM(CONVERT(float,rs.avg_logical_io_reads)*rs.count_executions)/NULLIF(SUM(rs.count_executions),0) avg_reads
FROM sys.query_store_query q JOIN sys.query_store_query_text qt ON q.query_text_id=qt.query_text_id
JOIN sys.query_store_plan p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval i ON i.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE qt.query_sql_text LIKE '%catalog.page.v1%' AND rs.execution_type=0
 AND i.end_time>DATEADD(hour,-1,SYSUTCDATETIME())
GROUP BY q.query_id,p.plan_id ORDER BY avg_us DESC;
```

Intervals overlapping one hour are not precisely clipped. Query Store averages are not percentiles. Use client histograms and targeted Extended Events for tails. Plan forcing is a controlled temporary mitigation, not a permanent cure; verify compatibility and rollback.

### Lab E — CPU, GC, serialization and pooling microbenchmark

Replace Bank.Bench/Program.cs. BenchmarkDotNet runs optimized isolated processes. Compare equivalent checksum for allocated and rented buffers; source-generated JSON versus regular serialization with same schema/options. Run `dotnet run -c Release --project Bank.Bench`; record distributions, allocations, runtime and hardware. Pool warmup and clear costs matter. The example uses non-sensitive data. Clearing pooled arrays has a cost; for secrets avoid shared pool where feasible.

```csharp
using System.Buffers;
using System.Text.Json;
using System.Text.Json.Serialization;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkSwitcher.FromAssembly(typeof(BufferBench).Assembly).Run(args);
[MemoryDiagnoser]
public class BufferBench {
    [Params(1024, 100000)] public int Size {get;set;}
    [Benchmark(Baseline=true)] public int Allocate()=>Fill(new byte[Size]);
    [Benchmark] public int Rent() {
        var arr=ArrayPool<byte>.Shared.Rent(Size);
        try {return Fill(arr.AsSpan(0,Size));}
        finally {ArrayPool<byte>.Shared.Return(arr);}
    }
    static int Fill(Span<byte> buffer) { buffer.Fill(42); return buffer[0]+buffer[^1]; }
}
public sealed record PaymentDto(int Id,long AmountMinor,string Currency);
[JsonSerializable(typeof(PaymentDto[]))]
internal partial class LabJsonContext:JsonSerializerContext { }
[MemoryDiagnoser]
public class JsonBench {
    readonly PaymentDto[] data=Enumerable.Range(1,100)
        .Select(i=>new PaymentDto(i,12500,"SGD")).ToArray();
    [Benchmark(Baseline=true)] public byte[] Reflection()=>JsonSerializer.SerializeToUtf8Bytes(data);
    [Benchmark] public byte[] Generated()=>JsonSerializer.SerializeToUtf8Bytes(data,LabJsonContext.Default.PaymentDtoArray);
}
```

Verify identical payload semantics outside timed region. Source generation property naming can be set explicitly if needed. Run Server GC and Workstation GC via separate builds with `<ServerGarbageCollection>true/false</ServerGarbageCollection>` or runtime environment configuration; confirm actual mode in benchmark output rather than assuming. For service profiling:

```bash
dotnet tool install -g dotnet-counters
dotnet tool install -g dotnet-trace
dotnet tool install -g dotnet-stack
dotnet tool install -g dotnet-gcdump
dotnet-counters monitor --process-id <PID> --counters System.Runtime,Microsoft.AspNetCore.Hosting
dotnet-stack report --process-id <PID>
dotnet-trace collect --process-id <PID> --profile cpu-sampling --duration 00:00:30
dotnet-gcdump collect --process-id <PID> -o lab.gcdump
```

Select supported tool versions/profiles via help; heap dumps can trigger collections and pause workloads, contain sensitive data and require restricted capture. Look for allocation rate, GC pause/heap size, ThreadPool queue length, worker count, exceptions, CPU and request rates. Compare to baseline. In a separate console app compare `await Task.Delay(50)` vs `Thread.Sleep(50)` under concurrent requests; sleep example is intentionally unsafe under load and never deploy. Stop when queue or resource ceiling reached. Do not use ThreadPool.SetMinThreads as default correction.

### Lab F — Resilience pipelines, HTTP pooling and controlled dependency failures

Create a separate disposable upstream API on loopback 5099 (`dotnet new web -n Lab.Upstream -f net10.0`). Replace Program.cs:

```csharp
var app=WebApplication.Create(args);
int attempts=0;
app.MapGet("/catalog",async (string? mode,CancellationToken ct)=> {
    var n=Interlocked.Increment(ref attempts);
    if(mode=="slow") await Task.Delay(900,ct);
    if(mode=="fail" || (mode=="intermittent" && n%2==1))
        return Results.StatusCode(503);
    return Results.Ok(new { name="Synthetic catalog", attempt=n });
});
app.Run("http://127.0.0.1:5099");
```

Add the following endpoint before `app.Run` in Bank.Api. No caller-controlled URL; only allowlisted fault modes in local development. Return safe unavailable rather than inventing successful financial state.

```csharp
app.MapGet("/upstream-demo/{mode}",async Task<IResult> (string mode,
    IHttpClientFactory factory,CancellationToken ct)=> {
    if(mode is not ("ok" or "slow" or "fail" or "intermittent")) return Results.BadRequest();
    try {
        using var budget=CancellationTokenSource.CreateLinkedTokenSource(ct);
        budget.CancelAfter(TimeSpan.FromSeconds(3));
        using var client=factory.CreateClient("catalog-upstream");
        using var response=await client.GetAsync("catalog?mode="+mode,budget.Token);
        if(!response.IsSuccessStatusCode) return Results.StatusCode(503);
        return Results.Text(await response.Content.ReadAsStringAsync(budget.Token),"application/json");
    } catch(Exception ex) when(!ct.IsCancellationRequested &&
        ex is HttpRequestException or Polly.Timeout.TimeoutRejectedException
        or Polly.CircuitBreaker.BrokenCircuitException or Polly.RateLimiting.RateLimiterRejectedException
        or OperationCanceledException) {
        return Results.Problem(statusCode:503,title:"Catalog temporarily unavailable");
    }
}).RequireRateLimiting("read");
```

Exercise sequence: run steady healthy traffic; alternate 503 and success; observe at most two attempts per logical request while breaker remains closed; sustain 503 beyond configured minimum throughput; observe fast rejection when open; restore upstream and check probes after break duration. The minimum-throughput window may not be reached with sparse calls. Measure attempt count via upstream logs/counter rather than assuming every error retries. Compare connection reuse vs intentionally new handler per call only at safe low load. Record sockets, handshake rate, connection queue time. HTTP pipeline budget does not cover unrelated database work. No payment POST is routed through this client.

Generic Polly pipeline for replay-safe read operations (standalone helper, not layered over standard HTTP handler):

```csharp
using Polly;
using Polly.Retry;
using Polly.Timeout;
var pipeline=new ResiliencePipelineBuilder()
    .AddTimeout(TimeSpan.FromSeconds(2))
    .AddRetry(new RetryStrategyOptions {
        MaxRetryAttempts=1, Delay=TimeSpan.FromMilliseconds(80),
        BackoffType=DelayBackoffType.Exponential, UseJitter=true,
        ShouldHandle=new PredicateBuilder().Handle<TransientReadException>()
            .Handle<TimeoutRejectedException>()
    })
    .AddTimeout(TimeSpan.FromMilliseconds(500)).Build();
await pipeline.ExecuteAsync(async token=> {
    await ReadOnlyOperation(token);
}, cancellationToken);
```

`TransientReadException`, `ReadOnlyOperation` and `cancellationToken` are application-provided symbols. For DI use `services.AddResiliencePipeline("catalog-read", b => ...)` and resolve through `ResiliencePipelineProvider<string>` from `Polly.Registry`; register the strategies once, reuse state across calls. Include `Microsoft.Extensions.DependencyInjection` and `Microsoft.Extensions.Resilience` package as appropriate. Never rebuild a breaker per request. For safe GETs across independent regional read replicas, evaluate `AddStandardHedgingHandler` on a separate named client with explicit routing, max hedged attempts, total deadline and circuit isolation. The default same-endpoint hedge can amplify a shared bottleneck. Require a freshness-compatible read from either replica. Measure extra work versus improvement, and disable for side-effectful or scarce requests.

### Lab G — Multi-session financial correctness and ambiguous outcomes

Use fresh fixture, run each scenario independently; reset by restoring disposable database or deleting dependent rows in FK order and resetting balances in an exclusive test setup transaction. Never reset live financial records. Same request key replay compares source, destination and amount; altered payload is rejected. Use stable GUIDs for repeatability.

```sql
-- Session A and B: run same call concurrently, exactly one new receipt.
EXEC dbo.PostTransfer 1,'11111111-1111-1111-1111-111111111111',1,2,12500;
-- Expected first: Replayed=0; other: Replayed=1. Same key changed payload must fail.
EXEC dbo.PostTransfer 1,'11111111-1111-1111-1111-111111111111',1,2,12501;
-- Fresh key, injected rollback: balances must remain unchanged from prior state.
EXEC dbo.PostTransfer 1,'22222222-2222-2222-2222-222222222222',1,2,5000,1;
```

Fresh fixture: session A executes 80,000 minor units from account 1 to 2 under key A; B concurrently executes same amount under different key B. Exactly one commits, other fails with 51005; final balances 20,000 and 130,000. Actual scheduling winner is unspecified. To force a blocking schedule, session A begins transaction and takes `UPDLOCK,HOLDLOCK` on account 1; session B starts PostTransfer; A observes B's wait from a third privileged session, then rolls back. Do not use sleep alone as proof of interleaving. Set a test deadline and always rollback blockers. For a deadlock experiment create disposable two-row scratch table, have A update row 1 and B row 2 in independent transactions, then each update other's row; use Extended Events to verify 1205. Do not introduce intentionally inconsistent lock order in payment code.

Lost acknowledgement: execute transfer successfully in SQL but discard result, call again with same key; verify replay. This simulates loss logically; real network injection must cut response after commit and verify server receipt independently, using a local fault proxy or controlled driver disconnect. If the connection breaks before outcome is known, absence of receipt at one moment does not prove rollback (in-flight transaction or stale replica). Replay against authoritative primary using same identity; no new key. Cancellation token does not prove rollback. For external rail, query provider original reference; unknown outcome is a durable pending obligation, never automatically compensate or resend with new identity.

```mermaid
sequenceDiagram
 participant C as Client
 participant A as API
 participant D as SQL primary
 C->>A: Transfer K, payload P
 A->>D: Atomic PostTransfer(K,P)
 D->>D: Commit receipt + journal + outbox
 D--xA: Response lost
 C->>A: Retry same K,P
 A->>D: PostTransfer(K,P)
 D-->>A: Existing receipt (no new effects)
 A-->>C: Original durable outcome
```

Independent reconciliation: run on quiescent snapshot or consistent isolation. Each query must return zero rows. Verify original request manifest externally, not only consistency among potentially defective records.

```sql
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.Leg)<>2 OR
 SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.SignedMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1 OR
 SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.SignedMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT a.TenantId,a.AccountId FROM dbo.Account a
LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.OpeningMinor,a.BalanceMinor
HAVING CONVERT(decimal(38,0),a.OpeningMinor)+COALESCE(SUM(CONVERT(decimal(38,0),p.SignedMinor)),0)<>a.BalanceMinor;
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId
WHERE o.EventId IS NULL;
```

Control total of tenant 1 = 150,000 minor units; necessary but insufficient. Test incorrect equal-and-opposite amounts on a clone to demonstrate manifest checks fail even when sum balances. Reconcile accepted vs completed vs unknown obligations, distinguish pending outbox publication. Never repair by arbitrary UPDATE; authorize corrective journal and preserve history.

### Lab H — Redis, bounded queues and admission failure experiments

Warm catalog by requesting all categories once. Compare direct SQL (disable cache in separate build) vs cold Redis vs warm Redis. Keep identical result and workload. Stop Redis only in disposable environment; compare origin load with gate of eight versus a small controlled baseline; verify max in-flight fallback ≤8 per process, ingress ≤16 read + 8 write. Account reads bypass origin gate but share ingress read permits. Redis failure can add lookup latency; tune timeout, breaker and stale policy. Cache errors should not reject financial write solely because Redis is down. Test cache poisoning by inserting malformed JSON under test key; parser failure should fall back; trusted ACLs and schema checks required to prevent well-formed malicious data. Never expose raw Redis commands to clients. Use `redis-cli INFO stats`, `INFO memory`, `INFO commandstats`, `SLOWLOG GET 10` on isolated Redis; slowlog may contain sensitive arguments. Measure delta hits/misses, evicted_keys, rejected_connections, memory fragmentation and latency. Single-flight example from Guide 13 reduces same-key origin loads; current sample uses gate only, not single-flight. Add HybridCache as controlled comparison; verify per-process coalescing, short L1 TTL and shared L2 expiration.

Bounded local worker queue (non-durable metrics refresh only):

```csharp
using System.Threading.Channels;
var queue=Channel.CreateBounded<int>(new BoundedChannelOptions(128) {
    FullMode=BoundedChannelFullMode.Wait, SingleWriter=true, SingleReader=false
});
// Under a shared CancellationTokenSource owned by supervisor:
// producer: await queue.Writer.WriteAsync(id,ct); complete writer in finally.
// each of 4 consumers: await foreach(var id in queue.Reader.ReadAllAsync(ct)) await Refresh(id,ct);
// supervisor: on any fault cancel siblings, TryComplete(exception), await all tasks and observe errors.
```

For HTTP admission use TryWrite/zero queue if rejecting immediately; never return 202 for a financial obligation stored only in memory. Durable processing uses SQL job/outbox store with lease/fence from Guide 15. Backpressure protects throughput but introduces waiting; track oldest age. Chaos cases: Redis unavailable, SQL pool artificially small, slow SQL lock, upstream 503, network delay, container CPU throttling, worker restart, exporter unavailable. One fault at a time first, then combinations. Hypotheses: bounded connection use, no duplicate effects, no hidden success, recovery after restoration. Stop test if any invariant violation, error budget threshold, host instability or storage ceiling. Restore resources and verify reconciliation before next experiment.

### Lab I — Automated tests and architecture constraints

Use xUnit project and a disposable schema. Set `RESILIENCE_LAB_SQL` explicitly; tests fail if missing rather than silently skip. Example integration test verifies duplicate committed receipt using real provider; isolate database per test class or fixture reset, disable parallel fixture access. Bank.Api's TransferStore hardcodes tenant 1. The following uses unique key and captures pre-state; run on fresh fixture with sufficient funds and no other clients. Test timeout is cooperative; SQL command timeout and connection timeout also configured.

```csharp
using Microsoft.Data.SqlClient;
using Xunit;
public sealed class TransferTests {
    [Fact]
    public async Task ConcurrentDuplicatesCommitOnce() {
        var cs=Environment.GetEnvironmentVariable("RESILIENCE_LAB_SQL")
            ?? throw new InvalidOperationException("Disposable lab connection required");
        using var deadline=new CancellationTokenSource(TimeSpan.FromSeconds(20));
        var ct=deadline.Token;
        async Task<long> Balance() {
            await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
            await using var cmd=new SqlCommand("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=1 AND AccountId=1",c);
            return (long)(await cmd.ExecuteScalarAsync(ct))!;
        }
        long before=await Balance();
        var key=Guid.NewGuid(); var t=new Transfer(key,1,2,100);
        var store=new TransferStore(cs);
        var r=await Task.WhenAll(store.PostAsync(t,ct),store.PostAsync(t,ct));
        Assert.All(r,x=>Assert.Equal(key,x.RequestId));
        Assert.Single(r.Where(x=>!x.Replayed));
        Assert.Equal(before-100,await Balance());
        await using var db=new SqlConnection(cs); await db.OpenAsync(ct);
        await using var count=new SqlCommand("SELECT COUNT(*) FROM dbo.Posting WHERE TenantId=1 AND RequestId=@k",db);
        count.Parameters.Add("@k",System.Data.SqlDbType.UniqueIdentifier).Value=key;
        Assert.Equal(2,(int)(await count.ExecuteScalarAsync(ct))!);
    }
}
```

This example validates local transaction idempotency, not a deterministic concurrent overlap; use barriers and lock observation for forced schedules. Add tests for exact posting legs, account B, receipt payload, outbox, rollback and competing independent keys. Use Testcontainers or dedicated isolated SQL/Redis containers per CI job; never shared production endpoints. Test HTTP pipeline with WebApplicationFactory after replacing fixed binding/configuration appropriately (Guide 18); assert safe 503, no raw SQL error, no failure injection parameter, correct duplicate replay. Use provider-specific real integration tests for rowversion, constraints and migration compatibility. Capture no-op cache outage equivalence for authorized write path.

Production project split: Bank.Domain (pure rules), Bank.Application (use cases and ports), Bank.Infrastructure (SQL, Redis, HTTP adapters), Bank.Api (composition). Architecture test below applies after split; the single-file lab deliberately does not claim this separation.

```csharp
[Fact]
public void DomainDoesNotDependOnInfrastructure() {
    var refs=typeof(Bank.Domain.Money).Assembly.GetReferencedAssemblies();
    Assert.DoesNotContain(refs,x=>x.Name!.StartsWith("Bank.Infrastructure") ||
        x.Name.StartsWith("Microsoft.EntityFrameworkCore") || x.Name.StartsWith("StackExchange.Redis"));
}
```

`Money` is a representative domain type to implement in split project. Extend with forbidden references from application to transport, cache use only in read adapters, SQL transaction ownership and single retry owner checked by review/static analysis. Tests cannot prove all runtime behaviors by assembly refs alone.

### Lab J — k6 system benchmarking and regression analysis

Use `k6 run catalog.js` against local API from appropriate isolated load host. For remote test deployment use authenticated test environment and TLS, not loopback sample exposed publicly. Constant-arrival-rate models open workload; monitor dropped_iterations because insufficient VUs or generator saturation hides offered load. Start small, increase stages only after establishing safe capacity. Record cold and warm runs, multiple independent repetitions and comparable SQL/Redis state. Example uses illustrative gates, not actual measurements.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options = {
  scenarios: { catalog: { executor:'constant-arrival-rate', rate:100,
    timeUnit:'1s', duration:'2m', preAllocatedVUs:30, maxVUs:100 } },
  thresholds: { http_req_duration:['p(95)<150','p(99)<400'],
    http_req_failed:['rate<0.01'], checks:['rate>0.99'], dropped_iterations:['count==0'] }
};
const base=__ENV.BASE_URL || 'http://127.0.0.1:5088';
export default function() {
  const category=__ITER%100;
  const r=http.get(`${base}/catalog/${category}`,{timeout:'2s',tags:{name:'catalog'}});
  check(r,{'catalog 200': x=>x.status===200,'bounded result': x=>{
    try {const rows=x.json();return Array.isArray(rows)&&rows.length===50;}catch{return false;}
  }});
}
```

For uniform workload across VUs use seeded random or scenario iteration identifier; `__ITER` creates correlated patterns initially, useful to expose hot-key effects but not uniform independent arrivals. Stress step rate 100→200→400→800 until predefined ceiling or SLO failure; spike burst with load shedding; soak 2–8h at representative rate for memory/connection leaks; recovery run steady load then remove Redis/upstream briefly and restore. Never increase without guardrails. For transfers generate fixed manifest of unique GUIDs and alternating directions with sufficient independent balances; duplicates reuse original payload; record intended effects and verify exact receipt counts after run. Avoid load testing with only two accounts unless intentionally measuring contention; generate many accounts for capacity test. Do not count business rejections as successful postings. Record p50/p95/p99, throughput, offered rate, failure distribution, retries, pool wait, SQL waits, logical reads, GC, CPU, memory, Redis hits, and reconciliation results.

### Lab extensions — distributed failure containment (execute alongside Labs C, F, G and H)

#### C.1 Two nodes, epoch changes and bounded requests

Run the API twice with the same SQL and Redis configuration, `LabUrl=http://127.0.0.1:5088 WriteEpoch=1 dotnet run --project Bank.Api --no-launch-profile` and `LabUrl=http://127.0.0.1:5089 WriteEpoch=1 dotnet run --project Bank.Api --no-launch-profile`. On macOS the environment variable assignments apply to the command; use a remote disposable SQL instance if native SQL containers are unsupported. Use a fresh request ID for each intended instruction and repeat the same JSON on both nodes. Query `GET /receipts/{id}` after disconnecting a client. A missing receipt is not proof of rollback: the original request can still be in flight. Retry only the original identity and identical payload. The SQL gate rejects all commands with obsolete epochs, including replay; receipt GET remains available independently. Restrict access in production to the authenticated original actor or authorized investigator.

```sql
-- Separate privileged operator connection; the HOLDLOCK in PostTransfer
-- keeps the shared gate lock until commit or rollback.
UPDATE dbo.WriteGate SET Enabled=0 WHERE Id=1 AND Enabled=1;
-- Verify no conflicting transactions, reconcile, then re-enable at higher epoch.
UPDATE dbo.WriteGate SET Epoch=Epoch+1,Enabled=1 WHERE Id=1 AND Enabled=0;
SELECT * FROM dbo.WriteGate;
```

Restart only node B with `WriteEpoch=2`. Node A remains live but financial writes must fail with 503. Both nodes still share a single SQL database: this demonstrates stale-process fencing, not fencing a separate old primary. An actual regional recovery requires independent non-regressing epoch allocation, storage fencing, authenticated authority and durable history verification. Do not expose gate changes through the application role. The stored procedure's epoch parameter is a trusted configuration value, never client supplied. Production must remove the default epoch and fault switch, validate positive epoch at startup and grant only necessary procedure execution. The lab read/write rate limits are per process, not global; two replicas double the configured permits. If database capacity is 32 concurrent operations, 2*(16+8)=48 potential requests already exceed it; size limits per replica or enforce a separate global admission budget. Reserve workers and deployment surge as well.

#### F.1 Retry budget and deadline propagation

The following standalone pure policy kernel is intended for a separate class library, not stacked over the existing standard HTTP handler. It uses a monotonic clock and a bounded token bucket. Initial attempts do not consume tokens. Each retry does; capacity is fixed per process. A fleet with R replicas has at most R times the budget. Integrate per dependency and use a single retry owner. No background refill task is needed.

```csharp
public sealed class RetryBudget(TimeProvider clock, double rate, int burst)
{
    private readonly object gate = new();
    private long last = clock.GetTimestamp();
    private double tokens = burst;
    public bool TrySpend()
    {
        lock (gate)
        {
            long now = clock.GetTimestamp();
            tokens = Math.Min(burst, tokens + rate * clock.GetElapsedTime(last, now).TotalSeconds);
            last = now;
            if (tokens < 1) return false;
            tokens -= 1;
            return true;
        }
    }
}
public sealed class Deadline(TimeProvider clock, TimeSpan limit)
{
    private readonly long start = clock.GetTimestamp();
    public TimeSpan Remaining => TimeSpan.FromTicks(Math.Max(0,
        (limit-clock.GetElapsedTime(start)).Ticks));
    public CancellationTokenSource Link(CancellationToken caller)
    {
        var cts = CancellationTokenSource.CreateLinkedTokenSource(caller);
        cts.CancelAfter(Remaining);
        return cts;
    }
}
```

Validate finite nonnegative rate, positive burst and a bounded nonnegative limit at composition time. For tests use Microsoft.Extensions.TimeProvider.Testing `FakeTimeProvider` with explicit advancement; the cancellation source above uses real timers, so test remaining-duration arithmetic deterministically and actual cancellation separately. The caller disposes linked sources. An expired deadline must not initiate a new attempt. Before retry check remaining > planned delay + minimum useful attempt time, then spend a token, delay with cancellation, recheck budget. For trusted internal HTTP requests propagate a clamped relative budget header or gRPC deadline, accounting for transport time conservatively; never accept a client-provided budget above server policy. Local monotonic timestamps are not comparable across machines. Do not assume an HTTP cancellation releases the server's SQL lock immediately.

```csharp
// Standalone example: use this instead of the standard handler for this client.
using Microsoft.Extensions.DependencyInjection;
using Polly;
using Polly.Retry;
using Polly.Timeout;
// In the composition root, after creating builder:
var budget = new RetryBudget(TimeProvider.System, rate: 10, burst: 20);
builder.Services.AddResiliencePipeline("safe-read", pipeline => pipeline
    .AddTimeout(TimeSpan.FromMilliseconds(700))
    .AddRetry(new RetryStrategyOptions {
        MaxRetryAttempts = 1,
        Delay = TimeSpan.FromMilliseconds(50),
        BackoffType = DelayBackoffType.Exponential,
        UseJitter = true,
        ShouldHandle = args => ValueTask.FromResult(
            !args.Context.CancellationToken.IsCancellationRequested &&
            (args.Outcome.Exception is HttpRequestException or TimeoutRejectedException) &&
            budget.TrySpend())
    })
    .AddTimeout(TimeSpan.FromMilliseconds(250)));
```

This conservative predicate spends on eligible failures even if no further attempt occurs; it is a cap, not exact accounting. Resolve named pipeline via `Polly.Registry.ResiliencePipelineProvider<string>` and execute only safe reads. Keep budget and pipeline shared across calls. A separate concurrency limiter must bound all original and retry work. For HTTP status handling prefer the standard HTTP handler or a typed pipeline with explicit result classification and disposal of abandoned responses. Verify 429 handling and Retry-After; do not treat all HTTP exceptions as transient in production (certificate or configuration failures are permanent until corrected).

#### F.2 Adaptive admission and hedging experiments

Use an AIMD teaching controller on a separate optional-read pool, not the financial command path. Feed a rolling interval of observed occupancy, dependency latency and rejection ratio. On two consecutive overloaded intervals reduce target permits to max(min, floor(current*0.7)); after five healthy intervals increase by one up to maximum. On missing telemetry keep the last known conservative limit, not unlimited capacity. A controller changes eligibility for future work; it does not cancel already accepted commands. Measure queue age, goodput, rejection, p99 and convergence under step load; compare static cap 8 vs adaptive 2–8; test simultaneous controllers on both nodes and add jitter to update intervals. Use a fixed independent hard ceiling at the resource.

For hedging, create two read-only upstream instances with independently controlled delay. First benchmark a single reused client. Then configure a separate `AddStandardHedgingHandler` client using documented routing and max hedge count; do not combine with `AddStandardResilienceHandler`. Test one slow replica, then both sharing a slow database. Measure extra attempts and losing-attempt completion, not only client latency. Disable if p99 gain disappears or dependency work exceeds budget. Never send transfers through the hedge client. See Microsoft HTTP resilience guidance for version-specific routing options.

#### H.1 Durable relay and atomic inbox

The source schema's `Outbox` records durable facts but does not send them. Extend the disposable source with a lease and a bounded retry schedule. The following claims one due record, using a stable event identity and increasing fence. `READCOMMITTEDLOCK` makes READPAST compatible with RCSI for this read. Skip locked rows is a throughput choice, not ordering guarantee. Long-lived poison messages need separate quarantine and authorized replay. No arbitrary sequence guarantee is claimed.

```sql
ALTER TABLE dbo.Outbox ADD Owner uniqueidentifier NULL,
 LeaseUntil datetime2(3) NULL, Fence bigint NOT NULL DEFAULT 0,
 Attempts int NOT NULL DEFAULT 0, DueUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME();
GO
CREATE OR ALTER PROCEDURE dbo.ClaimEvent @Owner uniqueidentifier AS
BEGIN
 SET NOCOUNT ON;
 IF @Owner IS NULL THROW 51100,'Owner required',1;
 ;WITH c AS (SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE SentUtc IS NULL AND DueUtc<=SYSUTCDATETIME()
 AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
 AND Attempts<10 ORDER BY CreatedUtc,EventId)
 UPDATE c SET Owner=@Owner,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME()),
 Fence=Fence+1,Attempts=Attempts+1 OUTPUT inserted.EventId,inserted.TenantId,
 inserted.RequestId,inserted.Fence;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkEvent @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND Owner=@Owner AND Fence=@Fence AND SentUtc IS NULL
 AND LeaseUntil>SYSUTCDATETIME();
 IF @@ROWCOUNT<>1 THROW 51101,'Lease obsolete or event already marked',1;
END;
GO
```

Use a separate database `ResilienceConsumerLab` to simulate a distinct transactional participant. The message payload includes immutable `EventId`, `TenantId`, `RequestId` and amount from the original receipt. In production authenticate producer, validate schema and complete payload; this simplified consumer counts posted transfers by storing a durable row, not re-posting money. Unique business identity also prevents a second event ID for the same transfer. Use procedure grants only.

```sql
CREATE DATABASE ResilienceConsumerLab;
GO
USE ResilienceConsumerLab;
GO
CREATE TABLE dbo.Inbox(EventId uniqueidentifier PRIMARY KEY,TenantId int NOT NULL,
 RequestId uniqueidentifier NOT NULL,AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 UNIQUE(TenantId,RequestId));
CREATE TABLE dbo.PaymentView(TenantId int NOT NULL,RequestId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),PRIMARY KEY(TenantId,RequestId));
GO
CREATE OR ALTER PROCEDURE dbo.ApplyEvent @EventId uniqueidentifier,@TenantId int,
 @RequestId uniqueidentifier,@AmountMinor bigint AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51102,'Own transaction required',1;
 IF @EventId IS NULL OR @RequestId IS NULL OR @TenantId IS NULL OR @TenantId<=0
 OR @AmountMinor IS NULL OR @AmountMinor<=0 THROW 51103,'Invalid event',1;
 BEGIN TRY
 BEGIN TRAN;
 IF EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId)
 BEGIN
 IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WHERE EventId=@EventId AND TenantId=@TenantId
 AND RequestId=@RequestId AND AmountMinor=@AmountMinor) THROW 51104,'Event identity conflict',1;
 END
 ELSE BEGIN
 INSERT dbo.Inbox VALUES(@EventId,@TenantId,@RequestId,@AmountMinor);
 INSERT dbo.PaymentView VALUES(@TenantId,@RequestId,@AmountMinor);
 END;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Manually claim an event, load its immutable receipt, invoke ApplyEvent using a separate connection, then MarkEvent only after successful consumer commit in this direct relay simulation. Repeat ApplyEvent with the same data after simulating lost ACK; one row remains. After lease expiry reclaim using another owner; old mark is rejected. A real broker adapter marks publication after broker confirmation and independently ACKs consumer delivery after local commit. The simulation conflates neither actual broker persistence nor ordering with a SQL transaction. Add a failure path that conditionally clears the current lease and sets DueUtc with jitter, quarantine when attempts exhausted, and alert on oldest pending age. These are integration exercises, not implemented automatic redrive. Retain identities for the complete replay horizon and verify no missing destination rows after drain.

#### H.2 Chaos campaign and recovery evidence

Use only a disposable environment with synthetic traffic. Before each experiment record seed, manifest, load profile, current epoch, expected steady-state SLI, maximum blast radius, fault duration and stop criteria. A single observer must be able to stop injection without the impaired service. Start with process stop; then dependency delay, asymmetric packet loss using a scoped proxy, Redis stop, SQL connection exhaustion, expired ownership, and combined zone/Redis failure. Do not alter host-wide network settings on a shared machine. Toxiproxy or Azure Chaos Studio may be used with explicitly scoped test resources; provisioning is an extension. Never run destructive failover commands in production as a lab.

| Experiment | Steady-state hypothesis | Fault | Abort criterion | Recovery evidence |
|---|---|---|---|---|
| Redis unavailable | SQL writes independent | Stop disposable Redis | Any duplicate or incorrect posting; SQL occupancy ceiling | Restore, staged warmup, receipts reconcile |
| Slow read upstream | ≤2 attempts per call | 900ms delay | In-flight ceiling exceeded | Breaker recovers, no hidden queued work |
| Lost payment response | Stable identity | Drop response after durable commit (or logical simulation) | New identity submitted | Receipt and exact two legs verified |
| Node loss | Other node serves within N-1 envelope | Stop node A | Error budget threshold exceeded | Restore health, no retry surge |
| Stale epoch | Old writer cannot commit | Disable gate then promote B | Any stale epoch effect | A rejects; B posts once |
| Relay crash | No lost durable event | Stop after consumer commit before mark | Missing or duplicate effect | Reclaim, duplicate absorbed |
| SQL unavailable | No approval without authority | Stop isolated SQL | False success | Restore, verify original identity |
| Slow consumer | Backpressure protects origin | Pause relay | Oldest age/hold exposure ceiling | Controlled drain and reconciliation |

Record fault injection timestamps using UTC and local elapsed time separately. Capture offered load and completed business effects, not just successful HTTP. Compare baseline, fault, recovery and after-state. Restore original fixture and confirm no outstanding unknown obligation before next case. If any invariant fails, stop and preserve evidence; do not repair history by destructive overwrite.

## 06 — Enterprise scenarios

| Scenario | Resilience design | Acceptance evidence |
|---|---|---|
| Internal book transfer | SQL local ACID and stable identity, no cache dependence | Exact two signed legs and receipt |
| External settlement | Durable Saga, reserve funds, stable rail reference | Verified provider result before capture/release |
| Customer portal | Optional catalog and marketing bulkheads | Correct degraded response, no stale authorization |
| Multi-tenant bank | Cell-specific budgets, whale isolation and shared-fate inventory | Failure in one cell stays within its declared blast radius |
| Zone loss | Preprovisioned N-1 compute and supported SQL HA | Goodput under surviving capacity |
| Region loss | Verified storage fencing, independent epochs, restore and reconcile | No simultaneous owner, lost history enumerated |
| Regulatory reports | Watermark, completeness manifest, deferred regeneration | Exact business-date control totals |
| Fraud provider timeout | Hold or manual review under policy | No unapproved bypass |
| Batch processing | Durable obligation queue, controlled replay | Every accepted job resolved or governed exception |
| Identity outage | Validated token policy, fail closed where required | No authorization bypass or cached revocation extension |

### End-to-end incident timeline: payment accepted, response lost, Redis down

At T0 a customer submits K. At T1 SQL commits receipt, two postings and outbox. At T2 the API connection drops before response. At T3 Redis fails, increasing catalog origin load; admission limits reject optional reads before the shared pool is exhausted. At T4 client queries K via another node. If receipt found and payload matches, return committed result; if missing or store unavailable, keep unknown status. At T5 relay publishes with stable event ID; consumer commits inbox and projection but ACK is lost. At T6 redelivery creates no second effect. At T7 reconciliation verifies original intent, exact signed legs, balance and projection. Operations does not infer successful settlement from an HTTP response or absence of a DLQ message. If this were an external payment, hold remains until definitive rail evidence. Reserve priority for status lookup and durable recovery; the simple lab shares read pool and therefore does not yet implement this full priority isolation.

### Regional incident playbook

1. Declare incident and freeze new affected financial writes if exclusive authority cannot be established. Preserve receipt and event manifests, replication positions and provider references.
2. Establish failure scope and choose documented supported failover path. Fencing old authority must be verified outside the failed database; do not trust an unreachable host to acknowledge its own demotion.
3. Quantify missing history against independently retained acknowledgements, provider statements and backups. Forced failover can lose acknowledged receipts. Assign affected request identities to review; never replay with new identity.
4. Promote only the approved replica, allocate a strictly newer epoch in independent recovery authority, verify transactional write gates, test read/status routes and exact postings. If history remains ambiguous, keep affected commands blocked.
5. Route gradually and monitor SLI, retry rates and resource occupancy. Drain durable backlog with capped capacity; avoid overwhelming restored SQL or provider.
6. Reconcile all accepted obligations. Failback requires reseed, data verification and higher epoch, not just restoring DNS. Preserve evidence and complete incident review.

Cross-reference [Guide 03](distributed-data-replication-consistency-decision-guide.md), [Guide 04](distributed-consensus-coordination-decision-guide.md), [Guide 09](distributed-service-discovery-load-balancing-api-gateway-decision-guide.md), [Backend capstone](backend-enterprise-reference-architecture-decision-guide.md) and [SQL HA/DR](sql-server-high-availability-disaster-recovery-decision-guide.md). The design is not a regulatory compliance certification.

## 07 — Performance, security and operations

### Capacity worksheet and illustrative SLOs

| Item | Example assumption | Calculation / gate |
|---|---|---|
| API goodput | 800/s peak, 4 ms CPU/request | 3.2 cores demand, ≥5 at 70% idealized target |
| SQL occupancy | 1.5 operations/request, 25 ms | 30 mean connections; measure variance and queue |
| Replica ceiling | 6 replicas plus 2 surge, 24 active SQL paths each | 192 potential active paths; validate against measured database capacity |
| Queue memory | 2,000 items × 4 KiB | 7.81 MiB payload alone; include object overhead and waiting callers |
| Retry amplification | p=.1, 3 attempts | 1.11× independent expected; 3× worst single layer |
| Tail budget | 250 ms target | admission 20 + app 30 + SQL 150 + network/serialize 50 illustrative; quantiles not additive |
| Availability | 99.9% eligible requests /30d | 10,000 bad of 10M requests |
| Financial integrity | Every accepted transfer | Zero unexplained missing, duplicate or incorrect postings |
| Dependency degraded | Catalog cache down | Bounded origin, explicit unavailable response |
| Recovery | 5m outage at 500 jobs/s | 150k backlog; drain at spare capacity |

Set latency SLI as fraction of eligible requests completing correctly under a threshold, not only p99 chart. Separate latency and availability budgets. Count dropped/rejected eligible requests, including overload, per agreed contract; exclude genuine malformed client requests only if contract says so. Report business declines separately. Example Prometheus burn alert for counters `bank_sli_total` with label `outcome="bad"` or `"good"` (illustrative instrument names, not emitted by lab):

```promql
(sum(rate(bank_sli_total{outcome="bad"}[1h])) / sum(rate(bank_sli_total[1h])) > 0.0144)
and
(sum(rate(bank_sli_total{outcome="bad"}[5m])) / sum(rate(bank_sli_total[5m])) > 0.0144)
```

Ensure initialized zero bad series, positive denominator and separate no-traffic/no-data alerts. At low traffic use counts and longer window. For real ASP.NET telemetry use built-in request duration histograms, OpenTelemetry and Guide 17. Metrics bounded by route template/status/outcome; never payment IDs or raw query values as labels. Use trace correlation and restricted audit data, never tokens, full account numbers, PII or sensitive SQL parameters in logs. Profile/dump artifacts may contain secrets. Apply RBAC, encryption, limited retention and access auditing. Secure Redis TLS/ACLs, SQL encrypted connection, managed identity where supported. Rate limiting by trusted authenticated principal (not caller-supplied tenant header); protect unauthenticated endpoints separately. Failure-injection controls must be excluded from deployed production API.

### Benchmark report template

| Measurement | Baseline | Candidate | Change | Evidence |
|---|---|---|---|---|
| Correct goodput/s | TBD | TBD | TBD | manifest/receipts |
| p50/p95/p99 ms | TBD | TBD | TBD | client histogram |
| errors/rejections/timeouts | TBD | TBD | TBD | counts by outcome |
| CPU seconds/operation | TBD | TBD | TBD | profile |
| allocated bytes/operation | TBD | TBD | TBD | BDN/runtime |
| GC pause/heap | TBD | TBD | TBD | counters |
| SQL logical reads / waits | TBD | TBD | TBD | plan/DMV delta |
| pool acquire p99 | TBD | TBD | TBD | driver metrics |
| Redis hit/eviction rates | TBD | TBD | TBD | INFO deltas |
| attempts/logical request | TBD | TBD | TBD | upstream counters |
| reconciliation discrepancies | TBD | TBD | TBD | independent verification |

Regression gate example: compare same environment, at least 3 independent repetitions with warmup excluded, same workload and data; alert if p99 worsens >10% and absolute >20 ms or goodput drops >5% while invariants unchanged. These thresholds are proposed; use noise estimates and confidence intervals, investigate rather than blindly fail noisy microbenchmarks. Report raw distributions and generator saturation. A candidate with better mean but worse tail or increased business failure is not accepted. Canary release with stable cohort, compare traffic mix, rollback triggers and schema compatibility. Preserve immutable artifact and benchmark configuration.

### Operational runbooks

| Incident | Diagnose | Immediate action | Verify recovery |
|---|---|---|---|
| p99 spike | RED, trace waterfall, offered load | Shed noncritical work, compare recent change | p99 and goodput recover, no hidden errors |
| CPU saturation | quota throttling, CPU samples | Limit CPU work; scale only if headroom | CPU/request and queue normalize |
| GC pressure | allocation/retention, heap dump under approval | Reduce allocation or revert regression | heap trend, pauses, same semantics |
| ThreadPool starvation | queue, workers, stacks | Remove blocking path or rollback | queues drain, native async verified |
| SQL pool exhaustion | acquire timing, active transactions, waits | Bound fan-out, cancel safe reads, fix leak | pool wait and active requests recover |
| SQL regression | Query Store, plan/IO, statistics | Controlled plan mitigation or rollback | comparable plan and latency |
| Redis outage | cache errors, origin demand | Enforce fallback gate, shed reads | cache recovery/warmup without surge |
| Retry storm | attempts/logical, breaker, downstream 429/503 | Reduce retry budget and admission | downstream rate and goodput normalize |
| Worker backlog | age, arrival vs capacity, dead jobs | Prioritize durable obligations, avoid overloading SQL | checkpoint, oldest age, reconciliation |
| Unknown payment | receipt and provider reference | Freeze duplicate submission, reconcile original identity | durable outcome and exact financial effects |
| Telemetry blackout | exporter queues and independent probes | Restore bounded pipeline, keep financial audit independent | freshness and no missing durable audit |

SQL incident query (privileged diagnostic connection, not application request):

```sql
SELECT session_id,status,blocking_session_id,wait_type,wait_time,cpu_time,
 total_elapsed_time,logical_reads,reads,writes,open_transaction_count
FROM sys.dm_exec_requests WHERE database_id=DB_ID('ResilienceDecisionLab')
ORDER BY total_elapsed_time DESC;
```

Wait stats cumulative; sample deltas over matched interval, never reset on shared production for a benchmark. SQL Server 2022 diagnostic DMVs may require VIEW SERVER PERFORMANCE STATE; grant only designated operators. Use Extended Events `system_health` deadlock graphs or scoped event sessions; protect captured SQL text. Separate root cause from correlation; timeline, hypothesis, evidence, contributing factors, mitigation and follow-up owner.

### Additional distributed capacity calculations

All figures below are analytical examples, not benchmark results. Use decimal network units unless indicated. Validate correlated failure assumptions and include failover, surge and maintenance in capacity planning.

| Calculation | Worked example | Engineering consequence |
|---|---|---|
| N-1 capacity | 5 nodes × 500/s; one lost → 2,000/s | At 1,800/s utilization 90%, little spare |
| Zone reserve | 3 zones × 4 nodes × 250/s; one zone lost → 2,000/s | At target 70%, admit ≤1,400/s |
| Cell blast radius | 8 equal independent cells, one lost → 12.5% tenants | Unequal placement and common dependencies change this |
| Correlated availability | shared SQL 99.9%, compute 99.99% independent → 99.89001% series | Multiple API replicas cannot remove shared SQL risk |
| Retry amplification | 3 layers × 3 total attempts each → 27 worst-case downstream calls | One retry owner |
| Expected retry | p=.2, max 3 attempts → 1+.2+.04=1.24 attempts | 1,000 original/s → 1,240 expected/s assuming independence |
| Token budget | 10 tokens/s and burst 20, 5 nodes → 50/s plus burst 100 | Scope budget per dependency and fleet |
| Full jitter | capped delay 400ms, uniform 0–400ms → mean 200ms | Spread synchronized attempts |
| Deadline | 500ms − 120ms overhead = 380ms; attempts 150+150, delay 50 → 30ms slack | Do not add third attempt |
| Tail fan-out | 20 independent dependencies each 1% slow → 1−.99^20=18.2% at least one slow | Bound fan-out |
| Simultaneous hedge | independent 5% slow each → .05²=.25% both slow | Correlation can erase improvement; extra work counts |
| Queue saturation | arrival 120/s, capacity 100/s, 1,000 free slots → 50s fill | Shed before full |
| Recovery drain | backlog 150k, capacity 800/s, arrival 500/s → 500s | Spare capacity determines recovery |
| Cache outage | 98% hit, 10k reads/s → 200 origin/s; cold outage → 10k/s | 50× amplification; cap fallback |
| Pool budget | 6 replicas + 2 surge × 24 operations = 192 potential | Set fleet envelope below measured DB limit |
| Hedge overhead | 5% of 2,000 requests/s hedged → 100 extra/s | Measure cancellation and actual service cost |
| RPO exposure | 400 accepted/s × 12s lag → ~4,800 possibly affected | Verify manifests; not exact lost count |
| RTO | detect 30s + fence 60 + restore 180 + reconcile 240 + route 30 = 540s | 9-minute illustrative recovery |
| Time error budget | 99.9% over 30d → 43.2 min | Only for time-based availability, not request SLI |
| Unresolved holds | 2 uncertain/s × 600s mean resolution × S$125 = S$150,000 | Monitor reserved exposure, not necessarily loss |
| Outbox storage | 500/s × 800 bytes × 86,400s = 34.56 GB/day raw | Include indexes, replication, retention |
| Recovery probe | 20 replicas each one probe/sec = 20/s | Jitter and bound half-open recovery |

### Distributed incident extensions

| Incident | Immediate containment | Required recovery evidence |
|---|---|---|
| Cell unavailable | Isolate cell, route only independently authorized workloads | Cell ownership and no cross-cell duplicate |
| Shared control plane outage | Freeze config changes, keep valid existing routes | Revision and credential verification |
| Regional partition | Block unsafe writes, establish independent fencing | Exclusive epoch, retained history and provider evidence |
| Breaker oscillation | Slow probes and lower admission | Stable recovery under measured load |
| DLQ growth | Quarantine poison, cap redrive, retain identity | Reason codes, reviewed remediation and idempotency |
| Cache cold restart | Staged warmup, reserve write capacity | Origin occupancy and freshness policy |
| Incorrect financial result | Halt affected write path, preserve evidence | Independent exact reconciliation and governed correction |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Corrective decision |
|---|---|---|
| Optimize without baseline | Unproven improvement | Define comparable workload |
| Average p99 across nodes | Invalid percentile | Merge distributions |
| Ignore dropped arrivals | Artificial throughput | Report offered and admitted load |
| Only benchmark successes | Survivor bias | Include timeout/error distribution |
| Measure debug build | Unrepresentative CPU | Release configuration |
| Confuse async with parallel | Resource overload | Bound dependency concurrency |
| Task.Run synchronous I/O | Worker starvation | Native async APIs |
| Sync-over-async | Blocking threads | Await through stack |
| Unbounded WhenAll | Pool exhaustion | Bounded fan-out |
| Increase threads blindly | More contention | Profile blocking |
| Force GC per request | Pause amplification | Reduce churn/retention |
| Assume server GC always wins | Memory overhead | Compare modes under quota |
| Pool every object | Retention | Measure reuse cost |
| Use pooled buffer after return | Corruption | Explicit ownership |
| Pool sensitive data carelessly | Disclosure | Clear/avoid shared pools |
| Span across await | Invalid lifetime | Memory with owner |
| New HTTP handler every request | Socket churn | Reuse handlers |
| Infinite downstream wait | Unbounded occupancy | Hierarchical deadlines |
| Share DbContext concurrently | Race/failure | Owned context per operation |
| Treat context pool as SQL pool | Mis-sizing | Separate budgets |
| Increase SQL pool during blocking | More waiters | Correct transaction bottleneck |
| Cache authoritative funds | Incorrect authorization | SQL conditional debit |
| Cache outage unrestricted fallback | Avalanche | Origin bulkhead |
| Cache unauthorized DTO | Data exposure | Authorize and scope keys |
| Ignore actual execution plans | Wrong bottleneck | Inspect actual rows and IO |
| Add indexes indiscriminately | Write amplification | Workload tradeoff |
| Retry every error | Retry storm | Classification and budget |
| Nested retries | Multiplicative load | Single retry owner |
| Retry unknown payment with new key | Double debit | Verify/replay original key |
| Hedge financial writes | Duplicated effect | Safe read-only hedge |
| Circuit per arbitrary customer | State explosion | Bounded failure domains |
| Breaker per request | No learned state | Reuse pipeline |
| Fallback with fabricated success | Incorrect business state | Explicit degradation |
| Treat cancel as rollback | Unknown outcome | Verify receipt |
| Unbounded queue | Memory/latency collapse | Bounded admission |
| Return 202 for volatile money job | Lost obligation | Durable acceptance |
| Scale API without SQL budget | Shared resource saturation | Aggregate capacity plan |
| Ignore scale-in drain | Abandoned work | Graceful/durable recovery |
| Spend SLO budget on ledger errors | Financial harm | Independent integrity gate |
| Log payloads and tokens | Sensitive exposure | Safe structured telemetry |
| Call chaos test successful without reconciliation | Hidden defects | Verify durable invariants |
| Benchmark on production funds | Risk | Isolated synthetic workload |

### Distributed anti-patterns

| Anti-pattern | Why it fails | Correction |
|---|---|---|
| Assume AZs independent | Shared control/data plane | Inventory common dependencies |
| Fail over on HTTP health alone | Healthy API may have no write authority | Verify fenced storage ownership |
| Reset epoch after restore | Old owner can become valid | Independent monotonic recovery authority |
| Retry every 503 | Unknown effects and overload | Classify and verify stable identity |
| Hedge financial commands | Concurrent side effects | Safe reads only |
| Unlimited fallback | Origin collapse | Separate bounded gate |
| Global liveness probes SQL | Restart storm | Shallow liveness and scoped readiness |
| Reopen all breakers simultaneously | Recovery herd | Jitter and bounded half-open probes |
| Treat queue depth as age | Old obligations hidden | Track oldest age and age distribution |
| Declare success from balanced sums | Wrong accounts or amounts can balance | Exact receipt and posting comparison |
| Drop accepted work to shed load | Lost obligations | Durable deferral and bounded redrive |
| Restore DNS before fencing | Split brain | Fence, verify, enable, then route |

## 09 — Testing and validation strategy

All scenarios below are proposed tests, not completed execution. Keep evidence artifacts: commit, environment, input manifest, output, expected vs actual, raw logs/metrics (redacted), reconciliation, owner and defect reference. Unit tests for pure policies; real SQL/Redis integration for provider semantics; component tests for HTTP pipeline; staging load tests for representative topology. Do not treat mocked commit as proof of financial correctness.

| ID | Scenario | Expected result |
|---|---|---|
| T01 | Boundary amount 0/1/max/max+1 | Invalid rejected; valid exactly represented |
| T02 | Same source/destination | Rejected, no effects |
| T03 | Missing account / other tenant | No cross-tenant mutation |
| T04 | Exact balance debit | Accepted, zero remaining |
| T05 | Insufficient funds | No durable financial changes |
| T06 | Concurrent duplicate request | One receipt and two postings |
| T07 | Same key changed payload | Conflict, original retained |
| T08 | Competing debits | At most affordable amount commits |
| T09 | Failure after debit | All effects rollback |
| T10 | Lost acknowledgement | Same-key replay no repeat effect |
| T11 | Real connection break around commit | Resolve from primary or replay |
| T12 | Deadlock victim | Bounded whole-operation retry |
| T13 | Lock timeout | Safe unknown/unavailable, cleanup |
| T14 | Client cancellation | No claim of definite rollback |
| T15 | Receipt reconciliation | Correct account, sign, amount, leg count |
| T16 | Balanced but wrong amount | Independent manifest catches defect |
| T17 | Missing outbox on clone | Reconciliation fails |
| T18 | Cached catalog hit | Same immutable representation |
| T19 | Redis connection failure | Bounded fallback; write unaffected |
| T20 | Redis malformed payload | Safe fallback |
| T21 | Cold cache burst | Origin permits bounded |
| T22 | Cache expiry | Refresh from origin |
| T23 | Tenant key isolation | No cross-tenant representation |
| T24 | Read limiter full | Controlled 503 |
| T25 | Write limiter full | Controlled 503, no false receipt |
| T26 | SQL pool exhaustion | Bounded wait and recovery |
| T27 | HTTP healthy | One attempt per call |
| T28 | Transient safe GET failure | Within attempt budget |
| T29 | Permanent 400/401 | No generic retry |
| T30 | Unsafe POST failure | No automatic retry by HTTP handler |
| T31 | Attempt timeout | Classified and budgeted |
| T32 | Total timeout | Bounded caller wait, observe cancellation |
| T33 | Sustained dependency failure | Breaker opens after policy conditions |
| T34 | Restored dependency | Probe and recovery |
| T35 | Hedge safe read extension | Extra attempts bounded and losers canceled |
| T36 | Bounded channel saturation | Backpressure/rejection per policy |
| T37 | Worker cancellation | Owned tasks observed, durable work recoverable |
| T38 | SQL plan before/after | Same result and measured IO |
| T39 | GC mode comparison | Same workload, recorded actual mode |
| T40 | ArrayPool benchmark | Equivalent checksum and no ownership breach |
| T41 | JSON source generation | Compatible serialization |
| T42 | Constant-arrival load | Record offered, completed, dropped, p99 |
| T43 | Stress/spike | Controlled overload, no corruption |
| T44 | Soak | No unbounded heap/pool growth |
| T45 | Recovery after outage | Backlog drains with sufficient spare capacity |
| T46 | Dependency failure plus retry storm | Admission and attempt limits hold |
| T47 | Rolling deployment surge | Aggregate connection budget respected |
| T48 | Architecture references | Domain independent after project split |
| T49 | Sensitive diagnostics | No unapproved secrets or PII |
| T50 | Telemetry outage | Financial durable state preserved |

For chaos use baseline steady state, hypothesis (e.g., Redis loss increases origin load but not beyond cap), blast radius, explicit abort thresholds, authorized observer, fault injection, restore, reconciliation, and retrospective. Exercise data restore and external reconciliation separately; Redis restart alone is not disaster recovery. Architecture testing covers dependency direction, cache-only read ports, no fire-and-forget writes, single retry policy ownership, no public fault switch, cancellation propagation and explicit authorization. Security tests include real identity integration and tenant isolation in production-like deployment, not just fixed-tenant local sample.

### Distributed verification matrix (additional proposed cases)

| Case | Experiment | Expected result |
|---|---|---|
| D01 | Two nodes replay same key | One receipt, exact two legs |
| D02 | Same key changed amount | Conflict; original intact |
| D03 | Lost HTTP response | GET original receipt, no duplicate |
| D04 | Receipt absent during in-flight request | Unknown, not definitive failure |
| D05 | Disable gate while transaction running | Wait for held gate lock; no new obsolete commit after disable |
| D06 | Old epoch after promotion | Write rejected, status remains possible |
| D07 | Redis and API restart together | Origin permits remain bounded |
| D08 | Slow upstream plus retry | ≤ configured attempts; no financial retries |
| D09 | Fake time refill budget | Burst cap and refill arithmetic |
| D10 | Expired deadline | No new attempt |
| D11 | Same event twice | One inbox and projection row |
| D12 | Same event ID changed amount | Conflict, no overwrite |
| D13 | Different event ID same business key | Unique constraint rejects duplicate |
| D14 | Relay claim expires and reclaims | Fence increases |
| D15 | Stale relay mark | Conditional update rejects |
| D16 | Crash after inbox commit | Redelivery idempotent |
| D17 | Poison event | Bounded attempts, durable review extension |
| D18 | Region outage simulation | No unverified promotion |
| D19 | Shared SQL outage across cells | Common dependency exposed |
| D20 | Restoration at full offered rate | Controlled drain, no secondary collapse |
| D21 | Hedge losing request continues | Resource occupancy accounted |
| D22 | Telemetry blackout | Durable audit remains independent |
| D23 | Authentication unavailable | Policy-defined rejection, no bypass |
| D24 | Fault injection in release build | No public fault switch |

Run architecture checks after splitting domain/application/infrastructure projects: domain references no EF, Redis, Polly or ASP.NET; commands cannot access cache adapter; infrastructure owns resilience policies; only authorized operator may update write gate. CI uses real SQL/Redis and isolated fault proxies, not EF InMemory as proof of SQL locking. Deterministic tests model the retry token bucket and state transitions; chaos tests verify actual cancellation, failure and recovery. Require reconciliation as a blocking gate even if all performance metrics improve.

## 10 — Production readiness checklist

- [ ] Approved workload profile, eligible-request definitions and SLOs.
- [ ] Financial invariants independently documented and tested.
- [ ] Baseline p50/p95/p99, throughput and goodput measured.
- [ ] Offered load, dropped iterations and rejection counts recorded.
- [ ] Runtime version, hardware, quotas and GC mode captured.
- [ ] CPU and allocation profiles reviewed on representative workloads.
- [ ] Managed/unmanaged memory and pool ownership reviewed.
- [ ] No blocking sync-over-async or unbounded fan-out.
- [ ] Bounded queue capacity and age policies approved.
- [ ] HTTP handler/connection lifetime configured and tested.
- [ ] SQL pool and context pool budgets distinguished.
- [ ] Aggregate connection ceiling includes surge and workers.
- [ ] Query plans, indexes and write costs verified.
- [ ] Cache eligibility, tenant keys and freshness approved.
- [ ] Cache fallback origin limit tested under outage.
- [ ] Financial decisions bypass stale derived state.
- [ ] Rate limiting uses trusted identity and bounded dimensions.
- [ ] Load shedding and Retry-After contract documented.
- [ ] Critical and discretionary workload bulkheads tested.
- [ ] Retryable failures classified by operation.
- [ ] Retry owner and total attempt/deadline budget agreed.
- [ ] Exponential backoff and jitter verified.
- [ ] Breaker thresholds tested under low/high traffic.
- [ ] Hedging restricted to approved safe reads.
- [ ] Timeout and cancellation semantics documented.
- [ ] Fallback never fabricates payment or authorization success.
- [ ] Durable idempotency and unknown outcome recovery verified.
- [ ] Atomic transaction and outbox correctness tested.
- [ ] Independent financial reconciliation passes.
- [ ] Scale-up/down, readiness and graceful drain tested.
- [ ] Autoscaling limits protect shared dependencies.
- [ ] SLI metrics and burn-rate alert rules validated.
- [ ] Diagnostic cardinality, privacy and access reviewed.
- [ ] Load, stress, soak and fault experiments pass.
- [ ] Performance regression evidence and release gates approved.
- [ ] Canary rollback and compatibility plan rehearsed.
- [ ] Operational runbooks, owners and escalation paths assigned.
- [ ] Production credentials, TLS and least privilege configured.
- [ ] Fault injection and test-only authentication absent from production.
- [ ] Runtime verification evidence attached; no inferred pass results.

### Additional distributed release gates

- [ ] Failure domains include shared identity, DNS, control plane and storage.
- [ ] Static N-1 capacity verified under realistic demand and deployment surge.
- [ ] Per-cell limits reserve financial recovery capacity.
- [ ] Every retry has a single owner and bounded total budget.
- [ ] Hedging is limited to approved freshness-compatible reads.
- [ ] Dependency cancellation behavior tested, including detached work.
- [ ] Outbox lease expiry and stale fencing tested with two workers.
- [ ] Inbox retention covers backup restore and replay horizon.
- [ ] No stale cache state can authorize financial commands.
- [ ] Old authority independently fenced before regional promotion.
- [ ] Recovery epoch cannot regress across restored backups.
- [ ] RPO exposure assessed against external acknowledgement evidence.
- [ ] Failback is controlled higher-epoch migration.
- [ ] Chaos stop criteria and rollback owner rehearsed.
- [ ] Exact financial reconciliation passes before incident closure.

## 11 — Architecture Decision Record (ADR-DS-010)

**Status:** Proposed; requires architecture, finance, security and operations approval. **Context:** Multi-node banking service must preserve financial invariants during partial and correlated failures while providing approved degraded reads and timely recovery. Existing backend guide provides local performance and transaction patterns; distributed topology expands the failure model.

**Decision:** Start with isolated deployment stamps where ownership and scale justify them; reserve static N-1 capacity. Adopt bounded per-workload admission and dependency bulkheads, one retry owner, end-to-end deadlines and reusable resilience pipelines. Use Redis only for derived representations/advisory coordination. Retain one authoritative financial write owner per invariant boundary; gate writes transactionally with epoch and stable request identity. External settlement uses durable Saga, original provider identity and reconciliation. Reliable integration uses outbox/inbox. Regional promotion requires independent fencing, recovery evidence and non-regressing epochs. Read-only hedging is opt-in after measured cost/benefit.

**Alternatives rejected:** unlimited retries (amplification), unconditional stale fallback (incorrect decisions), shared pools without quotas (cascades), active-active writes to the same unprotected balance (overspend), custom consensus (unproven safety), automated failover from API health alone (split brain), synchronous remote calls inside financial SQL transaction (locks and uncertain external effects).

**Consequences:** Some commands become unavailable during partition; spare capacity increases cost; durable recovery and reconciliation add storage/operational work; admission rejects optional reads under stress. Explicit ownership and evidence reduce ambiguity and duplicate obligations. Measure correct goodput, tail latency, backlog age, unknown outcome duration, reconciliation, recovery time and lost-history exposure. Revisit after capacity, topology, provider semantics or regulatory policy changes. No SLA is inferred from analytical models.

**Reusable ADR template:** context and invariants; fault model and assumed shared dependencies; alternatives; decision and consistency boundaries; retry/deadline/resource budgets; security; consequences; SLO/RPO/RTO; validation evidence; recovery owner; review date and rollback conditions.

## 12 — Official references and further reading

Current web research checked the .NET HTTP resilience, Azure bulkhead, deployment stamp, throttling and SQL Server AG failover documentation. Other references are carried forward or provided as starting points. Not all links or package patch versions were live validated. Baseline deliberately .NET 10 rather than preview runtime. Check selected package/API versions before executing.

| Ref | Official documentation |
|---|---|
| R01 | [Debug ThreadPool starvation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation) |
| R02 | [Garbage collection and performance](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/performance) |
| R03 | [Workstation and server GC](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/workstation-server-gc) |
| R04 | [GC runtime configuration](https://learn.microsoft.com/en-us/dotnet/core/runtime-config/garbage-collector) |
| R05 | [EF Core advanced performance topics](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics) |
| R06 | [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying) |
| R07 | [.NET HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience) |
| R08 | [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0) |
| R09 | [Test HTTP resilience with Dev Proxy](https://learn.microsoft.com/en-us/microsoft-cloud/dev/dev-proxy/how-to/test-dotnet-http-resilience) |
| R10 | [.NET resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/) |
| R11 | [HttpClient guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines) |
| R12 | [IHttpClientFactory](https://learn.microsoft.com/en-us/dotnet/core/extensions/httpclient-factory) |
| R13 | [SQL Server connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling) |
| R14 | [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) |
| R15 | [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions) |
| R16 | [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency) |
| R17 | [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store) |
| R18 | [SQL execution plans](https://learn.microsoft.com/en-us/sql/relational-databases/performance/execution-plans) |
| R19 | [SQL deadlocks](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide) |
| R20 | [ASP.NET Core best practices](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/best-practices?view=aspnetcore-10.0) |
| R21 | [ArrayPool API](https://learn.microsoft.com/en-us/dotnet/api/system.buffers.arraypool-1) |
| R22 | [Memory and Span usage guidelines](https://learn.microsoft.com/en-us/dotnet/standard/memory-and-spans/memory-t-usage-guidelines) |
| R23 | [Object reuse with ObjectPool](https://learn.microsoft.com/en-us/aspnet/core/performance/objectpool?view=aspnetcore-10.0) |
| R24 | [System.Text.Json source generation](https://learn.microsoft.com/en-us/dotnet/standard/serialization/system-text-json/source-generation) |
| R25 | [.NET Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels) |
| R26 | [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters) |
| R27 | [dotnet-trace](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-trace) |
| R28 | [dotnet-gcdump](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-gcdump) |
| R29 | [Cache-aside pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cache-aside) |
| R30 | [Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead) |
| R31 | [Circuit breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker) |
| R32 | [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry) |
| R33 | [Queue-based load leveling](https://learn.microsoft.com/en-us/azure/architecture/patterns/queue-based-load-leveling) |
| R34 | [Azure Well-Architected performance efficiency](https://learn.microsoft.com/en-us/azure/well-architected/performance-efficiency/) |
| R35 | [Azure Well-Architected reliability](https://learn.microsoft.com/en-us/azure/well-architected/reliability/) |
| R36 | [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) |
| R37 | [Polly documentation](https://www.pollydocs.org/) |
| R38 | [BenchmarkDotNet](https://benchmarkdotnet.org/) |
| R39 | [k6 documentation](https://grafana.com/docs/k6/latest/) |
| R40 | [Redis documentation](https://redis.io/docs/latest/) |
| R41 | [Google SRE workbook: alerting on SLOs](https://sre.google/workbook/alerting-on-slos/) |

| R42 | [Azure deployment stamps](https://learn.microsoft.com/en-us/azure/architecture/patterns/deployment-stamp) |
| R43 | [Azure throttling](https://learn.microsoft.com/en-us/azure/architecture/patterns/throttling) |
| R44 | [Self-preservation and self-healing](https://learn.microsoft.com/en-us/azure/well-architected/reliability/self-preservation) |
| R45 | [Reliability targets](https://learn.microsoft.com/en-us/azure/well-architected/reliability/metrics) |
| R46 | [AG failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups) |
| R47 | [Forced AG failover](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/perform-a-forced-manual-failover-of-an-availability-group-sql-server) |
| R48 | [Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga) |
| R49 | [Compensating transaction](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction) |
| R50 | [Azure Chaos Studio](https://learn.microsoft.com/en-us/azure/chaos-studio/chaos-studio-overview) |
| R51 | [Google SRE: cascading failures](https://sre.google/sre-book/addressing-cascading-failures/) |
| R52 | [AWS Builders Library: timeouts, retries and backoff with jitter](https://aws.amazon.com/builders-library/timeouts-retries-and-backoff-with-jitter/) |
| R53 | [AWS Builders Library: static stability](https://aws.amazon.com/builders-library/static-stability-using-availability-zones/) |
| R54 | [Polly resilience strategies](https://www.pollydocs.org/strategies/index.html) |
| R55 | [Toxiproxy](https://github.com/Shopify/toxiproxy) |
| R56 | [Kubernetes probes](https://kubernetes.io/docs/concepts/configuration/liveness-readiness-startup-probes/) |
| R57 | [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/) |
| R58 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) |

**Validation and limitations:** structural checks only; no .NET SDK, Docker or sqlcmd in authoring environment. No compilation, live SQL/Redis, Mermaid rendering, broker, actual regional failover, chaos or benchmarks executed. The core is adapted from Backend Guide 19; new epoch guard, receipt lookup, retry-budget kernel and SQL inbox/relay exercises are unexecuted. Fixed tenant, loopback-only unauthenticated sample, simplified internal transfer, success-only receipts, per-process limiters and one authoritative SQL database. Production auth, global admission, priority isolation, actual broker adapters, independent recovery authority, automatic redrive, real external settlement and full accounting require implementation. The test suite includes proposed scenarios and standalone snippets, not a complete deployable repository. Exact packages and image digests must be pinned and verified. All numerical results are illustrative calculations. Selected current Microsoft docs checked; remaining URLs are further reading, not all individually verified.
