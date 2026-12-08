---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Transactions, Isolation & Concurrency — Decision Guide

> SQL Server Engineering Handbook | Guide 04  
> Baseline: SQL Server 2022 (16.x), disk-based tables, fully durable transactions.  
> Audience: database engineers, application developers, architects and SREs.

**Purpose:** choose transaction boundaries and concurrency controls from business invariants, not from a preference for either locks or optimistic reads. This guide includes executable teaching scripts for a disposable instance; expected results are predictions, not measured SQL Server test results.

## 01 — Core principles and mental models

| ACID property | Engineering meaning | Example | Limitation |
|---|---|---|---|
| Atomicity | All changes in a local transaction commit together or are undone | Debit, credit and transfer record | Does not roll back an HTTP request |
| Consistency | Transactions preserve declared and correctly implemented invariants | Nonnegative available balance | Engine cannot infer business rules |
| Isolation | Concurrent operations obey the selected isolation semantics | Prevent conflicting reservations | Not every isolation level is serializable |
| Durability | Fully durable committed changes survive supported crash recovery | Committed journal entry | Delayed durability and asynchronous replicas change loss exposure |

A transaction is a unit of database work, not a user interaction or a distributed workflow. A successful statement is not necessarily a committed transaction. A client timeout does not prove rollback; a lost commit acknowledgement leaves the outcome uncertain.

- **Autocommit:** each statement is its own transaction unless a surrounding transaction exists.
- **Explicit:** `BEGIN TRANSACTION` followed by `COMMIT` or `ROLLBACK`.
- **Implicit:** selected statements begin a transaction automatically; the caller must finish it. Avoid accidental activation in application pools.
- **Nested:** `BEGIN TRANSACTION` increments `@@TRANCOUNT`; inner `COMMIT` does not independently persist changes. An unqualified rollback rolls back the entire local transaction. Savepoints permit partial rollback only when the transaction remains committable and are not supported in distributed transactions.

```mermaid
stateDiagram-v2
    [*] --> Active: BEGIN
    Active --> Committed: COMMIT succeeds
    Active --> RolledBack: ROLLBACK
    Active --> Uncommittable: qualifying error
    Uncommittable --> RolledBack: full rollback
    Committed --> [*]
    RolledBack --> [*]
```

Specify the invariant first: single-row bound, uniqueness, multi-row aggregate, predicate over absent rows, or cross-service obligation. Then choose the smallest correct atomic boundary and a concurrency mechanism that protects the entire invariant.

## 02 — Architecture and internal mechanisms

### 2.1 Logging and recovery

Write-ahead logging requires relevant log records to reach durable storage before corresponding dirty data pages are persisted. Fully durable commits require the commit log record to be hardened before acknowledgement. Checkpoints are not commits; crash recovery reconstructs committed effects and removes uncommitted effects. Accelerated Database Recovery (ADR, introduced in SQL Server 2019) changes recovery and rollback mechanisms using a persistent version store. It does not make long transactions costless.

### 2.2 Locks, latches and versions

Locks protect logical transactional resources; latches protect internal in-memory structures for short operations. `LCK_M_*` waits and `PAGELATCH_*` waits are different diagnostic categories. Resources can include keys, RIDs, pages, objects, and schema resources. Lock granularity depends on plan, engine and escalation decisions; a row hint is not a universal promise of exactly one lock.

| Mode | Purpose | Typical duration under baseline |
|---|---|---|
| S | Read protection | Statement/row processing under locking RC; transaction under RR/SERIALIZABLE |
| U | Prepare to update; prevents competing U on same resource | Until conversion/release according to operation |
| X | Exclusive modification | Usually until transaction end |
| IS / IX | Indicate locking at finer granularity | While required by child locks |
| Sch-S / Sch-M | Schema stability / modification | Operation dependent; Sch-M conflicts with Sch-S |
| Key-range | Protect a range including gaps | SERIALIZABLE transaction |

Simplified same-resource compatibility (not a complete lock-mode matrix):

| Held / requested | S | U | X |
|---|---|---|---|
| S | Yes | Yes | No |
| U | Yes | No | No |
| X | No | No | No |

Lock escalation may replace many finer locks with a table or, in appropriate partitioned configurations, partition-level lock. Thresholds and memory pressure matter; do not design around a guaranteed fixed row count. Indexes influence the range of resources accessed and therefore contention.

### 2.3 Row versioning

```mermaid
flowchart LR
    W[Writer] --> L[Locks and transaction log]
    L --> C[Current row]
    C --> V1[Prior committed version]
    V1 --> V2[Older version]
    R[Versioned reader] --> S[Statement or transaction visibility point]
    S --> V1
    V2 --> G[Cleanup when no longer needed]
```

RCSI uses statement-level committed visibility; SNAPSHOT uses transaction-level visibility established when the transaction first accesses data, not simply when `BEGIN TRAN` is issued. Both see their own changes. Readers generally avoid shared data locks, but schema locks, write conflicts, and other forms of blocking remain possible. Without ADR, row versions for these isolation features use tempdb; with ADR, the persistent version store resides in the user database. Monitor space and long-running version consumers.

SQL Server 2025 introduces optional optimized locking on SQL Server, requiring ADR; it changes some writer lock lifetimes and can use lock-after-qualification with RCSI. The labs intentionally use the SQL Server 2022 behavior. Verify platform, database options and supported features before extrapolating lock traces. [R1, R9, R10]

## 03 — Capability comparison matrices

### 3.1 Isolation semantics

| Isolation | Dirty read | Nonrepeatable read | Phantom | Read mechanism | Important remaining risk |
|---|---|---|---|---|---|
| READ UNCOMMITTED | Possible | Possible | Possible | No ordinary shared data locks | Inconsistent/missing/duplicate results |
| READ COMMITTED (locking) | Prevented | Possible | Possible | Shared locks | Stale read-then-write logic |
| READ COMMITTED (RCSI) | Prevented | Possible between statements | Possible between statements | Statement version | Cross-statement drift |
| REPEATABLE READ | Prevented | Prevented for read rows | Possible | Retained shared locks | Unprotected gaps; conversion deadlocks |
| SNAPSHOT | Prevented | Prevented | Prevented in snapshot reads | Transaction version | Write skew; update conflict 3960 |
| SERIALIZABLE | Prevented | Prevented | Prevented | Locks/range protection | Blocking, deadlock, retry |

Here phantom means a changed result set for a repeated predicate due to another committed transaction, excluding the reader's own modifications. RCSI is a database option changing READ COMMITTED behavior, not a separate `SET TRANSACTION ISOLATION LEVEL` value. SNAPSHOT requires `ALLOW_SNAPSHOT_ISOLATION ON`. [R1, R2]

### 3.2 Concurrency mechanism selection

| Mechanism | Best fit | Cost / failure mode |
|---|---|---|
| Atomic conditional UPDATE | Single-row balance or capacity bound | Writer contention; zero affected rows is a business outcome |
| UNIQUE / CHECK / FK | Declarative integrity | Constraint errors; CHECK cannot express arbitrary cross-row rules |
| rowversion comparison | Detached edit with stale-write detection | Caller must reconcile or reload |
| UPDLOCK + HOLDLOCK | Read-before-write including absent-key predicate | Range locks and blocking; index design matters |
| SNAPSHOT | Stable multi-query report | Version retention; conflicts on writes |
| SERIALIZABLE | Predicate or cross-row invariant | Blocking and retry; all relevant writers must participate correctly |
| sp_getapplock | Named business resource serialization | Cooperative only; return codes must be checked |
| Durable request ID | Retry-safe command | Unique storage and payload consistency required |

`rowversion` is a database-generated binary change token, not a timestamp or wall-clock time. Optimistic concurrency at the application layer is distinct from SNAPSHOT isolation.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[Identify business invariant] --> B{Single statement sufficient?}
    B -->|Yes| C[Conditional DML and constraints]
    B -->|No| D{Read-only stable multi-query view?}
    D -->|Yes| E[Evaluate SNAPSHOT]
    D -->|No| F{Predicate or cross-row invariant?}
    F -->|Yes| G[Serializable scope or shared guard resource]
    F -->|No| H{Detached edit?}
    H -->|Yes| I[rowversion compare-and-swap]
    H -->|No| J[Short explicit transaction]
    C --> K[Concurrent tests and evidence]
    E --> K
    G --> K
    I --> K
    J --> K
```

Default strategy: use READ COMMITTED and declarative integrity, then strengthen the specific operation as needed. Evaluate RCSI for a database-wide reader/writer contention problem only after testing semantics and capacity. Never use NOLOCK as a generic performance fix. Protect writes regardless of reader isolation.

```mermaid
flowchart TD
    A[Concurrency failure] --> B{Known rollback?}
    B -->|Deadlock or snapshot conflict| C[Retry entire unit with fresh transaction]
    B -->|Unknown commit outcome| D[Lookup durable request ID]
    B -->|Business rejection| E[Return domain outcome]
    C --> F[Bound attempts and jitter]
    D --> G[Return recorded outcome or retry same ID]
```

Retry policy: classify 1205 (deadlock victim), 3960 (snapshot update conflict), and 1222 (lock timeout) separately. A lock timeout does not itself guarantee full transaction rollback; explicitly clean up. Never automatically retry validation failures or a non-idempotent external side effect. Set retry deadlines below the caller's overall deadline.

## 05 — Practical implementation and two-session laboratories

### 5.1 Setup and execution protocol

Use a disposable SQL Server 2022 Developer instance and SSMS or sqlcmd (supports `GO`). Do not execute on production. Create a fresh database named `ConcurrencyDecisionLab`; stop if it already exists rather than overwriting it. Run setup once as a suitably privileged lab administrator. Open separate query windows A and B connected to the same instance; optionally C for diagnostics. Execute each labelled step separately in order, not entire labs simultaneously. If a step is supposed to block, leave its window running and execute the next step in the other window. Do not use pooled connections. Ensure client command timeout exceeds the manual coordination window.

```sql
USE master;
GO
IF DB_ID(N'ConcurrencyDecisionLab') IS NOT NULL
    THROW 51000, 'Lab database already exists; stop and choose a fresh instance.', 1;
GO
-- Execute only after the preceding batch succeeds.
CREATE DATABASE ConcurrencyDecisionLab;
GO
ALTER DATABASE ConcurrencyDecisionLab SET ALLOW_SNAPSHOT_ISOLATION ON;
ALTER DATABASE ConcurrencyDecisionLab SET READ_COMMITTED_SNAPSHOT OFF;
GO
USE ConcurrencyDecisionLab;
GO
CREATE TABLE dbo.Account (
    AccountId int NOT NULL PRIMARY KEY,
    Balance decimal(19,4) NOT NULL CHECK (Balance >= 0),
    VersionToken rowversion NOT NULL
);
INSERT dbo.Account(AccountId, Balance) VALUES (1,1000),(2,1000);
CREATE TABLE dbo.Reservation (
    ReservationId int NOT NULL PRIMARY KEY,
    DeskId int NOT NULL,
    SlotNo int NOT NULL,
    CONSTRAINT UQ_Reservation UNIQUE(DeskId, SlotNo)
);
INSERT dbo.Reservation VALUES (1,1,10);
CREATE TABLE dbo.Approver (
    ApproverId int PRIMARY KEY,
    OnDuty bit NOT NULL
);
INSERT dbo.Approver VALUES (1,1),(2,1);
GO
```

Run in A and B before each lab (after finishing any outstanding blocked request):

```sql
USE ConcurrencyDecisionLab;
IF @@TRANCOUNT > 0 ROLLBACK;
SET IMPLICIT_TRANSACTIONS OFF;
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
SET XACT_ABORT OFF;
SET LOCK_TIMEOUT -1;
SET DEADLOCK_PRIORITY NORMAL;
SELECT @@SPID AS SessionId;
```

Reset data in A only, while B is idle and no transaction is active:

```sql
UPDATE dbo.Account SET Balance = 1000;
DELETE dbo.Reservation WHERE ReservationId <> 1;
UPDATE dbo.Approver SET OnDuty = 1;
```

Use locking RC (`RCSI OFF`) through Lab 5. To change RCSI, first close A/B/C connections to the lab database and run the ALTER from master in a separate window. Reconnect afterward. No forced disconnection is required. All outcomes below are expected, not executed observations.

### 5.2 Lab 1 — Dirty read versus committed read

A1:
```sql
BEGIN TRAN;
UPDATE dbo.Account SET Balance = 100 WHERE AccountId = 1;
```
B1:
```sql
SET TRANSACTION ISOLATION LEVEL READ UNCOMMITTED;
SELECT Balance FROM dbo.Account WHERE AccountId = 1; -- expected 100
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
SET LOCK_TIMEOUT 2000;
SELECT Balance FROM dbo.Account WHERE AccountId = 1; -- expected 1222
```
A2:
```sql
ROLLBACK;
```
B2:
```sql
SET LOCK_TIMEOUT -1;
SELECT Balance FROM dbo.Account WHERE AccountId = 1; -- 1000
```
The dirty value never became a committed business fact. A lock timeout is not a reason to bypass isolation.

### 5.3 Lab 2 — Nonrepeatable read and repeatable read

A1:
```sql
BEGIN TRAN;
SELECT Balance FROM dbo.Account WHERE AccountId = 1; -- 1000
```
B1:
```sql
UPDATE dbo.Account SET Balance = 900 WHERE AccountId = 1;
```
A2:
```sql
SELECT Balance FROM dbo.Account WHERE AccountId = 1; -- 900
COMMIT;
```
Reset. Repeat with A1 preceded by `SET TRANSACTION ISOLATION LEVEL REPEATABLE READ;`. B1 now blocks. Execute A2 while B1 waits: expected 1000; commit releases B. Verify B finishes, then reset. This protects already-read rows, not necessarily gaps.

### 5.4 Lab 3 — Phantom and serializable range protection

A1:
```sql
SET TRANSACTION ISOLATION LEVEL REPEATABLE READ;
BEGIN TRAN;
SELECT COUNT(*) AS Reservations FROM dbo.Reservation
WHERE DeskId = 1 AND SlotNo BETWEEN 10 AND 20;
```
B1:
```sql
INSERT dbo.Reservation VALUES (2,1,15);
```
A2:
```sql
SELECT COUNT(*) AS Reservations FROM dbo.Reservation
WHERE DeskId = 1 AND SlotNo BETWEEN 10 AND 20;
COMMIT;
```
Expected on the small indexed lab: first count 1, second 2. Coarser locks can also block B under RR; if that occurs, finish A and inspect the plan and locks rather than assuming a phantom must appear. Reset and repeat with SERIALIZABLE instead of RR. B should wait until A commits; A sees 1 twice. The unique `(DeskId,SlotNo)` index supports range access. Serializable protection is required even if the optimizer chooses a broader lock footprint.

### 5.5 Lab 4 — Lost update and optimistic compare-and-swap

A1:
```sql
DECLARE @Observed decimal(19,4);
SELECT @Observed = Balance FROM dbo.Account WHERE AccountId=1;
SELECT @Observed AS Observed; -- 1000, retain this value externally
```
B1:
```sql
UPDATE dbo.Account SET Balance = Balance - 100 WHERE AccountId=1;
```
A2:
```sql
-- Simulates writing an absolute value derived from the stale read.
UPDATE dbo.Account SET Balance = 1000 - 50 WHERE AccountId=1;
SELECT Balance FROM dbo.Account WHERE AccountId=1; -- 950, not 850
```
Reset; execute both debit commands using `SET Balance = Balance - @Amount` and `WHERE Balance >= @Amount` instead. The resulting balance should be 850. A separate detached-edit test uses a session-local temp table to retain the token across batches:

A1:
```sql
DROP TABLE IF EXISTS #Observed;
SELECT AccountId, VersionToken INTO #Observed
FROM dbo.Account WHERE AccountId=1;
```
B1:
```sql
UPDATE dbo.Account SET Balance = Balance - 10 WHERE AccountId=1;
```
A2:
```sql
UPDATE a SET Balance=800
FROM dbo.Account AS a JOIN #Observed AS o ON o.AccountId=a.AccountId
WHERE a.VersionToken=o.VersionToken;
SELECT @@ROWCOUNT AS UpdatedRows; -- 0, stale edit rejected
DROP TABLE #Observed;
```

### 5.6 Lab 5 — Deadlock and bounded recovery

Reset first. A1:
```sql
SET DEADLOCK_PRIORITY LOW;
BEGIN TRAN;
UPDATE dbo.Account SET Balance=Balance+1 WHERE AccountId=1;
```
B1:
```sql
BEGIN TRAN;
UPDATE dbo.Account SET Balance=Balance+1 WHERE AccountId=2;
```
A2 (leave blocked):
```sql
UPDATE dbo.Account SET Balance=Balance+1 WHERE AccountId=2;
```
B2:
```sql
UPDATE dbo.Account SET Balance=Balance+1 WHERE AccountId=1;
COMMIT;
```
Expected A receives 1205 and its transaction is rolled back; B commits. Both balances become 1001. Check `@@TRANCOUNT` in both windows and reset. If the client cancels before deadlock detection, explicitly clean up each session.

```mermaid
flowchart LR
    A[Session A owns key 1] -->|waits for key 2| B[Session B owns key 2]
    B -->|waits for key 1| A
```

Consistent ascending account acquisition removes this particular cycle, not every possible deadlock. Secondary indexes, triggers, FK validation and unrelated resources can create other cycles.

### 5.7 Lab 6 — RCSI versus SNAPSHOT

Close all lab connections. In master:
```sql
ALTER DATABASE ConcurrencyDecisionLab SET READ_COMMITTED_SNAPSHOT ON;
```
Reconnect, run session initialization/reset. A1:
```sql
BEGIN TRAN;
SELECT Balance FROM dbo.Account WHERE AccountId=1; -- 1000
```
B1:
```sql
BEGIN TRAN;
UPDATE dbo.Account SET Balance=700 WHERE AccountId=1;
```
A2:
```sql
SELECT Balance FROM dbo.Account WHERE AccountId=1; -- 1000 without ordinary read blocking
```
B2:
```sql
COMMIT;
```
A3:
```sql
SELECT Balance FROM dbo.Account WHERE AccountId=1; -- 700
COMMIT;
```
Reset and repeat with A1 preceded by `SET TRANSACTION ISOLATION LEVEL SNAPSHOT;`. A3 should return 1000 because the transaction's first read established its visibility point. A new transaction sees 700. SNAPSHOT is not simply RCSI with a different name.

### 5.8 Lab 7 — SNAPSHOT update conflict

Reset. A1:
```sql
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;
BEGIN TRAN;
SELECT Balance FROM dbo.Account WHERE AccountId=1;
```
B1:
```sql
UPDATE dbo.Account SET Balance=Balance-10 WHERE AccountId=1;
```
A2:
```sql
BEGIN TRY
    UPDATE dbo.Account SET Balance=Balance-20 WHERE AccountId=1;
    COMMIT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS TransactionState;
    IF XACT_STATE() <> 0 ROLLBACK;
END CATCH;
```
Expected 3960, B's committed balance 990, A must start a fresh transaction to retry. This is not solved by retrying the UPDATE inside the failed transaction.

### 5.9 Lab 8 — Write skew under SNAPSHOT

Business rule: at least one approver must remain on duty. Each transaction reads both rows and updates a different row. Reset. Run this block in **both** A and B before either writes:
```sql
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;
BEGIN TRAN;
SELECT COUNT(*) AS OnDutyCount FROM dbo.Approver WHERE OnDuty=1; -- both 2
```
A2:
```sql
UPDATE dbo.Approver SET OnDuty=0 WHERE ApproverId=1;
COMMIT;
```
B2:
```sql
UPDATE dbo.Approver SET OnDuty=0 WHERE ApproverId=2;
COMMIT;
```
Expected both commits, zero on duty (different rows, no direct update conflict). The manual schedule simulates applications deciding based on their previous count. Reset. Corrected approach: run the following **whole transaction** in both sessions, substituting 1 in A and 2 in B. Its retained locks serialize the decision; a deadlock victim must retry the entire check. For larger systems consider a dedicated shared guard row.
```sql
SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;
SET XACT_ABORT ON;
DECLARE @ApproverId int=1; -- B uses 2
BEGIN TRY
    BEGIN TRAN;
    IF (SELECT COUNT(*) FROM dbo.Approver WITH (UPDLOCK) WHERE OnDuty=1)>1
        UPDATE dbo.Approver SET OnDuty=0 WHERE ApproverId=@ApproverId;
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
```
Expected at least one remains. All operations capable of violating the invariant must follow the same protection strategy.

### 5.10 Lab 9 — Atomicity and error propagation

```sql
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    UPDATE dbo.Account SET Balance=Balance+50 WHERE AccountId=1;
    UPDATE dbo.Account SET Balance=-1 WHERE AccountId=2; -- CHECK violation
    COMMIT;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber, XACT_STATE() AS StateBeforeRollback;
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
```
Expected constraint error 547 and both balances unchanged from their pre-test values. In a separate batch verify `@@TRANCOUNT=0`. `XACT_STATE()` returns 1 for committable, -1 for doomed, 0 for absent. `THROW` honors XACT_ABORT; RAISERROR does not. TRY/CATCH is not a guarantee against all compilation, connection termination or client-attention failures. The caller must handle connection disposal and unknown outcome.

## 06 — Enterprise banking and application scenarios

### 6.1 Atomic, idempotent internal transfer

This is a teaching model of a balance transfer, not a certified banking ledger. Use a durable request ID, compare request payload on duplicate, acquire accounts in stable order, enforce balance condition, and commit the transfer record with both balance changes. The procedure owns its transaction and requires READ COMMITTED (locking or RCSI), with no ambient transaction. Reject invalid requests before starting work. Real systems need currency, legal entity, immutable double-entry postings, authorization, limits, reconciliation and audit controls.

```sql
USE ConcurrencyDecisionLab;
GO
CREATE TABLE dbo.TransferRequest (
    RequestId uniqueidentifier PRIMARY KEY,
    FromAccount int NOT NULL REFERENCES dbo.Account(AccountId),
    ToAccount int NOT NULL REFERENCES dbo.Account(AccountId),
    Amount decimal(19,4) NOT NULL CHECK (Amount>0),
    CreatedAt datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
    CHECK (FromAccount<>ToAccount)
);
GO
CREATE OR ALTER PROCEDURE dbo.TransferFunds
    @RequestId uniqueidentifier,
    @FromAccount int,
    @ToAccount int,
    @Amount decimal(19,4)
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT<>0
        THROW 51001, 'Ambient transaction not supported.', 1;
    SET XACT_ABORT ON;
    SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
    IF @RequestId IS NULL OR @Amount IS NULL OR @Amount<=0
       OR @FromAccount IS NULL OR @ToAccount IS NULL OR @FromAccount=@ToAccount
        THROW 51002, 'Invalid transfer.', 1;
    DECLARE @Low int=CASE WHEN @FromAccount<@ToAccount THEN @FromAccount ELSE @ToAccount END;
    DECLARE @High int=CASE WHEN @FromAccount>@ToAccount THEN @FromAccount ELSE @ToAccount END;
    DECLARE @Found int, @OldFrom int, @OldTo int, @OldAmount decimal(19,4);
    BEGIN TRY
        BEGIN TRAN;
        SELECT @OldFrom=FromAccount,@OldTo=ToAccount,@OldAmount=Amount
        FROM dbo.TransferRequest WITH (UPDLOCK,HOLDLOCK)
        WHERE RequestId=@RequestId;
        IF @OldFrom IS NOT NULL
        BEGIN
            IF @OldFrom<>@FromAccount OR @OldTo<>@ToAccount OR @OldAmount<>@Amount
                THROW 51003, 'Request ID payload mismatch.', 1;
            COMMIT;
            SELECT @RequestId AS RequestId, 'AlreadyCommitted' AS Outcome;
            RETURN;
        END;
        SELECT @Found=AccountId FROM dbo.Account WITH (UPDLOCK,HOLDLOCK) WHERE AccountId=@Low;
        IF @Found IS NULL THROW 51004, 'Unknown account.', 1;
        SET @Found=NULL;
        SELECT @Found=AccountId FROM dbo.Account WITH (UPDLOCK,HOLDLOCK) WHERE AccountId=@High;
        IF @Found IS NULL THROW 51004, 'Unknown account.', 1;
        UPDATE dbo.Account SET Balance=Balance-@Amount
        WHERE AccountId=@FromAccount AND Balance>=@Amount;
        IF @@ROWCOUNT<>1 THROW 51005, 'Insufficient funds.', 1;
        UPDATE dbo.Account SET Balance=Balance+@Amount WHERE AccountId=@ToAccount;
        INSERT dbo.TransferRequest(RequestId,FromAccount,ToAccount,Amount)
        VALUES(@RequestId,@FromAccount,@ToAccount,@Amount);
        COMMIT;
        SELECT @RequestId AS RequestId, 'Committed' AS Outcome;
    END TRY
    BEGIN CATCH
        IF XACT_STATE()<>0 ROLLBACK;
        THROW;
    END CATCH;
END;
GO
```

The request-range lock may serialize unrelated keys in a sparse index; benchmark it. No database procedure can guarantee exactly-once delivery across independent systems. Failed requests are not persisted in this model, so a retry after a business rejection may succeed later; production contracts must explicitly decide whether rejected outcomes are terminal. A commit acknowledgement can be lost; repeat the exact request ID and payload, never mint a new ID on an uncertain outcome.

```sql
DECLARE @Id uniqueidentifier=NEWID();
SELECT @Id AS RequestId;
EXEC dbo.TransferFunds @Id,1,2,25;
EXEC dbo.TransferFunds @Id,1,2,25; -- AlreadyCommitted
SELECT * FROM dbo.TransferRequest WHERE RequestId=@Id;
SELECT SUM(Balance) AS TotalBalance FROM dbo.Account;
-- Negative test, expected 51003:
BEGIN TRY
    EXEC dbo.TransferFunds @Id,1,2,26;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ExpectedError;
END CATCH;
```

### 6.2 Other enterprise decisions

| Scenario | Recommended design | Why / caveat |
|---|---|---|
| Payment authorization | Conditional balance/capacity update, immutable journal, request ID | Prevent overdraft and duplicate posting |
| Daily reconciliation | SNAPSHOT for short consistent reports or a defined reporting cutoff | Long reports retain versions; external feeds require a separate cutoff contract |
| Credit limit across facilities | Shared customer guard or SERIALIZABLE predicate | Independent row updates can violate aggregate limit |
| Seat reservation | UNIQUE resource/slot key; short transaction | Database arbitrates concurrent claims |
| Customer profile edit | rowversion token and explicit merge UX | Avoid silently overwriting another user's changes |
| Multi-service settlement | Local transaction + outbox, idempotent consumer, compensation | No remote calls while holding account locks |
| Work queue | Atomic claim with lease and fencing token; reclaim expired work | READPAST has isolation/hint restrictions and can skip work; not FIFO guarantee |

Outbox design: insert a unique EventId and payload in the same transaction as the business mutation. A relay claims and publishes after commit, marks completion separately, and may publish twice after a crash. Consumers deduplicate EventId durably with their own state change. External payment APIs need their own idempotency and reconciliation. Never claim global atomicity from a local SQL transaction.

```mermaid
sequenceDiagram
    participant API
    participant DB
    participant Relay
    participant Consumer
    API->>DB: Begin, business change, outbox insert
    DB-->>API: Commit acknowledged
    Relay->>DB: Claim committed event
    Relay->>Consumer: Publish EventId
    Consumer->>Consumer: Deduplicate and apply atomically
    Relay->>DB: Mark sent after acknowledgement
```

## 07 — Performance, observability and security

### 7.1 Blocking investigation

Run from diagnostic session C with approved permissions (`VIEW SERVER PERFORMANCE STATE` is required for many server-level DMVs on SQL Server 2022; consult each DMV's permission documentation). Queries can expose sensitive SQL text, identifiers and parameters; restrict access and sanitize exports.

```sql
SELECT r.session_id,r.blocking_session_id,r.status,r.wait_type,
       r.wait_time,r.wait_resource,r.open_transaction_count,
       DB_NAME(r.database_id) AS DatabaseName,t.text AS BatchText
FROM sys.dm_exec_requests AS r
OUTER APPLY sys.dm_exec_sql_text(r.sql_handle) AS t
WHERE r.session_id<>@@SPID AND (r.blocking_session_id<>0 OR r.wait_type LIKE 'LCK%');

SELECT request_session_id,resource_type,resource_description,
       request_mode,request_status,resource_associated_entity_id
FROM sys.dm_tran_locks
WHERE resource_database_id=DB_ID(N'ConcurrencyDecisionLab');

SELECT st.session_id,at.transaction_id,at.transaction_begin_time,
       at.transaction_state,s.status,s.open_transaction_count
FROM sys.dm_tran_session_transactions AS st
JOIN sys.dm_tran_active_transactions AS at ON at.transaction_id=st.transaction_id
JOIN sys.dm_exec_sessions AS s ON s.session_id=st.session_id
WHERE s.is_user_process=1;
```

A sleeping session may be the head blocker while absent from `dm_exec_requests`. Correlate session, open transaction, current and last submitted batch, application traces and wait chain. Negative blocking IDs may identify special owners, not ordinary SPIDs. Do not automatically kill head blockers; rollback can take time and cause business impact.

### 7.2 Deadlock graph analysis

Read the default system_health Extended Events ring buffer (bounded and may omit older events; prefer event files for retention). [R3, R8]

```sql
;WITH Target AS (
    SELECT CAST(t.target_data AS xml) AS DataXml
    FROM sys.dm_xe_session_targets AS t
    JOIN sys.dm_xe_sessions AS s ON s.address=t.event_session_address
    WHERE s.name=N'system_health' AND t.target_name=N'ring_buffer'
)
SELECT n.e.value('@timestamp','datetime2(3)') AS EventTimeUtc,
       n.e.query('(data/value/deadlock)[1]') AS DeadlockGraph
FROM Target
CROSS APPLY DataXml.nodes('/RingBufferTarget/event[@name="xml_deadlock_report"]') AS n(e)
ORDER BY EventTimeUtc DESC;
```

Analysis workflow: identify victim-list; map process-list to statements, isolation, transaction context and execution stack; inspect resource-list owners and waiters; reconstruct the cycle; correlate indexes and plan access order; fix the invariant-preserving access pattern and replay the workload. The victim is not necessarily the root cause. Deadlock priority influences victim selection; do not treat it as prevention. Capture actual XML for Lab 5, not an invented graph.

### 7.3 Version and log pressure

```sql
SELECT DB_NAME(database_id) AS DatabaseName,reserved_space_kb
FROM sys.dm_tran_version_store_space_usage
WHERE database_id=DB_ID(N'ConcurrencyDecisionLab');

SELECT session_id,elapsed_time_seconds,is_snapshot,
       max_version_chain_traversed,average_version_chain_traversed
FROM sys.dm_tran_active_snapshot_database_transactions
ORDER BY elapsed_time_seconds DESC;

SELECT name,is_read_committed_snapshot_on,snapshot_isolation_state_desc,
       is_accelerated_database_recovery_on,log_reuse_wait_desc
FROM sys.databases WHERE name=N'ConcurrencyDecisionLab';
```

For ADR-enabled databases use `sys.dm_tran_persistent_version_store_stats` to monitor PVS. Track log usage, log reuse waits, version generation/cleanup, long transactions, p95/p99 latency, lock timeout rate, 1205/3960 rates and retries per successful operation. Correlate with throughput and workload mix, not merely wait counters. Capacity-plan tempdb/PVS and log growth; RCSI is not a substitute for indexing or short transactions.

### 7.4 Security and operational controls

Grant callers EXECUTE on narrowly scoped procedures, not unrestricted balance UPDATE. Enforce authorization and tenant scope at trusted boundaries; use parameterized commands and approved ownership chaining or module signing. Never trust a client-supplied AccountId as proof of entitlement. Protect audit and XE data; avoid raw PII in retry logs. Separate deployment authority from runtime identities. Set explicit durability and HA guarantees; synchronous commit and local durability are distinct from backup coverage and disaster recovery.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Replacement |
|---|---|---|
| NOLOCK everywhere | Dirty/inconsistent reads, still schema blocking | Indexing, shorter transactions, evaluate RCSI |
| SELECT then unconditional UPDATE | Lost update | Conditional DML or token comparison |
| SNAPSHOT for every invariant | Write skew | Guard row, constraint or serializable scope |
| SERIALIZABLE everywhere | Unnecessary contention | Narrow invariant-specific protection |
| Long transaction across user input | Retained locks/versions | Detached optimistic edit |
| Network call inside SQL transaction | Long lock lifetime, non-atomic side effects | Outbox and reconciliation |
| Retry every error | Duplicate effects, overload | Classified, bounded, idempotent retry |
| Inner COMMIT treated as independent | Unexpected rollback | Explicit transaction ownership contract |
| Catch error and commit anyway | Partial business outcome | Roll back whole failed command by policy |
| ROWLOCK as deadlock cure | No guarantee of no escalation/cycle | Access order, plan and workload tuning |
| Disabling escalation indiscriminately | Lock memory exhaustion risk | Batch carefully, inspect indexes and contention |
| Reusing a request ID for new intent | Incorrect deduplication | Stable ID per intent, payload comparison |
| Treating lock timeout as rollback | Leaked transaction | Cleanup using XACT_STATE and caller policy |
| Assuming retry success means no incident | Hidden tail latency | Observe retries and root causes |

## 09 — Testing and validation strategies

### 9.1 Acceptance matrix

All tests below require actual execution before release. No benchmark or pass is claimed by this document.

| Test | Method | Expected acceptance |
|---|---|---|
| Dirty read | Lab 1 | Uncommitted value observed only under weak isolation in scheduled example |
| Repeatable read | Lab 2 | Second read stable while writer waits |
| Predicate protection | Lab 3 | Serializable count stable, insert proceeds after commit |
| Lost update | Lab 4 | Stale overwrite demonstrated; atomic decrement gives correct total |
| Deadlock | Lab 5 | 1205 victim, surviving transaction commits, graph captured |
| RCSI / SNAPSHOT | Lab 6 | Statement vs transaction visibility difference |
| Update conflict | Lab 7 | 3960 and rollback of failed unit |
| Write skew | Lab 8 | Broken design violates rule; corrected design preserves it |
| Atomic rollback | Lab 9 | No partial change after constraint failure |
| Duplicate request | Parallel same ID, same payload | One transfer row, one debit and credit |
| ID mismatch | Same ID with different amount | 51003, no new mutation |
| Insufficient funds | Amount greater than balance | 51005, no transfer row |
| Unknown acknowledgement | Fault proxy drops commit response | Reconcile by same ID, no duplicate posting |
| Opposite transfers | Concurrent random pairs | Conservation, no negatives, bounded retry |
| Pool cancellation | Cancel query mid-unit, reuse connection | No leaked transaction or incorrect session state |
| Version pressure | Long snapshot plus writer load | Space remains within approved budget or alert fires |

### 9.2 Executable single-session assertions

Run after creating the procedure, with A/B idle. Use fresh IDs, existing accounts, and known sufficient funds. These assertions deliberately change lab balances; do not reset balances afterward if using the transfer history for reconciliation.

```sql
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
DECLARE @Id uniqueidentifier=NEWID(), @Before decimal(38,4), @FromBefore decimal(19,4);
SELECT @Before=SUM(Balance) FROM dbo.Account;
SELECT @FromBefore=Balance FROM dbo.Account WHERE AccountId=1;
IF @FromBefore<10 THROW 51100,'Reset or fund the lab account first.',1;
EXEC dbo.TransferFunds @Id,1,2,10;
EXEC dbo.TransferFunds @Id,1,2,10;
IF (SELECT COUNT(*) FROM dbo.TransferRequest WHERE RequestId=@Id)<>1
    THROW 51101,'Duplicate request record.',1;
IF (SELECT Balance FROM dbo.Account WHERE AccountId=1)<>@FromBefore-10
    THROW 51102,'Duplicate or missing debit.',1;
IF (SELECT SUM(Balance) FROM dbo.Account)<>@Before
    THROW 51103,'Conservation failed.',1;
DECLARE @BadId uniqueidentifier=NEWID(), @Rejected bit=0;
BEGIN TRY
    EXEC dbo.TransferFunds @BadId,1,2,999999999;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER()<>51005 THROW;
    SET @Rejected=1;
END CATCH;
IF @Rejected=0 OR EXISTS(SELECT 1 FROM dbo.TransferRequest WHERE RequestId=@BadId)
    THROW 51104,'Rejection contract failed.',1;
IF @@TRANCOUNT<>0 THROW 51105,'Leaked transaction.',1;
SELECT 'Assertions completed' AS Outcome;
```

### 9.3 Load and fault testing protocol

Use an isolated copy with representative cardinality, indexes, skew and distribution of account pairs. Warm up, then run fixed-duration matched workloads at multiple concurrency levels. Compare locking RC and RCSI using the same dataset and offered load; run correctness assertions independently of performance. Record engine build, options, client version, hardware and retry settings. Inject deadlocks, connection loss before/after commit and lock timeout. Use stable random seeds where possible. Track raw and retry-inclusive latency, accepted/rejected/unknown operations, throughput, error codes, CPU, log flush latency and peak version space. Verify final balances against a durable operation ledger, not merely total conservation.

Illustrative release gates (replace with approved service SLOs): zero invariant violations or duplicate committed requests; p99 within agreed latency budget; no unbounded retry; version/log space below configured capacity alarm; no sustained regression compared to baseline. Zero deadlocks is not necessarily a realistic general SLO, but retries must remain bounded and explainable.

## 10 — Production readiness checklist

- [ ] Document every invariant and participating writer; prefer constraints where possible.
- [ ] Define atomic boundary, transaction owner, expected isolation and durable commit policy.
- [ ] Review indexes, resource acquisition order and predicate protection.
- [ ] Verify no external side effects or human waiting inside transactions.
- [ ] Define stale-write, duplicate-request and insufficient-funds contracts.
- [ ] Handle 1205, 3960, 1222 and unknown outcomes separately; cap retries and use jitter.
- [ ] Verify connection pool reset, cancellation and transaction cleanup.
- [ ] Execute all positive, negative, concurrency and fault-injection tests.
- [ ] Capture actual deadlock graphs and performance baselines; retain securely.
- [ ] Size tempdb, PVS and log; monitor long-running transactions.
- [ ] Review RCSI change impact on every workload and coordinate database connections.
- [ ] Validate permissions, tenant boundary, audit and reconciliation.
- [ ] Define canary, abort criteria, rollback and operational ownership.
- [ ] Verify HA/failover, backup restore, RPO/RTO and acknowledgement semantics.

Rollout: baseline → staging correctness and load test → controlled deployment → monitor → expand. If RCSI must be reverted, coordinate all connections and review changes that depend on its semantics; do not treat configuration rollback as undoing committed business data. For lab cleanup, close all lab sessions and manually remove the disposable database only after verifying its identity and retaining any desired evidence. No automatic DROP DATABASE is supplied.

## 11 — Architecture Decision Record (ADR)

### ADR-004 — Invariant-driven transaction and isolation policy

**Status:** Proposed; requires workload-specific approval.  
**Context:** financial commands need atomicity, stable retry identity and predictable contention; reports may need stable cross-statement reads.  
**Decision:** use short explicit transactions for multi-statement commands, conditional DML and constraints for single-row rules, a durable request key for transfers, consistent account acquisition order, targeted serializable/guard protection for cross-row predicates, and SNAPSHOT for appropriate consistent reports. Evaluate RCSI independently using load and compatibility evidence.  
**Alternatives:** global SERIALIZABLE (higher contention); global SNAPSHOT (write skew risk); NOLOCK reporting (unacceptable consistency); application-only locking (bypass risk).  
**Consequences:** additional request storage and indexes, version-space monitoring, explicit retry contracts, ongoing lock analysis.  
**Evidence required:** acceptance matrix results, actual graph analysis, load baseline, version/log capacity and security review.  
**Rollback:** restore previous application/configuration only where semantics remain compatible; reconcile committed commands rather than reversing blindly.  
**Review triggers:** new writers, index or schema change, RCSI/ADR/optimized locking change, sustained retry growth, SLO breach, platform migration.

### Reusable ADR template

```text
Title / status / date / owners:
Business invariant and transaction boundary:
Participating writers and isolation assumptions:
Chosen mechanism and rejected alternatives:
Failure, retry and uncertain-commit contract:
Security, audit and durability requirements:
Measured evidence / acceptance gates:
Deployment, rollback and monitoring:
Review triggers:
```

## 12 — Official Microsoft references and further reading

Primary references R1–R10 were checked against Microsoft Learn search results during authoring; supplementary links are provided for further study. Use the documentation version selector for your deployed SQL Server release.

- [R1 — Transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?view=sql-server-ver17)
- [R2 — SET TRANSACTION ISOLATION LEVEL](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-transaction-isolation-level-transact-sql?view=sql-server-ver17)
- [R3 — Deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?view=sql-server-ver17)
- [R4 — TRY...CATCH](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/try-catch-transact-sql?view=sql-server-ver17)
- [R5 — XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql?view=sql-server-ver17)
- [R6 — SET XACT_ABORT](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-xact-abort-transact-sql?view=sql-server-ver16)
- [R7 — ALTER DATABASE SET options](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-database-transact-sql-set-options?view=sql-server-ver17)
- [R8 — system_health session](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/use-the-system-health-session)
- [R9 — Accelerated database recovery](https://learn.microsoft.com/en-us/sql/relational-databases/accelerated-database-recovery-concepts?view=sql-server-ver17)
- [R10 — Optimized locking](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optimized-locking?view=sql-server-ver17)
- [R11 — Table hints](https://learn.microsoft.com/en-us/sql/t-sql/queries/hints-transact-sql-table)
- [R12 — rowversion](https://learn.microsoft.com/en-us/sql/t-sql/data-types/rowversion-transact-sql)
- [R13 — BEGIN TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/begin-transaction-transact-sql)
- [R14 — Control transaction durability](https://learn.microsoft.com/en-us/sql/relational-databases/logs/control-transaction-durability)
- [R15 — sys.dm_tran_locks](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-tran-locks-transact-sql)
- [R16 — sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
- [R17 — sys.dm_tran_version_store_space_usage](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-tran-version-store-space-usage)

**Validation disclosure:** SQL examples and schedules were statically reviewed; no live SQL Server was used. Mermaid diagrams are conceptual source, not captured engine traces. The transfer model and acceptance gates are illustrative and must be adapted to actual banking controls. Next handbook topic: Guide 05 — Database Design & Data Modeling.
