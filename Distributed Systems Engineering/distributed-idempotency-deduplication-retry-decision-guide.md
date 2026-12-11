# Distributed Idempotency, Deduplication & Retry Decision Guide

> Phase 03 · Guide 12 · ADR-DS-012 (proposed)
> C# 14 / .NET 10 / ASP.NET Core 10 / EF Core 10 / SQL Server 2022 compatibility 160 / Redis. Synthetic SGD minor units. No knowledge assessment.

Companion guides: [distributed caching state management](distributed-caching-state-management-decision-guide.md); [distributed communication network protocols](distributed-communication-network-protocols-decision-guide.md); [distributed consensus coordination](distributed-consensus-coordination-decision-guide.md); [distributed data partitioning sharding](distributed-data-partitioning-sharding-decision-guide.md); [distributed data replication consistency](distributed-data-replication-consistency-decision-guide.md); [distributed messaging event driven architecture](distributed-messaging-event-driven-architecture-decision-guide.md); [distributed rate limiting backpressure flow control](distributed-rate-limiting-backpressure-flow-control-decision-guide.md); [distributed resilience fault tolerance](distributed-resilience-fault-tolerance-decision-guide.md); [distributed service discovery load balancing api gateway](distributed-service-discovery-load-balancing-api-gateway-decision-guide.md); [distributed systems fundamentals](distributed-systems-fundamentals-decision-guide.md); [distributed transactions saga patterns](distributed-transactions-saga-patterns-decision-guide.md)

**Evidence and scope:** SQL transfer foundation adapted from Guide 11; new identity, retry and deduplication examples below. Source blocks are assembly instructions, not a deployable repository. No compilation, database execution, benchmark or chaos results are claimed. Fixed tenant 1, unauthenticated loopback only. Production authorization, multi-region infrastructure and real payment rails are extensions. All numerical examples are models.

## 01 — Core principles and mental models

### 1.1 Idempotence is an effect contract

For a state transition f, idempotence means f(f(s)) = f(s). Setting a flag true is idempotent; adding 12500 to a balance is not. A wrapper keyed by a stable operation identity can make an increment execute at most once within a durable transaction. The property applies to the intended effect, not necessarily identical response bytes, logging or timing. Repeated DELETE can return 204 then 404 while maintaining the same intended resource state. Concurrency complicates the equation: another actor can change state between attempts; replaying an old PUT may overwrite a newer value unless conditional headers or version checks are used.

| Concept | Definition | Failure example |
|---|---|---|
| Safety | No forbidden effect | Never debit a payment twice |
| Liveness | Progress given recovery assumptions | Pending obligations resolve or enter review |
| Idempotency | Same logical instruction has same intended effect | Duplicate POST returns original receipt |
| Deduplication | Identify repeated delivery | Broker filters duplicate message IDs |
| Replay protection | Reject unauthorized or out-of-policy reuse | Expired signed request rejected |
| Atomicity | All local effects commit together | Receipt and postings commit together |
| Exactly-once effect | One committed effect within stated scope | Inbox and projection share a transaction |

Distinguish operation identity, transport message identity, correlation identity, trace identity, attempt identity, external provider reference and business natural key. A trace may change on retry; operation identity must not. Two purchases with identical amounts and recipients may be legitimate separate instructions. Hashing content alone is not a business identity. Conversely, a fresh UUID on each retry defeats deduplication. An idempotency key is not authentication, authorization or a secret bearer credential.

```mermaid
flowchart LR
 A[Business instruction] --> B[Stable operation ID]
 B --> C[Attempt 1]
 B --> D[Attempt 2]
 C --> E[Authoritative transaction]
 D --> E
 E --> F[One durable receipt and effect]
 F --> G[Independent reconciliation]
```

### 1.2 Failure is not a Boolean

Before dispatch the caller may know no attempt was submitted. After dispatch, an exception, disconnect or deadline can mean no effect, a pending effect or committed effect. A response can disappear after commit. A retry that receives a quota rejection says nothing about an earlier attempt. Maintain an explicit unknown outcome; absence of a receipt at one moment is not evidence a concurrent transaction cannot commit later. Separate transport success, durable acceptance, ledger posting, provider finality and reconciliation.

### 1.3 HTTP semantics

| Method | Safe by specification | Idempotent by specification | Design implication |
|---|---|---|---|
| GET / HEAD | Yes | Yes | Read-only intent; incidental logs permitted |
| OPTIONS / TRACE | Yes | Yes | TRACE often disabled for policy |
| PUT | No | Yes | Replace at known URI; protect concurrent edits |
| DELETE | No | Yes | Repeated absence is same intended effect |
| POST | No | No | Explicit operation contract required |
| PATCH | No | Not generally | Set-value patch may be idempotent; increment is not |
| CONNECT | No | No | Tunnel establishment, not payment replay |

RFC 9110 permits automatic retry of non-idempotent requests only with knowledge of safe semantics or nonapplication. Application-defined POST idempotency does not change generic HTTP method semantics. Conditional If-Match protects against lost updates, not lost acknowledgements: a replay may fail precondition after first success, so preserve a receipt. Safe means intended read-only, not free of incidental effects or resource cost.

## 02 — Architecture and internal mechanisms

### 2.1 Identity contract and canonical payload

Use a composite scope such as (tenant, authenticated actor, operation kind, key), or a tenant-scoped business payment ID plus separately enforced actor authorization. A UUIDv4/v7 is a convenient identifier, not proof of uniqueness; enforce a unique constraint. Server-issued identity must reach the client before dispatch or be discoverable via a separate client reference. Avoid keys from mutable display labels, timestamps alone or process-local hash codes. Bind operation type, schema version, currency, source, destination, amount in integer minor units, and every behavior-changing option. Do not include volatile trace IDs, access tokens, request time or retry count. Reject mismatched reuse even when the first request is pending. Authentication and authorization run before receipt disclosure; protect against cross-tenant probing and unauthorized key occupation.

Canonicalization is an application protocol: parse strictly, reject duplicate JSON properties, unknown fields where appropriate, ambiguous numbers and invalid Unicode; normalize only fields whose business semantics permit it. JSON field order and insignificant whitespace must not alter identity. RFC 8785 is one possible JSON canonicalization standard, but its number rules need evaluation for financial decimals. Prefer typed fixed-width binary fields with explicit version and endianness for simple transfers. SHA-256 is a compact fingerprint, not authorization; for low-entropy sensitive content use a keyed HMAC with versioned key management or store encrypted normalized fields. Compare exact normalized fields when feasible. Never silently reinterpret an old key under a new canonicalization version. Store response schema version and immutable receipt fields; do not recreate a historical receipt from today's balance.

```mermaid
flowchart TD
 A[Authenticated request] --> B[Strict validation and normalization]
 B --> C[Scoped identity lookup]
 C --> D{Existing identity?}
 D -->|No| E[Atomic claim or transaction]
 D -->|Yes| F{Same semantic payload?}
 F -->|No| G[409 conflict]
 F -->|Yes| H[Return stored state or receipt]
 E --> I[Commit effect and receipt]
```

### 2.2 State machine and ownership

For short local commands, serialize equal keys with a transaction-owned lock or unique constraint, commit receipt together with effect, and let rollback remove the claim. Do not persist a separate Pending record unless recovery logic can finish it. For long workflows persist Pending and payload before external dispatch. The durable record includes operation ID, payload version, state, revision, owner, lease expiry, fence, attempt count, next due time, provider reference, error classification, and final receipt. A worker claims with compare-and-set and increasing fence; the resource validates fence atomically with effect. Lease expiry cannot stop a paused worker. Use SQL authority time for lease decisions, not client clocks. A process-local Task or distributed lock is not a durable state machine.

```mermaid
stateDiagram-v2
 [*] --> Pending: durable acceptance
 Pending --> InProgress: claim and fence
 InProgress --> Succeeded: commit verified
 InProgress --> Unknown: ambiguous dispatch
 InProgress --> Rejected: definitive terminal result
 InProgress --> Pending: known safe retry
 Unknown --> Succeeded: evidence verified
 Unknown --> Rejected: definitive negative evidence
 Unknown --> Review: budget exhausted
 Review --> Succeeded: governed resolution
 Review --> Rejected: governed resolution
```

Terminal states are immutable business decisions; correction is a new linked operation. A terminal rejection may be sticky (same response on replay) or reevaluable (same key can succeed after changed conditions). Choose explicitly: the core transfer lab uses success-only receipts and reevaluates insufficient funds. For an accepted long-running instruction, terminal rejection is persisted. Invalid input before acceptance need not consume an identity but must not allow mutation of an existing accepted instruction. Return 202 plus status URI for accepted pending operations, 409 for mismatched payload, 429 for known quota rejection, 503 for unavailable or uncertain outcome with machine-readable distinction. Do not use a generic 409 for pending and mismatch without distinct problem types. Prefer no-store on sensitive receipt responses.

### 2.3 Atomic claims and concurrent duplicates

A SELECT followed by INSERT outside a transaction is a race. Use unique indexes as the final invariant, serializable key-range locks or transaction-scoped application locks to coordinate, and deterministic lock ordering for multiple resources. A duplicate-key exception does not mean the payload matched: rollback, query the existing record and compare. EF Core optimistic concurrency with rowversion detects conflicting updates; it does not detect duplicate new business operations without a unique key. Conditional UPDATE WHERE State=... AND Version=... is atomic compare-and-set. Inspect affected rows; zero is a failed claim, not success. Avoid holding SQL locks across remote calls. A single-flight in memory reduces contention but process loss removes it. At fleet scale, duplicate bursts can saturate the key lock; bound wait time and independent receipt lane.

### 2.4 Messaging and exactly-once boundaries

```mermaid
sequenceDiagram
 participant S as Source SQL
 participant R as Relay
 participant B as Broker
 participant C as Consumer SQL
 S->>S: Commit effect and outbox
 R->>B: Publish stable EventId
 Note over R,B: Confirmation lost
 R->>B: Publish same EventId
 B->>C: Deliver
 C->>C: Atomic inbox and effect
 Note over B,C: ACK lost
 B->>C: Redeliver
 C->>C: Verify same payload, no second effect
 C-->>B: ACK after commit
```

Outbox handles the dual-write gap between SQL commit and publish. Relay claim, publication and marking are separate; crash after publication before marking duplicates delivery. Fencing protects marking, not publication already in flight. Consumer inbox key is (consumer identity, producer identity, event ID) with exact semantic payload or stable digest. A new projection generation has a distinct consumer scope; replay must not re-trigger external side effects. Broker duplicate detection suppresses sends within a finite window; consumers still need durable inbox. Kafka transactional processing coordinates Kafka offsets and Kafka output within its scope; it does not enlist arbitrary SQL or HTTP. Event ordering and deduplication are separate: distinct event IDs can be out of order; duplicate semantic business effects may use different event IDs, so unique natural business keys are also necessary. For delta events require contiguous sequence or gap recovery. For full snapshots apply only higher versions with conflict checks for equal versions. Acknowledge after durable commit; lock expiry, rebalance or ACK loss must be safe.

### 2.5 Retention, garbage collection and replay

Set retention from maximum client retry horizon, broker retention and redrive horizon, external provider idempotency window, DR rollback exposure, offline clients and legal audit policy. If a key can be replayed after deletion, deletion reopens the effect. Permanent financial business IDs or durable tombstones must survive receipt body cleanup. Keep tombstones with scope, canonical digest/version and terminal status; distinguish expired receipt body from never seen. A 410 may indicate result no longer retrievable, not permission to execute again. Archive and reconcile before deletion, batch by indexed expiry, hold legal exceptions, and ensure concurrent writers cannot race cleanup. Do not delete Pending, Unknown, Review or unconfirmed obligations. Backups and regional restore must include deduplication evidence; restoring an old snapshot can resurrect already executed work. A short-lived Redis key is not a safe tombstone. For replay protection use signed request timestamp/nonce, clock skew allowance and durable nonce checks where required; allow authenticated recovery of legitimate old business identity via separate status API. Encryption, authorization and privacy retention are separate requirements.

### 2.6 Retry classification and timing

| Observation | Classification | Action |
|---|---|---|
| Client validation failure | Definitive before dispatch | Correct input; new key only for new intent |
| SQL deadlock victim 1205 | Transaction rolled back | Same key, bounded retry |
| SQL timeout / socket reset | Unknown | Lookup or same-key recovery |
| HTTP 400 / 403 | Usually terminal for that attempt | Do not retry unchanged blindly |
| HTTP 409 payload mismatch | Terminal conflict | Investigate identity reuse |
| HTTP 409 optimistic conflict | Reevaluate | New valid business decision if needed |
| HTTP 429 | Quota denial for attempt | Respect Retry-After, preserve identity |
| HTTP 503 / 504 | Potentially transient or unknown | Inspect contract and verify outcome |
| Provider pending | Accepted but nonterminal | Poll original reference with bounded cadence |
| Provider not found | Contract-dependent | Not proof of rejection without finality rule |
| Cancellation | Local interest ended | Durable accepted work must remain recoverable |

For retry index i starting at zero, bound b_i=min(cap, base*2^i). Full jitter samples U(0,b_i); equal jitter samples b_i/2+U(0,b_i/2); decorrelated jitter samples U(base, max(base,3*previousDelay)) then caps. A cap causes probability mass at the cap for the latter formulation; document chosen variant. Jitter dephases clients but does not cap aggregate retries. Respect Retry-After as a minimum wait when present and valid; parse delta seconds or HTTP-date, account for skew, and abandon retry if deadline insufficient. Do not clamp provider-required wait downward merely to fit a deadline. Use monotonic elapsed time for local deadlines, UTC for interoperable absolute deadline or durable due time; untrusted clients cannot extend server caps. Pass cancellation to downstream but never infer remote rollback. Use finite attempts, per-attempt timeout, total deadline and shared retry budget. One layer owns retries; disable SDK/gateway nested retries unless included in the budget. A budget token is additional attempt capacity, not an idempotency key.

```mermaid
flowchart TD
 A[Failure observed] --> B{Outcome definitive?}
 B -->|No| C[Verify original receipt or provider reference]
 B -->|Yes| D{Transient and replay safe?}
 C --> E{Recovery contract allows same identity?}
 E -->|No| F[Durable review]
 E -->|Yes| G{Budget and deadline sufficient?}
 D -->|No| F
 D -->|Yes| G
 G -->|No| F
 G -->|Yes| H[Wait with jitter and Retry-After]
 H --> I[Retry unchanged instruction]
```

### 2.7 External settlement, fencing and multi-region replay

Persist provider reference before any external call, reuse it across crashes, and bind payload. Provider contract must specify scope, key expiry, concurrent handling, status finality, and whether original response is retrievable. If provider cannot deduplicate and a request may have executed, do not retry automatically; query status, reconcile bank statements, or escalate. A provider timeout does not justify releasing reserved funds. A confirmed external effect may require forward recovery rather than compensation. A refund is a distinct authorized operation with its own durable identity and link to original payment. Separate hold, capture, release, reversal and settlement. See Guide 05 for the full Saga model.

```mermaid
flowchart LR
 A[Region A writer epoch 41] --> B[Authoritative receipts]
 C[Region B standby] --> D[Verified recovery]
 B --> D
 D --> E[Fence old owner externally]
 E --> F[Promote epoch 42]
 F --> G[Replay original IDs and reconcile]
```

Epoch checks must be enforced by the resource accepting writes. An epoch stored in two isolated writable databases is not exclusive authority. Before promotion establish external fencing, verified history, non-regressing epoch allocation and reconciliation of accepted instructions missing from restored history. Keep independent manifests and provider references; do not replay from missing receipt alone after lossy failover. Multi-region active-active is acceptable only for disjoint ownership or proven invariant-preserving coordination. Redis asynchronous replication can lose suppression keys; never treat its lock or cache as payment authority.

## 03 — Capability comparison matrices

| Mechanism | Scope | Durability | Correctness boundary | Use |
|---|---|---|---|---|
| Process single-flight | Process/key | None | Concurrent calls only | Reduce duplicate reads |
| Redis SET NX PX | Redis primary/key | Configuration-dependent | Advisory lease | Reduce polling |
| Broker duplicate window | Broker namespace/entity | Broker-defined | Send suppression | Reduce repeated publication |
| SQL unique constraint | Database/key | Transactional | Identity uniqueness | Permanent business keys |
| SQL receipt + effect | Local transaction | Database durability | Local business effect | Financial transfer |
| Inbox + consumer effect | Consumer database | Transactional | Local consumer effect | Redelivery |
| Provider idempotency | Provider-defined | Contract-dependent | External effect | Settlement |
| Saga + reconciliation | Workflow | Durable state | End-to-end recovery | Cross-service payments |

| Retry strategy | Strength | Risk | Selection |
|---|---|---|---|
| Immediate | Minimal delay | Storms | Rare known local conflict, tightly bounded |
| Fixed delay | Predictable | Synchronization | Scheduled maintenance with jitter |
| Exponential | Reduces repeated load | Long recovery | Transient service faults |
| Full jitter | Broad spread | Some very short delays | General retries with cap |
| Equal jitter | Minimum half bound | Less spread | Avoid very short delays |
| Decorrelated | Varies with previous wait | Less predictable | Measured long-running recovery |
| No retry | Protects side effects | Lower availability | Unknown non-idempotent external operation |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Operation] --> B{Local ACID boundary?}
 B -->|Yes| C[Unique identity plus receipt and effect]
 B -->|No| D{External idempotency contract?}
 D -->|Yes| E[Durable workflow and stable provider reference]
 D -->|No| F[Verify outcome or governed review]
 C --> G{Messaging required?}
 E --> G
 G -->|Yes| H[Outbox and inbox]
 G -->|No| I[Authoritative status]
 H --> I
```

Choose identity before retry policy. Document the effect, authority, uniqueness scope, canonicalization version, exact response contract, retention horizon, duplicate concurrency behavior, unknown outcome recovery, operational limits and evidence. Require explicit approval for irreversible financial steps. For a new system first use local transaction if possible; do not introduce a distributed lock merely to solve a database-local invariant. For an existing system with no durable receipt, disable automatic non-idempotent retries until the contract is repaired. Treat Redis and broker features as optimization, never replacement for the authoritative identity. Separate acceptance from completion for long operations. Use bounded status polling rather than replaying expensive commands to discover results.

## 05 — Practical implementation examples and laboratories

### Lab A — Environment, identity and retry kernels

On macOS use terminal-only .NET CLI; run SQL Server on a supported remote or x64 lab host (do not assume native ARM SQL Server support). Configure Redis on an isolated test environment. Use valid SQL TLS certificates; do not expose loopback examples to external traffic. Pin resolved package versions and images in the lab record; package patch compatibility not verified here.

```bash
mkdir IdempotencyLab && cd IdempotencyLab
dotnet new sln -n IdempotencyLab
dotnet new classlib -n Policies -f net10.0
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln add Policies Bank.Api Bank.Tests
dotnet add Bank.Api reference Policies
dotnet add Bank.Tests reference Policies
dotnet add Bank.Api package Microsoft.Data.SqlClient
dotnet add Bank.Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Bank.Api package StackExchange.Redis
dotnet add Bank.Api package Microsoft.Extensions.Http.Resilience
dotnet add Bank.Api package Microsoft.Extensions.Resilience
```

For the fixed SGD v1 contract, use a domain-separated binary encoding. Request key and tenant scope are separate from fingerprint; exact SQL columns are authoritative in Lab B. The typed parser must reject ambiguous JSON before calling this function. For other currencies include currency in canonical schema. No raw PII in logs.

```csharp
using System.Buffers.Binary;
using System.Security.Cryptography;
namespace Policies;
public static class Fingerprint
{
    public static string Transfer(int source,int destination,long minor)
    {
        if(source<=0 || destination<=0 || source==destination || minor<=0)
            throw new ArgumentException("Invalid transfer");
        Span<byte> bytes=stackalloc byte[24];
        "SGD-TR01"u8.CopyTo(bytes);
        BinaryPrimitives.WriteInt32BigEndian(bytes[8..12],source);
        BinaryPrimitives.WriteInt32BigEndian(bytes[12..16],destination);
        BinaryPrimitives.WriteInt64BigEndian(bytes[16..24],minor);
        return Convert.ToHexString(SHA256.HashData(bytes));
    }
}
public static class RetryMath
{
    public static TimeSpan Delay(int attempt, double baseMs, double capMs,
        double previousMs, double uniform, string mode)
    {
        if(attempt<0 || !double.IsFinite(baseMs) || !double.IsFinite(capMs) ||
           baseMs<=0 || capMs<baseMs || capMs>60000 ||
           !double.IsFinite(previousMs) || previousMs<0 || previousMs>capMs ||
           !double.IsFinite(uniform) || uniform<0 || uniform>=1)
            throw new ArgumentOutOfRangeException();
        double bound=Math.Min(capMs,baseMs*Math.Pow(2,Math.Min(attempt,60)));
        double value=mode switch {
            "full"=>uniform*bound,
            "equal"=>bound*(0.5+0.5*uniform),
            "decorrelated"=>Math.Min(capMs,baseMs+uniform*(Math.Max(baseMs,3*previousMs)-baseMs)),
            _=>throw new ArgumentException("Unknown jitter")};
        return TimeSpan.FromMilliseconds(value);
    }
}
public sealed class RetryBudget(TimeProvider clock,double capacity,double refillPerSecond)
{
    private readonly object gate=new();
    private double tokens=capacity>0 && double.IsFinite(capacity) && refillPerSecond>=0 && double.IsFinite(refillPerSecond)
        ?capacity:throw new ArgumentException("Invalid budget");
    private long last=clock.GetTimestamp();
    public bool TryTake()
    {
        lock(gate){long now=clock.GetTimestamp();
            tokens=Math.Min(capacity,tokens+Math.Max(0,clock.GetElapsedTime(last,now).TotalSeconds)*refillPerSecond);
            last=now;if(tokens<1)return false;tokens-=1;return true;}
    }
}
```

Expected: same normalized fields produce identical hash; changed amount changes hash. With base 100ms, cap 2s, attempt 2 and u=.25, full jitter 100ms, equal jitter 250ms. Use injected time and random values for deterministic tests. RetryBudget is per process, not global; fleet cap must account for replicas and deployment surge. Retry costs can be weighted in production. A first attempt does not consume a retry token; admission is separate.

### Lab B — SQL-authoritative idempotent financial transfer

Run the following on a disposable SQL Server. The same tenant-scoped request ID is serialized and exact payload compared; epoch is trusted server config. The operation kind and currency are fixed by the procedure. Rejections are reevaluated (success-only receipts). Never reuse a key for a new instruction. Remove injection flag and direct DML from production roles; enforce authenticated actor ownership in SQL. A transaction-scoped application lock is not cross-database fencing.

```sql
CREATE DATABASE IdempotencyDecisionLab;
GO
ALTER DATABASE IdempotencyDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE IdempotencyDecisionLab SET QUERY_STORE = ON;
GO
USE IdempotencyDecisionLab;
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
INSERT dbo.Account(TenantId,AccountId,OpeningMinor,BalanceMinor)
VALUES(1,1,100000,100000),(1,2,50000,50000),(2,1,100000,100000),(2,2,50000,50000);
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

The account locks use a stable order; debit is conditional. The receipt, signed postings and outbox commit with balances. If lock acquisition times out, do not declare the original operation failed. If SQL throws 51006 the lab transaction rolls back. For a lost acknowledgement invoke the procedure successfully and discard its result; then retry the same identity. This is logical loss simulation, not a real network cut.

### Lab C — Two API nodes, EF Core receipt lookup and strict request contract

Use a UUID in the Idempotency-Key header and fixed SGD integer minor units. Read endpoint independently protected by concurrency limits. The example uses System.Text.Json document parsing to reject duplicate and unknown fields, rather than relying on permissive default binding. Authorize before lookup in production; fixed tenant 1 is deliberate. Limit request bytes at server and gateway. Return immutable receipt fields and replay indicator; the response status may differ from first attempt. A missing receipt is observational only.

```csharp
using System.Data;
using System.Text.Json;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
var b=WebApplication.CreateBuilder(args);
var cs=b.Configuration.GetConnectionString("Bank") ?? throw new Exception("Bank missing");
long epoch=b.Configuration.GetValue<long>("WriteEpoch",1);
b.WebHost.ConfigureKestrel(o=>o.Limits.MaxRequestBodySize=4096);
b.Services.AddDbContextFactory<BankDb>(o=>o.UseSqlServer(cs,x=>x.CommandTimeout(2)));
b.Services.AddRateLimiter(o=>{
    o.RejectionStatusCode=503;
    o.AddConcurrencyLimiter("write",x=>{x.PermitLimit=8;x.QueueLimit=0;});
    o.AddConcurrencyLimiter("read",x=>{x.PermitLimit=4;x.QueueLimit=0;});
});
var app=b.Build();
app.Use(async (ctx,next)=>{ctx.Response.Headers.CacheControl="no-store";await next();});
app.UseRateLimiter();
app.MapPost("/payments",async (HttpContext h)=>{
    var keys=h.Request.Headers["Idempotency-Key"];
    if(keys.Count!=1 || !Guid.TryParseExact(keys[0],"D",out var id) || id==Guid.Empty)
        return Results.BadRequest(new {error="Valid Idempotency-Key required"});
    using var deadline=CancellationTokenSource.CreateLinkedTokenSource(h.RequestAborted);
    deadline.CancelAfter(TimeSpan.FromSeconds(3));
    int source,destination;long amount;
    try {
        using var doc=await JsonDocument.ParseAsync(h.Request.Body,cancellationToken:deadline.Token);
        if(doc.RootElement.ValueKind!=JsonValueKind.Object)return Results.BadRequest();
        var names=new HashSet<string>(StringComparer.Ordinal);
        foreach(var field in doc.RootElement.EnumerateObject())
            if(!names.Add(field.Name) || field.Name is not ("sourceId" or "destinationId" or "amountMinor"))
                return Results.BadRequest();
        if(names.Count!=3)return Results.BadRequest();
        source=doc.RootElement.GetProperty("sourceId").GetInt32();
        destination=doc.RootElement.GetProperty("destinationId").GetInt32();
        amount=doc.RootElement.GetProperty("amountMinor").GetInt64();
        if(source<=0||destination<=0||source==destination||amount is <1 or >150000)return Results.BadRequest();
    } catch(Exception e) when(e is JsonException or FormatException or InvalidOperationException){return Results.BadRequest();}
    try {
        await using var cn=new SqlConnection(cs);await cn.OpenAsync(deadline.Token);
        await using var cmd=new SqlCommand("dbo.PostTransfer",cn){CommandType=CommandType.StoredProcedure,CommandTimeout=2};
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=id;
        cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=source;
        cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=destination;
        cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=amount;
        cmd.Parameters.Add("@Epoch",SqlDbType.BigInt).Value=epoch;
        await using var r=await cmd.ExecuteReaderAsync(deadline.Token);
        if(!await r.ReadAsync(deadline.Token))throw new InvalidOperationException();
        bool replay=r.GetBoolean(1);
        var receipt=new {requestId=id,sourceId=source,destinationId=destination,amountMinor=amount,currency="SGD",replayed=replay};
        return replay?Results.Ok(receipt):Results.Created($"/payments/{id:D}",receipt);
    } catch(SqlException e) when(e.Number==51003){return Results.Problem(statusCode:409,type:"urn:bank:identity-conflict");}
    catch(SqlException e) when(e.Number is 51001 or 51004 or 51005){return Results.Problem(statusCode:e.Number==51001?400:409,type:"urn:bank:business-rejection");}
    catch(Exception e) when(e is SqlException or OperationCanceledException or InvalidOperationException){
        return Results.Problem(statusCode:503,type:"urn:bank:outcome-unknown",extensions:new Dictionary<string,object?>{{"requestId",id},{"statusUri",$"/payments/{id:D}"}});
    }
}).RequireRateLimiting("write");
app.MapGet("/payments/{id:guid}",async (Guid id,IDbContextFactory<BankDb> factory,CancellationToken ct)=>{
    try{await using var db=await factory.CreateDbContextAsync(ct);
        var row=await db.Receipts.AsNoTracking().SingleOrDefaultAsync(x=>x.TenantId==1&&x.RequestId==id,ct);
        return row is null?Results.NotFound():Results.Ok(row);
    }catch(SqlException){return Results.StatusCode(503);}
}).RequireRateLimiting("read");
app.Run();
public sealed class BankDb(DbContextOptions<BankDb> options):DbContext(options){
    public DbSet<ReceiptRow> Receipts=>Set<ReceiptRow>();
    protected override void OnModelCreating(ModelBuilder m)=>m.Entity<ReceiptRow>().ToTable("Receipt").HasKey(x=>new{x.TenantId,x.RequestId});
}
public sealed class ReceiptRow{
    public int TenantId{get;set;} public Guid RequestId{get;set;} public int SourceId{get;set;}
    public int DestinationId{get;set;} public long AmountMinor{get;set;} public DateTime CreatedUtc{get;set;}
}
```

Run two terminals with `ConnectionStrings__Bank` set securely and `WriteEpoch=1`; use `dotnet run --project Bank.Api --no-launch-profile --urls http://127.0.0.1:5081` and port 5082. Configure SQL connection pool and timeout (e.g. Max Pool Size=24, Connect Timeout=3, ConnectRetryCount=0). No secret in command history. Request body parsing cancellation before dispatch may terminate request without structured response; no durable acceptance occurs in that attempt. Validate Content-Type at ingress before production. Production response normalization should use explicit DTO and consistent media type. Neither epoch nor tenant comes from client input.

```bash
KEY=11111111-1111-4111-8111-111111111111
BODY='{"sourceId":1,"destinationId":2,"amountMinor":12500}'
for PORT in 5081 5082; do
 curl -i -X POST "http://127.0.0.1:$PORT/payments" -H "Idempotency-Key: $KEY" -H 'Content-Type: application/json' -d "$BODY" &
done
wait
curl -i "http://127.0.0.1:5082/payments/$KEY"
```

Expected on clean database: one new receipt, two postings, one event, source 87500, destination 62500. Concurrent second attempt may receive 503 if wait budget exhausted; retry same ID until receipt observed. Changed amount with same ID must be 409 once committed. Same key under tenant 2 is separate (SQL-only exercise). Verify authorization in production before returning original receipt.


### Lab D — Durable in-progress state and independent settlement simulator

The short transfer lab does not expose Pending because its receipt is committed with all local effects. External settlement needs durable acceptance before dispatch. The following separate exercise records intent, not a fund reservation; combine with Guide 05's reservation transaction before accepting real payment obligations. It uses an independent rail database, permanent provider identity and immutable outcome. The simulator binds a fixed beneficiary and currency by contract; real providers must bind every behavior-changing field. Do not run this exercise against actual payment infrastructure.

```sql
USE IdempotencyDecisionLab;
GO
CREATE TABLE dbo.SettlementIntent(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 ProviderRef uniqueidentifier NOT NULL UNIQUE,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 State varchar(16) NOT NULL CHECK(State IN('Pending','InProgress','Unknown','Confirmed','Rejected','Review')),
 Fence bigint NOT NULL DEFAULT 0, Owner uniqueidentifier NULL,
 LeaseUntil datetime2(3) NULL, NextDue datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 Attempts int NOT NULL DEFAULT 0, Version rowversion,
 PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.AcceptIntent @TenantId int,@PaymentId uniqueidentifier,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51101,'Own transaction required',1;
 IF @TenantId IS NULL OR @TenantId<=0 OR @PaymentId IS NULL OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 150000 THROW 51102,'Invalid intent',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @old bigint;
 SELECT @old=AmountMinor FROM dbo.SettlementIntent WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @old IS NULL INSERT dbo.SettlementIntent(TenantId,PaymentId,ProviderRef,AmountMinor,State)
 VALUES(@TenantId,@PaymentId,NEWID(),@AmountMinor,'Pending');
 ELSE IF @old<>@AmountMinor THROW 51103,'Identity conflict',1;
 COMMIT;
 SELECT PaymentId,ProviderRef,AmountMinor,State FROM dbo.SettlementIntent WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROC dbo.ClaimIntent @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @Owner IS NULL OR @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51104,'Invalid claim context',1;
 DECLARE @now datetime2(3)=SYSUTCDATETIME();
 ;WITH candidate AS (
 SELECT TOP(1) * FROM dbo.SettlementIntent WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE NextDue<=@now AND State IN('Pending','Unknown','InProgress')
 AND (LeaseUntil IS NULL OR LeaseUntil<=@now) AND Attempts<8
 ORDER BY NextDue,TenantId,PaymentId)
 UPDATE candidate SET State='InProgress',Owner=@Owner,Fence=Fence+1,
 LeaseUntil=DATEADD(second,30,SYSUTCDATETIME()),Attempts=Attempts+1
 OUTPUT inserted.TenantId,inserted.PaymentId,inserted.ProviderRef,inserted.AmountMinor,inserted.Fence;
END;
GO
CREATE OR ALTER PROC dbo.RecordOutcome @TenantId int,@PaymentId uniqueidentifier,
 @Owner uniqueidentifier,@Fence bigint,@Outcome varchar(16)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51104,'Own transaction required',1;
 IF @Outcome IS NULL OR @Outcome NOT IN('Unknown','Confirmed','Rejected') THROW 51105,'Invalid outcome',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @actualFence bigint,@lease datetime2(3),@actualOwner uniqueidentifier,@state varchar(16);
 SELECT @actualFence=Fence,@lease=LeaseUntil,@actualOwner=Owner,@state=State
 FROM dbo.SettlementIntent WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @actualFence IS NULL OR @actualFence<>@Fence OR @Owner IS NULL OR @Fence IS NULL
 OR @actualOwner IS NULL OR @actualOwner<>@Owner OR @state<>'InProgress' OR @lease IS NULL OR @lease<=SYSUTCDATETIME()
 THROW 51106,'Stale worker',1;
 UPDATE dbo.SettlementIntent SET State=CASE WHEN @Outcome='Unknown' AND Attempts>=8 THEN 'Review' ELSE @Outcome END,
 Owner=NULL,LeaseUntil=NULL,NextDue=DATEADD(second,10,SYSUTCDATETIME())
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
-- Periodic sweep for crashed last-attempt workers. Keep provider reference permanently.
UPDATE dbo.SettlementIntent SET State='Review',Owner=NULL,LeaseUntil=NULL
WHERE State='InProgress' AND Attempts>=8 AND LeaseUntil<=SYSUTCDATETIME();
```

Claim is a single statement: materialize its output before remote dispatch and do not use an ambient transaction. The query should gain a filtered/indexed due-work access path after measurement. Production: validate all parameters, enforce worker-only permissions, allocate non-regressing recovery epochs, and distinguish transient transport errors from definitive signed provider responses. The claim count measures claims, not confirmed network attempts. The sweep is intentionally a separate periodic SQL operation; implement it in a durable scheduler. Expiry never implies the provider did not execute. The fence prevents stale outcome recording but cannot stop a stale remote call; permanent provider idempotency handles that boundary. A real confirmation must atomically update local capture/ledger/outbox with the outcome, not merely update this table.

Independent rail schema (run on separate lab host to exercise independent failure):

```sql
CREATE DATABASE IdempotencyRailLab;
GO
USE IdempotencyRailLab;
GO
CREATE TABLE dbo.RailReceipt(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL, AmountMinor bigint NOT NULL,
 Outcome varchar(16) NOT NULL CHECK(Outcome IN ('Confirmed','Rejected')),
 PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.Submit
 @TenantId int,@PaymentId uniqueidentifier,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 BEGIN TRY
 BEGIN TRAN;
 DECLARE @old bigint;
 SELECT @old=AmountMinor FROM dbo.RailReceipt WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @old IS NULL
 INSERT dbo.RailReceipt VALUES(@TenantId,@PaymentId,@AmountMinor,
 CASE WHEN @AmountMinor<=90000 THEN 'Confirmed' ELSE 'Rejected' END);
 ELSE IF @old<>@AmountMinor THROW 51100,'Payload mismatch',1;
 COMMIT;
 SELECT Outcome FROM dbo.RailReceipt WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Use the intent's ProviderRef as the rail PaymentId. In a first session execute AcceptIntent, then ClaimIntent with a unique worker UUID. On the rail execute Submit with the returned reference; discard the result. Let the source lease expire; claim with a different worker and submit the same reference and amount. Expected one rail receipt with unchanged outcome. Call RecordOutcome with the second fence; the first fence must fail. Try a changed amount with the original reference; expect 51100. A real worker must read provider evidence using authenticated channels, validate exact payload and retain the original reference even after exhausted retries. This simulator chooses outcome on first acceptance and is not a full financial ledger.

### Lab E — Transactional outbox, inbox and broker delivery

Add lease metadata to the Lab B outbox. The relay reads immutable receipt fields and EventId, publishes them outside the SQL transaction, then marks the same lease/fence. Lost confirmation means resend with original EventId. Production implement durable defer scheduling with jitter, review threshold and monitoring. Do not delete an unsent obligation after a fixed retry count.

```sql
USE IdempotencyDecisionLab;
GO
ALTER TABLE dbo.Outbox ADD Owner uniqueidentifier NULL, LeaseUntil datetime2(3) NULL,
 Fence bigint NOT NULL CONSTRAINT DF_Outbox_Fence DEFAULT 0;
GO
CREATE INDEX IX_Outbox_Pending ON dbo.Outbox(CreatedUtc,EventId) INCLUDE(LeaseUntil) WHERE SentUtc IS NULL;
GO
CREATE OR ALTER PROC dbo.ClaimEvent @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @Owner IS NULL OR @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51201,'Invalid claim',1;
 DECLARE @claimed TABLE(EventId uniqueidentifier,TenantId int,RequestId uniqueidentifier,Fence bigint);
 ;WITH c AS(SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE SentUtc IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME()) ORDER BY CreatedUtc,EventId)
 UPDATE c SET Owner=@Owner,Fence=Fence+1,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.TenantId,inserted.RequestId,inserted.Fence INTO @claimed;
 SELECT c.EventId,c.TenantId,c.RequestId,c.Fence,r.SourceId,r.DestinationId,r.AmountMinor
 FROM @claimed c JOIN dbo.Receipt r ON r.TenantId=c.TenantId AND r.RequestId=c.RequestId;
END;
GO
CREATE OR ALTER PROC dbo.MarkEvent @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND Owner=@Owner AND Fence=@Fence AND LeaseUntil>SYSUTCDATETIME() AND SentUtc IS NULL;
 IF @@ROWCOUNT<>1 THROW 51202,'Stale or completed claim',1;
END;
GO
CREATE DATABASE IdempotencyConsumerLab;
GO
USE IdempotencyConsumerLab;
GO
CREATE TABLE dbo.Inbox(EventId uniqueidentifier PRIMARY KEY,TenantId int NOT NULL,
 RequestId uniqueidentifier NOT NULL,SourceId int NOT NULL,DestinationId int NOT NULL,AmountMinor bigint NOT NULL);
CREATE TABLE dbo.PaymentView(TenantId int NOT NULL,RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL,DestinationId int NOT NULL,AmountMinor bigint NOT NULL,PRIMARY KEY(TenantId,RequestId));
GO
CREATE OR ALTER PROC dbo.ApplyPayment @EventId uniqueidentifier,@TenantId int,@RequestId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51203,'Own transaction required',1;
 IF @EventId IS NULL OR @TenantId IS NULL OR @TenantId<=0 OR @RequestId IS NULL OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId OR @AmountMinor IS NULL OR @AmountMinor<=0 THROW 51204,'Invalid envelope',1;
 BEGIN TRY BEGIN TRAN;
 IF EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId)
 BEGIN
 IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WHERE EventId=@EventId AND TenantId=@TenantId AND RequestId=@RequestId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor) THROW 51205,'Event payload conflict',1;
 COMMIT; RETURN;
 END;
 IF EXISTS(SELECT 1 FROM dbo.PaymentView WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND RequestId=@RequestId)
 BEGIN
 IF NOT EXISTS(SELECT 1 FROM dbo.PaymentView WHERE TenantId=@TenantId AND RequestId=@RequestId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor) THROW 51206,'Business payload conflict',1;
 END
 ELSE INSERT dbo.PaymentView VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
 INSERT dbo.Inbox VALUES(@EventId,@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

The consumer projects one immutable transfer per business identity; if a distinct event ID represents the exact same business instruction it records another inbox receipt but no second view. It deliberately accepts only one trusted producer and one consumer scope; extend keys for other producers/consumers. Validate message envelope and schema, authenticate broker access, ensure receipt identity is not synthesized from broker delivery tags. Deadlocks may occur under contention and are safe to retry only with unchanged payload. MarkEvent is trusted-worker only; grant procedure execution rather than direct table edits. SQL claim and mark are not a distributed transaction with the broker.

```csharp
// Adapter excerpts, inside a relay/consumer project using Azure.Messaging.ServiceBus.
// envelope is the immutable record returned by ClaimEvent; ct is a bounded worker token.
var message = new ServiceBusMessage(BinaryData.FromObjectAsJson(envelope))
{
    MessageId = envelope.EventId.ToString("D"),
    Subject = "PaymentPosted.v1", ContentType = "application/json"
};
await sender.SendMessageAsync(message, ct);
// Call MarkEvent with original claim owner and fence; failure leaves event recoverable.
// Consumer: deserialize strictly, check producer/schema, then call ApplyPayment.
// Only after SQL commit:
await args.CompleteMessageAsync(args.Message, ct);
```

Configure `AutoCompleteMessages=false`, limited concurrent calls, bounded prefetch and lock renewal consistent with processing duration. Redrive must preserve original event identity in envelope; if broker duplicate detection suppresses the original transport ID within its window, use a new redrive transport ID and keep original business EventId. Poison message quarantine includes reason, schema version and original identity without sensitive payload in logs. Never silently skip a financial obligation because DLQ age exceeded a threshold. Kafka/RabbitMQ alternatives: commit offset or ACK only after local effect; maintain contiguous offset progress for concurrently processed partition records. See Guide 06 for broker-specific configuration. This lab provides SQL procedures and adapter excerpts, not a full relay application.

### Lab F — Redis advisory suppression and EF optimistic concurrency

Use Redis only for duplicate polling or optional single-flight. Acquire using a unique random owner token; compare-delete atomically on release. TTL expiry, process pause, key eviction and replica promotion can permit simultaneous owners, so every effect must remain protected by SQL. A timeout during acquire is ambiguous and does not grant ownership. Use one multiplexer per process, bounded calls, authenticated TLS and dedicated key prefix. No correctness dependency on Redis availability.

```csharp
using StackExchange.Redis;
public sealed class AdvisoryLease(IConnectionMultiplexer mux)
{
    private const string ReleaseScript="""
        if redis.call('GET',KEYS[1]) == ARGV[1] then
          return redis.call('DEL',KEYS[1])
        end
        return 0
        """;
    public async Task<string?> TryAcquire(RedisKey key,CancellationToken ct)
    {
        string owner=Guid.NewGuid().ToString("N");
        bool ok=await mux.GetDatabase().StringSetAsync(key,owner,TimeSpan.FromSeconds(10),When.NotExists).WaitAsync(ct);
        return ok?owner:null;
    }
    public async Task Release(RedisKey key,string owner,CancellationToken ct)
    {
        await mux.GetDatabase().ScriptEvaluateAsync(ReleaseScript,new RedisKey[]{key},new RedisValue[]{owner}).WaitAsync(ct);
    }
}
```

`WaitAsync` bounds waiting, not necessarily execution on Redis; command may still apply. If acquire reply is lost, let TTL expire or investigate with a trusted ownership protocol. Never release by key alone. For a multi-key Lua operation use compatible Redis Cluster hash slots. Redis transactions WATCH/MULTI/EXEC can detect changes on watched keys but cannot protect external SQL or provider effects. Compare-and-set using SQL rowversion:

```csharp
// Separate EF model excerpt, not required for Lab C.
public sealed class WorkflowRow
{
    public Guid Id {get;set;}
    public string State {get;set;}="Pending";
    public byte[] Version {get;set;}=[];
}
// In OnModelCreating:
// model.Entity<WorkflowRow>().Property(x=>x.Version).IsRowVersion();
// Load row, verify allowed transition and business ownership, then mutate state.
// SaveChangesAsync detects stale Version and throws DbUpdateConcurrencyException.
// On conflict discard or refresh tracked entity and reevaluate legal transition.
```

Do not simply catch concurrency exceptions and overwrite with latest token; that can resurrect terminal workflows. A rowversion is database-local opaque concurrency token, not cross-region monotonically increasing fencing authority. An application read-check-update must be atomic with all related local effects. EF execution strategy retries require special handling of commit uncertainty; use stable client-generated IDs and success verification, and do not wrap an external call inside an EF retry delegate. For the core procedure leave retry ownership at the caller.

### Lab G — Retry policies, deadlines, and Retry-After

Use named read client with a bounded standard resilience handler; keep payment client separate with no automatic unsafe-method retries. Microsoft.Extensions.Http.Resilience wraps Polly v8; do not stack standard handlers and ad-hoc retries without calculating total attempt count. This example is an optional client project or composition-root addition, not wired into the core payment API. Set package versions explicitly after resolution.

```csharp
using Microsoft.Extensions.Http.Resilience;
using Polly;
using Polly.Retry;
// In composition root:
builder.Services.AddHttpClient("receipt-reader",c=>{
    c.BaseAddress=new Uri("http://127.0.0.1:5081/");
    c.Timeout=Timeout.InfiniteTimeSpan;
}).AddStandardResilienceHandler(o=>{
    o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(2);
    o.AttemptTimeout.Timeout=TimeSpan.FromMilliseconds(500);
    o.Retry.MaxRetryAttempts=1;
    o.Retry.BackoffType=DelayBackoffType.Exponential;
    o.Retry.Delay=TimeSpan.FromMilliseconds(100);
    o.Retry.UseJitter=true;
    o.Retry.DisableForUnsafeHttpMethods();
    o.CircuitBreaker.SamplingDuration=TimeSpan.FromSeconds(10);
    o.CircuitBreaker.MinimumThroughput=10;
    o.CircuitBreaker.FailureRatio=.5;
    o.CircuitBreaker.BreakDuration=TimeSpan.FromSeconds(5);
    o.RateLimiter.DefaultRateLimiterOptions.PermitLimit=8;
    o.RateLimiter.DefaultRateLimiterOptions.QueueLimit=0;
});
builder.Services.AddHttpClient("payment-submit",c=>{
    c.BaseAddress=new Uri("http://127.0.0.1:5081/");
    c.Timeout=TimeSpan.FromSeconds(3);
});
```

DisableForUnsafeHttpMethods also disables PUT and DELETE retries despite their RFC idempotent semantics; this conservative rule avoids replaying state-changing requests without an application contract. Standard handler default response classification includes certain transient statuses; narrow it for your endpoint. Polly's built-in jitter behavior is not necessarily the exact full/equal jitter formulas shown earlier; use an explicit DelayGenerator if your policy requires a specific distribution. Total timeout does not include arbitrary work outside the handler, e.g. later body consumption when using ResponseHeadersRead; enforce caller deadline separately.

```csharp
using Polly;
using Polly.Retry;
using Polly.Timeout;
using Policies;
// Generic policy for a read-only operation. Timeout outside retry bounds the whole operation.
var budget=new RetryBudget(TimeProvider.System,20,2);
var pipeline=new ResiliencePipelineBuilder()
 .AddTimeout(TimeSpan.FromSeconds(2))
 .AddRetry(new RetryStrategyOptions{
     MaxRetryAttempts=2,
     ShouldHandle=args=>ValueTask.FromResult(
        args.Outcome.Exception is HttpRequestException && budget.TryTake()),
     DelayGenerator=args=>ValueTask.FromResult<TimeSpan?>(RetryMath.Delay(
         args.AttemptNumber,100,500,100,Random.Shared.NextDouble(),"full"))
 })
 .AddTimeout(TimeSpan.FromMilliseconds(500))
 .Build();
// await pipeline.ExecuteAsync(async ct => { await ApprovedReadAsync(ct); }, callerToken);
```

In this illustrative policy, only HttpRequestException is handled; attempt timeouts are intentionally not retried. The token is charged when the predicate permits, conservatively even if the framework declines another attempt. Avoid non-pure predicates where strategy reevaluation would incorrectly consume scarce budget; production use an explicit admission/retry loop or documented retry callback semantics. Microsoft.Extensions.Resilience registration can expose a named pipeline via DI (`AddResiliencePipeline` and `ResiliencePipelineProvider<string>`); generic builder above is standalone. Test the configured pipeline version and strategy order before deploying.

```csharp
// Retry-After parser uses injected current UTC; never retry sooner than valid provider delay.
using System.Net.Http.Headers;
static TimeSpan? RetryAfter(HttpResponseHeaders headers,DateTimeOffset utcNow)
{
    var h=headers.RetryAfter;
    if(h?.Delta is TimeSpan d)return d<TimeSpan.Zero?TimeSpan.Zero:d;
    if(h?.Date is DateTimeOffset t)return t>utcNow?t-utcNow:TimeSpan.Zero;
    return null;
}
```

For same-key command recovery use an explicit durable workflow: build fresh HttpRequestMessage for each attempt; never reuse a sent request; use unchanged serialized body and Idempotency-Key. First check receipt when outcome unknown; if 404 observed and authoritative history is intact, permit same-key replay within product policy. If provider idempotency expired or recovery history incomplete, enter review instead. Use a monotonic deadline `clock.GetElapsedTime(start)`, subtract elapsed from total, and ensure minimum attempt time plus `max(jitter, Retry-After)` fits. Never retry because a caller cancellation ended local wait. A durable worker's budget is distinct from an HTTP caller's deadline. Persist next due time rather than holding a thread or SQL connection during backoff.

### Lab H — Concurrency, lost acknowledgement and regional fencing drills

Use a fresh database for each independent experiment. Keep exact manifests of request IDs and payloads. The baseline transfer is S$125, source starts S$1,000, destination S$500. Check SQL receipt, legs, outbox, balances after every experiment. Fault injections are disposable local-only; stop if reconciliation fails. Never run destructive commands against production.

```sql
USE IdempotencyDecisionLab;
GO
-- In two independent sessions concurrently, with same exact values:
EXEC dbo.PostTransfer @TenantId=1,@RequestId='22222222-2222-4222-8222-222222222222',
 @SourceId=1,@DestinationId=2,@AmountMinor=12500,@Epoch=1;
-- Repeat with a changed amount: expect 51003, no extra legs.
EXEC dbo.PostTransfer @TenantId=1,@RequestId='22222222-2222-4222-8222-222222222222',
 @SourceId=1,@DestinationId=2,@AmountMinor=13000,@Epoch=1;
-- New independent request, fault after debit: expect rollback.
EXEC dbo.PostTransfer @TenantId=1,@RequestId='33333333-3333-4333-8333-333333333333',
 @SourceId=1,@DestinationId=2,@AmountMinor=1000,@InjectFailure=1,@Epoch=1;
```

For competing debits reset fixture then send 80000 twice with different IDs: only one can succeed. For duplicate storm send one ID from both nodes with 32 concurrent callers; some requests can receive capacity rejection but exactly one effect must exist if at least one completes. For lost response, discard successful first result and retry unchanged; use a test proxy to cut response only after independent receipt confirmation for a more realistic experiment. For stale epoch:

```sql
-- Single-database teaching exercise only. Never equate this with real cross-region fencing.
UPDATE dbo.WriteGate SET Enabled=0 WHERE Id=1;
UPDATE dbo.WriteGate SET Epoch=2,Enabled=1 WHERE Id=1 AND Epoch=1 AND Enabled=0;
-- New ID at old epoch: expect 51007. Same key replay at current epoch returns receipt.
```

Old epoch gate is checked before replay in this lab; status GET remains independent. In a real disaster, externally fence the old database and verify durable history before writing the new epoch. Simulate loss of Redis by disabling advisory optimization; SQL invariants unchanged. Simulate consumer crash after ApplyPayment then call again; identical event no duplicate view. Simulate provider acknowledgement lost as in Lab D; retain intent and verify the same ProviderRef. Stop accepting new work if pending obligations exceed approved capacity; retain already accepted ones. Measure recovery goodput and oldest unresolved age, not only HTTP health.

### Lab I — Automated tests, architecture rules and independent reconciliation

Unit tests for kernels are separate from real SQL integration tests. Use xUnit and a real disposable SQL Server via Testcontainers on supported infrastructure or provisioned lab SQL; SQLite/InMemory does not implement SQL Server lock hints, transaction-owned applocks, rowversion or stored procedures. Testcontainers fixture and CI provisioning are extensions, not provided as a complete repository.

```csharp
using Policies;
using Xunit;
public class IdentityTests
{
 [Fact] public void FingerprintBindsAmount()=>Assert.NotEqual(Fingerprint.Transfer(1,2,12500),Fingerprint.Transfer(1,2,12501));
 [Fact] public void FingerprintBindsDirection()=>Assert.NotEqual(Fingerprint.Transfer(1,2,12500),Fingerprint.Transfer(2,1,12500));
 [Fact] public void CanonicalFieldsStable()=>Assert.Equal(Fingerprint.Transfer(1,2,12500),Fingerprint.Transfer(1,2,12500));
 [Theory]
 [InlineData("full",100)]
 [InlineData("equal",250)]
 public void JitterDeterministic(string mode,int expected)=>Assert.Equal(expected,RetryMath.Delay(2,100,2000,100,.25,mode).TotalMilliseconds,6);
 [Fact] public void BudgetBoundsBurst(){var b=new RetryBudget(TimeProvider.System,2,0);Assert.True(b.TryTake());Assert.True(b.TryTake());Assert.False(b.TryTake());}
 [Fact] public async Task BudgetConcurrent(){var b=new RetryBudget(TimeProvider.System,5,0);var result=await Task.WhenAll(Enumerable.Range(0,100).Select(_=>Task.Run(b.TryTake)));Assert.Equal(5,result.Count(x=>x));}
}
```

Integration test design: seed independent database per test, call two processes with same key and exact JSON, assert at least one receipt response or recover via GET, read source database directly using read-only test account and compare exact legs. Use barriers to overlap requests; record all exceptions and rejected attempts. Test duplicate JSON properties, reordered JSON, changed amount and tenant mismatch. Architecture test after splitting into Domain/Application/Infrastructure projects: assert Domain project has no SqlClient, Redis, Polly or broker package dependency; only Infrastructure implements provider adapters; financial application service must not reference cache suppression as authorization. Inspect project references in CI and use ArchUnitNET/NetArchTest if desired. The current minimal API intentionally contains adapters in one project and does not yet satisfy the target split.

```sql
USE IdempotencyDecisionLab;
-- Run against a quiesced fixture or coherent snapshot, not unrelated live instants.
-- Expected: zero rows. Verify exact legs (not just net zero).
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.Leg)<>2 OR
 SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.SignedMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1 OR
 SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.SignedMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
-- Per-account movement reconstruction, not just combined sum.
SELECT a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor+COALESCE(SUM(p.SignedMinor),0) AS ExpectedMinor
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>a.OpeningMinor+COALESCE(SUM(p.SignedMinor),0);
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId WHERE o.EventId IS NULL;
-- Same-server lab only: compare independently committed projection and source.
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN IdempotencyConsumerLab.dbo.PaymentView v ON v.TenantId=r.TenantId AND v.RequestId=r.RequestId
WHERE v.RequestId IS NULL OR v.AmountMinor<>r.AmountMinor OR v.SourceId<>r.SourceId OR v.DestinationId<>r.DestinationId;
SELECT v.TenantId,v.RequestId FROM IdempotencyConsumerLab.dbo.PaymentView v
LEFT JOIN dbo.Receipt r ON r.TenantId=v.TenantId AND r.RequestId=v.RequestId WHERE r.RequestId IS NULL;
```

Projection gaps during normal asynchronous operation are pending until a declared reconciliation watermark; evaluate at a drained cutoff, not every moment as an accounting incident. Compare independent client accepted-ID manifest with receipts to detect loss of entire transactions; a balanced ledger and internally consistent receipts cannot detect a fully missing payment. Compare rail provider evidence with local intent references both directions, including mismatched amount and outcome. Do not treat the same database's outbox as independent evidence of lost history after restore. Record exact cutoff, epoch, source identity, extraction integrity and exception disposition. Full accounting requires debit/credit semantics, currencies, fees, FX and clearing accounts beyond this lab's signed SGD subledger.

### Lab J — Benchmarking, overload and chaos

Use a dedicated benchmark project and BenchmarkDotNet for pure hashing and jitter kernels; benchmark Redis/SQL remotely separately. Avoid claiming algorithm timings from hypothetical calculations. Compare duplicate storms against unique requests, read-heavy receipt recovery, changed-payload conflicts and outbox backlog. Seed enough funded accounts for unique-transfer test; otherwise insufficient funds dominates. In the duplicate-only workload below pre-seed the single receipt so no balance depletion occurs. k6 constant-arrival executor exposes dropped iterations when VUs cannot sustain offered rate.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{duplicates:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'30s',preAllocatedVUs:20,maxVUs:100}},thresholds:{checks:['rate>0.99']}};
const key='11111111-1111-4111-8111-111111111111';
export default function(){
 const port=__VU%2===0?5081:5082;
 const response=http.post(`http://127.0.0.1:${port}/payments`,JSON.stringify({sourceId:1,destinationId:2,amountMinor:12500}),{headers:{'Content-Type':'application/json','Idempotency-Key':key},timeout:'4s'});
 check(response,{'receipt observed':r=>r.status===200||r.status===201});
}
```

The threshold is a proposed duplicate-receipt availability objective, not a correctness proof; reconcile SQL separately. Measure p50/p95/p99, actual throughput, admission refusals, unique commits, duplicate ratio, CPU, allocations, key lock waits, pool saturation, retry count, pending age, and provider status calls. Record environment, package locks, dataset, warmup, run duration, concurrency, confidence intervals and errors. Compare one node versus two, with/without optional Redis suppression, short versus long retention index, same-key versus disjoint-key requests. For chaos use disposable process termination or network proxy delay; hypothesis: one exact committed effect per instruction and no lost accepted obligations. Stop at invariant breach, excessive backlog age or failed dependency recovery. Restore dependency, drain bounded work, reconcile before declaring recovery. No actual benchmark numbers are supplied.

## 06 — Enterprise banking scenarios

| Scenario | Identity | Authority | Unknown outcome policy |
|---|---|---|---|
| Internal transfer | Tenant + payment UUID | Local ledger transaction | Receipt lookup or same-key replay |
| External payment | Payment ID + stable provider reference | Local reservation and provider | Hold funds; verify original reference |
| Merchant capture | Authorization ID + capture sequence | Payment aggregate | Query captured amount and receipt |
| Refund | Original payment + distinct refund ID | Refund policy and ledger | Verify original refund, never repeat capture |
| Scheduled recurring transfer | Mandate + occurrence | Durable scheduler + ledger | Same occurrence identity |
| Chargeback | Network case ID + action version | Dispute workflow | Verify external case status |
| Batch settlement | File identity + row identity | Settlement ledger | Verify manifest, partial row receipts |
| Fraud notification | Producer + event ID | Consumer inbox | Redeliver without duplicate alert effect |
| Regional recovery | Original business identity + authority epoch | Verified promoted store | Reconcile missing history before replay |
| Partner duplicate callback | Provider event + semantic action ID | Authenticated inbox | Verify signature and exact payload |

### 6.1 Internal transfers and repeated customer intent

A user clicks Pay twice because UI stalls. Client persists the operation ID before first dispatch and disables accidental duplicate UI submissions, but server must tolerate replay across tabs and devices. If the UI creates two different keys for two clicks, deduplication cannot infer one intent reliably; use a server-side order/checkout identity when business semantics require one payment per order. Legitimate repeated payments remain separate. If original transfer commits and response disappears, the user sees Pending verification, not Failed. A subsequent 429 means only the subsequent attempt was denied. Status lookup is independently rate-limited and authorized. On receipt match show original committed amount and immutable receipt ID; current balance is separate derived information. A changed amount is a new decision only after the original outcome is established or governed cancellation is complete.

### 6.2 External settlement and provider retention mismatch

Suppose bank retains permanent payment identity but provider deduplicates for 24 hours. A 30-hour network outage invalidates automatic resubmission assumptions. Persist original provider reference, amount, beneficiary and settlement network. Query provider status or reconcile statements; if unavailable, keep funds reserved and escalate. Never generate a fresh provider ID to circumvent expiry. An operator may perform a new compensating/refund instruction only with documented evidence, authorization and independent approval. Distinguish network acceptance from final settlement and reversals. A permanent simulator receipt is deliberately stronger than typical provider contracts.

### 6.3 Batch replay and financial manifest

A settlement file with 100,000 rows partially succeeds. Use stable file checksum/version plus source-defined row identity (not mutable row number if reordering allowed), maintain per-row receipts, and aggregate completion only after verifying every required row. A file-wide success flag is insufficient. Reprocessing a corrected row requires a new versioned correction identity linked to original. Independent source manifest should capture count, currency totals and exact identities; compare missing, unexpected, mismatched and duplicate rows, not just sums. Quarantine malformed rows with reason; avoid logging account numbers. Bounded worker capacity and partitioned processing protect other tenants; use fair scheduling and durable checkpoints.

### 6.4 Multi-region lost history

At 400 accepted payments/s and 12 seconds potential replication loss, 4,800 identities may need investigation. Before enabling new writer, fence old authority externally and compare independent acceptance records and provider receipts. A missing local receipt after restore is not equivalent to never executed. Replay only after classifying missing histories; reconstruct verified commitments via governed recovery or reconcile with provider before resubmission. Preserve original IDs across region, not region-specific new IDs. Recovery epoch protects obsolete owners but is not part of the business identity. Ensure retention/tombstones, external references and outbox/inbox records are included in backup/restore and tested failback.

## 07 — Performance, security and operations

### 7.1 Worked capacity and risk calculations

All examples illustrative; decimal GB unless explicitly MiB/GiB. Define unique-goodput SLO separately from attempts. Assumptions must be validated with load tests.

| Calculation | Inputs and arithmetic | Interpretation |
|---|---|---|
| 1. Retry amplification | 3 attempts at 3 independent layers = 3^3=27 | 1,000 originals/s may cause 27,000 deepest calls/s |
| 2. Expected attempts | Independent failure p=.2, max 3 attempts: 1+.2+.04=1.24 | 24% mean additional work; correlation changes model |
| 3. Eventual attempt success | 1-.2^3=.992 | 99.2% modeled probability, not financial correctness |
| 4. Full jitter | base100ms, i=3, cap2s: U(0,800), mean400ms | Desynchronize clients |
| 5. Equal jitter | same bound: U(400,800), mean600ms | Higher minimum delay |
| 6. Decorrelated jitter | base100, previous400, cap2000: U(100,1200), mean650ms | Depends on previous delay |
| 7. Deadline | 2000ms total - 400 elapsed - 200 reserve = 1400; attempts 500ms x2 + gap200 =1200 | Fits 2 attempts theoretically |
| 8. Retry-After | remaining 800ms, required wait 1000ms | No retry within deadline |
| 9. Fleet budget | 20 initial tokens + 2/s per node, 10 nodes | Initial 200 retries +20/s; surge doubles envelope |
| 10. Receipt storage | 500/s x86400 x30 x300 B=388.8 GB | Excludes indexes/replicas/overhead |
| 11. Inbox storage | 2,000/s x86400 x7 x160 B=193.536 GB | Plan retained dedup horizon |
| 12. Archive tombstone | 500/s x86400 x365 x64 B=1009.152 GB | Even small permanent identities need capacity |
| 13. Hash collision model | n=10^9, 256-bit uniform hash: n(n-1)/(2x2^256) ~4.3e-60 | Not a replacement for exact compare and auth |
| 14. Duplicate ratio | 1,200 attempts, 1,000 distinct IDs = 16.7% extra attempts among offered | Measure separate replay vs unique success |
| 15. Goodput | 1,200 HTTP success responses, 900 unique commits in 10s =90 commits/s | Replay hits inflate HTTP success |
| 16. Little's Law | 800 requests/s x .05s=40 concurrent | Pool 32 cannot sustain this ideal occupancy |
| 17. Same-key lock | serialized critical section 5ms => at most 200 lock holders/s ideal | Single hot identity bottleneck |
| 18. Poll load | 60,000 unresolved IDs every 30s =>2,000 lookups/s | Add jitter, adaptive intervals and batching |
| 19. Backlog growth | 500 accepted/s, 2 minute worker outage =>60,000 | Durable storage and age alarms |
| 20. Catch-up | capacity800/s, incoming500/s, backlog60,000 =>200s | Reserve capacity after recovery |
| 21. Held funds | 3 unknown/s x600s xS$125 =S$225,000 | Liquidity exposure, not necessarily loss |
| 22. Regional RPO exposure | 400 accepted/s x12s=4,800 | Investigate identities before replay |
| 23. Error budget | 99.9% of 10 million eligible requests =>10,000 failures | Define whether intentional 429s count |
| 24. Outbox duplicate publish | 100,000 sends x0.5% ambiguous confirms =>500 potential repeats | Inbox must absorb repeated delivery |
| 25. Retry work cost | 2,000 original/s x0.15 retries/original x4ms CPU=1.2 core-seconds/s | Reserve CPU for useful work |
| 26. RTO | detect30+fence60+restore180+verify240+route30=540s | Nine-minute sequential model |

For a time-varying system use time-bucket measurements rather than steady-state Little's Law during outage onset. Retry attempts are often correlated with overload; independent Bernoulli model is only pedagogical. Track recovery capacity separately from normal traffic. An admission denial can protect safety while reducing availability; do not redefine SLO to hide failures.

### 7.2 Observability contract

Use OpenTelemetry ActivitySource/Meter; operation IDs belong in restricted traces/logs, not metric labels. Correlation ID and attempt ID distinct; preserve W3C trace context across service boundaries but never authorize from baggage. Log state transition, payload schema, retry class, attempt ordinal, remaining budget, outcome, authority epoch, provider status category, and elapsed time. Avoid raw payload, full account numbers, tokens and key material. Use controlled diagnostic lookup with audit trail. Metric labels bounded by operation kind, result, region/cell and dependency class; avoid per-tenant labels at high cardinality. Suggested metrics:

| Metric | Interpretation / alert |
|---|---|
| payment_unique_commits_total | Actual unique financial goodput |
| payment_replays_total | Successful receipt reuse |
| identity_conflicts_total | Changed payload or producer contract defect |
| outcome_unknown_total | Ambiguous outcomes; track cohort resolution |
| unknown_oldest_seconds | Oldest unresolved intent; page by business SLA |
| retry_attempts_total | Additional dependency work |
| retry_budget_denied_total | Retry throttling and saturation signal |
| receipt_lookup_duration_seconds | Recovery path latency |
| outbox_oldest_unsent_seconds | Accepted work awaiting publication |
| inbox_duplicates_total | Expected repeats versus anomalies |
| stale_fence_rejections_total | Obsolete workers / recovery issue |
| reconciliation_mismatches_total | Safety violation; stop affected financial writes |

PromQL examples (adapt metric exporter naming): `sum(rate(retry_attempts_total[5m])) / clamp_min(sum(rate(payment_unique_commits_total[5m])),1)` measures retries per unique commit, not per original attempt. Use histogram_quantile on compatible histogram buckets for latency. Monitor time to verified final outcome separately from HTTP latency. SLO examples: 99.9% authorized receipt lookups within 500ms, 99% accepted payments resolved within contractual window, zero unapproved duplicate financial effects. Do not average percentiles or sample away reconciliation evidence. Query Store and SQL DMVs show lock waits, deadlocks and plan regressions; capture actual plans in lab and inspect receipt index seeks. Track Redis latency and advisory hit rate, not only memory use. Maintain SQL and broker retry telemetry separately.

### 7.3 Security and operational runbooks

Use TLS and workload identity, least-privilege procedure execution, encrypted sensitive receipt data, tenant/actor authorization on both command and lookup, bounded key length and cardinality, strict parser, safe Problem Details, signed provider webhooks with nonce/timestamp and durable deduplication. API keys and idempotency keys have different semantics. Prevent key preemption by unauthorized users. Audit manual overrides and dual approval for financial recovery. Avoid caching receipt responses at shared proxies. Retention must reconcile privacy, financial audit and legal obligations; never assume a specific statutory period without jurisdictional review. HMAC key rotation retains old verification material as required, versioned and protected. Rate limit both unique and repeated keys to mitigate hot-key abuse.

| Incident | Immediate containment | Recovery and evidence |
|---|---|---|
| Duplicate financial postings | Stop affected write boundary | Compare exact legs and independent manifest; governed correction |
| Payload conflicts spike | Block defective producer/version | Preserve original receipt; inspect canonicalization drift |
| Receipt lookup outage | Reserve recovery lane; shed optional traffic | Restore authoritative read path; reconcile unknowns |
| SQL deadlock surge | Bound retries; reduce concurrency | Inspect deadlock graphs and lock order |
| Redis failover | Disable advisory suppression if uncertain | Verify no SQL authority dependency |
| Broker ACK loss | Retain outbox and inbox | Redeliver original IDs; compare effects |
| Provider status timeout | Keep reservations; stop unsafe resubmit | Verify original references and statement evidence |
| Provider key expiry | Suspend automatic retries | Governed review and provider reconciliation |
| Unknown backlog | Reserve worker and polling capacity | Prioritize oldest obligations and record disposition |
| Retry storm | Disable nested retries and enforce budget | Gradual recovery; measure goodput |
| Clock jump | Use monotonic elapsed time locally | Reevaluate durable due times and lease authority |
| Stale worker | Reject fence; stop stale instance | Inspect claim history; verify provider idempotence |
| Regional restore | Fence old region and stop replay | Compare independent history, allocate new epoch |
| Dedup GC defect | Stop cleanup and unsafe replay | Restore tombstones and prove retention boundary |
| DLQ growth | Quarantine and rate-limit redrive | Validate schema, retain original IDs, reconcile |
| Schema version drift | Stop incompatible writes/consumers | Restore compatible parser and versioned contract |

## 08 — Best practices and anti-patterns

| Anti-pattern | Correction |
|---|---|
| New UUID per retry | Persist original operation ID before dispatch |
| Payload hash used as sole key | Use business identity plus payload binding |
| Trace ID used as payment ID | Separate correlation and business scope |
| Key trusted as authentication | Enforce identity and authorization |
| Global unscoped key | Scope by tenant/actor/operation contract |
| Reuse key for changed amount | Reject mismatch; new authorized instruction only |
| Stringified JSON hashed naively | Canonical typed representation |
| Float monetary values | Integer minor units or exact decimal contract |
| Duplicate JSON fields accepted | Strict parser |
| No schema version | Preserve versioned canonical semantics |
| Check-then-insert without transaction | Unique constraint plus atomic claim |
| Redis SET NX as ledger authority | SQL transaction and durable receipt |
| Separate receipt write after effect | Commit both atomically |
| Separate receipt before effect without recovery | Durable state machine or one transaction |
| Holding SQL locks during HTTP calls | Commit intent and dispatch separately |
| Treating rowversion as global epoch | Resource-scoped concurrency token only |
| Lease expiry assumed to stop worker | Fencing and provider identity |
| Releasing lock by key alone | Compare-and-delete owner token |
| Every exception classified transient | Explicit classification and unknown state |
| Timeout treated as rollback | Verify authoritative evidence |
| 404 receipt treated as final failure | Observe only; consider concurrent commits |
| Later 429 treated as original failure | Preserve original operation outcome |
| Unbounded retries | Attempt cap, deadline, retry budget |
| Same retries at every layer | Single retry owner |
| Deterministic synchronized backoff | Jitter and admission control |
| Retry-After ignored | Honor minimum wait or defer |
| Hedging financial commands | No concurrent speculative writes |
| Reuse HttpRequestMessage | Build fresh transport request with same semantic ID |
| Poll at fixed synchronized intervals | Jitter, bounded status lane |
| Duplicate broker send means duplicate effect | Atomic consumer inbox |
| ACK before commit | Commit then acknowledge |
| Offset commit beyond unfinished record | Contiguous checkpoint |
| Dedup event only, not business action | Unique natural business key |
| Replay projection triggers real settlement | Separate replay scopes and effect guards |
| DLQ delete on retry exhaustion | Durable review and governed redrive |
| TTL used as permanent uniqueness | Durable tombstones or permanent key |
| Delete pending receipts | Retain until verified terminal disposition |
| Reconstruct historical result from current balance | Immutable receipt |
| Automatic replay after lossy restore | Reconcile independent history first |
| Provider key expired, generate replacement | Verify or escalate original reference |
| Refund treated as rollback | New authorized linked compensating operation |
| Same-region health implies write authority | Independently verified fencing |
| Only sum ledger balances | Exact per-instruction/per-account reconciliation |
| Measure attempts as goodput | Unique correct commits and final outcomes |
| Log sensitive request keys/payloads widely | Scoped diagnostic access and redaction |
| Benchmark only warm successful paths | Duplicate storms, unknowns, partitions and recovery |

## 09 — Testing and validation

No knowledge assessment. These are engineering test cases; execution results remain to be recorded. For each test capture fixture/version, input manifest, expected invariant, actual result, logs and reconciliation evidence. Do not substitute mocked databases for concurrency proof.

| ID | Verification | Expected result |
|---|---|---|
| T01 | Same canonical fields | Same fingerprint |
| T02 | Reordered JSON fields | Same semantic identity |
| T03 | Changed amount | Different fingerprint, conflict after acceptance |
| T04 | Reversed direction | Different fingerprint |
| T05 | Duplicate JSON property | Reject before dispatch |
| T06 | Unknown field | Reject strict contract |
| T07 | Overflow amount | Reject before SQL effect |
| T08 | Empty UUID | Reject |
| T09 | Cross-tenant key reuse | Separate scope, no disclosure |
| T10 | Unauthorized receipt lookup | Deny without existence leakage |
| T11 | Unauthorized key occupation | No claim |
| T12 | First transfer | One receipt and exact posting pair |
| T13 | Sequential duplicate | Original receipt, no extra effect |
| T14 | Concurrent duplicate across nodes | One committed effect |
| T15 | Same key changed payload racing | At most one accepted payload |
| T16 | Different keys same payload | Separate legitimate instructions |
| T17 | Competing insufficient-funds transfers | No negative balance |
| T18 | Fault after debit | All local effects rolled back |
| T19 | Discard committed response | Same-key replay returns receipt |
| T20 | Receipt absent while command running | No false final failure |
| T21 | SQL deadlock victim | Bounded same-key recovery |
| T22 | SQL timeout after possible commit | Unknown, verify receipt |
| T23 | Stale epoch | No new financial effect |
| T24 | Gate disabled | Reject write |
| T25 | EF rowversion conflict | No stale state overwrite |
| T26 | Intent acceptance replay | Same provider reference |
| T27 | Pending payload conflict | Reject changed instruction |
| T28 | Worker lease expiry | Higher fence on reclaim |
| T29 | Old worker outcome | Rejected |
| T30 | Rail response lost | Original reference returns same result |
| T31 | Rail changed amount | Reject mismatch |
| T32 | Last claim crashes | Sweep to Review |
| T33 | Unknown provider | No release solely on timeout |
| T34 | Expired provider dedup window | No automatic unsafe resubmit |
| T35 | Relay crash before send | Pending event recoverable |
| T36 | Relay crash after send | Same EventId republished |
| T37 | Stale relay mark | Rejected |
| T38 | Consumer commit then ACK loss | No second view |
| T39 | Event ID changed payload | Quarantine conflict |
| T40 | New event ID same business action | No second local view |
| T41 | New event ID changed business payload | Reject |
| T42 | Broker duplicate window elapsed | Inbox still protects effect |
| T43 | Poison schema | DLQ with original identity |
| T44 | Redrive inside broker window | Stable business EventId preserved |
| T45 | Redis acquire timeout | No assumed ownership |
| T46 | Redis stale release | Cannot delete new owner's lock |
| T47 | Redis failover loses key | SQL invariant unchanged |
| T48 | Full jitter bounds | Delay within configured range |
| T49 | Equal jitter bounds | Half to full bound |
| T50 | Decorrelated cap | Delay never exceeds cap |
| T51 | Retry budget concurrent burst | Bounded permitted retries |
| T52 | Retry-After exceeds remaining deadline | No retry |
| T53 | Caller cancellation | No inference of remote rollback |
| T54 | Nested retry configuration | Detected by architecture policy |
| T55 | Duplicate storm | Bounded resource usage and one effect |
| T56 | Receipt lane under write overload | Recovery path separately budgeted |
| T57 | GC replay after body deletion | Tombstone prevents effect |
| T58 | GC pending operation | Not deleted |
| T59 | Restore omits receipt | Stop automatic replay and reconcile |
| T60 | Projection replay | No external effects |
| T61 | Exact ledger leg mismatch | Reconciliation detects discrepancy |
| T62 | Entire accepted transaction missing | Independent manifest detects absence |
| T63 | Tenant hot-key abuse | Bounded occupancy and fair admission |
| T64 | Telemetry scan | No sensitive payload or high-cardinality metrics |
| T65 | Old/new schema mixed replay | Canonicalization version preserved |
| T66 | Dependency restoration under backlog | Bounded catch-up, no duplicate effect |

### 9.1 Chaos experiment protocol

```mermaid
flowchart LR
 A[Define invariant and baseline] --> B[Select isolated fault]
 B --> C[Run bounded workload]
 C --> D{Safety or abort threshold breached?}
 D -->|Yes| E[Stop and preserve evidence]
 D -->|No| F[Restore dependencies]
 E --> G[Reconcile]
 F --> G
 G --> H[Record evidence and corrective action]
```

Run only in disposable environment with known rollback. Start with one fault, then correlated loss; do not mix uncontrolled changes. Define steady-state unique goodput and pending age, exact test manifest, maximum duration and restoration plan. Test dependency timeout, lost response after confirmed commit, worker pause beyond lease, duplicate broker delivery, Redis key loss and old-epoch request. For realistic network faults use a proxy on test endpoints; mere discarded response does not exercise actual transport behavior. Record p99 and retry amplification; stop if any duplicate financial effect, missing accepted obligation or unresolved age breaches limit. Restore dependencies, drain queues gradually and compare exact financial evidence. Use CI contract tests on every change; schedule destructive recovery tests in dedicated environment. Architecture tests enforce no cache dependency in domain/ledger, no unsafe automatic retries, and no direct cross-service writes. Validate reference links and package lockfiles as release tasks.

## 10 — Production readiness checklist

- [ ] Business operation identity defined separately from transport attempt.
- [ ] Scope includes trusted tenant and appropriate actor/operation boundary.
- [ ] Unique business identity constrained by authoritative storage.
- [ ] Client persists key before initial dispatch.
- [ ] Retry preserves key and semantic payload.
- [ ] Strict input validation and canonicalization version documented.
- [ ] Exact monetary representation, currency and direction bound.
- [ ] Duplicate JSON fields and ambiguous inputs rejected.
- [ ] Payload mismatch has distinct error contract.
- [ ] Key not treated as bearer authorization.
- [ ] Receipt lookup enforces same authorization policy.
- [ ] Cross-tenant isolation verified.
- [ ] Receipt and local effect commit atomically.
- [ ] Stable lock order and bounded lock waits measured.
- [ ] Concurrent duplicates tested on real SQL Server.
- [ ] Insufficient funds policy (sticky or reevaluable) explicit.
- [ ] Historical response reconstructed from immutable receipt only.
- [ ] Unknown outcome represented explicitly.
- [ ] Receipt absence never misclassified as definitive rollback.
- [ ] Durable Pending state precedes remote dispatch.
- [ ] Provider reference persisted and immutable.
- [ ] Provider idempotency horizon and finality contract verified.
- [ ] Lease/fence enforced by accepting resource.
- [ ] Stale workers cannot change terminal states.
- [ ] External calls outside local SQL transaction.
- [ ] Holds retained during unknown settlement.
- [ ] Governed compensation and refund identity documented.
- [ ] Outbox committed with business effect.
- [ ] Relay claim and marking fenced.
- [ ] Consumer inbox atomic with local effect.
- [ ] Consumer business key handles semantically duplicate events.
- [ ] Acknowledgement after commit.
- [ ] Offset progress contiguous where required.
- [ ] Schema/version compatibility tested against historical records.
- [ ] DLQ and redrive preserve original business identity.
- [ ] Retention covers retry, replay and DR horizons.
- [ ] Tombstones preserve uniqueness after receipt-body cleanup.
- [ ] Nonterminal obligations excluded from GC.
- [ ] Retry classification approved per operation.
- [ ] One retry owner and finite attempt count.
- [ ] Backoff, jitter and Retry-After behavior tested.
- [ ] Per-attempt and overall deadline enforced.
- [ ] Fleet retry budget accounts for deployment surge.
- [ ] Independent receipt/status lane provisioned.
- [ ] Redis only advisory; eviction and failover tested.
- [ ] Regional promotion requires external fencing and verified history.
- [ ] Recovery epoch non-regressing and not part of operation identity.
- [ ] Independent acceptance manifest survives restore.
- [ ] Exact posting and provider reconciliation automated.
- [ ] Logs redacted, metric labels bounded.
- [ ] Manual review has dual approval, evidence and audit trail.
- [ ] Chaos abort criteria and restoration procedures rehearsed.
- [ ] Benchmarks distinguish attempts and unique goodput.
- [ ] Package versions, environment and test evidence recorded.
- [ ] Release owners approve unresolved gaps and rollback policy.

## 11 — Architecture Decision Record (ADR-DS-012)

**Status:** proposed. **Context:** banking system spans HTTP clients, local SQL transactions, independent brokers, settlement providers and regional failover. Transport responses can be lost, messages redelivered and workers paused; retrying without business identity risks duplicate financial effects. Requirements: no duplicate accepted instruction effect, recover unknown outcomes, bounded resources, tenant isolation, independently verifiable financial history.

**Decision:** use tenant-scoped permanent business identity and exact versioned semantic payload binding; SQL unique constraints plus atomic receipt/ledger/outbox for local commands. For external workflows persist intent/reference and reservations, enforce fenced transitions, verify provider outcomes before capture/release. Use at-least-once delivery with transactional consumer inbox and unique business action keys. Retry only classified replay-safe operations under finite deadline and shared budget, with jitter and Retry-After. Redis suppression and broker duplicate windows are optional optimizations. Preserve tombstones and reconcile independent acceptance/provider evidence after failover. Never replay missing history automatically following lossy restoration.

**Alternatives:** Redis-only idempotency rejected for financial authority (eviction/failover); broker-only duplicate detection rejected (finite scope/window); global distributed transaction rejected for arbitrary HTTP providers (not supported enlistment); universal retry middleware rejected (cannot infer semantic safety); no retries at all rejected for known recoverable faults and explicit same-key contracts; full permanent response body retention not always necessary if durable tombstone and immutable receipt archive preserve contract.

**Consequences:** additional storage, index/lock contention, schema governance, durable workflow complexity and operational reconciliation; lower duplicate risk and explicit recovery semantics. Status lane and worker capacity need independent budgets. Terminal rejection policy must be product-specific. Production authentication, actor authorization, full accounting, external provider integration, independent recovery authority, real broker relay and automated durable scheduler remain work items.

**Acceptance gates:** all applicable checklist items satisfied, real-provider concurrency and fault tests pass, no duplicate financial effects, no missing accepted obligations at declared cutoff, bounded retry amplification, retention and recovery rehearsals approved. SLO thresholds set by workload owners based on measurements. **Rollback:** disable new acceptance or retry policy; retain all receipts, outbox/inbox and unresolved obligations. Do not delete identities or undo committed effects with application rollback. **Review triggers:** new provider, changed key retention, schema upgrade, regional topology change, observed duplicate or unknown outcome SLA breach.

Reusable ADR template: status/date/owners; context and constraints; invariant and identity contract; options and evidence; decision; consequences and failure modes; security/retention; rollout and rollback; measurable verification gates; operational ownership and review triggers.

## 12 — Official technical references

Selected HTTP, Azure Service Bus and .NET resilience references verified via current web research. Remaining official URLs are further-reading pointers, not individually checked in this turn. No claim that package versions or referenced APIs were compiled. Prefer version-specific documentation matching pinned packages.

1. [RFC 9110 — HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110.html)
2. [RFC 6585 — Additional HTTP Status Codes](https://www.rfc-editor.org/rfc/rfc6585)
3. [RFC 9457 — Problem Details](https://www.rfc-editor.org/rfc/rfc9457)
4. [RFC 8785 — JSON Canonicalization](https://www.rfc-editor.org/rfc/rfc8785)
5. [RFC 9562 — UUIDs](https://www.rfc-editor.org/rfc/rfc9562)
6. [W3C Trace Context](https://www.w3.org/TR/trace-context/)
7. [Microsoft — HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
8. [Microsoft — resilience introduction](https://learn.microsoft.com/en-us/dotnet/core/resilience/)
9. [Microsoft — HttpRetryStrategyOptions](https://learn.microsoft.com/en-us/dotnet/api/microsoft.extensions.http.resilience.httpretrystrategyoptions)
10. [Microsoft — IHttpClientFactory](https://learn.microsoft.com/en-us/dotnet/core/extensions/httpclient-factory)
11. [Microsoft — HttpClient guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines)
12. [Microsoft — Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
13. [Microsoft — Service Bus message loss and duplicates](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-message-loss-and-duplicates)
14. [Microsoft — Service Bus settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement)
15. [Microsoft — Service Bus dead-letter queues](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues)
16. [Microsoft — Service Bus transactions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-transactions)
17. [Microsoft — Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
18. [Microsoft — Circuit Breaker](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
19. [Microsoft — Bulkhead](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead)
20. [Microsoft — Compensating Transaction](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
21. [Microsoft — Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga)
22. [Microsoft — Async request-reply](https://learn.microsoft.com/en-us/azure/architecture/patterns/async-request-reply)
23. [Microsoft — EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
24. [Microsoft — EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
25. [Microsoft — EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
26. [Microsoft — SQL sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
27. [Microsoft — SQL unique constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/create-unique-constraints)
28. [Microsoft — SQL locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
29. [Microsoft — SQL table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table)
30. [Microsoft — SQL XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql)
31. [Microsoft — SQL rowversion](https://learn.microsoft.com/en-us/sql/t-sql/data-types/rowversion-transact-sql)
32. [Microsoft — SQL AG failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups)
33. [Microsoft — ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit)
34. [Microsoft — ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests)
35. [Microsoft — .NET TimeProvider](https://learn.microsoft.com/en-us/dotnet/api/system.timeprovider)
36. [Microsoft — JSON DOM](https://learn.microsoft.com/en-us/dotnet/standard/serialization/system-text-json/use-dom)
37. [Microsoft — OpenTelemetry .NET](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-with-otel)
38. [Redis — Distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/)
39. [Redis — Transactions](https://redis.io/docs/latest/develop/using-commands/transactions/)
40. [Redis — Lua scripting](https://redis.io/docs/latest/develop/programmability/eval-intro/)
41. [Redis — Replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
42. [Redis — Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
43. [Polly — Retry strategy](https://www.pollydocs.org/strategies/retry.html)
44. [Polly — Timeout strategy](https://www.pollydocs.org/strategies/timeout.html)
45. [Polly — Resilience pipelines](https://www.pollydocs.org/pipelines/index.html)
46. [RabbitMQ — Confirms and acknowledgements](https://www.rabbitmq.com/docs/confirms)
47. [Apache Kafka documentation](https://kafka.apache.org/documentation/)
48. [AWS Architecture Blog — Exponential Backoff and Jitter](https://aws.amazon.com/blogs/architecture/exponential-backoff-and-jitter/)
49. [AWS Builders Library — Making retries safe with idempotent APIs](https://aws.amazon.com/builders-library/making-retries-safe-with-idempotent-APIs/)
50. [Google SRE — Addressing cascading failures](https://sre.google/sre-book/addressing-cascading-failures/)
51. [OpenTelemetry semantic conventions](https://opentelemetry.io/docs/specs/semconv/)
52. [OWASP API Security](https://owasp.org/www-project-api-security/)
53. [Testcontainers for .NET — MSSQL](https://dotnet.testcontainers.org/modules/mssql/)
54. [xUnit documentation](https://xunit.net/)
55. [BenchmarkDotNet](https://benchmarkdotnet.org/)
56. [Grafana k6 — Constant arrival rate](https://grafana.com/docs/k6/latest/using-k6/scenarios/executors/constant-arrival-rate/)
57. [Stripe API — Idempotent requests (provider example, not universal contract)](https://docs.stripe.com/api/idempotent_requests)

---

End of Guide 12. Engineering verification, not knowledge assessment.
