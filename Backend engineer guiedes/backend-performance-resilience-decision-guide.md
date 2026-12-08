# Backend Engineering Handbook — Guide 19
# Performance & Resilience Decision Guide

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis | **Scope:** enterprise backend services and synthetic banking workloads.

Read alongside [Guide 07 — Data Access](backend-application-data-access-patterns-decision-guide.md), [Guide 08 — Transactions](backend-application-transaction-management-decision-guide.md), [Guide 12 — Errors](backend-exception-handling-error-contracts-decision-guide.md), [Guide 13 — Caching](backend-application-caching-strategy-decision-guide.md), [Guide 14 — Concurrency](backend-concurrency-asynchronous-programming-decision-guide.md), [Guide 17 — Observability](backend-application-observability-decision-guide.md) and [Guide 18 — Testing](backend-software-testing-strategy-decision-guide.md).

**Non-negotiable:** optimize only against equivalent business semantics. A faster double debit, stale authorization, lost journal or falsely successful payment is a defect. All capacities and targets below are examples, not measured results or approved banking policy. Labs are isolated educational implementations; no real funds or production identities. Runtime execution and diagram rendering were not performed.

## 01 — Core principles and mental models

Performance is the ability to meet workload-specific latency, throughput and resource objectives. Resilience is the ability to preserve acceptable service and correct durable outcomes through faults, overload and recovery. Availability is an outcome, not a synonym for either. Define eligible requests, workload mix, dataset, arrival pattern, concurrency, dependency health, financial invariants and recovery requirements before choosing a technique.

| Quantity | Definition | Engineering interpretation |
|---|---|---|
| Latency | Time from a defined start to completion | Include queueing and retries in client-observed duration |
| Throughput | Completed work per second | Distinguish successful business effects from HTTP attempts |
| Offered load | Arrivals per second | Can exceed completion capacity |
| Goodput | Useful correct completed work per second | Exclude duplicate effects and invalid success |
| Saturation | Work waiting for constrained resource | Rising queue age often precedes failure |
| Utilization | Busy capacity / available capacity | CPU percentage without quota context is misleading |
| p50/p95/p99 | Quantiles of observed latency distribution | p99 of 100 ms means roughly 99% of observations at or below 100 ms |
| Tail latency | Slow end of distribution | May dominate fan-out and user experience |
| RTO/RPO | Recovery time / acceptable data loss objectives | Not automatically satisfied by HTTP retry or autoscaling |

**Measurement loop:** establish hypothesis → reproduce baseline → locate bottleneck → change one mechanism → verify correctness → compare distributions → deploy progressively → observe and roll back if necessary.

```mermaid
flowchart LR
 A[Business SLO and invariants] --> B[Controlled baseline]
 B --> C[Profile bottleneck]
 C --> D[One targeted change]
 D --> E[Correctness and load tests]
 E --> F{Improvement without regression?}
 F -->|Yes| G[Canary and monitor]
 F -->|No| C
 G --> A
```

### Latency decomposition and distributions

Client elapsed = admission + queue wait + execution + dependency critical path + serialization + transport + retry delays. Concurrent spans overlap, so summing all dependency spans overcounts elapsed time. Measure client and server separately. A mean of 20 ms can conceal 1% of calls taking 1 second. Do not average percentiles across instances; merge compatible histograms or compute from representative raw observations. Report count, errors, dropped arrivals, warmup and timeouts; excluding failed requests creates survivor bias. Histogram quantiles are estimates dependent on bucket boundaries.

For independent parallel calls, probability all n finish by t is F(t)^n. With ten dependencies each 99% likely to finish within 100 ms, only 0.99^10 = 90.44% of requests meet that bound. Correlated dependencies invalidate independence and can worsen tail behavior. Prefer fewer round trips and fewer fan-out edges over blind parallelism.

### Worked capacity mathematics

| Model | Formula | Example and interpretation |
|---|---|---|
| Little's Law | L = λW | 800 requests/s × 0.150 s = 120 mean in-flight requests in stable system |
| CPU demand | λ × CPU seconds/request | 800 × 0.004 = 3.2 cores; 5 cores at target 70% ignoring overhead |
| Connection occupancy | λ × calls/request × occupancy | 800 × 1.5 × .025 = 30 connections on average |
| Amdahl | 1 / ((1-P)+P/N) | P=.8, N=8 gives 3.33× ideal speedup, 41.7% efficiency |
| M/M/1 utilization | ρ=λ/μ | λ=90/s, μ=100/s gives 90% |
| M/M/1 response | W=1/(μ-λ) | 100 ms including service; at 50/s it is 20 ms |
| M/M/1 queue | Wq=ρ/(μ-λ) | 90 ms at 90% utilization |
| Backlog drainage | B/(μ-λ) | 150,000 jobs / (750-500)/s = 600 s |

Little's Law applies to consistent boundaries and stable long-run averages, not instantaneous thread count. M/M/1 assumes Poisson arrivals, exponential independent service, one server and infinite waiting room; actual pools, lock contention, bursts and finite queues require measurement or a richer simulation. At λ≥μ there is no stable infinite-queue steady state. Finite queues must reject, wait or durably defer. For M/M/1, p99 system time = -ln(.01)/(μ-λ), about 460.5 ms in the example; do not treat as a production forecast.

## 02 — Architecture and internal mechanisms

### 2.1 Runtime execution and profiling

CPU time is scheduled execution, elapsed time includes waits. Compare per-core saturation, container CPU quota/throttling, run queue, ThreadPool queue, GC pauses, allocation rate and dependency latency. An async I/O method releases the worker during incomplete asynchronous waits, not the database connection necessarily. Task.Run around synchronous I/O consumes another worker; it does not make I/O nonblocking. Avoid sync-over-async, unbounded Task.WhenAll, excessive context switching and lock contention. Use native async APIs, cancellation, and bounded CPU or I/O concurrency. See Microsoft ThreadPool starvation guidance [R01].

```mermaid
flowchart TD
 A[High p99] --> B{CPU near quota?}
 B -->|Yes| C[CPU sample profile and throttling]
 B -->|No| D{ThreadPool queue growing?}
 D -->|Yes| E[Stacks: blocking or sync over async]
 D -->|No| F[Dependency spans and connection waits]
 C --> G[Check allocation and GC]
 E --> G
 F --> H[SQL waits and actual plans / Redis / HTTP]
 G --> I[Targeted remediation and re-test]
 H --> I
```

### 2.2 Managed memory and garbage collection

Objects usually start in generation 0, survivors can promote through generation 1 and 2; large allocations (normally >=85,000 bytes) use the LOH, and explicitly pinned allocations may use the POH. GC reclaims unreachable managed objects, not arbitrary unmanaged resources. Roots include static fields, stacks and handles. Memory leak diagnosis distinguishes retained objects, allocation churn, unmanaged memory, pool retention, fragmentation, working set and committed heap. Dispose native handles, streams and connections deterministically; disposal is not immediate GC. Avoid forcing GC in request paths.

| Mode | Characteristics | Decision |
|---|---|---|
| Workstation GC | Typically fewer GC resources, designed for responsiveness | Small processes / constrained deployments; measure |
| Server GC | Multiple heaps and GC threads subject to runtime configuration | High-throughput backend candidate; measure memory/CPU tradeoff |
| Background GC | Concurrent portions of generation 2 collection | Still has pauses; not a hard real-time guarantee |

.NET 10 heap behavior depends on runtime configuration and environment, including processor and memory limits. Do not assume one heap per physical core. Record `GCSettings.IsServerGC`, actual heap count and container limits. Compare GC modes with identical workloads and resource limits [R02–R04].

Allocation rate = requests/s × bytes/request. At 2,000/s and 48 KiB/request, ~93.75 MiB/s. Reducing to 12 KiB yields ~23.44 MiB/s. This does not directly predict pause duration or retained memory. Optimize unnecessary DTO materialization, string concatenation, boxing, closures, large buffers and repeated encoding only after profiling.

`ArrayPool<T>.Shared.Rent(n)` may return a larger array; use only the intended slice, never use after return, return in finally, clear sensitive data (prefer avoiding shared pooling of secrets altogether). `Span<T>` is a bounded ref struct view, not an owning buffer; cannot survive an await boundary. `Memory<T>` can cross asynchronous boundaries but ownership must remain valid. `ObjectPool<T>` reduces repeated construction for suitable resettable objects, not necessarily total memory; it limits retained objects rather than total allocations. Never share DbContext or mutable pooled buffers concurrently. JSON source generation can reduce metadata/reflection overhead; streaming can reduce materialization but extends resource lifetime. Compression saves network bytes at CPU cost and can present side-channel risks for secret-bearing responses.

### 2.3 Dependency paths and pools

```mermaid
flowchart LR
 A[Client] --> B[Admission limiter]
 B --> C[API worker]
 C --> D[Read cache Redis]
 C --> E[SQL connection bulkhead]
 C --> F[HTTP resilience pipeline]
 E --> G[SQL pool]
 G --> H[SQL transactions and queries]
 F --> I[HTTP handler pool]
 I --> J[External dependency]
 H --> K[Durable receipt and outbox]
```

HTTP: reuse connections through IHttpClientFactory or a long-lived HttpClient with appropriate SocketsHttpHandler.PooledConnectionLifetime. Factory creates clients while pooling handlers; don't capture typed clients in singleton indefinitely if handler rotation is needed. DNS changes require connection renewal; avoid creating/discarding independent handlers per call. HTTP/2 multiplexing is subject to peer stream limits and flow control; connection count is not request count. Set bounded MaxConnectionsPerServer as appropriate, response size limits, streaming timeouts and cancellation. TLS handshake, DNS, retransmits, serialization and bandwidth affect latency. Do not disable certificate validation for performance.

SQL: SqlClient pools by exact connection configuration and other identity/transaction factors; context pooling is orthogonal to connection pooling [R05]. Open late, dispose early, avoid holding connections over external calls. Max Pool Size is per pool per process, not global capacity. 8 replicas × 2 pools × 50 = up to 800 pooled connections, not a safe target by itself. Reserve operational headroom. A pool acquisition timeout may indicate leaks or slow SQL, not a need for a larger pool. Separate reporting and payment concurrency budgets.

EF Core: project required columns, AsNoTracking for read-only, use bounded pages/keyset pagination, avoid N+1 and cartesian explosion, inspect generated SQL and execution plans. Split queries trade round trips and possible consistency differences for lower duplication; use appropriate isolation if a consistent snapshot matters. Compiled queries reduce expression processing, not database I/O. Context pooling requires explicit tenant-state reset strategy; no concurrent DbContext use. Prefer set-based DML where appropriate but understand tracking and concurrency-token semantics [R05–R06]. SQL tuning starts with actual vs estimated rows, scans/seeks, logical reads, spills, lookups, wait types and blocking, not cost percentage alone. Query Store aggregates historical execution statistics, not individual distributed traces.

Redis: use derived data only, bounded TTL and memory, tenant-scoped keys, explicit freshness and stampede protection. On failure, limit fallback load rather than forwarding every miss to SQL. Cached available funds must never authorize a debit. See Guide 13 for stale-fill and outbox invalidation. Redis asynchronous replication can lose recent cache writes on failover; do not treat a lease or cache as a financial authority.

### 2.4 Overload and resilience

```mermaid
flowchart TD
 A[Offered load] --> B{Admission budget available?}
 B -->|No| C[429 or 503 / durable deferral]
 B -->|Yes| D[Bounded dependency bulkhead]
 D --> E{Circuit permits?}
 E -->|No| F[Approved degraded read or unavailable]
 E -->|Yes| G[Attempt timeout]
 G --> H{Result classification}
 H -->|Success| I[Return]
 H -->|Replay safe transient and budget remains| J[Jittered retry]
 J --> E
 H -->|Unknown financial effect| K[Verify receipt or reconcile]
 H -->|Permanent / budget spent| L[Safe error]
```

Rate limiting bounds arrivals (fixed/sliding window or token bucket); concurrency limiting bounds simultaneous work; backpressure slows producer, load shedding rejects excess, throttling can mean either delay or reject and should be explicit. Bulkheads separate failure domains and resource budgets. Use bounded waiting queues; waiting requests also consume memory. Distinguish client quota 429 from service overload 503; Retry-After only when meaningful. Per-instance limiters are not global quotas. Token buckets allow bursts up to capacity, replenish at rate r, and require partition keys bounded against cardinality abuse. Separate critical payment and discretionary reporting budgets; shared SQL still needs aggregate capacity limits.

Retry only classified transient failures of replay-safe operations. Retry full local transaction after deadlock victim rollback; do not retry only last statement. Timeout is a waiting boundary, not proof of rollback. Retry budget counts attempts across layers, caps concurrent retries and overall deadline; use exponential backoff with jitter. A full-jitter delay is Uniform(0,min(cap,base×2^n)). Honor reasonable Retry-After within the remaining deadline. Avoid retrying permanent authorization/validation errors or unknown external writes without provider-supported idempotency and verification. 3 layers with 3 attempts each can generate 27 downstream attempts. At independent failure probability .1 and max 3 attempts, expected attempts =1+.1+.01=1.11; a correlated outage can reach 3. Retry amplification worsens saturation and can trigger cascading failure.

Circuit breaker closed permits calls; open rejects; half-open admits controlled probes. Failure-ratio, minimum throughput, sampling window and break duration must be tuned. It is not a retry mechanism and does not establish outcome certainty. Scope by dependency/failure domain, avoid one global breaker and unbounded per-customer breakers. Timeouts: connect, attempt, total operation, queue wait, response-body and downstream deadline are distinct; cancellation is cooperative. Hedging starts redundant attempts to reduce tails; use only safe reads, independent targets, cancellation and budget; never duplicate financial writes. Fallback is approved alternative semantics (stale catalog with timestamp), not invented financial success. Never degrade authorization, screening, ledger integrity or audit controls silently.

```mermaid
stateDiagram-v2
 [*] --> Closed
 Closed --> Open: failure threshold and minimum throughput
 Open --> HalfOpen: break duration elapsed
 HalfOpen --> Closed: successful probe
 HalfOpen --> Open: failed probe
```

Polly v8 resilience pipelines compose strategies. Microsoft.Extensions.Resilience integrates generic pipelines with DI; Microsoft.Extensions.Http.Resilience adds HTTP-specific retry classification and standard handlers. The standard handler is ordered outer-to-inner: rate limiter, total timeout, retry, circuit breaker, attempt timeout. Do not stack standard handlers or generic retries unknowingly. Configure unsafe methods explicitly [R07]. Hedging is an alternative handler, not an additional layer for all traffic. In ResponseHeadersRead mode, handle body reading under a separate bounded deadline; handlers alone do not necessarily cover full consumption.

### 2.5 Scaling and reliability

Vertical scaling adds resource to one node; horizontal scaling adds replicas, but shared SQL locks, hot partitions, log flush and external quotas can limit gains. Scale stateless API independently from workers. Autoscaling uses sustained concurrency/queue age, CPU, throughput or demand signals, with cooldown, min/max capacity, startup readiness and scale-in drain. Lagging metrics cannot respond instantly to bursts; maintain headroom and admission control. Avoid increasing workers when the database is saturated. Protect connection budget across max replicas and rolling deployments (surge).

SLI measures actual eligible good events; SLO is target over window; SLA is contractual commitment. Example 99.9% over 30 days permits 0.1% bad eligible requests: at 10 million requests, 10,000 bad. Time-based 30-day allowance 43.2 minutes is different from request-based budget. Burn rate = observed bad fraction / (1-SLO). 1.44% errors gives 14.4× at 99.9%, consumes 2% of fresh 30-day budget in one hour assuming constant traffic. Page on both 1h and 5m windows >14.4×; also 6h and 30m >6×; tune and handle low traffic/no data. Financial discrepancies are independent zero-tolerance alerts, not spendable error budget. See Guide 17.

## 03 — Capability comparison matrices

| Choice | Benefits | Trade-off | Evidence |
|---|---|---|---|
| Native async I/O | Less blocked worker occupancy | More concurrent outstanding dependency work | Queue, connections, p99 |
| CPU parallelism | Shorter independent compute | CPU quotas and synchronization | Speedup, CPU/request |
| Span/Memory | Reduced copies | Lifetime complexity | Allocation profile |
| ArrayPool/ObjectPool | Reuse costly storage | Retained memory, ownership risk | Allocations and heap retention |
| Source-generated JSON | Lower metadata costs | Contract/configuration compatibility | Equivalent bytes, CPU |
| EF projection/index | Reduced I/O and materialization | Index write cost | Actual plan, writes, reads |
| Compiled EF query | Lower client overhead | Restricted query shape | CPU/allocations |
| Redis cache | Lower origin demand | Stale data and failover | Hit/miss p99 and correctness |
| Rate limiter | Admission control | Rejections | Offered vs admitted load |
| Concurrency limiter | Protect dependency occupancy | Queue wait or rejection | Active permits, queue age |
| Retry | Transient recovery | Amplification | Attempts per logical request |
| Breaker | Fail fast during outage | False opens, recovery probes | State transitions, dependency rate |
| Hedge | Lower safe-read tail | Duplicate resource demand | p99 vs extra attempts |
| Fallback | Preserve partial functionality | Explicitly reduced freshness/features | Degraded outcome metrics |

| Workload | Optimize first | Avoid |
|---|---|---|
| Payment posting | Short atomic SQL, indexes, receipt | Cache authorization, blind retry |
| Account display | Projection, approved freshness | Returning stale as current |
| Risk CPU analysis | Profile, bounded parallelism | Task.Run for each request without budget |
| Statement export | Streaming or durable batch | Large in-memory response |
| EOD settlement | Durable queue, per-item checkpoint | Dropped in-memory jobs |
| External rail | Durable intent, provider reference, reconciliation | Hedged POST or new key after timeout |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Performance problem] --> B{Correctness baseline established?}
 B -->|No| C[Define invariants and tests]
 B -->|Yes| D{Dominant bottleneck?}
 D -->|CPU| E[Profile hot methods and serialization]
 D -->|GC| F[Allocation and retention profile]
 D -->|SQL| G[Plans locks round trips indexes]
 D -->|Network| H[Connection reuse and payload reduction]
 D -->|Overload| I[Bound admission and isolate dependencies]
 E --> J[Measure equivalent workload]
 F --> J
 G --> J
 H --> J
 I --> J
```

```mermaid
flowchart TD
 A[Operation failed] --> B{Durable outcome known?}
 B -->|Unknown| C[Verify durable receipt or external status]
 B -->|Known committed| D[Return original outcome]
 B -->|Known no effect| E{Transient and replay safe?}
 E -->|No| F[Business rejection or escalate]
 E -->|Yes| G{Deadline and retry budget remain?}
 G -->|Yes| H[Bounded retry same identity]
 G -->|No| I[Controlled unavailable or durable deferral]
 C -->|Still unknown| J[Pending reconciliation]
```

Selection record: workload/SLO; invariant; bottleneck evidence; alternatives; resource budget; expected improvement; downside; failure mode; test plan; rollout/rollback owner. Reject optimization proposals that change semantics or move unbounded work to another tier. For resilience choose operation-specific semantics before selecting Polly strategies.

## 05 — Practical implementation examples and laboratories

### Lab A — Reproducible environment and workload contract

Use a disposable SQL Server 2022 instance, Redis on loopback, .NET 10 SDK, k6 and a separate load-generator machine for representative runs. Pin exact package patches and image digests in the real repository, record `dotnet --info`, SQL build/CU, Redis version, CPU quota, memory, connection string options, GC mode, OS and commit SHA. The example commands select package major versions; resolve compatible versions and commit the lock file before benchmarking. Never use production data or run stress tests against shared services.

```bash
dotnet new sln -n PerfDecisionLab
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
CREATE DATABASE PerfDecisionLab;
GO
ALTER DATABASE PerfDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE PerfDecisionLab SET QUERY_STORE = ON;
GO
USE PerfDecisionLab;
GO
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
 @DestinationId int,@AmountMinor bigint,@InjectFailure bit=0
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

The request lock serializes identical identities; sorted account locks reduce (not eliminate) deadlocks. Receipt, postings, balances and outbox commit together. The conditional debit protects funds even under concurrent requests. The cap prevents oversized requests but bigint destination overflow still throws and rolls back. Success receipts only: a previously rejected request may succeed later; durable terminal rejection policy is a separate product requirement. Never pass fault-injection switch from public API. This lab models internal transfer only, not a full general ledger, holds, FX, authorization or external settlement. Outbox relay is a design extension, see Guides 08/15.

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
    o.Configuration = redis; o.InstanceName = "perf-lab:v1:";
});
builder.Services.AddSingleton(new OriginGate(8));
builder.Services.AddSingleton(new TransferStore(sql));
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
app.Run("http://127.0.0.1:5088");

public sealed record Transfer(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
public sealed record Receipt(Guid RequestId,bool Replayed);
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
public sealed class TransferStore(string connection) {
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

The transfer endpoint has an attempt command timeout and bounded retry count, not a strict total deadline; production must add total budget accounting and a durable receipt-status endpoint. Client disconnect may prevent sending an outcome; replay original identity. Unclassified read failures currently surface as 500; add standardized error handling from Guide 12. Configure provider-specific Redis timeouts and test actual cancellation behavior. This minimal API does not enforce full payload limits or a global cross-instance retry budget. Test with `dotnet run --project Bank.Api -c Release` and curl `http://127.0.0.1:5088/catalog/5`. Only local synthetic data. HTTP client registration is consumed in Lab F.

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

Use xUnit project and a disposable schema. Set `PERF_LAB_SQL` explicitly; tests fail if missing rather than silently skip. Example integration test verifies duplicate committed receipt using real provider; isolate database per test class or fixture reset, disable parallel fixture access. Bank.Api's TransferStore hardcodes tenant 1. The following uses unique key and captures pre-state; run on fresh fixture with sufficient funds and no other clients. Test timeout is cooperative; SQL command timeout and connection timeout also configured.

```csharp
using Microsoft.Data.SqlClient;
using Xunit;
public sealed class TransferTests {
    [Fact]
    public async Task ConcurrentDuplicatesCommitOnce() {
        var cs=Environment.GetEnvironmentVariable("PERF_LAB_SQL")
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

## 06 — Enterprise scenarios

| Scenario | Correctness boundary | Optimization / resilience | Recovery evidence |
|---|---|---|---|
| Retail account dashboard | Authenticated tenant and freshness | Cache derived read DTO; bounded fallback | Timestamp, version and authorization tests |
| Internal transfer | SQL atomic debit/journal/receipt | Indexes, short transactions, dedicated permits | Exact postings, idempotency |
| External settlement | Durable instruction and provider reference | Queue, breaker, no blind retry | Provider confirmation and reconciliation |
| Fraud screening | Approved policy and risk decision | Separate bulkhead and deadline | Pending review, no fail-open approval |
| Statement generation | Immutable statement version | Durable batch, streaming, read replica when allowed | Manifest and checksums |
| EOD close | Complete required obligations | Parallelize independent partitions | Per-item reconciliation, signed closure |
| FX quote | Exact quote/version/expiry | Cache indicative display only | Authoritative executable quote |
| CQRS projection | Contiguous committed progress | Batch, partition, catch-up capacity | Checkpoint and rebuild evidence |
| Audit | Durable protected record | Async export from durable source | Audit completeness independent of APM |

Example: 1,000 incoming reads/s, L1 hit .60, conditional L2 hit .75 → origin 100/s. L2 outage yields 400/s, both layers cold 1,000/s. Design fallback budget from sustainable origin rate (e.g., measured 200/s, not assumed) and shed excess; do not automatically increase pool size. Payment priority does not bypass fraud or authorization. For end-of-day 150,000 pending jobs and 500/s continued arrivals, 750/s service drains in 10 minutes. If outage also slows SQL to 450/s, backlog grows; escalate capacity or reduce noncritical work.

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
FROM sys.dm_exec_requests WHERE database_id=DB_ID('PerfDecisionLab')
ORDER BY total_elapsed_time DESC;
```

Wait stats cumulative; sample deltas over matched interval, never reset on shared production for a benchmark. SQL Server 2022 diagnostic DMVs may require VIEW SERVER PERFORMANCE STATE; grant only designated operators. Use Extended Events `system_health` deadlock graphs or scoped event sessions; protect captured SQL text. Separate root cause from correlation; timeline, hypothesis, evidence, contributing factors, mitigation and follow-up owner.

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

## 11 — Architecture Decision Record (ADR-BE-019)

**Title:** Adopt measured, bounded performance and operation-specific resilience with authoritative financial correctness.

**Status:** Proposed. **Context:** Banking backend has latency and throughput objectives, shared SQL resources, cache and external dependencies, and must preserve exactly one intended local business effect per accepted request despite duplicate delivery, overload or ambiguous response. Prior guides define CQRS, outbox, transactions, cache, jobs, observability and tests. Performance optimization must not weaken those contracts.

**Decision:** Establish workload-specific SLO and invariants first. Native async I/O, explicit resource ownership, bounded admission/concurrency, connection reuse and plan-driven SQL optimization default. Use pooling and allocation optimizations only with profiling evidence. Cache approved derived representations with bounded fallback. Use named, reusable resilience pipelines for safe remote reads, explicit timeout/retry budgets, jitter, breaker and no generic unsafe-method retry. Local financial writes use short SQL ACID transaction with stable request identity, authoritative conditional debit, journal and outbox; retry deadlock victim whole operation only within budget; verify unknown outcome. External settlement uses durable state and original provider reference. Scale based on demand and measured shared-resource ceilings; protect integrity independently from availability SLO. Benchmark and reconcile before release, canary after release.

**Alternatives:** Unbounded scaling/fan-out (rejected: shared SQL saturation); global generic retry/hedge (rejected: amplification and duplicate effects); Redis-authoritative balance (rejected: stale/nontransactional financial state); optimize every allocation (rejected: complexity without evidence); no caching/resilience (valid for low-risk low-load workloads, insufficient when measured need justifies controls). 

**Consequences:** More explicit error contracts, load shedding, operational metrics, capacity governance and test environments. Some requests receive controlled 503 instead of unbounded waiting. Cache reads may have explicit freshness limitation. Additional observability and resilience state consume resources; tune and measure. No automatic claim of exactly-once distributed delivery. Revisit if workload, dependency SLO, topology, provider semantics, financial policy or runtime changes. Owners: application lead, database lead, SRE, security and financial risk owner. Approval evidence: benchmarks, test matrix, architecture review, reconciliation, failover/rollback evidence.

**Reusable ADR template:** Title; date/status; problem and constraints; measured evidence; invariants; alternatives and tradeoffs; selected approach; timeout/retry/admission budgets; capacity ceiling; security/privacy; test and fault plan; rollout/rollback; operational owner; revisit triggers.

## 12 — Official references and further reading

Microsoft documentation consulted for the main version-sensitive claims: [R01–R08] and [R09]. Other links are official starting points for further reading; not all links or package patch versions were live validated. Baseline deliberately .NET 10 rather than preview runtime. Check selected package/API versions before executing.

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

**Validation status:** Markdown structure checked; code, SQL, Redis, k6, BenchmarkDotNet, Mermaid and fault scenarios are unexecuted. .NET SDK, Docker and sqlcmd unavailable in authoring environment. No measured performance results are supplied. Main sample uses fixed tenant, local API without authentication, immutable catalog, local limiter and success-only receipts. Production identity, complete accounting, global retry/admission budgets, broker relay, real provider settlement, protected audit, durable external workflow and actual autoscaling deployment require separate implementation and validation. All proposed SLOs, resource sizes and ADR require stakeholder approval.
