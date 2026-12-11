# Distributed Messaging & Event-Driven Architecture Decision Guide

**Phase 03 — Distributed Systems Engineering Handbook | Guide 06 | ADR-DS-006**

Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis Streams, RabbitMQ, Apache Kafka, Azure Service Bus and Azure Event Hubs. Audience: senior backend engineers, architects, SREs and financial platform engineers. Status: proposed engineering standard, educational implementation, not a production certification. Package versions must be resolved against supported releases and locked before running the exercises. The core lab uses Service Bus as the broker adapter and two independently committed SQL databases; other broker examples are alternative exercises. No knowledge assessment.

Related guides: [Fundamentals](distributed-systems-fundamentals-decision-guide.md), [Network protocols](distributed-communication-network-protocols-decision-guide.md), [Replication](distributed-data-replication-consistency-decision-guide.md), [Consensus](distributed-consensus-coordination-decision-guide.md), [Saga](distributed-transactions-saga-patterns-decision-guide.md), [Backend reference architecture](backend-enterprise-reference-architecture-decision-guide.md), [Observability](backend-application-observability-decision-guide.md), [Testing](backend-software-testing-strategy-decision-guide.md).

## 01 — Core principles and mental models

### 1.1 Messaging is a transfer of responsibility

A synchronous request asks a peer for a result before proceeding; asynchronous messaging persists or transmits an instruction/fact and permits independent progress. It introduces a temporal boundary, not necessarily a new deployment boundary. A queue can live in a modular monolith; an async HTTP method is not a durable workflow. The producer must know precisely what constitutes acceptance; the consumer must know what constitutes completion. Broker persistence is not financial persistence. Assume duplicate, delayed, reordered or missing messages unless the protocol and deployment contract prove otherwise.

| Concept | Meaning | Banking example |
|---|---|---|
| Command | Intent addressed to an owner; may be refused | ReserveFunds |
| Domain event | Fact within a domain | FundsReserved |
| Integration event | Versioned committed fact exposed to other contexts | PaymentPosted.v1 |
| Notification | Hint that authoritative state changed | StatementUpdated |
| Event-carried state transfer | Sufficient versioned state to update a local read model | AccountDisplaySnapshot |
| Query | Request for information, not a financial mutation | GetReceipt |
| Queue | Work shared by competing consumers | GenerateStatement |
| Topic/subscription | Copies or filtered views for independent subscribers | PaymentPosted to reporting and fraud |
| Event stream | Retained ordered records within partitions | Transaction telemetry |
| Event sourcing | Events are the authoritative state history | Specialized ledger aggregate |

Domain events dispatched before commit are not automatically safe integration events. Event sourcing is not required for EDA. A broker is not automatically an event store: retention, compaction, administrative deletion and schema evolution can invalidate replay assumptions.

### 1.2 Four independent guarantees

| Boundary | Evidence | What it does not establish |
|---|---|---|
| Producer acceptance | SQL committed receipt and outbox | Broker delivery |
| Broker acceptance | Confirm or successful send result | Consumer transaction |
| Consumer completion | Inbox and effect committed | External settlement unless separately verified |
| Financial completion | Authoritative settlement receipt and reconciliation | Every downstream projection is fresh |

At-most-once means no redelivery within the defined mechanism, potentially losing work. At-least-once assumes recovery, retention and retries, permitting duplicates. Exactly-once must state the effect boundary, failure model, deduplication retention and transaction scope. Kafka transactions can atomically publish Kafka records and commit consumed Kafka offsets; they do not enlist arbitrary SQL writes or HTTP payments. An inbox plus local transaction can establish one committed effect per identity in that database, not universal exactly-once delivery.

### 1.3 Invariants first

For an internal SGD transfer of 12,500 minor units between balances 100,000 and 50,000: one accepted request identity, two exact signed postings (-12,500,+12,500), one immutable event, final balances 87,500 and 62,500. A duplicate delivery cannot change those values. A dashboard may lag; authorization may not use its stale balance. A settlement command to an external rail has a separate stable provider reference and unknown-outcome state. Never treat lost broker ACK as evidence of failure.

```mermaid
flowchart LR
 A[Payment API] --> T[Local SQL transaction]
 T --> R[Receipt and postings]
 T --> O[Outbox]
 O --> L[Relay]
 L --> B[Broker]
 B --> C[Consumer]
 C --> I[Inbox and projection transaction]
 I --> K[Acknowledge or checkpoint]
 R --> X[Independent reconciliation]
 I --> X
```

## 02 — Architecture and internal mechanisms

### 2.1 RabbitMQ: routing and work queues

AMQP 0-9-1 clients publish to an exchange, which routes using bindings. Direct exchanges match keys exactly; topic exchanges use dot-separated patterns with `*` matching one word and `#` matching zero or more; fanout ignores routing keys; headers exchanges use binding arguments. A queue is not an exchange. Consumers on one queue compete; independent subscribers need separate queues. Durable exchanges/queues and persistent messages are necessary but not sufficient for reliable publishing. Quorum queues replicate via Raft; confirms describe broker acceptance, not consumer progress. With mandatory publication, handle returned unroutable messages as failures even when a confirm is positive. Confirm and delivery tags are channel-scoped, not business identities. Acks after commit; nack/reject with requeue only for bounded retry. Prefetch limits outstanding deliveries, not application-wide CPU. Multiple consumers, requeue and priorities can reorder observed completion. Single active consumer reduces parallelism and still requires idempotency and sequence validation.

```mermaid
flowchart LR
 P[Publisher] --> E[Topic exchange bank.events]
 E -->|payment.posted| Q1[Reporting quorum queue]
 E -->|payment.*| Q2[Audit queue]
 Q1 --> C1[Consumer 1]
 Q1 --> C2[Consumer 2]
 Q2 --> C3[Audit consumer]
 Q1 --> D[Dead-letter exchange]
```

Classic queues and quorum queues have distinct durability and feature trade-offs. Inspect queue type, replication health, disk/memory alarms, connection/channel counts, ready versus unacked messages, confirm latency and redeliveries. At-least-once dead-lettering for quorum queues is configuration-dependent; do not assume DLX routing itself is lossless. Avoid unbounded immediate requeue loops. Use RabbitMQ.Client 7-style async APIs; older synchronous examples are not API-compatible.

### 2.2 Kafka: retained partition logs

A topic contains partitions; each partition is an ordered append log with offsets local to that partition. Producers choose a partition using key and partitioner. Brokers host leaders and follower replicas. The in-sync replica set, replication factor, `acks=all`, `min.insync.replicas` and election policy jointly determine durability and availability. `acks=all` waits for the current ISR under broker rules, not necessarily every configured replica. Idempotent producer sequencing prevents certain duplicate retries within its protocol scope. Producer restart with a new business identity remains a duplicate business operation. A transactional producer has a stable `transactional.id`, fencing older instances; consumers using read_committed omit aborted transactional records. Kafka transactions can atomically commit offsets and output records for consume-transform-produce within Kafka. External database work still needs an inbox or equivalent coordination.

```mermaid
flowchart TB
 P[Keyed producer] --> T[Topic]
 T --> P0[Partition 0 offsets 0..n]
 T --> P1[Partition 1 offsets 0..m]
 T --> P2[Partition 2 offsets 0..k]
 P0 --> G1[Group reporting worker A]
 P1 --> G1
 P2 --> G2[Group reporting worker B]
 P0 --> H[Independent audit group]
 P1 --> H
 P2 --> H
```

Consumer groups assign a partition to at most one active group member under the group protocol, but an old consumer can still finish external work after revocation. Guard external effects with durable identities and fencing if needed. Rebalances occur on membership, partition or metadata changes. Cooperative assignment reduces disruptive revocation; static membership can reduce churn but changes failure timing. Configure poll interval, heartbeat/session semantics for the actual client/group protocol, processing bounds and graceful revocation. Do not commit offsets beyond an unfinished earlier record. Committed offset is normally the next offset to read; lag = end offset minus committed offset (approximate record count, not necessarily exact after compaction). Offset gaps are normal. Never treat an offset as a global ordering token. Increasing partitions may remap keys and break historical per-key order unless migration is controlled.

Log segments are rolled, indexed and deleted by retention policy. Log compaction retains latest values by key eventually; tombstones permit deletes, but deletion retention and consumer lag affect reconstruction. Compaction is not deduplication of side effects nor an immutable audit archive. Use separate immutable storage where legally required. Stream processing uses event time, processing time, watermarks, windows, joins, state stores and changelogs; late arrivals require a correction policy, not silent loss.

### 2.3 Azure Service Bus: brokered commands and events

Queues and topics/subscriptions support PeekLock (lock, process, Complete), ReceiveAndDelete (loss possible), Abandon, DeadLetter and defer. Lock expiration, network faults or settlement failure permit redelivery. Renewal is bounded, not a guarantee of exclusive execution. Sessions provide ordered session reception with exclusive session lock, subject to settlement, expiry and application concurrency. Use one active handler per session where completion order matters. Session ID is a grouping key, not a global ordering token. Duplicate detection compares MessageId within a configured window (partition-aware identity rules apply); a successful duplicate send may be discarded, and consumer idempotency remains necessary. Scheduled enqueue supports delayed work, with a durable due-time contract and cancellation semantics. DLQs need explicit drain and investigation; never assume automatic recovery. Transactions cover supported broker operations, not arbitrary SQL changes. Use Azure.Messaging.ServiceBus rather than legacy SDKs. Prefer managed identity and sender/receiver roles scoped to resources. [Microsoft comparison](https://learn.microsoft.com/en-us/azure/event-grid/compare-messaging-services) and [duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection) are relevant.

### 2.4 Azure Event Hubs: partitioned ingestion

Event Hubs stores retained partition logs, supports multiple consumer groups and load-balanced processors with external checkpoint stores. Partition key provides a routing affinity; order is per partition. Checkpoint after successful durable effect; batch checkpoints trade additional replay against overhead. EventProcessorClient coordinates ownership and checkpointing through supported blob storage. A stale processor may still execute a SQL write; use idempotency. No queue-style per-message settlement or built-in Service Bus DLQ semantics; implement quarantine and checkpoint policy explicitly. Capture to object storage can support archive and replay but is not itself an atomic financial journal. Size by throughput/processing capacity, partition skew and retention. Event Hubs Kafka endpoint compatibility is not identical to all self-managed Kafka features; check current support before using transactions, compaction or admin APIs. Use Azure.Messaging.EventHubs and Azure.Messaging.EventHubs.Processor.

### 2.5 Redis Streams: lightweight retained streams

`XADD` appends an entry, `XGROUP CREATE` initializes a group, `XREADGROUP ... >` reads new entries and records them in the pending entries list (PEL), `XACK` removes pending status, not the record. `XPENDING` inspects pending entries; `XAUTOCLAIM` transfers idle pending entries and returns a scan cursor. An old owner can still run, so claim is not fencing. `XTRIM` and deletion can remove records before slow consumers recover; policies are version-specific. Redis primary/replica asynchronous replication and persistence settings can lose acknowledged data on failover; `WAIT` is not consensus. Do not use a stream as the only authoritative financial record. Redis Pub/Sub has no durable replay and is different from Streams. Use stable event IDs in entry fields, not only stream IDs. [Redis Streams](https://redis.io/docs/latest/develop/data-types/streams/) and [XAUTOCLAIM](https://redis.io/docs/latest/commands/xautoclaim/) describe these behaviors.

### 2.6 Transactional outbox, inbox and failure windows

The producer commits business state and immutable event in the same local transaction. A relay claims pending events, publishes and marks confirmed only after broker acceptance. A crash between publish and mark causes duplicates, deliberately preferred to silent loss. A consumer atomically records the event identity and applies the effect, then ACKs. A crash between commit and ACK causes harmless replay. Separate per-consumer inbox namespaces; use stable event identity and canonical payload fingerprint to detect identity reuse with different content. Keep deduplication evidence for the complete replay/DR horizon or use a permanent business unique key. Purging inbox earlier than replay retention reintroduces effects.

```mermaid
sequenceDiagram
 participant P as Producer SQL
 participant R as Relay
 participant B as Broker
 participant C as Consumer SQL
 P->>P: Commit receipt, postings, outbox
 R->>P: Claim with increasing fence
 R->>B: Publish stable event ID
 B-->>R: Confirm
 Note over R: Crash before mark sent
 R->>B: Republish same ID after lease expiry
 B->>C: Deliver
 C->>C: Commit inbox and projection
 Note over C: Crash before ACK
 B->>C: Redeliver
 C->>C: Verify existing inbox; no second effect
 C-->>B: ACK
```

Outbox polling must handle expired claims, leases, bounded batches, backoff and a terminal review state. A fence on MarkSent prevents stale owners altering relay state; it cannot prevent a stale owner from publishing after its lease expires. Consumers must handle that duplicate. CDC can read committed changes from transaction logs; monitor capture lag, retention cleanup, offsets/LSNs and gap detection. Prefer capturing an explicit outbox table to deriving business semantics from arbitrary row changes. SQL Server CDC requires supported configuration and capture/cleanup jobs (deployment-specific); change tracking is not a full change history. Never advance a watermark before effects are durable. Preserve an archive or rebuild procedure before CDC cleanup removes required history.

### 2.7 Ordering, causality and stream processing

Ordering dimensions: publication order, broker append order, delivery order, completion order and business causal order. Each needs an explicit scope. Choose stable partition/session key by aggregate or tenant only after measuring skew. Per-aggregate version numbers detect gaps and stale updates. An absolute state snapshot can supersede an earlier version under a documented contract; a delta cannot be skipped safely. For a financial projection of signed deltas, either make commutative application independently idempotent or enforce contiguous sequence with a durable pending buffer. Never advance a high-water mark past an unprocessed hole. Multi-account transfers span two aggregate keys; a single payment event can be atomic in the destination SQL transaction without claiming universal per-account stream order. Cross-partition joins require window and late-data policies. A watermark estimates completeness under assumptions; it is not a legal settlement cutoff.

### 2.8 Schema evolution and event contracts

Use an envelope: eventId, type, schemaVersion, tenantId, aggregateId, aggregateVersion (where needed), occurredAtUtc, correlationId, causationId, payload, contentType. A trace ID is not an event ID. W3C trace context may travel in message properties; avoid sensitive baggage. Event ID stays stable across delivery attempts, redrive and replication. Business correction uses a new event ID and references original. Do not reuse IDs with altered payload.

| Format | Strength | Pitfall |
|---|---|---|
| JSON | Human-readable, broad tooling | Ambiguous numeric handling, optional fields, large payloads |
| Avro | Schema-aware binary encoding and reader/writer resolution | Requires schema availability and compatibility policy |
| Protocol Buffers | Compact tagged fields and generated types | Reused field numbers or incompatible type changes |

Backward compatibility: new reader handles old records. Forward compatibility: old reader handles new records. Full: both; transitive: against all retained versions, not only latest. Adding optional JSON fields is often compatible if readers tolerate unknowns; adding a required field or narrowing numeric semantics is breaking. Avro reader defaults fill missing writer fields; defaults do not mean fields are absent from encoded writer records. Protobuf reserve removed field numbers and names; don't repurpose tags. JSON schema registry policy depends on dialect and compatibility checker; Avro/Protobuf rules are not interchangeable. Test real historical payloads, unknown fields, malformed messages, decimals and timestamp precision. Store money as integer minor units plus currency; no floating point. Schema registry IDs and compatibility mode are infrastructure-specific; producer validates before publish, consumer validates before effect. Deploy expand-reader before writer, retain old readers during rolling upgrade, quarantine unsupported major versions rather than infinite retry.

```mermaid
flowchart LR
 V1[Producer v1] --> Q[Retained events]
 V2[Producer v2 adds optional field] --> Q
 Q --> R1[Old reader tolerates addition]
 Q --> R2[New reader supplies default]
 Q --> U[Unsupported major version quarantine]
```

### 2.9 Retry, poison, dead-letter, replay and redrive

Classify transient (temporary unavailable DB), permanent (invalid contract), business rejection (valid command denied), and unknown (timeout after possible commit). Retrying a command requires durable identity. Use exponential backoff with jitter, bounded attempts and age, retry budget per dependency. Delayed messages, retry topics or scheduler tables trade ordering for progress; strict order may require pausing a partition/session and resolving a poison event. DLQ envelope includes original ID, source position, failure code, attempt count and first/last timestamps; redact sensitive body and restrict access. Move to durable quarantine before ACK if broker cannot provide suitable atomic dead-letter semantics. Redrive same event ID after remediation; if transport duplicate detection would suppress it, use a fresh transport ID while retaining original business event ID and auditing the mapping. Replay into a new projection generation or isolated consumer namespace, never blindly rerun external money-moving handlers. Retention is not a substitute for verified archive and restore. A replay must preserve original event semantics, not current mutable policy.

```mermaid
stateDiagram-v2
 [*] --> Pending
 Pending --> Claimed
 Claimed --> Published: broker acceptance
 Claimed --> Pending: lease expiry or transient failure
 Claimed --> Review: exhausted budget
 Review --> Pending: governed redrive
 Published --> [*]
```

## 03 — Capability comparison matrices

| Capability | RabbitMQ | Kafka | Service Bus | Event Hubs | Redis Streams |
|---|---|---|---|---|---|
| Main abstraction | Routed queue | Partition log | Queue/topic | Partition log | Retained stream |
| Competing consumers | Queue | Group partition assignment | Queue/subscription | Group processor ownership | Group PEL |
| Fan-out | Bound queues | Independent groups | Subscriptions | Groups | Groups |
| Replay | Queue-dependent; streams separate | Retention | DLQ/archive or separate store | Retention/Capture | Retained entries |
| Ordering scope | Queue delivery, qualified | Partition | Session, qualified | Partition | Stream IDs, qualified |
| Ack | Manual delivery ACK | Offset commit | Complete | Checkpoint | XACK |
| Producer reliability | Confirms + returns | acks/ISR/idempotence | Send result + optional dedup | Send result | XADD response, persistence caveats |
| Dead letter | DLX/config | Application topics | Built-in DLQ | Application quarantine | Application stream |
| Delay | TTL/DLX or supported feature | App scheduler/retry topic | Scheduled enqueue | App scheduler | App scheduler |
| Strong candidate | Work routing | Durable replay/streaming | Managed enterprise commands | Managed ingestion | Lightweight derived workflows |

| Pattern | Benefit | Cost | Reject when |
|---|---|---|---|
| Outbox poll | Simple atomic intent | DB polling and retention | Broker-only event not linked to SQL state |
| CDC outbox | Lower polling load | Connector/LSN operations | Cannot guarantee capture history |
| Inbox | Atomic dedup/effect | Storage and retention | Effect cannot share transaction; use provider identity instead |
| Event-carried state | Reduced synchronous coupling | Staleness, PII duplication | Source must authorize in real time |
| Claim-check | Large body in controlled store | Object lifetime and auth | Cannot ensure immutable object and retention |
| Saga | Cross-service workflow | Recovery complexity | Single local transaction suffices |
| Compaction | Rebuild latest keyed state | Lost intermediate history | Immutable audit required |
| Batch | Better amortization | Latency/replay window | Single-record deadline too tight |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A{Need immediate authoritative answer?} -->|Yes| B[REST or gRPC plus durable identity]
 A -->|No| C{Retained history and independent replay?}
 C -->|Yes| D{Managed Azure ingestion?}
 D -->|Yes| E[Event Hubs]
 D -->|No| F[Kafka or equivalent stream]
 C -->|No| G{Managed enterprise commands?}
 G -->|Yes| H[Service Bus]
 G -->|No| I{Rich routing and queue controls?}
 I -->|Yes| J[RabbitMQ]
 I -->|No| K[Evaluate Redis Streams for derived workload]
```

Decision procedure: start with the business obligation and maximum acceptable loss, duplicate effects and freshness. Identify owner and transactional boundary. Decide if the consumer needs a retained history or merely pending work. Select ordering scope and key. Estimate capacity and hot partitions. Choose broker based on deployment skills, managed availability, security and recovery, not benchmark rankings alone. Specify what each ACK means, how unknown outcomes are verified, who owns DLQ and archive, and how schemas evolve. If an invariant spans services, revisit the boundary or use Saga reservations; a message bus cannot repair a broken invariant. Use independent broker subscriptions for reporting, fraud and notifications; failure of one should not block the others unless the business contract explicitly requires it.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment and reference structure

Use disposable developer infrastructure; never execute destructive scripts against production. SQL Server 2022 Developer edition on supported x64 host, Redis 7+ or approved version, an isolated Service Bus namespace with queue `payments` and duplicate detection optional (use disabled or expired window for duplicate tests), and .NET 10 SDK. Apple Silicon may require a supported remote x64 SQL host. Azure resources incur charges; use a disposable subscription/resource group and delete after exercises. Local connection strings may use development certificate trust only. Pin exact compatible SDK versions after restore; commands below intentionally do not claim tested versions.

```text
MessagingLab/
  Producer/           ASP.NET Core + SqlClient
  Relay/              SQL lease + ServiceBusSender
  Consumer/           ServiceBusProcessor + SQL inbox
  Contracts/          envelope and validation
  Tests/              xUnit and real-provider fixtures
  db/source.sql
  db/consumer.sql
  db/reconcile.sql
  load/read.js
```

```bash
dotnet new sln -n MessagingLab
dotnet new web -n Producer -f net10.0
dotnet new worker -n Relay -f net10.0
dotnet new worker -n Consumer -f net10.0
dotnet new classlib -n Contracts -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Producer Relay Consumer Contracts Tests
# Add package references in relevant projects; lock resolved versions.
dotnet add Producer package Microsoft.Data.SqlClient
dotnet add Producer package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Relay package Microsoft.Data.SqlClient
dotnet add Relay package Azure.Messaging.ServiceBus
dotnet add Relay package Azure.Identity
dotnet add Consumer package Microsoft.Data.SqlClient
dotnet add Consumer package Azure.Messaging.ServiceBus
dotnet add Consumer package Azure.Identity
dotnet add Tests package Testcontainers.MsSql
```

The code blocks are reference source to assemble, not a generated repository. Shared records are placed in Contracts and referenced with `dotnet add <project> reference Contracts`. Hosts configure `SourceSql`, `ConsumerSql`, `ServiceBusNamespace` through configuration or secrets; managed identity in Azure. No production identity mapping is implemented in the loopback-only API. Broker permissions and TLS must be provisioned separately. Each SQL script assumes an empty lab database. Separate databases model independent transactions even on one dev instance; production may use separate servers.

### Lab B — Atomic financial producer (source.sql)

The source uses integer minor units, SGD only, tenant 1 with two synthetic accounts. Request identity is tenant scoped; production also checks actor entitlement and canonical request fingerprint. Serialize receipt checks using a transaction-owned application lock per request; acquire account locks in numeric order. Avoid ambient/implicit transactions. A successful transaction creates exactly one immutable payload; never reconstruct from mutable source data after commit. Use a non-null server-generated event ID. SQL exceptions must be mapped only after classifying known rejection versus unknown transport outcome.

```sql
CREATE DATABASE MessagingDecisionLab;
GO
USE MessagingDecisionLab;
GO
ALTER DATABASE MessagingDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 Balance bigint NOT NULL CHECK(Balance>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
INSERT dbo.Account VALUES(1,1,100000),(1,2,50000);
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 Amount bigint NOT NULL CHECK(Amount>0), EventId uniqueidentifier NOT NULL UNIQUE,
 OccurredAt datetime2(7) NOT NULL,
 PRIMARY KEY(TenantId,RequestId), CHECK(SourceId<>DestinationId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Leg tinyint NOT NULL CHECK(Leg IN(1,2)), AccountId int NOT NULL,
 Delta bigint NOT NULL CHECK(Delta<>0), PRIMARY KEY(TenantId,RequestId,Leg),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt,
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account);
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 Payload nvarchar(max) NOT NULL CHECK(ISJSON(Payload)=1),
 CreatedAt datetime2(7) NOT NULL, State varchar(12) NOT NULL DEFAULT 'Pending'
 CHECK(State IN('Pending','Claimed','Published','Review')),
 DueAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 Owner uniqueidentifier NULL, Fence bigint NOT NULL DEFAULT 0,
 LeaseUntil datetime2(7) NULL, Attempts int NOT NULL DEFAULT 0,
 PublishedAt datetime2(7) NULL, LastError varchar(64) NULL,
 FOREIGN KEY(EventId) REFERENCES dbo.Receipt(EventId));
CREATE INDEX IX_Outbox_Due ON dbo.Outbox(State,DueAt,CreatedAt,EventId);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int, @RequestId uniqueidentifier, @SourceId int,
 @DestinationId int, @Amount bigint, @InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction ownership',1;
 IF @TenantId IS NULL OR @RequestId IS NULL OR @SourceId IS NULL OR
 @DestinationId IS NULL OR @Amount IS NULL OR @Amount<=0 OR @Amount>1000000000
 OR @SourceId=@DestinationId THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lockResult int, @resource nvarchar(255)=CONCAT('payment:',@TenantId,':',@RequestId);
  EXEC @lockResult=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',
       @LockOwner='Transaction',@LockTimeout=5000;
  IF @lockResult<0 THROW 51002,'Request lock unavailable',1;
  DECLARE @event uniqueidentifier,@oldS int,@oldD int,@oldA bigint;
  SELECT @event=EventId,@oldS=SourceId,@oldD=DestinationId,@oldA=Amount
  FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @event IS NOT NULL
  BEGIN
   IF @oldS<>@SourceId OR @oldD<>@DestinationId OR @oldA<>@Amount
     THROW 51003,'Request identity conflict',1;
   COMMIT; SELECT @event AS EventId; RETURN;
  END;
  DECLARE @lo int=IIF(@SourceId<@DestinationId,@SourceId,@DestinationId),
          @hi int=IIF(@SourceId<@DestinationId,@DestinationId,@SourceId),@b bigint;
  SELECT @b=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@lo;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  SELECT @b=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@hi;
  IF @@ROWCOUNT<>1 THROW 51004,'Account unavailable',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount WHERE TenantId=@TenantId AND AccountId=@SourceId AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51006,'Lab fault',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  SET @event=NEWID(); DECLARE @now datetime2(7)=SYSUTCDATETIME();
  INSERT dbo.Receipt VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@Amount,@event,@now);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@Amount),(@TenantId,@RequestId,2,@DestinationId,@Amount);
  DECLARE @json nvarchar(max)=(SELECT @event AS eventId,'payment.posted' AS eventType,
    1 AS schemaVersion,@TenantId AS tenantId,@RequestId AS requestId,
    @SourceId AS sourceId,@DestinationId AS destinationId,@Amount AS amountMinor,
    'SGD' AS currency,CONCAT(CONVERT(varchar(33),@now,126),'Z') AS occurredAtUtc
    FOR JSON PATH,WITHOUT_ARRAY_WRAPPER);
  INSERT dbo.Outbox(EventId,Payload,CreatedAt) VALUES(@event,@json,@now);
  COMMIT; SELECT @event AS EventId;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

SQL locking is not a substitute for authorization. In production revoke direct table writes from application principals, grant execution only, separate relay privileges, use tenant foreign keys, validate currency and business account policy. Do not expose fault injection as an HTTP input. Rejected requests in this lab are reevaluated on retry; only committed requests have receipts. Persist stable rejection if business semantics require that instead.

### Lab C — Durable outbox lease and relay

Claim with `UPDLOCK,READPAST,READCOMMITTEDLOCK` for a locking read even with RCSI; page locks can still block. One claim per procedure simplifies the example. Fence increments per claim. Limit attempts; expired claims at budget move to review. `Published` means accepted by configured broker, not consumed. SQL server clock is authoritative for lease scheduling in this database; wall-clock steps affect liveness, fences protect obsolete state transitions. Production index design must be measured for the OR predicates and backlog.

```sql
CREATE OR ALTER PROCEDURE dbo.ClaimEvent @Owner uniqueidentifier AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 DECLARE @now datetime2(7)=SYSUTCDATETIME();
 UPDATE dbo.Outbox SET State='Review',Owner=NULL,LeaseUntil=NULL,LastError='BudgetExhausted'
 WHERE Attempts>=10 AND ((State='Pending' AND DueAt<=@now) OR (State='Claimed' AND LeaseUntil<=@now));
 ;WITH c AS (SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE Attempts<10 AND ((State='Pending' AND DueAt<=@now) OR
 (State='Claimed' AND LeaseUntil<=@now)) ORDER BY CreatedAt,EventId)
 UPDATE c SET State='Claimed',Owner=@Owner,Fence=Fence+1,Attempts=Attempts+1,
 LeaseUntil=DATEADD(second,60,@now)
 OUTPUT inserted.EventId,inserted.Payload,inserted.Fence,inserted.Attempts;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkPublished @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET State='Published',PublishedAt=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND Owner=@Owner AND Fence=@Fence AND State='Claimed' AND LeaseUntil>SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Changed;
END;
GO
CREATE OR ALTER PROCEDURE dbo.DeferEvent @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@DelaySeconds int AS
BEGIN
 SET NOCOUNT ON;
 IF @DelaySeconds NOT BETWEEN 1 AND 900 THROW 51007,'Invalid delay',1;
 UPDATE dbo.Outbox SET State=CASE WHEN Attempts>=10 THEN 'Review' ELSE 'Pending' END,
 DueAt=DATEADD(second,@DelaySeconds,SYSUTCDATETIME()),Owner=NULL,LeaseUntil=NULL,LastError='SendUncertain'
 WHERE EventId=@EventId AND Owner=@Owner AND Fence=@Fence AND State='Claimed' AND LeaseUntil>SYSUTCDATETIME();
END;
GO
```

C# relay core (place in Relay; use a single long-lived ServiceBusClient and sender). SqlClient helpers below are reused by the consumer and producer; place in Contracts with SqlClient package or a shared infrastructure project. Explicit parameter types recommended; helper uses AddWithValue only for fixed known parameter types in these procedures, not arbitrary indexed SQL queries. Production use typed lengths for text. The sender is deliberately not called inside a SQL transaction. Service Bus SDK retry budget plus outer relay attempts must be coordinated.

```csharp
using Microsoft.Data.SqlClient;
using System.Data;
public static class Db
{
 public static SqlCommand Proc(SqlConnection c,string name,params (string Name,object Value)[] args)
 {
  var cmd=c.CreateCommand(); cmd.CommandType=CommandType.StoredProcedure;
  cmd.CommandText=name; cmd.CommandTimeout=10;
  foreach(var (n,v) in args) cmd.Parameters.AddWithValue(n,v);
  return cmd;
 }
 public static async Task Execute(string cs,string name,CancellationToken ct,params (string,object)[] args)
 {
  await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
  await using var cmd=Proc(c,name,args); await cmd.ExecuteNonQueryAsync(ct);
 }
}
```

```csharp
using Azure.Messaging.ServiceBus;
using Microsoft.Data.SqlClient;
public sealed record Claim(Guid Id,string Payload,long Fence,int Attempts);
public sealed class RelayLoop(string cs,ServiceBusSender sender,ILogger<RelayLoop> log):BackgroundService
{
 private readonly Guid owner=Guid.NewGuid();
 private async Task<Claim?> ClaimAsync(CancellationToken ct)
 {
  await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
  await using var cmd=Db.Proc(c,"dbo.ClaimEvent",("@Owner",owner));
  await using var r=await cmd.ExecuteReaderAsync(ct);
  return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetString(1),r.GetInt64(2),r.GetInt32(3)):null;
 }
 protected override async Task ExecuteAsync(CancellationToken stoppingToken)
 {
  while(!stoppingToken.IsCancellationRequested)
  {
   try
   {
    var claim=await ClaimAsync(stoppingToken);
    if(claim is null){await Task.Delay(250,stoppingToken);continue;}
    try
    {
     using var deadline=CancellationTokenSource.CreateLinkedTokenSource(stoppingToken);
     deadline.CancelAfter(TimeSpan.FromSeconds(20));
     var msg=new ServiceBusMessage(claim.Payload){MessageId=claim.Id.ToString("D"),
       Subject="payment.posted",ContentType="application/json"};
     await sender.SendMessageAsync(msg,deadline.Token);
     await Db.Execute(cs,"dbo.MarkPublished",stoppingToken,("@EventId",claim.Id),
        ("@Owner",owner),("@Fence",claim.Fence));
    }
    catch(Exception ex) when(!stoppingToken.IsCancellationRequested)
    {
     log.LogWarning("Publish outcome uncertain. Attempt {Attempt}, error {Kind}",claim.Attempts,ex.GetType().Name);
     int delay=Math.Min(900,(1<<Math.Min(claim.Attempts,8))+Random.Shared.Next(1,10));
     await Db.Execute(cs,"dbo.DeferEvent",stoppingToken,("@EventId",claim.Id),
        ("@Owner",owner),("@Fence",claim.Fence),("@DelaySeconds",delay));
    }
   }
   catch(Exception ex) when(!stoppingToken.IsCancellationRequested)
   {log.LogWarning("Relay iteration failed: {Kind}",ex.GetType().Name);await Task.Delay(1000,stoppingToken);}
  }
 }
}
```

Wire worker in Program: `Host.CreateApplicationBuilder(args)`, `new ServiceBusClient(namespaceFqdn,new DefaultAzureCredential(),new ServiceBusClientOptions { RetryOptions = new ServiceBusRetryOptions { MaxRetries=1, TryTimeout=TimeSpan.FromSeconds(8) } })`, register client/sender via DI factories (host owns disposal), register `RelayLoop` via `AddHostedService` factory using configuration and logger. `await builder.Build().RunAsync()`. Use a separate namespace for disaster exercises. Check MarkPublished return in production for stale claim metrics; this teaching adapter ignores it and permits later duplicate publication. A claim may expire during send; inbox handles that. Add relay heartbeat, oldest pending age and review queue alerting. The code is intentionally sequential per worker; scale with independent owners and measure contention.

### Lab D — Atomic consumer inbox (consumer.sql)

Consumer database independently commits a derived payment projection. Store canonical received JSON hash using SQL UTF-16 conversion consistently in this lab; production define byte-level canonical encoding or retain original bytes. Different formatting with the same ID is flagged by design (relay sends immutable payload). Hash checks identity consistency, not authenticity. Validate typed payload and schema before executing the procedure; SQL independently validates numeric constraints. No external effects in this transaction. A unique event ID and unique business request catch duplicates even if a producer accidentally emits a second event ID. Do not silently accept a different ID for the same request.

```sql
CREATE DATABASE MessagingConsumerLab;
GO
USE MessagingConsumerLab;
GO
CREATE TABLE dbo.Inbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY, PayloadHash binary(32) NOT NULL,
 ProcessedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.PaymentView(
 TenantId int NOT NULL,RequestId uniqueidentifier NOT NULL,
 EventId uniqueidentifier NOT NULL UNIQUE REFERENCES dbo.Inbox,
 SourceId int NOT NULL,DestinationId int NOT NULL,Amount bigint NOT NULL CHECK(Amount>0),
 Currency char(3) NOT NULL CHECK(Currency='SGD'),PRIMARY KEY(TenantId,RequestId),
 CHECK(SourceId<>DestinationId));
GO
CREATE OR ALTER PROCEDURE dbo.ApplyPayment @EventId uniqueidentifier,@Payload nvarchar(max)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 52000,'Transaction ownership',1;
 IF @EventId IS NULL OR @Payload IS NULL OR ISJSON(@Payload)<>1 THROW 52001,'Invalid event',1;
 DECLARE @id uniqueidentifier=TRY_CONVERT(uniqueidentifier,JSON_VALUE(@Payload,'$.eventId')),
 @t int=TRY_CONVERT(int,JSON_VALUE(@Payload,'$.tenantId')),
 @r uniqueidentifier=TRY_CONVERT(uniqueidentifier,JSON_VALUE(@Payload,'$.requestId')),
 @s int=TRY_CONVERT(int,JSON_VALUE(@Payload,'$.sourceId')),
 @d int=TRY_CONVERT(int,JSON_VALUE(@Payload,'$.destinationId')),
 @a bigint=TRY_CONVERT(bigint,JSON_VALUE(@Payload,'$.amountMinor')),
 @h binary(32)=HASHBYTES('SHA2_256',CONVERT(varbinary(max),@Payload));
 IF @id IS NULL OR @id<>@EventId OR @t IS NULL OR @r IS NULL OR @s IS NULL OR @d IS NULL OR
 @s=@d OR @a IS NULL OR @a<=0 OR @a>1000000000 OR
 COALESCE(JSON_VALUE(@Payload,'$.currency'),'')<>'SGD' OR
 COALESCE(JSON_VALUE(@Payload,'$.eventType'),'')<>'payment.posted' OR
 COALESCE(JSON_VALUE(@Payload,'$.schemaVersion'),'')<>'1' THROW 52001,'Invalid event',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @existing binary(32);
  SELECT @existing=PayloadHash FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId;
  IF @existing IS NOT NULL
  BEGIN
   IF @existing<>@h THROW 52002,'Event identity conflict',1;
   COMMIT; RETURN;
  END;
  INSERT dbo.Inbox(EventId,PayloadHash) VALUES(@EventId,@h);
  INSERT dbo.PaymentView VALUES(@t,@r,@EventId,@s,@d,@a,'SGD');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

C# contract and handler. System.Text.Json camelCase, strict required fields, bounded body size, no polymorphic arbitrary types. The lab assumes authenticated producer permissions and trusted broker; malicious input validation is not a substitute for authorization. Duplicate JSON property rejection and exact GUID string format enforcement should be added for untrusted sources. MessageId is transport metadata and must match event ID in this simple adapter; a governed redrive with a new transport ID requires an explicit adapter policy rather than blindly bypassing the check.

```csharp
using System.Text.Json;
public sealed record Posted(Guid EventId,string EventType,int SchemaVersion,int TenantId,
 Guid RequestId,int SourceId,int DestinationId,long AmountMinor,string Currency,DateTimeOffset OccurredAtUtc);
public static class Contract
{
 private static readonly JsonSerializerOptions Json=new(JsonSerializerDefaults.Web);
 public static Posted Parse(string body)
 {
  var e=JsonSerializer.Deserialize<Posted>(body,Json)??throw new JsonException("Missing event");
  if(e.EventId==Guid.Empty||e.RequestId==Guid.Empty||e.TenantId<=0||e.SourceId<=0||e.DestinationId<=0||
     e.SourceId==e.DestinationId||e.AmountMinor<=0||e.AmountMinor>1_000_000_000||
     e.Currency!="SGD"||e.EventType!="payment.posted"||e.SchemaVersion!=1||e.OccurredAtUtc==default)
   throw new JsonException("Invalid contract");
  return e;
 }
}
```

```csharp
using Azure.Messaging.ServiceBus;
using Microsoft.Data.SqlClient;
using System.Text.Json;
public static class PaymentHandler
{
 public static async Task Handle(ProcessMessageEventArgs args,string cs)
 {
  var ct=args.CancellationToken;
  try
  {
   if(args.Message.Body.ToMemory().Length>65536) throw new JsonException("Oversize");
   var body=args.Message.Body.ToString(); var e=Contract.Parse(body);
   if(!Guid.TryParse(args.Message.MessageId,out var id)||id!=e.EventId) throw new JsonException("Identity mismatch");
   await Db.Execute(cs,"dbo.ApplyPayment",ct,("@EventId",e.EventId),("@Payload",body));
  }
  catch(JsonException)
  {await args.DeadLetterMessageAsync(args.Message,"InvalidContract","Review contract",ct);return;}
  catch(SqlException ex) when(ex.Number is 52001 or 52002 or 2627 or 2601)
  {await args.DeadLetterMessageAsync(args.Message,"IdentityOrContractConflict","Review durable evidence",ct);return;}
  // Other failures escape: processor error handling/abandon and broker max delivery count.
  // Never complete before the SQL commit. Lock loss after commit is safe to replay.
  await args.CompleteMessageAsync(args.Message,ct);
 }
}
```

Configure `ServiceBusProcessorOptions { AutoCompleteMessages=false, MaxConcurrentCalls=4, PrefetchCount=8, MaxAutoLockRenewalDuration=TimeSpan.FromMinutes(2) }`, attach `ProcessMessageAsync += args => PaymentHandler.Handle(args, cs)` and sanitized `ProcessErrorAsync`, start/stop processing in a hosted service, dispose processor and client. Queue lock duration and MaxDeliveryCount must fit workload. Avoid tight abandon loops: production delay/retry budget, circuit breaking and dependency-aware pausing are required; this sample relies on broker delivery limit and operational review. SQL timeout after commit escapes and redelivery finds inbox. DLQ operations require authorization; alert on first poison, track age and reason.

### Lab E — ASP.NET Core acceptance API and EF Core read model

Use the same durable identity across retries. The API returns 201 with a receipt URL only after SQL confirms the committed result; 200 or 201 on replay is a documented lab contract (here always 200). A 503 is not evidence of rollback. Read the authoritative receipt rather than the lagging consumer projection to resolve uncertainty. Configure loopback binding only, no fault controls in API. Production requires validated Entra tokens, tenant and actor membership, maker-checker controls, per-resource authorization, bounded concurrency and auditing. The API below assumes the shared `Db` helper and `Microsoft.Data.SqlClient` reference.

```csharp
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
var builder=WebApplication.CreateBuilder(args);
builder.Services.AddProblemDetails();
var cs=builder.Configuration.GetConnectionString("SourceSql")??throw new InvalidOperationException("SourceSql required");
var readCs=builder.Configuration.GetConnectionString("ConsumerSql")??throw new InvalidOperationException("ConsumerSql required");
builder.Services.AddDbContext<ReadDb>(o=>o.UseSqlServer(readCs));
var app=builder.Build();
app.UseExceptionHandler();
app.MapPost("/payments/{requestId:guid}",async(Guid requestId,Transfer body,CancellationToken ct)=>
{
 if(requestId==Guid.Empty||body.SourceId<=0||body.DestinationId<=0||body.SourceId==body.DestinationId||body.AmountMinor<=0||body.AmountMinor>1_000_000_000)
  return Results.Problem(statusCode:400,title:"Invalid instruction");
 try
 {
  await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
  await using var cmd=Db.Proc(c,"dbo.PostTransfer",("@TenantId",1),("@RequestId",requestId),
    ("@SourceId",body.SourceId),("@DestinationId",body.DestinationId),("@Amount",body.AmountMinor));
  var id=(Guid)(await cmd.ExecuteScalarAsync(ct)??throw new InvalidOperationException("Missing receipt"));
  return Results.Ok(new{requestId,eventId=id,status="Posted",receipt=$"/receipts/{requestId}"});
 }
 catch(SqlException ex) when(ex.Number is 51001 or 51003 or 51004 or 51005)
 {return Results.Problem(statusCode:ex.Number==51003?409:422,title:"Instruction rejected");}
 catch(SqlException)
 {return Results.Problem(statusCode:503,title:"Outcome not established; verify original receipt or replay identical request");}
});
app.MapGet("/receipts/{requestId:guid}",async(Guid requestId,CancellationToken ct)=>
{
 await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
 await using var cmd=c.CreateCommand();cmd.CommandText="SELECT EventId,Amount FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@id";
 cmd.Parameters.Add("@id",System.Data.SqlDbType.UniqueIdentifier).Value=requestId;
 await using var r=await cmd.ExecuteReaderAsync(ct);
 return await r.ReadAsync(ct)?Results.Ok(new{requestId,eventId=r.GetGuid(0),amountMinor=r.GetInt64(1)}):Results.NotFound();
});
app.MapGet("/views/{requestId:guid}",async(Guid requestId,ReadDb db,CancellationToken ct)=>
{
 var row=await db.Payments.AsNoTracking().SingleOrDefaultAsync(x=>x.TenantId==1&&x.RequestId==requestId,ct);
 return row is null?Results.Accepted(value:new{status="Not observed in projection"}):Results.Ok(row);
});
app.Run();
public sealed record Transfer(int SourceId,int DestinationId,long AmountMinor);
public sealed class PaymentView
{
 public int TenantId{get;set;} public Guid RequestId{get;set;} public Guid EventId{get;set;}
 public int SourceId{get;set;} public int DestinationId{get;set;} public long Amount{get;set;}
 public string Currency{get;set;}="";
}
public sealed class ReadDb(DbContextOptions<ReadDb> options):DbContext(options)
{
 public DbSet<PaymentView> Payments=>Set<PaymentView>();
 protected override void OnModelCreating(ModelBuilder b)
 {b.Entity<PaymentView>().ToTable("PaymentView","dbo").HasKey(x=>new{x.TenantId,x.RequestId});}
}
public partial class Program{}
```

Run `dotnet run --project Producer --urls http://127.0.0.1:5080`. Set configuration `ConnectionStrings__SourceSql`, `ConnectionStrings__ConsumerSql`. Start relay and consumer with their respective host configuration. Use a unique GUID for every independent test. The following requests use one stable ID deliberately.

```bash
id=aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa
curl -i -X POST http://127.0.0.1:5080/payments/$id -H 'Content-Type: application/json' -d '{"sourceId":1,"destinationId":2,"amountMinor":12500}'
curl -i http://127.0.0.1:5080/receipts/$id
curl -i http://127.0.0.1:5080/views/$id
```

Expected: same receipt after replay, view may return 202 until applied. Receipt 404 means not observed at this read, not proof that an in-flight transaction cannot commit. A client must not mint another ID to recover. The 202 projection endpoint is a lab simplification; production distinguish non-existent, forbidden, pending and terminal outcomes according to disclosure policy. EF Core mapping is read-only by convention here; grant SELECT only. For EF-based producer alternative, add domain entity and outbox entity to one tracked context and `SaveChangesAsync`; if using multiple saves, explicit transaction with execution strategy and verified ambiguous-commit recovery. Do not mix EF transaction ownership with the procedure's explicit transaction.

### Lab F — Broker-specific alternative adapters and experiments

Run alternatives independently, not all against the same production consumer. Use distinct subscription/inbox databases or reset disposable fixtures. Versions, images, CLI paths and broker topology need validation for your deployment. The samples intentionally focus on transport semantics; wire the same immutable source payload and SQL ApplyPayment adapter. No actual cloud deployment is performed here.

**RabbitMQ (RabbitMQ.Client 7.x API shape).** Provision topic exchange `bank.events`, quorum queue `reporting`, binding `payment.posted`; enable confirm tracking and mandatory publishing. Use a dedicated channel per publishing loop (no concurrent unsafe channel usage). On consumer, manually ack after SQL. Example calls, inside an already opened connection and configured topology:

```csharp
// Add RabbitMQ.Client package in a separate adapter project.
using RabbitMQ.Client;
using RabbitMQ.Client.Events;
var opts=new CreateChannelOptions(publisherConfirmationsEnabled:true,publisherConfirmationTrackingEnabled:true);
await using var pub=await connection.CreateChannelAsync(opts);
var properties=new BasicProperties{MessageId=eventId.ToString("D"),ContentType="application/json",Persistent=true};
await pub.BasicPublishAsync("bank.events","payment.posted",mandatory:true,basicProperties:properties,body:bodyBytes);
// Handle publish exceptions, including nack/return with confirmation tracking; do not mark sent on ambiguity.
await using var sub=await connection.CreateChannelAsync();
await sub.BasicQosAsync(0,16,false);
var consumer=new AsyncEventingBasicConsumer(sub);
consumer.ReceivedAsync+=async(_,ea)=>
{
 // Copy body within callback; library owns receive buffer lifetime.
 var body=System.Text.Encoding.UTF8.GetString(ea.Body.Span);
 // For brevity, validate identity via shared Contract and handle poison separately.
 var e=Contract.Parse(body);
 await Db.Execute(consumerCs,"dbo.ApplyPayment",CancellationToken.None,("@EventId",e.EventId),("@Payload",body));
 await sub.BasicAckAsync(ea.DeliveryTag,false);
};
await sub.BasicConsumeAsync("reporting",autoAck:false,consumer);
// Keep channel and connection alive until shutdown; drain in-flight callbacks.
```

This callback skeleton omits failure handling; production catch poison and reject without requeue to a verified DLX, classify transient faults, pause intake or delayed retry, close channel on unknown ACK. Verify MessageId against envelope as in core handler. Never use unlimited requeue. Experiment: stop consumer after SQL commit but before ACK, restart, inspect `messages_unacknowledged` and redelivery; query one inbox row. Publish to unmatched route and verify outbox not marked. Quorum tests require at least three independent brokers; one container demonstrates API behavior, not HA.

**Kafka (Confluent.Kafka alternative).** Create topic `payment-posted` with three partitions in a test cluster; for durability experiments use three brokers, replication factor 3 and min ISR 2. A single broker is insufficient for these tests. Key by payment ID here because the projection stores one immutable receipt, not sequential account deltas. For account aggregates select account key and carry version; transfers spanning two accounts need explicit handling. Producer:

```csharp
using Confluent.Kafka;
using var producer=new ProducerBuilder<string,string>(new ProducerConfig{
 BootstrapServers=bootstrap,EnableIdempotence=true,Acks=Acks.All
}).Build();
var result=await producer.ProduceAsync("payment-posted",new Message<string,string>{Key=requestId.ToString(),Value=payload},ct);
// Check delivery result; mark SQL outbox only on configured success.
```

Consumer (sequential processing; stop or quarantine safely on error, no skipping offsets):

```csharp
using var c=new ConsumerBuilder<string,string>(new ConsumerConfig{
 BootstrapServers=bootstrap,GroupId="reporting-v1",EnableAutoCommit=false,
 EnableAutoOffsetStore=false,AutoOffsetReset=AutoOffsetReset.Earliest,IsolationLevel=IsolationLevel.ReadCommitted
}).Build();
c.Subscribe("payment-posted");
try{
 while(!ct.IsCancellationRequested){
  var record=c.Consume(ct);var e=Contract.Parse(record.Message.Value);
  await Db.Execute(consumerCs,"dbo.ApplyPayment",ct,("@EventId",e.EventId),("@Payload",record.Message.Value));
  c.Commit(record); // commits next offset for this record
 }
}finally{c.Close();}
```

If SQL commit succeeds and offset commit fails during rebalance, replay is safe. Keep processing below max poll interval, avoid blocking poll with unbounded work, and preserve per-partition completion order. For Kafka-only consume-transform-produce, initialize transactional producer with stable transactional ID, begin transaction, publish records, send offsets to transaction with group metadata, commit transaction; abort on abortable failure and handle fencing/fatal errors. Use read_committed downstream. Do not include SQL in the claim of Kafka exactly-once semantics. Exercise: start two group members then add third, observe assignment and lag; stop one after SQL commit; verify no second effect. Use separate groups for audit and reporting. Poison policy: persist quarantine first, then commit contiguous offset; if financial ordering depends on missing message, stop and resolve instead.

**Event Hubs.** Create test hub, consumer group, storage container for checkpoint/ownership. Use `EventHubProducerClient` with managed identity; construct batch with `CreateBatchAsync(new CreateBatchOptions{PartitionKey=key})`; `TryAdd(new EventData(BinaryData.FromString(payload)))`, reject oversized single events, send batch and mark each confirmed item. Batch failures may leave ambiguous outcome, reuse event ID. Consumer snippet using `Azure.Messaging.EventHubs.Processor`, `Azure.Storage.Blobs` and `Azure.Identity`:

```csharp
var processor=new EventProcessorClient(blobContainer,groupName,namespaceFqdn,hubName,new DefaultAzureCredential());
processor.ProcessEventAsync+=async args=>{
 if(!args.HasEvent)return;
 var body=args.Data.EventBody.ToString();var e=Contract.Parse(body);
 await Db.Execute(consumerCs,"dbo.ApplyPayment",args.CancellationToken,("@EventId",e.EventId),("@Payload",body));
 await args.UpdateCheckpointAsync(args.CancellationToken);
};
processor.ProcessErrorAsync+=args=>{Console.Error.WriteLine(args.Exception.GetType().Name);return Task.CompletedTask;};
await processor.StartProcessingAsync(ct);
// In host shutdown finally: await processor.StopProcessingAsync();
```

Per-event checkpoint is deliberately conservative for the exercise; production batch contiguous durable progress, handle poison and checkpoint failure explicitly. A failed handler must not allow a later checkpoint to skip it: the snippet needs a partition failure policy (stop processor/partition or durable quarantine) before use with nontrivial failures. Exercise: crash between SQL and checkpoint, restart, confirm duplicate absorption. Observe partition ownership changes. Do not use Event Hubs as a queue expecting PeekLock.

**Redis Streams.** Start isolated Redis with persistence configured for a lab. Commands below demonstrate a pending entry transfer; use a fresh stream and group, capture actual returned stream ID. No assumption of lossless promotion.

```text
XGROUP CREATE bank:posted reporting 0 MKSTREAM
XADD bank:posted * eventId e1 payload example
XREADGROUP GROUP reporting worker-a COUNT 1 STREAMS bank:posted >
XPENDING bank:posted reporting
# after sufficient idle time:
XAUTOCLAIM bank:posted reporting worker-b 5000 0-0 COUNT 10
# after durable SQL effect, replace <id> with actual returned ID
XACK bank:posted reporting <id>
XINFO GROUPS bank:posted
```

StackExchange.Redis example uses `StreamAddAsync`, `StreamReadGroupAsync`, `StreamAcknowledgeAsync`; share one `ConnectionMultiplexer`, do not connect per message. Use a real immutable JSON payload and event ID rather than CLI placeholder for SQL consumption. `StreamReadGroupAsync(key,group,consumer,">",count:16)` reads new entries, not pending recovery; use `XAUTOCLAIM` via supported SDK API or command with cursor loop. Handle deleted IDs as possible data loss requiring reconciliation. Trim only after archive and slowest consumer policy. Test stop/restart, PEL growth, stale worker completing after claim; SQL inbox is the actual guard. Compare Redis Pub/Sub lost messages when disconnected. Redis as advisory cache for consumer display data must not decide settlement or deduplication.

### Lab G — Contracts, schema evolution, CDC and replay

Example Avro schema (registry integration exercise):

```json
{"type":"record","name":"PaymentPosted","namespace":"bank.events","fields":[
 {"name":"eventId","type":"string"},
 {"name":"requestId","type":"string"},
 {"name":"amountMinor","type":"long"},
 {"name":"currency","type":"string"},
 {"name":"channel","type":["null","string"],"default":null}
]}
```

The last field is a compatible candidate addition under normal Avro resolution rules; run compatibility verification with actual historical schemas. This is a simplified illustrative payload schema, not the complete core envelope. Protocol Buffers equivalent:

```proto
syntax = "proto3";
package bank.events;
message PaymentPosted {
 string event_id = 1;
 string request_id = 2;
 int64 amount_minor = 3;
 string currency = 4;
 reserved 5;
 reserved "old_field";
 optional string channel = 6;
}
```

Test missing required semantic values despite proto3 scalar defaults. JSON example: add optional `channel` to existing payload; old consumer ignores it, new consumer treats missing as null. Do not republish changed content with same event identity. The core inbox's raw payload hash means transport transformations must preserve original immutable JSON, or be accompanied by a deliberate versioned canonicalization protocol. Registry: register v1, test v2 compatibility, reject type-breaking v3, publish only after consumer compatibility gate. Use independent deployment of reader and writer. Maintain fixture files and replay them in CI.

CDC lab on disposable source database, SQL Agent/capture support required. Do not use concurrently with polling relay to same broker unless duplicate publication is intentionally tested.

```sql
USE MessagingDecisionLab;
EXEC sys.sp_cdc_enable_db;
EXEC sys.sp_cdc_enable_table @source_schema=N'dbo',@source_name=N'Outbox',
 @role_name=N'cdc_reader',@supports_net_changes=0;
-- After capture job runs:
DECLARE @lo binary(10)=sys.fn_cdc_get_min_lsn('dbo_Outbox'),
 @hi binary(10)=sys.fn_cdc_get_max_lsn();
SELECT __$start_lsn,__$seqval,__$operation,EventId,Payload
FROM cdc.fn_cdc_get_all_changes_dbo_Outbox(@lo,@hi,'all')
WHERE __$operation=2 ORDER BY __$start_lsn,__$seqval;
```

Use a persisted checkpoint of completed LSN windows; `sys.fn_cdc_increment_lsn` for next inclusive range, not arithmetic on binary value. Do not checkpoint partial LSN groups without a tie-breaker. Handle empty ranges, capture initialization and cleanup gaps, schema changes, permission and retention. This query is an inspection exercise, not a complete CDC connector. Debezium or supported connector can implement transport and offsets; verify SQL Server connector limitations and outbox routing configuration. When replaying, restore immutable source events to a new consumer database, then compare counts and exact values before switching read routing. For noncommutative streams use per-key contiguous sequence. Never replay capture or external submission directly from a generic historical stream.

### Lab H — Multi-session concurrency and failure injection

Run tests against fresh source and consumer fixtures for each independent scenario. Keep independent SQL connections and same request ID for duplicate tests; different IDs for competing withdrawals. Use explicit synchronization/barriers in automation rather than relying on sleeps to prove concurrency. SQL procedure fault switch is available only to lab admin. Example rollback test:

```sql
USE MessagingDecisionLab;
DECLARE @id uniqueidentifier=NEWID();
BEGIN TRY
 EXEC dbo.PostTransfer 1,@id,1,2,12500,1;
 THROW 59999,'Expected fault did not occur',1;
END TRY
BEGIN CATCH
 IF ERROR_NUMBER()<>51006 THROW;
END CATCH;
SELECT * FROM dbo.Account;
SELECT * FROM dbo.Receipt WHERE RequestId=@id;
```

Expected on fresh fixture: 100000/50000, no receipt, no posting or outbox. Next run same ID without fault, expect one committed event. Duplicate test: both sessions submit identical ID and payload; one waits on request lock, both return same event. Competing debit test: separate IDs both 80000 from account 1; one succeeds, second rejects 51005, balances 20000/130000. Reverse transfers: sorted locks reduce deadlocks, but still test deadlock retry with original identity. Inject disconnect after commit through a controlled proxy or kill caller before response, verify receipt; do not assume deterministic crash timing without an explicit barrier. Relay crash after broker confirmation but before MarkPublished, wait lease expiry, reclaim and republish. Consumer crash after SQL before ACK, broker redelivers; one view. Stop broker, preserve source commits until outbox capacity limit; observe growth and alert. Reclaim stale relay, try MarkPublished old fence, expect 0 rows. Poison: unsupported schema, DLQ, verify no SQL effect. Redrive only after compatible reader deployed. Test identity conflict with same ID altered amount; expect 52002 and no change. Send second ID for same request, expect uniqueness violation, rollback inbox insertion. Test delayed duplicate after broker dedup window. Reconciliation detects broker loss even when all sends were marked published.

```mermaid
sequenceDiagram
 participant A as Worker A fence 1
 participant S as Source SQL
 participant B as Worker B fence 2
 participant Q as Broker
 A->>S: Claim
 Note over A: Pause past lease
 B->>S: Reclaim
 A->>Q: Late publish may succeed
 A->>S: Mark with fence 1
 S-->>A: 0 rows changed
 B->>Q: Publish same event ID
 B->>S: Mark with fence 2
 Note over Q: Consumer inbox absorbs duplicate
```

### Lab I — Automated testing and independent reconciliation

Create independent fixture databases per test class or per test. Use Testcontainers.MsSql on supported Docker host; apply SQL scripts with `sqlcmd` or a batch splitter that handles GO separators (not arbitrary string splitting inside literals). Add real broker fixtures or isolated cloud entities for transport contract tests. xUnit example assumes fixture applies scripts and exposes `SourceCs`/`ConsumerCs`, and test helper `Post` calls stored procedure with typed arguments; this is a test skeleton requiring fixture wiring.

```csharp
[Fact]
public async Task RepeatedDeliveryDoesNotRepeatProjection()
{
 var id=Guid.NewGuid();
 var eventId=await fixture.Post(id,1,2,12500);
 var payload=await fixture.ReadOutbox(eventId);
 await Task.WhenAll(Enumerable.Range(0,8).Select(_=>Db.Execute(fixture.ConsumerCs,
  "dbo.ApplyPayment",CancellationToken.None,("@EventId",eventId),("@Payload",payload))));
 Assert.Equal(1,await fixture.CountInbox(eventId));
 Assert.Equal(1,await fixture.CountView(id));
 Assert.Equal(12500L,await fixture.ReadViewAmount(id));
}
```

A serializable key-range lock may deadlock on some competing paths; retry deadlock 1205 with bounded policy and stable ID in the test harness if observed, record retries. Do not treat unexpected exception as pass. Use architecture tests to forbid Domain references to broker SDKs, enforce publisher port ownership, restrict direct SQL writes and ensure all consumer handlers delegate to atomic inbox. Contract tests assert event identity, JSON type, compatibility and allowed PII; inspect assembly references with reflection or architecture testing library. Fake broker tests verify orchestration decisions only, not durability or real ACK behavior. Real broker tests use the same SDK settings as deployment.

Independent reconciliation (run when source and consumer quiesced for exact comparison; live reconciliation needs a consistent cutoff and grace period). Source/consumer databases on same lab server for diagnostic joins only; production uses controlled exported snapshots, not cross-service runtime joins. Verify per-receipt exact legs, no missing outbox, per-account opening balance plus movement, and exact projection fields. In a real platform compare independent accepted instruction manifest and rail confirmations too.

```sql
USE MessagingDecisionLab;
SELECT r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.RequestId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.Leg)<>2 OR
 SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.Delta=-r.Amount THEN 1 ELSE 0 END)<>1 OR
 SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.Delta=r.Amount THEN 1 ELSE 0 END)<>1;
SELECT a.AccountId,a.Balance,
 CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END+COALESCE(SUM(p.Delta),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.AccountId,a.Balance
HAVING a.Balance<>CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END+COALESCE(SUM(p.Delta),0);
SELECT r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o ON o.EventId=r.EventId WHERE o.EventId IS NULL;
SELECT r.RequestId AS MissingOrWrongView FROM dbo.Receipt r
LEFT JOIN MessagingConsumerLab.dbo.PaymentView v ON v.TenantId=r.TenantId AND v.RequestId=r.RequestId
WHERE v.EventId IS NULL OR v.EventId<>r.EventId OR v.Amount<>r.Amount OR v.SourceId<>r.SourceId OR v.DestinationId<>r.DestinationId OR v.Currency<>'SGD';
SELECT v.RequestId AS ExtraView FROM MessagingConsumerLab.dbo.PaymentView v
LEFT JOIN dbo.Receipt r ON r.TenantId=v.TenantId AND r.RequestId=v.RequestId WHERE r.RequestId IS NULL;
SELECT o.EventId AS WrongHash FROM dbo.Outbox o JOIN MessagingConsumerLab.dbo.Inbox i ON i.EventId=o.EventId
WHERE i.PayloadHash<>HASHBYTES('SHA2_256',CONVERT(varbinary(max),o.Payload));
```

Expected all empty after successful drain. A global sum of balances alone cannot detect a wrong transfer amount, wrong account, omitted transfer or duplicate balanced transfer. Compare against independent instruction manifest; a balanced ledger is not necessarily correct. The lab deliberately does not purge outbox or inbox, so historical reconciliation can join them. Production archive policy changes queries accordingly.

### Lab J — Performance benchmarking, chaos and CI/CD

Benchmark serialization with BenchmarkDotNet in Release (separate project; add package). Use identical logical payload across formats and account for setup, schema lookup and transport overhead separately. Example JSON baseline and source generation (requires Contracts reference):

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Text.Json;
using System.Text.Json.Serialization;
BenchmarkRunner.Run<EncodeBench>();
[MemoryDiagnoser]
public class EncodeBench
{
 private readonly Posted e=new(Guid.Parse("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa"),"payment.posted",1,1,
 Guid.Parse("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb"),1,2,12500,"SGD",DateTimeOffset.UnixEpoch);
 private readonly JsonSerializerOptions options=new(JsonSerializerDefaults.Web);
 [Benchmark(Baseline=true)] public byte[] Reflection()=>JsonSerializer.SerializeToUtf8Bytes(e,options);
 [Benchmark] public byte[] Generated()=>JsonSerializer.SerializeToUtf8Bytes(e,EventJson.Default.Posted);
}
[JsonSourceGenerationOptions(PropertyNamingPolicy=JsonKnownNamingPolicy.CamelCase)]
[JsonSerializable(typeof(Posted))]
internal partial class EventJson:JsonSerializerContext{}
```

Run `dotnet run -c Release --project Bench`; compare bytes, semantic output and allocation, not only timing. Extend with Avro/Protobuf generated classes and warm registry caches; measure cold registry path separately. Broker benchmark measures accepted publish rate, confirmed rate, consumer goodput, p50/p95/p99 end-to-end age, storage, CPU, rebalances and duplicate rates under identical replication/durability and message sizes. Avoid comparing unconfirmed sends against durable confirms. k6 example reads a preseeded receipt (does not stress finite account balance):

```javascript
import http from 'k6/http';
import {check} from 'k6';
export const options={scenarios:{read:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:20,maxVUs:100}},thresholds:{http_req_failed:['rate<0.01'],http_req_duration:['p(95)<200','p(99)<500']}};
export default function(){let r=http.get(`${__ENV.BASE_URL}/receipts/${__ENV.REQUEST_ID}`);check(r,{'receipt present':x=>x.status===200});}
```

For write load, generate independent funded accounts/tenants and stable request manifest, specify acceptance/rejection mix, avoid exhausting balance accidentally, reconcile after workload. Do not reset shared data mid-test. Monitor dropped_iterations (arrival generator saturation). Chaos plan: stop relay, broker, consumer, inject latency/packet loss with isolated proxy, expire locks, restart DB, revoke credentials, fill test disk within limits, force rebalance. Define hypotheses (no duplicated postings, no silent loss, bounded recovery), abort on financial discrepancy or resource safety threshold, collect telemetry and restore. Do not run destructive chaos against production without approved scope and rollback. CI: compile, analyzers, unit tests, contract registry checks, real SQL and broker integration, migration tests, security scan, staging performance/chaos, canary with reconciliation, signed evidence. No measured benchmark results are fabricated in this guide.

## 06 — Enterprise scenarios

### 6.1 Internal transfer and downstream reporting

Payments owns receipt and two signed postings; reporting receives PaymentPosted as fact. Reporting outage does not change financial result, but backlog age is an SLO. Customer confirmation reads authoritative receipt. Fraud monitoring subscribes independently. Critical risk checks before authorization cannot be replaced by asynchronous notifications. Separate alert thresholds for financial discrepancy and lag.

### 6.2 External settlement

Use Guide 05 Saga: reserve funds, persist submission intent, send stable provider reference, verify confirmed/declined/unknown, capture or release atomically. Settlement command is not the same as PaymentPosted event. A message handler should persist a durable job and ACK after accepting that obligation, rather than hold a broker delivery lock through a long external workflow. The job has independent lease/fence and stable rail reference. Timeout retains hold until definitive outcome. Duplicate SettlementRequested triggers same job identity, not second provider instruction. Provider idempotency window must exceed retry horizon or stop and verify. Reconciliation compares rail report, accepted instructions, holds, captured postings and receipts. Late rejection after confirmation is an exception requiring governed correction, not overwrite.

```mermaid
flowchart LR
 A[SettlementRequested] --> B[Inbox and durable job]
 B --> C[ACK]
 B --> D[Saga worker]
 D --> E[External rail stable reference]
 E --> F{Verified outcome?}
 F -->|Confirmed| G[Capture and outbox]
 F -->|Rejected| H[Release and outbox]
 F -->|Unknown| I[Retain hold and investigate]
 G --> J[Reconcile]
 H --> J
 I --> J
```

### 6.3 Statements, notifications, audit and market data

Statements use durable scheduled command keyed by account and business date, idempotent output manifest. Notifications use independent subscriptions; email provider duplicate tolerance and PII minimization, not financial authority. Audit uses protected immutable archive with access controls and retention policy; broker retention is insufficient. Market data uses sequence gap detection, snapshot recovery, event-time windows and explicit stale indicators. Compacted quote topic can rebuild current prices but not transaction audit. For cross-region failover, verify old producer fencing and source recovery epoch, durable event identities and archive completeness. Replaying a divergent source after data loss can create externally observed events that no longer exist in source; quarantine and reconcile before reopening. Never truncate external evidence merely to match recovered source.

## 07 — Performance, security and operations

### 7.1 Worked calculations (illustrative, not measurements)

| Model | Example calculation | Interpretation |
|---|---|---|
| Payload throughput | 5,000 events/s × 800 B = 4 MB/s | Before protocol overhead |
| Daily raw log | 4 MB/s × 86,400 = 345.6 GB/day | Decimal units |
| Replicated retention | 345.6 × 7 × 3 = 7,257.6 GB | Approx. 7.26 TB before overhead/compression |
| Fan-out | 5,000 × 4 subscriptions = 20,000 deliveries/s | Consumer work grows with independent subscriptions |
| Partition capacity | 12 × 500 = 6,000 events/s | Only if balanced and no other bottleneck |
| Hot partition | 30% × 5,000 = 1,500/s | Exceeds 500/s partition budget despite aggregate capacity |
| Little's Law | 2,000/s × 0.05 s = 100 in-flight | Stable mean occupancy |
| Prefetch memory | 20 workers × 100 × 2 KiB = 3.91 MiB | Payload only; objects/buffers add overhead |
| Batch confirm model | 200 records / 0.02 s = 10,000/s | One ideal sequential batch, excludes overhead |
| Outage backlog | 2,000/s × 600 s = 1.2M events | 10 minute outage |
| Drain time | 1.2M / (3,000−2,000) = 1,200 s | 20 minutes with continuing arrivals |
| Dedup evidence | 2,000/s × 86,400 × 30 × 80 B = 414.72 GB | Raw 30-day inbox, before indexes |
| Relay duplicate bound | 10 claims × 2 SDK attempts = 20 possible sends | Simplified upper bound; not a safety guarantee |
| Lag age | 30,000 / 1,000/s = 30 s | Only under steady rates and compatible scope |
| Error budget | 10M accepted × 0.001 = 10,000 late events | If 99.9% within freshness target |
| DLQ review capacity | 60 failures/h, 90 reviews/h → spare 30/h | 300 backlog drains in 10h |

Prefetch must fit lock duration and processing time. Example 8 prefetched + 4 active at 200 ms/service and 4 slots: ideal queued wait ~400 ms, plus processing, scheduling and SQL tails. Use measured p99 and renewal margin, not mean alone. Batch age adds up to configured linger when traffic sparse. At 100 events/s, filling 200 takes ~2 s without a timer; cap linger to meet freshness. Compression saves transport/storage but costs CPU and can amplify decompression risk. Apply maximum compressed and decompressed sizes. For ordered work, parallelize keys rather than records within a key. Lag based on offset differs from elapsed age and may be inaccurate after gaps/compaction; track oldest pending age and timestamp quality.

### 7.2 Observability and operational SLOs

Instrument producer command, outbox claim, send/confirm, consumer processing, inbox result, ACK/checkpoint with ActivitySource, Meter and structured ILogger. Propagate W3C trace context through message properties; create consumer spans with appropriate links for batch or delayed delivery. Avoid putting event IDs, account IDs or arbitrary routing keys in metric labels. Trace sampling cannot be used as financial evidence. Suggested bounded labels: broker, operation, eventType, outcome, region. Metrics: outbox pending/review age, claim attempts, expired leases, confirm p99, queue ready/unacked, consumer lag/oldest age, SQL commit latency, duplicate ratio, contract failures, DLQ age, checkpoint age, rebalances, broker disk/memory, replication health. Include observation timestamp; no metrics is not healthy.

Example SLI: percentage of eligible committed PaymentPosted events whose reporting projection matches within 60 seconds; evaluate from independent receipt and consumer timestamps with clock uncertainty. SLO 99.9% over rolling 30 days (illustrative). Separate SLI for durable acceptance, API latency and settlement completion. Error budget is not permission for incorrect financial effects; zero unexplained discrepancies. Page on fast burn and oldest age, ticket slower burn. Define traffic exclusions, sparse traffic behavior and deployment ownership. Alert on missing data separately. Use SQL Query Store and DMVs for relay/inbox blocking, deadlocks and log pressure. Redis INFO and XINFO; Service Bus active/dead-letter counts, throttling; Event Hubs ingress/egress and consumer checkpoint; Kafka ISR, under-replicated partitions and lag; RabbitMQ confirms and queue alarms.

### 7.3 Security and governance

TLS, mTLS where required, least-privilege broker credentials per producer/consumer, private endpoints or network segmentation, managed identity for Azure, key rotation and audited administrative operations. Do not trust tenant IDs solely because messages come from a broker; enforce producer identity and allowed event types/tenants at boundary. Protect payload integrity/authenticity if crossing trust boundaries, with signing and key lifecycle where appropriate. Encrypt at rest and in transit; avoid account numbers, tokens, raw customer PII in message headers, logs or DLQ reasons. Schema registry ACLs, immutable artifact signing and SBOM, dependency scanning, quotas and deserialization limits. Redrive requires approvals, immutable manifest and audit. Separate archive and DLQ access from normal operations. Define retention by business and regulatory policy rather than copying example values. Test credential expiry/rotation and revoke paths.

### 7.4 Operational runbooks

| Incident | Detect | Contain and recover | Verify |
|---|---|---|---|
| Broker unavailable | Send errors, oldest outbox | Bound retries; pause relay; admission threshold | Drain, compare source/view |
| Confirm lost | Uncertain sends | Republish same ID after lease | One effect |
| Consumer SQL down | Commit failure/lag | Pause or backoff; avoid lock churn | Resume, reconcile |
| Poison payload | Contract DLQ | Quarantine, identify schema owner | Correct reader, controlled redrive |
| Duplicate spike | Inbox duplicate ratio | Identify relay crash or lock expiry | No duplicate effects |
| Hot partition | Skewed lag | Throttle key, redesign routing with migration | Preserve order and progress |
| Rebalance storm | Assignment churn | Stabilize hosts, tune poll budget | No skipped offsets |
| Outbox review growth | Exhausted attempts | Investigate dependency and credentials | Authorized redrive, stable identity |
| Retention gap | Missing offset/stream ID | Stop affected projection, restore archive/rebuild | Exact snapshot comparison |
| Broker disk alarm | Storage exhaustion | Bound writes; increase capacity safely | No loss, restored quorum |
| Security exposure | Access audit | Revoke credentials, isolate DLQ | Incident review, rotate, verify |
| Financial mismatch | Reconciliation | Halt affected settlement, preserve evidence | Independently approved correction |

Runbooks must name on-call owner, escalation and rollback, record timestamps, event IDs in restricted evidence, capture before/after counters, and specify RPO/RTO. Do not purge broker or inbox to clear alarms. For recovery from async replica data loss, compare external accepted events against restored receipts before enabling replay.

## 08 — Best practices and anti-patterns

| Anti-pattern | Correction |
|---|---|
| 1. DB write then send without outbox | Atomic intent |
| 2. Send then DB write | Commit business state first |
| 3. ACK before commit | Commit inbox and effect first |
| 4. Treat confirm as consumer success | Separate evidence |
| 5. Claim universal exactly-once | Define scope |
| 6. New event ID on retry | Stable identity |
| 7. Reuse ID with altered payload | Reject conflict |
| 8. Redis dedup as financial authority | Durable SQL guard |
| 9. Purge inbox before replay window | Align retention |
| 10. Global ordering assumption | Scoped sequence |
| 11. Commit offset beyond gap | Contiguous completion |
| 12. Ignore partition skew | Measure hot keys |
| 13. Increase partitions blindly | Controlled key migration |
| 14. Infinite immediate requeue | Bounded delayed recovery |
| 15. DLQ as graveyard | Owner, age and review |
| 16. Replay settlement commands blindly | Stable rail identity and reconcile |
| 17. Treat broker as legal audit | Protected archive |
| 18. Use compaction for dedup effects | Inbox |
| 19. Breaking schema in rolling deployment | Expand readers first |
| 20. Reuse protobuf tags | Reserve removed fields |
| 21. Floating-point money | Minor units and currency |
| 22. Infer business events from arbitrary CDC | Explicit contracts |
| 23. Ignore CDC retention gaps | Stop/rebuild |
| 24. Unlimited prefetch | Bound memory and lock age |
| 25. Unlimited batch linger | Deadline budget |
| 26. Retry at every layer | Shared attempt budget |
| 27. Lease alone protects external effects | Fence and idempotency |
| 28. Cache lagged balance for approval | Authoritative conditional write |
| 29. Treat timeout as rejection | Verify unknown outcome |
| 30. Hold broker lock through long Saga | Durable job acceptance |
| 31. Log complete payloads | Redact and restrict |
| 32. Shared administrator credential | Scoped workload identity |
| 33. Trace ID as business identity | Explicit event ID |
| 34. High-cardinality metric labels | Bounded dimensions |
| 35. Benchmark unequal durability | Normalize configuration |
| 36. Only check total ledger sum | Exact instruction reconciliation |
| 37. Assume no messages means healthy | Independent freshness probe |
| 38. Treat notification as authorization | Recheck authoritative policy |
| 39. Uncontrolled DR replay | Epoch and reconciliation |
| 40. Couple domain to broker SDK | Ports/adapters |

## 09 — Testing and validation

Risk-based verification matrix. These are proposed test cases and expected outcomes, not executed results. Preserve reproducible fixture versions, random seeds, network schedules, first failure, logs, SQL snapshots and broker evidence. Test actual durable effects, not mock call counts alone.

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Valid transfer | Exact receipt, two postings, outbox |
| T02 | Zero amount | Rejected, no effects |
| T03 | Same account | Rejected |
| T04 | Insufficient funds | No effects |
| T05 | Missing account | No effects |
| T06 | Same request replay | Same event ID |
| T07 | Changed payload same request | Conflict |
| T08 | Concurrent duplicate | One source receipt |
| T09 | Competing debits | No overdraft |
| T10 | Reverse transfers | Consistent balances; bounded deadlock recovery |
| T11 | Fault after debit | Full rollback |
| T12 | Lost HTTP response | Authoritative receipt resolves |
| T13 | Broker down | Durable pending outbox |
| T14 | Confirm lost | Stable republish |
| T15 | Relay crash after send | Duplicate safe |
| T16 | Expired claim | Reclaim with larger fence |
| T17 | Old mark | No state change |
| T18 | Exhaust attempts | Review state alert |
| T19 | Duplicate delivery | One view |
| T20 | Concurrent delivery | One inbox and view |
| T21 | SQL failure before commit | No inbox or effect |
| T22 | SQL commit then ACK loss | Replay safe |
| T23 | Same event ID different body | Quarantine |
| T24 | New event ID same request | Unique constraint, rollback |
| T25 | Unsupported schema | DLQ, no view |
| T26 | Oversized body | Rejected safely |
| T27 | Missing field | Contract failure |
| T28 | Optional v2 field | Compatibility verified |
| T29 | Breaking v3 | Registry gate fails |
| T30 | Old historical fixtures | New reader handles |
| T31 | Protobuf removed field | Reserved tag |
| T32 | Rabbit mandatory unroutable | No mark published |
| T33 | Rabbit unacked crash | Redelivery |
| T34 | Kafka rebalance | No skipped effect |
| T35 | Kafka aborted transaction | read_committed excludes aborted |
| T36 | Kafka partition skew | Alert and bounded recovery |
| T37 | Event Hubs checkpoint loss | Replay safe |
| T38 | Event Hubs poison before later event | No unsafe checkpoint advance |
| T39 | Redis pending reclaim | Duplicate safe |
| T40 | Redis trim gap | Detect and rebuild |
| T41 | CDC lag | Alert, no skipped LSN |
| T42 | CDC retention gap | Stop/reseed |
| T43 | Replay isolated view | Exact comparison |
| T44 | Unauthorized producer | Denied |
| T45 | Tenant spoof | Rejected by production auth extension |
| T46 | Credential rotation | No silent loss |
| T47 | Broker disk limit | Backpressure |
| T48 | Network partition | Bounded resource usage |
| T49 | Contract architecture | Domain SDK independence |
| T50 | Projection lag SLO | Independent age evidence |
| T51 | Load test | Latency, goodput, dropped iterations |
| T52 | Soak test | No unbounded growth |
| T53 | DR restore | Exclusive owner, archive comparison |
| T54 | Rail unknown outcome | Hold retained; no second obligation (Saga extension) |

Mutation-style experiments: remove inbox check, change ack order, remove unique business key, advance offset early, remove fence predicate, silently skip unknown version. Tests must detect each change; use disposable branch and no production deployment. Chaos hypothesis: source and consumer can fail independently, no loss under stated broker retention/durability and source recovery assumptions, eventual drain if capacity exceeds arrivals. Record counterexamples rather than changing expected outcomes. Architecture tests verify dependency boundaries and handler transactions, but cannot prove all runtime paths; combine code review, restricted SQL permissions and real-provider tests.

## 10 — Production readiness checklist

- [ ] Business command and event semantics documented.
- [ ] Authoritative owner and financial invariants explicit.
- [ ] Acceptance and completion states distinct.
- [ ] Stable request/event IDs and conflict policy.
- [ ] Source state/outbox committed atomically.
- [ ] Immutable payload retained for retries.
- [ ] Relay leases, fences and stale mark checks.
- [ ] Bounded retries, delay and review workflow.
- [ ] Broker confirm/return semantics verified.
- [ ] Broker durability and HA tested.
- [ ] Consumer inbox/effect atomic.
- [ ] ACK/checkpoint only after durable effect.
- [ ] Unknown outcomes recover by original identity.
- [ ] Dedup retention covers replay/DR horizon.
- [ ] Business unique keys independently enforced.
- [ ] Ordering scope and routing key documented.
- [ ] Gap detection and reorder policy.
- [ ] Rebalance and stale-worker behavior tested.
- [ ] Schema registry access and compatibility gate.
- [ ] Historical payload fixtures in CI.
- [ ] Rolling upgrade reader/writer order.
- [ ] Poison classification and quarantine.
- [ ] DLQ owner, SLO and redrive audit.
- [ ] Replay into isolated generation.
- [ ] Retention/archive/restore tested.
- [ ] CDC watermark and cleanup gaps handled.
- [ ] Prefetch and concurrency bounded.
- [ ] Batch size, linger and payload limits.
- [ ] Capacity, partition skew and storage budget.
- [ ] Outage backlog and admission policy.
- [ ] Managed identity or scoped credentials.
- [ ] TLS and network controls.
- [ ] Tenant/producer authorization.
- [ ] PII minimization and encrypted storage.
- [ ] Trace context and bounded metric labels.
- [ ] Independent SLI and error budget.
- [ ] Broker/SQL/inbox lag alerts.
- [ ] Financial reconciliation and incident stop rules.
- [ ] Real-provider concurrency tests.
- [ ] Chaos and benchmark evidence.
- [ ] Migration and DR ownership cutover.
- [ ] External settlement idempotency and unknown policy.
- [ ] CI/CD artifact and dependency verification.
- [ ] Runbooks and risk owner approval.
- [ ] Rollback and forward recovery rehearsed.

## 11 — Architecture Decision Record

### ADR-DS-006 — Durable messaging with explicit delivery boundaries

Status: Proposed. Context: banking backend accepts local transactions and distributes committed facts to independent reporting, audit and settlement workflows. Requirement: no silent loss of accepted obligations under documented fault model, no duplicate financial effects, recoverable consumers, explicit freshness. Decision: local SQL atomic receipt/posting/outbox, stable event identity, fenced relay, at-least-once delivery, atomic inbox/consumer effect, ACK after commit. Use Service Bus for managed work commands and enterprise pub/sub when appropriate; RabbitMQ for rich self-managed routing; Kafka/Event Hubs for retained partitioned streams; Redis Streams for lower-risk derived workloads with explicit persistence/recovery. Use versioned contracts and independent reconciliation. Prefer orchestration for settlement, choreography for independent notifications. Do not claim universal exactly-once. No broker transaction spans arbitrary SQL and external rails. Alternatives rejected as defaults: direct dual write (loss window), universal event sourcing (unnecessary complexity), global ordering (bottleneck), Redis-only dedup (loss risk), distributed 2PC for arbitrary HTTP (unsupported). Consequences: duplicate deliveries expected, inbox/storage operational cost, lag and retry monitoring, schema governance, recovery runbooks, separate acceptance/settlement UX. Revisit when volume, retention, compliance, geographical topology or ordering requirements change. Evidence required: T01–T54 applicable tests, benchmark and failure results, compatibility reports, reconciliation, security approval. Owner: payment architecture team with SRE and financial risk owner. No production approval implied.

Reusable ADR template: title, status, date, context, business invariant, alternatives, decision, consistency/ordering/failure model, security and data retention, consequences, measurable acceptance criteria, migration/rollback, owners, review trigger, references. Link predecessor ADR-DS-005 for Saga recovery and ADR-BE-020 for modular boundaries.

## 12 — Official technical references

Selected references researched during authoring: Microsoft Service Bus duplicate detection, messaging comparison, Event Hubs checkpointing, transactional outbox, RabbitMQ confirms/quorum queues, Redis Streams/XAUTOCLAIM. Remaining links are official project documentation or foundational references for further reading; not individually verified for current release. Use version-specific docs matching installed dependencies.

1. [Microsoft — Transactional Outbox](https://learn.microsoft.com/en-us/azure/architecture/databases/guide/transactional-out-box-cosmos)
2. [Microsoft — Messaging service comparison](https://learn.microsoft.com/en-us/azure/event-grid/compare-messaging-services)
3. [Microsoft — Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
4. [Microsoft — Prevent message loss and duplicate processing](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-message-loss-and-duplicates)
5. [Microsoft — Service Bus architecture best practices](https://learn.microsoft.com/en-us/azure/well-architected/service-guides/azure-service-bus)
6. [Microsoft — Service Bus queues, topics, subscriptions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-queues-topics-subscriptions)
7. [Microsoft — Service Bus message transfers, locks and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement)
8. [Microsoft — Service Bus sessions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-sessions)
9. [Microsoft — Service Bus dead-letter queues](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues)
10. [Microsoft — Service Bus transactions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-transactions)
11. [Microsoft — Service Bus .NET quickstart](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dotnet-get-started-with-queues)
12. [Microsoft — Event Hubs partition load balancing](https://learn.microsoft.com/en-us/azure/event-hubs/event-processor-balance-partition-load)
13. [Microsoft — Event Hubs reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-event-hubs)
14. [Microsoft — Event Hubs resilient design](https://learn.microsoft.com/en-us/azure/architecture/serverless/event-hubs-functions/resilient-design)
15. [Microsoft — Event Hubs features](https://learn.microsoft.com/en-us/azure/event-hubs/event-hubs-features)
16. [Microsoft — Event Hubs .NET quickstart](https://learn.microsoft.com/en-us/azure/event-hubs/event-hubs-dotnet-standard-getstarted-send)
17. [Microsoft — Event Hubs Kafka overview](https://learn.microsoft.com/en-us/azure/event-hubs/azure-event-hubs-kafka-overview)
18. [Microsoft — Schema Registry](https://learn.microsoft.com/en-us/azure/event-hubs/schema-registry-overview)
19. [Microsoft — Publisher Subscriber pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/publisher-subscriber)
20. [Microsoft — Competing Consumers](https://learn.microsoft.com/en-us/azure/architecture/patterns/competing-consumers)
21. [Microsoft — Queue-based Load Leveling](https://learn.microsoft.com/en-us/azure/architecture/patterns/queue-based-load-leveling)
22. [Microsoft — Claim Check](https://learn.microsoft.com/en-us/azure/architecture/patterns/claim-check)
23. [Microsoft — Saga](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga)
24. [Microsoft — Compensating Transaction](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
25. [Microsoft — EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
26. [Microsoft — EF Core testing](https://learn.microsoft.com/en-us/ef/core/testing/)
27. [Microsoft — SQL Server CDC](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server)
28. [Microsoft — Enable/disable CDC](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/enable-and-disable-change-data-capture-sql-server)
29. [Microsoft — sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
30. [Microsoft — SQL table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table)
31. [Microsoft — ASP.NET Core hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0)
32. [Microsoft — .NET Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels)
33. [Microsoft — .NET distributed tracing](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing)
34. [RabbitMQ — Confirms and acknowledgements](https://www.rabbitmq.com/docs/confirms)
35. [RabbitMQ — Quorum queues](https://www.rabbitmq.com/docs/quorum-queues)
36. [RabbitMQ — .NET API guide](https://www.rabbitmq.com/client-libraries/dotnet-api-guide)
37. [RabbitMQ — Exchanges](https://www.rabbitmq.com/docs/exchanges)
38. [Apache Kafka documentation](https://kafka.apache.org/documentation/)
39. [Confluent — .NET client](https://docs.confluent.io/kafka-clients/dotnet/current/overview.html)
40. [Redis — Streams](https://redis.io/docs/latest/develop/data-types/streams/)
41. [Redis — XAUTOCLAIM](https://redis.io/docs/latest/commands/xautoclaim/)
42. [Redis — Replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
43. [Apache Avro specification](https://avro.apache.org/docs/current/specification/)
44. [Protocol Buffers — Updating message types](https://protobuf.dev/programming-guides/proto3/#updating)
45. [W3C Trace Context](https://www.w3.org/TR/trace-context/)
46. [OpenTelemetry messaging semantic conventions](https://opentelemetry.io/docs/specs/semconv/messaging/)
47. [Debezium outbox event router](https://debezium.io/documentation/reference/stable/transformations/outbox-event-router.html)
48. [Testcontainers for .NET](https://dotnet.testcontainers.org/)
49. [BenchmarkDotNet](https://benchmarkdotnet.org/)
50. [Grafana k6](https://grafana.com/docs/k6/latest/)

### Validation status

Markdown structure and fence balance checked programmatically. No .NET SDK or Docker available in authoring environment; no C# compilation, SQL execution, broker/cloud provisioning, Redis experiments, Mermaid rendering, chaos or performance tests were performed. The code is reference snippets and assembly instructions, not a complete repository. In particular DI host wiring, real provider fixtures, alternative broker failure policies, production auth, distributed recovery epochs, archive, governed redrive and external settlement are extensions. The core synthetic transfer uses fixed tenant, integer SGD minor units and a simplified internal subledger; it does not implement full banking accounting or maker-checker. Benchmarks and thresholds are illustrative. Before production, validate every applicable test with pinned dependency versions and approved infrastructure. 
