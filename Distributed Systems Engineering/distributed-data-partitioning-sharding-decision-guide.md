# Distributed Data Partitioning & Sharding Decision Guide

**Phase 03 — Distributed Systems Engineering Handbook | Guide 07 | ADR-DS-007**

Baseline: C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 compatibility 160, Redis Cluster. Synthetic SGD banking examples. Status: proposed reference architecture, not production certification. The labs are source listings and experiments to assemble, not a separately delivered repository. No knowledge assessment.

Related guides: [Fundamentals](distributed-systems-fundamentals-decision-guide.md), [Communication](distributed-communication-network-protocols-decision-guide.md), [Replication](distributed-data-replication-consistency-decision-guide.md), [Consensus](distributed-consensus-coordination-decision-guide.md), [Sagas](distributed-transactions-saga-patterns-decision-guide.md), [Messaging](distributed-messaging-event-driven-architecture-decision-guide.md), [SQL partitioning](sql-server-data-partitioning-scalability-decision-guide.md), [Backend capstone](backend-enterprise-reference-architecture-decision-guide.md).

## 01 — Core principles and mental models

Partitioning divides a dataset; replication copies it. Sharding places horizontal subsets under separately routable storage ownership. SQL table partitions within one database do not automatically provide independent servers, transaction domains or failure isolation. Vertical partitioning separates columns or functional data groups; horizontal partitioning separates rows of similar shape. Database-per-service separates business ownership, which is not necessarily sharding. A shard may itself have multiple replicas, table partitions and indexes.

| Term | Meaning | Banking example |
|---|---|---|
| Logical partition | Application-defined grouping | Tenant/account |
| Physical shard | Storage and execution placement | SQL database A |
| Routing key | Input used to locate owner | Tenant and account |
| Placement map | Durable mapping of ranges or buckets | Bucket 12 → A, epoch 8 |
| Replica | Copy of a shard | A secondary |
| Ownership epoch | Monotonically increasing authority generation | A rejects writes after migration |
| Colocation | Place related records in same local transaction | Account and its postings |
| Resharding | Change placement or partition boundaries | Move bucket 12 to B |

### Why shard?

Measure the actual constraint first: CPU, log hardening, data size, buffer pool, I/O, lock contention, connection count, maintenance duration, geographic latency, tenant isolation or regulatory placement. Scale-up, query optimization, archiving, read replicas and workload isolation may solve the problem without distributed transactions. A single hot account with serialized debits is not made faster merely by adding shards. Splitting that account's balance into independently writable copies can break its invariant.

```mermaid
flowchart LR
 C[Client] --> R[Trusted router]
 R --> M[Versioned directory]
 R --> A[Shard A primary]
 R --> B[Shard B primary]
 A --> AR[Replica A]
 B --> BR[Replica B]
 A --> E[Outbox integration]
 B --> E
 E --> Q[Derived global read model]
```

### Design the invariant before the key

Every account has exactly one write authority. Every accepted payment has a stable operation identity and immutable amount/currency/source/destination. A local transfer commits both signed postings and receipt atomically. Across shards a durable reservation and settlement workflow replaces the assumption of global local ACID. Pending obligations must be visible and reconcilable. Never approve from a cached balance, treat a missing replica receipt as proof of absence, or reissue an ambiguous payment with a fresh identity.

Tenant ID is an authorization boundary, not merely a distribution key. A global account ID without a tenant predicate does not authorize access. Residency applies to backups, replicas, logs, telemetry, queues and analytics as well as primary rows. A hash of personal data may still be sensitive. Routing decisions must use trusted identity and authorized resources, not a user-selected connection string.

## 02 — Architecture and internal mechanisms

### 2.1 Key choice and placement

| Strategy | Lookup | Strength | Failure mode |
|---|---|---|---|
| Range | Ordered boundary search | Range scans and locality | Time-based append hotspot |
| Hash modulo N | Stable hash mod N | Simple point routing | Large movement on N change |
| Fixed virtual buckets | Hash mod fixed B, map bucket to owner | Cheap incremental migration | Directory availability |
| Consistent hash ring | Successor of key hash | Expected limited movement | Uneven token ownership |
| Rendezvous (HRW) | Highest score among nodes | Simple stable assignment | O(N) scoring |
| Directory | Explicit key/range mapping | Placement control | Stale mappings |
| Geographic | Residency/region then subpartition | Locality and compliance | Regional skew and cross-region transfers |

Key design evaluates cardinality, request distribution, write rate, growth, query selectivity, immutability, data residency and transaction colocation. High cardinality alone is insufficient: one merchant can generate 60% of traffic. Use stable canonical encoding, documented hash algorithm and version. Do not use .NET GetHashCode for persistent placement; process-dependent hashing and implementation changes invalidate routes. Do not hash a mutable email address. Choose a fixed bucket count with enough move granularity but manageable metadata; directory is authoritative, not a recalculated hash ring during migration.

Range intervals should be half-open [start,end), disjoint and exhaustive. Splitting [0,100) at 40 produces [0,40), [40,100). For consistent hashing, sort tokens clockwise on an unsigned ring, route to the first token >= key hash or wrap to the first. With independent uniform tokens, adding one equal-capacity node to N nodes ideally moves about 1/(N+1) of keys; variance depends on tokens and workload. Virtual nodes assign multiple tokens to each physical owner; weighted token counts approximate capacity. HRW computes a score per (key,node), selects maximum, ties by stable node ID. Weighted HRW may use minimum -ln(U)/weight with independent uniform U in (0,1]; simply multiplying raw hash by weight biases results. Neither algorithm authorizes a write: ownership map and epoch do.

```mermaid
flowchart TB
 K[Canonical key] --> H[Stable hash]
 H --> V[Fixed virtual bucket]
 V --> D[Directory: owner and epoch]
 D --> A[Shard A: gate epoch 7]
 D --> B[Shard B: gate epoch 9]
 A --> T[Local transaction]
 B --> T
```

### 2.2 Hot partitions and noisy neighbors

Measure per-shard CPU, log bytes/s, IOPS, p99, queue length, connections, storage growth, locks and top-key frequency. Coefficient of variation = standard deviation / mean; max-to-mean ratio exposes worst owner. Compare workload weights rather than only row counts. Isolate a whale tenant onto a dedicated shard, split its independent accounts, salt append-only telemetry keys (query must fan out), aggregate upstream, enforce per-tenant concurrency and quotas. Never salt authoritative account balances unless rights are explicitly subdivided. Read replicas help read hotspots, not serialized write hotspots. Separate premium tenants, region boundaries and regulatory workloads; reserve migration capacity. Avoid moving a hotspot repeatedly by using hysteresis, minimum residence and cooldown.

### 2.3 Routing and query execution

Point request resolves authorized key to owner + epoch. Cache directory entries briefly, invalidate on change, refresh on stale-epoch rejection, retry same identity only within a deadline. Never trust cached placement for authority. Directory must be strongly consistent for changes, backed up and recoverable. A shard checks its local write gate in the same transaction as effects. Reads have independent freshness contracts: strict receipt lookup uses verified current owner, derived reports can return explicit watermark. A stale route may lead to a fenced source; it must not produce an authoritative success or false 404. Cache negative results carefully.

Scatter-gather sends a query to a known snapshot of owners, bounded concurrency, merges results. Partial results must identify missing shards and must not be presented as a complete balance. Global top K: fetch K per shard with identical total ordering, merge, take K. Global offset pagination is expensive and unstable under mutation; keyset cursor must include sort key, tie-breaker, map generation and possibly snapshot watermark. Across shard moves, prevent duplicate rows or omissions by fixing ownership generation or retrying the report. A consistent global snapshot requires a defined protocol, not simultaneous SELECTs.

Distributed aggregation: SUM and COUNT combine directly for disjoint inputs; AVG = sum of sums / sum of counts, not mean of means. MIN/MAX combine extrema; exact COUNT DISTINCT requires global deduplication unless domains disjoint; approximate sketches have error bounds. Median and percentiles cannot be computed by averaging shard percentiles. Distributed joins: colocate by join key, broadcast a small immutable dimension, repartition/shuffle both sides or use a derived model; compare bytes transferred, skew and snapshot consistency. Never fetch an unbounded dataset into API memory.

Local indexes enforce uniqueness only inside their scope. Global secondary index is an independently maintained lookup (e.g., external reference → account), with lag and repair; if global uniqueness is required use authoritative registry with conditional insert and durable workflow, or allocate disjoint namespaces. A stale index must be verified against owner and tenant. Derived index deletion needs tombstones or ordered versions. Index lookup is not authorization.

```mermaid
flowchart LR
 R[Report coordinator] --> A[Shard A partial sum/count]
 R --> B[Shard B partial sum/count]
 R --> C[Shard C partial sum/count]
 A --> M[Merge with completeness manifest]
 B --> M
 C --> M
 M --> O[Result with watermark]
```

### 2.4 Globally unique identities

UUIDv7 per RFC 9562 contains Unix milliseconds and random/counter bits; .NET Guid.CreateVersion7 is available in the baseline. It improves time locality in canonical byte ordering, but SQL Server uniqueidentifier comparison is not RFC byte ordering, and a UUID timestamp is not a commit sequence. Use uniqueness constraints and preserve original ID across retries. Snowflake-style layout often uses 41 timestamp bits, 10 worker bits, 12 sequence bits (63 bits total): 4096 IDs/ms/worker, about 69.7 years from custom epoch. This is a design convention, not a universal standard. Clock rollback must stop/wait or use an explicitly safe logical time strategy; worker ID reuse must be fenced and durable. Sequence allocation: allocate blocks from durable registry, never reuse on crash; gaps normal. A block of 1000 at 100k IDs/s requires about 100 allocations/s. Sequence allocation order does not imply commit order. Composite (tenant, local ID) works where global identity unnecessary.

### 2.5 Cross-shard transactions

Same-shard operations use local ACID. Distributed 2PC only where compatible enlisted resources and operational recovery justify it. For independent services use Saga with reservation, durable intent and idempotent remote acceptance. A debit and credit written independently without durable workflow may lose or create money. For a transfer of 12500 minor units: source reserves 12500, source captures into an outbound clearing account, target posts from inbound clearing to beneficiary, source records evidence of completion. The two clearing legs reconcile globally; during transit their imbalance corresponds to outstanding obligation. This is a simplified subledger, not a complete general ledger. Never release source funds after target outcome becomes ambiguous. Reversals are new authorized entries, not deleting history. Destination acceptance must be immutable and tied to the original transfer identity. Currency conversion requires explicit FX contract, rounding and separate currency balances.

```mermaid
sequenceDiagram
 participant S as Source shard
 participant W as Durable worker
 participant D as Destination shard
 S->>S: Reserve and capture into clearing
 S->>S: Commit outbound obligation
 W->>D: Stable transfer ID and payload
 D->>D: Atomic credit and inbox receipt
 D-->>W: Durable destination receipt
 W->>S: Record confirmed delivery
 Note over S,D: Timeout retains obligation; retry same ID
```

### 2.6 Online resharding and ownership protocol

A directory record includes bucket, source, target, epoch, state, migration ID and expected version. State progression: Active → Copying → CatchingUp → Frozen → Verified → TargetEnabled → Published → Retired. Source remains only writer until freeze. Take a consistent snapshot with CDC boundary; replay changes from a documented starting position, preserving transaction boundaries, deletes, versions and idempotency receipts. CDC is not a general backup or message broker. SQL Server CDC uses log sequence positions and capture jobs; check retention and cleanup before starting, detect gaps, restart snapshot if necessary. Do not infer transaction order from wall clocks or identity values. Snapshot/CDC handoff must be proven for chosen tooling; an arbitrary SELECT plus current max LSN is not sufficient.

Freeze source gate by taking the same transaction lock as writers; wait for active mutations and worker claims to drain. Capture final watermark, apply through it, validate exact key sets, payloads, totals, counts, pending obligations, receipts and tombstones. Target remains disabled until source freeze is durable and verified. Advance epoch; enable target; publish map with CAS. A crash between target enable and map publish causes temporary unavailability, not two writers. Recover by inspecting persisted migration state and resource gates. After target accepts writes, rollback means a new migration with a higher epoch and reverse synchronization, never blindly re-enable source. Freeze all mutation paths, including background workers, admin scripts, retries, repair jobs and incoming transfer credit. Preserve deduplication and reconciliation evidence. Retain source read-only until audit and rollback window close, then securely retire. Recovery from backup requires non-regressing authority generation from an independent trusted control plane; local restored epoch alone is insufficient.

```mermaid
stateDiagram-v2
 [*] --> Active
 Active --> Copying
 Copying --> CatchingUp
 CatchingUp --> Frozen
 Frozen --> Verified
 Verified --> TargetEnabled
 TargetEnabled --> Published
 Published --> Retired
 Copying --> Active: Abort before freeze
 Frozen --> Active: Governed abort before target enable
```

Split and merge are special cases of moving subsets: use disjoint child intervals, preserve global identities, route every key exactly once, verify old range coverage and new range coverage. For a merge, freeze all source ranges or move independent fixed buckets one at a time. Never assume two source epochs can be compared without the corresponding bucket identity. Independent shard failover uses the replication/fencing principles from Guides 03–04; resharding is placement change, failover is authority recovery.

### 2.7 Product-specific implementation notes

SQL Server: independent databases/instances with application routing, local table partitioning for manageability, per-shard HA and backups. Azure SQL elastic database tools provide shard maps and data-dependent routing; do not assume every SQL Server installation includes those services. SQL Server partition switching requires compatible aligned structures and constraints and is not cross-server shard migration. Cross-database queries or linked servers are not a general scalable distributed query plan. Treat central directory database as critical control plane.

Redis Cluster: 16,384 hash slots, CRC16(key) mod 16384, hash tag uses first nonempty valid brace pair according to cluster specification. Multi-key commands generally require same slot; `{tenant:7:account:42}:summary` and `{tenant:7:account:42}:revision` colocate. Avoid tagging every tenant key identically if tenant is hot. MOVED signals current owner; ASK is temporary migration redirection, use ASKING for redirected request. Cluster-aware client handles topology; do not hard-code node endpoints as authority. Redis replication is asynchronous; cluster failover may lose writes. Keep Redis derived.

Azure Cosmos DB for NoSQL: logical partition is determined by full partition key value; physical partitions managed by service. Typical limits documented for standard logical partitions are 20 GB, and physical partitions up to 50 GB and 10,000 RU/s (verify current account/service limits). Hierarchical partition keys support up to three levels and prefix routing; full key remains transaction scope. Example `/tenantId`, `/accountId`, `/period` distributes a large tenant, but cross-account transactional batches are not thereby enabled. Low-cardinality first prefix may constrain growth and initially concentrate writes. Use diagnostics, normalized RU consumption and hot-partition monitoring. Point reads require id plus full key; queries missing key can fan out. Change partition key by copying to new container and controlled migration, not an in-place key mutation. Global secondary index features depend on current availability and account configuration; verify before relying on them.

## 03 — Capability comparison matrices

| Need | Preferred | Avoid |
|---|---|---|
| Local account invariant | Account-owned shard | Independent writable balance copies |
| Entire tenant small | Tenant-based placement | Premature account-level fan-out |
| Whale tenant | Dedicated placement or account buckets | Uniform tenant assumptions |
| Time-based audit archive | Range partitions within shard | Date key for active balance writes |
| Global report | Derived model with watermarks | Unbounded synchronous fan-out |
| Point lookup by alternate ID | Verified global index | Treat index as authoritative |
| Multi-region residency | Geographic directory | Hashing across forbidden regions |
| Online migration | Snapshot + CDC + fenced cutover | Uncontrolled dual writes |
| Cache scale | Redis Cluster | Cache as ledger |
| Cross-shard transfer | Durable clearing workflow | Two independent untracked updates |

| Architecture | Scale-out writes | Local joins | Global atomicity | Operations |
|---|---|---|---|---|
| Single SQL database | Limited | Strong | Local ACID | Lowest |
| Table partitioned SQL | Same engine limits | Strong | Local ACID | Moderate |
| Sharded SQL | By independent keys | Colocated only | Explicit protocol | High |
| Managed partitioned NoSQL | Service-managed | Partition-oriented | Scoped | High design complexity |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A{Measured single-store limit?} -->|No| B[Optimize and retain local transactions]
 A -->|Yes| C{Read-only pressure?}
 C -->|Yes| D[Read replica or derived model]
 C -->|No| E{Independent invariants by key?}
 E -->|No| F[Redesign business boundary or scale up]
 E -->|Yes| G{Residency or dedicated tenants?}
 G -->|Yes| H[Directory and geographic placement]
 G -->|No| I[Stable hash buckets with directory]
 H --> J[Prove routing, fencing and migration]
 I --> J
```

Before acceptance, collect 30 days of representative key frequencies, query shapes, transaction boundaries, growth and outage budgets. Estimate fraction of commands crossing shards. If most commands cross, change key or model before adopting sharding. Evaluate skew under peak and failover, not average. Record allowed stale reads and report completeness. Choose shard capacity based on tested goodput and recovery headroom. Specify unique ID scheme, authorization, migration rollback and reconciliation before building router.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment, stable routing and distribution

Use disposable local databases `ShardA`, `ShardB`, `ShardDirectory` on SQL Server 2022. Two databases on one instance demonstrate separate transactions, not independent host failure. For real fault experiments run independent instances with separate volumes and connections. On Apple Silicon use a supported remote x64 SQL Server environment rather than assuming native SQL Server container support. Install .NET 10 SDK and Docker on an appropriate host. Never expose lab SQL or unauthenticated APIs publicly. Pin reviewed package and image versions before execution.

```bash
dotnet new sln -n ShardLab
dotnet new classlib -n Routing -f net10.0
dotnet new web -n Node -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Routing Node Tests
dotnet add Node reference Routing
dotnet add Tests reference Routing
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add Node package StackExchange.Redis
```

Resolve and lock exact versions (`dotnet restore --use-lock-file`, then CI `--locked-mode`); wildcard here is bootstrap only. Use user-secrets or environment configuration for connection strings. C# source below uses deterministic UTF-8 canonical keys with invariant integer formatting, SHA-256 and big-endian 64-bit score. Put in Routing/Placement.cs.

```csharp
using System.Buffers.Binary;
using System.Globalization;
using System.Security.Cryptography;
using System.Text;
namespace Routing;
public static class Placement
{
    public static ulong Hash(string s) => BinaryPrimitives.ReadUInt64BigEndian(
        SHA256.HashData(Encoding.UTF8.GetBytes(s)));
    public static int Bucket(long tenant, long account, int count = 1024)
    {
        ArgumentOutOfRangeException.ThrowIfNegativeOrZero(count);
        var key = FormattableString.Invariant($"v1:{tenant}:{account}");
        return (int)(Hash(key) % (ulong)count);
    }
    public static string Rendezvous(string key, IEnumerable<string> nodes) =>
        nodes.Distinct(StringComparer.Ordinal)
             .OrderByDescending(n => Hash($"{key.Length}:{key}:{n}"))
             .ThenBy(n => n, StringComparer.Ordinal).First();
    public static string Ring(string key, IEnumerable<string> nodes, int vnodes)
    {
        ArgumentOutOfRangeException.ThrowIfNegativeOrZero(vnodes);
        var ring = nodes.Distinct(StringComparer.Ordinal)
          .SelectMany(n => Enumerable.Range(0, vnodes).Select(i =>
            (Token: Hash(FormattableString.Invariant($"{n.Length}:{n}:{i}")), Node:n)))
          .OrderBy(x => x.Token).ThenBy(x => x.Node,StringComparer.Ordinal).ToArray();
        if (ring.Length == 0) throw new ArgumentException("No nodes");
        var h = Hash(key);
        foreach(var x in ring) if(x.Token >= h) return x.Node;
        return ring[0].Node;
    }
}
```

Experiment: generate 100,000 keys, compare histogram, max/mean, coefficient of variation, moved fraction when adding D to A/B/C. For modulo compare hash %3 vs %4, expected movement around 75%; HRW expected 25%. For ring compare 1, 32, 128 virtual nodes and measure variance. Use identical key set, fixed node IDs, no random process-dependent hash. These are expected theoretical values, not benchmark measurements. Ring implementation rebuilds per call for clarity; production builds immutable sorted token array once and binary searches.

### Lab B — Directory and shard-local write gates

Run in directory DB:

```sql
CREATE TABLE dbo.Route(
 Bucket int NOT NULL PRIMARY KEY, Owner varchar(20) NOT NULL,
 Epoch bigint NOT NULL CHECK(Epoch>0),
 Phase varchar(20) NOT NULL CHECK(Phase IN('Active','Moving')),
 Version rowversion NOT NULL);
INSERT dbo.Route(Bucket,Owner,Epoch,Phase) VALUES(0,'A',1,'Active'),(1,'B',1,'Active');
```

Lab uses explicit account directory convention account 100 → bucket 0, account 200 → bucket 1; algorithm experiments above are separate. For a production fixed-bucket mapping use the same versioned hash on every router and seed actual bucket IDs. Never let callers choose the bucket. Run the following schema independently on both shards. Bucket included in primary keys to make migration explicit; account identity must be globally assigned and never reused. Each shard has one ordinary account and one local clearing account (account 0) per bucket. Clearing balances may be negative. All amounts are signed SGD minor units. `Gate` is the first lock of every mutation.

```sql
CREATE TABLE dbo.Gate(Bucket int PRIMARY KEY, Epoch bigint NOT NULL CHECK(Epoch>0), Enabled bit NOT NULL);
CREATE TABLE dbo.Account(
 Bucket int NOT NULL, Tenant bigint NOT NULL, AccountId bigint NOT NULL,
 Opening bigint NOT NULL, Balance bigint NOT NULL,
 PRIMARY KEY(Bucket,Tenant,AccountId), FOREIGN KEY(Bucket) REFERENCES dbo.Gate(Bucket),
 CHECK(AccountId=0 OR Balance>=0));
CREATE TABLE dbo.Transfer(
 Bucket int NOT NULL,Tenant bigint NOT NULL,Id uniqueidentifier NOT NULL,
 SourceAccount bigint NOT NULL,DestBucket int NOT NULL,DestAccount bigint NOT NULL,
 Amount bigint NOT NULL CHECK(Amount>0),
 State varchar(12) NOT NULL CHECK(State IN('Pending','Delivered')),
 PRIMARY KEY(Bucket,Tenant,Id));
CREATE TABLE dbo.Inbox(
 Bucket int NOT NULL,Tenant bigint NOT NULL,Id uniqueidentifier NOT NULL,
 SourceBucket int NOT NULL,SourceAccount bigint NOT NULL,DestAccount bigint NOT NULL,
 Amount bigint NOT NULL CHECK(Amount>0), PRIMARY KEY(Bucket,Tenant,Id));
CREATE TABLE dbo.Posting(
 Bucket int NOT NULL,Tenant bigint NOT NULL,Id uniqueidentifier NOT NULL,
 Leg char(1) NOT NULL CHECK(Leg IN('S','D')), Line tinyint NOT NULL CHECK(Line IN(1,2)),
 AccountId bigint NOT NULL, Delta bigint NOT NULL CHECK(Delta<>0),
 PRIMARY KEY(Bucket,Tenant,Id,Leg,Line),
 FOREIGN KEY(Bucket,Tenant,AccountId) REFERENCES dbo.Account(Bucket,Tenant,AccountId));
CREATE TABLE dbo.Outbox(
 Bucket int NOT NULL,Tenant bigint NOT NULL,Id uniqueidentifier NOT NULL,
 Created datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(Bucket,Tenant,Id), FOREIGN KEY(Bucket,Tenant,Id) REFERENCES dbo.Transfer(Bucket,Tenant,Id));
```

On A seed bucket 0, on B seed bucket 1:

```sql
-- Shard A
INSERT dbo.Gate VALUES(0,1,1);
INSERT dbo.Account VALUES(0,1,100,100000,100000),(0,1,0,0,0);
-- Shard B (execute separately)
-- INSERT dbo.Gate VALUES(1,1,1);
-- INSERT dbo.Account VALUES(1,1,200,50000,50000),(1,1,0,0,0);
```

### Lab C — Atomic source capture and durable cross-shard obligation

Run on both shards. This simplified workflow captures source funds immediately to clearing rather than implementing a separate hold; Guide 05 covers reservation-first. No cancellation after capture without a new governed reversal. `Pending` means captured at source, destination not yet verified. Each procedure owns its transaction and rejects ambient transactions. Use a shared serializing gate lock for simplicity; this limits write throughput per bucket, explicitly benchmark alternatives (shared gate lock plus per-account/request locks) before production. All code paths must enforce same lock order. A caller must be authorized and source account/destination route validated before this trusted procedure. Lab fixed tenant, source account mapping; no real identity provider.

```sql
CREATE OR ALTER PROCEDURE dbo.Capture
 @Bucket int,@Epoch bigint,@Tenant bigint,@Id uniqueidentifier,
 @Source bigint,@DestBucket int,@Dest bigint,@Amount bigint,@Fault bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction ownership',1;
 IF @Bucket IS NULL OR @Epoch IS NULL OR @Tenant IS NULL OR @Id IS NULL OR
    @Source IS NULL OR @DestBucket IS NULL OR @Dest IS NULL OR @Amount IS NULL OR
    @Source<=0 OR @Dest<=0 OR @Bucket=@DestBucket OR @Amount<=0
    THROW 51001,'Invalid instruction',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Gate WITH(UPDLOCK,HOLDLOCK)
   WHERE Bucket=@Bucket AND Epoch=@Epoch AND Enabled=1) THROW 51002,'Stale route',1;
 IF EXISTS(SELECT 1 FROM dbo.Transfer WHERE Bucket=@Bucket AND Tenant=@Tenant AND Id=@Id)
 BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Transfer WHERE Bucket=@Bucket AND Tenant=@Tenant AND Id=@Id
     AND SourceAccount=@Source AND DestBucket=@DestBucket AND DestAccount=@Dest AND Amount=@Amount)
     THROW 51003,'Identity conflict',1;
   COMMIT; RETURN;
 END;
 UPDATE dbo.Account SET Balance=Balance-@Amount
 WHERE Bucket=@Bucket AND Tenant=@Tenant AND AccountId=@Source AND Balance>=@Amount;
 IF @@ROWCOUNT<>1 THROW 51004,'Unavailable funds or account',1;
 IF @Fault=1 THROW 51005,'Lab injected rollback',1;
 UPDATE dbo.Account SET Balance=Balance+@Amount
 WHERE Bucket=@Bucket AND Tenant=@Tenant AND AccountId=0;
 IF @@ROWCOUNT<>1 THROW 51006,'Missing clearing account',1;
 INSERT dbo.Transfer VALUES(@Bucket,@Tenant,@Id,@Source,@DestBucket,@Dest,@Amount,'Pending');
 INSERT dbo.Posting VALUES(@Bucket,@Tenant,@Id,'S',1,@Source,-@Amount),
                          (@Bucket,@Tenant,@Id,'S',2,0,@Amount);
 INSERT dbo.Outbox(Bucket,Tenant,Id) VALUES(@Bucket,@Tenant,@Id);
 COMMIT;
 END TRY BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.Credit
 @Bucket int,@Epoch bigint,@Tenant bigint,@Id uniqueidentifier,
 @SourceBucket int,@Source bigint,@Dest bigint,@Amount bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction ownership',1;
 IF @Bucket IS NULL OR @Epoch IS NULL OR @Tenant IS NULL OR @Id IS NULL OR
    @SourceBucket IS NULL OR @Source IS NULL OR @Dest IS NULL OR @Amount IS NULL OR
    @Source<=0 OR @Dest<=0 OR @SourceBucket=@Bucket OR @Amount<=0 THROW 51001,'Invalid instruction',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Gate WITH(UPDLOCK,HOLDLOCK)
   WHERE Bucket=@Bucket AND Epoch=@Epoch AND Enabled=1) THROW 51002,'Stale route',1;
 IF EXISTS(SELECT 1 FROM dbo.Inbox WHERE Bucket=@Bucket AND Tenant=@Tenant AND Id=@Id)
 BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WHERE Bucket=@Bucket AND Tenant=@Tenant AND Id=@Id
     AND SourceBucket=@SourceBucket AND SourceAccount=@Source AND DestAccount=@Dest AND Amount=@Amount)
     THROW 51003,'Identity conflict',1;
   COMMIT; RETURN;
 END;
 UPDATE dbo.Account SET Balance=Balance-@Amount WHERE Bucket=@Bucket AND Tenant=@Tenant AND AccountId=0;
 IF @@ROWCOUNT<>1 THROW 51006,'Missing clearing account',1;
 UPDATE dbo.Account SET Balance=Balance+@Amount WHERE Bucket=@Bucket AND Tenant=@Tenant AND AccountId=@Dest;
 IF @@ROWCOUNT<>1 THROW 51007,'Missing destination',1;
 INSERT dbo.Inbox VALUES(@Bucket,@Tenant,@Id,@SourceBucket,@Source,@Dest,@Amount);
 INSERT dbo.Posting VALUES(@Bucket,@Tenant,@Id,'D',1,0,-@Amount),
                          (@Bucket,@Tenant,@Id,'D',2,@Dest,@Amount);
 COMMIT;
 END TRY BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkDelivered
 @Bucket int,@Epoch bigint,@Tenant bigint,@Id uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction ownership',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Gate WITH(UPDLOCK,HOLDLOCK)
 WHERE Bucket=@Bucket AND Epoch=@Epoch AND Enabled=1) THROW 51002,'Stale route',1;
 UPDATE dbo.Transfer SET State='Delivered' WHERE Bucket=@Bucket AND Tenant=@Tenant AND Id=@Id;
 IF @@ROWCOUNT<>1 THROW 51008,'Missing transfer',1;
 COMMIT;
 END TRY BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
```

`Credit` and `MarkDelivered` are trusted worker-only procedures; they must never be exposed to arbitrary API input. The worker verifies exact destination receipt by successful Credit with the same payload; `MarkDelivered` trusts that evidence, not a distributed atomic commit. Production restrict grants separately for source API and relay. Global transfer uniqueness is scoped to authorized source bucket and tenant; the simplified lab assumes globally unique UUIDs and rejects collisions at destination. Production use composite source namespace in destination inbox/posting identity or global issuance registry. A missing destination after capture leaves an unresolved obligation; manual repair/reversal requires definitive evidence of non-delivery and a protocol that prevents late credit. Do not just refund. Source capture and destination credit independently balance local postings, including clearing.

### Lab D — ASP.NET Core routing and EF Core reads

Configure `ConnectionStrings__Directory`, `ConnectionStrings__A`, `ConnectionStrings__B` as trusted secrets. Example below is a loopback-only development API with fixed tenant 1 and account pair. Separate role authorization, rate limiting, token validation and TLS are production requirements. Use parameterized commands. Route map refresh on stale error is deliberately caller-driven; never turn unknown SQL errors into definitive failure.

```csharp
// Node/Program.cs
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using System.Data;
var b = WebApplication.CreateBuilder(args);
b.WebHost.UseUrls("http://127.0.0.1:5087");
b.Services.AddSingleton<ShardStore>();
var app = b.Build();
app.MapPost("/transfers/{id:guid}", async (Guid id, Input input, ShardStore store, CancellationToken ct) =>
{
    if (id==Guid.Empty || input.Amount<=0 || input.Amount>100000) return Results.BadRequest();
    try {
        var route=await store.Route(0,ct);
        await store.Call(route,"dbo.Capture",ct,
          ("@Bucket",0),("@Epoch",route.Epoch),("@Tenant",1L),("@Id",id),
          ("@Source",100L),("@DestBucket",1),("@Dest",200L),("@Amount",input.Amount));
        return Results.Accepted($"/transfers/{id}",new {id});
    } catch(SqlException e) when(e.Number==51003) { return Results.Conflict(); }
      catch(SqlException e) when(e.Number==51004) { return Results.UnprocessableEntity(); }
      catch(SqlException) { return Results.Problem(statusCode:503,title:"Outcome not verified; preserve original request ID"); }
      catch(InvalidOperationException) { return Results.Problem(statusCode:503,title:"Route unavailable; preserve original request ID"); }
});
app.MapGet("/transfers/{id:guid}", async (Guid id, ShardStore store,CancellationToken ct) =>
{
    try {
        var route=await store.Route(0,ct);
        await using var db=new ReadDb(new DbContextOptionsBuilder<ReadDb>().UseSqlServer(route.Connection).Options);
        var value=await db.Database.SqlQuery<StatusRow>($"""
          SELECT t.Id,t.State,t.Amount FROM dbo.Transfer t JOIN dbo.Gate g ON g.Bucket=t.Bucket
          WHERE t.Bucket=0 AND t.Tenant=1 AND t.Id={id} AND g.Epoch={route.Epoch} AND g.Enabled=1
          """).SingleOrDefaultAsync(ct);
        // Null is not authoritative absence during a route change; retry/verify.
        return value is null ? Results.Problem(statusCode:503,title:"Receipt not verified") : Results.Ok(value);
    } catch(SqlException) { return Results.StatusCode(503); }
      catch(InvalidOperationException) { return Results.StatusCode(503); }
});
app.Run();
record Input(long Amount);
record RouteInfo(string Connection,long Epoch);
sealed class StatusRow { public Guid Id {get;set;} public string State {get;set;}=""; public long Amount {get;set;} }
sealed class ReadDb(DbContextOptions<ReadDb> options):DbContext(options);
sealed class ShardStore(IConfiguration config)
{
    string Connection(string name)=>config.GetConnectionString(name) ?? throw new InvalidOperationException("Missing connection");
    public async Task<RouteInfo> Route(int bucket,CancellationToken ct)
    {
        await using var c=new SqlConnection(Connection("Directory")); await c.OpenAsync(ct);
        await using var cmd=new SqlCommand("SELECT Owner,Epoch FROM dbo.Route WHERE Bucket=@b AND Phase='Active'",c);
        cmd.Parameters.Add("@b",SqlDbType.Int).Value=bucket;
        await using var r=await cmd.ExecuteReaderAsync(ct);
        if(!await r.ReadAsync(ct)) throw new InvalidOperationException("Route unavailable");
        var owner=r.GetString(0); if(owner is not ("A" or "B")) throw new InvalidOperationException("Unknown owner");
        return new(Connection(owner),r.GetInt64(1));
    }
    public async Task Call(RouteInfo route,string proc,CancellationToken ct,params (string Name,object Value)[] args)
    {
        await using var c=new SqlConnection(route.Connection); await c.OpenAsync(ct);
        await using var cmd=new SqlCommand(proc,c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        foreach(var p in args) cmd.Parameters.AddWithValue(p.Name,p.Value); // only fixed int,long,Guid types here
        await cmd.ExecuteNonQueryAsync(ct);
    }
}
```

Use `curl -X POST http://127.0.0.1:5087/transfers/00000000-0000-4000-8000-000000000001 -H 'Content-Type: application/json' -d '{"amount":12500}'`. Replay same ID and amount, then change amount and expect conflict. A 202 is source acceptance only. Cancellation or disconnect does not establish rollback. SQL connection pools per connection string and replica count multiply; never create arbitrary tenant-specific strings without a budget. EF contexts are short-lived and never shared across concurrent operations. SQL read query is a lab primary lookup, not a linearizable global snapshot across migration; use version validation and retry policy for stronger service contract. No automatic EF migration on all shards at startup.

### Lab E — Durable relay and replay

Use the following exact sequence as a manual worker experiment. On A inspect pending obligation and capture immutable payload. On B call Credit using current route epoch. On A mark delivered only after Credit returns successfully (or verified exact inbox). Repeat Credit with same ID; inbox suppresses additional postings. Simulate lost response by not marking delivered until next attempt. Real broker adapter follows Guide 06: publish stable message ID, consumer authenticates producer, atomically credits and records inbox, acknowledges after commit; source completion consumes a durable destination-confirmed event. Never mark delivered merely after publisher confirm. Use bounded retry/backoff, lease/fence for relay ownership, durable quarantine and manual recovery. This lab manually executes steps, not a fully hosted broker/worker.

```sql
-- A: durable pending work, read-only query
SELECT t.* FROM dbo.Transfer t JOIN dbo.Outbox o
 ON o.Bucket=t.Bucket AND o.Tenant=t.Tenant AND o.Id=t.Id
 WHERE t.State='Pending';
-- B: exact immutable payload
EXEC dbo.Credit @Bucket=1,@Epoch=1,@Tenant=1,
 @Id='00000000-0000-4000-8000-000000000001',@SourceBucket=0,@Source=100,@Dest=200,@Amount=12500;
-- A, after verified B outcome
EXEC dbo.MarkDelivered @Bucket=0,@Epoch=1,@Tenant=1,@Id='00000000-0000-4000-8000-000000000001';
```

Expected A customer 87500, A clearing +12500; B customer 62500, B clearing -12500. Total customer funds 150000 after delivery; total clearing zero. Pending before credit: customer sum 137500, clearing +12500. Total across all accounts remains 150000. Do not interpret pending source state as proof destination has not credited: ACK may be lost. Stable payload and exact inbox evidence determine outcome.

### Lab F — Fenced bucket migration and CDC design

Use the existing two databases. Move bucket 0 from A to B after completing Lab E. This is a **quiesced copy** exercise for the cutover protocol, not an implemented online CDC migrator. Run as exclusive migration administrator. No other migrations or restore operations allowed. Keep an external durable migration log with timestamps, expected old/new epochs, operator approvals and verification evidence. Source and target credentials must not allow application roles to mutate Gate or Route. Freeze route changes and pause relay scheduling for the moving bucket; in-flight writes must pass the gate. All target and source scripts below use the actual initial epoch 1 and new epoch 2. Never execute the enable step unless the freeze and verification steps succeeded.

```sql
-- Directory: enter maintenance; stale cached routers may still hit A.
UPDATE dbo.Route SET Phase='Moving'
 WHERE Bucket=0 AND Owner='A' AND Epoch=1 AND Phase='Active';
IF @@ROWCOUNT<>1 THROW 51020,'Unexpected map',1;
-- A: serialize with Capture/Credit/MarkDelivered; wait for in-flight transactions.
BEGIN TRAN;
UPDATE dbo.Gate SET Enabled=0 WHERE Bucket=0 AND Epoch=1 AND Enabled=1;
IF @@ROWCOUNT<>1 BEGIN ROLLBACK; THROW 51021,'Unexpected gate',1; END;
COMMIT;
```

Confirm all mutation paths are frozen; demonstrate that a stale `Capture @Epoch=1` fails. The trusted migration process copies data with the source held frozen. For the same-instance lab only, use three-part database names in the following target transaction; production must use verified bulk-copy/import and manifest checkpoints across network boundaries. The target must not already contain bucket 0. If a previous attempt partially populated target, stop and inspect; do not overwrite. Foreign key ordering is important.

```sql
USE ShardB;
SET XACT_ABORT ON;
BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM ShardA.dbo.Gate WHERE Bucket=0 AND Epoch=1 AND Enabled=0)
   THROW 51022,'Source not frozen',1;
 INSERT dbo.Gate VALUES(0,2,0);
 INSERT dbo.Account SELECT * FROM ShardA.dbo.Account WHERE Bucket=0;
 INSERT dbo.Transfer SELECT * FROM ShardA.dbo.Transfer WHERE Bucket=0;
 INSERT dbo.Inbox SELECT * FROM ShardA.dbo.Inbox WHERE Bucket=0;
 INSERT dbo.Posting SELECT * FROM ShardA.dbo.Posting WHERE Bucket=0;
 INSERT dbo.Outbox SELECT * FROM ShardA.dbo.Outbox WHERE Bucket=0;
 COMMIT;
END TRY BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK; THROW;
END CATCH;
```

For each table compare both directions using `EXCEPT` (same column order and types), not just counts or `CHECKSUM_AGG`; key uniqueness is separately enforced. For example:

```sql
SELECT * FROM ShardA.dbo.Posting WHERE Bucket=0
EXCEPT SELECT * FROM ShardB.dbo.Posting WHERE Bucket=0;
SELECT * FROM ShardB.dbo.Posting WHERE Bucket=0
EXCEPT SELECT * FROM ShardA.dbo.Posting WHERE Bucket=0;
```

Repeat for Account, Transfer, Inbox, Outbox. Check the directory state and source gate again; independently reconcile. If any difference exists, stop. Only then execute:

```sql
-- B: target becomes sole writer; A must remain frozen.
UPDATE dbo.Gate SET Enabled=1 WHERE Bucket=0 AND Epoch=2 AND Enabled=0;
IF @@ROWCOUNT<>1 THROW 51023,'Unexpected target gate',1;
-- Directory: CAS publication (separate transaction)
UPDATE dbo.Route SET Owner='B',Epoch=2,Phase='Active'
 WHERE Bucket=0 AND Owner='A' AND Epoch=1 AND Phase='Moving';
IF @@ROWCOUNT<>1 THROW 51024,'Unexpected map',1;
```

**Failure matrix:** crash after map Moving → no fresh routes; resume freeze or abort before target enabled. Crash after source freeze → no writer; resume copy. Crash after target copy → target still disabled; verify and resume. Crash after target enable → inspect gate and publish, never unfreeze source. Crash after publication → verify clients refresh, old source rejects. After publication, route 0 to B and replay the original Capture; balance unchanged. Although bucket 0 and 1 now colocated, the original cross-bucket protocol remains valid. Do not silently reinterpret an existing pending command as local transfer. Keep source copy fenced and exclude it from reports. Copy/verify script assumes exclusive migration administrator and no restore or direct mutations, not a general distributed control-plane implementation. A real migrator must persist a CAS state machine and guard against concurrent migration and stale administrators.

Online extension: SQL Server CDC enablement requires supported edition/configuration and SQL Agent for on-prem capture. Enable database then capture tables under authorized maintenance. Example for a disposable source database:

```sql
EXEC sys.sp_cdc_enable_db;
EXEC sys.sp_cdc_enable_table @source_schema=N'dbo',@source_name=N'Account',
 @role_name=N'cdc_reader',@supports_net_changes=0;
SELECT sys.fn_cdc_get_min_lsn('dbo_Account') AS min_lsn,
       sys.fn_cdc_get_max_lsn() AS max_lsn;
```

Configure capture for all relevant tables; account alone cannot reconstruct receipts and pending obligations. Capture functions `cdc.fn_cdc_get_all_changes_dbo_Account` return changes in LSN range with operation codes, including delete and update images depending on option. Poll bounded windows and advance durable checkpoint only after target transaction. Use `sys.fn_cdc_increment_lsn` to begin the next nonoverlapping range. Compare min LSN before reading; retention gap requires resnapshot. Snapshot/CDC consistent starting boundary is deliberately not implemented here; use a supported migration tool or design a proven consistent snapshot/log handoff and test with concurrent writes. After freeze, wait for capture to pass final source transaction watermark, including any marker written under controlled protocol, then verify target. CDC records are sensitive and subject to retention/access controls. Never turn on production CDC without sizing log and cleanup impact.

### Lab G — Redis Cluster and Cosmos DB partition experiments

Redis experiment needs a disposable configured cluster (at least three primaries for meaningful slot movement, replicas for failure tests); the following commands assume `redis-cli -c` connected to its trusted local endpoint. Setup and reshard commands depend on network addresses, TLS and version; use official cluster tutorial. Never issue cluster administration commands against production.

```bash
redis-cli -c CLUSTER INFO
redis-cli -c CLUSTER NODES
redis-cli -c CLUSTER KEYSLOT '{tenant:1:account:100}:summary'
redis-cli -c CLUSTER KEYSLOT '{tenant:1:account:100}:rev'
redis-cli -c MSET '{tenant:1:account:100}:summary' demo '{tenant:1:account:100}:rev' 1
redis-cli -c CLUSTER KEYSLOT 'tenant:1:account:200:summary'
```

Compare slots, test a multi-key request with keys proven in different slots (expect CROSSSLOT), run a supported reshard in the disposable cluster and observe MOVED/ASK and client retry. Record latency, redirections and failure rate. Redis client sample reuses a ConnectionMultiplexer; StackExchange.Redis handles cluster routing. Cache keys include tenant, account and owner epoch; value is display-only, never used for authorization or debit. Old generations expire, not relied on for correctness. Example separate console snippet (reference StackExchange.Redis):

```csharp
using StackExchange.Redis;
using var mux=await ConnectionMultiplexer.ConnectAsync(
    Environment.GetEnvironmentVariable("REDIS") ?? "localhost:6379");
var db=mux.GetDatabase();
var key="{tenant:1:account:100}:epoch:2:summary";
await db.StringSetAsync(key,"{\"balanceMinor\":87500,\"epoch\":2}",TimeSpan.FromSeconds(5));
Console.WriteLine(await db.StringGetAsync(key));
```

Cosmos DB exercise: provision disposable NoSQL container with hierarchical key `[/tenantId,/accountId,/period]` using reviewed SDK/portal and synthetic documents. Keep account IDs immutable; use ISO period as string. With Microsoft.Azure.Cosmos v3 SDK, pass complete key to point reads and transactional batch; example assumes initialized Container `container` and defined ID `event-1`:

```csharp
using Microsoft.Azure.Cosmos;
var pk = new PartitionKeyBuilder().Add("1").Add("100").Add("2026-12").Build();
var response = await container.ReadItemAsync<dynamic>("event-1",pk);
Console.WriteLine(response.RequestCharge);
Console.WriteLine(response.Diagnostics);
```

Compare point read, full-key query, tenant-prefix query, unfiltered query. Record RU, contacted partitions, p95 and payload count. Compare a single hot tenant with many independent account IDs and a single hot account; the latter may still be a hotspot. Batch atomicity only within full logical key. Partition key changes require new container and migration. Never equate logical split with an increase in one hot key's transaction capacity. Current limits/features depend on service configuration; review [partitioning](https://learn.microsoft.com/azure/cosmos-db/partition-data) and [hierarchical keys](https://learn.microsoft.com/azure/cosmos-db/hierarchical-partition-keys) before provisioning. No Cosmos account is created by this guide.

### Lab H — Query fan-out and distributed aggregation

Separate exercise: use read-only accounts and a fixed map snapshot, one query per physical owner over its **currently assigned buckets**, not every physical copy. Query each owner for partial count and sum; use checked integer arithmetic or decimal(38,0) at SQL layer, decimal in C# with explicit overflow policy. For a current snapshot after migration, only B has active bucket 0 and bucket 1. A is excluded. Do not combine old and new copies. SQL example for one shard (parameters supplied by trusted directory):

```sql
SELECT COUNT_BIG(*) AS N, COALESCE(SUM(CONVERT(decimal(38,0),a.Balance)),0) AS Total
FROM dbo.Account a JOIN dbo.Gate g ON g.Bucket=a.Bucket
WHERE a.Bucket=@bucket AND a.Tenant=@tenant AND a.AccountId<>0
  AND g.Enabled=1 AND g.Epoch=@epoch;
```

C# bounded fan-out example as standalone helper, where `query` performs a parameterized SQL call with cancellation and verifies owner/epoch; `owners` is a deduplicated bucket manifest, not raw untrusted endpoints. A query returning zero rows must be distinguished from a missing gate (query must check gate separately under a suitable read transaction). Failure of any shard fails the report, not silently zero. This demonstrates bounded concurrency and correct weighted aggregation, not a globally consistent snapshot.

```csharp
public record Partial(long Count,decimal Total);
public static async Task<Partial> MergeAsync<T>(IReadOnlyList<T> owners,
    Func<T,CancellationToken,Task<Partial>> query,CancellationToken ct)
{
    var parts=new Partial[owners.Count];
    await Parallel.ForEachAsync(Enumerable.Range(0,owners.Count),
      new ParallelOptions{MaxDegreeOfParallelism=4,CancellationToken=ct},
      async (i,token)=>{parts[i]=await query(owners[i],token);});
    return new(parts.Sum(x=>x.Count),parts.Sum(x=>x.Total));
}
```

The report coordinator should validate the directory generation again before returning; for exact financial reports choose a quiesced snapshot or a proven global cut. For top K, compare stable keyset order `(PostedAt, Id, Bucket)` and implement bounded merge of sorted streams. If one shard times out, a complete report is impossible; serve an explicitly partial nonfinancial dashboard only when authorized. Measure rows read, rows returned, bytes and fan-out tail. For joins compare co-located query, broadcast 10k-row dimension and repartition 100M-row fact; do not broadcast sensitive attributes unnecessarily.

### Lab I — Concurrency, fault injection and reconciliation

Use two independent SQL sessions, fresh fixture per scenario. Run same Capture simultaneously (same ID, amount): one debit only. Competing IDs with amount 80000 each on 100000 source: one accepted, other 51004. Inject `@Fault=1` after source debit: rollback both accounts, receipt, posting and outbox. Replay successful Credit after simulated lost response: one inbox and two destination postings. Pause source transaction holding gate, attempt migration freeze in second session: waits, then stale writer rejected. Kill application after successful capture before HTTP response; replay identity. Kill relay after Credit before MarkDelivered; repeat exact Credit and finish. Disconnect destination SQL while source capture succeeds: pending durable obligation survives, not a successful settlement. Redis outage must not block core mutation. Attempt stale source write after migration: 51002. Test old route read must not report definitive absence. Test unauthorized tenant access through production auth extension before shipping (lab auth is fixed tenant only).

Independent reconciliation for same-instance quiesced lab: construct canonical active views via directory manifest (before migration A bucket0 and B bucket1; afterward B both). Below query assumes **before migration** and no concurrent processing. After migration replace A-side tables with B bucket0 and ensure no duplicate copies. Compare accepted instructions against independent request manifest for completeness; do not derive expected amount solely from postings. For every source row compare exact expected two lines, then verify destination receipt. Missing receipt with Pending is outstanding; missing receipt with Delivered is an integrity incident. Destination receipt without source instruction is an incident. Both payloads must match. Pending with destination receipt means ACK may be missing; verify and mark delivered. Example:

```sql
SELECT s.Id,s.State,s.Amount,i.Amount AS ReceivedAmount,
 CASE WHEN i.Id IS NULL AND s.State='Pending' THEN 'Outstanding'
      WHEN i.Id IS NULL THEN 'Missing receipt'
      WHEN i.Amount<>s.Amount OR i.SourceBucket<>s.Bucket OR i.SourceAccount<>s.SourceAccount
        OR i.DestAccount<>s.DestAccount THEN 'Payload mismatch'
      WHEN s.State='Pending' THEN 'Verify acknowledgement'
      ELSE 'Matched' END AS Finding
FROM ShardA.dbo.Transfer s
LEFT JOIN ShardB.dbo.Inbox i ON i.Bucket=s.DestBucket AND i.Tenant=s.Tenant AND i.Id=s.Id
WHERE s.Bucket=0 AND s.Tenant=1;
SELECT i.* FROM ShardB.dbo.Inbox i
WHERE i.Bucket=1 AND NOT EXISTS(SELECT 1 FROM ShardA.dbo.Transfer s
 WHERE s.Bucket=i.SourceBucket AND s.Tenant=i.Tenant AND s.Id=i.Id);
```

Exact postings check: generate expected signed rows from Transfer and Inbox, compare both directions with EXCEPT against actual postings. Example for A:

```sql
WITH Expected AS (
 SELECT Bucket,Tenant,Id,CAST('S' AS char(1)) Leg,CAST(1 AS tinyint) Line,SourceAccount AccountId,-Amount Delta FROM ShardA.dbo.Transfer
 UNION ALL
 SELECT Bucket,Tenant,Id,'S',2,0,Amount FROM ShardA.dbo.Transfer
 UNION ALL
 SELECT Bucket,Tenant,Id,'D',1,0,-Amount FROM ShardA.dbo.Inbox
 UNION ALL
 SELECT Bucket,Tenant,Id,'D',2,DestAccount,Amount FROM ShardA.dbo.Inbox
)
SELECT * FROM Expected EXCEPT SELECT * FROM ShardA.dbo.Posting;
-- Repeat same CTE with SELECT * FROM ShardA.dbo.Posting EXCEPT SELECT * FROM Expected.
-- Repeat both directions for ShardB.
```

Check per-account balances, including clearing:

```sql
SELECT a.Bucket,a.Tenant,a.AccountId,a.Balance,
 CONVERT(decimal(38,0),a.Opening)+COALESCE(SUM(CONVERT(decimal(38,0),p.Delta)),0) Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.Bucket=a.Bucket AND p.Tenant=a.Tenant AND p.AccountId=a.AccountId
GROUP BY a.Bucket,a.Tenant,a.AccountId,a.Balance,a.Opening
HAVING CONVERT(decimal(38,0),a.Balance)<>CONVERT(decimal(38,0),a.Opening)+COALESCE(SUM(CONVERT(decimal(38,0),p.Delta)),0);
SELECT t.* FROM dbo.Transfer t WHERE NOT EXISTS(SELECT 1 FROM dbo.Outbox o
 WHERE o.Bucket=t.Bucket AND o.Tenant=t.Tenant AND o.Id=t.Id);
```

Run on both canonical shards, filtering inactive bucket copies after move. Reconcile global clearing with unmatched source obligations, matched payloads, external statement evidence where applicable. Balanced totals alone miss wrong account/amount. Record independent input manifest, expected accepted IDs and amounts, actual receipts, source/destination lines and state; verify no extra effects. A live cross-shard report needs an explicitly consistent cut; do not run these queries mid-transfer and page on expected transit differences without state classification.

### Lab J — Architecture tests, deterministic routing and benchmarking

Add xUnit tests in Tests project; `dotnet test`. Routing tests use deterministic data and invariant formatting. No test here claims production distribution proof. HRW membership change property: when adding D, any changed key must move to D. Removing a node leaves keys previously assigned elsewhere unchanged. Modulo and ring movement distributions are measured, not hard-coded into brittle probabilistic tests.

```csharp
using Routing;
using Xunit;
public class PlacementTests
{
 [Fact] public void AddingNodeOnlyMovesToNewNode()
 {
   string[] oldNodes=["A","B","C"], newNodes=["A","B","C","D"];
   foreach(var i in Enumerable.Range(0,10000)) {
     var key=FormattableString.Invariant($"tenant:1:account:{i}");
     var a=Placement.Rendezvous(key,oldNodes);
     var b=Placement.Rendezvous(key,newNodes);
     Assert.True(a==b || b=="D");
   }
 }
 [Fact] public void OrderDoesNotAffectAssignment()
 {
   Assert.Equal(Placement.Rendezvous("k",["A","B"]),Placement.Rendezvous("k",["B","A"]));
 }
 [Fact] public void BucketRange()
 {
   foreach(var i in Enumerable.Range(0,10000)) Assert.InRange(Placement.Bucket(1,i),0,1023);
 }
}
```

Architecture gates: routing library references no EF, SQL, Redis or ASP.NET infrastructure; API uses a trusted owner allowlist; domain rules never use cache; mutation adapters only use gate-checked procedures. Inspect project graph and reflection dependencies; add automated rules in CI (for example NetArchTest or project-reference checks). Real integration tests use isolated SQL Server instances/Testcontainers (supported x64 host), apply schema independently, seed fresh fixture per test, use separate connections and barrier synchronization, verify durable state via independent connection. Never wrap all test operations in one ambient transaction because procedures own their transactions. Run migration failure schedules at each persisted boundary. A chaos harness can use Toxiproxy, container network disconnect or process termination only on disposable environment; do not perform destructive faults on shared networks. Keep fixed seeds and capture actual events; assert zero double effects and stale writes before evaluating latency.

BenchmarkDotNet: create separate console project targeting net10.0, add BenchmarkDotNet and reference Routing. Measure routing lookup CPU/allocations with precomputed ring vs rebuild, directory cached vs uncached separately, avoid including network I/O in microbenchmark. Example:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Routing;
BenchmarkRunner.Run<RoutingBench>();
[MemoryDiagnoser]
public class RoutingBench
{
 readonly string[] nodes=Enumerable.Range(0,16).Select(i=>FormattableString.Invariant($"n{i}")).ToArray();
 [Benchmark] public int Bucket()=>Placement.Bucket(1,100);
 [Benchmark] public string Hrw()=>Placement.Rendezvous("tenant:1:account:100",nodes);
 [Benchmark] public string RebuiltRing()=>Placement.Ring("tenant:1:account:100",nodes,32);
}
```

Run Release and record version, CPU, runtime, allocations and variance. For system benchmark seed known receipts and load read endpoint with k6 constant-arrival-rate; use separate command load with unique identities, finite funded fixtures and reconciliation (not unlimited debits against one account). Example `read.js` for a known existing receipt:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'60s',preAllocatedVUs:20,maxVUs:100}},thresholds:{http_req_failed:['rate<0.01'],http_req_duration:['p(95)<200'],dropped_iterations:['count==0']}};
export default function(){ const r=http.get('http://127.0.0.1:5087/transfers/00000000-0000-4000-8000-000000000001'); check(r,{'verified receipt':x=>x.status===200}); }
```

Run baseline, hot-key mix, cold directory, migration freeze, recovery, stress and soak separately. Capture offered vs achieved goodput, p50/p95/p99, rejection, dropped iterations, gate wait, per-shard CPU/log/IO, SQL connections, retries, backlog and reconciliation. Expected temporary 503 during migration is an availability event, not evidence of lost funds. Thresholds above illustrative, not contractual. No measurements are supplied until execution.

## 06 — Enterprise scenarios

### Retail banking: account ownership and payments

Tenant-based placement is suitable when one tenant's workload fits a shard and most transfers stay within it. For large tenants, account buckets reduce independent-account contention but increase cross-shard transfers. Account and its postings/holds must stay together. A transfer lifecycle needs source and destination IDs, currency, operation identity, durable clearing status, request fingerprint and authorization proof. Source capture does not imply destination success; display pending settlement and allow status lookup. For actual payment rail, use Guide 05 reservation, stable external reference, verified confirmation and independent rail statements. Protect maker-checker approval and current entitlements at authoritative boundary. Do not model this simplified clearing lab as production GL or actual banking regulation compliance.

### Geographic banking and residency

Place regulated tenant data in approved geographic domains; route by legal owner then bucket. Region failure does not permit promotion of an out-of-date or disallowed replica automatically. Explicit RPO/RTO and exclusive write authority are necessary. Cross-region payment communicates minimum necessary information, encrypted and audited; residency rules for metadata and derived indexes require legal review. For global customer search, use approved redacted global locator or regional federation. Do not put full customer records into a global routing cache.

### Merchant hotspot and tenant isolation

A merchant generating 40% of transaction rate may need dedicated shard, separate read models and limits. If all writes modify one settlement balance, distributing raw events is safe only if settlement accounting later aggregates them according to a proven invariant. Batching independent instructions can improve throughput but increases commit size and fault blast radius. Escrow allocation permits local spend within nonoverlapping rights; transfer rights only with authoritative protocol, never duplicate after timeout.

### Global analytics and regulatory reconciliation

Use transactional outbox/CDC to build versioned derived read stores. Maintain per-shard source watermark and completeness manifest. A daily report needs explicit business cutoff, late-arrival policy, missing-shard detection and replay. A shared timestamp does not define a globally consistent snapshot. Independent reconciliation ties each instruction to exact postings and clearing evidence; use immutable source manifests and approved repair actions. Retention must exceed recovery and audit horizon.

### Evolutionary architecture

Begin modular monolith with clean account ownership and local transactions. Extract read workloads first, then independently owned tenants/buckets. Introduce central directory and resource-side fences before moving writes. Canary migrate a small noncritical cohort, verify recovery at each step, then gradually increase scope. Maintain compatible schema versions across mixed shards; migrate expand-contract with per-shard state and avoid startup migrations across fleet. Never couple application deployment to simultaneous shard upgrade.

## 07 — Performance, security and operations

### Worked capacity calculations (illustrative, not measured)

1. **Shard count:** 18,000 peak writes/s, tested 3,000 per shard at SLO, target 70% utilization → ceil(18000/2100)=9 shards. Add failure/migration reserve; if one unavailable, 8×2100=16,800, insufficient. Ten shards tolerate one capacity loss if keys can safely redistribute; failover replicas may instead restore same shard authority.
2. **Skew:** 8 shards, 8000 requests/s, busiest 2400; mean 1000, max/mean=2.4. Adding eight shards without moving hot key leaves bottleneck unchanged.
3. **Modulo movement:** uniform hash, N=4→5, same numbered owners, only 4 of 20 residue combinations unchanged; ~80% moved. HRW ideal 20% moved. Actual distribution measure.
4. **Virtual buckets:** 4096 buckets across 16 owners, average 256 buckets. Moving 32 buckets moves ~0.78% keys if uniform; not necessarily 0.78% traffic or bytes.
5. **Fan-out tail:** independent probability each of 16 shards meets deadline .99 → .99^16≈85.15% all meet. Correlated outages invalidate independence assumption. Reduce fan-out via index/read model.
6. **Weighted AVG:** shard A count 100 avg 10, B count 900 avg 20 → (1000+18000)/1000=19, not 15.
7. **Shuffle cost:** 100M fact rows × 80 B = 8 GB payload. At effective 100 MB/s lower bound 80 s for bottleneck link, ignoring serialization, skew, replication. Broadcast 10k×80B×16=12.8 MB aggregate payload.
8. **Migration duration:** 600 GB at effective 150 MB/s = 4000 s≈66.7 min. If CDC generates 20 MB/s during copy, ~80 GB catch-up. Replay 100 MB/s minus ongoing 20=80 MB/s → 1000 s≈16.7 min; verify retention exceeds full duration with margin.
9. **Freeze window:** final 4 GB backlog at 100 MB/s = 40 s; add 15 s drain, 30 s verification, 5 s publication → modeled 90 s unavailable. Validate actual time and error budget.
10. **Log retention:** 25 MB/s × 6h=540 GB raw changes, excluding storage overhead. CDC cleanup cannot remove required history before checkpoint. Size log and capture tables independently.
11. **Connection budget:** 12 API replicas × 20 distinct shard pools × 30 max connections=7200 potential connections; per shard ceiling 360. Rolling surge +3 replicas → 450/shard. Pools open on demand but configuration must respect DB budget. Use bounded fan-out and placement-aware worker routing.
12. **Cross-shard exposure:** 50 captures/s × 20 s mean settlement lag=1000 pending; average S$125 → S$125,000 outstanding clearing exposure. Not realized loss. Monitor age distribution and amounts per currency.
13. **Recovery:** destination outage 10 min at 50/s → 30k pending. Restored processing 120/s minus 50/s arrivals=70/s spare → 429 s≈7.14 min. If capacity <= arrivals backlog never drains.
14. **Cache origin amplification:** 5000 reads/s with 95% hit rate → 250 origin/s. Cache outage → 5000/s, 20× origin load; enforce admission and fallback budget.
15. **Storage:** 2 TB active data, 20% annual growth, three copies → 7.2 TB after one year before indexes/backups/overhead. Include migration temporary copies and log retention.
16. **Availability budget:** 99.9% request SLO on 10M eligible requests permits 10k bad requests; freezing a bucket responsible for 10% of traffic for 90 s at total 1000/s rejects ~9000 if no queued acceptance. Integrity incidents have separate zero-unexplained-discrepancy target.
17. **Directory cache:** 10k requests/s, 99% hit → 100 lookups/s. Stale cache not authority; resource-side epoch protects correctness. Stampede on invalidation requires bounded refresh.
18. **Snowflake capacity:** 12 sequence bits gives 4096 IDs/ms/worker theoretical; 10 worker bits supports 1024 IDs of workers, not 1024 automatically safe active machines. Persistent allocation and clock rollback handling required.

### Telemetry and SLOs

RED per API; USE per shard and directory. Track shard p95/p99, CPU, logical reads, log hardening, waits, gate contention, connection occupancy, top hot buckets, stale route rejection, directory lookup latency, migration bytes and lag, CDC retention margin, pending obligations age/amount, mismatch count, consumer dedup, Redis redirections and errors, Cosmos normalized RU and throttling. Label shard/bucket only within bounded cardinality budget; never account or request IDs as metric labels. Restricted traces can use approved pseudonymous IDs. Separate operational telemetry from authoritative records. Define SLI for acceptance, settlement deadline, verified receipt lookup, migration downtime and reconciliation completeness. Alert independently on financial discrepancy and loss of write authority. Use multi-window burn alerts for availability; no integrity error budget. Query Store and actual plans per shard can differ due to skew; capture weighted runtime stats and plan versions, never assume one index works identically everywhere.

### Security and governance

Use Entra ID/workload identities and least-privilege SQL users, private networking, TLS with validation, Key Vault, secret rotation, tenant-scoped queries and independently authorized routing. Keep directory owner mappings signed/authorized and audited, require dual approval for movement and promotion. Separate runtime procedure-only roles from migration/admin roles. Source and destination worker identity must be authenticated; forged Credit messages can create funds. Enforce source proof and contract in production. Guard direct SQL access, linked servers and cross-shard query privileges. Encryption, backup, audit and data deletion follow residency policy. Never put secrets in routes, URLs or event payload. For sharded databases test restore plus directory recovery together; restored old gate must remain disabled until trusted higher epoch allocated. Coordinate schema migration with placement migration; prevent incompatible CDC shape changes mid-copy.

### Operational runbooks

| Incident | Immediate mitigation | Diagnosis and recovery | Verification |
|---|---|---|---|
| Hot shard | Throttle noisy workload | Top keys, waits, log, CPU; isolate or move independent buckets | p99 and goodput recover, no ledger discrepancies |
| Directory outage | Fail closed for unverifiable writes | Restore quorum/DB, check generation, bounded cache refresh | Resource epochs agree, no stale acceptance |
| Stale route storm | Bound retries | Inspect cached generation, map propagation and gate state | Refresh resolves; no duplicate effects |
| Migration copy failure | Keep target disabled | Check snapshot, CDC lag, storage, manifest | Exact equality before enable |
| CDC retention gap | Stop migration | Detect min LSN beyond checkpoint; resnapshot | Proven new boundary and full validation |
| Freeze timeout | Keep old authority or stop safely | Identify active transactions, workers; controlled drain | Only one enabled gate |
| Crash after target enable | Do not unfreeze source | Inspect durable migration log and gates; publish CAS | Target sole owner, stale route fails |
| Destination outage | Retain pending obligation | Retry same ID with backoff, restore verified route | Exact destination receipt and clearing reconciliation |
| Unknown credit outcome | Never auto-refund | Verify/replay original destination identity | One inbox, exact two lines |
| Global report incomplete | Mark incomplete or fail | Identify missing shard and watermark | Complete manifest before regulatory use |
| Redis Cluster failure | Bound origin fallback | Slot topology, replication, reconnect | Financial writes independent, cache freshness restored |
| Integrity mismatch | Stop affected financial actions, escalate | Preserve evidence; independent manifest and postings | Approved correction, zero unexplained differences |
| Region failover | Fence old authority | Validate replica recovery and non-regressing epoch | Reconcile lost history before reopening |
| Schema rollout failure | Pause cohort rollout | Compare migration history and compatibility | Restore supported mixed-version state |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Correction |
|---|---|---|
| Shard before measuring | Permanent complexity | Profile and optimize first |
| Partitioning confused with replication | Wrong failure model | Document ownership and copies |
| Mutable partition key | Costly unsafe moves | Immutable routing identity |
| Process hash routing | Different routes after restart | Stable versioned hash |
| Modulo N direct placement | Large remap | Fixed buckets and directory |
| One token per node assumed uniform | Skew | Virtual tokens, measured weights |
| Balance salting | Broken funds check | Single owner or proven escrow |
| Equal rows assumed equal load | Hot shard | Weighted workload metrics |
| Tenant key treated as auth | Cross-tenant breach | Trusted identity + resource authorization |
| Caller-selected SQL endpoint | Data exfiltration | Owner allowlist |
| Cached map as authority | Stale writes | Local transactional fence |
| Epoch not scoped to bucket | Incorrect comparisons | Bucket + epoch |
| Restore reuses old epoch | Split brain | Independent recovery generation |
| Uncontrolled dual writes | Divergent state | Single writer + CDC |
| CDC max LSN arbitrary snapshot | Missing updates | Proven boundary |
| Ignore tombstones | Resurrected rows | Replicate deletes/version |
| CDC retention ignored | Silent gaps | Monitor min LSN/checkpoint |
| Enable target before freeze | Double authority | Freeze and verify first |
| Blind rollback after cutover | Lost target writes | New higher-epoch migration |
| Copy only balances | Duplicate effects after move | Copy receipts, postings, inbox/outbox |
| Count-only reconciliation | Wrong payload missed | Exact key/value comparison |
| Read stale copy as complete | False reports | Ownership manifest |
| Fan-out unlimited | Pool exhaustion | Bounded concurrency |
| Missing shard treated as zero | False totals | Fail or explicit partial |
| Average averages | Statistical error | Weighted sum/count |
| Average p99s | Wrong tail | Merge distributions |
| Offset pagination globally | Expensive unstable pages | Keyset and snapshot contract |
| Global index used as truth | Stale/unauthorized result | Verify authoritative owner |
| UUID timestamp as commit order | Ordering errors | Commit sequence |
| Snowflake worker reuse | ID collisions | Fenced allocation |
| Cross-shard debit/credit without intent | Lost funds | Durable clearing/Saga |
| ACK means settled | Incorrect financial status | Verify durable receipt |
| Timeout auto-refund | Double payment | Resolve original identity |
| Dedup only in Redis | Duplicate after failover | SQL unique identity |
| Trust arbitrary Credit request | Forged funds | Authenticate/authorize producer |
| Unbounded retry | Cascading load | Shared deadline/budget |
| Redis key tag for all tenant | Hot slot | Tag required colocation only |
| Cosmos prefix treated as transaction scope | Invalid atomicity assumption | Full logical key |
| All shard migrations on startup | Fleet-wide outage | Governed cohort rollout |
| Benchmark without reconciliation | Fast incorrect system | Goodput + invariant verification |
| Direct admin bypass gate | Broken migration safety | Separate guarded procedures |
| One global control total only | Wrong-account transfers missed | Exact per-instruction checks |

## 09 — Testing and validation

Use a versioned evidence bundle: commit hash, runtime/package/image versions, topology, map generation, seed, workload manifest, SQL query outputs, fault schedule, timestamps, expected invariants, observed results and owner approval. The following are proposed tests, not completed runtime results.

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Stable hash across processes | Same bucket |
| T02 | Stable hash across culture | Same canonical encoding |
| T03 | Range boundary | Exactly one owner |
| T04 | Ring wraparound | First token selected |
| T05 | HRW node order | Same owner |
| T06 | HRW addition | Changed keys only to new node |
| T07 | HRW removal | Unaffected owners unchanged |
| T08 | Virtual bucket distribution | Measured variance and max/mean |
| T09 | Hot key | Saturation isolated and alert fires |
| T10 | Unauthorized tenant | Denied without disclosure (auth extension) |
| T11 | Forged owner | Rejected by allowlist |
| T12 | Directory unavailable | No unverified write |
| T13 | Stale epoch | Gate rejects |
| T14 | Disabled gate | Gate rejects |
| T15 | Old cached route after move | No second effect |
| T16 | Same request same payload | Same durable source identity |
| T17 | Same ID changed amount | Conflict |
| T18 | Same ID changed destination | Conflict |
| T19 | Concurrent duplicate capture | One source effect |
| T20 | Competing debit | No negative customer balance |
| T21 | Fault after debit | Full rollback |
| T22 | Lost source response | Replay resolves original |
| T23 | Destination unavailable | Pending obligation persists |
| T24 | Duplicate Credit | One inbox and exact postings |
| T25 | Changed Credit payload | Conflict |
| T26 | Credit response lost | Replay no second credit |
| T27 | MarkDelivered lost response | Idempotent transition |
| T28 | Forged Credit producer | Denied (security extension) |
| T29 | Missing destination | No untracked refund |
| T30 | Freeze with active writer | Wait then reject stale writer |
| T31 | Crash before source freeze | No target writer |
| T32 | Crash after freeze | Safe temporary unavailability |
| T33 | Crash during copy | No target activation |
| T34 | Copy missing receipt | Verification fails |
| T35 | Copy changed posting | Verification fails |
| T36 | Crash after target enable | Source stays frozen |
| T37 | Map CAS conflict | Stop and inspect |
| T38 | Post-cutover replay | Existing identity retained |
| T39 | Restore old source | Cannot reopen without new authority (extension) |
| T40 | CDC gap | Resnapshot required |
| T41 | CDC delete | Target tombstone/delete applied (extension) |
| T42 | Scatter timeout | No false complete result |
| T43 | Weighted aggregate | Correct total/count |
| T44 | Duplicate physical copy | Excluded by ownership manifest |
| T45 | Redis outage | Financial mutation independent |
| T46 | Redis CROSSSLOT | Explicit failure or colocated keys |
| T47 | Redis slot migration | Redirection handled |
| T48 | Cosmos full key point read | RU and partition diagnostics |
| T49 | Cosmos prefix query | Fan-out measured |
| T50 | Mixed schema versions | Supported compatibility |
| T51 | Benchmark under skew | Goodput and p99 evidence |
| T52 | Migration under load | Freeze budget and no stale effects |
| T53 | Long soak | No pool/memory leak |
| T54 | Wrong account with balanced totals | Reconciliation detects |
| T55 | Missing outbox | Reconciliation detects |
| T56 | Orphan destination inbox | Reconciliation detects |
| T57 | Pending with destination receipt | Classified as ACK recovery |
| T58 | Independent manifest extra/missing ID | Discrepancy detected |

Architecture test design: inspect project graph for domain-to-infrastructure dependencies; enforce procedure-only permissions using a restricted SQL user and attempt direct UPDATE, Gate modification and unauthorized EXEC. Full authorization tests require production identity mapping; do not mistake fixed lab tenant for security validation. Test external broker delivery with authenticated producer and consumer, duplicate/redelivery and replay horizon, following Guide 06. For performance regression compare same dataset, key mix, topology, concurrency, cache state, SLO and test duration. Run several repetitions, retain p50/p95/p99 distributions, error and dropped-request rates. Fail deployment if integrity check fails regardless of speed. Chaos stop condition: first unexplained discrepancy, unintended production connectivity or exceeding resource limits. Capture fault activation and recovery evidence; never claim test passed without executing.

## 10 — Production readiness checklist

- [ ] Measured reason to shard approved.
- [ ] Business invariants and transaction boundaries documented.
- [ ] Partition key immutable and canonical encoding versioned.
- [ ] Skew evaluated against representative peak traffic.
- [ ] Whale tenant and hot-account strategy approved.
- [ ] Residency and backup placement approved.
- [ ] Tenant identity independent of routing key.
- [ ] Directory consistency and HA design reviewed.
- [ ] Directory recovery and authority epochs tested.
- [ ] Owner connection allowlist and secret management enforced.
- [ ] All mutation paths gate-checked within transaction.
- [ ] Stale epoch rejection tested with real sessions.
- [ ] Unique business identity and replay contract enforced.
- [ ] Changed payload conflict tested.
- [ ] Cross-shard settlement lifecycle documented.
- [ ] Source and destination clearing model approved by accounting owners.
- [ ] Unknown outcome and reversal protocols approved.
- [ ] Durable inbox and outbox retention meets replay horizon.
- [ ] Authenticated worker and producer identity verified.
- [ ] No financial approval from cached balance.
- [ ] Local/global index ownership and freshness defined.
- [ ] Fan-out bounded and completeness explicit.
- [ ] Global reporting cutoff and snapshot semantics documented.
- [ ] Connection pools sized across replicas and deployment surge.
- [ ] Per-shard HA and restore procedures tested.
- [ ] Migration control-plane CAS and fencing implemented.
- [ ] Snapshot/CDC boundary proven.
- [ ] CDC retention and gap handling tested.
- [ ] Deletes, receipts and pending obligations migrate.
- [ ] Exact bidirectional validation before target enable.
- [ ] Freeze drains all background/admin writes.
- [ ] Crash recovery exercised at each cutover stage.
- [ ] Failback uses higher epoch and reverse synchronization.
- [ ] Source retired only after governed audit/retention window.
- [ ] Mixed-version schema compatibility verified.
- [ ] Redis slot layout and failover behavior measured.
- [ ] Cosmos key choice and RU limits verified if used.
- [ ] SLO, burn alerts and settlement lag alerts configured.
- [ ] Per-shard telemetry cardinality budget approved.
- [ ] Independent financial reconciliation automated.
- [ ] Security and concurrency tests passed in isolated environment.
- [ ] Baseline, stress, migration and soak benchmarks passed.
- [ ] Chaos stop conditions and recovery owners agreed.
- [ ] RPO/RTO and recovery capacity demonstrated.
- [ ] Operational runbooks rehearsed and evidence signed off.

## 11 — Architecture Decision Record

**ADR-DS-007: Explicit ownership, fixed bucket directory and fenced migration**

Status: proposed. Context: banking backend needs independent tenant/account capacity and controlled geographic placement. Financial writes must not double-spend or lose durable obligations when routes change. Alternatives: retain single SQL DB; table partitioning; direct hash modulo physical owners; consistent hash ring; directory-managed fixed buckets; managed partitioned NoSQL for suitable workloads. Decision: retain local ACID when possible; introduce fixed bucket directory only after evidence; use local gate + monotonically increasing epoch, source freeze, verified copy and target enable before publication. Use local transactions for same-owner transfers and durable clearing/Saga for cross-owner transfers. Redis derived only; Cosmos DB for suitable independently partitioned documents. Reporting uses explicit completeness and freshness. UUIDv7 or other governed identity allocation; commit order separate. No uncontrolled dual write. Consequences: extra control plane and operations, cross-shard latency and outstanding obligations, migration downtime and reconciliation workload; benefits: capacity and ownership flexibility. Review when hot accounts dominate, cross-shard ratio increases, residency changes, migration SLO fails or workload fits simpler architecture. Reversal: consolidate buckets via same fenced migration protocol; no arbitrary rollback. Owners: architecture, database engineering, security, payments, accounting, SRE. Evidence: T01–T58, migration logs, benchmark results, recovery drills and financial reconciliation. Approval is not implied by this guide.

Reusable ADR template: ID/title; status/date; business invariant; workload evidence; alternatives and trade-offs; selected placement and key; transaction scope; identity and routing; authority/recovery epochs; migration/rollback protocol; security/residency; SLO/RPO/RTO; verification evidence; owners; review triggers.

## 12 — Official technical references

Selected sharding, Redis Cluster, Cosmos DB and EF Core references were checked through web research for this guide. Other links are suggested primary documentation and foundational papers; not individually verified here. Product-specific behavior must be checked against deployed versions.

1. [Microsoft Azure Architecture Center — Sharding pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/sharding)
2. [Partition around limits](https://learn.microsoft.com/en-us/azure/architecture/guide/design-principles/partition)
3. [Well-Architected — Partition data](https://learn.microsoft.com/en-us/azure/well-architected/design-guides/partition-data)
4. [Multitenant storage architecture](https://learn.microsoft.com/azure/architecture/guide/multitenant/approaches/storage-data)
5. [Multitenancy and Azure SQL Database](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/service/sql-database)
6. [Azure SQL elastic shard map management](https://learn.microsoft.com/en-us/azure/azure-sql/database/elastic-scale-shard-map-management)
7. [Migrate existing databases to scale out](https://learn.microsoft.com/en-us/azure/azure-sql/database/elastic-convert-to-use-elastic-tools)
8. [Elastic database tools](https://learn.microsoft.com/en-us/azure/azure-sql/database/elastic-scale-introduction)
9. [Data-dependent routing](https://learn.microsoft.com/en-us/azure/azure-sql/database/elastic-scale-data-dependent-routing)
10. [SQL Server partitioned tables and indexes](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/partitioned-tables-and-indexes)
11. [SQL Server CDC overview](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server)
12. [Enable and disable CDC](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/enable-and-disable-change-data-capture-sql-server)
13. [CDC all changes function](https://learn.microsoft.com/en-us/sql/relational-databases/system-functions/cdc-fn-cdc-get-all-changes-capture-instance-transact-sql)
14. [SQL Server transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
15. [SQL Server Availability Groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server)
16. [SQL Server Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
17. [SQL Server sequences](https://learn.microsoft.com/en-us/sql/relational-databases/sequence-numbers/sequence-numbers)
18. [ADO.NET SQL Server connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling)
19. [EF Core SQL Server provider](https://learn.microsoft.com/en-us/ef/core/providers/sql-server/)
20. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
21. [EF Core testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/choosing-a-testing-strategy)
22. [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
23. [EF Core multitenancy](https://learn.microsoft.com/en-us/ef/core/miscellaneous/multitenancy)
24. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
25. [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
26. [.NET Guid.CreateVersion7](https://learn.microsoft.com/en-us/dotnet/api/system.guid.createversion7)
27. [.NET Parallel.ForEachAsync](https://learn.microsoft.com/en-us/dotnet/api/system.threading.tasks.parallel.foreachasync)
28. [Azure Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga)
29. [Compensating Transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
30. [Index Table pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/index-table)
31. [Cosmos DB partitioning](https://learn.microsoft.com/azure/cosmos-db/partition-data)
32. [Cosmos DB hierarchical partition keys](https://learn.microsoft.com/en-us/azure/cosmos-db/hierarchical-partition-keys)
33. [Hierarchical partition key FAQ](https://learn.microsoft.com/en-us/azure/cosmos-db/hierarchical-partition-keys-faq)
34. [Cosmos DB service quotas](https://learn.microsoft.com/en-us/azure/cosmos-db/concepts-limits)
35. [Cosmos DB transactional batch](https://learn.microsoft.com/en-us/azure/cosmos-db/nosql/transactional-batch)
36. [Cosmos DB change feed](https://learn.microsoft.com/en-us/azure/cosmos-db/change-feed)
37. [Redis Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
38. [Redis MOVED](https://redis.io/docs/latest/develop/reference/errors/common/moved/)
39. [Redis ASK](https://redis.io/docs/latest/develop/reference/errors/common/ask/)
40. [Redis CLUSTER KEYSLOT](https://redis.io/docs/latest/commands/cluster-keyslot/)
41. [StackExchange.Redis documentation](https://stackexchange.github.io/StackExchange.Redis/)
42. [RFC 9562 — UUIDs](https://www.rfc-editor.org/rfc/rfc9562.html)
43. [Karger et al. — Consistent hashing](https://doi.org/10.1145/258533.258660)
44. [Thaler and Ravishankar — Highest random weight mapping](https://doi.org/10.1109/90.663936)
45. [Dynamo paper](https://www.allthingsdistributed.com/files/amazon-dynamo-sosp2007.pdf)
46. [Testcontainers for .NET](https://dotnet.testcontainers.org/)
47. [BenchmarkDotNet](https://benchmarkdotnet.org/)
48. [Grafana k6 documentation](https://grafana.com/docs/k6/latest/)
49. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
50. [Toxiproxy](https://github.com/Shopify/toxiproxy)

### Validation status

Document structure and relative handbook links can be checked programmatically. Runtime compilation, SQL execution, Redis Cluster deployment, Cosmos DB provisioning, Mermaid rendering, benchmark and chaos execution have not been performed; .NET SDK, Docker and sqlcmd are unavailable in the authoring environment. Core examples are deliberately simplified: fixed tenant and two account IDs, two SQL databases initially on one instance, serialized bucket gate, manual cross-shard relay, quiesced same-instance migration, no real authentication/broker, no implemented online CDC snapshot handoff, no external payment rail, no production authority-recovery controller. Separate exercises teach hashing, Redis Cluster and Cosmos DB rather than wiring them into financial authority. Production implementation requires security, ledger/accounting, recovery, migration and load evidence. All numerical performance examples are theoretical.
