---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Database DevOps & Schema Evolution — Decision Guide

> SQL Server Engineering Handbook · Guide 12 · Architecture and implementation reference

**Baseline:** SQL Server 2022 (16.x), compatibility level 160. Examples target an isolated Developer edition instance; verify production edition, service pack/CU, platform, driver and deployment tool capabilities separately. **Status:** reference design, not an approved production change. SQL and diagrams have not been executed/rendered in this environment. All thresholds are illustrative.

## 01. Core principles and mental models

Database deployment is the controlled evolution of persistent state, not merely replacement of executable code. An old application binary can be redeployed; a dropped column or lossy conversion cannot necessarily be undone without recovering data. Treat every migration as a change to a contract between applications, database objects, operators and downstream consumers.

- **Database-as-code:** source-controlled object definitions, migration scripts, tests, configuration contracts and release evidence. Never treat the live production schema as the only source of truth.
- **Immutable artifacts:** build once, identify by commit and digest, promote the same artifact through environments. Generate target-specific plans from that artifact; do not rebuild with production-only edits.
- **Compatibility:** identify old and new readers, writers, stored procedures, reports, CDC consumers and jobs. A schema that compiles is not necessarily compatible with them.
- **Expand–migrate–contract:** add compatible structures, migrate data and consumers, then remove obsolete structures in a separate release.
- **Integrity:** preserve keys, financial precision, posting rules, tenant boundaries and auditability through each intermediate state.
- **Operational safety:** bounded locks, bounded batches, capacity budgets, observable progress, explicit stop conditions and tested recovery.
- **Reproducibility:** test both a clean install and upgrades from every supported starting version. Record exact tool versions and SQL Server settings.
- **Separation of duties:** developers propose; reviewers approve; deployment identities execute; auditors independently verify evidence.

```mermaid
flowchart LR
    A[Business change] --> B[Compatibility and risk analysis]
    B --> C[Versioned schema and migration]
    C --> D[Build immutable artifact]
    D --> E[Upgrade and contract tests]
    E --> F[Review target deployment plan]
    F --> G[Controlled production rollout]
    G --> H[Verify and reconcile]
    H --> I[Archive evidence]
```

A zero-downtime objective means no unacceptable customer-visible interruption under a specified workload and SLO. It does not mean SQL Server performs DDL without locks. Even online operations can require schema locks. If a safe lock window cannot be obtained, abort or schedule a controlled outage rather than promise availability.

### Change classification

| Class | Examples | Default release treatment |
|---|---|---|
| Additive | Nullable column, new procedure, new table | Compatibility tests and lock budget |
| Behavioral | Changed calculation, default, trigger, RLS policy | Explicit business contract and negative tests |
| Data movement | Backfill, table rebuild, type conversion | Chunking, reconciliation, resource budgets |
| Destructive | Drop column, narrow type, delete history | Separate contract release, recovery approval |
| Operational | Index rebuild, partition switch, compatibility level | Workload measurement and rollback plan |
| Security | Permission changes, key rotation, module signing | Security approval and effective-access tests |

## 02. Architecture and internal mechanisms

### State-based deployment

A SQL database project contains the desired definitions. SSDT is the Visual Studio tooling family; SDK-style projects use `Microsoft.Build.Sql` and can be built using the .NET SDK. DacFx is the data-tier application framework; SqlPackage is its CLI. A build produces a DACPAC containing a compiled schema model (normally schema-only). Publish compares the model against the live target, constructs a dependency-ordered deployment plan, then executes it. A DACPAC is not a database backup. A BACPAC is logical export/import of schema and data, not a substitute for SQL Server backup and point-in-time recovery.

```mermaid
flowchart LR
    A[SQL project] --> B[SSDT or dotnet build]
    B --> C[DACPAC]
    C --> D[DacFx comparison]
    E[Target schema] --> D
    D --> F[Deploy report and script]
    F --> G[Approval]
    G --> H[Publish or reviewed script]
```

Use pre/post-deployment scripts sparingly. They are not the same as compiled model objects, may run on every publish and must be safe to repeat. DacFx calculates the deployment plan before the pre-deployment script runs; do not use that script to silently change the schema on which the plan depends. Keep heavyweight backfills in explicit operational jobs. Model refactor logs can preserve renames where supported, but review the generated plan and application contract; a rename can still break clients.

### Migration-based deployment

Ordered, immutable migrations specify transitions rather than only an end state. Flyway records applied migrations in its schema history table; Liquibase tracks changesets using identity (id, author, file path) and checksums. Each tool has transaction and locking semantics that must be tested for the selected database and version. Some operations cannot run inside explicit transactions; segregate these operations and document how partial progress is detected. Never repair checksums merely to suppress unexpected drift.

```mermaid
flowchart LR
    A[Versioned migrations] --> B[Validate history]
    C[Target history table] --> B
    B --> D[Apply pending transitions]
    D --> E[Record successful migration]
    E --> F[Assert target state]
```

### Schema compatibility and locking

DDL generally needs schema modification locks (`Sch-M`), which conflict with schema stability locks (`Sch-S`) taken by queries, including many row-versioned reads. A long-running read can delay DDL; a queued DDL request can worsen blocking. Use short lock timeouts and orchestrator deadlines, monitor blocking, and never kill business sessions automatically to make a release proceed. Metadata-only changes can still require locks. Adding a nullable column is often cheap; defaulted or non-null columns and conversions can be much more expensive depending on type, edition and operation. Measure against production-like data.

Online index operations permit concurrent access during much of the operation, but have restrictions and can still block at phase boundaries. Resumable online rebuilds appeared in SQL Server 2017, resumable online create in 2019, and resumable primary/unique constraint addition in 2022; verify edition and object eligibility. Paused operations retain resources. SQL Server 2022 is not assumed to have later-version optimized locking behavior.

### Drift and authority

Distinguish (1) history drift: missing/changed migration records, (2) model drift: target definitions differ from approved state, (3) data drift: business data violates expected invariants, and (4) configuration/security drift: database settings, permissions or infrastructure differ. A migration-history validation does not prove the actual schema matches. SqlPackage DeployReport compares a source model to a target; DriftReport reports changes since DAC registration, not arbitrary differences from Git. Register and protect the baseline; report and approve legitimate environment-specific differences. An emergency hotfix must be reconciled into code before the next promotion.

## 03. Capability comparison matrices

| Dimension | State-based DACPAC | Versioned migrations | Controlled hybrid |
|---|---|---|---|
| Source of authority | Desired model | Ordered transitions | Explicitly assigned per object/phase |
| Clean provisioning | Strong | Replay or approved baseline | Model + baseline |
| Complex data transformation | Explicit scripts needed | Natural fit | Migration job |
| Target-specific planning | Automatic comparison | Explicit scripts, preconditions | Both, reviewed |
| Drift | Model comparison | History validation plus independent comparison | Both |
| Rename | Refactor metadata / reviewed plan | Explicit transition | Explicit contract |
| Rollback | Reverse model may lose data | Undo script only if semantically safe | Recovery decision per phase |
| Main risk | Unexpected generated rebuild/drop | History divergence or partial script | Competing sources of truth |

| Tool | Role | Review evidence | Important caveat |
|---|---|---|---|
| SSDT / Microsoft.Build.Sql | Author/build model | Build log, dependency warnings | Pin SDK and target platform |
| DacFx / SqlPackage | Compare and deploy | Script, DeployReport, logs | Data-loss checks are not proof of safety |
| Flyway | SQL migration runner | Validate, info, history | Do not edit applied versioned scripts |
| Liquibase | Changeset runner | Validate, status, update-sql, history | Rollback support depends on change type |
| sqlcmd | Script execution | Exit code, logs | Use `-b`; GO is a client batch separator |
| tSQLt or custom SQL assertions | Database tests | Test results | Install frameworks only in approved test DBs |

| Change | Compatibility technique | Main risk |
|---|---|---|
| Rename field | Add new field and version API | Divergent dual writes |
| Add required attribute | Nullable expansion, backfill, enforce later | Old writers produce NULL |
| Change decimal precision | Shadow column and exact conversion tests | Rounding or overflow |
| Replace procedure signature | New procedure version | Positional callers break |
| Add FK | Clean orphan rows; validate trusted constraint | Scan, blocking |
| Add index | Online/resumable where eligible | Log, storage, plan changes |
| Drop obsolete structure | Prove no consumers, retain recovery artifact | Irreversible data loss |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[New database change] --> B{Persistent data transformation?}
    B -->|Yes| C[Explicit versioned migration]
    B -->|No| D{Desired schema is authoritative?}
    D -->|Yes| E[SQL project and reviewed DACPAC plan]
    D -->|No| C
    C --> F{Old clients still active?}
    E --> F
    F -->|Yes| G[Expand and maintain compatibility]
    F -->|No| H[Review locks and recovery]
    G --> I[Backfill and reconcile]
    I --> J[Switch clients and observe]
    J --> H
    H --> K{Recovery and SLO gates met?}
    K -->|Yes| L[Approve release]
    K -->|No| M[Defer or redesign]
```

### Expand–contract release protocol

```mermaid
sequenceDiagram
    participant O as Old app
    participant D as Database
    participant N as New app
    participant J as Backfill worker
    O->>D: Read and write legacy contract
    Note over D: Expand with nullable shadow field and dual-write API
    N->>D: Write compatible contract
    J->>D: Backfill bounded batches
    J->>D: Verify equality and completeness
    Note over O,N: Drain old versions and switch reads
    N->>D: Use new contract
    Note over D: Separate contract release removes legacy field
```

Choose a canonical value for each phase. Dual writes must occur atomically in the same local transaction; if separate services own the writes, define an outbox/reconciliation protocol instead. Inventory every writer including batch jobs and privileged support scripts. Do not assume a one-time backfill makes concurrent legacy writes safe. Either route all writers through a compatible API or implement another verified synchronization mechanism. Prove the old contract is unused before contraction.

### Recovery decision

```mermaid
flowchart TD
    A[Deployment failure] --> B[Stop promotion and capture evidence]
    B --> C{Outcome known?}
    C -->|No| D[Inspect target state and durable migration history]
    D --> C
    C -->|Yes| E{Uncommitted transactional work?}
    E -->|Yes| F[Rollback and verify]
    E -->|No| G{Compatible application rollback possible?}
    G -->|Yes| H[Restore prior app while retaining expanded schema]
    G -->|No| I{Safe forward correction?}
    I -->|Yes| J[New reviewed migration]
    I -->|No| K[Recovery incident and tested restore plan]
    F --> L[Reconcile]
    H --> L
    J --> L
    K --> L
```

## 05. Practical implementation examples

### Lab prerequisites and setup (A)

Use a disposable SQL Server Developer instance, SSMS or sqlcmd, sufficient storage and a login authorized to create a database. Never run on a real banking database. Run batches in order, in the same session unless otherwise specified. `GO` requires a batch-aware client. The lab intentionally creates a new database and fails if it already exists; do not reuse an existing database with this name.

```sql
USE master;
GO
IF DB_ID(N'DevOpsDecisionLab') IS NOT NULL
    THROW 51000, 'Lab exists; use a fresh isolated instance or approved cleanup.', 1;
GO
CREATE DATABASE DevOpsDecisionLab;
GO
ALTER DATABASE DevOpsDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DevOpsDecisionLab;
GO
CREATE TABLE dbo.Payment
(
    PaymentId bigint NOT NULL CONSTRAINT PK_Payment PRIMARY KEY,
    TenantId int NOT NULL,
    Amount decimal(19,4) NOT NULL,
    CurrencyCode char(3) NOT NULL,
    CONSTRAINT CK_Payment_Amount CHECK (Amount > 0)
);
CREATE TABLE dbo.ReleaseJournal
(
    MigrationId varchar(80) NOT NULL PRIMARY KEY,
    AppliedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME()
);
GO
;WITH N AS
(
    SELECT TOP (10000) ROW_NUMBER() OVER (ORDER BY (SELECT NULL)) AS n
    FROM sys.all_objects a CROSS JOIN sys.all_objects b
)
INSERT dbo.Payment(PaymentId,TenantId,Amount,CurrencyCode)
SELECT n, CASE WHEN n <= 8000 THEN 1 ELSE 2 END,
       CONVERT(decimal(19,4), n * 0.01), 'SGD'
FROM N;
IF (SELECT COUNT_BIG(*) FROM dbo.Payment) <> 10000
    THROW 51001, 'Unexpected seed count.', 1;
GO
CREATE OR ALTER PROCEDURE dbo.WritePaymentV1
    @PaymentId bigint, @TenantId int, @Amount decimal(19,4), @CurrencyCode char(3)
AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.Payment(PaymentId,TenantId,Amount,CurrencyCode)
    VALUES (@PaymentId,@TenantId,@Amount,@CurrencyCode);
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadPaymentV1 @TenantId int
AS
BEGIN
    SET NOCOUNT ON;
    SELECT PaymentId, Amount, CurrencyCode FROM dbo.Payment WHERE TenantId=@TenantId;
END;
GO
```

Expected: 10,000 rows, tenant 1 has 8,000, tenant 2 has 2,000, sum Amount = 500050.0000. This is a synthetic payment model, not a ledger or authentication implementation. In production tenant identity must be authorized; passing a tenant ID is not access control. The journal here is a teaching mechanism, not a replacement for a migration tool's history.

### Lab B — Expand atomically and serialize deployment

Goal: rename `Amount` to `BookedAmount` without breaking V1 clients. Restrict all business writes to the approved procedure API throughout this exercise; direct DML and other writers are deliberately outside the model. The expansion and procedure rewrite are committed together. Use a deployment application lock to coordinate cooperative deployment runners. It does not stop uncoordinated DDL or business DML.

```sql
USE DevOpsDecisionLab;
GO
SET XACT_ABORT ON;
SET LOCK_TIMEOUT 5000;
BEGIN TRY
    BEGIN TRAN;
    DECLARE @rc int;
    EXEC @rc = sys.sp_getapplock
        @Resource=N'Handbook12.SchemaRelease', @LockMode='Exclusive',
        @LockOwner='Transaction', @LockTimeout=5000;
    IF @rc < 0 THROW 51002, 'Could not acquire deployment lock.', 1;
    IF EXISTS (SELECT 1 FROM dbo.ReleaseJournal WHERE MigrationId='V002_Expand')
        THROW 51003, 'Migration already recorded; verify state.', 1;
    ALTER TABLE dbo.Payment ADD BookedAmount decimal(19,4) NULL;
    EXEC sys.sp_executesql N'
        CREATE OR ALTER PROCEDURE dbo.WritePaymentV1
            @PaymentId bigint, @TenantId int, @Amount decimal(19,4), @CurrencyCode char(3)
        AS
        BEGIN
            SET NOCOUNT ON;
            INSERT dbo.Payment(PaymentId,TenantId,Amount,CurrencyCode,BookedAmount)
            VALUES(@PaymentId,@TenantId,@Amount,@CurrencyCode,@Amount);
        END;';
    INSERT dbo.ReleaseJournal(MigrationId) VALUES ('V002_Expand');
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE() <> 0 ROLLBACK;
    SET LOCK_TIMEOUT -1;
    THROW;
END CATCH;
SET LOCK_TIMEOUT -1;
GO
EXEC dbo.WritePaymentV1 10001,1,12.3400,'SGD';
SELECT PaymentId, Amount, BookedAmount FROM dbo.Payment WHERE PaymentId=10001;
```

Expected: the new row has identical values; older rows are NULL in the shadow field. Dynamic SQL above is a fixed deployment string, not constructed from untrusted input, and permits procedure DDL in its own batch while preserving the enclosing transaction. The V1 API remains unchanged. Existing transactions or cached modules must be accounted for in the release window; test concurrent clients. Do not use this journal guard in addition to Flyway/Liquibase for the same transition unless responsibilities are explicit.

### Lab C — Add a versioned API and compatibility checks

```sql
CREATE OR ALTER PROCEDURE dbo.WritePaymentV2
    @PaymentId bigint, @TenantId int, @BookedAmount decimal(19,4), @CurrencyCode char(3)
AS
BEGIN
    SET NOCOUNT ON;
    INSERT dbo.Payment(PaymentId,TenantId,Amount,CurrencyCode,BookedAmount)
    VALUES(@PaymentId,@TenantId,@BookedAmount,@CurrencyCode,@BookedAmount);
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadPaymentV2 @TenantId int
AS
BEGIN
    SET NOCOUNT ON;
    SELECT PaymentId, COALESCE(BookedAmount,Amount) AS BookedAmount, CurrencyCode
    FROM dbo.Payment WHERE TenantId=@TenantId;
END;
GO
EXEC dbo.WritePaymentV2 10002,2,23.4500,'SGD';
IF EXISTS (SELECT 1 FROM dbo.Payment WHERE BookedAmount IS NOT NULL AND BookedAmount<>Amount)
    THROW 51004, 'Dual-write mismatch.', 1;
```

V2 reads fall back to the legacy source until backfill completes. V1 and V2 must return the same logical facts. This lab supports insert-only payments; for mutable rows all update paths must also maintain the invariant. Test SQL consumers that depend on column ordinal or `SELECT *`, ORM mappings, cached metadata, CDC capture schemas and ETL contracts.

### Lab D — Restartable bounded backfill

Run the worker with no ambient transaction and implicit transactions OFF. A separate orchestrator repeats until complete. This simplified lab uses a single worker, NULL as a durable work marker and a stable source. No READPAST is used so a zero-row batch does not silently skip locked records. For multi-worker queues implement an explicit claim/lease protocol; do not assume a high-water mark guarantees completeness under late writes.

```sql
CREATE OR ALTER PROCEDURE dbo.BackfillBookedAmountBatch
    @BatchSize int = 1000
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT <> 0 OR (@@OPTIONS & 2) = 2
        THROW 51005, 'Run without ambient or implicit transaction.', 1;
    IF @BatchSize IS NULL OR @BatchSize NOT BETWEEN 1 AND 5000
        THROW 51006, 'Invalid batch size.', 1;
    DECLARE @Rows int;
    BEGIN TRY
        BEGIN TRAN;
        ;WITH Work AS
        (
            SELECT TOP (@BatchSize) PaymentId, Amount, BookedAmount
            FROM dbo.Payment
            WHERE BookedAmount IS NULL
            ORDER BY PaymentId
        )
        UPDATE Work SET BookedAmount=Amount;
        SET @Rows=@@ROWCOUNT;
        COMMIT;
        SELECT @Rows AS RowsUpdated;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
-- Interrupt after one batch; rerun safely.
EXEC dbo.BackfillBookedAmountBatch @BatchSize=1000;
GO
SET LOCK_TIMEOUT 5000;
DECLARE @Attempts int=0;
WHILE EXISTS (SELECT 1 FROM dbo.Payment WHERE BookedAmount IS NULL)
BEGIN
    IF @Attempts >= 20 THROW 51007, 'Backfill budget exceeded.', 1;
    EXEC dbo.BackfillBookedAmountBatch @BatchSize=1000;
    SET @Attempts += 1;
    WAITFOR DELAY '00:00:00.100';
END;
SET LOCK_TIMEOUT -1;
GO
IF EXISTS (SELECT 1 FROM dbo.Payment WHERE BookedAmount IS NULL OR BookedAmount<>Amount)
    THROW 51008, 'Backfill incomplete or inconsistent.', 1;
SELECT TenantId,CurrencyCode,COUNT_BIG(*) AS Records,
       SUM(Amount) AS OldTotal,SUM(BookedAmount) AS NewTotal
FROM dbo.Payment GROUP BY TenantId,CurrencyCode;
```

Expected: 10,002 rows, all equal; global total 500085.7900. Batch size is not a lock-escalation guarantee; measure actual locks/log usage. Use session cleanup on a failed batch, bounded retry with jitter, durable job identity, telemetry and a deadline. For very large tables repeated scans may be costly; consider a filtered index on pending work (test index maintenance cost), or a durable key-range manifest plus final reconciliation. Avoid adding an index solely because the backfill is slow before examining plans.

### Lab E — Prove failure atomicity

Run independently before contraction. A deliberate exception after DDL simulates a failed transactional migration. Some DDL cannot be grouped inside an explicit transaction; this demonstration is specifically for a supported ALTER TABLE operation.

```sql
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    ALTER TABLE dbo.Payment ADD FailureProbe int NULL;
    THROW 51009, 'Injected deployment failure.', 1;
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE() <> 0 ROLLBACK;
    IF ERROR_NUMBER() <> 51009 THROW;
END CATCH;
IF COL_LENGTH('dbo.Payment','FailureProbe') IS NOT NULL OR @@TRANCOUNT<>0
    THROW 51010, 'Rollback assertion failed.', 1;
```

Expected: no probe column and no open transaction. If a connection drops near commit, the client cannot infer success from its exception: reconnect, inspect migration history and actual schema, reconcile affected data, then decide whether to resume.

### Lab F — Two-session DDL blocking

Session A (keep open; run first):

```sql
USE DevOpsDecisionLab;
BEGIN TRAN;
UPDATE dbo.Payment SET CurrencyCode='SGD' WHERE PaymentId=1;
-- Leave transaction open until B finishes, then run ROLLBACK;
```

Session B:

```sql
USE DevOpsDecisionLab;
SET LOCK_TIMEOUT 2000;
BEGIN TRY
    ALTER TABLE dbo.Payment ADD LockProbe int NULL;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, ERROR_MESSAGE() AS ErrorMessage;
    IF ERROR_NUMBER()<>1222 THROW;
END CATCH;
SET LOCK_TIMEOUT -1;
```

Expected: 1222 while A holds locks. Run `ROLLBACK` in A; verify `COL_LENGTH('dbo.Payment','LockProbe') IS NULL`. If B unexpectedly succeeded because A was not holding the lock, remove the lab probe with `ALTER TABLE dbo.Payment DROP COLUMN LockProbe` before proceeding. Use a third observer with authorized server performance permissions:

```sql
SELECT session_id,blocking_session_id,wait_type,wait_time,wait_resource
FROM sys.dm_exec_requests WHERE database_id=DB_ID(N'DevOpsDecisionLab');
```

Production response: abort the attempted DDL, investigate head blockers and retry only within the approved time budget. Do not automatically terminate blocking financial transactions.

### Lab G — Online/resumable index change (optional)

On an eligible edition and table, run outside any user transaction. Confirm free space, log capacity and lock budget. Do not use the following to claim zero interruption.

```sql
CREATE INDEX IX_Payment_Tenant_Booked
ON dbo.Payment(TenantId,BookedAmount)
WITH (ONLINE=ON, RESUMABLE=ON, MAX_DURATION=5, MAXDOP=2);
GO
SELECT name,state_desc,percent_complete,page_count
FROM sys.index_resumable_operations WHERE object_id=OBJECT_ID('dbo.Payment');
```

Only if paused: `ALTER INDEX IX_Payment_Tenant_Booked ON dbo.Payment RESUME WITH (MAX_DURATION=5, MAXDOP=2);` or, after review, `ALTER INDEX IX_Payment_Tenant_Booked ON dbo.Payment ABORT;`. Small lab indexes may finish immediately. Record completion before contraction. On unsupported editions choose a separately approved offline window. Compare Query Store plans before/after; a useful index can still cause regression elsewhere. Resumable operations cannot be wrapped in the same atomic migration transaction as arbitrary DDL; handle their state explicitly.

### Lab H — Contract in a separate release

Prerequisites: all old clients and jobs drained, no V1 calls over an agreed observation interval, all V2 writes verified, backup and restore strategy approved. The example intentionally fails closed on inconsistency. The exclusive table lock during validation prevents concurrent writes until the contract commits; this is a controlled blocking window, not a zero-downtime guarantee. On a large production table redesign or schedule the validation/DDL window. Run after G has completed or been aborted.

```sql
SET XACT_ABORT ON;
SET LOCK_TIMEOUT 5000;
BEGIN TRY
    BEGIN TRAN;
    DECLARE @rc int, @bad bigint;
    EXEC @rc=sys.sp_getapplock @Resource=N'Handbook12.SchemaRelease',
        @LockMode='Exclusive', @LockOwner='Transaction', @LockTimeout=5000;
    IF @rc<0 THROW 51011, 'Release lock unavailable.', 1;
    SELECT @bad=COUNT_BIG(*) FROM dbo.Payment WITH (TABLOCKX,HOLDLOCK)
    WHERE BookedAmount IS NULL OR BookedAmount<>Amount;
    IF @bad<>0 THROW 51012, 'Contract validation failed.', 1;
    ALTER TABLE dbo.Payment ALTER COLUMN BookedAmount decimal(19,4) NOT NULL;
    ALTER TABLE dbo.Payment WITH CHECK ADD CONSTRAINT CK_Payment_BookedAmount
        CHECK (BookedAmount>0);
    EXEC sys.sp_executesql N'
        CREATE OR ALTER PROCEDURE dbo.WritePaymentV2
            @PaymentId bigint,@TenantId int,@BookedAmount decimal(19,4),@CurrencyCode char(3)
        AS
        BEGIN
            SET NOCOUNT ON;
            INSERT dbo.Payment(PaymentId,TenantId,BookedAmount,CurrencyCode)
            VALUES(@PaymentId,@TenantId,@BookedAmount,@CurrencyCode);
        END;';
    EXEC sys.sp_executesql N'
        CREATE OR ALTER PROCEDURE dbo.ReadPaymentV2 @TenantId int
        AS
        BEGIN
            SET NOCOUNT ON;
            SELECT PaymentId,BookedAmount,CurrencyCode FROM dbo.Payment WHERE TenantId=@TenantId;
        END;';
    DROP PROCEDURE dbo.WritePaymentV1, dbo.ReadPaymentV1;
    ALTER TABLE dbo.Payment DROP CONSTRAINT CK_Payment_Amount;
    ALTER TABLE dbo.Payment DROP COLUMN Amount;
    INSERT dbo.ReleaseJournal(MigrationId) VALUES ('V003_Contract');
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    SET LOCK_TIMEOUT -1;
    THROW;
END CATCH;
SET LOCK_TIMEOUT -1;
GO
IF COL_LENGTH('dbo.Payment','Amount') IS NOT NULL
    THROW 51013, 'Legacy column remains.', 1;
IF (SELECT SUM(BookedAmount) FROM dbo.Payment)<>CONVERT(decimal(38,4),500085.7900)
    THROW 51014, 'Financial control total mismatch.', 1;
EXEC dbo.WritePaymentV2 10003,1,1.0000,'SGD';
```

If an optional index referencing `BookedAmount` prevents the nullability alteration on your configuration, remove that lab index in a reviewed step and recreate after contraction; do not blindly drop production dependencies. Expected before last insert: 10,002 rows, correct sum. After insert: 10,003 rows, 500086.7900. The legacy application cannot be redeployed unchanged after contraction. A forward compatibility repair or tested recovery is now needed. Preserve exact previous values when the transformation is lossy; equality in this toy rename is unusually simple.

### Lab I — SQL project and DACPAC deployment

Use a separate disposable target `DevOpsModelLab` to avoid competing ownership with labs A–H. Install a supported .NET SDK, SqlPackage and Microsoft.Build.Sql templates using your approved package source. Pin exact approved versions in the tool manifest, SDK configuration and project file; placeholders below require replacement. For an existing SSDT project use its supported MSBuild/Visual Studio build environment rather than assuming `dotnet build` works for legacy project formats.

```text
repository/
  database/Bank.Model.sqlproj
  database/Tables/ReleaseMarker.sql
  database/Procedures/
  migrations/                    # only for explicitly migration-owned objects/phases
  tests/contracts/
  ops/backfills/
  deployment/production.publish.xml
  docs/adr/ADR-012.md
  .config/dotnet-tools.json
  global.json
```

Example SDK-style `Bank.Model.sqlproj` (replace `APPROVED_SDK_VERSION` with a tested version before building):

```xml
<Project DefaultTargets="Build">
  <Sdk Name="Microsoft.Build.Sql" Version="APPROVED_SDK_VERSION" />
  <PropertyGroup>
    <Name>Bank.Model</Name>
    <DSP>Microsoft.Data.Tools.Schema.Sql.Sql160DatabaseSchemaProvider</DSP>
    <ModelCollation>1033, CI</ModelCollation>
  </PropertyGroup>
</Project>
```

`Tables/ReleaseMarker.sql`:

```sql
CREATE TABLE dbo.ReleaseMarker
(
    MarkerId int NOT NULL CONSTRAINT PK_ReleaseMarker PRIMARY KEY,
    Description nvarchar(100) NOT NULL
);
```

Build with `dotnet build database/Bank.Model.sqlproj --configuration Release`. Fail the pipeline on build errors and review unresolved dependencies and warnings. If using SQLCMD variables, declare them in the model and supply reviewed environment values. Do not pass secrets as SQLCMD variables that appear in generated scripts. Use a pre-created, empty test database and a connection string supplied by an approved secret/identity provider. The example assumes Bash and a pinned `sqlpackage` executable on PATH; use trusted TLS certificates. The environment variable is illustrative; avoid exposing credential-bearing connection strings through process arguments or CI logs. Integrated authentication or supported token-based authentication is preferable.

```bash
set -euo pipefail
: "${TARGET_CS:?Approved connection required}"
DACPAC=database/bin/Release/Bank.Model.dacpac
mkdir -p evidence
sha256sum "$DACPAC" > evidence/artifact.sha256
common=("/SourceFile:$DACPAC" "/TargetConnectionString:$TARGET_CS"
  /p:BlockOnPossibleDataLoss=True /p:DropObjectsNotInSource=False
  /p:VerifyDeployment=True /p:ScriptDatabaseOptions=False
  /p:RegisterDataTierApplication=True)
sqlpackage /Action:DeployReport "${common[@]}" /OutputPath:evidence/deploy.xml
sqlpackage /Action:Script "${common[@]}" /OutputPath:evidence/deploy.sql
# STOP: review the generated artifacts, confirm target and obtain approval.
# Recheck target state immediately before the next command.
sqlpackage /Action:Publish "${common[@]}"
```

`BlockOnPossibleDataLoss=True` is a guard, not a comprehensive data-integrity test. `DropObjectsNotInSource=False` does not prevent every destructive operation (a modeled object can still require a rebuild). Publish recalculates a deployment plan, so an earlier reviewed script is not necessarily identical to the executed plan if the target changed. Serialize deployments and prohibit unapproved DDL; regenerate and compare plans at the release gate or execute the exact approved script with correct preconditions using a batch-aware client. Do not execute both Script output and Publish for the same change. Treat script output, diagnostics and reports as sensitive artifacts. Review SQLCMD variables, permissions and environment-specific differences explicitly.

After publishing, use a new model version that adds a nullable column to `ReleaseMarker`. Build and review the generated plan; test a clean install and upgrade of the existing target. To demonstrate drift, in the disposable model target only, add `ALTER TABLE dbo.ReleaseMarker ADD UnapprovedProbe int NULL;`. Run:

```bash
sqlpackage /Action:DriftReport "/TargetConnectionString:$TARGET_CS" \
  /OutputPath:evidence/drift.xml
sqlpackage /Action:DeployReport "${common[@]}" /OutputPath:evidence/model-diff.xml
```

DriftReport requires a registered database and reports changes relative to its registered baseline; a model diff compares current target with the DACPAC, subject to comparison options. A non-destructive publish policy may leave extra objects in place. Investigate the probe, remove it using an approved corrective change in the test environment, then verify baseline and registration. Never re-register merely to hide unauthorized changes. Configure a drift gate where registration and deployment tooling support it, and test the gate separately from model comparison.

### Lab J — Flyway and Liquibase workflows (choose one per target)

Use two separate empty scratch databases, `DevOpsFlywayLab` and `DevOpsLiquibaseLab`, if testing both. Provision JDBC driver, authentication, TLS trust, configuration and exact tool version according to vendor documentation. Tool features, editions and command-line syntax can vary by release. Migration files are immutable once promoted. The following examples do not need the custom ReleaseJournal from A–H.

Flyway directory `flyway/sql`:

`V001__create_release_marker.sql`

```sql
CREATE TABLE dbo.ReleaseMarker
(
    MarkerId int NOT NULL PRIMARY KEY,
    Description nvarchar(100) NOT NULL
);
```

`V002__expand_release_marker.sql`

```sql
ALTER TABLE dbo.ReleaseMarker ADD ExternalReference nvarchar(64) NULL;
```

```bash
# FLYWAY_URL, FLYWAY_USER and FLYWAY_PASSWORD or a supported identity
# are supplied securely by the runner; never commit secrets.
flyway -locations=filesystem:flyway/sql info
flyway -locations=filesystem:flyway/sql validate
flyway -locations=filesystem:flyway/sql migrate
flyway -locations=filesystem:flyway/sql validate
```

Test V001 alone first, then promote V002. A second migrate should have no pending versioned transitions. Test the checksum failure by changing an applied script in a disposable branch; restore original bytes afterwards. Flyway repeatable migrations (`R__...`) execute when their checksum changes; use them only for safely repeatable definitions, not unguarded data inserts. `baseline` accepts an existing state at a specified version; reconcile it first. `repair` changes history metadata, not the underlying business schema. Never use it as the first response to a failed release. Test transaction handling and per-script settings such as `executeInTransaction` for special DDL using the pinned version.

Liquibase formatted SQL `liquibase/changelog.sql`:

```sql
--liquibase formatted sql
--changeset handbook:001
CREATE TABLE dbo.ReleaseMarker
(
    MarkerId int NOT NULL PRIMARY KEY,
    Description nvarchar(100) NOT NULL
);
--rollback DROP TABLE dbo.ReleaseMarker;

--changeset handbook:002
ALTER TABLE dbo.ReleaseMarker ADD ExternalReference nvarchar(64) NULL;
--rollback ALTER TABLE dbo.ReleaseMarker DROP COLUMN ExternalReference;
```

```bash
# Set approved connection configuration via supported defaults/environment.
liquibase --changelog-file=liquibase/changelog.sql validate
liquibase --changelog-file=liquibase/changelog.sql status --verbose
liquibase --changelog-file=liquibase/changelog.sql update-sql
# Review and approve generated SQL before applying.
liquibase --changelog-file=liquibase/changelog.sql update
```

Rollback definitions are deliberately destructive here: they are demonstration metadata, not instructions to delete live data. Once data is stored, dropping the column/table loses it. Test rollback SQL on a disposable copy and prefer forward corrections. Liquibase uses DATABASECHANGELOG and DATABASECHANGELOGLOCK; investigate stale locks with the owning runner before release. Default transactional behavior is desirable for supported changes. If `runInTransaction:false` is required, isolate one operation per changeset and document detection and recovery of partial execution. Never blindly clear checksums or unlock an active runner. Validate history and actual target definitions independently.

### Lab K — Database unit and integration tests

Run after contraction on the main lab. Test the procedure inside an outer transaction and roll back the fixture. The sample procedure has no independent commit. Negative tests assert the expected SQL Server error number, not merely that any failure occurred.

```sql
USE DevOpsDecisionLab;
GO
SET XACT_ABORT OFF;
BEGIN TRY
    BEGIN TRAN;
    EXEC dbo.WritePaymentV2 900001,1,5.2500,'SGD';
    IF NOT EXISTS (SELECT 1 FROM dbo.Payment WHERE PaymentId=900001 AND BookedAmount=5.2500)
        THROW 51020, 'Write contract failed.', 1;
    ROLLBACK;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
IF EXISTS (SELECT 1 FROM dbo.Payment WHERE PaymentId=900001)
    THROW 51021, 'Test fixture leaked.', 1;
GO
BEGIN TRY
    EXEC dbo.WritePaymentV2 900002,1,-1.0000,'SGD';
    THROW 51022, 'Negative payment was accepted.', 1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>547 THROW;
END CATCH;
GO
IF EXISTS (SELECT 1 FROM dbo.Payment WHERE PaymentId=900002)
    THROW 51023, 'Invalid payment persisted.', 1;
SELECT name,is_disabled,is_not_trusted
FROM sys.check_constraints WHERE parent_object_id=OBJECT_ID('dbo.Payment');
```

Expected: trusted enabled positive-amount check, no test fixture rows. Test under the actual runtime role in a production-like database: direct DML must be denied, approved procedure execution permitted, tenant scoping enforced. The lab does not configure a production RBAC or RLS design; see Guide 07. Integration tests should use independent connections, real client drivers, retries, transaction isolation and old/new binaries. Use sanitized fixtures, never customer data in CI.

### Lab L — Test cleanup

Close lab connections, stop workers, retain required evidence, and have the operator verify the isolated database name and instance. Drop disposable lab databases using the normal approved DBA cleanup procedure only. Do not use forced disconnect or unconditional drop scripts in shared environments. Remove test tool credentials, artifacts containing SQL text and temporary local secrets.

## 06. Enterprise scenarios and change governance

### Banking release archetypes

| Scenario | Design | Critical acceptance evidence |
|---|---|---|
| Payment amount rename | Versioned APIs + atomic dual write | Per-payment equality and per-currency totals |
| Currency precision change | Shadow decimal, conversion proof, approved rounding rules | Exact representability; reject overflow and rounding |
| Ledger schema evolution | Append compatible fields; never rewrite posted history casually | Balanced journals, immutable transaction identity |
| New tenant-scoped FK | Backfill tenant ownership, detect orphan/cross-tenant rows, validate FK | Trusted constraint and negative authorization tests |
| Settlement cutoff change | Version business rule and effective date | Old/new results by settlement window, cutoff reconciliation |
| CDC schema change | Version capture instance and consumer contract | Overlap without gaps, cursor and replay tests |
| Index rollout | Eligible online/resumable operation, observe Query Store | Tail latency, plan regressions, log and replica capacity |
| Tenant fleet upgrade | Canary shards, per-target state, paused promotion | No skipped tenants; version skew within supported matrix |

For decimal conversion, `TRY_CONVERT` detects some failures but does not prove losslessness because rounding can succeed. Compare round-trip values in a type wide enough to represent the original; explicitly define currency and scale semantics. Never aggregate amounts across currencies as a financial control total. Pair totals with counts, unique business identifiers, per-record equality and balanced debit/credit checks. A matching total alone can hide offsetting errors.

### Governance and evidence

Use a change record with business owner, technical owner, affected services and tenants, release window, risk assessment, artifact digest, expected starting version, exact scripts/reports, approver identities, backup/restore proof, SLO thresholds, execution identity, actual timestamps, result, exceptions, and reconciliation sign-off. Separate schema expansion, backfill, client cutover and destruction into independently auditable gates. For emergency fixes use a time-limited break-glass identity, record actions and integrate the fix into source control. This is a reference governance model, not a claim of compliance with any particular banking regulation.

```mermaid
flowchart LR
    A[Commit and peer review] --> B[CI build and tests]
    B --> C[QA upgrade]
    C --> D[Staging load and recovery test]
    D --> E[Production change approval]
    E --> F[Canary target]
    F --> G{SLO and reconciliation pass?}
    G -->|Yes| H[Promote remaining targets]
    G -->|No| I[Stop and recover]
    H --> J[Independent sign-off]
```

### CI/CD reference pipeline

Use trunk-based development with short-lived branches where possible. Enforce PR review, protected main, signed or otherwise verified artifacts, branch checks and code ownership. Release branches may support regulated windows or maintained versions, but must have explicit forward-merge policy. Reserve migration versions centrally or use sortable collision-resistant versions; CI rejects duplicate versions. If branches merge out of order, do not simply enable out-of-order execution without testing supported upgrade paths. Never renumber applied migrations. A hotfix becomes a new migration and is merged into all supported lines.

| Pipeline stage | Automated work | Fail-closed gate |
|---|---|---|
| PR | Lint SQL, scan secrets, check duplicate migration IDs, build model | Review dangerous DDL and compatibility |
| CI | Pin tools, build, clean install, upgrade test, database and client tests | Test results and artifact digest |
| Package | Publish DACPAC/migrations, config templates, release manifest | Immutable signed/protected artifact |
| QA | Apply same artifact to representative starting version | Functional and negative tests |
| Staging | Production-scale sanitized data, rehearsal, lock and recovery tests | Time, capacity and recovery budgets |
| Preproduction | Compare target state, generate target-specific plan, verify backup | Independent approval and identity |
| Production | Acquire release lease, deploy canary, verify then batch promote | Stop on failed assertion or SLO |
| Postrelease | Reconcile, observe, document and retire credentials | Business owner sign-off |

Example GitHub Actions skeleton: runner labels and environment protection are assumed to be configured by the organization. It is a template, not a turnkey workflow; the repository must supply the scripts and a pinned tool manifest. For Azure DevOps the same gates can be implemented with protected environments, approvals/checks, pipeline artifacts and service connections. Do not put production secrets into build jobs or expose self-hosted production runners to untrusted pull requests.

```yaml
name: database-release
on:
  workflow_dispatch:
permissions:
  contents: read
jobs:
  build:
    runs-on: [self-hosted, isolated-db-ci]
    steps:
      - uses: actions/checkout@v4 # pin approved full commit SHA in production
      - run: dotnet tool restore
      - run: dotnet build database/Bank.Model.sqlproj -c Release
      - run: ./ci/test-clean-and-upgrade.sh
      - run: ./ci/package-release.sh
      - uses: actions/upload-artifact@v4
        with:
          name: database-release
          path: release/
          if-no-files-found: error
  production:
    needs: build
    if: github.ref == 'refs/heads/main'
    environment: production-database
    concurrency:
      group: bank-production-database
      cancel-in-progress: false
    runs-on: [self-hosted, protected-db-deploy]
    steps:
      - uses: actions/download-artifact@v4
        with:
          name: database-release
          path: release/
      - run: ./release/verify-artifact.sh
      - run: ./release/plan-and-deploy-with-gates.sh
      - run: ./release/reconcile.sh
```

The protected environment approval happens before the production job; the target-specific plan needs its own review gate before execution (e.g., separate plan and protected apply jobs with verified plan hashes). The scripts must enforce that gate, acquire a target-side lock, verify starting schema, limit timeouts and stop promotion on failure. Do not interpret a successful artifact upload as a deployment approval. Pin third-party actions by verified commit, isolate runners, protect artifact storage, and use a trusted execution path for packaged scripts. An orchestrator's concurrency control is not a substitute for target-side coordination.

### Fleet release state

For each tenant database or shard maintain target identity, expected and observed version, artifact digest, lease owner/epoch, attempt count, phase, timestamps, verification result and recovery status in a durable control plane. Do not store the only deployment record in a transient runner workspace. Upgrade in bounded batches; cap concurrency to avoid shared storage/network saturation. Stop on mismatch. Support mixed schema versions during rolling deployment; routing must reject unsupported versions. Database restore can rewind local history, so verify external release records against the restored state. Avoid a global transaction across an entire fleet.

## 07. Performance, security and operations

### Preflight queries and resource monitoring

Run read-only checks with approved diagnostic permissions, on the verified target. SQL Server 2022 server/database performance DMVs may require `VIEW SERVER PERFORMANCE STATE` or `VIEW DATABASE PERFORMANCE STATE` (permissions vary by DMV and platform). Do not grant sysadmin merely to collect metrics.

```sql
SELECT DB_NAME() AS DatabaseName, SERVERPROPERTY('ServerName') AS ServerName,
       SERVERPROPERTY('ProductVersion') AS ProductVersion,
       SERVERPROPERTY('Edition') AS Edition;
SELECT name, compatibility_level, recovery_model_desc, log_reuse_wait_desc,
       state_desc, is_read_only
FROM sys.databases WHERE database_id=DB_ID();
SELECT total_log_size_in_bytes/1048576.0 AS LogMB,
       used_log_space_in_percent
FROM sys.dm_db_log_space_usage;
SELECT name,type_desc,size*8.0/1024 AS SizeMB,
       growth,is_percent_growth,max_size
FROM sys.database_files;
SELECT name,is_disabled,is_not_trusted FROM sys.foreign_keys;
SELECT name,is_disabled,is_not_trusted FROM sys.check_constraints;
SELECT actual_state_desc,readonly_reason,current_storage_size_mb,max_storage_size_mb
FROM sys.database_query_store_options;
```

File size is not free disk capacity. Check volume free space, autogrowth, backup/log truncation health, tempdb, replica queues and storage throughput using DBA tooling. For Availability Groups measure send and redo queues and replica synchronization; coordinate deployment on writable primary and check downstream reader compatibility. Schema changes can increase log generation and redo lag. Ensure maintenance tasks and schema deployments do not compete unexpectedly.

```sql
SELECT session_id,blocking_session_id,status,command,wait_type,wait_time,
       cpu_time,total_elapsed_time,logical_reads,writes
FROM sys.dm_exec_requests WHERE database_id=DB_ID();
SELECT object_id,index_id,name,state_desc,percent_complete,page_count
FROM sys.index_resumable_operations;
```

### Benchmark worksheet

Measure end-to-end and database metrics in a preproduction copy using equivalent workload, data size/skew, concurrency, statistics, compatibility level and warm/cold conditions. Repeat trials; do not clear global caches on production. Use actual execution plans, `SET STATISTICS IO,TIME ON`, Query Store weighted interval statistics and application percentile metrics. Include lock wait and timeout behavior, error rates, CPU, log bytes generated, storage latency, AG queues and backfill throughput. Compare baseline, expansion, migration under load and final state. The table is a recording template, not measured data.

| Metric | Baseline | During expansion | During backfill | Final | Example gate (adapt) |
|---|---|---|---|---|---|
| Payment p99 latency | TBD | TBD | TBD | TBD | <= approved SLO |
| Lock wait / DDL timeout | TBD | TBD | TBD | TBD | No unbounded wait |
| Failed valid requests | TBD | TBD | TBD | TBD | Within error budget |
| Duplicate postings | TBD | TBD | TBD | TBD | Zero |
| Per-currency mismatch | TBD | TBD | TBD | TBD | Zero |
| Log used % / growth | TBD | TBD | TBD | TBD | Within DBA capacity |
| Replica redo lag | TBD | TBD | TBD | TBD | Within recovery budget |
| Backfill rows/s | TBD | TBD | TBD | TBD | Meets release deadline |

Backfill estimate: if N rows remain and sustained processing is r rows/sec, nominal duration is N/r seconds. If new pending work arrives at rate a, recovery time is N/(r-a) only when r>a. Include retries, log backups, pauses, lock waits and changing workloads. If the deadline cannot be met without harming the SLO, slow down or reschedule; do not enlarge transactions blindly.

### Security standards

- Separate build, deployment, app runtime and read-only observation identities. Use least privilege scoped to database and approved operations; schema publishing may need broad DDL permissions, so issue short-lived credentials and constrain network access.
- Prefer supported integrated identity or managed/workload identity where the platform supports it; SQL Server on-premises and Azure SQL do not share every authentication feature. Use approved vault and TLS trust; never commit passwords or set `TrustServerCertificate=True` in production as a shortcut.
- Mask/limit diagnostics, generated scripts and SQLCMD substitutions; process argument visibility and command tracing can leak secrets. Rotate and revoke temporary credentials after release.
- Review ownership chaining, RLS, audit policies, certificate-signed modules and permissions. Altering a signed module removes its signature; re-sign and test before traffic reaches it. Preserve encryption protectors and backup recovery dependencies.
- Store sanitized test data, restrict schema exports and validate that development cannot connect to production by default. Auditable emergency access must be time-limited.

### Operational runbooks

| Trigger | Immediate containment | Verify before resuming | Durable resolution |
|---|---|---|---|
| DDL lock timeout | Stop release and leave business transactions intact | Actual schema, no open deploy transaction, head blocker | Smaller change or approved window |
| Backfill fails mid-run | Stop worker, preserve progress and logs | Committed batches, remaining rows and control totals | Fix cause and resume idempotently |
| Unknown commit outcome | Do not rerun blindly | Migration history plus actual state and data | Mark verified success or corrective migration |
| Query plan regression | Pause promotion; evaluate reversible app/plan mitigation | Query Store, old/new parameters and SLO | Tune or correct release; remove temporary mitigation |
| History checksum mismatch | Freeze deployment | Compare original artifact, history and physical schema | Restore original script or reviewed corrective migration |
| Unauthorized schema drift | Isolate deploy path, preserve evidence | Security impact, audit, ownership | Approved remediation and source reconciliation |
| Log growth or replica lag | Pause data movement | Disk, log reuse reason, backup/replica health | Capacity adjustment or smaller batches |
| Contract data loss | Declare incident, stop affected writes if authorized | Restore copy, identify missing facts, reconcile newer writes | Business-approved forward repair or recovery cutover |

### Rollback versus roll-forward

A transaction rollback only undoes uncommitted work. Application rollback is often best during expansion, when old schema remains usable. An inverse migration can be acceptable for a proven lossless reversal with no new dependencies, but can destroy values written since release. Forward correction is preferred for already committed changes when business invariants can be restored. A restore may require downtime and discard subsequent valid writes if performed directly over the live target; restore to an isolated database first, validate and plan reconciliation/cutover. Document recovery model and log chain, full/differential/log backups, encryption keys, target point and RPO/RTO. `RESTORE VERIFYONLY` is useful but not a substitute for actual restore and business validation. Avoid running nontransactional migration steps without a durable state and recovery contract.

## 08. Best practices and anti-patterns

| Anti-pattern | Recommended alternative |
|---|---|
| Production edits without source control | Reviewed versioned change and emergency reconciliation |
| Rebuild artifact per environment | Build once, promote digest |
| Treat DACPAC as backup | Native tested backup/restore plan |
| Treat BACPAC as point-in-time backup | Preserve full/log recovery chain |
| Assume data-loss guard proves safety | Inspect generated plan and test data |
| Disable all deployment validation | Explicit review and narrow exceptions |
| Approve a stale plan | Recheck target and regenerate under release coordination |
| Two tools own the same tables | Assign one authority per object/transition |
| Edit applied migrations | Add corrective versioned migration |
| Use repair to silence mismatches | Investigate schema and history first |
| Clear locks without checking owner | Verify runner and transaction state |
| Rename/drop in one release | Expand, migrate, observe, contract |
| Add NOT NULL before old writers drain | Compatible expansion and final enforcement |
| SELECT * across versioned APIs | Explicit projection and contract tests |
| Dual writes in separate transactions | Atomic API or durable integration protocol |
| One massive UPDATE | Restartable bounded batches |
| Persist only last processed ID | Validate late arrivals, durable work state |
| Believe online means lock-free | Lock budgets and workload tests |
| Automatically kill production blockers | Human-approved mitigation |
| Unbounded retry | Deadline, classification and jitter |
| Retry ambiguous commit blindly | Inspect durable outcome |
| Disable constraints permanently | Clean data and validate trusted constraints |
| Restore live DB without reconciliation | Restore separately and plan cutover |
| Secrets in publish profiles or logs | Approved secret injection and redaction |
| Ignore module signatures after ALTER | Re-sign and verify access |
| Use production customer data in CI | Synthetic or approved sanitized fixtures |
| Skip clean install or supported upgrades | Test both paths |
| Drop legacy fields based solely on elapsed time | Prove absence of old consumers |
| Ignore CDC and reporting consumers | Version contracts and replay tests |
| Mark migration complete before verification | Separate execution and business sign-off |

## 09. Testing and validation strategies

### Test matrix

| ID | Test | Expected outcome |
|---|---|---|
| T01 | Build schema model from clean checkout | Reproducible compiled artifact |
| T02 | Clean install | All required objects and trusted constraints |
| T03 | Upgrade each supported version | Expected schema and preserved data |
| T04 | Reapply deployment | No duplicate migration effects |
| T05 | Change applied script checksum | History validation fails |
| T06 | Add unapproved schema object | Independent drift check detects it |
| T07 | Old application on expanded schema | Existing read/write contracts succeed |
| T08 | New application on expanded schema | New API succeeds and reads match |
| T09 | New application on old schema | Safely blocked by release compatibility gate |
| T10 | Mixed old/new concurrent writes | Atomic shadow equality |
| T11 | Backfill interruption | Resume with no duplicated effects |
| T12 | Backfill rerun | No pending rows or unexpected mutations |
| T13 | Failure after DDL inside transaction | Rollback of supported transactional DDL |
| T14 | Connection loss near commit | Outcome resolved from actual state/history |
| T15 | DDL blocked by long transaction | Bounded wait and no leaked transaction |
| T16 | Concurrent deploy runners | One authorized owner proceeds |
| T17 | Invalid amount | Expected constraint rejection |
| T18 | Conversion boundary values | No silent rounding or overflow |
| T19 | Cross-tenant access/write | Denied; test real runtime principal |
| T20 | Permission and signature regression | Effective access remains least privilege |
| T21 | CDC/report consumer upgrade | No gaps, contract break or duplicate effect |
| T22 | Online index pause/resume | Explicit state and safe completion |
| T23 | SLO under backfill load | Within approved latency/error budget |
| T24 | Log/storage/replica stress | Pause before capacity breach |
| T25 | Contract with pending rows | Fail closed |
| T26 | Contract with remaining V1 client | Release gate rejects contraction |
| T27 | Restore to isolated target | Recovery objectives measured and data reconciled |
| T28 | Canary failure | Further targets not upgraded |
| T29 | Secret exposure scan | No credential-bearing artifact/log |
| T30 | Financial reconciliation | Counts, keys, currency totals and invariants pass |

### Acceptance and test implementation

Use independent expected values from the seed or a signed baseline, not two results generated by the same faulty expression. Verify exact object and column definitions using catalog views, FK trust, permissions, procedure outputs and data. Compare row identities in both directions with `EXCEPT`; use duplicate checks and per-key equality because EXCEPT is distinct. Test actual app versions with driver and ORM settings. Unit tests for pure database logic can use tSQLt or transaction-scoped fixtures; integration tests need real commits and multiple connections, not just mocks. Test network disconnects, forced cancellation, permission failures and disk-pressure simulations only on isolated infrastructure with operator authorization. Do not manufacture benchmark results.

Run scripts in CI with a batch-aware client and fail on SQL errors, e.g., classic `sqlcmd -b -E -S "$LAB_SERVER" -d DevOpsDecisionLab -i tests.sql` using configured secure transport and integrated authentication where supported. Use separate scripts per phase and ensure nonzero exit stops promotion. CI tools must capture logs without secrets. A client timeout is not proof that SQL Server rolled back; verify state.

## 10. Production readiness checklist

### Design and compatibility

- [ ] Business owner, source of truth and affected consumers identified.
- [ ] Exactly one schema authority per target/object/phase defined.
- [ ] Migration IDs unique and applied versions immutable.
- [ ] Old/new compatibility matrix and API versioning reviewed.
- [ ] All writers and readers inventoried, including jobs and CDC.
- [ ] Exact data types, conversion rules and business invariants tested.
- [ ] Destructive operations isolated to separately approved release.
- [ ] Tenant isolation and permissions independently verified.

### Build and release

- [ ] Tool/SDK/driver/engine versions and edition pinned or recorded.
- [ ] Artifact digest verified; identical artifact promoted across environments.
- [ ] Clean install and all supported upgrade paths pass.
- [ ] Target identity, schema version and drift status verified.
- [ ] Target-specific plan reviewed; destructive changes explicitly approved.
- [ ] Deployment lease/serialization and bounded timeouts tested.
- [ ] Separate protected identity and secret handling verified.
- [ ] Production-scale rehearsal and compatibility tests passed.

### Capacity and recovery

- [ ] Log, disk, tempdb and replica capacity available.
- [ ] Backfill checkpoints, idempotency and stop thresholds tested.
- [ ] Online/resumable eligibility confirmed; paused-state recovery documented.
- [ ] Backup chain, encryption keys and actual restore proven.
- [ ] Recovery objectives, rollback/roll-forward and ambiguous outcome runbook approved.
- [ ] Canary and fleet pause/abort gates verified.

### Verification and closure

- [ ] Application SLIs, Query Store and blocking signals monitored.
- [ ] Post-deploy schema, migration records and constraint trust verified.
- [ ] Financial counts, currency totals, identities and business invariants reconciled.
- [ ] No unexpected permissions, unsigned modules or secret leaks.
- [ ] Old consumers confirmed absent before contraction.
- [ ] Release evidence archived; exceptions and sign-offs recorded.
- [ ] Temporary access revoked and follow-up actions assigned.

## 11. Architecture Decision Record (ADR)

### ADR-012 — Controlled schema evolution and immutable database releases

**Status:** Proposed reference; requires organization-specific approval.

**Context:** A multi-tenant financial platform must evolve SQL Server schemas while supporting rolling application deployments, strict data integrity, independently auditable changes and bounded disruption. Desired-state models simplify review and provisioning, while large data transformations require explicit control of execution order, transaction boundaries and restartability.

**Decision:** Adopt a migration-led release process for the payment schema, with immutable, reviewed versioned transitions and separate resumable data jobs. Maintain a SQL project as a buildable desired-state verification model. In this hybrid the project is not independently published over migration-owned production objects; any state-based deployment elsewhere must have explicitly separate scope and authority. Use expand–migrate–contract, versioned procedure APIs, target-specific preflight, canary release, durable deployment history and business reconciliation. Choose Flyway or Liquibase per team standard after a tool proof of concept; do not run both against the same owned schema. Use SQL Server 2022 compatibility 160 as the tested reference, with edition-specific DDL checks. Keep runtime identities separate from deployment identities.

**Alternatives considered:** DACPAC-only (simple model changes and provisioning, but more care for transformations and target-generated plans); migrations-only (explicit transitions, but independent schema drift and clean provisioning need discipline); uncoordinated hybrid (rejected because conflicting authorities can undo changes); big-bang outage (reserved for changes that cannot satisfy safe online compatibility).

**Consequences:** More release phases, temporary duplicate columns and APIs, extra reconciliation, longer coexistence windows and additional automation. Benefits: reviewable data transitions, repeatable deployments, safer application rollback during expansion, and clear operational recovery. No guarantee of zero locks or zero downtime. Final destructive change requires separate approval.

**Acceptance:** All relevant T01–T30 tests pass; no unauthorized access or financial mismatch; SLO, recovery and capacity gates approved; immutable artifact and actual execution recorded. Review after a major engine/tool upgrade, material incident, or changed regulatory/business requirements.

### Reusable ADR template

```text
ADR ID / title:
Status / date / owners / approvers:
Business context and invariants:
Current schema and supported application versions:
Alternatives and trade-offs:
Chosen deployment authority and tool versions:
Artifact identity and target scope:
Compatibility / expand / migrate / contract plan:
Lock, log, storage and workload budgets:
Security, audit and tenant controls:
Verification and reconciliation criteria:
Failure handling, rollback, roll-forward and restore plan:
Consequences and residual risks:
Evidence links and review triggers:
```

## 12. Official references and further reading

Microsoft documentation (version-specific pages should be checked against the deployed engine):

1. [SQL database projects overview](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/sql-database-projects?view=sql-server-ver16)
2. [SQL database project tools](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/sql-projects-tools)
3. [Get started with SQL database projects](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/get-started)
4. [Create and deploy a SQL project](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/tutorials/create-deploy-sql-project)
5. [SQL projects automation](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/sql-projects-automation)
6. [SqlPackage overview](https://learn.microsoft.com/en-us/sql/tools/sqlpackage/sqlpackage)
7. [SqlPackage Publish](https://learn.microsoft.com/en-us/sql/tools/sqlpackage/sqlpackage-publish)
8. [SqlPackage DeployReport and DriftReport](https://learn.microsoft.com/en-us/sql/tools/sqlpackage/sqlpackage-deploy-drift-report)
9. [Compare a database and a project](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/howto/compare-database-project)
10. [Register a database as a DAC](https://learn.microsoft.com/en-us/sql/tools/sql-database-projects/concepts/data-tier-applications/register-database-as-dac)
11. [Online index operations](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/perform-index-operations-online)
12. [Guidelines for online index operations](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/guidelines-for-online-index-operations)
13. [How online index operations work](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/how-online-index-operations-work)
14. [Resumable add table constraints](https://learn.microsoft.com/en-us/sql/relational-databases/security/resumable-add-table-constraints)
15. [CREATE INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-index-transact-sql?view=sql-server-ver16)
16. [ALTER TABLE](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-table-transact-sql?view=sql-server-ver16)
17. [sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
18. [SET LOCK_TIMEOUT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-lock-timeout-transact-sql)
19. [TRY...CATCH](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/try-catch-transact-sql)
20. [Backup and restore of SQL Server databases](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/back-up-and-restore-of-sql-server-databases)
21. [Monitoring performance by using Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
22. [SQL Server transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)

Official vendor references:

23. [Flyway database DevOps practices](https://documentation.red-gate.com/flyway/database-development-using-flyway/database-devops-practices)
24. [Flyway migrations](https://documentation.red-gate.com/flyway/flyway-concepts/migrations)
25. [Flyway validate](https://documentation.red-gate.com/flyway/reference/commands/validate)
26. [Liquibase runInTransaction](https://docs.liquibase.com/reference-guide/changelog-attributes/runintransaction)

Core project, SqlPackage, online-operation and vendor behavior was checked against retrieved official documentation during preparation; additional Microsoft links are provided for implementation review. The SQL examples, SDK/tool configuration templates, CI workflow and Mermaid diagrams require execution or rendering in the target environment. No live SQL Server tests or production benchmarks were performed.
