---
status: learning
tags: [databases, sql-server]
updated: 2026-12
---

# SQL Server Indexing Strategy & Decision Guide

> Engineering Handbook | Guide 02 | Workload-driven physical database design

**Audience:** application engineers, DBAs, architects and coding agents.  
**Scope:** SQL Server 2019–2025 disk-based tables, with SQL Server 2022 as the lab baseline. Azure SQL and other versions may differ. Verify edition, compatibility level and feature support before deployment.  
**Validation:** examples are original, designed for a disposable database, and statically reviewed; no live SQL Server execution or benchmark is claimed.

## Contents

1. [Core principles](#1-core-principles-and-mental-models)
2. [Architecture](#2-architecture-and-internal-mechanisms)
3. [Comparison matrix](#3-capability-comparison-matrix)
4. [Decision workflow](#4-decision-tree-and-selection-criteria)
5. [Implementation lab](#5-practical-implementation-examples)
6. [Enterprise scenarios](#6-real-world-enterprise-scenarios)
7. [Performance and security](#7-performance-and-security-considerations)
8. [Best practices and anti-patterns](#8-best-practices-and-anti-patterns)
9. [Testing](#9-testing-and-validation-strategies)
10. [Production readiness](#10-production-readiness-checklist)
11. [ADR](#11-architecture-decision-record)
12. [References](#12-official-references-and-further-reading)

## 1. Core principles and mental models

An index is a physical access structure maintained by the database engine. It trades storage and modification work for access paths, ordering, or integrity. An index is a hypothesis about a workload, not a generic improvement to a table.

### 1.1 Design from queries, not columns

Collect query text, execution frequency, parameter distributions, predicates, joins, ordering, output columns and service-level objectives (SLOs). Include insert, update and delete patterns. Identify which operations consume the most total resources and which violate latency objectives. Prefer a small portfolio that supports multiple important queries over one index per query.

A useful conceptual model (not the optimizer's costing formula):

```text
Net value per observation window =
    sum(query executions × measured resource savings)
  - sum(write executions × measured incremental maintenance cost)
  - storage, deployment, and operational costs
```

Do not subtract unlike units directly. Convert them to a common budget or evaluate them as separate constraints. A faster read does not justify violating the write SLO.

### 1.2 Logical versus physical design

A primary key is a logical identity constraint; a clustered index is a physical rowstore organization. They need not use the same columns. A foreign key enforces a relationship but does not automatically create an index on the referencing columns. A unique constraint expresses a business invariant; a unique index can also enforce uniqueness, including conditional uniqueness via a filter.

### 1.3 Vocabulary

| Term | Engineering meaning |
|---|---|
| Selectivity | Fraction of rows matching a particular predicate; smaller fractions often favor targeted access |
| Cardinality | Row count, distinct-value count, or estimated rows depending on context |
| Covering | An index contains the data required by a specific query |
| SARGability | Predicate form that permits an efficient search argument on an access path |
| Write amplification | Additional physical work caused by maintaining secondary structures |
| Page density | Fraction of page space occupied by records |
| Fragmentation | For rowstore leaf pages, mismatch between logical and physical page order |
| Regression | Measurable degradation against a representative baseline |

**Default:** use declarative constraints for integrity, rowstore indexes for selective transactional access, and consider columnstore for broad analytical processing. Measure exceptions.

## 2. Architecture and internal mechanisms

### 2.1 Rowstore organization

```mermaid
flowchart TD
    Q[Query optimizer] --> H[Heap access]
    Q --> C[Clustered rowstore access]
    Q --> N[Nonclustered rowstore access]
    C --> R[Root and intermediate pages]
    R --> L[Leaf pages containing table rows]
    N --> K[Ordered secondary keys]
    K --> I[Leaf keys, locator, included columns]
    I -->|If additional data needed| L
    I -->|Heap locator| H
```

Disk-based rowstore uses 8 KiB pages. In a clustered B+ tree, the leaf contains the table rows (large values may be stored off-row). Logical key order does not guarantee physical contiguity or SQL result order. Always request `ORDER BY` when ordering is part of the contract.

A heap has no clustered index. Heap secondary indexes use a row identifier (RID); clustered rowstore secondary indexes use the clustered key as a locator, with an internal uniquifier when required. A wide clustering key can therefore increase secondary index footprint. Heap updates that expand rows can introduce forwarded records; a heap may still be suitable for short-lived staging.

### 2.2 Access operators

| Operator | Interpretation | Review question |
|---|---|---|
| Index Seek | Navigates a key range | How many rows were read versus returned? |
| Index Scan | Reads an index or a substantial part of it | Is it cheaper than many random lookups? |
| Table Scan | Reads heap data | Is the query broad or is an access path missing? |
| Key Lookup | Fetches additional clustered row data | Is repeated lookup cost material? |
| RID Lookup | Fetches additional heap data | Would coverage or a different design help? |
| Sort | Establishes required ordering | Could an appropriate ordered key avoid it? |

Seeks can read millions of rows; scans can be optimal. Inspect seek predicates, residual predicates, estimated versus actual rows, and execution counts. A lookup is not inherently a defect.

### 2.3 Composite keys and ordering

An index `(TenantId, CustomerId, OrderDate DESC)` is ordered first by tenant, then customer within tenant, then date within customer. Equality on the first two keys and a date range form a natural access pattern. Filtering only on `OrderDate` generally cannot exploit a contiguous leading key range. An index may still be scanned or selected for coverage.

Equality predicates often precede range predicates, but choose among equality columns using reuse, joins, ordering and workload needs rather than a universal selectivity rule. An index can be scanned backward; mixed sort directions matter when the requested ordering cannot be obtained by reversing the entire relevant key sequence.

### 2.4 Statistics and optimizer behavior

Statistics estimate distributions, not exact current results. The histogram describes the first statistics key; multi-column density information provides additional estimates but does not fully capture correlations. Skew, stale statistics, parameter sensitivity and implicit conversions can change the chosen plan. Creating another index is not a substitute for diagnosing cardinality problems.

### 2.5 Columnstore and specialized structures

Columnstore stores compressed column segments organized into rowgroups (up to 1,048,576 rows in a typical compressed rowgroup). Broad aggregations can benefit from reading fewer columns, segment elimination and batch processing. Small loads may enter delta stores; deletes and updates affect rowgroup quality. A clustered columnstore is the base representation; a nonclustered columnstore adds analytical access to a rowstore table. Neither guarantees output ordering.

XML indexes, spatial indexes, full-text search and memory-optimized hash/range indexes solve different access problems. Evaluate them separately. A B-tree does not solve arbitrary substring search; full-text search provides linguistic token search, not arbitrary substring equivalence.

## 3. Capability comparison matrix

| Structure | Primary use | Read advantage | Write/storage trade-off | Key limitation |
|---|---|---|---|---|
| Heap | Transient ingestion | Simple bulk staging | Forwarded records possible | No clustered key ordering |
| Clustered rowstore | Transactional base table | Point/range access | Key changes and splits can be expensive | One clustered structure per table |
| Nonclustered rowstore | Secondary predicates | Targeted access and ordering | Extra maintenance per affected DML | May need lookups |
| Composite rowstore | Multi-column patterns | Efficient leading-key access | Wider keys | Key order is significant |
| Covering rowstore | Frequent narrow projections | Fewer lookups | Larger leaves | Coverage is query-specific |
| Unique index | Business identity | Enforces uniqueness | Duplicate checks on writes | Existing duplicates prevent creation |
| Filtered rowstore | Stable subset | Smaller targeted index and statistics | Membership changes incur maintenance | Query must imply filter |
| Computed-column index | Repeated expression | Search on materialized index key | Expression maintenance | Determinism, precision, SET requirements |
| Clustered columnstore | Large analytical fact table | Compression and broad scans | Load and rowgroup considerations | Not ideal alone for frequent point lookups |
| Nonclustered columnstore | Mixed OLTP/analytics | Analytical processing on operational data | Additional copy and workload contention | Benchmark impact on transactions |

These are overlapping properties, not mutually exclusive choices: a nonclustered index may be composite, unique, filtered and covering at the same time.

### Workload selection matrix

| Workload | First candidate | Alternative to evaluate |
|---|---|---|
| Primary-key lookup | Unique rowstore | Clustered or nonclustered depending on base layout |
| Tenant/customer history | Composite rowstore | Covering variant |
| Pending jobs (small subset) | Filtered rowstore | Full composite index if status predicates vary |
| Case-normalized lookup | Appropriate collation or computed key | Normalize at write boundary |
| Fact-table aggregation | Clustered columnstore | Rowstore aggregate-supporting index |
| Real-time operational reporting | Nonclustered columnstore | Reporting replica or separate analytical store |
| Bulk staging, truncate/reload | Heap | Clustered index if downstream access warrants it |

## 4. Decision tree and selection criteria

```mermaid
flowchart TD
    A[Capture workload and SLO] --> B{Integrity requirement?}
    B -->|Yes| C[Choose PK or unique constraint; conditional unique index if needed]
    B -->|No| D{Dominant access pattern?}
    C --> D
    D -->|Large analytical scans| E{Base table primarily analytical?}
    E -->|Yes| F[Evaluate clustered columnstore]
    E -->|No| G[Evaluate nonclustered columnstore or reporting isolation]
    D -->|Selective search, join or sort| H[Evaluate rowstore key]
    D -->|Short-lived staging| I[Compare heap and indexed staging]
    H --> J{Stable small subset?}
    J -->|Yes| K[Consider filtered index]
    J -->|No| L[Design composite key if needed]
    K --> M{Material lookup cost?}
    L --> M
    M -->|Yes| N[Evaluate narrow INCLUDE list]
    M -->|No| O[Keep index narrow]
    F --> P[Benchmark reads and writes]
    G --> P
    I --> P
    N --> P
    O --> P
    P --> Q{Meets SLO and resource budgets?}
    Q -->|Yes| R[Controlled rollout and observation]
    Q -->|No| S[Revise or reject candidate]
```

### 4.1 Choosing the clustered key

Prefer narrow, stable keys with a predictable distribution. Uniqueness avoids an internal uniquifier. A sequential key commonly reduces mid-tree splits, but high-concurrency insertion at the last page can cause latch contention. Random GUIDs can increase page splits and footprint; they are not prohibited when distributed identity requirements justify them. Consider a separate logical key and clustering key when necessary.

### 4.2 Designing a secondary index

1. Identify predicates that can restrict the key range and join columns used by important queries.
2. Choose key order based on equality/range patterns, required sorting and reuse.
3. Add only output columns needed to eliminate expensive lookups. Included columns do not establish ordering or uniqueness.
4. Consider filtering if the subset is stable and query predicates imply it at compilation.
5. Compare against existing indexes, including unique/filter/sort differences.
6. Validate with representative plans, data volume and DML concurrency.

### 4.3 When not to create an index

Do not create an index merely because a column appears in a WHERE clause, a missing-index suggestion reports a high score, or a scan appears in a plan. Small tables, low-value queries and broad retrieval may be better served by existing structures. Fix mismatched types, non-SARGable predicates and stale statistics before multiplying access paths.

## 5. Practical implementation examples

### 5.1 Lab setup (SQL Server 2022)

Run in SSMS or another SQL client supporting `GO`. Requires permission to create a database, or use an explicitly designated empty test database and omit database creation. Do not execute in production. Run the preflight batch separately and proceed only if it succeeds. A THROW in one GO batch does not necessarily stop subsequent batches in a client. Stop on errors; if re-running, use a fresh disposable database name consistently.

```sql
USE master;
GO
IF DB_ID(N'IndexDecisionLab') IS NOT NULL
    THROW 50000, 'Lab database already exists. Use a fresh database.', 1;
GO
-- Execute the preceding preflight separately before continuing.
CREATE DATABASE IndexDecisionLab;
GO
USE IndexDecisionLab;
GO
SET ANSI_NULLS ON;
SET ANSI_PADDING ON;
SET ANSI_WARNINGS ON;
SET ARITHABORT ON;
SET CONCAT_NULL_YIELDS_NULL ON;
SET QUOTED_IDENTIFIER ON;
SET NUMERIC_ROUNDABORT OFF;
GO
CREATE TABLE dbo.Orders
(
    OrderId bigint IDENTITY(1,1) NOT NULL,
    TenantId int NOT NULL,
    CustomerId int NOT NULL,
    OrderDate datetime2(0) NOT NULL,
    Status varchar(12) NOT NULL,
    Amount decimal(12,2) NOT NULL,
    ExternalRef varchar(40) NULL,
    Email varchar(120) NOT NULL,
    EmailNormalized AS LOWER(Email) PERSISTED,
    Notes varchar(200) NULL,
    CONSTRAINT PK_Orders PRIMARY KEY CLUSTERED (OrderId),
    CONSTRAINT CK_Orders_Status CHECK (Status IN ('Pending','Paid','Cancelled')),
    CONSTRAINT CK_Orders_Amount CHECK (Amount >= 0)
);
GO
WITH Digits AS (
    SELECT n FROM (VALUES (0),(1),(2),(3),(4),(5),(6),(7),(8),(9)) d(n)
), Numbers AS (
    SELECT a.n + 10*b.n + 100*c.n + 1000*d.n + 10000*e.n AS n
    FROM Digits a CROSS JOIN Digits b CROSS JOIN Digits c
    CROSS JOIN Digits d CROSS JOIN Digits e
)
INSERT dbo.Orders (TenantId,CustomerId,OrderDate,Status,Amount,ExternalRef,Email,Notes)
SELECT 1+n%20, 1+(n/20)%500,
       DATEADD(minute,n,CONVERT(datetime2(0),'2025-01-01')),
       CASE WHEN n%97=0 THEN 'Pending' WHEN n%13=0 THEN 'Cancelled' ELSE 'Paid' END,
       CONVERT(decimal(12,2), (n%50000)/100.0),
       CASE WHEN n%11=0 THEN NULL ELSE CONCAT('REF-',n) END,
       CONCAT('User',n%10000,'@example.invalid'), REPLICATE('x',100)
FROM Numbers;
GO
SELECT COUNT_BIG(*) AS TotalRows FROM dbo.Orders; -- expected 100000
SELECT Status, COUNT_BIG(*) AS RowsPerStatus FROM dbo.Orders GROUP BY Status;
GO
```

The generated data is deterministic in values but identity assignment order is unspecified. It contains a sparse pending subset, repeated customer and email values, and unique non-NULL references. It is intentionally simplified, not a realistic production distribution.

### 5.2 Baseline and composite covering index

Enable actual execution plans in SSMS (Ctrl+M). Run the same SELECT before and after creating the candidate; capture logical reads, CPU, elapsed time and plan shape separately.

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
GO
SELECT OrderId, OrderDate, Amount, Status
FROM dbo.Orders
WHERE TenantId = 3 AND CustomerId = 42
  AND OrderDate >= '20250101' AND OrderDate < '20250401'
ORDER BY OrderDate DESC, OrderId DESC;
GO
CREATE INDEX IX_Orders_Tenant_Customer_Date
ON dbo.Orders(TenantId, CustomerId, OrderDate DESC, OrderId DESC)
INCLUDE (Amount, Status);
GO
SELECT OrderId, OrderDate, Amount, Status
FROM dbo.Orders
WHERE TenantId = 3 AND CustomerId = 42
  AND OrderDate >= '20250101' AND OrderDate < '20250401'
ORDER BY OrderDate DESC, OrderId DESC;
GO
SET STATISTICS IO OFF;
SET STATISTICS TIME OFF;
```

Expected hypothesis: the candidate enables a narrow ordered range and covers the projection. The optimizer may choose a different plan. Explicit `OrderId DESC` supports deterministic tie-breaking; its direction is deliberate.

### 5.3 Filtered index for a work queue

```sql
CREATE INDEX IX_Orders_Pending_Date
ON dbo.Orders(TenantId, OrderDate, OrderId)
INCLUDE (Amount, Status)
WHERE Status = 'Pending';
GO
SELECT TOP (50) OrderId, OrderDate, Amount
FROM dbo.Orders
WHERE TenantId = 3 AND Status = 'Pending'
ORDER BY OrderDate, OrderId;
GO
```

This optimizes discovery, not exclusive job claiming. A production claim operation needs a separately designed atomic transaction, lease/idempotency and concurrency policy. A cached query with `Status = @Status` may not use this filtered index because it must be correct for other values. Compare a literal-specialized branch or carefully measured `OPTION (RECOMPILE)`; do not blindly force the index.

### 5.4 Conditional uniqueness

```sql
CREATE UNIQUE INDEX UX_Orders_Tenant_ExternalRef
ON dbo.Orders(TenantId, ExternalRef)
WHERE ExternalRef IS NOT NULL;
GO
```

The invariant is uniqueness among present external references within a tenant. Multiple missing references are allowed. A regular SQL Server unique index treats NULL as a value for uniqueness purposes; it would not express this same rule.

### 5.5 Computed column and SARGability

```sql
CREATE INDEX IX_Orders_EmailNormalized
ON dbo.Orders(EmailNormalized);
GO
SELECT OrderId FROM dbo.Orders
WHERE EmailNormalized = 'user42@example.invalid';
GO
CREATE INDEX IX_Orders_OrderDate ON dbo.Orders(OrderDate);
GO
-- A scalar expression on the column can hinder direct range access.
SELECT COUNT_BIG(*) FROM dbo.Orders WHERE YEAR(OrderDate) = 2025;
-- Equivalent half-open interval for this datetime2 domain.
SELECT COUNT_BIG(*) FROM dbo.Orders
WHERE OrderDate >= '20250101' AND OrderDate < '20260101';
GO
```

The computed expression must satisfy ownership, determinism, precision, data-type and connection SET requirements (see reference 6). `PERSISTED` alone does not make every expression indexable. `LOWER` is a demonstration, not a complete email identity policy; under a case-insensitive collation an ordinary index may suffice. Match parameter types to indexed columns. The date range here spans all seeded rows, so a scan may remain cheaper even after rewriting.

### 5.6 Foreign-key access and heap staging

```sql
CREATE TABLE dbo.OrderLines
(
    LineId bigint IDENTITY PRIMARY KEY CLUSTERED,
    OrderId bigint NOT NULL REFERENCES dbo.Orders(OrderId),
    Quantity int NOT NULL CHECK (Quantity > 0)
);
CREATE INDEX IX_OrderLines_OrderId ON dbo.OrderLines(OrderId);
GO
CREATE TABLE dbo.StageOrders
(
    SourceRef varchar(40) NOT NULL,
    Amount decimal(12,2) NOT NULL
); -- heap
INSERT dbo.StageOrders VALUES ('stage-1',20.00);
SELECT * FROM dbo.StageOrders;
GO
```

The referencing index can improve joins and parent deletion/update checks. It is not required for referential integrity and has its own cost. Compare heap loading against loading an indexed staging table and include downstream processing time.

### 5.7 Columnstore analytical lab

```sql
CREATE TABLE dbo.SalesFact
(
    OrderId bigint NOT NULL,
    TenantId int NOT NULL,
    OrderDate datetime2(0) NOT NULL,
    Amount decimal(12,2) NOT NULL
);
INSERT dbo.SalesFact (OrderId,TenantId,OrderDate,Amount)
SELECT OrderId,TenantId,OrderDate,Amount FROM dbo.Orders;
GO
-- Capture this aggregation before and after the CCI.
SELECT TenantId, SUM(Amount) AS TotalAmount
FROM dbo.SalesFact GROUP BY TenantId;
GO
CREATE CLUSTERED COLUMNSTORE INDEX CCI_SalesFact ON dbo.SalesFact;
GO
SELECT TenantId, SUM(Amount) AS TotalAmount
FROM dbo.SalesFact GROUP BY TenantId;
GO
-- Optional isolated experiment on the OLTP table:
CREATE NONCLUSTERED COLUMNSTORE INDEX NCCI_Orders_Analytics
ON dbo.Orders(TenantId, OrderDate, Amount, Status);
GO
SELECT TenantId, SUM(Amount) AS TotalAmount
FROM dbo.Orders WHERE Status = 'Paid' GROUP BY TenantId;
GO
-- Remove experimental mixed-workload index before later OLTP tests.
DROP INDEX NCCI_Orders_Analytics ON dbo.Orders;
GO
```

The lab's 100,000 rows are below a full compressed rowgroup and insufficient for a meaningful enterprise columnstore benchmark. Use millions of representative rows, realistic batches and concurrent queries for production evaluation.

## 6. Real-world enterprise scenarios

| Scenario | Candidate design | Critical trade-off / acceptance evidence |
|---|---|---|
| Banking ledger | `(AccountId, PostedAt DESC, EntryId DESC)` with narrow amount/currency projection | Preserve ledger integrity independently; validate hot-account skew and posting p99 |
| Payment reconciliation | Unique filtered `(TenantId, ProviderRef)` for present references | Define retry and duplicate semantics; prove duplicate rejection |
| Payment exception queue | Filtered index on stable unresolved status | Status transitions cost maintenance; test atomic processing separately |
| SaaS customer history | Tenant-leading composite index | Tenant key is not authorization; test large and small tenants |
| Retail order lines | Referencing `OrderId` index | Evaluate parent operations and high-volume inserts |
| Warehouse fact table | Clustered columnstore, selective rowstore secondary indexes only if needed | Load throughput, compression, rowgroup quality and query latency |
| Compliance reporting | Dedicated reporting workload or columnstore | Reporting isolation, freshness and access controls |
| Batch ingestion | Heap staging followed by validated transfer | Compare end-to-end ingestion, validation and cleanup cost |

### Banking example: competing access patterns

A ledger needs statement retrieval by account and settlement reconciliation by settlement date. One index cannot efficiently satisfy every leading-key pattern. Evaluate two focused indexes rather than a single oversized composite index. Preserve immutable posting semantics at the transaction and authorization layers. Define a write throughput budget; reconciliation may move to an isolated analytical path if it cannot coexist with posting SLOs.

### Multi-tenant example: skew

A large tenant may have millions of rows while most have hundreds. A plan compiled for a small tenant may perform poorly for a large tenant. Compare actual plans and Query Store history across tenant sizes. On SQL Server 2022 with appropriate compatibility settings, parameter-sensitive plan optimization may help eligible queries; it does not eliminate the need for index design or testing.

## 7. Performance and security considerations

### 7.1 Inspect usage and size

Run in the target database with appropriate DMV permissions. Counters are cumulative over their observation lifetime, not durable business history.

```sql
WITH SpaceUsed AS (
    SELECT object_id,index_id,SUM(used_page_count) AS used_pages
    FROM sys.dm_db_partition_stats GROUP BY object_id,index_id
)
SELECT s.name AS SchemaName, o.name AS TableName, i.name AS IndexName,
       i.type_desc, i.is_unique, i.is_primary_key, i.is_unique_constraint,
       i.has_filter, i.filter_definition,
       COALESCE(u.user_seeks,0) AS seeks,
       COALESCE(u.user_scans,0) AS scans,
       COALESCE(u.user_lookups,0) AS lookups,
       COALESCE(u.user_updates,0) AS update_operations,
       CAST(p.used_pages * 8.0 / 1024 AS decimal(18,2)) AS used_mib,
       u.last_user_seek, u.last_user_scan, u.last_user_lookup
FROM sys.indexes i
JOIN sys.objects o ON o.object_id=i.object_id
JOIN sys.schemas s ON s.schema_id=o.schema_id
LEFT JOIN SpaceUsed p ON p.object_id=i.object_id AND p.index_id=i.index_id
LEFT JOIN sys.dm_db_index_usage_stats u ON u.database_id=DB_ID()
    AND u.object_id=i.object_id AND u.index_id=i.index_id
WHERE o.type='U' AND i.index_id>0 AND i.is_hypothetical=0
ORDER BY used_mib DESC;
```

`user_updates` counts operations, not affected rows. Missing DMV rows do not prove an index is unused. Restarts and database lifecycle events can clear observations. Sample and retain metrics across business cycles and failovers. Constraint-backed indexes and rare critical workloads deserve separate treatment.

### 7.2 Inventory index columns before consolidation

```sql
SELECT s.name AS SchemaName, t.name AS TableName, i.name AS IndexName,
       i.is_unique, i.has_filter, i.filter_definition,
       ic.key_ordinal, ic.is_descending_key, ic.is_included_column,
       c.name AS ColumnName
FROM sys.tables t JOIN sys.schemas s ON s.schema_id=t.schema_id
JOIN sys.indexes i ON i.object_id=t.object_id
JOIN sys.index_columns ic ON ic.object_id=i.object_id AND ic.index_id=i.index_id
JOIN sys.columns c ON c.object_id=ic.object_id AND c.column_id=ic.column_id
WHERE i.type IN (1,2)
ORDER BY s.name,t.name,i.name,ic.is_included_column,ic.key_ordinal,ic.index_column_id;
```

Compare key sequence, directions, included columns, filters, uniqueness, partitioning and constraint dependencies. Implicit clustering locator columns may not appear in this inventory. A wider index can overlap a narrow one without being an equivalent replacement.

### 7.3 Maintenance decision framework

```mermaid
flowchart TD
    A[Observed regression or maintenance review] --> B[Inspect plans, statistics, waits and storage]
    B --> C{Evidence of index-related degradation?}
    C -->|No| D[Do not rebuild automatically]
    C -->|Yes| E{Statistics issue?}
    E -->|Yes| F[Evaluate targeted statistics update]
    E -->|No| G[Evaluate density, fragmentation and rowgroup quality]
    G --> H{Benefit exceeds operational cost?}
    H -->|No| D
    H -->|Yes| I[Select reorganize or rebuild; schedule and monitor]
    F --> J[Measure again]
    I --> J
```

```sql
-- Target a single lab table. SAMPLED can still consume resources.
SELECT i.name, p.partition_number, p.page_count,
       p.avg_fragmentation_in_percent, p.avg_page_space_used_in_percent
FROM sys.dm_db_index_physical_stats(DB_ID(),OBJECT_ID(N'dbo.Orders'),NULL,NULL,'SAMPLED') p
JOIN sys.indexes i ON i.object_id=p.object_id AND i.index_id=p.index_id
WHERE p.index_level=0 AND p.alloc_unit_type_desc='IN_ROW_DATA';
GO
-- Alternatives, not a mandatory sequence:
UPDATE STATISTICS dbo.Orders IX_Orders_Tenant_Customer_Date;
-- ALTER INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders REORGANIZE;
-- ALTER INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders REBUILD;
```

Do not use universal 5%/30% thresholds as an automatic policy. Consider size, page density, measured workload impact and storage behavior. Reorganize does not refresh rowstore statistics; rebuilding generally refreshes the rebuilt index's statistics, with exceptions such as partitioned or resumable cases. Other column statistics are separate. Low fill factor consumes space and can increase read I/O; tune only with evidence of split-related issues. Columnstore maintenance uses rowgroup and deleted-row measurements rather than B-tree fragmentation thresholds.

### 7.4 Online and resumable deployment

```sql
-- Optional example: verify edition and index eligibility first.
-- Run outside an explicit user transaction.
-- ALTER INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders
-- REBUILD WITH (ONLINE = ON, RESUMABLE = ON, MAX_DURATION = 30, MAXDOP = 2);
-- ALTER INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders PAUSE;
-- ALTER INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders RESUME;
-- ALTER INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders ABORT;
```

These are lifecycle alternatives, not commands to run blindly. Resumable rebuild arrived in SQL Server 2017, resumable create in 2019; online operations and supported index types depend on version/edition. Online is not lock-free; brief schema locks and long-running transaction interactions matter. Budget transaction log, temporary work space, replica redo lag, version storage and CPU. Paused operations retain resources; monitor and explicitly resume or abort.

### 7.5 Security

- Indexes are access paths, not access-control policies. Tenant-leading keys do not enforce tenant isolation; use correctly tested authorization/RLS where appropriate.
- Avoid including sensitive columns solely for convenience. Secondary structures create additional storage representations; consider backups, encryption, retention, auditing and access governance.
- Grant index DDL through controlled deployment identities, not routine application principals. DMV access can expose sensitive query text or metadata; use least privilege and approved monitoring.
- Test encrypted-column limitations for the actual encryption technology. TDE protects data at rest but does not replace authorization. Always Encrypted has distinct indexing restrictions.
- Never export production query parameters or personal data into an unapproved benchmark environment.

## 8. Best practices and anti-patterns

| Anti-pattern | Why it fails | Better practice |
|---|---|---|
| Index every column | DML and storage overhead | Rank workload evidence |
| Cover every SELECT * | Bloated secondary copies | Explicit narrow projection |
| Put most selective key first blindly | Ignores ranges, reuse and order | Model actual predicates |
| Treat all scans as bad | Broad scans may be optimal | Measure reads and latency |
| Force every seek | Freezes fragile assumptions | Diagnose estimates and cost |
| Apply missing-index suggestions automatically | Ignores full portfolio and write costs | Consolidate and benchmark |
| Drop zero-seek indexes | Ignores scans, integrity and rare jobs | Observe across business cycles |
| Rebuild all indexes nightly | Unnecessary log, CPU and blocking | Evidence-driven maintenance |
| Universal low fill factor | Wastes space | Adjust for demonstrated splits |
| Use a filtered index for arbitrary parameter values | Plan may not prove predicate implication | Test actual parameterization |
| Assume clustered key implies output order | SQL order is not guaranteed | Explicit ORDER BY |
| Add index instead of fixing type conversion | Predicate may remain inefficient | Match data types and collations |
| Replace narrow index with wide prefix automatically | Different cost and semantics | Prove workload equivalence |
| Use NOLOCK to solve index contention | Can return inconsistent results | Diagnose locking and isolation |

### Overlapping indexes

For an existing `(TenantId, CustomerId)` index and a proposed `(TenantId, CustomerId, OrderDate)` index, the latter may support the former's lookup patterns, but it can be larger or have different coverage and uniqueness. Test retirement separately from creation. Preserve the exact recreation DDL, including options and filter, before dropping any approved candidate.

## 9. Testing and validation strategies

### 9.1 Correctness tests

Run after section 5. Keep the required SET options enabled. These checks throw on failure; expected results are specified but have not been observed on a real engine.

```sql
IF (SELECT COUNT_BIG(*) FROM dbo.Orders) <> 100000
    THROW 50001, 'Unexpected seed count', 1;
IF (SELECT COUNT_BIG(*) FROM dbo.Orders WHERE Status='Pending') <> 1031
    THROW 50002, 'Unexpected pending count', 1;
GO
-- Negative test: duplicate non-null external reference must fail.
BEGIN TRY
    INSERT dbo.Orders(TenantId,CustomerId,OrderDate,Status,Amount,ExternalRef,Email)
    VALUES (2,1,'20250101','Paid',1,'REF-1','test@example.invalid');
    THROW 50003, 'Expected duplicate rejection did not occur', 1;
END TRY
BEGIN CATCH
    IF ERROR_NUMBER() NOT IN (2601,2627) THROW;
    PRINT 'PASS: duplicate reference rejected';
END CATCH;
GO
-- Positive test: multiple NULL references allowed; rollback test data.
BEGIN TRANSACTION;
BEGIN TRY
    INSERT dbo.Orders(TenantId,CustomerId,OrderDate,Status,Amount,ExternalRef,Email)
    VALUES (2,1,'20250101','Paid',1,NULL,'test1@example.invalid'),
           (2,1,'20250101','Paid',1,NULL,'test2@example.invalid');
    ROLLBACK TRANSACTION;
    PRINT 'PASS: multiple NULL references allowed';
END TRY
BEGIN CATCH
    IF XACT_STATE() <> 0 ROLLBACK TRANSACTION;
    THROW;
END CATCH;
GO
-- Compare rewritten predicates on the seeded domain.
DECLARE @A bigint=(SELECT COUNT_BIG(*) FROM dbo.Orders WHERE YEAR(OrderDate)=2025);
DECLARE @B bigint=(SELECT COUNT_BIG(*) FROM dbo.Orders WHERE OrderDate >= '20250101' AND OrderDate < '20260101');
IF @A<>@B THROW 50004, 'Predicate count mismatch', 1;
GO
```

For stronger equivalence checks, compare full result sets in both directions using `EXCEPT`, accounting separately for duplicates and deterministic ordering where required. Identity gaps after rolled-back or failed inserts are normal.

### 9.2 Benchmark protocol

1. Restore representative sanitized data to a dedicated environment. Record SQL version, edition, compatibility, configuration, hardware and statistics state.
2. Measure the existing workload before changes. Use the same data, parameters, concurrency and client behavior after changes.
3. Run representative warm-cache trials, randomized parameter mixes and multiple repetitions. Separate cold-cache experiments in an isolated environment; never flush shared production caches for a test.
4. Compare result correctness, actual plans, logical reads, CPU, elapsed time, throughput, p50/p95/p99 latency, waits, log generation, storage and replica lag.
5. Include inserts, deletes, key updates, included-column updates and filtered membership transitions.
6. Test low-, median- and high-cardinality parameter values, concurrency, batch jobs and rare critical queries.
7. Record raw samples, configuration and uncertainty. Reject improvements that disappear under representative load.

### 9.3 Example acceptance matrix (illustrative, not measured)

| Metric | Example acceptance rule | Observed |
|---|---|---|
| Target history query p95 | At least 30% lower than baseline | Pending test |
| Target logical reads | At least 50% lower | Pending test |
| Posting p99 latency | No more than 5% increase and within SLO | Pending test |
| Write throughput | At least 95% of baseline | Pending test |
| Correctness | Identical results and integrity checks pass | Pending test |
| Extra storage | Within approved budget | Pending test |
| Blocking and replica lag | Within approved operational limits | Pending test |

Thresholds are proposed examples, not universal standards. Obtain workload owner approval and use absolute SLOs as well as relative improvements.

### 9.4 Query Store and monitoring

```sql
-- Lab only; confirm storage policy before enabling in production.
ALTER DATABASE IndexDecisionLab SET QUERY_STORE = ON;
ALTER DATABASE IndexDecisionLab SET QUERY_STORE (OPERATION_MODE = READ_WRITE);
GO
SELECT TOP (20) q.query_id, p.plan_id,
       SUM(rs.count_executions) AS executions,
       SUM(CONVERT(float,rs.avg_duration)*rs.count_executions)
           / NULLIF(SUM(rs.count_executions),0) / 1000.0 AS weighted_avg_ms,
       SUM(CONVERT(float,rs.avg_logical_io_reads)*rs.count_executions)
           / NULLIF(SUM(rs.count_executions),0) AS weighted_avg_reads
FROM sys.query_store_query q
JOIN sys.query_store_plan p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval rsi ON rsi.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE rsi.end_time >= DATEADD(hour,-24,SYSUTCDATETIME())
  AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id
ORDER BY executions DESC;
```

The query uses interval aggregates, so boundary intervals are approximate; it reports weighted means, not percentiles. Collect p95/p99 from individual application or approved telemetry samples. Query Store captures workload plans and runtime statistics, not index DDL execution plans; monitor deployment separately.

## 10. Production readiness checklist

### Design gate

- [ ] Query patterns, frequency, representative distributions and SLOs recorded.
- [ ] Existing index portfolio reviewed for overlap and constraint dependencies.
- [ ] Key order, data types, includes, uniqueness and filter justified.
- [ ] Security, encryption and tenant access reviewed.
- [ ] Version, edition and compatibility prerequisites checked.

### Verification gate

- [ ] Correctness and negative integrity tests passed on target engine.
- [ ] Before/after actual plans and resource measurements captured.
- [ ] Concurrent DML, skew, batch and rare critical scenarios tested.
- [ ] Storage, log, CPU, temporary workspace and replication budgets approved.
- [ ] Explicit rollback or recovery procedure rehearsed.

### Release gate

- [ ] Migration approved, ordered and executed by authorized identity.
- [ ] Blocking and resource thresholds documented; stop criteria agreed.
- [ ] Online/resumable eligibility confirmed if selected.
- [ ] Index definitions and baseline telemetry retained.
- [ ] Monitoring owner, observation window and review date assigned.

### Operational lifecycle

```mermaid
flowchart LR
    A[Propose] --> B[Benchmark]
    B --> C[Approve]
    C --> D[Deploy]
    D --> E[Observe]
    E --> F{Retain?}
    F -->|Yes| G[Periodic review]
    G --> E
    F -->|No| H[Approved rollback or retirement]
    H --> E
```

For a newly added non-constraint lab candidate, rollback DDL is `DROP INDEX IX_Orders_Tenant_Customer_Date ON dbo.Orders;`. In production, verify dependent hints, plan forcing and application assumptions before removal. Do not use the same rollback for a constraint-backed index or a change to the clustered base layout. An aborted build or rollback can itself be expensive.

## 11. Architecture Decision Record

### ADR-002: Tenant customer history index

**Status:** Proposed — evidence pending.  
**Context:** customer history requests filter by tenant/customer/date, return a narrow projection and require newest-first ordering. Writes are latency-sensitive.  
**Decision:** evaluate a composite nonclustered rowstore index on `(TenantId, CustomerId, OrderDate DESC, OrderId DESC)` including `(Amount, Status)`.

| Option | Benefits | Drawbacks |
|---|---|---|
| Existing clustered access | No extra maintenance | May read excessive rows and sort |
| Composite without includes | Smaller index | May perform repeated lookups |
| Composite covering | Supports predicate, ordering and projection | More leaf storage and update work |
| Columnstore | Useful for broad analytics | Poor fit as first choice for narrow history retrieval |

**Consequences:** additional storage and DML maintenance; possible reduction in reads, lookups and sorting. Actual benefit remains unverified.

**Acceptance:** apply section 9 matrix using approved SLOs.  
**Rollback:** remove only the new secondary index after checking dependencies; re-evaluate Query Store and write/read metrics.  
**Owners:** database owner, service owner and release approver (assign named owners before release).  
**Review trigger:** material query changes, tenant growth, write regression, engine upgrade or scheduled workload review.

### Reusable ADR template

```text
ADR ID / title:
Status / owner / review date:
Business workload and SLO:
Engine version, edition, compatibility:
Existing indexes and constraints:
Candidate DDL and rationale:
Alternatives and trade-offs:
Baseline and measured test evidence:
Security and integrity implications:
Storage and write cost:
Deployment / monitoring / stop criteria:
Rollback and recovery:
Approval and final decision:
```

## 12. Official references and further reading

Microsoft Learn is the authoritative reference for syntax, feature eligibility and version differences. The guide is an original engineering synthesis rather than a reproduction of documentation. The links below include the design, DDL and operational sources used for review; check the documentation version selector against your deployment.

1. [Index architecture and design guide](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-index-design-guide)
2. [CREATE INDEX (Transact-SQL)](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-index-transact-sql)
3. [Indexes overview](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/indexes)
4. [Create indexes with included columns](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/create-indexes-with-included-columns)
5. [Create filtered indexes](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/create-filtered-indexes)
6. [Indexes on computed columns](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/indexes-on-computed-columns)
7. [Columnstore design guidance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/columnstore-indexes-design-guidance)
8. [CREATE COLUMNSTORE INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/create-columnstore-index-transact-sql)
9. [Optimize index maintenance](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/reorganize-and-rebuild-indexes)
10. [Guidelines for online index operations](https://learn.microsoft.com/en-us/sql/relational-databases/indexes/guidelines-for-online-index-operations)
11. [Query Store performance monitoring](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
12. [Index usage statistics DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-usage-stats-transact-sql)
13. [Index physical statistics DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-db-index-physical-stats-transact-sql)
14. [Statistics](https://learn.microsoft.com/en-us/sql/relational-databases/statistics/statistics)
15. [Parameter Sensitive Plan optimization](https://learn.microsoft.com/en-us/sql/relational-databases/performance/parameter-sensitive-plan-optimization)
16. [ALTER INDEX](https://learn.microsoft.com/en-us/sql/t-sql/statements/alter-index-transact-sql)

**Engineering conclusion:** choose indexes from measured workload needs, preserve logical integrity, minimize unnecessary write cost, and treat every index as a maintained production asset with an owner, evidence and retirement criteria.

**Next guide:** SQL Server Query Optimization & Execution Plans — cardinality estimation, statistics, plan operators, parameter sensitivity, memory grants and regression diagnosis.
