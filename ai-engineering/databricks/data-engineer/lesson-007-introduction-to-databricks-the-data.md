# **Lesson 06 — ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals**

Phase 01 — Data Engineering Fundamentals

Lesson 06 / 80

Milestone M01

| Learning information    | Details                                                  |
| ----------------------- | -------------------------------------------------------- |
| Difficulty              | Foundational to advanced engineering                     |
| Prerequisites           | Lessons 01–05                                            |
| Estimated study time    | 10–14 hours, including implementation and laboratories   |
| Primary technologies    | SQL Server, Apache Spark, Databricks, Delta Lake, Python |
| Local implementation    | Python and SQLite                                        |
| Capstone                | Unified Banking Lakehouse                                |
| Certification relevance | FND — D2 and D3                                          |
| Milestone               | M01 — Source Data Preparation                            |
| Knowledge assessment    | None                                                     |

This is the final lesson of Phase 01.

We have already studied:

- Data engineering responsibilities.
- OLTP and OLAP workloads.
- Batch and streaming processing.
- Databases, warehouses, data lakes and lakehouses.
- Cloud object storage architecture.
- CSV, JSON, Avro, Parquet and ORC internals.

Today, we will combine these concepts into a functioning data movement architecture.

Our central engineering question is:

> How can we continuously move transactional data from SQL Server into a Databricks lakehouse without losing records, duplicating financial amounts, incorrectly applying updates or corrupting historical reports when failures occur?

The solution requires considerably more than extracting data and writing it to Delta.

We need to understand **source consistency, change ordering, durable progress, transactional publication, idempotency, data contracts and reconciliation**.

# **1. Learning objectives, prerequisites and certification relevance**

## **1.1 Learning objectives**

| Knowledge area         | Detailed objectives                                               |
| ---------------------- | ----------------------------------------------------------------- |
| ETL and ELT            | Architecture, transformation placement and trade-offs             |
| Extraction             | Full snapshots, incremental queries and log-based change capture  |
| SQL Server internals   | WAL, transaction log records, commit LSNs and capture jobs        |
| CDC                    | Inserts, updates, deletes, before-images and after-images         |
| Change Tracking        | Version-based synchronization and retention boundaries            |
| Incremental processing | High-water marks, composite cursors and source windows            |
| Recovery               | Checkpoints, retry, replay, backfills and unknown commit outcomes |
| Data correctness       | Event identity, deduplication, source sequencing and tombstones   |
| Streaming semantics    | Event time, processing time, watermarks and exactly-once effects  |
| Schema evolution       | Compatibility, business contracts and quarantine                  |
| Databricks integration | JDBC, Lakeflow Connect, Auto Loader, Delta MERGE and CDF          |
| Banking engineering    | Native-currency reconciliation, source cutoffs and audit evidence |
| Implementation         | Durable local ingestion pipeline and automated regression tests   |

## **1.2 Prerequisites**

| Previous lesson | Application today                                      |
| --------------- | ------------------------------------------------------ |
| Lesson 01       | Data lifecycle and engineering ownership               |
| Lesson 02       | Batch versus streaming and transaction event identity  |
| Lesson 03       | Bronze/Silver/Gold, business grain and historical data |
| Lesson 04       | Immutable files, object publication and recovery       |
| Lesson 05       | Serialization contracts and physical file formats      |

We will retain the 100-transaction deterministic banking fixture from Lesson 02 and extend it with genuine CDC simulation cases.

The larger Lesson 05 format benchmark remains a separate performance dataset.

## **1.3 Certification relevance**

Our roadmap explicitly classifies Lesson 06 as:

- **FND:** supplementary engineering fundamentals.
- **D2:** Data Ingestion and Loading.
- **D3:** Data Transformation and Modeling.

SQL Server transaction-log internals, durable checkpoint implementation, transactional failure testing and financial reconciliation extend beyond the Associate examination requirements.

They are included because our objective is to become a production-capable data engineer, rather than simply memorize Databricks commands.

# **2. Fundamental concepts and terminology**

## **2.1 The data movement lifecycle**

A production pipeline must define how each stage behaves under:

- Normal execution.
- Partial failure.
- Retries.
- Duplicate delivery.
- Schema changes.
- Late-arriving data.
- Source corrections.
- Disaster recovery.

## **2.2 Essential terminology**

| Term                 | Definition                                                                 |
| -------------------- | -------------------------------------------------------------------------- |
| Extraction           | Obtaining data from a source system                                        |
| Loading              | Persisting extracted data into a destination                               |
| Transformation       | Changing data representation or deriving new datasets                      |
| ETL                  | Extract, Transform, Load                                                   |
| ELT                  | Extract, Load, Transform                                                   |
| Full load            | Processing the complete defined source scope                               |
| Initial snapshot     | Establishing a baseline representation of source state                     |
| Incremental load     | Processing only a defined set of changes                                   |
| CDC                  | Change Data Capture                                                        |
| Change Tracking      | Identifying changed records using tracked change information               |
| LSN                  | Log Sequence Number, an ordered identifier within a database log           |
| High-water mark      | Persisted extraction progress boundary                                     |
| Checkpoint           | Durable processing state needed for recovery                               |
| Event time           | When a business event occurred                                             |
| Processing time      | When a processing system handles the record                                |
| Event-time watermark | A progress threshold used in stateful event-time processing                |
| Deduplication        | Recognizing and handling repeated identities                               |
| Idempotency          | Repeating an operation does not change the intended final effect           |
| Replay               | Reprocessing retained data or events                                       |
| Backfill             | Processing a deliberately selected historical scope                        |
| Tombstone            | A durable representation of a deleted business key or its deletion version |
| Reconciliation       | Comparing source and target counts, values and other control evidence      |
| Quarantine           | Isolating invalid or conflicting data for investigation                    |

## **2.3 Four different kinds of identity**

One of the most important design distinctions is separating these identifiers.

| Identity                 | Example                     | Purpose                               |
| ------------------------ | --------------------------- | ------------------------------------- |
| Business key             | `transaction_id = L02-T001` | Identify the business transaction     |
| Source event identity    | `L02-T001`, version 2       | Identify one particular source change |
| Ingestion batch identity | `2026-12-27/batch-003`      | Identify a delivered input unit       |
| Pipeline run identity    | `run-20261227-001`          | Identify one execution attempt        |

A single business transaction can have several source versions. A single source version can be delivered several times. A single ingestion batch can be attempted several times.

If these identities are incorrectly treated as interchangeable, deduplication will eventually fail.

# **3. Problem statement — Why reliable data pipelines are difficult**

## **3.1 Banking transaction lifecycle**

Suppose a customer makes a payment of SGD 500.

The operational system records:

```plaintext
Transaction ID: T100
Amount:         500.0000
Currency:       SGD
Status:         PENDING
Source version: 1
```

After authorization and posting:

```plaintext
Transaction ID: T100
Amount:         500.0000
Currency:       SGD
Status:         POSTED
Source version: 2
```

The data platform receives the following deliveries:

| Delivery | Transaction | Version | Status  |
| -------- | ----------- | ------- | ------- |
| 1        | T100        | 1       | PENDING |
| 2        | T100        | 2       | POSTED  |
| 3        | T100        | 2       | POSTED  |
| 4        | T100        | 1       | PENDING |

Delivery 3 is an exact duplicate.

Delivery 4 is an older record arriving after the newer record.

A naïve append-only analytical table would contain four rows.

A naïve overwrite based on arrival order would end with the incorrect `PENDING` status.

A reliable current-state model should retain version 2 as the current business record and a separate audit history of the deliveries.

### **Correct source-version handling**

Delivery 1

v1

PENDING

Apply baseline

Applied

Delivery 2

v2

POSTED

Apply newer version

Applied

Delivery 3

v2

POSTED

Recognize duplicate

Duplicate

Delivery 4

v1

PENDING

Identify stale version

Stale

Final accepted business state

# **T100 · version 2 · POSTED**

SGD 500.0000, represented once

## **3.2 Why a successful pipeline run is not sufficient evidence**

A pipeline can finish successfully while producing:

- Duplicate transactions.
- Missing source records.
- Incorrect currency totals.
- Reversed historical updates.
- Resurrected deleted records.
- Incorrect customer classifications.
- Inconsistent cross-table snapshots.

Infrastructure success and financial correctness are different properties.

```plaintext
Job status: SUCCESS
```

does not necessarily mean:

```plaintext
Source data completeness: PASSED
Business correctness: PASSED
Reconciliation: PASSED
```

For our banking capstone, these are separate conditions.

## **3.3 Full reload versus incremental processing**

Assume a transactional dataset contains 200 million records with 2 million daily changes.

A complete daily reload processes:

\\[ 200,000,000\text{ rows} \\]

An ideal incremental extraction processes:

\\[ 2,000,000\text{ changed rows} \\]

Logical extraction reduction:

\\[ 200,000,000/2,000,000=100 \\]

Approximately 100× fewer logical records.

However, the incremental architecture introduces new requirements:

- Change detection.
- Source ordering.
- Delete propagation.
- Durable checkpoints.
- Replay.
- Conflict handling.
- Correct incremental aggregation.

Incremental processing exchanges some computation and I/O cost for additional correctness and operational complexity.

## **4. Internal architecture — ETL, ELT and CDC**

### **4.1 ETL architecture**

ETL means **Extract, Transform, Load**.

Transformation occurs before the data is loaded into its final analytical destination.

Source systems

SQL Server · REST API · Banking applications

**Extract**

Database queries, files, transaction log capture

Transform — ETL processing engine

- Validate and standardize
- Join reference data
- Deduplicate
- Aggregate
- Mask sensitive information

Load — Enterprise data warehouse

Fact tables · Dimension tables · Data marts

Traditional Microsoft technology stack:

```plaintext
SQL Server OLTP
       |
       v
SSIS extraction
       |
       v
SSIS data flow pipeline
       |
       +-- Lookup
       +-- Derived Column
       +-- Conditional Split
       +-- Aggregate
       |
       v
SQL Server Data Warehouse
```

SSIS uses memory buffers to transfer rows between pipeline components. Some transformations operate as rows arrive, while blocking transformations such as global sorts may need to accumulate substantial data before producing output.

ETL is particularly useful when:

- Sensitive information must be removed before entering the destination.
- The destination has constrained compute capacity.
- Transformation rules are established and stable.
- Unprocessed source data must not enter an analytical environment.

Its main drawback is that transformations can discard information that might be needed for future requirements.

### **4.2 ELT architecture**

ELT means **Extract, Load, Transform**.

The source data is first loaded into the landing or analytical platform. Transformation occurs afterward.

SQL Server · Core banking · Payment events

Extract and load

CDC, file ingestion, connectors

Bronze — Raw data

Source payload, operation, source position, ingestion metadata

Silver — Validated and standardized

Deduplication, CDC application, schema validation, data quality

Gold — Business-ready data

Daily balances, fraud indicators, regulatory reporting

This is a natural architecture for Databricks because:

- Cloud object storage retains large historical datasets.
- Compute can scale independently of storage.
- Spark can execute distributed transformations.
- Delta Lake adds transactional table management.
- Raw data can support replay when transformation logic changes.

The medallion architecture is a design pattern, not a requirement that every pipeline must have exactly three tables.

### **4.3 ETL versus ELT**

| Characteristic          | ETL                          | ELT                                     |
| ----------------------- | ---------------------------- | --------------------------------------- |
| Transformation location | Before final loading         | Inside destination platform             |
| Raw data preservation   | Optional                     | Common                                  |
| Transformation engine   | Separate ETL engine          | Spark, SQL, warehouse compute           |
| Replay flexibility      | Depends on retained extracts | Generally easier with retained raw data |
| Storage requirement     | Potentially lower            | Potentially higher                      |
| Schema flexibility      | Often predefined             | Can accommodate staged evolution        |
| SQL Server example      | SSIS                         | Staging tables and T-SQL                |
| Databricks example      | External preprocessing       | Bronze → Silver → Gold                  |

Modern banking systems frequently use a **hybrid architecture**: tokenize or remove highly sensitive fields before loading, then perform analytical transformations in Databricks.

ELT does not mean that every raw field should be retained indefinitely or that all users should have access to the Bronze layer.

### **4.4 Data plane and control plane**

A production pipeline has two distinct responsibilities.

**Control plane**

Orchestrator

Checkpoint store

Metadata catalog

Monitoring and alerts

**Data plane**

Source database and log

Ingestion and transformation workers

Target storage and Delta tables

The data plane moves and transforms data.

The control plane answers questions such as:

- What was the last successfully processed source position?
- Which batches failed?
- Which schema version was used?
- Has a particular batch already been committed?
- Were the source and target successfully reconciled?
- Is the data permitted to be published?

An enterprise pipeline without reliable control metadata is difficult to recover, even if its transformations are correct.

## **5. Deep technical engineering — change capture and incremental processing**

### **5.1 SQL Server transaction log internals**

Before understanding CDC, recall SQL Server's write-ahead logging architecture from your database internals studies.

SQL Server must record the information necessary to recover a change in the transaction log before allowing the corresponding dirty data page to be persisted.

A simplified update:

```sql
BEGIN TRANSACTION;

UPDATE dbo.Accounts
SET Balance = Balance - 100.00
WHERE AccountId = 1001;

UPDATE dbo.Accounts
SET Balance = Balance + 100.00
WHERE AccountId = 2001;

COMMIT TRANSACTION;
```

Internally:

```plaintext
Application
    |
    v
Transaction Manager
    |
    +--> Buffer Pool
    |      |
    |      +--> Modified data pages
    |      +--> Dirty page tracking
    |
    +--> Log Manager
           |
           +--> Log records
           +--> Log buffer
           +--> Log flush
           |
           v
       Transaction log (.ldf)
```

The physical transaction log is divided into Virtual Log Files (VLFs). Log records describe operations necessary for transaction recovery and carry logical positions called Log Sequence Numbers.

Under normal fully durable transaction settings, the commit is acknowledged after the required log records have been hardened.

The actual data pages can be flushed later.

That separation makes log-based change capture possible without continuously scanning application tables.

### **5.2 Log Sequence Numbers — LSNs**

An LSN identifies a position in the SQL Server transaction log.

An LSN is commonly displayed in a representation such as:

```plaintext
0000002A:00000180:0001
```

SQL Server CDC exposes LSNs as `binary(10)` values through its supported functions.

Conceptually:

```plaintext
Transaction log

LSN 100  BEGIN T1
LSN 101  UPDATE Account A
LSN 102  BEGIN T2
LSN 103  INSERT Transaction X
LSN 104  COMMIT T2
LSN 105  UPDATE Account B
LSN 106  COMMIT T1
```

Although T1 began before T2, T2 committed first.

This distinction matters:

- Physical log record order is not simply application transaction start order.
- Transaction commit order is important for change consumption.
- Multiple changes can belong to one committed transaction.
- Changes can share a commit LSN.
- Numeric examples such as `106` are educational simplifications; real LSNs should be handled as opaque source positions.

It would be incorrect to assume that an application timestamp, identity column, or transaction start order always represents SQL Server commit order.

### **5.3 SQL Server CDC internal architecture**

Change Data Capture reads committed database changes from the transaction log and exposes them in relational change tables.

Application transaction

INSERT · UPDATE · DELETE

Source tablesCurrent operational state

Transaction log

Ordered log records

**CDC capture process**

Asynchronous log scanning and change materialization

**CDC change tables**

- `cdc.dbo_Transactions_CT`
- `cdc.lsn_time_mapping`

CDC consumer / Databricks ingestion

SQL Server CDC generally involves:

1. Database-level CDC configuration.
2. Table-level capture instances.
3. Capture processing that scans transaction log changes.
4. Change tables containing captured operations.
5. LSN-to-time metadata.
6. Cleanup processing that removes expired change history.

Capture processing is asynchronous. A source transaction may have committed even though its change is not yet available to the CDC consumer.

SQL Server CDC's exact operational configuration depends on the SQL Server deployment; Azure SQL Database has different scheduling and management mechanisms from a traditional SQL Server installation.

### **5.4 Enabling CDC in SQL Server**

The following is a lab example for an appropriately configured SQL Server environment.

```sql
USE BankingLab;
GO

EXEC sys.sp_cdc_enable_db;
GO

EXEC sys.sp_cdc_enable_table
    @source_schema = N'dbo',
    @source_name = N'Transactions',
    @role_name = N'cdc_reader',
    @supports_net_changes = 0;
GO
```

Verify configuration:

```sql
SELECT name, is_cdc_enabled
FROM sys.databases
WHERE name = N'BankingLab';

SELECT name, is_tracked_by_cdc
FROM sys.tables
WHERE name = N'Transactions';

EXEC sys.sp_cdc_help_change_data_capture;
```

In production, configuration should also include:

- Approved database permissions.
- Capture job health monitoring where applicable.
- Retention and cleanup configuration.
- Transaction log growth monitoring.
- CDC lag monitoring.
- Disaster recovery and failover procedures.
- Explicit handling of schema changes.

CDC is less intrusive than repeatedly scanning large tables, but it is not free. Capture, change-table writes, retention, and transaction log management consume resources.

### **5.5 CDC operation codes**

SQL Server CDC represents source modifications using operation metadata.

| Operation | Meaning | Image                         |
| --------- | ------- | ----------------------------- |
| 1         | DELETE  | Before deletion               |
| 2         | INSERT  | Inserted row                  |
| 3         | UPDATE  | Before update, when requested |
| 4         | UPDATE  | After update                  |

For example:

```sql
UPDATE dbo.Transactions
SET Status = 'POSTED'
WHERE TransactionId = 'T001';
```

The capture output can include:

| Commit LSN | Operation | ID   | Status  |
| ---------- | --------- | ---- | ------- |
| LSN-A      | 3         | T001 | PENDING |
| LSN-A      | 4         | T001 | POSTED  |

The before-image is useful for audit history and incremental aggregate maintenance. The after-image is useful for materializing the current state.

Important CDC metadata includes:

| Column           | Purpose                                                             |
| ---------------- | ------------------------------------------------------------------- |
| `__$start_lsn`   | Commit LSN associated with the change                               |
| `__$seqval`      | Log operation sequence information                                  |
| `__$operation`   | Change type                                                         |
| `__$update_mask` | Captured-column update bitmap                                       |
| `__$command_id`  | Ordering information in change-table implementations that expose it |

Microsoft distinguishes between sequence and command ordering metadata; do not assume that sorting by `__$seqval` alone provides a universally valid ordering contract. Use supported CDC enumeration functions and a connector that preserves source ordering. Direct queries against internal change tables should not be the default extraction API.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+2



### **5.6 Reading CDC changes incrementally**

```sql
DECLARE @from_lsn binary(10);
DECLARE @to_lsn binary(10);

SET @from_lsn =
    sys.fn_cdc_get_min_lsn('dbo_Transactions');

SET @to_lsn =
    sys.fn_cdc_get_max_lsn();

SELECT *
FROM cdc.fn_cdc_get_all_changes_dbo_Transactions(
    @from_lsn,
    @to_lsn,
    'all update old'
);
```

The function uses inclusive boundaries.

For subsequent extraction:

```sql
SET @from_lsn =
    sys.fn_cdc_increment_lsn(@last_committed_lsn);
```

The next range becomes:

```plaintext
Previously committed range: [A ... B]

Next requested range:       [successor(B) ... C]
```

The correct consumer algorithm is:

```plaintext
1. Read the durable consumer checkpoint.
2. Obtain the current minimum retained CDC LSN.
3. Obtain the current maximum captured CDC LSN.
4. Calculate the next starting LSN.
5. Validate the extraction range.
6. Read all changes for that range.
7. Durably commit them to the destination.
8. Record the successfully committed source boundary.
9. Repeat.
```

A critical distinction:

`sys.fn_cdc_get_max_lsn()` represents the available CDC capture horizon, not necessarily the newest transaction record in the underlying log.

If cleanup has already removed part of the requested range, the consumer must fail explicitly rather than silently skip missing changes.

### **5.7 The initial snapshot problem**

A CDC stream normally contains changes occurring after capture begins. It does not automatically reconstruct all historical data already in the source database.

An initial snapshot is therefore necessary.

Consider:

```plaintext
Accounts existing before CDC:    2,000,000
New accounts after CDC starts:         500
```

If you ingest only the CDC stream, you might receive 500 accounts and miss two million existing accounts.

A snapshot provides the baseline state. CDC maintains it afterward.

The dangerous part is the transition between snapshot and CDC.

```plaintext
Incorrect approach:

09:00  Begin copying source table
09:02  Transaction T1 changes Account A
09:05  Finish snapshot
09:05  Start CDC from current position

Result:
T1 may be absent from both the snapshot and CDC output.
```

A correct design must establish a consistent relationship between snapshot visibility and the source log boundary.

Conceptual online bootstrap. An actual connector must coordinate the snapshot and log boundary, including any overlap.

Production approaches include:

- Connector-managed consistent snapshots.
- Snapshot isolation combined with a documented log-boundary protocol.
- Controlled source quiescence during bootstrap.
- Chunked incremental snapshots with version fencing and reconciliation.

Simply reading the maximum CDC LSN and then selecting the table in an unrelated transaction is not sufficient to prove a gap-free online snapshot. Capture lag and concurrent commits must be accounted for.

### **5.8 Change Tracking versus CDC**

SQL Server Change Tracking answers a narrower question:

> Which primary keys changed since a particular synchronization version?

It generally does not preserve every intermediate row image.

Example configuration:

```sql
ALTER DATABASE BankingLab
SET CHANGE_TRACKING = ON
(
    CHANGE_RETENTION = 3 DAYS,
    AUTO_CLEANUP = ON
);
GO

ALTER TABLE dbo.Transactions
ENABLE CHANGE_TRACKING
WITH (TRACK_COLUMNS_UPDATED = ON);
```

Enumerate changed keys:

```sql
SELECT
    CT.TransactionId,
    CT.SYS_CHANGE_VERSION,
    CT.SYS_CHANGE_OPERATION,
    T.Amount,
    T.Status
FROM CHANGETABLE(
    CHANGES dbo.Transactions, @last_sync_version
) AS CT
LEFT JOIN dbo.Transactions AS T
    ON T.TransactionId = CT.TransactionId;
```

The left join is intentional. When a row has been deleted, its key may still be present in Change Tracking metadata even though the source row no longer exists.

For correct synchronization, capture the next synchronization version, validate the minimum valid version, and read the changes within a consistent transaction, typically using snapshot isolation where appropriately configured.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



| Capability                    | Change Tracking               | CDC                               |
| ----------------------------- | ----------------------------- | --------------------------------- |
| Identify changed keys         | Yes                           | Yes                               |
| Historical before-images      | No                            | Available                         |
| Historical after-images       | Not generally retained        | Available                         |
| Detect deletes                | Yes                           | Yes                               |
| Preserve intermediate changes | No guarantee                  | Yes, with all-changes processing  |
| Position                      | Synchronization version       | LSN                               |
| Best application              | Current-state synchronization | History and replication pipelines |

If you only need to synchronize a customer-reference table, Change Tracking may be enough.

If you need all transaction-status transitions for a banking audit trail, log-based CDC is typically the more suitable starting point.

### **5.9 Incremental watermark strategies**

Watermarks have different meanings depending on the layer.

| Watermark type            | Example                        | Responsibility                     |
| ------------------------- | ------------------------------ | ---------------------------------- |
| Extraction position       | SQL Server LSN                 | Which source changes were consumed |
| Synchronization version   | Change Tracking version        | Which changed keys were consumed   |
| Timestamp high-water mark | `modified_at`                  | Which source rows were queried     |
| File-ingestion checkpoint | Discovered file identities     | Which files were processed         |
| Event-time watermark      | Maximum event time minus delay | Bound state and handle late events |

These must not be treated as interchangeable.

#### **Timestamp-based incremental extraction**

```sql
SELECT *
FROM dbo.Transactions
WHERE ModifiedAt > @last_watermark
  AND ModifiedAt <= @upper_boundary;
```

Problem: if many rows share the same timestamp and pagination stops partway through that timestamp, rows can be skipped.

A composite pagination watermark helps:

```sql
SELECT TOP (@batch_size) *
FROM dbo.Transactions
WHERE
    (
        ModifiedAt > @last_time
        OR
        (
            ModifiedAt = @last_time
            AND TransactionId > @last_id
        )
    )
    AND ModifiedAt <= @upper_time
ORDER BY ModifiedAt, TransactionId;
```

This addresses stable pagination ties, but it does **not** solve every correctness problem:

- Late commits can have earlier modification timestamps.
- An application may backdate timestamps.
- The same record can be modified twice within timestamp precision.
- Physical deletes are invisible.
- Concurrent reads may observe different source states.

SQL Server `rowversion` can help identify modifications, but it is not a time or a reliable transaction commit-order cursor by itself.

When correctness requires exhaustive committed changes, prefer a defined log-based or version-based change capture mechanism.

### **5.10 Worked calculation — CDC retention**

Assume a source generates:

- 500 changes per second.
- Average captured event size: 800 bytes.
- Retention: 72 hours.

Change count:

\\[ 500 \times 72 \times 3600 =129{,}600{,}000 \\]

Estimated raw payload volume:

\\[ 129{,}600{,}000 \times 800 =103.68\text{ GB} \\]

Actual SQL Server CDC storage may be larger because of row metadata, indexing, before-images, page overhead, and update patterns.

Now assume:

- Ingestion outage: 24 hours.
- Recovery processing capacity: 2,000 changes/s.
- New changes continue arriving at 500 changes/s.

Backlog:

\\[ B = 500 \times 24 \times 3600 =43{,}200{,}000 \\]

Net catch-up rate:

\\[ R\_{\text{net}}=2000-500=1500 \\]

Catch-up time:

\\[ T=\frac{43{,}200{,}000}{1500} =28{,}800\text{ seconds} =8\text{ hours} \\]

The pipeline would regain its steady state approximately 32 hours after the outage began, assuming these rates remain stable.

Retention must account for detection, repair, backlog processing and a safety margin. Having enough retention for the outage alone is not an adequate design guarantee.

### **CDC backlog and recovery calculator**

Incoming changes / second

500

Recovery processing capacity / second

2,000

Outage duration

24 hours

Backlog

# **43.20M**

events

Net recovery rate

# **1,500**

events/sec

Catch-up duration

## **8.0 h**

Total time to steady state

## **32.0 h**

Assumes constant arrival and processing rates, no additional downtime and no processing bottlenecks.

### **5.11 Idempotency, deduplication and ordering**

A deterministic transformation is not automatically an idempotent pipeline.

For an operation \\(F\\), idempotency means:

\\[ F(F(S,e),e)=F(S,e) \\]

Where \\(S\\) is the current state and \\(e\\) is an event.

Consider two SQL statements.

Non-idempotent:

```sql
UPDATE Accounts
SET Balance = Balance - 100
WHERE AccountId = 1001;
```

Reprocessing this operation subtracts another 100.

Potentially idempotent:

```sql
UPDATE Accounts
SET Balance = 900
WHERE AccountId = 1001
  AND SourceVersion < 12;
```

Reprocessing version 12 does not mutate the record again.

There are three separate engineering responsibilities:

| Responsibility         | Question                                        |
| ---------------------- | ----------------------------------------------- |
| Delivery deduplication | Have I already committed this particular batch? |
| Event deduplication    | Have I already accepted this logical event?     |
| State ordering         | Is this event newer than the current record?    |

A pipeline that implements only one of these can still be incorrect.

Consider this sequence:

| Arrival | Transaction | Version | Operation | Result             |
| ------- | ----------- | ------- | --------- | ------------------ |
| 1       | T001        | 1       | INSERT    | Insert             |
| 2       | T001        | 2       | UPDATE    | Update             |
| 3       | T001        | 2       | UPDATE    | Ignore duplicate   |
| 4       | T001        | 1       | INSERT    | Ignore older state |
| 5       | T001        | 3       | DELETE    | Tombstone          |
| 6       | T001        | 2       | UPDATE    | Ignore older state |

Without retaining deletion ordering information, arrival 6 could resurrect deleted data.

This is the purpose of a **tombstone**.

```plaintext
TransactionID: T001
SourceVersion: 3
IsDeleted:     true
```

A later legitimate event with version 4 can restore the record if the source's business semantics permit it. Version 2 cannot.

### **5.12 Exactly-once semantics**

There are three commonly discussed delivery guarantees.

| Guarantee            | Duplicates possible           | Loss possible                                 |
| -------------------- | ----------------------------- | --------------------------------------------- |
| At-most-once         | No repeat delivery            | Yes                                           |
| At-least-once        | Yes                           | Not within its guaranteed recovery conditions |
| Exactly-once effects | No duplicate committed effect | Not within its guaranteed recovery conditions |

A distributed pipeline frequently achieves exactly-once **effects** by combining at-least-once delivery with idempotent or transactional state changes.

The classic failure window:

```plaintext
1. Read event E.
2. Write E to destination.
3. Destination commits.
4. Process crashes.
5. Source checkpoint was not updated.
6. E is delivered again.
```

If the destination is not idempotent, the second delivery creates a duplicate effect.

There are several solutions:

- Atomic state and checkpoint transaction in one database.
- Transactional message consumption and production within a supported system.
- Durable event identity with idempotent destination writes.
- Sink-specific transaction identifiers.
- A transactional outbox and reconciliation protocol.

There is no universal exactly-once guarantee across arbitrary external databases, APIs, emails, and storage systems.

The guarantees depend on the complete source-processing-sink protocol.

### **5.13 Schema evolution**

Source changes are not limited to data values.

| Schema change       | Example                       | Compatibility concern               |
| ------------------- | ----------------------------- | ----------------------------------- |
| Add nullable column | `channel`                     | Often compatible                    |
| Add required column | `risk_class NOT NULL`         | Historical records need values      |
| Widen type          | INT → BIGINT                  | Consumer and target compatibility   |
| Narrow type         | BIGINT → SMALLINT             | Overflow or data loss               |
| Rename column       | `amt` → `amount`              | Potentially interpreted as drop/add |
| Change scale        | DECIMAL(20,4) → DECIMAL(20,2) | Precision loss                      |
| Drop column         | Remove currency               | Downstream business semantics       |
| Change primary key  | New transaction identity      | Deduplication and merge correctness |

A robust pipeline uses:

```plaintext
Source schema
    |
    v
Schema contract validation
    |
    +-- Compatible ------> Accept
    |
    +-- Unknown ---------> Preserve / quarantine
    |
    +-- Breaking -------> Stop or controlled migration
```

For banking records, monetary-type changes deserve particular attention. Automatically coercing a decimal amount to a floating-point value can introduce reconciliation errors.

CDC capture instances also have a captured-column definition; changing the source table does not mean every existing capture instance suddenly provides the new contract. Schema migrations must coordinate source capture and downstream consumption.

## **6. Implementation — Python, SQL Server, Spark and Databricks**

### **6.1 Banking source preparation package**

I have implemented and tested the first reusable artifact of our banking lakehouse capstone.

## **Banking Lakehouse — Milestone M01**

Python implementation, synthetic data, regression tests and reconciliation evidence

18/18 tests passed

banking-m01.zip

Source datasets

# **6**

Normal transaction fixture

# **20,000**

CDC delivery batches

# **4**

Package structure:

```plaintext
banking-m01/
├── README.md
├── DATA_DICTIONARY.md
├── pipeline.py
├── test_pipeline.py
├── pipeline-results.json
├── regression.txt
└── fixtures/
    ├── manifest.json
    ├── source/
    │   ├── customers.csv
    │   ├── accounts.csv
    │   ├── transactions.jsonl
    │   ├── branches.csv
    │   ├── products.csv
    │   └── exchange_rates.jsonl
    ├── normal/
    │   └── transactions.jsonl
    └── batches/
        ├── arrival_date=2026-12-25/
        │   └── batch-001.jsonl
        ├── arrival_date=2026-12-26/
        │   └── batch-002.jsonl
        └── arrival_date=2026-12-27/
            ├── batch-003.jsonl
            └── batch-004.jsonl
```

The three important categories of data are:

- **Golden dataset:** small, deterministic data with known expected business results.
- **Normal dataset:** 20,000 synthetic transactions for future transformation, skew and performance experiments.
- **Change batches:** deliberately constructed sequences containing updates, deletes, duplicates, late events and invalid records.

The golden dataset continues our 100-transaction example from Lesson 02.

### **6.2 Data contracts**

The implementation follows the six canonical datasets in our master roadmap.

| Dataset        | Grain                           | Fixture rows |
| -------------- | ------------------------------- | ------------ |
| Customers      | Customer ID + source version    | 1,001        |
| Accounts       | Account ID                      | 2,000        |
| Transactions   | Transaction ID + source version | 100 golden   |
| Branches       | Branch ID                       | 20           |
| Products       | Product ID                      | 12           |
| Exchange rates | Rate date + currency pair       | 1,825        |

The separate normal transaction fixture contains 20,000 rows.

A typical transaction event:

```json
{
  "transaction_id": "L02-T001",
  "account_id": "A001",
  "source_version": 2,
  "operation": "UPDATE",
  "amount": "11.0000",
  "currency": "SGD",
  "direction": "CREDIT",
  "status": "POSTED",
  "event_at": "2026-12-25T01:00:00+00:00",
  "posted_at": "2026-12-25T01:00:00+00:00"
}
```

Design decisions:

- Monetary amounts use fixed decimal precision.
- Timestamps are stored in UTC.
- Business dates are calculated in `Asia/Singapore`.
- Debit and credit directions determine signed movement under the lab's simplified account convention.
- Currency conversion is separate from native-currency reconciliation.
- `source_version` represents a synthetic per-key ordering sequence, not a real SQL Server LSN.
- All customer and account information is synthetic.

### **6.3 Implementing precise monetary transformations**

Never use floating-point arithmetic as the authoritative representation of money in a reconciliation pipeline.

```python
from decimal import Decimal

amount = Decimal("12.3456")

signed_amount = (
    amount
    if direction == "CREDIT"
    else -amount
)
```

Compare:

```python
print(0.1 + 0.2)
# 0.30000000000000004

print(Decimal("0.1") + Decimal("0.2"))
# 0.3
```

The local implementation maintains reconciliation totals in units of one ten-thousandth of a currency unit.

```python
scale = Decimal("10000")

amount = Decimal("12.3456")
units = int(amount * scale)

assert units == 123456
```

The SQL Server and Spark representations will use:

```sql
DECIMAL(20, 4)
```

Exchange rates use:

```sql
DECIMAL(20, 8)
```

Multiplication and aggregate result types also need sufficient precision. In a real financial pipeline, overflow and rounding behavior should be explicitly defined.

### **6.4 Internal storage implementation**

The Python pipeline uses SQLite as a lightweight transactional storage engine.

This is useful because we can investigate the processing semantics before introducing Spark clusters and Delta Lake.

Four tables form its core.

| Table           | Key                          | Responsibility                       |
| --------------- | ---------------------------- | ------------------------------------ |
| `ledger`        | Delivery sequence            | Durable batch checkpoint             |
| `raw`           | Batch sequence + row ordinal | Preserve delivery and classification |
| `events`        | Event ID + source version    | Unique accepted event history        |
| `current_state` | Entity ID                    | Latest version and tombstone         |

The transactional configuration used in the actual implementation:

```python
db = sqlite3.connect(path, isolation_level=None)

db.execute("PRAGMA foreign_keys=ON")
db.execute("PRAGMA journal_mode=WAL")
db.execute("PRAGMA synchronous=FULL")
```

Database state and the checkpoint share a transaction boundary.

```sql
CREATE TABLE IF NOT EXISTS ledger (
    seq INTEGER PRIMARY KEY,
    digest TEXT NOT NULL,
    row_count INTEGER NOT NULL
);

CREATE TABLE IF NOT EXISTS current_state (
    id TEXT PRIMARY KEY,
    version INTEGER NOT NULL,
    deleted INTEGER NOT NULL,
    payload TEXT NOT NULL
);
```

This allows the pipeline to commit its state and checkpoint together.

Do not assume that the same atomicity automatically exists across multiple independent Delta tables or external systems.

### **6.5 Batch identity**

Each delivery has a manifest entry.

```json
{
  "seq": 3,
  "path": "batches/arrival_date=2026-12-27/batch-003.jsonl",
  "rows": 6,
  "sha256": "..."
}
```

Before processing:

1. Calculate the file's SHA-256 digest.
2. Compare it with the manifest.
3. Validate its row count.
4. Check whether the delivery sequence has already been committed.
5. Reject missing delivery sequences.
6. Reject a reused sequence with different content.

A simplified representation:

```python
if existing_batch:
    if existing_batch.digest == incoming_digest:
        return "REPLAY"

    raise ValueError("Batch identity collision")

if incoming_sequence != last_checkpoint + 1:
    raise ValueError("Delivery sequence gap")
```

The digest detects content changes; it does not independently prove who produced the file. Production manifests may need authentication and trusted transport.

### **6.6 Event-processing algorithm**

The implemented pipeline classifies each delivery into one of four categories.

```plaintext
APPLIED
DUPLICATE
STALE
QUARANTINE
```

The essential algorithm is:

```python
def process_event(event, current, previous_event):
    if not valid(event):
        return "QUARANTINE"

    if previous_event is not None:
        if previous_event == event:
            return "DUPLICATE"

        return "QUARANTINE"  # conflicting version

    if current is not None:
        if event["source_version"] <= current["version"]:
            return "STALE"

    return "APPLIED"
```

For a valid event:

- `INSERT` produces the record.
- `UPDATE` replaces the previous state with a newer state.
- `DELETE` creates a tombstone.
- A lower source version is retained in accepted event history but cannot overwrite current state.
- Different content with the same event identity is quarantined.

A version conflict is different from a duplicate.

```plaintext
T001, version 2, amount 11
T001, version 2, amount 99
```

These two events cannot both be the authoritative version 2.

Do not arbitrarily choose one using ingestion time and silently discard the other.

The lab preserves the first accepted version and blocks publication until the conflict is resolved.

### **6.7 Atomic checkpointing**

The actual implementation uses the following transaction structure, simplified here for teaching:

```python
db.execute("BEGIN IMMEDIATE")

try:
    validate_delivery()

    for event in events:
        validate_and_apply(event)

    record_batch_checkpoint()

    db.execute("COMMIT")

except BaseException:
    if db.in_transaction:
        db.execute("ROLLBACK")

    raise
```

The package also provides three fault-injection points:

```python
fail="mid_batch"
fail="before_commit"
fail="after_commit"
```

These allow us to distinguish:

- Partial work that must roll back.
- Work that has not committed.
- Work that committed but whose acknowledgement was lost.

### **6.8 SQL Server extraction through Spark JDBC**

For bounded extraction, Spark can load relational data using JDBC.

The following is an environment-dependent example for a future Databricks workspace, not a live extraction performed in today's lab.

```python
jdbc_url = (
    "jdbc:sqlserver://YOUR_SERVER:1433;"
    "databaseName=Banking;"
    "encrypt=true;"
    "trustServerCertificate=false;"
)

accounts_df = (
    spark.read
    .format("jdbc")
    .option("url", jdbc_url)
    .option("dbtable", "dbo.Accounts")
    .option("user", ingestion_user)
    .option("password", ingestion_password)
    .option("driver",
            "com.microsoft.sqlserver.jdbc.SQLServerDriver")
    .load()
)
```

Retrieve credentials through an approved secret or connection mechanism, not hardcoded notebook strings.

Parallel extraction can use a suitable numeric partition column.

```python
accounts_df = (
    spark.read
    .format("jdbc")
    .option("url", jdbc_url)
    .option("dbtable", "dbo.Accounts")
    .option("user", ingestion_user)
    .option("password", ingestion_password)
    .option("partitionColumn", "AccountNumber")
    .option("lowerBound", "1")
    .option("upperBound", "10000000")
    .option("numPartitions", "8")
    .load()
)
```

Important considerations:

- Parallel JDBC partitions can create concurrent source connections.
- Partition bounds are used to calculate partition strides, not to define the extraction filter.
- Source data distribution can make partitions uneven.
- Multiple connections do not automatically share one consistent source snapshot.
- Increasing parallelism may increase pressure on the OLTP database.

JDBC parallelism is an extraction performance mechanism, not a CDC correctness protocol.

### **6.9 Bronze ingestion in Databricks**

For the banking capstone, we will use the roadmap's `banking_dev` schema inside an appropriately configured catalog.

Example future table:

```sql
CREATE TABLE IF NOT EXISTS banking_dev.bronze_transactions (
    transaction_id STRING,
    account_id STRING,
    source_version BIGINT,
    operation STRING,
    amount STRING,
    currency STRING,
    direction STRING,
    status STRING,
    event_at STRING,
    posted_at STRING,
    channel STRING,
    ingestion_time TIMESTAMP
)
USING DELTA;
```

Notice that Bronze can retain source values in their original representation.

This is useful for:

- Preserving invalid records.
- Auditing source payloads.
- Reprocessing historical data.
- Understanding changes in source contracts.

For stronger preservation, a production Bronze design should retain the original payload or a lossless raw representation, not merely the recognized columns.

### **6.10 Incremental file ingestion using Auto Loader**

Databricks Auto Loader incrementally discovers and ingests files from cloud object storage.

```python
from pyspark.sql import functions as F

landing_path = "/Volumes/YOUR_CATALOG/banking_dev/landing"

checkpoint_path = (
    "/Volumes/YOUR_CATALOG/banking_dev/pipeline_state"
    "/transactions_bronze"
)

schema_path = (
    "/Volumes/YOUR_CATALOG/banking_dev/pipeline_state"
    "/transactions_schema"
)

raw_df = (
    spark.readStream
    .format("cloudFiles")
    .option("cloudFiles.format", "json")
    .option("cloudFiles.schemaLocation", schema_path)
    .load(landing_path)
    .withColumn("ingestion_time", F.current_timestamp())
)

query = (
    raw_df.writeStream
    .format("delta")
    .option("checkpointLocation", checkpoint_path)
    .trigger(availableNow=True)
    .toTable("banking_dev.bronze_transactions")
)
```

Adjust the catalog, volume, permissions and schema strategy for the workspace.

`availableNow=True` is valuable for scheduled incremental processing:

```plaintext
Run 1:  process available backlog, then terminate
Run 2:  resume from checkpoint, process new data
Run 3:  resume again
```

Auto Loader records discovered file state in its checkpoint and can provide file-ingestion guarantees with a suitable sink and configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud



However:

> File deduplication is not transaction deduplication.

Two different files can contain the same banking transaction. Business event keys and ordering are still necessary.

### **6.11 Silver transformation in PySpark**

```python
from pyspark.sql import functions as F

spark.conf.set("spark.sql.session.timeZone", "UTC")

bronze = spark.table(
    "banking_dev.bronze_transactions"
)

silver_prepared = (
    bronze
    .withColumn(
        "amount_decimal",
        F.expr("try_cast(amount AS DECIMAL(20,4))")
    )
    .withColumn(
        "posted_timestamp",
        F.expr("try_cast(posted_at AS TIMESTAMP)")
    )
    .withColumn(
        "business_date",
        F.to_date(
            F.from_utc_timestamp(
                "posted_timestamp",
                "Asia/Singapore"
            )
        )
    )
    .withColumn(
        "signed_amount",
        F.when(
            F.col("direction") == "CREDIT",
            F.col("amount_decimal")
        ).when(
            F.col("direction") == "DEBIT",
            -F.col("amount_decimal")
        )
    )
)
```

An initial validity expression:

```python
valid = (
    F.col("transaction_id").isNotNull()
    & F.col("source_version").isNotNull()
    & (F.col("source_version") > 0)
    & F.col("amount_decimal").isNotNull()
    & (F.col("amount_decimal") > 0)
    & F.col("posted_timestamp").isNotNull()
    & F.col("direction").isin("CREDIT", "DEBIT")
    & F.col("operation").isin(
        "INSERT", "UPDATE", "DELETE"
    )
)

accepted = silver_prepared.filter(
    F.coalesce(valid, F.lit(False))
)

quarantine = silver_prepared.filter(
    ~F.coalesce(valid, F.lit(False))
)
```

This is a teaching starter, not the complete validation contract. The production equivalent must additionally check precision loss during casts, source-version conflicts, currencies, reference-data joins and schema compatibility.

### **6.12 Applying CDC using Delta Lake MERGE**

First, create a current-state table:

```sql
CREATE TABLE IF NOT EXISTS banking_dev.silver_transactions (
    transaction_id STRING,
    account_id STRING,
    source_version BIGINT,
    amount DECIMAL(20,4),
    currency STRING,
    direction STRING,
    status STRING,
    is_deleted BOOLEAN
)
USING DELTA;
```

Before merging, establish that:

1. The batch contains only accepted events.
2. Conflicting payloads for the same event version have been rejected.
3. Previously accepted versions have been checked against a durable event history.
4. There is at most one latest source row per target key.

For valid full-image events, select the latest version:

```python
from pyspark.sql.window import Window

latest_window = (
    Window
    .partitionBy("transaction_id")
    .orderBy(F.col("source_version").desc())
)

latest_changes = (
    validated_changes
    .withColumn(
        "_rn",
        F.row_number().over(latest_window)
    )
    .filter(F.col("_rn") == 1)
    .drop("_rn")
)

latest_changes.createOrReplaceTempView(
    "latest_transaction_changes"
)
```

Then:

```sql
MERGE INTO banking_dev.silver_transactions AS t
USING latest_transaction_changes AS s

ON t.transaction_id = s.transaction_id

WHEN MATCHED
 AND s.source_version > t.source_version
THEN UPDATE SET
    t.account_id = s.account_id,
    t.source_version = s.source_version,
    t.amount = s.amount_decimal,
    t.currency = s.currency,
    t.direction = s.direction,
    t.status = s.status,
    t.is_deleted = (s.operation = 'DELETE')

WHEN NOT MATCHED
THEN INSERT (
    transaction_id,
    account_id,
    source_version,
    amount,
    currency,
    direction,
    status,
    is_deleted
)
VALUES (
    s.transaction_id,
    s.account_id,
    s.source_version,
    s.amount_decimal,
    s.currency,
    s.direction,
    s.status,
    s.operation = 'DELETE'
);
```

The version comparison makes already-applied older or equal versions no-ops.

The tombstone ensures that an older event cannot recreate a deleted target record.

The target can expose its active state through a view:

```sql
CREATE OR REPLACE VIEW banking_dev.current_transactions AS
SELECT *
FROM banking_dev.silver_transactions
WHERE is_deleted = false;
```

**Important limitation:** collapsing a batch to its latest event per key is appropriate for a current-state projection with full after-images. It is not appropriate for preserving every historical transition or applying partial updates that depend on earlier events.

### **6.13 Spark Structured Streaming and foreachBatch**

Streaming DataFrames can be processed in micro-batches.

```python
def apply_batch(microbatch_df, batch_id):
    if microbatch_df.isEmpty():
        return

    # Validate event identities.
    # Validate source order.
    # Detect version conflicts.
    # Prepare one latest full-image change per key.
    # Apply an idempotent Delta MERGE.
    # Propagate processing failures to the streaming engine.


query = (
    change_stream.writeStream
    .foreachBatch(apply_batch)
    .option(
        "checkpointLocation",
        silver_checkpoint_path
    )
    .start()
)
```

This is the integration pattern, rather than a fully implemented streaming sink.

`foreachBatch` allows batch-oriented operations such as `MERGE` inside a streaming query, but its arbitrary sink writes provide at-least-once guarantees by default. The developer must establish idempotent results.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



For appropriate append operations, Delta supports a transaction application ID and transaction version:

```python
(
    microbatch_df.write
    .format("delta")
    .option("txnAppId", stream_application_id)
    .option("txnVersion", batch_id)
    .mode("append")
    .saveAsTable(target_table)
)
```

Reusing the same application ID and transaction version allows Delta to recognize repeated writes.

If a checkpoint is intentionally recreated and batch numbering restarts, the application ID must be managed accordingly.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud



Do not assume that successful writes to several independent tables within one `foreachBatch` function become a single atomic multi-table transaction.

### **6.14 Databricks managed CDC**

Databricks provides higher-level CDC processing capabilities through Lakeflow.

| Capability                           | Responsibility                                      |
| ------------------------------------ | --------------------------------------------------- |
| Lakeflow Connect                     | Ingest data from supported external systems         |
| Lakeflow Spark Declarative Pipelines | Define and execute transformation pipelines         |
| AUTO CDC                             | Apply ordered changes to target streaming tables    |
| AUTO CDC FROM SNAPSHOT               | Derive changes between complete snapshots           |
| Delta Change Data Feed               | Expose row changes from supported analytical tables |

The documented SQL Server Lakeflow Connect integration supports SQL Server CDC and Change Tracking. Its configuration, connectivity, privileges, available architectures and deployment requirements depend on the cloud and workspace environment.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud+2



Illustrative Lakeflow pipeline SQL:

```sql
CREATE OR REFRESH STREAMING TABLE
    silver_transactions;

CREATE FLOW transactions_cdc
AS AUTO CDC INTO silver_transactions
FROM STREAM(validated_transaction_changes)

KEYS (transaction_id)

APPLY AS DELETE WHEN operation = 'DELETE'

SEQUENCE BY source_version

COLUMNS * EXCEPT (operation)

STORED AS SCD TYPE 1;
```

This SQL belongs in a supported Lakeflow pipeline environment, rather than being interchangeable with arbitrary standalone Spark SQL execution.

AUTO CDC reduces the amount of manual merge and ordering logic, provided the sequencing column represents the correct source order and events meet the required uniqueness contract.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



SCD Type 1 keeps the latest state.

SCD Type 2 preserves historical versions, which we will study in greater depth during the data modeling phase.

### **6.15 Delta Change Data Feed versus SQL Server CDC**

These operate at different points in the pipeline.

```plaintext
SQL Server database
       |
       | SQL Server CDC
       v
Bronze Delta table
       |
       v
Silver Delta table
       |
       | Delta Change Data Feed
       v
Downstream Gold processing
```

For the widely used explicitly enabled Delta CDF pattern:

```sql
ALTER TABLE banking_dev.silver_transactions
SET TBLPROPERTIES (
    delta.enableChangeDataFeed = true
);
```

Read a selected version range:

```sql
SELECT *
FROM table_changes(
    'banking_dev.silver_transactions',
    1,
    5
);
```

CDF metadata includes:

```plaintext
_change_type
_commit_version
_commit_timestamp
```

Delta's commit version is a table-local analytical transaction version, not the original SQL Server LSN.

Databricks documentation also describes automatic change data feed for eligible tables and runtimes. We will revisit those prerequisites in the Delta Lake phase.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



Neither CDC nor CDF should automatically be treated as a permanent archive. Their retained history is subject to applicable retention and cleanup policies.

## **7. Execution diagrams and internal processing flows**

### **7.1 End-to-end incremental banking architecture**

SQL Server — System of record

Accounts · Customers · Transactions

**Log-based extraction**

Snapshot coordination, source LSN ranges, CDC metadata

ADLS landing / Bronze Delta

Durable immutable deliveries and raw events

**Validation and ordering**

Business keys · Event versions · Schema · Currency · Reference integrity

Silver

Event history and current state

Quarantine

Invalid or conflicting events

**Reconciliation and publication gate**

Source counts, signed monetary totals, exception handling

Gold — Approved analytical outputs

This is our proposed enterprise architecture. Today's executed laboratory validates the local processing and recovery semantics, not the full cloud deployment.

### **7.2 Pipeline state machine**

Fatal validation or transaction errors cause rollback. Row-level quality exceptions follow the configured quarantine policy instead.

### **7.3 Failure boundaries**

| Failure moment                                  | Destination committed? | Checkpoint advanced?           | Recovery           |
| ----------------------------------------------- | ---------------------- | ------------------------------ | ------------------ |
| Before reading                                  | No                     | No                             | Read again         |
| During transformation                           | No, in local model     | No                             | Roll back          |
| Before commit                                   | No                     | No                             | Retry entire batch |
| After successful commit, before acknowledgement | Yes                    | Yes, atomically in local model | Recognize replay   |
| After acknowledgement                           | Yes                    | Yes                            | Process next batch |

In a distributed pipeline with separate sink and checkpoint transactions, the fourth row can instead have a committed destination and old checkpoint. This is why the destination must be replay-safe.

### **7.4 Spark physical execution implications**

Consider the classification and latest-version selection:

```python
window = (
    Window
    .partitionBy("transaction_id")
    .orderBy(F.col("source_version").desc())
)
```

An illustrative Spark physical plan is:

```plaintext
Filter: rn = 1
  |
Window: row_number()
  |
Sort: transaction_id, source_version DESC
  |
Exchange: hashpartitioning(transaction_id)
  |
Project + Filter
  |
Scan
```

The `Exchange` represents a shuffle when input distribution does not already satisfy the required partitioning. The sort establishes local ordering for the window operation.

A large CDC stream can therefore consume:

- Network bandwidth during shuffles.
- Executor memory for sorting and aggregation.
- CPU for hashing, parsing and serialization.
- Temporary storage when sort or shuffle operations spill.

Inspect the actual plan in a future Spark environment:

```python
latest_changes.explain("formatted")
```

The displayed plan above is illustrative, not a captured execution plan.

### **7.5 Event-time watermarks in Spark**

Suppose a streaming aggregation has a ten-minute watermark delay and observes event times up to 10:30.

Its conceptual event-time watermark is approximately 10:20, subject to the streaming engine's progress and watermark rules.

```python
windowed = (
    transaction_stream
    .withWatermark("event_at", "10 minutes")
    .groupBy(
        F.window("event_at", "5 minutes"),
        "currency"
    )
    .agg(
        F.sum("signed_amount").alias("net_movement")
    )
)
```

The watermark helps stateful processing decide when old windows can be finalized and state evicted.

It does **not** indicate that all SQL Server source changes before 10:20 have been ingested.

A bank may use:

- Short event-time watermarks for near-real-time fraud signals.
- Longer reconciliation windows for corrections.
- Persistent Bronze retention for historical repair.
- Source LSN checkpoints independently of event-time watermarks.

## **8. Engineering comparisons and decision matrices**

### **8.1 Choosing an incremental strategy**

| Mechanism                  | Deletes                   | Change history                 | Source impact                  | Typical use                |
| -------------------------- | ------------------------- | ------------------------------ | ------------------------------ | -------------------------- |
| Full snapshot              | Detect through comparison | Limited by snapshots           | High for large sources         | Small reference tables     |
| Timestamp watermark        | Not automatically         | Last observed state            | Index and scan dependent       | Append-heavy sources       |
| SQL Server Change Tracking | Yes                       | Changed keys, not full history | Relatively low                 | Current-state replication  |
| SQL Server CDC             | Yes                       | Detailed captured changes      | Log capture and storage        | Transaction history        |
| Transactional outbox       | If represented as events  | Application-defined            | Additional writes and dispatch | Domain events              |
| File-based ingestion       | If encoded in payload     | Delivery-dependent             | Depends on producer            | Vendor and batch files     |
| Delta CDF                  | Yes                       | Analytical table changes       | Platform-dependent             | Downstream incremental ETL |

### **8.2 SQL Server versus Databricks**

| Responsibility         | SQL Server ecosystem          | Databricks ecosystem                                       |
| ---------------------- | ----------------------------- | ---------------------------------------------------------- |
| Operational extraction | CDC, Change Tracking, JDBC    | Lakeflow Connect, JDBC                                     |
| Pipeline execution     | SSIS, SQL Agent, Data Factory | Lakeflow Jobs and pipelines                                |
| Raw storage            | Staging heaps/tables          | Object storage and Bronze Delta                            |
| Upsert                 | T-SQL MERGE or explicit DML   | Delta MERGE, AUTO CDC                                      |
| Transaction boundaries | Database transactions         | Delta table transactions and supported platform mechanisms |
| Progress metadata      | Control tables                | Checkpoints and pipeline metadata                          |
| Change propagation     | CDC tables                    | Change Data Feed                                           |
| Historical recovery    | Backup/log restore            | Table history, retained data, replay                       |
| Fault detection        | SQL Agent, DMVs, alerts       | Pipeline event logs, Spark UI and job monitoring           |

One architectural difference is especially important.

SQL Server can commit updates to multiple local tables inside one database transaction.

Delta Lake provides transactional table operations, but ordinary independent writes to multiple Delta tables should not be assumed to have the same atomic multi-table semantics without an explicitly supported mechanism.

### **8.3 Batch, streaming, or micro-batch?**

| Requirement                           | Recommended starting design                    |
| ------------------------------------- | ---------------------------------------------- |
| Monthly reference-data report         | Batch                                          |
| Daily finance reconciliation          | Scheduled incremental batch                    |
| Transaction CDC every five minutes    | Micro-batch                                    |
| Fraud detection requiring low latency | Continuous streaming or frequent micro-batches |
| Historical migration                  | Bounded snapshot plus incremental catch-up     |
| Corrected historical regulatory data  | Controlled replay and reconciliation           |

Continuous streaming is not always necessary.

For many banking pipelines, scheduled micro-batches offer a practical balance of latency, operational simplicity, compute use and recovery.

## **9. Enterprise banking scenarios**

### **9.1 Transaction ingestion and daily financial reporting**

Our future enterprise capstone will use the following relationships:

Logical source relationships. Transactions join accounts by account ID and exchange rates by reporting date and currency pair.

Banking rules:

- Every valid transaction must reference an account.
- Every account must reference a customer, product and branch.
- Monetary calculations must preserve the currency and precision.
- Transaction corrections must not introduce duplicate movements.
- Every accepted source version should be explainable.
- Invalid records must be preserved for investigation.
- Publication requires successful reconciliation under the applicable policy.

### **9.2 Late-arriving transaction**

A payment is posted on December 25 but arrives at the analytical system on December 27.

```plaintext
posted_at:      2026-12-25
ingestion_date: 2026-12-27
amount:         SGD 12.3456
```

Which reporting date should be updated?

In our capstone, the business-date rule derives the date from `posted_at` converted to Singapore time.

Therefore, the December 25 aggregate must be corrected.

Partitioning only by arrival date and treating that date as the transaction's business date would produce incorrect results.

### **9.3 Singapore business-date boundary**

Consider the UTC timestamp:

```plaintext
2026-12-26 17:00:00 UTC
```

Convert to Singapore time:

```plaintext
2026-12-27 01:00:00 SGT
```

The business date is December 27, not December 26.

The supplied change fixture contains this boundary case and the regression tests verify the correct date.

### **9.4 Incremental aggregate mathematics**

Suppose the current net transaction amount for a reporting group is:

\\[ G=115.0000 \\]

An existing credit changes from SGD 1 to SGD 11.

The aggregate delta is:

\\[ \Delta G=11-1=10 \\]

A debit of SGD 2 is subsequently deleted:

\\[ \Delta G=0-(-2)=2 \\]

A late credit of SGD 12.3456 arrives:

\\[ \Delta G=12.3456 \\]

The final aggregate:

\\[ G'=115+10+2+12.3456 \\]

\\[ \boxed{G'=139.3456} \\]

This is the actual expected control for December 25, SGD, in the M01 fixture.

For a general update:

\\[ \Delta G=f(\text{after})-f(\text{before}) \\]

For an insert:

\\[ \Delta G=f(\text{after}) \\]

For a delete:

\\[ \Delta G=-f(\text{before}) \\]

If an update changes the grouping key, such as the business date, subtract from the old group and add to the new group.

This is why before-images or an existing materialized state are valuable for incremental aggregations.

### **9.5 Multi-currency reconciliation**

Suppose reporting results contain:

```plaintext
SGD net movement: +139.3456
USD net movement: -140.0000
```

Adding them directly would be meaningless.

Using the fixture's synthetic USD-to-SGD conversion rate of 1.35:

\\[ -140.0000 \times 1.35000000 =-189.0000\text{ SGD} \\]

Then:

\\[ 139.3456-189.0000 =-49.6544\text{ SGD} \\]

This conversion is an illustrative calculation using synthetic rates, not market data.

An enterprise system must also define:

- Applicable rate date.
- Rate source.
- Version of the rate.
- Rounding policy.
- Treatment of missing rates.
- Restatement behavior if a rate is corrected.

The lab deliberately quarantines a transaction without a corresponding FX rate. A more mature implementation might preserve its native-currency movement while independently blocking converted reporting.

### **9.6 Source deletes versus financial reversals**

This distinction is essential for banking.

A technical CDC delete means the source row was deleted.

That does not necessarily mean a financial transaction has been economically reversed.

In a genuine accounting system, a posted financial event would commonly require an explicitly recorded reversal or correcting entry rather than silent removal of historical economic activity.

Our lab tests generic CDC deletion semantics. It does not implement a double-entry accounting ledger, authorization or reversal workflow.

## **10. Practical laboratories, actual regression results and Milestone M01**

### **Laboratory 01 — Run the incremental pipeline**

**Environment:** Local Python 3.11 or newer. No Spark, cloud account or paid Databricks compute is required. An available timezone database is needed.

Extract the supplied ZIP file, then run:

```bash
cd banking-m01

python pipeline.py \
    --fixtures fixtures \
    --db m01.sqlite
```

Execute the same command again:

```bash
python pipeline.py \
    --fixtures fixtures \
    --db m01.sqlite
```

The second run must produce the same committed business state.

The included regression suite verifies that all four persistent tables remain unchanged on replay, not merely that the displayed aggregate is unchanged.

### **Laboratory 02 — Inspect the control manifest**

Open:

```plaintext
fixtures/manifest.json
```

The manifest contains:

- Source fixture row counts.
- SHA-256 file checksums.
- Batch paths and counts.
- Seed used for deterministic generation.
- Baseline financial control totals.
- Final financial control totals.
- Expected classification counts.
- Required exceptional event cases.

This is the foundation of reproducible data engineering.

You should not have to guess the correct output of a deterministic laboratory.

### **Laboratory 03 — Inspect the processed batches**

The actual fixture contains four batches.

| Batch     | Delivered rows | Contents                                                 |
| --------- | -------------- | -------------------------------------------------------- |
| 001       | 50             | First part of golden snapshot                            |
| 002       | 50             | Second part of golden snapshot                           |
| 003       | 6              | Updates, delete, late insert, boundary insert, duplicate |
| 004       | 8              | Stale event, duplicate, six invalid events               |
| **Total** | **114**        |                                                          |

The processing results observed from the executed pipeline:

### **Actual delivery classification**

# **114**

total delivered events

Applied

105

92.1%

Duplicate

2

1.8%

Stale

1

0.9%

Quarantined

6

5.3%

Current live records

# **101**

Tombstones

# **1**

Unique valid versions

# **106**

Checkpoint

# **4**

Verify the classification conservation equation:

\\[ 114=105+2+1+6 \\]

Verify current-state count:

\\[ 101=100+2-1 \\]

The two additions are new transaction identities. Updates change existing records without increasing the live record count.

### **Laboratory 04 — Perform actual reconciliation**

The observed pre-change and final net movements are:

| Business date | Currency | Baseline  | Final     |
| ------------- | -------- | --------- | --------- |
| 2026-12-25    | SGD      | 115.0000  | 139.3456  |
| 2026-12-25    | USD      | -140.0000 | -140.0000 |
| 2026-12-26    | SGD      | 365.0000  | 385.0000  |
| 2026-12-26    | USD      | -390.0000 | -390.0000 |
| 2026-12-27    | USD      | —         | -5.0000   |

### **Measured pipeline results — signed net movement**

Native SGD amounts only

Baseline

Final

S$0S$150S$300S$450Dec 25Dec 26

Native USD amounts only

Baseline

Final

US$-400US$-300US$-200US$-100US$0Dec 25Dec 26Dec 27

Baseline December 27 is zero movement because no baseline records exist for that group.

The local implementation matched all independently specified golden control totals.

For an eventual Databricks Gold table, the corresponding SQL reconciliation query could be:

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS transaction_count,
    SUM(
        CASE direction
            WHEN 'CREDIT' THEN amount
            WHEN 'DEBIT' THEN -amount
        END
    ) AS net_movement
FROM validated_current_transactions
WHERE is_deleted = false
  AND status = 'POSTED'
GROUP BY
    business_date,
    currency
ORDER BY
    business_date,
    currency;
```

### **Laboratory 05 — Fault injection**

The regression tests exercise three crash-equivalent points.

Transaction timeline

F1: during batch. F2: immediately before commit. F3: after commit but before caller receives success.

Actual outcome:

| Injection                         | Observed result                                   |
| --------------------------------- | ------------------------------------------------- |
| Mid-batch failure                 | All partial updates rolled back                   |
| Pre-commit failure                | No new state or checkpoint committed              |
| Lost acknowledgement after commit | Restart retained checkpoint and recognized replay |
| Repeated batch                    | No persistent table changes                       |
| Fresh target rebuild              | Identical reconciliation report                   |

These are local exception and restart tests, not simulations of a hard power failure or a distributed cloud outage.

### **Laboratory 06 — Regression suite**

Run:

```bash
python -m unittest -v
```

The suite was actually executed using Python 3.12.16.

# **18 / 18 passed**

Actual recorded execution time: 0.850 seconds

Source counts and manifest integrity

Dimension keys and customer history

Golden baseline

Final financial reconciliation

Replay preserves all four tables

Missing delivery detection

Digest mismatch detection

Row count mismatch detection

Batch identity collision

Mid-batch rollback

Pre-commit rollback

Lost acknowledgement and restart

Tombstone and stale-version handling

Quarantine and compatible schema change

Singapore business-date boundary

Normal dataset and independent decimal totals

Fresh-target rebuild

Deterministic fixture regeneration

Terminal summary:

```plaintext
----------------------------------------------------------------------
Ran 18 tests in 0.850s

OK
```

These are software regression tests, not a knowledge assessment.

### **Laboratory 07 — Investigate rejected records**

The pipeline deliberately received six invalid or conflicting events.

0123Invalid amountMissing IDOrphan accountMissing FXVersion conflict

| Rejection                  | Actual count |
| -------------------------- | ------------ |
| Invalid or null amount     | 2            |
| Missing transaction ID     | 1            |
| Unknown account            | 1            |
| Missing exchange rate      | 1            |
| Conflicting source version | 1            |
| **Total**                  | **6**        |

The pipeline result:

```json
{
  "checkpoint": 4,
  "current": 101,
  "deliveries": 114,
  "publication_gate": "BLOCKED",
  "tombstones": 1,
  "unique_valid_versions": 106
}
```

**Engineering validation passed**

The expected valid records, counts and financial totals reconciled successfully.

**Financial publication blocked**

Six intentional quality exceptions remain unresolved. The lab correctly prevents publication under its strict policy.

These outcomes are not contradictory.

A successful pipeline run can discover data that is unsuitable for business publication.

### **Laboratory 08 — Verify deterministic replay**

Regenerate all source data and replay into a new database:

```bash
python pipeline.py \
    --generate \
    --fixtures regenerated \
    --db rebuilt.sqlite
```

The regression suite verifies deterministic fixture regeneration using seed 42 and compares the newly generated manifest with the existing one.

This establishes a repeatable foundation for future lessons involving Spark, Delta Lake, dimensional modeling and performance comparisons.

### **Milestone M01 — Source data preparation**

According to our revised master roadmap, M01 requires:

- Six data fixtures.
- Data dictionary and manifest.
- Deterministic expected counts and totals.
- Representative event cases.
- A defined replay design.

All of these deliverables have now been produced and validated.

# **M01 — Completed**

Phase 01 source preparation and local validation

Milestones completed

1 / 12

8.33% of roadmap milestones

Six canonical banking source datasets

Golden and scale-oriented datasets

Data dictionary and source contracts

Deterministic fixture manifest and checksums

Expected counts and monetary controls

Insert, update and delete scenarios

Duplicate and stale event scenarios

Late arrivals and compatible schema evolution

Idempotent batch and event processing

Checkpointing, rollback and replay design

Executed regression suite

Observed reconciliation evidence

**Milestone completion scope:** local source preparation and testing are complete. A live SQL Server connector, Databricks workspace, Spark execution, distributed recovery tests and full banking accounting controls have not yet been implemented. They belong to subsequent phases.

## **11. Troubleshooting, anti-patterns and production best practices**

### **11.1 Common failures**

| Symptom                        | Diagnostic evidence                           | Recommended response                              |
| ------------------------------ | --------------------------------------------- | ------------------------------------------------- |
| Missing transactions           | Source count exceeds target count             | Inspect extraction ranges and snapshot boundary   |
| Duplicate transactions         | Repeated logical event keys                   | Enforce deterministic event identity              |
| Old data overwrites new data   | Decreasing source versions                    | Add monotonic version guards                      |
| Deleted rows reappear          | Older event after physical deletion           | Preserve tombstone ordering                       |
| CDC suddenly fails             | Requested LSN older than minimum retained LSN | Rebootstrap or recover retained changes           |
| Rising CDC lag                 | Capture horizon behind source                 | Inspect capture health and capacity               |
| Incorrect daily reports        | UTC used as local business date               | Apply reporting-timezone contract                 |
| Different totals on replay     | Non-idempotent transforms                     | Rebuild and compare deterministic state           |
| MERGE fails                    | Multiple source rows match target             | Validate and deterministically reduce source rows |
| Checkpoint cannot resume       | Missing/corrupt checkpoint data               | Use controlled recovery or replay                 |
| Sum differs unexpectedly       | Decimal cast, duplicate or FX mismatch        | Reconcile exact per-currency controls             |
| Schema change breaks ingestion | Source contract differs                       | Quarantine or conduct controlled migration        |

### **11.2 Anti-pattern: truncate and reload everything**

```sql
TRUNCATE TABLE warehouse_transactions;
```

Then load the entire source table every day.

For a sufficiently small source, a full snapshot may be entirely reasonable.

For large, continuously changing transaction datasets, it can cause:

- Excessive source I/O.
- Network transfer overhead.
- Repeated analytical computation.
- Temporary data unavailability.
- Difficult failure recovery.
- Loss of change history if not separately preserved.

### **11.3 Anti-pattern: update the checkpoint first**

```python
save_checkpoint(new_position)
write_to_target(data)
```

If the process crashes after the first line, the pipeline may permanently skip records.

A safe design commits the destination effect before advancing an external checkpoint, or commits both atomically when supported.

Any intermediate failure window requires a replay-safe destination.

### **11.4 Anti-pattern: arbitrary deduplication**

```python
df.dropDuplicates(["transaction_id"])
```

This does not establish that the surviving record is the newest or authoritative version.

For versioned CDC, use a deterministic ordering:

```python
Window.partitionBy(
    "transaction_id"
).orderBy(
    F.col("source_version").desc()
)
```

Validate same-version conflicts before selecting a winner.

### **11.5 Anti-pattern: delete streaming checkpoints to fix failures**

Deleting a checkpoint can discard:

- Source offset progress.
- File-ingestion history.
- Stateful processing state.
- Watermark progress.
- Batch identity information.

Possible consequences include replaying historical data, skipping unavailable historical data or creating duplicate effects.

A checkpoint reset must be treated as a controlled recovery or migration event.

### **11.6 Anti-pattern: treating all zero-difference counts as success**

Suppose a pipeline misses one SGD 100 credit and duplicates another SGD 100 credit.

The overall row count and total may still match.

This demonstrates why robust reconciliation should include:

- Source boundary equivalence.
- Row counts.
- Distinct business key counts.
- Duplicate event counts.
- Per-currency totals.
- Debit and credit totals separately.
- Per-account or per-business-date controls.
- Record-level comparisons or canonical hashes where appropriate.
- Explicit quarantine and unresolved exception counts.

A single aggregate is useful evidence, not a complete proof of correctness.

### **11.7 Observability metrics**

Future production pipeline monitoring should include:

| Metric                    | Meaning                                                        |
| ------------------------- | -------------------------------------------------------------- |
| Source capture lag        | Delay before committed changes become available                |
| Consumption lag           | Distance between captured source horizon and consumer progress |
| Processing latency        | Time taken to transform each batch                             |
| End-to-end freshness      | Age of successfully published data                             |
| Incoming event rate       | Source deliveries per unit time                                |
| Processing throughput     | Successfully processed events per unit time                    |
| Duplicate rate            | Events identified as repeated deliveries                       |
| Stale-event rate          | Events older than current materialized state                   |
| Quarantine rate           | Invalid or conflicting records                                 |
| Reconciliation difference | Source-to-target business control discrepancy                  |
| Checkpoint age            | Time since last successful progress                            |
| Retention headroom        | Recovery margin before required changes expire                 |

Suggested alert levels are organization-specific. For banking, the acceptable limits should be driven by business criticality and documented service objectives, not arbitrary defaults.

### **11.8 Production readiness checklist**

Before deploying a real SQL Server-to-Databricks banking pipeline:

- Establish a documented source snapshot and CDC boundary protocol.
- Confirm permissions, connectivity and source database impact.
- Define retention and maximum recoverable outage.
- Preserve durable source identity and ordering metadata.
- Authenticate ingestion identities and protect credentials.
- Define schema compatibility and migration procedures.
- Verify retry and idempotency behavior.
- Implement exception remediation and controlled replay.
- Reconcile equivalent source and destination cutoffs.
- Protect sensitive Bronze payloads.
- Define financial publication approval and access controls.
- Test performance and recovery under realistic workload.
- Document retention and deletion policies.
- Test failure scenarios in the actual target environment.

## **12. Key takeaways, official references and next lesson**

### **12.1 Knowledge summary**

The critical concept from Lesson 06 is that data movement is not simply copying rows.

A reliable pipeline is a **stateful distributed processing system** that must preserve correctness across source changes, failures, ordering differences, retries and schema changes.

| Engineering principle  | Key takeaway                                                         |
| ---------------------- | -------------------------------------------------------------------- |
| ETL versus ELT         | Transformation location changes architecture and replay capabilities |
| SQL Server CDC         | Capture committed changes through the transaction log                |
| LSN                    | Source log identity is different from business time                  |
| Snapshot               | Establish a correct initial state and log boundary                   |
| Incremental extraction | Process only the necessary new source range                          |
| Watermarks             | Extraction progress and event-time progress have different meanings  |
| Idempotency            | Reprocessing should not duplicate committed business effects         |
| Deduplication          | Event identity and state ordering are separate responsibilities      |
| Checkpoint             | Persist durable progress at a correct commit boundary                |
| Tombstone              | Prevent older events from resurrecting deleted records               |
| Schema evolution       | Validate compatibility and preserve monetary precision               |
| Reconciliation         | Prove that destination results agree with source business controls   |
| Exactly-once           | Depends on the entire processing and destination protocol            |

### **12.2 Certification alignment**

Lesson 06 is primarily foundational engineering, with supporting relevance to the roadmap's certification domains:

| Mapping                                      | Relevance                                                                   |
| -------------------------------------------- | --------------------------------------------------------------------------- |
| **FND**                                      | CDC internals, LSNs, transaction boundaries, idempotency and reconciliation |
| **D2 — Development and data ingestion**      | Incremental ingestion, connectors, file discovery and streaming progress    |
| **D3 — Data processing and transformations** | Deduplication, incremental transformations, CDC application and MERGE       |

The SQL Server transaction log internals, SQLite implementation and detailed recovery calculations deliberately exceed typical associate-certification depth.

This is consistent with our engineering-first approach.

### **12.3 Official references**

The SQL Server, Spark and Databricks behavior discussed in this lesson was checked against official documentation where available on December 26, 2026. Product availability and runtime-specific capabilities should be rechecked when implementing the cloud laboratory.

**Microsoft SQL Server**

1. [Track data changes in SQL Server](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/track-data-changes-sql-server?utm_source=chatgpt.com)
2. [About Change Data Capture](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/about-change-data-capture-sql-server?utm_source=chatgpt.com)
3. [SQL Server transaction log architecture and management](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-log-architecture-and-management-guide?utm_source=chatgpt.com)
4. [CDC all-changes enumeration function](https://learn.microsoft.com/en-us/sql/relational-databases/system-functions/cdc-fn-cdc-get-all-changes-capture-instance-transact-sql?utm_source=chatgpt.com)
5. [Work with SQL Server Change Tracking](https://learn.microsoft.com/en-us/sql/relational-databases/track-changes/work-with-change-tracking-sql-server?utm_source=chatgpt.com)

**Apache Spark**

6. [Structured Streaming programming guide](https://spark.apache.org/docs/latest/streaming/index.html?utm_source=chatgpt.com)
7. [Spark SQL JDBC data source](https://spark.apache.org/docs/latest/sql-data-sources-jdbc.html?utm_source=chatgpt.com)

**Databricks**

8. [Auto Loader documentation](https://docs.databricks.com/aws/en/ingestion/cloud-object-storage/auto-loader/?utm_source=chatgpt.com)
9. [SQL Server connector concepts](https://docs.databricks.com/gcp/en/ingestion/lakeflow-connect/sql-server-concepts?utm_source=chatgpt.com)
10. [Delta Lake MERGE operations](https://docs.databricks.com/aws/en/delta/merge?utm_source=chatgpt.com)
11. [Structured Streaming foreachBatch](https://docs.databricks.com/aws/en/structured-streaming/foreach?utm_source=chatgpt.com)
12. [Change data capture and snapshots](https://docs.databricks.com/aws/en/data-engineering/what-is-cdc?utm_source=chatgpt.com)
13. [AUTO CDC INTO](https://docs.databricks.com/aws/en/ldp/developer/ldp-sql-ref-apply-changes-into/?utm_source=chatgpt.com)
14. [Delta Change Data Feed](https://docs.databricks.com/aws/en/tables/features/change-data-feed?utm_source=chatgpt.com)

**Local implementation**

15. [Python Decimal arithmetic](https://docs.python.org/3/library/decimal.html?utm_source=chatgpt.com)
16. [Python SQLite interface](https://docs.python.org/3/library/sqlite3.html?utm_source=chatgpt.com)
17. [SQLite write-ahead logging](https://sqlite.org/wal.html?utm_source=chatgpt.com)

### **12.4 Phase 01 completion**

**Databricks Data Engineering Master Roadmap v2.0**

Phase 01 completed

6 / 80 lessons covered

01 — Introduction to Data Engineering & the Modern Data Ecosystem

02 — OLTP, OLAP, Batch & Streaming Processing

03 — Databases, Data Warehouses, Data Lakes & Lakehouses

04 — Cloud Object Storage Architecture

05 — Data File Formats

06 — ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals

01

Data Engineering Fundamentals

M01

02

Databricks Platform Fundamentals

03

Spark Architecture and Execution

04

SQL and PySpark Transformations

05

Delta Lake

06

Medallion Architecture and Data Modeling

07

Batch Data Ingestion

08

Streaming Data Ingestion

09

Pipeline Development and Orchestration

10

Governance and Security

11

Production Engineering and Deployment

12

Certification Preparation

Progress reflects lessons covered in this conversation and the completed M01 local implementation. It does not represent an assessment score. The original roadmap file has not been modified.

You now have the engineering foundation necessary to begin learning Databricks itself, rather than simply memorizing platform features.

In Phase 02, we will connect the concepts from Lessons 01–06 to the actual Databricks platform.

## **Next lesson**

Phase 02 — Databricks Platform Fundamentals

# **Lesson 07 — Introduction to Databricks & the Data Intelligence Platform**

**Upcoming topics**

- Databricks platform architecture
- Control plane and compute plane
- Workspace architecture
- Azure Databricks integration
- Classic and serverless compute
- Apache Spark, Photon and Delta Lake
- Unity Catalog
- Lakeflow
- SQL warehouses and notebooks
- Comparison with SQL Server, SSIS and Azure Data Factory
- Databricks Free Edition
- Banking lakehouse deployment architecture
- First workspace exploration laboratory

  &#x20;Copy lesson promptStart Lesson 07&#x20;
