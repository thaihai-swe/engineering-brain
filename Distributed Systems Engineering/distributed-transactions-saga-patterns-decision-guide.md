# Distributed Transactions & Saga Patterns Decision Guide

**Phase 03 — Distributed Systems Engineering Handbook | Guide 05 | ADR-DS-005 (proposed)**

Baseline: C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 (compatibility 160), Redis and Azure Service Bus. All monetary examples use synthetic SGD minor units. This is an engineering guide, not an approved banking implementation. No runtime execution is claimed.

Prerequisites: [Distributed fundamentals](distributed-systems-fundamentals-decision-guide.md), [Communication](distributed-communication-network-protocols-decision-guide.md), [Replication](distributed-data-replication-consistency-decision-guide.md), [Consensus](distributed-consensus-coordination-decision-guide.md), [Backend transactions](backend-application-transaction-management-decision-guide.md), [Backend capstone](backend-enterprise-reference-architecture-decision-guide.md).

## 01 — Core principles and mental models

A distributed transaction spans independently failing resource managers. A business transaction spans obligations, which may include humans, external rails and time delays. Neither a remote HTTP request nor an event publication joins a SQL transaction merely because it runs inside a C# transaction scope.

| Concept | Contract | Failure boundary |
|---|---|---|
| Local ACID | Atomicity, consistency of declared invariants, isolation at selected level, durability | One resource manager |
| Distributed atomicity | All enrolled participants commit or abort the same decision | Coordinator and participants |
| BASE | Basically available, soft state, eventual consistency | Design philosophy, not a formal guarantee |
| Saga | Sequence of locally committed actions with forward recovery or compensation | Each participant independently |
| TCC | Reserve resources, then confirm or cancel according to durable decision | Reservation owner |
| Reconciliation | Independent verification against intended obligations | Business evidence |

Consistency in ACID is not CAP consistency. Serializable isolation is not necessarily linearizability. Local ACID and eventual cross-service consistency can coexist. Durability depends on log persistence and failover contracts. A Saga does not provide global isolation or atomic visibility.

### Banking invariants

Use an immutable request identity scoped by tenant and actor; bind it to canonical business fields. Available funds = book balance minus active holds. A hold changes availability but is not a posted transfer. Each captured payment has two signed subledger postings, whose sum is zero, and whose individual amounts, accounts and currencies match the instruction. An external confirmation is distinct from internal capture. Never release a hold merely because an external response timed out. Unknown is a durable business state, not a transient exception to discard.

```mermaid
flowchart LR
 A[Accept instruction] --> B[Reserve funds locally]
 B --> C[Durable submission intent]
 C --> D[External rail]
 D --> E[Verified confirmation]
 D --> F[Unknown outcome]
 D --> G[Definitive rejection]
 F --> D
 E --> H[Capture hold and post]
 G --> I[Release hold]
 H --> J[Independent reconciliation]
 I --> J
```

A network acknowledgement proves only the contract of the acknowledging layer. SQL commit, broker acceptance, consumer commit, rail acceptance, final settlement and reconciliation are different facts. Persist each where needed. A timeout may occur before dispatch, during remote processing, after commit, or while returning the result. Unless evidence proves nonexecution, do not infer failure.

## 02 — Architecture and internal mechanisms

### 2.1 Two-phase commit (2PC)

Phase one: coordinator requests prepare; each participant validates constraints, writes durable prepare records and promises to obey a later decision. A prepared participant cannot independently abort just because its timer expires. It can retain locks and recovery information. Phase two: if all required votes are yes, coordinator durably records commit; otherwise it records abort. It sends the decision; each participant durably resolves and acknowledges. The coordinator forgets only according to its recovery protocol. Repeated decisions must be safe.

```mermaid
sequenceDiagram
 participant C as Coordinator
 participant A as Resource A
 participant B as Resource B
 C->>A: Prepare X
 C->>B: Prepare X
 A-->>C: Durable YES
 B-->>C: Durable YES
 Note over C: Persist COMMIT decision
 C->>A: Commit X
 C->>B: Commit X
 A-->>C: Ack
 B-->>C: Ack
```

| Crash point | Recovery | Risk |
|---|---|---|
| Before prepare | Abort if protocol establishes no decision | Local work rolled back |
| After one yes vote | Prepared participant queries coordinator | Blocking |
| After all yes votes, before durable decision | Recover coordinator log; follow protocol | Cannot infer commit from yes votes |
| After durable commit, before notification | Resend commit | Temporarily divergent visibility |
| After participant commit, before ACK | Replay commit decision | Duplicate notification |

Presumed abort is a recovery/logging optimization: absence of a transaction record is interpreted as abort only under the defined protocol and retention rules. It is not permission to delete arbitrary coordinator logs. Presumed commit uses a different logging protocol. Heuristic commit/abort is an exceptional unilateral action potentially violating atomicity; heuristic mixed or hazard requires coordinated operator investigation and reconciliation. Do not automatically resolve an in-doubt financial transaction with a new transaction.

### 2.2 Three-phase commit, XA and MSDTC

3PC separates voting, pre-commit and commit. Under bounded communication delays and its specified fail-stop assumptions, the intermediate state can reduce blocking. Under arbitrary partitions or asynchronous delays it does not provide universally safe nonblocking atomic commitment. Consensus-backed commit protocols can replicate the decision authority but do not eliminate resource manager or business constraints. 2PC is not consensus: unanimous willingness to commit is different from majority agreement on a log entry.

XA defines interfaces between a transaction manager and resource managers, including branch identity (XID), start/end, prepare, commit, rollback and recovery. A resource may vote read-only; one-phase optimization is possible for one participating resource. XA is not a generic REST transaction protocol. SQL Server MSDTC coordinates supported enlisted resource managers; network security, recovery, platform/provider compatibility and HA topology must be tested. Modern .NET distributed System.Transactions support is Windows-only per EF Core documentation [M3]. Do not assume a Linux container or arbitrary Redis/broker/API can enlist.

```mermaid
stateDiagram-v2
 [*] --> Active
 Active --> Prepared: YES and durable prepare
 Active --> Aborted: NO or legal abort
 Prepared --> Committed: Durable commit decision
 Prepared --> Aborted: Durable abort decision
 Prepared --> Prepared: Coordinator unavailable
 Committed --> [*]
 Aborted --> [*]
```

### 2.3 Saga orchestration versus choreography

Choreography: services subscribe to events and decide their next local action. Suitable for short, loose collaborations; hidden dependency cycles and global progress diagnosis become difficult. Orchestration: a durable workflow owner records state and issues commands to participants. Centralized logical control does not require a single process; workers can be replicated. Do not centralize all service data into an orchestrator. The coordinator must own workflow state, not participant balances.

```mermaid
flowchart LR
 O[Durable orchestrator] -->|Reserve command| L[Ledger]
 L -->|Reserved event| O
 O -->|Submit command| R[Rail adapter]
 R -->|Confirmed or rejected| O
 O -->|Capture or release| L
 L -->|Finalized event| O
 O --> Q[Reconciliation]
```

Compensable steps can be semantically reversed, e.g. release unused hold. Pivot is a business point beyond which forward recovery is required; it can be external acceptance, not necessarily a local database commit. Retriable steps after pivot must eventually finish or enter governed intervention. Compensation can be in a dependency-based order rather than strict reverse order; independent compensations may run concurrently. A refund is a new authorized instruction, not erasure of the original payment. Never restore an old account snapshot: it overwrites unrelated intervening movements.

### 2.4 TCC, reservations and escrow

Try reserves capacity under local ACID. Confirm converts the reservation into a committed effect. Cancel releases a reservation only if the decision allows it. Persist reservation identity, amount, currency, participant state and outcome. Address empty cancel (cancel arrives before try; tombstone prevents later try), hanging try (late try after cancel), duplicate confirm/cancel and conflicting terminal decisions. A participant must not automatically expire a reservation once an irreversible external obligation might exist. Use deadline to trigger verification, not unconditionally cancel. Escrow partitions rights across owners; sum of allocated rights must not exceed available resources. Reallocation is itself coordinated and fenced. Escrow does not by itself solve external payment duplication.

### 2.5 Saga isolation anomalies

| Anomaly | Example | Control |
|---|---|---|
| Dirty business read | Report treats a pending transfer as settled | Explicit pending/posted views |
| Lost update | Compensation restores an old balance | Delta-based conditional DML |
| Nonrepeatable read | Risk decision becomes stale before reserve | Version and revalidation |
| Write skew | Concurrent Sagas each pass separate limits | Aggregate guard row or serializable boundary |
| Overbooking | Two Sagas each reserve full balance | Atomic availability condition |
| Semantic lock | Payment marked in progress | Durable state and recovery, not indefinite process mutex |

Optimistic concurrency (rowversion / expected version) prevents stale state transition, but retries must reload and evaluate the invariant again. Pessimistic locks are suitable for short local transactions only. Never keep a database transaction open during a rail call. Design commutative updates where valid; financial arithmetic still requires limits and exact instruction matching.

### 2.6 Durable workflow, outbox, inbox and ownership

Record workflow identity, immutable payload, definition version, state, revision, next due time, attempt count, owner, lease expiry, fencing token, correlation and causation identifiers. Each transition persists its outgoing command in the same local transaction. Relay publishes using stable message ID; mark sent after broker acknowledgement. A lost acknowledgement causes duplicate delivery. Consumer writes inbox and effect atomically, then acknowledges broker. A broker deduplication window is an optimization, not permanent business idempotency [M5, M6]. Message order may vary; future-version messages must be deferred or reconciled, not silently dropped. Poison messages require durable quarantine, reason, alert, controlled redrive with original identity. Never mark an unresolved obligation completed because retry budget expired.

```mermaid
sequenceDiagram
 participant S as Source SQL
 participant W as Relay
 participant B as Broker
 participant T as Target SQL
 S->>S: Business state + outbox commit
 W->>B: Publish stable event ID
 B-->>W: Broker ACK
 W->>S: Mark sent with fence
 B->>T: Deliver
 T->>T: Inbox + local effect commit
 T-->>B: ACK after commit
 Note over B,T: Lost ACK permits redelivery; inbox prevents repeated effect
```

Fencing tokens must be compared at the resource boundary, not merely at the worker. Lease expiry is not proof a paused worker stopped. SQL monotonic fence is scoped to job and recovery epoch; restore can regress tokens, so controlled DR must establish a fresh epoch and isolate stale writers. Redis lease owner tokens permit safe release but are not monotonic fences. For external rails that cannot check fences, stable provider idempotency and immutable payload are essential; otherwise automatic retry after uncertainty is unsafe.

Workflow versioning: persist definition version at acceptance; run old definitions until drained, or migrate state using explicit audited transformations. Never reinterpret existing step identifiers. Version event envelopes independently; add compatible fields, preserve meanings, upcast when needed. Use absolute UTC business deadlines plus monotonic local elapsed timers; persisted due times use database clock. Retries use capped exponential backoff with jitter, one retry owner per boundary, bounded concurrency and a durable retry budget. A dead job is not a dead obligation.

## 03 — Capability comparison matrices

| Criterion | Local ACID | 2PC | Saga orchestration | Choreography | TCC |
|---|---|---|---|---|---|
| Global atomic decision | Within store | Enrolled resources | No | No | Business confirm/cancel protocol |
| Isolation | Configured DB | Resource-specific | Explicit semantic controls | Explicit semantic controls | Reserved rights |
| Long human/rail wait | Avoid | Avoid | Suitable | Possible | Suitable with controlled hold |
| Coordinator failure | DB recovery | May block | Resume durable state | Distributed recovery | Recover decision |
| Compensation | Rollback before commit | Abort before decision | Business action | Business action | Cancel reservation |
| External REST rail | No enlistment | Usually unsupported | Suitable | Possible | Only with rail contract |

| Mechanism | Identity | Atomic scope | Limitation |
|---|---|---|---|
| EF SaveChanges | Entity keys | One provider transaction | No remote atomicity |
| TransactionScope | Ambient transaction | Enlisted resources | Escalation/platform limits |
| Outbox/inbox | Stable message IDs | Each database | At-least-once relay |
| Redis lease | Random owner token | Redis command | Expiry/failover |
| SQL fence | Job + epoch + fence | Protected resource transaction | Restore requires epoch |
| Durable workflow engine | Instance + step | Engine state | Activities need idempotency |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Identify business invariant] --> B{One resource manager?}
 B -->|Yes| C[Local ACID]
 B -->|No| D{All participants support atomic enlistment and short work?}
 D -->|Yes| E[Evaluate 2PC and blocking risk]
 D -->|No| F{Can reserve resources?}
 F -->|Yes| G[TCC within durable Saga]
 F -->|No| H{Safe compensation or forward recovery?}
 H -->|Yes| I[Durable Saga]
 H -->|No| J[Redesign boundary or reject workflow]
 G --> K[Reconciliation and failure tests]
 I --> K
 E --> K
 C --> K
```

Prefer local transaction when money movements share a database. Extract independently deployable participants only after identifying cross-boundary invariants and recovery contracts. Choose orchestration when multiple dependent actions, external settlement, deadlines or human intervention matter. Choreography suits independent reactions to a fact, not a complex implicit payment state machine. Evaluate 2PC only if all resource managers support the same protocol, transaction duration is bounded, operators can recover in-doubt transactions and deployment permits it. Choose TCC when resources can be reserved safely. If no reversible action or trustworthy outcome query exists, require manual reconciliation or redesign before automating.

## 05 — Integrated implementation laboratories

### Lab A — Setup and boundaries

Use disposable SQL Server and Redis on a private development network. Never run destructive commands against existing databases. Install .NET 10 SDK and a supported SQL Server host; on ARM Macs use a supported remote x64 test server if the SQL image is unsupported. Use secret environment variables, not checked-in passwords. Suggested structure:

```text
SagaLab/
  Saga.Domain/       # state rules and ports
  Saga.Api/          # acceptance and status
  Saga.Worker/       # durable coordinator
  Saga.Rail/         # independent simulated rail DB
  Saga.Tests/        # real-provider and deterministic tests
  db/core.sql
  db/rail.sql
  db/reconcile.sql
```

```bash
dotnet new sln -n SagaLab
dotnet new classlib -n Saga.Domain -f net10.0
dotnet new web -n Saga.Api -f net10.0
dotnet new worker -n Saga.Worker -f net10.0
dotnet new web -n Saga.Rail -f net10.0
dotnet new xunit -n Saga.Tests -f net10.0
dotnet sln add Saga.Domain Saga.Api Saga.Worker Saga.Rail Saga.Tests
dotnet add Saga.Api package Microsoft.Data.SqlClient
dotnet add Saga.Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Saga.Worker package Microsoft.Data.SqlClient
dotnet add Saga.Worker package StackExchange.Redis
dotnet add Saga.Worker package Azure.Messaging.ServiceBus
dotnet add Saga.Rail package Microsoft.Data.SqlClient
```

Resolve approved patch versions and lock dependencies before CI. Samples below are composable snippets, not a generated full repository. Core uses a single tenant and two internal accounts (customer and clearing); rail simulator has a separate database and no atomic transaction spanning it. No actual payment rail or real customer data. Core states: Reserved, Submitting, Unknown, Confirmed, Rejected, Captured, Released, Review. Rejected is definitive no-effect evidence, not a timeout. Review retains funds and evidence; operator resolution requires separately designed maker-checker workflow.

```mermaid
stateDiagram-v2
 [*] --> Reserved
 Reserved --> Submitting: persist intent
 Reserved --> Released: cancel before dispatch
 Submitting --> Unknown: timeout or crash recovery
 Submitting --> Confirmed: verified acceptance
 Submitting --> Rejected: definitive no effect
 Unknown --> Confirmed: verify original reference
 Unknown --> Rejected: verify definitive rejection
 Unknown --> Review: recovery budget exhausted
 Review --> Confirmed: approved evidence
 Review --> Rejected: approved evidence
 Confirmed --> Captured: atomic posting
 Rejected --> Released: atomic release
 Captured --> [*]
 Released --> [*]
```

### Lab B — Local SQL transaction and durable reservation

Run once on a fresh isolated instance. The stored procedures are transaction owners; callers must not wrap them in ambient transactions. Internal service principal is trusted, not public API input. Amount cap avoids arithmetic overflow with seeded balances; production limits and currency rules are separate.

```sql
CREATE DATABASE SagaDecisionLab;
GO
ALTER DATABASE SagaDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE SagaDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BookMinor bigint NOT NULL CHECK(BookMinor>=0),
 HeldMinor bigint NOT NULL CHECK(HeldMinor>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId),
 CHECK(HeldMinor<=BookMinor));
INSERT dbo.Account VALUES(1,1,100000,0),(1,2,50000,0);
CREATE TABLE dbo.Payment(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 100000000),
 State varchar(16) NOT NULL CHECK(State IN
 ('Reserved','Submitting','Unknown','Confirmed','Rejected','Captured','Released','Review')),
 Revision bigint NOT NULL DEFAULT 1, DefinitionVersion int NOT NULL DEFAULT 1,
 Owner uniqueidentifier NULL, Fence bigint NOT NULL DEFAULT 0,
 LeaseUntil datetime2 NULL, DueUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 Attempt int NOT NULL DEFAULT 0, Evidence nvarchar(200) NULL,
 CONSTRAINT PK_Payment PRIMARY KEY(TenantId,PaymentId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK(SourceId<>DestinationId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 AccountId int NOT NULL, SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,PaymentId,AccountId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL DEFAULT NEWID() PRIMARY KEY,
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL, Revision bigint NOT NULL,
 Kind varchar(32) NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL, Owner uniqueidentifier NULL, Fence bigint NOT NULL DEFAULT 0,
 LeaseUntil datetime2 NULL,
 UNIQUE(TenantId,PaymentId,Revision),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId));
CREATE INDEX IX_Payment_Due ON dbo.Payment(State,DueUtc,LeaseUntil);
GO
CREATE OR ALTER PROC dbo.Reserve
 @TenantId int,@PaymentId uniqueidentifier,@SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @PaymentId IS NULL OR @TenantId<>1 OR @SourceId<>1 OR @DestinationId<>2
    OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 100000000
    THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @old bigint,@src int,@dst int;
  SELECT @old=AmountMinor,@src=SourceId,@dst=DestinationId
   FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @old IS NOT NULL
  BEGIN
   IF @old<>@AmountMinor OR @src<>@SourceId OR @dst<>@DestinationId
    THROW 51002,'Request identity conflict',1;
   COMMIT;
   SELECT PaymentId,State,Revision FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
   RETURN;
  END;
  UPDATE dbo.Account SET HeldMinor=HeldMinor+@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BookMinor-HeldMinor>=@AmountMinor;
  IF @@ROWCOUNT<>1 THROW 51003,'Insufficient available funds',1;
  INSERT dbo.Payment(TenantId,PaymentId,SourceId,DestinationId,AmountMinor,State)
   VALUES(@TenantId,@PaymentId,@SourceId,@DestinationId,@AmountMinor,'Reserved');
  INSERT dbo.Outbox(TenantId,PaymentId,Revision,Kind) VALUES(@TenantId,@PaymentId,1,'Reserved');
  COMMIT;
  SELECT PaymentId,State,Revision FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 END TRY BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK; THROW;
 END CATCH
END;
GO
```

Rejected insufficient-funds requests have no durable receipt in this lab and can be reevaluated later. Production must define whether to persist rejection outcomes. Source and destination are fixed to avoid generalized lock-order complications; production must validate authorization and lock both accounts in stable order. Outbox records a notification for each revision; it is not the authoritative workflow state.

### Lab C — Claim, transition, capture and release

The worker claims due work using one atomic UPDATE. No external call under SQL lock. Lease expiration and current fence are checked after obtaining the row lock at transition. Claim count includes recovery attempts; a production retry scheduler must classify and bound each action separately. Database clock is used; extreme clock jumps affect liveness and lease duration, not the fence comparison. No direct table writes are allowed by production worker grants.

```sql
CREATE OR ALTER PROC dbo.Claim
 @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 ;WITH candidate AS (
  SELECT TOP(1) * FROM dbo.Payment WITH(UPDLOCK,READPAST,ROWLOCK,READCOMMITTEDLOCK)
  WHERE State IN ('Reserved','Submitting','Unknown','Confirmed','Rejected')
    AND DueUtc<=SYSUTCDATETIME() AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
  ORDER BY DueUtc,PaymentId)
 UPDATE candidate SET Owner=@Owner,Fence=Fence+1,
 LeaseUntil=DATEADD(second,30,SYSUTCDATETIME()),Attempt=Attempt+1
 OUTPUT inserted.TenantId,inserted.PaymentId,inserted.State,inserted.Fence,
 inserted.Revision,inserted.AmountMinor,inserted.Attempt;
END;
GO
CREATE OR ALTER PROC dbo.Transition
 @TenantId int,@PaymentId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,
 @ExpectedRevision bigint,@Next varchar(16),@Evidence nvarchar(200)=NULL,
 @DelaySeconds int=0,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @DelaySeconds NOT BETWEEN 0 AND 3600 OR @Next IS NULL THROW 51001,'Invalid transition input',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @state varchar(16),@rev bigint,@actualFence bigint,@actualOwner uniqueidentifier,
   @until datetime2,@amount bigint,@src int,@dst int;
  SELECT @state=State,@rev=Revision,@actualFence=Fence,@actualOwner=Owner,
   @until=LeaseUntil,@amount=AmountMinor,@src=SourceId,@dst=DestinationId
   FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @state IS NULL OR @actualOwner IS NULL OR @Owner IS NULL OR @Fence IS NULL OR @ExpectedRevision IS NULL
     OR @actualOwner<>@Owner OR @actualFence<>@Fence OR @rev<>@ExpectedRevision
     OR @until IS NULL OR @until<=SYSUTCDATETIME() THROW 51004,'Stale ownership',1;
  IF NOT ((@state='Reserved' AND @Next IN ('Submitting','Released')) OR
      (@state IN ('Submitting','Unknown') AND @Next IN ('Unknown','Confirmed','Rejected','Review')) OR
      (@state='Confirmed' AND @Next='Captured') OR (@state='Rejected' AND @Next='Released'))
   THROW 51005,'Illegal transition',1;
  IF @Next IN ('Confirmed','Rejected') AND NULLIF(@Evidence,'') IS NULL
   THROW 51006,'Verified rail evidence required',1;
  IF @Next='Captured'
  BEGIN
   UPDATE dbo.Account SET BookMinor=BookMinor-@amount,HeldMinor=HeldMinor-@amount
    WHERE TenantId=@TenantId AND AccountId=@src AND HeldMinor>=@amount AND BookMinor>=@amount;
   IF @@ROWCOUNT<>1 THROW 51007,'Hold discrepancy',1;
   IF @InjectFailure=1 THROW 51008,'Injected rollback',1;
   UPDATE dbo.Account SET BookMinor=BookMinor+@amount WHERE TenantId=@TenantId AND AccountId=@dst;
   IF @@ROWCOUNT<>1 THROW 51007,'Destination missing',1;
   INSERT dbo.Posting VALUES(@TenantId,@PaymentId,@src,-@amount),(@TenantId,@PaymentId,@dst,@amount);
  END;
  IF @Next='Released'
  BEGIN
   UPDATE dbo.Account SET HeldMinor=HeldMinor-@amount
    WHERE TenantId=@TenantId AND AccountId=@src AND HeldMinor>=@amount;
   IF @@ROWCOUNT<>1 THROW 51007,'Hold discrepancy',1;
  END;
  UPDATE dbo.Payment SET State=@Next,Revision=Revision+1,
   Evidence=COALESCE(@Evidence,Evidence),DueUtc=DATEADD(second,@DelaySeconds,SYSUTCDATETIME()),
   Owner=NULL,LeaseUntil=NULL WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  INSERT dbo.Outbox(TenantId,PaymentId,Revision,Kind) VALUES(@TenantId,@PaymentId,@rev+1,@Next);
  COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

The SQL transition accepts evidence from a trusted adapter; it does not cryptographically verify rail evidence. Never expose it to customers. `Review` is intentionally not automatically claimed; operator resolution is an extension. Cancel-before-dispatch must race through the same row and ownership check, and only Reserved permits it. A crash after Submitting but before network call is safely recovered by sending the same provider identity under the simulator contract. Capture retries are driven by durable Confirmed state; a failed acknowledgement after Capture is resolved by reading state, not a second debit.

### Lab D — Independent rail and idempotency

Separate database (same test instance is convenient, independent failure simulation needs separate host). Rail simulator contract: request key is permanent and binds amount; outcome is immutable. Outcome chosen at first acceptance for demonstration. In production a rail status may be pending, final, disputed or reversed; not-found is not definitive rejection unless provider contract proves no future acceptance. The simulator deliberately has no external side effects.

```sql
CREATE DATABASE SagaRailLab;
GO
USE SagaRailLab;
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

Use Microsoft.Data.SqlClient with typed parameters and cancellation. A rail endpoint can return 503 after executing Submit to emulate lost acknowledgement; the receipt is already durable. The same request returns the same outcome on recovery. Do not expose fault switches in production.

```csharp
// Saga.Rail/Program.cs (loopback test only)
using Microsoft.Data.SqlClient;
using System.Data;
var b = WebApplication.CreateBuilder(args);
var cs = b.Configuration.GetConnectionString("Rail")!;
var app = b.Build();
app.MapPost("/rail/{id:guid}", async (Guid id, RailRequest r, bool? loseAck, CancellationToken ct) =>
{
    if (r.AmountMinor is < 1 or > 100000000) return Results.BadRequest();
    await using var cn = new SqlConnection(cs);
    await cn.OpenAsync(ct);
    await using var cmd = new SqlCommand("dbo.Submit", cn) { CommandType=CommandType.StoredProcedure };
    cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
    cmd.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
    cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=r.AmountMinor;
    var result=(string)(await cmd.ExecuteScalarAsync(ct))!;
    return loseAck==true ? Results.StatusCode(503) : Results.Ok(new RailReply(result,id));
});
app.Run("http://127.0.0.1:5091");
record RailRequest(long AmountMinor);
record RailReply(string Outcome,Guid PaymentId);
```

### Lab E — ASP.NET Core API, EF Core and durable worker

API accepts an explicit request ID, returns 202 with status URI. This is durable acceptance/reservation, not settlement. Use EF Core for read-only projection, SqlClient for transaction-owned procedures. In this lab all tenant identity is fixed; production derives tenant/actor from validated Entra ID and live entitlements and scopes status reads accordingly. Problem Details must not disclose SQL text or raw provider exceptions.

```csharp
// Saga.Api/Program.cs
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using System.Data;
var b=WebApplication.CreateBuilder(args);
var cs=b.Configuration.GetConnectionString("Core")!;
b.Services.AddDbContext<BankDb>(o=>o.UseSqlServer(cs));
b.Services.AddProblemDetails();
var app=b.Build();
app.UseExceptionHandler();
app.MapPost("/payments/{id:guid}", async (Guid id, PayRequest r,CancellationToken ct)=>
{
 if(r.AmountMinor is <1 or >100000000 || id==Guid.Empty) return Results.BadRequest();
 try
 {
  await using var cn=new SqlConnection(cs); await cn.OpenAsync(ct);
  await using var cmd=new SqlCommand("dbo.Reserve",cn){CommandType=CommandType.StoredProcedure};
  cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
  cmd.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
  cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=1;
  cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=2;
  cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=r.AmountMinor;
  await cmd.ExecuteNonQueryAsync(ct);
  return Results.Accepted($"/payments/{id}",new {id});
 }
 catch(SqlException e) when(e.Number==51002){return Results.Problem(statusCode:409,title:"Request identity conflict");}
 catch(SqlException e) when(e.Number==51003){return Results.Problem(statusCode:409,title:"Insufficient available funds");}
 catch(SqlException){return Results.Problem(statusCode:503,title:"Outcome not verified; query original payment ID");}
});
app.MapGet("/payments/{id:guid}",async (Guid id,BankDb db,CancellationToken ct)=>
{
 var p=await db.Payments.AsNoTracking().Where(x=>x.TenantId==1&&x.PaymentId==id)
 .Select(x=>new{x.PaymentId,x.AmountMinor,x.State,x.Revision}).SingleOrDefaultAsync(ct);
 return p is null?Results.NotFound():Results.Ok(p);
});
app.Run("http://127.0.0.1:5090");
record PayRequest(long AmountMinor);
class PaymentRow { public int TenantId{get;set;} public Guid PaymentId{get;set;}
 public long AmountMinor{get;set;} public string State{get;set;}=""; public long Revision{get;set;} }
class BankDb(DbContextOptions<BankDb> options):DbContext(options)
{
 public DbSet<PaymentRow> Payments=>Set<PaymentRow>();
 protected override void OnModelCreating(ModelBuilder m){m.Entity<PaymentRow>().ToTable("Payment","dbo").HasKey(x=>new{x.TenantId,x.PaymentId});}
}
```

Worker orchestration algorithm (C# excerpt; implement SQL adapter using typed parameters, Claim output mapping and Transition above). Claim returns null when no job. Each iteration performs one durable transition and releases lease. A crash between rail reply and local transition repeats the original rail request. Calls have a deadline shorter than lease; pauses can still exceed lease, so SQL fence is mandatory. Unknown attempts reach Review rather than releasing funds. Confirmed and Rejected must finish locally even when external retry budget exhausted.

```csharp
record Claim(int TenantId,Guid PaymentId,string State,long Fence,long Revision,long AmountMinor,int Attempt);
record RailResult(string Outcome,Guid PaymentId);
interface IStore
{
 Task<Claim?> ClaimAsync(Guid owner,CancellationToken ct);
 Task MoveAsync(Claim c,Guid owner,string next,string? evidence,int delay,CancellationToken ct);
}
interface IRail { Task<RailResult> SubmitAsync(Guid id,long amount,CancellationToken ct); }
sealed class SagaRunner(IStore store,IRail rail)
{
 public async Task<bool> Tick(Guid owner,CancellationToken stop)
 {
  var c=await store.ClaimAsync(owner,stop);
  if(c is null)return false;
  async Task Move(string state,string? evidence=null,int delay=0)
    =>await store.MoveAsync(c,owner,state,evidence,delay,stop);
  switch(c.State)
  {
   case "Reserved": await Move("Submitting"); break;
   case "Confirmed": await Move("Captured"); break;
   case "Rejected": await Move("Released"); break;
   case "Submitting": case "Unknown":
    if(c.Attempt>12){await Move("Review");break;}
    RailResult? result=null;
    using(var deadline=CancellationTokenSource.CreateLinkedTokenSource(stop))
    {
     deadline.CancelAfter(TimeSpan.FromSeconds(5));
     try {result=await rail.SubmitAsync(c.PaymentId,c.AmountMinor,deadline.Token);}
     catch(HttpRequestException) { }
     catch(OperationCanceledException) when(!stop.IsCancellationRequested) { }
    }
    if(result is not null && result.PaymentId==c.PaymentId && result.Outcome is "Confirmed" or "Rejected")
     await Move(result.Outcome,$"simulator:{result.PaymentId}:{result.Outcome}");
    else await Move("Unknown",delay:Random.Shared.Next(1,Math.Min(300,1<<Math.Min(c.Attempt,8))+1));
    break;
   default: throw new InvalidOperationException("Unknown workflow state");
  }
  return true;
 }
}
```

Implement IRail with IHttpClientFactory, fixed trusted base address, JSON content, EnsureSuccessStatusCode, response validation and cancellation; disable unsafe automatic retries. Worker loop calls Tick, delays 250 ms when empty; catches classified transient SQL exceptions with bounded backoff, records stale-fence conflicts and continues, fails readiness on persistent schema errors. Scope each EF DbContext independently. Do not launch detached tasks. Shutdown stops claiming, allows bounded in-flight completion and lets leases expire if necessary. Persist retry budgets separately from claim counts in production.

### Lab F — TransactionScope, 2PC and deterministic simulation

Local EF Core transaction: use `BeginTransactionAsync`, perform related SaveChanges operations, commit; use provider execution strategy to retry entire unit only if replay-safe. EF savepoints are provider-dependent; SQL Server MARS prevents automatic savepoints. An externally owned transaction cannot wrap the core stored procedures. For supported Windows MSDTC integration test only, open two independently enlisted SQL connections in a TransactionScope with async flow enabled; verify actual promotion using TransactionInformation.DistributedIdentifier and test coordinator crash. Do not use this to coordinate HTTP or Redis.

```csharp
using System.Transactions;
// Windows-only opt-in for supported distributed transaction scenarios.
if (!OperatingSystem.IsWindows()) throw new PlatformNotSupportedException();
TransactionManager.ImplicitDistributedTransactions=true;
using var scope=new TransactionScope(TransactionScopeOption.Required,
 new TransactionOptions{IsolationLevel=IsolationLevel.ReadCommitted,Timeout=TimeSpan.FromSeconds(10)},
 TransactionScopeAsyncFlowOption.Enabled);
// Open two supported enlisted connections, execute test DML, close/dispose them.
// Confirm promotion occurred; Complete votes success, disposal finishes the scope.
scope.Complete();
```

Deterministic teaching model (not a recovery protocol): enumerate coordinator decision, delivery and crash combinations. A participant that voted yes stays Prepared until decision. Assert no Commit and Abort coexist under a single durable decision. Inject a heuristic abort after commit to show why unilateral decisions violate atomicity. For actual SQL diagnostics inspect `sys.dm_tran_active_transactions`, `sys.dm_tran_session_transactions`, `sys.dm_tran_locks`; review DTC logs and UOW. Do not run KILL UOW resolution without approved decision evidence.

### Lab G — Messaging, outbox, inbox and Redis

Use Service Bus Standard/Premium or equivalent broker configured with a queue and DLQ; duplicate detection is optional and finite. Use `Azure.Messaging.ServiceBus` (current SDK). Relay claim should atomically assign owner and fence using the same pattern as dbo.Claim, filter SentUtc IS NULL, order by CreatedUtc, and add an index on pending rows. Publish outside SQL transaction. Mark sent with predicate EventId, Owner, Fence, unexpired lease, SentUtc IS NULL. Check affected row count. Stable message envelope includes EventId, TenantId, PaymentId, Revision, Kind, schema version; notification contains no secrets. Never assume ordering across partitions or workers.

```csharp
// Relay excerpt: row is a previously claimed durable outbox record.
var message=new Azure.Messaging.ServiceBus.ServiceBusMessage(
 System.Text.Json.JsonSerializer.Serialize(rowEnvelope))
 {MessageId=eventId.ToString("D"),ContentType="application/json",Subject="PaymentStateChanged"};
await sender.SendMessageAsync(message,ct);
// Call fenced MarkSent only after acknowledgement; crash here causes safe redelivery.
```

Consumer example for an independent projection database. This projection records highest observed revision; it intentionally does not reconstruct balance from notifications. For ordered delta projection require contiguous versions and gap recovery instead. Inbox stores exact envelope fields so a reused identity with changed payload is rejected. Receive lock can expire; commit first, then acknowledge. Acknowledge failure is not rollback.

```sql
CREATE TABLE dbo.Inbox(EventId uniqueidentifier PRIMARY KEY,TenantId int NOT NULL,
 PaymentId uniqueidentifier NOT NULL,Revision bigint NOT NULL,Kind varchar(32) NOT NULL);
CREATE TABLE dbo.PaymentView(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(32) NOT NULL,PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.ApplyNotice @EventId uniqueidentifier,@TenantId int,
 @PaymentId uniqueidentifier,@Revision bigint,@Kind varchar(32)
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 BEGIN TRY BEGIN TRAN;
 IF EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId)
 BEGIN
 IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WHERE EventId=@EventId AND TenantId=@TenantId
 AND PaymentId=@PaymentId AND Revision=@Revision AND Kind=@Kind)
 THROW 51200,'Envelope conflict',1;
 COMMIT; RETURN;
 END;
 INSERT dbo.Inbox VALUES(@EventId,@TenantId,@PaymentId,@Revision,@Kind);
 IF EXISTS(SELECT 1 FROM dbo.PaymentView WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId)
 UPDATE dbo.PaymentView SET Revision=@Revision,Kind=@Kind WHERE TenantId=@TenantId AND PaymentId=@PaymentId AND Revision<@Revision;
 ELSE INSERT dbo.PaymentView VALUES(@TenantId,@PaymentId,@Revision,@Kind);
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Service Bus processor set AutoCompleteMessages=false, bounded MaxConcurrentCalls, validate envelope and authorize producer; execute ApplyNotice then CompleteMessageAsync. Permanent schema errors dead-letter with sanitized reason. On transient failure abandon or allow lock expiry according to configured retry policy. Review DLQ age and preserve original identity when redriving; broker deduplication window can suppress reused IDs, so separate transport redrive identifier from business event ID if needed. Never use broker DLQ as the only financial record.

Redis advisory lease can reduce concurrent status polling. `SET key randomToken NX PX 10000`; release using Lua below, only if owner token matches. Reuse ConnectionMultiplexer, TLS/ACL in production. Redis outage must not bypass SQL authority; it may disable optimization or reduce polling rate. No Redis lease around balance checks.

```lua
if redis.call('GET',KEYS[1]) == ARGV[1] then
 return redis.call('DEL',KEYS[1])
end
return 0
```

### Lab H — Multi-session tests and failure injection

Reset by recreating disposable databases for independent scenarios. Run two clients with the same ID and amount: exactly one Payment row and one hold. Change amount with same ID: 409 and no extra hold. Two distinct S$800 reservations against S$1000: only one succeeds, held=80000, book=100000, available=20000. Use independent SQL connections and barrier start; repeat with different seeds, but don't claim all interleavings are covered. For a deterministic block, session A holds an update lock on account 1 in an explicit transaction; session B calls Reserve; observe blocking, release A, assert resulting state. Never use sleeps as sole synchronization.

```sql
-- Session A, fresh lab; claim a previously reserved payment.
DECLARE @worker uniqueidentifier=NEWID();
SELECT @worker AS Worker;
EXEC dbo.Claim @worker;
-- Record output fence and revision. Pause until lease expires.
-- Session B: claim using a different owner after expiry.
-- Session A: try Transition with original owner/fence/revision; expect 51004.
```

Inject `@InjectFailure=1` on Confirmed -> Captured; verify debit, credit, postings and state all roll back. Stop worker after Rail Submit commits but before Transition; restart after lease expiration, verify the same rail receipt and one capture. Stop broker after publication; outbox persists. Stop consumer after SQL commit before ACK; redelivery does not reapply. Kill Redis; financial outcome unaffected. Force 503 after rail commit; Unknown retains hold. Pause worker beyond lease; successor uses higher fence. Test explicit rejection using fresh funds sufficient for amount 95000 (simulator threshold 90000); expect Released with no postings. Use separate fresh databases for each fault. Chaos drills must use synthetic funds, isolated network, approved stop thresholds and restore steps.

### Lab I — Independent reconciliation and architecture tests

Run on quiesced dataset or transactionally consistent snapshot; cross-database rail reconciliation requires matching cutoff/manifest, not arbitrary simultaneous queries. Every discrepancy query should return zero rows. These checks assume fixed opening balances and no other movements.

```sql
-- Core: exact posting shape, including wrong account/amount despite zero sum.
SELECT p.PaymentId FROM dbo.Payment p
OUTER APPLY(SELECT COUNT(*) AS C,COALESCE(SUM(SignedMinor),0) AS Net,
 COALESCE(SUM(CASE WHEN AccountId=p.SourceId AND SignedMinor=-p.AmountMinor THEN 1 ELSE 0 END),0) AS Debit,
 COALESCE(SUM(CASE WHEN AccountId=p.DestinationId AND SignedMinor=p.AmountMinor THEN 1 ELSE 0 END),0) AS Credit
 FROM dbo.Posting j WHERE j.TenantId=p.TenantId AND j.PaymentId=p.PaymentId) x
WHERE (p.State='Captured' AND (x.C<>2 OR x.Net<>0 OR x.Debit<>1 OR x.Credit<>1))
 OR (p.State<>'Captured' AND x.C<>0);
-- Holds must correspond to unresolved instructions.
SELECT a.* FROM dbo.Account a OUTER APPLY(
 SELECT COALESCE(SUM(AmountMinor),0) AS ExpectedHold FROM dbo.Payment p
 WHERE p.TenantId=a.TenantId AND p.SourceId=a.AccountId AND p.State NOT IN ('Captured','Released')) h
WHERE a.HeldMinor<>h.ExpectedHold;
SELECT a.* FROM dbo.Account a OUTER APPLY(
 SELECT COALESCE(SUM(SignedMinor),0) AS Delta FROM dbo.Posting j
 WHERE j.TenantId=a.TenantId AND j.AccountId=a.AccountId) j
WHERE a.BookMinor<>CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END+j.Delta;
SELECT p.PaymentId FROM dbo.Payment p WHERE NOT EXISTS(
 SELECT 1 FROM dbo.Outbox o WHERE o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId AND o.Revision=p.Revision AND o.Kind=p.State);
```

Compare exported rail receipt manifest by tenant, payment ID and amount against core states: Captured requires Confirmed rail record; Released after rail rejection requires Rejected; Released before dispatch must have no rail obligation; Confirmed rail but noncaptured is an outstanding obligation (alert by age, not necessarily defect during processing); no unrecognized external receipts. Verify independent expected request manifest too, because two mutually consistent but wrong ledgers can pass internal reconciliation.

Architecture tests: Domain must not reference EF, SqlClient, Redis, HTTP or broker; application defines ports; infrastructure implements them; rail cannot access core tables; only ledger procedure can mutate accounts; only workflow owner transitions state. Use reflection on assembly references plus source/project dependency checks (reflection alone misses unused references). Test actual SQL grants with restricted principals. Tests should assert invariants rather than mock SaveChanges invocation.

```csharp
// xUnit conceptual state rule test; place rule in Domain and test that actual rule.
[Theory]
[InlineData("Unknown")]
[InlineData("Submitting")]
[InlineData("Confirmed")]
public void CannotReleaseOnTimeout(string state)
{
 bool mayRelease = state is "Reserved" or "Rejected";
 Assert.False(mayRelease);
}
```

For real-provider tests use Testcontainers SQL Server and Redis with disposable schemas, WebApplicationFactory for HTTP pipeline, a second rail database, and controlled worker hooks. Verify post-commit fault, duplicate and changed payload using actual persisted state. Do not mistake the illustrative state rule above for coverage of SQL procedures.

### Lab J — Benchmarking and chaos

Use k6 for acceptance and status throughput; acceptance is not settlement goodput. Ensure each load request unique ID and dataset funds sufficient, or separately report expected business rejections. Reset before comparison. BenchmarkDotNet for pure state transition/serialization only, not network capacity. Record CPU, allocations, p50/p95/p99, SQL waits, log bytes, lock duration, claim conflicts, active holds, oldest unknown, outbox age and reconciliation differences. No fabricated results.

```javascript
import http from 'k6/http';
import { check } from 'k6';
import { randomUUID } from 'k6/crypto';
export const options={scenarios:{accept:{executor:'constant-arrival-rate',rate:10,timeUnit:'1s',duration:'20s',preAllocatedVUs:10,maxVUs:30}},thresholds:{http_req_duration:['p(95)<500'],checks:['rate>0.99']}};
export default function(){
 const id=randomUUID();
 const r=http.post(`http://127.0.0.1:5090/payments/${id}`,JSON.stringify({amountMinor:1}),{headers:{'Content-Type':'application/json'}});
 check(r,{'durably accepted':x=>x.status===202});
}
```

Pin compatible k6 release supporting randomUUID; use a deterministic unique run/iteration identity if not available. Benchmark baseline, fault window and recovery window; measure backlog drain and final reconciled goodput. Use an independent fault controller, cap outstanding holds and stop on any invariant mismatch. Profile with dotnet-counters, dotnet-trace, SQL Query Store and Extended Events. Fault matrix: latency, packet loss, DNS failure, rail outage, worker death, lease expiry, SQL failover, broker outage, Redis loss, duplicate/reordered messages. Restore connectivity and verify no unknowns silently disappear. Actual HA failover and DTC tests require separately provisioned infrastructure.

## 06 — Enterprise banking scenarios

### 6.1 External transfer with uncertain outcome

Opening customer book 100000, clearing 50000. Accept instruction P for 12500; hold 12500, available 87500, book unchanged. Rail accepts P but reply lost; retain hold and record Unknown. Verify using P, not a fresh reference. Once verified Confirmed, capture 12500: customer book 87500, held 0, clearing book 62500. Ledger postings -12500 and +12500. An external clearing account represents a simplified internal subledger, not complete nostro or general-ledger accounting. In real banking, rail acceptance may not equal final settlement; separate accepted, settled, returned and disputed stages and clearing exposures.

| State | Book | Held | Available | Clearing | Posting count |
|---|---:|---:|---:|---:|---:|
| Opening | 100000 | 0 | 100000 | 50000 | 0 |
| Reserved | 100000 | 12500 | 87500 | 50000 | 0 |
| Unknown | 100000 | 12500 | 87500 | 50000 | 0 |
| Confirmed | 100000 | 12500 | 87500 | 50000 | 0 |
| Captured | 87500 | 0 | 87500 | 62500 | 2 |
| Alternative rejected and released | 100000 | 0 | 100000 | 50000 | 0 |

### 6.2 Multi-currency settlement

Reserve source currency, quote immutable FX rate and expiry, obtain approval tied to quote version, validate clearing liquidity, record explicit fees and rounding account. Do not sum values across currencies. Reconcile each currency independently and reconcile FX legs using approved rate and rounding policy. If quote expires before submission, release only after proving no obligation. After pivot, handle rate difference as governed financial exposure, not silent amount mutation.

### 6.3 Merchant purchase and inventory

Try reserve stock, reserve funds, confirm order, capture payment and dispatch goods. If stock reservation fails, release funds only if capture has not occurred. Once shipment or external capture crosses pivot, use business return/refund flow. An empty cancel requires a tombstone so late Try cannot recreate reservation. TCC works only with participants that implement this contract, not arbitrary services.

### 6.4 End-of-day settlement

Persist unique business date, tenant, batch version, calendar version and frozen manifest. Each item has stable rail reference and independent state. Batch coordinator tracks required versus finalized items and totals, not merely worker completion. Unknowns and review items prevent automatic closure; operator exception handling requires approvals. Process bounded chunks; checkpoint only committed items. Reopening a closed date requires auditable adjustment policy, not deletion.

### 6.5 Regional failover

Fence old writers, establish exclusive authority, assess lost log and workflow history, verify external rail status for the possible loss window, restore receipts and hold identities before reopening writes. A restored database can forget a committed rail submission and reuse fence values; an independent durable provider reference and recovery epoch help detect this. Never rely on stale replicas to decide whether funds can be released. Failback reseeds and establishes one writer again. Recovery of monetary facts may take longer than service startup RTO.

```mermaid
flowchart TD
 A[Regional outage] --> B[Fence old write authority]
 B --> C[Assess replicated history and lost window]
 C --> D[Compare independent rail manifest]
 D --> E{Unknown obligations?}
 E -->|Yes| F[Quarantine and reconcile]
 F --> E
 E -->|No| G[Establish fresh recovery epoch]
 G --> H[Controlled reopening]
```

### 6.6 Separate ledger and orchestrator databases

The core lab combines reservation owner and workflow state in one database intentionally. To separate: coordinator persists command Reserve plus outbox, ledger accepts command with inbox and hold in one transaction, publishes Reserved/Rejected; coordinator applies result with inbox plus next command. Ledger owns reservation state and rejects illegal Confirm/Cancel transitions. Capture and release carry stable step identity and immutable payload, not arbitrary balance updates. Coordinator never asserts funds changed based only on successful send. Introduce an integration contract for definitive no-effect evidence; trusted service identity and version binding are mandatory. Extract reporting first if no independent ledger ownership requirement exists.

## 07 — Performance, security and operations

### 7.1 Worked capacity calculations (illustrative, not benchmark results)

| Model | Inputs and arithmetic | Engineering interpretation |
|---|---|---|
| 2PC latency | Two sequential WAN round trips at 40 ms + prepare/decision durable writes 5+3 ms = about 88 ms before other overhead | Participants prepare concurrently; slowest required participant dominates each phase |
| Serial Saga | reserve 12 ms + queue wait 50 + rail 180 + capture 12 = 254 ms | Acceptance latency can be 12 ms while completion takes longer |
| Little's Law | 200 accepted/s × 2 s mean time outstanding = 400 workflows | Count holds and workflow memory independently |
| Unknown exposure | 5 unknown/s × 600 s mean resolution = 3000 unknowns; mean S$125 = S$375000 held | Monitor amount and age by currency, not count alone |
| Log generation | 400 transitions/s × 2 KB logged each = 800 KB/s (assumed) | Measure actual transaction log bytes |
| Worker capacity | 32 concurrent workers / 0.2 s mean per item = 160 steps/s | Four steps per payment means ideal 40 payments/s, not 160 |
| Backlog drain | 12000 pending steps / (160−100 steps/s) = 200 s | Requires spare capacity; include ongoing arrivals |
| Retry amplification | 3 layers × 3 attempts each gives 3³=27 deepest attempts | One retry owner and shared budget |
| Backoff | 1,2,4,8,16 s capped; total 31 s; full jitter mean 15.5 s | Excludes call duration; deadline still enforced |
| Outbox storage | 200 events/s × 1000 bytes × 86400 = 17.28 GB/day | 7 days raw 120.96 GB before indexes and backups |
| Connection occupancy | 400 SQL calls/s × 0.025 s = 10 mean occupied connections | Bound peaks and total pool ceilings across replicas |
| Lease budget | 30 s lease, 5 s network deadline, 10 s renewal target | Pause can exceed lease; fence remains essential |
| Error budget | 99.9% of 1M eligible requests permits 1000 failures | Separate acceptance and completion SLO; integrity has zero tolerated unexplained mismatches |
| RTO composition | detect 30 + isolate 60 + promote 90 + reconcile 300 + reopen 30 = 510 s | Financial recovery may dominate technical failover |
| RPO exposure | 80 committed commands/s × 10 s possible lost history = 800 commands to investigate | Not all are lost; use independent manifests |

Do not use averages to infer tail latency. Measure distributions per stage and end-to-end. Slow rail latency can increase holds even when API acceptance is fast. Track usable goodput (correct reconciled payments) rather than successful HTTP responses. Load shed before accepting durable obligations if downstream capacity or risk limits are exceeded; once accepted, preserve them. Backpressure must not silently drop accepted work. Bound per-tenant queues, SQL pools and rail call concurrency independently. Batch outbox sends only if broker limits and message identity are preserved.

### 7.2 Telemetry and security

Use OpenTelemetry ActivitySource and Meter. W3C trace context crosses message boundaries with span links for deferred work. Business identity is separate from trace ID. Counters: acceptance, captured, released, retry, stale-fence rejection; histograms: acceptance and completion duration; gauges: oldest unresolved age, pending outbox count, held amount by bounded currency/region. Observe SQL polling freshness; absent samples are unknown, not zero. Do not put payment IDs or customer IDs in metrics labels. Keep audit records independent of sampled telemetry. Log stable reason codes, not card/account numbers, tokens or payloads.

Authentication: Entra ID workload and delegated identities; validate issuer, audience, signature, lifetime, scope/role; resolve tenant and account ownership from trusted state. Maker-checker for manual resolution and redrive of risky instructions. Use least privilege SQL principals, procedure grants, distinct rail credentials, TLS and Key Vault. Restrict outbound destinations. Service Bus RBAC: sender and receiver roles separate. Redis ACL/TLS and advisory keys only. Restrict debugging endpoints and remove failure injection parameters from production grants. Rotate keys and test recovery. Protect audit evidence, retention and access; local law and institutional risk policy determine actual requirements.

SLO examples: acceptance 99.9% eligible requests within 500 ms, 99.5% ordinary rail-confirmed instructions captured within 60 s, alert on unknown older than 5 min; these are illustrative, not agreed SLAs. Define denominator, exclusion, clock source and window. For 99.9% target, 1.44% observed error rate burns 14.4× budget; page on long and short windows. Any unexplained ledger mismatch is an independent incident regardless of availability budget.

### 7.3 Operational runbooks

| Incident | First evidence | Containment and recovery | Closure proof |
|---|---|---|---|
| Ambiguous acceptance | Original ID, authoritative Payment | Replay identical payload only under identity contract | One hold and instruction |
| Rail timeout | Provider reference and status | Retain hold; query original reference | Verified terminal evidence |
| Capture failure | Confirmed state, SQL errors | Retry local capture; never submit new rail instruction | Exact postings and balance |
| Stale worker | Owner, fence, revision | Reject old transition; allow current owner | No duplicate effect |
| Outbox backlog | Oldest unsent and send errors | Restore broker, bounded drain | Published manifest reconciles |
| Poison message | Schema and event ID | Quarantine, fix, governed redrive | Inbox and correct projection |
| DTC in-doubt | UOW and coordinator logs | Preserve prepare state, coordinate decision | All participants consistent |
| Redis outage | Cache/lease errors | Disable advisory optimization, bound origin load | Core unaffected |
| SQL blocking | DMVs, waits, transaction owner | Resolve blocker safely, retry original ID | No partial effect |
| Regional failover | Replication and external manifest | Fence, reconcile loss window, reopen carefully | Exclusive authority and verified obligations |
| Financial mismatch | Independent instruction/rail/posting comparison | Stop affected processing, preserve evidence | Approved correction and zero unexplained discrepancy |
| Stuck Review | Age, held amount, evidence history | Maker-checker investigation; no automatic release | Durable disposition and audit |

For each incident capture timestamps, deployment version, original identity, affected scope, owner and decision. Escalate financial exposure to risk/operations. Avoid unrestricted raw data exports. Recovery drills include actual backup restore and stale-worker rejection; do not label tabletop review as successful failover.

## 08 — Best practices and anti-patterns

| Anti-pattern | Safer alternative |
|---|---|
| HTTP call inside SQL transaction | Persist intent, commit, then dispatch |
| Treat TransactionScope as universal transaction | Check actual enlisted providers |
| Assume distributed transactions on Linux .NET | Verify supported Windows/provider deployment |
| Forget prepared transaction on timeout | Recover coordinator decision |
| Unilateral heuristic abort | Approved coordinated recovery |
| 3PC solves arbitrary partitions | Respect bounded-delay assumptions |
| All Saga steps run in one transaction | Local atomic steps and durable workflow |
| Compensation restores balance snapshot | Delta-based new business action |
| Release funds on timeout | Keep hold pending definitive evidence |
| New ID on retry | Original immutable identity |
| Same key with changed amount | Reject conflict |
| Treat acceptance as settlement | Distinct states and contracts |
| Treat broker ACK as business commit | Verify consumer receipt |
| Mark outbox sent before publish | Mark after ACK with fence |
| Delete outbox immediately | Retention and reconciliation policy |
| Inbox separate from effect transaction | Atomic inbox plus effect |
| Dedup solely in Redis | Durable uniqueness |
| Broker dedup forever | Explicit finite window and durable consumer identity |
| Assume global FIFO | Per-key ordering or version checks |
| Ignore future version events | Defer and recover gaps |
| Unbounded retries | Deadline, budget, backoff, jitter |
| Nested retry stacks | One coordinated retry owner |
| DLQ equals business cancellation | Preserve unresolved obligation |
| Poison job loops forever | Quarantine with alert and evidence |
| Lease expiry proves stopped worker | Resource-side fence |
| Redis unlock without token | Atomic compare-delete |
| Fence generated from wall clock | Durable increasing version and epoch |
| Restore without fencing | Fresh epoch and old writer isolation |
| Unversioned workflow deployment | Pin definition and migrate explicitly |
| All pending holds auto-expire | Distinguish safe predispatch expiry |
| Use stale replica for available funds | Authoritative conditional update |
| Only reconcile global sum | Exact per-instruction and per-account checks |
| Refund erases original record | New authorized compensating posting |
| Operator edits state directly | Audited maker-checker procedure |
| Mock DB tests prove ACID | Real provider and multi-session tests |
| Load test uses real funds | Isolated synthetic data |
| Measure HTTP throughput as settlement goodput | Reconciled completion metrics |
| Unbounded worker pool | Explicit shared resource budget |
| Leak sensitive payload in tracing | Redaction and bounded labels |
| Declare recovery when process starts | Verify business backlog and authority |

## 09 — Testing and validation

Use risk-based layers: deterministic pure transition tests; SQL integration with actual provider; API component tests; broker contract tests; deployed network/identity tests; controlled failure drills. Each test records initial manifest, schedule, expected state, actual evidence and cleanup. Never rerun failures until pass without retaining first evidence. Use independent assertions instead of implementation-derived expected values.

| ID | Scenario | Expected evidence |
|---|---|---|
| 01 | Valid reserve | One hold, no postings |
| 02 | Zero amount | Rejected |
| 03 | Negative amount | Rejected |
| 04 | Above cap | Rejected |
| 05 | Duplicate identity same payload | Same payment, no extra hold |
| 06 | Changed payload same ID | Conflict |
| 07 | Two distinct competing debits | At most one affordable reservation |
| 08 | Exact available funds | Accepted, available zero |
| 09 | Missing account | No partial hold |
| 10 | Wrong tenant | Denied |
| 11 | Unauthenticated API (production extension) | 401 |
| 12 | Unauthorized resource (extension) | 403/404 |
| 13 | Reserved to Submitting | Durable intent before dispatch |
| 14 | Cancel before dispatch | Released, no rail call |
| 15 | Cancel after intent | Rejected transition |
| 16 | Crash before dispatch | Recover original reference |
| 17 | Rail commit then lost reply | Unknown, hold retained |
| 18 | Retry rail same ID | One rail receipt |
| 19 | Rail changed amount | Conflict; investigate |
| 20 | Definitive rail rejection | Release, no postings |
| 21 | Confirmed then capture | Exact two postings |
| 22 | Inject failure after debit | Full rollback |
| 23 | Capture ACK lost | Existing captured state |
| 24 | Duplicate capture | No repeated effect |
| 25 | Stale expected revision | Reject |
| 26 | Lease expiry | Old worker rejected |
| 27 | Competing claims | Exclusive current owner |
| 28 | Worker paused during rail call | Stable provider ID, old fence denied |
| 29 | Retry exhaustion | Review retains hold |
| 30 | Shutdown during network call | Durable recovery after lease |
| 31 | Redis unavailable | No lost financial effects |
| 32 | Redis old owner unlock | New key preserved |
| 33 | Publish ACK lost | Duplicate publication possible |
| 34 | Consumer ACK lost | Inbox prevents duplicate effect |
| 35 | Reordered notifications | Highest revision retained |
| 36 | Same message ID changed envelope | Quarantine/conflict |
| 37 | Broker outage | Durable unsent records |
| 38 | Dead letter redrive | Original business identity preserved |
| 39 | Invalid schema | No effect; quarantine |
| 40 | 2PC coordinator crash after prepare | Participant remains prepared |
| 41 | 2PC durable commit then crash | Recovered commit delivered |
| 42 | Heuristic abort counterexample | Detect mixed decision |
| 43 | Workflow upgrade | Old instance uses pinned version |
| 44 | Failover after rail acceptance | Reconcile before reopen |
| 45 | Restore fence regression | Fresh epoch prevents stale access |
| 46 | Ledger wrong amount but zero sum | Independent check detects |
| 47 | Missing outbox revision | Reconciliation detects |
| 48 | Rail receipt missing core payment | Independent manifest detects |
| 49 | Load above capacity | Bounded admission, no dropped obligations |
| 50 | Sustained soak | No unbounded queues or connections |
| 51 | Architecture dependency test | Domain isolated from infrastructure |
| 52 | Restricted SQL principal | Direct account mutation denied |
| 53 | Telemetry outage | Durable processing independent |
| 54 | Sensitive logging | No secrets or financial payloads |

Many scenarios require production extensions (real auth, broker, HA, epoch and manual workflow). Run them only after implementation. A passing simulation does not prove liveness in real networks. Record test coverage by requirement, not just line coverage. Benchmark report template: commit, package versions, topology, CPU/memory limits, workload distribution, baseline, candidate, sample count, percentile confidence, failure counts, reconciliation evidence, rollback decision. For deterministic crash tests insert barriers at durable boundaries and kill process from independent controller. Avoid using arbitrary sleeps as proof of ordering. For chaos stop if any unexplained financial discrepancy, excessive held amount or recovery deadline breach.

## 10 — Production readiness checklist

- [ ] Invariant owner documented for each resource.
- [ ] Local transactions preferred where possible.
- [ ] Distributed protocol support and platform verified.
- [ ] Prepared transaction recovery tested where 2PC used.
- [ ] Immutable tenant-scoped business identity.
- [ ] Payload mismatch rejection.
- [ ] Idempotency retention aligned with obligations.
- [ ] Available funds checked atomically.
- [ ] Holds have explicit lifecycle.
- [ ] Capture/release mutually exclusive.
- [ ] Pivot and irreversible effects defined.
- [ ] Definitive rejection semantics agreed with rail.
- [ ] Unknown outcome never auto-releases funds.
- [ ] Stable provider reference and replay contract tested.
- [ ] Compensation authorization and audit defined.
- [ ] Workflow states and transitions versioned.
- [ ] Workflow migration verified.
- [ ] Durable timers and retry budget.
- [ ] Fencing checked at protected resource.
- [ ] Recovery epoch non-regression tested.
- [ ] Leases use bounded renewal policy.
- [ ] Outbox atomic with local state.
- [ ] Publication acknowledgement semantics documented.
- [ ] Inbox atomic with effects.
- [ ] Duplicate/out-of-order event handling.
- [ ] Dead-letter alert and governed redrive.
- [ ] Review queue staffed and aged.
- [ ] Maker-checker manual decisions.
- [ ] Tenant and account authorization verified.
- [ ] SQL least privilege and procedure grants.
- [ ] TLS, managed identity and secret rotation.
- [ ] Redis not financial authority.
- [ ] Capacity and connection limits measured.
- [ ] Load shedding before durable acceptance.
- [ ] Acceptance and completion SLOs separate.
- [ ] Unknown age and monetary exposure monitored.
- [ ] Sensitive telemetry redacted.
- [ ] Independent audit and reconciliation.
- [ ] Per-currency and exact posting checks.
- [ ] External manifest reconciliation.
- [ ] Multi-session concurrency tests pass.
- [ ] Failure and chaos drills pass.
- [ ] RPO/RTO and failback rehearsed.
- [ ] Operational owners and runbooks approved.
- [ ] Evidence and rollback plan reviewed before release.

## 11 — Architecture Decision Record

**ADR-DS-005 — Local ACID plus durable Saga orchestration**

Status: Proposed. Decision owners: payments, ledger, platform, security and financial risk leads (roles, not named approvers). Context: cross-service payment obligations cannot rely on one transaction across SQL and a non-enlisted rail. Financial correctness, traceable recovery and bounded resource use outweigh convenience of automatic rollback assumptions.

Decision: preserve one authoritative local consistency boundary for balances, holds and postings. Orchestrate external settlement through durable state and original provider references; use TCC-like holds and local capture/release. Keep uncertain outcomes reserved until definitive evidence or governed resolution. Use transactional outbox/inbox for integration, fenced worker claims, bounded retries, explicit versioning, and independent reconciliation. Use Redis only for advisory coordination. Consider 2PC for supported short resource-manager transactions only after operational risk assessment. Choreography for independent notifications, not implicit financial control flow.

Alternatives: single modular monolith local ACID (preferred when no external boundary); 2PC (strong atomic decision but prepared blocking and limited participant/platform support); pure choreography (loose coupling but harder workflow visibility); uncoordinated eventual consistency (rejected for money); escrow (only where independently allocated rights enforce invariants). Consequences: extra states, storage, monitoring, compensation logic, operational review and eventual cross-service visibility. Benefits: recoverable obligations, clear evidence and no long database locks across network calls. Risks: provider idempotency expiration, restore history loss, partial deployment, prolonged holds, incorrect compensation. Mitigations: explicit contracts, recovery epochs, audit, version pinning, independent manifest, limit exposure and approve manual decisions.

Review triggers: changed rail contract, new currency/settlement model, independent ledger extraction, material unknown-outcome exposure, RPO change, repeated DLQ incidents or regulator/risk policy change. Reversal: stop new acceptance, drain or reconcile active obligations, migrate durable state and confirm old owners cannot act; never discard pending workflows to roll back deployment.

Reusable ADR template: ID; status; context; invariant owner; participant capabilities; options; chosen consistency contract; failure model; pivot; compensation; unknown resolution; security; capacity; operational evidence; rollback; review triggers; owners.

## 12 — Official technical references

Selected Microsoft sources below were checked during preparation (Saga, compensation, EF transactions, distributed transactions, Service Bus duplicate handling and transactions). Remaining links are further reading, not individually verified in this session.

- M1 [Saga distributed transactions pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga)
- M2 [Compensating Transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
- M3 [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
- M4 [SqlClient distributed transactions](https://learn.microsoft.com/en-us/sql/connect/ado-net/distributed-transactions)
- M5 [Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection)
- M6 [Prevent Service Bus message loss and duplicates](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-message-loss-and-duplicates)
- M7 [Service Bus transactions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-transactions)
- M8 [Transactional outbox with Cosmos DB](https://learn.microsoft.com/en-us/azure/architecture/databases/guide/transactional-outbox-cosmos)
- M9 [.NET cloud-native distributed data](https://learn.microsoft.com/en-us/dotnet/architecture/cloud-native/distributed-data)
- M10 [Transaction escalation](https://learn.microsoft.com/en-us/dotnet/framework/data/transactions/transaction-management-escalation)
- M11 [System.Transactions](https://learn.microsoft.com/en-us/dotnet/api/system.transactions)
- M12 [TransactionScope](https://learn.microsoft.com/en-us/dotnet/api/system.transactions.transactionscope)
- M13 [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
- M14 [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
- M15 [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
- M16 [SQL Server table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table)
- M17 [SQL Server XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql)
- M18 [SQL Server active transactions DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-tran-active-transactions-transact-sql)
- M19 [SQL Server KILL](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/kill-transact-sql)
- M20 [Service Bus dead-letter queues](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues)
- M21 [Service Bus message sessions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-sessions)
- M22 [Service Bus locks and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement)
- M23 [ASP.NET Core hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services)
- M24 [ASP.NET Core error handling](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling)
- M25 [HTTP client guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines)
- M26 [.NET HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
- M27 [Azure architecture retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
- M28 [Azure architecture circuit breaker](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
- M29 [Azure architecture competing consumers](https://learn.microsoft.com/en-us/azure/architecture/patterns/competing-consumers)
- M30 [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests)
- M31 [EF Core testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/choosing-a-testing-strategy)
- M32 [.NET distributed tracing](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing)
- M33 [Managed identities overview](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
- M34 [Azure Key Vault overview](https://learn.microsoft.com/en-us/azure/key-vault/general/overview)
- T1 Garcia-Molina and Salem, [Sagas (1987)](https://doi.org/10.1145/38713.38742)
- T2 Gray and Lamport, [Consensus on Transaction Commit](https://lamport.azurewebsites.net/pubs/transaction.pdf)
- T3 [The Open Group XA specification](https://pubs.opengroup.org/onlinepubs/009680699/toc.pdf)
- T4 [Redis distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/)
- T5 [Redis SET](https://redis.io/docs/latest/commands/set/)
- T6 [Testcontainers for .NET](https://dotnet.testcontainers.org/)
- T7 [BenchmarkDotNet](https://benchmarkdotnet.org/)
- T8 [Grafana k6 documentation](https://grafana.com/docs/k6/latest/)
- T9 [OpenTelemetry documentation](https://opentelemetry.io/docs/)
- T10 [W3C Trace Context](https://www.w3.org/TR/trace-context/)

**Validation scope:** Markdown structure and local relative references checked in authoring environment. No .NET SDK, Docker or sqlcmd available; code compilation, SQL execution, broker and Redis integration, Mermaid rendering, DTC, chaos and benchmarks have not been performed. The sample worker ports require adapters, relay claim/mark procedures and production manual resolution are extensions; the 2PC simulation is a teaching exercise rather than a complete executable simulator. No real payment rail, full ledger, production authorization, high availability or recovery-epoch implementation. Core uses fixed synthetic tenant and accounts and a simplified permanent rail idempotency contract. Validate all assumptions before production.
