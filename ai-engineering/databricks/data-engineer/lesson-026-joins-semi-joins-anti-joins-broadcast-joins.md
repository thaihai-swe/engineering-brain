# **Lesson 26 — Delta Lake Fundamentals & Transaction Log Architecture**

## **Phase 05 — Delta Lake Engineering**

In Phase 04, we investigated how Spark transforms, validates, joins and aggregates data. We now move from the distributed computation layer to the **transactional storage layer**.

Apache Spark provides the computation engine. Parquet provides a columnar file format. Delta Lake provides a transactional table abstraction over data files.

The fundamental engineering question of this lesson is:

**How can a collection of independently stored files behave like a reliable, versioned, transactional database table?**

We continue our established teaching sequence with Lesson 26, rather than claiming that this is the canonical numbering of the original 80-lesson roadmap.

# **1. Learning objectives and transactional storage foundations**

## **1.1 Learning objectives**

| Engineering domain    | Required competency                                         |
| --------------------- | ----------------------------------------------------------- |
| Storage architecture  | Understand the limitations of ordinary Parquet tables       |
| Transactional formats | Distinguish file formats from table formats                 |
| ACID                  | Understand atomicity, consistency, isolation and durability |
| Transaction log       | Understand `_delta_log` and transaction actions             |
| Snapshot management   | Reconstruct logical table state                             |
| Concurrency           | Understand optimistic concurrency control                   |
| Checkpoints           | Understand accelerated snapshot reconstruction              |
| Protocol              | Understand reader and writer compatibility                  |
| Schema management     | Distinguish enforcement from evolution                      |
| Time travel           | Query historical table versions                             |
| Recovery              | Handle incomplete writes and ambiguous commits              |
| Idempotency           | Prevent duplicate logical writes                            |
| Financial correctness | Preserve exact banking reconciliation                       |
| Storage performance   | Understand file statistics and metadata pruning             |

## **1.2 The evolution of analytical storage**

**Traditional relational database**

Storage engine, transaction manager, indexes, recovery log

**Cloud object storage**

Durable objects, scalable capacity, independent files

**Parquet**

Columnar encoding, compression, row groups and statistics

**Delta Lake**

Versioned table metadata, transactional commits and snapshots

**Databricks Lakehouse**

Transactional storage, distributed computation and governance

These layers solve different problems. Delta Lake does not replace Parquet encoding, and Parquet does not independently provide Delta Lake transaction semantics.

## **1.3 File format versus table format**

| Capability                    | Parquet file              | Delta table             |
| ----------------------------- | ------------------------- | ----------------------- |
| Columnar storage              | Yes                       | Uses Parquet data files |
| Compression                   | Yes                       | Through data files      |
| File-level metadata           | Yes                       | Yes                     |
| Multi-file atomic commits     | No                        | Yes                     |
| Table versioning              | No                        | Yes                     |
| Snapshot reconstruction       | No                        | Yes                     |
| Concurrent-write coordination | No                        | Yes                     |
| Historical table queries      | No native table mechanism | Time travel             |
| Table-wide schema enforcement | No                        | Yes                     |
| Logical file removal          | No                        | Yes                     |

A Parquet file understands its own contents. A Delta table understands which files collectively represent a particular committed table state.

# **2. Limitations of ordinary Parquet data lakes**

## **2.1 A Parquet directory is not a transactional table**

Consider an ordinary banking dataset:

```plaintext
transactions/
├── part-00000.parquet
├── part-00001.parquet
├── part-00002.parquet
└── part-00003.parquet
```

A reader typically discovers files, reads their metadata and constructs a scan plan.

```python
transactions = spark.read.parquet(
    "/Volumes/workspace/banking_bronze/raw_transactions"
)
```

But where is the authoritative record describing:

- Which files belong to the current committed table?
- Which files were removed by a previous update?
- Whether a multi-file write completed successfully?
- Which schema version applies?
- Whether another writer modified the same data?
- Which files belonged to yesterday's table state?

An ordinary Parquet directory does not independently answer these questions.

## **2.2 Partial-write failure**

Suppose a banking pipeline replaces two files with three newly generated files.

Even if individual object writes are atomic, that does not establish atomicity across multiple objects.

A transactional table format introduces a separate publication mechanism.

## **2.3 Logical publication**

With Delta Lake, a writer can generate new data files without immediately making them part of the committed table.

```plaintext
Step 1: Write new data files C, D, E

Step 2: Prepare transaction actions

        REMOVE A
        REMOVE B
        ADD C
        ADD D
        ADD E

Step 3: Atomically publish the commit

Step 4: Readers discover the new snapshot
```

Before the commit, the old snapshot remains authoritative.

After the commit, the new snapshot becomes authoritative.

This separation between physical file creation and logical publication is one of the most important architectural properties of Delta Lake.

## **2.4 Lost-update problem**

Suppose an account contains SGD 1,000.

Two writers concurrently read that state.

| Operation                       | Writer A | Writer B |
| ------------------------------- | -------- | -------- |
| Read original balance           | 1,000    | 1,000    |
| Intended movement               | +100     | −50      |
| Independently calculated result | 1,100    | 950      |

The correct combined result is:

\\[ 1000+100-50=1050 \\]

Without appropriate concurrency control, the final published result might be 1,100 or 950.

A transactional table must coordinate conflicting modifications rather than silently accepting lost updates.

Delta Lake supplies concurrency-control mechanisms, although application-level financial invariants still require explicit enforcement.

# **3. Delta Lake architecture and ACID guarantees**

## **3.1 Internal architecture**

SQL and DataFrame APIsSpark and Delta integrationTransaction managerSnapshot managerConflict detectionCommit publicationTransaction log replayCheckpoint loadingObject storage transactionlogActive file setParquet scanPhysical data files

The principal architectural elements are:

| Component           | Responsibility                           |
| ------------------- | ---------------------------------------- |
| Data files          | Store table records                      |
| Transaction log     | Record committed table changes           |
| Snapshot            | Represent a consistent table version     |
| Transaction manager | Prepare and validate modifications       |
| Commit mechanism    | Publish a new version atomically         |
| Checkpoint          | Materialize accumulated metadata state   |
| Protocol            | Define reader and writer requirements    |
| Query engine        | Read and transform the selected snapshot |

## **3.2 Physical directory structure**

A simplified Delta table might contain:

```plaintext
banking_transactions/
│
├── part-00000-a.parquet
├── part-00001-b.parquet
├── part-00002-c.parquet
├── part-00003-d.parquet
│
└── _delta_log/
    ├── 00000000000000000000.json
    ├── 00000000000000000001.json
    ├── 00000000000000000002.json
    ├── ...
    ├── 00000000000000000010.checkpoint.parquet
    └── _last_checkpoint
```

Modern Delta features can introduce additional log artifacts, checkpoint formats, sidecar files, deletion vectors and commit-coordination mechanisms.

The directory above represents the classic architecture.

## **3.3 ACID guarantees**

### **Atomicity**

A transaction becomes visible as a committed unit.

For a transaction containing actions:

\\[ T=\\{a_1,a_2,\ldots,a_n\\} \\]

Readers observe the previous committed state or the new committed state, rather than an arbitrary subset of those actions.

### **Consistency**

A committed operation must satisfy the applicable table protocol and enforced constraints.

However, Delta Lake does not automatically guarantee every business invariant.

For example:

\\[ \sum Debits=\sum Credits \\]

is a financial invariant that generally requires explicit application or pipeline controls.

### **Isolation**

Readers operate against a consistent snapshot.

Concurrent writers are coordinated using optimistic concurrency control and applicable isolation rules.

### **Durability**

Committed table changes remain recoverable through the durable transaction log and referenced data files, subject to the guarantees of the storage and commit infrastructure.

## **3.4 ACID comparison with SQL Server**

| Property              | SQL Server                          | Delta Lake                                                     |
| --------------------- | ----------------------------------- | -------------------------------------------------------------- |
| Transaction unit      | Database transaction                | Delta table transaction                                        |
| Storage granularity   | Pages, rows and indexes             | Data files and associated metadata                             |
| Recovery metadata     | Database transaction log            | Table transaction log                                          |
| Concurrency           | Locks and row-versioning mechanisms | Optimistic concurrency control                                 |
| Historical visibility | Row versions where applicable       | Versioned table snapshots                                      |
| Physical modification | Page and row operations             | Often file replacement or supported deletion-vector mechanisms |
| Transaction scope     | Can span multiple tables            | Normally an individual Delta table commit                      |

Do not assume that a sequence of writes to Bronze, Silver and Gold tables forms one atomic transaction merely because each table uses Delta Lake.

Multi-table transactional capabilities, where available, require their own explicit support and configuration.

## **3.5 Snapshot isolation**

A reader selects version \\(v\\):

\\[ S_v=Snapshot(v) \\]

While that reader executes, another writer may publish:

\\[ S\_{v+1} \\]

The reader continues using its selected snapshot rather than automatically switching to the newer version midway through execution.

WriterTransaction logReaderWriterTransaction logReaderNew queries can resolve version 11Resolve version 10Snapshot 10Commit version 11Commit successfulContinue reading snapshot 10

This requires the historical data files referenced by the reader to remain available.

Retention and VACUUM policies must account for long-running readers.

# **4. Delta transaction log and action architecture**

## **4.1 Table versions**

A Delta table's initial committed version is normally version zero.

\\[ v\in\\{0,1,2,\ldots\\} \\]

Classic commit files use zero-padded, 20-digit version numbers.

```plaintext
00000000000000000000.json
00000000000000000001.json
00000000000000000002.json
```

A commit file contains newline-delimited JSON actions.

The transaction log is not simply a record of SQL statements. It records changes to the logical table state.

## **4.2 Transaction action types**

| Action           | Purpose                                                |
| ---------------- | ------------------------------------------------------ |
| `protocol`       | Required reader and writer capabilities                |
| `metaData`       | Schema, table identity, partitioning and configuration |
| `add`            | Introduce a logical data file                          |
| `remove`         | Remove a logical data file from the active snapshot    |
| `commitInfo`     | Commit provenance and operational information          |
| `txn`            | Application transaction identity and version           |
| `cdc`            | Change-data file information where applicable          |
| `domainMetadata` | Feature-specific domain metadata                       |

The exact permitted actions and fields depend on the protocol and enabled table features.

## **4.3 Protocol action**

Illustrative classic protocol:

```json
{
  "protocol": {
    "minReaderVersion": 1,
    "minWriterVersion": 2
  }
}
```

The protocol establishes the capabilities a client must support to safely read or write the table.

A newer protocol can introduce explicit reader and writer feature lists.

## **4.4 Metadata action**

Illustrative abbreviated metadata:

```json
{
  "metaData": {
    "id": "banking-table-identifier",
    "format": {
      "provider": "parquet",
      "options": {}
    },
    "schemaString": "{\"type\":\"struct\",\"fields\":[]}",
    "partitionColumns": [],
    "configuration": {}
  }
}
```

The empty field list is used only to illustrate the action structure.

A real banking table would include its complete schema, including transaction identity, monetary precision and temporal types.

Metadata can contain table identity, schema, partition columns, configuration, descriptive information and creation metadata.

## **4.5 AddFile action**

Illustrative example:

```json
{
  "add": {
    "path": "part-00000-a.parquet",
    "partitionValues": {
      "business_date": "2026-12-25"
    },
    "size": 1048576,
    "modificationTime": 1798156800000,
    "dataChange": true,
    "stats": "{\"numRecords\":10000}"
  }
}
```

The `add` action declares that a data file belongs to the logical table snapshot.

Depending on enabled features, it can also carry deletion-vector metadata and other file information.

## **4.6 RemoveFile action**

```json
{
  "remove": {
    "path": "part-00000-a.parquet",
    "deletionTimestamp": 1798243200000,
    "dataChange": true
  }
}
```

This removes the file from the current logical snapshot.

It does not necessarily delete the physical object immediately.

The removed-file metadata acts as a tombstone for relevant retention and transaction-processing purposes.

## **4.7 CommitInfo action**

```json
{
  "commitInfo": {
    "operation": "WRITE",
    "operationParameters": {
      "mode": "Append"
    },
    "readVersion": 5,
    "isolationLevel": "WriteSerializable",
    "isBlindAppend": true
  }
}
```

Commit provenance can support operational history and diagnostics.

Do not treat `commitInfo` as the sole source of authoritative table contents. The actual state changes are represented by the relevant transaction actions.

## **4.8 Application transaction action**

```json
{
  "txn": {
    "appId": "banking-cdc-ingestion",
    "version": 42
  }
}
```

The transaction identity allows a compatible writer to recognize an already processed application transaction.

This is important when a pipeline cannot determine whether its previous commit succeeded.

The application version is distinct from the Delta table version.

For example:

| Identifier                | Value |
| ------------------------- | ----- |
| Application batch version | 42    |
| Delta table version       | 187   |

Multiple applications may write to the same table, so these counters need not match.

## **4.9 Data-change flag**

The `dataChange` flag distinguishes logical data changes from certain physical reorganizations that preserve the logical records.

For example, compaction may replace several small files with one larger file without changing the underlying row population.

```plaintext
REMOVE A  dataChange=false
REMOVE B  dataChange=false
ADD C     dataChange=false
```

The flag must be used according to protocol semantics. Incorrectly marking a genuine data change as a physical reorganization can break incremental consumers.

# **5. Snapshot reconstruction and checkpoint architecture**

## **5.1 Mathematical table-state model**

For a simplified table without deletion vectors, let:

\\[ F_v=\text{active file set at version }v \\]

Let:

\\[ A_v=\text{files added by commit }v \\]

\\[ R_v=\text{files removed by commit }v \\]

Then:

\\[ F_v=(F\_{v-1}\setminus R_v)\cup A_v \\]

With initial state:

\\[ F\_{-1}=\varnothing \\]

The logical row population is:

\\[ Rows_v=\biguplus\_{f\in F_v}Rows(f) \\]

The multiset union matters because table rows can contain duplicate values.

Modern Delta features can require richer logical file identities and row-level deletion metadata. The simple file-set equation is an introductory model.

## **5.2 Interactive snapshot reconstruction**

### **Transaction-log replay simulator**

Selected table version

# **v2**

v0

v1

v2

v3

v4

Commit actions

**v0**

ADD A, B

**v1**

ADD C

**v2**

ADD D

REMOVE A

Physical files created through selected version

**A**

Removed

**B**

Active

**C**

Active

**D**

Active

Active files

# **3**

Physical files

# **4**

Removed files remain physically present in this model until an independent cleanup operation.

## **5.3 Snapshot reconstruction algorithm**

A simplified implementation:

```python
def reconstruct(commits, target_version):

    active = {}

    for version in range(target_version + 1):

        for action in commits[version]:

            if "add" in action:

                file = action["add"]
                active[file["path"]] = file

            elif "remove" in action:

                path = action["remove"]["path"]
                active.pop(path, None)

    return active
```

A complete Delta reader must also handle protocol compatibility, metadata, transaction identifiers, applicable tombstones, checkpoint formats, deletion vectors and other supported features.

## **5.4 Replay complexity**

Suppose a table has \\(V+1\\) committed versions, with \\(a_i\\) actions in version \\(i\\).

The total action-processing work for full replay is approximately:

\\[ W\_{full}=\sum\_{i=0}^{V}a_i \\]

If each version contains an average of \\(a\\) actions:

\\[ W\_{full}\approx(V+1)a \\]

As the transaction history grows, replaying every historical JSON commit becomes increasingly expensive.

This is the problem checkpoints address.

## **5.5 Checkpoint architecture**

A checkpoint materializes the accumulated table metadata state at a specific version.

Commit 0Commit 1...Commit 100Checkpoint 100Commit 101Commit 102Snapshot 102

To reconstruct version 102, a compatible reader can load checkpoint 100 and replay subsequent commits 101 and 102.

The checkpoint does not create a new logical table version.

## **5.6 Checkpoint Parquet files**

Classic checkpoints use Parquet to store transaction-state metadata efficiently.

They can include:

- Active file actions.
- Relevant remove actions.
- Current table metadata.
- Protocol information.
- Retained application transaction information.
- Other applicable protocol state.

A checkpoint contains metadata about the table, not a second complete copy of the banking transaction rows.

Modern checkpoint formats may use different top-level structures and sidecar files.

## **5.7 Checkpoint reconstruction cost**

Let \\(c\\) be the selected checkpoint version.

\\[ W\_{checkpoint} = W\_{load}(C_c) + \sum\_{i=c+1}^{V}a_i \\]

Where \\(W\_{load}(C_c)\\) represents the work required to read the checkpoint state.

Suppose:

```plaintext
Target version:             10,025
Checkpoint version:         10,000
Average actions per commit:     200
Checkpoint metadata actions: 50,000
```

Full replay:

\\[ W\_{full}=10026\times200 =2,005,200 \\]

Checkpoint-based replay:

\\[ W\_{checkpoint} \approx50000+25\times200 =55,000 \\]

Modeled action-processing ratio:

\\[ \frac{2,005,200}{55,000}\approx36.46 \\]

This is an illustrative work model, not an actual Delta benchmark.

## **5.8 Checkpoint cost calculator**

Latest table version: 10,000Modeled checkpoint interval: 100 commitsAverage actions per commit: 200Checkpoint metadata actions: 50,000

Full replay

**2,000,200**

Checkpoint-based replay

**50,000**

Modeled checkpoint version: 10,000. Actual costs depend on metadata size, storage access, serialization and reader implementation.

## **5.9 The&#x20;**`_last_checkpoint`**&#x20;file**

The `_last_checkpoint` artifact helps readers locate a recent checkpoint efficiently.

It is not a replacement for the transaction log.

Readers must account for stale, missing or otherwise unusable checkpoint hints according to the protocol and implementation.

# **6. Atomic commits, optimistic concurrency control and recovery**

## **6.1 Why Delta Lake uses optimistic concurrency control**

Traditional database engines frequently coordinate concurrent operations using locks, latches and row-versioning mechanisms.

In a distributed analytical environment, a transaction may involve thousands of tasks, millions of records and many independently written objects.

Holding exclusive locks throughout the entire computation would introduce substantial coordination costs.

Optimistic concurrency control (OCC) allows writers to perform much of their work independently, then validate whether their proposed changes can safely commit.

The general transaction lifecycle is:

1. **Read snapshot**

   Determine the table version, relevant files, metadata and predicates.
2. **Execute transformation**

   Use Spark to calculate the intended changes.
3. **Stage data files**

   Write new immutable physical data files.
4. **Validate conflicts**

   Investigate intervening commits and applicable isolation rules.
5. **Publish commit**

   Atomically establish the next committed table version.
6. **Return committed result**

   Make the new snapshot discoverable to subsequent readers.

## **6.2 Transaction-state model**

ReadingComputingFilesStagedValidatingCommittingAbortedCommittedOutcomeUnknownCompatibleConflictPublication succeedsVersion occupiedResponse lostCommit discoveredConfirmed unsuccessful

A transaction can fail before publication or encounter an ambiguous outcome after publication.

These are fundamentally different recovery scenarios.

## **6.3 Concurrent writers**

Suppose two writers start from version 10.

Writer BDelta transaction logWriter AWriter BDelta transaction logWriter Aalt[Changes compatible][Conflicting changes]Read snapshot 10Read snapshot 10Calculate and stage changesCalculate and stage changesAttempt commit 11Version 11 committedAttempt commit 11Version already existsInspect intervening commitValidate conflictsAttempt commit 12Version 12 committedAbort or recompute

An occupied commit version does not necessarily mean that the transaction must permanently fail.

The writer may inspect the intervening changes and retry at a newer version when the operation remains valid.

## **6.4 Read-set and write-set model**

Define:

\\[ R(T)=\text{data and predicates read by transaction }T \\]

\\[ W(T)=\text{logical changes proposed by }T \\]

For a concurrent transaction \\(U\\), a potential conflict exists when:

\\[ R(T)\cap W(U)\ne\varnothing \\]

or:

\\[ W(T)\cap W(U)\ne\varnothing \\]

This is a conceptual concurrency model.

Actual Delta conflict detection considers files, predicates, metadata, protocol changes, transaction identifiers, isolation level and enabled concurrency features.

## **6.5 Common conflict categories**

| Concurrent operations             | Potential conflict                               |
| --------------------------------- | ------------------------------------------------ |
| Append versus append              | Often compatible                                 |
| UPDATE versus UPDATE              | Overlapping affected data                        |
| DELETE versus UPDATE              | Conflicting affected records or files            |
| MERGE versus MERGE                | Overlapping target data                          |
| Metadata change versus write      | Schema or configuration incompatibility          |
| Protocol upgrade versus write     | Writer capability incompatibility                |
| Compaction versus mutation        | Depends on affected files and supported features |
| Duplicate application transaction | Application transaction identity conflict        |

Modern Databricks configurations can support row-level concurrency under particular conditions. Consequently, sharing a physical file does not always imply a conflict.

## **6.6 Isolation levels**

Delta Lake and Databricks support isolation behavior that depends on the implementation and configuration.

| Isolation concept  | Meaning                                                                         |
| ------------------ | ------------------------------------------------------------------------------- |
| Snapshot isolation | Read from a consistent committed snapshot                                       |
| WriteSerializable  | Committed writes satisfy the applicable serializability requirements for writes |
| Serializable       | Stronger serialization requirements for applicable read and write operations    |

WriteSerializable should not be interpreted as full serializable execution of every reader and writer across every table.

## **6.7 Atomic commit publication**

For classic filesystem-based Delta commits, a writer must publish a commit version using storage operations that provide the required guarantees.

A naive implementation is unsafe:

```python
if not commit_path.exists():

    commit_path.write_text(commit_json)
```

Two writers can both observe that the file does not exist.

This creates a time-of-check/time-of-use race.

The underlying storage integration must provide an appropriate atomic commit mechanism, such as exclusive creation, a compatible atomic publication operation or a supported commit coordinator.

Cloud object storage and local POSIX filesystems do not expose identical semantics.

## **6.8 Failure before commit**

Snapshot 10Write new data filesProcess failsNo committed version 11Snapshot 10 remains validUnreferenced physical files

Uncommitted data files may remain in storage, but they are not part of the committed table snapshot.

They require safe cleanup under the applicable retention rules.

## **6.9 Failure after commit**

Write data filesPublish version 11Response lostApplication retriesCheck transaction identityRecognize previous commit

The application must not assume that a timeout means the transaction failed.

Otherwise, an append operation can be executed twice.

## **6.10 Idempotency mathematics**

Let \\(T_b\\) represent the processing of application batch \\(b\\).

An idempotent operation satisfies:

\\[ T_b(T_b(S))=T_b(S) \\]

For a banking batch containing 100 transactions, retrying the same logical batch must not introduce another 100 transactions.

Application transaction identifiers, source transaction identities, version controls and durable checkpoints all contribute to replay safety.

These mechanisms are complementary rather than interchangeable.

# **7. File statistics, metadata pruning and storage performance**

## **7.1 File-level statistics**

A Delta `add` action can contain statistics describing its associated file.

```json
{
  "numRecords": 10000,
  "minValues": {
    "amount": 1.0000,
    "business_date": "2026-12-25"
  },
  "maxValues": {
    "amount": 999.0000,
    "business_date": "2026-12-25"
  },
  "nullCount": {
    "amount": 0
  }
}
```

This metadata allows compatible query engines to eliminate files that cannot contain matching records.

## **7.2 Data skipping**

Consider:

```sql
SELECT *
FROM banking_transactions
WHERE amount >= 1000;
```

Files A and B cannot satisfy the predicate. Files C and D remain candidates for scanning.

For a file \\(f\\) and predicate \\(x\ge q\\):

\\[ \max_f(x)\<q \implies Skip(f) \\]

For an equality predicate \\(x=q\\):

\\[ q<\min_f(x) \quad\lor\quad q>\max_f(x) \implies Skip(f) \\]

These are safe elimination conditions when the statistics are applicable and trustworthy.

## **7.3 Partition pruning versus data skipping**

| Optimization               | Metadata source                        | Elimination unit                                         |
| -------------------------- | -------------------------------------- | -------------------------------------------------------- |
| Partition pruning          | Partition values                       | Files belonging to excluded partitions                   |
| Delta data skipping        | Transaction-log statistics             | Data files                                               |
| Parquet predicate pushdown | Parquet metadata and supported filters | Row groups, pages or records depending on implementation |
| Column pruning             | Required query attributes              | Unnecessary columns                                      |
| Nested field pruning       | Required nested attributes             | Unnecessary nested fields                                |

These optimizations can operate together.

## **7.4 Scan reduction model**

Suppose a table contains:

```plaintext
Total files:         10,000
Average file size:   128 MiB
Candidate files:     250
```

Total table size:

\\[ 10000\times128=1280000\ MiB \\]

Candidate scan size:

\\[ 250\times128=32000\ MiB \\]

Potential file-level reduction:

\\[ 1-\frac{250}{10000}=97.5\\% \\]

Actual bytes read depend on column pruning, caching, compression and the underlying reader.

## **7.5 Interactive data-skipping calculator**

Physical data files: 10,000Average file size: 128 MiBFiles eliminated: 97%

Total data size

# **1250.00 GiB**

Candidate data size

# **37.50 GiB**

Remaining candidate files: 300Illustrative uniform-file-size model, not measured storage I/O.

## **7.6 Data clustering and statistics effectiveness**

Consider two physical layouts containing the same values.

**Unclustered files**

Predicate value ≥ 80: all four files remain candidates.

**Clustered files**

Predicate value ≥ 80: only files F3 and F4 remain candidates.

Clustering can make file-level minimum and maximum ranges more selective.

We will investigate compaction, clustering, Z-Ordering and liquid clustering in subsequent Delta Lake lessons.

## **7.7 Write amplification**

Suppose an UPDATE modifies 100 rows distributed across ten files of 128 MiB each.

Under a file-replacement execution model:

\\[ B\_{rewrite}\approx10\times128=1280\ MiB \\]

If each changed row contains 200 bytes:

\\[ B\_{logicalChange}=100\times200=20000\ bytes \\]

Modeled write amplification:

\\[ WA= \frac{1280\times2^{20}}{20000} \approx67108.86 \\]

This example illustrates why physical file organization matters for mutation-heavy workloads.

Deletion vectors and other supported execution mechanisms can change this cost substantially.

# **8. Delta protocol, schema engineering and table lifecycle**

## **8.1 Protocol compatibility**

A Delta table can require capabilities that an older client does not understand.

For example:

```plaintext
Reader capabilities:
    Basic Parquet data
    Column mapping
    Deletion vectors

Writer capabilities:
    Required constraints
    Generated columns
    Supported table features
```

A client must not silently ignore a required feature that changes table semantics.

If a reader ignores deletion vectors, for example, it could return records that are logically deleted.

## **8.2 Reader and writer protocol versions**

Classic Delta protocol versions express minimum reader and writer requirements.

The table-features mechanism provides more granular capability declarations.

| Mechanism          | Responsibility                                     |
| ------------------ | -------------------------------------------------- |
| `minReaderVersion` | Minimum required reader protocol                   |
| `minWriterVersion` | Minimum required writer protocol                   |
| `readerFeatures`   | Explicit required reader features where applicable |
| `writerFeatures`   | Explicit required writer features where applicable |

Reader protocol version 3 and writer protocol version 7 are associated with the table-features mechanism.

Not every feature requires both reader and writer support.

## **8.3 Protocol upgrade consequences**

Before enabling a table feature, evaluate compatibility across:

- Databricks runtimes.
- Open-source Delta clients.
- Spark ingestion pipelines.
- External query engines.
- Disaster-recovery environments.
- Streaming consumers.
- Data-sharing integrations.

A feature upgrade is an architectural compatibility decision, not merely a performance configuration.

Removing a feature or downgrading a protocol is feature-dependent and may require additional operations.

## **8.4 Schema enforcement**

Suppose our Silver transaction schema contains:

```plaintext
transaction_id    STRING
account_id        STRING
business_date     DATE
currency          STRING
signed_amount     DECIMAL(20,4)
posted_timestamp  TIMESTAMP
source_version    BIGINT
```

An incoming DataFrame introduces:

```plaintext
signed_amount STRING
```

A Delta write evaluates schema compatibility and applicable conversion rules.

This does not eliminate the need for our Lesson 20 data-quality contract.

Delta schema enforcement cannot independently determine whether:

```plaintext
"100.0000"
```

is the correct financial amount, whether an account exists, or whether an incoming transaction version is stale.

## **8.5 Schema evolution**

Our actual M01 CDC fixture introduced the additive field:

```plaintext
channel = MOBILE
```

We handled this explicitly at the M04 analytical projection boundary.

In a Delta table, a governed schema-evolution policy could instead introduce the new nullable field.

```python
(
    evolved_df.write
    .format("delta")
    .mode("append")
    .option("mergeSchema", "true")
    .saveAsTable(
        "workspace.banking_lab26.transactions"
    )
)
```

Schema evolution should be intentional.

| Change                          | Typical engineering treatment           |
| ------------------------------- | --------------------------------------- |
| Add nullable column             | Compatible evolution candidate          |
| Add required column             | Backfill and constraint planning        |
| Rename column                   | Supported metadata feature or migration |
| Drop column                     | Consumer and physical-retention review  |
| Change decimal precision        | Explicit compatibility analysis         |
| Change business meaning         | Versioned semantic migration            |
| Change timestamp interpretation | Controlled migration and reconciliation |

Automatically merging every incoming schema can conceal upstream defects.

## **8.6 Delta constraints**

Delta supports applicable table constraints such as `NOT NULL` and `CHECK`.

Example:

```sql
CREATE TABLE workspace.banking_lab26.payments (
    transaction_id STRING NOT NULL,
    currency STRING NOT NULL,
    amount DECIMAL(20,4) NOT NULL
)
USING DELTA;
```

```sql
ALTER TABLE workspace.banking_lab26.payments
ADD CONSTRAINT nonnegative_amount
CHECK (amount >= 0);
```

A constraint violation prevents an incompatible write.

Primary-key and foreign-key declarations in Databricks Unity Catalog can be informational rather than enforced. Continue using explicit reference uniqueness and orphan-detection controls.

## **8.7 Managed versus external Delta tables**

**Managed table**

Catalog-managed storage location and table lifecycle.

**External table**

Catalog metadata references an externally managed storage location.

| Characteristic         | Managed                    | External                                             |
| ---------------------- | -------------------------- | ---------------------------------------------------- |
| Storage location       | Managed by catalog         | Explicit external location                           |
| Metadata governance    | Unity Catalog              | Unity Catalog                                        |
| Data lifecycle         | Catalog-managed            | Independently managed                                |
| Dropping table         | Managed deletion lifecycle | Generally removes registration, not underlying files |
| Storage administration | More automated             | Greater external responsibility                      |

For our Free Edition banking laboratory, managed Delta tables are the simpler starting point.

## **8.8 Time travel**

Query by version:

```sql
SELECT *
FROM workspace.banking_lab26.transactions
VERSION AS OF 0;
```

PySpark:

```python
historical = (
    spark.read
    .format("delta")
    .option("versionAsOf", 0)
    .table("workspace.banking_lab26.transactions")
)
```

Query by timestamp:

```sql
SELECT *
FROM workspace.banking_lab26.transactions
TIMESTAMP AS OF '2026-12-25 12:00:00';
```

Version-based time travel is generally preferable for reproducible financial reconciliation because it identifies a specific committed state.

Timestamp-based resolution depends on commit-time metadata and applicable runtime semantics.

## **8.9 Time travel versus restore**

| Operation   | Effect                                                           |
| ----------- | ---------------------------------------------------------------- |
| Time travel | Reads a historical snapshot                                      |
| RESTORE     | Creates a new commit representing a restored table state         |
| VACUUM      | Removes eligible unreferenced physical files                     |
| Checkpoint  | Materializes metadata without changing the logical table version |

A restore does not rewind the version counter.

For example:

```plaintext
Current version: 20
Restore target:  10
New version:     21
```

Version 21 can represent the restored state of version 10 while preserving the intervening transaction history, subject to retention.

## **8.10 Retention architecture**

Two important table properties are:

```plaintext
delta.logRetentionDuration
delta.deletedFileRetentionDuration
```

Common defaults are approximately:

| Retention category          | Common default |
| --------------------------- | -------------- |
| Transaction log retention   | 30 days        |
| Deleted data-file retention | 7 days         |

Actual behavior depends on configuration, runtime and maintenance operations.

Log retention does not guarantee that historical data files still exist.

Data-file retention does not guarantee that the required historical log state remains reconstructable.

## **8.11 VACUUM and historical availability**

Once an old file is physically deleted, historical snapshots requiring that file may no longer be readable.

For financial systems, Delta time travel is not a substitute for a regulatory archive, independent backup or disaster-recovery strategy.

# **9. Delta Lake versus Iceberg, Hudi and relational storage engines**

## **9.1 Transactional table-format comparison**

| Engineering dimension  | Delta Lake                                      | Apache Iceberg                               | Apache Hudi                                 |
| ---------------------- | ----------------------------------------------- | -------------------------------------------- | ------------------------------------------- |
| Primary abstraction    | Versioned table log                             | Snapshot and metadata tree                   | Timeline of table actions                   |
| Metadata organization  | Commit actions and checkpoints                  | Metadata files, manifest lists and manifests | Timeline and associated metadata            |
| Common data format     | Parquet                                         | Parquet, ORC, Avro                           | Commonly Parquet                            |
| Snapshot support       | Yes                                             | Yes                                          | Yes                                         |
| Schema evolution       | Yes                                             | Yes                                          | Yes                                         |
| Incremental processing | Supported mechanisms                            | Snapshot and changelog mechanisms            | Incremental query mechanisms                |
| Mutation model         | File replacement and supported deletion vectors | Copy-on-write and merge-on-read mechanisms   | Copy-on-write and merge-on-read table types |
| Concurrency            | Optimistic coordination                         | Optimistic metadata commits                  | Configurable concurrency mechanisms         |
| Typical strength       | Spark and Databricks integration                | Multi-engine analytical interoperability     | Incremental ingestion and upsert workloads  |

All three projects continue evolving. Exact feature availability depends on the engine, connector and table-format release.

## **9.2 Metadata architecture comparison**

Delta Lake emphasizes replayable transaction actions. Iceberg emphasizes immutable metadata structures and snapshot references. Hudi emphasizes a timeline and file-group organization designed for incremental data management.

## **9.3 SQL Server transaction log versus Delta transaction log**

| Property           | SQL Server transaction log                    | Delta transaction log                 |
| ------------------ | --------------------------------------------- | ------------------------------------- |
| Primary purpose    | Transaction durability and recovery           | Transactional table-state publication |
| Granularity        | Database log records                          | Table actions                         |
| Data storage       | Database pages                                | Independent data files                |
| Recovery model     | Redo and undo mechanisms                      | Committed snapshot reconstruction     |
| Sequence identity  | Log sequence numbers                          | Table versions                        |
| Checkpoint purpose | Database recovery coordination                | Efficient metadata reconstruction     |
| Historical state   | Backup/log recovery and applicable versioning | Time travel over retained snapshots   |
| Log truncation     | Recovery-model dependent                      | Metadata-retention policy             |
| Physical cleanup   | Database storage management                   | VACUUM and maintenance                |

Delta Lake's transaction log is not a direct equivalent of an ARIES write-ahead log.

Delta generally writes new immutable data files and then publishes metadata describing the committed state. SQL Server uses its transaction log to support recovery of mutable database storage.

## **9.4 Source-code investigation map**

Delta Lake's open-source implementation provides the foundation for investigating its transaction architecture.

| Component               | Investigation responsibility                    |
| ----------------------- | ----------------------------------------------- |
| `DeltaLog`              | Table log access and transaction entry points   |
| `Snapshot`              | Representation of committed table state         |
| `SnapshotManagement`    | Snapshot discovery and updates                  |
| `OptimisticTransaction` | Transaction preparation and commit coordination |
| `ConflictChecker`       | Concurrent modification validation              |
| `InMemoryLogReplay`     | Applicable action-reconciliation logic          |
| `AddFile`               | Logical file addition                           |
| `RemoveFile`            | Logical file removal                            |
| `Metadata`              | Table metadata                                  |
| `Protocol`              | Compatibility requirements                      |
| `SetTransaction`        | Application transaction identity                |
| `Checkpoints`           | Checkpoint management                           |
| `LogStore`              | Storage-specific transaction-log operations     |
| `DataSkippingReader`    | File-statistics-based elimination               |
| `VacuumCommand`         | Eligible physical-file cleanup                  |

Class organization and implementation details can change between releases.

## **9.5 Source-code investigation procedure**

```bash
git clone https://github.com/delta-io/delta.git

cd delta

git tag --list 'v*'
```

Select a release compatible with the Spark environment being investigated.

Locate the implementations:

```bash
git grep -n 'class DeltaLog'

git grep -n 'class Snapshot'

git grep -n 'class OptimisticTransaction'

git grep -n 'class ConflictChecker'

git grep -n 'case class AddFile'

git grep -n 'case class RemoveFile'

git grep -n 'case class Protocol'

git grep -n 'case class SetTransaction'

git grep -n 'trait Checkpoints'
```

Trace the transaction path conceptually:

```plaintext
DataFrameWriter / SQL command
        ↓
Delta write implementation
        ↓
DeltaLog.startTransaction()
        ↓
Read snapshot
        ↓
Generate data files and actions
        ↓
Optimistic transaction commit
        ↓
Conflict validation
        ↓
Commit publication
        ↓
Snapshot update
```

The actual call graph varies by operation and release.

## **9.6 Source investigation questions**

| Investigation                              | Required evidence                    |
| ------------------------------------------ | ------------------------------------ |
| How is the latest version discovered?      | Snapshot-management implementation   |
| How is a checkpoint selected?              | Checkpoint discovery logic           |
| How are actions reconciled?                | Log replay implementation            |
| How is a writer's read set tracked?        | Transaction state                    |
| How are concurrent changes validated?      | Conflict checker                     |
| How is atomic publication implemented?     | LogStore or commit-coordination path |
| How are application transactions recorded? | SetTransaction handling              |
| How are unsupported features rejected?     | Protocol validation                  |
| How are candidate files selected?          | Data-skipping implementation         |

Official source entry points:

- [Delta Lake transaction protocol specification](https://github.com/delta-io/delta/blob/master/PROTOCOL.md?utm_source=chatgpt.com)
- [Delta Lake source repository](https://github.com/delta-io/delta?utm_source=chatgpt.com)
- [Apache Spark source repository](https://github.com/apache/spark?utm_source=chatgpt.com)
- [Apache Iceberg specification](https://iceberg.apache.org/spec/?utm_source=chatgpt.com)
- [Apache Hudi documentation](https://hudi.apache.org/docs/overview/?utm_source=chatgpt.com)

These are source investigation references. A pinned upstream Delta Lake or Spark release was not fetched and directly inspected during this lesson.

# **10. Actual standalone transaction-log implementation**

## **10.1 Engineering laboratory**

We now implement a small educational transactional table engine using standard-library Python.

The implementation demonstrates:

- Immutable data-file creation.
- Versioned commit publication.
- Logical add and remove operations.
- Historical snapshot reconstruction.
- Stale-writer rejection.
- Application transaction identity.
- Deterministic replay.
- Failure injection before and after commit.
- Data-integrity verification.
- Exact financial reconciliation.

**This is not an implementation of the Delta Lake protocol.** It uses JSON data files and a simplified custom transaction log to isolate the fundamental engineering concepts.

## **10.2 Download the implementation**

**Lesson 26 — Transaction Log Engineering**

Python implementation, integration laboratory, unit tests, actual execution results and M04 regression evidence.

Download lesson26-transaction-log.zip

This is an incremental package. Extract it alongside the complete M04 package.

The original M04 archive was reopened and used directly for this implementation.

## **10.3 Package structure**

```plaintext
banking-engineering/
│
├── m02/
│   ├── banking-m01/
│   └── lesson09/
│
├── lesson13/
├── ...
├── lesson24/
├── lesson25/
│
└── lesson26/
    ├── logtable.py
    ├── run.py
    ├── test_log.py
    ├── results.json
    ├── tests.txt
    ├── m04-regression.txt
    └── README.md
```

No replacement banking fixtures were generated.

## **10.4 Educational storage architecture**

Original M01 fixturesExisting L20 quality validatorTyped financial recordsCanonical JSON serializationSHA-256 content identityImmutable data filePrepare custom commitAtomic local publicationVersioned logSnapshot reconstructionExisting L24 aggregationOriginal manifestreconciliation

The laboratory reuses the existing M01 CDC implementation, M20-style quality boundary and Lesson 24 aggregation logic through the M04 integration dependencies.

## **10.5 Canonical serialization**

The actual implementation uses:

```python
import json


def canonical(value):

    return json.dumps(
        value,
        sort_keys=True,
        separators=(",", ":")
    ).encode()
```

The normalized financial rows are sorted by transaction identity before serialization.

This produces deterministic bytes for the same ordered logical input.

## **10.6 Content-addressed data files**

```python
import hashlib

content = canonical(rows)

digest = hashlib.sha256(
    content
).hexdigest()

filename = digest + ".json"
```

The data-file identity is derived from its contents.

\\[ FileIdentity=SHA256(CanonicalRows) \\]

When reading the file, the implementation recalculates its hash and compares it with the expected filename.

This detects accidental modification in the laboratory.

Real Delta data-file naming does not require this content-addressed convention.

## **10.7 Actual atomic publication implementation**

The local engine uses a POSIX hard-link publication mechanism.

```python
import os
import tempfile


def publish(self, path, content):

    fd, tmp = tempfile.mkstemp(
        dir=path.parent
    )

    try:

        with os.fdopen(fd, "wb") as file:

            file.write(content)
            file.flush()

            os.fsync(file.fileno())

        os.link(tmp, path)

        fd = os.open(
            path.parent,
            os.O_RDONLY
        )

        try:

            os.fsync(fd)

        finally:

            os.close(fd)

    finally:

        os.unlink(tmp)
```

### **Internal execution sequence**

ReaderLocal filesystemWriterReaderLocal filesystemWriterFinal name becomes visibleCreate temporary fileWrite complete contentFlush and fsync fileLink temporary file to final pathOpen published fileComplete file contentsfsync directoryRemove temporary name

The hard-link operation fails if the destination already exists.

This provides an exclusive publication primitive on the supported local filesystem.

It must not be copied directly into a cloud object-storage implementation.

## **10.8 Version discovery**

```python
def versions(self):

    versions = sorted(
        int(path.stem)

        for path in
        self.log.glob("*.json")
    )

    if versions != list(
        range(len(versions))
    ):

        raise ValueError("log gap")

    return versions
```

The laboratory requires contiguous versions beginning at zero.

For example:

```plaintext
0, 1, 2, 3     Valid
0, 1, 3        Invalid: missing version 2
```

This is appropriate for the laboratory because it retains every commit.

A production Delta reader must also account for checkpoint-based reconstruction and legitimate log-retention behavior.

## **10.9 Actual snapshot reconstruction**

```python
def snapshot(self, version=None):

    versions = self.versions()

    latest = len(versions) - 1

    version = (
        latest
        if version is None
        else version
    )

    if not -1 <= version <= latest:

        raise ValueError("version")

    active = {}
    transactions = {}

    for i in range(version + 1):

        commit = json.loads(
            (
                self.log
                / f"{i:020}.json"
            ).read_bytes()
        )

        if commit["parent"] != i - 1:

            raise ValueError("parent")

        for key in commit["remove"]:

            del active[key]

        for key in commit["add"]:

            active[key] = True

        transactions[
            commit["token"]
        ] = commit["digest"]

    return active, transactions
```

This algorithm reconstructs both:

\\[ F_v=\text{active data files} \\]

and:

\\[ I_v=\text{known application transaction identities} \\]

The implementation does not yet materialize checkpoints.

## **10.10 Actual commit algorithm**

The simplified transaction algorithm is:

```python
def commit(self, parent, rows, token, fail=None):

    rows = sorted(
        rows,
        key=lambda row: row[0]
    )

    assert len({
        row[0] for row in rows
    }) == len(rows)

    content = canonical(rows)

    digest = hashlib.sha256(
        content
    ).hexdigest()

    key = digest + ".json"

    active, transactions = self.snapshot()

    if token in transactions:

        if transactions[token] != digest:

            raise ValueError("token reuse")

        return "REPLAY"

    if parent != len(self.versions()) - 1:

        raise Conflict("stale parent")

    try:

        self.publish(
            self.data / key,
            content
        )

    except FileExistsError:

        pass

    if fail == "before":

        raise RuntimeError(
            "before publication"
        )

    commit = {
        "parent": parent,
        "token": token,
        "digest": digest,
        "remove": sorted(active),
        "add": [key]
    }

    try:

        self.publish(
            self.log / f"{parent + 1:020}.json",
            canonical(commit)
        )

    except FileExistsError:

        raise Conflict("version occupied")

    if fail == "after":

        raise RuntimeError(
            "after publication"
        )

    return parent + 1
```

The engine implements complete snapshot replacement, not arbitrary Delta-style row-level mutation.

Its conflict policy rejects stale parent versions rather than attempting a complete Delta conflict analysis and compatible rebase.

## **10.11 Actual version experiment**

Three independent fixture populations were committed as replacement snapshots.

## **v0**

**Original golden baseline**

100 records · 4 reconciliation groupsADD 1 file

## **v1**

**Original normal workload**

20,000 records · 75 reconciliation groupsREMOVE 1 file · ADD 1 file

## **v2**

**Original CDC live state**

101 records · 5 reconciliation groupsREMOVE 1 file · ADD 1 file

These are storage-version test populations, not a chronological history of one real banking ledger.

The 20,000-row workload is a separate synthetic population, and the CDC state is derived from the original 100-row golden baseline and subsequent deliveries.

## **10.12 Actual add/remove accounting**

| Version | Added files | Removed files | Active files | Physical data files |
| ------- | ----------- | ------------- | ------------ | ------------------- |
| 0       | 1           | 0             | 1            | 1                   |
| 1       | 1           | 1             | 1            | 2                   |
| 2       | 1           | 1             | 1            | 3                   |

The final experiment retained three physical data files.

Only one file belonged to the latest logical snapshot.

The active-file invariant is:

\\[ |F_v| = |F\_{v-1}|-|R_v|+|A_v| \\]

For version 2:

\\[ 1=1-1+1 \\]

## **10.13 Actual failure-injection experiment**

### **Failure before publication**

The normal workload was staged, and an exception was deliberately raised before publishing version 1.

Verified outcome:

| Control                  | Actual result |
| ------------------------ | ------------- |
| Latest committed version | 0             |
| Visible records          | Original 100  |
| Version 1 committed      | No            |
| Retry possible           | Yes           |

The subsequent retry successfully committed version 1.

### **Failure after publication**

The CDC live-state snapshot was committed as version 2.

An exception was then deliberately raised before returning success to the caller.

The same logical application transaction was submitted again.

Actual response:

```plaintext
REPLAY
```

No version 3 was created.

## **10.14 Actual stale-writer conflict**

After version 1 was committed, a second simulated writer attempted to commit using version 0 as its parent.

Actual result:

```plaintext
Conflict: stale parent
```

The stale transaction was rejected.

This was a sequential simulation of competing writer state, not a simultaneous multi-process concurrency experiment.

## **10.15 Actual snapshot reconciliation**

Fixture integrity

# **11/11**

Committed versions

# **3**

Reconciled groups

# **84**

All historical versions were reconstructed from the transaction log and compared against the original M01 manifest.

05.5K11K16.5K22Kv0v1v2

| Version | Expected rows | Reconstructed rows | Financial groups | Result |
| ------- | ------------- | ------------------ | ---------------- | ------ |
| 0       | 100           | 100                | 4                | Exact  |
| 1       | 20,000        | 20,000             | 75               | Exact  |
| 2       | 101           | 101                | 5                | Exact  |

The exact original-currency totals remained unchanged.

## **10.16 Golden snapshot — version 0**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | −140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | −390.0000  |

Version 0 remained readable after versions 1 and 2 were committed.

## **10.17 CDC snapshot — version 2**

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 139.3456   |
| 2026-12-25    | USD      | 25    | −140.0000  |
| 2026-12-26    | SGD      | 25    | 385.0000   |
| 2026-12-26    | USD      | 25    | −390.0000  |
| 2026-12-27    | USD      | 1     | −5.0000    |

The original CDC processing results were preserved.

Original CDC delivery accounting

# **114 deliveries**

Applied

**105**

Duplicate

**2**

Stale

**1**

Quarantined

**6**

Financial publication

Blocked

The storage transaction laboratory does not override the original financial publication gate.

## **10.18 Actual execution and regression tests**

The new tests and the existing M04 integration test were executed.

Current execution results

# **5/5 tests passed**

Data-file corruption detection

Modified file content detected by SHA-256 verification

Transaction-log gap detection

Noncontiguous commit versions rejected

Integrated deterministic reconstruction

Complete storage experiment executed twice

Version and transaction-token validation

Invalid version and inconsistent token reuse rejected

M04 integration regression

Existing end-to-end transformation test rerun

Actual test output:

```plaintext
test_corruption ... ok
test_gap ... ok
test_integration ... ok
test_version_and_token ... ok

Ran 4 tests in 1.404s

OK
```

M04 regression:

```plaintext
test_reproducible ... ok

Ran 1 test in 6.295s

OK
```

The M04 regression reran the integrated transformation checks, including original reporting-currency controls, nested transformations, reference attribution and analytical windows.

The Lesson 26 storage engine itself stores the normalized transaction identity, business date, currency and signed monetary units. It does not persist every enriched M04 output column.

## **10.19 Reproducing the experiment**

Download the existing M04 archive and the new Lesson 26 archive.

```bash
mkdir banking-engineering

unzip banking-m04-transformation-engineering.zip \
    -d banking-engineering

unzip lesson26-transaction-log.zip \
    -d banking-engineering

cd banking-engineering
```

Run the laboratory:

```bash
python lesson26/run.py
```

Run the new tests:

```bash
cd lesson26

python -m unittest -v
```

Run the M04 regression:

```bash
cd ../lesson25

python -m unittest -v
```

The implementation uses standard-library Python and a local filesystem supporting POSIX hard links.

Run without `python -O`, because assertions are part of the educational correctness controls.

# **11. Practical PySpark and Databricks Free Edition laboratories**

These laboratories are designed for your existing Databricks environment. They have not been executed against a live Databricks or native Spark runtime during this lesson.

## **11.1 Governed laboratory namespace**

Continue using our established Unity Catalog hierarchy.

```plaintext
workspace
│
├── banking_bronze
│   └── m01_fixtures
│
├── banking_silver
│   └── transactions
│
├── banking_gold
│   └── daily_reconciliation
│
├── banking_control
│   └── reconciliation_runs
│
└── banking_lab26
    ├── transactions
    ├── idempotency_demo
    └── schema_evolution_demo
```

The new laboratory schema isolates Delta experiments from the existing banking outputs.

## **11.2 Laboratory A — initialize environment**

```python
from pyspark.sql import functions as F
from pyspark.sql.types import *

from delta.tables import DeltaTable

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

spark.conf.set(
    "spark.sql.ansi.enabled",
    "true"
)

print(spark.version)
```

```sql
CREATE SCHEMA IF NOT EXISTS
workspace.banking_lab26;
```

Use a fresh laboratory table name for the initial-version experiment.

## **11.3 Laboratory B — load original golden fixture**

```python
root = (
    "/Volumes/workspace/"
    "banking_bronze/m01_fixtures"
)

raw = spark.read.json(
    f"{root}/transactions.jsonl"
)

assert raw.count() == 100
```

For production-quality ingestion, replace schema inference with our explicit Lesson 19 schema.

Apply the complete Lesson 20 validation contract before writing accepted records.

For the known golden fixture, derive the normalized analytical columns:

```python
golden = raw.withColumns({

    "posted_timestamp":

        F.expr(
            "try_cast(posted_at AS TIMESTAMP)"
        ),

    "amount_decimal":

        F.expr(
            "try_cast(amount AS DECIMAL(20,4))"
        )
})
```

```python
golden = golden.withColumns({

    "business_date":

        F.to_date(
            F.from_utc_timestamp(
                "posted_timestamp",
                "Asia/Singapore"
            )
        ),

    "signed_amount":

        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount_decimal")
        ).when(
            F.col("direction") == "DEBIT",
            -F.col("amount_decimal")
        )
})
```

```python
golden = golden.select(
    "transaction_id",
    "account_id",
    "business_date",
    "currency",
    "signed_amount",
    "posted_timestamp",
    "source_version"
)
```

The abbreviated transformation assumes that the original fixture integrity and complete quality rules have already been verified.

## **11.4 Laboratory C — create first Delta version**

```python
table = "workspace.banking_lab26.transactions"

(
    golden.write
    .format("delta")
    .mode("errorifexists")
    .saveAsTable(table)
)
```

Inspect:

```sql
DESCRIBE DETAIL
workspace.banking_lab26.transactions;
```

```sql
DESCRIBE HISTORY
workspace.banking_lab26.transactions;
```

Investigate the returned table ID, format, location, file count, size, protocol versions, table features and operation history where exposed.

## **11.5 Laboratory D — inspect transaction history**

```python
delta_table = DeltaTable.forName(
    spark,
    table
)

delta_table.history().select(
    "version",
    "timestamp",
    "operation",
    "operationParameters",
    "operationMetrics"
).show(truncate=False)
```

Expected initial logical version for a newly created table is zero.

Inspect the actual history rather than hard-coding assumptions about subsequent version numbers.

## **11.6 Laboratory E — controlled UPDATE**

Perform a disposable laboratory update:

```sql
UPDATE workspace.banking_lab26.transactions
SET signed_amount = signed_amount + 10.0000
WHERE transaction_id = 'L02-T001';
```

Inspect the latest history.

```sql
DESCRIBE HISTORY
workspace.banking_lab26.transactions;
```

The operation should create a new committed table version.

Depending on enabled features, the physical operation may involve file replacement or other supported mutation mechanisms.

## **11.7 Laboratory F — historical reconciliation**

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(signed_amount) AS net_amount
FROM workspace.banking_lab26.transactions
VERSION AS OF 0
GROUP BY business_date, currency
ORDER BY business_date, currency;
```

Compare with the original golden baseline.

Then execute the same aggregation without `VERSION AS OF`.

For the controlled update, the affected group's latest net amount should differ by exactly SGD 10.0000, while version 0 remains unchanged.

## **11.8 Laboratory G — compare snapshots**

```python
old = (
    spark.read
    .option("versionAsOf", 0)
    .table(table)
)

current = spark.table(table)
```

```python
changed = (
    old.alias("old")
    .join(
        current.alias("new"),
        on="transaction_id"
    )
    .filter(
        ~F.col(
            "old.signed_amount"
        ).eqNullSafe(
            F.col("new.signed_amount")
        )
    )
)
```

```python
changed.select(
    "transaction_id",
    F.col("old.signed_amount").alias("before"),
    F.col("new.signed_amount").alias("after")
).show()
```

Expected result: one changed transaction.

## **11.9 Laboratory H — application transaction idempotency**

Use a separate disposable table.

```python
idempotency_table = (
    "workspace.banking_lab26.idempotency_demo"
)

(
    golden.limit(0)
    .write
    .format("delta")
    .mode("errorifexists")
    .saveAsTable(idempotency_table)
)
```

Define an idempotent write:

```python
def write_batch(df, batch_id):

    (
        df.write
        .format("delta")
        .mode("append")
        .option(
            "txnAppId",
            "banking-lab26-ingestion"
        )
        .option(
            "txnVersion",
            batch_id
        )
        .saveAsTable(idempotency_table)
    )
```

Execute:

```python
write_batch(golden, 1)

write_batch(golden, 1)
```

Validate:

```python
assert (
    spark.table(idempotency_table).count()
    == 100
)
```

This assumes support for the application transaction options in the selected runtime.

The same application identity and transaction version must not be reused for different logical data.

## **11.10 Laboratory I — schema evolution**

Create a separate schema-evolution table:

```python
evolution_table = (
    "workspace.banking_lab26.schema_evolution_demo"
)

(
    golden.limit(0)
    .write
    .format("delta")
    .mode("errorifexists")
    .saveAsTable(evolution_table)
)
```

Construct an evolved DataFrame:

```python
evolved = golden.withColumn(
    "channel",
    F.lit("MOBILE")
)
```

Append with explicit schema evolution:

```python
(
    evolved.write
    .format("delta")
    .mode("append")
    .option("mergeSchema", "true")
    .saveAsTable(evolution_table)
)
```

Inspect:

```sql
DESCRIBE TABLE
workspace.banking_lab26.schema_evolution_demo;
```

Verify that the monetary precision and existing column types remain compatible.

## **11.11 Laboratory J — protocol inspection**

```sql
DESCRIBE DETAIL
workspace.banking_lab26.transactions;
```

```sql
SHOW TBLPROPERTIES
workspace.banking_lab26.transactions;
```

Inspect applicable reader and writer protocol versions, table features and retention properties.

Do not manually upgrade protocol versions merely to demonstrate the feature mechanism.

## **11.12 Laboratory K — inspect&#x20;**`_delta_log`

In an environment with authorized access to a path-based Delta table, the classic log can be investigated directly.

```python
path = "<authorized-delta-table-path>"

log_path = f"{path}/_delta_log"

actions = spark.read.json(
    f"{log_path}/*.json"
)

actions.printSchema()
```

```python
actions.select(
    "add",
    "remove",
    "metaData",
    "protocol",
    "commitInfo",
    "txn"
).show(truncate=False)
```

Only select fields that exist in the inferred or explicitly supplied action schema.

**Unity Catalog managed storage may restrict direct path access.** Do not bypass those restrictions. In that environment, use supported table history, detail and query-profile interfaces.

## **11.13 Laboratory L — checkpoint inspection**

For an authorized path-based table with a classic single-file checkpoint:

```python
checkpoint = spark.read.parquet(
    f"{log_path}/"
    "00000000000000000010.checkpoint.parquet"
)

checkpoint.printSchema()
```

This is a conditional example.

Do not assume that version 10 has a checkpoint, that checkpointing occurs at a fixed interval, or that the table uses a classic single-file checkpoint format.

## **11.14 Laboratory M — concurrency experiment**

Use two independent notebook sessions against a disposable table.

| Step | Notebook A              | Notebook B                    |
| ---- | ----------------------- | ----------------------------- |
| 1    | Inspect current version | Inspect current version       |
| 2    | Prepare mutation        | Prepare overlapping mutation  |
| 3    | Execute UPDATE          | Execute UPDATE concurrently   |
| 4    | Record result           | Record result                 |
| 5    | Inspect history         | Inspect final financial state |

The experiment must record whether both operations succeed, one retries, or a conflict is reported.

Do not assume that every overlapping SQL statement produces a conflict. The actual read snapshots, operation timing, isolation settings and supported row-level concurrency determine the outcome.

## **11.15 Laboratory N — safe retention inspection**

```sql
SHOW TBLPROPERTIES
workspace.banking_lab26.transactions;
```

Where supported:

```sql
VACUUM workspace.banking_lab26.transactions
DRY RUN;
```

Inspect the proposed eligible files without physically deleting them.

Do not disable retention safety checks or run zero-retention VACUUM against the banking fixtures.

## **11.16 Laboratory O — file-skipping plan investigation**

```python
query = spark.table(table).filter(
    F.col("business_date")
    == F.lit("2026-12-25").cast("date")
)

query.explain("formatted")
```

Investigate the available scan metrics:

| Metric                   | Native result          |
| ------------------------ | ---------------------- |
| Total active files       | Pending                |
| Candidate files          | Pending                |
| Files pruned             | Pending                |
| Source bytes read        | Pending                |
| Rows returned            | Pending                |
| Query duration           | Pending                |
| Snapshot resolution time | Pending or unavailable |

The small golden fixture may occupy very few files, so it may not demonstrate substantial data skipping.

A larger controlled multi-file workload is more suitable for performance investigation.

# **12. Enterprise banking architecture, engineering review and next lesson**

## **12.1 Enterprise banking transactional storage architecture**

Core banking OLTPCDC extractionImmutable raw event storageBronze Delta tableSchema and qualityvalidationQuarantine Delta tableSilver transaction stateCustomer and accountreferencesFX valuationGold reconciliationAccount analyticsFinancial publication controlsDelta transaction logsGovernance and auditInvalidValid

Each Delta table has its own transactional history.

The banking pipeline must separately coordinate source checkpoints, inter-table dependencies, reconciliation controls and publication authorization.

## **12.2 Financial snapshot reproducibility**

A production financial report should record more than its generation timestamp.

A reproducibility manifest might contain:

```json
{
  "report_id": "DAILY_RECON_20261226",
  "transaction_table_version": 187,
  "customer_table_version": 42,
  "account_table_version": 18,
  "fx_table_version": 63,
  "business_date": "2026-12-26",
  "business_timezone": "Asia/Singapore",
  "rounding_policy": "HALF_UP_SCALE_4",
  "transformation_release": "approved-release",
  "publication_status": "APPROVED"
}
```

These are illustrative values.

The important engineering concept is that a report must identify the versions of every input table required to reproduce its result.

A transaction-table version alone is insufficient if customer attribution or exchange rates can change independently.

## **12.3 Multi-table consistency problem**

Suppose a pipeline executes:

```plaintext
Commit Bronze version 100
Commit Silver version 80
Commit Gold version 45
Update publication control
```

A failure after the Silver commit can leave Bronze and Silver ahead of Gold.

Although each individual Delta commit is atomic, the complete pipeline may be only partially completed.

A robust publication architecture uses explicit run identity and state transitions.

StartedBronzeCommittedSilverCommittedGoldCommittedReconciledPublishedBlockedControls passedControls failed

This extends our M01 checkpoint and M04 publication-control foundations into the transactional lakehouse architecture.

## **12.4 Troubleshooting matrix**

| Symptom                          | Investigation                         | Engineering response                     |
| -------------------------------- | ------------------------------------- | ---------------------------------------- |
| Missing historical records       | Selected snapshot and retention       | Verify version and file availability     |
| Concurrent modification error    | Read snapshot and intervening commits | Revalidate or recompute                  |
| Duplicate batch records          | Application transaction identity      | Enforce idempotency                      |
| Unexpected schema rejection      | Incoming and target schemas           | Validate compatibility                   |
| Unsupported table feature        | Reader/writer protocol                | Upgrade compatible clients               |
| Many unreferenced files          | Failed writes or old versions         | Safe retention-based maintenance         |
| Slow snapshot resolution         | Log and checkpoint metadata           | Inspect metadata growth                  |
| Large UPDATE cost                | File-rewrite amplification            | Investigate layout and mutation strategy |
| Ineffective data skipping        | File statistics and clustering        | Improve physical organization            |
| Financial totals differ          | Snapshot, joins or FX policy          | Reconcile exact input versions           |
| Missing managed-table log access | Unity Catalog storage restrictions    | Use supported metadata interfaces        |
| Time travel fails                | Log or data-file cleanup              | Review retention and recovery strategy   |

## **12.5 Common anti-patterns**

| Anti-pattern                                        | Why it is unsafe                              |
| --------------------------------------------------- | --------------------------------------------- |
| Reading every Parquet file inside a Delta directory | Can include logically removed files           |
| Manually editing `_delta_log`                       | Can corrupt transactional state               |
| Manually deleting active data files                 | Breaks committed snapshots                    |
| Treating a timeout as a failed commit               | Can duplicate logical writes                  |
| Retrying with a new application identity            | Can defeat idempotency                        |
| Automatically enabling schema evolution everywhere  | Conceals incompatible source changes          |
| Assuming ACID guarantees financial correctness      | Business invariants require separate controls |
| Using time travel as the only backup                | Historical data can expire                    |
| Disabling VACUUM retention checks                   | Can break readers and recovery                |
| Assuming all Delta clients support every feature    | Introduces interoperability failures          |
| Treating multiple table writes as one transaction   | Can expose partially completed pipelines      |

## **12.6 Lesson 26 engineering evidence**

| Engineering requirement                    | Status               |
| ------------------------------------------ | -------------------- |
| Original M04 package reopened              | Completed            |
| Original M01 fixtures reused               | Completed            |
| Manifest integrity verification            | 11/11 passed         |
| Educational transaction-log implementation | Completed            |
| Local exclusive commit publication         | Implemented          |
| Historical snapshot reconstruction         | 3 versions validated |
| Add/remove action accounting               | Validated            |
| Failure before publication                 | Passed               |
| Failure after publication                  | Passed               |
| Deterministic application replay           | Passed               |
| Simulated stale-writer conflict            | Passed               |
| Invalid version detection                  | Passed               |
| Log-gap detection                          | Passed               |
| Data corruption detection                  | Passed               |
| Exact original-currency reconciliation     | 84 groups matched    |
| M04 integrated regression                  | Passed               |
| Native Delta checkpoint implementation     | Pending              |
| Simultaneous concurrent-writer experiment  | Pending              |
| Native Spark and Databricks execution      | Pending              |

## **12.7 Implementation limitations and engineering decisions**

The completed local laboratory has the following boundaries:

- It uses JSON data files rather than Parquet and does not implement the Delta protocol.
- Its three committed versions represent independent fixture replacements rather than one chronological banking ledger.
- Atomic publication uses a local POSIX hard-link mechanism. Cloud object-storage commit semantics were not tested.
- The stale-writer experiment was sequential. Real concurrent processes, power-loss durability and distributed commit coordination were not tested.
- Snapshot discovery and version validation are not implemented as a single atomic read. The educational engine is therefore not production-safe under arbitrary concurrent activity.
- Checkpoints, file-statistics pruning, protocol negotiation, VACUUM and row-level mutation were explained but not implemented in the standalone engine.
- The M04 integrated regression was rerun successfully, but all previous individual unit-test suites were not rerun.
- The original six CDC quarantine exceptions remain unresolved, so financial publication remains blocked.
- Native Spark execution and pinned upstream source-code inspection remain pending.

## **12.8 Key engineering takeaways**

| Principle                                          | Meaning                                            |
| -------------------------------------------------- | -------------------------------------------------- |
| Files are not tables                               | A transactional metadata layer defines table state |
| Physical writes precede logical publication        | Staged files are not automatically committed       |
| The log defines the snapshot                       | Directory listing alone is insufficient            |
| Table versions are immutable historical identities | Reproducibility requires explicit versions         |
| Remove actions are logical                         | Physical cleanup occurs separately                 |
| Checkpoints accelerate metadata replay             | They do not create new table versions              |
| OCC validates concurrent changes                   | Computation can proceed before commit coordination |
| A timeout creates uncertainty                      | Verify commit identity before retrying             |
| Protocol features are compatibility contracts      | Unsupported clients must not silently ignore them  |
| ACID is not financial reconciliation               | Business controls remain necessary                 |
| Retention determines historical availability       | Time travel is not permanent archival              |
| Table transactions have boundaries                 | Multi-table pipelines require orchestration        |

## **12.9 Official technical references**

| Reference                                                                                                                                                                                 | Engineering topic                     |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------- |
| [Delta Lake protocol specification](https://github.com/delta-io/delta/blob/master/PROTOCOL.md?utm_source=chatgpt.com)                                                                     | Transaction actions and compatibility |
| [Delta Lake documentation](https://docs.delta.io/?utm_source=chatgpt.com)                                                                                                                 | Table operations and architecture     |
| [Delta Lake source code](https://github.com/delta-io/delta?utm_source=chatgpt.com)                                                                                                        | Transaction and snapshot internals    |
| [Databricks Delta Lake](https://docs.databricks.com/aws/en/delta/?utm_source=chatgpt.com)                                                                                                 | Platform integration                  |
| [Databricks isolation levels](https://docs.databricks.com/aws/en/optimizations/isolation-level?utm_source=chatgpt.com)                                                                    | Concurrency and isolation             |
| [Databricks table history](https://docs.databricks.com/aws/en/delta/history?utm_source=chatgpt.com)                                                                                       | History and time travel               |
| [Databricks table features](https://docs.databricks.com/aws/en/delta/feature-compatibility?utm_source=chatgpt.com)                                                                        | Protocol compatibility                |
| [Apache Iceberg specification](https://iceberg.apache.org/spec/?utm_source=chatgpt.com)                                                                                                   | Alternative table-format architecture |
| [Apache Hudi documentation](https://hudi.apache.org/docs/overview/?utm_source=chatgpt.com)                                                                                                | Timeline and incremental storage      |
| [SQL Server transaction-log architecture](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com) | Relational recovery comparison        |

These are official reference entry points. Their latest contents were not independently retrieved during this lesson.

# **Phase 05 — Delta Lake Engineering progression**

The proposed teaching sequence for Phase 05 is:

Lesson 26 — Delta Lake Fundamentals & Transaction Log Architecture

Covered · Local laboratory passed

27

Lesson 27 — Delta Lake ACID, Optimistic Concurrency Control & Transaction Isolation

Next lesson

28

Lesson 28 — Delta Lake DML: INSERT, UPDATE, DELETE & MERGE Internals

Upcoming

29

Lesson 29 — Schema Enforcement, Schema Evolution & Table Protocol Engineering

Upcoming

30

Lesson 30 — Time Travel, Change Data Feed & Incremental Processing

Upcoming

31

Lesson 31 — Delta Lake Storage Optimization, OPTIMIZE, Clustering & VACUUM

Upcoming

32

Lesson 32 — Delta Lake Production Engineering & Milestone M05

Upcoming

Proposed Phase 05 teaching progression

**1/7**

This is a proposed continuation of our teaching sequence. It has not been reconciled against every remaining lesson in the original roadmap.

# **Next lesson**

## **Lesson 27 — Delta Lake ACID, Optimistic Concurrency Control & Transaction Isolation**

Lesson 26 established how a transaction log represents committed table state. Lesson 27 will investigate how multiple transactions safely compete to modify that state.

Start Lesson 27 — Delta Lake ACID, Optimistic Concurrency Control & Transaction Isolation.

Continue Phase 05 — Delta Lake Engineering and our established teaching sequence, distinguishing it from the original roadmap numbering. Follow our established 12-section learning standard.

Teach me in full technical detail, including ACID semantics, transaction-state machines, atomic commit publication, snapshot isolation, Serializable and WriteSerializable isolation, optimistic concurrency control, read sets, write sets, predicate dependencies, conflict detection, blind appends, concurrent appends, concurrent updates, concurrent deletes, concurrent MERGE operations, metadata conflicts, protocol conflicts, application transaction conflicts, commit retries, transaction rebasing, write skew, lost updates, phantom reads, serialization graphs, row-level concurrency, file-level concurrency, deletion vectors, LogStore, commit coordination, storage consistency, atomic file creation, transaction identifiers, ambiguous commit outcomes, idempotency, exactly-once processing boundaries and failure recovery.

Include internal architecture diagrams, sequence diagrams, mathematical derivations, conflict matrices, transaction scheduling models, SQL Server locking, MVCC and transaction isolation comparisons, Apache Spark and Delta Lake source-code investigation, actual standalone Python transaction manager and concurrency-control implementations, practical PySpark and Databricks Free Edition laboratories and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed hierarchy, M02 and M03 packages, Lessons 13–24 implementations, complete M04 transformation engineering package and Lesson 26 educational transaction-log implementation.

Reuse the original 100-row golden baseline, 20,000-row normal workload, original reference data, effective-dated customer history and relevant CDC fixtures.

Extend the actual Lesson 26 implementation with consistent snapshot acquisition, explicit transaction objects, read-set and write-set tracking, conflict validation, compatible commit retries and controlled concurrent-writer experiments.

Include actual multi-threaded or multi-process execution tests where supported, deterministic concurrency schedules, simultaneous commit attempts, stale snapshot detection, compatible and incompatible transaction experiments, failure injection, recovery, idempotent replay, exact financial reconciliation and regression testing.

Distinguish the educational concurrency-control implementation from the actual Delta Lake protocol and distinguish completed local evidence from pending native Spark and Databricks execution.

No knowledge assessment.
