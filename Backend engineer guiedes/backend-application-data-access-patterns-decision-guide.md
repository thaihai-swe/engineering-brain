# Backend Engineering Handbook — Guide 07
# Application Data Access Patterns Decision Guide

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160) | **Audience:** backend developers, architects, DBAs and SREs.

This guide builds on Guides 01–06 and the SQL Server Engineering Handbook. Its central rule is to choose data access per workload, while maintaining one authoritative owner of each business invariant. Examples use synthetic SGD banking data. They are not a complete banking ledger. Code is prepared for a disposable SQL Server instance; no live runtime results are claimed.

## 01 — Core principles and mental models

Data access translates application intent into database operations. It is not merely object mapping: it includes authorization, transaction ownership, consistency, query shape, network round trips, resource lifetime and failure semantics. A faster mapper cannot compensate for a scan of millions of unnecessary rows, an unbounded result set or an incorrect debit.

| Approach | What it does | What it does not do |
|---|---|---|
| ADO.NET / Microsoft.Data.SqlClient | Explicit connection, command, parameter, reader, transaction | Automatic object graph mapping or change tracking |
| Dapper | Maps SQL result rows to objects; parameter binding | Automatic SQL generation, aggregate tracking or unit of work |
| EF Core | LINQ translation, mapping, tracking, relationship fixup, migrations, writes | Guarantee optimal SQL or enforce all financial invariants |
| Stored procedure | Database-owned operation with explicit contract | Automatically guarantee isolation, idempotency or security |

Use SQL as a first-class language even with an ORM. SQL Server ultimately executes relational operators, not C# methods. Review generated SQL, data distribution, parameter types and execution plans. Preserve database constraints independently of application validation.

### Patterns and their boundaries

| Pattern | Intent | Banking example | Important caveat |
|---|---|---|---|
| Repository | Collection-like access to aggregate roots | Load and persist payment aggregate | Not necessarily one repository per table |
| Generic Repository | Uniform generic operations | Simple reference-data CRUD | Can hide provider capabilities and expose unsafe unrestricted queries |
| Unit of Work | Coordinate changes and commit | Post journal, receipt and outbox together | DbContext does not imply a transaction spanning multiple SaveChanges calls |
| Active Record | Entity owns persistence operations | Small administrative prototype | Couples business object to storage; awkward for complex aggregates |
| Data Mapper | External mapping between objects and storage | EF Core mapping of accounts | Mapping rules must preserve invariants |
| Identity Map | Reuse one instance per entity key in a unit of work | Same account loaded twice | Not a cross-request cache |
| Query Object | Encapsulate a read operation | Recent payments query | Keep projection, bounds and ownership explicit |
| Specification | Named composable business predicate | Eligible payment state | In-memory predicate and SQL expression may differ semantically |

A domain repository should expose domain-relevant operations rather than a universal CRUD interface. Use direct DbContext in a vertical slice where the application deliberately accepts EF coupling; use ports where provider independence or an aggregate contract matters. Do not return IQueryable across a remote API or beyond the lifetime of its context.

```mermaid
flowchart TD
    API[ASP.NET Core endpoint] --> UC[Application use case]
    UC --> R[Aggregate repository port]
    UC --> Q[Query object port]
    R --> EF[EF Core adapter]
    Q --> DP[Dapper or SqlClient adapter]
    EF --> DB[(SQL Server)]
    DP --> DB
    UC --> P[Posting procedure port]
    P --> DB
```

## 02 — Architecture and internal mechanisms

### 02.1 Query execution pipeline

```mermaid
flowchart LR
    L[LINQ expression tree] --> C[EF query shape cache]
    C --> T[Provider translation]
    T --> S[Parameterized SQL]
    S --> O[SQL Server optimizer]
    O --> E[Physical operators]
    E --> M[Materializer]
    M --> I[Optional identity map and tracking]
```

`IQueryable<T>` combines an expression tree and provider; operators typically build a new tree. `IEnumerable<T>` represents enumeration, generally using delegates in the application. `AsEnumerable()` changes subsequent operator selection, not necessarily immediate execution. `ToListAsync()` executes and buffers. Enumeration twice may execute twice; an unmaterialized query depends on the live context. Translation failures outside the top-level projection generally throw in modern EF Core; do not assume arbitrary C# methods translate. Top-level client projection can still transfer unnecessary columns. SQL null semantics, collation, numeric precision and time handling can differ from .NET. Use `ToQueryString()` for inspection, not as an exact record of all executed commands (terminal operators may change SQL).

Parameterize changing values rather than building expression trees with embedded constants. EF's query cache matches expression shapes; SQL Server's plan cache is separate. Compiled queries bypass EF's cache lookup for a fixed model and suitable scalar parameters. Compiled models optimize initial model construction, not query execution; assess model feature limitations in the selected EF version and regenerate after changes. In particular do not assume compatibility with global filters or proxies. Use `dotnet ef dbcontext optimize` only on a supported model and configure `UseModel` explicitly where required.

### 02.2 DbContext and state manager

A context is a short-lived unit of work, not thread-safe. Await each database operation before reusing it. EF state manager maintains tracked entries, key identity, relationship fixup and original values as needed. Snapshot tracking normally compares current and original values during DetectChanges; notification strategies have different requirements. Internal state manager APIs are not application extension contracts. Use public ChangeTracker APIs.

```mermaid
stateDiagram-v2
    [*] --> Detached
    Detached --> Unchanged: query or Attach
    Detached --> Added: Add
    Unchanged --> Modified: detected property change
    Unchanged --> Deleted: Remove
    Modified --> Unchanged: successful SaveChanges
    Added --> Unchanged: successful SaveChanges
    Deleted --> Detached: successful SaveChanges
    Unchanged --> Detached: Clear or detach
```

The diagram assumes default AcceptAllChanges behavior; `SaveChanges(false)` leaves acceptance explicit. `Update` on a detached graph may mark many properties modified and insert nodes with unset generated keys; never blindly attach untrusted DTO graphs. `FindAsync` first checks tracked identity, then the database. Tracked queries can return an existing instance with local values; they are not a fresh-read guarantee. No-tracking queries omit context tracking. `AsNoTrackingWithIdentityResolution` uses a temporary identity map during enumeration. Projection of scalars/DTOs without entity instances avoids entity tracking; a projection containing entities can still track them.

### 02.3 Relationship loading and fan-out

Eager loading uses Include or projection. Explicit loading calls Entry(...).Collection(...).LoadAsync(). Lazy loading via proxies or ILazyLoader can issue hidden SQL when navigation properties are accessed; proxy navigation properties generally must be overridable. Avoid lazy loading in serialization and latency-sensitive code. For filtered Include on tracked contexts, fixup may include previously tracked entities; prefer a fresh context or no-tracking projection for predictable filtering.

Two sibling collections of 20 payments and 10 alerts produce 200 joined rows per account, not 30. A nested chain is not the same sibling cross product, though duplication still occurs. Split queries reduce cross multiplication but issue multiple SQL statements, may buffer results, and may observe inconsistent data under ordinary read committed. RCSI gives statement snapshots, not transaction-wide snapshots; use SNAPSHOT (enabled at DB) or appropriate SERIALIZABLE transaction if consistency requires it. Always order pagination uniquely even with EF Core 10.

```mermaid
flowchart TD
    A[100 accounts] --> B[Single query: 20 payments x 10 alerts]
    A --> C[Split: accounts + payments + alerts]
    B --> D[20000 result rows]
    C --> E[3100 result rows]
```

### 02.4 Pooling and connection ownership

SqlClient connection pooling reuses physical sessions after logical close/dispose. Pools are partitioned by connection configuration and other identity/transaction factors. Use consistent connection strings, short connection occupancy, cancellation and explicit disposal. Do not keep one singleton SqlConnection. Context pooling reuses EF context instances and is independent of physical connection pooling. Context configuration and custom tenant state require special care; OnConfiguring does not run for every lease. A pooled context must not capture a request-specific tenant through constructor DI. The baseline here deliberately uses nonpooled scoped contexts for tenant data. If introducing pooling, use a scoped factory to set and reset tenant state for every lease, and verify raw connection/session state cleanup.

```mermaid
flowchart TD
    R[Request scope] --> C[DbContext lease]
    C --> L[Logical SqlConnection]
    L --> P[SqlClient pool]
    P --> S[Physical SQL session]
    C -. optional .-> CP[DbContext pool]
```

### 02.5 Writes and concurrency

`SaveChanges` detects changes, generates commands and generally wraps a call in an implicit transaction if needed. Batching reduces round trips but is not the same as a single set-based update. `ExecuteUpdate` / `ExecuteDelete` execute immediately, bypass tracking, do not update tracked objects and do not automatically use concurrency tokens. Multiple calls need an explicit transaction if one atomic outcome is required. Never overwrite updated values with stale tracked instances. Use affected row count and explicit token predicates for optimistic concurrency. SQL Server `rowversion` is a binary change token, not a timestamp. EF raises `DbUpdateConcurrencyException` on conflicting tracked updates/deletes. Retry only after reloading and reevaluating the business operation.

Pessimistic concurrency uses locks inside a short transaction, e.g. UPDLOCK, HOLDLOCK with an appropriate index. Lock escalation, deadlocks and access order still matter. Conditional debit (`WHERE Balance >= @Amount`) is often simpler than reading then writing. Database constraints defend all write paths. SQL Server transactions cannot atomically commit an arbitrary broker publish; persist outbox intent alongside the business effect.

## 03 — Capability comparison matrices

| Dimension | SqlClient | Dapper | EF Core |
|---|---|---|---|
| SQL control | Direct | Direct | LINQ plus raw SQL |
| Mapping | Manual | Lightweight | Full model |
| Tracking | Manual | None | Optional |
| Aggregate graph updates | Manual | Manual | Supported with care |
| Query translation | None | None | Provider-dependent |
| Bulk ingestion | SqlBulkCopy | Use SqlClient | Use provider or specialized ingestion |
| Migration workflow | Separate | Separate | EF migrations or external |
| Typical sweet spot | Streaming, bulk, provider-specific APIs | Stable read projections, procedures | Business CRUD, aggregates, composable queries |
| Risk | Boilerplate and incorrect resource handling | Unbounded SQL, mapping mistakes | Hidden round trips, overfetch, tracking overhead |

| Loading strategy | Commands | Result shape | Main trade-off |
|---|---|---|---|
| Per-parent queries | 1+N | Small individually | Network amplification |
| Single Include | Usually 1 | Joined rows | Fan-out and duplicated columns |
| Split Include | Root + collection queries | Separate result sets | More round trips, consistency |
| Projection | Often 1 | Only needed fields | Translation and tailored contract |
| Explicit loading | On demand | Selected navigation | Requires deliberate orchestration |

| Mutation technique | Best use | Guardrail |
|---|---|---|
| Tracked SaveChanges | Aggregate changes | Original token, bounded context |
| ExecuteUpdate/Delete | Set-based maintenance | Tenant predicate, count, explicit transaction |
| Procedure | Critical multi-row invariant | Stable parameter contract, ownership and idempotency |
| SqlBulkCopy | High-volume staging | Explicit mappings, constraints, validation before merge |
| TVP | Bounded batch parameter | SQL type contract; assess cardinality estimates |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A{Operation type?} -->|Read| B{Need entity behavior?}
    B -->|No| C[Projected EF or Dapper]
    B -->|Yes| D[Tracked aggregate query]
    A -->|Write| E{Invariant spans records?}
    E -->|Yes| F[Explicit transaction or stored procedure]
    E -->|No| G{Large set?}
    G -->|Yes| H[ExecuteUpdate or bulk staging]
    G -->|No| I[Tracked SaveChanges]
    C --> J[Measure SQL plan and round trips]
    D --> J
    F --> K[Verify concurrency and retry semantics]
    H --> K
    I --> K
```

Selection sequence: establish business correctness and authorized tenant; define result shape and volume; choose transaction boundary; choose simplest suitable mapper; check generated SQL and plan; benchmark representative load; document trade-offs. Reject any solution that violates an invariant regardless of speed.

Example weighted scoring (illustrative only): for a read-heavy reporting projection, SQL control 35%, mapping simplicity 25%, maintainability 25%, profiling visibility 15%. Score Dapper (5,4,4,5) = 4.50; EF (3,5,4,4) = 3.90; SqlClient (5,2,3,5) = 3.75. Change weights for aggregate persistence and the outcome may reverse. These are judgments, not measured results.

## 05 — Practical implementation laboratories

### Lab A — Setup and deterministic database

Use a dedicated local SQL Server 2022 instance. Do not run on a production database. Install .NET 10 SDK and pin approved patched package versions using Central Package Management or a lock file. Commands below use 10.0.0 as a reproducible API baseline, not a recommendation to deploy unpatched packages. Dapper and SqlClient package versions should be selected and locked for the environment.

```bash
dotnet new web -n DataAccessLab -f net10.0
cd DataAccessLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
dotnet add package Dapper
dotnet restore --use-lock-file
```

Supply `ConnectionStrings__Bank` through environment or user secrets, not source code. Use a trusted server certificate; local certificate setup is a prerequisite. Execute the following with SSMS or sqlcmd in a new database. The script assumes no existing tables.

```sql
CREATE DATABASE DataAccessDecisionLab;
GO
ALTER DATABASE DataAccessDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE DataAccessDecisionLab SET ALLOW_SNAPSHOT_ISOLATION ON;
ALTER DATABASE DataAccessDecisionLab SET QUERY_STORE = ON;
GO
USE DataAccessDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 Balance decimal(19,2) NOT NULL CHECK (Balance >= 0),
 Memo nvarchar(100) NOT NULL DEFAULT N'',
 Version rowversion NOT NULL,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Payment(
 PaymentId bigint IDENTITY PRIMARY KEY,
 TenantId int NOT NULL, AccountId int NOT NULL,
 Amount decimal(19,2) NOT NULL CHECK (Amount > 0),
 CreatedAt datetime2(3) NOT NULL,
 Status varchar(12) NOT NULL CHECK(Status IN ('Pending','Posted','Expired')),
 CONSTRAINT FK_Payment_Account FOREIGN KEY(TenantId,AccountId)
 REFERENCES dbo.Account(TenantId,AccountId));
CREATE INDEX IX_Payment_Tenant_Account ON dbo.Payment(TenantId,AccountId);
CREATE TABLE dbo.Alert(
 AlertId bigint IDENTITY PRIMARY KEY, TenantId int NOT NULL,
 AccountId int NOT NULL, Message nvarchar(100) NOT NULL,
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL, Amount decimal(19,2) NOT NULL,
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,RequestId),
 CHECK(Amount > 0 AND SourceId <> DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL, AccountId int NOT NULL,
 SignedAmount decimal(19,2) NOT NULL CHECK(SignedAmount <> 0),
 PRIMARY KEY(TenantId,RequestId,AccountId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier PRIMARY KEY, TenantId int NOT NULL,
 RequestId uniqueidentifier NOT NULL, Payload nvarchar(max) NOT NULL CHECK(ISJSON(Payload)=1),
 CreatedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 UNIQUE(TenantId,RequestId), FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
INSERT dbo.Account(TenantId,AccountId,Balance)
SELECT t.value,n.value,1000.00 FROM GENERATE_SERIES(1,2) t CROSS JOIN GENERATE_SERIES(1,100) n;
INSERT dbo.Payment(TenantId,AccountId,Amount,CreatedAt,Status)
SELECT a.TenantId,a.AccountId,CONVERT(decimal(19,2),n.value),DATEADD(second,n.value,CONVERT(datetime2(3),'2026-01-01')), 'Pending'
FROM dbo.Account a CROSS JOIN GENERATE_SERIES(1,20) n;
INSERT dbo.Alert(TenantId,AccountId,Message)
SELECT a.TenantId,a.AccountId,CONCAT(N'Alert ',n.value)
FROM dbo.Account a CROSS JOIN GENERATE_SERIES(1,10) n;
```

Expected seed: 200 accounts, 4,000 payment instructions, 2,000 alerts, SGD 200,000 in balances. Payment instructions are synthetic pending records, not posted accounting entries. Initial opening balances are fixtures; a full ledger would have explicit opening postings.

### Lab B — Equivalent projected reads with three providers

Add `Models.cs`. The following DTO and mappings keep result shapes equivalent. All examples assume the tenant has been authorized before entering the adapter.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed record PaymentRow(long PaymentId, decimal Amount, DateTime CreatedAt, string Status);
public sealed class Account
{
    public int TenantId { get; set; }
    public int AccountId { get; set; }
    public decimal Balance { get; set; }
    public string Memo { get; set; } = "";
    public byte[] Version { get; set; } = [];
    public List<Payment> Payments { get; } = [];
    public List<Alert> Alerts { get; } = [];
}
public sealed class Payment
{
    public long PaymentId { get; set; }
    public int TenantId { get; set; }
    public int AccountId { get; set; }
    public decimal Amount { get; set; }
    public DateTime CreatedAt { get; set; }
    public string Status { get; set; } = "Pending";
}
public sealed class Alert
{
    public long AlertId { get; set; }
    public int TenantId { get; set; }
    public int AccountId { get; set; }
    public string Message { get; set; } = "";
}
public sealed record TenantContext(int Id);
public sealed class BankDb(DbContextOptions<BankDb> options, TenantContext tenant) : DbContext(options)
{
    public int TenantId => tenant.Id;
    public DbSet<Account> Accounts => Set<Account>();
    public DbSet<Payment> Payments => Set<Payment>();
    public DbSet<Alert> Alerts => Set<Alert>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        b.Entity<Account>(e => {
            e.ToTable("Account", "dbo"); e.HasKey(x => new { x.TenantId, x.AccountId });
            e.Property(x => x.Balance).HasPrecision(19,2);
            e.Property(x => x.Version).IsRowVersion();
            e.Property(x => x.Memo).HasMaxLength(100);
            e.HasQueryFilter("TenantFilter", x => x.TenantId == TenantId);
            e.HasMany(x => x.Payments).WithOne().HasForeignKey(x => new { x.TenantId, x.AccountId });
            e.HasMany(x => x.Alerts).WithOne().HasForeignKey(x => new { x.TenantId, x.AccountId });
        });
        b.Entity<Payment>(e => {
            e.ToTable("Payment", "dbo"); e.HasKey(x => x.PaymentId);
            e.Property(x => x.Amount).HasPrecision(19,2);
            e.Property(x => x.CreatedAt).HasPrecision(3);
            e.Property(x => x.Status).HasMaxLength(12).IsUnicode(false);
            e.HasQueryFilter("TenantFilter", x => x.TenantId == TenantId);
        });
        b.Entity<Alert>(e => {
            e.ToTable("Alert", "dbo"); e.HasKey(x => x.AlertId);
            e.Property(x => x.Message).HasMaxLength(100);
            e.HasQueryFilter("TenantFilter", x => x.TenantId == TenantId);
        });
    }
}
```

Add `Reads.cs`:

```csharp
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using Dapper;
using System.Data;
public static class Reads
{
    const string Sql = """
        SELECT TOP (@Take) PaymentId,Amount,CreatedAt,Status
        FROM dbo.Payment WHERE TenantId=@Tenant AND AccountId=@Account
        ORDER BY CreatedAt DESC,PaymentId DESC;
        """;
    public static async Task<IReadOnlyList<PaymentRow>> Ado(
        string cs,int tenant,int account,int take,CancellationToken ct)
    {
        await using var c = new SqlConnection(cs);
        await c.OpenAsync(ct);
        await using var cmd = new SqlCommand(Sql,c);
        cmd.Parameters.Add("@Tenant",SqlDbType.Int).Value=tenant;
        cmd.Parameters.Add("@Account",SqlDbType.Int).Value=account;
        cmd.Parameters.Add("@Take",SqlDbType.Int).Value=Math.Clamp(take,1,100);
        await using var r = await cmd.ExecuteReaderAsync(ct);
        List<PaymentRow> result=[];
        while(await r.ReadAsync(ct))
            result.Add(new(r.GetInt64(0),r.GetDecimal(1),r.GetDateTime(2),r.GetString(3)));
        return result;
    }
    public static async Task<IReadOnlyList<PaymentRow>> MicroOrm(
        string cs,int tenant,int account,int take,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs);
        await c.OpenAsync(ct);
        var rows=await c.QueryAsync<PaymentRow>(new CommandDefinition(Sql,
            new { Tenant=tenant,Account=account,Take=Math.Clamp(take,1,100) },cancellationToken:ct));
        return rows.ToList();
    }
    public static async Task<IReadOnlyList<PaymentRow>> Orm(
        BankDb db,int account,int take,CancellationToken ct) =>
        await db.Payments.AsNoTracking().Where(p=>p.AccountId==account)
            .OrderByDescending(p=>p.CreatedAt).ThenByDescending(p=>p.PaymentId)
            .Take(Math.Clamp(take,1,100))
            .Select(p=>new PaymentRow(p.PaymentId,p.Amount,p.CreatedAt,p.Status)).ToListAsync(ct);
}
```

Test account 1 for tenant 1: all three should return identical 20 rows ordered by CreatedAt then PaymentId. Compare actual values and order, not just counts. Dapper buffers by default; for large streams use reader-based processing or supported unbuffered APIs with explicit connection lifetime. Never concatenate user text into SQL. For dynamic sorting use an allowlist of SQL fragments, not a parameter pretending to be an identifier.

### Lab C — ASP.NET Core composition and query object

Replace `Program.cs` below. The fixed tenant is deliberately a local-only fixture, not authentication. Do not expose this app publicly. In production resolve tenant from validated claims and membership, authorize account access, and enforce database least privilege.

```csharp
using Microsoft.EntityFrameworkCore;
var builder=WebApplication.CreateBuilder(args);
var cs=builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Missing Bank connection string");
builder.Services.AddScoped(_=>new TenantContext(1));
builder.Services.AddDbContext<BankDb>(o=>o.UseSqlServer(cs));
builder.Services.AddScoped<RecentPayments>();
var app=builder.Build();
if(!app.Environment.IsDevelopment()) throw new InvalidOperationException("Local lab only");
app.MapGet("/accounts/{id:int}/payments",async (int id,RecentPayments q,CancellationToken ct)
    => await q.Execute(id,20,ct));
app.MapGet("/accounts/{id:int}/payments/dapper",async (int id,TenantContext t,CancellationToken ct)
    => await Reads.MicroOrm(cs,t.Id,id,20,ct));
app.MapGet("/accounts/{id:int}/payments/ado",async (int id,TenantContext t,CancellationToken ct)
    => await Reads.Ado(cs,t.Id,id,20,ct));
app.Run();
public sealed class RecentPayments(BankDb db)
{
    public Task<IReadOnlyList<PaymentRow>> Execute(int account,int take,CancellationToken ct)
        => Reads.Orm(db,account,take,ct);
}
```

Run `dotnet run --environment Development --urls http://localhost:5080`. Request each URL for account 1. Do not use EnsureCreated or migrations over the hand-authored schema without an explicit migration baseline. In a production multi-project solution, move the read port into Application, implementation into Infrastructure, and registration into API. A specification can express a reusable predicate:

```csharp
using System.Linq.Expressions;
public static class PaymentSpecifications
{
    public static Expression<Func<Payment,bool>> PendingBefore(DateTime cutoff) =>
        p=>p.Status=="Pending" && p.CreatedAt<cutoff;
}
```

Use `db.Payments.Where(PaymentSpecifications.PendingBefore(cutoff))`. Avoid compiling the expression before sending it to EF; test actual SQL translation. A query object may combine specifications, pagination and DTO projection without exposing IQueryable to callers.

### Lab D — N+1 and Cartesian explosion

Run in a fresh context per variant, with command logging enabled only in the lab (`LogTo(Console.WriteLine)`; avoid sensitive-data logging). Baseline explicit per-account loading demonstrates the same round-trip shape as lazy-loading N+1.

```csharp
var accounts=await db.Accounts.OrderBy(a=>a.AccountId).Take(100).ToListAsync(ct);
foreach(var a in accounts)
    await db.Entry(a).Collection(x=>x.Payments).LoadAsync(ct);
```

Expected 101 SELECT commands for a fresh context and 100 accounts. Improved query for summary (one query, no collection materialization):

```csharp
var summary=await db.Accounts.AsNoTracking().OrderBy(a=>a.AccountId).Take(100)
    .Select(a=>new { a.AccountId, Count=a.Payments.Count(),
        Total=a.Payments.Sum(p=>(decimal?)p.Amount)??0m }).ToListAsync(ct);
```

Compare complete graphs in separate contexts:

```csharp
var single=await db.Accounts.AsNoTrackingWithIdentityResolution()
    .Include(a=>a.Payments).Include(a=>a.Alerts).AsSingleQuery().ToListAsync(ct);
var split=await db.Accounts.AsNoTrackingWithIdentityResolution()
    .Include(a=>a.Payments).Include(a=>a.Alerts).AsSplitQuery().ToListAsync(ct);
```

For tenant 1, expected single SQL result 20,000 rows, split total 3,100 rows over three commands. The projected summary has 100 rows but is not equivalent to a full graph; only compare if consumer needs summaries. Assuming sequential round-trip latency 5 ms, 101 commands cost roughly 505 ms in network latency alone versus 5 ms for one command, ignoring server work. At 200 bytes per joined row the single query models 4 MB; split with row widths 80/80/60 bytes models 228 KB. Actual TDS bytes and plans must be measured. For stable split graph reads, start an explicit snapshot transaction and execute all queries inside it; assess version-store cost.

### Lab E — State tracking and concurrency

Use separate context instances for each operation. Inspect `db.ChangeTracker.DebugView.LongView` after `DetectChanges()`; never log financial payloads in production.

```csharp
var a=await db.Accounts.SingleAsync(x=>x.AccountId==1,ct);
var same=await db.Accounts.SingleAsync(x=>x.AccountId==1,ct);
Console.WriteLine(ReferenceEquals(a,same)); // expected true
var detached=await db.Accounts.AsNoTracking().SingleAsync(x=>x.AccountId==1,ct);
Console.WriteLine(ReferenceEquals(a,detached)); // expected false
a.Memo="Reviewed";
db.ChangeTracker.DetectChanges();
Console.WriteLine(db.Entry(a).State); // Modified
await db.SaveChangesAsync(ct);
```

Concurrency exercise: load account 1 in two contexts, update Memo in A, save A, update Memo in B, save B. B should throw `DbUpdateConcurrencyException`. Reload B and ask the caller to resolve the conflict; do not silently retry an overwrite. For a nontracked conditional update:

```csharp
var version=await db.Accounts.Where(a=>a.AccountId==1)
    .Select(a=>a.Version).SingleAsync(ct);
var affected=await db.Accounts.Where(a=>a.AccountId==1 && a.Version==version)
    .ExecuteUpdateAsync(s=>s.SetProperty(a=>a.Memo,"Checked"),ct);
if(affected!=1) throw new InvalidOperationException("Concurrent change or missing account");
```

Check generated SQL for binary equality and tenant filter. Do not mix this update with stale tracked Account entities. Use a fresh context or reload/clear where appropriate.

### Lab F — Atomic posting, stored procedures and pessimistic concurrency

The procedure owns the transaction, rejects ambient transactions, serializes identical request IDs using a transaction-owned application lock, locks accounts in numeric order, and checks debit capacity. All writers must follow the same protocol; constraints alone cannot enforce a cross-row balanced journal. The sample assumes all accounts are SGD and that the calling application has already authorized both accounts.

```sql
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @Tenant int, @RequestId uniqueidentifier, @Source int, @Destination int,
 @Amount decimal(19,2), @InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Procedure owns transaction',1;
 IF @Tenant IS NULL OR @RequestId IS NULL OR @Source IS NULL OR @Destination IS NULL
    OR @Amount IS NULL OR @Amount<=0 OR @Source=@Destination
    THROW 51001,'Invalid transfer',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @resource nvarchar(255)=CONCAT('transfer:',@Tenant,':',@RequestId), @rc int;
  EXEC @rc=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
  IF @rc<0 THROW 51002,'Request lock unavailable',1;
  IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@Tenant AND RequestId=@RequestId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@Tenant AND RequestId=@RequestId
        AND SourceId=@Source AND DestinationId=@Destination AND Amount=@Amount)
     THROW 51003,'Request payload mismatch',1;
   COMMIT; SELECT @RequestId AS RequestId,CAST(1 AS bit) AS Replayed; RETURN;
  END;
  DECLARE @first int=CASE WHEN @Source<@Destination THEN @Source ELSE @Destination END;
  DECLARE @second int=CASE WHEN @Source<@Destination THEN @Destination ELSE @Source END;
  DECLARE @dummy decimal(19,2);
  SELECT @dummy=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@Tenant AND AccountId=@first;
  IF @@ROWCOUNT<>1 THROW 51004,'Account not found',1;
  SELECT @dummy=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@Tenant AND AccountId=@second;
  IF @@ROWCOUNT<>1 THROW 51004,'Account not found',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount WHERE TenantId=@Tenant AND AccountId=@Source AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51006,'Injected failure',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount WHERE TenantId=@Tenant AND AccountId=@Destination;
  IF @@ROWCOUNT<>1 THROW 51004,'Account not found',1;
  INSERT dbo.Receipt VALUES(@Tenant,@RequestId,@Source,@Destination,@Amount);
  INSERT dbo.Posting VALUES(@Tenant,@RequestId,@Source,-@Amount),(@Tenant,@RequestId,@Destination,@Amount);
  DECLARE @payload nvarchar(max)=(SELECT @RequestId AS requestId,@Tenant AS tenantId,@Amount AS amount FOR JSON PATH,WITHOUT_ARRAY_WRAPPER);
  INSERT dbo.Outbox(EventId,TenantId,RequestId,Payload) VALUES(NEWID(),@Tenant,@RequestId,@payload);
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

Use typed parameters and validate precision before invoking SQL (the decimal parameter itself may round inputs). Dapper adapter:

```csharp
using Dapper;
using Microsoft.Data.SqlClient;
using System.Data;
public sealed record TransferReceipt(Guid RequestId,bool Replayed);
public static class TransferWriter
{
    public static async Task<TransferReceipt> Post(string cs,int tenant,Guid request,
        int source,int destination,decimal amount,CancellationToken ct)
    {
        if(amount<=0 || decimal.Round(amount,2)!=amount || amount>99999999999999999.99m)
            throw new ArgumentOutOfRangeException(nameof(amount));
        await using var c=new SqlConnection(cs);
        await c.OpenAsync(ct);
        var p=new DynamicParameters();
        p.Add("Tenant",tenant); p.Add("RequestId",request);
        p.Add("Source",source); p.Add("Destination",destination);
        p.Add("Amount",amount,DbType.Decimal,precision:19,scale:2);
        return await c.QuerySingleAsync<TransferReceipt>(new CommandDefinition("dbo.PostTransfer",p,
            commandType:CommandType.StoredProcedure,cancellationToken:ct));
    }
}
```

Do not wrap this procedure in an EF transaction. For EF-owned transactions use a different procedure contract that participates in caller transaction, or share the connection and transaction with Dapper explicitly (`GetDbConnection`, `GetDbTransaction`, open ownership, pass transaction). Do not dispose EF-owned connection. When retry execution strategy is enabled, execute the entire application-owned transaction as a retriable unit; stable idempotency identity is needed for ambiguous commit. Cancellation or timeout does not prove rollback. Reconcile by request ID before retrying with the same payload.

```sql
DECLARE @id uniqueidentifier='11111111-1111-1111-1111-111111111111';
EXEC dbo.PostTransfer 1,@id,1,2,125;
EXEC dbo.PostTransfer 1,@id,1,2,125;
SELECT AccountId,Balance FROM dbo.Account WHERE TenantId=1 AND AccountId IN(1,2);
SELECT RequestId,COUNT(*) AS Postings,SUM(SignedAmount) AS Net
FROM dbo.Posting WHERE TenantId=1 GROUP BY RequestId;
```

Expected initial execution: balances 875 and 1125, one receipt, two postings net zero, one outbox event; retry changes nothing. A different amount with same ID fails. New ID with InjectFailure=1 rolls back all effects. The application identity should receive EXECUTE on a production procedure without the test switch, not arbitrary UPDATE rights to ledger tables.

### Lab G — Bulk and set-based operations

For nonfinancial pending instruction maintenance only, use a fresh context and bounded tenant filter. This lab modifies fixtures; reseed before comparing benchmark variants.

```csharp
var cutoff=new DateTime(2026,1,2);
await using var tx=await db.Database.BeginTransactionAsync(ct);
var expired=await db.Payments.Where(p=>p.Status=="Pending" && p.CreatedAt<cutoff)
    .ExecuteUpdateAsync(s=>s.SetProperty(p=>p.Status,"Expired"),ct);
// Inspect count; commit only if expected for this controlled lab.
if(expired!=2000) throw new InvalidOperationException("Unexpected affected count");
await tx.CommitAsync(ct);
// End the scope or dispose before starting another transaction.
```

On a resettable fixture, this demonstrates the delete API without committing a destructive change:

```csharp
// Run in a fresh context after the expiry experiment; supply the same cutoff.
// Roll back this separate test transaction.
await using var deleteTx=await db.Database.BeginTransactionAsync(ct);
var deleted=await db.Payments.Where(p=>p.Status=="Expired" && p.CreatedAt<cutoff)
    .ExecuteDeleteAsync(ct);
Console.WriteLine(deleted); // expected 2000 for tenant 1
await deleteTx.RollbackAsync(ct);
```

`ExecuteDeleteAsync` is suitable for disposable staging data with explicit retention criteria, not authoritative financial history. For this lab demonstrate deletion on an isolated disposable staging table or resettable fixture; do not delete ledger postings. EF Core does not provide a general ExecuteInsert equivalent. Use SqlBulkCopy, TVPs, staging and validated INSERT SELECT.

```sql
CREATE TABLE dbo.PaymentStage(BatchId uniqueidentifier NOT NULL,TenantId int NOT NULL,
 AccountId int NOT NULL,Amount decimal(19,2) NOT NULL CHECK(Amount>0));
```

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
// Inside an async method, cs and ct are supplied by the caller.
var table=new DataTable();
table.Columns.Add("BatchId",typeof(Guid)); table.Columns.Add("TenantId",typeof(int));
table.Columns.Add("AccountId",typeof(int)); table.Columns.Add("Amount",typeof(decimal));
var batch=Guid.NewGuid();
for(int i=0;i<1000;i++) table.Rows.Add(batch,1,1,10m);
await using var conn=new SqlConnection(cs);
await conn.OpenAsync(ct);
await using var transaction=(SqlTransaction)await conn.BeginTransactionAsync(ct);
using var bulk=new SqlBulkCopy(conn,SqlBulkCopyOptions.CheckConstraints,transaction);
bulk.DestinationTableName="dbo.PaymentStage"; bulk.BatchSize=500;
foreach(DataColumn col in table.Columns) bulk.ColumnMappings.Add(col.ColumnName,col.ColumnName);
await bulk.WriteToServerAsync(table,ct);
await transaction.CommitAsync(ct);
```

BatchSize does not commit each batch when using the explicit external transaction. For huge imports use bounded transactions, stable source row IDs, unique staging keys and durable batch status. The minimal staging demo is not idempotent on retry; add a batch receipt and source row uniqueness before production. Validate tenant/account FKs, count, amount totals and duplicate keys before publishing. Do not blindly bulk insert into authoritative ledger tables.

### Lab H — SQL execution plan and query profiling

Run before and after creating the covering index. The seed is small; expand only in a disposable lab for representative distributions. Capture actual execution plan in SSMS (Ctrl+M) and output from STATISTICS IO/TIME. Do not clear server cache on shared systems.

```sql
SET STATISTICS IO, TIME ON;
DECLARE @Tenant int=1,@Account int=1;
SELECT TOP(20) PaymentId,Amount,CreatedAt,Status FROM dbo.Payment
WHERE TenantId=@Tenant AND AccountId=@Account
ORDER BY CreatedAt DESC,PaymentId DESC;
GO
CREATE INDEX IX_Payment_Recent ON dbo.Payment(TenantId,AccountId,CreatedAt DESC,PaymentId DESC)
INCLUDE(Amount,Status);
GO
DECLARE @Tenant int=1,@Account int=1;
SELECT TOP(20) PaymentId,Amount,CreatedAt,Status FROM dbo.Payment
WHERE TenantId=@Tenant AND AccountId=@Account
ORDER BY CreatedAt DESC,PaymentId DESC;
SET STATISTICS IO, TIME OFF;
```

Possible baseline plan: seek on IX_Payment_Tenant_Account, key lookups, sort, top; or scan and sort depending on estimates. Candidate after: ordered covering index seek and top, no explicit sort. Neither is guaranteed. Inspect actual vs estimated rows, actual executions, residual predicates, logical reads, lookup count, sort memory grant and spills. SQL Server estimated operator percentages are not measured elapsed time. Evaluate additional index maintenance costs; do not automatically drop the old index without workload evidence.

```mermaid
flowchart LR
    A[Baseline access] --> B[Possible lookups] --> C[Sort] --> D[Top]
    E[Ordered covering seek] --> F[Top]
```

Sargability comparison: `WHERE CAST(CreatedAt AS date)=@day` may be transformed by SQL Server but a half-open range is clearer and generally robust: `CreatedAt >= @day AND CreatedAt < DATEADD(day,1,@day)`. Match types and avoid converting indexed columns. For deep pagination use a stable `(CreatedAt,PaymentId)` boundary, not only a timestamp:

```sql
DECLARE @lastTime datetime2(3)='2026-01-01T00:00:10', @lastId bigint=1000;
SELECT TOP(20) PaymentId,Amount,CreatedAt,Status FROM dbo.Payment
WHERE TenantId=1 AND AccountId=1 AND
 (CreatedAt<@lastTime OR (CreatedAt=@lastTime AND PaymentId<@lastId))
ORDER BY CreatedAt DESC,PaymentId DESC;
```

For an account history of 100,000 matching rows and page size 50, page 1000 offset requires skipping 49,950 entries in a simplified ordered index model, while keyset may navigate directly near the boundary. Actual reads depend on plan and predicate selectivity. Cursor must be bound to tenant/filter and integrity-protected at API boundary.

### Lab I — Compiled queries, model and pooling experiments

```csharp
using Microsoft.EntityFrameworkCore;
public static class HotQueries
{
    public static readonly Func<BankDb,int,IAsyncEnumerable<PaymentRow>> Recent =
        EF.CompileAsyncQuery((BankDb db,int account)=>db.Payments.AsNoTracking()
          .Where(p=>p.AccountId==account).OrderByDescending(p=>p.CreatedAt)
          .ThenByDescending(p=>p.PaymentId).Take(20)
          .Select(p=>new PaymentRow(p.PaymentId,p.Amount,p.CreatedAt,p.Status)));
}
```

Consume `await foreach(var row in HotQueries.Recent(db,1).WithCancellation(ct))`. Compare with ordinary EF on warm context/model and the same SQL shape. The compiled delegate can be invoked concurrently with different contexts, not concurrently on the same context. Do not cache tenant as a captured constant. Compiled models should be evaluated in a separate no-filter model if unsupported features block generation; use matching EF tool version. Compare cold startup separately from warm throughput.

For context factory experiments use a separate host registration replacing AddDbContext with `AddDbContextFactory<BankDb>(..., ServiceLifetime.Scoped)` when the context has scoped tenant dependencies; create via `CreateDbContextAsync(ct)` and dispose each instance. Do not inject the scoped factory into a singleton. Parallel queries require independent contexts and may increase database contention; they do not share a transaction automatically.

### Lab J — Multi-tenancy, architecture and failure tests

The named EF Core 10 tenant filter applies to mapped queries; filters can be disabled (including selectively by name), and raw ADO.NET/Dapper operations do not acquire them. Add explicit tenant predicates to every raw SQL path. Global filters are not authorization or a database security boundary. For production use tenant-aware composite FK constraints, resource authorization, least privilege, optional SQL Server RLS with securely established session context, and independent tenant-isolation tests. A tenant ID supplied by a client is not sufficient. Writes must validate tenant ownership; filters do not automatically constrain arbitrary added entities. Avoid reusing tenant contexts and beware required-navigation joins that can filter related rows unexpectedly.

Two-session test: on fresh fixtures, issue distinct requests for 700 from account 1 to accounts 2 and 3 in separate sessions. At most one succeeds, source remains nonnegative. Repeat using identical request IDs and payloads: one receipt and two postings total. Opposite direction transfers test lock ordering; deadlocks can still occur and require bounded retry with same request ID. For a held lock test, session A begins transaction and selects account 1 with UPDLOCK; session B sets LOCK_TIMEOUT 2000 and invokes a new transfer; expect timeout or blocking depending on lock path. Roll back A and verify B's receipt before retry.

Reconciliation:

```sql
SELECT TenantId,SUM(Balance) AS Total FROM dbo.Account GROUP BY TenantId;
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.AccountId)<>2 OR COALESCE(SUM(p.SignedAmount),0)<>0
 OR SUM(CASE WHEN p.AccountId=r.SourceId AND p.SignedAmount=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=r.DestinationId AND p.SignedAmount=r.Amount THEN 1 ELSE 0 END)<>1;
SELECT r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
 ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId WHERE o.EventId IS NULL;
```

Expected each tenant total 100,000; no reconciliation exceptions. Verify account-specific movements against opening balances and postings, not just totals. Outbox delivery itself is outside this lab; production relay needs leases, stable event IDs, retries and consumer deduplication.

## 06 — Enterprise scenarios

### 06.1 Payment authorization and posting

An application service receives a stable request ID, authenticates the actor and authorizes source/destination. It validates exact monetary precision, calls the transaction-owning procedure, then returns the durable receipt. A response timeout is an unknown outcome, not a rejected payment. Retry with the same identity and payload. The posting procedure serializes duplicate requests, maintains nonnegative balances and persists two signed entries and outbox intent together. Separate payment instruction state from accounting posting state. Do not infer settlement from a successful instruction insert.

```mermaid
sequenceDiagram
    participant A as Application
    participant S as SQL Server
    participant W as Outbox worker
    A->>S: PostTransfer with request ID
    Note over S: Lock receipt identity and accounts
    Note over S: Debit, credit, postings, receipt, outbox
    S-->>A: Commit and receipt
    W->>S: Claim committed outbox event
    Note over W: Publish and reconcile delivery
```

### 06.2 Account statement and reporting

A statement query is a read model, not an aggregate update. Use Dapper or EF projected queries with deterministic keyset order, authorized account scope, currency and time interval. Capture the statement cutoff and distinguish late-arriving transactions. For legal statements use immutable reporting snapshots or reproducible accounting cutoffs. Do not claim that keyset pagination alone provides a snapshot. For analytical scans use isolated compute or appropriate columnstore design; do not compromise transactional SLOs.

### 06.3 Reconciliation and settlement batch

Use TVPs for modest bounded batches and bulk copy for large staging loads. Validate source identity, row counts, decimal scale, duplicates, currency control totals and matching account ownership. Stage then publish in controlled transactions. Maintain a durable batch receipt with status and source digest; retries must not duplicate effects. Reject unknown currency rather than sum across currencies. Preserve source records for audit according to approved retention policies.

### 06.4 Customer profile editing

Use EF tracked aggregate with rowversion for low-contention editing. Return a conflict to the caller with the current version when the original version is stale. Merge only fields whose business semantics permit it; do not use blind last-writer-wins for security-sensitive changes. For state transitions use conditional set-based updates where the predicate encodes allowable prior state.

### 06.5 Multi-tenant deployment and data ownership

| Model | Advantages | Cost and risk |
|---|---|---|
| Shared tables | Efficient consolidation | Every access path requires tenant isolation; noisy neighbors |
| Schema per tenant | Some logical separation | Migration fleet complexity, not automatic isolation |
| Database per tenant | Independent restore, keys and scaling | More pools, migrations and operational overhead |
| Deployment stamp | Regional isolation and bounded blast radius | Routing, relocation and capacity governance |

Select the database from an authorized tenant catalog, never arbitrary user-provided connection strings. Database-per-tenant can create many pools and models if configuration varies. Cap concurrent activity per tenant, enforce quotas and audit routing. Maintain one writer authority during tenant relocation. Shared-table composite keys prevent cross-tenant relationships; RLS is defense in depth, not a replacement for permissions.

### 06.6 Hybrid access in a modular monolith

```mermaid
flowchart TD
    API[API composition root] --> PAY[Payments module]
    API --> REPORT[Reporting module]
    API --> SET[Settlement module]
    PAY --> EF[EF Core aggregate adapter]
    PAY --> PROC[Posting procedure adapter]
    REPORT --> DAP[Dapper projection adapter]
    SET --> BULK[SqlBulkCopy staging adapter]
    EF --> DB[(Owned SQL schemas)]
    PROC --> DB
    DAP --> DB
    BULK --> DB
```

A shared database does not authorize arbitrary cross-module writes. Establish schema ownership, grants, approved contracts and one migration authority per object. A repository in one module must not expose another module's DbSet as its API. Use the same transaction for invariants that genuinely share an ownership boundary, otherwise use durable integration and reconciliation. Do not introduce distributed transactions solely to hide poor service boundaries.

## 07 — Performance, security and operations

### 07.1 End-to-end cost model

Total response time comprises admission queue + app CPU + pool wait + network + SQL CPU and waits + mapping + serialization. These may overlap; summing separately measured elapsed times can double-count. Measure per span, then correlate with SQL telemetry. Little's Law at steady state: average occupied connections = operation rate × average connection occupancy seconds. At 800 requests/s, 1.5 sequential DB operations/request and 25 ms mean occupancy per operation, modeled demand is 30 occupied connections. This excludes tail latency and transactions holding connections between commands. With four replicas each configured for pool max 100, one pool per process can permit up to 400 physical connections; additional pools multiply the ceiling. This is not guaranteed live connection demand. Pool settings are resource limits, not throughput targets.

For a workload with 20,000 materialized objects at modeled 240 bytes each, payload objects alone occupy about 4.58 MiB, excluding collections, strings, tracking snapshots and GC. At 100 concurrent such operations the model exceeds 457 MiB. Reduce result shape before tuning allocators. For 10,000 tracked row updates, batching 42 commands per round trip would model about 239 batches; actual batching and generated SQL vary by provider and command constraints. One ExecuteUpdate can replace the round trips but still modifies/logs 10,000 rows; review lock and transaction log budgets. Use batches when all-or-nothing semantics are not required across the whole job.

### 07.2 Benchmark protocol

Compare like-for-like results, exact SQL where possible, parameters, transaction semantics, tracking behavior and connection ownership. Run Release, outside debugger, on fixed hardware, approved package versions and representative seed/skew. Separate cold model construction, cold connection creation and warm steady state. Warm up before measuring; randomize variant order; report repetitions, median, percentiles, variance and errors. Do not clear production caches. Use a dedicated load generator for concurrency; a single-threaded microbenchmark cannot represent API load. Measure allocations with BenchmarkDotNet or runtime counters, and database execution with Query Store and actual plans. Keep read-only trials apart from mutation trials; restore baseline or use independent data sets between runs. Do not use a transaction rollback benchmark as proof of commit latency.

A minimal sequential timing harness (invoke from a separate console harness with a fresh context factory, compare the same read shape; includes mapping and round trip, not HTTP):

```csharp
using System.Diagnostics;
static async Task<double[]> Measure(Func<Task> action,int warmup=20,int runs=200)
{
    for(int i=0;i<warmup;i++) await action();
    var samples=new double[runs];
    for(int i=0;i<runs;i++)
    {
        var start=Stopwatch.GetTimestamp();
        await action();
        samples[i]=Stopwatch.GetElapsedTime(start).TotalMilliseconds;
    }
    Array.Sort(samples);
    return samples;
}
static double Percentile(double[] sorted,double p) =>
    sorted[Math.Clamp((int)Math.Ceiling(p*sorted.Length)-1,0,sorted.Length-1)];
```

Example invocation: `await Measure(async () => { _ = await Reads.Ado(cs,1,1,20,ct); });` and equivalent Dapper/EF (fresh context per iteration, dispose it). For isolating EF query compilation, reuse a context only sequentially in a separate no-tracking trial; distinguish this from request-like measurement. Record connection warmup, database cache state, result count and exact query. Use a load harness with open-loop arrivals, report offered vs achieved rate, timeouts and queue growth. BenchmarkDotNet is better for CPU/memory microbenchmarks; do not treat per-thread allocation counters across awaits as reliable per-operation allocation totals.

| Variant | p50 ms | p95 ms | p99 ms | commands | logical reads | allocated bytes | errors |
|---|---|---|---|---|---|---|---|
| ADO.NET projection | measure | measure | measure | measure | measure | measure | measure |
| Dapper projection | measure | measure | measure | measure | measure | measure | measure |
| EF projected | measure | measure | measure | measure | measure | measure | measure |
| EF compiled projection | measure | measure | measure | measure | measure | measure | measure |
| N+1 | measure | measure | measure | measure | measure | measure | measure |
| Single/split graph | measure | measure | measure | measure | measure | measure | measure |

N+1 and summary variants have different output shapes from graphs: report them separately unless correctness contracts match. Candidate acceptance gate: same authorized result and invariants; p95 within agreed SLO at target throughput; no uncontrolled growth in retries, pool wait, lock wait or allocations; no unacceptable write regressions. Set numeric targets with stakeholders, not arbitrary universal thresholds.

### 07.3 Query profiling workflow

1. Capture trace ID, endpoint, tenant class (not sensitive identifier), time window, input size and version.
2. Inspect EF command logs/interceptors or SqlClient instrumentation for command count and elapsed time. Do not enable sensitive parameter logging in production.
3. Correlate normalized SQL and Query Store query/plan IDs. A stable TagWith label can help; avoid per-request tags that create query text churn.
4. Obtain actual plan in a controlled environment with representative parameters; actual plan collection executes the query. Never run destructive queries solely to obtain a plan in production.
5. Compare estimates, actual rows, executions, seek/scan, predicates, sort/hash spill, memory grants and parallel skew. Check wait categories, blocking and storage pressure.
6. Change one variable, repeat tests and verify financial/tenant invariants. Preserve plan and measurement evidence in ADR.

```sql
-- Query Store runtime data is aggregated; do not treat it as a per-request trace.
SELECT TOP(20) q.query_id,p.plan_id,
 SUM(rs.count_executions) AS executions,
 SUM(CONVERT(float,rs.avg_duration)*rs.count_executions)/NULLIF(SUM(rs.count_executions),0)/1000 AS weighted_avg_ms,
 SUM(CONVERT(float,rs.avg_logical_io_reads)*rs.count_executions)/NULLIF(SUM(rs.count_executions),0) AS weighted_avg_reads
FROM sys.query_store_query q
JOIN sys.query_store_plan p ON q.query_id=p.query_id
JOIN sys.query_store_runtime_stats rs ON p.plan_id=rs.plan_id
JOIN sys.query_store_runtime_stats_interval i ON rs.runtime_stats_interval_id=i.runtime_stats_interval_id
WHERE i.end_time>DATEADD(hour,-1,SYSUTCDATETIME()) AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id ORDER BY executions DESC;
```

The time filter includes overlapping aggregate intervals, not an exact rolling window. Query Store capture mode and retention affect visibility. Permissions and overhead must be reviewed. Compare actual plans for specific requests separately. For blocking, inspect `sys.dm_exec_requests` wait_type, blocking_session_id, wait_time and transaction state with appropriately restricted DBA access. Use Extended Events for targeted incident capture, not unrestricted logging of payment payloads.

### 07.4 Security and reliability

Use managed identity or approved integrated authentication where supported, a secret vault for unavoidable credentials, TLS validation and separate migration and runtime identities. Parameterize values, choose explicit decimal precision/scale and string length/type, allowlist identifiers, avoid AddWithValue type inference when types matter. Do not disclose SQL errors to clients. Stored procedures can contain injection vulnerabilities if they build unsafe dynamic SQL. Grant narrowly scoped SELECT or EXECUTE and avoid db_owner. Ensure raw SQL, bulk ingestion, admin tooling and filters all obey tenancy. Never put production connection strings in test artifacts.

Treat command timeout, connection timeout, cancellation, deadlock and transient service failure separately. Retry only bounded, classified transient failures with jitter and a whole-operation idempotency contract. Do not retry business conflicts indiscriminately. A failed response after commit is ambiguous. Dispose readers, transactions, connections and contexts promptly; avoid long transactions while calling external services. For replicas/read routing define freshness, ensure read-your-writes where required, and do not route authoritative balance checks to lagging replicas. Use compatible schema migrations and test old/new application versions.

### 07.5 Operational runbooks

| Incident | Immediate action | Verify / recover |
|---|---|---|
| Pool exhaustion | Bound admission; inspect connection occupancy and leaks | Dispose resources; tune concurrency against DB capacity |
| N+1 regression | Identify command amplification via traces | Project/batch; verify result contract and p95 |
| Plan regression | Compare Query Store plans and stats | DBA-approved mitigation; test parameter sensitivity |
| Deadlock spike | Collect deadlock graphs | Consistent lock order, shorter transactions, bounded retry |
| Stale tracked state | Stop mixing set updates with stale entities | Reload/clear or fresh context; reconcile effects |
| Tenant leak | Contain endpoint and revoke affected access | Audit scope, notify incident response, test all adapters |
| Unknown commit | Preserve request identity, query authoritative receipt | Retry same payload only under idempotent contract |
| Batch failure | Stop promotion of staging batch | Reconcile durable checkpoint and resume safely |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred correction |
|---|---|---|
| ORM-first for every operation | Poor fit for bulk/SQL-specific work | Choose per operation |
| Raw SQL everywhere | Repeated mapping and graph persistence logic | Use EF where appropriate |
| Generic repository for every table | Leaky abstractions | Domain repository or query object |
| Exposing IQueryable across API | Unbounded execution and lifetime issues | Bounded DTO contract |
| Singleton DbContext | Concurrent access and stale tracking | Scoped or factory-created context |
| Singleton SqlConnection | Resource contention and unsafe sharing | Short-lived logical connections |
| Context per row | Lost batching and repeated setup | Bounded unit of work |
| Context pooling with captured tenant | Cross-tenant leakage | Explicit per-lease state or no pooling |
| Trusting tenant from request | Broken authorization | Verified membership and ownership |
| Relying only on query filters | Raw SQL/write bypass | Defense in depth |
| Lazy loading during serialization | Hidden queries | DTO projection |
| Include every navigation | Cartesian explosion | Select needed fields or split |
| Split queries assumed snapshot | Inconsistent graph | Explicit isolation where needed |
| ToList before filtering | Excess transfer and memory | Filter in SQL |
| Repeated enumeration | Duplicate queries | Intentional materialization |
| Tracking every report | Excess retention | No tracking/project |
| Assuming no tracking is always fastest | Duplicate objects | Measure identity resolution |
| Blind detached Update | Overposting/lost updates | Load allowed state and apply changes |
| Mixing ExecuteUpdate and tracked state | Stale overwrites | Separate context or refresh |
| ExecuteDelete on ledger | Audit/history loss | Retention-controlled archival |
| Bulk copy to authoritative ledger | Bypasses business protocol | Stage and validate |
| SaveChanges as multi-call atomicity | Partial commits | Explicit transaction |
| Retrying with new request ID | Duplicate payment | Stable identity and receipt |
| Retrying all exceptions | Amplification and incorrect results | Classify failures |
| Holding DB transaction during HTTP call | Blocking and uncertainty | Outbox/workflow |
| Concatenating SQL input | Injection | Parameters and allowlists |
| Using float for money | Precision errors | decimal and explicit scale |
| Logging full SQL parameters | Data exposure | Redacted structured diagnostics |
| Forcing indexes by default | Fragile plans | Measure and review |
| Measuring only average latency | Hidden tail failures | Percentiles and saturation |
| Comparing different query shapes | Misleading benchmarks | Equivalent results and isolation |
| Treating EF InMemory as SQL proof | Missing relational semantics | Real SQL Server integration tests |

## 09 — Testing and validation

### 09.1 Test layers

Pure domain rules need no database. Application tests use a meaningful fake port to verify orchestration, not fake IQueryable translation. SQL Server integration tests exercise real constraints, rowversion, collation, transactions and plans. SQLite and EF InMemory may be useful for limited tests but are not substitutes for SQL Server behavior. Use isolated databases per test group; seed deterministically and avoid parallel mutation of shared fixtures. Testcontainers or provisioned CI SQL Server are suitable; agree image/licensing/security settings. Use WebApplicationFactory for HTTP contract tests, replacing local fixture tenant with authenticated test identities when production auth is introduced.

Example xUnit tests in a separate `dotnet new xunit -n DataAccessLab.Tests -f net10.0` project referencing the lab project. Set `BANK_TEST_CS` to a dedicated seeded database. These examples assume Lab G mutations and Lab F transfers have not changed relevant fixtures; use a reset fixture in CI.

```csharp
using Microsoft.EntityFrameworkCore;
using Xunit;
public sealed class AccessTests
{
    private readonly string cs=Environment.GetEnvironmentVariable("BANK_TEST_CS")
        ?? throw new InvalidOperationException("Dedicated test DB required");
    private BankDb Context(int tenant) => new(
        new DbContextOptionsBuilder<BankDb>().UseSqlServer(cs).Options,new TenantContext(tenant));
    [Fact]
    public async Task ProvidersReturnEquivalentRows()
    {
        await using var db=Context(1);
        var a=await Reads.Ado(cs,1,1,20,default);
        var d=await Reads.MicroOrm(cs,1,1,20,default);
        var e=await Reads.Orm(db,1,20,default);
        Assert.Equal(20,a.Count);
        Assert.Equal(a.ToArray(),d.ToArray());
        Assert.Equal(a.ToArray(),e.ToArray());
    }
    [Fact]
    public async Task TenantFilterAndIdentityMap()
    {
        await using var db=Context(2);
        var a=await db.Accounts.SingleAsync(x=>x.AccountId==1);
        Assert.Equal(2,a.TenantId);
        Assert.Same(a,await db.Accounts.SingleAsync(x=>x.AccountId==1));
        Assert.NotSame(a,await db.Accounts.AsNoTracking().SingleAsync(x=>x.AccountId==1));
        Assert.False(await db.Accounts.AnyAsync(x=>x.TenantId==1));
    }
}
```

### 09.2 Architecture testing

In production split projects into Domain, Application, Infrastructure, API and tests, unlike the compact single-project teaching lab. Enforce project references and forbidden package dependencies in CI. Example test for that multi-project layout (requires marker classes in those assemblies):

```csharp
// In the multi-project variant, not the single-project lab.
var refs=typeof(Bank.Domain.DomainMarker).Assembly.GetReferencedAssemblies();
Assert.DoesNotContain(refs,r=>r.Name!.StartsWith("Microsoft.EntityFrameworkCore"));
Assert.DoesNotContain(refs,r=>r.Name!.StartsWith("Microsoft.Data.SqlClient"));
Assert.DoesNotContain(refs,r=>r.Name=="Bank.Infrastructure");
```

Also enforce Application cannot reference Infrastructure; verify transitive project/package graph with CI tooling. Reflection alone may miss unused declared references, so inspect csproj/project.assets.json and prohibit unauthorized direct package references. Infrastructure implements application ports; only composition root wires concrete implementations. Direct EF query slices are an explicit architectural exception with documented ownership, not an accidental dependency.

### 09.3 Test matrix

| Test | Expected evidence |
|---|---|
| Equivalent ADO/Dapper/EF read | Identical ordered DTOs |
| Tenant 1 vs tenant 2 | No unauthorized records |
| Raw SQL tenant predicate | Explicit scope in every command |
| Cross-tenant FK | Constraint rejection |
| Unauthorized API actor | 401/403 or approved concealment contract in production variant |
| Invalid precision | Rejected before SQL rounding |
| Negative amount | Rejected |
| Same source/destination | Rejected |
| Missing account | No partial effect |
| Insufficient funds | No negative balance |
| New transfer | Exactly one receipt, two balanced postings, one outbox |
| Same request replay | Same receipt, no extra effects |
| Changed payload replay | Conflict, original unchanged |
| Failure after debit | Full rollback |
| Lost response after commit | Receipt resolves ambiguity |
| Competing debits | At most one if insufficient combined funds |
| Opposite-direction transfers | No invariant loss; bounded deadlock handling |
| Stale rowversion | Conflict rather than overwrite |
| ExecuteUpdate stale token | Zero affected rows |
| Tracked vs no tracking | Expected identity behavior |
| Split vs single graph | Equivalent child keys under stable data |
| N+1 detection | Expected command budget |
| Keyset ties | No omitted same-time IDs in stable data |
| Bad cursor | Rejected in protected cursor API variant |
| Bulk rollback | No partial rows in explicit transaction |
| Duplicate staging replay | Rejected by production batch identity extension |
| Cancellation | Resources disposed; reconcile unknown commit |
| Pool saturation | Bounded errors/queues; recover after load |
| Filter disabled | Privileged path only; audit |
| Query plan improvement | Captured actual plan and IO evidence |
| Schema expand-contract | Both app versions pass contract tests |
| Architecture dependency | Forbidden reference detected |

For command budgets implement a DbCommandInterceptor counting reader, scalar and nonquery commands (sync and async paths), isolate per test and include provider retry attempts. SQL command count does not always equal round trips due to batching; measure separately. For performance use representative row counts and skew; avoid assertions on exact operator choice unless a deliberate plan contract exists. Report actual failures; do not fill in benchmark cells with predicted values.

## 10 — Production readiness checklist

- [ ] Access strategy chosen per operation with documented trade-offs.
- [ ] Aggregate and module ownership explicit.
- [ ] No unauthorized cross-module writes.
- [ ] All queries bounded and deterministic where ordering matters.
- [ ] Tenant derived from verified identity and membership.
- [ ] Resource-level authorization enforced.
- [ ] Raw SQL and bulk paths independently tenant-scoped.
- [ ] Composite tenant FK and relevant constraints verified.
- [ ] Parameterized SQL and allowlisted dynamic identifiers.
- [ ] Monetary precision and overflow tested.
- [ ] Context and connection ownership explicit.
- [ ] No concurrent use of one DbContext.
- [ ] Pool configuration and connection budget reviewed.
- [ ] Context pooling tenant reset verified if enabled.
- [ ] Tracking behavior selected deliberately.
- [ ] N+1 and sibling fan-out measured.
- [ ] Split query consistency defined.
- [ ] Indexes and actual plans reviewed for critical paths.
- [ ] Compiled query/model optimizations justified by measurement.
- [ ] Transaction owner and isolation documented.
- [ ] Optimistic and pessimistic conflict paths tested.
- [ ] ExecuteUpdate/Delete count and tracker behavior reviewed.
- [ ] Bulk staging, retention and retry contract approved.
- [ ] Stable financial request identity and reconciliation implemented.
- [ ] Outbox intent committed with business effect.
- [ ] Broker relay and consumer deduplication validated separately.
- [ ] Bounded retries, timeouts and cancellation defined.
- [ ] TLS, credentials, least privilege and redaction verified.
- [ ] SQL Server integration tests pass on approved version.
- [ ] Load, tail latency and failure tests meet agreed SLOs.
- [ ] Migration, rollback/roll-forward and recovery rehearsed.
- [ ] Runbooks, dashboards, ownership and alert thresholds approved.

## 11 — Architecture Decision Record

### ADR-BE-007 — Hybrid data access with explicit transaction ownership

**Status:** Proposed. **Context:** Banking backend uses SQL Server 2022 and .NET 10. It needs aggregate behavior, efficient read projections, large imports and reliable payment posting without accidental cross-tenant access.

**Decision:** Default to EF Core for ordinary aggregate persistence and bounded projected queries. Use Dapper for SQL-centric read projections and stable procedure contracts where justified. Use SqlClient for streaming, bulk copy and provider-specific operations. Do not create a generic repository over every DbSet. Keep domain policies independent of EF; use application-owned ports where meaningful. Use a scoped nonpooled context for tenant-aware requests initially. Critical posting uses one transaction-owning procedure with durable idempotency, constrained tables and outbox. Adopt rowversion for appropriate mutable records. Require SQL plans and correctness tests for hot paths. Adopt compiled queries/models and pooling only with measured evidence and compatible model features.

**Alternatives:** EF-only (simpler dependency set but less ergonomic for specialized SQL/bulk); Dapper-only (explicit SQL but more aggregate mapping and unit-of-work code); SqlClient-only (maximum control but high boilerplate); universal repository (uniformity at cost of provider capabilities). None is universally fastest.

**Consequences:** Multiple adapters require shared security and transaction standards, contract tests and SQL expertise. Local financial atomicity is explicit. Migrations need one ownership path even with multiple providers. Provider-specific code lives at infrastructure boundaries. Benchmark evidence can justify revising choices.

**Decision verification:** Complete checklist, run integration and concurrency labs, compare equivalent read shapes, capture actual plans and p95/p99 under target load, verify tenant isolation and recovery. Review after workload or platform changes, major incidents or sustained SLO violations.

### Reusable ADR template

```text
ADR ID / title:
Status / date / owners:
Business invariants and access patterns:
Authorized tenancy and data ownership:
Options and trade-off weights:
Chosen mapper and transaction owner:
Isolation, concurrency and retry semantics:
Query shape, indexes and resource lifetime:
Security and migration implications:
Evidence (tests, actual plans, benchmark dataset):
Consequences and rejected alternatives:
Rollout, rollback/roll-forward and observability:
Review triggers and approvers:
```

## 12 — Official references and further reading

Microsoft Learn references used for platform-specific guidance (EF Core docs may describe newer versions; select EF Core 10 APIs and verify feature restrictions):

1. [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
2. [Advanced performance topics](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics)
3. [Single vs split queries](https://learn.microsoft.com/en-us/ef/core/querying/single-split-queries)
4. [Tracking vs no-tracking](https://learn.microsoft.com/en-us/ef/core/querying/tracking)
5. [ExecuteUpdate and ExecuteDelete](https://learn.microsoft.com/en-us/ef/core/saving/execute-insert-update-delete)
6. [Saving data](https://learn.microsoft.com/en-us/ef/core/saving/)
7. [Transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
8. [Concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
9. [Global query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
10. [EF Core metrics](https://learn.microsoft.com/en-us/ef/core/logging-events-diagnostics/metrics)
11. [SqlClient connection pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling)
12. [SqlBulkCopy](https://learn.microsoft.com/en-us/dotnet/api/microsoft.data.sqlclient.sqlbulkcopy)
13. [SqlClient introduction](https://learn.microsoft.com/en-us/sql/connect/ado-net/introduction-microsoft-data-sqlclient-namespace)
14. [SqlClient performance counters](https://learn.microsoft.com/en-us/sql/connect/ado-net/performance-counters)

Additional official reading (not individually live-verified during authoring):

15. [DbContext configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
16. [Change tracking](https://learn.microsoft.com/en-us/ef/core/change-tracking/)
17. [Change detection](https://learn.microsoft.com/en-us/ef/core/change-tracking/change-detection)
18. [Identity resolution](https://learn.microsoft.com/en-us/ef/core/change-tracking/identity-resolution)
19. [Loading related data](https://learn.microsoft.com/en-us/ef/core/querying/related-data/)
20. [SQL queries in EF Core](https://learn.microsoft.com/en-us/ef/core/querying/sql-queries)
21. [Connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
22. [Testing EF Core applications](https://learn.microsoft.com/en-us/ef/core/testing/)
23. [EF Core 10 changes](https://learn.microsoft.com/en-us/ef/core/what-is-new/ef-core-10.0/whatsnew)
24. [Actual execution plans](https://learn.microsoft.com/en-us/sql/relational-databases/performance/display-an-actual-execution-plan)
25. [SET STATISTICS IO](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-statistics-io-transact-sql)
26. [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
27. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
28. [Row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security)

Dapper is a third-party project: [official Dapper repository](https://github.com/DapperLib/Dapper). Pattern terminology (Repository, Data Mapper, Identity Map, Active Record and Unit of Work) is architectural vocabulary rather than a mandatory Microsoft framework API.

Handbook connections: Backend Guides 01–06 (architecture, DDD, SOLID, OO/FP, DI, API contracts); SQL Server Guides 02–04 (indexes, query optimization, transactions), 06–07 (error handling, security), 10–13 (integration, observability, DevOps, HA/DR). Guide 08 will deepen application transaction management, including execution strategies, transaction scopes, savepoints, distributed consistency and ambiguous commits.

**Authoring validation:** section numbering and Markdown fence balance checked. C# has not been compiled; SQL has not been executed; Mermaid has not been render-tested. Expected lab results and capacity models are analytical, not measurements. Local fixture authorization, production accounting, broker delivery, bulk batch idempotency and full CI infrastructure require additional implementation. Package patch versions must be approved and locked before deployment.
