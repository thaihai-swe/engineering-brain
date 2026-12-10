---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Engineering Handbook — Guide 06
# Error Handling & Transaction Management Decision Guide

**Baseline:** SQL Server 2022 (compatibility level 160); most core patterns apply to SQL Server 2012 and later. **Audience:** database engineers, application developers, architects, SREs and reviewers. **Status:** reference design; examples require execution and adaptation before production use.

> Engineering rule: define transaction ownership, preserve business invariants, classify failure, and resolve uncertain outcomes before retrying.

## 01. Core principles and mental models

A database operation can fail before execution, during a statement, during rollback, during commit, or after commit but before the caller receives acknowledgement. These are different failure contracts. A successful statement is not evidence that its containing transaction committed. A failed network request is not evidence that the database rolled back.

- **Atomicity:** all changes in a logical unit commit together or none do.
- **Consistency:** constraints and correctly designed transaction logic preserve invariants; atomicity alone does not guarantee them.
- **Isolation:** concurrent transactions must not violate the operation's business assumptions (see Guide 04).
- **Durability:** use fully durable commits for financial operations; delayed durability weakens crash guarantees. HA failover guarantees also depend on replication configuration.
- **Ownership:** the component that begins the outer transaction owns its final commit or rollback. A participating procedure may roll back its own work to a savepoint only when the transaction permits it.
- **Idempotency:** a stable request identifier and durable outcome allow repeat submissions without duplicate business effects.
- **Failure transparency:** preserve original database diagnostics internally, translate to a stable public error contract, and never report success prematurely.

| Boundary | Owner | Success means |
|---|---|---|
| Single autocommit statement | Engine | Statement transaction committed |
| Standalone procedure | Procedure | Outermost transaction committed |
| Participating procedure | Caller | Local work completed; still provisional |
| Application transaction | Application | Driver commit acknowledged |
| Cross-service operation | Workflow coordinator | Defined business completion, possibly eventual |

A retry is a new execution, not continuation of a broken transaction. A compensation is a new business event, not a database rollback. An unknown outcome is a first-class state rather than a synonym for failure.

## 02. Architecture and internal mechanisms

### 2.1 Transaction lifecycle

```mermaid
stateDiagram-v2
    [*] --> NoTransaction
    NoTransaction --> Committable: BEGIN TRAN
    Committable --> Committable: nested BEGIN or savepoint
    Committable --> Doomed: transaction-invalidating error
    Committable --> NoTransaction: outer COMMIT or full ROLLBACK
    Doomed --> NoTransaction: full ROLLBACK
    Committable --> NoTransaction: engine rollback, e.g. deadlock victim
```

`@@TRANCOUNT` measures nesting depth, not health. `BEGIN TRANSACTION` increments it; `COMMIT` decrements it; only the outermost commit makes changes permanent. A full rollback resets it to zero; rollback to a savepoint does not change it. SQL Server does not provide independent nested local transactions. A named inner transaction is not an independent rollback boundary.

`XACT_STATE()` returns 0 (no active user transaction), 1 (active and committable), or -1 (active but uncommittable). A doomed transaction cannot commit, write, or roll back to a savepoint; full rollback is necessary. A committable state is permission to commit, not a business decision to do so.

### 2.2 TRY/CATCH scope

Use `BEGIN TRY ... END TRY BEGIN CATCH ... END CATCH` within a batch or procedure. Capture `ERROR_NUMBER()`, `ERROR_SEVERITY()`, `ERROR_STATE()`, `ERROR_PROCEDURE()`, `ERROR_LINE()` and `ERROR_MESSAGE()` inside CATCH. Bare `THROW;` preserves the original exception. An outer TRY can catch many errors occurring at a lower execution level, including deferred name resolution in a called procedure. Same-level compilation errors, client attentions, broken connections, KILL and some severe errors are not reliably caught. Therefore the client must manage connection cleanup and uncertain outcomes independently.

### 2.3 XACT_ABORT

`SET XACT_ABORT ON` is a useful baseline for write operations: many runtime errors invalidate or terminate the transaction rather than leaving partial work committable. Inside TRY/CATCH inspect the actual state; do not assume every error produces -1. Compilation errors are not governed by this setting. THROW honors it; RAISERROR does not. Triggers default to ON, normal T-SQL batches to OFF. Procedure SET changes generally restore on return; caller transaction damage does not disappear on return. Use explicit cleanup in CATCH even with ON.

### 2.4 Nested procedures and savepoints

```mermaid
sequenceDiagram
    participant C as Caller (owner)
    participant P as Participating procedure
    participant D as Database
    C->>D: BEGIN TRAN
    C->>P: Execute work
    P->>D: SAVE TRAN unique name
    P->>D: DML
    alt successful
        P-->>C: provisional success
        C->>D: COMMIT
    else committable error
        P->>D: ROLLBACK to savepoint
        P-->>C: error
    else doomed or already rolled back
        P-->>C: error, no savepoint rollback
        C->>D: full ROLLBACK if active
    end
```

Savepoints are not supported in distributed transactions, including those promoted from local transactions. Rolling back to a savepoint generally releases locks acquired after it, except escalated or converted locks. Savepoint names are limited to 32 characters and duplicate names target the most recent savepoint. Generate unique names for recursion. Avoid implicit transaction mode in these patterns (`SET IMPLICIT_TRANSACTIONS OFF` at connection setup); it changes BEGIN behavior. Keep remote calls and user interaction outside transactions.

## 03. Capability comparison matrices

| Mechanism | Role | Advantages | Limitations |
|---|---|---|---|
| TRY/CATCH | Structured exception handling | Diagnostics and cleanup | Not all failures are catchable |
| THROW | Raise/rethrow exception | Preserves metadata on bare rethrow; honors XACT_ABORT | Custom error number >= 50000; no printf substitution |
| RAISERROR | Legacy messages/progress | Formatting, severity control, NOWAIT | Does not honor XACT_ABORT; not preferred for new exceptions |
| RETURN | Integer status contract | Expected business results | Caller must inspect; not exception propagation |
| XACT_STATE | Transaction health | Distinguishes doomed state | Does not indicate nesting or ownership |
| @@TRANCOUNT | Nesting/ownership | Detect ambient transaction | Cannot detect doom |
| SAVE TRAN | Partial local rollback | Composable work | Not usable in doomed/distributed transactions |
| Unique request key | Deduplication | Durable effect identity | Requires payload comparison, retention and concurrency control |

THROW custom errors use severity 16 and state 0–255; a bare rethrow preserves original severity. The statement preceding THROW must end with a semicolon. RAISERROR severity 0–10 is informational and does not transfer control to CATCH; typical severity 11–19 inside TRY does. Higher severities have privilege and connection implications. Use `FORMATMESSAGE` when constructing a formatted THROW message; avoid exposing sensitive values.

| XACT_STATE | Own transaction? | Cleanup policy |
|---|---|---|
| 0 | Either | Nothing to roll back; propagate failure |
| 1 | Yes | Full rollback on failed unit |
| 1 | No | Roll back to successfully created savepoint, then propagate; caller decides |
| -1 | Yes | Full rollback |
| -1 | No | Propagate; owner must fully roll back |

A rethrow or a subsequent failure can change transaction state. The owner must inspect state after the participating call; partial rollback does not promise continued usability.

| Error / condition | Classification | Default response |
|---|---|---|
| 1205 deadlock victim | Transient contention; transaction rolled back | Retry entire unit with bounded jitter |
| 3960 snapshot update conflict | Optimistic concurrency conflict | Roll back, reread and retry whole unit if semantically valid |
| 1222 lock timeout | Contention; transaction may remain | Clean up, diagnose, conditional retry |
| 2601 / 2627 duplicate | Integrity or idempotency collision | Resolve exact key and payload; no blanket retry |
| 547 constraint violation | Integrity/business defect | Reject or correct inputs |
| 515 NULL violation | Validation/schema defect | Correct inputs/code |
| 8115 overflow | Data type/business range defect | Correct model/input |
| 208 / 207 invalid object/column | Deployment/code defect | Repair deployment |
| 18456 login failed | Authentication/configuration | Diagnose; no hot loop |
| Client command timeout (e.g. SqlClient -2) | Cancellation/unknown outcome | Clean up or discard connection; reconcile |
| Network loss during commit | Ambiguous commit | Resolve durable request outcome |
| Azure 40501 / 40613 | Service-specific transient | Follow provider-specific policy; verify outcome |

Error numbers are inputs to classification, not the entire classification. Include operation phase, provider, whether execution began, transaction ownership and idempotency. A unique violation on an unrelated index is not proof of a replay.

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
    A[Operation] --> B{Existing transaction?}
    B -->|No| C[Own transaction if multiple statements]
    B -->|Yes| D{Local and committable?}
    D -->|Yes| E[Participate with savepoint if needed]
    D -->|No| F[Reject or use explicit outer-owner contract]
    C --> G[Execute business unit]
    E --> G
    G --> H{Success?}
    H -->|Yes| I[Only owner commits]
    H -->|No| J[Inspect XACT_STATE and ownership]
    J --> K[Cleanup and propagate]
```

```mermaid
flowchart TD
    A[Failure observed] --> B{Commit outcome known?}
    B -->|Unknown| C[Resolve request key on authoritative database]
    C --> D{Matching committed outcome?}
    D -->|Yes| E[Return stored result]
    D -->|No or unresolved| F[Retry same key only under safe contract or mark pending]
    B -->|Known rollback| G{Transient and replay safe?}
    G -->|Yes| H[Bounded retry of full unit]
    G -->|No| I[Return classified failure]
    B -->|Known commit| E
```

Select transaction boundaries around invariants, not around individual repository methods. Prefer one owner per business unit, explicit contracts for reusable procedures, atomic conditional writes instead of read-then-write, and durable idempotency for externally initiated writes. Reject ambient transactions in standalone-only APIs without silently committing or rolling back caller work. For expected validation outcomes consider a typed result rather than an exception when continued outer work is a requirement.

## 05. Practical implementation examples and fault injection laboratories

### 5.1 Setup

Use an isolated disposable SQL Server 2022 instance/database; never run on production. Use SSMS or sqlcmd (GO is a client batch separator). Run setup once, and use two separate connections for concurrency labs. Start each lab with no active transaction and implicit transactions OFF. No destructive database drop is included. If the database already exists, use a new name or explicitly reset the disposable environment yourself.

```sql
CREATE DATABASE ErrorHandlingDecisionLab;
GO
ALTER DATABASE ErrorHandlingDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE ErrorHandlingDecisionLab SET DELAYED_DURABILITY = DISABLED;
GO
USE ErrorHandlingDecisionLab;
GO
CREATE TABLE dbo.Account
(
    AccountId int NOT NULL PRIMARY KEY,
    Balance decimal(19,4) NOT NULL CHECK (Balance >= 0)
);
INSERT dbo.Account VALUES (1,1000),(2,1000);
CREATE TABLE dbo.WorkItem
(
    Id int NOT NULL PRIMARY KEY,
    Value int NOT NULL CHECK (Value >= 0)
);
INSERT dbo.WorkItem VALUES (1,10),(2,20);
CREATE TABLE dbo.TransferRequest
(
    RequestId uniqueidentifier NOT NULL PRIMARY KEY,
    FromAccount int NOT NULL REFERENCES dbo.Account(AccountId),
    ToAccount int NOT NULL REFERENCES dbo.Account(AccountId),
    Amount decimal(19,4) NOT NULL CHECK (Amount > 0),
    CompletedUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
    CHECK (FromAccount <> ToAccount)
);
CREATE TABLE dbo.Outbox
(
    EventId uniqueidentifier NOT NULL PRIMARY KEY,
    RequestId uniqueidentifier NOT NULL UNIQUE REFERENCES dbo.TransferRequest(RequestId),
    EventType varchar(50) NOT NULL,
    CreatedUtc datetime2(7) NOT NULL DEFAULT SYSUTCDATETIME(),
    PublishedUtc datetime2(7) NULL
);
GO
```

### 5.2 Lab A — statement error and transaction state

Run each block independently. With XACT_ABORT OFF, this CHECK violation normally leaves the transaction committable. We still roll back the entire unit because its invariant failed.

```sql
SET IMPLICIT_TRANSACTIONS OFF;
SET XACT_ABORT OFF;
BEGIN TRY
    BEGIN TRAN;
    UPDATE dbo.WorkItem SET Value = 11 WHERE Id = 1;
    UPDATE dbo.WorkItem SET Value = -1 WHERE Id = 2;
    COMMIT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS State,
           @@TRANCOUNT AS Depth;
    IF XACT_STATE() <> 0 ROLLBACK;
END CATCH;
SELECT * FROM dbo.WorkItem ORDER BY Id;
```

Repeat with `SET XACT_ABORT ON`. Expected error 547, state 1 with OFF and -1 with ON for this particular case; both end with depth 0 and unchanged values. CATCH intentionally consumes the exception only for this experiment. Production handlers normally rethrow.

### 5.3 Lab B — THROW versus RAISERROR

```sql
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    RAISERROR(N'Legacy test',16,1);
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS State;
    IF XACT_STATE() <> 0 ROLLBACK;
END CATCH;
BEGIN TRY
    BEGIN TRAN;
    THROW 51001, N'Modern test', 1;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS State;
    IF XACT_STATE() <> 0 ROLLBACK;
END CATCH;
```

Expected RAISERROR 50000/state 1 versus THROW 51001/state -1. To test metadata preservation use nested TRY/CATCH and bare THROW; inspect number, line and procedure in the outer catch.

### 5.4 Lab C — nested BEGIN is not independent

```sql
BEGIN TRAN;
UPDATE dbo.WorkItem SET Value = 100 WHERE Id = 1;
BEGIN TRAN;
UPDATE dbo.WorkItem SET Value = 200 WHERE Id = 2;
COMMIT;
SELECT @@TRANCOUNT AS RemainingDepth; -- 1
ROLLBACK;
SELECT * FROM dbo.WorkItem ORDER BY Id; -- 10,20 on fresh setup
```

### 5.5 Lab D — composable procedure with savepoint

This procedure supports local explicit transactions only. Its OFF setting is deliberate for the recoverable statement-error exercise, not a blanket production recommendation. Callers must inspect state after errors; savepoints do not guarantee recovery for all errors. A failure creating the savepoint is not followed by a rollback to a nonexistent savepoint.

```sql
CREATE OR ALTER PROCEDURE dbo.SetWorkValue
    @Id int, @Value int, @InjectFailure bit = 0
AS
BEGIN
    SET NOCOUNT ON;
    SET XACT_ABORT OFF;
    DECLARE @EntryDepth int = @@TRANCOUNT,
            @Saved bit = 0,
            @SaveName varchar(32) = REPLACE(CONVERT(varchar(36),NEWID()),'-','');
    BEGIN TRY
        IF @EntryDepth = 0 BEGIN TRAN;
        ELSE
        BEGIN
            IF XACT_STATE() <> 1
                THROW 51002, N'Caller transaction is not committable',1;
            SAVE TRANSACTION @SaveName;
            SET @Saved = 1;
        END;
        UPDATE dbo.WorkItem SET Value = @Value WHERE Id = @Id;
        IF @@ROWCOUNT <> 1 THROW 51003,N'Work item not found',1;
        IF @InjectFailure = 1
            UPDATE dbo.WorkItem SET Value = -1 WHERE Id = @Id;
        IF @EntryDepth = 0 COMMIT;
    END TRY
    BEGIN CATCH
        IF @EntryDepth = 0 AND XACT_STATE() <> 0 ROLLBACK;
        ELSE IF @EntryDepth > 0 AND @Saved = 1 AND XACT_STATE() = 1
            ROLLBACK TRANSACTION @SaveName;
        THROW;
    END CATCH;
END;
GO
SET IMPLICIT_TRANSACTIONS OFF;
SET XACT_ABORT OFF;
BEGIN TRAN;
UPDATE dbo.WorkItem SET Value = 99 WHERE Id = 2;
BEGIN TRY
    EXEC dbo.SetWorkValue @Id=1,@Value=88,@InjectFailure=1;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS State, @@TRANCOUNT AS Depth;
END CATCH;
SELECT * FROM dbo.WorkItem ORDER BY Id; -- 10,99 expected
IF XACT_STATE() <> 0 ROLLBACK;
GO
```

Expected: 547, state 1 and depth 1; caller work remains visible in its transaction. Also test standalone success and standalone failure. For a production fail-fast variant use ON, expecting the owner to roll back if the transaction is doomed. If a savepoint rollback itself fails, the caller must treat the unit as failed and clean up; the cleanup error can obscure the original diagnostic, so capture original error metadata before cleanup when observability requires it.

### 5.6 Lab E — standalone, idempotent financial transfer

The example uses a unique request key with serializable key-range protection on the request lookup, consistent account lock order, conditional debit and a transactional outbox. All accounts use the same currency for this teaching model. No external work occurs within the transaction. The procedure rejects ambient transactions before setting XACT_ABORT ON; RAISERROR is used intentionally for the rejection so it does not itself honor XACT_ABORT. Application connections must use implicit transactions OFF. Do not expose the fault injection parameter or this lab procedure in production.

```sql
CREATE OR ALTER PROCEDURE dbo.TransferFunds
    @RequestId uniqueidentifier,
    @FromAccount int,
    @ToAccount int,
    @Amount decimal(19,4),
    @InjectFailure bit = 0
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT <> 0 OR (@@OPTIONS & 2) = 2
    BEGIN
        RAISERROR(N'Standalone transaction required',16,1);
        RETURN;
    END;
    SET XACT_ABORT ON;
    IF @RequestId IS NULL OR @FromAccount IS NULL OR @ToAccount IS NULL
       OR @Amount IS NULL OR @Amount <= 0 OR @FromAccount = @ToAccount
        THROW 51010,N'Invalid transfer request',1;
    DECLARE @OldFrom int,@OldTo int,@OldAmount decimal(19,4),
            @Completed datetime2(7),@Low int,@High int,@Found int;
    SET @Low = CASE WHEN @FromAccount < @ToAccount THEN @FromAccount ELSE @ToAccount END;
    SET @High = CASE WHEN @FromAccount > @ToAccount THEN @FromAccount ELSE @ToAccount END;
    BEGIN TRY
        BEGIN TRAN;
        SELECT @OldFrom=FromAccount,@OldTo=ToAccount,@OldAmount=Amount,
               @Completed=CompletedUtc
        FROM dbo.TransferRequest WITH (UPDLOCK,HOLDLOCK)
        WHERE RequestId=@RequestId;
        IF @Completed IS NOT NULL
        BEGIN
            IF @OldFrom<>@FromAccount OR @OldTo<>@ToAccount OR @OldAmount<>@Amount
                THROW 51011,N'Request key reused with different payload',1;
            COMMIT;
            SELECT @RequestId AS RequestId,@Completed AS CompletedUtc,CAST(1 AS bit) AS Replay;
            RETURN;
        END;
        SET @Found=NULL;
        SELECT @Found=AccountId FROM dbo.Account WITH (UPDLOCK,HOLDLOCK) WHERE AccountId=@Low;
        IF @Found IS NULL THROW 51012,N'Account not found',1;
        SET @Found=NULL;
        SELECT @Found=AccountId FROM dbo.Account WITH (UPDLOCK,HOLDLOCK) WHERE AccountId=@High;
        IF @Found IS NULL THROW 51012,N'Account not found',1;
        UPDATE dbo.Account SET Balance=Balance-@Amount
        WHERE AccountId=@FromAccount AND Balance>=@Amount;
        IF @@ROWCOUNT<>1 THROW 51013,N'Insufficient funds',1;
        IF @InjectFailure=1 THROW 51014,N'Injected failure after debit',1;
        UPDATE dbo.Account SET Balance=Balance+@Amount WHERE AccountId=@ToAccount;
        IF @@ROWCOUNT<>1 THROW 51012,N'Account not found',1;
        SET @Completed=SYSUTCDATETIME();
        INSERT dbo.TransferRequest(RequestId,FromAccount,ToAccount,Amount,CompletedUtc)
        VALUES (@RequestId,@FromAccount,@ToAccount,@Amount,@Completed);
        INSERT dbo.Outbox(EventId,RequestId,EventType)
        VALUES (@RequestId,@RequestId,'TransferCompleted');
        COMMIT;
        SELECT @RequestId AS RequestId,@Completed AS CompletedUtc,CAST(0 AS bit) AS Replay;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
```

All participating writers must follow the same resource ordering; additional indexes, triggers and FK checks can still cause deadlocks. HOLDLOCK can produce range contention for unrelated absent request IDs. Benchmark and consider alternative deduplication designs. Never infer successful completion from an output emitted before commit. The stored timestamp is recorded before commit and is not a commit timestamp. The result contains stable request information, not the current account balances. Validate amount precision before SQL parameter conversion. Production requires authorization, currency, ledger, reconciliation and durable audit rules beyond this example.

### 5.7 Lab F — fault after debit, replay and mismatched payload

Run on fresh setup with no other writers. Each block uses fixed keys for reproducibility; use new keys for repeated experiments or restore the lab baseline. Errors are caught in the harness only.

```sql
DECLARE @Id uniqueidentifier='00000000-0000-0000-0000-000000000001';
BEGIN TRY
    EXEC dbo.TransferFunds @Id,1,2,100,1;
    THROW 51999,N'Expected failure did not occur',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51014 THROW;
END CATCH;
IF (SELECT Balance FROM dbo.Account WHERE AccountId=1)<>1000
   OR (SELECT Balance FROM dbo.Account WHERE AccountId=2)<>1000
   OR EXISTS(SELECT 1 FROM dbo.TransferRequest WHERE RequestId=@Id)
   OR EXISTS(SELECT 1 FROM dbo.Outbox WHERE RequestId=@Id)
   OR @@TRANCOUNT<>0
    THROW 51999,N'Atomic rollback assertion failed',1;
EXEC dbo.TransferFunds @Id,1,2,100;
EXEC dbo.TransferFunds @Id,1,2,100; -- replay
IF (SELECT Balance FROM dbo.Account WHERE AccountId=1)<>900
   OR (SELECT Balance FROM dbo.Account WHERE AccountId=2)<>1100
   OR (SELECT COUNT(*) FROM dbo.Outbox WHERE RequestId=@Id)<>1
    THROW 51999,N'Idempotency assertion failed',1;
BEGIN TRY
    EXEC dbo.TransferFunds @Id,1,2,101;
    THROW 51999,N'Expected payload conflict',1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51011 THROW;
END CATCH;
```

### 5.8 Lab G — two-session deadlock

Use two SSMS windows in the lab database. In each run the first block; then submit A's second block (it waits), then B's second block. A's priority makes it the preferred victim. No other workload should run. Both successful and failing paths clean up. A victim's transaction is already rolled back by the engine. If you abandon the test, roll back in both connections.

```sql
-- Session A, first block
SET DEADLOCK_PRIORITY LOW;
SET XACT_ABORT ON;
BEGIN TRAN;
UPDATE dbo.WorkItem SET Value=Value+1 WHERE Id=1;
-- Session B, first block (separate window)
-- SET DEADLOCK_PRIORITY NORMAL;
-- SET XACT_ABORT ON;
-- BEGIN TRAN;
-- UPDATE dbo.WorkItem SET Value=Value+1 WHERE Id=2;
```

```sql
-- A second block; submit before B second block
BEGIN TRY
    UPDATE dbo.WorkItem SET Value=Value+1 WHERE Id=2;
    COMMIT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber,XACT_STATE() AS State;
    IF XACT_STATE()<>0 ROLLBACK;
END CATCH;
SET DEADLOCK_PRIORITY NORMAL;
```

```sql
-- B second block
BEGIN TRY
    UPDATE dbo.WorkItem SET Value=Value+1 WHERE Id=1;
    COMMIT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber,XACT_STATE() AS State;
    IF XACT_STATE()<>0 ROLLBACK;
END CATCH;
```

Expected A error 1205 and state 0; B commits both increments. Compare with both sessions acquiring Id 1 before Id 2 (blocking but no cycle for this schedule). Inspect the system_health Extended Events deadlock report, focusing on victim, owner/waiter lists, execution stack, index and resource types. Do not infer the cause solely from the victim statement.

### 5.9 Lab H — lock timeout and cleanup

```sql
-- A: hold lock until B completes
BEGIN TRAN;
UPDATE dbo.WorkItem SET Value=Value+1 WHERE Id=1;
```

```sql
-- B: separate connection
SET LOCK_TIMEOUT 1000;
SET XACT_ABORT OFF;
BEGIN TRY
    BEGIN TRAN;
    UPDATE dbo.WorkItem SET Value=Value+1 WHERE Id=1;
    COMMIT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber,XACT_STATE() AS State,@@TRANCOUNT AS Depth;
    IF XACT_STATE()<>0 ROLLBACK;
END CATCH;
SET LOCK_TIMEOUT -1;
```

A now executes `ROLLBACK;`. B expects 1222. Record actual state; do not equate timeout with deadlock rollback. In production restore the previous timeout rather than assuming default.

### 5.10 Lab I — simulated lost acknowledgement

Execute a fresh request, deliberately discard its successful result, reconnect, and execute the same request again. Verify one transfer and one outbox row. This simulates the application observation, not actual network failure. An integration environment should additionally inject a transport interruption around commit via a controlled proxy or driver test harness, then resolve using the same key. A missing row during an in-flight attempt is not conclusive; use the authoritative write database and the same atomic deduplication protocol, not a lagging read replica.

```sql
DECLARE @Id uniqueidentifier='00000000-0000-0000-0000-000000000002';
EXEC dbo.TransferFunds @Id,2,1,25;
-- Simulate result loss; reconnect and run the following statements.
GO
DECLARE @Id uniqueidentifier='00000000-0000-0000-0000-000000000002';
EXEC dbo.TransferFunds @Id,2,1,25;
SELECT * FROM dbo.TransferRequest WHERE RequestId=@Id;
SELECT COUNT(*) AS EventCount FROM dbo.Outbox WHERE RequestId=@Id;
```

### 5.11 Lab J — error at a lower execution scope

```sql
BEGIN TRY
    EXEC sys.sp_executesql N'SELECT * FROM dbo.TableThatDoesNotExistInLab';
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber,ERROR_MESSAGE() AS ErrorMessage;
END CATCH;
```

Expected 208 caught in outer scope. Do not use dynamic SQL merely to hide deployment defects; this demonstrates the execution-level distinction.

## 06. Enterprise scenarios and integration patterns

### 6.1 Banking contracts

| Scenario | Transaction invariant | Failure contract |
|---|---|---|
| Internal transfer | Debit, credit, request record and outbox commit together | Same key returns original result; mismatched payload rejected |
| Payment authorization | Available balance never below authorized limit | Expected decline is a domain result; retry only infrastructure failures |
| Payment capture | Capture references valid authorization and does not exceed limit | Unique capture identity; reconcile gateway outcome before resubmission |
| Ledger posting | Balanced immutable entries per currency | Reject incomplete postings; reverse committed mistakes with new entries |
| Batch settlement | Each item processed once; totals reconcile | Durable checkpoints and per-item keys, not one unbounded transaction |
| External payout | Local reservation and intent committed together | Provider idempotency key, status inquiry and reconciliation |

For regulated workloads, design explicit authorization, dual-control rules, currency precision, immutable journal entries, reconciliation, retention, and disaster recovery. A mutable balance alone is not a ledger. The lab persists successful requests only; a production contract may need durable terminal declines as well. If a decline must remain stable across retries, persist it as a domain outcome in its own valid transaction rather than rolling back its only record.

### 6.2 Transactional outbox

```mermaid
sequenceDiagram
    participant A as Application
    participant D as SQL Server
    participant W as Outbox worker
    participant M as Message broker
    participant C as Consumer
    A->>D: Business write + request + event in one transaction
    D-->>A: Commit result
    W->>D: Claim committed unpublished event
    W->>M: Publish stable event ID
    M-->>W: Acknowledge
    W->>D: Mark published
    M->>C: Deliver event, possibly more than once
    C->>C: Deduplicate and apply atomically
```

Use short claim transactions, expiring leases and claim tokens to fence stale workers. Publish outside the claim transaction. If a worker crashes after publication and before marking completion, it may publish again; consumers must deduplicate with a durable inbox key committed atomically with their local effects. Preserve per-aggregate sequence where ordering matters. Do not promise exactly-once transport. Monitor age of oldest unpublished event, attempt counts, poison messages and reconciliation gaps. Never discard financial events silently.

### 6.3 Bounded retry and ambiguous commits

Keep retry ownership at one layer; multiplying driver, repository and service retries can exhaust the latency budget. For error 1205 retry the complete logical operation on a clean connection/transaction. For 3960 recompute from fresh reads, not stale assumptions. For connection loss, use the original request ID; never generate a replacement ID just because the response was lost.

Illustrative application pseudocode (not executable T-SQL):

```text
request_id = stable identifier supplied or persisted before first attempt
payload = canonical immutable request
for attempt in 1..4:                       # illustrative total attempts
    if deadline exhausted: break
    try:
        with fresh connection (implicit transactions off):
            return execute standalone idempotent procedure(request_id, payload)
    catch error:
        discard or safely clean up connection/transaction
        classify using error + provider + execution phase
        if permanent and no earlier unresolved attempt: return classified failure
        if unknown outcome or an earlier attempt remains unresolved:
            result = inquire on authoritative database with bounded deadline
            if matching committed outcome: return result
            if conflicting payload: return conflict
            if inquiry unavailable: retain unknown status
            # absence is not proof of rollback; same-key replay is safe only
            # if the atomic deduplication contract remains intact
            if not safe to replay: return pending(request_id)
        else if not retryable: return classified failure
        if last attempt or deadline exhausted: break
        sleep random(0, min(2000 ms, 100 ms * 2^(attempt-1)))
return pending(request_id) if outcome unresolved else retry_budget_exhausted
```

In actual code the inquiry itself needs exception handling, cancellation and a bounded timeout. Track unresolved attempts explicitly; do not let a later failure overwrite an earlier unknown commit. Distinguish known rollback from potentially committed execution. Use a circuit breaker and overall deadline; respect service throttling guidance. Retry only documented, contextually appropriate provider errors. Built-in SqlClient command retry behavior is not a substitute for the transaction-level replay contract. EF Core execution strategies require the whole explicitly managed transaction to be executed as one retryable unit; use verification for commit ambiguity.

```mermaid
stateDiagram-v2
    [*] --> Submitted
    Submitted --> Committed: durable outcome observed
    Submitted --> KnownFailed: confirmed rollback or rejection
    Submitted --> Unknown: acknowledgement lost
    KnownFailed --> Submitted: eligible bounded retry
    Unknown --> Committed: matching request found
    Unknown --> Submitted: safe replay using same key
    Unknown --> Pending: deadline or verification unavailable
    Pending --> Committed: reconciliation confirms
    Pending --> KnownFailed: authoritative resolution confirms failure
```

An idempotency key must be scoped to the authenticated tenant and operation, retained for at least the replay horizon, protected by a unique constraint, bound to the complete canonical payload, and stored alongside the effect. Do not expire keys while a retry, delayed message or reconciliation can still arrive. Archive or tombstone where necessary. Enforce access controls on status lookup; a UUID is not an authorization credential.

## 07. Performance, observability, security and operational considerations

### 7.1 Diagnostic queries

Run with authorized diagnostic credentials. SQL Server 2022 many server-scope performance DMVs require VIEW SERVER PERFORMANCE STATE; older versions often require VIEW SERVER STATE. Confirm exact permissions and avoid granting broad monitoring rights to application accounts.

```sql
SELECT r.session_id,r.blocking_session_id,r.status,r.command,
       r.wait_type,r.wait_time,r.open_transaction_count,
       DB_NAME(r.database_id) AS DatabaseName
FROM sys.dm_exec_requests AS r
WHERE r.session_id<>@@SPID AND r.database_id=DB_ID();

SELECT s.session_id,s.status,s.open_transaction_count,
       s.last_request_end_time,t.transaction_begin_time,
       t.transaction_state
FROM sys.dm_exec_sessions AS s
JOIN sys.dm_tran_session_transactions AS st ON st.session_id=s.session_id
JOIN sys.dm_tran_active_transactions AS t ON t.transaction_id=st.transaction_id
WHERE s.is_user_process=1;
```

Inspect sleeping sessions with open transactions, long rollback duration, lock waits, log growth and version-store pressure. Never kill a session merely because it is a blocker; assess impact, owner and rollback cost. Cancellation may leave a session transaction active; the application must clean up or discard the connection according to driver semantics.

Retrieve recent deadlocks from the system_health ring buffer (limited retention; use event-file target for longer history):

```sql
;WITH TargetData AS
(
    SELECT TRY_CAST(t.target_data AS xml) AS Data
    FROM sys.dm_xe_sessions AS s
    JOIN sys.dm_xe_session_targets AS t ON t.event_session_address=s.address
    WHERE s.name=N'system_health' AND t.target_name=N'ring_buffer'
)
SELECT n.e.value('@timestamp','datetime2(7)') AS EventUtc,
       n.e.query('(data/value/deadlock)[1]') AS DeadlockGraph
FROM TargetData AS d
CROSS APPLY d.Data.nodes('/RingBufferTarget/event[@name="xml_deadlock_report"]') AS n(e)
ORDER BY EventUtc DESC;
```

Capture `error_reported`, `xml_deadlock_report` and relevant completion events in a scoped Extended Events session where operationally justified. Filter noisy events and secure event files: SQL text and parameters can contain sensitive information.

### 7.2 Error telemetry contract

Record UTC time, operation name, correlation/request ID, attempt number, elapsed time, execution phase, SQL error number/state/severity, procedure/line, transaction health, retry disposition, and final outcome. Redact credentials, account identifiers, raw payment data and sensitive SQL parameters; use restricted diagnostics with retention and access controls. Capture original exception before cleanup; cleanup failure is secondary evidence and must not silently replace the primary failure in application logs.

Do not insert an error log inside a doomed transaction. Even in a committable transaction the record could disappear on rollback. Log after owned rollback or through separate application telemetry; SQL Server nested transactions are not autonomous transactions. A separate audit connection can block on the original transaction, so avoid synchronous dependencies while locks are held.

| Metric | Operational interpretation |
|---|---|
| Error rate by class | Separate business rejection from infrastructure defects |
| Retry attempts per operation | Detect contention and retry amplification |
| Deadlocks / lock timeout rate | Investigate access order and transaction duration |
| Unknown outcome count and age | Trigger reconciliation and escalation |
| Open transaction age / log usage | Detect leaked transactions or long-running work |
| Outbox backlog age | Detect delivery delay and worker failure |
| Duplicate effect count | Must be zero; integrity incident |

### 7.3 Security and durability

Grant application roles EXECUTE on approved procedures rather than unrestricted table writes. Validate tenant ownership and request authorization inside the trust boundary. Use parameters instead of concatenated SQL. Review ownership chaining, module signing or execution context for cross-schema access. Do not expose raw ERROR_MESSAGE to public callers. Do not give fault injection controls to production roles. Ensure database delayed durability is disabled for monetary writes; verify HA and backup recovery guarantees separately. Retain evidence of reconciliation and recovery drills.

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred approach |
|---|---|---|
| Empty CATCH or PRINT-only catch | Silent partial failure | Roll back appropriately and rethrow |
| COMMIT in CATCH because state=1 | Commits failed business unit | Owner rolls back unless an explicit partial-success contract exists |
| IF @@TRANCOUNT > 0 COMMIT in inner procedure | Commits caller work | Capture entry depth and respect owner |
| Full ROLLBACK in every nested procedure | Destroys unrelated caller work | Savepoint where possible; propagate doom |
| ROLLBACK savepoint when state=-1 | Secondary error | Owner performs full rollback |
| Rely exclusively on XACT_ABORT | Misses uncaught or special errors | Explicit cleanup and client handling |
| RAISERROR as a modern rethrow | Alters metadata and abort behavior | Bare THROW |
| Retry only failed statement | Violates transaction invariants | Retry full unit from clean state |
| Retry every SqlException | Repeats permanent failures | Contextual allowlist and budget |
| New request ID on retry | Duplicate financial effects | Stable durable idempotency key |
| Check-then-insert without protection | Concurrent duplicates | Unique constraint plus serialized/atomic protocol |
| Treat duplicate key as unconditional success | Wrong request or constraint | Verify exact key and canonical payload |
| Timeout means rollback | Double payment risk | Unknown outcome resolution |
| External HTTP call inside SQL transaction | Long locks and split-brain effects | Outbox and reconciliation |
| Log inside doomed transaction | Lost or failed logging | External telemetry after cleanup |
| Unbounded retries or WAITFOR in active transaction | Resource exhaustion | Jitter outside transaction and deadline |
| Return success before outer COMMIT | False acknowledgement | Distinguish provisional and durable results |
| Use NOLOCK to avoid transfer conflicts | Dirty/inconsistent balances | Correct isolation and atomic updates |

## 09. Testing and validation strategies

### 9.1 Test matrix

| Test | Injection / workload | Required assertion |
|---|---|---|
| Normal transfer | Valid request | Debit + credit + request + event exactly once |
| Insufficient funds | Amount exceeds balance | No balance or event change; 51013 |
| Null input | NULL request or amount | 51010; no write |
| Missing account | Nonexistent account | 51012; no write |
| Arithmetic overflow | Target near decimal maximum | Entire transfer rolls back |
| Failure after debit | Lab injection flag | Both balances unchanged; no request/event |
| Sequential replay | Same key and payload | Stable completion record; one effect |
| Payload conflict | Same key, different amount | 51011; original outcome preserved |
| Concurrent replay | Two clients submit same key | One effect, both resolve same outcome or retry |
| Reverse transfers | Two clients, opposite directions | Totals conserved; bounded recovery |
| Savepoint recovery | Caller writes then local failure | Local work undone; caller work intact when committable |
| Doomed outer transaction | Constraint error with XACT_ABORT ON | No partial commit; owner rolls back |
| Deadlock | Opposite resource order | Victim rolled back; retry whole unit |
| Lock timeout | Conflicting held lock | No leaked transaction |
| Lost acknowledgement | Discard successful result / transport fault | Same key resolves one effect |
| Worker crash | Publish before marking outbox | Duplicate delivery has one consumer effect |
| Failover | Controlled HA test | Resolve each in-flight request against authoritative state |
| Authorization | Cross-tenant request | No unauthorized reads/writes |

### 9.2 Additional deterministic assertions

After Labs F and I on fresh data with no other account writers:

```sql
IF (SELECT SUM(Balance) FROM dbo.Account)<>2000
    THROW 51999,N'Balance conservation failed',1;
IF EXISTS(SELECT 1 FROM dbo.Account WHERE Balance<0)
    THROW 51999,N'Negative balance detected',1;
IF EXISTS(SELECT 1 FROM dbo.TransferRequest AS r
          LEFT JOIN dbo.Outbox AS o ON o.RequestId=r.RequestId
          WHERE o.RequestId IS NULL)
    THROW 51999,N'Missing outbox event',1;
IF @@TRANCOUNT<>0 OR XACT_STATE()<>0
    THROW 51999,N'Transaction leak detected',1;
```

These are lab-specific checks, not general ledger reconciliation. Production must reconcile per account, currency and journal; a conserved sum can hide an incorrect transfer. For concurrent testing use barriers in an application harness to coordinate starts, capture both responses, and query authoritative outcomes after all transactions finish. Repeat with skewed account access, duplicate keys, randomized operation order and multiple client counts. Use separate test identities and restore known fixtures. Verify connection pool reuse does not leak state; test cancellation before execution, during DML and after commit. Test exceptions in cleanup as well as original work.

### 9.3 Acceptance criteria and evidence

| Dimension | Illustrative gate (adapt to SLO) |
|---|---|
| Correctness | Zero duplicate effects, invariant violations or transaction leaks in test suite |
| Recovery | Every simulated uncertain outcome resolves or becomes a tracked pending item |
| Retries | At most 4 total attempts per request; total deadline enforced |
| Performance | p95/p99 latency, throughput and lock waits within approved workload budgets |
| Observability | Correlation ID links API request, SQL failure, retry and reconciliation |
| Deployment | Tested migration, compatibility, rollback/forward-fix and recovery runbook |

Measure baseline vs candidate under identical data distributions and concurrency. Retain execution plans, deadlock graphs, test seeds, SQL version/configuration, client driver version, logs and observed outcomes. The numbers above are illustrative policy, not measured performance. Add property-based tests for conservation and uniqueness, integration tests for driver behavior, and controlled fault injection in nonproduction. Do not induce network failure or failover on production without an approved resilience exercise.

## 10. Production readiness checklist

### Design and correctness
- [ ] Business unit, invariants, transaction owner and ambient transaction policy documented.
- [ ] All write procedures use deliberate XACT_ABORT and structured error handling.
- [ ] Savepoints created only for supported local transactions; doom propagates to owner.
- [ ] Success acknowledged only after outer commit; fully durable monetary commits.
- [ ] Stable error contract distinguishes validation, contention, permanent and unknown outcomes.
- [ ] Idempotency scope, payload binding, retention and replay behavior reviewed.
- [ ] Cross-service effects use durable intent/outbox and consumer deduplication.

### Testing and release
- [ ] Positive, negative, concurrency, overflow and rollback tests passed on target SQL version.
- [ ] Fault injection removed or inaccessible in production.
- [ ] Driver timeouts, cancellation, pool reset and commit ambiguity tested.
- [ ] Retry budget, jitter and circuit breaker owned at one layer.
- [ ] Schema constraints, indexes and lock order reviewed with execution evidence.
- [ ] Deployment and rollback/forward-fix rehearsed; old and new clients compatible.

### Security and operations
- [ ] Least privilege, tenant authorization and parameterization verified.
- [ ] Sensitive data redaction, error retention and access policy approved.
- [ ] Dashboards for failures, retries, blocking, deadlocks, pending requests and outbox age.
- [ ] Reconciliation runbook identifies owner, escalation and resolution evidence.
- [ ] Backup, restore and HA tests meet agreed RPO/RTO.
- [ ] On-call team can investigate and resolve without blindly resubmitting payments.

## 11. Architecture Decision Record (ADR)

### ADR-006 — Explicit transaction ownership and outcome-aware retry

**Status:** Proposed reference standard. **Scope:** SQL Server 2022 transactional services, especially financial writes.

**Context:** Nested database calls, deadlocks, client cancellation and acknowledgement loss can produce partial work, leaked transactions or duplicate effects if errors are handled inconsistently.

**Decision:** Prefer standalone transaction-owning procedures for public business commands; reject unexpected ambient transactions. For internal composable procedures, capture entry depth, use a unique savepoint if needed and supported, and propagate uncommittable state to the owner. Use XACT_ABORT ON by default for atomic writes, TRY/CATCH with state-aware cleanup, and THROW for error propagation. Explicitly document exceptions such as recoverable local savepoint patterns. Store successful request outcome and outbox event atomically with financial effects. Use client-side bounded retry of whole units with stable keys and reconcile unknown outcomes against authoritative state. Require durable commits for monetary writes.

**Alternatives considered:** indiscriminate nested BEGIN/COMMIT (not independent); blanket full rollback in every procedure (breaks caller ownership); command-level automatic retries (unsafe without effect identity); distributed transactions for every service call (coupling and operational cost); no retry (unnecessary transient failure exposure). Distributed transactions can be appropriate where supported and explicitly required, but savepoint patterns do not apply.

**Consequences:** More schema and application complexity, request retention costs, key-range contention and operational reconciliation; improved failure transparency, atomicity and duplicate protection. Idempotency is not a replacement for authorization or ledger correctness.

**Verification:** Section 09 test matrix, actual target-engine lab results, failure telemetry and reconciliation drill. **Review triggers:** new driver, SQL version, HA topology, distributed transaction use, retention changes, or rising retry/unknown-outcome rates.

### Reusable ADR template

```markdown
# ADR-NNN: [Transaction decision]
Status / owner / date:
Context and business invariant:
Transaction boundary and owner:
Ambient transaction / isolation policy:
Error classes and cleanup rules:
Retry owner, budget and idempotency contract:
Ambiguous outcome resolution:
Alternatives and trade-offs:
Security, durability and operational risks:
Validation evidence and acceptance gates:
Deployment / recovery plan:
Review triggers:
```

## 12. Official Microsoft references and further reading

Primary documentation consulted for transaction semantics and retry behavior:

1. [TRY...CATCH](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/try-catch-transact-sql?view=sql-server-ver16)
2. [THROW](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/throw-transact-sql?view=sql-server-ver16)
3. [RAISERROR](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/raiserror-transact-sql?view=sql-server-ver16)
4. [SET XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql?view=sql-server-ver16)
5. [XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql?view=sql-server-ver16)
6. [SAVE TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/save-transaction-transact-sql?view=sql-server-ver16)
7. [Transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver16)
8. [SQL Server deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?view=sql-server-ver16)
9. [Understand and resolve SQL Server blocking problems](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/understand-resolve-blocking)
10. [Control transaction durability](https://learn.microsoft.com/en-us/sql/relational-databases/logs/control-transaction-durability?view=sql-server-ver16)
11. [Configurable retry logic in SqlClient](https://learn.microsoft.com/en-us/sql/connect/ado-net/configurable-retry-logic?view=sql-server-ver17)
12. [Built-in retry logic providers in SqlClient](https://learn.microsoft.com/en-us/sql/connect/ado-net/internal-retry-logic-providers-sqlclient?view=sql-server-ver16)
13. [EF Core connection resiliency and commit failure](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)

Additional official references for implementation review (individual links not independently checked during this draft):

14. [@@TRANCOUNT](https://learn.microsoft.com/en-us/sql/t-sql/functions/trancount-transact-sql?view=sql-server-ver16)
15. [BEGIN TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/begin-transaction-transact-sql?view=sql-server-ver16)
16. [COMMIT TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/commit-transaction-transact-sql?view=sql-server-ver16)
17. [ROLLBACK TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/rollback-transaction-transact-sql?view=sql-server-ver16)
18. [SET LOCK_TIMEOUT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-lock-timeout-transact-sql?view=sql-server-ver16)
19. [Use the system_health session](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/use-the-system-health-session?view=sql-server-ver16)

**Validation limitations:** T-SQL examples are original teaching examples reviewed statically, not executed against a live SQL Server. Mermaid diagrams are conceptual and not render-tested. Lab outcomes are predictions for the described schedules and configuration, not observed results. The sample transfer/outbox implementation is not a complete financial ledger, payment platform or production worker. Review target engine, provider and configuration before adopting any pattern.
