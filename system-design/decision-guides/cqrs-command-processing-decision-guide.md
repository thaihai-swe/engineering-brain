# Backend Engineering Handbook — Guide 09
# CQRS & Command Processing Decision Guide

**Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, Dapper, SQL Server 2022 (compatibility 160). **Status:** proposed engineering standard; laboratory code is educational and requires execution in a disposable environment. **Prerequisites:** Guides 01–08, especially DDD, API design, data access and transactions.

## 01. Core principles and mental models

Command Query Separation (CQS) distinguishes operations that change observable state from operations that retrieve information. Strict CQS methods either mutate or return information; practical application commands may return a receipt, identity or outcome without becoming general-purpose queries. CQRS separates the models and responsibilities of writes and reads. Neither a mediator nor separate databases nor event sourcing is required. A command expresses intent (PostTransfer); an event expresses a fact (TransferPosted); a query asks a question (GetAccountStatement). A command can be rejected. An already committed event cannot be rejected by changing history; a consumer can fail to process it.

| Concept | Example | Contract |
|---|---|---|
| Command | PostTransfer | Authenticated intent, stable request ID, validation, durable result |
| Query | GetAccount | No business mutation; explicitly declared freshness |
| Handler | PostTransferHandler | One use case, one ownership boundary |
| Dispatcher | ISender.Send | Route request to one handler |
| Notification | TransferPosted | Zero or more local subscribers; not durable transport |
| Integration event | TransferPostedV1 | Committed fact, versioned schema, stable event ID |
| Projection | AccountSummary | Derived read state, rebuildable from approved source |

CQRS is especially useful when write rules are complex but reads are shaped around screens, reporting or search. Simple CRUD usually benefits more from straightforward implementation. Start with logical separation and measure before adding infrastructure. Never let a stale projection authorize a debit, enforce an overdraft limit or decide whether a payment already committed.

### Mental model
```mermaid
flowchart LR
 C[Command] --> H[Command handler] --> W[(Authoritative write model)]
 Q[Query] --> R[Query handler] --> V[(Read model)]
 W --> P[Projection mechanism] --> V
```

A read model can be a DTO generated directly from the same tables, a SQL view, a transactionally maintained summary table, or an asynchronously maintained store. A SQL Server ordinary view is not physically materialized; an indexed view has specific restrictions and synchronous maintenance overhead. A materialized projection table is an application-managed artifact.

## 02. Architecture and internal mechanisms

### 2.1 Deployment spectrum

```mermaid
flowchart TD
 A[Logical CQRS] --> B[One database and direct queries]
 A --> C[One database and materialized tables]
 C --> D[Asynchronous projection]
 D --> E[Independent read database]
 E --> F[Independent scaling and recovery]
```

Shared database direct queries offer fresh committed data under the chosen isolation level and minimal operational burden. Synchronous projection maintenance updates write and read tables in one transaction, trading read efficiency for longer transactions and write amplification. Asynchronous maintenance separates availability and load but adds lag, duplicates, ordering, replay and recovery requirements. A separate database does not automatically provide independent scaling if both run on the same saturated instance. Separate credentials and network paths enforce ownership; a read replica is not necessarily a different logical model and may lag.

### 2.2 Command pipeline and ownership

```mermaid
flowchart TD
 A[Authenticated endpoint] --> B[Trace and deadline]
 B --> C[Validate structure]
 C --> D[Authorize actor and resource]
 D --> E[Stable request identity]
 E --> F[Transaction owner]
 F --> G[Domain decision and authoritative checks]
 G --> H[Persist effects receipt outbox]
 H --> I[Commit]
 I --> J[Return receipt]
```

Authenticate at the transport, authorize again at the application/resource boundary before returning even a duplicate receipt. Structural validation may precede authorization only if it reveals no protected facts. Distinguish stable payload checks from mutable business validation; replay a successful receipt before re-evaluating mutable business preconditions. The transaction owner is the only component allowed to commit. An outer generic transaction behavior must not wrap a procedure that owns its own transaction. Retry the entire idempotent boundary, never individual statements that depend on earlier ones. A retry must use the same request identity and canonical payload. Cancellation is not proof of rollback; a lost response may follow a successful commit.

The Mediator pattern reduces direct sender/handler coupling. MediatR is an in-process implementation, not a broker, transaction manager or durable job runner. Handler dispatch is normally request/response; notifications may invoke multiple handlers and their ordering/exception semantics depend on configuration. Keep business handlers explicit and avoid dispatching nested commands just to reuse code: hidden transaction ownership and recursion make reasoning difficult. Prefer typed domain/application services. Pipeline behaviors are useful for tracing, structural validation, authorization and carefully scoped transaction policies. Open generic behavior registration order must be tested. Scope per request or bounded worker item; do not run handlers sharing DbContext concurrently.

### 2.3 Vertical slices

```text
src/Bank.Api/Features/Transfers/Post/
    Endpoint.cs
    Command.cs
    Handler.cs
    Validator.cs
src/Bank.Api/Features/Accounts/Get/
    Query.cs
    Handler.cs
    Dto.cs
src/Bank.Domain/Accounts/
src/Bank.Infrastructure/Sql/
 tests/Bank.Tests/
```

Feature-local transport and orchestration promote change locality; shared financial invariants remain in their owning domain. Do not duplicate authorization or debit rules in each slice. Domain must not depend on MediatR, EF, HTTP or Dapper. Application ports can be implemented in infrastructure. The single-project lab below is for convenient execution, not a mandate for physical project structure.

### 2.4 State-based CQRS versus Event Sourcing

```mermaid
flowchart LR
 subgraph StateBased
 A[Command] --> B[(Current state)]
 B --> C[Outbox facts] --> D[Projection]
 end
 subgraph EventSourced
 E[Command] --> F[(Authoritative event stream)]
 F --> G[Rehydrate aggregate]
 F --> H[Projection]
 end
```

With state-based writes, ordinary relational tables are the truth; events may be incomplete history and outbox retention may be short. Rebuilding requires a consistent snapshot of source tables plus subsequent changes or a maintenance window. Event sourcing makes the immutable ordered stream authoritative; commands load state by replaying events (optionally from snapshots), append with expected stream version, and evolve schemas with versioned readers/upcasters. It introduces replay cost, privacy/retention trade-offs, event correction semantics and ordering constraints. An audit table or outbox alone is not event sourcing. A snapshot accelerates rehydration but does not replace history.

### 2.5 Ordering and checkpoint correctness

A checkpoint represents a contiguous processed position in a particular source partition and projection generation, not the maximum ID ever observed. SQL identity and sequence allocation order is not commit order: transaction A can allocate 10 and pause while B allocates 11 and commits. Advancing a poller past 11 can miss 10. Use a committed ordered feed with documented semantics (e.g., CDC LSN with sequence tie-breakers and retention monitoring), broker partition offsets with gap handling, or explicit per-event pending state. The lab uses a serialized per-tenant stream counter held until commit. This intentionally limits throughput and is not a universal recommendation.

```mermaid
sequenceDiagram
 participant W as Write DB
 participant P as Projector
 participant R as Read DB
 W->>P: Committed event n
 P->>R: Begin transaction
 P->>R: Insert inbox + apply effect + checkpoint n
 R-->>P: Commit
 P-->>W: Acknowledge or advance delivery
 Note over P,R: Crash after commit causes safe redelivery
```

Duplicates: deduplicate by stable event ID within consumer/generation. Ordering: partition by the entity/tenant requiring causal order; global order is expensive. Delta events require every predecessor; do not skip a gap. Full-state events can ignore stale versions only if newer state subsumes earlier effects and all required side effects are independent. Poison messages block a strict stream until remediated; dead-lettering is not permission to skip financial facts. Persist checkpoint with effect in one destination transaction. Acknowledge broker only afterward. Inbox retention must cover replay window; never truncate deduplication while duplicates remain possible.

### 2.6 Consistency contracts

Read-your-writes is a session guarantee, not synonymous with linearizability. Return authoritative receipt and stream position from a successful command; a query can accept minimum position, wait a bounded interval, return 202 + Retry-After if still pending, or route to authorized authoritative read. Never represent pending as not found. A monotonic read contract requires avoiding older replicas after observing a newer position. Timestamp age alone is insufficient (idle streams and clock skew); measure source committed position minus applied position plus age of oldest outstanding event. Separate partition watermarks cannot be compared globally.

## 03. Capability comparison matrices

| Option | Freshness | Write cost | Read scalability | Recovery complexity |
|---|---|---|---|---|
| CRUD | Committed data per isolation | Low | Shared | Low |
| Logical CQRS, direct DTO | Committed data per isolation | Low | Shared | Low |
| Synchronous summary | Atomic with write | Higher | Index-dependent | Medium |
| Async shared DB | Eventual | Outbox + relay | Shared resources | Medium |
| Async separate DB | Eventual | Outbox + transport | Independent possible | High |
| Event sourcing + CQRS | Projection-dependent | Event append | Independent possible | High |

| Dispatch option | Use when | Trade-off |
|---|---|---|
| Direct typed handler | Small or explicit feature | Minimal indirection |
| Custom dispatcher | Small controlled pipeline | Own composition/test burden |
| MediatR | Many consistent use cases | Dependency, licensing, hidden call graph |
| Durable queue | Work must survive process restart | At-least-once processing, latency |

| Behavior | Commands | Queries | Boundary |
|---|---|---|---|
| Tracing | Yes | Yes | No sensitive payload logging |
| Validation | Yes | Yes | Shape and limits |
| Authorization | Yes | Yes | Resource ownership |
| Idempotency | Mutations needing replay | Usually unnecessary | Durable receipt |
| Transaction | Only if behavior owns it | Usually no explicit write transaction | Provider-specific |
| Caching | Not command outcomes unless durable receipt semantics | Conditional | Tenant and authorization keyed |

| Read technology | Strength | Caveat |
|---|---|---|
| EF Core projection | Typed expressions | Inspect translation and plan |
| Dapper | Explicit SQL and DTO mapping | Explicit tenant predicates |
| SQL indexed view | Synchronous maintenance | Restrictions and DML overhead |
| Projection table | Custom shape and indexes | Rebuild and freshness contract |
| Search index | Text relevance | Not authoritative financial state |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A{Complex write rules or different read shape?} -->|No| B[CRUD]
 A -->|Yes| C[Logical CQRS]
 C --> D{Measured read bottleneck?}
 D -->|No| E[Direct projections]
 D -->|Yes| F{Must be atomic with writes?}
 F -->|Yes| G[Synchronous summary or indexed query]
 F -->|No| H[Async materialized projection]
 H --> I{Need independent resource isolation?}
 I -->|Yes| J[Separate read store]
 I -->|No| K[Shared database projection]
```

Decision gates: document business invariant and owning service; profile current SQL and index design; quantify freshness budget and fallback; decide source of rebuild; define ordering partition and deduplication; estimate read/write amplification; demonstrate recoverability; document operational owner. Event sourcing is a separate decision requiring proof that historical domain events are the appropriate truth. Prefer direct queries when reporting is not a bottleneck. Prefer async projection for dashboards that tolerate lag, not funds authorization. Require independent service isolation only when business and operational benefits exceed distributed costs.

## 05. Practical implementation laboratories

### Lab A — Environment and deterministic schema

Use a disposable SQL Server 2022 instance, SSMS/sqlcmd and .NET 10 SDK. Run as database creator only for setup; use separate least-privilege identities later. Never run destructive scripts on production. All amounts are synthetic SGD, decimal(19,2); no FX, fees, overdraft or external settlement. The lab has one tenant-wide ordered stream, internal transfer receipt, two signed postings and a retained event journal. Source accounts begin at 1000 and 500 for tenant 1; tenant 2 has independent keys. The event journal doubles as an outbox for local polling and is retained for rebuild. This is state-based CQRS, not event sourcing.

```sql
CREATE DATABASE CqrsDecisionLab;
GO
ALTER DATABASE CqrsDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE CqrsDecisionLab;
GO
CREATE SCHEMA cmd;
GO
CREATE SCHEMA qry;
GO
CREATE TABLE cmd.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningBalance decimal(19,2) NOT NULL CHECK(OpeningBalance>=0),
 Balance decimal(19,2) NOT NULL CHECK(Balance>=0),
 Version rowversion NOT NULL,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE cmd.Stream(
 TenantId int PRIMARY KEY, LastPosition bigint NOT NULL CHECK(LastPosition>=0));
CREATE TABLE cmd.Receipt(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL, RequestId uniqueidentifier NOT NULL,
 TransferId uniqueidentifier NOT NULL, SourceId int NOT NULL, DestinationId int NOT NULL,
 Amount decimal(19,2) NOT NULL CHECK(Amount>0), Position bigint NOT NULL,
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,ActorId,RequestId),
 CONSTRAINT UQ_Transfer UNIQUE(TenantId,TransferId),
 CONSTRAINT UQ_ReceiptPosition UNIQUE(TenantId,Position),
 CONSTRAINT CK_Distinct CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES cmd.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES cmd.Account(TenantId,AccountId));
CREATE TABLE cmd.Posting(
 TenantId int NOT NULL, TransferId uniqueidentifier NOT NULL, AccountId int NOT NULL,
 SignedAmount decimal(19,2) NOT NULL CHECK(SignedAmount<>0),
 CONSTRAINT PK_Posting PRIMARY KEY(TenantId,TransferId,AccountId),
 FOREIGN KEY(TenantId,TransferId) REFERENCES cmd.Receipt(TenantId,TransferId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES cmd.Account(TenantId,AccountId));
CREATE TABLE cmd.Outbox(
 TenantId int NOT NULL, Position bigint NOT NULL, EventId uniqueidentifier NOT NULL UNIQUE,
 TransferId uniqueidentifier NOT NULL, SourceId int NOT NULL, DestinationId int NOT NULL,
 Amount decimal(19,2) NOT NULL CHECK(Amount>0),
 OccurredAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 CONSTRAINT PK_Outbox PRIMARY KEY(TenantId,Position),
 FOREIGN KEY(TenantId,TransferId) REFERENCES cmd.Receipt(TenantId,TransferId));
CREATE TABLE qry.AccountSummary(
 Generation int NOT NULL, TenantId int NOT NULL, AccountId int NOT NULL,
 Balance decimal(19,2) NOT NULL CHECK(Balance>=0),
 CONSTRAINT PK_Summary PRIMARY KEY(Generation,TenantId,AccountId));
CREATE TABLE qry.Checkpoint(
 Generation int NOT NULL,TenantId int NOT NULL, Position bigint NOT NULL,
 CONSTRAINT PK_Checkpoint PRIMARY KEY(Generation,TenantId));
CREATE TABLE qry.Inbox(
 Generation int NOT NULL,TenantId int NOT NULL,Position bigint NOT NULL,EventId uniqueidentifier NOT NULL,
 CONSTRAINT PK_Inbox PRIMARY KEY(Generation,TenantId,Position),
 CONSTRAINT UQ_InboxEvent UNIQUE(Generation,EventId));
CREATE TABLE qry.ActiveGeneration(Id int PRIMARY KEY CHECK(Id=1), Generation int NOT NULL);
INSERT cmd.Account(TenantId,AccountId,OpeningBalance,Balance)
VALUES(1,1,1000,1000),(1,2,500,500),(2,1,1000,1000),(2,2,500,500);
INSERT cmd.Stream VALUES(1,0),(2,0);
INSERT qry.AccountSummary SELECT 1,TenantId,AccountId,OpeningBalance FROM cmd.Account;
INSERT qry.Checkpoint SELECT 1,TenantId,0 FROM cmd.Stream;
INSERT qry.ActiveGeneration VALUES(1,1);
GO
```

### Lab B — Command-side atomic transfer

The procedure owns the transaction; reject caller-owned transactions. A per-tenant stream lock serializes writes and allocates contiguous committed positions. This simplifies replay but becomes a hot lock; partition only after redesigning ordering and cross-partition invariants. Actor identity is derived from authenticated claims in the API; the synthetic lab grants all actors in a tenant access to its accounts, not a production account authorization policy. Do not expose failure flags in HTTP.

```sql
CREATE OR ALTER PROCEDURE cmd.PostTransfer
 @TenantId int,@ActorId uniqueidentifier,@RequestId uniqueidentifier,
 @SourceId int,@DestinationId int,@Amount decimal(19,2),@Fail bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Caller transaction not supported',1;
 IF @TenantId IS NULL OR @ActorId IS NULL OR @RequestId IS NULL OR
    @SourceId IS NULL OR @DestinationId IS NULL OR @Amount IS NULL OR
    @SourceId=@DestinationId OR @Amount<=0 THROW 51001,'Invalid command',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @pos bigint,@id uniqueidentifier,@s int,@d int,@a decimal(19,2);
  SELECT @pos=LastPosition FROM cmd.Stream WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId;
  IF @pos IS NULL THROW 51002,'Unknown tenant',1;
  SELECT @id=TransferId,@s=SourceId,@d=DestinationId,@a=Amount,@pos=Position
  FROM cmd.Receipt WHERE TenantId=@TenantId AND ActorId=@ActorId AND RequestId=@RequestId;
  IF @id IS NOT NULL
  BEGIN
   IF @s<>@SourceId OR @d<>@DestinationId OR @a<>@Amount THROW 51003,'Idempotency conflict',1;
   COMMIT;
   SELECT @id TransferId,@pos Position,CAST(1 AS bit) Replayed;
   RETURN;
  END;
  -- All writers in this lab follow the same tenant lock protocol.
  IF NOT EXISTS(SELECT 1 FROM cmd.Account WHERE TenantId=@TenantId AND AccountId=@DestinationId)
   THROW 51004,'Destination unavailable',1;
  UPDATE cmd.Account SET Balance=Balance-@Amount
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Source unavailable or insufficient funds',1;
  IF @Fail=1 THROW 51006,'Injected failure',1;
  UPDATE cmd.Account SET Balance=Balance+@Amount WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51004,'Destination unavailable',1;
  SET @id=NEWID(); SET @pos=@pos+1;
  UPDATE cmd.Stream SET LastPosition=@pos WHERE TenantId=@TenantId;
  INSERT cmd.Receipt VALUES(@TenantId,@ActorId,@RequestId,@id,@SourceId,@DestinationId,@Amount,@pos);
  INSERT cmd.Posting VALUES(@TenantId,@id,@SourceId,-@Amount),(@TenantId,@id,@DestinationId,@Amount);
  INSERT cmd.Outbox(TenantId,Position,EventId,TransferId,SourceId,DestinationId,Amount)
   VALUES(@TenantId,@pos,NEWID(),@id,@SourceId,@DestinationId,@Amount);
  COMMIT;
  SELECT @id TransferId,@pos Position,CAST(0 AS bit) Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Input precision must be validated before binding decimal(19,2): SQL parameter conversion can round before procedure validation. Restrict direct database callers to trusted adapters; an alternative procedure accepting a higher-precision input can explicitly reject rounding. Receipt lifetime must exceed contractual replay lifetime; do not delete receipts while duplicate requests are possible. Store currency and operation kind in a real canonical payload; this lab has only one currency and operation.

### Lab C — Durable projector, inbox and checkpoint

The local projector polls the next contiguous committed event. It never marks a source identity high-water mark merely because it observed a larger ID. Both the inbox and read effect commit with the checkpoint. Shared database is used here to keep the example executable; for separate stores deliver immutable event envelopes via a durable broker and apply the same transaction at destination, acknowledge after commit. Grant worker only procedure execution in production.

```sql
CREATE OR ALTER PROCEDURE qry.ApplyNext
 @Generation int,@TenantId int,@Fail bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51100,'Caller transaction not supported',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @p bigint,@e uniqueidentifier,@s int,@d int,@a decimal(19,2);
  SELECT @p=Position FROM qry.Checkpoint WITH(UPDLOCK,HOLDLOCK)
   WHERE Generation=@Generation AND TenantId=@TenantId;
  IF @p IS NULL THROW 51101,'Unknown projection partition',1;
  SELECT @e=EventId,@s=SourceId,@d=DestinationId,@a=Amount
   FROM cmd.Outbox WHERE TenantId=@TenantId AND Position=@p+1;
  IF @e IS NULL
  BEGIN
   COMMIT; SELECT CAST(0 AS bit) Applied; RETURN;
  END;
  INSERT qry.Inbox VALUES(@Generation,@TenantId,@p+1,@e);
  UPDATE qry.AccountSummary SET Balance=Balance-@a
   WHERE Generation=@Generation AND TenantId=@TenantId AND AccountId=@s;
  IF @@ROWCOUNT<>1 THROW 51102,'Missing source projection',1;
  IF @Fail=1 THROW 51103,'Injected projector failure',1;
  UPDATE qry.AccountSummary SET Balance=Balance+@a
   WHERE Generation=@Generation AND TenantId=@TenantId AND AccountId=@d;
  IF @@ROWCOUNT<>1 THROW 51104,'Missing destination projection',1;
  UPDATE qry.Checkpoint SET Position=@p+1 WHERE Generation=@Generation AND TenantId=@TenantId;
  COMMIT; SELECT CAST(1 AS bit) Applied;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

This projector re-selects the next item on retry, rather than accepting arbitrary delivered event IDs. A broker consumer instead checks existing inbox identity first, verifies payload/position, rejects gaps and atomically applies the expected next event. A duplicate of a committed event is acknowledged without applying it again. Do not trust arbitrary producer payloads: authenticate producer, validate event schema and partition ownership. Missing source event when committed watermark is higher is an incident, not idle work. Monitor source retention and outbox gaps separately.

### Lab D — .NET setup, commands, queries and EF Core/Dapper adapters

```bash
dotnet new web -n CqrsLab -f net10.0
cd CqrsLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.*'
dotnet add package Dapper
dotnet add package MediatR --version 14.2.0
dotnet user-secrets init
dotnet user-secrets set ConnectionStrings:Bank 'Server=localhost;Database=CqrsDecisionLab;Integrated Security=true;Encrypt=true;TrustServerCertificate=true'
```

Use a real trusted certificate outside the disposable lab. Integrated authentication assumes a configured Windows/Kerberos environment; substitute a securely supplied SQL identity where appropriate. Pin approved exact patched package versions and commit a lock file for CI. MediatR 14.2.0 is an example researched package, not a claim of latest; review vendor licensing and procurement, supply a license key if required. Direct typed handlers remain a valid alternative. Configure Auth:Authority and Auth:Audience for your actual identity provider; no token minting bypass is included.

Create `Models.cs`:

```csharp
using MediatR;
using Microsoft.EntityFrameworkCore;

public interface IActorRequest { int TenantId { get; } Guid ActorId { get; } }
public interface ICommand<T> : IRequest<T>, IActorRequest { }
public sealed record TransferBody(int SourceId,int DestinationId,decimal Amount);
public sealed record PostTransfer(int TenantId,Guid ActorId,Guid RequestId,
    int SourceId,int DestinationId,decimal Amount) : ICommand<TransferReceipt>;
public sealed record TransferReceipt(Guid TransferId,long Position,bool Replayed);
public sealed record GetAccount(int TenantId,Guid ActorId,int AccountId,long MinPosition)
    : IRequest<AccountResult>, IActorRequest;
public sealed record AccountResult(int AccountId,decimal Balance,long Position);
public sealed class Account
{
    public int TenantId { get; private set; }
    public int AccountId { get; private set; }
    public decimal Balance { get; private set; }
    public decimal OpeningBalance { get; private set; }
    public byte[] Version { get; private set; } = [];
    public void Debit(decimal amount)
    {
        if (amount <= 0 || decimal.Round(amount,2) != amount || amount > Balance)
            throw new ArgumentException("Invalid debit");
        Balance -= amount;
    }
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<Account> Accounts => Set<Account>();
    protected override void OnModelCreating(ModelBuilder m)
    {
        var e = m.Entity<Account>();
        e.ToTable("Account","cmd");
        e.HasKey(x => new { x.TenantId,x.AccountId });
        e.Property(x => x.Balance).HasPrecision(19,2);
        e.Property(x => x.OpeningBalance).HasPrecision(19,2);
        e.Property(x => x.Version).IsRowVersion();
    }
}
public sealed class BadCommand(string message) : Exception(message) { }
public sealed class ProjectionPending : Exception { }
public sealed class AccountMissing : Exception { }
```

The domain class illustrates encapsulation and EF mapping; do not call Debit and SaveChanges independently in the transfer path because doing so bypasses the journal and stream. In production prevent direct table mutations by granting only procedure execution to the command identity. The command handler uses EF Core connection management and Dapper to execute one authoritative stored procedure; query handler uses a separate read credential in production. A query reading an active generation and checkpoint must return a coherent snapshot. Here use a short SERIALIZABLE read transaction, with an index on generation/tenant/account; measure blocking and consider snapshot isolation instead. Do not use NOLOCK.

Create `Handlers.cs`:

```csharp
using System.Data;
using Dapper;
using MediatR;
using Microsoft.EntityFrameworkCore;
using Microsoft.EntityFrameworkCore.Storage;
using Microsoft.Data.SqlClient;

public sealed class PostHandler(IDbContextFactory<BankDb> factory)
    : IRequestHandler<PostTransfer,TransferReceipt>
{
    public async Task<TransferReceipt> Handle(PostTransfer r,CancellationToken ct)
    {
        await using var db = await factory.CreateDbContextAsync(ct);
        await db.Database.OpenConnectionAsync(ct);
        var p = new DynamicParameters();
        p.Add("TenantId",r.TenantId); p.Add("ActorId",r.ActorId);
        p.Add("RequestId",r.RequestId); p.Add("SourceId",r.SourceId);
        p.Add("DestinationId",r.DestinationId);
        p.Add("Amount",r.Amount,DbType.Decimal,precision:19,scale:2);
        return await db.Database.GetDbConnection().QuerySingleAsync<TransferReceipt>(
            new CommandDefinition("cmd.PostTransfer",p,
                commandType:CommandType.StoredProcedure,cancellationToken:ct));
    }
}
public sealed class GetHandler(IDbContextFactory<BankDb> factory)
    : IRequestHandler<GetAccount,AccountResult>
{
    public async Task<AccountResult> Handle(GetAccount r,CancellationToken ct)
    {
        await using var db = await factory.CreateDbContextAsync(ct);
        await using var tx = await db.Database.BeginTransactionAsync(IsolationLevel.Serializable,ct);
        var conn = db.Database.GetDbConnection();
        const string sql = """
          SELECT s.AccountId,s.Balance,c.Position
          FROM qry.ActiveGeneration g
          JOIN qry.Checkpoint c ON c.Generation=g.Generation AND c.TenantId=@TenantId
          JOIN qry.AccountSummary s ON s.Generation=g.Generation AND s.TenantId=c.TenantId
          WHERE g.Id=1 AND s.AccountId=@AccountId;
          """;
        var row = await conn.QuerySingleOrDefaultAsync<AccountResult>(new CommandDefinition(
            sql,new {r.TenantId,r.AccountId},tx.GetDbTransaction(),cancellationToken:ct));
        await tx.CommitAsync(ct);
        if (row is null) throw new AccountMissing(); // static account universe in lab
        if (row.Position < r.MinPosition) throw new ProjectionPending();
        return row;
    }
}
```

EF Core tracking is useful on complex aggregate commands, Dapper useful for stable read DTOs. A direct EF read alternative is `await db.Accounts.AsNoTracking().Where(a => a.TenantId == tenant && a.AccountId == id).Select(a => new {a.AccountId,a.Balance}).SingleOrDefaultAsync(ct);` which reads authoritative state rather than projection and must have its own authorization. No automatic retry is enabled in this main lab; retry SQL 1205 or connection failures at the operation boundary using the original request identity and bounded deadline. An ambiguous commit is not a business rejection. If enabling EF retries, Dapper calls are not automatically wrapped by EF; explicitly execute the entire operation inside the strategy and create fresh resources per attempt. Do not retry auth failures or payload conflicts.

### Lab E — Pipeline behaviors and API composition

Create `Behaviors.cs`. All requests are required to implement actor contract; deny unmarked requests by default in this dispatcher. A real policy must verify account ownership, scopes and delegated permissions; the lab only supports tenant membership. Do not obtain actor identity from client body.

```csharp
using System.Security.Claims;
using MediatR;

public sealed class AuthorizeBehavior<T,R>(IHttpContextAccessor http) : IPipelineBehavior<T,R>
    where T : notnull
{
    public Task<R> Handle(T request,RequestHandlerDelegate<R> next,CancellationToken ct)
    {
        var u=http.HttpContext?.User;
        if (request is not IActorRequest a || u?.Identity?.IsAuthenticated != true ||
            !int.TryParse(u.FindFirstValue("tenant_id"),out var tenant) || tenant!=a.TenantId ||
            !Guid.TryParse(u.FindFirstValue("sub"),out var actor) || actor!=a.ActorId ||
            !u.HasClaim("permission",request is PostTransfer ? "transfer:post" : "account:read"))
            throw new UnauthorizedAccessException();
        return next(ct);
    }
}
public sealed class ValidateBehavior<T,R> : IPipelineBehavior<T,R> where T : notnull
{
    public Task<R> Handle(T request,RequestHandlerDelegate<R> next,CancellationToken ct)
    {
        if (request is PostTransfer c && (c.TenantId<=0 || c.ActorId==Guid.Empty ||
            c.RequestId==Guid.Empty || c.SourceId<=0 || c.DestinationId<=0 || c.SourceId==c.DestinationId ||
            c.Amount<=0 || c.Amount>99999999999999999.99m || decimal.Round(c.Amount,2)!=c.Amount))
            throw new BadCommand("Invalid transfer");
        if (request is GetAccount q && (q.AccountId<=0 || q.MinPosition<0))
            throw new BadCommand("Invalid query");
        return next(ct);
    }
}
public sealed class TraceBehavior<T,R>(ILogger<TraceBehavior<T,R>> log) : IPipelineBehavior<T,R>
    where T : notnull
{
    public async Task<R> Handle(T request,RequestHandlerDelegate<R> next,CancellationToken ct)
    {
        var start=System.Diagnostics.Stopwatch.GetTimestamp();
        try { return await next(ct); }
        finally { log.LogInformation("Request {Type} duration {Ms}",typeof(T).Name,
            System.Diagnostics.Stopwatch.GetElapsedTime(start).TotalMilliseconds); }
    }
}
```

Replace `Program.cs`:

```csharp
using System.Security.Claims;
using MediatR;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;

var b=WebApplication.CreateBuilder(args);
b.Services.AddProblemDetails();
b.Services.AddHttpContextAccessor();
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority=b.Configuration["Auth:Authority"] ?? throw new InvalidOperationException("Authority required");
    o.Audience=b.Configuration["Auth:Audience"] ?? throw new InvalidOperationException("Audience required");
    o.MapInboundClaims=false;
});
b.Services.AddAuthorization();
b.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(
    b.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection required")));
b.Services.AddMediatR(c =>
{
    c.RegisterServicesFromAssemblyContaining<PostHandler>();
    c.AddOpenBehavior(typeof(TraceBehavior<,>));
    c.AddOpenBehavior(typeof(AuthorizeBehavior<,>));
    c.AddOpenBehavior(typeof(ValidateBehavior<,>));
});
var app=b.Build();
app.UseExceptionHandler();
app.UseAuthentication(); app.UseAuthorization();
var api=app.MapGroup("/v1").RequireAuthorization();
api.MapPost("/transfers",async (TransferBody body,HttpContext ctx,ISender sender,CancellationToken ct) =>
{
    if (!TryActor(ctx.User,out var tenant,out var actor)) return Results.Forbid();
    if (!Guid.TryParse(ctx.Request.Headers["Idempotency-Key"].ToString(),out var key))
        return Results.Problem(statusCode:400,title:"Valid Idempotency-Key required");
    try
    {
        var r=await sender.Send(new PostTransfer(tenant,actor,key,body.SourceId,body.DestinationId,body.Amount),ct);
        return Results.Ok(r); // receipt, not settlement; both first and replay return 200
    }
    catch (UnauthorizedAccessException) { return Results.Forbid(); }
    catch (BadCommand) { return Results.Problem(statusCode:400,title:"Invalid command"); }
    catch (SqlException e) when(e.Number is 51003 or 51005 or 51004)
    { return Results.Problem(statusCode:409,title:"Transfer rejected or conflicting request"); }
    catch (SqlException e) when(e.Number==1205 || e.Number==-2)
    { return Results.Problem(statusCode:503,title:"Retry with original Idempotency-Key; outcome may be unknown"); }
});
api.MapGet("/accounts/{id:int}",async (int id,long? minPosition,HttpContext ctx,ISender sender,CancellationToken ct) =>
{
    if (!TryActor(ctx.User,out var tenant,out var actor)) return Results.Forbid();
    try { return Results.Ok(await sender.Send(new GetAccount(tenant,actor,id,minPosition??0),ct)); }
    catch (UnauthorizedAccessException) { return Results.Forbid(); }
    catch (BadCommand) { return Results.Problem(statusCode:400,title:"Invalid query"); }
    catch (AccountMissing) { return Results.NotFound(); }
    catch (ProjectionPending)
    {
        ctx.Response.Headers["Retry-After"]="1";
        return Results.Json(new {status="projection_pending"},statusCode:202);
    }
});
app.Run();
static bool TryActor(ClaimsPrincipal user,out int tenant,out Guid actor)
{
    bool t=int.TryParse(user.FindFirstValue("tenant_id"),out tenant);
    bool a=Guid.TryParse(user.FindFirstValue("sub"),out actor);
    return t && a && tenant>0 && actor!=Guid.Empty;
}
public partial class Program { }
```

Use HTTPS; provision permission claims and test tokens via approved identity provider. Unexpected exceptions receive generic Problem Details. A 500 or disconnected request is not proof of rollback. `minPosition` is scoped to the same tenant stream and generation lineage; production use a signed consistency token and bound polling to prevent resource abuse. GET 202 is a documented application-specific pending response; alternative 503 or authoritative fallback may better suit a particular client. Return Cache-Control no-store on sensitive financial responses (configure globally in production). Use explicit rate limits and resource authorization as in Guide 06. Query handler must not call command handler. Trace does not log sensitive payload or idempotency key.

### Lab F — Transaction behavior for application-owned commands

The main transfer handler intentionally does not use this behavior. For a different feature with EF-owned mutations, explicitly mark participating requests and require a shared scoped context. The handler must not independently commit or publish messages. This example assumes retries are disabled; with retries enabled wrap the entire operation in a retry strategy that creates a fresh scope/context per attempt and verifies durable receipts. A result representing failure must not accidentally commit staged changes; this contract uses exceptions for aborts.

```csharp
public interface IEfAtomicCommand { }
public sealed class EfTransactionBehavior<T,R>(BankDb db)
    : MediatR.IPipelineBehavior<T,R> where T : notnull
{
    public async Task<R> Handle(T request,MediatR.RequestHandlerDelegate<R> next,
        CancellationToken ct)
    {
        if (request is not IEfAtomicCommand) return await next(ct);
        if (db.Database.CurrentTransaction is not null)
            throw new InvalidOperationException("Unexpected nested transaction");
        await using var tx=await db.Database.BeginTransactionAsync(ct);
        var result=await next(ct);
        await db.SaveChangesAsync(ct);
        await tx.CommitAsync(ct);
        return result;
    }
}
```

Use `using Microsoft.EntityFrameworkCore;` in this file. Register only if a feature explicitly uses the same scoped `BankDb` and this ownership contract. Put authorization and structural validation outside the transaction. Idempotency lookup and write are inside the atomic boundary, with a unique key and an appropriate lock or conflict-recovery protocol. Avoid universal transaction behavior for queries or stored-procedure commands. For a direct dispatcher, inject `IRequestHandler<PostTransfer,TransferReceipt>` in a typed service and explicitly compose authorization, validation and tracing around it; do not call the handler directly in production if that bypasses policies.

### Lab G — Failure injection and multi-session concurrency

Execute from a fresh database. The following uses deterministic identities. Every independent test that expects opening balances must reset the disposable database using Lab A; do not delete individual history rows to reset a financial test.

```sql
USE CqrsDecisionLab;
DECLARE @actor uniqueidentifier='00000000-0000-0000-0000-000000000001',
 @key uniqueidentifier='00000000-0000-0000-0000-000000000101';
EXEC cmd.PostTransfer 1,@actor,@key,1,2,125.00;
EXEC cmd.PostTransfer 1,@actor,@key,1,2,125.00;
SELECT * FROM cmd.Account WHERE TenantId=1;
SELECT * FROM qry.AccountSummary WHERE TenantId=1 AND Generation=1;
SELECT * FROM cmd.Receipt WHERE TenantId=1;
SELECT * FROM cmd.Outbox WHERE TenantId=1;
```

Expected: one receipt, two postings, one event, source 875, destination 625, projection initially 1000/500. Replay returns the original transfer ID and position 1. Execute the same request with amount 126; expect 51003 and no change. Inject failure with a new request ID and `@Fail=1`; expect 51006, no change in balance, receipt or stream. Call projector with `@Fail=1`; expect 51103, checkpoint 0, inbox empty, balances unchanged. Then `EXEC qry.ApplyNext 1,1;` twice: first applies position 1, second returns Applied=0; read balances become 875/625. Verify GET with minPosition=1 returns pending before application and current afterwards. For simulated lost acknowledgement, discard the successful command response and resend original key; for real transport failure use a test proxy cutting connection around commit and reconcile authoritative receipt. Do not claim a deterministic commit outcome for network injection.

Two sessions (fresh lab): start both commands with distinct keys and 800 debit from account 1. Exactly one can commit and remaining source is 200. To reliably observe waiting, session A can first hold the stream lock in a separate explicit transaction, then session B calls the procedure; A rolls back to release the lock. Never invoke the transaction-owning procedure while holding an outer transaction. Example lock experiment:

```sql
-- Session A
BEGIN TRAN;
SELECT LastPosition FROM cmd.Stream WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=1;
WAITFOR DELAY '00:00:10';
ROLLBACK;
-- Session B, run separately while A is waiting:
-- EXEC cmd.PostTransfer 1,'00000000-0000-0000-0000-000000000001',
-- '00000000-0000-0000-0000-000000000102',1,2,800;
```

Run two independent `qry.ApplyNext 1,1` calls concurrently after two successful commands: each applies a different position, or returns no work if stream drained. Inject failure after inbox insertion; no deduplication entry must survive without effect. For deadlock experiment use a separate scratch table and reverse acquisition order in two sessions; capture the graph from system_health Extended Events. Retry the full operation with original key after SQL 1205. Use bounded exponential backoff with jitter, a deadline and a single retry owner; do not retry infinite business rejections. To test cross-tenant isolation call GET with tenant 2 token and account 1; it must return tenant 2 state, never tenant 1. Deny mismatched actor claim in direct pipeline invocation.

### Lab H — Projection rebuilding, checkpointing and cutover

The static account universe and retained transfer events make a deterministic replay from opening balances possible. Production account creation, closure, fees, reversals and opening balance changes must be represented in the rebuild source. If only current-state tables and a short-lived outbox exist, use a consistent snapshot and coordinated change capture watermark (or quiesce writers), not a replay of incomplete history.

```sql
-- One-time shadow generation initialization. Keep old generation serving.
BEGIN TRAN;
INSERT qry.AccountSummary SELECT 2,TenantId,AccountId,OpeningBalance FROM cmd.Account;
INSERT qry.Checkpoint SELECT 2,TenantId,0 FROM cmd.Stream;
COMMIT;
GO
-- Repeat per tenant until no work. Bound batches in real workers.
DECLARE @r table(Applied bit);
DECLARE @i int=0;
WHILE @i<10000
BEGIN
 DELETE FROM @r;
 INSERT @r EXEC qry.ApplyNext 2,1;
 IF NOT EXISTS(SELECT 1 FROM @r WHERE Applied=1) BREAK;
 SET @i+=1;
END;
GO
-- Run equivalent loop for tenant 2.
```

The shadow generation can catch up while writers continue. For this lab cutover uses a brief maintenance window: stop command and projector workers, drain in-flight operations, verify all checkpoints equal committed source positions and compare every account. Resume workers after switch; readers never choose generation from untrusted request. Keep previous generation until rollback policy expires, and catch it up before switching back. A production online cutover needs a coordinated fence/epoch, validation at a consistent source position, and protection against stale worker leases. A checkpoint from an abandoned generation must not advance the new generation.

```sql
SET XACT_ABORT ON;
BEGIN TRY
 BEGIN TRAN;
 IF EXISTS(SELECT 1 FROM cmd.Stream s LEFT JOIN qry.Checkpoint c
 ON c.TenantId=s.TenantId AND c.Generation=2
 WHERE c.Position IS NULL OR c.Position<>s.LastPosition)
 THROW 51200,'Shadow not caught up',1;
 IF EXISTS(SELECT TenantId,AccountId,Balance FROM cmd.Account
 EXCEPT SELECT TenantId,AccountId,Balance FROM qry.AccountSummary WHERE Generation=2)
 OR EXISTS(SELECT TenantId,AccountId,Balance FROM qry.AccountSummary WHERE Generation=2
 EXCEPT SELECT TenantId,AccountId,Balance FROM cmd.Account)
 THROW 51201,'Shadow mismatch',1;
 UPDATE qry.ActiveGeneration SET Generation=2 WHERE Id=1;
 COMMIT;
END TRY
BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 THROW;
END CATCH;
```

```mermaid
flowchart LR
 A[(Authoritative source)] --> B[Generation 1 live]
 A --> C[Generation 2 shadow replay]
 C --> D[Reconcile at fenced watermark]
 D --> E[Atomic routing switch]
 E --> F[Retain old generation]
```

Worker implementation exercise: use BackgroundService with bounded polling and backoff; create an async DI scope for each batch or a new context from factory; use one SQL call to ApplyNext per item; on error retain checkpoint, alert and back off. No unbounded Task.WhenAll. For separate databases, use broker consumer groups and a target-side transaction; source relay uses durable pending state, lease token, stable ID, mark sent after publish acknowledgement; a lost acknowledgement leads to redelivery. A lease does not prevent duplicate publishes, so destination inbox is mandatory. Broker deployment and consumer code are extensions, not part of the main local lab.

### Lab I — Reconciliation and profiling

```sql
-- Each journal must have exactly two postings, with correct amounts and accounts.
SELECT r.TenantId,r.TransferId
FROM cmd.Receipt r LEFT JOIN cmd.Posting p
 ON p.TenantId=r.TenantId AND p.TransferId=r.TransferId
GROUP BY r.TenantId,r.TransferId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.AccountId)<>2 OR COALESCE(SUM(p.SignedAmount),0)<>0
 OR SUM(CASE WHEN p.AccountId=r.SourceId AND p.SignedAmount=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=r.DestinationId AND p.SignedAmount=r.Amount THEN 1 ELSE 0 END)<>1;
-- Account balance conservation per account (not just global totals).
SELECT a.TenantId,a.AccountId,a.Balance
FROM cmd.Account a LEFT JOIN cmd.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.Balance,a.OpeningBalance
HAVING a.Balance<>a.OpeningBalance+COALESCE(SUM(p.SignedAmount),0);
-- Missing or mismatched outbox facts.
SELECT r.TransferId FROM cmd.Receipt r LEFT JOIN cmd.Outbox o
 ON o.TenantId=r.TenantId AND o.Position=r.Position
WHERE o.EventId IS NULL OR o.TransferId<>r.TransferId OR o.Amount<>r.Amount
 OR o.SourceId<>r.SourceId OR o.DestinationId<>r.DestinationId;
-- Lag and oldest outstanding event, active generation only.
SELECT s.TenantId,s.LastPosition,c.Position AppliedPosition,
 s.LastPosition-c.Position PendingEvents,
 DATEDIFF_BIG(second,MIN(o.OccurredAt),SYSUTCDATETIME()) OldestPendingSeconds
FROM cmd.Stream s JOIN qry.Checkpoint c ON c.TenantId=s.TenantId
JOIN qry.ActiveGeneration g ON g.Id=1 AND g.Generation=c.Generation
LEFT JOIN cmd.Outbox o ON o.TenantId=s.TenantId AND o.Position>c.Position
GROUP BY s.TenantId,s.LastPosition,c.Position;
```

Reconciliation queries should return no anomalous rows for first three statements. To reconcile lagging projection, compare its balance against opening balances plus postings joined to receipts up through the checkpoint, not current account balances. Use one consistent snapshot or maintenance window. Track missing generation/tenant rows separately (inner joins can mask absence). For profiling enable actual plans in SSMS, run SET STATISTICS IO,TIME ON and compare direct account access with projection reads; both are simple PK seeks here, so no claim of speedup. Add a statement summary grouped by account/date from postings and compare aggregate query versus indexed summary on synthetic high-volume workload. Maintain equivalent data freshness and output shape; include write overhead and rebuild costs. Use Query Store to assess plan variation, not estimated plan cost as elapsed duration.

### Lab J — Unit, architecture and HTTP tests

Create xUnit project referencing lab; add `Microsoft.AspNetCore.Mvc.Testing` 10.x for HTTP integration. Example pure model test uses a fresh account only for invalid input; positive balance construction should be added via a validated factory in production. Prefer independent integration fixtures instead of mutating static test accounts across parallel tests.

```csharp
using Xunit;
public sealed class ValidationTests
{
    [Fact] public async Task Invalid_amount_never_invokes_handler()
    {
        var called=false;
        var b=new ValidateBehavior<PostTransfer,TransferReceipt>();
        var c=new PostTransfer(1,Guid.NewGuid(),Guid.NewGuid(),1,2,1.001m);
        await Assert.ThrowsAsync<BadCommand>(() => b.Handle(c,_ =>
        {
            called=true;
            return Task.FromResult(new TransferReceipt(Guid.NewGuid(),1,false));
        },CancellationToken.None));
        Assert.False(called);
    }
}
```

For architecture enforcement in the production multi-project layout, use reflection over project assembly references plus project-reference graph checks in CI. Example test given actual domain assembly marker `Bank.Domain.Account`: `Assert.DoesNotContain(typeof(Bank.Domain.Account).Assembly.GetReferencedAssemblies(), a => a.Name!.StartsWith("Microsoft.EntityFrameworkCore") || a.Name.StartsWith("MediatR") || a.Name.StartsWith("Dapper") || a.Name.StartsWith("Microsoft.AspNetCore"));` This is an adaptation exercise, not executable in the single-project lab. Also prohibit query handlers from referencing command ports via architecture rules (assembly boundaries or Roslyn analyzer), and direct SQL writes outside approved adapters. A reflection test alone cannot detect string-based dependencies or all indirect coupling.

HTTP integration: configure a test-only authentication handler in WebApplicationFactory, assert 401 anonymous, 403 missing permission, 400 invalid amount, 200 first and duplicate command same ID, 409 mismatched payload, pending query 202, then 200 after projector. Use real SQL Server for constraints, locking and provider translation; EF InMemory is not a relational substitute. Test pipeline ordering by appending enter/exit markers and asserting authorization/validation short-circuit before SQL. Clean up disposable database only after all clients stop; use `DROP DATABASE CqrsDecisionLab` from master after confirming name and environment.

## 06. Enterprise scenarios

| Scenario | Write authority | Query model | Consistency contract |
|---|---|---|---|
| Internal transfer | Ledger transaction | Account summary | Receipt immediate; summary watermark |
| Payment authorization | Available-funds authority | Risk dashboard | Never authorize against stale dashboard |
| Card authorization | Reservation state | Customer feed | Eventual notification, authoritative reservation |
| Settlement | Batch and posting journal | Clearing report | Reconcile by batch and currency |
| Customer profile | Customer context | Search index | Eventual search; authoritative consent checks |
| Regulatory reporting | Governed ledger | Versioned as-of snapshot | Completeness and lineage, not live mutable report |
| Fraud review | Case workflow | Feature projection | Freshness budget; fail-safe policy |

For external payments, a local receipt means the instruction or internal posting committed, not that external settlement occurred. Model states Requested, Reserved, Submitted, OutcomeUnknown, Confirmed, Failed and Compensated; preserve external reference and reconcile before releasing funds if outcome unknown. A command pipeline should not hold a database transaction across an HTTP call. Use outbox to start a durable saga; compensation is a new financial transaction, not deletion of history. Separate read models for customer, operations and compliance may differ in security, retention and latency. Never expose sensitive projection columns just because original write model is protected. Tenant-scoped cache keys include actor permissions, policy version and freshness requirements.

## 07. Performance, security and operations

### Capacity and benchmark methodology

At 500 transfers/s and 2 events per transfer, arrival rate is 1,000 events/s. A projector sustaining 1,250/s has 250/s spare capacity. After 5 minutes downtime, backlog = 300,000; drain time while writes continue = 300,000/250 = 1,200 s (20 min). If processing capacity <= arrival rate backlog never drains at constant load. At 500 transfers/s and 1,200 retained bytes per transfer, daily modeled growth = 51.84 GB (decimal), before indexes, logs, replicas, backups and projections. At mean command occupancy 40 ms, Little's Law gives 20 concurrent occupied connections on average; tail latency and pool ceilings need independent headroom. A hot tenant serial lock with mean hold 4 ms has ideal upper bound 250 commands/s for that tenant before other costs. Partitioning changes ordering and cross-partition guarantees; do not simply remove locks.

Benchmark in controlled staging: fixed hardware, SQL version, compatibility, schema/indexes, workload distribution, isolation, connection pool settings, exact package versions. Warm up JIT, EF and database caches; measure cold startup separately. Compare CRUD/direct projection, synchronous projection, async shared and separate DB at equal correctness/freshness contract. Use open-loop load at several arrival rates; record achieved throughput, queue wait, p50/p95/p99, errors, allocations, GC, CPU, log bytes, waits and read/write I/O. Include hot tenants and concurrent rebuild. Avoid coordinated omission (record latency from scheduled arrival, not just when worker starts). Reconcile every accepted identity. Repeat runs and report variance. No invented measured results.

| Experiment | Throughput | p95/p99 | SQL reads/CPU | Lag | Correctness |
|---|---|---|---|---|---|
| Direct query | TBD | TBD | TBD | n/a | TBD |
| Sync summary | TBD | TBD | TBD | n/a | TBD |
| Async shared | TBD | TBD | TBD | TBD | TBD |
| Async separate | TBD | TBD | TBD | TBD | TBD |
| Rebuild under load | TBD | TBD | TBD | TBD | TBD |

### Security and observability

Use JWT validation with trusted issuer/audience/signature/lifetime; resource authorization after authentication, including replay and query endpoints. Use separate command EXECUTE, read SELECT on approved views/procedures and worker EXECUTE identities. In SQL lab ownership chaining may allow procedures to access underlying tables without direct grants; test effective permissions. Production tenant identity comes from verified claims and account grants, not request header or client payload. Protect connection secrets with managed identity or vault; use TLS, encrypted backups and sensitive-field minimization. A projection is another copy of sensitive data subject to deletion, residency and access policies. Log event IDs/trace IDs without account details or raw payload; avoid tenant ID as unbounded metric label. Record authorization rejection counts, transaction duration, deadlocks, receipt conflict/replay, pending events, oldest age, processing rate, gap/duplicate count and rebuild progress. Trace command, outbox, broker and consumer via propagated correlation, not a single long-lived transaction.

Illustrative SLOs: command p99 < 250 ms at approved load; 99.9% successful eligible requests per month; projection oldest pending < 5 s for 99% of observations; explicit recovery time and data loss budgets. These are examples, not regulatory or measured thresholds. Monitor both API availability and business outcome correctness. Alert when checkpoint ceases advancing despite backlog, not simply on idle stream. Use Query Store, actual plans, system_health deadlock graphs, SQL waits, OpenTelemetry spans and counters. Apply Guide 13 HA/DR: authoritative receipts and events must survive recovery consistently; a read store ahead of restored write authority must be fenced and rebuilt; reconcile external effects before replay. Independent backups, tested restore and immutable recovery evidence are mandatory.

### Operational runbooks

| Incident | First action | Recovery / exit criterion |
|---|---|---|
| Projection lag | Compare arrival and apply rates; inspect locks | Increase safe capacity, throttle noncritical reads; lag within budget |
| Poison event | Stop affected partition, preserve payload securely | Fix decoder/data or authorized corrective replay; no gap |
| Duplicate delivery | Inspect inbox and source ID | Confirm one local effect and acknowledge |
| Lost commit response | Verify receipt on current writer | Return original result or replay same key |
| Rebuild mismatch | Freeze cutover | Compare source watermark, missing events and per-account totals |
| Read DB outage | Degrade or authorized authoritative fallback with budget | Restore/replay, compare checkpoint and state |
| Source failover | Fence previous writer, inspect RPO | Reconcile receipts and external effects; resume only after authority established |
| Hot partition | Capture lock waits and workload skew | Reduce scope or redesign partition; revalidate cross-partition invariant |

## 08. Best practices and anti-patterns

| Anti-pattern | Corrective decision |
|---|---|
| CQRS everywhere | Use CRUD for simple capabilities |
| Treat CQRS as microservices | Logical separation first |
| Require event sourcing | Decide source of truth separately |
| Mediator as broker | Durable transport for cross-process work |
| Generic handler with many business operations | Feature-specific contracts |
| Nested command dispatch | Explicit orchestration and ownership |
| Transaction around every query | Choose needed isolation only |
| Double transaction ownership | One commit owner |
| Retry individual debit | Retry full idempotent operation |
| New idempotency key on retry | Stable original identity |
| Return cached receipt before authorization | Reauthorize replay |
| Hash ambiguous serialized payload | Versioned canonical form or field comparison |
| Use stale balance for debit | Authoritative conditional write |
| Publish before commit | Transactional outbox |
| Mark sent before publish | Mark only after acknowledged publish |
| Assume exactly-once transport | Inbox and idempotent effects |
| Commit inbox alone | Atomic effect plus checkpoint |
| Maximum identity as checkpoint | Contiguous commit-aware position |
| Skip poison financial event | Repair, replay, reconcile |
| Global ordering unnecessarily | Partition by required causality |
| Delete outbox then expect full replay | Define retained source or snapshot |
| Rebuild live table in place | Shadow generation and fenced switch |
| Compare lagging balances to live | Same-watermark reconciliation |
| No read-your-writes contract | Minimum position or authoritative read |
| Cache without tenant/actor scope | Explicit security-aware keys |
| Leak raw events to browser | Versioned authorized DTOs |
| Trust projection permissions for command | Authoritative policy checks |
| Unbounded polling/retries | Backpressure, deadline, jitter |
| Benchmark mediator only | Measure end-to-end workload |
| Treat 202 as settlement | Explicit workflow states |
| Use NOLOCK to avoid lag | Correct isolation and tuning |
| Ignore restore divergence | Fence, rebuild and reconcile |

## 09. Testing and validation

| Test | Evidence / expected result |
|---|---|
| Valid command | One receipt, two postings, one event |
| Zero, negative, excess precision | Rejected before SQL binding |
| Amount overflow | Rejected or rolled back |
| Same account | Rejected |
| Unknown account | No effects |
| Insufficient funds | No negative balance |
| Same key same payload | Original identity |
| Same key different payload | Conflict |
| Same key different tenant | Independent identity, no leakage |
| Same key different actor | Independent scope according to contract |
| Anonymous | 401 |
| Missing permission | 403 |
| Cross-tenant resource | No unauthorized data |
| Invalid request pipeline | Handler not invoked |
| Behavior ordering | Trace outermost, auth before persistence |
| Concurrent competing debit | At most one accepted if combined exceeds funds |
| Concurrent duplicate command | Single committed effect |
| Failure after debit | Complete rollback |
| Lost commit acknowledgement | Replay reconciles original identity |
| Deadlock victim | Bounded full retry |
| Cancellation during commit | Unknown outcome handled |
| Projector fails after inbox | Inbox and effects rolled back |
| Two projectors same partition | No duplicate effects |
| Duplicate delivery | One effect |
| Out-of-order delta | No checkpoint advancement |
| Missing retained event | Alert and halt gap |
| Stale projection | Pending or declared freshness |
| Read-your-writes minimum | Never return lower watermark as current |
| Rebuild with live writes | Shadow catches up |
| Cutover mismatch | Refused |
| Previous generation rollback | Verified catch-up before switch |
| Read store outage | Controlled fallback or error |
| Restore divergence | Fence and rebuild |
| Architecture references | No forbidden dependencies |
| Sustained overload | Bounded queues, measured lag |
| Financial reconciliation | Per-account and journal equality |

Use unit tests for deterministic policies, contract tests for every adapter, integration tests against SQL Server, multi-session races with barriers (not arbitrary sleeps except deliberate blocking demonstration), broker tests for duplicate/late events, load tests and restore rehearsals. Test schema compatibility using old and new producer/consumer versions. Keep test-only failure switches inaccessible to production clients. Track test seed, commit hash, versions, plans, traces and reconciliation artifacts. Expected results are not claims of executed tests.

## 10. Production readiness checklist

- [ ] Business invariant and authoritative writer identified.
- [ ] CQRS complexity justified by measured need.
- [ ] Write and query contracts versioned independently.
- [ ] Transaction owner explicit and tested.
- [ ] No remote HTTP call inside local financial transaction.
- [ ] Stable actor/tenant/request identity defined.
- [ ] Canonical payload comparison and receipt retention approved.
- [ ] Authorization performed before replay and read.
- [ ] Account-level permissions enforced.
- [ ] Financial precision and currency policy explicit.
- [ ] Database constraints and concurrency tests pass.
- [ ] Outbox committed with business changes.
- [ ] Relay lease and duplicate handling verified.
- [ ] Inbox, effect and checkpoint atomic.
- [ ] Source ordering and gap semantics documented.
- [ ] Retention covers replay and rebuild.
- [ ] Poison-event recovery rehearsed.
- [ ] Read freshness and minimum position contract published.
- [ ] Fallback resource budget tested.
- [ ] Shadow generation rebuild validated.
- [ ] Cutover and rollback fenced.
- [ ] Per-account reconciliation automated.
- [ ] SQL plans and write amplification measured.
- [ ] Load, lag and hot partitions tested.
- [ ] Bounded retries, deadlines and cancellation handling.
- [ ] Least-privilege SQL identities validated.
- [ ] Projection privacy and residency approved.
- [ ] Telemetry redacted and alerts actionable.
- [ ] HA/DR restores and writer fencing rehearsed.
- [ ] Package versions and MediatR licensing reviewed.
- [ ] CI architecture rules and contract tests enforced.
- [ ] Operational ownership, incident runbooks and ADR approved.

## 11. Architecture Decision Record

**ADR-BE-009 — Selective CQRS for banking application. Status: proposed.**

Context: transaction correctness is paramount; read-heavy dashboards and statements may benefit from independent query shapes. Existing modular monolith and SQL Server reduce distributed complexity. Payment workflows need durable command identity and auditable state.

Decision: use logical CQRS and feature-oriented handlers by default in complex domains, direct projections for ordinary queries, materialized async read models only when freshness and measured performance justify them. Keep financial write authority in local SQL transactions; persist receipts and outbox with journal. Use per-partition ordering, atomic inbox/checkpoint and shadow rebuild. MediatR is optional subject to dependency/licensing review; direct handlers are acceptable. Event sourcing is not the default. Separate read database only after capacity and recovery evidence.

Alternatives: CRUD (preferred for simple domains), synchronous summary (for strict freshness at extra write cost), independent async read store (for genuine isolation), event sourcing (for authoritative event history). Consequences: clearer read/write ownership but more contracts and tests; async models add lag and operational work; lab tenant-wide ordering is a deliberate simplification and potential bottleneck. Review after sustained SLO breach, changed retention or workload, or material domain changes. Rollback: route eligible queries to authoritative reads under capacity controls, keep write model unchanged, drain or retire projection safely. Do not drop receipts/events prematurely.

Reusable ADR template: ID/title; status/date/owners; context and invariant; options and evidence; decision and scope; consistency and security contracts; transaction ownership; capacity and cost; consequences; migration and rollback; tests and acceptance gates; observability and runbooks; review trigger; references.

## 12. Official references and further reading

Microsoft documentation (core CQRS, event sourcing, materialized views, EF transactions/concurrency/provider and retry references verified through search during authoring; other links are further-reading starting points):

1. [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)
2. [Materialized View pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/materialized-view)
3. [Event Sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing)
4. [Minimize coordination](https://learn.microsoft.com/en-us/azure/architecture/guide/design-principles/minimize-coordination)
5. [Cloud design patterns](https://learn.microsoft.com/en-us/azure/architecture/patterns/)
6. [Compensating Transaction](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
7. [Asynchronous Request-Reply](https://learn.microsoft.com/en-us/azure/architecture/patterns/async-request-reply)
8. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
9. [Connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
10. [Concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
11. [SQL Server EF provider](https://learn.microsoft.com/en-us/ef/core/providers/sql-server/)
12. [Efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
13. [Tracking queries](https://learn.microsoft.com/en-us/ef/core/querying/tracking)
14. [DbContext lifetime](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
15. [ASP.NET Core Minimal APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis/overview?view=aspnetcore-10.0)
16. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
17. [Claims authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/claims?view=aspnetcore-10.0)
18. [Hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0)
19. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
20. [Change data capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server)
21. [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
22. [C# records](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/builtin-types/record)
23. [Dependency injection](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection)
24. [Domain events](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/domain-events-design-implementation)
25. [Designing a CQRS microservice](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/apply-simplified-microservice-cqrs-ddd-patterns)

Vendor references: [MediatR setup](https://docs.mediatr.io/en/latest/Setup.html), [behaviors](https://docs.mediatr.io/en/latest/Behaviors.html), [MediatR package](https://www.nuget.org/packages/MediatR/14.2.0), [Dapper](https://github.com/DapperLib/Dapper).

Handbook connections: Guides 01 (architecture), 02 (DDD), 03 (SOLID), 04 (OO/FP), 05 (DI), 06 (API), 07 (data access), 08 (transaction management); SQL Server Guides 04 (concurrency), 06 (error handling), 10 (integration), 11 (observability), 12 (DevOps), 13 (HA/DR), 14 (enterprise architecture).

**Validation disclosure:** This guide is authored and structurally checked, not runtime-certified. C# compilation, SQL execution, Mermaid rendering, load tests and external broker deployments have not been performed. The main lab is local polling with retained events, a fixed account universe and simplified tenant permissions. Production account authorization, complete accounting, external settlement, online cutover, independent broker/read-store deployment and CI infrastructure require additional implementation. Package selection, illustrative SLOs and the proposed ADR are design defaults, not user-approved production decisions.
