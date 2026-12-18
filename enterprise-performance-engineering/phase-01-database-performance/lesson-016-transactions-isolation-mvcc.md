---
status: learning
tags: [databases, query-profiler, transactions-and-concurrency]
updated: 2026-12
---

# **Lesson 16 — Advanced Transaction Processing, Concurrency Control, Isolation Levels & MVCC Internals**

Phase 6 — Advanced Transaction Engineering & Enterprise Database Reliability

In Lessons 01–15, we studied how databases optimize, execute and store data.

Now we will investigate how database engines ensure that thousands of concurrent operations can access and modify the same data without violating business correctness.

This is one of the most important subjects for enterprise banking, payment processing, financial ledgers, inventory management and distributed application architecture.

Consider a bank account containing SGD 1,000.

Two concurrent transactions attempt to withdraw SGD 700 each.

Both transactions might independently observe that sufficient funds are available. Without appropriate concurrency control, both could succeed, resulting in an invalid account balance or an incorrectly recorded financial movement.

The database must coordinate these transactions while maintaining acceptable throughput, latency and availability.

That involves several interacting subsystems.

Conceptual transaction-processing architecture. These subsystems interact rather than operating as a strictly sequential pipeline.

The central engineering question of Lesson 16 is:

**How do we maximize concurrent transaction throughput without sacrificing correctness, isolation or durability?**

## **Lesson roadmap**

| Section | Topic                                           |
| ------- | ----------------------------------------------- |
| 01      | Transaction fundamentals and ACID               |
| 02      | Transaction state machines                      |
| 03      | Serial and concurrent transaction schedules     |
| 04      | Conflict serializability and precedence graphs  |
| 05      | Recoverable, cascadeless and strict schedules   |
| 06      | Dirty reads                                     |
| 07      | Lost updates                                    |
| 08      | Nonrepeatable reads and phantoms                |
| 09      | Read skew and write skew                        |
| 10      | Isolation-level comparison                      |
| 11      | Two-phase locking and strict 2PL                |
| 12      | Lock modes and compatibility                    |
| 13      | Lock hierarchy, escalation and granularity      |
| 14      | Predicate and key-range locking                 |
| 15      | MVCC architecture                               |
| 16      | SQL Server locking and row-versioning internals |
| 17      | RCSI versus SNAPSHOT                            |
| 18      | SQL Server SERIALIZABLE                         |
| 19      | PostgreSQL MVCC, xmin, xmax and snapshots       |
| 20      | PostgreSQL Serializable Snapshot Isolation      |
| 21      | InnoDB read views and undo chains               |
| 22      | InnoDB record, gap and next-key locks           |
| 23      | Optimistic and pessimistic concurrency          |
| 24      | Deadlock detection and wait-for graphs          |
| 25      | Transaction retries and ambiguous commits       |
| 26      | Idempotency                                     |
| 27      | Transactional outbox                            |
| 28      | Financial transfers and ledger correctness      |
| 29      | Execution plans and lock footprints             |
| 30      | Throughput and contention calculations          |
| 31      | Before-and-after production optimization        |
| 32      | Multi-session practical laboratories            |
| 33      | Production readiness and technical references   |

Reference platforms:

| Engine               | Reference versions |
| -------------------- | ------------------ |
| Microsoft SQL Server | 2022 / 2025        |
| PostgreSQL           | 18                 |
| MySQL InnoDB         | 8.4 LTS            |

We will use banking accounts, payments, ledger entries and our established e-commerce workload as practical examples.

There is no knowledge assessment. The laboratories are intended to develop practical engineering skills.

# **1. Transaction fundamentals and ACID**

## **1.1 What is a transaction?**

A transaction is a logical unit of database work that can contain one or more operations.

For example, transferring SGD 200 from account A to account B requires two related changes:

```
UPDATE accounts
SET balance = balance - 200
WHERE account_id = 101;

UPDATE accounts
SET balance = balance + 200
WHERE account_id = 202;
```

If the first update succeeds but the second fails permanently, money appears to disappear.

If the second succeeds without the first, money appears to be created.

The operations must be coordinated as one logical transaction.

### **Atomic financial transfer**

Account A — before

# **$1,000**

Account B — before

# **$500**

**Transfer $200**

Account A — after

# **$800**

Account B — after

# **$700**

Total funds before and after: $1,500. Both changes must commit together.

## **1.2 ACID properties**

ACID describes four fundamental transaction properties.

| Property    | Meaning                                                                                     | Banking example                                                    |
| ----------- | ------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ |
| Atomicity   | All transaction changes succeed together or are undone                                      | Both sides of a transfer are recorded                              |
| Consistency | Valid transactions preserve required invariants                                             | Account and journal constraints remain satisfied                   |
| Isolation   | Concurrent transactions interact according to defined visibility and conflict rules         | Concurrent withdrawals cannot violate the chosen correctness rules |
| Durability  | Successfully committed changes survive failures within the configured durability guarantees | A confirmed payment remains recorded after restart                 |

An important distinction is that ACID consistency does not automatically prove that application logic is correct.

A database can atomically commit an incorrectly calculated financial amount.

The application, schema constraints and transaction protocol must collectively enforce the business invariants.

## **1.3 ACID and internal engine mechanisms**

| Property    | SQL Server                                                        | PostgreSQL                                   | InnoDB                                       |
| ----------- | ----------------------------------------------------------------- | -------------------------------------------- | -------------------------------------------- |
| Atomicity   | Transaction log and rollback mechanisms, including applicable ADR | MVCC visibility and transaction status       | Undo information and transaction rollback    |
| Consistency | Constraints, transaction logic and isolation                      | Constraints, transaction logic and isolation | Constraints, transaction logic and isolation |
| Isolation   | Locks and row versioning                                          | MVCC, locks and SSI                          | MVCC and locks                               |
| Durability  | Transaction log                                                   | Write-ahead log                              | Redo log and applicable commit coordination  |

Recall Lesson 13: write-ahead logging generally requires the relevant recovery information to reach durable storage before corresponding modified data pages can safely be persisted.

A commit does not ordinarily require every modified data page to be written immediately.

## **1.4 Transaction boundaries**

### **SQL Server**

```
BEGIN TRANSACTION;

UPDATE dbo.accounts
SET balance = balance - 200
WHERE account_id = 101;

UPDATE dbo.accounts
SET balance = balance + 200
WHERE account_id = 202;

COMMIT TRANSACTION;
```

### **PostgreSQL**

```
BEGIN;

UPDATE accounts
SET balance = balance - 200
WHERE account_id = 101;

UPDATE accounts
SET balance = balance + 200
WHERE account_id = 202;

COMMIT;
```

### **MySQL**

```
START TRANSACTION;

UPDATE accounts
SET balance = balance - 200
WHERE account_id = 101;

UPDATE accounts
SET balance = balance + 200
WHERE account_id = 202;

COMMIT;
```

These examples demonstrate transaction syntax, not a complete safe transfer implementation. They do not yet validate available funds, account existence, currency compatibility or duplicate requests.

We will build those protections in Section 28.

## **1.5 Autocommit versus explicit transactions**

In ordinary autocommit operation, an individual statement runs within its own transaction.

```
Statement 1 → Commit

Statement 2 → Commit

Statement 3 → Commit
```

An explicit transaction groups related statements:

```
BEGIN

Statement 1
Statement 2
Statement 3

COMMIT
```

Atomicity applies to the selected transaction boundary.

If an application accidentally executes debit and credit statements in two separate autocommit transactions, database-level ACID cannot make them one atomic financial operation.

# **2. Transaction state machines**

## **2.1 Internal transaction lifecycle**

A transaction passes through several conceptual states between initiation and termination.

Conceptual transaction state machine from database theory. Individual engines expose different internal transaction-state representations.

| State               | Meaning                                                              |
| ------------------- | -------------------------------------------------------------------- |
| Active              | Transaction is executing operations                                  |
| Partially committed | Final operation completed, but commit outcome is not yet established |
| Failed              | Transaction cannot proceed normally                                  |
| Aborted             | Changes have been rolled back or made logically invisible            |
| Committed           | Transaction has successfully committed                               |
| Terminated          | Transaction lifecycle has finished                                   |

A transaction can also be blocked while remaining active. Blocking is not equivalent to transaction failure.

## **2.2 Statement failure versus transaction failure**

The three engines differ significantly in error handling.

| Situation                | SQL Server                                | PostgreSQL                                                                       | MySQL InnoDB                             |
| ------------------------ | ----------------------------------------- | -------------------------------------------------------------------------------- | ---------------------------------------- |
| Ordinary statement error | Depends on error and transaction settings | Explicit transaction generally enters failed state                               | Many errors roll back only the statement |
| Deadlock victim          | Transaction rolled back                   | Transaction fails and must be rolled back                                        | Transaction rolled back                  |
| Lock timeout             | Often statement-level failure             | Transaction enters failed state unless recovered through an applicable savepoint | Normally statement rollback by default   |
| Explicit rollback        | Undo complete transaction                 | Abort transaction                                                                | Undo complete transaction                |
| Savepoint rollback       | Supported, with restrictions              | Supported                                                                        | Supported                                |

Applications must not assume identical recovery behavior when migrating between engines.

## **2.3 SQL Server transaction-state diagnostics**

```
SELECT
    @@TRANCOUNT AS transaction_count,
    XACT_STATE() AS transaction_state;
```

| XACT_STATE() | Interpretation                    |
| ------------ | --------------------------------- |
| 0            | No active user transaction        |
| 1            | Active, committable transaction   |
| -1           | Active, uncommittable transaction |

A standard standalone transaction pattern:

```
SET XACT_ABORT ON;

BEGIN TRY

    BEGIN TRANSACTION;

    -- Related database operations

    COMMIT TRANSACTION;

END TRY

BEGIN CATCH

    IF XACT_STATE() <> 0
        ROLLBACK TRANSACTION;

    THROW;

END CATCH;
```

This example assumes the code owns the entire transaction. A stored procedure executing inside a caller-owned transaction needs a more deliberate savepoint and transaction-ownership policy.

## **2.4 Nested transaction misconception**

SQL Server permits:

```
BEGIN TRANSACTION;

BEGIN TRANSACTION;

SELECT @@TRANCOUNT;
-- 2

COMMIT TRANSACTION;

SELECT @@TRANCOUNT;
-- 1
```

The inner COMMIT does not independently make the corresponding work durable.

The outermost transaction must commit.

PostgreSQL and MySQL do not implement nested transaction blocks with the same `@@TRANCOUNT` behavior.

For partial rollback within a transaction, use savepoints.

### **SQL Server**

```
SAVE TRANSACTION before_optional_work;

-- Optional work

ROLLBACK TRANSACTION before_optional_work;
```

### **PostgreSQL and MySQL**

```
SAVEPOINT before_optional_work;

-- Optional work

ROLLBACK TO SAVEPOINT before_optional_work;
```

Savepoints are not independently committed transactions. They cannot solve every error or recover a transaction that must be fully aborted.

# **3. Transaction schedules**

Transaction scheduling theory provides the mathematical foundation for concurrency control.

## **3.1 Schedule notation**

| Symbol       | Meaning                          |
| ------------ | -------------------------------- |
| \\(r_1(X)\\) | Transaction T1 reads data item X |
| \\(w_1(X)\\) | Transaction T1 writes X          |
| \\(c_1\\)    | T1 commits                       |
| \\(a_1\\)    | T1 aborts                        |

A schedule describes the interleaving of operations while preserving the required internal operation order of each participating transaction.

## **3.2 Serial schedule**

T1 transfers 100 from A to B.

T2 deposits 50 into A.

Initial values:

```
A = 1,000
B =   500
```

A serial schedule executes T1 completely before T2.

| Step | T1             | T2            |
| ---- | -------------- | ------------- |
| 1    | Read A = 1,000 |               |
| 2    | Write A = 900  |               |
| 3    | Read B = 500   |               |
| 4    | Write B = 600  |               |
| 5    | Commit         |               |
| 6    |                | Read A = 900  |
| 7    |                | Write A = 950 |
| 8    |                | Commit        |

Final result:

```
A = 950
B = 600
Total = 1,550
```

Serial execution is straightforward to reason about but can waste concurrency when transactions operate on independent resources.

## **3.3 Concurrent schedule**

Transactions can overlap safely when the resulting execution is equivalent to an acceptable serial order.

Concurrency allows overlapping execution. Correctness depends on the operations and their dependencies, not simply whether the transactions overlap.

## **3.4 Conflicting operations**

Two operations conflict when:

1. They belong to different transactions.
2. They access the same logical data item.
3. At least one operation writes that item.

| T1 operation | T2 operation | Conflict?                      |
| ------------ | ------------ | ------------------------------ |
| Read X       | Read X       | No                             |
| Read X       | Write X      | Yes                            |
| Write X      | Read X       | Yes                            |
| Write X      | Write X      | Yes                            |
| Write X      | Write Y      | No, assuming independent items |

For predicate queries, the relevant logical item can be a set of qualifying records or a predicate domain, not merely an existing physical row.

That becomes important when studying phantoms and Serializable Snapshot Isolation.

# **4. Conflict serializability and precedence graphs**

## **4.1 What is serializability?**

A concurrent schedule is serializable if its execution is equivalent to some serial execution of the participating transactions under the applicable correctness definition.

Serializability does not require transactions to execute one at a time physically.

It requires their observable effects to be consistent with an allowable serial ordering.

## **4.2 Conflict serializability**

A schedule is conflict-serializable if it can be transformed into a serial schedule by swapping adjacent nonconflicting operations.

A precedence graph provides a practical test for classical conflict serializability.

Construct the graph as follows:

- Create one vertex for each transaction.
- Add an edge from Ti to Tj when an operation of Ti precedes and conflicts with an operation of Tj.
- Check whether the graph contains a directed cycle.

An acyclic precedence graph indicates conflict serializability.

A cycle indicates that the schedule is not conflict-serializable.

## **4.3 Worked example — acyclic schedule**

Consider:

\\[ r_1(X),w_1(X),r_2(X),w_2(X),c_1,c_2 \\]

Relevant conflicts:

```
T1 reads X before T2 writes X
T1 writes X before T2 reads X
T1 writes X before T2 writes X
```

Every dependency points from T1 to T2.

The graph is acyclic.

However, notice that T2 reads T1's write before T1 commits. The schedule can be conflict-serializable without satisfying stronger recoverability or dirty-read requirements.

We examine those separately in Section 5.

## **4.4 Worked example — cyclic schedule**

Consider:

\\[ r_1(X),r_2(Y),w_1(Y),w_2(X) \\]

Dependencies:

```
T1 reads X before T2 writes X:
    T1 → T2

T2 reads Y before T1 writes Y:
    T2 → T1
```

Neither T1-before-T2 nor T2-before-T1 satisfies both dependency directions.

## **4.5 Interactive precedence graph**

### **Three-transaction precedence graph**

Dependency T1 → T2

Dependency T2 → T3

Dependency T3 → T1

Acyclic graph — conflict-serializable

This simulator considers only the three selectable dependency directions.

## **4.6 Precedence graph versus wait-for graph**

Do not confuse these two graphs.

| Precedence graph                                  | Wait-for graph                                              |
| ------------------------------------------------- | ----------------------------------------------------------- |
| Models logical operation dependencies             | Models transactions waiting for resources                   |
| Used to reason about serializability              | Used to detect deadlocks                                    |
| Edges represent conflicting operation order       | Edges represent blocking relationships                      |
| Cycle indicates non-conflict-serializable history | Cycle indicates a deadlock in the modeled lock dependencies |

A serialization anomaly can occur without any transaction waiting.

A deadlock can occur even when the engine would otherwise guarantee serializable committed results.

Modern MVCC systems also require multiversion serialization reasoning; a basic single-version precedence graph is a useful foundation but does not describe every version dependency.

# **5. Recoverable, cascadeless and strict schedules**

Serializability is not the only correctness property.

A database must also ensure that failed transactions do not leave committed transactions dependent on invalid data.

## **5.1 Recoverable schedule**

A schedule is recoverable when a transaction that reads another transaction's written value does not commit before that writer commits.

Example:

\\[ w_1(X),r_2(X),c_1,c_2 \\]

T2 reads T1's uncommitted value, but commits only after T1 commits.

This schedule is recoverable, although it still permits a dirty read.

## **5.2 Nonrecoverable schedule**

\\[ w_1(X),r_2(X),c_2,a_1 \\]

T2 commits before T1 aborts.

T2's committed result depends on a value that never became a committed database state.

That is a nonrecoverable schedule.

## **5.3 Cascading rollback**

Suppose:

```
T1 writes X
T2 reads X and writes Y
T3 reads Y and writes Z
T1 aborts
```

The rollback of T1 can invalidate T2, whose rollback can invalidate T3.

A cascadeless schedule prevents this read dependency by requiring transactions to read only committed versions written by other transactions.

## **5.4 Strict schedules**

A strict schedule prevents another transaction from reading or overwriting a data item written by an uncommitted transaction, under the classical single-version schedule model.

The writer must commit or abort before conflicting access to that written item proceeds.

The theoretical relationship is:

```
Strict schedules
      ↓
Cascadeless schedules
      ↓
Recoverable schedules
```

Each property implies the one below it, but not necessarily the reverse.

MVCC can allow a reader to access an older committed version while a writer modifies the current version. This provides clean reads without requiring the same physical blocking as a classical single-version strict schedule.

# **6. Dirty reads**

A dirty read occurs when a transaction observes a modification made by another transaction that has not yet committed.

## **6.1 Banking example**

Initial balance: SGD 1,000.

| Step | Transaction T1        | Transaction T2                      |
| ---- | --------------------- | ----------------------------------- |
| 1    | BEGIN                 |                                     |
| 2    | Update balance to 300 |                                     |
| 3    |                       | BEGIN                               |
| 4    |                       | Read balance = 300                  |
| 5    | ROLLBACK              |                                     |
| 6    |                       | Uses previously read balance of 300 |

The actual committed balance remains 1,000.

T2 has consumed a value that never became committed data.

## **6.2 SQL Server dirty reads**

```
SET TRANSACTION ISOLATION LEVEL READ UNCOMMITTED;

SELECT balance
FROM dbo.accounts
WHERE account_id = 101;
```

A commonly used table hint has similar read-isolation implications:

```
SELECT balance
FROM dbo.accounts WITH (NOLOCK)
WHERE account_id = 101;
```

`NOLOCK` does not mean that absolutely no locks are acquired.

In particular, applicable schema-stability locks are still required.

Other problems can include inconsistent scans, missing records and records being encountered more than once during concurrent physical changes.

## **6.3 PostgreSQL behavior**

PostgreSQL accepts:

```
SET TRANSACTION ISOLATION LEVEL READ UNCOMMITTED;
```

However, it treats this isolation level like READ COMMITTED. Ordinary dirty reads are not exposed through this setting.

## **6.4 MySQL behavior**

InnoDB supports READ UNCOMMITTED:

```
SET SESSION TRANSACTION ISOLATION LEVEL
    READ UNCOMMITTED;

SELECT balance
FROM accounts
WHERE account_id = 101;
```

The statement can observe uncommitted modifications.

## **6.5 Why dirty reads are not a proper performance solution**

Consider a financial report that reads:

```
Debit entry:  +1,000,000
Credit entry: not yet observed
```

It could report a temporary imbalance that does not exist in any valid committed state.

Reducing read/write blocking through suitable committed-data versioning is fundamentally different from permitting dirty reads.

For financial reports, use an appropriate consistent-read mechanism rather than sacrificing correctness.

# **7. Lost updates**

A lost update occurs when one transaction overwrites a modification made by another transaction because its calculation was based on stale data.

## **7.1 Read-modify-write anti-pattern**

Suppose:

```
Initial balance = 1,000
T1 withdrawal   =   100
T2 withdrawal   =   200
```

Both transactions read 1,000 and calculate replacement balances independently.

| Step | T1                | T2                |
| ---- | ----------------- | ----------------- |
| 1    | Read 1,000        |                   |
| 2    |                   | Read 1,000        |
| 3    | Calculate 900     |                   |
| 4    |                   | Calculate 800     |
| 5    | Write 900; commit |                   |
| 6    |                   | Write 800; commit |

Final balance:

```
800
```

Correct balance if both withdrawals succeeded:

```
700
```

T1's modification has been lost.

## **7.2 Interactive lost-update simulator**

### **Concurrent withdrawal simulator**

Initial account balance

**SGD 1000**

Transaction T1 withdrawal

**SGD 100**

Transaction T2 withdrawal

**SGD 200**

Stale replacementAtomic conditional update

| T1 result | 900 |
| --------- | --- |
| T2 result | 800 |

Final account balance

# **SGD 800**

Both calculations use the initial balance. T2 overwrites T1's change.

## **7.3 Unsafe implementation**

```
SELECT balance
FROM accounts
WHERE account_id = 101;
```

The application reads 1,000, calculates 900, then sends:

```
UPDATE accounts
SET balance = 900
WHERE account_id = 101;
```

The replacement value was calculated outside the protected update operation.

The fact that the UPDATE itself acquires an exclusive lock does not automatically protect the earlier application calculation.

## **7.4 Atomic arithmetic update**

A better approach when the operation is an arithmetic adjustment:

```
UPDATE accounts

SET balance = balance - 100

WHERE account_id = 101;
```

The engine coordinates concurrent modifications of the target record.

But this alone does not enforce sufficient funds.

## **7.5 Atomic conditional update**

```
UPDATE accounts

SET balance = balance - 100

WHERE account_id = 101
  AND balance >= 100;
```

Check whether exactly one record was updated.

| Engine     | Result verification                 |
| ---------- | ----------------------------------- |
| SQL Server | `@@ROWCOUNT`, captured immediately  |
| PostgreSQL | Affected-row count or `RETURNING`   |
| MySQL      | Affected-row count or `ROW_COUNT()` |

PostgreSQL example:

```
UPDATE accounts

SET balance = balance - 100

WHERE account_id = 101
  AND balance >= 100

RETURNING
    account_id,
    balance;
```

No returned row means that no qualifying account was updated.

The application must distinguish account-not-found, insufficient funds and other business conditions where necessary.

At stricter snapshot-based isolation levels, a concurrent modification may instead generate a serialization or update-conflict error. Handle that by retrying the appropriate transaction.

## **7.6 The important engineering principle**

The database can safely serialize an atomic modification of one record.

It cannot automatically infer that an application-generated constant was calculated from a stale balance.

For application-side calculations, use an appropriate locking or optimistic version-validation protocol.

# **8. Nonrepeatable reads and phantom reads**

## **8.1 Nonrepeatable read**

A transaction reads the same record twice and observes different committed values.

| Step | T1                   | T2                     |
| ---- | -------------------- | ---------------------- |
| 1    | BEGIN                |                        |
| 2    | Read balance = 1,000 |                        |
| 3    |                      | Update balance = 1,200 |
| 4    |                      | COMMIT                 |
| 5    | Read balance = 1,200 |                        |

T1 observes a different value during its second read.

This is permitted under ordinary READ COMMITTED semantics.

## **8.2 Phantom read**

A transaction executes the same predicate twice and obtains a different qualifying record population.

```
SELECT COUNT(*)

FROM payments

WHERE merchant_id = 1001
  AND payment_status = 'pending';
```

| Step | T1                      | T2                              |
| ---- | ----------------------- | ------------------------------- |
| 1    | Read pending count = 10 |                                 |
| 2    |                         | Insert matching pending payment |
| 3    |                         | COMMIT                          |
| 4    | Read pending count = 11 |                                 |

The additional qualifying payment is a phantom.

## **8.3 Existing rows versus predicate domains**

**Nonrepeatable read**

Account 101: 1,000

Account 101: 1,200

An existing record changes between reads.

**Phantom read**

1

2

3

1

2

3

4

The qualifying predicate population changes.

Locking every currently matching record is not necessarily enough to prevent phantom insertions.

The engine may need to protect the relevant key interval or detect an equivalent serialization dependency.

## **8.4 Financial consequences**

Suppose a merchant may have no more than five active settlement requests.

Two concurrent transactions each observe four active requests.

Each independently inserts another request.

Final count:

```
6
```

Neither transaction necessarily modified the same existing record.

This is a predicate-level business invariant.

Protecting individual rows without protecting the relevant relationship or predicate can be insufficient.

# **9. Read skew and write skew**

These anomalies are especially important in multiversion systems.

Understanding only dirty reads, nonrepeatable reads and phantoms is insufficient for reasoning about complex business invariants.

## **9.1 Read skew**

Suppose a report calculates the total funds across two accounts.

Initial values:

```
Account A = 1,000
Account B =   500
Total     = 1,500
```

A concurrent transfer moves 200 from A to B.

| Step | Reporting T1            | Transfer T2     |
| ---- | ----------------------- | --------------- |
| 1    | Read A = 1,000          |                 |
| 2    |                         | Debit A by 200  |
| 3    |                         | Credit B by 200 |
| 4    |                         | COMMIT          |
| 5    | Read B = 700            |                 |
| 6    | Calculate total = 1,700 |                 |

T1 observed individually committed values from different database states.

No dirty read occurred.

Nevertheless, the combined report is inconsistent.

A transaction-level snapshot or another suitable consistency mechanism can prevent this particular cross-statement anomaly.

## **9.2 Write skew**

Write skew occurs when concurrent transactions read overlapping data, make decisions using their snapshots and modify different records in a way that violates a shared invariant.

A classic example involves doctors on call. We will use an enterprise payment-approval system instead.

Business invariant:

> At least one of two authorized settlement approvers must remain active.

Initial state:

| Approver | Active |
| -------- | ------ |
| A        | Yes    |
| B        | Yes    |

Both approvers independently decide to become inactive.

| Step | T1 — Approver A              | T2 — Approver B              |
| ---- | ---------------------------- | ---------------------------- |
| 1    | Read active count = 2        |                              |
| 2    |                              | Read active count = 2        |
| 3    | Decide A can become inactive |                              |
| 4    |                              | Decide B can become inactive |
| 5    | Update A to inactive         |                              |
| 6    |                              | Update B to inactive         |
| 7    | COMMIT                       | COMMIT                       |

Final state:

```
Active approvers = 0
```

The invariant is violated, even though the transactions wrote different records.

## **9.3 Internal write-skew diagram**

## **9.4 Why snapshot isolation is not automatically serializable**

Snapshot isolation typically prevents concurrent transactions from successfully overwriting the same modified record under its write-conflict rules.

Write skew involves different records.

A same-row conflict check may therefore detect nothing.

The logical dependencies are:

\\[ T_1\xrightarrow{rw}T_2 \\]

\\[ T_2\xrightarrow{rw}T_1 \\]

Each transaction read a state that the other transaction subsequently invalidated.

## **9.5 Solutions to write skew**

| Strategy                   | Mechanism                                                                    |
| -------------------------- | ---------------------------------------------------------------------------- |
| Serializable execution     | Prevent or reject nonserializable outcomes                                   |
| Lock all relevant records  | Serialize decisions over the invariant                                       |
| Lock a common guard record | Make otherwise independent transactions contend on a shared resource         |
| Declarative constraint     | Enforce the invariant through an appropriate database constraint             |
| Atomic redesign            | Represent the invariant in a directly protected aggregate or resource record |

The guard-record approach is especially useful when a complex business invariant can be mapped to a known, stable coordination key.

However, every operation capable of violating the invariant must follow the same protocol.

# **10. Isolation-level comparison**

## **10.1 ANSI isolation model**

| Isolation level  | Dirty reads | Nonrepeatable reads | Phantoms                          |
| ---------------- | ----------- | ------------------- | --------------------------------- |
| READ UNCOMMITTED | Permitted   | Permitted           | Permitted                         |
| READ COMMITTED   | Prevented   | Permitted           | Permitted                         |
| REPEATABLE READ  | Prevented   | Prevented           | Permitted by the minimum standard |
| SERIALIZABLE     | Prevented   | Prevented           | Prevented                         |

Individual implementations can provide guarantees stronger than the minimum SQL-standard descriptions.

## **10.2 Cross-engine implementations**

| Engine / isolation                 | Ordinary read behavior                              | Important limitation                                        |
| ---------------------------------- | --------------------------------------------------- | ----------------------------------------------------------- |
| SQL Server READ COMMITTED, locking | Read committed values using applicable shared locks | Nonrepeatable reads and phantoms possible                   |
| SQL Server RCSI                    | Statement-level committed snapshot                  | Cross-statement changes possible                            |
| SQL Server REPEATABLE READ         | Retains applicable read locks                       | Phantom insertions possible                                 |
| SQL Server SNAPSHOT                | Transaction-level versioned snapshot                | Write skew possible                                         |
| SQL Server SERIALIZABLE            | Locking and applicable range protection             | Increased blocking/deadlocks                                |
| PostgreSQL READ COMMITTED          | New statement snapshot                              | Cross-statement changes possible                            |
| PostgreSQL REPEATABLE READ         | Transaction-level snapshot                          | Write skew possible                                         |
| PostgreSQL SERIALIZABLE            | Snapshot plus SSI                                   | Serialization failures require retries                      |
| InnoDB READ COMMITTED              | Fresh consistent-read snapshot per statement        | Cross-statement changes possible                            |
| InnoDB REPEATABLE READ             | Stable ordinary consistent-read snapshot            | Locking reads and writes have different visibility behavior |
| InnoDB SERIALIZABLE                | Stronger locking semantics                          | Increased contention                                        |

These differences are documented in the official concurrency guides for all three engines.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+2



## **10.3 Interactive isolation reference**

### **Isolation behavior explorer**

SQL ServerPostgreSQLMySQL

REPEATABLE READ

**Transaction-level MVCC snapshot**

Dirty reads permitted

No

Repeatable ordinary reads

Yes

Stable ordinary predicate results

Yes

Serializable isolation guarantee

No

Assumes ordinary reads of transactional tables and no changes by the reading transaction itself. Locking hints, current reads, isolation overrides and DDL require separate consideration.

## **10.4 Default isolation levels**

| Engine                        | Typical default                                         |
| ----------------------------- | ------------------------------------------------------- |
| SQL Server installed instance | READ COMMITTED, normally locking unless RCSI is enabled |
| Azure SQL Database            | READ COMMITTED with RCSI normally enabled               |
| PostgreSQL                    | READ COMMITTED                                          |
| MySQL InnoDB                  | REPEATABLE READ                                         |

Always inspect the actual session and database configuration.

# **11. Two-phase locking and strict 2PL**

Two-phase locking is a classical concurrency-control protocol that guarantees conflict serializability under its assumptions.

## **11.1 Basic two-phase locking**

A transaction has two locking phases.

**Growing phase:** it can acquire locks but cannot release them.

**Shrinking phase:** it can release locks but cannot acquire new ones.

The point at which the transaction acquires its final lock is called its lock point.

Transactions can be logically ordered by their lock points under the basic protocol.

## **11.2 Basic 2PL does not prevent every recovery problem**

A basic 2PL transaction can release an exclusive lock before committing.

Another transaction could then read its uncommitted modification.

Basic 2PL establishes conflict serializability, but additional requirements are needed for strictness.

## **11.3 Strict two-phase locking**

Strict 2PL holds exclusive locks until transaction commit or abort.

A stronger variant, rigorous 2PL, holds both shared and exclusive locks until transaction completion.

| Protocol         | Main rule                                                     |
| ---------------- | ------------------------------------------------------------- |
| Basic 2PL        | No new lock acquisition after releasing a lock                |
| Strict 2PL       | Basic 2PL plus exclusive locks retained until completion      |
| Rigorous 2PL     | All shared and exclusive locks retained until completion      |
| Conservative 2PL | Acquire the required lock set before beginning protected work |

Conservative locking can avoid certain deadlock scenarios but requires knowing the relevant resources in advance and can reduce concurrency.

## **11.4 Real databases are hybrids**

SQL Server, PostgreSQL and InnoDB do not uniformly execute every statement under one classical 2PL protocol.

They combine locking, version visibility, conflict checks, isolation rules and implementation-specific optimizations.

For example:

- SQL Server locking READ COMMITTED does not hold every shared read lock until commit.
- PostgreSQL ordinary MVCC reads do not acquire conventional conflicting row-read locks.
- InnoDB combines consistent reads with locking modifications.

Use 2PL as a theoretical model for understanding particular mechanisms, not as an assumption that every physical engine operation follows one identical protocol.

# **12. Lock modes and compatibility**

## **12.1 SQL Server lock modes**

| Mode  | Name                         | Purpose                                                |
| ----- | ---------------------------- | ------------------------------------------------------ |
| S     | Shared                       | Read protected data                                    |
| X     | Exclusive                    | Modify protected data                                  |
| U     | Update                       | Coordinate potential conversion to exclusive access    |
| IS    | Intent shared                | Indicate lower-level shared locking                    |
| IX    | Intent exclusive             | Indicate lower-level exclusive locking                 |
| SIX   | Shared with intent exclusive | Shared protection plus lower-level modification intent |
| Sch-S | Schema stability             | Protect schema access during compilation/execution     |
| Sch-M | Schema modification          | Protect applicable structural changes                  |

## **12.2 Simplified SQL Server compatibility matrix**

The following covers common data lock modes on the same resource.

| Requested / held | **IS** | **IX** | **S** | **U** | **SIX** | **X** |
| ---------------- | ------ | ------ | ----- | ----- | ------- | ----- |
| **IS**           |        |        |       |       |         |       |
| **IX**           |        |        |       |       |         |       |
| **S**            |        |        |       |       |         |       |
| **U**            |        |        |       |       |         |       |
| **SIX**          |        |        |       |       |         |       |
| **X**            |        |        |       |       |         |       |

Check means compatible; cross means incompatible. Range, schema and specialized lock modes are omitted.

Compatibility applies to the relevant lock resource.

An exclusive lock on account 101 does not inherently conflict with an exclusive lock on account 202.

## **12.3 Why update locks exist**

Consider two transactions:

```
T1 acquires S on row A
T2 acquires S on row A
T1 requests X
T2 requests X
```

Each transaction's shared lock prevents the other from obtaining exclusive access.

This is a conversion deadlock.

An update lock can allow one potential updater to establish its intention while other compatible readers continue.

Two update locks on the same resource are incompatible.

## **12.4 PostgreSQL row-locking modes**

PostgreSQL provides:

```
SELECT * FROM accounts
WHERE account_id = 101
FOR UPDATE;
```

Other row-locking clauses include:

```
FOR NO KEY UPDATE
FOR SHARE
FOR KEY SHARE
```

Simplified row-lock conflict matrix:

| Requested / held | KEY SHARE  | SHARE      | NO KEY UPDATE | UPDATE   |
| ---------------- | ---------- | ---------- | ------------- | -------- |
| KEY SHARE        | Compatible | Compatible | Compatible    | Conflict |
| SHARE            | Compatible | Compatible | Conflict      | Conflict |
| NO KEY UPDATE    | Compatible | Conflict   | Conflict      | Conflict |
| UPDATE           | Conflict   | Conflict   | Conflict      | Conflict |

These modes allow PostgreSQL to distinguish key-protecting operations, nonkey updates and stronger exclusive row protection.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



PostgreSQL also has table-level lock modes, including ACCESS SHARE, ROW EXCLUSIVE and ACCESS EXCLUSIVE.

The names of table lock modes should not be confused with row-lock modes.

## **12.5 MySQL InnoDB lock modes**

InnoDB commonly uses:

```
Shared record lock
Exclusive record lock
Intention shared lock
Intention exclusive lock
Gap lock
Next-key lock
Insert-intention lock
AUTO-INC locking where applicable
```

We will examine its index-range-specific mechanisms in Section 22.

# **13. Lock hierarchy, escalation and granularity**

Lock granularity determines the size of the resource protected by one lock.

## **13.1 SQL Server lock hierarchy**

Simplified resource hierarchy. SQL Server can also lock RID, allocation-related and other specialized resources.

## **13.2 Intention locks**

Suppose T1 modifies a key within a table.

A conceptual locking structure could be:

```
Table: IX
Page:  IX
Key:   X
```

Another transaction requesting a table-level shared lock can discover an incompatible intention lock without examining every individual key lock.

Intention locking makes multigranularity locking practical.

## **13.3 Lock escalation**

Tracking very large numbers of individual locks consumes memory and management resources.

SQL Server can escalate eligible populations of fine-grained locks to a larger table or applicable partition-level lock.

A commonly discussed escalation trigger involves approximately 5,000 locks on an applicable table reference, but it is not a guaranteed universal threshold. Memory pressure, configuration, partitioning and implementation behavior also matter.

SQL Server 2025 introduces optimized-locking capabilities that can substantially change fine-grained lock retention for eligible workloads.

PostgreSQL and InnoDB do not implement ordinary row-lock escalation in the same way as SQL Server.

## **13.4 Lock memory calculation**

Assume a simplified average of 128 bytes per tracked lock and associated state.

```
Concurrent transactions: 100
Locks per transaction: 10,000
```

Estimated footprint:

\\[ 100\times10000\times128 =128,000,000\text{ bytes} \\]

Approximately 122.07 MiB.

### **Conceptual lock-memory calculator**

Concurrent transactions

**100**

Tracked locks per transaction

**10,000**

Assumed bytes per lock

**128 B**

Modeled lock footprint

# **122.07 MiB**

This is an illustrative capacity model, not the documented fixed lock size of any engine. PostgreSQL row-lock representation, InnoDB lock bitmaps and SQL Server lock structures differ.

## **13.5 Granularity trade-offs**

| Granularity | Advantage                              | Disadvantage                          |
| ----------- | -------------------------------------- | ------------------------------------- |
| Row/key     | Higher concurrency                     | More tracking overhead                |
| Page        | Fewer lock structures                  | Unrelated rows may contend            |
| Partition   | Useful for certain localized workloads | Broader contention within a partition |
| Table       | Low fine-grained tracking overhead     | Potentially severe blocking           |

The goal is not always the smallest possible lock.

It is the appropriate protection scope for the workload.

# **14. Predicate locking and key-range locking**

## **14.1 The missing-row problem**

Suppose an index contains keys:

```
10, 20, 30, 40
```

A transaction executes:

```
SELECT *
FROM payments
WHERE payment_id BETWEEN 15 AND 25;
```

Only key 20 exists.

If the database protects only key 20, another transaction might insert key 18 or 22.

That changes the predicate result.

## **14.2 Range protection**

## **14.3 Cross-engine approaches**

| Engine                  | Mechanism                                                        |
| ----------------------- | ---------------------------------------------------------------- |
| SQL Server SERIALIZABLE | Applicable index key-range locks or broader locking              |
| PostgreSQL SERIALIZABLE | Nonblocking SIREAD predicate tracking and SSI conflict detection |
| MySQL InnoDB            | Applicable record, gap and next-key locking                      |

The engines solve related correctness problems through significantly different mechanisms.

# **15. MVCC architecture**

MVCC stands for Multi-Version Concurrency Control.

Instead of forcing every reader to wait for a writer to finish, the database can maintain sufficient information to expose the appropriate committed record version.

## **15.1 Single-version versus multiversion access**

**Locking read**

Writer modifies row

Reader encounters conflicting lock

Wait for release

**Versioned read**

Writer modifies current version

Reader finds visible committed version

Return consistent data

MVCC can reduce reader/writer contention.

It does not remove write/write conflicts, all locking, all blocking or deadlocks.

## **15.2 Version-chain example**

Suppose an account has been updated three times.

| Version | Balance | Transaction |
| ------- | ------- | ----------- |
| V1      | 1,000   | T100        |
| V2      | 900     | T110        |
| V3      | 1,200   | T120        |

A reader whose snapshot was established before T110 committed may still need V1.

A later snapshot might see V2.

The newest eligible snapshot might see V3.

### **MVCC version visibility simulator**

Snapshot position

**115**

**Version 3**

Illustrative commit position 120

## **1,200**

Committed after snapshot

**Version 2**

Illustrative commit position 110

## **900**

Visible to this snapshot

**Version 1**

Illustrative commit position 100

## **1,000**

Older version

Balance visible to reader

# **SGD 900**

Simplified commit-order teaching model. Actual visibility depends on transaction status, snapshot membership, own writes and engine-specific rules—not just comparing transaction IDs numerically.

## **15.3 Where versions are stored**

| Engine     | Ordinary multiversion representation       |
| ---------- | ------------------------------------------ |
| SQL Server | Applicable version-store records           |
| PostgreSQL | Multiple heap tuple versions               |
| InnoDB     | Current clustered record plus undo history |

This physical distinction explains differences in version traversal, table bloat, vacuum behavior and purge pressure.

## **15.4 The oldest-reader problem**

Old versions cannot always be removed immediately.

A long-running transaction may still require them.

Suppose:

```
Updates per second: 20,000
Modeled retained version bytes per update: 160
Oldest snapshot duration: 30 minutes
```

Generated retained payload in the simplified model:

\\[ 20000\times160\times1800 =5.76\text{ GB} \\]

Approximately 5.36 GiB.

This is why a long-running read-only reporting transaction can indirectly create storage and performance problems on a heavily updated database.

# **16. SQL Server locking and row-versioning internals**

## **16.1 Traditional locking READ COMMITTED**

Under traditional lock-based READ COMMITTED, a reader acquires applicable shared locks to prevent reading uncommitted modifications.

Shared locks are normally released as reading progresses or at statement completion, depending on the resource and execution behavior.

Modifications are protected through applicable exclusive locking.

```
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;

SELECT balance
FROM dbo.accounts
WHERE account_id = 101;
```

If another transaction holds a conflicting exclusive lock, the SELECT may wait.

## **16.2 Row-versioning architecture**

For SQL Server deployments without ADR, applicable row-versioning isolation history is maintained in `tempdb`.

With Accelerated Database Recovery enabled, the Persistent Version Store resides in the user database.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



## **16.3 Inspect database configuration**

```
SELECT
    name,
    compatibility_level,

    is_read_committed_snapshot_on,

    snapshot_isolation_state_desc,

    is_accelerated_database_recovery_on

FROM sys.databases

WHERE database_id = DB_ID();
```

## **16.4 SQL Server 2025 optimized locking**

Optimized locking introduces mechanisms including:

| Mechanism                      | Purpose                                                                  |
| ------------------------------ | ------------------------------------------------------------------------ |
| Transaction ID locking (TID)   | Reduce the duration and volume of applicable row/page locks              |
| Lock after qualification (LAQ) | Evaluate eligible modification predicates before acquiring certain locks |

LAQ works with applicable RCSI and optimized-locking configurations.

Instead of retaining every qualifying row lock for the entire transaction, eligible operations can use transaction-level protection together with shorter-lived low-level locks.

This can reduce lock-memory consumption and unnecessary blocking. It does not eliminate the need for transaction conflict protection.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Check the database property on supported platforms:

```
SELECT DATABASEPROPERTYEX
(
    DB_NAME(),
    'IsOptimizedLockingOn'
) AS optimized_locking_enabled;
```

Traditional locking diagrams in this lesson remain useful for SQL Server 2022 and configurations without optimized locking. For SQL Server 2025, inspect the actual feature configuration before interpreting lock lifetimes.

## **16.5 Version-store diagnostics**

For applicable `tempdb` version-store usage:

```
SELECT
    database_id,
    reserved_page_count,
    reserved_space_kb

FROM sys.dm_tran_version_store_space_usage

ORDER BY reserved_space_kb DESC;
```

For ADR:

```
SELECT
    database_id,
    persistent_version_store_size_kb

FROM sys.dm_tran_persistent_version_store_stats;
```

Find active snapshot-related transactions:

```
SELECT
    session_id,
    transaction_id,
    elapsed_time_seconds,
    transaction_sequence_num,
    max_version_chain_traversed,
    average_version_chain_traversed

FROM sys.dm_tran_active_snapshot_database_transactions

ORDER BY elapsed_time_seconds DESC;
```

Interpret these together with transaction activity, update rates and cleanup behavior.

# **17. SQL Server RCSI versus SNAPSHOT**

These two mechanisms are frequently confused.

## **17.1 Enable row-versioning isolation options**

For a disposable database named `ConcurrencyLab`:

```
ALTER DATABASE ConcurrencyLab
SET ALLOW_SNAPSHOT_ISOLATION ON;
```

```
ALTER DATABASE ConcurrencyLab
SET READ_COMMITTED_SNAPSHOT ON;
```

Changing these settings can require coordination with existing connections and can affect application behavior.

Do not toggle them casually on a production database.

## **17.2 RCSI**

RCSI stands for READ COMMITTED SNAPSHOT isolation.

The application still executes:

```
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
```

But ordinary reads use statement-level committed-data versioning when the database option is enabled.

## **17.3 SNAPSHOT isolation**

```
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;

BEGIN TRANSACTION;

SELECT balance
FROM dbo.accounts
WHERE account_id = 101;

-- Additional database operations

SELECT balance
FROM dbo.accounts
WHERE account_id = 101;

COMMIT;
```

The transaction maintains an applicable consistent snapshot established through its transaction data access.

## **17.4 Timeline comparison**

## **17.5 Comparison matrix**

| Feature                                 | RCSI                          | SNAPSHOT                 |
| --------------------------------------- | ----------------------------- | ------------------------ |
| Database option                         | READ_COMMITTED_SNAPSHOT       | ALLOW_SNAPSHOT_ISOLATION |
| Session isolation                       | READ COMMITTED                | SNAPSHOT                 |
| Snapshot scope                          | Statement                     | Transaction              |
| Stable repeated reads across statements | No                            | Yes                      |
| Ordinary read/write blocking            | Reduced                       | Reduced                  |
| Write/write conflicts                   | Still coordinated             | Still coordinated        |
| Snapshot update-conflict error          | Not its ordinary update model | Possible                 |
| Write-skew protection                   | Not guaranteed                | Not guaranteed           |

## **17.6 SNAPSHOT update conflict**

Suppose:

```
T1 establishes snapshot and reads account 101.
T2 updates account 101 and commits.
T1 attempts to update the same account.
```

SQL Server can raise error 3960 because the target record has been changed since T1's applicable snapshot.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



The appropriate recovery is generally to abandon the failed transaction and retry the entire logical unit of work against a new snapshot.

Do not retry only the final statement while retaining the earlier stale business decisions.

# **18. SQL Server SERIALIZABLE**

SERIALIZABLE protects the transaction against nonserializable interference through applicable locking mechanisms.

## **18.1 Example**

```
SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;

BEGIN TRANSACTION;

SELECT COUNT(*)

FROM dbo.payments

WHERE merchant_id = 1001
  AND payment_status = 'pending';

-- Validate business invariant.
-- Perform related modifications.

COMMIT;
```

The relevant predicate is protected against incompatible modifications during the transaction.

With suitable index access, SQL Server can use key-range locking.

Without a useful index, broader locking may be required.

## **18.2 Common key-range lock modes**

| Mode     | General purpose                         |
| -------- | --------------------------------------- |
| RangeS-S | Shared range and shared key protection  |
| RangeS-U | Shared range with update-key protection |
| RangeI-N | Applicable insertion-range testing      |
| RangeX-X | Exclusive range/key protection          |

Exact lock acquisition depends on access paths, isolation, hints and optimized-locking configuration.

## **18.3 HOLDLOCK and UPDLOCK**

An alternative for a deliberately scoped locking operation:

```
BEGIN TRANSACTION;

SELECT balance

FROM dbo.accounts
WITH (UPDLOCK, HOLDLOCK)

WHERE account_id = 101;

-- Validate and modify account.

COMMIT;
```

`HOLDLOCK` requests serializable behavior for the referenced table in its applicable scope.

`UPDLOCK` requests update locks for relevant reads.

These hints can be useful for targeted coordination, but excessive use can introduce contention and interfere with versioned-read benefits.

## **18.4 Inspect actual locks**

```
SELECT
    request_session_id,
    resource_type,
    resource_description,
    resource_associated_entity_id,
    request_mode,
    request_status

FROM sys.dm_tran_locks

WHERE resource_database_id = DB_ID()

ORDER BY
    request_session_id,
    resource_type;
```

Look for:

```
GRANT
WAIT
CONVERT
KEY
PAGE
OBJECT
RangeS-S
RangeS-U
X
U
```

The execution plan explains which data-access strategy was selected.

The lock DMV provides evidence of what protection is actually being requested or held.

# **19. PostgreSQL MVCC internals**

PostgreSQL's MVCC architecture differs fundamentally from SQL Server's traditional separate version-store design.

## **19.1 Heap tuple versions**

An UPDATE generally creates a new tuple version and marks the previous version as superseded through applicable transaction metadata.

Conceptually:

## **19.2 System columns**

```
SELECT
    account_id,
    balance,

    xmin::text AS xmin,
    xmax::text AS xmax,
    ctid

FROM accounts;
```

| Column   | Meaning                                             |
| -------- | --------------------------------------------------- |
| xmin     | Transaction identity associated with tuple creation |
| xmax     | Applicable deleting/updating or locking information |
| ctid     | Physical tuple location                             |
| tableoid | Identity of the containing table                    |

An `xmax` value is not sufficient by itself to determine whether a tuple is deleted or invisible.

It may encode locking-related information, a transaction that aborted or applicable MultiXact state. Tuple flags and transaction status also matter.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



Do not use `ctid` as a permanent business identifier.

Updates and physical rewrites can change it.

## **19.3 Snapshot representation**

A PostgreSQL snapshot contains information about the transaction population relevant to visibility.

Inspect:

```
SELECT pg_current_snapshot();
```

Example:

```
100:108:100,103,105
```

Conceptually:

```
Snapshot xmin: 100
Snapshot xmax: 108
In-progress transaction IDs: 100, 103, 105
```

Inspect components:

```
SELECT
    pg_snapshot_xmin(
        pg_current_snapshot()
    ) AS snapshot_xmin,

    pg_snapshot_xmax(
        pg_current_snapshot()
    ) AS snapshot_xmax;
```

The in-progress list can be inspected with:

```
SELECT *
FROM pg_snapshot_xip(
    pg_current_snapshot()
);
```

## **19.4 Simplified visibility calculation**

Consider a snapshot:

```
xmin = 100
xmax = 108
in progress = 100, 103, 105
```

Assuming ordinary committed top-level transaction IDs and excluding the reader's own writes:

| Creating transaction | Visibility reasoning                                                          |
| -------------------- | ----------------------------------------------------------------------------- |
| 98                   | Before the active horizon; potentially visible if committed                   |
| 101                  | Below xmax and absent from in-progress list; potentially visible if committed |
| 103                  | Active at snapshot creation; invisible                                        |
| 105                  | Active at snapshot creation; invisible                                        |
| 107                  | Below xmax and absent from active list; potentially visible if committed      |
| 109                  | At or beyond the snapshot's upper boundary; invisible                         |

A visible creating transaction is only part of the test. Any applicable deleting/updating transaction must also be considered.

PostgreSQL provides snapshot-inspection functions, but the full tuple visibility algorithm includes transaction status, tuple flags, command IDs, subtransactions and transaction-ID handling.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.postgresql.org\&sz=32)

PostgreSQL



## **19.5 READ COMMITTED snapshots**

```
BEGIN ISOLATION LEVEL READ COMMITTED;

SELECT balance
FROM accounts
WHERE account_id = 101;

-- Another transaction can commit here.

SELECT balance
FROM accounts
WHERE account_id = 101;

COMMIT;
```

The two statements can observe different committed database states.

## **19.6 REPEATABLE READ snapshots**

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT balance
FROM accounts
WHERE account_id = 101;

-- Another transaction can commit here.

SELECT balance
FROM accounts
WHERE account_id = 101;

COMMIT;
```

The ordinary reads use the transaction's stable snapshot, subject to visibility of the transaction's own modifications.

A conflicting attempt to modify a record changed since that snapshot may result in SQLSTATE `40001`.

## **19.7 HOT updates**

HOT stands for Heap-Only Tuple.

An applicable update can avoid creating new ordinary index entries when its conditions are satisfied, including restrictions related to changed indexed attributes and available space on the heap page.

Conceptually:

```
B-tree index entry
        |
        v
Heap tuple V1
        |
       HOT link
        |
        v
Heap tuple V2
```

This can reduce index write amplification.

But obsolete tuple versions still need cleanup when they are no longer required.

Inspect:

```
SELECT
    relname,
    n_tup_upd,
    n_tup_hot_upd,
    n_dead_tup,
    last_autovacuum

FROM pg_stat_user_tables

WHERE relname = 'accounts';
```

A low HOT update ratio is not automatically a defect. It depends on which columns change, indexes and physical page conditions.

## **19.8 Vacuum and long-running transactions**

```
SELECT
    pid,
    state,
    xact_start,
    backend_xmin,

    clock_timestamp() - xact_start
        AS transaction_age,

    wait_event_type,
    wait_event,

    query

FROM pg_stat_activity

WHERE xact_start IS NOT NULL

ORDER BY xact_start;
```

Investigate particularly:

```
idle in transaction
Old backend_xmin
Long-running reports
Long-lived replication-related horizons
```

An old visibility horizon can prevent removal of obsolete tuple versions.

Consequences can include:

- Heap and index growth.
- More buffer accesses.
- Reduced visibility-map coverage.
- More heap fetches during index-only scans.
- Increased vacuum work.

This connects directly with Lessons 03, 11, 13 and 14.

# **20. PostgreSQL Serializable Snapshot Isolation (SSI)**

SSI is one of the most important differences between PostgreSQL and traditional lock-based serializable implementations.

## **20.1 Snapshot isolation plus dependency tracking**

Ordinary snapshot isolation provides a stable view, but can permit write skew.

PostgreSQL SERIALIZABLE adds dependency tracking that can detect potentially nonserializable executions and abort an involved transaction.

```
BEGIN ISOLATION LEVEL SERIALIZABLE;

-- Read business invariant.
-- Modify related state.

COMMIT;
```

The application must be prepared to retry serialization failures.

## **20.2 Serialization dependencies**

Three important dependency categories are:

| Dependency | Meaning                                                                                   |
| ---------- | ----------------------------------------------------------------------------------------- |
| wr         | One transaction writes a version another transaction reads                                |
| ww         | One transaction writes a version subsequently overwritten by another                      |
| rw         | One transaction reads a version or predicate subsequently affected by a concurrent writer |

The rw anti-dependency is especially important in SSI.

## **20.3 Dangerous structure**

SSI investigates patterns of rw anti-dependencies that can participate in serialization cycles.

PostgreSQL does not need to wait for a complete harmful history to commit.

It can reject a transaction conservatively when the relevant dependency conditions indicate a risk of nonserializable execution.

That means some transactions may be aborted even when a less conservative theoretical analysis could have allowed them.

## **20.4 SIREAD predicate tracking**

PostgreSQL uses predicate-locking information commonly exposed as `SIReadLock`.

Unlike conventional conflicting shared locks, these structures primarily track read dependencies for serializable analysis.

They do not ordinarily block writers.

Inspect:

```
SELECT
    pid,
    locktype,
    mode,
    relation::regclass,
    page,
    tuple,
    granted

FROM pg_locks

WHERE mode = 'SIReadLock';
```

Protection may be tracked at tuple, page or relation granularity.

The granularity can depend on execution plans and predicate-lock memory limits.

Broader tracking can lead to more conservative conflict detection.

## **20.5 SSI write-skew result**

For the two-approver example:

```
T1 reads A and B.
T2 reads A and B.
T1 updates A.
T2 updates B.
```

Under PostgreSQL REPEATABLE READ, both may commit.

Under PostgreSQL SERIALIZABLE, the incompatible combined result cannot be allowed to commit successfully; an involved transaction may receive a serialization failure.

The application should retry from the beginning and reevaluate the invariant.

## **20.6 Read-only deferrable serializable transactions**

For suitable long-running reports:

```
BEGIN TRANSACTION

ISOLATION LEVEL SERIALIZABLE

READ ONLY

DEFERRABLE;

SELECT
    account_id,
    SUM(signed_amount)

FROM ledger_entries

GROUP BY account_id;

COMMIT;
```

PostgreSQL can wait to obtain a suitable safe snapshot, reducing subsequent serializable dependency-tracking concerns for that read-only transaction.

This can be useful for reporting workloads that prefer a startup delay over a later serialization failure.

It is not a guarantee of zero waits, zero resource consumption or an immediately available snapshot.

# **21. MySQL InnoDB MVCC internals**

## **21.1 Current record and undo history**

InnoDB stores current row data in the clustered index and maintains applicable undo information used for rollback and consistent reads.

Its internal record metadata includes:

| Field       | Size    | Purpose                                                          |
| ----------- | ------- | ---------------------------------------------------------------- |
| DB_TRX_ID   | 6 bytes | Transaction identity associated with modification                |
| DB_ROLL_PTR | 7 bytes | Reference to applicable undo information                         |
| DB_ROW_ID   | 6 bytes | Internal row identifier where InnoDB generates its clustered key |

These are internal storage fields, not ordinary SQL-accessible application columns.

InnoDB can reconstruct an older record version by applying undo information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **21.2 Undo version-chain architecture**

Unlike the PostgreSQL heap-tuple illustration, the undo chain represents information from which previous versions can be reconstructed.

## **21.3 InnoDB read views**

A read view maintains transaction-visibility boundaries and information about transactions active at its creation.

A simplified visibility model:

```
Read view established
        |
Inspect current record transaction identity
        |
Is current version visible?
      /   \
    Yes    No
     |      |
  Return   Reconstruct older version from undo
                 |
          Repeat visibility check
```

The reading transaction can also observe its own applicable writes.

## **21.4 READ COMMITTED versus REPEATABLE READ**

| Isolation                                | Consistent-read snapshot behavior                                             |
| ---------------------------------------- | ----------------------------------------------------------------------------- |
| READ COMMITTED                           | A fresh read view for each ordinary consistent read                           |
| REPEATABLE READ                          | First ordinary consistent read establishes the reusable transaction read view |
| REPEATABLE READ with consistent snapshot | Applicable snapshot can be established explicitly at transaction start        |

Example:

```
SET SESSION TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

START TRANSACTION WITH CONSISTENT SNAPSHOT;

SELECT balance
FROM accounts
WHERE account_id = 101;

COMMIT;
```

## **21.5 Consistent read versus current locking read**

This is essential.

An ordinary SELECT:

```
SELECT balance
FROM accounts
WHERE account_id = 101;
```

Can read an older visible version.

A locking read:

```
SELECT balance
FROM accounts
WHERE account_id = 101
FOR UPDATE;
```

Coordinates access to applicable current record state.

Similarly, UPDATE and DELETE use modification-specific visibility and locking rules rather than simply operating on the old ordinary-read snapshot.

Consequently, mixing ordinary consistent reads with locking reads can expose different versions within the same InnoDB REPEATABLE READ transaction.

Do not assume its semantics are identical to PostgreSQL REPEATABLE READ.

## **21.6 Undo retention and purge**

Inspect transactions:

```
SELECT
    trx_id,
    trx_state,
    trx_started,
    trx_mysql_thread_id,
    trx_rows_locked,
    trx_rows_modified,
    trx_isolation_level,
    trx_query

FROM information_schema.INNODB_TRX

ORDER BY trx_started;
```

Also:

```
SHOW ENGINE INNODB STATUS;
```

Investigate the history-list length and long-running transactions.

History-list length is an internal backlog indicator, not a direct count of retained row versions or bytes.

A large retained undo history can introduce additional storage and traversal costs.

# **22. InnoDB record, gap and next-key locks**

InnoDB locking is closely connected to index structure.

## **22.1 Record locks**

A record lock protects an index record.

```
SELECT *

FROM accounts

WHERE account_id = 101

FOR UPDATE;
```

If `account_id` is a unique indexed key and the query performs a complete unique-key search that finds the row, InnoDB can generally protect the specific record without locking the preceding gap.

## **22.2 Gap locks**

A gap lock protects an interval between index records against applicable insertion.

Suppose an index contains:

```
10, 20, 30
```

The gap between 10 and 20 can be protected independently of the records themselves.

A gap lock is primarily inhibitive: its important purpose is preventing insertions into the protected interval.

Gap locks do not behave exactly like ordinary mutually exclusive record locks.

## **22.3 Next-key locks**

A next-key lock combines:

```
An index-record lock
+
The gap preceding that index record
```

For index values 10, 20 and 30, conceptual next-key intervals include:

\\[ (-\infty,10] \\]

\\[ (10,20] \\]

\\[ (20,30] \\]

\\[ (30,+\infty) \\]

The final interval involves applicable supremum representation.

## **22.4 Interactive range-lock demonstration**

### **InnoDB index-range lock model**

RecordGapNext-key

Proposed new index key

**15**

Insertion conflicts with the modeled protected interval

Only the selected lock is modeled. Actual insertion eligibility also depends on uniqueness, other locks, isolation level and the complete access path.

## **22.5 Insert-intention locks**

When transactions insert into a gap, InnoDB can use insert-intention locking.

Suppose:

```
Existing keys: 10 and 20
T1 inserts 12
T2 inserts 17
```

Different insertions into the same gap do not necessarily need to block each other.

However, an applicable conflicting gap or next-key lock can prevent the insertion.

## **22.6 Isolation-level interaction**

Under InnoDB REPEATABLE READ, locking range scans can use next-key locking to protect relevant intervals.

Under READ COMMITTED, gap locking is generally reduced, while applicable foreign-key and duplicate-key checks can still require gap-related locking.

Exact lock behavior also depends on whether a search uses a complete unique-key equality, a nonunique index, a partial composite key or a broader range.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **22.7 Inspect InnoDB locks**

```
SELECT
    ENGINE_TRANSACTION_ID,
    THREAD_ID,
    OBJECT_SCHEMA,
    OBJECT_NAME,
    INDEX_NAME,
    LOCK_TYPE,
    LOCK_MODE,
    LOCK_STATUS,
    LOCK_DATA

FROM performance_schema.data_locks;
```

Inspect waiting relationships:

```
SELECT *

FROM performance_schema.data_lock_waits;
```

A joined diagnostic:

```
SELECT
    r.ENGINE_TRANSACTION_ID AS waiting_trx,

    b.ENGINE_TRANSACTION_ID AS blocking_trx,

    r.OBJECT_NAME,
    r.INDEX_NAME,

    r.LOCK_MODE AS requested_mode,

    b.LOCK_MODE AS blocking_mode,

    r.LOCK_DATA

FROM performance_schema.data_lock_waits w

JOIN performance_schema.data_locks r

    ON r.ENGINE = w.ENGINE

   AND r.ENGINE_LOCK_ID =
       w.REQUESTING_ENGINE_LOCK_ID

JOIN performance_schema.data_locks b

    ON b.ENGINE = w.ENGINE

   AND b.ENGINE_LOCK_ID =
       w.BLOCKING_ENGINE_LOCK_ID;
```

This connects the logical transaction conflict to the actual index and lock resources.

# **23. Optimistic versus pessimistic concurrency**

## **23.1 Pessimistic concurrency control**

The pessimistic approach obtains protection before completing a business decision that must not become stale.

\#chatgpt-mermaid-\_r_afb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_afb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_afb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_afb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_afb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_afb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_afb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_afb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_afb\_ p{margin:0;}#chatgpt-mermaid-\_r_afb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_afb\_ .label text,#chatgpt-mermaid-\_r_afb\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ .node rect,#chatgpt-mermaid-\_r_afb\_ .node circle,#chatgpt-mermaid-\_r_afb\_ .node ellipse,#chatgpt-mermaid-\_r_afb\_ .node polygon,#chatgpt-mermaid-\_r_afb\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .rough-node .label text,#chatgpt-mermaid-\_r_afb\_ .node .label text,#chatgpt-mermaid-\_r_afb\_ .image-shape .label,#chatgpt-mermaid-\_r_afb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_afb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .rough-node .label,#chatgpt-mermaid-\_r_afb\_ .node .label,#chatgpt-mermaid-\_r_afb\_ .image-shape .label,#chatgpt-mermaid-\_r_afb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_afb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_afb\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afb\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afb\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_afb\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_afb\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afb\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_afb\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_afb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_afb\_ .icon-shape,#chatgpt-mermaid-\_r_afb\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_afb\_ .icon-shape p,#chatgpt-mermaid-\_r_afb\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_afb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_afb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_afb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_afb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_afb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_afb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_afb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_afb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_afb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_afb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_afb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .node rect,#chatgpt-mermaid-\_r_afb\_ .node circle,#chatgpt-mermaid-\_r_afb\_ .node ellipse,#chatgpt-mermaid-\_r_afb\_ .node polygon,#chatgpt-mermaid-\_r_afb\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_afb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_afb\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_afb\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_afb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin transactionAcquire required locksRead protected stateValidate business rulePerform changesCommit and releaseprotection

SQL Server:

```
BEGIN TRANSACTION;

SELECT balance

FROM dbo.accounts WITH (UPDLOCK)

WHERE account_id = 101;

-- Validate and modify.

COMMIT;
```

PostgreSQL and MySQL:

```
BEGIN;

SELECT balance

FROM accounts

WHERE account_id = 101

FOR UPDATE;

-- Validate and modify.

COMMIT;
```

These examples assume the relevant account exists. Protecting missing-record predicates can require additional mechanisms.

## **23.2 Optimistic concurrency control**

The optimistic approach reads data without retaining long-lived exclusive protection and validates that relevant state has not changed before applying the modification.

\#chatgpt-mermaid-\_r_afm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_afm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_afm\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_afm\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_afm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_afm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_afm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_afm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_afm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afm\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_afm\_ p{margin:0;}#chatgpt-mermaid-\_r_afm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_afm\_ .label text,#chatgpt-mermaid-\_r_afm\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ .node rect,#chatgpt-mermaid-\_r_afm\_ .node circle,#chatgpt-mermaid-\_r_afm\_ .node ellipse,#chatgpt-mermaid-\_r_afm\_ .node polygon,#chatgpt-mermaid-\_r_afm\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .rough-node .label text,#chatgpt-mermaid-\_r_afm\_ .node .label text,#chatgpt-mermaid-\_r_afm\_ .image-shape .label,#chatgpt-mermaid-\_r_afm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_afm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .rough-node .label,#chatgpt-mermaid-\_r_afm\_ .node .label,#chatgpt-mermaid-\_r_afm\_ .image-shape .label,#chatgpt-mermaid-\_r_afm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_afm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_afm\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afm\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afm\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_afm\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_afm\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afm\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_afm\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_afm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_afm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_afm\_ .icon-shape,#chatgpt-mermaid-\_r_afm\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_afm\_ .icon-shape p,#chatgpt-mermaid-\_r_afm\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_afm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_afm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_afm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_afm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_afm\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_afm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_afm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_afm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_afm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_afm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_afm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_afm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_afm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_afm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .node rect,#chatgpt-mermaid-\_r_afm\_ .node circle,#chatgpt-mermaid-\_r_afm\_ .node ellipse,#chatgpt-mermaid-\_r_afm\_ .node polygon,#chatgpt-mermaid-\_r_afm\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_afm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_afm\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_afm\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_afm\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_afm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read value and versionCalculate proposed changeConditional update withexpected versionVersion still matches?Commit successRefresh state or rejectconflictYesNo

## **23.3 Portable version-column implementation**

```
CREATE TABLE accounts
(
    account_id BIGINT PRIMARY KEY,

    balance DECIMAL(19,4) NOT NULL,

    version_no BIGINT NOT NULL DEFAULT 0
);
```

Read:

```
SELECT balance, version_no

FROM accounts

WHERE account_id = 101;
```

Suppose the returned state is:

```
Balance = 1,000
Version = 17
```

Conditional update:

```
UPDATE accounts

SET balance = 900,

    version_no = version_no + 1

WHERE account_id = 101
  AND version_no = 17;
```

If another transaction already changed the record and incremented its version, the condition fails.

No row is updated.

The application must then retry, merge the change where appropriate or report a conflict.

Every modification path must maintain the version column for this protocol to be reliable.

## **23.4 SQL Server rowversion**

SQL Server offers an automatically generated binary version marker:

```
CREATE TABLE dbo.account_profiles
(
    account_id BIGINT PRIMARY KEY,

    profile_name NVARCHAR(100),

    rv ROWVERSION
);
```

Read the original `rv` and bind it as a binary parameter:

```
UPDATE dbo.account_profiles

SET profile_name = @new_name

WHERE account_id = @account_id

  AND rv = @expected_rowversion;
```

`ROWVERSION` is not a date or timestamp of when the modification occurred.

It is a database-generated version marker.

## **23.5 Strategy comparison**

| Dimension                        | Optimistic                         | Pessimistic                                         |
| -------------------------------- | ---------------------------------- | --------------------------------------------------- |
| Low conflict probability         | Often economical                   | May hold unnecessary locks                          |
| High conflict probability        | Retries can become expensive       | May coordinate more efficiently                     |
| Human editing workflows          | Usually suitable                   | Avoid holding a transaction during user interaction |
| Short critical financial updates | Useful with atomic validation      | Useful when multiple records must be protected      |
| Cross-row invariants             | Requires broader validation        | Requires complete locking protocol                  |
| Conflict handling                | Detect and retry/reject            | Wait, timeout or deadlock handling                  |
| Transaction duration             | Can separate read and write phases | Must keep protected transaction short               |

Optimistic concurrency does not mean lock-free database writes.

The actual conditional UPDATE still requires transactional coordination.

# **24. Deadlocks and wait-for graphs**

## **24.1 Blocking versus deadlock**

Blocking is a normal coordination event:

```
T1 holds a resource.
T2 waits for that resource.
T1 completes.
T2 continues.
```

A deadlock contains a circular dependency.

```
T1 holds A and waits for B.
T2 holds B and waits for A.
```

Neither can proceed without intervention.

## **24.2 Deadlock diagram**

## **24.3 Cross-engine deadlock errors**

| Engine     | Error                                 |
| ---------- | ------------------------------------- |
| SQL Server | Error 1205                            |
| PostgreSQL | SQLSTATE `40P01`                      |
| MySQL      | Error 1213, commonly SQLSTATE `40001` |

Deadlocks are expected possibilities in concurrent transactional systems.

A reliable application must handle them.

## **24.4 Deadlock prevention through resource ordering**

Bad pattern:

```
Transfer A → B:
    Lock account A
    Lock account B

Transfer B → A:
    Lock account B
    Lock account A
```

Better:

```
For every transfer:
    Lock smaller account ID first
    Lock larger account ID second
```

Both directions acquire resources in the same canonical order.

This removes the specific circular dependency caused by opposing account-lock acquisition order.

Other resources, foreign keys, indexes and unrelated application paths can still create deadlocks.

## **24.5 SQL Server deadlock graph diagnostics**

SQL Server's `system_health` Extended Events session normally captures `xml_deadlock_report` events on applicable installed instances.

A laboratory query against its ring buffer:

```
WITH target_data AS
(
    SELECT CAST(t.target_data AS XML) AS x

    FROM sys.dm_xe_session_targets t

    JOIN sys.dm_xe_sessions s

        ON s.address =
           t.event_session_address

    WHERE s.name = 'system_health'

      AND t.target_name = 'ring_buffer'
)
SELECT
    e.event_data.query('.')
        AS deadlock_event

FROM target_data

CROSS APPLY x.nodes
(
    '//event[@name="xml_deadlock_report"]'
) AS e(event_data);
```

The event-file target may retain additional history beyond what remains in the ring buffer.

A deadlock graph typically helps identify:

```
Victim process
Participating sessions
Held lock resources
Requested lock modes
Execution stacks
SQL statements
Indexes and objects
```

Do not diagnose deadlocks solely from the SQL statement selected as the victim. The other participants and prior statements matter.

## **24.6 PostgreSQL blocking diagnostics**

```
SELECT
    a.pid,
    a.state,

    a.wait_event_type,
    a.wait_event,

    pg_blocking_pids(a.pid)
        AS blocking_pids,

    a.query

FROM pg_stat_activity a

WHERE cardinality(
          pg_blocking_pids(a.pid)
      ) > 0;
```

Useful configuration and logging considerations include:

```
deadlock_timeout
log_lock_waits
Server error logs
```

`deadlock_timeout` controls when PostgreSQL performs applicable deadlock checking after a lock wait. It is not a universal transaction cancellation timeout.

## **24.7 MySQL deadlock diagnostics**

```
SHOW ENGINE INNODB STATUS;
```

Inspect:

```
LATEST DETECTED DEADLOCK
```

For current waits, use `performance_schema.data_locks` and `data_lock_waits`.

The InnoDB deadlock guide also explains the optional logging of detected deadlocks and ways to minimize conflicting access patterns.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



## **24.8 Deadlock investigation workflow**

\#chatgpt-mermaid-\_r_ai4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ai4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ai4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ai4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ai4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ai4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ai4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ai4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ai4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ai4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ai4\_ p{margin:0;}#chatgpt-mermaid-\_r_ai4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ai4\_ .label text,#chatgpt-mermaid-\_r_ai4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ .node rect,#chatgpt-mermaid-\_r_ai4\_ .node circle,#chatgpt-mermaid-\_r_ai4\_ .node ellipse,#chatgpt-mermaid-\_r_ai4\_ .node polygon,#chatgpt-mermaid-\_r_ai4\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .rough-node .label text,#chatgpt-mermaid-\_r_ai4\_ .node .label text,#chatgpt-mermaid-\_r_ai4\_ .image-shape .label,#chatgpt-mermaid-\_r_ai4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ai4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .rough-node .label,#chatgpt-mermaid-\_r_ai4\_ .node .label,#chatgpt-mermaid-\_r_ai4\_ .image-shape .label,#chatgpt-mermaid-\_r_ai4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ai4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ai4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ai4\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_ai4\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ai4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ai4\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_ai4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ai4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ai4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ai4\_ .icon-shape,#chatgpt-mermaid-\_r_ai4\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_ai4\_ .icon-shape p,#chatgpt-mermaid-\_r_ai4\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_ai4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ai4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ai4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ai4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ai4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ai4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ai4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ai4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ai4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ai4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ai4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ai4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ai4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ai4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ai4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .node rect,#chatgpt-mermaid-\_r_ai4\_ .node circle,#chatgpt-mermaid-\_r_ai4\_ .node ellipse,#chatgpt-mermaid-\_r_ai4\_ .node polygon,#chatgpt-mermaid-\_r_ai4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ai4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ai4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ai4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ai4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ai4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Deadlock error observedCapture deadlock graph orreportIdentify all participatingtransactionsIdentify held and requestedresourcesInspect complete transactionstatement orderInspect execution plans andaccess pathsStandardize resource orderReduce unnecessary lockfootprint and durationImplement bounded retriesValidate under concurrentworkload

# **25. Transaction retries and ambiguous commits**

A transaction can fail for reasons that do not indicate invalid application input.

Examples include deadlocks, serialization conflicts and certain temporary infrastructure problems.

## **25.1 Retry classification**

| Engine     | Condition                                    | Typical identifier |
| ---------- | -------------------------------------------- | ------------------ |
| SQL Server | Deadlock victim                              | 1205               |
| SQL Server | Snapshot update conflict                     | 3960               |
| SQL Server | Lock timeout                                 | 1222               |
| PostgreSQL | Serialization failure                        | 40001              |
| PostgreSQL | Deadlock                                     | 40P01              |
| PostgreSQL | Lock not available / applicable lock timeout | 55P03              |
| MySQL      | Deadlock                                     | 1213               |
| MySQL      | Lock wait timeout                            | 1205               |

Notice that SQL Server and MySQL assign different meanings to error number 1205.

Retry classification must use the actual engine and driver error representation.

MySQL's ordinary lock-timeout behavior rolls back the waiting statement rather than automatically rolling back the entire transaction; the configured behavior can differ.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://dev.mysql.com\&sz=32)

MySQL Developer Zone



For a business operation that requires atomicity, explicitly roll back the transaction before replaying it when appropriate.

## **25.2 Retry the logical transaction**

Incorrect:

```
Read business state
Calculate decision
UPDATE fails with serialization error
Retry UPDATE using old decision
```

Correct:

```
Begin new transaction
Read current eligible state again
Reevaluate business rule
Perform modifications
Commit
```

The earlier decision may no longer be valid.

## **25.3 Bounded retry pattern**

Language-independent pseudocode:

```
def execute_transaction(operation, request_id):    max_attempts = 5    for attempt in range(max_attempts):        try:            with database.transaction() as tx:                result = operation(tx, request_id)            return result        except DatabaseError as error:            # This assumes the transaction context manager            # has completed the appropriate rollback.            if is_ambiguous_commit(error):                return resolve_request_outcome(request_id)            if not is_retryable_transaction_error(error):                raise            if attempt == max_attempts - 1:                raise            delay = min(0.5, 0.02 * 2 ** attempt)            sleep(random.uniform(0, delay))
```

This is conceptual application code. The transaction context manager, exception classification and outcome resolution must be implemented correctly for the actual database driver.

The backoff uses jitter to reduce synchronized retry bursts.

## **25.4 Why unlimited retries are dangerous**

Unlimited retries can produce:

```
Retry storms
Additional CPU demand
Long response times
Connection-pool exhaustion
Duplicate external side effects
Repeated transaction conflicts
```

Use a bounded attempt count or overall deadline, observability and explicit failure behavior.

## **25.5 Expected retry cost**

Suppose independent attempts each have failure probability \\(p\\).

With unlimited independent retries:

\\[ E[\text{attempts}]=\frac{1}{1-p} \\]

For a 20% failure probability:

\\[ E[\text{attempts}]=1.25 \\]

A five-attempt policy has approximate exhaustion probability:

\\[ P(\text{all fail})=p^5 \\]

At \\(p=0.2\\):

\\[ 0.2^5=0.00032 \\]

That is 0.032%.

### **Transaction retry-cost calculator**

Failure probability per attempt

**20%**

Maximum total attempts

**5**

Modeled duration per attempt

**15 ms**

Expected attempts

# **1.250**

Attempt exhaustion probability

# **0.0320%**

Expected execution component

# **18.74 ms**

Assumes independent failures with a constant probability. Real contention is often correlated. Excludes retry backoff, connection acquisition and other delays.

## **25.6 Ambiguous commit**

Consider:

```
Application sends COMMIT.
Database durably commits.
Network connection fails.
Application never receives the success response.
```

The application does not know whether the transaction committed.

Blindly repeating a financial transfer could debit the account twice.

A stable request identity and durable idempotency record allow the application to resolve the original operation's outcome before replaying it.

A single unsuccessful status lookup is not necessarily proof that a previous in-flight commit failed. Outcome resolution must account for the possibility that the original transaction is still being processed.

# **26. Idempotency**

Idempotency allows repeated submission of the same logical request without applying its business effect multiple times.

## **26.1 Payment request architecture**

Suppose a payment API receives:

```
{
  "merchant_id": 1001,
  "idempotency_key": "REQUEST-2026-00001",
  "amount": 250.00,
  "currency": "SGD"
}
```

The client might resend the request because of a timeout.

The second request should not create another independent payment.

## **26.2 Durable request registry**

```
CREATE TABLE payment_requests
(
    merchant_id BIGINT NOT NULL,

    idempotency_key VARCHAR(100) NOT NULL,

    request_fingerprint CHAR(64) NOT NULL,

    request_status VARCHAR(20) NOT NULL,

    payment_id BIGINT,

    response_payload VARCHAR(2000),

    PRIMARY KEY
    (
        merchant_id,
        idempotency_key
    )
);
```

The unique key establishes the identity of a logical request.

The fingerprint allows the application to detect reuse of the same idempotency key with a different business payload.

Generate fingerprints using a stable canonical representation of the relevant request fields.

## **26.3 Transactional request processing**

\#chatgpt-mermaid-\_r_ajj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ajj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ajj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ajj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ajj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ajj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ajj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ajj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ajj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ajj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ajj\_ p{margin:0;}#chatgpt-mermaid-\_r_ajj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ajj\_ .label text,#chatgpt-mermaid-\_r_ajj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ .node rect,#chatgpt-mermaid-\_r_ajj\_ .node circle,#chatgpt-mermaid-\_r_ajj\_ .node ellipse,#chatgpt-mermaid-\_r_ajj\_ .node polygon,#chatgpt-mermaid-\_r_ajj\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .rough-node .label text,#chatgpt-mermaid-\_r_ajj\_ .node .label text,#chatgpt-mermaid-\_r_ajj\_ .image-shape .label,#chatgpt-mermaid-\_r_ajj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ajj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .rough-node .label,#chatgpt-mermaid-\_r_ajj\_ .node .label,#chatgpt-mermaid-\_r_ajj\_ .image-shape .label,#chatgpt-mermaid-\_r_ajj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ajj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ajj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ajj\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_ajj\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ajj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ajj\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_ajj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ajj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ajj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ajj\_ .icon-shape,#chatgpt-mermaid-\_r_ajj\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_ajj\_ .icon-shape p,#chatgpt-mermaid-\_r_ajj\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_ajj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ajj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_ajj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ajj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ajj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ajj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ajj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ajj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ajj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ajj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ajj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ajj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ajj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ajj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ajj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .node rect,#chatgpt-mermaid-\_r_ajj\_ .node circle,#chatgpt-mermaid-\_r_ajj\_ .node ellipse,#chatgpt-mermaid-\_r_ajj\_ .node polygon,#chatgpt-mermaid-\_r_ajj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ajj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ajj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ajj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ajj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ajj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive request with stablekeyBegin database transactionClaim unique request identityNew request?Validate and apply businesschangesRecord final resultCommitResolve existing requestCompare request fingerprintSame logical request?Return recorded outcomeReject conflicting key reuseYesExistingYesNo

The claim and the business modifications must be coordinated through a correct transaction protocol.

If a separately committed pending claim is used, the design additionally needs ownership, leases, abandoned-request recovery and status-transition rules.

## **26.4 Engine-specific duplicate handling**

### **PostgreSQL**

```
INSERT INTO payment_requests
(
    merchant_id,
    idempotency_key,
    request_fingerprint,
    request_status
)
VALUES
(
    $1,
    $2,
    $3,
    'processing'
)

ON CONFLICT
(
    merchant_id,
    idempotency_key
)

DO NOTHING

RETURNING merchant_id, idempotency_key;
```

If no row is returned, resolve the existing request using the appropriate snapshot and concurrency protocol.

### **SQL Server**

Use an enforced unique constraint or unique index, a transactional claim strategy and appropriate handling of duplicate-key errors.

Common duplicate-key errors include 2601 and 2627.

If the error leaves the transaction uncommittable, roll back before resolving the existing request through a suitable new transaction.

### **MySQL**

Use an enforced unique key and explicit duplicate-key handling.

Do not indiscriminately use `INSERT IGNORE`, because it can suppress or downgrade conditions other than the intended duplicate-key conflict.

Also avoid accidentally overwriting the existing request fingerprint or recorded result through an upsert.

## **26.5 Idempotency versus uniqueness**

A unique key is necessary for many idempotency implementations, but it is not a complete solution.

The system must also establish:

| Requirement                 | Reason                                         |
| --------------------------- | ---------------------------------------------- |
| Stable request key          | Recognize retries                              |
| Request fingerprint         | Prevent conflicting payload reuse              |
| Atomic business effect      | Prevent duplicate or partial work              |
| Durable outcome             | Resolve ambiguous commits                      |
| Concurrency policy          | Coordinate simultaneous submissions            |
| Retention policy            | Preserve protection over the retry horizon     |
| External-side-effect policy | Prevent duplicate gateway or messaging actions |

# **27. Transactional outbox**

The transactional outbox pattern addresses reliable coordination between database changes and asynchronous event publication.

## **27.1 The dual-write problem**

Suppose a payment application performs:

```
1. Commit payment to database.
2. Publish PaymentCompleted event to message broker.
```

If the application crashes after step 1 but before step 2:

```
Payment exists.
Event does not.
```

Reversing the order creates the opposite problem:

```
Event exists.
Payment transaction may fail.
```

A normal local database transaction does not automatically make an external broker publish atomic with the database commit.

## **27.2 Outbox architecture**

## **27.3 Simplified outbox schema**

```
CREATE TABLE outbox_events
(
    event_id VARCHAR(64) PRIMARY KEY,

    aggregate_id BIGINT NOT NULL,

    event_type VARCHAR(100) NOT NULL,

    payload VARCHAR(4000) NOT NULL,

    created_at TIMESTAMP NOT NULL,

    published_at TIMESTAMP,

    attempt_count INT NOT NULL DEFAULT 0
);
```

For SQL Server, replace the timestamp columns with `DATETIME2`.

SQL Server's `TIMESTAMP` type has rowversion semantics, not date/time semantics.

Production schemas may use native JSON types, UUIDs, sequence numbers, claim tokens and lease-expiration timestamps.

## **27.4 Atomic business modification and event creation**

```
BEGIN;

UPDATE payments

SET payment_status = 'completed'

WHERE payment_id = 1001

  AND payment_status = 'processing';
```

The application must first verify that the expected transition succeeded.

Then:

```
INSERT INTO outbox_events
(
    event_id,
    aggregate_id,
    event_type,
    payload,
    created_at
)
VALUES
(
    'EVENT-1001-COMPLETED',
    1001,
    'PaymentCompleted',
    '{"payment_id":1001}',
    CURRENT_TIMESTAMP
);

COMMIT;
```

The business modification and outbox insertion now share one transaction.

If either fails, roll back both.

## **27.5 Concurrent publisher coordination**

PostgreSQL and MySQL support applicable work-selection queries using:

```
SELECT event_id, payload

FROM outbox_events

WHERE published_at IS NULL

ORDER BY created_at, event_id

LIMIT 100

FOR UPDATE SKIP LOCKED;
```

SQL Server supports queue-processing patterns using appropriate locking hints and atomic claim operations.

For production, a worker will often claim records using a lease and commit the claim before performing potentially slow external network operations.

Otherwise, external network delays can extend the database transaction and lock duration.

## **27.6 Delivery semantics**

The outbox pattern does not inherently guarantee exactly-once external publication.

Consider:

```
Relay publishes event.
Broker acknowledges event.
Relay crashes before setting published_at.
Relay restarts and publishes again.
```

Consumers may receive duplicates.

Use a stable event ID and idempotent consumer processing.

A consumer inbox table might contain:

```
CREATE TABLE processed_events
(
    consumer_name VARCHAR(100) NOT NULL,

    event_id VARCHAR(64) NOT NULL,

    processed_at TIMESTAMP NOT NULL,

    PRIMARY KEY(consumer_name, event_id)
);
```

The consumer's inbox claim and its local transactional business effect should be committed together when both reside in the same transactional database.

## **27.7 Outbox production considerations**

| Concern              | Design responsibility                                       |
| -------------------- | ----------------------------------------------------------- |
| Duplicate delivery   | Idempotent consumers                                        |
| Failed publication   | Bounded retry and recovery                                  |
| Abandoned claims     | Lease expiry and safe reclaim                               |
| Event ordering       | Explicit aggregate sequence/order policy                    |
| Large backlog        | Indexed access and capacity monitoring                      |
| Retention            | Archive or delete according to policy                       |
| Poison events        | Dead-letter and remediation                                 |
| External API effects | Destination-specific idempotency and outcome reconciliation |

# **28. Financial transfers and ledger correctness**

Now we combine the lesson's transaction mechanisms into a simplified banking example.

## **28.1 Reference financial data model**

## **28.2 Required invariants**

For the simplified same-currency transfer model:

| Invariant                               | Protection mechanism                            |
| --------------------------------------- | ----------------------------------------------- |
| Positive transfer amount                | Input validation and constraint                 |
| Different source/destination accounts   | Validation                                      |
| Both accounts exist                     | Key lookup and referential integrity            |
| Compatible currency                     | Transactional validation                        |
| No unauthorized overdraft               | Atomic conditional debit and balance constraint |
| Debit and credit commit together        | Transaction                                     |
| No duplicate transfer                   | Unique request identity                         |
| Journal entries balance                 | Posting logic and validation                    |
| Recorded balances match ledger state    | Reconciliation                                  |
| Event corresponds to committed transfer | Transactional outbox                            |

These are business rules, not merely SQL performance settings.

## **28.3 Portable laboratory schema**

```
CREATE TABLE lab_accounts
(
    account_id BIGINT PRIMARY KEY,

    currency_code CHAR(3) NOT NULL,

    balance DECIMAL(19,4) NOT NULL,

    version_no BIGINT NOT NULL DEFAULT 0,

    CHECK (balance >= 0)
);
```

```
CREATE TABLE lab_transfers
(
    transfer_id BIGINT PRIMARY KEY,

    source_account BIGINT NOT NULL,

    destination_account BIGINT NOT NULL,

    amount DECIMAL(19,4) NOT NULL,

    currency_code CHAR(3) NOT NULL,

    CHECK (amount > 0),

    CHECK (source_account <> destination_account),

    FOREIGN KEY(source_account)
        REFERENCES lab_accounts(account_id),

    FOREIGN KEY(destination_account)
        REFERENCES lab_accounts(account_id)
);
```

```
CREATE TABLE lab_ledger
(
    transfer_id BIGINT NOT NULL,

    line_no INT NOT NULL,

    account_id BIGINT NOT NULL,

    currency_code CHAR(3) NOT NULL,

    signed_amount DECIMAL(19,4) NOT NULL,

    PRIMARY KEY(transfer_id, line_no),

    FOREIGN KEY(transfer_id)
        REFERENCES lab_transfers(transfer_id),

    FOREIGN KEY(account_id)
        REFERENCES lab_accounts(account_id)
);
```

Initialize:

```
INSERT INTO lab_accounts
(
    account_id,
    currency_code,
    balance
)
VALUES
    (101, 'SGD', 1000.00),
    (202, 'SGD', 500.00);
```

The initial account balances form opening state in this laboratory. A production accounting system would ordinarily account for opening balances through its authoritative ledger and posting rules.

## **28.4 SQL Server complete transfer procedure**

The following procedure demonstrates canonical locking, atomic debit, ledger posting and error handling.

It assumes ownership of the transaction and is intended for the laboratory schema.

```
CREATE OR ALTER PROCEDURE dbo.lab_transfer_funds

    @transfer_id BIGINT,

    @source BIGINT,

    @destination BIGINT,

    @amount DECIMAL(19,4)

AS
BEGIN

    SET NOCOUNT ON;
    SET XACT_ABORT ON;

    IF @transfer_id IS NULL
       OR @source IS NULL
       OR @destination IS NULL
       OR @amount IS NULL
       OR @amount <= 0
       OR @source = @destination
    BEGIN
        THROW 50001, 'Invalid transfer request.', 1;
    END;

    DECLARE @first BIGINT =
        CASE
            WHEN @source < @destination
            THEN @source
            ELSE @destination
        END;

    DECLARE @second BIGINT =
        CASE
            WHEN @source < @destination
            THEN @destination
            ELSE @source
        END;

    DECLARE @first_currency CHAR(3);
    DECLARE @second_currency CHAR(3);

    BEGIN TRY

        BEGIN TRANSACTION;

        -- Acquire account locks in canonical order.

        SELECT
            @first_currency = currency_code

        FROM dbo.lab_accounts
        WITH (UPDLOCK, HOLDLOCK)

        WHERE account_id = @first;

        IF @first_currency IS NULL
            THROW 50002, 'Account not found.', 1;

        SELECT
            @second_currency = currency_code

        FROM dbo.lab_accounts
        WITH (UPDLOCK, HOLDLOCK)

        WHERE account_id = @second;

        IF @second_currency IS NULL
            THROW 50002, 'Account not found.', 1;

        IF @first_currency <> @second_currency
            THROW 50003, 'Currency mismatch.', 1;

        -- Unique transfer ID prevents duplicate posting.

        INSERT INTO dbo.lab_transfers
        (
            transfer_id,
            source_account,
            destination_account,
            amount,
            currency_code
        )
        VALUES
        (
            @transfer_id,
            @source,
            @destination,
            @amount,
            @first_currency
        );

        -- Atomic sufficient-funds validation.

        UPDATE dbo.lab_accounts

        SET balance = balance - @amount,

            version_no = version_no + 1

        WHERE account_id = @source

          AND balance >= @amount;

        IF @@ROWCOUNT <> 1
            THROW 50004, 'Insufficient funds.', 1;

        -- Credit destination.

        UPDATE dbo.lab_accounts

        SET balance = balance + @amount,

            version_no = version_no + 1

        WHERE account_id = @destination;

        IF @@ROWCOUNT <> 1
            THROW 50005, 'Destination update failed.', 1;

        -- Balanced ledger movement.

        INSERT INTO dbo.lab_ledger
        (
            transfer_id,
            line_no,
            account_id,
            currency_code,
            signed_amount
        )
        VALUES
        (
            @transfer_id,
            1,
            @source,
            @first_currency,
            -@amount
        ),
        (
            @transfer_id,
            2,
            @destination,
            @first_currency,
            @amount
        );

        COMMIT TRANSACTION;

    END TRY

    BEGIN CATCH

        IF XACT_STATE() <> 0
            ROLLBACK TRANSACTION;

        THROW;

    END CATCH;

END;
```

Execute:

```
EXEC dbo.lab_transfer_funds

    @transfer_id = 5001,

    @source = 101,

    @destination = 202,

    @amount = 200;
```

Expected:

| Account | Opening balance | Movement | Closing balance |
| ------- | --------------- | -------- | --------------- |
| 101     | 1,000           | -200     | 800             |
| 202     | 500             | +200     | 700             |
| Total   | 1,500           | 0        | 1,500           |

Repeating transfer ID 5001 fails the unique-key constraint and rolls back the duplicate operation.

This procedure prevents duplicate posting, but it does not yet return an existing successful result for a repeated request. That requires the request-resolution mechanism from Section 26.

## **28.5 PostgreSQL transfer implementation**

A PL/pgSQL function can implement the business operations within the caller's transaction.

```
CREATE OR REPLACE FUNCTION lab_transfer_funds
(
    p_transfer_id BIGINT,

    p_source BIGINT,

    p_destination BIGINT,

    p_amount NUMERIC(19,4)
)
RETURNS VOID

LANGUAGE plpgsql

AS $$
DECLARE

    v_first BIGINT;

    v_second BIGINT;

    v_first_currency CHAR(3);

    v_second_currency CHAR(3);

BEGIN

    IF p_transfer_id IS NULL

       OR p_source IS NULL

       OR p_destination IS NULL

       OR p_amount IS NULL

       OR p_amount <= 0

       OR p_source = p_destination

    THEN
        RAISE EXCEPTION 'Invalid transfer request';
    END IF;

    v_first := LEAST(p_source, p_destination);

    v_second := GREATEST(p_source, p_destination);

    SELECT currency_code

    INTO STRICT v_first_currency

    FROM lab_accounts

    WHERE account_id = v_first

    FOR UPDATE;

    SELECT currency_code

    INTO STRICT v_second_currency

    FROM lab_accounts

    WHERE account_id = v_second

    FOR UPDATE;

    IF v_first_currency <> v_second_currency
    THEN
        RAISE EXCEPTION 'Currency mismatch';
    END IF;

    INSERT INTO lab_transfers
    (
        transfer_id,
        source_account,
        destination_account,
        amount,
        currency_code
    )
    VALUES
    (
        p_transfer_id,
        p_source,
        p_destination,
        p_amount,
        v_first_currency
    );

    UPDATE lab_accounts

    SET balance = balance - p_amount,

        version_no = version_no + 1

    WHERE account_id = p_source

      AND balance >= p_amount;

    IF NOT FOUND
    THEN
        RAISE EXCEPTION 'Insufficient funds';
    END IF;

    UPDATE lab_accounts

    SET balance = balance + p_amount,

        version_no = version_no + 1

    WHERE account_id = p_destination;

    IF NOT FOUND
    THEN
        RAISE EXCEPTION 'Destination update failed';
    END IF;

    INSERT INTO lab_ledger
    (
        transfer_id,
        line_no,
        account_id,
        currency_code,
        signed_amount
    )
    VALUES
        (
            p_transfer_id,
            1,
            p_source,
            v_first_currency,
            -p_amount
        ),
        (
            p_transfer_id,
            2,
            p_destination,
            v_first_currency,
            p_amount
        );

END;
$$;
```

Call:

```
BEGIN;

SELECT lab_transfer_funds
(
    5001,
    101,
    202,
    200.00
);

COMMIT;
```

A PostgreSQL function cannot independently commit this caller-owned transaction.

If the invocation raises an error inside the explicit transaction, the caller must handle the failed transaction state appropriately.

## **28.6 MySQL transfer implementation**

For the same schema using InnoDB:

```
DELIMITER //

CREATE PROCEDURE lab_transfer_funds
(
    IN p_transfer_id BIGINT,

    IN p_source BIGINT,

    IN p_destination BIGINT,

    IN p_amount DECIMAL(19,4)
)
BEGIN

    DECLARE v_first BIGINT;

    DECLARE v_second BIGINT;

    DECLARE v_first_currency CHAR(3);

    DECLARE v_second_currency CHAR(3);

    DECLARE EXIT HANDLER FOR SQLEXCEPTION
    BEGIN
        ROLLBACK;
        RESIGNAL;
    END;

    DECLARE EXIT HANDLER FOR NOT FOUND
    BEGIN
        ROLLBACK;

        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Account not found';
    END;

    START TRANSACTION;

    IF p_transfer_id IS NULL

       OR p_source IS NULL

       OR p_destination IS NULL

       OR p_amount IS NULL

       OR p_amount <= 0

       OR p_source = p_destination

    THEN

        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Invalid request';

    END IF;

    SET v_first = LEAST(p_source, p_destination);

    SET v_second = GREATEST(p_source, p_destination);

    SELECT currency_code

    INTO v_first_currency

    FROM lab_accounts

    WHERE account_id = v_first

    FOR UPDATE;

    SELECT currency_code

    INTO v_second_currency

    FROM lab_accounts

    WHERE account_id = v_second

    FOR UPDATE;

    IF v_first_currency <> v_second_currency
    THEN

        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Currency mismatch';

    END IF;

    INSERT INTO lab_transfers
    (
        transfer_id,
        source_account,
        destination_account,
        amount,
        currency_code
    )
    VALUES
    (
        p_transfer_id,
        p_source,
        p_destination,
        p_amount,
        v_first_currency
    );

    UPDATE lab_accounts

    SET balance = balance - p_amount,

        version_no = version_no + 1

    WHERE account_id = p_source

      AND balance >= p_amount;

    IF ROW_COUNT() <> 1
    THEN

        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Insufficient funds';

    END IF;

    UPDATE lab_accounts

    SET balance = balance + p_amount,

        version_no = version_no + 1

    WHERE account_id = p_destination;

    IF ROW_COUNT() <> 1
    THEN

        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Destination update failed';

    END IF;

    INSERT INTO lab_ledger
    (
        transfer_id,
        line_no,
        account_id,
        currency_code,
        signed_amount
    )
    VALUES
        (
            p_transfer_id,
            1,
            p_source,
            v_first_currency,
            -p_amount
        ),
        (
            p_transfer_id,
            2,
            p_destination,
            v_first_currency,
            p_amount
        );

    COMMIT;

END//

DELIMITER ;
```

Execute:

```
CALL lab_transfer_funds
(
    5001,
    101,
    202,
    200.00
);
```

This procedure owns its transaction. Invoke it without an existing caller-owned transaction because MySQL does not provide nested transactions through repeated `START TRANSACTION` statements.

## **28.7 Ledger balancing verification**

All three engines:

```
SELECT
    transfer_id,
    currency_code,

    COUNT(*) AS entry_count,

    SUM(signed_amount) AS imbalance

FROM lab_ledger

GROUP BY
    transfer_id,
    currency_code

HAVING SUM(signed_amount) <> 0

    OR COUNT(*) <> 2;
```

Expected result for the laboratory: no records.

This validates that existing two-entry transfers balance.

An additional LEFT JOIN from `lab_transfers` is needed to detect transfers with entirely missing ledger entries.

## **28.8 Reconcile balances with ledger movements**

```
WITH opening_balances AS
(
    SELECT
        101 AS account_id,

        CAST(1000 AS DECIMAL(19,4))
            AS opening_balance

    UNION ALL

    SELECT
        202,

        CAST(500 AS DECIMAL(19,4))
),
movements AS
(
    SELECT
        account_id,

        SUM(signed_amount)
            AS net_movement

    FROM lab_ledger

    GROUP BY account_id
)
SELECT
    a.account_id,

    a.balance AS stored_balance,

    o.opening_balance

      + COALESCE(m.net_movement, 0)

        AS reconstructed_balance

FROM lab_accounts a

JOIN opening_balances o
    ON o.account_id = a.account_id

LEFT JOIN movements m
    ON m.account_id = a.account_id;
```

A production implementation must establish whether the account balance or the ledger is authoritative and define how inconsistencies are corrected.

The examples here assume a simplified non-overdraft, same-currency transfer system. Real banking systems additionally require authorization, account-state validation, holds, settlement states, currency rules, immutable audit controls and regulatory requirements.

# **29. Execution plans and lock footprints**

This section connects transaction processing directly to our original course objective: reading execution plans and diagnosing database performance.

## **29.1 Why execution plans affect concurrency**

Consider:

```
UPDATE payments

SET payment_status = 'processing'

WHERE merchant_id = 1001

  AND payment_status = 'pending';
```

Suppose only 100 records qualify in a table containing 50 million payments.

Without a suitable index, the engine may examine a large portion of the table.

With a suitable composite index, it can navigate more directly to the relevant population.

**Before indexing**

Broad table/index scan

Evaluate millions of records

Find 100 qualifying rows

Perform modifications

Longer execution and potentially broader locking or predicate tracking.

**After indexing**

Targeted index access

Locate relevant key range

Find 100 qualifying rows

Perform modifications

Less examined data and potentially shorter contention duration.

Candidate:

```
CREATE INDEX ix_payments_merchant_status

ON payments
(
    merchant_id,
    payment_status
);
```

This index also adds write-maintenance work whenever the indexed status changes.

Evaluate both benefits and costs.

## **29.2 SQL Server execution-plan investigation**

Illustrative original plan:

```
Clustered Index Update
    |
Filter
    |
Clustered Index Scan
    Actual Number of Rows Read: 50,000,000
    Actual Rows: 100
```

Potential alternative:

```
Clustered Index Update
    |
Index Seek
    Actual Rows Read: 100
    Actual Rows: 100
```

A real plan may also contain:

```
Sort
Eager Table Spool
Index Update
Split
Collapse
Assert
```

These operators can support index maintenance, correctness requirements and protection against issues such as repeatedly updating records encountered through a changing access path.

The Halloween problem, for example, can occur when modifications change the access path used to discover the records being modified.

An applicable spool or other protection mechanism prevents incorrect repeated processing.

Do not remove such an operator merely because it appears expensive.

## **29.3 PostgreSQL execution plan and predicate locks**

```
BEGIN ISOLATION LEVEL SERIALIZABLE;

EXPLAIN
(
    ANALYZE,
    BUFFERS
)
SELECT *

FROM payments

WHERE merchant_id = 1001

  AND payment_status = 'pending';

SELECT
    locktype,
    mode,
    relation::regclass,
    page,
    tuple

FROM pg_locks

WHERE pid = pg_backend_pid()

  AND mode = 'SIReadLock';

ROLLBACK;
```

Compare a sequential scan with an appropriate indexed access strategy.

A sequential scan can require broad relation-level predicate tracking.

An index strategy may enable finer tracking, although actual granularity depends on multiple factors.

This can influence serialization-failure frequency without creating conventional blocking row-read locks.

## **29.4 MySQL execution plan and index locking**

Inspect:

```
EXPLAIN FORMAT=JSON

UPDATE payments

SET payment_status = 'processing'

WHERE merchant_id = 1001

  AND payment_status = 'pending';
```

Then execute the UPDATE within a controlled laboratory transaction.

In a separate session, inspect `performance_schema.data_locks`.

Without a suitable access path, InnoDB may encounter and protect substantially more index records and intervals, particularly under relevant REPEATABLE READ locking scans.

Do not infer exact lock counts from EXPLAIN estimates alone.

## **29.5 Index design for concurrency**

| Index-design decision                 | Concurrency consequence                                         |
| ------------------------------------- | --------------------------------------------------------------- |
| Narrow unique lookup                  | Smaller search and protection domain                            |
| Appropriate composite range           | Fewer unrelated candidates                                      |
| Missing relevant index                | Potentially broader scans and contention                        |
| Numerous secondary indexes            | Additional write-maintenance resources                          |
| Highly contended sequential insertion | Possible hot-page latch pressure                                |
| Foreign-key access indexes            | Can reduce work during applicable constraint-related operations |
| Status-prefix queue index             | Efficient work discovery, but status updates maintain the index |

Concurrency tuning and index tuning are not independent disciplines.

# **30. Throughput and contention calculations**

## **30.1 Transaction latency decomposition**

A useful conceptual model:

\\[ T\_{\text{transaction}} = T\_{\text{CPU}} + T\_{\text{I/O}} + T\_{\text{lock wait}} + T\_{\text{log flush}} + T\_{\text{application}} + T\_{\text{other}} \\]

Actual components can overlap.

For a simple illustrative transaction:

| Component         | Duration |
| ----------------- | -------- |
| CPU and execution | 3 ms     |
| Data I/O          | 2 ms     |
| Lock wait         | 15 ms    |
| Commit/log flush  | 2 ms     |
| Other/application | 8 ms     |
| Total             | 30 ms    |

The SQL statement might require only 3 ms of CPU, yet the transaction lasts 30 ms.

## **30.2 Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Where:

- \\(L\\) is the average number of transactions in the measured system.
- \\(\lambda\\) is average throughput.
- \\(W\\) is average time spent in that system.

Suppose:

```
Throughput: 2,000 transactions/second
Average transaction latency: 50 ms
```

Then:

\\[ L=2000\times0.05=100 \\]

Approximately 100 concurrent transactions on average.

If average transaction latency grows to 500 ms while throughput is unchanged:

\\[ L=2000\times0.5=1000 \\]

The system now has approximately 1,000 transactions in flight.

This can exhaust connection pools and increase resource pressure even without an increase in offered transaction rate.

## **30.3 Interactive throughput calculator**

### **Little's Law and connection capacity**

Transaction throughput

**2,000 TPS**

Average transaction duration

**50 ms**

Available transaction connections

**200**

Average in-flight transactions

# **100.0**

Idealized connection capacity

# **4000 TPS**

Modeled connection utilization

**50.0%**

Assumes a stable workload and one connection occupied per in-flight transaction. This is not a full database-capacity model.

## **30.4 Hot-row throughput limit**

Suppose every transaction updates the same merchant settlement-balance record.

The exclusive critical section lasts 10 ms.

Even with 64 CPU cores, the serialized portion has an idealized upper throughput bound:

\\[ TPS\_{\max}=\frac{1000}{10}=100 \\]

Reducing the critical section to 2 ms increases the idealized bound to:

\\[ TPS\_{\max}=\frac{1000}{2}=500 \\]

That is a fivefold potential improvement.

Adding more CPU does not directly remove the serialized resource dependency.

## **30.5 Queueing near saturation**

For an illustrative M/M/1 queue:

\\[ \rho=\lambda S \\]

\\[ W=\frac{S}{1-\rho} \\]

Where \\(S\\) is mean service time and \\(\rho\\) is utilization.

This model assumes Poisson arrivals, exponential service times, one service resource and a stable queue.

Suppose one hot resource has mean service time 10 ms and capacity 100 operations per second.

| Arrival rate | Utilization | Modeled mean response time |
| ------------ | ----------- | -------------------------- |
| 25/sec       | 25%         | 13.3 ms                    |
| 50/sec       | 50%         | 20 ms                      |
| 80/sec       | 80%         | 50 ms                      |
| 90/sec       | 90%         | 100 ms                     |
| 95/sec       | 95%         | 200 ms                     |
| 99/sec       | 99%         | 1,000 ms                   |

0 ms300 ms600 ms900 ms1.2K ms25507080909599

The important observation is that latency can rise dramatically as a serialized resource approaches saturation.

This is why high p99 latency can appear before the entire database reaches high average CPU utilization.

## **30.6 Interactive hot-resource model**

### **Serialized resource contention simulator**

Protected critical-section duration

**10 ms**

Requests to this resource per second

**80**

Idealized maximum throughput

# **100.0**

Operations/sec

Resource utilization

# **80.0%**

Modeled mean response time

# **50.0 ms**

M/M/1 teaching model for one serialized resource, not a database-specific lock scheduler simulation.

## **30.7 Version-retention capacity calculator**

### **MVCC retained-history capacity model**

Version-producing updates/sec

**20,000**

Assumed retained bytes/update

**160 B**

History retention duration

**30 minutes**

Generated version payload/sec

# **3.05 MiB**

Modeled retained versions

# **36.00M**

Retained version payload

# **5.36 GiB**

Assumes all generated history during the selected duration must be retained. Real SQL Server version stores, PostgreSQL tuples and InnoDB undo records have different storage and cleanup behavior.

# **31. Before-and-after production optimization**

The following cases are illustrative performance investigations, not measured production benchmarks.

## **31.1 Case A — Long transaction containing application work**

Original flow:

```
BEGIN
Lock account
Read balance
Call external payment gateway: 350 ms
Update account
COMMIT
```

Suppose the account remains protected for 400 ms.

Idealized hot-account capacity:

\\[ 1000/400=2.5\ TPS \\]

An improved architecture might move external coordination outside the short database critical section using a durable payment state machine, reservation and idempotent gateway operations.

```
Short transaction:
    Reserve required resources
    Record payment intent
    Record outbox event
    Commit

External processing:
    Execute gateway operation

Short transaction:
    Resolve gateway outcome
    Apply valid state transition
    Commit
```

If the protected critical section becomes 5 ms:

\\[ 1000/5=200\ TPS \\]

| Metric                                    | Before  | Illustrative after |
| ----------------------------------------- | ------- | ------------------ |
| Protected database duration               | 400 ms  | 5 ms               |
| Idealized serialized capacity             | 2.5 TPS | 200 TPS            |
| External network call under database lock | Yes     | No                 |

The external call has not become faster. Its latency no longer occupies the same database critical section.

This is an architectural transformation, not an equivalent change to transaction atomicity. The reservation, failure, timeout and compensation policies must be designed explicitly.

## **31.2 Case B — Missing index and excessive lock footprint**

Original:

```
UPDATE orders

SET status = 'processing'

WHERE merchant_id = 1001

  AND status = 'pending';
```

Assume this financial-order schema includes `merchant_id`.

Candidate index:

```
CREATE INDEX ix_orders_merchant_status

ON orders(merchant_id, status);
```

Illustrative comparison:

| Metric                | Before   | After |
| --------------------- | -------- | ----- |
| Examined records      | 10M      | 200   |
| Updated records       | 200      | 200   |
| Transaction duration  | 3,000 ms | 20 ms |
| Lock-related p95 wait | 800 ms   | 12 ms |

The reduction in examined records does not imply the same numerical reduction in lock count.

Lock acquisition must be measured separately.

## **31.3 Case C — SQL Server reader/writer blocking**

Original:

```
Long reporting reads
        |
Shared data locks
        |
Writers encounter incompatible locks
        |
LCK_M_* waits increase
```

Candidate investigation: RCSI for a workload whose correctness does not rely on traditional blocking reads.

Potential result:

```
Reporting reads committed versions
        |
Reduced reader/writer conflicts
        |
Additional version-store generation
        |
Monitor oldest snapshots and storage
```

Illustrative metrics:

| Metric                             | Locking RC | RCSI          |
| ---------------------------------- | ---------- | ------------- |
| Reader/writer lock wait per report | 2.5 s      | 20 ms         |
| Report latency                     | 3.2 s      | 720 ms        |
| Version-store demand               | Lower      | Higher        |
| Write/write conflicts              | Present    | Still present |

RCSI should not be treated as a cure for application race conditions or writer/writer contention.

## **31.4 Case D — PostgreSQL idle transaction prevents cleanup**

Original:

```
Application starts transaction.
Reads account data.
Connection remains idle in transaction for two hours.
```

Potential effect:

```
Old snapshot horizon
    ↓
Obsolete tuple retention
    ↓
Heap and index growth
    ↓
More I/O and vacuum pressure
```

Correction:

- Ensure transaction boundaries match actual business work.
- Configure an appropriate idle-in-transaction timeout where suitable.
- Repair connection-pool transaction cleanup.
- Monitor transaction age and visibility horizons.

Example session-level setting for a laboratory:

```
SET idle_in_transaction_session_timeout = '60s';
```

A production timeout policy requires careful coordination with legitimate workload requirements.

## **31.5 Case E — InnoDB range-lock contention**

Suppose a worker searches:

```
SELECT *

FROM payments

WHERE payment_status = 'pending'

  AND merchant_id = 1001

ORDER BY created_at

LIMIT 100

FOR UPDATE;
```

Without an appropriate index, it may traverse and lock a broader population than necessary.

Candidate:

```
CREATE INDEX ix_payments_claim

ON payments
(
    merchant_id,
    payment_status,
    created_at,
    payment_id
);
```

Consider applicable SKIP LOCKED processing when an intentionally inconsistent work-discovery view is acceptable.

For financial reporting that requires a complete consistent population, skipping locked records would be inappropriate.

## **31.6 Case F — Opposite-direction transfers**

Before:

```
T1 locks A then B.
T2 locks B then A.
```

After:

```
T1 locks smaller ID then larger ID.
T2 locks smaller ID then larger ID.
```

Illustrative workload:

| Metric                          | Before | After |
| ------------------------------- | ------ | ----- |
| Deadlocks per 10,000 operations | 300    | 5     |
| Retry CPU overhead              | High   | Lower |
| p99 latency                     | 450 ms | 65 ms |

Canonical ordering removes one important class of deadlock. It does not guarantee that every possible deadlock disappears.

## **31.7 Distinguish symptoms from root causes**

| Observed symptom                  | Investigate                                                |
| --------------------------------- | ---------------------------------------------------------- |
| High SQL Server LCK_M waits       | Blocking transactions and held resources                   |
| High WRITELOG waits               | Commit and log-flush path                                  |
| PostgreSQL old backend_xmin       | Snapshot retention and vacuum horizons                     |
| PostgreSQL 40001 errors           | Serializable or concurrent-update conflicts                |
| MySQL growing history-list length | Long read views and purge capacity                         |
| MySQL record/gap waits            | Index access and transaction isolation                     |
| High deadlock rate                | Resource acquisition order                                 |
| Low CPU but high latency          | Blocking and serialized resources                          |
| High CPU during contention        | Retrying, lock management or excessive execution work      |
| High transaction p99              | Tail waits, critical-section saturation and retry behavior |

# **32. Multi-session practical laboratories**

These laboratories are intended for direct experimentation.

**Use a disposable database and two independent database connections, Session A and Session B.** A third connection is helpful for monitoring.

Do not execute the session sequences as one combined SQL script. The interleaving is the experiment.

For MySQL, ensure that the tables use InnoDB. For SQL Server, use an ordinary disk-based rowstore table unless specifically experimenting with another storage mechanism.

## **32.1 Common laboratory setup**

```
CREATE TABLE lab_cc_accounts
(
    account_id INT PRIMARY KEY,

    balance DECIMAL(19,4) NOT NULL,

    version_no INT NOT NULL DEFAULT 0
);
```

```
INSERT INTO lab_cc_accounts
(
    account_id,
    balance
)
VALUES
    (1, 1000),
    (2, 500);
```

```
CREATE TABLE lab_cc_payments
(
    payment_id INT PRIMARY KEY,

    merchant_id INT NOT NULL,

    status VARCHAR(20) NOT NULL,

    amount DECIMAL(19,4) NOT NULL
);
```

```
INSERT INTO lab_cc_payments

VALUES
    (10, 1001, 'pending', 100),
    (20, 1001, 'pending', 200),
    (30, 1001, 'completed', 300),
    (40, 1002, 'pending', 400);
```

```
CREATE INDEX ix_lab_cc_merchant_status

ON lab_cc_payments
(
    merchant_id,
    status,
    payment_id
);
```

```
CREATE TABLE lab_cc_approvers
(
    approver_id INT PRIMARY KEY,
    active INT NOT NULL,

    CHECK (active IN (0, 1))
);
```

```
INSERT INTO lab_cc_approvers
VALUES (1, 1), (2, 1);
```

For the following laboratories, use this transaction-start syntax mapping:

| Engine     | Begin transaction    |
| ---------- | -------------------- |
| SQL Server | `BEGIN TRANSACTION;` |
| PostgreSQL | `BEGIN;`             |
| MySQL      | `START TRANSACTION;` |

`COMMIT;` and `ROLLBACK;` work across the three.

Reset data only after all participating transactions have ended.

## **Laboratory 01 — Atomicity and rollback**

In Session A:

```
BEGIN;
```

Use the engine-specific begin syntax.

```
UPDATE lab_cc_accounts

SET balance = balance - 200

WHERE account_id = 1;
```

Read from the same session:

```
SELECT *
FROM lab_cc_accounts;
```

Then:

```
ROLLBACK;
```

Expected committed state:

```
Account 1 = 1,000
Account 2 =   500
```

This demonstrates rollback of an unfinished transaction.

## **Laboratory 02 — Dirty read**

Reset balances.

Session A:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = 300

WHERE account_id = 1;

-- Leave transaction open.
```

Session B, SQL Server:

```
SET TRANSACTION ISOLATION LEVEL
    READ UNCOMMITTED;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

MySQL:

```
SET SESSION TRANSACTION ISOLATION LEVEL
    READ UNCOMMITTED;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

PostgreSQL:

```
BEGIN ISOLATION LEVEL READ UNCOMMITTED;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;

COMMIT;
```

Session A:

```
ROLLBACK;
```

Expected:

| Engine     | Possible observation |
| ---------- | -------------------- |
| SQL Server | 300                  |
| PostgreSQL | 1,000                |
| MySQL      | 300                  |

Restore Session B's normal isolation setting after the test.

## **Laboratory 03 — Reader/writer blocking**

Session A:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = 900

WHERE account_id = 1;

-- Keep transaction open.
```

Session B:

```
SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

Expected:

| Configuration                         | Ordinary read              |
| ------------------------------------- | -------------------------- |
| SQL Server locking READ COMMITTED     | May block                  |
| SQL Server RCSI                       | Previous committed balance |
| PostgreSQL READ COMMITTED             | Previous committed balance |
| InnoDB READ COMMITTED/REPEATABLE READ | Previous committed balance |

For a locking read in PostgreSQL or MySQL:

```
BEGIN;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1

FOR UPDATE;
```

Observe that the locking read waits for Session A's conflicting modification.

Commit or roll back A, then finish B.

## **Laboratory 04 — Lost update**

Reset account 1 to 1,000.

Configure ordinary READ COMMITTED semantics for this experiment.

Session A:

```
BEGIN;

SELECT balance
FROM lab_cc_accounts
WHERE account_id = 1;
```

Session B:

```
BEGIN;

SELECT balance
FROM lab_cc_accounts
WHERE account_id = 1;
```

Both read 1,000.

Session A:

```
UPDATE lab_cc_accounts
SET balance = 900
WHERE account_id = 1;

COMMIT;
```

Session B:

```
UPDATE lab_cc_accounts
SET balance = 800
WHERE account_id = 1;

COMMIT;
```

Expected final balance under the specified read-committed scenario:

```
800
```

The first withdrawal has been overwritten by the stale replacement value.

## **Laboratory 05 — Atomic arithmetic update**

Reset balance to 1,000.

Session A:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = balance - 100

WHERE account_id = 1;
```

Session B:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = balance - 200

WHERE account_id = 1;
```

B may block.

Commit A, then allow B to complete and commit.

Expected final balance under ordinary READ COMMITTED:

```
700
```

At stricter snapshot isolation, the second transaction may instead need to retry.

## **Laboratory 06 — Conditional debit**

Reset account 1 to 1,000.

Both sessions attempt:

```
UPDATE lab_cc_accounts

SET balance = balance - 700

WHERE account_id = 1

  AND balance >= 700;
```

Use separate explicit READ COMMITTED transactions.

Allow one transaction to commit before the other completes.

Expected:

```
First successful debit: 700
Remaining balance:      300
Second debit:           no qualifying row
```

Check affected-row counts.

This demonstrates enforcing a single-record invariant through the modification itself.

## **Laboratory 07 — Nonrepeatable read**

Session A, READ COMMITTED:

```
BEGIN;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

Session B:

```
UPDATE lab_cc_accounts

SET balance = balance + 100

WHERE account_id = 1;

COMMIT;
```

Use autocommit or an explicitly committed transaction for B.

Session A repeats:

```
SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;

COMMIT;
```

Observe that A can see a different committed balance.

Repeat using SQL Server SNAPSHOT, PostgreSQL REPEATABLE READ or InnoDB REPEATABLE READ ordinary consistent reads.

## **Laboratory 08 — Phantom read**

Session A, READ COMMITTED:

```
BEGIN;

SELECT COUNT(*)

FROM lab_cc_payments

WHERE merchant_id = 1001

  AND status = 'pending';
```

Session B:

```
INSERT INTO lab_cc_payments
VALUES (25, 1001, 'pending', 50);

COMMIT;
```

Session A repeats the count.

Expected: the count can increase from 2 to 3.

Clean up payment 25 after all transactions finish.

## **Laboratory 09 — Read skew**

Reset balances to:

```
Account 1 = 1,000
Account 2 =   500
```

Session A, READ COMMITTED:

```
BEGIN;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

Session B:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = balance - 200

WHERE account_id = 1;

UPDATE lab_cc_accounts

SET balance = balance + 200

WHERE account_id = 2;

COMMIT;
```

Session A:

```
SELECT balance

FROM lab_cc_accounts

WHERE account_id = 2;

COMMIT;
```

A can calculate an inconsistent total of 1,700 from its two separate reads.

Repeat using a transaction-level consistent snapshot.

## **Laboratory 10 — SQL Server RCSI**

In the disposable lab database, enable RCSI after coordinating other connections.

```
ALTER DATABASE ConcurrencyLab

SET READ_COMMITTED_SNAPSHOT ON;
```

Session A:

```
BEGIN TRANSACTION;

UPDATE dbo.lab_cc_accounts

SET balance = 200

WHERE account_id = 1;
```

Session B:

```
SET TRANSACTION ISOLATION LEVEL
    READ COMMITTED;

SELECT balance

FROM dbo.lab_cc_accounts

WHERE account_id = 1;
```

Expected: B can read the previous committed value without waiting for the ordinary conflicting data-row modification to finish.

Commit A and repeat the read in B.

Observe statement-level snapshot behavior.

## **Laboratory 11 — SQL Server SNAPSHOT update conflict**

Enable:

```
ALTER DATABASE ConcurrencyLab

SET ALLOW_SNAPSHOT_ISOLATION ON;
```

Session A:

```
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;

BEGIN TRANSACTION;

SELECT balance

FROM dbo.lab_cc_accounts

WHERE account_id = 1;
```

Session B, READ COMMITTED:

```
UPDATE dbo.lab_cc_accounts

SET balance = balance + 100

WHERE account_id = 1;
```

Ensure B commits.

Session A:

```
UPDATE dbo.lab_cc_accounts

SET balance = balance - 50

WHERE account_id = 1;
```

Expected: an applicable snapshot update conflict, error 3960.

Inspect:

```
SELECT XACT_STATE(), @@TRANCOUNT;
```

Roll back any remaining active failed transaction.

## **Laboratory 12 — SQL Server SERIALIZABLE range protection**

Session A:

```
SET TRANSACTION ISOLATION LEVEL
    SERIALIZABLE;

BEGIN TRANSACTION;

SELECT *

FROM dbo.lab_cc_payments

WHERE payment_id BETWEEN 10 AND 20;
```

Session B:

```
INSERT INTO dbo.lab_cc_payments

VALUES (15, 1001, 'pending', 50);
```

Expected: B cannot complete an incompatible insertion while A retains the necessary protection.

Session C:

```
SELECT
    request_session_id,
    resource_type,
    request_mode,
    request_status,
    resource_description

FROM sys.dm_tran_locks

WHERE resource_database_id = DB_ID();
```

Inspect key-range or broader locking.

Commit A and complete B.

Delete payment 15 after the test.

## **Laboratory 13 — PostgreSQL tuple version inspection**

```
SELECT
    account_id,
    balance,
    xmin::text,
    xmax::text,
    ctid

FROM lab_cc_accounts;
```

Update:

```
UPDATE lab_cc_accounts

SET balance = balance + 10

WHERE account_id = 1;
```

Repeat the inspection.

Observe the changed tuple creation metadata and physical tuple location.

This demonstrates visible tuple versions. A normal SELECT does not expose every obsolete physical tuple in the heap.

Advanced physical-page inspection can be performed using the appropriate `pageinspect` extension in a privileged disposable environment.

## **Laboratory 14 — PostgreSQL snapshots**

Session A:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT
    pg_current_snapshot(),
    balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

Session B:

```
UPDATE lab_cc_accounts

SET balance = balance + 100

WHERE account_id = 1;
```

Ensure B commits.

Session A:

```
SELECT
    pg_current_snapshot(),
    balance

FROM lab_cc_accounts

WHERE account_id = 1;

COMMIT;
```

Observe that the ordinary transaction snapshot continues to see its appropriate older balance.

## **Laboratory 15 — PostgreSQL write skew**

Reset:

```
UPDATE lab_cc_approvers
SET active = 1;
```

Session A:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT COUNT(*)
FROM lab_cc_approvers
WHERE active = 1;
```

Session B:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT COUNT(*)
FROM lab_cc_approvers
WHERE active = 1;
```

Both observe two active approvers.

Session A:

```
UPDATE lab_cc_approvers
SET active = 0
WHERE approver_id = 1;

COMMIT;
```

Session B:

```
UPDATE lab_cc_approvers
SET active = 0
WHERE approver_id = 2;

COMMIT;
```

Inspect:

```
SELECT SUM(active)
FROM lab_cc_approvers;
```

Expected possible result: zero.

The business invariant has been violated.

## **Laboratory 16 — PostgreSQL SSI prevents write skew**

Reset both approvers to active.

Repeat Laboratory 15 with:

```
BEGIN ISOLATION LEVEL SERIALIZABLE;
```

In both sessions.

Expected: the conflicting execution cannot allow both original decisions to commit successfully.

An involved transaction can receive SQLSTATE `40001`.

Roll it back, start a new transaction and recalculate the active-approver count.

Inspect SIREAD state while the transactions are active:

```
SELECT
    pid,
    locktype,
    mode,
    relation::regclass

FROM pg_locks

WHERE mode = 'SIReadLock';
```

## **Laboratory 17 — Guard-record concurrency control**

Create:

```
CREATE TABLE lab_cc_guard
(
    guard_id INT PRIMARY KEY
);
```

```
INSERT INTO lab_cc_guard
VALUES (1);
```

Every transaction that changes approver availability must first protect guard 1.

PostgreSQL and MySQL:

```
BEGIN;

SELECT guard_id

FROM lab_cc_guard

WHERE guard_id = 1

FOR UPDATE;

-- Now read and validate approver state.

SELECT COUNT(*)
FROM lab_cc_approvers
WHERE active = 1;
```

SQL Server:

```
BEGIN TRANSACTION;

SELECT guard_id

FROM dbo.lab_cc_guard WITH (UPDLOCK, HOLDLOCK)

WHERE guard_id = 1;

SELECT COUNT(*)
FROM dbo.lab_cc_approvers
WHERE active = 1;
```

Use READ COMMITTED for this laboratory, and let the second transaction acquire the guard only after the first commits.

The second transaction then reevaluates the invariant against the committed state.

A guard lock alone is not enough if a transaction subsequently makes its decision from a previously established stale snapshot. The read-visibility protocol matters.

## **Laboratory 18 — InnoDB read views**

Session A:

```
SET SESSION TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

START TRANSACTION;

SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

Session B:

```
UPDATE lab_cc_accounts

SET balance = balance + 100

WHERE account_id = 1;
```

Ensure B commits.

Session A:

```
SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1;
```

Then:

```
SELECT balance

FROM lab_cc_accounts

WHERE account_id = 1

FOR UPDATE;
```

Compare the ordinary consistent read with the current locking read.

Finish with:

```
ROLLBACK;
```

## **Laboratory 19 — InnoDB record lock**

Session A:

```
START TRANSACTION;

SELECT *

FROM lab_cc_payments

WHERE payment_id = 20

FOR UPDATE;
```

Session B:

```
UPDATE lab_cc_payments

SET amount = amount + 10

WHERE payment_id = 20;
```

Observe B waiting.

Session C:

```
SELECT
    ENGINE_TRANSACTION_ID,
    INDEX_NAME,
    LOCK_MODE,
    LOCK_STATUS,
    LOCK_DATA

FROM performance_schema.data_locks

WHERE OBJECT_NAME = 'lab_cc_payments';
```

Commit or roll back A and finish B.

## **Laboratory 20 — InnoDB next-key locking**

Session A:

```
SET SESSION TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

START TRANSACTION;

SELECT *

FROM lab_cc_payments

WHERE payment_id BETWEEN 10 AND 20

FOR UPDATE;
```

Session B:

```
INSERT INTO lab_cc_payments
VALUES (15, 1001, 'pending', 50);
```

Expected: the insert can be blocked by the protected index interval.

Inspect `data_locks` and `data_lock_waits`.

Finish both transactions and clean up payment 15.

Repeat under READ COMMITTED and compare the locking behavior.

Ensure no unrelated uniqueness or foreign-key conflicts obscure the comparison.

## **Laboratory 21 — Optimistic concurrency**

Both sessions read:

```
SELECT balance, version_no

FROM lab_cc_accounts

WHERE account_id = 1;
```

Suppose both observe version 0 after reset.

Session A:

```
UPDATE lab_cc_accounts

SET balance = balance - 100,

    version_no = version_no + 1

WHERE account_id = 1

  AND version_no = 0;
```

Session B:

```
UPDATE lab_cc_accounts

SET balance = balance - 200,

    version_no = version_no + 1

WHERE account_id = 1

  AND version_no = 0;
```

Expected: after A commits, B's stale version predicate does not match.

Read the current version and retry B using an appropriate fresh decision.

## **Laboratory 22 — Generate a deadlock**

Session A:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = balance + 1

WHERE account_id = 1;
```

Session B:

```
BEGIN;

UPDATE lab_cc_accounts

SET balance = balance + 1

WHERE account_id = 2;
```

Session A:

```
UPDATE lab_cc_accounts

SET balance = balance + 1

WHERE account_id = 2;
```

A waits for B.

While A is waiting, execute in B:

```
UPDATE lab_cc_accounts

SET balance = balance + 1

WHERE account_id = 1;
```

The engine should detect or eventually resolve the circular conflict under its configured deadlock/timeout mechanisms.

Capture the error and the relevant deadlock diagnostics.

Finish or roll back the surviving transaction and clean up both sessions.

## **Laboratory 23 — Canonical resource ordering**

Repeat Laboratory 22, but make both transactions acquire account 1 before account 2.

```
UPDATE lab_cc_accounts
SET balance = balance + 1
WHERE account_id = 1;
```

Then:

```
UPDATE lab_cc_accounts
SET balance = balance + 1
WHERE account_id = 2;
```

Expected: one transaction can wait for the other, but the specific opposite-order deadlock is eliminated.

## **Laboratory 24 — Lock timeout behavior**

SQL Server:

```
SET LOCK_TIMEOUT 2000;
```

PostgreSQL:

```
SET lock_timeout = '2s';
```

MySQL:

```
SET SESSION innodb_lock_wait_timeout = 2;
```

Have Session A retain an exclusive modification lock.

Have B attempt a conflicting update.

Observe:

| Engine     | Expected timeout-related error |
| ---------- | ------------------------------ |
| SQL Server | 1222                           |
| PostgreSQL | Applicable 55P03               |
| MySQL      | 1205                           |

Inspect whether the complete transaction or only the statement failed.

Explicitly clean up remaining transactions.

Restore the timeout settings to their previous values after the experiment.

## **Laboratory 25 — Queue processing with SKIP LOCKED**

PostgreSQL or MySQL Session A:

```
BEGIN;

SELECT payment_id

FROM lab_cc_payments

WHERE status = 'pending'

ORDER BY payment_id

LIMIT 1

FOR UPDATE;
```

Keep A open.

Session B:

```
BEGIN;

SELECT payment_id

FROM lab_cc_payments

WHERE status = 'pending'

ORDER BY payment_id

LIMIT 1

FOR UPDATE SKIP LOCKED;
```

Observe B selecting an eligible record not locked by A, assuming other access-path locks do not exclude it.

SQL Server traditional locking laboratory:

```
BEGIN TRANSACTION;

SELECT TOP (1) payment_id

FROM dbo.lab_cc_payments

WITH (UPDLOCK, READPAST, ROWLOCK)

WHERE status = 'pending'

ORDER BY payment_id;
```

Use the appropriate locking READ COMMITTED configuration. RCSI and hint combinations have specific restrictions.

`READPAST` does not guarantee skipping every possible page-level or other blocking resource.

## **Laboratory 26 — Index access and lock footprint**

Create a larger copy of the payments table.

Test a selective UPDATE without a supporting secondary index.

Capture:

```
Actual execution plan or estimated plan as appropriate
Examined records
Elapsed time
Held/requested locks
Blocking duration
```

Then create:

```
CREATE INDEX ix_lab_cc_selective

ON lab_cc_payments
(
    merchant_id,
    status
);
```

Repeat the experiment under the same isolation and concurrency conditions.

Compare actual locking evidence rather than assuming the index always reduces every lock-related cost.

## **Laboratory 27 — Long-running transaction and MVCC history**

Use a disposable table with frequent updates.

Session A establishes a transaction-level snapshot and leaves it open.

Session B repeatedly updates and commits the target records.

Observe the relevant indicators:

| Engine     | Evidence                                           |
| ---------- | -------------------------------------------------- |
| SQL Server | Version-store or PVS size and snapshot age         |
| PostgreSQL | Dead tuples, backend_xmin and vacuum behavior      |
| MySQL      | Undo/history backlog and long-running transactions |

Finish Session A and observe subsequent cleanup.

Cleanup may occur asynchronously rather than immediately at commit.

## **Laboratory 28 — Atomic financial transfer**

Implement the engine-specific transfer routine from Section 28.

Test:

```
Transfer 200 from 101 to 202.
Transfer more than the source balance.
Transfer to a nonexistent account.
Reuse an existing transfer ID.
Transfer from an account to itself.
```

Verify balances and ledger entries after every operation.

A rejected transaction must not leave a partial debit, partial credit or partial ledger posting.

## **Laboratory 29 — Concurrent insufficient-funds transfers**

Initialize source account 101 to 1,000.

From two independent connections, attempt transfers of 700 each from that account using different request IDs.

The destination accounts may be the same or different, provided they exist and satisfy the currency rules.

Expected:

```
At most one successful transfer.
Source balance cannot become negative.
Exactly one valid debit/credit pair for each successful transfer.
```

This validates the actual concurrency protocol, not just a sequential unit test.

## **Laboratory 30 — Idempotency and duplicate submission**

Submit a transfer with ID 6001.

Submit the identical logical request again.

Verify that the balance is not debited twice.

Extend the laboratory with a request registry containing a fingerprint and recorded result.

Test reuse of request ID 6001 with a different amount.

The system must reject conflicting key reuse rather than silently treating it as a successful replay.

## **Laboratory 31 — Transactional outbox**

Add an outbox table to the transfer laboratory.

Insert a corresponding event in the same transaction as the successful transfer.

Test:

```
Successful transfer and event insertion.
Failed transfer and event rollback.
Relay publishes event twice.
Consumer receives duplicate event ID.
```

Verify that a failed transfer leaves no committed success event and that the consumer's business effect is applied only once.

## **Laboratory 32 — Ambiguous commit recovery**

Use a controlled integration-test fault injection around the application's commit-response handling.

Simulate the application losing the success response after the database has committed.

Reconnect and resolve the stable request ID.

Verify that a replay does not create a duplicate financial transaction.

The same laboratory should also cover a genuinely rolled-back attempt and a request whose final outcome is not yet known.

## **Laboratory 33 — Transaction retry benchmark**

Execute a conflicting workload using multiple connections.

Compare three application behaviors:

| Variant | Retry behavior                                    |
| ------- | ------------------------------------------------- |
| A       | No retry                                          |
| B       | Immediate bounded retry                           |
| C       | Bounded retry with exponential backoff and jitter |

Capture:

```
Successful transactions/sec
Failed transactions/sec
Attempts per successful transaction
Deadlock or serialization-failure rate
CPU usage
p50 latency
p95 latency
p99 latency
```

The fastest retry policy in a small laboratory may not be the best policy under sustained high contention.

## **Laboratory 34 — Full workload performance investigation**

Combine:

```
Payment submission
Account updates
Ledger posting
Account statement reports
Pending-payment queue processing
Outbox publication
Reconciliation
```

Compare different isolation levels, index designs, transaction boundaries and concurrency strategies.

Use the following evaluation matrix:

| Measurement                    | Baseline | Optimized |
| ------------------------------ | -------- | --------- |
| Successful TPS                 |          |           |
| p50 transaction latency        |          |           |
| p95 transaction latency        |          |           |
| p99 transaction latency        |          |           |
| CPU usage                      |          |           |
| Logical reads                  |          |           |
| Lock wait duration             |          |           |
| Deadlock rate                  |          |           |
| Serialization failure rate     |          |           |
| Retry amplification            |          |           |
| Log generation                 |          |           |
| Version/undo retention         |          |           |
| Financial invariant violations |          |           |

The required number of financial invariant violations is zero.

Do not trade correctness for a higher apparent throughput number.

## **Laboratory completion tracker**

### **Lesson 16 practical laboratories**

0 / 34

01 — Atomicity and rollback

02 — Dirty read

03 — Reader/writer blocking

04 — Lost update

05 — Atomic arithmetic update

06 — Conditional debit

07 — Nonrepeatable read

08 — Phantom read

09 — Read skew

10 — SQL Server RCSI

11 — SQL Server SNAPSHOT conflict

12 — SQL Server range protection

13 — PostgreSQL tuple versions

14 — PostgreSQL snapshots

15 — PostgreSQL write skew

16 — PostgreSQL SSI

17 — Guard-record coordination

18 — InnoDB read views

19 — InnoDB record locks

20 — InnoDB next-key locks

21 — Optimistic concurrency

22 — Generate deadlock

23 — Canonical lock ordering

24 — Lock timeout behavior

25 — Queue processing

26 — Index and lock footprint

27 — MVCC history retention

28 — Atomic financial transfer

29 — Concurrent insufficient-funds transfer

30 — Idempotency

31 — Transactional outbox

32 — Ambiguous commit recovery

33 — Retry benchmark

34 — Complete concurrent workload

&#x20;Copy laboratory checklist

# **33. Production concurrency troubleshooting**

## **33.1 Investigation decision tree**

\#chatgpt-mermaid-\_r_bbr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bbr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bbr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bbr\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bbr\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bbr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bbr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bbr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bbr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bbr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbr\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bbr\_ p{margin:0;}#chatgpt-mermaid-\_r_bbr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bbr\_ .label text,#chatgpt-mermaid-\_r_bbr\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ .node rect,#chatgpt-mermaid-\_r_bbr\_ .node circle,#chatgpt-mermaid-\_r_bbr\_ .node ellipse,#chatgpt-mermaid-\_r_bbr\_ .node polygon,#chatgpt-mermaid-\_r_bbr\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .rough-node .label text,#chatgpt-mermaid-\_r_bbr\_ .node .label text,#chatgpt-mermaid-\_r_bbr\_ .image-shape .label,#chatgpt-mermaid-\_r_bbr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bbr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .rough-node .label,#chatgpt-mermaid-\_r_bbr\_ .node .label,#chatgpt-mermaid-\_r_bbr\_ .image-shape .label,#chatgpt-mermaid-\_r_bbr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bbr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bbr\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbr\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbr\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bbr\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bbr\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bbr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bbr\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_bbr\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bbr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bbr\_ .icon-shape,#chatgpt-mermaid-\_r_bbr\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_bbr\_ .icon-shape p,#chatgpt-mermaid-\_r_bbr\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_bbr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bbr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_bbr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bbr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bbr\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bbr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bbr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bbr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bbr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bbr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bbr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bbr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bbr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bbr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .node rect,#chatgpt-mermaid-\_r_bbr\_ .node circle,#chatgpt-mermaid-\_r_bbr\_ .node ellipse,#chatgpt-mermaid-\_r_bbr\_ .node polygon,#chatgpt-mermaid-\_r_bbr\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bbr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bbr\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bbr\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bbr\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Slow or failing transactionDominant symptomIdentify blocker andtransaction ageCapture complete deadlockgraphInspect invariant andoverlapping reads/writesFind old snapshots andcleanup horizonsInspect CPU, I/O andexecution plansReview isolation andtransaction scopeStandardize resourceacquisition orderReview retry andconcurrency protocolCorrect long-runningtransaction behaviorValidate correctness andperformanceBlockingDeadlockSerialization failureVersion growthHigh latency without waits

## **33.2 SQL Server active blocking**

```
SELECT
    r.session_id,

    r.blocking_session_id,

    r.status,

    r.wait_type,

    r.wait_time,

    r.wait_resource,

    r.total_elapsed_time,

    r.cpu_time,

    t.text AS sql_text

FROM sys.dm_exec_requests r

OUTER APPLY sys.dm_exec_sql_text
(
    r.sql_handle
) t

WHERE r.blocking_session_id <> 0;
```

Also inspect sessions that have open transactions but no currently executing request:

```
SELECT
    session_id,

    status,

    open_transaction_count,

    last_request_start_time,

    last_request_end_time,

    host_name,

    program_name

FROM sys.dm_exec_sessions

WHERE open_transaction_count > 0

ORDER BY last_request_end_time;
```

A sleeping session can retain an open transaction and block other requests.

The currently executing SQL statement may not be the original statement responsible for acquiring the retained locks.

## **33.3 PostgreSQL active blocking**

```
SELECT
    pid,

    usename,

    state,

    xact_start,

    wait_event_type,

    wait_event,

    pg_blocking_pids(pid)
        AS blockers,

    query

FROM pg_stat_activity

WHERE xact_start IS NOT NULL

ORDER BY xact_start;
```

Inspect:

```
Lock waits
Idle-in-transaction sessions
Long transaction age
Blocking PIDs
Old snapshot horizons
```

## **33.4 MySQL active blocking**

```
SELECT *

FROM sys.innodb_lock_waits;
```

Also:

```
SELECT *

FROM information_schema.INNODB_TRX;
```

And:

```
SHOW ENGINE INNODB STATUS;
```

These views provide complementary evidence about waiting transactions, active modifications, index locks and recent deadlocks.

Diagnostic visibility and required privileges vary by database platform and account.

## **33.5 Production concurrency checklist**

### **Transaction architecture readiness**

0/17

Business invariants explicitly documented

Correct transaction boundaries established

Isolation level selected for required semantics

Atomic updates used for single-record invariants

Cross-row invariants protected appropriately

Resource acquisition order standardized

No unnecessary external calls under database locks

Deadlock and serialization retries are bounded

Ambiguous commit outcomes can be resolved

Idempotency keys and request fingerprints enforced

Ledger posting and balances independently reconciled

Outbox and consumer deduplication implemented where required

Execution plans and lock footprints measured

Snapshot and undo retention monitored

Concurrent load testing completed

p95 and p99 latency objectives verified

Operational recovery and observability established

&#x20;Copy readiness checklist

# **34. Cross-engine concurrency cheat sheet**

## **34.1 Architecture comparison**

| Feature                              | SQL Server                      | PostgreSQL                                    | MySQL InnoDB                       |
| ------------------------------------ | ------------------------------- | --------------------------------------------- | ---------------------------------- |
| Default ordinary isolation           | READ COMMITTED                  | READ COMMITTED                                | REPEATABLE READ                    |
| Dirty reads supported                | Yes                             | No ordinary equivalent                        | Yes                                |
| Statement-level versioned reads      | RCSI                            | READ COMMITTED                                | READ COMMITTED                     |
| Transaction-level ordinary snapshots | SNAPSHOT                        | REPEATABLE READ                               | REPEATABLE READ                    |
| Serializable architecture            | Locking/range protection        | SSI                                           | Stronger locking                   |
| Version storage                      | Applicable version store/PVS    | Heap tuple versions                           | Undo history                       |
| Pessimistic row coordination         | Lock hints                      | FOR UPDATE                                    | FOR UPDATE                         |
| Skip locked work selection           | READPAST patterns               | SKIP LOCKED                                   | SKIP LOCKED                        |
| Ordinary row-lock escalation         | Applicable                      | No equivalent                                 | No equivalent                      |
| Predicate tracking                   | Key-range locks                 | SIREAD                                        | Gap/next-key locks                 |
| Automatic version marker             | ROWVERSION                      | Tuple metadata, or application version column | Application version column         |
| Deadlock diagnostics                 | Extended Events                 | Logs, pg_locks                                | InnoDB status, Performance Schema  |
| Version cleanup                      | Version-store cleanup           | Vacuum                                        | Purge                              |
| Serializable retry                   | Deadlocks and applicable errors | SQLSTATE 40001                                | Deadlocks and applicable conflicts |

## **34.2 Isolation selection guide**

| Workload                            | Candidate strategy                                                 |
| ----------------------------------- | ------------------------------------------------------------------ |
| Ordinary transactional point lookup | READ COMMITTED or suitable default                                 |
| High reader/writer contention       | Appropriate committed-data versioning                              |
| Multi-statement consistent report   | Transaction-level snapshot                                         |
| Single-account balance adjustment   | Atomic conditional update                                          |
| Human profile editing               | Optimistic version validation                                      |
| Multi-account financial transfer    | Short transaction with canonical locking                           |
| Cross-row business invariant        | Serializable or proven coordination protocol                       |
| Concurrent work queue               | Atomic claim with suitable locking/skip policy                     |
| Reliable external event delivery    | Transactional outbox and idempotent consumer                       |
| Long historical report              | Appropriate snapshot, reporting replica or analytical architecture |

Isolation selection must be based on the required guarantees rather than simply selecting the least restrictive option for speed.

## **34.3 Essential equations**

| Concept                                 | Formula                                          |
| --------------------------------------- | ------------------------------------------------ |
| Conflict serializability                | Acyclic classical precedence graph               |
| Lock-memory model                       | Transactions × locks × assumed bytes per lock    |
| Version-retention model                 | Update rate × version bytes × retention duration |
| Average concurrency                     | \\(L=\lambda W\\)                                |
| Serialized resource capacity            | \\(1/S\\)                                        |
| Serialized-resource utilization         | \\(\rho=\lambda S\\)                             |
| M/M/1 mean response time                | \\(S/(1-\rho)\\)                                 |
| Unlimited independent retry expectation | \\(1/(1-p)\\)                                    |
| Bounded retry exhaustion                | \\(p^N\\)                                        |
| Expected bounded attempts               | \\((1-p^N)/(1-p)\\)                              |
| Same-currency balanced journal          | \\(\sum signed\\\_amount=0\\)                    |
| Reconstructed balance                   | Opening balance + net posted movements           |

# **35. Transaction-processing anti-patterns**

| Anti-pattern                                                  | Correct engineering approach                                 |
| ------------------------------------------------------------- | ------------------------------------------------------------ |
| NOLOCK everywhere                                             | Select an appropriate consistent-read strategy               |
| Read balance and later overwrite it                           | Atomic modification or validated version                     |
| Validate funds outside the protected operation                | Atomic conditional debit                                     |
| Assume SNAPSHOT means serializable                            | Evaluate write-skew exposure                                 |
| Assume all REPEATABLE READ implementations are identical      | Understand engine-specific visibility                        |
| Assume row locks protect missing records                      | Protect predicate domains or use equivalent conflict control |
| Hold transactions during user interaction                     | Optimistic validation or short transactions                  |
| Perform slow external API calls while holding financial locks | Durable intent/reservation and asynchronous coordination     |
| Acquire resources in arbitrary order                          | Canonical acquisition protocol                               |
| Ignore deadlocks                                              | Capture graphs and implement bounded retry                   |
| Retry only the final failed statement                         | Reevaluate the complete logical transaction where required   |
| Retry ambiguous commits blindly                               | Resolve stable request identity                              |
| Treat a unique key as complete idempotency                    | Include request identity, fingerprint and outcome            |
| Publish events independently of the database transaction      | Transactional outbox                                         |
| Assume outbox guarantees exactly-once delivery                | Idempotent consumers and duplicate handling                  |
| Leave connections idle in transactions                        | Enforce transaction lifecycle cleanup                        |
| Diagnose lock behavior only from EXPLAIN                      | Combine execution plans with actual lock evidence            |
| Increase connections to solve a hot-row bottleneck            | Reduce serialized critical-section cost or redesign          |
| Allow account balance and ledger to diverge                   | Transactional posting and reconciliation                     |
| Treat database constraints as a complete financial model      | Enforce all relevant business invariants                     |

# **36. Official technical references**

## **Microsoft SQL Server**

| Documentation                                                                                                                                                                             | Subject                                               |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------- |
| [Transaction Locking and Row Versioning Guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?utm_source=chatgpt.com) | Locks, compatibility, range protection and versioning |
| [SET TRANSACTION ISOLATION LEVEL](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-transaction-isolation-level-transact-sql?utm_source=chatgpt.com)                             | Isolation behavior                                    |
| [Snapshot Isolation](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql/snapshot-isolation-in-sql-server?utm_source=chatgpt.com)                                          | Snapshot architecture                                 |
| [Optimized Locking](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optimized-locking?utm_source=chatgpt.com)                                                      | TID locking and LAQ                                   |
| [Deadlocks Guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?utm_source=chatgpt.com)                                                           | Deadlock graph investigation                          |
| [ADR Monitoring and Troubleshooting](https://learn.microsoft.com/en-us/sql/relational-databases/accelerated-database-recovery-troubleshoot?utm_source=chatgpt.com)                        | Persistent version-store behavior                     |
| [XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql?utm_source=chatgpt.com)                                                                        | Transaction-state diagnostics                         |
| [sys.dm_tran_locks](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-tran-locks-transact-sql?utm_source=chatgpt.com)                     | Lock monitoring                                       |

## **PostgreSQL 18**

| Documentation                                                                                                   | Subject                               |
| --------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Concurrency Control](https://www.postgresql.org/docs/18/mvcc.html?utm_source=chatgpt.com)                      | MVCC and isolation architecture       |
| [Transaction Isolation](https://www.postgresql.org/docs/18/transaction-iso.html?utm_source=chatgpt.com)         | Snapshot isolation and SSI            |
| [Explicit Locking](https://www.postgresql.org/docs/18/explicit-locking.html?utm_source=chatgpt.com)             | Table and row locks                   |
| [System Columns](https://www.postgresql.org/docs/18/ddl-system-columns.html?utm_source=chatgpt.com)             | xmin, xmax and ctid                   |
| [System Information Functions](https://www.postgresql.org/docs/18/functions-info.html?utm_source=chatgpt.com)   | Transaction and snapshot inspection   |
| [Heap-Only Tuples](https://www.postgresql.org/docs/18/storage-hot.html?utm_source=chatgpt.com)                  | HOT updates                           |
| [Routine Vacuuming](https://www.postgresql.org/docs/18/routine-vacuuming.html?utm_source=chatgpt.com)           | MVCC cleanup and visibility           |
| [Monitoring Database Activity](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com) | Transactions, activity and waits      |
| [SET TRANSACTION](https://www.postgresql.org/docs/18/sql-set-transaction.html?utm_source=chatgpt.com)           | Isolation and deferrable transactions |

## **MySQL 8.4 InnoDB**

| Documentation                                                                                                                                              | Subject                               |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [InnoDB Locking and Transaction Model](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking-transaction-model.html?utm_source=chatgpt.com)               | Concurrency architecture              |
| [InnoDB Locking](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking.html?utm_source=chatgpt.com)                                                       | Record, gap and next-key locks        |
| [Transaction Isolation Levels](https://dev.mysql.com/doc/refman/8.4/en/innodb-transaction-isolation-levels.html?utm_source=chatgpt.com)                    | Isolation behavior                    |
| [Consistent Nonlocking Reads](https://dev.mysql.com/doc/refman/8.4/en/innodb-consistent-read.html?utm_source=chatgpt.com)                                  | Read views                            |
| [Locking Reads](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking-reads.html?utm_source=chatgpt.com)                                                  | FOR UPDATE and FOR SHARE              |
| [InnoDB Multi-Versioning](https://dev.mysql.com/doc/refman/8.4/en/innodb-multi-versioning.html?utm_source=chatgpt.com)                                     | Undo history                          |
| [Deadlocks in InnoDB](https://dev.mysql.com/doc/refman/8.4/en/innodb-deadlocks.html?utm_source=chatgpt.com)                                                | Detection and recovery                |
| [InnoDB Error Handling](https://dev.mysql.com/doc/refman/8.4/en/innodb-error-handling.html?utm_source=chatgpt.com)                                         | Statement versus transaction rollback |
| [InnoDB Lock-Wait Information](https://dev.mysql.com/doc/refman/8.4/en/innodb-information-schema-understanding-innodb-locking.html?utm_source=chatgpt.com) | Runtime lock diagnostics              |

**Validation scope:** The lesson uses the SQL Server 2022/2025, PostgreSQL 18 and MySQL 8.4 versions established in our previous lessons. I checked version-specific concurrency behavior against official documentation. The performance figures, execution plans and storage diagrams are illustrative. The laboratory SQL and transfer routines have not been executed against live instances of these engines. The financial examples assume simplified same-currency transfers, no authorized overdraft and controlled transaction ownership; they require additional business validation before production use.

# **37. What you must remember from Lesson 16**

| Fundamental principle                            | Essential understanding                                |
| ------------------------------------------------ | ------------------------------------------------------ |
| ACID is not complete business correctness        | Application invariants still require enforcement       |
| Serializability is about equivalent outcomes     | Transactions can overlap physically                    |
| Precedence graphs and wait-for graphs differ     | Serialization cycles are not necessarily deadlocks     |
| Strictness and recoverability matter             | Avoid dependencies on invalid uncommitted state        |
| Lost updates can survive ordinary locking writes | Protect the earlier decision or use atomic arithmetic  |
| Phantoms involve predicate populations           | Existing-row locks alone may be insufficient           |
| Snapshot isolation can permit write skew         | Stable reads do not guarantee serializability          |
| MVCC reduces reader/writer contention            | It introduces version-retention obligations            |
| SQL Server RCSI differs from SNAPSHOT            | Statement versus transaction visibility                |
| PostgreSQL SSI detects dependency risks          | Applications must retry serialization failures         |
| InnoDB ordinary and locking reads differ         | Snapshot visibility is not current-read visibility     |
| Indexes influence concurrency                    | Access paths affect protected populations and duration |
| Deadlocks are manageable                         | Diagnose, prevent common cycles and retry              |
| Idempotency protects retries                     | Resolve uncertain outcomes before repeating effects    |
| Transactional outbox coordinates durable intent  | External delivery can still duplicate                  |
| Throughput depends on critical sections          | More connections cannot remove serialization           |
| Financial correctness is mandatory               | Preserve atomicity, currency and ledger invariants     |

**The most important principle of Lesson 16 is that concurrency optimization is not about eliminating all locks or always selecting the weakest isolation level. It is about protecting exactly the state required for business correctness while minimizing the duration, scope and resource cost of that protection.**

# **Learning progress — Lessons 01–16**

01

Execution Plan Fundamentals

02

Reading Execution Plan Trees

03

Physical Access Operators

04

Join Algorithms

05

Sort, Aggregate, DISTINCT & Window Operators

06

Spool, Materialize & Memoize

07

Parallelism & Exchange Operators

08

Cardinality Estimation & Statistics

09

Cost-Based Optimization & Plan Search

10

Plan Caching & Adaptive Query Processing

11

Memory Architecture & Disk Spill Internals

12

CPU Scheduling, Waits & Runtime Diagnostics

13

Storage Engine, Logging & Recovery Internals

14

Advanced Index Engineering & Physical Design

15

Advanced SQL Rewriting & Relational Transformations

16

Advanced Transaction Processing, Isolation & MVCC

16 lessons covered. Laboratory completion and practical proficiency are separate.

**Execution engine**

Lessons 01–07

**Query optimizer**

Lessons 08–10

**Runtime resource engineering**

Lessons 11–12

**Storage and recovery**

Lesson 13

**Physical database design**

Lesson 14

**Relational transformations**

Lesson 15

**Transaction and concurrency engineering**

Lesson 16

# **Next lesson — Lesson 17**

## **Advanced Database Observability, Workload Profiling & Production Performance Troubleshooting**

Having covered execution plans, optimizer internals, physical storage, indexes, relational transformations and concurrency, the next logical step is learning how to investigate a complete production database system.

Rather than receiving one slow SQL query to optimize, imagine being responsible for an entire banking platform experiencing intermittent timeouts, unexplained CPU spikes, payment-processing delays and degraded transaction throughput.

Lesson 17 will focus on collecting evidence, correlating symptoms and identifying the actual root cause.

## **Proposed Lesson 17 roadmap**

| Topic                               | Deep-dive focus                                        |
| ----------------------------------- | ------------------------------------------------------ |
| Database observability architecture | Metrics, logs, traces and events                       |
| Workload characterization           | OLTP, OLAP, mixed workloads and resource demand        |
| SLI, SLO and SLA                    | Performance and reliability objectives                 |
| Latency percentiles                 | p50, p95, p99 and tail latency                         |
| SQL Server Query Store              | Historical workload and plan regressions               |
| SQL Server DMVs                     | Query, session, scheduler and resource diagnostics     |
| Extended Events                     | Deadlocks, blocking and execution events               |
| PostgreSQL pg_stat_statements       | Statement-level workload profiling                     |
| PostgreSQL pg_stat_activity         | Transaction and wait-event analysis                    |
| PostgreSQL pg_stat_io               | Storage and buffer activity                            |
| PostgreSQL auto_explain             | Automatic slow-plan capture                            |
| MySQL Performance Schema            | Statement, stage, wait and transaction instrumentation |
| MySQL sys schema                    | Workload diagnostic views                              |
| Optimizer trace                     | Plan-selection investigation                           |
| Query fingerprints                  | Group normalized query families                        |
| Delta-based counter analysis        | Avoid misleading cumulative metrics                    |
| Wait-event correlation              | Distinguish CPU, I/O, locking and memory bottlenecks   |
| CPU saturation                      | Runnable queues and execution pressure                 |
| Memory pressure                     | Grants, spills and working-set behavior                |
| Storage saturation                  | IOPS, throughput, queue depth and latency              |
| Transaction-log bottlenecks         | Commit latency and durability                          |
| Connection-pool exhaustion          | Application/database interaction                       |
| Blocking-chain analysis             | Root blockers and sleeping sessions                    |
| Plan regression                     | Before-and-after historical comparison                 |
| Parameter sensitivity               | Production diagnosis                                   |
| OpenTelemetry                       | Distributed application/database trace correlation     |
| Benchmark engineering               | pgbench, HammerDB, sysbench and controlled workloads   |
| Incident management                 | Evidence-based troubleshooting runbooks                |
| Enterprise banking case studies     | End-to-end production incident investigation           |
| Practical laboratories              | Multi-engine profiling and performance diagnosis       |

Start Lesson 17 — Database Observability & Production Troubleshooting&#x20;
