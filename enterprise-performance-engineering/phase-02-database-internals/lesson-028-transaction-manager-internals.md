# **Lesson 28 — Transaction Manager Internals**

**Phase 02 — Advanced Database Internals Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

Current lesson

# **28 / 104**

Phase 02 progress

# **8 / 12**

Technical level

Advanced / Principal Engineer

Suggested study time

12–18 hours

Database platforms

SQL Server, PostgreSQL 18, MySQL 8.4

Engineering project

MiniDB v0.7 → v0.8

Learning coverage, not assessed mastery.

In Lesson 27, we implemented the statistical infrastructure that allows a database optimizer to estimate cardinalities and select physical execution plans.

However, our database engine still lacks a fundamental capability: safely executing multiple transactions against shared data while preserving consistency, isolation and recoverability.

This lesson introduces the internal machinery responsible for that capability.

We will move beyond learning how to use `BEGIN TRANSACTION`, `COMMIT` and `ROLLBACK`. Our objective is to understand how a database engine actually implements transactions.

## **Lesson structure**

| Section | Topic                                               |
| ------- | --------------------------------------------------- |
| 01      | Transaction fundamentals and architecture           |
| 02      | ACID implementation internals                       |
| 03      | Transaction identifiers, tables and state machines  |
| 04      | Logical timestamps and commit sequence numbers      |
| 05      | MVCC and physical row version chains                |
| 06      | Snapshot construction and visibility algorithms     |
| 07      | Isolation levels and concurrency anomalies          |
| 08      | SQL Server transaction manager internals            |
| 09      | PostgreSQL transaction manager internals            |
| 10      | MySQL InnoDB transaction manager internals          |
| 11      | Commit, rollback, savepoints and garbage collection |
| 12      | MiniDB v0.8 transaction manager implementation      |
| 13      | Execution plans and transaction diagnostics         |
| 14      | Enterprise banking scenarios and laboratories       |
| 15      | Production readiness and architectural decisions    |
| 16      | References, summary and next lesson                 |

# **1. Transaction fundamentals and architecture**

## **1.1 What is a transaction internally?**

A database transaction is a logical unit of work whose operations are coordinated by the database engine to satisfy defined atomicity, consistency, isolation and durability guarantees.

Consider a bank transfer:

```
BEGIN TRANSACTION;

UPDATE accounts
SET balance = balance - 100
WHERE account_id = 101;

UPDATE accounts
SET balance = balance + 100
WHERE account_id = 202;

COMMIT;
```

From the application's perspective, this is one business operation.

From the database engine's perspective, it may involve:

- Transaction context allocation.
- Transaction identifier assignment.
- Snapshot construction.
- Lock acquisition.
- Buffer pool page access.
- Row version creation.
- Transaction log generation.
- Constraint validation.
- Commit record generation.
- Log persistence.
- Transaction status publication.
- Lock release.
- Obsolete version cleanup.

The SQL statements are only the visible interface to a much larger internal protocol.

## **1.2 Why a transaction manager is necessary**

Suppose two transactions access the same account.

Initial balance: $1,000.

Transaction A withdraws $100.

Transaction B withdraws $200.

### **Concurrent execution without transaction coordination**

Expected balance

# **$700**

Incorrect balance

# **$800**

Transaction A's withdrawal has been lost.

This is known as the **lost update anomaly**.

A transaction manager must coordinate operations so that the database provides the guarantees associated with the selected isolation level.

## **1.3 Transaction manager architecture**

\#chatgpt-mermaid-\_r_5eh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5eh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5eh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5eh\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5eh\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5eh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5eh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5eh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5eh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5eh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5eh\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5eh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5eh\_ p{margin:0;}#chatgpt-mermaid-\_r_5eh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5eh\_ .label text,#chatgpt-mermaid-\_r_5eh\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ .node rect,#chatgpt-mermaid-\_r_5eh\_ .node circle,#chatgpt-mermaid-\_r_5eh\_ .node ellipse,#chatgpt-mermaid-\_r_5eh\_ .node polygon,#chatgpt-mermaid-\_r_5eh\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .rough-node .label text,#chatgpt-mermaid-\_r_5eh\_ .node .label text,#chatgpt-mermaid-\_r_5eh\_ .image-shape .label,#chatgpt-mermaid-\_r_5eh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5eh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .rough-node .label,#chatgpt-mermaid-\_r_5eh\_ .node .label,#chatgpt-mermaid-\_r_5eh\_ .image-shape .label,#chatgpt-mermaid-\_r_5eh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5eh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5eh\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5eh\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5eh\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5eh\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5eh\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5eh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5eh\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5eh\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5eh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5eh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5eh\_ .icon-shape,#chatgpt-mermaid-\_r_5eh\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5eh\_ .icon-shape p,#chatgpt-mermaid-\_r_5eh\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5eh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5eh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5eh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5eh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5eh\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5eh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5eh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5eh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5eh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5eh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5eh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5eh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5eh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5eh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5eh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5eh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .node rect,#chatgpt-mermaid-\_r_5eh\_ .node circle,#chatgpt-mermaid-\_r_5eh\_ .node ellipse,#chatgpt-mermaid-\_r_5eh\_ .node polygon,#chatgpt-mermaid-\_r_5eh\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5eh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5eh\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5eh\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5eh\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5eh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application or SQL sessionQuery execution engineTransaction managerTransaction tableSnapshot managerConcurrency controlVersion managerLog managerLock managerBuffer poolTransaction log or WALPersistent data filesVersion garbage collector

The transaction manager coordinates several independent subsystems.

| Component           | Responsibility                         |
| ------------------- | -------------------------------------- |
| Transaction manager | Transaction lifecycle and coordination |
| Transaction table   | Active transaction metadata            |
| Snapshot manager    | Consistent read boundaries             |
| Lock manager        | Logical resource synchronization       |
| Version manager     | Historical row versions                |
| Log manager         | Durable recovery information           |
| Buffer pool         | In-memory page access                  |
| Recovery manager    | Crash recovery                         |
| Garbage collector   | Removal of obsolete versions           |
| Constraint manager  | Enforcement of database invariants     |

These are conceptual responsibilities. Actual database engines divide them differently across their internal modules.

## **1.4 Transaction processing versus query processing**

In previous lessons, our query lifecycle looked like this:

```
SQL
  → Parser
  → Binder
  → Logical optimizer
  → Physical optimizer
  → Execution engine
  → Storage engine
```

We must now add a transaction context that spans this lifecycle.

```
Transaction context
│
├── Transaction identifier
├── Isolation level
├── Snapshot
├── Read and write metadata
├── Held locks
├── Undo information
├── Log position
│
├── Statement 1
│   └── Query execution
│
├── Statement 2
│   └── Query execution
│
└── COMMIT or ROLLBACK
```

A transaction can execute multiple statements, each with its own execution plan.

Depending on the isolation level, those statements may share one transaction-level snapshot or obtain different statement-level snapshots.

## **1.5 Transaction, statement, session and connection**

These terms are related but not interchangeable.

| Concept        | Meaning                                           |
| -------------- | ------------------------------------------------- |
| Connection     | Communication channel between client and database |
| Session        | Server-side execution context                     |
| Statement      | Individual SQL operation                          |
| Transaction    | Logical unit of database work                     |
| Snapshot       | Visibility boundary for reads                     |
| Execution plan | Physical implementation of a statement            |

One connection may execute many transactions sequentially.

One transaction may execute many statements.

A connection can remain open after a transaction commits.

A connection pool may subsequently lend that connection to another application request.

This is why transaction context cleanup is essential when using ADO.NET, EF Core, JDBC and other pooled connection technologies.

# **2. ACID implementation internals**

## **2.1 ACID is implemented by multiple subsystems**

# **A**

**Atomicity**

Undo, rollback and recovery

# **C**

**Consistency**

Constraints and business invariants

# **I**

**Isolation**

Locks, snapshots and conflict detection

# **D**

**Durability**

Logging and persistent storage

ACID is not a single algorithm. It is a collection of guarantees implemented through cooperating mechanisms.

## **2.2 Atomicity**

Atomicity means a transaction's database effects are committed as a unit or undone.

Suppose a transfer modifies two accounts.

\\[ A'=A-x \\]

\\[ B'=B+x \\]

If the second operation fails, the first operation must not remain independently committed.

The engine can implement atomicity using mechanisms such as:

- Undo log records.
- Uncommitted row versions.
- Transaction status metadata.
- Rollback processing.
- Crash recovery.

Atomicity does not automatically extend to external effects such as sending an email, calling a payment API or publishing an unrelated message.

Those operations require additional integration patterns such as transactional outbox or distributed transaction coordination.

## **2.3 Consistency**

For a simple transfer without fees:

\\[ A\_{\text{before}}+B\_{\text{before}} = A\_{\text{after}}+B\_{\text{after}} \\]

Suppose:

```
Account A: $1,000
Account B:   $500
Total:     $1,500
```

### **Financial conservation invariant**

Transfer amount

**$250**

**Before transfer**

$1000

$500

**After transfer**

$750

$750

Account A

Account B

Total balance after transfer

# **$1,500**

&#x20;Conservation invariant preserved

The database provides mechanisms to enforce consistency, including primary keys, foreign keys, unique constraints, check constraints and suitable transaction isolation.

However, the database cannot automatically infer every business invariant.

For example, a rule requiring total debit entries to equal total credit entries must be explicitly designed and enforced.

## **2.4 Isolation**

Isolation defines which effects of concurrent transactions may be observed and which concurrent histories are permitted.

The strongest conventional SQL isolation guarantee is serializability.

A concurrent history is serializable if its relevant effects are equivalent to some serial execution of the transactions.

It does not require the database to execute transactions one at a time.

**Serial execution**

**Serializable concurrent execution**

The second schedule overlaps in time but can still be serializable if its dependencies permit an equivalent serial order.

## **2.5 Durability**

Durability means a successfully committed transaction survives failures covered by the database's durability contract.

Most relational engines use write-ahead logging or an equivalent redo mechanism.

The fundamental ordering principle is:

\\[ \text{Durable log position} \ge \text{required page log position} \\]

before a modified page is persisted.

For a fully durable synchronous commit, the necessary commit-related log records must be persisted before success is acknowledged.

Durable storageLog managerTransaction managerApplicationDurable storageLog managerTransaction managerApplication#chatgpt-mermaid-\_r_5g6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5g6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5g6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5g6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5g6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5g6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5g6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5g6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5g6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5g6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5g6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5g6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5g6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5g6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5g6\_ p{margin:0;}#chatgpt-mermaid-\_r_5g6\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_5g6\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5g6\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5g6\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5g6\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5g6\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5g6\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5g6\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5g6\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5g6\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5g6\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5g6\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_5g6\_ .labelText,#chatgpt-mermaid-\_r_5g6\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5g6\_ .loopText,#chatgpt-mermaid-\_r_5g6\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5g6\_ .sectionTitle,#chatgpt-mermaid-\_r_5g6\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5g6\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_5g6\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5g6\_ .noteText,#chatgpt-mermaid-\_r_5g6\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5g6\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5g6\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5g6\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5g6\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5g6\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5g6\_ .actor-man circle,#chatgpt-mermaid-\_r_5g6\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_5g6\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5g6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5g6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5g6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5g6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5g6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5g6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5g6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}COMMITGenerate commit informationPersist required log recordsPersistence completedCommit durability establishedCommit successful

The modified data pages do not necessarily need to be written to their final disk locations before the transaction commits.

Recovery can reconstruct committed changes using the durable log.

This is the foundation of the **no-force** buffer management policy.

Delayed or asynchronous commit configurations may deliberately weaken the guarantee that acknowledged transactions survive an immediate crash.

We will implement WAL and crash recovery in Lesson 30. MiniDB v0.8 will concentrate on logical transaction semantics.

# **3. Transaction identifiers, tables and state machines**

## **3.1 Transaction identifiers**

A transaction identifier distinguishes one transaction from another.

Conceptually:

```
Transaction 1001
Transaction 1002
Transaction 1003
Transaction 1004
```

A transaction ID may be used to identify:

- The creator of a row version.
- The transaction deleting a row version.
- Lock ownership.
- Undo records.
- Transaction status.
- Recovery operations.
- Snapshot visibility.

However, transaction identifiers are not necessarily assigned when the application issues `BEGIN`. Some engines defer assignment until a transaction performs an operation requiring a permanent transaction ID.

Transaction ID order also does not necessarily represent commit order.

## **3.2 Transaction table**

A conceptual in-memory transaction table might contain:

| Transaction ID | State      | Snapshot | Last LSN | Isolation      |
| -------------- | ---------- | -------- | -------- | -------------- |
| 1001           | ACTIVE     | 500      | 8400     | Snapshot       |
| 1002           | ACTIVE     | 501      | 8500     | Read committed |
| 1003           | COMMITTING | 501      | 8700     | Serializable   |
| 1004           | ABORTING   | 502      | 8800     | Read committed |

Additional metadata may include:

```
TransactionContext
├── transaction_id
├── session_id
├── state
├── isolation_level
├── start_timestamp
├── snapshot
├── commit_timestamp
├── first_log_position
├── last_log_position
├── undo_chain
├── read_set
├── write_set
├── held_locks
├── savepoints
└── transaction_resources
```

Not every database maintains explicit read and write sets. Their necessity depends on the concurrency-control algorithm.

Also distinguish the active transaction table from durable transaction-status information. Removing a transaction from the active table must not make the visibility status of its existing row versions unknowable.

## **3.3 Transaction state machine**

\#chatgpt-mermaid-\_r_5hb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5hb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5hb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5hb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5hb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5hb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5hb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5hb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5hb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5hb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5hb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5hb\_ p{margin:0;}#chatgpt-mermaid-\_r_5hb\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hb\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5hb\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5hb\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5hb\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_5hb\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_5hb\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_5hb\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_5hb\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5hb\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5hb\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_5hb\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_5hb\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5hb\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5hb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5hb\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_5hb\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hb\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hb\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_5hb\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_5hb\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5hb\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5hb\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5hb\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5hb\_ .cluster-label,#chatgpt-mermaid-\_r_5hb\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5hb\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5hb\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5hb\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_5hb\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_5hb\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_5hb\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_5hb\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_5hb\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5hb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5hb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5hb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5hb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5hb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ActiveCommittingAbortingCommittedAbortedTerminatedBEGINExecute statementRollback to savepointCOMMITROLLBACK or failureCommit decisionestablishedRollback completedRelease resourcesRelease resources

| State      | Meaning                                      |
| ---------- | -------------------------------------------- |
| ACTIVE     | Transaction can perform operations           |
| COMMITTING | Commit protocol is in progress               |
| COMMITTED  | Transaction's commit decision is established |
| ABORTING   | Transaction is undergoing rollback           |
| ABORTED    | Transaction's changes are logically undone   |
| TERMINATED | Transaction resources have been released     |

This is a generic state machine. Production engines may have additional states such as prepared, suspended, distributed, doomed or recovery-pending.

Once a durable commit decision has been established, the transaction cannot simply transition to aborted. Recovery must honor the commit decision.

## **3.4 Transaction ID exhaustion**

Suppose a hypothetical engine uses unsigned 32-bit transaction IDs.

\\[ 2^{32}=4,294,967,296 \\]

At 10,000 assigned transaction IDs per second:

\\[ T=\frac{2^{32}}{10000} \\]

\\[ T\approx4.97\text{ days} \\]

### **32-bit transaction ID consumption**

Assigned transaction IDs per second

**10,000**

Full identifier cycle

# **4.97 days**

Half-range cycle

# **2.49 days**

Theoretical continuous allocation. PostgreSQL's wraparound protection uses additional mechanisms and safety thresholds; not every SQL transaction consumes a permanent XID.

PostgreSQL is particularly interesting because ordinary transaction IDs stored in heap tuples are 32-bit identifiers.

Its freezing and vacuum mechanisms prevent old row versions from becoming incorrectly interpreted when the transaction ID counter wraps around.

A production engine cannot safely handle wraparound merely by resetting the counter to zero.

# **4. Logical timestamps and commit sequence numbers**

## **4.1 Four different notions of ordering**

| Identifier                   | Primary purpose                   |
| ---------------------------- | --------------------------------- |
| Transaction ID — XID         | Transaction identity              |
| Start timestamp              | Transaction or snapshot ordering  |
| Commit sequence number — CSN | Logical commit ordering           |
| Log sequence number — LSN    | Position within a transaction log |

A wall-clock timestamp is yet another concept.

These values may correlate, but they are not interchangeable.

## **4.2 Transaction ID versus commit order**

T1001 starts first but commits last. Transaction ID ordering cannot by itself determine which transaction committed before a snapshot.

Start order:

\\[ T\_{1001},T\_{1002},T\_{1003} \\]

Commit order:

\\[ T\_{1002},T\_{1003},T\_{1001} \\]

A CSN-based visibility system can assign:

```
T1002 → CSN 501
T1003 → CSN 502
T1001 → CSN 503
```

A snapshot at CSN 502 can observe committed changes from T1002 and T1003, but not T1001.

## **4.3 Logical clocks**

A simple centralized transaction manager can maintain a monotonically increasing logical counter.

```
class CommitClock:    def __init__(self):        self.value = 0    def next(self):        self.value += 1        return self.value
```

This example requires synchronization if used concurrently.

For a CSN-based design, assigning a number and publishing the corresponding committed changes must follow a consistent protocol.

Consider:

```
T1 obtains CSN 101
T2 obtains CSN 102
T2 publishes its changes
A reader captures snapshot 102
T1 publishes its changes afterward
```

If the reader later observes T1 simply because its CSN is below 102, the snapshot has changed retroactively.

A correct implementation must coordinate publication, track unresolved commit positions or use another mechanism that prevents such visibility gaps.

MiniDB v0.8 will serialize commit publication and snapshot acquisition using one synchronization boundary.

## **4.4 Logical ordering versus physical time**

System clocks can:

- Drift between machines.
- Be adjusted by time synchronization.
- Move backward.
- Have insufficient precision to distinguish concurrent events.

Consequently, wall-clock timestamps alone are generally insufficient for transaction visibility.

Distributed databases may use hybrid logical clocks, timestamp oracles, bounded clock uncertainty or consensus-based ordering. We will investigate those mechanisms in Phase 04.

# **5. MVCC and physical row version chains**

## **5.1 What is MVCC?**

Multiversion concurrency control maintains multiple logical versions of data so that transactions can observe an appropriate historical state.

Instead of requiring every reader to wait for a writer, the engine can frequently provide a previously committed version.

Suppose an account is updated three times.

| Commit sequence | Balance |
| --------------- | ------- |
| 10              | $1,000  |
| 20              | $900    |
| 30              | $750    |

A reader with snapshot 15 sees $1,000.

A reader with snapshot 25 sees $900.

A reader with snapshot 35 sees $750.

### **Interactive MVCC version-chain explorer**

Reader snapshot CSN

**25**

0

10

20

30

40

Visible account balance

# **$900**

This simplified CSN model contains only committed versions. Uncommitted changes require additional visibility rules.

MVCC does not eliminate all locking.

Concurrent writers still require coordination, and schema changes, uniqueness checks, foreign-key checks and serializable execution can require additional synchronization.

## **5.2 Version-chain representation**

A generic row version could contain:

```
@dataclassclass RowVersion:    key: int    value: object    creator_xid: int    begin_csn: int    end_csn: int | None    deleted: bool    previous: "RowVersion | None"
```

A version is logically valid over a half-open interval:

\\[ [b,e) \\]

For snapshot \\(s\\), its committed visibility condition is:

\\[ b\le s\<e \\]

If the version has no ending CSN, treat its upper bound as infinity.

### **Version validity intervals**

Production engines do not all store explicit begin and end CSNs. PostgreSQL, for example, principally uses transaction identifiers and transaction-status information for tuple visibility.

## **5.3 Three physical MVCC architectures**

**SQL Server — version store architecture**

**PostgreSQL — heap tuple versions**

**MySQL InnoDB — undo-based version reconstruction**

Conceptual physical layouts. SQL Server's version-store location depends on configuration; PostgreSQL tuple links and InnoDB undo records have engine-specific semantics.

| Engine     | Version storage approach                   | Cleanup mechanism     |
| ---------- | ------------------------------------------ | --------------------- |
| SQL Server | Current row plus version-store records     | Version-store cleanup |
| PostgreSQL | Multiple physical heap tuples              | VACUUM and pruning    |
| InnoDB     | Current clustered record plus undo history | Purge                 |

The logical goal is similar, but the storage consequences are substantially different.

## **5.4 Version traversal complexity**

If a row has \\(k\\) historical versions and the engine follows a linear chain:

\\[ T\_{\text{lookup}}=O(k) \\]

A recent snapshot may find the first visible version immediately.

An old snapshot may require traversing many versions, potentially incurring additional memory accesses or page reads.

This explains why long-running transactions can harm performance even when they are read-only.

# **6. Snapshot construction and visibility algorithms**

## **6.1 A snapshot is not a database copy**

Creating a snapshot does not normally involve copying every row.

A snapshot is compact metadata defining which transaction effects may be observed.

Depending on the engine, it may include:

- A logical timestamp.
- A transaction ID boundary.
- Active transaction IDs.
- A commit-sequence boundary.
- The current transaction's identity.
- Statement or command ordering information.

## **6.2 CSN-based visibility**

A simplified algorithm:

```
def visible(version, snapshot_csn):    return (        version.begin_csn <= snapshot_csn        and (            version.end_csn is None            or snapshot_csn < version.end_csn        )    )
```

This assumes committed version intervals are published consistently.

A complete transaction also needs to observe its own writes, even though those writes have not committed.

## **6.3 Active transaction set snapshots**

Consider a system using transaction IDs and an active-transaction set.

At snapshot creation:

```
xmin = 100
xmax = 106
active = {100, 103, 105}
```

Conceptually:

- Transactions at or beyond `xmax` are too new.
- Transactions in the active set were still running.
- Other older transactions require appropriate commit-status interpretation.

### **Transaction-set snapshot**

Potentially visible if committed

Active at snapshot

Too new

An XID below `xmin` is not automatically committed. It could have aborted. Transaction status must be considered unless the version has already been established as visible through other metadata.

## **6.4 Creator and deleter visibility**

Consider a tuple with:

```
xmin = 101
xmax = 103
```

Assume transaction 101 committed before the snapshot, but transaction 103 was still active when the snapshot was created.

The tuple remains visible to that snapshot.

Why?

The creation is visible, but the deletion or replacement is not yet visible.

A simplified model is:

\\[ V\_{\text{tuple}} = V\_{\text{creator}} \land \neg V\_{\text{deleter}} \\]

Real engines must additionally account for self-modifications, aborted transactions, row locks, subtransactions and other special metadata.

## **6.5 Statement versus transaction snapshots**

### **Snapshot lifetime determines repeatable reads**

**Statement-level snapshots**

**Transaction-level snapshot**

Statement-level snapshots permit a transaction to observe newly committed changes between statements.

Transaction-level snapshots preserve a consistent historical view across statements, subject to the transaction's own writes and engine-specific rules.

## **6.6 Read-your-writes**

Suppose:

```
BEGIN;

UPDATE accounts
SET balance = 900
WHERE account_id = 101;

SELECT balance
FROM accounts
WHERE account_id = 101;
```

The transaction must generally observe its own updated balance of 900.

Other transactions must not necessarily observe that value until commit.

This creates two distinct visibility paths:

```
Own uncommitted writes
        ↓
Committed snapshot versions
        ↓
Row not found
```

MiniDB v0.8 will implement this using a private write set overlaid on committed versions.

# **7. Isolation levels and concurrent transaction anomalies**

## **7.1 Formal transaction notation**

Database concurrency-control research commonly represents operations as:

| Notation     | Meaning                |
| ------------ | ---------------------- |
| \\(r_i(X)\\) | Transaction i reads X  |
| \\(w_i(X)\\) | Transaction i writes X |
| \\(c_i\\)    | Transaction i commits  |
| \\(a_i\\)    | Transaction i aborts   |

A history might be:

\\[ r_1(X),r_2(X),w_1(X),c_1,w_2(X),c_2 \\]

A concurrency-control algorithm determines whether this history is permitted.

## **7.2 Dirty read**

A dirty read occurs when a transaction observes another transaction's uncommitted change.

```
Initial balance = 1,000

T1: UPDATE balance = 500
T2: READ balance → 500
T1: ROLLBACK
```

T2 has observed a value that never became committed database state.

In banking, a dirty read can produce an incorrect available-balance display, risk exposure calculation or operational report.

## **7.3 Non-repeatable read**

```
T1: READ balance → 1,000

T2: UPDATE balance = 900
T2: COMMIT

T1: READ balance → 900
```

T1 reads the same logical row twice but observes different committed values.

This is permitted under ordinary read committed semantics.

It is not permitted for ordinary snapshot-consistent reads under transaction-level snapshot isolation.

## **7.4 Phantom read**

A phantom occurs when repeated evaluation of a predicate produces a changed set of matching rows due to another transaction.

```
SELECT COUNT(*)
FROM payments
WHERE status = 'PENDING';
```

First execution returns 100.

Another transaction inserts and commits a new pending payment.

Second execution returns 101.

### **Phantom insertion into a predicate range**

A new key appears within the protected logical range. Locking existing records alone may not prevent this anomaly.

Possible prevention mechanisms include:

- Key-range locking.
- Next-key locking.
- Transaction-level snapshot visibility.
- Serializable predicate-conflict detection.

These mechanisms provide different guarantees for reads and subsequent writes.

## **7.5 Lost update**

Lost updates frequently originate in application-level read-modify-write logic.

Unsafe pattern:

```
SELECT balance
FROM accounts
WHERE account_id = 101;
```

Application:

```
var newBalance = currentBalance - withdrawal;
```

Then:

```
UPDATE accounts
SET balance = @newBalance
WHERE account_id = 101;
```

Two concurrent requests may calculate new balances from the same old value.

A safer single-row pattern is an atomic conditional update:

```
UPDATE accounts
SET balance = balance - @withdrawal
WHERE account_id = @accountId
  AND balance >= @withdrawal;
```

The application must verify that exactly one row was affected.

The database's write coordination ensures that conflicting updates do not independently overwrite the same prior state without appropriate handling.

This pattern solves a particular single-row invariant. It does not automatically solve cross-row invariants.

## **7.6 Write skew — the important snapshot isolation anomaly**

Suppose a bank requires at least one payment approver to remain on duty.

```
Approver A = ON_DUTY
Approver B = ON_DUTY
```

Invariant:

\\[ A+B\ge1 \\]

where an on-duty approver is represented by 1.

Two transactions start from the same snapshot.

Transaction T1 sees B on duty and sets A off duty.

Transaction T2 sees A on duty and sets B off duty.

They update different rows, so ordinary same-row write-conflict detection may not reject either transaction.

### **Write skew under snapshot isolation**

Step 1 of 6 — Both transactions start

**Approver A**

ON DUTY

Committed state

**Approver B**

ON DUTY

Committed state

&#x20;PreviousNext step&#x20;

Committed invariant remains valid

&#x20;Reset simulation

The transactions did not overwrite the same row.

Nevertheless, their combined result violates the business invariant.

**Snapshot isolation is not equivalent to serializable isolation.**

## **7.7 Serialization graphs**

A serialization graph represents transactions as vertices and dependencies as directed edges.

Important dependency types include:

| Dependency       | Meaning                                                   |
| ---------------- | --------------------------------------------------------- |
| Write-read — wr  | A transaction reads a version written by another          |
| Write-write — ww | A transaction overwrites another transaction's version    |
| Read-write — rw  | A transaction reads a version later superseded by another |

The write-skew example creates two read-write antidependencies.

### **Write-skew dependency cycle**

Neither serial order can explain both transactions reading the original state and committing their respective updates.

For ordinary conflict serializability, a schedule is conflict-serializable if and only if its precedence graph is acyclic.

Multiversion systems require additional reasoning about version order and multiversion dependencies.

PostgreSQL's Serializable Snapshot Isolation detects dangerous dependency structures that could lead to serialization anomalies.

## **7.8 Isolation level comparison**

| Anomaly             | Read uncommitted         | Read committed           | SQL-standard repeatable read | Snapshot isolation                   | Serializable                                |
| ------------------- | ------------------------ | ------------------------ | ---------------------------- | ------------------------------------ | ------------------------------------------- |
| Dirty read          | Possible                 | Prevented                | Prevented                    | Prevented                            | Prevented                                   |
| Non-repeatable read | Possible                 | Possible                 | Prevented                    | Prevented                            | Prevented                                   |
| Phantom read        | Possible                 | Possible                 | Possible                     | Prevented for snapshot reads         | Prevented                                   |
| Write skew          | Possible                 | Possible                 | Implementation-dependent     | Possible                             | Prevented                                   |
| Lost update         | Implementation-dependent | Implementation-dependent | Implementation-dependent     | Conflicting writes normally rejected | Prevented for correctly scoped transactions |

This table summarizes guarantees and typical behavior. Actual engine implementations may be stronger than the SQL-standard minimum.

In particular:

- PostgreSQL repeatable read provides snapshot isolation.
- SQL Server repeatable read is principally lock-based.
- InnoDB repeatable read combines snapshot reads with locking behavior for current reads and writes.

Identical isolation-level names do not guarantee identical concurrency behavior.

## **7.9 Concurrency-control algorithms**

| Algorithm                       | Primary mechanism                                   |
| ------------------------------- | --------------------------------------------------- |
| Two-phase locking — 2PL         | Growing and shrinking lock phases                   |
| Strict 2PL                      | Retain exclusive locks until transaction completion |
| Timestamp ordering              | Enforce logical transaction ordering                |
| Optimistic concurrency control  | Execute speculatively and validate                  |
| MVCC                            | Maintain multiple visible versions                  |
| Snapshot isolation              | Snapshot reads and write-conflict detection         |
| Serializable Snapshot Isolation | Detect dangerous dependency structures              |
| Deterministic scheduling        | Establish execution ordering in advance             |

These mechanisms can be combined.

For example, a database may use MVCC for reads and locking for writes.

We will study lock queues, compatibility matrices, deadlock detection and latches in detail in Lesson 29.

# **8. SQL Server transaction manager internals**

## **8.1 Architecture**

SQL Server combines transaction logging, locking, row versioning, transaction-state management and recovery.

\#chatgpt-mermaid-\_r_5mq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5mq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5mq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5mq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5mq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5mq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5mq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5mq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5mq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5mq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5mq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5mq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5mq\_ p{margin:0;}#chatgpt-mermaid-\_r_5mq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5mq\_ .label text,#chatgpt-mermaid-\_r_5mq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ .node rect,#chatgpt-mermaid-\_r_5mq\_ .node circle,#chatgpt-mermaid-\_r_5mq\_ .node ellipse,#chatgpt-mermaid-\_r_5mq\_ .node polygon,#chatgpt-mermaid-\_r_5mq\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .rough-node .label text,#chatgpt-mermaid-\_r_5mq\_ .node .label text,#chatgpt-mermaid-\_r_5mq\_ .image-shape .label,#chatgpt-mermaid-\_r_5mq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5mq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .rough-node .label,#chatgpt-mermaid-\_r_5mq\_ .node .label,#chatgpt-mermaid-\_r_5mq\_ .image-shape .label,#chatgpt-mermaid-\_r_5mq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5mq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5mq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5mq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5mq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5mq\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5mq\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5mq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5mq\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5mq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5mq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5mq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5mq\_ .icon-shape,#chatgpt-mermaid-\_r_5mq\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5mq\_ .icon-shape p,#chatgpt-mermaid-\_r_5mq\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5mq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5mq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5mq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5mq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5mq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5mq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5mq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5mq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5mq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5mq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5mq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5mq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .node rect,#chatgpt-mermaid-\_r_5mq\_ .node circle,#chatgpt-mermaid-\_r_5mq\_ .node ellipse,#chatgpt-mermaid-\_r_5mq\_ .node polygon,#chatgpt-mermaid-\_r_5mq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5mq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5mq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5mq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5mq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5mq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL sessionTransaction contextTransaction managerLock managerTransaction log managerRow versioning subsystemRecovery subsystemHeap and B-tree resourcesVersion storeTransaction log filesBuffer pool

SQL Server is proprietary. We can investigate its documented behavior, execution plans, dynamic management views and diagnostic evidence, but cannot inspect its complete internal implementation as we can with PostgreSQL.

## **8.2 Transaction identifiers and sequence numbers**

SQL Server exposes several distinct identifiers.

| Identifier                  | Purpose                                             |
| --------------------------- | --------------------------------------------------- |
| Transaction ID              | Identifies a transaction                            |
| Session ID                  | Identifies a server session                         |
| Transaction sequence number | Used by row-versioning infrastructure               |
| LSN                         | Identifies transaction log positions                |
| Transaction UOW             | Identifies certain distributed transaction contexts |

Inspect active transactions:

```
SELECT
    transaction_id,
    name,
    transaction_begin_time,
    transaction_type,
    transaction_state
FROM sys.dm_tran_active_transactions
ORDER BY transaction_begin_time;
```

Correlate sessions and transactions:

```
SELECT
    s.session_id,
    s.login_name,
    s.status AS session_status,
    st.transaction_id,
    at.transaction_begin_time,
    at.transaction_state,
    st.is_user_transaction,
    st.is_local
FROM sys.dm_tran_session_transactions AS st
JOIN sys.dm_tran_active_transactions AS at
    ON at.transaction_id = st.transaction_id
JOIN sys.dm_exec_sessions AS s
    ON s.session_id = st.session_id;
```

The transaction ID is not necessarily a direct representation of commit order.

## **8.3 SQL Server transaction states**

`sys.dm_tran_active_transactions` exposes transaction states including:

| Value | State                                  |
| ----- | -------------------------------------- |
| 0     | Not completely initialized             |
| 1     | Initialized but not started            |
| 2     | Active                                 |
| 3     | Ended, used for read-only transactions |
| 4     | Distributed commit initiated           |
| 5     | Prepared and waiting for resolution    |
| 6     | Committed                              |
| 7     | Rolling back                           |
| 8     | Rolled back                            |

Some states may be transient and difficult to observe in ordinary workloads.

## **8.4 SQL Server isolation architectures**

SQL Server supports both locking-based and row-versioning-based isolation.

| Isolation configuration  | Ordinary read behavior                                        |
| ------------------------ | ------------------------------------------------------------- |
| READ UNCOMMITTED         | May observe uncommitted data                                  |
| READ COMMITTED, RCSI OFF | Shared-lock-based reads                                       |
| READ COMMITTED, RCSI ON  | Statement-level row-versioned reads                           |
| REPEATABLE READ          | Retains appropriate shared locks until transaction completion |
| SNAPSHOT                 | Transaction-level versioned reads                             |
| SERIALIZABLE             | Protects read data and relevant key ranges                    |

### **Read Committed Snapshot Isolation — RCSI**

Enable in an isolated laboratory database:

```
ALTER DATABASE TransactionLab
SET READ_COMMITTED_SNAPSHOT ON;
```

The application can continue using:

```
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
```

Ordinary reads use statement-level row-versioning semantics when RCSI applies.

### **Snapshot isolation**

```
ALTER DATABASE TransactionLab
SET ALLOW_SNAPSHOT_ISOLATION ON;
```

Then:

```
SET TRANSACTION ISOLATION LEVEL SNAPSHOT;

BEGIN TRANSACTION;

SELECT balance
FROM dbo.accounts
WHERE account_id = 101;

COMMIT;
```

Changing database isolation options has operational prerequisites and can affect existing sessions. Perform these experiments in a dedicated test database.

## **8.5 SQL Server version-store internals**

For traditional row-versioning implementations, historical versions are stored in `tempdb`.

When Accelerated Database Recovery — ADR — is enabled, relevant row versions are maintained in the Persistent Version Store — PVS — within the user database.

Conceptually:

```
Current row
├── Current balance
├── Record metadata
└── Version reference
         │
         ▼
    Previous version
         │
         ▼
    Older version
```

Versioning metadata can increase record size. A commonly documented traditional row-versioning tag is 14 bytes when present.

For one million affected rows, that represents a theoretical metadata payload of:

\\[ 1000000(14)=14\text{ MB} \\]

This excludes page overhead, version-store records, allocation overhead and fragmentation.

Not every row necessarily contains such a tag, and physical details can vary with engine features.

## **8.6 Snapshot update conflicts**

Consider:

```
T1 begins SNAPSHOT
T1 reads account 101

T2 updates account 101
T2 commits

T1 attempts to update account 101
```

SQL Server can reject T1 with a snapshot update conflict, commonly associated with error 3960.

The reason is that T1 is attempting to modify data changed by a transaction that committed after T1's snapshot boundary.

The application should generally roll back the failed transaction and, when appropriate, retry the entire business operation using a fresh transaction.

Retrying only the failed statement may preserve invalid assumptions from earlier reads.

## **8.7 Transaction nesting**

SQL Server exposes:

```
SELECT @@TRANCOUNT;
```

Example:

```
BEGIN TRANSACTION;

SELECT @@TRANCOUNT; -- 1

BEGIN TRANSACTION;

SELECT @@TRANCOUNT; -- 2

COMMIT TRANSACTION;

SELECT @@TRANCOUNT; -- 1

COMMIT TRANSACTION;

SELECT @@TRANCOUNT; -- 0
```

The inner `COMMIT` does not independently make its changes durable.

It decreases the transaction nesting count. The outermost commit determines the final transaction outcome.

An unqualified rollback normally rolls back the entire transaction.

This is an important distinction for stored procedures and application-level transaction composition.

## **8.8 XACT_STATE and transaction viability**

```
SELECT
    @@TRANCOUNT AS transaction_count,
    XACT_STATE() AS transaction_state;
```

| XACT_STATE | Meaning                    |
| ---------- | -------------------------- |
| 1          | Active and committable     |
| 0          | No active user transaction |
| -1         | Active but uncommittable   |

A production-oriented error-handling pattern:

```
SET XACT_ABORT ON;

BEGIN TRY

    BEGIN TRANSACTION;

    -- Execute business operations.

    COMMIT TRANSACTION;

END TRY
BEGIN CATCH

    IF XACT_STATE() <> 0
        ROLLBACK TRANSACTION;

    THROW;

END CATCH;
```

This example assumes the procedure or batch owns the transaction. A reusable procedure invoked inside a caller-owned transaction needs additional transaction ownership and savepoint handling.

## **8.9 Accelerated Database Recovery**

ADR changes aspects of SQL Server's recovery and rollback architecture.

Its major concepts include:

- Persistent Version Store.
- Logical revert.
- Secondary log stream, commonly called sLog.
- Version cleanup.
- Improved recovery behavior for long-running transactions.

Traditional rollback can require undoing substantial amounts of logged work.

ADR uses row-versioning infrastructure and logical revert to improve rollback and recovery characteristics.

It does not eliminate all cleanup work or make transaction logging unnecessary.

## **8.10 SQL Server optimized locking**

Optimized locking, where supported and enabled, introduces mechanisms that reduce traditional lock memory and lock retention requirements.

Important concepts include:

- Transaction ID locking.
- Lock After Qualification — LAQ — under appropriate configurations.
- Reduced retention of certain row and page locks.

Availability and behavior depend on the SQL Server version, database platform and configuration.

When troubleshooting modern SQL Server deployments, do not assume that every modified row retains a conventional exclusive row lock until transaction completion. Optimized locking can change the observed lock footprint while preserving transaction guarantees.

# **9. PostgreSQL transaction manager internals**

PostgreSQL provides one of the best environments for studying MVCC through real database source code.

## **9.1 Internal architecture**

\#chatgpt-mermaid-\_r_5or\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5or\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5or\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5or\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5or\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5or\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5or\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5or\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5or\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5or\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5or\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5or\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5or\_ p{margin:0;}#chatgpt-mermaid-\_r_5or\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5or\_ .label text,#chatgpt-mermaid-\_r_5or\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ .node rect,#chatgpt-mermaid-\_r_5or\_ .node circle,#chatgpt-mermaid-\_r_5or\_ .node ellipse,#chatgpt-mermaid-\_r_5or\_ .node polygon,#chatgpt-mermaid-\_r_5or\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .rough-node .label text,#chatgpt-mermaid-\_r_5or\_ .node .label text,#chatgpt-mermaid-\_r_5or\_ .image-shape .label,#chatgpt-mermaid-\_r_5or\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5or\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .rough-node .label,#chatgpt-mermaid-\_r_5or\_ .node .label,#chatgpt-mermaid-\_r_5or\_ .image-shape .label,#chatgpt-mermaid-\_r_5or\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5or\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5or\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5or\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5or\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5or\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5or\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5or\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5or\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5or\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5or\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5or\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5or\_ .icon-shape,#chatgpt-mermaid-\_r_5or\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5or\_ .icon-shape p,#chatgpt-mermaid-\_r_5or\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5or\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5or\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5or\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5or\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5or\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5or\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5or\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5or\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5or\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5or\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5or\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5or\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5or\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5or\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5or\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5or\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .node rect,#chatgpt-mermaid-\_r_5or\_ .node circle,#chatgpt-mermaid-\_r_5or\_ .node ellipse,#chatgpt-mermaid-\_r_5or\_ .node polygon,#chatgpt-mermaid-\_r_5or\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5or\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5or\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5or\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5or\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5or\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Backend processTransaction stateXID allocationSnapshot managerCommand IDShared process arrayTransaction status storageHeap tuple visibilityHeap accessWALVACUUM

Important components include:

| Component                 | Responsibility                              |
| ------------------------- | ------------------------------------------- |
| XID allocation            | Transaction identity                        |
| `ProcArray`               | Running transaction and backend information |
| `pg_xact`                 | Transaction commit/abort status             |
| `pg_subtrans`             | Subtransaction relationships                |
| Snapshot manager          | Snapshot acquisition and lifecycle          |
| Heap visibility functions | Tuple visibility decisions                  |
| WAL                       | Recovery and durability                     |
| VACUUM                    | Dead tuple cleanup and freezing             |

## **9.2 Virtual versus permanent transaction IDs**

PostgreSQL can identify a transaction using a virtual transaction identifier before assigning a permanent XID.

Read-only operations may not require permanent XID allocation.

Inspect:

```
SELECT
    pg_current_xact_id_if_assigned(),
    pg_current_snapshot();
```

Force assignment when needed:

```
SELECT pg_current_xact_id();
```

The latter operation itself can assign an XID, so it is not a passive diagnostic.

## **9.3 PostgreSQL tuple metadata**

A heap tuple includes transaction-related fields such as:

```
xmin
xmax
command-related metadata
ctid
infomask
infomask2
```

| Field            | Meaning                                                     |
| ---------------- | ----------------------------------------------------------- |
| `xmin`           | Creating transaction identifier                             |
| `xmax`           | Deleting/updating transaction or locking-related identifier |
| `ctid`           | Physical tuple location or link used by update chains       |
| Command metadata | Ordering of operations within a transaction                 |
| Infomask         | Visibility and tuple-status flags                           |

Inspect visible tuple metadata:

```
SELECT
    xmin,
    xmax,
    ctid,
    account_id,
    balance
FROM accounts;
```

Do not interpret every nonzero `xmax` as a committed deletion. It may represent locking information, an aborted transaction or a MultiXact-related value.

## **9.4 Physical UPDATE behavior**

Suppose:

```
UPDATE accounts
SET balance = 900
WHERE account_id = 101;
```

PostgreSQL generally creates a new heap tuple version.

### **PostgreSQL tuple replacement**

The old tuple remains available until it is no longer required by any relevant visibility horizon.

Heap-Only Tuple — HOT — updates can avoid certain index changes when the required conditions are satisfied.

This connects directly to Lesson 22's physical page internals and Lesson 23's B-tree implementation.

## **9.5 Transaction status storage — pg_xact**

PostgreSQL maintains transaction-status information in `pg_xact`.

Historically, this subsystem was commonly called the commit log or CLOG.

Conceptually, transaction status uses compact encodings for states such as:

```
IN_PROGRESS
COMMITTED
ABORTED
SUB_COMMITTED
```

With two bits per transaction:

\\[ \frac{8}{2}=4 \\]

Four transaction-status entries fit into one byte.

For an illustrative 8 KiB status page:

\\[ 8192(4)=32768 \\]

The page can represent 32,768 transaction statuses.

This compact representation is far more efficient than storing a full transaction object permanently for every historical XID.

## **9.6 Hint bits**

When PostgreSQL determines a transaction's status during tuple visibility evaluation, it may record suitable status information in the tuple's hint bits.

Future visibility checks can sometimes avoid repeating transaction-status lookups.

Conceptually:

```
First visibility check
    → inspect tuple
    → inspect transaction status
    → establish hint bit

Later visibility check
    → inspect tuple hint bit
    → avoid some status lookups
```

This is an example of trading small amounts of metadata maintenance for faster future access.

## **9.7 PostgreSQL snapshot representation**

Inspect:

```
SELECT
    pg_current_snapshot() AS snapshot,
    pg_snapshot_xmin(pg_current_snapshot()) AS xmin,
    pg_snapshot_xmax(pg_current_snapshot()) AS xmax;
```

Inspect active XIDs in the snapshot:

```
SELECT pg_snapshot_xip(
    pg_current_snapshot()
);
```

A snapshot may be represented conceptually as:

```
xmin:xmax:xip_list
```

For example:

```
100:106:100,103,105
```

The snapshot's transaction-ID boundaries and active set support visibility decisions.

Subtransactions, command IDs and specialized snapshot types add further complexity.

## **9.8 Command IDs**

Transaction IDs alone cannot distinguish the order of statements within one transaction.

Consider:

```
BEGIN;

INSERT INTO accounts
VALUES (101, 1000);

UPDATE accounts
SET balance = 900
WHERE account_id = 101;

SELECT *
FROM accounts
WHERE account_id = 101;

COMMIT;
```

All three statements belong to the same transaction.

Command-related metadata helps PostgreSQL distinguish changes performed earlier in the transaction from changes associated with the current command.

This is important for read-your-writes semantics and statement-level visibility rules.

## **9.9 PostgreSQL isolation levels**

| Requested level  | PostgreSQL behavior                      |
| ---------------- | ---------------------------------------- |
| READ UNCOMMITTED | Behaves as READ COMMITTED                |
| READ COMMITTED   | New snapshot for each ordinary statement |
| REPEATABLE READ  | Transaction-level snapshot isolation     |
| SERIALIZABLE     | Snapshot isolation plus SSI              |

Under repeatable read, PostgreSQL prevents phantom changes in ordinary repeated snapshot reads, exceeding the SQL-standard minimum for repeatable read.

However, write skew remains possible.

Under serializable isolation, PostgreSQL tracks dependency information and can abort transactions with serialization failures.

Applications must be prepared to retry transactions.

## **9.10 Serializable Snapshot Isolation — SSI**

SSI allows transactions to read using snapshots while tracking potentially dangerous read-write dependencies.

A characteristic dangerous structure is:

\\[ T_1\xrightarrow{rw}T_2\xrightarrow{rw}T_3 \\]

Additional commit-order and concurrency conditions determine whether the structure is relevant to a potential serialization anomaly.

PostgreSQL can abort a transaction conservatively to prevent a nonserializable committed history.

Its predicate-locking infrastructure uses `SIReadLock` information to track relevant reads.

These locks are not ordinary blocking shared locks.

```
SELECT
    locktype,
    mode,
    relation,
    page,
    tuple,
    granted
FROM pg_locks
WHERE mode = 'SIReadLock';
```

SSI may produce false-positive serialization failures to preserve correctness without constructing and checking every possible full dependency graph.

## **9.11 PostgreSQL source-code investigation**

The following source areas are particularly valuable.

| Source file                                   | Responsibility                 |
| --------------------------------------------- | ------------------------------ |
| `src/backend/access/transam/xact.c`           | Transaction lifecycle          |
| `src/backend/access/transam/varsup.c`         | Transaction ID allocation      |
| `src/backend/access/transam/clog.c`           | Transaction-status storage     |
| `src/backend/access/transam/subtrans.c`       | Subtransaction tracking        |
| `src/backend/storage/ipc/procarray.c`         | Active transaction information |
| `src/backend/utils/time/snapmgr.c`            | Snapshot management            |
| `src/backend/access/heap/heapam_visibility.c` | Heap tuple visibility          |
| `src/backend/access/heap/heapam.c`            | Heap operations                |
| `src/backend/storage/lmgr/predicate.c`        | SSI dependency management      |
| `src/backend/access/heap/vacuumlazy.c`        | Heap vacuum processing         |

Key functions to investigate include:

```
StartTransaction
CommitTransaction
AbortTransaction
GetNewTransactionId
GetSnapshotData
GetTransactionSnapshot
HeapTupleSatisfiesMVCC
TransactionIdDidCommit
```

The conceptual investigation path is:

```
BEGIN / statement start
    → transaction context
    → XID assignment when necessary
    → snapshot acquisition
    → heap visibility evaluation
    → COMMIT or ABORT
    → transaction status publication
```

Source repository: [PostgreSQL 18 stable branch](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com).

# **10. MySQL InnoDB transaction manager internals**

## **10.1 InnoDB transaction architecture**

\#chatgpt-mermaid-\_r_5rg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5rg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5rg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5rg\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5rg\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5rg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5rg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5rg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5rg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5rg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rg\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5rg\_ p{margin:0;}#chatgpt-mermaid-\_r_5rg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5rg\_ .label text,#chatgpt-mermaid-\_r_5rg\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ .node rect,#chatgpt-mermaid-\_r_5rg\_ .node circle,#chatgpt-mermaid-\_r_5rg\_ .node ellipse,#chatgpt-mermaid-\_r_5rg\_ .node polygon,#chatgpt-mermaid-\_r_5rg\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .rough-node .label text,#chatgpt-mermaid-\_r_5rg\_ .node .label text,#chatgpt-mermaid-\_r_5rg\_ .image-shape .label,#chatgpt-mermaid-\_r_5rg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5rg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .rough-node .label,#chatgpt-mermaid-\_r_5rg\_ .node .label,#chatgpt-mermaid-\_r_5rg\_ .image-shape .label,#chatgpt-mermaid-\_r_5rg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5rg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5rg\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rg\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rg\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5rg\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5rg\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5rg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5rg\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5rg\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5rg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5rg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5rg\_ .icon-shape,#chatgpt-mermaid-\_r_5rg\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5rg\_ .icon-shape p,#chatgpt-mermaid-\_r_5rg\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5rg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5rg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5rg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5rg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5rg\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5rg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5rg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5rg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5rg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5rg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5rg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5rg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .node rect,#chatgpt-mermaid-\_r_5rg\_ .node circle,#chatgpt-mermaid-\_r_5rg\_ .node ellipse,#chatgpt-mermaid-\_r_5rg\_ .node polygon,#chatgpt-mermaid-\_r_5rg\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5rg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5rg\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5rg\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5rg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5rg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MySQL SQL layerInnoDB transaction contextTransaction systemRead viewLock subsystemUndo subsystemRedo log subsystemRecord visibilityClustered index recordsUndo historyPurge subsystem

InnoDB combines MVCC, undo logging, redo logging and locking.

Its version reconstruction architecture differs substantially from PostgreSQL's heap tuple approach.

## **10.2 InnoDB hidden record fields**

InnoDB clustered index records contain internal transaction-related fields.

| Field         | Typical size | Purpose                                        |
| ------------- | ------------ | ---------------------------------------------- |
| `DB_TRX_ID`   | 6 bytes      | Transaction responsible for the record version |
| `DB_ROLL_PTR` | 7 bytes      | Reference to undo information                  |
| `DB_ROW_ID`   | 6 bytes      | Generated row identifier when required         |

The generated row ID is needed when InnoDB must construct its own hidden clustered key because no suitable user-defined key exists.

For 100 million clustered records, the transaction ID and rollback pointer alone represent a theoretical payload of:

\\[ 100000000(6+7)=1.3\text{ GB} \\]

This is not the total MVCC storage overhead. Undo records, pages, indexes and other metadata contribute additional storage.

## **10.3 Undo-based MVCC**

Suppose the current clustered record contains:

```
account_id = 101
balance = 750
DB_TRX_ID = 130
DB_ROLL_PTR = U130
```

The undo record U130 contains information sufficient to reconstruct the prior version.

```
Current record: balance 750, transaction 130
    │
    └── Undo U130
          Reconstruct balance 900, transaction 120
              │
              └── Undo U120
                    Reconstruct balance 1000,
                    transaction 100
```

An old reader may traverse undo information until it reconstructs a visible record version.

Undo records do not necessarily contain complete copies of every row. They contain the information required by InnoDB's rollback and version reconstruction mechanisms.

## **10.4 Insert undo versus update undo**

| Undo category | Purpose                                              |
| ------------- | ---------------------------------------------------- |
| Insert undo   | Undo an uncommitted insertion                        |
| Update undo   | Undo changes and support historical consistent reads |

Insert undo can generally be discarded after commit when it is no longer required for rollback.

Update undo may need to remain available after commit because older read views may still require historical versions.

This explains why committed transactions can continue consuming undo storage.

## **10.5 InnoDB read view**

InnoDB read views conceptually maintain:

```
Creator transaction ID
Active read-write transaction IDs
Lower and upper visibility boundaries
Additional purge-related information
```

A simplified visibility algorithm is:

```
def visible(xid, creator, low, high, active):    if xid == creator:        return True    if xid < low:        return True    if xid >= high:        return False    return xid not in active
```

This is an educational abstraction of InnoDB's read-view rules, not a standalone visibility implementation. The real engine's record and transaction invariants, undo reconstruction and special cases are essential.

In the source code, names such as `m_up_limit_id` and `m_low_limit_id` can be counterintuitive if interpreted as ordinary numeric interval terminology.

## **10.6 Consistent reads versus current reads**

This is one of the most important InnoDB concepts.

### **Consistent nonlocking read**

```
SELECT balance
FROM accounts
WHERE account_id = 101;
```

Under repeatable read, an ordinary consistent read uses the transaction's established read view.

### **Locking read**

```
SELECT balance
FROM accounts
WHERE account_id = 101
FOR UPDATE;
```

This is a locking read that generally works with current data and acquires appropriate locks.

### **Data modification**

```
UPDATE accounts
SET balance = balance - 100
WHERE account_id = 101;
```

Writes also use current-read and locking mechanisms rather than simply modifying whatever historical version an earlier snapshot read returned.

### **InnoDB read paths**

Mixing these two read modes within one repeatable-read transaction can produce behavior that surprises developers expecting a single immutable view for every operation.

## **10.7 InnoDB isolation levels**

| Isolation level  | Principal behavior                          |
| ---------------- | ------------------------------------------- |
| READ UNCOMMITTED | Permits dirty reads                         |
| READ COMMITTED   | Fresh read view for consistent reads        |
| REPEATABLE READ  | Reuses the established consistent-read view |
| SERIALIZABLE     | Stronger locking semantics for reads        |

InnoDB's default isolation level is normally repeatable read.

Next-key locking, which combines record and gap locking, is particularly important for preventing conflicting insertions into protected index ranges.

Gap-lock behavior differs between isolation levels and operation types.

## **10.8 InnoDB purge**

The purge subsystem removes obsolete undo history and performs related cleanup once older versions are no longer required.

A long-running transaction can retain an old read view.

```
Old read view
    → historical versions still needed
    → purge horizon cannot advance sufficiently
    → undo history accumulates
    → additional storage and version traversal
```

Monitor:

```
SHOW ENGINE INNODB STATUS;
```

Look for:

```
History list length
```

History list length is not a direct byte count or an exact count of obsolete row versions. It is an engine-specific indicator of accumulated undo history.

## **10.9 InnoDB source-code investigation**

| Source area                          | Responsibility                    |
| ------------------------------------ | --------------------------------- |
| `storage/innobase/trx/trx0trx.cc`    | Transaction lifecycle             |
| `storage/innobase/trx/trx0sys.cc`    | Transaction system                |
| `storage/innobase/trx/trx0undo.cc`   | Undo management                   |
| `storage/innobase/trx/trx0rec.cc`    | Undo record handling              |
| `storage/innobase/trx/trx0purge.cc`  | Purge processing                  |
| `storage/innobase/read/read0read.cc` | MVCC read views                   |
| `storage/innobase/row/row0vers.cc`   | Historical version reconstruction |
| `storage/innobase/row/row0sel.cc`    | Row selection                     |
| `storage/innobase/lock/lock0lock.cc` | Lock management                   |

Important symbols to investigate include:

```
trx_t
trx_sys_t
ReadView
MVCC
trx_start_low
trx_commit
row_vers_build_for_consistent_read
```

Use the appropriate MySQL 8.4 source tag or branch in the [MySQL source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com).

## **10.10 Cross-engine architectural comparison**

| Capability                 | SQL Server           | PostgreSQL                        | InnoDB                           |
| -------------------------- | -------------------- | --------------------------------- | -------------------------------- |
| Historical version storage | Version store        | Heap tuples                       | Undo history                     |
| Transaction identity       | Transaction IDs      | XIDs                              | Transaction IDs                  |
| Statement snapshot reads   | RCSI                 | Read committed                    | Read committed                   |
| Transaction snapshot reads | Snapshot             | Repeatable read                   | Repeatable-read consistent reads |
| Default isolation          | Read committed       | Read committed                    | Repeatable read                  |
| Serializable mechanism     | Primarily locking    | SSI                               | Primarily locking                |
| Obsolete-version cleanup   | Version cleanup      | VACUUM/pruning                    | Purge                            |
| Transaction source code    | Proprietary          | Open source                       | Open source                      |
| Recovery mechanism         | Transaction log      | WAL                               | Redo and undo                    |
| Long-reader pressure       | Version-store growth | Dead tuples and horizon retention | Undo history retention           |

The key engineering principle is to reason from the actual concurrency-control architecture, not merely the name of the isolation level.

# **11. Commit, rollback, savepoints and version garbage collection**

## **11.1 Commit protocol**

A generic durable commit protocol involves:

StorageLog managerConcurrency controlTransaction managerApplicationStorageLog managerConcurrency controlTransaction managerApplication#chatgpt-mermaid-\_r_5te\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5te\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5te\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5te\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5te\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5te\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5te\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5te\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5te\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5te\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5te\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5te\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5te\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5te\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5te\_ p{margin:0;}#chatgpt-mermaid-\_r_5te\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_5te\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5te\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5te\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5te\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5te\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5te\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5te\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5te\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5te\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5te\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5te\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_5te\_ .labelText,#chatgpt-mermaid-\_r_5te\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5te\_ .loopText,#chatgpt-mermaid-\_r_5te\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5te\_ .sectionTitle,#chatgpt-mermaid-\_r_5te\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5te\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_5te\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5te\_ .noteText,#chatgpt-mermaid-\_r_5te\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5te\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5te\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5te\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5te\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5te\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5te\_ .actor-man circle,#chatgpt-mermaid-\_r_5te\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_5te\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5te\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5te\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5te\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5te\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}COMMITValidate transactionValidation successfulAppend commit informationFlush required logDurableCommit confirmedPublish committed statusRelease resourcesSuccess

The exact ordering and implementation vary by engine.

The essential requirement is that commit acknowledgment, visibility and recovery agree with the engine's durability contract.

## **11.2 Group commit**

Persisting every transaction separately can make storage synchronization a bottleneck.

Suppose a log flush requires 2 milliseconds.

With strictly sequential individual flushes:

\\[ TPS\_{\max}=\frac{1000}{2}=500 \\]

If 20 transactions share one flush:

\\[ TPS\_{\max}=\frac{20(1000)}2=10000 \\]

### **Group commit throughput model**

Log flush latency**2.0 ms**

Transactions per flush**20**

Individual flushes

# **500 TPS**

Idealized group commit

# **10,000 TPS**

Idealized flush-limited model. Actual throughput depends on concurrency, CPU, batching delays, log bandwidth, replication and other bottlenecks.

Group commit amortizes persistence costs across multiple transactions.

It may improve throughput substantially without reducing the durability guarantee, provided all acknowledged transactions have the required log information persisted.

## **11.3 Commit acknowledgment ambiguity**

Consider:

```
Application sends COMMIT
Database commits durably
Network connection fails
Application receives no response
```

The application cannot safely conclude that the transaction rolled back.

The outcome is ambiguous from the client's perspective.

For payment processing, this is a critical failure mode.

A safe design uses:

- Unique business operation identifiers.
- Idempotency keys.
- Durable operation-status records.
- Reconciliation.
- Outcome lookup before repeating an uncertain operation.

A blind retry can otherwise duplicate a financial transaction.

## **11.4 Rollback implementation**

A transaction may modify:

```
Operation 1: Insert payment
Operation 2: Debit account
Operation 3: Credit account
Operation 4: Insert ledger entry
```

A conventional undo-based rollback may process inverse operations in reverse order.

```
Undo operation 4
Undo operation 3
Undo operation 2
Undo operation 1
```

This is necessary when later operations depend on earlier changes.

Different architectures implement rollback differently.

| Architecture              | Rollback mechanism                          |
| ------------------------- | ------------------------------------------- |
| In-place update with undo | Restore previous values                     |
| MVCC append-only versions | Mark or treat aborted versions as invisible |
| Private write set         | Discard unpublished changes                 |
| ADR-style logical revert  | Version-assisted logical rollback           |

MiniDB v0.8 will use private write sets.

This is simpler than production storage-engine rollback but provides a useful foundation for understanding transaction publication.

## **11.5 Savepoints**

A savepoint identifies a position within an active transaction to which partial rollback is possible.

```
BEGIN
    Operation A
    Operation B
    SAVEPOINT S1
    Operation C
    Operation D
    ROLLBACK TO S1
    Operation E
COMMIT
```

### **Savepoint rollback**

Final committed effects: A, B and E. Savepoints are not independent durable commits.

SQL Server syntax:

```
SAVE TRANSACTION S1;

ROLLBACK TRANSACTION S1;
```

PostgreSQL and MySQL syntax:

```
SAVEPOINT S1;

ROLLBACK TO SAVEPOINT S1;

RELEASE SAVEPOINT S1;
```

Lock-release behavior during partial rollback differs between engines.

## **11.6 Version garbage collection**

A historical version can be reclaimed only when no relevant reader or recovery mechanism still needs it.

For our simplified CSN model:

\\[ H=\min(s_1,s_2,\ldots,s_n) \\]

where \\(H\\) is the oldest active snapshot.

For a version with validity interval \\([b,e)\\), it is potentially reclaimable when:

\\[ e\le H \\]

assuming no other retention requirement exists.

### **Version garbage-collection horizon**

Oldest active snapshot**CSN 20**

**Version created at CSN 10**

Valid until CSN 20

Reclaimable

**Version created at CSN 20**

Valid until CSN 30

Retain

**Version created at CSN 30**

Valid until superseded

Retain

The latest version is retained. Production cleanup horizons also account for engine-specific recovery, replication and transaction-status requirements.

## **11.7 Mathematics of version-store growth**

Suppose:

- Updates per second: \\(\lambda\\).
- Average retained version size: \\(b\\).
- Retention duration: \\(t\\).

An approximate retained payload is:

\\[ M=\lambda bt \\]

For 20,000 updates per second, 200 bytes per version and a 30-minute retention window:

\\[ M=20000(200)(1800) \\]

\\[ M=7.2\text{ GB} \\]

### **MVCC history capacity calculator**

Updates per second**20,000**

Average version payload**200 bytes**

Retention window**30 minutes**

Retained versions

# **36.00 million**

Estimated payload

# **7.20 GB**

Steady update rate and complete retention assumed. Excludes compression, page overhead, indexes, logging and concurrent cleanup.

A read-only reporting transaction can therefore cause substantial storage pressure on a high-throughput OLTP system.

## **11.8 PostgreSQL transaction freezing**

PostgreSQL must ensure that old transaction IDs remain interpretable as the XID counter advances.

Freezing establishes that sufficiently old tuple creation transactions are permanently visible for relevant future transaction horizons.

Modern PostgreSQL uses tuple metadata to represent frozen status; freezing should not be understood simply as rewriting every old `xmin` field to a special value.

Monitor transaction ID age:

```
SELECT
    datname,
    age(datfrozenxid) AS xid_age
FROM pg_database
ORDER BY xid_age DESC;
```

Table-level inspection:

```
SELECT
    n.nspname,
    c.relname,
    age(c.relfrozenxid) AS xid_age
FROM pg_class AS c
JOIN pg_namespace AS n
    ON n.oid = c.relnamespace
WHERE c.relkind IN ('r', 'm')
ORDER BY xid_age DESC
LIMIT 20;
```

VACUUM is therefore not merely a performance-maintenance operation. It is also essential to PostgreSQL's long-term transaction-ID correctness.

# **12. Engineering project — MiniDB v0.8 Transaction Manager**

## **12.1 Implementation deliverables**

**MiniDB v0.8 — Transaction Manager Package**

Python 3.10+ · Standard library only · Includes v0.6 and v0.7

Download MiniDB v0.8 ZIP

**Transaction manager source code**

transactions_v08.py

**Automated implementation tests**

test_transactions_v08.py

**All eight automated implementation tests passed.**

I used the actual MiniDB v0.6 optimizer and v0.7 statistics modules from Lesson 27 rather than replacing them with incompatible implementations.

The new transaction subsystem supplies snapshot-consistent relations to the existing optimizer and statistics infrastructure.

## **12.2 MiniDB engineering evolution**

| Version  | Capability                            | Status                     |
| -------- | ------------------------------------- | -------------------------- |
| v0.1     | SQL parsing and binding               | Introduced                 |
| v0.2     | Persistent heap storage               | Introduced                 |
| v0.3     | Persistent B+ tree                    | Introduced                 |
| v0.4     | Buffer pool                           | Introduced                 |
| v0.5     | Physical execution engine             | Introduced                 |
| v0.6     | Cost-based optimizer                  | Preserved                  |
| v0.7     | Statistics and cardinality estimation | Preserved                  |
| **v0.8** | **MVCC transaction manager**          | **Implemented and tested** |
| v0.9     | Lock manager and latches              | Next lesson                |
| v0.10    | WAL and crash recovery                | Planned                    |
| v0.11    | Hardware optimization                 | Planned                    |
| v1.0     | Integrated relational database        | Phase capstone             |

## **12.3 Implementation scope**

MiniDB v0.8 introduces:

- Monotonically allocated transaction identifiers.
- Commit sequence numbers.
- Active transaction table.
- Transaction lifecycle states.
- Statement-level read committed snapshots.
- Transaction-level snapshot isolation.
- Private uncommitted write sets.
- Committed row version chains.
- Read-your-writes semantics.
- Write-conflict detection.
- Commit and rollback.
- Savepoints and partial rollback.
- Deletion tombstones.
- Version garbage collection.
- Snapshot-consistent optimizer integration.

We deliberately defer durable logging and recovery to Lesson 30.

This implementation provides logical transaction semantics in memory. It is not yet a durable ACID database.

## **12.4 Architecture**

\#chatgpt-mermaid-\_r_5vu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5vu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5vu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5vu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5vu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5vu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5vu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5vu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5vu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5vu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5vu\_ p{margin:0;}#chatgpt-mermaid-\_r_5vu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5vu\_ .label text,#chatgpt-mermaid-\_r_5vu\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ .node rect,#chatgpt-mermaid-\_r_5vu\_ .node circle,#chatgpt-mermaid-\_r_5vu\_ .node ellipse,#chatgpt-mermaid-\_r_5vu\_ .node polygon,#chatgpt-mermaid-\_r_5vu\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .rough-node .label text,#chatgpt-mermaid-\_r_5vu\_ .node .label text,#chatgpt-mermaid-\_r_5vu\_ .image-shape .label,#chatgpt-mermaid-\_r_5vu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5vu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .rough-node .label,#chatgpt-mermaid-\_r_5vu\_ .node .label,#chatgpt-mermaid-\_r_5vu\_ .image-shape .label,#chatgpt-mermaid-\_r_5vu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5vu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5vu\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vu\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vu\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5vu\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5vu\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5vu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5vu\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5vu\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5vu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5vu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5vu\_ .icon-shape,#chatgpt-mermaid-\_r_5vu\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5vu\_ .icon-shape p,#chatgpt-mermaid-\_r_5vu\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5vu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5vu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5vu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5vu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5vu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5vu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5vu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5vu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5vu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5vu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5vu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5vu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5vu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5vu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5vu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .node rect,#chatgpt-mermaid-\_r_5vu\_ .node circle,#chatgpt-mermaid-\_r_5vu\_ .node ellipse,#chatgpt-mermaid-\_r_5vu\_ .node polygon,#chatgpt-mermaid-\_r_5vu\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5vu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5vu\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5vu\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5vu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5vu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application transactionTransaction manager v0.8Active transaction tableSnapshot and commit clockPrivate write setWrite conflict validationCommitted MVCC versionstoreTransaction-visible relationStatistics v0.7Optimizer v0.6Reference executionAtomic commit publicationVersion garbage collector

The v0.8 implementation is a separate in-memory transaction layer. It does not yet modify the persistent heap-page format introduced in Lesson 22.

## **12.5 Transaction data structures**

The actual implementation defines:

```
from dataclasses import dataclass, field@dataclass(frozen=True)class Version:    csn: int    xid: int    row: dict | None@dataclassclass Transaction:    xid: int    snapshot: int    isolation: str    state: str = "ACTIVE"    writes: dict = field(        default_factory=dict    )    bases: dict = field(        default_factory=dict    )    savepoints: list = field(        default_factory=list    )    statement_csn: int | None = None    commit_csn: int | None = None
```

The `Version` object represents a committed row version.

A `None` row represents a deletion tombstone.

The `Transaction` object contains its snapshot and private changes.

The `bases` dictionary records the committed version against which each staged write was constructed.

## **12.6 Global transaction manager**

```
from threading import RLockclass Database:    def __init__(self):        self.clock = 0        self.next_xid = 1        self.tables = {}        self.active = {}        self.mu = RLock()
```

The storage representation is:

```
Database
├── clock
├── next_xid
├── active transactions
└── tables
    └── accounts
        ├── key 101
        │   ├── Version CSN 30
        │   ├── Version CSN 20
        │   └── Version CSN 10
        └── key 202
            ├── Version CSN 25
            └── Version CSN 10
```

Version chains are ordered from newest to oldest.

A global reentrant lock protects transaction metadata, snapshot acquisition and commit publication.

This is a deliberate simplification. A production database would need much finer-grained synchronization.

## **12.7 Begin transaction**

```
def begin(self, isolation="SNAPSHOT"):    if isolation not in (        "SNAPSHOT",        "READ_COMMITTED"    ):        raise ValueError(            "unsupported isolation"        )    with self.mu:        t = Transaction(            self.next_xid,            self.clock,            isolation        )        self.next_xid += 1        self.active[t.xid] = t        return t
```

Suppose the current committed clock is 100.

```
T1 begins:
    xid = 501
    snapshot = 100

T2 begins:
    xid = 502
    snapshot = 100
```

Both transactions can read the same committed historical state.

Their transaction identifiers differ, but their snapshots are identical.

## **12.8 Snapshot boundary selection**

```
def boundary(self, t):    if t.isolation == "SNAPSHOT":        return t.snapshot    if t.statement_csn is None:        return self.clock    return t.statement_csn
```

The two supported isolation modes behave differently.

| Mode           | Snapshot lifetime                                              |
| -------------- | -------------------------------------------------------------- |
| SNAPSHOT       | Entire transaction                                             |
| READ_COMMITTED | Explicit statement context, or individual operation outside it |

The statement context is implemented using a Python context manager.

```
with db.statement(tx):    accounts = db.scan(        tx,        "accounts"    )    payments = db.scan(        tx,        "payments"    )
```

Both scans use the same statement boundary.

This is particularly important when constructing a multi-relation query.

## **12.9 Version lookup**

The committed version lookup is conceptually:

```
def version(self, table, key, s):    return next(        (            v            for v in self.tables[                table            ].get(key, [])            if v.csn <= s        ),        None    )
```

Because chains are sorted newest first, the first version satisfying the snapshot boundary is the visible committed version.

The lookup complexity is:

\\[ O(k) \\]

where \\(k\\) is the number of examined versions.

A more advanced implementation could maintain a version index or use a data structure that supports binary search by commit sequence.

## **12.10 Read-your-writes implementation**

```
def read(self, t, table, key):    with self.mu:        self.check(t)        k = (table, key)        if k in t.writes:            return deepcopy(                t.writes[k]            )        v = self.version(            table,            key,            self.boundary(t)        )        return (            deepcopy(v.row)            if v else None        )
```

Read precedence:

\#chatgpt-mermaid-\_r_61h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_61h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_61h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_61h\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_61h\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_61h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_61h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_61h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_61h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_61h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_61h\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_61h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_61h\_ p{margin:0;}#chatgpt-mermaid-\_r_61h\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_61h\_ .label text,#chatgpt-mermaid-\_r_61h\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ .node rect,#chatgpt-mermaid-\_r_61h\_ .node circle,#chatgpt-mermaid-\_r_61h\_ .node ellipse,#chatgpt-mermaid-\_r_61h\_ .node polygon,#chatgpt-mermaid-\_r_61h\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .rough-node .label text,#chatgpt-mermaid-\_r_61h\_ .node .label text,#chatgpt-mermaid-\_r_61h\_ .image-shape .label,#chatgpt-mermaid-\_r_61h\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_61h\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .rough-node .label,#chatgpt-mermaid-\_r_61h\_ .node .label,#chatgpt-mermaid-\_r_61h\_ .image-shape .label,#chatgpt-mermaid-\_r_61h\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_61h\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_61h\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_61h\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_61h\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_61h\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_61h\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_61h\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_61h\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_61h\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_61h\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_61h\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_61h\_ .icon-shape,#chatgpt-mermaid-\_r_61h\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_61h\_ .icon-shape p,#chatgpt-mermaid-\_r_61h\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_61h\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_61h\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_61h\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_61h\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_61h\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_61h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_61h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_61h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_61h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_61h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_61h\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_61h\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_61h\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_61h\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_61h\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .node rect,#chatgpt-mermaid-\_r_61h\_ .node circle,#chatgpt-mermaid-\_r_61h\_ .node ellipse,#chatgpt-mermaid-\_r_61h\_ .node polygon,#chatgpt-mermaid-\_r_61h\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_61h\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_61h\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_61h\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_61h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_61h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read keyPrivate write exists?Deletion tombstone?Row absentReturn own uncommitted rowFind committed versionVisible version exists?Deletion tombstone?Return snapshot-visible rowYesYesNoNoNoYesYesNo

The implementation copies returned row data so ordinary callers cannot accidentally mutate the committed row through a returned Python dictionary.

## **12.11 Private write sets**

Suppose T1 modifies account 101.

```
row = db.read(    t1,    "accounts",    101)row["balance"] -= 100db.write(    t1,    "accounts",    101,    row)
```

The new value is staged in:

```
t1.writes[("accounts", 101)]
```

The global committed version store is unchanged.

### **Private writes before commit**

Rollback can discard the private write set without restoring global data.

The trade-off is that large transactions may consume substantial private memory.

## **12.12 Write-conflict validation**

When a transaction stages its first write to a key, MiniDB records the version's base CSN.

Suppose:

```
Account 101 current CSN = 10

T1 stages write based on CSN 10
T2 stages write based on CSN 10
```

T1 commits:

```
Account 101 current CSN = 11
```

T2 attempts to commit.

Validation compares:

\\[ \text{base CSN}=10 \\]

\\[ \text{current CSN}=11 \\]

Because they differ, T2 is rejected.

```
for (table, key), base in t.bases.items():    chain = self.tables[        table    ].get(key, [])    current = (        chain[0].csn        if chain else 0    )    if current != base:        self.finish(            t,            "ABORTED"        )        raise Conflict(            (table, key)        )
```

This is optimistic write-conflict detection.

It is sufficient to reject overlapping stale writes in our snapshot-isolation implementation.

It does not detect every stale application-level read under read committed, nor does it detect cross-row write skew.

## **12.13 Commit publication**

The simplified commit algorithm is:

```
def commit(self, t):    with self.mu:        self.check(t)        # Validate all staged writes.        for (table, key), base in (            t.bases.items()        ):            chain = self.tables[                table            ].get(key, [])            current = (                chain[0].csn                if chain else 0            )            if current != base:                self.finish(                    t,                    "ABORTED"                )                raise Conflict(                    (table, key)                )        t.state = "COMMITTING"        if t.writes:
```

All writes belonging to a committing transaction receive the same CSN.

The synchronization boundary prevents another ordinary reader from observing only part of a normally completing commit.

Read-only transactions do not increment the commit clock.

This implementation does not guarantee recovery from process termination, allocation failures or unexpected exceptions during publication.

Those limitations are central to our upcoming WAL and recovery lesson.

## **12.14 Rollback**

```
def rollback(self, t):    with self.mu:        self.check(t)        self.finish(            t,            "ABORTED"        )
```

Resource cleanup:

```
def finish(self, t, state):    t.state = state    self.active.pop(t.xid)    t.writes.clear()    t.bases.clear()    t.savepoints.clear()
```

Since uncommitted writes are private, rollback does not need to traverse global committed row versions.

## **12.15 Savepoint implementation**

A savepoint stores copies of the transaction's private write metadata.

```
def savepoint(self, t, name):    with self.mu:        self.check(t)        t.savepoints.append(            (                name,                deepcopy(t.writes),                dict(t.bases)            )        )
```

Rollback to a savepoint restores those copies and discards later savepoints.

This is straightforward but expensive for large write sets.

If a transaction has \\(W\\) staged writes and creates \\(S\\) full-copy savepoints, worst-case retained savepoint storage is approximately:

\\[ O(SW) \\]

Production engines typically use undo positions or other incremental mechanisms instead of copying an entire transaction write set at each savepoint.

## **12.16 Garbage collection**

The implemented vacuum algorithm identifies the oldest active transaction's starting snapshot.

```
horizon = min(    (        t.snapshot        for t in self.active.values()    ),    default=self.clock)
```

For each version chain, it retains:

1. Every version newer than the horizon.
2. The newest version at or before the horizon.

All older versions can be removed in this simplified model.

Example:

```
Before cleanup:

CSN 50 → CSN 40 → CSN 30 → CSN 20 → CSN 10

Oldest snapshot = 35

After cleanup:

CSN 50 → CSN 40 → CSN 30
```

The reader at snapshot 35 still sees CSN 30.

Readers with newer snapshots can observe CSN 40 or 50.

The implementation conservatively retains history for active read-committed transactions using their original starting boundary. This may retain more history than necessary but avoids premature removal.

Deletion tombstones remain as the newest versions. Complete tombstone reclamation is deferred.

## **12.17 Integrating MiniDB v0.7 statistics**

The v0.8 transaction manager provides a `relation()` adapter.

```
with db.statement(tx):    relation = db.relation(        tx,        table="accounts",        alias="a",        columns=[            "account_id",            "balance"        ]    )
```

This materializes the transaction-visible rows into a relation compatible with the v0.6 optimizer.

The v0.7 statistics module can then analyze that relation.

```
from statistics_v07 import (    TableStats,    prepare)from optimizer_v06 import (    Optimizer,    reference_rows)with db.statement(tx):    relation = db.relation(        tx,        "accounts",        "a",        ["account_id", "balance"]    )    statistics = TableStats.analyze(        relation.scan(),        relation.ndv.keys()    )    relations, edges = prepare(        [relation],        [],        {"a": statistics}    )    optimizer = Optimizer(        relations,        edges    )
```

The resulting query operates on the transaction-visible relation.

This is a genuine integration with the earlier optimizer and statistics modules.

However, production databases do not normally materialize entire visible relations and rebuild statistics for every query. This adapter is designed for correctness demonstrations rather than scalable execution.

## **12.18 Actual automated implementation results**

I executed the new module and its integration tests during this session.

## **Implementation test results**

8 passed / 8

**test_visibility**

Snapshot visibility and read-your-writes

PASS

**test_rc**

Statement-level read committed visibility

PASS

**test_conflict**

Conflicting write rejection

PASS

**test_savepoint**

Partial transaction rollback

PASS

**test_skew**

Reproduction of snapshot write skew

PASS

**test_gc_delete**

Deletion visibility and version cleanup

PASS

**test_optimizer**

v0.6/v0.7 snapshot integration

PASS

**test_rollback**

Discarding uncommitted writes

PASS

The write-skew test passes because it successfully reproduces the anomaly expected under snapshot isolation—not because MiniDB prevents write skew.

The tests use deterministic interleaving of transaction operations. They are not exhaustive multithreaded stress tests.

## **12.19 Run the implementation**

```
unzip minidb_v08.zip -d minidb_v08

cd minidb_v08

python3 test_transactions_v08.py
```

The observed result was:

```
test_conflict ... ok
test_gc_delete ... ok
test_optimizer ... ok
test_rc ... ok
test_rollback ... ok
test_savepoint ... ok
test_skew ... ok
test_visibility ... ok

Ran 8 tests

OK
```

Package structure:

```
minidb_v08/
├── optimizer_v06.py
├── statistics_v07.py
├── transactions_v08.py
└── test_transactions_v08.py
```

## **12.20 Implementation limitations**

| Capability                      | Status                         |
| ------------------------------- | ------------------------------ |
| Transaction identifiers         | Implemented                    |
| Commit sequence numbers         | Implemented                    |
| Active transaction tracking     | Implemented                    |
| Snapshot isolation              | Implemented for teaching model |
| Statement-level read committed  | Implemented                    |
| Private writes                  | Implemented                    |
| Optimistic write validation     | Implemented                    |
| Savepoints                      | Implemented                    |
| Version cleanup                 | Implemented                    |
| Optimizer integration           | Tested                         |
| Serializable isolation          | Not implemented                |
| Fine-grained lock manager       | Lesson 29                      |
| Deadlock detection              | Lesson 29                      |
| WAL and crash recovery          | Lesson 30                      |
| Durable commit                  | Not implemented                |
| Persistent heap integration     | Not implemented                |
| Full SQL constraint enforcement | Not implemented                |
| Multithreaded stress validation | Not performed                  |

The principal architectural decision was to use an in-memory MVCC layer with a global synchronization boundary. It allows us to study transaction semantics independently of persistent page modification, fine-grained locking and crash recovery.

# **13. Execution plans and transaction diagnostics**

## **13.1 Why transaction internals matter to performance engineering**

In Lessons 1–20, we concentrated heavily on execution plans.

However, a query can have an excellent physical execution plan and still perform poorly because of transaction-related conditions.

Consider:

```
Index Seek
Estimated rows: 1
Actual rows:    1

Logical reads:  3
CPU time:       1 ms
Elapsed time:   15,000 ms
```

The plan's access method and cardinality estimate are excellent.

The elapsed time may be dominated by:

- Lock waits.
- Transaction conflicts.
- Version traversal.
- Log flush latency.
- Synchronous replication.
- Transaction-related resource contention.

### **Identical plan, different runtime conditions**

Illustrative elapsed-time decomposition

**Uncontended execution**

**Blocked execution**

Execution work

Waiting

Execution plans must be correlated with runtime transaction and wait information.

## **13.2 SQL Server transaction diagnostics**

### **Find long-running transactions**

```
SELECT
    at.transaction_id,
    st.session_id,
    at.transaction_begin_time,
    DATEDIFF(
        SECOND,
        at.transaction_begin_time,
        SYSDATETIME()
    ) AS transaction_age_seconds,
    at.transaction_state
FROM sys.dm_tran_active_transactions AS at
JOIN sys.dm_tran_session_transactions AS st
    ON st.transaction_id = at.transaction_id
ORDER BY transaction_age_seconds DESC;
```

### **Inspect blocking**

```
SELECT
    session_id,
    blocking_session_id,
    wait_type,
    wait_time,
    wait_resource,
    status,
    cpu_time,
    total_elapsed_time,
    logical_reads
FROM sys.dm_exec_requests
WHERE session_id <> @@SPID;
```

### **Inspect transaction log usage**

```
SELECT
    transaction_id,
    database_id,
    database_transaction_log_record_count,
    database_transaction_log_bytes_used,
    database_transaction_log_bytes_reserved
FROM sys.dm_tran_database_transactions;
```

### **Inspect active snapshot transactions**

```
SELECT
    transaction_id,
    transaction_sequence_num,
    first_snapshot_sequence_num,
    elapsed_time_seconds,
    max_version_chain_traversed,
    average_version_chain_traversed
FROM sys.dm_tran_active_snapshot_database_transactions
ORDER BY elapsed_time_seconds DESC;
```

This last DMV is especially useful for correlating long-lived snapshot transactions with version-chain traversal.

### **Inspect version-store space**

```
SELECT
    DB_NAME(database_id) AS database_name,
    reserved_page_count,
    reserved_space_kb
FROM sys.dm_tran_version_store_space_usage;
```

For ADR-enabled databases, investigate persistent version-store statistics separately.

## **13.3 PostgreSQL transaction diagnostics**

### **Long-running transactions**

```
SELECT
    pid,
    usename,
    state,
    xact_start,
    now() - xact_start AS transaction_age,
    backend_xid,
    backend_xmin,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE xact_start IS NOT NULL
ORDER BY xact_start;
```

Pay particular attention to:

```
idle in transaction
```

An idle transaction may retain locks or visibility horizons even though it is not actively executing SQL.

### **Identify blocking sessions**

```
SELECT
    pid,
    pg_blocking_pids(pid) AS blockers,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE cardinality(
    pg_blocking_pids(pid)
) > 0;
```

### **Inspect dead tuples and vacuum activity**

```
SELECT
    schemaname,
    relname,
    n_live_tup,
    n_dead_tup,
    n_tup_upd,
    n_tup_hot_upd,
    last_vacuum,
    last_autovacuum
FROM pg_stat_user_tables
ORDER BY n_dead_tup DESC;
```

`n_live_tup` and `n_dead_tup` are estimates.

### **Correlate with execution plans**

```
EXPLAIN (
    ANALYZE,
    BUFFERS,
    WAL
)
SELECT *
FROM accounts
WHERE account_id = 101;
```

An index-only scan can require heap fetches when visibility-map information is insufficient to establish that relevant heap pages are all-visible.

Consequently, MVCC cleanup and visibility-map maintenance can directly affect index-only scan performance.

## **13.4 MySQL InnoDB transaction diagnostics**

### **Inspect active transactions**

```
SELECT
    trx_id,
    trx_state,
    trx_started,
    trx_wait_started,
    trx_mysql_thread_id,
    trx_rows_locked,
    trx_rows_modified,
    trx_isolation_level,
    trx_query
FROM information_schema.innodb_trx
ORDER BY trx_started;
```

### **Inspect data-lock waits**

```
SELECT *
FROM performance_schema.data_lock_waits;
```

### **Inspect held data locks**

```
SELECT
    ENGINE_TRANSACTION_ID,
    OBJECT_SCHEMA,
    OBJECT_NAME,
    INDEX_NAME,
    LOCK_TYPE,
    LOCK_MODE,
    LOCK_STATUS,
    LOCK_DATA
FROM performance_schema.data_locks;
```

### **Inspect transaction and purge activity**

```
SHOW ENGINE INNODB STATUS;
```

### **Correlate with actual execution**

```
EXPLAIN ANALYZE
SELECT *
FROM accounts
WHERE account_id = 101;
```

A simple primary-key lookup can require additional undo reconstruction when executed using an old read view.

The execution plan may not fully expose that internal version traversal as a separate physical operator.

## **13.5 Diagnostic decision matrix**

| Observation                          | Likely investigation                    |
| ------------------------------------ | --------------------------------------- |
| Low CPU, high elapsed time           | Blocking and waits                      |
| High commit latency                  | Log persistence and replication         |
| Growing SQL Server version store     | Old snapshot transactions               |
| Growing PostgreSQL dead tuples       | Vacuum and retained visibility horizons |
| Growing InnoDB history list          | Long read views and purge lag           |
| Frequent serialization failures      | Concurrent dependency conflicts         |
| Frequent snapshot update conflicts   | Hot-row concurrent writes               |
| Slow rollback                        | Undo volume and recovery architecture   |
| Poor index-only scan performance     | Visibility-map coverage                 |
| Accurate cardinality but slow lookup | Version traversal, waits or storage     |

# **14. Enterprise banking scenarios and practical laboratories**

All laboratories should be executed in a dedicated test database, using separate sessions where indicated.

The expected outcomes below are derived from the relevant isolation semantics. I executed the Python implementation tests, but did not run these SQL laboratories against live SQL Server, PostgreSQL or MySQL instances.

## **14.1 Laboratory 01 — Common banking schema**

```
CREATE TABLE l28_accounts (
    account_id BIGINT PRIMARY KEY,
    balance_units BIGINT NOT NULL,
    CHECK (balance_units >= 0)
);

INSERT INTO l28_accounts (
    account_id,
    balance_units
)
VALUES
    (101, 100000),
    (202, 50000);
```

We use integer monetary units for simplicity.

Assuming one unit equals one cent:

```
Account 101 = $1,000
Account 202 =   $500
Total       = $1,500
```

Create an approver table:

```
CREATE TABLE l28_approvers (
    approver_id INT PRIMARY KEY,
    on_duty INT NOT NULL,
    CHECK (on_duty IN (0, 1))
);

INSERT INTO l28_approvers
VALUES
    (1, 1),
    (2, 1);
```

## **14.2 Laboratory 02 — Dirty reads in SQL Server**

Session A:

```
BEGIN TRANSACTION;

UPDATE l28_accounts
SET balance_units = 50000
WHERE account_id = 101;

-- Leave transaction open.
```

Session B:

```
SET TRANSACTION ISOLATION LEVEL
    READ UNCOMMITTED;

SELECT balance_units
FROM l28_accounts
WHERE account_id = 101;
```

Session A:

```
ROLLBACK TRANSACTION;
```

Session B:

```
SELECT balance_units
FROM l28_accounts
WHERE account_id = 101;
```

Under the intended simple dirty-read scenario, Session B can observe the uncommitted 50,000 value before the rollback, followed by the original 100,000.

This demonstrates why `NOLOCK` and read uncommitted are inappropriate for correctness-sensitive financial reporting.

## **14.3 Laboratory 03 — PostgreSQL snapshot visibility**

Session A:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT balance_units
FROM l28_accounts
WHERE account_id = 101;
```

Session B:

```
BEGIN;

UPDATE l28_accounts
SET balance_units = balance_units - 10000
WHERE account_id = 101;

COMMIT;
```

Session A:

```
SELECT balance_units
FROM l28_accounts
WHERE account_id = 101;

COMMIT;
```

Expected:

| Observation                 | Balance units |
| --------------------------- | ------------- |
| Session A first read        | 100,000       |
| Session B committed balance | 90,000        |
| Session A second read       | 100,000       |
| New transaction read        | 90,000        |

The transaction-level snapshot preserves the original view.

## **14.4 Laboratory 04 — MySQL consistent versus current reads**

Reset account 101 to 100,000 units before starting.

Session A:

```
SET TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

START TRANSACTION;

SELECT balance_units
FROM l28_accounts
WHERE account_id = 101;
```

Session B:

```
START TRANSACTION;

UPDATE l28_accounts
SET balance_units = 90000
WHERE account_id = 101;

COMMIT;
```

Session A:

```
SELECT balance_units
FROM l28_accounts
WHERE account_id = 101;
```

Expected ordinary consistent-read result:

```
100000
```

Then:

```
SELECT balance_units
FROM l28_accounts
WHERE account_id = 101
FOR UPDATE;
```

Expected current-read result:

```
90000
```

Finish:

```
ROLLBACK;
```

This laboratory demonstrates the distinction between an established consistent-read view and a locking current read.

## **14.5 Laboratory 05 — PostgreSQL write skew**

Reset both approvers to on duty.

Session A:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT SUM(on_duty)
FROM l28_approvers;
```

Session B:

```
BEGIN ISOLATION LEVEL REPEATABLE READ;

SELECT SUM(on_duty)
FROM l28_approvers;
```

Both observe two available approvers.

Session A:

```
UPDATE l28_approvers
SET on_duty = 0
WHERE approver_id = 1;
```

Session B:

```
UPDATE l28_approvers
SET on_duty = 0
WHERE approver_id = 2;
```

Commit both.

```
SELECT SUM(on_duty)
FROM l28_approvers;
```

Expected result:

```
0
```

The invariant has been violated.

Repeat the experiment using:

```
BEGIN ISOLATION LEVEL SERIALIZABLE;
```

Under the same conflicting interleaving, PostgreSQL's SSI mechanism should reject a transaction rather than allow the nonserializable history to commit successfully.

The failure may occur during a statement or commit.

## **14.6 Laboratory 06 — Savepoint rollback**

PostgreSQL and MySQL:

```
START TRANSACTION;

UPDATE l28_accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;

SAVEPOINT after_debit;

UPDATE l28_accounts
SET balance_units = balance_units + 1000
WHERE account_id = 202;

ROLLBACK TO SAVEPOINT after_debit;

SELECT *
FROM l28_accounts;

ROLLBACK;
```

Observe that the credit is undone while the debit remains part of the active transaction.

The final rollback undoes the entire transaction.

For SQL Server, replace the savepoint commands with:

```
SAVE TRANSACTION after_debit;

ROLLBACK TRANSACTION after_debit;
```

This is a demonstration of partial rollback, not a recommended financial transfer design.

## **14.7 Laboratory 07 — MiniDB financial transfer**

```
from transactions_v08 import Databasedb = Database()db.create_table("accounts")seed = db.begin()db.write(    seed,    "accounts",    101,    {        "account_id": 101,        "balance": 100000    })db.write(    seed,    "accounts",    202,    {        "account_id": 202,        "balance": 50000    })db.commit(seed)
```

Implement a transfer:

```
def transfer(    db,    source_id,    target_id,    amount):    if amount <= 0:        raise ValueError(            "Amount must be positive"        )    if source_id == target_id:        raise ValueError(            "Accounts must differ"        )    tx = db.begin("SNAPSHOT")    try:        source = db.read(            tx,            "accounts",            source_id        )        target = db.read(            tx,            "accounts",            target_id        )        if source is None or target is None:            raise ValueError(                "Account not found"
```

Run:

```
transfer(    db,    101,    202,    10000)reader = db.begin()rows = db.scan(    reader,    "accounts")print(rows)print(    sum(r["balance"] for r in rows))db.commit(reader)
```

Expected:

```
Account 101: 90000
Account 202: 60000

Total: 150000
```

The total monetary value is preserved.

The example does not include a durable ledger, currency validation, payment idempotency or crash recovery.

## **14.8 Laboratory 08 — Version retention and garbage collection**

```
old_reader = db.begin("SNAPSHOT")for i in range(100):    writer = db.begin()    row = db.read(        writer,        "accounts",        101    )    row["balance"] += 1    db.write(        writer,        "accounts",        101,        row    )    db.commit(writer)
```

Inspect the version chain:

```
print(    len(        db.tables["accounts"][101]    ))
```

Attempt cleanup:

```
print(db.vacuum())
```

The old reader still requires a historical version.

Now finish the old transaction:

```
db.commit(old_reader)print(db.vacuum())print(    len(        db.tables["accounts"][101]    ))
```

The chain should shrink to the newest version when no other active transaction retains older history.

This laboratory connects snapshot lifetime directly to version-store retention.

## **14.9 Banking case study — Concurrent withdrawals**

Initial balance: $100.

Two concurrent requests attempt to withdraw $80 each.

Under an unsafe read-modify-write implementation, both requests may independently conclude that sufficient funds exist.

A suitable atomic update pattern is:

```
UPDATE accounts
SET balance_units = balance_units - @amount
WHERE account_id = @account_id
  AND balance_units >= @amount;
```

Then inspect the affected-row count.

| Outcome              | Interpretation                          |
| -------------------- | --------------------------------------- |
| One row affected     | Withdrawal condition satisfied          |
| Zero rows affected   | Missing account or insufficient balance |
| Transaction conflict | Retry or reject according to policy     |

For a single-account balance constraint, this is often preferable to reading a balance into application memory and later writing an absolute value.

For multi-account transfers, ledger posting and aggregate limits, additional transaction coordination is required.

## **14.10 Banking case study — Customer credit exposure**

Suppose a customer has a combined credit limit of $100,000 across multiple facilities.

Current exposure:

```
Facility A: $40,000
Facility B: $40,000

Total:      $80,000
```

Two concurrent transactions each request an additional $15,000 on different facilities.

### **Cross-row credit limit write skew**

Both requests evaluate the original $80,000 snapshot.

Approve facility A increase of $15,000

Approve facility B increase of $15,000

Combined committed exposure

# **$110,000**

$0Credit limit: $100,000$120,000

Limit exceeded by $10,000

Each transaction individually sees:

\\[ 80000+15000=95000 \\]

Both appear valid.

Combined:

\\[ 80000+15000+15000=110000 \\]

The credit limit is violated by $10,000.

Possible solutions include serializable isolation, locking a shared customer-level credit-limit record or maintaining an atomically updated exposure aggregate.

The appropriate design depends on contention, throughput and business invariants.

## **14.11 Banking case study — Double-entry ledger**

For a valid double-entry journal:

\\[ \sum \text{debits} = \sum \text{credits} \\]

A robust posting transaction should coordinate:

\#chatgpt-mermaid-\_r_6e1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6e1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6e1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6e1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6e1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6e1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6e1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6e1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6e1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6e1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6e1\_ p{margin:0;}#chatgpt-mermaid-\_r_6e1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6e1\_ .label text,#chatgpt-mermaid-\_r_6e1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ .node rect,#chatgpt-mermaid-\_r_6e1\_ .node circle,#chatgpt-mermaid-\_r_6e1\_ .node ellipse,#chatgpt-mermaid-\_r_6e1\_ .node polygon,#chatgpt-mermaid-\_r_6e1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .rough-node .label text,#chatgpt-mermaid-\_r_6e1\_ .node .label text,#chatgpt-mermaid-\_r_6e1\_ .image-shape .label,#chatgpt-mermaid-\_r_6e1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6e1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .rough-node .label,#chatgpt-mermaid-\_r_6e1\_ .node .label,#chatgpt-mermaid-\_r_6e1\_ .image-shape .label,#chatgpt-mermaid-\_r_6e1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6e1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6e1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6e1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6e1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6e1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6e1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_6e1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6e1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6e1\_ .icon-shape,#chatgpt-mermaid-\_r_6e1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_6e1\_ .icon-shape p,#chatgpt-mermaid-\_r_6e1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_6e1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6e1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_6e1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6e1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6e1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6e1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6e1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6e1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6e1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6e1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6e1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .node rect,#chatgpt-mermaid-\_r_6e1\_ .node circle,#chatgpt-mermaid-\_r_6e1\_ .node ellipse,#chatgpt-mermaid-\_r_6e1\_ .node polygon,#chatgpt-mermaid-\_r_6e1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6e1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6e1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6e1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6e1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment requestValidate operation identityBegin database transactionValidate available fundsUpdate account stateInsert debit ledger entryInsert credit ledger entryValidate posting invariantsInsert outbox eventCommitPublish eventasynchronously

The account update, journal entries and outbox record should commit together when they belong to the same database transaction boundary.

External payment-network interactions require separate failure-handling and reconciliation strategies.

## **14.12 Banking case study — End-of-day reporting**

A reporting transaction scans millions of ledger records over several hours.

Meanwhile, the OLTP system continues processing updates.

Potential consequences:

| Engine      | Potential effect                                    |
| ----------- | --------------------------------------------------- |
| SQL Server  | Version-store retention and growth                  |
| PostgreSQL  | Delayed dead-tuple cleanup and retained horizons    |
| InnoDB      | Undo history accumulation                           |
| All engines | Additional storage, memory and operational pressure |

Possible architectural responses include:

- Dedicated analytical replicas where suitable.
- CDC-fed reporting databases.
- Consistent reporting cutoffs.
- Shorter transaction lifetimes.
- Immutable ledger-based reporting.
- Carefully managed snapshot retention.

A financial report must preserve its required accounting cutoff. Simply splitting a consistent report into unrelated read-committed queries can change its financial meaning.

# **15. Production readiness and architectural decisions**

## **15.1 Transaction isolation decision matrix**

| Workload                   | Suitable starting point                 | Additional controls            |
| -------------------------- | --------------------------------------- | ------------------------------ |
| Simple point lookup        | Read committed                          | Appropriate indexes            |
| Customer account display   | Committed or snapshot read              | Freshness requirements         |
| Single-row withdrawal      | Atomic conditional update               | Check affected rows            |
| Multi-account transfer     | Transaction with coordinated writes     | Ledger and idempotency         |
| Cross-account credit limit | Serializable or shared guard record     | Retry handling                 |
| Payment approval           | Explicit business invariant enforcement | Audit and authorization        |
| Long analytical report     | Consistent snapshot where needed        | Retention and replica strategy |
| Batch reconciliation       | Defined consistent cutoff               | Restartability                 |
| High-contention counters   | Atomic updates or specialized design    | Hot-key mitigation             |
| Financial journal posting  | Atomic database transaction             | Debit-credit validation        |

Do not choose isolation levels purely according to which one has the highest benchmark throughput.

Choose the weakest mechanism that demonstrably preserves the required business invariants under all relevant concurrent histories.

## **15.2 Retryable transaction failures**

| Engine     | Typical failure          | Identifier     |
| ---------- | ------------------------ | -------------- |
| SQL Server | Deadlock victim          | 1205           |
| SQL Server | Snapshot update conflict | 3960           |
| PostgreSQL | Serialization failure    | SQLSTATE 40001 |
| PostgreSQL | Deadlock detected        | SQLSTATE 40P01 |
| MySQL      | Deadlock                 | 1213           |
| MySQL      | Lock wait timeout        | 1205           |

Not every transaction error should be retried.

Lock timeout behavior and transaction rollback scope differ by engine and configuration.

A retry policy should distinguish transient concurrency failures from permanent business errors such as insufficient funds, invalid account status or violated authorization rules.

## **15.3 Application transaction context**

For .NET applications, a transaction context may involve:

```
HTTP request
    → Application service
    → DbContext / DbConnection
    → DbTransaction
    → Database transaction
```

An illustrative EF Core transaction pattern:

```
await using var transaction =
    await db.Database.BeginTransactionAsync(
        System.Data.IsolationLevel.Serializable,
        cancellationToken);

try
{
    // Read and validate business invariants.

    // Modify account and ledger entities.

    await db.SaveChangesAsync(
        cancellationToken);

    await transaction.CommitAsync(
        cancellationToken);
}
catch
{
    await transaction.RollbackAsync(
        CancellationToken.None);

    throw;
}
```

In production, coordinate this with the provider's execution strategy, retry policy and transaction ownership.

A retry should recreate the complete unit of work, including any reads used to make business decisions.

External side effects should not be repeated blindly.

## **15.4 Transaction engineering anti-patterns**

| Anti-pattern                                             | Consequence                             |
| -------------------------------------------------------- | --------------------------------------- |
| Using NOLOCK for financial correctness                   | Dirty or otherwise inconsistent results |
| Holding a transaction open during user input             | Long lock and version retention         |
| Calling slow external APIs inside a database transaction | Extended resource ownership             |
| Treating snapshot isolation as serializable              | Write-skew exposure                     |
| Reading balances and writing stale absolute values       | Lost updates                            |
| Retrying only the final failed statement                 | Invalid prior assumptions               |
| Ignoring affected-row counts                             | Undetected conditional-update failure   |
| Treating nested commits as independent commits           | Incorrect durability assumptions        |
| Assuming rollback reverses external effects              | Integration inconsistency               |
| Ignoring old read-only transactions                      | Version accumulation                    |
| Treating transaction IDs as commit timestamps            | Incorrect visibility reasoning          |
| Reusing failed transaction contexts                      | Invalid transaction state               |
| Assuming a network error means rollback                  | Duplicate business operations           |
| Disabling cleanup without understanding horizons         | Storage growth and engine risks         |

## **15.5 Production readiness checklist**

**Transaction architecture readiness**

0 / 16

Every critical business invariant has an explicit enforcement mechanism.

Isolation levels are selected using concurrency requirements.

Transactions have clearly defined ownership and boundaries.

Financial operations use exact monetary representations.

Concurrent updates are protected against lost updates.

Cross-row invariants are protected against write skew.

Commit ambiguity is handled using idempotency and outcome lookup.

Deadlock and serialization retries are bounded.

Failed transactions are rolled back and cleaned up.

Connection pooling does not leak transaction state.

External calls do not unnecessarily extend transaction lifetime.

Long-running and idle transactions are monitored.

Version-store, undo and vacuum pressure are monitored.

Durability and replication settings match financial requirements.

Crash recovery and failure scenarios are tested.

Financial correctness is validated independently of execution performance.

This is a production engineering checklist, not a knowledge assessment.

## **15.6 Recommended observability metrics**

| Metric                     | Engineering purpose                |
| -------------------------- | ---------------------------------- |
| Active transaction count   | Concurrent transaction pressure    |
| Transaction age            | Long-running transaction detection |
| Commit rate                | Transaction throughput             |
| Rollback rate              | Failure and conflict trends        |
| Commit latency P95/P99     | Durability-path performance        |
| Lock wait duration         | Contention                         |
| Deadlock rate              | Conflicting resource ordering      |
| Serialization failure rate | Serializable workload conflicts    |
| Oldest snapshot age        | Version retention                  |
| Version-store bytes        | Historical storage pressure        |
| Undo history indicators    | Purge pressure                     |
| Dead tuple estimates       | PostgreSQL cleanup pressure        |
| XID age                    | PostgreSQL wraparound protection   |
| Log bytes per transaction  | Write amplification                |
| Version-chain traversal    | Historical read overhead           |

Correlate these metrics with query latency, execution plans, business operation identifiers and application traces.

## **15.7 Architecture Decision Record**

**ADR-MINIDB-008 — CSN-based MVCC transaction manager**

| Field                  | Decision                                                         |
| ---------------------- | ---------------------------------------------------------------- |
| Status                 | Accepted for educational implementation                          |
| Context                | MiniDB v0.7 lacks transaction visibility and commit coordination |
| Transaction identity   | Monotonic XID                                                    |
| Visibility ordering    | Commit sequence number                                           |
| Version storage        | In-memory committed version chains                               |
| Uncommitted changes    | Private transaction write set                                    |
| Supported isolation    | Snapshot and statement-level read committed                      |
| Conflict handling      | Optimistic write validation                                      |
| Synchronization        | Global reentrant lock                                            |
| Savepoints             | Private write-set snapshots                                      |
| Garbage collection     | Oldest active snapshot horizon                                   |
| Optimizer integration  | Snapshot-materialized relation adapter                           |
| Durability             | Deferred to Lesson 30                                            |
| Serializable isolation | Deferred                                                         |
| Main advantage         | Transparent and testable semantics                               |
| Main disadvantage      | Limited scalability and no crash durability                      |

The global synchronization boundary is an intentional engineering compromise. It simplifies the correctness model before we introduce lock managers, latches and finer-grained concurrency.

# **16. References, summary and next lesson**

## **16.1 Official SQL Server references**

| Documentation                                                                                                                                                                                     | Topic                     |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------- |
| [Transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?utm_source=chatgpt.com)         | Locking and isolation     |
| [SET TRANSACTION ISOLATION LEVEL](https://learn.microsoft.com/en-us/sql/t-sql/statements/set-transaction-isolation-level-transact-sql?utm_source=chatgpt.com)                                     | Isolation configuration   |
| [Accelerated Database Recovery](https://learn.microsoft.com/en-us/sql/relational-databases/accelerated-database-recovery-concepts?utm_source=chatgpt.com)                                         | Recovery architecture     |
| [Optimized locking](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optimized-locking?utm_source=chatgpt.com)                                                              | Modern locking mechanisms |
| [sys.dm_tran_active_transactions](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-tran-active-transactions-transact-sql?utm_source=chatgpt.com) | Transaction state         |
| [XACT_STATE](https://learn.microsoft.com/en-us/sql/t-sql/functions/xact-state-transact-sql?utm_source=chatgpt.com)                                                                                | Transaction viability     |
| [SAVE TRANSACTION](https://learn.microsoft.com/en-us/sql/t-sql/language-elements/save-transaction-transact-sql?utm_source=chatgpt.com)                                                            | Savepoints                |

## **16.2 Official PostgreSQL 18 references**

| Documentation                                                                                                      | Topic                 |
| ------------------------------------------------------------------------------------------------------------------ | --------------------- |
| [Concurrency Control](https://www.postgresql.org/docs/18/mvcc.html?utm_source=chatgpt.com)                         | MVCC architecture     |
| [Transaction Isolation](https://www.postgresql.org/docs/18/transaction-iso.html?utm_source=chatgpt.com)            | Isolation and SSI     |
| [Explicit Locking](https://www.postgresql.org/docs/18/explicit-locking.html?utm_source=chatgpt.com)                | Locking mechanisms    |
| [Transaction Information Functions](https://www.postgresql.org/docs/18/functions-info.html?utm_source=chatgpt.com) | XIDs and snapshots    |
| [Routine Vacuuming](https://www.postgresql.org/docs/18/routine-vacuuming.html?utm_source=chatgpt.com)              | Cleanup and freezing  |
| [Database Page Layout](https://www.postgresql.org/docs/18/storage-page-layout.html?utm_source=chatgpt.com)         | Tuple metadata        |
| [PostgreSQL source code](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com)           | Engine implementation |

## **16.3 Official MySQL 8.4 references**

| Documentation                                                                                                                           | Topic                     |
| --------------------------------------------------------------------------------------------------------------------------------------- | ------------------------- |
| [InnoDB Multi-Versioning](https://dev.mysql.com/doc/refman/8.4/en/innodb-multi-versioning.html?utm_source=chatgpt.com)                  | Undo-based MVCC           |
| [InnoDB Transaction Model](https://dev.mysql.com/doc/refman/8.4/en/innodb-transaction-model.html?utm_source=chatgpt.com)                | Transaction architecture  |
| [Transaction Isolation Levels](https://dev.mysql.com/doc/refman/8.4/en/innodb-transaction-isolation-levels.html?utm_source=chatgpt.com) | Isolation behavior        |
| [Consistent Nonlocking Reads](https://dev.mysql.com/doc/refman/8.4/en/innodb-consistent-read.html?utm_source=chatgpt.com)               | Read views                |
| [Locking Reads](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking-reads.html?utm_source=chatgpt.com)                               | Current reads             |
| [InnoDB Undo Logs](https://dev.mysql.com/doc/refman/8.4/en/innodb-undo-logs.html?utm_source=chatgpt.com)                                | Historical reconstruction |
| [InnoDB Purge Configuration](https://dev.mysql.com/doc/refman/8.4/en/innodb-purge-configuration.html?utm_source=chatgpt.com)            | Cleanup                   |
| [MySQL source code](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                       | Engine implementation     |

These references and source locations are provided for further investigation. I have not independently revalidated every version-specific documentation page or source symbol against the live repositories during this session.

## **16.4 Foundational research and books**

| Reference                                                                               | Contribution                               |
| --------------------------------------------------------------------------------------- | ------------------------------------------ |
| Bernstein and Goodman, *Multiversion Concurrency Control — Theory and Algorithms*, 1983 | MVCC theory                                |
| Gray and Reuter, *Transaction Processing: Concepts and Techniques*, 1992                | Transaction processing architecture        |
| Mohan et al., *ARIES*, 1992                                                             | Logging and recovery                       |
| Berenson et al., *A Critique of ANSI SQL Isolation Levels*, 1995                        | Isolation anomalies and snapshot isolation |
| Fekete et al., *Making Snapshot Isolation Serializable*, 2005                           | Snapshot isolation dependencies            |
| Cahill et al., *Serializable Isolation for Snapshot Databases*, 2008                    | SSI                                        |
| Ports and Grittner, *Serializable Snapshot Isolation in PostgreSQL*, 2012               | Practical SSI implementation               |
| Martin Kleppmann, *Designing Data-Intensive Applications*                               | Transactions and distributed consistency   |

## **16.5 Lesson 28 summary**

The most important engineering conclusions are:

- A transaction manager coordinates several storage, concurrency and recovery subsystems.
- Transaction identity, snapshot ordering, commit ordering and log ordering are different concepts.
- MVCC allows historical reads without requiring every reader to block a writer.
- Snapshot isolation prevents many anomalies but does not prevent write skew.
- PostgreSQL, SQL Server and InnoDB use substantially different physical versioning architectures.
- Long-lived snapshots can prevent cleanup and create significant storage pressure.
- Transaction correctness depends on business invariants, not merely successful SQL execution.
- Durable commit and logical transaction publication are separate implementation concerns.
- MiniDB v0.8 now supports logical MVCC transactions and snapshot-consistent optimizer integration.

# **Phase 02 learning progress**

**Advanced Database Internals Engineering**

8 / 12 lessons

21

Database Engine Source Code & Architecture

22

Physical Row & Page Internals

23

Advanced B-Tree Implementation

24

Buffer Pool Implementation

25

Query Execution Engine Implementation

26

Query Optimizer Implementation

27

Advanced Cardinality Estimation

28

Transaction Manager Internals

29

Lock Manager & Latch Internals

Next

30

WAL, Redo, Undo & Recovery Implementation

31

Database CPU & Hardware Optimization

32

Build a Mini Relational Database Engine

Phase 02 coverage

# **66.7%**

Master curriculum coverage

# **28 / 104**

26.9%

Progress indicates lesson coverage rather than assessed mastery.

# **Next lesson — Lesson 29**

Phase 02 · Advanced Database Internals Engineering

# **Lock Manager & Latch Internals**

Our transaction manager currently uses one global synchronization boundary and optimistic write-conflict detection. The next lesson introduces the fine-grained concurrency infrastructure required by a production database engine.

Lock manager architecture

Lock compatibility matrices

Multigranularity locking

Intent and key-range locks

Lock queues and conversion

Wait-for graphs

Deadlock detection

Latches, spinlocks and mutexes

Contention diagnostics

MiniDB v0.8 → v0.9

**Reusable lesson prompt**

Start Lesson 29 — Lock Manager & Latch Internals. Continue Phase 02 Advanced Database Internals Engineering with SQL Server, PostgreSQL and MySQL InnoDB lock manager internals, logical locks versus physical latches, shared and exclusive locks, update locks, intent locks, lock compatibility matrices, multigranularity locking, lock escalation, key-range locks, gap locks, next-key locks, predicate locks, two-phase locking, strict 2PL, lock tables, lock hash partitions, lock queues, lock conversion, lock fairness, starvation, wait-for graphs, deadlock detection and prevention, victim selection, lock timeouts, mutexes, spinlocks, reader-writer latches, atomic operations, compare-and-swap, memory barriers, latch coupling, B-tree concurrency, buffer pool synchronization, detailed mathematics, internal diagrams, source-code investigation, execution plan and wait-statistics correlation, Python implementation extending MiniDB v0.8 into v0.9, enterprise banking scenarios and practical laboratories. No knowledge assessment.

&#x20;Copy promptStart Lesson 29&#x20;
