---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Enterprise Database Architecture — Decision Guide

> SQL Server Engineering Handbook | Guide 14 of 14 | Architecture capstone

**Status:** Proposed engineering reference · **Baseline:** SQL Server 2022 (16.x), compatibility level 160 · **Audience:** architects, developers, DBAs, platform engineers, security and reliability teams.

**Scope:** Translate business requirements into defensible data architecture decisions and executable verification contracts. Azure Architecture Center references describe portable patterns; Azure-specific capabilities are not assumed to exist in SQL Server. All financial data and targets are synthetic. The labs are teaching models, not a certified banking product. SQL examples require execution in an isolated disposable environment; no live SQL Server or Mermaid renderer was available for validation.

## 01. Core principles and mental models

### 1.1 Architecture begins with invariants

- Identify the authoritative owner of every business fact, the party authorized to change it, and the evidence necessary to reconstruct it.
- Define invariants before selecting storage: balanced journal entries per currency, no duplicate financial effect for a request, no unauthorized tenant access, no unauthorized overdraft, and auditable corrections.
- Place invariants requiring immediate consistency inside a single local transaction wherever possible. Do not use asynchronous projections to authorize debits.
- Separate logical ownership from physical deployment: independent schemas can implement bounded contexts in a single database; they do not automatically constitute independently deployable services.
- Treat latency, throughput, durability, confidentiality, locality and recoverability as measurable requirements, not technology labels.
- Prefer the simplest architecture that meets measured requirements. Split deployments only for demonstrated ownership, scaling, security, availability or lifecycle needs.

### 1.2 Domain-driven design (DDD)

A bounded context defines a coherent vocabulary, model and ownership boundary. An aggregate defines a consistency boundary for a set of entities and value objects; it is not necessarily a table or an entire database. A payment instruction, a booked journal and a settlement batch have different lifecycles. An account identifier is an entity identity; currency and monetary amount are value objects. Domain commands express intent (`PostTransfer`), events express committed facts (`TransferPosted`), queries return information without changing business state.

| Context | Authoritative facts | Invariants | Public contract |
|---|---|---|---|
| Customer | Customer profile, identity references | Verified ownership and consent | Customer lookup / CustomerUpdated |
| Payments | Instruction, external reference, workflow state | Stable request identity and legal transitions | SubmitPayment / PaymentAccepted |
| Ledger | Accounts, journals, postings | Balanced currency groups; append-only corrections | PostJournal / JournalPosted |
| Settlement | Clearing obligations, batches | Exact reconciliation by rail and currency | CloseBatch / SettlementCompleted |
| Reporting | Derived facts and dimensions | Declared freshness and lineage | Read-only reports |
| Compliance | Policy decisions and evidence | Retention, restricted access and provenance | RecordDecision / ComplianceDecisionRecorded |

Payment orchestration must not write ledger tables directly across service boundaries. For a modular monolith, a payment module may invoke the ledger API within the same transaction. If independently deployed, it sends a stable command and observes a durable outcome. An accepted instruction is not necessarily settled funds.

### 1.3 Workload archetypes

OLTP prioritizes concurrent short, selective operations; OLAP prioritizes scanning and aggregating large historical datasets; HTAP combines transactional and analytical access paths with a common or near-real-time data substrate. SQL Server rowstore plus nonclustered columnstore can support operational analytics, but CPU, memory, logging and I/O are still shared. A separate warehouse is justified by workload isolation, historical transformations, cross-source analytics or independent retention.

CQRS separates command and query models, even within one database. It does not require a message broker or event sourcing. Event sourcing makes an ordered stream of domain events the authority; projections can be rebuilt. An outbox is a publication mechanism, not inherently an event store. Temporal tables track system-time row versions, not business intent. SQL Server ledger tables provide tamper evidence, not automatic double-entry accounting.

### 1.4 Synthesis of Guides 01–13

| Guide | Architectural requirement | Evidence at design review |
|---|---|---|
| [01 Programmability](sql-server-programmability-decision-guide.md) | Procedures for operations, views/functions for composable reads, constraints for declarative rules | API contracts and permission tests |
| [02 Indexing](sql-server-indexing-decision-guide.md) | Workload-driven access paths | Measured read/write cost and index inventory |
| [03 Query optimization](sql-server-query-optimization-decision-guide.md) | Plan quality and regression controls | Query Store comparison and actual plans |
| [04 Concurrency](sql-server-transactions-isolation-concurrency-decision-guide.md) | Explicit transaction and isolation design | Two-session invariant tests |
| [05 Modeling](sql-server-database-design-data-modeling-decision-guide.md) | Normalized authority, tenant-aware keys | ER model, constraints and reconciliation |
| [06 Error handling](sql-server-error-handling-transaction-management-decision-guide.md) | Ownership-aware rollback and idempotency | Failure injection and ambiguous commit tests |
| [07 Security](sql-server-database-security-access-control-decision-guide.md) | Least privilege and independent key custody | Negative access tests and audit evidence |
| [08 Temporary data](sql-server-temporary-data-query-materialization-decision-guide.md) | Explicit lifetime and materialization boundaries | Plans, tempdb measurements, durable checkpoints |
| [09 Scalability](sql-server-data-partitioning-scalability-decision-guide.md) | Lifecycle partitioning and measured sharding | Partition inventory and routing tests |
| [10 Integration](sql-server-database-integration-patterns-decision-guide.md) | Reliable change delivery and deduplication | Replay, gap and reconciliation tests |
| [11 Observability](sql-server-database-observability-troubleshooting-decision-guide.md) | Correlated telemetry and runbooks | SLI dashboard and incident drill |
| [12 DevOps](sql-server-database-devops-schema-evolution-decision-guide.md) | Compatible, versioned deployment | Upgrade and rollback rehearsal |
| [13 HA/DR](sql-server-high-availability-disaster-recovery-decision-guide.md) | Independent recovery and exclusive writer | Restore and failover evidence |

## 02. Architecture and internal mechanisms

### 2.1 Reference deployment

```mermaid
flowchart TB
    U[Channels and authenticated clients] --> API[API gateway and identity]
    API --> P[Payment orchestration]
    API --> Q[Authorized query API]
    P --> L[Ledger command API]
    subgraph Core[Transactional SQL Server boundary]
        L --> J[(Journal and postings)]
        L --> B[(Balance projection)]
        L --> O[(Transactional outbox)]
    end
    O --> R[Relay]
    R --> M[Durable message broker]
    M --> I[Consumer inbox and projection]
    I --> Q
    M --> S[Settlement workflow]
    J --> C[CDC extraction]
    C --> W[(Analytical warehouse)]
    S --> X[External clearing rail]
    W --> F[Financial reconciliation]
    S --> F
```

The primary ledger is the source of accounting truth. The balance table is a synchronously maintained operational projection and must reconcile with posted entries. Reporting and warehouse copies are derived. The relay publishes after source commit and may publish more than once. Consumers acknowledge after a local durable transaction. The external rail has its own authority and cannot participate in a local SQL transaction by assumption.

### 2.2 Deployment evolution

```mermaid
flowchart LR
    A[Modular monolith] --> B[Schema owned modules]
    B --> C[Explicit integration contracts]
    C --> D{Measured independent deployment need?}
    D -->|No| E[Keep local transactions]
    D -->|Yes| F[Extract bounded context]
    F --> G[Own database and lifecycle]
    G --> H[Outbox inbox and reconciliation]
```

A database per service means exclusive logical ownership, not necessarily a dedicated server per service. Co-hosted databases still share instance resources and failure domains. A shared database can be the best choice for a cohesive team and strong invariants, provided direct cross-module writes and ungoverned schema coupling are prevented. Independent services cannot assume cross-database joins, foreign keys or transactions are available across their stores. SQL Server foreign keys do not span databases.

### 2.3 Accounting model

```mermaid
erDiagram
    TENANT ||--o{ ACCOUNT : owns
    TENANT ||--o{ JOURNAL : owns
    JOURNAL ||--|{ POSTING : contains
    ACCOUNT ||--o{ POSTING : receives
    JOURNAL ||--|| REQUEST_RECEIPT : records
    JOURNAL ||--|| OUTBOX : emits
    ACCOUNT ||--|| BALANCE : projects
```

Use signed amounts with an explicitly documented accounting convention. The lab models customer funds as positive balances and transfer legs as negative source and positive destination. Production general ledgers require chart of accounts, account normal balance conventions, currencies, accounting periods, effective dates, posting rules, authorization and external settlement. Never sum unlike currencies into one monetary total. Foreign exchange requires separately balanced currency legs, rate provenance and appropriate clearing accounts.

Journal corrections are new authorized reversal or adjustment entries referencing the original journal. Do not overwrite posted accounting history. Enforce through controlled posting APIs, restricted DML, audit and reconciliation; an ordinary table is not intrinsically immutable. SQL Server 2022 ledger features can add tamper evidence and require independent digest verification; they do not prove business authorization or accounting balance.

### 2.4 Distributed consistency and event sourcing

```mermaid
sequenceDiagram
    participant C as Command service
    participant D as SQL authority
    participant R as Relay
    participant B as Broker
    participant P as Projection consumer
    C->>D: Begin and validate request
    C->>D: Commit journal and outbox
    D-->>C: Durable outcome
    R->>D: Claim event with lease
    R->>B: Publish stable EventId
    B-->>R: Acknowledge publication
    R->>D: Mark published with lease token
    B->>P: Deliver event
    P->>P: Commit inbox and projection
    P-->>B: Acknowledge delivery
```

Delivery is generally at least once; deduplication guarantees only the covered local effect. Order per aggregate via explicit version and unique stream key, not global identity or timestamps. Concurrent identity allocation is not commit order. For event sourcing use `(TenantId, AggregateId, Version)` as unique stream identity, expected-version checks, deterministic reducers, schema versioning and snapshots that are disposable optimizations. Consumers must handle gaps, duplicates and stale versions; a replay may not repeat external side effects.

For cross-service transfers use durable saga state and idempotent reservations, settlement and compensations. A timeout is not proof that a remote operation failed. Query the durable remote receipt before releasing funds. Two-phase commit is an option only for supported participants with approved availability and operational coupling; it does not turn arbitrary HTTP calls into atomic operations.

### 2.5 Tenancy, sovereignty and governance

```mermaid
flowchart TB
    A[Authenticated tenant request] --> D[Tenant directory and policy]
    D --> S1[Approved region A stamp]
    D --> S2[Approved region B stamp]
    S1 --> X1[(Shared tenant database)]
    S1 --> X2[(Dedicated tenant database)]
    S2 --> X3[(Regional tenant database)]
    X1 --> B1[Approved backup and DR region A]
    X2 --> B1
    X3 --> B2[Approved backup and DR region B]
```

Separate control plane (directory, provisioning, policy, versions) from data plane (financial processing). Determine permitted storage, processing, replication, backup, key custody, telemetry and administrator access locations for each data class. Residency concerns location; sovereignty includes applicable jurisdiction and control. Legal and compliance specialists must approve region choices, retention and cross-border transfers. No specific jurisdictional compliance is asserted here.

| Governance asset | Minimum metadata |
|---|---|
| Dataset | Owner, steward, classification, purpose, residency, retention |
| Event contract | Producer, consumer, schema version, compatibility, PII policy |
| Tenant route | Tenant, stamp, epoch, permitted regions, lifecycle status |
| Access grant | Principal, role, justification, approver, expiry |
| Recovery evidence | Backup identity, key dependencies, restore test, RPO/RTO |
| Data lineage | Source, transform version, checkpoint, target and reconciliation |

## 03. Capability comparison matrices

| Workload | Rowstore OLTP | Separate OLAP | HTAP with NCCI |
|---|---|---|---|
| Authority | Operational | Derived | Operational |
| Access | Selective seeks, small writes | Scans and aggregations | Mixed access paths |
| Freshness | Transactional | Pipeline-dependent | Current committed data under chosen isolation |
| Isolation | Shared OLTP resources | Independent compute possible | Shared resources |
| Cost | Index maintenance | ETL, duplicate storage | Additional index and write cost |
| Choose when | Strong transactional needs | Complex historical analysis | Bounded operational analytics |

| Dimension | Modular monolith | Shared database services | Database per service |
|---|---|---|---|
| Deployment | Coordinated | Often coupled | Independently versioned possible |
| Local ACID | Straightforward | Possible but coupled | Within each service |
| Cross-context joins | Controlled | Easy, risky coupling | API or projection |
| Blast radius | Larger | Shared data failure domain | Depends on infrastructure |
| Operations | Simpler | Medium | Higher: fleet, messaging, recovery |
| Typical fit | Cohesive domain/team | Transitional architecture | Mature independent ownership |

| Pattern | Authoritative model | Read freshness | Cost / caution |
|---|---|---|---|
| CRUD | Current relational state | Transactional | History requires additional design |
| CQRS same database | Write tables | Can be synchronous | Separate interfaces, shared resources |
| CQRS async | Write store | Eventual | Projection lag and replay |
| Event sourcing | Ordered domain stream | Projection-dependent | Versioning, replay and storage |
| Temporal | Current table plus history | Current/system-time | Not domain events |
| CDC | Source rows | Capture lag | Retention and checkpoint validity |

| Tenant model | Isolation | Restore granularity | Fleet complexity |
|---|---|---|---|
| Shared tables | Logical policies | Shared database | Low |
| Schema per tenant | Logical schema | Shared database | Medium |
| Database per tenant | Database boundary | Per database | High |
| Dedicated stamp | Compute and data boundary | Stamp / database | Very high |

| Consistency technique | Suitable invariant | Limitation |
|---|---|---|
| Constraint | Single-row / key / FK | Not arbitrary cross-row sum |
| Atomic transaction | Local multi-row invariant | Contention and scope |
| RCSI | Statement-consistent reads | Not transaction snapshot |
| SNAPSHOT | Multi-statement stable read | Write skew possible |
| SERIALIZABLE | Predicate-level invariants | Range locking and retry cost |
| Optimistic version | Detached edit / stream append | Conflict handling |
| Saga | Long-lived distributed workflow | Intermediate states, compensation |
| Distributed transaction | Supported resource managers | Availability and coordination coupling |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Identify invariant and owner] --> B{Must changes commit together?}
    B -->|Yes| C[Keep in one local transactional boundary]
    B -->|No| D[Define asynchronous contract and freshness]
    C --> E{Independent scale or lifecycle required?}
    E -->|No| F[Modular relational architecture]
    E -->|Yes| G[Revisit aggregate boundaries before splitting]
    D --> H{Need historical intent as authority?}
    H -->|Yes| I[Evaluate event sourcing]
    H -->|No| J[State model plus outbox or CDC]
    G --> K[Measure and document ADR]
    F --> K
    I --> K
    J --> K
```

```mermaid
flowchart TD
    A[Slow or growing workload] --> B[Measure plans waits and capacity]
    B --> C{Selective query issue?}
    C -->|Yes| D[Optimize query and indexes]
    C -->|No| E{Historical lifecycle issue?}
    E -->|Yes| F[Partition and archive]
    E -->|No| G{Analytical interference?}
    G -->|Yes| H[Evaluate columnstore or separate OLAP]
    G -->|No| I{Isolation or capacity ceiling proven?}
    I -->|Yes| J[Evaluate tenant stamps or sharding]
    I -->|No| K[Improve existing topology]
```

Decision sequence: quantify service-level targets and correctness; classify data and residency; choose owner and transaction boundary; choose tenancy; select read/integration model; design physical storage; estimate capacity; design security and recovery; test failure cases; approve ADR. Re-evaluate after measured thresholds are exceeded, not because of fashion or row count alone.

## 05. Practical implementation examples

### 5.1 Laboratory A — prerequisites and schema

Run in SSMS or sqlcmd with `GO` batch support, using a disposable SQL Server 2022 Developer instance. Use an account authorized to create a new database. The setup intentionally fails if the database exists; do not overwrite existing databases. Execute subsequent batches only after setup succeeds. No real customer information. All transactions are same-currency, same-tenant internal transfers. The lab is single database, with separate schemas to illustrate ownership. Procedures own their transaction; use a fresh session with implicit transactions OFF. The security lab limits exposure but does not implement a complete authentication gateway.

```sql
USE master;
GO
IF DB_ID(N'EnterpriseArchitectureLab') IS NOT NULL
    THROW 51000, 'Lab database already exists; stop setup.', 1;
GO
CREATE DATABASE EnterpriseArchitectureLab;
GO
ALTER DATABASE EnterpriseArchitectureLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE EnterpriseArchitectureLab SET QUERY_STORE = ON;
GO
USE EnterpriseArchitectureLab;
GO
SET IMPLICIT_TRANSACTIONS OFF;
GO
CREATE SCHEMA bank AUTHORIZATION dbo;
GO
CREATE SCHEMA integration AUTHORIZATION dbo;
GO
CREATE SCHEMA reporting AUTHORIZATION dbo;
GO
CREATE SCHEMA security AUTHORIZATION dbo;
GO
CREATE TABLE bank.Tenant (
    TenantId int NOT NULL PRIMARY KEY,
    TenantName nvarchar(100) NOT NULL
);
CREATE TABLE bank.Account (
    TenantId int NOT NULL,
    AccountId bigint NOT NULL,
    Currency char(3) NOT NULL,
    CONSTRAINT PK_Account PRIMARY KEY (TenantId, AccountId),
    CONSTRAINT UQ_AccountCurrency UNIQUE (TenantId, AccountId, Currency),
    CONSTRAINT FK_Account_Tenant FOREIGN KEY (TenantId) REFERENCES bank.Tenant(TenantId)
);
CREATE TABLE bank.Balance (
    TenantId int NOT NULL,
    AccountId bigint NOT NULL,
    Amount decimal(19,4) NOT NULL CHECK (Amount >= 0),
    CONSTRAINT PK_Balance PRIMARY KEY (TenantId, AccountId),
    CONSTRAINT FK_Balance_Account FOREIGN KEY (TenantId, AccountId)
        REFERENCES bank.Account(TenantId, AccountId)
);
CREATE TABLE bank.Journal (
    TenantId int NOT NULL,
    JournalId uniqueidentifier NOT NULL,
    RequestId uniqueidentifier NOT NULL,
    SourceAccountId bigint NOT NULL,
    DestinationAccountId bigint NOT NULL,
    Currency char(3) NOT NULL,
    Amount decimal(19,4) NOT NULL CHECK (Amount > 0),
    PostedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
    CONSTRAINT PK_Journal PRIMARY KEY (TenantId, JournalId),
    CONSTRAINT UQ_Journal_Request UNIQUE (TenantId, RequestId),
    CONSTRAINT UQ_Journal_Currency UNIQUE (TenantId, JournalId, Currency),
    CONSTRAINT CK_Journal_Accounts CHECK (SourceAccountId <> DestinationAccountId),
    CONSTRAINT FK_Journal_Source FOREIGN KEY (TenantId, SourceAccountId, Currency)
        REFERENCES bank.Account(TenantId, AccountId, Currency),
    CONSTRAINT FK_Journal_Destination FOREIGN KEY (TenantId, DestinationAccountId, Currency)
        REFERENCES bank.Account(TenantId, AccountId, Currency)
);
CREATE TABLE bank.Posting (
    TenantId int NOT NULL,
    JournalId uniqueidentifier NOT NULL,
    LineNo tinyint NOT NULL CHECK (LineNo IN (1,2)),
    AccountId bigint NOT NULL,
    Currency char(3) NOT NULL,
    SignedAmount decimal(19,4) NOT NULL CHECK (SignedAmount <> 0),
    CONSTRAINT PK_Posting PRIMARY KEY (TenantId, JournalId, LineNo),
    CONSTRAINT FK_Posting_Journal FOREIGN KEY (TenantId, JournalId, Currency)
        REFERENCES bank.Journal(TenantId, JournalId, Currency),
    CONSTRAINT FK_Posting_Account FOREIGN KEY (TenantId, AccountId, Currency)
        REFERENCES bank.Account(TenantId, AccountId, Currency)
);
CREATE TABLE integration.Outbox (
    EventId uniqueidentifier NOT NULL PRIMARY KEY,
    TenantId int NOT NULL,
    JournalId uniqueidentifier NOT NULL,
    EventType varchar(60) NOT NULL,
    SchemaVersion int NOT NULL CHECK (SchemaVersion > 0),
    Payload nvarchar(max) NOT NULL CHECK (ISJSON(Payload)=1),
    CreatedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
    PublishedAt datetime2(3) NULL,
    LeaseToken uniqueidentifier NULL,
    LeaseUntil datetime2(3) NULL,
    Attempts int NOT NULL DEFAULT 0,
    CONSTRAINT UQ_Outbox_Journal UNIQUE (TenantId, JournalId),
    CONSTRAINT FK_Outbox_Journal FOREIGN KEY (TenantId, JournalId)
        REFERENCES bank.Journal(TenantId, JournalId)
);
CREATE INDEX IX_Posting_Account ON bank.Posting(TenantId, AccountId)
    INCLUDE (Currency, SignedAmount);
CREATE INDEX IX_Outbox_Pending ON integration.Outbox(CreatedAt, EventId)
    INCLUDE (LeaseUntil) WHERE PublishedAt IS NULL;
INSERT bank.Tenant VALUES (1,N'Tenant A'),(2,N'Tenant B');
INSERT bank.Account VALUES (1,101,'SGD'),(1,102,'SGD'),(2,101,'SGD'),(2,102,'SGD');
INSERT bank.Balance VALUES (1,101,1000),(1,102,500),(2,101,700),(2,102,300);
-- Explicit opening snapshot for lab reconciliation; production opening balances
-- should be represented by authorized opening journal postings.
SELECT TenantId, AccountId, Amount INTO bank.OpeningBalance FROM bank.Balance;
ALTER TABLE bank.OpeningBalance ADD PRIMARY KEY (TenantId, AccountId);
GO
```

### 5.2 Laboratory B — atomic, idempotent ledger command

`sp_getapplock` serializes request IDs, then two point updates acquire account locks in deterministic ascending account order. All writers must obey this protocol. The idempotency identity is tenant plus request ID; equality of the typed command fields is checked before replay. Use `THROW` and `XACT_ABORT ON`. No remote calls inside the transaction. For clarity, the lab uses point updates even for the credit-first lock ordering; a later debit rejection rolls back the credit. Account balances are pre-created and account metadata is immutable within this lab.

```sql
CREATE OR ALTER PROCEDURE bank.PostTransfer
    @TenantId int, @RequestId uniqueidentifier,
    @Source bigint, @Destination bigint,
    @Currency char(3), @Amount decimal(19,4),
    @InjectFailure bit = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT <> 0 THROW 51001, 'Procedure owns its transaction.', 1;
    SET XACT_ABORT ON;
    IF @TenantId IS NULL OR @RequestId IS NULL OR @Source IS NULL OR
       @Destination IS NULL OR @Currency IS NULL OR @Amount IS NULL OR
       @Amount <= 0 OR @Source = @Destination OR @InjectFailure IS NULL
        THROW 51002, 'Invalid transfer command.', 1;
    DECLARE @JournalId uniqueidentifier, @EventId uniqueidentifier = NEWID(),
            @rc int, @Resource nvarchar(255), @Payload nvarchar(max),
            @First bigint, @Second bigint, @Delta decimal(19,4);
    SET @Resource = CONCAT(N'transfer:', @TenantId, N':', @RequestId);
    SET @First = CASE WHEN @Source < @Destination THEN @Source ELSE @Destination END;
    SET @Second = CASE WHEN @Source < @Destination THEN @Destination ELSE @Source END;
    BEGIN TRY
        BEGIN TRAN;
        EXEC @rc = sys.sp_getapplock @Resource=@Resource, @LockMode='Exclusive',
            @LockOwner='Transaction', @LockTimeout=5000;
        IF @rc < 0 THROW 51003, 'Request lock unavailable.', 1;
        SELECT @JournalId = JournalId FROM bank.Journal
        WHERE TenantId=@TenantId AND RequestId=@RequestId;
        IF @JournalId IS NOT NULL
        BEGIN
            IF NOT EXISTS (SELECT 1 FROM bank.Journal
                WHERE TenantId=@TenantId AND JournalId=@JournalId
                  AND SourceAccountId=@Source AND DestinationAccountId=@Destination
                  AND Currency=@Currency AND Amount=@Amount)
                THROW 51004, 'Request payload mismatch.', 1;
            COMMIT;
            SELECT @JournalId AS JournalId, CAST(1 AS bit) AS IsReplay;
            RETURN;
        END;
        IF (SELECT COUNT(*) FROM bank.Account WHERE TenantId=@TenantId
            AND AccountId IN (@Source,@Destination) AND Currency=@Currency) <> 2
            THROW 51005, 'Accounts or currency invalid.', 1;
        SET @Delta = CASE WHEN @First=@Source THEN -@Amount ELSE @Amount END;
        UPDATE bank.Balance SET Amount=Amount+@Delta
        WHERE TenantId=@TenantId AND AccountId=@First AND Amount+@Delta>=0;
        IF @@ROWCOUNT <> 1 THROW 51006, 'First account unavailable or insufficient funds.', 1;
        IF @InjectFailure=1 THROW 51007, 'Injected failure after first balance update.', 1;
        SET @Delta = CASE WHEN @Second=@Source THEN -@Amount ELSE @Amount END;
        UPDATE bank.Balance SET Amount=Amount+@Delta
        WHERE TenantId=@TenantId AND AccountId=@Second AND Amount+@Delta>=0;
        IF @@ROWCOUNT <> 1 THROW 51008, 'Second account unavailable or insufficient funds.', 1;
        SET @JournalId=NEWID();
        INSERT bank.Journal(TenantId,JournalId,RequestId,SourceAccountId,
            DestinationAccountId,Currency,Amount)
        VALUES(@TenantId,@JournalId,@RequestId,@Source,@Destination,@Currency,@Amount);
        INSERT bank.Posting(TenantId,JournalId,LineNo,AccountId,Currency,SignedAmount)
        VALUES(@TenantId,@JournalId,1,@Source,@Currency,-@Amount),
              (@TenantId,@JournalId,2,@Destination,@Currency,@Amount);
        SET @Payload = (SELECT @TenantId AS tenantId,@JournalId AS journalId,
            @Source AS sourceAccountId,@Destination AS destinationAccountId,
            @Currency AS currency,@Amount AS amount FOR JSON PATH, WITHOUT_ARRAY_WRAPPER);
        INSERT integration.Outbox(EventId,TenantId,JournalId,EventType,SchemaVersion,Payload)
        VALUES(@EventId,@TenantId,@JournalId,'TransferPosted',1,@Payload);
        COMMIT;
        SELECT @JournalId AS JournalId, CAST(0 AS bit) AS IsReplay;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
EXEC bank.PostTransfer 1,'00000000-0000-0000-0000-000000000001',101,102,'SGD',125;
EXEC bank.PostTransfer 1,'00000000-0000-0000-0000-000000000001',101,102,'SGD',125;
SELECT * FROM bank.Balance ORDER BY TenantId,AccountId;
```

Expected: one journal, two postings, one outbox event; tenant 1 balances 875 and 625; tenant 2 unchanged. The second command returns the same JournalId with IsReplay=1. No claim that `decimal(19,4)` fits every currency or transaction range: validate currency-specific minor units, conversion and rounding before invoking this API. Restrict direct DML and remove the fault-injection parameter from production entry points.

### 5.3 Laboratory C — failure injection and concurrency

```sql
BEGIN TRY
    EXEC bank.PostTransfer 1,'00000000-0000-0000-0000-000000000002',101,102,'SGD',50,1;
    THROW 51999,'Expected injected failure did not occur.',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER() <> 51007 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM bank.Journal WHERE RequestId='00000000-0000-0000-0000-000000000002')
    THROW 51998,'Unexpected journal.',1;
IF NOT EXISTS(SELECT 1 FROM bank.Balance WHERE TenantId=1 AND AccountId=101 AND Amount=875)
    THROW 51997,'Rollback failed.',1;
IF @@TRANCOUNT <> 0 THROW 51996,'Leaked transaction.',1;
BEGIN TRY
    EXEC bank.PostTransfer 1,'00000000-0000-0000-0000-000000000001',101,102,'SGD',126;
    THROW 51995,'Expected payload mismatch.',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER() <> 51004 THROW;
END CATCH;
```

Two-session exercise: in two fresh connections to the lab, issue the same new request ID `00000000-0000-0000-0000-000000000003`, amount 10, source 101, destination 102, tenant 1, currency SGD. Both should eventually report the same journal; exactly one new effect is allowed. Repeat with different IDs and opposite account directions to test lock order. For guaranteed overlap hold a transaction-owned application lock for the request in session A and release after session B begins waiting; use the same database and principal as the procedure. A timeout is recoverable only under the stable command identity. This protocol reduces deadlocks but does not eliminate all deadlocks (FKs, indexes and unrelated writers can contend). Test insufficient funds and missing tenant/account, and verify no new receipts or postings.

### 5.4 Laboratory D — outbox lease and publication

Execute after lab B. In a real relay, claim a bounded batch, commit, publish outside SQL, then record acknowledgement with the lease token. SQL Server READPAST has restrictions under RCSI; use READCOMMITTEDLOCK with READPAST for this locking-read claim and do not combine conflicting granularity hints. READPAST skips row locks, not necessarily page locks. Return claimed rows only after commit. Use lease expiry and fencing; a lease does not prevent duplicate external publication.

```sql
CREATE OR ALTER PROCEDURE integration.ClaimEvents @BatchSize int=20
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT<>0 THROW 51020,'Claim owns its transaction.',1;
    IF @BatchSize IS NULL OR @BatchSize NOT BETWEEN 1 AND 500
        THROW 51021,'Invalid batch size.',1;
    SET XACT_ABORT ON;
    DECLARE @Token uniqueidentifier=NEWID(), @Now datetime2(3)=SYSUTCDATETIME();
    DECLARE @Claimed TABLE(EventId uniqueidentifier, TenantId int, JournalId uniqueidentifier,
        EventType varchar(60), SchemaVersion int, Payload nvarchar(max), LeaseToken uniqueidentifier);
    BEGIN TRY
        BEGIN TRAN;
        ;WITH pending AS (
            SELECT TOP (@BatchSize) * FROM integration.Outbox
            WITH (UPDLOCK, READPAST, READCOMMITTEDLOCK)
            WHERE PublishedAt IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=@Now)
            ORDER BY CreatedAt,EventId
        )
        UPDATE pending SET LeaseToken=@Token,LeaseUntil=DATEADD(second,60,@Now),Attempts=Attempts+1
        OUTPUT inserted.EventId,inserted.TenantId,inserted.JournalId,inserted.EventType,
            inserted.SchemaVersion,inserted.Payload,inserted.LeaseToken INTO @Claimed;
        COMMIT;
        SELECT * FROM @Claimed;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
CREATE OR ALTER PROCEDURE integration.MarkPublished
    @EventId uniqueidentifier,@LeaseToken uniqueidentifier
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE integration.Outbox SET PublishedAt=SYSUTCDATETIME(),LeaseToken=NULL,LeaseUntil=NULL
    WHERE EventId=@EventId AND LeaseToken=@LeaseToken AND PublishedAt IS NULL
      AND LeaseUntil>SYSUTCDATETIME();
    SELECT @@ROWCOUNT AS Acknowledged;
END;
GO
EXEC integration.ClaimEvents @BatchSize=10;
```

Record returned EventId and LeaseToken. Simulate crash after publish by omitting MarkPublished. In the isolated lab only, expire the lease by updating LeaseUntil to a past time as DBA; reclaim and verify new token differs. Call MarkPublished with old token (0), then new token (1). Do not reset Attempts in ordinary retry. Production requires backoff, bounded attempts, dead-letter state, alerting, payload schema contracts and independent broker authentication. Outbox retention must accommodate replay and audit; never delete pending events merely to reduce storage.

### 5.5 Laboratory E — transactional inbox and CQRS read model

This same-database simulation models the consumer's local transaction. A real consumer owns a separate database; it must validate an authenticated producer and its versioned payload, not join the source tables. This example accepts a normalized, validated transfer message. The projection stores one fact per journal rather than an order-dependent balance; duplicate EventIds and duplicate journal IDs are handled differently. A duplicate journal with a different event ID is treated as a contract violation.

```sql
CREATE TABLE reporting.Inbox (
    EventId uniqueidentifier PRIMARY KEY,
    TenantId int NOT NULL, JournalId uniqueidentifier NOT NULL,
    SourceAccountId bigint NOT NULL, DestinationAccountId bigint NOT NULL,
    Currency char(3) NOT NULL, Amount decimal(19,4) NOT NULL,
    ReceivedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
    UNIQUE(TenantId,JournalId)
);
CREATE TABLE reporting.TransferFact (
    TenantId int NOT NULL, JournalId uniqueidentifier NOT NULL,
    Currency char(3) NOT NULL, Amount decimal(19,4) NOT NULL,
    PRIMARY KEY(TenantId,JournalId)
);
GO
CREATE OR ALTER PROCEDURE reporting.ApplyTransfer
    @EventId uniqueidentifier,@TenantId int,@JournalId uniqueidentifier,
    @Source bigint,@Destination bigint,@Currency char(3),@Amount decimal(19,4),
    @SchemaVersion int=1,@InjectFailure bit=0
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT<>0 THROW 51030,'Consumer owns transaction.',1;
    SET XACT_ABORT ON;
    IF @EventId IS NULL OR @TenantId IS NULL OR @JournalId IS NULL OR
       @Source IS NULL OR @Destination IS NULL OR @Source=@Destination OR
       @Currency IS NULL OR @Amount IS NULL OR @Amount<=0 OR
       @SchemaVersion IS NULL OR @SchemaVersion<>1 OR @InjectFailure IS NULL
        THROW 51031,'Unsupported or invalid event.',1;
    BEGIN TRY
        BEGIN TRAN;
        IF EXISTS(SELECT 1 FROM reporting.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId)
        BEGIN
            IF NOT EXISTS(SELECT 1 FROM reporting.Inbox WHERE EventId=@EventId
              AND TenantId=@TenantId AND JournalId=@JournalId AND SourceAccountId=@Source
              AND DestinationAccountId=@Destination AND Currency=@Currency AND Amount=@Amount)
                THROW 51032,'Event identity collision.',1;
            COMMIT;
            RETURN;
        END;
        INSERT reporting.Inbox(EventId,TenantId,JournalId,SourceAccountId,DestinationAccountId,Currency,Amount)
        VALUES(@EventId,@TenantId,@JournalId,@Source,@Destination,@Currency,@Amount);
        IF @InjectFailure=1 THROW 51033,'Injected consumer failure.',1;
        INSERT reporting.TransferFact VALUES(@TenantId,@JournalId,@Currency,@Amount);
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
DECLARE @Event uniqueidentifier,@Journal uniqueidentifier;
SELECT @Event=o.EventId,@Journal=o.JournalId
FROM integration.Outbox o JOIN bank.Journal j ON j.TenantId=o.TenantId AND j.JournalId=o.JournalId
WHERE j.TenantId=1 AND j.RequestId='00000000-0000-0000-0000-000000000001';
BEGIN TRY
    EXEC reporting.ApplyTransfer @Event,1,@Journal,101,102,'SGD',125,1,1;
    THROW 51990,'Expected consumer failure.',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51033 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM reporting.Inbox WHERE EventId=@Event)
    THROW 51991,'Inbox incorrectly committed.',1;
EXEC reporting.ApplyTransfer @Event,1,@Journal,101,102,'SGD',125;
EXEC reporting.ApplyTransfer @Event,1,@Journal,101,102,'SGD',125;
SELECT * FROM reporting.TransferFact;
```

Expected: one fact for this event. A crash after consumer commit but before acknowledgement results in the same local effect on redelivery. Unsupported schemas are quarantined outside the failed transaction; an invalid event must not cause an endless hot retry loop. Retain the inbox identity or a durable equivalent for the maximum replay horizon. For ordered state transitions store the last applied aggregate version with the projection; only accept `incoming = last+1`, recognize already-applied identities, and park gaps. This transfer fact projection is commutative and intentionally does not require event ordering.

### 5.6 Laboratory F — event sourcing with optimistic version checks

This is a separate illustrative stream for payment workflow, not an alternative authority for the already-posted ledger. Only the owning module may append. Version zero denotes an absent stream; the first event is version one. In production, validate legal domain transitions by replaying the stream or loading a verified snapshot before appending, and integrate command idempotency and publication in the same transaction.

```sql
CREATE TABLE integration.PaymentEvent (
    TenantId int NOT NULL, StreamId uniqueidentifier NOT NULL,
    StreamVersion bigint NOT NULL CHECK(StreamVersion>0),
    EventId uniqueidentifier NOT NULL UNIQUE,
    EventType varchar(60) NOT NULL,
    SchemaVersion int NOT NULL CHECK(SchemaVersion>0),
    Body nvarchar(max) NOT NULL CHECK(ISJSON(Body)=1),
    OccurredAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
    PRIMARY KEY(TenantId,StreamId,StreamVersion)
);
GO
CREATE OR ALTER PROCEDURE integration.AppendPaymentEvent
    @TenantId int,@StreamId uniqueidentifier,@ExpectedVersion bigint,
    @EventId uniqueidentifier,@EventType varchar(60),@Body nvarchar(max)
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT<>0 THROW 51040,'Append owns transaction.',1;
    SET XACT_ABORT ON;
    IF @TenantId IS NULL OR @StreamId IS NULL OR @EventId IS NULL OR
       @EventType IS NULL OR @ExpectedVersion IS NULL OR @ExpectedVersion<0 OR
       @Body IS NULL OR ISJSON(@Body)<>1
        THROW 51041,'Invalid event.',1;
    DECLARE @Current bigint,@rc int,@Resource nvarchar(255);
    SET @Resource=CONCAT(N'payment-stream:',@TenantId,N':',@StreamId);
    BEGIN TRY
        BEGIN TRAN;
        EXEC @rc=sys.sp_getapplock @Resource=@Resource,@LockMode='Exclusive',
            @LockOwner='Transaction',@LockTimeout=5000;
        IF @rc<0 THROW 51042,'Stream lock unavailable.',1;
        SELECT @Current=COALESCE(MAX(StreamVersion),0) FROM integration.PaymentEvent
        WHERE TenantId=@TenantId AND StreamId=@StreamId;
        IF @Current<>@ExpectedVersion THROW 51043,'Version conflict; reload stream.',1;
        INSERT integration.PaymentEvent(TenantId,StreamId,StreamVersion,EventId,EventType,SchemaVersion,Body)
        VALUES(@TenantId,@StreamId,@Current+1,@EventId,@EventType,1,@Body);
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
DECLARE @Stream uniqueidentifier=NEWID(),@E1 uniqueidentifier=NEWID(),@E2 uniqueidentifier=NEWID();
EXEC integration.AppendPaymentEvent 1,@Stream,0,@E1,'PaymentRequested',N'{"amount":125,"currency":"SGD"}';
EXEC integration.AppendPaymentEvent 1,@Stream,1,@E2,'PaymentAccepted',N'{}';
SELECT StreamVersion,EventType,Body FROM integration.PaymentEvent
WHERE TenantId=1 AND StreamId=@Stream ORDER BY StreamVersion;
```

Expected versions 1 and 2. Retry with expected version 0 and a new EventId: expect 51043. In the event of an ambiguous commit, look up the original EventId and compare content before deciding whether to retry. This append primitive is intentionally not a complete domain state machine; no arbitrary caller should receive its EXECUTE permission. Test reducers against a golden event sequence, unknown schema versions, snapshot corruption and replay without external side effects.

### 5.7 Laboratory G — tenant isolation and controlled read access

Use mapped database principals, not a user-supplied TenantId as proof of identity. The laboratory exposes only a read view; its security policy is intentionally limited to the Account and Balance tables. Production must protect every tenant-scoped table, procedure, event stream, analytics export and backup path. `WITHOUT LOGIN` users are for impersonation tests only. A real application uses a trusted identity and explicit authorization before command execution; do not grant the unscoped PostTransfer procedure to tenants.

```sql
CREATE USER LabTenantA WITHOUT LOGIN;
CREATE USER LabTenantB WITHOUT LOGIN;
CREATE USER LabUnmapped WITHOUT LOGIN;
CREATE ROLE LabAccountReader;
ALTER ROLE LabAccountReader ADD MEMBER LabTenantA;
ALTER ROLE LabAccountReader ADD MEMBER LabTenantB;
ALTER ROLE LabAccountReader ADD MEMBER LabUnmapped;
CREATE TABLE security.PrincipalTenant (
    PrincipalId int NOT NULL, TenantId int NOT NULL REFERENCES bank.Tenant(TenantId),
    PRIMARY KEY(PrincipalId,TenantId)
);
INSERT security.PrincipalTenant VALUES
    (DATABASE_PRINCIPAL_ID(N'LabTenantA'),1),(DATABASE_PRINCIPAL_ID(N'LabTenantB'),2);
GO
CREATE FUNCTION security.TenantPredicate(@TenantId int)
RETURNS TABLE WITH SCHEMABINDING
AS RETURN SELECT 1 AS Allowed
WHERE EXISTS (SELECT 1 FROM security.PrincipalTenant AS pt
    WHERE pt.PrincipalId=DATABASE_PRINCIPAL_ID() AND pt.TenantId=@TenantId);
GO
CREATE SECURITY POLICY security.TenantReadPolicy
ADD FILTER PREDICATE security.TenantPredicate(TenantId) ON bank.Account,
ADD FILTER PREDICATE security.TenantPredicate(TenantId) ON bank.Balance
WITH(STATE=ON);
GO
CREATE VIEW reporting.AccountSummary AS
SELECT a.TenantId,a.AccountId,a.Currency,b.Amount
FROM bank.Account a JOIN bank.Balance b ON b.TenantId=a.TenantId AND b.AccountId=a.AccountId;
GO
GRANT SELECT ON reporting.AccountSummary TO LabAccountReader;
GO
EXECUTE AS USER='LabTenantA';
SELECT * FROM reporting.AccountSummary; -- tenant 1 only
REVERT;
EXECUTE AS USER='LabTenantB';
SELECT * FROM reporting.AccountSummary; -- tenant 2 only
REVERT;
EXECUTE AS USER='LabUnmapped';
SELECT * FROM reporting.AccountSummary; -- zero rows
REVERT;
```

For DBA-operated subsequent reconciliation labs, grant the current dbo principal mappings for both tenants in this disposable lab, or disable the policy only inside the isolated test environment. Never use broad bypass privileges for production application identities. Test direct SELECT/UPDATE against base tables as LabTenantA (expect permission denial) and test that execution context is restored even when a test fails. For write-enabled RLS designs include block predicates and tenant-composite FKs, and test INSERT, UPDATE, DELETE and key changes. Mapping by principal ID requires lifecycle controls because IDs can be reused after principals are dropped. Prefer stable externally governed entitlements in production. Shared connection pools require verified, reset session identity; arbitrary SESSION_CONTEXT input is not authorization.

### 5.8 Laboratory H — reconciliation, OLAP and HTAP

Run as dbo. Add DBA test mappings (assumes the lab was created and operated by dbo; otherwise use the actual authorized diagnostic principal). Compare opening snapshot plus signed postings with current balance, and verify exact posting identity/amount, not merely net zero. Reconciliation should run against a consistent snapshot or closed cutoff while concurrent writes occur; these lab queries assume quiescent writes. A single snapshot transaction is suitable for a multi-query check when ALLOW_SNAPSHOT_ISOLATION is enabled.

```sql
INSERT security.PrincipalTenant(PrincipalId,TenantId)
SELECT DATABASE_PRINCIPAL_ID(),t.TenantId FROM bank.Tenant t
WHERE NOT EXISTS(SELECT 1 FROM security.PrincipalTenant p
  WHERE p.PrincipalId=DATABASE_PRINCIPAL_ID() AND p.TenantId=t.TenantId);

SELECT j.TenantId,j.JournalId,j.Currency
FROM bank.Journal j LEFT JOIN bank.Posting p
  ON p.TenantId=j.TenantId AND p.JournalId=j.JournalId
GROUP BY j.TenantId,j.JournalId,j.Currency,j.Amount,j.SourceAccountId,j.DestinationAccountId
HAVING COUNT(p.LineNo)<>2 OR COALESCE(SUM(p.SignedAmount),0)<>0 OR
  SUM(CASE WHEN p.LineNo=1 AND p.AccountId=j.SourceAccountId AND p.SignedAmount=-j.Amount THEN 1 ELSE 0 END)<>1 OR
  SUM(CASE WHEN p.LineNo=2 AND p.AccountId=j.DestinationAccountId AND p.SignedAmount=j.Amount THEN 1 ELSE 0 END)<>1;

WITH net AS (
  SELECT TenantId,AccountId,SUM(SignedAmount) AS NetAmount
  FROM bank.Posting GROUP BY TenantId,AccountId
)
SELECT b.TenantId,b.AccountId,b.Amount AS Actual,
       o.Amount+COALESCE(n.NetAmount,0) AS Expected
FROM bank.Balance b JOIN bank.OpeningBalance o
  ON o.TenantId=b.TenantId AND o.AccountId=b.AccountId
LEFT JOIN net n ON n.TenantId=b.TenantId AND n.AccountId=b.AccountId
WHERE b.Amount<>o.Amount+COALESCE(n.NetAmount,0);

SELECT j.TenantId,j.JournalId FROM bank.Journal j
LEFT JOIN integration.Outbox o ON o.TenantId=j.TenantId AND o.JournalId=j.JournalId
WHERE o.EventId IS NULL;
```

Each query should return zero rows. Also compare the complete account key sets, source journal set to the consumer projection at the declared cutoff, and external rail receipts; absence of a pending outbox record is not proof of settlement. In production, archived event manifests replace the simplistic requirement that all outbox rows remain forever.

For operational analytics, compare rowstore before and after adding a nonclustered columnstore index. The tiny ledger cannot establish a performance benefit. Build a separate 100,000-row synthetic analytical table to demonstrate shape without mutating financial records.

```sql
CREATE TABLE reporting.AnalyticsLab (
    PaymentId int NOT NULL PRIMARY KEY,
    TenantId int NOT NULL, PostingDate date NOT NULL,
    Currency char(3) NOT NULL, Amount decimal(19,4) NOT NULL
);
INSERT reporting.AnalyticsLab
SELECT CONVERT(int,value),CASE WHEN value%5=0 THEN 2 ELSE 1 END,
       DATEADD(day,CONVERT(int,value%90),CONVERT(date,'20260101')),
       'SGD',CONVERT(decimal(19,4),value%10000+1)/100
FROM GENERATE_SERIES(1,100000);
GO
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
SELECT TenantId,Currency,SUM(Amount) AS Total,COUNT_BIG(*) AS Payments
FROM reporting.AnalyticsLab GROUP BY TenantId,Currency;
GO
CREATE NONCLUSTERED COLUMNSTORE INDEX NCCI_AnalyticsLab
ON reporting.AnalyticsLab(TenantId,PostingDate,Currency,Amount);
GO
SELECT TenantId,Currency,SUM(Amount) AS Total,COUNT_BIG(*) AS Payments
FROM reporting.AnalyticsLab GROUP BY TenantId,Currency;
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Expected: 80,000 rows for tenant 1 and 20,000 for tenant 2, unchanged aggregates after index creation. Capture actual execution plans; optimizer may choose rowstore even when columnstore exists. Check execution mode, scans, segment elimination and rowgroup quality. Compare equivalent query text, repeated warm runs, concurrent ingest rate and storage overhead. Do not clear shared caches or force operators on a production instance to obtain benchmark results.

```sql
SELECT index_id,state_desc,total_rows,deleted_rows,size_in_bytes
FROM sys.dm_db_column_store_row_group_physical_stats
WHERE object_id=OBJECT_ID(N'reporting.AnalyticsLab');
```

A warehouse alternative loads data through CDC or ETL into durable staging, validates a cutoff and currency totals, and atomically publishes a batch manifest. Use a declared fact grain (one posted journal or posting, not both mixed), conformed dimensions and explicit late-arriving correction strategy. Do not use `NOLOCK` for financial reporting.

### 5.9 Laboratory I — operational evidence and compatible change

```sql
SELECT q.query_id,p.plan_id,SUM(rs.count_executions) AS Executions,
  SUM(CONVERT(float,rs.avg_duration)*rs.count_executions)
   /NULLIF(SUM(CONVERT(float,rs.count_executions)),0)/1000.0 AS WeightedAvgMs
FROM sys.query_store_query q JOIN sys.query_store_plan p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval i ON i.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE i.end_time>DATEADD(hour,-1,SYSUTCDATETIME()) AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id;

SELECT COUNT_BIG(*) AS PendingEvents,MIN(CreatedAt) AS OldestPendingUtc,
       MAX(Attempts) AS MaxAttempts
FROM integration.Outbox WHERE PublishedAt IS NULL;

SELECT name,recovery_model_desc,log_reuse_wait_desc FROM sys.databases
WHERE database_id=DB_ID();
```

Query Store interval aggregates are not exact request percentiles, and an interval may overlap the one-hour boundary. Compare like intervals and workload distributions; use application latency histograms for p95/p99. Persist counter deltas with reset detection, not cumulative values interpreted as rates. SQL Server 2022 permissions differ by DMV; provision only documented performance-state permissions for monitoring identities and restrict query-text access.

Demonstrate an additive event metadata migration:

```sql
ALTER TABLE integration.Outbox ADD CorrelationId uniqueidentifier NULL;
-- Existing writers remain compatible because they name inserted columns.
-- New writers populate CorrelationId; consumers tolerate unknown optional fields.
-- Backfill only if a defensible historical correlation value exists.
```

Do not invent historical correlation IDs. Deploy expand, compatibility tests, bounded backfill if applicable, read cutover, then separately approved contraction. Check schema-modification locks even for short additive changes. Keep migration scripts immutable and use a single deployment authority; review generated DACPAC scripts and compare drift. Test backup/restore into a separate database and verify reconciliation before release. HA/DR topology labs require additional infrastructure; do not simulate actual failover by editing metadata.

### 5.10 Laboratory J — cleanup

After exporting only synthetic evidence, close all other lab sessions. Cleanup is destructive and optional; verify the exact name and instance first. Do not execute against a production server.

```sql
USE master;
GO
DROP DATABASE EnterpriseArchitectureLab;
GO
```

## 06. Enterprise scenarios and architectural trade-offs

### 6.1 Payment lifecycle and accounting correctness

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Rejected: validation failure
    Requested --> Reserved: authorized reservation
    Reserved --> Posted: local posting confirmed
    Reserved --> Review: remote outcome unknown
    Reserved --> Released: definitive rejection
    Review --> Posted: receipt confirms success
    Review --> Released: definitive failure verified
    Posted --> Settled: clearing reconciliation
    Posted --> Adjustment: authorized correction
    Rejected --> [*]
    Released --> [*]
    Settled --> [*]
    Adjustment --> [*]
```

A realistic payment system validates authentication, account eligibility, currency, limits, risk controls and maker-checker requirements. Reservation changes available funds, posting changes booked balance, settlement reconciles the external obligation. These are distinct facts. The lab implements only local immediate posting, not reservation or external settlement. Use a stable request key scoped to tenant and operation, persist payload and receipt, and make duplicate requests return the durable result. When an external outcome is unknown, stop unsafe automatic compensation and investigate the rail's receipt. Reversals are new entries with approval and linkage to original journal; never delete an incorrect historical posting.

### 6.2 Reference ownership and integration contracts

| Flow | Consistency | Delivery and verification |
|---|---|---|
| Internal transfer | Local ACID | Balanced two-leg journal, atomic outbox |
| External payment | Saga | Stable external id, reserve/release, reconciliation |
| Customer change | Eventual | Customer-owned event and versioned read copy |
| Reporting load | Cutoff-based | CDC checkpoint, manifest, totals by currency |
| Settlement batch | Local transaction per bounded unit | Persistent checkpoints, external receipts |
| Tenant migration | Exclusive writer | Fenced routing epoch, replay, source/target reconciliation |

For cross-shard transfer, favor colocating accounts requiring atomic transfer where feasible. Otherwise use an approved inter-shard clearing workflow with durable obligations, per-currency entries, idempotent settlement and suspense handling. Never pretend two independently committed balance updates are a single atomic transfer.

### 6.3 Tenancy and placement

Shared tables can serve many small tenants at low cost; composite tenant keys protect referential integrity. RLS and restricted APIs provide logical enforcement, not physical isolation from privileged administrators or noisy neighbors. Database-per-tenant is justified by independent recovery, key custody, contractual segregation or exceptional load. Regional stamps provide a deployable unit with separate capacity and failure domain. Use a directory with an authoritative routing epoch; migration protocol freezes or fences old writes, copies a consistent snapshot, catches up changes, validates key sets and amounts, changes routing atomically, then retires old authority. Never permit both source and destination to accept writes for the same tenant without an explicitly verified conflict-resolution model.

### 6.4 Financial warehouse and analytics

Separate analytical compute if month-end settlement or reporting threatens OLTP latency. HTAP may be acceptable for bounded operational dashboards but cannot guarantee workload isolation. Define event time, booking time, settlement time and load time independently; never conflate them in regulatory reports. Maintain slowly changing dimensions where historical attributes matter, batch lineage, corrections and reproducible as-of queries. Restrict PII exports and use masked synthetic data in nonproduction.

## 07. Performance, security and operations

### 7.1 Capacity planning worksheet

Illustrative assumptions, not measured limits: 500 average transfers/s, 2,000 peak/s, 2 posting rows/transfer, 1 journal and 1 outbox/transfer, 1,200 bytes of total modeled retained data and indexes per transfer (excluding log, replicas, backups and projections). Assume average applies across 24 hours.

| Quantity | Formula | Illustrative result |
|---|---|---|
| Daily transfers | 500 × 86,400 | 43,200,000 |
| Daily postings | transfers × 2 | 86,400,000 |
| Daily modeled storage | transfers × 1,200 bytes | 51.84 GB decimal |
| 30-day modeled storage | 51.84 × 30 | 1.5552 TB decimal |
| Peak posting insert rate | 2,000 × 2 | 4,000/s |
| Peak log generation | peak TPS × measured log bytes/transfer | Measure; not equal to row size |
| Average in-flight requests | arrival rate × mean service time | 500 × 0.08 s = 40 |
| Backlog drain | backlog / (consumer capacity − ingress) | 120,000 / (900−500) = 300 s |

Little's Law applies to stable systems and consistent averaging boundaries. Backlog cannot drain if capacity is at or below ingress. Benchmark realistic tenant/account skew, hot keys, mixed read/write traffic, maintenance and failover. Collect CPU, logical reads, log bytes, write latency, p95/p99 latency, error rate, deadlocks, tempdb use, memory grants and replica lag. Measure effective storage per business unit using actual reserved pages and index sizes; model compression, retention, outbox cleanup, backups, recovery headroom and secondary copies separately. Set scale triggers from measured saturation and SLO headroom, not vendor theoretical maxima.

| Resource | Capacity question | Architectural response |
|---|---|---|
| CPU | Are runnable queues and query CPU rising? | Tune plans, reduce work, scale compute |
| Log | Can storage harden peak log generation? | Short transactions, storage throughput, measure commit waits |
| Data I/O | Is latency or excessive read volume responsible? | Index/query changes, storage capacity |
| Memory | Are grants waiting or spilling? | Improve estimates, reduce concurrency pressure |
| tempdb | User work, spills, version store or allocation? | Target cause; size and monitor |
| Hot account | Are logically conflicting updates serializing? | Review business model; cannot remove required serialization |
| Replica | Send/redo lag and failover recovery? | Network, log throughput, redo and workload sizing |

### 7.2 Security and governance baseline

- Authenticate via approved Windows/SQL/Entra mechanisms as supported by the deployment; use TLS with certificate verification. Distinguish login, user, role and execution context.
- Separate runtime, deployer, monitoring, backup, security and break-glass identities. No app `db_owner`; grant procedure execution and minimum query permissions. Use module signing when elevated capability is required and re-sign after ALTER.
- Use tenant-aware foreign keys, RLS where appropriate, authorization in service APIs and negative access tests. Dynamic data masking is not authorization or encryption.
- TDE protects database files and TDE-protected backups at rest; Always Encrypted protects selected columns from ordinary engine-side plaintext exposure when client/key architecture is correct. Use independent key custody, rotation, restore tests and approved regions. Backups and telemetry need access control too.
- Use SQL Server Audit plus business audit records for actor, reason, request, approval and correlation. SQL Server ledger can provide cryptographic tamper evidence, not unconditional prevention of privileged tampering. Store digests in independently protected storage where used.
- Data classification, minimization, retention schedules, legal holds and deletion approvals must be owned and evidenced. Never assume all financial records have identical statutory retention. Redact credentials, PII and payment payloads from logs and tracing. Restrict audit access and review grants regularly.

### 7.3 Physical engineering standard

Use normalized rowstore authority with explicit decimal precision and UTC timestamps. Select clustered keys for stability and access patterns; the GUID clustered journal key in the lab is convenient, not a universal physical recommendation. Random GUID insertion can fragment indexes and widen downstream keys; measure a narrow sequential surrogate clustered key with separately unique business identity. Cover actual predicates and avoid speculative indexes. Use temporary tables for measured multi-stage processing, not durable progress. Partition large immutable history by lifecycle date when switching, retention or elimination warrants it; unique aligned indexes must include the partition key. Keep partition boundaries and archival reconciliation explicit. Move cold payloads to separate storage only with a durable ownership and recovery contract.

### 7.4 Operational service objectives

| SLI | Illustrative target | Measurement |
|---|---|---|
| Payment request success within deadline | 99.9% in 30 days | Eligible authenticated requests, business rejection classified separately |
| Payment p99 latency | 300 ms | End-to-end histogram, not Query Store average |
| Outbox freshness | 99% delivered within 60 s | Commit time to durable consumer receipt |
| Settlement cutoff | 100% scheduled batches verified | Manifest and rail reconciliation |
| Ledger correctness | Zero unbalanced or duplicate effects | Independent invariant checks |
| Tenant access | Zero unauthorized disclosure | Negative tests, audit, incident monitoring |

Set contractual SLAs independently from SLOs. Error budget = eligible requests × (1−SLO); 1,000,000 requests at 99.9% permit 1,000 bad requests under the chosen definition. Burn rate = observed bad fraction / allowed bad fraction over the same window. Financial integrity and unauthorized access are not ordinary availability error-budget allowances. Alert on customer impact and correctness first, then supporting resource symptoms. Use multi-window burn alerts, actionable ownership, runbook links and alert suppression only for known verified conditions.

### 7.5 HA/DR and continuity architecture

```mermaid
flowchart TB
    A[Client and stable request identity] --> L[AG listener]
    L --> P[(Primary SQL Server)]
    P -->|Synchronous log| S[(Local secondary)]
    P -->|Asynchronous log| D[(Approved DR region)]
    P --> B[Independent encrypted backups]
    B --> R[Isolated restore and integrity tests]
    D --> F[Controlled DR promotion]
    S --> F
    F --> V[Exclusive writer and reconciliation]
    R --> V
```

Illustrative targets: local HA RPO zero for synchronized, eligible planned failover (not a blanket guarantee under all failure modes); local service RTO 60 seconds; regional RPO 5 minutes and RTO 30 minutes; historical restore RTO 2 hours. Test against measured workload and actual failure modes. Synchronous commit waits for required log hardening, not redo; disconnected secondary behavior and configuration affect guarantees. Asynchronous replication can lose recent commits on forced failover. AG replicas do not protect against logical deletion replicated to all nodes. Maintain independent full/differential/log backups, protected keys, verified chains, immutable/offline copies where appropriate and regular restore tests. Failover also requires logins, jobs, credentials, routing, broker connections and external dependencies. Quorum, fencing and exclusive writer authority precede promotion; reconcile external effects before retries. Edition and licensing review is mandatory: advanced AG configurations and other features differ by edition.

Example RTO model: 600 GiB at measured 200 MiB/s takes 51.2 minutes of transfer alone; add log replay, provisioning, key recovery, integrity checks and reconciliation. Measure actual elapsed service restoration, not only database online time.

### 7.6 Operational runbooks

| Incident | Evidence | Mitigation | Verification |
|---|---|---|---|
| Payment latency | traces, waits, blocking chain, plans | throttle, fix identified blocker, approved plan mitigation | SLO recovery and request receipts |
| Duplicate or imbalance | journal IDs, inbox, external rail | suspend affected posting path, preserve evidence, authorized corrections | full key/amount reconciliation |
| Outbox lag | oldest pending age, leases, broker status | scale bounded relay, recover expired leases, quarantine poison events | backlog drains, no duplicate local effect |
| Tenant isolation breach | security audit, principal mappings, access logs | revoke affected access, contain scope, incident escalation | negative tests and approved recovery |
| Failed deployment | migration history, schema diff, telemetry | stop rollout, rollback uncommitted or roll forward safely | compatibility and reconciliation |
| Regional failure | replica state, backup chain, quorum | fence old writer, approved failover or restore | RPO/RTO, keys, external reconciliation |
| CDC gap | min/max LSN, durable checkpoint | stop incremental application, reinitialize validated snapshot | no missing or duplicate target facts |
| Capacity exhaustion | baseline, resource deltas, workload skew | shed noncritical analytics, scale or tune measured cause | restored headroom under representative load |

For all incidents: declare owner and severity; preserve timestamps and evidence; scope tenants and financial impact; choose reversible mitigations; explicitly authorize data-loss actions; verify recovery independently; publish postmortem and track corrective actions. Do not kill arbitrary sessions, clear plan cache, disable constraints or force failover solely based on a generic alert.

## 08. Best practices and anti-patterns

| Anti-pattern | Why it fails | Preferred approach |
|---|---|---|
| Microservices by default | Distributed complexity without benefit | Modular monolith until measured need |
| Database per table | Incorrect domain boundary | Bounded context and aggregate ownership |
| Shared direct writes | Coupled invariants and releases | Explicit owner API |
| Service separation by technology | Ignores business vocabulary | Domain context map |
| Cross-service local joins as contract | Hidden deployment coupling | Versioned query API/projection |
| Event sourcing everywhere | Expensive replay and evolution | Use only where event authority is valuable |
| Outbox as complete event store | Retention and semantics differ | Explicit event store contract |
| Claim exactly-once network delivery | Acknowledgement can be lost | Stable IDs plus transactional inbox |
| Order by identity as commit order | Concurrent allocation can reorder | Aggregate versions or supported log cursors |
| Read projection for debit authorization | Stale balance can overspend | Atomic authoritative command |
| Retry with new request ID | Duplicate financial effect | Stable request identity |
| Compensate unknown remote outcome | Can double release or debit | Resolve durable remote receipt |
| Overwrite posted ledger | Destroys evidence | Linked compensating journal |
| Sum all currencies | Meaningless control total | Per-currency reconciliation |
| Float for money | Approximation errors | Exact decimal and documented rounding |
| TenantId alone as authorization | Caller may forge identity | Verified identity-to-tenant mapping |
| RLS without write controls | Incomplete access boundary | Block predicates, APIs, negative tests |
| Masking as encryption | Inference/privileged access risk | Appropriate encryption and permissions |
| Unrestricted DBA/key custody | Concentrated risk | Independent controls and audit |
| Shard on mutable key | Expensive relocation | Stable locality key and routing epoch |
| Partition everything | Complexity without elimination | Lifecycle-driven partition design |
| Assume columnstore is isolation | Shared resource contention | Benchmark or separate warehouse |
| NOLOCK financial reports | Inconsistent results | Consistent snapshot/cutoff |
| Unbounded backfill transaction | Log pressure and blocking | Bounded resumable batches |
| Two tools own same schema | Conflicting transitions | Single deployment authority |
| Destructive migration in same release | Old app incompatible | Expand–contract |
| Backup success equals recoverability | Restore dependencies untested | Restore drills and integrity checks |
| AG equals backup | Replicates logical errors | Independent historical backup |
| Force DR promotion without fencing | Split-brain risk | Exclusive writer and approved RPO |
| Dashboard averages as SLO | Tail latency hidden | End-to-end histograms and burn rate |
| Error budget for financial corruption | Accepts invalid business state | Independent zero-tolerance invariants |
| Telemetry without ownership | Alerts become noise | Actionable runbooks and on-call owner |

## 09. Testing and validation

### 9.1 Verification matrix

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Valid transfer | One journal, exactly two correct postings, one outbox |
| T02 | Same request repeated | Same journal, no additional debit |
| T03 | Same request different amount | Error 51004, no mutation |
| T04 | Failure after first update | All changes rolled back |
| T05 | Insufficient funds | No partial debit/credit |
| T06 | Cross-tenant or nonexistent account | Command rejected, FK integrity preserved |
| T07 | Currency mismatch | No posting across currencies |
| T08 | Concurrent duplicate | Exactly one effect |
| T09 | Opposite transfers | Correct final balances; deadlock retry safe |
| T10 | Lost source acknowledgement | Query durable receipt; stable replay |
| T11 | Lost broker acknowledgement | Same EventId republished |
| T12 | Expired lease | New token; stale ack rejected |
| T13 | Failure after inbox insert | No inbox or projection committed |
| T14 | Duplicate consumer delivery | One fact |
| T15 | Event identity payload collision | Rejection and quarantine |
| T16 | Version conflict | Append rejected; reload stream |
| T17 | Out-of-order aggregate event | Gap parked; no silent skip |
| T18 | Unknown schema | Quarantine; no incorrect projection |
| T19 | Replay rebuild | Exact projection equivalence at cutoff |
| T20 | Tenant A/B/unmapped read | Only entitled rows; unmapped empty |
| T21 | Direct table mutation | Permission denied |
| T22 | Foreign key tenant mismatch | Declarative rejection |
| T23 | Analytics index added | Same result; measured workload impact |
| T24 | CDC retention expired | Reinitialize, reconcile, no gap |
| T25 | Old/new app compatibility | Both approved versions pass before contraction |
| T26 | Interrupted migration | Resume or rollback with schema evidence |
| T27 | Backup restore | Chain, key recovery and DBCC integrity |
| T28 | Planned failover | Exclusive writer, measured recovery and receipts |
| T29 | DR forced failover simulation | Approved loss window, reconcile rail |
| T30 | Tenant relocation | No stale writer; exact source/target control totals |
| T31 | Load and hot tenant | SLO and capacity headroom maintained |
| T32 | Audit and residency | Approved evidence without forbidden data exposure |

T01–T04, T08–T09, T11–T16, T20–T21 and T23 have direct lab scaffolding; other tests require additional integration, load, security or infrastructure harnesses. The test matrix is a plan, not a claim of executed tests. Use independent observers and expected manifests. Validate account existence and exact key sets, individual signed postings, per-tenant/per-currency totals, request uniqueness, posting lifecycle and external acknowledgements. Count-only or checksum-only validation is insufficient; use bidirectional set differences and detailed reconciliation.

### 9.2 Benchmark protocol

1. Record engine build, edition, compatibility, isolation, hardware, index definitions, database settings, dataset, statistics and tool versions.
2. Generate realistic distributions (hot accounts, large tenants, historical ranges), use synthetic PII-free data, and define an immutable expected workload manifest.
3. Compare baseline and candidate with identical workload and concurrency; warm up, repeat randomized run order, and retain raw samples. Separate initial compile from steady state and record plan IDs.
4. Test read-heavy, write-heavy, mixed traffic, settlement peak, failover recovery and backlog replay; include background backup and maintenance load where representative.
5. Report percentiles from individual request measurements or histograms, throughput, retries, CPU, I/O, log, memory, tempdb and replica delay. Report correctness independently.
6. Approve only when agreed acceptance criteria hold and the candidate does not regress critical workloads. Never fabricate benchmark results.

| Metric | Baseline | Candidate | Gate (illustrative) |
|---|---|---|---|
| p99 payment latency | TBD | TBD | <=300 ms |
| sustained transfer throughput | TBD | TBD | >=2,000/s at specified concurrency |
| duplicate effects | TBD | TBD | 0 |
| unbalanced journals | TBD | TBD | 0 |
| tenant leakage | TBD | TBD | 0 |
| replica lag / RPO exposure | TBD | TBD | within approved objective |
| outbox oldest pending | TBD | TBD | <=60 s in normal operation |
| local service RTO | TBD | TBD | <=60 s in tested scenario |
| regional recovery | TBD | TBD | approved RPO/RTO and reconciliation |
| migration compatibility | TBD | TBD | all supported versions pass |

## 10. Production readiness checklist

- [ ] Domain context map approved and each fact has a single authoritative owner.
- [ ] Transaction boundaries match business invariants; no unsafe distributed writes.
- [ ] Financial precision, currency, accounting convention and legal transitions documented.
- [ ] Journal, reversal, request identity and external reconciliation contracts approved.
- [ ] Composite tenant keys and declarative constraints verified and trusted.
- [ ] Negative permission and RLS tests cover every exposed read/write path.
- [ ] Runtime role has only approved permissions; deployment and audit identities separate.
- [ ] Key custody, rotation, encrypted backup recovery and TLS validated.
- [ ] Data classification, lineage, residency, retention and legal hold approved.
- [ ] Indexes and query plans measured under representative skew and concurrency.
- [ ] Partition and archive procedures reconciled and tested for lock impact.
- [ ] Temporary data, durable checkpoints and recovery boundaries explicit.
- [ ] Outbox/inbox atomicity, lease fencing, deduplication and replay verified.
- [ ] Message schema compatibility and per-aggregate ordering contracts tested.
- [ ] Poison events, gaps and ambiguous commit runbooks rehearsed.
- [ ] CDC/CT retention and reinitialization budgets meet recovery objectives.
- [ ] Analytical freshness, workload isolation and cutoff definitions approved.
- [ ] Capacity model includes log, indexes, projections, backups, replicas and headroom.
- [ ] SLI/SLO/SLA definitions and customer-impact alerts agreed.
- [ ] Query Store, wait/I/O deltas, XE and traces collected with secure retention.
- [ ] Integrity and security alerts have independent zero-tolerance criteria.
- [ ] Migration authority, immutable artifacts and schema drift gates in place.
- [ ] Old/new client compatibility and destructive contraction approval tested.
- [ ] Backfill restartability and financial reconciliation demonstrated.
- [ ] Recovery models, backup chains and independent key restore tested.
- [ ] HA quorum, listener, login/job dependencies and exclusive writer verified.
- [ ] Regional DR drill measures actual RPO/RTO and external effects.
- [ ] Tenant migration fencing and rollback/fail-forward plan validated.
- [ ] Operational runbooks, incident ownership and escalation rehearsed.
- [ ] Evidence, residual risks, exceptions and ADR approved by accountable owners.

## 11. Architecture Decision Record (ADR)

### ADR-014 — Financial platform architecture baseline

**Status:** Proposed; requires workload, security, compliance and recovery validation.

**Context:** A multi-tenant financial platform requires exact local posting, bounded latency, independent reconciliation, data locality and evolutionary service boundaries. Team size, real throughput, licensing, jurisdiction and infrastructure constraints are not supplied; all numerical targets are illustrative.

**Decision:** Begin with a modular relational core on SQL Server 2022, tenant-aware keys, controlled procedure APIs and local ACID ledger posting. Maintain current balance projection transactionally with the journal. Use asynchronous outbox/inbox for domain events; CDC or validated ETL for warehouse replication. Adopt separate reporting compute when measured interference warrants it; evaluate NCCI for bounded HTAP. Keep payment workflow and ledger responsibilities separate logically, extracting independent services only when justified. Use regional tenant stamps or dedicated databases according to approved residency, isolation and recoverability needs. Use synchronous local HA, appropriate remote DR and independent protected backups for critical workloads, subject to edition, licensing and measured RPO/RTO. Use versioned, backward-compatible migrations and evidence-driven operational controls.

**Alternatives:** (1) Fully shared CRUD database: simplest but insufficient explicit ownership and history. (2) Microservices/database-per-service from day one: independent evolution but distributed correctness burden. (3) Full event sourcing: historical intent and replay benefits but higher model and operational complexity. (4) One HTAP database for all analytics: reduced pipeline cost but risk of OLTP interference. Retain event sourcing selectively where domain stream authority is justified.

**Consequences:** Strong local invariants and simpler initial operations, but shared core deployment and resource coupling. Asynchronous integration requires lag, replay and reconciliation controls. Future service extraction requires stable contracts and migration fencing. No blanket guarantee of regulatory compliance or zero downtime.

**Review triggers:** sustained SLO misses despite tuning; proven single-database capacity ceiling; independent recovery or residency need; team autonomy blocked by release coupling; new audit/retention requirement; unacceptable blast radius; material change in workload or edition. Each trigger requires evidence, alternatives and migration plan, not automatic architectural replacement.

**Acceptance evidence:** completed section 09 tests and section 10 gates; approved data model, permission matrix, capacity results, reconciliation, failover/restore drills, operational runbooks and accountable sign-off.

### Reusable ADR template

```markdown
# ADR-NNN: Title
Status / Date / Owner / Reviewers:
Context and business invariants:
Workload and data classification:
Options and trade-off matrix:
Decision and rationale:
Transaction and consistency boundaries:
Security, sovereignty and governance:
Capacity assumptions and SLOs:
Failure domains, RPO/RTO and recovery:
Migration, compatibility and rollback plan:
Verification evidence and acceptance gates:
Consequences, residual risks and exceptions:
Review triggers and next review:
```

## 12. Official references and further reading

The following Microsoft Learn references support the architecture patterns and engine implementation. Use the SQL Server 2022 version selector for engine-specific features. Azure-specific examples illustrate design patterns and require separate product/platform validation.

1. [SQL Server technical guides](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-guides)
2. [Understand data store models](https://learn.microsoft.com/en-us/azure/architecture/data-guide/technology-choices/understand-data-store-models)
3. [Data considerations for microservices](https://learn.microsoft.com/azure/architecture/microservices/design/data-considerations)
4. [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)
5. [Event sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing)
6. [Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga)
7. [Multitenant architecture considerations](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/considerations/overview)
8. [Tenancy models](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/considerations/tenancy-models)
9. [Multitenant storage and data](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/approaches/storage-data)
10. [Deployment stamps](https://learn.microsoft.com/azure/architecture/patterns/deployment-stamp)
11. [Index architecture and design](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide)
12. [CREATE COLUMNSTORE INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-columnstore-index-transact-sql?view=sql-server-ver16)
13. [Columnstore design guidance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-design-guidance)
14. [Transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16)
15. [Minimize coordination](https://learn.microsoft.com/en-us/azure/architecture/guide/design-principles/minimize-coordination)
16. [Online transaction processing](https://learn.microsoft.com/en-us/azure/architecture/data-guide/relational-data/online-transaction-processing)
17. [Multitenancy checklist](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/checklist)
18. [Data management patterns](https://learn.microsoft.com/en-us/azure/architecture/patterns/category/data-management)
19. [Row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security?view=sql-server-ver16)
20. [sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql?view=sql-server-ver16)
21. [Table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table?view=sql-server-ver16)
22. [Ledger overview](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview?view=sql-server-ver16)
23. [Query Store monitoring](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?view=sql-server-ver16)
24. [SQL database projects](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/sql-database-projects)
25. [Always On availability groups overview](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server?view=sql-server-ver16)
26. [Backup and restore](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/back-up-and-restore-of-sql-server-databases?view=sql-server-ver16)
27. [Change data capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server?view=sql-server-ver16)
28. [GENERATE_SERIES](https://learn.microsoft.com/en-us/sql/t-sql/functions/generate-series-transact-sql?view=sql-server-ver16)

**Handbook completion:** Guide 14 integrates all preceding guides; retain them alongside this file to resolve the relative links in section 01. This capstone is an architecture decision framework, not a substitute for implementation-specific specifications or independently verified production readiness.
