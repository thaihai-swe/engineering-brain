# Backend Engineering Handbook — Guide 03: SOLID & Software Design Principles

**Status:** Educational reference / proposed engineering standard  
**Baseline:** .NET 10, C# 14, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility level 160).  
**Audience:** Backend engineers, architects, reviewers and coding agents.  
**Prerequisites:** [Guide 01 — Architecture](../../system-design/decision-guides/architecture-design-patterns-decision-guide.md), [Guide 02 — DDD](domain-driven-design-decision-guide.md).

> Design for demonstrated change and enforceable business invariants, not for the maximum number of abstractions. Examples are original educational code; they have not been compiled or executed in the authoring environment. Diagrams are Mermaid source, not render-tested. No benchmark results are claimed.

## 01 — Core principles and mental models

### 1.1 What constitutes good design?

A design is a set of decisions about responsibilities, dependencies, contracts and state. Evaluate it against the cost of a likely change, correctness under concurrency, operational visibility, and the cognitive effort of understanding a feature. A class count, interface count or test coverage percentage is not a design quality score.

| Principle | Meaning | Practical evidence |
|---|---|---|
| SRP | One coherent responsibility / reason to change, usually one actor or policy owner | Pricing changes do not require editing persistence or transport code |
| OCP | Extend a stable behavior through a deliberately chosen variation point | Add a fee policy without changing the transfer orchestrator |
| LSP | Subtypes preserve the observable behavioral contract of their base abstraction | Every store respects atomicity, cancellation and replay semantics |
| ISP | Clients depend on only the capabilities they need | Inquiry API cannot invoke ledger mutation through its dependency |
| DIP | High-level policy and implementation details depend on abstractions; abstractions are owned by policy | Application declares a posting port; SQL adapter implements it |
| DRY | One authoritative representation of a piece of knowledge | Monetary precision policy is explicit and consistently enforced |
| KISS | Prefer the simplest design meeting known requirements | A pure method rather than a rule-engine framework for a single formula |
| YAGNI | Do not implement speculative capabilities | No plugin registry until independent extensions are actually needed |
| Separation of concerns | Separate policies that evolve for different reasons | HTTP mapping, authorization, domain decision and storage are distinguishable |

SOLID originated as object-oriented design guidance, but its lessons also apply to module contracts and functional composition. It is not a mandate to use inheritance, interfaces for every class, or microservices. DRY applies to knowledge, not every similar line of code. Duplication of unrelated policies can be healthier than an incorrect shared abstraction. Defense-in-depth duplication (domain checks plus SQL constraints) is deliberate, not a DRY violation: separate enforcement boundaries protect the same explicitly documented invariant.

### 1.2 Cohesion and coupling

Cohesion measures whether responsibilities belong together. Functional cohesion (one coherent use case) is usually desirable; temporal cohesion (things done at startup) may be useful for orchestration but weak as a business model. Coupling includes compile-time references, runtime dependencies, shared schemas, semantic assumptions, temporal ordering, deployment coordination and operational failure propagation. An interface can reduce source coupling while preserving or increasing runtime coupling.

Measure change coupling with co-change history, affected modules per feature, cyclic dependencies, review lead time and incident blast radius. A high fan-out class warrants investigation, not automatic splitting. An abstraction should reduce the cost of change across an actual boundary.

### 1.3 Encapsulation, abstraction and information hiding

Encapsulation groups state and behavior and controls access. Abstraction exposes a meaningful model without irrelevant details. Information hiding keeps volatile implementation choices private. A private field with a public unrestricted setter is not sufficient to protect a business invariant. Prefer intention-revealing operations such as `Debit` over `SetBalance`.

Design by contract defines preconditions, postconditions, invariants and exceptional behavior. A precondition states what a caller must provide; a postcondition states what a successful operation guarantees; an invariant must hold whenever an object is observable in a valid state. Explicit exceptions, result types and tests make these contracts concrete. A database transaction extends the contract across process failures and concurrent writers. C# nullable annotations and `required` members do not replace runtime validation at trust boundaries.

## 02 — Architecture and internal mechanisms

### 2.1 Dependency direction and composition

```mermaid
flowchart TD
    API[ASP.NET Core delivery] --> APP[Application use cases]
    APP --> CORE[Domain policies]
    SQL[SQL Server adapter] --> APP
    API -. composition root .-> SQL
    SQL -. runtime I/O .-> DB[(SQL Server)]
```

Solid edges denote compile-time dependencies toward policy (the API also references infrastructure at the composition root). The use case calls the port at runtime; the concrete implementation is injected. Dependency injection is a construction technique, dependency inversion is a design rule, and inversion of control is the broader transfer of control to a framework or collaborator. Injecting a concrete SQL class directly may still violate DIP at a meaningful application boundary. Conversely, a pure local calculator need not have an interface just to satisfy a style rule.

### 2.2 SOLID in detail, with before-and-after examples

The following isolated snippets illustrate refactorings; the complete integrated lab is in Section 05. Before snippets are intentionally deficient, not production code.

#### Single Responsibility (SRP)

Before: a payment method calculates fees, formats a response, writes to SQL and emails a receipt. A change to the fee schedule, HTTP contract or email provider changes the same class. Worse, an email sent before commit can announce a failed payment.

```csharp
// Before: illustrative sketch
public sealed class PaymentProcessor
{
    public string Process(decimal amount)
    {
        var fee = amount * 0.01m;
        // SQL write, HTTP formatting and email would all be here.
        return $"Total: {amount + fee}";
    }
}
```

After: a calculator owns fee policy, the application handler coordinates a posting port, the SQL adapter owns persistence, and the API maps the result. Notification intent is written atomically to an outbox rather than sent from the domain.

```csharp
public static class FeeCalculator
{
    public static decimal Calculate(decimal amount) =>
        decimal.Round(amount * 0.01m, 2, MidpointRounding.ToEven);
}
```

One responsibility is not one method. A transfer handler can coordinate several steps because they belong to one use case. Splitting a cohesive operation into twelve pass-through classes increases navigation cost and may hide transaction boundaries.

#### Open–Closed (OCP)

Before: a switch on customer segment is edited whenever a new fee policy is introduced. If one finite classification is stable, the switch may actually be the simplest correct design. When independent variation is frequent, use a strategy:

```csharp
public interface IFeePolicy
{
    decimal Calculate(decimal amount);
}
public sealed class StandardFee : IFeePolicy
{
    public decimal Calculate(decimal amount) =>
        decimal.Round(amount * 0.01m, 2, MidpointRounding.ToEven);
}
public sealed class WaivedFee : IFeePolicy
{
    public decimal Calculate(decimal amount) => 0m;
}
public sealed class QuoteService(IFeePolicy policy)
{
    public decimal Total(decimal amount) => amount + policy.Calculate(amount);
}
```

Adding a strategy still requires composition and possibly configuration changes. OCP is relative to the chosen axis of change, not an absolute prohibition on editing existing code. Contract tests should enforce nonnegative fees, currency scale and any permitted maximum. Policy selection belongs to a trusted pricing decision, not arbitrary client input. Quote examples do not post fees in the transfer lab; a real fee requires corresponding journal entries and a versioned quote contract.

#### Liskov Substitution (LSP)

Before: a `ReadOnlyAccount : Account` overrides `Withdraw` to throw `NotSupportedException` for every otherwise valid debit. A consumer expecting a withdrawable account can no longer rely on the base contract. A subtype may not strengthen preconditions, weaken postconditions or violate invariants and permitted state transitions. Exception and cancellation contracts also matter. Merely compiling against an interface does not prove substitutability.

```csharp
public interface IAccountInquiry { decimal Balance { get; } }
public interface IDebitableAccount : IAccountInquiry
{
    bool TryDebit(decimal amount);
}
public sealed class ReadOnlyAccount(decimal balance) : IAccountInquiry
{
    public decimal Balance { get; } = balance;
}
```

A read-only implementation now promises only inquiry semantics. For `IDebitableAccount`, document that a valid positive debit either succeeds and reduces balance exactly once or returns false without mutation. Test all implementations with the same behavioral suite. Do not use a fake whose success ignores idempotency and then infer that production replay is safe.

#### Interface Segregation (ISP)

Before: `IBankService` exposes inquiry, posting, settlement, audit administration and deletion. Every consumer receives unrelated operations. After: segregate by client needs and trust boundaries.

```csharp
public interface IAccountReader
{
    Task<decimal?> FindBalanceAsync(int tenant, long account, CancellationToken ct);
}
public interface ITransferWriter
{
    Task<Guid> PostAsync(Guid requestId, CancellationToken ct);
}
```

These are illustrative signatures; the lab uses a fuller transfer contract. A narrow interface improves discoverability but is not an authorization boundary by itself. Enforce authorization in the application and permissions in SQL. Avoid one-method interfaces for every internal helper unless they provide a meaningful seam.

#### Dependency Inversion (DIP)

Before: `TransferHandler` creates `SqlConnection` and contains SQL commands. A change of persistence contract requires changing the application, and testing policy needs a database. After: the application owns an `ITransferStore` port with an atomic posting contract; the infrastructure implements it, and the API registers it using scoped DI. See the complete implementation in Section 05. The port expresses domain outcomes instead of returning `IQueryable`, `DbSet` or provider-specific exceptions. A generic repository over every table is not required: EF Core already provides change tracking and a unit-of-work-like context, and an application-specific port can express a stronger transaction contract.

### 2.3 Additional design principles

| Principle | Before | After | Limit |
|---|---|---|---|
| Composition over inheritance | PremiumAccount subclass adds fees and notification | Account behavior composed with fee policy | Inheritance remains useful for genuine behavioral subtypes |
| Law of Demeter | `payment.Customer.Profile.Contact.Email` | Ask an appropriate boundary for receipt destination | DTO traversal is not automatically a violation |
| Tell Don't Ask | Read balance, then externally set it | Ask account to debit, with invariant enforced atomically | Queries and reporting legitimately ask for information |
| Information hiding | Public mutable collection of journal entries | Private list, read-only snapshot, controlled posting methods | ORM mapping must preserve the boundary |
| KISS | Dynamic plugin loader for one fee rule | Pure function with explicit parameters | Complexity can be justified by actual variation |
| YAGNI | Abstract every database provider before first deployment | SQL Server-specific adapter behind one useful port | Plan for known residency, recovery and compatibility requirements |
| DRY | Three independent copies of fee rounding logic | One policy with tests; SQL stores exact accepted values | Do not conflate unrelated policies because they currently match |

A Law of Demeter example: `receiptService.SendTo(customerId, receipt)` can avoid exposing a customer's entire profile graph to the payment module. Do not replace it with a forwarding method at every object level just to reduce dots. Tell Don't Ask works when the owner can enforce the invariant; distributed read-then-write remains unsafe even with an elegant method name.

### 2.4 Functional core and imperative shell

```mermaid
flowchart LR
    Input[Validated command and explicit state] --> Pure[Pure decision function]
    Pure --> Result[Decision or rejection]
    Result --> Shell[Imperative shell]
    Shell --> Store[(Atomic persistence)]
    Shell --> Telemetry[Metrics and logs]
```

A pure function has no observable side effects and returns the same result for the same inputs. Pass time, exchange rates and configuration explicitly; do not fetch them inside the function. The shell loads state, invokes decisions, applies results under a concurrency contract and emits telemetry. A pure function cannot guarantee that the loaded balance is still current when a write occurs. The shell must use atomic conditional updates, optimistic concurrency or suitable locking.

```csharp
public static class DebitDecision
{
    public static decimal? Remaining(decimal balance, decimal amount) =>
        amount > 0m && amount <= balance && decimal.Round(amount, 2) == amount
            ? balance - amount : null;
}
```

This function assumes a valid stored balance, does not authorize a request and does not replace the database conditional update. Pure calculations are inexpensive to unit test and can support property-based tests. Avoid rewriting all domain objects as immutable copies if it complicates the aggregate's persistence or performance without benefits.

## 03 — Capability comparison matrices

| Technique | Change isolation | Runtime overhead | Best fit | Risk |
|---|---|---|---|---|
| Direct concrete method | Local | Minimal | Stable pure helper | Future change may require refactoring |
| Strategy interface | Policy variation | Small dispatch cost | Independent algorithms | Unnecessary interfaces |
| Delegate/function | Local variation | Small dispatch cost | Stateless behavior | Weak discoverability if overused |
| Decorator | Cross-cutting behavior | Added call depth | Telemetry or validated policy | Ordering, duplicate retries |
| Domain aggregate | Business invariant | Model and tracking cost | Rich lifecycle | Giant aggregate / contention |
| Transaction script | Use-case locality | Low | Simple CRUD / atomic SQL command | Growing procedural complexity |
| Adapter/port | External implementation | Mapping/I/O overhead | SQL, broker, external payment rail | Leaking vendor semantics |
| Inheritance | Behavioral subtype | Dispatch and hierarchy | True substitutable types | Fragile base classes |
| Separate service | Deployment boundary | Network, operational overhead | Independent ownership and scaling | Distributed failure and consistency |

| Quality attribute | Evidence | Countermeasure when poor |
|---|---|---|
| Modifiability | A fee policy change touches only expected owners | Extract real variation point |
| Testability | Pure policy tests need no infrastructure | Inject side-effect ports |
| Correctness | Concurrent transfers never overdraw or duplicate | Atomic SQL transaction and unique identity |
| Simplicity | New engineer traces one use case quickly | Inline speculative indirection |
| Performance | Latency percentiles, SQL reads, allocations | Profile before refactoring |
| Security | Unauthorized requests cannot reach posting | Enforced authorization and least privilege |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[New change request] --> B{Known invariant or variation?}
    B -->|No| C[Implement simplest correct feature]
    B -->|Yes| D{External side effect or volatile detail?}
    D -->|Yes| E[Define policy-owned port and adapter]
    D -->|No| F{Multiple independent algorithms?}
    F -->|Yes| G[Compose strategy or delegate]
    F -->|No| H[Encapsulate in cohesive domain method]
    C --> I[Verify contracts and costs]
    E --> I
    G --> I
    H --> I
```

Use a seam when there is a meaningful replacement boundary, independent change pressure, test isolation need, or security contract. Do not introduce an interface solely because an implementation is a class. Refactor when concrete evidence reveals divergent change reasons, duplicated domain knowledge, substitutability failures, or risky coupling. Favor reversible incremental decisions: characterize behavior, extract one seam, test equivalence, measure, then decide whether further abstraction is worthwhile.

```mermaid
flowchart TD
    A[Observed design problem] --> B{Behavior covered by tests?}
    B -->|No| C[Characterization tests]
    B -->|Yes| D[Identify change axis]
    C --> D
    D --> E[Small structural refactor]
    E --> F{Contracts and performance preserved?}
    F -->|No| G[Revert or correct]
    F -->|Yes| H[Review and merge]
```

Before accepting a design, record expected change scenarios, cost of an extra layer, dependency ownership, failure semantics and tests. A scorecard can weight correctness 40%, change locality 25%, simplicity 20%, and operability 15%; these weights are illustrative, not universal. A design that fails a mandatory financial invariant is rejected regardless of score.

## 05 — Practical implementation examples

### Lab A — Set up the solution

Use an isolated SQL Server 2022 Developer instance and .NET 10 SDK; never use production customer data. Commands below assume Bash or PowerShell in an empty working folder (environment-variable syntax differs). Pin an approved current EF Core 10 patch and NuGet lockfiles in a real repository; `10.0.0` is the reproducible API baseline here, not a recommendation to run an unpatched production version.

```bash
dotnet new sln -n SolidLab --format sln
dotnet new classlib -n Bank.Domain -f net10.0
dotnet new classlib -n Bank.Application -f net10.0
dotnet new classlib -n Bank.Infrastructure -f net10.0
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln SolidLab.sln add Bank.Domain Bank.Application Bank.Infrastructure Bank.Api Bank.Tests
dotnet add Bank.Application reference Bank.Domain
dotnet add Bank.Infrastructure reference Bank.Application Bank.Domain
dotnet add Bank.Api reference Bank.Application Bank.Infrastructure
dotnet add Bank.Tests reference Bank.Domain Bank.Application
dotnet add Bank.Infrastructure package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
```

Remove generated `Class1.cs` files and the default test if desired. The SQL script below is the schema authority for the lab, not EF migrations. Do not call `EnsureCreated` or `Migrate` against this manually managed schema.

### Lab B — Domain and application contracts

`Bank.Domain/Transfer.cs`:

```csharp
namespace Bank.Domain;

public sealed record Transfer
{
    public int TenantId { get; }
    public Guid RequestId { get; }
    public long SourceId { get; }
    public long DestinationId { get; }
    public decimal Amount { get; }

    public Transfer(int tenantId, Guid requestId, long sourceId,
        long destinationId, decimal amount)
    {
        if (tenantId <= 0 || requestId == Guid.Empty || sourceId <= 0 ||
            destinationId <= 0 || sourceId == destinationId)
            throw new ArgumentException("Invalid transfer identity");
        if (amount <= 0m || amount > 9999999999999999.99m ||
            decimal.Round(amount, 2) != amount)
            throw new ArgumentException("Invalid SGD amount");
        TenantId = tenantId;
        RequestId = requestId;
        SourceId = sourceId;
        DestinationId = destinationId;
        Amount = amount;
    }
}

public static class DebitDecision
{
    public static decimal? Remaining(decimal balance, decimal amount) =>
        amount > 0m && amount <= balance && decimal.Round(amount, 2) == amount
            ? balance - amount : null;
}
```

`Bank.Application/PostTransfer.cs`:

```csharp
using Bank.Domain;
namespace Bank.Application;

public enum PostStatus { Posted, Replayed, Rejected, PayloadConflict }
public sealed record PostResult(PostStatus Status, Guid RequestId);

// Contract: Posted and Replayed both denote an existing committed transfer.
// Rejected means no posting was made by this attempt.
// Infrastructure failure may have an unknown commit outcome; replay same ID.
public interface ITransferStore
{
    Task<PostResult> PostAsync(Transfer transfer, CancellationToken ct);
}
public sealed class PostTransfer(ITransferStore store)
{
    public Task<PostResult> ExecuteAsync(Transfer transfer, CancellationToken ct)
    {
        ArgumentNullException.ThrowIfNull(transfer);
        return store.PostAsync(transfer, ct);
    }
}
```

This deliberately thin handler is a policy-owned seam for a use case, not a claim every CRUD endpoint requires a handler. If no independent use-case behavior emerges, collapsing the handler into the endpoint composition is reasonable. Identity comes from the trusted shell; the record validates shape, not authorization. Single currency SGD is an explicit lab assumption. Production multi-currency accounts require per-currency accounting and FX rules.

### Lab C — SQL Server schema and atomic posting

Run once as a lab DBA. This is a simplified transfer subledger: opening balances are synthetic starting state, signed movements are not a complete general ledger or debit/credit classification. Accounts are immutable except for balance in this lab; no account deletion or alternate balance writer is supported.

```sql
CREATE DATABASE SolidDecisionLab;
GO
ALTER DATABASE SolidDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE SolidDecisionLab;
GO
CREATE SCHEMA bank;
GO
CREATE TABLE bank.Account (
 TenantId int NOT NULL, AccountId bigint NOT NULL,
 Balance decimal(18,2) NOT NULL CHECK (Balance >= 0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId)
);
CREATE TABLE bank.Transfer (
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId bigint NOT NULL, DestinationId bigint NOT NULL,
 Amount decimal(18,2) NOT NULL CHECK(Amount > 0),
 CONSTRAINT PK_Transfer PRIMARY KEY(TenantId,RequestId),
 CONSTRAINT CK_Distinct CHECK(SourceId <> DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES bank.Account,
 FOREIGN KEY(TenantId,DestinationId) REFERENCES bank.Account
);
CREATE TABLE bank.Posting (
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 LineNo tinyint NOT NULL CHECK(LineNo IN (1,2)),
 AccountId bigint NOT NULL, SignedAmount decimal(18,2) NOT NULL,
 CONSTRAINT PK_Posting PRIMARY KEY(TenantId,RequestId,LineNo),
 CONSTRAINT CK_PostingSign CHECK((LineNo=1 AND SignedAmount<0) OR
                               (LineNo=2 AND SignedAmount>0)),
 FOREIGN KEY(TenantId,RequestId) REFERENCES bank.Transfer,
 FOREIGN KEY(TenantId,AccountId) REFERENCES bank.Account
);
CREATE TABLE bank.Outbox (
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, Payload nvarchar(max) NOT NULL CHECK(ISJSON(Payload)=1),
 CreatedUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 CONSTRAINT UQ_Outbox_Request UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES bank.Transfer
);
INSERT bank.Account VALUES (1,10,1000),(1,20,500),(2,10,200),(2,20,100);
GO
CREATE OR ALTER PROCEDURE bank.PostTransfer
 @TenantId int, @RequestId uniqueidentifier, @SourceId bigint,
 @DestinationId bigint, @Amount decimal(18,2), @InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 IF @@TRANCOUNT <> 0 THROW 51000,'Procedure requires transaction ownership',1;
 IF @TenantId IS NULL OR @TenantId <= 0 OR @RequestId IS NULL
    OR @RequestId='00000000-0000-0000-0000-000000000000'
    OR @SourceId IS NULL OR @SourceId <= 0 OR @DestinationId IS NULL
    OR @DestinationId <= 0 OR @SourceId=@DestinationId
    OR @Amount IS NULL OR @Amount<=0
    THROW 51001,'Invalid transfer',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @OldSource bigint,@OldDestination bigint,@OldAmount decimal(18,2);
  SELECT @OldSource=SourceId,@OldDestination=DestinationId,@OldAmount=Amount
  FROM bank.Transfer WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @OldSource IS NOT NULL
  BEGIN
   COMMIT;
   SELECT CAST(CASE WHEN @OldSource=@SourceId AND @OldDestination=@DestinationId
                       AND @OldAmount=@Amount THEN 1 ELSE 3 END AS int) AS Status;
   RETURN;
  END;
  DECLARE @First bigint=CASE WHEN @SourceId<@DestinationId THEN @SourceId ELSE @DestinationId END;
  DECLARE @Second bigint=CASE WHEN @SourceId<@DestinationId THEN @DestinationId ELSE @SourceId END;
  DECLARE @B1 decimal(18,2),@B2 decimal(18,2);
  SELECT @B1=Balance FROM bank.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@First;
  SELECT @B2=Balance FROM bank.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@Second;
  IF @B1 IS NULL OR @B2 IS NULL
  BEGIN ROLLBACK; SELECT CAST(2 AS int) AS Status; RETURN; END;
  UPDATE bank.Account SET Balance=Balance-@Amount
    WHERE TenantId=@TenantId AND AccountId=@SourceId AND Balance>=@Amount;
  IF @@ROWCOUNT<>1
  BEGIN ROLLBACK; SELECT CAST(2 AS int) AS Status; RETURN; END;
  IF @InjectFailure=1 THROW 51002,'Injected lab failure after debit',1;
  UPDATE bank.Account SET Balance=Balance+@Amount
    WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51003,'Destination disappeared',1;
  INSERT bank.Transfer VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@Amount);
  INSERT bank.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@Amount),
                            (@TenantId,@RequestId,2,@DestinationId,@Amount);
  DECLARE @Payload nvarchar(max)=(SELECT @TenantId AS tenantId,@RequestId AS requestId,
      @SourceId AS sourceId,@DestinationId AS destinationId,@Amount AS amount
      FOR JSON PATH, WITHOUT_ARRAY_WRAPPER);
  INSERT bank.Outbox(EventId,TenantId,RequestId,EventType,Payload)
    VALUES(NEWID(),@TenantId,@RequestId,'TransferPosted.v1',@Payload);
  COMMIT;
  SELECT CAST(0 AS int) AS Status;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
```

Lock the request identity first, then account resources in deterministic order. This reduces, but does not eliminate, deadlocks (range locks, other operations, and index access paths can still conflict). The key-range lock protects absent request IDs, the PK is the final uniqueness guard. Overflow on credit causes rollback. The procedure accepts already quantized `decimal(18,2)`; SQL parameter conversion may round before procedure execution, so validate unrounded input at every authorized ingress (or use an explicitly wider staging parameter and check precision before conversion). The injected failure parameter is for lab use only and must be removed from the production procedure.

### Lab D — EF Core adapter and inquiry mapping

`Bank.Infrastructure/BankDb.cs`:

```csharp
using Microsoft.EntityFrameworkCore;
namespace Bank.Infrastructure;

public sealed class AccountRow
{
    public int TenantId { get; set; }
    public long AccountId { get; set; }
    public decimal Balance { get; set; }
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<AccountRow> Accounts => Set<AccountRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        b.Entity<AccountRow>(e =>
        {
            e.ToTable("Account", "bank");
            e.HasKey(x => new { x.TenantId, x.AccountId });
            e.Property(x => x.Balance).HasPrecision(18, 2);
        });
    }
}
```

`Bank.Infrastructure/SqlTransferStore.cs`:

```csharp
using System.Data;
using Bank.Application;
using Bank.Domain;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
namespace Bank.Infrastructure;

public sealed class SqlTransferStore(BankDb db) : ITransferStore
{
    public async Task<PostResult> PostAsync(Transfer t, CancellationToken ct)
    {
        // Do not wrap this call in an ambient/EF transaction: the proc owns it.
        await db.Database.OpenConnectionAsync(ct);
        try
        {
            await using var cmd = db.Database.GetDbConnection().CreateCommand();
            cmd.CommandType = CommandType.StoredProcedure;
            cmd.CommandText = "bank.PostTransfer";
            cmd.CommandTimeout = 15;
            cmd.Parameters.Add(new SqlParameter("@TenantId", SqlDbType.Int) { Value=t.TenantId });
            cmd.Parameters.Add(new SqlParameter("@RequestId", SqlDbType.UniqueIdentifier) { Value=t.RequestId });
            cmd.Parameters.Add(new SqlParameter("@SourceId", SqlDbType.BigInt) { Value=t.SourceId });
            cmd.Parameters.Add(new SqlParameter("@DestinationId", SqlDbType.BigInt) { Value=t.DestinationId });
            cmd.Parameters.Add(new SqlParameter("@Amount", SqlDbType.Decimal)
                { Precision=18, Scale=2, Value=t.Amount });
            var raw = await cmd.ExecuteScalarAsync(ct);
            if (raw is not int code || !Enum.IsDefined(typeof(PostStatus),code))
                throw new InvalidOperationException("Unexpected posting response");
            return new((PostStatus)code,t.RequestId);
        }
        finally { await db.Database.CloseConnectionAsync(); }
    }
}
```

This combines EF Core for read mapping and a narrow parameterized ADO.NET procedure call for financial writes; no ORM change tracker is used for posting. EF Core context is scoped and not thread-safe. Never run simultaneous operations on one context. No retry strategy is enabled: a canceled or timed-out call can have an ambiguous outcome, so the client must reconcile/replay the same request identity. Infrastructure exceptions propagate as failures, not fabricated business rejections.

### Lab E — ASP.NET Core composition root

`Bank.Api/Program.cs` (development-only lab; loopback binding and synthetic data are mandatory; no authentication is implemented):

```csharp
using Bank.Application;
using Bank.Domain;
using Bank.Infrastructure;
using Microsoft.EntityFrameworkCore;

var builder = WebApplication.CreateBuilder(args);
if (!builder.Environment.IsDevelopment())
    throw new InvalidOperationException("This unauthenticated lab is development only");
var cs = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Missing Bank connection string");
builder.Services.AddDbContext<BankDb>(o => o.UseSqlServer(cs));
builder.Services.AddScoped<ITransferStore,SqlTransferStore>();
builder.Services.AddScoped<PostTransfer>();
builder.Services.AddProblemDetails();
var app = builder.Build();
app.UseExceptionHandler();
app.MapPost("/transfers", async (TransferRequest r, PostTransfer handler,
    CancellationToken ct) =>
{
    Transfer transfer;
    try { transfer = new Transfer(1,r.RequestId,r.SourceId,r.DestinationId,r.Amount); }
    catch (ArgumentException) { return Results.BadRequest(new { error="Invalid transfer" }); }
    var result = await handler.ExecuteAsync(transfer,ct);
    return result.Status switch
    {
        PostStatus.Posted or PostStatus.Replayed => Results.Ok(result),
        PostStatus.Rejected => Results.Conflict(new { error="Transfer rejected" }),
        PostStatus.PayloadConflict => Results.Conflict(new { error="Request identity conflict" }),
        _ => Results.Problem(statusCode:500)
    };
});
app.MapGet("/accounts/{id:long}", async (long id, BankDb db, CancellationToken ct) =>
{
    var row = await db.Accounts.AsNoTracking().Where(a => a.TenantId==1 && a.AccountId==id)
        .Select(a => new { a.AccountId,a.Balance }).SingleOrDefaultAsync(ct);
    return row is null ? Results.NotFound() : Results.Ok(row);
});
app.Run();
public sealed record TransferRequest(Guid RequestId,long SourceId,long DestinationId,decimal Amount);
public partial class Program { }
```

The inquiry is intentionally a simple vertical slice using EF directly; a separate inquiry port would be appropriate if the application has independent read policies or several delivery adapters. For production replace fixed tenant 1 with a server-authorized tenant context and require authenticated account-level entitlements. Use a least-privilege database identity with execute rights on posting and a tenant-restricted inquiry API (not broad table read). Remove injection hooks, enforce TLS and secrets management. Never expose this development endpoint on a public interface.

Set `ConnectionStrings__Bank` using a local secret provider or environment variable; example connection string fields are `Server`, `Database=SolidDecisionLab`, `Encrypt=True`, authentication and certificate validation appropriate to the instance. Do not commit credentials. Then:

```bash
ASPNETCORE_ENVIRONMENT=Development dotnet run --project Bank.Api --no-launch-profile --urls http://127.0.0.1:5080
```

```bash
curl -X POST http://127.0.0.1:5080/transfers -H 'Content-Type: application/json' -d '{"requestId":"10000000-0000-0000-0000-000000000001","sourceId":10,"destinationId":20,"amount":125.00}'
curl http://127.0.0.1:5080/accounts/10
```

Expected first call: status 0 (Posted), source 875 and destination 625. Exact replay: status 1, balances unchanged; same ID with different amount: 409. Status enum is serialized numerically by default in this example; an explicit versioned external response contract is preferable for production.

### Lab F — Unit tests and contract tests

`Bank.Tests/DomainTests.cs`:

```csharp
using Bank.Domain;
using Bank.Application;
using Xunit;
namespace Bank.Tests;

public sealed class DomainTests
{
    [Fact] public void SameAccountRejected() => Assert.Throws<ArgumentException>(() =>
        new Transfer(1,Guid.NewGuid(),10,10,25m));
    [Fact] public void FractionalCentRejected() => Assert.Throws<ArgumentException>(() =>
        new Transfer(1,Guid.NewGuid(),10,20,1.001m));
    [Theory]
    [InlineData(100,25,75)]
    [InlineData(100,100,0)]
    public void PureDebit(int balance,int amount,int expected) =>
        Assert.Equal<decimal?>((decimal)expected, DebitDecision.Remaining(balance,amount));
    [Fact] public void OverdrawRejected() => Assert.Null(DebitDecision.Remaining(10m,11m));
    [Fact] public async Task HandlerPreservesRequestIdentity()
    {
        var t = new Transfer(1,Guid.NewGuid(),10,20,25m);
        var fake = new RecordingStore();
        var r = await new PostTransfer(fake).ExecuteAsync(t,CancellationToken.None);
        Assert.Same(t,fake.Seen);
        Assert.Equal(t.RequestId,r.RequestId);
    }
    private sealed class RecordingStore : ITransferStore
    {
        public Transfer? Seen { get; private set; }
        public Task<PostResult> PostAsync(Transfer t,CancellationToken ct)
        {
            ct.ThrowIfCancellationRequested(); Seen=t;
            return Task.FromResult(new PostResult(PostStatus.Posted,t.RequestId));
        }
    }
}
```

The recording double tests delegation only; it is not a substitute for SQL behavioral tests. An LSP contract suite for actual stores should exercise exact replay, conflicting payload, invalid identity, rejection without side effects, cancellation before dispatch, ambiguous commit, competing debits and balanced postings. Test cancellation after dispatch as an unknown outcome, not a guaranteed rollback.

### Lab G — Architecture enforcement

`Bank.Tests/ArchitectureTests.cs`:

```csharp
using Bank.Domain;
using Bank.Application;
using Xunit;
namespace Bank.Tests;
public sealed class ArchitectureTests
{
    [Fact] public void DomainDoesNotReferenceOuterLayers()
    {
        var refs = typeof(Transfer).Assembly.GetReferencedAssemblies();
        Assert.DoesNotContain(refs,a => a.Name is not null &&
            (a.Name.StartsWith("Bank.Application",StringComparison.Ordinal) ||
             a.Name.StartsWith("Bank.Infrastructure",StringComparison.Ordinal) ||
             a.Name.StartsWith("Bank.Api",StringComparison.Ordinal) ||
             a.Name.StartsWith("Microsoft.EntityFrameworkCore",StringComparison.Ordinal) ||
             a.Name.StartsWith("Microsoft.AspNetCore",StringComparison.Ordinal) ||
             a.Name.StartsWith("Microsoft.Data.SqlClient",StringComparison.Ordinal)));
    }
    [Fact] public void ApplicationDoesNotReferenceInfrastructure()
    {
        Assert.DoesNotContain(typeof(PostTransfer).Assembly.GetReferencedAssemblies(),
            a => a.Name is not null && (a.Name.StartsWith("Bank.Infrastructure",StringComparison.Ordinal)
              || a.Name.StartsWith("Bank.Api",StringComparison.Ordinal)));
    }
}
```

Run `dotnet test SolidLab.sln`. Assembly reference tests cover emitted direct references, not unused project references, reflective loading, namespace-level boundaries or SQL dependencies. Complement with MSBuild project-reference graph allowlists, package allowlists, code review and database permission tests. Avoid arbitrary thresholds for number of classes or methods.

### Lab H — SQL failure injection and reconciliation

Run after the first HTTP transfer on a fresh lab, without other writers:

```sql
USE SolidDecisionLab;
DECLARE @r uniqueidentifier='10000000-0000-0000-0000-000000000002';
BEGIN TRY
 EXEC bank.PostTransfer 1,@r,10,20,10,1;
 THROW 51999,'Expected injected error',1;
END TRY
BEGIN CATCH
 IF ERROR_NUMBER()<>51002 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM bank.Transfer WHERE TenantId=1 AND RequestId=@r)
 THROW 51901,'Unexpected transfer',1;
IF EXISTS(SELECT 1 FROM bank.Outbox WHERE TenantId=1 AND RequestId=@r)
 THROW 51902,'Unexpected outbox',1;
IF EXISTS(SELECT 1 FROM bank.Posting WHERE TenantId=1 AND RequestId=@r)
 THROW 51903,'Unexpected posting',1;
IF (SELECT Balance FROM bank.Account WHERE TenantId=1 AND AccountId=10)<>875
 OR (SELECT Balance FROM bank.Account WHERE TenantId=1 AND AccountId=20)<>625
 THROW 51904,'Balance changed',1;
IF @@TRANCOUNT<>0 THROW 51905,'Transaction leaked',1;
```

Reconciliation is more than a zero sum: verify journal completeness, posting-account identity, sign and magnitude, outbox presence and expected balance for each account.

```sql
SELECT t.TenantId,t.RequestId
FROM bank.Transfer t LEFT JOIN bank.Posting p
 ON p.TenantId=t.TenantId AND p.RequestId=t.RequestId
GROUP BY t.TenantId,t.RequestId,t.SourceId,t.DestinationId,t.Amount
HAVING COUNT(p.LineNo)<>2 OR SUM(p.SignedAmount)<>0
 OR SUM(CASE WHEN p.LineNo=1 AND p.AccountId=t.SourceId AND p.SignedAmount=-t.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.LineNo=2 AND p.AccountId=t.DestinationId AND p.SignedAmount=t.Amount THEN 1 ELSE 0 END)<>1;
SELECT t.TenantId,t.RequestId FROM bank.Transfer t
LEFT JOIN bank.Outbox o ON o.TenantId=t.TenantId AND o.RequestId=t.RequestId
WHERE o.EventId IS NULL;
```

Expected empty result sets. A separate control-total check must compare opening balance plus signed movements per account to current balances; production needs durable opening balances and accounting period controls.

### Lab I — Concurrency and substitutability

Use two SSMS sessions against the lab with no unrelated writers. Tenant 2 starts with account 10 balance 200. In each session execute one of the following commands at approximately the same time (distinct IDs). Both debit 150 from the same account; exactly one should commit and the other reject, or a transient deadlock may require replay with the original ID. Do not issue a new identity after an ambiguous failure.

```sql
-- Session A
EXEC bank.PostTransfer 2,'20000000-0000-0000-0000-000000000001',10,20,150;
-- Session B (separate connection)
EXEC bank.PostTransfer 2,'20000000-0000-0000-0000-000000000002',10,20,150;
```

After successful completion/reconciliation, balances 50 and 250; one journal and one outbox event for the two identities. Replay the winning ID in both sessions: no additional debit. This is not a deterministic deadlock reproduction; use a barrier in a test harness for stronger overlap guarantees. Capture errors 1205, timeout and request correlation. Repeat on fresh databases for controlled benchmarking.

### Lab J — Refactoring and benchmarking exercise

Implement the fee strategies from Section 02 in a separate pure test project or namespace, write shared contract tests for positive inputs and accepted rounding, then replace the strategy with a switch for a workload with only one stable policy. Compare change sets for adding a negotiated fee schedule. Measure release build allocations and timing with warmup and repeated runs; include SQL elapsed time separately for the transfer workflow. Do not infer that nanosecond dispatch savings justify risking database correctness.

Use the following worksheet, keeping results blank until measured:

| Variant | p50/p95 latency | allocations/request | SQL logical reads | failed invariant checks | change files |
|---|---|---|---|---|---|
| Baseline | TBD | TBD | TBD | TBD | TBD |
| Refactored | TBD | TBD | TBD | TBD | TBD |

Cleanup only on the isolated instance after stopping the API and closing lab connections: `DROP DATABASE SolidDecisionLab;` (requires permissions, irreversible). Preserve test evidence first.

## 06 — Enterprise scenarios

### 6.1 Banking architecture and responsibilities

```mermaid
sequenceDiagram
    participant C as Client
    participant A as API
    participant U as Application use case
    participant S as SQL posting adapter
    participant D as SQL Server
    C->>A: Transfer with stable request ID
    A->>U: Authorized validated command
    U->>S: Post atomically
    S->>D: Execute stored procedure
    Note over D: Balances + postings + request + outbox
    D-->>S: Commit outcome
    S-->>U: Domain result
    U-->>A: Result
    A-->>C: HTTP response
```

The lab demonstrates the center of this flow, not its full security or messaging infrastructure. The production relay publishes only committed events; a consumer uses a transactional inbox. Duplicate network delivery is expected. Financially significant external calls require durable outcome resolution before retry or compensation.

| Scenario | Design approach | Invariant / evidence |
|---|---|---|
| Payment pricing | Composed fee strategy, versioned quote | Exact precision; charged amount equals accepted quote |
| Ledger posting | Cohesive SQL transaction behind posting port | Balanced signed movements, no overdraft or duplicate |
| Account inquiry | Narrow query slice, read-only projection | Authorized tenant and account, declared freshness |
| External clearing | Anti-corruption adapter and durable workflow | External outcome correlated to request |
| Settlement | Pure eligibility policy plus durable orchestration | Cutoff and batch totals reconciled |
| Compliance | Independent maker-checker policy | No self-approval; immutable evidence |
| FX | Explicit rate, currency pair, rounding and rate timestamp | Per-currency balanced accounting, gain/loss recorded |
| Customer notification | Outbox consumer, versioned templates | No false notification of rolled-back payment |

### 6.2 Project and module ownership

Organize by capability where changes are feature-local and keep framework-specific adapters at module boundaries. The lab uses projects for dependency enforcement and namespaces for features. Do not share EF entities across Payments, Ledger and Settlement simply because all use SQL Server. A shared kernel must be small, jointly governed and stable. Prefer published contracts for independent teams. A single modular process can retain local transactions until service extraction is supported by independent scaling or ownership evidence.

## 07 — Performance, security and operations

### 7.1 Performance trade-offs

Interface dispatch is usually insignificant relative to network I/O; measure rather than assume. Extra abstraction can introduce redundant materialization, multiple SQL queries, serialization, tracking or allocations. Keep an atomic financial transaction in one database roundtrip when suitable. Use `AsNoTracking` for read-only projections, parameterized SQL, targeted indexes and actual plans. Avoid generic repositories that hide N+1 queries or force loading entire aggregates for read views.

Capacity example: at 500 transfers/s, each producing two postings and one outbox row, the system creates 1,000 postings/s and 500 events/s. If measured mean end-to-end latency is 40 ms, Little's law gives about 20 in-flight requests at steady state (500 × 0.04); this is not a connection pool sizing guarantee. Test bursts, contention, transaction log throughput, replication lag and recovery. At 600 events/s consumer capacity with 500 events/s ingress, 60,000 queued events take about 600 seconds to drain under constant rates.

### 7.2 Security and observability

| Concern | Engineering control |
|---|---|
| Authorization | Server-validated identity and account entitlement per operation |
| Tenant separation | Composite keys, tenant-filtered reads, evaluated RLS, negative tests |
| Secrets | Managed identity where supported or approved secret store; rotate credentials |
| SQL permissions | Restrict posting to approved procedure, deny broad mutation capabilities through role design |
| Sensitive data | Avoid account details and payloads in logs, protect audit evidence |
| Tracing | Correlation ID and stable business request ID, avoid high-cardinality metric labels |
| Metrics | Request latency, rejected vs failed, deadlocks, outbox age, reconciliation defects |
| Availability | Tested failover, backup restore, ambiguous commit reconciliation |

A trace ID is not an idempotency key. Cancellation is cooperative; canceled HTTP requests may leave durable outcomes. Bound retries at one owner, classify transient errors, use jitter and an overall deadline. On uncertain commit outcomes reconcile or replay the same stable business key. Never apply automatic retries around arbitrary external side effects. Use safe schema evolution and restore tests from SQL Server Handbook Guides 12 and 13.

### 7.3 Operational runbooks

| Trigger | Collect evidence | Mitigate | Verify |
|---|---|---|---|
| Duplicate request reports | Request ID, payload equality, journal and outbox | Reconcile, disable unsafe retry path | No duplicate effects |
| Negative balance or imbalance | Account and posting history, authorized writer activity | Fence affected writes, incident escalation | Per-account and journal reconciliation |
| SQL latency | Query Store, waits, plans, connection pool | Reversible targeted mitigation | Latency and correctness |
| Unexpected dependency | Build graph, architectural test | Reject merge or approved exception | Graph restored |
| Fee mismatch | Policy version and accepted quote | Stop affected pricing rollout | Exact recalculation and remediation |
| Outbox backlog | Oldest event age, retry count, broker status | Recover relay, preserve event identities | Inbox dedup and control totals |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred alternative |
|---|---|---|
| God service | Divergent change reasons | Cohesive use cases and owned policies |
| One interface per class | Navigation and mock overhead | Meaningful boundaries only |
| Generic repository everywhere | Lost query semantics | Purpose-specific ports and EF queries |
| Speculative plugin framework | Unneeded complexity | Direct strategy when variation appears |
| Fat controller | Transport mixed with business rules | Delegate complex use cases |
| Empty pass-through layers | Indirection without policy | Collapse redundant layers |
| Inheritance for code reuse | Fragile behavioral contracts | Composition |
| Subtype throws for valid base operation | LSP failure | Narrow capability interface |
| Leaking IQueryable across domain | Persistence semantics leak | Explicit query contract |
| Service locator | Hidden dependencies | Constructor injection |
| Scoped context in singleton | Lifetime and concurrency bugs | Scope per operation |
| Public balance setter | Invariant bypass | Controlled atomic command |
| Read then write without concurrency | Lost update | Conditional update or version checks |
| Domain calls external broker | Uncommitted event exposure | Transactional outbox |
| Retrying with new request identity | Duplicate posting | Stable request ID |
| Catch all and return rejection | Unknown commit misclassified | Preserve infrastructure failure |
| Shared domain object across services | Coupled evolution | Versioned interchange contract |
| DRY across unrelated policies | False abstraction | Separate policies until shared knowledge proven |
| Excessive Demeter forwarding | Boilerplate | Meaningful ownership boundary |
| Pure core reads wall clock | Nondeterministic tests | Explicit time input |
| Fake database proves SQL semantics | False confidence | Real SQL Server integration tests |
| Coverage as quality proxy | Missed invariants | Behavior and mutation-oriented tests |
| Application startup schema changes | Deployment races and excess privilege | Controlled migrations |
| Premature microservices | Distributed failure complexity | Modular monolith first when appropriate |
| Architecture metrics as hard quotas | Gaming and overengineering | Review evidence and exceptions |
| SQL constraint as only validation | Poor errors and rounding surprises | Domain validation plus SQL guardrails |
| Overly broad permission for a narrow port | Unauthorized operations | Independent database role checks |
| Unversioned fee rule | Irreproducible quote | Versioned policy and recorded inputs |

## 09 — Testing and validation

### 9.1 Test portfolio

| Test | Scope | Expected evidence |
|---|---|---|
| Pure debit exact balance | Unit | Zero remaining |
| Negative or fractional-cent amount | Unit | Rejected |
| Same account | Unit | Rejected |
| Policy strategy contract | Unit | All strategies meet documented fee bounds |
| Handler delegation | Unit | Stable request identity preserved |
| Dependency graph | Architecture | No forbidden references |
| Real SQL schema | Integration | Expected keys, constraints and data types |
| Successful transfer | Integration | Exact balances, two postings, one outbox |
| Identical replay | Integration | Same outcome; no extra effect |
| Conflicting payload | Integration | Conflict; original unchanged |
| Missing account | Integration | No mutation |
| Insufficient funds | Integration | No mutation |
| Injected debit failure | Integration | Full rollback |
| Credit overflow | Integration | Full rollback |
| Concurrent debits | Concurrency | No overdraft; reconcile transient errors |
| Concurrent identical IDs | Concurrency | At most one committed effect |
| Lost response after commit | Fault injection | Same ID resolves committed result |
| Tenant mismatch | Security | No cross-tenant access |
| Unauthenticated access | Security | Production API rejects |
| Forbidden SQL mutation | Security | Runtime identity cannot directly mutate |
| Cancellation before dispatch | Contract | No call or effect |
| Cancellation after dispatch | Recovery | Outcome reconciled, not assumed |
| Broker unavailable | Integration | Outbox survives; relay recovers |
| Projection duplicate | Integration | Inbox prevents repeated local effect |
| Schema expand/contract | Compatibility | Old and new app contracts verified |
| Restore and replay | Recovery | Exact reconciliation after restore |
| Load test | Performance | SLO and resource budgets verified |
| Refactoring equivalence | Regression | Intended behavior unchanged |

Use a real SQL Server test database for provider semantics; SQLite and EF InMemory cannot establish SQL Server locking, procedure, transaction or collation behavior. Run isolated databases per parallel test group or serialize tests that mutate the same fixture. Use integration fixtures with `WebApplicationFactory` and a real database, replacing connection configuration before host construction. The local lab host must be Development; production authentication tests require the production implementation, not the lab.

### 9.2 Refactoring acceptance contract

Capture existing behavior and known defects separately. Change behavior in a distinct reviewed change when feasible. Compare outputs, persisted state, error contracts and observable side effects. Use deterministic test inputs and controlled fault injection; a test that merely verifies mocks were called in a certain order is insufficient to prove financial integrity. Confirm the design improves actual change locality without materially degrading latency or operability.

Illustrative gates: zero reconciliation discrepancies; zero cross-tenant reads; no forbidden dependency edges; no unexplained p95 latency increase above an agreed tolerance; all critical-path integration and recovery tests pass. Set numeric latency, CPU and recovery targets with workload owners before measuring, not afterward. Never trade financial correctness for latency.

## 10 — Production readiness checklist

- [ ] Business vocabulary, invariants and ownership documented.
- [ ] Responsibilities align with actual change reasons.
- [ ] Extension seams justified by known requirements.
- [ ] Behavioral contracts include errors, cancellation and idempotency.
- [ ] Substitutable implementations pass common contract tests.
- [ ] Interfaces reflect consumer needs, not accidental implementation shape.
- [ ] Application owns meaningful outbound ports.
- [ ] Project and package dependency graph enforced in CI.
- [ ] No speculative abstractions or unnecessary pass-through layers.
- [ ] Monetary scale, currency and rounding explicitly validated.
- [ ] Financial writes atomic and duplicate-safe.
- [ ] SQL transaction owner and failure behavior explicit.
- [ ] Concurrent writers tested against real SQL Server.
- [ ] Tenant and account authorization enforced at trust boundaries.
- [ ] Database runtime identity has least privilege.
- [ ] Production authentication and TLS enabled; development endpoint removed.
- [ ] Secrets excluded from source, logs and artifacts.
- [ ] Fault injection parameters removed from production interfaces.
- [ ] External publication occurs only for committed events.
- [ ] Durable inbox, relay leases and replay procedures tested.
- [ ] Unknown commit outcomes have a reconciliation runbook.
- [ ] Cancellation and retries have bounded end-to-end budgets.
- [ ] Operational metrics and safe traces established.
- [ ] Performance baselines captured on representative data.
- [ ] Versioned deployment artifacts and compatible schema migration tested.
- [ ] Independent backup and restore tests include business reconciliation.
- [ ] Architecture exceptions documented with owners and expiry.
- [ ] Approved SDK and package patches pinned and scanned.
- [ ] Production release reviewed with owners and rollback/roll-forward plan.

## 11 — Architecture Decision Record

### ADR-BE-003 — Selective SOLID, explicit contracts and functional policy core

**Status:** Proposed. **Context:** The banking modular monolith has a complex financial posting path, simple inquiry paths and evolving fee policies. It needs testability, local ACID consistency and clear ownership without speculative framework complexity.

**Decision:** Use a small domain and policy core with value validation, pure calculations where practical, application-owned ports for external or transactional behavior, scoped infrastructure adapters and feature-oriented orchestration. Keep a single atomic SQL posting command with idempotent request identity and transactional outbox. Allow straightforward direct EF read slices when no independent domain behavior warrants abstraction. Use composition for varying policy, not inheritance for reuse. Enforce dependency rules and behavioral contracts in CI.

**Alternatives:** (1) direct controller-to-SQL for all features — simplest initially but mixes complex financial policy and delivery; (2) interface and generic repository for every entity — uniform but hides transactional semantics and increases ceremony; (3) independently deployed services immediately — potential independent scale but unjustified distributed consistency overhead; (4) selected approach — moderate complexity with clear boundaries.

**Consequences:** More deliberate mapping and contract tests at meaningful seams; fewer unnecessary abstractions in simple reads. SQL Server-specific behavior is explicit in an adapter, not falsely hidden. Some invariants deliberately enforced in both application and database. Production security and delivery infrastructure are additional required work.

**Verification:** Run Section 09 tests, review dependency graph, demonstrate a fee policy change without editing posting orchestration, verify exact financial outcomes and measure latency. Record evidence before acceptance.

**Revisit triggers:** Independent release ownership, recurring changes across supposedly separate modules, contention beyond tested SLOs, new payment rails, multi-currency rules, or recovery requirements not met by the current design. Owner: proposed backend architecture team; actual ownership and review date must be assigned by the adopting organization.

### Reusable ADR template

```markdown
# ADR-ID — Decision title
Status: Proposed | Accepted | Superseded
Context and business invariant:
Drivers and measurable acceptance criteria:
Alternatives and trade-offs:
Chosen design and dependency direction:
Failure and security contract:
Consequences and operational cost:
Implementation and compatibility plan:
Verification evidence:
Owner, review date and revisit triggers:
```

## 12 — Official references and further reading

Microsoft documentation informs dependency inversion, architecture, DI, EF Core concurrency and transactions, and real-database testing. The SOLID examples and proposed decisions in this guide are original explanations rather than quoted documentation. First group located during research; second group is additional official reading, not individually live-verified in this authoring pass.

### Research references

1. [Architectural principles — .NET](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/architectural-principles)
2. [Common web application architectures](https://learn.microsoft.com/en-us/dotnet/standard/modern-web-apps-azure-architecture/common-web-application-architectures)
3. [Developing ASP.NET Core MVC apps](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/develop-asp-net-core-mvc-apps)
4. [Dependency injection in ASP.NET Core 10](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/dependency-injection?view=aspnetcore-10.0)
5. [Dependency injection guidelines](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection-guidelines)
6. [EF Core 10 features](https://learn.microsoft.com/en-us/ef/core/what-is-new/ef-core-10.0/whatsnew)
7. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/modeling/concurrency)
8. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
9. [DbContext lifetime](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
10. [Choosing a testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/choosing-a-testing-strategy)
11. [EF Core overview](https://learn.microsoft.com/en-us/ef/core/)
12. [ASP.NET Core fundamentals](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/?view=aspnetcore-10.0)

### Additional official reading

13. [C# 14 features](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14)
14. [C# records](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/records)
15. [Unit testing best practices](https://learn.microsoft.com/en-us/dotnet/core/testing/unit-testing-best-practices)
16. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
17. [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
18. [SET XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql)
19. [ASP.NET Core error handling](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling?view=aspnetcore-10.0)
20. [Safe storage of app secrets](https://learn.microsoft.com/en-us/aspnet/core/security/app-secrets?view=aspnetcore-10.0)

Related handbook: [Transactions and concurrency](../../databases/sql-server/transactions-isolation-concurrency-decision-guide.md), [Error handling](../../databases/sql-server/error-handling-transaction-management-decision-guide.md), [Security](../../databases/sql-server/database-security-access-control-decision-guide.md), [Integration](../../databases/sql-server/database-integration-patterns-decision-guide.md), [Enterprise architecture](../../databases/sql-server/enterprise-database-architecture-decision-guide.md).

**Next guide:** Backend Object-Oriented & Functional Design Decision Guide — composition, polymorphism, immutable values, algebraic modeling, higher-order functions, pure transformations and pragmatic hybrid designs.
