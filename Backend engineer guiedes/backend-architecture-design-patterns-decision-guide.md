# Backend Architecture & Design Patterns — Decision Guide

**Backend Engineering Handbook · Phase 02 · Guide 01**  
**Baseline:** C# / .NET 10 LTS, ASP.NET Core, SQL Server 2022 (compatibility 160).  
**Audience:** Backend developers, architects, DBAs, platform engineers and reviewers.  
**Status:** Educational reference; proposed architecture, not a certified banking implementation. Code is statically authored, not executed. Examples use an isolated disposable database and synthetic data.

> Architecture is the deliberate allocation of responsibilities, dependencies, data ownership and failure boundaries. Start with the smallest design that protects the business invariants and satisfies measurable quality attributes.

## 01. Core principles and mental models

### 1.1 Separate the architectural dimensions

Do not compare every architecture name as if it were an exclusive alternative. A single deployment can be a modular monolith, use hexagonal boundaries, organize its application code into vertical slices and deploy across web and database tiers.

| Dimension | Question | Examples |
|---|---|---|
| Logical responsibility | Who owns the decision? | Domain, application, delivery, persistence |
| Source dependency | Which code may reference which code? | Dependency inversion, inward references |
| Organization | Where do related changes live? | Feature folders, layer folders, modules |
| Deployment | What is independently released? | Monolith, microservices |
| Physical topology | Where does code execute? | Single tier, web/app/database tiers |
| Data authority | Who may mutate a business fact? | Ledger module, payment service |
| Consistency | Which effects must commit together? | Local ACID, asynchronous projection, saga |

A layer is a logical separation; a tier is a separately running or network-separated physical boundary. A project is a compile-time boundary; a namespace or folder is mostly a convention. A process is a runtime failure boundary. A bounded context is a semantic boundary, not automatically a process or project.

### 1.2 Design principles

- High cohesion: place rules that change together close together. Low coupling: minimize knowledge about unrelated components.
- Encapsulation: expose operations that preserve invariants rather than mutable state.
- Dependency inversion (DIP): policies and details depend on abstractions owned by the policy boundary. Dependency injection (DI) is a construction mechanism, not the principle itself.
- Separation of concerns: HTTP status mapping belongs to delivery; transaction orchestration to application/persistence boundary; business decisions to the domain or authoritative transactional operation.
- Information hiding: the caller knows what a port promises, not how it is implemented.
- Explicit contracts: define cancellation, errors, idempotency, ordering, consistency and authorization, not just method signatures.
- Evolutionary architecture: start with reversible decisions and retain the ability to extract modules.
- Avoid speculative abstractions. A stable CRUD endpoint does not necessarily need a domain aggregate, mediator, repository and unit-of-work wrapper.

### 1.3 Running case: a banking transfer

Two accounts belong to the same tenant and currency. A transfer must have a positive amount at supported precision, distinct accounts, sufficient available funds, balanced signed postings, one durable request identity and one publication intent. Neither half of a transfer may commit alone. An authenticated user must be authorized for the relevant tenant and account. An HTTP timeout does not establish that the transaction failed.

The lab models SGD only, no fees, overdrafts, holds or FX. The ledger is authoritative for movements, and balances are a synchronous projection from opening balances plus postings. The lab uses SQL for concurrency-sensitive accounting rules and C# for request validation/orchestration; this is a deliberate hybrid, not a demonstration of a fully rich domain model.

### 1.4 Quality attributes as scenarios

| Attribute | Stimulus | Expected response and measure (illustrative) |
|---|---|---|
| Correctness | Concurrent debits | No negative balance or duplicate posting |
| Availability | Application instance exits | Healthy instance accepts new requests; in-flight requests reconciled |
| Performance | Peak 500 transfers/s | p95 under 200 ms at representative skew |
| Modifiability | Add transfer limit | Change one owning module plus tests and contract if needed |
| Security | Cross-tenant request | Denied; no disclosure or side effect |
| Recoverability | Database failure | Demonstrated recovery within approved RPO/RTO |

## 02. Architecture and internal mechanisms

### 2.1 Traditional layered architecture

```mermaid
flowchart TD
  UI[HTTP / Presentation] --> BL[Business services]
  BL --> DAL[Data access]
  DAL --> DB[(SQL Server)]
```

Presentation translates requests; business layer implements use cases; data access encapsulates SQL. Closed layers require adjacent-layer calls; open layers allow skipping layers under explicit policy. In the conventional form the business layer may reference concrete persistence code, making infrastructure replacement and isolated testing harder. Inverted layered designs fix that dependency without discarding layering.

Typical project layout:

```text
Bank.Api/
Bank.Services/Transfers/TransferService.cs
Bank.Data/TransferDataAccess.cs
Bank.Tests/
```

Choose for small teams, simple CRUD or existing applications with predictable responsibilities. Avoid pass-through layers that merely forward every parameter. A physical database server does not require a separate business service process.

### 2.2 N-tier architecture

```mermaid
flowchart LR
  Client -->|HTTPS| Web[Web tier]
  Web -->|Internal authenticated API| App[Application tier]
  App -->|TDS over TLS| SQL[(Database tier)]
```

Physical tiers allow independent capacity and network controls but add serialization, network latency, partial failures, credentials and deployment coordination. Deploy a separate application tier only for measurable isolation, scaling or organizational reasons. A three-project solution running in one process is not three physical tiers. Never expose SQL Server directly to untrusted clients.

### 2.3 Clean Architecture

```mermaid
flowchart TD
  Api[API / Delivery] --> Application[Application use cases]
  Infrastructure[SQL / Messaging adapters] --> Application
  Application --> Domain[Domain model]
  Api -. composition root .-> Infrastructure
```

Arrows are compile-time references, not runtime flow. The inner business code does not reference ASP.NET Core, SQL client, EF Core or external messaging libraries. Application contracts describe required capabilities; infrastructure implements them. The API composition root is allowed to know concrete implementations to register them, but endpoints should use application interfaces/use cases rather than concrete data access.

The runtime path can still run outward from an application handler to SQL. Inversion concerns the direction of code dependencies, not the direction of execution. Framework-free domain objects improve testability but do not by themselves enforce correct concurrency or durable transactions.

### 2.4 Onion Architecture

The center contains domain concepts and rules; surrounding application services coordinate use cases; outer adapters implement persistence and delivery. References point inward. Compared with Clean Architecture, Onion emphasizes the domain at the center; the patterns overlap substantially and no universal project count distinguishes them.

```mermaid
flowchart LR
  Web[Delivery] --> UseCases[Application services]
  Persistence[Persistence] --> UseCases
  UseCases --> Model[Domain entities and value objects]
```

Use a rich model for meaningful behavior, not merely to create wrapper classes. Keep persistence concerns outside the domain where practical; design mapping around real aggregate boundaries rather than table-by-table mechanical repositories.

### 2.5 Hexagonal Architecture — Ports and Adapters

```mermaid
flowchart LR
  HTTP[HTTP adapter] --> Input[Inbound use-case port]
  Job[Batch adapter] --> Input
  Input --> Core[Application and domain]
  Core --> Output[Outbound transfer port]
  SQL[SQL adapter] -. implements .-> Output
  Fake[Test adapter] -. implements .-> Output
  SQL --> DB[(SQL Server)]
```

An inbound (driving) adapter invokes a use case; an outbound (driven) adapter supplies a capability. A port may be an interface, a public method, or an explicit contract. Define ports using business semantics (PostTransfer) rather than leaking SqlConnection, IQueryable or HTTP response types. Fake adapters are useful for isolated tests but do not prove SQL semantics. A hexagon need not have six ports or six projects.

### 2.6 Vertical Slice Architecture

```mermaid
flowchart TD
  HTTP[HTTP routing] --> Create[Transfers / Create]
  HTTP --> Lookup[Transfers / Get]
  HTTP --> History[Accounts / History]
  Create --> Core[Owned domain rules]
  Create --> Store[Transfer port]
  Lookup --> Read[Read adapter]
  History --> Read
```

A slice groups the request, validation, handler, response and tests for one use case. It reduces change scattering, not necessarily project count. Slices may use direct EF Core for simple reads, an application port for complex writes, and shared domain rules where invariants demand reuse. A mediator library is optional. Avoid sharing all internals between slices or duplicating accounting rules across them. This guide combines feature-centric application slices with inward dependencies.

### 2.7 Modular monolith

One deployable backend with explicit business modules (Ledger, Payments, Customers, Settlement). Each owns tables, schema migrations and public contracts. Modules communicate through narrow APIs or events. In-process synchronous calls are cheaper and simpler than remote calls, but still require ownership discipline. A shared database can support local transactions where an explicitly owned invariant spans modules; avoid implicit cross-module table writes. Independent deployment is not a property of a modular monolith.

```mermaid
flowchart TD
  Host[Single ASP.NET Core host] --> P[Payments module]
  Host --> L[Ledger module]
  Host --> C[Customers module]
  P -->|Public ledger contract| L
  P --> PD[(payments schema)]
  L --> LD[(ledger schema)]
  C --> CD[(customers schema)]
```

### 2.8 Microservices

```mermaid
flowchart LR
  Gateway[Gateway] --> Payments[Payment service]
  Payments -->|Idempotent command| Ledger[Ledger service]
  Payments --> PDB[(Payment database)]
  Ledger --> LDB[(Ledger database + outbox)]
  LDB --> Relay[Relay]
  Relay --> Broker[Broker]
  Broker --> Reporting[Reporting consumer + inbox]
  Reporting --> RDB[(Read database)]
```

Independent releases and data ownership are meaningful advantages only if teams can operate the services independently. Databases may share physical hardware but credentials, schemas and mutation ownership must remain separate. Cross-service failures require deadlines, bounded retries, durable state, idempotency and reconciliation. A synchronous network chain of tiny services with coordinated deployments is a distributed monolith. Avoid splitting debit and credit across services simply because they are two accounts; the Ledger context owns the atomic accounting operation.

### 2.9 Domain-centric vs feature-centric structure

| Structure | Benefits | Risks |
|---|---|---|
| Package by layer | Consistent technical placement | One feature spans many folders; broad service classes |
| Package by feature | Change locality, ownership | Duplicate rules; inconsistent cross-cutting concerns |
| Domain-centric | Explicit business vocabulary and invariants | Excessive modeling for CRUD |
| Module first, feature inside | Ownership and change locality | Requires explicit contract governance |

Recommended target layout (start with only needed modules):

```text
src/
  Bank.Api/                     # composition root and delivery adapters
  Bank.Domain/                  # domain concepts, no infrastructure references
  Bank.Application/
    Transfers/Post/             # request, port, use case
    Transfers/Get/              # query use case
  Bank.Infrastructure/
    Sql/                        # SQL adapter
    Messaging/                  # outbox relay adapter (future)
  Modules/                      # future extraction, each with its own internals
    Settlement/
    Customers/
tests/
  Bank.Tests/                   # unit and architecture checks
  Bank.IntegrationTests/         # real SQL and HTTP tests (future)
db/
  001-baseline.sql
  002-transfer-api.sql
docs/adr/
```

For a larger modular monolith use module-specific Domain/Application/Infrastructure projects rather than a universal shared domain. Shared kernel should be tiny, stable and explicitly jointly owned.

## 03. Capability comparison matrices

| Architecture | Main axis | Good fit | Main cost | Does not guarantee |
|---|---|---|---|---|
| Layered | Responsibilities | CRUD, conventional apps | Change scattering | Inward dependencies |
| N-tier | Runtime topology | Network or compute isolation | Network failures | Clean code |
| Clean | Dependency direction | Complex rules, testability | More contracts | Correct transactions |
| Onion | Domain centrality | Rich domain model | Mapping/model complexity | Modularity |
| Hexagonal | Explicit ports | Multiple adapters, test seams | Contract design | Independent releases |
| Vertical slice | Change locality | Many distinct use cases | Duplication risk | Domain integrity |
| Modular monolith | Module ownership | Coordinated team/product | Shared deployment | Runtime isolation |
| Microservices | Independent deployment | Different scaling/ownership needs | Distributed failure and operations | Loose coupling |

| Decision | Default | Change default when |
|---|---|---|
| Domain dependency | No framework references | Simple CRUD deliberately uses persistence model |
| Data access | EF Core or parameterized SQL based on workload | Measured query/transaction needs justify another adapter |
| Repository | Use meaningful use-case port | Aggregate persistence needs stable domain-oriented contract |
| Cross-module read | Public query contract or owned projection | Approved reporting access with explicit coupling |
| Cross-module write | Owner's command API | Never bypass owner merely for convenience |
| Integration | Local call within process | Independent delivery or durable async requirements |
| Transaction | Single authoritative database boundary | Long-running external workflow requires saga |
| Read consistency | Authoritative read when correctness requires it | Derived data acceptable with stated freshness |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A[Identify business invariant and ownership] --> B{Independent release or isolation required?}
  B -->|No| C[Modular monolith or simple monolith]
  B -->|Yes| D{Can data ownership and failure contracts be separated?}
  D -->|No| C
  D -->|Yes| E[Evaluate microservices]
  C --> F{Complex business rules?}
  E --> F
  F -->|Yes| G[Domain-centric core with ports]
  F -->|No| H[Simple feature or layered CRUD]
  G --> I[Organize use cases into slices where useful]
  H --> I
  I --> J[Validate security, correctness, performance and recovery]
```

Score candidate architectures against actual requirements rather than choosing a fashionable pattern. Example scoring (1 poor, 5 strong; illustrative, not benchmark data):

| Criterion | Weight | Modular monolith | Microservices |
|---|---:|---:|---:|
| Local financial consistency | 35 | 5 | 3 |
| Independent deployment | 20 | 2 | 5 |
| Operational simplicity | 25 | 5 | 2 |
| Independent scaling | 20 | 3 | 5 |
| Weighted score / 5 | 100 | 4.00 | 3.55 |

The scores assume a small team and coupled ledger invariants. Reassess with different constraints. Use evidence: deployment coordination time, measured resource contention, incident blast radius, ownership conflicts and compliance boundaries.

### Dependency rule enforcement

| Project | Allowed project references |
|---|---|
| Domain | None |
| Application | Domain |
| Infrastructure | Application (transitive Domain allowed) |
| API | Application, Infrastructure (composition root) |
| Tests | Subjects under test |

Avoid a Common project used as a backdoor. Reject cyclic references and forbid infrastructure types in public application signatures. Review dynamic/reflection-based dependencies too: a project graph alone cannot enforce runtime behavior or SQL ownership.

## 05. Practical implementation examples and laboratories

### Lab A — Create the solution

Prerequisites: .NET 10 SDK, SQL Server 2022 Developer for non-production, current compatible Microsoft.Data.SqlClient package, sqlcmd or SSMS. Use a dedicated database and trusted TLS configuration. Pin reviewed package versions in source control and commit lock files for reproducible builds. Commands below use current CLI templates and resolve package versions at setup; record the resolved versions before sharing results.

```bash
mkdir BankLab && cd BankLab
dotnet new sln -n Bank
dotnet new classlib -n Bank.Domain -o src/Bank.Domain -f net10.0
dotnet new classlib -n Bank.Application -o src/Bank.Application -f net10.0
dotnet new classlib -n Bank.Infrastructure -o src/Bank.Infrastructure -f net10.0
dotnet new web -n Bank.Api -o src/Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -o tests/Bank.Tests -f net10.0
dotnet sln add src/Bank.Domain src/Bank.Application src/Bank.Infrastructure src/Bank.Api tests/Bank.Tests
dotnet add src/Bank.Application reference src/Bank.Domain
dotnet add src/Bank.Infrastructure reference src/Bank.Application
dotnet add src/Bank.Api reference src/Bank.Application src/Bank.Infrastructure
dotnet add tests/Bank.Tests reference src/Bank.Application
dotnet add src/Bank.Infrastructure package Microsoft.Data.SqlClient
```

Add the following files in the indicated projects. Default template class files may be removed. Use separate SQL batches where GO appears; GO is a client batch separator, not T-SQL.

### Lab B — Domain value and application port

`src/Bank.Domain/Transfer.cs`

```csharp
namespace Bank.Domain;

public sealed record Transfer
{
    public int TenantId { get; }
    public Guid RequestId { get; }
    public long FromAccount { get; }
    public long ToAccount { get; }
    public decimal Amount { get; }

    private Transfer(int tenant, Guid request, long from, long to, decimal amount)
        => (TenantId, RequestId, FromAccount, ToAccount, Amount)
         = (tenant, request, from, to, amount);

    public static Transfer Create(int tenant, Guid request, long from, long to, decimal amount)
    {
        if (tenant <= 0 || request == Guid.Empty || from <= 0 || to <= 0 || from == to
            || amount <= 0 || amount > 9999999999999999.99m
            || decimal.Round(amount, 2) != amount)
            throw new ArgumentException("Invalid transfer.");
        return new Transfer(tenant, request, from, to, amount);
    }
}
```

`src/Bank.Application/Transfers/PostTransfer.cs`

```csharp
using Bank.Domain;
namespace Bank.Application.Transfers;

public sealed record TransferReceipt(Guid RequestId, bool Replayed);
public enum FailureKind { InsufficientFunds, AccountUnavailable, RequestConflict }
public sealed class TransferRejected(FailureKind kind) : Exception(kind.ToString())
{
    public FailureKind Kind { get; } = kind;
}
public interface ITransferStore
{
    Task<TransferReceipt> PostAsync(Transfer transfer, CancellationToken ct);
}
public sealed class PostTransfer(ITransferStore store)
{
    public Task<TransferReceipt> ExecuteAsync(int tenant, Guid request,
        long from, long to, decimal amount, CancellationToken ct)
        => store.PostAsync(Transfer.Create(tenant, request, from, to, amount), ct);
}
```

The handler is deliberately small: the domain validates value-level invariants and the SQL adapter enforces concurrent accounting. A more complex domain may add business policies and richer types. Do not introduce a second inconsistent balance decision in C#.

### Lab C — Authoritative SQL Server transaction

Run once on an isolated instance. The schema uses one currency and one tenant fixture. In production, authorize account access, implement opening journal entries, append-only privileges, currency-specific rules, approvals and retention. SQL uses decimal(18,2); the C# boundary validates scale before conversion. SQL callers with higher precision must validate before binding to this scale.

```sql
CREATE DATABASE BackendArchitectureLab;
GO
ALTER DATABASE BackendArchitectureLab SET COMPATIBILITY_LEVEL = 160;
GO
USE BackendArchitectureLab;
GO
CREATE SCHEMA ledger AUTHORIZATION dbo;
GO
CREATE TABLE ledger.Account (
  TenantId int NOT NULL,
  AccountId bigint NOT NULL,
  OpeningBalance decimal(18,2) NOT NULL CHECK (OpeningBalance >= 0),
  Balance decimal(18,2) NOT NULL CHECK (Balance >= 0),
  CONSTRAINT PK_Account PRIMARY KEY (TenantId, AccountId)
);
CREATE TABLE ledger.Transfer (
  TenantId int NOT NULL,
  RequestId uniqueidentifier NOT NULL,
  FromAccount bigint NOT NULL,
  ToAccount bigint NOT NULL,
  Amount decimal(18,2) NOT NULL CHECK (Amount > 0),
  CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
  CONSTRAINT PK_Transfer PRIMARY KEY (TenantId, RequestId),
  CONSTRAINT CK_Transfer_Distinct CHECK (FromAccount <> ToAccount),
  FOREIGN KEY (TenantId, FromAccount) REFERENCES ledger.Account(TenantId, AccountId),
  FOREIGN KEY (TenantId, ToAccount) REFERENCES ledger.Account(TenantId, AccountId)
);
CREATE TABLE ledger.Posting (
  TenantId int NOT NULL,
  RequestId uniqueidentifier NOT NULL,
  LineNo tinyint NOT NULL CHECK (LineNo IN (1,2)),
  AccountId bigint NOT NULL,
  SignedAmount decimal(18,2) NOT NULL CHECK (SignedAmount <> 0),
  PRIMARY KEY (TenantId, RequestId, LineNo),
  FOREIGN KEY (TenantId, RequestId) REFERENCES ledger.Transfer(TenantId, RequestId),
  FOREIGN KEY (TenantId, AccountId) REFERENCES ledger.Account(TenantId, AccountId)
);
CREATE TABLE ledger.Outbox (
  EventId uniqueidentifier NOT NULL PRIMARY KEY,
  TenantId int NOT NULL,
  RequestId uniqueidentifier NOT NULL,
  EventType varchar(80) NOT NULL,
  Payload nvarchar(max) NOT NULL CHECK (ISJSON(Payload)=1),
  CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
  PublishedUtc datetime2(3) NULL,
  UNIQUE (TenantId, RequestId),
  FOREIGN KEY (TenantId, RequestId) REFERENCES ledger.Transfer(TenantId, RequestId)
);
CREATE INDEX IX_Posting_Account ON ledger.Posting(TenantId, AccountId)
 INCLUDE (SignedAmount);
INSERT ledger.Account VALUES (1,101,1000,1000),(1,102,500,500),(2,101,900,900);
GO
CREATE OR ALTER PROCEDURE ledger.PostTransfer
  @TenantId int, @RequestId uniqueidentifier,
  @FromAccount bigint, @ToAccount bigint, @Amount decimal(18,2)
AS
BEGIN
  SET NOCOUNT ON;
  SET XACT_ABORT ON;
  IF @@TRANCOUNT <> 0 THROW 51000, 'Procedure requires transaction ownership', 1;
  IF @TenantId IS NULL OR @TenantId <= 0 OR @RequestId IS NULL
      OR @RequestId = '00000000-0000-0000-0000-000000000000'
      OR @FromAccount IS NULL OR @ToAccount IS NULL
      OR @FromAccount <= 0 OR @ToAccount <= 0 OR @FromAccount = @ToAccount
      OR @Amount IS NULL OR @Amount <= 0
    THROW 51001, 'Invalid transfer', 1;
  BEGIN TRY
    BEGIN TRAN;
    DECLARE @oldFrom bigint, @oldTo bigint, @oldAmount decimal(18,2);
    SELECT @oldFrom=FromAccount, @oldTo=ToAccount, @oldAmount=Amount
    FROM ledger.Transfer WITH (UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND RequestId=@RequestId;
    IF @oldFrom IS NOT NULL
    BEGIN
      IF @oldFrom<>@FromAccount OR @oldTo<>@ToAccount OR @oldAmount<>@Amount
        THROW 51004, 'Request payload conflict', 1;
      COMMIT;
      SELECT @RequestId AS RequestId, CAST(1 AS bit) AS Replayed;
      RETURN;
    END;
    DECLARE @low bigint=CASE WHEN @FromAccount<@ToAccount THEN @FromAccount ELSE @ToAccount END;
    DECLARE @high bigint=CASE WHEN @FromAccount>@ToAccount THEN @FromAccount ELSE @ToAccount END;
    DECLARE @lowBalance decimal(18,2), @highBalance decimal(18,2);
    SELECT @lowBalance=Balance FROM ledger.Account WITH (UPDLOCK,HOLDLOCK)
      WHERE TenantId=@TenantId AND AccountId=@low;
    SELECT @highBalance=Balance FROM ledger.Account WITH (UPDLOCK,HOLDLOCK)
      WHERE TenantId=@TenantId AND AccountId=@high;
    IF @lowBalance IS NULL OR @highBalance IS NULL
      THROW 51003, 'Account unavailable', 1;
    UPDATE ledger.Account SET Balance=Balance-@Amount
      WHERE TenantId=@TenantId AND AccountId=@FromAccount AND Balance>=@Amount;
    IF @@ROWCOUNT<>1 THROW 51002, 'Insufficient funds', 1;
    UPDATE ledger.Account SET Balance=Balance+@Amount
      WHERE TenantId=@TenantId AND AccountId=@ToAccount;
    IF @@ROWCOUNT<>1 THROW 51003, 'Account unavailable', 1;
    INSERT ledger.Transfer(TenantId,RequestId,FromAccount,ToAccount,Amount)
      VALUES(@TenantId,@RequestId,@FromAccount,@ToAccount,@Amount);
    INSERT ledger.Posting VALUES
      (@TenantId,@RequestId,1,@FromAccount,-@Amount),
      (@TenantId,@RequestId,2,@ToAccount,@Amount);
    INSERT ledger.Outbox(EventId,TenantId,RequestId,EventType,Payload)
      SELECT NEWID(),@TenantId,@RequestId,'TransferPosted.v1',
        (SELECT @TenantId AS tenantId,@RequestId AS requestId,
          @FromAccount AS fromAccount,@ToAccount AS toAccount,@Amount AS amount
         FOR JSON PATH, WITHOUT_ARRAY_WRAPPER);
    COMMIT;
    SELECT @RequestId AS RequestId, CAST(0 AS bit) AS Replayed;
  END TRY
  BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
  END CATCH;
END;
GO
CREATE ROLE transfer_executor;
GRANT EXECUTE ON OBJECT::ledger.PostTransfer TO transfer_executor;
-- Provision a dedicated application user and add to this role separately.
-- Do not grant direct writes to ledger tables.
```

`UPDLOCK,HOLDLOCK` protects the request identity including an absent-key range and serializes account writers. Consistent account acquisition reduces but does not eliminate deadlocks (other indexes, FK checks and key ranges matter). The procedure requires no ambient transaction; if a caller violates that contract with XACT_ABORT ON, the thrown error can affect the caller's transaction. Reject ambient transactions in the adapter or composition policy. No external calls occur inside the transaction. The database role restricts operations but does not prove tenant authorization: a shared application identity is trusted to pass verified tenant IDs. Production requires independent enforcement according to threat model, including account entitlement checks.

### Lab D — SQL adapter and composition root

`src/Bank.Infrastructure/SqlTransferStore.cs`

```csharp
using System.Data;
using Bank.Application.Transfers;
using Bank.Domain;
using Microsoft.Data.SqlClient;
namespace Bank.Infrastructure;

public sealed class SqlTransferStore(string connectionString) : ITransferStore
{
    public async Task<TransferReceipt> PostAsync(Transfer t, CancellationToken ct)
    {
        await using var connection = new SqlConnection(connectionString);
        await connection.OpenAsync(ct);
        using var command = new SqlCommand("ledger.PostTransfer", connection)
        { CommandType = CommandType.StoredProcedure, CommandTimeout = 15 };
        command.Parameters.Add("@TenantId", SqlDbType.Int).Value = t.TenantId;
        command.Parameters.Add("@RequestId", SqlDbType.UniqueIdentifier).Value = t.RequestId;
        command.Parameters.Add("@FromAccount", SqlDbType.BigInt).Value = t.FromAccount;
        command.Parameters.Add("@ToAccount", SqlDbType.BigInt).Value = t.ToAccount;
        var amount = command.Parameters.Add("@Amount", SqlDbType.Decimal);
        amount.Precision = 18; amount.Scale = 2; amount.Value = t.Amount;
        try
        {
            await using var reader = await command.ExecuteReaderAsync(ct);
            if (!await reader.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
            return new(reader.GetGuid(0), reader.GetBoolean(1));
        }
        catch (SqlException ex) when (ex.Number is 51002 or 51003 or 51004)
        {
            throw new TransferRejected(ex.Number switch
            {
                51002 => FailureKind.InsufficientFunds,
                51003 => FailureKind.AccountUnavailable,
                _ => FailureKind.RequestConflict
            });
        }
    }
}
```

Use one connection per operation, rely on pooling and dispose promptly. Parameter typing avoids string concatenation and unwanted implicit conversions. The adapter intentionally does not auto-retry. Timeout, cancellation and connection errors may leave unknown commit outcomes; the client must retain the same RequestId and resolve or replay that request. A different ID can create a second transfer.

`src/Bank.Api/Program.cs` — **loopback-only lab**. This sample uses fixed tenant 1, no real authentication; do not deploy it to an accessible network or use real data. The production alternative below defines the authorization boundary.

```csharp
using Bank.Application.Transfers;
using Bank.Infrastructure;
var builder = WebApplication.CreateBuilder(args);
var cs = builder.Configuration.GetConnectionString("Ledger")
    ?? throw new InvalidOperationException("Missing Ledger connection string");
builder.Services.AddScoped<ITransferStore>(_ => new SqlTransferStore(cs));
builder.Services.AddScoped<PostTransfer>();
builder.Services.AddProblemDetails();
var app = builder.Build();
app.UseExceptionHandler();
app.MapPost("/transfers", async (TransferBody body, PostTransfer useCase, CancellationToken ct) =>
{
    try
    {
        var receipt = await useCase.ExecuteAsync(1, body.RequestId, body.FromAccount,
            body.ToAccount, body.Amount, ct);
        return Results.Ok(receipt);
    }
    catch (ArgumentException) { return Results.BadRequest(new { code = "invalid_transfer" }); }
    catch (TransferRejected ex)
    {
        return Results.Conflict(new { code = ex.Kind.ToString() });
    }
});
app.Run();
public sealed record TransferBody(Guid RequestId, long FromAccount, long ToAccount, decimal Amount);
public partial class Program { }
```

Set `ConnectionStrings__Ledger` through a secure local configuration mechanism (e.g. user secrets for development, not a checked-in password). Run `dotnet run --project src/Bank.Api --no-launch-profile -- --urls http://127.0.0.1:5080`. Example request:

```bash
curl -X POST http://127.0.0.1:5080/transfers \
 -H 'Content-Type: application/json' \
 -d '{"requestId":"11111111-1111-1111-1111-111111111111","fromAccount":101,"toAccount":102,"amount":125.00}'
```

Expected initial balances: 875 and 625; response Replayed=false (JSON camel case by default). Repeat unchanged: Replayed=true and balances unchanged. Change amount with same request ID: conflict. Run this test on fresh data. Production must configure authenticated JWT/OIDC validation, require authorization policies on endpoints, map validated claims to tenant entitlements and verify the actor can debit the source account (not just membership in tenant). Return non-disclosing errors and use TLS, rate limits, audit and correlation. Avoid treating a request-body tenant or arbitrary header as identity.

### Lab E — Dependency inversion and unit tests

`tests/Bank.Tests/TransferTests.cs`

```csharp
using Bank.Application.Transfers;
using Bank.Domain;
using Xunit;
public class TransferTests
{
    private sealed class Fake : ITransferStore
    {
        public int Calls;
        public Task<TransferReceipt> PostAsync(Transfer t, CancellationToken ct)
        {
            Calls++;
            return Task.FromResult(new TransferReceipt(t.RequestId, false));
        }
    }
    [Fact]
    public async Task Valid_command_calls_port_once()
    {
        var fake = new Fake(); var id = Guid.NewGuid();
        var receipt = await new PostTransfer(fake).ExecuteAsync(1,id,101,102,125m,default);
        Assert.Equal(id,receipt.RequestId); Assert.Equal(1,fake.Calls);
    }
    [Theory]
    [InlineData(0)]
    [InlineData(-1)]
    public async Task Invalid_amount_does_not_call_port(int amount)
    {
        var fake = new Fake();
        await Assert.ThrowsAsync<ArgumentException>(async () =>
            await new PostTransfer(fake).ExecuteAsync(1,Guid.NewGuid(),101,102,amount,default));
        Assert.Equal(0,fake.Calls);
    }
}
```

Run `dotnet test`. Add tests for precision, same account, cancellation propagation and mapping of errors. These tests verify policy routing, not financial transaction correctness.

### Lab F — Architecture tests

Add to `Bank.Tests`. This checks direct assembly references; transitive references, project graph, runtime reflection, and type-level rules need additional checks. For robust CI use project graph inspection or a reviewed architecture-testing library and allowlists.

```csharp
using Bank.Domain;
using Bank.Application.Transfers;
using Xunit;
public class DependencyTests
{
    [Fact]
    public void Domain_has_no_outer_dependencies()
    {
        var refs = typeof(Transfer).Assembly.GetReferencedAssemblies();
        Assert.DoesNotContain(refs, a => a.Name is not null &&
            (a.Name.StartsWith("Bank.") || a.Name.StartsWith("Microsoft.AspNetCore") ||
             a.Name.StartsWith("Microsoft.EntityFrameworkCore") || a.Name.StartsWith("Microsoft.Data.SqlClient")));
    }
    [Fact]
    public void Application_does_not_reference_adapters()
    {
        var refs = typeof(PostTransfer).Assembly.GetReferencedAssemblies();
        Assert.DoesNotContain(refs, a => a.Name is "Bank.Infrastructure" or "Bank.Api" ||
            (a.Name?.StartsWith("Microsoft.Data.SqlClient") ?? false) ||
            (a.Name?.StartsWith("Microsoft.EntityFrameworkCore") ?? false));
    }
}
```

Exercise: temporarily introduce a forbidden reference and use an outer type in the inner assembly; the check should fail. A project reference that emits no assembly reference can evade this check, so enforce csproj graph in CI as well. Inspect `dotnet list <project> reference` (or SDK-supported equivalent) for each project. Verify module dependencies are acyclic; check public types for forbidden namespaces.

### Lab G — Financial correctness, replay and failure injection

Run after Lab D on the disposable database. The first two account balances must be 875 and 625 if the HTTP request succeeded exactly once. SQL assertions below are general and should also run after concurrent tests.

```sql
USE BackendArchitectureLab;
IF EXISTS (
 SELECT t.TenantId,t.RequestId FROM ledger.Transfer t
 LEFT JOIN ledger.Posting p ON p.TenantId=t.TenantId AND p.RequestId=t.RequestId
 GROUP BY t.TenantId,t.RequestId,t.Amount,t.FromAccount,t.ToAccount
 HAVING COUNT(p.LineNo)<>2 OR SUM(p.SignedAmount)<>0
 OR SUM(CASE WHEN p.LineNo=1 AND p.AccountId=t.FromAccount AND p.SignedAmount=-t.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.LineNo=2 AND p.AccountId=t.ToAccount AND p.SignedAmount=t.Amount THEN 1 ELSE 0 END)<>1
) THROW 51100,'Invalid postings',1;
IF EXISTS (
 SELECT 1 FROM ledger.Account a OUTER APPLY
 (SELECT SUM(p.SignedAmount) AS Movement FROM ledger.Posting p
 WHERE p.TenantId=a.TenantId AND p.AccountId=a.AccountId) x
 WHERE a.Balance<>a.OpeningBalance+COALESCE(x.Movement,0)
) THROW 51101,'Balance mismatch',1;
IF EXISTS (SELECT 1 FROM ledger.Transfer t WHERE NOT EXISTS
 (SELECT 1 FROM ledger.Outbox o WHERE o.TenantId=t.TenantId AND o.RequestId=t.RequestId))
 THROW 51102,'Missing event',1;
```

For an injected error after balances change but before commit, temporarily create a lab-only trigger on ledger.Outbox (do not expose fault injection in a production procedure):

```sql
CREATE OR ALTER TRIGGER ledger.FailOutbox ON ledger.Outbox AFTER INSERT AS
BEGIN
  THROW 51103,'Injected outbox failure',1;
END;
GO
BEGIN TRY
  EXEC ledger.PostTransfer 1,'22222222-2222-2222-2222-222222222222',101,102,10;
  THROW 51104,'Expected failure did not occur',1;
END TRY
BEGIN CATCH
  IF ERROR_NUMBER()<>51103 THROW;
END CATCH;
IF @@TRANCOUNT<>0 THROW 51105,'Transaction leaked',1;
IF EXISTS (SELECT 1 FROM ledger.Transfer WHERE RequestId='22222222-2222-2222-2222-222222222222')
 THROW 51106,'Unexpected committed transfer',1;
GO
DROP TRIGGER ledger.FailOutbox;
```

Rerun reconciliation and compare exact account balances to pre-fault snapshot. Ensure trigger is dropped even if an assertion fails before subsequent labs. Simulate lost acknowledgement by executing a successful command, discarding its receipt and replaying unchanged. This is not a real network failure test.

### Lab H — Two-session concurrency

Use fresh fixture or reset via rebuilding disposable database. Start two SSMS windows simultaneously with the same request ID and amount. Both should return receipts; exactly one transfer, two postings and one outbox row should exist. A deadlock is possible and must be retried with the same request ID after confirming the operation contract. Next use distinct IDs and two debits of 700 against opening 1000; one may succeed, the other must fail for insufficient funds assuming no other balance changes. Verify net movement, balances and all reconciliation assertions. For reverse transfers, use distinct IDs and sufficient balances, verify both and record lock waits. Do not assume parallel requests overlap: coordinate a barrier in the integration harness and repeat many times.

### Lab I — Alternative adapters and organization

Implement a read slice using parameterized SQL or EF Core. This is an independent illustrative EF Core snippet, not part of the runnable solution above. Install compatible `Microsoft.EntityFrameworkCore.SqlServer` in infrastructure and map the account type to `ledger.Account` with composite key; use a scoped context and project only needed columns.

```csharp
// Inside the infrastructure DbContext mapping:
modelBuilder.Entity<AccountRow>().ToTable("Account", "ledger")
    .HasKey(a => new { a.TenantId, a.AccountId });
// Inside a read adapter; db is the scoped DbContext.
var result = await db.Set<AccountRow>().AsNoTracking()
    .Where(a => a.TenantId == verifiedTenant && a.AccountId == accountId)
    .Select(a => new { a.AccountId, a.Balance })
    .SingleOrDefaultAsync(ct);
```

Return an application DTO, not IQueryable. Use account-level authorization before disclosure. Do not let EF migrations independently manage a schema owned by SQL scripts without explicit authority. A scoped DbContext is not thread-safe. `SaveChanges` is normally transactional for a supported provider, but explicit transactions spanning multiple calls and retry execution strategies require careful coordination.

Reorganize `PostTransfer.cs` into feature folders without changing contracts. Compare number of touched files when adding a transfer validation rule. Add a batch adapter that invokes the same application use case rather than copying the SQL. For real batch execution create a dependency scope per unit of work, persist request IDs, and enforce authorization independently of HTTP.

### Lab J — Integration and extraction exercise

Use ASP.NET Core WebApplicationFactory with a separate real SQL Server test database, a per-test fixture, and a test-only authentication scheme for the production-style authorized endpoint. The loopback sample above is not sufficient to test auth. Run HTTP replay, rejection, malformed JSON, timeout and concurrent command tests. Never substitute EF's in-memory provider for relational constraint/locking tests. Test exact result bodies and stable error codes.

Design a relay (not implemented in this lab): claim pending outbox rows in short transactions with fenced lease tokens; publish outside the transaction; mark published only after acknowledgement with matching token; retry identical EventId on uncertainty. Consumer inserts EventId into an inbox with a unique constraint and applies its projection in one transaction. ACK after commit. Handle poison events, ordering and replay; an outbox is durable intent, not a complete broker integration. See SQL Server Handbook Guide 10 for detailed patterns.

Extraction exercise: move Reporting into a separate process and database using this projection contract. Remove direct access to Ledger tables. Simulate broker outage and consumer downtime; verify posting still commits and backlog drains within target. Keep ledger write authority unchanged. Do not claim the architecture is independently deployable until contract compatibility and deployment tests pass.

Cleanup: stop API and test processes, remove lab credentials, and delete the disposable database only after confirming name and instance. No destructive cleanup should run automatically against an unknown target.

## 06. Enterprise scenarios and reference architecture

### 6.1 Banking module ownership

| Context | Owns | Public operations | Forbidden shortcut |
|---|---|---|---|
| Customers | Identity/profile/consent | Get authorized customer | Ledger updating KYC |
| Payments | Instructions, workflow, external references | Submit, query status | Direct account balance UPDATE |
| Ledger | Accounts, journal, postings, balances | PostTransfer, get authorized balance | Payment service creating journal rows |
| Settlement | Batches, clearing obligations | Close batch, reconcile | Rewriting historical ledger postings |
| Risk | Limits and decisions | Assess, reserve capacity | Unversioned mutable decisions in a shared table |
| Reporting | Projections and analytical facts | Query as-of watermark | Treating projection as debit authority |

```mermaid
sequenceDiagram
  participant C as Client
  participant A as Payment API
  participant L as Ledger use case
  participant S as SQL Server
  participant R as Outbox relay
  participant B as Broker
  participant P as Projection consumer
  C->>A: Authorized transfer + stable request ID
  A->>L: Post transfer command
  L->>S: Execute atomic ledger procedure
  Note over S: Balance, journal, postings, outbox
  S-->>L: Committed receipt
  L-->>A: Receipt
  A-->>C: Outcome
  R->>S: Claim pending event
  R->>B: Publish stable event ID
  B-->>R: Acknowledgement
  R->>S: Mark published with fence
  B->>P: Deliver event
  Note over P: Inbox + projection in local transaction
  P-->>B: ACK after commit
```

This diagram represents the target design, not functionality fully implemented in the lab. The lab implements the authoritative write and event intent only. If an external payment provider is involved, a payment instruction may be accepted while settlement remains pending. Never report external settlement merely because an internal transfer committed.

### 6.2 Choosing the transaction boundary

A ledger posting across two accounts in the same currency belongs to one accounting transaction. A payment workflow that includes a remote payment rail cannot hold locks across the network. Persist the workflow state, send an idempotent command and resolve the result before finalizing or compensating. Compensation is a new authorized posting, not deletion of history. Avoid distributed transactions unless every participant, platform and operational recovery procedure explicitly supports them.

### 6.3 CQRS and reporting

Separate command DTOs from query response models without necessarily introducing multiple databases. For high-volume reporting, create a downstream projection with a published freshness watermark and independent capacity. Critical available balance decisions must use the authoritative ledger. A client reading a stale projection immediately after posting should receive explicit pending/freshness information or use an authorized authoritative read.

### 6.4 Tenant isolation and deployment stamps

Start with composite tenant keys and authorization at the trusted boundary; add row-level security and restricted database credentials as defense in depth. A shared service identity must not be allowed to impersonate tenants via arbitrary caller input. Consider database-per-tenant or regional stamps for recovery, noisy-neighbor or sovereignty needs. The shard directory must be authorized, versioned and fenced during relocation. Apply residency policy to backups, traces, messages and key stores, not just primary tables.

### 6.5 Extracting a service without a big-bang rewrite

1. Establish module contract and owning team inside the monolith.
2. Remove foreign writes and undocumented reads; introduce projections where appropriate.
3. Record compatibility and transactional invariants; version the public contract.
4. Introduce an adapter seam and test local and remote implementations against the same contract.
5. Backfill new owned data with a durable watermark; reconcile before switching.
6. Fence old writers before new writer activation; avoid uncontrolled dual ownership.
7. Canary traffic, measure latency, error rates, backlog and correctness; retain a recovery path.
8. Retire old paths after the compatibility window and audit sign-off.

### 6.6 Architecture review scenarios

| Scenario | Recommended starting point | Evidence to change it |
|---|---|---|
| Small customer lookup app | Feature-oriented CRUD | Complex invariants or multiple adapters |
| Core banking transaction | Domain/application ports with local SQL ACID | Only split along a genuine ownership boundary |
| Rapidly evolving onboarding | Vertical slices within module | Shared policies extracted when stable |
| High-volume independent notification workload | Separate worker or service | Queue latency, resource and ownership measurements |
| Independent reporting team | Owned projection and analytical store | Freshness, schema evolution, reconciliation contract |
| Legacy N-tier system | Strangler migration around a stable API | Migration safety and measurable coupling reduction |

## 07. Performance, security and operations

### 7.1 Performance and capacity

Architecture adds costs: network round trips, serialization, database queries, connection acquisition, allocation and synchronization. Compare end-to-end latency, CPU, logical reads, throughput and error rate under identical data and load. Do not infer performance from class count. In a stable system Little's Law gives average in-flight work L = arrival rate × mean time in system. At 500 requests/s and mean 80 ms, average concurrency is 40. This is not a connection-pool sizing formula; account for skew, peaks, transaction duration, timeouts and all replicas. If every transfer retains 1,200 bytes including modeled rows/indexes, 500/s continuous average implies 51.84 GB/day in decimal units, before logs, backups, replicas and headroom.

Use bounded concurrency and connection pools; avoid N+1 queries, unbounded result sets and per-row network calls. Batch where semantics allow. Never share a DbContext across parallel operations. Use cancellation tokens, but treat canceled write outcomes as potentially ambiguous. Use query plans, Query Store and wait statistics from SQL Server Guides 02, 03 and 11.

### 7.2 Dependency injection lifetimes

| Lifetime | Use | Failure mode |
|---|---|---|
| Transient | Lightweight stateless helper | Excessive construction or disposal pressure |
| Scoped | Request/use-case state, DbContext | Captured by singleton; concurrent misuse |
| Singleton | Thread-safe stateless shared resource | Mutable request state leaks across tenants |

Hosted services are singleton by default; create scopes for scoped work. Do not resolve dependencies from a global service locator inside domain objects. Validate DI scopes and startup configuration. Factory delegates may hide dependencies, so keep composition explicit.

### 7.3 Security boundary checklist

- Authenticate via validated issuer/audience/signature and appropriate token lifetime; authorize operation and resource separately.
- Map trusted identity to tenant and account entitlements. Do not trust the request DTO for authorization.
- Use restricted service identity, parameterized SQL, encrypted transport with certificate validation, managed secrets and rotation.
- Deny direct mutation of authoritative ledger tables by normal application identities; use controlled procedure permissions.
- Apply input size limits, rate limits and request deadlines. Avoid logging full sensitive payloads, credentials or account details.
- Use maker-checker approvals for high-risk operations and independent audit trails. Audit records need actor, intent, outcome, correlation and protected retention.

### 7.4 Observability and reliability

Instrument HTTP requests, command handlers, database calls and relay processing with correlated traces. Record low-cardinality metrics: latency histograms, throughput, errors by stable category, pool wait, deadlock/retry count, backlog age and reconciliation failures. Put request IDs in restricted traces/logs, not unbounded metric labels. Use OpenTelemetry and a suitable exporter; ensure sampling never drops required audit evidence.

Example SLO (illustrative): 99.9% of eligible transfer requests produce a valid outcome within 500 ms over 30 days. Define legitimate business rejections explicitly; never count duplicate debits or tenant leakage as acceptable error-budget events. Alert on multi-window burn rate, sustained resource pressure, backlog age and any confirmed integrity breach.

### 7.5 DevOps and HA/DR

Build once, promote immutable application and database artifacts; record source revision, dependency locks, digest and schema compatibility. Test old and new versions together during expand-contract releases. Use separate deployment credentials and approval for destructive schema changes. Maintain per-target state and canary gates.

Deploy stateless API replicas across failure domains, use health checks that distinguish liveness from readiness, and keep critical dependencies independently monitored. Select SQL Server availability topology from Guide 13; no replica replaces independent backups. Reconnect through the approved listener, resolve ambiguous commits with durable IDs and reconcile external effects after failover. Test restore, key recovery and application reconnection together; measure business RTO, not merely database online time.

### 7.6 Operational runbooks

| Incident | Collect | Mitigate | Verify |
|---|---|---|---|
| Transfer timeout | Request ID, SQL state, trace | Resolve or replay same ID; no blind new request | Exact posting and outbox counts |
| Deadlock storm | XE graphs, plans, lock order | Bounded retries; correct access order | Throughput, invariant checks |
| Connection pool exhaustion | Pool waits, slow SQL, in-flight counts | Shed load; shorten expensive work | Pool recovery and latency |
| Broker unavailable | Oldest unpublished event, lease health | Preserve outbox; bounded retry | Drain backlog; inbox dedup |
| Stale query projection | Watermark, consumer lag | Rebuild/replay with fencing | Source reconciliation |
| Tenant isolation breach | Restricted audit and access evidence | Contain affected credentials/routes | Verify scope and correct access |
| Failed deployment | Release digest, schema and logs | Stop rollout; compatible rollback or forward fix | Old/new contracts and balances |
| Database failover | Replica health and request IDs | Exclusive writer fencing; approved failover | Reconnection and external reconciliation |

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred practice |
|---|---|---|
| Architecture by fashion | Unnecessary complexity | Quality attribute scenarios and evidence |
| Layers confused with tiers | Accidental network hops | Separate logical and physical views |
| Controller contains accounting rules | Rules bypassed by batch adapter | Owned use case/domain/transaction |
| Domain references EF/HTTP by default | Framework coupling | Explicit boundary or documented CRUD exception |
| Every class has an interface | Indirection without value | Ports at meaningful change boundaries |
| Generic repository over every table | Leaky abstraction | Use-case or aggregate-oriented contracts |
| IQueryable across boundary | Hidden SQL and deferred execution | Materialized DTO/query specification |
| Universal shared domain model | Semantic coupling | Bounded context ownership |
| Common project becomes dumping ground | Uncontrolled dependencies | Small governed shared kernel |
| Feature slices duplicate invariants | Divergent financial behavior | Shared owning policy |
| Mediator required for all calls | Ceremony | Use direct handlers when sufficient |
| Anemic domain by accident | Scattered complex rules | Model behavior where useful |
| Rich domain for trivial CRUD | High maintenance | Simple data-driven implementation |
| Service per table | Chatty distributed coupling | Business capability boundaries |
| Shared database foreign writes | Hidden cross-service coupling | Owner API and projections |
| Distributed debit/credit | Broken atomicity | Single ledger authority |
| Network call in SQL transaction | Long locks and uncertain outcome | Durable workflow and outbox |
| Publish after commit without outbox | Lost events on crash | Atomic publication intent |
| Assume exactly-once delivery | Duplicate effects | Inbox and stable identity |
| Retry with new request ID | Double debit | Preserve idempotency identity |
| Treat timeout as rollback | Incorrect financial decision | Reconcile durable outcome |
| Trust tenant header | Cross-tenant access | Authenticated entitlement mapping |
| Singleton scoped DbContext | Races and state leakage | Scoped lifetime and explicit worker scopes |
| In-memory tests only | Missed relational failures | Real SQL integration tests |
| Architecture checks only at review | Gradual boundary erosion | Automated dependency rules |
| Unbounded async fan-out | Resource exhaustion | Backpressure and deadlines |
| Log all request bodies | Sensitive exposure | Minimized, restricted telemetry |
| Deploy destructive migration with old clients | Breaking release | Expand-contract and compatibility gates |
| Use AG instead of backup | No historical recovery | Independent restore-tested backup chain |
| Ignore read-model lag | Incorrect decisions | Explicit freshness and authoritative reads |

## 09. Testing and validation

### 9.1 Test portfolio

| Test type | Scope | Tool or technique |
|---|---|---|
| Unit | Value objects and use cases | xUnit, fake ports |
| Architecture | Source dependency and contracts | Assembly tests, project graph, analyzers |
| Integration | SQL constraints, procedure and adapter | Real isolated SQL Server |
| HTTP integration | Middleware, model binding, authorization | WebApplicationFactory |
| Contract | Producer/consumer compatibility | Versioned fixtures and schema validation |
| Concurrency | Atomicity and request races | Parallel clients with coordinated barriers |
| End-to-end | Complete business workflow | Test API, SQL, broker and external sandbox |
| Performance | Throughput and tail latency | Load generator, Query Store, traces |
| Resilience | Crash, timeout, failover, redelivery | Isolated fault injection |
| Security | Authorization and data access | Negative tests, privilege review |

### 9.2 Acceptance test matrix

| ID | Scenario | Required outcome |
|---|---|---|
| T01 | Valid transfer | Exactly two balanced postings and one event |
| T02 | Zero/negative amount | Rejected without mutation |
| T03 | Sub-cent amount | Rejected before SQL conversion |
| T04 | Same account | Rejected |
| T05 | Unknown account | No side effects |
| T06 | Insufficient funds | No overdraft |
| T07 | Decimal overflow on credit | Entire transaction rolls back |
| T08 | Identical request replay | Same outcome, no additional movement |
| T09 | Same ID different payload | Conflict |
| T10 | Simultaneous identical ID | One committed business effect |
| T11 | Competing debits | No negative balances |
| T12 | Reverse transfer races | Consistency retained; bounded deadlock recovery |
| T13 | Injected outbox failure | No partial balances, postings or transfer |
| T14 | Lost HTTP acknowledgement | Resolve same ID without duplicate effect |
| T15 | Cancellation during SQL | Reconcile unknown outcome |
| T16 | Unauthenticated request (production endpoint) | 401/no writes |
| T17 | Unauthorized account | Denied/no writes |
| T18 | Cross-tenant read/write | Denied/no disclosure |
| T19 | Direct table mutation by app identity | Permission denied |
| T20 | Forbidden assembly dependency | CI fails |
| T21 | Broker redelivery (target relay) | Inbox prevents duplicate local effect |
| T22 | Unknown event version | Quarantine without unsafe application |
| T23 | Projection replay | Matches authoritative records at watermark |
| T24 | Old/new app coexistence | Compatible read/write contracts |
| T25 | SQL failover | Reconnection, durable outcome reconciliation |
| T26 | Restore drill | Exact recovered accounting invariants |
| T27 | Peak and skewed load | Meets agreed latency and throughput |
| T28 | Telemetry redaction | No secrets or sensitive payload leakage |

T16–T18, T21–T26 require the additional production-style components described above; they cannot pass using the minimal unauthenticated lab alone. Test results must be recorded, not inferred from the code.

### 9.3 Benchmark protocol

Use equivalent input, dataset size, account skew, network topology, database configuration and durability across alternatives. Warm up separately, repeat trials and report median and tail metrics. Measure actual commits rather than merely accepted HTTP requests. Run reconciliation after every trial. Do not clear global plan cache on shared infrastructure. Compare a local call to a remote call only if the latter has equivalent security and reliability semantics.

| Measurement | Baseline | Candidate | Acceptance criterion |
|---|---|---|---|
| p50/p95/p99 latency | TBD | TBD | Approved SLO |
| Committed transfers/s | TBD | TBD | Peak workload plus headroom |
| SQL logical reads/transaction | TBD | TBD | No unexplained regression |
| CPU and memory | TBD | TBD | Within resource budgets |
| Lock waits/deadlocks | TBD | TBD | Within agreed retry budget |
| Oldest outbox age | TBD | TBD | Freshness objective |
| Reconciliation differences | TBD | TBD | Zero unexplained differences |
| Recovery time/data loss | TBD | TBD | Approved RTO/RPO |

No benchmark values are claimed. Establish a baseline in the actual environment before selecting a more complex architecture.

## 10. Production readiness checklist

### Architecture and ownership
- [ ] Business capabilities, bounded contexts and data authority documented.
- [ ] Quality attribute scenarios approved with measurable targets.
- [ ] Deployment topology distinguished from logical dependency diagrams.
- [ ] Project references and module contracts enforced in CI.
- [ ] Cross-context writes restricted to owning interfaces.
- [ ] Transaction boundaries protect all required invariants.
- [ ] Alternatives and extraction triggers recorded in ADRs.

### Implementation and security
- [ ] Input precision, currency, limits and business invariants validated.
- [ ] Authentication and resource-level authorization tested negatively.
- [ ] Tenant routing and isolation tested across all entry points.
- [ ] Database constraints, permissions and procedure ownership verified.
- [ ] Parameterized access and trusted TLS configuration reviewed.
- [ ] Secrets provisioned, rotated and excluded from source/logs.
- [ ] Stable request IDs, payload conflict handling and replay implemented.
- [ ] Outbox/inbox, lease fencing, retention and poison-message policy tested where used.
- [ ] Cancellation, timeout and ambiguous commit contracts documented.

### Delivery and operations
- [ ] Unit, architecture, relational integration and contract tests pass.
- [ ] Concurrent workload and failure injection pass reconciliation.
- [ ] Capacity and latency benchmark meets approved SLO.
- [ ] Connection pools, deadlines, backpressure and retries bounded.
- [ ] Structured metrics, logs, traces and audit evidence available.
- [ ] On-call ownership, alert routing and operational runbooks rehearsed.
- [ ] Immutable artifacts, package versions and migration authority documented.
- [ ] Expand-contract compatibility and recovery plans tested.
- [ ] Backup encryption/key recovery and actual restore verified.
- [ ] HA failover and exclusive writer authority tested.
- [ ] Data residency, retention and disposal policy verified including derived data.
- [ ] Financial reconciliation and incident stop conditions independently approved.

## 11. Architecture Decision Record (ADR)

### ADR-BE-001 — Modular relational core with feature slices and explicit ports

**Status:** Proposed; requires implementation evidence and stakeholder approval.

**Context:** The banking application requires atomic local accounting, tenant isolation, multiple delivery adapters and maintainable business modules. Team size and workload do not yet justify distributed transaction boundaries. Existing SQL Server engineering standards establish authoritative financial persistence, controlled APIs and recovery.

**Decision:** Adopt a single deployable ASP.NET Core application with explicit business module ownership. Inside complex modules use inward dependencies and use-case-oriented ports; organize application work into vertical slices. Use SQL Server for atomic ledger posting, parameterized adapters and transactional outbox intent. Keep straightforward reads simple and use independently authorized projections when necessary. Extract services only after contract and data ownership boundaries are demonstrably stable.

**Alternatives:** Traditional layered monolith (simpler but potentially scattered changes); fully distributed microservices (independent deployment but higher operational and consistency costs); direct EF-centric CRUD (appropriate for simple modules, less suited to accounting orchestration); event sourcing (valuable when event streams are explicitly the source of truth, not required merely for audit/outbox).

**Consequences:** Local transactions and operational simplicity are retained. More deliberate project and module contracts require governance. Shared process/database remain failure and capacity domains. Some modules may need independently scaled workers, and future extraction requires careful data migration. SQL-based concurrency rules create intentional database dependence; ports allow caller-side testing and alternative adapters but do not make accounting semantics portable automatically.

**Verification:** Enforce dependency graph, run real SQL concurrency and fault tests, check tenant authorization, compare benchmark against SLO, demonstrate restore and reconciliation. No production approval until evidence is attached.

**Review triggers:** Sustained capacity saturation after optimization; independent release requirements; data residency or recovery isolation; recurring cross-team coupling; unacceptable blast radius; changed transaction invariants. Review quarterly or after a material incident/change.

### Reusable ADR template

```markdown
# ADR-XXX: Decision title
- Status / Date / Owner / Reviewers:
- Business context and invariants:
- Constraints and quality attribute scenarios:
- Candidate architectures and evidence:
- Decision and scope:
- Dependency and data ownership rules:
- Security, consistency and failure contracts:
- Consequences and residual risks:
- Implementation and migration plan:
- Testing, SLO and reconciliation evidence:
- Rollback / roll-forward strategy:
- Review triggers and related ADRs:
```

## 12. Official references and further reading

Microsoft documentation informs the concepts; the combined architecture and lab are original educational examples. The Clean, Onion, Hexagonal and Vertical Slice names describe overlapping community patterns, not interchangeable Microsoft product features. The following official pages are starting points; use version selectors for the chosen runtime.

1. [Common web application architectures](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/common-web-application-architectures) — layered and clean architecture.
2. [Architectural principles](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/architectural-principles) — separation of concerns and dependency inversion.
3. [Modern web application architecture guide](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/) — ASP.NET Core application design.
4. [Azure architecture styles](https://learn.microsoft.com/en-us/azure/architecture/guide/architecture-styles) — selection and trade-offs.
5. [Microservices architecture style](https://learn.microsoft.com/en-us/azure/architecture/guide/architecture-styles/microservices) — independent services and operational trade-offs.
6. [Domain analysis](https://learn.microsoft.com/en-us/azure/architecture/microservices/model/domain-analysis) — bounded contexts and ownership.
7. [Tactical DDD](https://learn.microsoft.com/en-us/azure/architecture/microservices/model/tactical-ddd) — entities and aggregates.
8. [Data considerations for microservices](https://learn.microsoft.com/en-us/azure/architecture/microservices/design/data-considerations) — data authority and distributed consistency.
9. [Designing a DDD-oriented microservice](https://learn.microsoft.com/en-us/dotnet/standard/microservices-architecture/microservice-ddd-cqrs-patterns/ddd-oriented-microservice) — application, domain and infrastructure responsibilities.
10. [Simplified CQRS and DDD](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/apply-simplified-microservice-cqrs-ddd-patterns) — logical command/query separation.
11. [ASP.NET Core dependency injection](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/dependency-injection?view=aspnetcore-10.0) — registration and scope.
12. [DbContext lifetime and configuration](https://learn.microsoft.com/en-us/ef/core/miscellaneous/configuring-dbcontext) — scoped contexts and threading.
13. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests) — test host and fixtures.
14. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions) — transactions and execution strategy considerations.
15. [Minimal APIs overview](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis/overview?view=aspnetcore-10.0) — HTTP delivery.
16. [ASP.NET Core authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/introduction?view=aspnetcore-10.0) — access control.
17. [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16) — locking and consistency.
18. [THROW](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/throw-transact-sql?view=sql-server-ver16) — error propagation.
19. [.NET observability with OpenTelemetry](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-with-otel) — application telemetry.
20. [Azure architecture patterns](https://learn.microsoft.com/en-us/azure/architecture/patterns/) — integration and resilience patterns.

References 1–13 were located in Microsoft search results during authoring; the remaining links are additional official documentation starting points, not individually opened or live-tested.

### Handbook cross-references

Consult SQL Server Engineering Handbook Guides 01 (controlled database APIs), 02–03 (indexes and query performance), 04–06 (consistency, modeling and failure handling), 07 (security), 08–09 (temporary data and partitioning), 10 (integration), 11 (observability), 12 (schema evolution), 13 (HA/DR) and 14 (enterprise architecture). Keep the application and database design decisions mutually consistent.

**Next guide:** Backend Engineering Guide 02 — Domain-Driven Design (entities, value objects, aggregates, repositories, domain services, events, bounded contexts, context maps and invariant design).

**Validation limitations:** No .NET SDK or live SQL Server was available in the authoring runtime. The solution has not been compiled, SQL executed, HTTP tested or Mermaid rendered. The labs are deliberately scoped to a local synthetic environment; the production security, external broker, service extraction and recovery designs need separate implementation and verification. All thresholds and scores are illustrative. The 12-section structure and code fences are checked programmatically.
