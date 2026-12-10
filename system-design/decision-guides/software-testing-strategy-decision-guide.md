# Backend Engineering Handbook — Guide 18
# Software Testing Strategy Decision Guide

**Status:** Proposed engineering standard | **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis | **ADR:** BE-018

**Purpose:** Select tests according to the business risk, the boundary that can enforce correctness, the cost of feedback, and the fidelity required to reproduce failures. This guide builds on Guides 07–17 (data access, transactions, CQRS, events, validation, errors, caching, concurrency, jobs, security and observability).

**Verification status:** Educational code and expected outcomes; not compiled or executed here. No benchmark measurements are claimed. Use disposable environments and synthetic data only. The integrated lab is a small internal SGD transfer service, not a complete bank, identity system or external settlement platform. Examples use xUnit v2 conventions with VSTest; pin compatible versions and container digests in your own repository. Do not deploy the test identity scheme or fault injection facilities to production.

## 01 — Core principles and mental models

Testing is an evidence-producing activity, not a percentage target. A test defines a stimulus, an observable outcome and an oracle independent enough to detect a defect. Verification asks whether we built the system according to its specification; validation asks whether the specification solves the business problem. A green suite establishes confidence only in the modeled conditions. It cannot prove the absence of defects.

### Risk-based testing

For each requirement record the hazard, consequence, likelihood, detectability, invariant, owner and evidence. A duplicate debit is more serious than a misplaced button; prioritize tests by consequence, not number of methods. Distinguish preventive constraints (unique keys), detective controls (reconciliation), and recovery controls (idempotent replay). Test all three. A test should fail for a meaningful reason, be repeatable, run independently, and provide sufficient diagnostic evidence. Prefer explicit Arrange–Act–Assert; use Given–When–Then when communicating business behavior. Avoid reproducing the implementation algorithm in the oracle.

| Principle | Operational interpretation | Evidence |
|---|---|---|
| Fast feedback | Run pure rules before infrastructure | PR duration, failure time |
| Fidelity | Use real provider for provider-dependent behavior | SQL isolation and constraint tests |
| Isolation | Each test owns mutable data | Independent rerun succeeds |
| Determinism | Control clock, IDs, ordering and random seeds | Reproduce failing seed |
| Observability | Capture safe diagnostics on failure | TRX, logs, execution plans |
| Maintainability | Assert behavior rather than private call sequence | Refactoring keeps tests green |
| Negative testing | Exercise denial, malformed data and unavailable dependencies | No unauthorized durable effects |
| Independence | Oracle does not share the defect under test | Independent reconciliation |

### Testing pyramid and trophy

```mermaid
flowchart TD
 E[End-to-end: small critical journeys] --> C[Component and contract tests]
 C --> I[Integration: real SQL and Redis]
 I --> U[Unit and property tests: fast domain feedback]
 U --> S[Static analysis and architecture rules]
```

The pyramid favors numerous fast tests with fewer expensive system journeys. The testing trophy emphasizes static analysis at its foundation, unit tests, a broad integration layer and a small E2E layer. It is not a mandatory percentage allocation. A backend with transactional invariants may need more real-database tests than a pure calculation library. Neither model implies mocks are more valuable than integration fidelity.

```mermaid
flowchart TD
 E[Small E2E layer] --> I[Wide integration layer]
 I --> U[Focused unit layer]
 U --> S[Static analysis]
```

### Test taxonomy

| Category | Boundary and oracle | Example |
|---|---|---|
| Unit | Single behavior without external process | Positive monetary amount |
| Integration | Actual dependency interaction | SQL rowversion conflict |
| Component | Service through public interface with controlled externals | HTTP transfer plus real SQL |
| E2E | Deployed journey including network and identity | Maker submits, checker approves |
| Acceptance | Business-approved outcome | A transfer appears in a statement |
| Regression | Previously failing scenario remains fixed | Lost acknowledgement replay |
| Contract | Interface compatibility | Required error code retained |
| Architecture | Structural rules | Domain cannot reference EF Core |
| Property-based | General rule over generated data | Debit plus credit equals zero |
| Mutation | Deliberate code changes challenge assertions | Remove insufficient funds check |
| Snapshot | Reviewed serialized representation | Redacted Problem Details shape |
| Characterization | Capture existing observable behavior | Legacy settlement behavior before refactor |
| Functional | Correct capability | Transfer receipt |
| Nonfunctional | Quality attribute | p99 latency, availability, security |
| Black-box | Observe public boundary | HTTP response and persisted result |
| White-box | Use internal knowledge | Force failure between debit and credit |

These categories overlap; a contract test can also be a component test. Label tests by dependencies, runtime and risk so CI can select them without confusing categories with quality.

### TDD, BDD and acceptance

TDD: write a failing behavioral test (red), implement the smallest correct behavior (green), improve design while keeping behavior (refactor). Demonstrate that the red test fails for the intended reason. BDD uses shared business vocabulary and executable examples; it is not merely replacing test method names with English sentences.

```gherkin
Feature: Internal SGD transfers
  Scenario: Duplicate delivery after successful commit
    Given account A has 100000 minor units and account B has 50000
    When a request K transfers 12500 minor units from A to B
    And the same request K with identical payload is repeated
    Then both responses identify the same durable transfer
    And A has 87500 minor units and B has 62500
    And exactly two signed postings and one outbox event exist for K
```

Business stakeholders approve semantics, including whether rejections are durable, which status codes mean conflict, and how unknown outcomes are recovered. Convert high-severity incidents into regression tests at the cheapest boundary that reproduces the defect, plus a system test if needed.

## 02 — Architecture and internal mechanisms

### Test boundaries and dependencies

```mermaid
flowchart LR
 T[Unit tests] --> D[Domain pure rules]
 A[Architecture tests] --> D
 H[HTTP component tests] --> API[ASP.NET Core]
 API --> APP[Application]
 APP --> D
 APP --> PORT[Persistence ports]
 PORT --> SQL[(SQL Server)]
 API --> R[(Redis)]
 I[Integration tests] --> SQL
 I --> R
 E[E2E tests] --> NET[Deployed ingress and identity]
 NET --> API
```

Ports enable test doubles at an ownership boundary. Do not introduce a generic repository just to mock every EF expression. A fake repository can test orchestration but cannot establish SQL translation, collation, decimal conversion, constraints, transaction isolation, locks, query plans, migrations or retry semantics. Microsoft's EF testing strategy guidance recommends seriously considering real-provider testing [R3]. SQLite differs from SQL Server; EF InMemory is not a relational database. Use these only for explicitly provider-independent exercises, not as proof of banking persistence.

### Test doubles

| Double | Purpose | Example | Pitfall |
|---|---|---|---|
| Dummy | Unused required argument | Placeholder context | Accidentally used |
| Stub | Fixed response | Risk check returns approved | Missing negative response |
| Fake | Working simplified implementation | In-memory clock-backed receipt store | Divergent persistence semantics |
| Spy | Records calls for later assertions | Capturing event publisher | Asserting incidental ordering |
| Mock | Verifies interaction expectations | Exactly one gateway submission with stable key | Brittle internal expectations |

A mock verifying `CommitAsync` was called does not prove a commit occurred. Prefer observable state assertions; verify interactions when the interaction itself is the contract (e.g., no external payment call on invalid input). Stub failure and cancellation, not just success. Never fake the layer whose behavior is the purpose of the test.

### Fixture ownership and isolation

Use a container per suite/collection when startup is expensive and a unique database per test when writes may commit. For read-only fixtures, immutable shared data can be safe. xUnit collections control parallelism between classes, not isolation across processes. A rollback fixture cannot undo work on another connection, an independently committing procedure, Redis or a broker. Reset only disposable data with a positively verified environment identity. Prefer unique namespaces and eventual cleanup over global `FLUSHALL` on shared Redis. Tests must not depend on execution order.

```mermaid
sequenceDiagram
 participant T as Test
 participant F as Fixture
 participant S as SQL container
 participant R as Redis container
 T->>F: Allocate isolated test scope
 F->>S: Create unique database
 F->>R: Allocate unique key prefix
 T->>S: Execute real operations
 T->>S: Verify durable state independently
 T->>R: Verify cache behavior
 T->>F: Dispose scope
 F->>S: Drop owned database
 F->>R: Delete owned keys
```

A container process being started does not establish service readiness. Use provider readiness checks and a real connectivity query. Pin images, runtime compatibility, architecture and collation. Docker-hosted SQL Server may require an x64 environment; verify platform support before enabling CI. Containers are not production topology: AG failover, network latency, service limits and cloud identities need separate environments.

### Deterministic concurrency and time

Use a barrier, TaskCompletionSource with RunContinuationsAsynchronously, explicit database locks or controlled proxy to force a particular interleaving. A random high-concurrency test can supplement, not replace, forced schedules. Bound all waits and ensure cleanup in finally. `Task.WhenAll` waits for all supplied tasks; inspect its Exception for all faults. Never reuse one DbContext across parallel operations. Use independent sessions and fresh contexts when checking committed state.

Inject TimeProvider and use FakeTimeProvider for application timers. SQL Server's SYSUTCDATETIME and Redis TTL clocks do not advance with FakeTimeProvider; test those separately. Preserve the failing random seed and shrink generated counterexamples. Avoid `Thread.Sleep` to coordinate tests; a delay is not proof of a state transition.

### Contract evolution, snapshot and characterization

Consumer-driven contracts capture what a particular consumer needs (fields, types, status, semantics), and provider verification runs against each supported consumer version. Publish contracts to a controlled registry; require provider verification before deployment. OpenAPI schema comparison catches structural breaking changes but not all semantic changes (e.g., amount units changing). Test event schema compatibility, historical fixtures, unknown fields, enum evolution, duplicate delivery and ordering gaps. Snapshot tests should normalize nondeterministic fields and exclude secrets; review changes as code, never blindly approve snapshots. Characterization tests preserve actual legacy behavior without claiming it is correct; document known defects and later replace with approved behavior.

### Coverage and mutation mechanics

Line coverage = executed executable lines / total executable lines. Branch coverage = exercised branches / instrumented branches. Neither proves the assertions are meaningful. Mutation testing makes small semantic changes and checks whether tests fail. Define denominator consistently; report killed, survived, timeout, no-coverage, invalid and excluded/equivalent mutants separately. For a declared policy, mutation score = killed / (killed + survived + no-coverage); report timeout separately rather than silently counting it as a kill. Tools may calculate differently. Focus on money, authorization and state transitions, not autogenerated code. A surviving mutation is a review signal, not necessarily a missing test (equivalent mutants exist).

## 03 — Capability comparison matrices

| Approach | Speed | Fidelity | Cost | Primary use |
|---|---|---|---|---|
| Pure unit | High | Domain only | Low | Monetary and policy rules |
| Fake persistence | High | Low provider fidelity | Low | Application orchestration |
| SQLite in-memory | High | Relational but different provider | Low | Portable query subset |
| SQL Server Testcontainers | Medium | High engine fidelity | Medium | Locks, constraints, EF translation |
| WebApplicationFactory | Medium | Real ASP.NET pipeline; usually in-process transport | Medium | HTTP contracts and authorization |
| Deployed E2E | Low | High topology fidelity | High | Critical journeys, ingress/TLS |
| Load/chaos | Variable | Environment-dependent | High | SLO and recovery |

| Framework | Typical conventions | Selection criteria |
|---|---|---|
| xUnit | Fact, Theory, fixtures, collections | Existing .NET suite conventions; selected baseline |
| NUnit | Test, TestCase, SetUp, TearDown | Existing parameterized test and fixture patterns |
| MSTest | TestClass, TestMethod, DataRow | Microsoft ecosystem and team tooling |
| FsCheck | Generated values, shrinking | Algebraic/domain properties |
| Stryker.NET | Mutation runner | Assertion sensitivity |
| Pact | Consumer/provider contracts | Independently deployed services |
| BenchmarkDotNet | Controlled microbenchmarks | CPU and allocation differences |
| k6 | HTTP workload scenarios | Load, stress and soak |

Choose a consistent framework and runner. Avoid mixing VSTest and Microsoft.Testing.Platform command-line conventions without checking the selected SDK and runner. EF Core package major versions should align with runtime baseline; third-party packages have independent versioning.

| Requirement | Mandatory evidence | Not sufficient |
|---|---|---|
| No duplicate debit | Same-key concurrent real SQL test + receipt query | Mock verifies one call |
| No overdraft | Competing independent sessions | Sequential validation test |
| Tenant isolation | Negative HTTP and SQL tests | Happy-path token |
| Upgrade safety | N-1 to N migration with data | EnsureCreated on empty DB |
| API compatibility | Consumer verification and schema diff | Status 200 only |
| Recovery | Inject failure and reconcile | Log says retry succeeded |
| Performance | Controlled workload and resource telemetry | Single stopwatch result |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Identify risk and observable invariant] --> B{Pure rule?}
 B -- Yes --> U[Unit plus generated properties]
 B -- No --> C{Provider semantics involved?}
 C -- Yes --> I[Real dependency integration]
 C -- No --> D{Public service boundary?}
 D -- Yes --> H[Component or contract test]
 D -- No --> O[Focused orchestration test]
 I --> Q{Concurrency or recovery risk?}
 Q -- Yes --> M[Forced interleaving and fault injection]
 Q -- No --> V[Verify ordinary and negative paths]
 H --> E{Deployment topology matters?}
 E -- Yes --> F[Deployed E2E]
 E -- No --> V
 M --> R[Independent reconciliation]
```

Selection rules: start with a test that reproduces the defect, then choose the cheapest reliable boundary. Add real infrastructure when behavior depends on it. If the test requires an external payment rail, use a controlled sandbox plus a consumer contract; never make live transfers. If testing distributed recovery, inject failures on both sides of durable commit, including loss of acknowledgment. If a test only measures performance, define a baseline and an environment budget before selecting an assertion. Separate functional gates (deterministic and blocking) from statistical performance gates (repeatable windows and tolerance).

## 05 — Practical implementation examples and laboratories

### Lab A — Solution, packages and disposable infrastructure

Prerequisites: .NET 10 SDK, Docker with SQL Server-compatible architecture and sufficient memory, SQL client, optional k6. Use a disposable local environment. Commands use bash; adapt to PowerShell as needed. Create a solution with pure Domain and API projects plus tests. Use exact approved package versions in a lock file; the commands below deliberately leave third-party patch selection to the environment. For Microsoft packages use the approved 10.0 servicing line (10.0.0 is a reproducible initial example, not a security recommendation). Use xUnit v2 template conventions; if template generates v3, adapt fixture methods and runner explicitly.

```bash
mkdir TestingDecisionLab && cd TestingDecisionLab
dotnet new sln -n Bank
dotnet new classlib -n Bank.Domain -f net10.0
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln add Bank.Domain Bank.Api Bank.Tests
dotnet add Bank.Api reference Bank.Domain
dotnet add Bank.Tests reference Bank.Api Bank.Domain
dotnet add Bank.Api package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
dotnet add Bank.Api package StackExchange.Redis
dotnet add Bank.Tests package Microsoft.AspNetCore.Mvc.Testing --version 10.0.0
dotnet add Bank.Tests package Microsoft.Extensions.TimeProvider.Testing --version 10.0.0
dotnet add Bank.Tests package Testcontainers.MsSql
dotnet add Bank.Tests package Testcontainers.Redis
dotnet add Bank.Tests package xunit --version 2.9.3
dotnet add Bank.Tests package xunit.runner.visualstudio --version 2.8.2
dotnet add Bank.Tests package Microsoft.NET.Test.Sdk
dotnet add Bank.Tests package coverlet.collector
dotnet restore --use-lock-file
```

Set `<LangVersion>14.0</LangVersion>` and `<Nullable>enable</Nullable>` in Directory.Build.props; enable analyzers, review warnings and commit lock files. The SQL schema below is the authoritative lab schema and is intentionally managed by versioned SQL scripts, not EF migrations. Lab H demonstrates EF migrations separately to avoid mixing ownership.

### Lab B — Pure domain rules, TDD, test doubles and deterministic time

`Bank.Domain/Rules.cs`:

```csharp
namespace Bank.Domain;
public sealed record Transfer(Guid Key, int From, int To, long Minor);
public static class Rules
{
    public static string? Validate(Transfer t) => t switch
    {
        { Key: var k } when k == Guid.Empty => "request.key_required",
        { From: <= 0 } or { To: <= 0 } => "account.invalid",
        { From: var a, To: var b } when a == b => "account.same",
        { Minor: <= 0 } or { Minor: > 150_000 } => "amount.invalid",
        _ => null
    };
    public static bool CanDebit(long balance, long amount) =>
        amount > 0 && balance >= amount;
}
public sealed class QuotePolicy(TimeProvider clock)
{
    public bool IsValid(DateTimeOffset expiry) => clock.GetUtcNow() < expiry;
}
public interface IRiskCheck
{
    Task<bool> AllowAsync(Transfer transfer, CancellationToken ct);
}
public interface ISubmit
{
    Task SubmitAsync(Transfer transfer, CancellationToken ct);
}
public sealed class Submission(IRiskCheck risk, ISubmit submit)
{
    public async Task<bool> TryAsync(Transfer t, CancellationToken ct)
    {
        if (Rules.Validate(t) is not null || !await risk.AllowAsync(t, ct))
            return false;
        await submit.SubmitAsync(t, ct);
        return true;
    }
}
```

`Bank.Tests/DomainTests.cs`:

```csharp
using Bank.Domain;
using Microsoft.Extensions.Time.Testing;
using Xunit;
public class DomainTests
{
    [Theory]
    [InlineData(-1, false)] [InlineData(0, false)]
    [InlineData(1, true)] [InlineData(150000, true)]
    [InlineData(150001, false)]
    public void AmountBoundaries(long minor, bool valid)
    {
        var t = new Transfer(Guid.NewGuid(), 1, 2, minor);
        Assert.Equal(valid, Rules.Validate(t) is null);
    }
    [Fact]
    public void ExpiryBoundary()
    {
        var clock = new FakeTimeProvider(new DateTimeOffset(2026,1,1,0,0,0,TimeSpan.Zero));
        var policy = new QuotePolicy(clock);
        var expiry = clock.GetUtcNow().AddMinutes(1);
        Assert.True(policy.IsValid(expiry));
        clock.Advance(TimeSpan.FromMinutes(1));
        Assert.False(policy.IsValid(expiry));
    }
    private sealed class RiskStub(bool allowed) : IRiskCheck
    {
        public Task<bool> AllowAsync(Transfer t, CancellationToken ct)
            => Task.FromResult(allowed);
    }
    private sealed class SubmitSpy : ISubmit
    {
        public List<Transfer> Calls { get; } = [];
        public Task SubmitAsync(Transfer t, CancellationToken ct)
        { Calls.Add(t); return Task.CompletedTask; }
    }
    [Fact]
    public async Task DeniedRiskNeverSubmits()
    {
        var spy = new SubmitSpy();
        var sut = new Submission(new RiskStub(false), spy);
        Assert.False(await sut.TryAsync(new(Guid.NewGuid(),1,2,100), default));
        Assert.Empty(spy.Calls);
    }
    [Fact]
    public void GeneratedDebitProperty()
    {
        const int seed = 271828;
        var random = new Random(seed);
        for (int i = 0; i < 10000; i++)
        {
            long a = random.NextInt64(0, 1_000_001);
            long b = random.NextInt64(0, 1_000_001);
            long x = random.NextInt64(1, 150_001);
            if (!Rules.CanDebit(a,x)) { Assert.True(a < x); continue; }
            Assert.True(a-x >= 0, $"seed={seed}, case={i}");
            Assert.Equal(a+b, (a-x)+(b+x));
        }
    }
}
```

The generated test is a deterministic property-style example; a full property framework adds automatic shrinking, generators and replay metadata. The conservation assertion here tests arithmetic, not the actual persistence implementation; Lab E independently checks durable postings. Extend with FsCheck generators for sequences of transfers and compare the real service to an independently maintained model. Generate invalid keys, negative amounts and account pairs; minimize a failing sequence by dropping commands while preserving failure.

TDD experiment: initially implement `CanDebit` with `balance > amount`; add boundary test asserting `CanDebit(100,100)` is true, observe red, fix to `>=`, rerun. Mutate `amount > 0` to `>= 0` and add a zero-amount test if mutant survives. NUnit equivalent: `[TestCase(100,100,true)]` and `Assert.That(Rules.CanDebit(a,b), Is.EqualTo(expected))`. MSTest equivalent: `[TestMethod] [DataRow(100L,100L,true)]` and `Assert.AreEqual(expected, Rules.CanDebit(a,b))`. Add framework packages to separate projects, not this xUnit project.

### Lab C — Real SQL schema and authoritative transaction

Save the following as `Bank.Tests/Schema.sql` and copy to test output using `<None Update="Schema.sql" CopyToOutputDirectory="PreserveNewest" />`. The fixture splits standalone GO lines; GO is a client batch separator, not T-SQL. All amounts are SGD minor units. The lab uses two tenants with equal account identifiers; only the application derives tenant identity from authenticated test claims. Transaction owns its commit; rejected commands are not durable receipts in this simplified policy. Successful replay returns the same ID, changed payload is conflict. Test-only fault argument is never exposed by the HTTP endpoint.

```sql
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 Label nvarchar(80) NOT NULL DEFAULT N'Account',
 Version rowversion NOT NULL,
 PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 FromId int NOT NULL, ToId int NOT NULL, AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 TransferId uniqueidentifier NOT NULL UNIQUE,
 PRIMARY KEY(TenantId,RequestId), CHECK(FromId<>ToId),
 FOREIGN KEY(TenantId,FromId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,ToId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL, AccountId int NOT NULL,
 SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,RequestId,AccountId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 EventId uniqueidentifier NOT NULL UNIQUE, SentUtc datetime2 NULL,
 PRIMARY KEY(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
INSERT dbo.Account(TenantId,AccountId,BalanceMinor) VALUES
 (1,1,100000),(1,2,50000),(2,1,100000),(2,2,50000);
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @Tenant int,@Key uniqueidentifier,@From int,@To int,@Amount bigint,@Fault bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51009,'Procedure owns transaction',1;
 IF @Tenant IS NULL OR @Key IS NULL OR @Key='00000000-0000-0000-0000-000000000000'
 OR @From IS NULL OR @To IS NULL OR @From<=0 OR @To<=0 OR @From=@To
 OR @Amount IS NULL OR @Amount<=0 OR @Amount>150000
 THROW 51001,'Invalid command',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lockResult int,@id uniqueidentifier,@f int,@t int,@a bigint;
  DECLARE @resource nvarchar(255)=CONCAT('request:',@Tenant,':',@Key);
  EXEC @lockResult=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',
    @LockOwner='Transaction',@LockTimeout=5000;
  IF @lockResult<0 THROW 51008,'Request lock unavailable',1;
  SELECT @id=TransferId,@f=FromId,@t=ToId,@a=AmountMinor FROM dbo.Receipt
   WHERE TenantId=@Tenant AND RequestId=@Key;
  IF @id IS NOT NULL
  BEGIN
   IF @f<>@From OR @t<>@To OR @a<>@Amount THROW 51002,'Key conflict',1;
   COMMIT; SELECT @id AS TransferId; RETURN;
  END;
  DECLARE @lo int=CASE WHEN @From<@To THEN @From ELSE @To END;
  DECLARE @hi int=CASE WHEN @From<@To THEN @To ELSE @From END;
  DECLARE @balance bigint;
  SELECT @balance=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@Tenant AND AccountId=@lo;
  IF @@ROWCOUNT<>1 THROW 51003,'Account missing',1;
  SELECT @balance=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@Tenant AND AccountId=@hi;
  IF @@ROWCOUNT<>1 THROW 51003,'Account missing',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@Amount
   WHERE TenantId=@Tenant AND AccountId=@From AND BalanceMinor>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51004,'Insufficient funds',1;
  IF @Fault=1 THROW 51005,'Lab failure after debit',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@Amount
   WHERE TenantId=@Tenant AND AccountId=@To;
  SET @id=NEWID();
  INSERT dbo.Receipt VALUES(@Tenant,@Key,@From,@To,@Amount,@id);
  INSERT dbo.Posting VALUES(@Tenant,@Key,@From,-@Amount),(@Tenant,@Key,@To,@Amount);
  INSERT dbo.Outbox(TenantId,RequestId,EventId) VALUES(@Tenant,@Key,NEWID());
  COMMIT; SELECT @id AS TransferId;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

The procedure serializes the same request identity, locks accounts in a consistent key order, and verifies balance in an atomic predicate. This reduces deadlocks but does not prove their absence in all workloads. Direct DML must be restricted in production; the fixture uses privileged credentials only in disposable infrastructure. Financial accounting, account-specific authorization, external rails and fraud policy are outside this lab. The unique receipt plus payload verification addresses ambiguous commit replay; a fresh key is not a safe retry.

### Lab D — ASP.NET Core, EF Core and Redis component

`Bank.Api/Store.cs`:

```csharp
using Bank.Domain;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using System.Data;
namespace Bank.Api;
public sealed class Account
{
    public int TenantId { get; set; }
    public int AccountId { get; set; }
    public long BalanceMinor { get; set; }
    public string Label { get; set; } = "Account";
    public byte[] Version { get; set; } = [];
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<Account> Accounts => Set<Account>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var e = b.Entity<Account>();
        e.ToTable("Account", "dbo");
        e.HasKey(a => new { a.TenantId, a.AccountId });
        e.Property(a => a.Version).IsRowVersion();
        e.Property(a => a.Label).HasMaxLength(80);
    }
}
public sealed class TransferStore(string cs)
{
    public async Task<Guid> PostAsync(int tenant, Transfer t, CancellationToken ct,
        bool fault = false)
    {
        await using var c = new SqlConnection(cs);
        await c.OpenAsync(ct);
        await using var cmd = new SqlCommand("dbo.PostTransfer",c)
            { CommandType=CommandType.StoredProcedure, CommandTimeout=15 };
        cmd.Parameters.Add("@Tenant",SqlDbType.Int).Value=tenant;
        cmd.Parameters.Add("@Key",SqlDbType.UniqueIdentifier).Value=t.Key;
        cmd.Parameters.Add("@From",SqlDbType.Int).Value=t.From;
        cmd.Parameters.Add("@To",SqlDbType.Int).Value=t.To;
        cmd.Parameters.Add("@Amount",SqlDbType.BigInt).Value=t.Minor;
        cmd.Parameters.Add("@Fault",SqlDbType.Bit).Value=fault;
        return (Guid)(await cmd.ExecuteScalarAsync(ct))!;
    }
}
```

`Bank.Api/Program.cs` (replace template):

```csharp
using Bank.Api;
using Bank.Domain;
using Microsoft.AspNetCore.Authentication;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using StackExchange.Redis;
using System.Security.Claims;
using System.Globalization;
var builder = WebApplication.CreateBuilder(args);
// Test host installs an authentication handler; all other environments are rejected.
if (!builder.Environment.IsEnvironment("Testing"))
    throw new InvalidOperationException("This API is a test-only laboratory.");
var cs=builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection missing");
var redis=builder.Configuration.GetConnectionString("Redis") ?? throw new InvalidOperationException("Redis connection missing");
var prefix=builder.Configuration["CachePrefix"] ?? throw new InvalidOperationException("Cache prefix missing");
builder.Services.AddAuthentication();
builder.Services.AddAuthorization();
builder.Services.AddProblemDetails();
builder.Services.AddDbContext<BankDb>(o=>o.UseSqlServer(cs));
builder.Services.AddSingleton(new TransferStore(cs));
builder.Services.AddSingleton<IConnectionMultiplexer>(_=>ConnectionMultiplexer.Connect(redis));
var app=builder.Build();
app.UseExceptionHandler();
app.UseAuthentication(); app.UseAuthorization();
static int Tenant(ClaimsPrincipal p) => int.Parse(p.FindFirstValue("tenant")!, CultureInfo.InvariantCulture);
app.MapPost("/transfers",async (Transfer t, ClaimsPrincipal user,TransferStore store,CancellationToken ct)=>
{
    if (Rules.Validate(t) is { } code) return Results.Problem(statusCode:400,extensions:new Dictionary<string,object?>{{"code",code}});
    try { return Results.Ok(new { transferId=await store.PostAsync(Tenant(user),t,ct) }); }
    catch(SqlException e) when(e.Number is 51002 or 51004)
    { return Results.Problem(statusCode:409,extensions:new Dictionary<string,object?>{{"code",e.Number==51002?"request.key_conflict":"payment.insufficient_funds"}}); }
    catch(SqlException e) when(e.Number==51003) { return Results.NotFound(); }
}).RequireAuthorization();
app.MapGet("/accounts/{id:int}",async(int id,ClaimsPrincipal user,BankDb db,CancellationToken ct)=>
{
    var tenant=Tenant(user);
    var row=await db.Accounts.AsNoTracking().Where(a=>a.TenantId==tenant && a.AccountId==id)
        .Select(a=>new { a.AccountId,a.BalanceMinor }).SingleOrDefaultAsync(ct);
    return row is null?Results.NotFound():Results.Ok(row);
}).RequireAuthorization();
app.MapGet("/reference/{id:int}",async(int id,ClaimsPrincipal user,IConnectionMultiplexer mux,BankDb db,CancellationToken ct)=>
{
    var tenant=Tenant(user); var key=$"{prefix}:{tenant}:{id}";
    var cache=mux.GetDatabase(); var value=await cache.StringGetAsync(key);
    if (value.HasValue) return Results.Ok(new { label=value.ToString() });
    var label=await db.Accounts.AsNoTracking().Where(a=>a.TenantId==tenant&&a.AccountId==id)
        .Select(a=>a.Label).SingleOrDefaultAsync(ct);
    if(label is null) return Results.NotFound();
    await cache.StringSetAsync(key,label,TimeSpan.FromSeconds(30));
    return Results.Ok(new { label });
}).RequireAuthorization();
app.Run();
public partial class Program { }
```

Reference labels are intentionally immutable during ordinary lab use; Redis is not consulted on the transfer or balance paths. A Redis failure causes the reference endpoint to fail rather than bypassing silently; production may choose bounded fallback. The test host uses a fake identity only; it exercises authorization policy routing, not cryptographic JWT validation. Lab I describes separate real-issuer tests. No endpoint trusts a caller-supplied tenant outside the test scheme. Use proper production identity and account entitlements in a separate implementation.

### Lab E — Testcontainers, WebApplicationFactory and financial invariant tests

Use a new SQL database and Redis prefix per test. The simple implementation starts both containers per test (expensive but isolated); move startup to a collection fixture only after proving reset isolation. Set a CI job timeout and retain container logs on failures. The image tags below are illustrative reproducible starting points; replace with approved patched digests. Do not use production credentials or network access. Testcontainers supplies connection strings with development credentials and test-only certificate settings.

`Bank.Tests/BankFixture.cs`:

```csharp
using System.Security.Claims;
using System.Text.Encodings.Web;
using System.Text.RegularExpressions;
using Microsoft.AspNetCore.Authentication;
using Microsoft.AspNetCore.Hosting;
using Microsoft.AspNetCore.Mvc.Testing;
using Microsoft.Extensions.Configuration;
using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.Logging;
using Microsoft.Extensions.Options;
using Microsoft.Data.SqlClient;
using Testcontainers.MsSql;
using Testcontainers.Redis;
using Xunit;

public sealed class TestIdentity(IOptionsMonitor<AuthenticationSchemeOptions> options,
    ILoggerFactory logger, UrlEncoder encoder)
    : AuthenticationHandler<AuthenticationSchemeOptions>(options,logger,encoder)
{
    protected override Task<AuthenticateResult> HandleAuthenticateAsync()
    {
        var value=Request.Headers["X-Test-Tenant"].ToString();
        if(value is not ("1" or "2"))
            return Task.FromResult(AuthenticateResult.NoResult());
        var identity=new ClaimsIdentity([new Claim("tenant",value),
            new Claim(ClaimTypes.NameIdentifier,"synthetic-actor-"+value)],Scheme.Name);
        return Task.FromResult(AuthenticateResult.Success(new AuthenticationTicket(
            new ClaimsPrincipal(identity),Scheme.Name)));
    }
}
public sealed class BankFactory(string sql,string redis,string prefix)
    : WebApplicationFactory<Program>
{
    protected override void ConfigureWebHost(IWebHostBuilder builder)
    {
        builder.UseEnvironment("Testing");
        builder.ConfigureAppConfiguration((_,c)=>c.AddInMemoryCollection(
            new Dictionary<string,string?> { ["ConnectionStrings:Bank"]=sql,
             ["ConnectionStrings:Redis"]=redis,["CachePrefix"]=prefix }));
        builder.ConfigureServices(s=>s.AddAuthentication("Test")
            .AddScheme<AuthenticationSchemeOptions,TestIdentity>("Test",_=>{}));
    }
}
public sealed class BankFixture : IAsyncLifetime
{
    private readonly MsSqlContainer _sql=new MsSqlBuilder("mcr.microsoft.com/mssql/server:2022-CU14-ubuntu-22.04").Build();
    private readonly RedisContainer _redis=new RedisBuilder("redis:7.4-alpine").Build();
    public string Sql { get; private set; }=null!;
    public string Redis => _redis.GetConnectionString();
    public string Prefix { get; }="test:"+Guid.NewGuid().ToString("N");
    public BankFactory Factory { get; private set; }=null!;
    public async Task InitializeAsync()
    {
        using var timeout=new CancellationTokenSource(TimeSpan.FromMinutes(5));
        await Task.WhenAll(_sql.StartAsync(timeout.Token),_redis.StartAsync(timeout.Token));
        var name="lab_"+Guid.NewGuid().ToString("N");
        var cs=new SqlConnectionStringBuilder(_sql.GetConnectionString());
        await using(var c=new SqlConnection(cs.ConnectionString))
        {
            await c.OpenAsync(timeout.Token);
            await using var cmd=new SqlCommand($"CREATE DATABASE [{name}]",c);
            await cmd.ExecuteNonQueryAsync(timeout.Token);
        }
        cs.InitialCatalog=name; Sql=cs.ConnectionString;
        await using(var c=new SqlConnection(Sql))
        {
            await c.OpenAsync(timeout.Token);
            await using(var compat=new SqlCommand($"ALTER DATABASE [{name}] SET COMPATIBILITY_LEVEL=160",c))
                await compat.ExecuteNonQueryAsync(timeout.Token);
            var text=await File.ReadAllTextAsync(Path.Combine(AppContext.BaseDirectory,"Schema.sql"),timeout.Token);
            foreach(var batch in Regex.Split(text,@"(?im)^\s*GO\s*$"))
            {
                if(string.IsNullOrWhiteSpace(batch)) continue;
                await using var cmd=new SqlCommand(batch,c);
                await cmd.ExecuteNonQueryAsync(timeout.Token);
            }
        }
        Factory=new BankFactory(Sql,Redis,Prefix);
    }
    public async Task DisposeAsync()
    {
        try { if(Factory is not null) await Factory.DisposeAsync(); }
        finally { try { await _redis.DisposeAsync(); } finally { await _sql.DisposeAsync(); } }
    }
    public async Task<long> ScalarAsync(string sql)
    {
        await using var c=new SqlConnection(Sql); await c.OpenAsync();
        await using var cmd=new SqlCommand(sql,c){CommandTimeout=15};
        return Convert.ToInt64(await cmd.ExecuteScalarAsync());
    }
}
```

The fixture's SQL text is controlled test code, not user input. `BankFixture` below is owned by each test invocation through xUnit v2 `IAsyncLifetime`, not shared as an `IClassFixture`. If converting to a shared collection, allocate separate databases and prefixes per test and dispose connection pools appropriately. On test startup failure ensure CI removes only its own test containers. Never disable cleanup globally. The API project is a test-only harness; an actual product API would use the production startup pipeline with only the necessary configuration overridden, and a separate test identity handler in the test assembly.

`Bank.Tests/TransferTests.cs`:

```csharp
using Bank.Api;
using Bank.Domain;
using Microsoft.Data.SqlClient;
using System.Net;
using System.Net.Http.Json;
using StackExchange.Redis;
using Xunit;
public sealed class TransferTests : IAsyncLifetime
{
    private readonly BankFixture f=new();
    public Task InitializeAsync()=>f.InitializeAsync();
    public Task DisposeAsync()=>f.DisposeAsync();
    private HttpClient Client(int tenant)
    {
        var c=f.Factory.CreateClient();
        c.DefaultRequestHeaders.Add("X-Test-Tenant",tenant.ToString());
        c.Timeout=TimeSpan.FromSeconds(30); return c;
    }
    private async Task AssertState(long a,long b,long receipts)
    {
        Assert.Equal(a,await f.ScalarAsync("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=1 AND AccountId=1"));
        Assert.Equal(b,await f.ScalarAsync("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=1 AND AccountId=2"));
        Assert.Equal(receipts,await f.ScalarAsync("SELECT COUNT_BIG(*) FROM dbo.Receipt WHERE TenantId=1"));
        Assert.Equal(receipts*2,await f.ScalarAsync("SELECT COUNT_BIG(*) FROM dbo.Posting WHERE TenantId=1"));
        Assert.Equal(receipts,await f.ScalarAsync("SELECT COUNT_BIG(*) FROM dbo.Outbox WHERE TenantId=1"));
        Assert.Equal(0L,await f.ScalarAsync("SELECT COUNT_BIG(*) FROM (SELECT RequestId FROM dbo.Posting WHERE TenantId=1 GROUP BY RequestId HAVING SUM(SignedMinor)<>0 OR COUNT(*)<>2) x"));
        Assert.Equal(100000L,await f.ScalarAsync("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=2 AND AccountId=1"));
        Assert.Equal(50000L,await f.ScalarAsync("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=2 AND AccountId=2"));
    }
    private sealed record Receipt(Guid TransferId);
    [Fact]
    public async Task DuplicateConcurrentRequestsCommitOnce()
    {
        using var c1=Client(1); using var c2=Client(1);
        var t=new Transfer(Guid.NewGuid(),1,2,12500);
        var responses=await Task.WhenAll(c1.PostAsJsonAsync("/transfers",t),c2.PostAsJsonAsync("/transfers",t));
        try
        {
            foreach(var r in responses) Assert.Equal(HttpStatusCode.OK,r.StatusCode);
            var a=await responses[0].Content.ReadFromJsonAsync<Receipt>();
            var b=await responses[1].Content.ReadFromJsonAsync<Receipt>();
            Assert.NotNull(a); Assert.NotNull(b); Assert.NotEqual(Guid.Empty,a!.TransferId);
            Assert.Equal(a.TransferId,b!.TransferId);
            using var conflict=await c1.PostAsJsonAsync("/transfers",t with {Minor=12501});
            Assert.Equal(HttpStatusCode.Conflict,conflict.StatusCode);
            using var json=System.Text.Json.JsonDocument.Parse(await conflict.Content.ReadAsStringAsync());
            Assert.Equal("request.key_conflict",json.RootElement.GetProperty("code").GetString());
            await AssertState(87500,62500,1);
        }
        finally { foreach(var r in responses) r.Dispose(); }
    }
    [Fact]
    public async Task CompetingDebitsCannotOverdraw()
    {
        using var c1=Client(1); using var c2=Client(1);
        var responses=await Task.WhenAll(
          c1.PostAsJsonAsync("/transfers",new Transfer(Guid.NewGuid(),1,2,80000)),
          c2.PostAsJsonAsync("/transfers",new Transfer(Guid.NewGuid(),1,2,80000)));
        try
        {
            Assert.Single(responses.Where(r=>r.StatusCode==HttpStatusCode.OK));
            Assert.Single(responses.Where(r=>r.StatusCode==HttpStatusCode.Conflict));
            await AssertState(20000,130000,1);
        }
        finally { foreach(var r in responses) r.Dispose(); }
    }
    [Fact]
    public async Task FailureAfterDebitRollsBackEverything()
    {
        var store=new TransferStore(f.Sql);
        var t=new Transfer(Guid.NewGuid(),1,2,12500);
        var ex=await Assert.ThrowsAsync<SqlException>(()=>store.PostAsync(1,t,default,fault:true));
        Assert.Equal(51005,ex.Number);
        await AssertState(100000,50000,0);
        await store.PostAsync(1,t,default);
        await AssertState(87500,62500,1);
    }
    [Fact]
    public async Task LostResponseCanBeReplayed()
    {
        var store=new TransferStore(f.Sql);
        var t=new Transfer(Guid.NewGuid(),1,2,12500);
        // Deliberately discard the first response after a known commit.
        var id=await store.PostAsync(1,t,default);
        using var c=Client(1);
        using var response=await c.PostAsJsonAsync("/transfers",t);
        response.EnsureSuccessStatusCode();
        Assert.Equal(id,(await response.Content.ReadFromJsonAsync<Receipt>())!.TransferId);
        await AssertState(87500,62500,1);
    }
    [Fact]
    public async Task TenantAndCacheIsolation()
    {
        using var anonymous=f.Factory.CreateClient();
        using var denied=await anonymous.GetAsync("/accounts/1");
        Assert.Equal(HttpStatusCode.Unauthorized,denied.StatusCode);
        using var mux=await ConnectionMultiplexer.ConnectAsync(f.Redis);
        await mux.GetDatabase().StringSetAsync($"{f.Prefix}:1:1","TenantOneOnly",TimeSpan.FromMinutes(1));
        using var a=Client(1); using var b=Client(2);
        Assert.Contains("TenantOneOnly",await a.GetStringAsync("/reference/1"));
        Assert.DoesNotContain("TenantOneOnly",await b.GetStringAsync("/reference/1"));
        using var unknown=await b.GetAsync("/accounts/999");
        Assert.Equal(HttpStatusCode.NotFound,unknown.StatusCode);
    }
}
```

These parallel HTTP tests exercise competing operations but do not prove a particular overlap. Lab G forces a lock interleaving. The lost-response test proves replay after a known commit, not an actual network failure at commit time. A controlled fault proxy or test server that drops the response after commit can additionally exercise the ambiguous-acknowledgement path. Avoid relying on the exception type alone to decide the outcome.

### Lab F — EF Core provider-specific behavior and Redis tests

Create `Bank.Tests/ProviderTests.cs` using the same per-test fixture pattern as Lab E. This test verifies rowversion, not a mock of SaveChanges:

```csharp
using Bank.Api;
using Microsoft.EntityFrameworkCore;
using Xunit;
public sealed class ProviderTests : IAsyncLifetime
{
    private readonly BankFixture f=new();
    public Task InitializeAsync()=>f.InitializeAsync();
    public Task DisposeAsync()=>f.DisposeAsync();
    [Fact]
    public async Task RowVersionRejectsStaleUpdate()
    {
        var options=new DbContextOptionsBuilder<BankDb>().UseSqlServer(f.Sql).Options;
        await using var a=new BankDb(options); await using var b=new BankDb(options);
        var x=await a.Accounts.SingleAsync(x=>x.TenantId==1&&x.AccountId==1);
        var y=await b.Accounts.SingleAsync(x=>x.TenantId==1&&x.AccountId==1);
        x.Label="first"; await a.SaveChangesAsync();
        y.Label="second";
        await Assert.ThrowsAsync<DbUpdateConcurrencyException>(()=>b.SaveChangesAsync());
        await using var verify=new BankDb(options);
        Assert.Equal("first",(await verify.Accounts.AsNoTracking().SingleAsync(x=>x.TenantId==1&&x.AccountId==1)).Label);
    }
    [Fact]
    public async Task DatabaseConstraintCannotBeBypassedByEf()
    {
        var options=new DbContextOptionsBuilder<BankDb>().UseSqlServer(f.Sql).Options;
        await using var db=new BankDb(options);
        var account=await db.Accounts.SingleAsync(x=>x.TenantId==1&&x.AccountId==1);
        account.BalanceMinor=-1;
        await Assert.ThrowsAsync<DbUpdateException>(()=>db.SaveChangesAsync());
        Assert.Equal(100000L,await f.ScalarAsync("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=1 AND AccountId=1"));
    }
}
```

Provider-specific test expansion: case sensitivity with the production collation; decimal precision/rounding; actual SQL translation and ordering; parameterization; FK and unique constraint errors; snapshot conflicts when snapshot isolation is enabled; cancellation during a command; connection pool saturation with a deliberately small pool. Capture `ToQueryString()` for diagnosis, but assert returned rows and execution evidence rather than exact generated SQL unless the SQL shape itself is a contract.

Redis extension: write a unique key with 250 ms TTL, poll `KeyExistsAsync` with a bounded deadline and short delays until absent; do not require expiry at an exact wall-clock millisecond. Test wrong serialization version, eviction, cache miss and Redis unavailable. To test outage, stop only the disposable Redis container after warmup and verify transfers still commit, while the reference endpoint returns a safe technical failure within the configured client deadline. Actual failover testing needs a multi-node topology; one container cannot prove cluster correctness. Never cache available-funds authorization decisions.

### Lab G — Forced concurrency, multi-session SQL and fault injection

In a disposable database initialized with Lab C, run Session A and B in separate SQL clients. Use a fresh database for each independent experiment. The WAITFOR below provides a manual observation window, not deterministic automated synchronization.

Session A:

```sql
BEGIN TRAN;
UPDATE dbo.Account SET Label=N'lock held' WHERE TenantId=1 AND AccountId=1;
SELECT @@SPID AS HolderSession;
-- Keep this transaction open while Session B begins; then execute ROLLBACK.
```

Session B:

```sql
SET LOCK_TIMEOUT 3000;
DECLARE @k uniqueidentifier=NEWID();
EXEC dbo.PostTransfer 1,@k,1,2,12500,0;
-- Expected: lock timeout if A still owns the conflicting lock.
SELECT XACT_STATE() AS State,@@TRANCOUNT AS OpenTransactions;
```

Always execute `ROLLBACK` in A, then verify both balances and absence of receipt. For automated scheduling, hold an explicit SQL transaction on connection A, signal a TaskCompletionSource after the lock is acquired, start B, observe `sys.dm_exec_requests.blocking_session_id` using a third connection with appropriate test-only permissions, then release A. Bound observation to a deadline and fail if B completes unexpectedly. Do not use fixed sleeps to assert blocking. A blocked operation may time out first; record the actual result and configure timeouts deliberately. Test deadlock on a separate scratch table by acquiring rows in opposite order from two sessions; assert one victim error 1205, then retry the whole idempotent operation. Do not deliberately deadlock a production ledger.

Fault matrix:

| Fault point | Expected durable state | Recovery |
|---|---|---|
| Before debit | No receipt/posting/outbox | Retry if transient |
| After debit, before credit | No partial effects | Verify rollback |
| After commit, response lost | One receipt, two postings, one event | Same-key replay |
| Redis unavailable | Authoritative SQL unaffected | Bounded degraded read policy |
| SQL unavailable | No claimed success | Reject or mark unknown |
| Worker crash after publish | Event may redeliver | Durable inbox deduplication |
| Poison event | Checkpoint not silently advanced | Quarantine and controlled repair |

Use network proxy fault injection in an isolated environment with explicit authorization and stop conditions. Killing a database session after an observed commit is not the same as killing it before commit; verify evidence independently. Use a separate test process or broker fixture for outbox delivery, as the core lab only persists outbox intent and does not implement delivery.

### Lab H — Database migration and deployment compatibility

The core lab uses reviewed SQL scripts. For EF-owned schema, create a separate MigrationLab project and database. Install `Microsoft.EntityFrameworkCore.Design` and the `dotnet-ef` tool on the approved 10.0 servicing version. Use a local tool manifest and pinned tool version. Example sequence:

```bash
dotnet ef migrations add Initial --project MigrationLab
dotnet ef migrations script 0 Initial --project MigrationLab -o v1.sql
dotnet ef database update Initial --project MigrationLab
# Seed representative v1 rows including null/edge values using controlled SQL.
# Modify model additively; then:
dotnet ef migrations add AddReference --project MigrationLab
dotnet ef migrations script Initial AddReference --project MigrationLab -o upgrade.sql
dotnet ef migrations script --idempotent --project MigrationLab -o deploy.sql
dotnet ef migrations has-pending-model-changes --project MigrationLab
```

This is an extension exercise requiring a design-time context and model, not commands against the core lab. Test applying the exact deploy artifact to an empty database and an N-1 populated database; verify schema, row counts, constraints, reference values, compatibility of old and new applications, and operation duration. Apply idempotent script twice and confirm no duplicate data. Test rolling deployment with expand/backfill/contract; never drop a column while older binaries still read it. Simulate interrupted backfill and resume from a durable checkpoint. Rollback may be a forward fix or restore, not necessarily a down migration. Restore rehearsal must meet RPO/RTO and financial reconciliation. Microsoft recommends reviewing and testing migration scripts before production [R4].

### Lab I — Contract, architecture, security and acceptance tests

Add a domain dependency rule to `Bank.Tests/ArchitectureTests.cs`:

```csharp
using Bank.Domain;
using Xunit;
public sealed class ArchitectureTests
{
    [Fact]
    public void DomainDoesNotDependOnInfrastructure()
    {
        var names=typeof(Transfer).Assembly.GetReferencedAssemblies().Select(a=>a.Name??"");
        Assert.DoesNotContain(names,n=>n.StartsWith("Microsoft.EntityFrameworkCore",StringComparison.Ordinal)
            ||n.StartsWith("Microsoft.AspNetCore",StringComparison.Ordinal)
            ||n.StartsWith("Microsoft.Data.SqlClient",StringComparison.Ordinal)
            ||n.StartsWith("StackExchange.Redis",StringComparison.Ordinal)
            ||n.StartsWith("Bank.Api",StringComparison.Ordinal));
    }
}
```

Extend with NetArchTest or ArchUnitNET rules for real application/infrastructure projects, controller/handler dependencies, public endpoint authorization metadata, and prohibited synchronous blocking. Assembly checks catch direct references but not reflection, transitive dependencies or runtime behavior; pair with analyzers and code review.

Contract experiment: freeze a consumer example requiring `transferId` UUID on success and `code=request.key_conflict` on 409. Run provider verification against each supported consumer version; intentionally rename the field and verify a failing consumer test. Pact consumer tests generate interactions, provider tests replay them with provider states, and a contract broker records compatibility for deployment decisions. The Lab E HTTP tests are provider-side contract assertions, not a full Pact pipeline. Add a separate Pact project following the pinned PactNet version docs; use the deployed localhost provider where required by the verifier rather than assuming TestServer transport works. Test event schema fixtures with missing required fields, additional optional fields and unknown versions. Snapshot example: parse Problem Details JSON, select only `type`, `status`, `code`, normalize environment-dependent URI, serialize with stable property order and compare with reviewed golden file. Do not include customer IDs, tokens or stack traces.

Security acceptance matrix: valid JWT vs wrong issuer/audience/signature/expiry; authenticated but unauthorized actor; cross-tenant object access; mass assignment; SQL injection prevention; CSRF for cookie sessions; outbound destination policy; logging redaction; denial-of-service limits; maker-checker self-approval; revocation race. The fake identity fixture only tests endpoint authorization and tenant scoping. For real JWT tests, host the product API with test signing keys and validate using the actual JWT handler; run a smaller deployed test against the approved identity provider and ingress. Ensure production rejects `X-Test-Tenant`, disabled validation flags and any fault hook. Use SAST, dependency and secret scans plus authorized DAST against a test environment. No real customer data or live financial rails.

### Lab J — Benchmarking, load testing, chaos and CI/CD

Microbenchmark separate from xUnit and in Release mode. Add BenchmarkDotNet to a console project targeting net10.0, reference Bank.Domain. Use a baseline with equivalent semantics; do not compare a correct method to an incorrect one just for throughput.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Bank.Domain;
BenchmarkRunner.Run<ValidationBench>();
[MemoryDiagnoser]
public class ValidationBench
{
    private readonly Transfer valid=new(Guid.Parse("d23bdfbf-3f69-4f7d-a4d8-ad8d84a2645b"),1,2,12500);
    [Benchmark(Baseline=true)] public string? PatternRules()=>Rules.Validate(valid);
    [Benchmark] public string? IfRules()
    {
        if(valid.Key==Guid.Empty)return "request.key_required";
        if(valid.From<=0||valid.To<=0)return "account.invalid";
        if(valid.From==valid.To)return "account.same";
        if(valid.Minor<=0||valid.Minor>150000)return "amount.invalid";
        return null;
    }
}
```

Benchmark harness may optimize constant-like workloads; extend with parameterized valid/invalid inputs and verify equivalent results first. Measure mean, distribution, allocation and GC; use isolated machine and record CPU, SDK, runtime, compiler, frequency, build configuration and benchmark commit. Microbenchmark results cannot establish HTTP SLOs.

k6 sample for a **separately deployed synthetic staging API** with real approved test authentication, not the in-process fixture. The read workload avoids exhausting balances. Use a short-lived staging token via secure CI injection; never log it. Restrict target allowlist and avoid real endpoints. Example thresholds are proposed, not production requirements.

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options = {
  scenarios: { reads: { executor: 'constant-arrival-rate', rate: 100,
    timeUnit: '1s', duration: '2m', preAllocatedVUs: 30, maxVUs: 100 } },
  thresholds: { http_req_failed: ['rate<0.001'],
    http_req_duration: ['p(95)<200','p(99)<500'],
    checks: ['rate>0.999'], dropped_iterations: ['count==0'] }
};
export default function() {
  const r=http.get(`${__ENV.BASE_URL}/accounts/1`,{
    headers:{Authorization:`Bearer ${__ENV.TEST_TOKEN}`},timeout:'3s'});
  check(r,{'status 200':x=>x.status===200,'has balance':x=>{
    try {return Number.isFinite(x.json('balanceMinor'));} catch {return false;}
  }});
}
```

Load test: representative stable traffic mix; stress: increase rate to identify saturation and graceful rejection; spike: rapid burst; soak: multi-hour sustained workload to expose leaks, log growth and expiry cycles; recovery: verify latency and backlog return to baseline. Write workloads need a deterministic manifest, unique request identities per logical operation, sufficient funds or explicit rejection mix, and post-run reconciliation. Avoid closed-loop-only workloads when measuring offered rate; report dropped iterations and achieved throughput. Do not use real financial credentials. In chaos tests define steady-state hypothesis, blast radius, stop thresholds, rollback owner, and recovery verification. Start with container failure, then isolated staging dependency latency, failover and network partition. Never run fault injection on production without separately approved controls.

CI example (GitHub Actions, illustrative VSTest runner; assumes committed package locks and SQL script copied to output). Pin actions to reviewed commit SHAs in production rather than mutable tags. Hosted Linux runner must support the chosen SQL image and Docker.

```yaml
name: bank-verification
on: [push, pull_request]
permissions:
  contents: read
jobs:
  tests:
    runs-on: ubuntu-latest
    timeout-minutes: 30
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-dotnet@v4
        with:
          dotnet-version: '10.0.x'
      - run: dotnet restore --locked-mode
      - run: dotnet build -c Release --no-restore -warnaserror
      - run: dotnet test -c Release --no-build --logger trx --collect:"XPlat Code Coverage" --results-directory TestResults
      - uses: actions/upload-artifact@v4
        if: always()
        with:
          name: test-evidence
          path: TestResults
          retention-days: 14
```

Add actual coverage gate tool, mutation pipeline, secret/dependency scanning, contract compatibility gate, migration test and load/chaos jobs before calling this a full CI/CD solution. Restrict access to artifacts; scrub logs and test evidence. Do not run untrusted PR code with privileged deployment credentials. For Azure DevOps use DotNetCoreCLI, PublishTestResults and approved environment checks; preserve artifact digest through promotion. Use separate pipeline stages and approval for deployment to financial production.

## 06 — Enterprise scenarios

### Banking test portfolio

| Scenario | Primary risks | Required tests and evidence |
|---|---|---|
| Internal transfer | Duplicate debit, overdraft | Boundary unit tests; SQL competing sessions; independent postings and balance reconciliation |
| External payment | Unknown outcome, duplicate submission | Sandbox contract; lost acknowledgment; original reference status query; no blind resubmission |
| Maker-checker | Self-approval, revoked entitlement | Resource policy tests; simultaneous revocation/approval; audit evidence |
| FX conversion | Rounding, stale quote | Exact minor-unit and rounding fixtures by currency; fake time; quote version enforcement |
| Daily payment limit | Cross-account write skew | Two sessions competing for guard row; transactional limit check |
| End-of-day batch | Missing dates, partial batch | Calendar/DST tests; frozen manifest; checkpoint restart; every item accounted for |
| CQRS statement | Stale or missing events | Ordered replay; duplicate inbox; projection rebuild against source watermark |
| Cache | Tenant leakage, stale financial decision | Scoped key tests; stale-fill schedule; outage; authoritative write test |
| Security audit | Missing or sensitive events | Approved redaction fixtures; durable audit verification; restricted access |
| Disaster recovery | Lost receipts, split brain | Restore rehearsal; writer fencing; recovery of unknown external outcomes |

### Independent financial reconciliation

Run the following against a **quiescent** disposable lab database after each batch or concurrent test. In production use an approved consistent snapshot and watermark rather than independent read-committed queries while writes continue. The expected outcome is zero rows for each discrepancy query. Do not repair balances automatically from these queries. First investigate and establish authoritative facts; use approved corrections or compensating transactions.

```sql
-- Verify exact signed posting for each side, not just zero net amount.
SELECT r.TenantId,r.RequestId
FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.FromId,r.ToId,r.AmountMinor
HAVING COUNT(p.AccountId)<>2
 OR SUM(CASE WHEN p.AccountId=r.FromId AND p.SignedMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=r.ToId AND p.SignedMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
-- Verify the expected durable integration intent.
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId
WHERE o.EventId IS NULL;
-- Verify each account's balance against independently specified opening fixtures.
WITH Opening AS (
 SELECT * FROM (VALUES (1,1,100000),(1,2,50000),(2,1,100000),(2,2,50000))
 v(TenantId,AccountId,InitialMinor)
), Movement AS (
 SELECT TenantId,AccountId,SUM(CONVERT(decimal(38,0),SignedMinor)) AS NetMinor
 FROM dbo.Posting GROUP BY TenantId,AccountId
)
SELECT o.TenantId,o.AccountId,a.BalanceMinor,
 CONVERT(decimal(38,0),o.InitialMinor)+COALESCE(m.NetMinor,0) AS ExpectedMinor
FROM Opening o FULL JOIN dbo.Account a ON a.TenantId=o.TenantId AND a.AccountId=o.AccountId
LEFT JOIN Movement m ON m.TenantId=a.TenantId AND m.AccountId=a.AccountId
WHERE a.AccountId IS NULL OR o.AccountId IS NULL OR
 a.BalanceMinor<>CONVERT(decimal(38,0),o.InitialMinor)+COALESCE(m.NetMinor,0);
```

A zero global net balance is necessary but not sufficient: two incorrect per-account balances can offset each other. For external settlement add independent rail statement reconciliation, currency, fees, value dates and reconciliation exceptions. For a generated workload store a manifest of logical commands and compare successful durable receipts to expected input identities; a balanced but omitted transfer is still a defect.

```mermaid
flowchart LR
 M[Independent input manifest] --> V[Reconciliation oracle]
 R[Durable receipts] --> V
 P[Signed postings] --> V
 A[Account balances] --> V
 O[Outbox and consumer receipts] --> V
 V --> D{Discrepancies?}
 D -- Yes --> X[Quarantine and investigate]
 D -- No --> C[Evidence for release or close]
```

## 07 — Performance, security and operations

### Quantitative engineering worksheet

These are modeled examples, not measured results. Use equivalent workloads, warmup, randomized run order, repeated runs, confidence intervals where appropriate, and record environment details. Compare throughput at fixed latency and correctness criteria, not simply maximum successful requests.

| Calculation | Example |
|---|---|
| Serial test runtime | 2,000 unit tests × 3 ms + 200 integration tests × 200 ms + 20 E2E × 10 s = 246 s excluding startup |
| Ideal integration shard | 40 s / 4 = 10 s before container startup and shared resource contention |
| Amdahl bound | 80% parallelizable with 8 workers: 1/(0.2+0.8/8) = 3.33× |
| Coverage | 840 / 1,000 instrumented lines = 84%; 140 / 200 branches = 70% |
| Mutation score | 72 killed, 18 survived, 10 no-coverage = 72%; report timeouts separately |
| Flaky-suite risk | 100 independent tests each with 0.1% spurious failure: 1−0.999^100 ≈ 9.52% |
| Little's Law | 500 requests/s × 0.2 s mean duration = 100 mean concurrent requests |
| SQL occupancy | 500 requests/s × 2 commands × 0.025 s = 25 mean occupied connections |
| Load sample | 100 requests/s × 120 s = 12,000 offered requests; verify achieved count and drops |
| Recovery backlog | 300 jobs/s × 600 s downtime = 180,000; at 500/s service, drain in 900 s while arrivals continue |
| Retention | 200 MB evidence/run × 20 runs/day × 14 days = 56 GB before compression |

For rare failure rates, zero observed failures does not establish a zero true failure rate. Under an independent Bernoulli model, zero failures in N observations has an approximate one-sided 95% upper bound of 3/N. For 12,000 requests this is about 0.025%; correlated outages invalidate the independence assumption. Do not extrapolate a short load run into an annual SLA.

### Benchmark measurement matrix (fill after execution)

| Experiment | Baseline | Candidate | Measurements | Gate |
|---|---|---|---|---|
| Pure validation | If statements | Pattern rules | ns/op, B/op, allocation | Equivalent outputs first |
| Fixture strategy | Container per test | Shared container, DB per test | suite p50/p95, leak count | Zero isolation failures |
| SQL transfer | Sequential | Bounded concurrent | TPS, p95/p99, lock waits, log rate | No discrepancies |
| Query projection | Existing query | Covering index candidate | reads, CPU, actual rows | Correct result and measured improvement |
| Redis read | Cold | Warm | hit ratio, p95, origin QPS | Correct tenant data |
| Chaos | Healthy | Dependency unavailable | error rate, recovery time, backlog | No duplicate financial effects |

Run `dotnet test -c Release --logger trx`, capture provider exception numbers, SQL actual plans and `SET STATISTICS IO,TIME ON` in controlled SQL sessions. Use Query Store for historical plan comparison, not as proof of per-request latency. Use `dotnet-counters monitor --process-id <pid> System.Runtime`, `dotnet-trace collect --process-id <pid>` for bottlenecks and inspect Redis `INFO stats` and `INFO memory` using restricted lab credentials. Correlate workload phases, commit IDs and timestamps. Never log connection strings, access tokens or real financial identifiers.

### Quality gate policy (proposed, tune to risk)

| Stage | Gate | Policy |
|---|---|---|
| Local | Compile, analyzer, fast unit | Fail on errors, changed domain rules covered |
| PR | Unit, architecture, real SQL/Redis component | All required tests pass; no silent skips |
| PR | Coverage | Illustrative changed-line 85%, branch 75%; exceptions reviewed; never substitute for invariant tests |
| Nightly | Mutation, generated properties, expanded concurrency | Critical surviving mutants reviewed; reproducible seeds |
| Release | Contract verification, migration N-1, E2E | Supported consumers and upgrade paths pass |
| Staging | Load, stress, soak, failover | Approved latency/error/recovery limits and zero financial discrepancies |
| Production promotion | Security scans, evidence, approval | Artifact identity and change authorization verified |
| Post-deploy | Synthetic probes, canary, reconciliation | Roll forward/back or stop according to release plan |

```mermaid
flowchart LR
 C[Commit] --> F[Fast tests and analyzers]
 F --> I[Real provider and HTTP tests]
 I --> S[Security and contract gates]
 S --> M[Migration rehearsal]
 M --> P[Staging load and chaos]
 P --> A[Approval and immutable artifact]
 A --> D[Canary deployment]
 D --> R[Reconcile and monitor]
```

Coverage thresholds are examples, not approved bank policy. A changed-line gate requires a diff-aware tool; the CI sample collects coverage only. Mutation, contract and security tooling require actual configuration and enforced exit codes. Keep a documented exception process, owner, expiry and compensating evidence. A flaky test cannot be silently retried until green; retain first failure and quarantine only with an issue, owner, deadline and alternate evidence. Mandatory financial invariant tests cannot be waived solely to meet a deadline.

### Operational runbooks

| Incident | Diagnose | Corrective action and exit evidence |
|---|---|---|
| Flaky test | Capture seed, timestamps, ordering, runner and first failure | Reproduce with isolation or controlled schedule; repeated clean runs |
| Container startup | Inspect Docker resources, readiness, image architecture | Pin compatible image; readiness query; no orphan resources |
| SQL deadlock | Capture victim and graph | Fix acquisition order; retry complete idempotent command; reconcile |
| Connection pool pressure | Compare pool wait and SQL waits | Bound parallelism; dispose connections; latency normal |
| Redis failure | Confirm network, timeout and cache policy | Restore or bounded degradation; no financial write dependence |
| Migration regression | Compare exact artifact and schema history | Approved forward fix or restore; data verified |
| Contract break | Identify consumer and incompatible field | Restore compatibility; provider verification passes |
| Performance regression | Compare hardware, rate, plans and GC | Reproduce bottleneck; rerun matched benchmark |
| Financial discrepancy | Freeze affected operations; preserve receipts and postings | Independent reconciliation and approved correction |
| Secret in evidence | Restrict access, revoke exposed credentials | Incident review, scrub artifacts and verify prevention |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred approach |
|---|---|---|
| Coverage as sole quality objective | False confidence | Risk-based evidence |
| All tests are E2E | Slow and fragile feedback | Layered portfolio |
| All tests are unit tests | Missing integration semantics | Real-provider tests |
| Mock every internal method | Refactor breaks tests | Public behavior assertions |
| Mock DbSet LINQ | False SQL equivalence | SQL Server provider |
| EF InMemory for transaction proof | No relational fidelity | Actual SQL |
| SQLite proves SQL Server semantics | Provider divergence | Target engine |
| EnsureCreated proves upgrades | No migration history | Apply exact migration artifacts |
| Shared mutable fixture | Order dependence | Owned test data |
| Rollback wrapper around independent commits | Effects leak | Unique database |
| Production database in tests | Data and availability risk | Disposable environment |
| Global Redis flush | Cross-test destruction | Owned prefixes |
| Unpinned container tag | Nonreproducibility | Approved digest |
| Container started equals ready | Startup races | Connectivity readiness |
| Fixed sleep for race tests | Flakiness | Barriers and explicit state |
| Unlimited Task.WhenAll | Resource exhaustion | Bounded workload |
| Shared parallel DbContext | Undefined operation behavior | Independent contexts |
| Ignored task exceptions | False pass | Await and inspect faults |
| Wall-clock dependent unit test | Nondeterminism | FakeTimeProvider |
| Fake clock assumed to control SQL | Wrong expiration assumptions | Test external clocks separately |
| Random seed not recorded | Failure cannot replay | Persist seed |
| Snapshot auto-approval | Undetected contract changes | Review diff |
| Only happy-path contracts | Compatibility gaps | Error and boundary contracts |
| Mock identity proves JWT security | Missing cryptographic evidence | Real handler tests |
| Fault hooks in production | Security risk | Test-only controls |
| Retrying flaky tests until green | Hidden defect | Capture first failure |
| Only total balance checked | Offset errors hidden | Per-account and receipt checks |
| Fresh retry key after timeout | Duplicate debit | Same-key replay |
| Assume HTTP error means rollback | Unknown outcome mishandled | Durable verification |
| Live external payment in CI | Actual financial effects | Sandbox |
| Stopwatch once | No stable evidence | Controlled repeats |
| Benchmark Debug builds | Misleading timings | Release builds |
| Ignore dropped load iterations | Understated saturation | Offered and achieved rates |
| Test p99 from tiny sample | Unstable estimate | Adequate sample and distribution |
| Chaos without stop conditions | Uncontrolled impact | Approved scope and rollback |
| Logging secrets in test output | Data exposure | Redaction and restricted artifacts |
| Mutation score counts invalid mutants as killed | Inflated confidence | Transparent denominator |
| CI artifact not same as deployed artifact | Evidence mismatch | Digest-based promotion |
| Ignored skips on critical suite | Missing controls | Required test inventory |
| Test implementation duplicates oracle | Shared bug | Independent model |

## 09 — Testing and validation strategy

The following is a proposed verification inventory. Labs B/E/F/I provide concrete examples for selected cases; the others are specified tests to implement, not executed results. Record environment, commit, test case ID, owner, expected/actual, evidence path and disposition. Financial gates require exact durable state, not merely a successful HTTP code.

| ID | Test | Expected outcome |
|---|---|---|
| T01 | Empty request key | Validation error |
| T02 | Nonpositive account ID | Validation error |
| T03 | Same source and destination | Validation error |
| T04 | Zero or negative amount | Rejected |
| T05 | Maximum allowed amount | Valid structure |
| T06 | Above maximum | Rejected |
| T07 | Exact balance debit | Accepted if other rules hold |
| T08 | Generated arithmetic boundary values | No negative balance, conservation |
| T09 | Quote expires at exact instant | Invalid |
| T10 | Denied risk | No submission |
| T11 | Canceled async dependency | No unobserved task, no false success |
| T12 | Multiple task faults | All diagnostic faults observed |
| T13 | Same-key concurrent HTTP requests | One receipt, two postings, same transfer ID |
| T14 | Same key changed amount | Conflict, original receipt retained |
| T15 | Two competing unaffordable debits | One accepted, one rejected |
| T16 | Failure after debit | All effects roll back |
| T17 | Response discarded after commit | Replay returns same transfer ID |
| T18 | Actual network interruption at commit | Outcome verified using original identity |
| T19 | Missing destination account | No financial effect |
| T20 | Negative direct EF balance | CHECK rejects |
| T21 | Stale rowversion | Concurrency exception |
| T22 | Different tenant same account ID | No cross-tenant effect |
| T23 | Anonymous HTTP request | 401 |
| T24 | Invalid JWT signature | 401 in real-handler suite |
| T25 | Wrong audience/issuer | 401 |
| T26 | Valid token, missing permission | 403 or concealment per contract |
| T27 | Mass assignment | Privileged state not overwritten |
| T28 | Redis tenant key separation | No cross-tenant value |
| T29 | Redis TTL | Eventually absent by test deadline |
| T30 | Redis unavailable | Financial write unaffected |
| T31 | Forced SQL blocking | Observed blocking and clean rollback |
| T32 | Deadlock scratch experiment | Victim 1205, no leaked transaction |
| T33 | Empty database migration | Expected schema |
| T34 | N-1 migration with data | Data and invariants preserved |
| T35 | Reapply idempotent migration script | No duplicate effects |
| T36 | Older app during expand phase | Still compatible |
| T37 | Consumer requires transferId | Rename breaks verification |
| T38 | Error contract snapshot | Reviewed stable public shape |
| T39 | Duplicate event delivery | One local consumer effect |
| T40 | Projection ordering gap | No silent checkpoint skip |
| T41 | Domain references infrastructure | Architecture test fails |
| T42 | Mutation removes exact-balance boundary | Test kills mutant |
| T43 | Sustained load | SLO gates met at offered workload |
| T44 | Stress overload | Controlled rejection, no corruption |
| T45 | Soak | No unbounded memory, connection or log growth |
| T46 | Worker crash and restart | Durable jobs recover |
| T47 | Reconciliation finds swapped postings | Discrepancy detected despite zero net |
| T48 | Restore rehearsal | RPO/RTO plus financial reconciliation |
| T49 | Redaction test | No secrets in responses or artifacts |
| T50 | Maker-checker race | Self-approval and revoked entitlement denied |

## 10 — Production readiness checklist

- [ ] Requirement-to-test traceability for critical business invariants.
- [ ] Approved test taxonomy and suite ownership.
- [ ] Domain rules covered by boundary and generated tests.
- [ ] Expected rejections distinguished from technical failure.
- [ ] Real SQL Server engine and compatibility level tested.
- [ ] Redis real-provider behavior tested where used.
- [ ] Container images and dependencies pinned and scanned.
- [ ] Test data synthetic and environment disposable.
- [ ] No production credentials in CI.
- [ ] Database and Redis isolation verified under parallel runs.
- [ ] Asynchronous tasks awaited; cancellation and timeouts bounded.
- [ ] No unbounded fan-out or fixed sleeps as synchronization.
- [ ] Time-dependent application code uses controllable clock.
- [ ] Failing generated cases retain seed and input sequence.
- [ ] SQL concurrency tests use independent sessions.
- [ ] Same-key replay and changed-payload conflict tested.
- [ ] Actual ambiguous outcome recovery rehearsed.
- [ ] Financial rollback verified after injected failures.
- [ ] Per-account and per-receipt reconciliation automated.
- [ ] External settlement sandbox and reconciliation verified.
- [ ] Consumer contracts verified for supported versions.
- [ ] Snapshot changes reviewed and redacted.
- [ ] Migration artifacts tested against empty and N-1 databases.
- [ ] Rolling version compatibility tested.
- [ ] Production identity and tenant authorization negatively tested.
- [ ] Test authentication and fault hooks absent from production.
- [ ] Security scanning and secret detection enforced.
- [ ] Architecture tests and analyzer rules enforced.
- [ ] Coverage and mutation denominators documented.
- [ ] Flaky-test quarantine has owner and expiry.
- [ ] Load tests report offered and achieved traffic and drops.
- [ ] Stress and soak limits approved and measured.
- [ ] Chaos scope, stop conditions and rollback approved.
- [ ] CI failure artifacts redacted and retention limited.
- [ ] Exact tested artifact promoted by digest.
- [ ] Restore, canary and rollback/forward-fix procedures rehearsed.
- [ ] Financial integrity incidents block release independently of availability SLO.
- [ ] Required evidence reviewed and signed off by accountable owners.

## 11 — Architecture Decision Record

### ADR-BE-018 — Risk-based layered verification with real-provider financial tests

**Status:** Proposed; not an approved production policy.

**Context:** Enterprise banking services use ASP.NET Core, EF Core, SQL Server and Redis. Fast feedback is valuable, but data-provider semantics, concurrency, identity, durable business effects and recovery cannot be established by mocks alone. Distributed dependencies require compatibility and controlled failure testing. Test execution must remain isolated and reproducible.

**Decision:** Use xUnit for the baseline .NET suite; pure domain unit and generated tests for local invariants; real SQL Server and Redis Testcontainers for provider-dependent integration; WebApplicationFactory for component-level HTTP contracts; separate real-authentication and deployed E2E tests; migration and contract gates; bounded multi-session concurrency and fault injection; independent reconciliation; benchmark and chaos evidence in approved environments. Adopt Testcontainers where platform support permits; otherwise use a dedicated disposable equivalent environment. Use TimeProvider for application time-dependent decisions, explicit fixture ownership, stable test identities and repeatable seeds. Treat coverage and mutation as diagnostic signals. No test or availability SLO excuses financial discrepancies.

**Alternatives:** All-mock testing (fast but insufficient fidelity); E2E-only (expensive, fragile diagnosis); shared persistent database (lower setup cost but isolation risk); single container per suite (acceptable if unique database/reset and namespace isolation verified); cloud-only integration (needed for cloud topology, expensive for every commit). NUnit and MSTest remain valid alternatives when organizational tooling favors them.

**Consequences:** Increased CI infrastructure cost and test maintenance; higher confidence in transaction and integration behavior; need for image maintenance, test orchestration, data isolation and evidence governance. Optimize suite time only after measuring isolation and reliability. Separate deterministic release gates from statistically evaluated performance thresholds.

**Acceptance criteria:** Required tests pass on an approved runtime; zero unexplained financial discrepancies; verified compatibility and migration; security gates and recovery rehearsals complete; evidence tied to exact deployable artifact. Exceptions require risk owner, expiry and compensating verification.

**Review triggers:** New persistence provider, identity mechanism, external rail, changes to isolation/retry policy, major SDK upgrade, repeated flaky tests, severe incident, changed SLO or regulatory obligations.

### Reusable ADR template

Record ID, status, date, decision owners, business context, invariants and risks, alternatives and trade-offs, chosen test boundaries, test data and infrastructure strategy, measurable acceptance gates, security controls, recovery, cost, evidence links, residual risk, exception process and review triggers.

## 12 — Official references

Selected sources R1–R8 and R30–R31 were surfaced during research for this guide; the remaining official documentation links are further reading and were not individually live-checked. Consult version-specific documentation before running commands. Microsoft references:

- R1 [Unit testing best practices](https://learn.microsoft.com/en-us/dotnet/core/testing/unit-testing-best-practices)
- R2 [ASP.NET Core integration tests (.NET 10)](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
- R3 [EF Core: choosing a testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/choosing-a-testing-strategy)
- R4 [Applying EF Core migrations](https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/applying)
- R5 [Testing with FakeTimeProvider](https://learn.microsoft.com/en-us/dotnet/core/extensions/timeprovider-testing)
- R6 [TimeProvider overview](https://learn.microsoft.com/en-us/dotnet/standard/datetime/timeprovider-overview)
- R7 [Code coverage](https://learn.microsoft.com/en-us/dotnet/core/testing/unit-testing-code-coverage)
- R8 [Testing Minimal APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis/test-min-api?view=aspnetcore-10.0)
- R9 [Testing against the production database system](https://learn.microsoft.com/en-us/ef/core/testing/testing-with-the-database)
- R10 [EF Core testing overview](https://learn.microsoft.com/en-us/ef/core/testing/)
- R11 [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
- R12 [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
- R13 [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
- R14 [Managing migrations](https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/managing)
- R15 [DbContext configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
- R16 [dotnet test](https://learn.microsoft.com/en-us/dotnet/core/tools/dotnet-test)
- R17 [Testing in .NET](https://learn.microsoft.com/en-us/dotnet/core/testing/)
- R18 [MSTest overview](https://learn.microsoft.com/en-us/dotnet/core/testing/unit-testing-mstest-intro)
- R19 [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
- R20 [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide)
- R21 [SQL Server Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
- R22 [SQL Server containers quickstart](https://learn.microsoft.com/en-us/sql/linux/quickstart-install-connect-docker)
- R23 [ASP.NET Core authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/?view=aspnetcore-10.0)
- R24 [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
- R25 [Distributed caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/distributed?view=aspnetcore-10.0)
- R26 [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters)
- R27 [dotnet-trace](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-trace)
- R28 [Azure Chaos Studio overview](https://learn.microsoft.com/en-us/azure/chaos-studio/chaos-studio-overview)
- R29 [Azure Pipelines .NET build and test](https://learn.microsoft.com/en-us/azure/devops/pipelines/ecosystems/dotnet-core)

Official project/vendor documentation:

- R30 [Testcontainers SQL Server module](https://dotnet.testcontainers.org/modules/mssql/)
- R31 [Testcontainers Redis module](https://dotnet.testcontainers.org/modules/redis/)
- R32 [xUnit shared context](https://xunit.net/docs/shared-context)
- R33 [NUnit documentation](https://docs.nunit.org/)
- R34 [FsCheck](https://fscheck.github.io/FsCheck/)
- R35 [Stryker.NET](https://stryker-mutator.io/docs/stryker-net/introduction/)
- R36 [Pact documentation](https://docs.pact.io/)
- R37 [BenchmarkDotNet](https://benchmarkdotnet.org/)
- R38 [Grafana k6 documentation](https://grafana.com/docs/k6/latest/)
- R39 [Redis documentation](https://redis.io/docs/latest/)
- R40 [GitHub Actions documentation](https://docs.github.com/en/actions)
- R41 [OWASP Web Security Testing Guide](https://owasp.org/www-project-web-security-testing-guide/)

**Handbook connections:** Guide 08 transaction ownership; Guide 09 CQRS; Guide 10 replay and events; Guide 11 validation; Guide 12 errors; Guide 13 caching; Guide 14 concurrency; Guide 15 durable jobs; Guide 16 security; Guide 17 observability. Next: Guide 19 — Performance & Resilience.
