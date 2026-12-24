# **Lesson 29 — Lock Manager & Latch Internals**

**Phase 02 — Advanced Database Internals Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension  | Scope                                                                  |
| ------------------- | ---------------------------------------------------------------------- |
| Previous lesson     | Lesson 28 — Transaction Manager Internals                              |
| Current lesson      | Lesson 29 — Lock Manager & Latch Internals                             |
| Next lesson         | Lesson 30 — WAL, Redo, Undo & Recovery Implementation                  |
| Database engines    | SQL Server, PostgreSQL, MySQL InnoDB                                   |
| Engineering project | MiniDB v0.8 → v0.9                                                     |
| Engineering level   | Advanced / Senior / Principal Engineer                                 |
| Learning approach   | Theory, mathematics, engine internals, implementation and laboratories |

In Lesson 28, we implemented transaction identifiers, snapshots, MVCC version chains, optimistic write-conflict detection, savepoints and commit publication.

However, MiniDB v0.8 still relies on a global synchronization boundary.

Today, we investigate the concurrency infrastructure that allows production database engines to coordinate thousands of concurrent transactions while protecting both **logical data correctness and physical storage integrity**.

By the end of this lesson, we will understand why a query with an optimal execution plan can still take several seconds, why MVCC databases still require locks, how deadlocks emerge, and how database engines safely modify shared B-tree pages and buffer frames.

### **Lesson architecture map**

# **1. Fundamental theory — Database concurrency control**

## **1.1 Why concurrency control exists**

Imagine two banking transactions accessing the same account.

Initial balance:

\\[ B=1000 \\]

Transaction T1 withdraws $200, while T2 withdraws $300.

Without appropriate concurrency control:

| Step | Transaction T1 | Transaction T2 |
| ---- | -------------- | -------------- |
| 1    | Read 1,000     |                |
| 2    |                | Read 1,000     |
| 3    | Calculate 800  |                |
| 4    |                | Calculate 700  |
| 5    | Write 800      |                |
| 6    |                | Write 700      |

Final balance:

\\[ B\_{\text{actual}}=700 \\]

Correct balance:

\\[ B\_{\text{expected}}=1000-200-300=500 \\]

One withdrawal has effectively been lost from the balance.

A database engine must coordinate concurrent operations without unnecessarily serializing the entire database.

## **1.2 The three layers of concurrency protection**

| Layer                    | Mechanism                          | Protects                       |
| ------------------------ | ---------------------------------- | ------------------------------ |
| Logical transaction      | Locks, MVCC, validation            | Business data and isolation    |
| Physical data structure  | Latches, mutexes                   | Pages, indexes, buffer frames  |
| Hardware synchronization | Atomic operations, memory barriers | Shared memory and CPU ordering |

These layers solve different problems.

A transaction can hold an exclusive logical lock on account 101 for several seconds while acquiring and releasing a physical page latch in microseconds.

## **1.3 Locks versus latches**

| Dimension             | Logical lock                               | Physical latch                                 |
| --------------------- | ------------------------------------------ | ---------------------------------------------- |
| Purpose               | Transaction isolation                      | Internal structure integrity                   |
| Owner                 | Transaction or session                     | Thread, worker or execution context            |
| Resource              | Row, key, range, table                     | Page, buffer frame, memory structure           |
| Lifetime              | Statement or transaction                   | Usually a short critical section               |
| Rollback relationship | Often retained until rollback completes    | Normally independent of transaction rollback   |
| Deadlock handling     | Transaction deadlock detection             | Usually ordering and implementation discipline |
| Visibility            | Often exposed through database diagnostics | Usually exposed through internal wait metrics  |
| Example               | Exclusive account-key lock                 | Exclusive B-tree page latch                    |

### **Lock and latch lifetimes**

Conceptual timeline, not to scale. A logical lock can span many separate physical latch acquisitions.

**The fundamental rule:** a logical lock protects the meaning of data; a latch protects the physical representation of data.

## **1.4 Why MVCC still requires locking**

MVCC allows readers to observe historical committed versions, but it does not eliminate the need to coordinate:

- Concurrent modifications of the same row.
- Unique-key enforcement.
- Foreign-key validation.
- Schema changes.
- Index-page splits.
- Buffer-frame modifications.
- Serializable predicate conflicts.
- Transaction status publication.

For example, two writers cannot simultaneously modify the same physical record without appropriate synchronization, even if readers can access historical versions.

# **2. Logical lock modes and compatibility**

## **2.1 Shared locks — S**

A shared lock allows multiple compatible readers to access the same logical resource.

```
Account 101
├── T1: Shared lock — granted
├── T2: Shared lock — granted
└── T3: Exclusive lock — waiting
```

Shared locks are important in lock-based read committed, repeatable read and serializable implementations.

Snapshot readers may avoid ordinary shared data locks, depending on the engine and operation.

## **2.2 Exclusive locks — X**

An exclusive lock prevents incompatible transactions from acquiring locks on the same resource.

```
Account 101
├── T1: Exclusive lock — granted
├── T2: Shared lock — waiting
└── T3: Exclusive lock — waiting
```

Exclusive logical locks protect modifications from conflicting operations.

## **2.3 Update locks — U**

SQL Server uses update locks to coordinate operations that read data with the intention of modifying it.

Consider two transactions:

```
T1 acquires S(A)
T2 acquires S(A)

T1 requests conversion to X(A)
T2 requests conversion to X(A)
```

Neither transaction can obtain the exclusive lock while the other retains its shared lock.

An update lock can reduce this common conversion-deadlock pattern.

Only one transaction can hold a U lock on the same resource at a time, although U can coexist with S.

It does not eliminate all deadlocks.

## **2.4 Intent locks**

Intent locks advertise that a transaction holds or intends to acquire locks at a lower level of a resource hierarchy.

| Mode | Meaning                                         |
| ---- | ----------------------------------------------- |
| IS   | Intention shared                                |
| IX   | Intention exclusive                             |
| SIX  | Shared at this level, intention exclusive below |
| S    | Shared                                          |
| U    | Update                                          |
| X    | Exclusive                                       |

Intent locks allow the lock manager to detect conflicts with table-level operations without scanning every row lock.

## **2.5 Interactive lock compatibility matrix**

The following is a simplified SQL Server-style compatibility matrix for common lock modes.

### **Lock compatibility explorer**

Existing lockS

Requested lockX

**Incompatible**

The request must wait, fail or be resolved through concurrency control.

Compatibility alone does not guarantee immediate grant: queue ordering, conversions and other holders also matter.

For a requested mode \\(m\\) and existing holders \\(H\\):

\\[ \operatorname{grantable}(m,H) = \bigwedge\_{h\in H} C(m,h) \\]

Here \\(C\\) is the compatibility function.

The request is compatible only when it is compatible with every other relevant holder.

# **3. Multigranularity locking and two-phase locking**

## **3.1 Resource hierarchy**

A database can protect resources at different granularities.

Illustrative hierarchy. Actual resource types and required ancestor locks vary by database engine.

To acquire an exclusive row lock under a conventional multigranularity protocol, a transaction first obtains appropriate intention locks on ancestors.

A table-level shared-lock request can then detect an incompatible IX lock without examining millions of individual records.

## **3.2 Lock granularity trade-offs**

| Granularity | Concurrency          | Lock metadata | Typical use               |
| ----------- | -------------------- | ------------- | ------------------------- |
| Database    | Very low             | Very low      | Administrative operations |
| Table       | Low                  | Low           | Broad operations          |
| Page        | Medium               | Medium        | Groups of records         |
| Row/key     | High                 | High          | OLTP                      |
| Key range   | Predicate protection | Variable      | Serializable queries      |

Fine-grained locks increase concurrency but require more lock-management work.

Coarse-grained locks reduce metadata costs but may block unrelated operations.

## **3.3 Lock escalation**

Lock escalation replaces many fine-grained locks with a coarser lock.

```
Before:
    X(Key 1)
    X(Key 2)
    ...
    X(Key 100000)

After successful escalation:
    X(Table)
```

SQL Server can escalate locks based on lock counts and memory pressure. A commonly documented escalation trigger involves approximately 5,000 locks on a qualifying table reference, but this is not a universal guaranteed threshold.

PostgreSQL and InnoDB do not use the same conventional row-to-table escalation mechanism.

### **Lock memory mathematics**

Assume, purely for capacity modeling:

\\[ M=N\times B \\]

Where \\(N\\) is the number of lock entries and \\(B\\) is assumed bytes per entry.

### **Lock metadata capacity calculator**

Lock entries**500,000**

Assumed bytes per entry**128 B**

Estimated metadata payload

# **61.04 MiB**

Illustrative sizing model, not measured SQL Server, PostgreSQL or InnoDB lock-object sizes.

## **3.4 Two-phase locking — 2PL**

Two-phase locking separates a transaction's lock lifecycle into two phases.

Growing phase:

- Acquire locks.
- Upgrade locks.
- Do not release locks.

Shrinking phase:

- Release locks.
- Downgrade locks.
- Do not acquire additional locks.

Under the classical assumptions, 2PL guarantees conflict serializability.

However, it does not prevent deadlocks.

## **3.5 Strict and rigorous 2PL**

| Protocol         | Release rule                                                 |
| ---------------- | ------------------------------------------------------------ |
| Basic 2PL        | No new locks after first release                             |
| Strict 2PL       | Retain exclusive locks until commit or abort                 |
| Rigorous 2PL     | Retain both shared and exclusive locks until commit or abort |
| Conservative 2PL | Acquire all required locks before execution                  |

Strict 2PL prevents other transactions from observing uncommitted writes through conflicting lock-protected operations.

Conservative 2PL can prevent deadlocks when all locks are acquired atomically before execution, but it requires advance knowledge of the resource set.

Modern databases often combine locking protocols with MVCC rather than using pure textbook 2PL for every operation.

# **4. Key-range, gap, next-key and predicate locks**

## **4.1 Why row locks are insufficient**

Consider a banking application that checks whether a payment reference already exists.

```
SELECT *
FROM payments
WHERE payment_reference = 'PAY-2026-001';
```

The query returns no rows.

What should the transaction lock?

There is no existing row to lock.

If two transactions both observe the absence of the payment reference, both may attempt to insert it.

A unique constraint is the appropriate final protection for this particular invariant. More general predicate-based invariants may require range protection or serializable conflict detection.

## **4.2 Index gap protection**

Suppose an index contains:

```
10, 20, 30, 40, 50
```

A transaction reads:

```
SELECT *
FROM accounts
WHERE account_id BETWEEN 20 AND 40;
```

Protecting only keys 20, 30 and 40 does not necessarily prevent another transaction from inserting key 25.

### **Record locks versus range protection**

**Record locks**

Existing records are protected, but the insertion gap may remain available.

**Range protection**

The logical interval is protected against conflicting insertions.

## **4.3 SQL Server key-range locks**

SQL Server uses key-range locking under appropriate serializable execution paths.

Important modes include:

| Mode     | Purpose                  |
| -------- | ------------------------ |
| RangeS-S | Shared range, shared key |
| RangeS-U | Shared range, update key |
| RangeI-N | Test range for insertion |
| RangeX-X | Exclusive range and key  |

Example:

```
SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;

BEGIN TRANSACTION;

SELECT *
FROM dbo.payments
WHERE payment_id BETWEEN 100 AND 200;

-- Keep transaction open.
```

A concurrent insertion into the protected index range may block.

The actual locked resources depend on the access path, indexes and execution plan. Without a suitable index, SQL Server may need much broader protection.

## **4.4 InnoDB record locks**

An InnoDB record lock protects an index record.

Even when a table has no explicit primary key, InnoDB maintains a clustered index using a suitable key or generated row identifier.

This is why index design directly influences InnoDB locking behavior.

A query that scans many index records can acquire a much larger lock footprint than a unique-key lookup.

## **4.5 InnoDB gap locks**

A gap lock protects an interval between index records, rather than an existing record itself.

For adjacent keys 20 and 30:

\\[ G=(20,30) \\]

A gap lock can inhibit insertion of key 25.

An important nuance is that InnoDB gap locks are purely inhibitive: their principal purpose is to prevent insertions. Gap locks held by different transactions can coexist in situations where ordinary shared/exclusive record-lock intuition would suggest a conflict.

## **4.6 InnoDB next-key locks**

A next-key lock combines:

\\[ \text{Next-key lock} = \text{Record lock}+\text{Preceding gap lock} \\]

For an index containing 10, 20 and 30, the conceptual intervals are:

```
(-∞, 10]
(10, 20]
(20, 30]
(30, +∞)
```

The uppermost interval involves InnoDB's supremum pseudo-record.

### **Next-key lock interval explorer**

Select protected index record

102030

Conceptual next-key interval. Actual lock acquisition depends on isolation, uniqueness, search predicates and index access.

Under InnoDB repeatable read, locking range scans commonly use next-key locking. A full unique-key equality search finding an existing record generally needs only a record lock.

Read committed reduces gap locking for ordinary searches, with exceptions such as duplicate-key and foreign-key checking.

## **4.7 Insert intention locks**

An insert intention lock indicates an intention to insert a record into an index gap.

Different transactions may insert into different positions in the same gap without unnecessarily blocking each other.

For example:

```
Existing keys: 10, 20

T1 inserts 12
T2 inserts 17
```

These insertions need not conflict solely because both belong to the same gap. Other locks and constraints can still cause waiting.

## **4.8 PostgreSQL predicate locks**

PostgreSQL's serializable isolation uses Serializable Snapshot Isolation (SSI).

Its `SIReadLock` predicate-lock infrastructure tracks reads that could participate in serialization anomalies.

Unlike conventional range locks, these predicate locks do not ordinarily block writers.

| Mechanism                      | Prevents anomalies through                 |
| ------------------------------ | ------------------------------------------ |
| SQL Server key-range locks     | Blocking incompatible range operations     |
| InnoDB next-key locks          | Blocking conflicting index insertions      |
| PostgreSQL SSI predicate locks | Dependency tracking and transaction aborts |

PostgreSQL may represent predicate-read information at tuple, page or relation granularity.

A sequential scan can therefore create a broader predicate-read footprint than a selective index scan.

This connects physical query planning directly to serializable transaction behavior.

# **5. Lock manager architecture**

## **5.1 Internal lock table**

A conceptual lock manager contains:

```
LockManager
├── Resource hash table
│   ├── Resource A
│   │   ├── Granted holders
│   │   ├── Waiting requests
│   │   └── Conversion requests
│   └── Resource B
├── Transaction-to-lock index
├── Wait-for graph
├── Deadlock detector
└── Synchronization primitives
```

A resource identifier might contain:

```
@dataclass(frozen=True)class ResourceId:    database_id: int    table_id: int    index_id: int    resource_type: str    resource_key: int
```

The exact identity representation varies across engines.

## **5.2 Lock request processing**

\#chatgpt-mermaid-\_r_3ji\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3ji\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ji\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3ji\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3ji\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3ji\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3ji\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3ji\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3ji\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3ji\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ji\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ji\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3ji\_ p{margin:0;}#chatgpt-mermaid-\_r_3ji\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3ji\_ .label text,#chatgpt-mermaid-\_r_3ji\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ .node rect,#chatgpt-mermaid-\_r_3ji\_ .node circle,#chatgpt-mermaid-\_r_3ji\_ .node ellipse,#chatgpt-mermaid-\_r_3ji\_ .node polygon,#chatgpt-mermaid-\_r_3ji\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .rough-node .label text,#chatgpt-mermaid-\_r_3ji\_ .node .label text,#chatgpt-mermaid-\_r_3ji\_ .image-shape .label,#chatgpt-mermaid-\_r_3ji\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3ji\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .rough-node .label,#chatgpt-mermaid-\_r_3ji\_ .node .label,#chatgpt-mermaid-\_r_3ji\_ .image-shape .label,#chatgpt-mermaid-\_r_3ji\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3ji\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3ji\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ji\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ji\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3ji\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ji\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ji\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ji\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3ji\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3ji\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3ji\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3ji\_ .icon-shape,#chatgpt-mermaid-\_r_3ji\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3ji\_ .icon-shape p,#chatgpt-mermaid-\_r_3ji\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3ji\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3ji\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3ji\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3ji\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3ji\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3ji\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3ji\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3ji\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3ji\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ji\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3ji\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3ji\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ji\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3ji\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3ji\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3ji\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .node rect,#chatgpt-mermaid-\_r_3ji\_ .node circle,#chatgpt-mermaid-\_r_3ji\_ .node ellipse,#chatgpt-mermaid-\_r_3ji\_ .node polygon,#chatgpt-mermaid-\_r_3ji\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3ji\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3ji\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3ji\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3ji\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3ji\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction requests lockLocate resource entryAlready owns sufficientmode?Return successCompatible with holders andqueue?Grant lockEnqueue requestRegister waitingdependenciesDeadlock or timeout?Cancel request or aborttransactionWait for notificationYesNoYesNoYesNo

A real implementation must coordinate all changes to granted holders, wait queues and transaction ownership.

## **5.3 Lock hash partitions**

A single global lock-table mutex can become a bottleneck.

A common design is to partition the lock table:

\\[ p=h(r)\bmod P \\]

Where:

- \\(r\\) is the resource identifier.
- \\(h\\) is a hash function.
- \\(P\\) is the partition count.

Partitioning reduces contention between unrelated resources, but requests for the same hot resource still require coordination.

With uniformly distributed independent requests, the probability that two requests map to the same partition is approximately:

\\[ P\_{\text{collision}}=\frac1P \\]

Real banking workloads are rarely perfectly uniform. Settlement accounts, sequence generators and popular merchant accounts may dominate access.

## **5.4 Lock conversion**

A transaction may already hold S and request X.

The lock manager must preserve the existing lock while waiting for conversion, unless its protocol explicitly permits release and reacquisition.

```
Granted:
    T1: S
    T2: S

Waiting:
    T1: S → X
```

Releasing T1's S lock before acquiring X can invalidate assumptions established during its protected read.

Retaining S can produce conversion deadlocks when T2 also requests X.

## **5.5 Lock queues and fairness**

Suppose:

```
Granted: T1(S)
Waiting: T2(X)
New request: T3(S)
```

T3 is compatible with T1, but granting T3 immediately may delay T2.

| Queue policy        | Advantage                    | Disadvantage          |
| ------------------- | ---------------------------- | --------------------- |
| Reader preference   | High read concurrency        | Writer starvation     |
| Writer preference   | Protects write progress      | Reader delays         |
| FIFO                | Predictable ordering         | Head-of-line blocking |
| Compatible batching | Better concurrency           | More complex fairness |
| Priority scheduling | Supports workload priorities | Starvation risk       |

A production lock manager must balance throughput, fairness and latency.

MiniDB v0.9 will use a conservative FIFO policy with compatible requests proceeding when they reach the front of the queue.

## **5.6 Lock convoy**

A lock convoy occurs when multiple workers repeatedly queue behind a heavily contended resource.

```
T1 owns hot account
    ↓
T2 waits
    ↓
T3 waits
    ↓
T4 waits
    ↓
T5 waits
```

Even if the lock holder executes quickly, scheduling delays, wake-up costs and repeated context switching can reduce overall throughput.

# **6. Deadlocks, wait-for graphs and prevention**

## **6.1 Blocking versus deadlock**

Blocking is a temporary dependency.

```
T2 → T1
```

T2 waits for T1 to release a resource.

A deadlock is a cyclic dependency.

```
T1 → T2 → T1
```

Neither transaction can progress without intervention.

## **6.2 Four necessary conditions**

The classical Coffman conditions are:

| Condition        | Meaning                                                   |
| ---------------- | --------------------------------------------------------- |
| Mutual exclusion | A resource cannot be shared in the requested modes        |
| Hold and wait    | A transaction holds one resource while requesting another |
| No preemption    | Resources cannot simply be taken away                     |
| Circular wait    | Transactions form a dependency cycle                      |

Breaking any necessary condition prevents the corresponding classical deadlock.

## **6.3 Wait-for graph**

A wait-for graph contains one vertex per transaction.

An edge:

\\[ T_i\rightarrow T_j \\]

means transaction \\(T_i\\) is waiting for a resource or queue dependency controlled by \\(T_j\\).

### **Interactive two-account deadlock**

Step 1 of 6 — Both transactions begin

&#x20;PreviousNext step&#x20;

## **6.4 Deadlock detection algorithms**

A graph can be examined using depth-first search.

Maintain three states:

```
WHITE — not visited
GRAY  — currently in DFS path
BLACK — fully processed
```

An edge to a GRAY vertex identifies a cycle.

```
def has_cycle(graph):    visiting = set()    visited = set()    def dfs(node):        if node in visiting:            return True        if node in visited:            return False        visiting.add(node)        for neighbor in graph.get(node, ()):            if dfs(neighbor):                return True        visiting.remove(node)        visited.add(node)        return False    return any(dfs(node) for node in graph)
```

Time complexity:

\\[ O(V+E) \\]

Space complexity:

\\[ O(V) \\]

This assumes the graph has already been constructed. Constructing dependencies from lock holders and wait queues introduces additional work.

For FIFO lock managers, dependencies on earlier waiting requests may also matter. A graph containing only conflicting granted holders can miss queue-induced deadlocks.

## **6.5 Victim selection**

Possible victim-selection criteria include:

- Transaction priority.
- Transaction age.
- Amount of work already performed.
- Estimated rollback cost.
- Number of resources held.
- Number of previous aborts.

A conceptual cost function:

\\[ C_i=\alpha W_i+\beta L_i+\gamma A_i \\]

Where \\(W_i\\) is completed work, \\(L_i\\) is lock count and \\(A_i\\) is transaction age.

The engine may prefer aborting a transaction with lower estimated rollback cost.

This formula is illustrative, not the actual victim-selection algorithm of any of the three database engines.

## **6.6 Wait-die prevention**

Assign each transaction a unique age timestamp.

If an older transaction requests a resource held by a younger transaction, it waits.

If a younger transaction requests a resource held by an older transaction, it aborts.

| Requester | Holder  | Result          |
| --------- | ------- | --------------- |
| Older     | Younger | Wait            |
| Younger   | Older   | Abort requester |

All waiting edges follow one age direction, preventing cycles.

## **6.7 Wound-wait prevention**

The older transaction can force a younger conflicting holder to abort.

| Requester | Holder  | Result               |
| --------- | ------- | -------------------- |
| Older     | Younger | Abort younger holder |
| Younger   | Older   | Wait                 |

Both wait-die and wound-wait can require retries and careful starvation management.

Preserving the original age across retries can help prevent repeatedly restarted transactions from always being treated as the youngest.

## **6.8 Deterministic lock ordering**

For a bank transfer, always lock account IDs in ascending order.

```
first, second = sorted([    source_account_id,    target_account_id])lock(first)lock(second)
```

This eliminates the simple opposite-order deadlock between transfers involving the same account pair.

Proof intuition:

If every transaction acquires resources in increasing order, a circular wait would require:

\\[ r_1\<r_2<\cdots\<r_n\<r_1 \\]

This is impossible under a strict total ordering.

However, deterministic ordering must cover all relevant resources, including secondary indexes, constraints and other tables, to prevent every possible deadlock.

## **6.9 Deadlock versus timeout**

| Situation             | Interpretation                              |
| --------------------- | ------------------------------------------- |
| Deadlock detected     | Cyclic dependency established               |
| Lock timeout          | Wait exceeded configured duration           |
| Long blocking         | Holder has not yet released resource        |
| Serialization failure | Concurrent history rejected for correctness |

A timeout is not proof of a deadlock.

Likewise, increasing the lock timeout does not resolve an actual dependency cycle.

# **7. Mathematical foundations of lock contention**

## **7.1 Hot-resource throughput**

Suppose every transaction must acquire an exclusive lock on the same settlement account.

If the average lock-holding duration is \\(H\\), the idealized maximum throughput of that serialized resource is:

\\[ X\_{\max}=\frac1H \\]

| Lock-holding duration | Theoretical maximum |
| --------------------- | ------------------- |
| 0.1 ms                | 10,000 TPS          |
| 0.5 ms                | 2,000 TPS           |
| 1 ms                  | 1,000 TPS           |
| 5 ms                  | 200 TPS             |
| 10 ms                 | 100 TPS             |
| 100 ms                | 10 TPS              |

This explains why adding application servers does not necessarily improve throughput.

The bottleneck may be a single logical resource rather than CPU, memory or network capacity.

## **7.2 Lock utilization**

For a serialized resource:

\\[ \rho=\lambda E[S] \\]

Where:

- \\(\lambda\\) = arrival rate.
- \\(E[S]\\) = mean lock service duration.
- \\(\rho\\) = utilization.

For a stable single-server queue:

\\[ \rho<1 \\]

At 800 transactions per second and a mean lock-holding duration of 1 millisecond:

\\[ \rho=800(0.001)=0.8 \\]

The resource is 80% utilized.

## **7.3 Queueing latency**

Under an idealized M/M/1 queue:

\\[ W_q=\frac{\rho}{\mu-\lambda} \\]

\\[ W=\frac1{\mu-\lambda} \\]

Where:

- \\(\mu\\) = service rate.
- \\(W_q\\) = average queue waiting time.
- \\(W\\) = average total time in the system.

### **Hot-row contention simulator**

Incoming transactions/sec**800**

Mean lock-holding duration**1.0 ms**

Resource capacity

# **1,000 TPS**

Utilization

# **80.0%**

Mean queue wait

# **4.00 ms**

Mean total latency

# **5.00 ms**

Assumes Poisson arrivals, exponential service times and one serialized resource. Real database lock workloads can be bursty and involve multiple resources.

At high utilization, waiting time grows nonlinearly.

0 ms30 ms60 ms90 ms120 ms10%25%50%70%80%90%95%98%99%

Mathematical model with a mean service duration of 1 ms. These are calculated values, not database benchmark results.

Reducing a hot resource's lock duration from 1 ms to 0.5 ms can be substantially more valuable than doubling application-server capacity.

## **7.4 Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Suppose a lock subsystem processes 1,000 requests per second, with an average waiting duration of 20 ms.

\\[ L_q=1000(0.02)=20 \\]

On average, 20 requests are waiting.

Little's Law is useful when correlating:

- Blocked session counts.
- Lock-wait duration.
- Transaction throughput.
- Connection-pool saturation.
- Application request queues.

## **7.5 Lock-duration variance**

The M/G/1 Pollaczek–Khinchine formula provides another important insight:

\\[ W_q=\frac{\lambda E[S^2]}{2(1-\rho)} \\]

Because:

\\[ E[S^2]=\operatorname{Var}(S)+E[S]^2 \\]

Higher variance in lock-holding duration increases waiting time, even when average duration remains unchanged.

Consider two workloads at 800 requests/sec.

| Workload                | Mean duration | Standard deviation | Modeled mean wait |
| ----------------------- | ------------- | ------------------ | ----------------- |
| Consistent service      | 1 ms          | 0 ms               | 2 ms              |
| Exponential service     | 1 ms          | 1 ms               | 4 ms              |
| Highly variable service | 1 ms          | 3 ms               | 20 ms             |

This is one reason external API calls, unpredictable query plans and occasional long-running operations inside transactions can disproportionately damage OLTP latency.

# **8. Physical synchronization — Mutexes, spinlocks and atomics**

## **8.1 The physical race condition**

Suppose two workers increment the same buffer-frame pin count.

```
Initial pin_count = 5

Worker A reads 5
Worker B reads 5
Worker A writes 6
Worker B writes 6
```

Correct result:

\\[ 5+1+1=7 \\]

Actual result:

\\[ 6 \\]

This is not a transaction isolation problem. It is a shared-memory synchronization problem.

An incorrect pin count could allow a buffer manager to evict a frame that another worker is still using.

## **8.2 Mutex**

A mutex provides exclusive ownership of a critical section.

```
from threading import Lockmutex = Lock()pin_count = 0def pin():    global pin_count    with mutex:        pin_count += 1
```

When the mutex is unavailable, the runtime may block or park the waiting thread.

Mutexes are appropriate when:

- Critical sections may take longer than a few CPU operations.
- Waiting threads should not continuously consume CPU.
- The operating system or runtime can manage sleeping and waking.

## **8.3 Spinlock**

A spinlock repeatedly checks whether ownership has become available.

Conceptual pseudocode:

```
while atomic_exchange(lock, 1) == 1:
    CPU_PAUSE()

critical_section()

atomic_store_release(lock, 0)
```

The waiting worker remains active rather than immediately sleeping.

Spinlocks can be effective when critical sections are extremely short and another CPU is expected to release the lock soon.

They become expensive when:

- The owner is descheduled.
- The critical section performs I/O.
- Many cores repeatedly contend.
- Cache-line ownership moves between CPUs.
- The system is oversubscribed.

## **8.4 Spin versus sleep mathematics**

Let:

\\[ C\_{\text{spin}}=E[T\_{\text{remaining}}]\times C\_{\text{CPU}} \\]

\\[ C\_{\text{sleep}}=C\_{\text{park}}+C\_{\text{wake}}+C\_{\text{schedule}} \\]

An adaptive synchronization mechanism may spin briefly when the expected remaining hold time is sufficiently small, then park if the wait continues.

Illustrative comparison:

| Synchronization event             | Assumed duration |
| --------------------------------- | ---------------- |
| Short remaining critical section  | 100 ns           |
| Longer remaining critical section | 10 µs            |
| Park and wake overhead            | 3 µs             |

Spinning for 100 ns might avoid unnecessary scheduling overhead. Spinning for 10 µs could waste CPU relative to sleeping.

Actual values depend heavily on hardware, operating system, runtime and contention.

## **8.5 Atomic operations**

Atomic operations appear indivisible to competing operations on the same atomic object.

Common primitives include:

| Primitive        | Purpose                                 |
| ---------------- | --------------------------------------- |
| Atomic load      | Read shared atomic value                |
| Atomic store     | Publish atomic value                    |
| Exchange         | Replace value and return previous value |
| Fetch-and-add    | Atomically increment                    |
| Compare-and-swap | Conditionally replace value             |
| Test-and-set     | Acquire simple ownership flag           |

Atomicity of one variable does not automatically make a multi-variable invariant atomic.

For example, atomically updating a page ID and a pin count separately does not guarantee that readers observe a consistent pair.

## **8.6 Compare-and-swap — CAS**

CAS performs:

```
if current_value == expected_value:
    current_value = desired_value
    return success
else:
    return failure
```

The comparison and replacement are one atomic operation.

### **Compare-and-swap simulator**

Current atomic value

# **10**

Expected value

Desired value

Execute CASConcurrent update

Reset

A C# CAS-based counter:

```
using System.Threading;

public sealed class AtomicCounter
{
    private int _value;

    public int Increment()
    {
        while (true)
        {
            int observed = Volatile.Read(ref _value);
            int desired = checked(observed + 1);

            int previous = Interlocked.CompareExchange(
                ref _value,
                desired,
                observed);

            if (previous == observed)
                return desired;
        }
    }
}
```

For a simple counter, `Interlocked.Increment` is preferable. The CAS loop demonstrates the general optimistic update mechanism.

## **8.7 The ABA problem**

Suppose a worker observes shared state A.

Another worker changes:

```
A → B → A
```

The first worker executes CAS expecting A.

CAS succeeds, although the underlying state changed in the meantime.

This is the ABA problem.

Possible mitigation techniques include:

- Tagged pointers.
- Generation counters.
- Hazard pointers.
- Epoch-based reclamation.
- Appropriate memory reclamation protocols.

ABA is especially relevant to lock-free free lists, page descriptors and reusable memory structures.

## **8.8 Memory barriers and ordering**

Processors and compilers can reorder operations subject to their memory models.

Consider a worker initializing a buffer:

```
frame.data = loaded_page
frame.ready = true
```

Another worker must not observe `ready = true` while still seeing uninitialized page data.

Acquire-release synchronization establishes the required publication relationship.

\#chatgpt-mermaid-\_r_3lo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3lo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3lo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3lo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3lo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3lo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3lo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3lo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3lo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3lo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3lo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3lo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3lo\_ p{margin:0;}#chatgpt-mermaid-\_r_3lo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3lo\_ .label text,#chatgpt-mermaid-\_r_3lo\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ .node rect,#chatgpt-mermaid-\_r_3lo\_ .node circle,#chatgpt-mermaid-\_r_3lo\_ .node ellipse,#chatgpt-mermaid-\_r_3lo\_ .node polygon,#chatgpt-mermaid-\_r_3lo\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .rough-node .label text,#chatgpt-mermaid-\_r_3lo\_ .node .label text,#chatgpt-mermaid-\_r_3lo\_ .image-shape .label,#chatgpt-mermaid-\_r_3lo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3lo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .rough-node .label,#chatgpt-mermaid-\_r_3lo\_ .node .label,#chatgpt-mermaid-\_r_3lo\_ .image-shape .label,#chatgpt-mermaid-\_r_3lo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3lo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3lo\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3lo\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3lo\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3lo\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3lo\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3lo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3lo\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3lo\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3lo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3lo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3lo\_ .icon-shape,#chatgpt-mermaid-\_r_3lo\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3lo\_ .icon-shape p,#chatgpt-mermaid-\_r_3lo\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3lo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3lo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3lo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3lo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3lo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3lo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3lo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3lo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3lo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3lo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3lo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3lo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3lo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .node rect,#chatgpt-mermaid-\_r_3lo\_ .node circle,#chatgpt-mermaid-\_r_3lo\_ .node ellipse,#chatgpt-mermaid-\_r_3lo\_ .node polygon,#chatgpt-mermaid-\_r_3lo\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3lo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3lo\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3lo\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3lo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3lo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Writer initializes pageRelease publicationAcquire observationReader accesses initializedpage

| Memory ordering        | Conceptual guarantee                                        |
| ---------------------- | ----------------------------------------------------------- |
| Relaxed                | Atomicity without general synchronization ordering          |
| Acquire                | Orders subsequent accesses after successful observation     |
| Release                | Orders preceding accesses before publication                |
| Acquire-release        | Both directions for suitable operations                     |
| Sequential consistency | Stronger global ordering model for participating operations |

Memory barriers are not database transaction-log flushes.

A CPU memory fence does not make data durable on disk.

## **8.9 Cache coherence and false sharing**

Modern CPUs maintain coherent caches across cores.

If several cores modify variables on the same cache line, ownership transfers can create substantial coherence traffic.

### **False sharing**

A and B are logically independent, but their physical placement causes contention.

Possible mitigations include partitioned counters, padding, per-core structures and batching.

We will investigate CPU caches, NUMA, SIMD and hardware-level optimization in Lesson 31.

# **9. Reader-writer latches and B-tree concurrency**

## **9.1 Reader-writer latch**

A reader-writer latch permits multiple concurrent readers or one exclusive writer.

Its compatibility matrix is simpler than a transaction lock matrix.

| Held/requested | Shared       | Exclusive    |
| -------------- | ------------ | ------------ |
| Shared         | Compatible   | Incompatible |
| Exclusive      | Incompatible | Incompatible |

A page reader can inspect stable page contents while holding a shared latch.

A page writer obtains an exclusive latch before modifying physical structures.

## **9.2 Latch coupling — latch crabbing**

Consider a B+ tree traversal.

```
Root
  → Internal page
      → Leaf page
```

A safe traversal may acquire the child latch before releasing the parent latch.

### **Latch-coupled traversal**

1\. Latch parent page

2\. Latch child before releasing parent

3\. Release parent; continue from child

Highlighted pages are latched. This is a generic coupling algorithm, not the exact traversal protocol of every database engine.

The child must also remain pinned or otherwise protected from reclamation while it is being accessed.

## **9.3 Safe nodes during insertion and deletion**

For a textbook B+ tree with maximum node capacity \\(M\\), an insertion target is structurally safe when it can accept the new entry without splitting.

For fixed-size entries:

\\[ n\<M \\]

For variable-length entries, the available byte capacity matters instead.

Deletion safety depends on whether removing an entry would require redistribution or merging under the tree's occupancy rules.

If a child is structurally safe, the algorithm may release ancestor latches.

If it is unsafe, ancestors may need to remain protected, or the operation may restart using a stronger traversal protocol.

## **9.4 Optimistic traversal**

An optimistic B-tree insertion can:

1. Traverse using shared latches.
2. Obtain an exclusive leaf latch through a safe protocol.
3. Revalidate that the leaf remains appropriate.
4. Insert if sufficient space exists.
5. Restart with stronger protection if a structural modification is required.

A naive shared-to-exclusive latch upgrade can itself deadlock when multiple readers attempt to upgrade simultaneously.

Production implementations use specialized protocols rather than arbitrary upgrades.

## **9.5 B-link trees**

B-link tree designs introduce right-sibling links and high keys.

```
Page A
    keys: 10, 20, 30
    high key: 40
    right link → Page B

Page B
    keys: 40, 50, 60
```

If a concurrent split causes a search to reach a page whose high-key boundary is too low for the search key, it can follow the right link.

This allows certain structural changes to proceed without holding every ancestor latch throughout the operation.

PostgreSQL's B-tree implementation incorporates Lehman–Yao-style concurrency principles with engine-specific extensions.

## **9.6 Concurrent page split**

A conceptual split involves:

\#chatgpt-mermaid-\_r_3m1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3m1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3m1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3m1\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3m1\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3m1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3m1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3m1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3m1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3m1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m1\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3m1\_ p{margin:0;}#chatgpt-mermaid-\_r_3m1\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3m1\_ .label text,#chatgpt-mermaid-\_r_3m1\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ .node rect,#chatgpt-mermaid-\_r_3m1\_ .node circle,#chatgpt-mermaid-\_r_3m1\_ .node ellipse,#chatgpt-mermaid-\_r_3m1\_ .node polygon,#chatgpt-mermaid-\_r_3m1\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .rough-node .label text,#chatgpt-mermaid-\_r_3m1\_ .node .label text,#chatgpt-mermaid-\_r_3m1\_ .image-shape .label,#chatgpt-mermaid-\_r_3m1\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3m1\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .rough-node .label,#chatgpt-mermaid-\_r_3m1\_ .node .label,#chatgpt-mermaid-\_r_3m1\_ .image-shape .label,#chatgpt-mermaid-\_r_3m1\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3m1\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3m1\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m1\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m1\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3m1\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3m1\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3m1\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3m1\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3m1\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3m1\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m1\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3m1\_ .icon-shape,#chatgpt-mermaid-\_r_3m1\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3m1\_ .icon-shape p,#chatgpt-mermaid-\_r_3m1\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3m1\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3m1\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3m1\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3m1\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3m1\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3m1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3m1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3m1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3m1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3m1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m1\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3m1\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3m1\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3m1\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3m1\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .node rect,#chatgpt-mermaid-\_r_3m1\_ .node circle,#chatgpt-mermaid-\_r_3m1\_ .node ellipse,#chatgpt-mermaid-\_r_3m1\_ .node polygon,#chatgpt-mermaid-\_r_3m1\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3m1\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3m1\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3m1\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3m1\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Latch target leafAllocate new pageRedistribute entriesEstablish sibling andboundary metadataPublish structural changesafelyInstall parent separatorRelease relevant latches

The precise publication order, logging protocol and search behavior are crucial.

A page split must not temporarily make keys unreachable to concurrent readers.

It must also be recoverable after a crash, which requires WAL or an equivalent persistence protocol.

## **9.7 Logical locks versus structural modifications**

Suppose transaction T1 owns an exclusive lock on account key 101.

A B-tree split moves that record from page 50 to page 51.

The logical protection must remain valid even though the record's physical location changes.

Engines handle this through stable logical identities, lock metadata adjustments or engine-specific record-lock migration mechanisms.

This is why a lock manager cannot always treat a physical page offset as a permanently stable logical row identity.

# **10. Buffer pool synchronization**

## **10.1 Revisiting MiniDB v0.4**

From Lesson 24, a buffer pool contains:

```
Page table
Buffer frames
Pin counts
Dirty flags
Replacement metadata
I/O state
```

A concurrent implementation must protect each of these structures.

## **10.2 Buffer frame state machine**

\#chatgpt-mermaid-\_r_3m6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3m6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3m6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3m6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3m6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3m6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3m6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3m6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3m6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3m6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3m6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3m6\_ p{margin:0;}#chatgpt-mermaid-\_r_3m6\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m6\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3m6\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3m6\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3m6\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_3m6\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_3m6\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_3m6\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_3m6\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3m6\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_3m6\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_3m6\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_3m6\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3m6\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3m6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3m6\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_3m6\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m6\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m6\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_3m6\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_3m6\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3m6\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3m6\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3m6\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3m6\_ .cluster-label,#chatgpt-mermaid-\_r_3m6\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3m6\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3m6\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3m6\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_3m6\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_3m6\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_3m6\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_3m6\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_3m6\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3m6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3m6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3m6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}FreeLoadingResidentFlushingEvictingReserve frameRead completedRead failedDirty writebackWrite completedUnpinned victim reservedMapping removed

Pinning and dirty status are additional state dimensions; they are not mutually exclusive lifecycle states.

## **10.3 Synchronization responsibilities**

| Structure          | Typical protection                       |
| ------------------ | ---------------------------------------- |
| Page-table mapping | Partitioned mutex or equivalent          |
| Frame metadata     | Atomic state or header lock              |
| Page contents      | Shared/exclusive content latch           |
| Pin count          | Atomic operations or metadata lock       |
| I/O completion     | Condition/event or specialized primitive |
| Replacement policy | Partitioned or atomic coordination       |
| Dirty writeback    | I/O state and WAL ordering               |

## **10.4 Pin versus latch**

A pin prevents a buffer frame from being reclaimed or reassigned while in use.

A latch protects the frame's contents against incompatible concurrent access.

```
Pin frame
    Acquire shared page latch
        Read page
    Release page latch
Unpin frame
```

A pinned frame is not necessarily exclusively accessible.

A latched page is not necessarily logically locked by a transaction.

## **10.5 Buffer-pool race: duplicate page loading**

Without coordination:

```
Worker A: Page 100 not cached
Worker B: Page 100 not cached

Worker A loads Page 100 into Frame 1
Worker B loads Page 100 into Frame 2
```

Now two physical frames represent the same logical page.

If one is modified, the other may become inconsistent.

A correct page-table protocol reserves or publishes an in-progress mapping so competing workers wait for the same load rather than independently creating duplicate cached pages.

## **10.6 Eviction race**

Unsafe sequence:

```
Evictor observes pin_count = 0
Reader finds existing page mapping
Reader increments pin_count
Evictor reuses frame
Reader accesses wrong page
```

The lookup, pin acquisition and eviction reservation must be coordinated.

A generation counter can help detect stale frame references, but it does not replace correct lifetime management.

## **10.7 Dirty-page flush race**

A flusher copies a dirty page and starts disk I/O.

Meanwhile, a writer modifies the page again.

The flusher must not blindly clear the dirty flag when its earlier write completes.

Possible designs use:

- Dirty generations.
- Page LSN comparisons.
- Explicit writeback state.
- Stable page images.
- Re-dirty tracking.

The WAL-before-data rule also requires the relevant log records to be durable before the corresponding modified data page is persisted.

This is the direct bridge to Lesson 30.

# **11. SQL Server, PostgreSQL and InnoDB implementation internals**

## **11.1 SQL Server lock manager**

SQL Server exposes a rich hierarchy of logical resources and lock modes.

\#chatgpt-mermaid-\_r_3mj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3mj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3mj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3mj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3mj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3mj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3mj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3mj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3mj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3mj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3mj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3mj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3mj\_ p{margin:0;}#chatgpt-mermaid-\_r_3mj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3mj\_ .label text,#chatgpt-mermaid-\_r_3mj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ .node rect,#chatgpt-mermaid-\_r_3mj\_ .node circle,#chatgpt-mermaid-\_r_3mj\_ .node ellipse,#chatgpt-mermaid-\_r_3mj\_ .node polygon,#chatgpt-mermaid-\_r_3mj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .rough-node .label text,#chatgpt-mermaid-\_r_3mj\_ .node .label text,#chatgpt-mermaid-\_r_3mj\_ .image-shape .label,#chatgpt-mermaid-\_r_3mj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3mj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .rough-node .label,#chatgpt-mermaid-\_r_3mj\_ .node .label,#chatgpt-mermaid-\_r_3mj\_ .image-shape .label,#chatgpt-mermaid-\_r_3mj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3mj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3mj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3mj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3mj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3mj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3mj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3mj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3mj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3mj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3mj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3mj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3mj\_ .icon-shape,#chatgpt-mermaid-\_r_3mj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3mj\_ .icon-shape p,#chatgpt-mermaid-\_r_3mj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3mj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3mj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3mj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3mj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3mj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3mj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3mj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3mj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3mj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3mj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3mj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3mj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3mj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3mj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3mj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3mj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .node rect,#chatgpt-mermaid-\_r_3mj\_ .node circle,#chatgpt-mermaid-\_r_3mj\_ .node ellipse,#chatgpt-mermaid-\_r_3mj\_ .node polygon,#chatgpt-mermaid-\_r_3mj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3mj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3mj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3mj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3mj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3mj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Query execution workerTransaction contextLock managerResource lookupGranted lock ownersWaiting requestsConversion requestsDeadlock monitorBuffer managerPage latchesBuffer I/O synchronization

Because SQL Server is proprietary, this diagram represents documented responsibilities and conceptual architecture, not a reconstruction of its private source code.

### **Resource types**

| Resource    | Description                                                |
| ----------- | ---------------------------------------------------------- |
| RID         | Heap row identifier                                        |
| KEY         | Index key resource                                         |
| PAGE        | Database page                                              |
| HoBT        | Heap or B-tree                                             |
| OBJECT      | Database object                                            |
| DATABASE    | Database-level resource                                    |
| METADATA    | Metadata resource                                          |
| APPLICATION | Application-defined lock                                   |
| XACT        | Transaction-related resource in applicable implementations |

### **Schema locks**

SQL Server uses schema stability and schema modification locks.

| Mode  | Purpose                                    |
| ----- | ------------------------------------------ |
| Sch-S | Protect schema stability during operations |
| Sch-M | Protect schema modification                |

Even queries using `NOLOCK` can acquire schema stability locks.

Therefore, `NOLOCK` does not mean that a query can never block.

### **Update-lock pattern**

```
BEGIN TRANSACTION;

SELECT balance_units
FROM dbo.accounts WITH (UPDLOCK)
WHERE account_id = 101;

UPDATE dbo.accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;

COMMIT TRANSACTION;
```

`UPDLOCK` can coordinate read-before-update workflows.

However, an atomic conditional update is often simpler when the business invariant concerns only one row.

### **Application locks**

SQL Server supports logical application resources using `sp_getapplock`.

```
BEGIN TRANSACTION;

DECLARE @result INT;

EXEC @result = sys.sp_getapplock
    @Resource = N'customer-credit-limit:101',
    @LockMode = 'Exclusive',
    @LockOwner = 'Transaction',
    @LockTimeout = 5000;

IF @result < 0
BEGIN
    ROLLBACK TRANSACTION;
    THROW 50001, 'Unable to acquire credit-limit lock', 1;
END;

-- Read and modify customer exposure here.

COMMIT TRANSACTION;
```

This can coordinate a business invariant spanning several rows or tables, provided every relevant operation follows the same locking convention.

### **Optimized locking**

On supported SQL Server versions and platforms, optimized locking can reduce the number and duration of conventional row/page locks.

Its mechanisms include transaction ID locking and, in applicable configurations, Lock After Qualification.

Consequently, traditional statements such as “every modified row retains an X lock until commit” must be interpreted in the context of the engine version and configuration.

### **Lock waits versus latch waits**

| Wait category    | Interpretation                              |
| ---------------- | ------------------------------------------- |
| `LCK_M_S`        | Waiting for shared logical lock             |
| `LCK_M_X`        | Waiting for exclusive logical lock          |
| `LCK_M_U`        | Waiting for update logical lock             |
| `PAGELATCH_SH`   | Shared in-memory page-latch contention      |
| `PAGELATCH_EX`   | Exclusive in-memory page-latch contention   |
| `PAGEIOLATCH_SH` | Waiting on page-related I/O synchronization |
| `WRITELOG`       | Transaction-log flush wait                  |

The distinction between `PAGELATCH_EX` and `PAGEIOLATCH_EX` is particularly important.

The first does not, by itself, indicate slow disk storage.

### **Last-page insert contention**

A monotonically increasing clustered index key concentrates insertions near the rightmost leaf page.

```
Leaf 1 → Leaf 2 → Leaf 3 → Rightmost leaf
                                  ↑
                              Worker A
                              Worker B
                              Worker C
```

Many transactions may insert different logical keys without conflicting row locks, yet contend for the same physical page latch.

SQL Server's `OPTIMIZE_FOR_SEQUENTIAL_KEY` option can improve throughput for certain high-concurrency sequential-key insert workloads.

It is not a general-purpose fix for all latch contention.

## **11.2 PostgreSQL locking architecture**

PostgreSQL uses several distinct synchronization subsystems.

### **PostgreSQL concurrency primitives**

**Heavyweight locks**

Relations, transaction IDs, advisory locks, other logical resources

**Tuple locking**

Heap tuple metadata, XIDs and MultiXact information

**LWLocks**

Shared-memory structures and buffer content synchronization

**Spinlocks**

Very short internal critical sections

**Predicate locks**

Serializable Snapshot Isolation dependency tracking

**Buffer pins**

Protect buffer lifetime

### **Heavyweight relation locks**

PostgreSQL exposes eight principal table-level lock modes.

| Mode                   | Common associated operation                 |
| ---------------------- | ------------------------------------------- |
| ACCESS SHARE           | Ordinary SELECT                             |
| ROW SHARE              | SELECT FOR UPDATE or similar locking reads  |
| ROW EXCLUSIVE          | INSERT, UPDATE, DELETE                      |
| SHARE UPDATE EXCLUSIVE | VACUUM and certain maintenance operations   |
| SHARE                  | Certain index creation operations           |
| SHARE ROW EXCLUSIVE    | Certain DDL and explicit locking operations |
| EXCLUSIVE              | Strong relation-level exclusion             |
| ACCESS EXCLUSIVE       | DROP, TRUNCATE and many schema changes      |

The names `ROW SHARE` and `ROW EXCLUSIVE` refer to table-level modes, not individual row locks.

### **Row-level modes**

PostgreSQL supports:

```
SELECT ... FOR KEY SHARE;
SELECT ... FOR SHARE;
SELECT ... FOR NO KEY UPDATE;
SELECT ... FOR UPDATE;
```

### **PostgreSQL row-lock compatibility**

| Held / requested | KS | S | NKU | U |
| ---------------- | -- | - | --- | - |
| KEY SHARE        |    |   |     |   |
| SHARE            |    |   |     |   |
| NO KEY UPDATE    |    |   |     |   |
| UPDATE           |    |   |     |   |

KS = KEY SHARE, S = SHARE, NKU = NO KEY UPDATE, U = UPDATE.

### **Tuple locking and MultiXact**

PostgreSQL stores substantial row-lock information in heap tuple metadata.

The tuple's `xmax` and associated flags can represent:

- A deleting transaction.
- An updating transaction.
- A row-locking transaction.
- A MultiXact identifier representing multiple lockers.

This is why PostgreSQL does not need a conventional heavyweight lock-table entry for every row locked by a transaction.

When waiting for a row modification, a backend may wait on the responsible transaction ID.

Consequently, `pg_locks` does not necessarily show every held row lock directly.

### **LWLocks**

Lightweight locks protect shared-memory structures.

Examples of protected areas include:

- Buffer contents.
- Shared buffer mappings.
- WAL-related structures.
- Transaction metadata.
- Shared process information.

They differ from heavyweight transaction locks and have their own wait-event reporting.

### **Advisory locks**

PostgreSQL supports application-defined advisory locks.

```
BEGIN;

SELECT pg_advisory_xact_lock(101);

-- Coordinate customer-level business operations.

COMMIT;
```

Advisory locks are cooperative. They protect the business invariant only when all relevant application paths acquire the corresponding lock.

Transaction-scoped advisory locks are automatically released when the transaction ends.

### **Deadlock detection**

PostgreSQL uses `deadlock_timeout` to control how long a backend normally waits before initiating deadlock checking.

This is distinct from `lock_timeout`, which limits how long a statement waits to acquire a lock.

The deadlock detector can reason about both conflicting lock holders and certain wait-queue ordering dependencies.

### **Source-code investigation**

| PostgreSQL source file                   | Responsibility                           |
| ---------------------------------------- | ---------------------------------------- |
| `src/backend/storage/lmgr/lock.c`        | Heavyweight lock manager                 |
| `src/backend/storage/lmgr/proc.c`        | Backend waiting and wake-up coordination |
| `src/backend/storage/lmgr/deadlock.c`    | Deadlock detection                       |
| `src/backend/storage/lmgr/lwlock.c`      | Lightweight locks                        |
| `src/backend/storage/lmgr/spin.c`        | Spinlock-related implementation          |
| `src/backend/storage/lmgr/predicate.c`   | SSI predicate locks                      |
| `src/backend/access/transam/multixact.c` | Multiple transaction lockers             |
| `src/backend/access/heap/heapam.c`       | Heap tuple operations                    |
| `src/backend/access/nbtree/nbtsearch.c`  | B-tree search                            |
| `src/backend/access/nbtree/nbtinsert.c`  | B-tree insertion                         |
| `src/backend/storage/buffer/bufmgr.c`    | Buffer management                        |

Important source symbols to investigate include:

```
LockAcquireExtended
LockRelease
DeadLockCheck
LWLockAcquire
LWLockRelease
heap_lock_tuple
ReadBufferExtended
```

A useful local source investigation:

```
git clone --depth 1 \
  --branch REL_18_STABLE \
  https://github.com/postgres/postgres.git

cd postgres

rg -n 'LockAcquireExtended|DeadLockCheck' \
  src/backend/storage/lmgr

rg -n 'LWLockAcquire|LWLockRelease' \
  src/backend/storage/lmgr/lwlock.c

rg -n 'heap_lock_tuple' \
  src/backend/access/heap
```

## **11.3 MySQL InnoDB lock manager**

InnoDB integrates transaction locks with its index-oriented storage architecture.

\#chatgpt-mermaid-\_r_3nl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3nl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3nl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3nl\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3nl\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3nl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3nl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3nl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3nl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3nl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nl\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3nl\_ p{margin:0;}#chatgpt-mermaid-\_r_3nl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3nl\_ .label text,#chatgpt-mermaid-\_r_3nl\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ .node rect,#chatgpt-mermaid-\_r_3nl\_ .node circle,#chatgpt-mermaid-\_r_3nl\_ .node ellipse,#chatgpt-mermaid-\_r_3nl\_ .node polygon,#chatgpt-mermaid-\_r_3nl\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .rough-node .label text,#chatgpt-mermaid-\_r_3nl\_ .node .label text,#chatgpt-mermaid-\_r_3nl\_ .image-shape .label,#chatgpt-mermaid-\_r_3nl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3nl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .rough-node .label,#chatgpt-mermaid-\_r_3nl\_ .node .label,#chatgpt-mermaid-\_r_3nl\_ .image-shape .label,#chatgpt-mermaid-\_r_3nl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3nl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3nl\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nl\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nl\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3nl\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3nl\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3nl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3nl\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3nl\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3nl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3nl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3nl\_ .icon-shape,#chatgpt-mermaid-\_r_3nl\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3nl\_ .icon-shape p,#chatgpt-mermaid-\_r_3nl\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3nl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3nl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3nl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3nl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3nl\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3nl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3nl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3nl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3nl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3nl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3nl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .node rect,#chatgpt-mermaid-\_r_3nl\_ .node circle,#chatgpt-mermaid-\_r_3nl\_ .node ellipse,#chatgpt-mermaid-\_r_3nl\_ .node polygon,#chatgpt-mermaid-\_r_3nl\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3nl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3nl\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3nl\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3nl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3nl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MySQL statementInnoDB transactionInnoDB lock systemTable intention locksIndex record locksGap and next-key locksInsert intention locksWait queuesDeadlock detectionB-tree and buffer poolInternal mutexes andrw-locks

### **InnoDB lock types**

| Lock type              | Purpose                                 |
| ---------------------- | --------------------------------------- |
| S                      | Shared record protection                |
| X                      | Exclusive record protection             |
| IS                     | Table-level intention shared            |
| IX                     | Table-level intention exclusive         |
| Record lock            | Protect index record                    |
| Gap lock               | Inhibit insertion into interval         |
| Next-key lock          | Record plus preceding gap               |
| Insert intention       | Coordinate insertion into gap           |
| AUTO-INC               | Certain auto-increment allocation modes |
| Spatial predicate lock | Protect applicable spatial predicates   |

MySQL's metadata-locking subsystem is separate from ordinary InnoDB record locking.

### **Record-lock representation**

InnoDB can represent record locks using structures associated with index pages and record-position bitmaps.

Conceptually:

```
Index page 500
├── Record 1
├── Record 2
├── Record 3
├── Record 4
└── Record 5

Transaction lock bitmap:
    0 1 0 1 0
```

This can represent multiple protected records using one lock structure under suitable conditions.

Physical page splits, record movement and index modifications require appropriate maintenance of lock information.

### **Locking reads**

```
START TRANSACTION;

SELECT balance_units
FROM accounts
WHERE account_id = 101
FOR UPDATE;

UPDATE accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;

COMMIT;
```

Under InnoDB repeatable read, `FOR UPDATE` is a locking current read rather than an ordinary historical consistent read.

### **Deadlock detection**

InnoDB normally detects deadlocks and rolls back a victim transaction.

Victim selection attempts to minimize rollback work, with transaction size among the relevant considerations.

At extreme contention levels, deadlock-detection work can itself become expensive.

The `innodb_deadlock_detect` setting controls this mechanism. Disabling it changes failure resolution toward lock-wait timeouts and requires careful operational consideration.

### **Lock-wait timeout**

`innodb_lock_wait_timeout` controls applicable InnoDB row-lock waits.

By default, a lock-wait timeout generally rolls back the failed statement rather than the entire transaction.

Applications must not assume that the transaction has automatically ended.

Deadlock victim handling is different: InnoDB rolls back the selected victim transaction.

### **Source-code investigation**

| MySQL source file                      | Responsibility                      |
| -------------------------------------- | ----------------------------------- |
| `storage/innobase/lock/lock0lock.cc`   | Core lock management                |
| `storage/innobase/lock/lock0wait.cc`   | Lock waiting and related processing |
| `storage/innobase/include/lock0lock.h` | Lock interfaces                     |
| `storage/innobase/include/lock0priv.h` | Internal lock structures            |
| `storage/innobase/sync/sync0rw.cc`     | Reader-writer synchronization       |
| `storage/innobase/btr/btr0cur.cc`      | B-tree cursor operations            |
| `storage/innobase/btr/btr0btr.cc`      | B-tree structural operations        |
| `storage/innobase/buf/buf0buf.cc`      | Buffer-pool internals               |
| `storage/innobase/trx/trx0trx.cc`      | Transaction lifecycle               |
| `sql/mdl.cc`                           | MySQL metadata locking              |

Investigate the source corresponding to your installed MySQL 8.4 release.

```
git clone --depth 1 \
  --branch mysql-8.4.0 \
  https://github.com/mysql/mysql-server.git

cd mysql-server

rg -n 'lock_rec_lock|lock_table' \
  storage/innobase/lock

rg -n 'deadlock|wait_for' \
  storage/innobase/lock/lock0wait.cc
```

The source paths and symbols above are investigation starting points; exact implementations can change between releases.

## **11.4 Cross-engine engineering comparison**

| Capability                    | SQL Server              | PostgreSQL                            | InnoDB                              |
| ----------------------------- | ----------------------- | ------------------------------------- | ----------------------------------- |
| Ordinary default isolation    | Read committed          | Read committed                        | Repeatable read                     |
| Shared logical locks          | Yes                     | Yes                                   | Yes                                 |
| Dedicated U mode              | Yes                     | Different row-lock modes              | Different mechanisms                |
| Multigranularity intent locks | Yes                     | Different relation/tuple architecture | Yes                                 |
| Conventional lock escalation  | Yes                     | No equivalent general mechanism       | No equivalent general mechanism     |
| Serializable protection       | Primarily range locking | SSI                                   | Primarily locking                   |
| Gap locking                   | Key-range mechanisms    | Not InnoDB-style                      | Yes                                 |
| Next-key locking              | Different range modes   | No equivalent                         | Yes                                 |
| Predicate dependency tracking | Different mechanisms    | SSI                                   | Spatial predicate locking differs   |
| Physical synchronization      | Latches and spinlocks   | LWLocks and spinlocks                 | Mutexes and rw-locks                |
| Deadlock detection            | Yes                     | Yes                                   | Yes, configurable                   |
| Advisory/application locks    | `sp_getapplock`         | Advisory locks                        | `GET_LOCK`, with different lifetime |
| Source-code availability      | Proprietary             | Open source                           | Open source                         |

Do not mechanically translate a locking hint or isolation strategy from one engine to another.

# **12. Engineering project — MiniDB v0.9 Lock Manager**

**MiniDB v0.9 — Lock Manager & Latch Implementation**

Python 3.10+ · Standard library · Includes existing v0.6–v0.8 modules

Download MiniDB v0.9 ZIP

**17 automated implementation tests passed**

9 new concurrency tests and 8 existing transaction-manager regression tests.

I extracted the actual MiniDB v0.8 package from Lesson 28, preserved its existing transaction manager, optimizer and statistics modules, and implemented the new locking subsystem as an extension.

## **12.1 Version evolution**

| Version  | Engineering capability                           |
| -------- | ------------------------------------------------ |
| v0.2     | Physical row and page storage                    |
| v0.3     | Persistent B+ tree                               |
| v0.4     | Buffer pool                                      |
| v0.5     | Query execution engine                           |
| v0.6     | Cost-based optimizer                             |
| v0.7     | Cardinality estimation                           |
| v0.8     | MVCC transaction manager                         |
| **v0.9** | **Logical lock manager and reader-writer latch** |
| v0.10    | WAL and recovery                                 |
| v0.11    | Hardware optimization                            |
| v1.0     | Integrated relational database                   |

## **12.2 Implementation architecture**

\#chatgpt-mermaid-\_r_3o4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3o4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3o4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3o4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_3o4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3o4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3o4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3o4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3o4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3o4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3o4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3o4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3o4\_ p{margin:0;}#chatgpt-mermaid-\_r_3o4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3o4\_ .label text,#chatgpt-mermaid-\_r_3o4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ .node rect,#chatgpt-mermaid-\_r_3o4\_ .node circle,#chatgpt-mermaid-\_r_3o4\_ .node ellipse,#chatgpt-mermaid-\_r_3o4\_ .node polygon,#chatgpt-mermaid-\_r_3o4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .rough-node .label text,#chatgpt-mermaid-\_r_3o4\_ .node .label text,#chatgpt-mermaid-\_r_3o4\_ .image-shape .label,#chatgpt-mermaid-\_r_3o4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3o4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .rough-node .label,#chatgpt-mermaid-\_r_3o4\_ .node .label,#chatgpt-mermaid-\_r_3o4\_ .image-shape .label,#chatgpt-mermaid-\_r_3o4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3o4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3o4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3o4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3o4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_3o4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3o4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3o4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3o4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_3o4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3o4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_3o4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3o4\_ .icon-shape,#chatgpt-mermaid-\_r_3o4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_3o4\_ .icon-shape p,#chatgpt-mermaid-\_r_3o4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_3o4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3o4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_3o4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3o4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3o4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3o4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3o4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3o4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3o4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3o4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3o4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3o4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3o4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_3o4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3o4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3o4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .node rect,#chatgpt-mermaid-\_r_3o4\_ .node circle,#chatgpt-mermaid-\_r_3o4\_ .node ellipse,#chatgpt-mermaid-\_r_3o4\_ .node polygon,#chatgpt-mermaid-\_r_3o4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3o4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3o4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3o4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3o4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_3o4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}LockedDatabase v0.9Database v0.8LockManager v0.9MVCC version storeCommit clockPrivate write setsGranted holdersFIFO wait queuesCompatibility matrixWait-for graphCycle detectionAbort requesting victimReader-writer latchFuture physical pageintegration

The logical lock manager is integrated with v0.8 transaction completion.

The reader-writer latch is implemented and tested independently. It is not yet wired into the persistent B-tree or buffer pool.

## **12.3 Package structure**

```
minidb_v09/
├── optimizer_v06.py
├── statistics_v07.py
├── transactions_v08.py
├── test_transactions_v08.py
├── locks_v09.py
└── test_locks_v09.py
```

## **12.4 Lock manager data structures**

The implementation uses:

```
from collections import defaultdict, dequefrom dataclasses import dataclassfrom threading import Condition, Lock@dataclass(eq=False)class Request:    xid: int    mode: strclass LockManager:    def __init__(self):        self.cv = Condition(Lock())        self.holders = defaultdict(dict)        self.queues = defaultdict(deque)        self.waits = 0        self.deadlocks = 0        self.timeouts = 0
```

The holder table has the conceptual form:

```
holders = {    ("table", "accounts"): {        101: "IX",        102: "IX"    },    ("key", "accounts", 500): {        101: "X"    }}
```

The wait queue:

```
queues = {    ("key", "accounts", 500): [        Request(xid=102, mode="X")    ]}
```

A condition variable allows waiting workers to sleep while releasing the lock-manager mutex.

This is critical. Sleeping while retaining the mutex would prevent other workers from releasing the locks needed to make progress.

## **12.5 Compatibility matrix implementation**

```
MODES = (    "IS", "IX", "S",    "U", "SIX", "X")MATRIX = (    (1, 1, 1, 1, 1, 0),    (1, 1, 0, 0, 0, 0),    (1, 0, 1, 1, 0, 0),    (1, 0, 1, 0, 0, 0),    (1, 0, 0, 0, 0, 0),    (0, 0, 0, 0, 0, 0))C = {    (a, b): bool(MATRIX[i][j])    for i, a in enumerate(MODES)    for j, b in enumerate(MODES)}
```

Compatibility checks are constant-time dictionary lookups.

The manager checks the requested mode against every other granted holder.

## **12.6 Lock-mode conversion**

The implementation combines an existing mode with the newly requested mode.

```
def join(a, b):    if a is None or a == b:        return b    if "X" in (a, b):        return "X"    if "IS" in (a, b):        return b if a == "IS" else a    if {a, b} == {"S", "U"}:        return "U"    if set((a, b)) <= {"S", "IX", "SIX"}:        return "SIX"    raise ValueError("unsupported conversion")
```

Examples:

| Existing | Requested | Result |
| -------- | --------- | ------ |
| IS       | IX        | IX     |
| S        | U         | U      |
| S        | IX        | SIX    |
| U        | X         | X      |
| X        | S         | X      |

The implementation does not silently downgrade existing locks.

It supports a deliberately limited set of conversion combinations.

## **12.7 FIFO acquisition**

The essential acquisition loop is:

```
with self.cv:    old = self.holders[resource].get(xid)    target = join(old, mode)    if old == target:        return    request = Request(xid, target)    queue = self.queues[resource]    queue.append(request)    while True:        compatible = all(            owner == xid or C[target, held]            for owner, held            in self.holders[resource].items()        )        if queue[0] is request and compatible:            self.holders[resource][xid] = target            break        # Check deadlock and timeout.        self.cv.wait(remaining)
```

The downloadable implementation additionally handles request removal, exception paths, wake-up notifications and timeout accounting.

A newly arriving reader cannot bypass an already queued writer simply because it is compatible with the current holder.

## **12.8 Wait-for graph construction**

```
def _graph(self):    graph = defaultdict(set)    for resource, queue in self.queues.items():        earlier = []        for request in queue:            graph[request.xid].update(                owner                for owner, mode                in self.holders.get(                    resource, {}                ).items()                if owner != request.xid                and not C[request.mode, mode]            )            graph[request.xid].update(                owner                for owner in earlier                if owner != request.xid            )            earlier.append(request.xid)    return graph
```

This graph accounts for two dependency classes.

| Dependency        | Reason                                            |
| ----------------- | ------------------------------------------------- |
| Holder dependency | Existing granted mode is incompatible             |
| Queue dependency  | FIFO policy prevents bypassing an earlier request |

This is an important improvement over a simplistic deadlock detector that examines only granted locks.

## **12.9 Deadlock detection**

The implementation searches for a cycle involving the requesting transaction.

```
def _cycle_from(self, xid):    graph = self._graph()    todo = list(graph.get(xid, ()))    seen = set()    while todo:        current = todo.pop()        if current == xid:            return True        if current not in seen:            seen.add(current)            todo.extend(                graph.get(current, ())            )    return False
```

If the requesting transaction participates in a cycle, MiniDB raises a `Deadlock` exception.

The integrated transaction wrapper then rolls back that transaction and releases its locks.

This victim-selection strategy is simple and deterministic for the detecting request. It is not a cost-based production victim selector.

## **12.10 Timeout handling**

The lock manager uses a monotonic clock.

```
from time import monotonicdeadline = monotonic() + timeoutremaining = deadline - monotonic()if remaining <= 0:    raise LockTimeout(xid)condition.wait(remaining)
```

A monotonic clock is appropriate for measuring elapsed durations because wall-clock adjustments should not extend or shorten a lock timeout unexpectedly.

## **12.11 Integration with MiniDB v0.8**

Rather than rewriting the previous transaction manager, the new implementation subclasses it.

```
from transactions_v08 import Databaseclass LockedDatabase(Database):    def __init__(self, timeout=5.0):        super().__init__()        self.locks = LockManager()        self.timeout = timeout
```

### **Acquiring logical locks**

```
def _acquire(self, tx, resource, mode):    with self.mu:        self.check(tx)    try:        self.locks.acquire(            tx.xid,            resource,            mode,            self.timeout        )    except (Deadlock, LockTimeout):        self.rollback(tx)        raise
```

Notice that the MVCC mutex is released before the potentially blocking lock request.

Otherwise, a waiting transaction could prevent the current lock owner from entering commit or rollback.

### **Multigranularity locking**

```
def lock_key(self, tx, table, key, mode="X"):    if mode not in ("S", "U", "X"):        raise ValueError("leaf mode")    self.lock_table(        tx,        table,        "IS" if mode == "S" else "IX"    )    self._acquire(        tx,        ("key", table, key),        mode    )
```

Every key-lock request obtains the appropriate table intention mode first.

### **Automatic write locking**

```
def write(self, tx, table, key, row):    self.lock_key(        tx,        table,        key,        "X"    )    super().write(        tx,        table,        key,        row    )
```

All writes through the normal database API acquire exclusive logical key locks.

Ordinary snapshot reads continue to use MVCC without automatically acquiring shared key locks.

### **Releasing locks**

```
def finish(self, tx, state):    super().finish(tx, state)    self.locks.release_all(tx.xid)
```

Locks remain held until transaction completion, including when a transaction rolls back to a savepoint.

This conservative retention policy simplifies correctness.

## **12.12 Combining locking with snapshot validation**

Consider:

```
T1 begins snapshot 10
T2 begins snapshot 10

T1 acquires X(A)
T1 writes A
T1 commits at CSN 11

T2 acquires X(A)
T2 attempts to write A
```

The exclusive lock prevents simultaneous ownership.

However, T2's snapshot remains CSN 10.

MiniDB v0.8's write-conflict validation must still reject a stale snapshot write if the base version no longer matches the latest committed version.

**Locking does not automatically make a historical snapshot current.**

This is why the v0.9 implementation retains the existing optimistic validation mechanism.

## **12.13 Reader-writer latch implementation**

The package includes a separate writer-preference latch.

```
from contextlib import contextmanagerfrom threading import Condition, Lockclass RWLatch:    def __init__(self):        self.cv = Condition(Lock())        self.readers = 0        self.writer = False        self.pending = 0    @contextmanager    def shared(self):        with self.cv:            self.cv.wait_for(                lambda:                    not self.writer                    and not self.pending            )            self.readers += 1        try:            yield        finally:            with self.cv:                self.readers -= 1                self.cv.notify_all()
```

Example:

```
latch = RWLatch()page = {"balance": 1000}with latch.shared():    print(page["balance"])with latch.exclusive():    page["balance"] -= 100
```

This latch:

- Allows concurrent readers.
- Excludes readers while a writer owns the latch.
- Prevents new readers from bypassing pending writers.
- Releases ownership through context-manager cleanup.

It is non-reentrant, does not support upgrades and can starve readers under sustained writer pressure.

## **12.14 Actual implementation test results**

### **MiniDB v0.9 validation**

17 / 17 passed

**Compatibility**

Shared locks coexist; incompatible X request times out

PASS

**Intent locks**

Table S conflicts with existing IX

PASS

**FIFO ordering**

Queued writer proceeds before later reader

PASS

**Conversion**

S converts to X

PASS

**Deadlock**

Concurrent two-resource cycle resolved

PASS

**Snapshot conflict**

Stale write rejected; locks released

PASS

**Savepoint**

Partial rollback retains acquired locks

PASS

**MVCC reader**

Historical reader remains isolated

PASS

**Reader-writer latch**

Writer waits for existing reader

PASS

**8 previous v0.8 regression tests**

Visibility, conflicts, savepoints, rollback, garbage collection, write skew and optimizer integration.

I executed the complete test suite. The observed result was:

```
Ran 17 tests in 0.007s

OK
```

The elapsed time is the observed unit-test runtime in this environment, not a throughput or scalability benchmark.

The new tests include real Python threads for FIFO ordering, deadlock resolution and reader-writer latch coordination.

## **12.15 Running the project**

```
unzip minidb_v09.zip -d minidb_v09

cd minidb_v09

python3 -m unittest discover -v
```

## **12.16 Implementation limitations**

| Capability                              | Status                    |
| --------------------------------------- | ------------------------- |
| S, U, X and intent modes                | Implemented               |
| FIFO queues                             | Implemented               |
| Supported lock conversions              | Implemented               |
| Wait-for graph                          | Implemented               |
| Cycle detection                         | Implemented               |
| Requesting-transaction victim selection | Implemented               |
| Timeouts                                | Implemented               |
| MVCC write integration                  | Implemented               |
| Reader-writer latch                     | Implemented independently |
| Lock hash partitioning                  | Not implemented           |
| Cost-based victim selection             | Not implemented           |
| Key-range and gap locking               | Not implemented           |
| Serializable isolation                  | Not implemented           |
| Persistent B-tree latch integration     | Not implemented           |
| Buffer-frame latch integration          | Not implemented           |
| Crash recovery                          | Lesson 30                 |

The lock manager uses one global condition mutex, and the original MVCC commit mutex remains in place.

Each transaction is assumed to be used by one worker at a time. Concurrent operations on the same transaction context and external cancellation of an outstanding acquisition are not supported.

The lower-level lock-manager API also requires callers to follow its ownership and cleanup contract. Hierarchical locking is enforced by the normal `LockedDatabase.lock_key()` path rather than by a general-purpose resource hierarchy validator.

This is a working educational concurrency subsystem, not yet a production database lock manager.

# **13. Execution plan and wait-statistics correlation**

## **13.1 An optimal execution plan can still be slow**

Consider this illustrative query:

```
UPDATE accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;
```

Its execution plan might contain an efficient unique index seek.

| Metric        | Uncontended | Contended |
| ------------- | ----------- | --------- |
| Actual rows   | 1           | 1         |
| Logical reads | 3           | 3         |
| CPU time      | 1 ms        | 1 ms      |
| Lock wait     | 0 ms        | 4,999 ms  |
| Elapsed time  | 1 ms        | 5,000 ms  |

### **Where did the five seconds go?**

Illustrative elapsed-time breakdown

**Uncontended**1 ms

**Contended**5,000 ms

Execution

Lock waiting

Adding another index may not solve this problem.

The appropriate investigation is the transaction holding the conflicting resource, its transaction duration, its execution plan and the business operation it performs.

## **13.2 SQL Server — Inspect active lock requests**

```
SELECT
    request_session_id,
    resource_type,
    resource_database_id,
    resource_associated_entity_id,
    resource_description,
    request_mode,
    request_status,
    request_owner_type
FROM sys.dm_tran_locks
WHERE resource_database_id = DB_ID()
ORDER BY
    request_session_id,
    resource_type;
```

Important columns:

| Column                 | Meaning                           |
| ---------------------- | --------------------------------- |
| `request_session_id`   | Associated session                |
| `resource_type`        | Logical resource category         |
| `request_mode`         | Requested or granted mode         |
| `request_status`       | Grant, wait or conversion status  |
| `resource_description` | Engine-specific resource identity |

A `KEY` resource description is not necessarily the original business primary-key value.

## **13.3 SQL Server — Identify blocking sessions**

```
SELECT
    r.session_id,
    r.blocking_session_id,
    r.status,
    r.wait_type,
    r.wait_time,
    r.wait_resource,
    r.cpu_time,
    r.total_elapsed_time,
    r.logical_reads,
    t.text AS sql_text
FROM sys.dm_exec_requests AS r
OUTER APPLY sys.dm_exec_sql_text(
    r.sql_handle
) AS t
WHERE r.session_id <> @@SPID
ORDER BY r.wait_time DESC;
```

A blocking session may be idle and therefore absent from `sys.dm_exec_requests`.

Inspect session and transaction information as well:

```
SELECT
    s.session_id,
    s.status,
    s.open_transaction_count,
    s.last_request_start_time,
    s.last_request_end_time,
    s.host_name,
    s.program_name,
    at.transaction_begin_time
FROM sys.dm_exec_sessions AS s
LEFT JOIN sys.dm_tran_session_transactions AS st
    ON s.session_id = st.session_id
LEFT JOIN sys.dm_tran_active_transactions AS at
    ON st.transaction_id = at.transaction_id
WHERE s.is_user_process = 1
  AND s.open_transaction_count > 0;
```

This helps identify applications that return to an idle state without committing or rolling back.

## **13.4 SQL Server — Lock and latch wait statistics**

```
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms,
    wait_time_ms - signal_wait_time_ms
        AS resource_wait_time_ms
FROM sys.dm_os_wait_stats
WHERE wait_type LIKE 'LCK_M_%'
   OR wait_type LIKE 'PAGELATCH_%'
   OR wait_type LIKE 'PAGEIOLATCH_%'
   OR wait_type = 'WRITELOG'
ORDER BY wait_time_ms DESC;
```

Wait statistics are cumulative. For workload analysis, capture before-and-after snapshots and calculate deltas.

Do not interpret cumulative waits since instance startup as if they all occurred during the current incident.

## **13.5 SQL Server — Index operational statistics**

```
SELECT
    OBJECT_NAME(s.object_id) AS table_name,
    i.name AS index_name,
    s.leaf_insert_count,
    s.row_lock_count,
    s.row_lock_wait_count,
    s.row_lock_wait_in_ms,
    s.page_lock_count,
    s.page_lock_wait_count,
    s.page_lock_wait_in_ms,
    s.page_latch_wait_count,
    s.page_latch_wait_in_ms,
    s.page_io_latch_wait_count,
    s.page_io_latch_wait_in_ms
FROM sys.dm_db_index_operational_stats(
    DB_ID(), NULL, NULL, NULL
) AS s
JOIN sys.indexes AS i
    ON s.object_id = i.object_id
   AND s.index_id = i.index_id
ORDER BY s.page_latch_wait_in_ms DESC;
```

This connects contention to individual indexes and partitions.

The counters have engine-specific lifetimes and may reset when relevant metadata is removed from cache.

## **13.6 SQL Server — Deadlock graph collection**

SQL Server's `system_health` Extended Events session normally captures `xml_deadlock_report` events.

A dedicated laboratory session can also be created:

```
CREATE EVENT SESSION Lesson29Deadlocks
ON SERVER

ADD EVENT sqlserver.xml_deadlock_report

ADD TARGET package0.ring_buffer;
```

Start:

```
ALTER EVENT SESSION Lesson29Deadlocks
ON SERVER
STATE = START;
```

Read the ring-buffer data:

```
SELECT
    CAST(t.target_data AS XML) AS target_xml
FROM sys.dm_xe_sessions AS s
JOIN sys.dm_xe_session_targets AS t
    ON s.address = t.event_session_address
WHERE s.name = 'Lesson29Deadlocks';
```

For production retention, an appropriately configured event-file target is generally preferable to relying exclusively on a ring buffer.

A deadlock graph contains information about:

```
Deadlock
├── Victim list
├── Process list
│   ├── Execution stack
│   ├── Input buffer
│   └── Transaction information
└── Resource list
    ├── Owners
    └── Waiters
```

The most valuable question is not merely which statement was selected as the victim, but which resource-acquisition sequence created the cycle.

## **13.7 PostgreSQL — Inspect blockers**

```
SELECT
    a.pid,
    a.usename,
    a.state,
    a.xact_start,
    now() - a.xact_start AS transaction_age,
    a.wait_event_type,
    a.wait_event,
    pg_blocking_pids(a.pid) AS blockers,
    a.query
FROM pg_stat_activity AS a
WHERE cardinality(
    pg_blocking_pids(a.pid)
) > 0;
```

Expand the blocking relationships:

```
SELECT
    waiting.pid AS waiting_pid,
    waiting.query AS waiting_query,
    blocking.pid AS blocking_pid,
    blocking.query AS blocking_query,
    blocking.xact_start AS blocker_xact_start
FROM pg_stat_activity AS waiting
CROSS JOIN LATERAL
    unnest(pg_blocking_pids(waiting.pid))
    AS blocker(pid)
JOIN pg_stat_activity AS blocking
    ON blocking.pid = blocker.pid;
```

## **13.8 PostgreSQL — Inspect lock modes**

```
SELECT
    pid,
    locktype,
    relation::regclass AS relation_name,
    page,
    tuple,
    transactionid,
    virtualxid,
    mode,
    granted,
    fastpath
FROM pg_locks
ORDER BY granted, pid;
```

A wait on `transactionid` can indicate waiting for another transaction's row modification to complete.

This is normal in PostgreSQL's tuple-locking architecture.

## **13.9 PostgreSQL — Wait-event interpretation**

| Wait event type | Typical investigation                  |
| --------------- | -------------------------------------- |
| Lock            | Heavyweight logical lock               |
| LWLock          | Internal shared-memory synchronization |
| BufferPin       | Buffer lifetime-related waiting        |
| IO              | Storage or related I/O                 |
| Client          | Waiting for client activity            |
| IPC             | Interprocess coordination              |

Inspect:

```
SELECT
    wait_event_type,
    wait_event,
    COUNT(*) AS session_count
FROM pg_stat_activity
WHERE wait_event IS NOT NULL
GROUP BY
    wait_event_type,
    wait_event
ORDER BY session_count DESC;
```

This is a point-in-time observation, not a cumulative wait-duration report.

Repeated sampling or suitable observability extensions can provide a more complete picture.

## **13.10 PostgreSQL — Deadlock and lock-wait logging**

Relevant settings:

```
SHOW deadlock_timeout;
SHOW lock_timeout;
SHOW statement_timeout;
SHOW log_lock_waits;
```

For a dedicated laboratory session:

```
SET lock_timeout = '5s';
SET statement_timeout = '30s';
```

These timeouts protect different boundaries.

A lock timeout limits individual lock acquisition waits, whereas statement timeout limits overall statement execution.

## **13.11 MySQL — Inspect InnoDB lock ownership**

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

The output can identify:

```
RECORD
TABLE
S
X
IS
IX
GAP
REC_NOT_GAP
INSERT_INTENTION
```

Exact mode combinations depend on the lock being represented.

## **13.12 MySQL — Inspect blocking relationships**

```
SELECT
    w.REQUESTING_ENGINE_TRANSACTION_ID
        AS waiting_trx,
    w.BLOCKING_ENGINE_TRANSACTION_ID
        AS blocking_trx,
    requested.OBJECT_NAME,
    requested.INDEX_NAME,
    requested.LOCK_MODE
        AS requested_mode,
    blocking.LOCK_MODE
        AS blocking_mode,
    requested.LOCK_DATA
FROM performance_schema.data_lock_waits AS w
JOIN performance_schema.data_locks AS requested
    ON requested.ENGINE_LOCK_ID =
       w.REQUESTING_ENGINE_LOCK_ID
   AND requested.ENGINE = w.ENGINE
JOIN performance_schema.data_locks AS blocking
    ON blocking.ENGINE_LOCK_ID =
       w.BLOCKING_ENGINE_LOCK_ID
   AND blocking.ENGINE = w.ENGINE;
```

Additional diagnostics:

```
SHOW ENGINE INNODB STATUS;
```

Investigate the `LATEST DETECTED DEADLOCK` and `TRANSACTIONS` sections.

## **13.13 MySQL — Metadata locks**

A query may be blocked by metadata locking rather than an InnoDB record lock.

```
SELECT
    OBJECT_TYPE,
    OBJECT_SCHEMA,
    OBJECT_NAME,
    LOCK_TYPE,
    LOCK_DURATION,
    LOCK_STATUS,
    OWNER_THREAD_ID
FROM performance_schema.metadata_locks
WHERE LOCK_STATUS = 'PENDING';
```

A long-running transaction can retain metadata protection that prevents a schema change from completing.

A queued schema change can then contribute to broader blocking.

## **13.14 Execution plan determines lock footprint**

Consider:

```
UPDATE payments
SET status = 'PROCESSED'
WHERE merchant_id = 101
  AND status = 'PENDING';
```

Without a suitable index:

```
Table or broad index scan
    → Examine many records
    → Identify matching records
    → Modify matching records
```

With a suitable index:

```
CREATE INDEX ix_payments_merchant_status
ON payments (merchant_id, status);
```

Possible plan:

```
Selective index access
    → Examine relevant records
    → Modify matching records
```

### **Access path and potential contention footprint**

**Broad scan**

**Selective index access**

Matching records

Additional examined records

Examined records are not necessarily all locked or retained. Actual lock acquisition depends on engine, isolation, qualification and access method.

Better access paths can reduce transaction duration and lock footprint.

However, additional indexes also increase write maintenance and introduce additional resources that concurrent transactions may need to coordinate.

Index engineering and concurrency engineering must therefore be considered together.

# **14. Enterprise banking scenarios and practical laboratories**

The following SQL laboratories are designed for isolated test databases and separate database sessions. Their expected results follow the documented concurrency models; I have not executed them against live database servers during this lesson.

## **14.1 Laboratory 01 — Common banking schema**

```
CREATE TABLE l29_accounts (
    account_id BIGINT PRIMARY KEY,
    customer_id BIGINT NOT NULL,
    balance_units BIGINT NOT NULL,
    CHECK (balance_units >= 0)
);

INSERT INTO l29_accounts
VALUES
    (101, 1, 100000),
    (202, 2, 100000),
    (303, 3, 100000);
```

The balance uses integer monetary units.

Initial total:

\\[ 100000+100000+100000=300000 \\]

Assuming cents, the total is $3,000.

## **14.2 Laboratory 02 — Observe ordinary blocking**

Session A:

```
BEGIN TRANSACTION;

UPDATE l29_accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;

-- Leave transaction open.
```

Session B:

```
BEGIN TRANSACTION;

UPDATE l29_accounts
SET balance_units = balance_units - 2000
WHERE account_id = 101;
```

Session B should wait for the conflicting modification to be resolved.

Use a third session to inspect blocking diagnostics.

Then finish Session A:

```
COMMIT;
```

Session B should normally proceed under ordinary read committed semantics, subject to constraints, timeout and engine configuration.

Finish Session B:

```
ROLLBACK;
```

For MySQL, use `START TRANSACTION` instead of `BEGIN TRANSACTION`.

## **14.3 Laboratory 03 — Reproduce a two-account deadlock**

Reset account balances before starting.

Session A:

```
BEGIN TRANSACTION;

UPDATE l29_accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;
```

Session B:

```
BEGIN TRANSACTION;

UPDATE l29_accounts
SET balance_units = balance_units - 2000
WHERE account_id = 202;
```

Session A:

```
UPDATE l29_accounts
SET balance_units = balance_units + 1000
WHERE account_id = 202;
```

Session A waits.

Session B:

```
UPDATE l29_accounts
SET balance_units = balance_units + 2000
WHERE account_id = 101;
```

The intended wait-for cycle is:

```
Session A owns account 101
Session A waits for account 202

Session B owns account 202
Session B waits for account 101
```

Expected engine behavior:

| Engine     | Typical deadlock error |
| ---------- | ---------------------- |
| SQL Server | 1205                   |
| PostgreSQL | SQLSTATE 40P01         |
| MySQL      | 1213                   |

One transaction should be selected as the victim when deadlock detection is active.

Roll back or complete the remaining transaction explicitly. In PostgreSQL, clean up the failed transaction with `ROLLBACK`.

## **14.4 Laboratory 04 — Prevent opposite-order transfer deadlocks**

Use the same lock order for both transfer directions.

```
Transfer A → B:
    Lock A
    Lock B

Transfer B → A:
    Lock A
    Lock B
```

PostgreSQL and MySQL locking reads:

```
BEGIN;

SELECT *
FROM l29_accounts
WHERE account_id = 101
FOR UPDATE;

SELECT *
FROM l29_accounts
WHERE account_id = 202
FOR UPDATE;

-- Perform validated transfer.

COMMIT;
```

SQL Server equivalent pattern:

```
BEGIN TRANSACTION;

SELECT *
FROM l29_accounts WITH (UPDLOCK)
WHERE account_id = 101;

SELECT *
FROM l29_accounts WITH (UPDLOCK)
WHERE account_id = 202;

-- Perform validated transfer.

COMMIT TRANSACTION;
```

Acquire resources using separate ordered operations when deterministic acquisition order is important.

An `ORDER BY` clause alone is not a universal guarantee that the optimizer acquires every underlying lock in that order.

## **14.5 Laboratory 05 — SQL Server update-lock conversion**

Session A:

```
SET TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

BEGIN TRANSACTION;

SELECT balance_units
FROM l29_accounts
WHERE account_id = 101;
```

Session B executes the same statements.

Both sessions now attempt to update account 101.

This can produce a shared-to-exclusive conversion deadlock.

Repeat using:

```
SELECT balance_units
FROM l29_accounts WITH (UPDLOCK)
WHERE account_id = 101;
```

The second transaction should normally wait earlier, reducing this particular conversion-deadlock pattern.

## **14.6 Laboratory 06 — InnoDB next-key locking**

Create a separate table:

```
CREATE TABLE l29_keys (
    id INT PRIMARY KEY,
    amount INT NOT NULL
) ENGINE = InnoDB;

INSERT INTO l29_keys
VALUES
    (10, 100),
    (20, 200),
    (30, 300);
```

Session A:

```
SET TRANSACTION ISOLATION LEVEL
    REPEATABLE READ;

START TRANSACTION;

SELECT *
FROM l29_keys
WHERE id BETWEEN 10 AND 20
FOR UPDATE;
```

Session B:

```
START TRANSACTION;

INSERT INTO l29_keys
VALUES (15, 150);
```

The insertion should wait under the intended next-key locking behavior.

Inspect:

```
SELECT *
FROM performance_schema.data_lock_waits;
```

Then release Session A and clean up both transactions.

Repeat using read committed to investigate how the gap-lock footprint changes.

## **14.7 Laboratory 07 — PostgreSQL predicate locks**

Session A:

```
BEGIN ISOLATION LEVEL SERIALIZABLE;

SELECT SUM(balance_units)
FROM l29_accounts
WHERE customer_id = 1;
```

Session B:

```
SELECT
    pid,
    locktype,
    relation::regclass,
    page,
    tuple,
    mode
FROM pg_locks
WHERE mode = 'SIReadLock';
```

Compare the predicate-read footprint before and after creating:

```
CREATE INDEX ix_l29_accounts_customer
ON l29_accounts(customer_id);
```

Use a sufficiently large test table to make alternative access paths meaningful.

The optimizer may still choose a sequential scan for a small table.

The purpose is to observe how the execution plan can influence SSI predicate-lock granularity.

## **14.8 Laboratory 08 — NOWAIT and SKIP LOCKED**

PostgreSQL and MySQL support locking-read variants such as:

```
SELECT *
FROM l29_accounts
WHERE account_id = 101
FOR UPDATE NOWAIT;
```

This requests immediate failure rather than waiting for an incompatible row lock.

Another variant:

```
SELECT *
FROM l29_accounts
ORDER BY account_id
LIMIT 1
FOR UPDATE SKIP LOCKED;
```

`SKIP LOCKED` is useful for certain work-queue consumers.

It is not appropriate for calculating a complete account balance or financial exposure, because locked records can be omitted.

SQL Server has related but nonidentical mechanisms, including `NOWAIT` and `READPAST` hints, with configuration and isolation restrictions.

## **14.9 Laboratory 09 — MiniDB threaded deadlock**

After extracting the v0.9 package, create `demo_deadlock.py`:

```
from threading import Thread, Barrierfrom locks_v09 import (    LockedDatabase,    Deadlock,    LockTimeout)db = LockedDatabase(timeout=5.0)db.create_table("accounts")barrier = Barrier(2)def worker(first, second):    tx = db.begin("SNAPSHOT")    try:        db.lock_key(            tx, "accounts", first, "X"        )        print(            f"T{tx.xid} owns {first}"        )        barrier.wait(timeout=3)        db.lock_key(            tx, "accounts", second, "X"        )        db.commit(tx)
```

Expected behavior:

```
T1 owns 101
T2 owns 202

One transaction receives Deadlock.
The surviving transaction commits.

Deadlocks: 1
Timeouts: 0
```

The exact victim and print ordering depend on thread scheduling.

The package's automated deadlock test already exercises the corresponding cycle-resolution behavior.

## **14.10 Laboratory 10 — Measure latch contention**

```
from threading import Threadfrom time import perf_counterfrom locks_v09 import RWLatchlatch = RWLatch()counter = 0def writer(iterations):    global counter    for _ in range(iterations):        with latch.exclusive():            counter += 1workers = 8iterations = 10000threads = [    Thread(        target=writer,        args=(iterations,)    )    for _ in range(workers)]start = perf_counter()for thread in threads:    thread.start()
```

Repeat with 1, 2, 4, 8 and 16 threads.

Investigate whether increasing concurrency improves or reduces throughput.

This Python experiment measures Python runtime synchronization behavior, including interpreter and scheduling effects. It does not directly reproduce native SQL Server, PostgreSQL or InnoDB latch performance.

## **14.11 Banking case study — Hot settlement account**

Suppose a payment platform processes 5,000 transactions per second.

Every transaction updates one central settlement balance.

Mean exclusive-lock duration:

\\[ H=0.8\text{ ms} \\]

Maximum serialized throughput:

\\[ X\_{\max}=\frac{1000}{0.8}=1250\text{ TPS} \\]

The design cannot sustain the incoming rate under this simplified model.

Incoming workload

# **5,000 TPS**

Hot-row capacity

# **1,250 TPS**

Demand / capacity

# **400%**

Backlog growth at saturation

# **3,750/sec**

Potential architectural strategies:

| Strategy                        | Benefit                              | Trade-off                         |
| ------------------------------- | ------------------------------------ | --------------------------------- |
| Shorten transaction duration    | Higher serialized throughput         | Limited by minimum work           |
| Partition settlement aggregates | Distribute contention                | More complex aggregation          |
| Append immutable ledger entries | Avoid unnecessary shared-row updates | Balance derivation and projection |
| Batch compatible updates        | Amortize coordination                | Additional latency                |
| Asynchronous projections        | Reduce synchronous hot-row writes    | Eventual consistency              |
| Dedicated serialized processor  | Predictable ordering                 | Throughput ceiling remains        |

A banking system must not weaken available-funds or accounting guarantees merely to eliminate contention.

Immutable ledger entries and asynchronous balance projections are useful only when the business consistency model permits them.

## **14.12 Banking case study — Customer-level credit guard**

From Lesson 28, snapshot isolation alone can permit write skew across credit facilities.

A shared guard resource can serialize decisions concerning the same customer.

\#chatgpt-mermaid-\_r_433\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_433\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_433\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_433\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_433\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_433\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_433\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_433\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_433\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_433\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_433\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_433\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_433\_ p{margin:0;}#chatgpt-mermaid-\_r_433\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_433\_ .label text,#chatgpt-mermaid-\_r_433\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ .node rect,#chatgpt-mermaid-\_r_433\_ .node circle,#chatgpt-mermaid-\_r_433\_ .node ellipse,#chatgpt-mermaid-\_r_433\_ .node polygon,#chatgpt-mermaid-\_r_433\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .rough-node .label text,#chatgpt-mermaid-\_r_433\_ .node .label text,#chatgpt-mermaid-\_r_433\_ .image-shape .label,#chatgpt-mermaid-\_r_433\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_433\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .rough-node .label,#chatgpt-mermaid-\_r_433\_ .node .label,#chatgpt-mermaid-\_r_433\_ .image-shape .label,#chatgpt-mermaid-\_r_433\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_433\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_433\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_433\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_433\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_433\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_433\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_433\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_433\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_433\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_433\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_433\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_433\_ .icon-shape,#chatgpt-mermaid-\_r_433\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_433\_ .icon-shape p,#chatgpt-mermaid-\_r_433\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_433\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_433\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_433\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_433\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_433\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_433\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_433\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_433\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_433\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_433\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_433\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_433\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_433\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_433\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_433\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_433\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_433\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .node rect,#chatgpt-mermaid-\_r_433\_ .node circle,#chatgpt-mermaid-\_r_433\_ .node ellipse,#chatgpt-mermaid-\_r_433\_ .node polygon,#chatgpt-mermaid-\_r_433\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_433\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_433\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_433\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_433\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_433\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Credit increase requestBegin transactionLock customer credit guardRead current total exposureWithin credit limit?Rollback and rejectUpdate facilityUpdate exposure or journalCommit and release guardNoYes

The exposure read must occur using visibility semantics that include the appropriate preceding committed changes.

Acquiring a guard lock after establishing an older transaction snapshot does not automatically refresh that snapshot.

A read-committed transaction with the guard acquired before the protected reads is one possible design. Another is a properly validated serializable transaction.

## **14.13 Banking case study — Payment work queue**

Multiple workers consume pending payment tasks.

A locking queue pattern:

```
BEGIN;

SELECT payment_id
FROM payment_jobs
WHERE status = 'PENDING'
ORDER BY payment_id
LIMIT 10
FOR UPDATE SKIP LOCKED;

-- Mark selected jobs as claimed.

COMMIT;
```

Then perform longer processing outside the claiming transaction.

The design still requires:

- Durable claim ownership or lease expiration.
- Idempotent payment processing.
- Retry and recovery policies.
- Handling of abandoned claims.
- Reconciliation of ambiguous external outcomes.

`SKIP LOCKED` improves concurrent task claiming. It does not provide exactly-once payment execution.

# **15. Production readiness and architectural decisions**

## **15.1 Concurrency troubleshooting decision tree**

\#chatgpt-mermaid-\_r_439\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_439\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_439\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_439\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_439\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_439\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_439\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_439\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_439\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_439\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_439\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_439\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_439\_ p{margin:0;}#chatgpt-mermaid-\_r_439\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_439\_ .label text,#chatgpt-mermaid-\_r_439\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ .node rect,#chatgpt-mermaid-\_r_439\_ .node circle,#chatgpt-mermaid-\_r_439\_ .node ellipse,#chatgpt-mermaid-\_r_439\_ .node polygon,#chatgpt-mermaid-\_r_439\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .rough-node .label text,#chatgpt-mermaid-\_r_439\_ .node .label text,#chatgpt-mermaid-\_r_439\_ .image-shape .label,#chatgpt-mermaid-\_r_439\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_439\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .rough-node .label,#chatgpt-mermaid-\_r_439\_ .node .label,#chatgpt-mermaid-\_r_439\_ .image-shape .label,#chatgpt-mermaid-\_r_439\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_439\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_439\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_439\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_439\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_439\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_439\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_439\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_439\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_439\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_439\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_439\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_439\_ .icon-shape,#chatgpt-mermaid-\_r_439\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_439\_ .icon-shape p,#chatgpt-mermaid-\_r_439\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_439\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_439\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_439\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_439\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_439\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_439\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_439\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_439\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_439\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_439\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_439\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_439\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_439\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_439\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_439\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_439\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_439\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .node rect,#chatgpt-mermaid-\_r_439\_ .node circle,#chatgpt-mermaid-\_r_439\_ .node ellipse,#chatgpt-mermaid-\_r_439\_ .node polygon,#chatgpt-mermaid-\_r_439\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_439\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_439\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_439\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_439\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_439\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database latency increasedCPU consumption high?Logical lock waits?Internal synchronizationwaits?Find head blocker andtransaction ageInvestigate I/O, log flush andnetworkInvestigate latch, spin andcache contentionInvestigate execution planand CPU workDeadlock cycle?Inspect graph and resourceorderReduce hold duration andlock footprintSingle hot page or structure?Distribute or redesign hotresourceInvestigate partitioning andhardware localityNoYesYesNoYesNoYesNoYesNo

This is a triage guide rather than an exhaustive diagnostic algorithm. CPU and multiple wait categories can coexist.

## **15.2 Engineering decision matrix**

| Problem                          | Preferred starting mechanism                      |
| -------------------------------- | ------------------------------------------------- |
| Single-row conditional debit     | Atomic conditional update                         |
| Read-before-update workflow      | Appropriate locking read                          |
| Multi-account transfer           | Deterministic lock ordering                       |
| Cross-row credit invariant       | Serializable isolation or shared guard            |
| Read-heavy reporting             | Suitable MVCC snapshot                            |
| Concurrent job consumers         | Skip-locked claiming                              |
| B-tree page modification         | Exclusive content latch                           |
| B-tree page inspection           | Shared content latch                              |
| Buffer-frame lifetime            | Pin/unpin protocol                                |
| Simple shared counter            | Atomic increment                                  |
| Compound shared-memory invariant | Mutex or suitable synchronization protocol        |
| Lock-table contention            | Partitioned metadata                              |
| Sequential insert hot page       | Engine-specific index and contention optimization |

## **15.3 Locking anti-patterns**

| Anti-pattern                                                   | Consequence                                   |
| -------------------------------------------------------------- | --------------------------------------------- |
| Holding database locks during HTTP calls                       | Extended blocking                             |
| Inconsistent resource-acquisition order                        | Deadlocks                                     |
| Treating MVCC as lock-free execution                           | Incorrect diagnosis                           |
| Treating latches as transaction locks                          | Incorrect synchronization design              |
| Retrying only a failed statement                               | Stale business assumptions                    |
| Using NOLOCK to fix financial queries                          | Incorrect results                             |
| Using SKIP LOCKED for complete reports                         | Missing records                               |
| Adding indexes without write analysis                          | Additional maintenance and contention         |
| Sleeping while holding internal mutex                          | Progress failure                              |
| Acquiring child resources without required ancestor protection | Broken multigranularity protocol              |
| Holding page latch during unnecessary external I/O             | Physical contention                           |
| Unbounded spin loops                                           | CPU waste                                     |
| Releasing a buffer pin too early                               | Unsafe frame reuse                            |
| Treating lock timeout as deadlock proof                        | Incorrect incident diagnosis                  |
| Increasing connection pools during hot-row saturation          | Larger queues                                 |
| Blindly terminating blockers                                   | Expensive rollback and operational disruption |

## **15.4 Retry handling**

A production application should classify concurrency failures.

| Failure                      | Typical response                            |
| ---------------------------- | ------------------------------------------- |
| Deadlock victim              | Roll back and retry complete unit of work   |
| Serialization failure        | Recreate transaction and repeat validation  |
| Snapshot conflict            | Retry using fresh snapshot when appropriate |
| Lock timeout                 | Inspect transaction state and retry policy  |
| Business invariant violation | Reject operation                            |
| Commit outcome unknown       | Look up durable operation identity          |

Use bounded exponential backoff with jitter where appropriate.

A retry must not repeat external payment side effects blindly.

## **15.5 Production observability metrics**

| Metric                      | Purpose                            |
| --------------------------- | ---------------------------------- |
| Lock requests/sec           | Lock-manager workload              |
| Lock waits/sec              | Contention frequency               |
| Lock wait P95/P99           | Tail-latency impact                |
| Blocked transaction count   | Queue depth                        |
| Oldest blocker age          | Transaction-lifetime risk          |
| Deadlocks/minute            | Dependency-cycle frequency         |
| Lock timeout rate           | Failed acquisition pressure        |
| Lock escalation count       | Coarse-grained protection          |
| Latch wait duration         | Physical structure contention      |
| Spinlock contention         | CPU synchronization overhead       |
| Buffer pin waits            | Frame lifetime pressure            |
| Transaction duration        | Lock-holding exposure              |
| Retry amplification         | Additional workload from conflicts |
| Hot-key access distribution | Resource skew                      |

Correlate these metrics with business operation IDs, execution plans, application traces and database transaction identifiers.

## **15.6 Production readiness checklist**

**Concurrency architecture readiness**

0 / 16

Critical business invariants have explicit concurrency protection.

Multi-resource operations use consistent lock ordering where practical.

Transaction boundaries and ownership are documented.

External calls do not unnecessarily extend lock duration.

Deadlock and serialization retries are bounded and idempotent.

Lock timeouts and failed transaction states are handled correctly.

Index access paths are evaluated for lock footprint.

Hot logical resources and hot physical pages are distinguished.

Long-running and idle transactions are monitored.

Deadlock graphs are collected and retained.

Latch and lock waits are monitored separately.

Buffer lifetime and page-content synchronization are distinct.

Shared-memory publication follows correct memory ordering.

Concurrent tests cover financial invariants.

Contention benchmarks include realistic skew and tail latency.

Durability and recovery requirements are independently validated.

This is an engineering readiness checklist, not a knowledge assessment.

## **15.7 Architecture Decision Record**

**ADR-MINIDB-009 — Logical lock manager and physical latch abstraction**

| Field                    | Decision                                                            |
| ------------------------ | ------------------------------------------------------------------- |
| Status                   | Accepted for educational implementation                             |
| Context                  | MiniDB v0.8 lacks fine-grained logical locking                      |
| Logical resources        | Table and key identifiers                                           |
| Lock modes               | IS, IX, S, U, SIX, X                                                |
| Hierarchy                | Table intentions before key locks                                   |
| Queue policy             | Conservative FIFO                                                   |
| Conversion               | Supported mode combinations                                         |
| Deadlock detection       | Wait-for graph cycle detection                                      |
| Victim policy            | Requesting transaction detecting its cycle                          |
| Timeout policy           | Abort entire transaction in integrated wrapper                      |
| Lock retention           | Until transaction completion                                        |
| Savepoint behavior       | Retain acquired locks                                               |
| Read behavior            | Preserve MVCC snapshot reads                                        |
| Write behavior           | Exclusive key locking plus existing validation                      |
| Physical synchronization | Independent reader-writer latch                                     |
| Durability               | Deferred to Lesson 30                                               |
| Main benefit             | Clear, testable concurrency semantics                               |
| Main limitation          | Global metadata synchronization and incomplete physical integration |

The design deliberately prioritizes correctness and inspectability before advanced scalability optimizations.

# **16. References, summary and next lesson**

## **16.1 Official SQL Server references**

| Documentation                                                                                                                                                                             | Subject                            |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [Transaction locking and row versioning guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide?utm_source=chatgpt.com) | Lock modes and isolation           |
| [Deadlocks guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-deadlocks-guide?utm_source=chatgpt.com)                                                           | Deadlock detection and diagnostics |
| [Optimized locking](https://learn.microsoft.com/en-us/sql/relational-databases/performance/optimized-locking?utm_source=chatgpt.com)                                                      | Modern lock management             |
| [Resolve blocking problems](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/understand-resolve-blocking?utm_source=chatgpt.com)                            | Blocking analysis                  |
| [Resolve PAGELATCH_EX contention](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/performance/resolve-pagelatch-ex-contention?utm_source=chatgpt.com)                  | Physical page contention           |
| [sys.dm_tran_locks](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-tran-locks-transact-sql?utm_source=chatgpt.com)                     | Lock diagnostics                   |
| [sys.dm_os_wait_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql?utm_source=chatgpt.com)               | Wait statistics                    |
| [sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql?utm_source=chatgpt.com)                                    | Application locks                  |

## **16.2 Official PostgreSQL references**

| Documentation                                                                                                                                   | Subject                     |
| ----------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------- |
| [Explicit locking](https://www.postgresql.org/docs/18/explicit-locking.html?utm_source=chatgpt.com)                                             | Relation and row lock modes |
| [Transaction isolation](https://www.postgresql.org/docs/18/transaction-iso.html?utm_source=chatgpt.com)                                         | MVCC and SSI                |
| [pg_locks](https://www.postgresql.org/docs/18/view-pg-locks.html?utm_source=chatgpt.com)                                                        | Lock inspection             |
| [Monitoring statistics](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)                                        | Wait events                 |
| [Lock management configuration](https://www.postgresql.org/docs/18/runtime-config-locks.html?utm_source=chatgpt.com)                            | Deadlock and lock settings  |
| [PostgreSQL source repository](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com)                                  | Engine implementation       |
| [B-tree implementation README](https://github.com/postgres/postgres/blob/REL_18_STABLE/src/backend/access/nbtree/README?utm_source=chatgpt.com) | Concurrent B-tree design    |

## **16.3 Official MySQL references**

| Documentation                                                                                                                                 | Subject                        |
| --------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------ |
| [InnoDB locking](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking.html?utm_source=chatgpt.com)                                          | Record, gap and next-key locks |
| [InnoDB transaction model](https://dev.mysql.com/doc/refman/8.4/en/innodb-transaction-model.html?utm_source=chatgpt.com)                      | Transaction concurrency        |
| [Deadlocks in InnoDB](https://dev.mysql.com/doc/refman/8.4/en/innodb-deadlocks.html?utm_source=chatgpt.com)                                   | Deadlock behavior              |
| [Deadlock detection](https://dev.mysql.com/doc/refman/8.4/en/innodb-deadlock-detection.html?utm_source=chatgpt.com)                           | Detection and configuration    |
| [Locking reads](https://dev.mysql.com/doc/refman/8.4/en/innodb-locking-reads.html?utm_source=chatgpt.com)                                     | FOR UPDATE and related modes   |
| [Performance Schema data locks](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-data-locks-table.html?utm_source=chatgpt.com)      | Lock inspection                |
| [Performance Schema lock waits](https://dev.mysql.com/doc/refman/8.4/en/performance-schema-data-lock-waits-table.html?utm_source=chatgpt.com) | Blocking relationships         |
| [MySQL source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                                       | InnoDB implementation          |

## **16.4 Foundational research**

| Reference                                                                                       | Contribution                               |
| ----------------------------------------------------------------------------------------------- | ------------------------------------------ |
| Eswaran et al., *The Notions of Consistency and Predicate Locks in a Database System*, 1976     | Two-phase locking and predicate protection |
| Gray et al., *Granularity of Locks and Degrees of Consistency in a Shared Data Base*, 1976      | Multigranularity locking                   |
| Coffman et al., *System Deadlocks*, 1971                                                        | Deadlock theory                            |
| Lehman and Yao, *Efficient Locking for Concurrent Operations on B-Trees*, 1981                  | B-link tree concurrency                    |
| Bernstein, Hadzilacos and Goodman, *Concurrency Control and Recovery in Database Systems*, 1987 | Concurrency-control foundations            |
| Gray and Reuter, *Transaction Processing: Concepts and Techniques*, 1992                        | Transaction architecture                   |
| Ports and Grittner, *Serializable Snapshot Isolation in PostgreSQL*, 2012                       | SSI implementation                         |
| Herlihy and Shavit, *The Art of Multiprocessor Programming*                                     | Atomics and concurrent algorithms          |

The documentation links and source paths are provided for deeper investigation. I have not independently revalidated every version-specific feature, source symbol or documentation page against the live repositories in this session.

The MiniDB test results are actual executed results; the SQL laboratory outcomes, capacity calculations and performance examples are expected or illustrative rather than measured production results.

## **16.5 Lesson 29 — Complete mental model**

The central engineering conclusions are:

- Locks protect logical transaction correctness; latches protect physical structures.
- MVCC and locking are complementary mechanisms.
- Intent locks allow efficient multigranularity conflict detection.
- Row locks alone cannot protect every predicate-based invariant.
- Deadlocks are dependency cycles, not simply long waits.
- Queue ordering and lock conversion can introduce additional dependencies.
- Lock duration and its variance strongly influence throughput and tail latency.
- B-tree concurrency requires safe structural publication and page lifetime management.
- CPU atomicity, transaction atomicity and crash durability are different guarantees.
- MiniDB v0.9 now provides a tested logical lock manager integrated with the existing MVCC transaction layer.

# **Phase 02 learning progress**

**Advanced Database Internals Engineering**

9 / 12 lessons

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

30

WAL, Redo, Undo & Recovery Implementation

Next

31

Database CPU & Hardware Optimization

32

Build a Mini Relational Database Engine

Phase 02 coverage

# **75%**

Master curriculum coverage

# **29 / 104**

27.9%

Progress represents lesson coverage, not assessed mastery.

# **Next lesson — Lesson 30**

Phase 02 · Advanced Database Internals Engineering

# **WAL, Redo, Undo & Recovery Implementation**

Our database engine now has MVCC, transaction state management, logical locks and a reader-writer latch abstraction.

However, a process crash still destroys the committed in-memory transaction state.

Lesson 30 addresses this fundamental missing capability: **durability and crash recovery**.

Write-ahead logging

Log record architecture

LSN and pageLSN

Redo and undo

ARIES recovery

Fuzzy checkpoints

Dirty page table

Compensation log records

Steal / no-force policies

Group commit

Crash injection

MiniDB v0.9 → v0.10

**Reusable lesson prompt**

Start Lesson 30 — WAL, Redo, Undo & Recovery Implementation. Continue Phase 02 Advanced Database Internals Engineering with SQL Server, PostgreSQL and MySQL InnoDB transaction log and recovery internals, write-ahead logging, physical versus logical versus physiological logging, log record formats, LSN, pageLSN, prevLSN, recLSN, log buffers, durable commit, fsync, group commit, steal/no-steal and force/no-force policies, checkpoints, fuzzy checkpoints, dirty page tables, active transaction tables, ARIES analysis-redo-undo phases, repeating history, compensation log records, undoNextLSN, idempotent redo, torn pages, checksums, full-page writes, InnoDB doublewrite buffer, SQL Server Accelerated Database Recovery, PostgreSQL WAL recovery, InnoDB redo and undo recovery, log truncation and retention, crash consistency, detailed mathematics, internal diagrams, source-code investigation, execution plan and wait-statistics correlation, Python implementation extending MiniDB v0.9 into v0.10 with persistent WAL and crash-injection tests, enterprise banking scenarios and practical laboratories. No knowledge assessment.

&#x20;Copy promptStart Lesson 30&#x20;
