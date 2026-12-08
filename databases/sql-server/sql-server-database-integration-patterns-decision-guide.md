---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Database Integration Patterns — Decision Guide

> SQL Server Engineering Handbook · Guide 10 of 14 · SQL Server 2022 / compatibility level 160 · 2026-12-02

**Audience:** database engineers, application developers, architects, SREs and reviewers. **Scope:** reliable data exchange between transactional databases, services and analytical systems. Examples use synthetic SGD-denominated payments; they are not a certified financial ledger. SQL Server Agent must be available and running for the CDC lab; use a disposable Developer Edition instance. Scripts use SSMS/sqlcmd `GO` batch separators. No live SQL Server or broker execution has been performed; expected outcomes are hypotheses to validate.

## 01. Core principles and mental models

Integration is a correctness problem before it is a transport problem. Establish the source of truth, unit of atomicity, change identity, ordering scope, allowable lag, replay horizon, and recovery owner before selecting technology.

- **State replication:** downstream consumers need the latest state, including deletions. Change Tracking (CT) is often sufficient.
- **Change replication:** consumers need retained row-level mutations, including intermediate updates. CDC exposes captured changes from the transaction log asynchronously.
- **Domain events:** consumers need business intent such as `PaymentPosted`, not inferred column differences. Write explicit events with the domain mutation in a local transaction.
- **History:** analysts need historical row state as recorded by the database. System-versioned temporal tables support this, not a durable event subscription.
- **Delivery versus effect:** at-least-once delivery can produce exactly-once *local database effects* through transactional deduplication. It does not imply exactly-once network delivery or external effects.
- **Consistency:** eventual consistency needs an explicit convergence contract, maximum acceptable age, error visibility and reconciliation. A timeout is not proof of failure.

Define three independent identities: business request ID (retry identity), event ID (delivery identity), and aggregate version (ordering identity). A source checkpoint identifies extraction progress, not a business event. Never use an application timestamp alone as a strict commit-order cursor.

```mermaid
flowchart LR
    A[Business command] --> B[Authoritative SQL transaction]
    B --> C[Business state]
    B --> D[Outbox event]
    D --> E[Relay]
    E --> F[Message broker]
    F --> G[Consumer transaction]
    G --> H[Inbox and projection]
    C --> I[CDC or CT extraction]
    I --> J[Analytical target]
    H --> K[Reconciliation]
    J --> K
```

Integration contract example: payment events are immutable; order is defined per payment, not globally; duplicate delivery is permitted; a projection converges within an agreed service objective; unresolved discrepancies remain visible and block settlement where required. These are design choices, not guarantees provided by SQL Server alone.

## 02. Architecture and internal mechanisms

### 2.1 CDC

CDC reads committed log changes through a capture process. On SQL Server, capture and cleanup are normally SQL Server Agent jobs; transactional replication can share the log reader. A capture instance defines a captured column set and generated query functions. Retention is finite; capture lag and cleanup can make the valid LSN interval differ from current source state. Monitor both capture and consumers [R1–R5].

`__$start_lsn` identifies commit order within the database, `__$seqval` sequences changes within a transaction, and `__$operation` describes delete (1), insert (2), update-before (3) or update-after (4). `all update old` requests both update images; `all` omits the before image. Net changes require an eligible unique key and explicit enablement; net results discard intermediate changes. Do not assume a CDC row uniquely identifies a business event or use an LSN as a global clock across databases. Preserve complete commit-LSN groups when batching. Use the generated functions rather than relying on internal change-table layouts.

The extraction range is closed at both ends. Store the last fully applied high LSN, then call `sys.fn_cdc_increment_lsn` for the next low endpoint. Validate against the capture instance minimum and the database maximum. An expired cursor requires reinitialization, not silently moving forward. A cleanup race can still invalidate a range; handle extraction errors and revalidate.

```mermaid
flowchart LR
    L[Transaction log] --> C[Asynchronous capture]
    C --> T[CDC change tables]
    T --> R[Reader: inclusive LSN interval]
    R --> S[Durable target transaction]
    S --> W[Checkpoint last high LSN]
    T --> X[Retention cleanup]
```

### 2.2 Change Tracking

CT tracks changed primary keys and metadata, not historical row images. Multiple modifications can collapse to one net change; join to current source rows to obtain values. Deleted keys need tombstones at the target. A database change version is not a rowversion or a CDC LSN. Validate `CHANGE_TRACKING_MIN_VALID_VERSION` for every tracked table, capture `CHANGE_TRACKING_CURRENT_VERSION`, and enumerate within one snapshot transaction [R6–R8]. Enable snapshot isolation explicitly; RCSI alone is statement-scoped. Persist extracted batches before closing the snapshot or use a bounded in-memory buffer; do not keep snapshots open across remote calls.

### 2.3 Temporal tables

System-versioned tables maintain current and historical rows with UTC system periods based on transaction begin time. `FOR SYSTEM_TIME AS OF` reconstructs recorded state; it is not business-effective dating or a change delivery cursor. History retention and privileged modification must be governed. Multiple updates inside one transaction can produce zero-duration history rows not visible through normal temporal queries. CDC and CT can be enabled on the current temporal table, not the history table [R9–R10].

### 2.4 Outbox, inbox and broker

The outbox is a durable event intent committed with business state. A relay leases eligible records, publishes outside the database transaction, and marks success only after broker acknowledgement. A crash after publish but before marking success causes duplicate delivery. The inbox uses a unique consumer/event key and commits deduplication with local effects, acknowledging only after commit. If external effects are required, use another outbox or the external provider's durable idempotency contract.

```mermaid
sequenceDiagram
    participant A as Application
    participant S as Source SQL
    participant R as Relay
    participant B as Broker
    participant C as Consumer SQL
    A->>S: Begin, mutate, insert outbox, commit
    R->>S: Lease event
    R->>B: Publish stable EventId
    B-->>R: Durable acknowledgement
    R->>S: Mark published if lease matches
    B->>C: Deliver event
    C->>C: Insert inbox and apply effect atomically
    C-->>B: Acknowledge after commit
    Note over R,C: Lost acknowledgements can cause replay
```

### 2.5 Service Broker

SQL Server Service Broker provides transactional queues, services, contracts, message types and dialogs. Sending and receiving participate in database transactions. Dialog ordering is scoped to a conversation; multiple dialogs do not establish global ordering. Conversation groups coordinate processing. Queues may use internal activation procedures or external readers. Handle `EndDialog` and `Error` messages, monitor transmission status, and terminate completed dialogs on both sides. Five receive-transaction rollbacks can disable a queue under default poison handling; quarantine bad messages rather than blindly rolling back forever [R11–R13]. Cross-instance messaging needs routes, endpoints and security configuration; the lab is local only.

### 2.6 ETL, ELT and distributed consistency

ETL transforms before loading curated data; ELT loads governed raw data then transforms in the target engine. Either may use CDC, CT, file manifests or scheduled snapshots. Track lineage, schema, batch ID, source cutoff, validation totals and atomic target publication. A local SQL transaction cannot atomically commit a generic HTTP request. MSDTC can coordinate supported resource managers using two-phase commit, with additional latency, availability coupling, recovery and platform constraints. A saga coordinates local commits and compensations; compensation is a new business operation, not a database rollback [R14–R16].

## 03. Capability comparison matrices

| Mechanism | Data exposed | Ordering/cursor | History | Main trade-off |
|---|---|---|---|---|
| CDC all changes | Captured row changes | Commit LSN, sequence | Retention-bound | Capture lag, log/storage cost |
| CDC net changes | Final changes per key/window | LSN interval | Collapsed | Intermediate actions lost |
| CT | Changed keys, operation, metadata | Database version | No row images | Requires consistent source read |
| Temporal | Row versions | System period | Policy-bound | Not an event feed |
| Outbox | Explicit business events | Application-defined | Policy-bound | Relay and duplicate handling |
| Service Broker | Application messages | Conversation | Queue until consumed | SQL-centric operations |
| Full snapshot | Current state | Snapshot/cutover ID | As stored | Transfer cost, deletion detection |

| Requirement | Preferred starting point | Caution |
|---|---|---|
| Latest replica | CT | Reinitialize expired checkpoint |
| Audit-like row mutations | CDC plus independent audit where needed | CDC alone is not tamper-evident audit |
| Historical query | Temporal | System time differs from valid time |
| Business event publication | Outbox | Never infer intent solely from DML |
| SQL-local asynchronous work | Service Broker | Manage poison messages/dialog lifetime |
| Cross-service workflow | Saga | Explicit compensation and reconciliation |
| Supported atomic resource managers | Evaluate MSDTC | In-doubt transactions and operational coupling |

| Dimension | ETL | ELT |
|---|---|---|
| Transform location | Integration compute | Target engine |
| Raw sensitive data at target | Can minimize before load | Requires controlled raw zone |
| Replay | Re-extract or retained staging | Retained raw input |
| Cost | Integration compute + target | Target compute + raw storage |

| Failure | Correct response |
|---|---|
| Commit response lost | Resolve request identity before retry |
| Publish response lost | Republish same event ID |
| Consumer acknowledgement lost | Redeliver, deduplicate |
| Cursor below retention floor | Reinitialize and reconcile |
| Out-of-order aggregate version | Park gap or retry; never silently skip delta |
| Unsupported schema | Quarantine; upgrade and controlled replay |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Integration requirement] --> B{Business intent required?}
    B -->|Yes| O[Transactional outbox]
    B -->|No| C{Intermediate row changes needed?}
    C -->|Yes| D[CDC all changes]
    C -->|No| E{Latest state synchronization?}
    E -->|Yes| F[Change Tracking]
    E -->|No| G{Historical as-of query?}
    G -->|Yes| H[Temporal tables]
    G -->|No| I[Snapshot or scheduled ETL]
```

```mermaid
flowchart TD
    A[Received message] --> B{Contract supported?}
    B -->|No| Q[Durable quarantine]
    B -->|Yes| C{Known event ID?}
    C -->|Same payload| D[Acknowledge duplicate]
    C -->|Conflicting payload| Q
    C -->|New| E{Expected aggregate version?}
    E -->|Gap| P[Park and recover missing event]
    E -->|Yes| F[Apply effect and inbox in one transaction]
    F --> G[Acknowledge after commit]
```

Design checkpoint scope as `(source identity, source epoch, capture instance/table set, consumer)`. Restores, reseeding, capture-instance replacement and shard migrations may invalidate progress even when a numeric cursor appears valid. Use a lease or compare-and-swap checkpoint to prevent competing workers from skipping windows. Choose retention larger than worst expected outage + repair + replay duration + safety margin. Define explicit lag and backlog SLOs, and test expiry recovery before deployment.

## 05. Practical implementation examples — integrated laboratories

Run in a fresh disposable SQL Server 2022 database as a privileged lab user. Do not execute setup on production. Labs A–I build on the schema; use a fresh database for full reruns. Keep sessions in the lab database; close open transactions after errors. SQL Agent is an external prerequisite. No message broker or MSDTC installation is required for the local simulations.

### Lab A — Source schema and atomic event intent

```sql
USE master;
GO
CREATE DATABASE IntegrationDecisionLab;
GO
ALTER DATABASE IntegrationDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE IntegrationDecisionLab SET ALLOW_SNAPSHOT_ISOLATION ON;
GO
USE IntegrationDecisionLab;
GO
CREATE TABLE dbo.Payment (
    PaymentId uniqueidentifier NOT NULL PRIMARY KEY,
    TenantId int NOT NULL CHECK (TenantId > 0),
    Amount decimal(19,4) NOT NULL CHECK (Amount > 0),
    Currency char(3) NOT NULL CHECK (Currency = 'SGD'),
    Status varchar(12) NOT NULL CHECK (Status IN ('Posted','Reversed')),
    Version bigint NOT NULL CHECK (Version > 0)
);
CREATE TABLE dbo.Outbox (
    EventId uniqueidentifier NOT NULL PRIMARY KEY,
    PaymentId uniqueidentifier NOT NULL REFERENCES dbo.Payment(PaymentId),
    AggregateVersion bigint NOT NULL,
    EventType varchar(60) NOT NULL,
    SchemaVersion int NOT NULL,
    Payload nvarchar(max) NOT NULL CHECK (ISJSON(Payload) = 1),
    CreatedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
    AvailableAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
    LeaseToken uniqueidentifier NULL,
    LeaseUntil datetime2(7) NULL,
    Attempts int NOT NULL DEFAULT 0,
    PublishedAt datetime2(7) NULL,
    DeadAt datetime2(7) NULL,
    LastError nvarchar(1000) NULL,
    UNIQUE (PaymentId, AggregateVersion)
);
CREATE INDEX IX_Outbox_Ready ON dbo.Outbox(AvailableAt, CreatedAt, EventId)
INCLUDE (LeaseUntil, Attempts) WHERE PublishedAt IS NULL AND DeadAt IS NULL;
GO
CREATE OR ALTER PROCEDURE dbo.PostPayment
    @PaymentId uniqueidentifier,
    @TenantId int,
    @Amount decimal(19,4),
    @InjectFailure bit = 0
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT <> 0 THROW 51000, 'Requires transaction ownership', 1;
    IF @PaymentId IS NULL OR @TenantId IS NULL OR @TenantId <= 0
       OR @Amount IS NULL OR @Amount <= 0
       THROW 51001, 'Invalid payment', 1;
    BEGIN TRY
        BEGIN TRAN;
        -- Serialize requests with this business identity, including absent keys.
        IF EXISTS (SELECT 1 FROM dbo.Payment WITH (UPDLOCK,HOLDLOCK)
                   WHERE PaymentId = @PaymentId)
        BEGIN
            IF NOT EXISTS (SELECT 1 FROM dbo.Payment WHERE PaymentId=@PaymentId
                           AND TenantId=@TenantId AND Amount=@Amount)
                THROW 51002, 'Request payload mismatch', 1;
            COMMIT;
            RETURN;
        END;
        INSERT dbo.Payment VALUES (@PaymentId,@TenantId,@Amount,'SGD','Posted',1);
        IF @InjectFailure=1 THROW 51003, 'Injected before outbox', 1;
        DECLARE @payload nvarchar(max) = (
            SELECT @PaymentId AS paymentId,@TenantId AS tenantId,
                   @Amount AS amount,'SGD' AS currency,'Posted' AS status
            FOR JSON PATH, WITHOUT_ARRAY_WRAPPER
        );
        INSERT dbo.Outbox(EventId,PaymentId,AggregateVersion,EventType,SchemaVersion,Payload)
        VALUES(NEWID(),@PaymentId,1,'PaymentPosted',1,@payload);
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE() <> 0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
```

This lab uses `PaymentId` as the business request ID and retains its immutable input fields. Production IDs should be tenant-scoped or globally unique with authenticated tenant authorization; do not trust a tenant parameter. Restrict writes to controlled modules. A stable response receipt is preferable for more complex operations. The lab does not implement double-entry accounting or reversals.

### Lab B — CDC enablement, inclusive windows and checkpointing

Enable before inserting initial test payments. SQL Agent capture is asynchronous; wait until the lab insert is visible in the change function before expecting results. Do not use a fixed sleep as evidence of completeness.

```sql
EXEC sys.sp_cdc_enable_db;
EXEC sys.sp_cdc_enable_table @source_schema=N'dbo', @source_name=N'Payment',
    @role_name=NULL, @supports_net_changes=1;
GO
CREATE TABLE dbo.CdcCheckpoint (
    ConsumerName sysname PRIMARY KEY,
    LastHigh binary(10) NULL
);
INSERT dbo.CdcCheckpoint VALUES ('payment-lab',NULL);
CREATE TABLE dbo.CdcBatch (
    BatchId uniqueidentifier PRIMARY KEY,
    LowLsn binary(10) NOT NULL,
    HighLsn binary(10) NOT NULL,
    CapturedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME()
);
CREATE TABLE dbo.CdcBatchRow (
    RowId bigint IDENTITY PRIMARY KEY,
    BatchId uniqueidentifier NOT NULL REFERENCES dbo.CdcBatch(BatchId),
    StartLsn binary(10) NOT NULL, SeqVal binary(10) NOT NULL,
    Operation int NOT NULL, PaymentId uniqueidentifier NOT NULL,
    TenantId int NOT NULL, Amount decimal(19,4) NOT NULL,
    Currency char(3) NOT NULL, Status varchar(12) NOT NULL, Version bigint NOT NULL
);
GO
CREATE OR ALTER PROCEDURE dbo.CapturePaymentBatch
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT<>0 THROW 51010,'Requires transaction ownership',1;
    BEGIN TRY
        BEGIN TRAN;
        DECLARE @last binary(10), @lo binary(10), @hi binary(10),
                @min binary(10), @batch uniqueidentifier=NEWID();
        SELECT @last=LastHigh FROM dbo.CdcCheckpoint WITH (UPDLOCK,HOLDLOCK)
        WHERE ConsumerName='payment-lab';
        SET @min=sys.fn_cdc_get_min_lsn('dbo_Payment');
        SET @hi=sys.fn_cdc_get_max_lsn();
        IF @min IS NULL OR @min=0x00000000000000000000 OR @hi IS NULL
            THROW 51011,'Capture instance unavailable',1;
        SET @lo=CASE WHEN @last IS NULL THEN @min ELSE sys.fn_cdc_increment_lsn(@last) END;
        IF @last>@hi OR @lo<@min THROW 51012,'Invalid cursor; reconcile and reinitialize',1;
        IF @lo<=@hi
        BEGIN
            INSERT dbo.CdcBatch(BatchId,LowLsn,HighLsn) VALUES(@batch,@lo,@hi);
            INSERT dbo.CdcBatchRow(BatchId,StartLsn,SeqVal,Operation,
                                   PaymentId,TenantId,Amount,Currency,Status,Version)
            SELECT @batch,__$start_lsn,__$seqval,__$operation,
                   PaymentId,TenantId,Amount,Currency,Status,Version
            FROM cdc.fn_cdc_get_all_changes_dbo_Payment(@lo,@hi,'all update old');
            UPDATE dbo.CdcCheckpoint SET LastHigh=@hi WHERE ConsumerName='payment-lab';
        END;
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
```

This is **extraction to durable local staging**, not final target delivery. The checkpoint advances only with the durable batch. A separate target receipt tracks delivery and application; retain staged batches until all required consumers confirm. In production, use bounded ranges ending at complete commit groups; this lab reads the entire available interval. If CDC cleanup invalidates the function call, rollback and revalidate rather than skipping changes. `@role_name=NULL` is for this isolated lab; configure restricted capture roles in production.

### Lab C — Change Tracking initialization and incremental state

Use a separate tracked table so CT and CDC examples have independent purposes.

```sql
ALTER DATABASE IntegrationDecisionLab SET CHANGE_TRACKING = ON
(CHANGE_RETENTION = 3 DAYS, AUTO_CLEANUP = ON);
GO
CREATE TABLE dbo.CustomerPreference (
    CustomerId int PRIMARY KEY,
    TenantId int NOT NULL,
    Notify bit NOT NULL
);
ALTER TABLE dbo.CustomerPreference ENABLE CHANGE_TRACKING
WITH (TRACK_COLUMNS_UPDATED = ON);
INSERT dbo.CustomerPreference VALUES (1,1,1),(2,1,0);
GO
CREATE TABLE dbo.PreferenceReplica (
    CustomerId int PRIMARY KEY, TenantId int NOT NULL, Notify bit NOT NULL
);
CREATE TABLE dbo.CtCheckpoint (ConsumerName sysname PRIMARY KEY, LastVersion bigint NOT NULL);
GO
SET XACT_ABORT ON;
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;
BEGIN TRAN;
DECLARE @initial bigint=CHANGE_TRACKING_CURRENT_VERSION();
INSERT dbo.PreferenceReplica SELECT CustomerId,TenantId,Notify FROM dbo.CustomerPreference;
INSERT dbo.CtCheckpoint VALUES ('preference-lab',@initial);
COMMIT;
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
GO
UPDATE dbo.CustomerPreference SET Notify=0 WHERE CustomerId=1;
DELETE dbo.CustomerPreference WHERE CustomerId=2;
INSERT dbo.CustomerPreference VALUES(3,2,1);
GO
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    DECLARE @v bigint,@next bigint,@min bigint;
    SELECT @v=LastVersion FROM dbo.CtCheckpoint WHERE ConsumerName='preference-lab';
    SET @min=CHANGE_TRACKING_MIN_VALID_VERSION(OBJECT_ID('dbo.CustomerPreference'));
    SET @next=CHANGE_TRACKING_CURRENT_VERSION();
    IF @v IS NULL OR @min IS NULL OR @next IS NULL OR @v<@min OR @v>@next
        THROW 51020,'Reinitialize CT replica',1;
    SELECT c.CustomerId,c.SYS_CHANGE_OPERATION AS Op,
           s.TenantId,s.Notify INTO #Delta
    FROM CHANGETABLE(CHANGES dbo.CustomerPreference,@v) AS c
    LEFT JOIN dbo.CustomerPreference AS s ON s.CustomerId=c.CustomerId;
    DELETE r FROM dbo.PreferenceReplica r JOIN #Delta d ON r.CustomerId=d.CustomerId
    WHERE d.Op='D';
    UPDATE r SET TenantId=d.TenantId,Notify=d.Notify
    FROM dbo.PreferenceReplica r JOIN #Delta d ON r.CustomerId=d.CustomerId WHERE d.Op<>'D';
    INSERT dbo.PreferenceReplica
    SELECT d.CustomerId,d.TenantId,d.Notify FROM #Delta d
    WHERE d.Op<>'D' AND NOT EXISTS
        (SELECT 1 FROM dbo.PreferenceReplica r WHERE r.CustomerId=d.CustomerId);
    UPDATE dbo.CtCheckpoint SET LastVersion=@next WHERE ConsumerName='preference-lab';
    DROP TABLE #Delta;
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
    THROW;
END CATCH;
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
GO
SELECT * FROM dbo.PreferenceReplica ORDER BY CustomerId;
```

Expected: rows `(1,1,0)` and `(3,2,1)`. One synchronization worker only for this example; a production target must coordinate ownership and use transactional checkpoint updates. A remote target cannot share the local snapshot transaction by assumption: extract to durable staging, then apply with target receipt. CT initialization uses the snapshot baseline and version in one transaction; repeat for all tables in a consistency group. Column masks are optional hints, not complete history.

### Lab D — Temporal history

```sql
CREATE TABLE dbo.CustomerLimit (
    CustomerId int PRIMARY KEY,
    DailyLimit decimal(19,4) NOT NULL CHECK (DailyLimit>=0),
    ValidFrom datetime2(7) GENERATED ALWAYS AS ROW START NOT NULL,
    ValidTo datetime2(7) GENERATED ALWAYS AS ROW END NOT NULL,
    PERIOD FOR SYSTEM_TIME(ValidFrom,ValidTo)
) WITH (SYSTEM_VERSIONING=ON (HISTORY_TABLE=dbo.CustomerLimitHistory));
GO
INSERT dbo.CustomerLimit(CustomerId,DailyLimit) VALUES(1,500);
DECLARE @asof datetime2(7)=SYSUTCDATETIME();
WAITFOR DELAY '00:00:01'; -- lab only; separate autocommit transactions
UPDATE dbo.CustomerLimit SET DailyLimit=750 WHERE CustomerId=1;
SELECT * FROM dbo.CustomerLimit FOR SYSTEM_TIME AS OF @asof WHERE CustomerId=1;
SELECT * FROM dbo.CustomerLimit FOR SYSTEM_TIME ALL WHERE CustomerId=1 ORDER BY ValidFrom;
```

Expected historical limit 500 and current 750. In a production effective-dated limit model, store explicit business-effective intervals independently. Do not read temporal history as a queue; no consumer acknowledgement or replay guarantee is supplied.

### Lab E — Lease-based relay and lost publish acknowledgement

A relay runs on a dedicated connection using locking READ COMMITTED (the fresh lab database uses conventional locking RC). The claim uses `READCOMMITTEDLOCK` for compatibility with RCSI, `UPDLOCK` to coordinate claims and `READPAST` to skip conflicting row locks. Page locks can still block. Do not add conflicting granularity hints; benchmark the access path. The lab leases one event per request.

```sql
CREATE OR ALTER PROCEDURE dbo.LeaseEvent
    @LeaseToken uniqueidentifier
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT<>0 OR @LeaseToken IS NULL
        THROW 51030,'Invalid lease context',1;
    DECLARE @now datetime2(7)=SYSUTCDATETIME();
    ;WITH candidate AS (
        SELECT TOP (1) * FROM dbo.Outbox WITH (UPDLOCK,READPAST,READCOMMITTEDLOCK)
        WHERE PublishedAt IS NULL AND DeadAt IS NULL AND AvailableAt<=@now
          AND (LeaseUntil IS NULL OR LeaseUntil<=@now)
          AND Attempts<8
        ORDER BY AvailableAt,CreatedAt,EventId
    )
    UPDATE candidate SET LeaseToken=@LeaseToken,
        LeaseUntil=DATEADD(second,60,@now),Attempts=Attempts+1
    OUTPUT inserted.EventId,inserted.PaymentId,inserted.AggregateVersion,
           inserted.EventType,inserted.SchemaVersion,inserted.Payload,inserted.LeaseToken;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkPublished
    @EventId uniqueidentifier, @LeaseToken uniqueidentifier
AS
BEGIN
    SET NOCOUNT ON;
    UPDATE dbo.Outbox SET PublishedAt=SYSUTCDATETIME(),LeaseToken=NULL,LeaseUntil=NULL
    WHERE EventId=@EventId AND LeaseToken=@LeaseToken
      AND PublishedAt IS NULL AND DeadAt IS NULL;
    SELECT @@ROWCOUNT AS Marked;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReleaseEvent
    @EventId uniqueidentifier, @LeaseToken uniqueidentifier,
    @RetryDelaySeconds int, @Reason nvarchar(1000)
AS
BEGIN
    SET NOCOUNT ON;
    IF @RetryDelaySeconds IS NULL OR @RetryDelaySeconds NOT BETWEEN 1 AND 3600
        THROW 51031,'Invalid backoff',1;
    UPDATE dbo.Outbox SET LeaseToken=NULL,LeaseUntil=NULL,LastError=@Reason,
        AvailableAt=DATEADD(second,@RetryDelaySeconds,SYSUTCDATETIME()),
        DeadAt=CASE WHEN Attempts>=8 THEN SYSUTCDATETIME() ELSE NULL END
    WHERE EventId=@EventId AND LeaseToken=@LeaseToken
      AND PublishedAt IS NULL AND DeadAt IS NULL;
    SELECT @@ROWCOUNT AS Released;
END;
GO
```

Relay algorithm (application pseudocode):

```text
repeat until cancellation:
    token = new random UUID
    envelope = execute LeaseEvent(token), consume successful command completion
    if empty: sleep with jitter; continue
    try:
        publish envelope with stable EventId; await durable broker ack
    catch transient or ambiguous publish result:
        ReleaseEvent(event, token, bounded jittered delay, sanitized error)
        continue
    MarkPublished(event, token)
    if mark affected zero rows: another lease or terminal state won; investigate
```

Treat a lease as an ownership fence for database acknowledgement, not a guarantee against duplicate external publish. If the relay stalls, another worker may reclaim the event while the original publish is in flight. Keep leases longer than the expected send deadline or renew them conditionally. The broker may receive later aggregate versions first; the consumer must handle gaps or the relay must enforce per-aggregate sequencing. `OUTPUT` results from failed SQL statements must be discarded. Never publish until the claim statement has completed successfully.

Expired final-attempt leases need a sweeper, otherwise the claim predicate would strand them:

```sql
UPDATE dbo.Outbox SET DeadAt=SYSUTCDATETIME(),LeaseToken=NULL,LeaseUntil=NULL,
    LastError=N'Attempt budget exhausted after lease expiry; outcome may be unknown'
WHERE PublishedAt IS NULL AND DeadAt IS NULL AND Attempts>=8
AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME());
```

Quarantine means unresolved delivery, not proof that the event was never consumed. Reconcile before manually resending. Keep sensitive payloads out of operational error text. In production distinguish permanent schema/authorization failures from transient errors; quarantine permanent failures immediately under the current token. Restrict requeue rights to an audited operator workflow.

### Lab F — Transactional inbox and ordered local projection

The target is a separate logical boundary simulated in the same database. The consumer procedure depends only on its message envelope, not source tables. It accepts a typed, validated `PaymentPosted` v1 envelope. Production decoders must validate schema, identity, authorization and semantic fields before invoking the procedure; the hash below detects mismatched canonical envelope fields, not malicious tampering. This intentionally supports only creation events, not reversal deltas.

```sql
CREATE TABLE dbo.Inbox (
    ConsumerName sysname NOT NULL,
    EventId uniqueidentifier NOT NULL,
    PayloadHash binary(32) NOT NULL,
    AppliedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
    PRIMARY KEY (ConsumerName,EventId)
);
CREATE TABLE dbo.PaymentProjection (
    PaymentId uniqueidentifier PRIMARY KEY,
    TenantId int NOT NULL,
    Amount decimal(19,4) NOT NULL,
    Currency char(3) NOT NULL,
    LastVersion bigint NOT NULL
);
GO
CREATE OR ALTER PROCEDURE dbo.ApplyPaymentPosted
    @EventId uniqueidentifier,@PaymentId uniqueidentifier,@TenantId int,
    @Amount decimal(19,4),@Currency char(3),@Version bigint,
    @InjectFailure bit=0
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT<>0 THROW 51040,'Requires transaction ownership',1;
    IF @EventId IS NULL OR @PaymentId IS NULL OR @TenantId IS NULL OR @TenantId<=0
       OR @Amount IS NULL OR @Amount<=0 OR @Currency IS NULL OR @Currency<>'SGD'
       OR @Version IS NULL OR @Version<>1
        THROW 51041,'Unsupported or invalid event',1;
    DECLARE @hash binary(32)=HASHBYTES('SHA2_256',CONCAT(
        'PaymentPosted|1|',CONVERT(char(36),@PaymentId),'|',@TenantId,'|',
        CONVERT(varchar(40),@Amount),'|',@Currency,'|',@Version));
    BEGIN TRY
        BEGIN TRAN;
        DECLARE @old binary(32);
        SELECT @old=PayloadHash FROM dbo.Inbox WITH (UPDLOCK,HOLDLOCK)
        WHERE ConsumerName='payments-v1' AND EventId=@EventId;
        IF @old IS NOT NULL
        BEGIN
            IF @old<>@hash THROW 51042,'Event identity collision',1;
            COMMIT;
            RETURN;
        END;
        INSERT dbo.Inbox(ConsumerName,EventId,PayloadHash)
        VALUES('payments-v1',@EventId,@hash);
        IF @InjectFailure=1 THROW 51043,'Injected after inbox insertion',1;
        INSERT dbo.PaymentProjection VALUES(@PaymentId,@TenantId,@Amount,@Currency,@Version);
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
```

Expected same event ID + same canonical fields: no additional projection effect. Same ID + changed fields: reject. Different event ID + same payment creation: projection PK rejects and inbox insert rolls back. In a generalized consumer, lock the aggregate row or key range, compare incoming version with expected `LastVersion + 1`, apply the change and inbox atomically. Park gaps in a separate durable queue; do not mark gap events applied. For full-state events, a monotonic conditional update can deliberately accept version gaps only if the contract permits skipping intermediate effects. Keep inbox identities for at least the maximum broker replay horizon; otherwise old events may become new again.

### Lab G — End-to-end failure injection and reconciliation

Run following A–F. IDs are fixed to make assertions reproducible. Use a fresh lab for reruns. The relay and broker are simulated by selecting the outbox envelope directly; no external acknowledgement is claimed.

```sql
DECLARE @p uniqueidentifier='00000000-0000-0000-0000-000000000001';
BEGIN TRY
    EXEC dbo.PostPayment @p,1,125.50,1;
    THROW 51900,'Expected injected failure',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51003 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM dbo.Payment WHERE PaymentId=@p)
   OR EXISTS(SELECT 1 FROM dbo.Outbox WHERE PaymentId=@p)
    THROW 51901,'Atomic rollback failed',1;
EXEC dbo.PostPayment @p,1,125.50,0;
EXEC dbo.PostPayment @p,1,125.50,0; -- lost response replay
IF (SELECT COUNT(*) FROM dbo.Outbox WHERE PaymentId=@p)<>1
    THROW 51902,'Duplicate outbox event',1;
BEGIN TRY
    EXEC dbo.PostPayment @p,1,126.00,0;
    THROW 51903,'Expected mismatch',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51002 THROW;
END CATCH;
DECLARE @event uniqueidentifier=(SELECT EventId FROM dbo.Outbox WHERE PaymentId=@p);
DECLARE @token1 uniqueidentifier=NEWID(),@token2 uniqueidentifier=NEWID();
EXEC dbo.LeaseEvent @token1;
-- Simulate worker crash after external publish; lab-only forced lease expiry.
UPDATE dbo.Outbox SET LeaseUntil=DATEADD(second,-1,SYSUTCDATETIME())
WHERE EventId=@event AND LeaseToken=@token1;
EXEC dbo.LeaseEvent @token2;
EXEC dbo.MarkPublished @event,@token1; -- expected Marked = 0 (stale owner)
BEGIN TRY
    EXEC dbo.ApplyPaymentPosted @event,@p,1,125.50,'SGD',1,1;
    THROW 51904,'Expected consumer failure',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51043 THROW;
END CATCH;
IF EXISTS(SELECT 1 FROM dbo.Inbox WHERE EventId=@event)
    THROW 51905,'Inbox escaped rollback',1;
EXEC dbo.ApplyPaymentPosted @event,@p,1,125.50,'SGD',1,0;
EXEC dbo.ApplyPaymentPosted @event,@p,1,125.50,'SGD',1,0; -- lost consumer ack
EXEC dbo.MarkPublished @event,@token2; -- expected Marked = 1
IF (SELECT COUNT(*) FROM dbo.Inbox WHERE EventId=@event)<>1
   OR (SELECT COUNT(*) FROM dbo.PaymentProjection WHERE PaymentId=@p)<>1
    THROW 51906,'Consumer deduplication failed',1;
SELECT * FROM dbo.Outbox WHERE EventId=@event;
GO
```

Run CDC capture after Agent exposes the committed payment (inspect the min/max range and function). Execute `dbo.CapturePaymentBatch` twice. Inspect `dbo.CdcBatch` and `dbo.CdcBatchRow`: the failed source insert and deduplicated retry should not produce additional committed payment inserts. An empty/new window may still be stored when the log advances. Do not assert exactly one batch. CDC can capture unrelated lab modifications only if performed against its tracked source.

```sql
EXEC dbo.CapturePaymentBatch;
EXEC dbo.CapturePaymentBatch;
SELECT * FROM dbo.CdcBatch ORDER BY CapturedAt;
SELECT * FROM dbo.CdcBatchRow ORDER BY StartLsn,SeqVal,Operation,RowId;
GO
-- Quiescent laboratory reconciliation, not a moving production cutoff.
SELECT COALESCE(p.PaymentId,r.PaymentId) AS PaymentId,
       p.Amount AS SourceAmount,r.Amount AS TargetAmount
FROM dbo.Payment p FULL OUTER JOIN dbo.PaymentProjection r ON p.PaymentId=r.PaymentId
WHERE p.PaymentId IS NULL OR r.PaymentId IS NULL OR p.Amount<>r.Amount
   OR p.TenantId<>r.TenantId OR p.Currency<>r.Currency OR p.Version<>r.LastVersion;
```

Expected reconciliation: no discrepancy after all lab events are applied. Test mismatched duplicate payload by invoking the same event with a different amount and expecting 51042. For an expired CDC cursor test, use a separate disposable checkpoint or force an invalid `LastHigh` greater than max and expect 51012; never shorten production retention for testing. For real expiry, use a dedicated test instance and allow cleanup to exceed the saved cursor. Verify the previous checkpoint remains unchanged after a failed extraction.

### Lab H — Local Service Broker transactional messaging

Check `is_broker_enabled` in `sys.databases`. On a fresh lab database it should normally be enabled. If disabled, close other lab sessions and run `ALTER DATABASE IntegrationDecisionLab SET ENABLE_BROKER` from master after reviewing lock requirements. Do not use `NEW_BROKER` on a database containing live conversations. The following local dialog uses no cross-instance security configuration; do not copy `ENCRYPTION=OFF` to remote deployments without a security review.

```sql
CREATE MESSAGE TYPE [//lab/PaymentNotice] VALIDATION=WELL_FORMED_XML;
CREATE CONTRACT [//lab/PaymentContract]
    ([//lab/PaymentNotice] SENT BY INITIATOR);
CREATE QUEUE dbo.InitiatorQueue;
CREATE QUEUE dbo.TargetQueue;
CREATE SERVICE [//lab/Initiator] ON QUEUE dbo.InitiatorQueue;
CREATE SERVICE [//lab/Target] ON QUEUE dbo.TargetQueue ([//lab/PaymentContract]);
CREATE TABLE dbo.BrokerReceipt (
    ConversationHandle uniqueidentifier PRIMARY KEY,
    Body xml NOT NULL
);
GO
DECLARE @dialog uniqueidentifier, @body xml=N'<payment id="1" />';
BEGIN TRAN;
BEGIN DIALOG CONVERSATION @dialog FROM SERVICE [//lab/Initiator]
    TO SERVICE N'//lab/Target' ON CONTRACT [//lab/PaymentContract]
    WITH ENCRYPTION=OFF;
SEND ON CONVERSATION @dialog MESSAGE TYPE [//lab/PaymentNotice] (@body);
COMMIT;
GO
-- Deliberately roll back a RECEIVE once to demonstrate transactional delivery.
BEGIN TRAN;
WAITFOR (RECEIVE TOP(1) conversation_handle,message_type_name,message_body
         FROM dbo.TargetQueue), TIMEOUT 5000;
ROLLBACK;
GO
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    DECLARE @h uniqueidentifier,@type nvarchar(256),@body varbinary(max);
    WAITFOR (RECEIVE TOP(1) @h=conversation_handle,@type=message_type_name,@body=message_body
             FROM dbo.TargetQueue), TIMEOUT 5000;
    IF @h IS NOT NULL
    BEGIN
        IF @type=N'//lab/PaymentNotice'
        BEGIN
            INSERT dbo.BrokerReceipt VALUES(@h,CONVERT(xml,@body));
            END CONVERSATION @h;
        END
        ELSE IF @type IN (N'http://schemas.microsoft.com/SQL/ServiceBroker/EndDialog',
                          N'http://schemas.microsoft.com/SQL/ServiceBroker/Error')
            END CONVERSATION @h;
        ELSE
            END CONVERSATION @h WITH ERROR=50001 DESCRIPTION=N'Unsupported message';
    END;
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
GO
-- Initiator consumes completion/error and closes its endpoint.
BEGIN TRAN;
DECLARE @h uniqueidentifier,@type nvarchar(256);
WAITFOR (RECEIVE TOP(1) @h=conversation_handle,@type=message_type_name
         FROM dbo.InitiatorQueue), TIMEOUT 5000;
IF @h IS NOT NULL END CONVERSATION @h;
COMMIT;
GO
SELECT * FROM dbo.BrokerReceipt;
SELECT conversation_handle,state_desc FROM sys.conversation_endpoints;
SELECT transmission_status FROM sys.transmission_queue;
```

Expected: one receipt after rollback and subsequent committed receive. Timeouts can occur if delivery is delayed; repeat the receive blocks if needed, not the send block. One receipt per dialog is valid only because this lab sends one application message per dialog; production multi-message conversations require message-level identity. A production activated procedure needs robust error logging, authorization, bounded poison handling, explicit end/error handling, and transactional quarantine. Do not repeatedly roll back a known invalid message. The lab closes unsupported conversations rather than implementing a production dead-letter store. See [R11–R13].

### Lab I — ETL/ELT idempotent batch publication

Raw staging is immutable after manifest seal. A production manifest includes source epoch, cursor range, contract version, checksum, row count and financial control totals. The following small example uses one batch and immutable staging; the target commits receipt and rows together. Treat correction batches as new versions, not edits to an already applied manifest.

```sql
CREATE TABLE dbo.LoadManifest (
    BatchId uniqueidentifier PRIMARY KEY, ExpectedRows int NOT NULL,
    ExpectedTotal decimal(38,4) NOT NULL, Sealed bit NOT NULL
);
CREATE TABLE dbo.LoadRaw (
    BatchId uniqueidentifier REFERENCES dbo.LoadManifest(BatchId),
    ItemId int NOT NULL, Amount decimal(19,4) NOT NULL,
    PRIMARY KEY(BatchId,ItemId)
);
CREATE TABLE dbo.LoadReceipt (BatchId uniqueidentifier PRIMARY KEY,
    AppliedAt datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.LoadFact (
    BatchId uniqueidentifier NOT NULL,ItemId int NOT NULL,Amount decimal(19,4) NOT NULL,
    PRIMARY KEY(BatchId,ItemId)
);
GO
CREATE OR ALTER PROCEDURE dbo.ApplyLoad @BatchId uniqueidentifier
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT ON;
    IF @@TRANCOUNT<>0 THROW 51050,'Requires transaction ownership',1;
    BEGIN TRY
        BEGIN TRAN;
        IF NOT EXISTS(SELECT 1 FROM dbo.LoadReceipt WITH (UPDLOCK,HOLDLOCK)
                      WHERE BatchId=@BatchId)
        BEGIN
            DECLARE @n int,@total decimal(38,4);
            SELECT @n=ExpectedRows,@total=ExpectedTotal FROM dbo.LoadManifest
                WITH (UPDLOCK,HOLDLOCK) WHERE BatchId=@BatchId AND Sealed=1;
            IF @n IS NULL OR @n<>(SELECT COUNT(*) FROM dbo.LoadRaw WHERE BatchId=@BatchId)
               OR @total<> (SELECT COALESCE(SUM(Amount),0) FROM dbo.LoadRaw WHERE BatchId=@BatchId)
                THROW 51051,'Unsealed or inconsistent batch',1;
            INSERT dbo.LoadFact SELECT BatchId,ItemId,Amount FROM dbo.LoadRaw WHERE BatchId=@BatchId;
            INSERT dbo.LoadReceipt(BatchId) VALUES(@BatchId);
        END;
        COMMIT;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
DECLARE @b uniqueidentifier=NEWID();
BEGIN TRAN;
INSERT dbo.LoadManifest VALUES(@b,2,30.00,0);
INSERT dbo.LoadRaw VALUES(@b,1,10.00),(@b,2,20.00);
UPDATE dbo.LoadManifest SET Sealed=1 WHERE BatchId=@b;
COMMIT;
EXEC dbo.ApplyLoad @b;
EXEC dbo.ApplyLoad @b;
SELECT * FROM dbo.LoadFact WHERE BatchId=@b;
```

Expected: two facts, one receipt. Immutability is a prerequisite enforced by production permissions and controlled writer procedures; this lab does not add those permissions. Counts and totals are necessary but insufficient to detect offsetting errors: compare key sets and canonical digests as well. For a replacement snapshot, publish a validated generation via an atomic pointer change so readers do not see half-loaded tables. For mutable upserts, store source version/epoch and enforce monotonic application; do not overwrite newer state with late batches.

### Lab J — Saga state transition and compensation contract

This local state-machine demonstration models transfer orchestration, not real money movement. Each participating service must atomically update its own business state and outbox, deduplicate commands and return stable outcomes. The orchestrator commits state transitions and next commands atomically in its own database.

```sql
CREATE TABLE dbo.TransferSaga (
    SagaId uniqueidentifier PRIMARY KEY,
    State varchar(24) NOT NULL CHECK (State IN
      ('Requested','Reserved','Credited','Completed','Compensating','Compensated','ManualReview')),
    Revision bigint NOT NULL CHECK (Revision>=0)
);
CREATE TABLE dbo.SagaCommand (
    SagaId uniqueidentifier NOT NULL REFERENCES dbo.TransferSaga(SagaId),
    Revision bigint NOT NULL, CommandName varchar(40) NOT NULL,
    PRIMARY KEY(SagaId,Revision)
);
GO
DECLARE @s uniqueidentifier=NEWID();
BEGIN TRAN;
INSERT dbo.TransferSaga VALUES(@s,'Requested',0);
INSERT dbo.SagaCommand VALUES(@s,0,'ReserveFunds');
COMMIT;
-- A verified reserve-success response for revision 0 arrives.
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    UPDATE dbo.TransferSaga SET State='Reserved',Revision=1
    WHERE SagaId=@s AND State='Requested' AND Revision=0;
    IF @@ROWCOUNT=1 INSERT dbo.SagaCommand VALUES(@s,1,'CreditDestination');
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
SELECT * FROM dbo.TransferSaga WHERE SagaId=@s;
```

Replay the transition with the same saga ID and expected revision: zero updates, no new command. A permanent credit rejection (not merely a timeout) can trigger a new transition `Reserved -> Compensating` plus `ReleaseReservation`. An uncertain credit outcome must be resolved with the destination before release. Compensation must itself be idempotent, auditable and retryable. If reversal is impossible, escalate to manual review with funds in an explicitly modeled pending/suspense state. The remaining states and command delivery are design contracts, not implemented financial operations in this lab.

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Reserved: reserve confirmed
    Reserved --> Credited: credit confirmed
    Credited --> Completed: settlement confirmed
    Reserved --> Compensating: credit definitively rejected
    Compensating --> Compensated: release confirmed
    Reserved --> ManualReview: unresolved credit outcome
    Compensating --> ManualReview: compensation unresolved
    Completed --> [*]
    Compensated --> [*]
```

### Lab cleanup

Export test evidence first. Close connections and stop lab relay/Agent activity. If removing CDC separately, disable the table then database using `sys.sp_cdc_disable_table` and `sys.sp_cdc_disable_db`. For complete teardown only, run the following after confirming the disposable database name and exclusive access. No forced disconnect command is supplied.

```sql
USE master;
GO
DROP DATABASE IntegrationDecisionLab;
GO
```

## 06. Enterprise scenarios and architectural patterns

### Banking payment posting and downstream projections

Authoritative posting occurs inside one ledger-owner transaction. For a real ledger, validate double-entry balance per currency and prohibit arbitrary historical edits; publish reversal entries instead. Write outbox intent alongside journal postings, and include immutable journal ID, tenant, amount, currency, event version and correlation ID. The payment projection is derived, never a second authority. Consumer failure cannot roll back a committed ledger entry. Treat posting latency and downstream freshness as separate SLOs.

### Settlement, reconciliation and data warehouse

At a controlled cutoff, record source manifest and the capture horizon proven complete. CDC maximum LSN is only the captured horizon, not necessarily the current end of the source log. Reconcile at a common logical cutoff, with immutable batches or consistent snapshots. For each tenant/currency/business date, compare counts, distinct business keys, debit/credit totals, status distribution, duplicates, missing records, unexpected records and key-level mismatches. Track breaks with reason, owner, age, resolution and approval. Never net currencies together or compare a moving source against a lagging projection without accounting for pending changes.

### Multi-tenant integration

Carry tenant identity in every envelope, staging key and authorization decision. Route using a trusted tenant-to-shard registry and source epoch. LSNs and CT versions are local to each database; a shared global checkpoint can lose changes. Use per-shard cursors and a fan-in completeness manifest. Enforce data residency, purpose limitation and encryption for raw extracts, dead letters and backups. Prevent replay into the wrong tenant or environment. A tenant move requires a fenced cutover and independent reconciliation of old/new sources.

### Initial load, reinitialization and CDC schema evolution

A CDC consumer cannot initialize an existing table from retained changes alone. Establish a snapshot/cursor handoff: a conservative approach is to quiesce writes, wait for capture to catch up to a verified barrier, read the consistent full baseline and record its capture watermark, then resume writes. For online initialization, use a proven overlap strategy with version-aware idempotent application and validate changes during snapshot creation, including deletes. Do not assume a snapshot timestamp maps exactly to a commit LSN. When a cursor expires, build a new generation, validate counts and key-level differences, then atomically switch readers. For CT, use the snapshot algorithm in Lab C. For event logs, expired retention may require restoring an independent event archive, not reconstructing domain events from current rows.

For CDC schema changes, inventory the capture instance's column set and data type compatibility. Use `sys.sp_cdc_get_ddl_history` to inspect tracked DDL. When adding new captured columns, plan a second capture instance (SQL Server allows up to two per source table), verify overlap and cutover barrier, move each consumer with a separate checkpoint, and retire old capture only after validation. Avoid destructive DDL while old consumers or replay files require the old contract. Schema registry or explicit version dispatch should distinguish additive optional fields from breaking changes. Keep old decoders or upcasters for the entire replay horizon. Never mutate an immutable event body under an existing event ID.

### Replay and dead-letter operations

A dead-letter record should hold event ID, source, tenant, original contract version, encrypted payload/reference, attempts, first/last failure times, error category, correlation and operator history. Validate authorization before exposing payloads. Redrive same delivery identity after fixing a transient or consumer defect; do not create a new ID merely to bypass deduplication. If rebuilding a projection, use a new consumer generation and empty target, replay through a fixed cutoff, catch up, verify, then switch. If correcting a business fact, create a new authorized correction event. Park version gaps separately from poison messages, since a later retry may become valid once predecessors arrive. An exhausted event blocks dependent deltas until explicitly resolved.

```mermaid
flowchart LR
    A[Raw immutable batches] --> B[Validate contract and manifest]
    B -->|Valid| C[New projection generation]
    B -->|Invalid| D[Quarantine with evidence]
    D --> E[Repair and approve replay]
    E --> B
    C --> F[Reconcile at cutoff]
    F -->|Pass| G[Atomic reader cutover]
    F -->|Fail| H[Keep previous generation]
```

## 07. Performance, security and operations

### Monitoring queries

Run as authorized operational principal. DMV permissions vary by version; SQL Server 2022 uses `VIEW SERVER PERFORMANCE STATE` for many server performance DMVs, and some CDC DMVs have their own requirements. Verify the individual documentation before granting anything; do not grant sysadmin merely for monitoring.

```sql
-- Source capture health and errors (CDC enabled database)
SELECT TOP (20) * FROM sys.dm_cdc_log_scan_sessions ORDER BY session_id DESC;
SELECT TOP (20) * FROM sys.dm_cdc_errors ORDER BY entry_time DESC;
SELECT name,log_reuse_wait_desc FROM sys.databases WHERE name=DB_NAME();
EXEC sys.sp_cdc_help_jobs;
-- Cursor validity and capture time; a NULL mapped time needs investigation.
SELECT ConsumerName,LastHigh,
       sys.fn_cdc_get_min_lsn('dbo_Payment') AS MinLsn,
       sys.fn_cdc_get_max_lsn() AS MaxLsn,
       sys.fn_cdc_map_lsn_to_time(LastHigh) AS LastCapturedCommitTime
FROM dbo.CdcCheckpoint;
SELECT CHANGE_TRACKING_CURRENT_VERSION() AS CurrentVersion,
       CHANGE_TRACKING_MIN_VALID_VERSION(OBJECT_ID('dbo.CustomerPreference')) AS MinVersion;
-- Queue backlog and age, distinguish quarantined and publishable records.
SELECT COUNT_BIG(*) AS Pending,MIN(CreatedAt) AS OldestPending
FROM dbo.Outbox WHERE PublishedAt IS NULL AND DeadAt IS NULL;
SELECT COUNT_BIG(*) AS Quarantined FROM dbo.Outbox WHERE DeadAt IS NOT NULL;
SELECT COUNT_BIG(*) AS ExpiredLeases FROM dbo.Outbox
WHERE PublishedAt IS NULL AND DeadAt IS NULL AND LeaseUntil<SYSUTCDATETIME();
SELECT name,is_receive_enabled,is_enqueue_enabled FROM sys.service_queues;
SELECT transmission_status,COUNT_BIG(*) AS Messages
FROM sys.transmission_queue GROUP BY transmission_status;
```

Capture lag and consumer lag are different: measure source commit-to-capture, capture-to-stage, stage-to-target and target-to-query visibility. CDC LSNs are binary identifiers; subtracting LSNs is not a meaningful elapsed time. CT version distance is not elapsed time either. Use time mapping where supported, heartbeat events, and oldest pending age. Alert on Agent job failures, log reuse waits, capture errors, cursor retention headroom, version store growth, queue disabled state, expired leases, gap backlog and financial breaks.

### Capacity and performance

Batch by bounded rows/bytes and transaction boundaries, not arbitrary `TOP` cuts through a commit group. Keep extraction and target commits short; size transaction log and tempdb for snapshot/processing overhead. CDC capture and cleanup compete for I/O; overly aggressive cleanup can starve recovering consumers. Use targeted filtered outbox indexes, narrow stable keys and archival of processed messages without erasing dedupe evidence. Inspect actual plans for claim seek/scan, sort, lock escalation, and write amplification; benchmark both empty queue and backlog. SQL Server Agent CDC capture throughput settings should be tuned from measured log growth and latency, not copied defaults.

### Security and failure handling

Use dedicated service identities for capture, relay, apply and operators; grant narrow EXECUTE and SELECT permissions. Capture roles must limit access to captured sensitive columns; CT callers need appropriate permissions on tracked keys and change metadata. Restrict direct DML on outbox/inbox and source tables. Encrypt transport and storage, protect secrets externally, redact error logs, and audit replay/retention changes. TLS does not authorize a message; authenticate producer, validate tenant and contract, and constrain size. Keep untrusted JSON/XML parsing bounded and use parameterized commands. Dead-letter payloads are sensitive production data, not general log text.

Retries use capped exponential backoff with jitter, an overall deadline and a finite attempt budget; for example delay uniformly from zero to `min(cap, base * 2^attempt)`. Retry only classified transient failures; handle permanent contract violations by quarantine. A network timeout after commit or publish is ambiguous: query the durable receipt or repeat with the same identity. For multi-resource atomicity, review MSDTC configuration, security, firewall, failover and in-doubt recovery with infrastructure teams [R14]. Do not run a distributed transaction merely to make an unsupported broker participate.

## 08. Best practices and anti-patterns

| Anti-pattern | Safer alternative |
|---|---|
| Dual write SQL and broker independently | Transactional outbox or supported transactional messaging |
| Treat CDC as business event semantics | Explicit domain event contract |
| Use CT for full mutation history | CDC all changes or independent history |
| Treat temporal as subscription cursor | CDC/CT/outbox with progress tracking |
| Reuse last CDC high as next low | Increment last high using supported function |
| Ignore expired checkpoint | Reinitialize and reconcile |
| Use wall-clock timestamp as sole watermark | Commit-aware cursor or proven overlap protocol |
| Read CT without a consistent snapshot | Validate and extract within snapshot |
| Advance cursor before durable staging | Atomic receipt/checkpoint transaction |
| Cut batch inside transaction group | Preserve full commit groups |
| Assume global order across shards | Source-specific cursor and aggregate order |
| Acknowledge before consumer commit | Commit local effect then acknowledge |
| Mark inbox before effect in separate transaction | Atomic inbox + effect |
| Generate new event ID per retry | Preserve stable identity |
| Ignore same-ID payload mismatch | Validate and quarantine collision |
| Hold SQL transaction during network publish | Lease, publish outside transaction, fenced mark |
| Treat lease as exactly-once delivery | Consumer deduplication |
| Retry poison message indefinitely | Bounded retries, durable quarantine |
| Treat timeout as definitive rejection | Resolve durable outcome |
| Compensate by restoring stale balance | Explicit reversing business operation |
| Purge inbox earlier than replay horizon | Retain receipt or coordinated generation reset |
| Compare live source to lagging target | Reconcile at common cutoff |
| Enable CDC on sensitive table without role review | Minimize captured columns and authorize roles |
| Break event contract in place | Versioned readers and controlled migration |
| Rely on row counts alone | Keys, totals, digests and semantic checks |
| Use Service Broker NEW_BROKER as routine recovery | Preserve dialogs; plan broker recovery explicitly |

## 09. Testing and validation

### Correctness and failure matrix

| Test | Injection | Required result |
|---|---|---|
| T01 Atomic source | Throw after payment insert | No payment or outbox |
| T02 Request replay | Same payment request twice | One payment, one event |
| T03 Request collision | Same ID different amount | Reject; original unchanged |
| T04 CDC capture | Committed vs rolled-back change | Only committed source change |
| T05 CDC overlap | Consecutive inclusive windows | No omitted LSN group |
| T06 CDC expiry | Saved low below valid floor | No advancement; reinitialize |
| T07 CDC capture race | Cleanup during extract | Retry valid range or fail closed |
| T08 CT deletion | Delete tracked key | Replica key removed |
| T09 CT concurrency | Write during snapshot | Consistent versioned batch; later changes next cycle |
| T10 CT invalid version | Expired/too-high version | No apply, no checkpoint update |
| T11 Temporal | Update after captured time | Correct historical value |
| T12 Relay failure | Publish then kill before mark | Same event ID redelivered |
| T13 Stale lease | Reclaim before old worker marks | Old token cannot mark |
| T14 Inbox atomicity | Throw after receipt insert | Both receipt and effect absent |
| T15 Consumer ack loss | Replay after commit | Single local effect |
| T16 Duplicate collision | Same event ID different body | Reject and quarantine |
| T17 Ordering gap | Deliver version 3 before 2 | Park or reject delta, recover in order |
| T18 Broker rollback | Roll back RECEIVE | Message available again |
| T19 Broker poison | Repeated bad payload on isolated queue | Alert and controlled quarantine/recovery |
| T20 Batch integrity | Change manifest totals | Apply fails without receipt |
| T21 Saga uncertainty | Lose credit acknowledgement | Resolve status before compensation |
| T22 Schema evolution | Old and new event versions | Supported contracts applied; others quarantined |
| T23 Cross-tenant | Wrong tenant envelope | Denied; no side effects |
| T24 Disaster recovery | Restore source/target independently | Detect epoch mismatch, reconcile |
| T25 Financial break | Inject mismatched target amount | Reconciliation identifies exact key |

Labs A–J implement selected cases; the full matrix includes application, security, broker and infrastructure tests that require an integrated environment. Do not claim coverage merely because a case appears in the table.

### Two-session concurrency protocol

Session A begins a transaction and takes `UPDLOCK,HOLDLOCK` on a specific existing or absent `PaymentId` in the lab. Session B calls `PostPayment` for that same ID. Observe blocking using `sys.dm_exec_requests`; release A with COMMIT or ROLLBACK and confirm B completes. Repeat with two simultaneous calls for the same new ID, both using identical values: one creation, one replay. Repeat with conflicting payload: one succeeds, one rejects. Use bounded client timeout and rollback any manually opened transaction. For relay tests, run two independent sessions with unique tokens under READ COMMITTED; inspect which events are leased, then expire one lease and verify fencing. Do not expect READPAST to eliminate all locking waits.

### Benchmark design and evidence worksheet

Use a disposable workload generator with realistic tenant skew, payload sizes, update/delete ratio and batch frequency. Compare CT, CDC and outbox only for equivalent functional requirements. Vary backlog, worker count, batch size, source write rate, consumer latency and simulated outage. Measure a warm steady state and a controlled recovery period; repeat enough runs to characterize variance. Capture actual execution plans, `SET STATISTICS IO,TIME ON` for representative SQL statements, log growth, CPU, throughput, p50/p95/p99 latency, blocking, retries, duplicate delivery, retention headroom and recovery rate. Never flush production caches for benchmarking.

| Metric | Baseline | Candidate | Acceptance (illustrative; ratify locally) |
|---|---|---|---|
| Source transaction p95 | TBD | TBD | Within approved latency budget |
| Capture lag p99 | TBD | TBD | Within allocated integration lag |
| End-to-end freshness p99 | TBD | TBD | Within agreed consumer SLO |
| Recovery throughput | TBD | TBD | Greater than ongoing ingress |
| Missing/duplicate financial effects | TBD | TBD | Zero at reconciled cutoff |
| Oldest unresolved break | TBD | TBD | Within escalation policy |
| Cursor retention headroom | TBD | TBD | Greater than tested repair horizon |
| Log and tempdb growth | TBD | TBD | Within capacity and recovery limits |

A rough catch-up estimate for backlog B and sustained apply capacity C greater than ingress R is `B/(C-R)` seconds when rates are events/second. For example, 120,000 pending events at 500/s apply and 300/s ingress require roughly 600 seconds, excluding retries, warm-up and uneven event costs. If C <= R there is no steady catch-up. This is a planning model, not measured SQL Server performance.

## 10. Production readiness checklist

- [ ] Source of truth, business invariants and transaction ownership documented.
- [ ] Capture versus domain event semantics approved for every consumer.
- [ ] Source epoch, stream identity, event identity and ordering scope defined.
- [ ] Initial load and snapshot/cursor handoff tested under writes.
- [ ] CDC capture/cleanup jobs and Agent monitoring operational where used.
- [ ] CT snapshot isolation and per-table validity checks verified.
- [ ] Retention covers outage, recovery, replay and safety margins.
- [ ] Checkpoints advance only with durable stage or target commit.
- [ ] Commit groups preserved; batch capacity bounded.
- [ ] Stable business request and event IDs survive ambiguous outcomes.
- [ ] Outbox leases fenced; expired final attempts swept.
- [ ] Inbox deduplication atomic with local effects; retention coordinated.
- [ ] Gap handling, quarantine, retry budget and manual redrive tested.
- [ ] Schema versions, compatibility windows and capture cutover approved.
- [ ] Tenant boundaries verified on messages, staging, replay and targets.
- [ ] Sensitive data minimization, encryption, keys and audit approved.
- [ ] Service Broker queue health/dialog cleanup tested where applicable.
- [ ] MSDTC prerequisites and in-doubt recovery tested if selected.
- [ ] Saga compensations are explicit, idempotent and authorized.
- [ ] Financial reconciliation uses consistent cutoffs and key-level evidence.
- [ ] Lag/backlog, retention headroom, log space and error alerts configured.
- [ ] Benchmark and failure-injection evidence accepted by owners.
- [ ] Backup/restore, epoch change and projection rebuild rehearsed.
- [ ] Deployment, rollback/forward-fix and consumer compatibility runbooks ready.
- [ ] Named operational owners, escalation windows and incident drills established.

## 11. Architecture Decision Record — ADR-010

**Title:** Separate authoritative financial posting from reliable downstream integration.

**Status:** Proposed reference decision; requires project-specific approval.

**Context:** Banking payment writes must remain atomic and must not depend on broker availability. Downstream reporting needs current state and selected retained mutations; external workflows require explicit business intent and reconciliation. A source database can be restored independently of consumers.

**Decision:** Use an explicit transactional outbox for domain events, at-least-once relay with stable IDs and fenced leases, transactional inbox with per-aggregate ordering, and durable replay/quarantine. Select CT for latest-state synchronization and CDC for consumers that require row-level history. Use temporal only for as-of state. Prefer local transactions and sagas across service ownership boundaries; evaluate MSDTC only for supported resources with a documented operational case. Keep extraction and delivery checkpoints separate where durable staging intervenes. Require epoch-aware recovery and cutoff reconciliation.

**Alternatives considered:** synchronous dual writes (inconsistent failure outcomes); CDC-only domain events (business intent absent); global distributed transaction (coupling and resource support constraints); periodic full snapshots (transfer cost and poor latency); Service Broker (appropriate for SQL-centric transactional messaging but not a generic external bus replacement).

**Consequences:** Extra storage, cleanup, worker fleet, schema contracts and reconciliation operations. Duplicate transport delivery remains possible. Cross-service completion is not atomic and needs visible pending states. Local posting remains independent of external broker availability until backlog/capacity limits require admission control.

**Verification:** Approve the section 09 failure matrix, reconcile zero unexplained financial effects at common cutoff, demonstrate expiry recovery, and prove recovery throughput exceeds ingress. Set measurable latency and retention thresholds from production-like tests.

**Rollback/forward fix:** Pause relay/consumers without advancing progress; retain outbox and capture data. Revert compatible code only if older readers can process existing contracts. Otherwise deploy a forward fix, rebuild projection in a new generation, reconcile and cut over. Never erase committed financial events to roll back software.

**Review triggers:** new consumer semantics, schema-breaking migration, retention or SLO changes, tenant moves, broker changes, disaster recovery events, or sustained capacity pressure.

### Reusable ADR template

```markdown
# ADR-NNN: Integration decision
- Status / owner / review date:
- Source of truth and business invariants:
- Consumer requirements and consistency contract:
- Alternatives and trade-offs:
- Selected mechanism and version baseline:
- Identity, ordering and checkpoint scope:
- Initial load, retention, replay and recovery:
- Transaction boundaries and failure contracts:
- Security, tenant isolation and audit:
- Performance/SLO evidence:
- Reconciliation and acceptance tests:
- Deployment, rollback and operational ownership:
```

## 12. Official references and further reading

Microsoft Learn references below are implementation starting points. Select the SQL Server 2022 documentation view where available; cloud-service capabilities and newer versions may differ. R1–R13 and R16–R17 were informed by retrieved official documentation; remaining links are supplemental references for implementation review.

| ID | Microsoft reference |
|---|---|
| R1 | [About change data capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server) |
| R2 | [Work with change data](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/work-with-change-data-sql-server) |
| R3 | [CDC all changes function](https://learn.microsoft.com/en-us/sql/relational-databases/system-functions/cdc-fn-cdc-get-all-changes-capture-instance-transact-sql) |
| R4 | [CDC net changes function](https://learn.microsoft.com/en-us/sql/relational-databases/system-functions/cdc-fn-cdc-get-net-changes-capture-instance-transact-sql) |
| R5 | [Administer and monitor CDC](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/administer-and-monitor-change-data-capture-sql-server) |
| R6 | [Work with Change Tracking](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/work-with-change-tracking-sql-server) |
| R7 | [Enable and disable Change Tracking](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/enable-and-disable-change-tracking-sql-server) |
| R8 | [CHANGE_TRACKING_MIN_VALID_VERSION](https://learn.microsoft.com/en-us/sql/relational-databases/system-functions/change-tracking-min-valid-version-transact-sql) |
| R9 | [Temporal tables](https://learn.microsoft.com/en-us/sql/relational-databases/tables/temporal-tables) |
| R10 | [Temporal table limitations](https://learn.microsoft.com/en-us/sql/relational-databases/tables/temporal/considerations-limitations) |
| R11 | [SQL Server Service Broker](https://learn.microsoft.com/en-us/sql/database-engine/configure-windows/sql-server-service-broker) |
| R12 | [Transactional messaging](https://learn.microsoft.com/en-us/sql/database-engine/service-broker/transactional-messaging) |
| R13 | [Handling poison messages](https://learn.microsoft.com/en-us/sql/database-engine/service-broker/handling-poison-messages) |
| R14 | [BEGIN DISTRIBUTED TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/begin-distributed-transaction-transact-sql) |
| R15 | [Transactional Outbox pattern (Cosmos DB reference architecture; adapt the principle, not the implementation)](https://learn.microsoft.com/en-us/azure/architecture/databases/guide/transactional-outbox-cosmos) |
| R16 | [Saga design pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga) |
| R17 | [Compensating Transaction pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/compensating-transaction) |
| R18 | [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry) |
| R19 | [Queue-Based Load Leveling pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/queue-based-load-leveling) |
| R20 | [Track data changes](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/track-data-changes-sql-server) |
| R21 | [Table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table) |
| R22 | [SQL Server transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide) |

**Validation boundary:** the SQL and diagrams are reference examples, not executed test artifacts. Actual query plans, latency, failover results and compliance controls must be verified in the target environment. SQL Server 2022 is the chosen baseline to match Guides 02–09; broker and CDC availability, editions, client and infrastructure configuration must be checked before deployment.
