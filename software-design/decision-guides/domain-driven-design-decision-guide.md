# Backend Engineering Handbook — Guide 02: Domain-Driven Design Decision Guide

**Baseline:** .NET 10, C# 14, EF Core 10, SQL Server 2022 (compatibility 160).  
**Audience:** backend engineers, architects, DBAs and technical leads.  
**Status:** proposed engineering reference; examples statically authored, not compiled or executed.  
**Previous:** [Guide 01 — Backend Architecture & Design Patterns](../../system-design/decision-guides/architecture-design-patterns-decision-guide.md).

> DDD is a way to discover and model business complexity, not a requirement to use microservices, repositories or a particular folder structure. Apply its tactical patterns where they protect meaningful rules.

## 01. Core principles and mental models

### 1.1 Strategic versus tactical design

Strategic design asks which business capabilities matter, who owns their meaning, and where a model is valid. Tactical design asks how that model expresses identity, behavior, lifecycle and consistency. Start with conversations with domain experts, examples and counterexamples, not tables or framework classes. Revisit the model as business knowledge changes.

| Term | Meaning | Banking example |
|---|---|---|
| Domain | Business problem space | Retail banking |
| Subdomain | Capability in the problem space | Payment execution |
| Core subdomain | Differentiating capability worth investment | Risk-aware payment orchestration (for this hypothetical bank) |
| Supporting subdomain | Necessary but not differentiating | Internal reconciliation workflow |
| Generic subdomain | Widely solved commodity capability | Workforce authentication |
| Bounded context | Explicit boundary within which a model and language apply | Ledger accounting |
| Ubiquitous language | Shared vocabulary in speech, code, tests and contracts | Reserve, post, settle, reverse |

Classification is contextual: identity may be core for an identity vendor; fraud may be core for a particular bank. A subdomain is a problem-space concept; a bounded context is a solution-space boundary. They do not have to map one-to-one. Neither implies a separate deployment.

### 1.2 Discover the model

Use event storming or structured workshops: list business events in past tense, identify commands and actors, discover policies, external systems, exceptions and points of disagreement. Write example scenarios with domain experts. For each invariant ask when it must hold, which data it needs and who owns enforcement. Record decisions and rejected interpretations.

| Word | Payments context | Ledger context | Settlement context |
|---|---|---|---|
| Payment | Instruction and execution lifecycle | Reference to accounting cause | Clearing obligation |
| Account | Funding destination/source reference | Posting destination with accounting identity | Participant settlement account |
| Completed | Workflow reached defined success state | Journal committed | Funds settled under rail rules |
| Reversal | Requested corrective operation | New offsetting journal | Rail-dependent return or adjustment |

Never equate authorization, posting and settlement. They may happen at different times. Model ambiguous external outcomes explicitly, rather than assuming timeout means rejection.

### 1.3 Invariants before technology

* A posted single-currency journal balances exactly: signed postings sum to zero.
* No unauthorized tenant or account access is permitted.
* An accepted instruction cannot produce duplicate financial effects.
* A reservation cannot exceed available funds under the chosen overdraft policy.
* Posted accounting history is corrected by new entries, not overwritten.

The laboratory below implements a simplified same-currency journal and payment instruction lifecycle. It does **not** implement overdraft controls, real settlement, regulatory accounting, customer authentication or a full chart of accounts. Those require additional domain models and authoritative transaction boundaries.

```mermaid
flowchart LR
    W[Domain workshop] --> L[Shared language]
    L --> C[Context boundaries]
    C --> I[Business invariants]
    I --> A[Aggregate design]
    A --> T[Executable examples]
    T --> W
```

## 02. Architecture and internal mechanisms

### 2.1 Context mapping

A context map documents relationships and influence, not just network calls. Upstream owns a contract or model; downstream depends on it. Negotiation power and integration mechanism are separate axes.

| Pattern | Relationship | When to choose | Risk / control |
|---|---|---|---|
| Shared kernel | Jointly owned subset of model | Small stable concepts with coordinated teams | Lockstep upgrades; joint review and tests |
| Customer–supplier | Downstream requirements influence upstream roadmap | Cooperative teams with clear service commitments | Competing priorities; negotiate SLO and changes |
| Conformist | Downstream adopts upstream model | Translation cost exceeds benefits | Upstream changes leak into downstream |
| Anti-corruption layer (ACL) | Downstream translates external concepts | Semantic mismatch or legacy integration | Mapping drift; contract tests and quarantine |
| Open host service | Upstream offers stable public protocol | Multiple independent consumers | API lifecycle and compatibility burden |
| Published language | Shared documented interchange format | Stable integration contracts | Schema compatibility and semantic versioning |
| Partnership | Teams jointly plan dependent delivery | Highly interdependent capabilities | Coordination costs |
| Separate ways | No integration | No business value in coupling | Duplicate work accepted deliberately |

Published language can accompany an open host service, customer–supplier or ACL; patterns are not exclusive. Shared kernel is not a general utilities package, shared database, or mandate to reuse EF entities.

```mermaid
flowchart LR
    C[Customer identity] -->|Published language| P[Payments]
    P -->|Customer-supplier contract| L[Ledger]
    R[External payment rail] -->|Vendor schema| A[Anti-corruption adapter]
    A -->|Canonical outcome| P
    L -->|Versioned posting events| S[Settlement]
    L -->|Published events| Q[Reporting]
```

In the proposed banking system, Payments owns intent and workflow; Ledger owns postings and accounting balance; Settlement owns external obligations; Reporting owns derived views. A customer identity identifier can cross boundaries, but a Customer object should not be passed around as a universal mutable model. Keep tenant identity part of every relevant contract and storage key.

### 2.2 Tactical patterns

An entity has identity through state changes. A value object has meaning through its values and should usually be immutable. An aggregate is a cluster of domain objects governed by a root, with an explicit consistency boundary. A root is the public entry point for mutation; it is not just any entity with a primary key.

```mermaid
classDiagram
    class Payment {
        +Guid TenantId
        +Guid Id
        +Money Amount
        +PaymentStatus Status
        +Accept()
        +MarkPosted()
    }
    class Money {
        +decimal Amount
        +string Currency
    }
    class Journal {
        +Guid Id
        +Create()
    }
    class Posting {
        +int LineNo
        +Guid AccountId
        +decimal SignedAmount
    }
    Payment *-- Money
    Journal *-- Posting
    Payment ..> Journal : references identity
```

A payment and a journal are separate roots. A journal line is a child entity identified within a journal, not an independently editable aggregate. A root should not expose mutable child collections. The aggregate boundary is chosen from invariants, not from navigation-property convenience. Keep aggregates small: loading a customer's entire transaction history to post a new payment creates contention and unnecessary I/O.

### 2.3 Consistency boundaries

The default guideline is one aggregate per transaction, not an absolute prohibition. If a financial rule requires atomic journal creation and payment state transition inside the same authoritative database, explicitly justify a multi-root local transaction or reconsider boundaries. Across services use durable workflows and reconciliation; do not assume domain events make independent commits atomic.

```mermaid
flowchart TB
    CMD[Command] --> ROOT[Aggregate root]
    ROOT --> CHECK{Invariant holds?}
    CHECK -->|No| REJECT[Reject without mutation]
    CHECK -->|Yes| MUT[Change state and record domain event]
    MUT --> UOW[Unit of work]
    UOW --> DB[(State + outbox commit)]
    DB --> RELAY[Asynchronous relay]
    RELAY --> OTHER[Other contexts]
```

Domain services express stateless business operations that do not naturally belong to one entity or value object (e.g., a fee calculation policy). Application services coordinate authorization, loading, domain calls, persistence, transactions and integration. Infrastructure services handle technical details. Do not hide business policy in an adapter merely because it uses SQL. Database-enforced invariants are legitimate when explicitly owned and tested.

### 2.4 Repositories, factories and specifications

Repositories provide aggregate-oriented persistence contracts; queries can use separate read models. A factory creates a valid complex object, often through a named static method; avoid a factory for every trivial constructor. Specifications express composable predicates or business rules. A domain specification is not automatically SQL-translatable: distinguish in-memory policy from expression-tree queries, and test both when equivalence matters.

### 2.5 Domain events and integration events

Domain events describe something that happened inside a context and can trigger local policies. Integration events are durable, versioned contracts for other contexts. Do not publish uncommitted events externally. Translate internal events into minimal integration contracts and write them atomically with business state in an outbox. After commit, a relay delivers with retries; consumers deduplicate transactionally. Ordering is typically per aggregate stream, not global. See [SQL Server integration guide](../../databases/sql-server/database-integration-patterns-decision-guide.md).

```mermaid
sequenceDiagram
    participant A as Application
    participant P as Payment aggregate
    participant D as SQL Server
    participant R as Relay
    participant C as Consumer
    A->>P: Mark posted
    P-->>A: PaymentPosted domain event
    A->>D: Save payment, journal, outbox
    D-->>A: Commit
    R->>D: Claim outbox event
    R->>C: Publish versioned event
    C->>C: Commit inbox and local effect
    C-->>R: Acknowledge
```

## 03. Capability comparison matrices

| Building block | Identity | State | Responsibility | Persistence |
|---|---|---|---|---|
| Entity | Stable | Mutable via behavior | Lifecycle and rules | Usually persisted |
| Value object | By value | Immutable preferred | Validated descriptive concept | Inline or converted |
| Aggregate root | Stable | Controlled | Consistency boundary | Repository entry point |
| Domain service | None | Stateless preferred | Domain policy across objects | Usually none |
| Application service | None | Request-scoped | Use-case orchestration | Uses ports / unit of work |
| Factory | None | Stateless | Valid construction | None |
| Specification | None | Immutable preferred | Named criterion | None |
| Domain event | Occurrence identity if needed | Immutable | Internal fact | Optional durable record |
| Integration event | Stable event ID | Immutable | External contract | Outbox/broker |

| Model | Strength | Limitation | Typical use |
|---|---|---|---|
| Transaction script | Simple procedural flow | Rule duplication as complexity grows | Straightforward CRUD or ETL |
| Anemic model | Easy mapping and data transport | Rules drift into procedural services | Simple data-centric contexts |
| Rich domain model | Behavior close to invariants | Modeling and persistence complexity | Complex financial workflows |
| Event-sourced model | Replayable authoritative event history | Event evolution, projections, operational complexity | Explicitly justified history requirements |

DDD is independent of event sourcing and CQRS. A rich model may use conventional relational persistence; read-side DTOs need not have domain behavior.

| EF mapping | Semantics | Trade-off |
|---|---|---|
| Complex type | Value-like properties without independent identity | Requires compatible EF version and mapping support |
| Owned entity | Dependent entity with ownership identity | Tracking/ownership restrictions |
| Value converter | One property to one provider column | Multi-column values need another strategy |
| Backing field | Encapsulated state or collection | Explicit mapping and hydration tests |
| Separate entity | Independent identity | Avoid crossing aggregate mutation boundaries |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[New use case] --> B{Complex changing business rules?}
    B -->|No| C[Simple transaction script or CRUD]
    B -->|Yes| D[Discover context and language]
    D --> E{Invariant requires immediate consistency?}
    E -->|Yes| F[Choose local transaction boundary]
    E -->|No| G[Independent aggregates and workflow]
    F --> H[Model root and value objects]
    G --> H
    H --> I{External semantic mismatch?}
    I -->|Yes| J[Anti-corruption layer]
    I -->|No| K[Explicit published contract]
    J --> L[Test rules and persistence]
    K --> L
```

Selection questions:

1. Can the rule be stated using business vocabulary without database terminology?
2. Which team and model own the rule? Which identifiers and lifecycle transitions matter?
3. Must the rule hold immediately, or is an intermediate state acceptable?
4. How often do concurrent commands touch the same state? Is the aggregate too large?
5. Can declarative SQL constraints enforce part of the invariant independently?
6. Are cross-context messages facts, commands, or queries? Who owns versioning?
7. Is the complexity of tactical DDD justified relative to a transaction script?

## 05. Practical implementation examples and laboratories

### Lab A — Project setup

Use a disposable SQL Server database named `BackendDddLab`. Install a supported .NET 10 SDK, SQL Server 2022 and a matching EF Core 10 patch release. Commands below use 10.0.0 as a reproducible API baseline, **not a recommendation to deploy an unpatched package**; update all EF packages/tools together to an approved patched version. Never use production credentials. The lab uses a console host rather than an HTTP API to keep focus on domain behavior.

```bash
mkdir BackendDddLab && cd BackendDddLab
dotnet new sln -n BackendDddLab
dotnet new classlib -n Bank.Domain -f net10.0
dotnet new classlib -n Bank.Application -f net10.0
dotnet new classlib -n Bank.Infrastructure -f net10.0
dotnet new console -n Bank.Lab -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet sln add Bank.Domain Bank.Application Bank.Infrastructure Bank.Lab Bank.Tests
dotnet add Bank.Application reference Bank.Domain
dotnet add Bank.Infrastructure reference Bank.Application Bank.Domain
dotnet add Bank.Lab reference Bank.Infrastructure Bank.Application Bank.Domain
dotnet add Bank.Tests reference Bank.Domain Bank.Application Bank.Infrastructure
dotnet add Bank.Infrastructure package Microsoft.EntityFrameworkCore.SqlServer --version 10.0.0
```

Remove template Class1 files if desired. Use environment variable `BANK_SQL` with a connection string targeting the disposable database. Prefer integrated authentication or an approved secret provider and certificate-validating TLS. The initialization example requires database creation rights; use separate deployment and runtime identities outside the lab.

### Lab B — Money and payment lifecycle

`Bank.Domain/Payment.cs`:

```csharp
namespace Bank.Domain;

public sealed record Money
{
    public decimal Amount { get; private init; }
    public string Currency { get; private init; }
    public Money(decimal amount, string currency)
    {
        // Educational SGD-only policy; no implicit rounding.
        if (currency != "SGD" || amount <= 0 ||
            amount > 9999999999999999.99m ||
            decimal.Round(amount, 2) != amount)
            throw new ArgumentException("Invalid SGD amount");
        Amount = amount;
        Currency = currency;
    }
}

public enum PaymentStatus { Accepted = 1, Posted = 2 }
public sealed record PaymentPosted(Guid TenantId, Guid PaymentId,
    Guid JournalId, DateTimeOffset OccurredAt);

public sealed class Payment
{
    public Guid TenantId { get; private set; }
    public Guid Id { get; private set; }
    public Guid DebitAccount { get; private set; }
    public Guid CreditAccount { get; private set; }
    public Money Amount { get; private set; } = null!;
    public PaymentStatus Status { get; private set; }
    public Guid? JournalId { get; private set; }
    private Payment() { } // EF materialization

    public static Payment Accept(Guid tenant, Guid id, Guid debit,
        Guid credit, Money amount)
    {
        ArgumentNullException.ThrowIfNull(amount);
        if (tenant == Guid.Empty || id == Guid.Empty || debit == Guid.Empty ||
            credit == Guid.Empty || debit == credit)
            throw new ArgumentException("Invalid payment identity or accounts");
        return new Payment { TenantId = tenant, Id = id, DebitAccount = debit,
            CreditAccount = credit, Amount = amount, Status = PaymentStatus.Accepted };
    }

    public PaymentPosted MarkPosted(Guid journalId, DateTimeOffset now)
    {
        if (Status != PaymentStatus.Accepted || journalId == Guid.Empty)
            throw new InvalidOperationException("Invalid posting transition");
        JournalId = journalId;
        Status = PaymentStatus.Posted;
        return new(TenantId, Id, journalId, now);
    }
}
```

Money is a positive payment magnitude, not a general signed accounting amount. A real multi-currency value object requires currency metadata, exact precision policy and explicit FX conversions. The bound matches decimal(18,2). Record equality expresses value semantics. Private init prevents callers changing the amount via `with` expressions. Do not use `double` for authoritative money.

### Lab C — Journal aggregate and factory

`Bank.Domain/Journal.cs`:

```csharp
namespace Bank.Domain;

public sealed class Posting
{
    public Guid TenantId { get; private set; }
    public Guid JournalId { get; private set; }
    public int LineNo { get; private set; }
    public Guid AccountId { get; private set; }
    public decimal SignedAmount { get; private set; }
    private Posting() { }
    internal Posting(Guid tenant, Guid journal, int line, Guid account, decimal amount)
    {
        TenantId = tenant; JournalId = journal; LineNo = line;
        AccountId = account; SignedAmount = amount;
    }
}

public sealed class Journal
{
    public Guid TenantId { get; private set; }
    public Guid Id { get; private set; }
    public Guid PaymentId { get; private set; }
    public string Currency { get; private set; } = null!;
    private readonly List<Posting> _postings = new();
    public IReadOnlyCollection<Posting> Postings => _postings.AsReadOnly();
    private Journal() { }
    public static Journal Create(Payment p, Guid journalId)
    {
        if (p.Status != PaymentStatus.Accepted || journalId == Guid.Empty)
            throw new InvalidOperationException("Cannot create journal");
        var j = new Journal { TenantId = p.TenantId, Id = journalId,
            PaymentId = p.Id, Currency = p.Amount.Currency };
        j._postings.Add(new(p.TenantId, journalId, 1, p.DebitAccount, -p.Amount.Amount));
        j._postings.Add(new(p.TenantId, journalId, 2, p.CreditAccount, p.Amount.Amount));
        if (j.Postings.Sum(x => x.SignedAmount) != 0)
            throw new InvalidOperationException("Unbalanced journal");
        return j;
    }
}
```

Here signed amounts represent movement between two accounts, not a complete debit/credit accounting convention across account classes. The journal factory fixes line count, sign and distinct accounts through the payment factory. No method edits a posted journal. SQL permissions must prevent bypass by unauthorized direct writes; a C# private setter is not a database security boundary.

### Lab D — Domain services and specifications

`Bank.Domain/Policies.cs`:

```csharp
namespace Bank.Domain;

public interface ISpecification<in T> { bool IsSatisfiedBy(T candidate); }
public sealed class EligibleForPosting : ISpecification<Payment>
{
    public bool IsSatisfiedBy(Payment p) => p.Status == PaymentStatus.Accepted;
}
public sealed class FeePolicy
{
    public decimal Calculate(Money amount) =>
        decimal.Round(amount.Amount * 0.001m, 2, MidpointRounding.ToEven);
}
```

The specification is advisory; `MarkPosted` still enforces its transition. The fee policy is illustrative, not applied to the two-line journal. Adding fees requires an explicit additional balanced posting and reviewed rules. A zero fee is allowed here, whereas positive `Money` models a transfer magnitude.

### Lab E — Repository, application service and durable event intent

`Bank.Application/PostPayment.cs`:

```csharp
using Bank.Domain;
namespace Bank.Application;

public sealed record PostCommand(Guid TenantId, Guid PaymentId,
    Guid DebitAccount, Guid CreditAccount, decimal Amount, string Currency);
public sealed record Receipt(Guid PaymentId, Guid JournalId);
public sealed record PaymentPostedV1(Guid EventId, Guid TenantId,
    Guid PaymentId, Guid JournalId, DateTimeOffset OccurredAt);

public interface IPaymentRepository
{
    Task<Payment?> FindAsync(Guid tenant, Guid id, CancellationToken ct);
    void Add(Payment payment);
}
public interface IJournalRepository { void Add(Journal journal); }
public interface IOutbox { void Add(PaymentPostedV1 message); }
public interface IUnitOfWork { Task CommitAsync(CancellationToken ct); }

public sealed class PostPayment(IPaymentRepository payments,
    IJournalRepository journals, IOutbox outbox, IUnitOfWork unit,
    TimeProvider clock)
{
    public async Task<Receipt> ExecuteAsync(PostCommand c, CancellationToken ct)
    {
        var money = new Money(c.Amount, c.Currency);
        var existing = await payments.FindAsync(c.TenantId, c.PaymentId, ct);
        if (existing is not null)
        {
            if (existing.Amount != money || existing.DebitAccount != c.DebitAccount ||
                existing.CreditAccount != c.CreditAccount)
                throw new InvalidOperationException("Request identity reused with different payload");
            if (existing.Status != PaymentStatus.Posted || existing.JournalId is null)
                throw new InvalidOperationException("Existing payment requires reconciliation");
            return new(existing.Id, existing.JournalId.Value);
        }
        var payment = Payment.Accept(c.TenantId, c.PaymentId, c.DebitAccount, c.CreditAccount, money);
        var journal = Journal.Create(payment, Guid.NewGuid());
        var evt = payment.MarkPosted(journal.Id, clock.GetUtcNow());
        payments.Add(payment);
        journals.Add(journal);
        outbox.Add(new(Guid.NewGuid(), evt.TenantId, evt.PaymentId, evt.JournalId, evt.OccurredAt));
        await unit.CommitAsync(ct);
        return new(payment.Id, journal.Id);
    }
}
```

All ports share one scoped DbContext; `SaveChangesAsync` is the transaction boundary. The command's tenant is assumed authenticated by a trusted caller for this lab only. A real application must derive tenant entitlement from verified identity and authorize both accounts. Concurrent identical requests may race at the unique key: the losing transaction must be discarded, and the request retried using a **fresh** context; verify the stored payload before treating it as success. Do not classify every unique violation as a successful duplicate. A disconnected commit requires lookup of durable outcome using the same command identity. No network call belongs inside this transaction.

### Lab F — EF Core mapping and SQL Server adapter

`Bank.Infrastructure/BankDb.cs`:

```csharp
using System.Text.Json;
using Bank.Application;
using Bank.Domain;
using Microsoft.EntityFrameworkCore;

namespace Bank.Infrastructure;

public sealed class OutboxRow
{
    public Guid EventId { get; set; }
    public Guid TenantId { get; set; }
    public Guid PaymentId { get; set; }
    public string EventType { get; set; } = "PaymentPosted.v1";
    public string Payload { get; set; } = "";
    public DateTimeOffset OccurredAt { get; set; }
    public DateTimeOffset? PublishedAt { get; set; }
}
public sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options),
    IPaymentRepository, IJournalRepository, IOutbox, IUnitOfWork
{
    public DbSet<Payment> Payments => Set<Payment>();
    public DbSet<Journal> Journals => Set<Journal>();
    public DbSet<OutboxRow> Outbox => Set<OutboxRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        var p = b.Entity<Payment>();
        p.ToTable("Payment", "bank", t => {
            t.HasCheckConstraint("CK_Payment_Amount", "Amount > 0 AND Currency = 'SGD'");
            t.HasCheckConstraint("CK_Payment_State", "(Status = 1 AND JournalId IS NULL) OR (Status = 2 AND JournalId IS NOT NULL)");
            t.HasCheckConstraint("CK_Payment_Accounts", "DebitAccount <> CreditAccount");
        });
        p.HasKey(x => new { x.TenantId, x.Id });
        p.Property(x => x.Status).HasConversion<int>();
        p.Property<byte[]>("Version").IsRowVersion().HasColumnName("Version");
        // Owned mapping chosen for straightforward relational hydration.
        p.OwnsOne(x => x.Amount, m => {
            m.Property<byte[]>("Version").IsRowVersion().HasColumnName("Version");
            m.Property(x => x.Amount).HasColumnName("Amount").HasPrecision(18, 2);
            m.Property(x => x.Currency).HasColumnName("Currency").HasMaxLength(3).IsUnicode(false).IsRequired();
        });
        p.Navigation(x => x.Amount).IsRequired();
        var j = b.Entity<Journal>();
        j.ToTable("Journal", "bank");
        j.HasKey(x => new { x.TenantId, x.Id });
        j.HasIndex(x => new { x.TenantId, x.PaymentId }).IsUnique();
        j.Property(x => x.Currency).HasMaxLength(3).IsUnicode(false).IsRequired();
        j.HasOne<Payment>().WithMany().HasForeignKey(x => new { x.TenantId, x.PaymentId })
            .OnDelete(DeleteBehavior.Restrict);
        j.HasMany(x => x.Postings).WithOne().HasForeignKey(x => new { x.TenantId, x.JournalId });
        j.Navigation(x => x.Postings).HasField("_postings").UsePropertyAccessMode(PropertyAccessMode.Field);
        var line = b.Entity<Posting>();
        line.ToTable("Posting", "bank", t => t.HasCheckConstraint("CK_Posting_Amount", "SignedAmount <> 0"));
        line.HasKey(x => new { x.TenantId, x.JournalId, x.LineNo });
        line.Property(x => x.SignedAmount).HasPrecision(18, 2);
        var o = b.Entity<OutboxRow>();
        o.ToTable("Outbox", "integration");
        o.HasKey(x => x.EventId);
        o.HasIndex(x => new { x.TenantId, x.PaymentId, x.EventType }).IsUnique();
        o.Property(x => x.EventType).HasMaxLength(80);
        o.HasIndex(x => new { x.PublishedAt, x.OccurredAt });
    }
    public Task<Payment?> FindAsync(Guid tenant, Guid id, CancellationToken ct) =>
        Payments.SingleOrDefaultAsync(p => p.TenantId == tenant && p.Id == id, ct);
    public void Add(Payment p) => Payments.Add(p);
    public void Add(Journal j) => Journals.Add(j);
    public void Add(PaymentPostedV1 e) => Outbox.Add(new OutboxRow {
        EventId = e.EventId, TenantId = e.TenantId, PaymentId = e.PaymentId,
        Payload = JsonSerializer.Serialize(e), OccurredAt = e.OccurredAt });
    public async Task CommitAsync(CancellationToken ct) => await SaveChangesAsync(ct);
}
```

**Mapping notes:** SQL Server `rowversion` is a concurrency token, not a date/time. The owned Money shares the Payment table; for future tracked edits of table-split entities, map the shared rowversion on every entity mapped to that table (including the owned type). The mapping above configures both tokens on the same column. The lab's principal operation inserts immutable posted records. EF Core complex types are an alternative for value semantics; validate constructor materialization and migrations when changing mapping. The journal FK enforces tenant-scoped payment linkage, but `Payment.JournalId` is not an FK in this design (avoids circular insert dependency). The reconciliation query below checks the backlink. SQL CHECK cannot enforce a sum over multiple rows; if other writers are allowed, enforce the journal invariant at their authoritative write boundary too. Account IDs are symbolic in this small lab; production requires an account registry and tenant-scoped referential and authorization checks.

### Lab G — Run the end-to-end example

`Bank.Lab/Program.cs`:

```csharp
using Bank.Application;
using Bank.Infrastructure;
using Microsoft.EntityFrameworkCore;

var cs = Environment.GetEnvironmentVariable("BANK_SQL")
    ?? throw new InvalidOperationException("Set BANK_SQL for the disposable lab");
var options = new DbContextOptionsBuilder<BankDb>().UseSqlServer(cs).Options;
var c = new PostCommand(Guid.Parse("10000000-0000-0000-0000-000000000001"),
    Guid.Parse("20000000-0000-0000-0000-000000000001"),
    Guid.Parse("30000000-0000-0000-0000-000000000001"),
    Guid.Parse("30000000-0000-0000-0000-000000000002"), 125m, "SGD");
await using (var db = new BankDb(options))
{
    await db.Database.EnsureCreatedAsync(); // disposable lab only, not production migrations
    var handler = new PostPayment(db, db, db, db, TimeProvider.System);
    Console.WriteLine(await handler.ExecuteAsync(c, CancellationToken.None));
}
await using (var db = new BankDb(options))
{
    var handler = new PostPayment(db, db, db, db, TimeProvider.System);
    Console.WriteLine(await handler.ExecuteAsync(c, CancellationToken.None));
}
```

Run `dotnet run --project Bank.Lab`. Expected: both receipts have identical journal ID; one payment, one journal, two posting rows and one outbox row. EnsureCreated does not migrate an existing schema: use a fresh disposable database after model changes. Production uses reviewed EF migrations or the organization's migration authority, not EnsureCreated. Verify the connection targets the intended lab before running.

```sql
USE BackendDddLab;
SELECT COUNT_BIG(*) AS Payments FROM bank.Payment;
SELECT COUNT_BIG(*) AS Journals FROM bank.Journal;
SELECT COUNT_BIG(*) AS Postings FROM bank.Posting;
SELECT COUNT_BIG(*) AS Events FROM integration.Outbox;
SELECT j.TenantId, j.Id, COUNT(p.LineNo) AS Lines,
       SUM(p.SignedAmount) AS Net
FROM bank.Journal j LEFT JOIN bank.Posting p
 ON p.TenantId=j.TenantId AND p.JournalId=j.Id
GROUP BY j.TenantId,j.Id
HAVING COUNT(p.LineNo)<>2 OR COALESCE(SUM(p.SignedAmount),0)<>0;
SELECT p.Id FROM bank.Payment p LEFT JOIN bank.Journal j
 ON j.TenantId=p.TenantId AND j.PaymentId=p.Id AND j.Id=p.JournalId
WHERE p.Status=2 AND j.Id IS NULL;
```

Expected last two queries return zero rows. Add reconciliation of exact accounts and amounts, not just net totals:

```sql
SELECT j.Id FROM bank.Journal j JOIN bank.Payment p
 ON p.TenantId=j.TenantId AND p.Id=j.PaymentId
WHERE j.Currency<>p.Currency OR NOT EXISTS (
 SELECT 1 FROM bank.Posting l WHERE l.TenantId=j.TenantId AND l.JournalId=j.Id
 AND l.LineNo=1 AND l.AccountId=p.DebitAccount AND l.SignedAmount=-p.Amount
) OR NOT EXISTS (
 SELECT 1 FROM bank.Posting l WHERE l.TenantId=j.TenantId AND l.JournalId=j.Id
 AND l.LineNo=2 AND l.AccountId=p.CreditAccount AND l.SignedAmount=p.Amount
);
```

### Lab H — Unit tests and fault injection

`Bank.Tests/DomainTests.cs`:

```csharp
using Bank.Domain;
using Xunit;

public class DomainTests
{
    static Payment NewPayment() => Payment.Accept(Guid.NewGuid(), Guid.NewGuid(),
        Guid.NewGuid(), Guid.NewGuid(), new Money(125m, "SGD"));
    [Fact] public void Money_has_value_equality() =>
        Assert.Equal(new Money(125m,"SGD"), new Money(125m,"SGD"));
    [Theory]
    [InlineData("0")]
    [InlineData("-1")]
    [InlineData("1.001")]
    public void Invalid_amount_rejected(string value) => Assert.Throws<ArgumentException>(() =>
        new Money(decimal.Parse(value, System.Globalization.CultureInfo.InvariantCulture),"SGD"));
    [Fact] public void Journal_balances()
    {
        var j = Journal.Create(NewPayment(), Guid.NewGuid());
        Assert.Equal(2, j.Postings.Count);
        Assert.Equal(0m, j.Postings.Sum(p => p.SignedAmount));
    }
    [Fact] public void Posting_twice_is_rejected()
    {
        var p = NewPayment();
        p.MarkPosted(Guid.NewGuid(), DateTimeOffset.UnixEpoch);
        Assert.Throws<InvalidOperationException>(() => p.MarkPosted(Guid.NewGuid(), DateTimeOffset.UnixEpoch));
    }
}
```

Run `dotnet test`. For integration fault injection, preinsert an outbox row with the same tenant/payment/type but a different event ID for a **new** command in a disposable database; execute the command, expect unique index failure, and confirm no payment/journal/lines for that command survived. Remove the intentionally orphaned row afterward. This tests atomic SaveChanges failure, not real network failure. For competing submissions, run two fresh contexts concurrently against a new common payment ID, reconcile any duplicate-key failure using a fresh context and verify one durable effect. Do not share a DbContext between threads. To simulate lost acknowledgement, discard the returned receipt after a committed command and execute the same command again.

### Lab I — Anti-corruption layer and published contract

```csharp
public enum RailOutcome { Confirmed, Rejected, Unknown }
public sealed record RailResponse(string Code, string Reference);
public static class RailAcl
{
    public static RailOutcome Translate(RailResponse r) => r.Code switch
    {
        "SETTLED" => RailOutcome.Confirmed,
        "FINAL_REJECT" => RailOutcome.Rejected,
        _ => RailOutcome.Unknown
    };
}
```

Codes are fictional. A real adapter validates origin, message authenticity, reference, currency and amount, and distinguishes rail acceptance from final settlement. Unknown codes must not cause release of reserved funds. Test known, unknown, duplicate, late and contradictory responses. Publish a versioned event schema with event ID, tenant, occurrence time, payment and journal identifiers; never serialize the domain object as the contract.

### Lab J — Architecture testing and cleanup

Check project references using `dotnet list Bank.Domain reference` and equivalent commands for other projects. Domain must not reference infrastructure, EF, HTTP or broker packages. Application may reference Domain; Infrastructure implements application ports. Enforce this in CI with project-graph checks and assembly dependency tests; reflection checks alone may miss unused project references.

After all exercises, disconnect lab sessions and remove the disposable database only after confirming name and server; never reuse a production database for these tests. Keep synthetic test evidence and generated migration scripts, not real account data.

## 06. Enterprise scenarios

### 6.1 Payment authorization and available funds

Do not infer spendable balance from the simplified journal lab. A production account or reservation aggregate owns available funds, holds, overdraft limits and expiry rules. For an internal transfer with strict immediate consistency, use a local transaction spanning the required account records and journal, acquire resources in a consistent order, and enforce an atomic conditional debit. For example, in a separate production-design schema:

```sql
-- Illustrative statement; AccountBalance is not part of the lab schema.
UPDATE bank.AccountBalance
SET AvailableAmount = AvailableAmount - @Amount
WHERE TenantId = @TenantId AND AccountId = @AccountId
  AND Currency = @Currency AND @Amount > 0
  AND AvailableAmount >= @Amount;
IF @@ROWCOUNT <> 1
    THROW 51001, 'Insufficient funds or invalid account', 1;
-- Complete credit, journal, idempotency receipt and outbox in the same transaction.
```

A single account aggregate cannot independently guarantee a cross-account journal balances. Document the accounting consistency boundary and choose a local atomic operation or a clearing-account workflow with explicit intermediate obligations. No cross-service call should hold database locks while awaiting a remote response.

### 6.2 External payment saga

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Reserved: reserve confirmed
    Reserved --> Submitted: durable rail command
    Submitted --> Settled: final confirmation
    Submitted --> Unknown: timeout
    Unknown --> Settled: reconciled success
    Unknown --> Rejected: confirmed failure
    Submitted --> Rejected: final rejection
    Rejected --> Released: release reservation
    Settled --> [*]
    Released --> [*]
```

The Payments context owns workflow state; Ledger owns reservations and journal facts; the rail ACL owns protocol translation. Persist the saga state and outgoing command together. Each participant handles stable operation IDs, payload mismatches and duplicate deliveries. Compensation is a fresh authorized business action, never a blind overwrite of an old balance. Unknown outcomes require inquiry and reconciliation before releasing funds or resubmitting.

### 6.3 Multi-tenancy and compliance

| Context | Owner | Isolation requirement | External contract |
|---|---|---|---|
| Payments | Payment operations | Tenant and account authorization | PaymentAccepted, PaymentSettled |
| Ledger | Accounting team | Tenant keys, append-only write contract | JournalPosted |
| Customers | Customer operations | PII access restrictions | CustomerReferenceChanged |
| Risk | Risk team | Restricted policy and decision records | RiskDecisionIssued |
| Reporting | Analytics team | Authorized derived views | Versioned facts |

A shared database can use schema-level ownership, explicit runtime permissions, composite foreign keys and RLS where appropriate. Database-per-tenant or regional deployment stamps may be needed for independent restore, residency or capacity. Do not share mutable domain objects between tenant contexts or trust a tenant ID supplied by an unverified client. Consider jurisdiction-specific retention, backups, telemetry and key custody; this guide is not a compliance determination.

### 6.4 Read-side projections

A payment list is not an aggregate. Use a parameterized query, no-tracking EF projection or purpose-built SQL view to return a DTO. Avoid hydrating every posting just to show status. A separate asynchronous read model must declare freshness and support replay, deduplication and reconciliation. Read-your-writes can be served by a committed command receipt or authoritative read rather than promising immediate projection freshness.

```csharp
// Infrastructure query example: authorized tenant has already been established.
var page = await db.Payments.AsNoTracking()
    .Where(p => p.TenantId == tenant)
    .OrderBy(p => p.Id).Take(100)
    .Select(p => new { p.Id, p.Status, p.Amount.Amount, p.Amount.Currency })
    .ToListAsync(ct);
```

Use a real business sort key plus a unique tie-breaker and keyset pagination for large lists. Do not treat random GUID order as chronology.

## 07. Performance, security and operations

### 7.1 Persistence and contention

Measure aggregate load size, query count, logical reads, lock duration and concurrency conflicts. Use indexes matching tenant-scoped lookups; avoid unbounded Include graphs and lazy-loading N+1 queries. For mutable aggregates, configure optimistic tokens and ensure every invariant-affecting child modification also updates the root token, or enforce a stronger database concurrency protocol. A root rowversion alone does not detect independent writes to child rows.

On a concurrency conflict, discard the failed unit of work, reload authoritative state, re-evaluate the command and retry only under a bounded policy. Business rejection is not transient. If using EF execution strategies and explicit transactions, execute the entire unit under the strategy and resolve ambiguous commits by durable identity. See SQL Server Guides 04 and 06.

### 7.2 Security

Use authentication at the edge and application authorization per use case; enforce tenant restrictions again at the data boundary. Grant runtime identities only necessary operations. Keep deployment credentials separate. Restrict ledger modification and outbox payload access. Use TLS, managed secrets, encryption at rest and independent audit controls as required. Do not log sensitive customer details or full event payloads. An aggregate's encapsulation is a correctness device, not a permission system.

### 7.3 Observability and recovery

| Signal | Meaning | Action |
|---|---|---|
| Domain rejection rate by reason | Policy outcome or invalid input | Distinguish legitimate business rejects from defects |
| Concurrency conflict rate | Hot consistency boundary | Inspect aggregate size and transaction duration |
| Duplicate request rate | Retries or client behavior | Verify durable receipt matching |
| Oldest unpublished event age | Integration delay | Diagnose relay/broker, recover backlog |
| Unknown rail outcome age | Financial uncertainty | Escalate reconciliation |
| Unbalanced journal count | Integrity violation | Stop affected posting path and investigate |
| Projection freshness | Read-model delay | Alert against business freshness objective |

Use correlation IDs and stable business IDs in restricted traces; avoid high-cardinality metric labels such as payment IDs. Preserve audit history independently of diagnostic retention. Query Store and SQL wait/lock diagnostics complement application tracing. Validate recovery using exact posting identities, external rail references and outbox/inbox checkpoints, not only database availability. Integrate compatible schema evolution and restore testing with the SQL Server handbook.

### 7.4 Capacity example

At an illustrative average 100 postings commands/s, two lines and one event per command imply 8.64 million commands, 17.28 million lines and 8.64 million outbox rows per day. Actual storage depends on row size, indexes, logs, compression, retention and replicas. Measure peak workload and skew; a hot account can limit throughput despite abundant global compute. Partition historical journals only after evaluating uniqueness, retention and switching constraints. Retain deduplication records for the full replay horizon, or establish a durable alternative.

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred alternative |
|---|---|---|
| Database schema defines domain language | Technical vocabulary replaces business meaning | Workshops and executable examples |
| Universal enterprise Customer entity | Cross-context coupling | Context-specific models and identifiers |
| One bounded context per table | Fragmented business invariants | Capability-oriented boundaries |
| One microservice per aggregate | Excessive network dependencies | Extract based on ownership and runtime needs |
| Giant aggregate | Hot locks and large loads | Smaller consistency boundaries |
| Public mutable collections | Invariant bypass | Root-controlled methods |
| Public setters everywhere | Invalid states | Valid construction and behavior |
| Entity equality solely by all fields | Identity changes with state | Stable identity semantics |
| Money stored as double | Rounding errors | Decimal and currency rules |
| Currency omitted | Invalid cross-currency arithmetic | Explicit currency and FX policy |
| Generic repository for every table | Leaks persistence details | Aggregate-specific write ports |
| Domain depends on DbContext | Framework coupling | Inward dependency direction |
| Domain performs HTTP calls | Nondeterministic rules | Application orchestration and adapters |
| Every operation gets a factory | Ceremony | Named construction where useful |
| Specification assumed SQL-translatable | Runtime errors or semantic drift | Separate expressions and test translation |
| Publish before commit | Ghost events | Transactional outbox |
| Exactly-once delivery assumed | Duplicate side effects | Transactional inbox/idempotency |
| Retry with new request ID | Duplicate debit | Stable operation ID |
| Ignore payload mismatch | Incorrect idempotent receipt | Compare canonical request payload |
| Treat timeout as rejection | Double settlement or premature release | Unknown state and inquiry |
| Direct child edits | Aggregate invariant bypass | Root-owned mutation and concurrency |
| Root rowversion assumed universal | Missed child conflicts | Update root or stronger protocol |
| SQL CHECK assumed cross-row | Unbalanced journal | Atomic write contract and reconciliation |
| EF InMemory proves SQL correctness | False confidence | Real SQL Server integration tests |
| Domain events equal event sourcing | Unjustified architecture | Choose persistence independently |
| Shared kernel grows unrestricted | Lockstep changes | Narrow versioned shared concepts |
| Serialize domain entity externally | Contract instability and leaks | Explicit integration DTO |
| Force DDD on simple CRUD | Unnecessary complexity | Transaction script where appropriate |

## 09. Testing and validation

Use a layered strategy: pure domain tests establish rules; application tests verify orchestration using fakes; real SQL Server integration tests establish mapping, transaction and constraint behavior; contract tests establish cross-context semantics; concurrency and recovery drills validate production assumptions. EF InMemory and SQLite cannot establish SQL Server-specific behavior.

| Test | Expected evidence |
|---|---|
| Money equality | Equal amount/currency compare equal |
| Invalid money | Zero, negative, excessive precision rejected |
| Boundary precision | Largest supported magnitude persists exactly |
| Distinct accounts | Self-transfer rejected |
| Empty identifiers | Rejected on creation |
| Journal balance | Two opposite lines with exact values |
| Posting lifecycle | Repeated transition rejected |
| Private collection | External mutation unavailable |
| Fee rounding | Explicit midpoint policy |
| Persistence roundtrip | Money and state hydrate correctly |
| Journal child mapping | Backing collection populated |
| Sequential replay | Same durable receipt, no extra effects |
| Payload mismatch | Rejected with no mutation |
| Concurrent replay | One durable journal and event |
| Fault before commit | No persisted partial state |
| Lost commit response | Fresh lookup returns committed result |
| Tenant-scoped key | Same payment ID can exist in separate tenants |
| Tenant authorization | Unauthorized read/write denied in deployed API |
| Unique journal linkage | Second journal for same payment rejected |
| SQL check constraint | Invalid sign/state rejected as configured |
| Rowversion conflict | Mutable extension detects conflicting updates |
| ACL unknown status | Unknown remains unresolved |
| Event schema compatibility | Old consumer handles compatible extension |
| Relay duplicate | Consumer applies one local effect |
| Financial reconciliation | No missing, duplicate or unmatched lines |
| Dependency checks | No outward dependency from domain |
| Load test | Latency, throughput and conflict rates within agreed targets |
| Restore and replay | Recovered state reconciles to authoritative records |

### Benchmark worksheet

Record environment, exact versions, schema, data volume, tenant skew, command mix, warm-up, run length, concurrency, failures and recovery state. Compare a transaction script and rich model on equivalent behavior, not just method-call microbenchmarks.

| Metric | Baseline | Candidate | Acceptance |
|---|---|---|---|
| p95 command latency | TBD | TBD | Agreed SLO |
| Sustained throughput | TBD | TBD | Peak plus headroom |
| SQL logical reads/command | TBD | TBD | No unexplained regression |
| Conflict/retry rate | TBD | TBD | Within retry budget |
| Financial invariant violations | TBD | TBD | Zero |
| Duplicate financial effects | TBD | TBD | Zero |
| Outbox age | TBD | TBD | Agreed freshness |

No measured results are claimed. Run tests against isolated SQL Server with representative data. Record actual execution plans and SQL errors; do not silently substitute an in-memory provider.

## 10. Production readiness checklist

- [ ] Core, supporting and generic subdomains agreed with business owners.
- [ ] Ubiquitous language documented with examples and disputed terms resolved.
- [ ] Context map identifies contract owners and relationship patterns.
- [ ] Aggregate boundaries follow immediate consistency requirements.
- [ ] Aggregate size and concurrency assessed with realistic workloads.
- [ ] Domain dependencies checked in CI.
- [ ] Value objects enforce currency, precision and valid construction.
- [ ] State transitions and rejection contracts tested.
- [ ] Accounting policy and posting invariants reviewed by domain experts.
- [ ] Account registry, available-funds and authorization controls implemented.
- [ ] Tenant isolation verified at API and persistence boundaries.
- [ ] Runtime roles cannot bypass authoritative write paths.
- [ ] EF mappings, migrations and SQL constraints integration-tested.
- [ ] Concurrency strategy covers root and child mutations.
- [ ] Transaction ownership and failure recovery documented.
- [ ] Stable idempotency keys and payload mismatch handling tested.
- [ ] Outbox and business state commit atomically.
- [ ] Consumers deduplicate and handle ordering gaps.
- [ ] Unknown external outcomes enter reconciliation.
- [ ] Integration schemas versioned and compatibility tested.
- [ ] Sensitive data excluded from unnecessary messages and telemetry.
- [ ] Performance budgets, SLOs and alert ownership approved.
- [ ] Recovery, backup and replay drills completed.
- [ ] Schema expansion and contraction rehearsed.
- [ ] Data residency and retention controls reviewed.
- [ ] Reconciliation queries and incident runbooks operational.
- [ ] Evidence, owner and sign-off recorded for each gate.

## 11. Architecture Decision Record

### ADR-BE-002 — Domain modeling and consistency boundaries

**Status:** Proposed, not an organizational approval.  
**Context:** A multi-tenant banking platform needs reliable payments and accounting while keeping integration and reporting independently evolvable.  
**Decision:** Adopt strategic DDD for capability ownership and tactical DDD for complex payment and ledger behavior. Keep accounting invariants in a local authoritative SQL Server transaction. Use rich roots, explicit money values, tenant-scoped keys, aggregate-oriented write ports and EF Core mappings. Publish integration facts via a transactional outbox. Keep simple CRUD contexts simple. Begin with a modular monolith; extract services only for measured ownership, scaling or isolation requirements.

**Alternatives:** Transaction scripts throughout (simpler initially, risks dispersed rules); microservices from day one (independent deployment, distributed consistency cost); event sourcing throughout (full replay model, additional evolution and operational cost).

**Consequences:** More explicit modeling and tests; some mapping complexity; local consistency for critical financial operations; independent integration contracts; no automatic guarantee of tenant authorization, accounting correctness or operational resilience without the controls in Sections 07–10.

**Revisit when:** measured contention exceeds budget, context ownership changes, independent deployment becomes necessary, or regulatory/residency requirements change. Do not split an invariant across services without a reviewed workflow and recovery contract.

### Reusable ADR template

```markdown
# ADR-ID — Title
Status / Date / Owner / Reviewers:
Context and business invariants:
Bounded contexts and data owners:
Options and evaluation criteria:
Decision and rationale:
Consistency and transaction boundaries:
Contracts, security and failure modes:
Consequences and migration plan:
Test evidence and acceptance criteria:
Rollback / roll-forward plan:
Revisit triggers:
```

## 12. Official references and further reading

Microsoft guidance (strategic/tactical DDD sources may use older sample code; this guide adapts concepts to .NET 10 rather than treating those samples as current package instructions):

1. [Domain analysis](https://learn.microsoft.com/en-us/azure/architecture/microservices/model/domain-analysis)
2. [Tactical DDD](https://learn.microsoft.com/en-us/azure/architecture/microservices/model/tactical-ddd)
3. [Microservice boundaries](https://learn.microsoft.com/en-us/azure/architecture/microservices/model/microservice-boundaries)
4. [DDD-oriented microservice](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/ddd-oriented-microservice)
5. [Domain model design](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/microservice-domain-model)
6. [Implement domain model](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/net-core-microservice-domain-model)
7. [Application layer design](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/microservice-application-layer-web-api-design)
8. [Infrastructure persistence design](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/infrastructure-persistence-layer-design)
9. [Domain events](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/domain-events-design-implementation)
10. [Microservices architecture style](https://learn.microsoft.com/en-us/azure/architecture/guide/architecture-styles/microservices)
11. [EF Core 10 features](https://learn.microsoft.com/en-us/ef/core/what-is-new/ef-core-10.0/whatsnew)
12. [Backing fields](https://learn.microsoft.com/en-us/ef/core/modeling/backing-field)
13. [Concurrency conflicts](https://learn.microsoft.com/en-us/ef/core/modeling/concurrency)
14. [Transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
15. [Owned entity types](https://learn.microsoft.com/en-us/ef/core/modeling/owned-entities)
16. [Table splitting](https://learn.microsoft.com/en-us/ef/core/modeling/table-splitting)
17. [Connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
18. [Testing EF Core](https://learn.microsoft.com/en-us/ef/core/testing/)
19. [SQL Server provider](https://learn.microsoft.com/en-us/ef/core/providers/sql-server/)
20. [Migrations overview](https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/)
21. [Compensating transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction)
22. [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)

References 1–14 were located during research; remaining links are official further-reading pointers not individually opened in this session. Context mapping terminology is also informed by established DDD literature (Eric Evans, *Domain-Driven Design*, and Vaughn Vernon, *Implementing Domain-Driven Design*).

**Handbook connections:** Guide 01 (architecture); SQL Server Guides 04 (concurrency), 05 (data modeling), 06 (error handling), 07 (security), 10 (integration), 11 (observability), 12 (DevOps), 13 (HA/DR), and 14 (enterprise architecture).

**Validation limits:** no live SQL Server or .NET SDK was available for execution. C#, T-SQL and Mermaid are illustrative runnable-design material requiring build, execution and rendering checks. The lab intentionally omits a real account registry, balance/overdraft management, authentication, broker implementation and settlement. No production financial or regulatory guarantees are claimed. Next guide: SOLID & Software Design Principles.
