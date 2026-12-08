---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Data Partitioning & Scalability Decision Guide

**SQL Server Engineering Handbook | Guide 09**  
**Baseline:** SQL Server 2022 (16.x), compatibility level 160.  
**Audience:** Database engineers, solution architects, application developers and DBAs.  
**Status:** Reference architecture and proposed engineering standard; laboratory examples require execution in an isolated environment.

> Partition for a measurable lifecycle, locality or capacity requirement, not merely because a table is large. Partitioning is not a substitute for indexing, transaction correctness or tenant authorization.

## 01. Core principles and mental models

### 1.1 Define the scale problem

Start with workload evidence: peak transactions per second, p95/p99 latency, read/write ratio, logical reads, CPU, log throughput, storage growth, maintenance duration, backup/restore objectives and tenant skew. Establish an SLO and a baseline before changing the physical model.

- **Horizontal table partitioning:** split rows of one logical table into physical partitions inside a database; SQL Server still exposes a single relational object.
- **Vertical partitioning:** split attributes into separately stored relations linked by a key. Keep frequently accessed columns narrow; move infrequently read payloads into a one-to-zero-or-one extension table.
- **Sharding:** distribute row subsets across independently managed databases or instances. Applications or middleware own routing and distributed workflows.
- **Functional partitioning:** separate bounded business domains (payments, customer profile, reporting) with explicit ownership contracts.
- **Scale up:** increase CPU, RAM or I/O capacity; useful before distributing transactions.
- **Scale out:** distribute independent workload units; entails routing, coordination and operational overhead.

Partitioning does not inherently accelerate point lookups. A selective ordinary index may outperform a partitioned scan. A date-partitioned table queried only by customer ID may need to touch every partition. A single hot partition can still saturate the transaction log, locks, latches or compute. Filegroups do not create independent transaction logs.

### 1.2 Design invariants

For financial data, preserve stable transaction identity, tenant boundaries, balanced ledger entries, immutable posted records, idempotency, auditability and reconciliation across storage tiers. A storage partition is neither a security boundary nor a business transaction boundary. Never infer regulatory retention requirements from an illustrative retention window.

```mermaid
flowchart TD
    A[Measure workload and growth] --> B{Primary bottleneck}
    B -->|Query access| C[Optimize query and indexes]
    B -->|Maintenance or retention| D[Evaluate native partitioning]
    B -->|Wide sparse payload| E[Evaluate vertical decomposition]
    B -->|Instance capacity or isolation| F[Evaluate scale up and sharding]
    C --> G[Benchmark and verify invariants]
    D --> G
    E --> G
    F --> G
    G --> H[Deploy with recovery plan and observe]
```

## 02. Architecture and internal mechanisms

### 2.1 Native partitioning layers

A partition function maps a scalar key to a partition ordinal; a partition scheme maps those ordinals to filegroups; tables and indexes bind to the scheme using a partitioning column. One function may be referenced by several schemes and objects. A split or merge affects all objects using that function atomically, so share functions only among intentionally synchronized objects. SQL Server supports up to 15,000 partitions per partitioned table or index; this is a limit, not a design target. More partitions incur metadata, planning, memory and maintenance costs. [1–4]

```mermaid
flowchart TD
    T[Financial transaction table] --> I[Clustered index and aligned indexes]
    I --> K[Partition key: PostingDate]
    K --> F[Partition function: date boundaries]
    F --> S[Partition scheme]
    S --> P1[Partition 1: low sentinel]
    S --> P2[Partition 2: January]
    S --> P3[Partition 3: February]
    S --> P4[Partition 4: March]
    S --> P5[Partition 5: high sentinel]
    P1 --> FG[Filegroup PRIMARY in lab]
    P2 --> FG
    P3 --> FG
    P4 --> FG
    P5 --> FG
```

### 2.2 RANGE LEFT versus RANGE RIGHT

For boundaries `20260101`, `20260201`, `20260301`, `20260401`:

| Partition | RANGE RIGHT | RANGE LEFT |
|---|---|---|
| 1 | before Jan 1 | through Jan 1 |
| 2 | Jan 1 through Jan 31 | after Jan 1 through Feb 1 |
| 3 | Feb 1 through Feb 28 | after Feb 1 through Mar 1 |
| 4 | Mar 1 through Mar 31 | after Mar 1 through Apr 1 |
| 5 | Apr 1 onward | after Apr 1 |

RANGE RIGHT assigns each boundary to the higher partition and works naturally with half-open calendar intervals. RANGE LEFT assigns it to the lower partition; useful only when upper-inclusive boundaries match the domain. Use typed dates or unambiguous literals. A nullable key normally routes NULL to the leftmost partition, with special behavior when NULL is an explicit RANGE RIGHT boundary; prefer NOT NULL for lifecycle keys. Avoid ambiguous local-time timestamps: distinguish UTC event time, bank business date, settlement date and ingestion time.

### 2.3 Index alignment and identity

Aligned indexes partition rows using equivalent boundaries and the same partitioning column; the identical function/scheme is the simplest approach. Filegroup placement must also meet SWITCH requirements. A unique partitioned index must include the partitioning column in its key. A nonunique clustered index receives the partition column if omitted; for a nonunique nonclustered partitioned index SQL Server adds it as an included column if needed. Explicitly declare it where useful for clarity. [1,5]

A key `(PostingDate, TransactionId)` does not enforce global uniqueness of TransactionId. A nonpartitioned unique index on TransactionId can enforce it but interferes with partition switching. A durable, unpartitioned identity/request registry with a unique business key can preserve identity if writes to it and the partitioned fact occur in one controlled transaction. Protect that registry against premature purging and direct-write bypass. A registry alone cannot enforce global uniqueness of facts unless the schema or write protocol actually binds each fact to its registered date and identifier.

### 2.4 Filegroups and storage

A filegroup is a logical container of data files. Multiple partitions may use one filegroup; one partition maps to one filegroup. Multiple files within a filegroup are allocated according to SQL Server allocation behavior, not one file per partition. Separate filegroups can support tiering and certain file/filegroup backup and piecemeal restore strategies, subject to recovery model and edition. They do not guarantee separate physical devices, better query performance or tenant isolation. Avoid one filegroup per month unless recovery or storage economics justify operational complexity.

### 2.5 Partition elimination and columnstore

The optimizer may restrict accessed partitions when it can derive predicates on the partitioning column; elimination may be static or determined at execution. An index seek can touch many partitions; a scan can touch only one. Inspect actual partition counts/ranges, seek predicates, residual predicates and actual versus estimated rows. Match parameter types to the partition key. Partition elimination and columnstore segment elimination are independent mechanisms. Columnstore rowgroups belong to individual partitions; overpartitioning can create many small rowgroups and reduce compression and scan efficiency. [6,9]

### 2.6 Lifecycle operations

SPLIT adds a boundary; MERGE removes one. Partition ordinals shift. NEXT USED selects a filegroup for the next split; set it for every scheme using the function as required. Keep empty low and high sentinel partitions to avoid moving populated rows. A columnstore index restricts splits to empty partitions and prevents merging two nonempty partitions unless the index is removed or disabled as documented. SWITCH transfers storage ownership within a database with compatible metadata; it does not export rows, generate normal per-row deletes, or provide a backup. Schema-modification locks can block both readers and writers. [3,7]

## 03. Capability comparison matrices

| Strategy | Primary goal | Transaction boundary | Main cost | Recommended when |
|---|---|---|---|---|
| Ordinary rowstore indexes | Selective access | Single DB | Index writes/storage | Queries lack efficient access paths |
| Native range partitioning | Retention and maintenance locality | Single DB | Boundary and index alignment complexity | Large date-oriented lifecycle |
| Vertical extension table | Narrow hot rows, separate payload | Single DB | Extra joins and integrity | Cold attributes are large or rarely needed |
| Columnstore | Analytical scans | Single DB | Rowgroup quality, update costs | Large aggregations and append-heavy facts |
| Filegroup tiering | Storage/recovery administration | Single DB | Backup and placement complexity | Distinct storage or recovery tiers |
| Tenant database | Stronger administrative isolation | Per DB | Fleet operations | Tenant-specific restore or customization |
| Sharded shared DBs | Independent capacity units | Usually per shard | Routing, rebalancing, distributed workflows | Single DB limits persist |

| Index design | Aligned | Uniqueness scope | Switching suitability |
|---|---|---|---|
| Clustered PK (PostingDate, TransactionId) on scheme | Yes | Pair | Good with matching target |
| NCI (TenantId, PostingDate) on scheme | Yes | Not unique | Good with matching target |
| Unique NCI (TenantId, ExternalId, PostingDate) on scheme | Yes | Triple | Good with matching target |
| Unique NCI (TransactionId) on PRIMARY | No | Global within table | Generally incompatible with partition-level SWITCH |

| Compression | Storage | CPU implications | Candidate workload |
|---|---|---|---|
| NONE | Baseline | No compression overhead | Write-heavy or already compact |
| ROW | Compact row representation | Measure CPU trade-off | Mixed OLTP |
| PAGE | Row plus prefix/dictionary compression | Potentially more CPU | Repetitive, read-mostly rows |
| COLUMNSTORE | Columnar compression | Batch-oriented analytical access | Large scans |
| COLUMNSTORE_ARCHIVE | Additional archival compression | Higher compression/decompression cost | Rarely queried cold analytics |

| Shard key | Strength | Risk |
|---|---|---|
| Tenant ID via directory | Tenant locality and relocation | Large tenant hotspot |
| Hash of tenant ID | More even distribution of tenants | Does not split a single large tenant; resharding complexity |
| Account ID | Spreads account load | Cross-account transfers may span shards |
| Date range | Time locality | Current-date write hotspot; historical fan-out |
| Region + tenant | Residency and locality | Uneven regional load; policy complexity |

## 04. Decision trees and selection criteria

### 4.1 Choose the partition key and interval

Prefer an immutable, non-null key matching retention, common predicates and ingestion boundaries. Quantify rows and bytes per interval, skew, late-arrival distribution, and how much of the workload filters the key. Daily partitions suit high-volume daily retirement only when metadata and rowgroup costs are acceptable. Monthly partitions often simplify operations; yearly partitions can be too coarse. Do not introduce a computed key solely to avoid correct range predicates; persisted computed partition columns are supported under documented restrictions.

```mermaid
flowchart TD
    A[Select candidate key] --> B{Matches lifecycle and access patterns?}
    B -->|No| C[Reconsider key or avoid partitioning]
    B -->|Yes| D{Immutable and non-null?}
    D -->|No| E[Resolve corrections and null policy]
    D -->|Yes| F{Need global uniqueness?}
    F -->|Yes| G[Design identity registry or accept switching tradeoff]
    F -->|No| H[Choose aligned keys]
    G --> I[Size intervals and sentinel partitions]
    H --> I
    I --> J[Verify late arrivals and retention]
    J --> K[Benchmark reads writes and maintenance]
```

### 4.2 Decide when to shard

First evaluate indexing, query shape, resource scaling, workload separation, read replicas where applicable and archival. Shard only when isolation, capacity, geography or recovery requirements justify permanent complexity. Set explicit triggers (illustrative: sustained resource saturation despite tuning, inability to meet restore SLO, unacceptable noisy-neighbor impact). Use per-tenant capacity and headroom metrics rather than an arbitrary table row count.

```mermaid
flowchart TD
    A[Single database fails SLO] --> B{Can tuning or scale-up meet it?}
    B -->|Yes| C[Keep single database]
    B -->|No| D{Independent tenant or domain workloads?}
    D -->|No| E[Redesign transaction ownership and access patterns]
    D -->|Yes| F[Choose shard key and routing directory]
    F --> G[Model cross-shard operations and failure recovery]
    G --> H[Pilot migration and reconciliation]
```

## 05. Practical implementation examples and benchmarking laboratories

### 5.1 Lab setup — isolated database only

Requires a disposable SQL Server 2022 Developer or appropriately licensed test instance, database creation rights, SSMS or sqlcmd supporting GO, and sufficient disk/log space. Execute in order in one query window unless explicitly stated. Run optional Lab J immediately after Lab D, before Lab E; defer Lab K cleanup until all later tests are complete. All data is synthetic. Do not run on production. No automatic deletion of an existing database is included. If setup fails, stop and investigate. Expected outcomes are predictions, not measured results.

```sql
USE master;
GO
IF DB_ID(N'PartitionDecisionLab') IS NOT NULL
    THROW 51000, 'Lab database already exists; use a clean environment.', 1;
GO
CREATE DATABASE PartitionDecisionLab;
GO
ALTER DATABASE PartitionDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE PartitionDecisionLab;
GO
CREATE PARTITION FUNCTION pf_PostingDate (date)
AS RANGE RIGHT FOR VALUES ('20260101','20260201','20260301','20260401');
GO
CREATE PARTITION SCHEME ps_PostingDate
AS PARTITION pf_PostingDate ALL TO ([PRIMARY]);
GO
CREATE TABLE dbo.Payment
(
    PostingDate date NOT NULL,
    TransactionId bigint NOT NULL,
    TenantId int NOT NULL,
    AccountId bigint NOT NULL,
    Amount decimal(19,4) NOT NULL,
    CurrencyCode char(3) NOT NULL,
    Status tinyint NOT NULL,
    CONSTRAINT PK_Payment PRIMARY KEY CLUSTERED (PostingDate, TransactionId)
        ON ps_PostingDate(PostingDate),
    CONSTRAINT CK_Payment_Amount CHECK (Amount > 0),
    CONSTRAINT CK_Payment_Status CHECK (Status IN (0,1,2))
) ON ps_PostingDate(PostingDate);
GO
CREATE INDEX IX_Payment_Tenant_Date
ON dbo.Payment(TenantId, PostingDate, TransactionId)
INCLUDE(AccountId, Amount, CurrencyCode, Status)
ON ps_PostingDate(PostingDate);
GO
-- Deterministic 270,000 rows, 3,000 per day for 90 days.
WITH D(n) AS (SELECT n FROM (VALUES(0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) d(n)),
N(n) AS
(
    SELECT a.n+10*b.n+100*c.n+1000*d.n+10000*e.n+100000*f.n
    FROM D a CROSS JOIN D b CROSS JOIN D c CROSS JOIN D d
    CROSS JOIN D e CROSS JOIN D f
)
INSERT dbo.Payment(PostingDate, TransactionId, TenantId, AccountId, Amount, CurrencyCode, Status)
SELECT DATEADD(day,n/3000,CONVERT(date,'20260101')), CONVERT(bigint,n)+1,
       CASE WHEN n%10 < 8 THEN 1 ELSE 2 END,
       CONVERT(bigint,n%1000)+1, CONVERT(decimal(19,4),1+(n%10000)/10.0), 'SGD', 1
FROM N WHERE n < 270000;
GO
UPDATE STATISTICS dbo.Payment WITH FULLSCAN;
GO
```

Expected distribution: January 93,000; February 84,000; March 93,000; both sentinels empty. Tenant 1 has 216,000 rows; tenant 2 has 54,000. All dates are business posting dates for this example, not UTC timestamps.

### Lab A — boundary correctness and partition inventory

```sql
CREATE PARTITION FUNCTION pf_LeftDemo(date)
AS RANGE LEFT FOR VALUES ('20260101','20260201','20260301','20260401');
GO
SELECT v.d, $PARTITION.pf_PostingDate(v.d) AS RightPartition,
       $PARTITION.pf_LeftDemo(v.d) AS LeftPartition
FROM (VALUES(CONVERT(date,'20251231')),('20260101'),('20260131'),
            ('20260201'),('20260301'),('20260401')) v(d)
ORDER BY v.d;
GO
DROP PARTITION FUNCTION pf_LeftDemo;
GO
SELECT $PARTITION.pf_PostingDate(PostingDate) AS PartitionNo,
       COUNT_BIG(*) AS ExactRows, SUM(Amount) AS AmountTotal
FROM dbo.Payment
GROUP BY $PARTITION.pf_PostingDate(PostingDate)
ORDER BY PartitionNo;
SELECT i.name, p.partition_number, p.rows, p.data_compression_desc
FROM sys.partitions p JOIN sys.indexes i
  ON i.object_id=p.object_id AND i.index_id=p.index_id
WHERE p.object_id=OBJECT_ID(N'dbo.Payment')
ORDER BY i.index_id,p.partition_number;
```

Expected: Jan 1 maps to RIGHT 2 and LEFT 1; Apr 1 maps to RIGHT 5 and LEFT 4. Catalog row counts are approximate; use exact counts for reconciliation.

### Lab B — partition elimination and fair comparison

Create an unpartitioned control with equivalent keys and indexes; do not compare a well-indexed partitioned table to an unindexed heap and attribute the difference to partitioning.

```sql
SELECT TOP (0) * INTO dbo.PaymentControl FROM dbo.Payment;
ALTER TABLE dbo.PaymentControl ADD CONSTRAINT PK_PaymentControl
PRIMARY KEY CLUSTERED(PostingDate,TransactionId);
CREATE INDEX IX_PaymentControl_Tenant_Date
ON dbo.PaymentControl(TenantId,PostingDate,TransactionId)
INCLUDE(AccountId,Amount,CurrencyCode,Status);
INSERT dbo.PaymentControl SELECT * FROM dbo.Payment;
UPDATE STATISTICS dbo.PaymentControl WITH FULLSCAN;
GO
SET STATISTICS IO, TIME ON;
SET STATISTICS XML ON;
DECLARE @From date='20260201', @To date='20260301', @Tenant int=1;
SELECT COUNT_BIG(*) AS N, SUM(Amount) AS Total FROM dbo.Payment
WHERE TenantId=@Tenant AND PostingDate>=@From AND PostingDate<@To;
SELECT COUNT_BIG(*) AS N, SUM(Amount) AS Total FROM dbo.PaymentControl
WHERE TenantId=@Tenant AND PostingDate>=@From AND PostingDate<@To;
-- Equivalent for this date domain, but less transparent to the optimizer.
SELECT COUNT_BIG(*) AS N, SUM(Amount) AS Total FROM dbo.Payment
WHERE TenantId=@Tenant AND YEAR(PostingDate)=2026 AND MONTH(PostingDate)=2;
-- No partition-key filter.
SELECT COUNT_BIG(*) AS N, SUM(Amount) AS Total FROM dbo.Payment WHERE TenantId=@Tenant;
SET STATISTICS XML OFF;
SET STATISTICS IO, TIME OFF;
GO
```

Expected first three results: 67,200 rows and identical totals; last query 216,000 rows. Compare actual partition access ranges (SSMS operator properties / XML RuntimePartitionSummary where present), estimated and actual rows, residual predicates, CPU and logical reads. An expression on the key may inhibit elimination; optimizer transformations can vary. Do not assert a fixed plan or guaranteed performance improvement. The control can be equally fast or faster for selective queries. Repeat with narrow, full-range and tenant-only predicates; alternate order, run warmups, record multiple repetitions, and test concurrent ingestion. Do not clear shared instance caches.

### Lab C — aligned and nonaligned uniqueness

```sql
-- Demonstration only: deliberately nonaligned global unique index.
CREATE UNIQUE INDEX UX_Payment_TransactionId
ON dbo.Payment(TransactionId) ON [PRIMARY];
SELECT i.name, ds.name AS DataSpace, ds.type_desc
FROM sys.indexes i JOIN sys.data_spaces ds ON ds.data_space_id=i.data_space_id
WHERE i.object_id=OBJECT_ID(N'dbo.Payment');
-- Remove before switching. A real system must replace its uniqueness contract first.
DROP INDEX UX_Payment_TransactionId ON dbo.Payment;
GO
```

Expected: index uses a filegroup rather than partition scheme. Do not drop a production uniqueness constraint simply to enable switching. Registry pattern in Section 06 addresses this trade-off.

### Lab D — SWITCH OUT and SWITCH IN

The target must be empty, schema/index compatible, on the corresponding filegroup, and have trusted range constraints where needed. Check compression, nullability, computed columns, foreign keys, indexed views, replication/CDC and other feature-specific restrictions using [7]. This lab intentionally has no inbound FKs or other complicating features. The target is on PRIMARY, same as the source partition. Run before compression labs.

```sql
CREATE TABLE dbo.PaymentJanuary
(
    PostingDate date NOT NULL, TransactionId bigint NOT NULL,
    TenantId int NOT NULL, AccountId bigint NOT NULL,
    Amount decimal(19,4) NOT NULL, CurrencyCode char(3) NOT NULL,
    Status tinyint NOT NULL,
    CONSTRAINT PK_PaymentJanuary PRIMARY KEY CLUSTERED(PostingDate,TransactionId) ON [PRIMARY],
    CONSTRAINT CK_PaymentJanuary_Amount CHECK(Amount > 0),
    CONSTRAINT CK_PaymentJanuary_Status CHECK(Status IN (0,1,2)),
    CONSTRAINT CK_PaymentJanuary_Range CHECK(PostingDate >= '20260101' AND PostingDate < '20260201')
) ON [PRIMARY];
CREATE INDEX IX_PaymentJanuary_Tenant_Date
ON dbo.PaymentJanuary(TenantId,PostingDate,TransactionId)
INCLUDE(AccountId,Amount,CurrencyCode,Status) ON [PRIMARY];
GO
SET XACT_ABORT ON;
BEGIN TRY
    BEGIN TRAN;
    ALTER TABLE dbo.Payment SWITCH PARTITION 2 TO dbo.PaymentJanuary;
    IF (SELECT COUNT_BIG(*) FROM dbo.PaymentJanuary) <> 93000
        THROW 51001,'Unexpected archive row count.',1;
    IF EXISTS(SELECT 1 FROM dbo.Payment WHERE PostingDate<'20260201')
        THROW 51002,'Unexpected remaining January rows.',1;
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    THROW;
END CATCH;
GO
-- Reverse switch: source has trusted range constraint and target partition is empty.
ALTER TABLE dbo.PaymentJanuary SWITCH TO dbo.Payment PARTITION 2;
GO
IF (SELECT COUNT_BIG(*) FROM dbo.Payment) <> 270000
    THROW 51003,'Switch-back reconciliation failed.',1;
GO
```

The row-count assertion inside the transaction is useful for the lab but may lengthen lock duration in production. Use precomputed manifests and carefully scoped verification with controlled writers. Validate sums by currency, identity coverage and anti-joins, not just row counts. SWITCH is transactional, but requires schema locks; test blocked readers and writers.

### Lab E — sliding-window retirement

Scenario: retain February onward in active storage, preserve January in a separate table, prepare April before ingestion starts. Writers must be stopped or gated by an enforced cutoff; otherwise sentinel checks can race. This script assumes exclusive operational control of the disposable database. Never run if the earlier lab failed.

```mermaid
flowchart LR
    A[Empty low] --> B[January]
    B --> C[February]
    C --> D[March]
    D --> E[Empty high]
    B --> F[Switch out January]
    F --> G[Verify archive manifest]
    G --> H[Merge Jan 1 empty boundary]
    E --> I[Split May 1 before April writes]
    H --> J[New active window]
    I --> J
```

```sql
SET XACT_ABORT ON;
SET LOCK_TIMEOUT 5000;
BEGIN TRY
    BEGIN TRAN;
    IF EXISTS(SELECT 1 FROM dbo.Payment WHERE PostingDate<'20260101' OR PostingDate>='20260401')
        THROW 51004,'Sentinel not empty.',1;
    IF EXISTS(SELECT 1 FROM dbo.PaymentJanuary)
        THROW 51005,'Archive target not empty.',1;
    ALTER TABLE dbo.Payment SWITCH PARTITION 2 TO dbo.PaymentJanuary;
    IF (SELECT COUNT_BIG(*) FROM dbo.PaymentJanuary)<>93000
        THROW 51006,'Archive verification failed.',1;
    ALTER PARTITION FUNCTION pf_PostingDate() MERGE RANGE ('20260101');
    ALTER PARTITION SCHEME ps_PostingDate NEXT USED [PRIMARY];
    ALTER PARTITION FUNCTION pf_PostingDate() SPLIT RANGE ('20260501');
    COMMIT;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK;
    SET LOCK_TIMEOUT -1;
    THROW;
END CATCH;
SET LOCK_TIMEOUT -1;
GO
SELECT boundary_id, CONVERT(date,value) AS BoundaryDate
FROM sys.partition_range_values WHERE function_id=(SELECT function_id FROM sys.partition_functions WHERE name=N'pf_PostingDate')
ORDER BY boundary_id;
SELECT $PARTITION.pf_PostingDate(CONVERT(date,'20260201')) AS FebruaryPartition,
       $PARTITION.pf_PostingDate(CONVERT(date,'20260401')) AS AprilPartition;
```

Expected boundaries Feb 1, Mar 1, Apr 1, May 1; February now partition 2, April partition 4, January archived (93,000), active 177,000. Low sentinel covers dates before February; high sentinel covers May onward. A routing gate must reject or quarantine late January arrivals and dates beyond the provisioned window. No automatic deletion is performed.

### Lab F — compression and partition-level maintenance

```sql
-- Estimate savings on February (current partition 2 after Lab E).
EXEC sys.sp_estimate_data_compression_savings
    @schema_name=N'dbo', @object_name=N'Payment', @index_id=1,
    @partition_number=2, @data_compression=N'ROW';
EXEC sys.sp_estimate_data_compression_savings
    @schema_name=N'dbo', @object_name=N'Payment', @index_id=1,
    @partition_number=2, @data_compression=N'PAGE';
ALTER INDEX PK_Payment ON dbo.Payment REBUILD PARTITION=2 WITH (DATA_COMPRESSION=ROW);
ALTER INDEX PK_Payment ON dbo.Payment REBUILD PARTITION=2 WITH (DATA_COMPRESSION=PAGE);
ALTER INDEX IX_Payment_Tenant_Date ON dbo.Payment REBUILD PARTITION=2 WITH (DATA_COMPRESSION=PAGE);
SELECT p.index_id,p.partition_number,p.data_compression_desc,
       s.used_page_count*8.0/1024 AS UsedMiB
FROM sys.partitions p JOIN sys.dm_db_partition_stats s ON p.partition_id=s.partition_id
WHERE p.object_id=OBJECT_ID(N'dbo.Payment') ORDER BY p.index_id,p.partition_number;
GO
```

Measure size before and after each rebuild, CPU, reads, writes, log growth, blocking and elapsed time. Estimates use sampling and can differ from actual savings. Index compression is independent per index/partition; prepare matching staging structures before future switches. Rebuilds can be expensive; baseline syntax is offline, and online options depend on edition, index and operation. Avoid routine rebuilds solely on a fixed fragmentation threshold. [8,10,11]

### Lab G — columnstore partitioning

Use a separate function so maintenance does not unexpectedly affect OLTP tables. The dataset is intentionally small per partition; rowgroup quality is part of the experiment.

```sql
CREATE PARTITION FUNCTION pf_Analytics(date)
AS RANGE RIGHT FOR VALUES('20260101','20260201','20260301','20260401');
CREATE PARTITION SCHEME ps_Analytics AS PARTITION pf_Analytics ALL TO ([PRIMARY]);
GO
CREATE TABLE dbo.PaymentAnalytics
(
 PostingDate date NOT NULL, TransactionId bigint NOT NULL, TenantId int NOT NULL,
 AccountId bigint NOT NULL, Amount decimal(19,4) NOT NULL, CurrencyCode char(3) NOT NULL,
 Status tinyint NOT NULL
) ON ps_Analytics(PostingDate);
CREATE CLUSTERED COLUMNSTORE INDEX CCI_PaymentAnalytics
ON dbo.PaymentAnalytics ON ps_Analytics(PostingDate);
INSERT dbo.PaymentAnalytics SELECT * FROM dbo.PaymentControl;
ALTER INDEX CCI_PaymentAnalytics ON dbo.PaymentAnalytics REORGANIZE WITH (COMPRESS_ALL_ROW_GROUPS=ON);
SELECT partition_number,state_desc,total_rows,deleted_rows,size_in_bytes
FROM sys.dm_db_column_store_row_group_physical_stats
WHERE object_id=OBJECT_ID(N'dbo.PaymentAnalytics') ORDER BY partition_number,row_group_id;
GO
SET STATISTICS IO,TIME ON;
SELECT TenantId,CurrencyCode,SUM(Amount) AS Total FROM dbo.PaymentAnalytics
WHERE PostingDate>='20260201' AND PostingDate<'20260301'
GROUP BY TenantId,CurrencyCode;
SELECT TenantId,CurrencyCode,SUM(Amount) AS Total FROM dbo.PaymentControl
WHERE PostingDate>='20260201' AND PostingDate<'20260301'
GROUP BY TenantId,CurrencyCode;
SET STATISTICS IO,TIME OFF;
GO
ALTER INDEX CCI_PaymentAnalytics ON dbo.PaymentAnalytics REBUILD PARTITION=2
WITH (DATA_COMPRESSION=COLUMNSTORE_ARCHIVE);
GO
```

Compare rowstore and columnstore with actual plans, batch mode, partition access, segment reads/skips where available, CPU, storage, and ingestion overhead. Rowgroups can contain up to 1,048,576 rows; direct compressed bulk loads generally need at least 102,400 rows per partition/batch. Small batches can enter delta stores. The example is not a demonstration of optimal rowgroup sizing. Repeat with realistic volumes. Archive compression is for colder data and requires measured trade-offs. [8,9]

### Lab H — vertical partitioning

```sql
CREATE TABLE dbo.AccountCore
(
 TenantId int NOT NULL, AccountId bigint NOT NULL, AccountStatus tinyint NOT NULL,
 CONSTRAINT PK_AccountCore PRIMARY KEY(TenantId,AccountId)
);
CREATE TABLE dbo.AccountPayload
(
 TenantId int NOT NULL, AccountId bigint NOT NULL, ProfileDocument nvarchar(max) NOT NULL,
 CONSTRAINT PK_AccountPayload PRIMARY KEY(TenantId,AccountId),
 CONSTRAINT FK_AccountPayload_Core FOREIGN KEY(TenantId,AccountId)
 REFERENCES dbo.AccountCore(TenantId,AccountId)
);
INSERT dbo.AccountCore VALUES(1,101,1),(2,101,1);
INSERT dbo.AccountPayload VALUES(1,101,REPLICATE(CONVERT(nvarchar(max),N'x'),10000));
SELECT TenantId,AccountId,AccountStatus FROM dbo.AccountCore WHERE TenantId=1;
SELECT c.AccountId,p.ProfileDocument FROM dbo.AccountCore c
LEFT JOIN dbo.AccountPayload p ON p.TenantId=c.TenantId AND p.AccountId=c.AccountId
WHERE c.TenantId=1;
```

The PK/FK enforces at most one payload per account; it does not require every account to have a payload. Keep security controls on both relations. Compare narrow scans, join overhead, LOB reads and update patterns against an equivalent wide control. LOB storage is already partly off-row when applicable, so benefits are not guaranteed.

### Lab I — optional multiple filegroups

Run only on a separate disposable environment with DBA-approved existing directory and unique file names accessible to the SQL Server service account. Paths below are placeholders, not runnable defaults. Do not change production storage merely to demonstrate partitioning.

```sql
-- Replace <approved-path> before execution; adapt path syntax to platform.
-- ALTER DATABASE PartitionDecisionLab ADD FILEGROUP FG_Hot;
-- ALTER DATABASE PartitionDecisionLab ADD FILEGROUP FG_Cold;
-- ALTER DATABASE PartitionDecisionLab ADD FILE
-- (NAME=N'LabHot',FILENAME=N'<approved-path>/LabHot.ndf',SIZE=128MB,FILEGROWTH=64MB) TO FILEGROUP FG_Hot;
-- ALTER DATABASE PartitionDecisionLab ADD FILE
-- (NAME=N'LabCold',FILENAME=N'<approved-path>/LabCold.ndf',SIZE=128MB,FILEGROWTH=64MB) TO FILEGROUP FG_Cold;
-- CREATE PARTITION FUNCTION pf_Tier(date) AS RANGE RIGHT FOR VALUES('20260301');
-- CREATE PARTITION SCHEME ps_Tier AS PARTITION pf_Tier TO (FG_Cold,FG_Hot);
```

Filegroup placement is not dynamically determined by temperature. Moving data to another filegroup is a separate physical operation; SWITCH cannot move storage across filegroups. Verify restore sequence, storage throughput and backup retention before adopting tiering. [2,12]

### Lab J — two-session SWITCH blocking

Perform immediately after Lab D (before Lab E), when the January target exists and is empty, or restore a disposable copy to that state. Session A holds a transaction and locks January rows; session B attempts switching with a bounded lock timeout. Execute B while A's transaction remains open. Roll back A afterward even if B fails. Do not leave open transactions unattended.

```sql
-- Session A
USE PartitionDecisionLab;
BEGIN TRAN;
SELECT TransactionId FROM dbo.Payment WITH (HOLDLOCK)
WHERE PostingDate='20260101' AND TransactionId=1;
-- Leave open while Session B runs; then ROLLBACK TRAN in this window.
```

```sql
-- Session B
USE PartitionDecisionLab;
SET LOCK_TIMEOUT 3000;
BEGIN TRY
    ALTER TABLE dbo.Payment SWITCH PARTITION 2 TO dbo.PaymentJanuary;
END TRY
BEGIN CATCH
    SELECT ERROR_NUMBER() AS ErrorNumber,ERROR_MESSAGE() AS ErrorMessage;
END CATCH;
SET LOCK_TIMEOUT -1;
```

Expected under the specified schedule: B times out (1222) because SWITCH requires incompatible schema locks. If it unexpectedly succeeds, inspect session A and restore the lab using reverse SWITCH before continuing. On production, consider documented WAIT_AT_LOW_PRIORITY with self-abort where supported; do not kill blockers automatically. Record lock wait and business impact separately from DDL duration.

### Lab K — cleanup (run last, after Sections 06–09)

Keep the database for repeat benchmarks. When finished, verify the exact database name and that no evidence is needed, close other lab connections, then optionally execute `DROP DATABASE PartitionDecisionLab` from master. Do not force disconnects or delete files manually. The database is disposable only.

## 06. Enterprise banking and multi-tenant scenarios

### 6.1 Financial lifecycle architecture

Separate authoritative postings from mutable payment workflow state, customer payloads and analytical projections. Use posting date for immutable accounting facts, not a status that changes daily. Treat a correction as a new compensating entry under the accounting contract. A payment table is not a double-entry ledger: a complete ledger must enforce balanced debits and credits by journal and currency with an atomic posting API.

```mermaid
flowchart TD
    A[Authenticated payment command] --> B[Atomic posting API]
    B --> C[Durable identity and idempotency registry]
    B --> D[Partitioned authoritative journal facts]
    B --> E[Transactional outbox]
    D --> F[Closed-period archive]
    E --> G[Analytical columnstore projection]
    F --> H[Reconciliation and authorized historical access]
    G --> H
```

| Scenario | Proposed approach | Required correctness control |
|---|---|---|
| Daily payment ingestion | Monthly rowstore partitions; current-month indexes | Atomic request and posting, stable business date |
| End-of-day settlement | Stage and reconcile batches; publish complete periods | Run ID, cutoff, currency totals, idempotent posting |
| Regulatory history | Closed-period switch and controlled archive | Legal hold, manifest, restore tests, authorization |
| Fraud analytics | Separate columnstore projection | CDC/outbox lag monitoring and replay |
| Customer documents | Vertical payload extension | Composite tenant FK and encryption |
| High-volume tenant | Dedicated shard when justified | Tenant routing epoch, migration reconciliation |
| Cross-tenant reporting | Authorized aggregate projection | Completeness watermark and currency semantics |

### 6.2 Global identity without a nonaligned fact index

Illustrative schema fragment; run in the lab before cleanup if desired. A unique registry reserves one transaction identity and one tenant request key. The transaction API generates an ID, inserts the registry and fact atomically, and on duplicate request verifies the original payload and returns the durable outcome. A registry row must remain reachable after archival. Direct table writes are prohibited for the application role. Do not add foreign keys to a switching design without explicitly testing the resulting SWITCH restrictions.

```sql
CREATE TABLE dbo.PaymentIdentity
(
    TransactionId bigint NOT NULL PRIMARY KEY,
    TenantId int NOT NULL,
    RequestId uniqueidentifier NOT NULL,
    PostingDate date NOT NULL,
    PayloadHash binary(32) NOT NULL,
    CONSTRAINT UQ_PaymentIdentity_Request UNIQUE(TenantId,RequestId)
);
```

A trusted API must use the registry's recorded date and transaction ID for every fact insertion, and check archived facts as well as active facts during reconciliation. Backfill historical identities and resolve any duplicates before enabling this contract; the fragment does not integrate with the synthetic payment loader. Payload hashes require canonical serialization and collision-risk review; do not hash raw concatenations with ambiguous delimiters. On ambiguous commit, read the durable registry from an authoritative replica and replay with the same request ID rather than generating a new one. See Guides 04–07 for transaction and security contracts.

### 6.3 Retention, archive and legal holds

Define data class, jurisdiction, retention start event, approved minimum/maximum period, legal-hold owner, deletion authority and backup expiration separately. A sample 12-month active window is an operational assumption, not a legal requirement. Closed periods may be switched to same-database tables, then exported or copied to independently secured archival storage. Export is a separate operation and needs verification before active/archive copies are retired.

| Phase | Required evidence | Failure response |
|---|---|---|
| Provision | Future boundary exists; high sentinel empty | Block out-of-window ingestion and alert |
| Close | Authoritative cutoff, late-arrival rules, legal-hold inventory | Delay retirement |
| Switch | Trusted range, matching indexes/filegroups, empty target | Roll back or stop; inspect error |
| Verify | Counts, currency totals, unique identities, bidirectional anti-joins | Quarantine archive, reconcile |
| Export | Manifest, integrity digest, encryption, access policy, independent durable copy | Retain source and retry idempotently |
| Recover | Restore drill and historical read test | Stop destructive steps |
| Purge | Approved retention decision, no hold, verified recovery policy | Deny deletion |

Avoid a simplistic drop-partition policy if a single held record prevents retirement of that period. Preserve held records using an approved, independently auditable workflow before any destructive action. Ensure archive queries enforce tenant authorization and that backup/media expiration is aligned with policy. Do not use checksums alone as proof of completeness; compare stable key sets, business totals, and cryptographic manifests where required.

### 6.4 Sharding architecture

Use a strongly consistent tenant-to-shard directory. Route from authenticated tenant entitlement, not an untrusted tenant identifier. Each shard is its own database with its own transaction log, capacity, deployment and backup policies. Within each shard, native date partitioning can still provide a local lifecycle mechanism.

```mermaid
flowchart TD
    A[Authenticated request] --> B[Tenant authorization]
    B --> C[Versioned shard directory]
    C --> D[Shard A: tenants 1 to N]
    C --> E[Shard B: other tenants]
    C --> F[Dedicated large tenant shard]
    D --> G[Outbox and change streams]
    E --> G
    F --> G
    G --> H[Consolidated reporting and reconciliation]
```

Illustrative directory in a control-plane database (not a cross-database FK or distributed transaction):

```sql
CREATE TABLE dbo.TenantShardDirectory
(
 TenantId int NOT NULL PRIMARY KEY,
 ShardId int NOT NULL,
 RoutingEpoch bigint NOT NULL CHECK(RoutingEpoch>0),
 State varchar(12) NOT NULL CHECK(State IN ('ACTIVE','MOVING','FROZEN')),
 ChangedAtUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME()
);
INSERT dbo.TenantShardDirectory(TenantId,ShardId,RoutingEpoch,State)
VALUES(1,10,1,'ACTIVE'),(2,20,1,'ACTIVE');
DECLARE @TenantId int=1; -- derived from verified authorization in real application
SELECT ShardId,RoutingEpoch FROM dbo.TenantShardDirectory
WHERE TenantId=@TenantId AND State='ACTIVE';
```

The directory maps IDs, not connection strings or credentials. A secure service-side catalog maps shard IDs to approved endpoints. Cache invalidation alone is insufficient for migration safety: shard write APIs must verify a fencing epoch and reject stale writers. An unavailable directory should fail closed for unknown routes; existing cached routes require an explicit lease/fencing policy. Cross-shard fan-out must report partial failure rather than silently omitting a shard. [13–15]

### 6.5 Tenant relocation and distributed transactions

1. Capacity-plan the destination; deploy matching schema, policies and indexes.
2. Seed a consistent snapshot of the tenant and establish a durable change watermark. Capture concurrent changes using a supported replication/change mechanism; handle deletes and ordering.
3. Catch up changes, verify counts, identities and balances. Freeze new source writes using fencing, drain in-flight commands and apply final changes.
4. Verify final source/destination equality. Atomically update the route and epoch; enable only the destination writer. Verify routing, reads and writes.
5. Retain the old copy under restricted access until the recovery window closes. After destination writes, rollback requires reverse synchronization or a new migration; simply reverting a directory entry loses writes.

For transfers spanning shards, prefer colocating accounts that must transact atomically. When impossible, a durable reservation/settlement workflow can coordinate separate local transactions with idempotent messages, explicit pending states, compensations and reconciliation. Such a workflow is not an atomic cross-shard commit; never expose a successful settled transfer while one leg is unresolved. Distributed transactions require supported deployment topology, explicit failure handling and operational testing; do not assume they are available across all platforms. Maintain a durable case queue for unresolved financial exceptions.

## 07. Performance, security and operations

### 7.1 Partition inventory and boundaries

```sql
USE PartitionDecisionLab;
SELECT pf.name AS FunctionName,pf.boundary_value_on_right,pf.fanout,
       prv.boundary_id,CONVERT(date,prv.value) AS BoundaryValue
FROM sys.partition_functions pf
LEFT JOIN sys.partition_range_values prv ON prv.function_id=pf.function_id
WHERE pf.name=N'pf_PostingDate' ORDER BY prv.boundary_id;
SELECT OBJECT_SCHEMA_NAME(i.object_id) AS SchemaName,
       OBJECT_NAME(i.object_id) AS TableName,i.name AS IndexName,
       p.partition_number,fg.name AS FilegroupName,s.row_count,
       s.reserved_page_count*8.0/1024 AS ReservedMiB,p.data_compression_desc
FROM sys.indexes i JOIN sys.partition_schemes ps ON i.data_space_id=ps.data_space_id
JOIN sys.partitions p ON p.object_id=i.object_id AND p.index_id=i.index_id
JOIN sys.destination_data_spaces dds ON dds.partition_scheme_id=ps.data_space_id
 AND dds.destination_id=p.partition_number
JOIN sys.filegroups fg ON fg.data_space_id=dds.data_space_id
JOIN sys.dm_db_partition_stats s ON s.partition_id=p.partition_id
WHERE i.object_id=OBJECT_ID(N'dbo.Payment') ORDER BY i.index_id,p.partition_number;
```

Catalog/DMV metadata is subject to visibility and permission restrictions. SQL Server 2022 requires appropriate database performance state and security definition permissions for `sys.dm_db_partition_stats`; delegate narrowly rather than grant sysadmin. [16] Approximate row counts support capacity monitoring, not financial certification.

### 7.2 Incremental statistics and maintenance

Incremental statistics maintain per-partition statistics components and combine them into overall statistics; they do not guarantee a separate optimal execution plan per partition. Eligible aligned rowstore index statistics can use `STATISTICS_INCREMENTAL = ON`; filtered, nonaligned and other unsupported statistics cannot. The following enables an eligible index statistic and refreshes a partition (run after Lab E):

```sql
ALTER INDEX IX_Payment_Tenant_Date ON dbo.Payment
REBUILD WITH (STATISTICS_INCREMENTAL=ON);
UPDATE STATISTICS dbo.Payment IX_Payment_Tenant_Date
WITH RESAMPLE ON PARTITIONS(2);
```

A full rebuild is shown for configuration, not as a daily task; provision incremental statistics when creating new indexes if justified. Verify `sys.stats.is_incremental` and use `sys.dm_db_incremental_stats_properties` for partition-level inspection. A partition rebuild is not a universal substitute for updating global statistics. [5,10,17]

```sql
SELECT s.name,s.is_incremental,p.partition_number,p.last_updated,p.rows,p.modification_counter
FROM sys.stats s
CROSS APPLY sys.dm_db_incremental_stats_properties(s.object_id,s.stats_id) p
WHERE s.object_id=OBJECT_ID(N'dbo.Payment') AND s.is_incremental=1;
```

### 7.3 Operational monitoring and SLOs

| Signal | Interpretation | Investigation |
|---|---|---|
| Growing low/high sentinel | Cutoff or future-boundary provisioning failure | Inspect offending dates and routing policy |
| High partition fan-out | Missing useful partition predicate or incompatible query pattern | Actual plan, parameter types, access path |
| Large rowgroup delete ratio | Update/delete churn in columnstore | Rowgroup DMVs, reorganize when justified |
| Rebuild log growth | Maintenance resource demand | Log backups, free space, maintenance duration |
| Blocking at SWITCH | Schema lock conflict | Blocking chain, active transactions, bounded DDL waits |
| Hot tenant or shard | Uneven resource usage | Per-tenant throughput, waits, shard headroom |
| Archive backlog | Close/export/reconciliation failure | Manifest state and retry queue |
| Stale routing epoch | Migration/routing inconsistency | Fence writes and resolve route state |

Query Store can compare query latency, CPU, logical I/O and plan changes across deployments. Capture interval deltas rather than interpreting cumulative DMVs as instantaneous rates. For columnstore, inspect rowgroup sizes and deleted rows; for rowstore, consider page density, page counts, access frequency and maintenance cost. File growth is a safety mechanism, not capacity planning. Pre-size files/log and test restore durations including archive and identity registry dependencies.

### 7.4 Release and rollback mechanics

Before a boundary change, enumerate all dependent objects and schemes, inspect expected filegroup mappings, validate sentinels and stage targets, verify backup/recovery readiness, quiesce or gate writers, and acquire a maintenance lease. Recompute partition numbers from boundaries rather than storing ordinals in configuration. A switch may be reversed only while source/target metadata, data ranges and occupancy remain compatible. If a committed archive/export is followed by later writes, recovery is a new coordinated operation, not a blind reverse switch. Capture actual start/end time, errors, counts, blocking duration and operator identity in an administrative journal. Never use unbounded blocking or automatic blocker termination as a default.

### 7.5 Security and version scope

Grant applications only needed procedure execution; restrict ALTER permissions to a dedicated maintenance identity. Secure staging and archive tables independently; SWITCH moves storage but does not move the source table's authorization policy to the target object. Verify RLS and related feature compatibility before adopting switching. Encrypt transport, data files/backups as appropriate, and archive exports. Protect directory credentials and audit tenant routing and administrator actions. Partitioning, filegroups and sharding do not remove the need for access control. SQL Server 2016 SP1 expanded edition availability for native partitioning and compression; online operations and resource limits still differ by edition and feature. SQL Server 2022 supports ordered clustered columnstore indexes; newer releases add capabilities outside this baseline. Verify exact edition, patch level and support matrix before using optional syntax. [1,8,18]

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Recommended alternative |
|---|---|---|
| Partition all large tables | Complexity without benefit | Identify a measurable lifecycle or access need |
| Choose key only by cardinality | Poor retention or routing locality | Align key with domain and workload |
| Mutable partition key | Row movement and index maintenance | Immutable lifecycle key or controlled correction |
| Use ambiguous date literals | Boundary mistakes | Typed dates and half-open intervals |
| BETWEEN for timestamp months | Missed or duplicated edge records | `>= start AND < next_start` |
| Assume seek means elimination | Hidden partition fan-out | Inspect actual partition summary |
| Apply functions to date predicates | Possible loss of SARGability | Explicit date ranges |
| Compare indexed table to heap | Invalid attribution | Equivalent control design |
| Enforce global ID using date+ID PK | Duplicate ID on other dates | Explicit uniqueness contract |
| Ignore nonaligned indexes | SWITCH failure | Align or document trade-off |
| Split populated partitions routinely | Data movement/log pressure | Empty sentinel and future boundaries |
| Merge populated history to purge | Data movement; not deletion | Switch out and verify first |
| Hard-code partition number | Wrong period after merge/split | Resolve from current function |
| Reuse partition function indiscriminately | Unintended coupled DDL | Group by lifecycle contract |
| Switch into occupied staging table | Failure | Assert empty and compatible target |
| Treat SWITCH as archival backup | Data still in same database | Independent recoverable copy |
| Ignore late arrivals | Sentinel contamination or lost records | Explicit quarantine/correction workflow |
| Compress all partitions blindly | CPU/write overhead | Measure per tier and index |
| Excessively fine columnstore partitions | Poor rowgroup quality | Size intervals for batch volume |
| Rebuild all partitions nightly | Unnecessary I/O and logging | Evidence-driven local maintenance |
| Shard before tuning | Permanent complexity | Scale incrementally |
| Treat a shard as authorization | Cross-tenant exposure | Verified entitlement and row controls |
| Route by mutable connection string from client | Wrong database/security risk | Trusted shard directory |
| Revert shard route after new writes | Lost or divergent records | Fenced reverse migration |
| Delete on retention date without holds | Legal and recovery risk | Approved policy and evidence gates |

## 09. Testing and validation

### 9.1 Correctness tests

| ID | Test | Expected result |
|---|---|---|
| T01 | Jan 1 boundary RIGHT vs LEFT | 2 vs 1 |
| T02 | Feb 28 and Mar 1 | RIGHT 3 and 4 before sliding window |
| T03 | Initial exact row counts | 93k/84k/93k; empty sentinels |
| T04 | Tenant totals | 216k/54k |
| T05 | Range predicate vs equivalent expression | Equal rows and financial totals |
| T06 | Missing date filter | Correct total; potentially more partitions accessed |
| T07 | Nonaligned unique index | Duplicate transaction ID rejected across dates |
| T08 | Aligned composite PK | Duplicate pair rejected; ID alone not unique |
| T09 | Switch out and back | No loss or duplication |
| T10 | Nonempty switch target | Operation rejected, original data intact |
| T11 | Wrong date in staging | Trusted CHECK rejects insert |
| T12 | Schema/index mismatch | SWITCH rejected |
| T13 | Held schema lock | Bounded timeout; no partial change |
| T14 | Sliding window | January archived, 177k active, ordinals updated |
| T15 | Late-arrival gate | Out-of-window request rejected or quarantined |
| T16 | Compression | Logical results unchanged |
| T17 | Columnstore aggregate | Matches equivalent rowstore results |
| T18 | Vertical FK | Orphan or cross-tenant payload rejected |
| T19 | Unauthorized archive read | Denied by tested security policy |
| T20 | Shard migration stale epoch | Stale writer rejected |
| T21 | Lost migration acknowledgement | Durable state reconciled without duplicate writes |
| T22 | Restore historical period | Identical key sets and totals within recovery objectives |
| T23 | Legal hold | No destructive retirement until policy permits |

T15 and T19–T23 are integration test requirements, not implemented end-to-end by the lab. T10/T12 should be exercised in a disposable clone with explicit reset and rollback. No production writes are needed for this validation.

### 9.2 Executable reconciliation after Lab E

Run before cleanup. The synthetic data is static; use transactionally consistent snapshots or gated writers in production. The control table is the original source snapshot. Verify both directions, as a one-direction EXCEPT cannot detect extra rows. EXCEPT uses distinct rows; the explicit identity-count and PK checks complement it.

```sql
IF (SELECT COUNT_BIG(*) FROM dbo.Payment)<>177000
    THROW 51100,'Active row count mismatch.',1;
IF (SELECT COUNT_BIG(*) FROM dbo.PaymentJanuary)<>93000
    THROW 51101,'Archive row count mismatch.',1;
SELECT * INTO #Reconciled FROM dbo.Payment
UNION ALL SELECT * FROM dbo.PaymentJanuary;
IF EXISTS(SELECT TransactionId FROM #Reconciled GROUP BY TransactionId HAVING COUNT_BIG(*)<>1)
    THROW 51102,'Duplicate transaction identity.',1;
IF EXISTS(SELECT * FROM dbo.PaymentControl EXCEPT SELECT * FROM #Reconciled)
    THROW 51103,'Missing or changed fact.',1;
IF EXISTS(SELECT * FROM #Reconciled EXCEPT SELECT * FROM dbo.PaymentControl)
    THROW 51104,'Unexpected fact.',1;
IF EXISTS(SELECT 1 FROM dbo.Payment WHERE PostingDate<'20260201' OR PostingDate>='20260501')
    THROW 51105,'Unexpected sentinel contents.',1;
SELECT TenantId,CurrencyCode,COUNT_BIG(*) AS N,SUM(Amount) AS Total
FROM #Reconciled GROUP BY TenantId,CurrencyCode;
DROP TABLE #Reconciled;
```

Do not run the reconciliation after adding new data unless the control snapshot is updated consistently. Use explicit column lists in production migration and reconciliation code to guard against schema evolution.

### 9.3 Benchmark protocol and worksheet

Record instance edition/build, CPU, RAM, disk latency, database options, MAXDOP, data distribution, compression, indexes, statistics, test concurrency, warmup and repetition count. Use identical result sets and parameter types. Repeat at realistic volume with a distribution that represents heavy tenants, late arrivals and hot/cold reads. Use an isolated environment for cold-cache experiments; never flush shared production caches. Record p50/p95/p99 from individual request observations, throughput, CPU, reads, writes, log growth, storage, blocking and maintenance time. Measure load and switch separately. Include failure drills and rollback/recovery cost.

| Workload | Control p95 | Candidate p95 | Logical reads | CPU | Log/storage cost | Pass? |
|---|---|---|---|---|---|---|
| Single-day tenant lookup | TBD | TBD | TBD | TBD | TBD | TBD |
| Full month aggregate | TBD | TBD | TBD | TBD | TBD | TBD |
| Tenant-only history | TBD | TBD | TBD | TBD | TBD | TBD |
| Concurrent ingestion | TBD | TBD | TBD | TBD | TBD | TBD |
| Period retirement | TBD | TBD | TBD | TBD | TBD | TBD |
| Restore and historical read | TBD | TBD | TBD | TBD | TBD | TBD |

Illustrative acceptance contract (replace with approved workload SLO): exact result equivalence; no duplicate/lost facts; p95 ingestion regression at most 5%; retirement completes within 60 seconds of acquiring its locks; no DDL blocking beyond agreed budget; restore meets approved RTO/RPO. These are examples, not measured values or guarantees. Reject changes that improve one workload while violating a critical correctness or latency SLO. Document uncertainty and benchmark variance.

## 10. Production readiness checklist

### Design and integrity
- [ ] Bottleneck and business rationale measured; ordinary indexing alternatives evaluated.
- [ ] Partition key, interval, boundary direction and time semantics documented.
- [ ] Stable identities, uniqueness, tenant keys and write API contracts verified.
- [ ] All indexes and feature restrictions reviewed for alignment and switching.
- [ ] Low/high sentinel policy and late-arrival treatment implemented.
- [ ] Filegroup, capacity, log and backup strategies reviewed.
- [ ] Columnstore rowgroup quality and compression trade-offs measured.
- [ ] Retention rules and legal holds approved by responsible owners.

### Validation and release
- [ ] Actual plans and partition elimination checked across workload shapes.
- [ ] Equivalent controls, repeat tests and concurrent ingestion measured.
- [ ] Empty staging and trusted CHECK constraints validated.
- [ ] Exact identities, counts and currency totals reconciled.
- [ ] Blocking, lock timeouts and failed DDL rollback tested.
- [ ] All dependent schemes and objects enumerated before boundary changes.
- [ ] Archive export and independent restore tested before purge.
- [ ] Least-privilege staging/archive access and encryption validated.
- [ ] Version, edition and patch constraints confirmed.
- [ ] Maintenance lease, writer gate and rollback conditions documented.

### Scale and ongoing operations
- [ ] Tenant distribution, noisy-neighbor thresholds and capacity headroom tracked.
- [ ] Shard routes use verified identity and stale-write fencing where applicable.
- [ ] Cross-shard consistency and partial-failure reporting tested.
- [ ] Migration and reverse-migration drills completed before scale-out.
- [ ] Alerts for sentinel occupancy, growth, blocked DDL and archive backlog configured.
- [ ] Statistics, compression and maintenance policies evidence-driven.
- [ ] Ownership, escalation, recovery drills and review cadence assigned.

## 11. Architecture Decision Record (ADR)

### ADR-009 — Partition financial facts by posting date; defer sharding

**Status:** Proposed; requires workload benchmark, security and recovery approval.

**Context:** An illustrative multi-tenant payment platform has growing immutable posting history, date-oriented reconciliation, and periodic archive requirements. Interactive lookups also use tenant and transaction identity. A single database currently meets transaction correctness requirements; no evidence yet establishes a capacity limit requiring scale-out.

**Decision:** Use monthly RANGE RIGHT partitions on immutable non-null posting date with empty sentinels. Use aligned rowstore indexes and controlled partition switching to verified archive targets. Initially use one filegroup; add tiers only for a demonstrated recovery/storage requirement. Maintain a durable request/identity registry behind atomic write APIs. Evaluate PAGE compression on cold rowstore partitions and a separate columnstore reporting projection. Defer sharding until sustained capacity, isolation or restore SLO violations justify it.

**Alternatives:** Unpartitioned indexed table with chunked retirement (simpler, evaluate as baseline); nonaligned unique index (global uniqueness, switching trade-off); daily partitions (fine-grained lifecycle, more metadata); per-tenant databases (isolation, fleet overhead); immediate sharding (scale-out, distributed correctness cost).

**Consequences:** Period maintenance can operate on bounded storage units, but DDL still needs locks. Identity and archive workflows become explicit. Date-free queries may fan out. Aligned keys increase index width. Future shard migration requires fenced routing and reconciliation. Compression may trade CPU for space.

**Acceptance:** All Section 09 correctness gates pass; approved workload and maintenance SLOs met; independent archive restore demonstrated; no authorization regression. Benchmark results and recovery evidence attached to the decision before approval.

**Rollback:** Before cutover, retain the original design and verified migration copy. During switching, roll back uncommitted DDL on failure. After committed changes, reverse only with compatible empty target and verified data; otherwise use controlled data migration/restore and reconciliation. Never discard the sole authoritative copy.

**Review triggers:** Changed retention rules, frequent late arrivals, sustained resource saturation, disproportionate tenant load, restore SLO failures, repeated boundary failures, or major SQL Server upgrades. Assign DBA, application, security and financial-control owners before approval.

### Reusable ADR template

```markdown
# ADR-XXX — Decision title
Status: Proposed / Accepted / Superseded
Context: Workload evidence, SLOs, domain invariants, constraints
Decision: Key, interval, index alignment, storage, identity, routing
Alternatives: Measured comparisons and reasons for rejection
Consequences: Correctness, cost, performance, recovery, security
Validation: Tests, benchmark artifact, acceptance thresholds
Migration: Backfill, reconciliation, fencing, cutover
Rollback: Preconditions, recovery steps, irreversible points
Owners: Engineering, DBA, security, business control
Review triggers: Capacity, compliance, workload, version changes
```

## 12. Official Microsoft references and further reading

Primary references use SQL Server 2022 documentation views where possible; some conceptual pages cover newer releases. Verify applicability and edition before deploying. Architecture Center references describe general or Azure-specific patterns; they do not imply native SQL Server automatic sharding.

1. [Partitioned tables and indexes](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/partitioned-tables-and-indexes?view=sql-server-ver16) — alignment, limits, elimination and filegroups.
2. [Create partitioned tables and indexes](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/create-partitioned-tables-and-indexes?view=sql-server-ver16) — function, scheme and table setup.
3. [ALTER PARTITION FUNCTION](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-partition-function-transact-sql?view=sql-server-ver16) — SPLIT/MERGE, empty partitions and columnstore restrictions.
4. [Modify a partition function](https://learn.microsoft.com/en-us/sql/relational-databases/partitions/modify-a-partition-function?view=sql-server-ver16) — boundary management.
5. [CREATE INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-index-transact-sql?view=sql-server-ver16) — partition alignment and incremental statistics.
6. [Query processing architecture guide](https://learn.microsoft.com/en-us/sql/relational-databases/query-processing-architecture-guide?view=sql-server-ver16) — partition access in query plans.
7. [ALTER TABLE](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-table-transact-sql?view=sql-server-ver16) — SWITCH syntax and restrictions.
8. [Data compression](https://learn.microsoft.com/en-us/sql/relational-databases/data-compression/data-compression?view=sql-server-ver16) — row, page, columnstore and archive compression.
9. [Columnstore data loading guidance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-data-loading-guidance?view=sql-server-ver16) — batch sizes and rowgroups.
10. [ALTER INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-index-transact-sql?view=sql-server-ver16) — partition maintenance and compression.
11. [sp_estimate_data_compression_savings](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-estimate-data-compression-savings-transact-sql?view=sql-server-ver16) — compression estimates.
12. [Piecemeal restores](https://learn.microsoft.com/en-us/sql/relational-databases/backup-restore/piecemeal-restores-sql-server?view=sql-server-ver16) — filegroup recovery.
13. [Sharding pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/sharding) — routing and distribution trade-offs.
14. [Multitenancy and Azure SQL Database](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/service/sql-database) — tenant topology patterns.
15. [Data partitioning recommendations for reliability](https://learn.microsoft.com/en-us/azure/well-architected/design-guides/partition-data) — reliability and partition-key considerations.
16. [sys.dm_db_partition_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-partition-stats-transact-sql?view=sql-server-ver16) — inventory and permissions.
17. [Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/statistics?view=sql-server-ver16) — incremental statistics and optimizer estimates.
18. [Columnstore index design guidance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-design-guidance?view=sql-server-ver16) — partition size and ordered columnstore.
19. [Columnstore query performance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-query-performance?view=sql-server-ver16) — rowgroup elimination and batch processing.
20. [SQL Server index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide?view=sql-server-ver16) — rowstore and columnstore trade-offs.

**Validation status:** SQL was prepared for static review, not executed on a live SQL Server. Mermaid diagrams are conceptual and not render-tested. Benchmark cells are intentionally blank (TBD); no performance results are fabricated. Optional filegroup paths require DBA configuration. Financial and sharding examples are educational fragments, not a complete regulated banking platform. Confirm all DDL, feature compatibility and business controls in a disposable environment before production use.
