# **Lesson 30 — WAL, Redo, Undo & Recovery Implementation**

**Phase 02 — Advanced Database Internals Engineering**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Attribute              | Details                                                         |
| ---------------------- | --------------------------------------------------------------- |
| Lesson                 | 30 of 104                                                       |
| Phase                  | 02 — Advanced Database Internals                                |
| Difficulty             | Advanced / Principal Engineer                                   |
| Prerequisites          | Storage engine, B+ tree, buffer pool, MVCC, lock manager        |
| Database engines       | SQL Server, PostgreSQL, MySQL InnoDB                            |
| Implementation         | Python — MiniDB v0.9 → v0.10                                    |
| Foundational algorithm | ARIES                                                           |
| Enterprise focus       | Financial durability, payment recovery, ledger consistency      |
| Learning approach      | Theory, mathematics, internals, implementation and laboratories |

In Lesson 28, we implemented transaction management and MVCC. In Lesson 29, we introduced logical locks, deadlock detection and physical synchronization.

However, transaction isolation and concurrency control do not guarantee that committed data survives a crash.

Today, we address that missing guarantee: **durability and crash recovery**.

### **Database engine architecture — Lesson 30**

Highlighted components represent the primary engineering focus of Lesson 30.

# **1. Fundamental theory — Database durability**

## **1.1 The fundamental crash problem**

Consider a bank transfer of $100 from account A to account B.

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

Initial state:

| Account | Balance |
| ------- | ------- |
| A       | $1,000  |
| B       | $500    |
| Total   | $1,500  |

Expected committed state:

| Account | Balance |
| ------- | ------- |
| A       | $900    |
| B       | $600    |
| Total   | $1,500  |

But database pages are normally modified in memory before being written to persistent storage.

Suppose the database crashes after persisting the debit page but before persisting the credit page.

### **Partial persistence after a crash**

Account A — persisted

# **$900**

Debit written

Account B — persisted

# **$500**

Credit not written

Persistent total after crash

# **$1,400**

Accounting invariant violated: $100 missing.

The recovery manager must ensure that the database eventually reaches one of two valid states:

- The entire transfer is committed.
- The entire transfer is rolled back.

A partially applied transaction must not become the final recovered state.

## **1.2 Atomicity versus durability**

| Property    | Guarantee                                                                   |
| ----------- | --------------------------------------------------------------------------- |
| Atomicity   | All transaction effects succeed or none remain                              |
| Consistency | Defined database invariants are preserved                                   |
| Isolation   | Concurrent transactions obey the chosen isolation model                     |
| Durability  | Successfully committed effects survive failures within the durability model |

Atomicity and durability are closely related to recovery.

Isolation is primarily addressed through MVCC, locking and concurrency control.

Durability requires a persistence protocol.

## **1.3 Why not write every modified page immediately?**

Suppose a transaction modifies 100 randomly distributed 8 KiB pages.

Writing every page synchronously at commit would require up to:

\\[ 100\times8192=819,200\text{ bytes} \\]

That is 800 KiB of page data, potentially distributed across many storage locations.

If each modification can instead be described by a 100-byte log record:

\\[ 100\times100=10,000\text{ bytes} \\]

The database can persist approximately 9.77 KiB of sequential log data and defer writing the larger data pages.

This simplified example illustrates why transaction logging is so important for OLTP systems.

The actual reduction depends on record format, full-page images, index maintenance, compression and workload characteristics.

## **1.4 Write-ahead logging — WAL**

Write-ahead logging establishes a fundamental ordering rule:

> The recovery information describing a page modification must become durable before the modified page is allowed to become durable.

Formally:

\\[ \text{durableLSN}\geq\text{pageLSN} \\]

Before writing a dirty page to persistent storage, the log must be durable through the LSN associated with that page's latest relevant modification.

A second rule applies to durable commit:

\\[ \text{durableLSN}\geq\text{commitLSN} \\]

The database must not acknowledge a fully durable commit before the necessary transaction log records, including its commit record, have been persisted.

Data filePersistent WALBuffer poolLog bufferTransactionData filePersistent WALBuffer poolLog bufferTransaction#chatgpt-mermaid-\_r_4uq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4uq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4uq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4uq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4uq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4uq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4uq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4uq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4uq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4uq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4uq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4uq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4uq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4uq\_ p{margin:0;}#chatgpt-mermaid-\_r_4uq\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_4uq\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uq\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4uq\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4uq\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4uq\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4uq\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4uq\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_4uq\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4uq\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_4uq\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uq\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_4uq\_ .labelText,#chatgpt-mermaid-\_r_4uq\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uq\_ .loopText,#chatgpt-mermaid-\_r_4uq\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uq\_ .sectionTitle,#chatgpt-mermaid-\_r_4uq\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4uq\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_4uq\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4uq\_ .noteText,#chatgpt-mermaid-\_r_4uq\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4uq\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4uq\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4uq\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4uq\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4uq\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4uq\_ .actor-man circle,#chatgpt-mermaid-\_r_4uq\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_4uq\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4uq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4uq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4uq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4uq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Generate update log recordModify page in memoryGenerate commit recordWrite and synchronize logDurable commit acknowledgedFlush dirty page later

Notice that the in-memory page can be modified before the log is durable.

The critical requirement is the ordering of **persistent writes**, not necessarily every in-memory operation.

## **1.5 WAL is a protocol, not one universal file format**

| Engine       | Recovery logging architecture           |
| ------------ | --------------------------------------- |
| SQL Server   | Transaction log                         |
| PostgreSQL   | Write-ahead log, or WAL                 |
| MySQL InnoDB | Redo log plus separate undo information |

All three implement write-ahead recovery principles, but they differ in log record representation, transaction visibility, rollback mechanisms and checkpoint behavior.

In particular, PostgreSQL WAL recovery is not a direct implementation of classical ARIES physical transaction undo.

## **1.6 Failure model**

| Failure                | Recovery requirement                          |
| ---------------------- | --------------------------------------------- |
| Statement failure      | Statement or transaction rollback             |
| Transaction abort      | Undo or invalidate uncommitted effects        |
| Database process crash | Crash recovery                                |
| Operating system crash | Recover from durable storage                  |
| Power failure          | Correct storage persistence semantics         |
| Torn page              | Detect and reconstruct or repair damaged page |
| Disk failure           | Restore or fail over to redundant storage     |
| Regional disaster      | Disaster recovery                             |
| Accidental deletion    | Backup and point-in-time recovery             |

WAL is not a substitute for backups, replication or disaster recovery.

If both the database files and all required log records are destroyed, ordinary crash recovery cannot reconstruct them.

# **2. Log record architecture**

## **2.1 Anatomy of a transaction log record**

A conceptual recovery record might contain:

```
LogRecord
├── Record length
├── Record type
├── LSN
├── Transaction ID
├── Previous transaction LSN
├── Page ID
├── Offset or logical operation
├── Before image
├── After image
└── Checksum
```

Not every record needs every field.

A commit record, for example, does not necessarily contain a page ID or row image.

## **2.2 Common record types**

| Record           | Purpose                                     |
| ---------------- | ------------------------------------------- |
| BEGIN            | Establish transaction state                 |
| INSERT           | Describe record insertion                   |
| UPDATE           | Describe record modification                |
| DELETE           | Describe record removal                     |
| COMMIT           | Establish successful completion             |
| ABORT            | Begin or record rollback                    |
| CLR              | Record compensation performed during undo   |
| END              | Indicate transaction processing is complete |
| BEGIN_CHECKPOINT | Begin checkpoint                            |
| END_CHECKPOINT   | Record checkpoint metadata                  |
| PAGE_ALLOCATE    | Describe page allocation                    |
| PAGE_SPLIT       | Describe structural modification            |

These are conceptual ARIES-style categories. Actual engine formats differ.

## **2.3 Physical logging**

Physical logging describes changes to bytes at a physical location.

```
Page: 100
Offset: 240
Length: 8

Before: 100000
After:   90000
```

Advantages include straightforward replay and relatively direct restoration of page contents.

Disadvantages include potentially large log volume and dependence on physical page layout.

## **2.4 Logical logging**

Logical logging describes an operation at a higher semantic level.

```
Debit account 101 by 10000 units.
```

It can be compact, but replay may require locating the affected record and reproducing the original operation's semantics.

Naively replaying an increment or decrement can apply the same effect twice.

Logical logging therefore requires a carefully defined recovery protocol.

## **2.5 Physiological logging**

Physiological logging combines physical page identification with an operation interpreted within that page.

```
Page ID: 100
Operation: Update slot 7
Before value: 100000
After value:   90000
```

ARIES is strongly associated with physiological logging.

| Property                       | Physical  | Logical            | Physiological   |
| ------------------------------ | --------- | ------------------ | --------------- |
| Identifies physical page       | Yes       | Not necessarily    | Yes             |
| Describes raw byte changes     | Often     | No                 | Not necessarily |
| Describes page-level operation | Sometimes | Not necessarily    | Yes             |
| Replay complexity              | Lower     | Potentially higher | Intermediate    |
| Layout independence            | Low       | Higher             | Intermediate    |

Real database engines can use a mixture of logging strategies for different operations.

## **2.6 Redo and undo information**

Consider:

```
UPDATE accounts
SET balance_units = 90000
WHERE account_id = 101;
```

Previous balance: 100000.

```
UNDO information: 100000
REDO information:  90000
```

Redo reconstructs the intended new state.

Undo reverses an incomplete or aborted operation.

Some architectures store both in one recovery record. Others maintain separate redo and undo structures.

## **2.7 Idempotent recovery**

A recovery operation is idempotent if applying it repeatedly has the same effect as applying it once.

\\[ f(f(x))=f(x) \\]

An absolute assignment is naturally idempotent in isolation:

```
balance = 90000
```

A relative update is not:

```
balance -= 10000
```

Applying the relative update twice would incorrectly produce 80000.

Production recovery needs more than idempotent assignments, however. It must also prevent an older log record from overwriting a newer page state.

This is one purpose of page LSN tracking.

# **3. LSN, pageLSN, prevLSN and recLSN**

## **3.1 Log Sequence Number**

An LSN identifies a position in the ordered recovery log.

Conceptually:

```
LSN 100 → BEGIN T1
LSN 120 → UPDATE T1
LSN 140 → BEGIN T2
LSN 160 → UPDATE T2
LSN 180 → COMMIT T1
```

An LSN is not necessarily a transaction ID, timestamp or sequential record count.

PostgreSQL represents WAL positions as byte locations using its `pg_lsn` type. SQL Server and InnoDB use their own representations.

## **3.2 Important LSN concepts**

| Field       | Meaning                                                        |
| ----------- | -------------------------------------------------------------- |
| LSN         | Position of a recovery record                                  |
| pageLSN     | Latest relevant logged change reflected in a page              |
| prevLSN     | Previous log record belonging to the same transaction          |
| recLSN      | Earliest potentially unpersisted update for a dirty page       |
| lastLSN     | Latest log record associated with a transaction                |
| durableLSN  | Highest log position known to be durable                       |
| undoNextLSN | Next record to examine when continuing undo after compensation |

The names `recLSN`, `prevLSN` and `undoNextLSN` are particularly associated with ARIES terminology.

## **3.3 Transaction log chains**

Transactions execute concurrently, so their records become interleaved.

### **Interleaved WAL and transaction chains**

prevLSN links allow recovery to follow an individual transaction backward without scanning every unrelated record.

For transaction T1:

\\[ 200\rightarrow180\rightarrow120\rightarrow100 \\]

For transaction T2:

\\[ 220\rightarrow160\rightarrow140 \\]

If T2 must be undone, recovery can follow its own log chain.

## **3.4 pageLSN and redo eligibility**

Suppose a persistent page has:

```
pageLSN = 160
```

The log contains updates to that page at LSNs 120, 160, 180 and 220.

### **Interactive redo eligibility**

Persisted pageLSN

## **160**

Update record LSN 120

Skip

Update record LSN 160

Skip

Update record LSN 180

Redo candidate

Update record LSN 220

Redo candidate

Assumes the records are redoable and refer to the same valid page incarnation. ARIES also uses dirty-page-table checks.

The basic page-level condition is:

\\[ \text{Redo required if pageLSN}<\text{recordLSN} \\]

After applying a redo record:

\\[ \text{pageLSN}\leftarrow\text{recordLSN} \\]

This makes repeated recovery possible without blindly repeating already persisted updates.

## **3.5 recLSN versus pageLSN**

Consider a page that was last persisted at LSN 100.

It receives three modifications:

```
LSN 120: First unpersisted modification
LSN 150: Second modification
LSN 180: Third modification
```

The dirty page table records:

```
recLSN  = 120
pageLSN = 180
```

The first value indicates where recovery may need to begin replaying changes for this page.

The second indicates the latest change currently represented by the in-memory page.

When the page is successfully flushed, the dirty-page-table entry may be removed, provided no newer modification requires it to remain dirty.

# **4. Log buffers, fsync and durable commit**

## **4.1 The complete persistence path**

A successful file write does not necessarily mean the data has reached durable storage.

Conceptual buffered I/O path. Direct I/O and specialized storage configurations can bypass some layers.

There are several distinct completion boundaries:

| Operation                | Typical guarantee                                               |
| ------------------------ | --------------------------------------------------------------- |
| Application buffer write | Data copied into process memory                                 |
| `write()`                | Data accepted by operating system                               |
| File `flush()`           | Language-level buffered data submitted                          |
| `fsync()`                | Requests persistence of file data and required metadata         |
| `fdatasync()`            | Requests persistence of data and metadata needed to retrieve it |
| Device flush/FUA         | Storage-level persistence operation                             |

Actual durability depends on the operating system, filesystem, virtualization layer and storage device honoring their persistence contracts.

## **4.2 Python durable file write**

```
import oswith open("database.wal", "ab") as wal:    wal.write(b"transaction record")    wal.flush()    os.fsync(wal.fileno())
```

Calling `flush()` alone is insufficient for power-loss durability.

For file creation, replacement and renaming, directory metadata persistence may also be required on filesystems that support directory synchronization.

## **4.3 Log manager architecture**

```
LogManager
├── Log buffer
├── Next LSN allocator
├── Written LSN
├── Durable LSN
├── Log writer
├── Flush request queue
├── Commit waiters
├── Log segment manager
└── Checkpoint and retention coordinator
```

The manager must distinguish between log records that have been generated, submitted to storage and confirmed durable.

\\[ LSN\_{\text{durable}} \leq LSN\_{\text{written}} \leq LSN\_{\text{generated}} \\]

## **4.4 Synchronous versus asynchronous commit**

| Commit mode            | Acknowledgment boundary                           |
| ---------------------- | ------------------------------------------------- |
| Fully durable          | Required commit log is durable                    |
| Asynchronous/delayed   | Commit may be acknowledged before log persistence |
| Synchronous replicated | Additional replica acknowledgment requirements    |

Asynchronous commit can improve latency but creates a window in which acknowledged transactions may be lost after a crash.

For authoritative banking ledger transactions, that is generally an unacceptable trade-off unless the surrounding business architecture explicitly provides an equivalent durability guarantee.

## **4.5 Group commit**

Suppose four transactions complete almost simultaneously.

Without group commit:

```
T1 → fsync
T2 → fsync
T3 → fsync
T4 → fsync
```

With group commit:

```
T1 ─┐
T2 ─┤
T3 ─┼── One log flush ── Acknowledge all four
T4 ─┘
```

A single durable flush through the highest required commit LSN can satisfy multiple waiting transactions.

StorageLog writerT3T2T1StorageLog writerT3T2T1#chatgpt-mermaid-\_r_52k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_52k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_52k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_52k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_52k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_52k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_52k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_52k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_52k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_52k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_52k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_52k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_52k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_52k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_52k\_ p{margin:0;}#chatgpt-mermaid-\_r_52k\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_52k\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_52k\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_52k\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_52k\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_52k\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_52k\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_52k\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_52k\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_52k\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_52k\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_52k\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_52k\_ .labelText,#chatgpt-mermaid-\_r_52k\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_52k\_ .loopText,#chatgpt-mermaid-\_r_52k\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_52k\_ .sectionTitle,#chatgpt-mermaid-\_r_52k\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_52k\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_52k\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_52k\_ .noteText,#chatgpt-mermaid-\_r_52k\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_52k\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_52k\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_52k\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_52k\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_52k\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_52k\_ .actor-man circle,#chatgpt-mermaid-\_r_52k\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_52k\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_52k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_52k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_52k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_52k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_52k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_52k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_52k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Commit LSN 100Commit LSN 140Commit LSN 180Flush through LSN 180Persistence completeCommit durableCommit durableCommit durable

Group commit does not inherently weaken durability. Every participating transaction can still wait until its commit record is durable.

# **5. Mathematical foundations of WAL performance**

## **5.1 Commit throughput**

If one durable storage flush takes \\(F\\) seconds and every transaction requires an independent serialized flush:

\\[ TPS\_{\max}\approx\frac1F \\]

At a flush latency of 2 milliseconds:

\\[ TPS\_{\max}\approx500 \\]

With an average group size \\(G\\):

\\[ TPS\_{\max}\approx\frac G F \\]

For 20 transactions per group:

\\[ TPS\_{\max}\approx10,000 \\]

This is an idealized flush-limited capacity model, not a prediction of complete database throughput.

### **WAL group commit capacity calculator**

Durable flush latency**2.0 ms**

Transactions per flush**20**

Log bytes per transaction**2,048 B**

Flushes/sec

# **500**

Idealized commit capacity

# **10,000 TPS**

Required WAL bandwidth

# **19.53 MiB/s**

Bytes per group

# **40.0 KiB**

Excludes CPU, locking, batching delays, replication, storage bandwidth limits and variable flush latency.

## **5.2 Log bandwidth**

Let:

- \\(\lambda\\) = transactions per second.
- \\(B\\) = average log bytes generated per transaction.
- \\(R\\) = WAL generation rate.

\\[ R=\lambda B \\]

For 20,000 TPS generating 2 KiB per transaction:

\\[ R=20,000\times2048 \\]

\\[ R\approx39.06\text{ MiB/s} \\]

Over one day:

\\[ V=R\times86400 \\]

Approximately 3.22 TiB of generated log data.

This is generated volume, not necessarily the required on-disk active log capacity, because eligible log space may be reused.

## **5.3 Log retention capacity**

If log records must remain available for \\(T\\) seconds:

\\[ C\_{\text{log}}\geq R\times T \\]

At 40 MiB/s:

| Retention duration | Generated log volume |
| ------------------ | -------------------- |
| 1 minute           | 2.34 GiB             |
| 10 minutes         | 23.44 GiB            |
| 30 minutes         | 70.31 GiB            |
| 1 hour             | 140.63 GiB           |
| 24 hours           | 3.30 TiB             |

Actual provisioning must account for peak generation, existing occupied space, replication, backup delays and safety headroom.

## **5.4 Recovery time approximation**

A simplified recovery model is:

\\[ T\_{\text{recovery}} \approx T\_{\text{analysis}}+ T\_{\text{redo}}+ T\_{\text{undo}} \\]

Redo time depends on both log scanning and page access.

\\[ T\_{\text{redo}}\gtrsim \max\left( \frac{V\_{\text{log}}}{R\_{\text{scan}}}, \frac{N\_{\text{page reads}}}{IOPS}, \frac{N\_{\text{operations}}}{R\_{\text{CPU}}} \right) \\]

The maximum expresses an optimistic lower bound when these activities can overlap.

For 24 GiB of log scanned at 400 MiB/s:

\\[ T\_{\text{scan}}=\frac{24\times1024}{400} =61.44\text{ seconds} \\]

If redo also requires 300,000 random page reads at 10,000 IOPS, those reads require at least another 30 seconds of device service capacity.

Recovery performance cannot be estimated from log volume alone.

## **5.5 Write amplification**

A useful metric is:

\\[ WA=\frac{\text{Total physical bytes written}} {\text{Logical application bytes modified}} \\]

Database write amplification can include:

- WAL records.
- Data-page writeback.
- Secondary index changes.
- Undo or version storage.
- Full-page images.
- Doublewrite operations.
- Filesystem and storage-device amplification.

A business update modifying an eight-byte balance may cause far more than eight bytes of persistent writes.

# **6. STEAL, NO-STEAL, FORCE and NO-FORCE**

These policies describe when modified pages may or must be persisted.

## **6.1 STEAL**

STEAL allows a buffer manager to persist a page containing modifications from an uncommitted transaction.

Why permit this?

Because a large transaction might modify more pages than the buffer pool can hold.

```
Buffer pool capacity: 1,000 pages
Transaction modifies: 100,000 pages
```

Without some mechanism to externalize uncommitted state, the transaction cannot fit entirely in memory.

STEAL requires recovery to handle uncommitted effects that reach persistent storage, through undo or an equivalent visibility and cleanup mechanism.

## **6.2 NO-STEAL**

NO-STEAL prevents uncommitted modifications from being persisted in the relevant data representation.

This simplifies recovery but can increase memory pressure or require private transaction storage.

MiniDB's existing private write-set architecture naturally supports a simplified NO-STEAL model.

## **6.3 FORCE**

FORCE requires a transaction's relevant modified data pages to become durable by commit.

It reduces the need to redo committed updates but can introduce expensive random writes and coordination.

## **6.4 NO-FORCE**

NO-FORCE permits committed modifications to remain in memory after commit, provided sufficient recovery information is durable.

This enables efficient log-based commits.

## **6.5 Recovery policy matrix**

| Policy combination  | Classical recovery requirement                    |
| ------------------- | ------------------------------------------------- |
| NO-STEAL + FORCE    | Neither transaction undo nor redo normally needed |
| NO-STEAL + NO-FORCE | Redo                                              |
| STEAL + FORCE       | Undo                                              |
| STEAL + NO-FORCE    | Undo and redo                                     |

This textbook matrix assumes appropriate page atomicity, persistence ordering and transaction-state tracking. Real engines with MVCC may handle uncommitted physical changes differently from classical before-image undo.

### **Buffer policy explorer**

Can uncommitted changes reach persistent data pages?

STEALNO-STEAL

Must committed data pages be persisted at commit?

FORCENO-FORCE

Classical undo requirement

# **Required**

Redo requirement

# **Required**

The flexible buffer-management combination associated with ARIES-style recovery.

ARIES was designed to support high-performance STEAL/NO-FORCE systems.

# **7. Checkpoints and dirty page tables**

## **7.1 Why checkpoints exist**

Without checkpoints or equivalent recovery metadata, a database might need to examine its entire log history at startup.

A checkpoint establishes a useful recovery reference point and coordinates progress toward persisting dirty pages.

A checkpoint is not necessarily:

- A complete database backup.
- A flush of every dirty page.
- A transaction commit.
- A guarantee that all earlier log records can be deleted.

## **7.2 Quiescent checkpoint**

A simple checkpoint algorithm could:

```
1. Stop admitting new transactions.
2. Wait for active transactions to finish.
3. Flush required WAL.
4. Flush dirty data pages.
5. Persist checkpoint metadata.
6. Resume transactions.
```

This is relatively easy to reason about, but it interrupts workload execution.

## **7.3 Fuzzy checkpoint**

A fuzzy checkpoint allows transactions to continue while checkpoint processing occurs.

Buffer managerWALCheckpoint managerTransactionsBuffer managerWALCheckpoint managerTransactions#chatgpt-mermaid-\_r_53l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_53l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_53l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_53l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_53l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_53l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_53l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_53l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_53l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_53l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_53l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_53l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_53l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_53l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_53l\_ p{margin:0;}#chatgpt-mermaid-\_r_53l\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_53l\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_53l\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_53l\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_53l\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_53l\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_53l\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_53l\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_53l\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_53l\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_53l\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_53l\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_53l\_ .labelText,#chatgpt-mermaid-\_r_53l\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_53l\_ .loopText,#chatgpt-mermaid-\_r_53l\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_53l\_ .sectionTitle,#chatgpt-mermaid-\_r_53l\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_53l\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_53l\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_53l\_ .noteText,#chatgpt-mermaid-\_r_53l\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_53l\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_53l\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_53l\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_53l\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_53l\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_53l\_ .actor-man circle,#chatgpt-mermaid-\_r_53l\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_53l\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_53l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_53l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_53l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_53l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_53l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_53l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_53l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BEGIN_CHECKPOINTConcurrent update recordsCapture dirty page informationConcurrent commit recordsEND_CHECKPOINT with metadataMake checkpoint record durablePublish checkpoint reference

In classical ARIES, the fuzzy checkpoint records transaction-table and dirty-page-table information. It does not require all dirty pages to be flushed before completing.

Individual database engines implement different checkpoint protocols.

## **7.4 Dirty page table — DPT**

| Page ID | recLSN |
| ------- | ------ |
| P10     | 120    |
| P20     | 180    |
| P30     | 240    |
| P40     | 310    |

The earliest potentially required redo position is:

\\[ redoLSN=\min\_{p\in DPT}recLSN(p) \\]

In this example:

\\[ redoLSN=120 \\]

Even if the most recent checkpoint record occurs at LSN 500, redo may need to begin earlier than that checkpoint.

## **7.5 Active transaction table — ATT**

| Transaction | Status     | lastLSN |
| ----------- | ---------- | ------- |
| T1          | Running    | 420     |
| T2          | Committing | 450     |
| T3          | Aborting   | 470     |

This metadata helps recovery determine which transactions completed and which require additional processing.

## **7.6 Checkpoint frequency trade-offs**

| Frequent checkpoints                            | Infrequent checkpoints                                  |
| ----------------------------------------------- | ------------------------------------------------------- |
| Potentially shorter recovery window             | Potentially longer recovery window                      |
| More writeback activity                         | More dirty pages retained                               |
| Greater checkpoint overhead                     | Lower checkpoint frequency                              |
| Potentially more full-page images in PostgreSQL | Potentially fewer checkpoint-triggered full-page images |

The correct checkpoint policy balances normal workload performance against recovery objectives.

## **7.7 Checkpoint age and redo capacity**

A useful conceptual metric is:

\\[ A\_{\text{checkpoint}} =LSN\_{\text{current}}-LSN\_{\text{checkpoint}} \\]

If log generation exceeds the rate at which checkpoint progress advances, the recovery window grows.

For a finite circular redo-log system, this can eventually create backpressure on transaction execution.

# **8. ARIES recovery algorithm**

ARIES stands for **Algorithms for Recovery and Isolation Exploiting Semantics**.

It is one of the most influential database recovery architectures, introduced by C. Mohan and colleagues at IBM.

Its major design principles are:

- Write-ahead logging.
- Repeating history during redo.
- Logging changes performed during undo.
- Supporting STEAL and NO-FORCE buffer management.
- Supporting fine-grained concurrency and partial rollback.

## **8.1 Three recovery phases**

Analysis determines what happened. Redo reconstructs history. Undo removes the effects of incomplete transactions.

## **8.2 Complete worked example**

Initial persistent state:

| Page           | Value | pageLSN |
| -------------- | ----- | ------- |
| P1 — Account A | 1,000 | 0       |
| P2 — Account B | 500   | 0       |
| P3 — Account C | 800   | 0       |

Two transactions execute:

- T1 transfers 100 from A to B.
- T2 attempts to debit C by 200 but does not commit.

### **Log history**

| LSN | Transaction | Type   | Page | Before | After | prevLSN |
| --- | ----------- | ------ | ---- | ------ | ----- | ------- |
| 10  | T1          | BEGIN  | —    | —      | —     | —       |
| 20  | T1          | UPDATE | P1   | 1,000  | 900   | 10      |
| 30  | T2          | BEGIN  | —    | —      | —     | —       |
| 40  | T2          | UPDATE | P3   | 800    | 600   | 30      |
| 50  | T1          | UPDATE | P2   | 500    | 600   | 20      |
| 60  | T1          | COMMIT | —    | —      | —     | 50      |
| 70  | T1          | END    | —    | —      | —     | 60      |
| 80  | System      | Crash  | —    | —      | —     | —       |

Assume the WAL is durable through LSN 70.

Because STEAL is permitted, P3 was flushed before T2 committed.

Because NO-FORCE is permitted, P2 was not flushed when T1 committed.

### **Persistent state at crash**

| Page | Persisted value | pageLSN |
| ---- | --------------- | ------- |
| P1   | 900             | 20      |
| P2   | 500             | 0       |
| P3   | 600             | 40      |

This persistent state contains both:

- A missing committed modification.
- A persisted uncommitted modification.

Recovery must handle both.

## **8.3 Phase 1 — Analysis**

Analysis scans forward from the checkpoint reference and reconstructs the necessary metadata.

Simplified algorithm:

```
for record in log_from_checkpoint:    if record.type == "BEGIN":        ATT[record.xid] = {            "status": "RUNNING",            "lastLSN": record.lsn        }    elif record.type in ("UPDATE", "CLR"):        ATT[record.xid]["lastLSN"] = record.lsn        DPT.setdefault(            record.page_id,            record.lsn        )    elif record.type == "COMMIT":        ATT[record.xid]["status"] = "COMMITTING"        ATT[record.xid]["lastLSN"] = record.lsn    elif record.type == "ABORT":        ATT[record.xid]["status"] = "ABORTING"        ATT[record.xid]["lastLSN"] = record.lsn    elif record.type == "END":        ATT.pop(record.xid, None)
```

This is illustrative pseudocode. Full ARIES also handles checkpoint merging, transaction-state transitions, allocation records and additional recovery cases.

Result:

**Active transaction table**

| Transaction | Status  | lastLSN |
| ----------- | ------- | ------- |
| T2          | Running | 40      |

**Conservative dirty page table**

| Page | recLSN |
| ---- | ------ |
| P1   | 20     |
| P3   | 40     |
| P2   | 50     |

The analysis phase may conservatively identify pages as dirty even if some of them were actually flushed before the crash.

Redo's pageLSN checks resolve this uncertainty.

## **8.4 Phase 2 — Redo**

Redo begins at:

\\[ \min(20,40,50)=20 \\]

For each relevant redoable page record, classical ARIES evaluates conditions such as:

```
if page_id not in DPT:    skip()elif record.lsn < DPT[page_id]:    skip()elif page.pageLSN >= record.lsn:    skip()else:    redo(record)    page.pageLSN = record.lsn
```

### **Redo decisions**

| LSN | Page | Persisted pageLSN | Decision |
| --- | ---- | ----------------- | -------- |
| 20  | P1   | 20                | Skip     |
| 40  | P3   | 40                | Skip     |
| 50  | P2   | 0                 | Redo     |

After redo:

| Page | Value | pageLSN |
| ---- | ----- | ------- |
| P1   | 900   | 20      |
| P2   | 600   | 50      |
| P3   | 600   | 40      |

T1's committed effects are now complete.

T2's uncommitted effect still exists.

This is intentional.

## **8.5 Why ARIES repeats history**

A common misunderstanding is that redo should replay only committed transactions.

ARIES instead repeats the relevant history, including updates from transactions that later need to be undone.

This approach reconstructs the physical state necessary for correct subsequent recovery, including structural operations and previously performed compensation.

Only after that state has been reconstructed does the undo phase remove loser-transaction effects.

## **8.6 Phase 3 — Undo**

T2 is a loser transaction.

Recovery follows its log chain:

```
LSN 40 → LSN 30
```

The update at LSN 40 changed P3 from 800 to 600.

Undo restores the value to 800 and generates a compensation log record.

| LSN | Transaction | Type | Page | Redo action | undoNextLSN |
| --- | ----------- | ---- | ---- | ----------- | ----------- |
| 90  | T2          | CLR  | P3   | Restore 800 | 30          |
| 100 | T2          | END  | —    | —           | —           |

For simplicity, the example omits an intermediate recovery-abort record.

Final recovered state:

| Page      | Value     |
| --------- | --------- |
| P1        | 900       |
| P2        | 600       |
| P3        | 800       |
| **Total** | **2,300** |

The committed transfer survives. The uncommitted debit disappears.

### **Interactive ARIES recovery simulator**

Stage 1 of 4

## **Crash state**

Page P1

# **$900**

LSN 20

Page P2

# **$500**

LSN 0

Page P3

# **$600**

LSN 40

Accounting total

# **$2,000**

P2 is missing a committed update. P3 contains an uncommitted update.

PreviousNext phase

## **8.7 Undo ordering across multiple transactions**

Suppose three loser transactions remain:

| Transaction | lastLSN |
| ----------- | ------- |
| T2          | 400     |
| T3          | 600     |
| T4          | 550     |

ARIES can use a priority queue ordered by the largest outstanding LSN.

```
import heapqtodo = [    (-400, "T2"),    (-600, "T3"),    (-550, "T4")]heapq.heapify(todo)while todo:    negative_lsn, xid = heapq.heappop(todo)    lsn = -negative_lsn    record = log[lsn]    next_lsn = process_undo(record)    if next_lsn is not None:        heapq.heappush(            todo,            (-next_lsn, xid)        )
```

With \\(T\\) loser transactions and \\(U\\) examined undo records, priority-queue management costs approximately:

\\[ O(U\log T) \\]

This excludes page access, WAL generation and actual undo processing.

# **9. Compensation log records and recovery during recovery**

## **9.1 Why undo must itself be logged**

Suppose the database crashes during the undo phase.

```
Original crash
    → Recovery begins
    → Undo modifies a page
    → Second crash
```

Without durable information about the undo operation, the next recovery attempt may incorrectly undo the same change again.

ARIES solves this using compensation log records — CLRs.

## **9.2 CLR structure**

```
CompensationLogRecord
├── LSN
├── Transaction ID
├── prevLSN
├── Page ID
├── Redo description of compensation
└── undoNextLSN
```

A CLR is redoable but is not itself undone during ordinary ARIES transaction rollback.

It describes a compensation already performed or scheduled by recovery.

## **9.3 undoNextLSN**

Consider a transaction's log chain:

```
LSN 10: BEGIN
LSN 20: UPDATE A
LSN 30: UPDATE B
LSN 40: UPDATE C
```

Undo starts at LSN 40.

After compensating C:

```
LSN 50: CLR
    Compensates LSN 40
    prevLSN = 40
    undoNextLSN = 30
```

If another crash occurs, recovery can redo the CLR when required and continue undo from LSN 30.

The CLR's undoNextLSN bypasses the already compensated update.

## **9.4 Repeated crash recovery**

\#chatgpt-mermaid-\_r_55v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_55v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_55v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_55v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_55v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_55v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_55v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_55v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_55v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_55v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_55v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_55v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_55v\_ p{margin:0;}#chatgpt-mermaid-\_r_55v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_55v\_ .label text,#chatgpt-mermaid-\_r_55v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ .node rect,#chatgpt-mermaid-\_r_55v\_ .node circle,#chatgpt-mermaid-\_r_55v\_ .node ellipse,#chatgpt-mermaid-\_r_55v\_ .node polygon,#chatgpt-mermaid-\_r_55v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .rough-node .label text,#chatgpt-mermaid-\_r_55v\_ .node .label text,#chatgpt-mermaid-\_r_55v\_ .image-shape .label,#chatgpt-mermaid-\_r_55v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_55v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .rough-node .label,#chatgpt-mermaid-\_r_55v\_ .node .label,#chatgpt-mermaid-\_r_55v\_ .image-shape .label,#chatgpt-mermaid-\_r_55v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_55v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_55v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_55v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_55v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_55v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_55v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_55v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_55v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_55v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_55v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_55v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_55v\_ .icon-shape,#chatgpt-mermaid-\_r_55v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_55v\_ .icon-shape p,#chatgpt-mermaid-\_r_55v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_55v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_55v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_55v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_55v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_55v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_55v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_55v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_55v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_55v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_55v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_55v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_55v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_55v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_55v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_55v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_55v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .node rect,#chatgpt-mermaid-\_r_55v\_ .node circle,#chatgpt-mermaid-\_r_55v\_ .node ellipse,#chatgpt-mermaid-\_r_55v\_ .node polygon,#chatgpt-mermaid-\_r_55v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_55v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_55v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_55v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_55v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_55v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Original crashAnalysisRedoUndo update CGenerate CLRSecond crashAnalysis againRedo including CLR ifnecessaryContinue undo atundoNextLSNTransaction fully rolled back

The WAL-before-data rule also applies to pages modified by compensation.

A compensated page must not become durable before the required CLR is durable.

## **9.5 Partial rollback and savepoints**

Savepoints allow a transaction to undo only a suffix of its operations.

```
BEGIN TRANSACTION;

UPDATE accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;

SAVE TRANSACTION before_fee;

-- Additional operations.

ROLLBACK TRANSACTION before_fee;

COMMIT TRANSACTION;
```

The example uses SQL Server syntax. PostgreSQL and MySQL use `SAVEPOINT` and `ROLLBACK TO SAVEPOINT`.

ARIES-style compensation supports recording partial rollback while allowing the transaction to continue.

# **10. Torn pages, checksums and crash consistency**

## **10.1 The torn-page problem**

Suppose a database page is 8 KiB, but the storage system persists data in smaller atomic units.

A crash occurs while the page is being written.

### **Torn database page**

Original page

Old

Old

Old

Old

Old

Old

Old

Old

Intended new page

New

New

New

New

New

New

New

New

Page after interrupted write

New

New

New

New

Old

Old

Old

Old

The resulting page contains a mixture of old and new contents. Actual atomic write units depend on the storage stack.

A torn page may contain:

- A new page header.
- Old record contents.
- Inconsistent slot metadata.
- Invalid checksums.
- An unreliable pageLSN.

Ordinary incremental redo may not be sufficient if the underlying page image is corrupted.

## **10.2 Page checksums**

A checksum detects certain forms of corruption.

\\[ C=\operatorname{CRC32}(\text{page bytes}) \\]

On read:

```
if calculated_checksum != stored_checksum:    raise CorruptPageError()
```

A checksum does not itself repair corruption.

Nor does a CRC provide cryptographic authenticity against deliberate modification.

## **10.3 PostgreSQL full-page writes**

PostgreSQL can log a full-page image on the first relevant modification of a page after a checkpoint.

This protects recovery against certain partial-page-write failures.

```
Checkpoint
    ↓
First modification of page P
    → Full-page image in WAL
    ↓
Later modifications
    → Incremental WAL records where appropriate
```

During recovery, a suitable full-page image can reconstruct the page before subsequent changes are applied.

Important settings include:

```
SHOW full_page_writes;
SHOW wal_compression;
SHOW data_checksums;
```

Full-page images can increase WAL generation, particularly for workloads touching many distinct pages shortly after checkpoints.

### **Illustrative calculation**

Suppose 100,000 distinct 8 KiB pages require full-page images.

Uncompressed image volume:

\\[ 100000\times8192 =781.25\text{ MiB} \\]

This excludes ordinary WAL records and assumes full-size images without hole removal or compression.

## **10.4 InnoDB doublewrite buffer**

InnoDB uses a doublewrite mechanism to protect against certain partial-page writes.

\#chatgpt-mermaid-\_r_57p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_57p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_57p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_57p\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_57p\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_57p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_57p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_57p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_57p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_57p\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_57p\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_57p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_57p\_ p{margin:0;}#chatgpt-mermaid-\_r_57p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_57p\_ .label text,#chatgpt-mermaid-\_r_57p\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ .node rect,#chatgpt-mermaid-\_r_57p\_ .node circle,#chatgpt-mermaid-\_r_57p\_ .node ellipse,#chatgpt-mermaid-\_r_57p\_ .node polygon,#chatgpt-mermaid-\_r_57p\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .rough-node .label text,#chatgpt-mermaid-\_r_57p\_ .node .label text,#chatgpt-mermaid-\_r_57p\_ .image-shape .label,#chatgpt-mermaid-\_r_57p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_57p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .rough-node .label,#chatgpt-mermaid-\_r_57p\_ .node .label,#chatgpt-mermaid-\_r_57p\_ .image-shape .label,#chatgpt-mermaid-\_r_57p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_57p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_57p\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_57p\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_57p\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_57p\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_57p\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_57p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_57p\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_57p\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_57p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_57p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_57p\_ .icon-shape,#chatgpt-mermaid-\_r_57p\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_57p\_ .icon-shape p,#chatgpt-mermaid-\_r_57p\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_57p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_57p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_57p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_57p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_57p\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_57p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_57p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_57p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_57p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_57p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_57p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_57p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_57p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_57p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .node rect,#chatgpt-mermaid-\_r_57p\_ .node circle,#chatgpt-mermaid-\_r_57p\_ .node ellipse,#chatgpt-mermaid-\_r_57p\_ .node polygon,#chatgpt-mermaid-\_r_57p\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_57p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_57p\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_57p\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_57p\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_57p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Dirty buffer pageDoublewrite areaMake protected copypersistentFinal data file locationPage write complete

If the final data-file page is damaged by an interrupted write, recovery can use an appropriate intact doublewrite copy and redo information.

The doublewrite mechanism is not the same as the redo log.

| Mechanism          | Responsibility                           |
| ------------------ | ---------------------------------------- |
| Redo log           | Reconstruct logged modifications         |
| Undo log           | Support rollback and historical versions |
| Doublewrite buffer | Protect against partial data-page writes |
| Page checksum      | Detect page corruption                   |

## **10.5 SQL Server page protection**

SQL Server supports page verification mechanisms, including page checksums.

```
SELECT
    name,
    page_verify_option_desc
FROM sys.databases;
```

The transaction log, page verification, storage write guarantees and available repair or restore mechanisms collectively contribute to recovery.

Do not assume SQL Server has the same full-page-image or doublewrite implementation as PostgreSQL or InnoDB.

## **10.6 Filesystem and storage ordering**

The following sequence is unsafe:

```
Write WAL
Write data page
Synchronize data file
Synchronize WAL
```

The data page might become durable first.

A correct simplified ordering is:

```
Write WAL
Synchronize WAL
Write data page
Synchronize data file when required
```

CPU memory barriers from Lesson 29 cannot substitute for storage synchronization.

| Mechanism                  | Boundary                        |
| -------------------------- | ------------------------------- |
| Atomic operation           | Shared-memory operation         |
| Memory barrier             | CPU/compiler memory ordering    |
| Transaction commit         | Database transaction completion |
| fsync                      | File persistence request        |
| Replication acknowledgment | Remote-system progress          |

These are different guarantees.

# **11. SQL Server, PostgreSQL and MySQL recovery internals**

The three engines share WAL principles but differ substantially in implementation.

## **11.1 SQL Server transaction log architecture**

Conceptual SQL Server log architecture. Internal proprietary structures are not reproduced here.

SQL Server transaction log files are divided internally into virtual log files, or VLFs.

The logical log progresses through available VLF space, allowing inactive portions to be reused when retention requirements permit.

### **Recovery models**

| Recovery model | Main operational characteristic                                             |
| -------------- | --------------------------------------------------------------------------- |
| SIMPLE         | Log reuse normally follows checkpoint and other eligibility conditions      |
| FULL           | Log backups support log reuse and point-in-time restore                     |
| BULK_LOGGED    | Allows minimal logging for qualifying operations, with restore restrictions |

SIMPLE does not mean that SQL Server disables transaction logging or crash recovery.

Minimal logging also does not mean that no recovery information is generated.

### **Inspect recovery configuration**

```
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc,
    delayed_durability_desc,
    target_recovery_time_in_seconds
FROM sys.databases
ORDER BY name;
```

### **Inspect transaction log statistics**

```
SELECT *
FROM sys.dm_db_log_stats(DB_ID());
```

Useful fields include:

- Total log size.
- Active log size.
- Total and active VLF counts.
- Log generated since the last log backup.
- Log generated since the last checkpoint.
- Log truncation holdup reason.

### **Inspect VLFs**

```
SELECT
    vlf_sequence_number,
    vlf_begin_offset,
    vlf_size_mb,
    vlf_active,
    vlf_status
FROM sys.dm_db_log_info(DB_ID())
ORDER BY vlf_begin_offset;
```

Excessive VLF counts can contribute to operational and recovery overhead.

The correct response is planned log sizing and growth configuration, not arbitrary repeated shrinking.

## **11.2 SQL Server recovery phases**

Traditional SQL Server recovery is commonly described in three phases:

```
Analysis
    → Determine transaction and recovery state

Redo
    → Reapply required logged modifications

Undo
    → Reverse incomplete transactions
```

SQL Server incorporates engine-specific optimizations and recovery behavior. Its exact proprietary implementation should not be assumed to match textbook ARIES line by line.

## **11.3 Accelerated Database Recovery — ADR**

Traditional recovery and rollback can become expensive when a transaction has modified millions of rows.

SQL Server Accelerated Database Recovery introduces a different recovery architecture built around components including:

| Component                      | Responsibility                                     |
| ------------------------------ | -------------------------------------------------- |
| Persistent Version Store (PVS) | Retains required row versions in the user database |
| Logical revert                 | Supports rollback using version information        |
| Secondary log stream (sLog)    | Tracks certain nonversioned operations             |
| Cleaner                        | Removes versions no longer required                |

Conceptually:

\#chatgpt-mermaid-\_r_591\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_591\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_591\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_591\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_591\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_591\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_591\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_591\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_591\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_591\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_591\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_591\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_591\_ p{margin:0;}#chatgpt-mermaid-\_r_591\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_591\_ .label text,#chatgpt-mermaid-\_r_591\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ .node rect,#chatgpt-mermaid-\_r_591\_ .node circle,#chatgpt-mermaid-\_r_591\_ .node ellipse,#chatgpt-mermaid-\_r_591\_ .node polygon,#chatgpt-mermaid-\_r_591\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .rough-node .label text,#chatgpt-mermaid-\_r_591\_ .node .label text,#chatgpt-mermaid-\_r_591\_ .image-shape .label,#chatgpt-mermaid-\_r_591\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_591\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .rough-node .label,#chatgpt-mermaid-\_r_591\_ .node .label,#chatgpt-mermaid-\_r_591\_ .image-shape .label,#chatgpt-mermaid-\_r_591\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_591\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_591\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_591\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_591\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_591\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_591\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_591\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_591\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_591\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_591\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_591\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_591\_ .icon-shape,#chatgpt-mermaid-\_r_591\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_591\_ .icon-shape p,#chatgpt-mermaid-\_r_591\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_591\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_591\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_591\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_591\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_591\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_591\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_591\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_591\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_591\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_591\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_591\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_591\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_591\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_591\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_591\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_591\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_591\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .node rect,#chatgpt-mermaid-\_r_591\_ .node circle,#chatgpt-mermaid-\_r_591\_ .node ellipse,#chatgpt-mermaid-\_r_591\_ .node polygon,#chatgpt-mermaid-\_r_591\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_591\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_591\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_591\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_591\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_591\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction modifies rowTransaction logPersistent version storeRecovery managerLogical revertRecovered transactionvisibilityVersion cleanup

ADR aims to make recovery and rollback much less dependent on the length of a long-running transaction.

It can also reduce traditional transaction-log retention caused by long-running transactions, although other log reuse dependencies still apply.

### **Inspect ADR status**

```
SELECT
    name,
    is_accelerated_database_recovery_on
FROM sys.databases;
```

On supported SQL Server deployments, enabling ADR is a database-level configuration decision:

```
ALTER DATABASE RecoveryLab
SET ACCELERATED_DATABASE_RECOVERY = ON;
```

Do this only in an isolated laboratory when experimenting.

### **Inspect persistent version storage**

```
SELECT *
FROM sys.dm_tran_persistent_version_store_stats;
```

ADR shifts some operational considerations toward version-store capacity, cleanup progress and version-generation rates.

It does not eliminate the need for backups or transaction logging.

## **11.4 PostgreSQL WAL architecture**

PostgreSQL separates WAL insertion, writing, flushing, checkpointing and recovery responsibilities.

\#chatgpt-mermaid-\_r_59h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_59h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_59h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_59h\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_59h\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_59h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_59h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_59h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_59h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_59h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_59h\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_59h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_59h\_ p{margin:0;}#chatgpt-mermaid-\_r_59h\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_59h\_ .label text,#chatgpt-mermaid-\_r_59h\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ .node rect,#chatgpt-mermaid-\_r_59h\_ .node circle,#chatgpt-mermaid-\_r_59h\_ .node ellipse,#chatgpt-mermaid-\_r_59h\_ .node polygon,#chatgpt-mermaid-\_r_59h\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .rough-node .label text,#chatgpt-mermaid-\_r_59h\_ .node .label text,#chatgpt-mermaid-\_r_59h\_ .image-shape .label,#chatgpt-mermaid-\_r_59h\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_59h\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .rough-node .label,#chatgpt-mermaid-\_r_59h\_ .node .label,#chatgpt-mermaid-\_r_59h\_ .image-shape .label,#chatgpt-mermaid-\_r_59h\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_59h\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_59h\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_59h\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_59h\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_59h\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_59h\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_59h\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_59h\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_59h\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_59h\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_59h\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_59h\_ .icon-shape,#chatgpt-mermaid-\_r_59h\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_59h\_ .icon-shape p,#chatgpt-mermaid-\_r_59h\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_59h\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_59h\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_59h\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_59h\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_59h\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_59h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_59h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_59h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_59h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_59h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59h\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_59h\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_59h\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_59h\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_59h\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .node rect,#chatgpt-mermaid-\_r_59h\_ .node circle,#chatgpt-mermaid-\_r_59h\_ .node ellipse,#chatgpt-mermaid-\_r_59h\_ .node polygon,#chatgpt-mermaid-\_r_59h\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_59h\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_59h\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_59h\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_59h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_59h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Backend transactionWAL insertionShared WAL buffersWAL write and flushpg_wal segmentsCrash recoveryWAL archiverReplication senderCheckpointerShared buffer writeback

Important concepts:

| Component         | Purpose                                         |
| ----------------- | ----------------------------------------------- |
| `pg_wal`          | WAL segment storage                             |
| WAL buffers       | Shared-memory staging                           |
| WAL writer        | Periodic WAL write/flush work                   |
| Checkpointer      | Coordinates checkpoints                         |
| Background writer | Helps manage dirty shared buffers               |
| Startup process   | Performs recovery-related replay                |
| WAL sender        | Sends WAL to replication consumers              |
| WAL archiver      | Archives completed WAL segments when configured |

WAL segments are commonly 16 MiB by default, although segment size can be selected when initializing a cluster.

### **Inspect WAL positions**

```
SELECT
    pg_current_wal_insert_lsn() AS inserted_lsn,
    pg_current_wal_lsn() AS written_lsn,
    pg_current_wal_flush_lsn() AS flushed_lsn;
```

These positions describe different stages of WAL processing.

Calculate the distance between positions:

```
SELECT pg_wal_lsn_diff(
    pg_current_wal_insert_lsn(),
    pg_current_wal_flush_lsn()
) AS bytes_not_yet_flushed;
```

This is a point-in-time observation and may change during the query.

## **11.5 PostgreSQL recovery is not classical ARIES undo**

This is one of the most important cross-engine distinctions.

PostgreSQL stores tuple versions with transaction visibility metadata.

Suppose an uncommitted transaction inserts a row, and the physical page reaches persistent storage.

After a crash:

- WAL replay may reconstruct the physical insertion.
- The transaction is not recognized as committed.
- MVCC visibility rules prevent the uncommitted row from becoming visible as committed data.
- Later cleanup can reclaim obsolete or aborted tuple versions.

PostgreSQL therefore does not need classical ARIES-style physical before-image undo for every loser transaction during crash recovery.

### **Two approaches to uncommitted persisted changes**

**Classical ARIES**

Persisted uncommitted update

Redo history

Undo loser update

**PostgreSQL MVCC**

Persisted uncommitted tuple

WAL replay

Invisible version; later cleanup

PostgreSQL still performs specialized recovery processing for transaction status, relation lifecycle and other structures.

The distinction is that it does not implement ordinary heap transaction rollback using a general ARIES undo pass.

## **11.6 PostgreSQL resource managers**

PostgreSQL WAL records identify resource managers responsible for particular classes of recovery operations.

Examples include heap, B-tree, transaction, sequence and other storage-related operations.

A conceptual dispatch mechanism:

```
for record in wal:    resource_manager = registry[        record.resource_manager_id    ]    resource_manager.redo(record)
```

This allows each subsystem to interpret its own WAL record formats.

### **Source-code investigation**

| Source file                                 | Investigation focus     |
| ------------------------------------------- | ----------------------- |
| `src/backend/access/transam/xlog.c`         | WAL management          |
| `src/backend/access/transam/xloginsert.c`   | WAL insertion           |
| `src/backend/access/transam/xlogreader.c`   | WAL reading             |
| `src/backend/access/transam/xlogrecovery.c` | Recovery and replay     |
| `src/backend/access/transam/xact.c`         | Transaction completion  |
| `src/backend/access/transam/clog.c`         | Transaction status      |
| `src/backend/access/heap/heapam.c`          | Heap modifications      |
| `src/backend/access/nbtree/nbtxlog.c`       | B-tree WAL replay       |
| `src/backend/storage/buffer/bufmgr.c`       | Buffer flushing         |
| `src/backend/postmaster/checkpointer.c`     | Checkpoint coordination |

Suggested investigation:

```
git clone --depth 1 \
  --branch REL_18_STABLE \
  https://github.com/postgres/postgres.git

cd postgres

rg -n 'XLogInsert|XLogFlush' \
  src/backend/access/transam

rg -n 'CreateCheckPoint' \
  src/backend

rg -n 'btree_redo|heap_redo' \
  src/backend/access
```

Trace the following conceptual path:

```
Heap or index modification
    → WAL record construction
    → WAL insertion
    → Page LSN assignment
    → Commit-time WAL flush
    → Crash-time resource-manager replay
```

## **11.7 PostgreSQL durability settings**

```
SHOW fsync;
SHOW synchronous_commit;
SHOW full_page_writes;
SHOW wal_sync_method;
SHOW checkpoint_timeout;
SHOW checkpoint_completion_target;
SHOW max_wal_size;
SHOW min_wal_size;
```

| Setting                        | Engineering consideration                     |
| ------------------------------ | --------------------------------------------- |
| `fsync`                        | Storage synchronization and crash consistency |
| `synchronous_commit`           | Commit acknowledgment boundary                |
| `full_page_writes`             | Partial-page-write protection                 |
| `wal_sync_method`              | WAL persistence mechanism                     |
| `checkpoint_timeout`           | Time-based checkpoint scheduling              |
| `checkpoint_completion_target` | Checkpoint writeback pacing                   |
| `max_wal_size`                 | Soft WAL sizing/checkpoint threshold          |

`max_wal_size` is not an absolute disk-space limit.

Replication slots, archiving failures and other dependencies can cause WAL retention to exceed that threshold.

## **11.8 MySQL InnoDB recovery architecture**

InnoDB maintains separate redo and undo mechanisms.

### **Redo log**

The redo log records recovery information for physical storage modifications.

Its purpose is to reconstruct necessary changes that have not yet reached their final data-file locations.

### **Undo log**

Undo records provide information needed for:

- Transaction rollback.
- Consistent reads of earlier row versions.
- Reconstructing historical values.
- Managing obsolete versions until purge is safe.

### **Purge**

The purge subsystem removes obsolete historical information when it is no longer required by active transactions and read views.

Long-running transactions can delay purge progress and increase undo history.

## **11.9 Mini-transactions — MTR**

InnoDB uses internal mini-transactions to coordinate low-level storage modifications, latches and redo generation.

A mini-transaction is not the same as a user SQL transaction.

| User transaction                 | Mini-transaction                     |
| -------------------------------- | ------------------------------------ |
| Business-level unit of work      | Internal storage operation           |
| Can span many SQL statements     | Usually short-lived                  |
| Governed by user commit/rollback | Internal completion protocol         |
| May hold logical locks           | Coordinates physical page operations |

A user transaction can generate many mini-transactions.

Conceptually:

```
User transaction T1
    ├── MTR: Modify clustered index
    ├── MTR: Modify secondary index
    ├── MTR: Update undo structure
    └── MTR: Modify allocation metadata
```

Mini-transactions help coordinate the physical recovery units needed for consistent page and index modifications.

## **11.10 InnoDB redo capacity**

Inspect:

```
SHOW VARIABLES LIKE 'innodb_redo_log_capacity';

SHOW VARIABLES LIKE 'innodb_log_buffer_size';

SHOW VARIABLES LIKE
    'innodb_flush_log_at_trx_commit';
```

In modern MySQL 8.4 deployments, `innodb_redo_log_capacity` controls configured redo-log capacity.

When checkpoint progress cannot keep pace with log generation, available redo space can become constrained.

The engine may need to increase flushing pressure or delay foreground work.

## **11.11 InnoDB commit durability**

| `innodb_flush_log_at_trx_commit` | General behavior                                                    |
| -------------------------------- | ------------------------------------------------------------------- |
| 1                                | Write and flush redo at transaction commit, subject to group commit |
| 2                                | Write redo at commit, with periodic durable flushing                |
| 0                                | Periodic writing and flushing rather than every commit              |

Periodic flushing is not a strict guarantee of a maximum one-second loss window. Scheduling and system behavior can affect the actual interval.

When binary logging is enabled, its durability configuration also matters:

```
SHOW VARIABLES LIKE 'sync_binlog';
```

For strong conventional durability, `innodb_flush_log_at_trx_commit=1` and `sync_binlog=1` are important starting settings, assuming the storage stack honors synchronization.

## **11.12 Redo log versus binary log**

| Property       | InnoDB redo log            | MySQL binary log                       |
| -------------- | -------------------------- | -------------------------------------- |
| Layer          | Storage engine             | MySQL server                           |
| Main purpose   | Crash recovery             | Replication and point-in-time recovery |
| Representation | Storage recovery records   | Statement/row-oriented events          |
| Retention      | Circular recovery capacity | Configurable log retention             |
| Consumer       | InnoDB recovery            | Replicas, backup/recovery tooling      |

MySQL coordinates transactional storage-engine commit and binary-log persistence through an internal commit protocol.

Otherwise, a transaction might exist in InnoDB but not in the binary log, or vice versa.

## **11.13 InnoDB source-code investigation**

| Source location                     | Investigation focus      |
| ----------------------------------- | ------------------------ |
| `storage/innobase/log/log0log.cc`   | Redo log management      |
| `storage/innobase/log/log0write.cc` | Log writing and flushing |
| `storage/innobase/log/log0recv.cc`  | Redo recovery            |
| `storage/innobase/log/log0chkp.cc`  | Checkpoint processing    |
| `storage/innobase/mtr/mtr0mtr.cc`   | Mini-transactions        |
| `storage/innobase/trx/trx0trx.cc`   | Transaction lifecycle    |
| `storage/innobase/trx/trx0undo.cc`  | Undo structures          |
| `storage/innobase/trx/trx0roll.cc`  | Rollback                 |
| `storage/innobase/buf/buf0flu.cc`   | Dirty page flushing      |
| `storage/innobase/buf/buf0dblwr.cc` | Doublewrite processing   |
| `sql/binlog.cc`                     | Binary log coordination  |

Example investigation:

```
git clone --depth 1 \
  --branch mysql-8.4.0 \
  https://github.com/mysql/mysql-server.git

cd mysql-server

rg -n 'log_write_up_to|log_buffer' \
  storage/innobase/log

rg -n 'recv_recovery|recv_apply' \
  storage/innobase/log

rg -n 'ordered_commit' sql/binlog.cc
```

Source paths and symbol names are investigation starting points; verify them against the exact installed release.

## **11.14 Cross-engine recovery comparison**

| Capability                          | SQL Server              | PostgreSQL                    | InnoDB                |
| ----------------------------------- | ----------------------- | ----------------------------- | --------------------- |
| Write-ahead logging                 | Yes                     | Yes                           | Yes                   |
| Persistent transaction recovery log | Transaction log         | WAL                           | Redo log              |
| Classical redo/undo-style recovery  | Traditional recovery    | Different MVCC-based approach | Redo plus undo        |
| Separate undo storage               | Different architecture  | No general heap undo log      | Yes                   |
| Persistent row versions             | ADR PVS where enabled   | Heap tuple versions           | Undo-based history    |
| Checkpoints                         | Yes                     | Yes                           | Yes                   |
| Group commit                        | Yes                     | Yes                           | Yes                   |
| Full-page WAL images                | Engine-specific logging | Yes                           | Different protection  |
| Doublewrite mechanism               | Different protection    | Different protection          | Yes                   |
| Page checksum support               | Yes                     | Yes                           | Yes                   |
| Delayed/asynchronous durability     | Supported               | Supported                     | Configurable          |
| Point-in-time recovery              | Backups and log chain   | Base backup and WAL archive   | Backup and binary log |
| Source availability                 | Proprietary             | Open source                   | Open source           |

The key architectural lesson is that **WAL is universal as a principle, but ARIES is not universal as an implementation**.

# **12. Log truncation, retention and recovery boundaries**

## **12.1 Logical truncation versus physical shrinking**

Log truncation generally means that older log space becomes eligible for reuse or removal.

It does not necessarily reduce the size of an existing physical log file.

```
Before truncation:

[Active][Active][Active][Reusable]

After truncation:

[Reusable][Reusable][Active][Reusable]
```

Physical shrinking is a separate operation in engines that support it.

## **12.2 Log retention dependencies**

A conceptual earliest-required position is:

\\[ LSN\_{\text{retain}}= \min( LSN\_{\text{recovery}}, LSN\_{\text{backup}}, LSN\_{\text{replication}}, LSN\_{\text{consumer}}, LSN\_{\text{transaction}} ) \\]

Not every engine uses every dependency in the same way.

The formula expresses the principle that the oldest applicable consumer or recovery requirement can prevent log removal.

## **12.3 SQL Server log reuse blockers**

```
SELECT
    name,
    recovery_model_desc,
    log_reuse_wait_desc
FROM sys.databases;
```

Common reasons include:

| Reason                 | Investigation                    |
| ---------------------- | -------------------------------- |
| `LOG_BACKUP`           | Log backup scheduling            |
| `ACTIVE_TRANSACTION`   | Long-running transactions        |
| `AVAILABILITY_REPLICA` | Replica progress                 |
| `REPLICATION`          | Replication or related consumers |
| `CHECKPOINT`           | Checkpoint progress              |
| `NOTHING`              | No reported reuse blocker        |

The actual reported values depend on version and configuration.

## **12.4 PostgreSQL replication slot retention**

```
SELECT
    slot_name,
    slot_type,
    active,
    restart_lsn,
    confirmed_flush_lsn,
    pg_wal_lsn_diff(
        pg_current_wal_lsn(),
        restart_lsn
    ) AS retained_bytes
FROM pg_replication_slots
WHERE restart_lsn IS NOT NULL;
```

An inactive replication slot can retain significant WAL.

Deleting a slot without understanding its consumer can break replication or CDC continuity.

## **12.5 InnoDB redo reuse versus binary-log retention**

InnoDB redo space becomes reusable as checkpoint progress permits.

Binary-log retention follows a separate lifecycle.

```
SHOW VARIABLES LIKE 'binlog_expire_logs_seconds';

SHOW BINARY LOGS;
```

Do not confuse freeing redo capacity with deleting binary logs required for replicas or point-in-time recovery.

## **12.6 Recovery point objective and recovery time objective**

| Objective | Meaning                                 |
| --------- | --------------------------------------- |
| RPO       | Maximum acceptable data-loss interval   |
| RTO       | Maximum acceptable restoration duration |

Durable local commits can provide zero loss of acknowledged transactions for supported local crash scenarios.

They do not automatically provide zero RPO for total storage destruction or regional disaster.

Those failure domains require additional replication and backup architecture.

# **13. Engineering project — MiniDB v0.10**

**MiniDB v0.10 — Persistent WAL and Crash Recovery**

Python 3.10+ · POSIX/macOS/Linux · Standard library

Download MiniDB v0.10 source code and tests

**26 automated tests passed**

9 new durability and recovery tests, plus 17 existing transaction and locking regression tests.

I extracted the actual MiniDB v0.9 package from Lesson 29 and extended its existing MVCC and logical locking architecture.

## **13.1 Architecture decision — Redo-only before full ARIES**

MiniDB v0.9 already uses private transaction write sets.

Uncommitted row changes are not installed into the shared committed version store.

Consequently, we can introduce durability using a simpler architecture:

**NO-STEAL + NO-FORCE + commit-record redo.**

Rather than implement a disconnected ARIES simulator and describe it as an integrated database engine, v0.10 makes the existing transaction engine genuinely recoverable from its persistent log.

Full physiological page logging, STEAL buffer management, persistent pageLSNs and CLR-based physical undo remain future integration work.

## **13.2 Version progression**

| Version   | Capability                            |
| --------- | ------------------------------------- |
| v0.2      | Physical row and page storage         |
| v0.3      | B+ tree indexing                      |
| v0.4      | Buffer pool                           |
| v0.5      | Query execution                       |
| v0.6      | Query optimizer                       |
| v0.7      | Cardinality estimation                |
| v0.8      | MVCC transaction manager              |
| v0.9      | Logical locking and latches           |
| **v0.10** | **Persistent WAL and crash recovery** |
| v0.11     | Hardware optimization                 |
| v1.0      | Integrated relational database engine |

## **13.3 Implementation architecture**

\#chatgpt-mermaid-\_r_5ce\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ce\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ce\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ce\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5ce\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ce\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ce\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ce\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ce\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ce\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ce\_ p{margin:0;}#chatgpt-mermaid-\_r_5ce\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5ce\_ .label text,#chatgpt-mermaid-\_r_5ce\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .node rect,#chatgpt-mermaid-\_r_5ce\_ .node circle,#chatgpt-mermaid-\_r_5ce\_ .node ellipse,#chatgpt-mermaid-\_r_5ce\_ .node polygon,#chatgpt-mermaid-\_r_5ce\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .rough-node .label text,#chatgpt-mermaid-\_r_5ce\_ .node .label text,#chatgpt-mermaid-\_r_5ce\_ .image-shape .label,#chatgpt-mermaid-\_r_5ce\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5ce\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .rough-node .label,#chatgpt-mermaid-\_r_5ce\_ .node .label,#chatgpt-mermaid-\_r_5ce\_ .image-shape .label,#chatgpt-mermaid-\_r_5ce\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5ce\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5ce\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ce\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5ce\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5ce\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5ce\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5ce\_ .icon-shape,#chatgpt-mermaid-\_r_5ce\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5ce\_ .icon-shape p,#chatgpt-mermaid-\_r_5ce\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5ce\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5ce\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5ce\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5ce\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5ce\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ce\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ce\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5ce\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5ce\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5ce\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5ce\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .node rect,#chatgpt-mermaid-\_r_5ce\_ .node circle,#chatgpt-mermaid-\_r_5ce\_ .node ellipse,#chatgpt-mermaid-\_r_5ce\_ .node polygon,#chatgpt-mermaid-\_r_5ce\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5ce\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5ce\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5ce\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5ce\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5ce\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL or application operationDurableDatabase v0.10LockedDatabase v0.9MVCC transaction managerv0.8Private transaction write setValidate commit conflictsEncode complete commitrecordAppend checksummed WALframefsync WALPublish committed versionsRelease transaction locksAcknowledge commitProcess restartScan persistent WALValidate record framing andchecksumRebuild committed versionstore

The critical ordering is:

\\[ \text{Validate} \rightarrow \text{Persist WAL} \rightarrow \text{Publish versions} \rightarrow \text{Release locks} \rightarrow \text{Acknowledge} \\]

## **13.4 Package structure**

```
minidb_v10/
├── optimizer_v06.py
├── statistics_v07.py
├── transactions_v08.py
├── locks_v09.py
├── wal_v10.py
├── test_transactions_v08.py
├── test_locks_v09.py
└── test_wal_v10.py
```

The previous optimizer, statistics, transaction and locking modules are retained.

## **13.5 WAL binary record format**

The new WAL uses a binary frame containing a JSON payload.

```
import structHEADER = struct.Struct("<II")
```

### **MiniDB WAL frame layout**

Length

4 bytes

CRC32

4 bytes

**JSON payload**

Variable length

The payload contains the record type, byte-offset LSN and applicable transaction data.

Example payload:

```
{
  "type": "COMMIT",
  "csn": 2,
  "xid": 2,
  "writes": [
    ["accounts", 101, {"balance": 900}],
    ["accounts", 202, {"balance": 600}]
  ],
  "lsn": 512
}
```

Here:

- `xid` identifies the transaction.
- `csn` identifies the committed version boundary.
- `lsn` identifies the byte offset in the WAL.
- `writes` contains the complete committed write set.

The example LSN is illustrative.

## **13.6 WAL append implementation**

The following is the essential append path from the downloadable implementation.

```
def append(self, record, hook):    pos = self.file.seek(0, os.SEEK_END)    record = dict(record, lsn=pos)    data = json.dumps(        record,        allow_nan=False,        separators=(",", ":")    ).encode()    if len(data) > MAX_RECORD:        raise ValueError("record too large")    frame = HEADER.pack(        len(data),        zlib.crc32(data)    ) + data    view = memoryview(frame)    while view:        n = self.file.write(view)        if not n:            raise OSError("short write")        view = view[n:]    hook("after_append")    os.fsync(self.fd)    hook("after_sync")
```

Important design properties:

| Property             | Implementation         |
| -------------------- | ---------------------- |
| Record boundaries    | Length-prefixed frames |
| Corruption detection | CRC32 payload checksum |
| LSN                  | Byte offset            |
| Short writes         | Explicit write loop    |
| Durable commit       | `os.fsync()`           |
| Crash injection      | Named hooks            |
| Record-size bound    | 16 MiB payload limit   |

The implementation also uses a POSIX advisory file lock to prevent cooperating database instances from opening the same WAL concurrently.

## **13.7 Recovery scanner**

```
def recover(self):    self.file.seek(0)    while True:        pos = self.file.tell()        h = self.file.read(HEADER.size)        if not h:            break        if len(h) != HEADER.size:            self.truncate(pos)            break        n, crc = HEADER.unpack(h)        if not 0 < n <= MAX_RECORD:            raise CorruptWAL("invalid length")        data = self.file.read(n)        if len(data) != n:            self.truncate(pos)            break        if zlib.crc32(data) != crc:            raise CorruptWAL(                "checksum mismatch"            )        record = json.loads(data)        if record["lsn"] != pos:
```

The recovery scanner distinguishes:

| Condition                | Action                   |
| ------------------------ | ------------------------ |
| Clean end of file        | Finish recovery          |
| Incomplete final header  | Truncate incomplete tail |
| Incomplete final payload | Truncate incomplete tail |
| Invalid record length    | Fail recovery            |
| Checksum mismatch        | Fail recovery            |
| Incorrect LSN            | Fail recovery            |

An incomplete tail is treated as an interrupted append under the project's assumed failure model.

A production system needs stronger metadata to distinguish interrupted appends from arbitrary storage corruption or truncation of previously durable records.

## **13.8 Durable database integration**

```
from locks_v09 import LockedDatabasefrom transactions_v08 import Version, Conflictclass DurableDatabase(LockedDatabase):    def __init__(        self,        directory,        timeout=5,        hook=lambda phase: None    ):        super().__init__(timeout)        self.wal = WAL(            os.path.join(                directory,                "database.wal"            )        )        self.hook = hook        self.poisoned = False        self.closed = False        # Recover persisted records.        for record in self.wal.recover():            self.replay(record)
```

The actual implementation additionally synchronizes the database directory and closes the WAL if initialization or recovery fails.

## **13.9 Commit protocol**

The commit path retains MiniDB v0.8's existing snapshot-conflict validation.

```
def commit(self, tx):    with self.mu:        self.check(tx)        for (table, key), base in tx.bases.items():            chain = self.tables[table].get(                key, []            )            latest = chain[0].csn if chain else 0            if latest != base:                self.finish(tx, "ABORTED")                raise Conflict((table, key))        if tx.writes:            record = {                "type": "COMMIT",                "csn": self.clock + 1,                "xid": tx.xid,                "writes": [                    [table, key, row]                    for (table, key), row                    in tx.writes.items()                ]            }            tx.state = "COMMITTING"            try:
```

The transaction-manager mutex is held through persistence and publication.

This deliberately serializes durable commits and makes their ordering straightforward.

It also means that a slow WAL flush can block other operations needing that mutex. Group commit and finer-grained synchronization are not implemented yet.

## **13.10 Why the database becomes poisoned after a persistence failure**

Consider:

```
1. Append commit record.
2. fsync succeeds.
3. An exception occurs before publication.
```

The transaction is durable, but the in-memory transaction state may not reflect it.

Continuing normal operations could create inconsistencies between memory and persistent history.

MiniDB therefore enters a fail-stop state:

```
def healthy(self):    if self.poisoned or self.closed:        raise Poisoned(            "close and reopen database"        )
```

The database must be closed and recovered before accepting new work.

An error during commit does not necessarily prove that the transaction failed to become durable.

## **13.11 Replaying committed records**

```
def replay(self, record):    if record["type"] == "CREATE":        table = record["table"]        if table in self.tables:            raise CorruptWAL("duplicate table")        self.tables[table] = {}        return    if (        record["type"] != "COMMIT"        or record["csn"] != self.clock + 1    ):        raise CorruptWAL("commit order")    for table, key, row in record["writes"]:        chain = self.tables[table].setdefault(            key, []        )        chain.insert(            0,            Version(                record["csn"],                record["xid"],                row            )        )    self.clock = record["csn"]
```

Recovery rebuilds the database from an empty committed version store.

Reopening the database repeatedly reconstructs the same committed state.

Unlike ARIES, this implementation does not replay records into already persisted data pages using pageLSNs.

## **13.12 Rollback behavior**

Because uncommitted writes remain private:

```
tx = db.begin()db.write(    tx,    "accounts",    101,    {"balance": 0})db.rollback(tx)
```

No commit record is generated.

After restarting, the rolled-back modification is absent.

The same principle applies to savepoints: only the final surviving write set is serialized when the transaction commits.

## **13.13 Crash injection**

Three hooks are implemented inside the commit path:

```
Before commit
    ↓
Append WAL record
    ↓
after_append
    ↓
fsync
    ↓
after_sync
    ↓
Publish committed versions
    ↓
after_publish
    ↓
Return success
```

A subprocess can be terminated at any of these boundaries:

```
import osdef crash_hook(phase):    if phase == "after_sync":        os._exit(77)
```

Using `os._exit()` bypasses ordinary Python cleanup, including normal context-manager exit and application-level file flushing.

This provides a meaningful process-crash experiment.

It does not simulate a complete machine power failure or loss of the operating system's page cache.

## **13.14 Expected crash outcomes**

### **MiniDB crash-boundary simulator**

Before commit

After append

After fsync

After publication

Recovered account balances

Account A

# **$90**

Account B

# **$60**

The complete commit record is durable and recovery restores both modifications.

Accounting total

# **$150**

The transaction is never intentionally recovered as a partial transfer.

## **13.15 Actual automated test results**

**MiniDB v0.10 validation**

26 / 26 passed

**Crash before commit**

Uncommitted writes disappear

**Crash after append**

Only a complete old or new state is accepted

**Crash after fsync**

Durable transaction recovered

**Crash after publication**

Committed state recovered

**Repeated restart**

Committed balances remain unchanged

**Incomplete WAL tail**

Interrupted tail removed

**Checksum corruption**

Recovery rejects corrupted record

**Rollback**

Aborted write not persisted

**Savepoint**

Only surviving writes persisted

**Commit failure**

Database poisoned and durable state recovered

**17 previous regression tests**

MVCC, conflicts, transaction rollback, logical locks, FIFO ordering, deadlocks and latches.

Repeated restart is covered within the crash-after-fsync test, rather than counted as a separate test.

I executed the full test suite. The observed output was:

```
Ran 26 tests in 4.369s

OK
```

This is an actual test execution result, not an estimated result or a database throughput benchmark.

Four of the new tests terminate a separate database process at specific commit boundaries.

## **13.16 Running the implementation**

On macOS or Linux:

```
unzip minidb_v10.zip -d minidb_v10

cd minidb_v10

python3 -m unittest discover -v
```

The implementation uses POSIX file locking through `fcntl`, so it is not directly portable to native Windows without modification.

## **13.17 Example banking transfer**

```
from tempfile import TemporaryDirectoryfrom wal_v10 import DurableDatabasewith TemporaryDirectory() as directory:    with DurableDatabase(directory) as db:        db.create_table("accounts")        tx = db.begin()        db.write(            tx, "accounts", 101,            {"balance": 100000}        )        db.write(            tx, "accounts", 202,            {"balance": 50000}        )        db.commit(tx)        tx = db.begin()        # Deterministic lock ordering.        db.lock_key(tx, "accounts", 101)        db.lock_key(tx, "accounts", 202)        source = db.read(tx, "accounts", 101)        target = db.read(tx, "accounts", 202)        amount = 10000        if source["balance"] < amount:
```

Expected output:

```
{'balance': 90000} {'balance': 60000}
```

## **13.18 Implementation limitations**

| Capability                               | Status          |
| ---------------------------------------- | --------------- |
| Persistent transaction WAL               | Implemented     |
| Binary record framing                    | Implemented     |
| Byte-offset LSN                          | Implemented     |
| CRC32 payload validation                 | Implemented     |
| Durable commit using fsync               | Implemented     |
| Persistent table creation                | Implemented     |
| MVCC integration                         | Implemented     |
| Logical lock integration                 | Implemented     |
| Recovery of committed transactions       | Implemented     |
| Process-crash injection                  | Implemented     |
| Incomplete-tail recovery                 | Implemented     |
| Fail-stop handling                       | Implemented     |
| Persistent data-page storage integration | Pending         |
| pageLSN-based redo                       | Theory only     |
| Physical before-image undo               | Theory only     |
| CLR and undoNextLSN                      | Theory only     |
| Fuzzy checkpoints                        | Theory only     |
| Log truncation and compaction            | Pending         |
| Group commit                             | Pending         |
| Power-loss testing                       | Not performed   |
| Distributed recovery                     | Not implemented |

Additional limitations:

The WAL grows indefinitely, startup reconstructs the full committed history, and there is no durable checkpoint snapshot. Rows are restricted to JSON-compatible representations and integer keys. The WAL format has no versioned superblock or independently checksummed frame header.

The current transaction and locking assumptions remain in place, including one worker per transaction context.

This is a durable educational transaction engine, not a complete ARIES storage engine or production banking database.

# **14. Execution plan correlation, observability and practical laboratories**

## **14.1 Execution plans do not describe the entire commit path**

Consider:

```
UPDATE accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;
```

An execution plan might show:

```
Index Seek
    → Compute Scalar
    → Index Update
```

The query plan may be optimal while the transaction remains slow because of log persistence.

A useful conceptual latency decomposition is:

\\[ T\_{\text{transaction}} = T\_{\text{execution}} + T\_{\text{locking}} + T\_{\text{commit}} + T\_{\text{other}} \\]

For a simple serial operation, the categories can be treated as nonoverlapping. Parallel execution and asynchronous activity require more careful attribution.

### **Same execution plan, different storage latency**

Illustrative transaction timings

**Healthy WAL storage**

4 ms

**Slow WAL storage**

50 ms

Execution

Lock wait

Log persistence

Adding another index may make this situation worse by increasing log generation and write maintenance.

## **14.2 SQL Server — Log-related wait statistics**

```
SELECT
    wait_type,
    waiting_tasks_count,
    wait_time_ms,
    signal_wait_time_ms,
    CAST(wait_time_ms AS DECIMAL(20,2))
        / NULLIF(waiting_tasks_count, 0)
        AS avg_wait_ms
FROM sys.dm_os_wait_stats
WHERE wait_type IN (
    'WRITELOG',
    'LOGBUFFER',
    'LOG_RATE_GOVERNOR',
    'HADR_SYNC_COMMIT'
)
ORDER BY wait_time_ms DESC;
```

| Wait                | Investigation                                   |
| ------------------- | ----------------------------------------------- |
| `WRITELOG`          | Transaction log flush latency                   |
| `LOGBUFFER`         | Log buffer availability                         |
| `LOG_RATE_GOVERNOR` | Applicable log generation throttling            |
| `HADR_SYNC_COMMIT`  | Synchronous availability replica acknowledgment |

Collect counter deltas over the relevant workload window.

A high cumulative `WRITELOG` value does not automatically prove that current storage performance is poor.

## **14.3 SQL Server — Log-file I/O latency**

```
SELECT
    DB_NAME(v.database_id) AS database_name,
    mf.physical_name,
    v.num_of_writes,
    v.num_of_bytes_written,
    v.io_stall_write_ms,
    CAST(v.io_stall_write_ms AS DECIMAL(20,2))
        / NULLIF(v.num_of_writes, 0)
        AS avg_write_latency_ms
FROM sys.dm_io_virtual_file_stats(
    NULL, NULL
) AS v
JOIN sys.master_files AS mf
    ON v.database_id = mf.database_id
   AND v.file_id = mf.file_id
WHERE mf.type_desc = 'LOG'
ORDER BY avg_write_latency_ms DESC;
```

Calculate interval latency:

\\[ L\_{\text{interval}}= \frac{\Delta\text{io stall write ms}} {\Delta\text{write count}} \\]

For example:

```
Beginning:
    Writes = 100,000
    Write stall = 200,000 ms

Ending:
    Writes = 110,000
    Write stall = 260,000 ms
```

\\[ L=\frac{60000}{10000}=6\text{ ms} \\]

This is more relevant to the observed interval than the lifetime average.

## **14.4 SQL Server — Performance counters**

```
SELECT
    object_name,
    counter_name,
    instance_name,
    cntr_value,
    cntr_type
FROM sys.dm_os_performance_counters
WHERE counter_name IN (
    'Log Bytes Flushed/sec',
    'Log Flushes/sec',
    'Log Flush Wait Time',
    'Log Flush Waits/sec',
    'Transactions/sec',
    'Percent Log Used',
    'Log Growths'
)
AND instance_name = DB_NAME();
```

Interpret the counters according to their counter types.

Many rate counters require two samples rather than treating the raw value as a current per-second measurement.

## **14.5 PostgreSQL — WAL statistics**

```
SELECT
    wal_records,
    wal_fpi,
    wal_bytes,
    wal_buffers_full,
    stats_reset
FROM pg_stat_wal;
```

| Metric             | Meaning                    |
| ------------------ | -------------------------- |
| `wal_records`      | Generated WAL records      |
| `wal_fpi`          | Generated full-page images |
| `wal_bytes`        | WAL volume                 |
| `wal_buffers_full` | WAL buffer-full events     |

In PostgreSQL 18, investigate WAL I/O statistics through the applicable `pg_stat_io` fields as well:

```
SELECT *
FROM pg_stat_io
WHERE object = 'wal';
```

The precise available fields differ between PostgreSQL releases.

## **14.6 PostgreSQL — Execution plans with WAL information**

PostgreSQL can expose WAL generation in execution-plan output.

```
BEGIN;

EXPLAIN (
    ANALYZE,
    BUFFERS,
    WAL,
    VERBOSE
)
UPDATE accounts
SET balance_units = balance_units - 1000
WHERE account_id = 101;

ROLLBACK;
```

Illustrative output:

```
Update on accounts
  Buffers: shared hit=5 dirtied=1
  WAL: records=2 fpi=1 bytes=8240

  -> Index Scan using accounts_pkey
       Index Cond: (account_id = 101)
       actual rows=1 loops=1
```

Important:

- `EXPLAIN ANALYZE` actually executes the modification.
- The surrounding rollback prevents ordinary transactional changes from remaining committed.
- WAL generation and other execution side effects may still occur.
- The statement plan does not necessarily include the subsequent transaction commit's durable flush latency.

Use a dedicated laboratory database.

## **14.7 PostgreSQL — WAL wait events**

```
SELECT
    pid,
    state,
    wait_event_type,
    wait_event,
    query
FROM pg_stat_activity
WHERE wait_event LIKE '%WAL%';
```

Investigate applicable events such as:

| Event     | General interpretation                |
| --------- | ------------------------------------- |
| WALWrite  | WAL write activity or synchronization |
| WALSync   | WAL persistence synchronization       |
| WALInsert | WAL insertion synchronization         |
| SyncRep   | Synchronous replication waiting       |

The event type is important because similar names can describe different internal waiting mechanisms.

## **14.8 PostgreSQL — Checkpoint statistics**

```
SELECT *
FROM pg_stat_checkpointer;
```

Correlate checkpoint activity with:

- WAL generation.
- Full-page-image generation.
- Dirty buffer writeback.
- Storage write latency.
- Application P95/P99 commit latency.

For offline WAL inspection, PostgreSQL provides `pg_waldump`.

```
pg_waldump --help
```

Example using an accessible archived WAL segment:

```
pg_waldump \
  --path=/path/to/archived-wal \
  --stats \
  SEGMENT_FILENAME
```

Use the matching PostgreSQL utility version and authorized access to WAL files. WAL may contain sensitive database information.

## **14.9 MySQL — Redo statistics**

```
SHOW GLOBAL STATUS
WHERE Variable_name IN (
    'Innodb_os_log_written',
    'Innodb_log_waits',
    'Innodb_log_write_requests',
    'Innodb_log_writes',
    'Innodb_redo_log_current_lsn',
    'Innodb_redo_log_flushed_to_disk_lsn',
    'Innodb_redo_log_checkpoint_lsn'
);
```

Availability of individual status variables depends on the MySQL version.

Conceptually:

\\[ \text{Unflushed redo} = LSN\_{\text{current}}-LSN\_{\text{flushed}} \\]

\\[ \text{Checkpoint age} = LSN\_{\text{current}}-LSN\_{\text{checkpoint}} \\]

The first indicates pending durability progress. The second indicates how far checkpoint progress trails generated redo.

## **14.10 MySQL — InnoDB status**

```
SHOW ENGINE INNODB STATUS;
```

Inspect relevant sections such as:

```
LOG
TRANSACTIONS
BUFFER POOL AND MEMORY
FILE I/O
```

Correlate redo generation, checkpoint progress, pending writes and transaction history.

Performance Schema can provide additional file and synchronization measurements:

```
SELECT
    EVENT_NAME,
    COUNT_STAR,
    SUM_TIMER_WAIT,
    AVG_TIMER_WAIT
FROM performance_schema.events_waits_summary_global_by_event_name
WHERE EVENT_NAME LIKE '%innodb%log%'
ORDER BY SUM_TIMER_WAIT DESC;
```

The instruments available and enabled depend on configuration.

## **14.11 Laboratory 01 — Measure fsync latency**

This laboratory measures local filesystem synchronization behavior using a temporary file.

```
import osimport statisticsimport tempfilefrom time import perf_counter_nssamples = []with tempfile.TemporaryFile() as f:    payload = b"x" * 4096    for _ in range(1000):        start = perf_counter_ns()        f.write(payload)        f.flush()        os.fsync(f.fileno())        elapsed_ms = (            perf_counter_ns() - start        ) / 1_000_000        samples.append(elapsed_ms)samples.sort()print("Mean:", statistics.mean(samples))print("P50:", statistics.median(samples))print("P95:", samples[int(len(samples) * 0.95)])print("P99:", samples[int(len(samples) * 0.99)])print("Max:", max(samples))
```

Repeat on different storage configurations.

Record the filesystem, storage type, virtualization environment and concurrent workload.

The results are local file synchronization measurements, not complete database commit measurements.

## **14.12 Laboratory 02 — Simulate group commit**

```
import osimport tempfilefrom time import perf_counterdef benchmark(group_size, transactions=10000):    payload = b"x" * 1024    flushes = 0    start = perf_counter()    with tempfile.TemporaryFile() as f:        for i in range(transactions):            f.write(payload)            if (i + 1) % group_size == 0:                f.flush()                os.fsync(f.fileno())                flushes += 1        if transactions % group_size:            f.flush()            os.fsync(f.fileno())            flushes += 1    elapsed = perf_counter() - start
```

Compare throughput as the number of records per flush increases.

This models batching of durable records. It does not implement concurrent transaction waiters or production group-commit scheduling.

## **14.13 Laboratory 03 — Inspect MiniDB WAL records**

After extracting the project, create:

```
# inspect_wal.pyimport sysfrom wal_v10 import WALwal = WAL(sys.argv[1])try:    for record in wal.recover():        print(record)finally:    wal.close()
```

Run:

```
python3 inspect_wal.py /path/to/database.wal
```

**Important:** The project's `recover()` method may truncate an incomplete final frame. Use a copy of the WAL for inspection, not the only original recovery file.

Investigate:

- Byte-offset LSN progression.
- Commit sequence numbers.
- Complete transaction write sets.
- Record size growth.
- Persistence of table creation.

## **14.14 Laboratory 04 — Process crash recovery**

Run the actual crash-injection tests independently:

```
python3 -m unittest \
  test_wal_v10.TestWAL.test_before_commit \
  -v
```

```
python3 -m unittest \
  test_wal_v10.TestWAL.test_after_sync \
  -v
```

```
python3 -m unittest \
  test_wal_v10.TestWAL.test_after_publish \
  -v
```

Observe that:

- Uncommitted private changes disappear.
- Durable commits survive process termination.
- Recovery restores complete multi-row transactions.
- Repeated reopening reconstructs the same state.

## **14.15 Laboratory 05 — WAL corruption handling**

Run:

```
python3 -m unittest \
  test_wal_v10.TestWAL.test_checksum \
  -v
```

The test changes a byte in a persisted WAL payload.

The expected behavior is rejection of the corrupted WAL rather than silent acceptance of an invalid transaction.

Compare this with:

```
python3 -m unittest \
  test_wal_v10.TestWAL.test_partial_tail \
  -v
```

This test appends an incomplete record header and verifies that recovery removes the incomplete tail.

These are different failure classes.

## **14.16 Laboratory 06 — SQL Server transaction-log generation**

Create an isolated database:

```
CREATE DATABASE RecoveryLab;
GO

USE RecoveryLab;
GO

CREATE TABLE dbo.accounts (
    account_id BIGINT PRIMARY KEY,
    balance_units BIGINT NOT NULL
);
```

Populate it:

```
WITH n AS (
    SELECT TOP (100000)
        ROW_NUMBER() OVER (
            ORDER BY (SELECT NULL)
        ) AS id
    FROM sys.all_objects AS a
    CROSS JOIN sys.all_objects AS b
)
INSERT INTO dbo.accounts
SELECT id, 100000
FROM n;
```

Capture baseline log statistics:

```
SELECT *
FROM sys.dm_db_log_stats(DB_ID());
```

Run a large transaction:

```
BEGIN TRANSACTION;

UPDATE dbo.accounts
SET balance_units = balance_units + 1;

SELECT
    database_transaction_log_bytes_used,
    database_transaction_log_bytes_reserved
FROM sys.dm_tran_database_transactions
WHERE database_id = DB_ID();

ROLLBACK TRANSACTION;
```

Compare log statistics before the update, during the transaction and after rollback.

Rollback itself may generate additional recovery information.

## **14.17 Laboratory 07 — SQL Server ADR rollback comparison**

Use two equivalent disposable databases, one with ADR enabled and one without.

For each:

```
BEGIN TRANSACTION;

UPDATE dbo.accounts
SET balance_units = balance_units + 100;

-- Measure rollback duration.

ROLLBACK TRANSACTION;
```

Record:

| Measurement          | ADR disabled | ADR enabled |
| -------------------- | ------------ | ----------- |
| Update duration      | Measure      | Measure     |
| Rollback duration    | Measure      | Measure     |
| Log generation       | Measure      | Measure     |
| Version-store growth | Measure      | Measure     |
| Cleanup duration     | Measure      | Measure     |

Use equivalent initial data, workload, indexes and storage conditions.

Do not assume the benefit is identical for every operation type.

## **14.18 Laboratory 08 — PostgreSQL WAL amplification**

```
CREATE TABLE l30_accounts (
    account_id BIGINT PRIMARY KEY,
    balance_units BIGINT NOT NULL
);

INSERT INTO l30_accounts
SELECT id, 100000
FROM generate_series(1, 100000) AS id;
```

Capture:

```
SELECT pg_current_wal_insert_lsn();
```

Perform:

```
UPDATE l30_accounts
SET balance_units = balance_units + 1
WHERE account_id <= 10000;
```

Capture the ending LSN and calculate the difference:

```
SELECT pg_wal_lsn_diff(
    'ENDING_LSN'::pg_lsn,
    'STARTING_LSN'::pg_lsn
);
```

Replace the placeholders with actual captured values.

Repeat with:

- An additional index on `balance_units`.
- Different update batch sizes.
- A controlled checkpoint before the update.
- Applicable WAL compression settings.

The LSN difference measures cluster-wide WAL progression, so isolate concurrent workloads when attributing it to a particular query.

## **14.19 Laboratory 09 — PostgreSQL crash recovery**

Use a disposable PostgreSQL instance, not a production or shared server.

1. Create a table and commit known records.
2. Start another transaction and leave its changes uncommitted.
3. Stop the isolated instance using immediate shutdown.
4. Restart it.
5. Verify that committed records survive and uncommitted changes are not visible.

Example commands for a dedicated test cluster:

```
pg_ctl -D /path/to/disposable-cluster \
  stop -m immediate
```

```
pg_ctl -D /path/to/disposable-cluster \
  start
```

Inspect server logs for recovery start, redo progress and readiness.

Immediate shutdown is intentionally disruptive and should only be used against a confirmed disposable test cluster.

## **14.20 Laboratory 10 — InnoDB redo and undo observation**

Create:

```
CREATE TABLE l30_accounts (
    account_id BIGINT PRIMARY KEY,
    balance_units BIGINT NOT NULL
) ENGINE=InnoDB;

INSERT INTO l30_accounts
VALUES
    (101, 100000),
    (202, 50000);
```

Session A:

```
START TRANSACTION;

UPDATE l30_accounts
SET balance_units = balance_units - 10000
WHERE account_id = 101;
```

Session B:

```
SHOW ENGINE INNODB STATUS;
```

Inspect active transactions, undo information and redo progress.

Then in Session A:

```
ROLLBACK;
```

Verify:

```
SELECT *
FROM l30_accounts;
```

Repeat with a much larger dataset and measure rollback duration and log-generation behavior.

The SQL laboratories and standalone benchmark scripts above have not been executed against live database engines in this session. Their outcomes are expected observations, not measured results.

# **15. Enterprise banking recovery architecture**

## **15.1 The ambiguous commit problem**

One of the most important real-world consequences of WAL durability is that the database can successfully commit a transaction without the client receiving the success response.

Persistent WALDatabasePayment applicationPersistent WALDatabasePayment application#chatgpt-mermaid-\_r_5o3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5o3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5o3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5o3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5o3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5o3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5o3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5o3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5o3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5o3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5o3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5o3\_ p{margin:0;}#chatgpt-mermaid-\_r_5o3\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_5o3\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5o3\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o3\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5o3\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5o3\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5o3\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5o3\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5o3\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5o3\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_5o3\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5o3\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_5o3\_ .labelText,#chatgpt-mermaid-\_r_5o3\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5o3\_ .loopText,#chatgpt-mermaid-\_r_5o3\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5o3\_ .sectionTitle,#chatgpt-mermaid-\_r_5o3\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_5o3\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_5o3\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5o3\_ .noteText,#chatgpt-mermaid-\_r_5o3\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5o3\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5o3\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5o3\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_5o3\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5o3\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5o3\_ .actor-man circle,#chatgpt-mermaid-\_r_5o3\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_5o3\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5o3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5o3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5o3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5o3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5o3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5o3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction committedOutcome unknownTransfer request PAY-101Persist commit recordDurableConnection lost before response

The application sees a timeout.

But the database has committed the payment.

If the application blindly retries the same debit as a new payment, the customer may be charged twice.

## **15.2 Durable idempotency keys**

The payment identity must be part of the same durable transaction as the financial effects.

```
CREATE TABLE payment_operations (
    operation_id VARCHAR(100) PRIMARY KEY,
    source_account_id BIGINT NOT NULL,
    target_account_id BIGINT NOT NULL,
    amount_units BIGINT NOT NULL,
    status VARCHAR(30) NOT NULL
);
```

Conceptual processing:

\#chatgpt-mermaid-\_r_5o9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5o9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5o9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5o9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5o9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5o9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5o9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5o9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5o9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5o9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5o9\_ p{margin:0;}#chatgpt-mermaid-\_r_5o9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5o9\_ .label text,#chatgpt-mermaid-\_r_5o9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ .node rect,#chatgpt-mermaid-\_r_5o9\_ .node circle,#chatgpt-mermaid-\_r_5o9\_ .node ellipse,#chatgpt-mermaid-\_r_5o9\_ .node polygon,#chatgpt-mermaid-\_r_5o9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .rough-node .label text,#chatgpt-mermaid-\_r_5o9\_ .node .label text,#chatgpt-mermaid-\_r_5o9\_ .image-shape .label,#chatgpt-mermaid-\_r_5o9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5o9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .rough-node .label,#chatgpt-mermaid-\_r_5o9\_ .node .label,#chatgpt-mermaid-\_r_5o9\_ .image-shape .label,#chatgpt-mermaid-\_r_5o9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5o9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5o9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5o9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5o9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5o9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5o9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5o9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5o9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5o9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5o9\_ .icon-shape,#chatgpt-mermaid-\_r_5o9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5o9\_ .icon-shape p,#chatgpt-mermaid-\_r_5o9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5o9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5o9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5o9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5o9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5o9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5o9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5o9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5o9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5o9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5o9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5o9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5o9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5o9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5o9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5o9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .node rect,#chatgpt-mermaid-\_r_5o9\_ .node circle,#chatgpt-mermaid-\_r_5o9\_ .node ellipse,#chatgpt-mermaid-\_r_5o9\_ .node polygon,#chatgpt-mermaid-\_r_5o9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5o9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5o9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5o9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5o9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5o9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive payment operationIDBegin database transactionReserve unique operation IDAlready exists?Resolve existing operationoutcomeAcquire account locksValidate financial invariantsPersist debit and creditPersist operation outcomeDurable commitReturn payment resultYesNo

After an ambiguous commit outcome, the application should query or retry using the same durable operation identity.

A robust implementation must also handle concurrent duplicate requests, validate that repeated requests have matching payloads and use appropriate transaction visibility.

## **15.3 Transactional outbox**

A banking application often needs to update its database and publish an event.

Unsafe design:

```
Commit ledger transaction
    ↓
Publish payment event
```

A crash between the two operations leaves a committed payment without its corresponding event.

The transactional outbox solves the local atomicity problem:

```
One database transaction
    ├── Payment record
    ├── Debit ledger entry
    ├── Credit ledger entry
    └── Outbox event
```

All four become durable together.

A separate publisher reads committed outbox records and delivers them to the messaging platform.

\#chatgpt-mermaid-\_r_5oi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5oi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5oi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5oi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5oi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5oi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5oi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5oi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5oi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5oi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5oi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5oi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5oi\_ p{margin:0;}#chatgpt-mermaid-\_r_5oi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5oi\_ .label text,#chatgpt-mermaid-\_r_5oi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ .node rect,#chatgpt-mermaid-\_r_5oi\_ .node circle,#chatgpt-mermaid-\_r_5oi\_ .node ellipse,#chatgpt-mermaid-\_r_5oi\_ .node polygon,#chatgpt-mermaid-\_r_5oi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .rough-node .label text,#chatgpt-mermaid-\_r_5oi\_ .node .label text,#chatgpt-mermaid-\_r_5oi\_ .image-shape .label,#chatgpt-mermaid-\_r_5oi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5oi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .rough-node .label,#chatgpt-mermaid-\_r_5oi\_ .node .label,#chatgpt-mermaid-\_r_5oi\_ .image-shape .label,#chatgpt-mermaid-\_r_5oi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5oi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5oi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5oi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5oi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5oi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5oi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5oi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5oi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5oi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5oi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5oi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5oi\_ .icon-shape,#chatgpt-mermaid-\_r_5oi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5oi\_ .icon-shape p,#chatgpt-mermaid-\_r_5oi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5oi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5oi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5oi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5oi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5oi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5oi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5oi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5oi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5oi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5oi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5oi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5oi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5oi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .node rect,#chatgpt-mermaid-\_r_5oi\_ .node circle,#chatgpt-mermaid-\_r_5oi\_ .node ellipse,#chatgpt-mermaid-\_r_5oi\_ .node polygon,#chatgpt-mermaid-\_r_5oi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5oi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5oi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5oi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5oi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5oi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment APIDatabase transactionLedger entriesOutbox recordDurable WAL commitOutbox publisherMessage brokerIdempotent consumer

The outbox does not inherently provide exactly-once external delivery. The publisher and consumer still need duplicate-handling and recovery mechanisms.

## **15.4 Double-entry ledger invariants**

For every balanced journal transaction:

\\[ \sum\_{i=1}^{n}Debit_i = \sum\_{i=1}^{n}Credit_i \\]

WAL ensures that committed database effects can survive a crash.

It does not independently verify that the business transaction is financially correct.

A durable but incorrect ledger transaction is still incorrect.

The complete architecture requires:

| Layer               | Responsibility                             |
| ------------------- | ------------------------------------------ |
| Domain model        | Accounting rules                           |
| Validation          | Amounts, currency and business constraints |
| Transaction manager | Atomicity                                  |
| Locking/MVCC        | Concurrent correctness                     |
| WAL                 | Durability                                 |
| Recovery manager    | Crash consistency                          |
| Idempotency         | Duplicate operation prevention             |
| Reconciliation      | Detect discrepancies                       |
| Backup/replication  | Broader failure protection                 |

## **15.5 Banking case study — Log throughput bottleneck**

Suppose a payment platform processes:

| Metric                     | Assumption        |
| -------------------------- | ----------------- |
| Incoming workload          | 15,000 TPS        |
| Average log generation     | 3 KiB/transaction |
| Mean durable flush latency | 2 ms              |
| Average group commit size  | 20 transactions   |

Required WAL bandwidth:

\\[ 15000\times3072 =46,080,000\text{ bytes/s} \\]

Approximately 43.95 MiB/s.

Idealized flush-limited capacity:

\\[ \frac{20}{0.002}=10,000\text{ TPS} \\]

The workload exceeds that simplified capacity by 5,000 TPS.

Incoming payment rate

# **15,000 TPS**

Modeled flush capacity

# **10,000 TPS**

Required WAL bandwidth

# **43.95 MiB/s**

Demand / modeled capacity

# **150%**

Possible improvements:

| Strategy                        | Benefit                         | Trade-off                 |
| ------------------------------- | ------------------------------- | ------------------------- |
| Lower log flush latency         | Faster durable commits          | Storage cost              |
| More effective group commit     | Amortized synchronization       | Potential batching delay  |
| Remove redundant indexes        | Less log generation             | Read-performance impact   |
| Reduce unnecessary updates      | Less write amplification        | Application changes       |
| Batch compatible operations     | Fewer commit boundaries         | Larger failure/lock scope |
| Partition independent workloads | Distribute persistence pressure | Architectural complexity  |

Disabling durable commits is not an appropriate default solution for authoritative financial transactions.

## **15.6 Banking case study — Replication consumer outage**

Assume WAL generation is 60 MiB/s.

A CDC consumer becomes unavailable for two hours, and its recovery position prevents log removal.

\\[ V=60\times7200 \\]

\\[ V=421.875\text{ GiB} \\]

If only 200 GiB of additional usable log storage remains, the estimated exhaustion time is:

\\[ T=\frac{200\times1024}{60} \\]

\\[ T\approx3413.3\text{ seconds} \\]

Approximately 56.9 minutes.

### **WAL retention exhaustion calculator**

WAL generation**60 MiB/s**

Effective log release rate**0 MiB/s**

Additional usable capacity**200 GiB**

Net retained-log growth

# **60 MiB/s**

Estimated time to exhaustion

# **56.9 min**

Assumes constant rates and that the consumer is the effective retention bottleneck. Other recovery dependencies can prevent log release.

Production alerting should incorporate the rate of log growth and estimated time to exhaustion, rather than relying exclusively on a fixed percentage-full threshold.

## **15.7 Recovery troubleshooting decision tree**

\#chatgpt-mermaid-\_r_5p0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5p0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5p0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5p0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_5p0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5p0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5p0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5p0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5p0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5p0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5p0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5p0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5p0\_ p{margin:0;}#chatgpt-mermaid-\_r_5p0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5p0\_ .label text,#chatgpt-mermaid-\_r_5p0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ .node rect,#chatgpt-mermaid-\_r_5p0\_ .node circle,#chatgpt-mermaid-\_r_5p0\_ .node ellipse,#chatgpt-mermaid-\_r_5p0\_ .node polygon,#chatgpt-mermaid-\_r_5p0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .rough-node .label text,#chatgpt-mermaid-\_r_5p0\_ .node .label text,#chatgpt-mermaid-\_r_5p0\_ .image-shape .label,#chatgpt-mermaid-\_r_5p0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5p0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .rough-node .label,#chatgpt-mermaid-\_r_5p0\_ .node .label,#chatgpt-mermaid-\_r_5p0\_ .image-shape .label,#chatgpt-mermaid-\_r_5p0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5p0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5p0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5p0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5p0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_5p0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5p0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5p0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5p0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_5p0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5p0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_5p0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5p0\_ .icon-shape,#chatgpt-mermaid-\_r_5p0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_5p0\_ .icon-shape p,#chatgpt-mermaid-\_r_5p0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_5p0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5p0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_5p0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5p0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5p0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5p0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5p0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5p0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5p0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_5p0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5p0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5p0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .node rect,#chatgpt-mermaid-\_r_5p0\_ .node circle,#chatgpt-mermaid-\_r_5p0\_ .node ellipse,#chatgpt-mermaid-\_r_5p0\_ .node polygon,#chatgpt-mermaid-\_r_5p0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5p0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5p0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5p0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5p0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_5p0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database write latencyincreasesLog-related waits increasing?Investigate execution locksCPU and data I/OLog flush latency high?Investigate storage and syncbehaviorLog generation excessive?Inspect writes indexes andtransaction batchingLog capacity pressure?Identify checkpoint orretention blockerInvestigate logsynchronization andreplicationConsumer or backupdelayed?Restore consumer or backupprogressInvestigate dirty-page andtransaction progressNoYesYesNoYesNoYesNoYesNo

## **15.8 Production engineering decision matrix**

| Requirement                     | Preferred starting design                                |
| ------------------------------- | -------------------------------------------------------- |
| Authoritative financial commit  | Fully durable transaction                                |
| High commit throughput          | Group commit and low-latency log storage                 |
| Crash-consistent page writeback | WAL-before-data ordering                                 |
| Large transactions              | Appropriate recovery and version-management architecture |
| Fast recovery                   | Measured checkpoint and recovery tuning                  |
| Torn-page protection            | Engine-supported page protection                         |
| Point-in-time recovery          | Validated backups and retained recovery logs             |
| Unknown commit outcome          | Durable idempotency identity                             |
| Database and event consistency  | Transactional outbox                                     |
| Regional zero-loss objective    | Suitable synchronous replication architecture            |
| Detect log exhaustion early     | Capacity and retention-rate monitoring                   |
| Validate durability             | Controlled crash and restore exercises                   |

## **15.9 Common recovery anti-patterns**

| Anti-pattern                        | Consequence                             |
| ----------------------------------- | --------------------------------------- |
| Treating `write()` as durable       | Acknowledged data may be lost           |
| Treating `flush()` as fsync         | OS cache may remain volatile            |
| Persisting dirty pages before WAL   | Unrecoverable state                     |
| Acknowledging commit too early      | Durability violation                    |
| Replaying relative updates blindly  | Duplicate effects                       |
| Ignoring pageLSN                    | Older records can overwrite newer state |
| Undoing compensation records        | Incorrect repeated recovery             |
| Assuming checksums repair data      | Corruption remains                      |
| Treating checkpoints as backups     | Insufficient disaster recovery          |
| Deleting WAL to free disk space     | Broken recovery or replication          |
| Repeatedly shrinking active logs    | Growth and operational overhead         |
| Disabling fsync for financial OLTP  | Crash consistency risk                  |
| Retrying ambiguous payments blindly | Duplicate financial effects             |
| Assuming MVCC provides durability   | Committed memory state may disappear    |
| Testing only graceful shutdown      | Crash recovery remains unvalidated      |

## **15.10 Production readiness checklist**

**Recovery architecture readiness**

0 / 18

Commit acknowledgment follows the required durability boundary.

Storage synchronization guarantees have been validated.

WAL-before-data ordering is enforced.

Recovery operations are safe across repeated restarts.

Torn-page protection and checksums are configured appropriately.

Transaction log and data-file latency are monitored separately.

WAL generation rates and peak workload are measured.

Log retention dependencies are observable.

Checkpoint behavior is aligned with recovery objectives.

Backup chains and point-in-time restores are tested.

Replication and CDC retention risks are monitored.

Ambiguous commit outcomes have an idempotency strategy.

Financial invariants survive concurrent operations and recovery.

Crash injection covers critical persistence boundaries.

Recovery time is measured using realistic database sizes.

Power-loss and storage-failure assumptions are documented.

Recovery runbooks and operational escalation paths exist.

Durability configuration changes require explicit review.

This is an implementation and production-readiness checklist, not a knowledge assessment.

## **15.11 Architecture Decision Record**

**ADR-MINIDB-010 — Persistent WAL and redo-only transaction recovery**

| Field                            | Decision                                                               |
| -------------------------------- | ---------------------------------------------------------------------- |
| Status                           | Accepted for educational implementation                                |
| Context                          | MiniDB v0.9 loses committed memory state after a process crash         |
| Recovery policy                  | NO-STEAL / NO-FORCE                                                    |
| Logging granularity              | Complete committed transaction write set                               |
| Record format                    | Length, CRC32 and JSON payload                                         |
| LSN                              | Byte offset                                                            |
| Commit ordering                  | Validate, persist, publish, release                                    |
| Persistence mechanism            | fsync                                                                  |
| Recovery strategy                | Rebuild committed MVCC state from WAL                                  |
| Uncommitted transaction handling | Discard private write sets                                             |
| Interrupted append               | Remove incomplete final frame                                          |
| Corruption handling              | Reject invalid checksummed records                                     |
| Persistence failure              | Fail-stop and reopen                                                   |
| Concurrent access                | Single database process with advisory file locking                     |
| Checkpointing                    | Deferred                                                               |
| Full ARIES integration           | Deferred                                                               |
| Validation                       | 26 passing automated tests                                             |
| Primary trade-off                | Simpler correctness model at the expense of scalability and log growth |

# **16. References, summary and next lesson**

## **16.1 Foundational research**

| Reference                                                                                                                                      | Contribution                                        |
| ---------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| Mohan et al., *ARIES: A Transaction Recovery Method Supporting Fine-Granularity Locking and Partial Rollbacks Using Write-Ahead Logging*, 1992 | Analysis, redo, undo, CLRs and repeating history    |
| Gray and Reuter, *Transaction Processing: Concepts and Techniques*, 1992                                                                       | Transaction processing and recovery architecture    |
| Bernstein, Hadzilacos and Goodman, *Concurrency Control and Recovery in Database Systems*, 1987                                                | Formal concurrency and recovery foundations         |
| Härder and Reuter, *Principles of Transaction-Oriented Database Recovery*, 1983                                                                | Recovery taxonomy and persistence policies          |
| Kleppmann, *Designing Data-Intensive Applications*                                                                                             | Distributed durability, replication and consistency |

The original [ARIES research paper](https://doi.org/10.1145/128765.128770?utm_source=chatgpt.com) is particularly important for this lesson.

## **16.2 Official SQL Server references**

| Documentation                                                                                                                                                                                       | Subject                          |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------- |
| [Transaction log architecture and management guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com) | Log structure, VLFs and recovery |
| [The transaction log](https://learn.microsoft.com/en-us/sql/relational-databases/logs/the-transaction-log-sql-server?utm_source=chatgpt.com)                                                        | Transaction log responsibilities |
| [Accelerated Database Recovery concepts](https://learn.microsoft.com/en-us/sql/relational-databases/accelerated-database-recovery-concepts?utm_source=chatgpt.com)                                  | ADR architecture                 |
| [Recovery models](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/recovery-models-sql-server?utm_source=chatgpt.com)                                                      | SIMPLE, FULL and BULK_LOGGED     |
| [Control transaction durability](https://learn.microsoft.com/en-us/sql/relational-databases/logs/control-transaction-durability?utm_source=chatgpt.com)                                             | Delayed durability               |
| [Database checkpoints](https://learn.microsoft.com/en-us/sql/relational-databases/logs/database-checkpoints-sql-server?utm_source=chatgpt.com)                                                      | Checkpoint architecture          |
| [sys.dm_db_log_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-log-stats-transact-sql?utm_source=chatgpt.com)                           | Log diagnostics                  |

## **16.3 Official PostgreSQL references**

| Documentation                                                                                                        | Subject                   |
| -------------------------------------------------------------------------------------------------------------------- | ------------------------- |
| [Write-ahead logging](https://www.postgresql.org/docs/18/wal-intro.html?utm_source=chatgpt.com)                      | WAL principles            |
| [WAL reliability](https://www.postgresql.org/docs/18/wal-reliability.html?utm_source=chatgpt.com)                    | Storage durability        |
| [WAL configuration](https://www.postgresql.org/docs/18/wal-configuration.html?utm_source=chatgpt.com)                | Checkpoint and WAL tuning |
| [WAL runtime settings](https://www.postgresql.org/docs/18/runtime-config-wal.html?utm_source=chatgpt.com)            | Durability configuration  |
| [Continuous archiving and PITR](https://www.postgresql.org/docs/18/continuous-archiving.html?utm_source=chatgpt.com) | Restore architecture      |
| [Monitoring statistics](https://www.postgresql.org/docs/18/monitoring-stats.html?utm_source=chatgpt.com)             | WAL and I/O diagnostics   |
| [pg_waldump](https://www.postgresql.org/docs/18/pgwaldump.html?utm_source=chatgpt.com)                               | WAL inspection            |
| [PostgreSQL source repository](https://github.com/postgres/postgres/tree/REL_18_STABLE?utm_source=chatgpt.com)       | Source investigation      |

## **16.4 Official MySQL references**

| Documentation                                                                                                                        | Subject                       |
| ------------------------------------------------------------------------------------------------------------------------------------ | ----------------------------- |
| [InnoDB redo log](https://dev.mysql.com/doc/refman/8.4/en/innodb-redo-log.html?utm_source=chatgpt.com)                               | Redo architecture             |
| [InnoDB undo logs](https://dev.mysql.com/doc/refman/8.4/en/innodb-undo-logs.html?utm_source=chatgpt.com)                             | Undo and version history      |
| [InnoDB recovery](https://dev.mysql.com/doc/refman/8.4/en/innodb-recovery.html?utm_source=chatgpt.com)                               | Crash recovery                |
| [Doublewrite buffer](https://dev.mysql.com/doc/refman/8.4/en/innodb-doublewrite-buffer.html?utm_source=chatgpt.com)                  | Partial-page-write protection |
| [InnoDB checkpoints](https://dev.mysql.com/doc/refman/8.4/en/innodb-checkpoints.html?utm_source=chatgpt.com)                         | Checkpoint progress           |
| [InnoDB startup options and system variables](https://dev.mysql.com/doc/refman/8.4/en/innodb-parameters.html?utm_source=chatgpt.com) | Durability configuration      |
| [MySQL binary log](https://dev.mysql.com/doc/refman/8.4/en/binary-log.html?utm_source=chatgpt.com)                                   | Replication and PITR          |
| [MySQL source repository](https://github.com/mysql/mysql-server?utm_source=chatgpt.com)                                              | Source investigation          |

The references are provided for further study. I have not independently revalidated every documentation link, version-specific field or source-code symbol against the live repositories during this lesson.

The MiniDB implementation and its 26 test results were actually executed. The database-engine laboratories, mathematical models and performance examples are illustrative or expected results unless explicitly identified otherwise.

## **16.5 Complete recovery mental model**

Conceptual responsibilities, not a strict chronological sequence for every page write or checkpoint.

## **16.6 Essential engineering conclusions**

| Concept        | Principle to retain                                        |
| -------------- | ---------------------------------------------------------- |
| WAL            | Persist recovery information before dependent data pages   |
| Durable commit | Persist required commit information before acknowledgment  |
| LSN            | Ordered recovery-log position                              |
| pageLSN        | Latest relevant logged change reflected in a page          |
| recLSN         | Earliest potentially unpersisted change for a dirty page   |
| prevLSN        | Backward transaction-log chain                             |
| STEAL          | Uncommitted physical changes may reach storage             |
| NO-FORCE       | Commit need not persist every modified data page           |
| ARIES analysis | Reconstruct recovery metadata                              |
| ARIES redo     | Repeat relevant history                                    |
| ARIES undo     | Reverse incomplete transactions                            |
| CLR            | Make compensation recoverable                              |
| undoNextLSN    | Continue undo without repeating compensated work           |
| Checkpoint     | Coordinate and describe recovery progress                  |
| Group commit   | Share durable flush cost                                   |
| Checksum       | Detect corruption                                          |
| Idempotency    | Protect against repeated operations and ambiguous outcomes |

The most important distinction from Lessons 28–30 is:

**MVCC determines what transactions can see. Locks determine which conflicting operations can proceed. Latches protect physical structures. WAL and recovery determine what survives a crash.**

All four mechanisms must work together.

# **Phase 02 — Learning progress**

**Advanced Database Internals Engineering**

10 / 12 lessons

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

31

Database CPU & Hardware Optimization

Next

32

Build a Mini Relational Database Engine

Phase 02 coverage

# **83.3%**

Master curriculum coverage

# **30 / 104**

28.8%

Progress represents lesson coverage, not assessed mastery or completion of every implementation laboratory.

# **Next lesson — Lesson 31**

Phase 02 · Advanced Database Internals Engineering

# **Database CPU & Hardware Optimization**

We have now covered the major functional subsystems of a relational database engine, including persistence and recovery.

The next step is understanding why logically correct database algorithms can have radically different performance characteristics on modern hardware.

CPU microarchitecture

L1, L2 and L3 caches

Memory hierarchy

Branch prediction

Instruction-level parallelism

SIMD and vectorization

NUMA architecture

Cache coherence

False sharing

TLB and huge pages

Hardware performance counters

MiniDB v0.10 → v0.11

**Reusable lesson prompt**

Start Lesson 31 — Database CPU & Hardware Optimization. Continue Phase 02 Advanced Database Internals Engineering with SQL Server, PostgreSQL and MySQL InnoDB hardware-aware database execution, CPU microarchitecture, instruction pipelines, superscalar and out-of-order execution, instruction-level parallelism, branch prediction and misprediction, L1/L2/L3 caches, cache lines, spatial and temporal locality, cache misses, cache coherence, MESI, false sharing, memory hierarchy, memory bandwidth and latency, NUMA architecture, remote memory access, TLB, huge pages, memory alignment, prefetching, SIMD, vectorized query execution, row-oriented versus column-oriented processing, AoS versus SoA, branchless algorithms, hash-table locality, cache-conscious B-trees, hardware-aware sorting and joins, atomic operations, spinlock contention, CPU scheduling, hardware performance counters, Linux perf, flame graphs, roofline model, Amdahl's Law, detailed mathematics, internal diagrams, source-code investigation, execution plan and wait-statistics correlation, Python and native-code benchmarks extending MiniDB v0.10 into v0.11, enterprise banking scenarios and practical laboratories. No knowledge assessment.

&#x20;Copy promptStart Lesson 31&#x20;
