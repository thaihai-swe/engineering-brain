# Distributed Multi-Region Architecture & Disaster Recovery Decision Guide

Phase 03 — Distributed Systems Engineering Handbook | Guide 17 | ADR-DS-017 | 2026-12-11

Baseline: C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 compatibility 160, Redis. Synthetic SGD banking examples. This is an engineering reference and disposable laboratory, not a certified production DR plan. No knowledge assessment. Commands, diagrams and examples require environment-specific validation; no runtime benchmarks are claimed.

## 01 — Core principles and mental models

A region is a geographic deployment boundary; an availability zone is an independently engineered location within a region. Neither is a proof of independence: identity, DNS, control planes, software releases, certificates, network transit, operators and data corruption can correlate failures. A deployment stamp is a repeatable unit of infrastructure and application deployment; a cell is a bounded fault and ownership domain. A region may contain many cells. Assign every tenant and ledger aggregate a home cell, identify which dependencies are shared, and document how each failure propagates.

| Concept | Precise meaning | Banking consequence |
|---|---|---|
| HA | Survive specified failures with minimal interruption | Zone failure must not silently duplicate payment |
| DR | Restore useful service after severe disruption | Restore and reconcile the complete accepted history |
| RPO | Target maximum acceptable loss of committed history, expressed in time or positions | Missing acknowledged payments require resolution |
| RTO | Target elapsed time until defined service recovery | Separate read recovery from payment-write recovery |
| Actual RPO/RTO | Measured incident results, not configured targets | Use evidence from both sides of failover |
| Durability | Retain committed information under specified faults | Backup existence alone does not prove recoverability |
| Static stability | Continue using already provisioned resources | Avoid depending on emergency allocation in a failed control plane |
| Sovereignty | Applicable jurisdiction and control over data | Includes operator access, encryption keys and subprocessors |
| Residency | Where data is stored or processed | Include replicas, logs, backups, queues and support exports |

### Safety before liveness

For each tenant: no negative available balance; every internal transfer has exactly two signed postings matching the instruction; one durable receipt per business identity; accepted obligations remain discoverable; provider settlement is verified with a stable reference; no two regions may independently spend the same funds. A balanced sum is necessary but not sufficient: a duplicate debit and credit can still sum to zero. During a partition, reject or defer a command when ownership or history is uncertain. Reads can degrade independently with an explicit observation timestamp and freshness contract. Never tell a customer a payment failed solely because the response was lost.

```mermaid
flowchart LR
 C[Client] --> E[Global ingress]
 E --> A[Region A cells]
 E --> B[Region B cells]
 A --> DA[(Authoritative ledger A)]
 B --> DB[(Replica or disjoint ledger B)]
 DA -. replication .-> DB
 Q[Independent authority quorum] --> A
 Q --> B
 DA --> R[Independent reconciliation]
 DB --> R
```

### Failure taxonomy and scope

Process crash: restart and replay. Host failure: reschedule in another fault domain. Zone failure: route to surviving pre-provisioned capacity. Region isolation: suspect asymmetric partitions, fence and inspect durable history. Credential compromise: revoke and restore trusted control before data access. Corruption/ransomware: replicated copies may be equally corrupt; restore an isolated immutable backup. Operator error: preserve logs and backups before changing topology. Global dependency failure: use tested alternate ingress and cached configuration where safe, but do not bypass authorization. Distinguish crash-stop, omission, slow failure, partition and Byzantine behavior; ordinary database quorum is not Byzantine fault tolerance.

Recovery contracts should specify affected scope, dependency assumptions, maximum exposure, escalation authority, safe degraded operations, evidence for resumption and owner of each obligation. A home-region assignment is not a license to write after losing authority.

## 02 — Architecture and internal mechanisms

### 2.1 Deployment topologies and geographic placement

Active-active compute may front a single writer, or each region may own disjoint partitions. True multi-writer storage for overlapping keys requires a conflict/serialization model. Active-passive keeps a designated secondary; hot standby is running and ready, warm standby operates at reduced capacity, pilot light keeps critical data/core services running while other resources are deployed on demand, backup/restore recreates infrastructure and data. These are a spectrum rather than vendor SLA classes. Choose latency, residency and failure independence before choosing region count. Never assume a paired region automatically satisfies legal residency or available SKUs. Consult current regional service coverage and compliance counsel; no jurisdiction-specific legal conclusion is asserted here.

```mermaid
flowchart TB
 G[Global router] --> A[Stamp A: tenant group 1]
 G --> B[Stamp B: tenant group 2]
 A --> A1[Zone 1]
 A --> A2[Zone 2]
 B --> B1[Zone 1]
 B --> B2[Zone 2]
 A1 --> AD[(Ledger A)]
 A2 --> AD
 B1 --> BD[(Ledger B)]
 B2 --> BD
 AD -. protected replica .-> AR[(Standby A)]
 BD -. protected replica .-> BR[(Standby B)]
```

Partitioning by tenant reduces blast radius but may strand capacity; cross-cell payments require durable clearing/Saga patterns (Guide 07 and 05). Shared identity or global routing can become a common failure point. Separate per-cell credentials, pools, queues, quotas, release rings and telemetry dimensions. Store region metadata in a durable directory with monotonic versions and bounded client refresh. Never treat stale directory data as authorization.

### 2.2 Ingress and evacuation

Azure Front Door is a global HTTP(S) reverse proxy with edge routing, health probes and optional WAF depending on SKU. Traffic Manager is DNS-based routing; clients connect to the chosen endpoint, and cached DNS answers and persistent connections can outlive a routing change. Priority supports standby routing, weighted supports controlled traffic distribution, performance routing uses provider latency estimates rather than a guarantee for every request. Geographic routing serves policy constraints; IP geolocation is imperfect and cannot enforce legal residency alone. Use a separately authenticated origin path, TLS re-encryption, certificate rotation and origin restrictions. Alternate ingress must retain authentication, WAF-equivalent protections and rate limits. Probes must distinguish liveness, read readiness and write readiness; no probe can prove exclusive ownership. Avoid probe-triggered financial promotion. Evacuation: stop new admissions, drain, preserve in-flight IDs, fence old authority, verify candidate state, activate new authority, shift gradually, monitor stale routes and reconnects. DNS TTL is not a maximum convergence bound.

### 2.3 Replication and consistency

Synchronous commit waits for required remote durability acknowledgements under the configured policy. A hardening acknowledgement is not necessarily redo completion or query visibility. Asynchronous replication acknowledges locally and ships later; latency is lower but a forced promotion may omit committed history. If synchronous replicas disconnect, actual behavior depends on configuration; a synchronous mode label alone is not a zero-loss guarantee. Separate log generation, send queue, network transport, hardening, redo queue and application projection. Measure both oldest missing business identity and physical LSN progress. Physical positions are not comparable across arbitrary restore forks.

```mermaid
sequenceDiagram
 participant C as Client
 participant P as Primary
 participant S as Secondary
 C->>P: Transaction with stable ID
 P->>P: Harden local log
 P->>S: Ship log
 S->>S: Harden log
 S-->>P: Required sync acknowledgement
 P-->>C: Commit receipt
 S->>S: Redo later
```

SQL Server Availability Groups replicate databases, not every server-level dependency: logins, jobs, certificates, linked servers and operational settings need separate inventory and deployment. WSFC quorum and database synchronization are distinct; automatic failover needs supported topology, synchronization and configured automatic mode. Planned manual failover to synchronized secondary can be lossless under prerequisites; forced failover explicitly allows loss. Distributed AGs across clusters use different promotion procedures; SQL Server 2022 supports required synchronized secondaries settings for appropriate distributed AG configurations. Follow the exact product procedure rather than applying a generic ALTER statement. Azure SQL Database failover groups use geo-replication and listener endpoints; planned failover synchronizes before switching, forced failover can lose data. Grouping databases does not give cross-database atomic consistency. Client pools and DNS need recovery testing; reconnect to the listener, not hardcoded replica addresses. See references [1–7].

Cosmos DB multi-region single-write and multi-write modes differ. Multi-write does not support strong consistency; concurrent updates can conflict and conflict policies do not enforce cross-item financial invariants. Session tokens are scoped to account/container/partition context; do not assume local ETag provides a global compare-and-set across independent write regions. Transactional batch is scoped to a logical partition. Good candidates: preferences, catalogs, derived read models with explicit conflict semantics; not unrestricted overlapping account debits. Redis replication is asynchronous by default; WAIT is not a consensus transaction and failover can lose writes. Use Redis for derived data, with epoch-scoped namespaces and bounded fallback; do not persist authoritative fences only in Redis. Managed Redis geo-replication capabilities vary by service tier and topology, verify before adoption.

### 2.4 Quorum placement, split brain and fencing

A majority of N voters is floor(N/2)+1. For five voters, 3 are required. A 2/2/1 placement over three independent regions can tolerate loss of any single region, subject to connectivity and correct protocol. A 3/2 placement cannot tolerate losing the three-voter region. A witness is not necessarily a full data replica; quorum availability does not prove data durability. Do not force quorum just to make a partitioned writer available. Consensus grants ordered ownership; a resource must still reject stale tokens. A lease can expire while the former process is paused. Use monotonically increasing epochs from a non-regressing authority, validate inside the same transaction as the effect, and physically isolate old storage or use a resource-enforced shared authority. Two independently restored SQL copies with separate local gates can both accept writes: local epoch checks alone cannot solve split brain.

```mermaid
sequenceDiagram
 participant O as Operator or coordinator
 participant A as Old owner
 participant Q as Independent authority
 participant B as Candidate
 O->>A: Drain and fence
 O->>Q: Verify exclusive authority and allocate epoch 2
 O->>B: Verify history and enable epoch 2
 A->>A: Stale request rejected by fenced resource
 O->>B: Gradually route traffic
```

Recovery epochs must survive restoring older backups. Allocate a new epoch in an independently protected authority only after verified fencing; include it in write credentials, worker claims, routing metadata and cache namespace. Epoch numbers do not fix missing financial history. Never restore an older authority store and resume with reused grants. Require evidence of revocation or isolation at every writer, including batch jobs and privileged direct connections. If evidence cannot be established, stop financial writes. In a real partition, fencing may require storage-level controls, cluster quorum, network isolation plus credential revocation with verified enforcement, or a platform-supported promotion protocol. An application flag alone is insufficient.

### 2.5 Regional messaging and workflow recovery

Service Bus Premium Geo-Replication replicates data and metadata; metadata Geo-Disaster Recovery replicates configuration only. Verify supported regions, tier, replication mode and promotion behavior [10–12]. Kafka cross-cluster mirroring does not make offsets globally interchangeable or guarantee identical topic ordering under failback. Event Hubs checkpoints and consumer ownership are tied to namespace/partition topology. Preserve immutable EventId, business identity, source epoch, schema and causation. Recover by replay from durable outbox or accepted manifest, not by blindly resetting all offsets to latest. Consumer inbox and local effect commit before ACK. Use business uniqueness in addition to message identity when producer history may be regenerated. External provider reference must remain stable across regions and retries. Missing local receipt after lossy promotion is not proof provider did nothing. Keep unknown settlement funds reserved until definitive evidence; compensation is a new authorized operation.

### 2.6 Recovery orchestration and backups

```mermaid
stateDiagram-v2
 [*] --> Normal
 Normal --> Suspected
 Suspected --> Contained
 Contained --> Fenced
 Fenced --> HistoryVerified
 HistoryVerified --> CandidateEnabled
 CandidateEnabled --> TrafficRestored
 TrafficRestored --> Reconciled
 Reconciled --> Normal
 Fenced --> Review: evidence missing
 HistoryVerified --> Review: gaps
 Review --> Fenced: approved recovery
```

Persist incident identity, stage, owner, epoch, evidence hashes, timestamps and approvals in an independent recovery journal. Activities are idempotent; query actual platform state before repeating a promotion. A failed command may have succeeded. Never automatically compensate by re-enabling the previous primary. Failback is another planned migration: rebuild reverse replication, verify recovered history and all effects, fence current writer, allocate higher epoch, activate target, shift traffic and reconcile. Preserve original divergent copy read-only for forensic review; never merge balances by last-write-wins.

Backups protect from logical corruption and operator errors, which replication propagates. Full, differential and transaction log chains support PITR in full recovery mode; ensure continuous log backups and test restore to a separate server. Tail-log backup where possible before destructive recovery; do not assume it is obtainable. Verify checksum, encryption key and certificate availability, backup chain, restore permissions, capacity and malware isolation. RESTORE VERIFYONLY is not a successful restore; run actual restore, DBCC CHECKDB and business reconciliation. Store immutable/WORM copies with separate security boundary, retention lock, least privilege and recovery credentials; immutability does not prove correctness or decryptability. Protect IaC, artifacts, DNS, secrets, identities and workflow configuration in addition to data. Cosmos continuous backup and Azure SQL PITR create recovery resources with product-specific limitations; recover into isolated environment and validate before routing.

## 03 — Capability comparison matrices

| Topology | Steady cost | Typical recovery work | Data-loss exposure | Main tradeoff |
|---|---|---|---|---|
| Backup/restore | Low compute | Rebuild + restore + verify | Backup/log horizon | Long RTO |
| Pilot light | Low to medium | Deploy missing tiers | Replication/backup dependent | Control-plane dependence |
| Warm standby | Medium | Scale, promote, verify | Replication dependent | Capacity allocation risk |
| Hot standby | High | Fence, promote, route | Replication dependent | Idle reserve cost |
| Active-active disjoint ownership | High | Evacuate affected cells | Per-cell replication | Complex ownership |
| Active-active overlapping writes | High | Conflict or consensus recovery | Protocol dependent | Latency or conflict risk |

| Technology | Failure boundary | Strength | Caveat |
|---|---|---|---|
| Front Door | Global HTTP ingress | Edge and origin routing | Does not grant write authority |
| Traffic Manager | DNS endpoints | Non-proxy routing | DNS caches and connections |
| SQL AG | Database replica | Transaction log replication | Server dependencies external |
| Azure SQL failover group | Geo database set | Stable listener | Forced loss possible |
| Cosmos DB | Global document partitions | Tunable consistency | Multi-write conflicts |
| Redis | Derived cache | Fast regional reads | Async failover loss |
| Service Bus Geo-Replication | Namespace data and metadata | Managed regional recovery | Mode and SKU constraints |
| Immutable backup | Recovery copy | Corruption recovery | Restore time and key dependency |

| Requirement | Preferred mechanism | Reject if |
|---|---|---|
| Strict same-account financial writes | Single owner or proven consensus transactional store | Independent conflicting writers |
| Local derived reads | Regional replica/cache | Freshness not bounded or disclosed |
| Regulatory placement | Explicit region/cell routing and policy | Backups/logs escape approved scope |
| Zero acknowledged loss target | Required durable replication plus tested history | Async-only copy treated as lossless |
| Regional autonomy | Disjoint ownership or escrow | Shared spendable funds without coordination |
| Corruption recovery | Isolated PITR and immutable backups | Only synchronized replicas exist |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Business invariant and RPO/RTO] --> B{Overlapping financial writes?}
 B -->|Yes| C[Single owner or proven transactional consensus]
 B -->|No| D[Disjoint active cells or mergeable data]
 C --> E{Remote commit latency acceptable?}
 E -->|Yes| F[Required synchronous durability]
 E -->|No| G[Async replica plus explicit loss policy]
 D --> H[Residency and conflict policy]
 F --> I[Capacity and recovery test]
 G --> I
 H --> I
```

```mermaid
flowchart TD
 A[Region failure] --> B{Old writer independently fenced?}
 B -->|No| X[Stop financial writes]
 B -->|Yes| C{Accepted history verified?}
 C -->|No| Y[Restore or reconcile missing obligations]
 C -->|Yes| D[Allocate new epoch]
 D --> E[Enable candidate]
 E --> F[Canary traffic and reconcile]
```

Decision record inputs: permitted jurisdictions; business RPO and RTO by operation; dependency graph; maximum regional load and failover headroom; latency budget; consistency boundary; failure-domain independence; control-plane assumptions; backup/restore evidence; provider retry windows; staffing and approvals; cost envelope. Reject a topology if a required invariant cannot be proven under its fault model. Prefer zone redundancy first where region-level risk is not justified. Use active-active compute and single write authority as a common banking baseline, not a universal rule. Measure before introducing multi-writer complexity.

## 05 — Practical implementation examples and laboratories

Labs A–C adapt Guide 10's tested-by-inspection transaction pattern; later labs extend it with explicit recovery operations. No runtime execution has been performed here. The single SQL instance simulates a shared authoritative resource, not an actual cross-region cluster. Never deploy these scripts to production. Use a separate disposable SQL instance, no real customer data, and loopback-only API. All money uses integer SGD minor units.

### Lab A — Reproducible environment and workload contract

Use a disposable SQL Server 2022 instance, Redis on loopback, .NET 10 SDK, k6 and a separate load-generator machine for representative runs. Pin exact package patches and image digests in the real repository, record `dotnet --info`, SQL build/CU, Redis version, CPU quota, memory, connection string options, GC mode, OS and commit SHA. The example commands select package major versions; resolve compatible versions and commit the lock file before benchmarking. Never use production data or run stress tests against shared services.

```bash
dotnet new sln -n RegionDecisionLab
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

Use C# 14 (default for net10.0). Set connection configuration through environment or user secrets, not source. For local SQL use a trusted certificate when possible; a self-signed development certificate exception must never be deployed. Set `ConnectionStrings__Bank` to the disposable database with `Max Pool Size=32;Connect Timeout=3;ConnectRetryCount=0;Encrypt=True` plus appropriate server and credentials. Set `ConnectionStrings__Redis` to your isolated Redis server. The sample API is unauthenticated, fixed tenant 1, loopback-only; do not expose to a network or use real accounts. Optional upstream HTTP simulator can be implemented separately; the named client is not invoked by the core endpoints. All SQL amounts are integer SGD minor units. Fixed two-account universe for writes; separate immutable catalog for read load.

Workload profiles: (1) 90% catalog reads, 10% account reads; (2) unique transfers at controlled rate against replenished fixture; (3) duplicate receipt replay; (4) cache outage with steady read arrival; (5) hot account contention; (6) slow external read service. Measure each independently before mixing. Restore or reseed between write workloads; avoid benchmarking insufficient-funds rejections as successful posting throughput. Record durable committed transfers separately from HTTP success and replay counts.

### Lab B — Authoritative SQL schema and atomic payment boundary

Run once on a disposable instance with suitable privileges. All `GO` batches assume SSMS or sqlcmd. No direct application DML grants in production; use narrowly granted procedures and read projections.

```sql
CREATE DATABASE RegionDecisionLab;
GO
ALTER DATABASE RegionDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE RegionDecisionLab SET QUERY_STORE = ON;
GO
USE RegionDecisionLab;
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

The request lock serializes identical identities; sorted account locks reduce (not eliminate) deadlocks. Receipt, postings, balances and outbox commit together. The conditional debit protects funds even under concurrent requests. The cap prevents oversized requests but bigint destination overflow still throws and rolls back. Success receipts only: a previously rejected request may succeed later; durable terminal rejection policy is a separate product requirement. Never pass fault-injection switch from public API. This lab models internal transfer only, not a full general ledger, holds, FX, authorization or external settlement. Outbox/inbox recovery is exercised in Lab G; actual broker adapters remain extensions.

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
    o.Configuration = redis; o.InstanceName = "region-lab:v1:";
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

### Lab D — Fenced regional cutover on one authoritative resource

Start two API processes on different ports with the same database. Region A uses WriteEpoch=1, Region B uses WriteEpoch=2. The API's /live endpoint proves process liveness only. Use environment variables and `dotnet run --no-launch-profile --project Bank.Api` in separate terminals. For example:

```bash
LabUrl=http://127.0.0.1:5088 WriteEpoch=1 dotnet run --no-launch-profile --project Bank.Api
# separate terminal, same lab connection configuration
LabUrl=http://127.0.0.1:5089 WriteEpoch=2 dotnet run --no-launch-profile --project Bank.Api
```

Use the following operator-only procedures in RegionDecisionLab. They share the transaction lock on WriteGate with PostTransfer's HOLDLOCK, so disabling waits for in-flight financial transactions to complete. A lock timeout is not evidence of fencing. The recovery journal in this example is local and must not be mistaken for independently durable cross-region authority. Real promotion requires external fencing evidence; `@Evidence` is an operator attestation, not cryptographic proof.

```sql
USE RegionDecisionLab;
GO
CREATE TABLE dbo.RecoveryJournal(
 IncidentId uniqueidentifier NOT NULL, Step varchar(20) NOT NULL,
 Epoch bigint NOT NULL, Evidence nvarchar(1000) NOT NULL,
 RecordedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(IncidentId,Step));
GO
CREATE OR ALTER PROCEDURE dbo.FenceWriter
 @IncidentId uniqueidentifier,@ExpectedEpoch bigint,@Evidence nvarchar(1000)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51100,'Own transaction required',1;
 IF @IncidentId IS NULL OR @ExpectedEpoch IS NULL OR NULLIF(TRIM(@Evidence),'') IS NULL THROW 51101,'Evidence required',1;
 BEGIN TRAN;
 UPDATE dbo.WriteGate SET Enabled=0 WHERE Id=1 AND Epoch=@ExpectedEpoch AND Enabled=1;
 IF @@ROWCOUNT<>1 BEGIN ROLLBACK; THROW 51102,'Gate changed; inspect journal',1; END;
 INSERT dbo.RecoveryJournal(IncidentId,Step,Epoch,Evidence) VALUES(@IncidentId,'Fenced',@ExpectedEpoch,@Evidence);
 COMMIT;
END;
GO
CREATE OR ALTER PROCEDURE dbo.EnableCandidate
 @IncidentId uniqueidentifier,@ExpectedEpoch bigint,@NewEpoch bigint,@Evidence nvarchar(1000)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51100,'Own transaction required',1;
 IF @IncidentId IS NULL OR @ExpectedEpoch IS NULL OR @NewEpoch IS NULL OR @NewEpoch<=@ExpectedEpoch OR NULLIF(TRIM(@Evidence),'') IS NULL THROW 51103,'Invalid promotion',1;
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.RecoveryJournal WHERE IncidentId=@IncidentId AND Step='Fenced' AND Epoch=@ExpectedEpoch)
 BEGIN ROLLBACK; THROW 51104,'Fence evidence missing',1; END;
 UPDATE dbo.WriteGate SET Epoch=@NewEpoch,Enabled=1 WHERE Id=1 AND Epoch=@ExpectedEpoch AND Enabled=0;
 IF @@ROWCOUNT<>1 BEGIN ROLLBACK; THROW 51102,'Gate changed; inspect journal',1; END;
 INSERT dbo.RecoveryJournal(IncidentId,Step,Epoch,Evidence) VALUES(@IncidentId,'Enabled',@NewEpoch,@Evidence);
 COMMIT;
END;
GO
DECLARE @i uniqueidentifier='00000000-0000-0000-0000-000000000017';
EXEC dbo.FenceWriter @i,1,N'Lab: shared SQL gate drained';
SELECT * FROM dbo.WriteGate; -- enabled=0
-- Perform reconciliation and inspect gate before enabling.
EXEC dbo.EnableCandidate @i,1,2,N'Lab only: shared history verified';
SELECT * FROM dbo.RecoveryJournal WHERE IncidentId=@i;
```

In the gap both nodes must reject new writes. After enabling, A cannot write and B can. Repeat the original accepted request on B with exactly the same payload; the receipt is returned without new postings. A stale node may return 503 even for a previously accepted identity, so use the authorized receipt endpoint. If an operator loses the response to a promotion, inspect journal and actual gate; never blindly rerun with a fresh epoch. Grant these procedures only to a recovery operator role; production promotion requires two-person approval and independent authority. Failback repeats the same sequence with epoch 3, never resets to 1.

### Lab E — Backup, restore, PITR and immutable recovery drill

Use SQL Server on an isolated server; paths below are server-local Linux examples, replace with valid writable paths. Keep each backup in a new file; do not overwrite existing evidence. Full recovery mode plus first full backup establishes log backup chain. SQL Server encryption certificates and private keys must be separately protected and available on recovery server. The example is not encrypted at backup-file level; use synthetic data only.

```sql
ALTER DATABASE RegionDecisionLab SET RECOVERY FULL;
BACKUP DATABASE RegionDecisionLab TO DISK='/var/opt/mssql/backup/region-full.bak' WITH CHECKSUM;
BACKUP LOG RegionDecisionLab TO DISK='/var/opt/mssql/backup/region-log.trn' WITH CHECKSUM;
RESTORE VERIFYONLY FROM DISK='/var/opt/mssql/backup/region-full.bak' WITH CHECKSUM;
RESTORE FILELISTONLY FROM DISK='/var/opt/mssql/backup/region-full.bak';
-- Substitute actual logical names from FILELISTONLY and new paths.
RESTORE DATABASE RegionRecovered FROM DISK='/var/opt/mssql/backup/region-full.bak'
 WITH MOVE 'RegionDecisionLab' TO '/var/opt/mssql/data/RegionRecovered.mdf',
 MOVE 'RegionDecisionLab_log' TO '/var/opt/mssql/data/RegionRecovered.ldf', NORECOVERY, CHECKSUM;
RESTORE LOG RegionRecovered FROM DISK='/var/opt/mssql/backup/region-log.trn' WITH RECOVERY,CHECKSUM;
DBCC CHECKDB('RegionRecovered') WITH NO_INFOMSGS;
```

For PITR choose a timestamp inside the available log chain, restore all earlier logs WITH NORECOVERY and the final applicable log WITH STOPAT='yyyy-mm-ddThh:mm:ss', RECOVERY, CHECKSUM (replace with actual SQL Server time semantics and recorded target). Disable application connectivity to recovered copy before restore; restored gates can be enabled with obsolete epochs. The restore itself never grants write authority. Inspect receipt and ledger manifests using Lab I. Simulate logical corruption by modifying disposable data after full backup, then restore to a point before corruption. Report recovered identities, lost identities, detection time, restore time, CHECKDB time and verification time separately. Repeat from separately secured immutable backup; validate retention lock and recovery credential access using provider-approved test procedures. Do not delete production backups or change immutability policies for a drill.

### Lab F — Real infrastructure integration plans (separate environments)

Provision two region stamps from one versioned IaC module; use distinct regional parameters for VNet, identities, certificates, Redis endpoints and application settings. Preflight regional quotas, feature availability, firewall/Private Link DNS, SQL listener connectivity and key access. Use Front Door priority origins for standby or weighted origins for active compute; configure health probes and origin authentication. Traffic Manager alternative: priority endpoints and DNS TTL; test persistent connection behavior independently. Do not route write traffic to standby before recovery gate verification. Use a read-only readiness route and separate operator-controlled write admission; the core lab only implements /live. Implement write-readiness by querying gate at configured epoch but treat it as advisory.

SQL AG read-only diagnostic query (run with appropriate monitoring permission on each replica):

```sql
SELECT DB_NAME(database_id) AS db, is_local, synchronization_state_desc,
 synchronization_health_desc, log_send_queue_size, log_send_rate,
 redo_queue_size, redo_rate, last_hardened_time, last_redone_time,
 last_commit_time
FROM sys.dm_hadr_database_replica_states;
```

Log queues and rates are KB and KB/s. Null or stale fields are not zero. Compare same database and role; track collection time and last known good sample. Planned AG failover requires supported synchronized replica and verified prerequisites; run platform-specific documented procedure [1–4]. Do not run forced failover on real financial data merely to test. For Azure SQL Database failover groups inspect rather than mutate production:

```bash
az sql failover-group show --resource-group "$RG" --server "$SERVER" --name "$FOG"
az sql db replica list-links --resource-group "$RG" --server "$SERVER" --name "$DB"
```

Check CLI help and installed extension version before use. Test planned failover only in disposable environment, record listener DNS and connection recovery, and compare accepted history. For Cosmos DB set preferred regions in SDK configuration, exercise single-write region outage and conflict behavior in disposable multi-write account with nonfinancial catalog items; verify session freshness and conflict policy. For Redis create a disposable primary/replica pair, write a derived value, observe INFO replication, stop replication and simulate primary loss; compare missing values and rebuild from SQL. Never promote Redis as financial authority. For Service Bus choose metadata-only DR versus data replication by requirement and test lost acknowledgements, duplicate delivery and namespace identity. Actual Azure resources and deployments are not included in this local lab.

### Lab G — Regional messaging, durable inbox and external settlement recovery

Create an independent database. Consume immutable event identity and exact payload, with business uniqueness as a second guard. This simulator is not a broker implementation; call ApplyNotice with source outbox values from RegionDecisionLab. The producer's Outbox retains receipt linkage. Never read mutable balances to reconstruct historical payment amounts.

```sql
CREATE DATABASE RegionConsumerLab;
GO
USE RegionConsumerLab;
GO
CREATE TABLE dbo.Inbox(EventId uniqueidentifier PRIMARY KEY,TenantId int NOT NULL,
 RequestId uniqueidentifier NOT NULL,SourceId int NOT NULL,DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL, UNIQUE(TenantId,RequestId));
CREATE TABLE dbo.PaymentView(TenantId int NOT NULL,RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL,DestinationId int NOT NULL,AmountMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,RequestId));
GO
CREATE OR ALTER PROCEDURE dbo.ApplyNotice @EventId uniqueidentifier,@TenantId int,
 @RequestId uniqueidentifier,@SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51200,'Own transaction required',1;
 IF @EventId IS NULL OR @TenantId IS NULL OR @TenantId<=0 OR @RequestId IS NULL OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId OR @AmountMinor IS NULL OR @AmountMinor<=0 THROW 51201,'Invalid event',1;
 BEGIN TRAN;
 DECLARE @r int,@k nvarchar(255)=CONCAT('notice:',@TenantId,':',@RequestId);
 EXEC @r=sys.sp_getapplock @Resource=@k,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=2000;
 IF @r<0 BEGIN ROLLBACK; THROW 51202,'Lock unavailable',1; END;
 IF EXISTS(SELECT 1 FROM dbo.Inbox WHERE TenantId=@TenantId AND RequestId=@RequestId)
 BEGIN
 IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WHERE TenantId=@TenantId AND RequestId=@RequestId AND EventId=@EventId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
 BEGIN ROLLBACK; THROW 51203,'Identity conflict; review',1; END;
 COMMIT; RETURN;
 END;
 INSERT dbo.Inbox VALUES(@EventId,@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
 INSERT dbo.PaymentView VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
 COMMIT;
END;
GO
```

Delivery protocol: select unsent immutable events, send stable EventId, mark SentUtc only after confirmed publication. Concurrent relays may duplicate sends; production requires fenced leases and bounded retries (Guide 06). Consumer commits SQL then acknowledges. If crash occurs after commit before ACK, replay returns existing effect. If regenerated EventId differs for same operation, quarantine rather than silently applying. If broker loses messages after publication, compare source manifest against consumer and republish approved missing identities. Protect outbox history beyond broker retention. Consumer database loss may also require replay and independent verification.

External rail recovery: maintain a durable intent with reference, immutable amount, provider, state, owner, fence, attempts and last verified status. Before dispatch persist Submitting; on timeout transition Unknown; query original reference; on verified success capture, on definitive rejection release, on expired provider deduplication window escalate review. Never release unknown funds or create fresh provider reference just because local receipt is missing. Guide 14 provides the reservation workflow; this lab does not implement real external settlement.

### Lab H — Recovery epoch model and chaos experiments

A pure C# decision model for testing recovery guard ordering, not a distributed coordinator. Evidence must be obtained from independent infrastructure and durable history in real deployments.

```csharp
public sealed record Recovery(long CurrentEpoch, bool Fenced, bool HistoryVerified,
    bool CandidateEnabled, bool TrafficRestored)
{
    public Recovery Fence() => this with { Fenced = true, CandidateEnabled = false, TrafficRestored = false, HistoryVerified = false };
    public Recovery Verify(bool exactHistory) => Fenced && exactHistory
        ? this with { HistoryVerified = true } : throw new InvalidOperationException("Missing evidence");
    public Recovery Promote(long next) => Fenced && HistoryVerified && !CandidateEnabled && next > CurrentEpoch
        ? this with { CurrentEpoch = next, CandidateEnabled = true } : throw new InvalidOperationException("Unsafe promotion");
    public Recovery Route() => CandidateEnabled && Fenced && HistoryVerified
        ? this with { TrafficRestored = true } : throw new InvalidOperationException("Not ready");
}
```

Run these experiments on disposable resources only:

| Fault | Injection | Expected evidence | Abort / restore |
|---|---|---|---|
| Old API pauses | Stop or suspend process before posting, fence and activate B, resume A | A fails epoch gate; no extra postings | Stop both if dual commit observed |
| Lost HTTP reply | Send request, discard response, retry exact identity on B | One receipt and two legs | Inspect receipt before retry |
| Replica lag | Pause lab replication or restore earlier backup | Missing accepted IDs detected | Keep candidate disconnected |
| Redis outage | Stop isolated Redis | Bounded origin; writes not cache-dependent | Restore cache and warm gradually |
| Broker ACK loss | ApplyNotice twice | One view effect | Quarantine payload mismatch |
| Recovery journal response loss | Disconnect operator client after procedure | Inspect gate and journal | Never blindly enable another copy |
| Logical corruption | Modify disposable copy | CHECKDB and business checks distinguish corruption classes | Restore isolated backup |
| Control plane unavailable | Block lab provisioning calls | Existing hot capacity continues | Restore connectivity; do not bypass identity |

### Lab I — Independent manifest reconciliation and architecture tests

Export accepted identities and exact instruction fields into independently protected evidence before the drill. In the disposable simulation create a manifest manually from the test harness, not solely from the restored candidate. Include every acknowledged instruction and independently track unknown attempts separately. The following checks run against the candidate after quiescence or at a coherent snapshot. Zero rows is expected for a clean fixture. A missing accepted receipt blocks promotion until resolved; an unexpected receipt may represent a valid unknown outcome and must be investigated, not deleted.

```sql
USE RegionDecisionLab;
CREATE TABLE #Accepted(TenantId int,RequestId uniqueidentifier,SourceId int,DestinationId int,AmountMinor bigint,PRIMARY KEY(TenantId,RequestId));
-- Insert independently recorded acknowledged instructions here before executing checks.
SELECT * FROM #Accepted
EXCEPT SELECT TenantId,RequestId,SourceId,DestinationId,AmountMinor FROM dbo.Receipt;
SELECT TenantId,RequestId,SourceId,DestinationId,AmountMinor FROM dbo.Receipt
EXCEPT SELECT * FROM #Accepted;
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.Leg)<>2 OR SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.SignedMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.SignedMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT a.TenantId,a.AccountId FROM dbo.Account a
LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.OpeningMinor,a.BalanceMinor
HAVING CONVERT(decimal(38,0),a.OpeningMinor)+COALESCE(SUM(CONVERT(decimal(38,0),p.SignedMinor)),0)<>a.BalanceMinor;
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
 ON r.TenantId=o.TenantId AND r.RequestId=o.RequestId WHERE o.EventId IS NULL;
```

Compare independent consumer view and provider evidence by exact immutable IDs and values, not aggregate totals alone. Capture signed manifest digest, source epoch, cutoff, schema and operator approval; verify continuity before declaring reconciliation complete. Keep evidence inaccessible to application writers. Test recovery model in xUnit (place Recovery in a referenced project):

```csharp
[Fact] public void CannotPromoteWithoutVerifiedHistory() =>
    Assert.Throws<InvalidOperationException>(() => new Recovery(1,false,false,false,false).Fence().Promote(2));
[Fact] public void CannotReuseEpoch() =>
    Assert.Throws<InvalidOperationException>(() => new Recovery(1,false,false,false,false).Fence().Verify(true).Promote(1));
[Fact] public void VerifiedPromotionAllowsRouting() =>
    Assert.True(new Recovery(1,false,false,false,false).Fence().Verify(true).Promote(2).Route().TrafficRestored);
```

Architecture tests should assert domain assembly does not reference Redis or region router, financial write adapter invokes only approved procedure, recovery operator role is separate from API role, and no cache data can authorize a debit. Use Testcontainers SQL Server fixtures for real isolation and concurrent requests; run duplicate key, conflicting payload, fence race and rollback tests on separate SQL sessions. The fixture assembly and deployment credentials are extensions, not provided as complete runnable projects.

### Lab J — Benchmark and measured RPO/RTO

Run open-loop k6 workloads against the active disposable API, separately measure catalog reads, receipt lookups and unique transfers with sufficient balances. Never count replay or insufficient-funds responses as new financial goodput. Example read workload:

```javascript
import http from 'k6/http';
import {check} from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:30,maxVUs:100}},thresholds:{http_req_failed:['rate<0.01'],http_req_duration:['p(95)<200'],checks:['rate>0.99']}};
export default function(){const r=http.get(`${__ENV.BASE_URL||'http://127.0.0.1:5088'}/catalog/1`);check(r,{'read succeeds':x=>x.status===200});}
```

Separate benchmark project with BenchmarkDotNet, reference pure recovery model; benchmark guard evaluation and manifest hash throughput separately from DB. For example:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
BenchmarkRunner.Run<RecoveryBench>();
[MemoryDiagnoser]
public class RecoveryBench {
    [Benchmark] public Recovery Transition() => new Recovery(1,false,false,false,false).Fence().Verify(true).Promote(2).Route();
}
```

This microbenchmark measures pure code only, not distributed promotion. Record runtime, commit SHA, hardware, topology, offered rate, dropped iterations, p50/p95/p99, committed unique effects, duplicate count, CPU, SQL waits, Redis hit ratio and recovery evidence. Baseline versus fault versus recovery; repeat three or more times with warmup, isolated load generator and comparable data. Results template: baseline TBD, fault TBD, recovery TBD; no fabricated measurements. Measure RTO from business impact start to verified service restoration, plus time to full backlog clearance. Measure actual RPO using independent accepted manifest and recovered history, distinguishing unknown from known missing identities.

## 06 — Enterprise scenarios

### 6.1 Regional evacuation of a retail banking cell

Assume two approved regions, each with independently deployed API replicas and a hot database standby. Region A owns tenant 1; B can serve approved reads. A network partition isolates A from B but some clients can still reach A. An operator cannot infer A is dead from B's failed probe. Freeze new payment admission, establish independent fencing, collect accepted request manifests and provider status, inspect candidate durable history. If candidate is incomplete, retain read-only service with explicit freshness and resolve missing history first. On verified promotion, allocate epoch 2, enable B and canary write traffic. A's stale connections may continue to send attempts but cannot commit. Resume batch and outbox workers with new claims; reconcile before opening full throughput. Failback uses epoch 3 and reverse replication, never merely switches DNS.

### 6.2 End-of-day settlement during a region outage

Freeze the approved business-date manifest (Guide 15); a scheduler firing in B is not authorization to recreate all payments. Compare each instruction against source receipts, destination clearing evidence, provider records and consumer inbox. Outstanding or unknown obligations remain durable; retain funds if provider outcome is unknown. Prioritize existing accepted obligations over optional reporting. Close the business date only after exact expected items and financial effects reconcile. Escalate overdue items to authorized operational review. Re-running a job uses original identity, not new GUID per attempt.

### 6.3 Global customer experience and local financial ownership

Use active-active API stamps for catalog and non-sensitive preferences, with regional cache and derived projections. Route a payment to its authoritative home cell, authenticate across trust boundary and enforce resource authorization. During home-region outage, serve explicitly stale display information only if policy allows; do not approve debit against cached availability. Global dashboard aggregates per-cell watermarks and labels incomplete cells. For disjoint account ownership, cross-region transfer uses durable clearing obligations rather than two uncoordinated balance writes.

### 6.4 Corruption and credential compromise

An operator discovers incorrect postings replicated to standby. Failover alone preserves the error. Stop affected financial writes, revoke compromised credentials, preserve original evidence and isolate restore environment. Select last verified recovery point; compare history with external acceptance evidence and provider records. Reapply only verified missing instructions using original identities, under governed recovery policy. Do not erase legitimate later postings or rewrite history to make totals match. Rotate credentials and audit control-plane access before enabling service. Legal/compliance and incident leadership approve evidence retention and notification decisions.

### 6.5 Residency and regional capacity

A tenant has an approved geographic boundary; an otherwise healthy foreign region cannot receive its data without authorization. Maintain a policy matrix for primary, replica, backup, key custody, processing, telemetry, support access and subprocessors. If no compliant standby is available, degrade to permitted operations or stop service. Test data export and backup placement policies continuously. Model region evacuation separately for tenant classes, including shared dependency quotas and downstream settlement limits.

## 07 — Performance, security and operations

### Worked calculations (illustrative, not measured)

| # | Model | Inputs and calculation | Decision implication |
|---|---|---|---|
| 1 | Majority | 5 voters: floor(5/2)+1=3 | 2/2/1 regional placement survives any single region loss |
| 2 | Correlated quorum loss | 3/2 voters; lose region of 3, remaining 2<3 | Two regions alone cannot symmetrically survive loss of either majority |
| 3 | Independent replica availability | A=0.999 each; 1-(1-A)^2=0.999999 | Assumes independent failures; not SLA |
| 4 | Common cause | common failure p=0.001; availability=(1-p)*(1-0.001²)=99.8999001% | Correlation dominates apparent redundancy |
| 5 | Synchronous commit | local harden 2 ms, remote RTT 35 ms + remote harden 3 ms; parallel lower-bound max(2,38)=38 ms | Measure full pipeline and tail latency |
| 6 | Serial throughput | one serialized writer, 38 ms per commit: 26.3 commits/s | Group commit and independent partitions change actual limit |
| 7 | Log transport catch-up | 12 GB backlog, send 100 MB/s, generation 40 MB/s: 12000/60=200 s | No catch-up if send ≤ generation |
| 8 | Redo delay | 6 GB redo queue / 80 MB/s =75 s with no new log | Redo visibility differs from hardening |
| 9 | Exposure count | 400 accepted/s × 12 s =4800 potentially affected identities | Not proof all 4800 lost |
| 10 | Financial exposure | 4800 × assumed mean SGD 125 = SGD 600,000 gross | Reconcile exact values, not estimate |
| 11 | Sequential RTO | detect 30 + fence 60 + restore 180 + verify 240 + route 30 =540 s=9 min | Include verification, not just promotion |
| 12 | Parallel recovery | restore 180 and credential preparation 60 parallel; max=180 rather than 240 s | Prove dependency graph before parallelizing |
| 13 | Backup transfer | 2 TB / 250 MB/s=8000 s=133.3 min | Restore may exceed network budget |
| 14 | Backup retention | 2 TB full weekly ×4 + 40 GB log/day ×28=9.12 TB raw | Excludes compression, copies and indexes |
| 15 | Restore throughput | 2 TB / 500 MB/s=4000 s=66.7 min | Restore and integrity checks add time |
| 16 | Region reserve | demand 1800/s, node sustainable 500/s, target 70%: ceil(1800/350)=6 per surviving region | Pre-provision if static stability required |
| 17 | Zone reserve | 3 zones ×4 nodes ×250/s; lose one: 2000/s; demand 1800=90% utilization | At 70% target need more surviving capacity |
| 18 | Backlog | 500 jobs/s ×600 s outage=300000 jobs | Preserve durable accepted work |
| 19 | Drain | capacity 800/s, arrivals 500/s, backlog 300000: 1000 s=16.7 min | RTO and backlog-clearance time differ |
| 20 | Connection storm | 200 replicas ×32 max connections=6400 potential connections | Bound aggregate pools and ramp up |
| 21 | Redis failure | 10000 reads/s, L1 hit 80%, L2 conditional hit 90%: normal 200 SQL/s, outage 2000/s | 10× origin demand; bound fallback |
| 22 | DNS observation | TTL 60 s + connection lifetime 120 s does not imply guaranteed 180 s convergence | Measure stale-client behavior |
| 23 | Error budget | 99.9% time objective over 30 days: 43.2 min | One 9-minute incident consumes 20.8% |
| 24 | Duplicate storage | 500 IDs/s ×86400×30×300 B=388.8 GB raw | Retain identity beyond replay horizon |
| 25 | Egress | 40 MB/s log stream ×86400=3.456 TB/day | Model inter-region transfer and compression |
| 26 | Weighted evacuation | affected cell 40% of 5000/s=2000/s additional destination demand | Test hottest cell, not average load |
| 27 | Retry amplification | 3 attempts at each of 3 layers=27 worst-case attempts | Single retry owner and budgets |
| 28 | Restore verification | 100 million items at 50k/s=2000 s=33.3 min | Include independent reconciliation in RTO |

All units decimal unless specified. Queue rates are constant idealizations. Availability math assumes independence only where explicitly stated. RPO/RTO targets are business choices; observed values require drill evidence.

### Operational telemetry contract

Track regional ingress, eligible write attempts, committed unique receipts, unknown outcomes, stale epoch rejections, active authority epoch, recovery stage age, oldest missing accepted identity, replication send/redo queues and sample freshness, outbox age, consumer lag, provider pending age, backup age and restore verification timestamp. Alert on conflicting enabled writers as a correctness incident, regardless of HTTP availability. Avoid high-cardinality business IDs in metric labels; place them in access-controlled logs and durable evidence. Trace IDs are diagnostic, not financial identity. Expose per-cell SLOs and fleet aggregate; a healthy majority cannot conceal an impaired cell. Use independent synthetic probes for alternate ingress and receipt lookup. A missing telemetry signal is unknown, not healthy.

Example PromQL (custom metric names; instrument and validate before use):

```promql
max by (cell) (bank_recovery_stage_age_seconds)
max by (cell) (bank_oldest_unknown_payment_age_seconds)
sum by (cell) (rate(bank_write_epoch_rejected_total[5m]))
```

### Security and operational governance

Separate application, replication, recovery operator, backup administrator and independent verifier roles. Use workload identity, least privilege, private networking, TLS, managed keys where appropriate, audited break-glass access and two-person approval for destructive promotion. Test access to keys and certificates in recovery region without granting routine operators access to all data. Protect immutable copies from the same credential compromise as primary. Keep recovery journal and evidence outside the affected trust boundary. Pin infrastructure versions, signed artifacts and restore tools; test rollback compatibility. Define incident commander, financial owner, storage owner, network owner, communications lead and evidence recorder. Every step has entry/exit criteria; preserve timestamps and command results. Never include secrets or full account identifiers in shared incident reports.

### Incident runbooks

| Incident | Contain | Verify / recover | Exit criterion |
|---|---|---|---|
| Region unreachable | Disable new writes for affected cell | Independent fencing, candidate manifest, new epoch | One writer and exact history |
| Asymmetric partition | Stop automatic promotion | Probe both sides through independent path | Exclusive authority proven |
| Replica lag rising | Limit optional demand, preserve log | Inspect transport vs redo, restore capacity | Lag within objective and stable |
| Forced failover | Keep financial gate disabled | Assess lost accepted history, provider status | Missing obligations resolved |
| Old primary returns | Keep isolated | Preserve divergent history, rebuild replica | No stale writer access |
| DNS stale route | Keep old owner fenced | Inspect resolver and pool behavior | Stale attempts reject safely |
| Redis loss | Bound origin fallback | Rebuild epoch-scoped cache | SQL headroom and freshness verified |
| Broker metadata-only recovery | Preserve source outbox | Recreate consumers and replay approved gaps | Exact consumer evidence |
| Unknown provider outcome | Retain funds | Query original reference, manual review if necessary | Definitive evidence |
| Backup integrity failure | Stop unsafe restore | Select verified independent copy | Successful actual restore |
| Key unavailable | Isolate recovery environment | Authorized key recovery | Decryption and access verified |
| Logical corruption | Stop propagation where feasible | PITR and compare external evidence | Correct ledger and approved recovery |
| Control plane outage | Use pre-provisioned capacity | Avoid unsafe emergency provisioning | Existing service stable |
| Connection storm | Rate-limit reconnects | Jitter, bounded pools, staged ramp | Stable downstream occupancy |
| Regional failback | Treat as new migration | Reverse replication, fence, higher epoch | Verified owner and reconciliation |
| Telemetry unavailable | Do not assume health | Independent probes and durable evidence | Monitoring restored and evidence complete |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Correction |
|---|---|---|
| Two regions both own same account | Double spend | Single owner or proven serialization |
| Probe grants write permission | Split brain | Resource-enforced authority |
| DNS switch equals fencing | Old connections write | Independent isolation |
| Lease expiry assumed to stop worker | Stale effects | Validate fence in transaction |
| Restore old epoch | Token reuse | Non-regressing authority |
| Local gates on divergent copies | Dual writer | Physical/shared resource fencing |
| Force quorum blindly | Unsafe promotion | Approved platform procedure |
| Sync mode assumed zero loss | Hidden degraded mode | Verify required durability |
| Hardening equals redo | Stale reads | Separate metrics |
| Replica equals backup | Corruption replicated | Isolated PITR |
| VERIFYONLY equals restore | Untested recovery | Actual restore and CHECKDB |
| Backup keys only in primary | Cannot restore | Independent key recovery |
| Same admin for all copies | Correlated compromise | Separate trust boundaries |
| Untested immutable policy | Retention failure | Governed retention test |
| Global SLA inferred from zones | False confidence | Model shared dependencies |
| 100% standby utilization | Collapse during evacuation | Static reserve |
| Autoscaling only recovery plan | Control-plane dependency | Pre-provision critical capacity |
| Unbounded reconnects | Connection storm | Jitter and limits |
| Retry every timeout | Duplicate effects | Same-key verification |
| New provider ID after failover | Duplicate settlement | Original reference |
| Missing receipt means failure | Unsafe replay | Independent evidence |
| Release funds on timeout | Double spend | Retain unknown holds |
| Balance sums only | Duplicate/omitted legs hidden | Exact per-item reconciliation |
| Delete divergent copy | Evidence loss | Preserve read-only copy |
| Failback resets epoch | Stale grants revived | Higher epoch |
| Metadata DR means messages copied | Missing obligations | Data replication or replay |
| Broker offsets globally portable | Skipped/duplicate events | Namespace-aware checkpoints |
| Reset all offsets latest | Data loss | Verify committed progress |
| Cache authoritative balances | Overspending | SQL authority |
| Redis fence only | Fence loss | Durable authority |
| Global LWW balance | Lost updates | Correct transaction model |
| Cosmos ETag global lock | Local conflicts | Explicit ownership |
| Residency checked only on DB | Leakage via telemetry | Full data inventory |
| Shared global credential | Broad blast radius | Regional least privilege |
| Failover group cross-DB atomicity | Inconsistent history | Reconcile each boundary |
| HTTP 200 measures financial RTO | Premature recovery | Business verification |
| Ignore unknown requests | Hidden exposure | Track and resolve |
| Blind replay of archived events | Duplicate effects | Durable identity retention |
| Permanent emergency bypass | Security erosion | Audited expiry |
| No restore drills | Unverified RTO | Scheduled isolated drills |
| Run chaos in production first | Uncontrolled impact | Disposable then approved scope |
| Ignore stale metrics | False zero lag | Sample age and missing alarms |
| One global reporting watermark | Concealed incomplete cell | Per-cell completeness |
| One pool for batch and payments | Starvation | Reserved bulkheads |
| Retire old release immediately | Replay incompatibility | Version-compatible recovery |
| Recovery script not idempotent | Repeated promotion | Inspect durable journal |
| Treat RPO as actual loss | Misreport incident | Compare accepted manifest |
| Assume provider pending is rejection | Wrong release | Finality contract |
| Resume traffic all at once | Secondary collapse | Gradual ramp |
| Manual copy of secrets | Leakage and drift | Governed IaC and key recovery |
| Backup without dependency inventory | App cannot start | Restore full service graph |

## 09 — Testing and validation strategy

Use real-provider integration tests for transaction correctness; deterministic unit tests for recovery decision rules; controlled fault injection for operational behavior. Tests below are proposed, not executed. Every test records identity, epoch, input, expected effect, actual effect and independent evidence. Stop chaos if duplicate financial effects, unauthorized access, unbounded resource growth or missing evidence appears. Restore lab fixture before next test. For real regional drills require approved change window, blast-radius cap, abort authority and rollback/recovery plan; do not conduct destructive production tests from these examples.

| Test family | Cases | Required evidence |
|---|---|---|
| Ownership | stale epoch; future epoch; disabled gate; concurrent fence; concurrent promote; reused epoch | Only current enabled epoch commits |
| Idempotency | same key replay; changed amount; simultaneous nodes; response loss; late retry; duplicate message | One exact receipt/effect |
| Atomicity | failure after debit; account missing; insufficient funds; overflow; deadlock; cancellation | No partial transaction |
| Restore | full; full+log; PITR; missing log; wrong key; corrupt backup | Actual recovery or explicit blocked state |
| Replication | send lag; redo lag; disconnected secondary; synchronized planned failover; forced loss; old primary rejoin | Verified history and exclusive writer |
| Network | asymmetric partition; stale DNS; pooled connection; ingress failure; TLS expiry; alternate route | Safe stale rejection and secure recovery |
| Messaging | lost send ACK; lost consume ACK; duplicate EventId; changed payload; new EventId same business ID; broker history loss | No duplicate effect, gaps discoverable |
| Provider | timeout; pending; definitive reject; confirmation; expired dedup window; local history missing | Original reference and correct hold policy |
| Capacity | zone loss; region loss; cache outage; cold start; retry storm; backlog drain | Goodput and bounded occupancy |
| Governance | wrong operator; missing approval; stale journal; evidence tampering; prohibited residency; expired credential | Unauthorized recovery blocked |
| Observability | missing metrics; stale lag; trace sampling; clock skew; incomplete manifest; green dashboards with bad ledger | Evidence gap detected |
| Evolution | failback; schema mismatch; old worker; restored old gate; replay older event; version rollback | No authority regression or incompatible replay |

Architecture assertions: financial domain does not depend on routing or Redis; all writers use one resource gate; admin recovery identity separate; infrastructure policy blocks prohibited region; no direct public origin bypass; backup access independent of primary; manifests immutable and independent. Contract tests verify response semantics for rejection versus unknown outcome, stable identity and payload; do not assume 404 receipt means no effect during recovery. Property tests enumerate state-machine paths to ensure no promotion without fence+history and no reused epochs. Concurrency tests use separate processes and database sessions, record actual transaction outcomes, and reconcile exact postings after each race. Benchmark gates compare baseline and recovery with equivalent offered load and data, measure unique goodput and tail latency, not request count alone.

## 10 — Production readiness checklist

### Business and topology

- [ ] RPO defined per operation
- [ ] RTO defined per service state
- [ ] Financial invariants approved
- [ ] Tenant ownership mapped
- [ ] Regional dependencies inventoried
- [ ] Availability-zone independence verified
- [ ] Residency and sovereignty approved
- [ ] Shared failure domains analyzed
- [ ] Capacity reserve funded
- [ ] Fallback contract approved

### Authority and replication

- [ ] One authoritative write owner per boundary
- [ ] Independent fencing tested
- [ ] Recovery epoch cannot regress
- [ ] Stale API and worker rejected
- [ ] Required synchronous durability verified where applicable
- [ ] Forced-loss policy approved
- [ ] Send and redo lag monitored
- [ ] Unknown outcomes tracked durably
- [ ] Exact receipt identity retained
- [ ] No promotion from health probe alone

### Backup and recovery

- [ ] Full restore performed
- [ ] Log chain and PITR tested
- [ ] Backup checksums verified
- [ ] DBCC and business reconciliation performed
- [ ] Immutable copy retention validated
- [ ] Independent keys recoverable
- [ ] Separate recovery credentials tested
- [ ] Infrastructure artifacts recoverable
- [ ] Divergent copy evidence preserved
- [ ] Failback rehearsed with higher epoch

### Traffic and dependencies

- [ ] Ingress alternate path authenticated
- [ ] DNS and connection staleness tested
- [ ] Regional capacity measured under loss
- [ ] Connection budgets enforced
- [ ] Redis fallback bounded
- [ ] Regional messaging data recovery tested
- [ ] Outbox and inbox retention validated
- [ ] Provider reference preserved
- [ ] Accepted obligations prioritized
- [ ] Canary recovery and abort policy tested

### Operations and evidence

- [ ] Independent manifest reconciled
- [ ] Exact postings verified
- [ ] Provider status verified
- [ ] Consumer completeness checked
- [ ] Per-cell SLOs implemented
- [ ] Missing telemetry alerts configured
- [ ] Recovery journal protected
- [ ] Two-person approval implemented
- [ ] On-call ownership and escalation assigned
- [ ] Incident communications rehearsed

### Engineering verification

- [ ] Real SQL integration tests pass
- [ ] Concurrent duplicate tests pass
- [ ] Fencing race tests pass
- [ ] Lost acknowledgement tests pass
- [ ] Chaos drill abort criteria approved
- [ ] Benchmark baseline recorded
- [ ] Actual RPO and RTO measured
- [ ] Backlog clearance measured
- [ ] Security review completed
- [ ] Periodic DR rehearsal scheduled

## 11 — Architecture Decision Record (ADR-DS-017)

**Status:** Proposed; requires business, security, infrastructure and financial control approval.

**Context:** Banking workloads must tolerate regional disruption while preserving exclusive authority, durable accepted obligations and exact financial effects. Read availability and write safety have different failure semantics. Geographic constraints and latency budgets vary by tenant.

**Decision:** Use regional stamps and isolated cells; prefer active-active stateless compute and single financial write owner per consistency boundary. Use zone redundancy, then regional standby according to approved objectives. Choose required synchronous durability where latency and availability tradeoffs are acceptable; otherwise asynchronous replication with explicit exposure and recovery controls. Use Front Door or Traffic Manager according to ingress requirements, never as financial authority. Keep Redis derived. Use durable outbox/inbox and stable provider references. Allocate higher recovery epochs only after independent fencing and history verification. Maintain isolated immutable backups, actual PITR tests, static stability and independent financial reconciliation. Failback is a new governed migration.

**Alternatives:** Single region with backups (lower cost, longer regional recovery); hot standby (higher reserve cost); multi-writer overlapping financial storage (requires proven serialization/conflict model); disjoint regional cells (cross-cell workflow complexity); pilot light (control-plane provisioning risk). Reject unrestricted last-write-wins for balances.

**Consequences:** Some writes are unavailable during uncertain ownership; synchronous distance adds latency; standby capacity and independent evidence increase cost. Operational complexity increases and requires drills, role separation, history retention and measured RTO. Local gate simulation does not establish actual independent cross-region fencing.

**Review triggers:** New jurisdiction, changed financial invariants, region or provider topology change, observed RPO/RTO breach, unverified restore, major replication upgrade, repeated capacity incident, compromised authority or new external settlement contract.

**Reusable ADR template:** Context and scope; business invariants; fault model; alternatives; selected topology; authority and fencing; replication and loss policy; residency; capacity; backup and restore; recovery sequence; evidence and SLOs; costs and risks; test results; approval owners; review date.

## 12 — Official references and further reading

Selected product semantics verified via Microsoft documentation on 2026-12-11. Remaining links are further reading, not individually verified in this session. Check exact versions, SKUs, regions and prerequisites before deployment.

1. [SQL Server AG failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups)
2. [SQL Server AG overview](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server)
3. [Forced AG failover](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/perform-a-forced-manual-failover-of-an-availability-group-sql-server)
4. [Distributed availability groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/configure-distributed-availability-groups)
5. [Azure SQL failover groups](https://learn.microsoft.com/en-us/azure/azure-sql/database/failover-group-sql-db)
6. [Azure SQL reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-sql-database)
7. [AG replica states DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-hadr-database-replica-states-transact-sql)
8. [Cosmos DB consistency](https://learn.microsoft.com/en-us/azure/cosmos-db/consistency-levels)
9. [Cosmos DB disaster recovery](https://learn.microsoft.com/en-us/azure/cosmos-db/disaster-recovery-guidance)
10. [Service Bus Geo-Replication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-geo-replication)
11. [Service Bus Geo-DR](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-geo-dr)
12. [Service Bus reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-service-bus)
13. [Azure multi-region DR guidance](https://learn.microsoft.com/en-us/azure/well-architected/design-guides/disaster-recovery)
14. [Deployment stamps](https://learn.microsoft.com/en-us/azure/architecture/patterns/deployment-stamp)
15. [Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead)
16. [Front Door routing](https://learn.microsoft.com/en-us/azure/frontdoor/routing-methods)
17. [Secure Front Door](https://learn.microsoft.com/en-us/azure/frontdoor/secure-front-door)
18. [Traffic Manager routing](https://learn.microsoft.com/en-us/azure/traffic-manager/traffic-manager-routing-methods)
19. [Azure multi-region service support](https://learn.microsoft.com/en-us/azure/reliability/regions-multiregion-support)
20. [Cosmos conflict resolution](https://learn.microsoft.com/en-us/azure/cosmos-db/conflict-resolution-policies)
21. [Cosmos multi-region writes](https://learn.microsoft.com/en-us/azure/cosmos-db/how-to-multi-master)
22. [Cosmos transactions](https://learn.microsoft.com/en-us/azure/cosmos-db/nosql/database-transactions-optimistic-concurrency)
23. [SQL Server backup and restore](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/back-up-and-restore-of-sql-server-databases)
24. [SQL Server point-in-time restore](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/restore-a-sql-server-database-to-a-point-in-time-full-recovery-model)
25. [SQL Server backup checksums](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/possible-media-errors-during-backup-and-restore-sql-server)
26. [Azure Blob immutable storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview)
27. [Azure SQL automated backups](https://learn.microsoft.com/en-us/azure/azure-sql/database/automated-backups-overview)
28. [Cosmos continuous backup](https://learn.microsoft.com/en-us/azure/cosmos-db/continuous-backup-restore-introduction)
29. [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
30. [Redis WAIT](https://redis.io/docs/latest/commands/wait/)
31. [Redis persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/)
32. [Redis Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
33. [Raft paper](https://raft.github.io/raft.pdf)
34. [Google SRE cascading failures](https://sre.google/sre-book/addressing-cascading-failures/)
35. [Google SRE disaster recovery testing](https://sre.google/workbook/disaster-recovery/)
36. [AWS static stability](https://aws.amazon.com/builders-library/static-stability-using-availability-zones/)
37. [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit)
38. [.NET HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
39. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
40. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
41. [SQL Server sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
42. [ASP.NET Core health checks](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/health-checks)
43. [Azure Chaos Studio](https://learn.microsoft.com/en-us/azure/chaos-studio/chaos-studio-overview)
44. [Azure Well-Architected reliability](https://learn.microsoft.com/en-us/azure/well-architected/reliability/)
45. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
46. [Kafka documentation](https://kafka.apache.org/documentation/)
47. [Event Hubs reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-event-hubs)
48. [BenchmarkDotNet](https://benchmarkdotnet.org/)
49. [k6 documentation](https://grafana.com/docs/k6/latest/)
50. [Testcontainers for .NET](https://dotnet.testcontainers.org/)

### Handbook continuity

- [SQL Server HA and DR](sql-server-high-availability-disaster-recovery-decision-guide.md)
- [Distributed foundations](distributed-systems-fundamentals-decision-guide.md)
- [Replication and consistency](distributed-data-replication-consistency-decision-guide.md)
- [Consensus and coordination](distributed-consensus-coordination-decision-guide.md)
- [Saga patterns](distributed-transactions-saga-patterns-decision-guide.md)
- [Messaging](distributed-messaging-event-driven-architecture-decision-guide.md)
- [Sharding](distributed-data-partitioning-sharding-decision-guide.md)
- [Gateway](distributed-service-discovery-load-balancing-api-gateway-decision-guide.md)
- [Resilience](distributed-resilience-fault-tolerance-decision-guide.md)
- [Idempotency](distributed-idempotency-deduplication-retry-decision-guide.md)
- [Workflow](distributed-workflow-orchestration-state-machines-decision-guide.md)
- [Scheduling](distributed-scheduling-job-processing-decision-guide.md)
- [Observability](distributed-observability-troubleshooting-decision-guide.md)

**Validation status:** Markdown structure checked programmatically. Runtime examples, diagrams, actual cloud deployment, backup restore, failover, chaos and benchmarks have not been executed. Core API fixed tenant and synthetic accounts; production authentication, independent recovery authority, real regional replication, complete external settlement, durable external manifests and automated orchestration are implementation extensions. Do not treat this guide as evidence of achieved RPO/RTO.
