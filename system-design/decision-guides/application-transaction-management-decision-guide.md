# Backend Engineering Handbook — Guide 08
# Application Transaction Management Decision Guide

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160). **Scope:** relational transaction ownership, financial correctness, retries and cross-service workflows. Labs are educational, use synthetic SGD balances, and must run in an isolated database. Examples are statically authored, not executed or compiled; diagram rendering is unverified. No benchmark numbers are measured.

## 01 — Core principles and mental models

A business operation, HTTP request, application use case, database transaction and distributed workflow are different boundaries. A request can fail after the database commits. A business workflow can span days while its local transactions last milliseconds. Never hold a database transaction open while waiting for a customer, external payment rail or broker.

| ACID property | Meaning | Banking implication |
|---|---|---|
| Atomicity | All local changes commit or none do | Debit, credit, receipt and outbox are inseparable |
| Consistency | Valid state transitions preserve declared invariants | Balanced postings and nonnegative available funds |
| Isolation | Concurrent execution obeys selected isolation semantics | Competing debits cannot spend the same funds |
| Durability | Committed effects survive failures within durability guarantees | Full durability, tested recovery, no reliance on delayed durability |

ACID does not automatically establish business correctness. A transaction that posts the wrong amount can be perfectly atomic. Define invariants before choosing an isolation level. The database is authoritative for concurrent monetary effects; a prior application-side balance check is merely advisory. Use exact decimal amounts, explicit currency, tenant-scoped identifiers, authenticated actor and durable request identity. Do not use floating point for currency. The simplified laboratory supports only SGD, two decimal places, internal transfers and nonnegative balances; real double-entry accounting additionally needs account classification, debit/credit conventions, fees, FX, reversals and settlement controls.

```mermaid
flowchart TD
    H[HTTP request] --> A[Authorization and validation]
    A --> U[Application use case]
    U --> T[Local database transaction]
    T --> B[Balance and journal changes]
    T --> R[Durable receipt]
    T --> O[Outbox]
    T --> C[Commit]
    C --> X[HTTP acknowledgement]
    C --> W[Independent relay]
    W --> M[Broker and consumer inbox]
```

### Ownership vocabulary

The **owner** creates, commits, rolls back and disposes the transaction. Participants use it but never independently commit it. A transaction-owning stored procedure must reject an unexpected ambient/local transaction or explicitly document participation. A transaction passed into Dapper is not owned by Dapper. An EF Core DbContext is a unit of work, not necessarily a transaction spanning its entire lifetime. A DI scope is not a transaction. Establish one owner per boundary and pass ownership explicitly in infrastructure contracts.

Application transaction policies: Required joins or creates a transaction; RequiresNew creates an independent transaction; Suppress executes without ambient participation. These names are System.Transactions semantics, not automatic propagation in arbitrary C# methods. Independent inner commits cannot be undone by an outer rollback and may block on locks held by the outer transaction. Nested SQL BEGIN TRAN increments @@TRANCOUNT; inner COMMIT does not independently make changes durable.

## 02 — Architecture and internal mechanisms

### 2.1 Local transactions and EF Core

For a relational provider, a single SaveChanges normally uses a transaction if needed. Two SaveChanges calls are not atomic together without an enclosing transaction. Queries before SaveChanges are not automatically protected by its transaction. ExecuteUpdate and ExecuteDelete execute immediately, bypass change tracking and do not automatically combine multiple invocations into one transaction. Tracked objects can remain stale after set-based changes.

```mermaid
sequenceDiagram
    participant A as Application
    participant E as EF Core
    participant S as SQL Server
    A->>E: BeginTransaction
    E->>S: BEGIN TRAN
    A->>E: SaveChanges #1
    E->>S: SAVE TRAN (when supported)
    E->>S: DML
    A->>E: SaveChanges #2
    E->>S: DML
    A->>E: Commit
    E->>S: COMMIT
    S-->>A: Acknowledgement (may be lost)
```

EF automatically uses a savepoint before SaveChanges within an existing transaction when supported. SQL Server MARS disables EF's savepoint creation even if MARS is not actively used. Keep MARS disabled for these labs. A savepoint does not release every lock, does not undo external effects and cannot repair an uncommittable transaction. After rollback to a savepoint, tracked objects may still reflect changes that no longer exist; reload or clear tracking before proceeding. SQL Server XACT_STATE() = -1 requires full rollback; savepoint rollback writes log and is not permitted in that state. Savepoints are not supported in distributed transactions.

### 2.2 Isolation and concurrency

| Isolation (SQL Server) | Read behavior | Trade-off |
|---|---|---|
| READ UNCOMMITTED | Dirty reads possible | Incorrect for authoritative financial decisions |
| READ COMMITTED (locking) | Committed reads, statement-to-statement changes possible | Read/write blocking |
| READ COMMITTED with RCSI | Statement-level versioned reads | Version storage; writes still lock |
| REPEATABLE READ | Holds read locks to end | Phantoms possible; increased blocking |
| SNAPSHOT | Transaction-level versioned reads | Update conflict 3960; write skew possible |
| SERIALIZABLE | Protects predicate ranges | Blocking and deadlocks; correct indexes matter |

Snapshot isolation does not make arbitrary cross-row invariants serializable. For example, two transactions can each see two active approvers and disable a different one, leaving none. Protect a shared guard row, serialize the predicate or redesign the invariant. RCSI does not remove write locks. A rowversion is an opaque concurrency token, not a timestamp. EF's tracked updates can test original tokens; set-based updates must add predicates and validate affected rows explicitly. For pessimistic concurrency, prefer a short transaction and ordered key acquisition; UPDLOCK and HOLDLOCK are tools, not universal prescriptions. Lock escalation and query plans affect actual lock footprint.

```mermaid
sequenceDiagram
    participant A as Request A
    participant D as Database
    participant B as Request B
    A->>D: Read balance 100
    B->>D: Read balance 100
    A->>D: Conditional debit 80
    D-->>A: 1 row, commit
    B->>D: Conditional debit 80
    D-->>B: 0 rows, reject
```

### 2.3 Retries and ambiguous outcomes

A SQL deadlock victim (1205) has its transaction rolled back. Retry the entire idempotent unit with bounded exponential delay and jitter, a fresh context and the original request identity. A lock timeout (1222), command timeout, cancellation or transport loss is not equivalent to a known rollback. Explicitly dispose/rollback the owner where possible; verify the durable outcome on an authoritative connection. A missing receipt during an outage is not evidence of failure. Do not read a lagging replica to decide whether to repeat a debit.

```mermaid
stateDiagram-v2
    [*] --> Submitted
    Submitted --> Committed: durable transaction succeeds
    Submitted --> Rejected: definitive business failure
    Submitted --> Unknown: response or commit acknowledgement lost
    Unknown --> Committed: matching receipt found
    Unknown --> Submitted: safely replay same identity
    Unknown --> Review: cannot establish outcome
    Committed --> [*]
    Rejected --> [*]
```

EF Core EnableRetryOnFailure enables provider execution strategies. A user-created transaction must be inside the execution strategy delegate, not outside it. Use fresh context per attempt and stable client-generated IDs, and verify commit state or make the complete operation safely replayable. ExecuteInTransactionAsync supports a verification callback for commit uncertainty. Do not layer unbounded HTTP retries over EF retries; coordinate total budget. Retry classification is provider-specific; never retry validation, authorization or insufficient funds blindly. Cancellation is a request to stop waiting, not proof a committed operation was reversed.

### 2.4 Ambient and distributed transactions

TransactionScope flows through async continuations only with TransactionScopeAsyncFlowOption.Enabled. Default isolation is Serializable; explicitly choose the required isolation and timeout. Complete votes for commit; actual completion occurs when the owning scope is disposed. Disposal is synchronous. Opening additional enlisted connections can promote a local transaction to a distributed one; do not assume connection pooling prevents promotion. SqlClient supports ambient transactions, but provider and platform capabilities differ. System.Transactions distributed transactions on modern .NET require Windows, explicit opt-in where applicable, MSDTC and compatible infrastructure. Verify topology, firewall, identity, coordinator recovery and failover support. Do not use DTC for ordinary HTTP or arbitrary broker calls.

```mermaid
sequenceDiagram
    participant C as Coordinator
    participant P as Participant A
    participant Q as Participant B
    C->>P: Prepare
    C->>Q: Prepare
    P-->>C: Durable yes vote
    Q-->>C: Durable yes vote
    Note over C: Persist decision
    C->>P: Commit
    C->>Q: Commit
    Note over P,Q: Recovery may wait for coordinator
```

Two-phase commit (2PC) coordinates an atomic decision across supporting participants; prepared resources can remain blocked during failures. It does not provide business compensation or universal exactly-once external effects. A saga instead commits independently and explicitly manages intermediate states, retries and compensations. Compensation is a new business transaction, not a historical rollback. An irreversible external settlement may require a reversal request or manual reconciliation, not deletion.

### 2.5 Reliable asynchronous integration

```mermaid
flowchart LR
    A[Local transaction] --> B[Business state]
    A --> O[Outbox row]
    O --> R[Relay with lease]
    R --> M[Broker]
    M --> I[Consumer inbox]
    I --> E[Local business effect]
    E --> K[Acknowledge after commit]
```

Outbox guarantees durable publication intent, not exactly-once delivery. Relay claims rows in a short transaction, publishes outside it and marks sent with a lease/fencing token. If publication succeeds but marking fails, duplicate delivery is expected. Inbox deduplication and the consumer effect must commit together; acknowledge only after commit. Use stable event IDs and tenant scope, ordering per aggregate where necessary, versioned schemas, poison-message handling and replay policies. Inbox retention must exceed replay/redelivery horizon or use a permanent business identity. Never equate broker deduplication with end-to-end financial correctness.

## 03 — Capability comparison matrices

| Mechanism | Owner | Atomic scope | Key risk |
|---|---|---|---|
| EF SaveChanges | EF | One save | Multiple saves not combined |
| EF BeginTransaction | Application | One connection/local transaction | Retry delegate must encompass transaction |
| ADO.NET SqlTransaction | Application | One connection | Commands must explicitly enlist |
| Dapper with transaction parameter | Caller | Same SqlTransaction | Omitted parameter or wrong connection |
| Cross-DbContext UseTransaction | Original owner | Shared DbConnection and DbTransaction | Context state divergence |
| Stored procedure owns transaction | SQL procedure | Defined SQL operation | Accidental outer transaction |
| TransactionScope | Ambient owner | Enlisted resources | Promotion, sync disposal, hidden propagation |
| MSDTC / 2PC | Coordinator | Compatible enlisted resources | In-doubt transactions and availability |
| Saga | Workflow | Multiple local commits | Compensation, intermediate inconsistency |

| Failure | Outcome known? | Response |
|---|---|---|
| Invalid input before DB | No commit | Reject, no retry |
| SQL 1205 | Victim rolled back | Retry whole unit with same key |
| SQL 3960 | Snapshot conflict | Roll back and reevaluate whole unit |
| EF optimistic conflict | Update did not match | Reload and resolve business conflict |
| SQL 1222 | Not necessarily whole transaction rolled back | Owner rollback, classify and retry only safely |
| Commit response lost | Unknown | Authoritative receipt or idempotent replay |
| Broker ack lost | Unknown delivery | Republish same event ID |
| External rail timeout | Unknown external effect | Query rail by stable reference; reconcile |

| Pattern | Availability | Consistency | Cost |
|---|---|---|---|
| Single local ACID | Depends on database | Strong within invariant boundary | Lowest coordination |
| 2PC | Depends on coordinator/participants | Atomic decision across participants | Locks and operational complexity |
| Orchestrated saga | Independent local availability | Eventual workflow consistency | Durable coordinator and compensation |
| Choreographed saga | Loose coupling | Eventual | Event dependency and debugging complexity |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A{Invariant must hold atomically?} -->|Yes| B{Same database ownership?}
    B -->|Yes| C[Local ACID transaction]
    B -->|No| D{Can redesign boundary?}
    D -->|Yes| C
    D -->|No| E{All participants support 2PC and risk accepted?}
    E -->|Yes| F[Evaluate distributed transaction]
    E -->|No| G[Redesign business contract or reservation workflow]
    A -->|No| H{Multiple independent services?}
    H -->|Yes| I[Saga plus outbox and inbox]
    H -->|No| C
```

Choose optimistic concurrency for infrequent competing edits with meaningful conflict resolution; use atomic conditional DML or short ordered locking for monetary debits. Avoid read-then-write with stale balance. Choose a transaction-owning stored procedure for a SQL-centric invariant that must be enforced regardless of application adapter. Choose EF transaction ownership when several aggregate writes share one relational unit of work. Use cross-context transactions only when contexts deliberately share ownership and connection; separate bounded contexts should not routinely depend on one another's tables.

Decision evidence: invariant list, transaction duration distribution, deadlock graphs, transaction log rate, retry budget, error taxonomy, external reconciliation protocol, authorization boundary, failover behavior. Document which committed effects may be repeated and which must be deduplicated. If the business cannot tolerate an intermediate state, saga is not a drop-in replacement for ACID.

## 05 — Practical implementation examples and laboratories

### Lab A — Isolated database and fixture

Run in SSMS/sqlcmd with appropriate privileges. Do not run on production. Start with a new database; scripts intentionally fail if the database or tables already exist. SQL Server service must have a test instance. No production credentials in source.

```sql
CREATE DATABASE TxDecisionLab;
GO
ALTER DATABASE TxDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE TxDecisionLab SET ALLOW_SNAPSHOT_ISOLATION ON;
GO
USE TxDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 Balance decimal(19,2) NOT NULL CHECK (Balance >= 0),
 Version rowversion NOT NULL,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId, AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 Amount decimal(19,2) NOT NULL CHECK(Amount > 0),
 CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId, RequestId),
 CONSTRAINT CK_Receipt_Distinct CHECK(SourceId <> DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Leg tinyint NOT NULL CHECK(Leg IN(1,2)), AccountId int NOT NULL,
 SignedAmount decimal(19,2) NOT NULL CHECK(SignedAmount <> 0),
 PRIMARY KEY(TenantId,RequestId,Leg),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Payload nvarchar(max) NOT NULL CHECK(ISJSON(Payload)=1),
 CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 LeaseToken uniqueidentifier NULL, LeaseUntil datetime2 NULL,
 SentAt datetime2 NULL,
 UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
CREATE INDEX IX_Outbox_Pending ON dbo.Outbox(CreatedAt,EventId)
 INCLUDE(LeaseUntil) WHERE SentAt IS NULL;
CREATE TABLE dbo.Inbox(
 Consumer nvarchar(100) NOT NULL, EventId uniqueidentifier NOT NULL,
 ProcessedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(Consumer,EventId));
CREATE TABLE dbo.Projection(
 TenantId int NOT NULL PRIMARY KEY, Transfers bigint NOT NULL);
CREATE TABLE dbo.Scratch(Id int PRIMARY KEY, Value int NOT NULL);
INSERT dbo.Scratch VALUES(1,0),(2,0);
INSERT dbo.Account(TenantId,AccountId,Balance)
VALUES(1,1,1000),(1,2,500),(2,1,1000),(2,2,500);
INSERT dbo.Projection VALUES(1,0),(2,0);
GO
```

### Lab B — Transaction-owning procedure with durable idempotency

Use exact precision at the API boundary before SQL parameter conversion. The SQL parameter has four decimals to catch common invalid scales; callers must reject more than two decimals before binding. The procedure accepts only trusted tenant IDs, internal transfers, and a lab-only fault switch; production should grant EXECUTE to a restricted identity and remove the fault switch. A request ID is scoped to tenant, and production must additionally enforce actor/resource authorization on replay. Rejected requests are not persisted by this particular contract; a later replay may succeed if funds change. If stable rejection replay is required, persist terminal rejection receipts separately with an explicit contract.

```sql
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int, @RequestId uniqueidentifier,
 @SourceId int, @DestinationId int, @Amount decimal(19,4),
 @InjectFailure bit = 0
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT <> 0 OR (@@OPTIONS & 2) = 2
 BEGIN
   RAISERROR('Requires independent transaction ownership and implicit transactions OFF',16,1);
   RETURN;
 END;
 SET XACT_ABORT ON;
 IF @TenantId IS NULL OR @RequestId IS NULL OR @SourceId IS NULL
 OR @DestinationId IS NULL OR @SourceId=@DestinationId
 OR @Amount IS NULL OR @Amount<=0 OR @Amount<>ROUND(@Amount,2)
 THROW 50001,'Invalid transfer',1;
 DECLARE @Resource nvarchar(255)=CONCAT('transfer:',@TenantId,':',@RequestId);
 DECLARE @LockResult int, @Low int=IIF(@SourceId<@DestinationId,@SourceId,@DestinationId),
 @High int=IIF(@SourceId>@DestinationId,@SourceId,@DestinationId), @Found int;
 BEGIN TRY
  BEGIN TRAN;
  EXEC @LockResult=sys.sp_getapplock @Resource=@Resource,
    @LockMode='Exclusive', @LockOwner='Transaction', @LockTimeout=5000;
  IF @LockResult<0 THROW 50002,'Request lock failed',1;
  IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId)
  BEGIN
    IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
      AND SourceId=@SourceId AND DestinationId=@DestinationId AND Amount=@Amount)
      THROW 50003,'Request payload mismatch',1;
    COMMIT;
    SELECT @RequestId AS RequestId, CAST(1 AS bit) AS Replayed;
    RETURN;
  END;
  SELECT @Found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@Low;
  IF @@ROWCOUNT<>1 THROW 50004,'Account missing',1;
  SELECT @Found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@High;
  IF @@ROWCOUNT<>1 THROW 50004,'Account missing',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount
    WHERE TenantId=@TenantId AND AccountId=@SourceId AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 50005,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 50006,'Injected failure after debit',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount
    WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 50004,'Account missing',1;
  INSERT dbo.Receipt(TenantId,RequestId,SourceId,DestinationId,Amount)
    VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@Amount);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@Amount),
                           (@TenantId,@RequestId,2,@DestinationId,@Amount);
  DECLARE @Payload nvarchar(max)=(SELECT @TenantId AS tenantId,@RequestId AS requestId,
    @Amount AS amount FOR JSON PATH,WITHOUT_ARRAY_WRAPPER);
  INSERT dbo.Outbox(EventId,TenantId,RequestId,Payload)
    VALUES(NEWID(),@TenantId,@RequestId,@Payload);
  COMMIT;
  SELECT @RequestId AS RequestId, CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
```

Ordered point reads reduce opposing transfer deadlocks but do not eliminate every deadlock (indexes, other writers, escalation). All writers must follow the same protocol. The request lock serializes same-key calls; uniqueness is an independent constraint. On successful commit, the receipt, both postings and outbox exist together. An HTTP response is not part of that transaction.

```sql
EXEC dbo.PostTransfer 1,'00000000-0000-0000-0000-000000000001',1,2,125;
EXEC dbo.PostTransfer 1,'00000000-0000-0000-0000-000000000001',1,2,125;
-- Expected: second call Replayed=1; balances 875 and 625.
BEGIN TRY
 EXEC dbo.PostTransfer 1,'00000000-0000-0000-0000-000000000002',1,2,50,1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
-- Expected 50006; unchanged balances; no receipt for request 2.
BEGIN TRY
 EXEC dbo.PostTransfer 1,'00000000-0000-0000-0000-000000000001',1,2,126;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
-- Expected 50003; original effect remains.
SELECT * FROM dbo.Account ORDER BY TenantId,AccountId;
SELECT * FROM dbo.Receipt;
SELECT * FROM dbo.Posting;
SELECT * FROM dbo.Outbox;
```

### Lab C — .NET solution and HTTP boundary

Use a local .NET 10 SDK and approved exact package versions. Commands below resolve the specified EF Core major line; lock the resolved versions before committing. Use a development certificate and integrated authentication or a securely supplied connection string. Never commit passwords. For local SQL Server with an untrusted development certificate, configure trust only in the isolated environment; production validates certificates.

```bash
dotnet new web -n TxLab -f net10.0
cd TxLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add package Dapper
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.*'
dotnet restore --use-lock-file
```

Set `ConnectionStrings__Bank`, `Auth__Authority`, `Auth__Audience` through environment or secret store. Provision an identity provider issuing a trusted `tenant_id` claim and `transfer.write` permission claim (lab convention). Use an actual authenticated principal, not a request-supplied tenant. Production needs account-level authorization, not merely tenant membership. Program.cs below is a teaching implementation, not a complete banking API.

```csharp
using System.Data;
using Dapper;
using Microsoft.Data.SqlClient;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.EntityFrameworkCore;

var builder = WebApplication.CreateBuilder(args);
var cs = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Bank connection missing");
builder.Services.AddProblemDetails();
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
    .AddJwtBearer(o => {
        o.Authority = builder.Configuration["Auth:Authority"];
        o.Audience = builder.Configuration["Auth:Audience"];
        o.MapInboundClaims = false;
    });
builder.Services.AddAuthorization(o => o.AddPolicy("post", p => p
    .RequireAuthenticatedUser().RequireClaim("permission", "transfer.write")));
builder.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(cs,
    sql => sql.EnableRetryOnFailure()));
builder.Services.AddSingleton(new TransferStore(cs));
var app = builder.Build();
app.UseExceptionHandler();
app.UseAuthentication();
app.UseAuthorization();
app.MapPost("/transfers", async (TransferInput input, HttpContext http,
    TransferStore store, CancellationToken ct) => {
    if (!int.TryParse(http.User.FindFirst("tenant_id")?.Value, out var tenant)
        || tenant <= 0) return Results.Forbid();
    if (input.RequestId == Guid.Empty || input.SourceId == input.DestinationId
        || input.Amount <= 0 || input.Amount > 999999999999999m
        || decimal.Round(input.Amount, 2) != input.Amount)
        return Results.Problem(statusCode:400, title:"Invalid transfer");
    try {
        var result = await store.PostAsync(tenant, input, ct);
        return Results.Ok(result);
    } catch (SqlException ex) when (ex.Number is 50003 or 50005) {
        return Results.Problem(statusCode:409, title:"Transfer conflict");
    } catch (SqlException ex) when (ex.Number is 50001 or 50004) {
        return Results.Problem(statusCode:400, title:"Invalid transfer or account");
    } catch (SqlException) {
        // Unknown outcome is not a rejection. Do not expose internal SQL errors.
        return Results.Problem(statusCode:503, title:"Outcome unavailable; retry same request identity");
    }
}).RequireAuthorization("post");
app.Run();

public sealed record TransferInput(Guid RequestId, int SourceId, int DestinationId, decimal Amount);
public sealed record TransferResult(Guid RequestId, bool Replayed);
public sealed class TransferStore(string connectionString)
{
    public async Task<TransferResult> PostAsync(int tenant, TransferInput x, CancellationToken ct)
    {
        for (int attempt = 0; ; attempt++)
        {
            try {
                await using var c = new SqlConnection(connectionString);
                await c.OpenAsync(ct);
                var p = new DynamicParameters();
                p.Add("TenantId", tenant); p.Add("RequestId", x.RequestId);
                p.Add("SourceId", x.SourceId); p.Add("DestinationId", x.DestinationId);
                p.Add("Amount", x.Amount, DbType.Decimal, precision:19, scale:4);
                return await c.QuerySingleAsync<TransferResult>(new CommandDefinition(
                    "dbo.PostTransfer", p, commandType:CommandType.StoredProcedure,
                    commandTimeout:15, cancellationToken:ct));
            } catch (SqlException ex) when (ex.Number == 1205 && attempt < 2) {
                await Task.Delay(TimeSpan.FromMilliseconds(50 * (1 << attempt)
                    + Random.Shared.Next(0,50)), ct);
            }
        }
    }
}
public sealed class Account
{
    public int TenantId { get; set; }
    public int AccountId { get; set; }
    public decimal Balance { get; set; }
    public byte[] Version { get; set; } = [];
}
public sealed class Scratch
{
    public int Id { get; set; }
    public int Value { get; set; }
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<Account> Accounts => Set<Account>();
    public DbSet<Scratch> ScratchRows => Set<Scratch>();
    protected override void OnModelCreating(ModelBuilder m)
    {
        m.Entity<Account>().ToTable("Account", "dbo").HasKey(a => new {a.TenantId,a.AccountId});
        m.Entity<Account>().Property(a => a.Balance).HasPrecision(19,2);
        m.Entity<Account>().Property(a => a.Version).IsRowVersion();
        m.Entity<Scratch>().ToTable("Scratch","dbo").HasKey(x => x.Id);
        m.Entity<Scratch>().Property(x => x.Id).ValueGeneratedNever();
    }
}
public partial class Program { }
```

The singleton store holds only immutable connection configuration; each operation opens/disposes its own connection. No ambient TransactionScope around the procedure. SqlClient connection pooling is independent of EF context pooling. The broad SQL error mapping is deliberately conservative; production classifies availability, defects and unknown outcomes separately and logs redacted diagnostics. For fully stable request replay return the original immutable receipt representation; `Replayed` here is explicit response metadata. Do not enable retries on another wrapper without a shared budget.

### Lab D — EF Core implicit and explicit transactions

The remaining C# snippets are methods to place in a separate lab class, with `using Microsoft.EntityFrameworkCore; using Microsoft.EntityFrameworkCore.Storage; using Microsoft.Data.SqlClient; using Dapper; using System.Data;`. Use the Scratch table for nonfinancial mutations, not direct account edits. Factory is the configured IDbContextFactory<BankDb> from Lab C.

```csharp
static async Task ImplicitAsync(IDbContextFactory<BankDb> factory, CancellationToken ct)
{
    await using var db = await factory.CreateDbContextAsync(ct);
    var a = await db.ScratchRows.SingleAsync(x=>x.Id==1,ct);
    var b = await db.ScratchRows.SingleAsync(x=>x.Id==2,ct);
    a.Value=10; b.Value=20;
    await db.SaveChangesAsync(ct); // one save, implicit atomicity
}
static async Task ExplicitAsync(IDbContextFactory<BankDb> factory, CancellationToken ct)
{
    await using var strategyContext = await factory.CreateDbContextAsync(ct);
    var strategy = strategyContext.Database.CreateExecutionStrategy();
    await strategy.ExecuteAsync(async () => {
        await using var db = await factory.CreateDbContextAsync(ct);
        await using var tx = await db.Database.BeginTransactionAsync(ct);
        await db.ScratchRows.Where(x=>x.Id==1)
            .ExecuteUpdateAsync(s=>s.SetProperty(x=>x.Value,10),ct);
        await db.ScratchRows.Where(x=>x.Id==2)
            .ExecuteUpdateAsync(s=>s.SetProperty(x=>x.Value,20),ct);
        await tx.CommitAsync(ct);
    }, ct);
}
```

The explicit lab writes fixed values, replay-safe only in the isolated single-writer fixture. In production concurrent writers can invalidate that assumption; use a durable receipt with the mutations, or verification with ExecuteInTransactionAsync. The retry delegate owns all operations including commit; do not send mail or publish a message inside it. An increment is not replay-safe simply because it is in a transaction.

### Lab E — ADO.NET, Dapper and shared context ownership

```csharp
static async Task MixedAsync(string cs, CancellationToken ct)
{
    await using var c = new SqlConnection(cs);
    await c.OpenAsync(ct);
    await using var tx = (SqlTransaction)await c.BeginTransactionAsync(ct);
    await using var cmd = new SqlCommand(
        "UPDATE dbo.Scratch SET Value=@v WHERE Id=1", c, tx);
    cmd.Parameters.Add("@v", SqlDbType.Int).Value=30;
    if (await cmd.ExecuteNonQueryAsync(ct)!=1) throw new InvalidOperationException();
    var count = await c.ExecuteAsync(new CommandDefinition(
        "UPDATE dbo.Scratch SET Value=@v WHERE Id=2",new {v=40},
        transaction:tx,cancellationToken:ct));
    if (count!=1) throw new InvalidOperationException();
    await tx.CommitAsync(ct);
}
static async Task CrossContextAsync(string cs, CancellationToken ct)
{
    await using var c = new SqlConnection(cs);
    await c.OpenAsync(ct);
    var options = new DbContextOptionsBuilder<BankDb>().UseSqlServer(c).Options;
    await using var a = new BankDb(options);
    await using var owner = await a.Database.BeginTransactionAsync(ct);
    await using var b = new BankDb(options);
    await b.Database.UseTransactionAsync(owner.GetDbTransaction(),ct);
    await a.ScratchRows.Where(x=>x.Id==1)
        .ExecuteUpdateAsync(s=>s.SetProperty(x=>x.Value,50),ct);
    await b.ScratchRows.Where(x=>x.Id==2)
        .ExecuteUpdateAsync(s=>s.SetProperty(x=>x.Value,60),ct);
    await owner.CommitAsync(ct);
}
```

These examples omit automatic retries deliberately. Disposal rolls back an uncommitted local transaction under normal connection behavior; an exception during commit still requires outcome classification. Both contexts share the identical open DbConnection and DbTransaction; they do not share change trackers. Never run commands concurrently on that connection. Only owner commits. External connection owner disposes it after contexts. To add resiliency, wrap the entire construction in a provider strategy and ensure replay safety.

### Lab F — Savepoints and ambient transactions

```sql
BEGIN TRAN;
UPDATE dbo.Scratch SET Value=100 WHERE Id=1;
SAVE TRAN OptionalStep;
UPDATE dbo.Scratch SET Value=200 WHERE Id=2;
ROLLBACK TRAN OptionalStep;
COMMIT;
SELECT * FROM dbo.Scratch;
-- Id 1 becomes 100; Id 2 retains previous value.
```

```csharp
static async Task AmbientAsync(string cs, CancellationToken ct)
{
    using var scope = new System.Transactions.TransactionScope(
        System.Transactions.TransactionScopeOption.Required,
        new System.Transactions.TransactionOptions {
            IsolationLevel=System.Transactions.IsolationLevel.ReadCommitted,
            Timeout=TimeSpan.FromSeconds(10)},
        System.Transactions.TransactionScopeAsyncFlowOption.Enabled);
    await using (var c = new SqlConnection(cs)) {
        await c.OpenAsync(ct); // automatic enlistment unless disabled
        await c.ExecuteAsync(new CommandDefinition(
            "UPDATE dbo.Scratch SET Value=70 WHERE Id=1", cancellationToken:ct));
    }
    scope.Complete(); // vote; scope disposal completes owning transaction
}
```

No second connection is opened here. Do not set Enlist=false unless deliberately suppressing participation. Test omission of Complete and verify no mutation. For EF savepoint exercise use a nonretrying context with MARS disabled; begin transaction, call CreateSavepointAsync, apply optional Scratch update, RollbackToSavepointAsync, clear ChangeTracker, commit. Abort instead if transaction is uncommittable. Savepoint does not undo a separate RequiresNew transaction.

### Lab G — Multi-session concurrency and failure injection

Use separate SSMS windows, both connected to TxDecisionLab. Run each experiment independently, with no other lab writers. Record actual behavior, wait times and error numbers. Scratch rows are disposable. Do not use WAITFOR inside production transactions.

**G1: blocking and isolation.** Session A:

```sql
USE TxDecisionLab;
BEGIN TRAN;
UPDATE dbo.Scratch SET Value=Value+1 WHERE Id=1;
WAITFOR DELAY '00:00:15';
ROLLBACK;
```

Session B during the delay:

```sql
USE TxDecisionLab;
SET LOCK_TIMEOUT 2000;
BEGIN TRY
 SELECT Value FROM dbo.Scratch WHERE Id=1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ErrorNumber; END CATCH;
SET LOCK_TIMEOUT -1;
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;
BEGIN TRAN;
SELECT Value FROM dbo.Scratch WHERE Id=1;
COMMIT;
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
```

Expected under locking READ COMMITTED: first read can time out (1222); snapshot reads the previously committed value. Check database READ_COMMITTED_SNAPSHOT setting before interpreting. Snapshot transactions may still acquire schema locks. Run again with RCSI on a disposable clone, using `ALTER DATABASE ... SET READ_COMMITTED_SNAPSHOT ON` only after closing other connections; compare statement snapshots and monitor version storage. Do not change isolation configuration on a shared production database casually.

**G2: deadlock.** Start A then B within five seconds. A:

```sql
USE TxDecisionLab;
SET DEADLOCK_PRIORITY LOW;
BEGIN TRY
 BEGIN TRAN;
 UPDATE dbo.Scratch SET Value=Value+1 WHERE Id=1;
 WAITFOR DELAY '00:00:05';
 UPDATE dbo.Scratch SET Value=Value+1 WHERE Id=2;
 COMMIT;
END TRY BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 SELECT ERROR_NUMBER() AS ErrorNumber;
END CATCH;
SET DEADLOCK_PRIORITY NORMAL;
```

B:

```sql
USE TxDecisionLab;
BEGIN TRY
 BEGIN TRAN;
 UPDATE dbo.Scratch SET Value=Value+1 WHERE Id=2;
 WAITFOR DELAY '00:00:05';
 UPDATE dbo.Scratch SET Value=Value+1 WHERE Id=1;
 COMMIT;
END TRY BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 SELECT ERROR_NUMBER() AS ErrorNumber;
END CATCH;
```

Expected if timing overlaps: A is victim 1205; B commits. If no overlap, repeat. Examine system_health Extended Events deadlock graph. Correct both sessions to acquire Id 1 then 2; blocking may remain but the deliberately introduced cycle disappears. Retry only after rollback; do not merely retry the second UPDATE.

```mermaid
flowchart LR
    A[Transaction A] -->|holds| R1[Key 1]
    B[Transaction B] -->|holds| R2[Key 2]
    A -->|waits for| R2
    B -->|waits for| R1
```

**G3: optimistic conflict.** In C# use two independent contexts, load Scratch alternatives only for general tracking; use Account rowversion for this actual conflict experiment on a disposable database clone. Do not bypass the posting procedure for real balances. Read same account through both contexts, set different balances, SaveChanges in A, then SaveChanges in B; expect DbUpdateConcurrencyException. Restore the clone afterward. Safer SQL-only illustration without modifying balances:

```sql
DECLARE @v binary(8);
SELECT @v=Version FROM dbo.Account WHERE TenantId=1 AND AccountId=1;
-- A concurrent legitimate posting changes the rowversion before this statement.
UPDATE dbo.Account SET Balance=Balance
 WHERE TenantId=1 AND AccountId=1 AND Version=@v;
SELECT @@ROWCOUNT AS Matched;
```

Even a no-op UPDATE changes rowversion if matched; use only a clone. To force a conflict insert a WAITFOR between read and update and post a valid transfer in another session. A zero count is conflict or missing row; do not assume success.

**G4: competing debit.** On a fresh fixture with tenant 2 balance 1000/500, run in two sessions simultaneously:

```sql
-- Session A
EXEC dbo.PostTransfer 2,'10000000-0000-0000-0000-000000000001',1,2,800;
-- Session B (separate window)
EXEC dbo.PostTransfer 2,'10000000-0000-0000-0000-000000000002',1,2,800;
```

Expected: one succeeds and one receives 50005; balances 200/1300, exactly one receipt, two postings and one outbox for tenant 2. Same request ID and same payload in both sessions instead should commit once and replay once (use a new fixture for that test). A same-key different payload is a conflict. Test cross-tenant IDs and permission separately; tenant 1 and tenant 2 may use identical numeric account IDs without sharing data.

**G5: lost acknowledgement.** Simulate a client that receives a successful response but discards it; replay same key and compare receipt and postings. This is a logical acknowledgement-loss simulation, not a real network fault. To test actual commit uncertainty use a controlled test proxy or transport fault in a disposable environment; observe durable state on the primary and verify no extra effects. Run repeated faults before commit, during commit acknowledgement and after commit. Never assume every injected disconnect targets the desired point; instrument the fault boundary and record actual state.

### Lab H — Outbox lease, fencing and consumer inbox

Claim one event per operation for clarity; production can claim a bounded batch. Use the database clock for lease expiry. This implementation uses UPDLOCK and READPAST with READCOMMITTEDLOCK to support READ COMMITTED even when RCSI is enabled; READPAST skips row locks, not page locks. Verify the plan and contention. A claim is a short atomic statement; network delivery occurs after commit, not inside a transaction.

```sql
CREATE OR ALTER PROCEDURE dbo.ClaimOutbox @LeaseToken uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT<>0 THROW 50100,'No outer transaction allowed',1;
 IF @LeaseToken IS NULL THROW 50101,'Lease token required',1;
 ;WITH Pending AS (
  SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
  WHERE SentAt IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<SYSUTCDATETIME())
  ORDER BY CreatedAt,EventId
 )
 UPDATE Pending SET LeaseToken=@LeaseToken,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.TenantId,inserted.Payload,inserted.LeaseToken;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkOutboxSent
 @EventId uniqueidentifier,@LeaseToken uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET SentAt=SYSUTCDATETIME(),LeaseToken=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND LeaseToken=@LeaseToken AND SentAt IS NULL
   AND LeaseUntil>=SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS Marked;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ConsumeTransferEvent
 @EventId uniqueidentifier,@TenantId int
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 50102,'No outer transaction allowed',1;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK)
       WHERE Consumer=N'ReportingV1' AND EventId=@EventId)
  BEGIN
   INSERT dbo.Inbox(Consumer,EventId) VALUES(N'ReportingV1',@EventId);
   UPDATE dbo.Projection SET Transfers=Transfers+1 WHERE TenantId=@TenantId;
   IF @@ROWCOUNT<>1 THROW 50103,'Unknown tenant',1;
  END;
  COMMIT;
 END TRY BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
```

Lab uses a trusted producer and globally unique event IDs. A production consumer verifies authenticated origin, schema, event type, tenant and payload; store a payload hash to detect same-ID incompatible messages. The projection is a count of consumed transfers, not an authoritative ledger. A transaction-owned inbox prevents duplicate local effects; it does not prevent duplicates on another external service. Grant the relay only claim/mark permissions and the consumer only its procedure. Add dead-letter and retry metadata, attempt count, bounded exponential delay, lease renewal/fencing, poison-message alerting and replay authorization for production.

```sql
DECLARE @t uniqueidentifier=NEWID();
EXEC dbo.ClaimOutbox @t;
-- In a real relay, publish returned EventId and Payload and await broker acceptance.
-- For this lab, simulate a lost broker acknowledgement: do not mark sent.
SELECT EventId,LeaseToken,LeaseUntil,SentAt FROM dbo.Outbox;
-- After lease expiry, use a fresh token; old token must not mark the new lease.
```

Simulate delivery and redelivery independently using an existing event:

```sql
DECLARE @e uniqueidentifier,@tenant int;
SELECT TOP(1) @e=EventId,@tenant=TenantId FROM dbo.Outbox ORDER BY CreatedAt,EventId;
IF @e IS NULL THROW 50104,'Run a successful transfer first',1;
EXEC dbo.ConsumeTransferEvent @e,@tenant;
EXEC dbo.ConsumeTransferEvent @e,@tenant;
SELECT * FROM dbo.Projection;
SELECT * FROM dbo.Inbox WHERE EventId=@e;
```

Expected: one inbox row, one projection increment relative to starting count (or zero if already processed). A relay can still publish after its lease expires; fencing protects local mark state, not the external broker. Deduplicate at consumer. For ordering-sensitive streams use sequence numbers, partitioned relay and gap handling, not global timestamp sorting alone.

### Lab I — Saga orchestration, choreography and compensation

Model payment workflow states separately from journal states. For external rails, a timeout is Unknown, not Rejected. An orchestrator persists state, transition version, outstanding command ID and deadline in a local transaction with an outbox message. A worker delivers the command; a callback consumer deduplicates the event and conditionally advances the saga. A late duplicate or conflicting event must not repeat an effect. Compensation uses a stable reversal ID linked to the original operation, with independent authorization and accounting entries.

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Reserved: reserve funds
    Reserved --> Submitted: send stable rail reference
    Submitted --> Settled: confirmed success
    Submitted --> Unknown: timeout
    Unknown --> Settled: rail confirms success
    Unknown --> Rejected: rail confirms definitive failure
    Submitted --> Rejected: definitive failure
    Rejected --> Released: compensate reservation
    Unknown --> ManualReview: outcome cannot be established
    Released --> [*]
    Settled --> [*]
```

A reservation reduces available balance without pretending external settlement has occurred; capture/release actions must be atomic and mutually exclusive. Do not release based solely on timeout. The pivot is the irreversible settlement step; afterward prefer forward recovery, an authorized reversal or manual reconciliation.

```mermaid
sequenceDiagram
    participant O as Saga orchestrator
    participant L as Ledger service
    participant R as Rail adapter
    O->>L: Reserve (stable command ID)
    L-->>O: FundsReserved event
    O->>R: Submit (stable rail ID)
    R-->>O: OutcomeUnknown
    O->>R: Query authoritative status
    alt confirmed failure
      R-->>O: Rejected
      O->>L: Release reservation (stable compensation ID)
    else confirmed success
      R-->>O: Settled
      O->>L: Capture reservation
    end
```

Choreography alternative: Payments publishes PaymentRequested; Ledger consumes and emits FundsReserved; Rail consumes and emits RailSettled or definitive RailRejected; Ledger captures or releases and emits completion. This removes a central controller but does not remove workflow state, timeout responsibility, dependency cycles or compensation design. Use a process manager when visibility, auditability or complex branching warrants it.

Implement a pure C# transition function for the modeled subset. It is not a durable orchestrator by itself; the application must atomically persist the next state and emitted command with optimistic concurrency and inbox deduplication.

```csharp
public enum PaymentState { Requested, Reserved, Submitted, Unknown, Settled, Rejected, Released }
public enum PaymentEvent { Reserved, Submitted, Timeout, RailSuccess, RailFailure, Released }
public static class SagaRules
{
    public static PaymentState? Next(PaymentState state, PaymentEvent e) => (state,e) switch {
        (PaymentState.Requested,PaymentEvent.Reserved) => PaymentState.Reserved,
        (PaymentState.Reserved,PaymentEvent.Submitted) => PaymentState.Submitted,
        (PaymentState.Submitted,PaymentEvent.Timeout) => PaymentState.Unknown,
        (PaymentState.Submitted or PaymentState.Unknown,PaymentEvent.RailSuccess) => PaymentState.Settled,
        (PaymentState.Submitted or PaymentState.Unknown,PaymentEvent.RailFailure) => PaymentState.Rejected,
        (PaymentState.Rejected,PaymentEvent.Released) => PaymentState.Released,
        _ => null
    };
}
```

Here Settled represents confirmation by the rail, not completion of a separate capture command. A production saga needs a distinct capture-pending and captured state, plus reserve failure, deadlines, manual review and reversal states. Null means unsupported transition; duplicates should be recognized by event ID before transition. Exercise: store versioned state and command outbox in one transaction, inject a crash after transition commit before publish, restart and verify the pending command is delivered once in effect. Test race between success callback and timeout, conflicting confirmations, replay after restart and compensation failure. Never implement compensation by restoring the old balance snapshot because intervening legitimate transactions would be overwritten.

### Lab J — Reconciliation, architecture tests and cleanup

Run these assertions on a quiescent fixture or a consistent snapshot transaction. Aggregate totals alone can hide offsetting defects; verify exact entries and per-account balance movement. Opening balances are fixture constants. Any direct Account edits from optional conflict experiments must occur only on a clone, not this fixture.

```sql
-- Expected: zero rows from each exception query.
SELECT r.TenantId,r.RequestId
FROM dbo.Receipt r LEFT JOIN dbo.Posting p
 ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.Leg)<>2 OR COALESCE(SUM(p.SignedAmount),0)<>0
 OR SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.SignedAmount=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.SignedAmount=r.Amount THEN 1 ELSE 0 END)<>1;
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId
WHERE o.EventId IS NULL;
SELECT a.TenantId,a.AccountId,a.Balance
FROM dbo.Account a LEFT JOIN dbo.Posting p
 ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.Balance
HAVING a.Balance <> CASE a.AccountId WHEN 1 THEN 1000 ELSE 500 END
                     + COALESCE(SUM(p.SignedAmount),0);
SELECT TenantId,SUM(Balance) AS ControlTotal FROM dbo.Account GROUP BY TenantId;
-- Expected 1500 per tenant.
```

Unit tests: pure saga transition, payload canonicalization, exact decimal precision, retry classification, duplicate detection. Create an xUnit project and add project reference to TxLab; isolate transition class in its own file. Example:

```csharp
using Xunit;
public class SagaTests
{
 [Fact] public void TimeoutDoesNotAuthorizeRelease() =>
   Assert.Null(SagaRules.Next(PaymentState.Unknown, PaymentEvent.Released));
 [Fact] public void LateSuccessCanResolveUnknown() =>
   Assert.Equal(PaymentState.Settled, SagaRules.Next(PaymentState.Unknown, PaymentEvent.RailSuccess));
 [Fact] public void SettledCannotBeReleasedByLateFailure() =>
   Assert.Null(SagaRules.Next(PaymentState.Settled, PaymentEvent.RailFailure));
}
```

Architecture test for a production split: Domain project has no reference to EF Core, SqlClient, ASP.NET Core or infrastructure. Application defines `ITransferStore`, infrastructure implements it, host composes it. The compact lab uses one project for convenience and does not itself enforce the physical dependency graph. After extracting projects, use an assembly test such as the following, where `DomainMarker` is an empty marker class declared in Bank.Domain. Also inspect transitive project/package references in CI; assembly reference checks alone cannot detect reflection or network dependencies.

```csharp
[Fact]
public void DomainDoesNotDependOnInfrastructure()
{
 var forbidden = new[] {"Microsoft.EntityFrameworkCore", "Microsoft.Data.SqlClient", "Microsoft.AspNetCore", "Bank.Infrastructure"};
 Assert.DoesNotContain(typeof(DomainMarker).Assembly.GetReferencedAssemblies(),
   r => forbidden.Any(p => r.Name!.StartsWith(p, StringComparison.Ordinal)));
}
```

Run integration tests against actual SQL Server, not EF InMemory or SQLite for SQL Server-specific behavior. Use per-test database or reset fixture with exclusive access; do not run shared mutable tests concurrently unless that is the explicit test. Test application role denies direct Account UPDATE and cross-tenant reads. Use `WebApplicationFactory` with test authentication for contract tests and separate real JWT verification tests for identity boundary. Cleanup after collecting evidence: stop clients, close connections, then from master drop only the dedicated disposable database (`DROP DATABASE TxDecisionLab;`). Never force disconnect users on an unidentified database.

## 06 — Enterprise scenarios and architectural trade-offs

### Banking payment acceptance, posting and settlement

| Operation | Transaction boundary | Recovery contract |
|---|---|---|
| Payment acceptance | Instruction + receipt + outbox | Replay same idempotency key |
| Internal transfer | Two balances + journal + receipt + outbox | Authoritative local commit |
| Reservation | Hold + available balance + event | Capture or release once |
| External submission | Durable command then external API | Stable rail reference; query status |
| Settlement | Confirmed external reference + journal | Reconcile with rail statement |
| Reversal | New compensating journal referencing original | Authorized, auditable, idempotent |
| Reporting | Consumer inbox + projection | Replay and rebuild |

A banking system should distinguish ledger balance, available balance, holds, settlement status and payment instruction state. Do not reduce them to a single boolean success. Local database constraints protect basic shape; cross-row balance invariants are enforced by authorized posting paths, independently reconciled and monitored. SQL Server ledger tables can add tamper evidence, but are not a replacement for accounting or authorization. Keep currency-specific amounts, explicit FX rates and policy version, rounding and effective dates. External payment idempotency depends on rail contracts, not solely local request IDs. If rail does not support stable idempotency, use authoritative status or manual reconciliation before resend.

### Same database versus service extraction

Keep payment and ledger invariants together if they require atomic updates. A modular monolith can still use separate schemas and explicit APIs; don't introduce a network boundary just to implement a pattern. If independent services are justified, ledger owns posting and Payments owns orchestration. Payment service stores the ledger reference, not an independently authoritative financial balance. Reporting is a derived read model with declared freshness. Avoid direct cross-service table mutations. Separate data residency requirements may force regional boundaries; cross-region transfers then need explicit business clearing and reconciliation rather than a hidden cross-region lock.

### Business recovery and governance

For DR, a restored database may lack a previously accepted external payment. Fence the old writer, recover the authoritative data, compare durable receipts and rail references against external statements, and only then decide resend, compensate or manual review. Local idempotency records are subject to the same RPO as the database; a disaster can erase a deduplication record. Independently durable reference identities and external reconciliation remain essential. Never blindly replay the outbox after point-in-time restore without evaluating published events. Record actor, policy version, request hash, ledger identity and trace ID in approved audit stores; redact sensitive payloads. Require separation of duties for compensation and reconciliation exceptions.

## 07 — Performance, security and operations

### Capacity model and benchmarking

Use Little's Law for stable average conditions: occupied DB connections ≈ transactions/sec × mean connection occupancy seconds. At 500 transfers/s and 40 ms occupancy, average concurrency ≈ 20 connections, not a safe maximum pool size. Four balanced replicas average five each. Tail latency, failover bursts, retries and other operations require headroom. Transaction log throughput ≈ TPS × measured log bytes per transaction: at hypothetical 4 KiB per transfer, 500 TPS produces about 1.95 MiB/s before other workloads. Measure actual log bytes, index effects and flush latency. Holding transactions for network calls dramatically increases concurrency and locks: 500 TPS × 0.5 s = 250 occupied operations instead of 20. Hot-account throughput is bounded by its serialization time; if held for 8 ms, idealized upper bound 125 operations/s on that key, ignoring overhead and queueing. More app replicas do not remove a single-key bottleneck.

Retry amplification: with independent retry probability p and at most n attempts, expected attempts = 1+p+...+p^(n-1). At p=0.1 and n=3, 1.11 attempts per logical request. Correlated outages make this optimistic. Bound total retry time and concurrency; use jitter and load shedding. Backlog: arrival 600 events/s, relay 500/s, growth 100/s or 360,000/hour. If arrival drops to 400/s, drain at 100/s. Measure oldest unsent age and size separately. Size inbox/outbox retention by recovery and replay windows, archive using approved policy, and do not delete deduplication state prematurely.

Benchmark A: vary concurrent clients 1, 8, 32, 64; compare uniform account distribution vs hot accounts. Generate a larger deterministic fixture in a separate database with per-account opening balances captured in a baseline table; adjust reconciliation accordingly. Benchmark B: compare one local transaction vs two saves without outer transaction on Scratch only; demonstrate correctness difference before speed. Benchmark C: compare retry disabled vs bounded retry under injected contention; measure logical successes rather than attempts. Benchmark D: compare broker call inside transaction (simulated delay on Scratch only) vs outbox; measure lock duration and throughput. Benchmark E: vary isolation modes with the same semantics and workload; do not compare unsafe dirty reads as a correctness-equivalent optimization. Benchmark F: measure relay claim plans, queue index overhead and backlog drain.

Harness outline: prewarm connection pool and query plan, use independent SqlConnection/DbContext per task, unique request IDs per logical operation and same ID on retries, fixed seed, explicit request deadlines, ramp load and run at steady state. Collect monotonic Stopwatch durations per logical request, separate attempt telemetry and error taxonomy. For open-loop tests schedule arrivals independently to expose saturation; closed-loop tests may hide queueing. Verify all journal/receipt/outbox invariants at end. Record runtime, SQL build, edition, isolation, CPU, memory, storage, network, fixture distribution, pool size, max parallelism, actual plan and Query Store interval. Repeat and report variability. No fake measured values.

| Experiment | TPS | p50/p95/p99 | retries / conflicts | log rate | integrity |
|---|---|---|---|---|---|
| Uniform accounts | TBD | TBD | TBD | TBD | TBD |
| Hot account | TBD | TBD | TBD | TBD | TBD |
| Deadlock injection | TBD | TBD | TBD | TBD | TBD |
| Outbox backlog | TBD | TBD | TBD | TBD | TBD |

### Diagnostics

```sql
SELECT r.session_id,r.blocking_session_id,r.status,r.wait_type,r.wait_time,
       r.open_transaction_count,r.total_elapsed_time
FROM sys.dm_exec_requests r WHERE r.database_id=DB_ID(N'TxDecisionLab');
SELECT s.session_id,s.open_transaction_count,s.status
FROM sys.dm_exec_sessions s WHERE s.open_transaction_count>0;
SELECT at.transaction_id,at.transaction_begin_time,at.transaction_state,
       st.session_id,dt.database_transaction_log_bytes_used
FROM sys.dm_tran_active_transactions at
JOIN sys.dm_tran_session_transactions st ON st.transaction_id=at.transaction_id
JOIN sys.dm_tran_database_transactions dt ON dt.transaction_id=at.transaction_id
WHERE dt.database_id=DB_ID(N'TxDecisionLab');
SELECT log_reuse_wait_desc FROM sys.databases WHERE name=N'TxDecisionLab';
SELECT COUNT_BIG(*) AS Pending,MIN(CreatedAt) AS OldestPending
FROM dbo.Outbox WHERE SentAt IS NULL;
```

DMVs require appropriate privileges (SQL Server 2022 many server-level performance DMVs require VIEW SERVER PERFORMANCE STATE). Use a monitored least-privilege operator identity. Include sleeping sessions with open transactions, not just active requests. Inspect `system_health` deadlock XML, Query Store plans and wait statistics, log flush latency, tempdb/version store, pool waits and application traces. Avoid indiscriminate logging of payment details. Correlate stable business request ID (protected/redacted as required), trace ID, attempt number, transaction duration, SQL error number, outcome known/unknown, replay flag, saga state age, outbox age and reconciliation result. Distinguish end-to-end latency from commit duration and external workflow age. Alert on invariant violations immediately; define SLOs separately for instruction acceptance and settlement completion.

### Operational runbooks

| Incident | Immediate response | Recovery evidence |
|---|---|---|
| Deadlock spike | Capture graphs, identify access order and plan regressions, reduce retries/load if needed | Whole-unit retry succeeds; no duplicate postings |
| Sleeping open transaction | Identify owner, assess rollback impact, terminate only with approval | Blocking clears, rollback completes, reconcile |
| Ambiguous commit | Preserve request ID, query authoritative receipt, replay same payload only if contract supports | Exactly one receipt and expected postings |
| Outbox age breach | Inspect relay health, lease expiry, broker acceptance and poison events | Backlog drains, deduplication and order verified |
| Inbox failure | Check consumer transaction rollback and schema compatibility | Replay event, exactly one local effect |
| Saga stuck Unknown | Query rail using stable reference, do not release hold automatically | Authoritative confirmation or manual review |
| Compensation failure | Suspend competing transitions, retry authorized compensation with same ID | Reversal journal and original reference reconcile |
| Failover / restore | Fence writers, verify recovered receipts vs external statements | Approved RPO/RTO and financial reconciliation |

Security: authenticate at API, enforce resource-level authorization before transaction and replay, derive tenant from trusted identity, restrict direct DML and grant procedure EXECUTE where appropriate, parameterize every value, isolate administrative compensation, encrypt transport and backups, avoid secrets in connection strings committed to source, use managed identity where supported, audit privilege changes and sensitive actions. A tenant predicate is not itself authentication; use defense in depth, including RLS where appropriate and carefully tested connection session state. Do not use client-controlled fault switches in production.

## 08 — Best practices and anti-patterns

| Anti-pattern | Corrective action |
|---|---|
| One transaction per HTTP request by middleware | Scope to business persistence unit |
| DbContext equals transaction | Explicitly identify transaction owner |
| Multiple SaveChanges assumed atomic | Enclose in one transaction when required |
| Dapper command omits transaction | Pass same connection and transaction |
| Participant commits caller transaction | Owner-only commit |
| Nested SQL COMMIT treated as independent | Understand @@TRANCOUNT |
| Ambient scope silently propagates | Document Required/RequiresNew/Suppress |
| Async scope without flow option | Enable async flow |
| Default Serializable accepted blindly | Select isolation explicitly |
| Second enlisted connection assumed local | Test promotion and platform |
| Savepoint used in doomed transaction | Full rollback |
| MARS assumed compatible with savepoints | Disable MARS for such workflows |
| Tracker unchanged after partial rollback | Reload or clear state |
| Read-then-write stale balance | Conditional DML or protected read |
| NOLOCK for available funds | Use correct isolation |
| Snapshot assumed serializable | Protect cross-row invariants |
| rowversion treated as timestamp | Treat as opaque token |
| Retry only failed SQL statement | Retry complete unit |
| Retry every exception | Classify and bound retries |
| New idempotency key per retry | Reuse original identity and payload |
| Timeout assumed rollback | Treat uncertain outcome explicitly |
| Receipt lookup on lagging secondary | Verify authoritative state |
| Non-idempotent increment in retry delegate | Durable receipt or verified commit |
| Publish before commit | Transactional outbox |
| Network call inside DB transaction | Independent reliable delivery |
| Outbox claimed as exactly once | Inbox and stable identities |
| Acknowledge consumer before DB commit | Acknowledge after commit |
| Saga compensation overwrites old snapshot | New compensating transaction |
| Timeout automatically releases reservation | Confirm external outcome |
| DTC assumed portable | Validate Windows/provider/MSDTC requirements |
| Logs contain full sensitive payload | Redact and protect audit evidence |
| Benchmark only happy path | Include faults and financial reconciliation |

## 09 — Testing and validation

No knowledge assessment; these are engineering verification exercises. Use deterministic seeds, isolated infrastructure and recorded expected vs actual results. Mark all tests Not Run until executed. For concurrency tests synchronize participants using barriers or controlled SQL waits, and confirm actual overlap. Unit test with fake ports only for orchestration; real SQL Server for locking, transaction semantics and provider error codes.

| ID | Scenario | Expected evidence |
|---|---|---|
| T01 | Valid transfer | 1 receipt, 2 correct postings, 1 outbox |
| T02 | Zero or negative amount | Reject, no mutations |
| T03 | Fraction beyond cents | Reject before conversion |
| T04 | Same source and destination | Reject |
| T05 | Missing account | No committed effect |
| T06 | Insufficient funds | No negative balance or receipt |
| T07 | Same key same payload | Replay, no duplicate |
| T08 | Same key different payload | Conflict, original unchanged |
| T09 | Parallel duplicate | Single financial effect |
| T10 | Competing debits | At most affordable operations commit |
| T11 | Opposite transfers | Correct balances; bounded retries |
| T12 | Fault after debit | All effects rolled back |
| T13 | Lost HTTP response | Replay existing identity |
| T14 | Commit transport fault | Known/unknown classified; reconcile |
| T15 | Cancellation after submission | Not assumed rollback |
| T16 | Deadlock 1205 | Whole unit retried, bounded |
| T17 | Lock timeout 1222 | Owner cleanup and correct classification |
| T18 | Snapshot write conflict | Whole operation reevaluated |
| T19 | EF rowversion conflict | No silent lost update |
| T20 | Savepoint rollback | Earlier changes retained only |
| T21 | Uncommittable transaction | Full rollback |
| T22 | Two saves without transaction | Demonstrate partial commit on Scratch |
| T23 | Shared connection cross-context | Both commit or neither |
| T24 | Ambient scope missing Complete | No changes |
| T25 | Outbox lease expires | New token fences old mark |
| T26 | Broker accepted but mark failed | Duplicate delivery safe |
| T27 | Consumer crash before commit | Inbox and projection rolled back |
| T28 | Consumer crash after commit | Redelivery no duplicate effect |
| T29 | Saga late success after timeout | Resolve unknown; no premature release |
| T30 | Compensation fails | Recoverable state and alert |
| T31 | Unauthorized tenant/actor | Denied, no data leak |
| T32 | Failover with unknown external result | Reconcile before replay |
| T33 | Architecture dependency violation | CI fails |
| T34 | Sustained overload | Bounded queues/retries, no integrity failure |

CI stages: compile pinned packages, run static analyzers, unit and dependency tests, deploy schema to disposable SQL Server, integration and migration compatibility tests, multi-session tests, controlled fault injection, load tests and reconciliation. Production rollout includes canary, backward-compatible schema changes, metrics and rollback/roll-forward plan. Record SQL execution plans for transfer locks and outbox claim, Query Store evidence, actual latency and resource consumption. Assert both absence of duplicate effects and presence of expected effects; a system that rejects everything is not correct. Keep test evidence with release version and ADR.

## 10 — Production readiness checklist

- [ ] Business invariants and currency precision documented.
- [ ] Account authorization and tenant identity validated at every entry point.
- [ ] Transaction ownership explicit in all application and SQL contracts.
- [ ] Single local transaction contains receipt, journal, balances and outbox.
- [ ] Database constraints and restricted mutation permissions verified.
- [ ] Isolation choice tested with concurrent workload.
- [ ] Ordered access and suitable indexes reviewed.
- [ ] No network I/O or user interaction inside local transaction.
- [ ] DbContext not used concurrently or retained beyond unit of work.
- [ ] Dapper/ADO.NET commands enlist correctly.
- [ ] Cross-context connection and transaction ownership tested.
- [ ] Ambient propagation and platform promotion risks documented.
- [ ] Savepoint/MARS/doom behavior tested where applicable.
- [ ] Execution strategy covers complete unit and commit.
- [ ] Stable request identity and payload mismatch detection enforced.
- [ ] Replay authorization and retention policy tested.
- [ ] Bounded retry budget with jitter and cancellation.
- [ ] Unknown outcomes surfaced separately from definitive rejection.
- [ ] Authoritative receipt lookup and external status contract available.
- [ ] Outbox lease expiry, fencing and recovery verified.
- [ ] Consumer inbox and local effect atomic.
- [ ] Message schema compatibility, ordering and poison handling defined.
- [ ] Saga pivot, timeout, late message and compensation rules documented.
- [ ] Compensation is authorized, traceable and idempotent.
- [ ] Financial reconciliation checks exact entries, not just totals.
- [ ] DR fencing and external reconciliation rehearsed.
- [ ] Connection pool, log, lock and queue capacity measured.
- [ ] Application traces, SQL diagnostics and redaction reviewed.
- [ ] Multi-session tests and fault injection executed on real provider.
- [ ] CI schema migration and application compatibility gates pass.
- [ ] On-call runbooks and escalation ownership approved.
- [ ] No lab-only fault switches or development credentials deployed.

## 11 — Architecture Decision Record (ADR)

### ADR-BE-008 — Transaction ownership and reliable financial effects

**Status:** Proposed. **Context:** Banking platform uses modular monolith with explicit bounded contexts, EF Core and SQL Server; external settlement and reporting can be asynchronous. Must preserve financial invariants and distinguish uncertain outcomes. Existing guides 01–07 establish dependency direction, domain ownership, SOLID, pure business decisions, DI, HTTP idempotency and hybrid data access.

**Decision:** Prefer short local ACID transactions owned by one component. Use transaction-owning SQL procedures for critical monetary posting and explicit EF transactions for appropriate application units. No ambient transaction by default; exceptions documented and tested. Use stable request receipts, bounded whole-unit retries and authoritative verification. Persist outbox atomically, deduplicate consumer effects with inbox. Use durable orchestration for complex payment workflows with explicit Unknown state and authorized compensation. DTC only by approved exception where all participants support it and atomic decision is required. Use SQL Server 2022 compatibility 160 and .NET 10/EF Core 10 baseline. Default isolation for lab is READ COMMITTED; select actual production isolation by invariant and measured workload, not a blanket setting.

**Alternatives considered:** transaction middleware (too broad), independent saves (partial effects), 2PC across all services (availability and deployment coupling), choreography for all workflows (limited visibility for complex exceptions), publish directly after commit (lost publication gap), blind retries (duplicate effects). **Consequences:** more explicit receipts, state machines, relay operations and reconciliation; fewer unbounded transactions; no promise of global exactly-once. Additional storage and operational ownership required. **Acceptance evidence:** tests T01–T34, real provider integration, measured capacity, approved reconciliation and DR rehearsals. **Revisit triggers:** new external rail, separate ledger deployment, regional sovereignty, sustained lock contention, changed RPO/RTO or provider platform.

### Reusable ADR template

```markdown
# ADR-ID — Title
Status: Proposed / Accepted / Superseded
Context and business invariants:
Transaction owner and participating resources:
Consistency and isolation requirements:
Options and trade-offs:
Decision and rationale:
Retry, idempotency and ambiguous outcome contract:
Integration, compensation and reconciliation:
Security, residency and recovery:
Verification evidence and SLOs:
Consequences, owner and revisit triggers:
```

## 12 — Official references and further reading

Microsoft documentation consulted for core transaction semantics (official links; version-specific behavior must be checked against installed provider and SQL edition):

1. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions) — local, cross-context, ambient and savepoint semantics.
2. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) — execution strategies, commit uncertainty and verification.
3. [SQL Server locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16) — isolation and locks; newer-version optimized locking is not assumed here.
4. [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?view=sql-server-ver16) — deadlock graphs and victim handling.
5. [SET XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql?view=sql-server-ver16) — runtime error behavior.
6. [IDbContextTransaction](https://learn.microsoft.com/en-us/dotnet/api/microsoft.entityframeworkcore.storage.idbcontexttransaction?view=efcore-10.0) — transaction and savepoint API.
7. [Saga design pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga) — local transactions, choreography and orchestration.
8. [Compensating transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction) — semantic compensation.
9. [Cloud-native data patterns](https://learn.microsoft.com/en-us/dotnet/architecture/cloud-native/distributed-data) — distributed consistency.
10. [Work with data in ASP.NET Core apps](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/work-with-data-in-asp-net-core-apps) — data access architecture.
11. [Resilient EF Core SQL connections](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/implement-resilient-applications/implement-resilient-entity-framework-core-sql-connections) — execution strategies.

Additional official starting references (not individually live-verified in this authoring session):

12. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
13. [EF Core ExecuteUpdate and ExecuteDelete](https://learn.microsoft.com/en-us/ef/core/saving/execute-insert-update-delete)
14. [DbContext configuration and lifetime](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
15. [ADO.NET local transactions](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/local-transactions)
16. [Implementing an implicit transaction using TransactionScope](https://learn.microsoft.com/en-us/dotnet/framework/data/transactions/implementing-an-implicit-transaction-using-transaction-scope)
17. [Transaction management escalation](https://learn.microsoft.com/en-us/dotnet/framework/data/transactions/transaction-management-escalation)
18. [XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql?view=sql-server-ver16)
19. [SAVE TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/save-transaction-transact-sql?view=sql-server-ver16)
20. [sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql?view=sql-server-ver16)
21. [Table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table?view=sql-server-ver16)
22. [SET TRANSACTION ISOLATION LEVEL](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-transaction-isolation-level-transact-sql?view=sql-server-ver16)
23. [Query Store monitoring](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?view=sql-server-ver16)
24. [Transactional outbox with Azure Cosmos DB](https://learn.microsoft.com/en-us/azure/architecture/best-practices/transactional-outbox-cosmos) — conceptual alternative, not the SQL implementation in this guide.
25. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
26. [ASP.NET Core JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
27. [SQL Server connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling)
28. [Dapper official repository](https://github.com/DapperLib/Dapper) — non-Microsoft library reference.

Handbook connections: [Guide 01 Architecture](architecture-design-patterns-decision-guide.md), [Guide 02 DDD](../../software-design/decision-guides/domain-driven-design-decision-guide.md), [Guide 03 SOLID](../../software-design/decision-guides/solid-software-design-principles-decision-guide.md), [Guide 04 OO/FP](../../software-design/decision-guides/object-oriented-functional-design-decision-guide.md), [Guide 05 DI](../../software-design/decision-guides/dependency-injection-ioc-decision-guide.md), [Guide 06 API](api-design-architecture-decision-guide.md), [Guide 07 Data Access](application-data-access-patterns-decision-guide.md). See SQL Server Handbook guides on concurrency, error handling, integration, observability, DevOps and HA/DR for complementary engine-level details.

**Next:** Guide 09 — CQRS & Command Processing. Apply these transaction and retry boundaries to command handlers, pipelines, query models and independently evolving read projections.
