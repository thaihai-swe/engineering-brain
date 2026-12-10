# Backend Engineering Handbook — Guide 11
# Application Validation Decision Guide

**Phase:** 02 · **ADR:** BE-011 · **Baseline:** C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160) · **Status:** proposed engineering guidance, educational laboratory, not runtime-certified.

**Purpose:** choose the cheapest reliable enforcement boundary for each rule, produce actionable errors, and preserve financial invariants under concurrency, retries and failures. This guide builds on Guides 02 (DDD), 03 (SOLID), 06 (API), 07 (data access), 08 (transactions), 09 (CQRS), and 10 (events). All amounts and identifiers are synthetic. The lab is SGD-only, with a fixed business-day convention and simplified account ownership; it is not a complete banking platform.

## 01. Core principles and mental models

Validation answers whether an instruction is well formed and acceptable under a policy. Authorization answers whether this actor may perform the instruction on this resource. Neither a successful validation result nor an authorization decision based on stale state proves that a mutation can safely commit.

| Rule category | Example | Authoritative boundary | Failure classification |
|---|---|---|---|
| Transport syntax | JSON is parseable | HTTP parser/model binder | 400 |
| Structural input | Required identifier, bounded text | DTO validator | 400 |
| Semantic input | Source differs from destination | Domain/application | 422 (chosen contract) |
| Authorization | Actor owns source account | Resource policy + mutation boundary | 403 or concealed 404 |
| Domain invariant | Positive amount, valid currency | Value object/aggregate | 422 |
| Cross-aggregate rule | Available balance and daily cap | Serialized database mutation | 409 |
| Referential integrity | Account belongs to tenant | Composite foreign key | conflict or internal fault depending on context |
| Uniqueness | One request identity per actor | Unique key | replay or 409 |
| Operational dependency | Sanctions service unavailable | Application orchestration | 503/pending review |

Syntactic validation checks representation (e.g., currency is three ASCII uppercase letters); semantic validation checks meaning (currency supported by product, account and rail). A string may be syntactically valid but invalid for a particular settlement route. Do not equate semantic validation with data access: many business rules are pure.

### Layered enforcement

```mermaid
flowchart TD
  A[Transport parsing and size limits] --> B[Authentication and coarse authorization]
  B --> C[DTO validation]
  C --> D[Resource authorization]
  D --> E[Application policy and domain invariants]
  E --> F[Authoritative transactional checks]
  F --> G[Constraints and commit]
  G --> H[Durable receipt and outbox delivery]
```

Actual framework ordering can differ: authentication/authorization middleware precedes endpoint invocation; binding and endpoint validation may fail before resource-level checks. Avoid revealing resource existence in errors before authorization. Each boundary has different knowledge and trust. Repeating a crucial rule at a trust boundary is deliberate defense in depth, not necessarily a DRY violation. Keep the policy definition and units consistent; test parity.

### Fail-fast vs notification

Fail-fast stops at the first unsafe condition (invalid identity, oversized payload, corrupt aggregate, failed authorization). Notification collects independent user-correctable errors (missing memo, invalid amount, invalid destination). Never accumulate protected-resource information for unauthorized users. Do not perform expensive lookups after structural failure. Use a bounded error count and deterministic ordering.

Guard clauses protect programmer contracts; expected user rejection should usually be a typed result. Throw for impossible state, corrupted data or programming defects; do not catch every exception and call it validation. Cancellation is not a failed business rule. Defensive programming includes checking nulls at boundaries, overflow, enum membership, collection lengths, and hostile input. Nullable reference types are compiler assistance, not runtime guarantees. `required` is not a complete validation mechanism.

## 02. Architecture and internal mechanisms

### ASP.NET Core and .NET 10 validation

In .NET 10, unified validation APIs are available via `Microsoft.Extensions.Validation`; register `AddValidation()` in Minimal API applications for supported annotated endpoint inputs. The source-generated validation system supports annotated types; follow the assembly registration guidance when endpoints are elsewhere. MVC model binding populates `ModelState`; `[ApiController]` automatically returns a 400 response for invalid model state unless configured otherwise. Neither mechanism automatically enforces domain invariants nor performs arbitrary asynchronous database validation. Manual Data Annotations via `Validator.TryValidateObject(..., validateAllProperties: true)` is synchronous and does not recursively traverse arbitrary graphs by itself. `IValidatableObject` supports cross-property validation; do not perform network I/O there. [R1–R4]

```csharp
using System.ComponentModel.DataAnnotations;
public sealed record TransferInput(
    [property: Required, StringLength(36, MinimumLength = 36)] string RequestId,
    [property: Range(1, int.MaxValue)] int SourceId,
    [property: Range(1, int.MaxValue)] int DestinationId,
    [property: Required, StringLength(24)] string Amount,
    [property: Required, RegularExpression("^[A-Z]{3}$")] string Currency);
```

This is only transport validation. A length-36 string need not be a GUID. Monetary input is a string to preserve the lexical contract; JSON numbers may otherwise be rounded during parsing or binding. A decimal `Range` attribute should use the decimal type overload rather than relying on binary floating-point bounds. Do not use `double` for financial accounting.

### FluentValidation and async validation

FluentValidation is a third-party library; use explicit `ValidateAsync` for rules containing `MustAsync`, `CustomAsync` or `WhenAsync`. The MVC automatic validation pipeline is synchronous and is unsuitable for asynchronous rules. Register validators scoped when they depend on scoped services. Rule-level cascade stops dependent validators; class-level cascade controls whether other rules continue. Use `When` for conditional rules and `WithErrorCode` for stable codes. [R20–R22]

```csharp
public sealed class BeneficiaryValidator : AbstractValidator<BeneficiaryRequest>
{
    public BeneficiaryValidator(IBeneficiaryDirectory directory)
    {
        RuleFor(x => x.Alias).Cascade(CascadeMode.Stop)
            .NotEmpty().MaximumLength(64)
            .MustAsync(async (alias, ct) => await directory.IsAvailableAsync(alias, ct))
            .WithErrorCode("beneficiary.alias_unavailable");
        RuleFor(x => x.BankCode).NotEmpty().When(x => x.IsExternal);
    }
}
public sealed record BeneficiaryRequest(string Alias, bool IsExternal, string? BankCode);
public interface IBeneficiaryDirectory { Task<bool> IsAvailableAsync(string alias, CancellationToken ct); }
```

Availability is advisory. A competing request may claim the alias immediately afterward. The database unique constraint decides the winner. Normalize aliases according to documented Unicode and collation policies before checking and storing; do not accidentally normalize opaque tokens or passwords.

### Domain value objects, aggregates and specifications

A Money value should be constructed only from validated currency, scale and range. Use a sealed class with private constructor or validated factory; a struct can be initialized with `default` and bypass constructor checks. Avoid public setters and unrestricted record `with` updates on invariant-bearing objects. An aggregate root enforces transitions (e.g., pending → approved → settled; cancellation allowed only before irreversible submission). A Specification is a named predicate, not a transaction or an authorization substitute. Pure predicates can compose with `And`/`Or`; database specifications need expression trees that translate on the target provider. Test C# and SQL interpretations for nulls, case sensitivity and date boundaries.

```csharp
public static class SettlementPolicy
{
    public static bool CanSubmit(bool approved, bool screeningPassed, DateTimeOffset now,
        DateTimeOffset cutoff) => approved && screeningPassed && now < cutoff;
}
```

Inject a `TimeProvider` at the orchestration boundary and pass the captured instant explicitly. A cutoff rule must specify timezone, holidays, DST, inclusive/exclusive boundaries and policy version. Historical replay must use recorded facts, not current time. If screening is external, persist its decision/version/expiry; on outage move to pending or reject according to approved policy, never silently pass.

### Validation pipeline and transaction ownership

```mermaid
sequenceDiagram
  participant H as HTTP endpoint
  participant P as Application pipeline
  participant D as Domain
  participant S as SQL Server
  H->>P: Authenticated actor + command
  P->>P: Structural checks and authorization
  P->>D: Pure validation
  D-->>P: Validated instruction or errors
  P->>S: Atomic mutation with stable request key
  S->>S: Recheck ownership, funds, cap and uniqueness
  S-->>P: Committed receipt or rejection
  P-->>H: Typed result
```

MediatR is optional and in-process. Use a validation behavior for application commands from HTTP, jobs and messages alike; do not assume every caller traverses MVC validation. Register authorization ahead of sensitive checks and validation ahead of transaction creation. An application pipeline should not open a transaction around a transaction-owning stored procedure. Pipeline order must be tested, including exception and cancellation paths. Pin package versions and review MediatR license terms for the selected release.

### TOCTOU, concurrency and constraints

```mermaid
sequenceDiagram
  participant A as Request A
  participant B as Request B
  participant DB as Database
  A->>DB: Read balance 1000
  B->>DB: Read balance 1000
  A->>DB: Debit 800
  B->>DB: Debit 800 based on old read
  Note over DB: Unsafe without atomic enforcement
```

If both commands independently subtract 800 from 1000, the result is -600; if they overwrite using stale computed balances, the result can be 200 while two payments are recorded (lost update). A rowversion detects stale tracked updates, but does not alone prevent write skew across independent rows. For an aggregate-wide daily cap, lock a stable guard row or use serializable range protection with supporting indexes; merely checking `SUM` in a separate query is unsafe. SQL Server `CHECK` constraints enforce row-local predicates, not arbitrary multi-row aggregate rules. `CHECK` can accept UNKNOWN, so pair it with NOT NULL where required. Unique indexes prevent races in uniqueness checks. Cross-tenant FKs should include the tenant key.

### Result and error contract

Use stable machine codes (`amount.scale`, `funds.insufficient`), localized human text, field paths, trace IDs and a documented retry category. Avoid database messages, SQL, account existence, PII or stack traces in responses. RFC 9457 Problem Details provides a common envelope; the `errors` extension can represent field violations, and `codes` can carry machine-readable codes. Use 400 for malformed or structurally invalid requests, 422 for well-formed domain rejection, 409 for current-state conflicts, 412 for failed HTTP `If-Match`, 428 for a required missing precondition, 429 for quota/rate throttling, and 503 for dependency unavailability. These are proposed API conventions, not the only valid mappings. [R5,R6]

```json
{"type":"https://example.invalid/problems/validation","title":"Invalid transfer","status":422,"errors":{"amount":["Use at most two decimal places."]},"codes":["amount.scale"],"traceId":"example-correlation"}
```

Never conflate insufficient funds with an authorization failure or dependency failure. Avoid returning detailed errors for resources a user cannot access.

## 03. Capability comparison matrices

| Technique | Best for | Async | Aggregates errors | Race safe alone? |
|---|---|---|---|---|
| Data Annotations | Simple transport constraints | No (baseline) | Yes | No |
| IValidatableObject | DTO cross-field checks | No | Yes | No |
| FluentValidation | Expressive application rules | Explicit ValidateAsync | Yes | No |
| Guard clause | Programmer contract | Not typical | No | No |
| Value object | Intrinsic invariant | Pure | Usually fail-fast | No for shared state |
| Aggregate behavior | Lifecycle transitions | Prefer pure | Design-specific | Needs concurrency control |
| Specification | Reusable predicate | Query evaluation may be async | Optional | No |
| Unique/FK/CHECK | Data integrity | Via DB I/O | Usually one failure | Yes for declared invariant |
| Atomic conditional DML | Funds / stock | Via DB I/O | Usually fail-fast | Yes for tested predicate |
| Serialized guard row | Multi-row cap | Via DB I/O | Usually fail-fast | Yes if all writers participate |

| Decision | Fail-fast | Notification |
|---|---|---|
| Malformed request / excessive size | Prefer | Avoid costly traversal |
| Independent field mistakes | Acceptable | Prefer |
| Unauthorized actor | Prefer | Never expose restricted checks |
| Batch import | Per-row or transaction policy | Bounded diagnostics |
| Corrupt persisted state | Stop and alert | Do not continue mutating |

| Validation location | Strength | Limitation |
|---|---|---|
| Browser | Usability | Untrusted |
| Gateway | Size, quotas, coarse schema | Cannot decide domain rules |
| API | Contract, binding | Other entry points bypass it |
| Application | Orchestration and dependencies | Prechecks may be stale |
| Domain | Invariants independent of transport | Needs persistence concurrency |
| Database | Authoritative atomic enforcement | Poor UX if used as sole validator |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A[New rule] --> B{Representation only?}
  B -->|Yes| C[DTO or parser]
  B -->|No| D{Actor permission?}
  D -->|Yes| E[Authorization policy]
  D -->|No| F{Depends on mutable shared state?}
  F -->|No| G[Pure domain rule or specification]
  F -->|Yes| H{Single row invariant?}
  H -->|Yes| I[Constraint or conditional DML]
  H -->|No| J[Serialized guard or serializable transaction]
  J --> K[Concurrency and failure tests]
  I --> K
```

Decision workflow: name the invariant and owner, identify all writers (API, jobs, stored procedures, bulk imports), define units and policy version, classify failure, choose authoritative enforcement, add optional UX prechecks, then design concurrent counterexamples. If you cannot state the serialization boundary, do not claim cross-aggregate correctness. Prefer framework validation for simple DTOs; use FluentValidation for rich composable input rules and explicit async orchestration. Choose domain methods for behavior and persistence constraints for integrity. Do not introduce a validator interface per single-line predicate unless a real extension boundary exists.

## 05. Practical implementation examples and laboratories

### Lab A — Environment and schema

Use a disposable SQL Server 2022 development instance. Never execute reset or failure-injection scripts in production. Install .NET 10 SDK, create a web project and test project. Pin approved exact versions in a lock file after restoring; commands below select the 10.0 package line for Microsoft packages, and intentionally leave third-party version selection to the local package review. Use a trusted TLS certificate and user-secrets or environment variables for credentials. SQL scripts assume a fresh database.

```bash
dotnet new web -n ValidationLab -f net10.0
cd ValidationLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.Extensions.Validation --version '10.0.*'
dotnet add package FluentValidation
dotnet add package MediatR
```

```sql
CREATE DATABASE ValidationDecisionLab;
GO
ALTER DATABASE ValidationDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ValidationDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL, OwnerId nvarchar(128) COLLATE Latin1_General_100_BIN2 NOT NULL,
 Currency char(3) NOT NULL CHECK(Currency='SGD'),
 Balance decimal(19,2) NOT NULL CHECK(Balance>=0),
 IsActive bit NOT NULL, Version rowversion NOT NULL,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.DailyUsage(
 TenantId int NOT NULL, AccountId int NOT NULL, BusinessDay date NOT NULL,
 Used decimal(19,2) NOT NULL CHECK(Used>=0 AND Used<=2000),
 CONSTRAINT PK_Usage PRIMARY KEY(TenantId,AccountId,BusinessDay),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, ActorId nvarchar(128) COLLATE Latin1_General_100_BIN2 NOT NULL, RequestId uniqueidentifier NOT NULL,
 TransferId uniqueidentifier NOT NULL UNIQUE, SourceId int NOT NULL, DestinationId int NOT NULL,
 Amount decimal(19,2) NOT NULL CHECK(Amount>0 AND Amount<=1500), Currency char(3) NOT NULL CHECK(Currency='SGD'),
 BusinessDay date NOT NULL, CHECK(SourceId<>DestinationId),
 PRIMARY KEY(TenantId,ActorId,RequestId),
 UNIQUE(TenantId,TransferId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, TransferId uniqueidentifier NOT NULL, LineNo tinyint NOT NULL,
 AccountId int NOT NULL, SignedAmount decimal(19,2) NOT NULL CHECK(SignedAmount<>0),
 PRIMARY KEY(TenantId,TransferId,LineNo),
 FOREIGN KEY(TenantId,TransferId) REFERENCES dbo.Receipt(TenantId,TransferId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY, TenantId int NOT NULL,
 TransferId uniqueidentifier NOT NULL, EventType varchar(64) NOT NULL,
 CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 FOREIGN KEY(TenantId,TransferId) REFERENCES dbo.Receipt(TenantId,TransferId),
 UNIQUE(TenantId,TransferId));
INSERT dbo.Account(TenantId,AccountId,OwnerId,Currency,Balance,IsActive) VALUES
 (1,1,N'alice','SGD',1000,1),(1,2,N'bob','SGD',500,1),
 (2,1,N'carol','SGD',1000,1),(2,2,N'dave','SGD',500,1);
```

### Lab B — Pure monetary validation and error aggregation

Use invariant culture and explicit lexical rules. This contract accepts up to two fractional digits, no whitespace, exponent, sign or grouping. SGD only; JPY and KWD would require different minor-unit policies. The policy cap is 1,500 SGD per transfer. Do not use rounding to silently fix a submitted amount. Decimal storage may round excess scale during conversion, so the authoritative procedure below accepts integer minor units rather than a decimal parameter with silently reduced scale.

```csharp
using System.Globalization;
using System.Text.RegularExpressions;
public sealed record RuleError(string Field, string Code, string Message);
public sealed record CheckedTransfer(Guid RequestId, int SourceId, int DestinationId, long MinorUnits, string Currency);
public sealed record CheckResult(CheckedTransfer? Value, IReadOnlyList<RuleError> Errors)
{
    public bool IsValid => Value is not null && Errors.Count == 0;
}
public static partial class TransferRules
{
    [GeneratedRegex(@"\A[0-9]{1,10}(\.[0-9]{1,2})?\z", RegexOptions.CultureInvariant)]
    private static partial Regex AmountPattern();
    public static CheckResult Check(TransferInput input)
    {
        List<RuleError> errors = [];
        if (!Guid.TryParseExact(input.RequestId,"D",out var id) || id == Guid.Empty)
            errors.Add(new("requestId","request.id","Supply a nonempty GUID."));
        if (input.SourceId <= 0) errors.Add(new("sourceId","account.id","Invalid source."));
        if (input.DestinationId <= 0 || input.SourceId == input.DestinationId)
            errors.Add(new("destinationId","account.destination","Use a different positive account ID."));
        if (input.Currency != "SGD") errors.Add(new("currency","currency.unsupported","Use SGD."));
        decimal amount = 0;
        if (input.Amount is null || !AmountPattern().IsMatch(input.Amount) ||
            !decimal.TryParse(input.Amount,NumberStyles.AllowDecimalPoint,CultureInfo.InvariantCulture,out amount))
            errors.Add(new("amount","amount.format","Use a decimal amount with up to two fractional digits."));
        else if (amount <= 0 || amount > 1500m)
            errors.Add(new("amount","amount.range","Amount must be positive and at most 1500."));
        return errors.Count > 0 ? new(null, errors.ToArray()) :
            new(new(id,input.SourceId,input.DestinationId,checked((long)(amount*100m)),"SGD"), []);
    }
}
```

`CheckedTransfer` is a transport between validated operations, not a secure capability. Its public constructor can be called directly, so the database rechecks bounds and identity. For a stricter domain design use private construction and a factory. A result hierarchy with sealed success/failure variants prevents contradictory states better than a nullable value plus list; the simple record is used here for teaching.

### Lab C — Authoritative transaction and idempotency

The procedure is the sole posting writer. It checks actor ownership under locks, serializes requests by a tenant/actor/request guard and account rows in ascending order, then enforces daily usage and balance. All writers must obey this protocol. Server time defines Singapore's fixed UTC+08 business date in this lab; production uses an approved holiday/cutoff calendar and policy version. An identical replay across midnight returns the original receipt. The API does not accept tenant or actor fields from clients. A successful receipt is persisted only on commit; rejected commands may be reevaluated on a later retry by explicit contract. For permanently terminal declines persist a separate durable outcome.

```sql
CREATE OR ALTER PROCEDURE dbo.PostValidatedTransfer
 @TenantId int, @ActorId nvarchar(128), @RequestId uniqueidentifier,
 @SourceId int, @DestinationId int, @MinorUnits bigint, @Currency varchar(8),
 @InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Procedure owns transaction',1;
 IF @TenantId IS NULL OR @TenantId<=0 OR @ActorId IS NULL OR LEN(@ActorId)=0
    OR @RequestId IS NULL OR @RequestId='00000000-0000-0000-0000-000000000000'
    OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId<=0 OR @DestinationId<=0
    OR @SourceId=@DestinationId OR @MinorUnits IS NULL OR @MinorUnits NOT BETWEEN 1 AND 150000
    OR @Currency IS NULL OR DATALENGTH(@Currency)<>3 OR @Currency COLLATE Latin1_General_100_BIN2<>'SGD'
    THROW 51001,'Invalid instruction',1;
 DECLARE @Amount decimal(19,2)=CONVERT(decimal(19,2),@MinorUnits/100.0),
         @Day date, @Id uniqueidentifier, @OldSource int, @OldDest int, @OldAmount decimal(19,2),
         @LockResult int, @LockName nvarchar(255), @Low int, @High int, @Found int;
 SET @LockName=CONCAT('request:',@TenantId,':',@ActorId,':',CONVERT(char(36),@RequestId));
 SET @Low=CASE WHEN @SourceId<@DestinationId THEN @SourceId ELSE @DestinationId END;
 SET @High=CASE WHEN @SourceId>@DestinationId THEN @SourceId ELSE @DestinationId END;
 BEGIN TRY
  BEGIN TRAN;
  EXEC @LockResult=sys.sp_getapplock @Resource=@LockName,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
  IF @LockResult<0 THROW 51006,'Request lock unavailable',1;
  SELECT @Found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@Low;
  IF @Found IS NULL THROW 51002,'Account unavailable',1;
  SET @Found=NULL;
  SELECT @Found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@High;
  IF @Found IS NULL THROW 51002,'Account unavailable',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@ActorId COLLATE Latin1_General_100_BIN2)
    THROW 51002,'Account unavailable',1;
  SELECT @Id=TransferId,@OldSource=SourceId,@OldDest=DestinationId,@OldAmount=Amount,@Day=BusinessDay
  FROM dbo.Receipt WHERE TenantId=@TenantId AND ActorId=@ActorId AND RequestId=@RequestId;
  IF @Id IS NOT NULL
  BEGIN
   IF @OldSource<>@SourceId OR @OldDest<>@DestinationId OR @OldAmount<>@Amount THROW 51003,'Request conflict',1;
   COMMIT;
   SELECT @Id AS TransferId,@Day AS BusinessDay,CAST(1 AS bit) AS Replayed;
   RETURN;
  END;
  IF EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId IN(@SourceId,@DestinationId) AND IsActive=0)
    THROW 51004,'Account not active',1;
  SET @Day=CONVERT(date,DATEADD(hour,8,SYSUTCDATETIME()));
  IF NOT EXISTS(SELECT 1 FROM dbo.DailyUsage WHERE TenantId=@TenantId AND AccountId=@SourceId AND BusinessDay=@Day)
   INSERT dbo.DailyUsage VALUES(@TenantId,@SourceId,@Day,0);
  UPDATE dbo.DailyUsage SET Used=Used+@Amount WHERE TenantId=@TenantId AND AccountId=@SourceId AND BusinessDay=@Day AND Used<=2000-@Amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Daily cap exceeded',1;
  UPDATE dbo.Account SET Balance=Balance-@Amount WHERE TenantId=@TenantId AND AccountId=@SourceId AND Balance>=@Amount;
  IF @@ROWCOUNT<>1 THROW 51007,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51999,'Lab failure',1;
  UPDATE dbo.Account SET Balance=Balance+@Amount WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  IF @@ROWCOUNT<>1 THROW 51002,'Account unavailable',1;
  SET @Id=NEWID();
  INSERT dbo.Receipt VALUES(@TenantId,@ActorId,@RequestId,@Id,@SourceId,@DestinationId,@Amount,'SGD',@Day);
  INSERT dbo.Posting VALUES(@TenantId,@Id,1,@SourceId,-@Amount),(@TenantId,@Id,2,@DestinationId,@Amount);
  INSERT dbo.Outbox(EventId,TenantId,TransferId,EventType) VALUES(NEWID(),@TenantId,@Id,'TransferPostedV1');
  COMMIT;
  SELECT @Id AS TransferId,@Day AS BusinessDay,CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
```

The simplified authorization model checks only source ownership; production also checks destination eligibility, delegated authority, product/rail restrictions, sanctions decisions and entitlement revocation. The database trusts the authenticated application to supply actor identity. Restrict direct table access and grant EXECUTE only to the posting role; do not expose `@InjectFailure` to untrusted callers (production deployment removes it). SQL string equality can ignore trailing spaces even in binary collations; canonicalize identity at the trusted identity boundary, or use a stable binary subject key in production. The lab assumes canonical short actor identifiers. All procedures and migrations must respect the same rules.

### Lab D — EF Core 10 adapter and ASP.NET Core endpoint

Place the following in separate files in the web project, alongside `TransferInput` and `TransferRules` from Labs B and section 02. The adapter uses EF Core for connection ownership and direct SqlClient for the procedure result. Do not enable automatic command retries without defining replay semantics. This lab propagates ambiguous failures; clients must retry the same identity. The read-only EF mapping is intentionally limited to account queries.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class AccountRow
{
    public int TenantId { get; set; }
    public int AccountId { get; set; }
    public string OwnerId { get; set; } = "";
    public string Currency { get; set; } = "";
    public decimal Balance { get; set; }
    public bool IsActive { get; set; }
    public byte[] Version { get; set; } = [];
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options)
{
    public DbSet<AccountRow> Accounts => Set<AccountRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var a = b.Entity<AccountRow>();
        a.ToTable("Account", "dbo");
        a.HasKey(x => new { x.TenantId, x.AccountId });
        a.Property(x => x.Balance).HasPrecision(19,2);
        a.Property(x => x.Version).IsRowVersion();
        a.Property(x => x.Currency).HasColumnType("char(3)");
        a.Property(x => x.OwnerId).HasMaxLength(128);
    }
}
```

```csharp
using System.Data;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
public sealed record Actor(int TenantId, string Subject);
public sealed record TransferReceipt(Guid TransferId, DateOnly BusinessDay, bool Replayed);
public interface ITransferStore
{
    Task<TransferReceipt> PostAsync(Actor actor, CheckedTransfer command, CancellationToken ct);
}
public sealed class SqlTransferStore(BankDb db) : ITransferStore
{
    public async Task<TransferReceipt> PostAsync(Actor actor, CheckedTransfer command, CancellationToken ct)
    {
        await db.Database.OpenConnectionAsync(ct);
        try
        {
            var connection = (SqlConnection)db.Database.GetDbConnection();
            await using var sql = connection.CreateCommand();
            sql.CommandText = "dbo.PostValidatedTransfer";
            sql.CommandType = CommandType.StoredProcedure;
            sql.Parameters.Add("@TenantId",SqlDbType.Int).Value = actor.TenantId;
            sql.Parameters.Add("@ActorId",SqlDbType.NVarChar,128).Value = actor.Subject;
            sql.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value = command.RequestId;
            sql.Parameters.Add("@SourceId",SqlDbType.Int).Value = command.SourceId;
            sql.Parameters.Add("@DestinationId",SqlDbType.Int).Value = command.DestinationId;
            sql.Parameters.Add("@MinorUnits",SqlDbType.BigInt).Value = command.MinorUnits;
            sql.Parameters.Add("@Currency",SqlDbType.VarChar,8).Value = command.Currency;
            await using var reader = await sql.ExecuteReaderAsync(ct);
            if (!await reader.ReadAsync(ct)) throw new InvalidOperationException("Receipt missing.");
            return new(reader.GetGuid(0),DateOnly.FromDateTime(reader.GetDateTime(1)),reader.GetBoolean(2));
        }
        finally { await db.Database.CloseConnectionAsync(); }
    }
}
```

`Program.cs`: configure `ConnectionStrings:Bank`, `Auth:Authority`, `Auth:Audience` using trusted configuration. Use an identity provider that issues tenant_id, sub and permission claims with the specified semantics; test issuer, audience, expiry and signature. For multiple issuers, key the actor by issuer plus subject, not subject alone. This sample accepts only canonical ASCII subjects and a numeric tenant claim from a trusted issuer. Never use arbitrary headers to select a tenant. A production policy should also validate the appropriate client and delegated permission semantics.

```csharp
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;
using System.Security.Claims;
using System.Text.RegularExpressions;
using System.Text.Json.Serialization;
var builder = WebApplication.CreateBuilder(args);
builder.Services.AddValidation();
builder.Services.AddProblemDetails();
builder.Services.ConfigureHttpJsonOptions(o =>
    o.SerializerOptions.UnmappedMemberHandling = JsonUnmappedMemberHandling.Disallow);
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority = builder.Configuration["Auth:Authority"] ?? throw new InvalidOperationException("Authority missing");
    o.Audience = builder.Configuration["Auth:Audience"] ?? throw new InvalidOperationException("Audience missing");
    o.MapInboundClaims = false;
});
builder.Services.AddAuthorization(o => o.AddPolicy("transfer", p => p.RequireAuthenticatedUser()
    .RequireClaim("permission","payments.write")));
builder.Services.AddDbContext<BankDb>(o => o.UseSqlServer(builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Bank connection missing")));
builder.Services.AddScoped<ITransferStore,SqlTransferStore>();
var app = builder.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.UseAuthentication();
app.UseAuthorization();
app.MapPost("/v1/transfers", async (TransferInput input, ClaimsPrincipal user,
    ITransferStore store, CancellationToken ct) =>
{
    var subject = user.FindFirstValue("sub");
    if (subject is null || !Regex.IsMatch(subject,@"\A[A-Za-z0-9_-]{1,128}\z") ||
        !int.TryParse(user.FindFirstValue("tenant_id"),out var tenant) || tenant <= 0)
        return Results.Forbid();
    var result = TransferRules.Check(input);
    if (!result.IsValid)
        return Results.ValidationProblem(result.Errors.GroupBy(e => e.Field)
            .ToDictionary(g => g.Key,g => g.Select(e => e.Message).ToArray()),statusCode:422,
            extensions:new Dictionary<string,object?> { ["codes"] = result.Errors.Select(e => e.Code).ToArray() });
    try
    {
        var receipt = await store.PostAsync(new(tenant,subject),result.Value!,ct);
        return Results.Ok(receipt); // uniform 200 for new and replay, by contract
    }
    catch (SqlException ex) when (ex.Number is 51001 or 51002 or 51003 or 51004 or 51005 or 51006 or 51007)
    {
        var (status, code) = ex.Number switch
        {
            51001 => (422,"transfer.invalid"), 51002 => (404,"account.unavailable"),
            51003 => (409,"request.conflict"), 51004 => (409,"account.inactive"),
            51005 => (409,"limit.daily"), 51007 => (409,"funds.insufficient"),
            _ => (503,"transfer.busy")
        };
        return Results.Problem(statusCode:status,title:code,
            extensions:new Dictionary<string,object?> { ["code"] = code });
    }
}).RequireAuthorization("transfer");
app.Run();
public partial class Program { }
```

The example deliberately does not expose a receipt GET endpoint, avoiding incomplete receipt-authorization semantics. A real API should provide an authorized lookup by original request identity and an explicit unknown-outcome error contract. Middleware should cap request size and JSON depth, enforce timeouts and quotas, normalize all Problem Details variants, and attach correlation IDs. HTTP 500 or disconnect after submission does not prove rollback. Production retries reuse the same key and canonical payload; do not retry deterministic rejection automatically. Treat errors 2601/2627 as conflicts only after identifying the exact violated invariant; do not map every unique-key exception to a user-facing duplicate error.

Controller alternative (separate application or separate route, not required by the Minimal API lab):

```csharp
[ApiController]
[Route("v1/quotes")]
public sealed class QuotesController : ControllerBase
{
    [HttpPost]
    public IActionResult Post(TransferInput input)
    {
        var checkedInput = TransferRules.Check(input);
        if (!checkedInput.IsValid)
        {
            foreach (var error in checkedInput.Errors) ModelState.AddModelError(error.Field,error.Message);
            return ValidationProblem(ModelState);
        }
        return Ok(new { amountMinor = checkedInput.Value!.MinorUnits });
    }
}
```

Register `AddControllers()` and `MapControllers()` and protect the route with authorization in a deployed application. Here MVC automatic structural and manual semantic validation both use 400; align with the chosen 422 convention through explicit result construction when consistency across endpoints is required. Do not globally disable automatic model-state checks unless a tested replacement is installed.

### Lab E — FluentValidation and MediatR behavior

The following is an independent application-pipeline exercise. Add `using FluentValidation; using MediatR;` and register the behavior in the composition root. Current MediatR releases have changed package/licensing conventions: consult the selected release before deployment. Validation exceptions are mapped at the transport adapter, not used for unexpected infrastructure errors. A Result-returning pipeline can instead use a typed response factory; avoid generic casts that fail at runtime.

```csharp
public sealed record QuoteCommand(int Source, int Destination, long MinorUnits, string Rail, string? Bic) : IRequest<long>;
public sealed class QuoteValidator : AbstractValidator<QuoteCommand>
{
    public QuoteValidator()
    {
        RuleFor(x => x.Source).GreaterThan(0);
        RuleFor(x => x.Destination).GreaterThan(0).NotEqual(x => x.Source);
        RuleFor(x => x.MinorUnits).InclusiveBetween(1L,150000L);
        RuleFor(x => x.Rail).Must(x => x is "LOCAL" or "SWIFT");
        RuleFor(x => x.Bic).NotEmpty().Length(8,11).When(x => x.Rail == "SWIFT");
    }
}
public sealed class ValidationBehavior<TRequest,TResponse>(IEnumerable<IValidator<TRequest>> validators)
    : IPipelineBehavior<TRequest,TResponse> where TRequest : notnull
{
    public async Task<TResponse> Handle(TRequest request, RequestHandlerDelegate<TResponse> next, CancellationToken ct)
    {
        var failures = new List<FluentValidation.Results.ValidationFailure>();
        foreach (var validator in validators)
        {
            var result = await validator.ValidateAsync(new ValidationContext<TRequest>(request),ct);
            failures.AddRange(result.Errors);
        }
        if (failures.Count != 0) throw new ValidationException(failures);
        return await next();
    }
}
public sealed class QuoteHandler : IRequestHandler<QuoteCommand,long>
{
    public Task<long> Handle(QuoteCommand command, CancellationToken ct) => Task.FromResult(command.MinorUnits);
}
```

```csharp
builder.Services.AddScoped<IValidator<QuoteCommand>,QuoteValidator>();
builder.Services.AddMediatR(c =>
{
    c.RegisterServicesFromAssemblyContaining<QuoteHandler>();
    c.AddOpenBehavior(typeof(ValidationBehavior<,>));
});
```

Sequential validation avoids unsafe parallel use of a shared scoped DbContext. Parallelize only independent validators using independent thread-safe resources and a bounded concurrency budget. Add an authorization behavior before sensitive validation and a command-specific transaction behavior only for caller-owned transactions. Test handler not invoked after validation failure. The BIC example checks length only; real BIC verification requires country and syntax checks and directory eligibility. Do not imply that this is a complete SWIFT validator.

### Lab F — Multi-session uniqueness and available funds

Run each scenario against a fresh fixture or distinct tenant/account setup. Use two SSMS windows, issue commands concurrently, and capture results plus blocking/deadlock evidence. Do not use `NOLOCK` to verify financial state.

```sql
-- Session A (tenant 1 / alice)
EXEC dbo.PostValidatedTransfer 1,N'alice','11111111-1111-1111-1111-111111111111',1,2,80000,'SGD';
-- Session B (run concurrently, different key)
EXEC dbo.PostValidatedTransfer 1,N'alice','22222222-2222-2222-2222-222222222222',1,2,80000,'SGD';
```

Expected: one receipt, two postings, one outbox event, balances 200 and 1300, daily usage 800. The other request fails with 51007; its usage increment rolls back. Repeat with the same key in both sessions: both return the same TransferId and exactly one financial effect. Replay the winning key with a different amount (within bounds) and expect 51003. Run the same key under tenant 2 with its authorized actor; it is an independent request. Run under tenant 1 with actor `carol`; expect concealed 404 at the HTTP layer. In every case verify per-account movement, not only totals.

For a deterministic blocking experiment, session A can hold a lock on the source account (begin transaction; SELECT WITH UPDLOCK,HOLDLOCK), then session B executes the procedure and waits until A commits or rolls back. Avoid leaving transactions open. A timeout from an outer client still requires outcome verification.

### Lab G — Cross-aggregate daily cap and uniqueness

To isolate the cap from funds, in a fresh database seed a test source with balance 5000 before running any postings, record this as the opening fixture, then submit two independent 1200 SGD transfers concurrently from that source. Only one can succeed because the daily cap is 2000. Expected remaining balance 3800 and usage 1200. Changing the fixture opening balance requires adjusting reconciliation baselines. The stable source row lock serializes both creation and updates of DailyUsage. Every writer must acquire it; a separate service writing DailyUsage directly defeats this design.

```sql
-- Unique constraint demonstration in isolated scratch table
CREATE TABLE dbo.LabAlias(TenantId int NOT NULL, Alias nvarchar(64) NOT NULL,
 CONSTRAINT UQ_LabAlias UNIQUE(TenantId,Alias));
-- In both sessions run the SELECT, then race the INSERT.
SELECT 1 FROM dbo.LabAlias WHERE TenantId=1 AND Alias=N'primary';
INSERT dbo.LabAlias VALUES(1,N'primary');
```

Both prechecks can report absence; only one insert commits. With a blocking uncommitted insert, the second writer may wait before receiving a uniqueness violation. Define normalization and collation as part of alias semantics. Drop scratch table after both sessions finish. An EF `AnyAsync` precheck is advisory; on `DbUpdateException`, classify provider exception and constraint context, and dispose or repair tracked state before retrying. [R7–R10]

### Lab H — Failure injection, retry and reconciliation

```sql
-- Fresh fixture; call with lab-only failure switch
EXEC dbo.PostValidatedTransfer 1,N'alice','33333333-3333-3333-3333-333333333333',1,2,12500,'SGD',1;
-- Expect 51999. Then retry with same identity and injection disabled.
EXEC dbo.PostValidatedTransfer 1,N'alice','33333333-3333-3333-3333-333333333333',1,2,12500,'SGD',0;
-- Simulate lost acknowledgement by discarding successful result and replaying.
EXEC dbo.PostValidatedTransfer 1,N'alice','33333333-3333-3333-3333-333333333333',1,2,12500,'SGD',0;
```

Before retry, query all tables: no receipt, posting, outbox or usage change from injected failure. After successful retry/replay, exactly one receipt, two postings, one outbox, usage 125, balances 875/625. Discarding the result simulates lost acknowledgement at application level; it is not a real network fault. For a transport fault test use an isolated proxy that disconnects after the commit boundary and verify via independent connection. Do not use new request IDs on retries.

```sql
-- Returns problematic receipts (should be empty)
SELECT r.TenantId,r.TransferId
FROM dbo.Receipt r LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.TransferId=r.TransferId
GROUP BY r.TenantId,r.TransferId,r.SourceId,r.DestinationId,r.Amount
HAVING COUNT(p.LineNo)<>2 OR COALESCE(SUM(p.SignedAmount),0)<>0
 OR SUM(CASE WHEN p.AccountId=r.SourceId AND p.SignedAmount=-r.Amount THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=r.DestinationId AND p.SignedAmount=r.Amount THEN 1 ELSE 0 END)<>1;
SELECT r.TransferId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
 ON o.TenantId=r.TenantId AND o.TransferId=r.TransferId WHERE o.EventId IS NULL;
-- Fixed original opening balances; adjust for Lab G fixture.
SELECT a.TenantId,a.AccountId,a.Balance,
 (CASE a.AccountId WHEN 1 THEN 1000 ELSE 500 END)+COALESCE(SUM(p.SignedAmount),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.Balance
HAVING a.Balance<>(CASE a.AccountId WHEN 1 THEN 1000 ELSE 500 END)+COALESCE(SUM(p.SignedAmount),0);
WITH Expected AS (SELECT TenantId,SourceId AS AccountId,BusinessDay,SUM(Amount) AS Used FROM dbo.Receipt GROUP BY TenantId,SourceId,BusinessDay)
SELECT e.*,u.Used AS Actual FROM Expected e FULL JOIN dbo.DailyUsage u ON e.TenantId=u.TenantId AND e.AccountId=u.AccountId AND e.BusinessDay=u.BusinessDay
WHERE e.TenantId IS NULL OR u.TenantId IS NULL OR e.Used<>u.Used;
```

Run reconciliation on a quiescent fixture or a consistent snapshot transaction (enable and test snapshot isolation first); independent queries during active writes may observe different commits. Real reconciliation also compares external settlement, fees, FX, holds and opening balances from durable sources.

### Lab I — EF concurrency and tenant filters

A separate edit use case can use `rowversion` to detect stale writes, but do not use EF direct balance writes in the posting application. On a disposable scratch entity configured with `.IsRowVersion()`, load same row in two independent contexts, change a nonfinancial field, save A then B; B raises `DbUpdateConcurrencyException`. Return 412 when a client supplied an If-Match precondition, otherwise choose an appropriate conflict contract. Do not retry with the new version silently if user intent would change.

EF Core 10 supports named global query filters, useful for separate tenant and soft-delete filters. A scoped context may capture an authenticated tenant property in the filter; ensure the tenant is context-instance state, not a value frozen in model creation. Example fragment for an alternate tenant-aware context:

```csharp
// TenantId is a read-only property of this DbContext instance.
modelBuilder.Entity<AccountRow>()
    .HasQueryFilter("TenantFilter", a => a.TenantId == TenantId)
    .HasQueryFilter("ActiveFilter", a => a.IsActive);
```

Never let a client choose which filters to disable. Raw SQL, Dapper, direct writes and `IgnoreQueryFilters` paths need separate review. Filters are not a substitute for authorization or tenant-key constraints; consider SQL Server RLS for defense in depth. Do not pool tenant-aware contexts until reset behavior is proven. The core lab uses explicit tenant predicates and the posting procedure, not this optional filter fragment.

### Lab J — Automated tests and benchmark harness

Create a test project targeting net10.0, reference the application project, use xUnit. Test the pure validator without a database and run database tests against isolated SQL Server, not the EF InMemory provider (which does not enforce relational constraints).

```csharp
using Xunit;
public sealed class TransferRulesTests
{
    [Theory]
    [InlineData("0",false)] [InlineData("0.01",true)]
    [InlineData("1500.00",true)] [InlineData("1500.01",false)]
    [InlineData("1.001",false)] [InlineData("1e2",false)]
    [InlineData("1,000",false)] [InlineData(" 1",false)]
    [InlineData("NaN",false)] [InlineData("-1",false)]
    public void MonetaryContract(string amount,bool expected)
    {
        var result = TransferRules.Check(new(Guid.NewGuid().ToString("D"),1,2,amount,"SGD"));
        Assert.Equal(expected,result.IsValid);
    }
    [Fact]
    public void MultipleIndependentFailuresAreCollected()
    {
        var result = TransferRules.Check(new("bad",0,0,"-1","USD"));
        Assert.False(result.IsValid);
        Assert.Null(result.Value);
        Assert.Equal(5,result.Errors.Count);
    }
    [Fact]
    public void GeneratedMinorUnitsRoundTrip()
    {
        // Deterministic property-style exhaustive test over the accepted range.
        for (long cents=1;cents<=150000;cents++)
        {
            var amount=(cents/100m).ToString("F2",System.Globalization.CultureInfo.InvariantCulture);
            var r=TransferRules.Check(new("11111111-1111-1111-1111-111111111111",1,2,amount,"SGD"));
            Assert.True(r.IsValid);
            Assert.Equal(cents,r.Value!.MinorUnits);
        }
    }
}
```

Extend with FsCheck or another reviewed property-testing library: generate valid/invalid decimal strings, all boundary values, equivalent lexical representations (`1`, `1.0`, `1.00`), invalid Unicode, oversized inputs, random command sequences, and assert conservation, nonnegative balance and daily cap. For reproducibility save random seed and shrunk counterexample. Property-based tests complement, not replace, targeted examples and concurrency tests.

For benchmarking use Release build without debugger, warm up, run isolated microbenchmarks and end-to-end load tests separately. Example microbenchmark harness (not a measured result):

```csharp
var input = new TransferInput("11111111-1111-1111-1111-111111111111",1,2,"125.00","SGD");
for (int i=0;i<10000;i++) _=TransferRules.Check(input);
var sw=System.Diagnostics.Stopwatch.StartNew();
int accepted=0;
for (int i=0;i<100000;i++) if(TransferRules.Check(input).IsValid) accepted++;
sw.Stop();
Console.WriteLine($"Accepted={accepted}; mean={sw.Elapsed.TotalMilliseconds*1000/100000:F3} us");
```

Use BenchmarkDotNet for robust allocation/statistical measurements, with separately measured valid, invalid-first, invalid-many and bounded maximum-length workloads. Do not include random GUID generation or network I/O in the pure comparison unless intentionally measured. For async and DB experiments measure p50/p95/p99, not just mean. Reset fixtures and use equivalent outcomes when comparing strategies.

## 06. Enterprise scenarios

| Scenario | Advisory validation | Authoritative enforcement | Recovery |
|---|---|---|---|
| Internal transfer | Format, amount, source/destination | Conditional debit, tenant FKs, daily guard, receipt | Replay original request, reconcile |
| External payment | Rail, BIC, cutoff, screening | Durable reservation and authorized workflow state | Unknown outcome verification, compensation |
| Beneficiary creation | Alias availability | Tenant unique index | Return conflict; refresh |
| Customer edit | DTO and field policy | Resource authorization, rowversion | Reload and resolve |
| Batch settlement | Row diagnostics, checksum, totals | Staging validation, atomic batch publish | Quarantine invalid rows, reconcile manifest |
| AML review | Completeness of inputs | Approved policy decision and expiry | Manual review on unavailable dependency |
| FX transfer | Supported pair, quote ID, precision | Locked quote expiry, currency-specific ledger | Reprice only with consent |
| Credit limit | Eligibility precheck | Serialized credit exposure guard | Recompute under transaction |

### Financial modeling

Distinguish ledger balance, holds, available balance, pending settlement and credit facility. Available funds = posted balance minus active holds plus eligible credit, subject to product-specific rules. The lab has no holds or credit facility; available equals posted balance. Never authorize a debit from an eventually consistent CQRS projection. For FX, record source amount, destination amount, rate, rounding convention, fees, currency units and quote version. Balance accounting entries per currency using clearing/FX accounts; do not sum unrelated currencies. Integer minor units avoid decimal-scale ambiguity but require checked arithmetic and per-currency scale configuration. Store amount limits and usage in consistent units; a daily aggregate may need to account for reversals according to explicit policy, not merely decrement a counter.

### Settlement and cross-aggregate rules

```mermaid
stateDiagram-v2
  [*] --> Requested
  Requested --> Rejected: Invalid instruction
  Requested --> Review: Screening pending
  Review --> Rejected: Confirmed denial
  Review --> Reserved: Approved and funds reserved
  Reserved --> Submitted: Before cutoff
  Submitted --> Unknown: Timeout
  Unknown --> Settled: Confirmed success
  Unknown --> Failed: Confirmed failure
  Submitted --> Settled: Confirmed success
  Submitted --> Failed: Confirmed failure
  Failed --> Released: Compensating release
```

This state machine is illustrative, not implemented in the local transfer lab. A timeout is not confirmation of external failure. Keep reservations until verified or governed recovery; release using an idempotent compensating command. Validation across services is inherently time-sensitive: persist policy decisions and expiry, use fencing or conditional transitions, and never claim a remote precheck is atomic with the local transaction. For regulatory screening and cutoffs, obtain approved policies from accountable business owners rather than hardcoding inferred rules.

### Security and mass assignment

Use request DTOs with only allowed properties; never bind `AccountRow` directly. Map fields explicitly and derive owner, tenant, balance, status, approval and roles from trusted state. Reject unexpected JSON properties if the contract requires strictness; consider compatibility implications of rejecting future additive fields. Allowlist sort/filter fields, parameterize SQL values, escape output for its context, and validate outbound URLs against SSRF policy where applicable. Input validation alone does not prevent SQL injection or XSS. Limit JSON depth, body size, string lengths and array counts before expensive processing. For regex use bounded input, nonbacktracking where supported or explicit timeout. Do not log tokens, personal identifiers or payment payloads. Unicode identifiers require canonicalization, confusable handling and agreed comparison semantics.

## 07. Performance, security and operations

### Cost model and example calculations

Assume 2,000 requests/s, pure validation 30 microseconds/request, 10% structurally invalid, and one 5 ms async lookup for each structurally valid request. Pure validation uses about 0.06 CPU-core seconds per second (2000 × 0.00003), not including allocation/GC. Avoiding lookups for invalid requests removes 200 queries/s. Mean occupied lookup connections under stable traffic: 1800 × 0.005 = 9 (Little's Law, if each lookup occupies a connection for 5 ms). If each valid request uses three sequential lookups, demand becomes 5400 queries/s and 27 mean occupied connections. Consolidate queries when meaningful; never cache mutable funds as an authoritative decision.

For a serialized hot account with mean lock-held time 8 ms, the approximate upper bound for that account is 125 transactions/s absent other costs. At 1000 requests/s targeting many accounts, overall throughput can exceed this only through independent concurrency. Test skew: a single hot source may dominate queueing. At 100 requests/s for one account, modeled utilization 80%; tail latency can rise sharply before saturation. These are illustrative capacity calculations, not measured benchmarks.

### Benchmark matrix

| Experiment | Controlled variables | Record | Acceptance gate (example, negotiate) |
|---|---|---|---|
| Data Annotations vs FluentValidation vs pure rules | Same rule semantics and inputs | ns/op, allocated B/op | No semantic discrepancy |
| Fail-fast vs notification | Same error cases | p95, error count | Bounded response size |
| Sequential vs consolidated lookups | Same database fixtures | SQL commands, reads, p95 | Fewer round trips without leakage |
| Optimistic vs lock-based | Same contention mix | conflicts, waits, retries | No invariant violation |
| Daily guard under load | Hot/cold tenant skew | TPS, p99, lock wait | Cap never exceeded |
| Rejected vs accepted requests | Valid/invalid proportions | CPU, allocation, log rate | Bounded rejection cost |
| Lost acknowledgement | Inject failure at commit boundary | duplicate receipts, recovery | One committed effect |

Record hardware, runtime/package versions, schema/indexes, data distribution, network latency, concurrency and test duration. Leave measurement cells blank until executed. Run `SET STATISTICS IO, TIME ON` and capture actual plans for lookup and posting predicates; inspect seek/scan, actual vs estimated rows, lock waits and deadlocks. Query Store supports regression investigation; correlate application spans with SQL timing without logging sensitive parameter values. Measure validation separately from auth, DB, queue and serialization. Load tests should distinguish offered vs achieved throughput and avoid coordinated omission when measuring tail latency.

### Security and operational controls

Grant only procedure execute and explicitly approved query rights to the application identity; separate migration and reporting identities. Test that direct balance mutations fail for the app role. The lab uses a shared trusted database principal; in a higher-risk system evaluate RLS, module signing, separate service identities and authenticated user context propagation. Protect outbox and receipts with retention and access policies. Apply rate limits by trusted tenant/actor and endpoint, not only IP. Treat dependency timeouts as transient availability issues, not negative business facts.

| Runbook | Trigger | First actions | Recovery evidence |
|---|---|---|---|
| Validation spike | 400/422 rate increases | Group by stable code and client version, inspect deploy | Contract compatibility restored |
| Authorization anomaly | 403/404 burst | Check issuer/claims and entitlement changes, no resource disclosure | Verified authorized/denied tests |
| Daily cap conflict | 409 limit spike | Check policy version, timezone, usage rows | Receipt-to-usage reconciliation |
| Lock contention | p99 and LCK waits rise | Capture blocking chain and plans, identify hot accounts | Stable throughput and no missing effects |
| Unknown commit | Client timeout after submission | Lookup/replay same key on primary | Durable outcome confirmed |
| Reconciliation mismatch | Account or posting discrepancy | Fence impacted writers, preserve evidence, escalate | Approved correction and exact reconciliation |
| Screening outage | Dependency failure | Pause or route to pending, bound retries | Policy-approved recovery |
| Malformed payload attack | Parser/size rejection surge | Rate limit, cap work, inspect metadata | Resource saturation reduced |

Telemetry: bounded-cardinality validation code, operation name, policy version, layer, latency, retry count, SQL error category, rejection/acceptance counts. Do not use raw account IDs as metric labels. Audit actor, command identity, outcome and policy version in a restricted store according to approved retention rules. Trace context is not an authentication credential. Define SLOs for accepted transactions and validation latency; distinguish legitimate business rejections from availability failures. Establish alert thresholds from measured baselines.

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred approach |
|---|---|---|
| Client-only validation | Bypass | Server enforcement |
| DTO is EF entity | Mass assignment | Explicit allowlisted DTO |
| Public invariant setters | Invalid domain state | Encapsulated methods |
| Treat nullable annotations as runtime checks | Null crashes | Boundary validation |
| Treat required as semantic validation | Invalid values accepted | Explicit domain rules |
| Floating point money | Precision error | Decimal or integer minor units |
| Silent rounding | Changes payment intent | Reject excess scale |
| Current culture for wire amount | Ambiguity | Invariant contract |
| Regex without bounds | CPU abuse | Bounded input and safe engine |
| One universal currency scale | Invalid amounts | Versioned currency metadata |
| UI funds check is authoritative | Overdraft | Atomic debit |
| AnyAsync guarantees uniqueness | Race | Unique constraint |
| SUM precheck without lock | Write skew | Guard row/serializable predicate |
| Rowversion solves all invariants | Cross-row race | Explicit consistency boundary |
| Async rules in sync MVC pipeline | Runtime failure | ValidateAsync explicitly |
| Parallel validators share context | EF concurrency failure | Sequential or separate contexts |
| Validator performs mutation | Side effects on rejection | Pure/advisory checks only |
| Authorization after sensitive lookup | Information leak | Authorize before disclosure |
| Tenant from JSON | Cross-tenant access | Trusted claims and predicates |
| Global filter only | Bypass via raw SQL | Independent tenant controls |
| Database error text to client | Leakage | Stable error code |
| All exceptions = 400 | Masks outage | Typed failure classification |
| Retry every rejection | Amplification | Retry only eligible failures |
| New key after timeout | Duplicate effect | Same durable identity |
| Long network calls in transaction | Locks and timeouts | Durable workflow |
| Generic transaction behavior wraps owning proc | Conflicting ownership | One owner |
| Business time from client clock | Cutoff manipulation | Trusted clock/policy |
| Check constraint with nullable columns | UNKNOWN loophole | NOT NULL plus CHECK |
| Control total only | Offset errors hidden | Per-account reconciliation |
| Benchmark fake provider for concurrency | False assurance | Actual SQL Server |
| Unlimited error aggregation | Memory/response abuse | Bounded errors |
| Stale projected balance for authorization | Invalid debit | Authoritative write model |
| Failure injection enabled in production | Abuse | Lab-only controls removed |
| Hardcoded production limits without approval | Policy drift | Governed versioned policy |

## 09. Testing and validation

### Test strategy

Use pure unit tests for syntax, policy and domain transitions; contract tests for HTTP response and validation parity; integration tests on SQL Server for constraints, collation, transactional behavior; architecture tests for dependency rules; multi-session tests for concurrency; property-based tests for state-machine invariants; fault injection for unavailable dependencies and ambiguous commits; load tests for bounded processing. The test table is an execution plan, not a record of passed tests.

| ID | Test | Expected evidence |
|---|---|---|
| V01 | Malformed JSON | 400, no handler |
| V02 | Missing required field | 400 |
| V03 | Unknown JSON field | 400 under strict lab policy |
| V04 | Empty GUID | 422 |
| V05 | Negative/zero amount | 422 |
| V06 | 0.01 | Accepted structurally |
| V07 | 1500.00 / 1500.01 | Accept / reject |
| V08 | Excess fractional digits | Reject, no rounding |
| V09 | Exponent, grouping, whitespace | Reject |
| V10 | Unsupported currency | Reject |
| V11 | Same source/destination | Reject |
| V12 | Independent invalid fields | Aggregated errors |
| V13 | Conditional rail field missing | Reject |
| V14 | Invalid token | 401 |
| V15 | Missing permission | 403 |
| V16 | Wrong source owner | Concealed 404 |
| V17 | Cross-tenant destination missing | Concealed 404 |
| V18 | Mass assignment of status or tenant | Rejected or never mapped |
| V19 | Two 800 debits against 1000 | One effect only |
| V20 | Two 1200 against daily cap 2000 | One effect only |
| V21 | Concurrent duplicate key | Same receipt |
| V22 | Same key, changed payload | 409 |
| V23 | Same key, independent tenant | Independent effect |
| V24 | Failure after debit | All changes rolled back |
| V25 | Lost acknowledgement | Replay original receipt |
| V26 | Unique alias race | One insert |
| V27 | Stale rowversion | Concurrency exception |
| V28 | Direct balance mutation as app role | Permission denied |
| V29 | Dependency outage | 503/pending, not business invalid |
| V30 | Cancelled validation | Cancellation propagates |
| V31 | Validator failure | Handler not invoked |
| V32 | Daily boundary | Correct business date and replay |
| V33 | Reconciliation after each fault | No discrepancy |
| V34 | Oversized malicious request | Bounded resource usage |
| V35 | Property-generated money roundtrip | Exact minor units |
| V36 | Policy parity between API and SQL | Same intrinsic bounds |
| V37 | Concurrent entitlement revocation | Documented authorization linearization |
| V38 | Benchmark mixed workload | Measured latency and invariant checks |

### Architecture testing

Recommended project decomposition (the core lab is a single web project for ease of setup; this is a refactoring exercise):

```text
Bank.Domain/          Money, Aggregate, pure rules
Bank.Application/     Commands, validator contracts, ports, policies
Bank.Infrastructure/  EF Core, SQL procedure adapters, directory clients
Bank.Api/             DTOs, authentication, Problem Details, composition
Bank.Tests/           Unit, architecture, integration, concurrency
```

```mermaid
flowchart TD
  API[API] --> APP[Application]
  API --> INF[Infrastructure composition]
  INF --> APP
  APP --> DOM[Domain]
  INF --> DOM
```

Use assembly-reference tests or a reviewed architecture-test library to forbid Domain → ASP.NET Core/EF Core/FluentValidation/MediatR, Application → concrete Infrastructure, and command handlers → HTTP context. API owns transport mapping; application owns authorization ports; infrastructure owns SQL exception translation. Example test after splitting projects:

```csharp
var refs = typeof(Bank.Domain.Money).Assembly.GetReferencedAssemblies().Select(x=>x.Name!).ToArray();
Assert.DoesNotContain(refs,n=>n.StartsWith("Microsoft.EntityFrameworkCore") || n.StartsWith("Microsoft.AspNetCore") || n.StartsWith("Bank.Infrastructure"));
```

This example assumes a `Money` type introduced during refactoring; direct assembly-reference inspection does not detect every reflection or transitive dependency. Supplement with project-reference checks, namespace rules, code reviews and runtime integration tests. Test MediatR ordering using a spy handler and behavior trace, ensure transaction never opens on rejected commands, and ensure validators never mutate persisted data. For HTTP integration use WebApplicationFactory with a test authentication scheme for policy cases, plus separate real JWT integration tests. Use disposable database per scenario or controlled reset; run concurrent commands with independent connections/contexts, synchronize starts using barriers, collect all results and reconcile after completion. Never assume an exception is sufficient evidence of rollback.

## 10. Production readiness checklist

- [ ] Every rule has a named owner and authoritative enforcement boundary.
- [ ] Structural, semantic, authorization and availability failures are distinguished.
- [ ] DTOs exclude privileged fields; unknown-field policy documented.
- [ ] Parsing, payload sizes, collection lengths and depth are bounded.
- [ ] Monetary wire format, precision, range and currency policy approved.
- [ ] No silent rounding or floating-point accounting.
- [ ] Business timezone, calendar, cutoff and limit policy version approved.
- [ ] Aggregate invariants protected against direct mutation.
- [ ] Cross-aggregate serialization mechanism proven.
- [ ] Unique and foreign keys include tenant scope where appropriate.
- [ ] Required columns are NOT NULL and constraints tested.
- [ ] Tenant and actor derived from verified identity.
- [ ] Resource authorization occurs before protected data disclosure.
- [ ] Revocation and replay authorization policy documented.
- [ ] SQL permissions prevent unauthorized direct mutations.
- [ ] Async validators use cancellation and bounded dependency timeouts.
- [ ] No shared DbContext concurrent use.
- [ ] Pipeline behavior order verified.
- [ ] Exactly one transaction owner per operation.
- [ ] Durable idempotency covers successful commit and lost acknowledgement.
- [ ] Error codes stable; Problem Details contract and localization tested.
- [ ] Logs and metrics do not expose sensitive payloads or high-cardinality labels.
- [ ] Concurrency tests cover funds, cap and uniqueness races.
- [ ] Failure injection verifies complete rollback.
- [ ] Reconciliation verifies per-account and per-receipt effects.
- [ ] All external screening/settlement failure policies approved.
- [ ] Retry limits and unknown outcome recovery tested.
- [ ] Real SQL Server benchmark and plans captured.
- [ ] Dependency versions and licenses reviewed; packages pinned.
- [ ] Lab failure switches removed from production interfaces.
- [ ] Operational alerts, runbooks and on-call owners assigned.
- [ ] Security review and production rollout/rollback plan approved.

## 11. Architecture Decision Record

### ADR-BE-011 — Layered validation with authoritative transactional enforcement

**Status:** Proposed. **Context:** Banking commands arrive through HTTP, jobs and messaging. Input correctness and authorization must hold across entry points; mutable financial rules must remain valid under concurrency. Need actionable errors, deterministic tests and low operational overhead.

**Decision:** Use .NET 10 Data Annotations for structural DTO validation; pure domain rules for intrinsic invariants; selective FluentValidation and MediatR behaviors for complex use cases; explicit resource authorization; SQL Server constraints and atomic transaction-owning posting procedures for financial shared-state invariants. Use stable codes and Problem Details; durable request identity; audit and reconcile. Async lookups are advisory unless integrated into a proven consistency protocol. Use strict monetary lexical input and integer minor units at the DB boundary for the educational SGD-only model.

**Alternatives:** (1) DTO validation only: simpler but bypassable and race-prone. (2) Database-only validation: strong integrity for expressed constraints, poor UX and domain portability. (3) All rules in one generic validation framework: central discovery but excessive coupling and no automatic atomicity. (4) Serializable transactions for all requests: simpler reasoning locally but potentially unnecessary blocking and retry costs. (5) Selective layered approach: chosen for separation of responsibilities and correctness with explicit boundaries.

**Consequences:** Some rules intentionally appear at more than one trust boundary; parity tests and policy ownership are mandatory. Stored procedure reduces portability and requires SQL deployment governance. Per-account serialization can constrain hot-account throughput. Error contract must remain backward compatible. External dependencies require durable workflows and approved fail-closed/pending policies. Lab defaults are not approved financial rules.

**Verification:** V01–V38, production checklist, measured load test, SQL permission tests and independent financial reconciliation. **Review triggers:** new currency, rail, credit product, policy version, tenant model, distributed write boundary, elevated contention, regulatory change or repeated validation incident. **Rollback:** revert compatible API deployment, retain durable receipts and committed facts, never remove constraints without replacement and approved migration; reconcile before reopening writers.

### Reusable ADR template

- ID/title/status/date/owners
- Business context and invariant
- Rule classification and trust boundary
- Options and trade-offs
- Selected authoritative enforcement and concurrency proof
- Error contract and retry semantics
- Security/privacy and performance impact
- Test evidence and operational readiness
- Rollout/rollback and review triggers

## 12. Official references and handbook connections

Microsoft references R1–R11 were surfaced during research (some pages share overlapping coverage); additional official links are reference starting points and were not all individually opened. Third-party references are explicitly labeled. Use the .NET 10 documentation view, not preview .NET 11 features.

| ID | Reference |
|---|---|
| R1 | [Validation in ASP.NET Core (.NET 10)](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/validation?view=aspnetcore-10.0) |
| R2 | [ASP.NET Core 10 release notes](https://learn.microsoft.com/en-us/aspnet/core/release-notes/aspnetcore-10.0?view=aspnetcore-10.0) |
| R3 | [MVC model validation](https://learn.microsoft.com/en-us/aspnet/core/mvc/models/validation?view=aspnetcore-10.0) |
| R4 | [Minimal API quick reference](https://learn.microsoft.com/en-au/aspnet/core/fundamentals/minimal-apis?view=aspnetcore-10.0) |
| R5 | [Handle errors in ASP.NET Core APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling-api?view=aspnetcore-10.0) |
| R6 | [ASP.NET Core web APIs](https://learn.microsoft.com/en-us/aspnet/core/web-api/?view=aspnetcore-10.0) |
| R7 | [EF Core indexes and check constraints](https://learn.microsoft.com/en-us/ef/core/modeling/indexes) |
| R8 | [EF Core concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/saving/concurrency) |
| R9 | [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions) |
| R10 | [SQL Server provider indexes](https://learn.microsoft.com/en-us/ef/core/providers/sql-server/indexes) |
| R11 | [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resource-based?view=aspnetcore-10.0) |
| R12 | [EF Core global query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters) |
| R13 | [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide) |
| R14 | [SQL Server unique constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/create-unique-constraints) |
| R15 | [SQL Server check constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/create-check-constraints) |
| R16 | [System.Text.Json missing member handling](https://learn.microsoft.com/en-us/dotnet/standard/serialization/system-text-json/missing-members) |
| R17 | [ASP.NET Core JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0) |
| R18 | [DDD domain model validations](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/domain-model-layer-validations) |
| R19 | [EF Core testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/choosing-a-testing-strategy) |
| R20 | [FluentValidation async rules (vendor)](https://docs.fluentvalidation.net/en/latest/async.html) |
| R21 | [FluentValidation ASP.NET Core (vendor)](https://docs.fluentvalidation.net/en/latest/aspnet.html) |
| R22 | [FluentValidation upgrade guidance (vendor)](https://docs.fluentvalidation.net/en/latest/upgrading-to-11.html) |
| R23 | [MediatR source and registration (vendor)](https://github.com/jbogard/MediatR) |
| R24 | [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) |
| R25 | [SQL Server Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store) |
| R26 | [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) |
| R27 | [SQL Server sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql) |
| R28 | [Problem Details RFC 9457 (IETF)](https://www.rfc-editor.org/rfc/rfc9457) |

**Handbook connections:** [Guide 02 DDD](../../software-design/decision-guides/domain-driven-design-decision-guide.md), [Guide 03 SOLID](../../software-design/decision-guides/solid-software-design-principles-decision-guide.md), [Guide 06 API](api-design-architecture-decision-guide.md), [Guide 07 Data Access](application-data-access-patterns-decision-guide.md), [Guide 08 Transactions](application-transaction-management-decision-guide.md), [Guide 09 CQRS](cqrs-command-processing-decision-guide.md), [Guide 10 Events](domain-events-event-sourcing-decision-guide.md). Relative links assume files are stored together. Next: Guide 12 Exception Handling & Error Contracts.

**Validation status:** Markdown structure and fence balance checked programmatically. No C# compilation, live SQL execution, Mermaid rendering or benchmark execution has been performed. Expected outcomes are specifications, not measured results. Production identity integration, broker delivery, real settlement, detailed authorization policy, and operational infrastructure are not implemented. The application code fragments include optional exercises that must be integrated separately, not pasted together as one file.
