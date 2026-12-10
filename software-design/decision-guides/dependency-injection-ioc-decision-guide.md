# Backend Dependency Injection & Inversion of Control Decision Guide

**Backend Engineering Handbook · Phase 02 · Guide 05**  
Baseline: C# 14 / .NET 10 / ASP.NET Core 10 / EF Core 10 / SQL Server 2022 (compatibility 160).  
Status: proposed engineering standard; examples are educational and not runtime-verified.

Related guides: [Architecture](../../system-design/decision-guides/architecture-design-patterns-decision-guide.md), [DDD](domain-driven-design-decision-guide.md), [SOLID](solid-software-design-principles-decision-guide.md), [OO/FP](object-oriented-functional-design-decision-guide.md), [SQL transactions](../../databases/sql-server/transactions-isolation-concurrency-decision-guide.md), [SQL integration](../../databases/sql-server/database-integration-patterns-decision-guide.md).

## 01. Core principles and mental models

Dependency injection (DI) supplies collaborators from outside a component. Inversion of control (IoC) is the broader transfer of control to another component/framework; an ASP.NET Core host invokes handlers, for example. Dependency inversion (DIP) concerns source-code direction: high-level policy owns meaningful abstractions and details implement them. A container is optional for DI and does not enforce DIP automatically. A domain object can use an ordinary constructor with no container at all.

### Before and after

```csharp
// Before: application policy knows concrete infrastructure and construction.
public sealed class BadInquiry
{
    public string Read() => new SqlInquiry().Read();
}
public sealed class SqlInquiry { public string Read() => "example"; }

// After: application owns the capability; composition root selects the detail.
public interface IInquiry { string Read(); }
public sealed class InquiryHandler(IInquiry inquiry)
{
    public string Handle() => inquiry.Read();
}
public sealed class SqlInquiryAdapter : IInquiry
{
    public string Read() => "example"; // Replace with the real SQL adapter.
}
```

```mermaid
flowchart LR
  API[Delivery and composition] --> APP[Application policy]
  APP --> PORT[Application-owned port]
  SQL[SQL infrastructure] --> PORT
  API --> SQL
```

Arrows denote compile-time dependencies. Runtime calls travel from the handler through the port to the adapter. Domain classes should not reference the container, HTTP, EF Core or configuration providers. Use concrete types for stable local behavior; introduce a port where an external boundary or real variation exists. An interface for every class adds navigation and maintenance cost without necessarily reducing coupling.

### Injection styles

```csharp
public interface IClock { DateTimeOffset Now { get; } }
public sealed class SystemClock : IClock
{
    public DateTimeOffset Now => DateTimeOffset.UtcNow;
}
public sealed class QuoteService(IClock clock) // Required constructor dependency
{
    public DateTimeOffset QuoteTime() => clock.Now;
}
public sealed class BatchFormatter
{
    public string Format(decimal value, IFormatProvider culture) =>
        value.ToString("F2", culture); // Per-call dependency
}
public sealed class OptionalReporter
{
    public Action<string> Report { get; init; } = _ => { }; // Optional property
    public void Run() => Report("completed");
}
```

Constructor injection exposes required dependencies and prevents partially initialized services. Method injection is useful when a dependency varies per invocation, including middleware. Property injection is appropriate only for genuinely optional behavior or framework-managed activation with explicit guarantees. The built-in .NET container does not automatically populate arbitrary service properties. Prefer immutable dependencies; a primary constructor parameter is not automatically a public property. Do not allow mutable dependencies to change midway through a financial operation.

## 02. Architecture and internal mechanisms

### Composition root and graph resolution

`IServiceCollection` stores descriptors (service type, implementation type/factory/instance, lifetime and optional key). Building the host creates the provider. Resolution selects a descriptor, determines an applicable public constructor, resolves its dependencies, and caches instances according to lifetime. The default container chooses the applicable constructor with the most resolvable parameters; ambiguous constructors can fail. Prefer one public injection constructor. Registration is not instantiation: services are generally constructed on demand. A singleton factory is invoked once per registration/provider when first resolved; the resulting object must support its concurrent callers.

```mermaid
flowchart TD
  R[Registration descriptors] --> P[Root provider]
  P --> S[Singleton cache]
  P --> A[Request scope A]
  P --> B[Request scope B]
  A --> CA[Scoped context A]
  B --> CB[Scoped context B]
  A --> TA[Transient instance 1]
  A --> TB[Transient instance 2]
  B --> TC[Transient instance 3]
  A --> S
  B --> S
```

A scope is an ownership and disposal boundary, not a transaction, thread, tenant or security boundary. ASP.NET Core creates a scope for a request; workers must create scopes explicitly. Separate scopes do not inherit scoped instances from one another. A singleton is per provider, not per machine or fleet. Transients are newly constructed for each resolution, not necessarily for each method invocation; a transient held by a long-lived consumer remains alive with that consumer.

### Lifetimes and captive dependencies

```mermaid
flowchart LR
  S[Singleton worker] -->|Incorrect capture| C[Scoped DbContext]
  W[Singleton worker corrected] --> F[IServiceScopeFactory]
  F --> U[Scope per work item]
  U --> H[Scoped handler]
  H --> D[Scoped DbContext]
```

A captive dependency is a shorter-lived service retained by a longer-lived consumer. A singleton capturing a scoped dependency is invalid; disabling validation can accidentally retain request state until shutdown. Singleton capture of a transient is legal but may violate intended freshness, disposal or thread safety. A scoped handler using a singleton is normal if the singleton is thread-safe and does not store request state. A scoped service is not automatically safe for parallel operations. Never share a DbContext across parallel tasks.

### Disposal and ownership

The container disposes disposable objects it creates at scope or provider disposal; consumers must not dispose injected services themselves. An externally supplied singleton instance registered with `AddSingleton(instance)` remains caller-owned. Factory-created DbContexts returned by `IDbContextFactory` are caller-owned. Transient disposables resolved by a scope are tracked until scope disposal; repeatedly resolving them from the root can retain memory/resources for the application's life. Prefer `await using` with `CreateAsyncScope()` for async-only disposable dependencies. Do not start fire-and-forget work that captures a request-scoped service. Pass immutable identifiers into a durable queue, then create a new scope in the worker.

```csharp
await using var scope = provider.CreateAsyncScope();
var handler = scope.ServiceProvider.GetRequiredService<InquiryHandler>();
// Complete work before scope disposal. Resolution belongs at a boundary.
```

This snippet assumes a registered handler. Do not call `BuildServiceProvider()` during registration: a second provider creates a second set of singleton caches and ownership boundaries. Do not depend on disposal ordering as a business workflow. Complete transactions before releasing resources; disposal is cleanup, not a commit mechanism.

### Circular dependencies

A → B → A cannot be constructed by ordinary constructor injection. Remove the cycle by identifying the missing responsibility, separating command and query roles, or introducing a mediator/event contract where semantics justify it. A lazy provider lookup merely hides the cycle and can create runtime recursion. The built-in provider does not automatically register arbitrary `Lazy<T>` or `Func<T>` factories; explicitly define typed factories as needed.

### Configuration and options

Bind validated typed options once at composition. `IOptions<T>` provides a cached default value; `IOptionsSnapshot<T>` is scoped and caches per name per scope; `IOptionsMonitor<T>` is singleton-compatible and supports change notifications/current values when the provider supports reload. Named options distinguish independently configured policies. Validate startup values; validate reload behavior and decide what to do on invalid updates. Capture an immutable policy version and values once per payment so a reload cannot alter a decision mid-operation. Financial rules requiring audit and effective dates belong in a durable versioned domain policy, not merely mutable appsettings. Secrets belong in a controlled configuration provider, not options logs or source control.

## 03. Capability comparison matrices

| Lifetime | Instance reuse | Typical banking use | Main risk |
|---|---|---|---|
| Singleton | One per registration/provider | Immutable routing rules, thread-safe clock | Cross-request state and captive dependencies |
| Scoped | One per descriptor per scope | Unit of work, authorized request context | Parallel misuse, scope escape |
| Transient | New per resolution | Lightweight stateless formatter | Allocation or disposable retention |

| Consumer / dependency | Singleton | Scoped | Transient |
|---|---|---|---|
| Singleton | Yes, thread-safe | No direct capture | Conditional; retained instance |
| Scoped | Yes | Yes, same scope | Yes, check ownership |
| Transient | Yes | Only within appropriate scope | Yes, check ownership |

The matrix assumes constructor capture; a singleton may create a short-lived scope and use scoped services inside that scope without retaining them.

| Technique | Best when | Cost / limitation |
|---|---|---|
| Constructor injection | Required collaborator | Very long lists signal possible low cohesion |
| Method injection | Invocation-specific context | More explicit arguments |
| Property injection | Optional behavior | Partial initialization risk |
| Manual composition | Small executable/library tests | Graph grows manually |
| Built-in container | Normal application graphs | No automatic property injection or general decorator API |
| Keyed service | Finite known implementations | Runtime key validation and registration coverage |
| IEnumerable<T> | All implementations needed | May instantiate every implementation |
| Typed factory | Runtime selection or caller-owned object | Explicit lifetime contract required |
| Decorator | Cross-cutting behavior around a port | Ordering and retry semantics matter |
| Open generic | Uniform behavior across types | Closed generic constraints require tests |

| EF Core registration | Context ownership | Use case |
|---|---|---|
| AddDbContext | Scope owns context by default | HTTP unit of work |
| AddDbContextFactory | Caller owns created context | Multiple units of work, parallel independent tasks |
| AddDbContextPool | Scope borrows pooled context | Measured construction overhead; reset state carefully |
| AddPooledDbContextFactory | Caller returns context by disposing | High-volume independent units of work |

Context pooling and SQL connection pooling are separate. A context does not normally hold an open connection for its entire lifetime. Never retain tenant-specific mutable state in pooled contexts without a verified reset/initialization design.

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A[Identify responsibility] --> B{Requires per-operation state?}
  B -->|Yes| C[Scoped or explicit factory-owned instance]
  B -->|No| D{Safe shared mutable state or immutable?}
  D -->|Yes| E{Expensive or intentionally shared?}
  E -->|Yes| F[Singleton candidate]
  E -->|No| G[Transient candidate]
  D -->|No| G
  C --> H[Check graph and disposal]
  F --> H
  G --> H
  H --> I[Validate scopes and concurrency]
```

```mermaid
flowchart TD
  A[Multiple implementations] --> B{Need all?}
  B -->|Yes| C[Inject IEnumerable]
  B -->|No| D{Known at composition?}
  D -->|Yes| E[Explicit registration or keyed injection]
  D -->|No| F[Typed selector or factory]
  F --> G[Validate allowed business keys]
  E --> H[Contract tests]
  C --> H
  G --> H
```

Decision sequence: identify the business contract; determine required state and ownership; select lifetime; verify every transitive dependency; define disposal and cancellation; measure performance; validate negative cases. Prefer explicit composition over dynamic service lookup. Do not use arbitrary request strings as service keys; map an authorized business enum to a known strategy. Reject unsupported keys rather than silently falling back to a default financial policy.

## 05. Practical implementation examples

### Lab A — Environment and project boundaries

Install .NET 10 SDK and a disposable SQL Server 2022 development instance. Use the latest approved 10.0.x EF Core patch, pinned in the actual repository. The following commands use 10.0.0 as a reproducible API baseline, not a recommendation to retain an old patch. Run in a new directory. SQL commands require a trusted development connection and database creation permission. Never expose the demo endpoint to real clients.

```bash
dotnet new sln -n DiLab --format sln
dotnet new classlib -n Bank.Domain -f net10.0
dotnet new classlib -n Bank.Application -f net10.0
dotnet new classlib -n Bank.Infrastructure -f net10.0
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln add Bank.Domain Bank.Application Bank.Infrastructure Bank.Api Bank.Tests
dotnet add Bank.Application reference Bank.Domain
dotnet add Bank.Infrastructure reference Bank.Application Bank.Domain
dotnet add Bank.Api reference Bank.Application Bank.Infrastructure
dotnet add Bank.Tests reference Bank.Domain Bank.Application Bank.Infrastructure Bank.Api
dotnet add Bank.Infrastructure package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
dotnet add Bank.Tests package Microsoft.AspNetCore.Mvc.Testing --version 10.0.0
```

The last package is only necessary for HTTP integration testing in Bank.Tests. Default SDK implicit usings are assumed; remove generated placeholder files as desired. Files below are separate unless noted. `dotnet build` and `dotnet test` are the verification commands; expected results are predictions, not recorded execution.

### Lab B — Domain and application contracts

`Bank.Domain/Transfer.cs`:

```csharp
namespace Bank.Domain;
public sealed record Transfer(Guid RequestId, int TenantId, long Source,
    long Destination, decimal Amount)
{
    public bool IsValid => RequestId != Guid.Empty && TenantId > 0 &&
        Source > 0 && Destination > 0 && Source != Destination &&
        Amount > 0 && Amount <= 9999999999999999.99m &&
        decimal.Round(Amount, 2) == Amount;
}
```

`Bank.Application/Posting.cs`:

```csharp
using Bank.Domain;
namespace Bank.Application;
public interface ITransferStore
{
    Task PostAsync(Transfer command, CancellationToken ct);
}
public sealed class TransferHandler(ITransferStore store)
{
    public async Task HandleAsync(Transfer command, CancellationToken ct)
    {
        ArgumentNullException.ThrowIfNull(command);
        if (!command.IsValid) throw new ArgumentException("Invalid transfer");
        await store.PostAsync(command, ct);
    }
}
```

The handler is independent of EF, SQL and ASP.NET. The port promises atomic, idempotent posting; it must not promise that every cancellation means no commit. The application-level validation is not a replacement for authoritative database checks. Tenant identity must come from authenticated and authorized context in production.

### Lab C — SQL Server atomic posting

Run once in a fresh isolated database using SSMS or sqlcmd. This deliberately models SGD-only accounts and signed movements, not a complete general ledger.

```sql
CREATE DATABASE DiDecisionLab;
GO
ALTER DATABASE DiDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DiDecisionLab;
GO
CREATE TABLE dbo.Account (
 TenantId int NOT NULL, AccountId bigint NOT NULL,
 Balance decimal(18,2) NOT NULL CHECK (Balance >= 0),
 CONSTRAINT PK_Account PRIMARY KEY (TenantId, AccountId)
);
CREATE TABLE dbo.Receipt (
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId bigint NOT NULL, DestinationId bigint NOT NULL,
 Amount decimal(18,2) NOT NULL CHECK (Amount > 0),
 CONSTRAINT PK_Receipt PRIMARY KEY (TenantId, RequestId),
 CONSTRAINT CK_Receipt_Distinct CHECK (SourceId <> DestinationId),
 FOREIGN KEY (TenantId, SourceId) REFERENCES dbo.Account,
 FOREIGN KEY (TenantId, DestinationId) REFERENCES dbo.Account
);
CREATE TABLE dbo.Posting (
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 LineNo tinyint NOT NULL, AccountId bigint NOT NULL,
 SignedAmount decimal(18,2) NOT NULL CHECK (SignedAmount <> 0),
 PRIMARY KEY (TenantId, RequestId, LineNo),
 FOREIGN KEY (TenantId, RequestId) REFERENCES dbo.Receipt,
 FOREIGN KEY (TenantId, AccountId) REFERENCES dbo.Account
);
CREATE TABLE dbo.Outbox (
 TenantId int NOT NULL, EventId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, Payload nvarchar(max) NOT NULL,
 CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY (TenantId, EventId), CHECK (ISJSON(Payload) = 1),
 FOREIGN KEY (TenantId, EventId) REFERENCES dbo.Receipt(TenantId, RequestId)
);
INSERT dbo.Account VALUES (1,10,1000),(1,20,500),(2,10,2000),(2,20,1000);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int, @RequestId uniqueidentifier, @Source bigint,
 @Destination bigint, @Amount decimal(18,2), @InjectFailure bit = 0
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 IF @@TRANCOUNT <> 0 THROW 51000, 'Procedure owns transaction', 1;
 IF @TenantId IS NULL OR @TenantId <= 0 OR @RequestId IS NULL OR
    @Source IS NULL OR @Destination IS NULL OR @Source = @Destination OR
    @Amount IS NULL OR @Amount <= 0
    THROW 51001, 'Invalid command', 1;
 BEGIN TRY
  BEGIN TRAN;
  -- Serialize replays of this tenant/request key, including absent key.
  DECLARE @old decimal(18,2), @s bigint, @d bigint;
  SELECT @old=Amount,@s=SourceId,@d=DestinationId
  FROM dbo.Receipt WITH (UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @old IS NOT NULL
  BEGIN
   IF @old<>@Amount OR @s<>@Source OR @d<>@Destination
    THROW 51002, 'Idempotency conflict', 1;
   COMMIT;
   RETURN;
  END;
  DECLARE @first bigint=CASE WHEN @Source<@Destination THEN @Source ELSE @Destination END,
          @second bigint=CASE WHEN @Source<@Destination THEN @Destination ELSE @Source END,
          @b1 decimal(18,2), @b2 decimal(18,2);
  SELECT @b1=Balance FROM dbo.Account WITH (UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@first;
  SELECT @b2=Balance FROM dbo.Account WITH (UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@second;
  IF @b1 IS NULL OR @b2 IS NULL THROW 51003,'Account missing',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount
   WHERE TenantId=@TenantId AND AccountId=@Source AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51004,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51005,'Injected failure',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount
   WHERE TenantId=@TenantId AND AccountId=@Destination;
  INSERT dbo.Receipt VALUES(@TenantId,@RequestId,@Source,@Destination,@Amount);
  INSERT dbo.Posting VALUES
    (@TenantId,@RequestId,1,@Source,-@Amount),
    (@TenantId,@RequestId,2,@Destination,@Amount);
  DECLARE @json nvarchar(max)=(SELECT @TenantId AS tenantId,@RequestId AS requestId,
    @Source AS sourceId,@Destination AS destinationId,@Amount AS amount
    FOR JSON PATH, WITHOUT_ARRAY_WRAPPER);
  INSERT dbo.Outbox(TenantId,EventId,EventType,Payload)
   VALUES(@TenantId,@RequestId,'TransferPostedV1',@json);
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

The SQL parameter scale can round values before the procedure sees them: validate scale at every trusted input boundary; a direct SQL caller requiring rejection of extra precision needs a wider input parameter and explicit conversion validation. The stable event identity is the composite tenant/request key. Lock order reduces but does not eliminate deadlocks (range locks and index changes still matter). Do not enable automatic retries for arbitrary commands without a whole-operation idempotency policy. A lost response may follow a successful commit. Restrict runtime identity to procedure execution and approved reads; never grant direct financial mutations. The failure flag is lab-only; remove it from a production procedure.

### Lab D — EF Core adapter and composition root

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
        b.Entity<AccountRow>(e => {
            e.ToTable("Account", "dbo");
            e.HasKey(x => new { x.TenantId, x.AccountId });
            e.Property(x => x.Balance).HasPrecision(18, 2);
        });
    }
}
```

`Bank.Infrastructure/SqlTransferStore.cs`:

```csharp
using Bank.Application;
using Bank.Domain;
using Microsoft.EntityFrameworkCore;
namespace Bank.Infrastructure;
public sealed class SqlTransferStore(BankDb db) : ITransferStore
{
    public async Task PostAsync(Transfer c, CancellationToken ct)
    {
        await db.Database.ExecuteSqlInterpolatedAsync(
            $"EXEC dbo.PostTransfer @TenantId={c.TenantId}, @RequestId={c.RequestId}, @Source={c.Source}, @Destination={c.Destination}, @Amount={c.Amount}", ct);
    }
}
```

EF interpolated SQL parameterizes values. Do not turn the interpolation into an ordinary string and pass it to raw SQL. The stored procedure owns the transaction; do not surround this call with a conflicting EF transaction. No tracked account entities are updated by this call; if present, reload or use a fresh context before relying on their state.

`Bank.Api/Program.cs` (development-only endpoint, no authentication):

```csharp
using Bank.Application;
using Bank.Domain;
using Bank.Infrastructure;
using Microsoft.EntityFrameworkCore;
var builder = WebApplication.CreateBuilder(args);
if (!builder.Environment.IsDevelopment())
    throw new InvalidOperationException("Lab is development-only");
builder.Host.UseDefaultServiceProvider((_, o) => {
    o.ValidateScopes = true;
    o.ValidateOnBuild = true;
});
var cs = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Missing Bank connection string");
builder.Services.AddDbContext<BankDb>(o => o.UseSqlServer(cs));
builder.Services.AddScoped<ITransferStore, SqlTransferStore>();
builder.Services.AddScoped<TransferHandler>();
var app = builder.Build();
app.MapPost("/lab/transfers", async (Transfer command, TransferHandler handler,
    CancellationToken ct) => {
    if (!command.IsValid) return Results.BadRequest("Invalid transfer");
    await handler.HandleAsync(command, ct);
    return Results.NoContent();
});
app.Run();
public partial class Program { }
```

Configure `ConnectionStrings__Bank` via local environment or user secrets, use `ASPNETCORE_ENVIRONMENT=Development` and bind only loopback. Use a trusted TLS certificate; do not normalize `TrustServerCertificate=True` as a production setting. Run `dotnet run --project Bank.Api --urls http://127.0.0.1:5080` and POST JSON matching the Transfer record. Expected: HTTP 204, source 875 and destination 625 for amount 125; repeating the identical request ID returns 204 without another movement. The demonstration intentionally leaves database exceptions unmapped; production maps known business errors to safe Problem Details, logs sanitized diagnostics, and distinguishes ambiguous outcomes. Do not expose exception details.

### Lab E — Lifetime and disposal experiments

Use a separate console project `dotnet new console -n LifetimeLab -f net10.0`, add Microsoft.Extensions.DependencyInjection version 10.0.0. Each code block below for this lab is a separate Program.cs, unless marked as an extension. Assert with exceptions rather than Debug.Assert (which can disappear in Release).

```csharp
using Microsoft.Extensions.DependencyInjection;
var services = new ServiceCollection();
services.AddSingleton<GlobalStamp>();
services.AddScoped<ScopeStamp>();
services.AddTransient<TransientStamp>();
await using var root = services.BuildServiceProvider(new ServiceProviderOptions {
    ValidateScopes = true, ValidateOnBuild = true });
await using var a = root.CreateAsyncScope();
await using var b = root.CreateAsyncScope();
var x = a.ServiceProvider; var y = b.ServiceProvider;
Check(ReferenceEquals(x.GetRequiredService<GlobalStamp>(), y.GetRequiredService<GlobalStamp>()));
Check(ReferenceEquals(x.GetRequiredService<ScopeStamp>(), x.GetRequiredService<ScopeStamp>()));
Check(!ReferenceEquals(x.GetRequiredService<ScopeStamp>(), y.GetRequiredService<ScopeStamp>()));
Check(!ReferenceEquals(x.GetRequiredService<TransientStamp>(), x.GetRequiredService<TransientStamp>()));
static void Check(bool condition) { if (!condition) throw new Exception("Lifetime assertion failed"); }
sealed class GlobalStamp { }
sealed class ScopeStamp { }
sealed class TransientStamp { }
```

Async disposal experiment:

```csharp
using Microsoft.Extensions.DependencyInjection;
var services = new ServiceCollection();
services.AddScoped<Resource>();
await using var root = services.BuildServiceProvider();
Resource resource;
await using (var scope = root.CreateAsyncScope())
{
    resource = scope.ServiceProvider.GetRequiredService<Resource>();
    if (resource.Disposed) throw new Exception("Disposed too early");
}
if (!resource.Disposed) throw new Exception("Not disposed");
sealed class Resource : IAsyncDisposable
{
    public bool Disposed { get; private set; }
    public ValueTask DisposeAsync() { Disposed = true; return ValueTask.CompletedTask; }
}
```

The retained reference is only inspected for this test; do not use disposed resources. Repeat with an externally constructed singleton implementing IDisposable and verify the provider does not dispose it; explicitly dispose it yourself. A synchronous scope disposal is inappropriate for async-only resources.

### Lab F — Captive and circular dependency failure injection

```csharp
using Microsoft.Extensions.DependencyInjection;
var s = new ServiceCollection();
s.AddScoped<RequestState>();
s.AddSingleton<BadWorker>();
try
{
    using var p = s.BuildServiceProvider(new ServiceProviderOptions {
        ValidateScopes = true, ValidateOnBuild = true });
    throw new Exception("Expected invalid graph");
}
catch (AggregateException ex) { Console.WriteLine(ex.Message); }
sealed class RequestState { }
sealed class BadWorker(RequestState state) { public RequestState State => state; }
```

Replace the registrations with `AddTransient<A>(); AddTransient<B>();` and types `sealed class A(B b) { public B Dependency => b; }` and `sealed class B(A a) { public A Dependency => a; }`. Expected build validation failure. Fix by removing one dependency rather than adding a provider locator. Also test resolving a scoped object from the root: with ValidateScopes enabled this throws InvalidOperationException. ValidateOnBuild checks constructibility of applicable closed graphs, not all factory bodies, open generic closures, business keys or actual connectivity. Exercise these explicitly.

### Lab G — Keyed services, factories, strategies, decorators and generics

The following examples can be added to a separate web or console project with DI packages. Types are declared at namespace level. Registration snippets belong in the composition root.

```csharp
public interface IFeePolicy { decimal Fee(decimal amount); }
public sealed class RetailFee : IFeePolicy { public decimal Fee(decimal amount) => 1m; }
public sealed class CorporateFee : IFeePolicy { public decimal Fee(decimal amount) => 2m; }
public enum Segment { Retail, Corporate }
public sealed class FeeSelector(RetailFee retail, CorporateFee corporate)
{
    public IFeePolicy Select(Segment segment) => segment switch {
        Segment.Retail => retail, Segment.Corporate => corporate,
        _ => throw new ArgumentOutOfRangeException(nameof(segment))
    };
}
```

```csharp
// Alternative 1: typed selector with explicit dependencies.
services.AddSingleton<RetailFee>();
services.AddSingleton<CorporateFee>();
services.AddSingleton<FeeSelector>();
// Alternative 2: keyed registrations (do not combine just for the pattern).
services.AddKeyedSingleton<IFeePolicy, RetailFee>("retail");
services.AddKeyedSingleton<IFeePolicy, CorporateFee>("corporate");
```

```csharp
using Microsoft.Extensions.DependencyInjection;
public sealed class RetailQuote([FromKeyedServices("retail")] IFeePolicy policy)
{
    public decimal Calculate(decimal amount) => policy.Fee(amount);
}
```

For runtime keys, a narrow selector is preferred; resolving keyed services within a composition-owned typed factory can be acceptable if it uses the correct scope and validates the allowed keys. A factory returning a disposable it creates must document caller ownership. Do not leak the provider into the domain.

Multiple unkeyed registrations: `AddSingleton<IFeePolicy,RetailFee>()` followed by `AddSingleton<IFeePolicy,CorporateFee>()` yields CorporateFee for a single unkeyed resolution; `IEnumerable<IFeePolicy>` contains both in registration order. Test both behaviors. Keyed registrations are separate from the ordinary unkeyed enumeration. Do not make registration order silently determine pricing.

Decorator (in infrastructure or application composition project):

```csharp
using Bank.Application;
using Bank.Domain;
using Microsoft.Extensions.Logging;
public sealed class ObservedStore(ITransferStore inner, ILogger<ObservedStore> log)
    : ITransferStore
{
    public async Task PostAsync(Transfer c, CancellationToken ct)
    {
        var start = System.Diagnostics.Stopwatch.GetTimestamp();
        try { await inner.PostAsync(c, ct); }
        finally {
            log.LogInformation("Posting call completed in {ElapsedMs} ms",
                System.Diagnostics.Stopwatch.GetElapsedTime(start).TotalMilliseconds);
        }
    }
}
```

Replace the direct ITransferStore registration in Lab D (do not append blindly):

```csharp
builder.Services.AddScoped<SqlTransferStore>();
builder.Services.AddScoped<ITransferStore>(sp => new ObservedStore(
    sp.GetRequiredService<SqlTransferStore>(),
    sp.GetRequiredService<ILogger<ObservedStore>>()));
```

The factory is synchronous and cheap. The container owns both objects; the decorator must not dispose the injected inner. The decorator logs duration, not success; telemetry failures should not mask financial outcomes in production. Retry decorators need explicit idempotency and transaction ownership; never stack retries without a total deadline.

Open generic example:

```csharp
public interface IValidator<T> { bool IsValid(T value); }
public sealed class NonNullValidator<T> : IValidator<T>
{
    public bool IsValid(T value) => value is not null;
}
// registration inside composition root:
// services.AddTransient(typeof(IValidator<>), typeof(NonNullValidator<>));
```

Resolve `IValidator<string>` and `IValidator<Transfer>` in tests. This checks non-null only, not business validity. Constrained implementations may fail for unsupported type arguments; test every supported closure. Use explicit validators where business rules differ.

### Lab H — Options, middleware and hosted services

```csharp
public sealed class PostingOptions
{
    public int BatchSize { get; set; } = 100;
}
// In Program.cs:
// builder.Services.AddOptions<PostingOptions>()
//   .Bind(builder.Configuration.GetSection("Posting"))
//   .Validate(o => o.BatchSize is >= 1 and <= 1000, "Invalid batch size")
//   .ValidateOnStart();
```

Set `Posting__BatchSize=0` and verify host startup fails; reset to 100. A worker using IOptionsMonitor reads `CurrentValue.BatchSize` once per batch; a scoped handler may use IOptionsSnapshot. Do not inject IOptionsSnapshot into a singleton. A configuration reload is not a substitute for an approved pricing-policy release.

Conventional middleware is normally constructed once when the pipeline is built. Inject scoped dependencies in InvokeAsync, not its constructor:

```csharp
using Bank.Infrastructure;
using Microsoft.AspNetCore.Http;
public sealed class ScopeProbeMiddleware(RequestDelegate next)
{
    public async Task InvokeAsync(HttpContext context, BankDb db)
    {
        // Lab diagnostic only; do not expose internal context IDs to clients.
        _ = db.ContextId;
        await next(context);
    }
}
// app.UseMiddleware<ScopeProbeMiddleware>(); before app.Run()
```

Factory-based alternative:

```csharp
public sealed class ScopedProbe(BankDb db) : IMiddleware
{
    public async Task InvokeAsync(HttpContext context, RequestDelegate next)
    { _ = db.ContextId; await next(context); }
}
// builder.Services.AddScoped<ScopedProbe>();
// app.UseMiddleware<ScopedProbe>();
```

The second snippet needs the same usings. Do not use both merely to duplicate diagnostics. Middleware does not establish tenant authorization by virtue of its lifetime. Place authentication/authorization appropriately and test middleware ordering.

Hosted service example (read-only probe; not a real outbox relay):

```csharp
using Bank.Infrastructure;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Hosting;
using Microsoft.Extensions.Logging;
public sealed class ProbeWorker(IServiceScopeFactory scopes, ILogger<ProbeWorker> log)
    : BackgroundService
{
    protected override async Task ExecuteAsync(CancellationToken stoppingToken)
    {
        using var timer = new PeriodicTimer(TimeSpan.FromSeconds(10));
        while (await timer.WaitForNextTickAsync(stoppingToken))
        {
            await using var scope = scopes.CreateAsyncScope();
            var db = scope.ServiceProvider.GetRequiredService<BankDb>();
            var count = await db.Accounts.CountAsync(stoppingToken);
            log.LogInformation("Lab account count {Count}", count);
        }
    }
}
// builder.Services.AddHostedService<ProbeWorker>();
```

Hosted services are singleton registrations and no request scope is created automatically. For real queue consumers create one scope per message or bounded transactional batch, acknowledge after durable commit, and classify transient errors with bounded retry. An unexpected worker exception normally stops the host under default host behavior; do not swallow it silently. On shutdown stop claiming work, respect cancellation, and reconcile any unknown outcome. Parallel consumers require independent scopes and bounded concurrency.

### Lab I — DbContextFactory and modular registration

Factory alternative to AddDbContext in Lab D (not a second competing registration):

```csharp
builder.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(cs));
```

```csharp
using Bank.Infrastructure;
using Microsoft.EntityFrameworkCore;
public sealed class AccountCounter(IDbContextFactory<BankDb> factory)
{
    public async Task<int> CountAsync(int tenantId, CancellationToken ct)
    {
        await using var db = await factory.CreateDbContextAsync(ct);
        return await db.Accounts.AsNoTracking().CountAsync(a => a.TenantId == tenantId, ct);
    }
}
```

AddDbContextFactory defaults to singleton factory and also registers the context type as scoped for convenience. The factory configuration must not capture scoped tenant state at singleton lifetime. Tenant-specific connection selection requires an explicitly scoped factory or a dedicated authorized routing abstraction. Use separate contexts for parallel reads; they do not automatically share a transaction or snapshot. A unit of work spanning multiple repositories should normally share one scoped context. Do not create one context per repository method if the business operation requires atomicity.

Modular registration extension in Bank.Infrastructure:

```csharp
using Bank.Application;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.DependencyInjection;
namespace Bank.Infrastructure;
public static class PaymentsRegistration
{
    public static IServiceCollection AddPayments(this IServiceCollection services, string cs)
    {
        services.AddDbContext<BankDb>(o => o.UseSqlServer(cs));
        services.AddScoped<ITransferStore, SqlTransferStore>();
        services.AddScoped<TransferHandler>();
        return services;
    }
}
```

Replace the three registrations in Program.cs with `builder.Services.AddPayments(cs);`. Each module owns its registration extension, contracts and context. The host owns configuration and composition order. Avoid duplicate registrations or module-internal host builds. Separate contexts do not imply independent transactions or databases; coordinate cross-module invariants deliberately.

### Lab J — Verification, concurrency and cleanup

`Bank.Tests/TransferTests.cs`:

```csharp
using Bank.Application;
using Bank.Domain;
using Xunit;
public sealed class TransferTests
{
    [Fact]
    public async Task InvalidTransferNeverCallsStore()
    {
        var fake = new FakeStore();
        var handler = new TransferHandler(fake);
        await Assert.ThrowsAsync<ArgumentException>(() => handler.HandleAsync(
            new Transfer(Guid.NewGuid(),1,10,10,125m), CancellationToken.None));
        Assert.Equal(0, fake.Calls);
    }
    [Fact]
    public async Task ValidTransferDelegatesOnce()
    {
        var fake = new FakeStore();
        await new TransferHandler(fake).HandleAsync(
            new Transfer(Guid.NewGuid(),1,10,20,125m), CancellationToken.None);
        Assert.Equal(1, fake.Calls);
    }
    private sealed class FakeStore : ITransferStore
    {
        public int Calls { get; private set; }
        public Task PostAsync(Transfer command, CancellationToken ct)
        { Calls++; return Task.CompletedTask; }
    }
    [Fact]
    public void DomainDoesNotReferenceInfrastructure()
    {
        var refs = typeof(Transfer).Assembly.GetReferencedAssemblies();
        Assert.DoesNotContain(refs, r => r.Name!.StartsWith("Bank.Infrastructure") ||
            r.Name.StartsWith("Microsoft.EntityFrameworkCore") || r.Name.StartsWith("Microsoft.AspNetCore"));
    }
}
```

Reflection catches emitted assembly references, not unused project references or all forbidden namespace access. Add CI checks over project references and architecture analyzers. Application must not reference API or infrastructure; domain must not reference application. The fake proves orchestration only, not SQL transaction or substitutability under real concurrency.

Run SQL tests on a fresh seed (before calling API):

```sql
USE DiDecisionLab;
DECLARE @id uniqueidentifier='11111111-1111-1111-1111-111111111111';
EXEC dbo.PostTransfer 1,@id,10,20,125;
EXEC dbo.PostTransfer 1,@id,10,20,125;
IF (SELECT Balance FROM dbo.Account WHERE TenantId=1 AND AccountId=10)<>875
 THROW 51100,'Duplicate debit or bad balance',1;
IF (SELECT Balance FROM dbo.Account WHERE TenantId=1 AND AccountId=20)<>625
 THROW 51101,'Bad credit',1;
IF (SELECT COUNT(*) FROM dbo.Posting WHERE TenantId=1 AND RequestId=@id)<>2
 THROW 51102,'Bad posting count',1;
IF (SELECT COUNT(*) FROM dbo.Outbox WHERE TenantId=1 AND EventId=@id)<>1
 THROW 51103,'Bad outbox count',1;
DECLARE @failed bit=0, @id2 uniqueidentifier=NEWID();
BEGIN TRY
 EXEC dbo.PostTransfer 1,@id2,10,20,50,1;
END TRY
BEGIN CATCH
 IF ERROR_NUMBER()<>51005 THROW;
 SET @failed=1;
END CATCH;
IF @failed=0 OR EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=1 AND RequestId=@id2)
 OR (SELECT Balance FROM dbo.Account WHERE TenantId=1 AND AccountId=10)<>875
 OR (SELECT Balance FROM dbo.Account WHERE TenantId=1 AND AccountId=20)<>625
 THROW 51104,'Rollback invariant failed',1;
SELECT TenantId,RequestId,SUM(SignedAmount) AS Net,COUNT(*) AS Lines
 FROM dbo.Posting GROUP BY TenantId,RequestId
 HAVING SUM(SignedAmount)<>0 OR COUNT(*)<>2;
```

Expected final query returns no rows. Repeat with a changed payload under @id and expect 51002. For two-session concurrency use separate connections with fresh seeded tenant balances: run two distinct requests for 600 against the same 1000 source concurrently. Exactly one can commit; the other must reject insufficient funds or, if deadlocked, be retried safely using its original ID and then reject. For deterministic overlap, session A can hold UPDLOCK on the account in an explicit transaction, session B calls the procedure and waits, then A rolls back. Never execute the procedure inside A's transaction. Verify no duplicate postings, tenant 2 unchanged and total tenant 1 balance remains 1500. A connection loss simulation needs a test proxy or deliberately discarded acknowledgement; replay the same request ID to resolve the outcome, never create a new ID.

Cleanup: stop API and workers, close all lab connections. Only after confirming the target is the disposable database, run `USE master; DROP DATABASE DiDecisionLab;`. No production data or credentials should be used.

## 06. Enterprise scenarios

### Banking composition architecture

```mermaid
flowchart TD
  HOST[Host composition root] --> PAY[Payments registration]
  HOST --> LED[Ledger registration]
  HOST --> SET[Settlement registration]
  PAY --> API[Scoped transfer handler]
  API --> PORT[Posting port]
  PORT --> AD[Scoped SQL adapter]
  AD --> DB[(SQL Server)]
  SET --> WK[Singleton hosted worker]
  WK --> SC[Scope per batch]
  SC --> DB
  DB --> OUT[Durable outbox]
  OUT --> RELAY[Separate relay and inbox]
```

A modular monolith may share a physical database but must not allow arbitrary cross-module writes. Ledger owns financial posting, payments owns instructions, settlement owns batch state. Use explicit module contracts and determine which invariants require one local transaction. If ledger is later extracted, a local DI call cannot simply be replaced with a remote RPC while retaining the same ACID semantics; introduce workflow state, timeouts, idempotency and reconciliation. Dependency injection changes construction, not transaction semantics.

| Scenario | Lifetime / pattern | Required invariant | Evidence |
|---|---|---|---|
| Payment authorization | Scoped handler and store | No duplicate debit | Concurrent same-ID test |
| Account inquiry | Scoped no-tracking reader | Authorized tenant only | Cross-tenant negative test |
| Pricing | Stateless singleton strategy | Approved rule version | Versioned policy contract tests |
| Settlement batch | Scope per committed chunk | Restartable checkpoint | Crash/restart test |
| Outbox dispatch | Singleton worker, scoped claim/store | Stable event IDs | Duplicate delivery test |
| External payment rail | Typed HTTP client, explicit port | Unknown outcome resolved | Lost acknowledgement test |
| Regional tenant routing | Authorized scoped route, factory-owned context | Residency and tenant isolation | Routing and restore tests |
| Financial reports | Factory per independent query | Declared snapshot/freshness | Reconciliation with source |

### Multi-tenancy and service lifetimes

Never cache the current tenant in a singleton or rely on the fact that HTTP scopes are separate as proof of authorization. Tenant claims must be validated, the caller entitled to the account, and every query scoped by tenant. Composite foreign keys prevent cross-tenant references, not unauthorized access. Use RLS or restricted procedures where required; a singleton connection factory may hold immutable configuration, but may not retain a caller's identity. Avoid relying on EF global filters as the sole write-security boundary. Pooled DbContexts and pooled connections require careful reset of any session state. Test that a request for tenant B never observes tenant A after a reused context or connection.

### Integration adapters and resilience

Use IHttpClientFactory for named/typed clients rather than creating a new unmanaged handler per call. Typed clients are normally transient; capturing them in long-lived singletons can undermine handler rotation. Handler scopes are separate from request scopes: do not place per-request credentials or tenant information in pooled message-handler state. Construct authorization headers per request, and never retry non-idempotent payments blindly. A worker can inject IHttpClientFactory and create clients as needed. Resilience policies must preserve operation identity, total timeout and ambiguous outcome resolution.

## 07. Performance, security and operations

### Performance model

Container startup validation consumes time, but moves many graph errors from traffic time to startup. Benchmark cold startup separately from warmed resolution and actual I/O. Constructor graphs should be cheap, deterministic and free of network calls; move asynchronous initialization into explicitly awaited startup or hosted workflows. Built-in service registration factories are synchronous. Do not block on Task.Result or GetAwaiter().GetResult() to simulate asynchronous construction.

Illustrative allocations: 2,000 requests/s × 12 transient allocations/request × 256 bytes = 6,144,000 bytes/s (about 5.86 MiB/s), excluding allocator overhead, dependencies and GC. If 300 concurrent operations each hold a 40 KiB scoped graph, retained graph state is about 11.72 MiB. This does not measure EF tracking or actual managed heap usage. At 2,000 requests/s and 0.15 s mean residence time, Little's Law estimates 300 in-flight requests in steady state. If each needs an active database connection for 30 ms on average, mean connection demand is about 60, subject to bursts and transaction durations. Do not set pool sizes solely from these averages; measure tail latency, concurrency limits and SQL capacity.

Benchmark worksheet: compare manual construction, warmed scoped resolution, transient graphs, context pooling and factory-created contexts under equivalent workload. Use BenchmarkDotNet or a repeatable load harness; record runtime/build, CPU, GC allocations, p50/p95/p99 latency, SQL connections, waits, error rate and throughput. Warm each variant, use multiple trials, and report distributions rather than one stopwatch sample. Do not optimize DI overhead before demonstrating its significance relative to database and network costs. Preserve correctness and disposal even if a lifetime change improves a microbenchmark.

### Diagnostic instrumentation

Record host startup duration, scope creation/disposal counters where useful, active work items, queue age, connection pool pressure, SQL latency, cancellation and exception categories. Correlate request IDs with approved trace IDs; do not log connection strings, account identifiers or raw payment payloads. Use structured ILogger messages and Activity/OpenTelemetry spans at use-case boundaries. Validate health probes without mutating financial state; distinguish readiness (dependencies usable) from liveness (process healthy). Review configuration reloads and module registration changes as deployment events.

### Operational runbooks

| Incident | Evidence | Safe mitigation | Verification |
|---|---|---|---|
| Startup fails scope validation | Exception chain and registrations | Stop rollout; correct graph | Build and start canary |
| Scoped object disposed during background work | Stack trace, work item and scope lifetime | Stop fire-and-forget path; create independent scopes | Shutdown and delayed-work tests |
| Concurrent DbContext operation | EF exception, overlapping tasks | Serialize or use independent contexts | Parallel load test |
| Root provider memory growth | Heap roots, disposable transients | Resolve from bounded scopes; restart only under incident plan | Heap and disposal trend |
| Wrong keyed strategy | Key mapping, policy version, registration order | Disable affected route, reconcile fees | Contract and financial tests |
| SQL timeout/unknown posting outcome | Receipt by tenant/request ID, SQL waits | Reconcile before retry; use original request ID | Exactly one financial effect |
| Options reload invalid | Validation error, configuration version | Restore approved config or reject affected work | Startup and reload validation |
| Worker fails or cannot drain | Host logs, backlog age, lease state | Pause claims, recover leases and restart safely | Queue catch-up and deduplication |

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Corrective action |
|---|---|---|
| Interface for every class | Unnecessary indirection | Introduce meaningful boundaries |
| Business logic in composition root | Hidden policy | Move policy into domain/application |
| Service locator in handler | Hidden dependencies | Constructor injection |
| Static global provider | Global mutable state | Explicit scope and composition |
| BuildServiceProvider during registration | Duplicate singletons | Use registration factory |
| Singleton captures scoped DbContext | State leaks and concurrency errors | Scope per operation |
| Singleton captures transient mutable state | Unintended shared object | Reconsider lifetime and design |
| Scoped service resolved from root | Retention until shutdown | Resolve within scope |
| Disposable transient resolved repeatedly from root | Memory/resource retention | Bounded scope or owned factory |
| Manually disposing injected dependency | Premature disposal | Container owns resource |
| Forgetting factory context disposal | Resource leak | await using |
| Synchronous disposal of async-only service | Disposal failure | Async scope |
| Circular constructor graph | Activation failure | Refactor responsibilities |
| Lazy resolution to conceal cycle | Runtime failure | Remove actual cycle |
| Async work in synchronous registration factory | Blocking or deadlock | Explicit async initialization |
| IOptionsSnapshot in singleton | Captive scope | Monitor or explicit snapshot |
| Mutable pricing read repeatedly mid-command | Inconsistent decisions | Capture approved version |
| User input as unchecked service key | Wrong strategy / exception | Whitelist domain keys |
| Rely on last registration for business routing | Fragile policy | Explicit selector |
| Decorator resolves its own interface | Recursive construction | Resolve distinct inner implementation |
| Retry every exception in decorator | Duplicate effects | Classify and reconcile |
| One DbContext for parallel tasks | Unsafe concurrency | Independent contexts |
| One context per repository call indiscriminately | Broken unit of work | Share transaction context |
| DbContext pooling with stale tenant state | Data leakage | Reset and test or avoid pooling |
| Scoped constructor dependency in conventional middleware | Invalid lifetime | InvokeAsync injection or IMiddleware |
| Background worker captures HTTP request scope | Disposed or leaked state | Durable work item and fresh scope |
| Typed HTTP client permanently captured in singleton | Handler rotation risk | Factory per operation |
| Register module twice accidentally | Duplicate behavior | Composition tests and explicit ownership |
| Treat DI scope as authorization or transaction | Security/correctness gap | Explicit checks and transaction boundary |
| ValidateOnBuild treated as exhaustive proof | Factory and generic bugs escape | Resolve representative graphs and run integration tests |

## 09. Testing and validation

### Test layers

Unit tests instantiate policy and handlers directly; use fake collaborators to validate behavior. Contract tests execute every real and fake implementation against the same behavioral expectations, including cancellation and expected failures. Container tests build the actual application graph with validation enabled, resolve representative closed generics and every keyed strategy in appropriate scopes, start the host to exercise options and hosted services. HTTP integration tests use WebApplicationFactory with a disposable real SQL Server database and an explicitly configured development/test identity. Override a registration using RemoveAll<T> then AddScoped<T,...> in test services when replacement is intended; merely appending can leave additional IEnumerable implementations. EF InMemory is not a SQL Server transaction, constraint or query-translation substitute.

Architecture tests inspect project references plus assembly dependencies; check domain/application do not reference infrastructure, prohibit IServiceProvider outside composition boundaries and approved worker/factory adapters, and ensure modules depend only on public contracts. Use analyzer rules and source review for dynamic lookup that assembly-level checks cannot detect. Test the actual production composition separately from test overrides.

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Manual constructor with fake | No container needed |
| T02 | Required collaborator missing | Graph validation or explicit activation fails |
| T03 | Singleton across two scopes | Same instance |
| T04 | Scoped within same scope | Same instance |
| T05 | Scoped across scopes | Distinct instances |
| T06 | Transient twice | Distinct instances |
| T07 | Captive singleton | Validation rejects |
| T08 | Root scoped resolution | Validation rejects |
| T09 | Circular graph | Activation/build rejects |
| T10 | Async disposal | Called at scope end |
| T11 | External instance disposal | Caller owns disposal |
| T12 | Keyed retail/corporate | Correct fees |
| T13 | Unsupported key | Controlled rejection |
| T14 | Multiple implementations | Expected count and ordering |
| T15 | Decorator | Inner invoked once, failure propagated |
| T16 | Open generic closures | Supported types resolve |
| T17 | Invalid startup options | Host refuses startup |
| T18 | Invalid reload | Defined failure/fallback contract |
| T19 | Middleware scope | Same request context, different across requests |
| T20 | Worker shutdown | Work stops, scope disposed |
| T21 | Parallel factory contexts | Distinct context IDs and correct results |
| T22 | Tenant isolation | No cross-tenant access |
| T23 | Duplicate transfer | One receipt, two postings, one outbox |
| T24 | Payload mismatch | Error 51002, unchanged balances |
| T25 | Failure after debit | Full rollback |
| T26 | Concurrent overdraft | No negative balance |
| T27 | Lost acknowledgement | Same-ID replay resolves outcome |
| T28 | Domain dependency rule | No prohibited references |
| T29 | Load and disposal soak | Stable resource trend within agreed limits |
| T30 | Deployment canary | Startup, SLO and reconciliation gates pass |

Acceptance criteria must be approved before tests: zero unauthorized access, duplicate debit or unbalanced posting; all supported graphs resolve; no scope escapes; all owned resources disposed; no regression beyond agreed SLO/load budgets. Record actual results, environment, commit SHA, package versions and evidence links. Do not treat predicted lab outcomes as test passes.

## 10. Production readiness checklist

- [ ] Required dependencies visible through constructors.
- [ ] Application owns meaningful ports; domain is framework-independent.
- [ ] One host composition root; modules expose explicit registration methods.
- [ ] No duplicate root providers.
- [ ] Scope validation and build validation enabled and tested.
- [ ] All transitive lifetime relationships reviewed.
- [ ] Singletons thread-safe and tenant-neutral.
- [ ] Transient captures intentionally reviewed.
- [ ] Disposable ownership documented.
- [ ] Async-only dependencies disposed asynchronously.
- [ ] No background task captures request-scoped state.
- [ ] Worker scope boundaries and cancellation defined.
- [ ] Keyed services use validated business keys.
- [ ] Multiple implementations and decorator order tested.
- [ ] Open generic closures exercised.
- [ ] Configuration validated on startup and reload policy documented.
- [ ] No secrets or sensitive payloads in telemetry.
- [ ] DbContext lifetime matches unit of work.
- [ ] Factory contexts disposed by caller.
- [ ] No parallel operations on a shared DbContext.
- [ ] Tenant routing and authorization independently enforced.
- [ ] Financial commands atomic and idempotent.
- [ ] Retry and ambiguous commit contracts documented.
- [ ] Middleware lifetimes and ordering tested.
- [ ] Connection pools and worker concurrency capacity validated.
- [ ] Architecture and integration tests run in CI.
- [ ] Package versions pinned, patched and scanned.
- [ ] Deployment rollback/roll-forward and runbooks rehearsed.
- [ ] SLOs and financial reconciliation gates approved.
- [ ] Operational owners and ADR review triggers assigned.

## 11. Architecture Decision Record

### ADR-BE-005 — Explicit composition and bounded dependency lifetimes

**Status:** Proposed. **Context:** The banking modular monolith needs testable application policies, bounded resource ownership, tenant isolation and correct financial transaction behavior. Request and background workflows share infrastructure but have different lifetime boundaries.

**Decision:** Use the built-in .NET container at the composition root. Prefer constructor injection and meaningful application-owned ports. Register DbContext and transaction-oriented handlers as scoped; use singleton only for intentionally shared, thread-safe collaborators. Use typed selectors or keyed registrations for explicit variants, explicit decorators for cross-cutting policies, and factory-owned contexts for independent work. Hosted services create async scopes per message or bounded unit of work. Validate all graphs at build/startup and exercise factory bodies and keyed/generic variants in tests. Keep asynchronous external effects outside the financial transaction with durable outbox intent.

| Alternative | Benefit | Reason not selected as default |
|---|---|---|
| Manual composition everywhere | Maximum explicitness | Repetitive host wiring for larger modules |
| Service locator everywhere | Flexible runtime lookup | Hidden dependency and ownership contracts |
| All singleton | Fewer allocations | Unsafe mutable state and context capture |
| All transient | Simple registration | Broken sharing of units of work and more allocation |
| Third-party container | Additional decoration/property features | No demonstrated need yet; added dependency |

**Consequences:** Explicit registration and lifetime review take engineering effort. The built-in provider does not automatically validate business keys, arbitrary factories or all generic closures. Independent contexts need explicit consistency design. Runtime throughput may require targeted pooling after measurement. Review the decision when module extraction, tenant routing, startup latency or container features become measurable blockers.

**Verification:** T01–T30, CI architecture rules, actual SQL integration and concurrency tests, canary monitoring and reconciliation. **Rollback:** restore a compatible prior composition artifact, stop claims from affected workers, and reconcile already committed requests. Never roll back legitimate financial records merely to reverse a registration change.

### Reusable ADR template

```markdown
# ADR-ID: Title
Status: Proposed / Accepted / Superseded
Context and business invariants:
Quality attributes and measurable constraints:
Options considered:
Decision and lifetime/ownership rules:
Trade-offs and residual risks:
Security and transaction boundaries:
Verification evidence and acceptance criteria:
Migration, rollback and reconciliation:
Owner, review date and superseding triggers:
```

## 12. Official references and further reading

Microsoft documentation (first group located during research; subsequent links are additional implementation references and were not individually live-verified):

1. [Dependency injection overview](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection)
2. [Dependency injection guidelines](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection-guidelines)
3. [Service lifetimes](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection/service-lifetimes)
4. [Use dependency injection](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection/usage)
5. [ASP.NET Core dependency injection](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/dependency-injection?view=aspnetcore-10.0)
6. [Factory-based middleware activation](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/middleware/extensibility?view=aspnetcore-10.0)
7. [DbContext lifetime and configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
8. [AddDbContext API](https://learn.microsoft.com/en-us/dotnet/api/microsoft.extensions.dependencyinjection.entityframeworkservicecollectionextensions.adddbcontext?view=efcore-10.0)
9. [AddDbContextFactory API](https://learn.microsoft.com/en-us/dotnet/api/microsoft.extensions.dependencyinjection.entityframeworkservicecollectionextensions.adddbcontextfactory?view=efcore-10.0)
10. [SQL Server EF Core provider](https://learn.microsoft.com/en-us/ef/core/providers/sql-server/)
11. [Options pattern](https://learn.microsoft.com/en-us/dotnet/core/extensions/options)
12. [Scoped services in BackgroundService](https://learn.microsoft.com/en-us/dotnet/core/extensions/scoped-service)
13. [HTTP client factory](https://learn.microsoft.com/en-us/dotnet/core/extensions/httpclient-factory)
14. [Implement async disposal](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/implementing-disposeasync)
15. [EF Core advanced performance topics](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics)
16. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
17. [EF Core SQL queries](https://learn.microsoft.com/en-us/ef/core/querying/sql-queries)
18. [ASP.NET Core integration testing](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
19. [EF Core testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/)
20. [Common web application architectures](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/common-web-application-architectures)
21. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16)
22. [C# 14 what's new](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14)

**Validation limitations:** No .NET SDK or live SQL Server instance was available for execution in the authoring environment. C# and SQL are prepared for the stated baseline but are not compiled/executed; diagrams are not render-tested. Capacity calculations and expected outcomes are illustrative. The lab is a simplified synthetic banking model, without production authentication, actual message relay, full accounting, settlement or regulatory certification. The architecture and version choices are proposed, not mandatory.

**Next guide:** Backend API Design & Architecture (REST, GraphQL, gRPC, OpenAPI, versioning, pagination, idempotency and security).
