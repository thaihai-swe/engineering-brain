# Backend Engineering Handbook — Guide 10
# Domain Events & Event Sourcing Decision Guide

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, Dapper, SQL Server 2022 (compatibility 160). **Scope:** enterprise banking, local ACID consistency and asynchronous integration. **Validation:** educational implementation, not runtime-certified. All money examples use synthetic SGD data and integer cents. No real customer data.

## 01. Core principles and mental models

### Events are facts, not requests

A command expresses intent (`PostTransfer`); it can be rejected. A domain event describes something that happened (`TransferPosted`), using the language of its bounded context. An integration event is a deliberately published, stable external contract; it may be derived from several domain events and must not expose internal objects indiscriminately. A notification says a change occurred and may require a subsequent read. Event-carried state transfer includes enough selected state for the consumer to maintain a local view. Neither requires event sourcing.

| Concept | Authority | Example | Failure concern |
|---|---|---|---|
| Command | Requested intent | ReserveFunds | duplicate or rejected request |
| Domain event | Internal business fact | FundsReserved | premature external visibility |
| Integration event | Published contract | PaymentReserved.v1 | compatibility, redelivery |
| Event notification | Signal | AccountChanged | extra reads, stale fetch |
| State transfer | Selected facts | AccountSummaryUpdated | privacy, obsolete versions |
| Event sourcing | Ordered history | JournalPosted | replay, concurrency, retention |
| Audit log | Evidence | UserViewedAccount | completeness, protection |
| CDC | Physical/logical changes | row update | schema coupling, retention |

Event-driven architecture (EDA) organizes components around event production and consumption. Pub/sub fans a fact to independent subscribers; competing consumers distribute work within one subscription. Stream processing transforms ordered partitions into derived results. A queue usually distributes work, whereas a retained log can support replay by independent consumers. Delivery, ordering and retention depend on the actual broker contract.

### Event Storming workshop

Invite domain experts, operations, risk, security and engineers. Start with past-tense facts on a timeline, identify commands and actors, policies (when X happens, request Y), read models, external systems and unresolved hotspots. Group facts by business capability, not database table. Validate exceptions, cancellations, temporal rules and authority. Establish ubiquitous language and bounded contexts; model rejected commands separately from committed facts.

```mermaid
flowchart LR
 A[Actor] --> C[Post transfer command]
 C --> G[Ledger aggregate]
 G --> E[Transfer posted fact]
 E --> P[Settlement policy]
 P --> S[Request settlement command]
 E --> R[Account statement projection]
```

Example workshop: a payment instruction is received, screened, reserved, submitted, confirmed, settled or rejected. A timeout is not a rejection: it creates an outcome-unknown state. A reversal is a new authorized financial posting, not editing yesterday's event. Record who decides each transition and which facts must be committed together.

### Event sourcing versus state-based persistence

State-based persistence stores current authoritative state and optionally audit/outbox records. Event sourcing stores the domain facts necessary to reconstruct state; current state and snapshots are derived. An outbox is not necessarily a complete event history. A message broker is not necessarily an event store. Event sourcing is appropriate only where replayable history and temporal business semantics justify permanent schema compatibility and operational costs. See [Microsoft Event Sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing).

### Financial invariants

- Each journal event contains both sides of an internal transfer; signed movements sum to zero in each currency.
- No unauthorized debit, cross-tenant transfer or negative available funds in this simplified model.
- One stable request identity produces at most one committed effect; a changed payload with the same identity is rejected.
- Corrections append new events linked to original transactions; ledger history is not overwritten.
- A projection is not authoritative for funds authorization. Replay never sends a payment, email or broker message.
- Accounting time, occurrence time, recording time and settlement time are distinct; never use timestamps as a unique ordering key.

## 02. Architecture and internal mechanisms

```mermaid
flowchart TD
 C[Authenticated command] --> H[Command handler]
 H --> R[Read stream and rehydrate]
 R --> D[Pure domain decision]
 D --> T[Atomic append with expected version]
 T --> E[(Event store)]
 T --> I[(Request receipt)]
 T --> O[(Outbox)]
 O --> B[Relay and broker]
 B --> P[Consumer transaction]
 P --> V[(Read model)]
 P --> K[(Inbox and checkpoint)]
 E --> S[Snapshot builder]
 E --> X[Replay into shadow generation]
```

### Streams and concurrency

A stream identifies an aggregate, for example `(TenantId, LedgerId)`. Version starts at zero; event versions start at one. Load snapshot if compatible, read remaining events in version order, validate contiguous sequence, fold into state, evaluate command, then append with expected version. An append must atomically advance stream head and insert events, receipt and outbox. A compare-and-swap failure is a business concurrency conflict: reload and reevaluate, not blind replay of stale decisions. Multiple events in one append occupy a contiguous range. The lab chooses one small ledger stream per tenant to keep both accounts in a single consistency boundary; this serializes all transfers in that ledger and is not a universal scaling design.

```mermaid
sequenceDiagram
 participant A as Writer A
 participant B as Writer B
 participant S as Event store
 A->>S: Load version 5
 B->>S: Load version 5
 A->>S: Append expected 5
 S-->>A: Commit version 6
 B->>S: Append expected 5
 S-->>B: Conflict
 B->>S: Reload version 6
 Note over B: Reevaluate funds and business rules
```

Ordering is scoped to a stream or partition. Correlation ID links related work, causation ID points to the triggering command/event, event ID identifies one fact, request ID identifies a logical command. None creates a total order. SQL IDENTITY and SEQUENCE allocation order may differ from commit order and can have gaps. Never checkpoint a maximum allocated identity as if it guaranteed contiguous committed progress. Use stream versions, broker partition offsets or CDC positions with documented semantics. Partition by stable ownership; cross-partition operations require explicit coordination or a different aggregate boundary. Do not assume broker arrival order is business order.

### Replay, snapshots and schema evolution

Reducer: `state(n) = Apply(state(n-1), event(n))`. Replay must not consult today's clock, rates, random generator, mutable reference data or external services. Persist actual decisions (fee, exchange rate, policy version) when they matter. Historical events should be applied according to historical semantics; current command validation belongs to the decision step. Invalid historical data is an integrity incident, not something silently skipped.

Snapshots are caches containing stream ID, version, state, snapshot schema and reducer compatibility version. Read only a snapshot at or below the requested head; verify identity and format, replay tail. On incompatible reducer or snapshot schema, discard snapshot and rebuild from history. Do not use snapshot as permission to delete required events. A snapshot at version 100 followed by 25 events requires 25 applications instead of 125 (80% fewer applications, not necessarily 80% less latency).

```mermaid
flowchart LR
 E1[Versions 1 to 100] --> S[Snapshot at 100]
 S --> E2[Apply versions 101 to 125]
 E2 --> A[State at 125]
 E1 -. incompatible snapshot .-> R[Full replay]
 R --> A
```

Use explicit stable event names and integer schema versions, not CLR assembly-qualified names. Add optional fields only when old readers tolerate them. Breaking semantics require a new event type/version and a tested adapter. An upcaster converts an old payload to the current in-memory representation without rewriting the stored fact. Never invent a historical value that was not recorded; use a documented legacy semantic or an explicit unknown. Unknown versions must stop authoritative replay and raise an incident. Deploy tolerant readers before new producers; retain golden historical fixtures and contract tests. JSON numbers used for money should have agreed exact representation (integer cents or decimal strings); validate bounds, size and nesting. Use UTC metadata and distinguish schema version from stream version.

### Subscriptions and reliable delivery

Outbox row and event append share a transaction. Relay claims rows with a lease and stable event identity, publishes, then marks acknowledged; a crash between publish and mark yields duplicates. Consumer transaction inserts inbox key, applies effect, advances contiguous checkpoint, commits, then acknowledges broker. Exactly-once local effect is conditional on atomic deduplication and retention, not exactly-once transport. A gap blocks an ordered projection; buffer boundedly or fetch missing history. Poison events receive limited retries, durable quarantine and an operator workflow; a DLQ is not permission to skip a financial fact.

```mermaid
sequenceDiagram
 participant R as Relay
 participant B as Broker
 participant P as Projector
 participant D as Read database
 R->>B: Publish stable EventId
 B->>P: Deliver event
 P->>D: Inbox + projection + checkpoint
 D-->>P: Commit
 Note over P,B: Ack lost; delivery repeated
 B->>P: Redelivery
 P->>D: Detect existing inbox key
 P-->>B: Ack without duplicate effect
```

## 03. Capability comparison matrices

| Design | Write authority | Rebuild source | Read freshness | Operational cost |
|---|---|---|---|---|
| CRUD | current tables | backup/current state | committed state | low |
| State + outbox | current tables | snapshot + retained changes | consumer-dependent | medium |
| Event sourcing | stream | full retained history | replay or projection | high |
| Event sourcing + snapshot | stream | snapshot + tail, full history fallback | same as above | high |
| Event sourcing + CQRS | stream | replayable events | explicit lag | high |

| Integration choice | Benefit | Cost / constraint |
|---|---|---|
| Notification | small contract | read amplification, time-of-read ambiguity |
| State transfer | consumer autonomy | privacy and versioning |
| Synchronous local domain handler | immediate consistency possible | coupling, transaction duration |
| Asynchronous integration | isolation and retries | duplicates, ordering, lag |
| Shared database projector | simpler recovery | shared capacity |
| Separate projection database | independent scale | network, independent restore, checkpoint consistency |
| Polling outbox | simple SQL control | polling load and leases |
| CDC relay | log-derived position | operational retention and schema awareness |

| Conflict | Response |
|---|---|
| Expected version mismatch | reload and reevaluate command |
| Request replay same payload | return original receipt |
| Request replay changed payload | reject conflict |
| Unknown commit | authoritative receipt lookup or identical replay |
| Unknown event schema | stop affected stream, quarantine and deploy compatible reader |
| Gap in ordered stream | stop advance, recover missing event |
| Snapshot incompatible | discard and replay history |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A[Need historical domain facts as authority?] -->|No| B[State based persistence]
 B --> C{Need reliable notifications?}
 C -->|Yes| D[Transactional outbox]
 C -->|No| E[Simple CRUD or domain model]
 A -->|Yes| F{Can retain and replay safely?}
 F -->|No| B
 F -->|Yes| G[Event sourced aggregate]
 G --> H{Replay latency exceeds budget?}
 H -->|Yes| I[Measured snapshot interval]
 H -->|No| J[Replay stream]
 G --> K{Independent read workload?}
 K -->|Yes| L[Derived CQRS projection]
 K -->|No| M[Direct authoritative query]
```

Hard gates: legal retention and deletion policy; authoritative financial invariant boundary; deterministic historical semantics; recovery testing; operational ownership. If any gate fails, use a simpler model or redesign. Example weighted scoring (illustrative, 1–5): history 30%, simplicity 30%, read scalability 20%, recovery maturity 20%. State+outbox scores 3,5,3,4 = 3.8; event sourcing scores 5,2,4,2 = 3.3. For a domain where authoritative history is mandatory, the hard gate overrides weighted scoring. Document evidence rather than use invented scores as performance data.

## 05. Practical implementation laboratories

### Lab A — setup and schema

Use an isolated SQL Server 2022 Developer instance, SSMS/sqlcmd and .NET 10 SDK. Never execute these scripts against production. Run once in a fresh database. Choose approved current patched 10.0.x EF packages and compatible Dapper/SqlClient versions, pin exact versions in your project and commit lock files. The lab uses one SGD ledger per tenant, with opening balances recorded as events; it is not a full double-entry accounting platform.

```sql
CREATE DATABASE EventSourcingDecisionLab;
GO
ALTER DATABASE EventSourcingDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE EventSourcingDecisionLab;
GO
CREATE SCHEMA es;
GO
CREATE TABLE es.Stream (
 TenantId int NOT NULL PRIMARY KEY,
 Version bigint NOT NULL CHECK (Version >= 0)
);
CREATE TABLE es.Event (
 TenantId int NOT NULL REFERENCES es.Stream(TenantId),
 Version bigint NOT NULL CHECK (Version > 0),
 EventId uniqueidentifier NOT NULL UNIQUE,
 EventType varchar(80) NOT NULL,
 SchemaVersion int NOT NULL CHECK (SchemaVersion > 0),
 Payload nvarchar(max) NOT NULL CHECK (ISJSON(Payload)=1),
 RequestId uniqueidentifier NOT NULL,
 RecordedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 CONSTRAINT PK_Event PRIMARY KEY(TenantId,Version)
);
CREATE TABLE es.Receipt (
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 ExpectedVersion bigint NOT NULL, SourceId int NOT NULL, DestinationId int NOT NULL,
 Cents bigint NOT NULL CHECK(Cents>0), EventVersion bigint NOT NULL,
 PRIMARY KEY(TenantId,RequestId),
 FOREIGN KEY(TenantId,EventVersion) REFERENCES es.Event(TenantId,Version)
);
CREATE TABLE es.Outbox (
 EventId uniqueidentifier NOT NULL PRIMARY KEY REFERENCES es.Event(EventId),
 LeaseToken uniqueidentifier NULL, LeaseUntil datetime2(7) NULL,
 SentAt datetime2(7) NULL, Attempts int NOT NULL DEFAULT 0
);
CREATE TABLE es.Snapshot (
 TenantId int NOT NULL, Version bigint NOT NULL, ReducerVersion int NOT NULL,
 Payload nvarchar(max) NOT NULL CHECK(ISJSON(Payload)=1),
 PRIMARY KEY(TenantId,Version,ReducerVersion),
 FOREIGN KEY(TenantId,Version) REFERENCES es.Event(TenantId,Version)
);
INSERT es.Stream VALUES(1,1),(2,1);
INSERT es.Event(TenantId,Version,EventId,EventType,SchemaVersion,Payload,RequestId)
SELECT TenantId,1,NEWID(),'LedgerOpened',1,N'{"a":100000,"b":50000}',NEWID()
FROM es.Stream;
GO
```

Seed opening events are administrative bootstrap facts; external publication is not required for them in this lab. No mutable account balance exists on the command side. Restrict writes to the append procedure; ordinary append-only tables are not cryptographically tamper-evident. SQL Server ledger tables are a separate optional technology (see section 12).

### Lab B — atomic append with optimistic concurrency and durable receipts

The application computes a proposal from history. The procedure checks stream version and independently validates funds from historical facts for defense in depth. This full-history SQL validation is intentionally expensive; production could use an atomically maintained invariant guard or trusted exclusive command writer after review. All transfer amounts are bounded to avoid arithmetic overflow; the initial total is fixed at 150000 cents. The fixed account universe is 1 and 2.

```sql
CREATE OR ALTER PROCEDURE es.PostTransfer
 @TenantId int, @RequestId uniqueidentifier, @ExpectedVersion bigint,
 @SourceId int, @DestinationId int, @Cents bigint, @InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Procedure owns transaction',1;
 IF @TenantId IS NULL OR @RequestId IS NULL OR @ExpectedVersion IS NULL
 OR @SourceId IS NULL OR @DestinationId IS NULL OR @Cents IS NULL
 OR @SourceId NOT IN (1,2) OR @DestinationId NOT IN (1,2)
 OR @SourceId=@DestinationId OR @Cents NOT BETWEEN 1 AND 150000
 THROW 51001,'Invalid command',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @head bigint;
  SELECT @head=Version FROM es.Stream WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId;
  IF @head IS NULL THROW 51002,'Unknown ledger',1;
  DECLARE @old bigint;
  SELECT @old=EventVersion FROM es.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @old IS NOT NULL
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM es.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
       AND SourceId=@SourceId AND DestinationId=@DestinationId AND Cents=@Cents)
     THROW 51003,'Idempotency payload conflict',1;
   COMMIT;
   SELECT @old AS Version; RETURN;
  END;
  IF @head<>@ExpectedVersion THROW 51004,'Expected version conflict',1;
  -- Fixed v1 schema only in this SQL reducer; reject unsupported history.
  IF EXISTS(SELECT 1 FROM es.Event WHERE TenantId=@TenantId AND
    (SchemaVersion<>1 OR EventType NOT IN ('LedgerOpened','TransferPosted')))
     THROW 51006,'Unsupported history',1;
  DECLARE @balance bigint;
  SELECT @balance=TRY_CONVERT(bigint,JSON_VALUE(Payload,CASE WHEN @SourceId=1 THEN '$.a' ELSE '$.b' END))
   FROM es.Event WHERE TenantId=@TenantId AND Version=1 AND EventType='LedgerOpened';
  SELECT @balance=@balance+COALESCE(SUM(CASE
    WHEN TRY_CONVERT(int,JSON_VALUE(Payload,'$.sourceId'))=@SourceId THEN -CONVERT(bigint,JSON_VALUE(Payload,'$.cents'))
    WHEN TRY_CONVERT(int,JSON_VALUE(Payload,'$.destinationId'))=@SourceId THEN CONVERT(bigint,JSON_VALUE(Payload,'$.cents')) ELSE 0 END),0)
   FROM es.Event WHERE TenantId=@TenantId AND EventType='TransferPosted';
  IF @balance IS NULL OR @balance<@Cents THROW 51005,'Insufficient funds',1;
  DECLARE @next bigint=@head+1,@event uniqueidentifier=NEWID(),@json nvarchar(max);
  SET @json=(SELECT @SourceId AS sourceId,@DestinationId AS destinationId,@Cents AS cents FOR JSON PATH,WITHOUT_ARRAY_WRAPPER);
  UPDATE es.Stream SET Version=@next WHERE TenantId=@TenantId AND Version=@head;
  IF @@ROWCOUNT<>1 THROW 51004,'Expected version conflict',1;
  INSERT es.Event(TenantId,Version,EventId,EventType,SchemaVersion,Payload,RequestId)
   VALUES(@TenantId,@next,@event,'TransferPosted',1,@json,@RequestId);
  IF @InjectFailure=1 THROW 51007,'Injected failure',1;
  INSERT es.Receipt VALUES(@TenantId,@RequestId,@ExpectedVersion,@SourceId,@DestinationId,@Cents,@next);
  INSERT es.Outbox(EventId) VALUES(@event);
  COMMIT;
  SELECT @next AS Version;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Expected version is a concurrency precondition, not part of the business payload identity in this design. An already committed matching request returns its original version even if the stream advanced. Production must scope receipts to authenticated client/actor and operation as appropriate; tenant alone is deliberately simplified. Never expose InjectFailure to clients.

### Lab C — C# reducer, serialization and command model

Create a class library `Bank.Domain` targeting net10.0. Domain has no SQL, EF or ASP.NET reference. Add the following file. The version-2 adapter below is a replay exercise only; the SQL append/projector remains v1 until jointly upgraded.

```csharp
using System.Text.Json;
namespace Bank.Domain;
public sealed record StoredEvent(int TenantId, long Version, Guid EventId,
    string EventType, int SchemaVersion, string Payload);
public sealed record Transfer(Guid RequestId, long ExpectedVersion,
    int SourceId, int DestinationId, long Cents);
public sealed record Ledger(long Version, long A, long B)
{
    public static Ledger Empty => new(0,0,0);
    public Ledger Apply(StoredEvent e)
    {
        if (e.Version != Version + 1) throw new InvalidDataException("Stream gap");
        using var doc = JsonDocument.Parse(e.Payload);
        var p = doc.RootElement;
        if (e.EventType == "LedgerOpened" && e.SchemaVersion == 1 && Version == 0)
        {
            long a=p.GetProperty("a").GetInt64(), b=p.GetProperty("b").GetInt64();
            if(a<0 || b<0 || checked(a+b)!=150000) throw new InvalidDataException("Opening invariant");
            return new(e.Version,a,b);
        }
        if (e.EventType != "TransferPosted" || Version == 0) throw new InvalidDataException("Unknown event");
        var (s,d,c) = e.SchemaVersion switch
        {
            1 => (p.GetProperty("sourceId").GetInt32(),p.GetProperty("destinationId").GetInt32(),p.GetProperty("cents").GetInt64()),
            2 => (p.GetProperty("from").GetInt32(),p.GetProperty("to").GetInt32(),p.GetProperty("amountMinor").GetInt64()),
            _ => throw new InvalidDataException("Unknown schema version")
        };
        if(s is not (1 or 2) || d is not (1 or 2) || s==d || c<=0 || c>150000)
            throw new InvalidDataException("Invalid historical transfer");
        var a2=checked(A+(s==1?-c:c)); var b2=checked(B+(s==2?-c:c));
        if(a2<0 || b2<0 || checked(a2+b2)!=150000) throw new InvalidDataException("Ledger invariant");
        return new(e.Version,a2,b2);
    }
    public bool CanPost(Transfer t) => t.RequestId!=Guid.Empty && t.ExpectedVersion==Version
        && t.SourceId is 1 or 2 && t.DestinationId is 1 or 2 && t.SourceId!=t.DestinationId
        && t.Cents>0 && t.Cents <= (t.SourceId==1?A:B);
    public static Ledger Replay(int tenant, IEnumerable<StoredEvent> events)
    {
        var state=Empty;
        foreach(var e in events)
        {
            if(e.TenantId!=tenant) throw new InvalidDataException("Tenant mismatch");
            state=state.Apply(e);
        }
        return state;
    }
}
```

The v2 example renames fields without changing their meaning. Test v1 and v2 fixtures for equivalent results. Do not emit v2 until SQL reducer, projector, external contract and deployment gates support it. Never serialize arbitrary CLR types supplied by clients; use an allowlist of names/versions, bounded payloads and explicit parsing.

### Lab D — Dapper event store, EF Core read model and ASP.NET Core endpoint

Create an ASP.NET Core empty web project `Bank.Api`, reference `Bank.Domain`, install Dapper, Microsoft.Data.SqlClient, Microsoft.EntityFrameworkCore.SqlServer (10.0.x) and Microsoft.AspNetCore.Authentication.JwtBearer (10.0.x). Set connection string via user secrets or environment variable `ConnectionStrings__Bank`; configure JWT authority and audience in protected configuration. The following adapter reads a consistent stream prefix by selecting a committed head first; append-only history makes the prefix immutable. Do not read a lagging replica for command decisions.

```csharp
using Bank.Domain;
using Dapper;
using Microsoft.Data.SqlClient;
using System.Data;
public sealed class EventStore(string connectionString)
{
    public async Task<Ledger> Load(int tenant, CancellationToken ct)
    {
        await using var cn=new SqlConnection(connectionString);
        await cn.OpenAsync(ct);
        var head=await cn.QuerySingleAsync<long>(new CommandDefinition(
            "SELECT Version FROM es.Stream WHERE TenantId=@tenant",new {tenant},cancellationToken:ct));
        var events=await cn.QueryAsync<StoredEvent>(new CommandDefinition(
            "SELECT TenantId,Version,EventId,EventType,SchemaVersion,Payload FROM es.Event WHERE TenantId=@tenant AND Version<=@head ORDER BY Version",new {tenant,head},cancellationToken:ct));
        var state=Ledger.Replay(tenant,events);
        if(state.Version!=head) throw new InvalidDataException("Incomplete stream");
        return state;
    }
    public async Task<long> Post(int tenant, Transfer t, CancellationToken ct)
    {
        await using var cn=new SqlConnection(connectionString);
        return await cn.QuerySingleAsync<long>(new CommandDefinition("es.PostTransfer",
          new {TenantId=tenant,t.RequestId,t.ExpectedVersion,t.SourceId,t.DestinationId,t.Cents},
          commandType:CommandType.StoredProcedure,cancellationToken:ct));
    }
}
```

Do not reject an idempotent replay just because a fresh aggregate decision now fails; the procedure resolves the receipt before checking preconditions. In a pure application-owned design, first resolve receipts, then rehydrate and decide, then perform atomic expected-version append and deduplication. Here the SQL procedure owns validation and transaction; the reducer is a separate historical read/decision demonstration.

### Lab E — durable projection and checkpoint

Use a shared database for the executable SQL example. The destination transaction can move to an independent database when the event envelope arrives through a broker; the consumer must then validate envelope authenticity, tenant, schema and identity independently. Never try to span both databases with an assumed local transaction.

```sql
CREATE SCHEMA qry;
GO
CREATE TABLE qry.Progress (
 TenantId int NOT NULL, Generation int NOT NULL, Version bigint NOT NULL DEFAULT 0,
 PRIMARY KEY(TenantId,Generation)
);
CREATE TABLE qry.Balance (
 TenantId int NOT NULL, Generation int NOT NULL, AccountId int NOT NULL,
 Cents bigint NOT NULL CHECK(Cents>=0), PRIMARY KEY(TenantId,Generation,AccountId)
);
CREATE TABLE qry.Inbox (
 TenantId int NOT NULL, Generation int NOT NULL, EventId uniqueidentifier NOT NULL,
 Version bigint NOT NULL, PRIMARY KEY(TenantId,Generation,EventId),
 UNIQUE(TenantId,Generation,Version)
);
CREATE TABLE qry.ActiveGeneration(TenantId int PRIMARY KEY, Generation int NOT NULL);
INSERT qry.ActiveGeneration VALUES(1,1),(2,1);
INSERT qry.Progress(TenantId,Generation) VALUES(1,1),(2,1);
GO
CREATE OR ALTER PROCEDURE qry.ApplyNext
 @TenantId int,@Generation int,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51100,'Procedure owns transaction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @v bigint,@id uniqueidentifier,@type varchar(80),@schema int,@p nvarchar(max);
  SELECT @v=Version FROM qry.Progress WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND Generation=@Generation;
  IF @v IS NULL THROW 51101,'Unknown projection',1;
  SELECT @id=EventId,@type=EventType,@schema=SchemaVersion,@p=Payload
   FROM es.Event WHERE TenantId=@TenantId AND Version=@v+1;
  IF @id IS NULL
  BEGIN
   IF EXISTS(SELECT 1 FROM es.Stream WHERE TenantId=@TenantId AND Version>@v)
      THROW 51102,'Missing stream event',1;
   COMMIT; SELECT CAST(0 AS bit) AS Applied; RETURN;
  END;
  IF @schema<>1 THROW 51103,'Unsupported schema',1;
  INSERT qry.Inbox VALUES(@TenantId,@Generation,@id,@v+1);
  IF @type='LedgerOpened' AND @v=0
  BEGIN
   INSERT qry.Balance VALUES(@TenantId,@Generation,1,CONVERT(bigint,JSON_VALUE(@p,'$.a'))),
    (@TenantId,@Generation,2,CONVERT(bigint,JSON_VALUE(@p,'$.b')));
  END
  ELSE IF @type='TransferPosted' AND @v>0
  BEGIN
   DECLARE @s int=TRY_CONVERT(int,JSON_VALUE(@p,'$.sourceId')),
    @d int=TRY_CONVERT(int,JSON_VALUE(@p,'$.destinationId')),
    @c bigint=TRY_CONVERT(bigint,JSON_VALUE(@p,'$.cents'));
   IF @s IS NULL OR @d IS NULL OR @c IS NULL OR @s NOT IN(1,2) OR @d NOT IN(1,2)
      OR @s=@d OR @c NOT BETWEEN 1 AND 150000 THROW 51104,'Invalid event',1;
   UPDATE qry.Balance SET Cents=Cents-@c WHERE TenantId=@TenantId AND Generation=@Generation AND AccountId=@s;
   IF @@ROWCOUNT<>1 THROW 51105,'Source missing',1;
   UPDATE qry.Balance SET Cents=Cents+@c WHERE TenantId=@TenantId AND Generation=@Generation AND AccountId=@d;
   IF @@ROWCOUNT<>1 THROW 51106,'Destination missing',1;
  END
  ELSE THROW 51107,'Unexpected event',1;
  IF (SELECT SUM(Cents) FROM qry.Balance WHERE TenantId=@TenantId AND Generation=@Generation)<>150000
      THROW 51108,'Control total mismatch',1;
  IF @InjectFailure=1 THROW 51109,'Injected projection failure',1;
  UPDATE qry.Progress SET Version=@v+1 WHERE TenantId=@TenantId AND Generation=@Generation;
  COMMIT;
  SELECT CAST(1 AS bit) AS Applied;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE VIEW qry.CurrentBalance AS
 SELECT b.TenantId,b.AccountId,b.Cents,p.Version
 FROM qry.Balance b JOIN qry.ActiveGeneration g ON g.TenantId=b.TenantId AND g.Generation=b.Generation
 JOIN qry.Progress p ON p.TenantId=b.TenantId AND p.Generation=b.Generation;
GO
```

This is an ordered pull subscription, not a broker consumer. Repeated calls advance exactly one next event when present. For broker delivery, accept an explicit envelope: lock the destination checkpoint, check inbox for matching event identity and payload digest, reject same identity with changed data, require next contiguous version, insert inbox/apply/advance in one transaction. If the delivered version is already applied, verify its persisted identity before acknowledging. Do not simply call ApplyNext and acknowledge an arbitrary broker message. Use snapshot isolation or a single consistent statement for queries spanning multiple projection rows if a consistent checkpoint and balances are needed.

### Lab F — read API and explicit authorization

Add an EF Core keyless read mapping. Production must enforce account ownership as well as tenant authorization. This sample assumes a trusted issuer grants ledger-wide access to the authenticated tenant; it is not suitable for retail customer accounts without finer authorization.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class BalanceRow
{
    public int TenantId {get;set;}
    public int AccountId {get;set;}
    public long Cents {get;set;}
    public long Version {get;set;}
}
public sealed class ReadDb(DbContextOptions<ReadDb> options):DbContext(options)
{
    public DbSet<BalanceRow> Balances => Set<BalanceRow>();
    protected override void OnModelCreating(ModelBuilder b) =>
        b.Entity<BalanceRow>().HasNoKey().ToView("CurrentBalance","qry");
}
```

`Program.cs` (top-level statements):

```csharp
using Bank.Domain;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using System.Security.Claims;
var builder=WebApplication.CreateBuilder(args);
var cs=builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Missing DB configuration");
builder.Services.AddSingleton(new EventStore(cs));
builder.Services.AddDbContext<ReadDb>(o=>o.UseSqlServer(cs));
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o=>{
    o.Authority=builder.Configuration["Auth:Authority"] ?? throw new InvalidOperationException("Missing authority");
    o.Audience=builder.Configuration["Auth:Audience"] ?? throw new InvalidOperationException("Missing audience");
    o.MapInboundClaims=false;
});
builder.Services.AddAuthorizationBuilder()
    .AddPolicy("post",p=>p.RequireAuthenticatedUser().RequireClaim("permission","ledger.post"))
    .AddPolicy("read",p=>p.RequireAuthenticatedUser().RequireClaim("permission","ledger.read"));
builder.Services.AddProblemDetails();
var app=builder.Build();
app.UseExceptionHandler(); app.UseAuthentication(); app.UseAuthorization();
app.MapPost("/v1/transfers",async (Transfer t,ClaimsPrincipal user,EventStore store,CancellationToken ct)=>{
    if(!int.TryParse(user.FindFirstValue("tenant_id"),out int tenant) || tenant<=0) return Results.Forbid();
    if(t.RequestId==Guid.Empty || t.ExpectedVersion<1 || t.Cents<=0 || t.Cents>150000
       || t.SourceId is not (1 or 2) || t.DestinationId is not (1 or 2) || t.SourceId==t.DestinationId)
       return Results.BadRequest();
    try { var v=await store.Post(tenant,t,ct); return Results.Ok(new {t.RequestId,Version=v}); }
    catch(SqlException ex) when(ex.Number is 51003 or 51004 or 51005)
    { return Results.Problem(statusCode:409,title:"Transfer conflict or insufficient funds"); }
    catch(SqlException ex) when(ex.Number==51002) {return Results.NotFound();}
}).RequireAuthorization("post");
app.MapGet("/v1/accounts/{accountId:int}",async (int accountId,long? minVersion,ClaimsPrincipal user,ReadDb db,CancellationToken ct)=>{
    if(!int.TryParse(user.FindFirstValue("tenant_id"),out int tenant) || tenant<=0) return Results.Forbid();
    if(accountId is not (1 or 2) || minVersion is <0) return Results.BadRequest();
    var row=await db.Balances.AsNoTracking().SingleOrDefaultAsync(x=>x.TenantId==tenant&&x.AccountId==accountId,ct);
    if(row is null || row.Version<(minVersion??0))
        return Results.Json(new {status="projection-pending",version=row?.Version??0},statusCode:202);
    return Results.Ok(new {row.AccountId,row.Cents,row.Version});
}).RequireAuthorization("read");
app.Run();
public partial class Program { }
```

The minimum version is scoped to this tenant stream. Return 202 only as a documented polling contract for this known account universe; in general distinguish nonexistent accounts from lag. Cap client polling, use Retry-After if appropriate, and avoid exposing existence across tenants. An unknown commit is resolved by retrying the same business payload and request ID; the API does not automatically retry all exceptions. Authentication and authorization claims must be validated against real issuer policy. Add a privileged authoritative version endpoint or supply the last known version from a receipt to clients; do not rely on a stale projection for available-funds decisions.

### Lab G — snapshots, event upcasting and deterministic tests

Use xUnit project referencing Bank.Domain. Add golden event fixtures and compare full replay to snapshot-plus-tail. Snapshot serialization example: serialize the Ledger record with System.Text.Json; save only after verifying tenant and exact event version. Load with matching reducer version, validate all invariants and fall back to full replay on incompatibility. Snapshot corruption detection requires stronger checksum/authenticity controls than JSON validation; a checksum is not a substitute for trusted storage. The core adapter deliberately uses full replay.

```csharp
using Bank.Domain;
using Xunit;
public class ReplayTests
{
    static StoredEvent E(long v,string type,int schema,string json) => new(1,v,Guid.NewGuid(),type,schema,json);
    [Fact] public void HistoricalSchemasHaveSameMeaning()
    {
        var opened=Ledger.Empty.Apply(E(1,"LedgerOpened",1,"""{"a":100000,"b":50000}"""));
        var v1=E(2,"TransferPosted",1,"""{"sourceId":1,"destinationId":2,"cents":12500}""");
        var v2=E(2,"TransferPosted",2,"""{"from":1,"to":2,"amountMinor":12500}""");
        Assert.Equal(opened.Apply(v1),opened.Apply(v2));
        Assert.Equal(new Ledger(2,87500,62500),opened.Apply(v1));
        Assert.Equal(opened.Apply(v1),Ledger.Replay(1,new[]{E(1,"LedgerOpened",1,"""{"a":100000,"b":50000}"""),v1}));
        Assert.Throws<InvalidDataException>(()=>opened.Apply(v1 with {Version=3}));
        Assert.Throws<InvalidDataException>(()=>opened.Apply(v1 with {SchemaVersion=99}));
    }
}
```

Property-based exercise: generate legal transfers deterministically from a seeded random generator in the test only; after each accepted transfer assert nonnegative balances, contiguous versions and sum 150000. Repeat same stream under different culture and clock settings; results must be identical. Test negative values, overflow, malformed JSON and snapshot versions ahead of stream head. Measure replay time across 10, 100, 1000 and 10000 events; compare snapshot intervals without inventing results.

### Lab H — outbox leasing and poison event handling

```sql
CREATE OR ALTER PROCEDURE es.ClaimOutbox @LeaseToken uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 IF @LeaseToken IS NULL THROW 51200,'Lease required',1;
 ;WITH candidates AS (
  SELECT TOP(20) * FROM es.Outbox WITH(UPDLOCK,READPAST,ROWLOCK,READCOMMITTEDLOCK)
  WHERE SentAt IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
  ORDER BY EventId
 )
 UPDATE candidates SET LeaseToken=@LeaseToken,LeaseUntil=DATEADD(second,60,SYSUTCDATETIME()),Attempts=Attempts+1
 OUTPUT inserted.EventId,inserted.LeaseToken,inserted.LeaseUntil;
END;
GO
CREATE OR ALTER PROCEDURE es.MarkSent @EventId uniqueidentifier,@LeaseToken uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 UPDATE es.Outbox SET SentAt=SYSUTCDATETIME(),LeaseToken=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND LeaseToken=@LeaseToken AND SentAt IS NULL AND LeaseUntil>SYSUTCDATETIME();
 IF @@ROWCOUNT<>1 THROW 51201,'Lease lost or expired',1;
END;
GO
```

Claim runs as an autocommit statement; do not publish until claim is committed and result returned. Fetch immutable event by ID and translate to a minimal published contract. Await confirmed broker acceptance; mark sent using lease token. On timeout, outcome is unknown; same event ID is reused. Lease token fences database acknowledgement, not the external broker publication. GUID order here is only a work selection heuristic, not stream ordering; this relay is unsuitable for ordered external delivery without per-stream serialization or consumer gap recovery. For throughput add a pending-work index after measuring; use bounded retry backoff, lease renewal, attempt thresholds and explicit durable quarantine table. The lab intentionally omits actual broker configuration and quarantine implementation.

Production DLQ record: subscription, tenant/partition, event ID, version, schema, payload reference, error class, first/last failure, attempts, operator decision and audit trail. Do not leak PII in diagnostics. Pause the affected ordered partition on poison events, deploy a fix, replay from last contiguous checkpoint, verify totals, then resume. Avoid infinite retries and silent advancement.

### Lab I — multi-session tests and failure injection

Run in a fresh database. Initial tenant 1 balances 100000/50000 cents, version 1. In two sessions submit different requests at expected version 1 (each debits 80000). Exactly one can commit; the other gets 51004 (or fails later after reevaluation). In each session:

```sql
EXEC es.PostTransfer 1,'00000000-0000-0000-0000-000000000101',1,1,2,80000;
-- Session B uses ...0102 instead of ...0101; otherwise same arguments.
```

Regardless of execution order, one transfer commits at version 2, leaving 20000/130000. Repeat the winning request with original payload and expected version: version 2 is returned with no new event. Retry losing request with expected version 2: insufficient funds. Retry winning request with changed cents: payload conflict. Use distinct request ID for the next failure test:

```sql
EXEC es.PostTransfer 1,'00000000-0000-0000-0000-000000000103',2,2,1,1000,1;
-- Expected 51007; head and counts unchanged.
SELECT * FROM es.Stream;
SELECT TenantId,Version,EventType,Payload FROM es.Event ORDER BY TenantId,Version;
SELECT * FROM es.Receipt;
SELECT * FROM es.Outbox;
EXEC qry.ApplyNext 1,1; -- opening
EXEC qry.ApplyNext 1,1,1; -- injected failure, progress remains 1
EXEC qry.ApplyNext 1,1; -- succeeds, version 2
EXEC qry.ApplyNext 1,1; -- no work
SELECT * FROM qry.CurrentBalance WHERE TenantId=1;
```

Lost acknowledgment test: execute a valid command from a test client, deliberately discard response after confirmed commit, retry identical request. This simulates a lost application response, not a real network fault during SQL commit. For actual ambiguous commit, use isolated network fault injection and verify receipt against the authoritative primary after reconnect; absence on a stale replica is not proof of failure. Broker crash test: claim, simulate publish, omit mark, wait for lease expiry or adjust lease in isolated test fixture, reclaim with new token, verify old token cannot mark. Duplicate delivery must be deduplicated at destination.

### Lab J — rebuild and reconciliation

For an offline exercise stop writers and projectors for tenant 1, create a shadow generation, replay until no work, then compare exact accounts, not just total. The following script assumes Lab I results and generation 1 is fully caught up. In production compare against authoritative replay at a consistent cut, not an unverified old projection.

```sql
INSERT qry.Progress(TenantId,Generation) VALUES(1,2);
EXEC qry.ApplyNext 1,2;
EXEC qry.ApplyNext 1,2;
IF EXISTS(SELECT AccountId,Cents FROM qry.Balance WHERE TenantId=1 AND Generation=1
 EXCEPT SELECT AccountId,Cents FROM qry.Balance WHERE TenantId=1 AND Generation=2)
 OR EXISTS(SELECT AccountId,Cents FROM qry.Balance WHERE TenantId=1 AND Generation=2
 EXCEPT SELECT AccountId,Cents FROM qry.Balance WHERE TenantId=1 AND Generation=1)
 THROW 51300,'Generation mismatch',1;
IF NOT EXISTS(SELECT 1 FROM qry.Progress p JOIN es.Stream s ON s.TenantId=p.TenantId
 WHERE p.TenantId=1 AND p.Generation=2 AND p.Version=s.Version)
 THROW 51301,'Not caught up',1;
IF NOT EXISTS(SELECT 1 FROM qry.Balance WHERE TenantId=1 AND Generation=2 AND AccountId=1 AND Cents=20000)
 OR NOT EXISTS(SELECT 1 FROM qry.Balance WHERE TenantId=1 AND Generation=2 AND AccountId=2 AND Cents=130000)
 THROW 51302,'Authoritative fixture mismatch',1;
UPDATE qry.ActiveGeneration SET Generation=2 WHERE TenantId=1 AND Generation=1;
SELECT * FROM qry.CurrentBalance WHERE TenantId=1;
```

For online rebuild: create independent generation and checkpoint, take consistent source cut, replay through a known high-water position, tail while live processing continues, establish a short fenced cutover boundary, verify matching positions and exact business state, atomically change routing, and continue processing the new generation. Keep old generation only as a fallback if it remains caught up or can catch up before switching. Do not publish historical side effects during rebuild. A separate database needs a routing and recovery protocol, not just a local UPDATE.

```mermaid
flowchart LR
 E[(Authoritative history)] --> A[Active generation]
 E --> B[Shadow generation]
 B --> C[Catch up to fenced cut]
 C --> D[Reconcile identities and amounts]
 D --> F[Atomic routing switch]
 F --> G[New active generation]
```

Cleanup: stop application and workers, preserve necessary measurements, then drop only the disposable lab database using a separately reviewed command. Never run a production cleanup with this lab name substituted.

## 06. Enterprise scenarios

| Domain | Suggested authority | Event design | Critical safeguard |
|---|---|---|---|
| Internal ledger | event stream or relational journal | balanced JournalPosted | same currency and atomic legs |
| External payments | durable workflow + ledger | Submitted, Confirmed, OutcomeUnknown | never infer failure from timeout |
| Settlement | state + event history | obligation and settlement facts | reconciliation by external reference |
| Fraud review | state + notification | CaseAssigned, DecisionRecorded | model version and privacy |
| Customer profile | state-based | minimal CustomerChanged | erasure and access control |
| Account statements | derived projection | ordered posting facts | stable posting IDs and completeness |

Cross-account consistency: the lab uses one tenant ledger stream. A production bank may keep an authoritative double-entry journal with balanced transactions and transactionally maintained available-funds guards, even if individual payment aggregates are event sourced. Do not move debit and credit to independent streams merely for scalability without proving the atomicity or reservation protocol. Across different currencies, persist conversion details and balance each currency with explicit clearing accounts. Reversals link to the original journal and preserve immutable history. External rail submission needs stable external idempotency references and reconciliation; no broker guarantee proves an external debit happened exactly once.

Event contracts: internal `TransferPosted` may include account references, amount, policy and journal IDs. A published `PaymentStatusChanged.v1` may expose only an authorized payment identifier and status. Do not distribute customer names, full account numbers or sensitive screening attributes. Design separate integration contract ownership and versioning.

## 07. Performance, security and operations

### Capacity and benchmarking

At 500 transfers/s with one 800-byte modeled retained event, daily events = 43.2 million; payload bytes = 34.56 GB/day (decimal). Thirty days = 1.0368 TB before row/index overhead, logs, replicas, snapshots, backups or outbox. If a replay applies 20000 events/s, a 100000-event stream requires about 5 s of reducer work alone; snapshot every 1000 events bounds normal tail replay to roughly 50 ms of reducer work assuming snapshots stay current. These are hypothetical inputs, not measured results. The SQL full-history invariant check grows with stream length and is a deliberately visible scalability bottleneck.

At arrival rate 1000 events/s and projector capacity 1250/s, a 5-minute outage creates 300000 pending events; drain at 250/s takes 1200 s (20 min). If capacity is not greater than arrival, backlog never drains under constant load. Partition skew can make an apparently healthy aggregate capacity insufficient. Mean concurrent database operations = throughput × mean connection occupancy (seconds); 500/s × 0.04 s = 20 mean occupied connections, not a pool-size recommendation.

Benchmark protocol: use identical synthetic command mixes and stream lengths, warm and cold application caches separately, hold hardware and isolation constant, capture p50/p95/p99 and errors, allocations, CPU, logical reads, log bytes, waits, conflict rates, queue age and replay correctness. Run repeated trials and compare distributions. Record event size and partition skew. Use `SET STATISTICS IO,TIME ON`, actual execution plans, Query Store and application tracing. Never clear shared production caches for benchmarks.

```sql
SET STATISTICS IO,TIME ON;
SELECT Version,EventType,SchemaVersion,Payload FROM es.Event
 WHERE TenantId=1 AND Version>0 ORDER BY Version;
SET STATISTICS IO,TIME OFF;
SELECT s.TenantId,s.Version AS Head,p.Version AS Applied,s.Version-p.Version AS Lag
FROM es.Stream s JOIN qry.ActiveGeneration g ON g.TenantId=s.TenantId
JOIN qry.Progress p ON p.TenantId=g.TenantId AND p.Generation=g.Generation;
SELECT COUNT_BIG(*) AS Pending, MIN(e.RecordedAt) AS OldestPending
FROM es.Outbox o JOIN es.Event e ON e.EventId=o.EventId WHERE o.SentAt IS NULL;
```

| Experiment | Baseline | Candidate | Evidence to collect |
|---|---|---|---|
| Rehydrate | full history | snapshot + tail | latency, CPU, reads, identical state |
| Append | full SQL history validation | maintained guard | conflict rate, correctness, log bytes |
| Project | one event/transaction | bounded batch | throughput, lag, atomicity |
| Relay | unindexed polling | pending index | reads, lock waits, write cost |
| Read | replay | projection | freshness and latency |
| Recovery | cold rebuild | parallel partitions | duration, exact reconciliation |

All measured fields are intentionally blank until execution. Use a load harness with stable request IDs per logical request, bounded concurrency and separate counts for business rejection versus infrastructure failures.

### Security, retention and governance

Use TLS with validated certificates, managed identities where available, separate migration/write/read/relay/projector roles and least privilege. Grant EXECUTE on approved procedures and SELECT on necessary views or event-reader APIs; deny direct history mutation by application principals. Ownership chaining and dynamic SQL require explicit review. Administrative access remains powerful: ordinary tables are not immutable against administrators. SQL Server append-only ledger tables can add tamper evidence, with independent digest storage and verification; this does not prove business correctness or replace backups. Protect backup keys and verify clean-room restore.

Retention is a domain and legal decision, not an arbitrary TTL. Keep required authoritative history available for reconstruction, archive with verified integrity and tested retrieval, and ensure privacy policy covers copies, projections, backups, logs and DLQs. Minimize personal data in permanent events; use opaque references to independently governed identity stores. Crypto-shredding may be considered only after legal and security review, including key copies and replay semantics. Do not assume encryption automatically satisfies erasure obligations. Residency applies to replicas, brokers, backups and telemetry as well as the primary database. Record ownership, classification, lineage and access reviews.

### Operational runbooks

| Incident | Immediate action | Recovery evidence |
|---|---|---|
| Stream conflict spike | inspect hot tenant and retry amplification; bound retries | valid commands reevaluated, no duplicate effects |
| Unknown commit | preserve request ID; inspect authoritative receipt | matching payload and committed version |
| Projector lag | inspect capacity, locks, poison events and partition skew | contiguous checkpoint and freshness SLO recovered |
| Poison event | pause affected partition; quarantine metadata | reader fix, replay, exact reconciliation |
| Relay failure | check lease age and broker ack; reclaim expired work | stable event IDs and bounded backlog |
| Snapshot corruption | invalidate affected cache; replay history | identical state from verified history |
| Bad schema deployment | stop incompatible producer; deploy tolerant reader | historical golden fixtures and replay pass |
| DR/failover | fence old writer, restore source and destination appropriately | receipt, event, external payment and checkpoint reconciliation |

Track stream load/append duration, conflict rate, duplicate requests, oldest outbox age, projection lag by partition, last successful checkpoint, DLQ age, replay throughput and reconciliation discrepancies. Correlate logs using opaque request/event IDs; avoid unbounded tenant IDs as metric labels. Alert on stalled progress even if backlog count is small. Define measurable SLOs per use case; e.g., illustrative p99 projection freshness under 5 seconds, never a guarantee for funds authorization. Independent backup/restore tests must consider read model ahead of restored source, lost acknowledged commands and external events already delivered.

## 08. Best practices and anti-patterns

| Anti-pattern | Corrective standard |
|---|---|
| Event sourcing everywhere | justify by historical semantics and cost |
| Event named as command | past-tense committed fact |
| Outbox treated as event store | independent authoritative history |
| Broker treated as permanent archive | explicit retention and replay contract |
| Mutable historical event | append correction |
| Timestamp ordering | stream version or partition offset |
| Max identity checkpoint | contiguous committed position |
| Global ordering assumption | partition-scoped ordering |
| Blind concurrency retry | reload and reevaluate |
| New request ID on retry | preserve business identity |
| Retry changed payload | reject mismatch |
| Projection authorizes funds | authoritative transaction |
| Split atomic journal legs | same consistency boundary |
| Replay sends messages | deterministic side-effect-free reducer |
| Replay uses current exchange rate | persist historical decision |
| Snapshot as authority | validated derived cache |
| Delete history after snapshot | retain required replay source |
| Unknown event silently skipped | pause and resolve |
| CLR type names as contract | stable explicit discriminator |
| Breaking schema in place | version and upcast |
| Publish before commit | atomic outbox |
| Mark sent before ack | confirm broker first |
| Assume exactly-once transport | inbox and idempotency |
| Checkpoint before apply | atomic destination transaction |
| DLQ then skip financial event | stop affected ordered stream |
| Shared consumer DbContext across threads | independent scoped contexts |
| Infinite retries | bounded retry and quarantine |
| PII in immutable event | minimize and govern references |
| Control total alone | exact identity and per-account checks |
| Unfenced generation switch | catch up, reconcile and switch |
| Admin mutation assumed impossible | least privilege and tamper evidence |
| Fake benchmark outcomes | measure actual execution |

## 09. Testing and validation

| Test | Expected evidence |
|---|---|
| Opening replay | exact balances and version |
| Valid transfer | both movements and zero net change |
| Invalid amount | reject without append |
| Same account | reject |
| Insufficient funds | unchanged stream |
| Tenant mismatch | reject replay/access |
| Missing event | fail contiguous replay |
| Unsupported type | fail explicitly |
| Unknown schema | quarantine/pause |
| V1 vs V2 upcast | same state |
| Snapshot + tail | same state as full replay |
| Incompatible snapshot | full replay fallback |
| Corrupt snapshot | detect and rebuild |
| Concurrent expected version | one writer succeeds |
| Concurrent same request | one effect |
| Same ID different payload | conflict |
| Failure after append | head, event, receipt, outbox roll back |
| Lost response | original receipt |
| Deadlock victim | retry bounded entire operation |
| Projector failure | inbox, balances, checkpoint roll back |
| Redelivery | no duplicate effect |
| Out-of-order envelope | no checkpoint advancement |
| Expired relay lease | stale mark rejected |
| Broker outage | durable pending work |
| Poison event | controlled pause and recovery |
| Rebuild | exact balances and versions |
| Cutover with concurrent write | fenced correctness |
| Unauthorized read | 401/403 or documented concealment |
| Tenant isolation | no cross-tenant response |
| Minimum version | stale result not silently returned |
| Financial reconciliation | exact receipts, amounts, versions |
| Restore rehearsal | source history and external effects reconciled |
| Architecture dependency | domain independent of adapters |
| Load and soak | SLO and invariants maintained |

Architecture test (xUnit, in DomainTests project):

```csharp
[Fact]
public void DomainDoesNotReferenceInfrastructure()
{
    var references=typeof(Bank.Domain.Ledger).Assembly.GetReferencedAssemblies();
    Assert.DoesNotContain(references,r=>r.Name!.StartsWith("Microsoft.EntityFrameworkCore")
       || r.Name.StartsWith("Microsoft.Data.SqlClient") || r.Name.StartsWith("Dapper")
       || r.Name.StartsWith("Microsoft.AspNetCore") || r.Name=="Bank.Api");
}
```

Assembly-reference checks are only a coarse guard; also check project files, transitive dependencies and module ownership in CI. Use WebApplicationFactory with test authentication and a real isolated SQL Server database for API integration tests; EF InMemory does not model SQL locks or transaction behavior. Use independent connections and barriers for concurrency, randomized order for stress, and controlled timeouts. Inject failures at boundaries before/after commit and before/after acknowledgement. Record actual outcomes, do not call predicted results verified. Run replay golden fixtures for every event schema in CI and test previous/new reader compatibility during rolling deployments.

## 10. Production readiness checklist

- [ ] Business case for event sourcing and alternatives documented.
- [ ] Aggregate and journal consistency boundaries approved.
- [ ] Tenant and actor ownership enforced.
- [ ] Money units, precision and currency policy explicit.
- [ ] Stable request and event identities defined.
- [ ] Expected-version compare-and-swap verified.
- [ ] Append, receipt and outbox atomic.
- [ ] Historical events immutable to application roles.
- [ ] Append-only or tamper-evident requirements assessed.
- [ ] Reducers deterministic and side-effect-free.
- [ ] Stream gap and unsupported schema handling tested.
- [ ] Event names, versions and metadata catalogued.
- [ ] Historical fixture and upcaster tests pass.
- [ ] Rolling compatibility and producer rollout rehearsed.
- [ ] Snapshot compatibility and fallback verified.
- [ ] Partitioning and ordering guarantees documented.
- [ ] Relay leases, retries and stable IDs tested.
- [ ] Inbox, effect and checkpoint atomic.
- [ ] Duplicate, late and out-of-order delivery tested.
- [ ] Poison event quarantine and operator ownership defined.
- [ ] Projection freshness contract documented.
- [ ] Shadow rebuild and fenced cutover tested.
- [ ] Financial reconciliation checks exact identities and balances.
- [ ] Privacy, residency, retention and archive review complete.
- [ ] Secrets, TLS and least privilege reviewed.
- [ ] Monitoring, alerts and runbooks tested.
- [ ] Capacity and hot-stream benchmarks recorded.
- [ ] Backup restore, failover and external reconciliation rehearsed.
- [ ] Dependency boundaries enforced in CI.
- [ ] Operational owner, escalation and ADR approval recorded.

## 11. Architecture Decision Record

**ADR-BE-010 — Selective event sourcing for historical financial domains**

Status: proposed. Context: banking platform needs replayable financial facts and reliable integration but most CRUD domains do not justify event sourcing. Decision: use state-based persistence plus transactional outbox by default; evaluate event sourcing for explicitly approved historical domains. Use aggregate-scoped stream versions, stable request receipts, deterministic reducers, versioned JSON contracts and derived CQRS projections. Keep financial invariants inside a local atomic consistency boundary. Use snapshots as disposable caches. Store only necessary data in historical events. Use at-least-once integration and transactional consumer deduplication. Start with a shared SQL Server database for the lab; split stores only for justified isolation or scale. SQL full-history validation and tenant-wide stream serialization are teaching choices, not final production topology.

Alternatives: CRUD with temporal/audit history; append-only relational journal with current state; commercial/dedicated event store; state+CDC. Compare replay fidelity, operational complexity, concurrency, retention, recovery and governance. Consequences: stronger historical traceability but permanent compatibility obligations, larger storage, replay testing and eventual read consistency. Review trigger: conflict rate, replay latency, retention constraints, recovery failures or independently measured capacity pressure. Approval requires domain owner, accounting, security/privacy, DBA and platform operations evidence.

Reusable ADR template: ID/title; status/date/owners; business context; invariants and authority; candidate approaches; hard constraints; measured evidence; decision and rationale; consequences and mitigations; migration/recovery plan; validation gates; review triggers; approvers and related ADRs.

## 12. Official references and further reading

Microsoft Learn references (first eight relevant pages were surfaced during research; additional links are supplied for further reading and not individually live-verified):

1. [Event Sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing)
2. [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)
3. [Event-driven architecture style](https://learn.microsoft.com/en-us/azure/architecture/guide/architecture-styles/event-driven)
4. [Transactional outbox example](https://learn.microsoft.com/en-us/azure/architecture/databases/guide/transactional-out-box-cosmos) (Cosmos DB example; SQL lab is independently designed.)
5. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
6. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
7. [System.Text.Json polymorphism](https://learn.microsoft.com/en-us/dotnet/standard/serialization/system-text-json/polymorphism)
8. [SQL Server append-only ledger tables](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-append-only-ledger-tables)
9. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
10. [DbContext configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
11. [Domain events design and implementation](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/domain-events-design-implementation)
12. [Integration event-based communication](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/multi-container-microservice-net-applications/integration-event-based-microservice-communications)
13. [Materialized View pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/materialized-view)
14. [Compensating Transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
15. [Service Bus dead-letter queues](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues)
16. [Service Bus message sessions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-sessions)
17. [Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
18. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
19. [Table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table)
20. [JSON data in SQL Server](https://learn.microsoft.com/en-us/sql/relational-databases/json/json-data-sql-server)
21. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
22. [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
23. [ASP.NET Core JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
24. [EF Core keyless entity types](https://learn.microsoft.com/en-us/ef/core/modeling/keyless-entity-types)
25. [Dapper official repository](https://github.com/DapperLib/Dapper) (non-Microsoft).

Handbook connections: Guide 02 DDD (aggregate ownership), Guide 04 OO/FP (pure reducers), Guide 05 DI (worker scopes), Guide 06 API (idempotency and version contracts), Guide 07 data access, Guide 08 transactions, Guide 09 CQRS (checkpointing and projection generations). SQL Server Handbook Guides 04, 06, 07, 10–14 inform isolation, error handling, security, integration, observability, DevOps, HA/DR and enterprise architecture.

**Validation limits:** code examples are statically authored, not compiled or executed against SQL Server; Mermaid diagrams not render-tested. Core SQL labs use fixed accounts and v1 events; v2 upcasting, actual broker integration, production snapshot storage/validation, online cutover, DLQ persistence and distributed recovery are design exercises. No measured benchmark results or compliance claims. Verify all dependencies and apply production controls before deployment.
