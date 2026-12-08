# Backend Engineering Handbook — Guide 04
# Object-Oriented & Functional Design Decision Guide

**Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160). **Status:** proposed engineering standard and educational laboratory. Examples are not production financial software. No live compilation, database execution or Mermaid rendering is claimed.

## 01. Core principles and mental models

Object-oriented (OO) design organizes behavior around objects with responsibilities, identity and lifecycle. Functional design organizes computation around transformations of values, favoring explicit inputs, immutable data and controlled effects. C# supports both; choosing one for every operation is unnecessary. Prefer OO for lifecycle and consistency ownership, pure functions for calculations and decisions, and explicit orchestration for I/O.

| Concept | Meaning | Banking example |
|---|---|---|
| Encapsulation | Restrict state mutation through a controlled API | Account debit method |
| Abstraction | Expose a meaningful contract, hide implementation | Posting port |
| Inheritance | Derive a subtype from a base type | Specialized policy only if substitutable |
| Polymorphism | Different implementations share a behavioral contract | Fee policies |
| Composition | Assemble collaborating behaviors | Fee calculator with rounding policy |
| Delegation | Forward responsibility to a collaborator | Handler invokes posting adapter |
| Pure function | Same input gives same output without observable effects | Fee calculation |
| Referential transparency | Replace an expression with its value without changing observable behavior | Deterministic quote |
| Immutability | State cannot change after construction | Payment instruction snapshot |
| Side effect | Observable interaction beyond returning a value | SQL update, logging, clock, network |

Purity is stronger than absence of assignment: reading a clock or mutable global state makes a function dependent on hidden inputs. A local mutable accumulator can still implement a pure function when mutation never escapes. Immutable data does not by itself ensure purity or thread safety of its consumers.

### Engineering rules

- Model business identity separately from value equality; preserve stable identifiers across persistence.
- Do not expose mutable aggregate collections. Prefer immutable snapshots at boundaries.
- Treat expected domain rejection as data, unexpected infrastructure failure as an exception or explicit uncertain outcome.
- Keep concurrency and authorization enforcement at the authoritative transaction boundary; pure validation of a snapshot is not a reservation.
- Avoid adopting interfaces, monads or inheritance solely for stylistic uniformity.

## 02. Architecture and internal mechanisms

### 2.1 OO lifecycle and composition

```mermaid
classDiagram
    class TransferHandler
    class IFeePolicy {
        <<interface>>
        +Calculate(amount) decimal
    }
    class FlatFee
    class PercentageFee
    class IPostingPort {
        <<interface>>
        +PostAsync(command)
    }
    TransferHandler --> IFeePolicy
    TransferHandler --> IPostingPort
    IFeePolicy <|.. FlatFee
    IFeePolicy <|.. PercentageFee
```

Inheritance is appropriate when a subtype preserves the base contract, not just when methods look similar. A subtype must not strengthen required preconditions, weaken promised postconditions or violate invariants. Composition can select policies independently at runtime. Delegation is the act of calling the collaborator; composition is the structural relationship.

```csharp
public interface IFeePolicy { decimal Calculate(decimal amount); }
public sealed class FlatFee(decimal fee) : IFeePolicy
{
    public decimal Calculate(decimal amount) => fee;
}
public sealed class PercentageFee(decimal rate) : IFeePolicy
{
    public decimal Calculate(decimal amount) =>
        decimal.Round(amount * rate, 2, MidpointRounding.ToEven);
}
public sealed class QuoteService(IFeePolicy policy)
{
    public decimal Total(decimal amount) => amount + policy.Calculate(amount);
}
```

This illustrative strategy assumes already validated positive amounts and nonnegative configured rates. Production policies must validate configuration, effective dates, currency precision and overflow. Do not use a subclass that throws NotSupportedException for a normal operation promised by its base type.

### 2.2 Types, storage and equality

| Type | Assignment | Default equality | Typical choice |
|---|---|---|---|
| class | Copies reference | Identity unless overridden | Entity, service, mutable lifecycle |
| record class | Copies reference | Synthesized member value equality | Immutable DTO, value concept |
| struct | Copies value | ValueType.Equals by default | Small value type |
| readonly record struct | Copies value | Synthesized member equality | Small immutable value concept |

Value types are not universally stack allocated: they may be fields of heap objects, array elements or boxed objects. Reference types can have value equality. Records are not automatically deeply immutable; `with` performs shallow copying, and array/list member equality normally uses reference equality. Avoid mutable dictionary keys, and ensure Equals and GetHashCode agree. Hash codes are not durable identifiers.

```csharp
public sealed record Quote(decimal Amount, string Currency);
public readonly record struct AccountKey(int TenantId, long AccountId);
var a = new Quote(10m, "SGD");
var b = a with { };
Console.WriteLine(a == b);                 // True
Console.WriteLine(ReferenceEquals(a, b));  // False
```

The default value of a struct bypasses custom constructor validation. Use a validated class for concepts where invalid default values are unacceptable, or explicitly handle default at all boundaries. EF Core tracks entities by identity; use ordinary entity classes for tracked state and records for projections or carefully mapped value concepts.

### 2.3 Functions as values

`Func<T,R>` represents a return-producing delegate, `Action<T>` a void delegate, `Predicate<T>` a Boolean delegate. Delegates can point to instance methods, static methods or lambdas. A closure captures variables, not necessarily their values at creation time. Capturing state can introduce allocation, lifetime extension and races; a static lambda cannot capture local or instance state.

```csharp
static Func<A,C> Compose<A,B,C>(Func<A,B> f, Func<B,C> g) => x => g(f(x));
static Func<A,Func<B,C>> Curry<A,B,C>(Func<A,B,C> f) => a => b => f(a,b);
static Func<B,C> BindFirst<A,B,C>(Func<A,B,C> f, A a) => b => f(a,b);
Func<decimal,decimal,decimal> multiply = (x,y) => x*y;
var tax = BindFirst(multiply, 0.09m);
var curried = Curry(multiply);
Console.WriteLine(tax(100m)); // 9
Console.WriteLine(curried(0.09m)(100m)); // 9
```

Currying transforms an n-argument function into successive unary functions. Partial application fixes some arguments. Composition chains compatible functions. None guarantees purity: the supplied delegates may perform effects. C# does not automatically curry methods as F# does.

Closure pitfall and correction:

```csharp
var actions = new List<Func<int>>();
for (int i=0; i<3; i++) actions.Add(() => i);
Console.WriteLine(string.Join(",", actions.Select(f => f()))); // 3,3,3
var fixedActions = new List<Func<int>>();
for (int i=0; i<3; i++) { int captured = i; fixedActions.Add(() => captured); }
Console.WriteLine(string.Join(",", fixedActions.Select(f => f()))); // 0,1,2
```

### 2.4 Algebraic modeling and pattern matching

A product type combines fields (A AND B), a sum type represents alternatives (A OR B). A transfer instruction is a product; an approved/rejected decision is a sum. A Boolean plus nullable error and nullable value admits contradictory combinations. Prefer a closed-by-design hierarchy with explicit variants. C# record hierarchies emulate discriminated unions; they are not native exhaustive F# unions. Include a fallback and test all cases.

```csharp
public abstract record PaymentState
{
    private PaymentState() { }
    public sealed record Pending : PaymentState;
    public sealed record Posted(Guid JournalId) : PaymentState;
    public sealed record Rejected(string Reason) : PaymentState;
}
// In a method:
static string Describe(PaymentState state) => state switch
{
    PaymentState.Pending => "Pending",
    PaymentState.Posted(var id) => $"Posted {id}",
    PaymentState.Rejected(var reason) => $"Rejected: {reason}",
    _ => throw new ArgumentOutOfRangeException(nameof(state))
};
```

A private base constructor discourages external variants but record-generated copy constructors mean this is not a formal closed-union guarantee. Use explicit contract/version tests. Do not serialize CLR type names as public event contracts; use documented discriminators. C# 14 extension members can improve discoverability, but ordinary extension methods remain suitable for portable functional combinators.

### 2.5 LINQ and deferred execution

```mermaid
flowchart LR
    A[Source] --> B[Where predicate]
    B --> C[Select projection]
    C --> D[Enumeration or materialization]
    D --> E[Result]
```

`IEnumerable<T>` typically executes LINQ operators in process; `IQueryable<T>` carries expression trees that a provider may translate. Deferred queries can observe changed data on repeated enumeration; not every operator streams (OrderBy buffers). ToList/ToArray materialize, Count/First/Sum execute. Database providers can reject untranslatable expressions outside supported client projection. Do not pass arbitrary compiled delegates into a SQL predicate expecting translation.

```csharp
var values = new List<int> { 1, 2, 3 };
var query = values.Where(x => x > 1);
var snapshot = query.ToArray();
values.Add(4);
// query now produces 2,3,4; snapshot remains 2,3.
```

### 2.6 Functional core and imperative shell

```mermaid
flowchart TD
    A[Authenticated request] --> B[Shell loads authorized snapshot]
    B --> C[Pure core validates and decides]
    C --> D{Decision}
    D -->|Rejected| E[Return domain error]
    D -->|Accepted| F[Shell posts with concurrency checks]
    F --> G[Atomic balances journal and outbox]
    F --> H[Conflict or uncertain outcome]
    G --> I[Return durable receipt]
```

The shell controls time, randomness, transactions, cancellation and external I/O. Supply timestamps and identifiers as explicit inputs when decisions depend on them. A pure core's output is a proposal, not proof of committed state. SQL constraints and transactional checks enforce authoritative invariants independently.

## 03. Capability comparison matrices

| Design | Best fit | Strength | Risk |
|---|---|---|---|
| Rich OO entity | Stateful domain lifecycle | Invariant ownership | Shared mutable state |
| Immutable record | Messages and snapshots | Value semantics | Shallow immutability |
| Pure function | Pricing and validation | Deterministic testing | Hidden effects in collaborators |
| Strategy object | Stateful/configured policy | Explicit contract | Excessive indirection |
| Higher-order function | Small algorithm variation | Compact composition | Opaque captures |
| Result type | Expected rejection | Explicit outcomes | Combinator proliferation |
| Exception | Unexpected technical failure | Preserves failure diagnostics | Misused for routine branches |
| LINQ | Declarative transformations | Readability and provider translation | Repeated queries or buffering |

| Criterion | OO-centric | Functional-centric | Hybrid |
|---|---|---|---|
| Identity/lifecycle | Natural | Explicit state transitions | Entity plus pure decisions |
| Effects | Methods may hide I/O | Explicit separation encouraged | Shell owns I/O |
| Testing | Fakes and contract tests | Input/output tests | Both |
| Concurrency | Requires synchronization | Immutable values ease sharing | DB still authoritative |
| Persistence | EF tracking natural | Explicit mappings | Class entities and record DTOs |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Design a business operation] --> B{Stable identity and lifecycle?}
    B -->|Yes| C[Entity or aggregate]
    B -->|No| D{Deterministic calculation?}
    D -->|Yes| E[Pure function and immutable values]
    D -->|No| F[Explicit effectful service]
    C --> G{Algorithm varies independently?}
    G -->|Yes| H[Compose strategy or delegate]
    G -->|No| I[Keep concrete behavior]
    E --> J{Expected rejection?}
    J -->|Yes| K[Result or explicit variant]
    J -->|No| L[Return ordinary value]
```

Use inheritance only after verifying substitutability. Use interfaces at meaningful external boundaries, not for every pure calculation. Select a record class when default invalid struct states or copying cost matter. Use a struct after measuring size, copying and boxing. Prefer a simple switch for a small stable set of alternatives rather than a plugin framework. Introduce generic combinators only after repeated use establishes a shared contract.

## 05. Practical implementation examples and laboratories

### Lab A — setup

Use a disposable SQL Server instance, .NET 10 SDK and a local development machine. Never execute setup against production. The API below is intentionally local-only and unauthenticated; all data is synthetic. Create an empty database named `OoFpDecisionLab`. Create a web project and xUnit project; pin an approved EF Core 10 patch rather than relying on floating versions in production.

```bash
dotnet new sln -n OoFpLab
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln add Bank.Api Bank.Tests
dotnet add Bank.Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add Bank.Tests reference Bank.Api
dotnet user-secrets init --project Bank.Api
dotnet user-secrets set 'ConnectionStrings:Bank' '<local SQL Server connection string>' --project Bank.Api
```

Replace the placeholder connection string with a valid local connection; trust a proper server certificate. User secrets are development convenience, not a production vault. For a larger solution extract Domain, Application and Infrastructure projects as in Guide 01. Here namespaces provide a smaller lab, not assembly-enforced boundaries.

### Lab B — immutable commands, Results and railway composition

Create `Bank.Api/Domain.cs`:

```csharp
namespace Bank.Domain;
public sealed record Error(string Code, string Message);
public abstract class Result<T>
{
    private Result() { }
    public sealed class Ok(T value) : Result<T> { public T Value { get; } = value; }
    public sealed class Fail(Error error) : Result<T> { public Error Error { get; } = error; }
    public Result<U> Map<U>(Func<T,U> f) => Bind(x => new Result<U>.Ok(f(x)));
    public Result<U> Bind<U>(Func<T,Result<U>> f) => this switch
    {
        Ok x => f(x.Value),
        Fail x => new Result<U>.Fail(x.Error),
        _ => throw new InvalidOperationException()
    };
}
public sealed record Transfer(int TenantId, Guid RequestId, long Source,
    long Destination, decimal Amount, string Currency);
public sealed record Receipt(Guid RequestId, decimal Amount);
public static class Rules
{
    public static Result<Transfer> Validate(Transfer t) =>
        t.TenantId <= 0 || t.RequestId == Guid.Empty || t.Source <= 0 ||
        t.Destination <= 0 || t.Source == t.Destination
        ? new Result<Transfer>.Fail(new("identity", "Invalid transfer identity"))
        : t.Amount <= 0 || t.Amount > 9999999999999999.99m ||
          decimal.Round(t.Amount,2) != t.Amount || t.Currency != "SGD"
        ? new Result<Transfer>.Fail(new("amount", "Invalid SGD amount"))
        : new Result<Transfer>.Ok(t);
    public static Result<decimal> Debit(decimal balance, decimal amount) =>
        amount > 0 && amount <= balance && decimal.Round(amount,2)==amount
        ? new Result<decimal>.Ok(balance-amount)
        : new Result<decimal>.Fail(new("funds", "Invalid amount or insufficient funds"));
}
```

`Map` transforms success; `Bind` chains a potentially failing operation; failure propagates without invoking the next function. Exceptions thrown by supplied delegates are deliberately not swallowed. These are fail-fast combinators, not validation-error accumulation. For independent field validation collect errors separately. Async operations need async combinators or explicit await; never use `.Result` to block on Task. `Result<T>` is an application type, not ASP.NET Core's `IResult`.

```mermaid
flowchart LR
    A[Input] --> B[Validate]
    B -->|OK| C[Calculate]
    C -->|OK| D[Plan]
    B -->|Fail| E[Domain error]
    C -->|Fail| E
```

### Lab C — SQL authority and transactional effects

Execute the following once in the empty lab database. The single-currency internal transfer is deliberately simplified: signed balance movements are not a complete general ledger chart of accounts. Opening balances are fixture state, not journal-derived balances.

```sql
USE OoFpDecisionLab;
GO
ALTER DATABASE OoFpDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId bigint NOT NULL,
 Balance decimal(18,2) NOT NULL CHECK (Balance >= 0),
 Version rowversion NOT NULL,
 PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.TransferReceipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId bigint NOT NULL, DestinationId bigint NOT NULL,
 Amount decimal(18,2) NOT NULL CHECK(Amount>0),
 CHECK(SourceId<>DestinationId),
 PRIMARY KEY(TenantId,RequestId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 LineNo tinyint NOT NULL CHECK(LineNo IN(1,2)), AccountId bigint NOT NULL,
 SignedAmount decimal(18,2) NOT NULL CHECK(SignedAmount<>0),
 PRIMARY KEY(TenantId,RequestId,LineNo),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.TransferReceipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 EventId uniqueidentifier NOT NULL UNIQUE,
 EventType varchar(64) NOT NULL, Payload nvarchar(max) NOT NULL CHECK(ISJSON(Payload)=1),
 CreatedUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
 PublishedUtc datetime2(7) NULL,
 PRIMARY KEY(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.TransferReceipt(TenantId,RequestId));
INSERT dbo.Account(TenantId,AccountId,Balance) VALUES(1,1,1000),(1,2,500),(2,1,200);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int, @RequestId uniqueidentifier, @Source bigint, @Destination bigint,
 @Amount decimal(18,2), @InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Procedure owns its transaction',1;
 IF @TenantId IS NULL OR @TenantId<=0 OR @RequestId IS NULL OR
    @RequestId='00000000-0000-0000-0000-000000000000' OR
    @Source IS NULL OR @Destination IS NULL OR @Source=@Destination OR
    @Source<=0 OR @Destination<=0 OR @Amount IS NULL OR @Amount<=0
    THROW 51001,'Invalid transfer',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @oldSource bigint,@oldDestination bigint,@oldAmount decimal(18,2);
  SELECT @oldSource=SourceId,@oldDestination=DestinationId,@oldAmount=Amount
  FROM dbo.TransferReceipt WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @oldAmount IS NOT NULL
  BEGIN
   IF @oldSource<>@Source OR @oldDestination<>@Destination OR @oldAmount<>@Amount
     THROW 51002,'Request payload mismatch',1;
   COMMIT; RETURN;
  END;
  DECLARE @first bigint=CASE WHEN @Source<@Destination THEN @Source ELSE @Destination END,
          @second bigint=CASE WHEN @Source<@Destination THEN @Destination ELSE @Source END,
          @b1 decimal(18,2),@b2 decimal(18,2);
  SELECT @b1=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@first;
  SELECT @b2=Balance FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@second;
  IF @b1 IS NULL OR @b2 IS NULL THROW 51003,'Account not found',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount
    WHERE TenantId=@TenantId AND AccountId=@Source AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51004,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51005,'Injected failure',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount
    WHERE TenantId=@TenantId AND AccountId=@Destination;
  INSERT dbo.TransferReceipt VALUES(@TenantId,@RequestId,@Source,@Destination,@Amount);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@Source,-@Amount),
    (@TenantId,@RequestId,2,@Destination,@Amount);
  INSERT dbo.Outbox(TenantId,RequestId,EventId,EventType,Payload)
   VALUES(@TenantId,@RequestId,NEWID(),'TransferPostedV1',
   (SELECT @TenantId AS tenantId,@RequestId AS requestId,@Source AS sourceId,
     @Destination AS destinationId,@Amount AS amount,'SGD' AS currency FOR JSON PATH,WITHOUT_ARRAY_WRAPPER));
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

The SQL parameter is already decimal(18,2); SQL conversion may round a caller's input before the procedure sees it. The API validates precision first; a production direct SQL contract must enforce precision before narrowing or accept integer minor units. Grant EXECUTE only to the posting identity; no direct table mutation. Deterministic account acquisition reduces but does not eliminate deadlocks. Retry whole operations with stable request identity after classification. Never generate a fresh request ID merely because commit acknowledgement is lost.

### Lab D — EF Core and ASP.NET Core imperative shell

Create `Bank.Api/Infrastructure.cs`:

```csharp
using Bank.Domain;
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;
namespace Bank.Infrastructure;
public sealed class AccountRow
{
    public int TenantId { get; set; }
    public long AccountId { get; set; }
    public decimal Balance { get; set; }
    public byte[] Version { get; set; } = [];
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<AccountRow> Accounts => Set<AccountRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var e=b.Entity<AccountRow>();
        e.ToTable("Account","dbo");
        e.HasKey(x=>new {x.TenantId,x.AccountId});
        e.Property(x=>x.Balance).HasPrecision(18,2);
        e.Property(x=>x.Version).IsRowVersion();
    }
}
public interface IPostingPort
{
    Task<Result<Receipt>> PostAsync(Transfer transfer,CancellationToken ct);
}
public sealed class SqlPostingPort(BankDb db) : IPostingPort
{
    public async Task<Result<Receipt>> PostAsync(Transfer t,CancellationToken ct)
    {
        try
        {
            await db.Database.ExecuteSqlInterpolatedAsync(
                $"EXEC dbo.PostTransfer @TenantId={t.TenantId}, @RequestId={t.RequestId}, @Source={t.Source}, @Destination={t.Destination}, @Amount={t.Amount}",ct);
            return new Result<Receipt>.Ok(new(t.RequestId,t.Amount));
        }
        catch(SqlException ex) when(ex.Number is 51001 or 51002 or 51003 or 51004)
        {
            return new Result<Receipt>.Fail(new($"sql-{ex.Number}","Transfer rejected"));
        }
    }
}
```

For the lab the port shares the infrastructure namespace; in production move it to Application and make the adapter depend inward. Do not enable automatic provider retries for this example without explicitly testing replay and ambiguous outcomes. Procedure owns the transaction; do not wrap this call in an EF transaction. SQL errors outside the classified domain set propagate. Cancellation is not proof that no commit occurred.

Replace `Bank.Api/Program.cs`:

```csharp
using Bank.Domain;
using Bank.Infrastructure;
using Microsoft.EntityFrameworkCore;
var builder=WebApplication.CreateBuilder(args);
builder.Services.AddDbContext<BankDb>(o=>o.UseSqlServer(
    builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Missing Bank connection")));
builder.Services.AddScoped<IPostingPort,SqlPostingPort>();
builder.Services.AddProblemDetails();
var app=builder.Build();
app.UseExceptionHandler();
app.MapPost("/transfers",async (Transfer t,IPostingPort port,CancellationToken ct)=>
{
    // Local synthetic lab only. Production tenant identity comes from verified claims.
    if(t.TenantId!=1) return Results.StatusCode(403);
    var valid=Rules.Validate(t);
    if(valid is Result<Transfer>.Fail bad)
        return Results.BadRequest(bad.Error);
    var result=await port.PostAsync(t,ct);
    return result switch
    {
        Result<Receipt>.Ok ok=>Results.Ok(ok.Value),
        Result<Receipt>.Fail fail=>Results.Conflict(fail.Error),
        _=>throw new InvalidOperationException()
    };
});
app.MapGet("/accounts",async (BankDb db,CancellationToken ct)=>
    await db.Accounts.AsNoTracking().Where(x=>x.TenantId==1)
        .OrderBy(x=>x.AccountId).Select(x=>new {x.AccountId,x.Balance}).ToListAsync(ct));
app.Run();
public partial class Program { }
```

The lab returns an explicit 403 status without an authentication handler; production must configure authentication and authorization. Run only on loopback: `dotnet run --project Bank.Api -- --urls http://127.0.0.1:5080`. Example request:

```bash
curl -X POST http://127.0.0.1:5080/transfers -H 'Content-Type: application/json' -d '{"tenantId":1,"requestId":"11111111-1111-1111-1111-111111111111","source":1,"destination":2,"amount":125.00,"currency":"SGD"}'
```

Expected first execution: source 875, destination 625, two postings and one outbox event. Repeating identical input returns the same receipt without balance changes. Same identity with another amount returns conflict. This is a minimal receipt, not a complete API status contract. Production distinguishes validation, not-found, business rejection, idempotency conflict and uncertain technical outcome; use sanitized Problem Details.

### Lab E — LINQ translation and materialization

In a scoped service with `BankDb db` and cancellation token:

```csharp
var q=db.Accounts.AsNoTracking().Where(a=>a.TenantId==1 && a.Balance>=100m)
    .OrderBy(a=>a.AccountId).Select(a=>new {a.AccountId,a.Balance});
Console.WriteLine(q.ToQueryString());
var rows=await q.ToListAsync(ct);
var rounded=rows.Select(a=>decimal.Round(a.Balance,0)).ToArray();
```

Inspect actual SQL and plans; the filter should be pushed to the database. `ToQueryString` is diagnostic output, not a guarantee of the final executed command. Moving `AsEnumerable()` before filtering can pull unnecessary data into the process. Never capture a scoped DbContext in a long-lived delegate or enumerate a query after its context is disposed. Do not run parallel EF operations on the same context.

### Lab F — unit and contract tests

Create `Bank.Tests/RulesTests.cs`:

```csharp
using Bank.Domain;
using Xunit;
public sealed class RulesTests
{
    [Theory]
    [InlineData(100,25,75)]
    [InlineData(100,100,0)]
    public void Debit_preserves_balance(int balance,int amount,int remaining)
        => Assert.Equal((decimal)remaining,Assert.IsType<Result<decimal>.Ok>(Rules.Debit(balance,amount)).Value);
    [Fact] public void Insufficient_funds_is_data()
        => Assert.IsType<Result<decimal>.Fail>(Rules.Debit(10,11));
    [Fact] public void Failed_bind_does_not_execute()
    {
        var called=false;
        var r=Rules.Debit(10,11).Bind(x=>{called=true;return new Result<int>.Ok(1);});
        Assert.IsType<Result<int>.Fail>(r); Assert.False(called);
    }
    [Fact] public void Same_account_rejected()
        => Assert.IsType<Result<Transfer>.Fail>(Rules.Validate(new(1,Guid.NewGuid(),1,1,1m,"SGD")));
}
```

Run `dotnet test`. Add tests for fractional cents, zero, negative, currency mismatch, default IDs, repeated deterministic inputs and value equality. The test flag intentionally observes whether a combinator called a delegate; it is not a production pure function.

### Lab G — failure injection and reconciliation

After Lab D, execute with a distinct request ID. Expected error 51005, no change to balances, no receipt/posting/outbox for this ID.

```sql
BEGIN TRY
 EXEC dbo.PostTransfer 1,'22222222-2222-2222-2222-222222222222',1,2,10,1;
 THROW 51999,'Expected failure did not occur',1;
END TRY
BEGIN CATCH
 IF ERROR_NUMBER()<>51005 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM dbo.TransferReceipt WHERE TenantId=1 AND RequestId='22222222-2222-2222-2222-222222222222') THROW 51998,'Partial receipt',1;
IF EXISTS(SELECT 1 FROM dbo.Posting WHERE TenantId=1 AND RequestId='22222222-2222-2222-2222-222222222222') THROW 51997,'Partial posting',1;
IF EXISTS(SELECT 1 FROM dbo.Outbox WHERE TenantId=1 AND RequestId='22222222-2222-2222-2222-222222222222') THROW 51996,'Partial outbox',1;
SELECT * FROM dbo.Account WHERE TenantId=1;
SELECT r.TenantId,r.RequestId FROM dbo.TransferReceipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.Amount,r.SourceId,r.DestinationId
HAVING COUNT(p.LineNo)<>2 OR SUM(p.SignedAmount)<>0
 OR SUM(CASE WHEN p.LineNo=1 AND p.AccountId=r.SourceId AND p.SignedAmount=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.LineNo=2 AND p.AccountId=r.DestinationId AND p.SignedAmount=r.Amount THEN 1 ELSE 0 END)<>1;
```

Reconciliation query should return no rows. Also compare each account against fixture opening balance plus its signed postings and ensure exactly one outbox per receipt. Zero net sum alone is not sufficient.

### Lab H — concurrent commands

Starting from balances 875 and 625 after Lab D, issue two independent requests of 600 from account 1 to 2 in separate sessions. Exactly one should commit; the other should reject for insufficient funds (or encounter a transient deadlock, requiring classified retry with same ID). Expected final balances 275 and 1225. Repeat identical IDs concurrently to verify one logical effect. Use independent connections; record error numbers and deadlock graphs. Never infer correctness from throughput alone.

### Lab I — OO/FP refactoring and benchmark

Before: a service reads current balance, calculates a fee from global configuration, mutates a DTO, issues separate SQL calls and publishes a message immediately. After: immutable command, explicit fee policy, pure decision, one atomic posting port, durable outbox. Compare behavior using the same fixture and failure cases. Do not use a fee quote in the lab posting procedure: its contract currently transfers exactly the specified amount, not amount plus fee.

Measure allocations, elapsed time, CPU, logical reads and p95 latency for realistic workloads; use warmup, repeated runs, same data and concurrency. Compare loops with LINQ only after preserving semantics, including ordering and null handling. Record results rather than assuming functional syntax is faster.

### Lab J — architecture verification and cleanup

Extract Domain.cs into a class library, Application port into a second project, infrastructure into a third. Add project references Domain <- Application <- Infrastructure; API references Application and Infrastructure for composition. In an xUnit architecture test inspect `typeof(Rules).Assembly.GetReferencedAssemblies()` and reject dependencies on `Microsoft.EntityFrameworkCore`, `Microsoft.AspNetCore`, `Microsoft.Data.SqlClient` and outer project names. Also enforce project-reference rules in CI: reflection alone does not catch unused references, reflection loading or every transitive dependency. Stop the API and drop the disposable database only after confirming its name and that it contains no important data. Remove local secrets and test artifacts.

## 06. Enterprise scenarios

| Scenario | Domain design | Functional design | Authoritative effects |
|---|---|---|---|
| Payment authorization | Payment lifecycle entity | Limit and fee decisions | Atomic reservation and receipt |
| Ledger posting | Journal aggregate | Signed posting construction | Balanced transaction and outbox |
| FX quote | Immutable quote record | Rate and rounding policy | Persist accepted quote/version |
| Settlement | Batch lifecycle | Group and reconcile facts | Durable checkpoints |
| Fraud screening | Decision policy interface | Score classification | Auditable manual review workflow |
| Customer onboarding | State machine | Validation and normalization | Identity and consent persistence |
| Reporting | Read-only projection | LINQ aggregation | Snapshot and freshness contract |

### Banking policy example: explicit time and version

```csharp
public sealed record Rate(decimal Factor, DateTimeOffset ValidUntil, string Version);
public static decimal? ConvertAmount(decimal amount, Rate rate, DateTimeOffset now) =>
    amount > 0 && rate.Factor > 0 && now < rate.ValidUntil
        ? decimal.Round(amount * rate.Factor, 2, MidpointRounding.ToEven)
        : null;
```

This example assumes two-decimal target currency and bounded inputs. Real FX requires currency-specific scale, rate direction, exact rounding rules, quote expiry, overflow handling and auditable policy versions. Persist the accepted rate and rounding outcome rather than recomputing historic transfers with current configuration.

### Hybrid architecture and boundaries

```mermaid
flowchart TD
    API[ASP.NET Core endpoints] --> APP[Application orchestration]
    APP --> CORE[Domain entities and pure policies]
    APP --> PORT[Application owned ports]
    SQL[EF Core and SQL adapters] --> PORT
    SQL --> DB[(SQL Server)]
    DB --> OUT[Outbox relay]
    OUT --> BROKER[Message broker]
    BROKER --> IN[Consumer inbox and projection]
```

Arrow direction in this diagram represents a mixture of calls and data flow, not a project-reference graph. Infrastructure implements application ports; the domain does not reference EF Core. Keep event contracts separate from internal record types. Outbox publication is at least once; consumers deduplicate transactionally. Separate transfer intent, committed accounting fact and external settlement outcome. An uncertain external outcome needs reconciliation, not blind compensation.

## 07. Performance, security and operations

### Cost and concurrency

| Risk | Diagnostic | Mitigation |
|---|---|---|
| Large immutable copies | Allocation profile, GC pause | Structural sharing or local builders |
| Closure allocations | Allocation profile | Static delegates where useful |
| Struct boxing/copying | Benchmark representative calls | Smaller types or reference semantics |
| Repeated LINQ execution | SQL command count and traces | Materialize at intentional boundary |
| N+1 queries | Per-request command count | Projection or explicit loading |
| Tracking growth | Context lifetime, allocation | Scoped context, read-only projections |
| Stale balance decisions | Concurrency tests | Conditional update/rowversion/locking |

Example capacity model: 500 requests/s with 8 KiB of managed allocations per request gives 4,096,000 bytes/s (about 3.91 MiB/s), excluding framework allocations. Little's law gives average in-flight work of 500 × 0.04 = 20 requests at 40 ms mean latency in steady state. Neither value is a measured benchmark or a sizing guarantee. Measure CPU, GC, pool saturation, SQL reads, log throughput, waits and p95/p99 latency together.

EF Core ExecuteUpdate executes immediately and bypasses tracking and automatic concurrency token checks. Multiple calls are not automatically a single transaction. If implementing a bulk alternative, use an explicit transaction, affected-row checks and a consistent retry policy. Do not mix tracked stale entities with bulk updates without refreshing state. The lab instead delegates the complete financial transaction to a stored procedure.

### Operational runbooks

| Trigger | Evidence | Mitigation | Verify |
|---|---|---|---|
| Duplicate request conflict | Durable receipt and payload | Return existing outcome or reject mismatch | One journal and event |
| SQL timeout/cancellation | Request ID, SQL telemetry | Resolve receipt on primary before retry | No duplicate debit |
| Deadlock | XE graph and error 1205 | Bounded full-operation retry with same ID | Reconcile and measure retries |
| Increased GC/CPU | Trace, allocation profile | Revert measured regression or reduce copying | Latency and allocation baseline |
| SQL query regression | Query Store, actual plan | Review translation and index changes | Reads, CPU and results |
| Outbox backlog | Oldest pending age and relay health | Recover relay with fenced leases | Deduplication and reconciliation |

Authorize tenant and account access using authenticated identity, never trust caller-provided TenantId. Apply composite tenant FKs, restricted database APIs and appropriate RLS; the local lab is not an authentication example. Use encrypted connections, managed identities where supported, protected secrets and least privilege. Avoid logging financial identifiers, SQL parameter values or personal data without explicit governance. Deploy compatible contracts with expand-contract migrations; verify backup restoration and failover. Follow SQL Server Handbook Guides 04, 06, 07, 10–13.

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Better approach |
|---|---|---|
| Public setters on rich entities | Invalid transitions | Behavior methods |
| Inheritance for code reuse only | Fragile subtype contracts | Composition |
| Unsupported base operations | LSP violation | Narrow capabilities |
| Record used as tracked entity by default | Identity confusion | Entity class |
| Record with mutable list exposed | Shallow immutability | Defensive copy/immutable collection |
| Mutable hash key | Unreachable dictionary entries | Stable immutable key |
| Struct constructor assumed universal | Invalid default state | Validate default or class |
| Struct assumed always stack allocated | Incorrect performance reasoning | Measure boxing and layout |
| Hidden clock/random in pure policy | Nondeterminism | Explicit input |
| Mutable global pricing configuration | Unrepeatable quotes | Versioned policy snapshot |
| Closure captures loop counter | Unexpected values | Capture local copy |
| Capturing DbContext in singleton | Lifetime violation | Scoped dependency |
| Async void business handler | Unobserved failures | Task-returning method |
| Blocking Task.Result | Thread starvation | await |
| Exception for ordinary rejection | Opaque business contract | Explicit Result |
| Catch all into Result.Fail | Hides technical uncertainty | Classify and preserve errors |
| Boolean plus nullable outcome fields | Contradictory state | Explicit variants |
| Assuming exhaustive record switches | Missing variants | Fallback and tests |
| Monad abstraction for every method | Learning and maintenance cost | Simple control flow |
| Unbounded LINQ materialization | Memory pressure | Filter/project/page in SQL |
| Deferred query after context disposal | Runtime failure | Materialize within scope |
| Client filtering large tables | Excessive I/O | Translatable expressions |
| Parallel operations on one DbContext | Unsupported concurrency | Independent contexts |
| Pure precheck treated as reservation | Overdraft race | Atomic authoritative check |
| Separate debit and credit commits | Partial financial effect | One transaction |
| Publish before commit | Phantom events | Transactional outbox |
| Fresh ID on retry | Duplicate posting | Stable request identity |
| Treat cancellation as rollback | Ambiguous outcome | Durable receipt reconciliation |

## 09. Testing and validation

Test properties, not only examples. For every valid debit, remaining = balance − amount and remaining >= 0. For invalid amount, no accepted decision. For every committed transfer, exact source and destination postings, one receipt and one outbox event. Include generated boundary values within decimal range and ensure arithmetic is performed in decimal, not binary floating point. For composition verify identity and associativity for pure total functions on the tested domain; exceptions and effects can invalidate algebraic reasoning. Test Map identity and Bind short circuit, not merely happy paths.

| Test | Expected evidence |
|---|---|
| Same record values | Value equality and matching hash |
| Class identity | Different instances not reference equal |
| Record with mutable collection | Demonstrates shallow copy risk |
| Default struct | Explicitly rejected where invalid |
| Closure loop | Correct captured values |
| Composition | Correct order of transformations |
| Currying and partial application | Same result as original function |
| Result.Map | Transformed success |
| Result.Bind failure | Delegate not invoked |
| Pattern variants | Every supported state mapped |
| Deferred enumeration | Reflects source change |
| Materialized snapshot | Unchanged after source addition |
| Zero/negative/fractional-cent amount | Rejected |
| Unsupported currency | Rejected |
| Identical accounts | Rejected |
| Full balance debit | Remaining zero |
| Insufficient funds | No committed effects |
| Duplicate identical request | Same receipt, single effect |
| Duplicate changed payload | Conflict |
| Missing account | Rejected |
| Concurrent debits | No negative balance |
| Injected failure after debit | Full rollback |
| Destination overflow | Full rollback |
| Lost commit acknowledgement | Stable ID resolves outcome |
| Tenant access | Deny unauthorized tenant/account |
| SQL query translation | Server filter and correct rows |
| Dependency rules | No forbidden references |
| Backup restore and replay | Exact financial reconciliation |

Use xUnit for pure tests, shared contract tests for fee/port implementations, real SQL Server for provider-specific behavior, and WebApplicationFactory for HTTP integration. In-memory providers cannot validate SQL Server locks, decimal conversion, constraints or stored procedures. Use independent disposable databases or deterministic fixture resets. Add architecture tests as in Lab J. Run mutation tests where practical to detect weak assertions; do not confuse coverage with correctness.

Benchmark worksheet (fill from actual runs): scenario, dataset, concurrency, runtime/package versions, warmup, median/p95/p99, allocations/op, GC, SQL commands/op, logical reads, error/retry count, invariant violations. Acceptance: zero invariant violations, approved latency/resource budgets, no unreviewed regressions. Thresholds must come from service objectives, not invented measurements.

## 10. Production readiness checklist

- [ ] Domain identity and value equality are explicit.
- [ ] Aggregate mutation APIs protect invariants.
- [ ] Inheritance contracts are substitutable.
- [ ] Composition boundaries reflect real variation.
- [ ] Immutable snapshots do not expose mutable members.
- [ ] Struct default and boxing risks reviewed.
- [ ] Pure policies receive time, rates and configuration explicitly.
- [ ] Delegate lifetimes and captures reviewed.
- [ ] Result variants distinguish expected rejection from technical failures.
- [ ] Public event discriminators and versions documented.
- [ ] LINQ execution and materialization boundaries reviewed.
- [ ] Provider translation tested against SQL Server.
- [ ] DbContext scoped and never shared concurrently.
- [ ] Database transaction ownership explicit.
- [ ] Decimal scale validated before narrowing.
- [ ] Concurrent debit invariants enforced in database.
- [ ] Idempotency keys stable and payload checked.
- [ ] Outbox and business effects atomic.
- [ ] Consumer deduplication and replay tested.
- [ ] Tenant and account authorization verified.
- [ ] TLS, secret storage and database roles approved.
- [ ] Logs and traces comply with data classification.
- [ ] Unit, integration, contract and architecture tests pass.
- [ ] Fault injection and ambiguous outcome recovery tested.
- [ ] Performance baselines measured with representative workloads.
- [ ] Schema evolution and rollback/roll-forward rehearsed.
- [ ] Restore and financial reconciliation tested.
- [ ] ADR approved by domain, security and operations owners.

## 11. Architecture Decision Record

### ADR-BE-004 — Hybrid OO and functional design

**Status:** Proposed. **Context:** Banking backend contains long-lived business entities, deterministic calculations, and transactionally coupled financial effects. Guide 01 proposes a modular monolith; Guide 02 establishes DDD boundaries; Guide 03 establishes selective SOLID and controlled dependencies.

**Decision:** Use entity classes for identity and lifecycle, immutable records for commands and snapshots, pure functions for deterministic decisions, explicit result variants for expected rejection, and an imperative application shell for authorization, I/O and transaction orchestration. Prefer composition and narrow ports; use inheritance only for verified behavioral substitution. Keep SQL Server authoritative for concurrent financial invariants. Use EF Core for appropriate querying and persistence, and a restricted stored procedure for the lab's atomic transfer.

**Alternatives:** OO-only rich entities (good encapsulation but effects can become hidden); functional-only immutable state transitions (explicit decisions but persistence/lifecycle mapping overhead); transaction scripts for simple CRUD (low overhead but unsuitable for complex shared invariants). Select per use case rather than impose one style universally.

**Consequences:** Improved deterministic tests and explicit failure contracts; additional mapping and result handling; need for clear effect ownership and consistent terminology. No claim of performance gain until measured. Revisit if abstraction cost grows, EF mapping becomes brittle or independent service requirements change.

**Acceptance evidence:** Tests in section 09, architecture reference checks, concurrent debit and duplicate request tests, rollback and receipt reconciliation, measured performance budgets, reviewed security and recovery design.

### Reusable ADR template

```text
ADR identifier / title / status / date / owners
Context and business invariants
Constraints and quality attribute priorities
Alternatives with evidence and trade-offs
Decision and scope
Dependency and transaction boundaries
Security, failure, recovery and migration contracts
Consequences and residual risks
Acceptance tests and measurable thresholds
Review triggers and superseding decisions
```

## 12. Official references and further reading

Microsoft Learn references for implementation and language semantics (the first twelve below were surfaced during research; additional links are further-reading starting points):

1. [Classes, structs and records](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/object-oriented/)
2. [Record types](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/builtin-types/record)
3. [Equality comparisons](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/expressions/equality)
4. [Structs](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/structs)
5. [Delegates and lambdas](https://learn.microsoft.com/en-us/dotnet/csharp/fundamentals/types/delegates-lambdas)
6. [Refactoring into pure functions](https://learn.microsoft.com/en-us/dotnet/standard/linq/refactor-pure-functions)
7. [F# functions (currying and composition concepts)](https://learn.microsoft.com/en-us/dotnet/fsharp/language-reference/functions/)
8. [DbContext lifetime](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
9. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/modeling/concurrency)
10. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
11. [ExecuteUpdate and ExecuteDelete](https://learn.microsoft.com/en-us/ef/core/saving/execute-insert-update-delete)
12. [SQL Server provider](https://learn.microsoft.com/en-us/ef/core/providers/sql-server/)
13. [Pattern matching](https://learn.microsoft.com/en-us/dotnet/csharp/language-reference/operators/patterns)
14. [C# 14 changes](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14)
15. [LINQ introduction](https://learn.microsoft.com/en-us/dotnet/csharp/linq/)
16. [EF Core client evaluation](https://learn.microsoft.com/en-us/ef/core/querying/client-eval)
17. [ASP.NET Core dependency injection](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/dependency-injection?view=aspnetcore-10.0)
18. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
19. [EF Core testing](https://learn.microsoft.com/en-us/ef/core/testing/)
20. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)

Handbook connections: Guide 01 Backend Architecture & Design Patterns, Guide 02 Domain-Driven Design, Guide 03 SOLID & Software Design Principles; SQL Server Guides 04, 05, 06, 07, 10, 11, 12 and 13. Next: Guide 05 Dependency Injection & IoC.

**Validation boundary:** Structural checks only; execute the labs and render Mermaid in the target repository before accepting the guide as an implementation standard. No benchmark results have been fabricated.
