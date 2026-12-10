# Backend Engineering Handbook — Guide 20
# Enterprise Backend Reference Architecture Decision Guide

**Phase 02 capstone | ADR-BE-020 | 2026-12-08 | Proposed, not production approved**

Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, Dapper, Microsoft.Data.SqlClient, SQL Server 2022 compatibility 160, Redis, HybridCache, OpenTelemetry. Use supported patch versions, lock dependencies and pin container digests for a real release. This is a Markdown reference implementation and laboratory manual, not an installed banking platform. The integrated core models internal SGD book transfers with approval; external settlement, full general ledger, fraud engines, durable broker delivery and production infrastructure are extension designs with explicit acceptance criteria. No jurisdictional or regulatory compliance is implied.

## 01. Core principles and mental models

### 1.1 Decision hierarchy

Start with business obligations, not frameworks. Identify the authority for each fact, the consistency boundary, the identity allowed to change it, its durable evidence and the recovery procedure. Choose the simplest deployment topology that meets those constraints. A module is an ownership boundary; a service is a runtime/deployment boundary. They are not synonyms. A modular monolith can have several workers and independently scaled hosts while retaining one codebase and a controlled relational transaction boundary. A distributed monolith can have many services but require lockstep releases.

| Principle | Consequence in the reference bank | Evidence |
|---|---|---|
| Financial integrity first | Every posted transfer has two signed legs matching its instruction | Independent reconciliation |
| Explicit authority | Ledger owns balances; a projection never authorizes funds | Dependency and concurrency tests |
| Complete mediation | Authorize actor, tenant, resource and operation | Negative authorization tests |
| Segregation of duties | Maker cannot check own instruction | Transactional check and audit |
| Idempotency | Stable request identity scoped to actor and tenant | Concurrent replay test |
| Local atomicity | Instruction status, balance, postings and outbox commit together | Fault injection |
| Durable obligations | Jobs, external submissions and unknown outcomes persist | Restart test |
| Bounded execution | Bound admission, fan-out, queues and retries | Saturation benchmark |
| Explicit freshness | Statements and dashboards declare their source version | Lag test |
| Evolutionary design | Extract only where ownership and evidence justify it | ADR and migration gate |

### 1.2 Financial vocabulary and invariants

An instruction expresses intent; an approval authorizes a specific immutable instruction; a posting records an accounting movement; settlement is discharge of an obligation and may require an external institution. An internal book transfer is not evidence of external settlement. Available funds differ from booked balances when holds, credit lines or pending debits exist. In this lab there are no holds, fees, overdrafts or FX; available funds equal the booked balance. Amounts are positive integer SGD minor units (100 cents = SGD 1), with a deliberately bounded range. Full accounting must define debit/credit conventions per account type, chart of accounts, clearing and suspense, effective dates, reversals and reconciliation. Signed movements here are a simplified subledger, not a replacement for a general ledger.

For a transfer of amount A from account X to Y: delta(X) = -A; delta(Y) = +A; sum(delta) = 0; each balance equals opening balance plus signed movements. A correct global total is necessary but not sufficient: a transfer of 100 instead of 125 also balances. Check amount, currency, identities, signs, exact leg count and authorized request. Duplicate delivery must not duplicate effects. Rejection is distinct from unknown outcome. No system may declare an external payment failed just because its response timed out.

### 1.3 Architectural vocabulary

Clean Architecture points dependencies toward use cases/domain; Onion Architecture organizes rings around the domain; Hexagonal Architecture expresses ports and adapters; Vertical Slice Architecture groups behavior by use case rather than technical folder alone. These are compatible dimensions, not four mandatory frameworks. DDD strategic design separates language and ownership; tactical design uses aggregates, value objects, policies and domain events where useful. SOLID guides change isolation, not mandatory interface proliferation. CQRS separates read and write models, without requiring separate databases. Event Sourcing makes the event stream authoritative; an outbox or accounting journal alone is not Event Sourcing.

## 02. Architecture and internal mechanisms

### 2.1 Context map and trust boundaries

```mermaid
flowchart LR
    C[Customer or employee] --> GW[Gateway / TLS / admission]
    ID[Entra ID] --> GW
    GW --> API[Bank API]
    API --> IAM[Entitlement module]
    API --> PAY[Payments module]
    PAY --> LED[Ledger module]
    PAY --> RISK[Risk policy port]
    LED --> DB[(SQL authoritative state)]
    PAY --> DB
    DB --> O[Durable outbox]
    O --> W[Worker / relay]
    W --> Q[Broker or local delivery]
    Q --> READ[Reporting projections]
    Q --> SET[Settlement workflow]
    SET --> RAIL[External rail adapter]
    READ --> CACHE[(Redis derived cache)]
    API --> READ
    KV[Key Vault] --> API
    KV --> W
    API --> OT[OpenTelemetry]
    W --> OT
    DB --> REC[Reconciliation]
    SET --> REC
```

| Context | Owns | Must not own | Integration |
|---|---|---|---|
| Identity & entitlement | Actor mapping, tenant membership, resource grants | Credentials of external IdP | Trusted identity, membership query |
| Customer | Customer profile, consent, PII references | Ledger balances | Minimal versioned customer reference |
| Payments | Immutable instruction, approval lifecycle | External rail implementation | Submit, approve, status |
| Ledger | Accounts, signed postings, balances, receipt of posting | UI representations | Atomic posting port |
| Risk | Screening decisions, policy version and evidence | Account debits | Decision reference and expiry |
| Settlement | Rail reference, attempts, confirmations, unresolved obligations | Direct mutation of ledger tables | Durable commands/events |
| Reporting | Derived views and checkpoints | Write authorization | Integration events |
| Operations | Job leases, health, run records | Business decisions | Operational ports |
| Reconciliation | Independent expectations, exceptions, closure evidence | Silent balance repair | Read authority and approved corrective commands |

In the capstone the Payments and Ledger command path form one ACID consistency boundary even though they have separate conceptual responsibilities. The single procedure is their explicit shared kernel integration seam. All direct writes are owned by that seam. Do not extract Ledger and preserve a cross-service SQL transaction through a shared table; redefine the contract around reservations/authoritative posting first. Risk and external settlement are modeled extensions, not implemented checks in the core. Module names are not proof of independent transactional ownership.

### 2.2 Dependency model

```mermaid
flowchart TD
    HOST[API / Worker composition roots] --> INF[Infrastructure adapters]
    HOST --> APP[Application slices]
    INF --> APP
    APP --> DOM[Domain policies and aggregates]
    INF --> SQL[(SQL Server)]
    INF --> R[(Redis)]
    INF --> B[Broker / rail]
    APP --> C[Contracts]
    INF --> C
```

Reference direction is compile-time direction; runtime calls follow ports in the opposite direction where appropriate. Domain may reference the BCL but no ASP.NET Core, EF Core, Dapper, Redis or cloud SDK. Application defines ports, orchestrates use cases, and expresses Result outcomes. Infrastructure implements ports with provider-specific translation. Host owns DI registration and protocol mapping. Keep contracts stable and avoid a universal shared DTO assembly containing internal entities. Use scoped request services where needed, singleton stateless/thread-safe components, and factory-created EF contexts for background jobs. Never inject scoped context into singleton workers. Avoid Service Locator except explicit scope resolution at host boundary.

### 2.3 Payment lifecycle

```mermaid
stateDiagram-v2
    [*] --> PendingApproval: submit
    PendingApproval --> Posted: authorized approval and local commit
    PendingApproval --> Rejected: explicit policy decision (extension)
    PendingApproval --> Cancelled: authorized cancellation (extension)
    Posted --> [*]
```

Core lab implements only PendingApproval and Posted; rejected approval attempts leave a pending instruction, not a terminal rejection. No editing after submission. A replacement instruction requires a new identity and explicit cancellation workflow in production. An approval identifies an instruction and its expected version; the transaction rechecks current membership, different checker, amount, account existence and funds. Posted receipt is returned for an exact authorized replay. No retry bypasses authorization.

```mermaid
sequenceDiagram
    participant M as Maker
    participant A as API
    participant S as SQL Server
    participant C as Checker
    participant W as Worker
    M->>A: POST instruction with stable request key
    A->>S: Submit (trusted tenant and actor)
    S-->>A: Durable pending instruction
    A-->>M: 201 or replay 200
    C->>A: Approve with expected version
    A->>S: Approve and post atomically
    Note over S: Lock membership, instruction, accounts; commit postings and outbox
    S-->>A: Committed receipt
    A-->>C: 200
    W->>S: Claim outbox by lease
    W->>S: Apply local projection and acknowledge
```

### 2.4 External settlement Saga (extension)

```mermaid
stateDiagram-v2
    [*] --> AwaitingReservation
    AwaitingReservation --> Reserved: local reservation committed
    Reserved --> SubmissionPending: durable rail command
    SubmissionPending --> Unknown: timeout or lost acknowledgement
    SubmissionPending --> Confirmed: definitive confirmation
    SubmissionPending --> Declined: definitive rejection
    Unknown --> Confirmed: authoritative status
    Unknown --> Declined: authoritative status
    Confirmed --> Captured: capture committed
    Declined --> Released: reservation release committed
    Captured --> Reconciled: rail and ledger match
    Released --> Reconciled: release verified
```

Do not reuse the internal transfer procedure as a reservation engine. A separate model must add hold identities, available/booked balances, clearing account, rail request identity, immutable amount and beneficiary, durable Saga version and transition constraints. A timeout is unknown; retain hold and query the original rail reference. Do not release merely on transport failure. Capture or release is itself idempotent and locally atomic with Saga progress/outbox. If the external rail cannot deduplicate or provide authoritative status, automatic resubmission is prohibited; route to controlled investigation. Compensation is a new authorized journal, never deleting history. Each Saga step has a deadline, retry classification, owner, evidence and escalation path. Orchestrate rather than hiding money-moving decisions in asynchronous event chains. Choreography is appropriate for independent notifications; orchestration provides explicit control for complex financial obligations.

### 2.5 Events, projections and versioning

Domain event = internal business fact. Integration event = public bounded context contract, produced only with committed state. Use stable event ID, event type, schema version, tenant, aggregate ID/version, occurred UTC, causation and correlation references; never send credentials or unneeded PII. JSON versioning and compatible additive fields; use explicit upcasters for old event types. Event Sourcing is selective where replay/history are authoritative: expected stream version, deterministic reducers, immutable history and disposable versioned snapshots. The core uses state-based persistence plus journal and outbox. See Guide 10 for event-store implementation. CQRS projections are rebuildable using retained authoritative history or a consistent snapshot plus a change watermark; do not treat an identity column allocation sequence as commit order. Per-aggregate version or partition-specific contiguous checkpoint is required when ordering matters. Outbox publication at least once: claim, publish, mark; crash after publish produces duplicates; inbox plus business effect in one destination transaction. Do not claim exactly-once delivery. In the core local projector the source/destination share SQL, so consume and mark are a single transaction; remote broker variant requires two independent transactions and acknowledgement after destination commit.

### 2.6 Security and operational topology

Entra ID supplies validated access tokens; map `(tid, oid)` from a single trusted issuer to internal actor and business tenant; do not equate directory tenant with customer tenant. OAuth authorization code with PKCE for interactive clients, workload identity for machine calls. Require correct audience, issuer, signature and lifetime, delegated scope and resource entitlement. Separate application roles for non-user operations. Managed identity connects supported Azure SQL, Key Vault and service bus; managed identity is not available for arbitrary local SQL Server. Local development uses restricted SQL credentials stored outside source. TLS, private networking, least privilege, separate API/worker/diagnostic/migration identities, no production database owner for runtime. Protected audit records for successful approvals and separate denied-attempt telemetry; no raw token or PII. RLS can be added with tested pooled-session context hygiene; global query filters alone do not provide a security boundary. Redis caches only authorized immutable views; versioned keys include tenant, schema and representation. Short local TTL does not prove freshness; remote L1 invalidation is not instantaneous [R08].

```mermaid
flowchart TD
    EDGE[Gateway] --> A1[API replica]
    EDGE --> A2[API replica]
    A1 --> DB[(SQL primary / HA)]
    A2 --> DB
    A1 --> R[(Redis)]
    A2 --> R
    W1[Worker replica] --> DB
    W2[Worker replica] --> DB
    DB --> BK[Encrypted backups / restore tests]
    A1 --> OT[OTLP Collector]
    A2 --> OT
    W1 --> OT
    W2 --> OT
    OT --> MON[Azure Monitor or observability stack]
```

## 03. Capability comparison matrices

| Decision | Modular monolith | Microservices | Default / trigger |
|---|---|---|---|
| Deployment | Coordinated artifact | Independent service release | Monolith until independent release value proven |
| Data | Explicit schemas and local transactions | Independent ownership, no cross-service writes | Extract at stable ownership boundary |
| Failure | Shared process blast radius | Network/partial failures | Split for measured isolation need |
| Scaling | Scale host roles | Scale each service | Split expensive isolated workloads first |
| Consistency | Local ACID where required | Saga and eventual consistency | Preserve ledger consistency in one owner |
| Operations | Fewer moving parts | Discovery, broker, tracing, on-call per service | Require platform maturity |

| Pattern | Select when | Reject when |
|---|---|---|
| Layered | Simple CRUD / clear tiers | Business logic spreads into generic service layers |
| Clean / Onion | Core must survive provider change | Ceremony exceeds actual domain complexity |
| Hexagonal | Multiple external adapters or important test seams | Interface mirrors every class without purpose |
| Vertical slice | Feature change locality | Duplicated invariants diverge |
| EF Core | Change tracking and relational model productivity | Hot path needs specialized SQL |
| Dapper | Explicit query/procedure contracts | Uncontrolled ad hoc dynamic SQL |
| CQRS | Write invariants and query shapes differ | Unnecessary second store for CRUD |
| Event Sourcing | Complete business fact history is authoritative | Mere notification or audit is enough |
| MediatR | Multiple slices share pipeline concerns | Dispatcher obscures simple direct calls |
| SQL outbox | Local state and event must commit together | Best-effort disposable notification sufficient |
| HybridCache | Reusable bounded-stale derived data | Authorization, funds, executable quote |
| BackgroundService | Host-owned polling / workers | In-memory timer used as obligation store |
| Saga | Cross-owner durable workflow | Local ACID can solve it simply |

| Consistency mechanism | Guarantee scope | Failure handling |
|---|---|---|
| SQL unique key | One identity in DB | Replay exact canonical instruction or conflict |
| Conditional update | Atomic predicate and mutation | Reject insufficient funds |
| Rowversion | Detect changed row | Reload and reevaluate |
| Lease + fencing | Current job owner at resource | Reject expired or stale owner |
| Inbox | One local effect per event ID | Acknowledge duplicate without effect |
| Projection checkpoint | Processed ordered prefix | Stop on gap, replay retained source |
| Idempotent rail contract | Provider-defined reference scope | Verify unknown outcome |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[New capability] --> B{Independent business owner?}
    B -- No --> C[Existing module / vertical slice]
    B -- Yes --> D[New bounded context module]
    D --> E{Independent scaling or release value proven?}
    E -- No --> F[Keep in modular monolith]
    E -- Yes --> G{Contracts, data ownership and operations ready?}
    G -- No --> F
    G -- Yes --> H{Cross-boundary atomic invariant?}
    H -- Yes --> I[Redesign consistency boundary first]
    H -- No --> J[Extract with measured rollout]
```

```mermaid
flowchart TD
    A[Financial command] --> B{Authenticated and authorized?}
    B -- No --> C[Deny]
    B -- Yes --> D{Valid canonical input?}
    D -- No --> E[Validation result]
    D -- Yes --> F{Local atomic authority?}
    F -- Yes --> G[Short ACID transaction + receipt + outbox]
    F -- No --> H[Durable Saga and idempotent steps]
    G --> I{Outcome known?}
    H --> I
    I -- Yes --> J[Return confirmed outcome]
    I -- No --> K[Verify receipt or original provider reference]
```

Selection worksheet: identify affected owners, invariant, failure window, legal retention, SLO, peak and recovery volume, consistency tolerance, authorization policy, telemetry evidence, operational owner, alternatives and reversibility. Reject designs that cannot explain the outcome after a crash at every durable transition. Prefer direct EF projected queries for simple reads; add Dapper SQL when plan evidence or contract requires it. Prefer local communication until failure isolation or deployment independence justifies a network. Choose cache only after measuring repeated read value; never cache a positive authorization decision beyond its approved revocation policy. Choose retry only if outcome and replay safety are understood.

## 05. Practical implementation examples and laboratories

### Lab A — Solution architecture and environment

Use an isolated disposable SQL Server and Redis, no production network/data. The full target repository structure below distinguishes implemented core from extension modules. All code blocks specify placement; assemble them into files. This Markdown does not include a separately built repository. The core uses three projects for Domain/Application/Infrastructure boundaries plus API and tests; worker host can be split after the integrated exercise. Production setup requires actual Entra registration and approved identity mapping. For a local SQL-only experiment, run scripts with fixture actor IDs; do not expose a mock-auth API on a network.

```text
Bank.Capstone/
  Bank.sln
  Directory.Build.props
  Directory.Packages.props             # approved locked versions
  src/
    Bank.Domain/                       # Lab B: Money / Instruction / Rules
    Bank.Application/                  # Lab B: ports / use cases / Result
    Bank.Infrastructure/               # Labs D-F: SQL / EF / Redis / projector
    Bank.Api/                          # Lab D: composition root, endpoints
    Bank.Worker/                       # target separate host of projector
    Bank.Contracts/                    # target versioned integration contracts
    Modules/
      Customer/ Risk/ Settlement/      # extension modules, not built here
      Reporting/ Reconciliation/      # projection and reconciliation seams
  tests/
    Bank.Tests/                        # unit, architecture, real-provider tests
    Bank.ContractTests/                # target consumer contracts
    Bank.Load/                         # k6 scripts
  db/
    001-core.sql                       # Lab C
    002-projector.sql                  # Lab E
    reconcile.sql                     # Lab H
    migrations/                       # reviewed versioned scripts
  deploy/
    Dockerfile
    compose.yaml
    otel-collector.yaml
  docs/adr/ runbooks/ evidence/
```

Use explicit references rather than making every project reference every other project:

```bash
mkdir Bank.Capstone && cd Bank.Capstone
dotnet new sln -n Bank
for p in Domain Application Infrastructure; do
  dotnet new classlib -n Bank.$p -o src/Bank.$p -f net10.0
done
dotnet new web -n Bank.Api -o src/Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -o tests/Bank.Tests -f net10.0
dotnet sln add src/Bank.*/*.csproj tests/Bank.Tests/*.csproj
dotnet add src/Bank.Application reference src/Bank.Domain
dotnet add src/Bank.Infrastructure reference src/Bank.Application
dotnet add src/Bank.Api reference src/Bank.Application src/Bank.Infrastructure
dotnet add tests/Bank.Tests reference src/Bank.Api
# Install approved compatible versions (10.0.x for Microsoft EF / ASP.NET packages).
# Replace placeholders with exact supported patch versions in your environment.
dotnet add src/Bank.Infrastructure package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add src/Bank.Infrastructure package Microsoft.Extensions.Caching.Hybrid --version '10.0.*'
dotnet add src/Bank.Infrastructure package Dapper
dotnet add src/Bank.Api package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add src/Bank.Api package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.0.*'
dotnet add src/Bank.Api package OpenTelemetry.Extensions.Hosting
dotnet add src/Bank.Api package OpenTelemetry.Instrumentation.AspNetCore
dotnet add src/Bank.Api package OpenTelemetry.Instrumentation.Http
dotnet add src/Bank.Api package OpenTelemetry.Exporter.OpenTelemetryProtocol
dotnet add tests/Bank.Tests package Testcontainers.MsSql
dotnet add tests/Bank.Tests package Microsoft.AspNetCore.Mvc.Testing --version '10.0.*'
```

Floating versions above are discovery conveniences, not production manifests: resolve, inspect compatibility/licensing, replace with exact versions and commit lock files. Dapper is optional for EF-only read slices but used below for stored procedures. Enable nullable, analyzers, deterministic compilation and C# 14 in Directory.Build.props. For SQL Server use a supported Linux image on supported architecture, strong disposable password supplied via environment, Developer edition only in nonproduction. Redis bind locally and use ACL/TLS in shared environments. SQL local certificate bypass is lab-only.

```yaml
# deploy/compose.yaml (local development only)
services:
  sql:
    image: mcr.microsoft.com/mssql/server:2022-latest
    environment:
      ACCEPT_EULA: 'Y'
      MSSQL_PID: Developer
      MSSQL_SA_PASSWORD: ${LAB_SQL_PASSWORD:?set disposable password}
    ports: ['127.0.0.1:14333:1433']
  redis:
    image: redis:7-alpine
    ports: ['127.0.0.1:16379:6379']
```

Wait for SQL readiness using a real connection, not fixed sleep. Use `sqlcmd -S localhost,14333 -U sa -C -i db/001-core.sql` with password from secure local environment; `-C` accepts local development certificate only. Execute subsequent scripts with `-d BankCapstone`. Don't mount real secrets into images. SQL scripts below create the fresh fixture; rerun against a fresh database, not existing production data.

### Lab B — Domain and application slices

The intrinsic instruction rule is pure and reusable. Trusted Actor is constructed only after token validation and internal membership mapping. The command port owns database transaction semantics; application does not begin a second transaction. Expected business failures are typed results, unexpected technical failures propagate to boundary. In SQL lab business rejections use reserved error numbers translated by adapter. No generic catch converts outages into declined payments.

```csharp
// Bank.Domain/Instruction.cs
namespace Bank.Domain;
public sealed record Instruction(int SourceId, int DestinationId, long AmountMinor)
{
    public bool IsValid => SourceId > 0 && DestinationId > 0 &&
        SourceId != DestinationId && AmountMinor is > 0 and <= 150_000;
}
public static class FundsPolicy
{
    public static bool CanDebit(long available, long amount) =>
        amount > 0 && available >= amount;
}
```

```csharp
// Bank.Application/Payments.cs
using Bank.Domain;
namespace Bank.Application;
public sealed record Actor(int TenantId, Guid Id);
public sealed record PaymentView(Guid PaymentId, int SourceId, int DestinationId,
    long AmountMinor, int State, long Version, bool Replay);
public sealed record Failure(string Code, int Status);
public sealed record Result<T>(T? Value, Failure? Error) where T : class
{
    public static Result<T> Ok(T v) => new(v, null);
    public static Result<T> Fail(string code, int status) => new(null, new(code,status));
}
public interface IPaymentStore
{
    Task<Result<PaymentView>> Submit(Actor actor, Guid request, Instruction input, CancellationToken ct);
    Task<Result<PaymentView>> Approve(Actor actor, Guid payment, long version, CancellationToken ct);
    Task<PaymentView?> Read(Actor actor, Guid payment, CancellationToken ct);
}
public sealed class PaymentUseCases(IPaymentStore store)
{
    public Task<Result<PaymentView>> Submit(Actor a, Guid key, Instruction i, CancellationToken ct) =>
        key == Guid.Empty || !i.IsValid
        ? Task.FromResult(Result<PaymentView>.Fail("request.invalid", 400))
        : store.Submit(a,key,i,ct);
    public Task<Result<PaymentView>> Approve(Actor a, Guid id, long version, CancellationToken ct) =>
        id == Guid.Empty || version <= 0
        ? Task.FromResult(Result<PaymentView>.Fail("request.invalid",400))
        : store.Approve(a,id,version,ct);
}
```

A record DTO is not necessarily a rich aggregate. This design deliberately uses a transaction script for tightly coupled monetary invariants and a pure domain policy for intrinsic validation. More complex payment state can use an encapsulated aggregate and explicit expected version. SOLID: store port is an owned dependency inversion seam; narrow use cases avoid a generic CRUD repository; composition root owns adapters. Use direct dispatch initially; optional MediatR adapter delegates to the same use cases. Validation behavior calls validators asynchronously; authorization before resource-dependent validation; transaction behavior excluded for procedure-owned commands; telemetry wraps execution; no duplicate transaction/retry ownership. MediatR version/licensing must be reviewed. For example, an `IRequest<Result<PaymentView>>` command can carry trusted Actor, request key and Instruction, and its handler delegates to `PaymentUseCases.Submit`; never deserialize Actor from public JSON. FluentValidation may aggregate cross-field input errors but cannot enforce mutable funds. See Guides 02–05, 09 and 11.

### Lab C — Authoritative SQL Server schema and procedures

The following coherent fixture is shared by later labs. Opening balances are 100000 and 50000 cents per tenant. Maker and checker GUIDs are synthetic internal identities. Account-specific grant in this model is maker's source ownership; checker has tenant-wide approval, which must be narrowed in a production entitlement model. All writers must follow the same locking protocol: member then instruction/request then accounts in ascending ID order. Membership revocation uses the same membership row and locks. No direct runtime update privileges. The stored procedures own transactions; call with autocommit and no ambient transaction. Production database migration principal is separate. State 0 pending, 1 posted. Version is explicit monotonic integer for immutable instructions (not SQL rowversion). Approval replay is allowed for original checker only, matching initial expected version; current checker entitlement still required. Durable success identity is payment ID.

```sql
-- db/001-core.sql
CREATE DATABASE BankCapstone;
GO
ALTER DATABASE BankCapstone SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE BankCapstone SET QUERY_STORE = ON;
GO
USE BankCapstone;
GO
CREATE TABLE dbo.Member(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 CanMake bit NOT NULL, CanCheck bit NOT NULL, Active bit NOT NULL,
 CONSTRAINT PK_Member PRIMARY KEY(TenantId,ActorId));
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL, OwnerId uniqueidentifier NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor BETWEEN 0 AND 9000000000000000),
 Revision bigint NOT NULL DEFAULT 1,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId),
 FOREIGN KEY(TenantId,OwnerId) REFERENCES dbo.Member(TenantId,ActorId));
CREATE TABLE dbo.Payment(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 MakerId uniqueidentifier NOT NULL, RequestKey uniqueidentifier NOT NULL,
 CheckerId uniqueidentifier NULL, SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 150000),
 State int NOT NULL DEFAULT 0, Version bigint NOT NULL DEFAULT 1,
 CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(), PostedUtc datetime2(3) NULL,
 CONSTRAINT PK_Payment PRIMARY KEY(TenantId,PaymentId),
 CONSTRAINT UQ_Payment_Request UNIQUE(TenantId,MakerId,RequestKey),
 FOREIGN KEY(TenantId,MakerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,CheckerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK(SourceId<>DestinationId),
 CHECK((State=0 AND Version=1 AND CheckerId IS NULL AND PostedUtc IS NULL)
 OR (State=1 AND Version=2 AND CheckerId IS NOT NULL AND CheckerId<>MakerId AND PostedUtc IS NOT NULL)));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL, Leg tinyint NOT NULL,
 AccountId int NOT NULL, DeltaMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,PaymentId,Leg),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK((Leg=1 AND DeltaMinor<0) OR (Leg=2 AND DeltaMinor>0)));
CREATE TABLE dbo.ApprovalAudit(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 ActorId uniqueidentifier NOT NULL, ApprovedVersion bigint NOT NULL,
 AtUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,PaymentId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(80) NOT NULL CHECK(EventType='PaymentPosted.v1'),
 OccurredUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 DoneUtc datetime2(3) NULL, LeaseOwner uniqueidentifier NULL,
 Fence bigint NOT NULL DEFAULT 0, LeaseUntil datetime2(3) NULL,
 Attempt int NOT NULL DEFAULT 0, Dead bit NOT NULL DEFAULT 0,
 UNIQUE(TenantId,PaymentId,EventType),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId));
CREATE INDEX IX_Outbox_Ready ON dbo.Outbox(Dead,DoneUtc,LeaseUntil,OccurredUtc)
 INCLUDE(EventId,Attempt);
CREATE TABLE dbo.Inbox(EventId uniqueidentifier NOT NULL PRIMARY KEY,
 AppliedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.PaymentSummary(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL, Version bigint NOT NULL,
 PRIMARY KEY(TenantId,PaymentId));
CREATE TABLE dbo.Product(
 ProductId int NOT NULL PRIMARY KEY, DisplayName nvarchar(100) NOT NULL);
INSERT dbo.Product VALUES(1,N'SGD savings'),(2,N'SGD current');
DECLARE @maker uniqueidentifier='00000000-0000-0000-0000-000000000011',
 @checker uniqueidentifier='00000000-0000-0000-0000-000000000022';
INSERT dbo.Member VALUES(1,@maker,1,0,1),(1,@checker,0,1,1),
 (2,@maker,1,0,1),(2,@checker,0,1,1);
INSERT dbo.Account(TenantId,AccountId,OwnerId,OpeningMinor,BalanceMinor)
 VALUES(1,1,@maker,100000,100000),(1,2,@maker,50000,50000),
 (2,1,@maker,100000,100000),(2,2,@maker,50000,50000);
GO
CREATE OR ALTER PROCEDURE dbo.SubmitPayment
 @TenantId int,@ActorId uniqueidentifier,@RequestKey uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51009,'Invalid transaction owner',1;
 IF @TenantId IS NULL OR @ActorId IS NULL OR @RequestKey IS NULL OR
 @RequestKey='00000000-0000-0000-0000-000000000000' OR @SourceId IS NULL OR
 @DestinationId IS NULL OR @SourceId<=0 OR @DestinationId<=0 OR
 @SourceId=@DestinationId OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 150000
 THROW 51000,'Invalid input',1;
 DECLARE @id uniqueidentifier,@replay bit=0,@s int,@d int,@a bigint;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanMake=1)
 THROW 51001,'Denied',1;
 SELECT @id=PaymentId,@s=SourceId,@d=DestinationId,@a=AmountMinor
 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK,INDEX(UQ_Payment_Request))
 WHERE TenantId=@TenantId AND MakerId=@ActorId AND RequestKey=@RequestKey;
 IF @id IS NOT NULL
 BEGIN
  IF @s<>@SourceId OR @d<>@DestinationId OR @a<>@AmountMinor THROW 51002,'Key conflict',1;
  SET @replay=1;
 END
 ELSE
 BEGIN
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@ActorId)
  OR NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@DestinationId)
  THROW 51003,'Not found',1;
  SET @id=NEWID();
  INSERT dbo.Payment(TenantId,PaymentId,MakerId,RequestKey,SourceId,DestinationId,AmountMinor)
  VALUES(@TenantId,@id,@ActorId,@RequestKey,@SourceId,@DestinationId,@AmountMinor);
 END;
 COMMIT;
 SELECT PaymentId,SourceId,DestinationId,AmountMinor,State,Version,@replay AS Replay
 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@id;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApprovePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,@ExpectedVersion bigint,
 @InjectFailure bit=0 -- privileged isolated lab only; omit from production signature
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51009,'Invalid transaction owner',1;
 IF @TenantId IS NULL OR @ActorId IS NULL OR @PaymentId IS NULL OR @ExpectedVersion IS NULL
 OR @ExpectedVersion<=0 THROW 51000,'Invalid input',1;
 DECLARE @maker uniqueidentifier,@checker uniqueidentifier,@state int,@v bigint,
 @s int,@d int,@amount bigint,@first int,@second int,@dummy bigint,@replay bit=0;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanCheck=1)
 THROW 51001,'Denied',1;
 SELECT @maker=MakerId,@checker=CheckerId,@state=State,@v=Version,
 @s=SourceId,@d=DestinationId,@amount=AmountMinor
 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @maker IS NULL THROW 51003,'Not found',1;
 IF @maker=@ActorId THROW 51001,'Denied',1;
 IF @state=1
 BEGIN
  IF @checker<>@ActorId OR @ExpectedVersion<>@v-1 THROW 51004,'Version conflict',1;
  SET @replay=1;
 END
 ELSE
 BEGIN
  IF @ExpectedVersion<>@v THROW 51004,'Version conflict',1;
  SET @first=IIF(@s<@d,@s,@d); SET @second=IIF(@s<@d,@d,@s);
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@first;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@second;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@amount,Revision=Revision+1
   WHERE TenantId=@TenantId AND AccountId=@s AND BalanceMinor>=@amount AND OwnerId=@maker;
  IF @@ROWCOUNT<>1 THROW 51005,'Funds or source entitlement changed',1;
  IF @InjectFailure=1 THROW 51099,'Lab fault',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@amount,Revision=Revision+1
   WHERE TenantId=@TenantId AND AccountId=@d AND BalanceMinor<=9000000000000000-@amount;
  IF @@ROWCOUNT<>1 THROW 51006,'Destination capacity',1;
  UPDATE dbo.Payment SET State=1,Version=Version+1,CheckerId=@ActorId,PostedUtc=SYSUTCDATETIME()
   WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  INSERT dbo.Posting VALUES(@TenantId,@PaymentId,1,@s,-@amount),(@TenantId,@PaymentId,2,@d,@amount);
  INSERT dbo.ApprovalAudit(TenantId,PaymentId,ActorId,ApprovedVersion)
   VALUES(@TenantId,@PaymentId,@ActorId,@ExpectedVersion);
  INSERT dbo.Outbox(EventId,TenantId,PaymentId,EventType)
   VALUES(NEWID(),@TenantId,@PaymentId,'PaymentPosted.v1');
 END;
 COMMIT;
 SELECT PaymentId,SourceId,DestinationId,AmountMinor,State,Version,@replay AS Replay
 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadPayment @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 SELECT p.PaymentId,p.SourceId,p.DestinationId,p.AmountMinor,p.State,p.Version,CONVERT(bit,0) AS Replay
 FROM dbo.Payment p JOIN dbo.Member m ON m.TenantId=p.TenantId AND m.ActorId=@ActorId
 WHERE p.TenantId=@TenantId AND p.PaymentId=@PaymentId AND m.Active=1
 AND ((p.MakerId=@ActorId AND m.CanMake=1) OR m.CanCheck=1);
END;
GO
```

An instruction is a durable acceptance receipt; posted state plus journal is durable posting receipt. The response after commit can observe a later valid state (submit may already have been approved); the contract returns current representation, not frozen original response. The source owner is checked again at posting. The lab assumes maker entitlement at creation plus current source ownership is sufficient; a production policy requiring active maker at approval must additionally lock/check maker membership in globally consistent actor order. Account ownership changes must follow approved admin protocol; maker and checker roles are fixed in fixture. SQL owner checks and funds conflict share a generic rejection to avoid leaking resource state. Account locks reduce deadlocks, not eliminate all (foreign key/index interactions can deadlock); bounded retry of the entire same request is safe on 1205. Unknown commits must be resolved using original identities. Schema checks cannot enforce all cross-row invariants alone; restrict all write paths and independently reconcile.

### Lab D — ASP.NET Core, Dapper, EF Core and security composition root

The Dapper adapter is explicit about procedure-owned transactions and expected errors. Cancellation and timeout after sending a command may leave outcome unknown. The boundary returns a safe 503 for unclassified SQL failures; clients use the same key or approval version, or query the durable instruction. No blind retry on all exceptions. A SQL deadlock victim is known rolled back, but the retry still uses same identity and a bounded deadline. The simple lab intentionally leaves retries to the caller. Dapper uses typed anonymous parameters and command cancellation, not concatenated SQL. EF is used for a public product read, not financial mutation; this avoids broad account SELECT grants. A richer query model should have a tenant-filtered, restricted read principal.

```csharp
// Bank.Infrastructure/SqlPaymentStore.cs
using Bank.Application;
using Bank.Domain;
using Dapper;
using Microsoft.Data.SqlClient;
using System.Data;
namespace Bank.Infrastructure;
public sealed class SqlPaymentStore(string cs) : IPaymentStore
{
    private async Task<Result<PaymentView>> Execute(string proc, object args, CancellationToken ct)
    {
        try
        {
            await using var cn = new SqlConnection(cs);
            await cn.OpenAsync(ct);
            var row = await cn.QuerySingleAsync<PaymentView>(new CommandDefinition(proc,args,
                commandType:CommandType.StoredProcedure,commandTimeout:5,cancellationToken:ct));
            return Result<PaymentView>.Ok(row);
        }
        catch (SqlException ex) when (ex.Number is >= 51000 and <= 51006)
        {
            var (code,status) = ex.Number switch
            {
                51000 => ("request.invalid",400),
                51001 => ("auth.denied",403),
                51002 => ("request.key_conflict",409),
                51003 => ("payment.not_found",404),
                51004 => ("payment.version_conflict",409),
                51005 => ("payment.funds_or_entitlement",409),
                _ => ("payment.destination_capacity",409)
            };
            return Result<PaymentView>.Fail(code,status);
        }
    }
    public Task<Result<PaymentView>> Submit(Actor a, Guid request, Instruction i, CancellationToken ct) =>
        Execute("dbo.SubmitPayment", new {a.TenantId, ActorId=a.Id, RequestKey=request,
            i.SourceId,i.DestinationId,i.AmountMinor},ct);
    public Task<Result<PaymentView>> Approve(Actor a, Guid payment, long version, CancellationToken ct) =>
        Execute("dbo.ApprovePayment",new {a.TenantId,ActorId=a.Id,PaymentId=payment,ExpectedVersion=version},ct);
    public async Task<PaymentView?> Read(Actor a, Guid payment, CancellationToken ct)
    {
        await using var cn = new SqlConnection(cs);
        await cn.OpenAsync(ct);
        return await cn.QuerySingleOrDefaultAsync<PaymentView>(new CommandDefinition("dbo.ReadPayment",
            new {a.TenantId,ActorId=a.Id,PaymentId=payment},commandType:CommandType.StoredProcedure,
            commandTimeout:5,cancellationToken:ct));
    }
}
```

Dapper positional record mapping relies on matching result column order/types. SQL `bit` maps to bool, `int` to int, `bigint` to long. Confirm actual materialization in provider tests. Avoid logging parameter values or raw provider errors in public responses.

```csharp
// Bank.Infrastructure/Catalog.cs
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Caching.Hybrid;
namespace Bank.Infrastructure;
public sealed class Product
{
    public int ProductId {get;set;}
    public string DisplayName {get;set;} = "";
}
public sealed record ProductDto(int ProductId,string DisplayName);
public sealed class CatalogDb(DbContextOptions<CatalogDb> options) : DbContext(options)
{
    public DbSet<Product> Products => Set<Product>();
    protected override void OnModelCreating(ModelBuilder b) => b.Entity<Product>().ToTable("Product","dbo");
}
public sealed class CatalogReader(IDbContextFactory<CatalogDb> factory, HybridCache cache)
{
    public async Task<ProductDto[]> Read(CancellationToken ct) =>
        await cache.GetOrCreateAsync("capstone:public:catalog:v1", async token =>
        {
            await using var db = await factory.CreateDbContextAsync(token);
            return await db.Products.AsNoTracking().OrderBy(x=>x.ProductId).Take(100)
                .Select(x=>new ProductDto(x.ProductId,x.DisplayName)).ToArrayAsync(token);
        }, cancellationToken:ct);
}
```

The only cache in the integrated lab contains public reference data. It has no tenant/authorization dimension by construction. Private views need authorized key scope and revocation policy; do not simply reuse this key. Arrays returned by local cache must be treated as immutable; use immutable collections or defensive copies if callers mutate. Use a separate bounded origin gate for production cache fallback; the sample's global admission bounds requests, not every dependency independently. A Redis failure can yield controlled 503; it must never block the SQL-only payment command through shared cache dependency.

```csharp
// Bank.Api/Program.cs
using Bank.Application;
using Bank.Domain;
using Bank.Infrastructure;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.Diagnostics;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Caching.Hybrid;
using Microsoft.IdentityModel.Tokens;
using Microsoft.Data.SqlClient;
using OpenTelemetry.Metrics;
using OpenTelemetry.Trace;
using System.Diagnostics;
using System.Diagnostics.Metrics;
using System.Security.Claims;
using System.Threading.RateLimiting;

var builder = WebApplication.CreateBuilder(args);
var cs = builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection missing");
var redis = builder.Configuration.GetConnectionString("Redis") ?? throw new InvalidOperationException("Redis connection missing");
var authority = builder.Configuration["Identity:Authority"] ?? throw new InvalidOperationException("Authority missing");
var audience = builder.Configuration["Identity:Audience"] ?? throw new InvalidOperationException("Audience missing");
var directory = Guid.Parse(builder.Configuration["Identity:DirectoryTenant"]!);
var makerOid = Guid.Parse(builder.Configuration["Identity:MakerOid"]!);
var checkerOid = Guid.Parse(builder.Configuration["Identity:CheckerOid"]!);
if (makerOid==checkerOid) throw new InvalidOperationException("Distinct actors required");
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o=>
{
    o.Authority=authority; o.Audience=audience; o.MapInboundClaims=false;
    o.RequireHttpsMetadata=true;
    o.TokenValidationParameters=new TokenValidationParameters
    {
        ValidateIssuer=true,ValidateAudience=true,ValidateLifetime=true,
        ValidateIssuerSigningKey=true, ClockSkew=TimeSpan.FromMinutes(1)
    };
});
bool HasScope(ClaimsPrincipal p,string scope) =>
    p.FindFirstValue("scp")?.Split(' ',StringSplitOptions.RemoveEmptyEntries).Contains(scope)==true;
builder.Services.AddAuthorization(o=>
{
    o.FallbackPolicy=new AuthorizationPolicyBuilder().RequireAuthenticatedUser().Build();
    o.AddPolicy("make",p=>p.RequireAuthenticatedUser().RequireAssertion(c=>HasScope(c.User,"payments.make")));
    o.AddPolicy("check",p=>p.RequireAuthenticatedUser().RequireAssertion(c=>HasScope(c.User,"payments.check")));
    o.AddPolicy("read",p=>p.RequireAuthenticatedUser().RequireAssertion(c=>HasScope(c.User,"payments.read")));
});
builder.Services.AddProblemDetails();
builder.Services.AddExceptionHandler<SafeErrors>();
builder.Services.AddSingleton<IPaymentStore>(new SqlPaymentStore(cs));
builder.Services.AddScoped<PaymentUseCases>();
builder.Services.AddDbContextFactory<CatalogDb>(o=>o.UseSqlServer(cs));
builder.Services.AddStackExchangeRedisCache(o=>{o.Configuration=redis;o.InstanceName="banklab:";});
builder.Services.AddHybridCache(o=>o.DefaultEntryOptions=new HybridCacheEntryOptions
{
    Expiration=TimeSpan.FromSeconds(30),LocalCacheExpiration=TimeSpan.FromSeconds(5)
});
builder.Services.AddSingleton<CatalogReader>();
builder.Services.AddRateLimiter(o=>
{
    o.RejectionStatusCode=503;
    o.GlobalLimiter=PartitionedRateLimiter.Create<Microsoft.AspNetCore.Http.HttpContext,string>(_=>
        RateLimitPartition.GetConcurrencyLimiter("global",_=>new ConcurrencyLimiterOptions
        {PermitLimit=32,QueueLimit=0,QueueProcessingOrder=QueueProcessingOrder.OldestFirst}));
});
builder.Services.AddOpenTelemetry().WithTracing(t=>t.AddAspNetCoreInstrumentation()
    .AddHttpClientInstrumentation().AddSource(BankTelemetry.Name).AddOtlpExporter())
    .WithMetrics(m=>m.AddAspNetCoreInstrumentation().AddMeter(BankTelemetry.Name).AddOtlpExporter());
builder.Services.AddHealthChecks();
var app=builder.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.UseAuthentication();
app.UseAuthorization();
app.UseRateLimiter();
// Lab-only fixed mapping to business tenant 1; production uses authoritative directory-to-business mapping.
Actor? Resolve(ClaimsPrincipal p)
{
    if (!Guid.TryParse(p.FindFirstValue("tid"),out var tid)||tid!=directory||
        !Guid.TryParse(p.FindFirstValue("oid"),out var oid)) return null;
    if (oid==makerOid) return new(1,Guid.Parse("00000000-0000-0000-0000-000000000011"));
    if (oid==checkerOid) return new(1,Guid.Parse("00000000-0000-0000-0000-000000000022"));
    return null;
}
IResult Map(Result<PaymentView> r, bool submit=false)
{
    if(r.Error is { } f) return Results.Problem(statusCode:f.Status,title:f.Code,
        type:"https://bank.example/problems/"+f.Code,extensions:new Dictionary<string,object?>{{"code",f.Code}});
    var v=r.Value!;
    return submit&&!v.Replay?Results.Created($"/v1/payments/{v.PaymentId}",v):Results.Ok(v);
}
app.MapPost("/v1/payments",async (CreateDto dto,ClaimsPrincipal user,PaymentUseCases use, HttpContext h,CancellationToken ct)=>
{
    h.Response.Headers.CacheControl="no-store";
    var a=Resolve(user); if(a is null)return Results.Forbid();
    using var span=BankTelemetry.Source.StartActivity("payment.submit");
    var r=await use.Submit(a,dto.RequestKey,new Instruction(dto.SourceId,dto.DestinationId,dto.AmountMinor),ct);
    BankTelemetry.Attempts.Add(1,new KeyValuePair<string,object?>("operation","submit"),
        new KeyValuePair<string,object?>("outcome",r.Error is null?"accepted":"rejected"));
    return Map(r,true);
}).RequireAuthorization("make");
app.MapPost("/v1/payments/{id:guid}/approve",async (Guid id,ApproveDto dto,ClaimsPrincipal user,PaymentUseCases use,HttpContext h,CancellationToken ct)=>
{
    h.Response.Headers.CacheControl="no-store";
    var a=Resolve(user);if(a is null)return Results.Forbid();
    using var span=BankTelemetry.Source.StartActivity("payment.approve");
    var start=Stopwatch.GetTimestamp();
    try {return Map(await use.Approve(a,id,dto.ExpectedVersion,ct));}
    finally {BankTelemetry.Duration.Record(Stopwatch.GetElapsedTime(start).TotalSeconds);}
}).RequireAuthorization("check");
app.MapGet("/v1/payments/{id:guid}",async (Guid id,ClaimsPrincipal user,IPaymentStore store,HttpContext h,CancellationToken ct)=>
{
    h.Response.Headers.CacheControl="no-store";
    var a=Resolve(user);if(a is null)return Results.Forbid();
    var row=await store.Read(a,id,ct);return row is null?Results.NotFound():Results.Ok(row);
}).RequireAuthorization("read");
app.MapGet("/v1/catalog",async (CatalogReader reader,CancellationToken ct)=>Results.Ok(await reader.Read(ct))).AllowAnonymous();
app.MapHealthChecks("/live",new(){Predicate=_=>false}).AllowAnonymous();
// Readiness needs actual bounded SQL checks and infrastructure startup gates in production.
app.Run();
public sealed record CreateDto(Guid RequestKey,int SourceId,int DestinationId,long AmountMinor);
public sealed record ApproveDto(long ExpectedVersion);
public static class BankTelemetry
{
    public const string Name="Bank.Capstone";
    public static readonly ActivitySource Source=new(Name);
    public static readonly Meter Meter=new(Name);
    public static readonly Counter<long> Attempts=Meter.CreateCounter<long>("bank.command.attempts");
    public static readonly Histogram<double> Duration=Meter.CreateHistogram<double>("bank.approval.duration",unit:"s");
}
public sealed class SafeErrors(ILogger<SafeErrors> log):IExceptionHandler
{
    public async ValueTask<bool> TryHandleAsync(HttpContext h,Exception e,CancellationToken ct)
    {
        if(h.Response.HasStarted||h.RequestAborted.IsCancellationRequested)return false;
        var status=e is SqlException?503:500;
        log.LogError("Request fault: category {Category} trace {Trace}",e.GetType().Name,Activity.Current?.TraceId.ToString());
        h.Response.Headers.CacheControl="no-store";
        await Results.Problem(statusCode:status,title:status==503?"Operation outcome may be unknown":"Unexpected failure",
            extensions:new Dictionary<string,object?>{{"code",status==503?"operation.verify_outcome":"internal.unexpected"}}).ExecuteAsync(h);
        return true;
    }
}
public partial class Program { }
```

Add `Microsoft.EntityFrameworkCore.SqlServer` to API explicitly if required by package transitivity policy. This code uses direct minimal endpoint validation through typed DTOs/domain rules; malformed JSON is framework 400. For Data Annotations automatic Minimal API validation in .NET 10 register AddValidation and its package, or use explicit FluentValidation; do not run synchronous MVC validation against async validators. Problem Details code is stable, title/detail localized only if safe. Production handlers should distinguish SQL connectivity, deadlock, constraint, cancellation and unknown commit with provider-specific translation; the broad 503 in this lab deliberately does not assert that a write failed. Do not catch and swallow cancellation; aborted response may be unavailable. .NET 10 suppresses default handled-exception diagnostics when handler returns true; emit deliberate redacted telemetry or configure suppression explicitly. No authentication bypass, no fixed actor supplied in request. Configure a single-tenant v2 Entra authority and API audience matching issued access tokens, expose three delegated scopes, consent and assign fixture users. Fixed OID mapping intentionally disallows tenant 2 via HTTP; SQL tests verify tenant 2 isolation. Verify distinct humans and cross-directory mapping separately in production. `scp` checks exclude application-only tokens, as intended. Never accept unsigned tokens or ID tokens as API access tokens.

Runtime database principal setup (execute as admin after all schema migrations; provision login externally). The trusted API can execute procedures for the actor it resolved; the database does not validate JWT. This is a service trust boundary, not protection against a compromised API credential. For more restrictive isolation use independent identity/DB principals or security policy with reviewed trusted context. Remove failure injection parameter before granting approval procedure to production API.

```sql
CREATE ROLE capstone_api;
GRANT EXECUTE ON dbo.SubmitPayment TO capstone_api;
GRANT EXECUTE ON dbo.ApprovePayment TO capstone_api;
GRANT EXECUTE ON dbo.ReadPayment TO capstone_api;
GRANT SELECT ON dbo.Product TO capstone_api;
-- Create approved users and ALTER ROLE ... ADD MEMBER separately.
-- Never add runtime users to db_owner or db_datawriter.
```

Configure connection strings with user secrets locally or environment/approved secret store; no literal secrets in source. Azure SQL passwordless example: `Server=tcp:<server>.database.windows.net,1433;Database=Bank;Authentication=Active Directory Managed Identity;Encrypt=True;TrustServerCertificate=False;` with suitable Microsoft.Data.SqlClient version, database user and managed identity. This is an Azure deployment alternative, not the local SQL Server container configuration. Azure Key Vault uses `DefaultAzureCredential` for dev or explicit `ManagedIdentityCredential` in production with narrow RBAC; use versioned rotation and test historical decryption for protected payloads. TLS and mTLS terminate at approved boundaries; protect forwarded headers, configure known proxies, restrict CORS, use antiforgery for cookie-based browser sessions, never allow arbitrary egress URLs. Use a dedicated service identity and secrets for worker. Rotate secrets and keys without dropping durable receipts. Never put account IDs, customer IDs, idempotency keys or trace IDs in metric labels.

### Lab E — Durable local outbox projector, inbox, leases and fencing

This runnable SQL variant consumes a local outbox into a derived per-payment summary. There is no real broker in the integrated core; mark Done means local projection applied, not external publication. Use separate delivery state for each remote consumer. Worker polling uses durable state, not a timer as source of truth. A lease permits recovery; fencing protects against stale workers. Every claimed event has at most one local projection effect. No ordering assumption across independent payment IDs. Retry limit is a technical quarantine, not completion. For actual broker relay, persist payload and trace context in outbox, publish stable EventId, mark delivery only after broker acceptance, and apply destination inbox and business effect atomically. Duplicate publication remains possible. Production worker processes multiple event types with schema validation, quarantine reason, due time/backoff and operator-controlled redrive; this lab uses one event type and lease expiry as retry delay.

```sql
-- db/002-projector.sql
USE BankCapstone;
GO
CREATE OR ALTER PROCEDURE dbo.ClaimEvent @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @Owner IS NULL THROW 51000,'Owner required',1;
 -- Exhausted abandoned claims become visible dead obligations.
 UPDATE dbo.Outbox SET Dead=1,LeaseOwner=NULL,LeaseUntil=NULL
 WHERE DoneUtc IS NULL AND Dead=0 AND Attempt>=5 AND LeaseUntil<=SYSUTCDATETIME();
 ;WITH nextEvent AS (
 SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE DoneUtc IS NULL AND Dead=0 AND Attempt<5
 AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
 ORDER BY OccurredUtc,EventId)
 UPDATE nextEvent SET LeaseOwner=@Owner,Fence=Fence+1,Attempt=Attempt+1,
 LeaseUntil=DATEADD(second,30,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.Fence;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApplyEvent @Owner uniqueidentifier,@EventId uniqueidentifier,
 @Fence bigint,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51009,'Invalid transaction owner',1;
 IF @Owner IS NULL OR @EventId IS NULL OR @Fence IS NULL THROW 51000,'Invalid claim',1;
 DECLARE @tenant int,@payment uniqueidentifier;
 BEGIN TRY BEGIN TRAN;
 SELECT @tenant=TenantId,@payment=PaymentId FROM dbo.Outbox WITH(UPDLOCK,HOLDLOCK)
 WHERE EventId=@EventId AND LeaseOwner=@Owner AND Fence=@Fence AND Dead=0
 AND DoneUtc IS NULL AND LeaseUntil>SYSUTCDATETIME();
 IF @tenant IS NULL THROW 51007,'Stale claim',1;
 IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId)
 BEGIN
 INSERT dbo.Inbox(EventId) VALUES(@EventId);
 INSERT dbo.PaymentSummary(TenantId,PaymentId,AmountMinor,Version)
 SELECT TenantId,PaymentId,AmountMinor,Version FROM dbo.Payment
 WHERE TenantId=@tenant AND PaymentId=@payment AND State=1;
 IF @@ROWCOUNT<>1 THROW 51008,'Invalid source event',1;
 END;
 IF @InjectFailure=1 THROW 51099,'Lab projection fault',1;
 UPDATE dbo.Outbox SET DoneUtc=SYSUTCDATETIME(),LeaseOwner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND LeaseOwner=@Owner AND Fence=@Fence;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE ROLE capstone_worker;
GRANT EXECUTE ON dbo.ClaimEvent TO capstone_worker;
GRANT EXECUTE ON dbo.ApplyEvent TO capstone_worker;
GO
```

`READPAST` skips row/key locks, not all page locks; `READCOMMITTEDLOCK` enables this selection pattern with RCSI. Use a dedicated READ COMMITTED session and test contention; do not claim guaranteed fair or nonblocking polling. SQL ownership validation occurs under lock before local effect; even if lease wall clock passes during the transaction, no newer claim can acquire the locked row until commit. A stale worker cannot affect remote systems merely by carrying a SQL fence; the remote resource must validate ownership or support stable idempotency. In production remove test fault switches, add bounded retry classification and `NextAttemptUtc`, lease renewal for longer steps, dead-letter audit and nonblocking cleanup. For a commit-unknown projector, durable Done + Inbox are authoritative; do not clear or advance checkpoints based on logs.

```csharp
// Bank.Infrastructure/Projector.cs
using Dapper;
using Microsoft.Data.SqlClient;
using System.Data;
namespace Bank.Infrastructure;
public sealed record Claim(Guid EventId,long Fence);
public sealed class Projector(string cs)
{
    public async Task<bool> RunOnce(Guid owner,CancellationToken ct)
    {
        await using var cn=new SqlConnection(cs);
        await cn.OpenAsync(ct);
        var claim=await cn.QuerySingleOrDefaultAsync<Claim>(new CommandDefinition("dbo.ClaimEvent",
            new {Owner=owner},commandType:CommandType.StoredProcedure,commandTimeout:5,cancellationToken:ct));
        if(claim is null)return false;
        await cn.ExecuteAsync(new CommandDefinition("dbo.ApplyEvent",new {Owner=owner,claim.EventId,claim.Fence},
            commandType:CommandType.StoredProcedure,commandTimeout:5,cancellationToken:ct));
        return true;
    }
}
```

```csharp
// Bank.Api/ProjectionWorker.cs (move into Bank.Worker host for independent scaling)
using Bank.Infrastructure;
using Microsoft.Data.SqlClient;
public sealed class ProjectionWorker(Projector projector,ILogger<ProjectionWorker> log):BackgroundService
{
    protected override async Task ExecuteAsync(CancellationToken stoppingToken)
    {
        var owner=Guid.NewGuid();
        while(!stoppingToken.IsCancellationRequested)
        {
            try
            {
                if(!await projector.RunOnce(owner,stoppingToken))
                    await Task.Delay(TimeSpan.FromMilliseconds(250),stoppingToken);
            }
            catch(OperationCanceledException) when(stoppingToken.IsCancellationRequested){break;}
            catch(SqlException e)
            {
                log.LogWarning("Projection SQL category {Number}; claim expires if incomplete",e.Number);
                await Task.Delay(TimeSpan.FromSeconds(2),stoppingToken);
            }
        }
    }
}
```

Register `builder.Services.AddSingleton(new Projector(builder.Configuration.GetConnectionString("Worker") ?? throw new InvalidOperationException("Worker connection missing")));` and `builder.Services.AddHostedService<ProjectionWorker>();` before Build for the combined host exercise. Prefer a dedicated Worker Service with independent readiness, role and deployment in production. In .NET 10 the ExecuteAsync body runs in background; do not rely on its synchronous prefix to establish startup readiness. Shutdown stops claiming, bounds in-flight operations, and lets durable claims expire if outcome uncertain. A Channel may prefetch bounded disposable work but cannot replace durable obligations. PeriodicTimer is suitable for polling, not a calendar ledger. Hangfire or Quartz with persistent storage may schedule jobs; every required business-date occurrence must still have a unique business identity and durable manifest. Redis lease is advisory; SQL fence enforces actual local effects.

### Lab F — CQRS query performance, caching and resilience

Keep command receipt reads authoritative for read-your-writes. Reporting may return a projection version or 202 pending when not caught up; do not report absence as failed payment. For a larger workload, seed synthetic history, use an index on `dbo.Payment(TenantId,State,CreatedUtc,PaymentId) INCLUDE(AmountMinor,Version)`, compare identical bounded query before/after using actual execution plan, STATISTICS IO/TIME, Query Store and p95/p99 under load. Include write amplification and index storage. Keyset pagination must use stable unique order, e.g. `(CreatedUtc,PaymentId)` and tenant-scoped cursor; do not use an untrusted cursor as authorization. Dapper is appropriate for a reporting-specific read port; EF projected queries with AsNoTracking are default. No tracking entity in shared cache. Set connection pool limit and dependency-specific bulkheads based on measured SQL capacity. Never run simultaneous operations on one DbContext. Native async I/O, cancellation, no sync-over-async; bounded queues and rate limiting. Do not hide network I/O with Task.Run.

```csharp
// Optional Bank.Api registration: add Microsoft.Extensions.Http.Resilience
builder.Services.AddHttpClient("RiskReference",c=>
{
    c.BaseAddress=new Uri(builder.Configuration["Risk:BaseUrl"]!);
    c.Timeout=Timeout.InfiniteTimeSpan;
}).AddStandardResilienceHandler(o=>
{
    o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(2);
    o.AttemptTimeout.Timeout=TimeSpan.FromMilliseconds(600);
    o.Retry.MaxRetryAttempts=1;
    o.Retry.UseJitter=true;
    o.Retry.DisableForUnsafeHttpMethods();
});
```

This client is for approved safe reference reads only; not used by the core. Explicit allowlisted destination, approved TLS, response size limit and cancellation. Standard handler includes concurrency limiter, total timeout, retry, breaker, attempt timeout; queue waiting outside total handler timeout may need external deadline. Generic Polly v8 pipeline via `AddResiliencePipeline` for other dependency-specific operations; only retry classified transient replay-safe faults. Separate client/pipeline for each authority and policy. Hedging only approved independent safe reads with shared budget; never hedge payment submission. Fallback for catalog may return approved bounded-stale data or controlled 503; never fabricate risk approval, settlement confirmation or balance. A cache outage must not create a database stampede. HybridCache coalesces same-key requests within process, not a global lock. Use bounded per-origin fallback, explicit TTL jitter and protected SQL pool budget; measure warm/cold behavior.

### Lab G — Multi-session concurrency, security and failure injection

Run in a fresh isolated database. Test script establishes one 12500-cent pending instruction and approves with a different actor. Re-run exact submission and approval: same payment, one journal and one audit/outbox. Reusing key with changed payload conflicts. A maker attempting approval is denied even if granted checker role temporarily. Cross-tenant read with same payment ID returns no rows. Verify independent balances rather than response status alone.

```sql
USE BankCapstone;
DECLARE @m uniqueidentifier='00000000-0000-0000-0000-000000000011',
 @c uniqueidentifier='00000000-0000-0000-0000-000000000022',
 @k uniqueidentifier='10000000-0000-0000-0000-000000000001',@p uniqueidentifier;
EXEC dbo.SubmitPayment 1,@m,@k,1,2,12500;
SELECT @p=PaymentId FROM dbo.Payment WHERE TenantId=1 AND MakerId=@m AND RequestKey=@k;
EXEC dbo.ApprovePayment 1,@c,@p,1;
EXEC dbo.SubmitPayment 1,@m,@k,1,2,12500;
EXEC dbo.ApprovePayment 1,@c,@p,1;
EXEC dbo.ReadPayment 2,@c,@p;
SELECT TenantId,AccountId,BalanceMinor FROM dbo.Account ORDER BY TenantId,AccountId;
```

Expected tenant 1 balances 87500 and 62500; tenant 2 unchanged. For separate competing-debits fixture reset database; submit two distinct keys with 80000 amount each, same source. Open two SQL connections; execute approvals simultaneously using same checker (member locking serializes) or distinct authorized checkers added as fixture. Exactly one posts; other remains pending with 51005. Verify one receipt state posted, two postings, one outbox and balances 20000/130000. Use synchronization barrier in tests rather than arbitrary sleeps; concurrency may serialize legitimately, so force lock interleaving when testing lock behavior. To demonstrate revocation, session A begins transaction and updates checker Active=0; session B attempts approval and waits; A commits, B must deny. If A rolls back, B may proceed. Security semantics linearize at the membership lock. A revocation after approved commit cannot retroactively unpost; handle authorized reversal. Do not hold transaction open on user input in production.

Failure exercise: submit new affordable instruction, call approval with `@InjectFailure=1` and catch 51099. Verify Pending state, no posting/audit/outbox and unchanged balances. Retry same approval without injection -> one posted effect. Simulate lost acknowledgement by ignoring success response, call same approval again -> replay. This is logical ambiguity simulation, not a real network interruption; actual fault harness must sever network at commit/response boundary and establish server state independently. For outbox, claim event as owner A, let lease expire or set LeaseUntil in privileged test fixture; claim as B; A ApplyEvent fails 51007, B succeeds; inject before commit to verify no partial inbox or projection. Exhaust five claims and verify Dead=1 not Done. Recover only after checking authoritative business effects. Test with actual API identity: wrong audience, expired token, forged issuer, missing scope, valid role wrong resource, unknown OID, mass-assignment attempts (tenant/checker/state ignored by DTO mapping), cross-tenant and stale approval version. Explicitly decide whether unknown JSON fields are rejected or ignored. Restrict fault hooks to disposable database and remove them before release.

### Lab H — Independent reconciliation and projection rebuild

Execute under a coherent snapshot or quiesce writes in the disposable fixture. Do not reconcile different points in time as if they were one state. Enable snapshot isolation under approved DBA change if needed; avoid NOLOCK. The queries below return discrepancies, not just aggregate totals. Reconciliation also needs an independently captured manifest of intended instructions/approval reference (external evidence), since comparing self-consistent rows cannot detect a consistently wrong instruction. The SQL queries check structural/internal consistency; the manifest check compares expected amounts and accounts separately.

```sql
-- db/reconcile.sql -- all result sets should be empty after projector catches up
SELECT p.TenantId,p.PaymentId
FROM dbo.Payment p
LEFT JOIN dbo.Posting a ON a.TenantId=p.TenantId AND a.PaymentId=p.PaymentId AND a.Leg=1
LEFT JOIN dbo.Posting b ON b.TenantId=p.TenantId AND b.PaymentId=p.PaymentId AND b.Leg=2
WHERE (p.State=1 AND (a.Leg IS NULL OR b.Leg IS NULL OR a.AccountId<>p.SourceId
 OR b.AccountId<>p.DestinationId OR a.DeltaMinor<>-p.AmountMinor OR b.DeltaMinor<>p.AmountMinor))
 OR (p.State=0 AND (a.Leg IS NOT NULL OR b.Leg IS NOT NULL));
SELECT a.TenantId,a.AccountId,a.BalanceMinor,
 CAST(a.OpeningMinor AS decimal(38,0))+COALESCE(SUM(CAST(p.DeltaMinor AS decimal(38,0))),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>CAST(a.OpeningMinor AS decimal(38,0))+COALESCE(SUM(CAST(p.DeltaMinor AS decimal(38,0))),0);
SELECT p.TenantId,p.PaymentId FROM dbo.Payment p
LEFT JOIN dbo.ApprovalAudit a ON a.TenantId=p.TenantId AND a.PaymentId=p.PaymentId
LEFT JOIN dbo.Outbox o ON o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId
WHERE (p.State=1 AND (a.PaymentId IS NULL OR a.ActorId<>p.CheckerId OR a.ApprovedVersion<>1 OR o.EventId IS NULL))
 OR (p.State=0 AND (a.PaymentId IS NOT NULL OR o.EventId IS NOT NULL));
SELECT o.EventId FROM dbo.Outbox o LEFT JOIN dbo.Inbox i ON i.EventId=o.EventId
LEFT JOIN dbo.PaymentSummary s ON s.TenantId=o.TenantId AND s.PaymentId=o.PaymentId
JOIN dbo.Payment p ON p.TenantId=o.TenantId AND p.PaymentId=o.PaymentId
WHERE o.DoneUtc IS NULL OR o.Dead=1 OR i.EventId IS NULL OR s.PaymentId IS NULL
 OR s.AmountMinor<>p.AmountMinor OR s.Version<>p.Version;
SELECT s.TenantId,s.PaymentId FROM dbo.PaymentSummary s
LEFT JOIN dbo.Payment p ON p.TenantId=s.TenantId AND p.PaymentId=s.PaymentId
WHERE p.PaymentId IS NULL OR p.State<>1;
```

For intentional lag distinguish pending obligations from integrity discrepancy and alert by age. Track oldest pending timestamp and observation timestamp, not just count. Projection rebuild in this fixed one-event-per-payment model can use authoritative posted state: stop command and projector admission, drain in-flight transactions, create shadow table from consistent posted snapshot, compare per-row data, swap generation atomically, preserve source/inbox evidence and resume. Do not truncate live projection while requests are reading it. Online rebuild is an extension using snapshot + reliable change watermark, catch-up, fenced cutover and rollback generation. For event-sourced module rebuild from retained stream and versioned reducer. Never replay external side effects during projection rebuild.

End-of-day design (extension): persist BusinessRun(tenant,businessDate,calendarVersion,manifestHash,state), unique instruction rows with expected amount/currency/rail reference, checkpoint per item and signed expected totals. Business date defined by approved market calendar and cutoff, not UTC midnight or scheduler fire time. Freeze manifest, process bounded batches, reconcile individual items and clearing accounts, resolve exceptions and obtain maker-checker closure approval. No closing if unknown external outcomes or dead obligations remain. Recovery uses original run identity; every missed date is explicit. Distinguish booked, value and settlement dates. Use durable calendar materialization, not PeriodicTimer tick count. External rail confirmation must be independently verified against statement or authoritative provider report.

### Lab I — Automated tests and architecture enforcement

Use xUnit with independent database connections and fresh fixture per test or transaction-safe reset. A test transaction wrapping procedure call is invalid because procedures reject ambient transactions. Real SQL Server is required; SQLite/InMemory cannot reproduce locks, error numbers, stored procedures or SQL Server constraints. Testcontainers fixture starts disposable SQL server with supported image, then applies both scripts split by standalone `GO` (not arbitrary string split). The example is xUnit 2-style lifecycle; adapt signatures for xUnit 3. Install approved Testcontainers version, verify API compatibility. No actual Docker run in authoring environment.

```csharp
// Bank.Tests/SqlFixture.cs -- xUnit 2 example
using Testcontainers.MsSql;
using Microsoft.Data.SqlClient;
using System.Text.RegularExpressions;
using Xunit;
public sealed class SqlFixture:IAsyncLifetime
{
    private readonly MsSqlContainer _sql=new MsSqlBuilder()
        .WithImage("mcr.microsoft.com/mssql/server:2022-latest")
        .Build();
    public string Connection => new SqlConnectionStringBuilder(_sql.GetConnectionString())
        {InitialCatalog="BankCapstone",TrustServerCertificate=true}.ConnectionString;
    public async Task InitializeAsync()
    {
        await _sql.StartAsync();
        await using var cn=new SqlConnection(_sql.GetConnectionString());
        await cn.OpenAsync();
        foreach(var path in new[]{"001-core.sql","002-projector.sql"})
        {
            var script=await File.ReadAllTextAsync(Path.Combine(AppContext.BaseDirectory,path));
            foreach(var batch in Regex.Split(script,@"(?im)^\s*GO\s*$"))
            {
                if(string.IsNullOrWhiteSpace(batch))continue;
                await using var cmd=new SqlCommand(batch,cn){CommandTimeout=60};
                await cmd.ExecuteNonQueryAsync();
            }
        }
    }
    public async Task DisposeAsync()=>await _sql.DisposeAsync();
}
```

Copy scripts to test output with `<None Include="../../db/001-core.sql" Link="001-core.sql" CopyToOutputDirectory="PreserveNewest" />` and analogous 002 file. A class with shared fixture must not allow tests to contaminate each other; the single integration test below consumes one fresh fixture. For a large suite provision separate database per test or reset all affected tables in dependency order and re-seed; never parallelize tests against shared mutable fixtures without isolation. `MsSqlBuilder` default password is disposable; pin images for CI. Add Redis Testcontainers tests in separate fixture with unique prefix; do not FLUSHALL shared servers.

```csharp
// Bank.Tests/TransferTests.cs
using Bank.Application;
using Bank.Domain;
using Bank.Infrastructure;
using Microsoft.Data.SqlClient;
using Dapper;
using Xunit;
public sealed class TransferTests(SqlFixture f):IClassFixture<SqlFixture>
{
    [Fact]
    public async Task DuplicateApprovalsCommitOneEffect()
    {
        using var deadline=new CancellationTokenSource(TimeSpan.FromSeconds(30));
        var ct=deadline.Token;
        var m=new Actor(1,Guid.Parse("00000000-0000-0000-0000-000000000011"));
        var c=new Actor(1,Guid.Parse("00000000-0000-0000-0000-000000000022"));
        var store=new SqlPaymentStore(f.Connection);
        var key=Guid.NewGuid();
        var submitted=await store.Submit(m,key,new Instruction(1,2,12500),ct);
        Assert.Null(submitted.Error);
        var p=submitted.Value!.PaymentId;
        var start=new TaskCompletionSource(TaskCreationOptions.RunContinuationsAsynchronously);
        async Task<Result<PaymentView>> Race(){await start.Task.WaitAsync(ct);return await store.Approve(c,p,1,ct);}
        var a=Race(); var b=Race(); start.SetResult();
        var rs=await Task.WhenAll(a,b);
        Assert.All(rs,r=>{Assert.Null(r.Error);Assert.Equal(p,r.Value!.PaymentId);Assert.Equal(1,r.Value.State);});
        Assert.Single(rs.Where(r=>r.Value!.Replay));
        await using var cn=new SqlConnection(f.Connection);
        await cn.OpenAsync(ct);
        var balances=await cn.QueryAsync<long>(new CommandDefinition("SELECT BalanceMinor FROM dbo.Account WHERE TenantId=1 ORDER BY AccountId",cancellationToken:ct));
        Assert.Equal(new long[]{87500,62500},balances.ToArray());
        Assert.Equal(2,await cn.ExecuteScalarAsync<int>(new CommandDefinition("SELECT COUNT(*) FROM dbo.Posting WHERE TenantId=1 AND PaymentId=@p",new{p},cancellationToken:ct)));
        Assert.Equal(1,await cn.ExecuteScalarAsync<int>(new CommandDefinition("SELECT COUNT(*) FROM dbo.Outbox WHERE TenantId=1 AND PaymentId=@p",new{p},cancellationToken:ct)));
        var deltas=await cn.QueryAsync<long>(new CommandDefinition("SELECT DeltaMinor FROM dbo.Posting WHERE TenantId=1 AND PaymentId=@p ORDER BY Leg",new{p},cancellationToken:ct));
        Assert.Equal(new long[]{-12500,12500},deltas.ToArray());
        Assert.Null(await store.Read(new Actor(2,c.Id),p,ct));
    }
    [Theory]
    [InlineData(100,100,true)] [InlineData(100,101,false)] [InlineData(100,0,false)]
    public void FundsBoundary(long b,long a,bool ok)=>Assert.Equal(ok,FundsPolicy.CanDebit(b,a));
    [Fact]
    public void DomainHasNoInfrastructureReferences()
    {
        var refs=typeof(Instruction).Assembly.GetReferencedAssemblies().Select(a=>a.Name??"");
        Assert.DoesNotContain(refs,n=>n.StartsWith("Microsoft.EntityFrameworkCore")||n.StartsWith("Microsoft.AspNetCore")||n.StartsWith("Dapper")||n.StartsWith("Bank.Infrastructure"));
    }
}
```

Add property tests with generated positive amounts, sufficient/insufficient funds, same/different account, exact boundary; independently compute expected arithmetic and shrink counterexamples. For HTTP component tests `WebApplicationFactory<Program>` injects a test authentication handler only in test host, test config with fixture connection, fake/public catalog reader or Redis fixture, and trusted test claims matching fixed OIDs. Verify 201/200/409/403/404 and Problem Details, no-store, no injection flags. Test-only handler does not verify real JWT cryptography; deployed security tests use actual Entra-issued tokens and malformed tokens against actual JWT Bearer middleware. No test-only handler in shipped image. Contract tests pin public DTO/error code semantics, compatibility for old clients and versioned events. Architecture tests also inspect csproj reference graph (application cannot reference infrastructure, other module internals inaccessible), SQL permission tests with restricted principals, and endpoint metadata policy coverage. Check security controls in database and API independently. Add tests for cancellation, lost acknowledgement, poison jobs, replay, migration and DR. See Guide 18 for more complete fixture and CI examples.

### Lab J — Load, chaos, deployment and migration

Benchmark in a dedicated environment, not on shared banking systems. Establish a baseline with fixed build, GC mode, CPU/memory, SQL data/statistics, Redis state, network and load profile. Compare p50/p95/p99, goodput, rejects, errors, CPU, GC allocation, SQL logical reads, log flush, pool occupancy and outbox age. BenchmarkDotNet for isolated code (e.g. DTO JSON serialization source generation vs reflection) with MemoryDiagnoser; avoid interpreting microbenchmarks as service throughput. Use k6 open arrival rate so saturation shows dropped iterations. Public catalog benchmark is safe for this fixture; financial load requires independent funded accounts, unique request IDs, correct maker/checker tokens, expected manifest, rate limits and cleanup. Do not count 409 business rejections as successful transfers.

```javascript
// tests/Bank.Load/catalog.js
import http from 'k6/http';
import { check } from 'k6';
export const options={
 scenarios:{catalog:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:20,maxVUs:100}},
 thresholds:{http_req_failed:['rate<0.001'],http_req_duration:['p(95)<100','p(99)<250'],dropped_iterations:['count==0']}
};
export default function(){const r=http.get(`${__ENV.BASE_URL}/v1/catalog`);check(r,{'catalog 200':x=>x.status===200});}
```

Illustrative thresholds, not measured or approved. Run baseline, cold cache, Redis stopped, warm recovery, SQL delay, rolling restart, worker pause and outbox catch-up. Stop experiment for any financial discrepancy, unauthorized access, runaway saturation or exceeded approved error budget. For actual ambiguous commit introduce controlled network fault in isolated proxy; verify receipt independently, never use new request key. For chaos security test revoke worker grant and ensure pending obligations remain visible. Production failover may replay acknowledged messages and restore older cache state; verify database recovery point and reconcile external effects. A restored stale SQL fence may regress; introduce recovery epoch and isolate old workers before resuming.

```dockerfile
# deploy/Dockerfile -- build context repository root
FROM mcr.microsoft.com/dotnet/sdk:10.0 AS build
WORKDIR /src
COPY . .
RUN dotnet publish src/Bank.Api/Bank.Api.csproj -c Release -o /out
FROM mcr.microsoft.com/dotnet/aspnet:10.0
WORKDIR /app
COPY --from=build /out .
USER $APP_UID
EXPOSE 8080
ENTRYPOINT ["dotnet","Bank.Api.dll"]
```

Use .dockerignore for .git/bin/obj/secrets, pinned digests, locked restore, SBOM, signed image, non-root, read-only filesystem where supported, resource limits, startup/readiness/liveness probes, restricted egress and secret injection. Do not bundle SQL credentials or access tokens. CI compile/test separate from release; promote same signed artifact. Database schema changes run under reviewed migration identity, never concurrent app startup migration. Use EF migrations for EF-owned models or reviewed versioned SQL scripts/SQL projects for procedure-owned schema; choose one owner per object. Example expand-contract: add nullable approval evidence column; deploy compatible writer; backfill bounded chunks and validate; read new field after verification; enforce NOT NULL only when all old writers retired. Test empty install, N-1 upgrade, rolling coexistence, schema drift, restore and forward fix. Rollback binary may be impossible after destructive migration; do not assume reverse migration preserves data. Gate destructive changes on backups, compatibility evidence and approved recovery. SQL Server HA/DR selection based on RPO/RTO, failover mode, backups and restore tests; read replicas not authoritative for payment outcome. See SQL Server Guides 12–14.

```mermaid
flowchart LR
    PR[Pull request] --> B[Compile + analyzers]
    B --> T[Unit + architecture tests]
    T --> I[SQL / Redis / contract tests]
    I --> S[Security scan + migration compatibility]
    S --> A[Signed immutable artifact]
    A --> M[Reviewed additive migration]
    M --> C[Canary / blue-green compatible deployment]
    C --> G{SLO and reconciliation pass?}
    G -- Yes --> P[Promote]
    G -- No --> R[Stop rollout / restore compatible version]
```

Example CI (GitHub Actions Linux hosted runner with Docker; select approved action commit SHAs for production):

```yaml
name: verify
on: [push, pull_request]
jobs:
  test:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-dotnet@v4
        with:
          dotnet-version: '10.0.x'
      - run: dotnet restore --locked-mode
      - run: dotnet build -c Release --no-restore
      - run: dotnet test -c Release --no-build --logger trx
      - uses: actions/upload-artifact@v4
        if: always()
        with:
          name: test-evidence
          path: '**/TestResults/*.trx'
```

Generate and commit packages.lock.json first (`RestorePackagesWithLockFile=true`); use controlled dependency updates. Add secret/SAST/SCA/container scanning, contract verification, migration tests and environment approvals as separate gates. CI must fail when required tests are skipped or results absent, not merely when compilation fails. Performance/chaos gates run on dedicated representative staging. Use workload identity federation for deployment, least privilege and approval of financial schema changes. Do not deploy from untrusted PR secrets. CI example only verifies tests; release orchestration is a design, not a configured pipeline.

## 06. Enterprise banking scenarios and evolutionary architecture

| Scenario | Authority / consistency | Failure and recovery | Acceptance evidence |
|---|---|---|---|
| Internal transfer | Payments/Ledger local ACID | Duplicate approval or lost response; original identity | Exact legs, actor, receipt, balance |
| Corporate payment approval | Entitlements + immutable instruction | Revoked approver or changed version; deny | Distinct actors and current policy |
| External rail settlement | Durable Saga + rail confirmation | Timeout unknown; query original rail reference | Reservation/capture/release and statement match |
| Customer dashboard | Authorized CQRS view | Stale projection; disclose freshness | Tenant isolation and checkpoint lag |
| Product catalog | EF + HybridCache | Cache outage; bounded fallback | No change to financial authorization |
| Fraud screening | Versioned risk decision | Dependency timeout; defer or deny per policy | Approved decision and policy version |
| End-of-day close | Frozen manifest and run ledger | Missed run or dead job; catch up and investigate | All obligations reconciled before closure |
| Historical statement | Versioned immutable representation | Correction generates new statement version | Effective date, signed totals, access audit |
| Account opening | Customer / account workflow | Duplicate request; durable state and idempotency | Unique ownership and entitlement |
| Reversal | New authorized compensating journal | Duplicate reversal; unique reversal reference | Original history remains intact |
| Disaster recovery | SQL restore + external evidence | Lost recent writes or replayed messages | RPO/RTO measured, no unexplained discrepancies |

### 6.1 Migration path from modular monolith to microservices

```mermaid
flowchart LR
    A[Modular monolith: explicit ports] --> B[Separate worker deployment]
    B --> C[Extract reporting read model]
    C --> D[Extract external integration adapter]
    D --> E[Extract stable autonomous context]
    E --> F[Evaluate ledger / payment boundary redesign]
```

Stage 0: inventory cross-module references and table access; assign owner for every table, API, event and operational dependency. Record baseline p99, change lead time, incidents, cost and coupling. Stage 1: deploy worker separately, preserve shared release compatibility, split credentials and resource budgets. Stage 2: extract derived reporting with outbox and consumer inbox; backfill consistent snapshot and catch up via reliable watermark; shadow compare results. Stage 3: extract rail adapter without changing authority of funds; durable workflow remains with settlement owner; ensure provider reference contract and independent availability. Stage 4: extract stable low-coupling context with own database, identity, deployment, telemetry and on-call. Stage 5: reconsider payment/ledger separation only if local financial invariant redesigned and recovery proven. A shared SQL instance may be acceptable infrastructure, but independently owned databases cannot be written by other services. Do not replace in-process calls with synchronous network calls one-for-one.

Strangler rollout: place stable facade in front; route explicit cohort to new service; shadow reads only, no dual financial writes; backfill with deterministic mapping, compare exact data, freeze source writes/fence old owner, capture final watermark, transfer authority atomically under controlled cutover, then route writes. If rollback necessary, stop/fence new owner and reconcile changes back through an approved reverse migration; never run two authorities simultaneously. Retire old schema only after retention and rollback windows. Use anti-corruption layer to translate legacy models, never require new domain to adopt legacy status codes. Version event and HTTP contracts, maintain compatibility during mixed deployment. An extraction ADR must quantify benefit, latency, distributed consistency, operational cost, staffing, blast radius, recovery and rollback evidence. If evidence fails, keep module local.

### 6.2 Governance and ownership

Architecture council approves invariant and boundary changes; teams own their code, schema, contracts, dependency budgets, runbooks and SLOs. Risk/security owner approves entitlement, PII and fraud controls; database lead approves locking, migration and recovery; SRE approves capacity and rollback; finance owner signs reconciliation policy. ADRs are proposed, accepted, superseded or retired, never retroactively rewritten without history. Track exceptions with expiration and owner; enforce architecture fitness functions in CI. Maintain service catalog, data classification, dependency graph, threat model (STRIDE), API/event registry, ownership map and operational contacts. Measure outcome, not number of services. Require decision review after a serious incident, sustained SLO breach, new legal constraint or significant traffic/domain change.

## 07. Performance, security and operations

### 7.1 Capacity worksheet (illustrative, not benchmark data)

| Input | Assumption | Computation |
|---|---:|---|
| Eligible API load | 800 requests/s | Measure offered and accepted load separately |
| Mean duration | 150 ms | Little's Law L=800×0.15=120 mean in flight |
| CPU per request | 4 ms | 800×0.004=3.2 cores; 70% target needs at least 5 idealized cores |
| SQL calls per request | 1.5 | 1200 calls/s |
| SQL connection occupancy | 25 ms | 1200×0.025=30 mean occupied connections |
| API replicas | 6 + 2 surge | 8×32 admission permits=256 possible concurrent admitted operations, not SQL capacity |
| SQL pools | 2 per replica × 50 max | 8×2×50=800 configured ceiling; not an acceptable default without DB evidence |
| Cache L1 hit | 60% | 800×0.4=320 L2 lookups/s |
| Cache L2 conditional hit | 75% | 320×0.25=80 origin loads/s for cache-eligible traffic only |
| Retry layers | 3, 3 attempts each | Worst case 27 downstream attempts per logical request |
| Event ingress | 500/s | 5 min outage backlog=150000 |
| Consumer capacity | 750/s | Spare 250/s, drain 600 s under constant rates |

Assumptions exclude bursts, correlated failures, contention, GC, retries and deployment skew. Measure resource ceilings at peak and during failure. Little's Law uses steady-state average, not p99. Amdahl: 80% parallelizable on eight processors yields 1/(0.2+0.8/8)=3.33× theoretical speedup. M/M/1 queue model W=1/(mu-lambda) with mu=100/s, lambda=90/s gives mean 100 ms; lambda=99/s gives 1 s; real workloads are not necessarily exponential. Reject load early rather than allow unbounded latency. Scale API based on demand and saturation, cap by shared database and dependency capacity; worker autoscaling considers oldest due age and backlog, not queue count alone. Reserve database budget for settlement and reconciliation. Pool/GC changes require controlled tests. Use allocation profiler, ArrayPool with correct ownership and clearing sensitive bytes, Span/Memory with proper lifetimes, source-generated System.Text.Json, IHttpClientFactory, AsNoTracking/projections and plan-driven indexing; no optimization without measured bottleneck. See Guides 13,14,17–19.

### 7.2 Reliability objectives and telemetry

Proposed SLOs for review, not SLA promises: 99.9% eligible command transport availability over rolling 30 days; 99% authorized receipt reads within 250 ms; 99% local events projected within 30 s; no unexplained financial or authorization discrepancies. Define eligible denominator precisely (valid authorized requests; separate business declines; count overload rejection for eligible calls; exclude approved test traffic). Measure correct business goodput independently. If 10 million eligible requests and target 99.9%, budget 10,000 bad requests; 3,000 bad consume 30%. Burn rate = observed bad fraction / 0.001. 1.44% bad =14.4×; page when both 1h and 5m windows exceed threshold; 6× over 6h/30m is slower page; low traffic needs minimum event policy and independent probes. Financial integrity or security incident pages independently; error budget does not permit missing money. SLA is contract reviewed by legal/service owner, separate from internal SLO.

Use ILogger structured templates and optional Serilog sink, ActivitySource and W3C traceparent, Meter counters/histograms/ObservableGauge with bounded labels. Correlation and event IDs are distinct from idempotency keys. Trace links for async processing; propagate only safe context across trust boundary. Head sampling reduces upstream volume; tail sampling requires complete trace routing and memory limits and cannot recover upstream dropped spans. Metrics not derived solely from sampled traces. Audit and financial evidence must not depend on trace sampling. Use OTLP collector with memory limits, batch, TLS/auth, bounded exporter queue and redaction before exporting; Azure Monitor/Application Insights or Prometheus/Grafana plus trace/log stores. Do not make ledger commit wait for telemetry exporter. Security audit separately protected with retention, access audit and tamper-evidence policy (SQL Ledger optional, not accounting correctness). Never log raw JWT, connection strings, card data, personal IDs or full SQL parameter values. Minimize baggage; deny arbitrary incoming trace baggage. Health: liveness local, readiness bounded essential dependency, startup initialization; shared SQL outage should not trigger restart storm. Health endpoints disclose minimal detail. Separate health of asynchronous obligations from HTTP health.

```yaml
# deploy/otel-collector.yaml -- local illustrative Collector configuration
receivers:
  otlp:
    protocols:
      grpc:
        endpoint: 0.0.0.0:4317
      http:
        endpoint: 0.0.0.0:4318
processors:
  memory_limiter:
    check_interval: 1s
    limit_mib: 256
  batch: {}
exporters:
  debug:
    verbosity: basic
service:
  pipelines:
    traces:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
    metrics:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
```

Use only on isolated lab network with synthetic data; no production debug exporter. Real configuration uses authenticated encrypted OTLP, approved processors and destination retention; validate with pinned Collector version. Set `OTEL_EXPORTER_OTLP_ENDPOINT` to collector endpoint, choose protocol explicitly. Configure ILogger OpenTelemetry export or approved log sink separately if needed; core registers trace and metric pipelines only. Configure Azure Monitor distro as alternative exporter path, avoid duplicate instrumentation. Track Collector dropped records and exporter failure. Query Store aggregated runtime/plan history is not per-request distributed trace; correlate stable query tags and time windows with actual plans, blocking DMVs and Extended Events. No per-request trace ID in SQL query text (plan cache pollution). Use `dotnet-counters monitor -p <pid>`, `dotnet-stack report -p <pid>`, `dotnet-trace collect -p <pid>` and `dotnet-gcdump` on authorized disposable processes; dumps may contain sensitive data. Redis INFO and latency statistics under restricted admin identity; distinguish timeouts from misses. For 1000 rps × 8 spans × 10% retention × 800 bytes ×86400=55.296 GB/day raw traces; logs and metrics additional. Cost estimates depend on compression and vendor billing, not just raw bytes.

### 7.3 Operational runbooks

| Runbook | Detect and contain | Diagnose and recover | Verification / owner |
|---|---|---|---|
| Unknown payment outcome | Stop new-key resubmission | Read authoritative receipt; replay original key/version if allowed | One authorized journal; payments lead |
| Duplicate / mismatch | Freeze affected writes and close runs | Compare manifest, exact legs and provider evidence; approved correction | Zero unexplained discrepancy; finance |
| SQL blocking/deadlock | Bound admission, preserve wait evidence | DMVs, deadlock XEvent, transaction owner; retry victim only | p99 and journal correct; DBA |
| SQL failover | Pause uncertain writes; identify primary | Verify RPO, restore/fence old workers, reconcile external effects | Recovery point and manifest verified; DBA/SRE |
| Redis outage | Disable uncontrolled fallback | Bound origin, circuit break cache, warm gradually | SQL budget and data freshness; SRE |
| Outbox stalled | Alert oldest pending age | Examine claim, fence, dead count; restart or audited redrive | Inbox/effect consistency; worker owner |
| External rail timeout | Keep reservation, mark unknown | Query original provider reference, manual escalation | Capture/release only with evidence; settlement |
| Security incident | Revoke access, preserve evidence | Trace actor, key/token rotation, scope review | No unauthorized effects; security |
| Telemetry blackout | Independent probes | Collector health, queue/exporter config; no fabricated zero errors | Signals restored, audit intact; SRE |
| Performance regression | Halt canary | Compare build, traces, plans, resource metrics; compatible rollback | SLO and reconciliation pass; app lead |
| Missed EOD | Do not close business date | Materialize missed occurrence, resume manifest | All items resolved; operations/finance |
| Failed migration | Stop rollout and writes if required | Inspect drift and compatibility, forward fix or tested restore | N/N-1 compatibility and balances; DBA |

Incident command: assign incident commander, communications and domain owner; capture timeline in UTC plus business date, protect sensitive evidence, distinguish observation from inference, make reversible containment first, verify actual durable state and record corrective actions with deadlines. Postmortem includes trigger, contributing conditions, failed defenses, impact, recovery, verification, ownership and follow-up. Never silently edit ledger data to make a dashboard green.

## 08. Best practices and anti-patterns

| # | Anti-pattern | Corrective standard |
|---|---|---|
| 01 | Microservices by default | Prove extraction benefit and readiness |
| 02 | Layering as folder names only | Enforce compile-time dependency direction |
| 03 | Shared global domain model | Context-owned contracts |
| 04 | Interface for every class | Ports at meaningful change boundaries |
| 05 | Service locator everywhere | Explicit composition root |
| 06 | Singleton DbContext | Scoped or factory-created contexts |
| 07 | Generic CRUD repository for ledger | Explicit posting command |
| 08 | MediatR as mandatory architecture | Optional thin dispatcher |
| 09 | CQRS implies separate databases | Logical CQRS first |
| 10 | Event Sourcing for every entity | Select where authoritative history required |
| 11 | Domain event published before commit | Transactional outbox |
| 12 | Direct cross-module table writes | Owned port or explicit shared kernel |
| 13 | Cross-service distributed ACID assumed | Saga and independent local transactions |
| 14 | Cache used to authorize debit | Conditional SQL update |
| 15 | Redis lock protects ledger alone | Resource-enforced ownership |
| 16 | Floating point money | Currency-specific minor units / exact decimal |
| 17 | Aggregate total is sole proof | Exact per-instruction reconciliation |
| 18 | Self-approval permitted by role | Distinct actor check in transaction |
| 19 | JWT claim equals business entitlement | Trusted identity mapping + current grants |
| 20 | Tenant ID accepted from JSON | Resolve server-side |
| 21 | Global query filter is full security boundary | DB permissions and resource authorization |
| 22 | Direct entity binding | Allowlisted DTO |
| 23 | Validation precheck prevents race | Atomic predicate / constraint |
| 24 | Generic exception maps to decline | Explicit unknown outcome |
| 25 | Retry uses new request key | Same stable identity and canonical payload |
| 26 | Nested retries on all errors | One retry owner and deadline |
| 27 | Hedge financial POST | Only approved safe read hedges |
| 28 | Timeout interpreted as rollback | Verify durable receipt |
| 29 | DLQ treated as success | Unresolved obligation and audited recovery |
| 30 | Timer is durable scheduler | Durable run identity and calendar |
| 31 | Lease expiry stops old worker | Fence at resource |
| 32 | Acknowledge before effect commit | Inbox and effect atomic |
| 33 | Identity allocation = commit order | Reliable watermark / per-stream ordering |
| 34 | Unbounded task fan-out | Admission and bounded concurrency |
| 35 | Cache outage unlimited fallback | Origin bulkhead and controlled rejection |
| 36 | Health liveness checks shared DB | Separate readiness and liveness |
| 37 | Trace ID metric label | Bounded dimensions + exemplars |
| 38 | Operational logs prove financial success | Durable records and reconciliation |
| 39 | Unit mocks prove SQL semantics | Real provider and multi-session tests |
| 40 | Coverage score as sole quality gate | Risk-based evidence and mutation testing |
| 41 | Migration on every replica startup | Separate migration owner |
| 42 | Dual-write financial extraction | Single authority and fenced cutover |
| 43 | Deploy latest floating tags | Locked and signed artifact |
| 44 | Assume rollback after destructive DDL | Compatibility and tested recovery |
| 45 | Financial correction by direct UPDATE | Authorized compensating journal |
| 46 | Close EOD because scheduler succeeded | Manifest and independent reconciliation |
| 47 | Scale app without SQL budget | End-to-end capacity and surge ceiling |
| 48 | Production tests with real customer data | Synthetic / approved masked isolated data |

## 09. Testing and validation strategy

The test pyramid/trophy is a heuristic; prioritize risk. Fast pure domain tests, real SQL/Redis integration, HTTP component tests, contract and architecture checks, selective deployed E2E, performance and chaos. Testcontainers must run real SQL Server, not SQLite substitute for locking. Independent oracle derives expected movements from submitted manifest, not from the same stored procedure. Keep deterministic clocks (TimeProvider for application only; SQL/Redis clocks separate), random seeds, barriers and deadlines. Record first failure, quarantine flaky tests with owner and expiry; never suppress failing financial/security test. Use property-based testing for arithmetic and state sequences, mutation testing for removed boundary checks, snapshot testing for safe contract fields. BenchmarkDotNet microbenchmarks and k6 system tests; record raw distributions and workload. Every test below is proposed evidence, not an executed result.

| ID | Scenario | Expected evidence |
|---|---|---|
| T01 | Positive amount | Accepted intrinsic rule |
| T02 | Zero/negative/excess amount | Rejected before mutation |
| T03 | Same source/destination | Rejected |
| T04 | Exact available funds | Balance zero valid |
| T05 | One cent over funds | No posting |
| T06 | Duplicate submit exact payload | One instruction ID |
| T07 | Duplicate key changed amount | 409, original immutable |
| T08 | Parallel duplicate submit | One durable instruction |
| T09 | Maker tries checker action | Denied even with role |
| T10 | Checker missing scope | HTTP 403 |
| T11 | Expired or wrong audience token | HTTP 401 |
| T12 | Wrong issuer or signature | HTTP 401 |
| T13 | Unknown actor mapping | Denied |
| T14 | Cross-tenant read | No disclosure |
| T15 | Cross-tenant approval | Not found/deny, no effects |
| T16 | Mass assignment | Privileged fields not bound |
| T17 | Concurrent revocation | Linearized entitlement check |
| T18 | Source owner changed | Posting denied |
| T19 | Stale expected version | Conflict |
| T20 | Duplicate approval same actor/version | One posted effect |
| T21 | Different checker replay | Conflict |
| T22 | Competing unaffordable debits | At most one posts |
| T23 | Debit failure injection | Full rollback |
| T24 | Destination capacity exceeded | Full rollback |
| T25 | Lost response logical simulation | Same receipt on replay |
| T26 | Network fault during commit | Resolve original identity |
| T27 | SQL deadlock | Victim rollback; bounded retry |
| T28 | Restricted DB principal | Direct writes denied |
| T29 | SQL injection probe on owned fixture | Parameterized contract unaffected |
| T30 | Outbox event count | One per posted instruction |
| T31 | Two projector claims | Distinct leases or no claim |
| T32 | Expired worker fence | Stale completion denied |
| T33 | Failure after inbox insert | Inbox + projection rollback |
| T34 | Crash after local apply commit | No duplicate effect |
| T35 | Retry exhaustion | Dead obligation visible |
| T36 | Projection rebuild | Exact row equivalence |
| T37 | Projection lag | Explicit freshness, receipt authoritative |
| T38 | Redis outage | Bounded degradation; payment independent |
| T39 | Cache key isolation extension | No cross-tenant disclosure |
| T40 | SQL outage | Controlled unknown response |
| T41 | Overload | Bounded active work, rejection recorded |
| T42 | Worker shutdown | Claims recoverable |
| T43 | Telemetry outage | Financial commit independent |
| T44 | Sensitive telemetry scan | No secrets or PII |
| T45 | Domain dependency check | No provider/framework refs |
| T46 | Application dependency check | No infrastructure reference |
| T47 | Public endpoint policy check | Explicit anonymous allowlist |
| T48 | HTTP and event compatibility | Consumer contracts pass |
| T49 | Empty migration install | All objects and permissions present |
| T50 | N-1 migration upgrade | Data retained, mixed version compatible |
| T51 | Restore test | RPO/RTO measured, reconciliation pass |
| T52 | Load/stress/spike | Goodput, p99 and controlled saturation |
| T53 | Soak | No unbounded resource growth |
| T54 | Canary regression | Rollout halted on breach |
| T55 | External rail timeout extension | Unknown state, hold not released |
| T56 | Duplicate rail confirmation extension | One capture effect |
| T57 | Definitive rejection extension | One release effect |
| T58 | Missed EOD occurrence extension | Durable catch-up |
| T59 | Reconciliation wrong-but-balanced journal | Independent manifest detects mismatch |
| T60 | Extraction cutover extension | One authority, rollback rehearsal |

Record evidence per test: build SHA, schema version, image digest, workload, environment, fixture manifest, actor/tenant, expected outcome, actual durable rows, trace/diagnostic link (restricted), result, owner, reproducibility and known gaps. Test failure injection at every commit and external acknowledgement boundary. For performance regressions compare repeated runs and confidence intervals, avoid comparing different hardware or warmup states; baseline and candidate must meet equal correctness. Chaos experiments require approved scope, blast radius, steady-state hypothesis, stop conditions, observer and recovery owner. No chaos in production without separately approved plan. Financial and security tests are hard gates, not averaged away by pass rate.

## 10. Production readiness checklist

All items require actual evidence and named owner; unchecked means not certified. Core lab does not satisfy these gates by authoring alone.

- [ ] Context map and data ownership approved.
- [ ] Dependency graph verified in CI.
- [ ] Cross-module transaction boundary explicitly approved.
- [ ] Money/currency/rounding and account-type rules approved.
- [ ] Available/booked/held balance semantics implemented.
- [ ] Immutable instruction and approval policy verified.
- [ ] Segregation of duties and current entitlements enforced.
- [ ] Tenant and object-level authorization negative tests pass.
- [ ] Entra issuer/audience/scopes and real token tests pass.
- [ ] Workload identity and least-privilege DB grants verified.
- [ ] Secrets and key rotation/recovery tested.
- [ ] TLS, proxy trust, CORS, CSRF and egress policy reviewed.
- [ ] Threat model and secure SDLC evidence reviewed.
- [ ] Fault injection hooks removed from release interfaces.
- [ ] Unique request identities and payload conflict handling tested.
- [ ] Commit-unknown recovery tested with actual network fault.
- [ ] Concurrent debit and approval invariants verified.
- [ ] Full accounting and independent reconciliation approved.
- [ ] External rail idempotency/status contract verified.
- [ ] Saga reservation/capture/release and compensation tested.
- [ ] Durable outbox/inbox and broker redelivery tested.
- [ ] Job lease, fencing and recovery epoch tested.
- [ ] Poison obligations and operator redrive approved.
- [ ] Projection rebuild/cutover and freshness SLO verified.
- [ ] Cache isolation and bounded origin fallback tested.
- [ ] Retry ownership, deadline and breaker policies approved.
- [ ] Admission, pool and dependency budgets validated under surge.
- [ ] SLI denominators and SLO/error budget approved.
- [ ] Audit independent of sampled telemetry.
- [ ] Redaction, retention and access controls verified.
- [ ] Health checks and deployment probes tested.
- [ ] Collector/exporter failure and telemetry gap alerts tested.
- [ ] Unit, real-provider, contract and architecture tests pass.
- [ ] Load, stress, soak and chaos evidence reviewed.
- [ ] CI locks dependency versions and verifies signed artifacts.
- [ ] Container least privilege and vulnerability scans reviewed.
- [ ] Migration ownership and N-1 compatibility tested.
- [ ] Backups encrypted and restores demonstrated.
- [ ] RPO/RTO and failover reconciliation approved.
- [ ] Canary and compatible rollback procedure rehearsed.
- [ ] Business calendar and missed-occurrence recovery verified.
- [ ] End-of-day manifest and closure approval implemented.
- [ ] Operational runbooks, alert ownership and escalation staffed.
- [ ] Extraction decision includes single-authority cutover proof.
- [ ] Architecture, security, DBA, SRE and finance owners sign release.

## 11. Architecture Decision Records — consolidated register

The following register consolidates the preceding guides as proposed defaults, not approved enterprise policy. Relative links resolve when all handbook Markdown files are kept together. Each earlier guide retains its original decision history; this capstone resolves their application to the shared example rather than claiming their distinct laboratory schemas are interchangeable.

| Guide / ADR | Decision adopted in capstone | Evidence gate |
|---|---|---|
| [Guide 01: Architecture & design patterns](architecture-design-patterns-decision-guide.md) / BE-001 | Modular monolith, inward dependencies, ports and slices | Dependency tests and explicit boundaries |
| [Guide 02: Domain-driven design](../../software-design/decision-guides/domain-driven-design-decision-guide.md) / BE-002 | Context language, aggregate invariants and explicit policies | Context map and business invariant tests |
| [Guide 03: SOLID](../../software-design/decision-guides/solid-software-design-principles-decision-guide.md) / BE-003 | Selective abstractions and cohesive change boundaries | Reference graph and focused behavior tests |
| [Guide 04: OO and functional design](../../software-design/decision-guides/object-oriented-functional-design-decision-guide.md) / BE-004 | Pure rules with imperative transaction shell | Deterministic decisions and state transition tests |
| [Guide 05: DI and IoC](../../software-design/decision-guides/dependency-injection-ioc-decision-guide.md) / BE-005 | Composition root, explicit lifetimes and scoped ownership | Scope validation and disposal tests |
| [Guide 06: API architecture](api-design-architecture-decision-guide.md) / BE-006 | REST/OpenAPI default, stable identity and contract | HTTP contract and authorization tests |
| [Guide 07: Data access](application-data-access-patterns-decision-guide.md) / BE-007 | EF projected reads, Dapper/SQL for specialized writes | Real provider, plan and permission tests |
| [Guide 08: Transactions](application-transaction-management-decision-guide.md) / BE-008 | Explicit ownership, short local ACID, durable receipt | Rollback, replay and commit-unknown tests |
| [Guide 09: CQRS](cqrs-command-processing-decision-guide.md) / BE-009 | Logical command/query separation, selective materialization | Projection lag and rebuild tests |
| [Guide 10: Events and Event Sourcing](domain-events-event-sourcing-decision-guide.md) / BE-010 | Transactional integration events, selective authoritative streams | Replay and compatibility evidence |
| [Guide 11: Validation](application-validation-decision-guide.md) / BE-011 | Layered validation, atomic mutable-state enforcement | Boundary and TOCTOU tests |
| [Guide 12: Errors](exception-handling-error-contracts-decision-guide.md) / BE-012 | Expected Result, sanitized Problem Details, unknown outcome | Exception translation and response loss tests |
| [Guide 13: Caching](application-caching-strategy-decision-guide.md) / BE-013 | Derived data only, explicit TTL and bounded fallback | Stale-fill, isolation and outage tests |
| [Guide 14: Concurrency](concurrency-asynchronous-programming-decision-guide.md) / BE-014 | Native async, bounded work, resource-side fences | Forced interleaving and SQL session tests |
| [Guide 15: Jobs](background-jobs-scheduling-decision-guide.md) / BE-015 | Durable obligations, lease/fence, calendar manifests | Restart, misfire and redrive tests |
| [Guide 16: Security](application-security-decision-guide.md) / BE-016 | Entra, least privilege, resource authorization, maker-checker | Negative identity and entitlement tests |
| [Guide 17: Observability](application-observability-decision-guide.md) / BE-017 | Portable OTel, bounded telemetry, independent business evidence | Alert, redaction and blackout tests |
| [Guide 18: Testing](software-testing-strategy-decision-guide.md) / BE-018 | Risk-based real-provider verification and CI gates | Reconciliation and repeatable test artifacts |
| [Guide 19: Performance and resilience](performance-resilience-decision-guide.md) / BE-019 | Measured optimization, bounded retries and admission | Load, fault and capacity evidence |

### ADR-BE-020 — Adopt a modular enterprise banking reference architecture with evolutionary service boundaries

**Status:** Proposed. **Context:** The handbook needs a consistent baseline that preserves monetary integrity and security while supporting growth, separate teams and independently scaled workloads. Prior labs isolate individual concepts; their schemas, authorization policies and transaction assumptions differ. This capstone chooses one coherent synthetic fixture rather than combining those schemas literally.

**Decision:** Begin with explicit bounded-context modules, inward dependencies, vertical use-case slices, and separate API/worker host roles as needed. Preserve Payments/Ledger local consistency in one SQL ownership seam. Use state-based command persistence and journal; selective CQRS and Event Sourcing only when warranted. Direct use-case dispatch default, MediatR optional. EF Core projected reads, Dapper procedure commands, strict tenant/actor mapping and maker-checker revalidation, stable idempotency and atomic posting/outbox. Derived Redis/HybridCache catalog reads only in core. Durable local projector with lease and fence; remote broker and Saga separate designs. Use portable telemetry and independent reconciliation; CI tests real providers, migrations, security, failure and performance. Extract contexts through a fenced single-authority cutover when benefit and operations are demonstrated.

**Alternatives:** Microservices-first (rejected for current baseline: cross-owner financial consistency and operations cost without measured benefit); unstructured layered monolith (rejected: implicit shared writes and change coupling); universal Event Sourcing (rejected: permanent schema/replay burden without specific requirement); cache-authoritative balances (rejected: financial correctness); distributed transaction across rail (rejected: cannot assume participation or atomic external effect); generic retry and hedging of writes (rejected: ambiguous duplicate effects).

**Consequences:** Explicit shared kernel for Payments/Ledger requires coordinated change; constrained procedures improve enforcement but tie hot path to SQL Server. Worker/reader may lag; communicate freshness. More durable evidence and operational governance than a CRUD sample. Some overload traffic must be rejected; security or external unknown outcomes may block otherwise available operations. Separate ownership reduces extraction risk but does not eliminate distributed consistency work. Requires approved full accounting, risk and settlement design before actual money.

**Review triggers:** sustained SLO breach, independent release need, measured scaling imbalance, regulatory change, data sovereignty requirement, repeated shared-process incidents, dependency change, or major .NET/SQL upgrade. **Owners:** architecture lead, application lead, DBA, security, SRE, finance/risk and settlement owner. **Approval evidence:** test matrix, threat model, independently reconciled manifest, migration/recovery proof, performance baseline, runbooks and named ownership. **Rollback:** stop rollout, maintain one write authority, preserve evidence, use compatible artifact or controlled forward fix; reconcile before reopening.

### ADR template for Phase 03

Title, status, owner, date, business problem, current measured evidence, invariants and data owner, options, decision, consistency and failure model, security/privacy, latency/capacity, migration and rollback, operational cost, verification, residual risks, approval and revisit triggers. Record superseding ADR, not silent edits. For extraction add independent deployability, contract versioning, data ownership, partition/failure behavior, idempotency, recovery and single-authority cutover evidence.

## 12. Official references and further reading

Selected Microsoft pages researched in this turn: R01–R04, R08 and R09 (DDD, service boundaries, outbox, HybridCache, EF connection resiliency). Remaining links are official documentation starting points; not every URL, version or package patch was individually verified. Some architecture articles use older sample runtime versions; apply their patterns, not their package baselines. Check .NET 10-specific APIs and supported dependencies before running the code.

| Ref | Documentation |
|---|---|
| R01 | [DDD-oriented microservice](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/ddd-oriented-microservice) |
| R02 | [Tactical DDD](https://learn.microsoft.com/en-us/azure/architecture/microservices/model/tactical-ddd) |
| R03 | [Microservices architecture style](https://learn.microsoft.com/en-us/azure/architecture/guide/architecture-styles/microservices) |
| R04 | [Subscribing to events and outbox](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/multi-container-microservice-net-applications/subscribe-events) |
| R05 | [Common web application architectures](https://learn.microsoft.com/en-us/dotnet/architecture/modern-web-apps-azure/common-web-application-architectures) |
| R06 | [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs) |
| R07 | [Event Sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing) |
| R08 | [HybridCache in ASP.NET Core 10](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/hybrid?view=aspnetcore-10.0) |
| R09 | [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) |
| R10 | [Saga distributed transactions](https://learn.microsoft.com/en-us/azure/architecture/reference-architectures/saga/saga) |
| R11 | [Strangler Fig pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/strangler-fig) |
| R12 | [Anti-corruption layer](https://learn.microsoft.com/en-us/azure/architecture/patterns/anti-corruption-layer) |
| R13 | [Domain events](https://learn.microsoft.com/en-us/dotnet/architecture/microservices/microservice-ddd-cqrs-patterns/domain-events-design-implementation) |
| R14 | [Dependency injection](https://learn.microsoft.com/en-us/dotnet/core/extensions/dependency-injection) |
| R15 | [C# 14 what's new](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14) |
| R16 | [ASP.NET Core 10 Minimal APIs](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/minimal-apis?view=aspnetcore-10.0) |
| R17 | [ASP.NET Core error handling](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/error-handling?view=aspnetcore-10.0) |
| R18 | [ASP.NET Core validation](https://learn.microsoft.com/en-us/aspnet/core/mvc/models/validation?view=aspnetcore-10.0) |
| R19 | [JWT Bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0) |
| R20 | [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0) |
| R21 | [Microsoft identity platform access tokens](https://learn.microsoft.com/en-us/entra/identity-platform/access-tokens) |
| R22 | [Managed identities](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview) |
| R23 | [Key Vault authentication](https://learn.microsoft.com/en-us/azure/key-vault/general/authentication) |
| R24 | [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions) |
| R25 | [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency) |
| R26 | [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying) |
| R27 | [EF Core advanced performance](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics) |
| R28 | [EF Core testing](https://learn.microsoft.com/en-us/ef/core/testing/) |
| R29 | [Applying migrations](https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/applying) |
| R30 | [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16) |
| R31 | [SQL Server Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?view=sql-server-ver16) |
| R32 | [SQL Server Ledger](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview?view=sql-server-ver16) |
| R33 | [SQL Server backup and restore](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/back-up-and-restore-of-sql-server-databases?view=sql-server-ver16) |
| R34 | [Hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0) |
| R35 | [BackgroundService .NET 10 change](https://learn.microsoft.com/en-us/dotnet/core/compatibility/extensions/10.0/backgroundservice-executeasync-task) |
| R36 | [Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels) |
| R37 | [HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience) |
| R38 | [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0) |
| R39 | [.NET OpenTelemetry](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-with-otel) |
| R40 | [Azure Monitor OpenTelemetry](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-enable) |
| R41 | [Health checks](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/health-checks?view=aspnetcore-10.0) |
| R42 | [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) |
| R43 | [Containerize a .NET app](https://learn.microsoft.com/en-us/dotnet/core/docker/build-container) |
| R44 | [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/) |
| R45 | [Reliability design patterns](https://learn.microsoft.com/en-us/azure/architecture/patterns/category/resiliency) |
| R46 | [Testcontainers for .NET](https://dotnet.testcontainers.org/) |
| R47 | [OpenTelemetry Collector](https://opentelemetry.io/docs/collector/) |
| R48 | [Redis documentation](https://redis.io/docs/latest/) |
| R49 | [Polly](https://www.pollydocs.org/) |
| R50 | [k6 documentation](https://grafana.com/docs/k6/latest/) |
| R51 | [BenchmarkDotNet](https://benchmarkdotnet.org/) |
| R52 | [RFC 9457 Problem Details](https://www.rfc-editor.org/rfc/rfc9457) |
| R53 | [OWASP API Security](https://owasp.org/API-Security/) |
| R54 | [Dapper](https://github.com/DapperLib/Dapper) |

**Related handbook:** [Phase 02 roadmap](../../roadmaps/enterprise-engineering/02-backend-engineering-roadmap.md), [master roadmap](../../roadmaps/enterprise-engineering/README.md), [SQL Server enterprise architecture](../../databases/sql-server/enterprise-database-architecture-decision-guide.md), [SQL Server transactions](../../databases/sql-server/transactions-isolation-concurrency-decision-guide.md), [SQL Server security](../../databases/sql-server/database-security-access-control-decision-guide.md), [SQL Server HA/DR](../../databases/sql-server/high-availability-disaster-recovery-decision-guide.md). Guide 01–19 links are in Section 11.

**Verification status:** this is authored reference material. The environment lacks .NET SDK, Docker and sqlcmd. No compilation, live SQL execution, Redis tests, Entra authentication, Collector validation, Mermaid rendering, load or chaos tests were performed. Code is assembled as a teaching fixture; exact versions, SQL and runtime behavior need validation in an isolated environment. The target solution tree includes extension projects not delivered as executable files. The local projector is not a broker implementation. Full external settlement, reservations, general ledger, risk screening, business calendar, production identity/entitlement mapping, separate worker deployment, durable audit infrastructure, online projection rebuild and production CI/CD remain implementation work. Synthetic SGD limits, fixed tenant mapping, 30-second leases, 32 admission permits, proposed SLOs and architecture decisions are illustrative assumptions, not production defaults. Structural validation only; no fabricated benchmark results or certification.

**Phase 02 completion criterion:** all 20 decision guides authored; runtime mastery, implementation acceptance and release approval remain separate. Next phase: Distributed Systems Engineering (18 planned guides), beginning with distributed-system fundamentals, failure models, time, ordering and consistency. Carry forward the same payment identities, local authority, contracts, failure/reconciliation evidence and ADR discipline.
