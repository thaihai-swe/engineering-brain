# Guide 03 — Distributed Data Replication & Consistency Decision Guide

Phase 03 · Distributed Systems Engineering Handbook | C# 14 / .NET 10 | SQL Server 2022 (compatibility 160) | Redis 7.2+ | Azure Cosmos DB for NoSQL

**Status:** proposed engineering reference and educational laboratories, not certified production software. All numerical examples are models, not benchmark results. Use isolated disposable infrastructure. No knowledge assessment. Read [distributed fundamentals](distributed-systems-fundamentals-decision-guide.md), [network protocols](distributed-communication-network-protocols-decision-guide.md), [SQL HA/DR](sql-server-high-availability-disaster-recovery-decision-guide.md), [CQRS](backend-cqrs-command-processing-decision-guide.md), [backend capstone](backend-enterprise-reference-architecture-decision-guide.md).

## 01 — Core principles and mental models

Replication copies state across failure domains; partitioning divides ownership of state. Backups preserve recoverable historical copies. Replication is not a backup: a mistaken deletion can replicate immediately. High availability is not durability, and durability is not freshness. Define the guarantees per operation, not per product.

| Term | Precise engineering question |
|---|---|
| Safety | Can two conflicting authoritative effects commit? |
| Liveness | Under which connectivity and timing assumptions does progress resume? |
| Durability | Which acknowledged writes survive which failures? |
| Consistency | Which histories may clients observe? |
| Freshness | How far behind a specified source watermark may a read be? |
| RPO | How much committed history can be lost in a specified disaster? |
| RTO | How long until safe service restoration? |
| Convergence | Will replicas agree after updates stop and communication recovers? |

A successful write can mean accepted in memory, locally durable, remotely received, remotely hardened, applied, or committed by a protocol. These are different acknowledgement points. A payment must not be considered settled merely because its replication transport acknowledged bytes. A read can be stale even when remote log records are durable. A failover can lose a previously acknowledged receipt: idempotency alone cannot recover a lost authoritative history. Reconcile externally visible obligations before resuming writes after data-loss failover.

```mermaid
flowchart LR
 C[Command] --> L[Authoritative leader]
 L --> W[Durable local log]
 W --> S[Remote receive]
 S --> H[Remote harden]
 H --> A[Remote apply]
 A --> R[Readable state]
```

Example: a source balance of SGD 1,000 exists in two regions. Each independently approves SGD 800. Summing the obligations yields SGD 1,600, even if last-write-wins later converges to SGD 200. Replication convergence cannot reverse external obligations. Assign one authoritative owner, use a coordinated transaction, or preallocate non-overlapping escrow rights whose sum never exceeds funds. Do not merge balances with last-write-wins or an unrestricted counter.

CAP concerns linearizable operations and availability of every request to a nonfailed node during partitions. It is not a permanent two-of-three product classification. PACELC additionally describes normal-operation latency versus consistency trade-offs. See Guide 01 for foundations. Financial safety is not an error-budget item.

## 02 — Architecture and internal mechanisms

### 2.1 Single-leader, multi-leader and leaderless replication

```mermaid
flowchart TB
 subgraph Single leader
 A[Writer] --> P[Leader]
 P --> F1[Follower 1]
 P --> F2[Follower 2]
 end
 subgraph Multi leader
 B[Region A clients] --> M1[Leader A]
 D[Region B clients] --> M2[Leader B]
 M1 <--> M2
 end
 subgraph Leaderless
 E[Coordinator] --> N1[Replica 1]
 E --> N2[Replica 2]
 E --> N3[Replica 3]
 end
```

Single leader: one write order per shard, followers replay it. Reads can be routed to followers subject to freshness and session rules. Failover must establish exclusive authority and an acceptable history. A leader is not necessarily a consensus leader; asynchronous primary/replica systems may lose writes. Partitioned leaders can independently own disjoint account ranges, but a transfer crossing ranges requires an explicit consistency contract.

Multi-leader: writers accept updates in multiple locations; asynchronous exchange permits conflicts. Suitable for independent edits or disjoint ownership. Conflict policy must handle updates/deletes, uniqueness, foreign keys, cross-record invariants and semantic side effects. A circular topology needs origin IDs, loop prevention and deduplication. A hub simplifies routing but concentrates load. Full mesh has N(N-1) directed links; five nodes require 20 links, versus eight for bidirectional hub-spoke. Chain topology reduces fan-out but accumulates latency and dependency on intermediates.

Leaderless: a coordinator sends operations to replicas and collects responses; versions and repair reconcile divergence. Some systems use per-key leaders internally despite a leaderless API. Do not assume that majority acknowledgements imply a globally ordered transaction. Membership epochs and concurrent write resolution matter.

### 2.2 Acknowledgement and replication logs

| Mode | Typical acknowledgement point | Risk and cost |
|---|---|---|
| Asynchronous | local commit | remote lag and possible loss on promotion |
| Synchronous | specified remote acknowledgement plus local commit | WAN RTT and remote availability affect writes |
| Semi-synchronous | at least configured replica acknowledgement, sometimes with timeout fallback | exact receive/durable/apply point and fallback are product-specific |
| Consensus-backed | protocol-defined committed log entry | majority connectivity, election and protocol overhead |

Example timeline (illustrative milliseconds): local harden 3; remote receive 43; remote harden 48; acknowledgement arrives 88; remote apply 130. Async client may return at 3, synchronous remote harden at 88, follower read may not see value until 130. Pipelining improves throughput but does not remove individual commit latency. Group commit batches log flushes. A disconnected synchronous SQL AG replica does not necessarily stop all primary commits; enforce required synchronized secondary policy where supported and test behavior.

WAL requires relevant log records durable before dirty data pages reach durable storage. The log supports crash recovery and replication. Physical replication ships storage-engine records or blocks and depends on engine/version compatibility. Logical replication decodes changes to tables/rows or business events; enables selective integration but must manage schema, identity, transaction boundaries and ordering. Statement replication replays commands; nondeterminism, collation and execution context can diverge. Row-based replication ships row changes, usually larger payload but less dependence on statement evaluation. Mixed formats are product-specific. SQL Server transactional replication is logical distribution of changes; AGs ship transaction log records. CDC is a capture mechanism, not a complete replica or a delivery guarantee. SQL Server CDC readers must handle LSN retention, initial snapshot and restart watermark; never advance checkpoint before durable downstream effects.

```mermaid
sequenceDiagram
 participant P as Primary
 participant H as Secondary log
 participant R as Redo worker
 participant C as Reader
 P->>P: Commit log locally
 P->>H: Send log records
 H->>H: Harden
 H-->>P: Acknowledge
 H->>R: Queue redo
 C->>R: Read old applied version
 R->>R: Apply committed changes
 C->>R: Read newer version
```

### 2.3 Lag and read routing

Measure separately source generation, send queue, transport, receive/harden, redo/apply, consumer checkpoint and end-user observation. Byte lag is not a time guarantee. An idle source has zero new writes yet old last-commit timestamps; distinguish source inactivity from stale monitoring. Record source epoch, comparable position, observation timestamp and sample success. After a history rewind or restore, a numeric position alone is unsafe. Use an epoch that cannot be reused across divergent histories. A stale replica can show an account balance above actual available funds. Route approval, balance reservations, entitlement rechecks and receipt resolution to the authoritative store. Reporting can read replicas if lag within its approved policy. A strict read-your-writes request can wait within a deadline, fall back to authority, or return explicitly pending; never silently return an older representation.

### 2.4 Consistency models and session guarantees

Linearizability: each operation appears to take effect at an instant between invocation and response, preserving real-time order of non-overlapping operations. Serializability: transactions equivalent to a serial order, not necessarily real-time. Strict serializability combines transaction serializability and real-time ordering. Snapshot isolation is not automatically serializable; write skew can violate cross-row predicates. Causal consistency preserves happened-before dependencies; concurrent operations may be seen in different orders. Sequential consistency preserves each process order but not necessarily real-time order. Eventual consistency means convergence after updates cease under specified repair and connectivity assumptions, not a fixed time limit. Bounded staleness limits version/time divergence under specified conditions, potentially restricting writes when lag exceeds bounds. Consistent prefix avoids observing later updates without preceding updates in the defined stream; scope matters.

| Session guarantee | Failure example | Enforcement |
|---|---|---|
| Read-your-writes | write v8 then see v7 | minimum observed position |
| Monotonic reads | see v9 then v6 | carry highest observed position |
| Monotonic writes | second instruction applied before first | ordered session commands or dependencies |
| Writes-follow-reads | reply visible before referenced message | causal dependency token |

Session affinity is an optimization, not proof after failover. A token must bind tenant, stream, epoch and position; validate scope and authorization, cap waits, reject wrong epochs, and do not treat client-supplied positions as authority. A single scalar cannot describe causality across independent streams without a shared order. The lab uses one serialized stream per tenant and a fixed epoch; production tokens require authenticated scope and durable failover epoch management.

### 2.5 Quorums and repair

For fixed N distinct replicas, read R and write W intersect if R+W>N; writes intersect if 2W>N. N=5,R=W=3 gives minimum overlap 1, up to two unavailable replicas by count. Intersection is not enough: replicas must return appropriate versions, handle concurrent writes and membership safely; reads may require write-back or leader confirmation. Sloppy quorum may acknowledge substitutes outside the normal preference list; standard intersection no longer follows. Example N=3 home A,B,C; write acknowledged D,E during outage while read B,C returns old value. Hinted handoff stores temporary replica data destined for an unavailable home; hints expire, must survive crashes, and are not a replacement for repair. Read repair reconciles versions encountered during reads, but cold keys need background anti-entropy. Repair must handle tombstones and deletion horizons; prematurely garbage-collected tombstones can resurrect deleted records.

```mermaid
flowchart LR
 A[Home A unavailable] -. hint .-> D[Temporary D]
 B[Home B] --> Q[Read coordinator]
 C[Home C] --> Q
 D -. handoff after recovery .-> A
 Q --> V[Version comparison]
 V --> B
 V --> C
```

Merkle trees summarize canonical key ranges by hashing leaves and pairs. Compare roots, then descend mismatching branches to locate differences. Use identical range boundaries, serialization, versions and tombstones; cryptographic hash collisions are assumed negligible, not impossible. A Merkle root does not prove a consistent snapshot or authorization. For 1024 leaves, one changed leaf requires examining O(log2 1024)=10 levels, though actual messages include sibling hashes and protocol overhead. Many differences approach full scan. Compare stable snapshots or restart when versions change.

### 2.6 Conflict detection and resolution

Version vectors track per-replica update counters for an object; vector clocks represent causal event histories. Compare componentwise: x<=y if every component <=; strict dominance requires at least one smaller. [2,1] and [1,2] concurrent; merge context [2,2], then resolution at A creates [3,2]. Counters must survive restarts or use new identities; actor churn requires safe compaction. Lamport clocks preserve causal ordering but scalar comparison cannot prove causality. Last-write-wins uses deterministic total ordering (timestamp plus tie-breaker); clocks can skew, so a later real operation may lose. LWW discards concurrent intent and is inappropriate for obligations, permissions and balances. Manual resolution requires durable conflict records, maker-checker and audit. Merge rules must preserve business invariants, not just convergence.

CRDT state-based merge must be associative, commutative and idempotent, with monotonic state in a join-semilattice; operation-based variants require their own delivery/deduplication conditions. G-counter stores per-replica increments, merges componentwise max and sums. PN-counter combines two G-counters; it does not enforce nonnegative global balances. Grow-only set union converges but cannot remove. OR-set adds unique tags, removes observed tags, preserving concurrent adds; metadata and tombstone lifecycle matter. LWW register is a CRDT under deterministic total order but may lose intent. Escrow/bounded counters partition rights and require coordinated transfer of rights. CRDT convergence does not imply linearizability or serializability.

```mermaid
flowchart LR
 A[Replica A: 3,0] --> M[Merge max: 3,5]
 B[Replica B: 0,5] --> M
 M --> T[Total 8]
 M --> A
 M --> B
```

### 2.7 Failover, failback and fencing

Detect failure with timeouts, heartbeats and health evidence; suspicion is not proof of death. Establish quorum/authority before promotion. Fence the old writer at the protected resource or infrastructure boundary, not just DNS. A lease can expire while its holder pauses. Resource-side monotonic fencing tokens reject stale writes. If a token allocator rolls back on restore, old tokens may become valid again; use an independently durable epoch/authority and a documented recovery procedure. Fencing per resource only works if every write path checks it and the resource cannot diverge into two independent writable copies.

```mermaid
stateDiagram-v2
 [*] --> PrimaryHealthy
 PrimaryHealthy --> Suspected: heartbeat failure
 Suspected --> PrimaryHealthy: evidence recovers
 Suspected --> Frozen: stop unsafe writes
 Frozen --> Promoted: fence old owner and verify history
 Promoted --> Reconciled: inspect missing obligations
 Reconciled --> PrimaryHealthy: resume approved traffic
 Reconciled --> Frozen: failback requires new controlled cutover
```

Failback is a new migration, not an automatic reversal. Re-seed divergent old primary, verify replication, quiesce or coordinate writes, switch authority, validate and reopen. Preserve forensic copies before destructive repair. RPO and RTO are business objectives with measured restore drills. A 30-second replica lag does not prove maximum loss of 30 seconds if logs are missing or failure detection is stale.

### 2.8 SQL Server Availability Groups

AG replicates databases, not every instance-level object. Plan logins, jobs, certificates, linked servers, backups and listener configuration separately. SQL Server 2022 baseline: availability modes synchronous/asynchronous commit; synchronous healthy synchronized targets can support planned no-data-loss failover, and automatic failover requires appropriate configuration and cluster quorum. Asynchronous forced failover risks loss. Hardening is distinct from redo. Readable secondaries can lag even with synchronous commit. Required synchronized secondaries to commit is a separate availability/durability policy; verify edition, platform and topology. Windows WSFC and Linux cluster configurations differ. Distributed AGs have separate semantics; do not infer ordinary AG behavior from distributed AG configuration. Use listener and read-intent routing for eligible reads, not commands. `ApplicationIntent=ReadOnly` is a routing hint, not authorization. See R1–R5.

### 2.9 Redis replication

Redis primary streams changes to replicas asynchronously, supports partial resynchronization using replication IDs/backlog and full synchronization when history unavailable. Replica reads can lag; restart with persistence disabled can propagate empty state. Sentinel coordinates non-cluster failover, Cluster partitions 16384 slots with replica failover per shard. `WAIT` acknowledges preceding writes on the same client connection; `WAITAOF` (7.2+) waits for configured AOF fsync acknowledgements. Neither is a general linearizability guarantee; inspect returned counts and timeout, never assume a timeout undoes writes. Redis documentation explicitly warns about possible acknowledged-write loss during failover (R6–R9). `min-replicas-to-write` with lag threshold is risk reduction, not consensus. Redis is derived storage in this architecture; do not use its replication as sole authority for money or irreversible external effects.

### 2.10 Azure Cosmos DB consistency levels

| Level | Guarantee summary (scope/configuration dependent) | Candidate use |
|---|---|---|
| Strong | linearizable reads | critical single-item reads where topology supports it |
| Bounded staleness | configured version/time bound and consistent prefix | geographically distributed freshness-sensitive reads |
| Session | session guarantees through session tokens | customer interaction continuity |
| Consistent prefix | no out-of-order observed prefix | ordered derived history |
| Eventual | convergence without fixed bound | noncritical catalog |

Request overrides can relax the configured account consistency, not strengthen it. Session tokens are opaque and partition-bound; SDK maintains them, but multiple client processes may need explicit token propagation. A token cannot authorize access. Strong consistency and multi-write region topology have restrictions; verify account capabilities, latency, write availability and documented durability for region-loss scenarios (R10–R13). Strong read consistency is not cross-partition ACID; Cosmos transactional batch is scoped to a logical partition. Conflict resolution for multi-write accounts is separate from read consistency. Use custom conflict handling only with approved domain semantics. Do not store authoritative available funds in independent partitions and expect consistency configuration to protect cross-partition transfers.

## 03 — Capability comparison matrices

| Requirement | Single leader | Multi leader | Leaderless |
|---|---|---|---|
| Single authoritative write order | natural per shard | requires coordination | protocol-dependent |
| Local writes across isolated regions | only owner | possible | possible with reachable quorum |
| Conflict handling | failover history | mandatory for overlapping writes | mandatory for concurrent versions |
| Read scaling | followers | local replicas | replica selection |
| Operational complexity | moderate | high | high |
| Financial default | yes, fenced and durable | disjoint rights only | only proven invariant-preserving protocol |

| Mechanism | Addresses | Does not establish |
|---|---|---|
| AG synchronous commit | remote log durability | immediate readable redo |
| CDC | capture changes | delivery or transaction across systems |
| Outbox/inbox | durable intent and dedup | global exactly-once external effects |
| Quorum | intersection under assumptions | conflict semantics |
| Merkle tree | efficient divergence detection | authoritative truth |
| CRDT | deterministic convergence | arbitrary cross-object constraints |
| Redis WAIT | replication acknowledgement | lossless failover |
| Cosmos session token | session freshness | global linearizability |
| Backup + PITR | historical recovery | immediate HA |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Operation] --> B{Irreversible or financial invariant?}
 B -- Yes --> C[Authoritative transaction or proven escrow]
 B -- No --> D{Requires read-your-writes?}
 D -- Yes --> E[Version token and bounded wait or authority]
 D -- No --> F{Explicit staleness bound?}
 F -- Yes --> G[Monitor and enforce bound]
 F -- No --> H[Eventually consistent derived read]
 C --> I{Authority unavailable?}
 I -- Yes --> J[Reject or durably defer without approval]
 I -- No --> K[Commit and return durable identity]
```

Decision worksheet: document invariant, key scope, read contract, acknowledgement point, failure domains, maximum tolerable loss, failover authority, repair mechanism, conflict resolution, latency budget, recovery owner and evidence. Reject technologies that cannot enforce required invariants before comparing cost. Select multi-leader only when ownership is disjoint or conflict resolution has a proof and explicit business approval. For a regional disaster, choose between availability with potential history loss (formal incident decision) and freezing writes pending recovery. Never silently switch from strong to eventual for payment authorization.

## 05 — Practical implementation examples and laboratories

### Lab A — Build the deterministic simulation and test project

Use .NET 10 SDK, Docker on a supported SQL Server host (SQL Server Linux container is x86-64; on Apple Silicon use a supported remote x86-64 host), sqlcmd, redis-cli, curl and xUnit. Use only disposable resources; never run reset/failover commands against production. Pin reviewed package versions and image digests in CI; the examples select major-version families rather than assert current patch numbers.

```bash
mkdir ReplicationLab && cd ReplicationLab
dotnet new sln --format sln
dotnet new classlib -n Replication -f net10.0
dotnet new web -n Node -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Replication Node Tests
dotnet add Tests reference Replication
dotnet add Node reference Replication
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package StackExchange.Redis
```

Replace Replication/Class1.cs with:

```csharp
namespace Replication;
public enum Relation { Equal, Before, After, Concurrent }
public static class Versions
{
    public static Relation Compare(long[] a, long[] b)
    {
        if (a.Length != b.Length || a.Any(x => x < 0) || b.Any(x => x < 0))
            throw new ArgumentException("Invalid fixed-membership vector");
        bool less = false, greater = false;
        for (int i = 0; i < a.Length; i++)
        {
            less |= a[i] < b[i]; greater |= a[i] > b[i];
        }
        return (less, greater) switch
        {
            (true, true) => Relation.Concurrent,
            (true, false) => Relation.Before,
            (false, true) => Relation.After,
            _ => Relation.Equal
        };
    }
    public static long[] Merge(long[] a, long[] b)
    {
        _ = Compare(a,b);
        return a.Zip(b, Math.Max).ToArray();
    }
    public static long[] Tick(long[] v, int actor)
    {
        var copy = (long[])v.Clone();
        copy[actor] = checked(copy[actor] + 1);
        return copy;
    }
}
public sealed class GCounter(int members)
{
    private readonly long[] state = new long[members];
    private readonly Lock gate = new();
    public void Increment(int actor)
    {
        lock (gate) state[actor] = checked(state[actor] + 1);
    }
    public long[] Snapshot() { lock (gate) return (long[])state.Clone(); }
    public void Merge(long[] remote)
    {
        lock (gate) Versions.Merge(state, remote).CopyTo(state, 0);
    }
    public long Total => Snapshot().Sum();
}
```

One writer per actor identity is required; restarting an actor with its counter reset loses increments. The lab is in-memory and not a distributed database. Snapshots are copied; callers own their input arrays and must not mutate while merging. Tests/UnitTest1.cs:

```csharp
using Replication;
using Xunit;
public class ReplicaTests
{
    [Fact] public void ConcurrentVersions()
    {
        Assert.Equal(Relation.Concurrent, Versions.Compare([2,1],[1,2]));
        Assert.Equal(new long[]{3,2}, Versions.Tick(Versions.Merge([2,1],[1,2]),0));
    }
    [Fact] public void MergeConverges()
    {
        var a = new GCounter(2); var b = new GCounter(2);
        a.Increment(0); a.Increment(0); b.Increment(1);
        var aa = a.Snapshot(); var bb = b.Snapshot();
        a.Merge(bb); b.Merge(aa); a.Merge(bb);
        Assert.Equal(3, a.Total); Assert.Equal(a.Snapshot(), b.Snapshot());
    }
    [Fact] public void RandomMergeLaws()
    {
        var rng = new Random(731);
        for(int i=0;i<1000;i++)
        {
            long[] V() => Enumerable.Range(0,3).Select(_ => (long)rng.Next(100)).ToArray();
            var x=V(); var y=V(); var z=V();
            Assert.Equal(Versions.Merge(x,y),Versions.Merge(y,x));
            Assert.Equal(x,Versions.Merge(x,x));
            Assert.Equal(Versions.Merge(Versions.Merge(x,y),z),Versions.Merge(x,Versions.Merge(y,z)));
        }
    }
}
```

Run `dotnet test`. Expected: three passing tests. Extend with out-of-order duplicates, delayed messages, overflow, invalid membership and crash/restart counter persistence. This is property-style seeded generation, not a proof of arbitrary distributed execution.

### Lab B — Quorum, sloppy quorum and Merkle anti-entropy simulation

```csharp
// Add to Replication/Repair.cs
using System.Security.Cryptography;
using System.Text;
namespace Replication;
public static class Repair
{
    public static int MinOverlap(int n,int r,int w)
    {
        if(n<1 || r<1 || w<1 || r>n || w>n) throw new ArgumentException();
        return Math.Max(0,r+w-n);
    }
    // Fixed sorted key universe, canonical value already encoded by caller.
    // Include versions and tombstones in that encoding.
    public static byte[][] Tree(string[] canonicalLeaves)
    {
        int n=canonicalLeaves.Length;
        if(n==0 || (n & (n-1))!=0) throw new ArgumentException("Power of two required");
        var tree=new byte[2*n][];
        for(int i=0;i<n;i++)
            tree[n+i]=SHA256.HashData(Encoding.UTF8.GetBytes("leaf:"+canonicalLeaves[i]));
        for(int i=n-1;i>0;i--)
            tree[i]=SHA256.HashData(new byte[]{1}.Concat(tree[2*i]).Concat(tree[2*i+1]).ToArray());
        return tree;
    }
    public static int[] Differences(byte[][] a,byte[][] b)
    {
        if(a.Length!=b.Length || a.Length<2) throw new ArgumentException();
        var result=new List<int>(); int n=a.Length/2;
        void Visit(int i)
        {
            if(a[i].AsSpan().SequenceEqual(b[i])) return;
            if(i>=n) { result.Add(i-n); return; }
            Visit(2*i); Visit(2*i+1);
        }
        Visit(1); return result.ToArray();
    }
}
```

Test `Differences(Tree(["a:v1","b:v1","c:v1","d:v1"]),Tree(["a:v1","b:v2","c:v1","d:v1"]))` returns `[1]`. For actual repair, use unambiguous length-prefixed key/version/value encoding, equal snapshot boundaries and authenticated peers. Resolve conflicting versions before copying, do not blindly choose the newest wall-clock timestamp. Exercise fixed N=3, R=W=2 versus substitute nodes D,E; enumerate all pairs of home quorums and demonstrate intersection; then show a substitute write D,E does not intersect read B,C. Model hinted handoff by queuing `(target, key, version, payload)` until delivery; duplicate handoff must be idempotent. Remove a tombstone before offline replica rejoins and demonstrate resurrection; repeat with retained tombstone. This is a simulator, not a quorum protocol implementation.

### Lab C — SQL-authoritative financial model with ordered replication stream

Run SQL Server 2022 Developer in a disposable host with a strong environment-provided password. Use `sqlcmd -b` with credentials from protected environment, TLS trusted for the lab only. Create a new database exactly once. No production authentication or full general ledger, only fixed SGD minor-unit accounts. One stream per tenant deliberately serializes writes; later measure contention.

```sql
CREATE DATABASE ReplicationDecisionLab;
GO
ALTER DATABASE ReplicationDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE ReplicationDecisionLab SET ALLOW_SNAPSHOT_ISOLATION ON;
GO
USE ReplicationDecisionLab;
GO
CREATE TABLE dbo.StreamHead(
 TenantId int PRIMARY KEY, Epoch uniqueidentifier NOT NULL,
 Position bigint NOT NULL CHECK(Position>=0));
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 Amount bigint NOT NULL CHECK(Amount>0), Position bigint NOT NULL,
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,RequestId),
 CONSTRAINT UQ_Receipt_Position UNIQUE(TenantId,Position),
 CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account,
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account);
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Leg tinyint NOT NULL CHECK(Leg IN(1,2)), AccountId int NOT NULL,
 SignedMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,RequestId,Leg),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt,
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account);
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, Position bigint NOT NULL,
 RequestId uniqueidentifier NOT NULL, EventId uniqueidentifier NOT NULL UNIQUE,
 CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,Position),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt);
CREATE TABLE dbo.Progress(
 TenantId int PRIMARY KEY, Epoch uniqueidentifier NOT NULL,
 Position bigint NOT NULL CHECK(Position>=0));
CREATE TABLE dbo.ReadBalance(
 TenantId int NOT NULL, AccountId int NOT NULL, BalanceMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Inbox(
 TenantId int NOT NULL, Position bigint NOT NULL, EventId uniqueidentifier NOT NULL UNIQUE,
 PRIMARY KEY(TenantId,Position));
INSERT dbo.StreamHead VALUES(1,NEWID(),0),(2,NEWID(),0);
INSERT dbo.Account VALUES(1,1,100000,100000),(1,2,50000,50000),
 (2,1,100000,100000),(2,2,50000,50000);
INSERT dbo.Progress SELECT TenantId,Epoch,0 FROM dbo.StreamHead;
INSERT dbo.ReadBalance SELECT TenantId,AccountId,BalanceMinor FROM dbo.Account;
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@RequestId uniqueidentifier,@SourceId int,@DestinationId int,
 @Amount bigint,@Fault tinyint=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction ownership required',1;
 IF @RequestId IS NULL OR @Amount IS NULL OR @Amount<=0 OR @Amount>1000000000
    OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId
    THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @pos bigint,@epoch uniqueidentifier,@old bigint,@s int,@d int,@a bigint;
  SELECT @pos=Position,@epoch=Epoch FROM dbo.StreamHead WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId;
  IF @pos IS NULL THROW 51001,'Unknown tenant',1;
  SELECT @old=Position,@s=SourceId,@d=DestinationId,@a=Amount FROM dbo.Receipt
   WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @old IS NOT NULL
  BEGIN
   IF @s<>@SourceId OR @d<>@DestinationId OR @a<>@Amount THROW 51002,'Request conflict',1;
   COMMIT;
   SELECT @epoch AS Epoch,@old AS Position,CAST(1 AS bit) AS Replay; RETURN;
  END;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@Amount
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51003,'Debit rejected',1;
  IF @Fault=1 THROW 51004,'Injected rollback',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@Amount
   WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51001,'Unknown destination',1;
  SET @pos=@pos+1;
  UPDATE dbo.StreamHead SET Position=@pos WHERE TenantId=@TenantId;
  INSERT dbo.Receipt VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@Amount,@pos);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@Amount),
   (@TenantId,@RequestId,2,@DestinationId,@Amount);
  INSERT dbo.Outbox(TenantId,Position,RequestId,EventId) VALUES(@TenantId,@pos,@RequestId,NEWID());
  COMMIT;
  IF @Fault=2 THROW 51005,'Simulated lost acknowledgement',1;
  SELECT @epoch AS Epoch,@pos AS Position,CAST(0 AS bit) AS Replay;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

The transaction locks the tenant stream first, making positions contiguous in committed order for this fixture. All mutation paths must use the same lock contract; direct DML is forbidden in a deployed application. Rejects are not persisted receipts; the same rejected instruction may succeed later if funds change. The fault switch is SQL-only lab instrumentation. An acknowledged receipt can disappear on data-loss restore; the fixed epoch in this lab is not a DR mechanism. Real recovery requires independently retained instructions and evidence, and new epoch issuance with fenced ownership.

### Lab D — Apply logical changes atomically and read a session watermark

```sql
CREATE OR ALTER PROCEDURE dbo.ApplyNext @TenantId int,@Fault bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Own transaction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @p bigint,@e uniqueidentifier,@event uniqueidentifier,@request uniqueidentifier,
    @s int,@d int,@a bigint;
  SELECT @p=Position,@e=Epoch FROM dbo.Progress WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId;
  IF @p IS NULL THROW 51001,'Unknown tenant',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.StreamHead WHERE TenantId=@TenantId AND Epoch=@e)
    THROW 51006,'Epoch mismatch',1;
  SELECT @event=EventId,@request=RequestId FROM dbo.Outbox WHERE TenantId=@TenantId AND Position=@p+1;
  IF @event IS NULL BEGIN COMMIT; RETURN; END;
  SELECT @s=SourceId,@d=DestinationId,@a=Amount FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@request;
  INSERT dbo.Inbox VALUES(@TenantId,@p+1,@event);
  UPDATE dbo.ReadBalance SET BalanceMinor=BalanceMinor-@a WHERE TenantId=@TenantId AND AccountId=@s;
  IF @@ROWCOUNT<>1 THROW 51007,'Missing projection account',1;
  IF @Fault=1 THROW 51004,'Injected projector rollback',1;
  UPDATE dbo.ReadBalance SET BalanceMinor=BalanceMinor+@a WHERE TenantId=@TenantId AND AccountId=@d;
  IF @@ROWCOUNT<>1 THROW 51007,'Missing projection account',1;
  UPDATE dbo.Progress SET Position=@p+1 WHERE TenantId=@TenantId;
  COMMIT;
 END TRY
 BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

This same-database projector models asynchronous logical replication; it is not an AG or a real broker. In production consume authenticated immutable event payloads, verify sequence gaps, retain a consistent snapshot plus event history, apply inbox/effect/checkpoint in one consumer-local transaction, acknowledge after commit. Separate store cannot join producer receipt table. Observe source head and checkpoint within a coherent snapshot; if head>checkpoint and next event remains absent after a bounded recheck, alert on gap. Retention must never remove unconsumed history.

```sql
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;
BEGIN TRAN;
SELECT h.TenantId,h.Epoch,h.Position AS SourcePosition,p.Position AS AppliedPosition,
 h.Position-p.Position AS LagEvents
FROM dbo.StreamHead h JOIN dbo.Progress p ON p.TenantId=h.TenantId;
SELECT * FROM dbo.ReadBalance WHERE TenantId=1 ORDER BY AccountId;
COMMIT;
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
```

Expected after a new 12500-minor-unit transfer: head 1, checkpoint 0, source balances 87500/62500, read model 100000/50000. `EXEC dbo.ApplyNext 1,1` rolls back inbox, balance and checkpoint; `EXEC dbo.ApplyNext 1,0` applies once. A second successful call with no next event does nothing. Run multiple sessions concurrently; checkpoint row lock serializes application. Rebuild offline by stopping writers/projectors, restoring opening balances and resetting inbox/checkpoint transactionally, replaying entire retained stream and validating each account; online rebuild needs shadow generation and atomic cutover. Do not execute a destructive rebuild on live financial tables.

### Lab E — ASP.NET Core session-aware API and Redis derived reads

Use Node/Program.cs below. Fixed tenant 1, unauthenticated loopback educational host; never expose publicly. SQL connection supplied via `ConnectionStrings__Bank`. Use SQL user allowed only intended procedures and query views in production. Each operation owns a separate SqlConnection. No automatic command retry. The API returns a token consisting of epoch and position; production binds it to authorized stream and tenant, validates token format and signs it if trusted input is needed. Here the token is only a caller freshness demand, never a permission.

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
using StackExchange.Redis;
using System.Text.Json;

var b=WebApplication.CreateBuilder(args);
var cs=b.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection required");
b.Services.AddSingleton(new Store(cs));
b.Services.AddSingleton(new SemaphoreSlim(16,16));
var app=b.Build();
app.MapPost("/transfers",async (Transfer t,Store store,SemaphoreSlim gate,CancellationToken ct)=>
{
    if(t.RequestId==Guid.Empty || t.SourceId<=0 || t.DestinationId<=0 ||
       t.SourceId==t.DestinationId || t.Amount is <=0 or >1000000000)
        return Results.BadRequest();
    if(!await gate.WaitAsync(0,ct)) return Results.StatusCode(503);
    try { return Results.Ok(await store.Post(t,ct)); }
    catch(SqlException e) when(e.Number==51002) { return Results.Conflict(); }
    catch(SqlException e) when(e.Number is 51001 or 51003) { return Results.BadRequest(); }
    catch(SqlException) { return Results.Problem(statusCode:503,title:"Outcome not established; verify original identity"); }
    catch(OperationCanceledException) { return Results.Problem(statusCode:503,title:"Outcome not established"); }
    finally { gate.Release(); }
});
app.MapGet("/balances/{account:int}",async (int account,Guid? epoch,long? min,Store store,SemaphoreSlim gate,CancellationToken ct)=>
{
    if(min is <0 || (epoch.HasValue!=min.HasValue)) return Results.BadRequest();
    if(!await gate.WaitAsync(0,ct)) return Results.StatusCode(503);
    try
    {
        var v=await store.Read(account,ct);
        if(v is null) return Results.NotFound();
        if(epoch.HasValue && epoch.Value!=v.Epoch) return Results.Conflict(new { reason="epoch_changed" });
        if(min.HasValue && v.Position<min.Value) return Results.Json(new { reason="projection_pending",v.Position },statusCode:202);
        return Results.Ok(v);
    }
    finally { gate.Release(); }
});
app.MapGet("/receipts/{request:guid}",async (Guid request,Store store,CancellationToken ct)=>
{
    var result=await store.Receipt(request,ct);
    return result is null ? Results.NotFound() : Results.Ok(result);
});
app.Run();
record Transfer(Guid RequestId,int SourceId,int DestinationId,long Amount);
record Token(Guid Epoch,long Position,bool Replay);
record Balance(Guid Epoch,long Position,long BalanceMinor);
record ReceiptResult(Guid RequestId,int SourceId,int DestinationId,long Amount,long Position);
sealed class Store(string cs)
{
    public async Task<Token> Post(Transfer t,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=new SqlCommand("dbo.PostTransfer",c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        q.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        q.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=t.RequestId;
        q.Parameters.Add("@SourceId",SqlDbType.Int).Value=t.SourceId;
        q.Parameters.Add("@DestinationId",SqlDbType.Int).Value=t.DestinationId;
        q.Parameters.Add("@Amount",SqlDbType.BigInt).Value=t.Amount;
        await using var r=await q.ExecuteReaderAsync(ct);
        if(!await r.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return new(r.GetGuid(0),r.GetInt64(1),r.GetBoolean(2));
    }
    public async Task<Balance?> Read(int id,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var tx=(SqlTransaction)await c.BeginTransactionAsync(IsolationLevel.Snapshot,ct);
        await using var q=new SqlCommand("SELECT p.Epoch,p.Position,b.BalanceMinor FROM dbo.Progress p JOIN dbo.ReadBalance b ON b.TenantId=p.TenantId WHERE p.TenantId=1 AND b.AccountId=@id",c,tx);
        q.Parameters.Add("@id",SqlDbType.Int).Value=id;
        Balance? v;
        await using(var r=await q.ExecuteReaderAsync(ct))
            v=await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetInt64(1),r.GetInt64(2)):null;
        await tx.CommitAsync(ct); return v;
    }
    public async Task<ReceiptResult?> Receipt(Guid request,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=new SqlCommand("SELECT RequestId,SourceId,DestinationId,Amount,Position FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@id",c);
        q.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=request;
        await using var r=await q.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetInt32(1),r.GetInt32(2),r.GetInt64(3),r.GetInt64(4)):null;
    }
}
```

Start two processes with `dotnet run --project Node --no-launch-profile --urls http://127.0.0.1:5101` and port 5102. POST same GUID and payload to each. Expect identical position, Replay false then true. Query `/balances/1?epoch=<returned-guid>&min=1` before and after ApplyNext. Before: 202 with current position; after: 200. Retain maximum observed position for monotonic reads. A missing receipt is not proof of nonexecution when command may be in flight or history was lost. Reuse same identity only against verified authoritative history. Production should protect receipt lookup with its own bounded gate, expose readiness, enforce authentication and use explicit unknown outcome contract; lab deliberately omits these. The receipt endpoint is an authoritative query, never routed to a lagging read replica.

Redis derived snapshot adapter (separate example, not wired into API): use a shared multiplexer, serialize only approved immutable DTOs. On a cache hit validate epoch and minimum position; when freshness is time-based include trustworthy observation time and hard maximum age. Never refresh an old version's TTL merely because read frequently. Cache misses fall back to bounded SQL reads or return pending. Example immutable version key:

```csharp
// Inside an async method with a shared IDatabase redis and a fresh SQL snapshot v:
string key = $"rep:v1:t1:a{account}:e{v.Epoch:N}:p{v.Position}";
await redis.StringSetAsync(key, JsonSerializer.Serialize(v), TimeSpan.FromSeconds(30));
```

Resolve current expected position from a trusted source before selecting key; if key lookup requires authority, performance may not improve. An unversioned pointer can regress during races or failover; do not use it as proof. For mutable latest cache, compare revisions atomically, avoid Lua double precision for 64-bit positions (use fixed-width decimal strings or suitable exact comparison), and treat loss of metadata as loss of cache authority. Redis is optional; never make financial posting depend on it.

### Lab F — Redis replication and failover experiments

Use isolated Docker network and two instances, no host port publishing. Example shell:

```bash
docker network create repl-lab
docker run -d --name repl-p --network repl-lab redis:7.2 redis-server --appendonly yes
docker run -d --name repl-s --network repl-lab redis:7.2 redis-server --appendonly yes --replicaof repl-p 6379
docker exec repl-p redis-cli INFO replication
docker exec repl-s redis-cli INFO replication
# One redis-cli session: preceding writes and WAIT use same connection.
docker exec -i repl-p redis-cli <<'REDIS'
SET lab:status v1
WAIT 1 1000
WAITAOF 1 1 1000
REDIS
docker exec repl-s redis-cli GET lab:status
```

Wait for initial link up and inspect offsets. Disconnect replica with `docker network disconnect repl-lab repl-s`, write v2 on primary, run WAIT in same session, and observe acknowledgement count zero if no replica connected. Observe old v1 via docker exec (local socket/network). Reconnect and observe resync with INFO replication. For a deliberately lossy promotion, disconnect replica after v1, write v2 on primary, then stop old primary before `docker exec repl-s redis-cli REPLICAOF NO ONE`; read v1 on promoted replica. Do not reconnect former primary as writable; reconfigure or rebuild it as a replica under operator control. This manual promotion is not Sentinel or Cluster and intentionally demonstrates loss, not a recommended failover procedure. Record full/partial resync, replication offsets and actual observed values. Cleanup `docker rm -f repl-p repl-s; docker network rm repl-lab`. Separate Sentinel test requires three independent Sentinel voters, authenticated clients and controlled failure domains; do not infer HA from two containers on one machine.

### Lab G — SQL Server AG and CDC exercises (requires provisioned HA environment)

Set up supported SQL Server 2022 instances with appropriate licensing, cluster quorum, endpoints, listener, full recovery model, tested backups and secondary seeding per R1–R5. Do not use a single Docker instance as evidence of AG behavior. Query the following on each replica with least required monitoring permission (SQL Server 2022 relevant server DMVs require VIEW SERVER PERFORMANCE STATE; confirm individual DMV requirements):

```sql
SELECT ar.replica_server_name, DB_NAME(drs.database_id) AS dbname,
 drs.is_local, drs.is_primary_replica,drs.synchronization_state_desc,
 drs.synchronization_health_desc, drs.log_send_queue_size,drs.log_send_rate,
 drs.redo_queue_size,drs.redo_rate,drs.last_hardened_lsn,drs.last_redone_lsn,
 drs.last_commit_time
FROM sys.dm_hadr_database_replica_states drs
JOIN sys.availability_replicas ar ON ar.replica_id=drs.replica_id;
```

Primary and secondary views differ; compare remote cached reports with local observations. Log send/redo queue sizes KB; rates KB/s; NULL or zero rate makes division unreliable. Track HADR_SYNC_COMMIT wait deltas, log flush latency, network RTT, cluster health and redo contention. Use listener connection with `ApplicationIntent=ReadWrite;MultiSubnetFailover=True;Encrypt=True;TrustServerCertificate=False` and trusted certificate. Use separate read-intent connection only for approved stale queries. Exercise: insert unique receipt markers; record local and remote durability/apply timestamps; deliberately pause data movement in disposable secondary using supported administration; observe queues and eligibility. Resume and confirm synchronization. Run planned failover only once all target databases synchronized and quorum healthy. Record client reconnect latency, lost acknowledgements, actual receipt state. Forced failover is a separate approved destructive drill with possible loss; capture old history and freeze downstream publication/reconcile. Never automate forced failover based on a single health probe.

CDC exercise in a separate disposable non-AG database: enable SQL Agent and CDC with `sys.sp_cdc_enable_db`; enable a dedicated test table with `sys.sp_cdc_enable_table` (source schema/table, role and capture instance). Compare `sys.fn_cdc_get_min_lsn`, `sys.fn_cdc_get_max_lsn`, `cdc.fn_cdc_get_all_changes_<capture_instance>`; inclusive ranges require next starting LSN via `sys.fn_cdc_increment_lsn`. CDC is asynchronous; check capture lag and cleanup retention before replay. Snapshot/bootstrap must be aligned to capture boundary using a documented method, not arbitrary independent snapshot and max LSN. On retention gap, stop, re-snapshot and reconcile. Schema changes and AG capture job ownership require explicit operational setup. This is a guided configuration exercise, not an automated full AG/CDC deployment.

### Lab H — Cosmos DB consistency and session propagation

Use an isolated Cosmos DB for NoSQL account, container partition key `/tenantId`, and two SDK clients. Install reviewed Microsoft.Azure.Cosmos and Azure.Identity packages in a separate console project. Use Entra authentication with scoped data-plane role, no hard-coded keys. Example fragment (inside async Main):

```csharp
using Azure.Identity;
using Microsoft.Azure.Cosmos;
var endpoint=Environment.GetEnvironmentVariable("COSMOS_ENDPOINT")!;
using var a=new CosmosClient(endpoint,new DefaultAzureCredential());
using var b=new CosmosClient(endpoint,new DefaultAzureCredential());
var ca=a.GetContainer("lab","status"); var cb=b.GetContainer("lab","status");
var pk=new PartitionKey("tenant1");
var id=Guid.NewGuid().ToString("N");
var write=await ca.CreateItemAsync(new { id,tenantId="tenant1",version=1 },pk);
var read=await cb.ReadItemAsync<System.Text.Json.JsonElement>(id,pk,
    new ItemRequestOptions { SessionToken=write.Headers.Session, ConsistencyLevel=ConsistencyLevel.Session });
Console.WriteLine(read.StatusCode);
```

Use account default Session or stronger where supported; a weaker account cannot be upgraded per request. The opaque session token is scoped to the appropriate partition; do not parse or reuse across unrelated tenants. Test without passing token (may still see latest; no stale-read guarantee), with token, cross-region client preference, throttling and region failover in approved environment. Use appropriate SDK JSON serializer if JsonElement compatibility differs; verify actual response body using a typed DTO in your selected SDK version. Track RU, latency, retry count and status/substatus. Compare consistency options against topology restrictions and documented RPO, not marketing labels. Cosmos transactions across different partition keys are not provided by transactional batch; test same-partition batch rollback separately. This optional cloud lab requires a provisioned account and incurs cost; no account was created.

### Lab I — Concurrency, fencing and independent reconciliation

Reset the disposable fixture between scenarios by recreating the lab database, or use separate seeded tenants. Never reset a durable identity namespace in production. Run the following in two independent SQL sessions against a fresh tenant 1. Use distinct IDs for competing operations, and the same ID for duplicate tests.

```sql
-- Session A
EXEC dbo.PostTransfer 1,'11111111-1111-4111-8111-111111111111',1,2,80000,0;
-- Session B (separate connection; run concurrently)
EXEC dbo.PostTransfer 1,'22222222-2222-4222-8222-222222222222',1,2,80000,0;
```

Expected: one commits, one fails with 51003, balances 20000/130000, exactly one receipt, two postings, one outbox and head 1. Winner is nondeterministic. For a forced interleaving hold `UPDLOCK,HOLDLOCK` on StreamHead in a separate transaction while the two calls start; observe blocking, then release. Never hold a transaction open in application code while waiting for human input. Repeat with identical GUID and payload: both calls return same position, one replay, no second effect. Repeat with same GUID and different amount: 51002. For fault=1 after debit verify no effects and no position gap. For fault=2 after commit verify receipt and replay using original payload. This is logical acknowledgement loss, not a true transport fault; inject actual response interruption with a controlled proxy or stop a test client after dispatch and use authoritative receipt inspection. Do not assume cancellation proves rollback.

Resource-side fence exercise (same authoritative SQL instance, independent of stream positions):

```sql
CREATE TABLE dbo.JobLease(
 JobId int PRIMARY KEY, Fence bigint NOT NULL, Owner uniqueidentifier NULL,
 LeaseUntil datetime2 NULL, Completed bit NOT NULL DEFAULT 0);
INSERT dbo.JobLease(JobId,Fence) VALUES(1,0);
GO
CREATE OR ALTER PROCEDURE dbo.ClaimJob @JobId int,@Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 IF @Owner IS NULL THROW 51010,'Owner required',1;
 UPDATE dbo.JobLease SET Fence=Fence+1,Owner=@Owner,
 LeaseUntil=DATEADD(second,5,SYSUTCDATETIME())
 OUTPUT inserted.Fence,inserted.LeaseUntil
 WHERE JobId=@JobId AND Completed=0 AND (Owner IS NULL OR LeaseUntil<=SYSUTCDATETIME());
END;
GO
CREATE OR ALTER PROCEDURE dbo.CompleteJob @JobId int,@Owner uniqueidentifier,@Fence bigint
AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.JobLease SET Completed=1
 WHERE JobId=@JobId AND Owner=@Owner AND Fence=@Fence AND Completed=0
 AND LeaseUntil>SYSUTCDATETIME();
 IF @@ROWCOUNT<>1 THROW 51011,'Stale ownership or completed',1;
END;
GO
```

Call ClaimJob with GUID A, save fence 1, wait more than five seconds, call with GUID B, save fence 2. A's CompleteJob must fail, B's must succeed if within lease. In a real job, resource effect and completion belong to one transaction; this toy effect is only the Completed flag. A real lease allocator needs clock-jump analysis, renewals, timeout bounds, persistent identity and failover epochs. Time-based lease cannot prove old worker stopped. A stale worker can still invoke an external system that ignores fencing, so external side effects need stable partner idempotency or definitive reconciliation.

Independent reconciliation (run while quiesced or in one snapshot transaction). Every query should return no discrepancies:

```sql
-- Check exact expected source and destination legs, not merely sum zero.
SELECT r.* FROM dbo.Receipt r
WHERE NOT EXISTS(SELECT 1 FROM dbo.Posting p WHERE p.TenantId=r.TenantId
 AND p.RequestId=r.RequestId AND p.Leg=1 AND p.AccountId=r.SourceId AND p.SignedMinor=-r.Amount)
 OR NOT EXISTS(SELECT 1 FROM dbo.Posting p WHERE p.TenantId=r.TenantId
 AND p.RequestId=r.RequestId AND p.Leg=2 AND p.AccountId=r.DestinationId AND p.SignedMinor=r.Amount);
SELECT a.TenantId,a.AccountId,a.BalanceMinor,
 CAST(a.OpeningMinor AS decimal(38,0))+COALESCE(SUM(CAST(p.SignedMinor AS decimal(38,0))),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>CAST(a.OpeningMinor AS decimal(38,0))+COALESCE(SUM(CAST(p.SignedMinor AS decimal(38,0))),0);
SELECT r.* FROM dbo.Receipt r LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.Position=r.Position AND o.RequestId=r.RequestId
WHERE o.Position IS NULL;
SELECT o.* FROM dbo.Outbox o JOIN dbo.Progress p ON p.TenantId=o.TenantId
LEFT JOIN dbo.Inbox i ON i.TenantId=o.TenantId AND i.Position=o.Position AND i.EventId=o.EventId
WHERE o.Position<=p.Position AND i.EventId IS NULL;
-- Validate projection at its own checkpoint, not against potentially newer source.
SELECT a.TenantId,a.AccountId,b.BalanceMinor
FROM dbo.Account a JOIN dbo.Progress c ON c.TenantId=a.TenantId
LEFT JOIN dbo.ReadBalance b ON b.TenantId=a.TenantId AND b.AccountId=a.AccountId
OUTER APPLY(SELECT SUM(CAST(p.SignedMinor AS decimal(38,0))) AS Applied
 FROM dbo.Posting p JOIN dbo.Receipt r ON r.TenantId=p.TenantId AND r.RequestId=p.RequestId
 WHERE p.TenantId=a.TenantId AND p.AccountId=a.AccountId AND r.Position<=c.Position) x
WHERE b.AccountId IS NULL OR b.BalanceMinor<>CAST(a.OpeningMinor AS decimal(38,0))+COALESCE(x.Applied,0);
SELECT h.TenantId FROM dbo.StreamHead h JOIN dbo.Progress p ON p.TenantId=h.TenantId
WHERE h.Epoch<>p.Epoch OR p.Position>h.Position OR h.Position<>(SELECT COUNT_BIG(*) FROM dbo.Receipt r WHERE r.TenantId=h.TenantId)
 OR h.Position<>COALESCE((SELECT MAX(r.Position) FROM dbo.Receipt r WHERE r.TenantId=h.TenantId),0);
```

These checks do not prove all accepted external instructions are present after data loss. Compare to an independently retained manifest of accepted request IDs and payloads, external confirmations and settlement statements. Detect missing receipts, mismatched amounts, orphan effects and duplicate obligations; stop processing on unexplained mismatch. Global sums alone cannot detect an incorrect but balanced transfer. Retention and historical reconstruction must be tested.

### Lab J — Failure injection, benchmarking and architecture verification

Test only approved disposable resources. Capture baseline before each change. Run read-only load against both nodes, then vary writer concurrency and projector throughput. Install k6; use this `read.js` against loopback API after seeding:

```javascript
import http from 'k6/http';
import {check} from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'60s',preAllocatedVUs:20,maxVUs:100}},thresholds:{http_req_failed:['rate<0.01'],http_req_duration:['p(95)<100','p(99)<250'],dropped_iterations:['count==0']}};
export default function(){
 const url=__ENV.BASE_URL || 'http://127.0.0.1:5101';
 const r=http.get(url+'/balances/1');
 check(r,{'read ok':v=>v.status===200});
}
```

Thresholds are illustrative, not approved SLOs. Record offered rate, achieved rate, p50/p95/p99, dropped iterations, errors by cause, SQL CPU and lock waits, connection occupancy, source/head lag, cache hit ratios and resource limits. Use separate write workload with unique IDs, fixed manifest, funded independent accounts and expected business rejection classification. Do not benchmark a draining two-account fixture as sustained successful payment throughput. Compare same offered load, topology, warmup, dataset and durability policy. Run multiple trials and retain raw distributions. For microbenchmarks compare vector merge/serialization with BenchmarkDotNet in Release; use sizes 3, 32, 256 and record allocation. Never extrapolate local merge CPU to distributed consistency latency.

| Fault | Injection in isolated environment | Required outcome |
|---|---|---|
| Delayed logical replication | pause ApplyNext loop | 202 for unsatisfied watermark; no stale success |
| Duplicate delivery | replay event identity | checkpoint/effect unchanged |
| Out-of-order event | inject missing position in separate simulator | wait or quarantine, no skip |
| SQL unavailable | stop disposable SQL or disconnect test network | no cached approval; bounded errors |
| Lost response | abort client after dispatch | original identity resolves, no duplicate effect |
| Redis partition | disconnect replica | stale read detected by policy; financial core unaffected |
| Old worker resumes | fence lab | stale completion rejected |
| History rewind | isolated restore to earlier point | old epoch invalidated, obligations reconciled before reopen |
| Clock skew | inject fake application clock | elapsed deadlines use monotonic clock; leases not assumed safe |
| Region loss | provisioned DR drill | old primary fenced, measured recovery and loss assessment |

Stop criteria: any unexplained financial discrepancy, unsafe dual authority, uncontrolled external calls, production connectivity, exhausted disk or failure of monitoring. Restore topology, verify all durable records, compare manifest and document actual RPO/RTO. Record first failure; do not rerun until green without investigation.

Architecture test strategy: extract Domain, Application, Infrastructure and API projects following Phase 02. Domain must not reference SqlClient, Redis or ASP.NET Core; financial command port must not call cached balance provider. Example after extracting a domain assembly:

```csharp
// In an architecture test referencing the extracted domain project:
// var refs = typeof(Bank.Domain.Transfer).Assembly.GetReferencedAssemblies();
// Assert.DoesNotContain(refs, a => a.Name!.StartsWith("StackExchange.Redis") ||
//    a.Name.StartsWith("Microsoft.Data.SqlClient") || a.Name.StartsWith("Microsoft.AspNetCore"));
```

The sample is intentionally a template because the educational Node is a single project. Add analyzer rules for forbidden project dependencies, contract tests for token epoch/scope, and integration tests proving financial commands succeed with cache unavailable. Verify database permissions with actual restricted principal; no test-only identity or fault endpoints in production build.

## 06 — Enterprise scenarios and distributed financial correctness

| Scenario | Selected consistency | Recovery contract |
|---|---|---|
| Internal transfer | local authoritative ACID | same request receipt; exact postings |
| Customer dashboard | bounded or eventual derived read | watermark/time and stale display label |
| Payment confirmation | read-your-writes | authority or minimum version pending |
| Interbank settlement | durable Saga and reservations | stable rail reference, unknown outcome verification |
| Multi-region ledger | exclusive shard authority | fenced promotion; no independent double spend |
| Fraud decision | authoritative current policy where required | fail closed or manual review |
| Product catalog | eventual CRDT or versioned replication | deterministic semantic conflict policy |
| Security entitlements | authoritative transactional recheck | no stale permission for high-risk action |
| Regulatory report | consistent historical snapshot | reproducible watermark and reconciliation |
| Offline branch | preallocated escrow rights | no over-allocation; auditable rights transfer |

### Multi-region design and migration

```mermaid
flowchart LR
 subgraph Region A
 A[API and writer] --> P[SQL primary]
 P --> S[Local synchronous secondary]
 end
 subgraph Region B
 B[API and read workers] --> R[DR secondary]
 R --> D[Derived reports]
 end
 P -. async WAN log .-> R
 B -->|authoritative commands| A
 P --> O[Durable outbox]
 O --> D
```

Use separate failure domains for quorum voters and dependencies; do not assume three nodes on one host survive host loss. A witness contributes to cluster arbitration, not a full data copy. If WAN disconnects, Region B can show approved cached reports, not approve financial commands. Route new commands only to current verified owner. Regional failover requires decision on whether lost history is acceptable; a forced failover may recover service but invalidate previous acknowledged receipts. Reconcile against independent acceptance records, quarantine affected accounts, stop outbox publishers until history ownership established. Never replay missing financial events merely from stale cache. Use new epoch from independent authority, expire old session tokens, reseed projections and reissue verified tokens. Failback requires catch-up, fencing and cutover evidence, not simply DNS rollback.

### Escrow example

Account has 100000 minor units. Allocate A 60000 and B 40000 of exclusive spending rights, recorded authoritatively. A can approve up to its remaining 60000; B up to 40000, even disconnected, only if local durable records and external payment semantics support this model. A request for 80000 cannot be approved by either isolated branch. Reallocation requires coordinated transfer of rights, never independent minting. Test duplicate rights transfer, branch loss, rollback, replay, reservation/capture and reconciliation. Not implemented in lab; general unrestricted CRDT counter is insufficient.

### Settlement Saga

Reserve funds locally, persist stable external instruction and outbox, submit to rail, record definitive confirmation or unknown. Unknown retains reservation; query rail by stable reference. Capture only after confirmed acceptance according to policy; release only on definitive rejection or permitted cancellation. Each transition is durable and idempotent. External rail might not support fencing; do not retry blindly. Reconcile against statement and independent manifest. This extends Phase 02 capstone and does not implement a real rail.

## 07 — Performance, security and operations

### Worked calculations

1. Replication bandwidth: 4000 transactions/s × 2 KiB log/transaction = 8,192,000 B/s = 8.192 MB/s or 65.536 Mbit/s. Two independent follower streams need about 131.1 Mbit/s before protocol overhead; provision headroom and measure compression, bursts and retransmits.
2. WAN backlog: generated 12 MB/s, link ships 8 MB/s, 15 minutes produces 3600 MB backlog. Restored shipping capacity 20 MB/s with continued 12 MB/s writes drains in 3600/8=450 s (7.5 min). If capacity <= arrival, backlog never drains. Redo may remain bottleneck after transport catches up.
3. RPO model: async replica hardens 12000 receipts behind source at 600 commits/s steady rate; about 20 s of history in this idealization. Actual loss depends on durable LSN/history and unknown accepted obligations, not queue/time alone.
4. RTO model: detection 15 s + arbitration/fencing 20 s + redo/recovery 40 s + reconnect 10 s + reconciliation gate 120 s = 205 s. Parallel steps use critical path, not blind sum. Measure safe reopening, not just listener availability.
5. Synchronous write: local flush 3 ms, remote RTT 80 ms + remote harden 5 ms. If parallel, lower-bound modeled acknowledgement max(3,85)=85 ms plus processing. At 1000 commits/s Little's Law gives 85 concurrent operations on average; tenant stream serialization limits a single tenant to at most ~11.8/s in this simple no-batching model, even if many other tenants can execute concurrently. Do not relax correctness solely to improve latency.
6. Quorum availability: N=3, W=2, independent node availability p=.99. P=3p²(1-p)+p³=.999702=99.9702%. Shared networks, failover delay and correlated outages invalidate independence. N=5 majority=3 yields ~99.99901494% in same model, not an SLA.
7. Quorum latency: three independent replicas respond at 4, 7, 80 ms; waiting for any two gives 7 ms, all three gives 80 ms, before coordinator and durability. This order statistic is not a guarantee; failures and version resolution may require more work.
8. Merkle memory: full binary tree of 2^20 leaves has 2^21-1 nodes, ×32 bytes ≈64 MiB hashes alone. Canonical records, buffers and object overhead additional. Use partitioned ranges and incremental updates.
9. Vector metadata: 32 actors × 8-byte counter = 256 bytes/object excluding identity/framing; 10 million objects ≈2.56 GB raw. Membership churn can dominate; compact only with safe causal knowledge.
10. Read replica capacity: 3000 reads/s, each uses connection for 20 ms, average occupied connections 60. Three equal replicas ≈20 each; one outage yields 30 each. Size pool ceilings across app replicas and deploy surge, not simply DB average.
11. Cache failure: 2000 eligible reads/s, hit ratio 90%, normal origin ~200/s, full cold cache ~2000/s (10x) absent coalescing. Use bounded fallback and reject/degrade approved reads. Financial commands get separate budgets.
12. SLO: 10 million eligible requests at 99.9% allows 10000 bad requests. If 1.44% errors, burn 14.4x. At constant traffic one hour consumes 2% of 30-day budget. Financial integrity incidents page independently.

### Operational observability

Use monotonic durations, UTC observations and source epoch. OpenTelemetry spans around SQL command, projection batch and Redis calls; attach bounded labels (operation, region, role, outcome), not customer IDs or session tokens. Sample trace IDs in protected logs, never use as metric labels. Alert on source/checkpoint gap, oldest unprocessed event age, last successful observation, send/redo queue, AG synchronization health, replica role, fence rejects, epoch changes, conflicts, repair failures, tombstone retention and reconciliation. A zero lag sample with stale observation is unknown. Monitor Redis `INFO replication`, `INFO persistence`, `INFO stats`, offsets and link state; protect diagnostic access. Cosmos Monitor metrics include RU consumption, throttling, latency, availability and replication signals appropriate to account. Use independent synthetic probes and durable audit; no sampled telemetry as sole financial evidence.

### Security and compliance

Authenticate replication peers with certificates or supported workload identity. Encrypt transport, protect backups and logs, rotate credentials with staged overlap. Restrict replication and CDC principals to intended data; CDC exposes historical sensitive values. Limit cross-region residency, retention and operator access; establish jurisdictional review rather than assume global replication is permitted. Avoid copying secrets into events, caches, traces or Merkle leaf logs. Tenant-scoped keys and authorization precede any replica lookup. Ensure role changes and revocation checks authoritative for critical operations. Separate operator permissions for failover, destructive repair and financial reconciliation; maker-checker approve data-loss promotion. Verify restore of keys and certificates. SQL AG and Redis replication do not automatically secure transport or authorize queries; configure explicitly.

### Runbooks

| Incident | Immediate containment | Diagnosis and safe recovery | Evidence to reopen |
|---|---|---|---|
| Replica lag spike | route critical reads to authority | inspect send vs redo, network and IO | sustained freshness within policy |
| Source unreachable | freeze financial approvals | distinguish network partition vs failure | verified exclusive authority |
| AG unsynchronized | disable no-loss failover assumption | inspect cluster and sync health | synchronized target and approved mode |
| Forced failover | stop publication and quarantine affected scope | preserve histories; compare accepted manifest | signed reconciliation and new epoch |
| Split brain | fence both unsafe paths if necessary | identify divergent writes and external effects | single authority and resolved obligations |
| Redis primary loss | degrade approved reads | inspect promotion/offset, discard stale cache epoch | rebuild from trusted source |
| CDC retention gap | stop consumer advancement | rebootstrap at consistent snapshot | counts, exact records and new checkpoint |
| Projection gap | stop affected partition | verify source event and tombstones | contiguous checkpoint and reconciliation |
| Conflict storm | stop unsafe automatic resolution | inspect concurrent versions and policy | audited resolved state |
| Repair divergence | isolate affected range | canonical snapshot/merkle comparison | verified convergence and no missing deletes |
| Session token regression | reject wrong epoch | verify history and routing | new valid token and authority |
| Failback | keep old node non-writable | reseed, catch up, fence and switch | verified topology and client recovery |

For every incident record start/detection/containment/recovery timestamps, role/epoch, affected tenants, sample positions, actual loss and unknown outcomes, operator approvals, root cause and corrective action. Preserve protected evidence before destructive changes. Do not paste raw customer data into incident tickets.

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred approach |
|---|---|---|
| Equate replicas with backups | replicated deletion | independent tested PITR |
| Assume synchronous means readable | stale secondary | distinguish harden/redo |
| Assume async never loses writes | missing receipts | explicit RPO and recovery manifest |
| CAP pick any two | inaccurate design | operation-specific partition contract |
| Product-wide CP/AP label | hides configuration | test exact operation and topology |
| Approve from cache | overdraft | authoritative conditional debit |
| Multi-leader shared balance | double spending | fenced owner or escrow |
| LWW for payments | lost obligations | immutable identity and reconciliation |
| PN-counter for available funds | negative balance | invariant-preserving rights |
| Wall clock as global order | skew errors | causal or committed positions |
| Reuse vector actor after reset | lost increments | durable counters or new actor |
| Compare Lamport scalar as causality | false dependencies | vector or explicit causal context |
| Quorum overlap equals consensus | unsafe concurrent histories | complete protocol proof |
| Sloppy quorum assumes home overlap | stale reads | account for substitutes |
| Repair only hot keys | cold divergence | background anti-entropy |
| Drop tombstones early | resurrection | safe deletion horizon |
| Hash noncanonical JSON | spurious divergence | stable encoding |
| Merkle compare live moving snapshots | inconsistent repair | snapshot boundary |
| Ignore epoch in session token | regression on restore | epoch-scoped watermark |
| Session affinity as guarantee | failover regression | explicit minimum version |
| Wait forever for replica | cascading failure | bounded deadline and policy |
| Return stale success for strict read | contract violation | pending or authority |
| Treat WAIT as consensus | acknowledged loss | advisory Redis only |
| Ignore WAIT return count | false durability claim | inspect result |
| Reset primary without persistence | propagate empty state | guarded recovery |
| DNS alone fences writer | split brain | enforce resource ownership |
| Lease without fencing | paused worker writes | resource-side token |
| Restore fence counter backward | stale token valid | independent epoch |
| Automatic forced failover | silent data loss | explicit approval and reconcile |
| Failback by reversing DNS | divergent histories | reseed and controlled cutover |
| Publish before SQL commit | phantom event | transactional outbox |
| Advance checkpoint before effect | lost projection | atomic inbox/effect/checkpoint |
| Skip poison event silently | broken ordering | quarantine and recover |
| Use MAX(position) from identity | gaps/commit reordering | actual ordered stream |
| CDC arbitrary snapshot/LSN | missed or duplicate changes | consistent bootstrap |
| Delete outbox before consumers catch up | unrebuildable model | retention by checkpoint |
| Retry timeout with new GUID | duplicate payment | original durable identity |
| Treat 404 as definitive noncommit | race/history loss | verified authoritative outcome |
| Reconcile total only | balanced wrong entries | exact instruction and legs |
| Benchmark stale reads as strict | misleading comparison | same guarantee baseline |
| Unlimited fallback on outage | origin collapse | bulkhead and load shedding |
| Zero lag without freshness | hidden telemetry outage | monitor observation age |

## 09 — Testing and validation

All rows below are proposed tests; runtime execution is required to establish pass/fail. Use isolated infrastructure, version-pinned dependencies, deterministic seeds and retained evidence. Distinguish safety (must never occur) from liveness (must occur under specified restored conditions). For linearizability claims record invocation/response intervals, operation IDs, input/output and unknown outcomes; use a history checker against a sequential specification for small histories. Do not label a system linearizable merely because final values match. Test partitions, process pause, crash/restart, clock skew and disk loss independently and combined. Capture actual histories and minimize failing sequences. A deterministic model checker can explore bounded histories; it is not proof of arbitrary implementation correctness.

| ID | Scenario | Expected evidence |
|---|---|---|
| T01 | vector equal | Equal |
| T02 | vector dominance | Before/After |
| T03 | concurrent vectors | Concurrent |
| T04 | merge associative | same output |
| T05 | merge commutative | same output |
| T06 | merge idempotent | no duplicate increment |
| T07 | actor reset | detected/rejected by production protocol |
| T08 | invalid vector length | reject |
| T09 | quorum home overlap | >= modeled minimum |
| T10 | sloppy quorum substitutes | disjoint counterexample |
| T11 | hinted handoff duplicate | unchanged effect |
| T12 | tombstone retention | no resurrection |
| T13 | early tombstone purge | demonstrable unsafe model |
| T14 | Merkle changed leaf | locate exact leaf |
| T15 | canonical encodings | equal roots for equal state |
| T16 | two competing debits | one commit, no overdraft |
| T17 | identical request concurrent | same receipt |
| T18 | changed payload same ID | conflict |
| T19 | failure after debit | full rollback |
| T20 | failure after commit | receipt exists |
| T21 | lost transport response | safe identity resolution |
| T22 | missing destination | no debit |
| T23 | tenant isolation | no foreign effect |
| T24 | projection paused | watermark pending |
| T25 | projection resumes | expected balances |
| T26 | projector failure after debit | all projection changes rollback |
| T27 | concurrent projectors | exactly one effect per position |
| T28 | old epoch | reject |
| T29 | higher minimum position | pending, not stale success |
| T30 | rebuild | exact source-at-checkpoint equality |
| T31 | missing event | alert, no advancement |
| T32 | stale Redis value | not financial authority |
| T33 | WAIT disconnected follower | acknowledgement shortfall |
| T34 | WAITAOF timeout | inspect counts, no rollback assumption |
| T35 | manual lossy Redis promotion | observed missing version |
| T36 | Redis outage | writes independent, bounded reads |
| T37 | stale worker | fence rejection |
| T38 | duplicate completion | no additional effect |
| T39 | AG sync versus redo | distinguish durability/visibility |
| T40 | planned synchronized failover | no missing confirmed lab receipts |
| T41 | async forced failover | actual loss measured, freeze and reconcile |
| T42 | failback | no dual authority |
| T43 | CDC gap | rebuild, no silent skip |
| T44 | Cosmos session token | required session read semantics |
| T45 | weaker account override | cannot demand stronger guarantee |
| T46 | independent manifest missing receipt | alert |
| T47 | balanced incorrect legs | exact reconciliation detects |
| T48 | outbox missing | alert |
| T49 | authorization bypass | denied by actual principals |
| T50 | high cardinality telemetry | bounded dimensions |
| T51 | overload and replica outage | bounded queues and safe rejection |
| T52 | benchmark comparison | same durability/freshness and workload |
| T53 | region recovery | actual safe RTO/RPO documented |
| T54 | external rail unknown | no duplicate submission or premature release |

CI gates: build and static analysis; deterministic unit tests; real SQL/Redis integration using Testcontainers or dedicated disposable infrastructure; multi-session tests with controlled synchronization; security and architecture tests; cloud/AG environment-specific tests; migration and restore drills; performance baseline comparison; release approval and canary reconciliation. Pin versions, capture first failures, do not mask flaky tests. Require evidence from actual provider rather than in-memory stand-in for transaction and replication semantics.

## 10 — Production readiness checklist

- [ ] Business invariants documented per command.
- [ ] Consistency and freshness contracts documented per query.
- [ ] Acknowledgement point defined and tested.
- [ ] Failure domains and shared dependencies mapped.
- [ ] RPO/RTO approved per disaster scenario.
- [ ] Single authoritative writer or proven disjoint rights.
- [ ] Fencing enforced at every protected mutation.
- [ ] Independent recovery epoch process.
- [ ] Split-brain prevention and detection tested.
- [ ] Failover target eligibility verified.
- [ ] Forced failover approval and financial containment.
- [ ] Failback and reseeding runbook exercised.
- [ ] Independent backups and PITR tested.
- [ ] SQL AG edition/platform requirements reviewed.
- [ ] Listener, certificate and routing validated.
- [ ] Required synchronized replicas policy approved.
- [ ] Remote harden and redo separately monitored.
- [ ] Read-replica freshness measured and enforced.
- [ ] Session tokens scoped and epoch-aware.
- [ ] Wrong epoch and impossible watermark handled.
- [ ] Bounded wait/fallback and admission control.
- [ ] Durable idempotency identity and payload matching.
- [ ] Ambiguous outcome contract and verification endpoint.
- [ ] Independent accepted-instruction manifest retained.
- [ ] Outbox atomic with financial effects.
- [ ] Inbox/checkpoint atomic with consumer effect.
- [ ] Event sequence and gap detection verified.
- [ ] CDC snapshot/LSN bootstrap documented.
- [ ] Event/tombstone retention and repair tested.
- [ ] Conflict policy approved for each data type.
- [ ] CRDT merge properties and actor lifecycle tested.
- [ ] Quorum membership and failure assumptions explicit.
- [ ] Redis treated as derived/advisory only.
- [ ] Redis acknowledgement return values interpreted correctly.
- [ ] Cosmos account topology and consistency verified.
- [ ] Tenant isolation and resource authorization enforced.
- [ ] Replication transport and credentials secured.
- [ ] Residency, deletion and retention reviewed.
- [ ] Observability freshness and telemetry loss alarms.
- [ ] Financial reconciliation checks exact amounts and accounts.
- [ ] Chaos stop conditions and recovery evidence.
- [ ] Benchmark baseline uses same guarantees.
- [ ] Connection and replication bandwidth budgets approved.
- [ ] Production release requires runtime evidence and owner signoff.

## 11 — Architecture Decision Record (ADR-DS-003)

**Title:** Select replication and consistency by business invariant; retain exclusive authoritative financial ownership.

**Status:** Proposed. Owners: payment/ledger engineering, database platform, security, risk and SRE. Review after first regional recovery drill and whenever topology, durability policy or business invariants change.

**Context:** Multi-region workloads require low-latency reads and recoverable payment processing. Network partitions, asynchronous replication and replica lag can expose stale state, duplicate obligations or lost acknowledged receipts. Phase 02 uses local ACID, outbox and inbox; Guide 01 establishes distributed failure models and Guide 02 communication contracts.

**Decision:** Single authoritative SQL write owner per financial consistency boundary; local synchronous AG where justified by measured availability and latency, async regional DR only with explicit RPO and approved forced-failover procedure. Never infer synchronous read freshness from remote hardening. Derived reads use explicit version/epoch or freshness contracts, pending/authority fallback and bounded admission. Redis derived/advisory only. Cosmos session consistency for suitable derived documents after topology review; strong reads do not substitute for cross-partition transaction semantics. Logical replication uses ordered durable events, atomic inbox/effect/checkpoint, repair and retention. Multi-leader or CRDT permitted only for approved mergeable domains or proven escrow rights. Failover fences old authority, compares independent accepted instructions, reconciles and issues new epoch when history may diverge. External settlement uses stable identities, durable Saga and reconciliation.

**Alternatives:** (1) Active-active unrestricted financial writes: rejected due to double-spend risk. (2) Synchronous cross-region writes for every operation: possible where latency/availability trade-off justified, not default. (3) Redis as authoritative ledger: rejected for this architecture. (4) All reads from primary: simplest correctness contract but may limit scalability; retain for critical operations. (5) Last-write-wins across all entities: rejected for loss of business intent. (6) No regional DR: unacceptable where business continuity requires regional recovery.

**Consequences:** Additional routing, watermark, monitoring and recovery complexity. Some operations intentionally unavailable during partition. Stream serialization can constrain throughput. Independent reconciliation and approved data-loss handling add operational cost. Derived queries scale without relaxing authoritative rules. No claim of zero loss in every failure scenario.

**Verification:** All applicable checklist items; measured replication and failover behavior, real-provider tests, exact financial reconciliation, independent manifest, security review, load tests with identical durability contract. No release on unexplained mismatch. Revisit if required RPO cannot be met, WAN latency breaches approved SLO, single-owner contention persists after optimization, or business proves independently spendable rights.

**Reusable ADR template:** title/id; status/date/owners; business invariant; alternatives; failure model and topology; operation guarantees; acknowledgement point; RPO/RTO; security/data residency; decision/rationale; consequences; test evidence; rollback and recovery; review trigger.

## 12 — Official technical references

References R1–R3, R5–R13 were located through current official documentation search; remaining links are further reading and have not been individually verified in this environment. Use version selectors for SQL Server 2022 and .NET 10. Foundational papers describe algorithms and models, not vendor production guarantees.

- R1 [Microsoft: Always On availability groups overview](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server)
- R2 [Microsoft: AG availability modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups)
- R3 [Microsoft: Failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups)
- R4 [Microsoft: HADR database replica states DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-hadr-database-replica-states-transact-sql)
- R5 [Microsoft: Forced manual failover](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/perform-a-forced-manual-failover-of-an-availability-group-sql-server)
- R6 [Redis: replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
- R7 [Redis: WAIT](https://redis.io/docs/latest/commands/wait/)
- R8 [Redis: WAITAOF](https://redis.io/docs/latest/commands/waitaof/)
- R9 [Redis: durability and acknowledgement](https://redis.io/docs/latest/operate/rs/clusters/optimize/wait/)
- R10 [Microsoft: Cosmos DB consistency levels](https://learn.microsoft.com/en-us/azure/cosmos-db/consistency-levels)
- R11 [Microsoft: Manage consistency](https://learn.microsoft.com/en-us/azure/cosmos-db/how-to-manage-consistency)
- R12 [Microsoft: Cosmos DB reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-cosmos-db-nosql)
- R13 [Microsoft: Global distribution](https://learn.microsoft.com/en-us/azure/cosmos-db/global-distribution)
- R14 [Microsoft: Distributed AG configuration](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/configure-distributed-availability-groups)
- R15 [Microsoft: CREATE AVAILABILITY GROUP](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-availability-group-transact-sql)
- R16 [Microsoft: Read-only routing](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/configure-read-only-routing-for-an-availability-group-sql-server)
- R17 [Microsoft: SQL transaction log](https://learn.microsoft.com/en-us/sql/relational-databases/logs/the-transaction-log-sql-server)
- R18 [Microsoft: CDC overview](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server)
- R19 [Microsoft: SQL Server replication](https://learn.microsoft.com/en-us/sql/relational-databases/replication/sql-server-replication)
- R20 [Microsoft: Cosmos DB transactional batch](https://learn.microsoft.com/en-us/azure/cosmos-db/nosql/transactional-batch)
- R21 [Microsoft: Cosmos DB conflict resolution](https://learn.microsoft.com/en-us/azure/cosmos-db/conflict-resolution-policies)
- R22 [Microsoft: SQL connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling)
- R23 [Microsoft: ASP.NET Core Minimal APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis)
- R24 [Microsoft: .NET distributed tracing](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing)
- R25 [Microsoft: CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)
- R26 [Microsoft: Compensating transaction](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
- R27 [Microsoft: Geode pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/geodes)
- R28 [Microsoft: Leader election](https://learn.microsoft.com/en-us/azure/architecture/patterns/leader-election)
- R29 [Redis: Sentinel](https://redis.io/docs/latest/operate/oss_and_stack/management/sentinel/)
- R30 [Redis: Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
- R31 [Redis: persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/)
- R32 [MySQL: replication formats](https://dev.mysql.com/doc/refman/8.4/en/replication-formats.html)
- R33 [MySQL: semisynchronous replication](https://dev.mysql.com/doc/refman/8.4/en/replication-semisync.html)
- R34 [PostgreSQL: logical replication](https://www.postgresql.org/docs/current/logical-replication.html)
- R35 [PostgreSQL: warm standby and streaming replication](https://www.postgresql.org/docs/current/warm-standby.html)
- R36 [Amazon Dynamo paper, ACM](https://doi.org/10.1145/1294261.1294281)
- R37 [Herlihy and Wing: Linearizability](https://doi.org/10.1145/78969.78972)
- R38 [Lamport: Time, clocks and ordering](https://lamport.azurewebsites.net/pubs/time-clocks.pdf)
- R39 [Gilbert and Lynch: CAP](https://doi.org/10.1145/564585.564601)
- R40 [Abadi: PACELC](https://doi.org/10.1109/MC.2012.33)
- R41 [Shapiro et al.: CRDT study](https://inria.hal.science/inria-00555588)
- R42 [Raft paper](https://raft.github.io/raft.pdf)
- R43 [Testcontainers for .NET](https://dotnet.testcontainers.org/)
- R44 [k6 documentation](https://grafana.com/docs/k6/latest/)
- R45 [BenchmarkDotNet](https://benchmarkdotnet.org/)
- R46 [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)

### Validation status

Document structure and relative links are checked programmatically. The environment does not provide the .NET SDK, Docker or sqlcmd, so no C# compilation, SQL execution, Redis or Cosmos integration, actual Availability Group failover, Mermaid rendering, chaos run or benchmark has been performed. The core lab models logical replication inside one SQL database, not an independently replicated financial database. The quorum, Merkle and CRDT exercises are educational simulations. Actual cluster provisioning, authentication, production fencing epochs, separate-store broker/consumer, automated failover, full accounting and external settlement are extensions. All stated lab results are expected outcomes and all numeric performance examples are illustrative. Record real evidence before relying on any implementation.
